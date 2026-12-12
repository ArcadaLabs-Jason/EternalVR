#include "vkcore/listener_match.hpp"

#include <doctest/doctest.h>

#include <array>
#include <cmath>

namespace lm = evr::vkcore::listener_match;

namespace {

// A level view at `yawDegrees` (id Tech: yaw about +Z, forward +X at 0, left +Y).
lm::View levelView(float yawDegrees, float x = 0.0f, float y = 0.0f, float z = 0.0f) {
    const float r = yawDegrees * 3.14159265f / 180.0f;
    const float c = std::cos(r);
    const float s = std::sin(r);
    lm::View v;
    v.origin = {x, y, z};
    v.axis = {c, s, 0.0f, -s, c, 0.0f, 0.0f, 0.0f, 1.0f};
    return v;
}

lm::Written written(std::uint64_t seq, const lm::View& head, const lm::View& game) {
    lm::Written w;
    w.seq = seq;
    w.head = head;
    w.game = game;
    return w;
}

} // namespace

TEST_CASE("a listener given the newest head view is told from an older one and from the body") {
    std::array<lm::Written, lm::kRecent> recent{};
    recent[1] = written(5, levelView(30.0f), levelView(10.0f));
    recent[2] = written(6, levelView(35.0f, 1.0f, 0.0f, 0.0f), levelView(10.0f));

    const lm::Match newest = lm::match(levelView(35.0f, 1.0f, 0.0f, 0.0f), recent);
    CHECK(newest.kind == lm::Kind::HeadNewest);
    CHECK(newest.slot == 2);

    const lm::Match older = lm::match(levelView(30.0f), recent);
    CHECK(older.kind == lm::Kind::HeadOlder);
    CHECK(older.slot == 1);

    const lm::Match body = lm::match(levelView(10.0f), recent);
    CHECK(body.kind == lm::Kind::GameOwn);

    const lm::Match neither = lm::match(levelView(90.0f), recent);
    CHECK(neither.kind == lm::Kind::Neither);
    CHECK(neither.slot == 2); // the newest, for the gaps
}

TEST_CASE("with nothing written the listener matches nothing") {
    const std::array<lm::Written, lm::kRecent> recent{};
    const lm::Match m = lm::match(levelView(0.0f), recent);
    CHECK(m.kind == lm::Kind::Neither);
    CHECK(m.slot == lm::kRecent);
}

TEST_CASE("float noise is the same view; a moved origin or a turned axis is not") {
    const lm::View a = levelView(20.0f, 100.0f, 50.0f, 1.7f);
    lm::View b = a;
    b.axis[0] += 1e-6f;
    b.origin[2] += 1e-4f;
    CHECK(lm::same(a, b));
    b.origin[0] += 0.01f;
    CHECK_FALSE(lm::same(a, b));
    CHECK_FALSE(lm::same(a, levelView(20.1f, 100.0f, 50.0f, 1.7f)));
}

TEST_CASE("the gap is yaw, pitch, roll and metres, wrapped") {
    const lm::Gap g = lm::gap(levelView(170.0f, 0.0f, 0.3f, 0.0f), levelView(-170.0f), 1.0f);
    CHECK(g.yaw == doctest::Approx(20.0f).epsilon(1e-4));
    CHECK(g.pitch == doctest::Approx(0.0f));
    CHECK(g.roll == doctest::Approx(0.0f));
    CHECK(g.metres == doctest::Approx(0.3f));
    // 39.37 units per metre (inches): 3.937 units is 0.1 m.
    const lm::Gap inches = lm::gap(levelView(0.0f, 3.937f, 0.0f, 0.0f), levelView(0.0f), 39.37f);
    CHECK(inches.metres == doctest::Approx(0.1f));
}

TEST_CASE("the gap reads pitch and roll from the axis") {
    // Pitched 30 degrees down (id Tech pitch is positive down): forward (cos, 0, -sin), up (sin, 0, cos).
    const float r = 30.0f * 3.14159265f / 180.0f;
    lm::View pitched;
    pitched.axis = {std::cos(r), 0.0f, -std::sin(r), 0.0f, 1.0f, 0.0f, std::sin(r), 0.0f, std::cos(r)};
    const lm::Gap g = lm::gap(pitched, levelView(0.0f), 1.0f);
    CHECK(g.pitch == doctest::Approx(30.0f).epsilon(1e-3));
    CHECK(g.yaw == doctest::Approx(0.0f));
}

TEST_CASE("a window counts each kind and keeps the largest gaps") {
    lm::Window w;
    w.add(lm::Kind::HeadNewest, true, {20.0f, 1.0f, 0.0f, 0.1f}, {});
    w.add(lm::Kind::HeadNewest, true, {5.0f, 3.0f, 0.0f, 0.05f}, {});
    w.add(lm::Kind::HeadOlder, false, {1.0f, 0.0f, 0.0f, 0.0f}, {0.5f, 0.0f, 0.0f, 0.0f});
    CHECK(w.calls() == 3);
    CHECK(w.counts[0] == 2);
    CHECK(w.counts[1] == 1);
    CHECK(w.sameBlock == 2);
    CHECK(w.fromBody.yaw == doctest::Approx(20.0f));
    CHECK(w.fromBody.pitch == doctest::Approx(3.0f));
    CHECK(w.fromBody.metres == doctest::Approx(0.1f));
    CHECK(w.fromHead.yaw == doctest::Approx(0.5f));
    CHECK(
        lm::format(w) ==
        "3 call(s): the head view written last 2, an older head view 1, the game's own view 0, neither 0; "
        "read "
        "from the written block 2; from the body up to yaw 20.0, pitch 3.0, roll 0.0 deg, 0.100 m; from the "
        "head view up to yaw 0.5, pitch 0.0, roll 0.0 deg, 0.000 m");
}
