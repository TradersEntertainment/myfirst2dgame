# Report: core:architect (core workflow)

## Core architect: result

The architecture is in place and the whole tree builds and passes. `make -C /home/user/myfirst2dgame/native test` runs lint and the tests in all 6 configurations (gcc17, gcc20, clang17, clang20, ASan+UBSan, clang with libc++): 41 tests in each, 0 failures, plus a check that each of the 37 core headers compiles on its own. Everything else (chapter loader, expression engine, rules, sky, puppets, world, UI) is a stub that compiles and returns safe defaults. No chapter can be loaded or played yet: `st_sim --solve` fails by design until M1 and M3 implement their modules.

On the user's request (very good visuals in UE5): the per-frame view carries the full lighting state for Unreal to apply. That is sun/moon direction, lux and colour, sky tints, height and volumetric fog, clouds, stars, aurora, wind, exposure, colour grade, bloom, vignette and grain. It also carries depth of field, local lights in candela and emissive strength. All of it is driven by smooth mood keyframes over the hour, so turning time never pops.

### Commands that pass (all run here)
- `make -C native test`: lint (with its 50-case self-test), the header check, then 6 configurations. Clean build about 1m40 on the loaded machine; incremental about 2 s.
- `make -C native sim`: builds `native/build/st_sim` and checks 13 data files (strict JSON and solution-script syntax): 0 errors.
- `make -C native schemas`: every data file validates against `pipeline/schemas/*.schema.json`.
- `make -C native lint`: 0 findings on 65 core files.
- `python3 native/tools/puzzle_reference.py`: a separate Python version of the sun, shadow and beam formulas. It confirms the sandbox sundial works at 06:25–06:38 and the beam (mirror steps 3 and 2) at 06:20–06:39.
- `make -C native solve`: exists but fails until M1/M3 land.
- I installed `libc++-18-dev`, `libc++abi-18-dev` and `libclang-rt-18-dev` with apt. Without them the Makefile falls back to g++ for ASan and skips the libc++ configuration; `make configs` shows what will run.

### Module and ownership table
Full table is in `docs/CORE_ARCHITECTURE.md` §10. All core files are in `Sunturn/Source/Sunturn/Core/`.

| Owner | Files | State |
|---|---|---|
| ARCH | `st_math`, `st_coords`, `st_str`, `st_rng`, `st_log`, `st_json`, `st_curve`, `st_frame_dump` (.h/.cpp); `st_types.h`, `st_platform.h`, `st_frame.h` | implemented and tested |
| ARCH | `native/Makefile`, `lint_core.py`, `tests/st_test.h` + 7 test files, `tools/*`, both docs, sample data, `pipeline/schemas/` | done |
| M1 | `st_expr`, `st_chapter.h` + `st_chapter_load.cpp`, `st_catalog`, `st_rules`, `st_bind`, `st_puzzle`, `st_validate` | stubs; name tables and lookup helpers already final |
| M2 | `st_mood` (field table final), `st_sky`, `st_rig`, `st_anim` | stubs |
| M3 | `st_rail`, `st_player.h`, `st_companion.h`, `st_actors.h`, `st_props.h`, `st_items.h`, `st_camera`, `st_audio.h`, `st_particles`, `st_world`, `st_game`, `native/sim/st_sim.cpp` | stubs; the default camera, data check and script parser already work |
| M4 | `st_ui` (draw helpers work), `st_text`, `st_loc`, `st_save`, `pipeline/ui/` rasteriser | stubs |

### Contracts other teams depend on
- **Lale's clips** (`player_clip_names`):
  - Movement: idle, idle_hum, idle_look, walk, hurry, turn, start, stop, hop.
  - Carrying: carry_idle, carry_walk, carry_hurry, carry2_idle, carry2_walk.
  - Hands: reach, reach_low, reach_high, pick_up, put_down, give, push, pull_hold, crank.
  - Astrolabe: astrolabe_raise, astrolabe_hold, astrolabe_turn, astrolabe_lower.
  - Traversal and rides: stairs_up, stairs_down, ladder, door_enter, sit, ride_stand, ride_sit.
  - Gestures: call, point, light_taper, wave, nod, shake_head, cheer, paint.
- **Lokum's clips** (`companion_clip_names`): idle, walk, trot, turn, hide, hidden, unhide, crane, sleep, wake, stretch, sit, push, pack_ride, hop_off, ride_sit, light_offer.
- **Clip rules:** a cold variant is looked up as `<name>_cold` first, then `<name>`. A missing clip falls back to `idle`.
- **Clip events:** footstep_l, footstep_r, land, contact, chime, ratchet, bell, call.
- **Sockets:** hand_r, hand_l, back, head_top, lantern, hip. **Part set:** `hat` with variants `straw` and `cold`.
- **Coordinate conversions:** `st_coords.h` is the only place they live, tested against the matrix form. Unreal: position = 100·(x, −z, y), quaternion (x, −z, y, w). Blender: quaternion (−x, −z, −y, w).
- **Sun path formula** is frozen in DATA_FORMATS §3.4; the shadow and beam puzzles depend on it.
- **Per-frame view (`FrameView`):** every field is listed with units and consumers in CORE_ARCHITECTURE §4. Repeated strings are indices into an append-only name table; dynamic things have stable ids; puppet parts are one flat list. The JSON dump formats are in DATA_FORMATS §9.
- **Data formats:** all in DATA_FORMATS, including the two-page rules reference: 33 expression functions, 52 actions, 4 puzzle evaluators.
- **Solution scripts:** `chapter, seed, hour, walk … until, goto, press, hold, turn_to, wait, wait_until, expect, dump, teleport, end`.
- **Save file** JSON shape: DATA_FORMATS §7.

### Design changes found by walking the six v1 chapters (now in the format)
The walk-throughs are in Appendix A of DATA_FORMATS. They forced these additions:
- A writable `lokum.flame` variable and a `start.lokum_flame` setting (the prologue needs Lokum's candle unlit at start).
- Automatic `<ride>.progress` and `<ride>.active` variables (set pieces during rides).
- New actions `credits` and `journal open`, a `locked()` function, and `add … mod` for stepped mirrors and lens angles.
- `hold: max` on computed variables (the incense ember only moves forward).
- `do_hold` on press interactables (long/short shutter rhythm).
- `needs_if` reused for hour-dependent use (lamps that only catch at dusk).

### Design risks for the director
1. MSVC with warnings-as-errors may still reject code that g++, clang and libc++ accept. Lint plus 6 configurations reduce this but cannot remove it.
2. Every shadow and beam puzzle constant depends on the frozen sun formula. If M2 deviates, chapter numbers move; M2 must match `puzzle_reference.py`.
3. Choosing branches at rail junctions by input direction ("up" also means "away from the camera") needs tuning on the owner's machine.
4. The softlock check is only partly static; the random-input soak covers the rest. Authors must latch puzzle results into variables, as all the walk-throughs do.
5. Checkpoints are only taken between action lists, never mid-cutscene.
6. The text-width fallback differs from the real fonts; the shell should supply its own text measurement and layouts need slack.
7. The 0.5 ms per-frame budget is unmeasured until M3 lands; `st_sim --bench` is requested.
8. Carrying one item at a time makes multi-item puzzles (marionettes, seals) walk-heavy.

### Notes
- Another agent created `Data/probe.json` and is already writing Shell files against these headers. Some of my core files show as modified against an earlier commit, so the main session committed mid-task. I ran no git commands that change state.
- `audio.json` lists only `tmp_*` sounds; the audio team's real catalogue must keep the same schema.

### Key files
- /home/user/myfirst2dgame/docs/CORE_ARCHITECTURE.md
- /home/user/myfirst2dgame/docs/DATA_FORMATS.md
- /home/user/myfirst2dgame/native/INTEGRATION_NOTES.md
- /home/user/myfirst2dgame/native/Makefile
- /home/user/myfirst2dgame/native/lint_core.py
- /home/user/myfirst2dgame/native/tests/
- /home/user/myfirst2dgame/native/sim/st_sim.cpp
- /home/user/myfirst2dgame/native/tools/
- /home/user/myfirst2dgame/Sunturn/Source/Sunturn/Core/ (37 headers, 29 .cpp)
- /home/user/myfirst2dgame/Sunturn/Content/Sunturn/Data/ (`chapters/sandbox.json`, `chapters/calibration.json`, `solutions/*.sol`, `game.json`, `assets.json`, `audio.json`, `sky_presets.json`, `loc/{tr,en}.json`, `rigs/stick.json`, `clips/stick.json`)
- /home/user/myfirst2dgame/pipeline/schemas/ (8 schemas)
