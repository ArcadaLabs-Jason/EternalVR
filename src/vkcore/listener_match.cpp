#include "vkcore/listener_match.hpp"

#include "xr_math/head_aim.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace evr::vkcore::listener_match {

namespace {

constexpr float kAxisNoise = 1e-5f;   // unit vectors
constexpr float kOriginNoise = 1e-3f; // engine units

xr_math::IdViewAxis rows(const View& v) {
    const auto& a = v.axis;
    return {{a[0], a[1], a[2]}, {a[3], a[4], a[5]}, {a[6], a[7], a[8]}};
}

float wrappedAbs(float degrees) {
    return std::fabs(xr_math::normalize180(degrees));
}

void keepLargest(Gap& kept, const Gap& g) {
    kept.yaw = std::max(kept.yaw, g.yaw);
    kept.pitch = std::max(kept.pitch, g.pitch);
    kept.roll = std::max(kept.roll, g.roll);
    kept.metres = std::max(kept.metres, g.metres);
}

} // namespace

bool same(const View& a, const View& b) {
    for (std::size_t i = 0; i < a.axis.size(); ++i) {
        if (!(std::fabs(a.axis[i] - b.axis[i]) <= kAxisNoise)) {
            return false;
        }
    }
    for (std::size_t i = 0; i < a.origin.size(); ++i) {
        if (!(std::fabs(a.origin[i] - b.origin[i]) <= kOriginNoise)) {
            return false;
        }
    }
    return true;
}

Match match(const View& listener, const std::array<Written, kRecent>& recent) {
    std::size_t newest = kRecent;
    for (std::size_t i = 0; i < kRecent; ++i) {
        if (recent[i].seq != 0 && (newest == kRecent || recent[i].seq > recent[newest].seq)) {
            newest = i;
        }
    }
    if (newest == kRecent) {
        return {};
    }
    // The newest first: a still head writes the same view twice.
    if (same(listener, recent[newest].head)) {
        return {Kind::HeadNewest, newest};
    }
    for (std::size_t i = 0; i < kRecent; ++i) {
        if (recent[i].seq != 0 && same(listener, recent[i].head)) {
            return {Kind::HeadOlder, i};
        }
    }
    for (std::size_t i = 0; i < kRecent; ++i) {
        if (recent[i].seq != 0 && same(listener, recent[i].game)) {
            return {Kind::GameOwn, i};
        }
    }
    return {Kind::Neither, newest};
}

Gap gap(const View& listener, const View& other, float unitsPerMetre) {
    const xr_math::IdAngles a = xr_math::anglesFromAxis(rows(listener));
    const xr_math::IdAngles b = xr_math::anglesFromAxis(rows(other));
    Gap g;
    g.yaw = wrappedAbs(a.yaw - b.yaw);
    g.pitch = wrappedAbs(a.pitch - b.pitch);
    g.roll = wrappedAbs(a.roll - b.roll);
    const float dx = listener.origin[0] - other.origin[0];
    const float dy = listener.origin[1] - other.origin[1];
    const float dz = listener.origin[2] - other.origin[2];
    const float units = std::sqrt(dx * dx + dy * dy + dz * dz);
    g.metres = unitsPerMetre > 0.0f ? units / unitsPerMetre : units;
    return g;
}

void Window::add(Kind kind, bool sameBlockRead, const Gap& body, const Gap& head) {
    ++counts[static_cast<std::size_t>(kind)];
    if (sameBlockRead) {
        ++sameBlock;
    }
    keepLargest(fromBody, body);
    keepLargest(fromHead, head);
}

std::uint64_t Window::calls() const {
    std::uint64_t n = 0;
    for (const std::uint64_t c : counts) {
        n += c;
    }
    return n;
}

std::string format(const Window& w) {
    char text[512];
    std::snprintf(
        text, sizeof(text),
        "%llu call(s): the head view written last %llu, an older head view %llu, the game's own view "
        "%llu, neither %llu; read from the written block %llu; from the body up to yaw %.1f, pitch "
        "%.1f, roll %.1f deg, %.3f m; from the head view up to yaw %.1f, pitch %.1f, roll %.1f deg, "
        "%.3f m",
        static_cast<unsigned long long>(w.calls()), static_cast<unsigned long long>(w.counts[0]),
        static_cast<unsigned long long>(w.counts[1]), static_cast<unsigned long long>(w.counts[2]),
        static_cast<unsigned long long>(w.counts[3]), static_cast<unsigned long long>(w.sameBlock),
        static_cast<double>(w.fromBody.yaw), static_cast<double>(w.fromBody.pitch),
        static_cast<double>(w.fromBody.roll), static_cast<double>(w.fromBody.metres),
        static_cast<double>(w.fromHead.yaw), static_cast<double>(w.fromHead.pitch),
        static_cast<double>(w.fromHead.roll), static_cast<double>(w.fromHead.metres));
    return text;
}

} // namespace evr::vkcore::listener_match
