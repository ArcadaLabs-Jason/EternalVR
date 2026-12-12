#include "vkcore/fsr_dx12_scratch.hpp"

#include "vkcore/log.hpp"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstddef>
#include <filesystem>
#include <iterator>
#include <mutex>
#include <vector>

namespace evr::vkcore::fsr_dx12_util {

namespace {

constexpr const char* kTag = "fsr-dx12";
constexpr wchar_t kLoaderDll[] = L"amd_fidelityfx_loader_dx12.dll";
constexpr wchar_t kUpscalerDll[] = L"amd_fidelityfx_upscaler_dx12.dll";
constexpr UINT64 kMinSharedScratchBytes = 32ull * 1024 * 1024;

std::filesystem::path selfDirectory() {
    HMODULE self = nullptr;
    if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
                                GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                            reinterpret_cast<LPCWSTR>(&selfDirectory), &self) ||
        !self) {
        return {};
    }
    wchar_t path[MAX_PATH * 2] = {};
    const DWORD len = GetModuleFileNameW(self, path, static_cast<DWORD>(std::size(path)));
    return (len > 0 && len < std::size(path)) ? std::filesystem::path(path).parent_path()
                                              : std::filesystem::path{};
}

struct Entry {
    UINT64 width = 0;
    D3D12_RESOURCE_FLAGS flags = D3D12_RESOURCE_FLAG_NONE;
    D3D12_HEAP_TYPE heap = D3D12_HEAP_TYPE_DEFAULT;
    ID3D12Resource* resource = nullptr;
    int refs = 0;
    std::uint64_t lastCtxId = 0;
};

struct State {
    std::mutex mutex;
    ID3D12Device* device = nullptr;
    std::vector<Entry> entries;
    std::atomic<bool> sharedActive{false};
};

State& state() {
    static State& s = *new State;
    return s;
}

thread_local std::uint64_t t_createId = 0;
std::atomic<std::uint64_t> g_nextCreateId{1};

float unpackUf11(std::uint32_t bits) {
    const std::uint32_t e = (bits >> 6) & 0x1Fu;
    const std::uint32_t m = bits & 0x3Fu;
    if (e == 0) {
        return m ? std::ldexp(static_cast<float>(m) / 64.0f, -14) : 0.0f;
    }
    if (e == 31) {
        return m ? NAN : INFINITY;
    }
    return std::ldexp(1.0f + static_cast<float>(m) / 64.0f, static_cast<int>(e) - 15);
}

float unpackUf10(std::uint32_t bits) {
    const std::uint32_t e = (bits >> 5) & 0x1Fu;
    const std::uint32_t m = bits & 0x1Fu;
    if (e == 0) {
        return m ? std::ldexp(static_cast<float>(m) / 32.0f, -14) : 0.0f;
    }
    if (e == 31) {
        return m ? NAN : INFINITY;
    }
    return std::ldexp(1.0f + static_cast<float>(m) / 32.0f, static_cast<int>(e) - 15);
}

} // namespace

void initScratchPool(ID3D12Device* device) {
    State& s = state();
    std::lock_guard lock(s.mutex);
    s.device = device;
    s.entries.clear();
    s.sharedActive.store(false, std::memory_order_release);
}

void shutdownScratchPool() {
    State& s = state();
    std::lock_guard lock(s.mutex);
    s.entries.clear();
    s.device = nullptr;
    s.sharedActive.store(false, std::memory_order_release);
}

bool isScratchSharedActive() {
    return state().sharedActive.load(std::memory_order_acquire);
}

void beginContextCreateScope() {
    t_createId = g_nextCreateId.fetch_add(1, std::memory_order_relaxed);
}

ffxReturnCode_t allocateResource(std::uint32_t,
                                 D3D12_RESOURCE_STATES initialState,
                                 const D3D12_HEAP_PROPERTIES* heapProps,
                                 const D3D12_RESOURCE_DESC* desc,
                                 const FfxApiResourceDescription*,
                                 const D3D12_CLEAR_VALUE* clearVal,
                                 ID3D12Resource** outResource) {
    State& s = state();
    if (!s.device || !heapProps || !desc || !outResource) {
        return FFX_API_RETURN_ERROR_PARAMETER;
    }
    if (desc->Dimension == D3D12_RESOURCE_DIMENSION_BUFFER &&
        (desc->Flags & D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS) != 0 &&
        desc->Width >= kMinSharedScratchBytes) {
        std::lock_guard lock(s.mutex);
        for (Entry& e : s.entries) {
            if (e.width == desc->Width && e.flags == desc->Flags && e.heap == heapProps->Type &&
                e.lastCtxId != t_createId) {
                e.resource->AddRef();
                ++e.refs;
                e.lastCtxId = t_createId;
                s.sharedActive.store(true, std::memory_order_release);
                *outResource = e.resource;
                EVR_LOG("%s: sharing %.1f MiB DX12 transient UAV scratch across stereo eyes (refs=%d)", kTag,
                        static_cast<double>(desc->Width) / 1048576.0, e.refs);
                return FFX_API_RETURN_OK;
            }
        }
        ID3D12Resource* res = nullptr;
        const HRESULT hr = s.device->CreateCommittedResource(heapProps, D3D12_HEAP_FLAG_NONE, desc,
                                                             initialState, clearVal, IID_PPV_ARGS(&res));
        if (FAILED(hr) || !res) {
            return FFX_API_RETURN_ERROR;
        }
        s.entries.push_back({desc->Width, desc->Flags, heapProps->Type, res, 1, t_createId});
        *outResource = res;
        return FFX_API_RETURN_OK;
    }
    const HRESULT hr = s.device->CreateCommittedResource(heapProps, D3D12_HEAP_FLAG_NONE, desc, initialState,
                                                         clearVal, IID_PPV_ARGS(outResource));
    return SUCCEEDED(hr) ? FFX_API_RETURN_OK : FFX_API_RETURN_ERROR;
}

ffxReturnCode_t freeResource(std::uint32_t, ID3D12Resource* resource) {
    if (!resource) {
        return FFX_API_RETURN_OK;
    }
    State& s = state();
    {
        std::lock_guard lock(s.mutex);
        for (auto it = s.entries.begin(); it != s.entries.end(); ++it) {
            if (it->resource == resource) {
                if (--it->refs <= 0) {
                    s.entries.erase(it);
                }
                const bool anyShared = std::any_of(s.entries.begin(), s.entries.end(),
                                                   [](const Entry& e) { return e.refs > 1; });
                s.sharedActive.store(anyShared, std::memory_order_release);
                break;
            }
        }
    }
    resource->Release();
    return FFX_API_RETURN_OK;
}

bool debugReadbackRequested() {
    static const bool on = [] {
        std::wstring v;
        return readEnv(L"ETERNALVR_FSR_DEBUG_READBACK", v) && (v == L"1" || v == L"true");
    }();
    return on;
}

void logDebugReadbackR11(ID3D12Resource* readbackBuf) {
    void* mapped = nullptr;
    const D3D12_RANGE r{0, 16 * 256};
    if (!readbackBuf || FAILED(readbackBuf->Map(0, &r, &mapped)) || !mapped) {
        return;
    }
    const auto* px = static_cast<const std::uint32_t*>(mapped);
    std::size_t finite = 0, nonZero = 0;
    double sr = 0, sg = 0, sb = 0;
    float maxV = 0.0f;
    for (std::size_t row = 0; row < 16; ++row) {
        for (std::size_t col = 0; col < 16; ++col) {
            const std::uint32_t v = px[row * 64 + col];
            const float cr = unpackUf11(v & 0x7FFu);
            const float cg = unpackUf11((v >> 11) & 0x7FFu);
            const float cb = unpackUf10((v >> 22) & 0x3FFu);
            if (std::isfinite(cr) && std::isfinite(cg) && std::isfinite(cb)) {
                ++finite;
                if (cr > 0.0f || cg > 0.0f || cb > 0.0f) {
                    ++nonZero;
                }
                sr += cr;
                sg += cg;
                sb += cb;
                maxV = std::max({maxV, cr, cg, cb});
            }
        }
    }
    const double d = finite ? static_cast<double>(finite) : 1.0;
    EVR_LOG("%s: debug readback center 16x16: finite=%zu/256 nonZero=%zu/256 mean=(%.3f,%.3f,%.3f) max=%.2f",
            kTag, finite, nonZero, sr / d, sg / d, sb / d, maxV);
    const D3D12_RANGE empty{0, 0};
    readbackBuf->Unmap(0, &empty);
}

bool createSharedTexture2D(ID3D12Device* device,
                           std::uint32_t width,
                           std::uint32_t height,
                           DXGI_FORMAT format,
                           ID3D12Resource** outResource,
                           HANDLE& outHandle) {
    if (!device || !outResource) {
        return false;
    }
    D3D12_HEAP_PROPERTIES hp{D3D12_HEAP_TYPE_DEFAULT};
    D3D12_RESOURCE_DESC rd{};
    rd.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
    rd.Width = width;
    rd.Height = height;
    rd.DepthOrArraySize = 1;
    rd.MipLevels = 1;
    rd.Format = format;
    rd.SampleDesc.Count = 1;
    rd.Layout = D3D12_TEXTURE_LAYOUT_UNKNOWN;
    rd.Flags = D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS;
    HRESULT hr = device->CreateCommittedResource(
        &hp, D3D12_HEAP_FLAG_SHARED, &rd, D3D12_RESOURCE_STATE_COMMON, nullptr, IID_PPV_ARGS(outResource));
    if (FAILED(hr) || !*outResource) {
        return false;
    }
    hr = device->CreateSharedHandle(*outResource, nullptr, GENERIC_ALL, nullptr, &outHandle);
    return SUCCEEDED(hr);
}

bool createSharedFenceHandle(ID3D12Device* device, ID3D12Fence* fence, HANDLE& outHandle) {
    outHandle = nullptr;
    if (!device || !fence) {
        return false;
    }
    return SUCCEEDED(device->CreateSharedHandle(fence, nullptr, GENERIC_ALL, nullptr, &outHandle)) &&
           outHandle != nullptr;
}

bool recordDebugReadbackCenterR11(ID3D12Device* device,
                                  ID3D12GraphicsCommandList* cmd,
                                  ID3D12Resource* srcOutput,
                                  std::uint32_t outW,
                                  std::uint32_t outH,
                                  ID3D12Resource** outReadback) {
    if (!device || !cmd || !srcOutput || !outReadback) {
        return false;
    }
    D3D12_HEAP_PROPERTIES rhp{D3D12_HEAP_TYPE_READBACK};
    D3D12_RESOURCE_DESC rrd{};
    rrd.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
    rrd.Width = 16 * 256;
    rrd.Height = 1;
    rrd.DepthOrArraySize = 1;
    rrd.MipLevels = 1;
    rrd.SampleDesc.Count = 1;
    rrd.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
    if (FAILED(device->CreateCommittedResource(&rhp, D3D12_HEAP_FLAG_NONE, &rrd,
                                               D3D12_RESOURCE_STATE_COPY_DEST, nullptr,
                                               IID_PPV_ARGS(outReadback)))) {
        return false;
    }
    D3D12_TEXTURE_COPY_LOCATION srcLoc{}, dstLoc{};
    srcLoc.pResource = srcOutput;
    srcLoc.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
    dstLoc.pResource = *outReadback;
    dstLoc.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;
    dstLoc.PlacedFootprint.Footprint.Format = DXGI_FORMAT_R11G11B10_FLOAT;
    dstLoc.PlacedFootprint.Footprint.Width = 16;
    dstLoc.PlacedFootprint.Footprint.Height = 16;
    dstLoc.PlacedFootprint.Footprint.Depth = 1;
    dstLoc.PlacedFootprint.Footprint.RowPitch = 256;
    const D3D12_BOX box{outW / 2 - 8, outH / 2 - 8, 0, outW / 2 + 8, outH / 2 + 8, 1};
    cmd->CopyTextureRegion(&dstLoc, 0, 0, 0, &srcLoc, &box);
    return true;
}

bool canLocateDx12LoaderDll(const std::wstring& searchDir) {
    if (!searchDir.empty() && GetFileAttributesW((std::filesystem::path(searchDir) / kLoaderDll).c_str()) !=
                                  INVALID_FILE_ATTRIBUTES) {
        return true;
    }
    if (const auto sd = selfDirectory(); !sd.empty()) {
        return GetFileAttributesW((sd / kLoaderDll).c_str()) != INVALID_FILE_ATTRIBUTES;
    }
    return false;
}

bool loadDx12FfxLoader(const std::wstring& searchDir, Dx12FfxDllApi& outLoader) {
    std::vector<std::filesystem::path> dirs;
    if (!searchDir.empty()) {
        dirs.emplace_back(searchDir);
    }
    if (const auto sd = selfDirectory(); !sd.empty()) {
        dirs.push_back(sd);
    }
    auto loadOne = [](const std::filesystem::path& p, Dx12FfxDllApi& out) {
        HMODULE m = LoadLibraryExW(p.c_str(), nullptr, LOAD_WITH_ALTERED_SEARCH_PATH);
        if (!m) {
            return false;
        }
        out.mod = m;
        out.create = reinterpret_cast<PfnFfxCreateContext>(GetProcAddress(m, "ffxCreateContext"));
        out.destroy = reinterpret_cast<PfnFfxDestroyContext>(GetProcAddress(m, "ffxDestroyContext"));
        out.query = reinterpret_cast<PfnFfxQuery>(GetProcAddress(m, "ffxQuery"));
        out.dispatch = reinterpret_cast<PfnFfxDispatch>(GetProcAddress(m, "ffxDispatch"));
        return out.loaded();
    };
    for (const auto& dir : dirs) {
        const auto lp = dir / kLoaderDll;
        if (GetFileAttributesW(lp.c_str()) == INVALID_FILE_ATTRIBUTES) {
            continue;
        }
        // Preload the layer's upscaler DLL so the FidelityFX loader reuses it (lookup rule #1) instead of
        // picking an older copy in the game's executable directory.
        const auto up = dir / kUpscalerDll;
        if (GetFileAttributesW(up.c_str()) != INVALID_FILE_ATTRIBUTES) {
            LoadLibraryExW(up.c_str(), nullptr, LOAD_WITH_ALTERED_SEARCH_PATH);
        }
        if (loadOne(lp, outLoader)) {
            EVR_LOG("%s: loaded FidelityFX DX12 loader from '%ls'", kTag, dir.c_str());
            return true;
        }
    }
    EVR_LOG("%s: could not locate %ls", kTag, kLoaderDll);
    return false;
}

} // namespace evr::vkcore::fsr_dx12_util
