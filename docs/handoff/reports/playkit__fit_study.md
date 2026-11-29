# The play line from generated pieces, stage 1 — study and fit (report)

**Sahibine (Türkçe):**
1. Oyun çizgisindeki her demir şey (6 lamba direği, 6 babalık, 3 çan, 4 tabela, 2 kapı lambası) artık elimizdeki
   Tripo parçalarından kesilip birleştirilerek yapıldı; kuralın hiçbir vuruş noktası yerinden oynamadı.
2. Yürüdüğü zemin de üretilmiş taştan: bahçe duvarının moloz yüzü şeridin altındaki duvar, taş merdivenin basamakları
   şeridin üstü oldu; oyun boyunda tek bir duvar gibi okunuyor, yakından bakınca birkaç dikiş belli.
3. Eksikler: vuruş noktalarında "kullanılmaktan parlamış metal" izi henüz yok (laboratuvarın parlak yamaları duruyor),
   çan yeşil pas renginde, babalıklar demir değil taş; motora takmak 2. aşamanın işi.

From the technical artist (playkit, stage 1), 2026-11-29. Brief `docs/handoff/briefs/play_line_kit_fit.md` and the
coordinator's widening of the same day (no round 3 for now: serve every kind from the pieces on disk; the ground is
in scope). Progress log: `playkit__fit_PROGRESS.md`.

**Rebuild everything (one command, from the repository root):** `bash pipeline/playkit/build.sh`
(decode, table, fit, ground, check sheet, per-piece renders, 7 frames x 2 layers, export, composites; ~45 min on one
CPU thread, every Blender step under `nice -n 19`, one at a time; `SUNTURN_RENDER_DEVICE=GPU` on the PC).

## 1. The table of the play line (`pipeline/playkit/out/play_line_table.json`, `python -m playkit.table`)

From `feel_tool probe-json` / `dump-strip` and `st_feel_lab.cpp` (zone2_statics, world_view, build_zone2_world).
Lane G = -0.46, play plane z 0.35. Points are relative to the foot (x, G) unless said.

| kind | things (foot x) | rule points rel. foot | moving part, pivot rel. foot | lab primitive today |
|---|---|---|---|---|
| lamp post (full) | post_1..4 (54, 57.3, 60.6, 63.9) | bar (0, 1.40), port (0, 2.20), crown (0, 2.60), bracket (0.45, 2.10) | lantern, pivot (0, 2.40), hangs 0.36 | shaft 0.10 x 2.48, bar 0.56, crown sphere, arm 0.50, lantern box 0.24 x 0.36 |
| lamp post (plain) | post_5, post_6 (67.2, 70.5) | bar (0, 1.40), port (0, 2.20) | lantern, pivot (0, 2.40) | the same without crown and arm |
| bollard | bollard_1..6 (56.15, 59.45, 66.05, 69.35, 76.8, 78.9) | cap (0, 0.60) | none | cylinder 0.24 x 0.54 + brass cap |
| bell | bell (62.3, G+2.5), high_bell (70.0, G+5.25), lane_bell (80.0, G+2.45) | the bell point | bell, pivot 0.28 above the point, body 0.30 x 0.40, bottom 0.46 below pivot | gallows post at +0.6 / +1.2 / -0.6 (posts 62.9, 71.2, 79.4), arm 0.45 above the point |
| sign | sign_1..4 (72.2, 73.7, 77.9, 80.8; boards G+2.15, 1.95, 1.85, 2.05) | board centre | board + rods, pivot at G+2.6 | ONE gallows for all four: post x 76.5, arm 8.9 m |
| door-lamp post (dressing, zone 3) | 81.6, 89.6 (z 1.66) | none | none | cylinder 0.12 x 2.4 |
| ground | strip blocks x 52.4-93 (and zone 1, the vault terrace) | lane top y G, front face z -0.8 | — | chalk cubes + the strip's stone cards (bkd_serit) |

**Found:** the lab's sign gallows is one post at x 76.5 with an 8.9 m arm across the lane (the long pale rail in
`feel_lab_roundN/hit_13`): since pass M appended sign_3/sign_4, `zone2_statics` spans min..max of all signs. The code
comment meant one post at 72.95 for sign_1/sign_2. My fit gives each sign group its own post (below); stage 2 should
drop that 8.9 m arm.

## 2. Each kind: fits, joined, or waits

All from round 1 (`pipeline/_explore/street_kit/round1/`). Measured on the result (`_cache/fit.json`, also in the
manifest as `fitted_features`); check sheet with the rule points as red crosses: `previews/feel_lab/kit/check_fit.jpg`.

- **Lamp post (full) — fits, joined from two pieces.** `env_lamp_post` cut in five and stacked (no stretch): its
  plinth and cast foot (scale 0.75), a cut length of its fluted shaft, its collar with the ladder cross-bar (bar
  centre on the rule's bar: measured 1.404), a second shaft length, and its head at 0.667 so its finial tip is the
  crown (2.600) and its cage's pane band is centred on the port. The head is cut again: the **cage moves** (pivot
  (0, 2.40), at the roof's underside), the **roof and finial stay on the post** (the crown does not swing, as the
  rule has it). The pale burner inside the cage is cut away (our flame and glow show through). The **bracket** is a
  second piece's arm on the column at 2.10: variant a the bell bracket's scroll arm (tip 0.477, 2.120), b the shop
  sign's straight arm with its tie rod (0.470, 2.103), c the wall lantern's scroll arm (0.426, 2.061: 2 cm short,
  4 cm low — the smith's scroll ends lower; inside the strike patch of 0.12). The lantern's bbox middle is 2.156
  (struts hang below the panes), its pane band's middle is 2.20 by construction.
- **Lamp post (plain) — fits** (same column and lantern, no finial, no arm: no crown and no bracket to find).
- **Lantern — fits** (the lamp post's own cage, two turns). The panes of this piece were already open; the panes
  that came back **white** are the wall lantern's: those are cut on the door lamps (2,0xx faces by colour: lum > 0.5,
  saturation < 0.1, inside the lantern).
- **Bollard — fits, one piece.** `env_bollard_chain` at 0.857 (0.60 m), its rounded top is the cap (0.600), three
  turns. It is **rubble stone with an iron ring, not cast iron with a brass cap** as the S2b picture wants: it
  reads as a bollard of this street, but the cap's worn brass is not there.
- **Bell — fits, joined from two pieces.** `env_bell_bracket` cut at the hanger link: bell, clapper, pull chain and
  ring move (scale 1.47: body 0.315 wide, its centre exactly 0.28 under the pivot). Its bracket arm goes on a post
  made from the lamp post's foot and shaft (gallows), at the rule's offsets (0.6 / 1.2 / -0.6); the arm's straight
  bar is lengthened (by 0.14 m and 0.74 m: the high bell's 1.2 m arm has a stretched texture on that bar, not seen at
  game size). The bell is **verdigris green**, as generated, not dark bronze.
- **Sign — fits, joined from two pieces.** `env_shop_sign` cut at its chains: the board (0.60 x 0.29 at 0.75; the
  lab's is 0.52 x 0.34) and its two chains move; the chains are lengthened to the rule's drop by stacking copies of
  the piece's own chain (2 to 9 copies; board centres within 9 mm of the rule). Posts: **sign_1 and sign_2 share one
  post at x 72.95** (arms both ways, straight bar lengthened); sign_3's post at 77.5 (west), sign_4's at 81.2 (east).
  The first try gave sign_1 its own post at 71.8: with post 6 (70.5) and the high bell's post (71.2) it made a fence
  of three posts in 1.3 m (seen in the first frame_70); fixed.
- **Door-lamp post (zone 3 dressing) — joined from two pieces:** lamp post column + the whole wall lantern arm (its
  white panes cut, the stone wall plate cut), two mirrored variants.
- **Her pole** — stays the lab's stand-in (coordinator's ruling).
- **Wall under the lane — from generated stone, holds** (section 4).
- **Lane top — from generated stone, holds** (section 4).
- **Nothing waits for round 3.** What would still be better from round 3: a lamp post with an arm (the lantern
  hanging from it instead of sitting on the shaft), a marble or cast-iron bollard with a brass cap, a dark bronze
  bell, a tin sign; none blocks stage 2.

Variants along the strip are chosen by a seeded choice (`SEED` in `scene.py`) that never repeats a neighbour:
full posts a/b/c (column turned 0/90/180, shaft cut at another phase, three arms), plain posts a/b, lanterns a/b,
bollards a/b/c. A new piece drops in by one line: `fit.py` builds per kind from a piece table (LAMP, BELLB, SIGNP,
WLA, BOLL dicts: source id and its measured features), `scene.placements` maps kinds to asset names.

## 3. Pictures (all opened and looked at)

- Check sheet (rule points on the features): `previews/feel_lab/kit/check_fit.jpg`.
- Per piece, from the game camera at 21 m, 24.7 deg, dusk light, a lit flame in the lanterns, 3x the frame's pixels:
  `previews/feel_lab/kit/pieces/<asset>.png`; all on one sheet: `previews/feel_lab/kit/pieces_sheet.jpg`.
  Best: `pieces/pk_post_full_a.png` (column, cross-bar, bell-bracket scroll arm: a smith's post) and
  `pieces/pk_door_lamp_a.png`. Worst: `pieces/pk_gallows_high_bell.png` (a 5.9 m thin column with the shaft's small
  side rungs repeated eight times, and a 1.2 m stretched bar) and `pieces/pk_lantern_a.png` (a small dark cage; a
  fragment of the burner's top is left inside).
- Draft frames (iron only, the street and wall are draw_street's cards): `previews/feel_lab/kit/frame_<x>.jpg`;
  with the generated ground: `frame_<x>_ground.jpg`; x = 54, 60, 62, 70, 72, 79, 80.
- Beside the engine: `frame_54_vs_engine.jpg`, `frame_60_vs_engine.jpg`, `frame_72_vs_engine.jpg`,
  `frame_79_vs_engine.jpg` (and `_ground_vs_engine`). The engine stills' camera x was found by correlating each
  still's house row with draw_street's composite at x 50..85 (0.5 m steps): strip_S_54 -> 54.5 (0.78),
  **strip_S_62 -> 57.0 (0.62), strip_S_70 -> 60.0 (0.76)** (both named a few metres off), hit_07 -> 56.5 (0.83),
  hit_13 -> 72 (0.25, weak), hit_15 -> 79 by the post at 76.5 (corr. weak; that camera is higher). No engine still
  exists at 62, 70 or 80 with a good match; those frames stand alone.

**What I saw.**
- *Iron of this street, or pasted on?* It reads as old cast iron of this street: dark, rust-brown, cool where the
  sky reaches it, warm beside the two lit lamps; the plinths stand on the lane; no outline. Beside the engine's
  chalk rods it is a different world. What still reads pasted: the posts are a touch warmer/browner than the dusk
  cards around them, and the lit lantern's glow is drawn by my compositor (a stand-in for the engine's glow quads).
- *Strike points findable at the game's size?* Partly. Against a lit wall the cross-bar, the finial (crown), the
  bracket arm and the boards read as clear dark silhouettes; against the dark stair (x 58-61) and the dark doorways
  the posts dissolve. The bar's cross arms are 0.75 m wide and read better than the lab's; the crown is a small
  finial. **Without the worn-bright sign of use these points are not findable in the dark**; that sign is not on
  the meshes yet (section 5).
- *Toy?* Nothing reads as a toy. The bollards are pale stone and read as stone, not as iron: honest but off the
  brief's picture. The high bell's tall gallows is the weakest silhouette (a bare pole). The small side rungs of
  the lamp post's shaft repeat on every tall column (gallows, sign posts): at game size they read as ladder steps,
  which suits a lamplighter's street, but on the 5.9 m column they are a pattern.

## 4. The ground

- **Wall under the lane:** `env_garden_gate`. Its wall stands diagonally in the file (turned 139 deg by its plan's
  principal axis, `ground.aligned_garden`); its **back face** is clean rubble 6.9 x 1.66 m (no gate, bench or
  bougainvillea; the few magenta faces cut by colour). Used as **one course 2.34 m tall** (scale 1.41) from the cope
  down to the frame's lowest line (~y -3.0), copies 9.7 m long, plain / mirrored / turned / flipped, never the same as
  the neighbour, joints overlapped 4 cm, front at z -0.8 (the blocks' face). A first try with two courses at 0.70
  showed the course joint as two walls stacked; one course holds. **Verdict: it holds as one rubble retaining wall
  at game size** (`frame_62_ground.jpg`, `frame_72_ground.jpg`); looking hard you see the tile joints every 9.7 m and
  the garden wall's own pier joint as vertical seams, and the stones are large (0.4-0.5 m). It is browner and
  lighter than the engine's near-black wall card.
- **Lane top:** `env_step_street`, four of its steps (z 0.28-0.92 in the piece), each cut as riser + tread (2.7 m x
  0.37 m): the front row keeps its riser as the cope course over the wall (0.2 m), five rows behind are treads only,
  to z 1.2; seeded step and mirror choice, rows offset half a step. **Holds**: reads as worn slabs with a nosing.
- **Not used:** `env_house_cumba` / `env_house_plaster_stair` ground floors (clean rubble strips only 0.75-1.0 m
  wide between doors and windows, beige with mortar: they would make a patchwork beside the garden face);
  `env_house_stone` (plastered, not stone).
- **Coverage:** x 52.4-93 (zones 2-3). Zone 1 (steps, gap, void channel) and the vault terrace (93-103) are still
  the strip's cards: at x 54 the frame shows the join at x 52.4 (grey card wall left, warm rubble right).

## 5. What stage 2 must add

**To the lab's data** (`st_feel_lab.cpp` / `probe_feel.json`): per static and moving part an `asset` name and a
`pivot` from `pipeline/playkit/out/manifest.json` (`placements`: asset, scene position of its origin, thing, role;
the moving parts' origin IS the rule's pivot), the primitive kept as fallback. Concretely: posts -> `pk_post_full_*`
/ `pk_post_plain_*` at the foot; lantern parts -> `pk_lantern_*` at (x, G+2.40) instead of the glass box; bollards
-> `pk_bollard_*`; bells -> `pk_bell` at the bell's pivot + `pk_gallows_<id>` at the gallows foot; signs ->
`pk_board_<id>` at (x, G+2.6) + `pk_signpost_pair_1_2` (72.95), `pk_signpost_sign_3` (77.5), `pk_signpost_sign_4`
(81.2), and **remove the 8.9 m sign gallows**; door lamps -> `pk_door_lamp_a/b`; ground -> `pk_wall_garden` and
`pk_top_step*/pk_top_tread*` with the placements' `scale` (negative x and/or z = mirrored/turned; the engine must
accept negative scale or the stage must bake the four variants). The seeded variant choice is in the manifest;
the lab should read it, not re-roll it. **The worn-bright sign of use**: the manifest has every rule point in each
asset's frame: stage 2 should paint it as a material mask (a polished, lighter metal disc ~0.12 m round each point,
one language for all kinds) or keep the lab's polish quads until then.

**To the shell** (`SunturnProbeDemo.cpp`): a part or static that names an asset is drawn with that static mesh at
unit scale (scale only where the placement says -1), else as today; meshes in their own content folder the owner's
zip keeps; struck iron shudders as S2b item 3 says (posts and bollards are statics today).

## 6. Still wrong to my eye, and not done or not verified

- **Not done:** the worn-bright strike marks on the meshes; the bell's colour (verdigris, not dark bronze); a cast
  bollard with a brass cap (we only have stone); zone 1 and the vault terrace ground.
- **Not verified:** nothing ran in Unreal. The GLBs were checked only by reading them back (`glb_stats.py`: 1024 px
  textures, 1.2-2.9 MB, 15,000 / 5,000 / 12,000 triangles). **The decimated meshes were not rendered** (all pictures
  use the full-resolution fit, 20-54k triangles per asset); the glTF -> Unreal axis conversion is stated in the
  manifest but must be checked once on the PC (a post must stand up, its arm toward +X). The draft frames are
  Cycles over draw_street's flat cards, not the engine's lighting; my flame glows are a compositor stand-in.
- **Weak:** the lamp post's lantern sits on its shaft (the rule wants it to hang and swing; the cage swings about
  its roof, which a post-top lantern would not do); the crown is a small finial; tall columns repeat the shaft's
  side rungs; the posts are slightly warm/brown; the ground wall is lighter than the engine's; the frames at 62, 70
  and 80 have no engine still to stand beside.

## Files

`pipeline/playkit/`: `common.py`, `bl.py` (Blender helpers), `measure.py`, `table.py`, `fit.py`, `ground.py`,
`scene.py` (placements, camera, dusk light), `render.py`, `compose.py` (imports native/demo/draw_street.py, read only),
`check.py`, `sheet.py`, `export.py`, `build.sh`. Out: `out/play_line_table.json`, `out/manifest.json`,
`out/meshes/*.glb` (32 files, 58 MB). Pictures: `previews/feel_lab/kit/`.
