// The late latch (ETERNALVR_LATE_LATCH=1, off by default; docs/rig-findings/late-latch.md): at the render's
// first latch of a game frame the head is located again, for the display time the camera hook predicted it
// for, and the view that is drawn and the pose submitted with it take that orientation
// (features/tracking/late_latch.hpp has the math and what keeps the camera hook's head). Mono: every latch of
// the frame turns the latched copy's axis (presenter_latch.cpp calls in). Route S: the head-centred latches
// the same way, and each eye's view, written before its latch (presenter_seq.cpp), from the late eyes; eye R
// takes eye L's, so both eyes come from one head.

#include "vkcore/presenter_impl.hpp"

#include "vkcore/demon_view.hpp"
#include "vkcore/mp_guard.hpp"
#include "vkcore/view_slots.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>

namespace evr::vkcore {

namespace {

using tracking::late_latch::Gate;
using tracking::late_latch::Step;

std::array<float, 9> rows(const xr_math::IdViewAxis& a) {
    return {a.forward.x, a.forward.y, a.forward.z, a.left.x, a.left.y, a.left.z, a.up.x, a.up.y, a.up.z};
}

void raiseMax(std::atomic<std::uint64_t>& max, std::uint64_t value) {
    std::uint64_t seen = max.load(std::memory_order_relaxed);
    while (value > seen && !max.compare_exchange_weak(seen, value, std::memory_order_relaxed)) {
    }
}

} // namespace

void XrPresenter::Impl::noteLateBase(ViewRecord& record,
                                     const xr_math::IdViewAxis& body,
                                     Quat headGame,
                                     bool gameCamera) {
    if (!settings.lateLatch) {
        return;
    }
    tracking::late_latch::Base& base = record.lateBase;
    base.body = body;
    base.headGame = headGame;
    const XrPosef& p = record.pose;
    base.headLocal = {Quat{p.orientation.x, p.orientation.y, p.orientation.z, p.orientation.w},
                      Vec3{p.position.x, p.position.y, p.position.z}};
    base.unitsPerMetre = settings.unitsPerMetre;
    // Head-tracked mono, or Route S drawing both eyes each tick: the per-eye views of Parallel Eye Rendering,
    // alternate eyes and the stereo experiments are left as they are.
    const bool mode = !viewSlotsActive() && !settings.stereo.alternateEyes &&
                      (!settings.stereo.enabled || settings.stereo.sequential);
    record.lateGate = cutscene || record.cutscene    ? Gate::Cutscene
                      : gameCamera                   ? Gate::GameCamera
                      : menuOverGame()               ? Gate::Menu
                      : controllers::pilotingDemon() ? Gate::Demon
                      : mode                         ? Gate::Eligible
                                                     : Gate::Mode;
}

bool XrPresenter::Impl::ensureLateLatch(std::uint64_t seq, bool mayLocate, ViewRecord* out) {
    if (!settings.lateLatch || seq == 0) {
        return false;
    }
    // One decision per game frame, held across the location (a few microseconds): a latch of the frame that
    // comes while another decides waits for it, so no two latches of one frame draw different heads.
    std::lock_guard decide(lateMutex);
    tracking::late_latch::Base base;
    XrTime poseTime = 0;
    {
        std::lock_guard lock(historyMutex);
        ViewRecord& r = history[seq % kHistorySize];
        if (r.seq != seq) {
            return false;
        }
        // A stereo cutscene's frame on the flat screen (presenter_cinema3d.cpp) never passed the camera
        // hook's gate.
        // A menu that came up after the camera hook (its 3D model sits on the camera hook's head) keeps it
        // too.
        const bool menu = menuUp.load(std::memory_order_relaxed) || padMenuUp.load(std::memory_order_relaxed);
        const Gate gate = r.cinema3D                             ? Gate::Cutscene
                          : r.lateGate == Gate::Eligible && menu ? Gate::Menu
                                                                 : r.lateGate;
        switch (tracking::late_latch::step(r.lateDone, mayLocate, gate)) {
        case Step::Take:
            if (r.lateApplied && out) {
                *out = r;
            }
            return r.lateApplied;
        case Step::Keep:
            r.lateDone = true;
            if (gate != Gate::Eligible) {
                lateStats.kept[static_cast<std::size_t>(gate)].fetch_add(1, std::memory_order_relaxed);
            } else {
                lateStats.notLocated.fetch_add(1, std::memory_order_relaxed); // eye R's chain came first
            }
            return false;
        case Step::Locate:
            break;
        }
        base = r.lateBase;
        poseTime = r.poseTime;
    }
    // Located for the display time the camera hook predicted the frame for: the frame is shown then whichever
    // head it is drawn with, so only the prediction's horizon gets shorter.
    std::optional<Quat> head;
    LONGLONG located = 0;
    {
        std::shared_lock lock(spaceMutex);
        if (trackingReady.load(std::memory_order_acquire)) {
            XrSpaceLocation location{XR_TYPE_SPACE_LOCATION};
            const XrResult result = xr.xrLocateSpace(viewSpace, localSpace, poseTime, &location);
            located = qpcNow();
            if (XR_SUCCEEDED(result) &&
                (location.locationFlags & XR_SPACE_LOCATION_ORIENTATION_VALID_BIT) != 0) {
                const XrQuaternionf& o = location.pose.orientation;
                head = normalize(Quat{o.x, o.y, o.z, o.w});
            }
        }
    }
    if (head && settings.swayPeriod > 0.0f) {
        // The test sway at the time of this location, as the camera hook adds it at its own.
        head =
            normalize(xr_math::headSwayAround(settings.swayBaseYaw, settings.swayBasePitch, settings.swayYaw,
                                              settings.swayPitch, settings.swayPeriod, qpcSeconds(located)) *
                      *head);
    }
    const std::optional<tracking::late_latch::View> view =
        head ? tracking::late_latch::lateView(base, *head) : std::nullopt;
    std::lock_guard lock(historyMutex);
    ViewRecord& r = history[seq % kHistorySize];
    if (r.seq != seq) {
        return false;
    }
    r.lateDone = true;
    if (!view) {
        (head ? lateStats.tooFar : lateStats.notLocated).fetch_add(1, std::memory_order_relaxed);
        return false;
    }
    r.lateApplied = true;
    const Quat q = view->headLocal.orientation;
    r.pose.orientation = {q.x, q.y, q.z, q.w};
    r.locatedQpc = located;
    r.lateAxis = rows(view->axis);
    r.lateTurnDegrees = view->turnDegrees;
    if (r.stereo && r.lateBase.stereo) {
        for (std::size_t i = 0; i < r.eyes.size(); ++i) {
            EyeRecord& eye = r.eyes[i];
            const Pose& e = view->eyeLocal[i];
            eye.pose.orientation = {e.orientation.x, e.orientation.y, e.orientation.z, e.orientation.w};
            eye.pose.position = {e.position.x, e.position.y, e.position.z};
            const Vec3 offset = view->eyes[i].offset;
            eye.offset = {offset.x, offset.y, offset.z};
            eye.axis = rows(view->eyes[i].axis);
        }
    }
    lateStats.applied.fetch_add(1, std::memory_order_relaxed);
    const auto milli = static_cast<std::uint64_t>(view->turnDegrees * 1000.0f);
    lateStats.turnMilliDegrees.fetch_add(milli, std::memory_order_relaxed);
    raiseMax(lateStats.turnMaxMilliDegrees, milli);
    if (located > r.cameraHookQpc) {
        lateStats.gainMicros.fetch_add(
            static_cast<std::uint64_t>(qpcSeconds(located - r.cameraHookQpc) * 1e6),
            std::memory_order_relaxed);
    }
    if (out) {
        *out = r;
    }
    return true;
}

void XrPresenter::Impl::lateLatchView(std::byte* renderView,
                                      std::uint64_t seq,
                                      bool first,
                                      const float* previousProjection) {
    if (!settings.lateLatch || !mp_guard::allowsGameTouch()) {
        return;
    }
    // Eye R's chain draws eye L's frame: it takes the head eye L's latches decided, never one of its own. Any
    // other latch of the frame may decide, whichever comes first.
    const bool eyeRChain =
        seqActive.load(std::memory_order_acquire) && seqChainEye() == stereo_seq::Eye::Right;
    ViewRecord record;
    if (!ensureLateLatch(seq, !eyeRChain, &record)) {
        return;
    }
    if (!first) {
        // The render before this latch of the view drew this frame (mono) or its eye L (Route S): its
        // matrices tell whether the renderer took the axis the latch turned.
        // previousProjection is idRenderView::projectionMatrix; the inverse view matrix lies past it.
        const auto* inverseView = reinterpret_cast<const float*>(
            reinterpret_cast<const std::byte*>(previousProjection) +
            (render_view_object::kInverseViewMatrix - render_view_object::kProjection));
        const Vec3 early{record.axis[0], record.axis[1], record.axis[2]};
        const Vec3 late{record.lateAxis[0], record.lateAxis[1], record.lateAxis[2]};
        if (const std::optional<bool> drew =
                tracking::late_latch::drewLateForward(inverseView, early, late)) {
            (*drew ? lateStats.drewLate : lateStats.drewEarly).fetch_add(1, std::memory_order_relaxed);
        }
    }
    std::memcpy(renderView + render_view::kViewAxis, record.lateAxis.data(), sizeof(record.lateAxis));
}

std::array<float, 9> XrPresenter::Impl::distinctFromHistory(const std::array<float, 9>& axis) {
    std::array<tracking::late_latch::AxisBits, kHistorySize> taken{};
    std::size_t count = 0;
    {
        std::lock_guard lock(historyMutex);
        for (const ViewRecord& r : history) {
            if (r.seq != 0) {
                taken[count++] = r.axis;
            }
        }
    }
    const tracking::late_latch::AxisBits distinct =
        tracking::late_latch::distinctAxis(axis, taken.data(), count);
    if (distinct != axis) {
        lateStats.axisStepped.fetch_add(1, std::memory_order_relaxed);
    }
    return distinct;
}

void XrPresenter::Impl::noteFirstLatch(LONGLONG cameraHook, LONGLONG now) {
    if (cameraHook == 0 || now <= cameraHook) {
        return;
    }
    // What a late latch can take off the pose's age.
    const auto lag = static_cast<std::uint64_t>(qpcSeconds(now - cameraHook) * 1e6);
    lateStats.lagMicros.fetch_add(lag, std::memory_order_relaxed);
    lateStats.lagCount.fetch_add(1, std::memory_order_relaxed);
    raiseMax(lateStats.lagMaxMicros, lag);
}

void XrPresenter::Impl::logLateLatch() {
    const std::uint64_t frames = lateStats.lagCount.exchange(0, std::memory_order_relaxed);
    const std::uint64_t lag = lateStats.lagMicros.exchange(0, std::memory_order_relaxed);
    const std::uint64_t lagMax = lateStats.lagMaxMicros.exchange(0, std::memory_order_relaxed);
    if (frames > 0) {
        EVR_LOG("latch: a game frame's first latch came %.2f ms after its camera hook located the head, on "
                "average (longest %.2f ms; %llu frame(s))",
                static_cast<double>(lag) / 1000.0 / static_cast<double>(frames),
                static_cast<double>(lagMax) / 1000.0, static_cast<unsigned long long>(frames));
    }
    if (!settings.lateLatch) {
        return;
    }
    const std::uint64_t applied = lateStats.applied.exchange(0, std::memory_order_relaxed);
    const std::uint64_t turn = lateStats.turnMilliDegrees.exchange(0, std::memory_order_relaxed);
    const std::uint64_t turnMax = lateStats.turnMaxMilliDegrees.exchange(0, std::memory_order_relaxed);
    const std::uint64_t gain = lateStats.gainMicros.exchange(0, std::memory_order_relaxed);
    const std::uint64_t drewLate = lateStats.drewLate.exchange(0, std::memory_order_relaxed);
    const std::uint64_t drewEarly = lateStats.drewEarly.exchange(0, std::memory_order_relaxed);
    std::string kept;
    for (std::size_t i = 0; i < lateStats.kept.size(); ++i) {
        const std::uint64_t n = lateStats.kept[i].exchange(0, std::memory_order_relaxed);
        if (n > 0) {
            kept += ", " + std::to_string(n) + " for " + tracking::late_latch::gateName(static_cast<Gate>(i));
        }
    }
    const double perFrame = applied > 0 ? 1.0 / static_cast<double>(applied) : 0.0;
    EVR_LOG(
        "late latch: last 10 s: %llu frame(s) drawn with the head located again at the latch, %.2f ms after "
        "the camera hook's on average, turned %.3f deg from it on average (at most %.3f); kept the camera "
        "hook's head: %llu not located, %llu turned too far%s; the previous render drew the late view in "
        "%llu of %llu check(s); %llu camera hook axis(es) stepped off an earlier frame's bits",
        static_cast<unsigned long long>(applied), static_cast<double>(gain) / 1000.0 * perFrame,
        static_cast<double>(turn) / 1000.0 * perFrame, static_cast<double>(turnMax) / 1000.0,
        static_cast<unsigned long long>(lateStats.notLocated.exchange(0, std::memory_order_relaxed)),
        static_cast<unsigned long long>(lateStats.tooFar.exchange(0, std::memory_order_relaxed)),
        kept.c_str(), static_cast<unsigned long long>(drewLate),
        static_cast<unsigned long long>(drewLate + drewEarly),
        static_cast<unsigned long long>(lateStats.axisStepped.exchange(0, std::memory_order_relaxed)));
}

} // namespace evr::vkcore
