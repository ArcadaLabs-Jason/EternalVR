#include "features/input/arcade.hpp"

#include <doctest/doctest.h>

#include <cstdint>
#include <limits>
#include <ostream>

using evr::input::arcadePad;
using evr::input::ArcadeReading;
using evr::input::ArcadeScreen;
using evr::input::arcadeScreenFor;
using evr::input::ArcadeWatch;
using evr::input::Hand;
using evr::input::InputFrame;
using evr::input::PadState;
namespace pad = evr::input::pad_button;
namespace screen = evr::input::doom_classic_screen;

namespace {

ArcadeReading upAt(int s) {
    ArcadeReading r;
    r.read = true;
    r.inhibited = true;
    r.doomComputer = true;
    r.activatorIsPlayer = true;
    r.screen = s;
    return r;
}

ArcadeReading closed() {
    ArcadeReading r;
    r.read = true;
    return r;
}

} // namespace

TEST_CASE("the computer's screens: its menus, classic DOOM, anything else closed") {
    CHECK(arcadeScreenFor(upAt(screen::kRootMenu)) == ArcadeScreen::Menu);
    CHECK(arcadeScreenFor(upAt(screen::kFileMenu)) == ArcadeScreen::Menu);
    CHECK(arcadeScreenFor(upAt(screen::kLoginMenu)) == ArcadeScreen::Menu);
    CHECK(arcadeScreenFor(upAt(screen::kInstallMenu)) == ArcadeScreen::Menu);
    CHECK(arcadeScreenFor(upAt(screen::kPlayScreen)) == ArcadeScreen::Classic);
    CHECK(arcadeScreenFor(upAt(5)) == ArcadeScreen::Closed);
    CHECK(arcadeScreenFor(upAt(-1)) == ArcadeScreen::Closed);
}

TEST_CASE("the computer is up only while it holds the player who activated it") {
    ArcadeReading r = upAt(screen::kFileMenu);
    r.inhibited = false;
    CHECK(arcadeScreenFor(r) == ArcadeScreen::Closed);
    r = upAt(screen::kFileMenu);
    r.doomComputer = false; // another interactable (a codex screen, the jukebox)
    CHECK(arcadeScreenFor(r) == ArcadeScreen::Closed);
    r = upAt(screen::kFileMenu);
    r.activatorIsPlayer = false;
    CHECK(arcadeScreenFor(r) == ArcadeScreen::Closed);
    r = upAt(screen::kFileMenu);
    r.read = false;
    CHECK(arcadeScreenFor(r) == ArcadeScreen::Closed);
    CHECK(arcadeScreenFor(ArcadeReading{}) == ArcadeScreen::Closed);
}

TEST_CASE("the watch opens at once and closes after three closed readings in a row") {
    ArcadeWatch w;
    CHECK(w.screen() == ArcadeScreen::Closed);
    CHECK(w.update(closed()) == ArcadeScreen::Closed);
    CHECK(w.update(upAt(screen::kFileMenu)) == ArcadeScreen::Menu);
    CHECK(w.update(closed()) == ArcadeScreen::Menu);
    CHECK(w.update(ArcadeReading{}) == ArcadeScreen::Menu);              // a failed read counts as closed
    CHECK(w.update(upAt(screen::kPlayScreen)) == ArcadeScreen::Classic); // the run starts again
    CHECK(w.update(closed()) == ArcadeScreen::Classic);
    CHECK(w.update(closed()) == ArcadeScreen::Classic);
    CHECK(w.update(closed()) == ArcadeScreen::Closed);
    CHECK(w.update(closed()) == ArcadeScreen::Closed);
    CHECK(w.update(upAt(screen::kFileMenu)) == ArcadeScreen::Menu);
}

TEST_CASE("the watch's close count is at least one reading") {
    ArcadeWatch w(0);
    CHECK(w.update(upAt(screen::kFileMenu)) == ArcadeScreen::Menu);
    CHECK(w.update(closed()) == ArcadeScreen::Closed);
}

TEST_CASE("no pad while the computer is closed") {
    InputFrame f;
    f.right.trigger = 1.0f;
    f.right.primaryButton = true;
    f.left.stick = {0.0f, 1.0f};
    CHECK(arcadePad(f, Hand::Right, ArcadeScreen::Closed) == PadState{});
}

TEST_CASE("right-handed: the left stick moves, the right stick turns, the right trigger fires") {
    InputFrame f;
    f.left.stick = {0.5f, 1.0f};
    f.right.stick = {-1.0f, 0.0f};
    f.right.trigger = 1.0f;
    f.left.trigger = 0.5f;
    const PadState p = arcadePad(f, Hand::Right, ArcadeScreen::Classic);
    CHECK(p.thumbLX == 16384);
    CHECK(p.thumbLY == 32767);
    CHECK(p.thumbRX == -32767);
    CHECK(p.thumbRY == 0);
    CHECK(p.rightTrigger == 255);
    CHECK(p.leftTrigger == 128);
    CHECK(p.buttons == 0); // no D-pad in classic DOOM
}

TEST_CASE("left-handed: the sticks and triggers follow the hands") {
    InputFrame f;
    f.right.stick = {0.0f, 1.0f};
    f.left.stick = {1.0f, 0.0f};
    f.left.trigger = 1.0f;
    f.right.grip = 1.0f;
    const PadState p = arcadePad(f, Hand::Left, ArcadeScreen::Classic);
    CHECK(p.thumbLY == 32767); // the right (off) hand's stick moves
    CHECK(p.thumbRX == 32767); // the left (weapon) hand's stick turns
    CHECK(p.rightTrigger == 255);
    CHECK(p.leftTrigger == 0);
    CHECK(p.buttons == pad::kLeftShoulder); // the off hand's grip
}

TEST_CASE("the face buttons go by their labels, whatever the weapon hand") {
    for (const Hand weapon : {Hand::Right, Hand::Left}) {
        InputFrame f;
        f.right.primaryButton = true;
        CHECK(arcadePad(f, weapon, ArcadeScreen::Menu).buttons == pad::kA);
        f = {};
        f.right.secondaryButton = true;
        CHECK(arcadePad(f, weapon, ArcadeScreen::Menu).buttons == pad::kB);
        f = {};
        f.left.primaryButton = true;
        CHECK(arcadePad(f, weapon, ArcadeScreen::Menu).buttons == pad::kX);
        f = {};
        f.left.secondaryButton = true;
        CHECK(arcadePad(f, weapon, ArcadeScreen::Menu).buttons == pad::kY);
    }
}

TEST_CASE("grips are the bumpers past half way, stick clicks the thumb buttons") {
    InputFrame f;
    f.left.grip = 0.4f;
    f.right.grip = 0.6f;
    f.left.stickClick = true;
    f.right.stickClick = true;
    CHECK(arcadePad(f, Hand::Right, ArcadeScreen::Classic).buttons ==
          (pad::kRightShoulder | pad::kLeftThumb | pad::kRightThumb));
}

TEST_CASE("on the computer's menus either stick presses the D-pad past half way, by its larger axis") {
    InputFrame f;
    f.left.stick = {0.6f, 0.2f};
    CHECK(arcadePad(f, Hand::Right, ArcadeScreen::Menu).buttons == pad::kDpadRight);
    f.left.stick = {-0.2f, -0.7f};
    CHECK(arcadePad(f, Hand::Right, ArcadeScreen::Menu).buttons == pad::kDpadDown);
    f.left.stick = {0.4f, 0.4f};
    CHECK(arcadePad(f, Hand::Right, ArcadeScreen::Menu).buttons == 0);
    f = {};
    f.right.stick = {-0.9f, 0.1f};
    CHECK(arcadePad(f, Hand::Right, ArcadeScreen::Menu).buttons == pad::kDpadLeft);
    f.right.stick = {0.0f, 0.5f};
    CHECK(arcadePad(f, Hand::Right, ArcadeScreen::Menu).buttons == pad::kDpadUp);
}

TEST_CASE("values out of range or not finite are clamped or dropped") {
    InputFrame f;
    f.left.stick = {std::numeric_limits<float>::quiet_NaN(), 2.0f};
    f.right.trigger = std::numeric_limits<float>::infinity();
    f.left.trigger = -1.0f;
    const PadState p = arcadePad(f, Hand::Right, ArcadeScreen::Menu);
    CHECK(p.thumbLX == 0);
    CHECK(p.thumbLY == 32767);
    CHECK(p.rightTrigger == 0);
    CHECK(p.leftTrigger == 0);
    CHECK(p.buttons == 0); // a NaN stick presses no D-pad
}

namespace {

constexpr std::uintptr_t kComputer = 0x1000;

// The computer at `s` (the reading's object kComputer), with the player held or free.
ArcadeReading computerAt(int s, bool held) {
    ArcadeReading r = upAt(s);
    r.object = kComputer;
    r.inhibited = held;
    return r;
}

// Use, the chooser, the Menu button (one frame at screen 0, still held), then three frames free: closed.
void openAndClose(ArcadeWatch& w) {
    REQUIRE(w.update(computerAt(screen::kFileMenu, true)) == ArcadeScreen::Menu);
    REQUIRE(w.update(computerAt(screen::kRootMenu, true)) == ArcadeScreen::Menu);
    for (int i = 0; i < 3; ++i) {
        w.update(computerAt(screen::kRootMenu, false));
    }
    REQUIRE(w.screen() == ArcadeScreen::Closed);
}

} // namespace

TEST_CASE("after the close another source's inhibit bits leave it closed: the computer is as it was left") {
    ArcadeWatch w;
    w.update(closed());
    openAndClose(w);
    // A glory kill, a cutscene, the weapon wheel: the player held, the computer still the last used one.
    for (int i = 0; i < 50; ++i) {
        CHECK(w.update(computerAt(screen::kRootMenu, true)) == ArcadeScreen::Closed);
        CHECK(w.heldAsLeft());
    }
    CHECK(w.update(computerAt(screen::kRootMenu, false)) == ArcadeScreen::Closed);
    CHECK_FALSE(w.heldAsLeft());
    CHECK(w.update(computerAt(screen::kRootMenu, true)) == ArcadeScreen::Closed);
}

TEST_CASE("a fresh Use opens it again: the screen changes from the one it was left at") {
    ArcadeWatch w;
    openAndClose(w);
    CHECK(w.update(computerAt(screen::kRootMenu, true)) ==
          ArcadeScreen::Closed); // its first frame may still be 0
    CHECK(w.update(computerAt(screen::kFileMenu, true)) == ArcadeScreen::Menu);
    CHECK_FALSE(w.heldAsLeft());
}

TEST_CASE("another interactable object or a new activator is a fresh state") {
    ArcadeWatch w;
    openAndClose(w);
    ArcadeReading other = computerAt(screen::kRootMenu, true);
    other.object = 0x2000; // another computer (a map loaded again)
    CHECK(w.update(other) == ArcadeScreen::Menu);

    ArcadeWatch v;
    ArcadeReading notMine = computerAt(screen::kRootMenu, false);
    notMine.activatorIsPlayer = false;
    v.update(notMine);
    CHECK(v.update(computerAt(screen::kRootMenu, true)) == ArcadeScreen::Menu);
}

TEST_CASE("closed by failed reads only, the next read reading decides") {
    ArcadeWatch w;
    REQUIRE(w.update(computerAt(screen::kPlayScreen, true)) == ArcadeScreen::Classic);
    for (int i = 0; i < 3; ++i) {
        w.update(ArcadeReading{});
    }
    REQUIRE(w.screen() == ArcadeScreen::Closed);
    CHECK(w.update(computerAt(screen::kPlayScreen, true)) == ArcadeScreen::Classic);
}

TEST_CASE("a freed computer's memory read as it was left stays closed") {
    ArcadeWatch w;
    openAndClose(w);
    // The same address, the same activator and screen: held back, whatever holds the player.
    for (int i = 0; i < 10; ++i) {
        CHECK(w.update(computerAt(screen::kRootMenu, true)) == ArcadeScreen::Closed);
    }
}
