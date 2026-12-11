#include "vkcore/latch_depth.hpp"

namespace evr::vkcore::latch_depth {

std::size_t bucket(std::uint64_t newest, std::uint64_t latched) {
    if (latched >= newest) {
        return 0;
    }
    const std::uint64_t behind = newest - latched;
    return behind >= kBuckets - 1 ? kBuckets - 1 : static_cast<std::size_t>(behind);
}

std::string formatCounts(const std::array<std::uint64_t, kBuckets>& counts) {
    return "the newest " + std::to_string(counts[0]) + ", 1 behind " + std::to_string(counts[1]) +
           ", 2 behind " + std::to_string(counts[2]) + ", 3 or more behind " + std::to_string(counts[3]);
}

} // namespace evr::vkcore::latch_depth
