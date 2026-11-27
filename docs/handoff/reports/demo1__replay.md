# Report: the engine plays the scripted play-through — replay of the light maquette (single agent, 2026-11-27)

**Director's verification (same night, after the agent finished):**
- `nice -n 10 make -C native/demo test JOBS=2`: lint self-test 50/50; in each of gcc17, gcc20, clang17, clang20,
  asan: `PASS: 29 tests, 517 checks, 0 failures`, `replay PASS: 7 tests, 275 checks, 0 failures`,
  `play-through: … identical to playthrough.txt`, `replay record: identical to
  Content/Sunturn/Data/probe_demo_replay.txt`; `demo: all configurations passed`.
- `bash native/mock_compile.sh`: `uht_lint: 0 error(s), 10 warning(s)`, `mock_compile: all passed`.
- Nothing of this has run in the real engine yet: PC round 8 (`docs/handoff/briefs/demo1_pc_round8.md`).

The agent's report follows, unchanged.

---

## Report: maquette replay (brief docs/handoff/briefs/demo1_replay.md)

The engine can now play the light maquette's scripted play-through by itself and check itself against it. On Linux the native gate is green in all five configurations, and every shell file passes its four mock-compile runs. **Nothing has run in Unreal yet**: that is what PC round 8 must prove.

Note: the director's "Snapshot of agents' work in progress" commits already contain most of my files. Still uncommitted: `SunturnDirector.h`, `SunturnDirectorDemo.cpp`, `SunturnProbeDemo.cpp`, `native/demo/README.md`, `docs/handoff/briefs/demo1_pc_round8.md`. I ran no git command that changes state.

### What I built, file by file

**Portable code (`Sunturn/Source/Sunturn/Shell/Demo/`)**
- **`st_demo_replay.h/.cpp`** (new):
- `parse_replay`: errors come back as `ReplayError{line, message}`; it accepts CRLF and a byte-order mark.
- `Replay::input_at(k)` (binary search over the runs) and `first_mark_at(at)`.
- `ReplayRecorder` writes a record; `replay_digest(Frame/Game)` computes the digest.
- `ReplayEventCheck` compares events and keeps the first 16 mismatches in a fixed array; `run_replay` plays a whole record.
- Nothing allocates per update (tested). Helpers sit in the named namespace `stdemo::replay_detail`, not an anonymous one, so Unreal's unity build cannot clash with the anonymous helpers of the other demo files.
- **`st_demo.h`, `st_demo_game.cpp`, `st_demo_rules.cpp`** (the Lokum prompt fix):
- New `Prompt::RekindleLokum` ("rekindle_lokum").
- E at a lit Lokum offers the rekindle when his hour differs from the sky's, and nothing when he is within `same_hour_h` (half a minute) of it. This works the same with the astrolabe raised.
- `do_tap` handles the rekindle like the kindle (the kindling beat, then a fresh flame at the sky's hour).

**Shell**
- **`SunturnProbe.h` / `SunturnProbeDemo.cpp`**:
- `UpdateDemo` is split into `ToDemoInput` + `StepDemo(dt, In)`.
- New calls `LoadDemoReplay`, `StartDemoReplay`, `StepDemoReplay(Input, bUseInput)`, `FinishDemoReplay`. They write the log lines `replay mark <name> digest <hex> expected <hex> OK|MISMATCH (after N updates)`, `replay event MISMATCH at update u (expected event #i): expected …, got …`, and `replay finished: n updates, m marks, events a/b matched, digest … expected … RESULT OK|FAILED`.
- In keys mode, any update whose levels differ from the record is logged.
- The prompt line now has a small English line under the Turkish one (`texts.prompts_en`).
- **`SunturnDirector.h/.cpp` / `SunturnDirectorDemo.cpp`**:
- New switches `-SunturnDemoReplay=<file>` (it also selects the maquette; plain file names only), `-SunturnDemoReplayKeys`, and `-SunturnDemoReplayDelay=<s>` (default 10 s before the replay starts).
- One recorded update per rendered frame, with the recorded dt; the player's input is ignored.
- At each mark the picture stands still for 1.5 s and is captured at 1.0 s through `shot showui`. The engine's `ScreenShotNNNNN.png` is found by checking which numbers were free before the request, then copied to `replay_<nn>_<mark>.png` beside it. Marks on the same update share one picture.
- After the last update it quits through the existing quit path, now `QuitThroughEngine()`, which `-SunturnShotQuit` and Esc also use.
- **`SunturnPlayerController.h/.cpp`**:
- Esc sets a flag that the director reads with `ConsumeEscape()`, then calls the same `QuitGame`.
- `PollInput` now reads all keys into locals. With replay keys on, the recorded levels replace them (A/D carries `move_x`, Tab, Shift, E, Q, wheel notches, and `ExtraTurn` stands in for the shoulders). The real mapping that follows is unchanged. `GetReplayKeysPolled()` lets the director confirm which update's levels were read.

**Native tools and tests (`native/demo/`)**
- `demo_script.h/.cpp` (new) holds the play-through, moved out of the tool and shared with the tests. It sets 10 marks: `sec0_start`, `street0_start`, `sec1_kindle_lokum`, `street1_lokum_settled`, `sec2_turn_the_sky`, `street2_sky_at_0700`, `sec3_carry_the_fire`, `street3_lamp3_keeps_1845`, `sec4_a_third_hour`, `street4_three_hours`.
- `demo_tool.cpp` gains `play --record <file>`.
- `test_replay.cpp` (new `replay_tests` binary) and new tests in `test_demo.cpp`: `r10_kindle_prompts`, and a check that every prompt has Turkish and English text.
- `Makefile`: new `replay` target. `test` now runs `replay_tests` and compares the record the tool writes with the committed one.
- `README.md` (new) documents the record format.
- `playthrough.txt` is regenerated: it shows the `[mark …]` tags, the line "prompt: E = rekindle_lokum", and the replay digest.
- `make_probe_demo.py` adds the `rekindle_lokum` text "E — Lokum'un fenerini yeniden yak", `prompts_en`, and help lines "… · Esc — çıkış" / "… · Esc quit". The garden and glow numbers are unchanged.

**Data and docs**
- `probe_demo.json` regenerated; `probe_demo_replay.txt` new (290 lines: 2339 updates, 10 marks, 71 events).
- `docs/KURULUM.md` §12: Esc quits (Turkish paragraph, table row, English summary).
- `docs/handoff/briefs/demo1_pc_round8.md`: the brief for the helper on the PC.

### The record format in ten lines
1. Plain text; `#` starts a comment to the end of the line; blank lines are ignored; updates are numbered from 0.
2. `sunturn_demo_replay 1` gives format and version.
3. `config defaults` means `default_config()`, which equals the probe_demo.json garden; `state start` is the authored start state.
4. `counts <updates> <marks> <events>` is checked against the end.
5. `in <n> <dt> <move_x> <turn_axis> <turn_notches> <buttons>` means the next n updates get this dt and input. Buttons are H, A, E, Q, or `-`.
6. `ev <update> <kind> <flame> <from> <index> <flag> <hour>` is an event in emission order (kind names such as `kindled`, `thing_changed`).
7. `mark <at> <name> <digest>` is a capture point after `at` updates (0 = the start).
8. `end <updates> <digest>` is the last line.
9. Floats are either a small integer or `x` plus 8 hex digits of the IEEE-754 bits (`x3c888889` = 1/60), so they read back exactly. Digests are 16 hex digits.
10. Digest: FNV-1a 64 over integers. Included: step count, sky hour and flame hours in thousandths of an hour, Lale's and Lokum's positions in millimetres, Lokum staying, taper state, each flame's exists/lit/serial, each thing's state and owner, guide ticks, hours alive, the three prompts. Light values, motes and the camera are left out, so PC light tuning does not break the record.

### Exact gate lines (run by me, output read)
`nice -n 10 make -C native/demo test JOBS=2`:
```
lint self-test: 50/50 passed
lint: 5 files, 0 findings
[gcc20|gcc17|clang17|clang20|asan] PASS: 29 tests, 517 checks, 0 failures
[...each config...] replay PASS: 7 tests, 275 checks, 0 failures
[...each config...] play-through: all four guide items, identical to playthrough.txt
[...each config...] replay record: identical to Content/Sunturn/Data/probe_demo_replay.txt
demo: all configurations passed (gcc17 gcc20 clang17 clang20 asan)
```
`replay_tests` checks:
- The record made in the test replays bit for bit: all 10 marks, 71/71 events, the final digest.
- It also does so on a used game reset with `set_state`, and with probe_demo.json's garden.
- The committed file equals what the play-through records now and replays.
- One flipped input fails at the first mark after it, with every mark before it OK. Two cases: E at the tin dropped; one walking update reversed.
- Truncated and corrupt records are refused with the right line number. A replay update allocates nothing.

`nice -n 10 bash native/mock_compile.sh`: every shell file PASS in all four runs, including:
```
SunturnDirector.cpp          PASS PASS PASS PASS  -
SunturnDirectorDemo.cpp      PASS PASS PASS PASS  -
SunturnPlayerController.cpp  PASS PASS PASS PASS  PASS
SunturnProbe.cpp             PASS PASS PASS PASS  -
SunturnProbeDemo.cpp         PASS PASS PASS PASS  -
uht_lint: 0 error(s), 10 warning(s)
mock_compile: all passed
```
The only lint lines that touch my files are `WARN [build-modules] SunturnProbeDemo.cpp:30: system header <string>` and `:32: <vector>`. They are not new: the same two warnings appear on the pre-change version (lines 25 and 26, checked on a copy of commit 5285800). The fact that the ProbeDemo lines moved is only because I added includes above them.

### What PC round 8 must prove
- **Run (a)**, direct input (`-SunturnDemo -SunturnDemoReplay=probe_demo_replay.txt`): all 10 marks OK, with digests `fc8e3c3ac0a577e1`, `21bc6982d28ef58b`, `9b079b1f1b529fd3`, `1eb47a5aebed42df`, `a94078ac4b25c0dc`, and `replay finished: 2339 updates, 10 marks, events 71/71 matched, … RESULT OK`.
- **Run (b)**, the same with `-SunturnDemoReplayKeys`: the same result and no `replay keys:` warnings.
- Five pictures (`a_00`, `a_03`, `a_05`, `a_07`, `a_09`) plus `b_09` go in `docs/handoff/pc_runs/2026-11-27/replay1/`, 1920x1080 JPEG q90. Two show the new rekindle prompt.
- On a MISMATCH the helper reports the first bad mark and the event lines around it, and fixes nothing.
- Then the round-6 tuning, reported only and not committed: `exposure_ev_night` 0.4 and `lamps.cd` 5, judged on re-shot `start`, `t0n`, `t3`.
- Esc quits.
- Facts for the Linux gate: Escape arrives, how the `shot` command numbers its files, the exit code, a `RequestExitWithStatus` declaration for later, the tick order.

### Determinism, and where the maquette did not match its play-through
- Nothing in `stdemo` reads the wall clock (I checked; nothing needed fixing). The shell passes the recorded dt, not the frame's delta time.
- The only mismatch with its own play-through is the reported prompt bug: at 32.53 s the script taps E at a lit Lokum while the old prompt said `kindle_lokum`. It now says `rekindle_lokum`.
- Because the prompt is part of the old `Game::digest`, the frame digest at the end of `playthrough.txt` changed from c11c4bb37f1d2a60 to ac69463c7858b247. That is expected.

### Least sure in the real engine
1. **Exit code.** `QuitGame` carries none, so a FAILED replay still exits 0; the log line is the result. `RequestExitWithStatus` is not in the facts table, so I did not use it.
2. **Capture naming.** I assume the engine writes `ScreenShot%05d.png` with a free number, and watch the 32 numbers after the first free one. If that guess is wrong, the shell logs "no new ScreenShot file" and the brief tells the helper to fall back to the newest `ScreenShot*.png` files in time order.
3. **Floats in the engine build.** If the Windows compiler rounds floats differently from Linux (for example a fast-math setting), a rounding edge or a discrete event could shift. Hours are compared within 0.001 h in the engine and positions are rounded to millimetres, but a false MISMATCH is possible.
4. **Keys path tick order.** It relies on `PlayerTick` running before the director's `Tick` (the existing prerequisite). If not, the replay waits a frame each time (counted and logged) rather than misstepping.
5. **MSVC on `st_demo_replay.cpp`.** Plain C++17 written to TECH_SPEC 4.1, but never compiled by MSVC.
6. **Pressing F5 during a replay** reloads the game and will make it FAIL; the brief does not ask for F5.
7. **The 10 s start delay** may be short on a fresh shader cache; `-SunturnDemoReplayDelay=25` is documented.
8. **Native test vs the round-6 lamp tuning.** The existing native config test compares probe_demo.json's garden with the compiled defaults using the full frame digest, which includes candela. If the 5 cd tuning were committed only in the json, that test would fail. The brief therefore tells the helper not to commit the json and to report the values instead.

Files:
- /home/user/myfirst2dgame/Sunturn/Source/Sunturn/Shell/Demo/st_demo_replay.h
- /home/user/myfirst2dgame/Sunturn/Source/Sunturn/Shell/Demo/st_demo_replay.cpp
- /home/user/myfirst2dgame/Sunturn/Source/Sunturn/Shell/Demo/st_demo.h
- /home/user/myfirst2dgame/Sunturn/Source/Sunturn/Shell/Demo/st_demo_game.cpp
- /home/user/myfirst2dgame/Sunturn/Source/Sunturn/Shell/Demo/st_demo_rules.cpp
- /home/user/myfirst2dgame/Sunturn/Source/Sunturn/Shell/SunturnProbe.h
- /home/user/myfirst2dgame/Sunturn/Source/Sunturn/Shell/SunturnProbeDemo.cpp
- /home/user/myfirst2dgame/Sunturn/Source/Sunturn/Shell/SunturnDirector.h
- /home/user/myfirst2dgame/Sunturn/Source/Sunturn/Shell/SunturnDirector.cpp
- /home/user/myfirst2dgame/Sunturn/Source/Sunturn/Shell/SunturnDirectorDemo.cpp
- /home/user/myfirst2dgame/Sunturn/Source/Sunturn/Shell/SunturnPlayerController.h
- /home/user/myfirst2dgame/Sunturn/Source/Sunturn/Shell/SunturnPlayerController.cpp
- /home/user/myfirst2dgame/native/demo/demo_script.h
- /home/user/myfirst2dgame/native/demo/demo_script.cpp
- /home/user/myfirst2dgame/native/demo/demo_tool.cpp
- /home/user/myfirst2dgame/native/demo/test_replay.cpp
- /home/user/myfirst2dgame/native/demo/test_demo.cpp
- /home/user/myfirst2dgame/native/demo/Makefile
- /home/user/myfirst2dgame/native/demo/README.md
- /home/user/myfirst2dgame/native/demo/make_probe_demo.py
- /home/user/myfirst2dgame/native/demo/playthrough.txt
- /home/user/myfirst2dgame/Sunturn/Content/Sunturn/Data/probe_demo.json
- /home/user/myfirst2dgame/Sunturn/Content/Sunturn/Data/probe_demo_replay.txt
- /home/user/myfirst2dgame/docs/KURULUM.md
- /home/user/myfirst2dgame/docs/handoff/briefs/demo1_pc_round8.md
