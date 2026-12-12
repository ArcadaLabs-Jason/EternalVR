#include "vkcore/fsr_dx12_vk_interop.hpp"

#include "vkcore/fsr_shaders_spirv.hpp"
#include "vkcore/log.hpp"

#include <algorithm>
#include <cstddef>
#include <iterator>
#include <type_traits>

namespace evr::vkcore {

namespace {

constexpr const char* kTag = "fsr-interop";
constexpr std::uint32_t kDescRingSize = 32;

std::uint32_t
findMemType(const VkPhysicalDeviceMemoryProperties& mp, std::uint32_t bits, VkMemoryPropertyFlags req) {
    for (std::uint32_t i = 0; i < mp.memoryTypeCount; ++i) {
        if ((bits & (1u << i)) != 0 && (mp.memoryTypes[i].propertyFlags & req) == req) {
            return i;
        }
    }
    for (std::uint32_t i = 0; i < mp.memoryTypeCount; ++i) {
        if ((bits & (1u << i)) != 0) {
            return i;
        }
    }
    return UINT32_MAX;
}

void closeSlotSetHandles(const FsrDx12SlotSet& s) {
    if (s.fenceHandle) {
        CloseHandle(s.fenceHandle);
    }
    for (const auto& slot : s.slots) {
        if (slot.color)
            CloseHandle(slot.color);
        if (slot.depth)
            CloseHandle(slot.depth);
        if (slot.mv)
            CloseHandle(slot.mv);
        if (slot.output)
            CloseHandle(slot.output);
    }
}

VkImageMemoryBarrier imgBar(VkImage img,
                            VkImageLayout oldLayout,
                            VkImageLayout newLayout,
                            VkAccessFlags srcAccess,
                            VkAccessFlags dstAccess,
                            std::uint32_t srcFamily,
                            std::uint32_t dstFamily) {
    VkImageMemoryBarrier b{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER};
    b.srcAccessMask = srcAccess;
    b.dstAccessMask = dstAccess;
    b.oldLayout = oldLayout;
    b.newLayout = newLayout;
    b.srcQueueFamilyIndex = srcFamily;
    b.dstQueueFamilyIndex = dstFamily;
    b.image = img;
    b.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
    return b;
}

} // namespace

bool FsrDx12VkInterop::init(const DeviceData& dev) {
    std::lock_guard lock(mutex_);
    if (ready_) {
        return true;
    }
    if (!dev.device || !dev.physicalDevice || !dev.nextGetDeviceProcAddr || !dev.instance) {
        return false;
    }
    device_ = dev.device;
    physicalDevice_ = dev.physicalDevice;
    ivk_ = dev.instance->vk;
    ivk_.GetPhysicalDeviceMemoryProperties(physicalDevice_, &memProps_);

    const PFN_vkGetDeviceProcAddr gdpa = dev.nextGetDeviceProcAddr;
    const auto load = [&](auto& fn, const char* name) {
        fn = reinterpret_cast<std::remove_reference_t<decltype(fn)>>(gdpa(device_, name));
        return fn != nullptr;
    };
    const bool loaded =
        load(waitIdle_, "vkDeviceWaitIdle") && load(createImage_, "vkCreateImage") &&
        load(destroyImage_, "vkDestroyImage") && load(getImageMemReqs_, "vkGetImageMemoryRequirements") &&
        load(getWin32HandleProps_, "vkGetMemoryWin32HandlePropertiesKHR") &&
        load(allocateMemory_, "vkAllocateMemory") && load(freeMemory_, "vkFreeMemory") &&
        load(bindImageMemory_, "vkBindImageMemory") && load(createImageView_, "vkCreateImageView") &&
        load(destroyImageView_, "vkDestroyImageView") && load(createSemaphore_, "vkCreateSemaphore") &&
        load(destroySemaphore_, "vkDestroySemaphore") &&
        load(importSemWin32_, "vkImportSemaphoreWin32HandleKHR") && load(createSampler_, "vkCreateSampler") &&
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
    if (!loaded) {
        EVR_LOG("%s: missing required Vulkan entry point(s)", kTag);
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

    const std::array<VkDescriptorSetLayoutBinding, 6> prepB{{
        {0, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_COMPUTE_BIT, &sampler_},
        {1, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_COMPUTE_BIT, &sampler_},
        {2, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_COMPUTE_BIT, &sampler_},
        {3, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr},
        {4, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr},
        {5, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr},
    }};
    VkDescriptorSetLayoutCreateInfo prepDslCi{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
    prepDslCi.bindingCount = static_cast<std::uint32_t>(prepB.size());
    prepDslCi.pBindings = prepB.data();

    const std::array<VkDescriptorSetLayoutBinding, 2> copyB{{
        {0, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_COMPUTE_BIT, &sampler_},
        {1, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr},
    }};
    VkDescriptorSetLayoutCreateInfo copyDslCi{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
    copyDslCi.bindingCount = static_cast<std::uint32_t>(copyB.size());
    copyDslCi.pBindings = copyB.data();

    if (createDsl_(device_, &prepDslCi, nullptr, &prepDsl_) != VK_SUCCESS ||
        createDsl_(device_, &copyDslCi, nullptr, &copyDsl_) != VK_SUCCESS) {
        return false;
    }

    const auto mkLayout = [&](VkDescriptorSetLayout dsl, std::uint32_t pcBytes, VkPipelineLayout& plOut) {
        VkPushConstantRange pc{VK_SHADER_STAGE_COMPUTE_BIT, 0, pcBytes};
        VkPipelineLayoutCreateInfo pli{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
        pli.setLayoutCount = 1;
        pli.pSetLayouts = &dsl;
        pli.pushConstantRangeCount = 1;
        pli.pPushConstantRanges = &pc;
        return createPipeLayout_(device_, &pli, nullptr, &plOut) == VK_SUCCESS;
    };
    if (!mkLayout(prepDsl_, sizeof(std::uint32_t) * 5, prepPipeLayout_) ||
        !mkLayout(copyDsl_, sizeof(std::uint32_t) * 2, copyPipeLayout_)) {
        return false;
    }

    const auto mkPipe = [&](const std::uint32_t* words, std::size_t nWords, VkPipelineLayout pl,
                            VkPipeline& outPipe) {
        VkShaderModuleCreateInfo smi{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};
        smi.codeSize = nWords * sizeof(std::uint32_t);
        smi.pCode = words;
        VkShaderModule sm = VK_NULL_HANDLE;
        if (createShaderModule_(device_, &smi, nullptr, &sm) != VK_SUCCESS) {
            return false;
        }
        VkComputePipelineCreateInfo cpi{VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO};
        cpi.stage.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        cpi.stage.stage = VK_SHADER_STAGE_COMPUTE_BIT;
        cpi.stage.module = sm;
        cpi.stage.pName = "main";
        cpi.layout = pl;
        const VkResult r = createComputePipes_(device_, VK_NULL_HANDLE, 1, &cpi, nullptr, &outPipe);
        destroyShaderModule_(device_, sm, nullptr);
        return r == VK_SUCCESS;
    };
    if (!mkPipe(kFsrPrepR11Spirv, std::size(kFsrPrepR11Spirv), prepPipeLayout_, prepPipeline_) ||
        !mkPipe(kFsrCopyOutR11Spirv, std::size(kFsrCopyOutR11Spirv), copyPipeLayout_, copyOutR11Pipeline_) ||
        !mkPipe(kFsrCopyOutRgba16Spirv, std::size(kFsrCopyOutRgba16Spirv), copyPipeLayout_,
                copyOutRgba16Pipeline_)) {
        EVR_LOG("%s: compute pipeline creation failed", kTag);
        return false;
    }

    const std::array<VkDescriptorPoolSize, 2> poolSizes{{
        {VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, kDescRingSize * 4},
        {VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, kDescRingSize * 4},
    }};
    VkDescriptorPoolCreateInfo dpi{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO};
    dpi.maxSets = kDescRingSize * 2;
    dpi.poolSizeCount = static_cast<std::uint32_t>(poolSizes.size());
    dpi.pPoolSizes = poolSizes.data();
    if (createDescPool_(device_, &dpi, nullptr, &descPool_) != VK_SUCCESS) {
        return false;
    }
    prepSets_.resize(kDescRingSize, VK_NULL_HANDLE);
    copySets_.resize(kDescRingSize, VK_NULL_HANDLE);
    std::vector<VkDescriptorSetLayout> prepLayouts(kDescRingSize, prepDsl_);
    std::vector<VkDescriptorSetLayout> copyLayouts(kDescRingSize, copyDsl_);
    VkDescriptorSetAllocateInfo dsai{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};
    dsai.descriptorPool = descPool_;
    dsai.descriptorSetCount = kDescRingSize;
    dsai.pSetLayouts = prepLayouts.data();
    if (allocDescSets_(device_, &dsai, prepSets_.data()) != VK_SUCCESS) {
        return false;
    }
    dsai.pSetLayouts = copyLayouts.data();
    if (allocDescSets_(device_, &dsai, copySets_.data()) != VK_SUCCESS) {
        return false;
    }

    ready_ = true;
    EVR_LOG("%s: Vulkan interop compute pipeline initialized", kTag);
    return true;
}

void FsrDx12VkInterop::destroyImportedTex(ImportedTex& tex) {
    if (tex.view && destroyImageView_) {
        destroyImageView_(device_, tex.view, nullptr);
    }
    if (tex.image && destroyImage_) {
        destroyImage_(device_, tex.image, nullptr);
    }
    if (tex.memory && freeMemory_) {
        freeMemory_(device_, tex.memory, nullptr);
    }
    tex = {};
}

void FsrDx12VkInterop::destroySlots() {
    for (Slot& s : slots_) {
        destroyImportedTex(s.color);
        destroyImportedTex(s.depth);
        destroyImportedTex(s.mv);
        destroyImportedTex(s.output);
        s.initialized = false;
        s.lastDoneVal = 0;
    }
}

bool FsrDx12VkInterop::importTexture(
    HANDLE handle, VkFormat format, std::uint32_t width, std::uint32_t height, ImportedTex& out) {
    if (!handle || width == 0 || height == 0)
        return false;
    VkExternalMemoryImageCreateInfo emi{VK_STRUCTURE_TYPE_EXTERNAL_MEMORY_IMAGE_CREATE_INFO};
    emi.handleTypes = VK_EXTERNAL_MEMORY_HANDLE_TYPE_D3D12_RESOURCE_BIT;
    VkImageCreateInfo ci{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO, &emi};
    ci.imageType = VK_IMAGE_TYPE_2D;
    ci.format = format;
    ci.extent = {width, height, 1};
    ci.mipLevels = 1;
    ci.arrayLayers = 1;
    ci.samples = VK_SAMPLE_COUNT_1_BIT;
    ci.tiling = VK_IMAGE_TILING_OPTIMAL;
    ci.usage = VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_STORAGE_BIT;
    ci.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    ci.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    if (createImage_(device_, &ci, nullptr, &out.image) != VK_SUCCESS) {
        return false;
    }
    VkMemoryRequirements req{};
    getImageMemReqs_(device_, out.image, &req);
    VkMemoryWin32HandlePropertiesKHR hProps{VK_STRUCTURE_TYPE_MEMORY_WIN32_HANDLE_PROPERTIES_KHR};
    if (getWin32HandleProps_(device_, VK_EXTERNAL_MEMORY_HANDLE_TYPE_D3D12_RESOURCE_BIT, handle, &hProps) !=
        VK_SUCCESS) {
        destroyImportedTex(out);
        return false;
    }
    const std::uint32_t typeIdx = findMemType(memProps_, req.memoryTypeBits & hProps.memoryTypeBits,
                                              VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
    if (typeIdx == UINT32_MAX) {
        destroyImportedTex(out);
        return false;
    }
    VkMemoryDedicatedAllocateInfo dai{VK_STRUCTURE_TYPE_MEMORY_DEDICATED_ALLOCATE_INFO};
    dai.image = out.image;
    VkImportMemoryWin32HandleInfoKHR imp{VK_STRUCTURE_TYPE_IMPORT_MEMORY_WIN32_HANDLE_INFO_KHR, &dai};
    imp.handleType = VK_EXTERNAL_MEMORY_HANDLE_TYPE_D3D12_RESOURCE_BIT;
    imp.handle = handle;
    VkMemoryAllocateInfo mai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO, &imp};
    mai.allocationSize = req.size;
    mai.memoryTypeIndex = typeIdx;
    if (allocateMemory_(device_, &mai, nullptr, &out.memory) != VK_SUCCESS ||
        bindImageMemory_(device_, out.image, out.memory, 0) != VK_SUCCESS) {
        destroyImportedTex(out);
        return false;
    }
    VkImageViewCreateInfo vi{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
    vi.image = out.image;
    vi.viewType = VK_IMAGE_VIEW_TYPE_2D;
    vi.format = format;
    vi.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
    if (createImageView_(device_, &vi, nullptr, &out.view) != VK_SUCCESS) {
        destroyImportedTex(out);
        return false;
    }
    out.width = width;
    out.height = height;
    return true;
}

bool FsrDx12VkInterop::importSlots(const FsrDx12SlotSet& slotSet) {
    std::lock_guard lock(mutex_);
    if (!ready_) {
        closeSlotSetHandles(slotSet);
        return false;
    }
    if (waitIdle_) {
        waitIdle_(device_);
    }
    destroySlots();

    bool ok = true;
    if (!timeline_) {
        if (!slotSet.fenceHandle) {
            ok = false;
        } else {
            VkSemaphoreTypeCreateInfo stci{VK_STRUCTURE_TYPE_SEMAPHORE_TYPE_CREATE_INFO};
            stci.semaphoreType = VK_SEMAPHORE_TYPE_TIMELINE;
            VkSemaphoreCreateInfo sci{VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO, &stci};
            if (createSemaphore_(device_, &sci, nullptr, &timeline_) == VK_SUCCESS) {
                VkImportSemaphoreWin32HandleInfoKHR isem{
                    VK_STRUCTURE_TYPE_IMPORT_SEMAPHORE_WIN32_HANDLE_INFO_KHR};
                isem.semaphore = timeline_;
                isem.handleType = VK_EXTERNAL_SEMAPHORE_HANDLE_TYPE_D3D12_FENCE_BIT;
                isem.handle = slotSet.fenceHandle;
                ok = (importSemWin32_(device_, &isem) == VK_SUCCESS);
            } else {
                ok = false;
            }
        }
    }

    for (std::uint32_t i = 0; i < kFsrDx12InteropSlots && ok; ++i) {
        const auto& h = slotSet.slots[i];
        Slot& s = slots_[i];
        ok = importTexture(h.color, VK_FORMAT_B10G11R11_UFLOAT_PACK32, slotSet.renderW, slotSet.renderH,
                           s.color) &&
             importTexture(h.depth, VK_FORMAT_R32_SFLOAT, slotSet.renderW, slotSet.renderH, s.depth) &&
             importTexture(h.mv, VK_FORMAT_R16G16_SFLOAT, slotSet.mvW, slotSet.mvH, s.mv) &&
             importTexture(h.output, VK_FORMAT_B10G11R11_UFLOAT_PACK32, slotSet.outW, slotSet.outH, s.output);
    }

    closeSlotSetHandles(slotSet);
    if (!ok) {
        EVR_LOG("%s: Vulkan import of shared DX12 slots/fence failed", kTag);
        destroySlots();
        return false;
    }
    EVR_LOG("%s: imported %u shared DX12 slots into Vulkan (%ux%u -> %ux%u)", kTag, kFsrDx12InteropSlots,
            slotSet.renderW, slotSet.renderH, slotSet.outW, slotSet.outH);
    return true;
}

void FsrDx12VkInterop::acquireSlotForDispatch(std::uint32_t& outSlotIndex,
                                              std::uint32_t& outDescIndex,
                                              std::uint64_t& outPrevSlotDoneVal) {
    std::lock_guard lock(mutex_);
    outSlotIndex = nextSlot_++ % kFsrDx12InteropSlots;
    outDescIndex = nextDesc_++ % kDescRingSize;
    outPrevSlotDoneVal = slots_[outSlotIndex].lastDoneVal;
}

void FsrDx12VkInterop::markSlotDoneValue(std::uint32_t slotIndex, std::uint64_t doneVal) {
    std::lock_guard lock(mutex_);
    if (slotIndex < kFsrDx12InteropSlots && doneVal > slots_[slotIndex].lastDoneVal) {
        slots_[slotIndex].lastDoneVal = doneVal;
    }
}

VkImageView FsrDx12VkInterop::getOrCreateView(VkImage img,
                                              VkImageView supplied,
                                              VkFormat fmt,
                                              VkImageAspectFlags aspect) {
    if (supplied != VK_NULL_HANDLE) {
        return supplied;
    }
    const std::uint64_t key =
        reinterpret_cast<std::uint64_t>(img) ^ (static_cast<std::uint64_t>(aspect) << 60);
    const auto it = viewCache_.find(key);
    if (it != viewCache_.end()) {
        return it->second;
    }
    VkImageViewCreateInfo vi{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
    vi.image = img;
    vi.viewType = VK_IMAGE_VIEW_TYPE_2D;
    vi.format = fmt;
    vi.subresourceRange = {aspect, 0, 1, 0, 1};
    VkImageView v = VK_NULL_HANDLE;
    if (createImageView_(device_, &vi, nullptr, &v) != VK_SUCCESS) {
        return VK_NULL_HANDLE;
    }
    viewCache_[key] = v;
    return v;
}

bool FsrDx12VkInterop::recordPrepare(VkCommandBuffer cb,
                                     std::uint32_t queueFamily,
                                     std::uint32_t slotIndex,
                                     std::uint32_t descIndex,
                                     const PrepInputs& in) {
    std::lock_guard lock(mutex_);
    if (!ready_ || slotIndex >= kFsrDx12InteropSlots || descIndex >= prepSets_.size()) {
        return false;
    }
    Slot& s = slots_[slotIndex];
    if (!s.color.image || !s.depth.image || !s.mv.image || !s.output.image) {
        return false;
    }
    const VkImageView vC =
        getOrCreateView(in.colorImage, in.colorView, in.colorFormat, VK_IMAGE_ASPECT_COLOR_BIT);
    const VkImageView vD =
        getOrCreateView(in.depthImage, in.depthView, in.depthFormat, VK_IMAGE_ASPECT_DEPTH_BIT);
    const VkImageView vM = getOrCreateView(in.mvImage, in.mvView, in.mvFormat, VK_IMAGE_ASPECT_COLOR_BIT);
    if (!vC || !vD || !vM) {
        return false;
    }

    const VkImageLayout initOld = s.initialized ? VK_IMAGE_LAYOUT_GENERAL : VK_IMAGE_LAYOUT_UNDEFINED;
    const std::array<VkImageMemoryBarrier, 4> acq{{
        imgBar(s.color.image, initOld, VK_IMAGE_LAYOUT_GENERAL, 0, VK_ACCESS_SHADER_WRITE_BIT,
               VK_QUEUE_FAMILY_EXTERNAL, queueFamily),
        imgBar(s.depth.image, initOld, VK_IMAGE_LAYOUT_GENERAL, 0, VK_ACCESS_SHADER_WRITE_BIT,
               VK_QUEUE_FAMILY_EXTERNAL, queueFamily),
        imgBar(s.mv.image, initOld, VK_IMAGE_LAYOUT_GENERAL, 0, VK_ACCESS_SHADER_WRITE_BIT,
               VK_QUEUE_FAMILY_EXTERNAL, queueFamily),
        imgBar(s.output.image, initOld, VK_IMAGE_LAYOUT_GENERAL, 0, VK_ACCESS_SHADER_WRITE_BIT,
               VK_QUEUE_FAMILY_EXTERNAL, queueFamily),
    }};
    cmdPipelineBarrier_(cb, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, 0, 0,
                        nullptr, 0, nullptr, s.initialized ? 3u : 4u, acq.data());

    const VkDescriptorSet set = prepSets_[descIndex];
    const std::array<VkDescriptorImageInfo, 6> infos{{
        {VK_NULL_HANDLE, vC, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL},
        {VK_NULL_HANDLE, vD, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL},
        {VK_NULL_HANDLE, vM, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL},
        {VK_NULL_HANDLE, s.color.view, VK_IMAGE_LAYOUT_GENERAL},
        {VK_NULL_HANDLE, s.depth.view, VK_IMAGE_LAYOUT_GENERAL},
        {VK_NULL_HANDLE, s.mv.view, VK_IMAGE_LAYOUT_GENERAL},
    }};
    std::array<VkWriteDescriptorSet, 6> w{};
    for (std::uint32_t i = 0; i < 6; ++i) {
        w[i].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        w[i].dstSet = set;
        w[i].dstBinding = i;
        w[i].descriptorCount = 1;
        w[i].descriptorType =
            i < 3 ? VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER : VK_DESCRIPTOR_TYPE_STORAGE_IMAGE;
        w[i].pImageInfo = &infos[i];
    }
    updateDescSets_(device_, 6, w.data(), 0, nullptr);

    cmdBindPipeline_(cb, VK_PIPELINE_BIND_POINT_COMPUTE, prepPipeline_);
    cmdBindDescriptorSets_(cb, VK_PIPELINE_BIND_POINT_COMPUTE, prepPipeLayout_, 0, 1, &set, 0, nullptr);
    const std::uint32_t pc[5] = {in.renderW, in.renderH, in.mvW, in.mvH, in.clampColor ? 1u : 0u};
    cmdPushConstants_(cb, prepPipeLayout_, VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof(pc), pc);
    const std::uint32_t gx = (std::max(in.renderW, in.mvW) + 7u) / 8u;
    const std::uint32_t gy = (std::max(in.renderH, in.mvH) + 7u) / 8u;
    cmdDispatch_(cb, gx, gy, 1u);

    const std::array<VkImageMemoryBarrier, 4> rel{{
        imgBar(s.color.image, VK_IMAGE_LAYOUT_GENERAL, VK_IMAGE_LAYOUT_GENERAL, VK_ACCESS_SHADER_WRITE_BIT, 0,
               queueFamily, VK_QUEUE_FAMILY_EXTERNAL),
        imgBar(s.depth.image, VK_IMAGE_LAYOUT_GENERAL, VK_IMAGE_LAYOUT_GENERAL, VK_ACCESS_SHADER_WRITE_BIT, 0,
               queueFamily, VK_QUEUE_FAMILY_EXTERNAL),
        imgBar(s.mv.image, VK_IMAGE_LAYOUT_GENERAL, VK_IMAGE_LAYOUT_GENERAL, VK_ACCESS_SHADER_WRITE_BIT, 0,
               queueFamily, VK_QUEUE_FAMILY_EXTERNAL),
        imgBar(s.output.image, VK_IMAGE_LAYOUT_GENERAL, VK_IMAGE_LAYOUT_GENERAL, 0, 0, queueFamily,
               VK_QUEUE_FAMILY_EXTERNAL),
    }};
    cmdPipelineBarrier_(cb, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT, 0, 0,
                        nullptr, 0, nullptr, s.initialized ? 3u : 4u, rel.data());
    s.initialized = true;
    return true;
}

bool FsrDx12VkInterop::recordCopyOut(VkCommandBuffer cb,
                                     std::uint32_t queueFamily,
                                     std::uint32_t slotIndex,
                                     std::uint32_t descIndex,
                                     const CopyOutInputs& out) {
    std::lock_guard lock(mutex_);
    if (!ready_ || slotIndex >= kFsrDx12InteropSlots || descIndex >= copySets_.size()) {
        return false;
    }
    Slot& s = slots_[slotIndex];
    if (!s.output.image) {
        return false;
    }
    VkPipeline pipe = VK_NULL_HANDLE;
    if (out.outputFormat == VK_FORMAT_B10G11R11_UFLOAT_PACK32) {
        pipe = copyOutR11Pipeline_;
    } else if (out.outputFormat == VK_FORMAT_R16G16B16A16_SFLOAT) {
        pipe = copyOutRgba16Pipeline_;
    } else {
        return false;
    }
    const VkImageView vDst =
        getOrCreateView(out.outputImage, out.outputView, out.outputFormat, VK_IMAGE_ASPECT_COLOR_BIT);
    if (!vDst) {
        return false;
    }

    const VkImageMemoryBarrier acq =
        imgBar(s.output.image, VK_IMAGE_LAYOUT_GENERAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, 0,
               VK_ACCESS_SHADER_READ_BIT, VK_QUEUE_FAMILY_EXTERNAL, queueFamily);
    cmdPipelineBarrier_(cb, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, 0, 0,
                        nullptr, 0, nullptr, 1, &acq);

    const VkDescriptorSet set = copySets_[descIndex];
    const std::array<VkDescriptorImageInfo, 2> infos{{
        {VK_NULL_HANDLE, s.output.view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL},
        {VK_NULL_HANDLE, vDst, VK_IMAGE_LAYOUT_GENERAL},
    }};
    std::array<VkWriteDescriptorSet, 2> w{};
    for (std::uint32_t i = 0; i < 2; ++i) {
        w[i].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        w[i].dstSet = set;
        w[i].dstBinding = i;
        w[i].descriptorCount = 1;
        w[i].descriptorType =
            i == 0 ? VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER : VK_DESCRIPTOR_TYPE_STORAGE_IMAGE;
        w[i].pImageInfo = &infos[i];
    }
    updateDescSets_(device_, 2, w.data(), 0, nullptr);

    cmdBindPipeline_(cb, VK_PIPELINE_BIND_POINT_COMPUTE, pipe);
    cmdBindDescriptorSets_(cb, VK_PIPELINE_BIND_POINT_COMPUTE, copyPipeLayout_, 0, 1, &set, 0, nullptr);
    const std::uint32_t pc[2] = {out.outW, out.outH};
    cmdPushConstants_(cb, copyPipeLayout_, VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof(pc), pc);
    cmdDispatch_(cb, (out.outW + 7u) / 8u, (out.outH + 7u) / 8u, 1u);

    VkMemoryBarrier memBar{VK_STRUCTURE_TYPE_MEMORY_BARRIER};
    memBar.srcAccessMask = VK_ACCESS_SHADER_WRITE_BIT;
    memBar.dstAccessMask = VK_ACCESS_MEMORY_READ_BIT | VK_ACCESS_MEMORY_WRITE_BIT;
    const VkImageMemoryBarrier rel =
        imgBar(s.output.image, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_IMAGE_LAYOUT_GENERAL,
               VK_ACCESS_SHADER_READ_BIT, 0, queueFamily, VK_QUEUE_FAMILY_EXTERNAL);
    cmdPipelineBarrier_(cb, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, 0, 1,
                        &memBar, 0, nullptr, 1, &rel);
    return true;
}

void FsrDx12VkInterop::shutdown() {
    std::lock_guard lock(mutex_);
    if (!device_)
        return;
    if (waitIdle_)
        waitIdle_(device_);
    destroySlots();
    for (auto& [k, v] : viewCache_) {
        if (v && destroyImageView_)
            destroyImageView_(device_, v, nullptr);
    }
    viewCache_.clear();
    if (timeline_ && destroySemaphore_)
        destroySemaphore_(device_, timeline_, nullptr);
    timeline_ = VK_NULL_HANDLE;
    if (descPool_ && destroyDescPool_)
        destroyDescPool_(device_, descPool_, nullptr);
    descPool_ = VK_NULL_HANDLE;
    prepSets_.clear();
    copySets_.clear();
    for (VkPipeline* p : {&prepPipeline_, &copyOutR11Pipeline_, &copyOutRgba16Pipeline_}) {
        if (*p && destroyPipeline_)
            destroyPipeline_(device_, *p, nullptr);
        *p = VK_NULL_HANDLE;
    }
    for (VkPipelineLayout* pl : {&prepPipeLayout_, &copyPipeLayout_}) {
        if (*pl && destroyPipeLayout_)
            destroyPipeLayout_(device_, *pl, nullptr);
        *pl = VK_NULL_HANDLE;
    }
    for (VkDescriptorSetLayout* dl : {&prepDsl_, &copyDsl_}) {
        if (*dl && destroyDsl_)
            destroyDsl_(device_, *dl, nullptr);
        *dl = VK_NULL_HANDLE;
    }
    if (sampler_ && destroySampler_)
        destroySampler_(device_, sampler_, nullptr);
    sampler_ = VK_NULL_HANDLE;
    ready_ = false;
    device_ = VK_NULL_HANDLE;
}

} // namespace evr::vkcore
