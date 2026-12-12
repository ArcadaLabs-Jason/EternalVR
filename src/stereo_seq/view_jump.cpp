#include "stereo_seq/view_jump.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>

namespace evr::stereo_seq {

ViewStep viewStep(const ViewSample& from, const ViewSample& to, float unitsPerMetre) {
    // The rotation from one axis to the other: trace(A B^T) is the sum of the dot products of their rows.
    float trace = 0.0f;
    for (std::size_t i = 0; i < 9; ++i) {
        trace += from.axis[i] * to.axis[i];
    }
    const float c = std::clamp((trace - 1.0f) * 0.5f, -1.0f, 1.0f);
    ViewStep step;
    step.degrees = std::acos(c) * 57.2957795f;
    float d2 = 0.0f;
    for (std::size_t i = 0; i < 3; ++i) {
        const float d = to.origin[i] - from.origin[i];
        d2 += d * d;
    }
    const float scale = unitsPerMetre > 0.0f ? unitsPerMetre : 1.0f;
    step.metres = std::sqrt(d2) / scale;
    if (!std::isfinite(step.degrees) || !std::isfinite(step.metres)) {
        return {};
    }
    return step;
}

const char* jumpKindName(JumpKind kind) {
    switch (kind) {
    case JumpKind::Turn:
        return "turn";
    case JumpKind::Move:
        return "move";
    case JumpKind::None:
        break;
    }
    return "none";
}

JumpDecision ViewJumpPlanner::onLeft(std::uint64_t gameFrame, const ViewSample& view, float unitsPerMetre) {
    JumpDecision d;
    if (gameFrame != 0 && lastFrame_ != 0 && gameFrame == lastFrame_ + 1) {
        d.compared = true;
        d.step = viewStep(last_, view, unitsPerMetre);
        if (d.step.degrees > kJumpDegrees) {
            d.kind = JumpKind::Turn;
        } else if (d.step.metres > kJumpMetres) {
            d.kind = JumpKind::Move;
        }
    }
    bool wanted = d.kind == JumpKind::Turn || (d.kind == JumpKind::Move && resetMoves_);
    if (d.kind == JumpKind::Turn && lastDegrees_ > kJumpDegrees &&
        d.step.degrees - lastDegrees_ <= kSustainedRiseDegrees) {
        d.sustained = true;
        wanted = false;
    }
    if (wanted) {
        // recent_[0] is the oldest of the last kCapResets resets on a jump.
        const std::uint64_t oldest = recent_[0];
        if (oldest != 0 && gameFrame - oldest < kCapFrames) {
            d.capped = true;
        } else {
            std::rotate(recent_.begin(), recent_.begin() + 1, recent_.end());
            recent_.back() = gameFrame;
            d.reset = true;
        }
    }
    lastDegrees_ = d.compared ? d.step.degrees : 0.0f;
    last_ = view;
    lastFrame_ = gameFrame;
    resetFrame_ = d.reset ? gameFrame : resetFrame_;
    return d;
}

bool ViewJumpPlanner::onRight(std::uint64_t gameFrame) const {
    return gameFrame != 0 && gameFrame == resetFrame_;
}

} // namespace evr::stereo_seq
