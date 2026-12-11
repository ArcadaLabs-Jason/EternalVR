#pragma once

// The Fortress of Doom's old computer (docs/VR_CONTROLLERS.md, "The old computer";
// docs/rig-findings/fortress- spots.md section 5, arcade-controls.md): the beige PC in the Slayer's quarters,
// an idInteractable_Doom. Use opens its close-up, a file chooser and then classic DOOM or DOOM II, which take
// only a keyboard or a pad. While it is up the motion controllers act as a pad there (arcadePad, sent through
// the XInput import as the virtual gamepad's is) and their gameplay actions are held back as under a menu;
// the Menu button still closes it.
//
// What the layer reads each game frame (guarded, vkcore/arcade_watch.cpp) is an ArcadeReading; ArcadeWatch
// turns the readings into the screen that is up. Nothing here reads the game.

#include "features/input/controller_state.hpp"
#include "features/input/virtual_gamepad.hpp"

#include <cstdint>

namespace evr::input {

// idInteractable_Doom::currentScreen, a DoomClassicScreens_t (the exe's enum type info, Steam build 25216728
// and Game Pass 1.0.56.0).
namespace doom_classic_screen {
inline constexpr int kRootMenu = 0;
inline constexpr int kFileMenu = 1;
inline constexpr int kLoginMenu = 2;
inline constexpr int kInstallMenu = 3;
inline constexpr int kPlayScreen = 4;
} // namespace doom_classic_screen

enum class ArcadeScreen : std::uint8_t {
    Closed,  // the computer is not in use by the player
    Menu,    // the computer's own screens: the file chooser and the others before a game
    Classic, // classic DOOM or DOOM II runs on it
};

const char* arcadeScreenName(ArcadeScreen screen);

// One game frame's reading of the player and the interactable they last used.
struct ArcadeReading {
    bool read = false;              // every field below was read (false: a guarded read failed)
    bool inhibited = false;         // idPlayer::inhibitFlags not 0: the close-up holds the player
    bool doomComputer = false;      // idPlayer::lastUsedInteractable is an idInteractable_Doom
    bool activatorIsPlayer = false; // its playerActivator is this player
    int screen = -1;                // its currentScreen
    std::uintptr_t object = 0;      // which interactable (its address; 0 for none)
};

// The screen one reading shows: Closed unless the player is held (inhibited) by a Doom computer they
// activated, with a screen the enum has.
ArcadeScreen arcadeScreenFor(const ArcadeReading& reading);

// The screen that is up, from one reading per game frame. A screen closes only after `closeReadings` readings
// in a row say Closed, so one failed read does not drop the pad mid-game. The computer keeps its
// interactable, activator and screen after it closes (and the player keeps it as the last used one), so later
// inhibit bits from anything else (a glory kill, a cutscene, the weapon wheel, a load) would read as up
// again: the watch keeps the state the computer was left in (each read reading while closed, and the one that
// closes it) and opens only on a reading that differs from it in the interactable, its activator or its
// screen, as a fresh Use does (the screen 0 the close leaves goes to the file chooser's 1).
class ArcadeWatch {
public:
    explicit ArcadeWatch(int closeReadings = 3);
    // Feeds one reading; returns the screen up after it.
    ArcadeScreen update(const ArcadeReading& reading);
    [[nodiscard]] ArcadeScreen screen() const { return screen_; }
    // True after a reading that would have opened was held back because the computer is as it was left.
    [[nodiscard]] bool heldAsLeft() const { return heldAsLeft_; }

private:
    struct Left {
        std::uintptr_t object = 0;
        bool activatorIsPlayer = false;
        int screen = -1;
    };
    static Left leftBy(const ArcadeReading& reading);
    [[nodiscard]] bool asLeft(const ArcadeReading& reading) const;

    int closeReadings_;
    int closedInARow_ = 0;
    ArcadeScreen screen_ = ArcadeScreen::Closed;
    bool haveLeft_ = false;
    Left left_;
    bool heldAsLeft_ = false;
};

// The pad the motion controllers make while `screen` is up (Closed: the pad at rest). As an Xbox pad held in
// two hands: the off hand's stick is the left stick (move, and the chooser's selection), the weapon hand's
// the right stick (turn); the weapon hand's trigger RT (fire), the off hand's LT; the grips the bumpers on
// their side; the stick clicks L3 and R3; the face buttons by their labels on Touch (the right controller's
// primary button A, its secondary B, the left controller's primary X, its secondary Y). On the computer's own
// screens either stick also presses the D-pad past half way. The Menu button is not here: it stays the pause
// action (the Escape key), which closes the computer.
PadState arcadePad(const InputFrame& frame, Hand weaponHand, ArcadeScreen screen);

} // namespace evr::input
