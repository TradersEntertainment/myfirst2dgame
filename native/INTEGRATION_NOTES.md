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
