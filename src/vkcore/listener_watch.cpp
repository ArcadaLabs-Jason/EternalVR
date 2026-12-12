#include "vkcore/listener_watch.hpp"

#include "vkcore/game_text.hpp"
#include "vkcore/listener_match.hpp"
#include "vkcore/log.hpp"
#include "vkcore/mid_hook.hpp"
#include "vkcore/seh_filter.hpp"
#include "vkcore/view_hook.hpp"

#include <windows.h>

#include <atomic>
#include <cstdint>
#include <cstring>
#include <mutex>
#include <string>

namespace evr::vkcore::listener_watch {

namespace {

constexpr const char* kTag = "listener";

// docs/rig-findings/input-aim.md section 4, the listener job at the SetListener call (RVA 0x43A27A):
// `mov rcx, [soundSystem]; mov rax, [rcx]; call [rax+0x68]; lea r9, [rbp+viewaxis]; mov rcx, rax;
// lea r8, [rbp+vieworg]; add r9, rdi; add r8, rdi; lea rdx, [rsp+0x20]; mov r10, [rax]; call [r10+0x40]
// (SetListener); inc ebx; cmp ebx, 4; jl <loop>`. rdi = player index x 0xA00 (gameReturnPlayer_t).
constexpr const char* kSignature =
    "48 8B 0D ?? ?? ?? ?? 48 8B 01 FF 50 68 4C 8D 8D ?? ?? ?? ?? 48 8B C8 4C 8D 85 "
    "?? ?? ?? ?? 4C 03 CF 4C 03 C7 48 8D 54 24 20 4C 8B 10 41 FF 52 40 FF C3 83 "
    "FB 04 7C 8F";
constexpr std::size_t kAxisDisp = 0x10;   // lea r9, [rbp+d]
constexpr std::size_t kOriginDisp = 0x1A; // lea r8, [rbp+d]
constexpr std::size_t kPatch = 0x24;      // lea rdx, [rsp+0x20]: r8 and r9 hold their final values

std::atomic<bool> g_installed{false}; // set once the hook is in

std::mutex g_mutex;
std::array<listener_match::Written, listener_match::kRecent> g_recent;
std::uint64_t g_seq = 0;
float g_unitsPerMetre = 1.0f;
listener_match::Window g_window;
ULONGLONG g_windowStart = 0;
bool g_loggedFirst = false;

// s_panningRule (0 speakers, 1 headphones), read for the line, never written: the profile's cvar list
// (RVA 0x141FF19 in build 25216728) has `lea r8, [cvar]; mov rcx, r14; lea rdx, ["s_panningRule"]`. Its
// registration does not have the form the layer's cvar locator reads.
constexpr const char* kProfileEntry = "4C 8D 05 ?? ?? ?? ?? 49 8B CE 48 8D 15";
constexpr std::size_t kProfileEntryToName = 10;
const std::byte* g_panningRule = nullptr; // the cvar object; set once before the hook goes in

const std::byte* findPanningRule(const GameImage& text) {
    const std::byte* name = findUniqueString(text, "s_panningRule");
    if (!name) {
        return nullptr;
    }
    const std::byte* object = nullptr;
    int found = 0;
    for (const std::byte* lea : findLeaReferences(text, name)) {
        const std::byte* entry = lea - kProfileEntryToName;
        if (text.inText(entry, kProfileEntryToName) && matchesAt(text, entry, kProfileEntry)) {
            object = ripTarget(text, entry + 3, entry + 7);
            ++found;
        }
    }
    return found == 1 ? object : nullptr;
}

// The cvar's integer (its values block +0x08), or -1 when it cannot be read.
int readCvarInteger(const std::byte* object) {
    __try {
        const std::byte* values = nullptr;
        std::memcpy(&values, object, sizeof(values));
        if (!values) {
            return -1;
        }
        int integer = 0;
        std::memcpy(&integer, values + 0x08, sizeof(integer));
        return integer;
    } __except (accessViolationOnly(GetExceptionCode())) {
        return -1;
    }
}

listener_match::View readView(const float* origin, const float* axis) {
    listener_match::View v;
    std::memcpy(v.origin.data(), origin, sizeof(v.origin));
    std::memcpy(v.axis.data(), axis, sizeof(v.axis));
    return v;
}

void onListener(const HookRegisters& regs) {
    if (regs.rdi != 0) {
        return; // player 0 only
    }
    const auto* origin = reinterpret_cast<const float*>(regs.r8);
    const auto* axis = reinterpret_cast<const float*>(regs.r9);
    const listener_match::View got = readView(origin, axis);
    const void* block = reinterpret_cast<const std::byte*>(regs.r8) - render_view::kViewOrigin;
    std::lock_guard lock(g_mutex);
    const listener_match::Match m = listener_match::match(got, g_recent);
    listener_match::Gap body;
    listener_match::Gap head;
    bool sameBlock = false;
    if (m.slot < listener_match::kRecent) {
        const listener_match::Written& w = g_recent[m.slot];
        body = listener_match::gap(got, w.game, g_unitsPerMetre);
        head = listener_match::gap(got, w.head, g_unitsPerMetre);
        sameBlock = w.where == block;
    }
    g_window.add(m.kind, sameBlock, body, head);
    if (!g_loggedFirst && m.slot < listener_match::kRecent) {
        g_loggedFirst = true;
        const listener_match::Written& w = g_recent[m.slot];
        EVR_LOG(
            "listener: first call against a head view: listener fwd (%.3f %.3f %.3f) up (%.3f %.3f %.3f) at "
            "(%.2f %.2f %.2f); head view fwd (%.3f %.3f %.3f); the game's own fwd (%.3f %.3f %.3f) at (%.2f "
            "%.2f %.2f); kind %d",
            got.axis[0], got.axis[1], got.axis[2], got.axis[6], got.axis[7], got.axis[8], got.origin[0],
            got.origin[1], got.origin[2], w.head.axis[0], w.head.axis[1], w.head.axis[2], w.game.axis[0],
            w.game.axis[1], w.game.axis[2], w.game.origin[0], w.game.origin[1], w.game.origin[2],
            static_cast<int>(m.kind));
    }
    const ULONGLONG now = GetTickCount64();
    if (g_windowStart == 0) {
        g_windowStart = now;
    } else if (now - g_windowStart >= 10000) {
        EVR_LOG("listener: since the last line, %s; s_panningRule %d",
                listener_match::format(g_window).c_str(),
                g_panningRule ? readCvarInteger(g_panningRule) : -1);
        g_window = {};
        g_windowStart = now;
    }
}

} // namespace

bool enabled() {
    static const bool on = [] {
        std::wstring value;
        return readEnv(L"ETERNALVR_TEST_LISTENER", value) && value == L"1";
    }();
    return on;
}

void install(const GameImage& text) {
    static std::once_flag once;
    std::call_once(once, [&text] {
        if (!enabled()) {
            return;
        }
        const std::byte* site = findUnique(text, kTag, "listener job", kSignature);
        if (!site) {
            return;
        }
        const std::int32_t originDisp = readI32(site + kOriginDisp);
        const std::int32_t axisDisp = readI32(site + kAxisDisp);
        if (axisDisp != originDisp + 0xC) {
            EVR_LOG(
                "listener: the listener job's vieworg (+0x%X) and viewaxis (+0x%X) are not one renderView_t "
                "apart; watch off",
                originDisp, axisDisp);
            return;
        }
        g_panningRule = findPanningRule(text);
        if (!g_panningRule) {
            EVR_LOG(
                "listener: s_panningRule not found once in the profile's cvar list; its value is not logged");
        }
        std::string error;
        if (!installMidHook(const_cast<std::byte*>(site + kPatch), &onListener, error)) {
            EVR_LOG("listener: the watch hook at RVA 0x%X failed: %s", text.rva(site + kPatch),
                    error.c_str());
            return;
        }
        g_installed.store(true, std::memory_order_release);
        EVR_LOG("listener: watching the listener job's SetListener call at RVA 0x%X (vieworg at frame block "
                "+0x%X; ETERNALVR_TEST_LISTENER)",
                text.rva(site + kPatch), originDisp);
    });
}

void noteHeadView(const std::byte* renderView,
                  const float* gameOrigin,
                  const float* gameAxis,
                  float unitsPerMetre) {
    if (!g_installed.load(std::memory_order_acquire)) {
        return;
    }
    listener_match::Written w;
    w.where = renderView;
    w.head = readView(reinterpret_cast<const float*>(renderView + render_view::kViewOrigin),
                      reinterpret_cast<const float*>(renderView + render_view::kViewAxis));
    w.game = readView(gameOrigin, gameAxis);
    std::lock_guard lock(g_mutex);
    w.seq = ++g_seq;
    g_recent[w.seq % listener_match::kRecent] = w;
    g_unitsPerMetre = unitsPerMetre;
}

} // namespace evr::vkcore::listener_watch
