# The Fortress of Doom's old computer under the motion controllers

The beige PC in the Slayer's quarters (`mancave_interact_hub_doom_arcade_1`, the late hub: docs/rig-findings/
fortress-spots.md section 5) opens with Use and closes with the Menu button, but its file chooser and classic DOOM
take only a keyboard or a pad; the motion controllers sent their gameplay actions instead. This page records how the
layer tells that the computer is up, how the controllers now reach it as a pad, and what the test PC showed. The
code is `features/input/arcade.hpp` (the state logic and the key map, unit tests in `tests/features/input/
arcade_tests.cpp`) and `vkcore/arcade_watch.cpp` (the reads, the pad); the QA scenario is `fortress-arcade` (by
name). Labels: [static] read from the exe, [rig] seen on the test PC (OpenXR-Simulator, the scripted controllers,
hand aim), [inferred] reasoned and not seen. Nothing here was tried in a headset.

## 1. Telling that the computer is up

The computer is an `idInteractable_Doom` (type info, Steam build 25216728): `currentScreen` (+0x2B50, a
`DoomClassicScreens_t`: 0 `DC_ROOT_MENU`, 1 `DC_FILE_MENU`, 2 `DC_LOGIN_MENU`, 3 `DC_INSTALL_MENU`, 4
`DC_PLAY_SCREEN`, from the exe's enum type info) and `playerActivator` (+0x2B80). The player reaches it through
`idPlayer::lastUsedInteractable` (+0x5B20, an `idManagedClassPtr`: the object at +8), whose class the layer checks
by its vtable's RTTI name (`.?AVidInteractable_Doom@@`). The Game Pass build (1.0.56.0, the memory image of
2026-10-04) has the same layouts for `idPlayer`, `idInteractable`, `idInteractable_Doom` and `idEntity` (both
images' type info tables compared field by field) [static].

What the rig read each game frame (`arcade: reading:` lines) [rig]:

| Moment | `inhibitFlags` | last used is the computer | activated by the player | `currentScreen` |
|---|---|---|---|---|
| in the hub before Use | 0x0 | no | no | - |
| Use: the close-up and the file chooser | 0x1F87F | yes | yes | 1 |
| classic DOOM started | 0x1F87F | yes | yes | 4 |
| classic DOOM's Quit Game: the chooser again | 0x1F87F | yes | yes | 1 |
| the Menu button in the chooser: one frame, then closed | 0x1F87F, then 0x0 | yes | yes | 0 |

`idPlayer::inInteractionView` (+0x167E9), the first candidate, read 0 throughout. The rule: the player's inhibit
bits set, the last used interactable an `idInteractable_Doom` activated by this player, and a screen 0 to 3 (the
computer's own menus) or 4 (classic DOOM). A screen closes after three readings in a row that are not
(`ArcadeWatch`), so one failed guarded read does not drop the pad mid-game.

The interactable, its activator and its screen (0) stay set after the close, and the player keeps it as the last
used one, so inhibit bits from anything else later (the weapon wheel's 0x18, a glory kill, a cutscene, a load)
would read as up again, and so would a freed computer whose memory still holds its vtable. So the watch keeps the
state the computer was left in (its address, whether the player activated it, its screen: from each read reading
while closed and from the reading that closes it) and opens only on a reading that differs from it, as a fresh
Use does (the screen goes from 0 to the chooser's 1). A reading held back that way is logged once per episode,
`arcade: the player is held (inhibit 0x...) with the old computer as it was left (screen 0): not taken as up`.
Closed by failed reads alone, nothing is kept and the next read reading decides. A frame the layer may not read
(the multiplayer guard off, the player not readable) counts as a closed reading, and a screen the camera hook has
not confirmed for 2 s reads as closed to the mapper and the pad (a load, the controllers detached); if frames come
back with the computer still up, the layer asks for the pad probe again. Unit tests: open, close, another
source's inhibit bits (stays closed), a fresh Use (opens), another object or activator (opens), a close by failed
reads. Logged `arcade: closed -> the computer's menus`, `the
computer's menus -> classic DOOM`, `classic DOOM -> the computer's menus` and `... -> closed`. Every read is guarded
(`safeRead`), on a known build only, and only while the multiplayer guard allows touching the game.

## 2. The pad

The computer's screens and classic DOOM read the game's pad (`idJoystickWin32`), so while the computer is up the
layer answers pad 0 from the controllers through the exe's `XInputGetState` import, the slot the virtual gamepad
uses (`vkcore/xinput_hook.cpp`): installed with the user-command hook, it passes XInput's answer through unchanged
except while the computer is up, when pad 0 reads as connected with the controllers' pad merged into a real pad's
(buttons ORed, triggers the larger, sticks added). The mapper holds the gameplay actions back meanwhile as under a
menu (`menuHold`): only the pause action goes, as the Escape key.

The game asks XInput about a pad that is not connected only when told to [static, Steam build 25216728]: its pad
thread (0x1DC4AA0) probes a missing pad only while that pad's probe flag (+0x1FD in the pad's 0x1CC-byte record) is
set, and the flag is set by `idJoystickWin32`'s vtable slot 11 (0x1DC48F0), which the window procedure calls for
`WM_DEVICECHANGE` with `DBT_DEVNODES_CHANGED` (0x1DC40BB). The first rig run had the import replaced but no read
came while the computer was up [rig]. So when the computer opens the layer posts that message to the game's window
(`arcade: asked the game to look for pads again`); the next read came 16 ms later (`the old computer: the
controllers' pad answers the game's first read`) [rig]. When it closes, the next poll gets XInput's own answer (no
pad) and the game lets pad 0 go as when a pad is unplugged: no popup or pause followed, and A jumped 4 s later [rig].

The key map as built (`input::arcadePad`), the same on every controller family (it reads the hands' trigger, grip,
stick, stick click and primary and secondary buttons, as the families' bindings name them, docs/VR_CONTROLLERS.md):

| Controllers | Pad | In the chooser | In classic DOOM [rig] |
|---|---|---|---|
| the off hand's stick | left stick; on the computer's own screens also the D-pad past half way (the larger axis) | moves the selection | walks and strafes; up and down in its menus |
| the weapon hand's stick | right stick; on the computer's own screens also the D-pad | moves the selection | turns |
| the weapon hand's trigger | RT | | fires |
| the off hand's trigger | LT | | |
| the right controller's A / B, the left's X / Y (by their labels) | A / B / X / Y | A picks | A picks in its menus |
| the grips past half way | LB (off hand), RB (weapon hand) | | |
| the stick clicks | L3 (off hand), R3 (weapon hand) | | |
| the left Menu button | not on the pad: the pause action, the Escape key, as before | closes the computer | opens classic DOOM's own menu |

So classic DOOM is left the way a keyboard or a pad leaves it: the Menu button opens its menu, Quit Game (the stick
down three rows, A) goes back to the chooser without a question, and the Menu button there closes the computer
[rig]. `ETERNALVR_ARCADE=0` turns all of this off (the computer takes only a keyboard or a pad again); in gamepad
mode and under the virtual gamepad (`ETERNALVR_XINPUT=1`) nothing changes, the pad being the game's own there.

## 3. Where it is drawn

The chooser and classic DOOM are drawn on the computer's monitor in the world (the interactable's
`doomClassicMaterial`), not on the HUD quad or a panel: the close-up puts the monitor in front of the eyes, filling
most of the view with the head level (the general rule of camera-takeovers.md: the head keeps its own pitch). On the
test PC at 2048 x 2208 per eye the chooser's icons and classic DOOM's menus, status bar and play are clear; the
chooser's hint bar is small text that names the keyboard's keys (arrow keys, Enter, Esc), the game's own, which the
layer's prompt renaming does not reach (the left stick is the arrows, A is Enter, the Menu button is Esc) [rig]. No
placement change was made: the monitor already fills the view.

## 4. Rig runs (2026-11-22)

Game Slot 1's Continue Game (the 100% save: the late hub), the QA suite's `fortress-arcade`: the schedule's
teleport to the computer and `setviewpos 7.47 45.59 -9.7 34.5`, Use with the weapon hand 55 degrees down (opened on
the first press in every run). Layers of branch `arcade-controls`:

- `b1` (the interaction-view rule): the computer opened but the watch did not (`inInteractionView` 0).
- `b2` (the inhibit rule): opened and closed in step with the screens; no pad read: classic DOOM never started.
- `b3` (the device-change message): the whole path. The left stick right and left moved the chooser's selection
  between the DOOM file and the floppy, A started classic DOOM, A four times went through its title menu (New Game,
  Knee-Deep in the Dead, the skill) into E1M1, the left stick walked to the wall ahead, the right stick turned, the
  trigger fired (ammo 50 to 47), the Menu button opened classic DOOM's menu, the stick down three rows and A went
  back to the chooser, and the Menu button closed the computer; then A jumped. Between the open and the close no
  gameplay action but the pause went out.
- The gated layers (`g1`, then `g2` with the class looked up again whenever the object's vtable changes): the
  scenario passes with every check on both, the monitor's picture changing at each step (on `g2`, the mean
  difference over the monitor: 8.0 of 255 for the chooser's selection, 22.8 for A in classic DOOM's menu, 41.8
  walking, 36.6 turning, 8.1 firing, 21.5 for its menu); `baseline`, `pause-first-mission`, `hud-hit` and
  `hud-hit-tag` pass on `g1` too.
- `g4` (the computer kept closed while it is as it was left, a frame not read counted as closed, the staleness,
  the packet numbers kept rising): after the close the weapon wheel held the player (`inhibit 0x18`) with the
  computer still the last used one at screen 0: logged `held ... as it was left`, the watch stayed closed and the
  wheel and a jump went out; a second Use (the close leaves the player standing back, facing the computer: the
  hand 30 degrees down) opened it again (`opening 2`), and the Menu button closed it. `fortress-arcade` and
  `baseline` pass.

## 5. Not checked

- A headset, and controller families other than the simulator's Touch (the map reads the same hand fields every
  family's bindings fill; a Vive wand's trackpad is its stick there).
- Classic DOOM's play on the Game Pass build. Run there since (1.0.56.0, docs/rig-findings/game-pass-checks.md
  section 1): the watch, the pad's first read, the chooser's selection, A, the Menu button's back and close and the
  gameplay actions after it as here; that account's classic DOOM is not installed (its install screen, 0 of 14
  disks), so the walk, turn and fire were not seen there.
- DOOM II (the floppy is not unlocked in the rig's save: its tile shows a question mark) and the computer's login
  and install screens (screens 2 and 3), which the rule treats as its menus.
- A real pad connected at the same time (the merge is the virtual gamepad's). A real pad on user index 1 or
  above is passed through untouched (only pad 0 is answered); not tried.
- The packet number: the game takes a pad state only when its number goes up (PollPad, 0x1DC5829) [static]. With
  no real pad, on the close the number goes from our counter to none (the pad gone), harmless. A real pad on pad
  0 keeps our counter after the computer's pad answered once (`keepPacketsRising`), so its states are not ignored
  after the close; not tried with a real pad.
