#pragma once

// Clean-room D3D12 FidelityFX SDK 2.4.0 backend bridge for Vulkan applications.
// Compiled separately from Vulkan FFX headers because ffx_api_vk.h and ffx_api_dx12.h cannot coexist
// in the same translation unit. Runs FSR 4 INT8 models 1.7x-3.65x faster on AMD RDNA 2 via D3D12
// compute while sharing transient UAV scratch across stereo eyes through AMD's official allocation
// callback API (ffxCreateBackendDX12AllocationCallbacksDesc).

#include "features/fsr/fsr_config.hpp"

#include <windows.h>

#include <array>
#include <cstdint>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

namespace evr::vkcore {

inline constexpr std::uint32_t kFsrDx12InteropSlots = 4;

struct FsrDx12InteropHandles {
    HANDLE color = nullptr;
    HANDLE depth = nullptr;
    HANDLE mv = nullptr;
    HANDLE output = nullptr;
    std::uint32_t dxgiColorFormat = 0; // DXGI_FORMAT
    std::uint32_t dxgiOutputFormat = 0;
};

struct FsrDx12SlotSet {
    std::uint32_t renderW = 0;
    std::uint32_t renderH = 0;
    std::uint32_t mvW = 0;
    std::uint32_t mvH = 0;
    std::uint32_t outW = 0;
    std::uint32_t outH = 0;
    HANDLE fenceHandle = nullptr;
    std::array<FsrDx12InteropHandles, kFsrDx12InteropSlots> slots{};
};

struct FsrDx12DispatchParams {
    std::uint64_t contextKey = 0;
    std::uint32_t slotIndex = 0;
    std::uint32_t renderW = 0;
    std::uint32_t renderH = 0;
    std::uint32_t outW = 0;
    std::uint32_t outH = 0;
    float jitterX = 0.0f;
    float jitterY = 0.0f;
    float mvScaleX = 1.0f;
    float mvScaleY = 1.0f;
    float frameMs = 11.1f;
    float preExposure = 1.0f;
    bool reset = false;
    bool depthInverted = true;
    bool sharpening = false;
    float sharpness = 0.0f;
    std::uint64_t waitFenceValue = 0;
    std::uint64_t signalFenceValue = 0;
};

class FsrDx12Bridge {
public:
    FsrDx12Bridge();
    ~FsrDx12Bridge();

    static bool canLocateDlls(const std::wstring& searchDir);

    bool init(const std::uint8_t luid[8],
              bool luidValid,
              const fsr::FsrOptions& options,
              const std::wstring& searchDir);

    void shutdown();

    bool isReady() const;
    std::uint64_t completedFenceValue() const;
    void waitForFenceValue(std::uint64_t value, std::uint32_t timeoutMs = 2000) const;

    bool createContext(std::uint32_t renderW,
                       std::uint32_t renderH,
                       std::uint32_t outW,
                       std::uint32_t outH,
                       std::uint32_t ffxFlags,
                       std::uint64_t& outContextKey,
                       std::string& outProviderName,
                       std::uint64_t& outVersionId);

    void destroyContext(std::uint64_t contextKey);

    // Ensures kFsrDx12InteropSlots shared D3D12 textures cover the required max dimensions.
    // Returns true and fills `outHandles` (with new NT handles to be closed by caller) when rebuilt.
    bool ensureSlots(std::uint32_t maxRenderW,
                     std::uint32_t maxRenderH,
                     std::uint32_t maxMvW,
                     std::uint32_t maxMvH,
                     std::uint32_t maxOutW,
                     std::uint32_t maxOutH,
                     bool& outRebuilt,
                     FsrDx12SlotSet& outHandles);

    bool execute(const FsrDx12DispatchParams& params);

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace evr::vkcore
