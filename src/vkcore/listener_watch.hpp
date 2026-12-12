#pragma once

// The audio listener watch (rig tests, ETERNALVR_TEST_LISTENER=1; docs/rig-findings/audio-listener.md).
//
// The engine's listener job (RVA 0x43A1F0 in build 25216728) passes each local player's render view in
// gameFrameReturn_t (vieworg, viewaxis) to idSoundWorld2ManagerLocal::SetListener, which queues it for the
// sound thread and Wwise. A read-only mid hook at that call compares what player 0's listener is given with
// the head views the camera hook wrote last and with the game's own view beneath them, and logs a 10 s line
// (listener_match.hpp). It changes nothing in the game.

#include <cstddef>

namespace evr::vkcore {
struct GameImage;
}

namespace evr::vkcore::listener_watch {

// ETERNALVR_TEST_LISTENER=1, read once.
bool enabled();

// Installs the hook when enabled (once per process); logs where, or why not.
void install(const GameImage& text);

// The camera hook has written its head view into `renderView` (a renderView_t); `gameOrigin` (3 floats) and
// `gameAxis` (9) are the game's own view it replaced. A no-op unless the watch is installed.
void noteHeadView(const std::byte* renderView,
                  const float* gameOrigin,
                  const float* gameAxis,
                  float unitsPerMetre);

} // namespace evr::vkcore::listener_watch
