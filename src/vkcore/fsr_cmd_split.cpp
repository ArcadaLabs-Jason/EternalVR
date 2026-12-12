#include "vkcore/fsr_cmd_split.hpp"

#include "vkcore/fsr_cmd_split_internal.hpp"
#include "vkcore/fsr_ngx.hpp"
#include "vkcore/log.hpp"

#include <algorithm>
#include <array>
#include <atomic>
#include <cstddef>
#include <cstring>
#include <iterator>
#include <mutex>
#include <unordered_map>
#include <utility>
#include <vector>

namespace evr::vkcore::fsr_cmd_split {

namespace detail {
SplitDispatch g_next{};
}

using detail::g_next;

namespace {

constexpr const char* kTag = "fsr-split";
constexpr std::uint32_t kPostCbRing = 16;

using DispatchKey = void*;

template <typename Handle>
DispatchKey keyOf(Handle handle) {
    return *reinterpret_cast<void**>(handle);
}

struct PostCbSlot {
    VkCommandBuffer cb = VK_NULL_HANDLE;
    std::uint64_t doneVal = 0;
};

struct FamilyPool {
    VkCommandPool pool = VK_NULL_HANDLE;
    std::array<PostCbSlot, kPostCbRing> ring{};
    std::size_t next = 0;
};

struct SplitSegment {
    VkCommandBuffer preCb = VK_NULL_HANDLE;
    VkCommandBuffer postCb = VK_NULL_HANDLE;
    std::uint32_t queueFamily = 0;
    std::size_t postSlotIndex = 0;
    VkSemaphore sharedTimeline = VK_NULL_HANDLE;
    std::uint64_t prevSlotDoneVal = 0;
    FsrDx12DispatchParams job{};
    ExecuteDx12Fn executeDx12;
    MarkSlotDoneFn markSlotDone;
};

struct CbRecord {
    VkCommandPool pool = VK_NULL_HANDLE;
    std::uint32_t queueFamily = UINT32_MAX;
    bool primary = true;
    VkCommandBuffer activeCb = VK_NULL_HANDLE;
    std::vector<SplitSegment> segments;
};

std::atomic<bool> g_on{false};
std::atomic<std::size_t> g_activeSplitCount{0};
std::atomic<std::size_t> g_pendingSubmitCount{0};
std::uint64_t g_nextTimelineValue = 1;
CompletedValFn g_completedFn;

std::mutex g_submitMutex;
std::mutex g_mutex;
std::array<std::uint64_t, kFsrDx12InteropSlots> g_slotLastDone{};
std::unordered_map<VkCommandPool, std::uint32_t> g_poolFamilies;
std::unordered_map<VkCommandBuffer, CbRecord> g_cbs;
std::unordered_map<std::uint32_t, FamilyPool> g_ownPools;

void updateAtomicCountsLocked() {
    std::size_t active = 0;
    std::size_t pending = 0;
    for (const auto& [cb, rec] : g_cbs) {
        if (rec.activeCb != VK_NULL_HANDLE && rec.activeCb != cb) {
            ++active;
        }
        if (!rec.segments.empty()) {
            ++pending;
        }
    }
    g_activeSplitCount.store(active, std::memory_order_release);
    g_pendingSubmitCount.store(pending, std::memory_order_release);
}

bool acquirePostCbLocked(std::uint32_t family, VkCommandBuffer& outCb, std::size_t& outSlotIdx) {
    FamilyPool& fp = g_ownPools[family];
    if (!fp.pool) {
        VkCommandPoolCreateInfo ci{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
        ci.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
        ci.queueFamilyIndex = family;
        if (g_next.createCommandPool(g_next.device, &ci, nullptr, &fp.pool) != VK_SUCCESS) {
            return false;
        }
        std::array<VkCommandBuffer, kPostCbRing> cbs{};
        VkCommandBufferAllocateInfo ai{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
        ai.commandPool = fp.pool;
        ai.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
        ai.commandBufferCount = kPostCbRing;
        if (g_next.allocateCommandBuffers(g_next.device, &ai, cbs.data()) != VK_SUCCESS) {
            g_next.destroyCommandPool(g_next.device, fp.pool, nullptr);
            fp.pool = VK_NULL_HANDLE;
            return false;
        }
        for (std::uint32_t i = 0; i < kPostCbRing; ++i) {
            g_next.setLoaderData(g_next.device, cbs[i]);
            fp.ring[i].cb = cbs[i];
            fp.ring[i].doneVal = 0;
        }
    }
    const std::uint64_t completed = g_completedFn ? g_completedFn() : UINT64_MAX;
    for (std::size_t i = 0; i < kPostCbRing; ++i) {
        const std::size_t idx = (fp.next + i) % kPostCbRing;
        if (fp.ring[idx].doneVal == 0 || fp.ring[idx].doneVal <= completed) {
            fp.next = (idx + 1) % kPostCbRing;
            outCb = fp.ring[idx].cb;
            outSlotIdx = idx;
            return true;
        }
    }
    outSlotIdx = fp.next;
    fp.next = (fp.next + 1) % kPostCbRing;
    outCb = fp.ring[outSlotIdx].cb;
    return true;
}

VKAPI_ATTR VkResult VKAPI_CALL CreateCommandPool(VkDevice device,
                                                 const VkCommandPoolCreateInfo* info,
                                                 const VkAllocationCallbacks* alloc,
                                                 VkCommandPool* pool) {
    const VkResult r = g_next.createCommandPool(device, info, alloc, pool);
    if (r == VK_SUCCESS && pool && *pool && info) {
        std::lock_guard lock(g_mutex);
        g_poolFamilies[*pool] = info->queueFamilyIndex;
    }
    return r;
}

VKAPI_ATTR void VKAPI_CALL DestroyCommandPool(VkDevice device,
                                              VkCommandPool pool,
                                              const VkAllocationCallbacks* alloc) {
    {
        std::lock_guard lock(g_mutex);
        g_poolFamilies.erase(pool);
        for (auto it = g_cbs.begin(); it != g_cbs.end();) {
            it = (it->second.pool == pool) ? g_cbs.erase(it) : std::next(it);
        }
        updateAtomicCountsLocked();
    }
    g_next.destroyCommandPool(device, pool, alloc);
}

VKAPI_ATTR VkResult VKAPI_CALL ResetCommandPool(VkDevice device,
                                                VkCommandPool pool,
                                                VkCommandPoolResetFlags flags) {
    {
        std::lock_guard lock(g_mutex);
        for (auto& [cb, rec] : g_cbs) {
            if (rec.pool == pool) {
                rec.activeCb = cb;
                rec.segments.clear();
            }
        }
        updateAtomicCountsLocked();
    }
    return g_next.resetCommandPool(device, pool, flags);
}

VKAPI_ATTR VkResult VKAPI_CALL AllocateCommandBuffers(VkDevice device,
                                                      const VkCommandBufferAllocateInfo* info,
                                                      VkCommandBuffer* cbs) {
    const VkResult r = g_next.allocateCommandBuffers(device, info, cbs);
    if (r == VK_SUCCESS && info && cbs) {
        std::lock_guard lock(g_mutex);
        const auto fit = g_poolFamilies.find(info->commandPool);
        const std::uint32_t family = fit != g_poolFamilies.end() ? fit->second : UINT32_MAX;
        for (std::uint32_t i = 0; i < info->commandBufferCount; ++i) {
            CbRecord& rec = g_cbs[cbs[i]];
            rec.pool = info->commandPool;
            rec.queueFamily = family;
            rec.primary = (info->level == VK_COMMAND_BUFFER_LEVEL_PRIMARY);
            rec.activeCb = cbs[i];
            rec.segments.clear();
        }
        updateAtomicCountsLocked();
    }
    return r;
}

VKAPI_ATTR void VKAPI_CALL FreeCommandBuffers(VkDevice device,
                                              VkCommandPool pool,
                                              std::uint32_t count,
                                              const VkCommandBuffer* cbs) {
    if (cbs) {
        std::lock_guard lock(g_mutex);
        for (std::uint32_t i = 0; i < count; ++i) {
            g_cbs.erase(cbs[i]);
        }
        updateAtomicCountsLocked();
    }
    g_next.freeCommandBuffers(device, pool, count, cbs);
}

VKAPI_ATTR VkResult VKAPI_CALL BeginCommandBuffer(VkCommandBuffer cb, const VkCommandBufferBeginInfo* info) {
    {
        std::lock_guard lock(g_mutex);
        auto& rec = g_cbs[cb];
        rec.activeCb = cb;
        rec.segments.clear();
        updateAtomicCountsLocked();
    }
    return g_next.beginCommandBuffer(cb, info);
}

VKAPI_ATTR VkResult VKAPI_CALL EndCommandBuffer(VkCommandBuffer origCb) {
    VkCommandBuffer target = origCb;
    {
        std::lock_guard lock(g_mutex);
        const auto it = g_cbs.find(origCb);
        if (it != g_cbs.end() && it->second.activeCb != VK_NULL_HANDLE) {
            target = it->second.activeCb;
            it->second.activeCb = origCb;
            updateAtomicCountsLocked();
        }
    }
    return g_next.endCommandBuffer(target);
}

VKAPI_ATTR VkResult VKAPI_CALL ResetCommandBuffer(VkCommandBuffer cb, VkCommandBufferResetFlags flags) {
    {
        std::lock_guard lock(g_mutex);
        if (const auto it = g_cbs.find(cb); it != g_cbs.end()) {
            it->second.activeCb = cb;
            it->second.segments.clear();
            updateAtomicCountsLocked();
        }
    }
    return g_next.resetCommandBuffer(cb, flags);
}

VKAPI_ATTR VkResult VKAPI_CALL QueueSubmit(VkQueue queue,
                                           std::uint32_t count,
                                           const VkSubmitInfo* submits,
                                           VkFence fence) {
    if (count == 0 || !submits || g_pendingSubmitCount.load(std::memory_order_acquire) == 0) {
        return g_next.queueSubmit(queue, count, submits, fence);
    }

    struct PendingItem {
        const VkSubmitInfo* orig = nullptr;
        std::vector<SplitSegment> segments;
        bool hasSplit = false;
    };
    std::vector<PendingItem> items(count);
    bool anySplit = false;
    {
        std::lock_guard lock(g_mutex);
        for (std::uint32_t i = 0; i < count; ++i) {
            items[i].orig = &submits[i];
            for (std::uint32_t j = 0; j < submits[i].commandBufferCount; ++j) {
                const auto it = g_cbs.find(submits[i].pCommandBuffers[j]);
                if (it != g_cbs.end() && !it->second.segments.empty()) {
                    anySplit = true;
                    items[i].hasSplit = true;
                    for (const SplitSegment& seg : it->second.segments) {
                        items[i].segments.push_back(seg);
                    }
                    it->second.segments.clear();
                }
            }
        }
        if (anySplit) {
            updateAtomicCountsLocked();
        }
    }
    if (items.empty() || !anySplit)
        return g_next.queueSubmit(queue, count, submits, fence);
    std::lock_guard submitLock(g_submitMutex);

    const auto submitTimelineBatch =
        [&](const std::vector<VkSemaphore>& w, const std::vector<VkPipelineStageFlags>& ws,
            const std::vector<std::uint64_t>& wv, const std::vector<VkCommandBuffer>& cbs,
            const std::vector<VkSemaphore>& s, const std::vector<std::uint64_t>& sv, VkFence f) {
            VkTimelineSemaphoreSubmitInfo ts{VK_STRUCTURE_TYPE_TIMELINE_SEMAPHORE_SUBMIT_INFO};
            ts.waitSemaphoreValueCount = static_cast<std::uint32_t>(wv.size());
            ts.pWaitSemaphoreValues = wv.data();
            ts.signalSemaphoreValueCount = static_cast<std::uint32_t>(sv.size());
            ts.pSignalSemaphoreValues = sv.data();
            VkSubmitInfo sub{VK_STRUCTURE_TYPE_SUBMIT_INFO, &ts};
            sub.waitSemaphoreCount = static_cast<std::uint32_t>(w.size());
            sub.pWaitSemaphores = w.data();
            sub.pWaitDstStageMask = ws.data();
            sub.commandBufferCount = static_cast<std::uint32_t>(cbs.size());
            sub.pCommandBuffers = cbs.data();
            sub.signalSemaphoreCount = static_cast<std::uint32_t>(s.size());
            sub.pSignalSemaphores = s.data();
            return g_next.queueSubmit(queue, 1, &sub, f);
        };

    VkResult finalResult = VK_SUCCESS;
    for (std::uint32_t i = 0; i < count; ++i) {
        const VkSubmitInfo& orig = *items[i].orig;
        const bool isLastSubmit = (i + 1 == count);
        if (!items[i].hasSplit) {
            finalResult = g_next.queueSubmit(queue, 1, &orig, isLastSubmit ? fence : VK_NULL_HANDLE);
            if (finalResult != VK_SUCCESS)
                return finalResult;
            continue;
        }

        const VkTimelineSemaphoreSubmitInfo* origTs = nullptr;
        for (auto* n = static_cast<const VkBaseInStructure*>(orig.pNext); n && !origTs; n = n->pNext) {
            if (n->sType == VK_STRUCTURE_TYPE_TIMELINE_SEMAPHORE_SUBMIT_INFO)
                origTs = reinterpret_cast<const VkTimelineSemaphoreSubmitInfo*>(n);
        }
        std::vector<VkSemaphore> waits;
        std::vector<VkPipelineStageFlags> waitStages;
        std::vector<std::uint64_t> waitVals;
        if (orig.waitSemaphoreCount > 0) {
            waits.assign(orig.pWaitSemaphores, orig.pWaitSemaphores + orig.waitSemaphoreCount);
            waitStages.assign(orig.pWaitDstStageMask, orig.pWaitDstStageMask + orig.waitSemaphoreCount);
            for (std::uint32_t w = 0; w < orig.waitSemaphoreCount; ++w) {
                waitVals.push_back(
                    (origTs && w < origTs->waitSemaphoreValueCount) ? origTs->pWaitSemaphoreValues[w] : 0);
            }
        }

        std::vector<VkCommandBuffer> batchCbs;
        const std::vector<SplitSegment>& segs = items[i].segments;
        std::size_t segCursor = 0;
        std::uint64_t lastVPost = 0;
        VkSemaphore lastTimeline = segs.back().sharedTimeline;
        bool hasPendingPost = false;
        for (std::uint32_t j = 0; j < orig.commandBufferCount; ++j) {
            const VkCommandBuffer origCb = orig.pCommandBuffers[j];
            if (segCursor < segs.size() && segs[segCursor].preCb == origCb) {
                if (hasPendingPost) {
                    finalResult = submitTimelineBatch(waits, waitStages, waitVals, batchCbs, {lastTimeline},
                                                      {lastVPost}, VK_NULL_HANDLE);
                    if (finalResult != VK_SUCCESS)
                        return finalResult;
                    waits = {lastTimeline};
                    waitStages = {VK_PIPELINE_STAGE_ALL_COMMANDS_BIT};
                    waitVals = {lastVPost};
                    batchCbs.clear();
                    hasPendingPost = false;
                }
                while (segCursor < segs.size()) {
                    const SplitSegment& seg = segs[segCursor];
                    const bool chainedHere =
                        (!batchCbs.empty() && batchCbs.back() == seg.preCb) || seg.preCb == origCb;
                    if (!chainedHere)
                        break;
                    if (batchCbs.empty() || batchCbs.back() != seg.preCb)
                        batchCbs.push_back(seg.preCb);
                    const std::uint64_t completed = g_completedFn ? g_completedFn() : UINT64_MAX;
                    std::uint64_t vPre = 0, vDx12 = 0, vPost = 0, needVal = seg.prevSlotDoneVal;
                    {
                        std::lock_guard lock(g_mutex);
                        if (seg.job.slotIndex < kFsrDx12InteropSlots) {
                            needVal = std::max(needVal, g_slotLastDone[seg.job.slotIndex]);
                        }
                        vPre = g_nextTimelineValue++;
                        vDx12 = g_nextTimelineValue++;
                        vPost = g_nextTimelineValue++;
                        if (seg.job.slotIndex < kFsrDx12InteropSlots) {
                            g_slotLastDone[seg.job.slotIndex] = vPost;
                        }
                    }
                    lastVPost = vPost;
                    lastTimeline = seg.sharedTimeline;
                    if (needVal > 0 && completed < needVal) {
                        auto wit = std::find(waits.begin(), waits.end(), seg.sharedTimeline);
                        if (wit == waits.end()) {
                            waits.push_back(seg.sharedTimeline);
                            waitStages.push_back(VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT);
                            waitVals.push_back(needVal);
                        } else {
                            const auto idx = static_cast<std::size_t>(wit - waits.begin());
                            waitVals[idx] = std::max(waitVals[idx], needVal);
                        }
                    }

                    finalResult = submitTimelineBatch(waits, waitStages, waitVals, batchCbs,
                                                      {seg.sharedTimeline}, {vPre}, VK_NULL_HANDLE);
                    if (finalResult != VK_SUCCESS)
                        return finalResult;

                    FsrDx12DispatchParams job = seg.job;
                    job.waitFenceValue = vPre;
                    job.signalFenceValue = vDx12;
                    if (seg.executeDx12)
                        seg.executeDx12(job);

                    waits = {seg.sharedTimeline};
                    waitStages = {VK_PIPELINE_STAGE_ALL_COMMANDS_BIT};
                    waitVals = {vDx12};
                    batchCbs = {seg.postCb};
                    hasPendingPost = true;

                    {
                        std::lock_guard lock(g_mutex);
                        auto pit = g_ownPools.find(seg.queueFamily);
                        if (pit != g_ownPools.end() && seg.postSlotIndex < kPostCbRing) {
                            pit->second.ring[seg.postSlotIndex].doneVal =
                                std::max(pit->second.ring[seg.postSlotIndex].doneVal, vPost);
                        }
                    }
                    if (seg.markSlotDone)
                        seg.markSlotDone(job.slotIndex, vPost);
                    ++segCursor;
                    if (segCursor >= segs.size() || segs[segCursor].preCb != seg.postCb)
                        break;
                }
            } else {
                batchCbs.push_back(origCb);
            }
        }

        std::vector<VkSemaphore> sigs;
        std::vector<std::uint64_t> sigVals;
        if (orig.signalSemaphoreCount > 0) {
            sigs.assign(orig.pSignalSemaphores, orig.pSignalSemaphores + orig.signalSemaphoreCount);
            for (std::uint32_t s = 0; s < orig.signalSemaphoreCount; ++s) {
                sigVals.push_back((origTs && s < origTs->signalSemaphoreValueCount)
                                      ? origTs->pSignalSemaphoreValues[s]
                                      : 0);
            }
        }
        sigs.push_back(lastTimeline);
        sigVals.push_back(lastVPost);
        finalResult = submitTimelineBatch(waits, waitStages, waitVals, batchCbs, sigs, sigVals,
                                          isLastSubmit ? fence : VK_NULL_HANDLE);
        if (finalResult != VK_SUCCESS)
            return finalResult;
    }
    return finalResult;
}

} // namespace

namespace detail {
VkCommandBuffer resolveCb(VkCommandBuffer origCb) {
    if (g_activeSplitCount.load(std::memory_order_acquire) == 0)
        return origCb;
    std::lock_guard lock(g_mutex);
    const auto it = g_cbs.find(origCb);
    return (it != g_cbs.end() && it->second.activeCb != VK_NULL_HANDLE) ? it->second.activeCb : origCb;
}
} // namespace detail

void onDeviceCreated(DeviceData& data, bool isGame, LayerHookFn nextHook) {
    if (!isGame || !fsrRequested() || g_on.load())
        return;
    const auto chain = [&](const char* name) -> PFN_vkVoidFunction {
        const PFN_vkVoidFunction fn = nextHook ? nextHook(name) : nullptr;
        return fn ? fn : data.nextGetDeviceProcAddr(data.device, name);
    };
    g_next.key = keyOf(data.device);
    g_next.device = data.device;
    g_next.setLoaderData = data.setDeviceLoaderData;
#define EVR_LOAD(member, name) g_next.member = reinterpret_cast<PFN_vk##name>(chain("vk" #name));
    EVR_LOAD(createCommandPool, CreateCommandPool)
    EVR_LOAD(destroyCommandPool, DestroyCommandPool)
    EVR_LOAD(resetCommandPool, ResetCommandPool)
    EVR_LOAD(allocateCommandBuffers, AllocateCommandBuffers)
    EVR_LOAD(freeCommandBuffers, FreeCommandBuffers)
    EVR_LOAD(beginCommandBuffer, BeginCommandBuffer)
    EVR_LOAD(endCommandBuffer, EndCommandBuffer)
    EVR_LOAD(resetCommandBuffer, ResetCommandBuffer)
    EVR_LOAD(queueSubmit, QueueSubmit)
#undef EVR_LOAD
    detail::loadCmdFunctions(data, nextHook);
    if (!g_next.createCommandPool || !g_next.allocateCommandBuffers || !g_next.beginCommandBuffer ||
        !g_next.endCommandBuffer || !g_next.queueSubmit || !g_next.setLoaderData) {
        EVR_LOG("%s: missing required command buffer hooks; CB split disabled", kTag);
        return;
    }
    g_on.store(true, std::memory_order_release);
    EVR_LOG("%s: command buffer split hooks armed for DX12 FSR 4 bridge", kTag);
}

void onDeviceDestroyed(VkDevice device) {
    if (!g_on.load() || !device || keyOf(device) != g_next.key)
        return;
    g_on.store(false, std::memory_order_release);
    std::lock_guard submitLock(g_submitMutex);
    std::lock_guard lock(g_mutex);
    for (auto& [fam, fp] : g_ownPools)
        if (fp.pool && g_next.destroyCommandPool)
            g_next.destroyCommandPool(g_next.device, fp.pool, nullptr);
    g_ownPools.clear();
    g_cbs.clear();
    g_poolFamilies.clear();
    g_slotLastDone.fill(0);
    g_activeSplitCount.store(0, std::memory_order_release);
    g_pendingSubmitCount.store(0, std::memory_order_release);
    g_completedFn = nullptr;
}

PFN_vkVoidFunction findHook(VkDevice device, const char* name) {
    if (!g_on.load(std::memory_order_acquire) || !device || !name || keyOf(device) != g_next.key) {
        return nullptr;
    }
#define EVR_HOOK_LIFE(member, fn)                                                                            \
    if (std::strcmp(name, "vk" #fn) == 0 && g_next.member) {                                                 \
        return reinterpret_cast<PFN_vkVoidFunction>(&(fn));                                                  \
    }
    EVR_HOOK_LIFE(createCommandPool, CreateCommandPool)
    EVR_HOOK_LIFE(destroyCommandPool, DestroyCommandPool)
    EVR_HOOK_LIFE(resetCommandPool, ResetCommandPool)
    EVR_HOOK_LIFE(allocateCommandBuffers, AllocateCommandBuffers)
    EVR_HOOK_LIFE(freeCommandBuffers, FreeCommandBuffers)
    EVR_HOOK_LIFE(beginCommandBuffer, BeginCommandBuffer)
    EVR_HOOK_LIFE(endCommandBuffer, EndCommandBuffer)
    EVR_HOOK_LIFE(resetCommandBuffer, ResetCommandBuffer)
    EVR_HOOK_LIFE(queueSubmit, QueueSubmit)
#undef EVR_HOOK_LIFE
    return detail::findCmdHook(name);
}

bool splitForDx12(VkCommandBuffer origCb,
                  VkSemaphore sharedTimeline,
                  std::uint64_t prevSlotDoneVal,
                  const FsrDx12DispatchParams& jobTemplate,
                  const RecordCallback& recordPre,
                  const RecordCallback& recordPost,
                  ExecuteDx12Fn executeDx12,
                  CompletedValFn completedFn,
                  MarkSlotDoneFn markSlotDone) {
    if (!g_on.load(std::memory_order_acquire) || !origCb || !sharedTimeline) {
        return false;
    }
    std::lock_guard lock(g_mutex);
    if (!g_completedFn && completedFn) {
        g_completedFn = std::move(completedFn);
    }
    const auto it = g_cbs.find(origCb);
    if (it == g_cbs.end() || !it->second.primary || it->second.queueFamily == UINT32_MAX) {
        return false;
    }
    CbRecord& rec = it->second;
    const VkCommandBuffer preCb = rec.activeCb ? rec.activeCb : origCb;

    if (!recordPre(preCb, rec.queueFamily)) {
        return false;
    }
    if (g_next.endCommandBuffer(preCb) != VK_SUCCESS) {
        return false;
    }

    VkCommandBuffer postCb = VK_NULL_HANDLE;
    std::size_t postSlotIdx = 0;
    if (!acquirePostCbLocked(rec.queueFamily, postCb, postSlotIdx)) {
        return false;
    }
    g_next.resetCommandBuffer(postCb, 0);
    VkCommandBufferBeginInfo bi{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    if (g_next.beginCommandBuffer(postCb, &bi) != VK_SUCCESS) {
        return false;
    }
    if (!recordPost(postCb, rec.queueFamily)) {
        g_next.endCommandBuffer(postCb);
        return false;
    }

    SplitSegment seg{};
    seg.preCb = preCb;
    seg.postCb = postCb;
    seg.queueFamily = rec.queueFamily;
    seg.postSlotIndex = postSlotIdx;
    seg.sharedTimeline = sharedTimeline;
    seg.prevSlotDoneVal = prevSlotDoneVal;
    seg.job = jobTemplate;
    seg.executeDx12 = std::move(executeDx12);
    seg.markSlotDone = std::move(markSlotDone);
    rec.segments.push_back(std::move(seg));
    rec.activeCb = postCb;
    updateAtomicCountsLocked();
    return true;
}

} // namespace evr::vkcore::fsr_cmd_split
