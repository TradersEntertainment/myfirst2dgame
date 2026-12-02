# cozykit — Sunturn'ün varlık üretim araç takımı

> **Özet (sahip için):** cozykit, oyundaki 3B varlıkları (Blender'da kodla üretilen ya da Tripo gibi dış üreticilerden gelen) Unreal'ın sorunsuz içe aktaracağı tek tip `.glb` dosyalarına çeviren ve her dosyayı otomatik denetleyen araç takımıdır.
> Kurallar artık bir "profil" dosyasından gelir: eski oyuncak/masal görünümü için `storybook`, yeni yetişkin ve sinematik görünüm için `cinematic` (normal ve ORM dokuları, 2048 px, on kat üçgen bütçesi).
> Tripo modelleri tek komutla içe alınır: sıkıştırma çözülür, gerçek boyuta ölçeklenir, önü kameraya çevrilir, zemine oturtulur, dokular küçültülür ve denetlenir.
> Sonuçlara bakmak için: `previews/assets/cmn/_sheet.jpg` (her varlık dışa aktarılan dosyadan yeniden yüklenip çizilmiştir; gece kareleri lambanın gerçekten ışık verdiğini gösterir).
> `cmn` ve `kap` setlerindeki varlıklar (saksılar, çimen ve çiçek öbekleri, kasa, fener direği, asma) yalnızca boru hattının çalıştığını kanıtlayan **geçici** örneklerdir; yeni sanat yönüyle (bkz. `docs/design/DIRECTION_V2.md`) üretilecek gerçek içerik değildir.

Owner: the cozykit lead (2026-11-27). Code: `pipeline/cozykit/`. Tests: `pipeline/tests/test_cozykit.py`.

## 0. What is infrastructure and what is provisional

On 2026-11-27, while the kit was being built, the owner retired the toy / storybook look (style B)
for a naturalistic, adult, cinematic direction (`docs/design/DIRECTION_V2.md` §4: naturalistic
proportions, real worn materials, low-chroma world where colour belongs to the light, high-fidelity
PBR with base colour + normal + ORM at 2K where it shows, budgets about ten times the old ones). Assets
come mainly from outside generators (Tripo at its HD setting) and from code only where code is best
(terrain, foliage, scatter, sky, layout). **The `cinematic` profile is the contract for that work**;
`storybook` stays only for the calibration set and the provisional proofs below. So:

| Part | Status |
|---|---|
| contract, profiles, validator + mutation self-test, GLB reader / writer, sidecars, export + normaliser, byte stability, registry, build tool, catalogue tool, studio previews, ingest | **style-agnostic infrastructure** — keep |
| `geo` (bevelled solids, lathe / tube with UVs, booleans, UV-into-atlas), `foliage` (cards with volume normals, camera-facing winding), `materials` (incl. normal / ORM) | infrastructure; also what code-built cinematic assets (terrain pieces, foliage, simple architecture) will use |
| `paint` (numpy brush painter, leaf atlases, `Atlas`) | the **cache / atlas / encoder** machinery is infrastructure; the painters (stroke styles, palettes) are storybook-flavoured and **provisional** |
| `pipeline/assets/cmn/` (crate, pots a-c, flowerpots a-b, grass tufts a-c, flower tufts a-c, lantern post) and `pipeline/assets/kap/` (vine) — profile `storybook`, tag `provisional` | **pipeline proofs only**: opaque, foliage, opaque + foliage, opaque_metal + emit_lamp with a light socket. Not production art; do not polish |
| `pipeline/assets/_retired_storybook/` (bench, stone walls, bushes, sleeping cat, Kapadokya trees, cottage) | retired generators kept as reference code (README has their measured numbers); the build tool ignores folders starting with `_` |

## 1. Commands (run from `pipeline/` with `/opt/sunturn/venv/bin/python`)

| Command | What it does |
|---|---|
| `python -m cozykit.build <set> [ids...] [--preview] [--force] [--out R] [--list]` | generate -> export -> sidecar -> validate -> previews (missing or older than the .glb) -> `_sheet.jpg`. Incremental: skips an asset whose sidecar `source_hash` matches and whose .glb still has the recorded SHA-1; never rewrites an unchanged file. `--out R` writes under `R/Sunturn/SourceAssets/meshes/<set>/` and `R/previews/assets/<set>/` (tests, reviewers). |
| `python -m cozykit.ingest <a.glb> [b.glb ...] --intent <intent.json> [--out R] [--preview] [--force]` | external GLB -> contract asset (section 4). |
| `python -m cozykit.validate <files / set dirs / meshes root> [--profile P] [--json] [--quiet]` | contract validator, no bpy, stdlib only. Exit 1 on any error. |
| `python -m cozykit.validate --selftest [-v]` | manufactures one valid file and one per violation, for every profile: `selftest: 105 / 105 violations caught`. |
| `python -m cozykit.validate --rules` | the rule table V01..V20. |
| `python -m cozykit.catalog [--out F] [--check]` | assets.json fragment from all cozykit sidecars; default `pipeline/cozykit/catalog/assets.cozykit.json`. |
| `python -m cozykit.catalog --merge-into <assets.json> [--check] [--dry-run]` | updates a catalogue in place (section 6). |
| `python tests/test_cozykit.py` | 22 tests, ~15 s, no rendering (the ingest test needs Node + gltf-transform, else it is skipped). |

The game catalogue `Sunturn/Content/Sunturn/Data/assets.json` is owned by the core team. To merge,
the integrator runs `python -m cozykit.catalog --merge-into ../Sunturn/Content/Sunturn/Data/assets.json --check`
(tested on copies: every foreign entry kept byte for byte, the cozykit entries added, a second run is a no-op).

## 2. The contract

Style-agnostic rules (validate.py) + numeric limits from a profile (`cozykit/profiles/*.json`).

| Rule | Check |
|---|---|
| V01 | readable GLB 2.0: header, JSON chunk, BIN chunk, buffer views in range |
| V02 | one scene, one node, one mesh; no children |
| V03 | node transform identity |
| V04 | file name = node name = mesh name = asset id, `[a-z0-9_]`; prefix = set folder (warning) |
| V05 | no cameras, lights, animations, skins, morph targets |
| V06 | no `COLOR_n`, `JOINTS`, `WEIGHTS`; POSITION + NORMAL present; triangles only |
| V07 | only allowed extensions (both profiles: `KHR_materials_emissive_strength`); `extensionsRequired` empty |
| V08 | 1..`max_slots` materials, vocabulary names, unique, all used |
| V09 | `foliage*`: alphaMode MASK + doubleSided; `opaque*` / `emit_*`: OPAQUE, single-sided |
| V10 | `emit_*` emits; nothing else emits (glow excepted); strength 1..60 nits (warning) |
| V11 | images embedded, JPEG / PNG, <= `tex_max_px`; texture kinds per profile (allow / warn / error); foliage base colour PNG with alpha |
| V12 | triangles <= profile budget for the category (and <= the asset's own budget) |
| V13 | sidecar present and agrees with the file (id, triangles, materials, bytes, textures, required keys) |
| V14 | sidecar bounds = geometry within 1 mm |
| V15 | origin "ground": lowest point y in [-0.10, +0.002] m and origin under the footprint (vertices within 10 cm of the lowest point); centre offset is a warning |
| V16 | sockets: `light|hang|sit|emit|interact[_tag]`, position near the asset, light sockets carry color, cd 0.5..2000, radius 0.1..60 |
| V17 | file > `size_guide_kb` needs a sidecar `size_reason` (then warning); > `size_hard_kb` is an error |
| V18 | sidecar `front` = [0, 0, -1]; >= 80 % of foliage triangles face the camera |
| V19 | category / layer / sway / profile values valid |
| V20 | finite positions, unit normals |

**Material slots** (TECH_SPEC 6.1 + today's suffix rule): `opaque`, `foliage`, `glass`, `water`, `glow`,
each with at most one `_<tag>` (`opaque_metal`), and `emit_<tag>`. The first word selects behaviour;
names are unique per asset. `glass`, `water`, `glow` are accepted by the validator but the kit has no
builder for them yet (look specialist).

**Profiles** (`pipeline/cozykit/profiles/`):

| | storybook | cinematic |
|---|---|---|
| max materials | 3 | 4 |
| base colour max | 1024 px, JPEG (PNG = warning) | 2048 px, JPEG or PNG |
| normal / occlusion | error | allowed |
| metallicRoughness texture | warning (factors preferred) | allowed |
| file size warning / hard cap | 400 KB / 2 MB | 4 MB / 16 MB |
| budgets (tris) | hero_prop 15k, building 20k, prop_medium 4k, prop_small 1.2k, tree 7k, shrub 3k, tuft 120, far_silhouette 800, landform 20k, creature 4k | ten times storybook (calibration / placeholder unchanged) |

`cinematic` is the contract for the new direction (DIRECTION_V2 §4.8): ingested Tripo props,
animals, architecture details, and new code-built terrain / foliage / architecture. Its numbers are a
first guess sized on the Tripo test files and must be confirmed on the real engine (TECH_SPEC 6.1 is
to be updated after that). Skinned characters (DIRECTION_V2: characters are skinned meshes posed by
the core) are NOT covered yet: V05 / V06 reject skins and JOINTS / WEIGHTS in both profiles; a
`character` profile with an allow-skins switch is the next extension.
A new profile is a new JSON file with the same keys. An asset's sidecar names its profile; the
validator uses it unless `--profile` overrides. `shrub`, `landform`, `creature`, `calibration`,
`placeholder` are cozykit additions to TECH_SPEC's category list.

**Front**: the asset's front faces the camera: -Y in Blender, -Z in scene space S, `[0, 0, -1]` in
the sidecar. The validator can only check it geometrically for card foliage (winding); for hard
assets it is a declaration that the studio preview (always rendered from the front) lets a human check.

**Sidecar** `<id>.asset.json` (`cozykit-sidecar/1`): format, profile, assetId, set, category, tags,
default_layer, sway, file, fileBytes, glb_sha1, bounds {min, max, space S, units m}, size, origin,
front, triangles, budget, materials, textures [{name, mime, size, bytes}], sockets (S space),
preview, generator, source_hash, kit_version, [size_reason], [notes]. Fixed key order, no timestamps.
The catalogue entry keeps only the keys `assets.schema.json` allows.

## 3. Writing an asset generator

Generators live in `pipeline/assets/<set>/<name>.py`; files starting with `_` are set-local helpers.
Author in Blender space: +X right, +Z up, **front toward -Y**, metres, origin on the ground at the
footprint centre. Build every part in place (no object transforms), tag it with a slot, merge.

```python
"""prf_stool_a: a three-legged stool (example)."""
from cozykit import geo, paint
from cozykit.registry import asset


@asset('prf_stool_a', category='prop_small', layer='play', tags=['wood', 'seat'], profile='storybook')
def stool_a(k):
    at = k.atlas(px=512)                                   # per-asset atlas, cached by content hash
    at.add('seat', (0.0, 0.5, 0.5, 1.0), paint.wood, seed=3, planks=3)
    at.add('legs', (0.5, 0.5, 1.0, 1.0), paint.wood, seed=4, planks=2, base_c='#6e4a30')
    k.material('opaque', at, rough=0.8)                    # declaration order = glTF material order
    parts = []
    seat = geo.lathe('seat', [(0.0, 0.0), (0.2, 0.0), (0.21, 0.04), (0.0, 0.05)], segs=16,
                     loc=(0, 0, 0.45), region=at.uv('seat'))
    parts.append(seat)
    for i in range(3):
        leg = geo.box('leg', (0.04, 0.04, 0.46), loc=(0.13, 0, 0.23), bevel=0.012, segs=1)
        geo.move(leg, rot=(0, 0.12, i * 2.094))
        geo.wonk(leg, 0.004, 3.0, seed=i)                  # no perfectly straight long edges
        geo.uv_box(leg, at.uv('legs'))
        parts.append(leg)
    k.socket('sit', (0, 0, 0.5))                           # Blender space; stored in S
    return k.merge(parts)                                  # ONE object named prf_stool_a, on the ground
```

Then `python -m cozykit.build prf --preview` and **look at** `previews/assets/prf/prf_stool_a.jpg`.
Other Ctx calls: `k.light(pos, color, cd, radius)`, `k.rng(salt)` (deterministic), `k.merge(parts, sink=0.02)`
(bury the base), `k.material(slot, atlas, normal=<Atlas|path>, orm=<Atlas|path>)` for cinematic assets,
`k.atlas(name, px, masked=True)` for foliage (PNG, binary alpha). Foliage: `cozykit.foliage.foliage_cards`
(lobes -> canopy) and `tuft_cards` (bent front-facing cards). See `pipeline/assets/cmn/*.py`.

## 4. Ingesting external models (Tripo and others)

```
python -m cozykit.ingest file.glb --intent intent.json --out /tmp/x --preview
```
Intent (object, or a list matching the files):
```json
{"id": "kap_fountain_a", "profile": "cinematic", "category": "prop_medium", "layer": "play", "tags": ["stone"],
 "size": {"axis": "height", "metres": 2.0}, "yaw": -90, "budget": 30000, "texture_px": 2048,
 "textures": {"normal": true, "orm": true, "occlusion": true}, "slots": {"*": "opaque"}}
```
Steps: decode `EXT_meshopt_compression` / `KHR_mesh_quantization` with Node + gltf-transform
(`cozykit/tools/gltf_decode.mjs`; packages in `/tmp/sunturn-tripo-tools`: `npm install --prefix /tmp/sunturn-tripo-tools @gltf-transform/core @gltf-transform/extensions @gltf-transform/functions meshoptimizer`;
decoded files cached by hash) -> import -> flatten all meshes into one (world transforms applied,
hierarchy and non-mesh objects dropped, extra UV sets and colour attributes removed) -> `yaw` about
up (Tripo files do not share one facing; read it off a preview) -> decimate (Collapse) to `budget`
(default: the profile's category budget) -> uniform scale so `size.axis` (height / length / width /
depth) is `size.metres` -> origin on the ground at the footprint centre -> every material rebuilt as a
vocabulary slot: base colour JPEG q88 (PNG with binary alpha for foliage), ORM JPEG q90, normal JPEG
q92 (4:4:4), fitted to `texture_px` <= profile max -> export -> sidecar -> validate (-> preview).
`source_hash` = input bytes + intent + kit sources: re-ingest is skipped when nothing changed and is byte-stable.

Measured on the Tripo test files (into /tmp, profile cinematic):

| Asset | Input | Triangles | Textures | .glb | Validate |
|---|---|---|---|---|---|
| `tst_cat_loaf_a` (cat_loaf/text.glb, length 0.45 m, yaw -90, budget 20k, 1024 px) | 2,556 KB, meshopt + quantized | 48,422 -> 19,599 | base / ORM / normal 1024 JPEG: 95 / 98 / 74 KB | 780 KB | OK |
| `tst_fountain_a` (fountain/text.glb, height 2.0 m, yaw -90, default budget 40k, 2048 px) | 3,318 KB | 47,200 -> 39,200 | 2048 JPEG: 363 / 229 / 469 KB | 2,018 KB | OK |

Each took about one second after decoding. The exported material carries `normalTexture`,
`occlusionTexture` and `metallicRoughnessTexture` (occlusion and metallic-roughness share the ORM
image), no extensions.

### 4.1 The rework's generation rounds (2026-12-02: the cut step, origins, the size check, stand-ins replaced)
For the rounds of `docs/design/env/rework_generation_plan.json` (round A's PC brief:
`docs/handoff/briefs/rework_gen_roundA_pc.md`; one intent per piece in
`Sunturn/SourceAssets/meshes/tripo_rework/_cfg/round<R>/<id>.json`). Profile **`gen`** (`profiles/gen.json`): lit like the
kit (the generator's base colour, normal and ORM, 2048 px), up to four slots, an `emit_*` slot only where a piece glows,
budgets = the plan's face limits (building, landform, hero_prop 100 000; prop_medium 60 000; prop_small 30 000), every
file under 8 MB (measured: an 84 500-triangle round-1 facade with its three 2K pictures is 4.1 MB). New intent keys
(`ingest.py`'s docstring has them all; the Blender side is `cut.py`):
- `"set"` (required for a `pk_` id: `props`, `env`, `mem`); `"origin": "top"` (the bounds' middle at the top: a gear
  walked on its top, a lamp hung from its ring; the sidecar says `custom` and `origin_at`).
- The cut step: `"trim"` (the piece cut to a box: clean planar ends for tiling), `"slices"` (derived pieces with ids of
  their own, cut with clean ends: a vault band, a pilaster, one shelf; each its own GLB, sidecar with `slice_of` and
  `box`, preview), `"slot_boxes"` (faces in a box take a slot: the pogo bulb's glass into `emit_bulb`, its pictures
  shared, encoded once), `"repeat"` (a band of the height copied under itself, `add_m`, `copies` or `slot_at_m`: the
  bulb's chain made long enough to hang its glass 1.2 m under its ring). Boxes are fractions of the bounds after the yaw.
- `"socket_at_slot"` (a socket at the middle of a slot's faces: the bulb's light at its glass).
- `"expect"` (`size` [x, y, z] in scene space and a tolerance, one or per axis): the size the game's view needs for a
  piece that keeps a drawn id; a fit that misses it is refused, nothing written (a door turned the wrong way).
- **A code-built stand-in is replaced only explicitly:** when the sidecar on disk says `"standin": true`
  (`cozykit/fxprops.py`), the intent must say `"replaces_standin": true`, else nothing is written; the new sidecar has
  no `standin` and records the stand-in it replaced in `"replaces"` (kept when fitted again). `python -m cozykit.fxprops`
  never writes over a generated piece (`kept  <id> ... a generated piece holds this id`). After a clean run a `pk_`
  piece's catalogue entry is merged into `Content/Sunturn/Data/assets.json` (`--no-catalog` skips it).
- `python -m cozykit.lineup --out <jpg> <glb> ...`: pieces side by side at the game camera (19 m, panned along the row
  in frames), daylight and dusk: the pilot gate's picture. The studio preview lifts a piece hung from its origin onto
  the floor.
Tests: `pipeline/tests/test_cozykit_gen.py` (synthetic sources made in Blender: trim, slices, the glass, the chain,
the stand-in path, the catalogue, fxprops' guard, round A's intents against the plan, `tools/gen_round_check.py`).

## 5. Textures, sizes, byte stability

- Atlases: `paint.Atlas` paints regions at 2x and downsamples once; the encoded file is cached in
  `/tmp/sunturn-cozykit/tex/<content hash>/<assetId>_<name>.jpg|png` (override `COZYKIT_CACHE`).
  The hash covers the atlas spec and `paint.py` itself, so a painter edit repaints everything that uses it.
- Opaque: baseline JPEG q88 (4:2:0), 512 typical. Masked foliage: PNG, binary alpha, colour bled into
  transparent pixels, palette-quantised (256 colours; `COZYKIT_PNG_MODE=rgba` switches it off).
- Roughness / metallic are factors in storybook; maps in cinematic.
- Byte stability: the Blender glTF exporter embeds an unmodified JPEG / PNG image's file bytes and is
  deterministic for identical scenes; the normaliser re-embeds the source bytes if that ever changes and
  drops `extras`; encoders are deterministic; sidecars have fixed key order and no timestamps; files are
  written only when their bytes change. Proven by `ByteStabilityTests` (two processes, two fresh caches,
  equal to the repo files) and by `IngestTests` (same for an ingested Tripo file).

## 6. Catalogue merge

The catalogue owns ids whose prefix is a set with generators in `pipeline/assets/` (not `cal`). Owned
entries are replaced in place, new ones appended in id order, owned entries without a sidecar removed.
All other entries (`cal_*`, `tmp_*`, hand-written) keep their exact text and position. Only sidecars with
`"format": "cozykit-sidecar/1"` are read.

## 7. Pitfalls (bpy 5.3) — carried over from the B report and extended

1. Import `bpy` before `bmesh` in standalone scripts.
2. `Material.use_nodes` is deprecated; `node_tree` exists by default.
3. Custom normals: `mesh.normals_split_custom_set()` works without auto-smooth; use `set_sharp_from_angle()` for hard edges.
4. AgX look names are `'AgX - Punchy'`, `'AgX - Medium High Contrast'`.
5. The exporter writes MASK from Image.Alpha -> Math(ROUND) -> Alpha. Changing Specular IOR Level silently adds `KHR_materials_specular` (validator V07 catches it).
6. Boolean results from `new_from_object` can carry an empty material slot that crashes the exporter: `geo.boolean` clears the slots.
7. A rotated cylinder used as an arched door top rendered black: use `geo.half_disc`.
8. Area lights are camera-visible by default: `visible_camera = False`.
9. Coplanar emissive cards z-fight: separate depths.
10. OIDN + big-sensor DOF turns tiny far emitters into bokeh discs.
11. Use `temp_override` for join and slot operators.
12. **New:** `mathutils.noise.noise_vector` reads hidden global state (it changes after `read_factory_settings` and between processes) and broke byte stability: use `geo.noise_vec` (three scalar `noise.noise` samples).
13. **New:** Blender's default material has backface culling OFF, so the exporter writes `doubleSided` on every slot: `materials.slot_material` sets it per slot.
14. **New:** the glTF image name is the **file basename**, not the Blender image name: the cache puts the hash in the folder so names stay `<assetId>_<atlas>`.
15. **New:** renaming a mesh to its old name before removing the old datablock yields `name.001`: remove first, then rename.
16. **New:** occlusion is exported only through a node group named exactly `glTF Material Output` with a float input `Occlusion`; the importer does not create it, so imported ORM maps lose occlusion unless rebuilt (`materials.slot_material(orm=...)` does it).
17. **New:** the bpy wheel cannot read meshopt / quantized glTF (Draco and meshopt bridges are missing; harmless error lines at start-up). Decode with Node first (ingest does).
18. **New:** with the bpy wheel, `import mathutils` (or `bmesh`) fails unless `bpy` was imported first: `registry.load_set` imports bpy before any generator.

## 8. Verified here vs. only on the real engine

Verified here: every rule of the validator against 105 manufactured violations; the calibration set
(the files verified on the owner's PC) passes with warnings only (legacy sidecars, `cal_axes` origin
0.47 m off its footprint centre because the arrows lie on the ground, `cal_board` uses a
metallicRoughness texture); byte stability across processes; every preview is rendered from the
**re-imported** .glb (round trip through Blender's importer); catalogue fragment and merge against
`assets.schema.json`; ingest of two Tripo files.

Only the real engine can verify: Epic's importer with palette PNGs (cal used RGBA PNG; switch with
`COZYKIT_PNG_MODE=rgba` if they fail); custom split normals on two-sided masked foliage; JPEG normal
maps (OpenGL +Y convention from Tripo; Unreal expects DirectX green — the importer is expected to flip,
unverified); `KHR_materials_emissive_strength` brightness vs TECH_SPEC 7 nits; alpha-test mip coverage
of foliage at distance; occlusionTexture use by stock materials.

## 9. For the specialists (next owners)

- **Look specialist** owns `cozykit/look.py` and `cozykit/post.py` (not created yet): moods, sky,
  camera, scene rendering, painterly post, and the `glass` / `water` / `glow` builders in
  `materials.slot_material` (currently `NotImplementedError`). Hooks: `studio.cd_to_watts` (TECH_SPEC 7
  candela -> Blender watts at a chosen sun strength), `studio.STUDIO_SUN`, light sockets in sidecars
  (`sockets.light*` with color / cd / radius: place a real light there), `emit_*` strengths in nits.
  The studio rig stays neutral; do not tune assets to a mood there.
- **Landform specialist** owns new modules (`cozykit/landform.py`, `terrain.py`, `scatter.py`): rock and
  terrain sculpting (style A's soft forms were the brief before the cinematic change; follow the new
  direction), meadow scatter, far layers. Hooks: `geo.blob` (simple lumpy volume to replace),
  `foliage.tuft_cards` / `foliage_cards`, the `landform`, `far_silhouette`, `tuft`, `shrub` categories,
  profiles (use `cinematic` for new work; add a profile JSON if the numbers do not fit), `ingest` for any
  generator-made rock or prop.
- Everyone: register assets with `@asset(..., profile=...)`, build with `--out /tmp/...` while iterating,
  look at every preview, and keep `python tests/test_cozykit.py` and `--selftest` green.
