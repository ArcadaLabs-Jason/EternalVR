#include "vkcore/dlss_events.hpp"

#include "stereo_seq/view_jump.hpp"
#include "vkcore/bug_capture.hpp"
#include "vkcore/log.hpp"
#include "vkcore/taa_hooks.hpp"
#include "vkcore/view_hook.hpp"
#include "vkcore/window_timing.hpp"

#include <atomic>
#include <cmath>
#include <cstring>
#include <mutex>
#include <string>

namespace evr::vkcore::dlss_events {

namespace {

constexpr const char* kTag = "dlss";
constexpr float kLoggedDegrees = 3.0f;
constexpr float kLoggedMetres = 0.25f;

// The layer's resets on a jump of the view, without ETERNALVR_TEST_DLSS_EVENTS.
constexpr bool kResetsByDefault = true;

struct TestFlags {
    bool off = !kResetsByDefault;
    bool log = false;
    bool capture = false;
    bool move = false;
};

TestFlags readFlags() {
    TestFlags f;
    std::wstring value;
    if (!readEnv(L"ETERNALVR_TEST_DLSS_EVENTS", value)) {
        return f;
    }
    if (value.find(L"off") != std::wstring::npos) {
        f.off = true;
    } else if (value.find(L"reset") != std::wstring::npos) {
        f.off = false;
    }
    f.log = value.find(L"log") != std::wstring::npos;
    f.capture = value.find(L"capture") != std::wstring::npos;
    f.move = value.find(L"move") != std::wstring::npos;
    EVR_LOG("%s: test: ETERNALVR_TEST_DLSS_EVENTS: resets on a turn of the view %s, on a move %s, log %s, "
            "capture %s",
            kTag, f.off ? "OFF" : "on", f.move && !f.off ? "on" : "off", f.log ? "on" : "off",
            f.capture ? "on" : "off");
    return f;
}

const TestFlags& flags() {
    static const TestFlags f = readFlags();
    return f;
}

// The per-eye hook's chains of a tick never overlap; the mutex only orders them.
std::mutex g_mutex;
stereo_seq::ViewJumpPlanner& planner() {
    static stereo_seq::ViewJumpPlanner p{flags().move};
    return p;
}
std::atomic<int> g_resetLines{0};
bool g_sustainedLogged = false; // under g_mutex
bool g_cappedLogged = false;    // under g_mutex
std::atomic<int> g_testLines{0};
std::atomic<std::uint64_t> g_resets{0};
bool g_firstMissed = true;      // the first stereo tick's reset is not captured
std::uint64_t g_settleAtUs = 0; // a capture is due then (0: none)

// What the layer did last that turns or moves the view, and when (window_timing::nowMicros), for the reset's
// line.
std::atomic<std::uint64_t> g_snapUs{0};
std::atomic<std::uint64_t> g_anchorUs{0};
std::atomic<const char*> g_anchorWhy{""};
constexpr std::uint64_t kCauseMicros = 300000;

bool recent(const std::atomic<std::uint64_t>& at, std::uint64_t now) {
    const std::uint64_t t = at.load(std::memory_order_acquire);
    return t != 0 && now >= t && now - t <= kCauseMicros;
}

// The reset's cause, as the line names it.
std::string causeText(const stereo_seq::JumpDecision& d) {
    const std::uint64_t now = window_timing::nowMicros();
    if (recent(g_snapUs, now)) {
        return "a snap turn";
    }
    if (recent(g_anchorUs, now)) {
        return std::string("a re-anchor of the room (") + g_anchorWhy.load(std::memory_order_acquire) + ")";
    }
    if (d.kind == stereo_seq::JumpKind::Move) {
        return "a teleport";
    }
    return d.step.metres > stereo_seq::kJumpMetres ? "a teleport with a new heading"
                                                   : "a turn of the head or the game's view";
}

stereo_seq::ViewSample sample(const std::byte* renderView) {
    stereo_seq::ViewSample s;
    std::memcpy(s.origin.data(), renderView + render_view::kViewOrigin, sizeof(s.origin));
    std::memcpy(s.axis.data(), renderView + render_view::kViewAxis, sizeof(s.axis));
    return s;
}

bool testLine() {
    return g_testLines.fetch_add(1, std::memory_order_relaxed) < kTestLines;
}

// Test: a capture now, and another once the picture has settled.
void captureNow(std::uint64_t now) {
    bug_capture::request();
    g_settleAtUs = now + static_cast<std::uint64_t>(kSettleSeconds * 1e6);
}

} // namespace

bool onEye(const std::byte* renderView,
           stereo_seq::Eye eye,
           std::uint64_t gameFrame,
           float unitsPerMetre,
           bool missedReset) {
    if (!taaDlssRequested()) {
        return false;
    }
    const TestFlags& f = flags();
    std::lock_guard lock(g_mutex);
    if (eye != stereo_seq::Eye::Left) {
        return !missedReset && !f.off && planner().onRight(gameFrame);
    }
    const stereo_seq::JumpDecision d = planner().onLeft(gameFrame, sample(renderView), unitsPerMetre);
    const bool jump = d.kind != stereo_seq::JumpKind::None;
    const bool raise = d.reset && !missedReset && !f.off;
    if (f.log && missedReset && testLine()) {
        EVR_LOG("%s: test: game frame %llu: per-eye reset of both eyes (missed ticks or a new shot)", kTag,
                static_cast<unsigned long long>(gameFrame));
    }
    if (f.log && d.compared && (d.step.degrees > kLoggedDegrees || d.step.metres > kLoggedMetres) &&
        testLine()) {
        EVR_LOG("%s: test: game frame %llu: the view turned %.2f deg and moved %.3f m (%s%s); camera cut %d",
                kTag, static_cast<unsigned long long>(gameFrame), d.step.degrees, d.step.metres,
                stereo_seq::jumpKindName(d.kind),
                d.sustained ? ", sustained"
                : d.capped  ? ", capped"
                            : "",
                static_cast<int>(renderView[render_view::kCameraCut]));
    }
    if (d.sustained && !f.off && !g_sustainedLogged) {
        g_sustainedLogged = true;
        EVR_LOG("%s: game frame %llu: the view keeps turning over %.0f deg a game frame (%.1f deg; a fast "
                "smooth turn at "
                "a low frame rate): its first frame reset, the rest of such a turn does not (logged once)",
                kTag, static_cast<unsigned long long>(gameFrame), stereo_seq::kJumpDegrees, d.step.degrees);
    }
    if (d.capped && !f.off && !g_cappedLogged) {
        g_cappedLogged = true;
        EVR_LOG("%s: game frame %llu: %d resets on a turn within %llu game frames already: this one and the "
                "next in that "
                "span are held (logged once)",
                kTag, static_cast<unsigned long long>(gameFrame), stereo_seq::kCapResets,
                static_cast<unsigned long long>(stereo_seq::kCapFrames));
    }
    if (raise) {
        const std::uint64_t n = g_resets.fetch_add(1, std::memory_order_relaxed) + 1;
        if (g_resetLines.fetch_add(1, std::memory_order_relaxed) < kResetLines) {
            EVR_LOG(
                "%s: history reset for both eyes at game frame %llu: %s; the view turned %.1f deg and moved "
                "%.2f m in one game frame (%llu)%s",
                kTag, static_cast<unsigned long long>(gameFrame), causeText(d).c_str(), d.step.degrees,
                d.step.metres, static_cast<unsigned long long>(n),
                n == static_cast<std::uint64_t>(kResetLines) ? "; later resets are not logged" : "");
        }
    }
    if (f.capture) {
        const std::uint64_t now = window_timing::nowMicros();
        if ((jump && !d.sustained) || (missedReset && !g_firstMissed)) {
            captureNow(now);
        } else if (g_settleAtUs != 0 && now >= g_settleAtUs) {
            g_settleAtUs = 0;
            bug_capture::request();
        }
        g_firstMissed = g_firstMissed && !missedReset;
    }
    return raise;
}

void noteTurn(float degrees) {
    if (std::fabs(degrees) >= kSnapDegrees) {
        g_snapUs.store(window_timing::nowMicros(), std::memory_order_release);
    }
}

void noteAnchor(const char* why) {
    g_anchorWhy.store(why ? why : "", std::memory_order_release);
    g_anchorUs.store(window_timing::nowMicros(), std::memory_order_release);
}

bool evaluationsLogged() {
    return flags().log;
}

void noteEvaluation(stereo_seq::Eye eye, std::uint64_t gameFrame, bool twin, int gameReset, bool layerReset) {
    if ((gameReset != 0 || layerReset) && testLine()) {
        EVR_LOG("%s: test: evaluation of eye %s, game frame %llu (%s): game Reset %d, layer Reset %d", kTag,
                stereo_seq::eyeName(eye), static_cast<unsigned long long>(gameFrame),
                twin ? "eye R's feature" : "the game's feature", gameReset, layerReset ? 1 : 0);
    }
}

} // namespace evr::vkcore::dlss_events
