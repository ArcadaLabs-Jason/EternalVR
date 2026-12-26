# DLSS history resets on the R07 event list

The ROADMAP's M9 box "Per-eye DLSS 4.x" was open on "History resets on the R07 event list": the engine's own resets
reached both eyes' features, and eye R's after a missed tick, but nothing else raised a reset of the layer's own
(R07 section 3.4: snap turn, recenter, tracking loss and recovery, scripted teleports, a world frozen under a menu).
This page measures each of those events with DLSS on, says which needed a reset, and records what was built.

Evidence tags: **[rig]** measured on the test PC from captured eye images, **[log]** read in the layer's log,
**[code]** read in the layer's code, **[inferred]** what those imply.

## 1. Answer

| Event | Measured | Verdict |
|---|---|---|
| Snap turn (45 degrees, the controllers' snap turn) | without a reset each eye stays 9 to 17 % further from the settled picture over the 8 frames after the turn (4 turns, both eyes, two builds); the engine raises no reset [rig, log] | **needs a reset**: built |
| Recenter (both sticks held, the head 25 degrees off) | 7 to 11 % further without a reset; no reset from the engine [rig, log] | **needs a reset**: built |
| Tracking loss, the pose drifting then found again (25 degrees, 0.3 m, in one frame) | 10 to 19 % further without a reset, at the loss and at the recovery [rig, log] | **needs a reset**: built |
| Tracking loss, the head reported as not tracked | the frames go mono while it lasts; the first stereo tick after it resets both eyes (the missed-tick reset that already existed) [log] | **already fine** |
| Teleport, a move alone (4 m, the debug `setviewpos`) | with or without a reset the eyes are within 2 % of each other against the settled picture: DLSS lets go of the history by itself [rig]; the engine raises no reset [log] | **already fine**; no reset |
| Teleport with a new heading (the game's own way back after a fall into e1m1's pit: 45 and 135 degrees; a `setviewpos` from the spawn: 96 degrees) | the turn makes it a reset like a snap turn's [log] | covered by the turn's reset |
| The pause menu over a frozen world | stereo goes on under the menu (the view's turns are measured there too), and the engine raises its own `Reset` when the menu closes: eye R on the first frame, then both eyes on the next two [log] | **already fine** |

So the layer now raises DLSS's `Reset` for both eyes on the first frame after the view turns more than 12 degrees in
one game frame, through the per-eye hook and the existing reset book (`NgxResetBook`), with one log line per reset
naming its cause. A sustained turn over that limit (a fast smooth turn on a slow PC) resets at its first frame only,
and at most 3 such resets fall in any 90 game frames (section 5; the rig check in section 6). All figures here are
from the OpenXR simulator; none was seen in a headset yet. TAA is unchanged: no TAA fault was measured or looked for here, and the engine's TAA history
rejection is its own. Nothing runs with DLSS off.

## 2. What the layer did before [code]

Under Route S (the default route) the per-eye hook (`writeTaaEye`, `src/vkcore/presenter_seq.cpp`) decides each
render's TAA reset (`TaaResetPlanner`: eye R missed a tick, or the first stereo tick) and a stereo cutscene's new
shot, sets the view's `disableTssaaNextFewFrames` and notes the reset per eye and game frame (`NgxResetBook`); the
NGX evaluate detour (`src/vkcore/taa_ngx.cpp`) raises `Reset` on that render's evaluation, eye L's game feature and
eye R's twin alike. The engine's own `Reset` comes from `r_dlssForceReset`'s countdown and reaches whichever
evaluations it falls on. Nothing looked at the view itself.

## 3. Method [rig]

The test PC (RTX 3080 Ti, driver 610.88), the OpenXR simulator, Steam build 25216728. Route S with DLSS Balanced,
preset K, NVIDIA's DLSS 310.9.16 (the launcher's newest download, its SHA-256 checked) passed as the launcher passes
it (`ETERNALVR_STEREO_DLSS=1`, `ETERNALVR_DLSS_DLL`, `ETERNALVR_DLSS_PRESET=K`), 1024x1104 per eye, foveation off,
fixed exposure (`+r_hdrAutoExposureRatio 0`), hands held out of view, the simulated head still. Scene: Urdak
(`e3m3_maykr`) at the big window (`setviewpos -159.84 480.27 -150.34 8`), the spot of the TAA ghost checks
(`taa-ghost.md`); the game's own teleport in e1m1's pit (the QA's `teleport-fall` spot, checkpoint
`cp_06_post_yellow_key`).

Two rig test knobs were added for this (never set by the launcher; `docs/VR_STEREO.md`, `docs/VR_HEAD_TRACKED.md`):

- `ETERNALVR_TEST_DLSS_EVENTS`: `off` turns the new reset off (the build before it), `move` adds a reset on a move
  over 2 m, `log` logs each view step over 3 degrees or 0.25 m, each per-eye reset and each DLSS evaluation with
  `Reset` raised, the game's own value read from the parameter block (`game Reset 1`) and the layer's, and
  `capture` takes an in-headset capture burst (8 consecutive pairs) on the frame of each jump of the view and each
  reset after missed ticks, and another 3 s later, the head still, the same view (the settled picture).
- `ETERNALVR_TEST_TRACKING_LOSS=<at>,<seconds>[,invalid|frozen|drift]`: the head not tracked (no view written,
  mono), held at its pose, or drifted by 25 degrees and 0.3 m, from `at` for `seconds`, back in one frame.

Events: two 45-degree snap turns (`ETERNALVR_TURN=snap`, the right stick pushed for 0.3 s at 12 s and 22 s); a
drift at 8 s, the recenter by both sticks held (12 to 15 s, the recenter at about 14.1 s), the drift's end at 24 s;
two `setviewpos` teleports of 4 m and back; the pause menu by the left Menu button at 12 s with a drift under it
from 14 s, closed at 19 s; the head not tracked from 12 to 14 s; the pit: a debug teleport above it, the fall and
the game's teleport back to the ledge, twice. Each scripted run's first `setviewpos` from the spawn (1097 m, a
96-degree turn) is an event too.

Measure: for each event's burst, frame k = 0 being the event's own game frame (the burst's text names each frame's
game tick), the mean absolute difference in 8-bit luma of each eye from the settled picture (the per-pixel mean of
the settled burst), over the whole image; the settled burst's own frames against their mean are 1.4 (the floor).
Arms: `off` (no reset of the layer's own) and the reset, the same event in two runs of the same build; the figure
compared is the sum over k = 0 to 7 of `off`'s distance over the reset's (a ratio over 1: the picture without the
reset is further from where it settles). The settled pictures of the two runs differ by 0.6 to 1.1 (about 2.5 in
one pair of runs). The scripts that read the captures are the rig's own, not in the repository; runs
`dr-<event>-<arm>-m1` (the build with the reset as a test arm, on every jump, turns and moves alike) and `-m2` (the
final build, built from the same code as this branch's head but for the wording of one log line).

## 4. Results per event

Ratio = the picture without the layer's reset against with it, each eye's distance from its settled picture summed
over k = 0 to 7 (eye L / eye R). `m1`: the build with the reset as a test arm; `m2`: the final build, `off` against
its default.

### 4.1 Snap turn: needs a reset

| Turn | m1 | m2 |
|---|---|---|
| first 45-degree snap | 1.166 / 1.107 | 1.159 / 1.098 |
| second 45-degree snap (back) | 1.097 / 1.139 | 1.088 / 1.142 |

The first snap in `m2`, eye L, distance from the settled picture per frame [rig]:

| k | 0 | 1 | 2 | 3 | 4 | 5 | 6 | 7 |
|---|---|---|---|---|---|---|---|---|
| without the reset | 4.42 | 4.04 | 3.80 | 3.60 | 3.45 | 3.35 | 3.20 | 3.10 |
| with it | 4.16 | 3.63 | 3.21 | 3.04 | 2.91 | 2.79 | 2.67 | 2.58 |

Both pictures start at about 3 times the settled floor (about half the view is new after a 45-degree turn and has
no history either way); with the reset the picture closes in on the settled one faster in every frame, both eyes
alike. The difference is where the two views overlap: in `m1`'s first snap, eye L, the image's left third (the part
the view kept) was 5.01 from the settled picture without the reset and 3.83 with it at k = 1, 4.20 and 3.05 at
k = 5, while the right third (new) was the same in both (3.54 and 3.61 at k = 1) [rig]. What the history carried
across the turn holds the picture back there. The engine raised no `Reset` of its own on any snap (no `game Reset 1`
line) [log].

### 4.2 Recenter: needs a reset

The head drifted 25 degrees and 0.3 m first (4.3), then the recenter (both sticks held 2 s) re-anchored the room on
it: the view turned 25 degrees and moved 0.39 m in one game frame. Ratio 1.108 / 1.113 (m1), 1.074 / 1.087 (m2)
[rig]. No engine reset [log]. In a headset the recenter's blink (the layer's own fade over the eye images, with
Fade in walls on; not in the captures) covers the re-anchor and the 50 ms after it, about the first 4 frames
measured here [code: `room_scale.cpp`]; the frames after it still carry the difference (k = 4 to 7: 3.29 / 3.17 /
3.05 / 2.92 without the reset, 2.95 / 2.76 / 2.68 / 2.58 with it, m1 eye L) [rig].

### 4.3 Tracking loss: a drifting pose needs a reset; a lost one is already covered

Drift (`ETERNALVR_TEST_TRACKING_LOSS=8,16,drift`, the pose of an inside-out headset running on its inertial sensors
alone, found again in one frame): at the loss 1.114 / 1.185 (m1), 1.099 / 1.168 (m2); at the recovery 1.149 / 1.111
(m1), 1.139 / 1.098 (m2) [rig]. No engine reset [log].

Not tracked (`12,2,invalid`: the runtime reports no valid orientation): the camera hook writes no view, the game
renders its own view mono for those 2 s, and the first stereo tick after it has the missed-tick reset on both eyes'
evaluations (`dlss: test: game frame 1549: per-eye reset of both eyes`, then `layer Reset 1` on eye L's and eye R's
evaluation of that frame) [log]. Nothing to add.

### 4.4 Teleport: a move alone is already fine

`setviewpos` 4 m back and 4 m forward again, no turn: 0.995 / 0.995 and 0.984 / 0.983 (m1, the reset on every
jump), 1.006 / 1.007 and 0.993 / 0.993 (m2, `off` against `move`) [rig]. With and without the reset the eyes stay
within 2 % of each other, while the picture itself changes for a second after the teleport (the weapon comes up,
the engine's other temporal passes catch up: 6 at k = 0 to 21 at k = 3, then down), identically in both arms. DLSS
lets go of the history itself after such a move; the reset adds nothing measurable, so the layer does not raise
one for a move alone (`ETERNALVR_TEST_DLSS_EVENTS=move` adds it for a test). The first `setviewpos` of each run
(1097 m with a 96-degree turn, onto a part of the map still streaming in) is 0.98 to 1.05 in every pairing: there
the new picture's own changes swamp everything. The engine raised no reset on any teleport [log].

The game's own teleport, the way back to the ledge after a fall into e1m1's pit: `game: teleport 2: the player moved
22.1 m in one game frame ...; the view turned 135.0 deg`, and 45 degrees the second time; the debug teleport above
the pit turned 41 degrees. No engine reset on any of them [log]; under the final build each gets the turn's reset
(`dlss: history reset for both eyes at game frame 3577: ...; the view turned 135.0 deg and moved 22.10 m in one game
frame (2)`; such a line now names the cause "a teleport with a new heading" when the view also moved over 2 m). No
images there: the session's capture limit was used up by the checkpoint's start [log].

### 4.5 The pause menu: already fine

The Menu button's pause menu at 12 s, closed at 19 s, with the head drifting under it at 14 s. Stereo goes on under
the menu (the drift's turn under it was seen and, in the final build, reset like any other: `game frame 1643: ...
turned 25.0 deg`), so the history is current when the menu closes; and on the close the engine raises its own
`Reset`: `evaluation of eye right, game frame 2243 (eye R's feature): game Reset 1`, then eye L and eye R of 2244 and
of 2245 (the same pattern in all four runs) [log]. Eye R gets one reset frame more than eye L (its evaluation of the
first frame after the close comes after the engine set the countdown, eye L's came before it); both eyes are reset
from the second frame on. Not changed: the layer cannot reset an evaluation that already ran, and the next frame
resets eye L anyway.

## 5. What was built [code]

- `src/stereo_seq/view_jump.*` (unit tests `tests/stereo_seq/view_jump_tests.cpp`): `viewStep` (the turn between
  two view axes about any axis, and the move in metres) and `ViewJumpPlanner`: eye L's view of each game frame
  against eye L's view of the frame before (frames after missed ticks are not compared: the missed-tick reset
  covers them); a turn over `kJumpDegrees` (12) resets that game frame, and eye R takes eye L's answer for the same
  game frame. 12 degrees is under the smallest snap the settings offer (15) and over a frame of the fastest smooth
  turn (400 degrees a second) with a fast head turn at 90 frames a second (under 8 degrees); at 30 frames a second
  a fast smooth turn reaches it (about 12 degrees a frame at 60 frames a second with a fast head turn, 13 at 30
  with the stick alone, over 20 with both). Such a turn goes on frame after frame, so a turn over the limit right
  after a frame that also turned over it is sustained and does not reset again, unless it turned more than
  `kSustainedRiseDegrees` (15, the smallest snap) further than that frame; a frame time jittering between 25 and
  45 ms moves even a 700 degrees a second turn by 14 degrees between frames at most. Behind it, a rate cap: at most
  `kCapResets` (3) resets on a jump in any `kCapFrames` (90) game frames, a second at 90 frames a second, so two
  snaps a second apart both reset and a fourth snap within one second does not. The first sustained frame and the
  first capped reset of a session each get one line (`the view keeps turning over 12 deg a game frame ...: its first
  frame reset, the rest of such a turn does not (logged once)`; `3 resets on a turn within 90 game frames already:
  this one and the next in that span are held (logged once)`). Unit tests: a 13.3 degrees a frame turn for 300
  frames resets once, a jittering 700 degrees a second turn once, a turn that stops and starts again a second
  later once more; a 45-degree snap resets, two snaps a second apart both reset, nine snaps within 81 frames give
  3 resets and 6 held, a snap on top of a sustained turn resets. A move over `kJumpMetres` (2 m) is classed as a
  move and resets only with the test knob.
- `src/vkcore/dlss_events.*`: called from the per-eye hook (`writeTaaEye`) for each render under per-eye TAA; with
  DLSS not requested (`ETERNALVR_STEREO_DLSS` unset: TAA, the default) it returns at its first line. A reset is
  noted in the existing `NgxResetBook` for that eye and game frame, so the NGX evaluate detour raises `Reset` on
  that render's evaluation, eye L's game feature and eye R's twin alike; TAA's flag is not touched. One line per
  reset, the first 200 of a session: `dlss: history reset for both eyes at game frame N: <cause>; the view turned
  X deg and moved Y m in one game frame (n)`, the cause `a snap turn` (the input mapper sent a turn of 15 degrees
  or more within the last 0.3 s with snap turn on: `noteTurn`, `usercmd_hook.cpp`), `a re-anchor of the room
  (<why>)` (a recenter, the runtime's recenter, a reconnect: `noteAnchor`, `room_scale.cpp`), `a teleport with a
  new heading`, or `a turn of the head or the game's view` (a tracking jump, a camera the game turns). The cause is
  taken from what happened in the last 0.3 s, so it can be wrong (a head turn right after a snap); it is in the log
  line only and decides nothing.
- The test knobs of section 3 (`dlss_events.cpp`, `vkcore/test_tracking_loss.*`).

## 6. Before and after on the rig

The final build's default (`m2` `after`) against the same build with the reset off (`m2` `off`, the build before it
as far as DLSS is concerned) on the same scripted events, ratios as in section 4 (eye L / eye R) [rig, log]:

| Event | Ratio | Reset lines (after) |
|---|---|---|
| snap turn 1 | 1.159 / 1.098 | `a snap turn; the view turned 45.0 deg` |
| snap turn 2 | 1.088 / 1.142 | `a snap turn; the view turned 45.0 deg` |
| drift (tracking loss) | 1.099 / 1.168 | `a turn of the head or the game's view; ... 25.0 deg and moved 0.30 m` |
| recenter | 1.074 / 1.087 | `a re-anchor of the room (user recenter); ... 25.0 deg and moved 0.39 m` |
| drift's end (found again) | 1.139 / 1.098 | `a turn of the head or the game's view; ... 25.0 deg` |
| teleport 4 m, no turn | 1.006 / 1.007 and 0.993 / 0.993 (`move` against `off`) | none (a move alone) |
| head not tracked 2 s | log only | none of its own; the missed-tick reset at its end |
| pause menu | log only | none of its own; the engine's at the close |
| pit, the game's teleports | log only | 41, 135, 45 and 45 degrees: one reset each |

Besides these, each run's first `setviewpos` from the spawn (96 degrees) got its reset, and no other reset line
appeared in any run. `off` in the final build gave the same numbers as the test build's `off` (snap 1, eye L: 4.42
to 3.10 against 4.37 to 3.07).

### 6.1 A sustained fast smooth turn at a low frame rate

The same scene with smooth turn at its fastest (`ETERNALVR_TURN=smooth`, `ETERNALVR_TURN_RATE=400`), the head swaying
30 degrees with a 2.4 s period, the frame rate held down to about 21 game frames a second by a CPU load of 20 ms at
each render's end (`ETERNALVR_TEST_CPU_LOAD_MS=20`), the turn stick held right from 12 to 20 s and left from 24 to
30 s [rig, log]:

| Build | The right turn: frames over 12 degrees | Resets on it | The left turn |
|---|---|---|---|
| before the cap (`dr-smoothturn-logonly-m2b`) | 15 to 23 degrees a frame | one on every frame: the 200 reset lines of the session were used up by game frame 704, in the left turn | a reset on every frame while lines were left |
| final (`dr-smoothturn-logonly-m4`) | 167 frames, 15.2 to 23.9 degrees a frame | 1, at game frame 423; the other 166 sustained, none capped, and the once line `the view keeps turning over 12 deg a game frame (15.8 deg ...)` | 1, at game frame 673, no other reset line in the session |

The same final build kept both 45-degree snaps' resets (`dr-snap-logonly-m4`: `a snap turn; the view turned 45.0
deg` at game frames 1561 and 2463), and the smooth turn's start is no longer named a snap turn (the cause line now
asks the input mapper's turn mode).

## 7. The merge QA's DLSS scenarios

On the final build (the Debug layer the merge QA runs), `qa-suite.ps1 -Only
foveation-eyes-dlss,depth-layer-dlss,foveation-eyes-reload` (the three scenarios that run DLSS), once on the game's
own DLSS and once with `-DlssDll` (NVIDIA's 310.9.16): all six passed (foveation-eyes-dlss 150 s and 109 s,
foveation-eyes-reload 267 s twice, depth-layer-dlss 107 s and 108 s) [rig]. In the `-DlssDll` logs each scenario
loaded 310.9.16, and foveation-eyes-dlss and depth-layer-dlss each logged one reset, at game frame 4 of the map's
start (`a teleport with a new heading; the view turned 45.0 deg and moved 319.20 m`: the spawn's first view),
foveation-eyes-reload none [log]. After the sustained-turn rule and the rate cap, the three again with `-DlssDll`
310.9.16 on that build: all passed (146 s, 268 s, 108 s) [rig].

## 8. NGX's own work passing through untouched (T-033): what a check would take

Not done: it is not cheap. NGX's driver (`_nvngx.dll`) is handed the game's instance and device and gets its Vulkan
functions through the loader, so its calls come through every hook the layer hands out for the game's device
(`findDeviceHook`: the stall watch, CPU and GPU timing, the UI layer, the shader dump, the SSR fade patch,
foveation's hooks, the command-buffer check) [code]. The hooks see the calls at call time, not at lookup time: the
loader resolves the layer's functions once, when the device is created, so watching `vkGetDeviceProcAddr` cannot
tell NGX's calls apart [inferred]. A check would take:

1. a thread-local "inside NGX" flag set around the original NGX calls (the game's `CreateFeature`, which
   `dlss_dll.cpp` already detours with a newer DLL; the evaluate and release detours of `taa_ngx.cpp`; the twin's
   create), as T-033 describes;
2. in each device hook above, one test-only line that counts the call under the flag and whether the hook changed
   anything (an argument rewritten, a command recorded, a shader patched);
3. a rig run with DLSS on (with the newer DLL and with the game's own), and a QA scenario that fails on any change
   counted under the flag, with the list of the Vulkan functions NGX called.

About ten hook files and one scenario. The hooks today key on the game's own objects (shader hashes, render passes,
the GUI image), which suggests NGX's compute work passes through, but that is [inferred], not checked.

Since done, differently: `docs/rig-findings/ngx-passthru.md` watches the whole chain from its two ends instead of a
line in each hook, and found NGX's work untouched with both DLLs.

## 9. Left open

- T-033's check (section 8): since done, `docs/rig-findings/ngx-passthru.md`.
- No headset look: the measure is the distance from the settled picture on the simulator; how a snap turn's first
  frames look in a headset with and without the reset was not seen.
- Parallel Eye Rendering (`view_dlss.cpp`) has its own reset plan (`view_dlss_plan.hpp`) and is not changed here.
