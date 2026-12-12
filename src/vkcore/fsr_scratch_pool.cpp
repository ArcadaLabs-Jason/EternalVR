#include "vkcore/fsr_scratch_pool.hpp"

#include "vkcore/log.hpp"

#include <atomic>
#include <cstdint>
#include <cstring>
#include <mutex>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

namespace evr::vkcore::fsr_scratch {

namespace {

constexpr VkDeviceSize kMinSharedScratchBytes = 32ull * 1024 * 1024;

struct SharedEntry {
    VkDevice device = VK_NULL_HANDLE;
    VkDeviceSize size = 0;
    std::uint32_t memType = 0;
    VkDeviceMemory memory = VK_NULL_HANDLE;
    std::uint32_t refCount = 0;
    std::unordered_set<std::uint64_t> owners;
};

struct State {
    std::mutex mutex;
    VkDevice device = VK_NULL_HANDLE;
    PFN_vkGetDeviceProcAddr realGdpa = nullptr;
    PFN_vkCreateBuffer realCreateBuffer = nullptr;
    PFN_vkDestroyBuffer realDestroyBuffer = nullptr;
    PFN_vkGetBufferMemoryRequirements realGetBufferMemReqs = nullptr;
    PFN_vkGetImageMemoryRequirements realGetImageMemReqs = nullptr;
    PFN_vkAllocateMemory realAllocateMemory = nullptr;
    PFN_vkFreeMemory realFreeMemory = nullptr;
    PFN_vkCmdPipelineBarrier realCmdPipelineBarrier = nullptr;

    std::unordered_map<std::uint64_t, VkDeviceSize> largeStorageBuffers;
    std::vector<SharedEntry> entries;
};

State& state() {
    static State& s = *new State;
    return s;
}

std::atomic<bool> g_sharedActive{false};
std::atomic<std::uint64_t> g_nextCreationId{1};
thread_local bool t_creationActive = false;
thread_local std::uint64_t t_creationId = 0;
thread_local VkDeviceSize t_pendingScratchSize = 0;

bool sharingEnabled() {
    static const bool on = [] {
        std::wstring value;
        if (!readEnv(L"ETERNALVR_FSR_SHARED_SCRATCH", value) || value.empty() || value == L"1") {
            return true;
        }
        if (value == L"0") {
            EVR_LOG("fsr: shared scratch disabled by ETERNALVR_FSR_SHARED_SCRATCH=0");
            return false;
        }
        return true;
    }();
    return on;
}

VKAPI_ATTR VkResult VKAPI_CALL hookedCreateBuffer(VkDevice device,
                                                  const VkBufferCreateInfo* pCreateInfo,
                                                  const VkAllocationCallbacks* pAllocator,
                                                  VkBuffer* pBuffer) {
    PFN_vkCreateBuffer fn = nullptr;
    {
        State& s = state();
        std::lock_guard lock(s.mutex);
        fn = s.realCreateBuffer;
    }
    if (!fn) {
        return VK_ERROR_INITIALIZATION_FAILED;
    }
    const VkResult r = fn(device, pCreateInfo, pAllocator, pBuffer);
    if (r == VK_SUCCESS && pCreateInfo && pBuffer && *pBuffer && t_creationActive && sharingEnabled() &&
        device == state().device && (pCreateInfo->usage & VK_BUFFER_USAGE_STORAGE_BUFFER_BIT) != 0 &&
        pCreateInfo->size >= kMinSharedScratchBytes) {
        State& s = state();
        std::lock_guard lock(s.mutex);
        s.largeStorageBuffers[reinterpret_cast<std::uint64_t>(*pBuffer)] = pCreateInfo->size;
    }
    return r;
}

VKAPI_ATTR void VKAPI_CALL hookedDestroyBuffer(VkDevice device,
                                               VkBuffer buffer,
                                               const VkAllocationCallbacks* pAllocator) {
    PFN_vkDestroyBuffer fn = nullptr;
    {
        State& s = state();
        std::lock_guard lock(s.mutex);
        if (buffer) {
            s.largeStorageBuffers.erase(reinterpret_cast<std::uint64_t>(buffer));
        }
        fn = s.realDestroyBuffer;
    }
    if (fn) {
        fn(device, buffer, pAllocator);
    }
}

VKAPI_ATTR void VKAPI_CALL hookedGetBufferMemoryRequirements(VkDevice device,
                                                             VkBuffer buffer,
                                                             VkMemoryRequirements* pMemoryRequirements) {
    PFN_vkGetBufferMemoryRequirements fn = nullptr;
    bool tracked = false;
    {
        State& s = state();
        std::lock_guard lock(s.mutex);
        fn = s.realGetBufferMemReqs;
        if (buffer) {
            tracked = s.largeStorageBuffers.find(reinterpret_cast<std::uint64_t>(buffer)) !=
                      s.largeStorageBuffers.end();
        }
    }
    if (fn) {
        fn(device, buffer, pMemoryRequirements);
    }
    t_pendingScratchSize =
        (tracked && pMemoryRequirements && t_creationActive) ? pMemoryRequirements->size : 0;
}

VKAPI_ATTR void VKAPI_CALL hookedGetImageMemoryRequirements(VkDevice device,
                                                            VkImage image,
                                                            VkMemoryRequirements* pMemoryRequirements) {
    t_pendingScratchSize = 0;
    PFN_vkGetImageMemoryRequirements fn = nullptr;
    {
        State& s = state();
        std::lock_guard lock(s.mutex);
        fn = s.realGetImageMemReqs;
    }
    if (fn) {
        fn(device, image, pMemoryRequirements);
    }
}

VKAPI_ATTR VkResult VKAPI_CALL hookedAllocateMemory(VkDevice device,
                                                    const VkMemoryAllocateInfo* pAllocateInfo,
                                                    const VkAllocationCallbacks* pAllocator,
                                                    VkDeviceMemory* pMemory) {
    const VkDeviceSize pending = t_pendingScratchSize;
    t_pendingScratchSize = 0;

    PFN_vkAllocateMemory fn = nullptr;
    State& s = state();
    const bool eligible = t_creationActive && sharingEnabled() && pAllocateInfo && pMemory &&
                          pAllocateInfo->pNext == nullptr && pending >= kMinSharedScratchBytes &&
                          pAllocateInfo->allocationSize == pending;

    if (eligible) {
        std::lock_guard lock(s.mutex);
        fn = s.realAllocateMemory;
        if (device == s.device) {
            for (SharedEntry& entry : s.entries) {
                if (entry.device == device && entry.size == pAllocateInfo->allocationSize &&
                    entry.memType == pAllocateInfo->memoryTypeIndex &&
                    entry.owners.find(t_creationId) == entry.owners.end()) {
                    entry.owners.insert(t_creationId);
                    ++entry.refCount;
                    *pMemory = entry.memory;
                    g_sharedActive.store(true, std::memory_order_release);
                    EVR_LOG("fsr: sharing %.1f MiB transient scratch memory across stereo eyes (refs=%u)",
                            static_cast<double>(entry.size) / (1024.0 * 1024.0), entry.refCount);
                    return VK_SUCCESS;
                }
            }
        }
    } else {
        std::lock_guard lock(s.mutex);
        fn = s.realAllocateMemory;
    }

    if (!fn) {
        return VK_ERROR_INITIALIZATION_FAILED;
    }
    const VkResult r = fn(device, pAllocateInfo, pAllocator, pMemory);
    if (r == VK_SUCCESS && eligible && pMemory && *pMemory) {
        std::lock_guard lock(s.mutex);
        if (device == s.device) {
            SharedEntry entry{};
            entry.device = device;
            entry.size = pAllocateInfo->allocationSize;
            entry.memType = pAllocateInfo->memoryTypeIndex;
            entry.memory = *pMemory;
            entry.refCount = 1;
            entry.owners.insert(t_creationId);
            s.entries.push_back(std::move(entry));
        }
    }
    return r;
}

VKAPI_ATTR void VKAPI_CALL hookedFreeMemory(VkDevice device,
                                            VkDeviceMemory memory,
                                            const VkAllocationCallbacks* pAllocator) {
    PFN_vkFreeMemory fn = nullptr;
    bool shouldFree = true;
    {
        State& s = state();
        std::lock_guard lock(s.mutex);
        fn = s.realFreeMemory;
        for (auto it = s.entries.begin(); it != s.entries.end(); ++it) {
            if (it->device == device && it->memory == memory) {
                if (it->refCount > 1) {
                    --it->refCount;
                    shouldFree = false;
                } else {
                    s.entries.erase(it);
                    if (s.entries.empty()) {
                        g_sharedActive.store(false, std::memory_order_release);
                    }
                }
                break;
            }
        }
    }
    if (shouldFree && fn) {
        fn(device, memory, pAllocator);
    }
}

VKAPI_ATTR PFN_vkVoidFunction VKAPI_CALL gdpaTrampoline(VkDevice device, const char* pName) {
    if (pName) {
        if (std::strcmp(pName, "vkCreateBuffer") == 0) {
            return reinterpret_cast<PFN_vkVoidFunction>(&hookedCreateBuffer);
        }
        if (std::strcmp(pName, "vkDestroyBuffer") == 0) {
            return reinterpret_cast<PFN_vkVoidFunction>(&hookedDestroyBuffer);
        }
        if (std::strcmp(pName, "vkGetBufferMemoryRequirements") == 0) {
            return reinterpret_cast<PFN_vkVoidFunction>(&hookedGetBufferMemoryRequirements);
        }
        if (std::strcmp(pName, "vkGetImageMemoryRequirements") == 0) {
            return reinterpret_cast<PFN_vkVoidFunction>(&hookedGetImageMemoryRequirements);
        }
        if (std::strcmp(pName, "vkAllocateMemory") == 0) {
            return reinterpret_cast<PFN_vkVoidFunction>(&hookedAllocateMemory);
        }
        if (std::strcmp(pName, "vkFreeMemory") == 0) {
            return reinterpret_cast<PFN_vkVoidFunction>(&hookedFreeMemory);
        }
    }
    PFN_vkGetDeviceProcAddr real = nullptr;
    {
        State& s = state();
        std::lock_guard lock(s.mutex);
        real = s.realGdpa;
    }
    return real ? real(device, pName) : nullptr;
}

} // namespace

CreationScope::CreationScope() : prevActive_(t_creationActive), prevId_(t_creationId) {
    t_creationActive = true;
    t_creationId = g_nextCreationId.fetch_add(1, std::memory_order_relaxed);
    t_pendingScratchSize = 0;
}

CreationScope::~CreationScope() {
    t_pendingScratchSize = 0;
    t_creationActive = prevActive_;
    t_creationId = prevId_;
}

void init(VkDevice device, PFN_vkGetDeviceProcAddr realGdpa) {
    if (!device || !realGdpa) {
        return;
    }
    State& s = state();
    std::lock_guard lock(s.mutex);
    s.device = device;
    s.realGdpa = realGdpa;
    s.realCreateBuffer = reinterpret_cast<PFN_vkCreateBuffer>(realGdpa(device, "vkCreateBuffer"));
    s.realDestroyBuffer = reinterpret_cast<PFN_vkDestroyBuffer>(realGdpa(device, "vkDestroyBuffer"));
    s.realGetBufferMemReqs = reinterpret_cast<PFN_vkGetBufferMemoryRequirements>(
        realGdpa(device, "vkGetBufferMemoryRequirements"));
    s.realGetImageMemReqs =
        reinterpret_cast<PFN_vkGetImageMemoryRequirements>(realGdpa(device, "vkGetImageMemoryRequirements"));
    s.realAllocateMemory = reinterpret_cast<PFN_vkAllocateMemory>(realGdpa(device, "vkAllocateMemory"));
    s.realFreeMemory = reinterpret_cast<PFN_vkFreeMemory>(realGdpa(device, "vkFreeMemory"));
    s.realCmdPipelineBarrier =
        reinterpret_cast<PFN_vkCmdPipelineBarrier>(realGdpa(device, "vkCmdPipelineBarrier"));
    s.largeStorageBuffers.clear();
    s.entries.clear();
    g_sharedActive.store(false, std::memory_order_release);
}

void shutdown(VkDevice device) {
    State& s = state();
    std::lock_guard lock(s.mutex);
    if (device != VK_NULL_HANDLE && device != s.device) {
        return;
    }
    s.largeStorageBuffers.clear();
    s.entries.clear();
    s.device = VK_NULL_HANDLE;
    s.realGdpa = nullptr;
    s.realCreateBuffer = nullptr;
    s.realDestroyBuffer = nullptr;
    s.realGetBufferMemReqs = nullptr;
    s.realGetImageMemReqs = nullptr;
    s.realAllocateMemory = nullptr;
    s.realFreeMemory = nullptr;
    s.realCmdPipelineBarrier = nullptr;
    g_sharedActive.store(false, std::memory_order_release);
}

PFN_vkGetDeviceProcAddr wrappedGdpa() {
    return &gdpaTrampoline;
}

void insertBarrierIfShared(void* commandBuffer) {
    if (!commandBuffer || !g_sharedActive.load(std::memory_order_acquire)) {
        return;
    }
    PFN_vkCmdPipelineBarrier cmdBarrier = nullptr;
    {
        State& s = state();
        std::lock_guard lock(s.mutex);
        cmdBarrier = s.realCmdPipelineBarrier;
    }
    if (!cmdBarrier) {
        return;
    }
    VkMemoryBarrier mem{VK_STRUCTURE_TYPE_MEMORY_BARRIER};
    mem.srcAccessMask = VK_ACCESS_SHADER_WRITE_BIT;
    mem.dstAccessMask = VK_ACCESS_SHADER_READ_BIT | VK_ACCESS_SHADER_WRITE_BIT;
    cmdBarrier(static_cast<VkCommandBuffer>(commandBuffer), VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,
               VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, 0, 1, &mem, 0, nullptr, 0, nullptr);
}

} // namespace evr::vkcore::fsr_scratch
