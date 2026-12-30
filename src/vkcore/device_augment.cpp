#include "vkcore/device_augment.hpp"

#include "vkcore/fsr_ngx.hpp"
#include "vkcore/log.hpp"
#include "vkcore/status_file.hpp"
#include "vkcore/vrs_khr.hpp"
#include "vkcore/vrs_nv.hpp"
#include "vkcore/window_cap.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace evr::vkcore {

namespace {

// The GPU's vendor and driver, once (an AMD driver without present scaling caps the render size,
// window_cap.hpp).
void logDriver(InstanceData& inst, VkPhysicalDevice physicalDevice, bool driverProperties) {
    VkPhysicalDeviceDriverProperties driver{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DRIVER_PROPERTIES};
    VkPhysicalDeviceProperties2 props{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2,
                                      driverProperties ? &driver : nullptr};
    if (!inst.vk.GetPhysicalDeviceProperties2) {
        return;
    }
    inst.vk.GetPhysicalDeviceProperties2(physicalDevice, &props);
    EVR_LOG("  GPU vendor 0x%04x device 0x%04x, driver version 0x%08x, driver '%s' '%s'",
            props.properties.vendorID, props.properties.deviceID, props.properties.driverVersion,
            driverProperties ? driver.driverName : "?", driverProperties ? driver.driverInfo : "?");
}

bool hasStructInChain(const void* pNext, VkStructureType sType) {
    for (auto* node = static_cast<const VkBaseInStructure*>(pNext); node; node = node->pNext) {
        if (node->sType == sType) {
            return true;
        }
    }
    return false;
}

template <typename Fn>
void planFsrDevice(DeviceAugment& plan,
                   InstanceData& inst,
                   VkPhysicalDevice physicalDevice,
                   const void* gamePNext,
                   Fn&& supported) {
    auto addExt = [&](const char* name) {
        if (hasExtension(plan.extensions, name) || !supported(name)) {
            return false;
        }
        plan.extensions.push_back(name);
        plan.fsrExtensions.push_back(name);
        plan.fsrAdded = true;
        EVR_LOG("  adding device extension %s (FSR 4)", name);
        return true;
    };

    for (const char* name :
         {VK_KHR_SHADER_FLOAT_CONTROLS_EXTENSION_NAME, VK_KHR_SPIRV_1_4_EXTENSION_NAME,
          VK_KHR_SHADER_FLOAT16_INT8_EXTENSION_NAME, VK_KHR_16BIT_STORAGE_EXTENSION_NAME,
          VK_KHR_8BIT_STORAGE_EXTENSION_NAME, VK_KHR_SHADER_INTEGER_DOT_PRODUCT_EXTENSION_NAME,
          VK_EXT_SUBGROUP_SIZE_CONTROL_EXTENSION_NAME, VK_KHR_SYNCHRONIZATION_2_EXTENSION_NAME,
          VK_KHR_COOPERATIVE_MATRIX_EXTENSION_NAME, VK_EXT_SHADER_FLOAT8_EXTENSION_NAME,
          VK_KHR_COMPUTE_SHADER_DERIVATIVES_EXTENSION_NAME, VK_KHR_VULKAN_MEMORY_MODEL_EXTENSION_NAME}) {
        addExt(name);
    }

    const bool hasV12 = hasStructInChain(gamePNext, VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES);
    const bool hasV13 = hasStructInChain(gamePNext, VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES);
    auto queryFeature = [&](auto& feat) {
        VkPhysicalDeviceFeatures2 q{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2, &feat};
        inst.vk.GetPhysicalDeviceFeatures2(physicalDevice, &q);
    };

    if (!hasV12 && !hasStructInChain(gamePNext, plan.float16Int8.sType) &&
        hasExtension(plan.extensions, VK_KHR_SHADER_FLOAT16_INT8_EXTENSION_NAME)) {
        queryFeature(plan.float16Int8);
        if (plan.float16Int8.shaderFloat16 || plan.float16Int8.shaderInt8) {
            plan.hasFloat16Int8 = true;
            plan.fsrAdded = true;
        }
    } else if (hasStructInChain(gamePNext, plan.float16Int8.sType)) {
        VkPhysicalDeviceShaderFloat16Int8Features sup{
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_FLOAT16_INT8_FEATURES};
        queryFeature(sup);
        if (sup.shaderInt8) {
            plan.features.mergeBoolFlag(plan.float16Int8.sType,
                                        offsetof(VkPhysicalDeviceShaderFloat16Int8Features, shaderInt8));
        }
        if (sup.shaderFloat16) {
            plan.features.mergeBoolFlag(plan.float16Int8.sType,
                                        offsetof(VkPhysicalDeviceShaderFloat16Int8Features, shaderFloat16));
        }
    } else if (hasV12) {
        VkPhysicalDeviceVulkan12Features sup{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES};
        queryFeature(sup);
        if (sup.shaderInt8) {
            plan.features.mergeBoolFlag(sup.sType, offsetof(VkPhysicalDeviceVulkan12Features, shaderInt8));
        }
        if (sup.shaderFloat16) {
            plan.features.mergeBoolFlag(sup.sType, offsetof(VkPhysicalDeviceVulkan12Features, shaderFloat16));
        }
        if (sup.storageBuffer8BitAccess) {
            plan.features.mergeBoolFlag(sup.sType,
                                        offsetof(VkPhysicalDeviceVulkan12Features, storageBuffer8BitAccess));
        }
        if (sup.vulkanMemoryModel) {
            plan.features.mergeBoolFlag(sup.sType,
                                        offsetof(VkPhysicalDeviceVulkan12Features, vulkanMemoryModel));
        }
    }
    if (!hasV12 && !hasStructInChain(gamePNext, plan.storage16.sType) &&
        hasExtension(plan.extensions, VK_KHR_16BIT_STORAGE_EXTENSION_NAME)) {
        queryFeature(plan.storage16);
        if (plan.storage16.storageBuffer16BitAccess || plan.storage16.uniformAndStorageBuffer16BitAccess) {
            plan.hasStorage16 = true;
            plan.fsrAdded = true;
        }
    } else if (hasStructInChain(gamePNext, plan.storage16.sType)) {
        VkPhysicalDevice16BitStorageFeatures sup{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_16BIT_STORAGE_FEATURES};
        queryFeature(sup);
        if (sup.storageBuffer16BitAccess) {
            plan.features.mergeBoolFlag(
                sup.sType, offsetof(VkPhysicalDevice16BitStorageFeatures, storageBuffer16BitAccess));
        }
    }
    if (!hasV12 && !hasStructInChain(gamePNext, plan.storage8.sType) &&
        hasExtension(plan.extensions, VK_KHR_8BIT_STORAGE_EXTENSION_NAME)) {
        queryFeature(plan.storage8);
        if (plan.storage8.storageBuffer8BitAccess || plan.storage8.uniformAndStorageBuffer8BitAccess) {
            plan.hasStorage8 = true;
            plan.fsrAdded = true;
        }
    } else if (hasStructInChain(gamePNext, plan.storage8.sType)) {
        VkPhysicalDevice8BitStorageFeatures sup{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_8BIT_STORAGE_FEATURES};
        queryFeature(sup);
        if (sup.storageBuffer8BitAccess) {
            plan.features.mergeBoolFlag(
                sup.sType, offsetof(VkPhysicalDevice8BitStorageFeatures, storageBuffer8BitAccess));
        }
        if (sup.uniformAndStorageBuffer8BitAccess) {
            plan.features.mergeBoolFlag(
                sup.sType, offsetof(VkPhysicalDevice8BitStorageFeatures, uniformAndStorageBuffer8BitAccess));
        }
    }

    if (!hasV13 && !hasStructInChain(gamePNext, plan.dotProduct.sType) &&
        hasExtension(plan.extensions, VK_KHR_SHADER_INTEGER_DOT_PRODUCT_EXTENSION_NAME)) {
        queryFeature(plan.dotProduct);
        if (plan.dotProduct.shaderIntegerDotProduct) {
            plan.hasDotProduct = true;
            plan.fsrAdded = true;
        }
    }
    if (!hasV13 && !hasStructInChain(gamePNext, plan.subgroupSize.sType) &&
        hasExtension(plan.extensions, VK_EXT_SUBGROUP_SIZE_CONTROL_EXTENSION_NAME)) {
        queryFeature(plan.subgroupSize);
        if (plan.subgroupSize.subgroupSizeControl) {
            plan.hasSubgroupSize = true;
            plan.fsrAdded = true;
        }
    } else if (hasStructInChain(gamePNext, plan.subgroupSize.sType)) {
        VkPhysicalDeviceSubgroupSizeControlFeatures sup{
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SUBGROUP_SIZE_CONTROL_FEATURES};
        queryFeature(sup);
        if (sup.computeFullSubgroups) {
            plan.features.mergeBoolFlag(
                sup.sType, offsetof(VkPhysicalDeviceSubgroupSizeControlFeatures, computeFullSubgroups));
        }
    }
    if (!hasV13 && !hasStructInChain(gamePNext, plan.sync2.sType) &&
        hasExtension(plan.extensions, VK_KHR_SYNCHRONIZATION_2_EXTENSION_NAME)) {
        queryFeature(plan.sync2);
        if (plan.sync2.synchronization2) {
            plan.hasSync2 = true;
            plan.fsrAdded = true;
        }
    }
    if (!hasStructInChain(gamePNext, plan.coopMatrix.sType) &&
        hasExtension(plan.extensions, VK_KHR_COOPERATIVE_MATRIX_EXTENSION_NAME)) {
        queryFeature(plan.coopMatrix);
        if (plan.coopMatrix.cooperativeMatrix) {
            plan.hasCoopMatrix = true;
            plan.fsrAdded = true;
        }
    }
    if (!hasStructInChain(gamePNext, plan.float8.sType) &&
        hasExtension(plan.extensions, VK_EXT_SHADER_FLOAT8_EXTENSION_NAME)) {
        queryFeature(plan.float8);
        if (plan.float8.shaderFloat8) {
            plan.hasFloat8 = true;
            plan.fsrAdded = true;
        }
    }
    // Cauldron2 documents computeDerivativeGroupLinear as required for DXC SM 6.6 quad-op shaders (FSR 4
    // INT8).
    if (!hasStructInChain(gamePNext, plan.derivatives.sType) &&
        hasExtension(plan.extensions, VK_KHR_COMPUTE_SHADER_DERIVATIVES_EXTENSION_NAME)) {
        queryFeature(plan.derivatives);
        if (plan.derivatives.computeDerivativeGroupLinear) {
            plan.hasDerivatives = true;
            plan.fsrAdded = true;
        }
    }
    if (!hasV12 && !hasStructInChain(gamePNext, plan.memoryModel.sType) &&
        hasExtension(plan.extensions, VK_KHR_VULKAN_MEMORY_MODEL_EXTENSION_NAME)) {
        queryFeature(plan.memoryModel);
        if (plan.memoryModel.vulkanMemoryModel) {
            plan.hasMemoryModel = true;
            plan.fsrAdded = true;
        }
    }
    // Note: if the game passed VkPhysicalDeviceFeatures2 in pNext, core features must stay there (VUID).
    if (!hasStructInChain(gamePNext, VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2)) {
        VkPhysicalDeviceFeatures2 coreQ{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2};
        inst.vk.GetPhysicalDeviceFeatures2(physicalDevice, &coreQ);
        if (coreQ.features.shaderInt16 || coreQ.features.shaderStorageImageWriteWithoutFormat) {
            plan.overrideCoreFeatures = true;
            if (coreQ.features.shaderInt16) {
                plan.coreFeatures.shaderInt16 = VK_TRUE;
            }
            if (coreQ.features.shaderStorageImageWriteWithoutFormat) {
                plan.coreFeatures.shaderStorageImageWriteWithoutFormat = VK_TRUE;
            }
        }
    }
}

} // namespace

void planDeviceAugment(DeviceAugment& plan,
                       InstanceData& inst,
                       VkPhysicalDevice physicalDevice,
                       const VkDeviceCreateInfo& info) {
    plan.extensions.assign(info.ppEnabledExtensionNames,
                           info.ppEnabledExtensionNames + info.enabledExtensionCount);

    std::uint32_t count = 0;
    inst.vk.EnumerateDeviceExtensionProperties(physicalDevice, nullptr, &count, nullptr);
    std::vector<VkExtensionProperties> available(count);
    inst.vk.EnumerateDeviceExtensionProperties(physicalDevice, nullptr, &count, available.data());
    auto supported = [&](const char* name) {
        return std::any_of(available.begin(), available.end(), [name](const VkExtensionProperties& p) {
            return std::strcmp(p.extensionName, name) == 0;
        });
    };

    for (const char* name :
         {VK_KHR_EXTERNAL_MEMORY_EXTENSION_NAME, VK_KHR_EXTERNAL_MEMORY_WIN32_EXTENSION_NAME,
          VK_KHR_EXTERNAL_SEMAPHORE_EXTENSION_NAME, VK_KHR_EXTERNAL_SEMAPHORE_WIN32_EXTENSION_NAME,
          VK_KHR_TIMELINE_SEMAPHORE_EXTENSION_NAME}) {
        if (hasExtension(plan.extensions, name)) {
            continue;
        }
        if (!supported(name)) {
            EVR_LOG("  device extension %s is not supported; the presenter stays off", name);
            status::flat("the graphics driver lacks a feature the mod needs to share images with the headset "
                         "(update the graphics driver; details in the log)");
            return;
        }
        plan.extensions.push_back(name);
        EVR_LOG("  adding device extension %s", name);
    }

    VkPhysicalDeviceTimelineSemaphoreFeatures timeline{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_TIMELINE_SEMAPHORE_FEATURES};
    VkPhysicalDeviceFeatures2 features{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2, &timeline};
    if (!inst.vk.GetPhysicalDeviceFeatures2) {
        EVR_LOG("  vkGetPhysicalDeviceFeatures2 unavailable; the presenter stays off");
        status::flat("the graphics driver is too old for the mod (update the graphics driver)");
        return;
    }
    inst.vk.GetPhysicalDeviceFeatures2(physicalDevice, &features);
    if (!timeline.timelineSemaphore) {
        EVR_LOG("  timelineSemaphore is not supported; the presenter stays off");
        status::flat("the graphics driver lacks timeline semaphores (update the graphics driver)");
        return;
    }

    // Merged into whichever struct the game already chains (VUID-VkDeviceCreateInfo-pNext-02830), on a
    // copy of its chain; otherwise the per-feature struct is added.
    switch (plan.features.enable(info.pNext)) {
    case TimelineFeatureChain::Result::AlreadyEnabled:
        break;
    case TimelineFeatureChain::Result::Merged:
        EVR_LOG("  enabling timelineSemaphore in a copy of the game's feature struct");
        break;
    case TimelineFeatureChain::Result::Added:
        EVR_LOG("  adding VkPhysicalDeviceTimelineSemaphoreFeatures to the feature chain");
        break;
    case TimelineFeatureChain::Result::Unsupported:
        EVR_LOG(
            "  the game's device create chain holds structure type %d before its feature struct, which the "
            "layer cannot copy; the presenter stays off",
            static_cast<int>(plan.features.unknownType()));
        return;
    }
    plan.ok = true;
    plan.shadingRate = vrs_nv::planDevice(inst, physicalDevice, plan.extensions);
    if (!plan.shadingRate) {
        plan.shadingRateKhr = vrs_khr::planDevice(inst, physicalDevice, info, plan.extensions);
    }
    if (fsrRequested()) {
        planFsrDevice(plan, inst, physicalDevice, info.pNext, supported);
        if (plan.overrideCoreFeatures && info.pEnabledFeatures) {
            VkPhysicalDeviceFeatures merged = *info.pEnabledFeatures;
            merged.shaderInt16 = merged.shaderInt16 || plan.coreFeatures.shaderInt16;
            merged.shaderStorageImageWriteWithoutFormat =
                merged.shaderStorageImageWriteWithoutFormat ||
                plan.coreFeatures.shaderStorageImageWriteWithoutFormat;
            plan.coreFeatures = merged;
        }
    }
    logDriver(inst, physicalDevice, supported(VK_KHR_DRIVER_PROPERTIES_EXTENSION_NAME));

    // Optional: the window's presents (Route S). Leaves the interop plan as it is when unavailable.
    // The swapchain extension of the same family as an instance surface one: KHR when both have it, else the
    // older EXT.
    if (!inst.surfaceMaintenance1) {
        EVR_LOG(
            "  the instance has no surface maintenance extension: no swapchain maintenance, so the game's "
            "window takes every present and the game renders at its window's size");
        return;
    }
    if (hasExtension(plan.extensions, VK_KHR_SWAPCHAIN_MAINTENANCE_1_EXTENSION_NAME) ||
        hasExtension(plan.extensions, VK_EXT_SWAPCHAIN_MAINTENANCE_1_EXTENSION_NAME)) {
        return;
    }
    const bool hideKhr = window_cap::testHideKhrMaintenance();
    const bool khr = supported(VK_KHR_SWAPCHAIN_MAINTENANCE_1_EXTENSION_NAME) && !hideKhr;
    const bool ext = supported(VK_EXT_SWAPCHAIN_MAINTENANCE_1_EXTENSION_NAME);
    EVR_LOG("  the device lists %s %s%s and %s %s; the instance has the surface maintenance extension%s%s",
            VK_KHR_SWAPCHAIN_MAINTENANCE_1_EXTENSION_NAME, khr ? "yes" : "no",
            hideKhr ? " (hidden by ETERNALVR_TEST_HIDE_KHR_MAINTENANCE, a test knob)" : "",
            VK_EXT_SWAPCHAIN_MAINTENANCE_1_EXTENSION_NAME, ext ? "yes" : "no",
            inst.surfaceMaintenance1Khr ? " KHR" : "", inst.surfaceMaintenance1Ext ? " EXT" : "");
    const char* extension = khr && inst.surfaceMaintenance1Khr ? VK_KHR_SWAPCHAIN_MAINTENANCE_1_EXTENSION_NAME
                            : ext && inst.surfaceMaintenance1Ext
                                ? VK_EXT_SWAPCHAIN_MAINTENANCE_1_EXTENSION_NAME
                                : nullptr;
    if (!extension) {
        EVR_LOG("  no swapchain maintenance extension matches the instance's: the game's window takes every "
                "present and the game renders at its window's size");
        return;
    }
    if (window_cap::testNoPresentScaling()) {
        EVR_LOG("  device extension %s left out (ETERNALVR_TEST_NO_PRESENT_SCALING, a test knob): the game's "
                "window takes every present and the game renders at its window's size",
                extension);
        return;
    }
    VkPhysicalDeviceSwapchainMaintenance1FeaturesKHR maintenance{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SWAPCHAIN_MAINTENANCE_1_FEATURES_KHR};
    VkPhysicalDeviceFeatures2 query{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2, &maintenance};
    inst.vk.GetPhysicalDeviceFeatures2(physicalDevice, &query);
    if (!maintenance.swapchainMaintenance1) {
        return;
    }
    plan.extensions.push_back(extension);
    plan.maintenance1 = extension;
    plan.release.swapchainMaintenance1 = VK_TRUE;
    plan.release.pNext = const_cast<void*>(plan.features.head());
    plan.releaseImages = true;
    EVR_LOG("  adding device extension %s (the game's window takes only the presents it shows)", extension);
}

void DeviceAugment::dropRelease() {
    if (!releaseImages) {
        return;
    }
    releaseImages = false;
    extensions.erase(std::remove_if(extensions.begin(), extensions.end(),
                                    [this](const char* e) { return std::strcmp(e, maintenance1) == 0; }),
                     extensions.end());
}

void DeviceAugment::dropFsr() {
    if (!fsrAdded) {
        return;
    }
    fsrAdded = false;
    overrideCoreFeatures = false;
    hasDotProduct = false;
    hasSubgroupSize = false;
    hasSync2 = false;
    hasCoopMatrix = false;
    hasFloat8 = false;
    hasFloat16Int8 = false;
    hasStorage16 = false;
    hasStorage8 = false;
    hasDerivatives = false;
    hasMemoryModel = false;
    extensions.erase(std::remove_if(extensions.begin(), extensions.end(),
                                    [this](const char* e) { return hasExtension(fsrExtensions, e); }),
                     extensions.end());
    fsrExtensions.clear();
}

} // namespace evr::vkcore
