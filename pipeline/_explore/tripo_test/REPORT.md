# Tripo style test, 2026-11-27 (PC session)

**Status: complete. 14 generations, all succeeded.** That is six assets: text and low-poly variants for
all six, plus image variants for the tortoise and the chimney house. The first attempt stopped after one call at a
permission block (credit spending on another session's instruction). The owner then approved it in this
session in their own words: "Tripo denemesine devam et. Bu görev için 4.500 krediye kadar harcamana izin
veriyorum." ("Continue the Tripo test; you may spend up to 4,500 credits on this task.")

Files: `manifest.json` (every call: tool, all parameters incl. the full prompt, task / model id, server seconds,
stats, URL path and expiry), `glb_stats.py`, `tripo_tools.txt` (tool list + verbatim descriptions),
`<asset>/<variant>.glb` + `<variant>_preview.webp` (Tripo's own render, white background), and
`test_tortoise/reference_image.png` / `test_chimney_house/reference_image.png` (image-variant inputs). All 14
GLBs are 1.7-3.8 MB, **37.9 MB in total**, so all are committed; `_big/` is unused.

## 1. Access

- This session started before the server existed, so it has no `tripo` tools. `claude mcp list`:
  `tripo: https://msapi.tripo3d.ai/mcp (HTTP) - Connected` (user scope, OAuth client configured).
- **Relay**: `claude -p "<instruction>" --allowedTools "mcp__tripo ToolSearch" --output-format json --model haiku`,
  run in `%TEMP%\tripo_relay` (outside the repo). `ToolSearch` is needed because the relay's Tripo tools are
  deferred; it only loads schemas. No wider permission flag. Relay cost $0.003-0.015 per call. The relay only
  called Tripo tools; uploads (HTTP PUT), downloads, files and git were done here. Polling: one relay call
  every 30 s or more.

## 2. Tools and options (39 tools; details in `tripo_tools.txt`)

Generation: `tripo_text_to_model`, `tripo_image_to_model`, `tripo_multiview_to_model`,
`tripo_generate_multiview_images` (views from one of OUR images), `tripo_texture_model` (retexture with
prompt / image / style image), `tripo_generate_pbr`, `tripo_texture_upscale`, `tripo_upscale_image`,
`tripo_split_image`. Topology: `tripo_smart_low_poly_model` (textured, part-based, 500-20000 tris or ≤10000
quads, optional bake; needs part names), `tripo_remesh_model` (untextured only, 500-50000), `tripo_uv_unwrap`.
Parts: `tripo_segment_model`, `tripo_complete_model`. Animation: `tripo_rig_model` (biped / quadruped / avian /
...; skeleton spec tripo, mixamo, unreal, unity, ...), `tripo_text_to_motion`, `tripo_retarget_model`, motion
presets. I/O: `tripo_export_model` (glb / fbx / obj / stl / usdz / 3mf, texture size 512-8192, orientation,
pack_uv), `tripo_import_model`, upload grants, get / list / cancel / recover-by-key.
**There is no text-to-image tool.**

Options that matter (`text_to_model` / `image_to_model`): `family` `hd` (v2.5, v3.0, v3.1) or `smart_mesh`
(Nexus v1 ≤20k tris; Nexus v2 ≤50k tris / ≤25k quads, `symmetry`, quads by default); `face_limit` is
"requested ..., not a guaranteed output count" (HD default = maximum, 1M tris); `texture`, `pbr`,
`texture_quality` standard 2K / detailed 4K / extreme 8K ("higher tiers ... cost additional credits"),
`delight` (remove baked light); `negative_prompt` (HD only); `generate_parts` (HD, untextured only).

Settings used: HD = `v3.1-20260211`, texture + PBR, 2K, delight, face_limit 50000, negative prompt.
Low-poly = `smart_mesh` `Nexus-v2.0-20260801`, triangles (`quad=false`), texture + PBR, 2K, delight,
face_limit = our budget (tortoise 8k, rooster 4k, cat 4k, donkey 6k, house 20k, fountain 8k). Image = HD with
the same settings and the uploaded reference.

## 3. Credits

**No tool reports the balance or a price, and the task / asset records carry no credit field.** Every
generating tool says it "does not verify account balance ... and cannot guarantee a spending cap". So the
only control was counting calls: **14 generation calls** (6 HD text, 6 Smart Mesh text, 2 HD image) plus 2
free upload grants. No retries, no failures, no exports, no texture upscales. The real credit figure has to be
read in the Tripo Studio account history; I cannot verify it from here. Fourteen calls cannot plausibly
exceed the 4,500-credit approval unless a single call costs more than about 320 credits.

## 4. Results

Contract recap (TECH_SPEC 6.1): one mesh per file, 1-3 materials, plain glTF PBR. Budgets: hero prop 15k, medium
4k, small 1.2k, tree 7k, building 20k. **Every file** is: 1 mesh, 1 primitive, 1 material,
textures Color 2048² JPEG + ORM 2048² JPEG + NormalGL 2048² PNG, generator `gltfpack 1.2` with
**`EXT_meshopt_compression` + `KHR_mesh_quantization`**, and **normalised so the longest side is 1.0 unit with
the pivot at the centre**. So every asset needs: meshopt decode for Blender (or `gltfpack -noq` /
gltf-transform), rescaling to real size, a pivot moved to the base, and re-orientation where the longest axis is
not the intended one. No skins, no animations.

| Asset | Variant | Triangles (asked) | Server s | Budget |
|---|---|---|---|---|
| tortoise | text (HD) | 49,224 (50k) | 107 | 8k target: 6x over |
| tortoise | lowpoly | 8,553 (8k) | 60 | ≈ target (+7 %) |
| tortoise | image (HD) | 47,826 (50k) | 75 | 6x over |
| rooster | text | 48,052 | 94 | medium 4k: 12x |
| rooster | lowpoly | 4,478 (4k) | 45 | +12 % |
| cat loaf | text | 48,422 | 77 | 12x |
| cat loaf | lowpoly | 4,230 (4k) | 58 | +6 % |
| donkey | text | 48,126 | 81 | 8x |
| donkey | lowpoly | 6,174 (6k) | 57 | +3 % |
| chimney house | text | 47,782 | 79 | building 20k: 2.4x |
| chimney house | lowpoly | 21,017 (20k) | 79 | +5 % |
| chimney house | image (HD) | 46,874 | 82 | 2.3x |
| fountain | text | 47,200 | 84 | 8k: 6x |
| fountain | lowpoly | 8,688 (8k) | 57 | +9 % |

Smart Mesh lands 3-12 % **over** the requested face limit every time, so ask for about 10 % less than the budget.

What I saw in each preview (Tripo's render: soft studio light, a contact shadow, glossy specular, so surface
roughness and baked light must be checked in Blender):

- **Tortoise / text**: readable cartoon tortoise, but a long upright neck and a frog-like head, a medium
  dome, a sculpted scaly game-asset surface. The lantern is good; **the strap became a neck collar**. Not
  our style. Clean-up ≈ remodel.
- **Tortoise / lowpoly**: **closest to the brief**: short low neck, strap over the shell holding a small
  brass lantern, stubby legs. Shell glossy orange-tan with sculpted rims instead of honey-centred hexagons;
  the head is still large. Clean-up: repaint the shell colours, flatten the gloss, re-pivot. Usable as a
  start.
- **Tortoise / image** (our blurred 4x crop): **the most "ours" in shape**: chunky toy legs, a strap round
  the shell, a lantern on top, a big round head. Because the input was blurred, the texture is soft and
  yellow-washed, and the lantern is a simple box. With a sharp input render this route looks the most
  promising for matching an existing design.
- **Rooster / text**: **the best style match of the set**: a fat clay body, soft bevels, matte-looking
  feathers, a big red comb. But the legs have almost disappeared into the body, and the whole bird is one
  yellow-orange.
- **Rooster / lowpoly**: proper feet, dark tail plumes, red comb and wattle, small cute eye: a good toy
  rooster at 4.5k. The gloss reads plastic in the preview.
- **Cat / text**: clay with thumbprint texture (very much "handmade"), a good loaf pose, but **leopard
  spots instead of tabby stripes**, and thin whisker geometry sticking out (bad at game scale).
- **Cat / lowpoly**: tabby stripes, curled tail, sleepy face, clean silhouette at 4.2k. Glossy. Good.
- **Donkey / text**: clay thumbprint body, big ears, a rope noseband (halter roughly right), but
  **pink-mauve instead of grey-brown**, and an unruly lumpy surface.
- **Donkey / lowpoly**: cute, clean, brown; **the rope halter became a collar with a brass bell**, and the muzzle
  is huge. Fine as a toy donkey, wrong in the detail asked for.
- **Chimney house / text**: a tuff cone with a dark cap, a turquoise arched door in a stone surround, a small
  stair. **Orange rather than peach-rose, not leaning, four window holes instead of two**, loose boulders
  round the base (no ground plane though). Chunky clay look fits.
- **Chimney house / lowpoly**: the same idea, slightly leaning, a better door and stair, two small windows;
  orange. 21k for a building is acceptable. The best house.
- **Chimney house / image** (our 2x crop of `dawn.png`): **unusable**. It reconstructed the tree that covered
  the tower in the crop and floating L-shaped fragments from the crop edges, and baked the window glow in.
  The image route copies whatever is in the picture, so it needs a clean isolated render.
- **Fountain / text**: chunky white-marble wall fountain, pointed arch, brass spout, moss bits, a brass cup on
  a chain. The **chain and cup hang from the spout** (fused, not a separate hook). Good clay-marble look.
- **Fountain / lowpoly**: same at 8.7k; the chain runs from the spout into the basin and the cup is tiny.
  Clean, usable.

## 5. What I could not do

- Credits before / after and per call (no tool exposes them; section 3).
- Look at the textures themselves for baked light. Only Tripo's lit previews were inspected; the Blender check
  on Linux has to decide that.
- Clean reference images: no text-to-image tool, and the two crops from our previews are blurred by depth of
  field. A sharp, isolated three-quarter Blender render would be the right input.

## 6. First impression (honest)

- **The look is closer than I expected.** Simple organic subjects (rooster, cat, donkey, fountain, the tuff
  house) come out chunky, soft and clay-like, in the neighbourhood of our "patient grandfather's miniature".
  The prompt's style words work.
- **The details are not obedient.** It moves or reinterprets accessories (strap → collar, halter → bell
  collar, cup fused to the spout), picks its own colours (pink donkey, orange tuff, leopard cat), adds or
  drops small parts (window count, legs). Anything where a specific detail matters needs a fix pass.
- **Smart Mesh (low-poly) is the useful mode for us**: within ~10 % of our budgets, clean silhouettes, about
  1 minute each, and in two cases closer to the brief than HD. HD at 50k is 2-12x over our budgets.
- **Every file needs the same mechanical clean-up**: meshopt decode, real-world scale, base pivot,
  orientation, and probably roughness / gloss and saturation adjustments in the texture. That is a
  scriptable step for `cozykit`.
- **Worth using for**: background and mid-ground props and animals, market clutter, fountains, rocks, simple
  buildings like the tuff house, all via Smart Mesh at our face budget plus the scripted clean-up and a colour
  pass. **Not (yet) for**: named characters and companions, where exact proportions, colours and accessories
  carry the story. There it is at most a blocking model, or an image-to-3D trial from a clean render of our
  own design.
