# Report: core integration round — the integrator's report (before the reviews), unchanged

INTEGRATOR REPORT — Sunturn core, 2026-11-27 (night)

The core is green in all six configurations. The changes landed in HEAD through the director's later snapshots. The one exception is native/sim/st_sim.cpp: its last edit, the ASan guard, is still uncommitted.

## What I fixed

1. **The marked rules the core already implemented** (MECHANIC "[action, 2026-11-27]"):
   - **R10 / K3 inputs.** I fixed these in st_world.cpp (step_interactions) and st_world_hour.cpp:
     - The Strike (pad X / J / left mouse) now kindles and meets on press. It never puts anything out; before tonight a Strike held 0.6 s put flames out.
     - Keyboard E keeps the old behaviour: hands first, then a tap is the fire act and a 0.6 s hold puts out.
     - New Cap handling: a tap pinches the hand flame when no lit flame is in focus (`World::cap_tap`). Holding it 0.6 s puts out a lit lamp or Lokum within 1.2 m (`fire_hold(bool by_cap)`).
     - st_sim's `put_out` now walks to within 1.1 m and holds the Cap; `GameProbe::fire_focus_dist` was added for that.
   - **R3.1.** A hand flame's pool now counts only while `body_->grounded()`. Landing or leaving the ground marks the hour field dirty.
   - **R1.4 and R2.2.** I checked these and they were already correct: the taker gets the newest serial on the contact step, and the giver blooms on that step.
   - **R6.2.** The data has no hour gates on Lale's ways. Validator V11 now warns about any hour-reading `open_if` on a segment Lale may use; it should become an error with M3b.
   - New tests: `world_R10_action_marks_strike_never_puts_out_cap_does`, `world_R3_1_action_mark_hand_pool_only_while_grounded`, `validate_R6_2_action_mark_no_hour_gate_on_lale_ways`. The `test_ui` glyph test was updated.

2. **Decisions applied:**
   - The 22:00 lens is "Yatsı" (loc/tr.json `lens_evening`).
   - UI glyph table: Interact = A / E (menu confirm), Strike = X / J, Hands = B / E, Cap = LB / K, Journal keyboard = N. `UiAction::Hands` and `UiAction::Cap` were appended. The kindle prompt shows the Strike glyph, the put-out prompt shows Cap, and the world prompt over a hands target shows Hands.
   - Menus confirm with Interact or pad A (`menu_confirm` in st_platform.h). A notebook page also closes with Hands (pad B).
   - The Button comments in st_platform.h now follow ACTION 2.2.
   - Fonts are recorded as a pending shell item in CORE_STATUS.md §6. I copied nothing.

3. **M3's known gaps:**
   - Particle emitter bindings now smooth (R6.6), with per-emitter state that is reset on restore.
   - `apply_bindings` now settles a smoothed value exactly once the remaining ease is within 1e-6. Before, values ended in denormal tails (emitter rates of 1.9e-29, emissives of 1.7e-30).
   - Still open, and documented in CORE_STATUS §2: no sample actor rig (the actors use a one-joint placeholder), no `.traps` files, and `--recover` restarts the chapter instead of replaying (it was cut in MECHANIC 11.16).
   - The benchmark p99 was re-measured (see the performance section).

4. **Allocations.** The steady state was allocating 18–24 times per frame. There were two sources:
   - Game rebuilt its `UiInput` from scratch every frame. Game now keeps it, keeps the list capacities, rebuilds notebook lines in place, and assigns strings instead of constructing them.
   - `resolve_hour_field` built a default `HourParams`, which owns strings, on every call.

   It is now under 0.1 per frame. `st_sim --bench` reports the count itself through a counting operator new in st_sim; that counter is disabled under ASan, where it had caused an alloc-dealloc-mismatch report.

5. **Cleanup:** I removed the unused `World::next_serial()`, the dead const overload `World::fire_hold() const`, and an empty dead branch in `meet_flames`. I also added a `make -C native sim-asan` target, which builds `st_sim_asan`.

6. **Build hygiene.** One stale object in the shared native/build caused a gcc17 segfault in `World::init_flames`: a gcc17 `st_world.o` had been compiled while I was editing `st_world.h`, so it carried a newer timestamp than the header. I touched `st_world.h`, `st_game.h`, `st_platform.h` and `st_ui.h` so every configuration rebuilds them. I ran the final gate in a private `BUILD=/tmp/sunturn-core/integrator` and deleted that directory afterwards.

7. **Slice frames.** I regenerated the 14 files in Content/Sunturn/Data/slice. They changed for two reasons: the kneel now starts one frame earlier because the Strike acts on press, and emitter smoothing changes the particle lists. Two runs are byte-identical to each other and to the committed files. Every CORE_DELTA 6.3 expectation in the solution script still passes. Lale stands at x 6.03.

## Decisions on M3's departures from CORE_ARCHITECTURE §6

- **Virtual `PlayerBody` in a `unique_ptr`: kept.** It is the seam the action layer needs (DIRECTOR_NOTES §10). §6 now allows it alongside WorldQuery, RuleHost and SymbolResolver; the cost is one virtual call per sub-step.
- **Chapter and World held by `unique_ptr` in GameImpl: kept.** The load is transactional: the new pair is built completely and replaces the old one only when both succeed, so a failed load keeps the previous chapter. The World's `const Chapter*` also stays valid without a move. §6 now records this reasoning.
- **Mode words interned into Game's copy of the chapter: fixed in code.** `load_chapter_json` now interns the state words of Lokum, Lale and items itself, so the Chapter is immutable after load.
- **The action-layer seam is intact:** `PlayerBody`, the step slots 4a–4d, `Game::request_hold`, `Game::set_body_factory` and `FrameView::feedback` are unchanged and documented in CORE_STATUS §7.

## Gate lines I ran, with the results I read

- **Gate:** `nice -n 5 make -C native BUILD=/tmp/sunturn-core/integrator JOBS=2 test` passed:
  - lint self-test 50/50; lint 76 files, 0 findings
  - 40 core headers compile on their own
  - 280 tests, 0 failed, in each of gcc17, gcc20, clang17, clang20, asan and libcxx
  - An earlier run in the shared native/build (gcc17) segfaulted on the stale object described in item 6; gcc20 passed 280 in that run.
- **Solve:** `st_sim --data Sunturn/Content/Sunturn/Data --solve-all` (private build, then again on the rebuilt native/build/st_sim):
  - PASS calibration (4.3 s of play, 259 frames)
  - PASS sandbox (177.6 s, 10656 frames)
  - PASS sandbox_hour (125.8 s, 7546 frames)
- **Data checks:**
  - `--check-data`: 36 files checked, 0 with errors
  - `--check-clips`: 0 missing
  - `--validate`: sandbox_hour 0 errors / 1 warning (V14); sandbox 0 errors / 1 warning; calibration 0 / 0
- **Slice:** `--chapter sandbox_hour --solve --dump-dir … --layers both --debug-anchors`, run twice: 14 files each, identical to each other and to the committed slice.
- **Soak under ASan + UBSan:**
  - `st_sim_asan --soak 600 --seed 1..4 --recover` on sandbox, sandbox_hour and calibration: 12 runs, 120 simulated minutes, invariants held every frame, recovery PASS, no sanitizer report. This ran on the build from just before the last two allocation fixes.
  - Confirmation on the final code: `--soak 300 --seed 7` and `--seed 8` on all three chapters, all clean.
- **Schemas:** `make -C native schemas`: the tail I read showed "ok".
- **Lint:** `python3 native/lint_core.py`: 76 files, 0 findings.

## Performance

`st_sim --bench 3000`, gcc20 -O2; one frame = update(1/60 s) + frame(); budget 500 µs. Numbers after the fixes:

| Chapter | median | p99 | heap allocations per frame |
|---|---|---|---|
| sandbox_hour | 72.4 µs | 141–174 µs | 0.07 (205 in 102 of 3000 frames) |
| sandbox | 92–95 µs | 159–197 µs | 0.05 (162 in 9 frames) |
| calibration | 19 µs | 38–43 µs | 0.01 (28 in 1 frame) |

- Before the fixes there were 18–24 allocations per frame.
- What remains is one-shot `AudioCmd::sound` ids longer than 15 bytes (footsteps) and rare transitions.
- p99 jumps to about 4 ms whenever the machine's load average is 8–10. That is scheduling noise from the other agents; the medians do not move.

## What I saw in the dumps and pictures

- **Slice frames:**
  - foil (20:00): Lokum's pool and lamp 158 are quiet, with no motes.
  - t1 (12:00): Lokum shows Dawn (band 2) and is not quiet, with 20 motes; lamp 3 is quiet.
  - t4: Lokum Noon (band 3), lamp 1 Dawn (2), lamp 4 Evening (6); 56 motes, 3 pool lights, 2 tinted glass dynamics.
  - The `_l1` variants drop the motes, tints and pool lights. There are 32 debug anchors.
  - Puppets: Lale and Lokum on the 17-joint `stick` rig with 19 parts near the root; the actors on `sbx_cat`, a one-joint placeholder.
- **UI pictures** (rasterised with pipeline/ui/raster.py from my own script dumps):
  - At a lamp with a lit taper: the "J" ring and the flame icon.
  - Holding the Cap: a "K" ring with a filling progress arc and the put-out icon.
- **Not explained:** the dump taken right after "goto lokum" while he was already lit showed no prompt at all. I did not investigate.
- **No previz render:** pipeline/previz/render_frame.py does not exist (only pipeline/previz/kf1/), so I rendered no slice frame with Blender.

## Documents

- **docs/CORE_STATUS.md (new)** covers:
  - what works and what is deliberately not done
  - the shell call sequence
  - every FrameView field and what the shell must do with it
  - joints in stable order: `stick` with all 17 names and parents, `sbx_cat`, and `lale_draft` (not wired yet)
  - the full input table, including the buttons that exist but are unused until M3b
  - the hold and the body factory
  - pending shell items: fonts, `HandLale` font index = 3, pointer fields, the pad B / X / keyboard N mapping, feedback, atomic saves
  - measurements, exact commands, how to add a chapter, the Blender previz
  - **"What M3b needs"** (10 items): the PlatformBody plug, step slots 4b–4d, chapter collision data, the validator's stand set, route-bot solution scripts, the walk/run modifier (`BodyIntent::walk = !hurry` is the opposite of ACTION 2.2's "Shift walks"), the pole as an item, karaltılar, tests, an MSVC round
  - a Turkish summary
- **docs/CORE_ARCHITECTURE.md:** step 1 / 6 / 10 texts, the kindle serial formula, the shell tick inputs, §6 (the departure decisions and the measured allocations).
- **docs/DATA_FORMATS.md:** §5.12 inputs as implemented and R3.1, the §8 runner (put_out uses the Cap), bench and sim-asan, appendix B items 28–31.
- **native/INTEGRATION_NOTES.md:** a new INTEGRATOR entry.

## Not verified, and remaining risks

- **MSVC is not run** on any of tonight's code or on the final M3. New std usage tonight: `std::size` with `<iterator>` in st_chapter_load.cpp, an `initializer_list` of `std::string*`, a nested `vector<vector<BindState>>`. Nothing was seen in Unreal.
- **Possible false positive in the new V11 warning:** it treats a constant `open_if` as an hour gate. No data has one.
- **The Cap distance rule uses a flat x/z distance for lamps** and full 3D distance for Lokum.
- **The pole's unconditional cap is M3b's,** because there is no pole item yet.
- **Other agents' objects in the shared native/build may be stale** from the overlapping builds. The headers I touched force the rebuild.
- **I did not touch the feel lab's files.** Their changes in Shell/Demo and native/demo are in the working tree.

## Files

- Core: /home/user/myfirst2dgame/Sunturn/Source/Sunturn/Core/
  - st_world.cpp, st_world.h, st_world_hour.cpp, st_world_frame.cpp
  - st_game.cpp, st_game.h, st_platform.h
  - st_ui.h, st_ui.cpp, st_ui_menus.cpp
  - st_bind.cpp, st_hourlight.cpp, st_chapter_load.cpp, st_validate.cpp
- Native:
  - /home/user/myfirst2dgame/native/sim/st_sim.cpp (uncommitted)
  - /home/user/myfirst2dgame/native/sim/st_sol.h
  - /home/user/myfirst2dgame/native/Makefile
  - /home/user/myfirst2dgame/native/tests/test_world.cpp
  - /home/user/myfirst2dgame/native/tests/test_validate.cpp
  - /home/user/myfirst2dgame/native/tests/test_ui.cpp
  - /home/user/myfirst2dgame/native/INTEGRATION_NOTES.md
- Data:
  - /home/user/myfirst2dgame/Sunturn/Content/Sunturn/Data/loc/tr.json
  - /home/user/myfirst2dgame/Sunturn/Content/Sunturn/Data/slice/*.json
- Docs:
  - /home/user/myfirst2dgame/docs/CORE_STATUS.md
  - /home/user/myfirst2dgame/docs/CORE_ARCHITECTURE.md
  - /home/user/myfirst2dgame/docs/DATA_FORMATS.md
