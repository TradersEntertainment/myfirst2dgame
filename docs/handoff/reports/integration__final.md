# The rework's integration: engineer C's final report (the shell)

**Sahip için (Türkçe, önce bunu okuyun):**
1. Savaş bölümleri artık ekranda: yaratıklar ve bekçiler parçalarından çiziliyor (parçası henüz gelmeyen gri bir kutu,
   asla parlayan küre değil), vuruş beyaz-altın parlıyor, alevler ve enerji sol üstte, bekçinin çubukları altta, demirci
   sayfası ve ışığı sönünce perde var; tuşlar tasarımdaki gibi (F, R, Q, U, Shift ile atılma, W yalnız yukarı).
2. Editör kurulumu artık başka araçların kayıtlarını düşürmüyor, pişirilen yerlerinden taşımıyor, bölüm kartlarının 2K
   malzemesine dokunmuyor; PC turu yalnızca yeni parçaları alıyor, oyunun listesinin yedeğiyle karşılaştırıp bir şey
   değiştiyse duruyor.
3. Bunların hiçbiri henüz Unreal'da derlenmedi: Linux'taki bütün sınamalar yeşil; ilk gerçek deneme PC turu 1'de
   (istediğiniz yedi fotoğraf dahil). Müzik bilerek sessiz (yeni tema gelene kadar).

Working copy `/home/user/wt/shell` (base `b9d5611`). Brief: `docs/handoff/briefs/rework_integration.md` (items 4 and 6,
the setup, `Paketle.bat`, the PC brief) and the director's additions. Step by step: `integration__PROGRESS.md`,
section "Engineer C".

## 1. What was built
**The controller (item 4)**, `SunturnPlayerController.cpp` / `SunturnFrame.h`: design 2's keys: W up only, Space / pad A
jump, F / Y focus, R / B wave, Q / LT Lokum, U the forge, Left Shift / RB the dash, E / V / D-pad up the hands, Tab /
View the book, Esc / Menu pause, pad B back, Enter confirm; the rumble test page only from the keyboard's T and only
`#if !UE_BUILD_SHIPPING`. `EKeys::U` is in `docs/ue_api_facts.json` (KNOWN, unverified).

**The fight on the screen (item 6)**, `Shell/SunturnProbeCombat.cpp` (new, 1193 lines) and its wiring in
`SunturnProbeDemo.cpp`:
- the view's parts as static meshes by asset id through the dynamics list; a mesh the manifest does not list is a grey
  box of its stand-in size (`play_part_box`), logged once as a stand-in, never a glowing sphere; a missing light
  effect (the arc, a ring, the crescent) is not drawn; sparks and embers as glow quads, the fight's lights;
- the hit's flash and the elders' and guardians' tint through one dynamic material instance per slot
  (`SunturnScenery.cpp` ApplyPartLook: `EmissiveFactor`, `EmissiveStrength`, `BaseColorFactor`; ruling 30), with the
  editor setup's emissive add at import (`cards._foe_emissive_add`);
- Lokum from the portable state; the HUD of ruling 22 (flames and energy top left, the lamp pips and the staff's hour
  under them, the keeper's bars bottom centre, the sparks for 3 s, E's and U's pills); the help strip (only the
  moment's lines, at most four, small, bottom right, "Shift  atıl · dash") and the pause screen's full list; the
  forge's page with the menus' pattern; the curtain of her light going out, keeping the chapter (ruling 34);
- the gear's section of `Saved/SunturnProgress.json` through a temp file and a rename, never in a replay;
- the combat sounds mapped onto sounds the catalogue keeps; the retired ones and the music beds unwired (ruling 32),
  checked by `uht_lint` "retired-sound"; player text only in the Turkish and English letters and `· — … “ ”` (ruling 36),
  checked by `uht_lint` "glyph" (both with self-test cases);
- screens stop the fight (`set_screen`, ruling 23); keys a screen used never reach the lab; the pause screen's
  "SON FENERE DÖN"; the gate from `gate_point`; the seam houses, the townsperson and the warm columns from the data.

**Portable seams the shell needed** (tested on Linux): the lab's report and events merged over a frame's steps
(`play_report_merge`, `FeelLab::play_frame_report / play_frame_events`); the arena camera at 21.0 m (ruling 20);
`play_part_box`; `play_dungeon_house` and `play_warm_columns` (below).

**The editor setup and the package**: folders starting with `_` or `.` never scanned; the foes' emissive add;
`use_enemies.py --check` (17 parts in `Gen/Foes`, Turkish lines) run by `Paketle.bat` beside the other two guards.

**The stills**: `-SunturnReplayStills=<step>:<name>,...` (non-shipping) and the record steps of the owner's seven
pictures; `Content/Sunturn/Data/chapter1_replay.txt`, a byte copy of chapter I's record the shell can replay (the
Makefile checks the copy).

## 2. The director's later items
**The PC's phase 1 findings (the setup), with their causes:**
| finding | cause | fix |
|---|---|---|
| the townspeople's entries dropped | `runner._phase_discover` built the manifest only from the scan's files; the townspeople are dot-files the scan skips, imported by their own tool into `Gen/TripoNpcs` | an entry of the previous manifest with no source in the scan is kept as it is (intermediate manifests too); a missing asset is warned, not dropped |
| hero, diorama, kit and creature ids moved into the never-cooked `Gen/Meshes` | the destination came only from the source's set folder (`config.mesh_root_for`: every set without a root of its own goes to `Gen/Meshes`); those ids had no import-state record (imported as new) or a record of an earlier stand-in import (rebuilt from it) | an id whose previous entry names an existing asset in a cooked folder other than the setup's own for it is neither imported nor moved, force included (`config.is_cooked_path`, `runner._held_elsewhere`) |
| a bogus id `model` | the scan walked into `tripo_enemies/_raw` | `_` and `.` folders are never entered |
| the 17 chapter cards' 2K `MI_<id>_Card` replaced, six showing 1376 px paintings | the cards had no import-state record (another tool imported them), so the run imported them as new; an import first empties the card's folder (`MeshJob.prepare`) and the glTF importer puts its `emit_card` with the GLB's own picture back. The 2K material is made by `cards.use_unlit_cards` (parent `M_Sunturn_Card`, `Picture` the card's texture) or the PC's own script | a card with an `MI_<id>_Card` (under `Gen/Backdrops`, or on its mesh wherever it lives) is never imported again (`runner._held_cards`, `cards.own_card_material`); to re-import one, delete that material first |

**The targeted mode**: `run_blocking(sets=["combatfx", "props", "foes", "kit"])` (and `run(sets=...)`) scans only those
folders, merges their entries into the existing manifest and touches nothing else (no other entry, sound, body or
enhancement; no other asset saved; no card); its `errors` keep every earlier line not about its sets. A wrong set
name does not start it. `tools/manifest_guard.py` is the round's own proof against a copy taken before (exit 0 / 2 /
1). Documented in `docs/SETUP_SCRIPT.md`; the PC brief uses only this mode.

**After content stage 2a (the shell):** the dungeon's house comes from `seams[].dungeon`, any house
(`stdemo::play_dungeon_house`): the shell parts it as she goes in, counts the dungeon's Memory Bell as that house's
memory (ruling 21, saved at once, never in a replay) and draws it as the dungeon's door (no small room's bell or relic);
the warm-air shimmer covers every column that lifts her (`stdemo::play_warm_columns`: the chapter's, then her arena's
while its fight is on), each with its embers, heat glow, warm light and gust.

## 3. Checks (2026-12-02; `nice -n 10`, at most 2 jobs, builds in my scratch folder)
| check | result |
|---|---|
| `make -C native/demo test` (gcc17, gcc20, clang17, clang20, asan; the final state) | **all configurations passed** (it ended at 00:17:16 UTC, 36 s before the machine's restart; every binary of the five is still up to date with the sources after it, and the new tests rerun green); each configuration: core 30 tests / 525 checks, replay 7 / 275, feel lab 55 / 1010, phase B 25 / 278, body 8 / 135, wear 6 / 86, play 21 / 200 (with `frame_report`), combat lab 12 / 107 (with `shell_view` and `shell_houses_and_columns`), 0 failures |
| `native/mock_compile.sh` (the whole shell against the stubs from the facts) | all passed; `uht_lint` 0 errors, 11 warnings (the base's; none new) |
| `native/mock_compile.sh --selftest` | 107 / 107 injected errors caught (the two new checks' cases among them) |
| `pipeline/tests/test_setup.py` (the fake engine) | 115 tests OK (96 before the director's findings; 19 new: never drop or move, the cards' own material, the named sets, the guard); each of the 8 rules removed by hand turns at least one red |
| `native/lint_core.py` | 96 files, 0 findings |

Records: the four lab records (A `d7c27cca8c3a693b`, B `49e19c47460284cd`, goal `3b3a1a6e86e4e6de`, showpiece
`a497135f402f0e0f`), the six combat lab records (foes `12b9f61ab39320b8`, keeper `edfb2726b63c6292`, Lokum
`3843236d0bfed623`, forge `ec66d89d7fe848a7`, death `53ecae4ea9175513`, dungeon `28f46c662a41fde6`), the first combat
record (`c43c834bfb2b6dff`) and chapter I (`6b356f0139d8d0dc`) replay byte for byte in every configuration.

## 4. The PC brief
`docs/handoff/briefs/rework_pc_round1.md`: the silent path's rules and launch line and round Body's capture proof copied
word for word; the prototype's untracked files moved aside before the pull; the four creatures cut with
`pipeline/cozykit/parts.py` on Blender 5.0; the import by the named sets only, `gen_manifest.json` copied first and
compared after with `tools/manifest_guard.py` (stop on any change outside the sets); the three `use_*.py --check`;
`Derle.bat`; the records against their digests; the owner's seven stills by `-SunturnReplayStills` (chapter I 812,
7412, 12896; foes 1300; forge 120; Lokum 1302) and `-SunturnMacroHandPose`, each looked at and described; the log lines
of ruling 30; `Paketle.bat oyna` with the new rows of the proof table; the smoke test; the owner's saves put back.

## 5. What is left or weak
- **Nothing of the shell has been compiled by Unreal.** It passes the mock compile against stubs generated from the
  facts; `EKeys::U`, the per-slot material parameters' names on the glTF instances and the emissive add's
  `EmissiveTexture` are unverified until PC round 1. The HUD, the forge's page and the help strip were laid out by
  numbers on the virtual canvas and never seen.
- The creatures' parts do not exist yet: until PC round 1 cuts them every foe and keeper is grey boxes.
- Sounds: every combat cue borrows a kept sound; steps, landings, the crow, a bell's theme, a crate, the keeper's toll
  and the music have none of their own (`docs/quality/GAP_PLAN.md`, a generation round with the owner's word).
- Data glyphs for the content pass: the curly apostrophe in `probe_chapter2..5.json`, `probe_feel.json` and
  `probe_combat_lab.json` (I may not edit those files; `GAP_PLAN.md`).
- The setup now keeps what other tools made, but those tools (`use_hero_buildings.py`, `use_npcs.py`, the
  `.render-scratch` imports) still own their entries; one owner for every entry is a later step (`GAP_PLAN.md`).

## 6. Files changed or added
Against the base `b9d5611` (the director's commits `16669c5` and `6cce720` hold this work; I ran no git command that changes anything):

- changed `Sunturn/Content/Python/sunturn_setup/__init__.py`
- changed `Sunturn/Content/Python/sunturn_setup/cards.py`
- changed `Sunturn/Content/Python/sunturn_setup/config.py`
- changed `Sunturn/Content/Python/sunturn_setup/importer.py`
- changed `Sunturn/Content/Python/sunturn_setup/manifest.py`
- changed `Sunturn/Content/Python/sunturn_setup/runner.py`
- changed `Sunturn/Content/Python/sunturn_setup/scan.py`
- added `Sunturn/Content/Sunturn/Data/chapter1_replay.txt`
- changed `Sunturn/Paketle.bat`
- changed `Sunturn/Source/Sunturn/Shell/Demo/st_feel_lab.cpp`
- changed `Sunturn/Source/Sunturn/Shell/Demo/st_feel_lab.h`
- changed `Sunturn/Source/Sunturn/Shell/Demo/st_play.cpp`
- changed `Sunturn/Source/Sunturn/Shell/Demo/st_play.h`
- changed `Sunturn/Source/Sunturn/Shell/Demo/st_play_view.cpp`
- changed `Sunturn/Source/Sunturn/Shell/Demo/st_play_view.h`
- changed `Sunturn/Source/Sunturn/Shell/SunturnDirector.cpp`
- changed `Sunturn/Source/Sunturn/Shell/SunturnDirector.h`
- changed `Sunturn/Source/Sunturn/Shell/SunturnDirectorDemo.cpp`
- changed `Sunturn/Source/Sunturn/Shell/SunturnFrame.h`
- changed `Sunturn/Source/Sunturn/Shell/SunturnPlayerController.cpp`
- changed `Sunturn/Source/Sunturn/Shell/SunturnPlayerController.h`
- changed `Sunturn/Source/Sunturn/Shell/SunturnProbe.h`
- added `Sunturn/Source/Sunturn/Shell/SunturnProbeCombat.cpp`
- changed `Sunturn/Source/Sunturn/Shell/SunturnProbeDemo.cpp`
- changed `Sunturn/Source/Sunturn/Shell/SunturnProbeFinale.cpp`
- changed `Sunturn/Source/Sunturn/Shell/SunturnProbeNpcs.cpp`
- changed `Sunturn/Source/Sunturn/Shell/SunturnProbeSeams.cpp`
- changed `Sunturn/Source/Sunturn/Shell/SunturnScenery.cpp`
- changed `Sunturn/Source/Sunturn/Shell/SunturnScenery.h`
- added `Sunturn/SourceAssets/meshes/tripo_enemies/_tools/use_enemies.py`
- changed `docs/SETUP_SCRIPT.md`
- added `docs/handoff/briefs/rework_pc_round1.md`
- changed `docs/handoff/reports/integration__PROGRESS.md`
- added `docs/handoff/reports/integration__final.md`
- changed `docs/quality/GAP_PLAN.md`
- changed `docs/ue_api_facts.json`
- changed `native/demo/Makefile`
- changed `native/demo/test_combat_lab.cpp`
- changed `native/demo/test_play.cpp`
- changed `native/ue_stubs/selftest.sh`
- changed `native/ue_stubs/uht_lint.py`
- changed `pipeline/tests/fake_unreal/unreal.py`
- changed `pipeline/tests/test_setup.py`
- added `tools/manifest_guard.py`
