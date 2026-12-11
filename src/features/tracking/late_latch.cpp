#include "features/tracking/late_latch.hpp"

#include <algorithm>
#include <bit>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <initializer_list>

namespace evr::tracking::late_latch {

namespace {

constexpr float kDegreesPerRadian = 57.29578f;
// Under this the two forwards are too close for the previous view matrix to tell them apart.
constexpr float kTellableDegrees = 0.2f;

bool finiteQuat(Quat q) {
    return std::isfinite(q.x) && std::isfinite(q.y) && std::isfinite(q.z) && std::isfinite(q.w);
}

float unitDot(Vec3 a, Vec3 b) {
    const float la = length(a);
    const float lb = length(b);
    if (!(la > 0.0f) || !(lb > 0.0f)) {
        return 0.0f;
    }
    return std::fabs(dot(a, b)) / (la * lb);
}

} // namespace

const char* gateName(Gate gate) {
    switch (gate) {
    case Gate::Eligible:
        return "eligible";
    case Gate::Cutscene:
        return "a cutscene";
    case Gate::GameCamera:
        return "the game's camera";
    case Gate::Menu:
        return "a menu";
    case Gate::Demon:
        return "a demon piloted";
    case Gate::Mode:
        return "the mode";
    case Gate::kCount:
        break;
    }
    return "?";
}

float turnDegrees(Quat from, Quat to) {
    const Quat d = normalize(conjugate(normalize(from)) * normalize(to));
    const float w = std::clamp(std::fabs(d.w), 0.0f, 1.0f);
    return 2.0f * std::acos(w) * kDegreesPerRadian;
}

std::optional<View> lateView(const Base& base, Quat lateHeadLocal, float maxDegrees) {
    if (!finiteQuat(lateHeadLocal)) {
        return std::nullopt;
    }
    const Quat early = base.headLocal.orientation;
    const bool same = lateHeadLocal == early;
    const Quat late = same ? early : normalize(lateHeadLocal);
    View view;
    view.turnDegrees = same ? 0.0f : turnDegrees(early, late);
    if (!std::isfinite(view.turnDegrees) || view.turnDegrees > maxDegrees) {
        return std::nullopt;
    }
    // The room's turn from LOCAL (the recenter, a left factor of the head) is the camera hook's.
    const Quat headGame = same ? base.headGame : normalize(base.headGame * conjugate(early) * late);
    view.headLocal = {late, base.headLocal.position};
    view.axis = xr_math::composeHeadAxis(base.body, xr_math::openXrToIdTech(headGame));
    if (base.stereo) {
        for (std::size_t i = 0; i < 2; ++i) {
            view.eyes[i] =
                xr_math::eyeViewInWorld(base.body, headGame, base.gameEyeInHead[i], base.unitsPerMetre);
            view.eyeLocal[i] = xr_math::eyePoseInSpace(view.headLocal, base.eyeInHead[i]);
        }
    }
    return view;
}

std::optional<bool> drewLateForward(const float* inverseView, Vec3 early, Vec3 late) {
    if (unitDot(early, late) > std::cos(kTellableDegrees / kDegreesPerRadian)) {
        return std::nullopt;
    }
    float toEarly = 0.0f;
    float toLate = 0.0f;
    for (int i = 0; i < 3; ++i) {
        const Vec3 row{inverseView[i * 4 + 0], inverseView[i * 4 + 1], inverseView[i * 4 + 2]};
        const Vec3 column{inverseView[0 * 4 + i], inverseView[1 * 4 + i], inverseView[2 * 4 + i]};
        for (const Vec3& v : {row, column}) {
            toEarly = std::max(toEarly, unitDot(v, early));
            toLate = std::max(toLate, unitDot(v, late));
        }
    }
    if (!std::isfinite(toEarly) || !std::isfinite(toLate)) {
        return std::nullopt;
    }
    return toLate > toEarly;
}

Step step(bool decided, bool mayLocate, Gate gate) {
    if (decided) {
        return Step::Take;
    }
    return mayLocate && gate == Gate::Eligible ? Step::Locate : Step::Keep;
}

AxisBits distinctAxis(AxisBits axis, const AxisBits* taken, std::size_t count) {
    const auto same = [](const AxisBits& a, const AxisBits& b) {
        // The bits, as the latch compares them: +0 and -0 differ, a NaN matches itself.
        for (std::size_t i = 0; i < a.size(); ++i) {
            if (std::bit_cast<std::uint32_t>(a[i]) != std::bit_cast<std::uint32_t>(b[i])) {
                return false;
            }
        }
        return true;
    };
    // At most `count` steps: each step leaves the axis it collided with behind for good.
    for (std::size_t tries = 0; tries <= count; ++tries) {
        bool clash = false;
        for (std::size_t i = 0; i < count && !clash; ++i) {
            clash = same(axis, taken[i]);
        }
        if (!clash) {
            break;
        }
        axis[0] = std::nextafter(axis[0], 2.0f);
    }
    return axis;
}

} // namespace evr::tracking::late_latch
