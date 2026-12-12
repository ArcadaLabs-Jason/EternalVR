# Rotating platforms spin the player

Two players on 0.1.102 reported that standing on something that rotates (a platforming puzzle's turning platform)
made their character spin, faster the longer they stayed on it. This page reproduces it on the test PC, gives the
cause with the log lines that show it, the fix, and what else moves or turns a standing player.

Evidence tags: **[rig]** measured on the test PC (OpenXR simulator), **[log]** read in the layer's log, **[code]** read
in the layer's code, **[static]** read in the map's entity data, **[inferred]** what those imply.

## 1. Answer

- The spin is head aim's (src/xr_math/head_aim.cpp, `headAimStep`): when the game changed the view delta to a new
  value of its own in frame after frame, every one of those values was taken to hold the head yaw of the FIRST of
  them, so each frame turned the body by the head's (or the aiming hand's) yaw since the ride began. With the hand
  10 degrees off, that is 10 degrees a frame: 530 to 740 degrees a second on the test PC [rig, log]. A head or hand
  held perfectly still does not spin; real hands drift and players turn to follow, which is the reports' "faster the
  longer you stay" [inferred].
- Not involved: snap or smooth turn, body follow (the same spin with smooth turn and body follow off) [rig]. The
  game's own aim (`ETERNALVR_AIM=view`) turns with the platform at its 36 degrees a second and no more [rig], so the
  flat game carries the player round with the platform, and the fix keeps that.
- Fixed: a value the game changes again in the next frame now holds the head yaw head aim injected last (what the
  game added its turn to). Only a value the game puts back (a hold) keeps the head yaw it carried, and so does each
  value the game sets in a forced call (a glory kill's or a Meat Hook pull's turn under head aim, section 7), which
  does not build on head aim's writes. On the same platform the body now turns at the platform's 36 degrees a second
  whatever the hand does [rig].

## 2. Where and how it was reproduced [rig, static]

Exultia (e1m2), checkpoint `cp_05_dash`: the dash puzzle's generator platform (`capitol_generator_platform_anchor`, an
idMover turning 360 degrees in 10 s, again and again through `capitol_target_relay_775`) is under the checkpoint's
spawn. The debug schedule activates `capitol_target_relay_775` 5 s into the map (what the level does), and the
platform carries the player (`game: ride 1 starts: the player carried at 1.1 m/s ...` about 1.4 s later). Hand aim,
snap turn, Still view, body follow on (a player's export had these). The weapon hand held still, then turned 10
degrees, back, -10 and back, 3 s each.

The game's view yaw per second (the camera trace), from 1 s after the ride's start, on a layer without the fix:

    35.8 36.1 35.8 36.1 638.4 726.5 737.3 125.1 36.4 35.9 -526.4 -584.2 -644.9 -93.0 36.4 35.7 36.3

The hand still: the platform's 36. The hand 10 degrees off: 640 to 740 degrees a second, the other way with -10.
Smooth turn with body follow off gave the same (477, 696, 707 and -313, -655, -676 degrees a second).

## 3. The cause [log, code]

A diagnostic build logged every head-aimed frame. On the platform the game changes the delta in every frame (965
of 1165 head-aimed frames in one 10 s window of a player's Cultist Base session were such rewrites, which is how
this case looks in a player's log). Four frames in a row with the hand 10 degrees off:

    delta 125.171 last 124.651 rw 1 hr 1 inj 10.000 held -0.000 -> restored 125.171/-0.000 head 10.000 body 125.172
    delta 135.678 last 135.171 rw 1 hr 1 inj 10.000 held -0.000 -> restored 135.678/-0.000 head 10.000 body 135.678
    delta 146.231 last 145.678 rw 1 hr 1 inj 10.000 held -0.000 -> restored 146.231/-0.000 head 10.000 body 146.231
    delta 156.820 last 156.231 rw 1 hr 1 inj 10.000 held -0.000 -> restored 156.820/-0.000 head 10.000 body 156.820

Each frame the game adds the platform's half degree to the value head aim wrote (`last` 124.651 -> `delta`
125.171). That value holds the 10 degrees head aim injected last (`inj`), but head aim took it to hold the 0 of the
ride's first frame (`held`), so the body moved by 10.5 degrees a frame. The rule came from the game HOLDING a delta
(putting the same value back frame after frame, as after a cutscene or at a Sentinel Crystal): while it holds one,
head aim's writes never reach the view, and the next value of the game's own holds what the held one carried. A
value seen in one frame only and then changed again is no hold: head aim's write after it did reach the game.

## 4. The fix [code]

- `HeadAimState::restoredHeld`: set when the game puts the value it rewrote back (the same value again), cleared when
  it rewrites a new one. `rebaseHeadYaw` (a cutscene's cut) clears it with the rest of the state.
- `replacedHeadYaw`: the head yaw the view held when the game replaced the delta: a held value's head yaw (put back
  at least once), else the head yaw injected last. `headAimStep` (the `inView` a new value of the game's own takes)
  and `headYawHeld` (a forced view's body) use it. `viewHeadYaw` (menus, scripted cameras) is unchanged: it reads
  the value the game rewrote in that frame, which `headAimStep` already took to hold the head yaw this rule gives.
- `headAimStep`'s `gameSetsView`: the game sets the view angles itself this frame (`controllers::gameSetsView()`, the
  forced-view gate's reason is a forced call: `input::gameSetsViewAngles`). A new value then counts as held, so a
  forced call's turn keeps the head yaw it started from, as before (section 7).
- Nothing else changes: a value head aim wrote that the game puts back, a hold of the game's own, a single rewrite
  (a teleport, a glory kill's end) and the frames the game leaves alone take the same head yaw as before. All the
  existing head aim, forced view, cutscene cut and menu tests pass unchanged.

Unit tests (tests/xr_math/head_aim_tests.cpp): a ride where the game adds 0.37 degrees a frame to head aim's last
write while the head turns 10, 0 and -10 degrees, and a still head and a sweeping head on a platform turning the
other way: the body turns by the platform's turn only, exactly. Without the fix both fail (30 of their 142
assertions); with it they pass. A turn that brings the delta back onto a value head aim wrote in the last 32 frames
reads as that write put back, so the tests use a turn that is not a round number, as a platform's per-frame turn is
not (a one-frame error of the head's change at most, not a loop). Also: a platform that starts and stops under a
moving head, a snap turn during a ride, a ride across +-180 degrees, the game putting a value back after a run of
new ones (a hold again, then a new value), `viewHeadYaw` and `cameraBodyYaw` after platform frames, and a forced
call's run (glory-follow-head's values from the test PC) that keeps the head yaw it started from.
tests/features/input/forced_angles_tests.cpp: only a forced call counts as the game setting the view, not the
settling after it.

## 5. The QA scenario [rig]

`ride-platform-spin` (by name, tools/rig/qa/qa-scenarios-platform.ps1, about 95 s): section 2's run. It fails if any
second of the 17 after the ride's start turns the view outside 6 to 66 degrees or the median second outside 32 to
40. The band is the platform's 36, plus or minus a hand turn of 10, plus or minus another 20 for the one-off below.

| Layer | Per-second view yaw (degrees) | Result |
|---|---|---|
| Without the fix | 35.8 36.1 35.8 36.1 638.4 726.5 737.3 125.1 36.4 35.9 -526.4 -584.2 -644.9 -93.0 36.4 35.7 36.3 | FAIL |
| With the fix | 35.7 36.4 36.2 36.3 46.4 35.9 36.4 25.9 35.7 36.0 25.9 36.3 36.2 46.2 36.2 35.9 36.4 | PASS |

With the fix the 46 and 26 are the seconds the hand turned 10 degrees (the view follows the hand once). The diagnostic
build with the fix on the same spot: the body turned 35.6 to 36.4 degrees every second of the ride. `ETERNALVR_AIM=view` on the same run: 35.6 to 36.6 every second.

The one-off [rig, log]: in one of five fixed runs (the build with the step logged, so the frame times differ) two
seconds read 15.8 (the first band, 20 to 56, failed it): the body turned 25.6 instead of 35.6, once at the hand's
turn back from 10 and once at its turn to -10. Both times the game's turned value (80.399) landed within 0.001 of a
value head aim had written 21 frames earlier (80.398, with the hand at 10), so head aim took it as that write put
back and gave the body the hand's 10 degrees once. That is section 4's 32-write ring match, a one-frame error of up
to the head's change, never a loop. It is likely here because the simulator's hand eases back exactly: the written
values ride the platform's turns plus the hand's change, so one comes back onto an earlier one within the ring.

## 6. The class: other things that move or turn a standing player

Looked for runs of the game's own delta values in consecutive frames (the loop's condition) on a layer without the
fix, hand aim:

| What | Seen | Verdict |
|---|---|---|
| Rotating movers the player stands on (e1m2's generator platform) | a new value every frame for the whole ride [rig] | the loop; fixed |
| Cultist Base's doombas (`game_func_mover_12`, `_16`, `_39`: move, then turn 90 or 180 degrees) and the Fortress deck's spinner in e1m1 (`slayer_ship_func_mover_1_113768550`) | the same idMover yaw turn [static]; the player was not put on one on the rig (a doomba was not running where the player was put, and the deck spot gave no ride) | the same path [inferred]; fixed with it |
| A lift (e2m3's Phobos elevator, `ride-lift`) | no rewrite of the delta in the whole ride [rig] | moves only; no loop |
| A tram (Cultist Base's, `ride-cult-tram`) | rewrites only at the teleport onto it [rig] | moves only; no loop |
| Meat Hook pulls (`meathook-hand`) | single rewrites at the debug teleports, none during the pulls [rig] | no loop |
| Monkey bars (Cultist Base) | the player put at a bar seemed to hang there (the eye held about 31 m up for 5 s) with no rewrite; leaving it is a forced view, where head aim writes nothing [rig, partial] | no loop seen |

## 7. The other runs of new values: forced calls under head aim [rig, log, code]

The rule changed one case besides the platform: a run of new values of the game's own in consecutive frames while
head aim writes. The old rule took each to hold the run's first head yaw, the new one the head yaw injected last, so
if the game set those values itself (not adding to head aim's write), the new rule puts the body off by the head's
motion during the run.

Where head aim writes [code]: menus (`menuBodyYaw`), cutscene cameras and glory or pickup cameras
(`cameraBodyYaw`) return before `headAimStep`, and under hand aim a forced view sends nothing
(`drivenBodyYaw`). Under head aim a forced view does not stop head aim's writes (`aimAngles` returns the head), so a
forced call's frames go through `headAimStep`.

Measured [rig, log]: 26 by-name scenarios on the unfixed layer with every head-aimed step logged (all head aim and
hand aim glory kill, chainsaw, Meat Hook, menu, pickup, cutscene, climb, swim, teleport, death camera and look
scenarios). Runs of 2 or more new values of the game's own in consecutive frames, where the two rules differ:

| Scenario | Runs | Length (frames) | Distance from head aim's last write, median per run (degrees) | Head moved in the run (degrees) |
|---|---|---|---|---|
| glory-follow-head | 7 | 4 to 8 | 0.5 to 9.1 | 0.3 to 4.2 |
| glory-steady-head | 4 | 3 to 8 | 0.4 to 1.4 | 0.4 to 1.8 |
| meathook-head | 2 | 5, 6 | 0.06, 0.08 | 0.00 |
| every other scenario (hand aim, menus, pickups, cutscenes, climbs, swim, chainsaw) | 0 | | | |
| the platform, for reference | 1 per ride | the whole ride | 0.5 | |

All 13 begin with a forced call (`forced view starts (forced view angles ...)`); 12 lie inside it and the last one
takes one more new value after the forced view ends. In glory-follow-head at 83.55 the game's values were 99.61,
98.89, 98.52, 98.38, 98.33, 98.33 while head aim wrote 100.61, 99.32, 98.31, 97.63, 97.16, 96.80: they ease to the
kill's heading whatever head aim wrote, so they hold no head yaw head aim injected.

A distance from head aim's last write cannot tell these apart: the platform's 0.5
degrees a frame sits inside the forced calls' 0.06 to 9 [rig]. The forced-view gate can: it already knows when the
game calls SetViewAngles itself. So `headAimStep` takes a new value in a forced call's frame as held (the old rule),
and the first new value after the call is taken from the same head yaw. Where the gate is not live (neither the
controllers nor gamepad mode read the game) such a run takes the new rule: a body off by the head's motion during
the turn, a few degrees once, never a loop.

Checked on the final code with the step logged [rig, log]: glory-steady-head's 2 runs (8 and 4 frames) and
meathook-head's 2 (3 and 5) were flagged as forced calls in every frame and kept the head yaw they started from;
ride-platform-spin's runs (the whole ride) were never flagged and took the head yaw injected last each frame.
glory-follow-head had no such run that time (its kills went through the glory camera, where head aim does not write).

## 8. Nothing else changed [rig]

On the fixed layer before section 7's forced-call rule (debug preset):

- The plain QA suite: 63 of 63 scenarios passed, no reruns.
- The head aim cases with a delta the game holds or sets, by name: menu-crystal, menu-crystal-play,
  menu-crystal-turns, menu-crystal-sway, menu-crystal-behind, menu-crystal-pad, menu-crystal-play-pad (gamepad
  mode's put-back delta), menu-rune, menu-modbot, glory-follow, glory-steady, chainsaw-kill, chainsaw-steady,
  cutscene-screen, cutscene-around, pickup-chainsaw, climb-hand, swim, teleport-fall and ride-platform-spin: 20 of 20
  passed. ride-platform-spin again: 35.5 to 36.4 degrees every second with the hand still, 46 and 26 at the hand's
  turns.
- With section 7's forced-call rule (the final build, debug preset), by name: glory-follow, glory-steady,
  glory-follow-head, glory-steady-head, chainsaw-kill, chainsaw-kill-head, chainsaw-steady, chainsaw-steady-head,
  cutscene-screen, cutscene-around, climb-head, meathook-hand, meathook-head and ride-platform-spin: 14 of 14 passed.
  ride-platform-spin: 35.5 to 36.5 degrees every second with the hand still, 46 and 26 at the hand's turns.
  Again with the scenario's final band, with glory-steady-head: 2 of 2 passed (35.4 to 36.5, 46 and 26).

## 9. Left open

Nothing for the spin. The doombas and the deck spinner were not stood on in a run (section 6): they take the path the
fix covers. Not tried in a headset yet.
