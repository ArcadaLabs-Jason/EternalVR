#include "vkcore/fsr_ngx_hooks.hpp"

#include "vkcore/fsr_ngx_params.hpp"
#include "vkcore/hook_guard.hpp"
#include "vkcore/log.hpp"
#include "vkcore/mid_hook.hpp"
#include "vkcore/mp_guard.hpp"

#include <windows.h>

#include <atomic>
#include <cstddef>
#include <string>
#include <unordered_set>

namespace evr::vkcore::fsr_ngx_hooks {

namespace {

constexpr const char* kTag = "fsr-ngx";

// Signature in DOOM Eternal's renderer device setup that checks the two DLSS availability flags
// before calling NVSDK_NGX_VULKAN_Init.
constexpr const char* kDlssGateSignature =
    "80 3D ?? ?? ?? ?? ?? 66 C7 05 ?? ?? ?? ?? ?? ?? 48 C7 05 ?? ?? ?? ?? ?? ?? ?? ?? "
    "0F 84 ?? ?? ?? ?? 80 3D ?? ?? ?? ?? ?? 0F 84 ?? ?? ?? ?? 48 8B";
constexpr std::size_t kGateSecondCmpOffset = 0x21;

std::byte* g_gateFlag1 = nullptr;
std::byte* g_gateFlag2 = nullptr;
std::atomic<int> g_gateHits{0};
HookGuard g_gateGuard("the DLSS gate mid hook (FSR)");

void onDlssGate(HookRegisters&) {
    if (!mp_guard::allowsGameTouch()) {
        return;
    }
    g_gateGuard.run([] {
        if (g_gateFlag1) {
            *g_gateFlag1 = static_cast<std::byte>(1);
        }
        if (g_gateFlag2) {
            *g_gateFlag2 = static_cast<std::byte>(1);
        }
        if (g_gateHits.fetch_add(1) == 0) {
            EVR_LOG("%s: DLSS availability gate unlocked for native FSR", kTag);
        }
    });
}

bool installGateHook(const GameImage& image) {
    const std::byte* site = findUnique(image, kTag, "DLSS availability gate", kDlssGateSignature);
    if (!site) {
        return false;
    }
    if (site[6] != std::byte{0} || site[kGateSecondCmpOffset + 6] != std::byte{0}) {
        EVR_LOG("%s: DLSS gate cmp immediate is not 0 as expected; skipping unlock", kTag);
        return false;
    }
    g_gateFlag1 = const_cast<std::byte*>(ripTarget(site + 2, site + 7));
    g_gateFlag2 =
        const_cast<std::byte*>(ripTarget(site + kGateSecondCmpOffset + 2, site + kGateSecondCmpOffset + 7));
    std::string error;
    if (!installMidHookEdit(const_cast<std::byte*>(site), &onDlssGate, error)) {
        EVR_LOG("%s: DLSS gate mid hook failed: %s", kTag, error.c_str());
        return false;
    }
    EVR_LOG("%s: DLSS gate mid hook at RVA 0x%X", kTag, image.rva(site));
    return true;
}

bool installExports(const GameImage& image, const Handlers& h) {
    HMODULE exe = GetModuleHandleW(nullptr);
    std::unordered_set<void*> hooked;
    auto hookExport = [&](const char* name, void* dest, bool required) -> bool {
        auto* target = reinterpret_cast<std::byte*>(GetProcAddress(exe, name));
        if (!target || !image.inText(target)) {
            if (required) {
                EVR_LOG("%s: missing game NGX export %s", kTag, name);
                return false;
            }
            return true;
        }
        if (!hooked.insert(target).second) {
            return true;
        }
        void* ignoredOrig = nullptr;
        std::string error;
        if (!installInlineHook(target, dest, &ignoredOrig, error)) {
            EVR_LOG("%s: hook on %s failed: %s", kTag, name, error.c_str());
            return !required;
        }
        return true;
    };

    struct Entry {
        const char* name;
        void* dest;
        bool required;
    };
    const Entry entries[] = {
        {"NVSDK_NGX_VULKAN_Init", h.init, true},
        {"NVSDK_NGX_VULKAN_Init_Ext", h.init, false},
        {"NVSDK_NGX_VULKAN_Init_ProjectID", h.init, false},
        {"NVSDK_NGX_VULKAN_Shutdown", h.shutdown, false},
        {"NVSDK_NGX_VULKAN_Shutdown1", h.shutdown, false},
        {"NVSDK_NGX_VULKAN_GetCapabilityParameters", h.getCapParams, true},
        {"NVSDK_NGX_VULKAN_GetParameters", h.getCapParams, false},
        {"NVSDK_NGX_VULKAN_AllocateParameters", h.allocParams, false},
        {"NVSDK_NGX_VULKAN_DestroyParameters", h.destroyParams, false},
        {"NVSDK_NGX_VULKAN_GetScratchBufferSize", h.scratchSize, false},
        {"NVSDK_NGX_VULKAN_RequiredExtensions", h.reqExts, false},
        {"NVSDK_NGX_VULKAN_CreateFeature", h.create, true},
        {"NVSDK_NGX_VULKAN_CreateFeature1", h.create1, false},
        {"NVSDK_NGX_VULKAN_EvaluateFeature_C", h.evaluate, true},
        {"NVSDK_NGX_VULKAN_EvaluateFeature", h.evaluate, false},
        {"NVSDK_NGX_VULKAN_ReleaseFeature", h.release, true},
    };
    bool coreOk = true;
    for (const Entry& e : entries) {
        coreOk = coreOk && hookExport(e.name, e.dest, e.required);
    }
    return coreOk && installNgxParameterHooks(image, hooked);
}

} // namespace

bool installAll(const GameImage& image, const Handlers& handlers) {
    return installGateHook(image) && installExports(image, handlers);
}

} // namespace evr::vkcore::fsr_ngx_hooks
