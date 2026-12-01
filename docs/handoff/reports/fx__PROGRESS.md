# The rework's assets pass: combat effects, props, the editor setup, the parts splitter (progress)

Brief: the workflow's assets step of 2026-12-01 (design `docs/design/REWORK_2026_12.md` §5, §12, §13, §16).
Working copy `/home/user/wt/fx` (base `2618594`). No git command that changes state is run here.

## Plan
1. [x] `pipeline/cozykit/solid.py`: numpy meshes (grid, lathe, tube, chamfered box, box-projection UVs, prism with
   ear-clipped caps, ring strip, lat-long sphere), auto-smoothed normals, welding, GLB packing. Byte-stable.
2. [x] `pipeline/cozykit/fxprops.py`: set `combatfx` (9 `pk_fx_*`) and set `props` (8 `pk_prop_*`); profile
   `profiles/fx.json` (emissive) for what glows, profile `kit` (lit) for solid things; sidecars, validation, the
   assets.json entries (merged for `pk_fx_` / `pk_prop_` only).
3. [x] Previews: `pipeline/cozykit/fxstudio.py` (Blender Cycles, nice 10, 2 threads, one at a time; linear EXR, a numpy
   bloom for what glows, AgX on save). Two rounds looked at and fixed (below); the final round renders into the repo.
4. [x] Editor setup: `combatfx` -> `/Game/Sunturn/Gen/CombatFx`, `props` -> `/Game/Sunturn/Gen/Props` (and `foes` ->
   `/Game/Sunturn/Gen/Foes` for the splitter's parts), `config.SET_ROOTS`; `cards.after_rework_import` logs each
   asset (emit slots with the EmissiveStrength they arrived with); the fake engine learned
   `scalar_parameter_values` (VERIFIED in the facts); `pipeline/tests/test_setup.py` extended.
5. [x] `pipeline/cozykit/parts.py` + `profiles/parts/{moth,beetle,crow,keeper1}.json`; a synthetic creature (a body
   with two wings) and `pipeline/tests/test_parts.py` (10 tests OK).

## What I looked at and changed (previews in the scratchpad, rounds 1-3)
- slash arc: round 1 read as a fat leaf, the body as bright as the edge -> a long thin tail, widest at 70 % toward the
  head, a white-hot line inside the cutting edge, the body falling off steeply, streaks along the arc; the five staff
  tints rendered side by side (`pk_fx_slash_arc.tints.jpg`).
- sun crescent: round 2 was a flat white neon crescent (10 nits) -> 5.5 nits, a gold leading rim over a dimmer
  streaked body.
- shock ring: a uniform neon tube, then a dim brass-looking hoop -> a wider burning crest, its light broken round the
  ring (stretched noise), 8 nits, a 6 cm crest.
- smoke orb: jagged sawtooth holes (dropped triangles) read as torn paper -> five twisted bands of smoke with clean
  slits on a dim lit core: reads as turned smoke.
- ember: whole glowing triangles (a disco ball) -> thirteen domed plates of char pulled apart over a lit core.
- dust puff: pink stones -> a low wide billow of fifteen small bumpy lumps, grey dust.
- iron everywhere: brown with saturated rust polka dots (read as wood or a toy) -> darker grey iron, sparse sober rust.
- brass: toy orange -> aged brass in two steps. Crate braces lay on top of the battens -> tucked under them.
- arena gate: spindly -> 7 cm bars, heavier straps. Gear platform: a plain biscuit -> eight iron ribs on its top.

## Log
- 14:05 UTC: read the design (§5, §12, §13, §16), the integration brief, cozykit, the setup and its test (83 OK at base).
  The owner's break of 29 Nov was ended by his order of 1 Dec (HANDOFF §6); this step is part of the rework.
- 15:10 UTC: all 17 assets build and validate (0 errors) into a scratch root in 7 s; tests: test_fxprops 7 OK,
  test_parts 10 OK; previews rounds 1-2 looked at, fixes above.
- 19:20-20:30 UTC (second engineer, after the usage limit): finished and proved the pass; the final report is
  `docs/handoff/reports/fx__final.md`. The light effects were remade again after looking (the slash a tapered band with
  a frayed tail, the wave a clean crescent, the ring broken into arcs, the ember with smooth cracks, the dust and the
  smoke softened), the build no longer imports bpy, the setup treats the foes' normal and ORM maps as data, and the
  splitter learned to turn, size and ground a fitted creature, to rename its materials into the vocabulary, to draw
  its picture without Pillow (cozykit/raster.py) and to run inside Blender 5.0 (cozykit/tools/blender_run.py), proved
  on four code-built creatures (test_parts 16 green).
