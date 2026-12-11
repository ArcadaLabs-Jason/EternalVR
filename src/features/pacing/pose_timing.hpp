#pragma once

// The pose's timing per head-tracked headset frame, summed up every 10 s (docs/rig-findings/presenter.md,
// "Pose age"): our added latency, the pose age of T-111 (the head located by the camera hook to the
// xrEndFrame that showed its image), set against the bound of the ROADMAP's M3 presenter box, (pipeline depth
// + 1) display periods in the period the runtime itself reports (XrFrameState::predictedDisplayPeriod); and
// beside it the runtime's own times: the time from the pose's sample to the predicted display time of the
// frame that showed it (what the pose's prediction has to cover), and the runtime's prediction horizon (that
// predicted display time less xrWaitFrame's return). The pose age to xrEndFrame's return, as the frames table
// and the gpu and xr lines measure it, is given beside T-111's.
//
// No OpenXR or Windows here: every sample is in milliseconds; a time the caller cannot give is NaN.

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace evr::pacing {

struct PoseTimingSample {
    // The pose's location to the call of the xrEndFrame that showed it (T-111's pose age).
    double ageMs = 0.0;
    // ... to that xrEndFrame's return (the runtime's own time in it added; NaN: unknown).
    double ageAfterEndMs = 0.0;
    // The pose's location to the frame's predicted display time (NaN: unknown).
    double sampleToDisplayMs = 0.0;
    // xrWaitFrame's return to the frame's predicted display time (NaN: unknown).
    double horizonMs = 0.0;
    // The frame's predicted display period.
    double periodMs = 0.0;
};

class PoseTimingWindow {
public:
    // Room for a window's frames (10 s at up to about 200 Hz), so the XR worker does not reallocate in play.
    static constexpr std::size_t kReserve = 2048;
    PoseTimingWindow();

    void add(const PoseTimingSample& sample);
    std::size_t count() const { return ages_.size(); }

    // The window's line (without a tag), and starts a new window. `depthFrames`: the pipeline depth the bound
    // counts (engine-facts.md section 7b: one game frame). The bound is taken in the median period reported.
    std::string take(int depthFrames);

private:
    std::vector<double> ages_;
    std::vector<double> agesAfterEnd_;
    std::vector<double> sampleToDisplay_;
    std::vector<double> horizon_;
    std::vector<double> periods_;
};

// A performance counter value as an XrTime (nanoseconds) from one conversion by the runtime: the XrTime of
// one counter value and the counter's frequency. The two clocks run at the same rate, so one conversion a
// window serves every frame in it instead of a runtime call per frame.
struct QpcXrAnchor {
    std::int64_t qpc = 0;
    std::int64_t xrTime = 0;    // 0: no anchor (the runtime offers no conversion, or it failed)
    std::int64_t frequency = 0; // counts a second
};

// The XrTime of counter value `qpc` from the anchor; 0 without a usable anchor.
std::int64_t xrTimeFromAnchor(const QpcXrAnchor& anchor, std::int64_t qpc);

// "mean/p50/p95/p99/max" of `values` in ms with two decimals (nearest-rank percentiles), "-" for none.
std::string formatSpread(std::vector<double> values);

} // namespace evr::pacing
