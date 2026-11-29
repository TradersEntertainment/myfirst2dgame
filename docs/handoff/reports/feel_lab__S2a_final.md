# Feel lab pass S, stage 2a (the east end opens to the valley) — final report, round 2

Brief: `docs/handoff/briefs/feel_lab_passS2_east_end.md`. PC brief: `docs/handoff/briefs/feel_lab_pc_roundS2a.md`.
Progress log: `docs/handoff/reports/feel_lab__S2a_PROGRESS.md`. Date 2026-11-29. Round 2 for the jury
(`/tmp/east_r2/F0..F5.png`; kept as `previews/feel_lab/east/jury_r2_F*.jpg`; round 1's as `jury_r1_F*.jpg`).

**Sahip için:** Sokağın doğu ucu ikinci kez elden geçti. Artık yürünen yol da taş: arnavut kaldırımı, önünde aşınmış
bordür taşı, terasın ve sahanlıkların üstü düz taş levhalar; evlerin dibindeki kara şerit yükseltilmiş kaldırımın taş
yüzü oldu, vadinin önündeki kara çubuk ışık alan taş bir korkuluk. Konakta üç oda, son evde iki oda yanıyor, son evin
duvarında bir fener var; ışıkları kaldırıma düşüyor. Vadide tarla bantları, dağda kaya ve günün son pembe ışığı var.
PC'de henüz denenmedi.

## Round 1's jury and what round 2 did about each thing they named
| they named | round 2 |
|---|---|
| the lane top a flat brown band (all three, first) | the tops are cards that **lie** (`facing: up`): kerb lip, setts, a gutter line, leaves, cut from one top-down render (7 cards) |
| the black strip between the houses' feet and the lane | the lane's **back card** (z 1.22): the raised pavement's kerb face under the houses' feet (rubble, dressed kerb course on top, a quoin where it starts at x 78.7) |
| the parapet a black notched bar | the parapet is part of the back card from x 95.4: rubble, a projecting lit coping, a newel with its cap; the tile's own parapet is gone |
| slabs, steps and the leaning black slab at the pier read as grey boxes ("the vault point the most box-like") | the terrace's and landing's tops are flags, the step one long stone; the **west flanks** the camera sees are cards that stand side-on (`facing: west`): the terrace, the step, the landing (rubble with the kerb's end) and the gate pier (its own dressed blocks, the same courses as its face: the corner reads) |
| the pier's thin cap, no base | a plinth course and a two-stone cap (a slab and a block on it), each proud of the face |
| the retaining wall's vertical seams (ashlar stretch x 80.4-84.6, pier 88.8) and blotches | the wall from x 78.0 is rendered again as **one** stretch of rubble to the gate pier (`wall_m`), no ashlar, no pier, no lime patches; damp blotches halved |
| no warm light after F0 | the townhouse's balcony door, upper right and lower right rooms lit (curtains, the room's light spilling onto sill, balcony and street), the last house's two rooms, its wall lantern, a lit door on the upper terrace; their pools fall on the new tops and kerb face (the same lights stand in strip.py's world) |
| F1's blue polygon (the old far card's mountain in the sky gap) | a house on the upper terrace (x ~87, z 10.8) fills the gap, the terrace wall below it has its coping |
| the valley a flat gradient with stamped tree sprites; the mountain a flat wedge | fields (Voronoi land), contour bands and hedge lines painted into the valley's deep air, less haze; olives in groves and cypress rows (none behind her flight); the right-hand range higher with a broken ridge, rock and maquis, its summit holding the last rose light over the earth's shadow line |

## What the east end holds, left to right (game x; the camera rests at x 97 over the gap)
- **x 78.7, where the new work starts** (what the finished stretch's frame at x 70 sees ends at 77.86 on the wall,
  78.64 on the tops, 79.15 on the house tiles): a cross drain of dressed stones across the lane, the pavement face's
  quoin; the wall's new picture blends in over x 78.0-78.25.
- **x 79.4-86, the townhouse** (`layer_front_3.png` from x 79.2 is now the new render; crossfade 79.2-79.4, row gain
  0.96-1.04): three rooms lit, the others dark.
- **x 86-92, the garden** with its rubble wall and the plane tree; behind it the terrace wall with a coping and, on
  the upper terrace, a house with one lit door where the far card's flat mountain showed.
- **x 92-96, the row's last house** (`layer_front_4.png`, one render with the townhouse's part: no seam at x 92), its
  upper and ground-floor rooms lit, a wall lantern, the chimney stack, the cypress.
- **Under all of it, the lane:** the retaining wall (one rubble stretch), its kerb, the lane's tops (setts; the
  terrace x 93.5-97.5 and the upper landing x 101.1-103 in flags, the step x 100.5-101.1 one stone), the west flanks,
  the gate pier x 103-103.6 to y 4.3 with plinth and cap, the wall and the setts past the gate to x 106.6.
- **Behind the lane, the back card** (z 1.22, x 78.7-107.2): the pavement's kerb face to y 0.14 under the houses,
  the parapet (to y 0.5, a newel at x 95.4) from there on.
- **Beyond the parapet, the view** (`layer_view_1.jpg`, x 94.5-110, z 3.5): sky, the valley with its fields and
  groves falling into the haze, the range at the right with its rose summit, the far quarter small and low with its
  warm windows. **Nothing bright behind where she flies** (x 96-102, y 0.5-4): the pale sky and the fields only;
  the dark stand-in in F5 reads as a silhouette.

## The two things the director added
1. **The pale face at x 103.** Round 1 measured it as the old far card's raw east edge (the view card now covers it)
   and tinted the end wall's static `#2E2A25`. Round 2 adds the real answer: a **card on the flank itself**. The
   shell places a card by position only and its geometry is the GLB's, so `cozykit/cards.py` now builds quads that
   stand side-on (`facing: west`, normal -x, single-sided, 1 cm west of the face). The pier's flank card carries the
   pier's own dressed blocks (built face-on in the same render, the same courses as the pier's face) from the
   landing's top to y 4.3, emissive like every stone card: the perspective camera sees stone there, not the static.
   The tint stays as the fallback behind it.
2. **Every new picture carries its own light:** the tops are graded from a top-down render of the same dusk world
   (TOP_GAIN 3.2: a top faces the whole sky; set so the lane reads at the finished stretch's lane level), the back
   card at 2x the wall's gain (as lit as the houses' feet beside it), the flanks x0.9/0.84/0.76 of the wall (out of
   the south sky, toward the afterglow); the lit rooms' pools are rendered, not painted. Nits: house tiles and view
   1.1, every stone card (faces, tops, flanks, back) 1.8.

## Cards and tiles
- House row: **4 tiles** -> `bkd_gurup_front_0..3` (`front_2` = `layer_front_3.png`, changed from x 79.2; `front_3`
  = `layer_front_4.png`, re-rendered).
- Far layer: **2** -> `bkd_gurup_far_0` (unchanged) and `bkd_gurup_far_1` (the view, re-rendered).
- Strip: **38 cards** `bkd_serit_0..37`: 0-15 byte for byte as before; 16 (the long old card) changed east of x
  78.0 only; 17-20 the east faces, 21-23 the pier's cap slab, cap block and plinth, 24 the pier, 25 the wall past
  the gate; **26-32 the tops (lying)**,
  **33-36 the west flanks (side-on)**, **37 the lane's back (cut-out)**.
- `probe_feel.json` backdrop: **44 cards** (6 street + 38 strip; 11 of them with a `facing`).

**The one command that rebuilds them** (from `pipeline/`, the venv's python, `SUNTURN_RENDER_THREADS=2`; ~40 min):
`bash previz/street/_tmp/east_final2.sh && python -m cozykit.cards --append-from ../previews/street/east/east.json && python -m cozykit.strip && make -C ../native/demo probe_feel`
(the script is git-ignored; it runs `python -m previz.street.strip --round2 wall_m,tops_e,back_e --assemble-round2`
then `python -m previz.street.east --part front,band,view --assemble`).

## Checks
- Old stretch: frames 54, 62, 70 drawn from the new data are **pixel-identical** to the frames drawn before this pass
  (with and without `--sides`). The wall patch starts at x 78.0, not 77.9: `serit_16` is a JPEG, and at 77.9 its last
  8-pixel block seen by frame 70 changed by 1/255 (found by the comparison, fixed).
- Jury frames F0-F5 opened and compared with the brief's picture.
- C++: `LabCard.facing` (read, validated, written only when not front); `test_feel_b` backdrop_cards checks it.
  Python: `test_cozykit.CardFacingTests` (each facing's normal, winding and origin).
- `make -C native/demo test JOBS=2`: five configurations green; A/B/goal/breath replay to 687493cdf1204f21,
  e8476e68a6db4556, 34c1bfed92fb8254, 8425b391d40eb753 (unchanged: cards are drawn, not read).
- Gate (worktree, `GATE_JOBS=2`, `GATE_TMP=/tmp/s2a_gate_r2`): all 12 steps green, 604 s (`feel_lab__S2a_gate.txt`).

## Changed code
`pipeline/previz/street/east.py` (add_town: lit rooms, lantern, terrace house, coping; front from x 78.5 amending
`layer_front_3.png`; no parapet in the tile; the view's range, land, groves, haze), `pipeline/previz/street/strip.py`
(round 2 parts wall_m / tops_e / back_e, `--round2`, `--assemble-round2`; old parts unchanged),
`pipeline/cozykit/cards.py` (`facing`), `pipeline/cozykit/strip.py` (patches, tops, flanks, back),
`Sunturn/Source/Sunturn/Shell/Demo/st_feel_lab.{h,cpp}` (`LabCard.facing`: data only, the shell places as before),
`native/demo/feel_tool.cpp` (writes it), `native/demo/test_feel_b.cpp`, `pipeline/tests/test_cozykit.py`,
`native/demo/draw_street.py` (lying cards, painter's order, posts behind the back card). `render.py`, `post.py`,
`backdrop.py` untouched.

## Unverified until the PC round
- **Lying cards in the engine** (new): that the importer keeps the GLB's flat and side-on quads as built, that they
  face the camera (single-sided), that a top 6 mm over its block's top skin shows without z-fighting, and whether a
  top seen at this grazing angle shimmers while the camera moves (the cards' textures may have no mips: if so, the
  tops want mips; the PC brief asks).
- The back card hiding the posts' feet (they stand at z 1.66 behind it: on the pavement, which is right; the sketch
  clips them, the engine's depth test should do the same).
- The brightness of the tops against the old lane's lit top skin west of x 78.7 (the draw shows the skin's K2
  response; the engine lights the skin), of the back card and flanks against the wall, of the re-rendered tiles; the
  start against `S2_start.jpg`; the frame rate with 44 cards; the zip.

## Still weak
- Where the new work starts (x 78.7, the left 75-150 px of F1) the old lane's flat top and the old tile's dark band
  under the houses meet the new stone: a cross drain and a quoin mark it, but it is a visible start.
- The view still slides like a near layer on the approach x 85-97 (the price of keeping the finished stretch exact).
- The valley's fields are painted bands over a smooth render, not modelled terraces; the far quarter is small.
- The pier's flank is a tall dark face (2 m deep, as the strip is): honest, but heavy beside the slim view.
- The lit panes are emissive curtains, not rooms (no depth behind them); the cypress is still a near-black mass.
