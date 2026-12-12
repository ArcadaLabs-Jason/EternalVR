#pragma once

// DLSS history resets on the view's own turns under Route S (stereo_seq/view_jump.hpp,
// docs/rig-findings/dlss-resets.md): a snap turn, a recenter, a head pose found again after a tracking loss.
// The per-eye hook asks for each render whether the layer raises DLSS's "Reset" for it; the evaluation of
// that render then raises it (taa_ngx.hpp). TAA is left alone: its history is the engine's to reject. Only
// with DLSS requested (ETERNALVR_STEREO_DLSS=1); otherwise nothing is read or kept.
//
// ETERNALVR_TEST_DLSS_EVENTS (a rig test, never set by the launcher), a comma list:
//   off      no reset of the layer's own on a turn (the build before them)
//   reset    the resets on a turn on (the default)
//   move     a move over 2 m in one game frame (a teleport) resets too
//   log      each view step over 3 degrees or 0.25 m, each per-eye reset and each DLSS evaluation with
//   "Reset"
//            raised (the game's or the layer's) gets a line, up to kTestLines
//   capture  an in-headset capture (bug_capture.hpp) on each jump and each reset after missed ticks, and
//            another kSettleSeconds later

#include "stereo_seq/eye_tags.hpp"

#include <cstddef>
#include <cstdint>

namespace evr::vkcore::dlss_events {

inline constexpr int kResetLines = 200;
inline constexpr int kTestLines = 400;
inline constexpr double kSettleSeconds = 3.0;

// The per-eye hook, for each render it writes under per-eye TAA: `renderView` holds the eye's written view;
// `missedReset` is the reset the hook raises anyway (missed ticks, a new shot). True when this render's DLSS
// history is reset for a jump of the view (the caller then notes it for the evaluation).
bool onEye(const std::byte* renderView,
           stereo_seq::Eye eye,
           std::uint64_t gameFrame,
           float unitsPerMetre,
           bool missedReset);

// The input mapper sent a snap turn of `degrees` this game frame (the caller passes 0 with snap turn off: a
// smooth turn at a low frame rate sends over kSnapDegrees a frame too). For the reset's line only; any
// thread.
inline constexpr float kSnapDegrees = 15.0f;
void noteTurn(float degrees);
// The room was re-anchored (a recenter, the runtime's recenter, a reconnect, a posture change): `why` is a
// string literal. For the reset's line only; any thread.
void noteAnchor(const char* why);

// ETERNALVR_TEST_DLSS_EVENTS has `log`: the evaluation's line is wanted.
bool evaluationsLogged();
// A DLSS evaluation (`twin`: eye R's feature), its tag's eye and game frame, the game's own "Reset" value and
// whether the layer raised it.
void noteEvaluation(stereo_seq::Eye eye, std::uint64_t gameFrame, bool twin, int gameReset, bool layerReset);

} // namespace evr::vkcore::dlss_events
