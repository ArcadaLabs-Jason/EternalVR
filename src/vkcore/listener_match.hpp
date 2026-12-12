#pragma once

// What the game's audio listener was given, against the views the camera hook wrote (docs/rig-findings/
// audio-listener.md). The engine's listener job hands each local player's render view (vieworg, viewaxis) to
// the sound system once a frame; the watch (listener_watch.hpp) compares each of those with the head views
// the camera hook wrote last and with the game's own view beneath them (the body), and a 10 s line says which
// one the listener followed. Kept apart from the layer so it is unit-tested without the game.

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>

namespace evr::vkcore::listener_match {

// A view as the engine keeps it: vieworg and the rows of viewaxis (forward, left, up).
struct View {
    std::array<float, 3> origin{};
    std::array<float, 9> axis{1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f};
};

// One view the camera hook wrote: the head view, and the game's own view it replaced.
struct Written {
    std::uint64_t seq = 0;       // 0: an empty slot
    const void* where = nullptr; // the renderView_t written
    View head;
    View game;
};

inline constexpr std::size_t kRecent = 4; // the newest writes kept, a ring by seq

// What a listener call carried.
enum class Kind : std::uint8_t {
    HeadNewest, // the head view the camera hook wrote last
    HeadOlder,  // an older head view still in the ring
    GameOwn,    // the game's own view under one of the writes (the body, before the head went in)
    Neither,    // none of those (a view the camera hook left as the game made it, a menu)
};
inline constexpr std::size_t kKinds = 4;

// The two views are the same within float noise (the listener reads the very values written).
bool same(const View& a, const View& b);

// The kind of `listener` against the writes in `recent` (any order), and which slot it matched (kRecent for
// none; for Neither, the newest slot, so the gaps can still be told).
struct Match {
    Kind kind = Kind::Neither;
    std::size_t slot = kRecent;
};
Match match(const View& listener, const std::array<Written, kRecent>& recent);

// How far `listener` is from `other`: yaw, pitch and roll (degrees, absolute, wrapped) and the distance
// between the origins in metres.
struct Gap {
    float yaw = 0.0f;
    float pitch = 0.0f;
    float roll = 0.0f;
    float metres = 0.0f;
};
Gap gap(const View& listener, const View& other, float unitsPerMetre);

// One 10 s window of listener calls.
struct Window {
    std::array<std::uint64_t, kKinds> counts{};
    std::uint64_t sameBlock = 0; // calls that read the renderView_t the matched write went into
    Gap fromBody;                // the largest of each listener-to-game's-own-view gap
    Gap fromHead;                // the largest of each listener-to-head-view gap
    void add(Kind kind, bool sameBlockRead, const Gap& body, const Gap& head);
    [[nodiscard]] std::uint64_t calls() const;
};

// "600 call(s): the head view written last 598, an older head view 2, the game's own view 0, neither 0; read
// from the written block 600; from the body up to yaw 19.9, pitch 4.0, roll 0.0 deg, 0.120 m; from the head
// view up to yaw 0.0, pitch 0.0, roll 0.0 deg, 0.000 m".
std::string format(const Window& window);

} // namespace evr::vkcore::listener_match
