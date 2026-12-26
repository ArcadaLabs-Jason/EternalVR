# Glory kill streaks in a box (The Ancient Gods part 1)

Two players reported it from a headset: after a glory kill in UAC Atlantica (`e4m1_rig`, The Ancient Gods part
1's first map), red-orange radial streaks showed over part of the view, cut off by a hard straight edge, as if in a
box. The cause is the game's screen particles: effects the game places as models a hand's breadth in front of the
player's eye, sized for the flat screen. They cannot be drawn right for each eye, so since 0.1.105 ALL screen
particles are hidden in every head-tracked view (section 4), not only the glory kill streaks: also the damage
feedback the game draws this way (the DLC's electrical damage, measured: section 5) and any powerup or
Berserk-style effect drawn as a screen particle (not looked at: section 6). Code: `src/vkcore/screen_particle_hooks.cpp`,
`src/features/comfort/screen_particles.cpp` (the setting, unit-tested in
`tests/features/comfort/screen_particles_tests.cpp`). QA: `gk-streaks` and its companions
(`tools/rig/qa/qa-scenarios-gkstreaks.ps1`).

Evidence labels: [rig] seen on the test PC (OpenXR simulator, Route S stereo, 1280x720 eyes, TAA, foveation on),
[log] the layer's log, [static] the game's disassembly (Steam build 25216728, PE timestamp 0x6A7B9B8C), [code] this
repo, [inferred] a reading of the others.

## 1. Where it shows

UAC Atlantica's starting platform, with the launcher's defaults (Stereo, TAA, hand aim, glory kills `follow`,
foveation on), god mode, the platform's first encounter started from the debug schedule and its scientist zombies
brought in front of the player and glory-killed (`syncmelee`) [rig]:

- From the kill's start to about 2 s after its end, red-orange streaks radiate across a rectangle in each eye. With
  the hand aimed 25 degrees down (the rest pose of the glory scenarios) the rectangle filled the lower part of each
  eye with a hard horizontal top edge (row 290 of 720 in eye L) and the streaks sat towards the outer side (eye L
  bottom left, eye R right). With the hand level the rectangle moved up (top about row 160, bottom about 605);
  with the hand turned 30 degrees right it moved right, showing a clear vertical edge, the edge players saw.
  Under head aim it was centred on the view and still smaller than the eye (about 52 degrees each side).
- The same in Mono (one view for both eyes), with the hands' model FOV hold off
  (`ETERNALVR_STEREO_INHIBIT_MODEL_FOV=0`), with the per-eye effect sync off (`ETERNALVR_STEREO_FX_SYNC=0`), with
  foveation off and with the game's GPU particles off (`r_skipGPUParticles 1`): none of those is the cause.
- In `gk-streaks`' XR shots (section 4) the fullest cell of the upper four rows of a 16 x 9 grid held 55%
  red-orange pixels at the kill's start with the layer before this change and 49% with the game's particles kept
  on the change (`ETERNALVR_SCREEN_PARTICLES=game`), against 1% before the kill.
- e1m1's barge (the base game), the same kills: no streaks and no screen particle in the kill, also with the full
  inventory (`give all`) [rig, log; section 5]. Only The Ancient Gods' kills were reported, and only they showed it
  here.
- Mono (`gk-streaks-mono`) after the change: no streaks, every update hidden [rig].

The flat game was not captured on the test PC (the cinema mode run gave no glory kill to its scripted input).

## 2. What the streaks are

The player view's screen particle update, RVA 0x1484D60 [static]. It is called with the idPlayerView in rcx, from
the player view's per-frame update right after its view effects (call at RVA 0x145551E, after RVA 0x1481D30), and
from RVA 0x13DCAA0 and 0x13DCAE4. It:

- reads the player view's own renderView (at idPlayerView + 0x90): its FOV (+0xB8, +0xBC), its origin (+0x124)
  and its axis (+0x130), the game's own view before any VR change;
- takes `pm_screenParticleOffset` ("forward offset when placing screen particles", default 0.09525 m; the cvar at
  RVA 0x468EB60, read nowhere else) and computes two scales, tan(fov / 2) over tan of the effect's reference FOV,
  kept at idPlayerView + 0x170 / 0x174;
- walks 16 slots from idPlayerView + 0xA48 (0x30 bytes each: the render world, the entity's handle, a fade
  start, start and end times, a live byte); for each live one it gets the render entity from the render world
  and writes its origin (the view's origin plus the forward axis times the offset), its axis (the view's), and
  the two scales (+0x668, +0x66C), then updates the entity (RVA 0x18DBF20); near its end it writes the fade
  (+0x480) and updates it again, and at the end clears the slot. A particle whose view leaves it out is hidden
  instead (RVA 0x18DE920: the entity's hidden bit, +0xB0 bit 0, which the update clears, and its render bins).

So a screen particle is a world-space model 9.5 cm in front of the game's eye, turned with the game's view and
scaled to the game's flat frustum. The strings name the effect family (`FX_SCREEN_*` actions,
`screenParticleParms`, `allowScreenParticleFailure`); the DLC's screen damage effects
(`fx/player/screen_damage`: `screen_effects/electric_damage`, `berserk_slash_1p`) are of the same kind
(docs/rig-findings/ui-layer.md section 13) [static].

Proof that the streaks are these models [rig, log]:

- `ETERNALVR_DEBUG_CVARS=pm_screenParticleOffset=?` logged 0.09525. At 0.02 m the box was unchanged (still the
  full flat frustum); at 2 m it became a small box about 2 degrees apart between the eyes, as a model 2 m away is
  (1.83 degrees for the simulator's 64 mm eyes).
- With the hide below, no streaks, and the summary counts the updates it replaced: 115 in the kill (116 drawn
  with `ETERNALVR_SCREEN_PARTICLES=game`) [log, section 4].

Why it boxes in a headset [inferred from the above, rig]:

- The model spans the flat screen's frustum (90 x 58.7 degrees), the eye's is 94 x 98 (asymmetric). Its edge is
  inside the eye: the box.
- It turns with the game's view. Under hand aim that is the weapon hand's aim, not the head: the box follows the
  hand (it moved with the hand's pitch and yaw on the rig), and in a glory kill the kill's camera.
- At 9.5 cm the eyes, 64 mm apart, see it about 37 degrees apart (18.6 each side of centre): no depth they can
  join, so each eye sees its own copy at a different place (eye L's streaks left, eye R's right).

## 3. Why not per eye

Each eye would need the model in front of that eye, sized to its own asymmetric frustum, turned with the head. The
game places one model per particle per game frame, between the two eyes' renders; a second placement for eye R
would mean writing the render entity between eyes (the per-eye fixes do that only for state the renderer reads
from the view). Even then a model 9.5 cm from each eye is a screen-locked overlay, which the comfort policy
already removes for every other screen-space effect with no depth (the damage tint and blur, the view effects'
overlays, the underwater warp, the radial blur; VR_STEREO.md, the comfort set). Moving it further away
(`pm_screenParticleOffset`) shrinks it to a small floating box (2 m: section 2) and does not fix the frustum or the
hand. So the effect is taken out in VR, whole: no half box.

## 4. The fix

`vkcore/screen_particle_hooks.cpp` [code]: two edit hooks in the slot loop of RVA 0x1484D60, located by one
signature (unique in .text: the entity's axis and scale stores through the next slot's `add rdi, 0x30`), with the
three calls' targets checked (both updates the same function, the hide's first bytes). Each hook sits on the store
before an update call (RVA 0x1485017 and 0x1485062); it calls the game's own hide on the entity (rbx) and resumes
after the call, so the particle is never shown, while the slot's timing and end of life stay the game's. Installed
with the camera hooks (head-tracked views only, so not in cinema mode; only while the multiplayer guard is armed,
and each call checks the guard again). `ETERNALVR_SCREEN_PARTICLES=game` leaves them as the game draws them (the
hooks then only count), for rig comparisons. The log: `screen-particles: screen particle update hooked at RVA ...`
once, then `screen-particles: since the last report: N screen particle update(s) replaced by the game's hide, M
drawn as the game places them` (the first update after 10 s or more of none, then the rest in the next line).

How the hooks are found: one signature that must match exactly once in the game's .text, and the three calls'
targets checked (the two updates the same function, the hide's first 13 bytes). There is no check of the game's
build ID: on another build a signature that no longer matches, or no longer once, or a call target that differs,
leaves the game untouched and logs why. The RVAs here are Steam build 25216728's.

A particle's first frame [static]. The first hook also replaces a particle's first update, so the hide can run on
an entity the update (RVA 0x18DBF20) has never touched, where the game's own hide (+0x8E in the loop) only sees
entities that were updated. That is safe: the two functions are mirrors over the same fields, and the update
creates nothing the hide needs.

- The update (RVA 0x18DBF20, 0x5A bytes, a leaf): clears the entity's hidden bit (`and byte [rcx+0xB0], 0xFE`);
  if the entity's render world table (`[rcx+0x140]`) is set, takes the entity's index from its def
  (`[[rcx+0xA8]+0x30] >> 8`) and marks it in that table: changed (`byte [table+index+8] = 2`), visible
  (`or byte [table+index+0x187158], 1`) and in the changed bitset (`lock or [table+0x10008+index/64*8]`).
- The hide (RVA 0x18DE920, 0x72 bytes, a leaf): returns at once if the hidden bit is set; otherwise, if the table
  is set, the same index and the same marks with visible cleared (`and ..., 0xFE`), then sets the hidden bit.

Both read only `+0xB0`, `+0x140` and `+0xA8` (and the def's `+0x30`), both check the table for null, and neither
allocates, links or frees anything. Those fields are the entity's own from when the render world made it (the
loop gets the entity from the render world by its handle, through the world's vtable +0xB8, before either call),
so a never-updated entity gives the hide what it would give the update: either it is already hidden (the hide
returns) or it is marked changed and not visible, as after the game's own hide. On the rig every particle of
`gk-streaks` was hidden from its first frame (115 hidden, 0 drawn) and the default suite passed whole.

Nothing else on the default path changes: the hooks touch only the entities this one function places, and the
game hides such an entity itself when its view leaves it out.

Before and after, `gk-streaks` (UAC Atlantica, section 1, the hand turned 30 degrees right as the kill starts)
[rig, log]:

| Layer | Screen particle updates in the kill | Fullest red-orange cell, upper four rows: before, kill start, end, +0.5 s, +1 s | Result |
|---|---|---|---|
| before this change (0.1.104) | no hooks | 1%, 55%, 5%, 6%, 4% | FAIL |
| this change | 115 hidden, 0 drawn (and 1 before the kill) | 1%, 0%, 0%, 0%, 1% | PASS |
| this change, `ETERNALVR_SCREEN_PARTICLES=game` | 0 hidden, 116 drawn | 1%, 49%, 2%, 0%, 0% | FAIL (the positive control) |

With the change the default QA suite passed whole (63 of 63, the launcher's end-to-end run included), and so did
the glory kill scenarios (glory-follow, glory-steady, glory-follow-head) and the HUD hit ones (hud-hit,
hud-hit-tag) [rig].

The streaks show most at the kill's start, under the kill's camera; the rows below the fourth hold the platform's
floor, which the map's red lights colour (up to 70% of a cell with no streaks at all), so they are left out.

## 5. Class check

The hooks sit in the one function that places screen particles (the only code that reads
`pm_screenParticleOffset` [static]), whatever starts them, so every effect drawn this way is hidden together. What
else draws over the view:

- The DLC's electrical damage (e5m2's hazard, `gk-class-shock`, no god mode): 994 screen particle updates in the
  hits, all hidden; with `ETERNALVR_SCREEN_PARTICLES=game` 971 drawn [log]. On the XR shots during the hits the
  effect is faint on the test PC (no cell over 5% red-orange either way) [rig]. Same cause, same fix.
- The base game's glory kill, with and without the full inventory: no screen particles in the kill (in each e1m1
  run one update, 40 s before it) [log].
- The damage tint and blur, the view effects' overlays (`g_skipViewEffects 1`), the radial blur, the underwater
  warp and the vignette are already held off by the comfort set (VR_STEREO.md) [code]; the
  HUD's hit vignette is filtered in the GUI layer (docs/rig-findings/ui-layer.md section 13) [code]. Not this
  cause.
- Berserk, invulnerability, the radiation suit, the Blood Punch charge, the Ripatorium's effects and TAG2's
  Sentinel Hammer were not brought up on the test PC. Any of them drawn as a screen particle (the strings name
  `berserk_slash_1p` among the screen damage items [static]) goes through the same loop and is hidden with the
  rest [inferred]; their post-process parts are the comfort set's.

## 6. Open

- A look in a headset: on the simulator nothing is left of the streaks, and a glory kill in The Ancient Gods no
  longer shows its red-orange screen effect at all. The flat game keeps it (cinema mode installs no hooks).
- A headset look at the powerups (Berserk, invulnerability, the radiation suit), the Blood Punch charge and TAG2's
  Sentinel Hammer: any screen particle of theirs is hidden with the rest, and nobody has looked at what that takes
  away in play.
