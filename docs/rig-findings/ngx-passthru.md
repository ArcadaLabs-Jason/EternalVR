# NGX's own work passing through the layer untouched (T-033)

The ROADMAP's M9 box "Per-eye DLSS 4.x" had one clause with no check of its own: "NGX's own work passes through our
layer untouched (T-033)". This page records the check built for it, what it proves and what it found.

Evidence tags: **[rig]** measured on the test PC, **[log]** read in the layer's log, **[code]** read in the code,
**[inferred]** what those imply.

## 1. Answer

With DLSS Quality per eye and foveation Balanced, on the game's own DLSS (2.3) and on NVIDIA's 310.9.16 (preset K)
as the launcher passes it, every call NGX made through a function the layer hooks reached the next layer exactly
once, with the same arguments, and came back to NGX with the same outputs and result: 123,000 to 135,000 calls
in each 45 s run, none changed, and the layer made no call of its own inside NGX [rig, log]. NGX's calls came from
`nvngx_dlss.dll` (none from the driver's `_nvngx.dll` through a hooked function), and that module made no hooked
call outside NGX's calls; NGX got exactly the evaluations the game asked for, eye R's on eye R's feature [rig, log].
The same held through NGX's releases and the creates after them (eye R's first feature made to fail, so the game
falls back to TAA and back) [rig, log]. A planted fault (the UI layer's barrier hook widening the barriers NGX
records) is found at every one of NGX's barriers in both eyes' evaluations and in both features' creates, and fails
the QA scenario; so does a planted gap in the scopes (none around the evaluations), whose calls are all found as
`nvngx_dlss.dll`'s outside NGX's calls [rig, log].

| Function NGX called through a hook | The hook it passed (in this configuration) | Calls in a 45 s run (game's DLL / 310.9.16) |
|---|---|---|
| `vkCmdPipelineBarrier` | the UI layer's barrier hook (layout tracking) | about 20 per evaluation: 123,181 / 133,640 |
| `vkAllocateMemory` | the stall watch | 93 / 27 |
| `vkCreateImage` | the UI layer's image hook (the one that adds usage to its candidates) | 16 / 14 |
| `vkCreateImageView` | foveation's image view hook (`vrs_gui`) | 16 / 14 |
| `vkCreateComputePipelines` | the stall watch | 1 / 1 |
| `vkCreateShaderModule` | the SSR fade patch | 1 / 1 |

Everything else NGX calls is not hooked by the layer and goes to the next layer's own function, untouched by
construction [code].

T-033 has the "inside NGX" flag make every intercept pass through. The hooks already do, so the layer does not
turn them off inside NGX: that would put a test of the flag in every hook in every build, and would hide a hook that
touched NGX's work instead of finding it. The flag is the check's alone, behind its test switch, and the QA scenario
is the guard: run it when a device hook is added or changes what it picks.

## 2. What could touch NGX's work [code]

The game links NGX's core statically; the DLSS DLL (`nvngx_dlss.dll`) and the driver's part (`_nvngx.dll`) are
handed the game's instance and device and get their Vulkan functions through the loader, so a call NGX makes to a
function the layer hooks runs through the layer's hooks for the game's device (`findDeviceHook`): the stall watch,
CPU and GPU timing, the UI layer, the shader dump, the SSR fade patch, foveation's hooks (`vrs_nv`, `vrs_khr`,
`vrs_gui` and its command buffer hooks), the command-buffer check, and the layer's own device, queue and swapchain
entry points. Several of them change what passes through for the game's own work: the UI layer's image hook adds
usage flags to the images that may be the GUI target, a motion target or a scene depth; the SSR fade patch rewrites
one shader; foveation binds rate images and changes pipelines and render passes; the depth layer adds waits to
submits. Each picks the game's objects by what they look like (sizes, formats, shader hashes, render passes), so an
NGX image or shader that looked like one would be touched too. The per-eye detour (`taa_ngx.cpp`) sends eye R's
evaluations to eye R's own feature and raises `Reset` when the per-eye hook resets: that is the layer's documented
use of NGX's API, not a change to the work NGX records. The stereo hooks are detours of the game's own renderer
code, which NGX does not call; the copy paths record on the layer's own command buffers.

## 3. The check [code]

The plan (`dlss-resets.md` section 8) was a test line in each of about ten hook files counting whether that hook
changed anything under an "inside NGX" flag. That relies on each hook reporting its own changes correctly, the very
thing in doubt, and misses a hook added later. The check built instead watches the whole chain from its two ends,
with no line in any hook (`src/vkcore/ngx_passthru.*`, `ngx_passthru_watch.cpp`, `ngx_passthru_book.hpp`):

- **Inside NGX.** A thread-local scope (`ngx_passthru::Scope`) is open while one of the original NGX calls runs on
  the thread: the game's `NVSDK_NGX_VULKAN_Init` and `CreateFeature` (in the newer DLL's detours, `dlss_dll.cpp`;
  with the game's own DLL, scope-only detours of the same two exports), each evaluation of the per-eye detour (the
  game's feature and eye R's), eye R's create, and the releases of both.
- **The top.** With the switch on, `vkGetDeviceProcAddr` on the game's device hands out every function the layer
  hooks through a follower in front of all of its hooks (`ngx_passthru::handOut`). Inside NGX it hashes the call's
  inputs and, when the hook returns, the outputs and the result.
- **The bottom.** The hooks find the next layer's functions through the check's own lookup
  (`ngx_passthru::onGameDevice`, the lookup `vkCreateDevice` hands to every hook), which puts a follower in front of
  the next layer's function. Inside NGX it matches the call against NGX's call in progress on that thread.
- **The verdict** (`ngx_passthru_book.hpp`): a call is unchanged when it reached the next layer exactly once, with
  the same inputs, and came back to NGX with the same outputs and result; otherwise it is rewritten, dropped (it never
  reached the next layer, or another function did instead), doubled, or had its result changed. A call the layer
  makes to the next layer inside NGX with no NGX call of that function in progress is counted as added (work of the
  layer's own recorded into NGX's command buffer or done during NGX's call, such as a copy or an extra barrier).
  Inputs are compared by value: numbers and handles, and the structure or array (by its count) a `const` pointer
  points at, so a rewritten create info, a widened barrier or a swapped array is a change; a copy with the same
  contents is not.
- **Coverage.** Each module that calls a hooked function is looked up at its first call, inside NGX or not (a call
  through the loader's own export, `vulkan-1.dll`, is the frame above's). The callers are counted by module inside
  NGX. A hooked call from NGX's own modules (`nvngx*.dll`, `_nvngx.dll`) outside every scope, on any thread, is
  counted as a gap in the scopes, and the first ones are logged with the module and the thread
  (`ngx-passthru: OUTSIDE NGX's calls: ...`). A hooked function the followers do not know is logged (`is hooked but
  not followed`). The game's device is followed, and after a `vkDestroyDevice` its next one.
- **NGX calls.** The game's evaluations (the detour's entries) against the evaluations NGX got: one each, so the
  per-eye path neither drops nor doubles an evaluation.

Off (the default; the launcher never sets it), the lookups hand out the hooks and the next layer's functions as
before; what is left is one cached check per NGX call (a few a frame) and one in the UI layer's barrier hook for the
planted fault. The switch: `ETERNALVR_TEST_NGX_PASSTHRU=1`; `fault` adds the planted fault (the UI layer's barrier
hook adds all commands and the top of the pipe to the source stages of each barrier recorded inside NGX: valid and
harmless, a barrier translation of the kind T-033 names, and a different mask even where NGX's already was all
commands); `unscoped` adds a planted gap (no scope around NGX's evaluations, so their calls come from NGX's modules
outside the scopes). A summary line every 10 s (`ngx-passthru: summary: ...`) and the first 16 changes as they happen
(`ngx-passthru: CHANGED inside NGX's <call>: <function> <how>`).

Unit tests: `tests/vkcore/ngx_passthru_book_tests.cpp` (the switch; the hashing of structures, arrays after their
counts, blocks after their sizes and outputs; each verdict; the layer's own calls; nesting and its depth limit; the
planted fault's barrier found, a copied barrier not). The QA scenario `ngx-passthru`
(`tools/rig/qa/qa-scenarios-ngx.ps1`, `-Only`) fails on any change, on a call of the layer's own inside NGX, on a
hooked call from NGX's modules outside the scopes, on no NGX call through the hooks at all, on no Init, create or eye
R's create, and on evaluations NGX got not equal to the game's; `ngx-passthru-release` does the same through NGX's
releases and the creates after them, and fails without at least 2 releases (1 of eye R's) and 2 creates of each
feature.

## 4. Runs [rig, log]

The test PC (RTX 3080 Ti, driver 610.88), the OpenXR simulator, Steam build 25216728, the Debug layer the merge QA
runs, 2026-12-12 on v0.1.104 with the check as it stands. `qa-suite.ps1 -Only ngx-passthru` (and `ngx-passthru-release`):
e1m2's start, Route S with DLSS Quality per eye (853x480 to 1280x720, the suite's window), foveation Balanced, the
UI layer on (the default), 45 s in the map. Not in the chain in this configuration: CPU and GPU timing, the shader
dump, the command-buffer check, the depth layer's branch of the UI layer's hooks (all off by default). The log
named no hooked function the followers do not know in any run.

| Run | DLL | Calls by NGX through the hooks | Unchanged | NGX calls (game's evaluations) | Result |
|---|---|---|---|---|---|
| ngx-passthru | the game's own (2.3) | 123,308 | all | Init 1, CreateFeature 1 + eye R's 1, Evaluate 6,309 (6,309), 3,154 of them eye R's | PASS |
| ngx-passthru | 310.9.16, preset K, as the launcher passes it | 133,697 | all | Init 1, CreateFeature 1 + eye R's 1, Evaluate 6,350 (6,350), 3,175 eye R's | PASS |
| ngx-passthru-release | the game's own | 124,065 | all | CreateFeature 3 + eye R's 2, ReleaseFeature 2 + eye R's 1, Evaluate 6,337 (6,337) | PASS |
| ngx-passthru-release | 310.9.16 | 132,847 | all | CreateFeature 3 + eye R's 2, ReleaseFeature 2 + eye R's 1, Evaluate 6,290 (6,290) | PASS |
| ngx-passthru, planted gap (`unscoped`) | the game's own | 257 inside the scopes | all | Evaluate 0 (6,328) | FAIL, as it must: 123,418 calls from `nvngx_dlss.dll` outside the scopes |
| ngx-passthru, planted gap | 310.9.16 | 327 inside the scopes | all | Evaluate 0 (6,377) | FAIL, as it must: 133,933 calls from `nvngx_dlss.dll` outside the scopes |
| ngx-passthru, planted fault (`fault`) | the game's own | 123,581 | 127 (all but the barriers) | as above | FAIL, as it must: 123,454 barriers rewritten |
| ngx-passthru, planted fault | 310.9.16 | 133,546 | 57 (all but the barriers) | as above | FAIL, as it must: 133,489 barriers rewritten |

The planted-fault runs are from the build before the last change (callers learned at their first call), which does
not touch what they test.

In every run the callers were `nvngx_dlss.dll` alone (with the game's own DLL its calls come through the Vulkan
loader's exports and are counted by the frame above), the layer made no call of its own inside NGX, and without the
planted gap no call came from NGX's modules outside the scopes, on any thread. With the gap, the first calls outside
were logged on the game's thread that calls NGX's evaluate (`vkCreateImage`, `vkAllocateMemory`,
`vkCreateImageView` and barriers with the game's DLL, which makes some of its images at the first evaluation;
barriers with 310.9.16). With the planted fault the first changes logged were in NGX's
CreateFeature (`vkCmdPipelineBarrier rewritten`), and the changes by NGX call were the game's create, eye R's
create, and both eyes' evaluations, about evenly (with the game's DLL 68, 68, 61,667 and 61,651). In the release
runs the game released its feature after eye R's failed, made a new one with eye R's, released both when its
render size came back, and made a third with eye R's second.

The same runs on the branch before its rebase onto v0.1.104 (2026-11-23), and once more after it, gave the same
verdicts with counts of the same size. In those, though, a calling module was looked up only inside NGX's calls, so a
module of NGX's that made hooked calls only on a thread of its own would not have been counted: their "none outside
the scopes" was not tested. It is now, by the runs above and the planted gap.

## 5. Limits

- **Releases** come only from the test knob that fails eye R's first feature: the game releases a feature when the
  render size or the quality changes or DLSS is turned off, and in VR the layer holds `r_antialiasing` and
  `r_dlssQuality` (the debug schedule refuses them) and Static resolution scaling (`rs_forceResolution 0.5`) made no
  new feature. The releases themselves are NGX's own; how they come about does not change what NGX records.
- **NGX's shutdown** at the game's exit is not in a scope; a hooked call from NGX's modules there would be counted as
  outside the scopes, but the QA's last summary is written before the game ends.
- **The comparison** reads one level deep: a structure's own pointers by address (a hook that edits an array a create
  info points to, in place, is not seen), an output array by its first element, and a copy's padding bytes as they
  are (MSVC copies a structure whole).
- **Followed functions only.** A function the layer does not hook is not followed and needs no check: NGX gets the
  next layer's own function. `vkQueueSubmit2` and `vkQueueSubmit2KHR`, for one, are not hooked (with the depth layer
  on, the UI layer only logs that the game asked for them), so a submit through them passes nothing of the layer's.
- **One game device at a time.** A second game device alongside the first is not followed (logged); the game makes
  one.
- **One scene, the simulator.** e1m2's start for 45 s. Not Parallel Eye Rendering (an experimental mode), whose DLSS
  path (`view_dlss.cpp`) detours the game's own wrapper and has no scopes of its own. NGX's work does not depend on
  the OpenXR runtime [inferred], so a headset should not change the result, but it was not seen in one.

## 6. Where the layer meets NGX's calls [code]

Every place the layer meets one of the game's NGX calls opens a scope, so any later route on NGX's calls (another
upscaler answering them, for one) sits on the same points and stays under the check:

- `NVSDK_NGX_VULKAN_Init` and `NVSDK_NGX_VULKAN_CreateFeature`, the game's exports: `initHook` and `createHook` in
  `dlss_dll.cpp` when the newer DLL is passed; otherwise the check's scope-only detours
  (`ngx_passthru::installScopes`), which are in only with the switch.
- `NVSDK_NGX_VULKAN_EvaluateFeature_C` and `NVSDK_NGX_VULKAN_ReleaseFeature`: the per-eye detours in `taa_ngx.cpp`
  (`evaluateHook`, `releaseHook`), and eye R's create (`createTwin`).
- The Vulkan side: what `vkGetDeviceProcAddr` hands out for the game's device (`ngx_passthru::handOut`) and the
  hooks' lookup of the next layer (`ngx_passthru::onGameDevice`). A new device hook is followed once its function
  is in the followers' list (`ngx_passthru_watch.cpp`); until then the log says it is not.

A route that answered NGX's calls itself would show in the summary as a caller other than NGX's modules, and an
evaluation the game asked for that never reached NGX would show as fewer evaluations NGX got than the game's.
