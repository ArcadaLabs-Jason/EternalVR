// Motion controllers, hand aim and shots (controllers.hpp, docs/rig-findings/input-aim.md section 2, T-055).
//
// - Hand aim reuses head aim's closed loop (presenter_aim.cpp): each game frame it reads the game's own
//   angles back and moves them to body + target, where the target here is the weapon hand's aim ray
//   instead of the head. The render camera stays on the head.
// - Forced views: an entry hook on idPlayer::SetViewAngles (RVA 0x1454480) counts calls from anywhere but
//   the per-tick view update (idPlayer::UpdateViewAngles, whose call is found by its target); with the
//   player's view inhibit bits and cutscenes they feed the gate that makes hand aim yield. On a climbable
//   wall (climb_hook.cpp) the gate yields the shots and viewmodel but hand aim aims with the head, and the
//   game's own calls there (the climb animation's deltas every tick, the let-go once) do not end that. The
//   hook also notes how far each foreign call turns the view, for the climb stats (takeForeignViewWrites).
// - Shots: a mid-hook in idHands::FireWeapon just after GetWeaponFireInfo returns (RVA 0x135D733): the
//   fire position [rsp+0x68] and fire axis [rbp+0x2B0] are replaced with the hand ray, so hitscan and
//   projectiles leave the gun, not the eye. The game adds spread and derives the muzzle offset afterwards.
//   The same hook counts the local player's shots for bHaptics (bhaptics_game.cpp), whatever the aim. A Flame
//   Belch shot (the hook sees it with the held weapon's decl while the Belch's button is held) takes the
//   head's or the off hand's ray under ETERNALVR_EQUIPMENT_AIM (action_aim_hook.cpp).
// - Melee aim (features/input/action_aim.hpp): while a melee press asks for it, the view follows the head
//   or the off hand instead of the weapon hand.
// - Swimming: the game swims and dashes along its view, so while the swim fists are in the hands
//   (viewmodel_hook.cpp) the view follows the head, as on a climbable wall: the player dives where they look.

#include "vkcore/controllers_impl.hpp"

#include "features/comfort/glory_kill.hpp"

#include "features/input/gamepad_mode.hpp"
#include "vkcore/controllers.hpp"
#include "vkcore/game_text.hpp"
#include "vkcore/gamepad_mode.hpp"
#include "vkcore/head_sweep.hpp"
#include "vkcore/log.hpp"
#include "vkcore/mid_hook.hpp"
#include "vkcore/mp_guard.hpp"
#include "xr_math/hand_aim.hpp"

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <mutex>
#include <optional>
#include <string>

namespace evr::vkcore::controllers {

namespace {

// syncKillActive: the last sync entity seen, whether it is a kill, and how many were logged.
constexpr int kLoggedSyncs = 40;
std::mutex g_syncMutex;
const std::byte* g_syncSeen = nullptr;
bool g_syncKill = false;
int g_loggedSyncs = 0;

constexpr const char* kTag = "controllers";

// input-aim.md 1.3 (k) and (j).
constexpr const char* kSetViewAnglesSignature =
    "48 89 5C 24 10 48 89 6C 24 18 57 41 56 41 57 48 83 EC 20 41 0F B6 E8 4C 8B FA 48 8B F9";
constexpr const char* kUpdateViewAnglesSignature =
    "40 55 53 56 48 8B EC 48 83 EC 70 48 8B F1 48 8B 0D ?? ?? ?? ??";
// How far into UpdateViewAngles its SetViewAngles call is looked for (it is at +0x533 in build 25216728).
constexpr std::size_t kUpdateViewAnglesScan = 0x1000;

// input-aim.md section 2: FireWeapon's call of GetWeaponFireInfo, from `lea r9,[rsp+0x68]` (firePos).
constexpr const char* kFireSignature =
    "4C 8D 4C 24 68 48 8D 4C 24 78 49 8B D6 48 89 4C 24 28 48 8D 8D ?? ?? ?? ?? "
    "48 89 4C 24 20 49 8B CF E8 ?? ?? ?? ?? 0F B6 44 24 40";
constexpr std::size_t kFireAxisDisp = 21; // lea rcx,[rbp+fireAxis]
constexpr std::size_t kFireCall = 33;     // call GetWeaponFireInfo
constexpr std::size_t kFireHook = 38;     // the instruction after the call
constexpr std::int32_t kFireAxisFromRbp = 0x2B0;
constexpr std::size_t kFirePosFromRsp = 0x68;
constexpr const char* kGetWeaponFireInfoSignature =
    "4C 8B DC 55 53 56 57 41 55 41 56 41 57 49 8D AB ?? ?? ?? ?? 48 81 EC 20 02 00 00 48 8B 05 ?? ?? ?? ?? "
    "48 "
    "33 C4 48 89 85 ?? ?? ?? ?? 48 83 B9 ?? ?? ?? ?? 00 4D 8B F1 48 8B B5 ?? ?? ?? ??";

// Type info (build 25216728; the offsets are used only when PlayerAim confirmed the build).
constexpr std::size_t kHandsOwner = 0x358; // idHands::owner
// idHands::overrideStartFxAxis (idMat3): GetWeaponFireInfo resets it to identity and sets it to the Flame
// Belch's fire axis. It drives the hands' effect group (0x136CD70), not the plume
// (equipment_launch_hook.cpp): read only, to tell a Belch shot.
constexpr std::size_t kHandsStartFxAxis = 0x8E3C;
constexpr std::size_t kPlayerInhibitFlags = 0x87FC;       // idPlayer::inhibitFlags
constexpr std::size_t kPlayerFirstPersonOrigin = 0x16580; // idPlayer::firstPersonViewOrigin
// A foreign SetViewAngles turns the view when its pitch or yaw leaves the player's by more than this.
constexpr float kTurnDegrees = 0.01f;

// An idMat3 that is the identity (overrideStartFxAxis as GetWeaponFireInfo resets it).
bool isIdentity(const float (&m)[9]) {
    for (int i = 0; i < 9; ++i) {
        if (m[i] != (i % 4 == 0 ? 1.0f : 0.0f)) {
            return false;
        }
    }
    return true;
}

// The shot's fire info is the Flame Belch's: GetWeaponFireInfo, which resets overrideStartFxAxis for every
// shot, set it (not identity).
bool belchFireInfo(const std::byte* hands) {
    float fxAxis[9];
    return safeCopy(fxAxis, hands + kHandsStartFxAxis, sizeof(fxAxis)) && !isIdentity(fxAxis);
}

// The farthest a shot may start from the eye, in metres (arm's reach plus the controller).
constexpr float kMaxReachMetres = 1.0f;
// A game fire position this far from the eye is the muzzle, not the view origin.
constexpr float kMuzzleEpsilonMetres = 0.02f;
// A shot's start at the hand past a wall goes back to this far short of the wall (T-181).
constexpr float kWallClearMetres = 0.02f;

std::atomic<const std::byte*> g_updateViewAnglesReturn{nullptr};
// The idPlayer the camera hook last saw (the forced-view hook counts only its calls).
std::atomic<const std::byte*> g_viewPlayer{nullptr};
// The gate yields everything but the aim, which takes the head (a climbable wall; camera hook only).
std::atomic<bool> g_headAims{false};
// The gate yields only the aim (the weapon wheel is up; camera hook only): `yielding` stays false.
std::atomic<bool> g_aimOnly{false};
// The gate yields because the game sets the view angles itself (not its settling; camera hook only).
std::atomic<bool> g_gameSetsView{false};
// The view follows the head because the player swims (camera hook only), and how often that changed.
std::atomic<bool> g_swimAims{false};
std::atomic<std::uint64_t> g_loggedSwims{0};
const std::byte* g_imageBase = nullptr;

// The camera hook runs the gate: the controllers attached, or gamepad mode's view reads (gamepad_mode.hpp).
bool gateLive() {
    return state().attached.load(std::memory_order_acquire) || gamepadView();
}

// Distinct foreign SetViewAngles callers seen, for the log (the live check of section 2's table).
std::mutex g_callersMutex;
std::array<std::uintptr_t, 16> g_callers{};
std::size_t g_callerCount = 0;

// Foreign SetViewAngles calls for the view player since the camera hook last took them
// (takeForeignViewWrites): the climb stats show whether the game turns the view on a climbable wall.
std::atomic<std::uint32_t> g_foreignWrites{0};
std::atomic<std::uint32_t> g_foreignTurns{0};
std::atomic<float> g_foreignLargestTurn{0.0f};
std::atomic<std::uintptr_t> g_foreignTurnCaller{0};

std::atomic<std::uint64_t> g_loggedShots{0};
std::atomic<ULONGLONG> g_lastShotStats{0};
std::atomic<float> g_maxAimError{0.0f};

void noteCaller(const std::byte* returnAddress) {
    const auto rva = static_cast<std::uintptr_t>(returnAddress - g_imageBase);
    std::lock_guard lock(g_callersMutex);
    for (std::size_t i = 0; i < g_callerCount; ++i) {
        if (g_callers[i] == rva) {
            return;
        }
    }
    if (g_callerCount < g_callers.size()) {
        g_callers[g_callerCount++] = rva;
        EVR_LOG("%s: SetViewAngles called from RVA 0x%llX (a forced view except on a climbable wall; hand "
                "aim yields)",
                kTag, static_cast<unsigned long long>(rva));
    }
}

// How far a foreign call turns the view: the angles passed (rdx) against the player's (rcx), read only.
void noteViewTurn(const HookRegisters& regs, const std::byte* returnAddress) {
    g_foreignWrites.fetch_add(1, std::memory_order_relaxed);
    float to[3];
    float from[3];
    if (!safeCopy(to, reinterpret_cast<const std::byte*>(regs.rdx), sizeof(to)) ||
        !safeCopy(from, reinterpret_cast<const std::byte*>(regs.rcx) + kPlayerViewAngles, sizeof(from))) {
        return;
    }
    const float turn = std::max(std::fabs(std::remainder(to[0] - from[0], 360.0f)),
                                std::fabs(std::remainder(to[1] - from[1], 360.0f)));
    if (!std::isfinite(turn) || turn <= kTurnDegrees) {
        return;
    }
    g_foreignTurns.fetch_add(1, std::memory_order_relaxed);
    float largest = g_foreignLargestTurn.load(std::memory_order_relaxed);
    while (turn > largest) {
        if (g_foreignLargestTurn.compare_exchange_weak(largest, turn)) {
            g_foreignTurnCaller.store(static_cast<std::uintptr_t>(returnAddress - g_imageBase),
                                      std::memory_order_relaxed);
            break;
        }
    }
}

void onSetViewAngles(const HookRegisters& regs) {
    const std::byte* returnAddress = nullptr;
    if (!safeRead(reinterpret_cast<const std::byte*>(regs.rsp), returnAddress)) {
        return;
    }
    // Only calls for the local player count (rcx is the idPlayer the view is set on).
    if (returnAddress != g_updateViewAnglesReturn.load(std::memory_order_relaxed) &&
        reinterpret_cast<const std::byte*>(regs.rcx) == g_viewPlayer.load(std::memory_order_relaxed)) {
        state().foreignSetViewAngles.fetch_add(1, std::memory_order_relaxed);
        noteCaller(returnAddress);
        noteViewTurn(regs, returnAddress);
    }
}

bool readVec3(const std::byte* at, Vec3& out) {
    float v[3];
    if (!safeCopy(v, at, sizeof(v)) || !std::isfinite(v[0]) || !std::isfinite(v[1]) || !std::isfinite(v[2])) {
        return false;
    }
    out = {v[0], v[1], v[2]};
    return true;
}

void logShotStats(State& s) {
    const ULONGLONG ticks = GetTickCount64();
    ULONGLONG last = g_lastShotStats.load();
    if (ticks - last < 10000 || !g_lastShotStats.compare_exchange_strong(last, ticks)) {
        return;
    }
    EVR_LOG(
        "%s: %llu shot(s), %llu from the hand (%llu taken back from behind a wall); view-to-hand error over "
        "0.5 deg in %llu, max %.2f deg",
        kTag, static_cast<unsigned long long>(s.shots.load()),
        static_cast<unsigned long long>(s.shotsRewritten.load()),
        static_cast<unsigned long long>(s.shotsBehindWall.load()),
        static_cast<unsigned long long>(s.shotsOverHalfDegree.load()), g_maxAimError.load());
}

void onFire(const HookRegisters& regs) {
    if (!mp_guard::allowsGameTouch()) {
        return;
    }
    State& s = state();
    const input::ControllerSettings& cfg = settings();
    const bool handAim = cfg.aim == input::AimSource::Hand && s.attached.load(std::memory_order_acquire);
    if (!handAim && !cfg.bhaptics) {
        return;
    }
    const auto* hands = reinterpret_cast<const std::byte*>(regs.r15);
    const std::byte* owner = nullptr;
    if (!safeRead(hands + kHandsOwner, owner) || !isPlayerSafe(owner)) {
        return; // not the local player's hands
    }
    // A Flame Belch shot is told by its fire info (belchFireInfo), not by its button: a Belch fires its
    // burst for about half a second after a tap, and a shot after the button was let go played the held
    // gun's kick on the weapon arm's side.
    noteBhapticsShot(hands, belchFireInfo(hands));
    if (!handAim) {
        return;
    }
    s.shots.fetch_add(1, std::memory_order_relaxed);
    const TickView view = tickView();
    const WorldHand& world = view.world;
    Vec3 eye;
    auto* firePos = reinterpret_cast<std::byte*>(regs.rsp + kFirePosFromRsp);
    auto* fireAxis = reinterpret_cast<std::byte*>(regs.rbp + kFireAxisFromRbp);
    Vec3 gamePos;
    float axis[9];
    if (!view.worldCurrent || s.yielding.load() || !readVec3(owner + kPlayerFirstPersonOrigin, eye) ||
        !readVec3(firePos, gamePos) || !safeCopy(axis, fireAxis, sizeof(axis))) {
        logShotStats(s);
        return;
    }
    // A Flame Belch shot under ETERNALVR_EQUIPMENT_AIM keeps its start at the shoulder launcher's muzzle,
    // which is drawn at the head (launcher_place.hpp), and goes along the head's or the off hand's ray, as
    // its flames do (equipment_launch_hook.cpp), so the damage cone and the plume start at the launcher the
    // player sees and point the same way. Without the launcher's downward turn
    // (launchDirOffsetDegsFlameBelch): carried onto the head's ray it sent the flames 30 to 45 deg low. A
    // shot is the Belch's when GetWeaponFireInfo, which resets overrideStartFxAxis for every shot, set it
    // (not identity), so a gun fired while the Belch's button is held keeps the weapon hand.
    const bool belchShot = belchFireInfo(hands);
    const xr_math::EyeRelativePose* alternate = actionShotRay(world, hands, belchShot);
    const xr_math::EyeRelativePose& ray = alternate ? *alternate : world.aim;
    const Vec3 direction = ray.axis.forward;
    const auto gameAngles = xr_math::anglesOfDirection({axis[0], axis[1], axis[2]});
    const auto handAngles = xr_math::anglesOfDirection(direction);
    float error = -1.0f;
    if (gameAngles && handAngles && !alternate) {
        error = xr_math::aimErrorDegrees(*gameAngles, *handAngles);
        if (error > 0.5f) {
            s.shotsOverHalfDegree.fetch_add(1, std::memory_order_relaxed);
        }
        float max = g_maxAimError.load();
        while (error > max && !g_maxAimError.compare_exchange_weak(max, error)) {
        }
    }
    std::optional<xr_math::Shot> shot;
    // Hitscan starts at the eye; it moves to the hand. Weapons that fire from the muzzle (the Heavy Cannon,
    // projectiles) start at the muzzle tag of the viewmodel, which the viewmodel hook puts at the hand; the
    // start moves onto the hand ray as far along it as the muzzle is, so the shot runs down the aim dot's
    // line also when an animation (a scope) moves the muzzle off it. The Flame Belch starts at its launcher.
    const Vec3 fromEye = gamePos - eye;
    const bool fromMuzzle = length(fromEye) > kMuzzleEpsilonMetres * world.unitsPerMetre;
    if (!alternate && cfg.shotOrigin == input::ShotOrigin::Hand) {
        const float along = fromMuzzle ? std::max(0.0f, dot(fromEye - ray.offset, direction)) : 0.0f;
        shot =
            xr_math::shotFromHand(eye, ray.offset, direction, kMaxReachMetres * world.unitsPerMetre, along);
    } else if (const auto only = xr_math::axisFromDirection(direction)) {
        shot = xr_math::Shot{gamePos, *only};
    }
    if (!shot || !mp_guard::allowsGameTouch()) {
        return;
    }
    // The way from the eye to the hand: a wall on it (or a demon) takes the start back to just short of it,
    // so a gun pushed through a thin wall fires on the player's side and a demon in between is still hit.
    if (!alternate && cfg.shotOrigin == input::ShotOrigin::Hand) {
        bool inContact = false;
        const float span = length(shot->origin - eye);
        if (const auto hit = span > 0.0f ? sweepShot(owner, eye, shot->origin, inContact) : std::nullopt) {
            const float back = kWallClearMetres * world.unitsPerMetre / span;
            shot->origin = eye + (shot->origin - eye) * std::max(0.0f, *hit - back);
            if (s.shotsBehindWall.fetch_add(1, std::memory_order_relaxed) < 5) {
                EVR_LOG("%s: shot: the way from the eye to the hand meets something at %.2f m of %.2f m; "
                        "the shot starts there",
                        kTag, *hit * span / world.unitsPerMetre, span / world.unitsPerMetre);
            }
        }
    }
    const float pos[3] = {shot->origin.x, shot->origin.y, shot->origin.z};
    const float newAxis[9] = {shot->axis.forward.x, shot->axis.forward.y, shot->axis.forward.z,
                              shot->axis.left.x,    shot->axis.left.y,    shot->axis.left.z,
                              shot->axis.up.x,      shot->axis.up.y,      shot->axis.up.z};
    safeCopy(firePos, pos, sizeof(pos));
    safeCopy(fireAxis, newAxis, sizeof(newAxis));
    s.shotsRewritten.fetch_add(1, std::memory_order_relaxed);
    if (g_loggedShots.fetch_add(1) < 10) {
        EVR_LOG(
            "%s: shot: game start (%.2f %.2f %.2f) dir (%.3f %.3f %.3f) -> hand start (%.2f %.2f %.2f) dir "
            "(%.3f %.3f %.3f); eye (%.2f %.2f %.2f); view-to-hand error %.2f deg",
            kTag, gamePos.x, gamePos.y, gamePos.z, axis[0], axis[1], axis[2], pos[0], pos[1], pos[2],
            newAxis[0], newAxis[1], newAxis[2], eye.x, eye.y, eye.z, error);
    }
    logShotStats(s);
}

bool hookAt(const GameImage& image, const char* name, const std::byte* at, MidHookCallback callback) {
    std::string error;
    if (!installMidHook(const_cast<std::byte*>(at), callback, error)) {
        EVR_LOG("%s: %s hook at RVA 0x%X failed: %s", kTag, name, image.rva(at), error.c_str());
        return false;
    }
    EVR_LOG("%s: %s hook at RVA 0x%X", kTag, name, image.rva(at));
    return true;
}

// The address after UpdateViewAngles' call of SetViewAngles: the one caller that is not a forced view.
const std::byte* findUpdateReturn(const GameImage& image, const std::byte* setViewAngles) {
    const std::byte* update = findUnique(image, kTag, "UpdateViewAngles", kUpdateViewAnglesSignature);
    if (!update) {
        return nullptr;
    }
    const std::byte* found = nullptr;
    int count = 0;
    for (std::size_t i = 0; i + 5 <= kUpdateViewAnglesScan && image.inText(update + i, 5); ++i) {
        if (update[i] != std::byte{0xE8}) {
            continue;
        }
        const std::byte* next = update + i + 5;
        if (next + readI32(update + i + 1) == setViewAngles) {
            found = next;
            ++count;
        }
    }
    if (count != 1) {
        EVR_LOG("%s: UpdateViewAngles calls SetViewAngles %d time(s) in its first 0x%zX bytes, expected 1",
                kTag, count, kUpdateViewAnglesScan);
        return nullptr;
    }
    return found;
}

// A hand's aim ray, or where it last pointed for a moment after it lost tracking, else the head.
xr_math::IdAngles handAngles(State& s, const xr_math::IdAngles& head, input::Hand which) {
    const auto hand = static_cast<std::size_t>(which);
    bool valid = false;
    Pose aim;
    {
        std::lock_guard lock(s.viewMutex);
        valid = s.poses.valid && s.poses.aimValid[hand];
        aim = s.poses.aim[hand];
    }
    if (valid) {
        s.lastHandAngles[hand] = xr_math::handAimAngles(aim.orientation);
        s.lastHandQpc[hand] = nowQpc();
        return s.lastHandAngles[hand];
    }
    if (s.lastHandQpc[hand] != 0 && secondsSince(s.lastHandQpc[hand]) < kHandHoldSeconds) {
        return s.lastHandAngles[hand];
    }
    return head;
}

xr_math::IdAngles handAngles(State& s, const xr_math::IdAngles& head) {
    return handAngles(s, head, weaponHand());
}

bool installFireHook(const GameImage& image) {
    const std::byte* site = findUnique(image, kTag, "fire info call", kFireSignature);
    if (!site) {
        return false;
    }
    const std::byte* callee = site + kFireCall + 5 + readI32(site + kFireCall + 1);
    const std::byte* expected = findUnique(image, kTag, "GetWeaponFireInfo", kGetWeaponFireInfoSignature);
    if (readI32(site + kFireAxisDisp) != kFireAxisFromRbp || !expected || callee != expected) {
        EVR_LOG("%s: FireWeapon's call does not match GetWeaponFireInfo and its fire axis at rbp+0x%X; shot "
                "hook off",
                kTag, static_cast<unsigned>(kFireAxisFromRbp));
        return false;
    }
    return hookAt(image, "fire", site + kFireHook, &onFire);
}

} // namespace

void updateForcedView(const std::byte* player, bool cutscene, bool cameraAnimation, bool wallClimb) {
    State& s = state();
    input::ForcedAngleSignals signals;
    signals.foreignSetViewAngles = s.foreignSetViewAngles.exchange(0, std::memory_order_relaxed) > 0;
    signals.cutscene = cutscene;
    signals.cameraAnimation = cameraAnimation;
    signals.wallClimb = wallClimb;
    if (isPlayerSafe(player)) {
        g_viewPlayer.store(player, std::memory_order_relaxed);
        safeRead(player + kPlayerInhibitFlags, signals.inhibitFlags);
    }
    // In gamepad mode the pad's wheel button is the game's: its bits tell the wheel (gamepad_mode.hpp).
    signals.weaponWheel = input::wheelSignal(game::contains(heldActions(), game::GameAction::WeaponWheel),
                                             gamepadView(), signals.inhibitFlags);
    const bool yield = s.gate.update(signals);
    const bool headAims = yield && input::aimsWithHead(s.gate.reason());
    // The weapon wheel: hand aim sends nothing, the viewmodel, the off hand, the shots and the head go on.
    const bool aimOnly = yield && input::yieldsAimOnly(s.gate.reason());
    g_headAims.store(headAims);
    g_aimOnly.store(aimOnly);
    g_gameSetsView.store(yield && input::gameSetsViewAngles(s.gate.reason()));
    s.yielding.store(yield && !aimOnly);
    noteClimbAim(headAims && settings().aim == input::AimSource::Hand);
    if (s.gate.reason() != s.lastReason) {
        if (s.gate.episodes() <= 50) {
            EVR_LOG("%s: forced view %s (%s; inhibit 0x%X): %s %s", kTag, yield ? "starts" : "ends",
                    input::forcedReasonName(s.gate.reason()), signals.inhibitFlags,
                    aimOnly    ? "hand aim"
                    : headAims ? "shots and viewmodel"
                               : "hand aim, shots and viewmodel",
                    !yield     ? "resume"
                    : aimOnly  ? "leaves the game alone; the viewmodel, the off hand and the head go on"
                    : headAims ? "leave the game alone; hand aim aims with the head"
                               : "leave the game alone");
        }
        s.lastReason = s.gate.reason();
    }
}

bool wheelView() {
    return gateLive() && g_aimOnly.load();
}

bool forcedView() {
    return gateLive() && state().yielding.load();
}

bool gameSetsView() {
    return gateLive() && g_gameSetsView.load();
}

ForeignViewWrites takeForeignViewWrites() {
    ForeignViewWrites w;
    w.writes = g_foreignWrites.exchange(0, std::memory_order_relaxed);
    w.turns = g_foreignTurns.exchange(0, std::memory_order_relaxed);
    w.largestTurnDegrees = g_foreignLargestTurn.exchange(0.0f, std::memory_order_relaxed);
    w.largestTurnCaller = g_foreignTurnCaller.exchange(0, std::memory_order_relaxed);
    return w;
}

const std::byte* syncEntity(const std::byte* player) {
    const std::byte* sync = nullptr;
    if (safeRead(player + kPlayerSavedSync, sync) && sync != nullptr) {
        return sync;
    }
    return safeRead(player + kPlayerSyncMaster, sync) ? sync : nullptr;
}

namespace {

// Whether the sync animation `player` (the idPlayer) is in is a kill (comfort::isKillSync); nullopt for none,
// another object, or while the forced-view gate is not live (neither the controllers nor gamepad mode). The
// kind is cached by the sync entity's address: a sync entity freed and another made at the same address while
// no frame saw it change would keep the old kind (not seen; a frame without a sync between two clears it).
std::optional<bool> syncKind(const std::byte* player) {
    if (!gateLive() || !isPlayerSafe(player)) {
        return std::nullopt;
    }
    const std::byte* sync = syncEntity(player);
    // The camera hook runs on any of the game's worker threads: the kind is read once per sync entity.
    std::lock_guard lock(g_syncMutex);
    if (sync != g_syncSeen) {
        g_syncSeen = sync;
        g_syncKill = false;
        if (sync) {
            const std::byte* def = nullptr;
            const std::string name =
                safeRead(sync + kEntityDef, def) && def ? itemDeclName(def) : std::string{};
            g_syncKill = comfort::isKillSync(name);
            if (g_loggedSyncs++ < kLoggedSyncs) {
                EVR_LOG("controllers: sync '%s' (%s)", name.c_str(), g_syncKill ? "a kill" : "not a kill");
            }
        }
    }
    return sync ? std::optional<bool>(g_syncKill) : std::nullopt;
}

} // namespace

bool syncKillActive(const std::byte* player) {
    return syncKind(player).value_or(false);
}

bool syncPickupActive(const std::byte* player) {
    const std::optional<bool> kill = syncKind(player);
    return kill.has_value() && !*kill;
}

std::optional<xr_math::IdAngles> aimAngles(const xr_math::IdAngles& head) {
    State& s = state();
    const input::ControllerSettings& cfg = settings();
    if (cfg.aim != input::AimSource::Hand || !s.attached.load(std::memory_order_acquire)) {
        return head;
    }
    if (g_aimOnly.load()) {
        return std::nullopt; // the weapon wheel is up: the game leaves the view alone
    }
    if (s.yielding.load()) {
        // On a climbable wall the view is the player's own and follows the head (climb_hook.cpp).
        if (g_headAims.load()) {
            return head;
        }
        return std::nullopt;
    }
    // A melee or equipment press may ask for the head or the off hand (action_aim.hpp). Read first, also
    // while swimming: it notes the target generation this frame writes, which a held-back press waits for.
    const input::ActionAimSource action = actionAimTarget(s);
    const bool swimming = swimFistsHeld();
    if (swimming != g_swimAims.exchange(swimming) && g_loggedSwims.fetch_add(1) < 20) {
        EVR_LOG("%s: %s", kTag,
                swimming ? "swimming: the view follows the head"
                         : "out of the water: the weapon hand aims again");
    }
    if (swimming) {
        return head;
    }
    switch (action) {
    case input::ActionAimSource::Head:
        return head;
    case input::ActionAimSource::OffHand:
        return handAngles(s, head,
                          weaponHand() == input::Hand::Right ? input::Hand::Left : input::Hand::Right);
    case input::ActionAimSource::Same:
        break;
    }
    return handAngles(s, head);
}

xr_math::IdAngles demonAimAngles(const xr_math::IdAngles& head) {
    State& s = state();
    if (input::demonAimSource(settings()) != input::AimSource::Hand ||
        !s.attached.load(std::memory_order_acquire)) {
        return head;
    }
    return handAngles(s, head);
}

bool installAimHooks(bool& fireInstalled) {
    fireInstalled = false;
    GameImage image;
    if (!locateGameImage(image, kTag)) {
        return false;
    }
    g_imageBase = image.base;
    bool forced = false;
    if (const std::byte* setView = findUnique(image, kTag, "SetViewAngles", kSetViewAnglesSignature)) {
        if (const std::byte* ret = findUpdateReturn(image, setView)) {
            g_updateViewAnglesReturn.store(ret);
            EVR_LOG("%s: the per-tick view update returns to RVA 0x%X", kTag, image.rva(ret));
            forced = hookAt(image, "forced view", setView, &onSetViewAngles);
        }
    }
    if (!forced) {
        EVR_LOG("%s: no forced-view hook; hand aim yields only to cutscenes and the view inhibit bits", kTag);
    }
    fireInstalled = installFireHook(image);
    return forced;
}

} // namespace evr::vkcore::controllers
