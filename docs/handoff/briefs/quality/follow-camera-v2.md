# Brief: FOLLOW CAMERA v2 — the play camera, number by number, in the core

From the director's chief of staff, 2026-11-27 (night), under the owner's standing brief. You are a senior gameplay
camera engineer (portable C++17/20) on GÜNDÖNDÜ · SUNTURN, an atmospheric 2.5D side-on game for adults with a real
action layer (jumping, pole-vaulting off lamp posts, striking lamps and iron, combos and rumble: `docs/design/ACTION.md`,
signed). Gap plan row Q05, rank 12. **Start only after the director says the core integration (task 9) has landed**;
until then you may write the design section and the tests on paper. Say how big each step is.

## Why
`Core/st_camera.h` has one critically damped follow with a 0.6 s smoothing. At 3.6 m/s that lag (≈ 2.2 m) cancels the
action layer's 2.0 m run look-ahead: when she runs she cannot see where she is going; at 4.5 m/s she sits ahead of the
centre. There is no platform snap (the camera follows jump arcs), no look-down on falls, no threat framing for
karaltılar, no vertical zones for roof routes. The owner asked for jumping and bouncing that is fun; a camera that
hides the next lamp kills that before the feel lab can prove anything.

## Read first
1. `docs/QUALITY_BAR.md` §5 C-1…C-4, §1 G-1/G-3, §0.
2. `docs/quality/camera-cinematics.md` §1.2 (C8–C13), §1.3 (C14), audit rows 4–8, 21, package P4, §4 refuse.
3. `docs/design/ACTION.md` §6.3 (camera: kicks not shake, re-centre on landing, breath dolly, survey frame), A7.9,
   A9.3 (action spaces), A13.2, A14.2 (void cut); `docs/design/CORE_DELTA.md` §10; `docs/TECH_SPEC.md` §3, §4.1, §8.
4. `Sunturn/Source/Sunturn/Core/st_camera.{h,cpp}`, `st_body.{h,cpp}`, `st_feedback.*` (if present), `st_feel.*`,
   `st_frame.h` (`CameraView`, `cut`), `Content/Sunturn/Data/feel.json`; `native/tests/` (naming of tests by rule).
5. `docs/design/CAMERA.md` §1 if the image-stack package has written it (the canon you must default to).

## Where you write (and nowhere else)
`Core/st_camera.{h,cpp}` (extend; you own this pair for the duration — tell the director before you start so nobody
else edits it), `native/tests/test_camera.cpp` (new or extended), `Content/Sunturn/Data/camera.json` (new: every
tunable), a "§5 Follow" section in `docs/design/CAMERA.md` (create the file with that section only if it does not exist),
`previews/camera/follow/**`. Requests for edits to any other core file (e.g. `st_frame.h`, `st_game.cpp` for the call
site) go to the director as a written patch; do not edit them.

## Deliver
1. **Lead separated from follow**: a look-ahead target that eases over 0.6–0.9 s when the direction changes and
   ignores flicks < 0.25 s; a tight follow (horizontal smoothing ≤ 0.25 s at run); a 0.6 m dead zone round the lead
   point; at 3.6 and 4.5 m/s ≥ 9.5 m of street visible ahead.
2. **Vertical**: no jump-arc follow; re-frame on landing over 0.35–0.5 s; falls > 1.5 m start a look-down after
   0.15 s so the landing is in frame ≥ 0.25 s before contact; apex hold during a breath of ≥ 3 links; vertical zones
   with their own ground band for roof and tower routes.
3. **Framing duties**: cue attractors (bias ≤ 1.5 m, priority, never against input); threat framing (a karaltı within
   6 m stays ≥ 1 m inside); glinting strike targets kept inside with ≥ 1 m margin; ground band 22–26 % on flat streets.
4. **Feedback added, not mixed**: kicks and trauma from `st_feedback` (plant 2.5 cm, sweep 1 cm, vault 2 cm, hard
   landing 3 cm, caps 4 cm and 0.3°), the breath dolly, the survey frame, all switchable off and recorded in the
   replay header; `cut` set on void cuts and transitions.
5. **Stillness**: when she stops, settle within 1.0 s, then ≤ 1 px/s drift.
6. Every number in `camera.json` with F5 reload support in the lab (through `st_feel`'s loader pattern), every number
   with a native test named by rule (`test_camera_c8_lead_flick_filter`), deterministic under replay (byte-equal traces).
7. A frame-position plot (Lale's screen x / y per frame over a replay, with the C-2 bands drawn) from the feel lab's
   replay — use the judge kit's camera plug-in if it exists, else a small script in your preview folder.

## Conditions
TECH_SPEC §4.1 strictly (no Unreal includes, no exceptions/RTTI, no locale functions, snake_case, no macros, no
ALL_CAPS, explicit casts, no file-scope dynamic init). `make -C native JOBS=2 test` green, `bash native/mock_compile.sh`
green. One build at a time on the shared 4-core machine; `nice -n 5`. No state-changing git; no names into outside services.

## Done means
The frame-position plot of the lab's 10-minute replay meets C-2 (C3, C8, C9, C10, C13 of the camera audit) with the
numbers printed; all new tests pass in the six configurations; the feel lab's phase-A gate gains the line "the owner
never asks to see ahead" (proposed to the director in your report).

## Final answer (plain text, complete — it is saved as your report)
What changed (files, functions, data keys); the plot's numbers against each statement; the call-site patch requested;
the five tunables the owner is most likely to want to nudge; what you could not check (nothing moves here: say which
statements need the PC capture).
