# Presenter record

What the presenter (docs/ARCHITECTURE.md section 6) was measured to do on the test PCs, part by part. Labels:
[log] the layer's log, [rig] measured from a run's files, [code] read in the code, [inferred] reasoning not checked.

## Depth

The depth layer (`ETERNALVR_DEPTH_LAYER=1`, the launcher's "Depth for headset smoothing (experimental)", off by
default; docs/ARCHITECTURE.md section 6 "Depth", T-231). Runs on the second test PC (RTX 3080 Ti, OpenXR-Simulator,
Steam build 25216728, Route S stereo, e1m2's start, the QA suite's set-up: per-eye TAA, 1280 x 720 per eye unless
noted), 2026-11-11, QA runs `r1` to `r6`; after the review fixes (planes per tick, the queue hold, the read-back of
the depth swapchain image, the refusal and timeout fall-backs) runs `f1` to `f7` the same evening.

### What the runtime offers and takes

- OpenXR-Simulator lists `XR_KHR_composition_layer_depth` (version 1) and offers D3D12 swapchain formats 29 28 91 87
  10 2 24 20 40 45 55: `D32_FLOAT` (40), `D32_FLOAT_S8X24_UINT` (20), `D24_UNORM_S8_UINT` (45) and `D16_UNORM` (55)
  among them [log]. T-110's note that the simulator has no depth layers is out of date for the build on this PC.
- The layer takes `D32_FLOAT`; the simulator makes the depth swapchain's images `R32_TYPELESS` (39) with
  `ALLOW_DEPTH_STENCIL`, 3 images, and their copyable footprint has the shared buffers' row pitch [log].
- Every headset frame of a head-tracked image carries both views' depth after the first image (899 to 901 of 899 to
  901 projection frames a 10 s line, repeats included) and `xrEndFrame` never failed [log]. The simulator composes
  colour only: it takes the depth but does not reproject with it, so how a runtime uses it is not seen here
  [inferred from its documentation and output].
- The VDXR runtime on this PC also lists the extension (no headset connected) [rig, a loader query]; Meta's and
  SteamVR's runtimes are not installed here.

### The game's depth

- `_upscaledOpaqueDepth` is `D32_SFLOAT_S8_UINT` at the output size (1280 x 720 in the suite, 2048 x 2208 with the
  render size set), made with `SAMPLED | DEPTH_STENCIL_ATTACHMENT` (so nothing is added at its creation) and
  concurrent over the graphics and async compute families; at each present it is in `SHADER_READ_ONLY_OPTIMAL`, last
  moved by a submit on queue family 0, so the shader reads it in place with no layout change [log].
- With DLSS Quality per eye the eyes render at 853 x 480 and `_upscaledOpaqueDepth` stays 1280 x 720, with the same
  scene in it (`depth-layer-dlss`) [log, rig].
- The eyes' depth row is the engine's (m10 -1.0000074, m11 -0.06): near plane 0.06 units, far plane 8118 units at
  the map's start and 31457 later (the far plane follows the map; the float row holds it only to a few per cent)
  [log]. The stored value is reversed: 0 for the sky, near 1 for the first-person models.
- Read back (`ETERNALVR_TEST_DEPTH_READBACK`, every 8th texel, world size 1) in the hall at e1m2's start, both eyes
  [log]: 7.0% at depth 0 (the sky and the skybox's distant city through the arch), 19% (eye L) and 26% (eye R) at
  the nearest value (the arms and the gun, written at 0.25 m), the rest from 0.25 m to about 4000 m, median 3.6 m,
  the image centre 12.8 m in eye L (the far wall through the arch) and 0.25 m in eye R (its gun). The eyes hold the
  same value in 8% of the texels outside the sky. As images the depth matches the eye images of the same run: the
  arch, the floor's falling distance, the gun and the arm in each eye's own place [rig: `r4-pgm`, the PGM read-backs
  beside the XR shot]. Unit scale 1 holds: a hall of a few metres reads a few metres at world size 1.
- The planted fault (`ETERNALVR_TEST_DEPTH_FAULT=1`, eye R's copy also into eye L's half) reads 100.0% equal in
  every read-back and fails the QA check; without it 7.9% to 8.5% [log: `r6-fault`, `r1` to `r5`].

### What it costs

The Vulkan copy's GPU time is timestamped in its own command buffer (from the end of the eye's colour copy to the end
of the depth shader); the rest from A/B runs of the same map, 2048 x 2208 per eye, `ETERNALVR_GPU_TIMING=1`, 60 s
each (`r5-cost`: `baseline` off, `depth-layer` on with the 10 s read-back) [log]:

| | Off | On |
|---|---|---|
| The depth shader, per eye | none | 0.059 to 0.064 ms average (1.3 to 1.7 ms longest, rare) |
| The game's stereo tick, GPU busy (the game's own submits) | 12.24 to 12.39 ms | 12.44 to 12.57 ms |
| Game ticks a second (the game held to the headset, CPU-bound at about 16 ms) | 62.1 to 62.8 | 61.9 to 62.4 |
| The XR worker's wait for its D3D12 copy | 0.86 to 0.90 ms | 1.02 to 1.06 ms (12 ms longest: the 10 s read-back's 34.5 MiB copy) |
| The process's local video memory | 9077 MB | 9447 MB |

So about 0.12 ms of GPU time a stereo tick for the two shaders, about 0.15 ms more on the XR worker's D3D12 copy
(both eyes' depth, 34.5 MiB a slot), and 4 shared buffers of 34.5 MiB (138 MiB) plus the runtime's 3 depth images
(about 104 MiB, in the simulator's case inside the game's process). The rest of the 370 MB measured, and the 0.2 ms
of the game's own GPU time, are within what two runs differ by or not explained by these runs [inferred]. At
1280 x 720 per eye the shader takes 0.017 to 0.023 ms. Off, the layer makes nothing and records nothing: one start-up
line (`depth layer off (ETERNALVR_DEPTH_LAYER is not on); the runtime lists ...`) in each off scenario of `r2` [log].

### After the review fixes (`f1` to `f7`)

- The read-back now copies the depth swapchain's image itself (after the layer's copy into it, as the runtime gets
  it): the same numbers as the shared buffer's (7.0% sky, 19% and 26% at the clamp, median 3.6 m, 7.9% equal),
  in TAA, DLSS Quality and with per-eye TAA off (the game's own `r_antialiasing 1`) [log: `f1`, `f5`].
- The source's layout at every copy: shader read-only in all 1262 to 1272 copies a 10 s line, in all three modes;
  never depth read-only or the attachment layout, so the layout change is never used on this PC [log: `f1`, `f5`].
- The queue hold: the game's next submit on its other queues waits for each depth copy, about 3 waits per copy
  (3700 a 10 s line). At 2048 x 2208 per eye, A/B against `baseline` (`f6-cost`, 60 s each) [log]:

  | | Off | On (with the hold) |
  |---|---|---|
  | The depth shader, per eye | none | 0.055 to 0.059 ms |
  | The game's stereo tick, GPU busy | 12.17 to 12.34 ms | 12.35 to 12.53 ms |
  | Async compute (family 2) GPU busy a frame | 1.25 to 1.30 ms | 1.45 to 1.59 ms |
  | Game ticks a second | 62.1 to 62.5 | 61.4 to 62.0 |
  | The XR worker's wait for its D3D12 copy | 0.85 to 0.91 ms | 1.00 to 1.02 ms |
  | Local video memory | 9061 MB | 9445 MB |

  The same as without the hold (`r5-cost`) within what runs differ by; the async compute queue's busy time takes the
  waits (about 0.2 ms a frame). On this PC the game presents from queue family 0 (graphics), so the waits fall on
  its other queues; where it presents from its compute queue (a level on the first test PC) they fall on the
  graphics queue, which is not measured here.
- A refusal: `ETERNALVR_TEST_DEPTH_REFUSE=1` (minDepth 1 above maxDepth 0, which the extension forbids) is taken by
  the simulator without an error, so it does not validate depth infos [log: `f2-refuse1`]. With `=fake` the first
  frame with depth is taken as refused: `xrEndFrame failed (-1) on a frame with depth`, `the runtime refused the
  depth layer; the depth layer is off for this game`, and the headset's frames go on head-tracked without depth (900
  frames a 10 s line, 6750 of 7201 head-tracked by the end) [log: `f3-refusefake`].
- Alternate eyes on Auto with the layer on: `depth layer off (not with alternate eyes, on or auto)`; the game
  switched to alternating 7 s in (one eye per tick, 84 to 89 ticks a second) and no depth was copied or submitted
  [log: `f4-altauto`].
- Off: baseline, foveation-eyes, hud-stall and pickup-camera pass with one start-up line of the layer [log: `f7-off`].

- The game asks the layer for `vkQueueSubmit2` 0.9 s after start (the device's set-up), which the layer does not
  hook (logged once since the third review round). Its frames' submits reach the `vkQueueSubmit` hook: the layout
  tracker follows `_upscaledOpaqueDepth` through them and the queue hold adds about 3700 waits a 10 s line there.
  Whether some submit goes through `vkQueueSubmit2` is not checked [log: `g1-final`; the rest inferred].

### Not checked here

A headset; VDXR, Meta Link and SteamVR taking and using the depth (whether their reprojection looks better or warps
at edges); the D3D12 debug layer over the copy (with `ETERNALVR_D3D12_DEBUG=1` the presenter's device could not be
made on this PC, 0x887A0007, after the Graphics Tools were installed, so VR did not start in that run); the Vulkan
validation layer over the copy; a runtime that really refuses depth; the `D32_FLOAT_S8X24_UINT` fallback; the queue
hold where the game presents from its compute queue; whether `_upscaledOpaqueDepth` is written in every frame of
every mode (it is the output size in all three modes tried, and its contents match the eye images in TAA and DLSS);
a ring rebuild (a window size change) with the layer on; AMD and Intel GPUs.

## Head-tracked mono (M3, T-111; 2026-11-22)

The ROADMAP's M3 presenter record: the copies, the fence waits, the pose age against (pipeline depth + 1) periods,
the time blocked in `xrWaitFrame`, the interop copies against their 1.0 ms budget (T-040, T-075). One run on the
second test PC (RTX 3080 Ti, OpenXR-Simulator at 90 Hz, Steam build 25216728, head-tracked mono, 1280 x 720,
e1m2's start, the game held to the headset as the launcher's default, `ETERNALVR_PACE=headset`), with
`ETERNALVR_GPU_TIMING=1`, `ETERNALVR_CPU_TIMING=1` and `ETERNALVR_TEST_COPY_GPU=1`; the box-run branch on `16da85c7`;
run `20261122-141521-presenter-m3`, 65 s in play. HAGS on (the driver's default, as in `perf-targets.md`). The
numbers are the layer's 10 s lines in play (the first two windows hold the map load) and the frames CSV after its
first 1,000 head-tracked frames (5,522 frames) [log, rig].

| What | In play | |
|---|---|---|
| Rates | the game 90.0 presents and ticks a second, XR 90.0 frames, 89.7 to 90.0 new images | |
| Vulkan copy (the present hook's copy into the shared ring), GPU | 0.01 ms per present (p99 0.01, max 0.04) | `copy-gpu:` |
| D3D12 copy (the ring into the headset's image), GPU | 0.01 ms per new image | `copy-gpu:` |
| The interop copies together, GPU | 0.020 to 0.034 ms per new headset image, against the 1.0 ms budget | at 1280 x 720, not Quest 3 size |
| The XR worker's wait for its copy (fence and copy, CPU) | the copy 1.16 to 1.22 ms mean, p99 3.3 to 3.9 ms; the GPU fence 0.05 to 0.06 ms mean, p99 1.7 to 1.9 ms | `latency: headset` |
| Blocked in `xrWaitFrame` | 5.5 to 5.6 ms mean, p99 6.4 ms | `latency: headset`, "in it" |
| Pose age (T-111) | mean 24.6 ms, p50 24.3, p95 27.4, p99 29.9, max 48.0 | frames CSV; the 10 s lines' p99 28.9 to 35.6 ms |
| Pipeline depth (engine-facts.md section 7b) | 1 game frame | |
| The bound: (depth + 1) periods at 90 Hz | 22.2 ms | |

**That run was not the default, and its pose age was measured past T-111's end** (measured again the same
evening). Head-tracked mono runs unpaced by default: the launcher sets `ETERNALVR_PACE=headset` in stereo only
(`LaunchPlan.cs`), so the run above held mono as players never run it. And the layer's pose age (the frames table, the
`gpu:` and `xr:` lines) ends at the return of `xrEndFrame`, which on the simulator itself takes 2.7 to 3.5 ms;
T-111 ends it at the call. See "Pose age, measured again" below: in the default configuration the box passes.

Not measured here: frames in GPU flight after the present (the frame loop's box), Quest 3 size, a headset runtime.

## Pose age, measured again (M3, T-111; 2026-11-22)

Three questions: is the bound wrong for this set-up (the period the runtime reports), is the measurement off, or is
there extra latency in our path. Since this change the layer writes a `pose:` line every 10 s
(`features/pacing/pose_timing.*`, unit-tested): the pose age to the `xrEndFrame` call (T-111) and to its return,
its p99 in display periods and against (1 + 1) periods of the period the runtime reports, the time from the pose's
sample to the predicted display time of the frame that showed it, and the runtime's prediction horizon (that
predicted display time less `xrWaitFrame`'s return), through `xrConvertWin32PerformanceCounterToTimeKHR` (one
conversion a 10 s window; every frame's times from counter deltas, so the worker adds no runtime call a frame). With
`ETERNALVR_TEST_LATENCY_CSV=1` the release-to-present table splits each image's time from the head's location to
the `xrEndFrame` call. Runs on the test PC (RTX 3080 Ti, OpenXR-Simulator, e1m2's start, 1280 x 720, 65 s each, GPU,
CPU and copy timing on, HAGS on): `pa-*` (`20261122-175942` to `-180702`) and `pb-*` (`20261122-181129` to
`-181624`) [rig, log].

- **(a) The period: not the cause.** The simulator reports 11.11 ms in every frame (90 Hz), and its horizon is
  exactly one period, 11.11 ms, every frame. The bound in its own period is 22.2 ms.
- **(b) The measurement: 2.7 to 3.5 ms of it.** The older lines end at `xrEndFrame`'s return and so carry the
  runtime's own time inside it (2.78 ms average in head-tracked mono, 2.70 in stereo, 3.5 with the game held).
- **(c) Our path: the hold.** Per image, from the latency table (ms, mean / p50 / p99):

| Run | Head located to released | Released to hand-over (the game's render) | Hand-over to the headset frame's choice | Choice to the `xrEndFrame` call | Pose age to the call (T-111) |
|---|---|---|---|---|---|
| Mono, default (not held), `pb-mono-default` | 3.11 / 3.07 / 4.05 | 4.88 / 4.81 / 5.94 | 2.94 / 3.31 / 5.15 | 1.76 / 1.93 / 4.52 | 12.69 / 11.88 / **17.38** |
| Mono, held, `pb-mono-held` | 9.03 / 9.20 / 9.47 | 5.31 / 5.02 / 9.54 | 5.79 / 6.09 / 6.63 | 1.41 / 1.23 / 4.35 | 21.54 / 21.51 / **25.00** |
| Stereo, default (held), `pb-stereo-default` | 5.70 / 5.64 / 6.64 | 15.16 / 15.06 / 16.66 | 2.65 / 2.57 / 3.38 | 0.51 / 0.49 / 0.91 | 24.01 / 23.90 / **26.05** |

  Held, the engine's frontend builds the next game frame (and the camera hook locates the head) as soon as the render
  thread is released, then waits for the render thread's next release: the head is located 9 ms before its frame's
  render starts instead of 3, and the finished image then waits 6 ms for the next headset frame instead of 3. Held
  mono therefore runs at (one period from the depth) + (one period from release to the choice) + the submission:
  about 21.5 ms, p99 25 ms. In Stereo on the test PC the game draws a pair in 15.2 ms, longer than the 11.1 ms period
  (64 pairs a second), so the bound in display periods cannot hold whatever the pacing; unheld stereo was worse,
  27.9 ms p50 (`pa-stereo-off`).

**The M3 check in its own configuration** (head-tracked mono as the launcher starts it, not held; `pb-mono-default`,
4 windows in play): p99 pose age to the `xrEndFrame` call 16.98 to 17.89 ms against 22.22 ms, 0 to 4 frames of
about 897 over it per window; to the return 20.55 to 22.98 ms; the runtime's horizon 11.11 ms logged beside it.
The rest of the record from the same run: the game at 201 frames a second, XR 89.7; the interop copies 0.035 ms of
GPU per image (budget 1.0 ms; Vulkan copy 0.01 ms, D3D12 copy 0.01 ms); the XR worker's copy wait 1.05 ms mean
(p99 4.5), the GPU fence p99 3.3 ms; blocked in `xrWaitFrame` 6.27 ms per frame on average (2.73 ms mean for the
frame that shows a new image); HAGS on.

**What would take the held time back, not changed here** (pacing defaults stay as they are; the savings are
[inferred] from the table above):
1. Locate the head again when the render thread is released (a late latch of the head for the render view), so the
   frontend's wait no longer ages it: about 6 ms off held mono's pose age (9.0 to about 3 ms), about 2.6 ms off
   stereo's (5.7 to about 3). A larger change: the game frame's own view (head aim, the body) was built from the
   earlier pose. Built since as the opt-in late latch (`ETERNALVR_LATE_LATCH=1`, `late-latch.md`): the render's
   first latch comes 0.1 ms after the release, and the measured gain is larger than estimated here in held mono.
2. Release the held game later than the headset frame's choice by part of the 6 ms slack: up to about 4 ms off held
   mono, but the slack's p1 is 1.4 ms (some images already come in with little margin), so a fixed delay would make
   frames late; it would need its own measurement first. In Stereo on the test PC there is no slack to give (2.6 ms).
The pose lead already predicts the pose to its frame's display time (`display_minus_pose_time_ms` about 0), so what a
player sees from these milliseconds is prediction error, not delay.

## The UI image join (code reading)

How the game's GUI target reaches the headset next to the eyes' images (on by default in Route S stereo, `ETERNALVR_UI_LAYER` decides either way; the UI layer's
quad, docs/ARCHITECTURE.md section 6). Labels: [code] only; no run was made for this entry.

- Each ring slot owns, besides its eye image, a shared GUI image: a D3D12 committed resource (`R8G8B8A8_UNORM`,
  the game's output size, shared handle) imported into Vulkan as a transfer-destination image
  (`createUiImages`, `importUiImage` in `src/vkcore/presenter_ui.cpp`). If one cannot be made the layer logs
  `ui: the shared GUI images ... could not be made` and the UI layer is off for the session.
- `recordUiCopy` (same file) runs in the present hook, on the render thread under the presenter's mutex, in the
  command buffer that copies the eye image (`presenter_copy_record.cpp`), for a mono frame or eye L only (eye R
  keeps the pair's; a copy that is not for the GUI leaves `slot.ui.written` false). It reads the GUI target the
  game draws (`ui_engine::readTarget`), looks it up in the Vulkan image tracker (record, layout, last queue
  family) and checks it (`ui_layer::checkTarget`, plus its size against the shared image's); a target that fails
  is counted (`uiNotCaptured`, the last reason in the 10 s `ui:` line) and the slot carries no GUI image.
- On a pass it records a barrier pair (the target to transfer-source in the layout the game's tracking has it,
  the shared image from undefined to transfer-destination, handed over from the external queue family), the copy,
  and the barriers back (the target to its layout, the shared image to general and to the external family).
  Under hand aim the game's crosshair square, the centre of the target, is left out of the copy
  (`copyRegionsWithoutCentre`: the image is cleared first when the copy is in several regions) unless a menu or a
  full-screen backdrop is up or the crosshair hold is confirmed; the reticle quad marks the hand's ray instead.
- The same command buffer also records, from the same target: the menu's panel for the desktop window
  (`mirror.keepPanel`), the backdrop test's and the weapon wheel's reads, and the GUI capture's buffer copy.
- The XR worker then takes the slot (`presenter_frame.cpp`): when `slot.ui.written`, it acquires the UI swapchain
  image and copies the shared image into it with a D3D12 copy (`recordUiXrCopy`, `presenter_ui_xr.cpp`), outside
  menus through the wash filter first (`ui_wash`), and the HUD markers' image is drawn from it; the quad layer
  then shows that image. A slot without a GUI image goes without one (no UI copy for that frame).
