#include "vkcore/virtual_swapchain.hpp"

#include "vkcore/log.hpp"
#include "vkcore/virtual_swapchain_impl.hpp"

#include <windows.h>

#include <algorithm>
#include <cstdint>
#include <memory>
#include <mutex>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace evr::vkcore::virtual_swapchain_detail {

struct Registry {
    std::mutex mutex;
    std::unordered_map<VkSwapchainKHR, std::shared_ptr<VirtualSwapchain>> swapchains;
    std::unordered_map<VkSwapchainKHR, VkSurfaceKHR> realSurfaces;
};

Registry& registry() {
    static Registry& r = *new Registry;
    return r;
}

bool surfaceHasRealSwapchain(VkSurfaceKHR surface) {
    Registry& r = registry();
    std::lock_guard lock(r.mutex);
    for (const auto& [sc, s] : r.realSurfaces) {
        if (s == surface) {
            return true;
        }
    }
    return false;
}

} // namespace evr::vkcore::virtual_swapchain_detail

namespace evr::vkcore::virtual_swapchain {

using namespace virtual_swapchain_detail;

namespace {

constexpr double kMirrorIntervalMs = 16.0;

double qpcMillis(std::uint64_t ticksDelta) {
    static const double invFreqMs = [] {
        LARGE_INTEGER f{};
        QueryPerformanceFrequency(&f);
        return f.QuadPart > 0 ? 1000.0 / static_cast<double>(f.QuadPart) : 0.0;
    }();
    return static_cast<double>(ticksDelta) * invFreqMs;
}

std::uint64_t qpcNowTicks() {
    LARGE_INTEGER t{};
    QueryPerformanceCounter(&t);
    return static_cast<std::uint64_t>(t.QuadPart);
}

std::shared_ptr<VirtualSwapchain> findSwapchain(VkSwapchainKHR swapchain) {
    if (!swapchain) {
        return nullptr;
    }
    Registry& r = registry();
    std::lock_guard lock(r.mutex);
    const auto it = r.swapchains.find(swapchain);
    return it != r.swapchains.end() ? it->second : nullptr;
}

std::uint32_t findDeviceLocalMemory(const DeviceData& data, std::uint32_t typeBits) {
    VkPhysicalDeviceMemoryProperties props{};
    data.instance->vk.GetPhysicalDeviceMemoryProperties(data.physicalDevice, &props);
    for (std::uint32_t i = 0; i < props.memoryTypeCount; ++i) {
        if ((typeBits & (1u << i)) &&
            (props.memoryTypes[i].propertyFlags & VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT)) {
            return i;
        }
    }
    return UINT32_MAX;
}

void destroyResourcesLocked(const DeviceData& data, VirtualSwapchain& sc) {
    destroyMirrorLocked(data, sc);
    for (auto& [family, fp] : sc.pools) {
        if (fp.pool) {
            data.vk.DestroyCommandPool(data.device, fp.pool, nullptr);
        }
    }
    sc.pools.clear();
    for (Slot& s : sc.slots) {
        if (s.mirrorBlitDoneSem) {
            data.vk.DestroySemaphore(data.device, s.mirrorBlitDoneSem, nullptr);
        }
        if (s.mirrorAcquireSem) {
            data.vk.DestroySemaphore(data.device, s.mirrorAcquireSem, nullptr);
        }
        if (s.inFlightFence) {
            data.vk.DestroyFence(data.device, s.inFlightFence, nullptr);
        }
        if (s.image) {
            data.vk.DestroyImage(data.device, s.image, nullptr);
        }
        if (s.memory) {
            data.vk.FreeMemory(data.device, s.memory, nullptr);
        }
    }
    sc.slots.clear();
}

VkCommandBuffer
commandBufferFor(DeviceData& data, VirtualSwapchain& sc, std::uint32_t family, std::uint32_t slot) {
    FamilyPool& fp = sc.pools[family];
    if (!fp.pool) {
        VkCommandPoolCreateInfo poolInfo{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
        poolInfo.flags =
            VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT | VK_COMMAND_POOL_CREATE_TRANSIENT_BIT;
        poolInfo.queueFamilyIndex = family;
        if (data.vk.CreateCommandPool(data.device, &poolInfo, nullptr, &fp.pool) != VK_SUCCESS) {
            return VK_NULL_HANDLE;
        }
        fp.buffers.resize(sc.slots.size(), VK_NULL_HANDLE);
        VkCommandBufferAllocateInfo alloc{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
        alloc.commandPool = fp.pool;
        alloc.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
        alloc.commandBufferCount = static_cast<std::uint32_t>(fp.buffers.size());
        if (data.vk.AllocateCommandBuffers(data.device, &alloc, fp.buffers.data()) != VK_SUCCESS) {
            data.vk.DestroyCommandPool(data.device, fp.pool, nullptr);
            fp.pool = VK_NULL_HANDLE;
            fp.buffers.clear();
            return VK_NULL_HANDLE;
        }
        for (VkCommandBuffer cb : fp.buffers) {
            data.setDeviceLoaderData(data.device, cb);
        }
    }
    return slot < fp.buffers.size() ? fp.buffers[slot] : VK_NULL_HANDLE;
}

} // namespace

bool enabled() {
    static const bool on = [] {
        std::wstring value;
        if (!readEnv(L"ETERNALVR_VIRTUAL_SWAPCHAIN", value) || value.empty() || value == L"1") {
            return true;
        }
        if (value == L"0") {
            EVR_LOG("virtual_swapchain: disabled by ETERNALVR_VIRTUAL_SWAPCHAIN=0");
            return false;
        }
        EVR_LOG("virtual_swapchain: unknown ETERNALVR_VIRTUAL_SWAPCHAIN '%ls'; staying on", value.c_str());
        return true;
    }();
    return on;
}

bool isVirtual(VkSwapchainKHR swapchain) {
    return findSwapchain(swapchain) != nullptr;
}

VkResult create(DeviceData& data,
                const VkSwapchainCreateInfoKHR& info,
                bool stretchMirror,
                VkSwapchainKHR* outSwapchain) {
    if (!outSwapchain) {
        return VK_ERROR_INITIALIZATION_FAILED;
    }
    *outSwapchain = VK_NULL_HANDLE;
    if (!data.vk.CreateFence || !data.vk.DestroyFence || !data.vk.WaitForFences || !data.vk.ResetFences ||
        !data.setDeviceLoaderData) {
        return VK_ERROR_INITIALIZATION_FAILED;
    }

    auto sc = std::make_shared<VirtualSwapchain>();
    sc->device = data.device;
    sc->surface = info.surface;
    sc->format = info.imageFormat;
    sc->colorSpace = info.imageColorSpace;
    sc->extent = info.imageExtent;
    sc->stretchMirror = stretchMirror;

    const VkImageFormatListCreateInfo* formatList = nullptr;
    for (auto* node = static_cast<const VkBaseInStructure*>(info.pNext); node; node = node->pNext) {
        if (node->sType == VK_STRUCTURE_TYPE_IMAGE_FORMAT_LIST_CREATE_INFO) {
            formatList = reinterpret_cast<const VkImageFormatListCreateInfo*>(node);
            break;
        }
    }
    VkImageFormatListCreateInfo formatListCopy{};
    if (formatList) {
        formatListCopy = *formatList;
        formatListCopy.pNext = nullptr;
    }

    const std::uint32_t count = std::max(info.minImageCount, 3u);
    sc->slots.resize(count);
    VkResult failResult = VK_SUCCESS;
    for (std::uint32_t i = 0; i < count; ++i) {
        Slot& s = sc->slots[i];
        VkImageCreateInfo img{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
        if (formatList && (info.flags & VK_SWAPCHAIN_CREATE_MUTABLE_FORMAT_BIT_KHR)) {
            img.pNext = &formatListCopy;
        }
        if (info.flags & VK_SWAPCHAIN_CREATE_MUTABLE_FORMAT_BIT_KHR) {
            img.flags |= VK_IMAGE_CREATE_MUTABLE_FORMAT_BIT;
        }
        img.imageType = VK_IMAGE_TYPE_2D;
        img.format = info.imageFormat;
        img.extent = {info.imageExtent.width, info.imageExtent.height, 1};
        img.mipLevels = 1;
        img.arrayLayers = std::max(info.imageArrayLayers, 1u);
        img.samples = VK_SAMPLE_COUNT_1_BIT;
        img.tiling = VK_IMAGE_TILING_OPTIMAL;
        img.usage = info.imageUsage | VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT;
        img.sharingMode = info.imageSharingMode;
        img.queueFamilyIndexCount = info.queueFamilyIndexCount;
        img.pQueueFamilyIndices = info.pQueueFamilyIndices;
        img.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
        failResult = data.vk.CreateImage(data.device, &img, nullptr, &s.image);
        if (failResult != VK_SUCCESS) {
            break;
        }
        VkMemoryRequirements req{};
        data.vk.GetImageMemoryRequirements(data.device, s.image, &req);
        const std::uint32_t memType = findDeviceLocalMemory(data, req.memoryTypeBits);
        if (memType == UINT32_MAX) {
            failResult = VK_ERROR_OUT_OF_DEVICE_MEMORY;
            break;
        }
        VkMemoryAllocateInfo alloc{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
        alloc.allocationSize = req.size;
        alloc.memoryTypeIndex = memType;
        failResult = data.vk.AllocateMemory(data.device, &alloc, nullptr, &s.memory);
        if (failResult != VK_SUCCESS) {
            break;
        }
        failResult = data.vk.BindImageMemory(data.device, s.image, s.memory, 0);
        if (failResult != VK_SUCCESS) {
            break;
        }
        VkFenceCreateInfo fenceInfo{VK_STRUCTURE_TYPE_FENCE_CREATE_INFO};
        failResult = data.vk.CreateFence(data.device, &fenceInfo, nullptr, &s.inFlightFence);
        if (failResult != VK_SUCCESS) {
            break;
        }
        VkSemaphoreCreateInfo semInfo{VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO};
        failResult = data.vk.CreateSemaphore(data.device, &semInfo, nullptr, &s.mirrorAcquireSem);
        if (failResult != VK_SUCCESS) {
            break;
        }
        failResult = data.vk.CreateSemaphore(data.device, &semInfo, nullptr, &s.mirrorBlitDoneSem);
        if (failResult != VK_SUCCESS) {
            break;
        }
    }
    if (failResult != VK_SUCCESS) {
        EVR_LOG("virtual_swapchain: create %ux%u failed (%d)", info.imageExtent.width,
                info.imageExtent.height, failResult);
        destroyResourcesLocked(data, *sc);
        return failResult;
    }

    const auto handle = reinterpret_cast<VkSwapchainKHR>(sc.get());
    {
        Registry& r = registry();
        std::lock_guard lock(r.mutex);
        r.swapchains[handle] = sc;
    }
    *outSwapchain = handle;
    EVR_LOG("virtual_swapchain: created %ux%u format %d (%u offscreen image(s), stretch mirror %s)",
            info.imageExtent.width, info.imageExtent.height, info.imageFormat, count,
            stretchMirror ? "yes" : "no");
    return VK_SUCCESS;
}

bool destroy(DeviceData& data, VkSwapchainKHR swapchain) {
    std::shared_ptr<VirtualSwapchain> sc;
    {
        Registry& r = registry();
        std::lock_guard lock(r.mutex);
        const auto it = r.swapchains.find(swapchain);
        if (it == r.swapchains.end()) {
            return false;
        }
        sc = std::move(it->second);
        r.swapchains.erase(it);
    }
    std::lock_guard scLock(sc->mutex);
    EVR_LOG("virtual_swapchain: destroyed (%llu mirror blit(s), %llu skipped)",
            static_cast<unsigned long long>(sc->mirrorBlits),
            static_cast<unsigned long long>(sc->mirrorSkips));
    destroyResourcesLocked(data, *sc);
    return true;
}

VkResult getImages(DeviceData& data, VkSwapchainKHR swapchain, std::uint32_t* count, VkImage* images) {
    const std::shared_ptr<VirtualSwapchain> sc = findSwapchain(swapchain);
    if (!sc) {
        return data.vk.GetSwapchainImagesKHR(data.device, swapchain, count, images);
    }
    if (!count) {
        return VK_ERROR_INITIALIZATION_FAILED;
    }
    std::lock_guard lock(sc->mutex);
    const std::uint32_t total = static_cast<std::uint32_t>(sc->slots.size());
    if (!images) {
        *count = total;
        return VK_SUCCESS;
    }
    const std::uint32_t copy = std::min(*count, total);
    for (std::uint32_t i = 0; i < copy; ++i) {
        images[i] = sc->slots[i].image;
    }
    *count = copy;
    return copy < total ? VK_INCOMPLETE : VK_SUCCESS;
}

VkResult acquireNextImage(DeviceData& data,
                          VkSwapchainKHR swapchain,
                          std::uint64_t timeout,
                          VkSemaphore semaphore,
                          VkFence fence,
                          std::uint32_t* imageIndex) {
    const std::shared_ptr<VirtualSwapchain> sc = findSwapchain(swapchain);
    if (!sc || !imageIndex) {
        return VK_ERROR_INITIALIZATION_FAILED;
    }
    std::lock_guard lock(sc->mutex);
    if (sc->slots.empty()) {
        return VK_ERROR_OUT_OF_DATE_KHR;
    }
    const std::uint32_t idx = sc->nextSlot % static_cast<std::uint32_t>(sc->slots.size());
    sc->nextSlot = (idx + 1) % static_cast<std::uint32_t>(sc->slots.size());
    Slot& slot = sc->slots[idx];
    if (slot.inFlight) {
        const VkResult w = data.vk.WaitForFences(data.device, 1, &slot.inFlightFence, VK_TRUE, timeout);
        if (w != VK_SUCCESS) {
            return w;
        }
        data.vk.ResetFences(data.device, 1, &slot.inFlightFence);
        slot.inFlight = false;
    }
    if (semaphore != VK_NULL_HANDLE || fence != VK_NULL_HANDLE) {
        std::lock_guard qLock(data.auxQueueMutex);
        VkQueue signalQueue = data.auxQueue;
        if (!signalQueue) {
            std::lock_guard famLock(data.queueMutex);
            if (!data.queueFamilies.empty()) {
                signalQueue = data.queueFamilies.begin()->first;
            }
        }
        if (signalQueue) {
            VkSubmitInfo submit{VK_STRUCTURE_TYPE_SUBMIT_INFO};
            submit.signalSemaphoreCount = semaphore != VK_NULL_HANDLE ? 1u : 0u;
            submit.pSignalSemaphores = semaphore != VK_NULL_HANDLE ? &semaphore : nullptr;
            const VkResult sr = data.vk.QueueSubmit(signalQueue, 1, &submit, fence);
            if (sr != VK_SUCCESS) {
                return sr;
            }
        }
    }
    *imageIndex = idx;
    return VK_SUCCESS;
}

VkResult
presentOrPassThrough(DeviceData& data, VkQueue queue, std::uint32_t family, const VkPresentInfoKHR* info) {
    if (!info || info->swapchainCount == 0 || !info->pSwapchains || !info->pImageIndices) {
        return data.vk.QueuePresentKHR(queue, info);
    }
    const std::shared_ptr<VirtualSwapchain> sc = findSwapchain(info->pSwapchains[0]);
    if (!sc) {
        return data.vk.QueuePresentKHR(queue, info);
    }
    std::lock_guard lock(sc->mutex);
    const std::uint32_t idx = info->pImageIndices[0];
    if (idx >= sc->slots.size()) {
        return VK_ERROR_OUT_OF_DATE_KHR;
    }
    Slot& slot = sc->slots[idx];
    if (slot.inFlight) {
        data.vk.WaitForFences(data.device, 1, &slot.inFlightFence, VK_TRUE, UINT64_MAX);
        data.vk.ResetFences(data.device, 1, &slot.inFlightFence);
        slot.inFlight = false;
    }

    const std::uint64_t now = qpcNowTicks();
    const bool graphics =
        family < data.queueFamilyFlags.size() && (data.queueFamilyFlags[family] & VK_QUEUE_GRAPHICS_BIT);
    const bool due = sc->mirrorBlits == 0 || qpcMillis(now - sc->lastMirrorTicks) >= kMirrorIntervalMs;
    bool blitted = false;
    if (graphics && due && ensureMirrorSwapchain(data, *sc)) {
        std::uint32_t mirrorIdx = 0;
        const VkResult acq = data.vk.AcquireNextImageKHR(data.device, sc->mirrorSwapchain, 0,
                                                         slot.mirrorAcquireSem, VK_NULL_HANDLE, &mirrorIdx);
        if (acq == VK_ERROR_OUT_OF_DATE_KHR) {
            sc->mirrorDirty = true;
        } else if ((acq == VK_SUCCESS || acq == VK_SUBOPTIMAL_KHR) && mirrorIdx < sc->mirrorImages.size()) {
            VkCommandBuffer cb = commandBufferFor(data, *sc, family, idx);
            if (cb && recordMirrorBlit(data, *sc, cb, slot.image, sc->mirrorImages[mirrorIdx])) {
                std::vector<VkSemaphore> waits(info->pWaitSemaphores,
                                               info->pWaitSemaphores + info->waitSemaphoreCount);
                std::vector<VkPipelineStageFlags> stages(info->waitSemaphoreCount,
                                                         VK_PIPELINE_STAGE_ALL_COMMANDS_BIT);
                waits.push_back(slot.mirrorAcquireSem);
                stages.push_back(VK_PIPELINE_STAGE_TRANSFER_BIT);
                VkSubmitInfo submit{VK_STRUCTURE_TYPE_SUBMIT_INFO};
                submit.waitSemaphoreCount = static_cast<std::uint32_t>(waits.size());
                submit.pWaitSemaphores = waits.data();
                submit.pWaitDstStageMask = stages.data();
                submit.commandBufferCount = 1;
                submit.pCommandBuffers = &cb;
                submit.signalSemaphoreCount = 1;
                submit.pSignalSemaphores = &slot.mirrorBlitDoneSem;
                if (data.vk.QueueSubmit(queue, 1, &submit, slot.inFlightFence) == VK_SUCCESS) {
                    slot.inFlight = true;
                    sc->lastMirrorTicks = now;
                    ++sc->mirrorBlits;
                    blitted = true;
                    VkPresentInfoKHR mirrorPresent{VK_STRUCTURE_TYPE_PRESENT_INFO_KHR};
                    mirrorPresent.waitSemaphoreCount = 1;
                    mirrorPresent.pWaitSemaphores = &slot.mirrorBlitDoneSem;
                    mirrorPresent.swapchainCount = 1;
                    mirrorPresent.pSwapchains = &sc->mirrorSwapchain;
                    mirrorPresent.pImageIndices = &mirrorIdx;
                    const VkResult pr = data.vk.QueuePresentKHR(queue, &mirrorPresent);
                    if (pr == VK_ERROR_OUT_OF_DATE_KHR || pr == VK_SUBOPTIMAL_KHR) {
                        sc->mirrorDirty = true;
                    }
                }
            }
        }
    }
    if (!blitted) {
        std::vector<VkPipelineStageFlags> stages(info->waitSemaphoreCount,
                                                 VK_PIPELINE_STAGE_ALL_COMMANDS_BIT);
        VkSubmitInfo submit{VK_STRUCTURE_TYPE_SUBMIT_INFO};
        submit.waitSemaphoreCount = info->waitSemaphoreCount;
        submit.pWaitSemaphores = info->pWaitSemaphores;
        submit.pWaitDstStageMask = stages.data();
        if (data.vk.QueueSubmit(queue, 1, &submit, slot.inFlightFence) == VK_SUCCESS) {
            slot.inFlight = true;
        }
        ++sc->mirrorSkips;
    }
    if (info->pResults) {
        info->pResults[0] = VK_SUCCESS;
    }
    return VK_SUCCESS;
}

void noteRealSwapchainCreated(VkSwapchainKHR swapchain, VkSurfaceKHR surface) {
    if (!swapchain || !surface) {
        return;
    }
    Registry& r = registry();
    std::lock_guard lock(r.mutex);
    r.realSurfaces[swapchain] = surface;
}

void noteRealSwapchainDestroyed(VkSwapchainKHR swapchain) {
    if (!swapchain) {
        return;
    }
    Registry& r = registry();
    std::lock_guard lock(r.mutex);
    r.realSurfaces.erase(swapchain);
}

void releaseMirrorForSurface(DeviceData& data, VkSurfaceKHR surface) {
    if (!surface) {
        return;
    }
    std::vector<std::shared_ptr<VirtualSwapchain>> matches;
    {
        Registry& r = registry();
        std::lock_guard lock(r.mutex);
        for (const auto& [h, sc] : r.swapchains) {
            if (sc->device == data.device && sc->surface == surface) {
                matches.push_back(sc);
            }
        }
    }
    for (const auto& sc : matches) {
        std::lock_guard lock(sc->mutex);
        destroyMirrorLocked(data, *sc);
    }
}

void onDeviceDestroyed(DeviceData& data) {
    std::vector<std::shared_ptr<VirtualSwapchain>> victims;
    {
        Registry& r = registry();
        std::lock_guard lock(r.mutex);
        for (auto it = r.swapchains.begin(); it != r.swapchains.end();) {
            if (it->second->device == data.device) {
                victims.push_back(it->second);
                it = r.swapchains.erase(it);
            } else {
                ++it;
            }
        }
    }
    for (const auto& sc : victims) {
        std::lock_guard lock(sc->mutex);
        destroyResourcesLocked(data, *sc);
    }
}

} // namespace evr::vkcore::virtual_swapchain
