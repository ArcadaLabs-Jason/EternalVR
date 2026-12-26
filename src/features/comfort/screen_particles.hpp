#pragma once

// The game's screen particles in the headset (ETERNALVR_SCREEN_PARTICLES, docs/rig-findings/gk-streaks.md).
//
// The game draws some effects as particles placed a hand's breadth in front of the player's eye
// (pm_screenParticleOffset, 0.095 m), along the player's own view and sized for the flat screen's FOV: the
// red-orange streaks round the view after a glory kill in The Ancient Gods' first map are one. In the
// headset they cannot look as they do on the flat screen:
// - they cover the flat screen's frustum, not the eye's: a box with hard edges in a wider view;
// - they follow the game's view, which is the weapon hand's aim under hand aim, not the head;
// - at that distance the eyes, 6.4 cm apart, see them about 37 degrees apart: no depth the eyes can join.
// So in a head-tracked view they are hidden (the game's own hide of a screen particle, each game frame): the
// effect is gone, not boxed. `game` keeps them as the game draws them (a rig comparison). No OpenXR or
// Windows here.

#include <optional>
#include <string_view>

namespace evr::comfort {

enum class ScreenParticles { Hidden, Game };

// "hidden" or "game", any case, surrounding spaces ignored; nullopt otherwise.
std::optional<ScreenParticles> parseScreenParticles(std::string_view text);
const char* screenParticlesName(ScreenParticles mode);

// The setting from the variable's text: unset or empty is the default (hidden); anything else unknown is the
// default too, with `known` false so the caller can log it.
ScreenParticles screenParticlesFrom(std::optional<std::string_view> text, bool& known);

// Whether a screen particle's update this game frame is replaced by the game's hide: only when hidden and
// the multiplayer guard allows touching the game.
bool hideScreenParticle(ScreenParticles mode, bool guardAllows);

} // namespace evr::comfort
