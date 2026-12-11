// The XR worker's frame table (eternalvr-frames-<pid>.csv, docs/VR_HEAD_TRACKED.md), the display lead it
// measures (xr_math/display_lead.hpp), the display period's watch (presenter_refresh.hpp), and the 10 s
// lines, the present hook's copies and the runtime holding frames in xrEndFrame among them.

#include "vkcore/presenter_impl.hpp"

#include "features/pacing/runtime_hold_watch.hpp"
#include "vkcore/frame_pacing.hpp"
#include "vkcore/gpu_timing.hpp"
#include "vkcore/held_wait.hpp"
#include "vkcore/new_frame_wait.hpp"
#include "vkcore/present_latency.hpp"
#include "vkcore/presenter_result.hpp"
#include "vkcore/stall_watch.hpp"
#include "vkcore/vram_watch.hpp"

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cwchar>
#include <limits>
#include <optional>
#include <string>

namespace evr::vkcore {

namespace {

// One per process, across sessions: a session restart that ends a hold shows as its end.
pacing::RuntimeHoldWatch runtimeHold;
// The watch's windows are the 10 s lines.
constexpr int kHoldSeconds = pacing::RuntimeHoldWatch::kWindows * 10;

// The 10 s window's xrEndFrame time to the watch (features/pacing/runtime_hold_watch.hpp): a line when the
// runtime begins or stops holding the worker's frames.
void noteRuntimeHold(const WaitStats& endFrame, double periodMs, std::uint64_t frames) {
    const std::optional<pacing::RuntimeHold> hold =
        runtimeHold.onWindow(endFrame.averageMs(), endFrame.count, periodMs, frames, qpcSeconds(qpcNow()));
    if (!hold) {
        return;
    }
    if (hold->began) {
        EVR_LOG(
            "xr: the runtime has held each frame in xrEndFrame for %.2f ms on average over %d s, a quarter "
            "of the %.2f ms display period or more (%.2f ms at its lowest this session); XR %.1f frame(s)/s. "
            "Virtual Desktop has done this in long sessions; a trip out of the game and back ends it "
            "(docs/release/KNOWN-ISSUES.md)",
            hold->endFrameMs, kHoldSeconds, hold->periodMs, hold->lowestMs, hold->framesPerSecond);
    } else {
        EVR_LOG("xr: the runtime no longer holds frames in xrEndFrame (%.2f ms on average over %d s, XR %.1f "
                "frame(s)/s) after %.0f s",
                hold->endFrameMs, kHoldSeconds, hold->framesPerSecond, hold->heldSeconds);
    }
}

} // namespace

void XrPresenter::Impl::openFrameLog() {
    const std::wstring dir = logDirectory();
    if (dir.empty()) {
        return;
    }
    wchar_t name[96];
    swprintf_s(name, L"\\eternalvr-frames-%lu.csv", GetCurrentProcessId());
    frameLog = _wfsopen((dir + name).c_str(), L"w", _SH_DENYWR);
    if (frameLog) {
        // The shown view's head (LOCAL) and, under hand aim, the weapon hand's aim ray as used and as
        // tracked (all zero without one), for measuring aim jitter (docs/rig-findings/aim-jitter.md). Then
        // the frames of the eye images shown (Parallel Eye Rendering) and why the frame shows no new image.
        // Last, under hand aim, the weapon hand's aim position and the off hand at the same time (LOCAL):
        // whether it is tracked, its grip's position and orientation and its aim ray's orientation (zeros
        // when not tracked), for the free off hand's motion against the weapon hand's; and whether the aim as
        // used is two-handed aim's (1; two_hand.hpp). Then whether the frame has the GUI quad (the HUD or its
        // pieces, the menu panel, a stereo cutscene's GUI) and the age of the newest GUI image when the frame
        // was composed, before xrEndFrame (-1: none).
        std::fputs("xr_frame,display_time_ns,period_ms,view,pose_age_ms,display_minus_pose_time_ms,lead_ms,"
                   "head_qx,head_qy,head_qz,head_qw,aim_qx,aim_qy,aim_qz,aim_qw,"
                   "aim_tracked_qx,aim_tracked_qy,aim_tracked_qz,aim_tracked_qw,"
                   "eye0_frame,eye1_frame,eye1_view,repeat,aim_px,aim_py,aim_pz,"
                   "left_valid,left_grip_px,left_grip_py,left_grip_pz,left_grip_qx,left_grip_qy,left_grip_qz,"
                   "left_grip_qw,left_aim_qx,left_aim_qy,left_aim_qz,left_aim_qw,aim_two_handed,ui_shown,"
                   "gui_age_ms\n",
                   frameLog);
    }
}

void XrPresenter::Impl::noteShownView(const XrFrameState& state) {
    frame_pacing::noteShown(shownHasView ? shownView.seq : 0,
                            state.predictedDisplayTime - shownView.poseTime);
    if (shownHasView && settings.poseLead) {
        displayLead.noteShown(shownView.seq, state.predictedDisplayTime - shownView.poseTime,
                              state.predictedDisplayPeriod);
    }
}

// A performance counter value as an XrTime, through the runtime's conversion (resolved once, worker only); 0
// when the runtime does not offer it.
XrTime XrPresenter::Impl::xrTimeOfQpc(LONGLONG qpc) {
    if (!qpcToXrTimeTried) {
        qpcToXrTimeTried = true;
        if (perfCounterTime && instance != XR_NULL_HANDLE) {
            xr.xrGetInstanceProcAddr(instance, "xrConvertWin32PerformanceCounterToTimeKHR", &qpcToXrTime);
        }
        EVR_LOG(
            "pose: the runtime's QPC-to-XrTime conversion %s (the pose's sample and the runtime's horizon in "
            "the 10 s pose line)",
            qpcToXrTime ? "found" : "not offered");
    }
    if (!qpcToXrTime) {
        return 0;
    }
    const auto convert = reinterpret_cast<PFN_xrConvertWin32PerformanceCounterToTimeKHR>(qpcToXrTime);
    LARGE_INTEGER counter{};
    counter.QuadPart = qpc;
    XrTime time = 0;
    return XR_SUCCEEDED(convert(instance, &counter, &time)) ? time : 0;
}

void XrPresenter::Impl::notePoseTiming(const XrFrameState& state) {
    if (!shownHasView) {
        return;
    }
    // T-111's pose age ends at the xrEndFrame call; logFrame's (the frames table, the gpu and xr lines) at
    // its return, so it also holds the runtime's own time in xrEndFrame.
    const LONGLONG now = qpcNow();
    pacing::PoseTimingSample sample;
    sample.ageMs = qpcSeconds(endCallQpc - shownView.locatedQpc) * 1000.0;
    sample.ageAfterEndMs = qpcSeconds(now - shownView.locatedQpc) * 1000.0;
    sample.periodMs = static_cast<double>(state.predictedDisplayPeriod) / 1e6;
    if (!qpcXrAnchorTaken) {
        // The runtime converts one counter value a window (none when it offers no conversion or the call
        // fails: the line then shows '-'); every frame's times come from counter deltas.
        qpcXrAnchorTaken = true;
        LARGE_INTEGER frequency{};
        QueryPerformanceFrequency(&frequency);
        const LONGLONG anchor = qpcNow();
        qpcXrAnchor = {anchor, xrTimeOfQpc(anchor), frequency.QuadPart};
    }
    const XrTime located = pacing::xrTimeFromAnchor(qpcXrAnchor, shownView.locatedQpc);
    const XrTime returned = pacing::xrTimeFromAnchor(qpcXrAnchor, waitReturnQpc);
    const double none = std::numeric_limits<double>::quiet_NaN();
    sample.sampleToDisplayMs =
        located ? static_cast<double>(state.predictedDisplayTime - located) / 1e6 : none;
    sample.horizonMs = returned ? static_cast<double>(state.predictedDisplayTime - returned) / 1e6 : none;
    poseTiming.add(sample);
}

void XrPresenter::Impl::logFrame(const XrFrameState& state) {
    if (!frameLog) {
        return;
    }
    // Pose age (T-111): from the xrLocateSpace return that latched the shown frame's pose to this
    // xrEndFrame; the prediction horizon is how far ahead of now the runtime asked us to render.
    const double age = shownHasView ? qpcSeconds(qpcNow() - shownView.locatedQpc) * 1000.0 : -1.0;
    const double poseAhead =
        shownHasView ? static_cast<double>(state.predictedDisplayTime - shownView.poseTime) / 1e6 : 0.0;
    const bool aim = shownHasView && shownView.weaponAimValid;
    const XrQuaternionf none{0.0f, 0.0f, 0.0f, 0.0f};
    const XrQuaternionf head = shownHasView ? shownView.pose.orientation : none;
    const XrQuaternionf used = aim ? shownView.weaponAim.orientation : none;
    const XrQuaternionf tracked = aim ? shownView.weaponAimTracked : none;
    const XrVector3f aimAt = aim ? shownView.weaponAim.position : XrVector3f{0.0f, 0.0f, 0.0f};
    const bool left = aim && shownView.offHandValid;
    const XrPosef leftGrip = left ? shownView.offHandGrip : XrPosef{none, {0.0f, 0.0f, 0.0f}};
    const XrQuaternionf leftAim = left ? shownView.offHandAim : none;
    const EyeFrames& eyes = frameLogEyes.shown;
    std::fprintf(frameLog,
                 "%llu,%lld,%.3f,%llu,%.3f,%.3f,%.3f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,"
                 "%.6f,%llu,%llu,%llu,%s,%.4f,%.4f,%.4f,%d,%.4f,%.4f,%.4f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,"
                 "%.6f,%d,%d,%.3f\n",
                 static_cast<unsigned long long>(xrFrames),
                 static_cast<long long>(state.predictedDisplayTime),
                 static_cast<double>(state.predictedDisplayPeriod) / 1e6,
                 static_cast<unsigned long long>(shownHasView ? shownView.seq : 0), age, poseAhead,
                 static_cast<double>(displayLead.leadNs()) / 1e6, head.x, head.y, head.z, head.w, used.x,
                 used.y, used.z, used.w, tracked.x, tracked.y, tracked.z, tracked.w,
                 static_cast<unsigned long long>(eyes.eye0), static_cast<unsigned long long>(eyes.eye1),
                 static_cast<unsigned long long>(eyes.eye1View), repeatName(frameLogEyes.repeat), aimAt.x,
                 aimAt.y, aimAt.z, left ? 1 : 0, leftGrip.position.x, leftGrip.position.y,
                 leftGrip.position.z, leftGrip.orientation.x, leftGrip.orientation.y, leftGrip.orientation.z,
                 leftGrip.orientation.w, leftAim.x, leftAim.y, leftAim.z, leftAim.w,
                 aim && shownView.weaponAimTwoHanded ? 1 : 0, uiQuadShown ? 1 : 0, uiQuadAgeMs);
    if (shownHasView) {
        gpu_timing::notePoseAge(age);
        poseAgeSum += age;
        poseAgeMax = std::max(poseAgeMax, age);
        ++poseAgeCount;
    }
}

void XrPresenter::Impl::afterFrame(const XrFrameState& state) {
    refresh.onFrame(state.predictedDisplayPeriod);
    clock.gaps.onFrame(state.predictedDisplayTime, state.predictedDisplayPeriod);
    if (GetTickCount64() - lastXrStatsTicks < 10000) {
        return;
    }
    lastXrStatsTicks = GetTickCount64();
    const auto gaps = static_cast<unsigned long long>(clock.gaps.gaps());
    EVR_LOG("xr: %llu frame(s), %llu new image(s), %llu repeat(s) (%llu with no finished image to "
            "take); %llu head-tracked, %llu on the screen; pose age average %.1f ms, max %.1f ms; display "
            "period %.2f ms, pose lead %.1f ms; %llu newest image(s), %llu wait(s) for one; runtime gaps "
            "over 2 periods %llu, longest %.1f ms",
            static_cast<unsigned long long>(xrFrames), static_cast<unsigned long long>(xrCopies),
            static_cast<unsigned long long>(xrRepeats + xrBusyRepeats),
            static_cast<unsigned long long>(xrBusyRepeats),
            static_cast<unsigned long long>(xrProjectionFrames),
            static_cast<unsigned long long>(xrQuadFrames),
            poseAgeCount ? poseAgeSum / static_cast<double>(poseAgeCount) : 0.0, poseAgeMax,
            static_cast<double>(state.predictedDisplayPeriod) / 1e6,
            static_cast<double>(displayLead.leadNs()) / 1e6, static_cast<unsigned long long>(xrNewestTaken),
            static_cast<unsigned long long>(xrNewestWaits), gaps, clock.gaps.longestMs());
    // The time the worker sat inside the runtime: a runtime holding its frames back shows here.
    EVR_LOG("xr: inside the runtime last 10 s: xrWaitFrame %.2f ms average, %.2f ms longest; "
            "xrWaitSwapchainImage %.2f ms average, %.2f ms longest per call (%llu call(s)); xrEndFrame "
            "%.2f ms average, %.2f ms longest",
            inRuntime.waitFrame.averageMs(), inRuntime.waitFrame.maxMs, inRuntime.waitImage.averageMs(),
            inRuntime.waitImage.maxMs, static_cast<unsigned long long>(inRuntime.waitImage.count),
            inRuntime.endFrame.averageMs(), inRuntime.endFrame.maxMs);
    noteRuntimeHold(inRuntime.endFrame, static_cast<double>(state.predictedDisplayPeriod) / 1e6, xrFrames);
    // The pipeline depth the M3 bound counts: one game frame (docs/rig-findings/engine-facts.md section 7b).
    EVR_LOG("pose: last 10 s, %s", poseTiming.take(1).c_str());
    qpcXrAnchorTaken = false; // the next window converts once again
    clock.gaps.newPeriod();
    inRuntime = {};
    poseAgeSum = 0.0;
    poseAgeMax = 0.0;
    poseAgeCount = 0;
    logRates();
    logSizeStats();
    vignette.logStats(settings.ui.vignette);
    depthLayer.logStats();
    copyGpu.logSummary();
    if (frameLog) {
        std::fflush(frameLog);
    }
}

void XrPresenter::Impl::logRates() {
    logD3dHealth();
    // The game's own rates beside the runtime's: a headset's frame counter shows the XR rate, which a game
    // rendering slower (or faster) than the display does not change.
    const LONGLONG now = qpcNow();
    const std::uint64_t presents = gamePresents.load(std::memory_order_relaxed);
    const std::uint64_t ticks = gameTicks.load(std::memory_order_relaxed);
    const std::uint64_t pairs = pairsPublished.load(std::memory_order_relaxed);
    if (lastRates.qpc != 0) {
        const double seconds = qpcSeconds(now - lastRates.qpc);
        const auto rate = [seconds](std::uint64_t now, std::uint64_t then) {
            return seconds > 0.0 ? static_cast<double>(now - then) / seconds : 0.0;
        };
        EVR_LOG(
            "rates: game %.1f present(s)/s, %.1f tick(s)/s, %.1f stereo pair(s)/s shown; XR %.1f frame(s)/s, "
            "%.1f new image(s)/s; copy wait %.2f ms average, %.2f ms longest; newest image wait %.2f ms "
            "average, "
            "%.2f ms longest",
            rate(presents, lastRates.presents), rate(ticks, lastRates.ticks), rate(pairs, lastRates.pairs),
            rate(xrFrames, lastRates.xrFrames), rate(xrCopies, lastRates.xrCopies), copyWait.averageMs(),
            copyWait.maxMs, newestWait.averageMs(), newestWait.maxMs);
    }
    copyWait = {};
    newestWait = {};
    lastRates = {presents, ticks, pairs, xrFrames, xrCopies, now};
    checkGamePresents(*this);      // a line once the game stops presenting (presenter_result.hpp)
    frame_pacing::logSummary();    // the headset's cadence, and ETERNALVR_PACE's waits
    held_wait::logSummary();       // held: the wait's spin (T-232)
    new_frame_wait::logSummary();  // ETERNALVR_PACE=new or headset: the XR worker's waits for a new image
    present_latency::logSummary(); // with CPU timing: release to present
    vram::logSummary();
    stall_watch::logSummary();
}

void XrPresenter::Impl::logCopyStats(const SwapchainState& sc, std::uint32_t family) {
    if (!loggedFirstCopy) {
        loggedFirstCopy = true;
        EVR_LOG(
            "presenter: first copy into the ring (%ux%u format %d -> %ux%u format %d, %u eye(s) of %ux%u, "
            "%s, queue family %u)",
            sc.extent.width, sc.extent.height, sc.format, ringExtent.width, ringExtent.height, ringFormat,
            ringEyes, eyeExtent.width, eyeExtent.height,
            (sc.format == ringFormat && sc.extent.width == eyeExtent.width &&
             sc.extent.height == eyeExtent.height)
                ? "copy"
                : "blit",
            family);
    } else if (GetTickCount64() - lastStatsTicks >= 10000) {
        lastStatsTicks = GetTickCount64();
        EVR_LOG(
            "presenter: %llu frame(s) copied, %llu dropped (slot busy or not copyable), %llu of them size or "
            "format mismatches; %llu with a head-tracked view (average %.2f frame(s) behind the newest), "
            "%llu "
            "without",
            static_cast<unsigned long long>(framesCopied), static_cast<unsigned long long>(framesDropped),
            static_cast<unsigned long long>(framesShapeMismatch),
            static_cast<unsigned long long>(presentViews.withView),
            presentViews.withView
                ? static_cast<double>(presentViews.seqGapSum) / static_cast<double>(presentViews.withView)
                : 0.0,
            static_cast<unsigned long long>(presentViews.withoutView));
    }
}

} // namespace evr::vkcore
