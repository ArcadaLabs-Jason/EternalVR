# EternalVR roadmap

## At a glance

Status as of 2026-11-15 (v0.1.95). The order of the work left is under "Plan from v0.1.49".

| Milestone | What a player sees or plays | Needs a person? | Status |
|---|---|---|---|
| M0 Research and design | Documents only | Answers and decisions | Done |
| M1 Rig bring-up and reconnaissance | Nothing new; the game launched by scripts | About 1 to 2 hours of play for routes, captures and baselines ([owner] items; the M2 path needs none of them) | Done |
| M1.5 Offline stereo spike (parallel with M2 and M3) | Left and right still images of two scenes | [owner] check of the left and right images in a stereo viewer (optional; the disparity criterion is [scripted]) | Done (the census chose sequential stereo, Route S) |
| M2 Skeleton in the game | The flat game; a debug key turns the view without turning the aim | No, if command-line cvars reach the game (a level is loaded by `+map`); otherwise one short [owner] run into a level | Done |
| **M3 First head-tracked view** | **Looking around inside the game in the Quest 3 (mono, gamepad or mouse to play); optional debug stereo peek** | Wears the headset | Done |
| M4 Stereo | The game in 3D in the headset, head position tracked | Wears the headset | Done (per-eye TAA and DLSS, room-scale; the room-scale head check no longer crashes the game, v0.1.88; smoke, sparks and blood in step between the eyes again and particles in the right eye's ray-traced reflections, v0.1.90, not yet seen in a headset) |
| **M5 First playable** | **Playing with motion controllers: aim from the hand, move, turn, punch, seated** | Plays | Done (played in the headset; bindings for eight controller families, `docs/VR_CONTROLLERS.md`); the gloves hold the weapons at the real hand (v0.1.62 to v0.1.67); the sights line up on every gun (v0.1.76); the off arm follows the off-hand controller, fingers included, with Roll wrist and rumble by hand (v0.1.83); a controller angle per hand and two stronger Aim steadiness steps (v0.1.87, not yet seen in a headset); the left glove placed in the same frame as the gun (v0.1.89); in v0.1.88 and v0.1.89, not yet seen in a headset: the index finger follows the trigger on controllers with a touch sensor there, Roll wrist takes the whole over-and-back, one Heavy Cannon sight line with either mod, the Chaingun's Energy Shield in front of the gun, left-handed guns in the left hand from the first raise, a fit of its own for Valve Index controllers, weapons on the turn stick's directions, and two-handed aim as an option |
| M6 VR UI | Menus on a panel with a laser pointer; HUD on the wrist; readable subtitles and messages | Reads the legibility checks | Mostly done: HUD panel, menus with a laser pointer, world GUIs in both eyes (`docs/VR_MENUS.md`), tutorial and HUD prompts that name the controller's buttons (v0.1.12); the wrist and weapon HUDs are options that follow where the game draws health and ammo (v0.1.77), the wrist one tried in the headset with a better one in the works; the weapon wheel straight ahead with the HUD cut around it (v0.1.55), following the game's HUD scale (v0.1.75); the HUD at the game's Large scale in VR (v0.1.77); objective markers on their targets (v0.1.79) and steady as the head turns (v0.1.84), each eye seeing them at their targets' distance (v0.1.87, not yet seen in a headset); the HUD in front, on the wrist and on the weapon as separate switches (v0.1.89, not yet seen in a headset); button names in the wall-climbing tutorial, the weapon wheel screen and the Vive wand Arsenal (v0.1.88); the legibility protocol written (v0.1.57), its headset reading still open; the HUD stays up through a game stall of up to 1 s, such as a checkpoint save (v0.1.93, not yet seen in a headset) |
| M7 Game states and comfort | Glory kills and cutscenes handled; the whole game played through | Plays (seated campaign pass) | In progress: cutscenes on a screen (in 3D by default since v0.1.83), around the player (option) or skipped, comfort effects off, a comfort vignette (option), look-at triggers that test the head, the Cultist Base Revenant piloted, glory kills with four views (follow the camera, the default; steady; fade out; flat screen); climbing that follows the head (v0.1.12); in v0.1.87, not yet seen in a headset: the steady glory kill view holds its place, the flat-screen kill plays in 3D and cutscene subtitles sit in front of the screen; in v0.1.88, not yet seen in a headset: the piloted Revenant's cannons and arms stay where the flat game shows them; pickup animations with a Still view or Camera moves choice (v0.1.92) and pickups under head aim and with a gamepad (v0.1.93), not yet seen in a headset |
| M8 Profiles, bindings, launcher | Per-player profiles and a bindings editor in the launcher | Tries the launcher | In progress: launcher with Play and Advanced tabs, VR settings profiles (Recommended plus the player's changes, marked in the window), each with its own controls, the controls editor, preflight, update alerts with in-place updates, an Export report for bug reports, and a start watchdog that tells a slow start from one that stalls (v0.1.50); the log notes a crash (v0.1.84) or a freeze and carries CPU and GPU timing (v0.1.87); test builds offered from the launcher as an option (v0.1.88); a warning after a session that ran over the card's video memory budget (v0.1.89); an error inside the mod stays inside the mod and the log says what turned off, a stricter multiplayer guard, and the flat game gets its screen images back when VR stops mid-session (v0.1.91, not yet seen in a headset) |
| M9 Performance | DLSS per eye, foveation, 90 Hz | Wears the headset | In progress: DLSS per eye with NVIDIA's newest DLL (310.9.16 since v0.1.87), downloaded on request (experimental), Sharpening, CPU Saver and Alternate eyes; fixed foveated rendering on NVIDIA RTX with the menus and HUD at full rate (experimental, off by default, since v0.1.6), gentler toward the edges (v0.1.82), and on AMD and Intel through the KHR path since v0.1.56 (a contributor's change; a player's RX 6750 XT runs it, Intel Arc not tried yet); frame pacing to the headset (on by default), with New game frames only as an experimental choice (v0.1.87), each new frame shown once when the PC falls below the headset's rate (v0.1.89) and the game drawing 8 frames a second while nobody wears the headset (v0.1.89, not yet seen in a headset); each eye's depth handed to the headset's runtime for its smoothing, an experimental option (v0.1.93, not yet seen in a headset); Parallel Eye Rendering as an opt-in, highly experimental option (v0.1.40) that has not met its own bar yet |
| M10 Beta and release | A public release | Code signing choice; going public | In progress: the repository is public; alpha prereleases v0.1.0 to v0.1.95, v0.1.95 the beta candidate (every beta check passed on the test PC); v0.2.0 is the first beta |
| M4.5 Release track (parallel from M4) | Builds testers can run | Tester recruitment (Flat2VR Discord); a 30-minute headset session; a SteamVR run on the Quest 3 | Done |

The Status column says what has shipped. The boxes in the milestones below are ticked only when a
criterion's own check has been run as written, so a milestone marked Done can still show open boxes;
working through them is the first foundation step of the plan below.

## How to read this file

Milestones are ordered by dependency, not by calendar. Each has explicit DONE WHEN criteria, in up to
three lists:
- **Required for v1:** implements a Must requirement (`SCOPE.md`) or something a later Must depends
  on. The milestone is done only when every one of these passes.
- **v1 if time allows:** implements a Should item (`SCOPE.md`). It may move to v1.x without blocking
  the milestone or the release.
- **Experiments and targets:** rig experiments and stretch measurements that inform later decisions.
  They never block a milestone and are not Should items.

"Rig" means the Windows development PC (RTX 4080), where development runs locally (D-033).
"Headset" means a real HMD session on the owner's Quest 3 (D-027); everything else must work
headset-free (ARCHITECTURE section 14). "Testers" means recruited community testers (T-035), who get
builds from public releases once the owner makes the repository public, and before that as trusted
collaborators (D-030, T-064); an item a tester would verify is never blocked by a missing volunteer,
it becomes a documented known limitation instead (T-076). "Benchmark routes" are the three 60-second
routes defined in M1. "World capture scenes" are the combat arena and outdoor scenes, each captured at
the start checkpoint of the matching benchmark route; the main menu is captured too (the "menu
scene"), for the corpus and UI work only, because menus are mono and have no world view (T-070). The
hub route has no capture scene. "Quest 3 size" is 2496 x 2688 pixels per eye at render scale 1.0, with
the runtime setting that produces it recorded (ARCHITECTURE section 11). "Performance gates" are the
two hard gates of T-075; everything else about frame rate is a target.

**Tags and definitions.** A criterion that needs a human at the controls or in the headset is tagged
[owner]; untagged criteria are [scripted] work the rig scripts run and the tests judge. The "Needs a
person?" column follows the tags. Frame time, gate runs, blockers and clean machines are defined in
T-105; pose age, reprojection, the default settings of gate runs and the M3 missed-frame gate in T-111.

Order (T-068): M1 → M2 → M3 (first head-tracked view) → M4 (stereo) → M5 (first playable) → M6 to
M10. M1.5 runs alongside M2 and M3 and must finish before M4. M4.5, the release track, runs in
parallel from M4 on and gates only builds that carry the in-game layer (T-112); it never blocks M5 to
M9. No build with the in-game layer leaves the rig without passing M4.5.

## Plan from v0.1.49

The order of the work after the alpha releases (D-050). The foundation comes first, and one feature
track runs beside it. This section is the list of record: a change of priority is made here, with its
reason in the commit message.

**The foundation is done when** every area's exit test passes and no known blocker or major fault
remains on the default path, on both the Steam and the Game Pass build. Performance and the hardware
matrix are continuous, time-boxed tracks, not gates.

Foundation, in order:
1. **The documents match the code.** SCOPE, ROADMAP and DECISIONS say what ships (D-047 to D-050,
   T-129 to T-131). Each Required box in the milestones below has been checked against its own evidence
   (2026-10-12): ticked where its check ran as written, reworded where it named a missing file or a
   changed route, cut where a decision dropped it. Exit: no Required criterion names a file that does
   not exist (other than one it asks to be written) or a route that was dropped. Game states are
   handled per feature (T-132) and the stereo oracles run on live captures (T-133).
2. **Multiplayer safety for release** (REQ-16): open question 6 answered by a code check and a signed-in
   campaign mission (done 2026-10-12 on Steam and Game Pass: `docs/rig-findings/online-features.md`); the
   guard checks run in every package QA (done 2026-10-13: the rig QA suite checks the guard in every game scenario
   and has two offline positive controls, `docs/rig-findings/mp-guard.md` section 4b); uninstall checked on a clean
   machine (done 2026-10-16 in Windows Sandbox on the published v0.1.50 zip: nothing of EternalVR left after the
   uninstall steps, `tools/rig/uninstall`; the
   HKCU route's empty leftover keys fixed: `docs/rig-findings/uninstall.md`). Exit: the M10 multiplayer and
   uninstall criteria pass.
3. **Robustness** (M4.5, M8): a 30-minute simulator soak; a startup watchdog that tells "VR never
   appeared" apart from a slow launch (done: v0.1.50, see M8); adapter steering on two-GPU machines
   (built, off by default behind `ETERNALVR_ADAPTER_STEER=1`, checked with a software Vulkan device;
   waiting for a two-GPU headset test:
   `docs/rig-findings/adapter-steer.md`). Exit: those criteria pass.
4. **Playthrough log** (REQ-01, M7): every campaign mission, both DLCs and the Fortress, each logged
   with its build. Exit: the M7 playthrough criterion passes.
5. **Legibility** (REQ-07, M6): the legibility protocol written and passed at default settings. Exit:
   the M6 legibility criterion passes.
6. **Profiles** (REQ-10, M8): a base preset with personal edits, changed-from-preset markers, rename.
   Exit: the M8 profile criterion passes (built and checked by unit tests and a driven launcher window,
   2026-10-13; see M8).
7. **Comfort presets and the first-launch health notice** (REQ-15): during the beta, once the comfort
   options are settled (D-048; 2026-11-13). A profile based on a new preset is written with every setting while older launchers do
   not know the preset, so a downgrade does not read it against Recommended (T-134).
8. **Release hygiene** (REQ-18, REQ-19, M10): the notices audit, a clang-tidy check and the
   code-signing choice (open question 7). Status 2026-11-16: the notices re-checked for the sources from 0.1.75 to
   0.1.97 (`docs/release/notices-audit.md`), clang-tidy at no finding (its baseline empty), `tools/check_scope.py`
   keeps engine internals in their folders (T-236), and the beta ships unsigned (open question 7); clang-tidy has
   a CI job of its own since 2026-11-17 (the M4.5 CI box).

Continuous tracks: performance (the benchmark routes and the REQ-20 gates, M9), the hardware matrix
(testers, T-076), and FSR once enough AMD players need it (D-049).

Side item: opt-in session statistics from the launcher (D-051), after v0.1.50 and the first prototype
of feature step 3. Exit: a first launch shows the dialog with No preselected and sends nothing on No;
on Yes, one summary per session reaches the endpoint and matches what the dialog showed.

Feature track, one step at a time. A new visual path ships off by default until it has been seen in a
headset.
1. **A hands-in-space test rig.** A scripted pose sweep on the rig with OpenXR-Simulator: wrist roll
   from -180° to 180°, wrist flex, elbow reach, both hands and two-handed holds, both eyes captured at
   each pose, with automatic checks for wrist and forearm width, missing or inside-out triangles,
   left-right agreement and, with a weapon, its sights against the aim ray. Exit: one command runs the
   sweep and reports pass or fail per pose; a planted fault (a collapsed wrist) fails it; it runs in
   merge QA for every arms or sights change.
2. **Weapon sights.** The controller's aim ray stays the master. Each weapon's model is
   turned so that its sight line (rear sight to front sight, or the scope's axis) is parallel to the
   ray: the hand stays at the controller and the sights sit a fixed few centimetres above the aim dot,
   the sight's height. Placing the sight line on the ray itself, which draws the gun well below the
   controller, is kept for a comparison in the headset. The sight lines come from the game's zoom poses where they
   exist and from the weapon meshes otherwise, and go into per-weapon rows of
   `data/weapons/viewmodel_offsets.toml`. Exit: on the rig, with the eye on the sight line, the sight
   line stays parallel to the aim ray within 0.25° for every weapon; the owner's headset look on two or
   three weapons. The owner decided after his headset look (2026-10-13): sights are on for everyone with
   no option (T-135). On the rig every weapon meets the 0.25° exit (2026-10-22); the Heavy Cannon has one row for
   every mod, along the front ring and the Precision Bolt's scope (T-206, rig-findings/hands-rig.md, section 23),
   so a mod switch no longer turns the gun. The headset look is still open. Scopes do not
   magnify for now; the owner agreed on 2026-10-16 that they need to eventually, as a scope lens after or at the end of
   the beta (a picture-in-picture scope is a separate feature, T-136).
3. **Arm solve and model.** The arm solve fixed, with unit tests: the wrist's twist measured from the
   bind pose and unwrapped, twist past the forearm's share passed to the upper arm, the wrist's swing
   clamped. The arms model chosen by the layer and set through the game's own model call (tried with
   the game's arms, the base arms mesh and a Slayer skin). A third arms setting, hands only, beside
   shown and hidden. Exit: on the sweep, full wrist roll and elbow range with no collapse or flicker and
   closed geometry from every view, for each model; the owner's headset look before any default changes.
   On the rig (2026-10-24, rig-findings/hands-rig.md sections 19 and 20): the solve's open fixes, hands only
   (Show arms: Shown, Hidden, Hands only) passing its own checks on the game's model and a skin, and the model
   rule (the game's model, the player's cosmetic skin; T-148). The owner's headset look (2026-10-24): the bind
   solve, the free off hand and its fingers passed and are the default with no option (T-160); hands only showed
   its off-hand glove turned about 90 degrees, and now turns it as the shown arm's glove (T-160).
4. **Hand poses.** Fingers posed per weapon grip and from the controllers' touch and grip
   sensors. Exit: on the sweep captures every weapon's grip closes on the gun with no finger through
   it, and an open hand opens. On the rig (2026-10-24, hands-rig section 20): the free off hand's fingers follow
   its controller (open, the game's grip of a handle, index and thumb on their own sensors; the default since T-160); the
   weapon hand keeps the game's grip on each gun, and its index finger follows the trigger: lifted off it, resting
   on it, pulled to the game's grip (T-221; on the rig 2026-10-30, hands-rig section 24), with the trigger's touch
   now bound on every controller that has it (T-222).
5. **Two-handed grips and a virtual stock** (a Should item, M5). The off hand takes a per-weapon support
   point and the gun aims along the line between the hands. Exit: the sweep's two-handed holds pass;
   letting go returns to one-handed aim within one frame; the owner's headset look. On the rig (2026-10-24,
   hands-rig section 27): two-handed aim behind its own Advanced-tab toggle (testing, off; needs the arms
   posed, T-156, T-160), support points for the eight guns held with both hands, the off glove on the game's own grip of the
   fore-end while held, the off grip's binding held back near the gun (T-158). Round 2 (2026-10-30, hands-rig
   section 28): the gun taken anywhere along its front and the off glove where the hand is (the Plasma Rifle's
   support point is out of an arm's reach), the held aim through Aim steadiness, every gun with a row but the
   Unmaykr and a switch and a melee during a hold on the rig; letting go hands control back in the frame (the hold,
   the glove, the grip's binding) and the aim within the 70 ms ease (T-195); still no virtual stock (T-196). The
   owner's headset look is open.

## M0: Research and design (done)

DONE WHEN
- [x] Research notes R01-R15 in `docs/research/`, each with sources and design implications
  (including R12, the content audit, and R15, the dormant VR subsystem)
- [x] Reference library in `reference/` with combined manifest and `tools/fetch_references.sh`
- [x] Plan QA gate closed at commit 23b3fbe: rounds 9 and 10 found no blocker or major defect (D-024,
  D-046); adversarial review continues for code and later phases
- [x] `docs/ARCHITECTURE.md` and this roadmap
- [x] Repository skeleton builds; portable unit tests pass on macOS and Linux CI (and builds on Windows MSVC)

## M1: Rig bring-up and reconnaissance

Items marked *(later)* are needed only by M1.5, M4 or M5 and may finish in parallel with M2 and M3.
The world-scene captures and replays and the pipeline corpus fed only the multiview route and were cut
with it (T-131); the shading-rate feature query moved to M9 with the KHR foveation path (T-130).

Required for v1
- [x] The project builds and its tests pass on the rig with the `windows-msvc` preset; the pre-commit
      checks run there
- [x] Rig scripts (T-108): the suite in `tools/rig/tests/` passes on the rig, including a run killed at
      each contract step and recovered by the next run; `run.ps1` launches the
      game with a per-process environment into a run folder and returns, and refuses while the owner is
      playing, when elevated, or when Steam is not running. Checked 2026-11-22 on the test PC (main at
      `16da85c7`): the suite passed 65 of 65, among them a run killed at each step and recovered by the next,
      a cleanup killed mid-restore, and the refusals when elevated, without Steam and with a game running;
      the same day's game runs all went through `run.ps1` into run folders (`docs/rig-findings/box-run.md`)
- [ ] Session-driven runs (D-041, T-108): the game appears only on the virtual display added for the
      work block and is silent; after the block the display is gone and the settings in both locations
      match their snapshots by SHA-256
- [x] Lab copy made and checked to run, or the fallback recorded (T-108). Fallback recorded 2026-11-22: no lab
      copy is kept. The lab copy was for the Meathook research sessions of M1, which are done; every rig run since,
      the QA suite's included, uses the playable install directly (`run.ps1 -Exe retail`) with the settings
      snapshot and restore of T-108 (`docs/rig-findings/box-run.md`)
- [ ] Game builds recorded: the supported builds in `src/vkcore/game_build.cpp` and
      `launcher/data/known-builds.txt` (Steam build 25216728, Game Pass 1.0.56.0), each exe's SHA-256 in
      the finding that first used it (`docs/rig-findings/engine-facts.md` for the Steam exe); the retail
      and sandbox exes archived under the artifact root (never in the repository); the retail exe's direct
      launch recorded, including any Steam hand-off (`docs/rig-findings/launch.md`). Older retail exes are
      v1.x (T-060)
- [ ] Resolver dry run (REQ-08, T-060): the layer's anchors, RTTI classes and signatures checked offline
      against each supported exe, each resolving to exactly one address, recorded per exe in a new
      `docs/rig-findings/resolver-dryrun.md` (to be written; the Steam exe's so far: `engine-facts.md`
      section 5, `input-aim.md`, `mp-guard.md` section 2)
- [x] The engine's render-view build point located (the camera hook's target for M2), and its render
      entry point with the per-frame state it advances (T-069, open question 27); the build point's
      thread, the engine's pipeline depth, and that it precedes the render-world submit and every
      visibility input are recorded (PLAN 1.17). The build point and the render entry:
      `docs/rig-findings/engine-facts.md` sections 4.2 and 4.3; the per-frame state a render advances:
      `docs/VR_STEREO.md`, "How Route S works". The rest measured 2026-11-22 on the test PC (engine-facts.md
      section 7b): the build point runs as a job on any of the engine's 8 job worker threads, not one OS thread;
      every render latch took the view the camera hook had just written (none of 1,800 to 4,100 latches per 10 s
      behind it, Route S and head-tracked mono), so the build point precedes the latch and the visibility
      inputs after it; and the presented image carries the view one game frame behind the newest: a pipeline
      depth of one frame
- [x] *(later)* Dormant VR subsystem tested and written up in `docs/rig-findings/stereo-reentry.md`
      (sections 3 and 12; summary in `docs/VR_STEREO.md`, "EngineNativeStereo"): no-go on
      `EngineNativeStereo` for build 25216728, since the two-view path renders one view per frame and a
      second view crashes the renderer. (Raw dumps stay under the artifact root, never in the repository.)
- [ ] *(later)* [owner] Flat baselines in two configurations (T-075): 1440p with RT off and DLSS off, and 4K
      with RT off and DLSS Quality. p50/p99 frame time, GPU busy and VRAM, with every setting, the
      display (resolution and refresh rate) and the current HAGS state recorded (T-085)
- [x] The frame-rate cap and dynamic-resolution cvars identified from type info and the cvar list,
      before M2 (T-047). Identified 2026-11-22 (`docs/rig-findings/engine-facts.md` section 7a): the Video
      menu has no frame-rate limit in build 25216728 (its settings strings and every Video setting the profile
      keeps); the engine's cap is `com_adaptiveTickMaxHz` ("max game hz", 1000 by default), read as 1000 at
      session start on the test PC with no frame lock (`com_frameLockHz` 0); dynamic resolution is `rs_enable`
      (`docs/rig-findings/stereo-routes.md`). Which of `rs_enable` and `r_enableResolutionScale` the menu's
      Resolution Scaling Mode writes is not seen on the rig yet
- [x] *(later)* Benchmark routes defined in `docs/rig-findings/bench-routes.md`: combat arena (Cultist
      Base's Slayer Gate from checkpoint `cp_03_shoot_gate`), outdoor (Exultia's start) and hub (the Fortress
      from Game Slot 1's Continue Game), each from a named start, 60 s measured, scripted as the by-name QA
      scenarios `bench-*`; first numbers on the test PC (RTX 3080 Ti, simulator) in `perf-baselines.md`
- [ ] *(later)* [owner] Unit scale and eye height measured; usercmd layout and fire-axis fields located
- [x] *(later)* Collision trace searched for (R10 open question 6); result recorded either way
- [ ] *(later, needed by M4.5)* Runtime-set cvars checked for persistence (T-100, in both settings
      locations, T-099) and listed per cvar, with where its test value landed and `s_volume` included, in a
      new `docs/rig-findings/config-persistence.md` (to be written; first data in `launch.md`, "Settings
      persistence"). How Steam Cloud treats a restored profile is answered by T-115 (`launcher-live.md`,
      open question 8); the settings are restored per T-108
- [ ] Menu-scene capture on the virtual display, before M2 (`RIG_BRINGUP.md` section 4 step 1): the
      game's instance and device parameters, the physical device it picks with both GPUs present, and
      its final eye image with its format and sRGB state recorded (T-080, T-081, T-082, T-111)

## M1.5: Offline stereo spike (T-049, T-070)

On the M1 captures, with no game, presenter or launcher. Runs alongside M2 and M3; must finish before
M4.

Status: done. The census, run on one live scene (e1m2) rather than the two capture scenes, chose
synchronized sequential stereo, Route S, and multiview (Route M) was dropped (T-131). The layer-core,
view-constant and disparity criteria belonged to the multiview route and were cut with it; the census
criterion below is reworded to what the census covered.

Required for v1
- [x] Census in `docs/rig-findings/stereo-spike.md` (T-049, T-105), on one live scene (e1m2) rather than
      the two world capture scenes: the share of distinct modules and of draws that need a semantic patch,
      with counts and denominators, enough to choose the route (T-131). The rest of the census list fed
      only multiview and was dropped with it
- [x] Decision recorded in `DECISIONS.md` (T-131: Route S): multiview goes ahead, or, if the share of distinct SPIR-V
      modules bound by draws in the two world capture scenes that need a semantic patch (anything beyond
      the `gl_Position` rewrite and mechanical array promotion), or the share of those draws, exceeds
      15.0%, synchronized sequential stereo (D-032, D-037, T-066, T-069) is reweighed before M4; counts
      and denominators recorded in `stereo-spike.md` (T-105)

## M2: Skeleton in the game

A minimal layer, resolver and camera hook. Development launches come from the rig scripts; the
launcher arrives in the release track (T-068).

Required for v1
- [x] `run.ps1` starts the game with the layer (per-process environment through
      `VK_ADD_IMPLICIT_LAYER_PATH`, never the registry, T-079; ARCHITECTURE section 15; and
      `XR_RUNTIME_JSON` when needed); the loader version the game loads is recorded. If M1 found that
      runtime-set cvars persist, the saved settings are restored after each run (T-108)
- [x] Layer scope (T-109): the layer is active only in `DOOMEternalx64vk.exe`; every other process,
      including the sandbox exe, gets a pass-through layer. Both `ETERNALVR_*` variables are honoured in
      code. Logs build, GPU, runtime and active layers. Honours kill switches. With Steam closed,
      `run.ps1` refuses to launch; the layer is inert in a non-DOOM Vulkan process with
      `ETERNALVR_ENABLE_LAYER=1`. (Reworded 2026-11-22: the replay tool's clause went with the capture-replay
      harness, T-133.) Checked 2026-11-22 on the test PC (main at `16da85c7`): the guard's stand-in program
      (`mp-guard-standin`) passed: another app's Vulkan instance in a process named like the game passes through,
      and a process under another file name, with `ETERNALVR_ENABLE_LAYER=1`, writes no layer log; the
      `layer_gate` unit tests (the game matched by name, `ETERNALVR_ENABLE_LAYER=1` needed,
      `ETERNALVR_DISABLE_LAYER` wins) and the rig-script suite's refusal without Steam passed; the `baseline`
      run's log names the game build (by its module), the GPU, the OpenXR runtime and the layers the game asked
      for; and the sandbox exe (`DOOMSandBox64vk.exe`, installed with the game here), started through `run.ps1`
      with the layer offered and `ETERNALVR_ENABLE_LAYER=1`, loaded `EternalVR.dll` and got a pass-through
      layer: no layer log, no OpenXR loader (`docs/rig-findings/box-run.md`)
- [ ] Resolver (REQ-08): the layer finds the type-info tables and the cvar system by anchors, and each
      feature logs its hooks with their RVAs, or why it stays off (ARCHITECTURE section 5; there is no
      `evr_selftest`). With one resolver target forced to fail, only the feature that depends on it is
      disabled, and the log names that feature. Every target resolves to exactly one address on each
      supported build (T-060)
- [ ] Camera hook: the point where the engine builds the render view is hooked; `P_c` and `V_c` are
      logged per frame; a debug yaw offset applied through the hook turns the rendered view without
      changing the player's aim, and at a 90° offset no geometry is missing compared with a flat view
      facing that way
- [x] Forced cvars applied from the lists kept as data: the launcher's command line
      (`launcher/data/forced-cvars.txt`) and the layer's run-time holds (`src/stereo_seq/seq_settings.cpp`),
      with a check that code sets no cvar outside them (T-092): bob, kicks, shakes, blur,
      `hands_fovScale 1` (permanent, T-053), `r_hdrDisplay 0` (T-080), the pacing cvars of T-047
      (`r_swapInterval 0`, `rs_enable 0`; the frame-rate cap is not forced: the menu has none and nothing lowers
      the engine's, `com_adaptiveTickMaxHz`, which the session log shows, M1) and GPU triangle culling off in
      stereo (T-073). Aim assist is not forced: the injected aim and turn do not go through the stick path that
      gates it (`docs/VR_CONTROLLERS.md`). (Reworded 2026-11-22: aim assist and the frame-rate cap.) The check
      is `tools/check_cvar_writes.py` (in CI): it finds every cvar write in `src/` and fails on a cvar on
      neither list. Checked 2026-11-22 on the test PC (`docs/rig-findings/box-run.md`, rounds 2 to 4): the 8
      cvars its first run found outside the lists moved onto the run-time hold list, and it passes with no
      known stray and no exception; GPU triangle culling off (`r_skipGPUTriangleCulling 1`) is on the stereo
      command line and, since the game read 0 with the command line alone, held at run time under Route S and
      Parallel Eye Rendering (mono renders one view): `r_skipGPUTriangleCulling 0 -> 1 (reads 1)` and no later
      change in each run; `baseline` and `crosshair-hold` passed with the held set as listed, and the stereo
      tick's GPU time was unchanged within the runs' own spread (RTX 3080 Ti only)
- [x] BATTLEMODE guard (REQ-16, T-109): each signal (the lobby-join and matchmaking entry, the Steam
      join callbacks the game registers, the BATTLEMODE screens, a `game/pvp/*` load) is hooked and named in
      the log; a trip by the development build's test trip (`ETERNALVR_GUARD_TEST_TRIP_MS`, the QA scenario
      `mp-guard-trip`) latches every game-touching feature off within one frame while the game keeps running,
      the headset falling back to the cinema quad (T-114); opening the real BATTLEMODE menu with the layer on
      trips it (one real-signal smoke check). The multiplayer arguments on the command line and an exe that is
      no known build (every detection point missing, so VR refuses to start) are refused, checked with the
      stand-in program (`mp-guard-standin`). The anti-cheat tripwire is the launcher's folder check
      (ARCHITECTURE section 4a; the layer has no module check): it refuses when anti-cheat files are in the
      game folder (tested with stand-in files) and does not trip on the rig's system-wide Denuvo Anti-Cheat
      install or the `installscript.vdf` stanza. Until this passes, layer-on runs are [scripted] runs only.
      (Reworded 2026-11-22: the box asked for a test hook per signal, which the layer does not have; the
      test trip, the stand-in and the real menu are what is checked, `docs/rig-findings/mp-guard.md`.)
      Checked 2026-11-22 on the test PC (the box-run branch; `docs/rig-findings/box-run.md`): every game run's
      log names the guard's hooks (the map load, the Steam lobby and rich presence joins, the invite, the
      BATTLEMODE lobby and game sessions, the menu screen change); `mp-guard-trip` passed (the test trip in
      play, the cinema fallback, the head and cvar lines, the game still running); the real BATTLEMODE menu,
      chosen on the main menu from the title screen, tripped it at once (`TRIPPED by online menu screen (main
      menu next screen 21)` and the cinema fallback in the same millisecond, the game running 23 s later);
      `mp-guard-standin` passed; the launcher's `AntiCheatTests` (stand-in files in a game folder) passed, and
      its preflight on the test PC's real game folder raised no anti-cheat refusal, with the
      `installscript.vdf` Denuvo stanza present and Easy Anti-Cheat installed system-wide (this PC has no
      system-wide Denuvo Anti-Cheat)

## M3: First head-tracked view

The game rendered from the head, in the headset (T-068).

Required for v1
- [ ] [owner] `D3D12Presenter` runs an OpenXR session on the Quest 3 in VDXR and Meta Link
- [ ] Head-tracked mono view: the headset's orientation goes through the camera hook (render yaw = the
      player's yaw plus the head's; pitch and roll from the head); the game's image is submitted as a
      projection layer with the render pose and the game's projection tangents from the logged `P_c`.
      Using the development-build synthetic pose source and view-angle hook (PLAN 3.5), over a 30 s head
      sweep, the logged render yaw minus
      the head yaw equals the player yaw within 0.1°; the player's aim is unchanged by head motion; a
      30° mouse pitch input changes the rendered pitch by less than 0.1° (REQ-03). [owner] In the
      headset a static object stays put while the head turns
- [ ] Frame loop on a dedicated XR worker thread (T-122, which superseded shape 1 in the present hook,
      T-022). Pose snapshots are generation-counted; the render
      side never waits for a snapshot; at most one XR frame open and no more engine frames in GPU flight than the depth measured in M1
      (open question 17);
      no lock held across `xrWaitFrame` (T-023). Session states follow T-039: with `shouldRender` false
      the frame calls continue with zero layers (checked by forcing the runtime's dashboard or a
      proximity-sensor off state)
- [ ] Shared-image ring per T-040: resources and fences created in D3D12 and imported into Vulkan; the
      slots carry colour (depth joins in M4 and UI in M6). Timeout test: the D3D12 side stalled on
      purpose for 5 s leaves DOOM's queue running, with no DEVICE_LOST, and "slot read" values keep
      advancing
- [ ] GPU choice on the two-GPU rig (D-044, T-111): the game runs on the RTX 4080 (per-application
      GPU preference set by the rig scripts and logged), the OpenXR system's LUID matches the game's device,
      and a forced mismatch, and a launch with the runtime or headset down, each give the refusal message
- [x] Game render size set independently of the desktop window (T-031), clamped to the runtime's
      maximum sizes (T-110)
- [ ] [owner] After each of a runtime restart, a session loss (headset sleep and wake; the T-110 state
      machine) and a game resize, the log
      shows a new `XR_SESSION_STATE_FOCUSED` and frames submitted within 10 s, and no dump
- [x] Forced pacing cvars (T-047) logged at session start with their effective values, which match.
      Checked 2026-11-22 on the test PC (the box-run branch, which adds the frame-rate cap to the layer's
      `game settings:` line; the `baseline` QA run): `rs_enable 0, r_swapInterval 0, com_adaptiveTickMaxHz 1000
      (frame-rate cap, not in the menu)` 20.8 s into the session, the values the stereo set asks for and no cap
      below the headset's rate (`docs/rig-findings/engine-facts.md` section 7a)
- [ ] Colour (T-080): on OpenXR-Simulator, a read-back of the submitted swapchain image matches the
      game's final eye image of the same frame within 2/255 per channel on 99% of pixels (no double
      gamma); the validation layer reports no error on the copy and present path, and repeated
      swapchain-wait timeouts give no `XR_ERROR_CALL_ORDER_INVALID` (T-081)
- [ ] No flicker (T-091, T-111): in the layer's frame log over a 5 s stall of the D3D12 side, no frame
      has zero layers while a good image exists
- [x] Recorded in `docs/rig-findings/presenter.md`, with the current HAGS state
      (T-085): Vulkan copy, D3D12 copy, fence waits, pose age (T-111), `xrWaitFrame` blocked time, and the interop
      copies against their 1.0 ms budget (T-040, T-075). p99 pose age as defined by T-111 (our added
      latency) is within (pipeline depth + 1) periods at the runtime's reported refresh rate; the runtime's own
      prediction horizon is logged beside it. Checked 2026-11-22 on the test PC, mono at the default pacing; held
      mono and Stereo on the test PC are over the bound, see `presenter.md` ("Pose age, measured again"; the
      simulator at 90 Hz, its period 11.11 ms, 1280 x 720, HAGS on): head-tracked mono as the launcher starts it
      (not held), p99 pose age to the `xrEndFrame` call 17.0 to 17.9 ms against (1 + 1) periods, 22.2 ms; the
      runtime's horizon (11.11 ms) and the period in the same 10 s `pose:` line; the interop copies 0.035 ms of GPU
      per image, the GPU fence p99 3.3 ms, 6.3 ms a frame in `xrWaitFrame`. The first record (an earlier run,
      29.9 ms) held mono to the headset, which the launcher does only in Stereo, and ended the pose age at
      `xrEndFrame`'s return. Held, the pose age is over the bound (mono p99 25.0 ms; Stereo 26.1 ms, where the test
      PC draws a pair in 15 ms, slower than the period); the cause and two ways to take it back are in
      `presenter.md`

Experiments and targets
- Retired 2026-11-22: the debug stereo peek (T-068), alternate-eye rendering through the camera hook as a
  look ahead before stereo. Synchronized sequential stereo (Route S, T-131) is the stereo path and has shipped
  since M4, so the peek has nothing left to show. (The launcher's Alternate eyes option is a separate player
  option, D-047.)

## M4: Stereo

Status: Route S was chosen (T-131), so the synchronized sequential criteria at the end of the list
replace the multiview criteria, which were cut: shader classification, image promotion, the viewmodel
check, per-eye constants, the live view-constant match (T-050), the patcher, the `C_e` planted faults
and the `EngineNativeStereo` alternative (a no-go, `docs/rig-findings/stereo-reentry.md`). Per-eye TAA and DLSS and room-scale tracking ship in the alpha releases.

Required for v1
- [x] Game states (T-132): gameplay, camera takeover, and menu or loading are each recognised by the
      feature that handles them, which logs the state's entry and exit. Authored rotation is stripped in
      gameplay and camera takeover; menus and loading show on a virtual screen. Checked 2026-11-22 on the
      test PC (main at `16da85c7`, the QA scenarios `pause-first-mission`, `baseline`, `glory-follow`,
      `death-camera`, `cutscene-screen` and `cutscene-around`, all passed): loading screens start and end
      screen runs on the cinema screen, the pause menu comes up on the panel and its going down is logged, a
      glory kill, the death camera and a cutscene in both views log their start and end, and in their camera
      trace the written pitch and roll stay the head's while the game's camera turns
      (`docs/rig-findings/box-run.md`)
- [x] Engine camera replaced, per eye, by the headset's eye pose and that eye's own asymmetric projection
      (Route S, T-131; `docs/VR_STEREO.md`, "Live results", S2)
- [ ] Positional tracking (REQ-03): a logged 10 cm sideways head move moves the rendered eyes 10 cm times
      world size, within 5 mm; [owner] in the headset a static object stays fixed in the world while
      the head moves
- [x] Live capture set (T-133): eye pairs captured by the layer (`ETERNALVR_CAPTURE_EYES`) in two world
      scenes from scripted rig runs, with TAA off, HUD hidden, SSR and RT reflections off; plus a short
      TAA-on sequence per scene with the motion capture (`ETERNALVR_CAPTURE_MOTION`). Taken 2026-11-22 on
      the test PC (main at `16da85c7`, the simulator, 1280 x 720 per eye, the head swaying 20 degrees): the
      combat arena (Cultist Base, `cp_03_shoot_gate`) 62 pairs and the outdoor scene (Exultia's start) 39
      pairs with per-eye TAA off and `r_antialiasing 0`, `g_showHud 0`, `r_SSR 0` and ray tracing off, as
      the layer logged them; then per scene a TAA-on run with 30 and 33 motion captures and 29 and 32 pairs
      (`docs/rig-findings/box-run.md`)
- [ ] Stereo oracles (T-043, on live captures by T-133): the depth-reprojection check passes at the
      session's IPD (99% of unmasked pixels within 4/255; `tools/stereo/eye_diff.py`) and the per-eye
      motion-vector check passes (`tools/stereo/motion_diff.py`); a planted fault (a wrong eye
      transform) drops the score below 95%
- [ ] Culling test (T-038, T-073): in each of the two world scenes of the live capture set (T-133), each
      eye rendered with the
      chosen culling option is compared with a reference render of that eye with Umbra and GPU triangle
      culling off; at most 0.05% of pixels differ by more than 8/255, and no connected region of
      differing pixels is larger than 64 pixels. The chosen option's cost and runtime effect are
      recorded
- [x] Each eye renders at the size the launcher's Resolution setting gives: the runtime's recommended size,
      fitted within 2064 x 2208 pixels per eye under Auto, times the render scale (near-square); the UI
      shows its centred 16:9 band (T-031; `docs/rig-findings/render-size.md` sections 5, 6 and 9)
- [ ] Depth layer (T-057, T-080, T-231): built, off by default (`ETERNALVR_DEPTH_LAYER`, the launcher's "Depth for
      headset smoothing (experimental)"): each Route S eye's depth from `_upscaledOpaqueDepth` through a shared
      buffer into a `D32_FLOAT` depth swapchain, `nearZ` / `farZ` in metres (game units divided by the world size),
      reversed; accepted by OpenXR-Simulator with the read-back's distances sane (`docs/rig-findings/presenter.md`,
      "Depth"). Open: accepted by VDXR and Meta
      Link; [owner] a head-shake test shows no depth-induced warping at world size 0.85 and 1.2, after a
      planted fault (depth scaled by 2) was seen to warp in the same procedure; the depth copy is added
      to the presenter record (`docs/rig-findings/presenter.md`, M3)
- [ ] [owner] Performance gates (T-075, measured as defined by T-105 and T-111: reprojection off, default settings pinned) in the headset at 72 Hz (Quest 3
      at Quest 3 size, RT off, HUD may still be in the eye buffers) on each benchmark route
- [ ] Posture needs no setup (T-029, T-045, T-063, T-106): unit tests feed synthetic pose streams (a
      still desk pose never anchors; worn-head jitter anchors within 2 s). [owner] With Auto, the
      logged posture matches the real posture and eye height lands within 5 cm of 1.657 m times world
      size in 10 of 10 seated and 10 of 10 standing fresh starts; a long-press recenter after standing
      up corrects height; a headset left on a desk for 60 s at launch shows no anchor in the log in 5 of
      5 trials. Seated is tested in every headset session
- [ ] Synchronized sequential stereo, Route S (T-131), in place of the shader-classification,
      image-promotion, viewmodel, per-eye-constants and patcher criteria (all other criteria still
      apply):
  - both eyes come from the same game tick: the tick counter logged per eye matches in every frame of
    each benchmark route
  - no per-frame state advances twice per tick: frame index, command-pool and ring indices, particle and
    GPU-simulation steps and exposure are logged per eye and advance once per tick
  - temporal history (TAA, exposure, previous-frame matrices) is per eye: the motion-vector oracle passes
    per eye on the TAA-on sequences
  - each eye's projection is its own asymmetric frustum, or a symmetric enclosing frustum cropped to
    it: the stereo oracle passes on the 2 world capture scenes
  - the present hook fires once per engine frame with both eyes; any present from the first eye's
    render is suppressed and counted
  - Umbra visibility is per eye or occlusion is off, and the culling test passes

Experiments and targets
- [ ] 72 Hz with p99 frame time within the 13.9 ms period and under 1% missed frames on each benchmark
      route
- [ ] 90 Hz at native Quest 3 size with the same measurement (R11 puts native Quest 3 at the 90 Hz limit
      before DLSS or foveation)

## M4.5: Release track (parallel from M4, T-068)

Everything a build that carries the in-game layer needs before it leaves the rig (T-112). It never
blocks M5 to M9. The early AMD check with an offline shader patcher was cut with the patcher (T-131).

Required for v1
- [ ] Multiplayer safety re-verified on the exact build that leaves the rig (REQ-16, T-109): the guard
      checks of the M2 box as every package QA runs them (the guard armed and never tripped in the campaign
      scenarios, the in-play test trip, the stand-in program's refusals of the multiplayer arguments and of an
      unknown exe; `docs/rig-findings/mp-guard.md` section 4b), the anti-cheat checks with their negative
      test, environment containment, and a hashed listing of the game folder (excluding the two files
      the idTechLauncher rewrites) unchanged by a launcher session, including a DLSS DLL choice (T-094).
      Mandatory before every external build. The real-invite test is not run (D-043). The game folder listing
      also stands for the M10 Uninstall box's game folder clause (moved here 2026-11-12); it ran on the 0.1.95
      beta candidate (2026-11-14: 623 files, none added, removed or changed; `mp-guard.md`, "Beta candidate
      0.1.95"). (Reworded 2026-11-22 from "the injected guard signals of M2", see the M2 box.) Still open: the
      anti-cheat negative test on a build that leaves the rig: no package QA runs it (it passed on the box-run
      branch, 2026-11-22, see the M2 box)
- [ ] Launcher v0 launches the game with the layer via per-process environment and the chosen OpenXR
      runtime (default: the system's active runtime; SteamVR found through the Steam libraries and the
      other discovery paths of T-110, checked on the rig; the refusal names the runtime and how to
      switch), only with Steam already running and logged in, registers the layer manifest under HKCU
      for the launch and removes it afterwards (the launcher's default route is the per-process
      environment, `LaunchPlan.cs`; HKCU registration is the `--register-hkcu` flag of T-113), checks that the runtime and headset are up, and restores
      everything on exit; a hand-off to a Steam relaunch gives a named error, never a silent flat
      launch (T-109). The registration path is tested on a clean machine (T-105) or on the rig (a
      reversible registry value, D-045). Checked 2026-11-12: the launcher e2e with a stand-in game (sections 1, 5, 9
      and 10: the layer by the game's environment only, the system's runtime or the chosen one in `XR_RUNTIME_JSON`, a
      missing chosen runtime refused by name, the headset probe before a stereo launch, everything restored on exit,
      the Steam hand-off reported by name; passed in the merge QA of 2e09f658), `PreflightTests` (Steam running and
      logged in, the runtime refusals' wording), `SteamTests` (the Steam libraries read), `HkcuLayerRegistrationTests`
      (the HKCU route registered and removed with the keys it created, on the real registry under a scratch key) and
      the Windows Sandbox run (`docs/rig-findings/uninstall.md`). Still open: SteamVR found through the Steam
      libraries on a PC that has it, which no record shows yet
- [x] Crash safety (T-093): with the launcher killed mid-session, its next start removes the stale
      registration and completes the pending restore; a stale registration never outlives a launcher
      start. Checked 2026-11-12: the launcher e2e, section 2 (a stand-in game; the launcher killed mid-session, the
      next start waits while the game runs, then restores the forced keys and removes the marker; passed in the
      merge QA of 2e09f658), and `HkcuLayerRegistrationTests` (the HKCU registration a killed launcher left is
      removed by the next start with the keys it created, on the real registry under a scratch key);
      `SessionRunner.Recover` removes a stale registration first at every start (the window, the headless runs and
      the session finisher). The default route writes no registration at all (T-113)
- [ ] Settings and saves (T-036, T-092): the launcher snapshots the game's config files before launch
      and restores the forced keys after exit; killing the game mid-session and reopening the launcher
      restores them; **and** with the game killed and then launched flat from Steam without the
      launcher, the saved profile carries none of the forced values (the save-point defence). The config
      files are found by the discovery rule of ARCHITECTURE section 4, checked on a clean machine or
      recorded as untested (T-105). Save slots are backed up before each VR launch and "Restore saves"
      works. Checked 2026-11-12 without the game: the snapshot and the key restore after a normal exit, after a
      killed launcher and by the session finisher, the save backup and "Restore saves" with and without Steam's
      record (the launcher e2e with a stand-in game, sections 1 to 4c, passed in the merge QA of 2e09f658;
      `RecoveryTests`). The save-point defence as built is the layer's profile hooks (`vkcore/profile_hooks.hpp`,
      `profile_cvars_tests`): every profile save the game makes writes the player's values of the cvars the layer
      holds, so a session killed after a save leaves them too; on the rig after normal quits only
      (2026-10-12, `docs/rig-findings/profile-leak.md`). The run as worded, 2026-11-22 on the test PC (main at
      `16da85c7`): a stereo session on the simulator killed 25 s into play (the game had saved its profile by
      then), the local settings put back by the rig's cleanup, then the game launched flat from Steam with no
      layer and no launcher for 100 s; read with the account's key, the profile after the kill and after the flat
      session differs from the one before only in the 13 fields the game rewrites every run, with no held value
      in it (`docs/rig-findings/box-run.md`). Still open: the discovery rule on a clean machine (a Windows
      Sandbox run, T-105), or the decision to record it as untested
- [ ] Adapter steering (T-111): on a two-GPU machine the game's device is steered to the HMD adapter by
      LUID in `vkEnumeratePhysicalDevices` and `vkEnumeratePhysicalDeviceGroups`; tested on the rig
      with the per-application GPU preference cleared. Built, off by default (`ETERNALVR_ADAPTER_STEER=1`
      turns it on; the launcher's "Use the headset's graphics card", Advanced tab, System group): the list is left alone or moved to the front by the game's own
      pick rule, never cut (unit tests); on a one-GPU PC with a software device added the game's device
      follows the steering, and runs with it off are unchanged; waiting for a two-GPU headset test, then
      the refusal on a forced mismatch (`docs/rig-findings/adapter-steer.md`)
- [x] Launcher preflight v0: Steam running and logged in, elevation, an unwritable data folder (a
      program folder under `Program Files` only warns, T-106), HAGS on (T-021), anti-cheat components
      in the game process or folder (T-109), conflicting layers (Virtual Desktop's OpenXR API layer disabled
      when another runtime is chosen, T-110)
- [x] Coexistence (T-095): one stereo session each with RTSS, OBS game capture and ReShade's Vulkan
      layer installed, each either working or named and disabled by preflight; the known-bad list is
      data. Rig, 0.1.94 on the simulator (`coexist` QA scenario, 2026-11-13): RTSS works (its counter in
      both eyes; a frame limit in it halves the headset's rate, so preflight warns while RTSS's profiles set
      one or cannot be read, since 2026-11-17), OBS game capture works
      and records the desktop window (no warning), ReShade stays out (the launcher's switch and the game's
      own layer blacklist; forced in with `+r_allowBlackListedLayers 1` VR still works and ReShade reaches
      only the desktop window). Not yet in a headset
- [x] "Export report" (T-095): the zip matches its documented manifest, including the HAGS state
      (T-085); a test report shows the user profile path and the Steam account ID redacted, no memory dump
      (v1 crash data is the logged faulting module and offset, exit code and log tail, T-112), and the
      file list and size shown before saving; the GitHub issue
      template asks for it
- [x] User data and updates (T-093): all user data under `%LOCALAPPDATA%\EternalVR\`; install version
      N, create profiles and bindings, extract N+1 over the old folder, and the profiles and bindings
      survive intact; an older settings file is migrated with a backup; a settings file with a higher
      `schema_version` is refused with a message and left unmodified (unit test, T-106); a launcher and
      layer version mismatch is refused with a message. Checked 2026-11-12 by `UserDataTests`: a profile, its
      controls and the shared controls are the same byte for byte after N+1 is extracted over the old folder and
      N+2 installed by the launcher's update, and read back the same (the built-in copies refreshed, the player's
      maps kept); an older `launcher.ini` (schema 1, or none) is kept as `launcher.ini.schema<n>.bak` the first time
      it is saved over (since 2026-11-12); a newer schema is refused with a message, the file unchanged and not
      copied (also in the launcher e2e, section 3); the layer of another version is refused by the `version` check
      (`PreflightTests`, `VersionTests`)
- [ ] CI (REQ-18): the clang-format check stays green; the rig-script suite runs on `windows-latest`
      (T-108); a clang-tidy job over all of `src/` (a Windows preset's compile commands)
      passes with zero warnings under the checks configured in `.clang-tidy`; a check fails on any source
      file over 600 lines and on engine internals outside `src/vkcore`, `src/engine/eternal` and
      `src/game/eternal` (T-236), with game-design data outside `src/game/eternal` a review point; all of it green
      in a run on GitHub. (Reworded 2026-11-18: the box first asked for a clang-cl preset on the changed files, which
      the job as built covers and goes past, and for a script check on game data, which has no form a script can
      tell, T-236.) As built (2026-11-12): CI (`.github/workflows/ci.yml`) runs
      clang-format 18.1.8, the 600-line check and the standard-header includes check (Linux), the portable build and
      tests (Linux, macOS), and on `windows-latest` the MSVC build and tests, the rig-script suite (since
      2026-11-12), the release sources check and the launcher's tests (Linux too). clang-tidy is a gate of every
      merge QA and, since 2026-11-17, a CI job of its own on `windows-latest` (the windows-msvc preset configured,
      LLVM's 23.1.2 archive checked against its SHA256 by `tools/fetch_clang_tidy.py`): `tools/run_clang_tidy.py`
      (all of `src/`, the windows-msvc build's compile
      commands, clang-tidy 23.1.2) fails on any finding not in its baseline (`tools/clang_tidy_baseline.txt`), which
      is empty since 2026-11-16: of the 40 older findings, 31 were fixed in the code without a change in behaviour
      and 9 (bugprone-exception-escape on the implicit moves of structs that hold a `std::map`, whose move
      constructor allocates on MSVC) are kept by a NOLINT with its reason. No CI run passed from 2026-10-03 to 2026-11-12: launcher tests that
      held only on Windows, then the portable build on GCC and Clang (a printf format, members left out of brace
      initialisers, a switch); fixed 2026-11-12. Since 2026-11-16 `tools/check_scope.py` (CI on Linux and macOS, and
      a merge QA gate) fails on engine internals outside `src/vkcore`, `src/engine/eternal` and `src/game/eternal`:
      byte signatures, game addresses, game-memory offsets, hook registers and id Tech type names (T-236; the 12
      lines it found on the 0.1.97 sources moved to `src/engine/eternal`); game-design data has no form a script
      can tell and stays a review point. Still open: a green run on GitHub, where no job has started since
      2026-11-14 (the account's billing hold), so the clang-tidy job has run only as the same steps on the test PC
      (2026-11-17, a clean configure: baseline 0, 0 findings)
- [ ] No stall or deadlock (T-023): in a 30-minute simulator soak and an [owner] 30-minute headset
      session, the frame log shows no `xrEndFrame` gap over 1 s outside loading, and the run ends
      cleanly through `stop.ps1` (the simulator half passed on v0.1.49, 2026-10-13, and again on v0.1.75, 2026-10-22:
      31 minutes in play, the largest XR frame gap 48.6 ms, none over 100 ms, video memory flat, a clean stop; and
      on the 0.1.92 code, 2026-11-11: 31.3 minutes in play, the largest XR frame gap 55.1 ms, none over 100 ms,
      no game present stall over 50 ms in play, XR 89.8 fps on average, video memory +0.55 MB/min with no reading
      over budget, handles and threads flat, no crash dumps; and on the 0.1.97 code with the release hygiene changes
      (the clang-tidy fixes and the moves to `src/engine/eternal`), Release build, 2026-11-16: 31.4 minutes played,
      the largest XR frame gap in play 42.0 ms, none over 100 ms, no game present stall over 50 ms in play, XR
      89.8 fps on average, video memory +0.21 MB/min with no reading over budget, handles 2124 to 2119 and threads
      115 to 115, no crash dumps, stopped cleanly through `stop.ps1`; the headset session is still to come)
- [ ] [owner] SteamVR: the stereo build runs on SteamVR (Quest 3 over Steam Link); a tester on SteamVR with
      Index or on PSVR2 has run it and sent an "Export report", or the gap is recorded for the release
      notes (T-076)
- [ ] Tester channel (D-030, T-064): public releases, or trusted collaborators with `main` protected;
      recruitment started through the owner's Flat2VR Discord, aiming at two AMD testers (one RDNA 2,
      one RDNA 3 or 4)
- [x] No self-hosted GitHub runner is registered (T-060); if one ever is, it is removed or locked against
      fork pull requests before the repository goes public

Experiments and targets
- [ ] HAGS-on behaviour, from testers who run with it on (D-036); never asked of the owner

## M5: Hands, aim and locomotion (first playable)

Status: the controller input, the user-command writer, turning, hand aim with the forced-view yield, the
shot hook, the viewmodel at the grip with the per-weapon offset table, the weapon FOV and the virtual
gamepad are implemented, unit-tested and checked live on the rig with OpenXR-Simulator and scripted input
(`docs/VR_CONTROLLERS.md`, "Live checks"); controllers are on by default. Ticked below only what those
runs showed in full. Shipped since, in the alpha releases: room-scale walking with body follow, on by
default (v0.1.1); vibration from the game's rumble and the layer's own events (v0.1.2); climbable walls
that follow the head (v0.1.12); and a thumb-rest weapon wheel for Touch controllers, off by default (T-118,
v0.1.37), with weapon by direction, its touch handling reworked in v0.1.41 (T-120) and a Weapon directions
dialog in v0.1.43 (T-121).

Required for v1
- [ ] Usercmd injection drives movement, buttons and view-angle deltas: every default-map action
      triggers its game action with the usercmd hook on, and again with it disabled (the XInput
      fallback), recorded in a checklist log
- [ ] Decoupled aim, closed loop (T-055): shots leave the tracked muzzle for every weapon (hitscan and
      projectile), or, with the convergence fallback, land where the hand ray points. With closed-loop
      aim, the angle error between the hand ray and the game's view angles at fire time is under 0.5
      degrees p99 over the swap-protocol run. Injection yields in forced-angle states (sync kills,
      meathook pull). With the Meathook and lock-on, the logged target is the one the hand ray points
      at, in 10 of 10 [owner] trials each
- [x] The game's own arms and weapon placed at the controller's grip by the layer's arm solve (T-054, T-160),
      with per-gun rows in `data/weapons/viewmodel_offsets.toml` (the grip, the sights, the left hand, the
      trigger finger, the support grip); `hands_fovScale` stays 1. Checked by the arm unit tests and the
      `arm-pose` QA scenario. (Reworded 2026-11-22: the status said the table had only its `default` rows;
      the per-gun rows came with the sights step, v0.1.62 to v0.1.76.) Checked 2026-11-22 on the test PC (the
      box-run branch): the arm unit tests passed in both presets, and `arm-pose` passed with the gun and arm
      at the scripted hand in both eyes and `hands_fovScale` held at 1 (`cvars: hands_fovScale 0.000 -> 1`)
- [x] Head-relative and hand-relative locomotion. Smooth and snap turn; a 360° seated turn by stick
      completes in both directions (rig, OpenXR-Simulator: `docs/VR_CONTROLLERS.md` live checks 3 and 4)
- [x] Default control map for Touch and Index, right- and left-handed, loaded from the profile's
      bindings data (REQ-11). Each binding conflict message names both bound actions and both input keys,
      with a unit test per conflict kind (T-106; the compiler side is done, `tests/features/input/binding_compiler_tests.cpp` and `controller_bindings_tests.cpp`)
- [ ] [owner] Accidental-swap protocol, written as part of this milestone in a new
      `docs/test-protocols/weapon-swap.md`: 10 minutes in the combat benchmark arena on the default right-handed Touch map; the
      player presses a marker binding for each intended switch; the layer logs every weapon switch with
      the input that caused it; pass = every logged switch has a marker within 1 s
- [ ] [owner] Seated reach (REQ-05, T-074): in a chair with armrests, with a desk edge 35 cm in front of
      the chest at 75 cm high: 10 of 10 deliberate punches register and no false punch occurs in the
      seated run of the swap protocol; each combat input (equipment, weapon select and the rest) is
      performed 3 of 3 times; the glove stays on the real hand seated as standing (the same viewmodel rows;
      a drawn gun cannot touch the real desk). When
      seated, gesture zones sit at shoulder height and any hands-jump gesture is off by
      default. If a seated punch threshold is needed, it has a unit test (T-106)
- [x] Room-scale head offset (T-062): a 0.8 m lean logs a clamp at 0.60 ±0.01 m; the head moved into a
      wall reaches full fade within 150 ms; shots come from the last valid head position
- [x] Audio listener follows the rendered head position and orientation (R10 section 5), checked with the
      listener watch (`ETERNALVR_TEST_LISTENER=1`): every listener update the engine makes matches the head view
      the layer rendered, with the body still and the head turning. Reworded 2026-11-23: the check first named
      `s_showPaths 1`, which draws no overlay that can be read in this build. Ticked 2026-11-23 on the test PC:
      74,232 of 74,232 updates in 8 runs, Stereo and Mono, 90 degrees of yaw, 20 of pitch, 30 of roll and a 0.3 m
      offset; nothing needed building (`docs/rig-findings/audio-listener.md`). Not tried in a headset yet

v1 if time allows
- [ ] Two-hand support grip (T-195 to T-197; the last step of the arms track, "Plan from v0.1.49"); no virtual
      stock (T-196). (Reworded 2026-11-22.) Built and unit-tested, an option off by default (the launcher's
      "Two-handed aim", `docs/VR_HANDS_HUD.md`); not yet checked by a scenario of its own
- [x] Per-hand haptics from game rumble: the low motor on both hands, the high one on the weapon hand,
      beside the layer's own events (v0.1.2, `src/features/input/haptics_policy.hpp`,
      `docs/rig-findings/haptics.md`; Vibration on the Play tab). Tried on Quest 3 controllers only
- [x] Room-scale body follow through usercmd movement (T-062), once the precision test passes; the head
      offset, lean cap and fade still cover what the body cannot follow. On by default since v0.1.1
      (`src/features/roomscale/body_follow.hpp`, `docs/VR_ROOMSCALE.md`); tried in a headset, but little
      against walls, on stairs or in heavy combat (`docs/release/KNOWN-ISSUES.md`)

Experiments and targets
- [x] Usercmd movement precision (T-062): small scripted steps (2 to 20 cm) injected as movement, and the
      physics-origin displacement measured against the request; recorded in
      `docs/rig-findings/usercmd-precision.md`. Run 2026-11-22 on the test PC with OpenXR-Simulator (main
      at `16da85c7`): 2, 5, 10 and 20 cm steps, forward and to the right, with body follow's deadzone at its
      smallest (1 cm; at the default 4 cm a smaller step does not move the body, by design); every step
      ended within 0.4 cm of the request, with no overshoot over 1 mm and nothing across the step. The 10,
      20 and 40 cm runs at the default deadzone are in `docs/VR_ROOMSCALE.md`, "Live results"

## M6: VR UI

Required for v1
- [ ] idSWF target captured and removed from the eye buffers. Menus on a curved panel with a laser
      pointer that works in every menu screen in the R12 inventory. Done on the rig (T-116,
      `docs/VR_MENUS.md`): the GUI target on its own quad, menus on a flat world-locked panel with a laser
      pointer through the game's own cursor, checked from the title screen through settings, a new game,
      pause and quit, and played in the owner's headset sessions since (the weapon upgrade screen's ghost was seen
      there, KNOWN-ISSUES.md); still open: a curved panel (the next box) and the rest of the R12 inventory checked
      screen by screen
- [ ] HUD split onto a message panel in the lower centre of view (T-077), with the body-locked HUD's look-down
      reveal as an option: neither is built (checked in the code on 2026-11-13; subtitles, notifications and
      pop-ups stay on the head-locked HUD quad). The wrist half is built, with a headset check still to come.
      Built, unit-tested and checked on the rig with OpenXR-Simulator
      (shown at a watch glance, hidden with the hand down or turned away, hidden under the pause menu;
      `docs/VR_HANDS_HUD.md`): the corner blocks on the off hand's wrist, or the ammo block above the gun
      in the weapon hand, the rest on the head-locked quad; both are options (the launcher's "Health and
      ammo"), and the whole head-locked HUD stays the default. Built since: the free off hand is the default
      (T-160), the wrist and weapon blocks follow where the game draws them at any HUD scale (v0.1.77, not yet seen
      in a headset), and the HUD in front, on the wrist and on the weapon are separate switches (v0.1.89, not yet seen
      in a headset). The wrist HUD was tried in the owner's headset: it worked, could come up upside down, and the
      palm side is an odd place to look, so a better one is in the works before it can become a default (the
      HUD in front of you stays the default and the wrist HUD stays off by default for the beta, 2026-11-13); glory
      kills, cutscenes and respawns with the wrist HUD are untested
- [ ] Cylinder layers on runtimes that support them, quad fallback elsewhere
- [x] The UI image joins the presenter's shared-image slots (`src/vkcore/presenter_copy.cpp`), and its
      copy is added to the presenter record (`docs/rig-findings/presenter.md`, M3). Done: the ring slot carries
      the GUI target's copy (`recordUiCopy`, `src/vkcore/presenter_ui.cpp`, called from
      `presenter_copy_record.cpp`); its entry is in `presenter.md` ("The UI image join")
- [x] Screen-projected markers (T-058, T-145): the HUD's objective and POI markers and damage numbers follow
      the head-locked quad, those above or below the 16:9 band clamped to its edge; built and measured on the
      rig with OpenXR-Simulator (docs/rig-findings/hud-markers.md: 6 to 23 degrees off before, under 1 after;
      QA scenario `hud-markers`, passed in the merge QA of 2e09f658, 2026-11-12); the interact prompt is not
      world-projected. Seen in the owner's headset at v0.1.84: the markers on their targets and steady as the head
      turns (KNOWN-ISSUES.md); each eye seeing them at the target's distance (v0.1.87) is not yet seen in a headset
- [ ] [owner] Legibility protocol written in a new `docs/test-protocols/ui-legibility.md` (T-077); each of
      the following passes it at default settings, read by the owner and one tester where available (the
      protocol is written, v0.1.57, and its Part 1 size measurements are in it; its readings in a headset are
      still to come and need a headset):
  - wrist-glance HUD: health, armor and ammo read correctly on 10 of 10 prompted glances during the
    combat benchmark route
  - subtitles: 10 of 10 lines read completely
  - notifications: 5 of 5 read completely
  - pop-ups: 3 of 3 read completely
  - tutorial prompts: 3 of 3 read completely

v1 if time allows
- [x] Rest of tier B: crosshair replaced by a reticle projected at the hit surface: under hand aim the aim dot
      sits where the weapon's ray meets the world, else at a set distance (`src/vkcore/presenter_reticle.cpp`,
      `docs/VR_CONTROLLERS.md`), checked by the layer log's `ui: the aim dot at X m (where the ray meets the
      world)` in a hand-aim run. Ammo on the weapon is built (the weapon HUD, v0.1.77 and v0.1.89, not yet seen
      in a headset). (Reworded 2026-11-22: the check was not named.) Checked 2026-11-22 on the test PC (main at
      `16da85c7`, the `glory-follow` QA run under hand aim): the dot at 0.3 to 6.2 m, where the ray meets the
      world, in every 10 s line (`docs/rig-findings/box-run.md`)

## M7: Game states and comfort

Status: cutscenes play on a flat screen, around the player (an option) or are skipped, the game's camera
shakes, blur and damage washes are off, and a comfort vignette is an option (since 2026-11-17 also for jump
pads and boosters and for rides the game carries the player on; photo mode held off). Look-at triggers (the Doom
Hunter Base ladder and others) test where the head looks (v0.1.4), and piloting the Cultist Base Revenant
works with head or hand aim (v0.1.3, v0.1.5). A whole-game audit found the Revenant to be the only body
swap. Glory kills have four presentations in the launcher (v0.1.6; follow the camera, the default; a
steady view, the rotation stripped; a fade; a flat screen), engaged in real kills since v0.1.15. The steady
view and the flat screen have been tried in a headset, and follow the camera stayed the default (v0.1.15;
DECISIONS open question 5). Climbable walls follow the head, so the jump off a wall goes where the player
looks (v0.1.12, `src/vkcore/climb_hook.cpp`); not yet tried in a headset.

Required for v1
- [ ] Every camera-takeover state in the R12 inventory has a feature that handles it and logs its entry
      and exit (T-132); a state with none is listed in `docs/release/KNOWN-ISSUES.md`. Walked against the code
      on 2026-11-12 (`docs/rig-findings/camera-takeovers.md`, one row per state): 23 handled, by a feature of
      their own or by the general rule (the game camera's pitch and roll never reach the headset), 1 in part
      (row 4, the Hammer's slam) and 3 not handled (jump pads, scripted rides, photo mode). On 2026-11-17 (the
      `game-motion` branch, not yet seen in a headset) the comfort vignette took the jump pads, boosters and the
      slam (a launch pulse; the slam's reading fixed and seen on the rig on 2026-11-20, `launch-hammer`) and
      rides that carry the body (one general rule; the Phobos elevator and the Cultist Base tram on the rig), and
      photo mode is held off (in mono too): 26 handled, 1 in part (row 20: the Doom Hunter Base tram did not carry
      the player on the rig, four other rides not run), all listed in KNOWN-ISSUES. Lines were added for the
      handled states that logged none (pickups with Still view, climbs, deaths, the cinema screen's runs, which
      cover loading screens) and, on 2026-11-18, teleports (row 12: a line of its own whatever the settings); still
      without a line of their own: a camera only head aim's 15 degrees sees. The rig (2026-11-12, the `takeover-qa`
      scenarios) showed the added lines of Still pickups, deaths and the screen's runs, glory kills in all four
      views, a cutscene in both Cutscene views and swimming, each by its scenario, and (2026-11-18, `teleport-fall`)
      the teleport line for debug teleports and the game's way back after a fall, and (2026-11-18, `climb-hand`
      and `climb-head`) the climbs' lines, once the scenarios pressed melee at the wall (the game grabs a
      climbable wall only on a melee press); still awaiting the rig: the
      rows whose recognition is inferred (Seek and Destroy, the Crucible, monkey bars, ledges, scripted first-person
      shots, boss intros, the extra life, videos)
- [x] Glory kills: for each of the four views (follow the camera, steady, fade out, flat screen), 5
      glory kills log the takeover state on entry and exit (T-132), and with the steady view the
      logged render rotation change during the kill equals the head's alone. [owner] Default chosen by
      playtest (follow the camera stayed the default after the v0.1.15 headset tries). Rig, 2026-11-12
      (`glory-follow`, `glory-steady`, `glory-fade`, `glory-screen`; runs tq4, tq5, tq7; simulator, not a
      headset), all under hand aim (the launcher's default): 5 real kills in each view, each with its start and
      end lines, and with steady the view less the head's angles kept within 0.00 degrees through every kill
      (docs/rig-findings/camera-takeovers.md row 1). Under head aim follow and steady passed the same checks
      (`glory-follow-head`, `glory-steady-head`, run tq7), and fade and flat screen too (`glory-fade-head`,
      `glory-screen-head`, 2026-11-18)
- [ ] Cutscenes and videos presented per policy. Third-person cutscenes never move the player's view
      rotation
- [ ] Vignette with event pulses, off by default (D-048); Comfortable, Recommended, Advanced and Intense
      presets once the comfort options are settled (D-048)
- [ ] [owner] Every campaign mission, both DLCs and the Fortress completed start to finish in VR without a
      blocker (as defined above, T-105); each mission logged in a new
      `docs/test-protocols/playthrough-log.md` with build hash, date and issues, with a frame log to
      which the 250 ms gate applies (T-075); the campaign pass is played seated (REQ-05). Master Levels
      and Horde Mode played through, with any remaining issues documented as known issues (T-076). For the beta
      (the owner's decision, 2026-10-13, M10) players' full runs of the base game and both DLCs on the alphas stand
      in for it, as players reported them; no mission is logged yet (`playthrough-log.md` is not written), so the
      per-mission log with its build and frame log, the seated pass, Master Levels and Horde Mode stay for v1

Experiments and targets
- [ ] Missed-frame fade (T-091, T-111): after the starting 45 repeats, the view fades to a static dim
      layer over 300 ms; the values are tuned for comfort

## M8: Profiles, bindings and launcher polish

Status: the launcher has Play, Advanced and "Checks and log" tabs, VR settings profiles (Recommended plus the
player's changes, with Save, Duplicate, Rename and Delete, each with its own controls), a controls editor that
opens on the controllers of the last game, the Steam and Game Pass builds (T-117), and update alerts with
in-place updates from the public releases (v0.1.5, at the owner's request; T-123). `ApplyClass` moved after v1
(T-129).

Required for v1
- [x] Named per-player profiles (REQ-10): base preset plus overrides, changed-from-preset markers, reset
      per setting or all, save/duplicate/rename/delete, last used remembered. Built 2026-10-13: the base
      preset is Recommended, the launcher's defaults (`SettingsPresets`; the comfort presets join it with
      foundation step 7, D-048); a profile file names its preset and holds only the settings that differ from
      it (`ProfileEdits`), so the others follow the preset, in the profile in use too (T-134), and an older
      launcher's full file reads the same and is copied to `profiles\backup` the first time it is saved over;
      each setting that differs has a dot after its name, right-clicking the name resets it, Reset to
      Recommended (Advanced tab) resets all of them; Duplicate and Rename sit beside Save and Delete, and a
      rename moves the profile's file, its controls folder and launcher.ini's `profile` line, finished at the
      next start if the launcher stops half-way or cannot put a failed rename back (`ProfileRename`; the
      profile list is locked until then); launcher.ini keeps the profile in use. Checked by unit tests
      (`ProfileEditsTests`: each of the 65 rows that hold a setting marks only itself, every change survives
      the profile file, older files read the same; `ProfileFollowTests`: a changed default reaches the
      profile in use, hand edits and an older launcher's change are kept; `ProfileRenameTests` and
      `ProfileRenameUnfinishedTests`: a stop or a failure at each step is finished or put back, nothing made
      meanwhile hides the controls; `ProfileRenameJournalTests`: a journal that names no rename locks
      nothing) and by `evr-ui-shots`, which drives the window's strip (`ProfileFlow`:
      reset one setting, save, duplicate, rename). Not yet used by a player
- Moved after v1 (T-129): each setting's `ApplyClass`, live edits and the pending-edits file (T-032,
  T-061, T-106). In v1 settings apply at launch.
- [x] Bindings editor (REQ-11): remap any action per profile; a profile with a conflicting binding
      cannot be saved, and the message names both actions and both inputs (T-106); reset to the default
      map
- [x] Preflight catches: Steam not running, elevation, unsupported build, missing runtime, conflicting
      layers and mods, **HAGS on** (REQ-17, T-021), anti-cheat components. Each has a clear message
      (`launcher/src/EternalVR.Launcher.Core/Preflight/`, shown on the "Checks and log" tab)
- [ ] Game builds (REQ-08, T-094): on a build the layer does not know (a patched or renamed exe, an unknown
      hash), the launcher keeps Launch VR off and names the supported builds (`Preflight.cs`); on a known
      build with a core feature forced unresolved (camera hook, present path, BATTLEMODE guard) VR is
      refused with a message naming the feature. Checked 2026-11-12: the launcher half by `GameBuildsTests` (a
      patched exe is refused with its hash and build 25216728 named and the status line says Launch VR is off; a
      renamed one is refused as missing) and `GamePassTests` (an unknown Game Pass version); the layer refuses VR
      on an exe it does not know, naming the supported builds (the package QA's `mp-guard-standin`, every guard
      point `MISSING`, passed on 2e09f658). On a known build as built: a missing guard point turns VR off with
      the points named (`mp_policy::guardRefusalReason`, `guard_refusal_tests`); without the camera hook the
      game shows on the flat screen and the launcher says VR runs in mono because the camera hook is missing
      (`presenter_seq.cpp`); a present path that cannot start turns VR off with its own reason (the OpenXR
      loader, Direct3D 12, the images for the headset). Still open: a run on the known build with each of the
      three forced unresolved, which needs the game and a test switch the layer does not have yet
- [x] "Untested on this hardware" notice (T-076, T-095): for each untested matrix entry the launcher can
      detect (GPU vendor and generation, OpenXR runtime), the notice appears. Built 2026-11-12
      (`Preflight/UntestedHardware.cs`, a warning on the "Checks and log" tab): a main graphics card that is not
      NVIDIA RTX (AMD by Radeon generation, RDNA to RDNA 4; Intel Arc and other Intel; NVIDIA without RTX), and a
      route other than VDXR or SteamVR with a Quest (Meta Horizon Link, Pimax Play, Varjo Base, any other runtime,
      SteamVR with an Index, a PlayStation VR2 or another headset it can name); one acceptance test per entry and
      none for the tested ones (`UntestedHardwareTests`). Not detectable: a gaze-capable headset, and the headset
      on SteamVR when SteamVR names none the launcher knows
- [ ] Health notice and comfort defaults (T-096, D-048; during the beta, once the comfort options are settled, 2026-11-13): the
      first-launch health notice appears; a new profile starts from Recommended with the vignette off; in the per-frame vignette alpha log, the change per
      frame is at most 0.05 at 90 Hz and there are at most 2 pulse onsets in any 1 s window
- [ ] [owner] Posture override (REQ-06): in one headset session, each launcher option (Auto / Seated /
      Standing, Slayer height / Real height, explicit calibration) changes the posture and height the
      layer reports on its debug overlay as specified in ARCHITECTURE section 6.2. The owner's profile
      defaults to Seated (T-074), and a new profile defaults to Auto
- [x] Startup watchdog tells "VR never appeared" apart from a slow launch, with guidance (v0.1.50,
      `StartupWatchdog.cs`: a slow load is Info at 60 s and a stall a Warning at 300 s, no OpenXR session 30 s
      after the first picture, a session the runtime does not start in 15 s and no headset frame in 15 s each a
      Warning naming one thing to try; checked by 19 tests in every merge QA, one of them a positive control
      that the session's monitor runs the watchdog; in the field, 46 player starts in exported reports walked the
      steps to the headset's first frame with no stall message. The stall messages have not been seen in a player's
      window yet)
- [ ] Tester matrix (T-076): AMD (RDNA 2 and RDNA 3 or 4), Intel with XeSS, SteamVR with Index, and
      PSVR2 each have a tester who has run a current build, or the gap is recorded for the release
      notes; at least one external "Export report" received and readable

v1 if time allows
- [ ] A tester with a gaze-capable headset recruited (needed for eye-tracked foveation in M9)

## M9: Performance features

Status: DLSS runs per eye (experimental). The launcher downloads NVIDIA's newest DLSS DLL on request,
after the player accepts NVIDIA's licence, and loads it from the EternalVR data folder; the route was
checked on the rig (`docs/rig-findings/dlss-dll.md`). CPU Saver, Texture streaming and Alternate eyes help
slower processors. Fixed foveated rendering is released as an experimental Play-tab setting since v0.1.6
(Off by default; Subtle, Balanced, Aggressive, and Maximum since v0.1.15), with the menus and HUD at full
rate since v0.1.11; NVIDIA RTX only, through `VK_NV_shading_rate_image`: Balanced measured +15.8% frame
rate on the rig at 2064 x 2100 per eye, GPU-bound. AMD and Intel need the KHR attachment path, which is
not built. The owner's headset check decides its default. Parallel Eye Rendering (both eyes as two views
of one game frame, their render work at the same time) ships as an opt-in, highly experimental option for
testers, off by default: through `Launch-Parallel-Eye-Test.cmd` in v0.1.38 and v0.1.39, on the Play tab
since v0.1.40; Steam build only, tried on NVIDIA only. It has not met its own bar (Stretch goals): the
known issues list effects that still differ between the eyes, stutter and a higher video memory need, and
on the test PC it draws 9 to 27% more frames with ray tracing off (2026-11-15, `docs/VR_STEREO.md`
"Parallel Eye Rendering"), and none more at 90 Hz with ray tracing on (`docs/release/README-ALPHA.md`).

Required for v1
- [x] Per-eye DLSS 4.x from the game's NGX call, with a 310.x DLL (the game's own 2.3.0 gives DLSS 2,
      T-103) that the launcher downloads on the player's request into the EternalVR data folder and loads
      from there through our NGX interposition during VR sessions only, never written into the game
      folder (T-094, `docs/rig-findings/dlss-dll.md`); NGX's own work passes through our layer untouched
      (T-033). History resets on the R07 event list. The launcher shows the DLL version in use; preset
      forcing. As built (checked 2026-11-12): DLSS per eye with NVIDIA's 310.x DLL (310.9.16 since v0.1.87),
      downloaded on the player's request into the data folder with its size and SHA-256 checked (`DlssDownloads`),
      passed to the layer from there (the launcher e2e, section 8; nothing is copied into the game folder), loaded
      through the NGX interposition in VR sessions only with the preset set at feature creation, K by default (the
      rig check of 2026-09-30, `docs/rig-findings/dlss-dll.md` section 7; the merge QA's DLSS scenarios with 310.9.1);
      the Play tab names the DLSS version that runs. History: the engine's own resets reach both eyes' features
      together, and eye R's after a missed tick (`TaaResetPlanner`, `NgxResetBook`, unit tests). The rest of R07's
      list, measured on the test PC on the OpenXR simulator with DLSS 310.9.16 (`docs/rig-findings/dlss-resets.md`,
      2026-11-23; not yet seen in a headset): a turn of the view over 12 degrees in one game frame (a snap turn, a
      recenter, a head pose found again after a tracking loss, a teleport that sets a new heading) now resets both
      eyes' DLSS history, with a log line naming its cause, a sustained turn at its start only and at most 3 in 90
      game frames (`stereo_seq/view_jump.*`, unit tests; before it the picture stayed 7 to 19 % further from the
      settled one over 8 frames, on the simulator); a move alone (a teleport) needs none, DLSS letting go of the
      history by itself; a head reported as not tracked renders mono and the missed-tick reset covers its end; the
      engine resets both eyes itself when the pause menu closes. NGX's own work (`docs/rig-findings/ngx-passthru.md`,
      2026-12-12, on the simulator): every call NGX made through a function the layer hooks (its barriers, images,
      memory and pipelines, 123,000 to 135,000 in 45 s) reached the next layer once and unchanged and came
      back unchanged, with the game's own DLL and with 310.9.16, through both features' creates, both eyes'
      evaluations and the releases, and the layer made no call of its own inside NGX (`ETERNALVR_TEST_NGX_PASSTHRU`,
      the `ngx-passthru` QA scenarios, which fail on a planted fault). Ticked with the resets and the pass-through
      checked on the OpenXR simulator, not yet in a headset
- [ ] AMD and Intel through OptiScaler (D-031, T-065, T-072; its priority follows the number of AMD and
      Intel players, and v1 may ship the game's native TAA on them, D-049). Not in the beta (2026-11-13): it is
      not built yet and there is no AMD tester, so AMD and Intel GPUs run the game's own TAA in VR, as on every
      alpha; it stays a v1 item. With the user's consent, the launcher
      downloads the pinned OptiScaler release into the EternalVR data folder, verifies its SHA-256
      against the hash pinned in the release's `BUILD-INFO.txt` and refuses a mismatch, and shows its version (T-094). Rig tests on the RTX 4080 with
      OptiScaler's FSR backend forced: it loads from our folder, not as a game-folder proxy; two feature
      instances evaluate per-eye views; and the gate proxy test passes (driver `_nvngx.dll` blocked, our
      gate patch active, the game offers DLSS and its NGX calls reach OptiScaler). An AMD tester's
      Export report shows OptiScaler as the NGX provider, two feature handles and evaluate calls tagged
      per eye (T-105); an Intel tester runs XeSS, or that gap is recorded (T-076). If a rig test fails,
      the fallback is recorded instead: native TAA on AMD in v1, our own NGX shim in v1.1. If the path
      is not built for v1 (D-049), the release notes say that AMD and Intel players get the game's TAA. With the rig
      tests passing and no AMD tester by the release candidate, the OptiScaler path ships marked
      untested (T-105)
- [x] Fixed foveation (VRS) with Off/Subtle/Balanced/Aggressive (and Maximum) on NVIDIA RTX through
      `VK_NV_shading_rate_image` (T-130, `src/vkcore/vrs_nv.cpp`). The KHR path for AMD and Intel and the
      per-session choice between paths (T-037) follow D-049's priority
- [ ] Per-eye lens centring (REQ-14, T-106): `evr_foveation_tests` assert that each eye's foveation
      centre equals an independent head-forward projection into that eye's frustum within 1e-4 NDC, for
      symmetric, asymmetric and canted per-eye FOVs and for the logged
      runtime FOV sets the tests carry (`tests/features/foveation/foveation_region_tests.cpp`, T-128);
      [owner] on the Quest 3 the rate-image debug overlay shows each centre within 1% of the image width of
      that point
- [ ] Fixed foveation default (REQ-14, T-130: NVIDIA RTX only in v1): the owner's headset check decides
      it; if it is on, each NVIDIA headset and runtime in the release matrix starts with
      foveation on at the default preset, confirmed by the log and an overlay screenshot (for tester
      headsets, or the gap recorded, T-076)
- [ ] No ghosting on the weapon under DLSS Quality (T-054): on a capture sequence with fast hand motion
      in the combat route, the motion-vector oracle restricted to viewmodel pixels passes, and a
      planted fault (viewmodel motion vectors zeroed) fails it; [owner] a visual check in the headset
- [ ] [owner] Performance gates (T-075, measured as defined by T-105 and T-111: reprojection off, default settings pinned) at 90 Hz at Quest 3 size, RT off,
      at the default settings: no frame longer than 250 ms outside loading, and p99 frame time within
      two display periods (22.2 ms) on each benchmark route
- [ ] Performance targets measured and recorded (T-075, T-105), separately with DLSS Quality alone and
      with Balanced fixed foveation alone: p99 frame time against the 11.1 ms period and missed frames; Route S's stereo overhead against the mono reference (the multiview
      budgets went with T-131); the interop copies against their budget of 1.0 ms GPU per
      frame at Quest 3 size (T-075); the longest shader-compile hitch after the first run (target 50 ms);
      each record carries the HAGS state (T-085). Measured on the test PC (2026-11-16,
      `docs/rig-findings/perf-targets.md`) at 2048 x 2208 per eye, the simulator's largest (67% of Quest 3's
      pixels), on an RTX 3080 Ti: p99 within the period with Balanced foveation on the hub only (1.0-3.5% of
      the periods missed elsewhere), never with DLSS Quality (preset K gave the GPU nothing back; preset E did,
      27-31%); the GPU overhead over the mono reference 1.14-1.40 times (1.17-1.51 at the auto size; over
      T-075's 30% outdoors), the CPU's 1.5-1.7 times (within twice); the copies 0.3 ms a frame; the longest
      pipeline creation in play 0.4 ms; HAGS on. Still open: the targets at Quest 3 size itself, on the RTX 4080
      and in a headset's runtime

v1 if time allows
- [ ] 120 Hz at Quest 3 size with DLSS Quality, fixed foveation and about 0.85 render scale (R11
      section 5.2), same measurement against the 8.3 ms period
- [ ] Eye-tracked foveation verified by a tester on a gaze-capable headset
- [ ] The KHR foveation path for AMD and Intel (T-130, D-049): built and rig-checked on NVIDIA (T-137,
      `ETERNALVR_TEST_VRS_KHR=1`); still open: a log from an AMD or Intel GPU with the path on and the
      foveation rings seen in a headset there, `vulkaninfo` recorded on such a GPU with the
      fragment-shading-rate features, and which extension `r_VRSEnabled` enables (NV or KHR, T-037)
- [ ] FSR 4 through OptiScaler, verified by a tester with an RDNA 3 or RDNA 4 GPU (T-065)
- [ ] Frame generation, after the feature track (owner, 2026-10-22: performance is already good, and VR
      features matter to more players sooner), or earlier only if a player's hardware makes it urgent. A study of existing solutions' code (OFXR Bridge and its
      DLSS-FG fork, VDXR, Monado, the `XR_FB_space_warp` / `XR_EXT_frame_synthesis` specs) set the order:
      (a) a "submit new frames only" XR pacing setting (launcher Advanced, off by default): today the XR loop
      resubmits the last image each headset frame, which leaves third-party OpenXR frame generators such as
      OFXR Bridge nothing to interpolate; (b) give the runtime the per-eye depth the layer already makes
      (`XR_KHR_composition_layer_depth`, listed by VDXR; the depth layer, T-231, submits it when switched on), then measure the
      runtime's own reprojection and space warp with and without it in the headset; (c) an offline rig spike
      that extrapolates real frame N to frame N+1's pose and time from colour alone (as runtime space warp
      does) and from the game's per-eye motion vectors and depth, scored against the real N+1, so the
      decision on (d) rests on numbers; (d) the layer's own per-eye extrapolation only if (c) shows a clear win
      on moving enemies. No built-in interpolation: in VR it always costs a display period (11 ms at 90 Hz).
      On the test PC (2026-10-22, no headset connected) VDXR (Virtual Desktop Streamer 1.34.22) lists 31
      instance extensions and no frame-synthesis extension, and its code has no such path

## M10: Beta and public release

Status: the repository is public, with alpha prereleases v0.1.0 to v0.1.95 (2026-09-28 to 2026-11-15) and
players reporting through GitHub issues.

**Beta (owner's decision, 2026-10-13):** v0.2.0 is the first beta. It does not wait for every fault to be
fixed: players have finished the base game and both DLCs on the alphas. The beta ships when:
- the profiles step (foundation step 6) is merged;
- weapon sights that line up with the aim are on by default (no option: a gun fires where its sights
  point), and the Heavy Cannon's scope is either working in VR or listed in KNOWN-ISSUES;
- the uninstall check has run on a clean machine (the Windows Sandbox check), and the uninstall criterion
  below is met or reworded;
- the notices audit and a clang-tidy check are done, and the code-signing choice (open question 7) is
  made (an unsigned beta with the SmartScreen steps in INSTALL.md is acceptable). Status 2026-11-09: the notices
  audit is done (`docs/release/notices-audit.md`) and the beta ships unsigned (open question 7); the clang-tidy
  check runs as the merge QA gate (no new finding on any merge), with 40 older findings still in its baseline
  (2026-11-12). Met 2026-11-16: the notices re-checked from 0.1.75 to 0.1.97, and the clang-tidy baseline is empty
  (31 findings fixed, 9 kept by a NOLINT with its reason);
- the legibility protocol (foundation step 5) is written and passed at default settings;
- the playthrough log (foundation step 4) is met by players' full runs of the base game and both DLCs;
- the owner has looked at the beta build in a headset;
- every known fault is fixed or listed in KNOWN-ISSUES.

Comfort presets and the first-launch health notice (foundation step 7) come during the beta, once the
features they cover have settled (2026-11-13: they are not an open question for the beta). A two-GPU
combination without a headset test is listed as untested.

Calls on the beta's open points (2026-11-13):
- Timing: the first beta (v0.2.0) is the alpha build the owner looked at in a headset, re-labelled, and it is
  published after that look if the look found no blocker.
- AMD and Intel GPUs run the game's own TAA in VR for the beta, as on every alpha. OptiScaler (D-031, T-072) is
  not in the beta: it is not built yet (no download, no game-gate patch) and there is no AMD tester. It stays
  a v1 item.
- The HUD in front of you stays the default. The wrist HUD stays off by default: it is experimental and not yet
  approved in a headset.

The launcher checks the public releases (at most once an hour;
the check can be turned off) and installs an update in place when the player agrees, the zip checked
against its published SHA-256 and each file against `SHA256SUMS.txt` (v0.1.5, at the owner's request).
T-123 records this and supersedes T-093's update-check clause; the criterion below follows it.

Required for v1
- [ ] Release matrix passes. Owner on the RTX 4080 with the Quest 3: VDXR and Meta Link. Testers:
      SteamVR with Index, PSVR2, and AMD on VDXR, Meta Link and SteamVR; any combination without a
      volunteer is listed in the release notes as untested (T-076). (An owner check on the Rift S with
      the Meta runtime is optional.)
- [ ] Multiplayer safety re-verified on the release build (REQ-16): BATTLEMODE refusal, fail-closed
      guard and anti-cheat tripwire; DECISIONS open question 6 (campaign online features) answered
      (2026-10-12, Steam and Game Pass on 0.1.49: `docs/rig-findings/online-features.md`; re-run its check on the
      release build). Every package QA checks the guard armed and never tripped in the campaign (2026-10-13 on the
      `eee2bb2` test package: the Steam scenarios and the Game Pass launch), trips it with the test trip in play and
      refuses multiplayer arguments and an unknown exe with a stand-in program (the positive controls: Steam build
      only; `docs/rig-findings/mp-guard.md` section 4b); the anti-cheat tripwire's negative test is not part of it
- [x] `THIRD_PARTY_NOTICES.md` complete (REQ-19, T-095): every adapted file has an origin header and is
      listed, every redistributed library is listed with its full licence text and any required
      NOTICE, and the file is inside the release zip (audited 2026-10-21 at v0.1.75: no adapted source file;
      the one function signature taken from DE Advanced Options now credited with its BSD 2-Clause text;
      safetyhook, Zydis, Zycore, the OpenXR loader with JsonCpp, Vulkan-Headers and the static MSVC runtime
      listed with their licences; `make-release.ps1` refuses an unlisted third-party binary and copies the
      file into the zip, where the v0.1.75 zip has it; re-audited at v0.1.89, done 2026-11-09, docs/release/notices-audit.md;
      re-checked 2026-11-16 for every change from 0.1.75 to 0.1.97: nothing new is redistributed or adapted, and the
      list of Windows DLLs the layer loads was completed)
- [x] Uninstall (T-093): ticked for the clean-machine part only. The criterion as first written also asked for VR
      sessions, the launcher's own uninstall action and the game folder listing against a pre-install snapshot; the
      listing moved to the M4.5 multiplayer-safety box (open), and there is no uninstall action. Reworded 2026-11-12
      to what the clean-machine check (T-105) covers: in
      Windows Sandbox (no Steam, no game), the release zip checked against its SHA-256 and `SHA256SUMS.txt` and
      extracted, the launcher opened and closed, a dry run, an HKCU registration left as a killed session leaves it
      and removed by the next start, then INSTALL.md's three uninstall steps (the launcher has no uninstall action of
      its own; the default route writes no registry value): afterwards no EternalVR file, folder, registry key,
      environment entry, shortcut, task or service differs from the snapshot taken before the install
      (`tools/rig/uninstall/start-sandbox.ps1`, run 2026-10-16 on the published v0.1.50 zip,
      `docs/rig-findings/uninstall.md`). What needs the game stays open under other criteria: the game folder
      listing unchanged by a launcher session (M4.5, multiplayer safety, no record of a run yet) and the flat settings put back
      after VR (M4.5, settings and saves, open for its killed-game run)
- [x] Updates (T-123, which superseded T-093's update-check clause): the check disclosed in the launcher,
      at most once an hour, switchable off; the download and in-place install only when the player
      agrees, checked against the published SHA-256 and `SHA256SUMS.txt` (done since v0.1.5,
      `launcher/src/EternalVR.Launcher.Core/Update/`); the release notes or the zip's
      `BUILD-INFO.txt` list the supported game builds with their exe hashes, and, once the OptiScaler path
      is built (D-049), its pinned version with its hash (T-094). Checked 2026-11-12: `UpdateTests` (at most once an
      hour, off when turned off; a zip that is not a whole checked release refused; the install over the old folder,
      put back on a failure) and `UserDataTests`; INSTALL.md discloses the check; the published v0.1.92 and v0.1.50
      zips' `BUILD-INFO.txt` list the Steam build with its exe's SHA-256 and the Game Pass version
      (`tools/release/verify-release.ps1`). The OptiScaler path is not built (D-049), so it has no line yet
- [x] Windows builds on hosted runners; no self-hosted runner can run fork pull requests (T-060)
- [ ] `SHA256SUMS.txt` published with the release zip and verified against the uploaded files by a CI
      job (T-105); Defender false-positive submissions done; the owner's code
      signing choice (open question 7) applied or filed. 2026-11-12: CI's "Published release" job
      (`tools/release/verify-release.ps1`) checks the newest public release on every run and each release as it is
      published: the zip against its `.sha256` and GitHub's digest, every file in it against `SHA256SUMS.txt`, and
      `BUILD-INFO.txt`'s supported builds; by hand it passed on v0.1.92 and v0.1.50 and failed each of three planted
      faults (a changed file, an unlisted file, a wrong `.sha256`). The signing choice is made and applied: the beta
      ships unsigned, with INSTALL.md's SmartScreen steps (open question 7). Microsoft Defender found nothing in the
      v0.1.92 zip on the test PC (signatures 1.463.267.0); each release's notes link its VirusTotal scan, and on some
      players' PCs Defender's cloud model flags the files (INSTALL.md, "Antivirus"). Still open: the false-positive
      submissions to Microsoft, which no record shows as made
- [ ] README, install guide, controls reference, troubleshooting page and release notes (with known
      limitations, T-076) written. The install guide covers: SmartScreen ("More info", "Run anyway") on
      an unsigned build, the expected Defender verdicts and how to report a false positive, checking the
      download against `SHA256SUMS.txt`, extracting outside `Program Files`, Steam running before
      launch, the health notice, and uninstall (T-095). (Making the repository public is the owner's
      decision, D-030, and not a criterion.) Checked 2026-11-12: README.md, and in the zip README-ALPHA.md,
      INSTALL.md, CONTROLS.md, TROUBLESHOOTING.md and KNOWN-ISSUES.md (with the untested hardware and runtimes),
      each release's notes on GitHub; INSTALL.md covers SmartScreen, Defender's false positives and how to report
      one, checking the zip and every file against the published SHA-256 and `SHA256SUMS.txt` (both since
      2026-11-12), extracting outside `Program Files`, Steam running first and uninstall. Still open: the health
      notice, which waits for the first-launch notice itself (foundation step 7)

## Risks

| Risk | Effect | Mitigation |
|---|---|---|
| The render-view build point is hard to find (PLAN 1.17) | M2, M3 and every stereo source wait | Ordered methods in PLAN 1.17, type info read offline (PLAN 2.4), a two-session timebox then escalation; last resort a mono view rotation in the view uniform buffer |
| No AMD hardware (D-027) | AMD SPIR-V differs from NVIDIA's; late discovery would block release | AMD testers recruited in the release track, with the offline patcher tool (T-035); structural shader matching; OptiScaler tested on the RTX 4080 with its FSR backend forced (T-065); no volunteer means a documented limitation, not a blocked release (T-076) |
| The game's DLSS option cannot be unlocked on AMD (T-072) | No AMD upscaling | Gate patch tested by proxy on the RTX 4080; native TAA on AMD in v1, our own NGX shim in v1.1 |
| Umbra occlusion is single-apex (T-038) | Right-eye-only geometry culled, or a CPU and GPU cost if occlusion is turned off | Options chosen and costed by the M4 culling test; GPU triangle culling off on every vendor (T-073) |
| Collaborators on a personal-account repository get write access (D-030) | Accidental pushes before the repository is public | Trusted people only, `main` protected (T-064) |
| A self-hosted runner on a public repository | Fork pull requests could run code on the rig | No self-hosted runner in v1; if one is added, removed or locked against fork pull requests before going public (T-060) |
| Many shader modules need more than the `gl_Position` patch | Multiview stereo is costly and fragile | M1.5 census and decision (T-049, T-070); synchronized sequential fallback (D-032, T-066) |
| Synchronized sequential double-advances per-frame state on id Tech 7 (D-037) | The fallback does not work | M1 recon of the render entry point (T-069); the sequential criteria in M4 |
| OptiScaler cannot load from our folder or cannot run per eye | No AMD upscaling | Native TAA on AMD in v1; our own NGX shim in v1.1 (D-031, T-065) |
| No Index, PSVR2 or gaze-capable headset (D-027) | SteamVR/Index, PSVR2 and eye-tracked foveation cannot be checked in-house | Testers, or documented as untested (T-076); eye-tracked foveation is "v1 if time allows" |
| One rig, also used for play | Development blocked while someone plays | The "not while playing" check and scripted runs on a virtual display with the game muted (D-041, T-108); capture replay and the pipeline corpus run without the game |
| A development tool damages files outside the project (D-034, D-045) | Loss of user data on the rig | `C:` data is never deleted or damaged; work happens on the development drive; settings and saves are backed up before they are overwritten (D-045, T-108) |
| RenderDoc crashed on DOOM Eternal in the past (R09 section 3.5) | M1 recon captures may fail | Nsight Graphics (R09 section 3.7); our own capture layer (R02 section 10 item 10); GFXReconstruct |
| `r_VRSEnabled` may enable NVIDIA's shading-rate image, which excludes the KHR path (R08 section 6.2) | Foveation paths conflict | One path per session (T-037); NVIDIA's path only in v1 (T-130) |
| NGX ignores a layer view, or its calls re-enter our layer | Per-eye DLSS needs copies or a guard | Per-eye copy fallback; thread-local pass-through (T-033) |
| Game update moves code | Features fail | Resolver by name, per-feature failure, resolver check script on the current exes (T-060); update procedure in `RIG_BRINGUP.md` section 9 |
| Runtime-set cvars persist into the saved config | Flat play changed after a VR session, and synced by Steam Cloud | The adapter writes the player's own values at the profile-save point (T-092); the launcher's snapshot and restore as the backstop (T-036); on the rig, the verified whole-file restore of T-108 |
| Our environment reaches Steam or another game | Our layer active in a game with anti-cheat | Steam must be running before any launch; the layer is pass-through outside `DOOMEternalx64vk.exe` and checks its variables in code (T-109) |
| A killed run leaves the rig changed | Settings, display layout or game sound left wrong | The marker-first, verified-restore contract of T-108, run at every `run.ps1` and at session end |
| The game writes the owner's cloud save slots during runs | Lost progress, synced by Steam Cloud | Checksummed snapshot of `782330\remote\` before gameplay runs, one reserved development slot, restore when needed (D-042, T-108) |

## Stretch goals

- DLSS 5 backend (stereo-consistency test first)
- Foveated upscaling (DLSS sub-rectangle)
- PSVR2 adaptive triggers, Index finger curl (bHaptics vest and sleeves shipped as an experimental option in
  v0.1.5, `docs/BHAPTICS.md`)
- Parallel eye rendering out of its testing state. It ships as an opt-in, highly experimental Play-tab
  option, off by default (v0.1.40, M9), but its picture does not match the standard renderer yet and it
  has not cleared its speed bar
- Tier C per-widget HUD placement
- Small in-headset quick menu for live tunables
- id Tech 8 (DOOM: The Dark Ages) adapter reusing the core
- Modded play: support `doomSandBox\DOOMSandBox64vk.exe` so VR stacks with idStudio mods. Needs every
  hook signature and cross-check re-verified on that build, the multiplayer guard live-tested there (the
  sandbox exe carries the retail lobby, invite and PvP code, T-109), and the official mod-support terms
  checked. After v1
- VR in BATTLEMODE (far future). Gated on research into how BATTLEMODE treats modified clients
  today (ban risk), fairness of tracked aim against flat players, player population, and a VR design for
  the third-person demon side. Owner go/no-go required; v1 refuses BATTLEMODE (ARCHITECTURE 4a)
