#pragma once

// Portable FSR 3.1 / FSR 4 configuration and NGX-to-FFX mapping.
// No Windows, Vulkan, or FidelityFX SDK headers here so unit tests run on any host.

#include <cstdint>
#include <optional>
#include <string_view>

namespace evr::fsr {

enum class FsrModel : std::uint8_t {
    Auto = 0,
    Fsr4 = 1,
    Fsr3 = 2,
};

enum class FsrBridgeMode : std::uint8_t {
    Auto = 0,
    Dx12 = 1,
    Vulkan = 2,
};

struct FsrOptions {
    bool enabled = false;
    FsrModel model = FsrModel::Auto;
    FsrBridgeMode bridge = FsrBridgeMode::Auto;
    bool sharpening = false;
    float sharpness = 0.0f;
};

// Mirror of FfxApiCreateContextUpscaleFlags from ffx_upscale.h (verified by static_assert in
// fsr_backend.cpp).
inline constexpr std::uint32_t kFfxEnableHdr = 1u << 0;
inline constexpr std::uint32_t kFfxEnableDisplayResMv = 1u << 1;
inline constexpr std::uint32_t kFfxEnableMvJitterCancellation = 1u << 2;
inline constexpr std::uint32_t kFfxEnableDepthInverted = 1u << 3;
inline constexpr std::uint32_t kFfxEnableDepthInfinite = 1u << 4;
inline constexpr std::uint32_t kFfxEnableAutoExposure = 1u << 5;

// Mirror of NVSDK_NGX_DLSS_Feature_Flags from nvsdk_ngx_defs.h.
inline constexpr std::uint32_t kNgxFlagIsHdr = 1u << 0;
inline constexpr std::uint32_t kNgxFlagMvLowRes = 1u << 1;
inline constexpr std::uint32_t kNgxFlagMvJittered = 1u << 2;
inline constexpr std::uint32_t kNgxFlagDepthInverted = 1u << 3;
inline constexpr std::uint32_t kNgxFlagAutoExposure = 1u << 6;

// Mirror of FfxApiUpscaleQualityMode from ffx_upscale.h.
inline constexpr std::uint32_t kFfxQualityNativeAa = 0;
inline constexpr std::uint32_t kFfxQualityQuality = 1;
inline constexpr std::uint32_t kFfxQualityBalanced = 2;
inline constexpr std::uint32_t kFfxQualityPerformance = 3;
inline constexpr std::uint32_t kFfxQualityUltraPerformance = 4;

struct Dimensions2D {
    std::uint32_t width = 0;
    std::uint32_t height = 0;
    friend constexpr bool operator==(Dimensions2D a, Dimensions2D b) = default;
};

// Parses ETERNALVR_FSR ("1"/"on"/"true" vs "0"/"off"/"false"); empty or unrecognized returns defaultValue.
bool parseSwitch(std::string_view text, bool defaultValue = false);

// Parses ETERNALVR_FSR_MODEL ("auto", "fsr4", "fsr3", plus legacy "fsr4_*" aliases -> Fsr4).
// Returns nullopt for unrecognized non-empty values; empty returns FsrModel::Auto.
std::optional<FsrModel> parseModel(std::string_view text);

// Parses ETERNALVR_FSR_SHARPNESS ("off"/"0" -> std::nullopt; float in [0.0, 1.0] clamped; invalid ->
// std::nullopt).
std::optional<float> parseSharpness(std::string_view text);

// Human-readable name for logs.
const char* modelName(FsrModel model);

// Maps NVSDK_NGX_PerfQuality_Value (0=Perf, 1=Balanced, 2=Quality, 3=UltraPerf, 4=UltraQuality, 5=DLAA)
// to FfxApiUpscaleQualityMode.
std::uint32_t ngxQualityToFfxQuality(int perfQualityValue);

// Returns the per-dimension upscaling ratio for an NGX PerfQualityValue.
float upscaleRatioForNgxQuality(int perfQualityValue);

// Computes even render dimensions >= 16 clamped to [1, outW] x [1, outH].
Dimensions2D computeRenderSize(std::uint32_t outW, std::uint32_t outH, int perfQualityValue);

// Maps NGX DLSS.Feature.Create.Flags to FfxApiCreateContextUpscaleFlags.
std::uint32_t ngxCreateFlagsToFfxFlags(std::uint32_t ngxFlags);

// Parses ETERNALVR_FSR_DX12 ("auto"/empty -> Auto, "1"/"dx12"/"on"/"true" -> Dx12,
// "0"/"vk"/"vulkan"/"off"/"false" -> Vulkan).
FsrBridgeMode parseBridgeMode(std::string_view text);

// Human-readable name for logs.
const char* bridgeModeName(FsrBridgeMode mode);

// Decides whether to route FSR upscaling through the Vulkan-to-DX12 bridge.
// Keeps FSR 3.1.6 on zero-overhead native Vulkan in Auto mode, and prefers DX12 for FSR 4 INT8 variants
// (where DX12 is 1.7x-3.65x faster than Vulkan on RDNA 2) when DX12 interop is available.
bool shouldUseDx12Bridge(FsrBridgeMode mode, FsrModel model, bool vkFp8Supported, bool dx12Available);

// True when pre-dispatch NaN/Inf color sanitization is required (FSR 4 INT8 variants fail on +Inf/NaN
// inputs).
bool needsColorClamp(FsrModel model, std::string_view providerName);

} // namespace evr::fsr
