// Motion controllers, the virtual gamepad (controllers.hpp, docs/rig-findings/input-aim.md section 5, T-009
// L2).
//
// The exe imports XInputGetState from XINPUT1_3.dll by ordinal 2 only. Its import slot is replaced; the
// replacement calls the real function and, for pad 0 while the virtual gamepad is active, merges our
// input in (features/input/virtual_gamepad.hpp), so a connected pad keeps working. It runs on the game's
// pad sampler thread. Pad 0 reads as connected while the controllers are live; the packet number moves
// on whenever the merged state changes, which is when the game reads a new state.
//
// With the user-command hook the same replacement goes in for the Fortress's old computer (arcade_watch.hpp):
// XInput's answer passes through unchanged except while the computer is up, when pad 0 reads as connected
// with the controllers' pad merged in.
//
// Gamepad mode (the controllers off, gamepad_mode.hpp) puts a watch in the same slot instead: it calls the
// real function, notes the pad the game read and returns XInput's answer as it is, never changing it.

#include "vkcore/controllers_impl.hpp"
#include "vkcore/controllers_input_logs.hpp"

#include "features/input/virtual_gamepad.hpp"
#include "vkcore/arcade_watch.hpp"
#include "vkcore/gamepad_mode.hpp"
#include "vkcore/hook_guard.hpp"
#include "vkcore/import_patch.hpp"
#include "vkcore/log.hpp"
#include "vkcore/mp_guard.hpp"

#include <Xinput.h>

#include <atomic>
#include <cstddef>
#include <cstring>
#include <mutex>
#include <optional>

namespace evr::vkcore::controllers {

namespace {

constexpr const char* kTag = "controllers";
constexpr WORD kGetStateOrdinal = 2;

using GetStateFn = DWORD(WINAPI*)(DWORD, XINPUT_STATE*);
std::atomic<GetStateFn> g_original{nullptr};

std::mutex g_padMutex;
input::PadState g_lastPad;
DWORD g_ourPackets = 0;
DWORD g_lastRealPacket = 0;
std::atomic<bool> g_loggedFirst{false};

input::PadState fromXInput(const XINPUT_GAMEPAD& g) {
    return {g.wButtons, g.bLeftTrigger, g.bRightTrigger, g.sThumbLX, g.sThumbLY, g.sThumbRX, g.sThumbRY};
}

XINPUT_GAMEPAD toXInput(const input::PadState& p) {
    XINPUT_GAMEPAD g{};
    g.wButtons = p.buttons;
    g.bLeftTrigger = p.leftTrigger;
    g.bRightTrigger = p.rightTrigger;
    g.sThumbLX = p.thumbLX;
    g.sThumbLY = p.thumbLY;
    g.sThumbRX = p.thumbRX;
    g.sThumbRY = p.thumbRY;
    return g;
}

// The mapper allocates (its control map on a first build, its lists): on a failure the game gets XInput's own
// answer for that read; out is written only once the merged pad is made.
HookGuard g_getStateGuard("the XInputGetState replacement (virtual gamepad)");
HookGuard g_watchGuard("the XInputGetState watch (gamepad mode)");

HookGuard g_arcadeGuard("the XInputGetState replacement (the old computer)");
std::atomic<bool> g_loggedArcade{false};

// The packet number for `merged`: our own counter, moved on whenever the merged state or the real pad's
// packet changes, so the number never goes back when a real pad comes or goes.
DWORD nextPacket(const input::PadState& merged, DWORD realPacket) {
    std::lock_guard lock(g_padMutex);
    if (!(merged == g_lastPad) || realPacket != g_lastRealPacket) {
        g_lastPad = merged;
        g_lastRealPacket = realPacket;
        ++g_ourPackets;
    }
    return g_ourPackets;
}

// After the old computer's pad has answered once, a real pad's own answers on pad 0 keep our packet counter:
// the game takes a state only when the number goes up (PollPad, RVA 0x1DC5829 in build 25216728), and the
// real pad's number can be below the one ours reached.
void keepPacketsRising(DWORD result, XINPUT_STATE* out) {
    if (result == ERROR_SUCCESS && g_loggedArcade.load(std::memory_order_acquire)) {
        out->dwPacketNumber = nextPacket(fromXInput(out->Gamepad), out->dwPacketNumber);
    }
}

// The old computer's pad merged with a real one while it is up; XInput's own answer otherwise.
DWORD answerArcade(DWORD result, XINPUT_STATE* out) {
    bool answered = false;
    g_arcadeGuard.run([&] {
        const std::optional<input::PadState> ours = arcadePadNow();
        if (!ours) {
            keepPacketsRising(result, out);
            return;
        }
        const bool connected = result == ERROR_SUCCESS;
        const input::PadState real = connected ? fromXInput(out->Gamepad) : input::PadState{};
        const input::PadState merged = input::mergePads(real, *ours);
        out->dwPacketNumber = nextPacket(merged, connected ? out->dwPacketNumber : 0);
        out->Gamepad = toXInput(merged);
        answered = true;
        if (!g_loggedArcade.exchange(true)) {
            EVR_LOG(
                "%s: the old computer: the controllers' pad answers the game's first read (a real pad is %s)",
                kTag, connected ? "connected" : "not connected");
        }
    });
    return answered ? static_cast<DWORD>(ERROR_SUCCESS) : result;
}

DWORD WINAPI hookedGetState(DWORD user, XINPUT_STATE* out) {
    const GetStateFn original = g_original.load(std::memory_order_acquire);
    const DWORD result = original ? original(user, out) : static_cast<DWORD>(ERROR_DEVICE_NOT_CONNECTED);
    State& s = state();
    if (user != 0 || !out) {
        return result;
    }
    if (!mp_guard::allowsGameTouch() || !s.attached.load(std::memory_order_acquire)) {
        if (!s.xinputActive.load(std::memory_order_acquire)) {
            g_arcadeGuard.run([&] { keepPacketsRising(result, out); });
        }
        return result;
    }
    if (!s.xinputActive.load(std::memory_order_acquire)) {
        // The old computer (arcade_watch.hpp): pad 0 is the controllers' pad only while it is up.
        return answerArcade(result, out);
    }
    // Pad 0 stays connected while the controllers are attached, even while their input is stale (the
    // headset taken off), so the game never sees the pad come and go.
    bool answered = false;
    g_getStateGuard.run([&] {
        const MappedInput mapped = runMapper();
        InputSummaryCommit summary{true}; // the pad below carries what the mapper made
        s.padReads.fetch_add(1, std::memory_order_relaxed);
        const bool connected = result == ERROR_SUCCESS;
        const input::PadState real = connected ? fromXInput(out->Gamepad) : input::PadState{};
        input::Axis2 look;
        if (game::contains(mapped.input.down, game::GameAction::WeaponWheel)) {
            look = mapped.input.wheelPointer;
        } else if (!s.angleHook) {
            look.x = mapped.turnStick.x; // no turn hook: turn through the game's own stick look
        }
        const input::PadState ours =
            mapped.live ? input::padStateFor(mapped.actions, mapped.input.move, look) : input::PadState{};
        const input::PadState merged = input::mergePads(real, ours);
        out->dwPacketNumber = nextPacket(merged, connected ? out->dwPacketNumber : 0);
        out->Gamepad = toXInput(merged);
        answered = true;
        if (!g_loggedFirst.exchange(true)) {
            EVR_LOG("%s: the virtual gamepad answers the game's first read (a real pad is %s)", kTag,
                    connected ? "connected" : "not connected");
        }
    });
    return answered ? static_cast<DWORD>(ERROR_SUCCESS) : result;
}

// Gamepad mode's watch: the game's call goes to XInput, and XInput's answer back to the game as it is.
DWORD WINAPI watchedGetState(DWORD user, XINPUT_STATE* out) {
    const GetStateFn original = g_original.load(std::memory_order_acquire);
    const DWORD result = original ? original(user, out) : static_cast<DWORD>(ERROR_DEVICE_NOT_CONNECTED);
    if (out) {
        g_watchGuard.run([&] {
            notePadRead(static_cast<unsigned>(user),
                        result == ERROR_SUCCESS ? std::optional(fromXInput(out->Gamepad)) : std::nullopt);
        });
    }
    return result;
}

bool isXInputModule(const char* name) {
    return _strnicmp(name, "xinput", 6) == 0;
}

// The exe's import slot of XInputGetState (by ordinal or by name) and the DLL it is imported from; nullptr
// when the exe does not import it, with `noImports` set when it has no imports at all.
IMAGE_THUNK_DATA64* getStateSlot(std::byte* module, const char*& dll, bool& noImports) {
    const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(module);
    const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS64*>(module + dos->e_lfanew);
    const IMAGE_DATA_DIRECTORY& dir = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
    noImports = !dir.VirtualAddress;
    if (noImports) {
        return nullptr;
    }
    for (auto* desc = reinterpret_cast<const IMAGE_IMPORT_DESCRIPTOR*>(module + dir.VirtualAddress);
         desc->Name; ++desc) {
        dll = reinterpret_cast<const char*>(module + desc->Name);
        if (!isXInputModule(dll) || !desc->OriginalFirstThunk) {
            continue;
        }
        auto* names = reinterpret_cast<const IMAGE_THUNK_DATA64*>(module + desc->OriginalFirstThunk);
        auto* slots = reinterpret_cast<IMAGE_THUNK_DATA64*>(module + desc->FirstThunk);
        for (; names->u1.AddressOfData; ++names, ++slots) {
            bool match = false;
            if (IMAGE_SNAP_BY_ORDINAL64(names->u1.Ordinal)) {
                match = IMAGE_ORDINAL64(names->u1.Ordinal) == kGetStateOrdinal;
            } else {
                const auto* byName =
                    reinterpret_cast<const IMAGE_IMPORT_BY_NAME*>(module + names->u1.AddressOfData);
                match = std::strcmp(reinterpret_cast<const char*>(byName->Name), "XInputGetState") == 0;
            }
            if (match) {
                return slots;
            }
        }
    }
    return nullptr;
}

// `replacement` in the XInputGetState slot, the real function kept in g_original. `what` names it in the log.
bool replaceGetState(GetStateFn replacement, const char* what) {
    auto* module = reinterpret_cast<std::byte*>(GetModuleHandleW(nullptr));
    const char* dll = "";
    bool noImports = false;
    IMAGE_THUNK_DATA64* slot = getStateSlot(module, dll, noImports);
    if (noImports) {
        EVR_LOG("%s: the exe has no imports; no %s", kTag, what);
        return false;
    }
    if (!slot) {
        EVR_LOG("%s: the exe does not import XInputGetState; no %s", kTag, what);
        return false;
    }
    // Once only: a second replacement would keep the first one (or itself) as the call to pass on, and every
    // XInputGetState would then call itself forever. installGameHooks installs once (call_once) and the
    // virtual gamepad and the pad watch never go in together; this keeps it so if that ever changes. The
    // check reads the exe's live import slot, so it has no unit test.
    const GetStateFn current = reinterpret_cast<GetStateFn>(slot->u1.Function);
    if (current == replacement) {
        EVR_LOG("%s: %s: the XInputGetState import already goes to it", kTag, what);
        return true;
    }
    if (g_original.load(std::memory_order_acquire) != nullptr) {
        EVR_LOG("%s: the XInputGetState import is already replaced; no %s", kTag, what);
        return false;
    }
    // The original is stored before the slot is switched, so a racing call never sees null.
    g_original.store(current, std::memory_order_release);
    if (!writeReadOnlySlot(&slot->u1.Function, reinterpret_cast<void*>(replacement))) {
        EVR_LOG("%s: cannot unprotect the XInputGetState import; no %s", kTag, what);
        return false;
    }
    EVR_LOG("%s: %s: %s XInputGetState import replaced (IAT RVA 0x%X)", kTag, what, dll,
            static_cast<unsigned>(reinterpret_cast<std::byte*>(&slot->u1.Function) - module));
    return true;
}

} // namespace

bool installXInputHook() {
    return replaceGetState(&hookedGetState, "virtual gamepad");
}

bool installArcadePadHook() {
    return replaceGetState(&hookedGetState, "the old computer's pad");
}

bool installPadWatch() {
    return replaceGetState(&watchedGetState, "pad watch");
}

} // namespace evr::vkcore::controllers
