#include "vkcore/ui_vulkan.hpp"

#include "features/depth/depth_layer.hpp"
#include "ui_layer/layout_tracker.hpp"
#include "ui_layer/motion_target.hpp"
#include "ui_layer/ui_settings.hpp"
#include "vkcore/hook_guard.hpp"
#include "vkcore/log.hpp"
#include "vkcore/mp_guard.hpp"
#include "vkcore/next_function.hpp"
#include "vkcore/ngx_passthru.hpp"
#include "vkcore/presenter_eyes.hpp"
#include "vkcore/shader_dump.hpp"
#include "vkcore/ui_vulkan_hold.hpp"
#include "vkcore/view_snapshot.hpp"
#include "vkcore/vrs_nv.hpp"

#include <array>
#include <atomic>
#include <cstring>
#include <mutex>
#include <shared_mutex>
#include <string>
#include <unordered_map>
#include <vector>

namespace evr::vkcore::ui_vulkan {

namespace {

using DispatchKey = void*;

template <typename Handle>
DispatchKey keyOf(Handle handle) {
    return *reinterpret_cast<void**>(handle);
}

template <typename Handle>
ui_layer::LayoutTracker::Handle handleValue(Handle handle) {
    return reinterpret_cast<ui_layer::LayoutTracker::Handle>(handle);
}

struct UiDevice {
    PFN_vkCreateImage createImage = nullptr;
    PFN_vkDestroyImage destroyImage = nullptr;
    PFN_vkCmdPipelineBarrier cmdPipelineBarrier = nullptr;
    PFN_vkBeginCommandBuffer beginCommandBuffer = nullptr;
    PFN_vkCmdExecuteCommands cmdExecuteCommands = nullptr;
    PFN_vkQueueSubmit queueSubmit = nullptr;
    bool isGame = false; // other devices (a runtime's own) pass straight through
};

// Allocated once and never destroyed (see layer_entry.cpp: no teardown at process exit).
std::shared_mutex& g_devicesMutex = *new std::shared_mutex;
auto& g_devices = *new std::unordered_map<DispatchKey, UiDevice>;
std::mutex& g_recordsMutex = *new std::mutex;
auto& g_records = *new std::unordered_map<VkImage, ui_layer::ImageRecord>;
ui_layer::LayoutTracker& g_tracker = *new ui_layer::LayoutTracker;
std::atomic<std::uint64_t> g_candidates{0};
std::atomic<std::uint64_t> g_motionCandidates{0};
std::atomic<std::uint64_t> g_depthCandidates{0};
std::atomic<std::uint64_t> g_recordSerial{0};
std::atomic<std::uint64_t> g_motionNotFollowed{0};
std::atomic<std::uint64_t> g_notFollowed{0};
std::atomic<std::uint64_t> g_watchChanges{0};
// The one image whose layout is followed: the GUI target the game uses now (set from the present hook).
std::atomic<ui_layer::LayoutTracker::Handle> g_watched{0};

// The hooks run inside the game's Vulkan calls, where an exception must not go (hook_guard.hpp): an image or
// a barrier that cannot be recorded is not followed, a submit whose copies cannot be planned goes as the game
// gave it (the copies given back), and a device whose record cannot be made turns the hooks off (they would
// find no next function for it).
HookGuard g_settingsGuard("the UI layer's settings");
HookGuard g_deviceGuard("the UI layer's device record");
HookGuard g_imageGuard("vkCreateImage (the UI layer's image record)");
HookGuard g_layoutGuard("the UI layer's layout tracking");
HookGuard g_submitGuard("vkQueueSubmit (the UI layer)");
std::atomic<bool> g_failed{false};

// The device's record (an entry of g_devices keeps its address until its device is destroyed); for a device
// without one (no memory for it), the next layer's functions, passed straight through, in a record per thread
// that is filled again on each such call (no hook asks for a second device while it uses the first). A
// function the layer cannot find either is null: the hook then does nothing (or reports no memory).
template <typename Handle>
const UiDevice& deviceOf(Handle handle) {
    {
        std::shared_lock lock(g_devicesMutex);
        const auto it = g_devices.find(keyOf(handle));
        if (it != g_devices.end()) {
            return it->second;
        }
    }
    thread_local UiDevice t_passThrough;
    UiDevice& d = t_passThrough;
    d = UiDevice{};
    d.createImage = nextFunction<PFN_vkCreateImage>(handle, "vkCreateImage");
    d.destroyImage = nextFunction<PFN_vkDestroyImage>(handle, "vkDestroyImage");
    d.cmdPipelineBarrier = nextFunction<PFN_vkCmdPipelineBarrier>(handle, "vkCmdPipelineBarrier");
    d.beginCommandBuffer = nextFunction<PFN_vkBeginCommandBuffer>(handle, "vkBeginCommandBuffer");
    d.cmdExecuteCommands = nextFunction<PFN_vkCmdExecuteCommands>(handle, "vkCmdExecuteCommands");
    d.queueSubmit = nextFunction<PFN_vkQueueSubmit>(handle, "vkQueueSubmit");
    return d;
}

bool readEnabled() {
    std::vector<std::string> warnings;
    const ui_layer::UiSettings s = ui_layer::readUiSettings(
        [](std::wstring_view name) -> std::optional<std::wstring> {
            std::wstring value;
            if (!readEnv(std::wstring(name).c_str(), value)) {
                return std::nullopt;
            }
            return value;
        },
        warnings);
    return s.enabled;
}

// The record of an image made with TRANSFER_SRC added.
void recordImage(VkImage image, const VkImageCreateInfo& info) {
    ui_layer::ImageRecord record;
    record.format = info.format;
    record.width = info.extent.width;
    record.height = info.extent.height;
    record.usage = info.usage;
    record.sharingMode = info.sharingMode;
    record.serial = ++g_recordSerial;
    if (info.sharingMode == VK_SHARING_MODE_CONCURRENT && info.pQueueFamilyIndices) {
        record.queueFamilies.assign(info.pQueueFamilyIndices,
                                    info.pQueueFamilyIndices + info.queueFamilyIndexCount);
    }
    std::lock_guard lock(g_recordsMutex);
    g_records[image] = record;
}

// ---- Hooks ---------------------------------------------------------------------------------------------

VKAPI_ATTR VkResult VKAPI_CALL CreateImage(VkDevice device,
                                           const VkImageCreateInfo* pCreateInfo,
                                           const VkAllocationCallbacks* pAllocator,
                                           VkImage* pImage) {
    const UiDevice& d = deviceOf(device);
    if (!d.createImage) {
        return VK_ERROR_OUT_OF_HOST_MEMORY;
    }
    ui_layer::ImageCreateDesc desc;
    desc.imageType = pCreateInfo->imageType;
    desc.format = pCreateInfo->format;
    desc.width = pCreateInfo->extent.width;
    desc.height = pCreateInfo->extent.height;
    desc.depth = pCreateInfo->extent.depth;
    desc.mipLevels = pCreateInfo->mipLevels;
    desc.arrayLayers = pCreateInfo->arrayLayers;
    desc.samples = pCreateInfo->samples;
    desc.usage = pCreateInfo->usage;
    const bool touch = d.isGame && mp_guard::allowsGameTouch();
    std::optional<std::uint32_t> usage = touch ? ui_layer::candidateUsage(desc) : std::nullopt;
    // The motion-vector capture: every image that could be a velocity target is prepared and followed.
    const bool motion = !usage && touch && motionCaptureRequested() && ui_layer::motionCandidateUsage(desc);
    if (motion) {
        usage = ui_layer::motionCandidateUsage(desc);
    }
    // The depth layer: every image that can be the game's scene depth gets a record, so the one the render
    // system names can be followed (presenter_depth.hpp). The image is made exactly as the game asks.
    if (!usage && touch && depthLayerRequested()) {
        depth::ImageDesc dd;
        dd.imageType = desc.imageType;
        dd.format = desc.format;
        dd.width = desc.width;
        dd.height = desc.height;
        dd.depth = desc.depth;
        dd.mipLevels = desc.mipLevels;
        dd.arrayLayers = desc.arrayLayers;
        dd.samples = desc.samples;
        dd.usage = desc.usage;
        if (depth::isCandidate(dd)) {
            const VkResult made = d.createImage(device, pCreateInfo, pAllocator, pImage);
            if (made == VK_SUCCESS && g_imageGuard.run([&] { recordImage(*pImage, *pCreateInfo); }) &&
                ++g_depthCandidates <= 8) {
                EVR_LOG("depth: image %p (%ux%u, format %d, usage 0x%X) recorded as a possible scene depth",
                        reinterpret_cast<void*>(*pImage), pCreateInfo->extent.width,
                        pCreateInfo->extent.height, pCreateInfo->format, pCreateInfo->usage);
            }
            return made;
        }
    }
    // Parallel Eye Rendering's eye copy reads each view's image (presenter_eyes.hpp).
    if (!usage && touch && eyeCopyRequested()) {
        usage = ui_layer::eyeCopyCandidateUsage(desc);
    }
    if (!usage) {
        return d.createImage(device, pCreateInfo, pAllocator, pImage);
    }
    VkImageCreateInfo info = *pCreateInfo;
    info.usage = *usage;
    const VkResult result = d.createImage(device, &info, pAllocator, pImage);
    if (result != VK_SUCCESS) {
        return result;
    }
    // The image is made: one whose record finds no memory is only not followed.
    if (!g_imageGuard.run([&] { recordImage(*pImage, info); })) {
        return result;
    }
    if (motion) {
        // Followed only once the capture finds it bound as velocity (follow()): the game makes many such
        // images.
        if (++g_motionCandidates <= 8) {
            EVR_LOG("motion: image %p (%ux%u, format %d, usage 0x%X) prepared for copying",
                    reinterpret_cast<void*>(*pImage), info.extent.width, info.extent.height, info.format,
                    info.usage);
        }
        return result;
    }
    const std::uint64_t n = ++g_candidates;
    if (n <= 8) {
        EVR_LOG("ui: image %p (%ux%u RGBA8 render target, sharing %s over %u famil%s) prepared for copying",
                reinterpret_cast<void*>(*pImage), info.extent.width, info.extent.height,
                info.sharingMode == VK_SHARING_MODE_CONCURRENT ? "concurrent" : "exclusive",
                info.queueFamilyIndexCount, info.queueFamilyIndexCount == 1 ? "y" : "ies");
    }
    return result;
}

VKAPI_ATTR void VKAPI_CALL DestroyImage(VkDevice device,
                                        VkImage image,
                                        const VkAllocationCallbacks* pAllocator) {
    const UiDevice& d = deviceOf(device);
    if (image != VK_NULL_HANDLE) {
        bool known = false;
        {
            std::lock_guard lock(g_recordsMutex);
            known = g_records.erase(image) != 0;
        }
        if (known) {
            g_tracker.removeCandidate(handleValue(image));
            auto expected = handleValue(image);
            g_watched.compare_exchange_strong(expected, 0);
            noteDestroyed(image); // the depth layer's source: its view goes (ui_vulkan_hold.cpp)
        }
    }
    if (d.destroyImage) {
        d.destroyImage(device, image, pAllocator);
    }
}

VKAPI_ATTR void VKAPI_CALL CmdPipelineBarrier(VkCommandBuffer commandBuffer,
                                              VkPipelineStageFlags srcStageMask,
                                              VkPipelineStageFlags dstStageMask,
                                              VkDependencyFlags dependencyFlags,
                                              std::uint32_t memoryBarrierCount,
                                              const VkMemoryBarrier* pMemoryBarriers,
                                              std::uint32_t bufferMemoryBarrierCount,
                                              const VkBufferMemoryBarrier* pBufferMemoryBarriers,
                                              std::uint32_t imageMemoryBarrierCount,
                                              const VkImageMemoryBarrier* pImageMemoryBarriers) {
    // The eye snapshots follow barriers with Parallel Eye Rendering only: Route S pays one cached check.
    const bool snapshots = view_snapshot::enabled();
    g_layoutGuard.run([&] { // the tracker's lists grow; the barrier itself goes on
        for (std::uint32_t i = 0; i < imageMemoryBarrierCount; ++i) {
            g_tracker.onBarrier(handleValue(commandBuffer), handleValue(pImageMemoryBarriers[i].image),
                                pImageMemoryBarriers[i].newLayout);
            if (snapshots) {
                view_snapshot::noteBarrier(commandBuffer, pImageMemoryBarriers[i]);
            }
        }
    });
    if (const auto next = deviceOf(commandBuffer).cmdPipelineBarrier) {
        // ETERNALVR_TEST_NGX_PASSTHRU=fault only: the planted fault widens NGX's barriers' source stages.
        next(commandBuffer, ngx_passthru::faultyBarrierStages(srcStageMask), dstStageMask, dependencyFlags,
             memoryBarrierCount, pMemoryBarriers, bufferMemoryBarrierCount, pBufferMemoryBarriers,
             imageMemoryBarrierCount, pImageMemoryBarriers);
    }
}

VKAPI_ATTR VkResult VKAPI_CALL BeginCommandBuffer(VkCommandBuffer commandBuffer,
                                                  const VkCommandBufferBeginInfo* pBeginInfo) {
    g_tracker.onBegin(handleValue(commandBuffer));
    if (view_snapshot::enabled()) {
        view_snapshot::noteBegin(commandBuffer);
    }
    const auto next = deviceOf(commandBuffer).beginCommandBuffer;
    return next ? next(commandBuffer, pBeginInfo) : VK_ERROR_OUT_OF_HOST_MEMORY;
}

VKAPI_ATTR void VKAPI_CALL CmdExecuteCommands(VkCommandBuffer commandBuffer,
                                              std::uint32_t commandBufferCount,
                                              const VkCommandBuffer* pCommandBuffers) {
    g_layoutGuard.run([&] {
        std::vector<ui_layer::LayoutTracker::Handle> secondaries(commandBufferCount);
        for (std::uint32_t i = 0; i < commandBufferCount; ++i) {
            secondaries[i] = handleValue(pCommandBuffers[i]);
        }
        g_tracker.onExecute(handleValue(commandBuffer), secondaries.data(), secondaries.size());
    });
    if (const auto next = deviceOf(commandBuffer).cmdExecuteCommands) {
        next(commandBuffer, commandBufferCount, pCommandBuffers);
    }
}

VKAPI_ATTR VkResult VKAPI_CALL QueueSubmit(VkQueue queue,
                                           std::uint32_t submitCount,
                                           const VkSubmitInfo* pSubmits,
                                           VkFence fence) {
    const UiDevice& d = deviceOf(queue);
    if (!d.queueSubmit) {
        return VK_ERROR_OUT_OF_HOST_MEMORY;
    }
    // With a frame's view 0 or view 1 screen pass in one of the batches, a batch after them copies its
    // image (view_snapshot.hpp). The copy's batches are planned before the one submit: a plan that throws
    // gives its copies back, and the game's batches go as they are.
    std::optional<view_snapshot::Append> copy;
    const std::array<VkPipelineStageFlags, 3> stages{
        VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT};
    std::vector<VkSubmitInfo> batches;
    std::vector<VkSemaphore> signals;
    std::vector<std::uint64_t> values;
    std::vector<VkTimelineSemaphoreSubmitInfo> kept;
    VkTimelineSemaphoreSubmitInfo timeline{VK_STRUCTURE_TYPE_TIMELINE_SEMAPHORE_SUBMIT_INFO};
    const bool planned = g_submitGuard.run([&] {
        copy = d.isGame && view_snapshot::enabled() ? view_snapshot::submitted(queue, submitCount, pSubmits)
                                                    : std::nullopt;
        if (!copy) {
            return;
        }
        batches.assign(pSubmits, pSubmits + submitCount);
        signals.assign(copy->signals.begin(), copy->signals.begin() + copy->signalCount);
        values.assign(copy->signalValues.begin(), copy->signalValues.begin() + copy->signalCount);
        // With an eye 0 copy the game's signals from `moveFrom` on go after it (view_snapshot.hpp): each such
        // batch keeps its waits and command buffers, and its timeline info (if any) its wait values.
        kept.resize(submitCount);
        for (std::uint32_t s = copy->moveFrom; s < submitCount; ++s) {
            const auto* own = static_cast<const VkTimelineSemaphoreSubmitInfo*>(batches[s].pNext);
            for (std::uint32_t i = 0; i < batches[s].signalSemaphoreCount; ++i) {
                signals.push_back(batches[s].pSignalSemaphores[i]);
                values.push_back(own && i < own->signalSemaphoreValueCount ? own->pSignalSemaphoreValues[i]
                                                                           : 0);
            }
            batches[s].signalSemaphoreCount = 0;
            batches[s].pSignalSemaphores = nullptr;
            if (own) {
                kept[s] = *own;
                kept[s].signalSemaphoreValueCount = 0;
                kept[s].pSignalSemaphoreValues = nullptr;
                batches[s].pNext = &kept[s];
            }
        }
        timeline.waitSemaphoreValueCount = copy->waitCount;
        timeline.pWaitSemaphoreValues = copy->waitValues.data();
        timeline.signalSemaphoreValueCount = static_cast<std::uint32_t>(values.size());
        timeline.pSignalSemaphoreValues = values.data();
        VkSubmitInfo& after = batches.emplace_back(VkSubmitInfo{VK_STRUCTURE_TYPE_SUBMIT_INFO, &timeline});
        after.waitSemaphoreCount = copy->waitCount;
        after.pWaitSemaphores = copy->waits.data();
        after.pWaitDstStageMask = stages.data();
        after.commandBufferCount = copy->cbCount;
        after.pCommandBuffers = copy->cbs.data();
        after.signalSemaphoreCount = static_cast<std::uint32_t>(signals.size());
        after.pSignalSemaphores = signals.data();
    });
    if (!planned && copy) {
        g_submitGuard.run([&] { view_snapshot::copiesSubmitted(*copy, false); });
        copy.reset();
    }
    // The depth layer's hold (holdQueues): the first submit on this queue after a depth read on another one
    // waits for that read's timeline value first, in a batch of its own ahead of the game's.
    VkTimelineSemaphoreSubmitInfo holdValue{VK_STRUCTURE_TYPE_TIMELINE_SEMAPHORE_SUBMIT_INFO};
    VkSubmitInfo hold{VK_STRUCTURE_TYPE_SUBMIT_INFO, &holdValue};
    const VkPipelineStageFlags holdStage = VK_PIPELINE_STAGE_ALL_COMMANDS_BIT;
    VkSemaphore holdSemaphore = VK_NULL_HANDLE;
    std::uint64_t holdWait = 0;
    if (d.isGame) {
        g_submitGuard.run([&] {
            if (const std::optional<HoldWait> w = holdFor(queue)) {
                holdSemaphore = w->timeline;
                holdWait = w->value;
            }
        });
    }
    if (holdSemaphore != VK_NULL_HANDLE) {
        holdValue.waitSemaphoreValueCount = 1;
        holdValue.pWaitSemaphoreValues = &holdWait;
        hold.waitSemaphoreCount = 1;
        hold.pWaitSemaphores = &holdSemaphore;
        hold.pWaitDstStageMask = &holdStage;
        const bool added = g_submitGuard.run([&] {
            if (!copy) {
                batches.assign(pSubmits, pSubmits + submitCount);
            }
            batches.insert(batches.begin(), hold);
        });
        if (added) {
            noteHoldAdded(queue, HoldWait{holdSemaphore, holdWait});
        } else if (!copy) {
            batches.clear(); // no memory for the batch: the submit goes as the game gave it
        }
    }
    VkResult result = VK_SUCCESS;
    if (holdSemaphore != VK_NULL_HANDLE && !batches.empty() && !copy) {
        result = d.queueSubmit(queue, static_cast<std::uint32_t>(batches.size()), batches.data(), fence);
    } else if (copy) {
        result = d.queueSubmit(queue, static_cast<std::uint32_t>(batches.size()), batches.data(), fence);
        g_submitGuard.run([&] { view_snapshot::copiesSubmitted(*copy, result == VK_SUCCESS); });
        copy.reset(); // the next copies may take their timeline values now
    } else {
        result = d.queueSubmit(queue, submitCount, pSubmits, fence);
    }
    if (result == VK_SUCCESS) {
        g_layoutGuard.run([&] {
            std::vector<ui_layer::LayoutTracker::Handle> cbs;
            for (std::uint32_t s = 0; s < submitCount; ++s) {
                for (std::uint32_t i = 0; i < pSubmits[s].commandBufferCount; ++i) {
                    cbs.push_back(handleValue(pSubmits[s].pCommandBuffers[i]));
                }
            }
            g_tracker.onSubmit(handleValue(queue), cbs.data(), cbs.size());
        });
    }
    return result;
}

} // namespace

bool enabled() {
    static const bool on = [] {
        bool value = false; // off when the settings cannot be read
        g_settingsGuard.run([&] { value = readEnabled(); });
        return value;
    }();
    return on;
}

bool depthLayerRequested() {
    static const bool on = [] {
        bool value = false;
        g_settingsGuard.run([&] {
            std::wstring text;
            if (readEnv(L"ETERNALVR_DEPTH_LAYER", text)) {
                std::string narrow;
                for (const wchar_t c : text) {
                    narrow.push_back(c < 0x80 ? static_cast<char>(c) : '?');
                }
                value = depth::parseSwitch(narrow).value_or(false);
            }
        });
        return value;
    }();
    return on;
}

bool motionCaptureRequested() {
    static const bool on = [] {
        bool value = false;
        g_settingsGuard.run([&] {
            std::wstring text;
            value = readEnv(L"ETERNALVR_CAPTURE_MOTION", text) && !text.empty();
        });
        return value;
    }();
    return on;
}

void onDeviceCreated(VkDevice device, PFN_vkGetDeviceProcAddr nextGetDeviceProcAddr, bool isGame) {
    if (!enabled() || g_failed.load()) {
        return;
    }
    UiDevice d;
    d.isGame = isGame;
    d.createImage = reinterpret_cast<PFN_vkCreateImage>(nextGetDeviceProcAddr(device, "vkCreateImage"));
    d.destroyImage = reinterpret_cast<PFN_vkDestroyImage>(nextGetDeviceProcAddr(device, "vkDestroyImage"));
    d.cmdPipelineBarrier =
        reinterpret_cast<PFN_vkCmdPipelineBarrier>(nextGetDeviceProcAddr(device, "vkCmdPipelineBarrier"));
    // The shader dump hooks these two as well, and foveation vkBeginCommandBuffer: with them on, ours calls
    // the dump's, which calls foveation's, which calls the next.
    const auto chained = [&](const char* name) {
        const PFN_vkVoidFunction dump = shader_dump::findHook(name);
        const PFN_vkVoidFunction vrs = dump ? nullptr : vrs_nv::findHook(name);
        return dump ? dump : vrs ? vrs : nextGetDeviceProcAddr(device, name);
    };
    d.beginCommandBuffer = reinterpret_cast<PFN_vkBeginCommandBuffer>(chained("vkBeginCommandBuffer"));
    d.cmdExecuteCommands = reinterpret_cast<PFN_vkCmdExecuteCommands>(chained("vkCmdExecuteCommands"));
    d.queueSubmit = reinterpret_cast<PFN_vkQueueSubmit>(nextGetDeviceProcAddr(device, "vkQueueSubmit"));
    if (!d.createImage || !d.destroyImage || !d.cmdPipelineBarrier || !d.beginCommandBuffer ||
        !d.cmdExecuteCommands || !d.queueSubmit) {
        // Every hook needs its next function; a device without one would crash in them.
        EVR_LOG("ui: a device function is missing; this device is not changed or followed");
        d.isGame = false;
    }
    if (!g_deviceGuard.run([&] {
            std::unique_lock lock(g_devicesMutex);
            g_devices[keyOf(device)] = d;
        })) {
        g_failed.store(true, std::memory_order_release);
        EVR_LOG("ui: the UI layer's hooks are off from here (a device could not be recorded)");
        return;
    }
    if (d.isGame) {
        EVR_LOG("ui: UI layer on: images created like the GUI target get TRANSFER_SRC, their layouts are "
                "followed");
    }
}

void onDeviceDestroyed(VkDevice device) {
    std::unique_lock lock(g_devicesMutex);
    g_devices.erase(keyOf(device));
}

PFN_vkVoidFunction findHook(const char* name) {
    if (!enabled() || g_failed.load(std::memory_order_acquire)) {
        return nullptr;
    }
#define EVR_UI_HOOK(fn)                                                                                      \
    if (std::strcmp(name, "vk" #fn) == 0) {                                                                  \
        return reinterpret_cast<PFN_vkVoidFunction>(&(fn));                                                  \
    }
    EVR_UI_HOOK(CreateImage)
    EVR_UI_HOOK(DestroyImage)
    EVR_UI_HOOK(CmdPipelineBarrier)
    EVR_UI_HOOK(BeginCommandBuffer)
    EVR_UI_HOOK(CmdExecuteCommands)
    EVR_UI_HOOK(QueueSubmit)
#undef EVR_UI_HOOK
    // vkQueueSubmit2 is not hooked: its submits would pass the depth layer's queue hold and the layout
    // tracking.
    if (depthLayerRequested() &&
        (std::strcmp(name, "vkQueueSubmit2") == 0 || std::strcmp(name, "vkQueueSubmit2KHR") == 0)) {
        static std::atomic<bool> logged{false};
        if (!logged.exchange(true)) {
            EVR_LOG("depth: the game asked for %s, which the layer does not hook: submits through it are not "
                    "held "
                    "for the depth layer's reads",
                    name);
        }
    }
    return nullptr;
}

std::optional<ui_layer::ImageRecord> recordOf(VkImage image) {
    std::lock_guard lock(g_recordsMutex);
    const auto it = g_records.find(image);
    if (it == g_records.end()) {
        return std::nullopt;
    }
    return it->second;
}

void watch(VkImage image) {
    const auto value = handleValue(image);
    if (g_watched.load() == value) {
        return;
    }
    const auto previous = g_watched.exchange(value);
    if (previous != 0) {
        g_tracker.removeCandidate(previous);
    }
    if (!g_tracker.addCandidate(value)) {
        ++g_notFollowed;
    }
    if (++g_watchChanges <= 8) {
        EVR_LOG("ui: GUI target is image %p; its layout is followed from here",
                reinterpret_cast<void*>(image));
    }
}

VkImage guiTarget() {
    return reinterpret_cast<VkImage>(g_watched.load(std::memory_order_relaxed));
}

bool follow(VkImage image) {
    const auto value = handleValue(image);
    if (g_tracker.isCandidate(value)) {
        return true;
    }
    if (!recordOf(image)) {
        return false;
    }
    if (!g_tracker.addCandidate(value)) {
        ++g_motionNotFollowed;
        return false;
    }
    return true;
}

std::optional<ImageState> stateOf(VkImage image) {
    const auto s = g_tracker.stateOf(handleValue(image));
    if (!s) {
        return std::nullopt;
    }
    return ImageState{static_cast<VkImageLayout>(s->layout), reinterpret_cast<VkQueue>(s->queue)};
}

Counters counters() {
    return Counters{g_candidates.load(),       g_notFollowed.load(),       g_watchChanges.load(),
                    g_motionCandidates.load(), g_motionNotFollowed.load(), g_depthCandidates.load()};
}

} // namespace evr::vkcore::ui_vulkan
