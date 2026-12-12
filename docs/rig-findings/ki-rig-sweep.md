# Known issues the test PC can settle: a sweep for 0.1.103

docs/release/KNOWN-ISSUES.md is what players read before they report. This page records a pass over every entry
on the test PC (RTX 3080 Ti, OpenXR-Simulator with the scripted controllers, the Steam version, no headset): which
entries the test PC can check at all, the checks run, and how each entry changed. The build is main at `373f6cf2`
(0.1.102 and the merges for 0.1.103: arcade-controls and those before it), the layer from that tree's `windows-msvc` build (the one
the merge QA ran).
The runs are the QA suite's own scenarios (tools/rig/qa), by name where one exists, some with extra settings passed
through `-GameEnv`. Labels: [rig] seen on the test PC, [log] read from a layer log, [code] read from the source,
[inferred] reasoned and not seen. Nothing here was tried in a headset.

An earlier sweep (merged as `39e62a84`, 2026-11-13) added the `pause-first-mission`, `hud-hit` and `fortress-look`
scenarios and rechecked the Fortress stairs and the HUD squares; arcade-controls rechecked the HUD squares again
(`hud-hit-tag`). Those entries are not repeated here.

## 1. Triage

Each entry falls in one of three groups: (a) the test PC can show it now; (b) it needs a headset, a player, other
hardware or another controller family; (c) settled already by rig evidence in this folder or the git log, so it is
rewritten from that evidence without a run. Most player-visible first within each group.

(a) checkable on the test PC:

| Entry | Checked here |
|---|---|
| Menus: the first mission's short pause menu (B and the Menu button do not close it) | yes, section 2.1 |
| Glory kills: Fade out "showed nothing with Fade in walls off before this build" | yes, section 2.3 |
| Launcher: the vignette on the Meathook pull ("probably only ... the moment the hook catches, not checked yet") | yes, section 2.4 |
| Controllers: health and ammo on the wrist show on the floating panel "for a moment" at the start | yes, section 2.2 |
| The DLC: swimming and underwater scenes in both eyes, the Sentinel Hammer | yes, section 2.5 |
| The DLC: a red overlay with light rays shows as a rectangle in the middle of the view | in part, section 2.5: no map or moment is named; the DLC runs here showed nothing like it |
| Image: fog and light shafts differ between the eyes "in a hallway in the second mission" | no: the spot is not named closely enough to find; the entry dates from 2026-09-28 |
| Moments: the Ion Catapult and the escape pod in Mars Core | no (not got going on the test PC before; exploratory) |
| Parallel Eye Rendering: both eyes the same after 31 resolution changes | no run: [code] `vkcore/view_clones.hpp` still turns view 1's clones off at the 32nd change of the targets (the first set counts as one), so the entry stands |
| Menus: the settings' restore defaults still names R | no run: [code] the hint bar's R maps to Y only for the custom weapon wheel's reset (`features/menu/hint_keys.hpp`), so the entry stands (superseded in round 3, section 3.2) |

(b) needs a headset, a player, other hardware or another controller family (left as they are): the HUD panel and
the wrist HUD's feel; room-scale walking; AMD and Intel cards; the untested controller bindings (Reverb G2, WMR,
Vive Cosmos, Vive wands, Pico 4) and the Index fit; a real headset dropping out; the SteamVR dashboard's driver reset
and running out of video memory on 12 GB cards; the Game Pass version's first log-in in a headset; runtimes other than
VDXR and SteamVR; long Virtual Desktop sessions; the headset-asleep cases the simulator cannot show; the AMD window-size
renders; putting the headset on before launching; Alternate eyes, New game frames only and Depth for headset smoothing
in a headset; the two-handed aim, vibration, bHaptics, the weapon wheel's hand, button and thumb-rest pickers, touches as
buttons, gestures and rumble by hand; jumping off climbable walls on other headsets; Use the headset's graphics card;
the Performance overlay's place and size; a Steam invite (a second account).

(c) settled by earlier rig evidence (kept, wording checked against it): Mono's sharpness, RTSS, DLSS on Auto and preset
K on the 3080 Ti, the 8 fps hold, sprite effects in step (`fx-sync`), the effects off in VR (`photo-mode-held-mono`,
`comfort-held-mono`), TAA on moving shapes, the pickup animations, see-through surfaces, DLSS trails, the HUD markers,
the shadow pop (shadow-pop.md), the lit spot (`fortress-look`), wet floors and the screen-space reflections, effects at
the far edge, the HUD squares (`hud-hit-tag`), the checkpoint freeze (`hud-stall`), stereoscopic cutscenes' cost, the
weapon upgrade screen's ghost, the Fortress's outside and canister (fortress-spots.md), the old computer
(arcade-controls.md), rides (`ride-*`), photo mode, the meathook's lock with hand aim (`meathook-hand`), climbing
(`climb-*`), the Revenant, the gamepad's prompts, and the prompt after a cutscene or a load (section 2.6).

## 2. Checks

### 2.1 The first mission's pause menu (Menus)

The entry: in the short pause menu of the very first mission (Load Checkpoint and Exit only), neither B nor the Menu
button closes it; the game does the same with Escape played flat. Its source is docs/VR_MENUS.md's check 7 of
2026-09-26, where that menu came up in `e1m1_intro` after a New Game from a free slot.

- `r1`: `pause-first-mission` (e1m1_intro by `+map`, the intro skipped as by default). The left Menu button opened
  the full pause menu (Resume, Load Checkpoint, Settings, Milestones, Reset Mission, Exit to Main Menu, Exit to
  Desktop) [rig]; B closed it (`menu: controllers' gameplay input back on` 4 s after the press) [log]; the Menu button
  then opened it again (a second `controllers: action pause`), so the scenario's third press tests an open, not a
  close.
- `r2`: the same with the intro played (`-GameEnv ETERNALVR_SKIP_CINEMATICS=0`): the intro ran 155 s on the flat
  screen (`game: cutscene starts (on the flat screen)` to `ends`), the scenario's presses came after it, and the menu
  was the full one again, closed by B [rig].

So the short menu does not come from the map or its intro; it needs the New Game path, which writes a save into a
Game Slot, and the slots stay as they are on the test PC this round. The entry stays, with the full menu's B
behaviour added so a player can tell the two apart. Open: what the short menu is (a New Game before the first
checkpoint, or the first start's welcome popups) and whether Load Checkpoint gets a player out of it.

### 2.2 Health and ammo on the wrist at the start (Controllers and aiming)

The entry: when you start the game they show on the floating panel "for a moment" until the mod has found them.
`r1`'s `hud-front-wrist` (e1m3 `cp_03_shoot_gate`, the wrist HUD with the HUD in front kept) [log]: the map's load
line at 14.4 s, `ui: wrist HUD waits for where the game drew the corner blocks` at 16.5 s, the first corner blocks
measured and `wrist HUD cuts the corner blocks where the game drew them ... 144 frame(s) waited for the first
measurement` at 18.1 s: about a second and a half from the wait's start (the player in the map), about four
seconds from the load line.
The entry now gives that figure. Nothing else changed.

### 2.3 Glory kills on Fade out with Fade in walls off (The big ones)

The entry said Fade out "showed nothing with Fade in walls off before this build": the fix is `df089268` (2026-10-02,
merged with the 0.1.15 review fixes), and the wording had not changed since. `r3`: `glory-fade` (e1m1's barge, hand
aim, `ETERNALVR_GLORY_KILLS=fade`) with `-GameEnv ETERNALVR_HEAD_FADE=0` (the launcher's Fade in walls unticked; the
start-up line reads `head collision on, fade off`) [log]: 5 kills, each `room: fade full 109 to 113 ms after a glory
kill started (shown as a fade)`, and the XR shot in the first kill is black in both eyes [rig]. The scenario passed
every check. The entry now says it fades with Fade in walls off, on which version, and that no headset has tried it.

`r3` ran with the vignette Light and the game motion trace on as well (`ETERNALVR_VIGNETTE=light`,
`ETERNALVR_GAME_MOTION_TRACE=1`, for section 2.4); with it the glory kills' 10 s vignette lines count 111 to 119
game camera frames each, the fade covering them.

### 2.4 The comfort vignette on the Meathook pull (Launcher and settings)

The entry: the pull "probably only brings it up for the moment the hook catches, not while you fly (not checked
yet)". [code] The vignette counts the game's own motion from a forced view (`controllers::forcedView()`) or a held
dash (`vkcore/presenter_frame.cpp`); a launch and a ride have their own pulses (`game_motion.hpp`), and ride.hpp
leaves the Meathook's pull out, as it is off the ground.

`r3`: `meathook-hand` (e1m1's barge, hand aim, two pulls of about 9 m onto a held zombie) with the vignette Light and
the motion trace [log]:

| | Trial 1 | Trial 2 |
|---|---|---|
| hooked (`meat hook: ... hooked barge_ai_fodder_zombie_tier_1_1`) | 88.78 s | 109.80 s |
| forced view at the catch (`forced view starts` to `ends`) | 88.813 to 88.859 s (46 ms) | 109.828 to 110.000 s (172 ms) |
| the flight (`game motion trace`, every 0.25 s) | 19.9 m/s at 88.81, 19.0 at 89.08, 6.4 back the other way (the pull over) at 89.33 | 19.9 at 109.83, 19.0 at 110.09, 6.4 back at 110.34 |
| the 10 s vignette line over it | shown 24 of 900 frames, max level 2 of 8, game camera 9 frames | shown 63 of 900, max level 7 of 8, game camera 20 |

Each 10 s window also holds the scenario's `setviewpos` back to the barge's door a few seconds before the zombie is
brought, a forced view of about 60 ms (about 6 frames) of its own, so the catch itself is about 3 and 14 game camera
frames. The flight (about 0.4 s at about 19 m/s, some 5 m) counts nothing: true as the entry guessed. Its brief pulse
is the forced view's length, which varied (46 and 172 ms) between two otherwise alike pulls.

A real gap against the vignette's design: its header lists the Meathook pull among the game's motions it covers
(`features/comfort/vignette.hpp`), and only the catch is covered. A fix would give the pull a pulse of its own like a
jump pad's (from the hook's `hooked` state until the speed drops or the feet are down; `meathook_watch.cpp` already
sees the `hooked` state). Fixed in the second round, section 2.4.1.

#### 2.4.1 The fix, and the test PC after it

`comfort::HookWatch` (`features/comfort/launch_pulse.hpp`, unit tests in `tests/features/comfort/
launch_pulse_tests.cpp`) sees a pull start in the hook's own reads (`vkcore/meathook_watch.cpp`, every tick of the
hands while the Super Shotgun is held): `hookedAI` naming a demon it did not name the tick before; the first reading,
and the first after a failed one, only set the base. Each start calls `noteMeatHookPull` (`vkcore/game_motion.cpp`),
which with the vignette on starts the launch pulse (`vignette: launch N: the Meat Hook's pull, from the ground` or
`in the air`): in within 0.08 s, full until the player physics has the feet on the ground again (at most
`kMeatHookHoldSeconds`, 3 s: the hook's 25 m at about 19 m/s and the fall), out over 0.6 s, at the player's look. The
hold does not follow `hookedAI` itself: the game lets go of the demon about 0.2 s into the 0.4 s flight (the r3 log:
`hooked none` at 89.00 s, still 19.0 m/s at 89.08). With the vignette off it returns at once: no pulse, no line; the watch
reads only what the log's reads already read, and like them only on the Steam build.

`r5`: the same recipe as `r3` (`meathook-hand`, `-GameEnv ETERNALVR_VIGNETTE=light,ETERNALVR_GAME_MOTION_TRACE=1`)
on this branch's layer [log]:

| | Trial 1 | Trial 2 |
|---|---|---|
| the pulse's start (`vignette: launch N: the Meat Hook's pull, from the ground`) | 92.000 s, the tick of `hooked` | 112.984 s, the tick of `hooked` |
| the flight (`game motion trace`) | 19.7 m/s at 92.03, 19.0 at 92.28, the pull over (5.1 back) at 92.55, `ground 1` at 92.83 | 19.7 at 113.03, 19.0 at 113.30, 5.2 back at 113.55, `ground 1` at 113.81 |
| the hold (`vignette: launch N (the Meat Hook's pull) held X s`) | 0.71 s: on the ground again 0.71 s after it | 0.68 s: on the ground again 0.68 s after it |
| the 10 s vignette lines over it | max level 8 of 8; launch 41 + 77 = 118 frames (the window's edge at 92.45 s) | max level 8 of 8; launch 116 frames |

At the game's 90 frames a second the launch frames are the hold and the 0.6 s fade-out (0.71 + 0.6 s = 118 frames,
0.68 + 0.6 s = 115), so the vignette stood at the look's full from 0.08 s after the catch to the feet on the ground,
then went out: the whole pull, both trials, where `r3` had level 2 and 7 of 8 for the catch's forced view only. The
scenario's own checks (the target follows the hand, the hook connects) all passed as before.

`r6`: `meathook-hand` on the same layer with the vignette off (the default, no `-GameEnv`): both hooks connected
(`hooked barge_ai_fodder_zombie_tier_1_1` twice), no `vignette:` line of the comfort vignette at all (no look, no
launch, no 10 s lines) [log]; PASS.

`r7`: `r5`'s recipe again on the branch's final layer (the watch's reading says whether the hook holds a demon; the
engine's no-demon id stays in `vkcore`): the pulls at 89.49 and 110.99 s, held 0.72 and 0.68 s until on the ground
again, max level 8 of 8, launch 116 and 114 frames; PASS [log].

`r8`: the same once more after the watch was made to reset whenever the Super Shotgun's object changes or goes
(a swap, a load) and to run only with the vignette on: the pulls at 89.55 and 110.52 s, held 0.71 and 0.59 s until
on the ground again, launch 118 and 31 + 76 frames; PASS [log].

What was and was not tried: only the rig's fodder zombies, held where they stood (`ai_freezeMovement 1`). The
motion trace shows the player flying to them (the origin about 9 m along the view in 0.4 s at 19 m/s, the meat
hook's own distance to the zombie closing from 6.8 to 2.7 m meanwhile), which corrects docs/VR_CONTROLLERS.md's earlier note that the
rig's zombies were pulled to the
player. A pull of a demon toward the player, if the game does that for some classes, was not tried: the feet would
not leave the ground, so the pulse would end at its short minimum (0.5 s, the launch pulse's never-lifted rule) with
no flight to cover.

### 2.5 The DLC: swimming, the Sentinel Hammer, the red overlay (The DLC; Controllers and aiming)

- `r4`: `swim` (Atlantica, `e4m1_rig`, hand aim, teleported under water): `controllers: swimming: the view follows
  the head`, then `out of the water`; the XR shot while swimming shows the same scene, blue tint and fog in both eyes,
  with the swimming hands in view [rig]. PASS.
- `r4`: `launch-hammer` (Reclaimed Earth, `e5m2_earth`, the hammer's meter empty at the start, then four charge
  pickups): no slam with the meter empty, four slams each within 0.03 s of the press, standing and after a double
  jump, each vignette pulse held 0.8 s until the feet were down [log]. The XR shot 0.3 s into the first slam: the
  game's own arms raised over the head with the hammer above the view, the arms and the ceiling lit red by its glow,
  both eyes alike, no flat red sheet [rig]; the held item stays the Combat Shotgun all run (no other `held item`
  line) [log]. So the hammer does come out on the test PC from this map's own inventory (hands-rig.md section 16's
  `give weapon/player/hammer` in e5m1 did not); it shows only in the slam, which is the game's own arm animation, as
  the entry already said.
  The Berserk fists were not tried (no way to give them found this round).
- The red overlay: the entry (added 2026-09-27, `7c6261b1`, from an owner headset session) names no map or moment.
  The same day's session showed a flat red rectangle exactly over the HUD quad at low health, the GUI target's
  additive wash (ui-layer.md section 12), filtered off the HUD since; whether the entry is that one is [inferred]
  only, so it stays. On this build `hud-hit-tag` (arcade-controls' by-name run of `373f6cf2`, e5m2's electrical hazard
  down to low health, XR shots every 0.5 to 2 s) shows no red sheet over the view or the HUD [rig], and nor does the
  Hammer's slam above. The entry now says that and asks for the place.

### 2.6 Settled from earlier evidence

- The prompt after a cutscene or a load ("[A] TO DISMISS", Menus): the by-name `pickup-chainsaw` of 2026-11-21's
  merge QA (`18fb191c`) shows the chainsaw's tutorial popup reading `[A] TO DISMISS` in both eyes, and A closing it
  (`menu: the game shows its cursor (a popup over the game)`, then `the cursor is gone`) [rig]. Added to the entry;
  the window-in-front workaround stays for the case it was written for.
- Glory kills' Fade out: section 2.3 (the fix's commit and version from the git log).

## 3. Left

- The first mission's short pause menu (section 2.1): needs a New Game in a free Game Slot; the slots were left as
  they were.
- Fog and light shafts between the eyes "in a hallway in the second mission": needs the spot (the entry dates from an
  owner session of 2026-09-28; stereo-scatter.md's per-eye scattering history came the day before).
- The Ion Catapult and the escape pod in Mars Core; the Berserk
  fists in the hand.
- The Meathook pull's vignette in a headset: how strong the pulse feels on a pull.

## Round 3 (2026-11-23): the entries round 1 left, and the Resolution Scaling menu

The build is main at `642c5a2c` (0.1.103) and this branch on it: the runs name their layer, `0.1.103` for main's
own `windows-msvc` build, `send` for the first fix (X sends R, below) and `final` for the fix with the hold
buttons named and the debug schedule's two new cvars (the layer of this branch's final code). The scenarios are in
`tools/rig/qa/qa-scenarios-sweep.ps1` (by name only); the runs are `a1` to `k1` in this round's evidence folder.
Labels as above, and [static] read from the game's code (build 25216728) without running it.

### 3.1 The first mission's "short pause menu" is the death screen (Menus)

Round 1 could not get the menu from a `+map` start. This round made the New Game: Campaign, Game Slot 3 (its save,
Reclaimed Earth from 2026-10-11, deleted first: slots 1 and 2 hold the saves other scenarios need, and the
suite's cloud restore put slot 3's save back after each run, checked on the files), NEW SLOT, the WELCOME TO DOOM
ETERNAL! popup's OK, Hurt Me Plenty, `pause-new-game` [rig]. An occupied slot's own menu has Continue Game,
Mission Select, Master Levels and Milestones only: no New Game, so a slot must be emptied first.

- `f1` and `g1` (`final`): the New Game loaded `e1m1_intro`; its intro played (held skip, about 25 s on the screen),
  and about 15 s after it the demons there killed the standing player (`game: the player died (death 1)` at
  101.8 and 103.6 s) [log]. The left Menu button 2.4 and 1.6 s later opened a pause menu with Resume, Settings and
  Milestones only; B closed it (`gameplay input back on`), and behind it was the death screen: LOAD CHECKPOINT and
  EXIT low on the left over the grey death view, in both eyes alike [rig]. On it B sent Escape (and the popup's
  keys) and the Menu button sent the pause (`controllers: action pause`), and neither did anything: no `gameplay
  input back on`, the same screen in the shots [rig, log]. LOAD CHECKPOINT clicked with the trigger reloaded the
  checkpoint (`mp guard: map load 'game/sp/e1m1_intro/e1m1_intro'` 0.5 s after the click) [log].

So the entry's "short pause menu of the very first mission (Load Checkpoint, Exit)" is the death screen:
docs/VR_MENUS.md's check 7 of 2026-09-26 saw it in `e1m1_intro` right after a New Game, which is where an idle
player first dies [inferred: the same two items, the same map, the same start]. The flat game takes no Escape there
either. The entry now says what the screen is and that Load Checkpoint with the trigger leaves it.

### 3.2 The settings' restore defaults, and the save slots' delete (Menus)

[static] Every settings tab's update adds RESTORE DEFAULTS to the hint bar on R in slot 2, the pad's X place
(0x1090498 and six more), and the save slots' screens add DELETE the same way (0x10A7EB2, 0x10BE8B1); round 1's
reading (R is sent only for the wheel's reset) was right, and the delete is the same case. Both are hold buttons:
the bar draws the key in a circle that fills while it is held.

- `a1` (`0.1.103`, `settings-restore`): the Game tab's bar read `(R) RESTORE DEFAULTS`; X with the pointer off the
  items sent nothing (no menu line) and nothing changed [rig].
- The fix (`features/menu/hint_keys.hpp`): R in slot 2 counts as a shortcut on a bar button whose text id is
  `#str_code_settings_restore_defaults` or `#str_cmd_delete`, and the left primary (X on Touch) sends it, as the
  wheel's reset does on Y. Since a hold button's key comes through the command bar's hold calls to the game's raw
  key text, not the key token, that text is now the button's name while the bar shows the shortcut
  (`menu::hintHoldShortcut`, `hintKeysHoldText`). Unit tests in `tests/features/menu/hint_keys_tests.cpp`.
- `b1` (`send`): on the save slots X held 2.5 s sent R (`menu: hint bar: R down`, `up` 2.5 s later) and brought up
  "Are you sure you want to delete this save file?" with NO highlighted; B closed it [rig]. The bar still read
  `(R) DELETE`. In the settings a 2.5 s hold restored the Game tab's defaults with no question asked (Tutorials Off
  to On; the suite's profile check saw `g_setting_tutorials2 '0' -> '1'`) [rig, log].
- `c1` (`final`): the bars read `(X) RESTORE DEFAULTS` and `(X) DELETE` (`prompts: the hint bar's hold button names
  R (key 0x13): X`); a 0.3 s tap of X changed nothing on the Game tab, a 2.5 s hold restored it; YES on the
  delete's question emptied the slot (NEW SLOT) [rig, log]. `f1` and `g1` used that path for their New Game, and
  `k1` ran `pause-new-game` and `settings-restore` once more on the final code with the same results (its only
  failed check is the profile field the restore changes, as expected).

The entry now says these two name X and that holding X does them. Not tried with real wands or in a headset (on
wands the left trackpad's click is in X's place).

### 3.3 Parallel Eye Rendering's 31 resolution changes (Image and performance)

`a1`, `pe-resize-limit` (`0.1.103`, Parallel Eye Rendering on, e1m2, `r_useRayTracing` switched every 2 s from 12 s)
[log, rig]: the first set of clones at 11.4 s and one more at 16.1 s (a remake after the start, not counted); the
first switch found ray tracing already on and changed nothing; each of the next 31 switches rebuilt the clones
within 0.1 to 0.2 s (builds 2 to 32, 14.0 to 74.0 s on the schedule), and the 32nd change (76.0 s) logged
`view-clones: 33 builds and the engine's targets still change; clones off, view 0 alone from now on`. The XR shots'
two halves differed by a mean 33.2 grey levels before and by 0.5 after: the same image in both eyes [rig]. A larger
limit was not tried: Parallel Eye Rendering stays experimental, and a player would need 31 such changes in one
session. The entry now gives the exact count.

### 3.4 The Video menu's Resolution Scaling Mode

What each choice writes, and how the layer's own cvars meet it, is in `engine-facts.md` section 7a. In short:
Off writes `rs_enable 0` and `rs_forceResolution 0`, Static `rs_enable 0` and `rs_forceResolution` the scale,
Dynamic `rs_enable 1` (and the drop and raise times from its target) [static]; none writes `r_enableResolutionScale`.
In Stereo the per-eye TAA set writes `rs_enable 1` back to 0 in the same tick (`b1`, `res-scaling`), so Dynamic is
silently off there, while Static holds and lowers the render (`d1`: the eye captures' detail fell from about 19.3
to 11.6 while it was on) [rig, log]. In head-tracked mono nothing of the layer writes either cvar (`b1`,
`res-scaling-mono`) [rig, log]. The layer holds `rs_enable 0` in Stereo on purpose (dynamic resolution resizes the
engine's images by the frame's parity, which the per-eye histories cannot follow), so this is a KNOWN-ISSUES line,
not a fix: Dynamic does nothing in Stereo, Static works, Mono keeps the player's choice.

### 3.5 The time-boxed three

- Fog and light shafts "in a hallway in the second mission": the only source is the owner's headset session of
  2026-09-27 (late), which said the fog was "mostly fixed (none in e1m1, a little in an e1m2 hallway)" and named no
  closer spot. Left as it is.
- The Berserk fists: `g_dumpSpawnedEntities 1` in eight maps (`e1`, `i1`; the list is in the run folder's
  `config-after` copy of the console log) found one Berserk pickup, `pickups_pickup_powerup_berserk_2`, in Hell
  on Earth, dormant; none in Exultia, Cultist Base, Super Gore Nest, Mars Core, Doom Hunter Base, Taras Nabad or
  Nekravol's first part (only spawned layers are listed). `j1`, `berserk-fists`: `teleport` onto it in a `+map`
  start answered `entity not found`, and the held items stayed the shotgun and the plain melee's fists
  (`weapon/player/fists_doom5melee`) [log]. Not reached; the entry stands.
- Mars Core's escape pod: the dump names `slayer_gate_escape_pod_start_relay`. `h1`, `mars-core-pod`: the player
  teleported to the Slayer Gate checkpoint, then `activatetargets` and `trigger` on the relay: no cutscene, ride or
  forced view followed, and the player stood in the gate's airlock [log, rig]. The Ion Catapult's only names found
  are its objective and a launch console's point of interest. Not reached; the entry stands.

### 3.6 Left

- The Berserk fists and Mars Core's pod and Ion Catapult, as before; a save from Hell on Earth past the Berserk, or
  a played route to the pod, would reach them.
- The hold buttons' X in a headset and with real wands; the settings' other tabs' restore (only the Game tab ran).
- Whether Dynamic resolution lowers the scale in Mono under load: the test PC's GPU was far from its target.
