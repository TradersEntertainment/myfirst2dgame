# Brief: the IMAGE STACK — one camera canon, and the finished image in the real engine

From the director's chief of staff, 2026-11-27 (night), under the owner's standing brief. You are a senior
cinematographer-engineer (rendering, post, Unreal shell C++) on GÜNDÖNDÜ · SUNTURN, an atmospheric 2.5D game for
adults (UE 5.8.4 shell that only renders; all logic in a portable C++ core). Gap plan row Q04, rank 3; it absorbs
`cam-canon` and `kf1-camera-notes`. Two parts, each ending in a gate. Say how big each step is before you start.

## Why
The owner judges the look on pictures made in Blender, then plays the engine. The two do not agree yet. The core
still defaults to a 16 m camera with a 36 mm filmback at f/5.6 (`Core/st_chapter.h` `CameraParams`, `st_frame.h`
`CameraView`): a flat frame with no depth, while every design document says 21 m, 24.7°, 64 mm, f/1.4. The engine uses
histogram auto-exposure, so the night dims whenever a lantern enters the frame; windows clip to flat white; bloom
barely shows; motion blur has three contradictory rulings. Three critics put this in their top three: the picture is
what a player reads as "expensive" at every moment.

## Read first
1. `docs/QUALITY_BAR.md` §5 (C-1, C-2, C-6, C-7) and §0 (finished means the engine frame).
2. `docs/quality/camera-cinematics.md` §1.1, §1.4, audit rows 1–3, 10–22, packages P1, P2, P15, §4 refuse.
3. `docs/TECH_SPEC.md` §4.1 (portable core rules), §8 (camera), §9, §9.1 and §9.6 (shell rules, `requires` checks, the
   mock-compile gate); `docs/ART_DIRECTION.md` §5.4 (exposure targets), §6 (lens, DOF table, §6.4 motion and kicks).
4. `Sunturn/Source/Sunturn/Core/st_chapter.h` (`CameraParams`, `ShotSpec`), `st_frame.h` (`CameraView`),
   `st_camera.{h,cpp}`; `Shell/SunturnSkyRig.cpp`, `SunturnCameraRig.cpp`; `docs/UE_API_FACTS.md`,
   `docs/ue_api_facts.json`, `native/ue_stubs/README.md`, `native/mock_compile.sh`.
5. `pipeline/previz/kf1/post.py`, `scene.json`, `measure.py`, `docs/handoff/briefs/kf1_pc_round.md`; the PC report
   `docs/handoff/pc_runs/2026-11-27/REPORT.md` (rounds 3, 5, 8: exposure, bloom, emissive).
6. `docs/handoff/briefs/kf1_round2.md` (running: its fix 5 moves the ground band — coordinate, do not redo).

## Where you write (and nowhere else)
- `docs/design/CAMERA.md` §1 "Canon" and §2 "Image" (new file; Turkish summary first).
- `native/tests/test_camera_canon.cpp` (new) and `pipeline/tests/test_camera_canon.py` (new): diff every default
  against CAMERA.md's table.
- **Core defaults**: the core integration is running tonight (task 9). Do **not** edit core headers while it runs;
  write the exact patch (`docs/design/camera_canon.patch`) for `CameraParams`, `ShotSpec`, `CameraView`,
  `Content/Sunturn/Data/probe_demo.json`, and hand it to the director; apply it yourself only when the director says
  the integration has landed.
- **Shell**: `SunturnSkyRig.{h,cpp}`, `SunturnCameraRig.{h,cpp}` — the smallest edits, every new engine field behind a
  C++20 `requires` check; facts in `docs/ue_api_facts.json`, `docs/UE_API_FACTS.md`, `native/ue_stubs/` (new fields
  marked UNVERIFIED until the PC helper reads the real 5.8.4 headers).
- `docs/handoff/briefs/image_stack_pc_round.md` (the PC round brief); `previews/camera/**`.

## Deliver
**Part 1 — the canon (cheap; tonight).** CAMERA.md §1: 21 m, camera 2.6 m above the follow point, look height 1.9 m,
vFOV 24.7°, filmback 64 × 36 mm, f/1.4, focus on the play plane; the three distances (wide 24–28, play 21, close
14–16, two-shot 10–12 in authored shots only) with eased moves ≥ 1.2 s; ground band 22–26 %; the thin-lens table at
1080p and 1440p (far 5–7 px, near ≤ 2 px, play ≤ 0.5 px). Amendment text for ART §6.4 (kicks per ACTION §6.3;
motion blur decided below) and §6.2's misworded line. The diff tests. The KF1 camera notes of camera P15 (tower off
centre, verticals plumb by lens shift, Lale ≥ 120 px in B) written as a short addendum for the KF1 artist
(`docs/handoff/briefs/kf1_round2_camera_notes.md`).

**Part 2 — the image in the engine.** CAMERA.md §2 adopts the table of `camera-cinematics.md` P2 (tonemapper fixed
project-wide; **manual exposure from the hour's mood key** with authored 0.8 s ramps only at portals; local exposure;
Standard bloom, threshold 1.0, practicals only; CineCamera DOF at f/1.4 with stars on a no-DOF layer; motion blur
0.3 capped at 2 % of width, off by option; shadow-weighted animated grain 0.05 — kept on at every preset so dark
gradients never band; vignette 0.2; chromatic aberration, flare, dirt mask and light shafts off; TSR with responsive
AA / velocity on flames and motes; the cut flag resets temporal history). Implement it in the shell behind `requires`
checks; mock compile green; write the PC-round brief: build, run KF1 A and B and the maquette at two hours each,
capture (a) the frame, (b) Lale walking into the lantern pool (60 frames), (c) a 120-frame slow pan, and read the
real headers for every UNVERIFIED field.

## Conditions
Portable core rules of TECH_SPEC §4.1 for anything in `Core/` and `native/tests/`; `make -C native JOBS=2 test` and
`bash native/mock_compile.sh` (and `--selftest`) green before hand-off; one build at a time on the 4-core machine;
`nice -n 5`. Nothing Unreal-side can run here: be conservative, never guess an API — mark it and ask the PC. No LUT
until grade parity passes (that is the parity harness's job, wave 2). No state-changing git; no names into outside
services.

## Done means
- Part 1: the diff tests pass; a previz render at the default camera measures far blur 5–7 px, near ≤ 2 px (`measure.py`).
- Part 2 (on the PC capture, measured with the judge kit or `measure.py`): KF1 A and B from the engine meet the
  exposure targets of ART §5.4; C-6 — walking into the pool moves the moonlit wall ≤ 0.02 L; ≤ 0.2 % of pool pixels
  clipped; grain σ on a flat night sky 0.004–0.010 L; no ghost trail > 2 frames on the lantern flame in the pan; the
  facts file and stubs updated from the real headers.

## Final answer (plain text, complete — it is saved as your report)
The canon table; what changed in the shell (files, fields, verified/unverified); the PC captures and their numbers
against each statement; the side-by-side of previz vs engine KF1 A in five lines; what remains for the parity
harness; what you could not check.
