# Report: feel lab phases 0 and A — builder "lab-strip" (workflow sunturn-feel-lab-0A, 2026-11-27), unchanged

ENGINEER 3: THE FEEL LAB STRIP, PHASE A (demo side) AND THE RUMBLE PAGE AS A MODE. REPORT

The owner can now hold the body in their hands. Hisset.bat opens a white strip that has every element of zone 1. A scripted play-through uses every phase A verb, replays bit for bit natively, and has a record the engine can replay with digest checks at 17 marks. The owner's session is recorded to Saved/ and can be replayed natively byte for byte. Every Linux gate is green; the exact lines are in section 5. Nothing has run in Unreal.

== 1. WHAT I BUILT, FILE BY FILE ==

Portable code (TECH_SPEC 4.1; lint_core clean; helpers live in the named namespace stdemo::lab_detail):

- Sunturn/Source/Sunturn/Shell/Demo/st_feel_lab.h and st_feel_lab.cpp (new, namespace stdemo):
  - **Strip and collision.**
    - `Strip` / `StripBlock` / `default_strip()`.
    - `build_strip_collision()`: the outline of the solid blocks with shared edges removed, so floors have no seams (tested by running across the joints), plus the void box.
    - `read_probe_feel` / `read_probe_feel_value`: the "collision" key goes through `st::parse_collision`; unknown keys in "lab" are errors.
    - `collision_equal`, `strip_equal`, `collision_hash`.
  - **`FeelLab`, the update loop around `st::step_body`.**
    - Fixed 1/120 s steps from any frame dt, capped at 30 steps per frame.
    - Press edges are latched to the first step a frame runs, or to the next frame's first step if this frame runs none.
  - **Keys.**
    - Keys 1-3 select presets through `st::parse_feel` with the feel.json text. They are blind: the screen only shows "ayar değişti"; the preset name goes to the log.
    - F5 (`reload_feel`) keeps the old numbers on a bad file.
    - E / pad B returns her to the start with `st::place_body`, only while grounded.
    - The rumble page is a mode: while it is open the body gets neutral input. T toggles it; arrows navigate; Enter or jump plays; Up plays all; Down cycles the floor. These follow engineer 2's suggested wiring.
  - **Mannequin.**
    - Tier 0 blocked poses: idle, walk, run, skid, rise/apex/fall (blended by vy), land light/hard (with the 2.3 pelvis drop carried by the knees), roll, mantle, void cut.
    - One soft spring-chain coat tail (4 links, deterministic, stepped per body step).
    - A 1.8 m pole with a brass hood.
    - All 18 parts are engine shapes. Their base is the shape's bottom; their roll is about Z.
  - **Camera.** TECH_SPEC 8: 21 m, FOV 24.7, 2.6 m above the path, aimed 1.9 m above it, f/1.4 on a 64 mm sensor, critically damped over 0.6 s. ACTION 6.3: look-ahead 1.0 m walking / 2.0 m running, re-centres on landing, never follows the arc. Up / d-pad up switches to 15 m (only while the page is closed). `project()` maps a point to the 1920x1080 canvas.
  - **F1 overlay lines.** Step, phase, pose, feet, velocity, body box, support, last landing class and speed against the hard threshold, every timer (jump and strike buffers, recovery, phase step, air steps with arc / locked / cut, ceiling grace, down, stored momentum, turn skid, safe steps), derived g_up / g_cut / v0, camera, short measures, and every tunable (`append_feel_body_lines`).
  - **`LabMeasures`.** The phase A measures of the brief's "Records and measures".
  - **Records, `sunturn_feel_replay 1`.**
    - `FeelRecorder`, `parse_feel_record`, and `FeelReplay` (step by step for the engine, whole for native).
    - `lab_digest` rounds to mm, mm/s and 1/10000 so another compiler's float rounding does not trip it; `lab_exact_digest` is bit for bit.
    - A record holds one input per body step (run-length encoded), events, retunes for presets and F5, and marks. A live session adds an automatic mark every 10 s.
    - It reuses the replay format's code: `ReplayMark`, `ReplayError`, the float / hex / name / token helpers, the same comment, CRLF and BOM rules, and the same line grammar.

Shell (the smallest edits; HUD unchanged; player controller and SunturnFrame.h unchanged):

- **SunturnProbe.h** gains:
  - the include;
  - `IsFeelLab()` and `GetFeelReplayNextInput()`;
  - eight private methods;
  - lab members: the lab, the session recorder, path, autosave state, the replay record and replayer, texts, help and looks.
- **SunturnProbeDemo.cpp**:
  - Branches at the top of the existing entry points: LoadDemo (`"demo": "feel_lab"`), UpdateDemo, BuildDemoUi, LoadDemoReplay, StartDemoReplay, StepDemoReplay (including the keys-path diff log), GetDemoReplayMarkName, FinishDemoReplay (same log lines as the garden, plus the measures).
  - The appended lab section:
    - loads probe_feel.json and feel.json; F5 reloads both and keeps the body;
    - logs every non-footstep body event as "lab Xs: ...", "rumble page: <name>", camera switches and preset keys;
    - draws the sky, camera, statics and mannequin dynamics;
    - writes the session record to `Saved/SunturnFeel_<FDateTime::Now()>.txt` every 10 s and on F5;
    - draws the HUD: title, "not the game" line, recording dot, replay notice, the "setting changed" flash, the zone 2/3 notice, the rumble page panel, the F1 panel on the right with the body box projected in brass lines, notices, and help.
- **SunturnDirectorDemo.cpp**: `ToFeelReplayKeys`, and `HandOverReplayKeys` hands a lab step's levels to the controller.

native/demo:

- **Makefile** (additive):
  - st_feel.cpp and st_body.cpp join CORE_SRC;
  - new `feel_tests` and `feel_tool` targets;
  - run-$(config) also runs the feel tests and checks the play-through text, the committed record (equal and replaying byte for byte) and probe_feel.json against the tool;
  - new targets `feel_playthrough`, `probe_feel`, `feel_previews`.
- **feel_script.h/.cpp**: the scripted play-through, driven only through LabInput at 60 fps (2 steps a frame).
- **feel_tool.cpp**:
  - `play [--record]`;
  - `replay <file>`: checks marks, events and the end digest, writes the record again and compares it byte for byte, prints the measures;
  - `probe-json`, `dump-strip`, `dump-route`, `dump-arcs`, `dump-landings`.
- **test_feel_lab.cpp**: 16 tests, 111 checks, including no allocation per frame.
- **feel_playthrough_A.txt**.
- **draw_feel.py** (pillow).
- **README.md**: rows for these files and the record format.

Data, docs and previews:

- Sunturn/Content/Sunturn/Data/probe_feel.json, written by `feel_tool probe-json`; a test keeps them identical.
- Sunturn/Content/Sunturn/Data/feel_playthrough_A_replay.txt (5394 steps, 17 marks, 114 events, 3 retunes). This file was not in my list, but the engine replay needs it in Data/.
- Sunturn/Hisset.bat: ASCII, CRLF, Oyna.bat's engine discovery, the two Turkish lines plus an English pair.
- docs/KURULUM.md §13 (Turkish first, with an English paragraph).
- docs/SHELL_PROBE_STATUS.md §10.
- docs/handoff/briefs/feel_lab_pc_roundA.md.
- previews/feel_lab/strip.png, arcs.png, landings.png, route.png.

== 2. THE STRIP IN TEN LINES ==

1. The play plane is z = 0. The west end wall stands at x 29.0-29.6. Floor A (y 0) runs x 29.6-33.6; the start is feet at (30.4, 0).
2. The 0.6 m wall is x 33.6-34.0. A running jump clears it; a standing jump mantles it (apex 0.5, lip 0.1 above).
3. Floor A continues; the garden steps are 3 x 0.18 m at x 35.2/35.45/35.7 (treads 0.25 m), walked up by step_up 0.20. The terrace is at 0.54.
4. The 1.2 m ledge leads to platform P (y 1.74, x 37.0-38.6). A running jump from the terrace peaks 0.25 m below the lip, so it mantles.
5. The 2.4 m gap is x 38.6-41.0, over a lower path at y -0.46. A fall into it is a 2.2 m drop and counts as a "gap fall".
6. F (x 41.0-42.2) is a 0.24 m slab at 1.74 with 1.96 m of clearance under it, so the lower path continues east. Its east edge is the 2.2 m drop, with 3.6 m of floor to roll out.
7. S (0.6 m, y 0.14, x 45.8-47.0) and H (y 1.14, x 47.0-48.0; a 1.0 m mantle from S). The 1.6 m drop is at x 48.0, with 3.4 m of floor before the void.
8. The safe foothold (a paler slab) is x 50.2-51.4, then the void channel at x 51.4-52.4: 5.5 m deep, void box y -6 to -0.6.
9. Zones 2 (x 52.4-75) and 3 (75-93) are flat floor with white set dressing behind the plane only (6 posts, 4 bollards, 4 houses, 2 door-lamp posts). The HUD says "Bölge 2/3: bu aşamada yapılmadı". East wall at x 93.
10. Zone 1 is 22.8 m, not the brief's 15 m. Each drop needs about 2 m of flight plus about 1 m of roll, and the start needs room to run, stop and turn. My first layout let a roll off H carry her into the void and stopped the roll off F against S; the landings diagram showed both, so I moved S, H, the foothold and the void east. All tops are safe ground except the 0.6 wall top and the two step treads.

== 3. THE PLAY-THROUGH IN TEN LINES (native/demo/feel_playthrough_A.txt, 17 marks) ==

1. sec1, run, stop and turn: 0 to 3.60 m/s in 14 steps; stop in 14 steps with a 0.100 m skid; one turn skid; walk (Shift) at 1.40 m/s.
2. sec2, jumps on the floor: a tap peaks at 0.350 m; a held standing jump at 0.500; the standstill assist leaves at 2.50 m/s; held down keeps 3.60 m/s for 16 steps.
3. sec3: a standing jump mantles the 0.6 m wall, then she walks down and up the steps to the terrace (feet y 0.54).
4. sec4: a running jump from the terrace mantles the 1.2 m ledge (43 steps).
5. sec5: walking off P into the gap is a 2.2 m drop, hard at 9.50 m/s (gap fall 1). sec6: under F, a head bump with ceiling grace and a corner correction.
6. sec7: E returns her to the start; a running jump over the wall, up the steps at a run, mantle again. sec8: a running jump from x 38.51 lands on F at 41.09 (gap crossing 1).
7. sec9: running off F with the stick forward rolls at 9.50 m/s and rolls the full 1.03 m. sec10: the S mantle is jump-cancelled at mantle step 24. sec11: a running jump mantles H; walking off H is hard at 8.49 m/s.
8. sec12: walking into the void cuts her back in 30 steps to the foothold (x 51.18). sec13: a coyote jump 8 steps after walking off the edge clears the void. sec14: a jump buffered in the air fires on the landing step.
9. sec15, the presets, measured on flat floor:

   | key | run-up to 3.6 m/s | length | apex |
   |---|---|---|---|
   | 2 | 18 steps | 2.28 m | 0.95 m at step 42 |
   | 3 | 14 steps | 2.82 m | 0.95 m at step 52 |
   | 1 | 14 steps | 2.58 m | 0.95 m at step 46 (±1, sampled per frame) |

10. Measures: 44.95 s played (5394 steps), standing still 6.54 s; first move 0.50 s, first jump 3.27 s, first landing 3.64 s.
    - Jumps: 18 jumps, 1 coyote jump, 6 walk-offs; take-off latency at most 0 steps.
    - Landings light / hard / roll: 15 / 2 / 1, fastest 9.50 m/s. Mantles 5 (1 cancelled), rolls 1.
    - Gap falls 1 (gate: at most 2), crossings 1, void cuts 1, returns 1.
    - Presses: keyboard 20, pad 0. Retunes: 3.
    - Time per preset: base 38.28 s, preset 1 2.47 s, preset 2 2.23 s, preset 3 1.97 s.
    - Motor levels of the events: none (the mixer is phase B).
    - "every phase A verb seen: yes"; lab digest 013e773089fb6a1f.

== 4. WHAT I SAW IN EACH DIAGRAM (opened with Read after the last render) ==

- **strip.png.**
  - Zone 1 shows the blocks with the collision drawn over them: green safe floors, blue-grey floors and ceilings that are not safe, red walls.
  - The step risers sit at 0.18, 0.36 and 0.54. F's underside is a blue ceiling. The void is a dark hatched channel between red walls.
  - Dimension lines are drawn for the 0.6 m wall, the steps, the 1.2 m ledge, the 2.4 m gap, the 2.2 m and 1.6 m drops, and the safe foothold.
  - The whole-strip panel shows the dressing outlined behind the plane, with zone boundaries at 29.6, 52.4 and 75.
  - Fixed along the way: empty space above the view, hatch lines escaping the void, the legend overlapping the foothold label, and the steps label.
- **arcs.png.** The three presets' running jumps are drawn every step. All peak at 0.950 m, at steps 47, 42 and 52. Lengths are 2.55, 2.25 and 2.82 m; 85, 75 and 94 steps in the air. Fixed: the dump labelled the press step 0 instead of 1, and the legend overlapped the axis.
- **landings.png.**
  - Walking off P (2.2 m): hard, 9.50 m/s. Running off F with the stick forward: roll, 9.50, and the roll stops well before S. Walking off H (1.6 m): hard, 8.49. Running off H: roll, 8.49, stopping before the foothold.
  - The flat-floor running jump: light, 6.54 m/s.
  - The first render showed the roll off H ending at the void edge and the roll off F blocked by S. That led to the layout change in section 2, line 10; I re-rendered and re-checked.
- **route.png.** Two panels: zone 1, and zone 2's floor. The feet trace is coloured by section, with ringed section numbers stacked where sections begin at the same place (0, 1, 2 and 7 at the start; 5 and 8 on P). The E return is dashed. The head-bump spikes appear under F, the void-cut hook at the channel, the coyote arc over it, and the buffered double jump and the three preset arcs in zone 2.

== 5. GATE LINES AND OUTPUT (all run after my last edit; output read) ==

- `nice -n 10 make -C /home/user/myfirst2dgame/native/demo test JOBS=2` exited 0.
  - "lint self-test: 50/50 passed", "lint: 9 files, 0 findings".
  - In each of gcc17, gcc20, clang17, clang20 and asan:
    - "PASS: 29 tests, 517 checks, 0 failures"
    - "replay PASS: 7 tests, 275 checks, 0 failures"
    - "rumble page: 11 tests, 5457 checks, 0 failed"
    - "play-through: all four guide items, identical to playthrough.txt"
    - "replay record: identical to Content/Sunturn/Data/probe_demo_replay.txt"
    - "feel lab PASS: 16 tests, 111 checks, 0 failures"
    - "feel play-through: every phase A verb, identical to feel_playthrough_A.txt"
    - "feel record: identical to Content/Sunturn/Data/feel_playthrough_A_replay.txt, replays byte for byte"
    - "probe_feel.json: identical to what feel_tool writes"
  - "demo: all configurations passed (gcc17 gcc20 clang17 clang20 asan)".
  - The garden is unchanged: `git diff HEAD` is empty for playthrough.txt, probe_demo_replay.txt, probe_demo.json and the garden's tests and script.
- `nice -n 5 make -C /home/user/myfirst2dgame/native JOBS=2 test` exited 0. I used the shared build dir; there was no clash and no private BUILD was needed.
  - "lint: 76 files, 0 findings"; "[headers] 40 core headers compile on their own".
  - "280 tests, 0 failed" in each of the six configurations.
  - "all 6 configurations passed: gcc17 gcc20 clang17 clang20 asan libcxx".
  - Engineer 1 saw 5 failures earlier; M3's work is now consistent.
- `bash /home/user/myfirst2dgame/native/mock_compile.sh` exited 0.
  - All 18 shell files PASS the 4 runs; SunturnProbeDemo.cpp and SunturnDirectorDemo.cpp are PASS ×4.
  - "uht_lint: 0 error(s), 11 warning(s)" is the same 11 as before my work: the two ProbeDemo `<string>` / `<vector>` warnings existed already.
  - "mock_compile: all passed".
- `bash .../native/mock_compile.sh --selftest` exited 0: "selftest: 26 / 26 injected errors caught".
- `/opt/sunturn/venv/bin/python .../pipeline/tests/test_setup.py` exited 0: "Ran 70 tests in 2.959s / OK".
- I used scratch builds in /tmp/sunturn-feel/strip/build only for iteration. No process of mine is left running.

== 6. CHANGES TO THE EARLIER ENGINEERS' FILES ==

- Engineer 1 (st_feel, st_body, feel.json, tests): **none**.
- Engineer 2 (st_rumble_page.*, SunturnPlayerController.*, SunturnFrame.h, SunturnDirector.cpp, the stubs): **none**. I wired the page and keys exactly as engineer 2 suggested.
- Tonight's replay files, outside both earlier engineers' work (additive, as the task allows):
  - st_demo_replay.h now declares the `replay_detail` helpers (float_bits, bits_float, put_uint/int/float/hex64, Tokens, tokenize, read_u32/i32/float/hex64, valid_name).
  - st_demo_replay.cpp's `struct Tokens` definition moved into that header.
  - Garden behaviour is unchanged; its outputs are byte-identical.
- The lead's "Snapshot of agents' work in progress" commit, made while I worked, already contains a mid-work version of some of my files. I ran no git command that changes state.

== 7. UNVERIFIED IN THE REAL ENGINE, AND WHAT I AM LEAST SURE OF ==

- **Nothing has been built by MSVC or run in Unreal.** That includes st_feel_lab.cpp and engineer 1's new core files, which UBT picks up from Core/.
- **The mannequin's transforms.** I rely on `MakeRotation(0,0,roll)` rotating +X toward +Y and on the scenery lifting centred shapes along the rotated up axis (read in SunturnScenery.cpp; never seen in the engine). A sign error would show the limbs mirrored. Its look is not judged, but pose readability is the point of it.
- **Engine replay digests.** Positions and speeds are rounded to mm, and events compared within 2 mm. A different float rounding can still flip a discrete threshold (for example a mantle trigger near 0.30 m) and give a false MISMATCH; the brief tells the helper to report and not fix.
- **Keys-path replay.** It depends on every recorded press following a released step. I checked this on the committed record (0 violations). A live session with a sub-frame tap would show a "replay keys:" difference in that mode only; the default mode is exact.
- **Design choices of mine, for the director to confirm:**
  - E / pad B is "back to the start" in phase A (hands are unused until later phases).
  - Up / d-pad up switches the camera when the page is closed (it is "play all" when the page is open).
  - Walk is the existing bHurry (Shift, or the right trigger).
  - The camera uses TECH_SPEC's 64 mm, f/1.4 instead of the garden's 300 mm, f/8.
  - Zone 1 is 22.8 m and zones 2 and 3 moved east.
  - Coat-tail stiffness was tuned only so the hem lags at least 2 cm in the first 6 steps after take-off.
- **Session file.** Autosave rewrites the whole record every 10 s, so a 30-minute session is about 300 KB. `FDateTime::Now().ToString()` is used as a file-name word; `SaveStringToFile` into Saved/ is unverified from the probe.
- **F1.** It shows both the diagnostics panel (top left) and the lab panel (right); they do not overlap on a 1920 canvas.

== 8. PC BRIEFS ==

- /home/user/myfirst2dgame/docs/handoff/briefs/feel_lab_pc_roundA.md. It covers: the build; unattended replays (a) and (b) of feel_playthrough_A with all 17 expected mark digests and the final digest 013e773089fb6a1f; a start still with no HUD at the real camera; the garden regression; the owner's 10 minutes on Hisset.bat; the Saved/SunturnFeel_*.txt records to bring back; F5 live tuning with a knob table (never code, never commit); and the Turkish questions word for word, phase 0 first if round 0 is not done yet, then phase A's three, then "always last".
- Round 0, unchanged and runnable in the same session: /home/user/myfirst2dgame/docs/handoff/briefs/feel_lab_pc_round0.md.

Key paths:
- /home/user/myfirst2dgame/Sunturn/Source/Sunturn/Shell/Demo/st_feel_lab.h
- /home/user/myfirst2dgame/Sunturn/Source/Sunturn/Shell/Demo/st_feel_lab.cpp
- /home/user/myfirst2dgame/Sunturn/Source/Sunturn/Shell/SunturnProbeDemo.cpp
- /home/user/myfirst2dgame/Sunturn/Source/Sunturn/Shell/SunturnProbe.h
- /home/user/myfirst2dgame/Sunturn/Source/Sunturn/Shell/SunturnDirectorDemo.cpp
- /home/user/myfirst2dgame/native/demo/feel_tool.cpp
- /home/user/myfirst2dgame/native/demo/feel_script.cpp
- /home/user/myfirst2dgame/native/demo/test_feel_lab.cpp
- /home/user/myfirst2dgame/native/demo/feel_playthrough_A.txt
- /home/user/myfirst2dgame/native/demo/draw_feel.py
- /home/user/myfirst2dgame/native/demo/Makefile
- /home/user/myfirst2dgame/native/demo/README.md
- /home/user/myfirst2dgame/Sunturn/Content/Sunturn/Data/probe_feel.json
- /home/user/myfirst2dgame/Sunturn/Content/Sunturn/Data/feel_playthrough_A_replay.txt
- /home/user/myfirst2dgame/Sunturn/Hisset.bat
- /home/user/myfirst2dgame/previews/feel_lab/ (strip.png, arcs.png, landings.png, route.png)
- /home/user/myfirst2dgame/docs/KURULUM.md (§13)
- /home/user/myfirst2dgame/docs/SHELL_PROBE_STATUS.md (§10)
