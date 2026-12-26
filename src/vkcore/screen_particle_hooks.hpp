#pragma once

// The game's screen particles hidden in a head-tracked view (features/comfort/screen_particles.hpp,
// docs/rig-findings/gk-streaks.md; Steam build 25216728).
//
// The player view's screen particle update (RVA 0x1484D60, called from the player view's per-frame update)
// places each live screen particle's render entity at the player view's own origin plus
// pm_screenParticleOffset along its view, with its view axis and two scales from its FOV, then updates the
// entity (RVA 0x18DBF20) once, and again with its fade near the end. Two edit hooks, on the instruction
// before each of those calls, replace the update with the game's own hide of the entity (RVA 0x18DE920,
// which the same function calls for a particle its view leaves out) and resume after the call; the slot's
// end of life is the game's as before. Located by signature (unique), the three calls' targets checked
// (both updates the same function, the hide's first bytes; no build ID check); anything missing leaves the
// game untouched and logs why, once.

namespace evr::vkcore {

// Locates and installs the hooks once per process (head-tracked views only); later calls return the first
// result. Reads ETERNALVR_SCREEN_PARTICLES (hidden by default, `game` keeps them).
bool installScreenParticleHooks();

} // namespace evr::vkcore
