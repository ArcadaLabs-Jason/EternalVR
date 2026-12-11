#include "stereo_seq/seq_settings.hpp"

#include <doctest/doctest.h>

#include <string>
#include <string_view>

namespace seq = evr::stereo_seq;

// The holds of the layer's features outside Route S's own sets (seq_settings.hpp): each cvar and value as the
// feature wrote it from a literal before it moved onto the list (box-run, 2026-11-22), so the move changed no
// value.

TEST_CASE("feature holds: Sharpening holds r_sharpening at the setting's strength, compared as a float") {
    const std::string strength = "1.5";
    const seq::CvarExpectation c = seq::sharpeningCvar(strength);
    CHECK(std::string(c.name) == "r_sharpening");
    CHECK(std::string(c.value) == "1.5");
    CHECK(c.fraction);
    CHECK_FALSE(c.yields);
}

TEST_CASE("feature holds: the keyboard prompts hold swf_platformOverride at 2") {
    const seq::CvarExpectation c = seq::keyboardPromptsCvar();
    CHECK(std::string(c.name) == "swf_platformOverride");
    CHECK(std::string(c.value) == "2");
}

TEST_CASE("feature holds: Parallel Eye Rendering holds the old depth downsample and the flares off") {
    CHECK(std::string(seq::parallelEyesDepthDownscaleCvar().name) == "r_useNewDepthDownscale");
    CHECK(std::string(seq::parallelEyesDepthDownscaleCvar().value) == "0");
    CHECK(std::string(seq::parallelEyesFlaresCvar().name) == "r_skipFlares");
    CHECK(std::string(seq::parallelEyesFlaresCvar().value) == "1");
}

TEST_CASE("feature holds: hand aim's reticle hold writes the game's no-reticle style") {
    CHECK(std::string(seq::reticleHoldCvar().name) == "hud_reticle_styleOverride");
    CHECK(std::string(seq::reticleHoldCvar().value) == "0");
}

TEST_CASE("feature holds: the climb-look cvars turn the wall-climb takeover and its dead zone off") {
    const auto& c = seq::climbLookCvars();
    REQUIRE(c.size() == seq::kClimbLookCvarCount);
    REQUIRE(c.size() == 2);
    CHECK(std::string(c[0].name) == "wallclimb_takeoverViewAngles");
    CHECK(std::string(c[0].value) == "0");
    CHECK(std::string(c[1].name) == "wallclimb_deadZone_enable");
    CHECK(std::string(c[1].value) == "0");
}

TEST_CASE("feature holds: the thumb-rest wheel holds the game's slowdown off") {
    CHECK(std::string(seq::restWheelSlowdownCvar().name) == "weaponWheel_slowTimeScale");
    CHECK(std::string(seq::restWheelSlowdownCvar().value) == "1");
}
