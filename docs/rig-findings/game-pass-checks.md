# What 0.1.103 and 0.1.104 ship, checked on the Game Pass version

The player-visible changes of 0.1.103 and 0.1.104 were rig-checked on the Steam version. The Game Pass version runs
another exe (1.0.56.0), and some of the layer's hooks find their sites by signature, so this page records the same
checks on Game Pass, on the test PC (RTX 3080 Ti, OpenXR-Simulator with the scripted controllers, no headset), with
the layer and launcher of main at `36126632` ('Version 0.1.103' and the merged 0.1.104 batch). Labels: [rig] seen on
the test PC, [log] read from a layer or launcher log, [inferred] reasoned and not seen. Nothing here was tried in a
headset.

## How the sessions ran

Game Pass's exe cannot be read, so the launcher's test launch cannot start it: each session went through the
launcher's own window (Check, then Launch VR), which starts the game inside its package, with a data root of its own
holding `launcher.ini` (Stereo, the extra arguments naming the map) and the test variables in the launcher's
environment (the simulator, the scripted controllers' input file, a debug schedule, cvar readings). Game Pass
ignores a window close, so each session ended by killing the game; the launcher's restore ran after each. The
preflight read `Known game build 1.0.56.0 (Game Pass 1.0.56.0, PE timestamp 2026-03-19)` every time [log].

| Run | What | Settings |
|---|---|---|
| `a1`, `a2`, `a3` | the old computer (`a2` the clean run; `a3` with A pressed 16 times on the install screen) | `+map game/hub/hub`, hand aim, Fresher head turn on |
| `p1` | Fresher head turn with the head moving | `+map` e1m2, head aim, Fresher head turn on, the test head sway (`ETERNALVR_TEST_HEAD_SWAY=20,0,2`: 20 degrees of yaw, 2 s a cycle) |
| `s1`, `s4`, `s6` | the settings' restore defaults (`s6`; `s1` and `s4` clicked Milestones, see section 2), Fresher head turn off | `+map` e1m2, head aim, the launcher's defaults |
| `s2`, `s3`, `s5` | the save slots' delete (`s3`, `s5`) | the title screen, the main menu, Campaign |
| `p2` | Fresher head turn off with the head moving | as `p1`, `late_latch = 0` |
| `t1`, `t2`, `v1` | Tutorials put back to Off on the account's profile, and read back | `+map` e1m2, the pause menu's Settings |

## 1. The Fortress's old computer with the motion controllers (0.1.103)

`+map game/hub/hub` loads the early Fortress with the Game Pass account's profile; the debug schedule put the
player at the computer (`teleport mancave_interact_hub_doom_arcade_1`, then `setviewpos 7.47 45.59 -9.7 34.5`), and
Use went out with the weapon hand 55 degrees down, as in the `fortress-arcade` scenario.

`a2` [rig, log]:

- At the start: `arcade: game module at ..., .text 43746 KiB, timestamp 0x69bc663d`, `the old computer's pad:
  XINPUT1_3.dll XInputGetState import replaced (IAT RVA 0x2ABBB60)` and `arcade: on`.
- Use opened it on the first press: `the player's last used interactable is .?AVidInteractable_Doom@@`, the reading
  `inhibit 0x1F87F, the old computer 1, activated by the player 1, screen 1`, `asked the game to look for pads
  again`, `closed -> the computer's menus (screen 1, opening 1)`, and in the same millisecond `the controllers' pad
  answers the game's first read`.
- The left stick right and left moved the chooser's selection between its two files (the monitor's mean
  difference 8.2 and 8.0 of 255; on Steam 8.0).
- A picked the first file. On this account both files show a question mark, and the DOOM file opens the game's
  install screen (screen 3, "DOOM Installation: You have 0 of 14 disks installed"), not classic DOOM: classic DOOM
  is not unlocked in this account's progress, which is the game's own state. The Menu button went back to the
  chooser (screen 1) and the Menu button again closed the computer (`the computer's menus -> closed (screen 0,
  opening 1)`).
- Between the open and the close only the pause action went out (the two Menu presses); after it A jumped
  (`controllers: action jump`), the weapon wheel went out with the computer as it was left (`the player is held
  (inhibit 0x18) with the old computer as it was left (screen 0): not taken as up`), a second Use opened it again
  (`opening 2`, the hand 30 degrees down) and the Menu button closed it.

`a3` ran `a2`'s steps with A pressed 16 times on the install screen, 1.5 s apart: it still read 0 of 14 disks
and classic DOOM did not start; the Menu button went back to the chooser and the rest went as in `a2` (the same
actions, the selection's differences 8.2 and 7.9) [rig, log]. So the walk, the turn and the fire in classic DOOM
were not seen on Game Pass; the pad they read is the one the chooser and the install screen answered to here
[inferred].

`a1` ran the same with the rig's title Enters still on: the second Enter landed after the computer had opened and
picked the DOOM file (the install screen) before the controllers did anything, so its order of presses did not
fit the screens; `a2` ran without them.

## 2. Hold X for the settings' Restore defaults and the save slots' Delete (0.1.104)

The pointer at an empty spot of the menu panel, X (the left controller's primary) tapped 0.3 s or held 2.5 s, as
the `settings-restore` and `pause-new-game` scenarios do on Steam [rig, log]:

- **Settings** (`s6`: the pause menu's Settings, the Game tab): the bar named X (`prompts: the hint bar's hold
  button names R (key 0x13): X`, `menu: hint bar: R shown: its button sends it`). The tap sent R for 0.3 s and
  changed nothing (Tutorials read 0 throughout); the hold sent it for 2.5 s and restored the tab's defaults with
  no question: `cvars: g_setting_tutorials now reads 1 (1)` 0.7 s into the hold (the account's profile has
  Tutorials off). B left the settings and the pause menu, and the next sessions' profile loads read Tutorials 1:
  the restore was saved to the account's profile.
- **Putting Tutorials back** (`t1`, `t2`, `v1`): a console write is not saved to the profile (`s6` set it back at
  70 s and opened and left Settings; `p2`'s profile load still read 1), so it went back through the menu: a click on
  Tutorials' check box brings up the game's own "Do you still want to disable tutorials?" with NO highlighted (B
  there answers NO and Tutorials reads 1 again, `t1`); YES (`t2`) left it at 0, and `v1`'s profile load read 0
  (`g_setting_tutorials now reads 0 (0)`). Only Tutorials was watched and put back; the restore set the Game tab's
  other fields on this account to their defaults too, and what they held before was not recorded.
- **Save slots** (`s3`, `s5`: the title, the main menu, Campaign): the bar named X (the same `names R (key 0x13):
  X` line); the hold sent R for 2.5 s and brought up the game's "Are you sure you want to delete this save file?"
  with NO highlighted; B closed it with the slot still there; a tap of X sent R for 0.3 s and nothing came up. No
  delete was confirmed on Game Pass.
- In `s2`, the first run of the save slots, the highlighted slot's own menu (Continue Game, Mission Select, ...)
  came up during the tap of X. That was the rig's title Enter (`test keys: ENTER down at 20000 ms`, 0.1 s after
  `R down`), which picked the slot; `s3` and `s5` ran without the title Enters and the same tap did nothing
  [log, rig]. B went back; nothing was deleted or loaded.
- `s1` and `s4`: the pause menu early in a map has three rows (Resume, Settings, Milestones; Load Checkpoint
  comes later), so the click on the third row opened Milestones, where the bar has no restore and X did nothing.

## 3. Fresher head turn (0.1.103)

With the box on (`late_latch = 1` in `launcher.ini`: the launcher passed `ETERNALVR_LATE_LATCH=1`) [log]:

- `p1`, the head swaying: `head: late latch on (ETERNALVR_LATE_LATCH=1)`, then every 10 s in play `late latch: last
  10 s: 900 frame(s) drawn with the head located again at the latch, 4.95 ms after the camera hook's on average,
  turned 0.193 deg from it on average (at most 0.351); 0 not located, 0 turned too far; the previous render drew
  the late view in 485 of 485 check(s)` (the other windows: 780 frames, 282 of 282; 900, 489 of 489; 898, 461 of
  461; turned 0.163 to 0.193 degrees on average). So the render's latch is found on this exe, the head is located
  again there and the view the game draws is the late one in every check, as on Steam (late-latch.md: 411 to 702
  checks per 10 s, turns of 0.11 to 0.37 degrees under the same sway).
- `a1` to `a3`, the head still, in the Fortress and at the old computer: the same lines (`a2`: 814, 338, 184, 900,
  588 and 900 frames a window; the rest kept for the game's camera or a menu, by design), each latched head turned
  0.000 degrees from the camera hook's.

With the box off (`s1` to `s6`, `t1`, `t2` and `v1`; `p2` under the same sway as `p1`) [log, code]: no
`ETERNALVR_LATE_LATCH` in the launch's environment, no `late latch on` line and no `late latch:` line. The render's
latch hook itself logs its bookkeeping (`latch: ... matched`) on or off; off, its late step returns before it
touches the view (`presenter_late.cpp`, `lateLatchView`).

## 4. The Stereo culling hold (0.1.103)

`cvars: r_skipGPUTriangleCulling 0 -> 1 (reads 1); held in VR` at the first present of all 14 sessions (every one
Stereo, the main menu's too), and the reading `r_skipGPUTriangleCulling reads 1` where it was asked for [log].
Neither `DOOMEternalConfig.local` nor `DOOMEternalConfig.cfg` held the cvar before or after any session, the
launcher's restore did not name it (its one change each time: `r_waterPostProcess: removed (was absent before;
session left "0")`), and each next session read the player's 0 again before the hold [rig, log].

## Verdicts

| Item | Release | Game Pass 1.0.56.0 |
|---|---|---|
| The old computer with the motion controllers | 0.1.103 | works as on Steam where this account lets it be seen: open, the pad, the chooser, A, back, close, the gameplay actions after [rig, log]; classic DOOM's play not seen (locked on the account) |
| Hold X for Restore defaults and Delete | 0.1.104 | works as on Steam: X named, the hold restores, the hold asks before a delete, a tap does nothing [rig, log] |
| Fresher head turn | 0.1.103 | on: the latch found and the late view drawn in every check; off: nothing of it runs [log] |
| The Stereo culling hold | 0.1.103 | held at 1 in VR, the player's value untouched after [log, rig] |

## Not checked

- A headset, and controllers other than the simulator's Touch.
- Classic DOOM's walk, turn and fire on Game Pass (this account's classic DOOM is not installed), and the late
  Fortress (no finished campaign on this account).
- What the account's other Game tab fields held before the restore in `s6`.
- The settings' other tabs' restore, and a delete confirmed on Game Pass (not done on purpose).
