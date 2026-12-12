#include "vkcore/fsr_vk_color_clamp.hpp"

#include "vkcore/fsr_shaders_spirv.hpp"
#include "vkcore/log.hpp"

#include <array>
#include <cstddef>
#include <cstring>
#include <iterator>
#include <type_traits>

namespace evr::vkcore {

namespace {

constexpr const char* kTag = "fsr-clamp";
constexpr std::uint32_t kDescRingSize = 16;

bool formatSupported(VkFormat fmt, bool& outIsR11) {
    if (fmt == VK_FORMAT_B10G11R11_UFLOAT_PACK32) {
        outIsR11 = true;
        return true;
    }
    if (fmt == VK_FORMAT_R16G16B16A16_SFLOAT) {
        outIsR11 = false;
        return true;
    }
    return false;
}

std::uint32_t
findMemType(const VkPhysicalDeviceMemoryProperties& mp, std::uint32_t bits, VkMemoryPropertyFlags req) {
    for (std::uint32_t i = 0; i < mp.memoryTypeCount; ++i) {
        if ((bits & (1u << i)) != 0 && (mp.memoryTypes[i].propertyFlags & req) == req) {
            return i;
        }
    }
    return UINT32_MAX;
}

} // namespace

bool FsrVkColorClamp::init(const DeviceData& dev) {
    std::lock_guard lock(mutex_);
    if (ready_) {
        return true;
    }
    if (!dev.device || !dev.physicalDevice || !dev.nextGetDeviceProcAddr || !dev.instance) {
        return false;
    }
    device_ = dev.device;
    physicalDevice_ = dev.physicalDevice;
    gdpa_ = dev.nextGetDeviceProcAddr;
    dev.instance->vk.GetPhysicalDeviceMemoryProperties(physicalDevice_, &memProps_);

    const auto load = [&](auto& fn, const char* name) {
        fn = reinterpret_cast<std::remove_reference_t<decltype(fn)>>(gdpa_(device_, name));
        return fn != nullptr;
    };
    const bool ok =
        load(waitIdle_, "vkDeviceWaitIdle") && load(getImageMemReqs_, "vkGetImageMemoryRequirements") &&
        load(allocateMemory_, "vkAllocateMemory") && load(freeMemory_, "vkFreeMemory") &&
        load(createImage_, "vkCreateImage") && load(destroyImage_, "vkDestroyImage") &&
        load(bindImageMemory_, "vkBindImageMemory") && load(createImageView_, "vkCreateImageView") &&
        load(destroyImageView_, "vkDestroyImageView") && load(createSampler_, "vkCreateSampler") &&
        load(destroySampler_, "vkDestroySampler") && load(createDsl_, "vkCreateDescriptorSetLayout") &&
        load(destroyDsl_, "vkDestroyDescriptorSetLayout") &&
        load(createDescPool_, "vkCreateDescriptorPool") &&
        load(destroyDescPool_, "vkDestroyDescriptorPool") &&
        load(allocDescSets_, "vkAllocateDescriptorSets") && load(updateDescSets_, "vkUpdateDescriptorSets") &&
        load(createPipeLayout_, "vkCreatePipelineLayout") &&
        load(destroyPipeLayout_, "vkDestroyPipelineLayout") &&
        load(createShaderModule_, "vkCreateShaderModule") &&
        load(destroyShaderModule_, "vkDestroyShaderModule") &&
        load(createComputePipes_, "vkCreateComputePipelines") &&
        load(destroyPipeline_, "vkDestroyPipeline") && load(cmdPipelineBarrier_, "vkCmdPipelineBarrier") &&
        load(cmdBindPipeline_, "vkCmdBindPipeline") &&
        load(cmdBindDescriptorSets_, "vkCmdBindDescriptorSets") &&
        load(cmdPushConstants_, "vkCmdPushConstants") && load(cmdDispatch_, "vkCmdDispatch");
    if (!ok) {
        EVR_LOG("%s: missing Vulkan device function(s)", kTag);
        return false;
    }

    VkSamplerCreateInfo smpi{VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO};
    smpi.magFilter = VK_FILTER_NEAREST;
    smpi.minFilter = VK_FILTER_NEAREST;
    smpi.addressModeU = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    smpi.addressModeV = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    smpi.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    if (createSampler_(device_, &smpi, nullptr, &sampler_) != VK_SUCCESS) {
        return false;
    }

    const std::array<VkDescriptorSetLayoutBinding, 2> bindings{{
        {0, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_COMPUTE_BIT, &sampler_},
        {1, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr},
    }};
    VkDescriptorSetLayoutCreateInfo dslCi{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
    dslCi.bindingCount = static_cast<std::uint32_t>(bindings.size());
    dslCi.pBindings = bindings.data();
    if (createDsl_(device_, &dslCi, nullptr, &dsl_) != VK_SUCCESS) {
        return false;
    }

    VkPushConstantRange pcRange{VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof(std::uint32_t) * 2};
    VkPipelineLayoutCreateInfo plCi{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
    plCi.setLayoutCount = 1;
    plCi.pSetLayouts = &dsl_;
    plCi.pushConstantRangeCount = 1;
    plCi.pPushConstantRanges = &pcRange;
    if (createPipeLayout_(device_, &plCi, nullptr, &pipeLayout_) != VK_SUCCESS) {
        return false;
    }

    const auto makePipe = [&](const std::uint32_t* words, std::size_t nWords, VkPipeline& outPipe) {
        VkShaderModuleCreateInfo smCi{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};
        smCi.codeSize = nWords * sizeof(std::uint32_t);
        smCi.pCode = words;
        VkShaderModule mod = VK_NULL_HANDLE;
        if (createShaderModule_(device_, &smCi, nullptr, &mod) != VK_SUCCESS) {
            return false;
        }
        VkComputePipelineCreateInfo cpCi{VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO};
        cpCi.stage.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        cpCi.stage.stage = VK_SHADER_STAGE_COMPUTE_BIT;
        cpCi.stage.module = mod;
        cpCi.stage.pName = "main";
        cpCi.layout = pipeLayout_;
        const VkResult r = createComputePipes_(device_, VK_NULL_HANDLE, 1, &cpCi, nullptr, &outPipe);
        destroyShaderModule_(device_, mod, nullptr);
        return r == VK_SUCCESS;
    };

    if (!makePipe(kFsrColorClampR11Spirv, std::size(kFsrColorClampR11Spirv), r11Pipeline_) ||
        !makePipe(kFsrColorClampRgba16Spirv, std::size(kFsrColorClampRgba16Spirv), rgba16Pipeline_)) {
        EVR_LOG("%s: vkCreateComputePipelines failed", kTag);
        return false;
    }

    const std::array<VkDescriptorPoolSize, 2> poolSizes{{
        {VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, kDescRingSize},
        {VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, kDescRingSize},
    }};
    VkDescriptorPoolCreateInfo dpCi{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO};
    dpCi.maxSets = kDescRingSize;
    dpCi.poolSizeCount = static_cast<std::uint32_t>(poolSizes.size());
    dpCi.pPoolSizes = poolSizes.data();
    if (createDescPool_(device_, &dpCi, nullptr, &descPool_) != VK_SUCCESS) {
        return false;
    }
    std::vector<VkDescriptorSetLayout> layouts(kDescRingSize, dsl_);
    descSets_.resize(kDescRingSize, VK_NULL_HANDLE);
    VkDescriptorSetAllocateInfo dsAi{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};
    dsAi.descriptorPool = descPool_;
    dsAi.descriptorSetCount = kDescRingSize;
    dsAi.pSetLayouts = layouts.data();
    if (allocDescSets_(device_, &dsAi, descSets_.data()) != VK_SUCCESS) {
        descSets_.clear();
        return false;
    }

    ready_ = true;
    EVR_LOG("%s: Vulkan pre-dispatch ColorClamp initialized", kTag);
    return true;
}

void FsrVkColorClamp::destroyTarget(FeatureTarget& t) {
    if (t.view && destroyImageView_) {
        destroyImageView_(device_, t.view, nullptr);
    }
    if (t.image && destroyImage_) {
        destroyImage_(device_, t.image, nullptr);
    }
    if (t.memory && freeMemory_) {
        freeMemory_(device_, t.memory, nullptr);
    }
    t = {};
}

VkImageView FsrVkColorClamp::viewForInput(VkImage image, VkImageView supplied, VkFormat fmt) {
    if (supplied != VK_NULL_HANDLE) {
        return supplied;
    }
    const auto key = reinterpret_cast<std::uint64_t>(image);
    const auto it = inputViewCache_.find(key);
    if (it != inputViewCache_.end()) {
        return it->second;
    }
    VkImageViewCreateInfo vi{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
    vi.image = image;
    vi.viewType = VK_IMAGE_VIEW_TYPE_2D;
    vi.format = fmt;
    vi.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
    VkImageView view = VK_NULL_HANDLE;
    if (createImageView_(device_, &vi, nullptr, &view) != VK_SUCCESS) {
        return VK_NULL_HANDLE;
    }
    inputViewCache_[key] = view;
    return view;
}

bool FsrVkColorClamp::sanitize(std::uint32_t featureId,
                               VkCommandBuffer cb,
                               VkImage srcImage,
                               VkImageView srcView,
                               VkFormat fmt,
                               std::uint32_t width,
                               std::uint32_t height,
                               VkImage& outSanitizedImage) {
    outSanitizedImage = srcImage;
    bool isR11 = false;
    if (!ready_ || !cb || !srcImage || width == 0 || height == 0 || !formatSupported(fmt, isR11) ||
        !cmdPushConstants_) {
        return false;
    }

    std::lock_guard lock(mutex_);
    FeatureTarget& target = targets_[featureId];
    if (target.image == VK_NULL_HANDLE || target.format != fmt || target.width != width ||
        target.height != height) {
        destroyTarget(target);
        VkImageCreateInfo ci{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
        ci.imageType = VK_IMAGE_TYPE_2D;
        ci.format = fmt;
        ci.extent = {width, height, 1};
        ci.mipLevels = 1;
        ci.arrayLayers = 1;
        ci.samples = VK_SAMPLE_COUNT_1_BIT;
        ci.tiling = VK_IMAGE_TILING_OPTIMAL;
        ci.usage = VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_STORAGE_BIT;
        ci.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
        ci.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
        if (createImage_(device_, &ci, nullptr, &target.image) != VK_SUCCESS) {
            return false;
        }
        VkMemoryRequirements req{};
        getImageMemReqs_(device_, target.image, &req);
        const std::uint32_t typeIdx =
            findMemType(memProps_, req.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
        if (typeIdx == UINT32_MAX) {
            destroyTarget(target);
            return false;
        }
        VkMemoryAllocateInfo mai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
        mai.allocationSize = req.size;
        mai.memoryTypeIndex = typeIdx;
        if (allocateMemory_(device_, &mai, nullptr, &target.memory) != VK_SUCCESS ||
            bindImageMemory_(device_, target.image, target.memory, 0) != VK_SUCCESS) {
            destroyTarget(target);
            return false;
        }
        VkImageViewCreateInfo vi{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
        vi.image = target.image;
        vi.viewType = VK_IMAGE_VIEW_TYPE_2D;
        vi.format = fmt;
        vi.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
        if (createImageView_(device_, &vi, nullptr, &target.view) != VK_SUCCESS) {
            destroyTarget(target);
            return false;
        }
        target.format = fmt;
        target.width = width;
        target.height = height;
    }

    const VkImageView inView = viewForInput(srcImage, srcView, fmt);
    if (!inView) {
        return false;
    }
    const VkDescriptorSet set = descSets_[nextDesc_ % descSets_.size()];
    ++nextDesc_;

    const std::array<VkDescriptorImageInfo, 2> infos{{
        {VK_NULL_HANDLE, inView, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL},
        {VK_NULL_HANDLE, target.view, VK_IMAGE_LAYOUT_GENERAL},
    }};
    std::array<VkWriteDescriptorSet, 2> writes{};
    for (std::size_t i = 0; i < 2; ++i) {
        writes[i].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        writes[i].dstSet = set;
        writes[i].dstBinding = static_cast<std::uint32_t>(i);
        writes[i].descriptorCount = 1;
        writes[i].descriptorType =
            i == 0 ? VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER : VK_DESCRIPTOR_TYPE_STORAGE_IMAGE;
        writes[i].pImageInfo = &infos[i];
    }
    updateDescSets_(device_, static_cast<std::uint32_t>(writes.size()), writes.data(), 0, nullptr);

    VkImageMemoryBarrier toGen{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER};
    toGen.srcAccessMask = 0;
    toGen.dstAccessMask = VK_ACCESS_SHADER_WRITE_BIT;
    toGen.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    toGen.newLayout = VK_IMAGE_LAYOUT_GENERAL;
    toGen.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    toGen.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    toGen.image = target.image;
    toGen.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
    cmdPipelineBarrier_(cb, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, 0, 0,
                        nullptr, 0, nullptr, 1, &toGen);

    cmdBindPipeline_(cb, VK_PIPELINE_BIND_POINT_COMPUTE, isR11 ? r11Pipeline_ : rgba16Pipeline_);
    cmdBindDescriptorSets_(cb, VK_PIPELINE_BIND_POINT_COMPUTE, pipeLayout_, 0, 1, &set, 0, nullptr);
    const std::uint32_t pc[2] = {width, height};
    cmdPushConstants_(cb, pipeLayout_, VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof(pc), pc);
    cmdDispatch_(cb, (width + 7u) / 8u, (height + 7u) / 8u, 1u);

    VkImageMemoryBarrier toRead{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER};
    toRead.srcAccessMask = VK_ACCESS_SHADER_WRITE_BIT;
    toRead.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
    toRead.oldLayout = VK_IMAGE_LAYOUT_GENERAL;
    toRead.newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
    toRead.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    toRead.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    toRead.image = target.image;
    toRead.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
    cmdPipelineBarrier_(cb, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, 0, 0,
                        nullptr, 0, nullptr, 1, &toRead);

    outSanitizedImage = target.image;
    return true;
}

void FsrVkColorClamp::releaseFeature(std::uint32_t featureId, bool waitIdle) {
    std::lock_guard lock(mutex_);
    if (!ready_) {
        return;
    }
    if (waitIdle && waitIdle_ && device_) {
        waitIdle_(device_);
    }
    const auto it = targets_.find(featureId);
    if (it != targets_.end()) {
        destroyTarget(it->second);
        targets_.erase(it);
    }
}

void FsrVkColorClamp::shutdown() {
    std::lock_guard lock(mutex_);
    if (!device_) {
        return;
    }
    if (waitIdle_) {
        waitIdle_(device_);
    }
    for (auto& [id, t] : targets_) {
        destroyTarget(t);
    }
    targets_.clear();
    for (auto& [img, v] : inputViewCache_) {
        if (v && destroyImageView_) {
            destroyImageView_(device_, v, nullptr);
        }
    }
    inputViewCache_.clear();
    if (descPool_ && destroyDescPool_) {
        destroyDescPool_(device_, descPool_, nullptr);
        descPool_ = VK_NULL_HANDLE;
    }
    descSets_.clear();
    if (r11Pipeline_ && destroyPipeline_) {
        destroyPipeline_(device_, r11Pipeline_, nullptr);
        r11Pipeline_ = VK_NULL_HANDLE;
    }
    if (rgba16Pipeline_ && destroyPipeline_) {
        destroyPipeline_(device_, rgba16Pipeline_, nullptr);
        rgba16Pipeline_ = VK_NULL_HANDLE;
    }
    if (pipeLayout_ && destroyPipeLayout_) {
        destroyPipeLayout_(device_, pipeLayout_, nullptr);
        pipeLayout_ = VK_NULL_HANDLE;
    }
    if (dsl_ && destroyDsl_) {
        destroyDsl_(device_, dsl_, nullptr);
        dsl_ = VK_NULL_HANDLE;
    }
    if (sampler_ && destroySampler_) {
        destroySampler_(device_, sampler_, nullptr);
        sampler_ = VK_NULL_HANDLE;
    }
    ready_ = false;
    device_ = VK_NULL_HANDLE;
}

} // namespace evr::vkcore
