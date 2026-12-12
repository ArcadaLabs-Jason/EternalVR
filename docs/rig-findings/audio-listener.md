# Audio listener: does the sound follow the real head? (ROADMAP M5, R10 section 5)

2026-11-23, the test PC (OpenXR simulator, no headset), DOOM Eternal build 25216728, the layer at 0.1.103 plus the
`audio-listener` branch (a read-only watch and a roll for the test head sway; nothing that changes the game). Tags:
[rig] measured on the test PC, [log] read from the layer's log, [static] read from the game's code, [code] read from
the layer's code, [inferred] reasoned from those.

## Result

**The game's audio listener already follows the rendered head: yaw, pitch, roll and room-scale position, in Stereo
(the default) and in Mono.** Every listener update of player 0 in 8 runs (74,232 in all; about 7,200 per 80 s in
Stereo, 16,200 in Mono) carried the head view the camera hook had written last, read from the very `renderView_t`
it wrote, never an older head view and never the game's own (body) view [rig, log]. With the body still and the
simulated head swaying 90 degrees of yaw, 20 of pitch and 30 of roll, the listener left the body's view by up to
the sway (90.0 / 37.2 / 30.0 degrees) and the head view by 0.0 degrees and 0.000 m [rig, log]. With body follow
off, the listener sat 0.300 m from the game's eye, the test head offset, in Stereo and in Mono [rig, log]. Nothing
needs building: the REFramework-style swap around the listener update (R10 section 5) would write the same values
the engine already reads.

**Why** [static, code]. The engine's listener job (RVA 0x43A1F0, registered in the frame-job table right after
`idCommonLocal::Frame`) calls `idSoundWorld2ManagerLocal::SetListener` (vtable 0x2ECB480 + 0x40, RVA 0x1D9F110) for
each valid local player with `gameFrameReturn_t.players[i].view.vieworg` and `.viewaxis` (frame block +0x3664 and
+0x3670, i x 0xA00) (`input-aim.md` section 4). That is the render view the layer's camera hook rewrites at the
build point (RVA 0x6A31B7, `engine-facts.md` 4.2): the head-composed axis (`composeHeadAxis`, so the HMD's yaw,
pitch and roll) and the eye moved by the clamped, collision-checked head offset (`presenter_head.cpp`). The job
runs after the game frame has built that view, and Route S keeps the centre head in `players[0].view` (the eyes are
offset from it later, in the per-eye hook), so Stereo and Mono give the listener the same centre-head pose.
SetListener queues message 10 {position, forward = axis row 0, up = axis row 2} for the sound thread, which hands
it to Wwise `SetPosition` (RVA 0x1EC4B40) with y and z swapped [static].

**Ordering** [rig, log]: the camera hook's write comes before the listener update in the same frame: 0 of 74,232
listener calls took an older head view or the game's own view, and every one read the block the newest write
went into.

## The measurement

`ETERNALVR_TEST_LISTENER=1` (`src/vkcore/listener_watch.*`, rig tests only) puts a read-only mid hook at the
listener job's SetListener call (RVA 0x43A29E, where r8 = &vieworg and r9 = &viewaxis; signature from RVA 0x43A27A,
checked for one match and for the two displacements one `renderView_t` apart). For player 0 it compares the 12
floats with the last 4 head views the camera hook wrote (and the game's own view under each), kept by
`listener_watch::noteHeadView` at the end of the camera hook; the comparison is `src/vkcore/listener_match.*`,
unit-tested (`tests/vkcore/listener_match_tests.cpp`). Every 10 s:

```
listener: since the last line, 900 call(s): the head view written last 900, an older head view 0, the game's own
view 0, neither 0; read from the written block 900; from the body up to yaw 90.0, pitch 37.2, roll 0.0 deg,
0.300 m; from the head view up to yaw 0.0, pitch 0.0, roll 0.0 deg, 0.000 m; s_panningRule 0
```

The head is moved by the layer's test sway (`ETERNALVR_TEST_HEAD_SWAY=yaw,pitch,period[,base[,tilt[,roll]]]`; the
roll is new on this branch, `xr_math::headRollSway`, unit-tested) and a 0.3 m test offset to the right
(`ETERNALVR_TEST_HEAD_OFFSET=0.3,0,0`); nothing turns the body (no stick input; hand aim). Each run goes through the
launcher's own session path (`--launch`) with the simulator, `+map e1m2_battle`, 60 s in play after the first head
view.

## Runs

| Run | Mode, options | Calls per 10 s | Head view written last / older / game's own / neither | From the body: yaw, pitch, roll (max) | From the body: metres | From the head view |
|---|---|---|---|---|---|---|
| `b1-stereo` | Stereo, defaults (body follow on), sway 90,20,6 | 855 to 938 | 7,179 / 0 / 0 / 0 | 90.0, 37.2, 0.0 | 0.391 in the first 10 s, then 0.015 | 0.0 deg, 0.000 m |
| `b1-mono` | Mono, defaults, sway 90,20,6 | 1,953 to 2,076 | 16,208 / 0 / 0 / 0 | 90.0, 37.2, 0.0 | 0.391, then 0.016 | 0.0 deg, 0.000 m |
| `b1-stereo-nofollow` | as `b1-stereo` (its body-follow variable was overridden by the launcher's own setting) | 887 to 900 | 7,173 / 0 / 0 / 0 | 90.0, 37.2, 0.7 | 0.391, then 0.015 | 0.0 deg, 0.000 m |
| `b2-stereo-nofollow` | Stereo, body follow off (launcher.ini) | 900 to 932 | 7,232 / 0 / 0 / 0 | 90.0, 37.2, 0.0 | 0.391, then **0.300** | 0.0 deg, 0.000 m |
| `b2-stereo-latelatch` | Stereo, "Fresher head turn" on | 893 to 900 | 7,189 / 0 / 0 / 0 | 90.0, 37.2, 0.0 | 0.391, then 0.015 | 0.0 deg, 0.000 m |
| `b3-showpaths` | Stereo, sway 90,0,6, `+s_showPaths 1`, eye captures | 882 to 901 | 5,382 / 0 / 0 / 0 | 90.0, 17.2, 0.7 | 0.250, then 0.000 | 0.0 deg, 0.000 m |
| `b4-stereo-roll` | Stereo, defaults, sway 90,20,6 with 30 of roll | 899 to 900 | 7,198 / 0 / 0 / 0 | 90.0, 37.2, **30.0** | 0.391, then 0.015 | 0.0 deg, 0.000 m |
| `b4-mono-roll-nofollow` | Mono, body follow off, the same sway | 1,990 to 2,112 | 16,671 / 0 / 0 / 0 | 90.0, 37.2, **30.0** | 0.391, then **0.300** | 0.0 deg, 0.000 m |

Reading the numbers:

- The yaw gap reaches the sway's full 90 degrees: the listener turns with the head while the body stands still.
- The pitch gap is the 20-degree sway plus about 17 degrees the head already looked away from the game's own pitch
  at spawn (`b3-showpaths`, without pitch sway, shows the 17.2 alone).
- 0.391 m in each first window is the head offset before the room is anchored: (0.30, 0.25) m, the test offset plus
  the standing height above the game's eye. Once anchored, body follow (on by default) walks the body after the
  head, so only 0.015 m stays between the listener and the game's eye; with body follow off the full 0.300 m stays.
  Either way the listener sits where the rendered head is (0.000 m from the head view).
- With "Fresher head turn" on, the drawn view takes a head located again at the render latch (4.3 to 5.4 ms later,
  0.27 to 0.33 degrees on average, at most 1.86, from the late latch's own 10 s line); the listener keeps the camera
  hook's head, which is that much older. For sound this is far below anything audible [inferred].

Not measured here: an audio pan test (loopback energy left against right) was not needed once the listener's input
was matched value for value, and the sound thread's and Wwise's handling after SetListener is static analysis only.

## The cases where the view keeps the game's pose

The listener takes whatever the frame's `players[0].view` holds, so in every case it follows what the view does
[code, static]: where the camera hook leaves the game's view (cutscenes and glory kills on the flat screen, the
frames before tracking is ready, the multiplayer guard tripped, a view axis that fails the orthonormal check) the
listener has the game's camera, as the eyes do; where the view is head-tracked (play, the game driving the camera
in a forced view, a piloted demon, immersive cutscenes) the listener has that head view. No run here entered a
flat-screen case, so the "game's own view" and "neither" counts were 0 throughout; those cases are [code] only.
Menus that set a GUI listener use the second SetListener caller (RVA 0x1751190, the dialog screens), not this job.

## `s_showPaths 1` (the ROADMAP box's own check)

`+s_showPaths 1` on the command line (`b3-showpaths`), with eye pairs captured every 90 pairs while the head swayed:
no path overlay was visible in the sampled captures [rig]. Whether the retail build draws the debug lines at all is
not known (its reader is the debug path RVA 0x1D82590 [static]); the overlay could not be used, so the box's check
as written did not run. The scripted watch above replaces it.

## `s_panningRule` (not changed)

`s_panningRule` ("0 is for speakers, 1 for headphones. only applies to stereo output", default 0) is the Audio
menu's **Speaker Configuration** (Speakers / Headphones) [static]: the cvar object (RVA 0x6B48CB0) is read by the
Audio menu's builder right after the `#str_code_settings_audio_speaker_configuration_value_speakers` /
`_headphones` strings, and it sits in the profile's list of saved cvars beside the Audio volumes
(RVA 0x141FF19). On the test PC it reads **0 (Speakers)** in every run [rig, log]. The layer does not write it; a
player on headphones can pick Headphones in the game's own menu. Its registration does not have the form the
layer's cvar locator reads (`cvars: s_panningRule registered 0 time(s); left alone` for an
`ETERNALVR_DEBUG_CVARS` read), so the watch finds it through the profile list instead.

## Files

- `src/vkcore/listener_watch.*`: the hook (off unless `ETERNALVR_TEST_LISTENER=1`), installed with the camera hook.
- `src/vkcore/listener_match.*`, `tests/vkcore/listener_match_tests.cpp`: the comparison and the line.
- `src/xr_math/head_aim.*` (`headRollSway`), `tests/xr_math/head_aim_tests.cpp`: the roll sway.
- Evidence (logs, run notes, captures) is kept with the rig runs, under the run names above.
