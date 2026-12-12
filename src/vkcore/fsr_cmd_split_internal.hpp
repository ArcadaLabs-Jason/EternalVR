#pragma once

// Internal shared declarations between fsr_cmd_split.cpp (lifecycle & QueueSubmit)
// and fsr_cmd_split_cmds.cpp (vkCmd* redirection table).

#include "vkcore/fsr_cmd_split.hpp"

#include <vulkan/vulkan.h>

namespace evr::vkcore::fsr_cmd_split::detail {

#define EVR_SPLIT_CMDS(X)                                                                                    \
    X(CmdBeginQuery)                                                                                         \
    X(CmdEndQuery)                                                                                           \
    X(CmdResetQueryPool)                                                                                     \
    X(CmdWriteTimestamp)                                                                                     \
    X(CmdCopyQueryPoolResults)                                                                               \
    X(CmdBeginRenderPass)                                                                                    \
    X(CmdEndRenderPass)                                                                                      \
    X(CmdNextSubpass)                                                                                        \
    X(CmdBeginRenderPass2)                                                                                   \
    X(CmdEndRenderPass2)                                                                                     \
    X(CmdBeginRenderPass2KHR)                                                                                \
    X(CmdEndRenderPass2KHR)                                                                                  \
    X(CmdBindPipeline)                                                                                       \
    X(CmdBindDescriptorSets)                                                                                 \
    X(CmdBindIndexBuffer)                                                                                    \
    X(CmdBindVertexBuffers)                                                                                  \
    X(CmdPushConstants)                                                                                      \
    X(CmdDraw)                                                                                               \
    X(CmdDrawIndexed)                                                                                        \
    X(CmdDrawIndirect)                                                                                       \
    X(CmdDrawIndexedIndirect)                                                                                \
    X(CmdDispatch)                                                                                           \
    X(CmdDispatchIndirect)                                                                                   \
    X(CmdPipelineBarrier)                                                                                    \
    X(CmdPipelineBarrier2)                                                                                   \
    X(CmdPipelineBarrier2KHR)                                                                                \
    X(CmdCopyBuffer)                                                                                         \
    X(CmdCopyImage)                                                                                          \
    X(CmdBlitImage)                                                                                          \
    X(CmdCopyBufferToImage)                                                                                  \
    X(CmdCopyImageToBuffer)                                                                                  \
    X(CmdClearColorImage)                                                                                    \
    X(CmdClearAttachments)                                                                                   \
    X(CmdExecuteCommands)                                                                                    \
    X(CmdFillBuffer)                                                                                         \
    X(CmdUpdateBuffer)                                                                                       \
    X(CmdResolveImage)                                                                                       \
    X(CmdClearDepthStencilImage)                                                                             \
    X(CmdSetViewport)                                                                                        \
    X(CmdSetScissor)                                                                                         \
    X(CmdSetLineWidth)                                                                                       \
    X(CmdSetDepthBias)                                                                                       \
    X(CmdSetBlendConstants)                                                                                  \
    X(CmdSetDepthBounds)                                                                                     \
    X(CmdSetStencilCompareMask)                                                                              \
    X(CmdSetStencilWriteMask)                                                                                \
    X(CmdSetStencilReference)                                                                                \
    X(CmdSetEvent)                                                                                           \
    X(CmdResetEvent)                                                                                         \
    X(CmdWaitEvents)                                                                                         \
    X(CmdSetCheckpointNV)                                                                                    \
    X(CmdWriteBufferMarkerAMD)                                                                               \
    X(CmdSetFragmentShadingRateKHR)                                                                          \
    X(CmdBeginDebugUtilsLabelEXT)                                                                            \
    X(CmdEndDebugUtilsLabelEXT)                                                                              \
    X(CmdInsertDebugUtilsLabelEXT)                                                                           \
    X(CmdDebugMarkerBeginEXT)                                                                                \
    X(CmdDebugMarkerEndEXT)                                                                                  \
    X(CmdDebugMarkerInsertEXT)                                                                               \
    X(CmdBuildAccelerationStructuresKHR)                                                                     \
    X(CmdBuildAccelerationStructuresIndirectKHR)                                                             \
    X(CmdCopyAccelerationStructureKHR)                                                                       \
    X(CmdCopyAccelerationStructureToMemoryKHR)                                                               \
    X(CmdCopyMemoryToAccelerationStructureKHR)                                                               \
    X(CmdTraceRaysKHR)                                                                                       \
    X(CmdTraceRaysIndirectKHR)                                                                               \
    X(CmdWriteAccelerationStructuresPropertiesKHR)

struct SplitDispatch {
    void* key = nullptr;
    VkDevice device = VK_NULL_HANDLE;
    PFN_vkSetDeviceLoaderData setLoaderData = nullptr;
    PFN_vkCreateCommandPool createCommandPool = nullptr;
    PFN_vkDestroyCommandPool destroyCommandPool = nullptr;
    PFN_vkResetCommandPool resetCommandPool = nullptr;
    PFN_vkAllocateCommandBuffers allocateCommandBuffers = nullptr;
    PFN_vkFreeCommandBuffers freeCommandBuffers = nullptr;
    PFN_vkBeginCommandBuffer beginCommandBuffer = nullptr;
    PFN_vkEndCommandBuffer endCommandBuffer = nullptr;
    PFN_vkResetCommandBuffer resetCommandBuffer = nullptr;
    PFN_vkQueueSubmit queueSubmit = nullptr;
#define EVR_NEXT_FIELD(fn) PFN_vk##fn fn = nullptr;
    EVR_SPLIT_CMDS(EVR_NEXT_FIELD)
#undef EVR_NEXT_FIELD
};

extern SplitDispatch g_next;

VkCommandBuffer resolveCb(VkCommandBuffer origCb);
void loadCmdFunctions(const DeviceData& data, LayerHookFn nextHook);
PFN_vkVoidFunction findCmdHook(const char* name);

} // namespace evr::vkcore::fsr_cmd_split::detail
