# The play line from generated pieces, stage 2 — the pieces stand in the game (final report)

**Sahibine (Türkçe):**
1. Oyun çizgisindeki her demir şey (6 lamba direği ve feneri, 6 babalık, 3 çan ve darağacı, 4 tabela ve direkleri,
   2 kapı lambası) ve x 52,4 ile 93 arasındaki taş zemin artık oyunun kendi parçaları: 50 dosya, ışık alan malzemelerle.
   Bir parça eksikse eski soluk şekil yerinde kalır; hiçbir vuruş noktası, hiçbir kural, dört kaydın hiçbiri değişmedi.
2. Çan yeşil pastan eski koyu bronza boyandı, fenerin içindeki kırık parça kesildi, 8,9 m'lik uzun tabela kolu kalktı;
   vurulan direk tepesinde birkaç milimetre titrer, babalık sarsılır; kıvılcımlar artık nokta değil, kısa çizgi.
3. Hiçbiri motorda çalışmadı: PC turu `feel_lab_pc_roundKit.md` önce eksenleri (direk dik mi, kolu sağa mı) tek bir
   resimle kanıtlayacak, sonra fenerin alevini, taşın ışığını ve zip'i.

From the stage-2 engineer, 2026-11-29. Brief `docs/handoff/briefs/play_line_kit_engine.md`. Progress log
`playkit__engine_PROGRESS.md`. PC brief `docs/handoff/briefs/feel_lab_pc_roundKit.md`.

## What stands where
| item | where | state |
|---|---|---|
| 1 kit as assets | `pipeline/cozykit/kit.py`, `pipeline/cozykit/profiles/kit.json`; 50 GLB + sidecars in `Sunturn/SourceAssets/meshes/kit/` (83 MB, largest 3.03 MB); previews `previews/assets/kit/`; 50 `pk_*` entries in `assets.json` | built, validated (0 errors) |
| 1 playkit repairs | `pipeline/playkit/fit.py` (`darken_bell`, the burner's collar cut), `build.sh` (+ the kit step) | `build.sh` ran end to end once: 33 min 45 s, exit 0 (see below) |
| 1 import | `Sunturn/Content/Python/sunturn_setup/` config (`KIT_ROOT` `/Game/Sunturn/Gen/Kit`, `KIT_SETS`, `KIT_DATA_TEXTURES`, `BLOCKING_*`), importer, manifest, cards (`after_kit_import`, `_kit_data_textures`, `set_kit_normal_flip`), runner + `__init__` (**`run_blocking()`**, repair round) | fake-unreal tests green (77: `KitPieceTests`, new `BlockingRunTests`) |
| 2 lab data | `st_feel_lab.h/.cpp` (LabKit, reader, frame statics, stand-ins, set_kit), `feel_tool probe-json --kit`, `native/demo/Makefile` (`KIT`), `probe_feel.json` "kit" (134 pieces, covers `bkd_serit_16`, `bkd_serit_26`) | regenerated, identical in five configurations |
| 3 struck things move | `st_breath_show.*` `iron_answer`; world_view posts (`lab_kit_ring_m` 6 mm at the top) and bollards (`lab_kit_jolt_m` 2 cm) | native only |
| 4 shell | `SunturnProbeDemo.cpp`, `SunturnProbe.h`, `SunturnDirectorDemo.cpp` | mock compile green |
| 4 glow angle | `LabGlow.angle_deg`, `FSunturnGlowState.AngleDeg`, `MakeGlowRotation`; a spark with a tail is one quad | native test `glow_angle` |
| 5 drafts | `draw_street.py` (`Kit`, `draw_kit_statics`, `Kit.draw_ground` from the GLBs, covered cards hidden, pieces behind the back card first), `draw_breath.py` (`--kit` dump, pieces turned by roll, streaks, `--jpg`) ; `previews/feel_lab/kit_engine/frame_{54,60,72,79,93}.png`, `K5.jpg`, `K7.jpg` | looked at |
| 6 tests | `test_feel_b.cpp`: `kit_assets`, `kit_rule_points`, `kit_fallback`, `glow_angle`; `test_setup.py` `KitPieceTests` | green |
| 7 PC brief | `docs/handoff/briefs/feel_lab_pc_roundKit.md` | written |
| TECH_SPEC | §6.1 a bullet for the kit set | written |

## Repair round (two reviewers, 11 findings)
- **The synchronous import (findings 1, 5).** `sunturn_setup.run_blocking(force=False)` drives the runner's own phases
  in a loop, in one call, with no tick callback: `wait_for_completion` on the asset registry (VERIFIED in the facts),
  then scan, the jobs (a waiting job polled every 0.05 s, the timeouts unchanged), discover, manifest, materials, save,
  finish. `interchange_async` refuses itself in a blocking run (it needs ticks); the two AssetTools strategies are
  synchronous and come first (round 7 imported this way headless). It ends with the fixed line
  `SunturnSetup: blocking run done, N imported, M failed` and returns M + setup errors (0 clean, -1 not started).
  `run()` is unchanged. Tests: three new cases under the strict fake (no tick used, the registry still loading, the
  async strategy skipped, refused while a ticked run runs). The PC brief's step 2 now uses the hidden commandlet and
  names the last line; `docs/SETUP_SCRIPT.md` has the command.
- **Texture colour spaces (finding 2).** After each piece's import the `NormalGL_*` and `ORM_*` textures get
  `srgb = False` (a bool, right for data either way) and are saved; compression and `flip_green_channel` are read back
  and logged beside the wanted values (`TC_NORMALMAP`/flip True, `TC_MASKS`). Not enforced: the compression enum is not
  in the facts (the cards' precedent), and forcing the flip could flip twice if Epic's glTF translator already flips. A
  console switch `cards.set_kit_normal_flip(True/False)` and a crop of the lane under a lamp in the PC brief catch it.
- **Sphere fallback (3):** an angled glow's ellipsoid is turned like the quad (`MakeRotation(0, 0, AngleDeg)`).
- **Over 8 MB (4):** `K5.png` 8.8 MB and `K7.png` 17 MB replaced by `K5.jpg` 1.7 MB and `K7.jpg` 3.0 MB (regenerated
  with the new ground, `draw_breath.py --jpg`).
- **Drafts (6):** the ground is drawn from the kit's own GLBs (per-triangle colour from its picture, the K2 dusk
  response, a fixed light); when every tile has a GLB the covered cards are hidden, as in the engine; pieces standing
  behind the lane's back card (the door lamps) are drawn before it, so it covers their feet; `frame_93.png` shows the
  east join. The drafts show narrow gaps at the wall tiles' joins (x 62.1, 71.8, 81.5, 91.2): the PC brief asks.
- **Ground all or nothing (7):** `kit_frame_statics` draws no wall or top tile unless all are there (then the cards
  alone); the log says `incomplete (n of 101 there; none of its tiles drawn, the cards stay)`. Test added.
- **Cut edges (8):** `kit.py cut` clips each crossing triangle against the plane (position, normal, uv interpolated,
  winding kept): the 10 cut assets now end exactly at x 52.4 / 93.0 (before: up to 0.128 m past, `pk_wall_garden_mx_en301`).
- **Nits:** rest depth checked (9a); a struck post rings and a struck bollard jolts, at rest at the end (9b, in
  `glow_angle`); the missing list compares whole names (10); the sidecar tag is `moving` for posts and bollards (11).

## Decisions
- **The road**: the cards' road with one new idea, the set's folder `Gen/Kit` (kept by the friends' cook like
  `Gen/Backdrops`; `DirectoriesToAlwaysCook /Game/Sunturn/Gen` already covers it; `tools/version.py cook-check` reads
  the manifest, so the kit is checked). **Lit materials** are the glTF importer's own instances (Epic's
  `/InterchangeAssets/gltf` parents, which the zip already carries for the cards); the files carry base colour,
  normal and metallic-roughness from the piece, and the importer's existing `instancing_pass` gives them the
  instanced-mesh usage the statics need. No new material was written.
- **Mirrors baked**: `_mx`, `_my`, `_mxy`; the reflection flips the winding (odd count), the tangent frame is built by
  Unreal at import. **Cuts at the ground's limits** (my addition, not in the brief): stage 1's layout ran a wall tile to
  x 100.8 and treads to 95.1 and over the void to 50.97; a tile more than 0.10 m past x 52.4 or 93.0 is cut there
  (10 assets `_w000` / `_e070` / `_en065` / `_en301`). **The joins**: west at x 52.4 (the void's east lip; the strip's
  cards and dark blocks left, kit stone right), east at x 93.0 (the kit's cut rubble edge against `bkd_serit_17` and the
  top card `bkd_serit_27`). Stage 1's ground frames were rendered from the uncut layout;
  since the repair round draw_street draws the ground from its GLBs and `frame_93.png` shows the east join (a sharp
  change from the kit's rubble to the card's coursed stone, a straight cut): the PC brief asks for it in the engine.
- **Stand-ins**: the pale shapes moved from probe_feel.json "statics" into each piece's `stand_in` (posts, bollards,
  gallows, the door-lamp posts); a sign post's stand-in is a post and an arm over its boards (the 8.9 m gallows is no
  longer drawn by `zone2_statics`). Lanterns, bells and boards fall back inside world_view. The polished patches stay
  always (owner "" in `zone2_statics_owned`). The ground has no stand-in: the blocks stay; the two cards it covers are
  hidden only when **every** wall and top piece is imported.
- **Posts and bollards are moving parts now** (to ring / jolt): 12 more world parts, while lanterns, bells and boards
  drop to one part each. World parts with every mesh: 61 of 96 at most (63 without the kit): **`lab_max_world_parts` stays
  96**. `LabPart` keeps 36 bytes (the kit index sits in its padding); `LabGlow` 44 -> 48 bytes, `LabWorldView` 15,020 ->
  16,044 bytes (B-030: the four UPROPERTY containers stay before the plain state; `uht-offset` lint green).
- **Shadows**: the lamps' point lights keep `bShadows = false`. Six to eight movable point lights with shadows each cost
  a cube shadow map every frame with Lumen at 118 fps, and the pieces now cast shadows from the moon key
  (`bCastShadows = true` on every piece), which grounds her feet on real stone; the PC brief asks whether the lamps
  light the iron and the stone. One lamp with shadows is the next thing to try if the stills look flat.
- **The ring is small**: 6 mm at the post's top is about 0.7 px at 21 m: as the brief says, a few millimetres; it may
  not be visible (PC screen item 2).

## What the shell does now, in ten lines
1. LoadFeelLab reads probe_feel.json "kit" with `read_probe_feel_kit` (points resolved against the lab's world).
2. PlaceFeelBackdrop asks the manifest for every piece's mesh (`HasManifestMesh`, as for the cards).
3. `kit_frame_statics` gives the static pieces that are there (unit scale, no tint) and the stand-ins of those that are not.
4. They are added to `Statics` as placements, exactly like the cards.
5. `FeelLab.set_kit` tells the lab which moving pieces to draw as meshes; it logs two `feel lab: kit:` lines.
6. The cards the ground covers are left out when the ground is complete (`cards_not_covered`).
7. DrawFeelLab: a world part with `kit >= 0` becomes a dynamic with the piece's asset, its base as origin, its roll.
8. Its tint is empty (the piece keeps its own lit material); its scale is 1.
9. Every other part is drawn as before.
10. A glow with an angle is the same plane turned about the view axis (`MakeGlowRotation`), its SizeX along the angle.

## Every Unreal call added
**None new.** In the shell every added line reuses a call the file already makes: `USunturnAssetLibrary::HasManifestMesh`
(PlaceFeelBackdrop, pass K), `TArray::Add` on `Statics` / `Out.Dynamics` / `DemoGlows`, `FString`, `FString::Printf`,
`SunturnFiles::Utf8ToString`, `FSunturnDiagnostics::Info/Warn`, `FSunturnProbe::MakeRotation`; `MakeGlowRotation` is our
own static, written as `MakeRotation` is (two `FSunturnQuatS` multiplied with the file's `Mul`), and GlowTransform
passes its result where it passed `MakeRotation`'s. In the editor Python `cards.after_kit_import` is `after_import`'s
reading (`_parts`, `load`, `getp(... "material_interface" / "parent" / "material_slot_name")`, `path_of`, `to_str`); the
import itself is the existing `MeshJob` with another destination folder. Repair round: `AssetRegistry.wait_for_completion`
(VERIFIED in `docs/ue_api_facts.json`; `run_blocking`, beside the existing `is_loading_assets`), texture `srgb` /
`compression_settings` / `flip_green_channel` through the existing `getp` / `setp`, `EditorAssetLibrary.save_loaded_asset`
(as `_set_mesh_material`); shell: `FSunturnProbe::MakeRotation` in GlowTransform's sphere branch (as its quad branch).

## Checks run (all on this machine)
- `make -C native/demo test JOBS=2`: green in gcc17, gcc20, clang17, clang20, asan (2 min 8 s); phase B suite 22 tests
  223 checks; the four records replay to `687493cdf1204f21`, `e8476e68a6db4556`, `34c1bfed92fb8254`,
  `8425b391d40eb753` (unchanged); probe_feel.json identical to what feel_tool writes.
- `bash native/mock_compile.sh`: all passed (uht_lint 0 errors).
- `pipeline/tests/test_setup.py`: 73 tests OK. `python -m cozykit.kit`: 50 assets, 0 errors; `cozykit.validate` over
  all meshes: 0 failed (the kit's warnings are V04's id prefix `pk` against the folder `kit`, kept as stage 1 named them).
- `bash pipeline/playkit/build.sh` from an empty `_cache`: exit 0 in 33 min 45 s. It needed no repair once run as one
  (the decode step's files were made by the same command a minute before it started, from my own test of the
  lantern); the only change is the kit step at its end. Blender's exporter warns "more than one shader node tex image"
  for the joined pieces (as before).
- The gate (`GATE_JOBS=2 GATE_TMP=/tmp/kitgate_east bash tools/ci/gate.sh`, working-tree mode; the workflow had already snapshotted the tree as HEAD 9501276): all twelve steps green in 559 s (tree, snapshot, core 6 configs, mock, mock-selftest, setup, data, sim-check, sim-clips, solve, assets, toolchain).

## Checks, repair round
- `make -C native/demo test JOBS=2`: green in gcc17, gcc20, clang17, clang20, asan (2 min 5 s); phase B suite 22 tests
  226 checks (3 new); the four records replay to `687493cdf1204f21`, `e8476e68a6db4556`, `34c1bfed92fb8254`,
  `8425b391d40eb753` (unchanged); `probe_feel.json` regenerated, identical.
- `bash native/mock_compile.sh`: all passed. `pipeline/tests/test_setup.py`: 77 OK. `cozykit.kit`: 50 assets, 0 errors;
  `cozykit.validate` on the kit: 0 failed.
- Gate (`GATE_JOBS=2`, own empty `GATE_TMP`, working-tree mode): core, mock, setup, data, sim-check, sim-clips, solve,
  assets, toolchain, tree green in the full run (584 s). Two steps were red in that run and green on their own
  afterwards: `snapshot` (the workflow had not yet snapshotted the draw scripts; green at HEAD 24757c2) and
  `mock-selftest` (29 of 52: another worktree's gate ran its self-test at the same time, and `native/ue_stubs/selftest.sh`
  works in the fixed shared folder `/tmp/sunturn-stubs/selftest`; alone: green, 112 s).

## Unverified until the PC round
Everything in the engine: the import into `Gen/Kit` and its log line, the glTF -> Unreal axes (one still proves it),
lit materials under the dusk look and the lamps, the pieces' instanced-mesh usage, shadows, the cut ground's edges,
the ring and jolt, streak glows, `run_blocking` in the real commandlet (Interchange's synchronous import with no
tick, the registry's `wait_for_completion`), the normal / ORM textures' compression and green flip, the frame rate with about 0.41 M triangles more along the whole line (410,653 in 134 placements) (fewer in view), the zip with the kit.

## What is weak
- The drafts' ground is flat-shaded triangles in its picture's colour, not lit; stage 1's ground frames are from the
  uncut layout.
- The wall tiles' joins leave narrow gaps (the strip's block shows through in the drafts); not repaired here (stage 1's
  layout); the PC round looks.
- The normal maps' compression and green flip are Epic's importer's choice, only reported; the blocking import is
  unverified until the PC runs it.
- 83 MB more in the zip: every top tile carries its own copy of the stair's three pictures (27 ground files).
- The treads stand up to 8 cm above the lane (stage 1's fit): her feet may sink into the slabs' tops.
- The bollards are stone, not cast iron with a brass cap; the high bell's gallows is a bare 5.9 m pole (stage 1).
- The ring is likely invisible at 21 m; the jolt is 2 cm.
