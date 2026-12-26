#include "vkcore/ngx_passthru_book.hpp"

#include <doctest/doctest.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>

using evr::vkcore::ngx_passthru::Bottom;
using evr::vkcore::ngx_passthru::CallStack;
using evr::vkcore::ngx_passthru::hashInputs;
using evr::vkcore::ngx_passthru::hashOutputs;
using evr::vkcore::ngx_passthru::kMaxElements;
using evr::vkcore::ngx_passthru::Mode;
using evr::vkcore::ngx_passthru::parseMode;
using evr::vkcore::ngx_passthru::Verdict;
using evr::vkcore::ngx_passthru::verdictName;

namespace {

// Stand-ins for Vulkan's types: an opaque handle, a create info, a barrier (without padding: a copy's padding
// bytes need not be the original's).
struct Handle_T;
using Handle = Handle_T*;
struct CreateInfo {
    std::uint64_t sType = 14;
    const void* pNext = nullptr;
    std::uint32_t usage = 0x10;
    std::uint32_t width = 2048;
};
struct Barrier {
    std::uint32_t srcAccess = 1;
    std::uint32_t dstAccess = 2;
    Handle image = nullptr;
};
enum class Stage : std::uint32_t { Compute = 0x800, All = 0x10000 };

Handle handle(std::uintptr_t value) {
    return reinterpret_cast<Handle>(value);
}

} // namespace

TEST_CASE(
    "the switch: 1 is the check, fault and unscoped the check with a planted fault, anything else off") {
    CHECK(parseMode(L"1") == Mode::On);
    CHECK(parseMode(L"fault") == Mode::Fault);
    CHECK(parseMode(L"unscoped") == Mode::Unscoped);
    CHECK(parseMode(L"Unscoped") == Mode::Off);
    CHECK(parseMode(L"") == Mode::Off);
    CHECK(parseMode(L"0") == Mode::Off);
    CHECK(parseMode(L"on") == Mode::Off);
    CHECK(parseMode(L"Fault") == Mode::Off);
}

TEST_CASE("a structure is compared by its contents: a copy matches, a changed field does not") {
    const CreateInfo info;
    CreateInfo copy = info;
    const Handle device = handle(0x1000);
    Handle* out = nullptr;
    const std::uint64_t original = hashInputs(device, &info, out);
    CHECK(hashInputs(device, static_cast<const CreateInfo*>(&copy), out) == original);
    copy.usage |= 0x1; // TRANSFER_SRC added, as the UI layer's image hook does to its candidates
    CHECK(hashInputs(device, static_cast<const CreateInfo*>(&copy), out) != original);
    copy = info;
    int chained = 0;
    copy.pNext = &chained; // a structure put in front of the chain
    CHECK(hashInputs(device, static_cast<const CreateInfo*>(&copy), out) != original);
    CHECK(hashInputs(handle(0x2000), &info, out) != original); // another handle
    const CreateInfo* none = nullptr;
    CHECK(hashInputs(device, none, out) != original);
}

TEST_CASE("an array after its count is compared element by element, and nothing past the count") {
    std::array<Barrier, 3> barriers{};
    const Handle cb = handle(0x30);
    const std::uint64_t two =
        hashInputs(cb, Stage::Compute, std::uint32_t{2}, static_cast<const Barrier*>(barriers.data()));
    barriers[2].dstAccess = 99; // past the count
    CHECK(hashInputs(cb, Stage::Compute, std::uint32_t{2}, static_cast<const Barrier*>(barriers.data())) ==
          two);
    barriers[1].dstAccess = 99; // the second of two
    CHECK(hashInputs(cb, Stage::Compute, std::uint32_t{2}, static_cast<const Barrier*>(barriers.data())) !=
          two);
    barriers[1].dstAccess = 2;
    CHECK(hashInputs(cb, Stage::All, std::uint32_t{2}, static_cast<const Barrier*>(barriers.data())) != two);
    CHECK(hashInputs(cb, Stage::Compute, std::uint32_t{3}, static_cast<const Barrier*>(barriers.data())) !=
          two);
    // A count no array could have is read only up to kMaxElements.
    std::array<std::uint32_t, static_cast<std::size_t>(kMaxElements) + 1> big{};
    const std::uint64_t capped =
        hashInputs(std::uint32_t{0xFFFFFFFFu}, static_cast<const std::uint32_t*>(big.data()));
    big.back() = 7;
    CHECK(hashInputs(std::uint32_t{0xFFFFFFFFu}, static_cast<const std::uint32_t*>(big.data())) == capped);
}

TEST_CASE("a block of bytes after its size is compared by its bytes, without a size by its address") {
    std::array<unsigned char, 16> push{};
    const std::uint64_t bytes = hashInputs(std::uint32_t{16}, static_cast<const void*>(push.data()));
    std::array<unsigned char, 16> same{};
    CHECK(hashInputs(std::uint32_t{16}, static_cast<const void*>(same.data())) == bytes);
    same[15] = 1;
    CHECK(hashInputs(std::uint32_t{16}, static_cast<const void*>(same.data())) != bytes);
    const std::uint64_t address = hashInputs(std::uint64_t{16}, static_cast<const void*>(push.data()));
    CHECK(hashInputs(std::uint64_t{16}, static_cast<const void*>(same.data())) != address);
}

TEST_CASE("an output is left out of the inputs and compared after the call, with the result") {
    const Handle device = handle(0x1000);
    Handle made = handle(0x50);
    Handle other = handle(0x60);
    CHECK(hashInputs(device, &made) == hashInputs(device, &other));
    const std::uint64_t out = hashOutputs(0, device, &made);
    CHECK(hashOutputs(0, device, &other) != out);
    CHECK(hashOutputs(1, device, &made) != out); // another result
    made = other;
    CHECK(hashOutputs(0, device, &made) == hashOutputs(0, device, &other));
}

TEST_CASE(
    "a call that reaches the next layer once with the same arguments and comes back the same is unchanged") {
    CallStack s;
    REQUIRE(s.enter(3, 100));
    CHECK(s.reach(3, 100) == Bottom::Passed);
    s.reached(3, 7);
    CHECK(s.leave(7) == Verdict::Unchanged);
    CHECK(s.depth() == 0);
}

TEST_CASE("each way a hook can touch the call has its own verdict") {
    CallStack s;
    REQUIRE(s.enter(3, 100));
    CHECK(s.reach(3, 101) == Bottom::Rewritten);
    s.reached(3, 7);
    CHECK(s.leave(7) == Verdict::Rewritten);

    REQUIRE(s.enter(3, 100));
    CHECK(s.leave(7) == Verdict::Dropped); // the hook never called the next layer

    REQUIRE(s.enter(3, 100));
    CHECK(s.reach(3, 100) == Bottom::Passed);
    s.reached(3, 7);
    CHECK(s.reach(3, 100) == Bottom::Doubled);
    s.reached(3, 7);
    CHECK(s.leave(7) == Verdict::Doubled);

    REQUIRE(s.enter(3, 100));
    CHECK(s.reach(3, 100) == Bottom::Passed);
    s.reached(3, 7);
    CHECK(s.leave(8) == Verdict::ResultChanged); // the hook changed the handle it hands back

    REQUIRE(s.enter(3, 100));
    CHECK(s.reach(4, 100) == Bottom::Added); // another function instead
    CHECK(s.leave(7) == Verdict::Dropped);
    CHECK(s.depth() == 0);
    for (const Verdict v : {Verdict::Unchanged, Verdict::Rewritten, Verdict::Dropped, Verdict::Doubled,
                            Verdict::ResultChanged}) {
        CHECK(std::string(verdictName(v)) != "unknown");
    }
}

TEST_CASE("a call of the layer's own inside NGX is added, and the call it came in leaves unchanged") {
    CallStack s;
    CHECK(s.reach(5, 1) == Bottom::Added); // no call by NGX in progress on this thread
    REQUIRE(s.enter(5, 100));
    CHECK(s.reach(9, 200) == Bottom::Added); // the hook records a command of its own first
    CHECK(s.reach(5, 100) == Bottom::Passed);
    s.reached(5, 7);
    CHECK(s.leave(7) == Verdict::Unchanged);
}

TEST_CASE("nested calls are judged each by their own frame") {
    CallStack s;
    REQUIRE(s.enter(1, 10));
    REQUIRE(s.enter(2, 20)); // the hook of 1 called hooked function 2 through the top
    CHECK(s.reach(2, 20) == Bottom::Passed);
    s.reached(2, 0);
    CHECK(s.leave(0) == Verdict::Unchanged);
    CHECK(s.reach(1, 11) == Bottom::Rewritten);
    s.reached(1, 0);
    CHECK(s.leave(0) == Verdict::Rewritten);
}

TEST_CASE("calls nested past the depth are not followed, and nothing is judged while one runs") {
    CallStack s;
    for (int i = 0; i < CallStack::kDepth; ++i) {
        REQUIRE(s.enter(i, 0));
    }
    CHECK_FALSE(s.enter(99, 0));
    CHECK(s.reach(99, 0) == Bottom::Unfollowed);
    CHECK(s.reach(1, 5) == Bottom::Unfollowed);
    s.leaveOverflow();
    CHECK(s.reach(CallStack::kDepth - 1, 0) == Bottom::Passed);
    s.reached(CallStack::kDepth - 1, 0);
    CHECK(s.leave(0) == Verdict::Unchanged);
}

TEST_CASE(
    "a hook that widens a barrier's source stages, the planted fault, is found; one that copies it is not") {
    // NGX's barrier at the top, and what two hooks pass to the next layer.
    const Handle cb = handle(0x30);
    const std::array<Barrier, 1> barrier{{{4, 8, handle(0x70)}}};
    const auto* p = barrier.data();
    const std::uint64_t in = hashInputs(cb, Stage::Compute, std::uint32_t{1}, p);

    CallStack s;
    REQUIRE(s.enter(0, in));
    const std::array<Barrier, 1> copy = barrier;
    CHECK(s.reach(0, hashInputs(cb, Stage::Compute, std::uint32_t{1},
                                static_cast<const Barrier*>(copy.data()))) == Bottom::Passed);
    s.reached(0, hashOutputs(0, cb));
    CHECK(s.leave(hashOutputs(0, cb)) == Verdict::Unchanged);

    REQUIRE(s.enter(0, in));
    CHECK(s.reach(0, hashInputs(cb, Stage::All, std::uint32_t{1}, p)) == Bottom::Rewritten);
    s.reached(0, hashOutputs(0, cb));
    CHECK(s.leave(hashOutputs(0, cb)) == Verdict::Rewritten);
}
