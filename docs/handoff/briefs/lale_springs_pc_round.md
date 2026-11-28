# PC round: Lale's tuned springs in the engine (lale-body part B) · Lale'nin ayarlı yayları motorda

*Written 2026-11-28 by lale-body (Q08). Self-contained: read this file, `CLAUDE.md`, `HANDOFF.md` §2 and the round you
ran before this one (`docs/handoff/pc_runs/2026-11-27/motion1/REPORT.md`): this round repeats it with two new dumps.*

**Sahip için:** Bu tur derleme istemiyor; geçen turda yapılan `-SunturnSkelTest=dump` deneyini iki yeni hareket
dosyasıyla yeniden oynatıp film ve kareler alıyor: biri bugünkü çekirdek ("önce"), biri ayarlı yayların son hâli
("v3", 28 Kasım kapanış: örgü artık bağından sarkıyor, iniş eteği ayaklardan sonra iniyor). Sizden bir şey istenmiyor. Süre: yaklaşık 1 saat (Blender işi isteğe bağlı, +30 dk).

## What this round needs (no build)

- The Development build from PC round 11 (motion1) with `Shell/SunturnSkelTest.*` (dump mode, burst, follow cameras,
  fill light). **Nothing is compiled.** If that build is gone, stop and report: a rebuild waits for the Linux gate
  (`pc_queue.md` rule 3).
- The imported mesh `/Game/Sunturn/Gen/Exp/LaleMotion/lale_draft_rigged` (round 11). Same skeleton, same 111 bones:
  springs and clips change only bone transforms, never the mesh.
- Two dumps from the repo (pull the session branch first):
  - `previews/character/motion/springs/engine/lale_springs_before.engine.json` — today's core, the draft clips (what round
    11 showed);
  - `previews/character/motion/springs/engine/lale_springs_v3.engine.json` — **the close-out table (use this one)**: the
    tuned springs (`pipeline/charmotion/specs/lale_v2.json`, braid re-posed by R13) on the scratch prototype of
    `docs/design/anim/core_requests.md` R1–R8 + R13/R14, with the v3 keyed cloth (landing hem up at contact, run bell
    halved). `lale_springs_v2.engine.json` is the superseded table: do not play it.
  Both: 60 Hz, 479 frames, 111 bones, the same format and units as round 11's `lale_motion_test_01.engine.json`.

## Steps

1. **Material, for this experiment only** (round 11 reported the draft coat near-black and glossy, which hides the folds
   this round is about). On the coat's material instance in the git-ignored folder: if it exposes Roughness / Metallic /
   a base colour multiplier, set Roughness 0.85, Metallic 0, and lift the base colour until the coat's mid-tone reads
   about L 0.25–0.30 in the close camera under the fill light. If it exposes nothing, assign the engine's plain lit grey
   material to the coat slot and say so. Write exactly what you did in the report. Do not change any file under
   `Content/Sunturn` outside `Gen/Exp`.
2. **Play each dump** with the same command line as round 11 (`-SunturnProbeFile=probe_gallery -SunturnHour=12
   -SunturnNoHud -SunturnSkelScale=1 -SunturnSkelFill=150 -SunturnSkelTest=dump -SunturnSkelDump=<full path>`), once per
   dump.
3. **Bursts (stills), each dump, close camera, `-SunturnSkelBurst=stills`**, frames: 258, 264, 270 (the jump's apex and the
   frame where round 11 saw "wings"), 275–285 every frame (landing), 180, 190, 200, 210 (run), 357–372 every 3rd (the stop
   and settle), 377–385 (strike). Name them `before_<frame>.jpg` / `v3_<frame>.jpg`.
4. **Two films**, one per dump, the same recording method as round 11 (`ddagrab`, cropped to the game window, 1280×720),
   both cameras if the experiment allows switching; else the close camera. `lale_springs_before.mp4`,
   `lale_springs_v3.mp4`.
5. **Side-by-side sheets** (any tool; Python + Pillow is fine): `sheet_jump.jpg` (258/264/270, before above v3),
   `sheet_landing.jpg` (275–285), `sheet_run.jpg`, `sheet_stop.jpg`.
6. **Optional, only if no build or measurement is running (rule 2): the Blender strips at full size on the GPU.** From
   `pipeline/`: `python -m charmotion.render strip --dump <dump> --t0 <t0> --t1 <t1> --n 10 --cell 600x900 --samples 64
   --view-h 3.0 --out <png>` for the moments of `previews/character/motion/springs/src/render_strips_v3.sh` (landing
   4.43–4.80, jump 3.88–4.33, run 3.00–3.70, strike 6.26–6.70 on the sequence dumps; turn, kneel, stop and wind need the
   scratch dumps, skip them). Use `previews/character/motion/springs/src/render_np.py` in place of `-m charmotion.render`
   (same arguments; it hides the pole, as the blind strips do). The 120 Hz core dumps this needs are not in git (14 MB each); if you want them, say so in the report and the
   next round carries them. Otherwise skip this step.

## What must come back (commit to `docs/handoff/pc_runs/<date>/springs1/`, push to the session branch)

- `REPORT.md`: build used (hash), what was changed on the material, the two command lines, the cost line of the log
  (µs per frame, should equal round 11's ~10 µs), and **what you see**, frame by frame for 264, 270 and 275–285: does any
  coat panel stand out horizontally ("wings"); does the hem come down after the feet; is any panel visibly inside a leg;
  does the braid swing or snap; any pop of the pole (round 11 saw one shortly after the walk starts, frames 50–70: say if
  it is still there — it should be, it is a body clip not fixed in this round).
- The stills, the two films, the four sheets.
- Engine facts newly used (if any), with file and line, for `docs/ue_api_facts.json`.

## How it will be judged on Linux

The stills go through `python -m judge strip --images` and are compared with the Blender strips of the same frames
(`previews/character/motion/springs/compare_*.jpg`). Pass for this round: frame 270 of v3 shows no panel above 45° from
hanging (Linux measures 29° on the v3 dump, worst back tail; before: 79°); at 275 (contact) the back hem is still up
(Linux: 38–40°) and is down within 4 frames; the braid hangs from the tie (no hook above the collar); and the engine
shows the same silhouettes as the Blender strips.
