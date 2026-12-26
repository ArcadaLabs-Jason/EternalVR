#pragma once

// The check that NGX's own work passes through the layer untouched (T-033;
// docs/rig-findings/ngx-passthru.md), a test switch: ETERNALVR_TEST_NGX_PASSTHRU=1 (never set by the
// launcher; `fault` adds the planted fault). Off, the layer hands out its hooks and finds the next layer's
// functions exactly as before, and the scopes below cost one cached check per NGX call.
//
// On, for the game's device: every function the layer hooks is handed out through a follower that sits before
// all of its hooks (the top), and the hooks find the next layer's functions through followers after all of
// them (the bottom). A thread is inside NGX while one of the original NGX calls runs on it (a Scope around
// the game's Init and CreateFeature, the per-eye detour's evaluations and releases, eye R's create). Each
// call made inside NGX through a hooked function is judged when its hook returns (ngx_passthru_book.hpp):
// unchanged, rewritten, dropped, doubled or with its result changed, and any call the layer itself makes to
// the next layer inside NGX is counted as added. The callers' modules are counted inside NGX, and calls from
// NGX's own modules (nvngx_dlss.dll, _nvngx.dll) outside every scope are counted too: NGX work the scopes
// would miss. A summary line every 10 s, the first changes as they happen.

#include <vulkan/vulkan.h>

#include <atomic>

namespace evr::vkcore::ngx_passthru {

// The NGX calls a Scope is opened around.
enum class Call { Init, Create, TwinCreate, Evaluate, TwinEvaluate, Release, TwinRelease };
inline constexpr int kCalls = 7;

// The switch is on (read once).
bool enabled() noexcept;

// Inside NGX on this thread while one is open; nested ones count as the outermost's.
class Scope {
public:
    explicit Scope(Call call) noexcept;
    ~Scope();
    Scope(const Scope&) = delete;
    Scope& operator=(const Scope&) = delete;
    Scope(Scope&&) = delete;
    Scope& operator=(Scope&&) = delete;

private:
    bool on_ = false;
    bool gap_ = false; // the planted gap left this one out: it still writes the summary
};

// vkCreateDevice of the game's device: the lookup its hooks find the next layer's functions with. `next`
// itself with the switch off (or for a second device); the bottom followers' lookup with it on.
PFN_vkGetDeviceProcAddr onGameDevice(VkDevice device, PFN_vkGetDeviceProcAddr next);

// vkDestroyDevice of `device`: when it is the followed one, the game's next device is followed instead.
void onDeviceDestroyed(VkDevice device) noexcept;

// What vkGetDeviceProcAddr hands out for `name`, which the layer hooks with `hook`: the hook, or on the
// game's device with the switch on, the top follower in front of it.
PFN_vkVoidFunction handOut(VkDevice device, const char* name, PFN_vkVoidFunction hook);

// The next layer's own lookup, for what the layer hands out unhooked (never a bottom follower: such a call
// would count as the layer's own).
PFN_vkGetDeviceProcAddr unfollowed(PFN_vkGetDeviceProcAddr gdpa) noexcept;

// The game called its NGX evaluate (the per-eye detour's entry), for the count of evaluations NGX got.
void noteGameEvaluate() noexcept;

// With the switch on and the newer DLL's detours not in (the game's own DLL): detours of the game's NGX Init
// and CreateFeature that only open a Scope.
void installScopes();

// The planted fault: the UI layer's barrier hook widens the source stages of the barriers recorded inside
// NGX.
inline std::atomic<bool> g_faultPlanted{false};
VkPipelineStageFlags plantedSrcStages(VkPipelineStageFlags stages) noexcept;
inline VkPipelineStageFlags faultyBarrierStages(VkPipelineStageFlags stages) noexcept {
    return g_faultPlanted.load(std::memory_order_relaxed) ? plantedSrcStages(stages) : stages;
}

// For the followers (ngx_passthru_watch.cpp): inside NGX on this thread, and the tallies, by the index of the
// function in the followed list (under kMaxFollowed) and its name.
inline constexpr int kMaxFollowed = 64;
bool inside() noexcept;
void noteVerdict(int fn, int verdict, const char* name) noexcept;
void noteAdded(int fn, const char* name) noexcept;
void noteCaller(void* returnAddress, bool insideNgx, const char* name) noexcept;

} // namespace evr::vkcore::ngx_passthru
