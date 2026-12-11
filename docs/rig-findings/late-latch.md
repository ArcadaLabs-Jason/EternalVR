# Late latch: the head located again when the render takes the frame (2026-11-22)

`ETERNALVR_LATE_LATCH=1`, off by default; the launcher's "Fresher head turn (experimental)" on the Advanced tab
(View group, off by default, saved in the profile) passes it in mono and in stereo without Parallel Eye Rendering
or Alternate eyes. Code: `src/features/tracking/late_latch.*`
(the math, unit-tested), `src/vkcore/presenter_late.cpp` (the glue), `src/vkcore/presenter_latch.cpp` (the render
latch hook, which records when each game frame's view is latched in every session).

## Question

The pose-age work (`presenter.md`, "Pose age, measured again") measured on the test PC (OpenXR simulator, 90 Hz,
RTX 3080 Ti) p99 pose ages, as T-111 defines them, of 17.4 ms in mono at the default pacing, 25.0 ms in held mono
and 26.1 ms in Stereo (held, the default), against a bound of 22.2 ms. Held, the camera hook locates the head as
soon as the render thread is released, and the frame then waits about a display period before the render draws
it. The proposal there: locate the head again where the render takes the frame and draw and submit that pose.
Is the gain real, and can the late view stay consistent with what the game built from the earlier head?

## Design

**Where the head is located again.** At the render latch (`idRenderWorldLocal::Render`, just after `r = g` copies
the game's view for the renderer and before the matrices are built from `r`; engine-facts.md section 4.3): the
first latch that matches a game frame's view locates `VIEW` in `LOCAL` again, for the same predicted display time
the camera hook located it for (the frame is shown then whichever head it is drawn with, so only the prediction's
horizon gets shorter; the pose lead's target is unchanged), adds the test sway at that moment as the camera hook
does at its own, and decides for the whole frame: every other latch of the frame (mono draws a frame's view
through two latches, the world-views pass and the screen view; Route S through four, two per eye) takes the same
head. The decision is made once, under one lock held across the location (a few microseconds): a latch of the
frame that comes while another decides waits for it, whichever of them came first, so two passes of one frame never
draw different heads (`late_latch::step`). Under Route S the per-eye hook of eye L may decide too, if it runs
before any latch of its frame; eye R's chain never locates: it takes eye L's decision, and a frame that reached
eye R undecided keeps the camera hook's head for all its latches (`presenter_late.cpp`).

**Which frame a latch draws.** The latch finds the frame by the bits of the view axis the camera hook wrote. A
still head (or a paused game) writes the same bits frame after frame, so a latch could take the newer frame's
record and decide with its pose time. With the late latch on, the camera hook steps the axis it writes by one float
in forward.x (about 1e-7) until no record in the history has its bits (`late_latch::distinctAxis`); off, nothing
changes.

**What takes the late head, and what keeps the camera hook's.** Only the head's orientation changes; the late
head is the camera hook's turned by the head's turn since then (`late_latch.hpp`):

| Part | Head |
|---|---|
| The latched view's axis (mono, and Route S's head-centred latches): `composeHeadAxis(body, late head)` in the camera hook's body frame and room turn | late |
| Route S: each eye's offset from the head-centred origin and its axis, written by the per-eye hook before its latch (the eyes turn about the head centre) | late, one head for both eyes |
| The projection layer's views (mono: the head, Route S: each eye) | late orientation, the camera hook's position |
| What the XR worker places by the submitted head: the head-locked HUD, UI and performance quads, the HUD markers, the gun crosshair's upright | late (they stay on the image drawn) |
| The view's origin, the head's position, the room-scale lean cap and collision fade | camera hook |
| The game's simulation of the frame: head aim's angles, the body's yaw, the hands and the gun, the arms, the shots, the aim dot's ray | camera hook |
| The GUI the game draws, the menu's 3D model | camera hook (not head-turned) |

Why the orientation only: a head moves a few millimetres in the 6 to 9 ms between the two locations, while
turning it is what ages, and the position decides things the late view must not undo (the lean cap and the head's
fade in walls, both decided at the camera hook; a late position could put the eye into the wall the camera hook
kept it out of). The submitted pose keeps the camera hook's position with the late orientation, which is exactly
what is drawn, so the runtime's reprojection starts from the right pose.

**Where the late head is not used** (the frame keeps the camera hook's head, counted by reason in the 10 s line):
cutscenes and cinema frames; the game driving the camera (a forced view, a glory kill's or pickup's camera, the
hands animation's camera, a camera turn on top of the head, a steady glory kill's held eye); a menu over the game;
a piloted demon (its models sit on the camera hook's view); Parallel Eye Rendering, alternate eyes and the stereo
experiments; a head that could not be located again; a turn over 15 degrees since the camera hook (a tracking
error). A menu that comes up between the camera hook and the frame's first latch keeps it too (the decision reads
the menu flags again).

**The pose submitted with an image.** The record the camera hook writes for the frame (its pose, its eyes) is
updated with the late head under the history lock when the frame is decided, before anything is drawn from it. An
image is submitted with the record the present picks: in mono the frame the render latched most recently
(`latchedSeq`; the measured pipeline puts the presented image's frame there, engine-facts.md section 7b), under
Route S the frame of the image's eye tags. Where that is the frame drawn, the same quaternion that turned the view is
submitted (`late_latch_tests.cpp`: the submitted eye, taken into the game's room, gives the axis the eye was drawn
with; the two eyes share one head; the baseline turns with it); where the present picked another frame, the pose
was another frame's before this change too. On the test PC a later latch of the same view checks the previous
render's inverse view matrix against the early and the late forward; that check ran on the simulator only.

**What it cannot change.** The game simulated the frame from the camera hook's head, so the aim, the gun and the
body are as old as before; the late view only shows the world from a fresher head. The runtime already reprojects
the head's rotation from the submitted pose to the display, so what a player gains is a shorter prediction for the
part the runtime does not correct (its prediction error, positional and animation detail), not the milliseconds
themselves [inferred].

## Results

Test PC (RTX 3080 Ti, i7-9700K), OpenXR simulator at 90 Hz, e1m2's start, 1280 x 720, the release layer unless a
row says debug, GPU, CPU and copy timing on, the latency table's CSV on, the head swaying 20 degrees every 2 s
(`ETERNALVR_TEST_HEAD_SWAY=20,0,2`: the simulator's head is still, and a still head would give the late latch
nothing to turn), 65 s each; the late latch off and on in turn [rig, log].

**Where the render takes the frame.** The render's first latch of a game frame comes 0.07 to 0.11 ms (mean; p99
0.12 to 0.28) after the render thread's release in every run, held or not, mono or Route S: the latch is at the
start of the frame's render, as the proposal assumed. From the camera hook to it: held mono 9.3 ms, Route S held
4.5 to 5.0 ms (release build, 90 pairs a second) and 5.4 to 5.9 ms (debug build, 64 to 70 pairs a second), mono
not held 2.9 ms. Mono's two latches of a frame are 0.12 ms apart; Route S's first and last (eye R's) 4.6 to 5.1 ms.

**Pose age.** T-111's p99 is the 10 s pose line's (every headset frame, the mean of the windows in play); the
frames over the bound are the pose line's too; the shown images' ages are the latency CSV's (ms):

| Run | Pose line p99 | Over 22.2 ms | Shown images mean / p50 / p99 | GPU busy | Render (release to hand-over) |
|---|---|---|---|---|---|
| Held mono, off: `a1/a2/a3-mono-off` | 24.60 / 25.08 / 25.12 | 19.3 / 17.0 / 17.0% | 21.7 / 21.5 / 24.4 to 24.8 | 2.98 / 2.93 / 3.00 | 4.94 / 4.93 / 4.87 |
| Held mono, on: `a1/a2/a3-mono-on` | 16.96 / 16.73 / 15.15 | 0.5 / 0.3 / 0.3% | 12.3 / 12.1 / 14.9 to 15.6 | 2.94 / 2.93 / 2.94 | 4.99 / 5.02 / 4.91 |
| Route S held, off: `a1/a2/a3-stereo-off` | 26.61 / 30.64 / 21.07 | 2.0 / 12.1 / 0.8% | 17.5 to 18.6 / 17.4 to 17.7 / 19.7 to 28.7 | 5.93 / 6.08 / 5.83 | 9.34 / 9.80 / 9.22 |
| Route S held, on: `a1/a2/a3-stereo-on` | 24.91 / 24.08 / 19.04 | 1.9 / 3.6 / 0.4% | 12.7 to 13.8 / 12.5 to 13.0 / 15.1 to 24.3 | 5.98 / 6.19 / 5.84 | 9.56 / 9.75 / 9.33 |
| Route S held, debug, off: `b1/b2/b3-stereo-debug-off` | 25.60 / 27.80 / 26.46 | 55.6 / 100 / 82.6% | 22.5 to 24.4 / 22.5 to 24.2 / 25.6 to 27.8 | 5.66 / 5.86 / 5.86 | 14.21 / 15.42 / 14.78 |
| Route S held, debug, on: `b1/b2/b3-stereo-debug-on` | 20.24 / 21.05 / 20.67 | 0.2 / 0.3 / 0.3% | 18.3 to 18.6 / 18.2 to 18.4 / 20.3 to 21.0 | 5.80 / 5.87 / 5.92 | 15.30 / 15.54 / 15.30 |
| Mono not held, off: `b1-mono-free-off` | 15.76 | 0.1% | 11.5 / 10.9 / 15.8 | 2.93 | 4.42 |
| Mono not held, on: `b1-mono-free-on` | 12.96 | 0.1% | 8.6 / 8.0 / 12.7 | 2.94 | 4.40 |

- Held mono: the age falls by the whole wait, 9.3 ms (21.7 to 12.3 ms mean), more than the 6 ms estimated in
  `presenter.md`; the p99 meets the M3 bound (15 to 17 ms of 22.2) with 0.3 to 0.5% of frames over it, from 17
  to 19%.
- Route S: the age falls by 4.2 to 5.8 ms at the mean (about the time from the camera hook to eye L's latch), the
  shown images' p99 by 0.8 to 4.6 ms in the release runs and 5.4 to 6.8 ms in the debug runs. The release runs'
  pose line p99 moves with single windows that had a hitch (43.5 ms in `a1-stereo-on`, 44.8 ms in
  `a2-stereo-off`); the other windows are 14.9 to 25.3 ms on and 19.6 to 29.8 ms off. In the debug runs, where the game draws a pair in 14 to 15 ms, the frames over the bound go from
  56 to 100% to 0.2 to 0.3%, and the pose line's p99 from 25.6 to 27.8 ms to 20.2 to 21.1 ms.
- GPU time is the same within the runs' spread. CPU: the process's time per tick 50.02 / 50.03 / 48.41 ms off and
  50.05 / 51.39 / 48.26 ms on (release Route S). The late location itself (`xrLocateSpace` and the sway, from the
  first latch's start to its return) takes 2 to 5 us at the median, 3 to 7 us at p99, in every run with it on. The
  release runs hold 90 pairs a second either way; the debug runs ran 70.3, 64.8 and 67.6 pairs a second off and
  65.3, 64.3 and 65.3 on, the render's time from the release to the hand-over following the rate (14.2 to 15.4 ms
  off, 15.3 to 15.5 on): within the spread of the off runs, and the location's few microseconds cannot account for
  2 ms of the frame [log, inferred].

The final commit's build, once each with the late latch on (`f1-mono-on`, `f1-stereo-on`): held mono pose line
p99 14.87 ms (0.1% over the bound), shown images 12.3 ms mean; Route S 19.66 ms (0.5%), 12.7 ms mean.

**The view drawn is the late one.** At every later latch of a frame the previous render's inverse view matrix held
the late forward and not the camera hook's, in all of them: 411 to 702 checks per 10 s in the held runs, 48 to 52 in
mono not held, where most turns were under the 0.2 degrees the check can tell (`late latch:` lines; turns of 0.11 to
0.37 degrees on average, at most 0.81, under the sway) [rig].

**The two eyes and the motion** (Route S, e1m3's cp_03_shoot_gate, TAA and SSR off for the eye pairs, the head
swaying as above; `cap-*-off`, `cap-*-on`; `tools/stereo/eye_diff.py`, `motion_diff.py`) [rig]:

| Capture | Off | On |
|---|---|---|
| Both eyes drawing the same view (`ETERNALVR_STEREO_SAME_VIEW=1`), 45 pairs: pixels differing, mean difference | 0.22%, 2.31 | 0.26%, 2.32 |
| Per-eye views, 46 pairs: disparity (px, mean and sd), match error | -93.6 (7.6), 49.0 | -92.7 (6.2), 47.6 |
| Motion vectors, 37 captures: eye R's speed against eye L's (mean, sd), eye L's moving pixels eye R loses | 0.931 (0.064), 0 | 0.922 (0.024), 0 |

In the same view the two eyes match as closely with the late head as without it, so eye R's view is drawn from eye
L's late head; with each eye's own view the disparity and the motion between the eyes are as before. A mismatch of
the two eyes by the late turn (0.2 degrees, about 3 px at this size) or between frames would show in these.

**The QA scenarios that touch the camera, with the late latch on** (`-GameEnv ETERNALVR_LATE_LATCH=1`, the debug
layer, Route S as the suite runs it; `QA-on`): baseline, head-sweep, glory-follow, glory-steady,
chainsaw-kill-head, death-camera, cutscene-around and climb-hand all pass. In them 1,000 to 8,200 frames each were
drawn late, and the frames the gate kept on the camera hook's head were the takeovers' (74 to 1,019 for the game's
camera per scenario, 11,260 cutscene frames in cutscene-around, 1,518 under a menu in head-sweep) [rig, log]. The
scenarios check the camera hook's written view, the takeovers' entry and exit and the layer's state; they do not
look at the image.

**After the review round** (one decision per frame under its lock, the camera hook's axis stepped off earlier
frames' bits, the launcher's option) [rig, log]:

- Held mono, the rig's runner (the launcher does not hold mono): `c1-mono-off` pose line p99 25.17 ms, 19.9% over
  the bound, shown images 21.8 ms mean; `c1-mono-on` 15.15 ms, 0.2%, 12.3 ms; every check drew the late view.
- Through the launcher's own session path (`--launch` with the real game, its plan, snapshot and restore; the
  defaults, Route S matched to the headset at the automatic size): `c1-launcher-stereo-off` (no
  `ETERNALVR_LATE_LATCH` in the plan) p99 25.36 ms, 2.0% over the bound, 18.4 ms mean; `c1-launcher-stereo-on` (the
  plan passes `ETERNALVR_LATE_LATCH=1`) 20.56 ms, 0.7%, 13.5 ms; GPU busy 7.25 and 7.27 ms per pair, the process's CPU
  47.9 and 47.6 ms per tick, 90 pairs a second in both. `c1-launcher-mono-on` (mono, not held): 15.58 ms, 11.6 ms mean.
- The same QA set with the late latch on passes again (`QA-fix`: baseline, head-sweep, glory-follow, glory-steady,
  death-camera, cutscene-around, climb-hand), and launcher-e2e passes with its new checks (no
  `ETERNALVR_LATE_LATCH` by default; passed in mono with the option on). With a still head (the QA runs have no
  sway) the camera hook stepped its axis on about 97% of the frames (633 to 637 of 653 to 657 per 10 s in baseline);
  under the sway on none.

## What is still unchecked

- A headset: the runtime's reprojection from the submitted pose, the comfort of the shorter prediction, and whether a
  player sees any difference at all. The simulator neither predicts nor reprojects, and its head is a script.
- A real head's motion: the sway turns 0.2 to 0.4 degrees between the two locations; a fast real turn turns more,
  within the 15 degree limit.
- Other PCs and runtimes (the first latch's place after the release is the engine's, the runtime's `xrLocateSpace`
  cost is the runtime's), Parallel Eye Rendering and alternate eyes (not built for them).
- Which of the engine's culling, visibility and shadow inputs come from the latched view and which from the game's
  own view of the camera hook is not traced. Any that come from the camera hook's view disagree with the drawn view
  at the screen's edge by the turn: 0.2 to 0.8 degrees under the sway, up to the 15 degree limit for a fast real turn.
- The weapon and the hands under the late axis: the game placed them from the camera hook's head and the late view
  draws them from the late one; no capture looked at the gun against the world under a turn.
- A frame that keeps the camera hook's head after late frames (the head not located for a moment, a turn over the
  limit, a menu or takeover starting): the head-locked HUD, placed by the submitted pose, steps back by the turn for
  that frame.

## Recommendation

Keep it opt-in until a headset look, then make it the default if the look is clean: on the test PC it takes the
held wait out of the pose's age (9.3 ms in held mono, 4.2 to 5.8 ms in Route S), brings held mono's p99 under the
M3 bound, costs no GPU time and about one `xrLocateSpace` of CPU per frame, and the late view is the one drawn,
submitted and shared by both eyes. What it cannot do is make the game's own simulation (aim, the gun, the body)
any younger.
