#pragma once

// Shares the large transient storage ScratchBuffer allocation across sequential per-eye FSR 4
// contexts (Eye L and Eye R) so stereo VR does not duplicate 300-380 MiB of scratch VRAM.

#include <vulkan/vulkan.h>

#include <cstdint>

namespace evr::vkcore::fsr_scratch {

// Initializes interception state for `device` using the next layer's `vkGetDeviceProcAddr`.
void init(VkDevice device, PFN_vkGetDeviceProcAddr realGdpa);

// Releases tracking state when `device` shuts down.
void shutdown(VkDevice device);

// Returns a wrapped vkGetDeviceProcAddr to pass to FidelityFX context creation.
PFN_vkGetDeviceProcAddr wrappedGdpa();

// Inserts a compute-to-compute memory barrier before an FSR dispatch if scratch memory is shared.
void insertBarrierIfShared(void* commandBuffer);

// RAII scope around a single ffxCreateContext call so two allocations within the same context never
// alias each other, while distinct eye contexts can share one transient scratch allocation.
class CreationScope {
public:
    CreationScope();
    ~CreationScope();
    CreationScope(const CreationScope&) = delete;
    CreationScope& operator=(const CreationScope&) = delete;

private:
    bool prevActive_ = false;
    std::uint64_t prevId_ = 0;
};

} // namespace evr::vkcore::fsr_scratch
