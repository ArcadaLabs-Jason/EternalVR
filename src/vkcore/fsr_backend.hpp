#pragma once

// Native FidelityFX SDK 2.4.0 Vulkan upscaling backend for EternalVR.
// Wraps the official amd_fidelityfx_loader_vk.dll API and creates one independent ffxContext
// per eye/feature.

#include "features/fsr/fsr_config.hpp"

#include <windows.h>

#include <vulkan/vulkan.h>

#pragma warning(push, 0)
#include <api/include/ffx_api.h>
#include <api/include/ffx_api_types.h>
#include <api/include/vk/ffx_api_vk.h>
#include <upscalers/include/ffx_upscale.h>
#pragma warning(pop)

#include <cstdint>
#include <mutex>
#include <string>
#include <vector>

namespace evr::vkcore {

struct FsrContext {
    ffxContext handle = nullptr;
    std::uint64_t versionId = 0;
    std::string versionName;
};

struct FsrVersionEntry {
    std::uint64_t id = 0;
    std::string name;
};

class FsrBackend {
public:
    static bool canLocateDlls(const std::wstring& searchDir);

    bool init(VkDevice device,
              VkPhysicalDevice physicalDevice,
              PFN_vkGetDeviceProcAddr nextGdpa,
              bool fp8Supported,
              const fsr::FsrOptions& options,
              const std::wstring& searchDir);

    void shutdown(VkDevice device);

    bool isReady() const { return ready_; }
    bool isFp8Supported() const { return fp8Supported_; }
    const fsr::FsrOptions& options() const { return options_; }
    const std::vector<FsrVersionEntry>& availableVersions() const { return versions_; }

    // Queries optimal render dimensions for the given output size and NGX PerfQualityValue.
    void queryRenderSize(std::uint32_t outW,
                         std::uint32_t outH,
                         int ngxPerfQuality,
                         std::uint32_t& renderW,
                         std::uint32_t& renderH) const;

    // Creates one upscaling context (called once per eye). Falls back to Auto if an explicit
    // model override fails or is unavailable.
    bool createContext(std::uint32_t renderW,
                       std::uint32_t renderH,
                       std::uint32_t outW,
                       std::uint32_t outH,
                       std::uint32_t ffxFlags,
                       FsrContext& outContext);

    ffxReturnCode_t dispatch(const FsrContext& context, const ffxDispatchDescUpscale& desc) const;

    void destroyContext(FsrContext& context, bool waitDeviceIdle = true);

    struct FfxEntryPoints {
        HMODULE module = nullptr;
        PfnFfxCreateContext createContext = nullptr;
        PfnFfxDestroyContext destroyContext = nullptr;
        PfnFfxConfigure configure = nullptr;
        PfnFfxQuery query = nullptr;
        PfnFfxDispatch dispatch = nullptr;

        bool loaded() const {
            return module && createContext && destroyContext && configure && query && dispatch;
        }
    };

private:
    bool loadDlls(const std::wstring& searchDir);
    void queryAvailableVersions();
    std::uint64_t findVersionByPrefix(const char* prefix) const;

    mutable std::mutex mutex_;
    bool ready_ = false;
    bool fp8Supported_ = false;
    VkDevice device_ = VK_NULL_HANDLE;
    VkPhysicalDevice physicalDevice_ = VK_NULL_HANDLE;
    PFN_vkGetDeviceProcAddr nextGdpa_ = nullptr;
    PFN_vkDeviceWaitIdle waitIdle_ = nullptr;
    fsr::FsrOptions options_{};

    FfxEntryPoints loader_{};
    std::vector<FsrVersionEntry> versions_;
};

} // namespace evr::vkcore
