#include "features/comfort/screen_particles.hpp"

#include <doctest/doctest.h>

#include <optional>
#include <string>
#include <string_view>

using namespace evr::comfort;

TEST_CASE("screen particles: names parse back, any case and spacing") {
    for (const ScreenParticles mode : {ScreenParticles::Hidden, ScreenParticles::Game}) {
        const auto parsed = parseScreenParticles(screenParticlesName(mode));
        REQUIRE(parsed.has_value());
        CHECK(*parsed == mode);
    }
    CHECK(parseScreenParticles("  Game ") == ScreenParticles::Game);
    CHECK(parseScreenParticles("HIDDEN") == ScreenParticles::Hidden);
    CHECK(std::string(screenParticlesName(ScreenParticles::Hidden)) == "hidden");
    CHECK(std::string(screenParticlesName(ScreenParticles::Game)) == "game");
}

TEST_CASE("screen particles: anything else is not a value") {
    CHECK_FALSE(parseScreenParticles("").has_value());
    CHECK_FALSE(parseScreenParticles("  ").has_value());
    CHECK_FALSE(parseScreenParticles("0").has_value());
    CHECK_FALSE(parseScreenParticles("off").has_value());
    CHECK_FALSE(parseScreenParticles("games").has_value());
    CHECK_FALSE(parseScreenParticles("hid den").has_value());
}

TEST_CASE("screen particles: unset or empty is hidden, an unknown value is hidden and flagged") {
    bool known = false;
    CHECK(screenParticlesFrom(std::nullopt, known) == ScreenParticles::Hidden);
    CHECK(known);
    CHECK(screenParticlesFrom(std::string_view("   "), known) == ScreenParticles::Hidden);
    CHECK(known);
    CHECK(screenParticlesFrom(std::string_view("game"), known) == ScreenParticles::Game);
    CHECK(known);
    CHECK(screenParticlesFrom(std::string_view("hidden"), known) == ScreenParticles::Hidden);
    CHECK(known);
    CHECK(screenParticlesFrom(std::string_view("keep"), known) == ScreenParticles::Hidden);
    CHECK_FALSE(known);
}

TEST_CASE("screen particles: hidden only by default and only while the guard allows touching the game") {
    CHECK(hideScreenParticle(ScreenParticles::Hidden, true));
    CHECK_FALSE(hideScreenParticle(ScreenParticles::Hidden, false));
    CHECK_FALSE(hideScreenParticle(ScreenParticles::Game, true));
    CHECK_FALSE(hideScreenParticle(ScreenParticles::Game, false));
}
