#pragma once

// NGX-to-FSR4 shim and DLSS availability gate unlock for DOOM Eternal (Vulkan).
// Activated when ETERNALVR_FSR=1. Installed from vkCreateDevice before DOOM Eternal calls
// NVSDK_NGX_VULKAN_Init and before taa_ngx.cpp / view_dlss.cpp hook NGX exports.

#include "vkcore/dispatch.hpp"

namespace evr::vkcore {

// True when ETERNALVR_FSR requests native FSR upscaling.
bool fsrRequested();

// Unlocks DOOM Eternal's DLSS availability gate (under mp_guard) and installs NGX export shims
// backed by FidelityFX SDK 2.4.0.
void installFsrNgx(DeviceData& deviceData);

// Destroys any live FSR contexts and shuts down the FSR backend before vkDestroyDevice.
void shutdownFsrNgx(VkDevice device);

} // namespace evr::vkcore
