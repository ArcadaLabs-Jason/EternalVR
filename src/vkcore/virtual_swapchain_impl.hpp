#pragma once

// Internal structures and mirror helpers shared between virtual_swapchain.cpp and
// virtual_swapchain_mirror.cpp.

#include "vkcore/dispatch.hpp"

#include <cstdint>
#include <mutex>
#include <unordered_map>
#include <vector>

namespace evr::vkcore::virtual_swapchain_detail {

constexpr VkImageSubresourceRange kColorRange{VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};

struct Slot {
    VkImage image = VK_NULL_HANDLE;
    VkDeviceMemory memory = VK_NULL_HANDLE;
    VkFence inFlightFence = VK_NULL_HANDLE;
    bool inFlight = false;
    VkSemaphore mirrorAcquireSem = VK_NULL_HANDLE;
    VkSemaphore mirrorBlitDoneSem = VK_NULL_HANDLE;
};

struct FamilyPool {
    VkCommandPool pool = VK_NULL_HANDLE;
    std::vector<VkCommandBuffer> buffers;
};

struct VirtualSwapchain {
    std::mutex mutex;
    VkDevice device = VK_NULL_HANDLE;
    VkSurfaceKHR surface = VK_NULL_HANDLE;
    VkFormat format = VK_FORMAT_UNDEFINED;
    VkColorSpaceKHR colorSpace = VK_COLOR_SPACE_SRGB_NONLINEAR_KHR;
    VkExtent2D extent{};
    bool stretchMirror = false;
    std::vector<Slot> slots;
    std::uint32_t nextSlot = 0;
    std::unordered_map<std::uint32_t, FamilyPool> pools;

    VkSwapchainKHR mirrorSwapchain = VK_NULL_HANDLE;
    VkExtent2D mirrorExtent{};
    std::vector<VkImage> mirrorImages;
    bool mirrorDirty = true;
    bool mirrorLogged = false;
    bool blitChecked = false;
    bool blitSupported = false;
    std::uint64_t lastMirrorTicks = 0;
    std::uint64_t mirrorBlits = 0;
    std::uint64_t mirrorSkips = 0;
};

void waitAllSlots(const DeviceData& data, VirtualSwapchain& sc);
void destroyMirrorLocked(const DeviceData& data, VirtualSwapchain& sc);
bool surfaceHasRealSwapchain(VkSurfaceKHR surface);

bool ensureMirrorSwapchain(DeviceData& data, VirtualSwapchain& sc);
bool recordMirrorBlit(DeviceData& data, VirtualSwapchain& sc, VkCommandBuffer cb, VkImage src, VkImage dst);

} // namespace evr::vkcore::virtual_swapchain_detail
