#include "vkcore/screen_particle_hooks.hpp"

#include "features/comfort/screen_particles.hpp"
#include "vkcore/game_text.hpp"
#include "vkcore/log.hpp"
#include "vkcore/mid_hook.hpp"
#include "vkcore/mp_guard.hpp"

#include <windows.h>

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <mutex>
#include <optional>
#include <string>
#include <string_view>

namespace evr::vkcore {

namespace {

constexpr const char* kTag = "screen-particles";

// In the player view's screen particle update (RVA 0x1484D60), the loop over its live particles, from the
// entity's axis stores (RVA 0x1484FF4) to the loop's next slot: the axis and the two FOV scales stored into
// the render entity (rbx), the update call (+0x2C), the end-of-life test, the fade stored (+0x6E) and the
// update called again (+0x76), the slot cleared at its end, and the hide (+0x8E) for a particle the view
// leaves out.
constexpr const char* kLoopSignature = "44 0F 11 83 04 01 00 00 48 8B CB 44 0F 11 93 14 01 00 00 44 89 B3 24 "
                                       "01 00 00 F3 44 0F 11 A3 68 06 00 00 "
                                       "F3 44 0F 11 8B 6C 06 00 00 E8 ?? ?? ?? ?? 48 8B 17 48 85 D2 74 5A 48 "
                                       "8B 44 24 30 48 8B CB 48 3B C2 7D 37 "
                                       "48 2B 47 F8 0F 57 C9 48 2B 57 F8 0F 57 C0 41 0F 28 D3 F2 48 0F 2A C8 "
                                       "F2 48 0F 2A C2 F2 0F 5E C8 66 0F 5A "
                                       "C9 F3 0F 5C D1 F3 0F 11 93 80 04 00 00 E8 ?? ?? ?? ?? EB 16 44 88 7F "
                                       "08 4C 89 7F E0 4C 89 7F E8 EB 03 48 "
                                       "8B CB E8 ?? ?? ?? ?? 48 83 C7 30";
// The first hook: `movss [rbx+0x66C], xmm9` (the second scale), then the update call; resumed after the call.
constexpr std::size_t kFirstHook = 0x23;
constexpr std::size_t kFirstCall = 0x2C;
// The second: `movss [rbx+0x480], xmm2` (the fade), then the update call; resumed after the call.
constexpr std::size_t kSecondHook = 0x6E;
constexpr std::size_t kSecondCall = 0x76;
constexpr std::size_t kHideCall = 0x8E;
constexpr std::size_t kCallSize = 5;
// The hide (RVA 0x18DE920, a leaf: no unwind entry): the entity's hidden bit (+0xB0 bit 0, which the update
// clears) tested first, so a second call returns.
constexpr const char* kHideStart = "0F B6 81 B0 00 00 00 4C 8B C9 A8 01 75";

using HideFn = void (*)(void* entity);

std::once_flag g_once;
bool g_installed = false;
HideFn g_hide = nullptr;
comfort::ScreenParticles g_mode = comfort::ScreenParticles::Hidden;
std::uintptr_t g_firstResume = 0;
std::uintptr_t g_secondResume = 0;

struct Counters {
    std::atomic<std::uint64_t> hidden{0}; // updates replaced by the hide
    std::atomic<std::uint64_t> drawn{0};  // updates left to the game
    std::atomic<std::uint64_t> lastReport{0};
} g_counters;

void report() {
    const std::uint64_t now = GetTickCount64();
    std::uint64_t last = g_counters.lastReport.load(std::memory_order_relaxed);
    if (now - last < 10000 || !g_counters.lastReport.compare_exchange_strong(last, now)) {
        return;
    }
    const std::uint64_t hidden = g_counters.hidden.exchange(0);
    const std::uint64_t drawn = g_counters.drawn.exchange(0);
    if (hidden + drawn == 0) {
        return;
    }
    EVR_LOG("%s: since the last report: %llu screen particle update(s) replaced by the game's hide, %llu "
            "drawn as the game "
            "places them",
            kTag, static_cast<unsigned long long>(hidden), static_cast<unsigned long long>(drawn));
}

// Counted before the report, so the first update after a quiet spell is logged at once (a particle's life is
// shorter than the report's 10 s); the rest of its updates come in the next report.
void onUpdate(HookRegisters& r, std::uintptr_t resume) {
    auto* entity = reinterpret_cast<void*>(r.rbx);
    if (!entity || !comfort::hideScreenParticle(g_mode, mp_guard::allowsGameTouch())) {
        ++g_counters.drawn;
        report();
        return;
    }
    // Also on a particle's first frame, before any update: the update and the hide are mirrors over the same
    // fields (+0xB0, +0x140, +0xA8), and the update creates none of them (docs/rig-findings/gk-streaks.md,
    // section 4).
    g_hide(entity);
    r.resumeAt = resume;
    ++g_counters.hidden;
    report();
}

void onFirstUpdate(HookRegisters& r) {
    onUpdate(r, g_firstResume);
}

void onSecondUpdate(HookRegisters& r) {
    onUpdate(r, g_secondResume);
}

std::optional<std::string> envText(const wchar_t* name) {
    std::wstring value;
    if (!readEnv(name, value)) {
        return std::nullopt;
    }
    std::string text;
    for (const wchar_t c : value) {
        text.push_back(c < 0x80 ? static_cast<char>(c) : '?');
    }
    return text;
}

} // namespace

bool installScreenParticleHooks() {
    std::call_once(g_once, [] {
        const std::optional<std::string> text = envText(L"ETERNALVR_SCREEN_PARTICLES");
        bool known = true;
        g_mode = comfort::screenParticlesFrom(
            text ? std::optional<std::string_view>(*text) : std::optional<std::string_view>(), known);
        if (!known) {
            EVR_LOG("%s: ETERNALVR_SCREEN_PARTICLES='%s' is not hidden or game; hidden", kTag, text->c_str());
        }
        if (!mp_guard::allowsGameTouch()) {
            EVR_LOG("%s: the multiplayer guard is not armed; not installed", kTag);
            return;
        }
        GameImage image;
        if (!locateGameImage(image, kTag)) {
            return;
        }
        const std::byte* site = findUnique(image, kTag, "screen particle update loop", kLoopSignature);
        if (!site) {
            EVR_LOG("%s: not installed; the game's screen particles stay as it draws them", kTag);
            return;
        }
        const std::byte* update = branchTarget(image, site + kFirstCall);
        const std::byte* hide = branchTarget(image, site + kHideCall);
        if (!update || branchTarget(image, site + kSecondCall) != update || !hide || hide == update ||
            !matchesAt(image, hide, kHideStart)) {
            EVR_LOG("%s: the update and hide calls are not the ones known; not installed", kTag);
            return;
        }
        g_hide = reinterpret_cast<HideFn>(const_cast<std::byte*>(hide));
        g_firstResume = reinterpret_cast<std::uintptr_t>(site + kFirstCall + kCallSize);
        g_secondResume = reinterpret_cast<std::uintptr_t>(site + kSecondCall + kCallSize);
        std::string error;
        if (!installMidHookEdit(const_cast<std::byte*>(site + kFirstHook), &onFirstUpdate, error)) {
            EVR_LOG("%s: hook failed: %s; the game's screen particles stay as it draws them", kTag,
                    error.c_str());
            return;
        }
        // The first hook alone hides the particle each game frame; the second keeps the fade's update from
        // drawing it again at the particle's end.
        if (!installMidHookEdit(const_cast<std::byte*>(site + kSecondHook), &onSecondUpdate, error)) {
            EVR_LOG("%s: second hook failed: %s; a particle's last fade may show", kTag, error.c_str());
        }
        g_installed = true;
        const std::byte* function = functionStart(image, site);
        if (g_mode == comfort::ScreenParticles::Game) {
            EVR_LOG(
                "%s: screen particle update hooked at RVA 0x%X (function RVA 0x%X), counting only: "
                "ETERNALVR_SCREEN_PARTICLES=game draws them as the game places them (in front of its flat "
                "view)",
                kTag, image.rva(site + kFirstHook), function ? image.rva(function) : 0u);
            return;
        }
        EVR_LOG("%s: screen particle update hooked at RVA 0x%X (function RVA 0x%X): each particle hidden "
                "(RVA 0x%X) instead of updated (RVA 0x%X) in a head-tracked view; "
                "ETERNALVR_SCREEN_PARTICLES=game "
                "keeps them",
                kTag, image.rva(site + kFirstHook), function ? image.rva(function) : 0u, image.rva(hide),
                image.rva(update));
    });
    return g_installed;
}

} // namespace evr::vkcore
