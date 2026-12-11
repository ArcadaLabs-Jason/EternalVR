#pragma once

// The Fortress of Doom's old computer under the motion controllers (features/input/arcade.hpp,
// docs/rig-findings/arcade-controls.md).
//
// Each game frame the camera hook reads the player's idPlayer::inhibitFlags (+0x87FC; the computer's close-up
// sets 0x1F87F) and lastUsedInteractable (+0x5B20, an idManagedClassPtr: the object at +8); when that
// object's class is idInteractable_Doom (its vtable's RTTI name), its currentScreen (+0x2B50) and
// playerActivator (+0x2B80). The offsets are the type info's, the same on Steam build 25216728 and Game
// Pass 1.0.56.0 (both images' tables); every read is guarded, on a known build only. While a screen is up,
// the mapper holds the gameplay actions back as under a menu (the pause action still goes, as the Escape key)
// and the XInput import answers pad 0 with the controllers as a pad (arcadePad), merged with a real pad as
// the virtual gamepad does. Off with ETERNALVR_ARCADE=0.

#include "features/input/arcade.hpp"

#include <cstddef>
#include <optional>

namespace evr::vkcore::controllers {

// install(): with the user-command hook on a known build. Puts the XInput replacement in when the virtual
// gamepad did not (installXInputHook); false (logged) when off or it cannot go in.
bool installArcade();

// The camera hook, every game frame with the controllers attached.
void noteArcadeFrame(const std::byte* player);

// Any thread: the computer's screen that is up (Closed when the watch is off).
input::ArcadeScreen arcadeScreen();

// The mapper, each run: the input frame it mapped, for the pad.
void publishArcadeFrame(const input::InputFrame& frame);

// The XInput replacement: the controllers' pad while a screen is up and the mapper's frame is fresh; nullopt
// otherwise (the game gets XInput's own answer).
std::optional<input::PadState> arcadePadNow();

} // namespace evr::vkcore::controllers
