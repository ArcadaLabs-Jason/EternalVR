#include "features/input/arcade.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace evr::input {

namespace {

constexpr float kDpadThreshold = 0.5f;
constexpr float kStickScale = 32767.0f;

std::int16_t stickAxis(float v) {
    if (!std::isfinite(v)) {
        return 0;
    }
    return static_cast<std::int16_t>(std::lround(std::clamp(v, -1.0f, 1.0f) * kStickScale));
}

std::uint16_t dpadFor(Axis2 stick) {
    if (!std::isfinite(stick.x) || !std::isfinite(stick.y)) {
        return 0;
    }
    // The larger axis only, so a diagonal push moves the selection one way.
    if (std::fabs(stick.x) >= std::fabs(stick.y)) {
        if (stick.x >= kDpadThreshold) {
            return pad_button::kDpadRight;
        }
        if (stick.x <= -kDpadThreshold) {
            return pad_button::kDpadLeft;
        }
        return 0;
    }
    if (stick.y >= kDpadThreshold) {
        return pad_button::kDpadUp;
    }
    if (stick.y <= -kDpadThreshold) {
        return pad_button::kDpadDown;
    }
    return 0;
}

std::uint8_t triggerValue(float v) {
    if (!std::isfinite(v)) {
        return 0;
    }
    return static_cast<std::uint8_t>(std::lround(std::clamp(v, 0.0f, 1.0f) * 255.0f));
}

} // namespace

const char* arcadeScreenName(ArcadeScreen screen) {
    switch (screen) {
    case ArcadeScreen::Closed:
        return "closed";
    case ArcadeScreen::Menu:
        return "the computer's menus";
    case ArcadeScreen::Classic:
        return "classic DOOM";
    }
    return "?";
}

ArcadeScreen arcadeScreenFor(const ArcadeReading& reading) {
    if (!reading.read || !reading.inhibited || !reading.doomComputer || !reading.activatorIsPlayer) {
        return ArcadeScreen::Closed;
    }
    switch (reading.screen) {
    case doom_classic_screen::kRootMenu:
    case doom_classic_screen::kFileMenu:
    case doom_classic_screen::kLoginMenu:
    case doom_classic_screen::kInstallMenu:
        return ArcadeScreen::Menu;
    case doom_classic_screen::kPlayScreen:
        return ArcadeScreen::Classic;
    default:
        return ArcadeScreen::Closed;
    }
}

ArcadeWatch::ArcadeWatch(int closeReadings) : closeReadings_(std::max(1, closeReadings)) {}

ArcadeWatch::Left ArcadeWatch::leftBy(const ArcadeReading& reading) {
    return {reading.object, reading.activatorIsPlayer, reading.screen};
}

bool ArcadeWatch::asLeft(const ArcadeReading& reading) const {
    return haveLeft_ && reading.object == left_.object &&
           reading.activatorIsPlayer == left_.activatorIsPlayer && reading.screen == left_.screen;
}

ArcadeScreen ArcadeWatch::update(const ArcadeReading& reading) {
    const ArcadeScreen now = arcadeScreenFor(reading);
    if (screen_ == ArcadeScreen::Closed) {
        if (now == ArcadeScreen::Closed) {
            heldAsLeft_ = false;
            if (reading.read) {
                haveLeft_ = true;
                left_ = leftBy(reading);
            }
            return screen_;
        }
        if (asLeft(reading)) {
            heldAsLeft_ = true; // something else holds the player; the computer is as it was left
            return screen_;
        }
        heldAsLeft_ = false;
        closedInARow_ = 0;
        screen_ = now;
        return screen_;
    }
    if (now != ArcadeScreen::Closed) {
        closedInARow_ = 0;
        screen_ = now;
        return screen_;
    }
    if (++closedInARow_ >= closeReadings_) {
        screen_ = ArcadeScreen::Closed;
        closedInARow_ = 0;
        // Closed by a reading that was read: the computer as it was left. Closed by failed reads only,
        // nothing is known of it, and the next read reading decides.
        haveLeft_ = reading.read;
        left_ = leftBy(reading);
    }
    return screen_;
}

PadState arcadePad(const InputFrame& frame, Hand weaponHand, ArcadeScreen screen) {
    PadState pad;
    if (screen == ArcadeScreen::Closed) {
        return pad;
    }
    const HandState& weapon = frame.hand(weaponHand);
    const HandState& off = frame.hand(otherHand(weaponHand));
    pad.thumbLX = stickAxis(off.stick.x);
    pad.thumbLY = stickAxis(off.stick.y);
    pad.thumbRX = stickAxis(weapon.stick.x);
    pad.thumbRY = stickAxis(weapon.stick.y);
    pad.leftTrigger = triggerValue(off.trigger);
    pad.rightTrigger = triggerValue(weapon.trigger);
    const HandState& left = frame.left;
    const HandState& right = frame.right;
    std::uint16_t b = 0;
    b |= right.primaryButton ? pad_button::kA : 0;
    b |= right.secondaryButton ? pad_button::kB : 0;
    b |= left.primaryButton ? pad_button::kX : 0;
    b |= left.secondaryButton ? pad_button::kY : 0;
    b |= off.grip >= kDpadThreshold ? pad_button::kLeftShoulder : 0;
    b |= weapon.grip >= kDpadThreshold ? pad_button::kRightShoulder : 0;
    b |= off.stickClick ? pad_button::kLeftThumb : 0;
    b |= weapon.stickClick ? pad_button::kRightThumb : 0;
    if (screen == ArcadeScreen::Menu) {
        b |= dpadFor(off.stick) | dpadFor(weapon.stick);
    }
    pad.buttons = b;
    return pad;
}

} // namespace evr::input
