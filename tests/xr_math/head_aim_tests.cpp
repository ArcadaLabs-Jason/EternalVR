#include "xr_math/head_aim.hpp"

#include "support/approx.hpp"

#include <doctest/doctest.h>

#include <cmath>
#include <cstddef>
#include <limits>
#include <numbers>
#include <vector>

using evr::Quat;
using evr::Vec3;
using evr::test::approxEqual;
using evr::xr_math::anglesFromAxis;
using evr::xr_math::axisFromAngles;
using evr::xr_math::cameraBodyYaw;
using evr::xr_math::HeadAimState;
using evr::xr_math::headAimStep;
using evr::xr_math::headAngles;
using evr::xr_math::IdAngles;
using evr::xr_math::isOrthonormal;
using evr::xr_math::normalize180;
using evr::xr_math::noteWritten;
using evr::xr_math::openXrToIdTech;
using evr::xr_math::viewHeadYaw;

namespace {

float radians(float degrees) {
    return degrees * std::numbers::pi_v<float> / 180.0f;
}

bool approxAngles(const IdAngles& a, const IdAngles& b, float epsilon = 1e-2f) {
    return approxEqual(normalize180(a.pitch - b.pitch), 0.0f, epsilon) &&
           approxEqual(normalize180(a.yaw - b.yaw), 0.0f, epsilon) &&
           approxEqual(normalize180(a.roll - b.roll), 0.0f, epsilon);
}

} // namespace

TEST_CASE("angles wrap into [-180, 180)") {
    CHECK(approxEqual(normalize180(190.0f), -170.0f));
    CHECK(approxEqual(normalize180(-190.0f), 170.0f));
    CHECK(approxEqual(normalize180(540.0f), -180.0f));
    CHECK(approxEqual(normalize180(45.0f), 45.0f));
}

TEST_CASE("idAngles follow the id Tech convention") {
    // Yaw turns toward +Y (left); positive pitch looks down.
    CHECK(approxEqual(axisFromAngles({0.0f, 90.0f, 0.0f}).forward, Vec3{0.0f, 1.0f, 0.0f}));
    CHECK(approxEqual(axisFromAngles({30.0f, 0.0f, 0.0f}).forward,
                      Vec3{std::cos(radians(30.0f)), 0.0f, -0.5f}));
    CHECK(approxEqual(axisFromAngles({0.0f, 0.0f, 0.0f}).left, Vec3{0.0f, 1.0f, 0.0f}));
    CHECK(isOrthonormal(axisFromAngles({-25.0f, 130.0f, 10.0f})));
}

TEST_CASE("angles survive a round trip through the axis") {
    for (const IdAngles a : {IdAngles{0.0f, 0.0f, 0.0f}, IdAngles{-40.0f, 170.0f, 0.0f},
                             IdAngles{20.0f, -60.0f, 15.0f}, IdAngles{85.0f, 45.0f, -30.0f}}) {
        CHECK(approxAngles(anglesFromAxis(axisFromAngles(a)), a));
    }
}

TEST_CASE("head angles come from the headset orientation") {
    // Head turned 30 degrees left and tilted 20 degrees up in OpenXR terms.
    const Quat yaw = Quat::fromAxisAngle(Vec3{0.0f, 1.0f, 0.0f}, radians(30.0f));
    const Quat pitch = Quat::fromAxisAngle(Vec3{1.0f, 0.0f, 0.0f}, radians(20.0f));
    const IdAngles a = headAngles(openXrToIdTech(yaw * pitch));
    CHECK(approxEqual(a.yaw, 30.0f, 1e-2f));
    CHECK(approxEqual(a.pitch, -20.0f, 1e-2f)); // looking up is negative pitch
}

TEST_CASE("head aim moves the game's angles to body plus head") {
    HeadAimState state;
    // Mouse yaw 10, game pitch 5; head 30 left, 20 up.
    auto step = headAimStep(state, {5.0f, 10.0f, 0.0f}, 0.0f, {-20.0f, 30.0f, 0.0f}, false);
    CHECK(approxEqual(step.bodyYaw, 10.0f));
    CHECK(approxEqual(step.deltaYaw, 30.0f));
    CHECK(approxEqual(step.deltaPitch, -25.0f));
    noteWritten(state, 30.0f);
    // Next frame the game shows 40 (applied) plus 5 of mouse; the head moved to 35.
    step = headAimStep(state, {-20.0f, 45.0f, 0.0f}, 30.0f, {-18.0f, 35.0f, 0.0f}, false);
    CHECK(approxEqual(step.bodyYaw, 15.0f));
    CHECK(approxEqual(step.deltaYaw, 5.0f));
    CHECK(approxEqual(step.deltaPitch, 2.0f));
}

TEST_CASE("head aim wraps yaw across 180 degrees") {
    HeadAimState state;
    headAimStep(state, {0.0f, 170.0f, 0.0f}, 0.0f, {0.0f, 175.0f, 0.0f}, false);
    noteWritten(state, 175.0f);
    const auto step = headAimStep(state, {0.0f, -15.0f, 0.0f}, 175.0f, {0.0f, -170.0f, 0.0f}, false);
    // Game yaw -15 = body + 175, so the body is 170; the head moved 15 degrees further left.
    CHECK(approxEqual(step.bodyYaw, 170.0f));
    CHECK(approxEqual(step.deltaYaw, 15.0f));
}

TEST_CASE("a delta the game sets to a value of its own re-aims the view the head had") {
    HeadAimState state;
    headAimStep(state, {0.0f, 0.0f, 0.0f}, 0.0f, {0.0f, 40.0f, 0.0f}, false);
    noteWritten(state, 40.0f);
    // A teleport sets the view to yaw 100: the view stays there, the body takes the head's 40 out of it.
    const auto step = headAimStep(state, {0.0f, 100.0f, 0.0f}, 100.0f, {0.0f, 40.0f, 0.0f}, true);
    CHECK_FALSE(step.restoredWrite);
    CHECK(approxEqual(step.bodyYaw, 60.0f));
    CHECK(approxEqual(step.deltaYaw, 0.0f));
}

TEST_CASE("after a cutscene the game holds the delta at a value head aim wrote") {
    // Measured on the rig: at the end of the e1m1 intro the delta yaw is 118.57 (body 90 + head 28.57),
    // and for about 3 s the game puts it back to 118.57 every frame while the head keeps moving.
    HeadAimState state;
    auto step = headAimStep(state, {0.0f, 90.0f, 0.0f}, 90.0f, {0.0f, 28.57f, 0.0f}, false);
    CHECK(approxEqual(step.bodyYaw, 90.0f));
    noteWritten(state, 118.57f);
    step = headAimStep(state, {0.0f, 118.57f, 0.0f}, 118.57f, {0.0f, 28.62f, 0.0f}, false);
    CHECK(approxEqual(step.bodyYaw, 90.0f));
    noteWritten(state, 118.62f);
    for (float head : {28.68f, 20.0f, -12.0f, -14.06f}) {
        step = headAimStep(state, {0.0f, 118.57f, 0.0f}, 118.57f, {0.0f, head, 0.0f}, true);
        CHECK(step.restoredWrite);
        CHECK(approxEqual(step.bodyYaw, 90.0f));
        CHECK(approxEqual(step.deltaYaw, head - 28.57f, 1e-3f));
        noteWritten(state, 118.57f + step.deltaYaw);
    }
    // The hold ends; the last write (90 - 14.06) stands and the body is still 90.
    step = headAimStep(state, {0.0f, 75.94f, 0.0f}, 75.94f, {0.0f, -14.24f, 0.0f}, false);
    CHECK(approxEqual(step.bodyYaw, 90.0f, 1e-3f));
    // Once the snapshot has left the ring of recent writes, the same value counts as the game's own.
    for (int i = 0; i < 100; ++i) {
        noteWritten(state, 75.94f + static_cast<float>(i) * 0.01f);
    }
    step = headAimStep(state, {0.0f, 118.57f, 0.0f}, 118.57f, {0.0f, 0.0f, 0.0f}, true);
    CHECK_FALSE(step.restoredWrite);
}

TEST_CASE("a delta reset every frame to a value of the game's own does not move the body") {
    HeadAimState state;
    auto step = headAimStep(state, {0.0f, 90.0f, 0.0f}, 90.0f, {0.0f, 30.0f, 0.0f}, false);
    noteWritten(state, 120.0f);
    for (float head : {29.0f, 27.0f, 20.0f}) {
        // The first reset re-aims the view that held the head's 30; the hold keeps that, so the body
        // stays at 60 and the head turns the view from there.
        step = headAimStep(state, {0.0f, 90.0f, 0.0f}, 90.0f, {0.0f, head, 0.0f}, true);
        CHECK_FALSE(step.restoredWrite);
        CHECK(approxEqual(step.bodyYaw, 60.0f));
        CHECK(approxEqual(step.deltaYaw, head - 30.0f));
        noteWritten(state, 90.0f + head - 30.0f);
    }
}

TEST_CASE("head aim clamps the pitch target") {
    HeadAimState state;
    const auto step = headAimStep(state, {0.0f, 0.0f, 0.0f}, 0.0f, {95.0f, 0.0f, 0.0f}, false, false, 89.0f);
    CHECK(approxEqual(step.deltaPitch, 89.0f));
}

TEST_CASE("test head sway turns the head left and up at a quarter period, and is level at the ends") {
    using evr::xr_math::headSway;
    const IdAngles quarterYaw = headAngles(openXrToIdTech(headSway(20.0f, 0.0f, 4.0f, 1.0)));
    CHECK(approxAngles(quarterYaw, {0.0f, 20.0f, 0.0f}));
    const IdAngles quarterPitch = headAngles(openXrToIdTech(headSway(0.0f, 10.0f, 4.0f, 1.0)));
    CHECK(approxAngles(quarterPitch, {-10.0f, 0.0f, 0.0f})); // id Tech pitch is positive looking down
    const IdAngles threeQuarters = headAngles(openXrToIdTech(headSway(20.0f, 0.0f, 4.0f, 7.0)));
    CHECK(approxAngles(threeQuarters, {0.0f, -20.0f, 0.0f}));
    CHECK(approxAngles(headAngles(openXrToIdTech(headSway(20.0f, 10.0f, 4.0f, 8.0))), {0.0f, 0.0f, 0.0f}));
    const Quat off = headSway(20.0f, 10.0f, 0.0f, 1.0);
    CHECK(approxEqual(off.w, 1.0f));
}

TEST_CASE("the test roll sway rolls the head about its own forward axis and nothing else") {
    using evr::xr_math::headRollSway;
    const Quat quarter = headRollSway(15.0f, 4.0f, 1.0);
    const IdAngles a = evr::xr_math::anglesFromAxis(evr::xr_math::viewAxisFromQuat(openXrToIdTech(quarter)));
    CHECK(std::fabs(a.roll) == doctest::Approx(15.0f).epsilon(1e-3));
    CHECK(a.yaw == doctest::Approx(0.0f));
    CHECK(a.pitch == doctest::Approx(0.0f));
    // About the head's own forward: on a head turned 30 degrees, the yaw stays 30.
    const Quat turned = evr::xr_math::headTurn(30.0f, 0.0f) * quarter;
    const IdAngles b = evr::xr_math::anglesFromAxis(evr::xr_math::viewAxisFromQuat(openXrToIdTech(turned)));
    CHECK(b.yaw == doctest::Approx(30.0f).epsilon(1e-3));
    CHECK(std::fabs(b.roll) == doctest::Approx(15.0f).epsilon(1e-3));
    CHECK(approxEqual(headRollSway(15.0f, 4.0f, 2.0).w, 1.0f)); // level at half the period
    CHECK(approxEqual(headRollSway(0.0f, 4.0f, 1.0).w, 1.0f));
}

TEST_CASE("the held test head turn is the sway's quarter-period peak") {
    using evr::xr_math::headSway;
    using evr::xr_math::headTurn;
    CHECK(approxAngles(headAngles(openXrToIdTech(headTurn(20.0f, 10.0f))),
                       headAngles(openXrToIdTech(headSway(20.0f, 10.0f, 4.0f, 1.0)))));
    CHECK(approxAngles(headAngles(openXrToIdTech(headTurn(-150.0f, 0.0f))), {0.0f, -150.0f, 0.0f}));
}

TEST_CASE("the test sway around a held view turns about the vertical with the head held tilted") {
    using evr::xr_math::headSway;
    using evr::xr_math::headSwayAround;
    using evr::xr_math::headTurn;
    // No base: the sway itself; a yaw base alone: the sway turned by it (the four-value form).
    CHECK(approxAngles(headAngles(openXrToIdTech(headSwayAround(0.0f, 0.0f, 20.0f, 0.0f, 4.0f, 1.0))),
                       headAngles(openXrToIdTech(headSway(20.0f, 0.0f, 4.0f, 1.0)))));
    CHECK(approxAngles(headAngles(openXrToIdTech(headSwayAround(180.0f, 0.0f, 0.0f, 0.0f, 4.0f, 1.0))),
                       headAngles(openXrToIdTech(headTurn(180.0f, 0.0f)))));
    // Held 60 degrees down (id Tech pitch 60), the yaw sway changes the yaw only, at every phase.
    for (const double t : {0.0, 0.5, 1.0, 2.5, 3.0}) {
        const IdAngles a = headAngles(openXrToIdTech(headSwayAround(30.0f, -60.0f, 8.0f, 0.0f, 4.0f, t)));
        const float sway = 8.0f * static_cast<float>(std::sin(2.0 * std::numbers::pi * t / 4.0));
        CHECK(approxAngles(a, {60.0f, 30.0f + sway, 0.0f}));
    }
}

TEST_CASE("angles read from game memory must be plausible before head aim writes from them") {
    CHECK(evr::xr_math::plausible(IdAngles{-15.0f, 179.9f, 0.0f}));
    CHECK(evr::xr_math::plausible(IdAngles{720.0f, -540.0f, 3.0f}));
    CHECK_FALSE(evr::xr_math::plausible(IdAngles{std::nanf(""), 0.0f, 0.0f}));
    CHECK_FALSE(evr::xr_math::plausible(IdAngles{0.0f, std::numeric_limits<float>::infinity(), 0.0f}));
    CHECK_FALSE(evr::xr_math::plausible(IdAngles{0.0f, 0.0f, -std::numeric_limits<float>::infinity()}));
    CHECK_FALSE(evr::xr_math::plausible(IdAngles{0.0f, 3.0e7f, 0.0f}));
}

// Head aim on a rotating platform (docs/rig-findings/platform-spin.md): the game turns the delta head aim
// wrote a little every tick, and the body must turn by the platform's turn only, wherever the head or the
// aiming hand turns.

namespace {

struct Frame {
    float head = 0.0f;    // the head's (or the aiming hand's) yaw
    float turn = 0.0f;    // the platform's turn this tick, added to head aim's last write; 0: no rewrite
    float command = 0.0f; // the user command's yaw (a snap turn moves it, not the delta)
};

struct Ride {
    std::vector<float> bodies;
    HeadAimState state;
    float lastGameYaw = 0.0f; // command + delta the game built the last frame's view from
};

// Each frame the game turns the delta head aim wrote by the frame's turn, and head aim steps from that
// frame's head yaw. Checks that the game's yaw is body + head once head aim wrote.
Ride ride(const std::vector<Frame>& frames, float startDelta = 0.0f) {
    Ride r;
    float delta = startDelta;
    bool first = true;
    for (const Frame& f : frames) {
        const bool rewrote = !first && f.turn != 0.0f;
        if (rewrote) {
            delta = normalize180(delta + f.turn); // the platform turns the player
        }
        r.lastGameYaw = normalize180(f.command + delta);
        const auto step =
            headAimStep(r.state, {0.0f, r.lastGameYaw, 0.0f}, delta, {0.0f, f.head, 0.0f}, rewrote);
        delta = normalize180(delta + step.deltaYaw);
        noteWritten(r.state, delta);
        CHECK(approxEqual(normalize180(f.command + delta - step.bodyYaw - f.head), 0.0f, 1e-3f));
        r.bodies.push_back(step.bodyYaw);
        first = false;
    }
    return r;
}

std::vector<Frame> turning(const std::vector<float>& heads, float turn) {
    std::vector<Frame> frames;
    for (const float head : heads) {
        frames.push_back({head, turn, 0.0f});
    }
    return frames;
}

// The body expected after each frame: the start plus every turn and command so far.
void checkBodies(const Ride& r, const std::vector<Frame>& frames, float start = 0.0f) {
    float expected = start;
    for (std::size_t i = 0; i < frames.size(); ++i) {
        if (i > 0) {
            expected += frames[i].turn;
        }
        CHECK(approxEqual(normalize180(r.bodies[i] - expected - frames[i].command), 0.0f, 1e-3f));
    }
}

} // namespace

TEST_CASE("on a rotating platform the body turns with the platform only, wherever the head turns") {
    // The game turns the player 0.37 degrees a tick. The head (or the aiming hand) turns 10 degrees left,
    // back, and 10 right while the platform carries the player. Until 2026-12 every frame of the ride took
    // the delta to hold the head yaw of the ride's first frame, and the body turned by the head's yaw since
    // then in every frame: 10 degrees a frame (over 600 degrees a second) with the head 10 degrees off. (A
    // turn that brings the delta back onto a value head aim wrote in the last 32 frames reads as that write
    // put back: the turn is not a round number here, as a platform's per-frame turn is not.)
    std::vector<float> heads;
    for (int i = 0; i < 40; ++i) {
        heads.push_back(i < 10 ? 0.0f : i < 20 ? 10.0f : i < 30 ? 0.0f : -10.0f);
    }
    const auto frames = turning(heads, 0.37f);
    checkBodies(ride(frames), frames);
}

TEST_CASE(
    "a still head on a rotating platform, and a platform that turns the other way, keep the body exact") {
    const std::vector<float> still(30, 25.0f);
    std::vector<float> sweep;
    for (int i = 0; i < 30; ++i) {
        sweep.push_back(-40.0f + 3.0f * static_cast<float>(i));
    }
    for (const auto& heads : {still, sweep}) {
        const auto frames = turning(heads, -0.8f);
        checkBodies(ride(frames), frames);
    }
}

TEST_CASE("a platform that starts and stops under a moving head turns the body only while it turns") {
    std::vector<Frame> frames;
    for (int i = 0; i < 36; ++i) {
        const float head = -12.0f + 0.9f * static_cast<float>(i);
        frames.push_back({head, i >= 8 && i < 24 ? 0.37f : 0.0f, 0.0f});
    }
    checkBodies(ride(frames), frames);
}

TEST_CASE("a snap turn on a rotating platform turns the body by the snap once, then the platform goes on") {
    std::vector<Frame> frames;
    for (int i = 0; i < 30; ++i) {
        const float head = i < 12 ? 6.0f : -4.0f;
        frames.push_back(
            {head, 0.37f, i >= 15 ? 45.0f : 0.0f}); // the snap lands in the user command at frame 15
    }
    checkBodies(ride(frames), frames);
}

TEST_CASE("a ride across 180 degrees keeps the body exact") {
    std::vector<float> heads;
    for (int i = 0; i < 60; ++i) {
        heads.push_back(i < 30 ? 7.0f : -7.0f);
    }
    for (const float turn : {0.37f, -0.37f}) {
        const auto frames = turning(heads, turn);
        checkBodies(ride(frames, turn > 0.0f ? 171.0f : -171.0f), frames, turn > 0.0f ? 171.0f : -171.0f);
    }
}

TEST_CASE("a value the game puts back after a run of turns is a hold; the next new value is turned from it") {
    // A run of two new values, then the game puts the second back (it ignored head aim's write after it),
    // then a new value built on the held one, then one built on head aim's write again.
    HeadAimState state;
    auto step = headAimStep(state, {0.0f, 10.0f, 0.0f}, 10.0f, {0.0f, 0.0f, 0.0f}, false);
    noteWritten(state, 10.0f);
    CHECK(approxEqual(step.bodyYaw, 10.0f));
    step = headAimStep(state, {0.0f, 10.37f, 0.0f}, 10.37f, {0.0f, 2.0f, 0.0f}, true);
    noteWritten(state, 12.37f);
    CHECK(approxEqual(step.bodyYaw, 10.37f));
    CHECK_FALSE(state.restoredHeld);
    // The second new value is built on head aim's write that carried 2 degrees of head.
    step = headAimStep(state, {0.0f, 12.74f, 0.0f}, 12.74f, {0.0f, 4.0f, 0.0f}, true);
    noteWritten(state, 14.74f);
    CHECK(approxEqual(step.bodyYaw, 10.74f, 1e-3f));
    CHECK_FALSE(state.restoredHeld);
    // Put back: a hold. The body stays; head aim's write after it never reached the view.
    step = headAimStep(state, {0.0f, 12.74f, 0.0f}, 12.74f, {0.0f, 6.0f, 0.0f}, true);
    noteWritten(state, 16.74f);
    CHECK(state.restoredHeld);
    CHECK(approxEqual(step.bodyYaw, 10.74f, 1e-3f));
    // A new value turned from the held one holds the held one's 2 degrees, not the 6 injected last.
    step = headAimStep(state, {0.0f, 13.11f, 0.0f}, 13.11f, {0.0f, 6.0f, 0.0f}, true);
    noteWritten(state, 17.11f);
    CHECK_FALSE(state.restoredHeld);
    CHECK(approxEqual(step.bodyYaw, 11.11f, 1e-3f));
    // The game turns head aim's write again: that one carried the 6.
    step = headAimStep(state, {0.0f, 17.48f, 0.0f}, 17.48f, {0.0f, 6.0f, 0.0f}, true);
    CHECK(approxEqual(step.bodyYaw, 11.48f, 1e-3f));
}

TEST_CASE(
    "after a platform frame the view held the head yaw its value carried, and a camera keeps that body") {
    // viewHeadYaw reads the value the game rewrote in the last aimed frame (what that frame's view was built
    // from), which headAimStep took to hold the head yaw injected before it: the frame's body plus that is
    // the frame's view, so a scripted camera or a menu taking over then keeps the body.
    std::vector<Frame> frames;
    for (int i = 0; i < 12; ++i) {
        frames.push_back({static_cast<float>(i) * 2.5f, 0.37f, 0.0f});
    }
    const Ride r = ride(frames);
    CHECK(approxEqual(viewHeadYaw(r.state), frames[frames.size() - 2].head, 1e-3f));
    CHECK(approxEqual(normalize180(cameraBodyYaw(r.state, r.lastGameYaw) - r.bodies.back()), 0.0f, 1e-3f));
}

TEST_CASE("a forced call's turn ignores head aim's writes: the run keeps the head yaw it started from") {
    // Under head aim a glory kill's forced call sets the view itself, easing it to the kill (test PC,
    // glory-follow-head: 99.61, 98.89, 98.52, 98.38 ... while head aim wrote 100.61, 99.32, 98.31, 97.63 with
    // the head going from 3.4 to 1.6 degrees). Those values hold the head yaw of the frame before the turn,
    // as before the platform fix; the first new value after it is turned from the same.
    HeadAimState state;
    // The frame before: body 99.71, head 3.42; head aim writes 103.13.
    auto step = headAimStep(state, {0.0f, 99.71f, 0.0f}, 99.71f, {0.0f, 3.42f, 0.0f}, false);
    noteWritten(state, 103.13f);
    CHECK(approxEqual(step.bodyYaw, 99.71f, 1e-3f));
    const std::vector<float> heads = {3.14f, 2.85f, 2.53f, 2.21f, 1.89f, 1.55f};
    const std::vector<float> values = {99.61f, 98.89f, 98.52f, 98.38f, 98.33f, 98.33f};
    float written = 103.13f;
    for (std::size_t i = 0; i < values.size(); ++i) {
        step = headAimStep(state, {0.0f, values[i], 0.0f}, values[i], {0.0f, heads[i], 0.0f}, true, true);
        CHECK_FALSE(step.restoredWrite);
        CHECK(approxEqual(step.bodyYaw, values[i] - 3.42f, 1e-3f));
        written = normalize180(values[i] + step.deltaYaw);
        noteWritten(state, written);
    }
    CHECK(state.restoredHeld);
    // The turn is over: the game's next value (a last step of its own) is still taken from the turn's start.
    step = headAimStep(state, {0.0f, 98.10f, 0.0f}, 98.10f, {0.0f, 1.2f, 0.0f}, true, false);
    CHECK(approxEqual(step.bodyYaw, 98.10f - 3.42f, 1e-3f));
}
