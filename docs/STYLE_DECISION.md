# SUNTURN — Style decision

Decided by the creative director after looking at the style-exploration renders
(`previews/_explore/`). Three techniques were commissioned; **B** finished with full export
proof, **A** produced all its scene renders (no final report — the run was stopped to save the
owner's usage quota), **C** (felt and paper craft) was never rendered.

## Decision: technique B is the base — "storybook cards" — with three grafts from A

**Base (from B, `pipeline/_explore/style_b_fluffy/`):**
- Hard things (buildings, props, rocks, puppets): bevelled low-to-mid-poly solids with baked
  hand-painted base-colour textures that carry visible brush variation, contact dirt and baked AO.
- Soft things (canopies, bushes, vines, grass): many alpha-masked cards with procedurally
  painted leaf-cluster textures and normals blended toward the canopy volume, layered warm-lit
  over cool-shadow leaves.
- It is **export-proven**: `previews/_explore/style_b_fluffy/from_glb.png` is rendered from the
  re-imported `.glb` files using only plain glTF PBR materials, and the look holds.
- Its puppets set the bar: see `closeup.png` (Lale's hat, braid, blush, kilim border, kettle;
  Lokum with his lantern).

**Grafts from A (`pipeline/_explore/style_a_clay/`):**
1. **Rock and landform sculpting.** A's fairy chimneys (soft cone with a darker cap, sagging
   and leaning) read as Cappadocia at a glance; B's chimney reads as a mushroom. Use A's softer,
   rounder sculpting for all organic rock and terrain.
2. **Meadow dressing.** A's scattered flower tufts and pebbles in the mid-ground make the
   ground feel alive. Every scene gets this layer.
3. **Far-layer colour.** A's hazy lavender / peach depth layers give real distance; B's far
   background is nearly blank. Follow ART_DIRECTION §1 rule 3: three to five readable layers.

**Corrections to B before it becomes the toolkit:**
- Foreground blur currently fills the bottom third of the frame with a dark soft mass. The
  foreground layer should *frame the edges*, not carpet the frame: keep it to the corners and
  lower edge (≤ 12 % of frame height on average), and reduce its blur slightly.
- Night: the tree canopies go almost black. Add a cool moon rim and a little sky fill so
  silhouettes keep their form (ART_DIRECTION §2: shadows are coloured, never just dark).
- Roof tiles and stone blocks are excellent — keep exactly that chunkiness everywhere.

## What this means for production
- `pipeline/cozykit` is seeded from B's modules (`sbk.py`, `texgen.py`, `assets.py`,
  `environment.py`, `look.py`, `scene.py`) and takes A's rock / terrain builders.
- B's full technical report (triangle counts, texture sizes, build and render times, bpy 5.3
  pitfalls) is in `docs/handoff/reports/style__style_b_fluffy.md`.
- Technique C remains unexplored. It is not needed; do not spend quota on it.
