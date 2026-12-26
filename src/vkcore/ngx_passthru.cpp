// The NGX pass-through check (ngx_passthru.hpp): the switch, the scopes, the tallies and their log lines, the
// callers' modules, and the scope-only detours of the game's NGX Init and CreateFeature.

#include "vkcore/ngx_passthru.hpp"

#include "vkcore/game_text.hpp"
#include "vkcore/hook_guard.hpp"
#include "vkcore/log.hpp"
#include "vkcore/mid_hook.hpp"
#include "vkcore/ngx_passthru_book.hpp"

#include <windows.h>

#include <psapi.h>

#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <mutex>
#include <string>

namespace evr::vkcore::ngx_passthru {

namespace {

constexpr const char* kTag = "ngx-passthru";
constexpr std::uint64_t kSummaryEveryMs = 10000;
constexpr int kLoggedChanges = 16;
constexpr int kModules = 32;
constexpr int kNoModuleRegions = 16;
constexpr int kLoggedOutside = 4;
constexpr DWORD kStackFrames = 12;

const char* const kCallNames[kCalls] = {"Init",
                                        "CreateFeature",
                                        "CreateFeature (eye R's)",
                                        "Evaluate",
                                        "Evaluate (eye R's feature)",
                                        "ReleaseFeature",
                                        "ReleaseFeature (eye R's)"};

Mode readMode() noexcept {
    Mode mode = Mode::Off;
    try {
        std::wstring value; // can throw: then off
        mode = readEnv(L"ETERNALVR_TEST_NGX_PASSTHRU", value) ? parseMode(value) : Mode::Off;
        if (mode == Mode::Unscoped) {
            EVR_LOG(
                "%s: the planted gap is in (ETERNALVR_TEST_NGX_PASSTHRU=unscoped): NGX's evaluations open no "
                "scope",
                kTag);
        }
    } catch (...) {
        mode = Mode::Off;
    }
    g_faultPlanted.store(mode == Mode::Fault, std::memory_order_relaxed);
    return mode;
}

Mode mode() noexcept {
    static const Mode m = readMode();
    return m;
}

thread_local int t_inside = 0;
thread_local Call t_call = Call::Init;

struct Tally {
    std::array<std::atomic<std::uint64_t>, kMaxFollowed> calls{};
    std::array<std::atomic<const char*>, kMaxFollowed> names{};
    std::array<std::atomic<std::uint64_t>, kVerdicts> verdicts{};
    std::array<std::atomic<std::uint64_t>, kCalls> ngxCalls{};
    std::atomic<std::uint64_t> added{0};
    std::atomic<std::uint64_t> gameEvaluates{0};
    std::atomic<std::uint64_t> outside{0};
    std::atomic<const char*> firstOutside{nullptr};
    std::atomic<int> outsideLogged{0};
    std::atomic<std::uint64_t> unknownCallers{0};
    std::atomic<int> changesLogged{0};
    std::array<std::atomic<std::uint64_t>, kCalls> changesByCall{}; // changes and the layer's own calls
    std::atomic<std::uint64_t> lastSummaryMs{0};
} g_tally;

// The modules the hooked functions are called from (each learned at its first call, inside NGX or not, so a
// call from NGX's modules on a thread of their own is seen too), and which of them are NGX's own.
struct Module {
    std::uintptr_t base = 0;
    std::uintptr_t end = 0;
    bool ngx = false;
    bool loader = false; // vulkan-1.dll: a call through its export is the frame above's
    char name[48] = {};
    std::atomic<std::uint64_t> calls{0};
};
std::array<Module, kModules> g_modules;
std::atomic<int> g_moduleCount{0};
std::mutex g_moduleMutex;
std::atomic<bool> g_modulesFull{false};
// Return addresses in no module (code made at run time): their 64 KiB regions, so they are not looked up
// again.
std::array<std::atomic<std::uintptr_t>, kNoModuleRegions> g_noModule{};
std::atomic<int> g_noModuleCount{0};

bool inNoModuleRegion(std::uintptr_t address) noexcept {
    const std::uintptr_t region = address >> 16;
    const int n = g_noModuleCount.load(std::memory_order_acquire);
    for (int i = 0; i < n && i < kNoModuleRegions; ++i) {
        if (g_noModule[static_cast<std::size_t>(i)].load(std::memory_order_relaxed) == region) {
            return true;
        }
    }
    return false;
}

bool startsWith(const char* text, const char* prefix) noexcept {
    for (; *prefix; ++text, ++prefix) {
        if (*text != *prefix) {
            return false;
        }
    }
    return true;
}

// The module at `address`, added to the list (under g_moduleMutex): its slot, or -1.
int learnModule(std::uintptr_t address) {
    std::lock_guard lock(g_moduleMutex);
    const int n = g_moduleCount.load(std::memory_order_acquire);
    for (int i = 0; i < n; ++i) {
        const Module& m = g_modules[static_cast<std::size_t>(i)];
        if (address >= m.base && address < m.end) {
            return i;
        }
    }
    if (n >= kModules) {
        if (!g_modulesFull.exchange(true)) {
            EVR_LOG("%s: more than %d modules call the hooked functions: the rest are not told apart (a call "
                    "from "
                    "NGX's modules outside its calls among them is not counted)",
                    kTag, kModules);
        }
        return -1;
    }
    HMODULE module = nullptr;
    MODULEINFO info{};
    wchar_t path[MAX_PATH] = {};
    if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
                                GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                            reinterpret_cast<LPCWSTR>(address), &module) ||
        !module || !K32GetModuleInformation(GetCurrentProcess(), module, &info, sizeof(info)) ||
        GetModuleFileNameW(module, path, MAX_PATH) == 0) {
        const int r = g_noModuleCount.load(std::memory_order_relaxed);
        if (r < kNoModuleRegions) {
            g_noModule[static_cast<std::size_t>(r)].store(address >> 16, std::memory_order_relaxed);
            g_noModuleCount.store(r + 1, std::memory_order_release);
        }
        return -1;
    }
    Module& m = g_modules[static_cast<std::size_t>(n)];
    m.base = reinterpret_cast<std::uintptr_t>(info.lpBaseOfDll);
    m.end = m.base + info.SizeOfImage;
    const wchar_t* file = path;
    for (const wchar_t* p = path; *p; ++p) {
        if (*p == L'\\' || *p == L'/') {
            file = p + 1;
        }
    }
    std::size_t i = 0;
    for (; file[i] && i + 1 < sizeof(m.name); ++i) {
        const wchar_t c = file[i];
        m.name[i] = c < 0x80 ? static_cast<char>(c >= L'A' && c <= L'Z' ? c - L'A' + L'a' : c) : '?';
    }
    m.name[i] = '\0';
    m.ngx = startsWith(m.name, "nvngx") || startsWith(m.name, "_nvngx");
    m.loader = std::strcmp(m.name, "vulkan-1.dll") == 0;
    g_moduleCount.store(n + 1, std::memory_order_release);
    return n;
}

// The slot of the module at `address`: a known one, or one looked up now (once per module); -1 for none.
int findModule(std::uintptr_t address) noexcept {
    const int n = g_moduleCount.load(std::memory_order_acquire);
    for (int i = 0; i < n; ++i) {
        const Module& m = g_modules[static_cast<std::size_t>(i)];
        if (address >= m.base && address < m.end) {
            return i;
        }
    }
    if (g_modulesFull.load(std::memory_order_relaxed) || inNoModuleRegion(address)) {
        return -1;
    }
    try {
        return learnModule(address); // the lock can throw
    } catch (...) {
        return -1;
    }
}

// The return address one frame above `returnAddress` on this thread's stack, 0 when it is not found.
std::uintptr_t callerAbove(void* returnAddress) noexcept {
    void* frames[kStackFrames] = {};
    const USHORT n = RtlCaptureStackBackTrace(0, kStackFrames, frames, nullptr);
    for (USHORT k = 0; k + 1 < n; ++k) {
        if (frames[k] == returnAddress) {
            return reinterpret_cast<std::uintptr_t>(frames[k + 1]);
        }
    }
    return 0;
}

void logChange(const char* name, const char* what) noexcept {
    g_tally.changesByCall[static_cast<std::size_t>(t_call)].fetch_add(1, std::memory_order_relaxed);
    if (g_tally.changesLogged.fetch_add(1) < kLoggedChanges) {
        EVR_LOG("%s: CHANGED inside NGX's %s: %s %s", kTag, kCallNames[static_cast<std::size_t>(t_call)],
                name, what);
    }
}

std::string summary() {
    const auto load = [](const std::atomic<std::uint64_t>& v) {
        return static_cast<unsigned long long>(v.load(std::memory_order_relaxed));
    };
    std::uint64_t total = 0;
    for (const auto& v : g_tally.verdicts) {
        total += v.load(std::memory_order_relaxed);
    }
    const auto& c = g_tally.ngxCalls;
    char head[640];
    std::snprintf(
        head, sizeof(head),
        "%s: summary: %llu call(s) by NGX through the layer's hooks: %llu unchanged, %llu rewritten, %llu "
        "dropped, "
        "%llu doubled, %llu with the result changed; %llu call(s) the layer made itself inside NGX; NGX "
        "calls: "
        "Init %llu, CreateFeature %llu (eye R's %llu), Evaluate %llu of the game's %llu (eye R's feature "
        "%llu), "
        "ReleaseFeature %llu (eye R's %llu); calls from NGX's modules outside them: %llu%s%s; callers:",
        kTag, static_cast<unsigned long long>(total), load(g_tally.verdicts[0]), load(g_tally.verdicts[1]),
        load(g_tally.verdicts[2]), load(g_tally.verdicts[3]), load(g_tally.verdicts[4]), load(g_tally.added),
        load(c[static_cast<std::size_t>(Call::Init)]), load(c[static_cast<std::size_t>(Call::Create)]),
        load(c[static_cast<std::size_t>(Call::TwinCreate)]),
        load(c[static_cast<std::size_t>(Call::Evaluate)]) +
            load(c[static_cast<std::size_t>(Call::TwinEvaluate)]),
        load(g_tally.gameEvaluates), load(c[static_cast<std::size_t>(Call::TwinEvaluate)]),
        load(c[static_cast<std::size_t>(Call::Release)]),
        load(c[static_cast<std::size_t>(Call::TwinRelease)]), load(g_tally.outside),
        g_tally.firstOutside.load() ? ", first " : "",
        g_tally.firstOutside.load() ? g_tally.firstOutside.load() : "");
    std::string text = head;
    const int n = g_moduleCount.load(std::memory_order_acquire);
    char item[96];
    bool listed = false;
    for (int i = 0; i < n; ++i) {
        const Module& m = g_modules[static_cast<std::size_t>(i)];
        if (load(m.calls) == 0) {
            continue; // the loader's module, learned on the way to the frame above it
        }
        std::snprintf(item, sizeof(item), "%s %s %llu", listed ? "," : "", m.name, load(m.calls));
        text += item;
        listed = true;
    }
    if (const std::uint64_t unknown = g_tally.unknownCallers.load()) {
        std::snprintf(item, sizeof(item), "%s no module %llu", listed ? "," : "",
                      static_cast<unsigned long long>(unknown));
        text += item;
    }
    text += "; by function:";
    bool first = true;
    for (std::size_t i = 0; i < g_tally.calls.size(); ++i) {
        const std::uint64_t calls = g_tally.calls[i].load(std::memory_order_relaxed);
        if (calls == 0) {
            continue;
        }
        std::snprintf(item, sizeof(item), "%s %s %llu", first ? "" : ",", g_tally.names[i].load(),
                      static_cast<unsigned long long>(calls));
        text += item;
        first = false;
    }
    if (first) {
        text += " none";
    }
    // Only when there are any: where the changes came (the planted fault's in each kind of call).
    std::string changes;
    for (std::size_t i = 0; i < g_tally.changesByCall.size(); ++i) {
        if (const std::uint64_t changed = g_tally.changesByCall[i].load(std::memory_order_relaxed)) {
            std::snprintf(item, sizeof(item), "%s %s %llu", changes.empty() ? "" : ",", kCallNames[i],
                          static_cast<unsigned long long>(changed));
            changes += item;
        }
    }
    if (!changes.empty()) {
        text += "; changes by NGX call:" + changes;
    }
    return text;
}

// Every 10 s, from the end of an outermost scope.
void maybeSummary() {
    const std::uint64_t now = GetTickCount64();
    std::uint64_t last = g_tally.lastSummaryMs.load(std::memory_order_relaxed);
    if (last != 0 && now - last < kSummaryEveryMs) {
        return;
    }
    if (!g_tally.lastSummaryMs.compare_exchange_strong(last, now)) {
        return;
    }
    const std::string text = summary();
    EVR_LOG("%s", text.c_str());
}

HookGuard g_summaryGuard("the NGX pass-through check's summary");

// The scope-only detours (the game's own DLSS DLL: the newer DLL's detours are not in).
using InitFn = int (*)(unsigned long long, const wchar_t*, void*, void*, void*, const void*, int);
using CreateFn = int (*)(void*, int, void*, void**);
InitFn g_init = nullptr;
CreateFn g_create = nullptr;

int initScoped(unsigned long long appId,
               const wchar_t* dataPath,
               void* instance,
               void* physicalDevice,
               void* device,
               const void* info,
               int version) {
    const Scope scope(Call::Init);
    return g_init(appId, dataPath, instance, physicalDevice, device, info, version);
}

int createScoped(void* commandBuffer, int feature, void* parameters, void** handle) {
    const Scope scope(Call::Create);
    return g_create(commandBuffer, feature, parameters, handle);
}

bool scopeExport(const GameImage& image, const char* name, void* detour, void** original) {
    auto* p = reinterpret_cast<std::byte*>(GetProcAddress(GetModuleHandleW(nullptr), name));
    std::string error;
    if (!p || !image.inText(p) || !installInlineHook(p, detour, original, error)) {
        EVR_LOG("%s: no scope around the game's %s (%s): NGX's calls in it count as the layer's own", kTag,
                name, p ? error.c_str() : "no export");
        return false;
    }
    return true;
}

// The planted gap (`unscoped`): the evaluations open no scope.
bool opens(Call call) noexcept {
    const Mode m = mode();
    return m != Mode::Off && (m != Mode::Unscoped || (call != Call::Evaluate && call != Call::TwinEvaluate));
}

} // namespace

bool enabled() noexcept {
    return mode() != Mode::Off;
}

Scope::Scope(Call call) noexcept : on_(opens(call)), gap_(!on_ && enabled()) {
    if (on_ && t_inside++ == 0) {
        t_call = call;
        g_tally.ngxCalls[static_cast<std::size_t>(call)].fetch_add(1, std::memory_order_relaxed);
    }
}

Scope::~Scope() {
    if (on_) {
        --t_inside;
    }
    if ((on_ || gap_) && t_inside == 0) {
        g_summaryGuard.run([] { maybeSummary(); }); // its text allocates: without memory, no line
    }
}

bool inside() noexcept {
    return t_inside > 0;
}

void noteVerdict(int fn, int verdict, const char* name) noexcept {
    if (fn < 0 || fn >= kMaxFollowed || verdict < 0 || verdict >= kVerdicts) {
        return;
    }
    g_tally.calls[static_cast<std::size_t>(fn)].fetch_add(1, std::memory_order_relaxed);
    g_tally.names[static_cast<std::size_t>(fn)].store(name, std::memory_order_relaxed);
    g_tally.verdicts[static_cast<std::size_t>(verdict)].fetch_add(1, std::memory_order_relaxed);
    if (verdict != static_cast<int>(Verdict::Unchanged)) {
        logChange(name, verdictName(static_cast<Verdict>(verdict)));
    }
}

void noteAdded(int fn, const char* name) noexcept {
    (void)fn;
    g_tally.added.fetch_add(1, std::memory_order_relaxed);
    logChange(name, "called by the layer itself");
}

void noteCaller(void* returnAddress, bool insideNgx, const char* name) noexcept {
    std::uintptr_t address = reinterpret_cast<std::uintptr_t>(returnAddress);
    int i = findModule(address);
    if (i >= 0 && g_modules[static_cast<std::size_t>(i)].loader) {
        // Through the loader's own export (vulkan-1.dll): the caller is the frame above it.
        if (const std::uintptr_t above = callerAbove(returnAddress)) {
            address = above;
            i = findModule(address);
        }
    }
    if (i < 0) {
        if (insideNgx) {
            g_tally.unknownCallers.fetch_add(1, std::memory_order_relaxed);
        }
        return;
    }
    Module& m = g_modules[static_cast<std::size_t>(i)];
    if (insideNgx) {
        m.calls.fetch_add(1, std::memory_order_relaxed);
    } else if (m.ngx) {
        g_tally.outside.fetch_add(1, std::memory_order_relaxed);
        const char* none = nullptr;
        g_tally.firstOutside.compare_exchange_strong(none, name);
        if (g_tally.outsideLogged.fetch_add(1, std::memory_order_relaxed) < kLoggedOutside) {
            EVR_LOG("%s: OUTSIDE NGX's calls: %s from %s on thread %lu", kTag, name, m.name,
                    GetCurrentThreadId());
        }
    }
}

void noteGameEvaluate() noexcept {
    if (enabled()) {
        g_tally.gameEvaluates.fetch_add(1, std::memory_order_relaxed);
    }
}

VkPipelineStageFlags plantedSrcStages(VkPipelineStageFlags stages) noexcept {
    // All commands, and the top of the pipe besides: a wider, valid mask, different even from all commands
    // alone.
    return inside() ? stages | VK_PIPELINE_STAGE_ALL_COMMANDS_BIT | VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT
                    : stages;
}

void installScopes() {
    if (!enabled()) {
        return;
    }
    GameImage image;
    if (!locateGameImage(image, kTag)) {
        EVR_LOG("%s: the game module cannot be read: no scope around NGX's Init and CreateFeature", kTag);
        return;
    }
    const bool init = scopeExport(image, "NVSDK_NGX_VULKAN_Init", reinterpret_cast<void*>(&initScoped),
                                  reinterpret_cast<void**>(&g_init));
    const bool create =
        scopeExport(image, "NVSDK_NGX_VULKAN_CreateFeature", reinterpret_cast<void*>(&createScoped),
                    reinterpret_cast<void**>(&g_create));
    EVR_LOG("%s: the game's own DLSS DLL: scopes around NGX's Init (%s) and CreateFeature (%s)", kTag,
            init ? "in" : "not in", create ? "in" : "not in");
}

} // namespace evr::vkcore::ngx_passthru
