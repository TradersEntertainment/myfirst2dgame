# Report: cozykit lead — the asset toolkit as style-agnostic infrastructure (2026-11-27)

History: started as stage 1 of the workflow `tools/workflows/sunturn-cozykit-foundation-*.js` (port the
storybook look into a production toolkit). Mid-run the owner retired the storybook look; the director re-scoped
the lead by message, which — a harness trap, see HANDOFF §2c — resumed a second copy of the same agent while the
first kept working; the workflow was stopped and one agent finished alone. The specialists, demo scene and
reviews of that workflow never ran.

The director re-ran after the agent finished: `python tests/test_cozykit.py` → 22 tests OK;
`python -m cozykit.validate --selftest` → storybook 53/53, cinematic 52/52, **105 / 105 violations caught**;
`python -m cozykit.validate ../Sunturn/SourceAssets/meshes/{cmn,kap,cal}` → 17 files, 0 failed, 7 warnings.
(All commands run from `pipeline/` with `/opt/sunturn/venv/bin/python`.)

## Package map (`pipeline/cozykit/`)
| Module | What it does | Needs bpy |
|---|---|---|
| `vocab` | slots, layers, sway, sockets, S/B/G axis conversion, tolerances | no |
| `profile` + `profiles/*.json` | budgets, `max_slots`, texture size and kinds (allow / warn / error), formats, size guide and cap, extensions | no |
| `glb` | GLB reader / writer / repacker, image headers | no |
| `sidecar` | file analysis, sidecar document, catalogue entry | no |
| `validate` | rules V01–V20, CLI | no |
| `selftest` | per-profile mutation self-test | no |
| `catalog` | fragment, plus a merge that keeps foreign entries' text | no |
| `registry` | `@asset`, set loading, source hash | no |
| `paths` | output and cache locations | no |
| `geo` | solids, lathe / tube with UVs, booleans, half-disc, UV into atlas regions, merge by slot, `noise_vec` | yes |
| `foliage` | canopy cards, tuft cards, camera-facing winding | yes |
| `materials` | plain glTF PBR slots, including normal / ORM | yes |
| `export` | exporter, normaliser, write-if-changed | yes |
| `build` | build CLI and generator `Ctx` | yes |
| `studio` | previews rendered from the re-imported GLB, night variant, contact sheet | yes |
| `ingest` (+ `tools/gltf_decode.mjs`) | external GLB → contract asset | yes |
| `paint` | atlas / cache / encoders (infrastructure); painters and palettes (storybook, provisional) | no |

## Profiles
| | storybook | cinematic |
|---|---|---|
| Max materials | 3 | 4 |
| Base colour | 1024 px, JPEG (PNG on opaque is a warning) | 2048 px, JPEG or PNG |
| normalTexture / occlusionTexture | error | allowed |
| metallicRoughness texture | warning | allowed |
| File size warning / hard cap | 400 KB / 2 MB | 4 MB / 16 MB |
| Budgets | hero 15k, building 20k, medium 4k, small 1.2k, tree 7k, shrub 3k, tuft 120, far 800, landform 20k, creature 4k | about 10× storybook |
| Allowed extensions | KHR_materials_emissive_strength | KHR_materials_emissive_strength |

An asset's sidecar names its profile; `--profile` on the validator overrides it. **Cinematic is the contract for
the new direction; its numbers are a first guess sized on the Tripo files.**

## Commands
`python -m cozykit.build <set> [ids] [--preview] [--force] [--out <root>]` · `python -m cozykit.validate <paths>`
· `python -m cozykit.validate --selftest` · `python -m cozykit.catalog --check` (14 entries →
`pipeline/cozykit/catalog/assets.cozykit.json`) · `python -m cozykit.catalog --merge-into <assets.json> --check`
(on a copy of the game catalogue: 35 foreign entries kept byte for byte, 14 added; second run "already up to
date" — **the real `assets.json` has not been merged yet**) · `python -m cozykit.ingest <glb> --intent <json>
--out /tmp/x --preview`.

## Reduced proof set (storybook profile, provisional; previews rendered from the re-imported .glb)
| Asset | Triangles | Slots | .glb | Textures |
|---|---|---|---|---|
| cmn_crate_a | 940 | opaque | 79 KB | 512 JPEG |
| cmn_pot_a / _b / _c | 680 / 520 / 440 | opaque | 44 / 40 / 39 KB | 512 JPEG |
| cmn_flowerpot_a / _b | 488 | opaque, foliage | 73 KB | 512 JPEG + 512 PNG |
| cmn_grass_tuft_a / _b / _c | 40 / 36 / 48 | foliage | 18–19 KB | 256 PNG |
| cmn_flower_tuft_a / _b / _c | 40 | foliage | 16 KB | 256 PNG |
| cmn_lantern_post_a | 920 | opaque, opaque_metal, emit_lamp | 64 KB | one shared 512 JPEG |
| kap_vine_a | 525 | opaque, foliage | 73.5 KB | 128 JPEG + 512 PNG |

The lantern's `emit_lamp` is 8 nits; its light socket is `#ffc070`, 20 cd, radius 8 m.
Retired generators (bench, walls, bushes, cat, trees, cottage) are kept as reference code in
`pipeline/assets/_retired_storybook/` with their measured numbers (cottage 3,940 triangles / 333 KB).

## Ingest results (Tripo set 1, into /tmp, cinematic profile, both validate OK)
| | cat_loaf/text.glb | fountain/text.glb |
|---|---|---|
| Input | 2,556 KB, meshopt + quantized | 3,318 KB |
| Intent | length 0.45 m, yaw −90, budget 20k, 1024 px | height 2.0 m, yaw −90, budget 40k |
| Triangles | 48,422 → 19,599 | 47,200 → 39,200 |
| Textures (base / ORM / normal, JPEG) | 1024 px: 95 / 98 / 74 KB | 2048 px: 363 / 229 / 469 KB |
| Output | 780 KB | 2,018 KB |
About 1 s per file after decoding; identical bytes on a second run.

## Decisions
- Allowed extension: `KHR_materials_emissive_strength` only.
- Textures: opaque base colour baseline JPEG q88; foliage PNG with binary alpha, bled colour, palette-quantised;
  ingest ORM JPEG q90, normal JPEG q92 (4:4:4).
- Byte stability: the Blender exporter embeds the source bytes; a normaliser guards against re-encoding and drops
  `extras`; sidecars have a fixed key order and no timestamps; files are written only when their bytes change.
  `mathutils.noise.noise_vector` is nondeterministic across processes — replaced by `geo.noise_vec`.
- "Front" = −Y in Blender, −Z in scene space; enforced geometrically only for foliage (≥ 80 % of card triangles
  face the camera), a declaration for hard assets.

## Weak / unverified
- Only the real engine can tell: palette PNGs in Unreal, JPEG normal maps (Tripo uses OpenGL +Y; Unreal's flip is
  assumed), emissive strength against TECH_SPEC §7 nits.
- No builders yet for glass, water, glow.
- **Skinned characters are not covered:** V05 / V06 reject skins in both profiles; a `character` profile is the
  next extension.
- Ingest: cannot decode Draco or basisu; needs Node and `/tmp/sunturn-tripo-tools` (a fresh container loses it;
  the npm install line is in `docs/COZYKIT.md` §4); decimation is a plain Collapse (UV and normal-map quality of
  decimated meshes not reviewed in close-up); yaw must be read off a preview — Tripo files do not share one
  facing.
- The studio's scale mannequin can fall out of frame for very small assets.

## For the next people
- Look / previz engineer: owns the new `cozykit/look.py`, `post.py` and the glass / water / glow builders; use the
  light sockets in sidecars and `studio.cd_to_watts`; `emit_*` strengths are in nits.
- Ingest user: always `--out /tmp` first, look at the preview, fix yaw and size in the intent, then ingest into
  the repo. Use the cinematic profile for new work.
