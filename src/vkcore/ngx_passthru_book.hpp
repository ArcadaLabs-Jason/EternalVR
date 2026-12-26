#pragma once

// The bookkeeping of the NGX pass-through check (ngx_passthru.hpp; T-033, docs/rig-findings/ngx-passthru.md),
// with no Windows and no Vulkan loader in it, so the unit tests can drive it.
//
// The check follows each call NGX makes through a function the layer hooks twice: where the layer hands the
// function out (the top, before every hook of it) and where the hooks call the next layer (the bottom, after
// all of them). A call passes through untouched when it reaches the next layer exactly once with the same
// arguments and comes back with the same outputs and result. The arguments are compared by value: numbers,
// handles, and the structures and arrays a `const` pointer points at (the count before an array is the Vulkan
// count-and-array pair); a structure's own pointers by address, so a hook that rewrites a structure, or swaps
// one of its arrays for its own copy, changes the hash; the same contents in a copy of the structure do not.

#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>
#include <type_traits>

namespace evr::vkcore::ngx_passthru {

// The test switch, ETERNALVR_TEST_NGX_PASSTHRU: `1` the check, `fault` the check with the planted fault (the
// UI layer's barrier hook widens the source stages of the barriers NGX records), `unscoped` the check with a
// planted gap (no scope around NGX's evaluations, so their calls come from NGX's modules outside the scopes).
// Anything else is off.
enum class Mode { Off, On, Fault, Unscoped };

inline Mode parseMode(std::wstring_view value) noexcept {
    if (value == L"1") {
        return Mode::On;
    }
    if (value == L"fault") {
        return Mode::Fault;
    }
    if (value == L"unscoped") {
        return Mode::Unscoped;
    }
    return Mode::Off;
}

// FNV-1a, 64 bits.
class ArgHash {
public:
    void bytes(const void* data, std::size_t size) noexcept {
        const auto* p = static_cast<const unsigned char*>(data);
        for (std::size_t i = 0; i < size; ++i) {
            hash_ = (hash_ ^ p[i]) * 1099511628211ull;
        }
    }
    void number(std::uint64_t value) noexcept {
        for (int i = 0; i < 8; ++i) {
            hash_ = (hash_ ^ ((value >> (8 * i)) & 0xFFu)) * 1099511628211ull;
        }
    }
    [[nodiscard]] std::uint64_t value() const noexcept { return hash_; }

private:
    std::uint64_t hash_ = 14695981039346656037ull;
};

template <typename T, typename = void>
struct IsComplete : std::false_type {};
template <typename T>
struct IsComplete<T, std::void_t<decltype(sizeof(T))>> : std::true_type {};

// No array or block is hashed past these (a count that is not one would read too far).
inline constexpr std::int64_t kMaxElements = 4096;
inline constexpr std::int64_t kMaxBytes = 65536;

// One input argument. `count` is the argument before it when that is a uint32_t, else -1.
template <typename T>
void hashInput([[maybe_unused]] ArgHash& h,
               [[maybe_unused]] const T& arg,
               [[maybe_unused]] std::int64_t count) noexcept {
    if constexpr (std::is_pointer_v<T>) {
        using Pointee = std::remove_pointer_t<T>;
        using Element = std::remove_const_t<Pointee>;
        if constexpr (std::is_const_v<Pointee> && std::is_void_v<Element>) {
            // A block of bytes after its size (push constants), else its address.
            h.number(arg != nullptr);
            if (arg && count >= 0 && count <= kMaxBytes) {
                h.bytes(arg, static_cast<std::size_t>(count));
            } else {
                h.number(reinterpret_cast<std::uintptr_t>(arg));
            }
        } else if constexpr (std::is_const_v<Pointee> && IsComplete<Element>::value) {
            // A structure, or an array after its count.
            h.number(arg != nullptr);
            const std::int64_t n = count < 0 ? 1 : (count > kMaxElements ? kMaxElements : count);
            if (arg) {
                h.bytes(arg, static_cast<std::size_t>(n) * sizeof(Element));
            }
        } else if constexpr (!std::is_const_v<Pointee> && !std::is_void_v<Pointee> &&
                             IsComplete<Pointee>::value) {
            // An output: compared after the call (hashOutput).
        } else {
            h.number(reinterpret_cast<std::uintptr_t>(arg)); // a handle, or an output with no type (void*)
        }
    } else if constexpr (std::is_enum_v<T> || std::is_integral_v<T>) {
        h.number(static_cast<std::uint64_t>(arg));
    } else {
        static_assert(std::is_trivially_copyable_v<T>, "an argument by value is hashed as bytes");
        h.bytes(&arg, sizeof(T));
    }
}

// One argument after the call: what an output pointer points at (its first element).
template <typename T>
void hashOutput([[maybe_unused]] ArgHash& h, [[maybe_unused]] const T& arg) noexcept {
    if constexpr (std::is_pointer_v<T>) {
        using Pointee = std::remove_pointer_t<T>;
        if constexpr (!std::is_const_v<Pointee> && !std::is_void_v<Pointee> && IsComplete<Pointee>::value) {
            h.number(arg != nullptr);
            if (arg) {
                h.bytes(arg, sizeof(Pointee));
            }
        }
    }
}

template <typename T>
std::int64_t countOf([[maybe_unused]] const T& arg) noexcept {
    if constexpr (std::is_same_v<T, std::uint32_t>) {
        return static_cast<std::int64_t>(arg);
    } else {
        return -1;
    }
}

template <typename... A>
std::uint64_t hashInputs(const A&... args) noexcept {
    ArgHash h;
    std::int64_t before = -1;
    ((hashInput(h, args, before), before = countOf(args)), ...);
    return h.value();
}

// The outputs and the result (`result`: the returned value as a number, 0 for void).
template <typename... A>
std::uint64_t hashOutputs(std::uint64_t result, const A&... args) noexcept {
    ArgHash h;
    h.number(result);
    (hashOutput(h, args), ...);
    return h.value();
}

// What became of a call NGX made through a hooked function, once the hook returned.
enum class Verdict {
    Unchanged,     // reached the next layer once, same arguments, same outputs and result
    Rewritten,     // reached it with other arguments
    Dropped,       // never reached it (or another function instead)
    Doubled,       // reached it more than once
    ResultChanged, // the hook changed the outputs or the result on the way back
};
inline constexpr int kVerdicts = 5;

inline const char* verdictName(Verdict v) noexcept {
    switch (v) {
    case Verdict::Unchanged:
        return "unchanged";
    case Verdict::Rewritten:
        return "rewritten";
    case Verdict::Dropped:
        return "dropped";
    case Verdict::Doubled:
        return "doubled";
    case Verdict::ResultChanged:
        return "result changed";
    }
    return "unknown";
}

// A call at the bottom while inside NGX: the next layer's half of the call in progress, or work of the
// layer's own
// (`Added`: no call of that function by NGX is in progress on this thread).
enum class Bottom { Passed, Rewritten, Doubled, Added, Unfollowed };

// One thread's hooked calls by NGX in progress, innermost last. Calls nest only when a hook calls a hooked
// function through the top itself; past kDepth they are not followed, and while one such is in progress no
// bottom call is judged (Unfollowed).
class CallStack {
public:
    static constexpr int kDepth = 8;

    // NGX called hooked function `fn` with inputs `in`. False when too deep: then leave() is not called for
    // it.
    bool enter(int fn, std::uint64_t in) noexcept {
        if (depth_ >= kDepth) {
            ++overflow_;
            return false;
        }
        frames_[static_cast<std::size_t>(depth_++)] = Frame{fn, in};
        return true;
    }

    // A hook called the next layer's `fn` with inputs `in`.
    Bottom reach(int fn, std::uint64_t in) noexcept {
        if (overflow_ > 0) {
            return Bottom::Unfollowed;
        }
        if (depth_ == 0 || inner().fn != fn) {
            return Bottom::Added;
        }
        Frame& f = inner();
        if (f.reached) {
            f.doubled = true;
            return Bottom::Doubled;
        }
        f.reached = true;
        if (in != f.in) {
            f.rewritten = true;
            return Bottom::Rewritten;
        }
        return Bottom::Passed;
    }

    // The next layer's `fn` returned with outputs and result `out` (after a reach() that was not Added).
    void reached(int fn, std::uint64_t out) noexcept {
        if (overflow_ == 0 && depth_ > 0 && inner().fn == fn) {
            inner().out = out;
        }
    }

    // The hook returned to NGX with outputs and result `out` (after an enter() that returned true).
    Verdict leave(std::uint64_t out) noexcept {
        if (depth_ == 0) {
            return Verdict::Unchanged;
        }
        const Frame f = frames_[static_cast<std::size_t>(--depth_)];
        if (!f.reached) {
            return Verdict::Dropped;
        }
        if (f.doubled) {
            return Verdict::Doubled;
        }
        if (f.rewritten) {
            return Verdict::Rewritten;
        }
        return out == f.out ? Verdict::Unchanged : Verdict::ResultChanged;
    }

    // The hook of a call too deep to follow (enter() returned false) returned.
    void leaveOverflow() noexcept {
        if (overflow_ > 0) {
            --overflow_;
        }
    }

    [[nodiscard]] int depth() const noexcept { return depth_; }

private:
    struct Frame {
        int fn = -1;
        std::uint64_t in = 0;
        bool reached = false;
        bool rewritten = false;
        bool doubled = false;
        std::uint64_t out = 0;
    };
    Frame& inner() noexcept { return frames_[static_cast<std::size_t>(depth_ - 1)]; }

    std::array<Frame, kDepth> frames_{};
    int depth_ = 0;
    int overflow_ = 0;
};

} // namespace evr::vkcore::ngx_passthru
