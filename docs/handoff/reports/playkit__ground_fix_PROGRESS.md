# The kit's ground after its first run in the engine: progress

Brief: the director's task of 2026-11-29 (after PC round Kit, `docs/handoff/pc_runs/2026-11-29/feel_lab_roundKit/REPORT.md`).
Working copy `/home/user/wt/east` (HEAD 2bd5a01). Read: `play_line_kit_engine.md`, `playkit__engine_final.md`,
`playkit__engine_PROGRESS.md`, the round's REPORT, `Kit_start_1.jpg`, `kit_60.jpg`.

## Step 1: the diagnosis in numbers (scratch script `measure.py` / `profile.py`)
Data: the lab's statics in `Sunturn/Content/Sunturn/Data/probe_feel.json`, the kit's placements in its "kit", the GLBs and
sidecars in `Sunturn/SourceAssets/meshes/kit/`. Scene space (+Z into the screen; the camera stands at z -21).

**The block.** `shape_cube` pos (72.7, -6, 0.2), scale (40.6, 5.54, 2): x 52.4 .. 93.0, y -6.0 .. -0.46, **front face at
z -0.80**, back at 1.20; its 1 cm lane skin at y -0.466 .. -0.456 over the same x and z. Both are drawn today whatever the
kit does.

**The wall tiles** (5 placements at z -0.80, y -1.83; sidecar bounds z -0.328 .. +0.508): the rubble lies between
z -1.128 and -0.292, i.e. the block's front face cuts through it 0.33 m behind its nearest stone. The surface the camera
sees (the nearest point in each 2 cm x 2 cm cell, sampled from the triangles):

| tile | seen z min | p10 | median | p90 | max | cells behind z -0.80 |
|---|---|---|---|---|---|---|
| pk_wall_garden_my @57.263 | -1.128 | -0.821 | -0.702 | -0.490 | -0.319 | 83.6 % |
| pk_wall_garden_mxy @66.95 | -1.128 | -0.821 | -0.702 | -0.490 | -0.310 | 83.5 % |
| pk_wall_garden_my @76.636 | -1.128 | -0.820 | -0.702 | -0.489 | -0.319 | 83.6 % |
| pk_wall_garden_mxy @86.323 | -1.128 | -0.820 | -0.702 | -0.489 | -0.319 | 83.5 % |
| pk_wall_garden_mx_en301 @96.009 | -0.940 | -0.871 | -0.796 | -0.689 | -0.327 | 52.2 % |

All tiles together: **82.1 % of the wall's seen surface lies behind the block's front face** (hidden by the depth test);
only the stones that stand out of it (8.7 % within 3 cm in front of it) are seen: exactly the engine's "near-black face
with scattered lit stones" (the face is the block's #4B4741 under dusk). The diagnosis holds. The wall's face is nearly
upright (the median seen z is -0.67 .. -0.77 at every height from y -3.1 to -0.6). Its top edge is at y -0.661 on average
(-0.618 at most); its bottom at y -3.085.

**The top tiles** (96 placements at y -0.46, the nose's top edge; rows at z -0.80, -0.46, -0.12, 0.22, 0.56, 0.90): the
walking surface (the highest point in each 2 cm cell, x 52.4 .. 93) against the rule's lane top y -0.46:
mean **+1.81 cm**, median +1.88, p5 -0.36, p95 +4.27, max **+8.38 cm**; on her own band |z| < 0.3 mean +2.07 cm. By asset
the mean runs from +0.3 cm (`pk_top_step0_mx`) to +3.1 cm (`pk_top_tread1`, `_mx`), the max to +8.4 cm (`tread3`,
`step3`). The rule asks for within 1 cm on average: off by 1.8 cm (her feet sink about 2 cm into the slabs).
The front row's nose reaches z -0.93 (the wall's median face is 0.15-0.23 m behind it) and down to y -0.65 (p5) / -0.72.
Holes: 3.5 % of the wall's x-y cells (x 52.4 .. 93, y -3.0 .. -0.7) have no stone (most at the cut west edge x 52.4 .. 52.6,
the rest small gaps between stones); 4.9 % of the top's x-z cells (between the rows). Today the block fills them.

## Step 2: the drafts see the depth (`native/demo/draw_street.py`, `draw_breath.py`)
`draw_street.Depth`: per pixel, the camera-forward distance to the nearest surface drawn so far (the lab's boxes as
whole boxes by a ray-box test, the near cards as their cut-out planes). `Kit.draw_ground` now samples every ground
triangle densely (about 1.6 samples per pixel along its longest edge), keeps the nearest sample per pixel and draws it
only where it is nearer than that buffer: the engine's depth test. Both drafts build the buffer as they draw the boxes and
cards. Before the fix the draft at x 60 shows the defect exactly as the engine did: a flat dark face with scattered stones
(`previews/feel_lab/kit_engine/frame_60_before_fix.jpg`).

## Step 3: the fix (presentation only)
- **The block not drawn.** `feel_tool probe-json` takes the strip's block under the ground (x 52.4 .. 93.0, the one whose
  x range lies inside lab_kit.json's `ground_x`) and its lane skin out of "statics" into probe_feel.json kit
  `ground_stand_in`; `kit_frame_statics` draws them only while the ground is incomplete (all or nothing, as the cards),
  and in their place, when it is complete, `ground_bed`: the same block set back (front z -0.272, 2 cm behind the wall
  tiles' deepest point; top y -0.576, 1 cm under the top tiles' lowest walked point; tint #24211E), the dark the few
  gaps between stones look into. No shell line: the shell already places what kit_frame_statics returns.
- **The top tiles on the rule's lane** (`pipeline/cozykit/kit.py`): each top tile's y is the lane top less its own mean
  walking height (lowered 0.4 .. 3.2 cm); the crowns of single stones more than 2.5 cm above a tile's mean are baked
  down to 2.5 cm (3 .. 55 vertices per tile, 21 top GLBs rewritten). Result: walking surface -0.01 cm on average
  (+0.10 cm on her band |z| < 0.3), p95 +1.8 cm, highest +2.55 cm (before: +1.81 cm, max +8.38 cm).
- **The wall** (kit.py): raised 4 cm (its top behind the slabs' nose: the columns with a gap went from 35 % to 4 %);
  laid by its solid width (`lay_walls`: the first tile's solid west end on x 52.4, each next tile's 6 cm into the one
  before; stage 1's 9.687 m pitch had left 0.2 .. 0.4 m of the ragged ends open at x 62.15, 71.84, 81.52, 91.2). New
  x: 57.02, 66.44, 75.62, 85.04, 94.34; the first tile is cut at x 52.4 (`pk_wall_garden_my_wn462`, new), the last at
  93.0 (`pk_wall_garden_mx_en134`, replaces `_en301`). 51 kit assets (was 50). Wall face open to the bed: 1.4 %.
  Wall cells behind a drawn static's face: 0 % (was 82 %).
- **The east end** (kit.py `lay_walls`, second pass): the last wall tile now stands with its pier's solid face on x 93.0
  and keeps that pier's own end stones (up to 0.17 m past, `WALL_END_SLACK`); it is cut on its west side at x 89.6, where
  the tile before it ends on its own pier (`pk_wall_garden_mx_w122`, replaces `_en134`). Wall tiles' solid spans:
  52.40-61.76, 61.70-71.06, 71.00-80.36, 80.30-89.66, 89.60-93.00.

## Step 4: the test (`native/demo/test_feel_b.cpp`)
- `kit_ground_seen` (new): reads the ground GLBs itself (a small reader for cozykit's files) and, with every piece
  imported, checks (1) no wall tile's seen surface (nearest point per 2 cm cell) lies behind a drawn static's face (the
  strip's statics and kit_frame_statics' own: the bed, the marks): at most 0.5 %; (2) the top tiles' walking surface is
  the rule's lane top within 1 cm on average, over the lane and on her band, and at most 1 % of it more than 3 cm above;
  (3) at most 3 % of the wall's face open to the bed; its top behind the slabs' nose in at least 94 % of the columns.
  Proved to catch the defect: on a copy of the data with the old block drawn it fails with 80.9 % hidden; with the top
  tiles 1.8 cm higher it fails with +1.83 cm (and 10 % of the lane above 3 cm).
- `kit_strike_marks` (new): every strike point carries one mark, within 8 cm of its rule point, at most 6 cm, worn brass;
  with the meshes the 20 marks of posts and bollards are discs and no pale patch; without them the 20 patches come back;
  the 13 hung pieces carry theirs in world_view.
- `kit_fallback`: counts the ground's stand-in (2: the block and its skin) and bed (1); a wall tile missing brings the
  blocks back and draws no bed.
- Phase B suite: 24 tests, 243 checks, green (gcc20).

## Step 5: the strike marks
`cozykit/kit.py place_marks`: for each piece that carries rule points (stage 1's `play_line_table.json`: a post's bar,
crown, bracket; a lantern's port; a bollard's cap; a bell; a board), the piece's surface nearest the camera within 4 / 7 /
10 cm of the rule point, 3 mm proud: 33 marks, all within 7 cm of their point (the bar's end toward the camera, the
crown's front, the arm's end, the cage's strut, the bell's waist, the board's face, the bollard cap's front edge).
lab_kit.json / probe_feel.json pieces carry `"marks"`. The lab draws them only with the piece's mesh: posts' and
bollards' as statics (`kit_mark_static`, `shape_sphere` 5 x 5 x 0.4 cm, tint `lab_polish_tint` #9A7840, no shadow), the
hung pieces' in world_view, turned with the swing about the pivot. Without the mesh: the old 12 cm patch (in the piece's
stand-in now; zone2_statics_owned gives a patch its thing). The polish colour at dusk is #9A7840 everywhere (looks
"polish" and the patches' tint; the white rig without a backdrop keeps #F6E7BE). The A9.2 test of the pale shapes (a
patch of 12 cm on every still point) still holds for the fallback.
A bollard's jolt (2 cm) moves the bollard, not its static mark: a 2 cm, 1 px slip for the 20 steps of its answer.

## Step 6: the join at x 52.4
Frame at camera x 52 (`previews/feel_lab/kit_engine/frame_52.jpg`): across the 1 m void, the strip's card stone (dark,
coursed) on the left, the kit's rubble on the right. Before the re-layout the kit's wall began with a ragged edge 5 to 20
cm east of the lip with the dark bed showing; now the first tile's own pier (the garden wall's 2 m pier, standing 0.2 m
proud of the rubble) is the wall's west end, cut 2 cm inside its ragged fringe exactly at the lip. It reads as a wall's
end, not a cut through rubble. The change of stone across the void stays (warm rubble against cool coursed stone): the
void is a natural break and the rest is the engine's light to judge. Moving the ground's west limit to the strip's start
is not presentation-only work here: zone 1's blocks have nine other tops (0 to 1.74 m), stage 1's manifest has no tiles
for them; it needs a new fit (logged, not done).

## Step 7: drafts
`previews/feel_lab/kit_engine/frame_{52,54,60,72,79,93,95.3}.jpg` (0.36 to 0.41 MB each; 95.3 is the camera of the
showpiece's `s4_perfect_plant`, the only replay still with the east join in view) and `frame_60_before_fix.jpg`; looked at
every one. Round Kit's `frame_{54,60,72,79,93}.png` removed (their painter's-order ground hid the defect).
probe_feel.json regenerated (`make -C native/demo probe_feel`; 42 statics, was 64 before the fix: the block, its skin and
the 20 patches moved into the kit); kit rebuilt with `python -m cozykit.kit` (51 assets, 0 errors; every file under 8 MB, the largest 3.03 MB; the rewritten ground tiles 1.26 to 1.78 MB).

## Step 8: the PC brief
`docs/handoff/briefs/feel_lab_pc_roundKit2.md`.

## Checks
- `bash native/mock_compile.sh`: all passed (uht_lint 0 errors).
- `pipeline/tests/test_setup.py`: 77 OK (no editor Python changed). `cozykit.validate` over all meshes: 158 files, 0 failed.
- First five-configuration run (before the east-end change): green, the four digests unchanged.
- Final five-configuration run (after the east-end change): `make -C native/demo test JOBS=2` green in gcc17, gcc20,
  clang17, clang20, asan; phase B 24 tests / 243 checks; the four records replay to 687493cdf1204f21, e8476e68a6db4556,
  34c1bfed92fb8254, 8425b391d40eb753 (unchanged); probe_feel.json identical to what feel_tool writes.
- `K5.jpg` / `K7.jpg` redrawn with the new ground and marks (draw_breath.py --names K --strips 5,7 --styles on --jpg;
  1.72 / 2.99 MB; the showpiece replays to its digest in the dump).
- Gate (`GATE_JOBS=2 GATE_TMP=/tmp/groundfix_gate bash tools/ci/gate.sh`, working-tree mode, HEAD 37b7e9b): all twelve
  steps green, 678 s.
