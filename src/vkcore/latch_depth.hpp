#pragma once

// How far the render latch trails the camera hook (docs/rig-findings/engine-facts.md, "Pipeline depth"): at
// each latch the game view it took is numbered against the newest one the camera hook had written then, and
// the 10 s line counts the latches by that distance. Kept apart from the layer so it is unit-tested without
// the game.

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>

namespace evr::vkcore::latch_depth {

// The newest view, 1 behind, 2 behind, 3 or more behind.
inline constexpr std::size_t kBuckets = 4;

// The bucket of a latch that took view `latched` while `newest` was the newest written (a latched view never
// newer than the newest; one that is counts as the newest).
std::size_t bucket(std::uint64_t newest, std::uint64_t latched);

// "the newest 118, 1 behind 2, 2 behind 0, 3 or more behind 0".
std::string formatCounts(const std::array<std::uint64_t, kBuckets>& counts);

} // namespace evr::vkcore::latch_depth
