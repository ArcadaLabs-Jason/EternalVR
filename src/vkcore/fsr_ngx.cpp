#include "vkcore/fsr_ngx.hpp"

#include "features/fsr/fsr_config.hpp"
#include "vkcore/fsr_backend.hpp"
#include "vkcore/fsr_cmd_split.hpp"
#include "vkcore/fsr_dx12_bridge.hpp"
#include "vkcore/fsr_dx12_vk_interop.hpp"
#include "vkcore/fsr_ngx_hooks.hpp"
#include "vkcore/fsr_ngx_params.hpp"
#include "vkcore/fsr_vk_color_clamp.hpp"
#include "vkcore/game_code.hpp"
#include "vkcore/log.hpp"
#include "vkcore/mp_guard.hpp"
#include "vkcore/seh_filter.hpp"
#include "vkcore/taa_hooks.hpp"
#include "vkcore/view_slots.hpp"
#include "vkcore/window_timing.hpp"

#include <windows.h>

#include <algorithm>
#include <atomic>
#include <cstdint>
#include <cstring>
#include <mutex>
#include <string>
#include <unordered_set>

namespace evr::vkcore {

namespace {

constexpr const char* kTag = "fsr-ngx";
constexpr int kNgxSuccess = 0x1;
constexpr int kNgxFail = static_cast<int>(0xBAD00000u);
constexpr int kFeatureSuperSampling = 1;
constexpr int kLoggedEvaluates = 8;
constexpr int kLoggedFailures = 20;

struct FsrFeatureHandle {
    unsigned int id = 0; // offset 0: read by taa_ngx.cpp and view_dlss.cpp
    bool useDx12 = false;
    bool needsClamp = true;
    std::uint64_t dx12ContextKey = 0;
    FsrContext context{};
    std::uint32_t renderW = 0;
    std::uint32_t renderH = 0;
    std::uint32_t outW = 0;
    std::uint32_t outH = 0;
    std::uint32_t ffxFlags = 0;
    std::uint64_t lastEvalMicros = 0;
};

std::mutex g_mutex;
DeviceData* g_deviceData = nullptr;
FsrBackend g_backend;
FsrDx12Bridge g_dx12Bridge;
FsrDx12VkInterop g_dx12Interop;
FsrVkColorClamp g_vkColorClamp;
fsr::FsrOptions g_options{};
std::wstring g_searchDir;
bool g_preferDx12Bridge = false;
std::atomic<bool> g_active{false};
std::atomic<unsigned int> g_nextFeatureId{1};
std::atomic<int> g_evalLogs{0};
std::atomic<int> g_failLogs{0};
std::unordered_set<FsrFeatureHandle*> g_features;

int optimalSettingsCallback(void* parameters) {
    ShimNgxParameters& p = ngxParamsFor(parameters);
    unsigned int width = 0, height = 0;
    int quality = 2;
    p.getUInt("Width", width);
    p.getUInt("Height", height);
    p.getInt("PerfQualityValue", quality);
    std::uint32_t rw = 0, rh = 0;
    g_backend.queryRenderSize(width, height, quality, rw, rh);
    p.setUInt("OutWidth", rw);
    p.setUInt("OutHeight", rh);
    p.setUInt("DLSS.Get.Dynamic.Max.Render.Width", rw);
    p.setUInt("DLSS.Get.Dynamic.Max.Render.Height", rh);
    p.setUInt("DLSS.Get.Dynamic.Min.Render.Width", rw);
    p.setUInt("DLSS.Get.Dynamic.Min.Render.Height", rh);
    p.setFloat("Sharpness", 0.0f);
    return kNgxSuccess;
}

PFN_vkGetDeviceProcAddr resolveTopLevelGdpa(VkInstance instance) {
    HMODULE vkMod = GetModuleHandleW(L"vulkan-1.dll");
    if (!vkMod)
        return nullptr;
    if (instance) {
        if (const auto gipa =
                reinterpret_cast<PFN_vkGetInstanceProcAddr>(GetProcAddress(vkMod, "vkGetInstanceProcAddr"))) {
            if (const auto gdpa =
                    reinterpret_cast<PFN_vkGetDeviceProcAddr>(gipa(instance, "vkGetDeviceProcAddr"))) {
                return gdpa;
            }
        }
    }
    return reinterpret_cast<PFN_vkGetDeviceProcAddr>(GetProcAddress(vkMod, "vkGetDeviceProcAddr"));
}

int initHook(unsigned long long,
             const wchar_t*,
             void* inInstance,
             void* inPhysicalDevice,
             void* inDevice,
             const void*,
             int) {
    auto inst = static_cast<VkInstance>(inInstance);
    auto pd = static_cast<VkPhysicalDevice>(inPhysicalDevice);
    auto dev = static_cast<VkDevice>(inDevice);
    const PFN_vkGetDeviceProcAddr gdpa = resolveTopLevelGdpa(inst);
    EVR_LOG("%s: NVSDK_NGX_VULKAN_Init(inst=%p, pd=%p, dev=%p, gdpa=%p)", kTag, inInstance, inPhysicalDevice,
            inDevice, reinterpret_cast<void*>(gdpa));
    if (!dev || !pd || !gdpa)
        return kNgxFail;

    bool vkFp8 = false;
    if (g_deviceData && g_deviceData->instance && g_deviceData->instance->vk.GetPhysicalDeviceFeatures2) {
        VkPhysicalDeviceShaderFloat8FeaturesEXT float8{
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_FLOAT8_FEATURES_EXT};
        VkPhysicalDeviceFeatures2 f2{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2, &float8};
        g_deviceData->instance->vk.GetPhysicalDeviceFeatures2(pd, &f2);
        vkFp8 = (float8.shaderFloat8 != VK_FALSE);
    }

    const bool vkOk = g_backend.init(dev, pd, gdpa, vkFp8, g_options, g_searchDir);
    bool dx12Ok = false;
    if (g_options.bridge != fsr::FsrBridgeMode::Vulkan && g_deviceData &&
        FsrDx12Bridge::canLocateDlls(g_searchDir)) {
        dx12Ok = g_dx12Bridge.init(g_deviceData->luid, g_deviceData->luidValid, g_options, g_searchDir) &&
                 g_dx12Interop.init(*g_deviceData);
    }
    if (g_deviceData) {
        g_vkColorClamp.init(*g_deviceData);
    }
    if (!vkOk && !dx12Ok) {
        EVR_LOG("%s: both Vulkan and DX12 FidelityFX backends failed to initialize", kTag);
        return kNgxFail;
    }
    g_preferDx12Bridge =
        fsr::shouldUseDx12Bridge(g_options.bridge, g_options.model, g_backend.isFp8Supported(), dx12Ok);
    EVR_LOG("%s: active upscaling path: %s (bridge=%s, model=%s, vkFp8=%s, dx12=%s)", kTag,
            g_preferDx12Bridge ? "DX12 bridge" : "native Vulkan", fsr::bridgeModeName(g_options.bridge),
            fsr::modelName(g_options.model), g_backend.isFp8Supported() ? "yes" : "no",
            dx12Ok ? "ready" : "off");
    return kNgxSuccess;
}

int shutdownHook() {
    std::lock_guard lock(g_mutex);
    for (FsrFeatureHandle* f : g_features) {
        if (f->dx12ContextKey)
            g_dx12Bridge.destroyContext(f->dx12ContextKey);
        if (f->context.handle)
            g_backend.destroyContext(f->context, false);
        delete f;
    }
    g_features.clear();
    return kNgxSuccess;
}

int getCapabilityParametersHook(void** out) {
    if (!out)
        return kNgxFail;
    *out = getCapabilityNgxParams(reinterpret_cast<void*>(&optimalSettingsCallback));
    return kNgxSuccess;
}

int allocateParametersHook(void** out) {
    if (!out)
        return kNgxFail;
    *out = allocateNgxParams(reinterpret_cast<void*>(&optimalSettingsCallback));
    return kNgxSuccess;
}

int destroyParametersHook(void* p) {
    destroyNgxParams(p);
    return kNgxSuccess;
}
int getScratchBufferSizeHook(int, const void*, std::size_t* s) {
    if (s)
        *s = 0;
    return kNgxSuccess;
}
int requiredExtensionsHook(unsigned int* oc, const char*** oe, unsigned int* dc, const char*** de) {
    if (oc)
        *oc = 0;
    if (oe)
        *oe = nullptr;
    if (dc)
        *dc = 0;
    if (de)
        *de = nullptr;
    return kNgxSuccess;
}

fsr::FsrModel effectiveModel() {
    return g_options.model;
}

int createFeatureCommon(int featureId, void* parameters, void** outHandle) {
    if (featureId != kFeatureSuperSampling || !parameters || !outHandle)
        return kNgxFail;
    const ShimNgxParameters& p = ngxParamsFor(parameters);
    unsigned int renderW = 0, renderH = 0, outW = 0, outH = 0;
    int flags = 0;
    p.getUInt("Width", renderW);
    p.getUInt("Height", renderH);
    p.getUInt("OutWidth", outW);
    p.getUInt("OutHeight", outH);
    p.getInt("DLSS.Feature.Create.Flags", flags);
    if (renderW == 0 || renderH == 0 || outW == 0 || outH == 0)
        return kNgxFail;

    const std::uint32_t ffxFlags = fsr::ngxCreateFlagsToFfxFlags(static_cast<std::uint32_t>(flags));
    auto* handle = new FsrFeatureHandle();
    handle->id = g_nextFeatureId.fetch_add(1, std::memory_order_relaxed);
    handle->renderW = renderW;
    handle->renderH = renderH;
    handle->outW = outW;
    handle->outH = outH;
    handle->ffxFlags = ffxFlags;

    if (g_preferDx12Bridge && g_dx12Bridge.isReady() && g_dx12Interop.isReady()) {
        const std::uint32_t dx12Flags = ffxFlags | fsr::kFfxEnableAutoExposure;
        std::string provName;
        std::uint64_t verId = 0;
        if (g_dx12Bridge.createContext(renderW, renderH, outW, outH, dx12Flags, handle->dx12ContextKey,
                                       provName, verId)) {
            const bool dispMv = (ffxFlags & fsr::kFfxEnableDisplayResMv) != 0;
            bool rebuilt = false;
            FsrDx12SlotSet slotSet{};
            if (g_dx12Bridge.ensureSlots(renderW, renderH, dispMv ? outW : renderW, dispMv ? outH : renderH,
                                         outW, outH, rebuilt, slotSet) &&
                (!rebuilt || g_dx12Interop.importSlots(slotSet))) {
                handle->useDx12 = true;
                handle->needsClamp = fsr::needsColorClamp(effectiveModel(), provName);
            } else {
                g_dx12Bridge.destroyContext(handle->dx12ContextKey);
                handle->dx12ContextKey = 0;
            }
        }
    }

    if (!handle->useDx12) {
        if (!g_backend.createContext(renderW, renderH, outW, outH, ffxFlags, handle->context)) {
            delete handle;
            return kNgxFail;
        }
        handle->needsClamp = fsr::needsColorClamp(effectiveModel(), handle->context.versionName);
    }

    {
        std::lock_guard lock(g_mutex);
        g_features.insert(handle);
    }
    *outHandle = handle;
    return kNgxSuccess;
}

int createFeatureHook(void*, int f, void* p, void** h) {
    return createFeatureCommon(f, p, h);
}
int createFeature1Hook(void*, void*, int f, void* p, void** h) {
    return createFeatureCommon(f, p, h);
}

int releaseFeatureHook(void* handle) {
    if (!handle)
        return kNgxSuccess;
    auto* feat = static_cast<FsrFeatureHandle*>(handle);
    {
        std::lock_guard lock(g_mutex);
        const auto it = g_features.find(feat);
        if (it == g_features.end())
            return kNgxSuccess;
        g_features.erase(it);
    }
    EVR_LOG("%s: releasing FSR feature %u (%ux%u -> %ux%u)", kTag, feat->id, feat->renderW, feat->renderH,
            feat->outW, feat->outH);
    if (g_deviceData && g_deviceData->vk.DeviceWaitIdle) {
        g_deviceData->vk.DeviceWaitIdle(g_deviceData->device);
    }
    if (feat->dx12ContextKey)
        g_dx12Bridge.destroyContext(feat->dx12ContextKey);
    if (feat->context.handle)
        g_backend.destroyContext(feat->context, false);
    g_vkColorClamp.releaseFeature(feat->id, false);
    delete feat;
    return kNgxSuccess;
}

bool hasStencilAspect(VkFormat fmt) {
    return fmt == VK_FORMAT_D32_SFLOAT_S8_UINT || fmt == VK_FORMAT_D24_UNORM_S8_UINT ||
           fmt == VK_FORMAT_D16_UNORM_S8_UINT || fmt == VK_FORMAT_S8_UINT;
}

FfxApiResource toFfxResource(const NgxResourceVk& res,
                             VkImage imageOverride,
                             std::uint32_t fallbackW,
                             std::uint32_t fallbackH,
                             std::uint32_t state,
                             std::uint32_t usage) {
    FfxApiResourceDescription desc{};
    desc.type = FFX_API_RESOURCE_TYPE_TEXTURE2D;
    desc.format = ffxApiGetSurfaceFormatVK(res.imageViewInfo.format);
    desc.width = res.imageViewInfo.width > 0 ? res.imageViewInfo.width : fallbackW;
    desc.height = res.imageViewInfo.height > 0 ? res.imageViewInfo.height : fallbackH;
    desc.depth = 1;
    desc.mipCount = 1;
    desc.flags = FFX_API_RESOURCE_FLAGS_NONE;
    desc.usage = usage;
    return ffxApiGetResourceVK(reinterpret_cast<void*>(imageOverride), desc, state);
}

int evaluateFeatureHook(void* commandBuffer, const void* handlePtr, const void* parametersPtr, void*) {
    if (!commandBuffer || !handlePtr || !parametersPtr || (!g_backend.isReady() && !g_dx12Bridge.isReady())) {
        return kNgxFail;
    }
    auto* feat = const_cast<FsrFeatureHandle*>(static_cast<const FsrFeatureHandle*>(handlePtr));
    const ShimNgxParameters& p = ngxParamsFor(const_cast<void*>(parametersPtr));

    void *colorPtr = nullptr, *depthPtr = nullptr, *mvPtr = nullptr, *outputPtr = nullptr,
         *exposurePtr = nullptr;
    p.getPtr("Color", colorPtr);
    p.getPtr("Depth", depthPtr);
    p.getPtr("MotionVectors", mvPtr);
    p.getPtr("Output", outputPtr);
    p.getPtr("ExposureTexture", exposurePtr);

    NgxResourceVk colorRes{}, depthRes{}, mvRes{}, outputRes{}, expRes{};
    if (!readNgxResource(colorPtr, colorRes) || !readNgxResource(depthPtr, depthRes) ||
        !readNgxResource(mvPtr, mvRes) || !readNgxResource(outputPtr, outputRes)) {
        if (g_failLogs.fetch_add(1) < kLoggedFailures) {
            EVR_LOG("%s: EvaluateFeature(%u) missing Color/Depth/MotionVectors/Output", kTag, feat->id);
        }
        return kNgxFail;
    }
    const bool hasExp = readNgxResource(exposurePtr, expRes);

    unsigned int subW = 0, subH = 0;
    p.getUInt("DLSS.Render.Subrect.Dimensions.Width", subW);
    p.getUInt("DLSS.Render.Subrect.Dimensions.Height", subH);
    const std::uint32_t renderW = subW > 0 ? subW : feat->renderW;
    const std::uint32_t renderH = subH > 0 ? subH : feat->renderH;

    float jx = 0.0f, jy = 0.0f, mvScaleX = 1.0f, mvScaleY = 1.0f, preExposure = 1.0f;
    int resetInt = 0;
    p.getFloat("Jitter.Offset.X", jx);
    p.getFloat("Jitter.Offset.Y", jy);
    p.getFloat("MV.Scale.X", mvScaleX);
    p.getFloat("MV.Scale.Y", mvScaleY);
    p.getFloat("DLSS.Pre.Exposure", preExposure);
    p.getInt("Reset", resetInt);

    const std::uint64_t nowUs = window_timing::nowMicros();
    float frameMs = 0.0f;
    p.getFloat("FrameTimeDeltaInMsec", frameMs);
    if (frameMs <= 0.0f) {
        frameMs = (feat->lastEvalMicros > 0 && nowUs > feat->lastEvalMicros)
                      ? static_cast<float>(nowUs - feat->lastEvalMicros) / 1000.0f
                      : 11.1f;
    }
    frameMs = std::clamp(frameMs, 1.0f, 100.0f);
    feat->lastEvalMicros = nowUs;

    if (g_evalLogs.fetch_add(1) < kLoggedEvaluates) {
        EVR_LOG("%s: dispatch feature %u [%s] (%ux%u -> %ux%u, jitter=%.3f,%.3f mvScale=%.1f,%.1f "
                "reset=%d clamp=%d exp=%d fmt C=%d D=%d MV=%d O=%d)",
                kTag, feat->id, feat->useDx12 ? "DX12" : "VK", renderW, renderH, feat->outW, feat->outH, jx,
                jy, mvScaleX, mvScaleY, resetInt, feat->needsClamp ? 1 : 0, hasExp ? 1 : 0,
                static_cast<int>(colorRes.imageViewInfo.format),
                static_cast<int>(depthRes.imageViewInfo.format), static_cast<int>(mvRes.imageViewInfo.format),
                static_cast<int>(outputRes.imageViewInfo.format));
    }

    if (feat->useDx12) {
        std::uint32_t slotIdx = 0, descIdx = 0;
        std::uint64_t prevSlotDoneVal = 0;
        g_dx12Interop.acquireSlotForDispatch(slotIdx, descIdx, prevSlotDoneVal);

        const bool dispMv = (feat->ffxFlags & fsr::kFfxEnableDisplayResMv) != 0;
        FsrDx12VkInterop::PrepInputs prepIn{};
        prepIn.colorImage = colorRes.imageViewInfo.image;
        prepIn.colorView = colorRes.imageViewInfo.imageView;
        prepIn.colorFormat = colorRes.imageViewInfo.format;
        prepIn.depthImage = depthRes.imageViewInfo.image;
        prepIn.depthView = depthRes.imageViewInfo.imageView;
        prepIn.depthFormat = depthRes.imageViewInfo.format;
        prepIn.mvImage = mvRes.imageViewInfo.image;
        prepIn.mvView = mvRes.imageViewInfo.imageView;
        prepIn.mvFormat = mvRes.imageViewInfo.format;
        prepIn.renderW = renderW;
        prepIn.renderH = renderH;
        prepIn.mvW = dispMv ? feat->outW : renderW;
        prepIn.mvH = dispMv ? feat->outH : renderH;
        prepIn.clampColor = feat->needsClamp;

        FsrDx12VkInterop::CopyOutInputs copyOut{};
        copyOut.outputImage = outputRes.imageViewInfo.image;
        copyOut.outputView = outputRes.imageViewInfo.imageView;
        copyOut.outputFormat = outputRes.imageViewInfo.format;
        copyOut.outW = feat->outW;
        copyOut.outH = feat->outH;

        FsrDx12DispatchParams job{};
        job.contextKey = feat->dx12ContextKey;
        job.slotIndex = slotIdx;
        job.renderW = renderW;
        job.renderH = renderH;
        job.outW = feat->outW;
        job.outH = feat->outH;
        job.jitterX = jx;
        job.jitterY = jy;
        job.mvScaleX = mvScaleX;
        job.mvScaleY = mvScaleY;
        job.frameMs = frameMs;
        job.preExposure = preExposure > 0.0f ? preExposure : 1.0f;
        job.reset = resetInt != 0;
        job.depthInverted = (feat->ffxFlags & fsr::kFfxEnableDepthInverted) != 0;
        job.sharpening = g_options.sharpening;
        job.sharpness = g_options.sharpness;

        const bool splitOk = fsr_cmd_split::splitForDx12(
            static_cast<VkCommandBuffer>(commandBuffer), g_dx12Interop.timelineSemaphore(), prevSlotDoneVal,
            job,
            [&](VkCommandBuffer cb, std::uint32_t fam) {
                return g_dx12Interop.recordPrepare(cb, fam, slotIdx, descIdx, prepIn);
            },
            [&](VkCommandBuffer cb, std::uint32_t fam) {
                return g_dx12Interop.recordCopyOut(cb, fam, slotIdx, descIdx, copyOut);
            },
            [](const FsrDx12DispatchParams& d) { return g_dx12Bridge.execute(d); },
            []() { return g_dx12Bridge.completedFenceValue(); },
            [](std::uint32_t s, std::uint64_t val) { g_dx12Interop.markSlotDoneValue(s, val); });
        if (splitOk)
            return kNgxSuccess;
        if (g_failLogs.fetch_add(1) < kLoggedFailures) {
            EVR_LOG("%s: DX12 CB split unavailable (feature %u, timeline=%p); falling back to Vulkan", kTag,
                    feat->id, reinterpret_cast<void*>(g_dx12Interop.timelineSemaphore()));
        }
    }

    if (!feat->context.handle && !g_backend.createContext(feat->renderW, feat->renderH, feat->outW,
                                                          feat->outH, feat->ffxFlags, feat->context)) {
        return kNgxFail;
    }

    VkImage colorImg = colorRes.imageViewInfo.image;
    if (feat->needsClamp) {
        g_vkColorClamp.sanitize(feat->id, static_cast<VkCommandBuffer>(commandBuffer),
                                colorRes.imageViewInfo.image, colorRes.imageViewInfo.imageView,
                                colorRes.imageViewInfo.format, renderW, renderH, colorImg);
    }

    const std::uint32_t depthUsage =
        FFX_API_RESOURCE_USAGE_READ_ONLY | FFX_API_RESOURCE_USAGE_DEPTHTARGET |
        (hasStencilAspect(depthRes.imageViewInfo.format) ? FFX_API_RESOURCE_USAGE_STENCILTARGET : 0u);

    ffxDispatchDescUpscale dispatch{};
    dispatch.header.type = FFX_API_DISPATCH_DESC_TYPE_UPSCALE;
    dispatch.commandList = commandBuffer;
    dispatch.color = toFfxResource(colorRes, colorImg, renderW, renderH, FFX_API_RESOURCE_STATE_COMPUTE_READ,
                                   FFX_API_RESOURCE_USAGE_READ_ONLY);
    dispatch.depth = toFfxResource(depthRes, depthRes.imageViewInfo.image, renderW, renderH,
                                   FFX_API_RESOURCE_STATE_COMPUTE_READ, depthUsage);
    dispatch.motionVectors =
        toFfxResource(mvRes, mvRes.imageViewInfo.image, renderW, renderH, FFX_API_RESOURCE_STATE_COMPUTE_READ,
                      FFX_API_RESOURCE_USAGE_READ_ONLY);
    if (hasExp) {
        dispatch.exposure =
            toFfxResource(expRes, expRes.imageViewInfo.image, 1, 1, FFX_API_RESOURCE_STATE_COMPUTE_READ,
                          FFX_API_RESOURCE_USAGE_READ_ONLY);
    }
    const std::uint32_t outState =
        outputRes.readWrite ? FFX_API_RESOURCE_STATE_UNORDERED_ACCESS : FFX_API_RESOURCE_STATE_COMPUTE_READ;
    dispatch.output = toFfxResource(outputRes, outputRes.imageViewInfo.image, feat->outW, feat->outH,
                                    outState, FFX_API_RESOURCE_USAGE_READ_ONLY | FFX_API_RESOURCE_USAGE_UAV);
    dispatch.jitterOffset = {jx, jy};
    dispatch.motionVectorScale = {mvScaleX, mvScaleY};
    dispatch.renderSize = {renderW, renderH};
    dispatch.upscaleSize = {feat->outW, feat->outH};
    dispatch.enableSharpening = g_backend.options().sharpening;
    dispatch.sharpness = g_backend.options().sharpness;
    dispatch.frameTimeDelta = frameMs;
    dispatch.preExposure = preExposure > 0.0f ? preExposure : 1.0f;
    dispatch.reset = resetInt != 0;
    const bool invDepth = (feat->ffxFlags & fsr::kFfxEnableDepthInverted) != 0;
    dispatch.cameraNear = invDepth ? 10000.0f : 0.08f;
    dispatch.cameraFar = invDepth ? 0.08f : 10000.0f;
    dispatch.cameraFovAngleVertical = 1.5708f;
    dispatch.viewSpaceToMetersFactor = 1.0f;

    const ffxReturnCode_t rc = g_backend.dispatch(feat->context, dispatch);
    if (rc != FFX_API_RETURN_OK) {
        if (g_failLogs.fetch_add(1) < kLoggedFailures) {
            EVR_LOG("%s: ffxDispatch(feature %u) failed: rc=%u", kTag, feat->id, static_cast<unsigned>(rc));
        }
        return kNgxFail;
    }
    return kNgxSuccess;
}

} // namespace

bool fsrRequested() {
    static const bool requested = [] {
        std::wstring ignoredDir;
        return readFsrEnvOptions(ignoredDir).enabled;
    }();
    return requested;
}

void installFsrNgx(DeviceData& data) {
    if (!fsrRequested())
        return;
    if (!mp_guard::allowsGameTouch()) {
        EVR_LOG("%s: multiplayer guard is %s; native FSR stays off", kTag,
                mp_policy::toString(mp_guard::state()));
        return;
    }
    g_deviceData = &data;
    g_options = readFsrEnvOptions(g_searchDir);
    if (!FsrBackend::canLocateDlls(g_searchDir) && !FsrDx12Bridge::canLocateDlls(g_searchDir)) {
        EVR_LOG("%s: could not locate FidelityFX loader DLLs; native FSR stays off", kTag);
        return;
    }
    GameImage image;
    if (!locateGameImage(image, kTag))
        return;

    const fsr_ngx_hooks::Handlers handlers{
        reinterpret_cast<void*>(&initHook),
        reinterpret_cast<void*>(&shutdownHook),
        reinterpret_cast<void*>(&getCapabilityParametersHook),
        reinterpret_cast<void*>(&allocateParametersHook),
        reinterpret_cast<void*>(&destroyParametersHook),
        reinterpret_cast<void*>(&getScratchBufferSizeHook),
        reinterpret_cast<void*>(&requiredExtensionsHook),
        reinterpret_cast<void*>(&createFeatureHook),
        reinterpret_cast<void*>(&createFeature1Hook),
        reinterpret_cast<void*>(&evaluateFeatureHook),
        reinterpret_cast<void*>(&releaseFeatureHook),
    };
    if (!fsr_ngx_hooks::installAll(image, handlers)) {
        EVR_LOG("%s: NGX shim install incomplete; falling back to TAA", kTag);
        return;
    }
    const bool perEye = taaRequested() || (parallelEyesChangedEngine() && parallelEyesSettings().dlss);
    setNgxDlaaForced(perEye && taaDlssRequested() && taaDlssDlaa());
    g_active.store(true, std::memory_order_release);
    EVR_LOG("%s: NGX-to-FSR4 shim armed (model=%s, bridge=%s, nativeAA=%s; init deferred to NGX Init)", kTag,
            fsr::modelName(g_options.model), fsr::bridgeModeName(g_options.bridge),
            (perEye && taaDlssRequested() && taaDlssDlaa()) ? "yes" : "no");
}

void shutdownFsrNgx(VkDevice device) {
    if (!g_active.exchange(false))
        return;
    if (g_deviceData && g_deviceData->vk.DeviceWaitIdle &&
        (device == VK_NULL_HANDLE || device == g_deviceData->device)) {
        g_deviceData->vk.DeviceWaitIdle(g_deviceData->device);
    }
    {
        std::lock_guard lock(g_mutex);
        for (FsrFeatureHandle* f : g_features) {
            if (f->dx12ContextKey)
                g_dx12Bridge.destroyContext(f->dx12ContextKey);
            if (f->context.handle)
                g_backend.destroyContext(f->context, false);
            delete f;
        }
        g_features.clear();
    }
    g_dx12Bridge.shutdown();
    g_dx12Interop.shutdown();
    g_vkColorClamp.shutdown();
    g_backend.shutdown(VK_NULL_HANDLE);
    g_deviceData = nullptr;
}

} // namespace evr::vkcore
