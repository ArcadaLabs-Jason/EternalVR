# The ROADMAP's open boxes, run as written on the test PC (2026-11-22)

docs/ROADMAP.md ticks a criterion only when its own check has been run as written. On main at `16da85c7` (0.1.102
and the merges for 0.1.103) 86 boxes were open. This page lists every one of them, says which kind of check each
names and whether the test PC can run it, and records the runs made for the ones it can.

The test PC: RTX 3080 Ti (the only GPU), OpenXR-Simulator with the scripted controllers, the Steam version of the
game, no headset. Its only display is the virtual display, which is also the primary one. The build is the
`windows-msvc` build of `16da85c7` (both presets built and their tests passed, the launcher's 1371 tests passed).
Labels: [rig] seen on the test PC, [log] read from a layer log, [code] read from the source, [static] read from
the docs, [inferred] reasoned and not seen. Nothing here was tried in a headset.

Verdicts: **ticked** (the check ran as written and passed), **fail** (it ran, or its record was read, and it does
not pass), **cannot run here** (it names a second GPU, the RTX 4080, a headset runtime, a tester, a tool or a test
switch that does not exist), **owner** (an [owner] check, or a box with an [owner] half, which stays open),
**not built** (the box asks for something the code does not have), **reword** (a later decision changed what the
box should ask).

## Counts

After both rounds of the day (round 2 applied the decided rewording, built the cvar check and found
the frame-rate cap):

| | Boxes |
|---|---|
| Open before | 86 |
| Ticked | 13: round 1 Rig scripts, Game states, Live capture set, Usercmd movement precision; round 2 Lab copy, Frame-rate cap and dynamic-resolution cvars, Render-view build point, Layer scope, BATTLEMODE guard, Forced pacing cvars logged, Arms at the grip, Rest of tier B; round 4 Forced cvars as data |
| Retired | 1 (Debug stereo peek) |
| Fail | 3 (Game builds recorded, Presenter record, CI) |
| Cannot run here | 24 |
| Owner (an [owner] box or half) | 27 |
| Not built | 10 |
| Reworded, still open | 2 (Multiplayer safety on the build that leaves the rig, Two-hand support grip) |
| Not run | 4 |
| Run in part, still open | 2 (M4.5 Settings and saves, M7 Cutscenes and videos) |
| Open now | 72 |

## Runs

All on main at `16da85c7`, 2026-11-22, the `windows-msvc` build. Game runs: Route S on the simulator through the
rig scripts (`run.ps1` via `launch-ht.ps1`, as the QA suite starts them), each stopped with `stop.ps1` and its
Steam-Cloud files put back.

| Box | Check | Result | Run |
|---|---|---|---|
| M1 Rig scripts | the rig-script suite, as written | PASS, 65 of 65 [rig] | `suite-20261122-123709` |
| M3 Forced pacing cvars logged | the baseline scenario's layer log | `rs_enable 0` and `r_swapInterval 0` logged on the command line at 8.8 s and read back as the running values at 19.1 s; no frame-rate cap logged [log] | QA `QA-b1`, `baseline` (`20261122-124954-qa-baseline`) |
| M2 Layer scope (parts) | the guard's stand-in program | PASS: the multiplayer arguments refused before the layer loads, an exe that is no known build refused with every point missing, another app's instance passed through, another file name left without a layer log [rig] | QA `QA-b1`, `mp-guard-standin` |
| M4 Game states | `pause-first-mission`, `baseline`, `glory-follow`, `death-camera`, `cutscene-screen`, `cutscene-around` | PASS, 7 of 7 with the stand-in [rig, log] | QA `QA-b1` (`20261122-124805` to `20261122-130322`) |
| M4 Live capture set | eye pairs, TAA off, HUD hidden, SSR and RT off, two scenes; TAA on with the motion capture | PASS [rig, log] | `20261122-130811-cap-combat-eyes`, `20261122-131044-cap-outdoor-eyes`, `20261122-131247-cap-combat-motion`, `20261122-131435-cap-outdoor-motion` |
| M5 Usercmd precision | the precision test, 2 to 20 cm, forward and right | PASS [log] | `20261122-131626-steps-forward`, `20261122-131836-steps-right` |
| M4.5 Settings and saves (the open run) | a session killed mid-play, then a flat launch from Steam, the profile read | PASS for that clause [rig] | `20261122-132541-killflat`, `20261122-132853-cloud-restore` |
| M4.5 CI | the newest runs on GitHub | FAIL: no job started [static] | run 45052167647 (for `16da85c7`) |

### Game states (M4)

Each state logs its own start and end in the layer log [log]:

- **Loading:** `xr: screen run N starts` (the game's frames on the cinema screen) and `screen run N ends after X s:
  head-tracked frames again`; in `pause-first-mission` the map's two loading phases (5.3 s and 24.7 s).
- **Menus:** the pause menu: `menu: the game shows its cursor (a menu over the game): panel 2.00 x 1.12 m`, head
  aim holding the body and the mirror showing the panel, then `menu: the panel is down (held 0.15 s)` and the mirror
  back on the eye.
- **Camera takeovers:** `glory-follow`, 5 glory kills, each `glory: kill N starts (follow)` and its end, the written
  pitch and roll within 0.00 deg of the head's while the kill's camera turned; `death-camera`, the death and the
  living player back, the head's pitch and roll kept while the death camera looked almost straight down;
  `cutscene-screen` and `cutscene-around`, the cutscene's start and end on the flat screen and around the player,
  the head's pitch and roll kept while the cutscene's camera pitched.
- **Gameplay:** `aim: head aim on` at the map's start, and back after each of the above.

### The live capture set (M4)

Two world scenes, the start checkpoints of the combat and outdoor benchmark routes (Cultist Base at
`cp_03_shoot_gate`, Exultia's start), 1280 x 720 per eye (the suite's window size), the simulator's head swaying
20 degrees every 8 s, every 90th eye pair written.

| Scene | Settings, as the layer logged them | Pairs | Motion captures |
|---|---|---|---|
| combat | per-eye TAA off (`ETERNALVR_STEREO_TAA=0`), `r_antialiasing 0`, `r_TAASafeMode 1`, `g_showHud 0`, `r_SSR 0`, `r_useRayTracing 0` | 62 | |
| outdoor | the same | 39 | |
| combat, TAA on | per-eye TAA (the default), `g_showHud 0`, `r_SSR 0`, ray tracing off | 29 | 30 |
| outdoor, TAA on | the same | 32 | 33 |

The captures stay on the test PC, with this run's other artifacts. Closest to the stereo oracle this PC has
[rig]: `tools/stereo/eye_diff.py` finds the two eyes differing in 77 to 95% of the pixels of every pair, as
per-eye views should, and on ten sampled pairs one horizontal shift of -311 to -318 px (eye L's content to the
right of eye R's) in both scenes; `tools/stereo/motion_diff.py` finds eye R's motion vectors moving wherever eye
L's are in all 63 motion captures (`lost 0.00`). Neither is the depth-reprojection oracle the M4 box asks for.

### Settings and saves: the game killed, then flat from Steam (M4.5)

1. The profile (`PROFILE\profile.bin` of each Steam account on the PC) copied.
2. A stereo session on the simulator into Exultia (`e1m2_battle`), killed with `taskkill /F` 25 s into play.
   The profile had changed by then: the game saves it during the session.
3. The rig's cleanup of the killed run: the local settings put back and verified (as the launcher's restore
   does); the Steam-Cloud files kept as the game left them.
4. `steam.exe -applaunch 782330`: the game started flat, with no EternalVR module in the process and no
   launcher, ran 100 s and was closed through its window.
5. The profiles read with the account's key and compared field by field (`tools/rig/qa/qa-cloud.ps1`'s parser).

Results [rig]: before to after the kill, 13 fields changed, all of them fields the game rewrites in every run
(its statistics, the telemetry queue and the like), and no cvar field; after the kill to after the flat session,
identical (the flat session did not save it again); the other account's profile untouched. Nothing the layer holds
reached the profile. The flat session rewrote `DOOMEternalConfig.local` and `user\config.json`; both were put back
afterwards, and the cloud files went back with one resync launch (`20261122-132853-cloud-restore`).

### Usercmd precision (M5)

In `docs/rig-findings/usercmd-precision.md`.

### Forced pacing cvars (M3)

The baseline run's layer log has `seq: command line cvars: ... rs_enable 0 r_swapInterval 0` at 8.8 s and the
game's own reading `game settings: ... rs_enable 0, ... r_swapInterval 0` at 19.1 s: the two forced values match
what runs. The third pacing cvar of T-047, the game's frame-rate cap, is neither forced nor logged, because its cvar
has not been found (M1, open question 20). The box stays open on that clause.

### CI (M4.5)

`gh run list` for the dev repository: every run since 2026-11-14 ends in 3 to 5 s, "The job was not started because
recent account payments have failed or your spending limit needs to be increased". The newest is run 45052167647,
for `16da85c7` (17:55 UTC). The clang-tidy job has still run only as the same steps on the test PC.

## Every open box

In the ROADMAP's order. "Scripted" is an untagged box (the rig scripts and the tests judge it).

### M1 Rig bring-up and reconnaissance

| Box | Tag | The check it names | Verdict here |
|---|---|---|---|
| Rig scripts (T-108) | scripted | the rig-script suite, with a run killed at each contract step | **ticked**: 65 of 65, among them a run killed at each step, a cleanup killed mid-restore and the refusals (elevated, no Steam, a game running) |
| Session-driven runs (D-041) | scripted | a work block's virtual display added and gone after, settings matching their snapshots by SHA-256 | **cannot run here**: the virtual display is this PC's only and primary display, so a block cannot add it and take it away. Closest: the rig-script suite's display tests with the stub controller pass (display added, an earlier session's removed, the add failure, no change while a game runs), and every run's cleanup checks the settings by SHA-256 |
| Lab copy (T-108) | scripted | a lab copy made and run, or the fallback recorded | **ticked (round 2)**: the fallback recorded as the box's answer: no lab copy is kept; every rig run uses the playable install directly (`run.ps1 -Exe retail`); the Meathook sessions it was for are done |
| Game builds recorded | scripted | the builds in the code and the launcher's data, each exe's SHA-256 in its first finding, the exes archived, the direct launch | **fail** [static]: both builds are listed and the Steam exe's SHA-256 is in `engine-facts.md`, the direct launch in `launch.md`; the Game Pass exe's SHA-256 is in no finding (on this PC the Game Pass exe cannot be read, its folder is the Xbox app's); the archive of exes is on the owner's PC and cannot be checked here |
| Resolver dry run (T-060) | scripted | an offline check of every anchor and signature per exe, in a new `resolver-dryrun.md` | **cannot run here**: there is no offline dry-run tool and the file is not written |
| Render-view build point (PLAN 1.17) | scripted | the build point, render entry, the build point's thread, the pipeline depth, recorded | **ticked (round 2)**: the thread (any of the engine's 8 job workers), the depth (one frame at the present) and the order (every latch takes the view the camera hook just wrote) measured and recorded in `engine-facts.md` section 7b |
| Flat baselines | owner | | **owner** |
| Frame-rate cap and dynamic-resolution cvars (T-047) | scripted | both cvars identified | **ticked (round 2)**: the Video menu has no frame-rate limit (the exe's settings strings, the profile's Video settings); the engine's cap is `com_adaptiveTickMaxHz`, read as 1000 at session start; dynamic resolution is `rs_enable` (`engine-facts.md` section 7a). Which of `rs_enable` and `r_enableResolutionScale` the menu's mode writes is still not seen |
| Unit scale and eye height | owner | | **owner** |
| Runtime-set cvars and persistence (T-100) | scripted | a new `config-persistence.md` | **not run**: the file is not written; the data so far is in `launch.md` and `profile-leak.md`. A run of its own, not done this round |
| Menu-scene capture with both GPUs (T-080 to T-082) | scripted | the instance, the device picked with both GPUs present, the final eye image | **cannot run here**: one GPU |

### M2 Skeleton in the game

| Box | Tag | The check it names | Verdict here |
|---|---|---|---|
| Layer scope (T-109) | scripted | the layer only in the game, pass-through elsewhere, the replay tool under `ETERNALVR_REPLAY=1`, kill switches, run.ps1's Steam refusal | **reworded and ticked (round 2)**: the replay clause dropped (T-133); the sandbox exe, installed here, gets a pass-through layer (EternalVR.dll loaded, no layer log); the stand-in program, the `layer_gate` tests, the Steam refusal and the log lines (see "Round 2") |
| Resolver, one target forced to fail (REQ-08) | scripted | one resolver target forced to fail disables only its feature | **cannot run here**: the layer has no switch that forces a target to fail |
| Camera hook, debug yaw offset | scripted | a 90 degree debug yaw offset through the hook, no geometry missing against a flat view facing that way | **cannot run here**: no debug yaw switch is left in the layer and no tool compares the two views; the culling question it stood for is the M4 culling test |
| Forced cvars as data (T-092) | scripted | the two lists, and a check that code sets no cvar outside them | **ticked (round 4)**: the strays moved onto the hold list (round 3), GPU triangle culling off in stereo (held, `0 -> 1`), aim assist reworded; `check_cvar_writes` clean |
| BATTLEMODE guard (REQ-16) | scripted | each signal injected through a development-build hook, the real BATTLEMODE menu, fail-closed, the anti-cheat folder check with stand-in files | **reworded and ticked (round 2)**: the test trip, the real BATTLEMODE menu (run today), the stand-in program and the anti-cheat checks (see "Round 2") |

### M3 First head-tracked view

| Box | Tag | The check it names | Verdict here |
|---|---|---|---|
| D3D12Presenter in VDXR and Meta Link | owner | | **owner** |
| Head-tracked mono view | scripted + owner | a synthetic 30 s head sweep's logged angles; [owner] a static object in the headset | **owner** (the [owner] half) |
| Frame loop on the XR worker (T-122) | scripted | no wait on snapshots, frames in flight within the M1 depth, zero layers while `shouldRender` is false | **cannot run here**: the pipeline depth it compares with is not measured (M1), and no scenario forces a runtime dashboard or proximity-off state on the simulator |
| Shared-image ring, 5 s D3D12 stall (T-040) | scripted | the D3D12 side stalled on purpose for 5 s | **cannot run here**: no switch stalls the D3D12 side (`ETERNALVR_TEST_HANG` holds a present on the Vulkan side) |
| GPU choice on the two-GPU rig (D-044) | scripted | the 4080 picked, LUIDs matching, forced mismatch refused | **cannot run here**: one GPU |
| Session after restart, sleep, resize | owner | | **owner** |
| Forced pacing cvars logged (T-047) | scripted | the pacing cvars logged at session start with their effective values | **ticked (round 2)**: the layer's `game settings:` line now carries the cap: `rs_enable 0, r_swapInterval 0, com_adaptiveTickMaxHz 1000` in the `baseline` run |
| Colour (T-080) | scripted | a read-back of the submitted swapchain image against the game's final eye image within 2/255 | **cannot run here**: no tool reads back the submitted swapchain image |
| No flicker over a 5 s D3D12 stall (T-091) | scripted | the frame log over the stall | **cannot run here**: as the ring's stall test |
| Presenter record (T-111) | scripted | a new M3 section in `presenter.md`: copies, fence waits, pose age against (pipeline depth + 1) periods | **fail (round 2: recorded)**: `presenter.md`, "Head-tracked mono": p99 pose age 29.9 ms against (1 + 1) periods, 22.2 ms; the runtime's prediction horizon is not logged |
| Debug stereo peek | scripted | alternate-eye rendering through the camera hook, debug only | **retired (round 2)**: Route S (T-131) is the stereo path; the box is now a note in the ROADMAP |

### M4 Stereo

| Box | Tag | The check it names | Verdict here |
|---|---|---|---|
| Game states (T-132) | scripted | gameplay, takeovers, menus and loading each logging their entry and exit; authored rotation stripped | **ticked**: six QA scenarios (see "Game states") |
| Positional tracking | scripted + owner | a logged 10 cm head move; [owner] in the headset | **owner** (the [owner] half) |
| Live capture set (T-133) | scripted | eye pairs in the two world scenes with TAA off, HUD hidden, SSR and RT reflections off; a TAA-on sequence per scene with the motion capture | **ticked**: 101 pairs with TAA off, 61 pairs and 63 motion captures with TAA on (see "The live capture set") |
| Stereo oracles (T-043) | scripted | the depth-reprojection check at the session's IPD, the per-eye motion-vector check, a planted fault | **cannot run here as written**: `tools/stereo/eye_diff.py` compares the pairs and finds their shift but does not reproject with depth; the depth-reprojection oracle is not built. Closest: see "The live capture set" |
| Culling test (T-038, T-073) | scripted | each eye against a reference render with Umbra and GPU triangle culling off | **cannot run here**: no tool renders the same frame twice with culling on and off |
| Depth layer (T-231) | scripted + owner | VDXR and Meta Link accept it; [owner] a head-shake test | **cannot run here**: the parts still open need a headset's runtime |
| Performance gates at 72 Hz | owner | | **owner** |
| Posture needs no setup | scripted + owner | unit tests; [owner] fresh starts | **owner** (the [owner] half) |
| Synchronized sequential stereo, Route S (T-131) | scripted | six sub-checks, among them the stereo oracle and the culling test | **cannot run here**: its sub-checks need the oracle and the culling test above |
| 72 Hz on each benchmark route (experiment) | scripted | p99 within 13.9 ms and under 1% missed frames at 72 Hz | **cannot run here**: the simulator runs at 90 Hz; the bench numbers at 90 Hz are in `perf-baselines.md` |
| 90 Hz at native Quest 3 size (experiment) | scripted | the same at Quest 3 size | **cannot run here**: the simulator's largest size is 2048 x 2208, 67% of Quest 3's pixels (`perf-targets.md`) |

### M4.5 Release track

| Box | Tag | The check it names | Verdict here |
|---|---|---|---|
| Multiplayer safety on the build that leaves the rig | scripted | the M2 injected signals, fail-closed, the anti-cheat checks, environment containment, a hashed game folder listing | **reworded (round 2), still open**: the checks as every package QA runs them, the 0.1.95 folder hash recorded; the anti-cheat negative test passed today on the box-run branch, but not yet on a build that leaves the rig |
| Launcher v0 | scripted | still open: SteamVR found through the Steam libraries on a PC that has it | **cannot run here**: SteamVR is not installed on this PC |
| Settings and saves (T-036, T-092) | scripted | still open: the game killed mid-session, launched flat from Steam, its profile read; the discovery rule on a clean machine or recorded as untested | **ran and passed that clause; stays open**: nothing the layer holds reached the profile (see below). Still open: the discovery rule on a clean machine (a Windows Sandbox run, T-105), or the decision to record it as untested |
| Adapter steering (T-111) | scripted | a two-GPU headset test | **cannot run here**: one GPU |
| CI (REQ-18) | scripted | still open: a green run on GitHub | **fail**: every run since 2026-11-14 still ends in seconds with no job started (the account's billing hold; the newest, for `16da85c7`, at 17:55 UTC today) |
| No stall or deadlock (T-023) | scripted + owner | the [owner] 30-minute headset session | **owner** |
| SteamVR | owner | | **owner** |
| Tester channel | owner | | **owner** (people) |
| HAGS-on behaviour from testers | owner | | **owner** (testers) |

### M5 Hands, aim and locomotion

| Box | Tag | The check it names | Verdict here |
|---|---|---|---|
| Usercmd injection, every default-map action | scripted | a checklist log of every action with the usercmd hook on and with the XInput fallback | **cannot run here**: no scenario or script walks every default-map action into a checklist log; the controls scenarios cover single actions. The fallback route itself can be forced (`ETERNALVR_XINPUT=1`) |
| Decoupled aim, closed loop (T-055) | scripted + owner | the swap-protocol run and [owner] trials | **owner** |
| Arms at the grip with per-weapon offsets (T-054) | scripted | the per-weapon table | **reworded and ticked (round 2)**: the arm solve and the per-gun rows; the arm unit tests and `arm-pose` passed, `hands_fovScale` held at 1 |
| Accidental-swap protocol | owner | | **owner** |
| Seated reach | owner | | **owner** |
| Audio listener follows the head | scripted | `s_showPaths 1` while turning the head | **not run**: a visual reading of the game's sound path overlay; no script judges it |
| Two-hand support grip and virtual stock | scripted | the last step of the arms track | **reworded (round 2), still open**: "Two-hand support grip (T-195 to T-197); no virtual stock (T-196)"; built and unit-tested, no scenario of its own yet |
| Usercmd movement precision (T-062) | scripted | 2 to 20 cm steps against the request, in a new `usercmd-precision.md` | **ticked**: every step within 0.4 cm, with body follow's deadzone at its smallest (`usercmd-precision.md`) |

### M6 VR UI

| Box | Tag | The check it names | Verdict here |
|---|---|---|---|
| idSWF target and menus on a curved panel | scripted | a curved panel, every R12 screen | **not built**: the panel is flat; no decision drops the curve |
| HUD split onto a message panel | scripted | a message panel in the lower centre, the look-down reveal | **not built** (as the box says) |
| Cylinder layers | scripted | cylinder layers where the runtime has them | **not built** [code]: no cylinder layer in the source |
| Legibility protocol | owner | | **owner** |
| Rest of tier B: a reticle at the hit surface | scripted | the reticle projected at the hit surface | **reworded and ticked (round 2)**: the check is the hand-aim dot's log line; `glory-follow` logged it at 0.3 to 6.2 m, where the ray meets the world, in all 20 of its 10 s lines |

### M7 Game states and comfort

| Box | Tag | The check it names | Verdict here |
|---|---|---|---|
| Every camera takeover handled (T-132) | scripted | the R12 inventory row by row | **not run this round**: the rows still awaiting the rig (Seek and Destroy, the Crucible, monkey bars, ledges, scripted shots, boss intros, the extra life, videos) need scenarios of their own |
| Cutscenes and videos per policy | scripted | cutscenes and videos presented per policy; third-person cutscenes never move the view rotation | **half run, stays open**: `cutscene-screen` and `cutscene-around` pass (on the flat screen and around the player, the head's pitch and roll kept); no scenario plays a video on its own (the World Spear torch video plays inside a cutscene), so the video half is not run |
| Vignette with event pulses; presets | scripted | the presets once the comfort options are settled | **not built**: the vignette is built, the Comfortable, Recommended, Advanced and Intense presets are not (foundation step 7) |
| Every campaign mission played | owner | | **owner** |
| Missed-frame fade (T-091) | scripted | after 45 repeats a fade to a static dim layer over 300 ms | **not built** [code]: the only fade layer is the head-in-geometry fade; nothing counts repeated frames toward a fade |

### M8 Profiles, bindings and launcher polish

| Box | Tag | The check it names | Verdict here |
|---|---|---|---|
| Game builds, a core feature forced unresolved (REQ-08) | scripted | a run on the known build with each of three features forced unresolved | **cannot run here**: the layer has no such test switch (as the box says) |
| Health notice and comfort defaults | scripted | the first-launch notice, a new profile from Recommended, the vignette alpha log | **not built**: the notice waits for foundation step 7 |
| Posture override | owner | | **owner** |
| Tester matrix | owner | | **owner** (testers) |
| A gaze-capable tester | owner | | **owner** (testers) |

### M9 Performance features

| Box | Tag | The check it names | Verdict here |
|---|---|---|---|
| Per-eye DLSS 4.x | scripted | still open: resets for the rest of R07's list, NGX's own work passing through untouched | **not built**: the layer raises no reset of its own for snap turn, recenter, tracking loss, teleports or a frozen world, and no check covers NGX's own work |
| AMD and Intel through OptiScaler | scripted | | **not built** (as the box says; v1) |
| Per-eye lens centring | scripted + owner | unit tests; [owner] the overlay on the Quest 3 | **owner** (the [owner] half) |
| Fixed foveation default | owner | the owner's headset check decides it | **owner** |
| No ghosting on the weapon under DLSS Quality | scripted + owner | the viewmodel motion-vector oracle with a planted fault; [owner] a visual check | **owner** (the [owner] half); the scripted half not run this round |
| Performance gates at 90 Hz | owner | | **owner** |
| Performance targets (T-075) | scripted | still open: at Quest 3 size, on the RTX 4080, in a headset's runtime | **cannot run here** |
| 120 Hz at Quest 3 size (experiment) | scripted | | **cannot run here** (Quest 3 size, a 120 Hz runtime) |
| Eye-tracked foveation by a tester | owner | | **owner** (testers) |
| The KHR foveation path on AMD and Intel | scripted | a log from an AMD or Intel GPU | **cannot run here**: NVIDIA only |
| FSR 4 through OptiScaler | owner | | **owner** (testers; not built) |
| Frame generation | scripted | steps (a) to (d) | **not built**: (a) and (b) shipped (New game frames only, v0.1.87; the depth layer, v0.1.93); the offline spike (c) is not done |

### M10 Beta and public release

| Box | Tag | The check it names | Verdict here |
|---|---|---|---|
| Release matrix | owner | | **owner** |
| Multiplayer safety on the release build | scripted | the checks on the release build | **cannot run yet**: the release build (v0.2.0) does not exist yet |
| SHA256SUMS, Defender submissions, signing | scripted | still open: the false-positive submissions to Microsoft | **not run**: a submission on Microsoft's site is a person's step, not a script's |
| README, install guide and the rest | scripted | still open: the health notice | **not built**: waits for the first-launch notice |

## Round 2 (2026-11-22, the same afternoon)

The rewording proposed above was decided, and the next round asked for the cvar-list check and the frame-rate cap. The
code is the box-run branch on `16da85c7`: `tools/check_cvar_writes.py` with `tools/cvar_writes.txt` and its tests,
a CI step for it, `com_adaptiveTickMaxHz` on the layer's `game settings:` line with a unit test, and the render
latch's depth count (`vkcore/latch_depth.*`) with its unit test. Both presets
built and passed their tests, the launcher's 1371 tests passed, clang-tidy found nothing new.

### Rewording applied in the ROADMAP

- **M1 Lab copy:** the fallback recorded as the answer (no lab copy; the playable install is used directly) and
  ticked on that record.
- **M2 Layer scope:** the replay tool's clause dropped (T-133). Its check ran in full and it is ticked.
- **M2 BATTLEMODE guard** and **M4.5 Multiplayer safety:** reworded to what is checked: the guard's hooks named in
  the log, the development build's test trip, the real BATTLEMODE menu, the stand-in program, the anti-cheat folder
  check; M4.5 records the 0.1.95 folder hash. No per-signal hooks were built.
- **M3 Debug stereo peek:** retired (a note in its place).
- **M5 Arms at the grip:** the arm solve (T-160) and the per-gun rows of `viewmodel_offsets.toml`, checked by the
  arm unit tests and `arm-pose`.
- **M5 Two-hand support grip:** "no virtual stock (T-196)"; still open.
- **M6 Rest of tier B:** the hand-aim dot's log line named as the check.

### Runs

| Box | Check | Result | Run |
|---|---|---|---|
| M1 Frame-rate cap | the frame-rate cvars read live (`ETERNALVR_DEBUG_CVARS` `name=?`) | `com_adaptiveTickMaxHz` 1000, no frame lock [rig] | `20261122-133922-qa-baseline` (QA `QA-cap`) |
| M3 Forced pacing cvars logged | the `game settings:` line of the new build | `rs_enable 0, r_swapInterval 0, com_adaptiveTickMaxHz 1000 (frame-rate cap, not in the menu)` at 20.8 s [log] | QA `QA-b4`, `baseline` |
| M5 Arms at the grip | `arm-pose`, the arm unit tests | PASS; `cvars: hands_fovScale 0.000 -> 1 (reads 1.000)` [rig, log] | QA `QA-b4`, `arm-pose` |
| M2 BATTLEMODE guard | `mp-guard-trip` | PASS: the trip in play, the cinema fallback, the head and cvar lines [rig] | QA `QA-b4`, `mp-guard-trip` |
| M2 BATTLEMODE guard | the real BATTLEMODE menu: the title screen clicked into the main menu, then BATTLEMODE 2.0 chosen | `mp guard: TRIPPED by online menu screen (poll) (main menu next screen 21)` and `xr: multiplayer guard tripped: the game is shown on the flat cinema screen` at the same 46.437 s, the game running 23 s later [rig, log] | `20261122-135610-qa-battlemode-menu` |
| M2 BATTLEMODE guard | the launcher's preflight on the real game folder (`--dry-run`) | no anti-cheat refusal, with the `installscript.vdf` Denuvo stanza in the folder and Easy Anti-Cheat installed system-wide (no system-wide Denuvo Anti-Cheat on this PC); `AntiCheatTests` passed [rig] | dry run 13:47 |
| M2 Layer scope | the sandbox exe through `run.ps1 -Exe sandbox` with the layer offered and `ETERNALVR_ENABLE_LAYER=1` | `EternalVR.dll` loaded into `DOOMSandBox64vk.exe`, no layer log written, no OpenXR loader: pass-through [rig] | `20261122-135417-sandbox-scope` |
| M2 Forced cvars as data | `tools/check_cvar_writes.py` | 6 files write cvars; 8 cvars on neither list (below) [code] | the branch's tree |

The BATTLEMODE run's own script is a rig script outside the repository (it drives the QA suite's menu path and
waits for the item's pixel, measured from its main-menu shot: BATTLEMODE 2.0 at 210, 290 in the 1280 x 720 frame);
a QA scenario of its own would make it repeatable.

### The cvar-list check (M2, T-092)

`tools/check_cvar_writes.py` finds every place in `src/` the layer writes a cvar: each `cvar_book::write` call,
each call through the engine setter's type, and each call of a wrapper whose parameter is the name. A literal or a
constant name is checked against the two lists; any other expression must be named in `tools/cvar_writes.txt` with
the source of its names (the stereo sets, a data file, a rig knob, a table or the `Held` records of the run-time
holds), and those names are checked too. Its unit tests (`tools/tests/test_check_cvar_writes.py`) plant each kind;
CI runs it with the other source checks. What it does not see: a write through the console text the rig's
`ETERNALVR_DEBUG_COMMANDS` knob runs, and a write that pokes a cvar's memory instead of calling the setter (none is
known).

Its first run found 8 cvars the layer writes that are on neither list. They are the faults the box was written to
catch; they stay as known strays in `tools/cvar_writes.txt` (the check passes with them and prints them on every run)
until each moves onto a list or the write goes, and the box stays open until then:

| Cvar | Written by |
|---|---|
| `hud_reticle_styleOverride` | hand aim's reticle style hold (`runtime_cvars_reticle.cpp`) |
| `r_sharpening` | the launcher's Sharpening (`runtime_cvars.cpp`) and the profile hooks (`profile_cvars.cpp`) |
| `r_skipFlares` | Parallel Eye Rendering's hold (`runtime_cvars_pe.cpp`) |
| `r_useNewDepthDownscale` | Parallel Eye Rendering's hold (`runtime_cvars_pe.cpp`) |
| `swf_platformOverride` | the keyboard prompt platform hold (`runtime_cvars.cpp`) |
| `wallclimb_deadZone_enable` | the wall climb's view hold (`climb_hook.cpp`, `input::kClimbLookCvars`) |
| `wallclimb_takeoverViewAngles` | the wall climb's view hold (`climb_hook.cpp`, `input::kClimbLookCvars`) |
| `weaponWheel_slowTimeScale` | the rest-button weapon wheel's slowdown (`rest_wheel.cpp`) |

### The build point's thread, the pipeline depth and the presenter record (M1, M3)

Item D. The render latch's 10 s line now counts how far each latch's view trails the newest the
camera hook wrote (`vkcore/latch_depth.*`, unit-tested). Five runs on the simulator, e1m2, 40 to 65 s in play
[rig, log]:

| Run | Mode | Latches per 10 s | Behind the newest at the latch | At the present |
|---|---|---|---|---|
| `20261122-140456-depth-stereo-trace` | Route S, not held, every game view traced | 2,302 to 2,490 | 0 | |
| `20261122-140702-depth-stereo-held` | Route S, held | 2,314 to 2,438 | 0 | |
| `20261122-141006-depth-mono-off` | head-tracked mono, not held | 3,780 to 4,127 | 0 | 1.00 frame behind |
| `20261122-141244-depth-mono-held` | head-tracked mono, held | 1,800 to 2,120 | 0 | 1.00 (0.99 once) |

The traced run put the camera hook on 8 different threads: the game frame is a job on the engine's job workers.
Recorded in `engine-facts.md` section 7b; the M1 box is ticked on it. With that depth, the presenter run
(`20261122-141521-presenter-m3`, head-tracked mono, held, GPU, CPU and copy timing) is recorded in `presenter.md`,
"Head-tracked mono": the copies are far inside their budget, but the p99 pose age, 29.9 ms, is over the bound of
22.2 ms, and the runtime's prediction horizon is not logged, so the M3 box stays open as a fail.

## Round 3 (2026-11-22): the 8 strays onto the run-time hold list

Each of the 8 cvars the check found moved, name and value, onto the layer's run-time hold list,
`src/stereo_seq/seq_settings.*` ("The other cvars the layer holds", one accessor each, its condition named beside
it); the feature now reads both from there instead of a literal, and keeps its own condition. No value, time or
condition changed: `tests/stereo_seq/feature_holds_tests.cpp` pins each name and value to the literal it replaced,
`profile_cvars_tests` keeps the reticle's value equal to the UI layer's `kReticleStyleHidden`, and the layer's own
list of held cvars (`cvars: held at run time: ...`) reads byte for byte as before in the runs below. The check now
passes with no known stray, and a `table:` source whose table is gone fails it (unit-tested).

| Cvar, value | Why (first commit) | Was | Now | Condition (unchanged) | Covered by |
|---|---|---|---|---|---|
| `hud_reticle_styleOverride` 0 | the game's crosshair hidden under hand aim (`be238c29`, 2026-10-12) | `ui_layer::kReticleStyleCvar`, `kReticleStyleHidden` | `reticleHoldCvar()` | the UI layer on and the crosshair not in mask mode; written while hand aim or a scoped zoom asks | `crosshair-hold`, `climb-hand`: `-1 -> 0`, PASS |
| `r_sharpening` (the setting's value) | the launcher's Sharpening (`c0c91b55`, 2026-09-30) | literal in `runtime_cvars.cpp` | `sharpeningCvar(strength)` | only when the launcher passes `ETERNALVR_SHARPENING` (0 to 10), compared as a float | `baseline` with `ETERNALVR_SHARPENING=1.5`: `r_sharpening 2.000 -> 1.5`, the profile kept the player's 2, PASS |
| `r_skipFlares` 1 | Parallel Eye Rendering's flares (`6e5b9e20`, 2026-10-07) | literal in `runtime_cvars_pe.cpp` | `parallelEyesFlaresCvar()` | under Parallel Eye Rendering, while its own flares are off | `baseline` with `ETERNALVR_PARALLEL_EYES=1`: listed as before (not written: the per-view flares are on), PASS |
| `r_useNewDepthDownscale` 0 | Parallel Eye Rendering's light binning (`a4833201`, 2026-10-01) | literal in `runtime_cvars_pe.cpp` | `parallelEyesDepthDownscaleCvar()` | under Parallel Eye Rendering | the same run: `1 -> 0`, PASS; its held line identical to the 0.1.102 package QA's |
| `swf_platformOverride` 2 | the prompts name the VR buttons (`bd0b9f79`, 2026-09-29) | literals in `runtime_cvars.cpp` | `keyboardPromptsCvar()` | `input::holdsKeyboardPrompts` (not in gamepad mode, not with `ETERNALVR_BUTTON_PROMPTS=0`) | `baseline`: `-1 -> 2`; `pad-model-screens` (gamepad mode): not written; PASS |
| `wallclimb_takeoverViewAngles` 0, `wallclimb_deadZone_enable` 0 | the jump goes where the head looks (`a52b3e90`, 2026-09-29) | `input::kClimbLookCvars` (`forced_angles.hpp`) | `climbLookCvars()` | `ETERNALVR_CLIMB_LOOK` (on by default), the game's values saved and given back | `climb-hand`, `climb-head`: `1 -> 0` each, PASS |
| `weaponWheel_slowTimeScale` 1 | the thumb-rest wheel without the game's slowdown (`5740c3c6`, 2026-10-08) | `kSlowdownCvar`, `kHeldValue` in `rest_wheel.cpp` | `restWheelSlowdownCvar()` | `ETERNALVR_THUMBREST_SLOWDOWN=0`, while the wheel is open; the game's value written back | `thumbrest-slowdown`: `0.14 -> 1` and back to 0.14, PASS |

Runs (the round 3 build, both presets and all tests passed): QA `QA-r3` (`baseline`, `crosshair-hold`,
`thumbrest-slowdown`, `climb-hand`, `climb-head`, `pad-model-screens`, 6 of 6), `QA-r3-pe` (`baseline` with
Parallel Eye Rendering) and `QA-r3-sharp` (`baseline` with Sharpening 1.5), all passed [rig, log].

The T-092 box still does not tick: it also names aim assist (not forced, on purpose: the injected aim and turn do
not use the stick path that gates it, `docs/VR_CONTROLLERS.md`) and GPU triangle culling off (T-073:
`r_skipGPUTriangleCulling 1` on every vendor), which neither list holds and the layer does not write. Adding the
hold would change behaviour, so it was not done in this round; the frame-rate cap is not forced, by decision.

## Round 4 (2026-11-22): GPU triangle culling off in stereo, aim assist reworded; T-092 ticked

The decisions: implement T-073 in stereo, and reword the aim assist clause to what is documented.

- **GPU triangle culling (T-038, T-073).** Stereo only: the concern is the second eye, and mono renders one view.
  `r_skipGPUTriangleCulling | 1 | stereo` is on the launcher's forced list (`forced-cvars.txt`), with the rig's
  `launch-ht.ps1` in step and the launcher's tests (`LaunchTests`, `RenderSizeMonoTests`, the stereo golden plans)
  asserting it in stereo and not in mono. On the test PC the command line alone did not reach the game: it read
  0 at the first present (runs `cull-cmdline-1`, `cull-cmdline-2`), like the comfort set in mono. So the layer
  also holds it at run time under Route S and Parallel Eye Rendering, from the run-time hold list
  (`stereo_seq::stereoCullingCvar`, in `stereoVrHeldCvars`, not in mono's set; `seq_settings_tests`). With the
  hold every run logged `cvars: r_skipGPUTriangleCulling 0 -> 1 (reads 1); held in VR` and no later change
  (`ETERNALVR_DEBUG_CVARS` `name=?` reads) [rig, log]. `r_gpuTriangleCullingOptions` read 15 throughout (bit 8,
  occlusion, set; the switch above turns the pass off).
- **GPU time, before and after** (one card: RTX 3080 Ti; Route S on the simulator, 1280 x 720 per eye, Cultist
  Base `cp_03_shoot_gate`, the GPU timing's stereo-tick line, five 10 s windows in play per run) [rig, log]:

| Run | `r_skipGPUTriangleCulling` as read | Stereo tick GPU busy, mean (windows) | p99 (windows) |
|---|---|---|---|
| `cull-before-1` | 0 | 6.50 ms (6.47 to 6.54) | 8.03 to 8.40 ms |
| `cull-before-2` | 0 | 5.98 ms (5.97 to 6.01) | 7.56 to 7.77 ms |
| `cull-cmdline-1` (command line only) | 0 | 6.39 ms (6.36 to 6.42) | 8.33 to 8.40 ms |
| `cull-cmdline-2` (command line only) | 0 | 5.97 ms (5.96 to 5.99) | 7.21 to 7.42 ms |
| `cull-held-1` | 1 | 6.33 ms (6.32 to 6.34) | 8.75 to 8.79 ms |
| `cull-held-2` | 1 | 6.45 ms (6.42 to 6.48) | 8.21 to 8.34 ms |

  The two runs before the change differ from each other by 0.5 ms; the held runs fall inside that spread. As the
  help text says, nothing changes on NVIDIA; an AMD card is where it would.
- **Scenarios** with the hold: `baseline` and `crosshair-hold` passed (QA `QA-r4-held`), the profile check
  included (no held value saved); before the hold, with the command line only, the same two passed (QA `QA-r4`).
- **Aim assist** reworded in the box: not forced, because the injected aim and turn do not go through the stick
  path that gates it (`docs/VR_CONTROLLERS.md`).
- **KNOWN-ISSUES:** the player docs do not describe AMD's GPU culling, so no line was added; ARCHITECTURE and
  DECISIONS (T-073) now say where the force-off lives.

The T-092 box is ticked: `check_cvar_writes` passes with no known stray and no exception, and the lists' cvars
reach the game (the held set as listed in every run's log; culling `0 -> 1`).

## What still fails, the next fix jobs

1. **M2 Forced cvars as data:** done in round 4 (ticked).
2. **M1 Game builds recorded:** the Game Pass exe's SHA-256 is in no finding.
3. **M3 Presenter record:** the p99 pose age (29.9 ms) is over its bound of (depth + 1) periods (22.2 ms at
   90 Hz, the depth one frame), with the game held to the headset; and the runtime's prediction horizon is not
   logged (below).
4. **M4.5 CI:** no job has started on GitHub since 2026-11-14 (the billing hold).

Open beside them: whether the layer should hold `com_adaptiveTickMaxHz` (T-047 says the cap is forced off; nothing in the game sets it
below the headset's rate, but a player's own `+com_adaptiveTickMaxHz` would stand, and the `game settings:` line now
shows it). Which cvars the menu's Resolution Scaling Mode writes was settled on 2026-11-23 (`rs_enable` and
`rs_forceResolution`, not `r_enableResolutionScale`; `engine-facts.md` section 7a).
