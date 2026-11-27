# Report: core M1 — catalogue, chapter loader, rules, bindings, puzzles, validator (single agent, 2026-11-27)

**Director's verification (same night, after the agent finished):**
- `nice -n 5 make -C native JOBS=2 test`: all six configurations build; each runs **179 tests, 1 failed**. The
  one failure is `loc_malformed_tables` in `native/tests/test_loc.cpp` — a test of M4 (UI / localisation / save),
  which was still being written at that moment. All of M1's tests pass in gcc17, gcc20, clang17, clang20, asan
  and libcxx (the count is higher than the 160 below because M4 had added 19 tests meanwhile).
- `make -C native sim`: `st_sim --check-data: 17 files checked, 0 with errors`.
- `make -C native schemas`: every file ok.
- `pipeline/validate_data.py`: `RESULT: ok`, 0 errors, 10 warnings — exactly the ten the agent lists below.
- Not verified by anyone: MSVC (the next PC round compiles it).

The agent's report follows, unchanged.

---

I finished my whole M1 scope: catalogue, chapter loader, rules runtime, bindings, the four puzzle evaluators, and the validator with V1–V18 against a supplied stand set. The full suite is green: 160 tests in each of the 6 configurations, lint clean. MSVC was not run.

## What I found when I arrived
- The suite was green: 116 tests × 6 configurations, lint 0.
- `st_expr` was already a good compiler and evaluator, and the hour-light names existed in its tables. Everything else of mine was an ARCH stub: catalogue, loader, rules, bindings, puzzles, validator.
- `test_expr` didn't cover the hour-light functions. Nothing could load a chapter.
- Once the loader worked it found four real bugs in the sample data (the generators reproduced the files byte for byte, so I fixed the generators and regenerated):
  - Ids used twice (the one-namespace rule): trigger `sundial` vs the puzzle, integrator `kettle` vs the prop, trigger `street` vs the shot in `sandbox_hour`.
  - Keys out of order: the buoy's `here` keys were not increasing.
  - No `.sol` file referenced the renamed ids.

## What I implemented (Core files are in `Sunturn/Source/Sunturn/Core/`)
- `st_catalog.cpp` reads `assets.json`, `audio.json`, `game.json` (full `hour_light` block, band-tiling check), and the sky presets through M2's parser plus the built-ins. Unknown keys are errors; a bad entry is skipped and the good ones kept.
- `st_chapter_load.cpp` reads the whole DATA_FORMATS §5 / R.2 format.
  - Errors are `file:line:col: json.path: what was expected`; expression errors point at the exact character.
  - Covers flame blocks, `of_place` / `hour_anchor` / `lale_shade`, `here` bindings (smoothing, `cycle`, `blink`), actor clocks and anchors, rooms, `start.lokum_flame` and `matches`, hints with hour / lens / spot, x/z beams with an hour, the notebook.
  - Builds the automatic variables, the flame and place tables (anchors resolved), and the order of computed variables; a dependency cycle is an error.
  - `here` only on things of the place, `kindle_hour` only in `catch_if`. A chapter with no moon gets a night path (M2's request).
  - A clock hand whose keys span exactly one cycle (`[[0,0],[1,-360]]`) loads as one full turn; the curve class would otherwise reject it.
- `st_rules.cpp`:
  - Variables: computed in dependency order with `hold`; integrators per second or per forward sky hour with `while`; jumps reset by `reset_sky_clock` never count.
  - Triggers: edges, delay, re-arm.
  - Action runner: resumable lists with wait, wait-until, parallel, run / stop with cancellation, tweens, checkpoints, deterministic creation order; fiber pool fixed at 64.
  - Flame variables: a set on `lokum.flame` / `<f>.lit` reaches the world as a kindle or snuff action.
  - Interactables, hints, save and load.
- `st_bind.cpp`: sky-hour, `here` and expression bindings. Output smoothing eases the value without sweeping through the hours between (R6.6). The clock tick-blink fires on a jump of the local hour, not while the sky is turned.
- `st_puzzle.cpp`:
  - Shadow: sun, moon or a point light.
  - Beam: robust ray tracing, one- and two-sided mirrors, bounce limit, x/z plane with an hour payload whose band segments run to the far edge of the target (R9.1); hour-field sources via `add_hour_sources`.
  - Sequence: "done" is a latch.
  - Gears: a loop that can't turn consistently jams.
  - Sundial and mirror windows match `puzzle_reference.py` exactly: 6.41–6.64 h and 6.34–6.65 h (the "06:25–06:38" in the old notes is the same window as clock time).
- `st_validate.cpp`:
  - Structure: reachability, item sources, gate classes (open, time, latch, re-closable, with "possible strand" warnings), completion.
  - V1–V18 and the catalogue checks: progress found by a fixpoint; producible hours and deliveries per anchor; V14 is the abstract search with the 10⁴-state cap.
  - Movement redesign: everything that asks where Lale can stand reads a `StandSet` passed in. `rail_stand_set()` is today's provider; a future platforming model calls `validate_chapter(chapter, catalog, stand)`. A test shows a different stand set changes V7.
- Tools:
  - `native/tools/st_validate_data.cpp` builds `build/st_validate_data`.
  - `pipeline/validate_data.py` runs the schemas, then the native tool. Exit codes: 0 no errors, 1 errors, 2 usage, build or I/O problems.
  - `native/tools/gen_validate_fixtures.py` writes a passing and a failing chapter for each of V1–V18.
- Tests: `native/tests/test_{catalog,chapter,rules,bind,puzzle,validate}.cpp`, plus `m1_fixtures.h` (with a recording fake world) and a hour-light test added to `test_expr.cpp`. They include loader fuzzing, rules named R6.3, R6.6, R6.7, R9.1 and R10, and every V1–V18 fixture pair.

## Exact results
- `nice -n 5 make -C native JOBS=2 test`: lint self-test 50/50, lint 68 files 0 findings, 38 headers compile on their own; gcc17, gcc20, clang17, clang20, asan, libcxx: 160 tests, 0 failed each.
- `make sim`: 17 files checked, 0 with errors. `make schemas`: all files ok.
- `pipeline/validate_data.py`: 0 errors and 10 warnings on the samples (`sandbox`, `sandbox_hour`, `calibration`, the catalogue). The warnings:
  - Footsteps: `audio.json` has no footstep sounds at all.
  - Missing `do_missing`: one interactable "needs" an item but has none.
  - Lokum asleep: the sandbox finale puts him to sleep.
  - V14 not proven: the Hour Garden street has 4 lamps and 4 paw marks, beyond what the search proves; reported as a warning, not passed silently.

## Changes outside my ownership (all logged in `native/INTEGRATION_NOTES.md`)
- `native/Makefile`: appended the `st_validate_data` target and `make validate`.
- Schemas: `gen_schemas.py` and `pipeline/schemas/assets.schema.json` gain an optional asset `tags` list (needed for V16 "open_flame").
- Sample chapters: `gen_sandbox.py` and `gen_sandbox_hour.py`, with both chapters regenerated, for the four bugs above.
- `docs/DATA_FORMATS.md` now describes what the code does: binding cycles; unknown asset ids are a warning, not an error, so a chapter can play before its art exists; slot contents and checkpoint waiting; sequence, beam and gears details; how each obligation in §6.2 reads the data.
- `st_chapter.h` had comment-only changes. My own headers (`st_catalog.h`, `st_rules.h`, `st_bind.h`, `st_puzzle.h`, `st_validate.h`) got additive changes.

## Known gaps
- MSVC was not run. Risks I know of: deducing an array length from a braced list in my `choice()` helper, and generic lambdas. I added `<initializer_list>` directly where range-for uses braced lists.
- V14 is abstract as CORE_DELTA intends ("quiet" approximated as "same band as the sky"). It can't prove conditions with more than 3 lamps or 6 paw marks, or more than 10⁴ states; those are warned "not proven".
- V11 is interpreted as: every time-only gate opens at some hour of the arc, and nothing is available only under a local hour. V13 counts lights per camera zone by x range only. The hour-condition analyser understands `hour_at` with constant bounds, `!hour_at`, `in_sky` and `lit_by`; other `local_hour` uses aren't analysed.
- Clip names can't be checked (no rig loader in the validator). The "lens can reach without keys for the whole circle" lint isn't done; only "changes at no producible hour" is.
- Allocation-free steady state is by design and inspection, not measured.

## Findings F1–F4 and anything the integrator must do
- F1–F4: V18 reproduces F1: a test flags P2's authored cat anchor and passes the proposed one. F2–F4 can't be checked until P and I exist as chapters. I moved no anchors.
- M3 has to wire it as described in the integration notes:
  - call `validate_chapter` in `load_chapter`;
  - call `reset_sky_clock` after a load or checkpoint;
  - keep the order variables → puzzles → triggers → fibers;
  - call `puzzles.add_hour_sources` after the flame sources;
  - set the owner's local hour before applying bindings, and hide the owner while the blink flag is up;
  - handle kindle and snuff actions coming from flame variables.
- `hint` and `hint_clear` are handled inside Rules, never forwarded.
- While I worked, M4's in-progress `st_ui` broke the build for a few minutes; they fixed it themselves, and my tests don't depend on it.
