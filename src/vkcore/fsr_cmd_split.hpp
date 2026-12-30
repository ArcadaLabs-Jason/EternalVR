#pragma once

// Clean-room Vulkan command buffer splitter for mid-command-buffer DX12 interop dispatches.
// Redirects subsequent vkCmd* calls after a split point into a continuation VkCommandBuffer and
// sequences Pre-CB -> DX12 queue -> Post-CB in vkQueueSubmit using a shared timeline semaphore.

#include "vkcore/dispatch.hpp"
#include "vkcore/fsr_dx12_bridge.hpp"

#include <cstdint>
#include <functional>

namespace evr::vkcore::fsr_cmd_split {

using LayerHookFn = PFN_vkVoidFunction (*)(const char* name);
using RecordCallback = std::function<bool(VkCommandBuffer cb, std::uint32_t queueFamily)>;
using ExecuteDx12Fn = std::function<bool(const FsrDx12DispatchParams& params)>;
using CompletedValFn = std::function<std::uint64_t()>;
using MarkSlotDoneFn = std::function<void(std::uint32_t slotIndex, std::uint64_t doneVal)>;

void onDeviceCreated(DeviceData& data, bool isGame, LayerHookFn nextHook);
void onDeviceDestroyed(VkDevice device);
PFN_vkVoidFunction findHook(VkDevice device, const char* name);

// Splits `origCb` at the current recording position:
// 1. Calls `recordPre` on the currently active CB for `origCb`.
// 2. Ends that CB cleanly and allocates + begins a layer-owned continuation primary CB (`postCb`).
// 3. Calls `recordPost` on `postCb` and redirects all subsequent vkCmd* calls on `origCb` to `postCb`.
// Returns false (without mutating `origCb`) if `origCb` is not a tracked primary command buffer.
bool splitForDx12(VkCommandBuffer origCb,
                  VkSemaphore sharedTimeline,
                  std::uint64_t prevSlotDoneVal,
                  const FsrDx12DispatchParams& jobTemplate,
                  const RecordCallback& recordPre,
                  const RecordCallback& recordPost,
                  ExecuteDx12Fn executeDx12,
                  CompletedValFn completedFn,
                  MarkSlotDoneFn markSlotDone);

} // namespace evr::vkcore::fsr_cmd_split
