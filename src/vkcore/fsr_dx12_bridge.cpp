#include "vkcore/fsr_dx12_bridge.hpp"

#include "vkcore/fsr_dx12_scratch.hpp"
#include "vkcore/log.hpp"

#include <d3d12.h>
#include <dxgi1_4.h>
#include <wrl/client.h>

#pragma warning(push, 0)
#include <api/include/dx12/ffx_api_dx12.h>
#include <api/include/ffx_api.h>
#include <api/include/ffx_api_types.h>
#include <upscalers/include/ffx_upscale.h>
#pragma warning(pop)

#include <algorithm>
#include <chrono>
#include <cstring>
#include <iterator>
#include <unordered_map>
#include <utility>

namespace evr::vkcore {

namespace {

constexpr const char* kTag = "fsr-dx12";
constexpr std::uint32_t kCmdRings = 6;

using Microsoft::WRL::ComPtr;

} // namespace

struct FsrDx12Bridge::Impl {
    using DllApi = fsr_dx12_util::Dx12FfxDllApi;
    struct SlotRes {
        ComPtr<ID3D12Resource> color, depth, mv, output;
    };

    mutable std::mutex mutex;
    bool ready = false;
    fsr::FsrOptions options{};

    ComPtr<ID3D12Device> device;
    ComPtr<ID3D12CommandQueue> queue;
    ComPtr<ID3D12Fence> fence;
    HANDLE fenceEvent = nullptr;
    UINT64 timestampFreq = 1;

    std::array<ComPtr<ID3D12CommandAllocator>, kCmdRings> allocs;
    std::array<std::uint64_t, kCmdRings> allocDoneVals{};
    std::uint32_t nextAlloc = 0;
    ComPtr<ID3D12GraphicsCommandList> cmd;
    ComPtr<ID3D12QueryHeap> queryHeap;
    ComPtr<ID3D12Resource> timestampReadback;

    std::uint32_t slotRenderW = 0, slotRenderH = 0, slotMvW = 0, slotMvH = 0, slotOutW = 0, slotOutH = 0;
    std::array<SlotRes, kFsrDx12InteropSlots> slots;

    DllApi loader;
    std::vector<std::pair<std::uint64_t, std::string>> versions;
    std::unordered_map<std::uint64_t, ffxContext> contexts;
    std::uint64_t nextContextKey = 1;

    std::uint64_t dispatchCount = 0;
    std::uint64_t maxSignaledFence = 0;
    std::uint64_t timedDispatches = 0;
    double timedSumMs = 0.0, timedMaxMs = 0.0;
    std::chrono::steady_clock::time_point lastLog = std::chrono::steady_clock::now();

    ComPtr<ID3D12Resource> debugReadback;
    std::uint64_t debugReadbackFence = 0;
    bool debugReadbackLogged = false;

    void pollTimingAndDebug();
};

void FsrDx12Bridge::Impl::pollTimingAndDebug() {
    if (debugReadback && !debugReadbackLogged && fence->GetCompletedValue() >= debugReadbackFence) {
        debugReadbackLogged = true;
        fsr_dx12_util::logDebugReadbackR11(debugReadback.Get());
    }
    const auto now = std::chrono::steady_clock::now();
    if (timedDispatches > 0 && now - lastLog >= std::chrono::seconds(10)) {
        EVR_LOG("%s: last 10 s: %llu GPU dispatches, avg %.2f ms/eye, max %.2f ms/eye", kTag,
                static_cast<unsigned long long>(timedDispatches), timedSumMs / timedDispatches, timedMaxMs);
        timedDispatches = 0;
        timedSumMs = 0.0;
        timedMaxMs = 0.0;
        lastLog = now;
    }
}

FsrDx12Bridge::FsrDx12Bridge() : impl_(std::make_unique<Impl>()) {}
FsrDx12Bridge::~FsrDx12Bridge() {
    shutdown();
}

bool FsrDx12Bridge::canLocateDlls(const std::wstring& searchDir) {
    return fsr_dx12_util::canLocateDx12LoaderDll(searchDir);
}

bool FsrDx12Bridge::init(const std::uint8_t luid[8],
                         bool luidValid,
                         const fsr::FsrOptions& options,
                         const std::wstring& searchDir) {
    std::lock_guard lock(impl_->mutex);
    if (impl_->ready) {
        return true;
    }
    impl_->options = options;
    if (!fsr_dx12_util::loadDx12FfxLoader(searchDir, impl_->loader)) {
        return false;
    }

    ComPtr<IDXGIFactory4> factory;
    if (FAILED(CreateDXGIFactory1(IID_PPV_ARGS(&factory)))) {
        return false;
    }
    ComPtr<IDXGIAdapter1> adapter;
    if (luidValid) {
        LUID dxLuid{};
        std::memcpy(&dxLuid, luid, sizeof(dxLuid));
        factory->EnumAdapterByLuid(dxLuid, IID_PPV_ARGS(&adapter));
    }
    if (!adapter) {
        for (UINT i = 0; factory->EnumAdapters1(i, &adapter) == S_OK; ++i) {
            DXGI_ADAPTER_DESC1 desc{};
            adapter->GetDesc1(&desc);
            if ((desc.Flags & DXGI_ADAPTER_FLAG_SOFTWARE) == 0 && desc.VendorId == 0x1002) {
                break;
            }
            adapter.Reset();
        }
    }
    if (!adapter ||
        FAILED(D3D12CreateDevice(adapter.Get(), D3D_FEATURE_LEVEL_12_0, IID_PPV_ARGS(&impl_->device)))) {
        EVR_LOG("%s: D3D12CreateDevice failed", kTag);
        return false;
    }

    D3D12_COMMAND_QUEUE_DESC qd{};
    qd.Type = D3D12_COMMAND_LIST_TYPE_DIRECT;
    if (FAILED(impl_->device->CreateCommandQueue(&qd, IID_PPV_ARGS(&impl_->queue)))) {
        return false;
    }
    impl_->queue->GetTimestampFrequency(&impl_->timestampFreq);
    if (FAILED(impl_->device->CreateFence(0, D3D12_FENCE_FLAG_SHARED, IID_PPV_ARGS(&impl_->fence)))) {
        return false;
    }
    impl_->fenceEvent = CreateEventW(nullptr, FALSE, FALSE, nullptr);

    for (std::uint32_t i = 0; i < kCmdRings; ++i) {
        if (FAILED(impl_->device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT,
                                                         IID_PPV_ARGS(&impl_->allocs[i])))) {
            return false;
        }
    }
    if (FAILED(impl_->device->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, impl_->allocs[0].Get(),
                                                nullptr, IID_PPV_ARGS(&impl_->cmd)))) {
        return false;
    }
    impl_->cmd->Close();

    D3D12_QUERY_HEAP_DESC qhd{};
    qhd.Type = D3D12_QUERY_HEAP_TYPE_TIMESTAMP;
    qhd.Count = kCmdRings * 2;
    impl_->device->CreateQueryHeap(&qhd, IID_PPV_ARGS(&impl_->queryHeap));
    D3D12_HEAP_PROPERTIES rhp{D3D12_HEAP_TYPE_READBACK};
    D3D12_RESOURCE_DESC rrd{};
    rrd.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
    rrd.Width = kCmdRings * 2 * sizeof(UINT64);
    rrd.Height = 1;
    rrd.DepthOrArraySize = 1;
    rrd.MipLevels = 1;
    rrd.SampleDesc.Count = 1;
    rrd.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
    impl_->device->CreateCommittedResource(&rhp, D3D12_HEAP_FLAG_NONE, &rrd, D3D12_RESOURCE_STATE_COPY_DEST,
                                           nullptr, IID_PPV_ARGS(&impl_->timestampReadback));

    fsr_dx12_util::initScratchPool(impl_->device.Get());

    impl_->versions.clear();
    if (impl_->loader.query) {
        ffxQueryDescGetVersions q{};
        q.header.type = FFX_API_QUERY_DESC_TYPE_GET_VERSIONS;
        q.createDescType = FFX_API_CREATE_CONTEXT_DESC_TYPE_UPSCALE;
        q.device = impl_->device.Get();
        std::uint64_t cnt = 0;
        q.outputCount = &cnt;
        if (impl_->loader.query(nullptr, &q.header) == FFX_API_RETURN_OK && cnt > 0) {
            std::vector<std::uint64_t> ids(cnt);
            std::vector<const char*> names(cnt);
            q.versionIds = ids.data();
            q.versionNames = names.data();
            if (impl_->loader.query(nullptr, &q.header) == FFX_API_RETURN_OK) {
                for (std::uint64_t i = 0; i < cnt; ++i) {
                    impl_->versions.emplace_back(ids[i], names[i] ? names[i] : "?");
                }
            }
        }
    }

    impl_->ready = true;
    EVR_LOG("%s: DX12 interop bridge ready (requested model: %s)", kTag, fsr::modelName(options.model));
    return true;
}

void FsrDx12Bridge::shutdown() {
    std::lock_guard lock(impl_->mutex);
    if (!impl_->ready)
        return;
    if (impl_->queue && impl_->fence && impl_->fenceEvent) {
        const std::uint64_t waitVal =
            std::max(impl_->fence->GetCompletedValue(), impl_->maxSignaledFence) + 1;
        impl_->queue->Signal(impl_->fence.Get(), waitVal);
        impl_->maxSignaledFence = waitVal;
        if (impl_->fence->GetCompletedValue() < waitVal) {
            impl_->fence->SetEventOnCompletion(waitVal, impl_->fenceEvent);
            WaitForSingleObject(impl_->fenceEvent, 2000);
        }
    }
    for (auto& [k, handle] : impl_->contexts) {
        if (handle && impl_->loader.destroy)
            impl_->loader.destroy(&handle, nullptr);
    }
    impl_->contexts.clear();
    fsr_dx12_util::shutdownScratchPool();
    for (auto& s : impl_->slots) {
        s.color.Reset();
        s.depth.Reset();
        s.mv.Reset();
        s.output.Reset();
    }
    impl_->debugReadback.Reset();
    impl_->timestampReadback.Reset();
    impl_->queryHeap.Reset();
    impl_->cmd.Reset();
    for (auto& a : impl_->allocs)
        a.Reset();
    impl_->fence.Reset();
    if (impl_->fenceEvent)
        CloseHandle(impl_->fenceEvent);
    impl_->fenceEvent = nullptr;
    impl_->queue.Reset();
    impl_->device.Reset();
    impl_->ready = false;
}

bool FsrDx12Bridge::isReady() const {
    return impl_->ready;
}
std::uint64_t FsrDx12Bridge::completedFenceValue() const {
    return impl_->fence ? impl_->fence->GetCompletedValue() : 0;
}
void FsrDx12Bridge::waitForFenceValue(std::uint64_t value, std::uint32_t timeoutMs) const {
    if (!impl_->fence || !impl_->fenceEvent || value == 0)
        return;
    if (impl_->fence->GetCompletedValue() < value) {
        impl_->fence->SetEventOnCompletion(value, impl_->fenceEvent);
        WaitForSingleObject(impl_->fenceEvent, timeoutMs);
    }
}

bool FsrDx12Bridge::createContext(std::uint32_t renderW,
                                  std::uint32_t renderH,
                                  std::uint32_t outW,
                                  std::uint32_t outH,
                                  std::uint32_t ffxFlags,
                                  std::uint64_t& outContextKey,
                                  std::string& outProviderName,
                                  std::uint64_t& outVersionId) {
    std::lock_guard lock(impl_->mutex);
    if (!impl_->ready)
        return false;
    fsr_dx12_util::beginContextCreateScope();

    ffxCreateBackendDX12AllocationCallbacksDesc allocDesc{};
    allocDesc.header.type = FFX_API_CREATE_CONTEXT_DESC_TYPE_BACKEND_DX12_ALLOCATION_CALLBACKS;
    allocDesc.pfnFfxResourceAllocator = &fsr_dx12_util::allocateResource;
    allocDesc.pfnFfxResourceDeallocator = &fsr_dx12_util::freeResource;

    ffxOverrideVersion overrideDesc{};
    ffxCreateContextDescUpscaleVersion verDesc{};
    verDesc.header.type = FFX_API_CREATE_CONTEXT_DESC_TYPE_UPSCALE_VERSION;
    verDesc.header.pNext = &allocDesc.header;
    verDesc.version = FFX_UPSCALER_VERSION;
    if (impl_->options.model == fsr::FsrModel::Fsr4 || impl_->options.model == fsr::FsrModel::Fsr3) {
        const char* prefix = impl_->options.model == fsr::FsrModel::Fsr3 ? "3.1" : "4.";
        for (const auto& [vid, vname] : impl_->versions) {
            if (vname.rfind(prefix, 0) == 0) {
                overrideDesc.header.type = FFX_API_DESC_TYPE_OVERRIDE_VERSION;
                overrideDesc.header.pNext = &allocDesc.header;
                overrideDesc.versionId = vid;
                verDesc.header.pNext = &overrideDesc.header;
                break;
            }
        }
    }

    ffxCreateBackendDX12Desc backendDesc{};
    backendDesc.header.type = FFX_API_CREATE_CONTEXT_DESC_TYPE_BACKEND_DX12;
    backendDesc.header.pNext = &verDesc.header;
    backendDesc.device = impl_->device.Get();

    ffxCreateContextDescUpscale createDesc{};
    createDesc.header.type = FFX_API_CREATE_CONTEXT_DESC_TYPE_UPSCALE;
    createDesc.header.pNext = &backendDesc.header;
    createDesc.flags = ffxFlags;
    createDesc.maxRenderSize = {renderW, renderH};
    createDesc.maxUpscaleSize = {outW, outH};

    ffxContext ctx = nullptr;
    const ffxReturnCode_t rc = impl_->loader.create(&ctx, &createDesc.header, nullptr);
    if (rc != FFX_API_RETURN_OK || !ctx) {
        EVR_LOG("%s: DX12 ffxCreateContext(%ux%u -> %ux%u) failed: rc=%u", kTag, renderW, renderH, outW, outH,
                static_cast<unsigned>(rc));
        return false;
    }

    ffxQueryGetProviderVersion pv{};
    pv.header.type = FFX_API_QUERY_DESC_TYPE_GET_PROVIDER_VERSION;
    if (impl_->loader.query(&ctx, &pv.header) == FFX_API_RETURN_OK) {
        outVersionId = pv.versionId;
        outProviderName = pv.versionName ? pv.versionName : "?";
    }
    double vramMiB = 0.0;
    FfxApiEffectMemoryUsage mu{};
    ffxQueryDescUpscaleGetGPUMemoryUsage mq{};
    mq.header.type = FFX_API_QUERY_DESC_TYPE_UPSCALE_GPU_MEMORY_USAGE;
    mq.gpuMemoryUsageUpscaler = &mu;
    if (impl_->loader.query(&ctx, &mq.header) == FFX_API_RETURN_OK) {
        vramMiB = static_cast<double>(mu.totalUsageInBytes) / 1048576.0;
    }
    outContextKey = impl_->nextContextKey++;
    impl_->contexts[outContextKey] = ctx;
    EVR_LOG("%s: context %llu created (%ux%u -> %ux%u, model=%s, provider=%s 0x%016llx, vram=%.1f MiB)", kTag,
            static_cast<unsigned long long>(outContextKey), renderW, renderH, outW, outH,
            fsr::modelName(impl_->options.model), outProviderName.c_str(),
            static_cast<unsigned long long>(outVersionId), vramMiB);
    return true;
}

void FsrDx12Bridge::destroyContext(std::uint64_t contextKey) {
    std::lock_guard lock(impl_->mutex);
    const auto it = impl_->contexts.find(contextKey);
    if (it == impl_->contexts.end()) {
        return;
    }
    if (it->second && impl_->loader.destroy) {
        impl_->loader.destroy(&it->second, nullptr);
    }
    impl_->contexts.erase(it);
}

bool FsrDx12Bridge::ensureSlots(std::uint32_t maxRenderW,
                                std::uint32_t maxRenderH,
                                std::uint32_t maxMvW,
                                std::uint32_t maxMvH,
                                std::uint32_t maxOutW,
                                std::uint32_t maxOutH,
                                bool& outRebuilt,
                                FsrDx12SlotSet& outHandles) {
    std::lock_guard lock(impl_->mutex);
    outRebuilt = false;
    outHandles = {};
    if (!impl_->ready)
        return false;
    if (maxRenderW <= impl_->slotRenderW && maxRenderH <= impl_->slotRenderH && maxMvW <= impl_->slotMvW &&
        maxMvH <= impl_->slotMvH && maxOutW <= impl_->slotOutW && maxOutH <= impl_->slotOutH &&
        impl_->slots[0].color) {
        return true;
    }

    const std::uint32_t rw = std::max(maxRenderW, impl_->slotRenderW);
    const std::uint32_t rh = std::max(maxRenderH, impl_->slotRenderH);
    const std::uint32_t mw = std::max(maxMvW, impl_->slotMvW);
    const std::uint32_t mh = std::max(maxMvH, impl_->slotMvH);
    const std::uint32_t ow = std::max(maxOutW, impl_->slotOutW);
    const std::uint32_t oh = std::max(maxOutH, impl_->slotOutH);

    // Drain any in-flight DX12 dispatches using the old slots.
    const std::uint64_t curDone = impl_->fence->GetCompletedValue();
    std::uint64_t maxDone = curDone;
    for (const auto val : impl_->allocDoneVals)
        maxDone = std::max(maxDone, val);
    if (curDone < maxDone) {
        impl_->fence->SetEventOnCompletion(maxDone, impl_->fenceEvent);
        WaitForSingleObject(impl_->fenceEvent, 2000);
    }

    const auto failClose = [&]() {
        if (outHandles.fenceHandle)
            CloseHandle(outHandles.fenceHandle);
        for (const auto& sl : outHandles.slots) {
            if (sl.color)
                CloseHandle(sl.color);
            if (sl.depth)
                CloseHandle(sl.depth);
            if (sl.mv)
                CloseHandle(sl.mv);
            if (sl.output)
                CloseHandle(sl.output);
        }
        outHandles = {};
        return false;
    };

    for (std::uint32_t i = 0; i < kFsrDx12InteropSlots; ++i) {
        auto& s = impl_->slots[i];
        s.color.Reset();
        s.depth.Reset();
        s.mv.Reset();
        s.output.Reset();
        auto& h = outHandles.slots[i];
        h.dxgiColorFormat = DXGI_FORMAT_R11G11B10_FLOAT;
        h.dxgiOutputFormat = DXGI_FORMAT_R11G11B10_FLOAT;
        if (!fsr_dx12_util::createSharedTexture2D(impl_->device.Get(), rw, rh, DXGI_FORMAT_R11G11B10_FLOAT,
                                                  s.color.GetAddressOf(), h.color) ||
            !fsr_dx12_util::createSharedTexture2D(impl_->device.Get(), rw, rh, DXGI_FORMAT_R32_FLOAT,
                                                  s.depth.GetAddressOf(), h.depth) ||
            !fsr_dx12_util::createSharedTexture2D(impl_->device.Get(), mw, mh, DXGI_FORMAT_R16G16_FLOAT,
                                                  s.mv.GetAddressOf(), h.mv) ||
            !fsr_dx12_util::createSharedTexture2D(impl_->device.Get(), ow, oh, DXGI_FORMAT_R11G11B10_FLOAT,
                                                  s.output.GetAddressOf(), h.output)) {
            EVR_LOG("%s: shared D3D12 texture allocation failed on slot %u", kTag, i);
            return failClose();
        }
    }
    if (!fsr_dx12_util::createSharedFenceHandle(impl_->device.Get(), impl_->fence.Get(),
                                                outHandles.fenceHandle)) {
        EVR_LOG("%s: shared D3D12 fence handle creation failed", kTag);
        return failClose();
    }

    impl_->slotRenderW = outHandles.renderW = rw;
    impl_->slotRenderH = outHandles.renderH = rh;
    impl_->slotMvW = outHandles.mvW = mw;
    impl_->slotMvH = outHandles.mvH = mh;
    impl_->slotOutW = outHandles.outW = ow;
    impl_->slotOutH = outHandles.outH = oh;
    outRebuilt = true;
    EVR_LOG("%s: built %u shared interop slots (render %ux%u, mv %ux%u, out %ux%u)", kTag,
            kFsrDx12InteropSlots, rw, rh, mw, mh, ow, oh);
    return true;
}

bool FsrDx12Bridge::execute(const FsrDx12DispatchParams& p) {
    std::lock_guard lock(impl_->mutex);
    const auto relayFenceOnError = [&]() {
        if (impl_->queue && impl_->fence && p.signalFenceValue > 0) {
            if (p.waitFenceValue > 0) {
                impl_->queue->Wait(impl_->fence.Get(), p.waitFenceValue);
            }
            impl_->queue->Signal(impl_->fence.Get(), p.signalFenceValue);
            impl_->maxSignaledFence = std::max(impl_->maxSignaledFence, p.signalFenceValue);
        }
    };
    const auto it = impl_->contexts.find(p.contextKey);
    if (!impl_->ready || it == impl_->contexts.end() || p.slotIndex >= kFsrDx12InteropSlots) {
        relayFenceOnError();
        return false;
    }
    const Impl::SlotRes& slot = impl_->slots[p.slotIndex];
    if (!slot.color || !slot.depth || !slot.mv || !slot.output) {
        relayFenceOnError();
        return false;
    }

    impl_->pollTimingAndDebug();

    const std::uint32_t ring = impl_->nextAlloc;
    impl_->nextAlloc = (impl_->nextAlloc + 1) % kCmdRings;
    const std::uint64_t prevVal = impl_->allocDoneVals[ring];
    if (prevVal > 0 && impl_->fence->GetCompletedValue() < prevVal) {
        impl_->fence->SetEventOnCompletion(prevVal, impl_->fenceEvent);
        WaitForSingleObject(impl_->fenceEvent, 2000);
    }
    if (prevVal > 0 && impl_->timestampReadback && impl_->timestampFreq > 0) {
        UINT64* ts = nullptr;
        D3D12_RANGE range{ring * 2 * sizeof(UINT64), (ring * 2 + 2) * sizeof(UINT64)};
        if (SUCCEEDED(impl_->timestampReadback->Map(0, &range, reinterpret_cast<void**>(&ts))) && ts) {
            const UINT64 t0 = ts[ring * 2];
            const UINT64 t1 = ts[ring * 2 + 1];
            if (t1 >= t0) {
                const double ms =
                    static_cast<double>(t1 - t0) * 1000.0 / static_cast<double>(impl_->timestampFreq);
                impl_->timedSumMs += ms;
                impl_->timedMaxMs = std::max(impl_->timedMaxMs, ms);
                ++impl_->timedDispatches;
            }
            D3D12_RANGE empty{0, 0};
            impl_->timestampReadback->Unmap(0, &empty);
        }
    }

    if (FAILED(impl_->allocs[ring]->Reset()) ||
        FAILED(impl_->cmd->Reset(impl_->allocs[ring].Get(), nullptr))) {
        relayFenceOnError();
        return false;
    }

    auto bar = [](ID3D12Resource* r, D3D12_RESOURCE_STATES before, D3D12_RESOURCE_STATES after) {
        D3D12_RESOURCE_BARRIER b{};
        b.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
        b.Transition.pResource = r;
        b.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
        b.Transition.StateBefore = before;
        b.Transition.StateAfter = after;
        return b;
    };

    std::vector<D3D12_RESOURCE_BARRIER> pre = {
        bar(slot.color.Get(), D3D12_RESOURCE_STATE_COMMON, D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE),
        bar(slot.depth.Get(), D3D12_RESOURCE_STATE_COMMON, D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE),
        bar(slot.mv.Get(), D3D12_RESOURCE_STATE_COMMON, D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE),
        bar(slot.output.Get(), D3D12_RESOURCE_STATE_COMMON, D3D12_RESOURCE_STATE_UNORDERED_ACCESS),
    };
    if (fsr_dx12_util::isScratchSharedActive()) {
        D3D12_RESOURCE_BARRIER uav{};
        uav.Type = D3D12_RESOURCE_BARRIER_TYPE_UAV;
        pre.push_back(uav);
    }
    impl_->cmd->ResourceBarrier(static_cast<UINT>(pre.size()), pre.data());
    if (impl_->queryHeap) {
        impl_->cmd->EndQuery(impl_->queryHeap.Get(), D3D12_QUERY_TYPE_TIMESTAMP, ring * 2);
    }

    ffxDispatchDescUpscale dd{};
    dd.header.type = FFX_API_DISPATCH_DESC_TYPE_UPSCALE;
    dd.commandList = impl_->cmd.Get();
    dd.color = ffxApiGetResourceDX12(slot.color.Get(), FFX_API_RESOURCE_STATE_COMPUTE_READ);
    dd.depth = ffxApiGetResourceDX12(slot.depth.Get(), FFX_API_RESOURCE_STATE_COMPUTE_READ);
    dd.motionVectors = ffxApiGetResourceDX12(slot.mv.Get(), FFX_API_RESOURCE_STATE_COMPUTE_READ);
    dd.output = ffxApiGetResourceDX12(slot.output.Get(), FFX_API_RESOURCE_STATE_UNORDERED_ACCESS);
    dd.jitterOffset = {p.jitterX, p.jitterY};
    dd.motionVectorScale = {p.mvScaleX, p.mvScaleY};
    dd.renderSize = {p.renderW, p.renderH};
    dd.upscaleSize = {p.outW, p.outH};
    dd.enableSharpening = p.sharpening;
    dd.sharpness = p.sharpness;
    dd.frameTimeDelta = p.frameMs;
    dd.preExposure = p.preExposure > 0.0f ? p.preExposure : 1.0f;
    dd.reset = p.reset;
    dd.cameraNear = p.depthInverted ? 10000.0f : 0.08f;
    dd.cameraFar = p.depthInverted ? 0.08f : 10000.0f;
    dd.cameraFovAngleVertical = 1.5708f;
    dd.viewSpaceToMetersFactor = 1.0f;

    const ffxReturnCode_t rc = impl_->loader.dispatch(&it->second, &dd.header);

    if (impl_->queryHeap && impl_->timestampReadback) {
        impl_->cmd->EndQuery(impl_->queryHeap.Get(), D3D12_QUERY_TYPE_TIMESTAMP, ring * 2 + 1);
        impl_->cmd->ResolveQueryData(impl_->queryHeap.Get(), D3D12_QUERY_TYPE_TIMESTAMP, ring * 2, 2,
                                     impl_->timestampReadback.Get(), ring * 2 * sizeof(UINT64));
    }

    ++impl_->dispatchCount;
    const bool captureDebug = fsr_dx12_util::debugReadbackRequested() && !impl_->debugReadback &&
                              impl_->dispatchCount == 120 && p.outW >= 32 && p.outH >= 32;
    D3D12_RESOURCE_BARRIER post[4] = {
        bar(slot.color.Get(), D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE, D3D12_RESOURCE_STATE_COMMON),
        bar(slot.depth.Get(), D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE, D3D12_RESOURCE_STATE_COMMON),
        bar(slot.mv.Get(), D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE, D3D12_RESOURCE_STATE_COMMON),
        bar(slot.output.Get(), D3D12_RESOURCE_STATE_UNORDERED_ACCESS,
            captureDebug ? D3D12_RESOURCE_STATE_COPY_SOURCE : D3D12_RESOURCE_STATE_COMMON),
    };
    impl_->cmd->ResourceBarrier(4, post);

    if (captureDebug) {
        if (fsr_dx12_util::recordDebugReadbackCenterR11(impl_->device.Get(), impl_->cmd.Get(),
                                                        slot.output.Get(), p.outW, p.outH,
                                                        impl_->debugReadback.GetAddressOf())) {
            impl_->debugReadbackFence = p.signalFenceValue;
        }
        const auto toCommon =
            bar(slot.output.Get(), D3D12_RESOURCE_STATE_COPY_SOURCE, D3D12_RESOURCE_STATE_COMMON);
        impl_->cmd->ResourceBarrier(1, &toCommon);
    }

    if (FAILED(impl_->cmd->Close())) {
        relayFenceOnError();
        return false;
    }

    if (p.waitFenceValue > 0) {
        impl_->queue->Wait(impl_->fence.Get(), p.waitFenceValue);
    }
    ID3D12CommandList* list[] = {impl_->cmd.Get()};
    impl_->queue->ExecuteCommandLists(1, list);
    if (p.signalFenceValue > 0) {
        impl_->queue->Signal(impl_->fence.Get(), p.signalFenceValue);
        impl_->maxSignaledFence = std::max(impl_->maxSignaledFence, p.signalFenceValue);
    }
    impl_->allocDoneVals[ring] = p.signalFenceValue;
    return rc == FFX_API_RETURN_OK;
}

} // namespace evr::vkcore
