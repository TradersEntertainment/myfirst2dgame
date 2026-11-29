# The play line from generated pieces, stage 2 — progress

Brief: `docs/handoff/briefs/play_line_kit_engine.md`. Working copy `/home/user/wt/east` (base dd0b24a).
Baseline before any change: `make -C native/demo test JOBS=2` green in five configurations (1 min 3 s).

## Step log
- Read the brief, stage 1's report and its two pictures; read the card road end to end (cards.py, bkd sidecars,
  sunturn_setup config/scan/importer/cards/materials/manifest/runner, SunturnProbeDemo.cpp PlaceFeelBackdrop and
  DrawFeelLab, SunturnScenery statics/dynamics, SunturnDirectorDemo glows, Paketle.bat + tools/version.py cook-check,
  Config/DefaultGame.ini DirectoriesToAlwaysCook /Game/Sunturn/Gen).
- Item 1, playkit (`pipeline/playkit/fit.py`):
  - the burner's leftover: located by measuring the cage's faces by radius and height (a ring r 0.06-0.12 m standing
    on the cage's top plate, z 3.535-3.589 in the piece frame, inside both lanterns: b is the same cage turned);
    cut with the burner. The plate (z >= 3.589) and the frame stay.
  - the bell: `darken_bell` gives pk_bell its own material and base-colour image, luminance laid on a dark bronze
    ramp with 12 % of the original hue's departure from grey (mean sRGB 0.33 0.34 0.28 -> 0.29 0.21 0.12). Looked at
    the texture before / after (scratch).
  - `build.sh` gains the stage-2 kit step (`python -m cozykit.kit`). **Running end to end now** from an empty
    `_cache` (log: scratchpad build_sh_run1.log), started 2026-11-29 ~13:55.

- Item 1, the kit as assets: `pipeline/cozykit/kit.py` + profile `pipeline/cozykit/profiles/kit.json` (lit: base,
  normal, ORM allowed, emissive an error; 2 slots; budget 15k; guide 4 MB, hard 8 MB). Writes only what the lab places
  (50 assets on stage 1's files), names slots by their source piece (`opaque_iron`, `opaque_bracket`, `opaque_bronze`,
  `opaque_sign`, `opaque_lantern`, `opaque_stone`), bakes `_mx` / `_my` / `_mxy` ground variants, cuts tiles that run
  more than 0.10 m past x 52.4 / 93.0 (`_w..` / `_e[n]..`), previews, catalogue merge, `pipeline/playkit/out/lab_kit.json`
  (134 pieces, covers `bkd_serit_16`, `bkd_serit_26`). Tried on stage 1's out/ into scratch: 50 assets, 0 errors, 0
  warnings; contact sheet looked at.
- Item 2, the lab's data (portable, `st_feel_lab.h/.cpp`): `LabKit` / `LabKitPiece` / `LabKitRole`,
  `read_probe_feel_kit`, `kit_frame_statics`, `cards_not_covered`, `zone2_statics_owned` (owner per shape; the 8.9 m
  sign gallows removed), `sign_post_stand_in`, `FeelLab::set_kit`, `kit_parts_drawn`; `LabPart.kit` (int16 in padding,
  36 bytes kept); `LabStatic` gains scale + tint. `feel_tool probe-json --kit lab_kit.json` moves each piece's pale
  shapes from "statics" into its `stand_in`; Makefile passes `--kit`.
- Item 3: `BreathShow::iron_answer` (bollard / post hits, 20 steps, unit); world_view draws posts (top rings
  `lab_kit_ring_m` 6 mm) and bollards (jolt `lab_kit_jolt_m` 2 cm) as pieces.
- Item 4, shell: PlaceFeelBackdrop places kit statics / stand-ins, hides covered cards when the ground is complete,
  calls set_kit; DrawFeelLab draws `Part.kit >= 0` with the piece's asset, unit scale, no tint; glow `AngleDeg` and
  `MakeGlowRotation`. `bash native/mock_compile.sh`: all passed (first try).
- Item 4b, glow angle: LabGlow `angle_deg`; a spark with a tail is ONE quad along head - tail.
- Editor Python: `config.KIT_ROOT` `/Game/Sunturn/Gen/Kit`, `KIT_SETS`, manifest validation root, `cards.after_kit_import`
  log line; test `KitPieceTests` in `pipeline/tests/test_setup.py`.
- Item 5 (drafts): `draw_street.py` `Kit` + `draw_kit_statics`; `draw_breath.py` dump with `--kit`, pieces turned by
  roll, glows turned by angle. Not yet run.
- Item 6: tests `kit_assets`, `kit_rule_points`, `kit_fallback`, `glow_angle` in `native/demo/test_feel_b.cpp`. Not yet
  run (waiting for build.sh to write the real kit).

## Design decisions (so far)
- Kit assets: set `kit`, ids = the playkit asset ids (`pk_*`), folder `Sunturn/SourceAssets/meshes/kit/`, profile
  `kit` (lit: base colour, normal, metallic-roughness from the piece; no emissive), imported into
  `/Game/Sunturn/Gen/Kit/<id>/` (not `Meshes`: the friends' cook moves `Gen/Meshes` out; `Gen/Kit` stays, like
  `Gen/Backdrops`). Lit materials = the glTF importer's own (Epic's stock glTF material instances), like the cards'
  first path.

## Unreal calls added (kept as I add them)
None new so far. Shell: `MakeGlowRotation` is our own static built like `MakeRotation` (Mul of two FSunturnQuatS);
everything else reuses calls the file already makes (`Library.HasManifestMesh`, `Statics.Add`, `Out.Dynamics.Add`,
`DemoGlows.Add`, `FString`, `SunturnFiles::Utf8ToString`, `Diag.Info/Warn`, `FString::Printf`). Editor Python
`cards.after_kit_import` uses exactly the helpers of `cards.after_import` (`_parts`, `load`, `getp`, `path_of`, `to_str`).

## Close-out (2026-11-29, ~14:50)
- `build.sh` end to end: exit 0, 33 min 45 s; 50 kit assets, 0 errors; lab_kit.json 134 pieces.
- probe_feel.json regenerated (`make -C native/demo probe_feel`): 134 kit pieces, 64 statics (was 116), 44 cards.
- `make -C native/demo test JOBS=2`: five configurations green; digests 687493cdf1204f21, e8476e68a6db4556,
  34c1bfed92fb8254, 8425b391d40eb753 unchanged; phase B suite 22 tests / 223 checks.
- Mock compile green; setup tests 73 OK; gate (worktree mode, HEAD 9501276) all green, 559 s.
- Drafts: `previews/feel_lab/kit_engine/frame_{54,60,72,79}.png`, `K5`, `K7` (looked at; repair round: now `.jpg`).
- Final report `playkit__engine_final.md`; PC brief `docs/handoff/briefs/feel_lab_pc_roundKit.md`.

## Repair round (2026-11-29, after two reviews)
- `sunturn_setup.run_blocking()` (runner `_begin` shared with `start`; loop over the same phases; async strategy
  refused; fixed last line) + `BlockingRunTests` (3). Kit data textures: sRGB cleared, compression / flip logged;
  `set_kit_normal_flip`. Fake: `wait_for_completion`, texture props. Setup tests 77 OK.
- Shell: the sphere fallback of an angled glow turned (`MakeRotation(0, 0, AngleDeg)`). Mock compile green.
- `st_feel_lab.cpp kit_frame_statics`: ground all or nothing; missing names by whole name. Tests: one tile missing draws
  no ground mesh; names once; rest depth; posts ring / bollards jolt and settle.
- `kit.py`: triangle clipping at the limits (10 cut GLBs rebuilt, `python -m cozykit.kit`: 50 assets, 0 errors); tag
  `moving` for posts / bollards (50 sidecars rewritten).
- Drafts: ground from GLBs, covers hidden, back-card order; frame_93 (east join); K5/K7 as JPEG (1.7 / 3.0 MB).
- PC brief §1, §2 (silent commandlet, last line, textures), §3 (normal crop), §5 (what the drafts show, joins); docs/SETUP_SCRIPT.md.
