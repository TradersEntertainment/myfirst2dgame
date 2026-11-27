# Tripo evaluation (Linux side)

The PC helper generates with the Tripo MCP and pushes the raw files to `pipeline/_explore/tripo_test/`
(its own REPORT.md and manifest.json are there). This folder holds what the director did with them here.

## State on 2026-11-27 (evening)
- **One sample only** (`test_tortoise/text.glb`). The helper's permission system stopped the second
  credit-spending call: spending the owner's paid credits on another session's instruction needs the owner's own
  approval in that session. Nobody worked around it. To continue, the owner types the approval into the PC helper
  session ("Sunturn — PC derleme mühendisi"); the task brief with the six assets and the 1,500-credit cap is in
  that session's history and in the manifest's `not_generated` list.
- The Tripo MCP reports neither balance nor cost: a budget can only be kept by counting calls.

## How to look at a Tripo file here
1. Tripo's GLB uses `EXT_meshopt_compression` + `KHR_mesh_quantization`; the bpy wheel has no meshopt bridge,
   so decode first (Node, packages `@gltf-transform/core`, `/extensions`, `/functions`, `meshoptimizer`
   installed in a scratch folder):
   `node unpack_meshopt.mjs <in.glb> <out.glb>`
2. `python side_by_side.py <plain.glb> <out.png> <yaw>` builds the style-B test diorama at dawn and places the
   model twice next to our own Lokum (as generated, and with a matte material: roughness 0.85, no normal map).
   Tripo models are normalised to a 1-unit box centred on the origin with the front toward +X; the script
   rescales to 0.38 m and stands the model on the ground.

## What the first sample shows (`previews/_explore/tripo_eval/tortoise_side_by_side.jpg`)
- At the game's viewing distance the palette and the toy feel sit better in our light than the studio preview
  suggests; the fine sculpted detail is invisible at that size.
- 49,224 triangles, three 2048 px maps (colour, ORM, normal), one mesh, one material: 3-6 times our triangle
  budget, so decimation or Tripo's low-poly route is mandatory (untested).
- It does not follow the brief closely (long upright neck, strap as a collar, small unlit lantern).
- First impression, weak evidence: usable for background animals and clutter after scale / pivot / decimate /
  matte; not for the rigid-part hero puppets (Lale, Lokum), which stay hand-built.

## Evaluation of both sets (sub-agent, 2026-11-27 night)
See `EVALUATION.md`: measurements of all 14 set-1 files and all 10 set-2 files, the style-B diorama sheets,
the neutral-stage renders for the new direction, the ingest prototype (`ingest.py`, eight committed contract
files in `ingested/`, all passing `cozykit.validate`), proposals for `cozykit/ingest.py`, and the per-class
recipe. Pictures: `previews/_explore/tripo_eval/`.
