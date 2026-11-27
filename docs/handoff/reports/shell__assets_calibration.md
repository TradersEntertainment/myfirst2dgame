# Report: assets:calibration (shell workflow)

## Calibration asset set: done, with 2 deviations (listed at the end)

All three assets are built and exported. I re-imported every .glb into a fresh scene: 90 of 90 programmatic checks pass. I rendered all previews and looked at each one. Everything was run with `/opt/sunturn/venv/bin/python pipeline/assets/cal/build_cal.py [build|verify|render|textures]`, which runs all three steps by default and exits 1 if any check fails. I re-ran `build verify` from scratch at the end and it gave the same results.

### Files
| File | Size | Triangles | Materials / textures |
|---|---|---|---|
| /home/user/myfirst2dgame/Sunturn/SourceAssets/meshes/cal/cal_board.glb | 223,256 B | 40 | opaque (1024² JPEG base colour + 1024² PNG metallic-roughness), emit_test (factors only), foliage (256² RGBA PNG) |
| /home/user/myfirst2dgame/Sunturn/SourceAssets/meshes/cal/cal_axes.glb | 19,988 B | 282 | opaque (64² JPEG) |
| /home/user/myfirst2dgame/Sunturn/SourceAssets/meshes/cal/cal_cube.glb | 48,640 B | 12 | opaque (512² JPEG) |

Each has a sidecar next to it: `cal_board.asset.json` (1,492 B), `cal_axes.asset.json` (895 B), `cal_cube.asset.json` (903 B). They hold the bounds in scene space, size, triangle count, materials, textures, category "calibration", tags, default_layer "play", sway "none", the preview path, the file size and notes. cal_board also has an `emit` socket at S (0.194, 1.056, −0.054).

Scene-space bounds:
- **cal_board:** x −1…1, y 0…2.09, z −0.2…0.2.
- **cal_axes:** x −0.05…1, y 0…1.05, z −0.05…1.
- **cal_cube:** ±0.25, y 0…0.5, ±0.25.

Previews are in `/home/user/myfirst2dgame/previews/assets/cal/`: `cal_board.jpg` (1280×720, front and back side by side), `cal_axes.jpg` (512²), `cal_cube.jpg` (512²), `cal_scene_expected.jpg` (1280×720).

The generator is `/home/user/myfirst2dgame/pipeline/assets/cal/build_cal.py`. The repo root comes from `__file__`. Scratch goes to `$SUNTURN_SCRATCH`, or `<tempdir>/sunturn-cal` if that is unset; I used `/tmp/sunturn-cal` (textures before embedding, the close-up render). The font is DejaVu Sans Bold, found with `fc-match`; its Turkish coverage is checked with fontTools, and it would be downloaded into scratch only if missing. No font is in the repo. Nothing was written outside the allowed directories, and I ran no state-changing git commands.

Board layout in Blender coordinates:
- **Panel:** x ±1, y ±0.05, z 0.30–1.80, on two feet 0.12×0.40×0.30 m at x = ±0.7.
- **emit_test:** a 20 cm quad 4 mm in front of the face, at x 0.094–0.294, z 0.955–1.155. "EMIT 10" is painted beside it.
- **Leaf card:** 30 cm, in the y = 0 plane, at x 0.55–0.85, z 1.79–2.09.

### Checked programmatically
**Raw glTF JSON, per file:**
- Exactly 1 mesh and 1 node, no hierarchy, identity node transform.
- Mesh and node names equal the asset id.
- No cameras, animations, skins, lights or Draco.
- Primitive attributes are only POSITION, NORMAL and TEXCOORD_0, so there is no COLOR_n.
- Material name set and base-colour texture size and type are as expected.

**cal_board extras in the JSON:**
- opaque has a `metallicRoughnessTexture` (1024²). Sampled roughness patches read 0.10, 0.50 and 0.90; the brass patch reads roughness 0.30, metallic 1.00.
- emit_test has `KHR_materials_emissive_strength` = 10 with emissiveFactor (1, 0.86, 0.68).
- foliage is `alphaMode MASK` with `doubleSided true`. The exporter leaves out `alphaCutoff` because 0.5 is the glTF default.
- opaque is single-sided and OPAQUE.
- The six chart patch centres in the embedded JPEG are within 1/255 of their hex codes.

**After re-importing into a fresh scene:**
- 1 object, which is a mesh. Object and mesh names equal the asset id.
- 0 colour attributes; material names and image sizes are correct.
- World bounds match the expected values and the sidecar to within 2 mm, and the sidecar triangle count equals the imported count.

**Front direction and mirroring:**
- **cal_board:** I took the UV gradient on each triangle. On the front texture area du/dx = +0.5 and dv/dz = +0.5 with normal −Y, so it is not mirrored when seen from −Y. On the back area du/dx = −0.167 and dv/dz = +0.167 with normal +Y, so it reads correctly from behind. Each area totals 3.000 m². The emit quad faces −Y, sits at y = −0.054 and covers 0.0400 m². The leaf sits above the top edge.
- **cal_axes:** I sorted vertices by their texel colour. The red tip is at B (1.0, 0, 0.05), the green tip at B (0, 0, 1.05), and the blue tip at B (0, 1.0, 0.05), which is scene +Z (depth).
- **cal_cube:** the −Y face area is 0.25 m² and du/dx and dv/dz are both positive, so it is upright and not mirrored.

### What I saw in each preview
Settings: Cycles CPU, 2 threads, 64 samples, OIDN denoising, compositor Bloom glare at threshold 1.

- **cal_board.jpg:** On the front, "ÖN · FRONT" and the line "ğ ü ş ı ö ç İ Ğ Ü Ş Ö Ç" are crisp and not mirrored. The red "+X SAĞ / RIGHT" arrow points right and the green "+Y YUKARI / UP" arrow points up. The ruler reads −1.0 m … 0 … +1.0 m. The colour chart, the ten-step ramp (all ten steps visible) and the roughness/brass row all read. The emissive square is clipped white with a bloom halo. The back view reads "ARKA · BACK" correctly. The leaf is cut out cleanly from both sides.
  - Weakness: the three roughness patches look almost the same, because the studio world is uniform with nothing to reflect, and the brass reads as a dull olive-gold. They only separate under varied lighting such as Unreal's sky.
  - I also checked a straight-on 1280×720 close-up in scratch, where every label is legible.
- **cal_axes.jpg:** Grey cube on the floor. The red arrow goes right, the green arrow up, and the blue arrow recedes away from the camera. All have cone tips.
- **cal_cube.jpg:** Checker of 10 cm cells, a "cal_cube / 0.5 m · 10 cm / ↑ YUKARI / UP" panel, and a 50 cm bar. Text is upright and not mirrored on both visible sides.
- **cal_scene_expected.jpg:** Shot through the §8 camera: S (0, 2.6, −16) looking at (0, 1.6, 0), vertical FOV 24.7°, AgX. The board is centred behind the play plane and its emissive glows. The axes are at left: red right, green up, blue pointing into depth (foreshortened, which is correct). Cubes at x = 2.5: z = −3 is large at the bottom right, then 0, 4 and 12, and the z = 40 cube is tiny, peeking out just above the board's top-right corner beside the leaf.
  - This picture also has things the Unreal probe scene may not: my own large grey ground plane, a sun from the upper left behind the camera, a sky-coloured world, and no depth of field or fog. Compare positions, sizes and orientations, not lighting.

### Blender 5.3 quirks future artists must know
- **Exporter arguments that worked:**
  `bpy.ops.export_scene.gltf(filepath=..., export_format="GLB", use_selection=True, export_yup=True, export_apply=True, export_texcoords=True, export_normals=True, export_tangents=False, export_materials="EXPORT", export_image_format="AUTO", export_vertex_color="NONE", export_all_vertex_colors=False, export_active_vertex_color_when_no_material=False, export_attributes=False, export_draco_mesh_compression_enable=False, export_cameras=False, export_lights=False, export_animations=False, export_skins=False, export_morph=False, export_extras=False, export_unused_images=False, export_unused_textures=False)`
  - The default for `export_vertex_color` in 5.3 is `MATERIAL`, so set it explicitly.
  - Introspecting `export_format` shows an empty enum list, but `"GLB"` works.
  - Draco and meshopt libraries are missing in this bpy build. It logs an ERROR on every run; this is harmless as long as compression stays off.
- **Alpha mask:** MASK is detected only from the node pattern, not from material settings. Wire image Alpha → Math LESS_THAN(0.5) → Math SUBTRACT(1 − x) → Principled Alpha (a single Math ROUND also works). `doubleSided` comes from `material.use_backface_culling = False`.
- **Metallic-roughness:** a single image (Non-Color) → Separate Color, with Green → Roughness and Blue → Metallic, exports as one `metallicRoughnessTexture`. The harmless warning "More than one shader node tex image used for a texture" appears.
- **Emission:** Principled "Emission Color" plus "Emission Strength" 10 exports as emissiveFactor plus `KHR_materials_emissive_strength`.
- **Images:** with `export_image_format="AUTO"`, JPEG and PNG files loaded from disk are embedded byte-for-byte without re-encoding. Save JPEGs with `subsampling=0` and quality 95 to keep flat colours exact.
- **Materials:** `Material.use_nodes` is deprecated because node trees always exist, and the Principled BSDF node is already present.
- **Compositor:** it is a node group (`bpy.data.node_groups.new(..., "CompositorNodeTree")`, assigned via `scene.compositing_node_group`, output through a NodeGroupOutput with an interface socket). Glare's type, threshold and strength are now input sockets. **`scene.render.compositor_device` defaults to GPU, and on this headless box (no libEGL) the process exits silently mid-render with no image and no error. Set it to "CPU".**
- **Re-import triangulates quads,** so verification must count face area, not number of faces.

### Deviations and what I did not verify
- **No `pipeline/cozykit`:** the folder is empty, so building, exporting and validation are all inside build_cal.py instead of going through cozykit as §6.1 requires. They should move into cozykit once it exists.
- **cal_cube scale bar:** a 1 m bar cannot fit on a 0.5 m face. The bar spans the full face width and is labelled "← 50 cm = ½ · 1 m →", with 10 cm checker cells. No numerals 1–5, as the task allowed.
- **Format notes:**
  - The metallic-roughness texture and the leaf texture are PNG (data and alpha), not JPEG.
  - The board's metallic-roughness is a texture, because the task asked for one; §6.1 prefers factors.
  - cal_board is 223 KB, under the 400 KB guide.
- **Unreal not verified:** nothing about Unreal's glTF import was checked; that is what the owner's screenshot is for.
