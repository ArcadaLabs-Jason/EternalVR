# Known issues

What I already know is missing or wrong in this alpha. No need to report these, but do tell me if one of
them is worse for you than described here.

## The big ones

- **The HUD is on a floating panel.** Health, armour, ammo and the rest of the HUD are shown on a flat
  panel in front of you that follows your head. "HUD on your wrist" on the launcher's Advanced tab can put
  health, armour and ammo on the inside of your off hand's wrist too (forearm across your chest, palm up),
  or "Ammo on your weapon" the ammo just above the back of the gun in your weapon hand; untick "HUD in front
  of you" to have them only there. Both are experimental. In my headset the wrist worked, but it could come up
  upside down (I had to turn my wrist to read it) and the palm side is an odd place to look; a better wrist HUD
  is being worked on. The ammo sits in one place for every weapon, so on some guns it may float a little off
  the gun.
- **Glory kills keep the game's camera by default.** The game moves the camera during a glory kill; in VR
  the view follows it, facing the demon, and turns with your head from there. If camera motion bothers you,
  the Play tab's "Glory kills" setting keeps the view steady, shows the kill on a flat screen, or fades it
  out instead. Since 0.1.87 Steady view also holds the view's place, so only your head moves it, and Flat screen
  shows the kill in 3D; neither change has been tried in a headset yet. Fade out also fades with "Fade in
  walls" off (it showed nothing there up to 0.1.14): on my test PC, in this version, the view went black about a
  tenth of a second into each of five kills. It hasn't been tried in a headset since. Cutscenes play on a flat 16:9 screen in front of you
  with the game's own camera (Cutscene view on the Advanced tab, "Around you", puts you in the cutscene's
  camera instead).
  With cutscenes around you (Advanced tab, Cutscene view) and motion controllers on, cutscenes keep the game's
  own weapon view ("Arms in cutscenes" on keeps the VR one, as before). Whether that keeps the Slayer's arms out
  of sight has not been checked in a headset yet. A camera cut that turns the view more than 90 degrees puts
  the new shot in front of where you look. Close-ups can still feel very near: the game frames them for a
  narrow flat screen.
- **Room-scale walking has had little testing.** When you step around the room while standing, the
  Slayer walks after you in short pulses, so you may hear footsteps start and stop. It has been tested
  in a headset, but not much against walls, on stairs or in heavy combat. It
  pauses in menus, cutscenes, the air and while you use the move stick (the view then rides along with the
  Slayer), and it is off when seated. If it bothers you, untick
  "Room-scale" on the Play tab. Leaning more than about 60 cm while seated still fades the view to black:
  sit back, or hold both sticks pressed for 2 seconds to recenter. After a second and a half of black you
  are moved back onto your body, and "Fade in walls" on the Play tab turns the fade off. Standing up or sitting
  down is noticed after a second or so (the view blinks while your height is reset); if it is not (a very
  tall chair, no floor height from your headset), hold both sticks pressed for 2 seconds. If walking stops
  following you while you stand (a headset that reports the floor in the wrong place), set Play position
  to Standing in the launcher. With motion controllers off (a gamepad, or keyboard and mouse) it works too,
  and it now also waits out glory kills and pickup animations there. If you play lying down, set Play
  position to Sitting: the mod ignores a head that low. On a chair with wheels, set Play position to Sitting
  too: rolling more than a metre counts as walking and switches to standing.
- **Only tested on NVIDIA here:** an RTX 4080 and an RTX 3080 Ti (12 GB). AMD and Intel graphics cards have
  not been tried here; what players with AMD cards have reported is under "Image and performance". Since
  0.1.103 Stereo turns the game's GPU triangle culling off, so it can't cull away things only the right
  eye sees; on NVIDIA that setting does nothing, and on AMD it may cost some graphics card time (not tried yet).
- **Bindings for HP Reverb G2, Windows Mixed Reality, HTC Vive Cosmos, HTC Vive wands and Pico 4
  controllers are untested on real hardware.** Please report how they work. The Vive wands have a reduced
  layout (see CONTROLS.md), and a resting thumb on the trackpad moves or turns you. Pimax and other
  controllers get whatever layout their runtime maps them to.
- **Valve Index controllers get their own fit, from one player's setup.** Hand placement was tuned on Quest
  controllers, and with Index controllers the hands sat at the wrong angle and in the wrong place for a player
  (GitHub #16). The mod now tilts and moves the gun and glove on Index controllers by itself, using the numbers
  that player found: the weapon hand tipped down 20 degrees, the off hand 40, and both hands moved about 8 cm (on
  SteamVR, where those numbers come from; on another runtime Index controllers get no fit yet). If your Weapon
  hand angle and Off hand angle (Play tab, Controls) were -20 and -40, what 0.1.87 suggested, the launcher sets
  them back to 0 once and tells you; if you set other angles for your Index, set them back to 0 yourself. Set
  any SteamVR controller offsets for the game back to 0 too (SteamVR's controller binding for DOOM Eternal,
  Controller Offsets); otherwise the correction counts twice. The angles are still there, on top of the fit, if
  your hands want a little more. It's one player's numbers so far: if the gun or the glove sits off your real
  hand with Index controllers, please tell me roughly how far and which way. Steam Frame controllers have their
  own layout (see CONTROLS.md) and work for a player through SteamVR.
- **If the headset disconnects** (a Wi-Fi drop, the headset's runtime restarting), the game carries on
  flat on your desktop and VR comes back by itself once the headset and its runtime are back, usually
  within a few seconds. This has been tested on a headset simulator, not yet with a real headset
  dropping out; please tell me if VR does not come back. If you close VR for the game from the
  headset's own menu, VR stays off until you start the game again from the launcher.
  If the graphics card is reset while you play, VR stays off until you start the game again; the
  launcher then says "the graphics card was reset".
- **A DOOM Eternal update turns VR off** until EternalVR supports the new build; the game then runs flat.
- **SteamVR's dashboard can reset the graphics driver when video memory is nearly full.** A player's game
  used 97 to 99% of the video memory Windows gave it (a 12 GB card next to two large monitors); opening
  the dashboard over the game then reset the NVIDIA driver and SteamVR stopped showing the game. A lower
  Texture Pool Size in the game's video settings fixed it. After a session that close to the limit the
  launcher says so ("The game used nearly all the video memory Windows gives it ...").
- **VR needs more video memory than flat, and cards with 12 GB or less can run out.** Each eye gets its
  own images at the headset's resolution, so the video settings you play flat with can be too much in VR. A
  player's RTX 5060 (8 GB) needed a little more than the 6.6 GB Windows gave the game through most of his
  sessions, and two of them crashed; with Texture Pool Size two steps lower and Shadow Quality one
  step lower he has had few problems since. That does not prove it was the cause (a 27-minute session just as
  full did not crash), but running over always costs: Windows moves memory out to the PC's own memory and
  back, which stutters. After a session that was over for a tenth of it or more, the launcher's status line
  is orange and starts with how far over it went and what to change, after the crash's own sentence when the
  game crashed ("The game went about 220 MB over the 6.6 GB of video memory Windows gives it ..."). Change one
  step at a time: it measures again after the next session.
- **The Game Pass and Microsoft Store version has had one test**, on one PC with a Quest 3 through Virtual
  Desktop: a level and the Revenant in Cultist Base played as on Steam. On its first start that version
  asks you to log in to Bethesda.net, and clicking a text box opens Windows' own typing window on the
  desktop, which the headset does not show: what you type goes there and is entered when you press Enter.
  It is easier to log in once without VR, starting the game from the Xbox app, before the first VR session.
- **Mostly tested with a Quest 3 through Virtual Desktop (VDXR)**, plus one test of my own through SteamVR
  (players use SteamVR with Index, Steam Frame and PSVR2 controllers; its buttons are in TROUBLESHOOTING.md).
  Meta Horizon Link, other runtimes and other headsets have not been tested here. The launcher lets you pick
  a runtime; please tell me what happens.

## Image and performance

- **Mono is a little softer than Stereo at the same Resolution.** Mono (VR mode on the Advanced tab) used to draw
  its picture at your flat game's resolution, so on a 1080p or 1440p monitor it looked blurry in the headset.
  Now it draws at the size of one eye in Stereo (Resolution and Each eye on the Play tab work in Mono too), which
  on my test PC took the graphics card half to 60% of Stereo's time per frame. That one picture
  covers what both eyes see, a wider view than one eye's, so its detail is spread a bit thinner: about 80% of
  Stereo's sharpness across and 84% up and down on a Quest 3. Resolution at 1.20 gets about Stereo's sharpness
  for a bit more of the graphics card. Anti-aliasing, Sharpening and DLSS in the launcher still only work in
  Stereo; in Mono the game's own settings from its video menu are used. Not tried in a headset yet.
- **Long sessions on Virtual Desktop can slow down.** A player on a Quest 3 with Virtual Desktop saw 90 fps
  fall to the low 70s over about an hour of play, and a trip out of the game and back (hold the headset's home
  button, then return) brought 90 back. His logs show Virtual Desktop holding each frame longer and longer, not
  the game working harder. Other players put it down to the stream's decoding on the headset; Virtual Desktop's
  beta restarts its stream to avoid it. If it happens to you: try the Virtual Desktop beta, or step out of the
  game and back in. The log names it (`xr: the runtime has held each frame in xrEndFrame ...`), so an export
  shows it.
- **A frame rate limit in RivaTuner (RTSS) halves the headset's frame rate.** The game hands over each eye's
  picture as a frame of its own, so RTSS counts every headset frame twice and its limit applies to both: 60 there
  gave the headset 30 new frames a second on my test PC. Leave RTSS's limit off for DOOM Eternal (the launcher warns
  when RTSS's profiles set one); its counter itself is fine (it shows in both eyes, top left). OBS game capture works
  and records the desktop window (your left eye, no HUD); ReShade stays out of VR. More in TROUBLESHOOTING.md, "RivaTuner (RTSS), OBS and ReShade".
- **DLSS on Resolution Auto draws a larger picture since 0.1.101, which costs more.** Up to 0.1.100 Auto kept the
  picture DLSS scales up to within about 4.6 million pixels per eye, so DLSS Quality drew only two thirds of that
  per side and could look soft at Virtual Desktop's higher presets. Now the 4.6 million are what DLSS draws, and
  it scales up to what the runtime asks for, up to about 6.8 million pixels per eye: on a Quest 3 through Virtual
  Desktop at High, 2496 x 2688 per eye instead of 2056 x 2216, and at Godlike 2536 x 2696 (the Play tab's Each eye
  line says both sizes). It's sharper, but DLSS and the game's effects after it run at that larger size: on my
  test PC's RTX 3080 Ti with preset K that works out to about a quarter to a third more graphics card time than
  before (measured at the sizes my test PC's simulator allows and worked out from there, no headset yet). If your frame
  rate drops, set Resolution to 0.80 (about the old size at High) or try preset E. TAA, the default, and DLAA
  are unchanged.
- **DLSS with preset K may not speed things up on an RTX 3080 Ti at large render sizes.** On my test PC's RTX
  3080 Ti at 2048 x 2208 per eye, DLSS Quality with preset K (the launcher's default) took as much graphics card
  time as the default TAA at full size on the outdoor and hub routes, so it gave no extra frames there; preset E
  ("older model, faster" under DLSS's Preset) took about 30% less, and Foveated rendering at Balanced about 20%
  less outdoors and in the hub (combat showed no clear gain at the same load). That's one card, a simulator and
  no headset, so other cards may differ. If your frame rate is short with DLSS on, try preset E or Balanced
  foveation.
- **While the headset is off or asleep the game slows to 8 frames a second.** So a laptop doesn't run hot
  through a break: while the headset shows none of the game (asleep, off, or its home or another app in front),
  or says nobody is wearing it, the game draws 8 frames a second, and it's back to full speed the moment the
  headset shows it again. The window on your monitor shows those 8 frames too. Where it doesn't slow down yet:
  - a game started while the headset is already asleep keeps full speed until you've had VR in the headset
    once;
  - after Virtual Desktop reconnects onto a headset that's asleep, the new session keeps full speed until you
    put the headset on;
  - a headset and runtime that keep the game "in focus" with the headset off and don't say whether anyone is
    wearing it change nothing. Virtual Desktop may be one of them: whether a sleeping Quest tells the game
    isn't known yet.

  If your frame rate still drops step by step over a long session with breaks, an export after one shows what
  the headset reported.
- **AMD Radeon RX 5000 and 6000 (and some newer AMD drivers): the picture renders at the window's
  size.** These drivers cannot scale the game's image into a smaller desktop window, so each eye renders
  at the size of the game's window on your desktop instead of the planned size, and looks soft. The mod
  then makes that window as large as your display allows (in the eye's shape), so a larger or
  higher-resolution display gives a sharper picture. After such a session the launcher says how large each
  eye really was ("Your graphics driver cannot render above the window size, so each eye rendered at ...").
  A virtual display works around it today (see "The picture is soft on an AMD graphics card" in
  [TROUBLESHOOTING.md](TROUBLESHOOTING.md)); a full fix is being worked on.
- **Put the headset on before launching.** The launcher asks the headset's runtime for the render size
  and starts the game at it. If the headset is not detected ("Headset not detected; the render size is
  decided in-game" in the launcher's log), the mod uses Resolution's Auto whatever you chose, and the game
  switches size a few seconds in; on graphics cards
  with 12 GB or less that switch can fail with "Failed to allocate video memory". Launch again with the
  headset connected.
- **Smoke, sparks, blood and other sprite effects are back in step between the eyes, not yet tried in a
  headset.** Until now the left eye drew them a frame behind the right eye. 0.1.34 fixed that, but the fix
  drew snow and some ice effects in the right eye as tiles in one mission, so 0.1.35 turned it off. The tiles'
  cause is fixed and the fix is on again; on my test PC both eyes now show the same effects in that mission and
  others, and particles also show in the right eye's ray-traced reflections. If you see squares, flicker or an
  effect in one eye only, please tell me.
- **Some effects are off in VR.** Motion blur (also the zoom blur when you dash), depth of field,
  chromatic aberration and vignette are off in VR, and so are the red tint and blur when you take damage
  (the arrows showing where the hit came from and the low health warning stay). The game's other screen
  overlays are off too: the red edges at low health, double vision and screen shakes, and the wobble of
  the whole picture under water (the water's tint and fog stay). The HUD draws its own copy of the red
  damage and low-health tint; the mod filters that off the floating HUD panel (see "Squares on the HUD
  when you get hit" below). A few effects lose the smoothing they get
  over several frames, because the two eyes would share it: water reflections still show, only that
  smoothing is off. The picture looks slightly different from the flat game. In Mono (VR mode on the Advanced
  tab) the same effects are now off too, camera shake and view bob included, all but the underwater wobble
  (both eyes see one picture there). Until now most of them stayed as your flat game had them in Mono: the mod
  asked the game to turn them off when it started, and on my test PC the game ignored that for all but motion
  blur, depth of field and HDR. Your own settings, Screen Shake included, are still yours in the flat game
  afterwards (checked on my test PC, Steam version, also after the game was killed mid-session; the Game Pass
  version did the same in Mono there). Not tried in a headset yet.
- **TAA on some moving shapes.** TAA (the game's own anti-aliasing, the default) keeps a separate history
  for each eye, and moving demons look the same in both eyes. Props that play a recorded animation (swaying
  banners, hanging corpses, the damned souls reaching out of the walls) were smeared in the right eye before
  0.1.31; they now get their motion in both eyes, which has not been checked in a headset yet. If one eye
  still looks different on a moving shape, please report where. The launcher's "Anti-aliasing" setting can
  switch to Off (sharp, with some shimmer on edges) or DLSS.
- **Pickup animations keep your view still.** At a pickup that moves the game's camera (a Praetor token or an
  automap station) your hands play the animation in front of you, but the view stays where your head points
  instead of tilting with the camera. A gore nest is different: its camera swings far to the side, so the view
  turns toward the nest in one go, follows that swing and stays facing that way after. I checked that again on
  my test PC after the Sentinel Crystal fix below (about 60 frames a second, not in a headset yet): the turn now
  comes two frames after the game's camera jumps, still in one go, then follows the swing and leaves you facing
  where the game does, as before (one gore nest, aiming with the hand). "Pickup animations: Camera moves
  (intense)" on the Play tab tilts and turns the view with the camera and then brings it back to where you were
  facing; that one is new and not tried in a headset yet. It follows the camera's smooth motion only, up to 45
  degrees in any direction, and leaves out the game's jumps: when a gore nest's camera jumps around to the
  nest's far side, your view doesn't. On my test PC I checked the token, the automap station, gore nests and the
  Slayer Gate's nest with both settings (after the Slayer Gate's nest the game moves you into the gate's arena
  and turns you to face it, the same with either setting). A Sentinel Crystal, a rune and a mod bot run there
  now too (no headset yet, aiming with the hand): each one's menu comes up in front of you and works with the
  pointer. On my test PC (one save, about 60 frames a second), once you pick, your hands crush the crystal, take
  the rune or grab the drone's case in front of you with either setting, and you keep facing the same way after:
  the view no longer flicks about 10 degrees and back as the crystal's menu closes, and with "Camera moves
  (intense)" it no longer turns as the crush ends. The rune and the mod bot showed nothing to fix there. Other
  frame rates haven't been checked yet. If you look away from the crystal while your hand points at it, the
  crush plays where the hand pointed, so you'd have to turn your head to see it (checked again on my test PC in
  this version: with the head turned right round, the crush played straight behind the view).

  Aiming with your head (Aim with: Head) and with a gamepad, I've now run the token, a gore nest, the crystal, the
  rune and the mod bot too, with both settings and the head moving during the pickup (my test PC, about 60 frames a
  second, not in a headset yet). Three things were wrong there, and they're fixed:
  - With "Still view", the crystal's and the rune's camera made the view jump to the side and back during the
    pickup, and the mod bot left you turned about 13 degrees when it ended.
  - With "Camera moves (intense)", if you weren't facing the crystal or the rune square on, the start of its
    animation could turn the view up to about 17 degrees in one frame.
  - With a gamepad, pushing the right stick while the crystal's or the rune's menu was up turned the world behind
    the menu, then snapped it back when the menu closed.

  The mod bot's menu did that too with a gamepad; that's fixed as well now (my test PC): the world behind it stays
  put when you push the right stick. The Dossier's map and Codex pages had the same problem with a gamepad: on the map
  the right stick slid the whole map off to the side instead of just rotating it, and the view snapped back when you
  closed the Dossier. Fixed now too (my test PC, not in a headset yet). With a gamepad these menus work with the pad's
  own buttons: hold A to unlock, and the right bumper for the mod bot's tabs. If you stand well off to the side of
  a rune or a crystal when you use it, "Still view" turns you to face it in one go when its animation starts. With
  a gamepad that turn used to come in two steps, a small one first (about 7 to 8 degrees on my test PC with the head
  moving as the crystal's menu came up); that's fixed now, it's one turn as with the controllers (my test PC, the
  crystal and the rune, not in a headset yet). "Camera moves (intense)" keeps you facing where you were,
  so the animation plays off to the side.

  Aiming with the mouse (Aim with: Mouse), I've run the same pickups now too, with both settings and the head moving
  (my test PC, about 70 to 80 frames a second, not in a headset). The crystal and the rune made the view flick about
  10 degrees to the side and back as their animation started, with either setting; that's fixed. With the mouse
  nothing turns your aim back after a pickup, so "Camera moves (intense)" can't keep you facing where you were there:
  at a gore nest the view turns to the nest's side once, like "Still view", and you end up facing where the game
  does. The tilt and roll still play.

  The chainsaw's first pickup now runs on my test PC too (aiming with the hand, the head, a gamepad and the mouse,
  with both Pickup animations settings, about 60 frames a second, not in a headset yet). With the game's tutorials
  on, the game holds you in place for about 5 seconds while your hands bring the chainsaw up, then moves you to the
  chainsaw training room and shows its tutorial. The flat game's view doesn't move during those 5 seconds either,
  and in VR your view keeps following your head the whole time; that hold is what looked like a freeze in an early
  test. Nothing to fix there. If the view freezes or jumps at a pickup, please tell me which one.
- **See-through surfaces while you turn.** In an early headset test, stained-glass windows and similar glass
  smeared while turning; back then the two eyes shared the glass's history. Each eye keeps its own now, and on
  my test PC glass under head motion looks the same in both eyes and the same as in the flat game. Not
  rechecked in a headset yet: if glass still smears for you, please tell me where.
- **Demons flying far off can leave a trail with DLSS.** In a headset test in Exultia (with DLSS), small
  flying demons in the distance left faint streaks behind them. On my test PC the flat game with DLSS draws
  the same streaks and both eyes match, so it's DLSS on small, fast things rather than something VR adds. TAA
  (the default) doesn't leave them, and neither does Anti-aliasing Off (some shimmer on edges).
- **The HUD's markers wait at the panel's edge.** A marker above or below the HUD panel waits at its top or
  bottom edge. Objective and other map markers point at the place they mark, and since 0.1.84 they stay on their
  spot while you turn your head (tried in my headset). Since 0.1.87 each eye sees a marker at its target's
  distance, so it should no longer look doubled while you look at the target. I checked that on my test PC, not
  yet in a headset.
- **A shadow popping in on a wall as you turn your head** was seen once in my headset, in a September build.
  I haven't been able to make it happen on my test PC since, in the current build or in that one: turning in
  the Cultist Base and on Reclaimed Earth, each eye's shadows match the flat game's, and what fills in over a
  few frames after a fast turn (reflections, the shading in creases) does so the same way in the flat game. If
  you see a shadow come in late, especially in one eye only, please tell me where.
- **A lit spot can go dark from some places.** The game's own light culling can drop a light from
  certain spots, so an area can turn darker when you move a single step (the stairs up to the dais in the
  Fortress of Doom are one place). A fix is on by default on the Steam and Game Pass (1.0.56.0) versions of
  the game; on any other version the game keeps its own light culling and the log says why (lines starting
  with `light-cull:`). On my test PC, in this version, the stairs look the same from the spot that used to go
  dark and the one a step up that was twice as bright. If a spot looks wrongly lit since this fix, please tell
  me where.
- **Wet floors and puddles were darker, and different in each eye** (the start of the second mission of The
  Ancient Gods part two, for one). The game left out wet patches (decals) just past each eye's inner edge. The
  eyes now also get the decals nearest to them in the view around both eyes, placed after the game's own list so
  the game's own decals keep drawing, on the Steam and Game Pass (1.0.56.0) versions of the game. On any other
  version they keep the game's own decal culling and the log says why (lines starting with `seq-decals:`). On my
  test PC's captures the left eye's puddles match the flat game's brightness; the right eye's are about 4% darker
  where a puddle sits near that eye's inner edge. I haven't tried it in a headset yet, nor on Game Pass. Through
  0.1.79 the eyes got so many decals that at some view directions the floor's own decals stopped drawing (I saw
  the grate in an Urdak tunnel turn into a smooth panel). That's fixed too.
- **Reflections in puddles and glossy floors with ray tracing off** (the screen-space reflections) pointed
  the wrong way in each eye: some puddles did not reflect at all except from certain spots, and then the two
  eyes showed different things (the round platform at the start of Urdak, for one). Each eye now marches its
  reflections along its own view, and both eyes fade them out toward the sides at the same angles. On my test PC
  both eyes' reflections are now much more alike across the view; at the far left and right edges (past about 40
  degrees, where only one eye sees) these reflections fade out sooner than in the flat game. With ray tracing on,
  some spots can still differ between the eyes. Not tried in a headset yet, nor on Game Pass.
- **An effect at the far edge of one eye's view** (past about 40 degrees to the side, where only that eye sees)
  may not be drawn there. On my test PC I couldn't find a spot where this shows: smoke, steam, sparks and other
  effects at the edges looked the same with and without drawing them. Lens flares at the edge I couldn't test.
  If a glow or effect at the side of your view only appears once you turn toward it, please tell me.
- **Fog and light shafts** can differ a little between the eyes in a few places (a hallway in the second
  mission, for example).
- **HDR output is off** during VR sessions.
- **Resolution Scaling Mode "Dynamic"** in the game's Video settings does nothing in Stereo with the default Anti-aliasing (TAA): the mod keeps
  dynamic resolution off there, because it would give the two eyes pictures of different sizes. "Static"
  works in Stereo (its scale lowers the render; checked on my test PC by setting the same values from the console), and in Mono your choice is left as
  it is. For a lighter load in Stereo, use Static or lower Resolution on the launcher's Play tab.
- **Squares on the HUD when you get hit.** In 0.1.46 and 0.1.47 hard hits (most of all in The Ancient
  Gods) and low health could leave blocky edges and orange boxes around the HUD's health and ammo panels.
  They came from the mod's filter that takes the game's red damage tint off the floating HUD panel. 0.1.48
  replaced that filter, and on my test PC the boxes are gone: checked again in this version with the
  default settings in The Ancient Gods part 2, standing in an electrical hazard (health from 87 down to 25
  within seconds), and standing in fire down to low health in the second mission: the HUD panel showed no
  squares or boxes, and the filter's rule run on captures of the game's HUD left no blocks and almost none
  of the tint. It hasn't been tried in a headset yet. If the HUD still looks wrong (squares, a red tint that
  stays, or anything else that wasn't there before), please tell me where it happened.
- **A short freeze when the game saves a checkpoint.** Right after a fight or just before a cutscene the
  picture can stop for about half a second. That is the game's own checkpoint autosave, not the mod: the
  game holds everything while it writes the save. It happens in the flat game too, but in the headset a
  frozen picture stands out much more. During the freeze the world stays steady while you turn your head, and
  the HUD now stays up with it instead of blinking off a quarter of a second in (checked on my test PC, not
  in a headset yet). The mod's log names it: the `stall:` line for that freeze ends with
  `the game saved a checkpoint in the gap`.
- **Alternate eyes has not been tried in a headset yet.** "Alternate eyes" on the launcher's Advanced tab
  (off by default) draws one eye per frame, taking turns, so a slower processor has about half the work per
  frame. Each eye then updates at half the rate: fast motion can look doubled or smeared, moving demons can
  seem slightly nearer or farther than they are, and some people find it uncomfortable. With "Anti-aliasing"
  on TAA, fast-moving demons can smear a little more than without it; Off avoids that. "Auto" does this only
  while your processor cannot keep up with the headset and draws both eyes again once it can (the switch
  takes a second or a few). Turn it off if it does not help.
- **New game frames only is experimental.** "Frame pacing" on the Play tab (Matched to the headset by default)
  has it as a third choice: each game frame goes to the headset once, and when the game runs under the headset's
  rate the headset's runtime fills in between frames itself. In that mode controller sync, vibration and the
  menu pointer run at the game's rate, not the headset's. fpsVR and similar overlays then show the game's real
  frame rate. It has only run on my test PC so far.
- **Depth for headset smoothing is experimental and not tried in a headset yet.** "Depth for headset smoothing
  (experimental)" on the Play tab (Picture, off by default) hands your headset each eye's depth with its picture,
  so when the frame rate drops its own smoothing (Meta's ASW, Virtual Desktop's SSW, SteamVR's Motion Smoothing
  where the headset's driver takes depth) can shift things by how far away they are instead of turning the whole
  picture flat. It has only run on the OpenXR simulator on my test PC so far, which takes the depth but does not
  use it, so nobody knows yet whether it looks better or worse in a headset. There it cost about 0.3 ms of graphics
  card time a frame and 250 to 370 MB of video memory at 2048 x 2208 per eye. If you see warping
  around edges (your gun, doorways, enemies) while frames drop, turn it off, and tell me which headset and app you
  use. Your gun and hands are handed over no nearer than 25 cm (the game draws them squeezed against your eyes).
  Only in stereo, and not with Alternate eyes (on or Auto) or Parallel Eye Rendering.
- **Stereoscopic cutscenes cost about twice the graphics card's time while a cutscene plays.** "Stereoscopic
  cutscenes" on the launcher's Advanced tab (on by default) draws each cutscene on the flat screen from two cameras a
  little apart and shows the pair in 3D, like a 3D movie. On my RTX 3080 Ti it held 88.8 fps on average at 90 Hz
  over a minute of cutscenes, 83 at the worst moment; on a slower card it may not keep up, and then turning it off
  gives you the flat screen as before. It only works with the flat screen (Cutscene view), VR mode stereo,
  and neither Alternate eyes nor Parallel Eye Rendering. The two cameras are at most your eye distance apart (the
  launcher's setting, else 63 mm), closer together in shots with a narrow lens or with something near the camera
  in the level. In my headset they looked great, but I set the amounts from numbers, so some shots may still feel
  flat or too deep.
  The mod cannot see the Slayer or a prop right at the lens, so in some close-ups (the opening cutscene has a
  few) the picture pops out of the screen further than is comfortable. Since 0.1.87 subtitles and popup texts sit
  in front of the screen, also in those close-ups (checked on my test PC); tell me if one is still hard to focus
  on. It doubles the GPU time of a cutscene
  frame (4.9 to 9.9 ms on my RTX 3080 Ti at 2048x2208 per eye, where the headset's 90 Hz did not hold in the
  heavy shots). Foveated rendering is left off for these frames (its sharp centre follows the headset's
  view, not the screen), so they cost the full amount. I measured where it goes on my test PC (graphics card
  slowed down on purpose so it is the limit): 18.6 ms per frame in 3D against 9.4 ms flat over two minutes of
  the opening cutscene. The second eye costs about 80% of a flat frame, and about 80% of the whole cost grows
  with the number of pixels. The cutscene is drawn at the full eye size although the screen only takes about
  half of your view, so drawing it smaller is the fix I am after. That needs the game's own dynamic
  resolution to work with the per-eye image history first, so it is not in this version. A cheaper trick I
  tried (coarser shading for the rows the screen does not show) only saved 12%, not enough to be worth what
  it changes for everyone.
- **Parallel Eye Rendering is experimental and for testing.** It renders both eyes as two views of one game
  frame instead of one eye after the other: the Play tab's Parallel Eye Rendering (highly experimental),
  off by default (`README-ALPHA.md`, "Testing Parallel Eye Rendering"). Steam version only
  (greyed out on Game Pass), tried on NVIDIA only. It works with Anti-aliasing TAA, DLSS or Off; Foveated
  rendering and Alternate eyes are greyed out while it is on. What is still wrong with it:
  - **It needs more video memory.** On a 12 GB card the game can run at about 95% of its video memory and
    turn into a slideshow, which is hard on comfort. Set the game's Texture Pool Size one step lower before
    you try it.
  - **After 31 resolution changes in one session** (the game's resolution or resolution scale, or ray
    tracing turned on or off), the next one leaves both eyes showing the same image, without depth, until
    the next start (on my test PC: 31 changes of ray tracing were fine, the 32nd did it).
  - **Stutter and eyes out of step.** Now and then the headset shows the same picture twice. Both eyes
    normally show the same game frame, but right after a load, or when no new pair of eye images comes for a
    few frames, the headset can briefly show eyes from different frames.
  - **Some effects differ between the eyes.** The screen-space reflections (ray tracing off) now point the
    right way in each eye here too, as in the normal mode; the wet patches on floors (puddles) are still drawn the
    old way, so they can be darker or missing in one eye. I haven't tried the reflections in a headset yet.
    Glass and the underwater view can look different in each eye. Close demons can show a wrong pose in the left eye for a
    single frame. Menus can flash. The muzzle flash may look wrong; it is not known yet whether that comes
    from Parallel Eye Rendering.
  - **Smaller ones:** after the game rebuilds its swapchain the headset can keep the last picture for a few
    frames; things can pop in or out for a frame; sprites face the left eye's position; faint blocky patches
    were seen low in the right eye.
  - **Not tried yet:** long sessions, cutscenes, and AMD or Intel graphics cards.
  - **Lens flares** are now drawn for each eye from its own view; that has not been checked in a headset yet.
    If the game freezes or the headset goes black with Parallel Eye Rendering on, turn Parallel Eye Rendering
    off and please tell me.
  - If it cannot finish starting, both eyes show the same image for that session (the log says
    `parallel eyes: FAILED`). After a session the launcher's status line usually says whether it ran, or why
    not; the logs in the exported report always say.

## Controllers and aiming

- **With head aim the gun now sits in front of your face.** With motion controllers on and Aim with set to
  Head, your shots already went where you look, but the gun stayed in your hand, so with your hands down it
  pointed at the floor and you had to lift the controller to see it. Now it's placed like in gamepad mode: in
  front of you, pointing where you look, and it follows your head when you lean or crouch. A few things come
  with that: both arms are the game's own (like the flat game), a punch, grenades and the Flame Belch go where
  you look, the ammo on the gun ("Ammo on your weapon") stays on your hand, and with the weapon in your left hand
  the gun still shows on the right. With some guns you may see the open end of the Slayer's left sleeve at
  the bottom of your view, same as in gamepad mode: the game's arms are made for a flat screen's narrower
  view. Hand aim is unchanged. Test rig only so far, not yet in a headset.

- **A sweep of the right stick down can swap weapons.** The weapon wheel opens sooner (0.15 s) when the stick is
  pushed within 20 degrees of straight down, so a sweep that drifts out of that cone after 0.15 s counts as a
  hold and can swap weapons when you let go.
- **The Chaingun and the Ballista: the right glove now holds them.** Every gun is placed so the glove's grip
  sits where your hand holds the controller. The game's own pose holds these two by a handle on top that's
  turned way off from how you hold a controller, so the glove now takes the Heavy Cannon's grip instead (the
  same grip the Chaingun uses when you zoom). The Ballista has no real grip, so the glove closes on the ridge
  under its stock. The glove now stays on the gun while it fires and kicks too (before, it could trail the
  Ballista's kick by up to 15 cm for a frame); for that frame the glove and forearm move with the gun, but the
  shoulder no longer rides the kick: on my test PC the shoulder end moves about 3 cm at most with a Ballista
  shot (it was up to about 17 cm). A stutter (one long frame) no longer hands
  your arms back to the game's pose for a moment either: on these two guns that slid the glove off the grip
  and back over about half a second. In my headset the hands felt right on every gun; if a glove or a gun
  sits off your hand, please tell me which one and roughly how far.
- **Your gun hand's index finger now follows the trigger.** Lift your finger off the trigger and the Slayer's
  finger lifts off it, rest it on the trigger and his rests there, pull and he pulls. It only ever closes as far
  as the game's own grip of each gun, so it shouldn't go into the gun, but it's checked on my test PC with
  scripted controllers, not in a headset yet. On controllers without a touch sensor on the trigger (Vive wands,
  Reverb G2, Windows Mixed Reality, Vive Cosmos) the finger stays on the trigger and only pulls. Your off hand's
  index finger now also rests on its trigger while you touch it; before, it only moved when you pulled. If a
  finger goes through a gun or sits oddly, tell me which gun.
- **On Valve Index controllers your off hand's fingers now close as you wrap them round the grip**, without
  firing the Flame Belch. Before, they only closed with the hard squeeze that also belches. The Flame Belch and
  the weapon mod still need that firm squeeze. Checked with tests on my PC, not in a headset with Index
  controllers yet. If you made your own SteamVR controller binding for the game, it may not have the new
  "Grip (fingers around it)" input: bind it to the grip's squeeze value (not its force) there, or go back to the default binding.
- **Floating at the water's surface** your hands now stay on your real hands. Up there the game keeps
  swimming with both arms and tucks the gun away out of view (it can't be fired either), even though it
  counts the gun as held. Before, the swimming hand sat about 30 cm off your hand, and with the weapon in
  the left hand the left glove ended up more than a metre behind you. Now the arms are placed like they are
  under water, so the swim stroke still moves your hands around by up to about 17 cm. When the game briefly
  raises or lowers the gun up there, you may see it for a split second a bit off your hand. Test rig only.
- **The Unmaykr and the Crucible now sit in your hand too.** The Unmaykr is held like the other guns. The
  Crucible is held in your right fist the way the game holds it, so the blade stands up out of your fist
  (it's turned a bit from the flat game's angle so the hand matches yours). A punch, a chainsaw cut, a
  Crucible swing and the Sentinel Hammer's slam still play the game's own arm animation. Under water the
  swimming hands now sit at your right hand too (before, about 25 cm ahead of it); the swim stroke still moves
  them around by up to about 10 cm. The Sentinel Hammer only shows during its slam, which plays the game's own
  arm animation with both arms raised over your head (checked on my test PC in Reclaimed Earth, both eyes alike). The
  Berserk fists haven't been checked yet (I couldn't get them into the Slayer's hands on the test PC). Test rig
  only so far, not yet in a headset.
- **Sights are lined up on every gun.** In my headset they matched the shots on every gun except the Heavy Cannon
  with Micro Missiles, which was a bit off. That one is fixed now, checked on my test PC but not yet in my
  headset: the Heavy Cannon's front sight is a ring, and with the Micro Missiles (or no mod) it pointed about 3
  degrees below the shots. Now you look through the ring at the end of the barrel with either mod, along the
  same line as the Precision Bolt's scope, and switching mods no longer turns the gun. With no mod or the
  Micro Missiles the gun now sits about 3 degrees more nose-up in your hand than before, as it did with the Bolt. The sights
  run parallel to the shot line, about 9 to 20 cm above it, so up close they sit a bit above where the shots go.
  Guns with no sight parts (Plasma Rifle, Rocket Launcher, Ballista, BFG 9000, Unmaykr) line up along the barrel,
  and the Chaingun along its zoom axis. Shots always go along your controller's aim, and the Aim dot sits exactly
  on that line at any distance.
- **With hand aim the game's crosshair is hidden, and the weapon cues in it with it.** The game draws its
  crosshair in the middle of your view, not on the gun, so with hand aim it's hidden and the Aim dot shows where
  you aim. Everything the weapons show in the crosshair goes with it: the Lock-On Burst's lock and LOCKED, the
  Sticky Bombs' and Micro Missiles' charges, the Ballista's charge, heat and cooldown bars, the hit marker. New,
  to try: "Game's crosshair (hand aim)" on the Play tab, set to On the gun, puts the game's crosshair around the
  Aim dot at the size it has on the HUD, with all of that back (only with the Aim dot on; with the dot off nothing
  shows in the middle, as before). Only checked on my test PC so far, not in a headset: tell me if it's too big,
  too small, hard to read or in the way. With it on, still missing: the Precision Bolt's scope ring (no scope
  overlay, as below), and with the Ballista's Arbalest zoomed, the top and bottom of its thin outer ring stay in
  the middle of your view. The ability indicator next to the crosshair and the chainsaw's NO TARGET move with it,
  as they sit by the crosshair on a flat screen. Head aim is unchanged.
- **The Heavy Cannon's Precision Bolt scope does not magnify.** Zooming in keeps the gun in your hand and
  the HUD up, with no scope overlay, and the view stays at your headset's field of view. With hand aim the
  Aim dot shows where shots go. With head aim, since 0.1.87 the Aim dot sits in the middle of your view while
  zoomed, where the shot goes (not tried in a headset yet). On the Game Pass version head aim showed the
  Precision Bolt's scope ring while zoomed until now; it's gone there too (checked on my test PC with the Game
  Pass version, zoomed in a level: the ring before the fix, none after).
- **The Chaingun's Energy Shield** now goes up in front of the gun, along your aim, at the size the game
  gives it in the world (before, it sat where the flat view puts it, so the gun in your hand covered it). I
  checked it on my test PC, not in a headset yet, so I don't know yet whether its size and distance feel right.
- **The arms.** The Slayer's other arm follows your off-hand controller, its fingers follow your grip, trigger
  and thumb, and both arms bend by the new arm solve; there is no option for the old arms. While the game plays
  an animation in which his left arm is the action (a melee, a glory kill, the chainsaw, a ledge grab, the Super
  Shotgun loading its shells) the arm is the game's for that moment, easing there and back. A weapon switch or a
  weapon mod switch leaves your off hand where it is. With head aim (Aim with: Head) or a gamepad the arms are
  the game's, as before.
  Swinging your gun hand fast made the other glove jump along with the gun even with that hand held still. It now
  follows the gun for one frame instead of two, so it moves about half as much. The rest comes from the game
  drawing the arms a frame late, which the mod can't get in front of without making the gun lag. Checked on the
  test PC, not yet in a headset.
  With the weapon in your left hand the Slayer's left glove holds the gun and his right arm is your off hand,
  following your right controller. The gun itself is not mirrored. Left-handed play is checked on the test PC
  only, not in a headset, with the guns, the Unmaykr and the Crucible held, fired, switched and a melee and
  the chainsaw: glory kills and the Sentinel Hammer have not been tried left-handed yet. While the game plays
  its own arm animations (a switch, a melee, a glory kill) the game's right
  glove holds the gun in your left hand about 2 cm from where it would sit for right-handers. Every weapon now
  sits in your left hand from the first time you bring it out (checked on the test rig, not in a headset);
  before, the first time you brought out each weapon after starting the game the gun sat 1 to 2.5 cm off and
  then shifted into your hand. While a weapon comes up the arms are the game's, as for right-handers. The
  first time only, they come back a few hundredths of a second later while the mod reads how the Slayer holds
  the gun, and the gun can still move by a few millimetres then (up to about 6 on the Combat Shotgun).
  (Before, the Crucible swung in from about 70 cm the first time, and the Unmaykr could also hop around by
  about 20 cm while it first came up, and a melee could throw the gun about half a metre for a moment; all
  fixed.)
  Show arms on Hidden (Play tab) hides both arms.
- **Hands only (Show arms, Play tab)** leaves the Slayer's gloves and folds the arms behind them away. In my first
  headset try the off-hand glove looked turned about 90 degrees from my hand; it now turns the way it does with the
  arms shown, which looked right. I checked that on the test PC, not yet in the headset. While the game plays its own
  arm animations (a melee, a glory kill) it draws the whole arms for that moment, and with head aim (Aim with: Head)
  the arms are the game's, so they show whole all the time.
- **Two-handed aim is new and I've only tried it with scripted hands on my test PC.** "Two-handed aim" on the
  Advanced tab (off by default) lets your off hand take the gun: squeeze that hand's grip anywhere along the front
  of the gun (the pump, the shroud, the front grip, the barrel) and the gun aims along the line between your hands,
  let go and your gun hand aims on its own again (the gun eases over in about 70 ms each way). Your off hand's
  glove stays where your hand is on the gun, and Aim steadiness (Play tab) smooths two-handed aim the same as
  one-handed aim. Near the gun that grip no longer fires the Flame Belch (squeeze it away from the gun for that).
  A player's first headset report said taking the gun with the off grip was finicky (several squeezes, and
  easy to lose after a mod switch or a throw), and that the left grip is also the Flame Belch. In 0.1.97 a
  squeeze that starts on the gun, or while your hand is still on its way to it (a fifth of a second to get
  there), takes it as soon as your hand is on it, and if something lets go of the gun while you keep the grip
  down (a mod switch, an equipment throw, a melee, a glory kill, losing a hand for a moment) it takes the gun
  back by itself when that is over, no need to squeeze again. Your off controller gives a short click when it
  takes the gun. A squeeze that started away from the gun is still the Flame Belch's and never takes it, and a squeeze with
  your off hand within about 12 cm of the gun's line is never the Flame Belch, even when it misses the gun:
  let go and squeeze again away from the gun for the Belch. Not on
  the Chaingun, the Crucible, the hammer, the chainsaw or the fists. I checked it on my test PC only, with
  scripted hands, on every gun it works with but the Unmaykr: how it feels at arm's length, how much real
  tracking wobbles the line between your hands, and whether the click and the 0.2 s are right are still open.
  If it still misses, the log says why (a line "a squeeze on '<gun>' took nothing" with where your hand was). With "Ammo on your weapon" on (Advanced tab), the ammo readout stays
  lined up with your gun hand's controller rather than the gun while you hold it with both hands, so it can sit
  a little off the gun. There's no virtual stock (the gun resting on your shoulder).
- **Shots through thin walls should be fixed in 0.1.87.** Before, if you pushed the gun through a thin wall, the
  shot started at your hand on the other side. It now starts on your side of the wall. I couldn't recreate the
  wall case on my test PC, so if you still see a shot come out behind a wall, tell me.
- **Vibration** (Vibration on the Play tab) has only been tried on Quest 3 controllers here; its strength and
  feel may change.
- **bHaptics** (bHaptics (experimental) on the Play tab) is experimental. On a real suit a player has felt
  the shots, the landing from a fall and glory kills; the other effects (portals, the Sentinel Crystal, the
  pickup waves including the new ammo wave, jump pads and the rest) have only been checked against a
  stand-in for the bHaptics Player. The portal on a fast travel from the map has not been tried at all yet.
  Which side of the vest a hit plays on, and the heartbeat's place, may be mirrored until a tester confirms
  them.
- **The weapon wheel** (hold the right stick down, then turn it) works in the headset; while it is open it is
  shown straight ahead, with motion controllers or a gamepad. The mod finds the wheel where the game drew
  it, so a larger HUD layout no longer leaves the wheel's edges behind on the HUD.
- **Health and ammo on the wrist or the gun** now follow where the game draws them, at any HUD Scale (checked
  on the test PC, not in a headset yet). When you start the game they show on the floating panel for a moment
  until the mod has found them (on my test PC about a second and a half once the level was up); after that they
  stay on the wrist or the gun across levels. Something new in
  them (an extra life, the equipment row) can show on the panel for a moment before it moves too. The wrist
  needs both the health and the ammo block on screen, the gun needs the ammo block: if you hid one in the
  game's HUD settings, the whole HUD stays on the floating panel.
- **Picking on the weapon wheel with your hand** (Weapon wheel: Point with your hand, on the Play tab) has
  not been tried in a headset yet. How far you need to turn your hand may change.
- **The weapon wheel on a button** (given to one in the controls editor, the turn stick pointing) has not
  been tried in a headset yet.
- **The weapon wheel from the thumb rest** (Quest and Rift controllers; Thumb-rest wheel on the Play tab, off
  by default) has had a few headset tests. Touch, then push is hard to get right and picking with
  the game's wheel is slow to open; While touched with Weapon by direction works best so far, with one catch: it
  works from either thumb rest, so a thumb resting on the turn hand's rest (the right one, unless you swapped
  the sticks) while you walk makes the walking stick pick weapons instead (with Weapon by direction no wheel
  shows, so it feels like the stick stopped). Lift the thumb and the stick walks again. Weapon by direction follows the game's own wheel (the rocket launcher left, the heavy cannon right, and so on):
  **Weapon directions...** on the Play tab changes it. If nothing happens when you rest a thumb, your VR
  runtime may not report the thumb rest. Once the game's wheel is open it cannot be cancelled. Turn stick picks (standing) has not been tried
  in a headset yet, nor has the thumb rest's new touch handling (0.1.41: a touch counts at once, a short loss
  is forgiven).
- **A thumb rest as a button** (Quest and Rift controllers, in the controls editor) has not been tried in a
  headset yet. If nothing happens when you rest a thumb, your VR runtime may not report the thumb rest.
- **Touches as buttons** (A, B, X, Y, a stick, a trackpad or a trigger touched without pressing it, in the
  controls editor) have not been tried in a headset yet. If nothing happens when you touch one, your VR
  runtime may not report that touch. A press or hold on a touch can fire when you rest a finger there
  without thinking, and a press is on even while your thumb only brushes past, so Tap is the easiest start.
- **The overhead swing** (Gestures on the Play tab, off by default) has had little headset time. How hard you
  need to swing may change. A swing you did not mean still spends a Crucible charge, so turn it off if it fires by
  mistake.
- **Roll wrist** (Gestures on the Play tab, on by default): turning your gun hand over and back quickly switches
  the weapon mod. Up to 0.1.87 one quick roll one way was enough, so your arm turning inward as you turned around
  in your play space could switch it when you didn't mean it. Now it takes the whole thing: the hand turned over
  at least a quarter turn and straight back. If it still switches when you didn't mean it, or a roll you meant does
  nothing, please tell me what you were doing (you can turn it off there meanwhile).
- **Rumble by hand** (always on): the game does not say what a vibration is for, so the mod guesses from what you
  pressed in the last moments: a hit that lands late, or two things at once, can go to the wrong hand. Tell me if a
  vibration is on the wrong hand.
- **The meathook and glory kills with hand aim** have had little testing in a headset. Glory kills with hand aim
  pass a check on a headset simulator on my test PC (5 kills in each of the four Glory kills views). The meathook
  passes one there too: it locks onto the demon your gun points at, not the one you look at, and its lock mark
  (the small green hook on the demon) shows within a few frames of the gun getting there. The hook only fires
  once that mark is up, and the game is picky: the gun has to point within a few degrees of the demon's body,
  closer than 25 m. Point the gun (the aim dot) at the demon, wait for the green hook, then pull. If it still
  feels slow or the mark comes and goes, please tell me and send the log: it now notes when the game takes and
  drops the hook's target.
- **Jumping off climbable walls where you look** works on a Quest 3; other headsets are untried.
  While you hang on the wall the view is yours: the game no longer limits how far you can look to the side
  or down, and your gun follows your head there, not your hand. If it misbehaves, please tell me where.
  To grab the wall, point your gun at it (the game shows its Climb Wall prompt) and press melee, the right
  stick click; with head aim, look at it. If you'd rather look at the wall than point at it, set Melee aim with
  to Head on the Play tab. A dash at the wall (B) grabs it too, standing or in the air, as in the flat game;
  with hand aim the dash goes where the gun points, so point it at the wall. On my test PC's headset simulator the
  view stayed steady as the grab started and ended, and the jump off went where the head looked.
- **Piloting the Revenant** in Cultist Base: it turns with the stick, moves where you face and aims where
  your weapon hand points (where you look, with head aim). Its cannons and arms used to follow your hand, so
  pointing away from where you looked swung a cannon into the middle of the view and showed the inside of
  its shoulders. They now stay where the flat game shows them, wherever your hand points: I checked on my
  test PC that the cannons stay put, and that the rockets still land where your hand points, but not in a
  headset yet. They follow your head a frame late, so in a fast head turn they may trail the view a little;
  tell me if that feels wrong. On my test PC the Slayer's own arms don't move at all while you pilot,
  so I think the "Slayer's arm" seen in the view was the Revenant's cannon; if you still see the Slayer's
  arm, please tell me where you were looking and where your hands were.
- **Playing with a gamepad** (Motion controllers unticked on the Advanced tab): the recenter hold (both sticks
  pressed for 2 seconds; the game sees both clicks too, so the right one also melees), the comfort vignette
  (it follows your sticks), the Glory kills options, Room-scale and bHaptics now work as with motion
  controllers, and the weapon wheel shows straight ahead. They have been tried on a headset simulator with a
  virtual Xbox pad, not in a headset yet. Still missing with a gamepad: the in-headset screenshot (it needs
  the motion controllers), the vignette for a dash or for keyboard and mouse movement, and the equipment
  launcher on a bHaptics vest. The game's button prompts now show your pad's buttons with a gamepad; before they
  showed keyboard keys, like "[SPACE] TO DISMISS" on a tutorial popup that the pad closes with B (my test PC).

## Menus

- The menu panel is flat. It stays where it appeared until you look away from it for a second, then it
  comes back in front of you.
- The short menu with only Load Checkpoint and Exit, low on the left over a grey picture, is the game's
  death screen, not a pause menu. B and the Menu button don't close it, just as Escape doesn't in the flat
  game: point at Load Checkpoint and pull the trigger to go back to your last checkpoint. On my test PC,
  after a New Game the first demons killed the Slayer standing still, the screen showed in both eyes,
  and Load Checkpoint worked. The pause menu (Resume at the top) closes with B as anywhere else. Not tried
  in a headset yet.
- A prompt that comes up right after a cutscene or a load ("[A] TO DISMISS") sometimes could not be
  closed from the controllers in earlier versions. A, X and the jump button now send the Space it waits
  for there; this has not been tried in a headset yet (on my test PC the chainsaw's tutorial after its first
  pickup reads [A] TO DISMISS and A closes it). If one still won't close, bring the game's window
  to the front on your desktop (click its title bar or its taskbar button, or Alt+Tab to it) and press
  Space on the keyboard, then click **Export report...** after the session: the log now says which window
  was in front when the prompt came up.
- A few screens still name a keyboard key instead of a controller button: on Vive wands the tips about
  swapping the weapon mod (F), since a wand has no button for it. The settings' restore defaults and the
  save slots' delete used to name R, which no controller button sent; they now name X, and holding X does
  them as holding R did (a short press does nothing, and delete still asks you to confirm). Checked on my
  test PC (Steam and Game Pass versions), not in a headset yet. The custom weapon wheel screen now names Y for its reset to default, and Y
  does it. On Vive wands the
  Arsenal's customize weapon and equip mod now name the left trackpad click and the left Menu button,
  which do them (checked on my test PC with the wand's layout, not with real wands yet). The wall-climbing
  tutorial names your move stick (Left Stick Up, Left Stick Left and so on) instead of W, A, S and D.
  The mission-complete Rewards tab now reads "LS 1/2 RS" and the Dossier's weapon, Codex and challenge lists "LS" / "RS": push
  either stick left or right, or click the stick named, to turn them (in the Arsenal the right stick's
  click customizes the weapon wheel instead). The Arsenal's hints name X, Y and Right Stick Click, which do
  them; the Fortress's collectible viewer names the grips (LG / RG) that show the previous and next item;
  the loading screen's tips read "[LG] PREVIOUS | [RG] NEXT" and the grips change the tip.
- **In the weapon upgrade screen** the gun can ghost a little when you move your head (seen once in my
  headset, with DLSS). On my test PC the gun shows no ghost with TAA or DLSS, in either eye or in the flat
  game, so it may come from how the headset shows the menu; if you see it, please tell me your headset and
  your anti-aliasing setting.
- **The Fortress of Doom's old computer** (the beige PC by the big window in the Slayer's quarters) now works
  with the motion controllers: while it's up they act as a gamepad there. The left stick picks the file and
  walks in classic DOOM, the right stick turns, the right trigger fires, A selects (its prompts still name the
  keyboard: the stick is the arrow keys, A is Enter), and the Menu button closes it as before. In classic DOOM
  the Menu button opens classic DOOM's own menu; its Quit Game takes you back to the file list, and the Menu
  button closes the computer from there. Checked on my test PC (DOOM, Steam version; on the Game Pass version
  the file list, opening and closing, but not classic DOOM itself, which wasn't unlocked on that account), not
  in a headset yet. To
  open it, aim your weapon hand well down at it: it sits low, and a hand pointed ahead just punches.
- **The Fortress of Doom's outside and a black canister**: in a headset session in October some outside
  surfaces looked wrongly shaded, popping in with the angle, and a canister looked black. On my test PC I went
  back to the exact spots from that session: in this version the outside looks the same in both eyes and in
  the flat game, also while turning (the versions back then had a decal problem that fits, fixed since; with
  Foveated rendering on, the edges of the view are a little softer, as designed). The canister, a glass tank
  behind the long table in the room with the candles, is just as dark in the flat game: the game barely
  lights it, so in a headset it can look black. If something outside still changes as you turn, please tell
  me where. The displays in the Slayer's office looked ghosted in my headset (with DLSS); on my test PC their
  moving bars blur a little the same way in both eyes and in the flat game, with TAA and with DLSS.

## Moments VR doesn't handle yet

- **Rides the game moves you on** (trams, lifts, platforms that carry you): with the Vignette on (Play tab), the
  edges now darken while the game carries you, about as much as walking that fast with the stick would. The mod
  tells a ride by your body moving faster than your own running, jumping or dashing explains, so it needs no list of
  places. On my test PC that worked on the long elevator in Mars Core and the Cultist Base tram at the end of the
  mission, and fights, jumps, dashes, walking, running into walls and corners, running with the weapon wheel
  open and jump pads didn't count as rides. While you walk, only level carrying counts, so a lift moving under
  you while you walk isn't a ride until you stand still. The Doom Hunter Base tram gets no vignette: on my test
  PC your car never moves (the cars behind it do, when the coupling breaks), so the ride is what goes past
  outside, which the mod can't see. The jump into the Argent stream in Nekravol, the creature ride on the World
  Spear and the Titan carrying your platform in the Blood Swamps are cutscenes, so they go on the screen like any
  other (checked on my test PC); the Ion Catapult and the escape pod in Mars Core look like cutscenes too, from
  the game's files (I haven't got either going on my test PC yet). None of it has been tried in a headset. With the
  Vignette off nothing changes. If a ride makes you queasy, please tell me which.
- **Photo mode** is kept off in VR, now with Mono picked on the Advanced tab too. It isn't made for VR: when I
  let it through on my test PC (Steam version, both modes), the mod showed it like a menu, the view still turned
  with your head, and its third-person view put you behind your character. The mod no longer touches your own
  Photo mode setting for that. In 0.1.99 to 0.1.101 it switched that setting off while you played in VR, and the
  game also saved the off in a second spot in your profile the mod didn't cover, so after a VR session photo
  mode stayed off in the flat game too (I checked that over a real session on my test PC, Steam version). If you
  had Photo mode on and it's been off since, turn it back on in the game's Settings, Game. Now the mod keeps the
  game's own "photo mode allowed here" switch off instead, which the game never saves. On the same PC, with
  Photo mode on before, it was still on afterwards in the flat game after a normal quit, after the game was
  killed mid-session, and with Mono. On the Game Pass version, in Mono, photo mode stayed off too and a Photo
  mode turned on was still on in the next session.

## Launcher and settings

- **The comfort vignette** (Vignette on the Play tab) has been checked on a headset simulator, not yet
  in a headset; its strength may change. It darkens the edges while the sticks move or turn you, while you
  dash and while the game moves the camera itself (a glory kill, checked on my test PC). The Meathook pull
  now brings it up for the whole flight, like a jump pad, until your feet are down again. Before, only the moment
  the hook caught counted, so it came up briefly and sometimes barely at all. On my test PC, in this version, two
  pulls of about 9 metres each kept it at full until the landing about 0.7 seconds later (no headset yet). A jump pad now
  brings it up quickly and keeps it while the pad throws you, until you land (checked on my test PC with an e1m2
  pad), and a booster does the same (checked on my test PC with the one in e1m2). The Sentinel Hammer's slam
  brings it up too, as the slam throws you up, and keeps it until you land (checked on my test PC in Reclaimed
  Earth, standing and after a double jump). Rides the game carries you on bring it up too (above, Moments VR
  doesn't handle yet).
- **Use the headset's graphics card** (Advanced tab) is for a PC with two or more graphics cards where VR
  does not start because the game picked another card than the headset's. It is off by default and not
  yet tried on such a PC with a headset; please tell me if you need it and how it went.
- **Performance overlay** (Advanced tab) is new: it shows the game's own frame rate counter just above the top
  right corner of the HUD panel (Detailed adds the game's average, each eye's resolution and its HDR, ray tracing
  and DLSS settings). The number is the game's frames a second; each draws both eyes, so it is the one to watch
  when your headset's counter shows its full refresh rate (with Alternate eyes each frame draws one eye, so each
  eye gets a new picture at half that rate). I checked it on my test PC, not yet in a headset, so it may sit a little high or
  read small, more so at large render sizes; please tell me if it does. The game has no separate processor or
  graphics card time and no video memory figure; an Export report's log has those.
- **Not code-signed.** Windows SmartScreen may warn the first time (`INSTALL.md`).

## The DLC (The Ancient Gods, parts one and two)

- The DLC missions, the ARC Carrier and the Master Levels are single-player and allowed, but they have
  only had a short check. Things to watch: swimming (you swim and dash where you look, also under hand
  aim), the Sentinel Hammer (on the Crucible button, the left stick
  click), the DLC's in-mission videos, and underwater scenes in both eyes. On my test PC, in this version,
  both eyes showed the same underwater scene, tint and fog while swimming in Atlantica, and four Hammer slams
  in Reclaimed Earth worked standing and in the air. Holding both sticks pressed for 2 seconds recenters, so a
  very long Hammer and Blood Punch together can cancel both.
- A red overlay with light rays sometimes showed as a rectangle in the middle of the view instead of
  covering the whole screen (an early headset session, in September). On my test PC, in this version, being hit
  down to low health in The Ancient Gods part two showed no red sheet over the view or the HUD, and the
  Hammer's red glow during a slam showed no rectangle either. If you still see it, please tell me where.

## Multiplayer and online features

- By design the mod switches itself off in BATTLEMODE and any online mode, and the launcher refuses
  multiplayer arguments. Accepting a Steam invite while playing in VR also switches VR off for the rest
  of that session (restart from the launcher). The real invite path has not been tested with a second
  account.
- EternalVR does not modify any game file; it only changes the running game while it is started from the
  EternalVR launcher. I know of no bans for single-player mods in DOOM Eternal, and id's own mod support
  only turns multiplayer and achievements off. A signed-in check on Steam and Game Pass found no sign that
  the game's online side (Events, challenges, the account link) reacts to the mod, but the server's side
  can't be seen from the PC. To be safe, don't use EternalVR to earn Event or challenge progress, and
  never try to play online with it.
