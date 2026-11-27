# Style A — "clay and gouache" prototype

All commands use `/opt/sunturn/venv/bin/python` (bpy 5.3, Cycles CPU, 2 threads).

| script | output |
|---|---|
| `render.py dawn|night|noon|closeup [--painterly] [--res WxH] [--samples N]` | `previews/_explore/style_a_clay/<shot>.png` (+ `_painterly`) |
| `export_assets.py` | `/tmp/sunturn-style-a_clay/glb/*.glb`, `rig_lale.json`, `export_report.json` |
| `from_glb.py` | `from_glb.png` — fresh scene, imports only the GLBs, dawn light |
| `asset_sheet.py` | `assets.png` (3x2, 1600x1200) |

Package `clay/`:
- `core.py` — plumbing, metaball soft unions (`blobs`), rounded boxes, remesh/smooth/displace,
  numpy noise + cellular, *gouache* vertex painting (`gouache`: gradient, brush noise, hue drift,
  ray-cast AO tinted lavender/teal, contact dirt), the paint material (attribute colour x brush
  noise x voronoi stone joints x wood grain), emissive materials.
- `nature.py` — billow-cluster canopies (big/medium/small rhythm + loose leaves), trunks,
  bushes, boulders, fairy chimneys, ground/path, grass/flower/pebble scatter, hills, clouds, ferns.
- `buildings.py` — cottage (boolean recesses, remeshed walls with quoins/plinth, barrel-tile roof).
- `props.py` — lathe pots, crate, bench, lantern post, fence, stone wall, sleeping cat.
- `characters.py` — `Puppet` (rigid parts, origin at joint pivot), Lale, Lokum, walk poses.
- `scene.py` — layout, moods (dawn/night/noon), TECH_SPEC §8 camera with big virtual aperture,
  world (sky gradient for camera rays, ambient for the rest, stars), lights, render + post.
- `post.py` — uncompressed EXR reader, exponential height fog + valley mist, bloom, grade,
  vignette, smooth 8-sector Kuwahara, AgX display transform via Blender.
- `export.py` — decimate to budget, smart UV, selected-to-active EMIT bake of the base-colour
  graph, plain PBR materials, GLB export, `foliage` MASK patch, GLB verification.

Display transform: **AgX, look "AgX - Medium High Contrast"**, per-mood exposure.
