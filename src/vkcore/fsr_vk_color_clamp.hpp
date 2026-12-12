#pragma once

// Clean-room pre-dispatch NaN/Inf color sanitization compute pass for native Vulkan FSR 4 INT8.
// Prevents +Inf / NaN texels in B10G11R11_UFLOAT / RGBA16F HDR color buffers from poisoning FSR 4 INT8
// temporal history across the frame (issue diagnosed with reference to OptiScaler; code is clean-room).

#include "vkcore/dispatch.hpp"

#include <cstddef>
#include <cstdint>
#include <mutex>
#include <unordered_map>
#include <vector>

namespace evr::vkcore {

class FsrVkColorClamp {
public:
    bool init(const DeviceData& dev);
    void shutdown();

    // Allocates (or reuses) a sanitized image for `featureId` matching (fmt, width, height), records
    // the sanitization dispatch into `cb`, and outputs `outSanitizedImage` in SHADER_READ_ONLY_OPTIMAL.
    // Returns false cleanly on unsupported format or allocation failure (caller falls back to src).
    bool sanitize(std::uint32_t featureId,
                  VkCommandBuffer cb,
                  VkImage srcImage,
                  VkImageView srcView,
                  VkFormat fmt,
                  std::uint32_t width,
                  std::uint32_t height,
                  VkImage& outSanitizedImage);

    void releaseFeature(std::uint32_t featureId, bool waitIdle = true);

private:
    struct FeatureTarget {
        VkFormat format = VK_FORMAT_UNDEFINED;
        std::uint32_t width = 0;
        std::uint32_t height = 0;
        VkImage image = VK_NULL_HANDLE;
        VkDeviceMemory memory = VK_NULL_HANDLE;
        VkImageView view = VK_NULL_HANDLE;
    };

    void destroyTarget(FeatureTarget& t);
    VkImageView viewForInput(VkImage image, VkImageView supplied, VkFormat fmt);

    std::mutex mutex_;
    bool ready_ = false;
    VkDevice device_ = VK_NULL_HANDLE;
    VkPhysicalDevice physicalDevice_ = VK_NULL_HANDLE;
    VkPhysicalDeviceMemoryProperties memProps_{};

    PFN_vkGetDeviceProcAddr gdpa_ = nullptr;
    PFN_vkDeviceWaitIdle waitIdle_ = nullptr;
    PFN_vkGetImageMemoryRequirements getImageMemReqs_ = nullptr;
    PFN_vkAllocateMemory allocateMemory_ = nullptr;
    PFN_vkFreeMemory freeMemory_ = nullptr;
    PFN_vkCreateImage createImage_ = nullptr;
    PFN_vkDestroyImage destroyImage_ = nullptr;
    PFN_vkBindImageMemory bindImageMemory_ = nullptr;
    PFN_vkCreateImageView createImageView_ = nullptr;
    PFN_vkDestroyImageView destroyImageView_ = nullptr;
    PFN_vkCreateSampler createSampler_ = nullptr;
    PFN_vkDestroySampler destroySampler_ = nullptr;
    PFN_vkCreateDescriptorSetLayout createDsl_ = nullptr;
    PFN_vkDestroyDescriptorSetLayout destroyDsl_ = nullptr;
    PFN_vkCreateDescriptorPool createDescPool_ = nullptr;
    PFN_vkDestroyDescriptorPool destroyDescPool_ = nullptr;
    PFN_vkAllocateDescriptorSets allocDescSets_ = nullptr;
    PFN_vkUpdateDescriptorSets updateDescSets_ = nullptr;
    PFN_vkCreatePipelineLayout createPipeLayout_ = nullptr;
    PFN_vkDestroyPipelineLayout destroyPipeLayout_ = nullptr;
    PFN_vkCreateShaderModule createShaderModule_ = nullptr;
    PFN_vkDestroyShaderModule destroyShaderModule_ = nullptr;
    PFN_vkCreateComputePipelines createComputePipes_ = nullptr;
    PFN_vkDestroyPipeline destroyPipeline_ = nullptr;
    PFN_vkCmdPipelineBarrier cmdPipelineBarrier_ = nullptr;
    PFN_vkCmdBindPipeline cmdBindPipeline_ = nullptr;
    PFN_vkCmdBindDescriptorSets cmdBindDescriptorSets_ = nullptr;
    PFN_vkCmdPushConstants cmdPushConstants_ = nullptr;
    PFN_vkCmdDispatch cmdDispatch_ = nullptr;

    VkSampler sampler_ = VK_NULL_HANDLE;
    VkDescriptorSetLayout dsl_ = VK_NULL_HANDLE;
    VkPipelineLayout pipeLayout_ = VK_NULL_HANDLE;
    VkPipeline r11Pipeline_ = VK_NULL_HANDLE;
    VkPipeline rgba16Pipeline_ = VK_NULL_HANDLE;
    VkDescriptorPool descPool_ = VK_NULL_HANDLE;
    std::vector<VkDescriptorSet> descSets_;
    std::size_t nextDesc_ = 0;

    std::unordered_map<std::uint32_t, FeatureTarget> targets_;
    std::unordered_map<std::uint64_t, VkImageView> inputViewCache_;
};

} // namespace evr::vkcore
