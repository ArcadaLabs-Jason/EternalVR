#include "features/pacing/pose_timing.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <numeric>

namespace evr::pacing {

namespace {

// The nearest-rank percentile of sorted values.
double rank(const std::vector<double>& sorted, double percent) {
    const double position = std::ceil(percent / 100.0 * static_cast<double>(sorted.size()));
    const std::size_t index = position < 1.0 ? 0 : static_cast<std::size_t>(position) - 1;
    return sorted[std::min(index, sorted.size() - 1)];
}

} // namespace

PoseTimingWindow::PoseTimingWindow() {
    ages_.reserve(kReserve);
    agesAfterEnd_.reserve(kReserve);
    sampleToDisplay_.reserve(kReserve);
    horizon_.reserve(kReserve);
    periods_.reserve(kReserve);
}

std::int64_t xrTimeFromAnchor(const QpcXrAnchor& anchor, std::int64_t qpc) {
    if (anchor.xrTime == 0 || anchor.frequency <= 0) {
        return 0;
    }
    const std::int64_t delta = qpc - anchor.qpc;
    // Whole seconds and the rest apart, so a long delta does not overflow.
    const std::int64_t seconds = delta / anchor.frequency;
    const std::int64_t rest = delta % anchor.frequency;
    return anchor.xrTime + seconds * 1000000000LL + rest * 1000000000LL / anchor.frequency;
}

void PoseTimingWindow::add(const PoseTimingSample& sample) {
    if (!std::isfinite(sample.ageMs) || sample.ageMs < 0.0) {
        return;
    }
    ages_.push_back(sample.ageMs);
    if (std::isfinite(sample.ageAfterEndMs) && sample.ageAfterEndMs >= 0.0) {
        agesAfterEnd_.push_back(sample.ageAfterEndMs);
    }
    if (std::isfinite(sample.sampleToDisplayMs)) {
        sampleToDisplay_.push_back(sample.sampleToDisplayMs);
    }
    if (std::isfinite(sample.horizonMs)) {
        horizon_.push_back(sample.horizonMs);
    }
    if (std::isfinite(sample.periodMs) && sample.periodMs > 0.0) {
        periods_.push_back(sample.periodMs);
    }
}

std::string formatSpread(std::vector<double> values) {
    if (values.empty()) {
        return "-";
    }
    std::sort(values.begin(), values.end());
    const double mean =
        std::accumulate(values.begin(), values.end(), 0.0) / static_cast<double>(values.size());
    char text[96];
    std::snprintf(text, sizeof(text), "%.2f/%.2f/%.2f/%.2f/%.2f", mean, rank(values, 50.0),
                  rank(values, 95.0), rank(values, 99.0), values.back());
    return text;
}

std::string PoseTimingWindow::take(int depthFrames) {
    std::string line;
    char text[256];
    if (ages_.empty()) {
        line = "no head-tracked frame";
    } else {
        std::vector<double> sortedPeriods = periods_;
        std::sort(sortedPeriods.begin(), sortedPeriods.end());
        const double period = sortedPeriods.empty() ? 0.0 : rank(sortedPeriods, 50.0);
        const double bound = period * static_cast<double>(depthFrames + 1);
        std::vector<double> sortedAges = ages_;
        std::sort(sortedAges.begin(), sortedAges.end());
        const auto over = static_cast<std::size_t>(
            std::count_if(sortedAges.begin(), sortedAges.end(), [bound](double a) { return a > bound; }));
        std::snprintf(text, sizeof(text),
                      "%zu head-tracked frame(s) (ms mean/p50/p95/p99/max): pose age to the xrEndFrame call ",
                      ages_.size());
        line = text;
        line += formatSpread(ages_);
        if (period > 0.0) {
            std::snprintf(
                text, sizeof(text),
                " (p99 %.2f periods); the bound (%d + 1) periods of the runtime's %.2f ms, %.2f ms: %zu "
                "frame(s) over it (%.1f%%)",
                rank(sortedAges, 99.0) / period, depthFrames, period, bound, over,
                100.0 * static_cast<double>(over) / static_cast<double>(ages_.size()));
            line += text;
        }
        line += "; to xrEndFrame's return " + formatSpread(agesAfterEnd_);
        line += "; the pose's sample to the predicted display time " + formatSpread(sampleToDisplay_);
        line += "; the runtime's horizon (the predicted display time less xrWaitFrame's return) " +
                formatSpread(horizon_);
        if (!sortedPeriods.empty()) {
            std::snprintf(text, sizeof(text), "; display period %.2f to %.2f ms", sortedPeriods.front(),
                          sortedPeriods.back());
            line += text;
        }
    }
    ages_.clear();
    agesAfterEnd_.clear();
    sampleToDisplay_.clear();
    horizon_.clear();
    periods_.clear();
    return line;
}

} // namespace evr::pacing
