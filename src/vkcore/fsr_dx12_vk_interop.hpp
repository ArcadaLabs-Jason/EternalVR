#pragma once

// Vulkan side of the Vulkan-to-DX12 FSR 4 bridge.
// Imports shared D3D12 textures and timeline fence into Vulkan, and records clean-room compute
// passes that sanitize HDR inputs (ColorClamp) and copy upscaled outputs back to the game.

#include "vkcore/dispatch.hpp"
#include "vkcore/fsr_dx12_bridge.hpp"

#include <array>
#include <cstdint>
#include <mutex>
#include <unordered_map>
#include <vector>

namespace evr::vkcore {

class FsrDx12VkInterop {
public:
    struct PrepInputs {
        VkImage colorImage = VK_NULL_HANDLE;
        VkImageView colorView = VK_NULL_HANDLE;
        VkFormat colorFormat = VK_FORMAT_UNDEFINED;
        VkImage depthImage = VK_NULL_HANDLE;
        VkImageView depthView = VK_NULL_HANDLE;
        VkFormat depthFormat = VK_FORMAT_UNDEFINED;
        VkImage mvImage = VK_NULL_HANDLE;
        VkImageView mvView = VK_NULL_HANDLE;
        VkFormat mvFormat = VK_FORMAT_UNDEFINED;
        std::uint32_t renderW = 0;
        std::uint32_t renderH = 0;
        std::uint32_t mvW = 0;
        std::uint32_t mvH = 0;
        bool clampColor = true;
    };

    struct CopyOutInputs {
        VkImage outputImage = VK_NULL_HANDLE;
        VkImageView outputView = VK_NULL_HANDLE;
        VkFormat outputFormat = VK_FORMAT_UNDEFINED;
        std::uint32_t outW = 0;
        std::uint32_t outH = 0;
    };

    bool init(const DeviceData& dev);
    void shutdown();

    bool isReady() const { return ready_; }
    VkSemaphore timelineSemaphore() const { return timeline_; }

    // Imports shared D3D12 slot handles (closes all NT handles in `slotSet` on success or failure).
    bool importSlots(const FsrDx12SlotSet& slotSet);

    // Selects the next interop slot and descriptor ring index; outputs any in-flight timeline value
    // that the GPU queue must wait on before overwriting this slot.
    void acquireSlotForDispatch(std::uint32_t& outSlotIndex,
                                std::uint32_t& outDescIndex,
                                std::uint64_t& outPrevSlotDoneVal);

    void markSlotDoneValue(std::uint32_t slotIndex, std::uint64_t doneVal);

    bool recordPrepare(VkCommandBuffer cb,
                       std::uint32_t queueFamily,
                       std::uint32_t slotIndex,
                       std::uint32_t descIndex,
                       const PrepInputs& in);

    bool recordCopyOut(VkCommandBuffer cb,
                       std::uint32_t queueFamily,
                       std::uint32_t slotIndex,
                       std::uint32_t descIndex,
                       const CopyOutInputs& out);

private:
    struct ImportedTex {
        VkImage image = VK_NULL_HANDLE;
        VkDeviceMemory memory = VK_NULL_HANDLE;
        VkImageView view = VK_NULL_HANDLE;
        std::uint32_t width = 0;
        std::uint32_t height = 0;
    };

    struct Slot {
        ImportedTex color;
        ImportedTex depth;
        ImportedTex mv;
        ImportedTex output;
        bool initialized = false;
        std::uint64_t lastDoneVal = 0;
    };

    void destroyImportedTex(ImportedTex& tex);
    void destroySlots();
    bool importTexture(
        HANDLE handle, VkFormat format, std::uint32_t width, std::uint32_t height, ImportedTex& out);
    VkImageView getOrCreateView(VkImage img, VkImageView supplied, VkFormat fmt, VkImageAspectFlags aspect);

    std::mutex mutex_;
    bool ready_ = false;
    VkDevice device_ = VK_NULL_HANDLE;
    VkPhysicalDevice physicalDevice_ = VK_NULL_HANDLE;
    VkPhysicalDeviceMemoryProperties memProps_{};
    InstanceDispatch ivk_{};

    PFN_vkDeviceWaitIdle waitIdle_ = nullptr;
    PFN_vkCreateImage createImage_ = nullptr;
    PFN_vkDestroyImage destroyImage_ = nullptr;
    PFN_vkGetImageMemoryRequirements getImageMemReqs_ = nullptr;
    PFN_vkGetMemoryWin32HandlePropertiesKHR getWin32HandleProps_ = nullptr;
    PFN_vkAllocateMemory allocateMemory_ = nullptr;
    PFN_vkFreeMemory freeMemory_ = nullptr;
    PFN_vkBindImageMemory bindImageMemory_ = nullptr;
    PFN_vkCreateImageView createImageView_ = nullptr;
    PFN_vkDestroyImageView destroyImageView_ = nullptr;
    PFN_vkCreateSemaphore createSemaphore_ = nullptr;
    PFN_vkDestroySemaphore destroySemaphore_ = nullptr;
    PFN_vkImportSemaphoreWin32HandleKHR importSemWin32_ = nullptr;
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

    VkSemaphore timeline_ = VK_NULL_HANDLE;
    VkSampler sampler_ = VK_NULL_HANDLE;
    VkDescriptorSetLayout prepDsl_ = VK_NULL_HANDLE;
    VkDescriptorSetLayout copyDsl_ = VK_NULL_HANDLE;
    VkPipelineLayout prepPipeLayout_ = VK_NULL_HANDLE;
    VkPipelineLayout copyPipeLayout_ = VK_NULL_HANDLE;
    VkPipeline prepPipeline_ = VK_NULL_HANDLE;
    VkPipeline copyOutR11Pipeline_ = VK_NULL_HANDLE;
    VkPipeline copyOutRgba16Pipeline_ = VK_NULL_HANDLE;
    VkDescriptorPool descPool_ = VK_NULL_HANDLE;

    std::vector<VkDescriptorSet> prepSets_;
    std::vector<VkDescriptorSet> copySets_;
    std::array<Slot, kFsrDx12InteropSlots> slots_{};
    std::uint32_t nextSlot_ = 0;
    std::uint32_t nextDesc_ = 0;
    std::unordered_map<std::uint64_t, VkImageView> viewCache_;
};

} // namespace evr::vkcore
