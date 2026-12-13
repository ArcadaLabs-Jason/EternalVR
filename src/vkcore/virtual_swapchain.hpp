#pragma once

// Offscreen virtual swapchain fallback for GPUs/drivers without usable VK_KHR_swapchain_maintenance1
// present scaling. Renders at full VR resolution into offscreen images and blits at ~60 Hz to a
// separate small desktop mirror swapchain.

#include "vkcore/dispatch.hpp"

#include <cstdint>

namespace evr::vkcore::virtual_swapchain {

// True unless ETERNALVR_VIRTUAL_SWAPCHAIN=0.
bool enabled();

// True if `swapchain` is an offscreen virtual swapchain created by this module.
bool isVirtual(VkSwapchainKHR swapchain);

VkResult create(DeviceData& data,
                const VkSwapchainCreateInfoKHR& info,
                bool stretchMirror,
                VkSwapchainKHR* outSwapchain);

// Destroys a virtual swapchain and returns true; returns false if `swapchain` is real.
bool destroy(DeviceData& data, VkSwapchainKHR swapchain);

// Returns images for a virtual swapchain or forwards to `data.vk.GetSwapchainImagesKHR`.
VkResult getImages(DeviceData& data, VkSwapchainKHR swapchain, std::uint32_t* count, VkImage* images);

VkResult acquireNextImage(DeviceData& data,
                          VkSwapchainKHR swapchain,
                          std::uint64_t timeout,
                          VkSemaphore semaphore,
                          VkFence fence,
                          std::uint32_t* imageIndex);

// Presents a virtual swapchain (throttled desktop mirror blit) or forwards real swapchains to
// `data.vk.QueuePresentKHR`.
VkResult
presentOrPassThrough(DeviceData& data, VkQueue queue, std::uint32_t family, const VkPresentInfoKHR* info);

void noteRealSwapchainCreated(VkSwapchainKHR swapchain, VkSurfaceKHR surface);
void noteRealSwapchainDestroyed(VkSwapchainKHR swapchain);

// Releases any mirror swapchain bound to `surface` so a real fallback swapchain can bind cleanly.
void releaseMirrorForSurface(DeviceData& data, VkSurfaceKHR surface);

// Cleans up all virtual swapchains belonging to `data.device` during vkDestroyDevice.
void onDeviceDestroyed(DeviceData& data);

} // namespace evr::vkcore::virtual_swapchain
