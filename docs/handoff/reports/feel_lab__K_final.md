# Feel lab pass K — the street stands behind the strip (final report)

Brief: `docs/handoff/briefs/feel_lab_passK_street_cards.md`. PC brief: `docs/handoff/briefs/feel_lab_pc_roundK.md`.
Progress log: `docs/handoff/reports/feel_lab__K_PROGRESS.md`. Date 2026-11-28.

**Sahip için:** Akşam sokağının resmi artık oyunun içinde, şeridin arkasında dört büyük düz kart olarak duruyor (evler,
ön sıra; arkada uzak kasaba, dağ ve gökyüzü). Şerit akşama göre koyu taşa boyandı; laboratuvar alacakaranlıkta açılıyor.
PC'de hiçbir şey henüz denenmedi: yardımcı aktarıp derleyecek ve dört kareyi bizim referans resimlerimizle karşılaştıracak.

## 1. What a player sees in the first ten seconds
The lab opens in zone 2 at dusk (18.3). Behind her, 2.5 m behind the lane, the painted street of round 3: the tea-house
on the left, his house with the blue door and the lit lantern where the first lamp post stands (x 54), the baker's
stair, the grocer (BAKKAL); above the roofs the far town, the hill, the tower and the dusk sky (a 221 m card at z 200).
The lane's top is wet dark stone, its front wall and the test blocks dark stone; the lab's own posts, bollards, bells
and signs in a warm pale grey with their brass; she is the white figure. The title and "Bir deneme düzeneği; oyunun
görüntüsü değildir." stay, now in cream. Lighting all six lamps slides the sky from dusk to 20.6 (between blue hour
and night) instead of from day to dusk. References: `previews/feel_lab/street_behind_{35,54,62,70}.jpg`.

## 2. The cards as assets
- Tool: `pipeline/cozykit/cards.py` (`python -m cozykit.cards`), pure Python + pillow, GLB written by `cozykit.glb`,
  sidecar by `cozykit.sidecar`, validated by `cozykit.validate`, entries merged into `Content/Sunturn/Data/assets.json`
  (only `bkd_*` touched). Inputs copied into `pipeline/backdrop/gurup/` (the artist's `backdrop.json` + tiles).
- **The one command** that rebuilds everything from the artist's folder (it ran at 18:15 on the FINAL tiles):
  `cd pipeline && /opt/sunturn/venv/bin/python -m cozykit.cards --copy-from /home/user/myfirst2dgame/previews/street/backdrop/backdrop.json && make -C ../native/demo probe_feel street_previews`
- Assets (set `bkd`, category `backdrop`, profile `backdrop`, `Sunturn/SourceAssets/meshes/bkd/`, previews
  `previews/assets/bkd/`):

  | id | size (m) | z | picture | alpha | GLB |
  |---|---|---|---|---|---|
  | `bkd_gurup_far_0` | 221 x 154.7 | 200 | 3200 x 2240 JPEG (bytes as delivered) | opaque | 1.3 MB |
  | `bkd_gurup_front_0` | 21.5 x 15.5 | 2.5 | 2150 x 1550 PNG | MASK 0.5 | 4.6 MB |
  | `bkd_gurup_front_1` | 32.25 x 15.5 | 2.5 | 3225 x 1550 PNG | MASK 0.5 | 7.4 MB |
  | `bkd_gurup_front_2` | 22.25 x 15.5 | 2.5 | 2225 x 1550 PNG | MASK 0.5 | 4.9 MB |
- Material `emit_card`: base colour factor black, emissive texture = the picture (factor 1, strength 1 nit in the file;
  the game sets the real strength per card), roughness 1, metallic 0, `KHR_materials_specular` factor 0, single-sided.
  **Alpha:** where the picture has alpha (the house row) the picture is also the base colour texture (glTF reads alpha
  only there; the black factor keeps the colour black) and the slot is `alphaMode MASK`, cutoff 0.5: a cut-out, never
  blended. The far layer is opaque (emissive texture only).
- **Texture limit assumed: 4096 px a side** (profile `backdrop`): the artist's tile limit; the largest size every
  SM5 / D3D12 GPU samples without virtual texturing; and the game camera shows ~117 px per metre at the lane, so the
  100 px/m tiles are already about 1:1 (no mips needed: linear, clamped sampler). Nothing was scaled. Sides that are not
  a multiple of 4 (block compression) are padded with the picture's own edge pixels and the UVs leave the padding out
  (2150 -> 2152 etc.): no resampling.
- Contract changes (all in place, documented in `docs/TECH_SPEC.md` §6.1 "Backdrop cards"): new profile
  `pipeline/cozykit/profiles/backdrop.json`; `validate.py` V09 lets an `emit_*` slot be MASK only for category
  `backdrop` (single-sided). Kit build sources (and so every other asset's source hash) are untouched.
  `cozykit validate`: 67 files, 0 failed (the cards warn only "not a power of two").

## 3. `probe_feel.json` and the lab's frame
- `feel_tool probe-json --backdrop pipeline/backdrop/gurup/backdrop.json` (the Makefile passes it; `make -C native/demo
  probe_feel`) writes `"backdrop": [{"asset", "x", "y", "z", "width", "height", "nits"}...]` far to near (x = the middle
  of the card's lower edge, y its lower edge, z depth; nits 0.5 each), `"start_hour": 18.3`, `"goal_end_hour": 20.6`.
  The test still fails when the committed file differs from what the tool writes.
- Portable (`Shell/Demo/st_feel_lab.h/.cpp`): `LabCard`, `LabStatic`, `cards_from_backdrop_json` (the ids cozykit gives),
  `read_probe_feel_backdrop` (a broken entry is left out with one message; no list = no cards), `sort_cards_far_to_near`,
  `backdrop_frame_statics` (one static per card at its place with slot `emit_card` and its nits, no shadows, far to
  near; a card whose asset is missing is skipped with the line `backdrop card <id> not imported: skipped`),
  `FeelLab::set_goal_end_hour` (presentation; no digest reads it). Test `backdrop_cards` in `native/demo/test_feel_b.cpp`
  (the artist format, the committed file, order, statics, skip, broken entry, the end hour changes no digest, the
  collision and strike world still the compiled ones).
- The shell (below) turns each `LabStatic` into an `FSunturnPlacement` plus an `FSunturnSlotEmission` (EmissiveFactor
  white, EmissiveStrength = nits) through the existing static path the light maquette uses (`ApplyStatics` /
  `ApplySlotEmission`).
- Nits 0.5: the dusk auto-exposure sits at its EV100 -0.5 floor, where mid grey is ~0.088 cd/m²; 0.088 / 0.18 ≈ 0.5, so a
  pixel shows about as authored. First guess: the PC helper tunes it (F5).

## 4. Dusk dressing (only when a backdrop is present; the old file comes back without `--backdrop`)
Hours: start 18.3 (the sky table's "dusk" key), the goal's end slides to 20.6 (blue hour 19.2 -> night 21.0: a visible
darkening, the lamps then dominate). Tints: the lane's top a 1 cm wet-stone skin `#3A3B3E` over every solid block; walls
and blocks `#4B4741`, the foothold `#5E5850`, the void `#1C1B1A`; the lab's chalk iron (posts, bars, crowns, lantern
frames: `looks.chalk` and the statics) `#C2BBAE`; brass, polish, the body (`#F4F0E9`) unchanged. The pale ground plane
and the white house stand-ins behind the lane are dropped (the picture replaces them; the round dressing posts stay).
The zone-3 note now says the street behind is only a picture. Checked against the final dusk picture: posts, bollards,
the figure and the words read clearly (the reference pictures).

## 5. Unreal side — every line unverified until the PC round
- `Shell/SunturnAssetLibrary.h`: `bool HasManifestMesh(const FString& AssetId) const { return ManifestMeshPaths.Contains(AssetId); }` (TMap::Contains, KNOWN).
- `Shell/SunturnDirector.cpp`: `Probe.PlaceFeelBackdrop(*AssetLibrary.Get(), Diagnostics);` after both `RegisterPlaceholders` calls (BeginPlay, ReloadData).
- `Shell/SunturnProbe.h`: the declaration of `PlaceFeelBackdrop`; members `std::vector<stdemo::LabCard> FeelCards`, `TArray<FSunturnSlotEmission> FeelCardEmission`, `bool bFeelBackdrop`.
- `Shell/SunturnProbeDemo.cpp`: `#include "Shell/SunturnAssetLibrary.h"`; at the end of `LoadFeelLab` the block that reads the cards and `goal_end_hour` (Diag.Warn per message, `FeelLab.set_goal_end_hour`); `PlaceFeelBackdrop` (FSunturnPlacement / FSunturnSlotEmission per card, `Diag.Info` per skipped card and one summary line); in `DrawFeelLab` `Out.StaticEmission = FeelCardEmission;`; in `BuildFeelLabUi` `Ink` / `InkFaint` become cream when `bFeelBackdrop`.
- No new engine call: TArray/TMap/FString/FLinearColor/Diag members already in the facts; `mock_compile.sh` green.
- Setup package (Python, run on the PC): `config.py` `BACKDROP_ROOT`, `BACKDROP_SETS`, `mesh_root_for`; `importer.py` the destination and the `cards.after_import` call; `manifest.py` accepts `Backdrops`; `cards.py` (new); `materials.py` `build_card` + registry entry. Engine names used are VERIFIED in the facts (`MaterialExpressionTextureSampleParameter2D`, `get_material_expression_output_names`, `connect_material_property`, `set_material_instance_parent` / `_texture_parameter_value`, `MaterialInstanceConstantFactoryNew`, `static_materials` / `material_interface`); UNSURE remain the pin name `A` (asked from the node first) and the engine path `/Engine/EngineResources/DefaultTexture`.
- **Texture setting:** wanted `Compression Settings = BC7` (`TextureCompressionSettings.TC_BC7`) on the cards' textures
  against banding in the dark gradients. The setup does not set it (the enum is not in the facts); it logs it per card;
  the PC helper checks for banding and sets it by hand if needed (PC brief 2.3).

## 6. The fallback and the switch
If the picture's own light does not come through Epic's importer (cards black, or lit grey): `M_Sunturn_Card` (built by
the setup every run: unlit, masked 0.5, emissive = Picture x EmissiveFactor x EmissiveStrength, opacity mask =
Picture.A; the parameter names of the glTF import, so the game's nits reach it unchanged). Switch, no new build, in the
editor's Python console: `import sunturn_setup.cards as c; c.use_unlit_cards()` (one `MI_<id>_Card` per card with its
imported picture, put on the mesh's slot, saved); back: `c.use_imported_cards()`. Tested against the strict fake.

## 7. What ships (the friends' zip)
`/Game/Sunturn/Gen` is always cooked (DefaultGame.ini). The cards live in their own folder **`/Game/Sunturn/Gen/Backdrops`**:
the helper moves `Content/Sunturn/Gen/Meshes` (and the 11 `mus_*`) out as in M0-F2 and leaves `Gen/Backdrops` (and
`Gen/Materials`, `Gen/Audio`) in place. The container listing must show `Gen/Meshes` 0, `Gen/Backdrops/bkd_gurup_` > 0
(every card's mesh, material instance and textures), `M_Sunturn_Card` 1, `/InterchangeAssets/gltf` > 0 (parents, by
reference), the usual zeros; loose data `probe_feel.json` and `gen_manifest.json` with the four `bkd_gurup_*`.

## 8. Proof that the three records did not move
`git diff` of `Content/Sunturn/Data/feel_playthrough_{A,B,goal}_replay.txt` and `native/demo/feel_playthrough_*.txt`
is empty; `make -C native/demo test` regenerates them in five configurations and compares byte for byte, and replays
each: A ends `5564 687493cdf1204f21`, B `4122 e8476e68a6db4556`, goal `2974 34c1bfed92fb8254` (the same as J-2).
The play scripts never read `probe_feel.json`; the backdrop reader is separate from `read_probe_feel_value`.

## 9. Not verified
Everything in the engine: the import of the cards (slot name kept, `EmissiveStrength` parameter present on the MASK
parent, the second texture), the picture's brightness at nits 0.5, fog on the 200 m card, the cut-out edges (straight
alpha: possible dark fringe), banding at the default compression, the fallback material compiling (default texture
path, pin `A`), `static_materials` write-back, the HUD in cream, the frame rate with four large masked cards. The
reference pictures draw the strip's shapes flat (×0.8), not lit. The source tiles are in the repository twice (inputs
in `pipeline/backdrop/gurup/`, ~19 MB, and embedded in the GLBs, ~18 MB).

## 10. Checks run here
`make -C native/demo test`: lint 0 findings, five configurations green (phase B 17 tests incl. `backdrop_cards`).
`pipeline/tests/test_setup.py`: 72 tests OK (new `BackdropCardTests`, the card enhancement). Gate (working tree, `GATE_JOBS=2`):

| step | result | seconds | what |
|---|---|---:|---|
| tree | green | 0 | needed files in HEAD |
| snapshot | green | 0 | Source+native == HEAD |
| core | green | 336 | lint + 6 configs |
| mock | green | 15 | shell vs stubs |
| mock-selftest | green | 70 | mutations caught |
| setup | green | 2 | editor setup tests |
| data | green | 2 | schemas + V1..V18 |
| sim-check | green | 4 | st_sim --check-data |
| sim-clips | green | 1 | st_sim --check-clips |
| solve | green | 1 | st_sim --solve-all |
| assets | green | 1 | cozykit validate |
| toolchain | green | 0 | pins vs PC report |
| **total** | **green** | 432 | mode worktree, HEAD cb1f9dd |
