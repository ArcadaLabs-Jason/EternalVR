#include "vkcore/latch_depth.hpp"

#include <doctest/doctest.h>

#include <array>
#include <cstdint>

namespace ld = evr::vkcore::latch_depth;

TEST_CASE("a latch is counted by how far its view trails the newest the camera hook wrote") {
    CHECK(ld::bucket(10, 10) == 0);
    CHECK(ld::bucket(10, 9) == 1);
    CHECK(ld::bucket(10, 8) == 2);
    CHECK(ld::bucket(10, 7) == 3);
    CHECK(ld::bucket(10, 1) == 3);  // 3 or more behind
    CHECK(ld::bucket(10, 11) == 0); // never ahead of the newest; counted as the newest
    CHECK(ld::bucket(1, 0) == 1);
}

TEST_CASE("the counts line names each distance") {
    const std::array<std::uint64_t, ld::kBuckets> counts{118, 2, 0, 1};
    CHECK(ld::formatCounts(counts) == "the newest 118, 1 behind 2, 2 behind 0, 3 or more behind 1");
}
