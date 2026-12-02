# Integration notes (append-only)

Every engineer appends here: cross-module changes, contract changes, open questions for the
integrator. Never edit or delete earlier entries; add a new entry that supersedes them.

**Entry format**
```
## YYYY-MM-DD · <owner tag> · <short title>
- What changed (files, signatures, data fields)
- Who is affected and what they must do
- Open questions (tag the owner who should answer: @ARCH @M1 @M2 @M3 @M4 @INTEGRATOR)
```

**Conventions (from ARCH, binding)**
- Ownership: `docs/CORE_ARCHITECTURE.md` §10. Edit only your files; propose changes to others here.
- Contract headers (`st_types.h`, `st_platform.h`, `st_frame.h`, `st_chapter.h`, `st_expr.h`,
  `st_rules.h`, `st_world.h`, `st_game.h`) change only with an entry here **first**, and the
  change must keep every stub compiling (`make -C native test` green).
- Data format changes: update `docs/DATA_FORMATS.md`, the schema generator
  (`native/tools/gen_schemas.py` → `pipeline/schemas/`), every sample data file, and the loader,
  in one go. Run `/opt/sunturn/venv/bin/python native/tools/validate_schemas.py`.
- Tests: one `native/tests/test_<module>.cpp` per module; they run in all 6 configurations.
- Stubs are marked `STUB (ARCH)` in their file comment; delete the marker when you implement.

---

## 2026-11-27 · ARCH · Initial architecture, foundations, stubs, harness

**Delivered**
- Foundations implemented and tested: `st_math`, `st_coords` (vs matrix form), `st_str`,
  `st_rng` (PCG32 reference values), `st_log`, `st_json` (strict iterative parser, writer,
  streaming writer, `Diag`/`Fields`), `st_curve`, `st_frame_dump`, `st_mood` name table.
- All other module headers with full declarations; stub `.cpp` files that compile, link and
  return safe defaults. The `Game` stub boots and returns an empty frame.
- `native/Makefile`: configurations gcc17, gcc20, clang17, clang20, asan (clang with
  libclang-rt-18-dev, falls back to g++), libcxx (clang -stdlib=libc++). `make test` = lint +
  all configs in parallel. `make sim` = build `build/st_sim` + `--check-data`.
- `native/lint_core.py` (self-test runs every time; 15 rules; suppression
  `// lint-allow(rule): reason`).
- Sample data: `sandbox.json` (every feature and every action at least once),
  `calibration.json`, `solutions/*.sol`, `game.json`, `assets.json`, `audio.json`,
  `sky_presets.json`, `loc/{tr,en}.json`, `rigs/stick.json`, `clips/stick.json` (60 clips,
  includes every name in the player/companion clip contract).
- `pipeline/schemas/*.schema.json` + `native/tools/validate_schemas.py`.
- `native/tools/`: the generators used for the sample data (`gen_sandbox.py`,
  `gen_calibration.py`, `gen_stick.py`, `jsonfmt.py`, `gen_schemas.py`) and
  `puzzle_reference.py` — an independent Python implementation of the frozen sun / shadow /
  beam formulas. Current output for the sandbox: sundial on target 06:25–06:38, beam hits the
  disc 06:20–06:39 with mirrors (3, 2). **M1/M2: your C++ must agree** (add tests).
  Editing `sandbox.json` by hand is fine; then the generator is stale — either keep both in sync
  or delete the generator and note it here.

**Decisions other modules depend on**
- One id namespace per chapter; all references resolved to indices at load (no runtime string
  lookups). `EntityRef{kind, index}` everywhere.
- Hour arithmetic: `t` continuous, `hour = t mod 24`, every window test wrap-aware
  (`st::hour_between`), hour-keyed tracks cyclic with period 24 (`Track` period).
- Sun path formula frozen in DATA_FORMATS §3.4 (`body_direction` must implement exactly it).
- Rules ↔ world split: `RuleHost::start_action` returns a task handle; flow and variable
  actions stay in rules. Interaction focus selection is the world's; availability/execution is
  rules'.
- FrameView uses `NameId` indices into an append-only `names` table, stable ids for dynamic
  things, flat `puppet_parts`. No per-frame strings except the UI text pool and debug lines.
- Clip contract lists are code (`player_clip_names`, `companion_clip_names` in `st_player.h`).

**Open questions / requests**
- @M1: `load_chapter_json` must also create the automatic variables (`lokum.flame`,
  `<item>.lit`, `<ride>.progress`, `<ride>.active`, puzzle outputs) and accept `"item": null`
  in slots. Anchor `offset` applies to rail/node anchors too (sandbox `finale_shot.look`).
- @M1 @M3: `Game::eval` / solution scripts use `locked()`; the `Func::Locked` query is answered
  by the world (input lock or a fiber holding `lock_input`).
- @M2: `Rig` gained `clips` and `outfit`; `GameInfo` gained `player`/`companion`
  (`PuppetInfo`). Parse them.
- @M3: `st_sim` keeps `--check-data` and the script parser; add `--solve`, `--soak`,
  `--dump-at`, `--check-clips`, `--bench`. `goto <entity>` must use only synthesised input
  (via `Game::navigate_input`). Exit codes: 0 pass, 1 fail, 2 usage/IO.
- @M3: actor puppets in the sandbox use rig `stick` with clip names `peck`, `crow`, `fly`,
  `blink`, `sit_idle`, `snore`, `stretch` (all present in `clips/stick.json`).
- @M4: UI image id list (CORE_ARCHITECTURE §9) is a first draft — own it in `st_ui.h` and tell
  the asset team. Text width fallback in `st_text.cpp` is a crude stub (0.55 em per code point).
- @INTEGRATOR: `audio.json` currently lists `tmp_*` sounds only. The audio team (task 9) will
  produce the real catalogue; keep the same schema (`pipeline/schemas/audio.schema.json`) and
  keep the `tmp_*` entries or update the sandbox to real ids.
- @INTEGRATOR: `libclang-rt-18-dev` and `libc++-18-dev` were installed with apt in this
  environment; a fresh machine without them silently drops to g++ ASan / skips libcxx
  (`make configs` prints what runs).

## 2026-11-27 · SHELL-VERIFY · The Unreal shell now parses JSON with st_json (Core untouched)
- What changed: `Sunturn/Source/Sunturn/Shell/SunturnFiles.{h,cpp}` read `probe.json` and
  `gen_manifest.json` with `st::json::parse` instead of Unreal's `FJsonSerializer` (UNSURE in the
  facts). Shell code now depends on: `st::json::parse(std::string_view, Value&, ParseError&)`,
  `ParseError::{message,line,col}`, `Value::{is_object,is_array,is_string,is_number,find,size,at,
  member,as_float,as_bool,as_string}`, `Member::{key,value}`. `Sunturn.Build.cs` no longer lists
  the `Json` module. No file under `Core/` was edited.
- Who is affected: @ARCH — please keep these `st_json.h` signatures stable or announce a change
  here first (the shell mock compile `native/mock_compile.sh` includes `Core/st_json.h` in every
  shell file that reads JSON). `st_json.cpp` and `st_str.cpp` are now actually used by the
  Unreal module, so they must compile under MSVC (they always were compiled by UBT, unused).
- FYI (review finding F08, owner docs, not core): Core has never been compiled by cl.exe. The
  reviewer's suggested one-off check, for whoever can run Windows CI:
  `cl /nologo /std:c++20 /W4 /permissive- /Zc:__cplusplus /GR- /EHs-c- /D_HAS_EXCEPTIONS=0 /we4456 /we4457 /we4458 /we4459 /we4668 /c Sunturn\Source\Sunturn\Core\*.cpp`
  An emergency step "move Core/ out of the module" would now break the shell build; at minimum
  `st_json.*` and `st_str.*` must stay.
- No review finding in this pass had owner "core"; nothing else to record.
- Open questions: none.

## 2026-11-27 · M2 · Sky model (pure queries), puppets finished, joint output, puppet dump tool
- **What changed (my files):** `st_mood` (constexpr field table: `sky_field_default`,
  `sanitize_sky_field`), `st_sky` (new pure layer: `SkyModel`, `set_sky_keys`, `build_sky_model`,
  `sample_mood`, `sample_mood_field`, `gust_sample`, `wind_vector`, `fill_sky_view`,
  `sample_sky_view`, `azimuth_of`; `body_direction(path, hour, elev = nullptr)`; `Sky` is now a thin
  stateful wrapper holding a `SkyModel` + the gust clock, `Sky::init(const SkyModel&)`,
  `Sky::model()`, `Sky::gust()`), `st_rig` (JSON-path messages, stricter checks, `parts` optional,
  `make_placeholder_rig`, `load_puppet_data(loader, rig_id, rig, clips, errors)` that never fails
  hard), `st_anim` (implicit spring integration, per-part emissive/scale, `outfit_variant`,
  `part_index`, `part_asset` now returns `std::string_view`, joint output for skinned meshes:
  `joint_count/joint_name/joint_parent/joint_local/emit_joints`). Tests: `native/tests/test_{mood,sky,rig,anim}.cpp`.
  Data: `rigs/stick.json`, `clips/stick.json` regenerated by the new `native/tools/gen_stick_puppet.py`
  (lantern spring chain, 7-band `glass` part set, `lean`, `upper`, hip position tracks, the CORE_DELTA
  kindling clips; limb signs fixed — ARCH's clips raised arms *away* from the camera).
- **Changes outside my files (all small, additive):**
  `native/Makefile` — appended an `st_puppet_dump` target (`all` and `test-all` depend on it), no
  existing line edited. `native/tools/gen_schemas.py` + regenerated `pipeline/schemas/rig.schema.json`
  — rig keys `lean` / `upper` (already read by the loader but missing from the schema), `parts` no
  longer required (generator output was byte-identical to the committed schemas before the edit).
  `native/tools/st_puppet_dump.cpp`, `native/tools/gen_stick_puppet.py` — new M2 tools.
  `docs/DATA_FORMATS.md` — §4.1 paragraph (lean/upper/optional parts/fallbacks/skinned meshes) and
  §9 "P. Puppet dump". `native/tools/gen_stick.py` (ARCH) is now stale for the stick files: delete it
  or keep it as history (@ARCH).
- **Who is affected:** @M3 — `World` should: `sky.init(chapter, catalog, errors)`; per step
  `time_control_step(...)`, `sky.update(dt)`; per frame `sky.mood_at(t, m)` → sky bindings →
  `sky.fill_view(t, m, frame.sky)`. Off-hour questions (a pool's hour, the "little sun") use
  `sample_mood(sky.model(), h, out)` / `body_direction(sky.model().sun, h)` — pure, no allocation,
  never touch the sky's state. Puppets: `load_puppet_data` then `Puppet::init(rig, clips, outfit, id)`;
  add the new kindling clip names to `st_player.h` when the kindling code lands (listed in st_anim.h).
  @M1 — shadow/beam evaluators must use `body_direction`, `shadow_point_on_plane`,
  `sunbeam_direction_2d` / `sunbeam_angle_deg`, `body_xy` (sun_x/sun_y builtins); the sandbox
  numbers of puzzle_reference.py are pinned in test_sky.cpp. Catalog::load should call
  `parse_sky_presets` + `add_builtin_sky_presets`.
- **Open questions:** @M1/@ARCH — a chapter without a `"moon"` key gets `BodyPath{}` (6:00–18:00,
  identical to a default sun); the loader should default the moon to a night path (SkyModel's default
  is rise 18, set 6, peak 45, az 60 → −60). @ARCH — band/tint helpers for the hour light are left to
  `st_hourlight` (CORE_DELTA S1) to avoid two definitions; the stick `glass` variants use the band ids
  of CORE_DELTA §1.1.

## 2026-11-27 · ARCH · The hour-light delta (Işığın Saati): contracts, st_hourlight, data, docs
**Read first:** `docs/CORE_ARCHITECTURE.md` (revision 2) and `docs/DATA_FORMATS.md` (§5.12, §5.13,
§R, §6.2, §7, §8, §9 D, appendices A and B). The director's note of tonight: **player movement is
UNDER REDESIGN** (`docs/design/ACTION.md` to come) — do not invest in `st_rail` / `st_player`
player locomotion, the hop or the reach model beyond what the sandbox needs; the hour-light reads
only Lale's position + facing (CORE_ARCHITECTURE 7.4).

**New module (ARCH, implemented, 26 tests in `native/tests/test_hourlight.cpp`):**
`Core/st_hourlight.{h,cpp}` — `HourParams`/`default_hour_params` (game.json `hour_light`), bands
(`hour_band`, `hour_band_color`, `hour_in_window` = half-open, `hour_is_quiet`,
`hour_bands_tile_circle`, `hour_band_index`), `pool_light_color`/`radius`, flame points
(`lokum_flame_point`, `hand_flame_point`), `lokum_reach_at`, the resolver `resolve_hour_field` +
`HourField` (sources ascending by pool id, anchors, rooms via `hour_room_of`, Lale's
`lale_shade_box`, beams as x/z band segments, per-anchor owner memory), `HourDwell` +
`hour_dwell_step/snap` (R6.5), `make_pool_view`, `pool_mote_count`, `mote_day_blend`,
`emit_pool_motes` (deterministic, ≤ 256). Never allocates in `resolve_hour_field`.

**Shared headers changed (all stubs still compile; `make test` green, 116 tests × 6 configs):**
- `st_types.h`: `EntityKind::Page` (notebook pages).
- `st_platform.h`: `AudioBus::Voice`; `Settings::voice_language`, `subtitles`, `volume_voice`;
  `on_twos` default **false**.
- `st_frame.h`: `DynamicInstance`/`PuppetPart` `tint`, `has_tint`; `DynamicInstance::dressing`;
  `LightView::pool`, `dressing`; `PuppetView::first_joint/joint_count` + `FrameView::puppet_joints`,
  `rigs`, `rig_joint_names`, `rig_joint_parents`; `HourSourceKind`, `HourPoolView`, `MoteView`,
  `HourAnchorView`; `FrameView::hour_pools`, `motes`, `mote_asset`, `hour_anchors`, **`feedback`
  (`FeedbackEvent`/`FeedbackKind`: rumble, shake, hit-stop — declared for ACTION.md, nobody
  produces it yet)**; `AudioView::bus_voice`; `CameraView` defaults f/5.6, 36 mm.
- `st_frame_dump.cpp`: all of it in the dump (DATA_FORMATS §9 D); `bus` now has 5 entries.
- `st_expr.h/.cpp` (name tables, signatures only): `Builtin::Here`, `KindleHour`; `Func::LocalHour,
  HourAt, InSky, LitBy, Lit, FlameHour, Kept, Band, LensHour` (all world queries); `Program::
  reads_local_hour/reads_here/reads_kindle_hour` (set by the compiler); entity kind name "notebook page".
- `st_chapter.h`: `BindInput` + `Binding::input/cycle/blink`; `KindleFrom`, `FlameInit`, `SnuffMode`,
  `FlameSpec` (on `Prop` and `ItemSpec`; `ItemSpec::flammable/lit_var` removed), `PlaceSpec` (on
  Prop, LightSpec, ActorSpec, EmitterSpec, SoundEmitter), `FlameOwner`/`FlameRef`
  (`Chapter::flames`), `PlaceKind`/`PlaceRef` (`Chapter::places`), `HourVoiceExtra`
  (`Chapter::hour_voices`), the notebook (`NotebookSpec` …, `Chapter::notebook`),
  `RailSegment::follow`, `ScheduleClock` + `ActorSpec::clock`, `ItemConsume`, `home_on_swap`,
  `ZoneSpec::room` + `Chapter::rooms`, `VarKind::FlameLit` (was `ItemFlag`), `IntegratorPer` +
  `VarSpec::per/while_expr`, `TriggerSpec::cosmetic`, `HintSpec::spot/hour/lens`, actions `Kindle,
  Snuff, FlameReach, TimeUnlock, Reset, Notebook`, `BeamPlane` (Upright/Ground) + `BeamSpec::
  plane/plane_y/hour/color_band`, `StartSpec::lokum_flame` (now `FlameInit`) and `matches`,
  `CameraParams` defaults f/5.6 / 36 mm, helpers `find_flame`, `find_place`, `flame_pool_id`
  (implemented in st_chapter_load.cpp).
- `st_catalog.h`: `SoundCategory::Voice`, `LensInfo::note`, `GameInfo::hour_light` (`HourParams`).
- `st_rules.h`: `reset_sky_clock(t)` (stub implemented) + doc of flame-variable forwarding.
- `st_world.h`: `RimState`, `FlameState`, `FocusKind::Kindle/Meet/PutOut`, `Presentation` notebook
  fields, `World::rim/flames/hours/place_dwell/step_index/hours_dirty/time_mode`.
- `st_game.h`: `GameProbe` hour-light fields; `Game::set_hour_debug` (stub).
- `st_ui.h`: `UiLensSocket`, `UiPromptKind`, `UiAstrolabe`, `UiKindlePrompt`, `UiNotebookLine`,
  `UiNotebook`; `UiInput::astrolabe/kindle_prompt/notebook/legend`; `UiOutput::notebook_closed`.
- `st_validate.h`: comment (V1..V18 codes).
- `native/sim/st_sim.cpp` (ARCH's parser part): verbs `select`, `kindle`, `meet`, `put_out`.

**Data / tools:** `game.json` (lenses with notes and corrected Dawn / Evening colours,
`hour_light`, chapter `sandbox_hour`), `audio.json` (+ hour voices, lens notes, flame sfx, voice
lines; files still missing are listed in SLICE_ASSETS.md), `assets.json` (+ the slice's `sbx_*`,
`cmn_taper`, `cmn_mote`, `cmn_hour_disc` entries, category `slice`), `loc/*.json`,
`chapters/sandbox.json` (every hour-light feature) + `solutions/sandbox.sol`,
`chapters/sandbox_hour.json` + `solutions/sandbox_hour.sol` (new; generator
`native/tools/gen_sandbox_hour.py`), `pipeline/schemas/*` regenerated. `tests/test_data.cpp`
iterates the action table and checks the sandbox covers the hour-light;
`tests/test_contracts.cpp` checks the new dump fields. `native/tools/gen_stick.py` is retired
(stale since M2; kept as history, not run).

**What each engineer must implement:**
- **@M1:** load everything above (DATA_FORMATS is the spec; errors with JSON paths; `"flammable":
  true` → `"flame": {}`; `true` for `lokum_flame` → from sky); build `Chapter::flames` (Lokum first),
  `places`, `rooms`, automatic variables (`lokum.flame` FlameLit, `lokum.flame_hour`,
  `lokum.settled`, `lale.matches`, `<flame>.lit` FlameLit, `<flame>.hour`, beam `<id>.<target>`);
  context checks for `here` / `kindle_hour`; the new functions' signatures are in st_expr.cpp —
  evaluation goes to `WorldQuery` (`band`, `lens_hour` included); `reset`; set/add on FlameLit →
  host kindle/snuff Action; sky_forward integrators (`reset_sky_clock`); `st_bind` with `here`
  (owner's local hour supplied by the caller in `builtins[Here]`), output smoothing default
  `here_smooth_s`, `cycle`, `blink`; the beam evaluator in the Ground plane with band segments
  extended to the far edge of a hit target (hand them to M3 as `HourBeamSegment`s); V1–V18 with
  the stand set as an input; catalogue: `hour_light` parsing + `hour_bands_tile_circle` + lens
  colour = band colour checks.
- **@M3:** CORE_ARCHITECTURE §3 step order and §7: flames (`World::flames`, serials from
  `step_index`), kindle / meet / put-out interactions with the kneel beat, rim selection, Lokum's
  settled flag and reach animation (`lokum_reach_at`), the hour field each 4th step or when dirty
  (`HourField`), place dwell (`hour_dwell_step`), `clock: here` schedules, motes
  (`emit_pool_motes` seeded by chapter seed), pool lights with the shadow cap, pool voices,
  glass tints, joint output into `puppet_joints` + `rigs`, the notebook page clock and voice
  `AudioCmd`s, snapshot fields, `Game::set_hour_debug`, `GameProbe` fields, st_sim verbs
  `select/kindle/meet/put_out`, `--soak --recover`, and the seven slice frames from
  `solutions/sandbox_hour.sol`. Add the kindling clip names to `st_player.h`. Puppet default
  `on_twos_` (M2's st_anim.h) is still true: set it from `Settings::on_twos` (now false).
- **@M4:** the astrolabe (`UiAstrolabe`), kindle prompt, notebook page (`UiNotebook`, hand font,
  subtitles), journal hour legend, save settings `voice_language`, `subtitles`, `volume.voice`,
  and the snapshot's flame fields (DATA_FORMATS §7).

**Open questions:**
- @DIRECTOR / designers: appendix B of DATA_FORMATS (21 departures, findings F1–F7: two vertical
  slice anchors sit inside V18's 0.2 m edge band; proposed new anchors are used in the fragments).
- @M3 @ACTION: how the meet / put-out focus works once Lale jumps (`flame.radius` is a rail-x stopgap).
- @M1: whether `band()`/`lens_hour()` should be folded at load (they are world queries now).
- @INTEGRATOR: the shell must handle `AudioBus::Voice` and an asset change on a stable id.

## 2026-11-27 · M1 · Catalogue, chapter loader, rules, bindings, puzzles, validator (V1–V18)
- **What changed (my files, all implemented, STUB markers removed):** `st_catalog.cpp` (assets / audio /
  game incl. `hour_light` / sky presets via M2's `parse_sky_presets` + built-ins; sorted tables, binary
  search), `st_chapter_load.cpp` (the whole format of DATA_FORMATS 5 and R.2; JSON-path messages;
  flame / place tables; automatic variables; computed order with cycle errors), `st_rules.cpp`,
  `st_bind.cpp`, `st_puzzle.cpp`, `st_validate.cpp`; `st_expr` unchanged except tests. Tests:
  `native/tests/test_{catalog,chapter,rules,bind,puzzle,validate}.cpp` (+ `m1_fixtures.h`, the
  recording fake world `m1::FakeHost`), fixtures `native/tests/fixtures/validate/v01..v18_{pass,fail}.json`
  from `native/tools/gen_validate_fixtures.py`. Tool: `native/tools/st_validate_data.cpp` →
  `native/build/st_validate_data`; wrapper `pipeline/validate_data.py` (schemas + native validator).
- **Header changes (my headers, additive):** `st_catalog.h`: `AssetInfo::tags`, `find_socket`,
  `asset_has_tag`, `parse_hour_light_json`. `st_rules.h`: `FiberBlock`, new `Fiber` fields,
  `start_list` returns bool, `run_script`, `active_fibers`; `use_interactable` returns true only when
  the interactable was USED (do_missing → false). `st_bind.h`: `BindState` blink fields,
  `reset_bind_states`, `apply_bindings(..., bool* hidden)` overload. `st_puzzle.h`:
  `PuzzleInputs::hour_params`, `BeamResult` (target, bounces, hour payload, colour), `BeamHit`
  (blocker, target_far, length), `Puzzles::add_hour_sources`, `gear_ratios`. `st_validate.h`:
  `StandPoint` / `StandSet`, `rail_stand_set`, `validate_chapter(chapter, catalog, stand)`,
  `validate_catalog`, `GateClass` / `gate_class`. `st_chapter.h`: comments only (flame reach / cd
  defaults are filled by the loader; PlaceRef anchors always resolved; clock-hand cycle).
- **Outside my ownership (smallest additive changes):**
  - `native/Makefile`: appended the `st_validate_data` target (part of `all` / `test-all`) and `make validate`.
  - `native/tools/gen_schemas.py` + `pipeline/schemas/assets.schema.json`: optional asset `"tags"` (V16).
  - **Sample data bugs the loader found** (DATA_FORMATS 1: one id namespace; 1.3: keys increase):
    `gen_sandbox.py` trigger `sundial` → `sundial_done` (clashed with the puzzle), integrator `kettle`
    → `kettle_heat` (clashed with the prop; its three readers renamed), the buoy's here-keys written
    increasing; `gen_sandbox_hour.py` trigger `street` → `street_done` (clashed with the shot).
    Both chapters regenerated with the generators (the generators reproduced the old files byte for
    byte first). No `.sol` referenced the renamed ids.
  - `docs/DATA_FORMATS.md`: 1.3 (a curve spanning exactly one cycle = one turn), 3.2 (unknown asset
    = warning; `tags`), 5.6 (slot.item), R.2 (checkpoint waiting), R.4 (sequence latch, beam outputs /
    one-sided mirrors / hour payload needs xz, gears jamming), 6.2 ("How the checks read the data").
- **@M3 — how to drive it (CORE_ARCHITECTURE 3):** `Catalog::load`; `load_chapter_json` then
  `validate_chapter` (errors block in development). Per sub-step: `rules.update_variables(dt, builtins,
  this)` (sky_forward reads `builtins[T]`; call `rules.reset_sky_clock(t)` after load / checkpoint /
  any jump that is not the sky turning — `hour_to` and the astrolabe DO count) →
  `puzzles.update(dt, inputs, rules)` (fill `sun_dir`/elev, `moon_dir`/elev, `light_positions`,
  `slot_items`, `builtins`, `world`, `resolve_anchor` for gnomons on props, `hour_params`; the beam's
  hour comes from `query(Lit/FlameHour, prop)`) → `rules.update_triggers` → `rules.run_fibers`.
  Step 6: after the flame sources call `puzzles.add_hour_sources(hours, rooms)` (ids 900 + puzzle,
  previous step's beam). `set`/`add` on `lokum.flame` / `<f>.lit` reach you as `start_action` with
  `ActionKind::Kindle` (mode `KindleFrom::Sky`) or `Snuff`, target = the flame entity. The `kindle`
  action: `mode` = KindleFrom, `name` = lens, `target2` = source flame, `f0` = hour. `hint` /
  `hint_clear` are handled inside Rules (never forwarded). `checkpoint` reaches you only once the
  other lists are idle (≤ 10 s). Bindings: set `builtins[Here]` to the owner's local hour (its place's
  HourField result) before `apply_bindings(..., &hidden)`; hide the owner while `hidden` (R6.6
  blink). `reset_bind_states` on load / checkpoint (K2). Puzzle outputs are written with
  `set_output` (no progress); `Rules::set` marks progress.
- **@M3 snapshot:** `Rules::save` writes `vars` (plain, integrators, held computed), `fired`, `used`,
  `scripts_done`; `Rules::load` ignores unknown names and restores fired triggers disarmed (a
  condition that is still true after a load is not an edge). Fibers are not saved (checkpoints are
  between lists).
- **@ARCH / designers:** V18 reproduces finding F1 (test `validate_v18_reproduces_finding_f1...`:
  the authored cat anchor is flagged, the proposed one passes). F2–F4 are not checkable until P / I
  exist as chapters; I did not move any anchor. `sandbox_hour`'s street trigger has 143 360 abstract
  V14 states (> 10^4): reported as a warning ("not proven"), never passed silently.
- **@INTEGRATOR:** MSVC was not run. While I worked, M4's in-progress `st_ui.h/.cpp` briefly broke the
  core build (fixed by M4 within minutes); my tests do not depend on st_ui.

## 2026-11-27 · M4 · UI model, localisation, save, the UI rasteriser
**Found:** `st_ui`, `st_text`, `st_loc`, `st_save` were ARCH stubs (loc returned `[key]`, save wrote
two fields, wrap did nothing, `Ui::build` drew only the fade). Rewritten completely.

**What exists now (my files):**
- `st_loc.{h,cpp}`: tables with fallback current → Turkish → any → `[key]` (logged once via
  `Loc::set_log`), `find`, `missing_keys`, `format_problems` (placeholders differ between languages),
  `{name}` substitution (`loc_format`, `Loc::format`), letter case by explicit table
  (`utf8_to_upper/lower`, `upper_cp/lower_cp`: Basic Latin, Latin-1, Latin Ext-A, ß; Turkish i/İ ı/I),
  `roman_numeral` / `parse_roman`, `format_clock` ("05.17" tr, "05:17" en).
- `st_text.{h,cpp}`: calibrated per-font fallback measurement (classes × table measured on the fonts in
  `pipeline/ui/fonts`), `line_height` (hands 1.55 em), greedy UTF-8-safe `wrap_text` (CRLF, empty
  paragraphs, long words by code point; no allocation once warm), `utf8_prefix_bytes`.
- `st_save.{h,cpp}`: tolerant save (DATA_FORMATS 7 + the additions written there), `sanitize_settings`,
  settings salvage from a damaged file, newer format → settings only; typed snapshot
  `ChapterSnapshot` / `SaveFlame` / `SaveItem` with `snapshot_to_json` / `snapshot_from_json`,
  `save_flame_to_json` / `save_flame_from_json` (null = out, legacy `true` = struck at the snapshot's hour).
- `st_ui.{h,cpp}` + new `st_ui_menus.cpp`: everything drawn with vector commands and text (the
  Unreal HUD draws all of them; no image is needed for any widget). `Ui::set_image_query` tells the UI
  which images exist; a missing one is never emitted (so the HUD's magenta box never shows).
  Widgets: title card, prompt groups (several inputs, keyboard / gamepad glyph sets, hold rings),
  `draw_chain_hook` (reserved, draws nothing), kindle prompt (match / lens / meet / put-out), the
  astrolabe (rim, sockets, flame glyph, selector hop, ↑/↓ glyph, L3 pulse and notch, turn lock),
  notebook page (two hands, ledger heading, sketch, ink reveal, subtitles, continue glyph), caption,
  bubble sign, letterbox, fade, debug; menus: pause (11 rows, sliders, quit confirmation), journal
  (map dial with the route, pages, postcards, lenses + hour legend), first-run language choice.
  Keyboard / gamepad / pointer navigation. Pure helpers for tests and Game: `astrolabe_angle_deg`
  (00:00 bottom, 06:00 left, 12:00 top, 18:00 right, clockwise), `astrolabe_arc_angles`,
  `astrolabe_arc_contains`, `astrolabe_layout`, `pause_item_rect` …, `notebook_line_ink`,
  `notebook_subtitle_alpha`, `notebook_needs_subtitle`, `notebook_voice_sound`, `ui_from_linear`.
- Tests: `native/tests/test_{loc,text,save,ui}.cpp` (39 tests).
- Tool: `native/tools/st_ui_preview.cpp` → `native/build/st_ui_preview`; `pipeline/ui/`
  (`raster.py`, `render_previews.py`, `notebook_text.py`, `make_stand_ins.py`, `fonts/`, `images/`);
  `previews/ui/*.png` (35 scenarios × tr, en + contact sheet).

**Changes outside my files (small, additive):**
- `st_platform.h`: `FontId::HandLale` (before `Count`); `InputState::pointer_x`, `pointer_y`
  (virtual canvas px, < 0 none), `pointer_click`. `st_frame_dump.cpp`: font name `hand_lale`.
- `native/Makefile`: appended the `st_ui_preview` target (`all`, `test-all` depend on it).
- `docs/DATA_FORMATS.md`: §3.5 (fallback, case table, placeholders), §5.13 (UI side of the notebook),
  §7 (save additions), §9 U (text baseline / fonts).
- `Content/Sunturn/Data/loc/{tr,en}.json`: 29 UI keys added (menu_*, journal_pages, journal_hint_pages,
  ctl_*). No content string changed.

**`st_ui.h` contract changes (only Game will read them; nobody did yet):** UiInput lost the old
single-prompt fields (`prompt_visible`, `prompt_icon`, `prompt_key`, …), the old arc-only astrolabe
fields and the flat journal lists; it now has `prompt` / `controls` (`UiPromptGroup`), `astrolabe`,
`kindle_prompt`, `notebook`, `legend`, `journal_chapters` (`UiJournalChapter` grew place, heading,
hour, current, sketch, line, postcard), `allow_menus`, `title_name`, `chapter_numeral/place`.
UiOutput gained `language_chosen`. `UiNotebook::lines` = EVERY line of the page (ink 0 = not yet
written). `MenuScreen::Language`. UI colours are sRGB: convert band colours with `ui_from_linear`.

**For @M3 (Game):** fill UiInput each frame (astrolabe from `World::rim` / flames / lens ownership;
`show_selector_glyph` until first W/S in a chapter that offers a lens; kindle prompt over Lokum
within `kindle_range`; prompts from the focus); open `MenuScreen::Language` when
`SaveData::language_chosen` is false; apply `UiOutput::settings` when `settings_changed`; write
`snapshot_to_json(ChapterSnapshot)` into `SaveData::snapshot` at checkpoints; call
`Ui::set_image_query` with the manifest's image list if the platform can provide it.
**For @SHELL:** fill `pointer_*`; load `hand_lale.ttf` as font index 3 (until then index 3 clamps to
hand); text vertical placement: the core assumes the baseline 0.8 em under the given y (DATA_FORMATS
9 U) — check against `DrawText` on the PC.
**For @INTEGRATOR / content:** the proposed fonts are in `pipeline/ui/fonts` (EB Garamond, Cedarville
Cursive, Caveat; OFL; FONTS.txt). The shipped `ui.ttf` (Nunito) and `hand.ttf` (Patrick Hand) are the
ones ART_DIRECTION 10 retires; copying the proposed set into `Data/fonts` is the content owner's call.
UI image ids actually used now: `notebook_page` (optional paper), `sketch_<id>`, `postcard_<chapter>`,
`journal_map` (optional; else the dial is drawn), `icon_<name>` (bubble), per-line hand-lettered images
(optional). The CORE_ARCHITECTURE 10 ids `astrolabe_*`, `ui_flame`, `ui_match`, `ui_lens`,
`glyph_*`, `notebook_continue`, `title_ornament` are NOT needed (vector). @ARCH: update §10.
**Open:** strike / interact on the pad are both X (R10 vs. the ACTION entries): `ui_glyph_spec` is
the one table to change once ACTION.md decides. The evening lens is "Akşam" in loc while
GAME_BIBLE says "Yatsı" (content string, not changed).

## charmotion (2026-11-27 night): `st_motion_dump` (additive tool, no core change)
`native/tools/st_motion_dump.cpp` + one additive target in the Makefile (`build/st_motion_dump`, built with the
gcc20 core objects like `st_puppet_dump`, part of `make` / `make test`). It plays a scripted SEQUENCE of clips on a
puppet with the real `st::Puppet` while moving the root (ground speed with acceleration, a ballistic jump arc,
hit-stop freezes) and writes the DATA_FORMATS 9 "P" dump plus `"l"` (every joint's parent-relative transform,
`emit_joints(world, &local)`) and per-sample `clip`, `speed`, `frozen`, `wind`. Driven by `pipeline/charmotion`
(`sequence.py`). Data: `rigs/lale_draft.json`, `clips/lale_draft.json` (both pass `st_sim --check-data` and
`make schemas`). **For @M2 (finding, measured):** a spring chain that reaches `limit_deg` stays pinned at the limit
for as long as the root translates at constant speed (braid +31°, strands +50°, coat tails +12…36°, astrolabe +40°
at a steady 1.4 m/s; zero with the fix), because `step_springs` halves the ABSOLUTE velocity when it clamps
(`s.v *= 0.5f`); damping it relative to the target (`s.v = target_vel + (s.v - target_vel) * 0.5f`) removes it. The
charmotion report has the numbers and the rest of the spring requests (capsules, ground, per-chain weight, twist).

## 2026-11-27 · M3 · World simulation, Game facade, st_sim; the seams for the action layer
- **What changed (my files, STUB markers gone):** `st_rail.{h,cpp}` (graph, movement with junctions by
  intent, gates on entry, Dijkstra paths by who, follow:false), `st_player.{h,cpp}` (NEW .cpp: the
  `PlayerBody` interface + `RailBody`; the state machine data; the kindling clip names added to
  `player_clip_names` / `companion_clip_names`), `st_companion.h`, `st_actors.h`, `st_props.h`,
  `st_items.h`, `st_camera.{h,cpp}` (zones, shots; `fill` is const, `clear_cut()`),
  `st_audio.{h,cpp}` (NEW .cpp: `AudioDirector`), `st_particles.{h,cpp}` (`EmitterLive`, CPU list,
  `clear_bursts()`), `st_world.{h,cpp}` + NEW `st_world_hour.cpp` (flames, the hour field in step 6,
  kneel / meet / put out, Lokum at a wick) + NEW `st_world_frame.cpp` (puppets and joints, the frame,
  snapshots), `st_game.{h,cpp}`, `native/sim/st_sim.cpp` + NEW `native/sim/st_sol.h` (ARCH's script
  parser moved here, header-only, plus the runner; the unit tests include it). Tests:
  `native/tests/test_world.cpp`, `test_game.cpp`, `m3_fixtures.h`.
- **Outside my ownership (smallest additive changes):**
  - `st_platform.h` (ARCH): `Button::Jump, Strike, Cap, Hands` appended before `Count` (ACTION 2.2;
    the shell can poll them now). Nothing iterated `Button::Count`.
  - `solutions/sandbox.sol` (ARCH, hand-written, had never run): closes the opening notebook page,
    waits for `has_lens(dawn)`, expects the Dawn lamp's pool to be quiet at 06:00, finale timeout 60 s
    (DATA_FORMATS appendix B item 27 says why each is right, not a workaround).
  - `docs/CORE_ARCHITECTURE.md` (ARCH): step 4's named M3b slots (4a body, 4b strike, 4c breath,
    4d feedback) and the hold, as the brief asks. `docs/DATA_FORMATS.md`: the input table as built
    (§5.12), the runner and st_sim modes (§8), appendix B items 22-27.
  - NEW data: `Content/Sunturn/Data/slice/{foil,t0d,t1,t2,t0n,t3,t4}{,_l1}.json` (the Hour Garden
    frames, produced by st_sim; byte-identical on a second run).
- **Departures the architect should know:** `PlayerBody` is a virtual interface held by
  `std::unique_ptr` in World (CORE_ARCHITECTURE 6 allows inheritance only for WorldQuery/RuleHost and
  unique_ptr only for pimpl; the brief asks for exactly this seam). GameImpl holds the Chapter and the
  World by unique_ptr (rebuilt per load). Game interns the mode words of lokum / lale / items into its
  own Chapter copy after loading (`compile_chapter_expr` only accepts state names present in the table).
- **The body seam vs. the feel lab's `st_body.h` (read at 20:44):** my intent struct was renamed
  `BodyIntent` (theirs owns `st::BodyInput`); it carries every field of their input (jump held,
  down, strike / cap pressed and held, walk), and `PlayerBody` gained `hold(intent)` (their
  `hold_body`), `landing_speed()` (their Landed event) and a default `navigate`. A `PlatformBody`
  adapter owns their state struct and reads it in place: no per-step copy. @FEEL-LAB: `st_body.h`
  currently defines `struct BodyState`, which collides with M2's `st::BodyState` in `st_sky.h` (any TU
  including both fails; the World includes st_sky.h) - your later `BodyMotion` rename fixes it. Your
  half-finished `st_body.cpp` / `test_body.cpp` / `test_feel.cpp` broke the full link of `make test`
  while I worked (undefined `place_body` / `step_body`); my tests were run in isolation meanwhile.
- **Open:** @INTEGRATOR the shell must map pad B to `Hands` (and `Back` for the menus), pad X / J /
  LMB to `Strike`, keyboard N to `Journal`. @M4 the UI's `ui_glyph_spec` already follows ACTION 2.2.
- **Gate at hand-over (M3, same night):** with the feel lab's `st_body` / `st_feel` files present and
  linking, `nice -n 5 make -C native JOBS=2 test` → lint 76 files 0 findings, 40 headers alone,
  **277 tests, 0 failed in each of gcc17 gcc20 clang17 clang20 asan libcxx**. `st_sim --solve-all`:
  calibration, sandbox, sandbox_hour PASS; `--soak 300 --seed 5 --recover` on all three: invariants
  held, recovery PASS; `--check-data` 35 files 0 errors; `--bench` (gcc20 -O2) median 75 us
  (sandbox_hour) / 96 us (sandbox) per update(1/60 s) + frame, p99 137 / 481 us on the shared machine.

## 2026-11-27 · INTEGRATOR · M3's open items, the action marks, allocations, docs
- **R10 / K3 as marked [action]** (`st_world.cpp` step_interactions, `st_world_hour.cpp`): the
  Strike acts on press (kindle, meet) and never puts out; keyboard E keeps tap / hold-0.6 s; the
  Cap tap pinches the hand flame when no lit flame is in focus (`World::cap_tap`), the Cap held
  0.6 s puts out within 1.2 m (`World::fire_hold(bool by_cap)`). The dead const accessor
  `World::fire_hold() const` and the unused `World::next_serial()` are gone (the serial formula is
  documented at `kindle_flame`). `GameProbe::fire_focus_dist` added (st_sim's `put_out` walks to
  ≤ 1.1 m and holds the Cap). Tests: `world_R10_action_marks_strike_never_puts_out_cap_does`.
- **R3.1 as marked**: a hand flame's pool counts only while `body_->grounded()`; landing / leaving
  marks the field dirty. Test: `world_R3_1_action_mark_hand_pool_only_while_grounded`.
- **R6.2 as marked**: validator V11 warns about an hour-reading `open_if` on a segment Lale may
  use. Test: `validate_R6_2_action_mark_no_hour_gate_on_lale_ways`.
- **Inputs / UI** (`st_platform.h`, `st_ui.{h,cpp}`, `st_ui_menus.cpp`, `st_game.cpp`): Button
  comments follow ACTION 2.2; `menu_confirm()` = Interact or Jump (pad A); a notebook page also
  closes with Hands (pad B); `UiAction::Hands`, `UiAction::Cap` appended; glyphs: Interact = A / E,
  Strike = X / J, Hands = B / E, Cap = LB / K, Journal keyboard = N. The kindle prompt shows the
  Strike glyph, the put-out prompt the Cap glyph. The world prompt over a hands target is Hands.
- **M3's departures:** PlayerBody virtual + unique_ptr, and GameImpl's Chapter/World unique_ptr
  are accepted (CORE_ARCHITECTURE 6 amended with the reasons); the mode-word interning moved from
  Game into `load_chapter_json` (the Chapter is immutable after load).
- **Emitter bindings smooth** (R6.6): `World::emitter_binds`, reset with the others on restore.
  `apply_bindings` settles a smoothed value exactly once within 1e-6 (no denormal tails).
- **Allocations:** `Game` keeps its `UiInput` between frames (`reset_ui_input` keeps capacities;
  notebook lines rebuilt in place; strings assigned, not constructed); `resolve_hour_field` no
  longer builds a default `HourParams` on every call. `st_sim --bench` now also reports heap
  allocations per frame (counting operator new in st_sim). Before: 18–24 per frame; after:
  0.07 / 0.05 / 0.01 (sandbox_hour / sandbox / calibration).
- **Data:** `loc/tr.json` `lens_evening` = "Yatsı"; the 14 slice frames regenerated (the kneel
  starts on press; emitter smoothing).
- **Makefile:** `sim-asan` target (`build/st_sim_asan`, not part of all/test).
- **Build hygiene:** an object compiled while its header was being edited can carry a newer
  timestamp than the header (found: a gcc17 `st_world.o` → segfault in the gcc17 run). I touched
  st_world.h / st_game.h / st_platform.h / st_ui.h so every configuration rebuilds them, and ran the
  final gate in a private BUILD directory.
- **Open:** @SHELL everything in `docs/CORE_STATUS.md` §5–6. @M3b `docs/CORE_STATUS.md` §12
  (including the walk/run modifier: `BodyIntent::walk = !hurry` inverts ACTION 2.2's Shift-walks).

## 2026-11-27 · CORE FIX ROUND · the three reviews' findings
- **R2.2 after a reload** (`st_world_hour.cpp` kindle_flame, `st_world_frame.cpp` restore,
  `st_world.h`): kindle serials come from a monotonic `World::next_serial_` (1, 2, ...), not
  `step_index * 16 + n`; a restore continues it after the largest restored serial. Also removes the
  16-per-step aliasing. Test: `review_R2_2_a_flame_kindled_after_a_reload_is_younger_...`.
- **Kneel end vs a ride** (`step_kneel`): the end of the beat returns to Walk only from Kneel; a
  ride / lale_go started by the kindle keeps its mode. Test: `review_a_ride_started_by_the_kneels_kindle_completes`.
- **Cap out of range** (`fire_hold`): a lit flame in focus beyond 1.2 m → nothing (it pinched the
  taper). Test: `review_cap_held_beyond_reach_of_a_focused_flame_does_nothing`.
- **Body guard** (`st_player.{h,cpp}` `GuardedBody`; World::body_ is a `unique_ptr<GuardedBody>`):
  finite position / velocity, facing ±1, the first fault logged once; a good body passes bit for
  bit. The PlayerBody interface is unchanged. Tests: `review_a_body_reporting_nan_...`,
  `review_the_body_guard_passes_a_good_body_through_bit_for_bit`.
- **Packed Lokum vs wicks** (`compute_focus`) and **ladders in navigate** (`RailBody::navigate`:
  Up / Down at the node of a steep next segment, sideways off a steep one). Test (the authoring
  reviewer's street chapter, `tests/fixtures/review/`): `review_a_lamp_up_a_ladder_is_met_with_lokum_in_the_pack`.
- **Prompts** (`st_game.cpp`): the kindle prompt no longer needs an empty world prompt; the UI
  projects with `World::camera` filled in `build_ui_input` (`GameImpl::ui_cam`), not the last
  `frame()`. Slice `foil` / `foil_l1` changed by exactly that (the prompt was at -1000). Test:
  `review_kindle_prompt_beside_the_paw_mark_prompt_and_independent_of_frame_calls`.
- **V11 R6.2 → error**, constant `open_if` skipped (`Validator::expr_is_constant`); fixture
  `validate/v11_pass.json`'s hour-gated segment is now `who: companion`.
- **References R1–R3** (new `st_validate_refs.cpp`, `check_chapter_references` in st_validate.h),
  wired into `st_sim --validate` (which now also prints the loader's warnings) and
  `st_validate_data`. Test: `review_references_check_rigs_clips_and_loc_keys`.
- **`PlatformHooks::has_image`** → `Ui::set_image_query` in `Game::init`.
- **Dead hold edges** (`World::held_pressed_`, `held_notches_`) removed; the comment says Game keeps them.
- **LB contract** documented and tested (`review_pad_lb_sends_cap_and_turn_back_together_...`).
- **Lint:** `adl-std`, `assign-in-cond`, `unsigned-neg` (+9 self-tests).
- **Makefile:** `snapshot-check`, `committed` (HEAD's own tree; leaves its /tmp directory for
  the owner to delete), `unity` (fails by design: 9 collisions; bUseUnity stays false).
- **Rejected / not mine:** Strike-on-release for taper acts (R10's "taper acts" keep
  tap-or-hold on E and the Cap; the Strike has no hold meaning with a taper, ACTION 2.2 says
  the strike fires on press); st_body's std::pow / std::tan (feel lab's files).
- **Open:** @DIRECTOR P2 (Appendix B 34), V2 tracing of integrators / positional reads, the
  unit of play for the town (day counter, town state), F1's high lamp; @PC the /fp and /arch switches.

## 2026-12-01 · GAMEPLAY-ARCH · The rework's gameplay core: five modules, two data files, a fight sandbox

- **New core modules** (portable, linted, stubs where marked `STUB (ARCH)`): `Core/st_combat_types.{h,cpp}` (the shared
  vocabulary), `Core/st_combat.{h,cpp}` (her side of the fight and the CombatWorld), `Core/st_foes.{h,cpp}` (moth,
  beetle, crow, elders, projectiles, sparks, breakables, the terrain view), `Core/st_boss.{h,cpp}` (keepers and memory
  guardians), `Core/st_gear.{h,cpp}` (wallet, forge, charms, mods, the progress file's "gear" section),
  `Core/st_lokum.{h,cpp}` (Lokum for the lab's runtime). No existing module changed.
- **New data:** `Content/Sunturn/Data/combat.json`, `gear.json` (every number of REWORK_2026_12.md 5, 7, 8, 9, 10).
- **Native:** `native/sandbox/` (a deterministic fight on the real body, strike, breath and hit-stop clock; scripts in
  `native/sandbox/scripts/`), `native/tests/test_{combat,foes,boss,gear,lokum}.cpp`, Makefile targets
  `combat-test` (the combat tests alone) and `combat-sandbox` (`build/st_combat_sandbox`, also in `make` / `make test`);
  the sandbox library is linked into every `st_tests`.
- **Who is affected:** the integration pass (feel lab + shell) steps them in the order of `Core/st_combat.h` "THE SEAM"
  (copy `native/sandbox/combat_sandbox.cpp CombatSandbox::step`), in combat chapters only (REWORK 15.2); the default
  strip and the four lab records never call them. The contract follows REWORK 15 (the dash is st_body's: @MOVEMENT,
  please expose it as the fight's `DashView` needs, let `launch_body` give the air dash back, take a caller-written
  cooldown multiplier, lock the arc (A1.4) only for down strikes in combat chapters, and give kindling a monotonic clock;
  architecture §9.1). st_breath needs an external link entry for the fight's airborne hits and pogo bounces (REWORK
  15.11, @INTEGRATOR). The shell's `SaveFeelProgress` must keep the progress file's `"gear"` member
  (`gear_progress_text`).
- Contract, ownership, data formats, risks: `docs/handoff/reports/gameplay__architecture.md`; builders' state:
  `docs/handoff/reports/gameplay__PROGRESS.md`.

## 2026-12-01 · INTEGRATOR (rework integration, engineer A) · the playable loop of a combat chapter
- **Core (additions; nothing else moves with the switch off):** `st_body.h` `CollisionName`, `Collision::names`,
  `collision_named` (every collision segment kind may carry an `"id"`; barrier ids survive the parser, REWORK 15.25; a
  duplicate id is an error); `place_body` keeps `BodyMotion::step` when `combat` is set (the strike's monotonic kindle
  clock, ruling 15 / R1.4: answers the architecture's request 9.1(e)). `st_breath.h` `breath_link_external` (the
  fight's airborne hits and pogo bounces as links, REWORK 15.11: answers the @INTEGRATOR request above).
- **Lab (Shell/Demo):** `st_play.{h,cpp}` (new: `PlayChapter`, `read_probe_play`, `LabPlay`, `play_gate_point`);
  `st_feel_lab.{h,cpp}`: `Strip::play`, `Strip::probe`, `Strip::probe_hash`, `FeelLab::play()`, `set_play_texts`,
  `set_gear`, `set_screen`, `gate_point`, six new `LabInput` fields (record letters `F R Q G M L`), record format 5. The
  lab suite links the combat modules and st_rng.
- **Sandbox (builder 1's, a contract change):** `SandboxDash` is gone: the sandbox steps the body's own dash (REWORK
  15.6); `dashing()`, `dash_left()`, `dash_cooldown_left()` read the body. Seven scripts re-timed for phase 1's movement
  (each says why), two combat tests and one Lokum test reworded to the same rules (see the integration report).
- **Data:** the five chapter probes gain `"seams"` and `"townsperson"` (from the shell's tables), `probe_chapter2.json`
  `"updrafts"`.
- **Who is affected:** the world view (engineer B) and the shell (engineer C): the lists in
  `docs/handoff/reports/integration__PROGRESS.md` ("For engineer B", "For engineer C").
