#include "features/fsr/fsr_config.hpp"

#include <doctest/doctest.h>

#include <cstring>

using evr::fsr::bridgeModeName;
using evr::fsr::computeRenderSize;
using evr::fsr::Dimensions2D;
using evr::fsr::FsrBridgeMode;
using evr::fsr::FsrModel;
using evr::fsr::kFfxEnableAutoExposure;
using evr::fsr::kFfxEnableDepthInfinite;
using evr::fsr::kFfxEnableDepthInverted;
using evr::fsr::kFfxEnableDisplayResMv;
using evr::fsr::kFfxEnableHdr;
using evr::fsr::kFfxEnableMvJitterCancellation;
using evr::fsr::kFfxQualityBalanced;
using evr::fsr::kFfxQualityNativeAa;
using evr::fsr::kFfxQualityPerformance;
using evr::fsr::kFfxQualityQuality;
using evr::fsr::kFfxQualityUltraPerformance;
using evr::fsr::kNgxFlagAutoExposure;
using evr::fsr::kNgxFlagDepthInverted;
using evr::fsr::kNgxFlagIsHdr;
using evr::fsr::kNgxFlagMvJittered;
using evr::fsr::kNgxFlagMvLowRes;
using evr::fsr::modelName;
using evr::fsr::needsColorClamp;
using evr::fsr::ngxCreateFlagsToFfxFlags;
using evr::fsr::ngxQualityToFfxQuality;
using evr::fsr::parseBridgeMode;
using evr::fsr::parseModel;
using evr::fsr::parseSharpness;
using evr::fsr::parseSwitch;
using evr::fsr::shouldUseDx12Bridge;
using evr::fsr::upscaleRatioForNgxQuality;

TEST_CASE("parseSwitch recognizes boolean environment values") {
    CHECK(parseSwitch("1"));
    CHECK(parseSwitch("ON"));
    CHECK(parseSwitch(" true "));
    CHECK_FALSE(parseSwitch("0", true));
    CHECK_FALSE(parseSwitch("off", true));
    CHECK_FALSE(parseSwitch("FALSE", true));
    CHECK(parseSwitch("", true));
    CHECK_FALSE(parseSwitch("garbage", false));
}

TEST_CASE("parseModel recognizes every FSR model and rejects unknown names") {
    CHECK(parseModel("") == FsrModel::Auto);
    CHECK(parseModel("auto") == FsrModel::Auto);
    CHECK(parseModel("fsr4") == FsrModel::Fsr4);
    CHECK(parseModel(" FSR4_FP8 ") == FsrModel::Fsr4);
    CHECK(parseModel("fsr4_int8") == FsrModel::Fsr4);
    CHECK(parseModel("fsr4_rdna2") == FsrModel::Fsr4);
    CHECK(parseModel("fsr4_lite") == FsrModel::Fsr4);
    CHECK(parseModel("fsr3") == FsrModel::Fsr3);
    CHECK_FALSE(parseModel("dlss").has_value());
    CHECK(modelName(FsrModel::Fsr4) != nullptr);
}

TEST_CASE("parseSharpness handles off, invalid values, and clamping") {
    CHECK_FALSE(parseSharpness("").has_value());
    CHECK_FALSE(parseSharpness("off").has_value());
    CHECK_FALSE(parseSharpness("0").has_value());
    CHECK_FALSE(parseSharpness("-0.2").has_value());
    CHECK_FALSE(parseSharpness("abc").has_value());
    CHECK(parseSharpness("0.25") == doctest::Approx(0.25f));
    CHECK(parseSharpness("1.5") == doctest::Approx(1.0f));
}

TEST_CASE("NGX PerfQualityValue maps to FFX quality modes and render sizes") {
    CHECK(ngxQualityToFfxQuality(5) == kFfxQualityNativeAa);
    CHECK(ngxQualityToFfxQuality(2) == kFfxQualityQuality);
    CHECK(ngxQualityToFfxQuality(1) == kFfxQualityBalanced);
    CHECK(ngxQualityToFfxQuality(0) == kFfxQualityPerformance);
    CHECK(ngxQualityToFfxQuality(3) == kFfxQualityUltraPerformance);

    CHECK(upscaleRatioForNgxQuality(5) == doctest::Approx(1.0f));
    CHECK(upscaleRatioForNgxQuality(2) == doctest::Approx(1.5f));
    CHECK(upscaleRatioForNgxQuality(1) == doctest::Approx(1.7f));
    CHECK(upscaleRatioForNgxQuality(0) == doctest::Approx(2.0f));
    CHECK(upscaleRatioForNgxQuality(3) == doctest::Approx(3.0f));

    CHECK((computeRenderSize(1920, 1080, 5) == Dimensions2D{1920, 1080}));
    CHECK((computeRenderSize(1920, 1080, 2) == Dimensions2D{1280, 720}));
    CHECK((computeRenderSize(1920, 1080, 0) == Dimensions2D{960, 540}));
    CHECK((computeRenderSize(0, 1080, 2) == Dimensions2D{0, 0}));
}

TEST_CASE("ngxCreateFlagsToFfxFlags maps HDR, depth, MV, and auto-exposure bits") {
    // Low-res MVs set (bit 1): display-res MV flag must NOT be set.
    const std::uint32_t typical = ngxCreateFlagsToFfxFlags(kNgxFlagIsHdr | kNgxFlagMvLowRes |
                                                           kNgxFlagDepthInverted | kNgxFlagAutoExposure);
    CHECK(typical ==
          (kFfxEnableHdr | kFfxEnableDepthInverted | kFfxEnableDepthInfinite | kFfxEnableAutoExposure));

    // Full-res jittered MVs.
    const std::uint32_t displayMv = ngxCreateFlagsToFfxFlags(kNgxFlagMvJittered);
    CHECK(displayMv == (kFfxEnableDisplayResMv | kFfxEnableMvJitterCancellation));
}

TEST_CASE("parseBridgeMode and shouldUseDx12Bridge select optimal backend") {
    CHECK(parseBridgeMode("") == FsrBridgeMode::Auto);
    CHECK(parseBridgeMode("auto") == FsrBridgeMode::Auto);
    CHECK(parseBridgeMode("1") == FsrBridgeMode::Dx12);
    CHECK(parseBridgeMode("DX12") == FsrBridgeMode::Dx12);
    CHECK(parseBridgeMode("0") == FsrBridgeMode::Vulkan);
    CHECK(parseBridgeMode("vulkan") == FsrBridgeMode::Vulkan);
    CHECK(std::strcmp(bridgeModeName(FsrBridgeMode::Dx12), "dx12") == 0);

    CHECK_FALSE(shouldUseDx12Bridge(FsrBridgeMode::Dx12, FsrModel::Fsr4, false, false));
    CHECK_FALSE(shouldUseDx12Bridge(FsrBridgeMode::Vulkan, FsrModel::Fsr4, false, true));
    CHECK_FALSE(shouldUseDx12Bridge(FsrBridgeMode::Auto, FsrModel::Fsr3, false, true));
    CHECK(shouldUseDx12Bridge(FsrBridgeMode::Dx12, FsrModel::Fsr3, false, true));
    CHECK(shouldUseDx12Bridge(FsrBridgeMode::Auto, FsrModel::Fsr4, false, true));
    CHECK_FALSE(shouldUseDx12Bridge(FsrBridgeMode::Auto, FsrModel::Fsr4, true, true));
    CHECK(shouldUseDx12Bridge(FsrBridgeMode::Auto, FsrModel::Auto, false, true));
    CHECK_FALSE(shouldUseDx12Bridge(FsrBridgeMode::Auto, FsrModel::Auto, true, true));
}

TEST_CASE("needsColorClamp enables sanitization on FSR 4 / Auto paths") {
    CHECK(needsColorClamp(FsrModel::Fsr4, "4.1.2"));
    CHECK(needsColorClamp(FsrModel::Auto, "4.1.2"));
    CHECK_FALSE(needsColorClamp(FsrModel::Auto, "3.1.6"));
    CHECK_FALSE(needsColorClamp(FsrModel::Fsr3, "3.1.6"));
}
