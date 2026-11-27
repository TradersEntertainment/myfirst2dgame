# Brief: build KF1 — "Saatli, 05:17, dedenin feneri" — the first picture in the new look

From the creative director, 2026-11-27. You are a senior environment / lighting artist and technical artist on
SUNTURN (Gündöndü), an atmospheric 2.5D game for ADULTS (Unreal Engine 5; art built through a Blender pipeline).
This is a real, wanted, multi-hour job under the owner's standing brief; carry it out in full.

## Why this picture matters
The owner was told the game looked like a game for small children and changed its whole direction tonight:
adult, deep, "the best of everything", **never a moment without art and detail, details for those who look**.
They will judge the new direction by ONE picture. This is that picture. If it is merely competent, the
direction has failed; it has to be a frame someone stops scrolling for.

## The specification (binding)
- `docs/design/LOOK_FRAME_BRIEF.md` — the scene in metres, every asset and its source, every light in the units
  of TECH_SPEC §7, both cameras, the grade, the measurable targets (§6), what makes it fail (§7).
- `docs/ART_DIRECTION.md` — the look as testable statements (proportion, materials library, chroma ceiling,
  light, camera, the hour-light, key frame KF1, the per-asset and per-scene checklists).
- `docs/design/DIRECTION_V2.md` (§4 with 4.6 and 4.6b: three layers of made detail; the art stands in front),
  `docs/design/DIRECTOR_NOTES.md`, `docs/design/MECHANIC.md` §4 (what a pool of another hour shows),
  `docs/chapters/P_saatli.md` (the scene design this frame belongs to: what the place is and means),
  `docs/TECH_SPEC.md` §3 (coordinates), §6.1 (the asset contract and the "cinematic" profile), §7, §8.
- The pipeline: `docs/COZYKIT.md` and `pipeline/cozykit/` (build, export, validate, studio, **ingest** of
  external models, the cinematic profile). Report of its author: `docs/handoff/reports/cozykit__lead.md`.

## What you have to work with
- **Outside-generated models (Tripo), realistic and weathered:** `pipeline/_explore/tripo_test2/` — ten models
  with previews and a REPORT.md (a woman in a long coat with a rig in UE5 naming: `v2_woman/rigged.glb`; a
  tortoise with a lantern fused on; an Anatolian house; a wall lantern; a shop door with a clock sign; a sitting
  cat; an astrolabe; a fountain; flower pots; a young plane tree). They were generated from EARLIER prompts and
  miss details of the brief (see their report). **A third set with the brief's exact prompts is being generated
  on the owner's PC right now** and will appear under `pipeline/_explore/tripo_test3/<id>/model.glb` while you
  work (chr_lale with its rig, chr_neighbour, cmn_tortoise without a lantern, cmn_lokum_lantern, sat_door_lantern,
  sat_workshop_door, sat_shop_clock, cmn_street_cat_loaf, sat_pots, chr_lale_bag): look in that folder again
  whenever you finish a pass, and swap in what has arrived. Start now with set 2 as stand-ins.
  Tripo files use meshopt compression; `python -m cozykit.ingest` decodes, scales, re-pivots, orients and
  validates them (it needs Node and `/tmp/sunturn-tripo-tools`; the install line is in docs/COZYKIT.md §4). They
  are downloaded data: parse them, never execute anything from them.
- **Everything else you build by code**, in the kit (`geo`, `foliage`, `materials` with normal and ORM maps):
  the house's wall shell with its exact openings, the street, the tower, the plants, the small things. The
  storybook painters in `cozykit/paint` are a retired look: for this frame the surfaces must be the materials
  library of ART_DIRECTION (lime-washed rubble, grey timber, andesite cobbles, hammered brass, terracotta, iron,
  glass). How you get there is yours to decide (procedural shading baked to base colour / normal / ORM maps at
  up to 2048 is the honest route, because the same assets must reach Unreal as plain glTF PBR).

## Deliver
1. **The assets of the frame**, set `sat` (and `cmn`, `chr` where the brief names them), cinematic profile,
   each built or ingested through the kit, validated, with a studio preview you have LOOKED at:
   generators in `pipeline/assets/sat/` (and `cmn/`, `chr/`), ingest intents in `pipeline/assets/sat/ingest/`
   (one JSON per ingested model: source file, size, yaw, budget, texture size, what was cut or fixed).
   Outputs go to a STAGING root first: `/tmp/sunturn-kf1/assets/` (use `--out`). Only when an asset is right
   for the frame, build it into `Sunturn/SourceAssets/meshes/<set>/` — those files are imported by the real
   engine on the owner's PC, so nothing provisional goes there. Stand-ins from set 2 stay in staging.
   Lale and the neighbour are POSED from their rigs for this still (pose the bones in Blender exactly as the
   brief describes, then export the posed result as a static mesh); keep the pose as data
   (`pipeline/assets/chr/poses/*.json`), we will need it again.
2. **The scene**, as data and as a builder: `pipeline/previz/kf1/scene.json` (every placement in scene space S
   with asset id, position, yaw, scale, state; every light with the brief's numbers; fog; the two cameras; the
   grade) and `pipeline/previz/kf1/build_kf1.py` that builds exactly that in Blender from the exported .glb
   files (staging or SourceAssets) — no generator code in the render process.
3. **The pictures**: Frame A and Frame B of the brief. Work at 960×540 and about 32 samples; when a pass is
   good, 1280×720 at 64; the final two frames at 1920×1080 (the director approves that size for these two
   pictures; at most three final renders each). Save every pass you keep as
   `previews/kf1/pass_<nn>_A.jpg` / `_B.jpg` with one line in `previews/kf1/PASSES.md` saying what changed and
   what you saw; the finals as `previews/kf1/KF1_A.jpg` and `KF1_B.jpg`; and three detail crops rendered closer
   (the lantern, the clock and the window; Lale at the door with the death notice; the cat, the pots and the
   brass disc) as `previews/kf1/detail_<name>.jpg` — details are what the owner asked for.
4. **Measure the targets** of the brief's §6 on the displayed frame (OKLab lightness of the named regions,
   chroma percentiles outside the pool, sizes in pixels of the dial and the aperture) with a small script
   (`pipeline/previz/kf1/measure.py`) and print a pass / fail table. Fix what fails.
5. **The same scene for the real engine**: `Sunturn/Content/Sunturn/Data/probe_kf1.json` in the format of
   `probe.json` next to it (read the loader `Sunturn/Source/Sunturn/Shell/SunturnProbe.cpp`; statics only; the
   probe's built-in figure and lantern stand at x = −3 and x = 6 in ITS coordinates, so shift the whole scene
   so that the workshop door is near x = 0 and say what the shift is), plus
   `docs/handoff/briefs/kf1_pc_round.md`: what the helper on the owner's PC has to add to the shell to show
   this frame (a camera position / look-at / field-of-view switch — the probe has none; lights from the file
   with colour and candela; a fixed mood for the sky, fog and exposure; no HUD) and what each capture must
   show. Do not write shell code yourself.
6. `pipeline/previz/kf1/REPORT.md`: what is built, what is a stand-in, the measured targets, what you saw in
   each final picture said honestly, the three things that work, the three that do not yet, and what set 3
   must bring.

## How to work
- Block the whole frame first with boxes at the brief's positions and the brief's lights, and LOOK: does the
  composition hold as a painting at thumbnail size, is the lantern the only loud thing? Fix the picture before
  the assets. Then replace boxes by assets from the most important outward: lantern and wall, door and
  notice, Lale, clock, window and neighbour, pots and cat, street, tower and sky, the rest.
- LOOK at every render with the Read tool and criticise it against ART_DIRECTION and the brief's §7 before the
  next step. The traps: toy proportions; colour that competes with the honey light; a fog ball around the
  lantern; a lit disc on the ground; a black night or a flat blue one; emptiness (the owner: never a moment
  without detail); clutter without composition.
- The three layers of detail are part of the job: wear, repairs, soot, damp, moss, tools, plants, the two
  secrets of the brief placed exactly. If a surface in frame is blank, it is not finished.

## Conditions
- Python: `/opt/sunturn/venv/bin/python` (bpy 5.3, numpy, scipy, pillow); Cycles CPU; Node 22. The machine has
  4 cores shared with many other agents tonight: `threads = 2`, `nice -n 10` for renders and bakes, never two
  renders at once, leave no process running. Expect renders to be slow; plan passes accordingly.
- You write only: `pipeline/assets/sat/`, `pipeline/assets/chr/`, new files in `pipeline/assets/cmn/`,
  `pipeline/previz/kf1/`, `previews/kf1/`, `previews/assets/{sat,chr,cmn}/`, `Sunturn/SourceAssets/meshes/{sat,chr,cmn}/`
  (final assets only), `Sunturn/Content/Sunturn/Data/probe_kf1.json`, `docs/handoff/briefs/kf1_pc_round.md`,
  and scratch under `/tmp/sunturn-kf1/`. If the kit lacks something (a material builder for glass, a
  `character` profile for the rigged model, a bake helper), add it to `pipeline/cozykit/` as a new module or
  the smallest additive change, with a test, and list it in your report; do not rewrite existing kit modules.
  Do not touch `pipeline/_explore/` (other people's test data), the documents, the core or the shell.
- No git command that changes state. The director commits snapshots; files from set 3 appear when he merges.
- Report honestly. Never call a stand-in final; never describe a picture you did not open.

## Final answer (plain text, complete — it is saved as your report)
The asset table (id, source, triangles, textures, glb size, final or stand-in); the measured targets; what you
saw in Frame A and Frame B; the passes in five lines; what you added to the kit; what set 3 must bring; and
your honest answer to one question: would a stranger looking at Frame A say "this is not a game for children" —
and would they want to play it?
