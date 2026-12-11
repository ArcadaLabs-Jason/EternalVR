# Usercmd movement precision (T-062)

ROADMAP M5 asks for small scripted steps, 2 to 20 cm, injected as movement, with the body's displacement
measured against the request. Body follow (docs/VR_ROOMSCALE.md) turns a gap between the head and the body into
the game's own movement commands, so these steps are the precision of that injected movement.

## How it was run (2026-11-22, the test PC)

Main at `16da85c7` (0.1.102 and the merges for 0.1.103), the `windows-msvc` layer, Route S on OpenXR-Simulator,
Exultia's start (`e1m2_battle`), hand aim, the launcher's defaults otherwise. The precision test of
docs/VR_ROOMSCALE.md ("Precision test"): `ETERNALVR_TEST_RECENTER=3`, `ETERNALVR_TEST_STEPS=0.02,0.05,0.10,0.20`
twice over (the list repeats while the run lasts), `ETERNALVR_TEST_STEP_SECONDS=2`, once forward and once to the
right (`ETERNALVR_TEST_STEP_AXIS=right`). Body follow's deadzone was set to its smallest value,
`ETERNALVR_BODY_FOLLOW_DEADZONE=0.01`: at the default 0.04 m a 2 cm step never starts the body, by design, so the
2 cm steps could not be measured. Runs `20261122-131626-steps-forward` and `20261122-131836-steps-right`.

Each leg of the test steps the fake head out by the size (or back) and holds it 2 s; the layer logs the gap
between the head and the body at the leg's start and end, how far the body moved and its peak (a peak above the
end is overshoot), how far it went across the step's axis, when the gap first came within 2 cm, and what the
anchor took. A leg starts from what the leg before it left, so a 2 cm step can be a 1.6 cm gap.

## Results [log]

| Axis | Step | Legs | Gap at the leg's start | Body moved | Left at the end | Overshoot | Across | Within 2 cm after |
|---|---|---|---|---|---|---|---|---|
| forward | 2 cm | 7 | 1.6 to 2.0 cm | 1.5 to 2.0 cm | 0.0 to 0.3 cm | none | 0 | at once |
| forward | 5 cm | 6 | 4.6 to 4.9 cm | 4.4 to 4.6 cm | 0.1 to 0.4 cm | 0.1 cm at most | 0 | 91 to 118 ms |
| forward | 10 cm | 6 | 9.7 to 9.9 cm | 9.5 to 9.8 cm | 0.1 to 0.4 cm | 0.1 cm at most | 0 | 222 to 240 ms |
| forward | 20 cm | 6 | 19.6 to 19.9 cm | 19.3 to 19.7 cm | 0.0 to 0.4 cm | none | 0 | 345 to 389 ms |
| right | 2 cm | 7 | 1.7 to 2.0 cm | 1.5 to 1.9 cm | 0.1 to 0.3 cm | none | 0 | at once |
| right | 5 cm | 6 | 4.6 to 4.9 cm | 4.4 to 4.8 cm | 0.1 to 0.4 cm | none | 0 | 89 to 105 ms |
| right | 10 cm | 6 | 9.6 to 9.9 cm | 9.4 to 9.8 cm | 0.1 to 0.4 cm | none | 0 | 208 to 226 ms |
| right | 20 cm | 6 | 19.7 to 19.9 cm | 19.6 to 19.9 cm | 0.1 to 0.3 cm | none | 0 | 342 to 359 ms |

Every step from 2 to 20 cm, on both axes, ended within 0.4 cm of the request, never overshot by more than a
millimetre and never moved across the step; in every leg the anchor took exactly what the body moved. The body
stops short of the head by up to 40% of the deadzone, as body follow is built to (VR_ROOMSCALE.md: "it stops within
40 % of it"), which at the smallest deadzone is 0.4 cm. The earlier 10, 20 and 40 cm runs at the default deadzone
(2026-09-27) are in docs/VR_ROOMSCALE.md, "Live results".

Not covered: a real headset's tracking noise and continuous walking (the simulator's head moves only in these
steps), other surfaces (slopes, stairs), and the default deadzone below 4 cm, where the body does not move by design.
