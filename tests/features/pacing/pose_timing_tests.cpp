#include "features/pacing/pose_timing.hpp"

#include <doctest/doctest.h>

#include <cmath>
#include <limits>
#include <string>
#include <vector>

using evr::pacing::formatSpread;
using evr::pacing::PoseTimingSample;
using evr::pacing::PoseTimingWindow;

namespace {
constexpr double kNaN = std::numeric_limits<double>::quiet_NaN();
}

TEST_CASE("pose timing: the spread is mean and nearest-rank percentiles") {
    CHECK(formatSpread({}) == "-");
    CHECK(formatSpread({5.0}) == "5.00/5.00/5.00/5.00/5.00");
    std::vector<double> values;
    for (int i = 1; i <= 100; ++i) {
        values.push_back(static_cast<double>(i));
    }
    CHECK(formatSpread(values) == "50.50/50.00/95.00/99.00/100.00");
}

TEST_CASE("pose timing: the bound is (depth + 1) periods of the period the runtime reports") {
    PoseTimingWindow w;
    // 90 Hz: 99 frames at 20 ms, one at 30 ms; the bound is 22.22 ms, one frame over it.
    for (int i = 0; i < 99; ++i) {
        w.add({20.0, 23.0, 32.0, 30.0, 11.111});
    }
    w.add({30.0, 33.0, 40.0, 30.0, 11.111});
    const std::string line = w.take(1);
    CHECK(line.find("100 head-tracked frame(s)") == 0);
    CHECK(line.find("pose age to the xrEndFrame call 20.10/20.00/20.00/20.00/30.00 (p99 1.80 periods)") !=
          std::string::npos);
    CHECK(line.find("to xrEndFrame's return 23.10/23.00/23.00/23.00/33.00") != std::string::npos);
    CHECK(line.find(
              "the bound (1 + 1) periods of the runtime's 11.11 ms, 22.22 ms: 1 frame(s) over it (1.0%)") !=
          std::string::npos);
    CHECK(line.find("the pose's sample to the predicted display time 32.08/32.00/32.00/32.00/40.00") !=
          std::string::npos);
    CHECK(line.find("display period 11.11 to 11.11 ms") != std::string::npos);
    // The window starts again.
    CHECK(w.count() == 0);
    CHECK(w.take(1) == "no head-tracked frame");
}

TEST_CASE("pose timing: at 60 Hz the same ages are inside the bound") {
    PoseTimingWindow w;
    for (int i = 0; i < 10; ++i) {
        w.add({29.9, 33.0, 40.0, 30.0, 16.667});
    }
    const std::string line = w.take(1);
    CHECK(line.find("33.33 ms: 0 frame(s) over it (0.0%)") != std::string::npos);
}

TEST_CASE("pose timing: times the runtime cannot give are left out, frames without a pose too") {
    PoseTimingWindow w;
    w.add({-1.0, 1.0, 1.0, 1.0, 11.111}); // no pose shown
    w.add({kNaN, 1.0, 1.0, 1.0, 11.111});
    CHECK(w.count() == 0);
    w.add({24.0, kNaN, kNaN, kNaN, 11.111});
    const std::string line = w.take(1);
    CHECK(line.find("to xrEndFrame's return -") != std::string::npos);
    CHECK(line.find("the pose's sample to the predicted display time -") != std::string::npos);
    CHECK(line.find("xrWaitFrame's return) -") != std::string::npos);
}

TEST_CASE("pose timing: counter values become XrTimes from one conversion") {
    using evr::pacing::QpcXrAnchor;
    using evr::pacing::xrTimeFromAnchor;
    // A 10 MHz counter: 10,000 counts a millisecond.
    const QpcXrAnchor anchor{1000000, 5000000000LL, 10000000};
    CHECK(xrTimeFromAnchor(anchor, 1000000) == 5000000000LL);
    CHECK(xrTimeFromAnchor(anchor, 1010000) == 5001000000LL); // 1 ms later
    CHECK(xrTimeFromAnchor(anchor, 990000) == 4999000000LL);  // 1 ms before
    CHECK(xrTimeFromAnchor(anchor, 1000001) == 5000000100LL); // one count: 100 ns
    // Hours away the whole seconds and the rest do not overflow.
    CHECK(xrTimeFromAnchor(anchor, 1000000 + 36000LL * 10000000) == 5000000000LL + 36000LL * 1000000000LL);
    // No anchor (no conversion offered, or it failed): 0, which the line shows as '-'.
    CHECK(xrTimeFromAnchor(QpcXrAnchor{1000000, 0, 10000000}, 1010000) == 0);
    CHECK(xrTimeFromAnchor(QpcXrAnchor{1000000, 5000000000LL, 0}, 1010000) == 0);
}

TEST_CASE("pose timing: a negative age to xrEndFrame's return is left out") {
    PoseTimingWindow w;
    w.add({10.0, -1.0, 20.0, 11.0, 11.111});
    const std::string line = w.take(1);
    CHECK(line.find("to xrEndFrame's return -") != std::string::npos);
}
