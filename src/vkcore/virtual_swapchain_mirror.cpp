#include "vkcore/virtual_swapchain_impl.hpp"

#include "vkcore/log.hpp"

#include <algorithm>
#include <array>
#include <cstdint>
#include <vector>

namespace evr::vkcore::virtual_swapchain_detail {

namespace {

VkImageMemoryBarrier barrier(
    VkImage image, VkImageLayout from, VkImageLayout to, VkAccessFlags srcAccess, VkAccessFlags dstAccess) {
    VkImageMemoryBarrier b{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER};
    b.srcAccessMask = srcAccess;
    b.dstAccessMask = dstAccess;
    b.oldLayout = from;
    b.newLayout = to;
    b.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    b.image = image;
    b.subresourceRange = kColorRange;
    return b;
}

VkPresentModeKHR chooseMirrorPresentMode(const DeviceData& data, VkSurfaceKHR surface) {
    std::uint32_t count = 0;
    data.instance->vk.GetPhysicalDeviceSurfacePresentModesKHR(data.physicalDevice, surface, &count, nullptr);
    std::vector<VkPresentModeKHR> modes(count);
    if (count > 0) {
        data.instance->vk.GetPhysicalDeviceSurfacePresentModesKHR(data.physicalDevice, surface, &count,
                                                                  modes.data());
    }
    for (VkPresentModeKHR preferred :
         {VK_PRESENT_MODE_IMMEDIATE_KHR, VK_PRESENT_MODE_MAILBOX_KHR, VK_PRESENT_MODE_FIFO_KHR}) {
        if (std::find(modes.begin(), modes.end(), preferred) != modes.end()) {
            return preferred;
        }
    }
    return VK_PRESENT_MODE_FIFO_KHR;
}

void computeMirrorDstRect(VkExtent2D src, VkExtent2D dst, bool stretch, VkRect2D& out) {
    if (stretch || src.width == 0 || src.height == 0) {
        out = {{0, 0}, dst};
        return;
    }
    const double srcAspect = static_cast<double>(src.width) / static_cast<double>(src.height);
    const double dstAspect = static_cast<double>(dst.width) / static_cast<double>(dst.height);
    std::uint32_t w = dst.width;
    std::uint32_t h = dst.height;
    if (dstAspect > srcAspect) {
        w = std::clamp(static_cast<std::uint32_t>(static_cast<double>(dst.height) * srcAspect + 0.5), 1u,
                       dst.width);
    } else if (dstAspect < srcAspect) {
        h = std::clamp(static_cast<std::uint32_t>(static_cast<double>(dst.width) / srcAspect + 0.5), 1u,
                       dst.height);
    }
    out.offset = {static_cast<std::int32_t>((dst.width - w) / 2),
                  static_cast<std::int32_t>((dst.height - h) / 2)};
    out.extent = {w, h};
}

} // namespace

void waitAllSlots(const DeviceData& data, VirtualSwapchain& sc) {
    for (Slot& s : sc.slots) {
        if (s.inFlight && s.inFlightFence) {
            data.vk.WaitForFences(data.device, 1, &s.inFlightFence, VK_TRUE, UINT64_MAX);
            data.vk.ResetFences(data.device, 1, &s.inFlightFence);
            s.inFlight = false;
        }
    }
}

void destroyMirrorLocked(const DeviceData& data, VirtualSwapchain& sc) {
    if (sc.mirrorSwapchain) {
        waitAllSlots(data, sc);
        data.vk.DestroySwapchainKHR(data.device, sc.mirrorSwapchain, nullptr);
        sc.mirrorSwapchain = VK_NULL_HANDLE;
    }
    sc.mirrorImages.clear();
    sc.mirrorExtent = {};
    sc.mirrorDirty = true;
}

bool ensureMirrorSwapchain(DeviceData& data, VirtualSwapchain& sc) {
    if (!sc.surface || surfaceHasRealSwapchain(sc.surface)) {
        return false;
    }
    if (!sc.blitChecked) {
        sc.blitChecked = true;
        VkFormatProperties fmt{};
        data.instance->vk.GetPhysicalDeviceFormatProperties(data.physicalDevice, sc.format, &fmt);
        constexpr VkFormatFeatureFlags needed = VK_FORMAT_FEATURE_BLIT_SRC_BIT |
                                                VK_FORMAT_FEATURE_BLIT_DST_BIT |
                                                VK_FORMAT_FEATURE_SAMPLED_IMAGE_FILTER_LINEAR_BIT;
        sc.blitSupported = (fmt.optimalTilingFeatures & needed) == needed;
        if (!sc.blitSupported) {
            EVR_LOG("virtual_swapchain: format %d lacks blit features; desktop mirror paused", sc.format);
        }
    }
    if (!sc.blitSupported) {
        return false;
    }
    VkSurfaceCapabilitiesKHR caps{};
    if (data.instance->vk.GetPhysicalDeviceSurfaceCapabilitiesKHR(data.physicalDevice, sc.surface, &caps) !=
        VK_SUCCESS) {
        return false;
    }
    VkExtent2D extent = caps.currentExtent;
    if (extent.width == 0xFFFFFFFFu || extent.height == 0xFFFFFFFFu) {
        extent.width = std::clamp(1280u, caps.minImageExtent.width, caps.maxImageExtent.width);
        extent.height = std::clamp(720u, caps.minImageExtent.height, caps.maxImageExtent.height);
    }
    if (extent.width == 0 || extent.height == 0) {
        destroyMirrorLocked(data, sc);
        return false;
    }
    if (sc.mirrorSwapchain && !sc.mirrorDirty && sc.mirrorExtent.width == extent.width &&
        sc.mirrorExtent.height == extent.height) {
        return true;
    }
    if ((caps.supportedUsageFlags & VK_IMAGE_USAGE_TRANSFER_DST_BIT) == 0) {
        return false;
    }
    waitAllSlots(data, sc);
    const VkSwapchainKHR oldMirror = sc.mirrorSwapchain;
    std::uint32_t imageCount = std::max(caps.minImageCount, 3u);
    if (caps.maxImageCount > 0) {
        imageCount = std::min(imageCount, caps.maxImageCount);
    }
    VkCompositeAlphaFlagBitsKHR alpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
    if (!(caps.supportedCompositeAlpha & alpha)) {
        alpha = static_cast<VkCompositeAlphaFlagBitsKHR>(caps.supportedCompositeAlpha &
                                                         (~caps.supportedCompositeAlpha + 1));
    }
    VkSwapchainCreateInfoKHR createInfo{VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR};
    createInfo.surface = sc.surface;
    createInfo.minImageCount = imageCount;
    createInfo.imageFormat = sc.format;
    createInfo.imageColorSpace = sc.colorSpace;
    createInfo.imageExtent = extent;
    createInfo.imageArrayLayers = 1;
    createInfo.imageUsage =
        VK_IMAGE_USAGE_TRANSFER_DST_BIT | (caps.supportedUsageFlags & VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT);
    createInfo.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
    createInfo.preTransform = (caps.supportedTransforms & VK_SURFACE_TRANSFORM_IDENTITY_BIT_KHR)
                                  ? VK_SURFACE_TRANSFORM_IDENTITY_BIT_KHR
                                  : caps.currentTransform;
    createInfo.compositeAlpha = alpha ? alpha : VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
    createInfo.presentMode = chooseMirrorPresentMode(data, sc.surface);
    createInfo.clipped = VK_TRUE;
    createInfo.oldSwapchain = oldMirror;

    VkSwapchainKHR created = VK_NULL_HANDLE;
    const VkResult r = data.vk.CreateSwapchainKHR(data.device, &createInfo, nullptr, &created);
    if (oldMirror) {
        data.vk.DestroySwapchainKHR(data.device, oldMirror, nullptr);
    }
    sc.mirrorSwapchain = VK_NULL_HANDLE;
    sc.mirrorImages.clear();
    if (r != VK_SUCCESS || !created) {
        sc.mirrorDirty = true;
        return false;
    }
    std::uint32_t actual = 0;
    data.vk.GetSwapchainImagesKHR(data.device, created, &actual, nullptr);
    sc.mirrorImages.resize(actual);
    if (actual > 0) {
        data.vk.GetSwapchainImagesKHR(data.device, created, &actual, sc.mirrorImages.data());
    }
    sc.mirrorSwapchain = created;
    sc.mirrorExtent = extent;
    sc.mirrorDirty = false;
    if (!sc.mirrorLogged || oldMirror) {
        sc.mirrorLogged = true;
        EVR_LOG("virtual_swapchain: desktop mirror %ux%u (%u image(s), present mode %d)", extent.width,
                extent.height, actual, static_cast<int>(createInfo.presentMode));
    }
    return true;
}

bool recordMirrorBlit(DeviceData& data, VirtualSwapchain& sc, VkCommandBuffer cb, VkImage src, VkImage dst) {
    VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    if (data.vk.ResetCommandBuffer(cb, 0) != VK_SUCCESS ||
        data.vk.BeginCommandBuffer(cb, &begin) != VK_SUCCESS) {
        return false;
    }
    const std::array<VkImageMemoryBarrier, 2> before{
        barrier(src, VK_IMAGE_LAYOUT_PRESENT_SRC_KHR, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
                VK_ACCESS_MEMORY_WRITE_BIT, VK_ACCESS_TRANSFER_READ_BIT),
        barrier(dst, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 0,
                VK_ACCESS_TRANSFER_WRITE_BIT)};
    data.vk.CmdPipelineBarrier(cb, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, 0, 0,
                               nullptr, 0, nullptr, static_cast<std::uint32_t>(before.size()), before.data());

    VkRect2D dstRect{};
    computeMirrorDstRect(sc.extent, sc.mirrorExtent, sc.stretchMirror, dstRect);
    if (dstRect.offset.x > 0 || dstRect.offset.y > 0 || dstRect.extent.width < sc.mirrorExtent.width ||
        dstRect.extent.height < sc.mirrorExtent.height) {
        const VkClearColorValue black{{0.0f, 0.0f, 0.0f, 1.0f}};
        data.vk.CmdClearColorImage(cb, dst, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &black, 1, &kColorRange);
        const VkImageMemoryBarrier afterClear =
            barrier(dst, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                    VK_ACCESS_TRANSFER_WRITE_BIT, VK_ACCESS_TRANSFER_WRITE_BIT);
        data.vk.CmdPipelineBarrier(cb, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, 0, 0,
                                   nullptr, 0, nullptr, 1, &afterClear);
    }

    VkImageBlit blit{};
    blit.srcSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
    blit.dstSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
    blit.srcOffsets[1] = {static_cast<std::int32_t>(sc.extent.width),
                          static_cast<std::int32_t>(sc.extent.height), 1};
    blit.dstOffsets[0] = {dstRect.offset.x, dstRect.offset.y, 0};
    blit.dstOffsets[1] = {dstRect.offset.x + static_cast<std::int32_t>(dstRect.extent.width),
                          dstRect.offset.y + static_cast<std::int32_t>(dstRect.extent.height), 1};
    data.vk.CmdBlitImage(cb, src, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, dst,
                         VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &blit, VK_FILTER_LINEAR);

    const std::array<VkImageMemoryBarrier, 2> after{
        barrier(src, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, VK_IMAGE_LAYOUT_PRESENT_SRC_KHR,
                VK_ACCESS_TRANSFER_READ_BIT, 0),
        barrier(dst, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_PRESENT_SRC_KHR,
                VK_ACCESS_TRANSFER_WRITE_BIT, 0)};
    data.vk.CmdPipelineBarrier(cb, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT, 0, 0,
                               nullptr, 0, nullptr, static_cast<std::uint32_t>(after.size()), after.data());
    return data.vk.EndCommandBuffer(cb) == VK_SUCCESS;
}

} // namespace evr::vkcore::virtual_swapchain_detail
