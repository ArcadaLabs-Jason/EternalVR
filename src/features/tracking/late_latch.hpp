#pragma once

// Late latch (ETERNALVR_LATE_LATCH=1, off by default; docs/rig-findings/late-latch.md): the head located
// again when the render starts drawing a game frame, and the frame's view turned to it.
//
// The camera hook builds a game frame's view from the head it locates there (the body, aim and hands come
// from it too), and the render latches that view later: held to the headset, about a display period later.
// Here the head located at the latch replaces the camera hook's ORIENTATION only, for the view that is drawn
// and the pose that is submitted with it:
//
// - the head-centred view axis is the camera hook's turned by the head's turn since then, inside the same
//   body frame (composeHeadAxis(body, late head)); its origin stays where the camera hook put it;
// - each eye turns about the head centre with the head: its offset and axis from the late head
//   (eyeViewInWorld), and the eye pose submitted is the late head composed with the same eye-in-head pose;
// - the position (LOCAL) stays the camera hook's, so the room-scale lean cap and the head's collision fade
//   keep deciding where the head is.
//
// The game's own state built from the camera hook's head (aim, body, hands and gun, the GUI) is left as it
// is: it was simulated before the latch. Pure math on the layer's types: no OpenXR or Windows here.

#include "common/pose.hpp"
#include "common/quat.hpp"
#include "common/vector.hpp"
#include "xr_math/head_view.hpp"
#include "xr_math/stereo_view.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>

namespace evr::tracking::late_latch {

// Why a game frame keeps the camera hook's head (the 10 s line counts them).
enum class Gate : std::uint8_t {
    Eligible,   // a late head may replace it
    Cutscene,   // a cutscene, or one of its frames shown around the player
    GameCamera, // the game drives the view: a forced view, a glory kill or pickup camera, the hands animation
    Menu,       // a menu over the game (its 3D model is placed from the camera hook's head)
    Demon,      // piloting a demon (its models are placed on the camera hook's view)
    Mode,       // not head-tracked mono or Route S with both eyes each tick
    kCount
};

const char* gateName(Gate gate);

// What a game frame's view was built from at the camera hook.
struct Base {
    xr_math::IdViewAxis body; // the body frame the head was composed into (id Tech axes)
    Quat headGame;            // the head in the game's room space (OpenXR axes) composed into the view
    Pose headLocal;           // the head in LOCAL as submitted (with any test sway)
    bool stereo = false;      // the eyes below are valid
    // Each eye in the head: as submitted (the runtime's) and as rendered (with the player's eye separation).
    std::array<Pose, 2> eyeInHead{};
    std::array<Pose, 2> gameEyeInHead{};
    float unitsPerMetre = 1.0f;
};

// The frame's view from the late head.
struct View {
    Pose headLocal;                           // submitted: the late orientation, the camera hook's position
    xr_math::IdViewAxis axis;                 // the head-centred view axis
    std::array<xr_math::IdEyeView, 2> eyes{}; // each eye's offset from the head-centred origin and its axis
    std::array<Pose, 2> eyeLocal{};           // each eye's pose in LOCAL, submitted
    float turnDegrees = 0.0f;                 // the late head against the camera hook's
};

// No head turns further than this between the camera hook and the latch (about 1.5 display periods at 90 Hz
// even at 1000 degrees a second): a larger turn is taken as a tracking error and the frame keeps its view.
inline constexpr float kMaxTurnDegrees = 15.0f;

// The angle between two orientations, in degrees (0 to 180).
float turnDegrees(Quat from, Quat to);

// The view for `lateHeadLocal` (LOCAL, OpenXR axes, unit length; the test sway already applied), or nullopt
// when it is not finite or turned further than `maxDegrees` from base.headLocal. An orientation equal to the
// camera hook's gives the camera hook's own view and eyes.
std::optional<View> lateView(const Base& base, Quat lateHeadLocal, float maxDegrees = kMaxTurnDegrees);

// The head's late axis is drawn if a render view's previous view matrix (idRenderView::inverseViewMatrix,
// 16 floats, the camera's axes in its rows or columns) holds a direction closer to `late` than to `early`:
// the check that the renderer drew what the latch wrote. nullopt when the two forwards are too close to tell.
std::optional<bool> drewLateForward(const float* inverseView, Vec3 early, Vec3 late);

// What one latch of a game frame does about the frame's head. The caller holds one lock across the whole
// decision (the step, the location and the result), so a frame is decided once and every latch of it draws
// the same head: a latch that comes while another decides waits for it.
enum class Step : std::uint8_t {
    Take,   // decided: draw what was decided (late or the camera hook's)
    Locate, // undecided: locate the head now and decide
    Keep,   // undecided and may not locate (eye R's chain) or not eligible: decide on the camera hook's head
};
Step step(bool decided, bool mayLocate, Gate gate);

// The axis the camera hook writes, its bits made different from every axis in `taken` (count of them): the
// latch finds a frame's record by the axis bits, and a still head writes the same bits frame after frame, so
// a latch could take the newer frame's record. Steps forward.x one float at a time (about 1e-7, nothing on
// screen).
using AxisBits = std::array<float, 9>;
AxisBits distinctAxis(AxisBits axis, const AxisBits* taken, std::size_t count);

} // namespace evr::tracking::late_latch
