#pragma once

// DLSS history resets on the view's own jumps (docs/rig-findings/dlss-resets.md). DLSS keeps each eye's
// history and reprojects it by the motion vectors; after a jump of the view in one game frame (a snap turn, a
// recenter, a head pose that comes back from a tracking loss somewhere else) what it kept holds the picture
// back for a few frames. The per-eye hook gives each tick's eye L view (the written origin and axis) to the
// planner; a turn over kJumpDegrees in one game frame raises "Reset" for both eyes' evaluations of that tick,
// so both eyes start again together (a one-eye reset is a one-eye blur flash). Eye R takes eye L's answer for
// the same game frame. A move alone (a teleport) does not reset: on the test PC DLSS let go of the history
// after moves of 4 to 1100 m by itself, the reset changing nothing measurable, while after turns of 25 and 45
// degrees the picture without a reset stayed 10 to 17 % further from the settled one over the next 8 frames.
// Frames after missed ticks are not compared: the missed-tick reset (TaaResetPlanner) covers them. No engine
// code here, so it is tested on every platform.

#include <array>
#include <cstdint>

namespace evr::stereo_seq {

// A view as the per-eye hook wrote it: the origin (game units) and the axis (forward, left, up).
struct ViewSample {
    std::array<float, 3> origin{};
    std::array<float, 9> axis{};
};

// How far the view turned (degrees, about any axis) and moved (metres) from one view to the next.
struct ViewStep {
    float degrees = 0.0f;
    float metres = 0.0f;
};
ViewStep viewStep(const ViewSample& from, const ViewSample& to, float unitsPerMetre);

// The smallest snap turn the settings offer is 15 degrees (input::kMinSnapTurnDegrees). The fastest smooth
// turn (400 degrees a second) with a fast head turn stays under 8 degrees a game frame at 90 frames a second;
// at 60 frames a second it reaches about 12, at 30 the stick alone 13 and with the head over 20. Such a turn
// goes on for many frames, so only its first frame over the limit resets (below).
// A move of 2 metres in one game frame is a teleport's (comfort::TeleportWatch): the fastest motion of the
// player's own, a booster's throw at 75 metres a second, moves under 1 metre a game frame at 90 frames a
// second; a fall into a pit can go faster, and a reset on its frames costs as little.
inline constexpr float kJumpDegrees = 12.0f;
inline constexpr float kJumpMetres = 2.0f;
// A turn over kJumpDegrees right after a frame that also turned over it continues a sustained turn (a fast
// smooth turn on a slow PC) and does not reset again, unless it turned this much more than that frame did (a
// snap of the smallest size on top of it). A frame time that jitters at 30 frames a second (25 to 45 ms)
// moves a 700 degrees a second turn by 14 degrees between frames at most.
inline constexpr float kSustainedRiseDegrees = 15.0f;
// The rate cap behind it: at most kCapResets resets on jumps in any kCapFrames game frames (a second at 90
// frames a second); two snaps a second apart both reset, a fourth snap within the second does not.
inline constexpr int kCapResets = 3;
inline constexpr std::uint64_t kCapFrames = 90;

enum class JumpKind : std::uint8_t {
    None,
    Turn, // turned over kJumpDegrees (and maybe moved)
    Move, // moved over kJumpMetres, turned less
};
const char* jumpKindName(JumpKind kind);

struct JumpDecision {
    JumpKind kind = JumpKind::None;
    ViewStep step; // from eye L's view of the previous game frame (zero when not compared)
    bool compared = false;
    bool reset = false;     // both eyes' DLSS history is reset for this game frame
    bool sustained = false; // a turn that continues the frame before's: no reset
    bool capped = false;    // a reset the rate cap held
};

class ViewJumpPlanner {
public:
    // A rig test (ETERNALVR_TEST_DLSS_EVENTS=move): a move over kJumpMetres resets too.
    explicit ViewJumpPlanner(bool resetMoves = false) : resetMoves_(resetMoves) {}

    // Eye L's view of game frame `gameFrame`. Compared with eye L's view of the game frame before it; a frame
    // after missed ticks (or the first) is not compared.
    JumpDecision onLeft(std::uint64_t gameFrame, const ViewSample& view, float unitsPerMetre);
    // Eye R's render of `gameFrame`: true when eye L's render of the same game frame was reset.
    bool onRight(std::uint64_t gameFrame) const;

private:
    bool resetMoves_ = false;
    ViewSample last_;
    std::uint64_t lastFrame_ = 0;  // eye L's last game frame (0: none)
    std::uint64_t resetFrame_ = 0; // the game frame eye L was reset at last (0: none)
    float lastDegrees_ = 0.0f;     // the last compared frame's turn (0 after a frame not compared)
    std::array<std::uint64_t, kCapResets> recent_{}; // the game frames of the last resets on a jump (0: none)
};

} // namespace evr::stereo_seq
