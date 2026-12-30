#include "vkcore/fsr_cmd_split_internal.hpp"

#include <cstdint>
#include <cstring>

namespace evr::vkcore::fsr_cmd_split::detail {

namespace {

#define EVR_CMD(name, sig, callArgs)                                                                         \
    VKAPI_ATTR void VKAPI_CALL hook_##name sig {                                                             \
        g_next.name callArgs;                                                                                \
    }

EVR_CMD(CmdBeginQuery,
        (VkCommandBuffer cb, VkQueryPool q, std::uint32_t idx, VkQueryControlFlags fl),
        (resolveCb(cb), q, idx, fl))
EVR_CMD(CmdEndQuery, (VkCommandBuffer cb, VkQueryPool q, std::uint32_t idx), (resolveCb(cb), q, idx))
EVR_CMD(CmdResetQueryPool,
        (VkCommandBuffer cb, VkQueryPool q, std::uint32_t f, std::uint32_t c),
        (resolveCb(cb), q, f, c))
EVR_CMD(CmdWriteTimestamp,
        (VkCommandBuffer cb, VkPipelineStageFlagBits st, VkQueryPool q, std::uint32_t idx),
        (resolveCb(cb), st, q, idx))
EVR_CMD(CmdCopyQueryPoolResults,
        (VkCommandBuffer cb,
         VkQueryPool q,
         std::uint32_t f,
         std::uint32_t c,
         VkBuffer b,
         VkDeviceSize o,
         VkDeviceSize s,
         VkQueryResultFlags fl),
        (resolveCb(cb), q, f, c, b, o, s, fl))
EVR_CMD(CmdBeginRenderPass,
        (VkCommandBuffer cb, const VkRenderPassBeginInfo* i, VkSubpassContents c),
        (resolveCb(cb), i, c))
EVR_CMD(CmdEndRenderPass, (VkCommandBuffer cb), (resolveCb(cb)))
EVR_CMD(CmdNextSubpass, (VkCommandBuffer cb, VkSubpassContents c), (resolveCb(cb), c))
EVR_CMD(CmdBeginRenderPass2,
        (VkCommandBuffer cb, const VkRenderPassBeginInfo* i, const VkSubpassBeginInfo* s),
        (resolveCb(cb), i, s))
EVR_CMD(CmdEndRenderPass2, (VkCommandBuffer cb, const VkSubpassEndInfo* s), (resolveCb(cb), s))
EVR_CMD(CmdBeginRenderPass2KHR,
        (VkCommandBuffer cb, const VkRenderPassBeginInfo* i, const VkSubpassBeginInfo* s),
        (resolveCb(cb), i, s))
EVR_CMD(CmdEndRenderPass2KHR, (VkCommandBuffer cb, const VkSubpassEndInfo* s), (resolveCb(cb), s))
EVR_CMD(CmdBindPipeline, (VkCommandBuffer cb, VkPipelineBindPoint bp, VkPipeline p), (resolveCb(cb), bp, p))
EVR_CMD(CmdBindDescriptorSets,
        (VkCommandBuffer cb,
         VkPipelineBindPoint bp,
         VkPipelineLayout l,
         std::uint32_t fs,
         std::uint32_t sc,
         const VkDescriptorSet* s,
         std::uint32_t dc,
         const std::uint32_t* d),
        (resolveCb(cb), bp, l, fs, sc, s, dc, d))
EVR_CMD(CmdBindIndexBuffer,
        (VkCommandBuffer cb, VkBuffer b, VkDeviceSize o, VkIndexType t),
        (resolveCb(cb), b, o, t))
EVR_CMD(CmdBindVertexBuffers,
        (VkCommandBuffer cb, std::uint32_t fb, std::uint32_t bc, const VkBuffer* b, const VkDeviceSize* o),
        (resolveCb(cb), fb, bc, b, o))
EVR_CMD(CmdPushConstants,
        (VkCommandBuffer cb,
         VkPipelineLayout l,
         VkShaderStageFlags sf,
         std::uint32_t o,
         std::uint32_t s,
         const void* v),
        (resolveCb(cb), l, sf, o, s, v))
EVR_CMD(CmdDraw,
        (VkCommandBuffer cb, std::uint32_t vc, std::uint32_t ic, std::uint32_t fv, std::uint32_t fi),
        (resolveCb(cb), vc, ic, fv, fi))
EVR_CMD(CmdDrawIndexed,
        (VkCommandBuffer cb,
         std::uint32_t ic,
         std::uint32_t ins,
         std::uint32_t fi,
         std::int32_t vo,
         std::uint32_t fins),
        (resolveCb(cb), ic, ins, fi, vo, fins))
EVR_CMD(CmdDrawIndirect,
        (VkCommandBuffer cb, VkBuffer b, VkDeviceSize o, std::uint32_t dc, std::uint32_t s),
        (resolveCb(cb), b, o, dc, s))
EVR_CMD(CmdDrawIndexedIndirect,
        (VkCommandBuffer cb, VkBuffer b, VkDeviceSize o, std::uint32_t dc, std::uint32_t s),
        (resolveCb(cb), b, o, dc, s))
EVR_CMD(CmdDispatch,
        (VkCommandBuffer cb, std::uint32_t x, std::uint32_t y, std::uint32_t z),
        (resolveCb(cb), x, y, z))
EVR_CMD(CmdDispatchIndirect, (VkCommandBuffer cb, VkBuffer b, VkDeviceSize o), (resolveCb(cb), b, o))
EVR_CMD(CmdPipelineBarrier,
        (VkCommandBuffer cb,
         VkPipelineStageFlags s,
         VkPipelineStageFlags d,
         VkDependencyFlags df,
         std::uint32_t mc,
         const VkMemoryBarrier* m,
         std::uint32_t bc,
         const VkBufferMemoryBarrier* b,
         std::uint32_t ic,
         const VkImageMemoryBarrier* im),
        (resolveCb(cb), s, d, df, mc, m, bc, b, ic, im))
EVR_CMD(CmdPipelineBarrier2, (VkCommandBuffer cb, const VkDependencyInfo* di), (resolveCb(cb), di))
EVR_CMD(CmdPipelineBarrier2KHR, (VkCommandBuffer cb, const VkDependencyInfo* di), (resolveCb(cb), di))
EVR_CMD(CmdCopyBuffer,
        (VkCommandBuffer cb, VkBuffer s, VkBuffer d, std::uint32_t rc, const VkBufferCopy* r),
        (resolveCb(cb), s, d, rc, r))
EVR_CMD(CmdCopyImage,
        (VkCommandBuffer cb,
         VkImage s,
         VkImageLayout sl,
         VkImage d,
         VkImageLayout dl,
         std::uint32_t rc,
         const VkImageCopy* r),
        (resolveCb(cb), s, sl, d, dl, rc, r))
EVR_CMD(CmdBlitImage,
        (VkCommandBuffer cb,
         VkImage s,
         VkImageLayout sl,
         VkImage d,
         VkImageLayout dl,
         std::uint32_t rc,
         const VkImageBlit* r,
         VkFilter f),
        (resolveCb(cb), s, sl, d, dl, rc, r, f))
EVR_CMD(CmdCopyBufferToImage,
        (VkCommandBuffer cb,
         VkBuffer s,
         VkImage d,
         VkImageLayout dl,
         std::uint32_t rc,
         const VkBufferImageCopy* r),
        (resolveCb(cb), s, d, dl, rc, r))
EVR_CMD(CmdCopyImageToBuffer,
        (VkCommandBuffer cb,
         VkImage s,
         VkImageLayout sl,
         VkBuffer d,
         std::uint32_t rc,
         const VkBufferImageCopy* r),
        (resolveCb(cb), s, sl, d, rc, r))
EVR_CMD(CmdClearColorImage,
        (VkCommandBuffer cb,
         VkImage i,
         VkImageLayout l,
         const VkClearColorValue* c,
         std::uint32_t rc,
         const VkImageSubresourceRange* r),
        (resolveCb(cb), i, l, c, rc, r))
EVR_CMD(CmdClearAttachments,
        (VkCommandBuffer cb,
         std::uint32_t ac,
         const VkClearAttachment* a,
         std::uint32_t rc,
         const VkClearRect* r),
        (resolveCb(cb), ac, a, rc, r))
EVR_CMD(CmdExecuteCommands,
        (VkCommandBuffer cb, std::uint32_t c, const VkCommandBuffer* b),
        (resolveCb(cb), c, b))
EVR_CMD(CmdFillBuffer,
        (VkCommandBuffer cb, VkBuffer b, VkDeviceSize o, VkDeviceSize s, std::uint32_t d),
        (resolveCb(cb), b, o, s, d))
EVR_CMD(CmdUpdateBuffer,
        (VkCommandBuffer cb, VkBuffer b, VkDeviceSize o, VkDeviceSize s, const void* d),
        (resolveCb(cb), b, o, s, d))
EVR_CMD(CmdResolveImage,
        (VkCommandBuffer cb,
         VkImage s,
         VkImageLayout sl,
         VkImage d,
         VkImageLayout dl,
         std::uint32_t rc,
         const VkImageResolve* r),
        (resolveCb(cb), s, sl, d, dl, rc, r))
EVR_CMD(CmdClearDepthStencilImage,
        (VkCommandBuffer cb,
         VkImage i,
         VkImageLayout l,
         const VkClearDepthStencilValue* ds,
         std::uint32_t rc,
         const VkImageSubresourceRange* r),
        (resolveCb(cb), i, l, ds, rc, r))
EVR_CMD(CmdSetViewport,
        (VkCommandBuffer cb, std::uint32_t f, std::uint32_t c, const VkViewport* v),
        (resolveCb(cb), f, c, v))
EVR_CMD(CmdSetScissor,
        (VkCommandBuffer cb, std::uint32_t f, std::uint32_t c, const VkRect2D* s),
        (resolveCb(cb), f, c, s))
EVR_CMD(CmdSetLineWidth, (VkCommandBuffer cb, float w), (resolveCb(cb), w))
EVR_CMD(CmdSetDepthBias, (VkCommandBuffer cb, float c, float cl, float s), (resolveCb(cb), c, cl, s))
EVR_CMD(CmdSetBlendConstants, (VkCommandBuffer cb, const float c[4]), (resolveCb(cb), c))
EVR_CMD(CmdSetDepthBounds, (VkCommandBuffer cb, float mn, float mx), (resolveCb(cb), mn, mx))
EVR_CMD(CmdSetStencilCompareMask,
        (VkCommandBuffer cb, VkStencilFaceFlags f, std::uint32_t m),
        (resolveCb(cb), f, m))
EVR_CMD(CmdSetStencilWriteMask,
        (VkCommandBuffer cb, VkStencilFaceFlags f, std::uint32_t m),
        (resolveCb(cb), f, m))
EVR_CMD(CmdSetStencilReference,
        (VkCommandBuffer cb, VkStencilFaceFlags f, std::uint32_t r),
        (resolveCb(cb), f, r))
EVR_CMD(CmdSetEvent, (VkCommandBuffer cb, VkEvent e, VkPipelineStageFlags s), (resolveCb(cb), e, s))
EVR_CMD(CmdResetEvent, (VkCommandBuffer cb, VkEvent e, VkPipelineStageFlags s), (resolveCb(cb), e, s))
EVR_CMD(CmdWaitEvents,
        (VkCommandBuffer cb,
         std::uint32_t ec,
         const VkEvent* e,
         VkPipelineStageFlags s,
         VkPipelineStageFlags d,
         std::uint32_t mc,
         const VkMemoryBarrier* m,
         std::uint32_t bc,
         const VkBufferMemoryBarrier* b,
         std::uint32_t ic,
         const VkImageMemoryBarrier* im),
        (resolveCb(cb), ec, e, s, d, mc, m, bc, b, ic, im))
EVR_CMD(CmdSetCheckpointNV, (VkCommandBuffer cb, const void* m), (resolveCb(cb), m))
EVR_CMD(CmdWriteBufferMarkerAMD,
        (VkCommandBuffer cb, VkPipelineStageFlagBits s, VkBuffer b, VkDeviceSize o, std::uint32_t m),
        (resolveCb(cb), s, b, o, m))
EVR_CMD(CmdSetFragmentShadingRateKHR,
        (VkCommandBuffer cb, const VkExtent2D* fs, const VkFragmentShadingRateCombinerOpKHR ops[2]),
        (resolveCb(cb), fs, ops))
EVR_CMD(CmdBeginDebugUtilsLabelEXT, (VkCommandBuffer cb, const VkDebugUtilsLabelEXT* l), (resolveCb(cb), l))
EVR_CMD(CmdEndDebugUtilsLabelEXT, (VkCommandBuffer cb), (resolveCb(cb)))
EVR_CMD(CmdInsertDebugUtilsLabelEXT, (VkCommandBuffer cb, const VkDebugUtilsLabelEXT* l), (resolveCb(cb), l))
EVR_CMD(CmdDebugMarkerBeginEXT, (VkCommandBuffer cb, const VkDebugMarkerMarkerInfoEXT* m), (resolveCb(cb), m))
EVR_CMD(CmdDebugMarkerEndEXT, (VkCommandBuffer cb), (resolveCb(cb)))
EVR_CMD(CmdDebugMarkerInsertEXT,
        (VkCommandBuffer cb, const VkDebugMarkerMarkerInfoEXT* m),
        (resolveCb(cb), m))
EVR_CMD(CmdBuildAccelerationStructuresKHR,
        (VkCommandBuffer cb,
         std::uint32_t ic,
         const VkAccelerationStructureBuildGeometryInfoKHR* i,
         const VkAccelerationStructureBuildRangeInfoKHR* const* r),
        (resolveCb(cb), ic, i, r))
EVR_CMD(CmdBuildAccelerationStructuresIndirectKHR,
        (VkCommandBuffer cb,
         std::uint32_t ic,
         const VkAccelerationStructureBuildGeometryInfoKHR* i,
         const VkDeviceAddress* a,
         const std::uint32_t* s,
         const std::uint32_t* const* m),
        (resolveCb(cb), ic, i, a, s, m))
EVR_CMD(CmdCopyAccelerationStructureKHR,
        (VkCommandBuffer cb, const VkCopyAccelerationStructureInfoKHR* i),
        (resolveCb(cb), i))
EVR_CMD(CmdCopyAccelerationStructureToMemoryKHR,
        (VkCommandBuffer cb, const VkCopyAccelerationStructureToMemoryInfoKHR* i),
        (resolveCb(cb), i))
EVR_CMD(CmdCopyMemoryToAccelerationStructureKHR,
        (VkCommandBuffer cb, const VkCopyMemoryToAccelerationStructureInfoKHR* i),
        (resolveCb(cb), i))
EVR_CMD(CmdTraceRaysKHR,
        (VkCommandBuffer cb,
         const VkStridedDeviceAddressRegionKHR* r,
         const VkStridedDeviceAddressRegionKHR* m,
         const VkStridedDeviceAddressRegionKHR* h,
         const VkStridedDeviceAddressRegionKHR* c,
         std::uint32_t w,
         std::uint32_t hg,
         std::uint32_t d),
        (resolveCb(cb), r, m, h, c, w, hg, d))
EVR_CMD(CmdTraceRaysIndirectKHR,
        (VkCommandBuffer cb,
         const VkStridedDeviceAddressRegionKHR* r,
         const VkStridedDeviceAddressRegionKHR* m,
         const VkStridedDeviceAddressRegionKHR* h,
         const VkStridedDeviceAddressRegionKHR* c,
         VkDeviceAddress a),
        (resolveCb(cb), r, m, h, c, a))
EVR_CMD(CmdWriteAccelerationStructuresPropertiesKHR,
        (VkCommandBuffer cb,
         std::uint32_t ac,
         const VkAccelerationStructureKHR* a,
         VkQueryType t,
         VkQueryPool q,
         std::uint32_t f),
        (resolveCb(cb), ac, a, t, q, f))
#undef EVR_CMD

} // namespace

void loadCmdFunctions(const DeviceData& data, LayerHookFn nextHook) {
    const auto chain = [&](const char* name) -> PFN_vkVoidFunction {
        const PFN_vkVoidFunction fn = nextHook ? nextHook(name) : nullptr;
        return fn ? fn : data.nextGetDeviceProcAddr(data.device, name);
    };
#define EVR_LOAD_CMD(fn) g_next.fn = reinterpret_cast<PFN_vk##fn>(chain("vk" #fn));
    EVR_SPLIT_CMDS(EVR_LOAD_CMD)
#undef EVR_LOAD_CMD
}

PFN_vkVoidFunction findCmdHook(const char* name) {
#define EVR_HOOK_CMD(fn)                                                                                     \
    if (std::strcmp(name, "vk" #fn) == 0 && g_next.fn) {                                                     \
        return reinterpret_cast<PFN_vkVoidFunction>(&hook_##fn);                                             \
    }
    EVR_SPLIT_CMDS(EVR_HOOK_CMD)
#undef EVR_HOOK_CMD
    return nullptr;
}

} // namespace evr::vkcore::fsr_cmd_split::detail
