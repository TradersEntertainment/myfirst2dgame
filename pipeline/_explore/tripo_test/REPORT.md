# Tripo style test, 2026-11-27 (PC session): INCOMPLETE

**Status: one of the planned ~14 generations was made.** The second generation call was blocked by
this session's permission system (category "Destructive or Unwanted Actions"). It treats spending the
owner's paid Tripo credits on instruction from another session as an action the owner has to approve
themselves. I did not try to get round the block. The owner, or the director through the owner, has to
allow it, for example by approving it in a live session, or by adding a permission rule for the
relay command, before the rest of the set can be generated. Everything below describes what was
done and seen.

Files here: `glb_stats.py`, `manifest.json`, `tripo_tools.txt` (the full tool list and the verbatim
descriptions of the main tools), `test_tortoise/text.glb` + `text_preview.webp`, and the two reference
crops `test_tortoise/reference_image.png` and `test_chimney_house/reference_image.png` (made, not
used). `_big/` is git-ignored and empty.

## 1. How the tools were reached

- This session started before the server was added, so no `tripo` tools were available here.
- `claude mcp list`: `tripo: https://msapi.tripo3d.ai/mcp (HTTP) - Connected`; `claude mcp get tripo`:
  user scope, connected, OAuth client configured.
- Relay: `claude -p "<instruction>" --allowedTools "mcp__tripo ToolSearch" --output-format json --model haiku`,
  run from `%TEMP%\tripo_relay` (outside the repository). `ToolSearch` had to be allowed too: the relay's
  Tripo tools are deferred, so it needs ToolSearch to load their schemas. It is read-only. No wider
  permission flag was used. The relay costs about $0.003-0.015 per call (Haiku). It only made Tripo calls;
  downloads, files and git were done here.

## 2. Tool list (39 tools; details in `tripo_tools.txt`)

Generation: `tripo_text_to_model`, `tripo_image_to_model`, `tripo_multiview_to_model`,
`tripo_generate_multiview_images` (front / left / right / back views from one of OUR images; not from text),
`tripo_texture_model` (retexture with prompt, image or style image), `tripo_generate_pbr`,
`tripo_texture_upscale`, `tripo_upscale_image`, `tripo_split_image`.
Topology: `tripo_smart_low_poly_model` (textured, part-based reduction, 500-20000 triangles or ≤10000 quads,
optional bake; needs part names), `tripo_remesh_model` (untextured models only, 500-50000, tris or quads),
`tripo_uv_unwrap`. Parts: `tripo_segment_model`, `tripo_complete_model`. Animation: `tripo_rig_model`
(biped, quadruped, avian, ...; spec tripo / mixamo / unreal / unity / ...), `tripo_text_to_motion`,
`tripo_retarget_model`, motion presets. I/O: `tripo_export_model` (glb, fbx, obj, stl, usdz, 3mf; texture size
512-8192; orientation; pack_uv), `tripo_import_model`, upload grants for images / models, and get / list /
cancel / recover-by-idempotency-key tools.

Options that matter to us (`tripo_text_to_model` / `image_to_model`):
- `family`: `hd` (versions v2.5-20250123, v3.0-20250812, v3.1-20260211) or `smart_mesh` (Nexus-v1.0-20260214
  triangles ≤20000; Nexus-v2.0-20260801 ≤25000 quads / ≤50000 triangles, `symmetry` option, quads by default).
- `face_limit`: "requested ..., not a guaranteed output count". HD default = the maximum (1,000,000 triangles,
  2,000,000 with v3.1 `geometry_quality=detailed`); Smart Mesh default 500.
- `texture` / `pbr` / `texture_quality` (standard 2K, detailed 4K, extreme 8K; "higher tiers require plan
  entitlement and cost additional credits") / `delight` ("remove baked lighting from textures").
- `negative_prompt` (HD only), `generate_parts` + `segmentation_granularity` (HD, untextured only), `quad`.
- **No text-to-image tool**: an "image" variant needs our own image (upload grant + HTTP PUT).

**Costs and balance: not available through this MCP.** No tool reports the balance or prices. Every
generating tool's description says: "This tool does not verify account balance, remaining allowances or
account-specific charges, and cannot guarantee a spending cap." The task and asset records carry no
credit field either. So the running tally cannot be verified here: credits used = **1 text-to-model call (HD
v3.1, texture + PBR, 2K, delight, face limit 50k)**, cost unknown. The owner can read the real figure in
the Tripo Studio account's credit history. The budget rules (1,500 total, ≤150 per call) therefore cannot
be enforced from the tool side; only by counting calls.

## 3. test_tortoise / text (the only result)

- Call: `tripo_text_to_model`, key `st-tortoise-text-1`, `family=hd`, `model_version=v3.1-20260211`,
  `texture=true`, `pbr=true`, `texture_quality=standard`, `delight=true`, `face_limit=50000`, prompt and
  negative prompt in `manifest.json` (generic description; no names). Task `01a21df5-...`, server time
  **106 s** (submit 17:02:23, finished 17:04:09 UTC). Signed URLs expire 2026-11-28 17:04:45 UTC.
- File (`glb_stats.py`): 3.78 MB, generator `gltfpack 1.2`, **extensions `EXT_meshopt_compression` and
  `KHR_mesh_quantization`** (Blender's importer must support meshopt, or the file has to be decompressed
  first, e.g. with gltfpack / gltf-transform). 1 mesh, 1 primitive, **1 material**, **49,224 triangles**,
  28,748 vertices, textures: Color 2048² JPEG, ORM 2048² JPEG, NormalGL 2048² PNG. Bounding box
  1.00 x 0.87 x 0.65 (glTF units): **normalised to a 1-unit box with the pivot at the centre**, not to real
  size and not standing on its origin, so it would need rescaling to 0.38 m and a re-pivot.
- Against our contract (TECH_SPEC 6.1): one mesh and one material fit. **49k triangles is about 3x a hero
  prop (15k) and 6x what I would give a tortoise (8k)**, so it needs decimation or the low-poly route.
  Plain PBR maps, fine.
- Looking at `text_preview.webp`: clearly stylized and readable, a pleasant cartoon tortoise. Against our
  target (chunky clay / felt / wood toy, soft bevels, matte painted):
  - Proportion: the neck is long and held upright like a periscope, with a big frog-like head. Ours would
    be a short, low, wrinkly neck under heavy lids. The shell is a medium dome, not "high, slightly lopsided".
  - Surface: sculpted, game-character detail (scaly skin pattern on the legs, chiselled scute rims, glossy
    highlights in the preview). That reads as "stylized game asset", not "handmade miniature". Our style has
    fewer, bigger forms.
  - Colour: olive green and orange-tan shell, broadly right; scutes are not hexagonal with honey centres and
    olive-brown rims.
  - Brief: the lantern is there and well formed (a brass cage lantern on the shell; candle not clearly
    visible). **The leather strap went to the wrong place**: it is a collar round the neck, not a strap round
    the shell holding the lantern. No extra legs, nothing fused that I can see from one view.
  - Baked light: the preview is a lit render, so the texture itself has to be checked in Blender; `delight`
    was on.
  - Clean-up for our use: decimate to ~8k, rescale and re-pivot, shorten and lower the neck, re-sculpt the
    shell higher, move the strap, and repaint or simplify the texture towards flat painted areas. That is
    most of a remodel. As a blocking or reference model it is quick (under 2 minutes).

## 4. What I could not do

- Everything except the tortoise text variant: tortoise `lowpoly` and `image`, and all variants of rooster,
  cat, donkey, chimney house and fountain. Reason: the session's permission check blocked further
  credit-spending calls.
- Credits before / after: no tool gives them (section 2).
- Image variants: the reference crops exist, but they are weak inputs. Both are strongly blurred by the
  source renders' depth of field; the chimney crop is partly hidden by a tree and carries baked dusk light.
  A clean, sharp three-quarter render of each object from Blender would be a far better image-to-3D input.

## 5. First impression (one sample, so weak evidence)

Tripo HD makes a coherent, textured, stylized model from a paragraph in under two minutes, with clean single-
mesh / single-material output and sensible PBR maps. But it drifts towards a generic "stylized game asset"
look: fine sculpted detail, character proportions it chooses itself, and accessories put where it likes. That is not our
chunky handmade miniature. On this sample I would use it for reference / blocking and for background props
whose exact form does not matter (pots, crates, rocks, market clutter), where decimation plus a texture pass
is cheap. I would not use it for named characters or companions without a full remodel. The low-poly
(`smart_mesh` Nexus) route, which the test was meant to compare, is still untested, and it matters
most for our triangle budgets.
