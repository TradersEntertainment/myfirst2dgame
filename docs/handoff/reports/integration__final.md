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

---

## 7. Repair after review (the repair engineer, 2026-12-02)

**Sahip için (Türkçe, önce bunu okuyun):**
1. Gözden geçirmenin bulduğu her şey onarıldı. En önemlileri: fotoğraf anahtarları artık ilk virgülden sonrasını
   kaybetmiyor; kayıt oynatmalar ve başlık ekranını atlayan test başlangıçları kayıt dosyanızdaki donanımınızı
   (kıvılcımlar, seviyeler, tılsımlar) artık silmiyor: bir kayıt oynatması dosyanıza hiç dokunmuyor, deneme bölümü de.
2. Anı zindanının artık kendi ışığı var: kapıdan girince 0,6 saniyede güneş, gök ve sokağın resimleri kayboluyor, koyu
   altın bir pus kalıyor; ışığı Lale'nin feneri ve lambalar taşıyor. Sayılar ilk tahmin: PC turunun fotoğrafına göre tek
   bir dosyadan (`region_looks.json`) ayarlanacak.
3. İçerik ekibinin üç isteği de yapıldı (yankının vurduğu gong, yardım şeridinde çakılma ve yankı satırları, nişler ve
   çatlak zeminlerin çizilmesi). Hiçbiri henüz Unreal'da derlenmedi; Linux'taki bütün sınamalar yeşil.

Working copy `/home/user/wt/repair` (base `d4c278f`; the director's `3f14c26` holds the work up to the second restart, his
snapshot `d2109b9` most of the rest).
The review was adversarial and Unreal-side, on engineer C's final state; every finding above a nit is repaired, the nits
too. Nothing here was compiled by Unreal: the mock compile and its self-test are the shell's proof (section 7.4).

### 7.1 The findings

| # | finding | what was done |
|---|---|---|
| 1 | BLOCKER: `-SunturnReplayStills` and `-SunturnMacroHandPose` lost everything after the first comma (`FParse::Value`'s default `bShouldStopOnSeparator = true`) | both pass `false` as the fourth argument, as `ReadTriple` does (`SunturnDirector.cpp`). A new `uht_lint` check **comma-list**: an `FParse::Value` whose value the same block splits on `TEXT(",")` must pass `false`; two self-test cases drop it from each switch and are caught. The brief quotes both values too (`-SunturnReplayStills="..."`, the proved `-ExecCmds="..."` pattern: the engine keeps a quoted value whole) and asks the helper to check the log's lines per still |
| 2 | BLOCKER: the brief replayed the four lab records, the B keys run and the B grip fallback on `probe_feel`, which `FeelReplay::begin` refuses (chapter I's 101 segments against the default strip's 55) | the brief's section 4 table, the keys run and the grip fallback name `-SunturnProbeFile=probe_lab` (as `phase1__final.md` section 6); the comment in `SunturnDirectorDemo.cpp` that still named `probe_feel` names `probe_lab` |
| 3 | MAJOR: the gear erased from `Saved/SunturnProgress.json` (a start that skips the title wrote the file in `LoadFeelLab`'s first block before the gear was read; a replay wrote it before `LoadDemoReplay`) | (a) the director tells the probe a replay was asked for **before** the first `Probe.Load` (`SetReplayRequested`): a replay run neither reads nor writes the progress file, and writes no session record; (b) the gear is read beside the progress, before anything can write (`LoadFeelGearOnce`, called in `LoadFeelLab` right after `LoadFeelProgress`); (c) a progress write before the gear was read keeps the file's own `"gear"` (`st::gear_progress_keep`, Core, tested); (d) every write goes through one gate (`CanWriteFeelProgress`) and is logged in non-shipping builds (`progress written: <path> (<why>; gear written / kept as the file had it)`). Tests: `test_gear.cpp gear_8_4_a_write_without_the_gear_keeps_it` (a new core test: the gear kept as it was, the new text's members winning, five texts left as they are, a later gear write replacing it); a `uht_lint` check **progress-order** (in `ASunturnDirector::BeginPlay` the replay is told before `Probe.Load`; in `FSunturnProbe::LoadFeelLab` the gear is read before `RememberPlayedChapter`) with two self-test cases (the call moved after the load; the gear's read dropped), both caught |
| 4 | MAJOR: `use_enemies.py --check` stopped `Paketle.bat oyna` for a creature not cut yet, which the brief allows | a creature none of whose parts is split is a Turkish `UYARI` line per part and a summary, exit 0; exit 2 stays for a part that was split but is not in the manifest, not under `Gen/Foes`, not on disk, and for a creature split only in part. `test_setup.py`: three tests in place of one (117 in all); `Paketle.bat`'s comment and the brief say so |
| 5 | MAJOR: the memory dungeon drawn under the street's sun, sky, fog, grade and cards | the lab eases her region's own look (an integer step timer, 72 steps = 0.6 s each way at the door, snapped at a start, held in a hit-stop: `FeelLab::region_look`, `region_look_weight`, `region_look_on`; presentation only, no digest moves). The data: `Content/Sunturn/Data/region_looks.json` (new; one place for every dungeon), its "memory" look read with the probe look's own reader and ranges (`stdemo::read_region_looks`; `LabLook` gains `sun`, `sky_luminance`, `cards`). The shell (`DrawFeelLab`) draws it over the street's finished sky, eased (`stdemo::blend_lab_sky`: numbers in a straight line, the sun's direction switched at the half so the rig's twilight floor never lights up mid-way): no sun (its lux and disc 0, set 21 degrees under the horizon), no sky (the atmosphere's luminance factor 0), no moon key, a dark gold haze and sky light, a warmer harder grade, the exposure lower; the street's backdrop cards hidden while she is inside (the frame's new `HiddenStaticAssets`, the scenery's `SetStaticAssetsHidden` through the verified `SetVisibility`, logged); the street's sound beds fade out with the street's look. Her light, the lamps' and the fight's lights carry the scene. No new engine name. Tests: `test_combat_lab.cpp region_look` (16 checks: the file, the reader's refusals and clamps, the look applied and eased, the door's ease over the dungeon record replayed byte for byte). **Left for the PC:** every number of the look (first guesses from the design's words); whether a black sky leaves the sky light any ambience (the haze and Lumen's bounce may be all); the exposure's adaptation to a dark room |
| 6 | MINOR: the saves backed up only in section 8 | section 0 now copies his saves (and their SHA-256) before any start; section 8 puts them back and compares |
| 7 | MINOR: `-unattended` in the setup line against "never `-unattended`" | the proved setup line is kept; the rule now says it is about the game's starts (`-game`), not the setup's `-run=pythonscript` |
| 8 | MINOR: plain `python` in the brief | the engine's `python.exe` (as `Paketle.bat` finds it; `py -3` if missing), full paths, for the guard and the three packaging checks |
| 9 | MINOR: the gear saved at every spark, synchronously, retried every frame after a failure | the shell's copy of the gear follows the lab's every frame (a chapter switch carries it), the save at most every 2 s, at once at a lamp (`Checkpoint`), a forge action, the bell, a charm and a keeper beaten; the chapter's end writes it with the chapters' progress (`SaveFeelProgress`), a quit saves a change still waiting (`FlushFeelSession`), and so does a chapter switch (first thing in `LoadFeelLab`, before a test rig could stop the writes); a failed write waits 5 s, doubling to 60 s |
| 10 | MINOR: a new dynamic material instance at every stand-in tint change | `ApplyTint` reuses the slot's own instance once the tint material's instances are on the component (`CreateDynamicMaterialInstance(Slot)` without a source returns it, as `ApplyPartLook` already does); only the first tint makes them (`PropTintInstances`) |
| 11 | MINOR: the combat test chapter wrote the owner's chapter I progress | `probe_combat_lab.json` says `"test_rig": true` (its generator writes it); the shell reads it at the top of `LoadFeelLab` (after the chapter it leaves has saved a gear change still waiting) and then writes no progress and no gear for the rest of the session (logged once); `combat_lab_tests probe_reads` checks the rig says so and no chapter of the game does |
| 12 | MINOR: two still questions did not match their steps | 7412 asks no help-strip question (none is due there: measured, 0 lines; the look is whole long before it, the dungeon entered at step 3978); 1302's question is about the sliding shell (measured: Lokum sliding at x 25, the beetle he flipped at 22.6), the plate is 3140's (`verify_lokum_plate` as an extra still) |
| 13 | NITS | `CombatShadow`, `CombatBrass`, `FeelCombatBellCycle`, `bFeelCombatMeshesKnown` removed; one `FString` per asset id the view emits, made once (`CombatAssetName`, cleared at each placement); the progress file's `.tmp` is read when the main file is missing (`ReadFeelProgressText`, `LoadFeelProgress`) |
| 14 | the director's: `gate.sh --head` left out the audio catalogue, so `retired-sound` passed silently and its self-test case was missed | `gate.sh` extracts `Sunturn/SourceAssets/audio/audio_manifest.json` with a second `git archive`; `uht_lint` reports a missing or empty catalogue as an ERROR, never a silent pass, and a new self-test case (`audio-catalogue-missing`: the lint against a tree without the catalogue) proves it red. Proved the gate's way too: a copy without the sounds, the catalogue alone kept, its self-test (section 7.4) |

### 7.2 The content pass's three requests (portable, tested)
- **An echo-struck button** (`combat.buttons[].echo: true`): read into `PlayChapter::echo_buttons`, never Lokum's world (his
  shell cannot press it); her echo (Yanki Kesmesi, the combo's finisher) overlapping its box presses it for good; a door or
  bridge names it as any button; `report().echo_struck` gives the shell a sound (a low bell) and a log line. Folded into the
  chapter's hash and the digests only where present: every older probe keeps its hash. Kyoto's gate by ability is
  unchanged (the builder's one line to change). Test `test_play.cpp echo_button` (12 checks: the finisher strikes the gong
  and the door opens and stays open, no echo without the ability, Lokum's shell slid through the box never presses it while
  the same box as his button is pressed, the hash tells the two apart, `"echo"` refused on a plate and when not a flag).
- **The help strip's slam and echo**: `PlayVerb::Slam` and `Echo` (appended), the teach rows' keys `"slam"` and `"echo"`,
  their lines `S + Boşluk (havada)  güneş çakılması · sun slam` and `Sol tık x3  yankı kesmesi · echo cut` (the request's
  `×3` is outside the owner's glyph rule: an `x`), shown only while she owns the ability, learned after two uses. Test
  `help_abilities` (9 checks).
- **Niches and cracked floors drawn**: a niche's breakable as a crate is (`pk_prop_niche`, fitted to its box, flashing,
  gone when broken), a cracked floor's slab while it stands (`pk_prop_cracked_slab`); a breakable may name its own piece
  (`"asset"`, presentation only, never hashed; `BreakableSpawn::asset` in Core), then drawn in its place with the kind's
  stand-in box (`PlayPart::standin`). Stand-in boxes for both (`play_part_box`, `draw_play.py`); the shell lists them among
  its combat meshes. Test `view_niches_and_floors` (8 checks).

### 7.3 What is left or weak (the repair)
- **Nothing of the shell has run in Unreal.** The list switches rest on the engine's documented reader (`Misc/Parse.h`:
  `bShouldStopOnSeparator`) and the mock compile; the brief checks their log lines.
- The memory look's numbers are first guesses. Whether a black sky (the atmosphere's luminance factor 0) leaves the sky
  light any ambience, and how the exposure adapts in a dark room, only the PC round can see (`verify_memory_dungeon`
  asks; one file, `region_looks.json`, takes the answer). The dungeon has no sound bed of its own: the street's fade out
  and nothing comes in (`GAP_PLAN.md`).
- The gong (the echo button) and Lokum's buttons are not drawn by the view; Kyoto's gate is still a door by ability until
  the builder names the gong (`GAP_PLAN.md`).
- The niche and the slab are grey boxes until generated pieces exist (`GAP_PLAN.md`); a data-named piece is fitted to its
  kind's box (its mesh is assumed made at that size, as the crate's is).
- The pause screen's list does not show the abilities she owns (`GAP_PLAN.md`).
- `uht_lint`'s two new checks guard the places of these findings (an `FParse::Value` whose block splits its value on
  commas; two named call orders), not every possible future form of the same mistake.

### 7.4 Checks (2026-12-02; `nice -n 10`, at most 2 jobs, in the background one after another, builds in my scratch folder)
| check | result |
|---|---|
| `make -C native test` (gcc17, gcc20, clang17, clang20, asan, libcxx) | **all 6 configurations passed**: 562 tests each, 0 failed; the 50 core headers compile on their own; `lint_core.py` 96 files, 0 findings |
| `make -C native combat-test` | 149 tests, 0 failed |
| `make -C native/demo test JOBS=2` (gcc17, gcc20, clang17, clang20, asan) | **all configurations passed**; each: core 30 tests / 525 checks, replay 7 / 275, rumble page 14 tests, feel lab 55 / 1010, phase B 25 / 278, body 8 / 135, wear 6 / 86, play 24 / 221 (`echo_button`, `help_abilities`, `view_niches_and_floors` new), combat lab 13 / 125 (`region_look` new, `probe_reads` with the test rig), 0 failures; the level tools 72 tests OK (1 skipped) |
| `bash native/mock_compile.sh` (the whole shell against the stubs from the facts) | 26 files, every mode PASS; `uht_lint` 0 errors, 11 warnings (the base's; none new). After it, three small shell edits (the gear's chapter-end moment, the flush before the rig's check, the hidden cards copied at the door): the self-test's baseline below compiled the whole shell with them, every mode, and its lint (all passed, 0 errors, 11 warnings), and `mock_compile.sh SunturnProbeCombat.cpp SunturnProbeDemo.cpp` again: PASS in every mode, `uht_lint` 0 errors, 11 warnings |
| `bash native/mock_compile.sh --selftest` | **112 / 112 injected errors caught** (the four new shell cases and `audio-catalogue-missing` among them); its baseline (the unmodified sources, the last edits in): all passed |
| item 14, the gate's way: a copy of the tree without `Sunturn/SourceAssets/audio` but its `audio_manifest.json` (Source, Config, the project file, `native`, `tools`, the facts), its `native/mock_compile.sh --selftest` | **111 / 111 caught**: `retired-sound-wired` CAUGHT (the catalogue is read in the extract's shape), `audio-catalogue-missing` CAUGHT, `facts-evidence-slipped-line` skipped as in every extract (no git history: not counted); baseline all passed. And the gate itself on the director's snapshot of this work, `GATE_TMP=<scratch>/gate GATE_JOBS=2 bash tools/ci/gate.sh --head --only mock-selftest` (HEAD `d2109b9`): **green**, 111 / 111, the same three lines |
| `/opt/sunturn/venv/bin/python pipeline/tests/test_setup.py` | 117 tests OK |
| `native/lint_core.py` (Core; `Shell/Demo`) | 96 files, 0 findings; 21 files, 0 findings |
| `st_sim --check-data` (the gate's data check: the new `region_looks.json` among the files) | 48 files checked, 0 with errors |

**No digest changed; nothing was re-pinned.** Every record replays byte for byte to its pinned digest in every
configuration: the four lab records (A `d7c27cca8c3a693b`, B `49e19c47460284cd`, goal `3b3a1a6e86e4e6de`, showpiece
`a497135f402f0e0f`; with her measures and the breath style on and off too), the first combat record (`c43c834bfb2b6dff`),
the six combat lab records (foes `12b9f61ab39320b8`, keeper `edfb2726b63c6292`, Lokum `3843236d0bfed623`, forge
`ec66d89d7fe848a7`, death `53ecae4ea9175513`, dungeon `28f46c662a41fde6`) and chapters I - III (`6b356f0139d8d0dc`,
`3e63f0578093cfd9`, `9f9510c9dfcfcf56`). The echo buttons fold into a chapter's hash and digests only where a chapter has
one (none does yet), the region look is presentation, the breakable's `"asset"` is never hashed, and `"test_rig"` is read
by the shell only.

### 7.5 Files changed or added (against the base `d4c278f`; the director's `3f14c26` and `d2109b9` hold most of it; I ran no git command that changes anything)
- added `Sunturn/Content/Sunturn/Data/region_looks.json`
- changed `Sunturn/Content/Sunturn/Data/probe_combat_lab.json`
- changed `Sunturn/Paketle.bat`
- changed `Sunturn/Source/Sunturn/Core/st_combat.cpp`
- changed `Sunturn/Source/Sunturn/Core/st_foes.h`
- changed `Sunturn/Source/Sunturn/Core/st_gear.cpp`
- changed `Sunturn/Source/Sunturn/Core/st_gear.h`
- changed `Sunturn/Source/Sunturn/Shell/Demo/st_feel_lab.cpp`
- changed `Sunturn/Source/Sunturn/Shell/Demo/st_feel_lab.h`
- changed `Sunturn/Source/Sunturn/Shell/Demo/st_play.cpp`
- changed `Sunturn/Source/Sunturn/Shell/Demo/st_play.h`
- changed `Sunturn/Source/Sunturn/Shell/Demo/st_play_view.cpp`
- changed `Sunturn/Source/Sunturn/Shell/Demo/st_play_view.h`
- changed `Sunturn/Source/Sunturn/Shell/SunturnDirector.cpp`
- changed `Sunturn/Source/Sunturn/Shell/SunturnDirectorDemo.cpp`
- changed `Sunturn/Source/Sunturn/Shell/SunturnFrame.h`
- changed `Sunturn/Source/Sunturn/Shell/SunturnProbe.h`
- changed `Sunturn/Source/Sunturn/Shell/SunturnProbeCombat.cpp`
- changed `Sunturn/Source/Sunturn/Shell/SunturnProbeDemo.cpp`
- changed `Sunturn/Source/Sunturn/Shell/SunturnScenery.cpp`
- changed `Sunturn/Source/Sunturn/Shell/SunturnScenery.h`
- changed `Sunturn/SourceAssets/meshes/tripo_enemies/_tools/use_enemies.py`
- changed `docs/handoff/briefs/rework_pc_round1.md`
- changed `docs/handoff/reports/integration__PROGRESS.md`
- changed `docs/handoff/reports/integration__final.md`
- changed `docs/quality/GAP_PLAN.md`
- changed `native/demo/draw_play.py`
- changed `native/demo/make_probe_combat_lab.py`
- changed `native/demo/test_combat_lab.cpp`
- changed `native/demo/test_play.cpp`
- changed `native/tests/test_gear.cpp`
- changed `native/ue_stubs/selftest.sh`
- changed `native/ue_stubs/uht_lint.py`
- changed `pipeline/tests/test_setup.py`
- changed `tools/ci/gate.sh`

### 7.6 After content stage 2b's merge (the director's follow-up, 2026-12-02)

**Sahip için (Türkçe):**
1. Bölüm I'in yeni kaydında üç fotoğrafın anları yeniden bulundu: sokaktaki geniş zıplama aynı an (sokak aynı koşu), zindan
   fotoğrafı artık dedenin atölyesinde Anı Muhafızı ile dövüşü, bekçi fotoğrafı 05:17 Gölge Bekçisi ile düelloyu gösteriyor.
2. İçerik ekibinin yeni isteklerinden ikisi yapıldı: sallanan platformların (Kyoto'nun çanı, Prag'ın sarkacı) çubuğu
   çiziliyor; yardım şeridinde ağır çekim ve mühür satırları var. İkisi bırakıldı, çünkü dövüşün kuralını ve kayıtları
   değiştirir: ağır çekimin platformları yavaşlatması ve sıcak hava sütununun altında yakan bir ızgara.
3. Ayrıca bir hata düzeltildi: sallanan bir lambanın ışığı camının ters tarafında çiziliyordu.

The merged state: `8c82e3f` (my repair `07050c3` with content stage 2b `39a5104`: chapters IV and V, the dungeons of
I - III rebuilt, every chapter record made again). What I changed on it is below; the content pass's records are theirs
(I `f0aec0be1b0e640f`, II `42db39833827db33`, III `ac0a40b76fa32f3c`, IV `f5e97f5a8a5e494f`, V `31fdb1f35b0c368f`) and
nothing of mine moved any digest.

**1. Chapter I's stills, found again on the new record** (the lab's loop replaying `Content/Sunturn/Data/chapter1_replay.txt`
on `probe_feel`, as engineer C found them: a scratch tool wrote her place, the region and its look, the camera's 16:9
frame, the fights' bars, the foes in the frame and the help lines for every one of the record's 14 924 steps; each
candidate drawn as a draft with `native/demo/draw_play.py`'s frame drawer and looked at). The new record is the old run in
the street up to the dungeon's door (the two records' inputs, expanded step by step, are the same for the first 4005
steps; she enters the dungeon at 3978), then the new dungeon (3978 - 10403: the guardian's fight 6916 - 10166), the
street to the arena, keeper I's fight (11719 - 14192) and the summit lamp (14924).

| still | step | what the new record shows there | second choices |
|---|---|---|---|
| `verify_wide_camera_jump` | 812 (kept) | the apex of a full jump, her feet 2.4 m over the street at x 28.5; the beetle ahead at x 31.2 and the balcony storey (6 m) in the frame; Lokum behind her; her 15.4 % of the frame's height at the lab's 19 m; three help lines | 628 (the same kind of apex, the beetle at 31.6) |
| `verify_memory_dungeon` | 7412 (now the guardian) | Dedenin Atölyesi's loft (10.4 m up): she at her jump's apex over the Memory Guardian (health 0.90), both in the arena's 21 m frame, the gates up, the bars at the bottom, the loft's lamp lit at the left edge; the look whole since step 4050; no help line | 8300 (the guardian's leap, her sun crescent in the air); 6360 (she rides the great movement's wheel beside the high shelf) |
| `verify_boss_duel_rework` | 12896 (kept) | keeper I's fight: she strikes in the air at x 163.7, the keeper at 161.7 flashing, health 0.57 and poise 0.72; her flames 4 of 5; Lokum at the arena's west end; the gates up; one help line (F) | 12988 (beside it on the ground); 14090 (its smoke orbs over it, its health spent) |

The brief (`rework_pc_round1.md`: its header and sections 3, 4, 5 and 6) says so, with each still's expected answers
in brackets; chapter I's row in section 4 now names `f0aec0be1b0e640f` and 124 s. The combat lab's stills (1300, 120,
1302, 3140) are on records the merge did not touch. The second choices of the old dungeon (5310, 5250: its turning
gears) and the old orbs (13972) are gone with the old record.

**2. The curly apostrophe of `probe_combat_lab.json`:** "The Clockmaker’s House" is "The Clockmaker's House" in
`native/demo/make_probe_combat_lab.py`, and the file was written again by it (`make -C native/demo probe_combat_lab`: that
one line differs). A seam's title is not in the strip's hash, so the probe's hash and the six combat lab records stand.

**3. The content pass's requests of stage 2b** (`content__PROGRESS.md`, "Requests to the integration (stage 2b)"):

| # | request | done or left |
|---|---|---|
| 1 | the slow parry reaching moving platforms (IV's hour gate answering it) | **left**: it changes the fight's rule (what 05:17 Ağır Çekim slows) and with it every record whose slow meets a moving platform; it wants the design's word on what the slow reaches first, then the gate in the data and the bot (`GAP_PLAN.md`) |
| 2 | an arc platform's rod drawn | **done**: the view hangs each swinging platform (III's bell, IV's pendulum) on a rod from its pivot to the platform's middle, turned with the swing (`pk_prop_pendulum_rod`, part id 1000 + its row; a grey stand-in box 1 m long until its piece exists; the shell lists it among its combat meshes; `draw_play.py` draws it). Test `test_play.cpp view_rod`; drawn on IV's record at its pendulum and looked at |
| 3 | teach verbs for the slow parry and the seal | **done**: `PlayVerb::Slow` and `Seal` (teach keys `"slow"`, `"seal"`), their lines `Sol tık (son anda)  ağır çekim · slow parry` and `Mühür  bekçilerin kapısını açar · opens the keepers' gate`, shown only while she owns the ability; the slow learned after two slows, the seal once its gate let her in (the fight behind the arena that requires it began). The teach rows' error names every key now. Test `help_slow_and_seal` |
| 4 | a hazard under a warm column | **left**: the loop has hazards (`combat.hazards`), so it is the content pass's data and bot (II's record made again); a help line for a danger would be a new kind of line (the director's call; `GAP_PLAN.md`) |
| 5 | the curly apostrophe of `probe_combat_lab.json` | **done** (2 above) |

**Found on the way:** a swinging pogo bulb's light was drawn on the wrong side of its glass (the view turned the glass with
`q_roll` toward +sin and put the glow at -sin: up to 0.55 m apart on chapter I's work lamps); the glow now follows the
glass. Test `test_combat_lab.cpp bulb_glow` (chapter I's record replayed to its swinging work lamps; it fails with the old
sign: 0.5486 m).

**Checks on the merged state** (2026-12-02; `nice -n 10`, at most 2 jobs, one after another in the background):

| check | result |
|---|---|
| `make -C native test` (gcc17, gcc20, clang17, clang20, asan, libcxx) | **all 6 configurations passed**: 562 tests each, 0 failed; the 50 core headers compile on their own; `lint_core.py` 96 files, 0 findings |
| `make -C native combat-test` | 149 tests, 0 failed |
| `make -C native/demo test JOBS=2` (gcc17, gcc20, clang17, clang20, asan) | **all configurations passed**; each: core 30 / 525, replay 7 / 275, feel lab 55 / 1010, phase B 25 / 278, body 8 / 135, wear 6 / 86, play 26 / 226 (`view_rod`, `help_slow_and_seal` new), combat lab 14 / 128 (`bulb_glow` new), 0 failures; the level tools 102 tests OK (1 skipped). **Every record at its digest:** the four lab records (`d7c27cca8c3a693b`, `49e19c47460284cd`, `3b3a1a6e86e4e6de`, `a497135f402f0e0f`), the first combat record (`c43c834bfb2b6dff`), the six combat lab records (unchanged: `12b9f61ab39320b8`, `edfb2726b63c6292`, `3843236d0bfed623`, `ec66d89d7fe848a7`, `53ecae4ea9175513`, `28f46c662a41fde6`) and chapters I - V (`f0aec0be1b0e640f`, `42db39833827db33`, `ac0a40b76fa32f3c`, `f5e97f5a8a5e494f`, `31fdb1f35b0c368f`) in every configuration; nothing re-pinned |
| `bash native/mock_compile.sh` | 26 files, every mode PASS; `uht_lint` 0 errors, 11 warnings (the base's) |
| `bash native/mock_compile.sh --selftest` | **112 / 112 caught**; baseline all passed |
| the gate's mock self-test my way (a copy of the working tree without `Sunturn/SourceAssets/audio` but its `audio_manifest.json`) | **111 / 111 caught** (`retired-sound-wired` and `audio-catalogue-missing` CAUGHT; the facts-evidence case skipped without history); baseline all passed |
| `/opt/sunturn/venv/bin/python pipeline/tests/test_setup.py` | 117 tests OK |
| `native/lint_core.py` (Core; `Shell/Demo`) | 96 files, 0 findings; 21 files, 0 findings |
| `st_sim --check-data` | 48 files checked, 0 with errors |

**Files changed in this follow-up** (against `8c82e3f`):
- changed `Sunturn/Content/Sunturn/Data/probe_combat_lab.json`
- changed `Sunturn/Source/Sunturn/Shell/Demo/st_play.cpp`
- changed `Sunturn/Source/Sunturn/Shell/Demo/st_play.h`
- changed `Sunturn/Source/Sunturn/Shell/Demo/st_play_view.cpp`
- changed `Sunturn/Source/Sunturn/Shell/SunturnProbeCombat.cpp`
- changed `docs/handoff/briefs/rework_pc_round1.md`
- changed `docs/handoff/reports/integration__PROGRESS.md`
- changed `docs/handoff/reports/integration__final.md`
- changed `docs/quality/GAP_PLAN.md`
- changed `native/demo/draw_play.py`
- changed `native/demo/make_probe_combat_lab.py`
- changed `native/demo/test_combat_lab.cpp`
- changed `native/demo/test_play.cpp`

(`docs/design/env/rework_generation_plan.json` and `.md`, written into this working copy at 02:48 UTC by the art producer
and taken into the director's snapshot `3c1726e`, are not mine: I neither wrote nor touched them.)
