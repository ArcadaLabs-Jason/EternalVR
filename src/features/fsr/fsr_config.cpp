#include "features/fsr/fsr_config.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <string>

namespace evr::fsr {

namespace {

std::string lowerTrimmed(std::string_view text) {
    while (!text.empty() && std::isspace(static_cast<unsigned char>(text.front()))) {
        text.remove_prefix(1);
    }
    while (!text.empty() && std::isspace(static_cast<unsigned char>(text.back()))) {
        text.remove_suffix(1);
    }
    std::string out(text);
    for (char& c : out) {
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    }
    return out;
}

} // namespace

bool parseSwitch(std::string_view text, bool defaultValue) {
    const std::string t = lowerTrimmed(text);
    if (t == "1" || t == "on" || t == "true" || t == "yes") {
        return true;
    }
    if (t == "0" || t == "off" || t == "false" || t == "no") {
        return false;
    }
    return defaultValue;
}

std::optional<FsrModel> parseModel(std::string_view text) {
    const std::string t = lowerTrimmed(text);
    if (t.empty() || t == "auto") {
        return FsrModel::Auto;
    }
    if (t == "fsr4" || t == "fsr4_fp8" || t == "fp8" || t == "fsr4_int8" || t == "int8" || t == "rdna3" ||
        t == "fsr4_rdna2" || t == "rdna2" || t == "navi2" || t == "fsr4_lite" || t == "lite") {
        return FsrModel::Fsr4;
    }
    if (t == "fsr3" || t == "fsr31" || t == "fsr3.1") {
        return FsrModel::Fsr3;
    }
    return std::nullopt;
}

std::optional<float> parseSharpness(std::string_view text) {
    const std::string t = lowerTrimmed(text);
    if (t.empty() || t == "off" || t == "none" || t == "false") {
        return std::nullopt;
    }
    char* end = nullptr;
    const float value = std::strtof(t.c_str(), &end);
    if (end == t.c_str() || *end != '\0' || !std::isfinite(value)) {
        return std::nullopt;
    }
    if (value <= 0.0f) {
        return std::nullopt;
    }
    return std::clamp(value, 0.0f, 1.0f);
}

const char* modelName(FsrModel model) {
    switch (model) {
    case FsrModel::Auto:
        return "Auto";
    case FsrModel::Fsr4:
        return "FSR 4";
    case FsrModel::Fsr3:
        return "FSR 3.1.6";
    }
    return "Unknown";
}

std::uint32_t ngxQualityToFfxQuality(int perfQualityValue) {
    switch (perfQualityValue) {
    case 0: // NVSDK_NGX_PerfQuality_Value_MaxPerf
        return kFfxQualityPerformance;
    case 1: // NVSDK_NGX_PerfQuality_Value_Balanced
        return kFfxQualityBalanced;
    case 2: // NVSDK_NGX_PerfQuality_Value_MaxQuality
    case 4: // NVSDK_NGX_PerfQuality_Value_UltraQuality
        return kFfxQualityQuality;
    case 3: // NVSDK_NGX_PerfQuality_Value_UltraPerformance
        return kFfxQualityUltraPerformance;
    case 5: // NVSDK_NGX_PerfQuality_Value_DLAA
        return kFfxQualityNativeAa;
    default:
        return kFfxQualityQuality;
    }
}

float upscaleRatioForNgxQuality(int perfQualityValue) {
    switch (perfQualityValue) {
    case 0:
        return 2.0f;
    case 1:
        return 1.7f;
    case 2:
    case 4:
        return 1.5f;
    case 3:
        return 3.0f;
    case 5:
        return 1.0f;
    default:
        return 1.5f;
    }
}

Dimensions2D computeRenderSize(std::uint32_t outW, std::uint32_t outH, int perfQualityValue) {
    if (outW == 0 || outH == 0) {
        return {};
    }
    const float ratio = upscaleRatioForNgxQuality(perfQualityValue);
    if (ratio <= 1.0f) {
        return {outW, outH};
    }
    auto roundEven = [](std::uint32_t dim, float scale) -> std::uint32_t {
        const auto raw = static_cast<std::uint32_t>(std::lround(static_cast<double>(dim) / scale));
        const std::uint32_t even = (raw + 1u) & ~1u;
        const std::uint32_t minDim = std::min<std::uint32_t>(dim, 16u);
        return std::clamp(even, minDim, dim);
    };
    return {roundEven(outW, ratio), roundEven(outH, ratio)};
}

std::uint32_t ngxCreateFlagsToFfxFlags(std::uint32_t ngxFlags) {
    std::uint32_t flags = 0;
    if ((ngxFlags & kNgxFlagIsHdr) != 0) {
        flags |= kFfxEnableHdr;
    }
    if ((ngxFlags & kNgxFlagMvLowRes) == 0) {
        flags |= kFfxEnableDisplayResMv;
    }
    if ((ngxFlags & kNgxFlagMvJittered) != 0) {
        flags |= kFfxEnableMvJitterCancellation;
    }
    if ((ngxFlags & kNgxFlagDepthInverted) != 0) {
        // DOOM Eternal uses inverted infinite depth when DepthInverted is set.
        flags |= kFfxEnableDepthInverted | kFfxEnableDepthInfinite;
    }
    if ((ngxFlags & kNgxFlagAutoExposure) != 0) {
        flags |= kFfxEnableAutoExposure;
    }
    return flags;
}

FsrBridgeMode parseBridgeMode(std::string_view text) {
    const std::string t = lowerTrimmed(text);
    if (t == "1" || t == "dx12" || t == "d3d12" || t == "on" || t == "true") {
        return FsrBridgeMode::Dx12;
    }
    if (t == "0" || t == "vk" || t == "vulkan" || t == "off" || t == "false") {
        return FsrBridgeMode::Vulkan;
    }
    return FsrBridgeMode::Auto;
}

const char* bridgeModeName(FsrBridgeMode mode) {
    switch (mode) {
    case FsrBridgeMode::Auto:
        return "auto";
    case FsrBridgeMode::Dx12:
        return "dx12";
    case FsrBridgeMode::Vulkan:
        return "vulkan";
    }
    return "unknown";
}

bool shouldUseDx12Bridge(FsrBridgeMode mode, FsrModel model, bool vkFp8Supported, bool dx12Available) {
    if (!dx12Available || mode == FsrBridgeMode::Vulkan) {
        return false;
    }
    if (mode == FsrBridgeMode::Dx12) {
        return true;
    }
    switch (model) {
    case FsrModel::Fsr3:
        return false;
    case FsrModel::Fsr4:
    case FsrModel::Auto:
        return !vkFp8Supported;
    }
    return false;
}

bool needsColorClamp(FsrModel model, std::string_view providerName) {
    if (model == FsrModel::Fsr3) {
        return false;
    }
    if (providerName.rfind("3.", 0) == 0 || providerName.rfind("2.", 0) == 0) {
        return false;
    }
    return true;
}

} // namespace evr::fsr
