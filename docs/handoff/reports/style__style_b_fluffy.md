# Report: style:b_fluffy (style workflow)

{
 "approach": "Technique B, \"storybook cards\" (fluffy painted foliage). Hard surfaces are bevelled, slightly wonky low-to-mid-poly solids. Each asset has its own painted 1024 atlas: numpy brush-stroke stamping, a light-top to dark-base value gradient and contact dirt, with UVs box-projected into atlas regions. Soft things (tree canopies, bushes, vine, moss, grass, flowers, clouds, mist) are alpha-masked quad cards. Canopy cards are scattered over a union of spherical lobes. Each card's custom split normals are blended 88% toward a soft volume normal, which is 55% the card's own lobe and 45% a smooth-union field gradient, so every clump shades as a soft ball and the canopy shades as one mass. Each card gets a tint row of a 4x4 leaf-cluster atlas (deep teal shadow up to warm sunlit yellow-green), chosen from its depth in the lobe and how much it faces the sky. All card fronts are wound to face the camera. Every material is a Principled BSDF fed only by one Image Texture plus constant factors. Masked foliage uses Image.alpha -> Math(ROUND) -> Alpha, which Blender's glTF exporter writes as alphaMode MASK. So what Cycles renders is exactly what the .glb carries, and there is no separate bake step.",
 "renders": [
  {
   "name": "dawn.png",
   "path": "/home/user/myfirst2dgame/previews/_explore/style_b_fluffy/dawn.png",
   "note": "1600x900, 56 spp, 318 s. Low warm sun from screen-left, long shadows, window and lantern faintly on, AgX Medium High Contrast."
  },
  {
   "name": "night.png",
   "path": "/home/user/myfirst2dgame/previews/_explore/style_b_fluffy/night.png",
   "note": "Moon key from back-left. Lantern, window and Lokum's candle are real warm lights. Stars appear as DOF bokeh discs, not pinpoints (see weaknesses)."
  },
  {
   "name": "noon.png",
   "path": "/home/user/myfirst2dgame/previews/_explore/style_b_fluffy/noon.png",
   "note": "Flat high sun, AgX Punchy. The style holds, but the far layers go pale."
  },
  {
   "name": "closeup.png",
   "path": "/home/user/myfirst2dgame/previews/_explore/style_b_fluffy/closeup.png",
   "note": "About 5 m wide, dawn light, same camera language at 6.4 m distance."
  },
  {
   "name": "assets.png",
   "path": "/home/user/myfirst2dgame/previews/_explore/style_b_fluffy/assets.png",
   "note": "1600x1200, 3x2: tree, cottage, lantern post + crate + cat + pots, fairy chimney + boulder (the bush is cropped out of frame), Lale, Lokum."
  },
  {
   "name": "from_glb.png",
   "path": "/home/user/myfirst2dgame/previews/_explore/style_b_fluffy/from_glb.png",
   "note": "Fresh factory-empty scene. Imports kap_tree_hero.glb, kap_cottage.glb and Lale's 14 part .glbs, poses Lale from chr_lale.rig.json, uses dawn lighting and the game camera. The ground plane is a plain stand-in."
  },
  {
   "name": "dawn_painterly.png",
   "path": "/home/user/myfirst2dgame/previews/_explore/style_b_fluffy/dawn_painterly.png",
   "note": "Inverse-variance-weighted 4-quadrant Kuwahara (r=3) + split-tone grade + bloom + vignette, numpy/scipy only, about 3 s."
  },
  {
   "name": "night_painterly.png",
   "path": "/home/user/myfirst2dgame/previews/_explore/style_b_fluffy/night_painterly.png",
   "note": "Same filter; bloom tuned for the practical lights."
  }
 ],
 "summary": "I built the \"Yol Kenarı\" diorama entirely in bpy (~87k triangles in the scene): cottage with arched teal door, iron ring, shuttered glowing window, tiled roof, chimney, vine, bench and flowerpots; lantern post with a real light, crate, sleeping cat and three clay pots; hero tree; bushes; mossy boulder; fairy chimney with a carved door and window; second tree; dry-stone walls; grass and flower tufts; pebbles; four hill and spire layers with painted haze; card clouds; moon and stars; mist cards; dark foreground clumps; and Lale and Lokum as rigid-part puppets with visible ball joints.\nSoft things are alpha-masked cards whose custom normals are bent toward the canopy volume, so they shade as fluffy masses with ragged silhouettes. Cool/warm leaf tint is painted per card from its depth in the volume.\nHard things are bevelled, wonked solids with per-asset painted atlases (brush strokes, top-light gradient, base dirt), UV-projected into atlas regions.\nThe export is exact, not approximate: the Cycles materials are already plain glTF PBR. Imported back into an empty scene, the custom normals, MASK alpha and emissive strength survive, as from_glb.png shows.\nLale is 16 parts with a joint pivot and parent each. A small forward-kinematics pass poses her from a rig JSON exported next to the parts. The from_glb render uses that same JSON.\nDisplay transform: AgX (Medium High Contrast for dawn and night, Punchy for noon).",
 "strengths": [
  "The foliage technique works and is cheap. The hero tree is 3.7k triangles (1,100 cards) and reads as soft, lumpy and painterly under dawn side-light, flat noon and moonlight, with lively ragged silhouettes and visible clump structure.",
  "Export is exact rather than approximate: no baking step and no Cycles-only shader tricks. The from_glb render matches the scene look for the tree, the cottage and Lale. Custom split normals round-trip (has_custom_normals=True after import), foliage exports as alphaMode MASK with doubleSided, and the window as an emissive texture with KHR_materials_emissive_strength. No vertex colours.",
  "The characters are charming. Lale has a big head, dot eyes with highlights, blush, a smile, a wide straw hat with marigold ribbon, an indigo poncho with a cream diamond border, a braid with a red tie, a frame pack with bedroll and copper kettle, a brass astrolabe, and visible wooden ball joints. Lokum has a painted scute shell, wrinkly neck rings, big eyes, a brass candle lantern carrying a real point light, a leather strap and a bell.",
  "Dawn and night follow the art direction's light rules. Dawn has one readable warm key, coloured lavender shade, long shadows and dappled shadow from off-screen canopy 'cookies'. Night has warm practicals inside cool blue. The large-sensor DOF gives the miniature feel, with soft foreground clumps and soft backdrop.",
  "Chunky and wonky everywhere: noise wobble and lean on the walls, quoins, stepped tile rows, wonky posts and pots, bevels that catch light.",
  "Fast iteration. With textures cached the full scene builds in about 3 s; an 800x450 preview renders in about 25 s and a 1600x900 final in 4 to 5.3 min at 56 spp on 2 threads.",
  "The code is structured as a toolkit seed: texgen (pure numpy painter), sbk (geometry, UV-into-atlas, cards, materials, booleans), assets/characters/environment generators, look (moods table, sky, camera per TECH_SPEC 8), scene (build_scene(mood) plus CLI), and export_glb / from_glb / assets_sheet / painterly."
 ],
 "weaknesses": [
  "Stars on the night render show as blurry bokeh discs, not pinpoints. They sit on a far plane and the large-sensor DOF blurs them. Moving them into the world shader would not help, because the background is blurred by direction as well. Fixing this needs a no-DOF star layer or a post overlay, and Unreal's DOF would have the same problem.",
  "The far backdrop layers (rock spires, volcano, plateau) are simple extruded ridges and lathe cones with a haze-tinted flat material. At noon and dawn they read as pale, washed-out white shapes. They are the least designed part of the frame, and they are not cards and not exported.",
  "The valley mist barely reads at dawn: the mist cards are mostly hidden behind the meadow strip and the haze.",
  "The mossy boulder still looks like soft, pale dough, especially at noon; the rock texture is too light and too smooth at that scale. The fairy chimney texture is also fairly bland.",
  "The foreground band between the path and the bottom edge is mostly flat green. Dark fern clumps and off-screen shadow casters help at dawn. At night the lantern over-lights the foreground tufts, which should stay dark silhouettes. Grass tufts are cards with up-bent normals and do not cast shadows; I turned that off on purpose.",
  "Dawn sun direction deviates from TECH_SPEC 7. The spec has shadows falling slightly toward the camera. I tried that and the fronts went flat and overcast-looking, so the final dawn sun comes from screen-left and slightly in front (direction toward the sun (-0.95, -0.10, 0.28)). Shadows run along the path to the right and slightly away from the camera.",
  "Light values are tuned by eye in Blender units (sun 10 W/m², lantern 54 W). They are not in the lux and candela scale of TECH_SPEC 7.",
  "Painted lighting is baked into the leaf atlas: each card's tint row is picked from its 'sky-facing' direction, so canopy tops are always lighter. This doubles up with real lighting and would slightly contradict a sun from below the horizon. Leaf textures are fairly busy up close.",
  "glTF export issues. kap_cottage.glb is 637 KB, over the ~400 KB guideline, because of two 1024 atlases (stone/roof/wood/swatches plus the vine leaf atlas) and 10k triangles. The brass and copper parts use a material named 'opaque_metal' (metallic 0.85), which is NOT in the TECH_SPEC 6.1 vocabulary; it needs a vocabulary decision or should be folded into 'opaque'. Each Lale part .glb embeds its own copy of the same 512 atlas (14 copies, about 55 KB each), because one mesh per file means no sharing. Foliage PNGs are palette-quantised to stay small.",
  "Not done: no sidecar .asset.json files, no cozykit validator run, no animation clips (one static walk pose only), no Lokum export, no lantern, crate or pot exports, no wind sway. The fairy chimney 'carved door' is a boolean recess with a teal inset. The painterly filter is a gentle, single-pass Kuwahara; it reads more as softening than real brush marks.",
  "I never saw Unreal. 'Survives export' is proven only against Blender's own glTF importer. Unreal's importer treatment of custom normals on masked two-sided foliage (backface normal flipping) is assumed, not verified. Cards are wound to face the camera, so the camera normally only sees front faces."
 ],
 "export_proof": {
  "survives_export": "yes. Tree, cottage and all 14 Lale part .glbs re-imported into an empty scene render with the same look: custom normals round-trip, foliage is alphaMode MASK + doubleSided, the window is an emissive texture + KHR_materials_emissive_strength, no vertex colours, no procedural nodes. Open items: cottage file size and the 'opaque_metal' material name (see weaknesses).",
  "assets": [
   {
    "id": "kap_tree_hero",
    "triangles": 3732,
    "glb_kb": 300.4,
    "texture_px": 512
   },
   {
    "id": "kap_cottage",
    "triangles": 10181,
    "glb_kb": 636.7,
    "texture_px": 1024
   },
   {
    "id": "chr_lale_torso",
    "triangles": 1158,
    "glb_kb": 89.7,
    "texture_px": 512
   },
   {
    "id": "chr_lale_head",
    "triangles": 3292,
    "glb_kb": 157.4,
    "texture_px": 512
   },
   {
    "id": "chr_lale_hat",
    "triangles": 764,
    "glb_kb": 81.4,
    "texture_px": 512
   },
   {
    "id": "chr_lale_braid",
    "triangles": 2036,
    "glb_kb": 121.7,
    "texture_px": 512
   },
   {
    "id": "chr_lale_upperarm_r",
    "triangles": 398,
    "glb_kb": 68.9,
    "texture_px": 512
   },
   {
    "id": "chr_lale_forearm_r",
    "triangles": 822,
    "glb_kb": 82.1,
    "texture_px": 512
   },
   {
    "id": "chr_lale_upperarm_l",
    "triangles": 398,
    "glb_kb": 68.9,
    "texture_px": 512
   },
   {
    "id": "chr_lale_forearm_l",
    "triangles": 822,
    "glb_kb": 82.1,
    "texture_px": 512
   },
   {
    "id": "chr_lale_thigh_r",
    "triangles": 398,
    "glb_kb": 69,
    "texture_px": 512
   },
   {
    "id": "chr_lale_shin_r",
    "triangles": 842,
    "glb_kb": 82.6,
    "texture_px": 512
   },
   {
    "id": "chr_lale_thigh_l",
    "triangles": 398,
    "glb_kb": 69,
    "texture_px": 512
   },
   {
    "id": "chr_lale_shin_l",
    "triangles": 842,
    "glb_kb": 82.7,
    "texture_px": 512
   },
   {
    "id": "chr_lale_pack",
    "triangles": 2286,
    "glb_kb": 132.4,
    "texture_px": 512
   },
   {
    "id": "chr_lale_astrolabe",
    "triangles": 1139,
    "glb_kb": 93.1,
    "texture_px": 512
   }
  ]
 },
 "production_notes": "Times on the shared 4-core box, 2 render threads. Full-scene build: about 3 s with textures cached, about 30 s on a first run that paints every texture (the 3072x2208 ground is the slowest). Scene is ~87k triangles, 70 objects. Render times: 800x450 at 20 to 24 spp takes 22 to 35 s. 1600x900 at 56 spp: dawn 318 s, night 247 s, noon about 240 s, closeup about 245 s. assets.png (six 533x600 cells at 48 spp) takes 104 s. Export plus from_glb at 1600x900 / 64 spp takes 183 s. Individual asset builds take 0.5 to 2.5 s (tree 2.2 s).\n\nPitfalls with bpy 5.3:\n(1) Import bpy before bmesh in standalone scripts.\n(2) Material.use_nodes is deprecated; node_tree exists by default.\n(3) Custom normals: mesh.normals_split_custom_set() works with no auto-smooth; use mesh.set_sharp_from_angle() for hard edges.\n(4) AgX look names are 'AgX - Punchy', 'AgX - Medium High Contrast' and so on.\n(5) The glTF exporter detects MASK from Image.alpha -> Math ROUND -> Alpha. Changing 'Specular IOR Level' from 0.5 silently adds KHR_materials_specular, so leave it at the default.\n(6) Boolean results from new_from_object leave an empty material slot. Remove it with material_slot_remove_unused, or the exporter crashes.\n(7) A cylinder used as an arched door top rendered black in this build. The cause was not found; the workaround is an explicit half-disc slab (sbk.half_disc).\n(8) Area lights are camera-visible by default: set visible_camera=False.\n(9) Coplanar emissive cards z-fight (moon versus cloud). Give them separate depths.\n(10) OIDN plus big-sensor DOF turns tiny far emitters into bokeh discs.\n(11) Use temp_override for the join and slot operators.\n\nWhat a production toolkit should reuse:\n- texgen.stroke / paint_strokes / jitter (a value-dominant jitter; per-channel jitter gives rainbow noise).\n- leaf_atlas: shape columns x tint rows.\n- sbk.foliage_cards: lobe-plus-field normal blend, camera-facing winding, tint row from depth and sky-facing.\n- uv_box / uv_cyl into atlas regions with height-as-v for painted gradients.\n- wonk(), lathe/tube with built-in UVs, the Puppet FK class (the rig JSON doubles as the core's data).\n- MOODS table plus a camera-ray-split world (visible sky vs ambient tint).\n- export_one: vocabulary renaming, per-asset texture downscale and quantise, and a GLB JSON audit that checks every contract item.\n- from_glb as an automated regression check.\n\nScripts: texgen.py, sbk.py, assets.py, characters.py, environment.py, look.py, scene.py (python scene.py <dawn|night|noon> <out.png> <WxH> <spp> [game|closeup]), export_glb.py, from_glb.py, assets_sheet.py, painterly.py, plus test_tree.py / test_chars.py / test_lale.py harnesses.\n\nThe exported .glbs, chr_lale.rig.json and export_report.json are in scratch at /tmp/sunturn-style-b_fluffy/glb/, not in the repo. Painted textures are cached in /tmp/sunturn-style-b_fluffy/tex. No background processes are left running and no git commands were run.",
 "scripts": [
  "/home/user/myfirst2dgame/pipeline/_explore/style_b_fluffy/texgen.py",
  "/home/user/myfirst2dgame/pipeline/_explore/style_b_fluffy/sbk.py",
  "/home/user/myfirst2dgame/pipeline/_explore/style_b_fluffy/assets.py",
  "/home/user/myfirst2dgame/pipeline/_explore/style_b_fluffy/characters.py",
  "/home/user/myfirst2dgame/pipeline/_explore/style_b_fluffy/environment.py",
  "/home/user/myfirst2dgame/pipeline/_explore/style_b_fluffy/look.py",
  "/home/user/myfirst2dgame/pipeline/_explore/style_b_fluffy/scene.py",
  "/home/user/myfirst2dgame/pipeline/_explore/style_b_fluffy/export_glb.py",
  "/home/user/myfirst2dgame/pipeline/_explore/style_b_fluffy/from_glb.py",
  "/home/user/myfirst2dgame/pipeline/_explore/style_b_fluffy/assets_sheet.py",
  "/home/user/myfirst2dgame/pipeline/_explore/style_b_fluffy/painterly.py"
 ],
 "iteration_log": [
  "Texture round: per-channel colour jitter made rainbow 'candy' stones and leaves; I replaced it with a value-dominant jitter. Leaf clumps were too sparse (denser, bigger clusters) and the cloud looked like a ghost (rewritten as lit round puffs).",
  "Tree round 1: the canopy read as one uniform dome with pale sticker-like lit cards. Each card's normal now blends its own lobe normal with the union normal, cards sit in a thinner outer shell, I added small edge lobes and a thicker shorter trunk, and darkened the lit palette.",
  "Tree round 2: the lit cards were spotty, chosen per card at random. Tint is now chosen coherently from depth and sky-facing (less randomness), with a lower-saturation sunlit row. Checked at dawn and noon side by side.",
  "Full scene round 1 (dawn_v1): a floating white square turned out to be the window glass, which was never joined into the cottage. Fixed that. Foreground clumps were off-frame (moved in), the tree top was clipped (moved back and down to 5.6 m), the cottage was cut too much (shifted), the boulder was a giant egg (smaller, lumpier, more moss), and the area light pointed into the house (fixed and hidden from camera).",
  "Full scene round 2: the image read overcast because the sun was behind and everything visible was in shade. Compared sun-front vs sun-behind A/B renders, then went with a low sun from screen-left, raised the sun and lowered the ambient for real contrast, and added a sun glow to the sky.",
  "Full scene round 3: the door arch rendered as a black half-moon (cylinder problem); replaced it with a half-disc slab, verified in a door closeup. Foreground was too empty: added off-screen canopy shadow casters for dappled shadows, flower drifts and more dark fern clumps; brightened the grass atlas; tufts no longer cast shadows.",
  "Full scene round 4: found that several earlier MOODS edits had silently not applied (string mismatch). Rewrote the mood table blocks explicitly, then re-tuned dawn (sun 10, ambient 0.32, elevation about 16 degrees).",
  "Night rounds: v1 was too bright and dusk-like. Lowered the exposure, darkened the sky, and moved the moon key to back-left to match the disc. The moon was hidden behind a cloud card (moved). World-shader stars vanished, so I switched to geometry stars; those became bokeh and were shrunk, but the bokeh remains. Raised the window spill.",
  "Noon rounds: washed out, so I lowered the exposure, deepened the sky blue, used the Punchy look and reduced haze emission. Far layers are still pale.",
  "Lale round 1: she floated above the ground, so the posed puppet is now snapped to the ground. Fixed the limb rotation signs (contralateral swing), blush poking out of the silhouette, the bedroll reading as a giant ball, pack rails reading as an antenna, and Lokum's strap hanging below him like a hoop (now a half-arc over the shell). Widened the hat brim.",
  "Lale round 2: the braid read as loose balls, so it is now 10 tight alternating beads curving over the right shoulder with a tie and tuft. Final checks in closeup.png and assets.png.",
  "Export rounds: an empty material slot from the booleans crashed the exporter. KHR_materials_specular was being emitted (specular reset to default). The 1024 foliage PNGs made the tree .glb 1.1 MB; the 512 quantised PNG brought it to 300 KB.",
  "Painterly round: the first pass was a double Kuwahara with wrap-around rolls, which gave smeary edges and black borders. Changed to reflect padding and a single r=3 pass."
 ]
}
