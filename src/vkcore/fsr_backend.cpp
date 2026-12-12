#include "vkcore/fsr_backend.hpp"

#include "vkcore/fsr_scratch_pool.hpp"
#include "vkcore/log.hpp"

#include <algorithm>
#include <cstddef>
#include <cstring>
#include <filesystem>
#include <iterator>

namespace evr::vkcore {

namespace {

constexpr const char* kTag = "fsr";
constexpr wchar_t kLoaderDll[] = L"amd_fidelityfx_loader_vk.dll";
constexpr wchar_t kUpscalerDll[] = L"amd_fidelityfx_upscaler_vk.dll";

static_assert(FFX_UPSCALE_ENABLE_HIGH_DYNAMIC_RANGE == fsr::kFfxEnableHdr);
static_assert(FFX_UPSCALE_ENABLE_DISPLAY_RESOLUTION_MOTION_VECTORS == fsr::kFfxEnableDisplayResMv);
static_assert(FFX_UPSCALE_ENABLE_MOTION_VECTORS_JITTER_CANCELLATION == fsr::kFfxEnableMvJitterCancellation);
static_assert(FFX_UPSCALE_ENABLE_DEPTH_INVERTED == fsr::kFfxEnableDepthInverted);
static_assert(FFX_UPSCALE_ENABLE_DEPTH_INFINITE == fsr::kFfxEnableDepthInfinite);
static_assert(FFX_UPSCALE_ENABLE_AUTO_EXPOSURE == fsr::kFfxEnableAutoExposure);
static_assert(FFX_UPSCALE_QUALITY_MODE_NATIVEAA == fsr::kFfxQualityNativeAa);
static_assert(FFX_UPSCALE_QUALITY_MODE_QUALITY == fsr::kFfxQualityQuality);
static_assert(FFX_UPSCALE_QUALITY_MODE_BALANCED == fsr::kFfxQualityBalanced);
static_assert(FFX_UPSCALE_QUALITY_MODE_PERFORMANCE == fsr::kFfxQualityPerformance);
static_assert(FFX_UPSCALE_QUALITY_MODE_ULTRA_PERFORMANCE == fsr::kFfxQualityUltraPerformance);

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
    if (len == 0 || len >= std::size(path)) {
        return {};
    }
    return std::filesystem::path(path).parent_path();
}

bool loadFfxModule(const std::filesystem::path& filePath, FsrBackend::FfxEntryPoints& out) {
    HMODULE mod = LoadLibraryExW(filePath.c_str(), nullptr, LOAD_WITH_ALTERED_SEARCH_PATH);
    if (!mod) {
        EVR_LOG("%s: LoadLibraryExW('%ls') failed (%lu)", kTag, filePath.c_str(), GetLastError());
        return false;
    }
    out.module = mod;
    out.createContext = reinterpret_cast<PfnFfxCreateContext>(GetProcAddress(mod, "ffxCreateContext"));
    out.destroyContext = reinterpret_cast<PfnFfxDestroyContext>(GetProcAddress(mod, "ffxDestroyContext"));
    out.configure = reinterpret_cast<PfnFfxConfigure>(GetProcAddress(mod, "ffxConfigure"));
    out.query = reinterpret_cast<PfnFfxQuery>(GetProcAddress(mod, "ffxQuery"));
    out.dispatch = reinterpret_cast<PfnFfxDispatch>(GetProcAddress(mod, "ffxDispatch"));
    if (!out.loaded()) {
        EVR_LOG("%s: '%ls' is missing required ffx* exports", kTag, filePath.c_str());
        return false;
    }
    return true;
}

} // namespace

bool FsrBackend::canLocateDlls(const std::wstring& searchDir) {
    if (!searchDir.empty() && GetFileAttributesW((std::filesystem::path(searchDir) / kLoaderDll).c_str()) !=
                                  INVALID_FILE_ATTRIBUTES) {
        return true;
    }
    if (const auto selfDir = selfDirectory(); !selfDir.empty()) {
        return GetFileAttributesW((selfDir / kLoaderDll).c_str()) != INVALID_FILE_ATTRIBUTES;
    }
    return false;
}

bool FsrBackend::init(VkDevice device,
                      VkPhysicalDevice physicalDevice,
                      PFN_vkGetDeviceProcAddr nextGdpa,
                      bool fp8Supported,
                      const fsr::FsrOptions& options,
                      const std::wstring& searchDir) {
    std::lock_guard lock(mutex_);
    if (ready_) {
        return true;
    }
    device_ = device;
    physicalDevice_ = physicalDevice;
    nextGdpa_ = nextGdpa;
    fp8Supported_ = fp8Supported;
    options_ = options;
    waitIdle_ =
        nextGdpa ? reinterpret_cast<PFN_vkDeviceWaitIdle>(nextGdpa(device, "vkDeviceWaitIdle")) : nullptr;

    if (!loadDlls(searchDir)) {
        return false;
    }
    fsr_scratch::init(device_, nextGdpa_);
    queryAvailableVersions();
    ready_ = true;
    EVR_LOG("%s: backend ready (requested model: %s, sharpness: %s%.2f)", kTag,
            fsr::modelName(options_.model), options_.sharpening ? "" : "off/",
            options_.sharpening ? options_.sharpness : 0.0f);
    return true;
}

bool FsrBackend::loadDlls(const std::wstring& searchDir) {
    std::vector<std::filesystem::path> dirs;
    if (!searchDir.empty()) {
        dirs.emplace_back(searchDir);
    }
    if (const auto selfDir = selfDirectory(); !selfDir.empty()) {
        dirs.push_back(selfDir);
    }
    for (const auto& dir : dirs) {
        const auto loaderPath = dir / kLoaderDll;
        if (GetFileAttributesW(loaderPath.c_str()) == INVALID_FILE_ATTRIBUTES) {
            continue;
        }
        // Preload the layer's upscaler DLL so the FidelityFX loader reuses it (lookup rule #1) instead of
        // picking an older copy in the game's executable directory.
        const auto upscalerPath = dir / kUpscalerDll;
        if (GetFileAttributesW(upscalerPath.c_str()) != INVALID_FILE_ATTRIBUTES) {
            LoadLibraryExW(upscalerPath.c_str(), nullptr, LOAD_WITH_ALTERED_SEARCH_PATH);
        }
        if (loadFfxModule(loaderPath, loader_)) {
            EVR_LOG("%s: loaded FidelityFX loader from '%ls'", kTag, dir.c_str());
            return true;
        }
    }
    EVR_LOG("%s: could not find %ls", kTag, kLoaderDll);
    return false;
}

void FsrBackend::queryAvailableVersions() {
    versions_.clear();
    if (!loader_.query) {
        return;
    }
    VkDeviceContext vkCtx{device_, physicalDevice_, nextGdpa_};
    ffxQueryDescGetVersions q{};
    q.header.type = FFX_API_QUERY_DESC_TYPE_GET_VERSIONS;
    q.createDescType = FFX_API_CREATE_CONTEXT_DESC_TYPE_UPSCALE;
    q.device = &vkCtx;
    std::uint64_t count = 0;
    q.outputCount = &count;
    if (loader_.query(nullptr, &q.header) != FFX_API_RETURN_OK || count == 0) {
        return;
    }
    std::vector<std::uint64_t> ids(count);
    std::vector<const char*> names(count);
    q.versionIds = ids.data();
    q.versionNames = names.data();
    if (loader_.query(nullptr, &q.header) != FFX_API_RETURN_OK) {
        return;
    }
    for (std::uint64_t i = 0; i < count; ++i) {
        versions_.push_back({ids[i], names[i] ? names[i] : "?"});
        EVR_LOG("%s: available version [%llu]: id=0x%016llx name='%s'", kTag,
                static_cast<unsigned long long>(i), static_cast<unsigned long long>(ids[i]),
                versions_.back().name.c_str());
    }
}

std::uint64_t FsrBackend::findVersionByPrefix(const char* prefix) const {
    for (const auto& v : versions_) {
        if (v.name.rfind(prefix, 0) == 0) {
            return v.id;
        }
    }
    return 0;
}

void FsrBackend::queryRenderSize(std::uint32_t outW,
                                 std::uint32_t outH,
                                 int ngxPerfQuality,
                                 std::uint32_t& renderW,
                                 std::uint32_t& renderH) const {
    if (ngxPerfQuality == 5 || !ready_) {
        const auto dims = fsr::computeRenderSize(outW, outH, ngxPerfQuality);
        renderW = dims.width;
        renderH = dims.height;
        return;
    }
    std::uint32_t rw = 0;
    std::uint32_t rh = 0;
    ffxCreateBackendVKDesc backendDesc{};
    backendDesc.header.type = FFX_API_CREATE_CONTEXT_DESC_TYPE_BACKEND_VK;
    backendDesc.deviceContext = {device_, physicalDevice_, nextGdpa_};

    ffxQueryDescUpscaleGetRenderResolutionFromQualityMode queryDesc{};
    queryDesc.header.type = FFX_API_QUERY_DESC_TYPE_UPSCALE_GETRENDERRESOLUTIONFROMQUALITYMODE;
    queryDesc.header.pNext = &backendDesc.header;
    queryDesc.displayWidth = outW;
    queryDesc.displayHeight = outH;
    queryDesc.qualityMode = fsr::ngxQualityToFfxQuality(ngxPerfQuality);
    queryDesc.pOutRenderWidth = &rw;
    queryDesc.pOutRenderHeight = &rh;

    ffxOverrideVersion versionOverride{};
    if (options_.model == fsr::FsrModel::Fsr3 || options_.model == fsr::FsrModel::Fsr4) {
        const char* prefix = options_.model == fsr::FsrModel::Fsr3 ? "3.1" : "4.";
        if (const std::uint64_t id = findVersionByPrefix(prefix); id != 0) {
            versionOverride.header.type = FFX_API_DESC_TYPE_OVERRIDE_VERSION;
            versionOverride.versionId = id;
            backendDesc.header.pNext = &versionOverride.header;
        }
    }

    if (loader_.query(nullptr, &queryDesc.header) == FFX_API_RETURN_OK && rw > 0 && rh > 0) {
        renderW = std::min(rw, outW);
        renderH = std::min(rh, outH);
        return;
    }
    const auto dims = fsr::computeRenderSize(outW, outH, ngxPerfQuality);
    renderW = dims.width;
    renderH = dims.height;
}

bool FsrBackend::createContext(std::uint32_t renderW,
                               std::uint32_t renderH,
                               std::uint32_t outW,
                               std::uint32_t outH,
                               std::uint32_t ffxFlags,
                               FsrContext& outContext) {
    std::lock_guard lock(mutex_);
    if (!ready_) {
        return false;
    }
    outContext = {};

    ffxCreateContextDescUpscaleVersion versionDesc{};
    versionDesc.header.type = FFX_API_CREATE_CONTEXT_DESC_TYPE_UPSCALE_VERSION;
    versionDesc.version = FFX_UPSCALER_VERSION;

    ffxCreateBackendVKDesc backendDesc{};
    backendDesc.header.type = FFX_API_CREATE_CONTEXT_DESC_TYPE_BACKEND_VK;
    backendDesc.header.pNext = &versionDesc.header;
    backendDesc.deviceContext = {device_, physicalDevice_, fsr_scratch::wrappedGdpa()};

    ffxCreateContextDescUpscale createDesc{};
    createDesc.header.type = FFX_API_CREATE_CONTEXT_DESC_TYPE_UPSCALE;
    createDesc.header.pNext = &backendDesc.header;
    createDesc.flags = ffxFlags;
    createDesc.maxRenderSize = {renderW, renderH};
    createDesc.maxUpscaleSize = {outW, outH};

    fsr_scratch::CreationScope scratchScope;
    ffxOverrideVersion overrideDesc{};
    if (options_.model == fsr::FsrModel::Fsr3 || options_.model == fsr::FsrModel::Fsr4) {
        const char* prefix = options_.model == fsr::FsrModel::Fsr3 ? "3.1" : "4.";
        if (const std::uint64_t id = findVersionByPrefix(prefix); id != 0) {
            overrideDesc.header.type = FFX_API_DESC_TYPE_OVERRIDE_VERSION;
            overrideDesc.versionId = id;
            versionDesc.header.pNext = &overrideDesc.header;
        }
    }
    const ffxReturnCode_t rc = loader_.createContext(&outContext.handle, &createDesc.header, nullptr);

    if (rc != FFX_API_RETURN_OK || !outContext.handle) {
        EVR_LOG("%s: ffxCreateContext(%ux%u -> %ux%u, flags=0x%X) failed: rc=%u", kTag, renderW, renderH,
                outW, outH, ffxFlags, static_cast<unsigned>(rc));
        outContext = {};
        return false;
    }

    ffxQueryGetProviderVersion ver{};
    ver.header.type = FFX_API_QUERY_DESC_TYPE_GET_PROVIDER_VERSION;
    if (loader_.query && loader_.query(&outContext.handle, &ver.header) == FFX_API_RETURN_OK) {
        outContext.versionId = ver.versionId;
        outContext.versionName = ver.versionName ? ver.versionName : "?";
    }
    double vramMiB = 0.0;
    FfxApiEffectMemoryUsage memUsage{};
    ffxQueryDescUpscaleGetGPUMemoryUsage memQuery{};
    memQuery.header.type = FFX_API_QUERY_DESC_TYPE_UPSCALE_GPU_MEMORY_USAGE;
    memQuery.gpuMemoryUsageUpscaler = &memUsage;
    if (loader_.query && loader_.query(&outContext.handle, &memQuery.header) == FFX_API_RETURN_OK) {
        vramMiB = static_cast<double>(memUsage.totalUsageInBytes) / (1024.0 * 1024.0);
    }
    EVR_LOG("%s: context created (%ux%u -> %ux%u, model=%s, provider=%s 0x%016llx, vram=%.1f MiB)", kTag,
            renderW, renderH, outW, outH, fsr::modelName(options_.model), outContext.versionName.c_str(),
            static_cast<unsigned long long>(outContext.versionId), vramMiB);
    return true;
}

ffxReturnCode_t FsrBackend::dispatch(const FsrContext& context, const ffxDispatchDescUpscale& desc) const {
    if (!ready_ || !context.handle || !loader_.dispatch) {
        return FFX_API_RETURN_ERROR_PARAMETER;
    }
    fsr_scratch::insertBarrierIfShared(desc.commandList);
    return loader_.dispatch(const_cast<ffxContext*>(&context.handle), &desc.header);
}

void FsrBackend::destroyContext(FsrContext& context, bool waitDeviceIdle) {
    if (!context.handle) {
        return;
    }
    if (waitDeviceIdle && waitIdle_ && device_ != VK_NULL_HANDLE) {
        waitIdle_(device_);
    }
    if (loader_.destroyContext) {
        loader_.destroyContext(&context.handle, nullptr);
    }
    context = {};
}

void FsrBackend::shutdown(VkDevice device) {
    std::lock_guard lock(mutex_);
    if (!ready_ || (device != VK_NULL_HANDLE && device != device_)) {
        return;
    }
    if (waitIdle_ && device_ != VK_NULL_HANDLE) {
        waitIdle_(device_);
    }
    fsr_scratch::shutdown(device_);
    ready_ = false;
    fp8Supported_ = false;
    device_ = VK_NULL_HANDLE;
    physicalDevice_ = VK_NULL_HANDLE;
    waitIdle_ = nullptr;
}

} // namespace evr::vkcore
