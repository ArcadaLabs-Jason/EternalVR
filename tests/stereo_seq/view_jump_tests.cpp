#include "stereo_seq/view_jump.hpp"

#include <doctest/doctest.h>

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <vector>

using evr::stereo_seq::JumpKind;
using evr::stereo_seq::kCapFrames;
using evr::stereo_seq::kCapResets;
using evr::stereo_seq::kJumpDegrees;
using evr::stereo_seq::kJumpMetres;
using evr::stereo_seq::ViewJumpPlanner;
using evr::stereo_seq::ViewSample;
using evr::stereo_seq::viewStep;

namespace {

// A level view at `yawDegrees` (idTech axes: forward, left, up) from (x, y, z).
ViewSample view(float yawDegrees, float x = 0.0f, float y = 0.0f, float z = 0.0f) {
    const float a = yawDegrees * 3.14159265f / 180.0f;
    ViewSample v;
    v.origin = {x, y, z};
    v.axis = {std::cos(a), std::sin(a), 0.0f, -std::sin(a), std::cos(a), 0.0f, 0.0f, 0.0f, 1.0f};
    return v;
}

} // namespace

TEST_CASE("view jump: the step between two views is the turn about any axis and the move in metres") {
    const auto s = viewStep(view(10.0f), view(55.0f, 3.0f, 4.0f), 1.0f);
    CHECK(s.degrees == doctest::Approx(45.0f).epsilon(0.001));
    CHECK(s.metres == doctest::Approx(5.0f));
    CHECK(viewStep(view(0.0f), view(0.0f, 0.0f, 0.0f, 2.0f), 2.0f).metres == doctest::Approx(1.0f));
    // Pitch counts as much as yaw: a level view against one pitched 30 degrees down.
    ViewSample pitched = view(0.0f);
    const float c = std::cos(0.5235988f);
    const float s30 = std::sin(0.5235988f);
    pitched.axis = {c, 0.0f, -s30, 0.0f, 1.0f, 0.0f, s30, 0.0f, c};
    CHECK(viewStep(view(0.0f), pitched, 1.0f).degrees == doctest::Approx(30.0f).epsilon(0.001));
    CHECK(viewStep(view(0.0f), view(0.0f), 1.0f).degrees == doctest::Approx(0.0f).epsilon(0.01));
}

TEST_CASE("view jump: a snap turn resets both eyes of its game frame, a smooth turn does not") {
    ViewJumpPlanner p;
    CHECK(p.onLeft(10, view(0.0f), 1.0f).kind == JumpKind::None); // the first view: nothing to compare
    CHECK_FALSE(p.onRight(10));
    // Smooth turning at the fastest rate with a fast head turn: under 8 degrees a game frame.
    float yaw = 0.0f;
    for (std::uint64_t f = 11; f < 40; ++f) {
        yaw += 7.9f;
        const auto d = p.onLeft(f, view(yaw), 1.0f);
        CHECK(d.compared);
        CHECK(d.kind == JumpKind::None);
        CHECK_FALSE(p.onRight(f));
    }
    // The smallest snap turn the settings offer.
    const auto snap = p.onLeft(40, view(yaw - 15.0f), 1.0f);
    CHECK(snap.kind == JumpKind::Turn);
    CHECK(snap.reset);
    CHECK(snap.step.degrees == doctest::Approx(15.0f).epsilon(0.001));
    CHECK(p.onRight(40));
    CHECK_FALSE(p.onRight(41)); // another game frame's eye R: not this jump
    CHECK(p.onLeft(41, view(yaw - 15.0f), 1.0f).kind == JumpKind::None);
    CHECK_FALSE(p.onRight(41));
    CHECK(kJumpDegrees < 15.0f);
}

TEST_CASE("view jump: a teleport is a move, which resets only when asked; the player's own motion is none") {
    ViewJumpPlanner p{true};
    p.onLeft(1, view(0.0f), 1.0f);
    // A booster's throw at 75 m/s, 90 frames a second: 0.83 m a game frame.
    float x = 0.0f;
    for (std::uint64_t f = 2; f < 20; ++f) {
        x += 75.0f / 90.0f;
        CHECK(p.onLeft(f, view(0.0f, x), 1.0f).kind == JumpKind::None);
    }
    const auto d = p.onLeft(20, view(5.0f, x + 30.0f, 4.0f), 1.0f);
    CHECK(d.kind == JumpKind::Move);
    CHECK(d.reset);
    CHECK(d.step.metres > kJumpMetres);
    CHECK(p.onRight(20));
    // The default: DLSS lets go of the history after a move by itself (docs/rig-findings/dlss-resets.md).
    ViewJumpPlanner q;
    q.onLeft(1, view(0.0f), 1.0f);
    const auto move = q.onLeft(2, view(5.0f, 30.0f), 1.0f);
    CHECK(move.kind == JumpKind::Move);
    CHECK_FALSE(move.reset);
    CHECK_FALSE(q.onRight(2));
    // A teleport that sets a new heading turns as well: a reset.
    const auto turned = q.onLeft(3, view(95.0f, 1000.0f), 1.0f);
    CHECK(turned.kind == JumpKind::Turn);
    CHECK(turned.reset);
    CHECK(q.onRight(3));
    // At another world scale the move is measured in metres: 2.5 units at 2 units a metre is under the limit.
    CHECK(p.onLeft(21, view(5.0f, x + 32.5f, 4.0f), 2.0f).kind == JumpKind::None);
}

TEST_CASE("view jump: views after missed ticks are not compared") {
    ViewJumpPlanner p;
    p.onLeft(5, view(0.0f), 1.0f);
    const auto gap = p.onLeft(8, view(90.0f), 1.0f); // eye L missed frames 6 and 7 (mono, a loading screen)
    CHECK_FALSE(gap.compared);
    CHECK(gap.kind == JumpKind::None);
    CHECK_FALSE(p.onRight(8));
    CHECK(p.onLeft(9, view(120.0f), 1.0f).kind == JumpKind::Turn);
    CHECK(p.onRight(9));
    CHECK_FALSE(p.onRight(10));
    CHECK_FALSE(p.onLeft(0, view(0.0f), 1.0f).compared);
    CHECK_FALSE(p.onRight(0));
}

TEST_CASE("view jump: a view that is not finite counts as no step") {
    ViewJumpPlanner p;
    p.onLeft(1, view(0.0f), 1.0f);
    ViewSample bad = view(0.0f);
    bad.origin[0] = std::nanf("");
    const auto d = p.onLeft(2, bad, 1.0f);
    CHECK(d.kind == JumpKind::None);
    CHECK(d.step.degrees == 0.0f);
    CHECK(d.step.metres == 0.0f);
}

namespace {

// Eye L's views from game frame `first`, each turned `steps[i % size]` degrees from the one before; the
// resets.
struct Run {
    int resets = 0;
    int capped = 0;
    int sustained = 0;
};

Run turnRun(
    ViewJumpPlanner& p, std::uint64_t first, int frames, std::initializer_list<float> steps, float& yaw) {
    Run r;
    const std::vector<float> s(steps);
    for (int i = 0; i < frames; ++i) {
        yaw += s[static_cast<std::size_t>(i) % s.size()];
        const auto d = p.onLeft(first + static_cast<std::uint64_t>(i), view(yaw), 1.0f);
        r.resets += d.reset ? 1 : 0;
        r.capped += d.capped ? 1 : 0;
        r.sustained += d.sustained ? 1 : 0;
    }
    return r;
}

} // namespace

TEST_CASE("view jump: a sustained fast smooth turn resets once, at its start") {
    // 400 deg/s at 30 frames a second: 13.3 degrees every game frame for 10 s.
    ViewJumpPlanner p;
    float yaw = 0.0f;
    p.onLeft(1, view(yaw), 1.0f);
    const Run steady = turnRun(p, 2, 300, {13.3f}, yaw);
    CHECK(steady.resets == 1);
    CHECK(steady.sustained == 299);
    // 700 deg/s (the stick and a fast head turn) at a frame time jittering between 25 and 45 ms.
    ViewJumpPlanner q;
    float yaw2 = 0.0f;
    q.onLeft(1, view(yaw2), 1.0f);
    const Run jitter = turnRun(q, 2, 300, {17.5f, 31.5f, 21.0f, 24.5f, 17.5f, 28.0f}, yaw2);
    CHECK(jitter.resets == 1);
    // The turn stops and starts again a second later: one more reset.
    turnRun(q, 302, 10, {0.0f}, yaw2);
    CHECK(turnRun(q, 312, 60, {13.3f}, yaw2).resets == 1);
}

TEST_CASE("view jump: a snap resets, two snaps a second apart both reset, the rate cap holds the rest") {
    ViewJumpPlanner p;
    float yaw = 0.0f;
    p.onLeft(1, view(yaw), 1.0f);
    yaw += 45.0f;
    CHECK(p.onLeft(2, view(yaw), 1.0f).reset);
    CHECK(turnRun(p, 3, 89, {0.0f}, yaw).resets == 0);
    yaw -= 45.0f;
    CHECK(p.onLeft(92, view(yaw), 1.0f).reset); // a second later
    // Snaps every 10 frames: kCapResets in any kCapFrames, the rest held.
    CHECK(turnRun(p, 93, 107, {0.0f}, yaw).resets == 0);
    int resets = 0;
    int capped = 0;
    std::uint64_t f = 200;
    for (int i = 0; i < 9; ++i) { // over 81 frames, within one kCapFrames
        yaw += 45.0f;
        const auto d = p.onLeft(f++, view(yaw), 1.0f);
        resets += d.reset ? 1 : 0;
        capped += d.capped ? 1 : 0;
        CHECK_FALSE(d.sustained);
        turnRun(p, f, 9, {0.0f}, yaw);
        f += 9;
    }
    CHECK(resets == kCapResets);
    CHECK(capped == 9 - kCapResets);
    // A snap on top of a sustained turn (15 degrees more than the frame before) still resets.
    ViewJumpPlanner q;
    float yaw2 = 0.0f;
    q.onLeft(1, view(yaw2), 1.0f);
    CHECK(turnRun(q, 2, 100, {13.0f}, yaw2).resets == 1);
    yaw2 += 13.0f + 45.0f;
    CHECK(q.onLeft(102, view(yaw2), 1.0f).reset);
    CHECK(kCapFrames == 90);
}
