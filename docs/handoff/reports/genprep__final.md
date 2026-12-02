# Generation round A, the Linux side: what round A needs before its pieces can be imported and seen

The pipeline engineer for the creative director, 2026-12-02. Working copy `/home/user/wt/genprep` (base `815317f`: the
rework's integration, chapters I - V, the art producer's plan). Nothing was generated and no outside service was
called; no state-changing git command was run. The plan: `docs/design/env/rework_generation_plan.md` / `.json`.

**Sahip için (Türkçe):**
A turu, Bölüm I'in sokağındaki (balkonlar, kemerli geçit, Lokum'un kapısının açıldığı ev, liman duvarı, saat kulesinin salonu ve tırmanışı) ve Dedenin Atölyesi'ndeki (duvar, kirişler, döşeme, saat makineleri, tezgâhlar, raflar, boy saatleri, çay masası) gri kutuları Tripo parçalarıyla değiştirecek; sandık, asılı lamba, Lokum'un levhası, kapı kanadı, dişli platform, yer lambası, arena kapısı ve gizli niş beş bölümün hepsinde birden yenilenecek.
Parçalar gelene kadar hiçbir şey değişmez: bugünkü gri kutular yerinde kalır, oyunun kayıtları aynı kalır; parçalar gelince PC bölümü onlarla yeniden kurar ve kayıt yine aynı sonucu verir.
Başlatmak için PC'deki yardımcının penceresine kendi elinizle şunu yazın: «Rework A turu için en fazla 25 Tripo çağrısına onay veriyorum.» (en fazla 25 çağrı, API ile en fazla 500 kredi; ilk üç parçadan sonra yardımcı durup size gösterir).

## 1. What was built

### 1.1 The editor setup: two new cooked sets (`Sunturn/Content/Python/sunturn_setup/`)
- `config.py`: `env` → `/Game/Sunturn/Gen/Env`, `mem` → `/Game/Sunturn/Gen/Mem` in `SET_ROOTS` (under the cooked `Gen`,
  outside `Gen/Meshes` and `Gen/Exp`: the package carries them); `INGEST_DATA_TEXTURES` (the ingest's picture names
  `<id>_<slot>_normal` / `_orm` are data).
- `importer.py` / `cards.py`: env and mem take the rework's after-import reading (one line per piece: its textures and
  slots), and props, env and mem now also log and clear the sRGB of their normal and ORM pictures (`<set> textures <id>:
  ...`), as the kit's and the foes' do. Nothing else of the setup changed; its safety rules hold (never drop or move an
  entry, never replace a card's 2K material, `_` folders skipped).
- The props keep their ids and their set: a generated `pk_prop_crate.glb` written over the code-built one is imported
  again into its own folder `Gen/Props/pk_prop_crate/` (`cleared ...`, then `(changed)`), every other entry untouched.
- `docs/SETUP_SCRIPT.md` item 8.

### 1.2 cozykit: the profile, the cut step, the explicit stand-in replacement (`pipeline/cozykit/`)
- **Profile `gen`** (`profiles/gen.json`): the kit's profile does not fit these pieces (15 000 triangles, two slots, no
  emissive); `gen` is lit like the kit (the generator's base colour, normal and ORM, 2048 px), up to four slots, an
  `emit_*` slot only where a piece glows, budgets = the plan's face limits, **every file under 8 MB** (the in-git rule
  of every generation round; measured on a real round-1 facade: 84 500 triangles with its three 2K pictures = 4.1 MB).
  The plan's fits name `cinematic` (its hard cap is 16 MB) and `fx` for the pogo bulb (which has no `prop_small` and
  refuses normal and ORM maps: that fit could not run); the intents use `gen`.
- **The cut step** (`cut.py`, called by `ingest.py`): `trim` (a piece cut to a box with clean planar ends for tiling),
  `slices` (pieces of their own cut from a fitted piece with clean ends: a vault band, a pilaster, a wall strip, one
  shelf, a crop), `slot_boxes` (faces in a box take a slot: the bulb's glass into `emit_bulb`, its pictures shared),
  `repeat` (a band repeated under itself: the bulb's chain made long enough, `slot_at_m`, to hang its glass 1.2 m under
  its ring where the view draws its light), `origin: top` (the gear walked on its top, the bulb hung from its ring),
  `socket_at_slot` (the light at the glass), `expect` (the view's box for a piece that keeps a drawn id: a fit off by
  more than its tolerance is refused, nothing written; it catches a door turned the wrong way).
- **A code-built stand-in is replaced only explicitly:** over a sidecar with `"standin": true` the intent must say
  `"replaces_standin": true`, else nothing is written; the new sidecar has no `standin` and records what it replaced in
  `"replaces"` (kept when fitted again); the ingest merges the `pk_` entry into `Content/Sunturn/Data/assets.json` (the
  catalogue entry becomes the generated one); `python -m cozykit.fxprops` never writes over a generated piece (`kept
  <id> ...`).
- `lineup.py`: the pilot gate's picture (pieces side by side at the game camera, 19 m, panned along the row, daylight
  and dusk). `studio.py`: a piece hung from its origin is set on the floor for its preview (it was drawn under it).
- **Round A's intents:** `Sunturn/SourceAssets/meshes/tripo_rework/_cfg/roundA/<id>.json`, 21 (from the plan's fits,
  sizes and face limits; the view's boxes for the props; 7 slices). `.gitignore`: `tripo_rework/_raw/`.
- `tools/gen_round_check.py`: the plan's checks 1 and 2 on the PC before the import (a round id already elsewhere or
  placed elsewhere by the manifest stops the round; the chapters' scenery listed with its maker).
- `docs/COZYKIT.md` 4.1.

### 1.3 Chapter I places the pieces (`tools/levels/`)
- `genpieces.py` and `chapters/1.json` "pieces" (28 rules: the bare table's words → the piece and how it fits the
  stand-in's box: `span`, `tile`, `fill`, `row`, `disc`, `edge`; mirrored copies; the water's slab kept). **My choice:
  the builder emits a piece's id only when its sidecar is on disk** (ingested and fitted, not a stand-in); until then the
  stand-in stays exactly as it is, so `build.py --check`, the lab's suite, the data validator, the setup's manifest and
  every record are unchanged by this work today (chapter I's file is byte for byte what it was). Once the PC has
  ingested the pieces it runs `build.py 1`; collision, strike points, foes and reach do not change (statics only);
  `--bare` shrinks to what is still missing (8 kinds) and `--pieces` lists what was placed. Not a mapping in place of
  the stand-in id: a missing asset in the engine is a 1 m placeholder box, not the stand-in's shape, and a generated id
  in the file before its piece exists would show that box on the PC.
- `geom.py` (`standin_box` and the new `standin_disc` consult the pieces; `static` writes `pitch`), `modules.py`
  (`Ctx`), `modules_b.py` (discs), `build.py` (`--pieces`, `--meshes`), `draft.py` (a placed piece drawn as its fitted
  box). `tests/test_build.py`: its "never a new asset id" allows the pieces the description names (it would have failed
  the day the pieces were pushed).
- **Chapter I's record is not re-pinned:** the statics are presentation; the record replays to its digest with every
  piece placed (section 3).

### 1.4 The PC brief
`docs/handoff/briefs/rework_gen_roundA_pc.md`.

## 2. Findings that change what the PC does
- The plan's weight plate note ("origin at its top middle as the view expects") is not what the view does: it lays the
  plate's top 8 cm over the floor from an origin at its foot (`st_play_view.cpp`); the intent keeps the ground origin.
- The plate door is drawn edge-on (0.31 m across the screen, 1.24 m deep): its yaw is its face's plus 90; the `expect`
  check refuses it otherwise.
- The chapters' own scenery (the walkway, cliffs, stairs, parapets, trees...) lives only on the PC (`kit_scenery`,
  `kit_organic`, `kit_world`, imported by `.render-scratch` scripts): a round id that already exists there or in the PC's
  manifest would be kept by the setup and the generated piece would never show. `gen_round_check.py` catches it before
  any call; its table answers the plan's check 1 (is round Z needed).
- `pipeline/tests/test_cozykit.py` was already red at the base (4: the profile list and the self-test's probe assume
  two profiles, the catalogue fragment is stale; listed in `GAP_PLAN.md`); nothing new fails there.

## 3. The checks
In this working copy, 2026-12-02, `nice -n 10`, two jobs at most; the last run after the last change.

| check | result |
|---|---|
| `pipeline/tests/test_cozykit_gen.py` (new) | 9 OK: the profile; a wall trimmed and sliced (planar ends; each slice its own validated piece); a hanging lamp (the glass in `emit_bulb`, the chain band repeated until the glass hangs where asked, origin at the ring, the light socket at the glass); the stand-in replaced only explicitly (refused without `replaces_standin`; with it the sidecar's `replaces`, the generated catalogue entry, `fxprops` keeping it); the 21 intents against the plan (ids, sets, face limits, measures) and through the ingest's own checks; a `pk_` piece without its set refused; `gen_round_check.py` clean (exit 0) and with collisions (exit 2) |
| `pipeline/tests/test_setup.py` | 120 OK (117 at the base, 3 new: round A's sets into `Gen/Env`, `Gen/Mem`, `Gen/Props`; a code-built prop's generated replacement imported again into its own folder; the manifest guard exit 0 after it) |
| `test_fxprops.py`, `test_parts.py`, `test_cozykit_kf1.py`, `test_cozykit_staff.py` | 7, 16, 8, 7 OK (as at the base) |
| `pipeline/tests/test_cozykit.py` | 23 run: 2 failures and 2 errors, the same four as on an untouched copy of the base (`git archive HEAD`); its ingest tests (with the Node decoder) pass |
| `tools/levels/tests` | 110 OK (with `test_genpieces.py`, 8 new) |
| `tools/levels/build.py <n> --check`, n = 1 - 5 | each `probe_*.json is what chapters/<n>.json builds`; `1 --check --bare` the same, its bare table unchanged (35 rows: no piece is on disk here) |
| `pipeline/validate_data.py` | `RESULT: ok` (schemas: 13 files, 0 problems; native: 0 errors) |
| `python -m cozykit.validate ../Sunturn/SourceAssets/meshes --quiet` | 176 files, 0 failed (no mesh was changed) |
| `tools/gen_round_check.py --round A` | exit 0: 28 ids (env 8, mem 12, props 8), none anywhere else; the 33 scenery ids the chapters place are in no folder here (they live on the PC: check 1 is the PC's) |
| `make -C native/demo test JOBS=2` | `demo: all configurations passed (gcc17 gcc20 clang17 clang20 asan)`; every record at its digest: lab A/B/goal/showpiece d7c27cca8c3a693b, 49e19c47460284cd, 3b3a1a6e86e4e6de, a497135f402f0e0f; combat lab foes 12b9f61ab39320b8, keeper edfb2726b63c6292, lokum 3843236d0bfed623, forge ec66d89d7fe848a7, death 53ecae4ea9175513, dungeon 28f46c662a41fde6; first combat c43c834bfb2b6dff; chapters I f0aec0be1b0e640f, II 42db39833827db33, III ac0a40b76fa32f3c, IV f5e97f5a8a5e494f, V 31fdb1f35b0c368f |
| **after the push, simulated** | a scratch copy of the tree with a fitted sidecar and file for each of the 28 ids: `build.py 1` places 246 statics of 20 round A ids where 51 stand-ins stood (47 boxes, 4 discs; 131 statics become 326; 3 carry `pitch`: the gear's teeth on edge); nothing else in the file changes; `--check` passes; the levels suite passes on it; the lab's `feel_tool replay` of chapter I's record on that data: `end digest f0aec0be1b0e640f expected f0aec0be1b0e640f OK`, the record written again identical byte for byte. **No re-pin.** |

The stills' steps were read from chapter I's record's own body trace on Linux (where she is at 812, 1830, 3140, 4000,
4600, 7412, 10200 and 12896: the brief's section 8).

At the end: `make -C native/demo clean`, `make -C native clean` (the data validator had built `st_validate_data`),
the `__pycache__` folders and the two `/tmp/tst_kf1_*` folders of these runs removed, the scratch folder deleted.

## 4. What is left
1. **The round itself, on the PC** (the brief): the owner's own typed sentence, 21 calls one at a time, the pilot gate
   after three, the fitting, the import of `props,env,mem` with the guard, `build.py 1`, the guards, the build, chapter
   I's record and its eight stills. Nothing was generated here.
2. **The PC tunes what only the pieces can tell:** each intent's `yaw` (all start at 0), the slice and slot boxes
   (first guesses in fractions of the bounds), the bulb's chain band; then the director moves a piece wrong in place
   in `chapters/1.json` from the stills.
3. **Round Z or not:** the PC's check 1 says how the chapters' own scenery (the walkway, cliffs, stairs, dressing) was
   made; if by code, the director proposes round Z with its own sentence.
4. **Chapter I's last stand-ins after round A** (`--bare`: 8 kinds): the house fronts, the roof run's houses and the
   clock tower's shaft and belfry are round 1's generated facades and tower (the plan's section 9: in git under
   `pipeline/_explore/street_kit/round1/`, ingested as `pk_ege_house_*` and `pk_ege_clock_tower`, no call; not part of
   this assignment: seven intents like round A's, an ingest here or on the PC, rules in `chapters/1.json`, and the
   brief's import counts grow by them); the stair and the landing (the kit); the workshop's door
   (`sat_workshop_door`); the water (a surface).
5. **Chapters II - V:** the plan's `serves` also puts round A's memory pieces in the other four dungeons (the
   clockwork wall, its strip and panel, the beams, the floor and its thin slice for the one-way galleries of II - III,
   the clock movement) and the gear in IV's clock hall; their `pieces` rules are written with rounds B - E (the
   machinery is the same: `chapters/<n>.json` "pieces"). The props change in every chapter at once (the view draws
   them by id).
6. **Shell and engine questions** (in `GAP_PLAN.md`, the new section): a water surface for the inlet; a rust-tinted
   slice for the sea wall's teeth; whether mirrored instances draw right side out; arches fitted by their opening;
   something for the street's bulbs to hang from.
7. Keeper I's bell (the plan's section 13, "with round A": the kit's `pk_bell` hung from `pk_keeper1_arm_l`'s hand,
   by a socket at split time or by the view) was not part of this assignment and was not touched.
8. `pipeline/tests/test_cozykit.py`'s four failures from the base (`GAP_PLAN.md`).
9. A `HANDOFF.md` entry (the director's).
10. `pipeline/tests/test_cozykit_kf1.py` never removes its `tempfile.mkdtemp(prefix='tst_kf1_')` folder (nine older
    ones sit in `/tmp`); a one-line `tearDownClass` fixes it.

## 5. Files
Changed (19):
- `.gitignore`
- `Sunturn/Content/Python/sunturn_setup/cards.py`, `config.py`, `importer.py`, `manifest.py`
- `docs/COZYKIT.md`, `docs/SETUP_SCRIPT.md`, `docs/quality/GAP_PLAN.md`
- `pipeline/cozykit/fxprops.py`, `pipeline/cozykit/ingest.py`, `pipeline/cozykit/studio.py`
- `pipeline/tests/test_setup.py`
- `tools/levels/build.py`, `tools/levels/chapters/1.json`, `tools/levels/draft.py`, `tools/levels/geom.py`,
  `tools/levels/modules.py`, `tools/levels/modules_b.py`, `tools/levels/tests/test_build.py`

New (30):
- `Sunturn/SourceAssets/meshes/tripo_rework/_cfg/roundA/` (21): `pk_ege_arcade.json`, `pk_ege_balcony.json`,
  `pk_ege_gateway.json`, `pk_ege_quay_wall.json`, `pk_ege_tower_bay.json`, `pk_mem_beams.json`,
  `pk_mem_clock_movement.json`, `pk_mem_clockwork_wall.json`, `pk_mem_ege_clock_shelf.json`,
  `pk_mem_ege_longcase.json`, `pk_mem_ege_tea_table.json`, `pk_mem_ege_workbench.json`, `pk_mem_floor.json`,
  `pk_prop_arena_gate.json`, `pk_prop_crate.json`, `pk_prop_gear_platform.json`, `pk_prop_ground_lamp.json`,
  `pk_prop_niche.json`, `pk_prop_plate_door.json`, `pk_prop_pogo_bulb.json`, `pk_prop_weight_plate.json`
- `docs/handoff/briefs/rework_gen_roundA_pc.md`, `docs/handoff/reports/genprep__final.md`
- `pipeline/cozykit/cut.py`, `pipeline/cozykit/lineup.py`, `pipeline/cozykit/profiles/gen.json`
- `pipeline/tests/test_cozykit_gen.py`
- `tools/gen_round_check.py`
- `tools/levels/genpieces.py`, `tools/levels/tests/test_genpieces.py`

Not changed: every data file the game reads (`probe_feel.json` and the other chapters' files byte for byte), every
record and digest, the shell's C++, the catalogue `assets.json`, the plan.
