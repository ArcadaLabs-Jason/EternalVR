#include "vkcore/test_tracking_loss.hpp"

#include "vkcore/debug_commands.hpp"
#include "vkcore/log.hpp"

#include <cmath>
#include <cwchar>
#include <string>

namespace evr::vkcore::test_tracking_loss {

namespace {

constexpr const char* kTag = "test-tracking";

// drift: the head's pose while lost, turned and moved from where it is (an inside-out headset's pose drifting
// on its inertial sensors alone), back in one frame at the end.
constexpr float kDriftDegrees = 25.0f;
constexpr float kDriftMetres = 0.3f;

enum class Mode { Invalid, Frozen, Drift };

struct Window {
    bool set = false;
    Mode mode = Mode::Invalid;
    double at = 0.0;
    double seconds = 0.0;
};

Window readWindow() {
    Window w;
    std::wstring value;
    if (!readEnv(L"ETERNALVR_TEST_TRACKING_LOSS", value) || value.empty()) {
        return w;
    }
    wchar_t* end = nullptr;
    const double at = std::wcstod(value.c_str(), &end);
    const bool comma = *end == L',';
    const double seconds = comma ? std::wcstod(end + 1, &end) : 0.0;
    const std::wstring kind = *end == L',' ? std::wstring(end + 1) : std::wstring();
    if (!comma || !(at >= 0.0) || !(seconds > 0.0) ||
        (!kind.empty() && kind != L"invalid" && kind != L"frozen" && kind != L"drift")) {
        EVR_LOG(
            "%s: ETERNALVR_TEST_TRACKING_LOSS='%ls' is not <at>,<seconds>[,invalid|frozen|drift]; ignored",
            kTag, value.c_str());
        return w;
    }
    w.set = true;
    w.mode = kind == L"frozen" ? Mode::Frozen : kind == L"drift" ? Mode::Drift : Mode::Invalid;
    w.at = at;
    w.seconds = seconds;
    EVR_LOG("%s: test: the head %s from %.2f s for %.2f s on the debug schedule's clock", kTag,
            w.mode == Mode::Frozen  ? "is held at its pose"
            : w.mode == Mode::Drift ? "drifts (turned 25 deg and moved 0.3 m)"
                                    : "is not tracked",
            at, seconds);
    return w;
}

const Window& window() {
    static const Window w = readWindow();
    return w;
}

enum class Phase { Before, In, After };

Phase phase(const Window& w) {
    const double t = secondsInMap();
    if (t < w.at) {
        return Phase::Before;
    }
    return t < w.at + w.seconds ? Phase::In : Phase::After;
}

// The camera hook's thread only.
bool g_logged[2] = {};
bool g_held = false;
Quat g_orientation;
Vec3 g_position;

void logEdge(bool in) {
    bool& logged = g_logged[in ? 0 : 1];
    if (!logged) {
        logged = true;
        EVR_LOG("%s: test: tracking %s at %.3f s", kTag, in ? "lost" : "back", secondsInMap());
    }
}

} // namespace

bool lost() {
    const Window& w = window();
    if (!w.set || w.mode != Mode::Invalid) {
        return false;
    }
    const Phase p = phase(w);
    if (p != Phase::Before) {
        logEdge(p == Phase::In);
    }
    return p == Phase::In;
}

void hold(Quat& orientation, Vec3& position) {
    const Window& w = window();
    if (!w.set || w.mode == Mode::Invalid) {
        return;
    }
    const Phase p = phase(w);
    if (p == Phase::Before) {
        return;
    }
    logEdge(p == Phase::In);
    if (p == Phase::After) {
        return;
    }
    if (w.mode == Mode::Drift) {
        const float half = kDriftDegrees * 0.5f * 0.0174532925f;
        orientation = normalize(Quat{0.0f, std::sin(half), 0.0f, std::cos(half)} * orientation);
        position.x += kDriftMetres;
        return;
    }
    if (!g_held) {
        g_held = true;
        g_orientation = orientation;
        g_position = position;
    }
    orientation = g_orientation;
    position = g_position;
}

} // namespace evr::vkcore::test_tracking_loss
