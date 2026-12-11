#include "features/tracking/late_latch.hpp"

#include <doctest/doctest.h>

#include <array>
#include <cmath>
#include <cstddef>
#include <limits>
#include <optional>

using evr::Pose;
using evr::Quat;
using evr::Vec3;
using evr::tracking::late_latch::Base;
using evr::tracking::late_latch::drewLateForward;
using evr::tracking::late_latch::lateView;
using evr::tracking::late_latch::turnDegrees;
using evr::xr_math::IdViewAxis;

namespace {

constexpr float kRadians = 3.14159265f / 180.0f;

// OpenXR axes: +Y up, so a yaw turns about Y; a pitch about X.
Quat yaw(float degrees) {
    return Quat::fromAxisAngle({0.0f, 1.0f, 0.0f}, degrees * kRadians);
}
Quat pitch(float degrees) {
    return Quat::fromAxisAngle({1.0f, 0.0f, 0.0f}, degrees * kRadians);
}

bool near(Vec3 a, Vec3 b, float tolerance = 1e-5f) {
    return evr::length(a - b) < tolerance;
}

bool nearAxis(const IdViewAxis& a, const IdViewAxis& b, float tolerance = 1e-5f) {
    return near(a.forward, b.forward, tolerance) && near(a.left, b.left, tolerance) &&
           near(a.up, b.up, tolerance);
}

bool sameRotation(Quat a, Quat b, float tolerance = 1e-5f) {
    // q and -q are one rotation.
    const float d = std::fabs(a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w);
    return d > 1.0f - tolerance;
}

// A frame as the camera hook builds it: the body turned 30 degrees in the world, the room recentered 40
// degrees from LOCAL, the head turned and tilted, both eyes 32 mm off the head centre (35 mm as rendered).
Base frame(Quat headLocal, bool stereo) {
    Base b;
    const float s = std::sin(30.0f * kRadians);
    const float c = std::cos(30.0f * kRadians);
    b.body = {{c, s, 0.0f}, {-s, c, 0.0f}, {0.0f, 0.0f, 1.0f}};
    b.headLocal = {headLocal, {0.1f, 1.6f, -0.2f}};
    b.headGame = evr::normalize(yaw(40.0f) * headLocal);
    b.stereo = stereo;
    b.eyeInHead = {Pose{Quat::identity(), {-0.032f, 0.0f, 0.0f}},
                   Pose{Quat::identity(), {0.032f, 0.0f, 0.0f}}};
    b.gameEyeInHead = {Pose{Quat::identity(), {-0.035f, 0.0f, 0.0f}},
                       Pose{Quat::identity(), {0.035f, 0.0f, 0.0f}}};
    b.unitsPerMetre = 1.0f;
    return b;
}

} // namespace

TEST_CASE("the camera hook's own head gives the camera hook's view and eyes") {
    const Base b = frame(evr::normalize(yaw(20.0f) * pitch(-10.0f)), true);
    const auto v = lateView(b, b.headLocal.orientation);
    REQUIRE(v);
    CHECK(v->turnDegrees == 0.0f);
    const IdViewAxis early = evr::xr_math::composeHeadAxis(b.body, evr::xr_math::openXrToIdTech(b.headGame));
    CHECK(v->axis.forward.x == early.forward.x);
    CHECK(v->axis.forward.y == early.forward.y);
    CHECK(v->axis.up.z == early.up.z);
    for (std::size_t i = 0; i < 2; ++i) {
        const auto eye = evr::xr_math::eyeViewInWorld(b.body, b.headGame, b.gameEyeInHead[i], 1.0f);
        CHECK(near(v->eyes[i].offset, eye.offset, 0.0f + 1e-7f));
        CHECK(nearAxis(v->eyes[i].axis, eye.axis, 1e-7f));
        const Pose submitted = evr::xr_math::eyePoseInSpace(b.headLocal, b.eyeInHead[i]);
        CHECK(near(v->eyeLocal[i].position, submitted.position, 1e-7f));
    }
}

TEST_CASE("a later head turns the view by the head's turn and keeps the camera hook's position") {
    const Quat early = evr::normalize(yaw(20.0f) * pitch(-10.0f));
    const Base b = frame(early, false);
    const Quat late = evr::normalize(early * yaw(3.0f)); // 3 degrees further left since the camera hook
    const auto v = lateView(b, late);
    REQUIRE(v);
    CHECK(v->turnDegrees == doctest::Approx(3.0f).epsilon(1e-3));
    CHECK(sameRotation(v->headLocal.orientation, late));
    CHECK(near(v->headLocal.position, b.headLocal.position, 0.0f + 1e-7f));
    // Drawn from the room's same turn from LOCAL as the camera hook's.
    const IdViewAxis expected = evr::xr_math::composeHeadAxis(
        b.body, evr::xr_math::openXrToIdTech(evr::normalize(yaw(40.0f) * late)));
    CHECK(nearAxis(v->axis, expected));
    // The forward turned 3 degrees away from the camera hook's.
    const IdViewAxis before = evr::xr_math::composeHeadAxis(b.body, evr::xr_math::openXrToIdTech(b.headGame));
    CHECK(std::acos(evr::dot(before.forward, v->axis.forward)) / kRadians ==
          doctest::Approx(3.0f).epsilon(1e-2));
}

TEST_CASE("each eye turns with the head about its centre, and its submitted pose is the one drawn") {
    const Quat early = evr::normalize(yaw(-15.0f) * pitch(5.0f));
    const Base b = frame(early, true);
    const Quat late = evr::normalize(early * pitch(2.0f) * yaw(-1.5f));
    const auto v = lateView(b, late);
    REQUIRE(v);
    const Quat room = yaw(40.0f); // LOCAL to the game's room, as at the camera hook
    for (std::size_t i = 0; i < 2; ++i) {
        // The submitted eye in LOCAL, taken into the game's room, gives the axis the eye was drawn with.
        const Quat drawnFromSubmitted = evr::normalize(room * v->eyeLocal[i].orientation);
        const IdViewAxis axis =
            evr::xr_math::composeHeadAxis(b.body, evr::xr_math::openXrToIdTech(drawnFromSubmitted));
        CHECK(nearAxis(v->eyes[i].axis, axis));
        // The eye stays 32 mm (submitted) and 35 mm (drawn) from the head centre.
        CHECK(evr::length(v->eyeLocal[i].position - b.headLocal.position) ==
              doctest::Approx(0.032f).epsilon(1e-4));
        CHECK(evr::length(v->eyes[i].offset) == doctest::Approx(0.035f).epsilon(1e-4));
    }
    // The two eyes come from one head: their axes are the same rotation (parallel eyes).
    CHECK(nearAxis(v->eyes[0].axis, v->eyes[1].axis));
    // The baseline between the eyes is the late head's left axis, scaled.
    const Vec3 baseline = v->eyes[1].offset - v->eyes[0].offset;
    CHECK(near(baseline, v->axis.left * -0.07f, 1e-5f));
}

TEST_CASE("a turn no head makes in a frame, or a broken orientation, keeps the camera hook's view") {
    const Quat early = yaw(10.0f);
    const Base b = frame(early, true);
    CHECK_FALSE(lateView(b, evr::normalize(yaw(16.0f) * early)));
    CHECK(lateView(b, evr::normalize(yaw(14.0f) * early)));
    const float nan = std::numeric_limits<float>::quiet_NaN();
    CHECK_FALSE(lateView(b, Quat{nan, 0.0f, 0.0f, 1.0f}));
    CHECK_FALSE(lateView(b, evr::normalize(yaw(5.0f) * early), 4.0f));
}

TEST_CASE("turnDegrees is the angle between two orientations either way round") {
    CHECK(turnDegrees(Quat::identity(), Quat::identity()) == doctest::Approx(0.0f));
    CHECK(turnDegrees(yaw(10.0f), yaw(25.0f)) == doctest::Approx(15.0f).epsilon(1e-3));
    CHECK(turnDegrees(yaw(25.0f), yaw(10.0f)) == doctest::Approx(15.0f).epsilon(1e-3));
    const Quat q = yaw(7.0f);
    CHECK(turnDegrees(q, Quat{-q.x, -q.y, -q.z, -q.w}) == doctest::Approx(0.0f).epsilon(1e-3));
}

TEST_CASE("the previous view matrix tells which forward the renderer drew") {
    const Vec3 early{1.0f, 0.0f, 0.0f};
    const float a = 2.0f * kRadians;
    const Vec3 late{std::cos(a), std::sin(a), 0.0f};
    const auto matrixWithForward = [](Vec3 f, bool inColumns) {
        // A camera's axes (GPU convention: right, up, back) as rows or as columns, translation last.
        const Vec3 up{0.0f, 0.0f, 1.0f};
        const Vec3 right = evr::cross(f, up);
        const std::array<Vec3, 3> axes{right, up, f * -1.0f};
        std::array<float, 16> m{};
        for (int i = 0; i < 3; ++i) {
            const float v[3] = {axes[i].x, axes[i].y, axes[i].z};
            for (int j = 0; j < 3; ++j) {
                (inColumns ? m[j * 4 + i] : m[i * 4 + j]) = v[j];
            }
        }
        m[15] = 1.0f;
        return m;
    };
    for (const bool columns : {false, true}) {
        const auto drewLate = matrixWithForward(late, columns);
        const auto drewEarly = matrixWithForward(early, columns);
        CHECK(drewLateForward(drewLate.data(), early, late) == std::optional<bool>(true));
        CHECK(drewLateForward(drewEarly.data(), early, late) == std::optional<bool>(false));
    }
    const float tiny = 0.05f * kRadians;
    const auto same = matrixWithForward(early, false);
    CHECK_FALSE(drewLateForward(same.data(), early, Vec3{std::cos(tiny), std::sin(tiny), 0.0f}));
}

TEST_CASE("a frame is decided once: the first latch locates, every later one takes the decision") {
    using evr::tracking::late_latch::Gate;
    using evr::tracking::late_latch::Step;
    using evr::tracking::late_latch::step;
    // The first latch of an eligible frame locates; one that comes after the decision takes it, located late
    // or not, whoever may locate.
    CHECK(step(false, true, Gate::Eligible) == Step::Locate);
    CHECK(step(true, true, Gate::Eligible) == Step::Take);
    CHECK(step(true, false, Gate::Eligible) == Step::Take);
    // Eye R's chain never locates: undecided, it decides on the camera hook's head for the whole frame.
    CHECK(step(false, false, Gate::Eligible) == Step::Keep);
    // A frame the gate keeps is decided on the camera hook's head by its first latch.
    for (const Gate gate : {Gate::Cutscene, Gate::GameCamera, Gate::Menu, Gate::Demon, Gate::Mode}) {
        CHECK(step(false, true, gate) == Step::Keep);
        CHECK(step(true, true, gate) == Step::Take);
    }
}

TEST_CASE("the camera hook's axis is stepped off every earlier frame's bits, and only then") {
    using evr::tracking::late_latch::AxisBits;
    using evr::tracking::late_latch::distinctAxis;
    const AxisBits still{0.8f, 0.6f, 0.0f, -0.6f, 0.8f, 0.0f, 0.0f, 0.0f, 1.0f};
    // A new axis is written as it is.
    const AxisBits other{1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f};
    CHECK(distinctAxis(still, &other, 1) == still);
    CHECK(distinctAxis(still, nullptr, 0) == still);
    // A still head: the same bits as the last frame, and the frame before had them stepped once already.
    AxisBits stepped = still;
    stepped[0] = std::nextafter(stepped[0], 2.0f);
    const std::array<AxisBits, 3> taken{still, stepped, other};
    const AxisBits written = distinctAxis(still, taken.data(), taken.size());
    for (const AxisBits& t : taken) {
        CHECK(written != t);
    }
    CHECK(written[0] - still[0] < 1e-6f);
    for (std::size_t i = 1; i < written.size(); ++i) {
        CHECK(written[i] == still[i]);
    }
}
