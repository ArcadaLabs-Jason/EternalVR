#pragma once

// A rig test of a head tracking loss without a headset (docs/rig-findings/dlss-resets.md):
// ETERNALVR_TEST_TRACKING_LOSS=<at>,<seconds>[,invalid|frozen|drift] (seconds on the debug schedule's clock,
// debug_commands.hpp; never set by the launcher). From `at` for `seconds`:
//   invalid  the head's pose has no valid orientation: the camera hook writes no view (the game's own view,
//            mono), as with a runtime that reports the head as not tracked
//   frozen   the head keeps the pose it had at `at` (the runtime's last pose held, as a headset whose cameras
//            lost the room keeps reporting); at the end it is where the head is now, in one frame
//   drift    the head's pose turned 25 degrees about the vertical and moved 0.3 m, in one frame, and back at
//            the end (a pose drifting on the inertial sensors alone, then found again)
// Unset: one relaxed load per call.

#include "common/quat.hpp"
#include "common/vector.hpp"

namespace evr::vkcore::test_tracking_loss {

// The camera hook: the head counts as not tracked now (invalid).
bool lost();
// The camera hook, with the head's pose as it will be used: replaced by the held one while frozen, turned and
// moved while drifting.
void hold(Quat& orientation, Vec3& position);

} // namespace evr::vkcore::test_tracking_loss
