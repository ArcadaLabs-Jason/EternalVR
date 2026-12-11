// The Fortress of Doom's old computer under the motion controllers (arcade_watch.hpp).

#include "vkcore/arcade_watch.hpp"

#include "vkcore/controllers_impl.hpp"
#include "vkcore/game_build.hpp"
#include "vkcore/game_text.hpp"
#include "vkcore/keep_active.hpp"
#include "vkcore/log.hpp"
#include "vkcore/mp_guard.hpp"

#include <dbt.h>

#include <atomic>
#include <cstdint>
#include <mutex>
#include <string>
#include <string_view>

namespace evr::vkcore::controllers {

namespace {

constexpr const char* kTag = "arcade";

// Type info (Steam build 25216728; Game Pass 1.0.56.0 the same layout).
constexpr std::size_t kPlayerLastUsedInteractable = 0x5B20; // idManagedClassPtr<idInteractable>
constexpr std::size_t kPlayerInhibitFlags = 0x87FC;         // idPlayer::inhibitFlags
constexpr std::size_t kManagedObject = 0x8;
constexpr std::size_t kDoomCurrentScreen = 0x2B50;   // DoomClassicScreens_t
constexpr std::size_t kDoomPlayerActivator = 0x2B80; // idPlayer*
constexpr std::string_view kDoomClass = ".?AVidInteractable_Doom@@";
constexpr double kFrameStaleSeconds = 0.25;
// A screen the camera hook has not confirmed for this long reads as closed (a load, the controllers
// detached).
constexpr double kScreenStaleSeconds = 2.0;
constexpr int kLoggedReadings = 80;

GameImage g_image;
std::atomic<bool> g_on{false};
std::atomic<input::ArcadeScreen> g_screen{input::ArcadeScreen::Closed};
std::atomic<LONGLONG> g_screenQpc{0};

// The camera hook's thread only.
input::ArcadeWatch g_watch;
const std::byte* g_lastObject = nullptr;
const std::byte* g_lastVtable = nullptr;
bool g_lastDoom = false;
input::ArcadeReading g_lastReading;
bool g_haveLast = false;
int g_loggedReadings = 0;
std::uint64_t g_opens = 0;
std::uint32_t g_lastInhibit = 0;
bool g_loggedHeld = false;
int g_heldEpisodes = 0;
constexpr int kLoggedHeldEpisodes = 20;

// The mapper's last frame for the pad.
std::mutex g_frameMutex;
input::InputFrame g_frame;
LONGLONG g_frameQpc = 0;

bool switchedOff() {
    std::wstring value;
    return readEnv(L"ETERNALVR_ARCADE", value) && value == L"0";
}

bool sameReading(const input::ArcadeReading& a, const input::ArcadeReading& b) {
    return a.read == b.read && a.inhibited == b.inhibited && a.doomComputer == b.doomComputer &&
           a.activatorIsPlayer == b.activatorIsPlayer && a.screen == b.screen;
}

input::ArcadeReading readArcade(const std::byte* player) {
    input::ArcadeReading r;
    std::uint32_t inhibit = 0;
    const std::byte* object = nullptr;
    if (!safeRead(player + kPlayerInhibitFlags, inhibit) ||
        !safeRead(player + kPlayerLastUsedInteractable + kManagedObject, object)) {
        return r;
    }
    r.inhibited = inhibit != 0;
    g_lastInhibit = inhibit;
    // The class is looked up again whenever the object or its vtable changes (a freed entity's place taken by
    // another object keeps neither).
    const std::byte* vtable = nullptr;
    if (object && !safeRead(object, vtable)) {
        return r;
    }
    if (object != g_lastObject || vtable != g_lastVtable) {
        g_lastObject = object;
        g_lastVtable = vtable;
        const std::string_view name = vtable ? rttiName(g_image, vtable) : std::string_view{};
        g_lastDoom = name == kDoomClass;
        if (g_loggedReadings < kLoggedReadings) {
            EVR_LOG("%s: the player's last used interactable is %s%s", kTag,
                    object ? (name.empty() ? "an object of unknown class" : std::string(name).c_str())
                           : "none",
                    g_lastDoom ? " (the old computer's class)" : "");
        }
    }
    r.doomComputer = g_lastDoom;
    if (r.doomComputer) {
        std::int32_t screen = -1;
        const std::byte* activator = nullptr;
        if (!safeRead(object + kDoomCurrentScreen, screen) ||
            !safeRead(object + kDoomPlayerActivator, activator)) {
            return r;
        }
        r.screen = screen;
        r.activatorIsPlayer = activator == player;
    }
    r.object = reinterpret_cast<std::uintptr_t>(object);
    r.read = true;
    return r;
}

// The game looks for a pad that was not connected only after Windows says its devices changed: its window
// procedure takes WM_DEVICECHANGE with DBT_DEVNODES_CHANGED and asks its pad thread to probe the missing pads
// again (Steam build 25216728: the window procedure's case at RVA 0x1DC40BB, idJoystickWin32's re-probe at
// 0x1DC48F0 setting each missing pad's probe flag; the thread at 0x1DC4AA0 calls XInputGetState for a pad
// only while that flag is set). So the pad the controllers make is seen from the next probe on; once the
// computer closes, the next poll gets XInput's own answer (no pad) and the game lets pad 0 go, as when a pad
// is unplugged.
void askForPadProbe() {
    HWND window = gameWindow();
    const bool posted = window && PostMessageW(window, WM_DEVICECHANGE, DBT_DEVNODES_CHANGED, 0);
    if (g_loggedReadings < kLoggedReadings) {
        EVR_LOG("%s: %s", kTag,
                posted ? "asked the game to look for pads again (WM_DEVICECHANGE, devices changed)"
                       : "could not ask the game to look for pads again (no game window)");
    }
}

} // namespace

bool installArcade() {
    State& s = state();
    if (switchedOff()) {
        EVR_LOG("%s: off (ETERNALVR_ARCADE=0): the old computer takes only a keyboard or a pad", kTag);
        return false;
    }
    if (!currentGameBuild() || !locateGameImage(g_image, kTag)) {
        EVR_LOG("%s: unknown game build: the old computer takes only a keyboard or a pad", kTag);
        return false;
    }
    if (!s.xinputHook) {
        s.xinputHook = installArcadePadHook();
    }
    if (!s.xinputHook) {
        EVR_LOG("%s: no XInput replacement: the old computer takes only a keyboard or a pad", kTag);
        return false;
    }
    g_on.store(true, std::memory_order_release);
    EVR_LOG(
        "%s: on: while the Fortress's old computer is up the controllers act as a pad there (pad 0 through "
        "the XInput import) and their gameplay actions are held back; the Menu button still closes it "
        "(ETERNALVR_ARCADE=0 turns this off)",
        kTag);
    return true;
}

void noteArcadeFrame(const std::byte* player) {
    if (!g_on.load(std::memory_order_acquire)) {
        return;
    }
    // A frame the layer may not read (the multiplayer guard off, no player) counts as a closed reading, so
    // the watch cannot stay up through it.
    input::ArcadeReading reading;
    if (mp_guard::allowsGameTouch() && isPlayerSafe(player)) {
        reading = readArcade(player);
    }
    if ((!g_haveLast || !sameReading(reading, g_lastReading)) && g_loggedReadings < kLoggedReadings) {
        ++g_loggedReadings;
        EVR_LOG("%s: reading: %s, inhibit 0x%X, the old computer %d, activated by the player %d, screen %d",
                kTag, reading.read ? "read" : "not read", g_lastInhibit, reading.doomComputer ? 1 : 0,
                reading.activatorIsPlayer ? 1 : 0, reading.screen);
    }
    g_lastReading = reading;
    g_haveLast = true;
    const input::ArcadeScreen before = g_watch.screen();
    const input::ArcadeScreen now = g_watch.update(reading);
    if (g_watch.heldAsLeft() != g_loggedHeld) {
        g_loggedHeld = g_watch.heldAsLeft();
        if (g_loggedHeld && ++g_heldEpisodes <= kLoggedHeldEpisodes) {
            EVR_LOG(
                "%s: the player is held (inhibit 0x%X) with the old computer as it was left (screen %d): not "
                "taken as up, the controllers' gameplay actions stay",
                kTag, g_lastInhibit, reading.screen);
        }
    }
    const LONGLONG lastQpc = g_screenQpc.load(std::memory_order_acquire);
    if (now != input::ArcadeScreen::Closed && before != input::ArcadeScreen::Closed && lastQpc != 0 &&
        secondsSince(lastQpc) > kScreenStaleSeconds) {
        askForPadProbe(); // the game let pad 0 go while no frame confirmed the screen
    }
    if (now != before) {
        if (before == input::ArcadeScreen::Closed) {
            ++g_opens;
            askForPadProbe();
        }
        EVR_LOG("%s: %s -> %s (screen %d, opening %llu)%s", kTag, input::arcadeScreenName(before),
                input::arcadeScreenName(now), reading.screen, static_cast<unsigned long long>(g_opens),
                now == input::ArcadeScreen::Closed ? ": the controllers' gameplay actions are back"
                : before == input::ArcadeScreen::Closed
                    ? ": the controllers act as a pad, their gameplay actions are held back"
                    : "");
    }
    g_screen.store(now, std::memory_order_release);
    g_screenQpc.store(nowQpc(), std::memory_order_release);
}

input::ArcadeScreen arcadeScreen() {
    if (!g_on.load(std::memory_order_acquire)) {
        return input::ArcadeScreen::Closed;
    }
    const LONGLONG at = g_screenQpc.load(std::memory_order_acquire);
    if (at == 0 || secondsSince(at) > kScreenStaleSeconds) {
        return input::ArcadeScreen::Closed;
    }
    return g_screen.load(std::memory_order_acquire);
}

void publishArcadeFrame(const input::InputFrame& frame) {
    if (arcadeScreen() == input::ArcadeScreen::Closed) {
        return;
    }
    std::lock_guard lock(g_frameMutex);
    g_frame = frame;
    g_frameQpc = nowQpc();
}

std::optional<input::PadState> arcadePadNow() {
    const input::ArcadeScreen screen = arcadeScreen();
    if (screen == input::ArcadeScreen::Closed) {
        return std::nullopt;
    }
    input::InputFrame frame;
    {
        std::lock_guard lock(g_frameMutex);
        if (g_frameQpc == 0 || secondsSince(g_frameQpc) > kFrameStaleSeconds) {
            return input::PadState{}; // the pad stays connected, at rest
        }
        frame = g_frame;
    }
    return input::arcadePad(frame, weaponHand(), screen);
}

} // namespace evr::vkcore::controllers
