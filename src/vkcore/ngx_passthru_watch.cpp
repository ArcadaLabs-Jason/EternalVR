// The followers of the NGX pass-through check (ngx_passthru.hpp): a top and a bottom for each function the
// layer may hook, made from the function's own type, and the lookups that hand them out. Only with the switch
// on.

#include "vkcore/log.hpp"
#include "vkcore/ngx_passthru.hpp"
#include "vkcore/ngx_passthru_book.hpp"

#include <intrin.h>

#include <atomic>
#include <cstdint>
#include <cstring>
#include <iterator>
#include <type_traits>

namespace evr::vkcore::ngx_passthru {

namespace {

// Every function a device hook of the layer is handed out for (findDeviceHook and the hooks it chains to). A
// hooked function missing here is handed out without a follower and logged, so the summary's list is
// complete.
#define EVR_NGX_FOLLOWED(X)                                                                                  \
    X(CreateGraphicsPipelines)                                                                               \
    X(CreateComputePipelines)                                                                                \
    X(AllocateMemory)                                                                                        \
    X(CreateImage)                                                                                           \
    X(DestroyImage)                                                                                          \
    X(CreateImageView)                                                                                       \
    X(DestroyImageView)                                                                                      \
    X(CreateShaderModule)                                                                                    \
    X(CreatePipelineLayout)                                                                                  \
    X(CreateDescriptorSetLayout)                                                                             \
    X(AllocateDescriptorSets)                                                                                \
    X(UpdateDescriptorSets)                                                                                  \
    X(CreateFramebuffer)                                                                                     \
    X(DestroyFramebuffer)                                                                                    \
    X(CreateRenderPass)                                                                                      \
    X(DestroyRenderPass)                                                                                     \
    X(AllocateCommandBuffers)                                                                                \
    X(FreeCommandBuffers)                                                                                    \
    X(DestroyCommandPool)                                                                                    \
    X(ResetCommandPool)                                                                                      \
    X(WaitForFences)                                                                                         \
    X(WaitSemaphores)                                                                                        \
    X(WaitSemaphoresKHR)                                                                                     \
    X(GetDeviceQueue)                                                                                        \
    X(GetDeviceQueue2)                                                                                       \
    X(DestroyDevice)                                                                                         \
    X(CreateSwapchainKHR)                                                                                    \
    X(DestroySwapchainKHR)                                                                                   \
    X(AcquireNextImageKHR)                                                                                   \
    X(QueueSubmit)                                                                                           \
    X(QueuePresentKHR)                                                                                       \
    X(BeginCommandBuffer)                                                                                    \
    X(EndCommandBuffer)                                                                                      \
    X(ResetCommandBuffer)                                                                                    \
    X(CmdPipelineBarrier)                                                                                    \
    X(CmdExecuteCommands)                                                                                    \
    X(CmdBeginRenderPass)                                                                                    \
    X(CmdBeginRenderPass2)                                                                                   \
    X(CmdBeginRenderPass2KHR)                                                                                \
    X(CmdEndRenderPass)                                                                                      \
    X(CmdBindPipeline)                                                                                       \
    X(CmdBindDescriptorSets)                                                                                 \
    X(CmdPushConstants)                                                                                      \
    X(CmdDraw)                                                                                               \
    X(CmdDrawIndexed)                                                                                        \
    X(CmdDrawIndirect)                                                                                       \
    X(CmdDrawIndexedIndirect)                                                                                \
    X(CmdDrawIndirectCount)                                                                                  \
    X(CmdDrawIndirectCountKHR)                                                                               \
    X(CmdDrawIndexedIndirectCount)                                                                           \
    X(CmdDrawIndexedIndirectCountKHR)                                                                        \
    X(CmdDispatch)                                                                                           \
    X(CmdDispatchIndirect)

enum class Fn : int {
#define EVR_NGX_ENUM(name) name,
    EVR_NGX_FOLLOWED(EVR_NGX_ENUM)
#undef EVR_NGX_ENUM
        Count
};
static_assert(static_cast<int>(Fn::Count) <= kMaxFollowed);

const char* const kNames[] = {
#define EVR_NGX_NAME(name) "vk" #name,
    EVR_NGX_FOLLOWED(EVR_NGX_NAME)
#undef EVR_NGX_NAME
};

// A KHR alias and its core function are one function to the call stack: a hook may call the next layer's one
// for the other.
constexpr int canonical(Fn f) noexcept {
    switch (f) {
    case Fn::WaitSemaphoresKHR:
        return static_cast<int>(Fn::WaitSemaphores);
    case Fn::CmdBeginRenderPass2KHR:
        return static_cast<int>(Fn::CmdBeginRenderPass2);
    case Fn::CmdDrawIndirectCountKHR:
        return static_cast<int>(Fn::CmdDrawIndirectCount);
    case Fn::CmdDrawIndexedIndirectCountKHR:
        return static_cast<int>(Fn::CmdDrawIndexedIndirectCount);
    default:
        return static_cast<int>(f);
    }
}

// This thread's hooked calls by NGX in progress.
thread_local CallStack t_stack;

template <typename T>
std::uint64_t resultNumber(const T& result) noexcept {
    if constexpr (std::is_pointer_v<T>) {
        return reinterpret_cast<std::uintptr_t>(result);
    } else {
        return static_cast<std::uint64_t>(result);
    }
}

template <Fn F, typename Pfn>
struct Follower;

template <Fn F, typename R, typename... A>
struct Follower<F, R(VKAPI_PTR*)(A...)> {
    using Pfn = R(VKAPI_PTR*)(A...);
    static constexpr int kIndex = static_cast<int>(F);
    static constexpr int kSame = canonical(F);    // on the call stack
    static inline std::atomic<Pfn> hook{nullptr}; // the layer's hook, the one it hands out without the check
    static inline std::atomic<Pfn> next{nullptr}; // the next layer's function

    static void judge(Verdict v) noexcept { noteVerdict(kIndex, static_cast<int>(v), kNames[kIndex]); }

    // In front of every hook of the function: what the game and NGX call.
    static R VKAPI_CALL top(A... args) {
        const Pfn fn = hook.load(std::memory_order_acquire);
        const bool in = inside();
        noteCaller(_ReturnAddress(), in, kNames[kIndex]);
        if (!in) {
            return fn(args...);
        }
        const bool followed = t_stack.enter(kSame, hashInputs(args...));
        if constexpr (std::is_void_v<R>) {
            fn(args...);
            if (followed) {
                judge(t_stack.leave(hashOutputs(0, args...)));
            } else {
                t_stack.leaveOverflow();
            }
        } else {
            R result = fn(args...);
            if (followed) {
                judge(t_stack.leave(hashOutputs(resultNumber(result), args...)));
            } else {
                t_stack.leaveOverflow();
            }
            return result;
        }
    }

    // After every hook of the function: where the hooks call the next layer.
    static R VKAPI_CALL bottom(A... args) {
        const Pfn fn = next.load(std::memory_order_acquire);
        if (!inside()) {
            return fn(args...);
        }
        const Bottom b = t_stack.reach(kSame, hashInputs(args...));
        if (b == Bottom::Added) {
            noteAdded(kIndex, kNames[kIndex]);
        }
        const bool own = b == Bottom::Passed || b == Bottom::Rewritten || b == Bottom::Doubled;
        if constexpr (std::is_void_v<R>) {
            fn(args...);
            if (own) {
                t_stack.reached(kSame, hashOutputs(0, args...));
            }
        } else {
            R result = fn(args...);
            if (own) {
                t_stack.reached(kSame, hashOutputs(resultNumber(result), args...));
            }
            return result;
        }
    }
};

struct Entry {
    const char* name;
    PFN_vkVoidFunction top;
    PFN_vkVoidFunction bottom;
    void (*setHook)(PFN_vkVoidFunction);
    void (*setNext)(PFN_vkVoidFunction);
};

#define EVR_NGX_ENTRY(name)                                                                                  \
    Entry{"vk" #name, reinterpret_cast<PFN_vkVoidFunction>(&Follower<Fn::name, PFN_vk##name>::top),          \
          reinterpret_cast<PFN_vkVoidFunction>(&Follower<Fn::name, PFN_vk##name>::bottom),                   \
          [](PFN_vkVoidFunction f) {                                                                         \
              Follower<Fn::name, PFN_vk##name>::hook.store(reinterpret_cast<PFN_vk##name>(f),                \
                                                           std::memory_order_release);                       \
          },                                                                                                 \
          [](PFN_vkVoidFunction f) {                                                                         \
              Follower<Fn::name, PFN_vk##name>::next.store(reinterpret_cast<PFN_vk##name>(f),                \
                                                           std::memory_order_release);                       \
          }},
const Entry kEntries[] = {EVR_NGX_FOLLOWED(EVR_NGX_ENTRY)};
#undef EVR_NGX_ENTRY
static_assert(std::size(kEntries) == static_cast<std::size_t>(Fn::Count));

const Entry* findEntry(const char* name) noexcept {
    for (const Entry& e : kEntries) {
        if (std::strcmp(e.name, name) == 0) {
            return &e;
        }
    }
    return nullptr;
}

std::atomic<VkDevice> g_device{VK_NULL_HANDLE};
std::atomic<PFN_vkGetDeviceProcAddr> g_next{nullptr};
std::atomic<int> g_unfollowedLogged{0};

// The hooks' lookup on the game's device: the bottom follower for a followed function.
VKAPI_ATTR PFN_vkVoidFunction VKAPI_CALL bottomLookup(VkDevice device, const char* name) {
    const PFN_vkGetDeviceProcAddr next = g_next.load(std::memory_order_acquire);
    const PFN_vkVoidFunction real = next ? next(device, name) : nullptr;
    if (!real || !name || device != g_device.load(std::memory_order_acquire)) {
        return real;
    }
    const Entry* e = findEntry(name);
    if (!e) {
        return real;
    }
    e->setNext(real);
    return e->bottom;
}

} // namespace

PFN_vkGetDeviceProcAddr onGameDevice(VkDevice device, PFN_vkGetDeviceProcAddr next) {
    if (!enabled() || !next) {
        return next;
    }
    VkDevice none = VK_NULL_HANDLE;
    if (!g_device.compare_exchange_strong(none, device)) {
        EVR_LOG("ngx-passthru: a second game device alongside the first: not followed");
        return next;
    }
    g_next.store(next, std::memory_order_release);
    EVR_LOG(
        "ngx-passthru: on (ETERNALVR_TEST_NGX_PASSTHRU, a test switch): %zu functions followed through the "
        "layer's hooks on the game's device%s",
        std::size(kEntries),
        g_faultPlanted.load() ? "; the planted fault is in: the UI layer's barrier hook widens the source "
                                "stages of the barriers recorded inside NGX"
                              : "");
    return &bottomLookup;
}

void onDeviceDestroyed(VkDevice device) noexcept {
    VkDevice followed = device;
    if (device != VK_NULL_HANDLE && g_device.compare_exchange_strong(followed, VK_NULL_HANDLE)) {
        EVR_LOG("ngx-passthru: the game's device is destroyed: its next one is followed");
    }
}

PFN_vkVoidFunction handOut(VkDevice device, const char* name, PFN_vkVoidFunction hook) {
    if (!hook || !name || device == VK_NULL_HANDLE || device != g_device.load(std::memory_order_acquire)) {
        return hook;
    }
    const Entry* e = findEntry(name);
    if (!e) {
        if (g_unfollowedLogged.fetch_add(1) < 16) {
            EVR_LOG("ngx-passthru: %s is hooked but not followed: NGX's calls of it are not checked", name);
        }
        return hook;
    }
    e->setHook(hook);
    return e->top;
}

PFN_vkGetDeviceProcAddr unfollowed(PFN_vkGetDeviceProcAddr gdpa) noexcept {
    return gdpa == &bottomLookup ? g_next.load(std::memory_order_acquire) : gdpa;
}

} // namespace evr::vkcore::ngx_passthru
