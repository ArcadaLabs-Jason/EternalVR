#pragma once

// What the layer adds to the game's device (T-082): the external memory, external semaphore and
// timeline semaphore extensions, and the timelineSemaphore feature on a copy of the game's chain.

#include "vkcore/device_features.hpp"
#include "vkcore/dispatch.hpp"

#include <vulkan/vulkan.h>

#include <vector>

namespace evr::vkcore {

struct DeviceAugment {
    std::vector<const char*> extensions;
    TimelineFeatureChain features; // the game's feature chain with timelineSemaphore on (copied, T-082)
    bool ok = false;
    // Route S's window presents (stereo_present.hpp): VK_KHR_swapchain_maintenance1 (or the EXT one) and its
    // feature in front of the chain, when the instance has the matching surface extension and the device
    // supports it.
    bool releaseImages = false;
    // The swapchain maintenance extension added: VK_KHR_swapchain_maintenance1 or
    // VK_EXT_swapchain_maintenance1.
    const char* maintenance1 = VK_KHR_SWAPCHAIN_MAINTENANCE_1_EXTENSION_NAME;
    VkPhysicalDeviceSwapchainMaintenance1FeaturesKHR release{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SWAPCHAIN_MAINTENANCE_1_FEATURES_KHR};

    // VK_NV_shading_rate_image's feature (vrs_nv.hpp, ETERNALVR_VRS_TEST), in front of the chain when set.
    VkPhysicalDeviceShadingRateImageFeaturesNV* shadingRate = nullptr;
    // VK_KHR_fragment_shading_rate's feature (vrs_khr.hpp, AMD and Intel), when shadingRate (NV) is not set.
    VkPhysicalDeviceFragmentShadingRateFeaturesKHR* shadingRateKhr = nullptr;

    // Optional FSR 4 Vulkan extensions and features (when ETERNALVR_FSR=1).
    bool fsrAdded = false;
    std::vector<const char*> fsrExtensions;
    bool hasDotProduct = false;
    VkPhysicalDeviceShaderIntegerDotProductFeatures dotProduct{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_INTEGER_DOT_PRODUCT_FEATURES};
    bool hasSubgroupSize = false;
    VkPhysicalDeviceSubgroupSizeControlFeatures subgroupSize{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SUBGROUP_SIZE_CONTROL_FEATURES};
    bool hasSync2 = false;
    VkPhysicalDeviceSynchronization2Features sync2{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SYNCHRONIZATION_2_FEATURES};
    bool hasCoopMatrix = false;
    VkPhysicalDeviceCooperativeMatrixFeaturesKHR coopMatrix{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_COOPERATIVE_MATRIX_FEATURES_KHR};
    bool hasFloat8 = false;
    VkPhysicalDeviceShaderFloat8FeaturesEXT float8{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_FLOAT8_FEATURES_EXT};
    bool hasFloat16Int8 = false;
    VkPhysicalDeviceShaderFloat16Int8Features float16Int8{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_FLOAT16_INT8_FEATURES};
    bool hasStorage16 = false;
    VkPhysicalDevice16BitStorageFeatures storage16{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_16BIT_STORAGE_FEATURES};
    bool hasStorage8 = false;
    VkPhysicalDevice8BitStorageFeatures storage8{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_8BIT_STORAGE_FEATURES};
    bool hasDerivatives = false;
    VkPhysicalDeviceComputeShaderDerivativesFeaturesKHR derivatives{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_COMPUTE_SHADER_DERIVATIVES_FEATURES_KHR};
    bool hasMemoryModel = false;
    VkPhysicalDeviceVulkanMemoryModelFeatures memoryModel{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_MEMORY_MODEL_FEATURES};
    bool overrideCoreFeatures = false;
    VkPhysicalDeviceFeatures coreFeatures{};

    // The pNext chain to create the device with.
    [[nodiscard]] const void* head() const {
        const void* rest = releaseImages ? static_cast<const void*>(&release) : features.head();
        if (shadingRate) {
            shadingRate->pNext = const_cast<void*>(rest);
            rest = shadingRate;
        } else if (shadingRateKhr) {
            shadingRateKhr->pNext = const_cast<void*>(rest);
            rest = shadingRateKhr;
        }
        if (fsrAdded) {
            auto prepend = [&rest](const void* node, bool enabled) {
                if (!enabled) {
                    return;
                }
                const_cast<VkBaseOutStructure*>(static_cast<const VkBaseOutStructure*>(node))->pNext =
                    const_cast<VkBaseOutStructure*>(static_cast<const VkBaseOutStructure*>(rest));
                rest = node;
            };
            prepend(&dotProduct, hasDotProduct);
            prepend(&subgroupSize, hasSubgroupSize);
            prepend(&sync2, hasSync2);
            prepend(&coopMatrix, hasCoopMatrix);
            prepend(&float8, hasFloat8);
            prepend(&float16Int8, hasFloat16Int8);
            prepend(&storage16, hasStorage16);
            prepend(&storage8, hasStorage8);
            prepend(&derivatives, hasDerivatives);
            prepend(&memoryModel, hasMemoryModel);
        }
        return rest;
    }
    // Takes the swapchain maintenance additions out again (a create that failed with them).
    void dropRelease();
    // Takes the FSR additions out again (a create that failed with them).
    void dropFsr();
};

// VK_NV_shading_rate_image's feature (vrs_nv.hpp, ETERNALVR_VRS_TEST), in front of the chain when set.
VkPhysicalDeviceShadingRateImageFeaturesNV* shadingRate = nullptr;
// VK_KHR_fragment_shading_rate's feature (vrs_khr.hpp, AMD and Intel), when shadingRate (NV) is not set.
VkPhysicalDeviceFragmentShadingRateFeaturesKHR* shadingRateKhr = nullptr;

// Optional FSR 4 Vulkan extensions and features (when ETERNALVR_FSR=1).
bool fsrAdded = false;
std::vector<const char*> fsrExtensions;
bool hasDotProduct = false;
VkPhysicalDeviceShaderIntegerDotProductFeatures dotProduct{
    VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_INTEGER_DOT_PRODUCT_FEATURES};
bool hasSubgroupSize = false;
VkPhysicalDeviceSubgroupSizeControlFeatures subgroupSize{
    VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SUBGROUP_SIZE_CONTROL_FEATURES};
bool hasSync2 = false;
VkPhysicalDeviceSynchronization2Features sync2{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SYNCHRONIZATION_2_FEATURES};
bool hasCoopMatrix = false;
VkPhysicalDeviceCooperativeMatrixFeaturesKHR coopMatrix{
    VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_COOPERATIVE_MATRIX_FEATURES_KHR};
bool hasFloat8 = false;
VkPhysicalDeviceShaderFloat8FeaturesEXT float8{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_FLOAT8_FEATURES_EXT};
bool hasFloat16Int8 = false;
VkPhysicalDeviceShaderFloat16Int8Features float16Int8{
    VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_FLOAT16_INT8_FEATURES};
bool hasStorage16 = false;
VkPhysicalDevice16BitStorageFeatures storage16{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_16BIT_STORAGE_FEATURES};
bool hasStorage8 = false;
VkPhysicalDevice8BitStorageFeatures storage8{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_8BIT_STORAGE_FEATURES};
bool hasDerivatives = false;
VkPhysicalDeviceComputeShaderDerivativesFeaturesKHR derivatives{
    VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_COMPUTE_SHADER_DERIVATIVES_FEATURES_KHR};
bool hasMemoryModel = false;
VkPhysicalDeviceVulkanMemoryModelFeatures memoryModel{
    VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_MEMORY_MODEL_FEATURES};
bool overrideCoreFeatures = false;
VkPhysicalDeviceFeatures coreFeatures{};

// The pNext chain to create the device with.
[[nodiscard]] const void* head() const {
    const void* rest = releaseImages ? static_cast<const void*>(&release) : features.head();
    if (shadingRate) {
        shadingRate->pNext = const_cast<void*>(rest);
        rest = shadingRate;
    } else if (shadingRateKhr) {
        shadingRateKhr->pNext = const_cast<void*>(rest);
        rest = shadingRateKhr;
    }
    if (fsrAdded) {
        auto prepend = [&rest](const void* node, bool enabled) {
            if (!enabled) {
                return;
            }
            const_cast<VkBaseOutStructure*>(static_cast<const VkBaseOutStructure*>(node))->pNext =
                const_cast<VkBaseOutStructure*>(static_cast<const VkBaseOutStructure*>(rest));
            rest = node;
        };
        prepend(&dotProduct, hasDotProduct);
        prepend(&subgroupSize, hasSubgroupSize);
        prepend(&sync2, hasSync2);
        prepend(&coopMatrix, hasCoopMatrix);
        prepend(&float8, hasFloat8);
        prepend(&float16Int8, hasFloat16Int8);
        prepend(&storage16, hasStorage16);
        prepend(&storage8, hasStorage8);
        prepend(&derivatives, hasDerivatives);
        prepend(&memoryModel, hasMemoryModel);
    }
    return rest;
}
// Takes the swapchain maintenance additions out again (a create that failed with them).
void dropRelease();
// Takes the FSR additions out again (a create that failed with them).
void dropFsr();

// Private auxiliary queue reserved for virtual swapchain acquire signaling.
bool auxQueueAdded = false;
std::uint32_t auxQueueFamily = UINT32_MAX;
std::uint32_t auxQueueIndex = 0;
std::vector<VkDeviceQueueCreateInfo> queueInfos;
std::vector<std::vector<float>> queuePriorities;
void dropAuxQueue();
};

// Fills `plan` for the game's device; plan.ok stays false (logged) when something is unsupported.
void planDeviceAugment(DeviceAugment& plan,
                       InstanceData& inst,
                       VkPhysicalDevice physicalDevice,
                       const VkDeviceCreateInfo& info);

} // namespace evr::vkcore
