# Brief: the engine plays the scripted play-through (replay of the light maquette)

From the creative director, 2026-11-27 (night). You are a senior gameplay / tools programmer on SUNTURN
(Gündöndü), an Unreal Engine 5 C++ game whose rules live in portable C++ that is tested natively on Linux.
This is a real, wanted job under the owner's standing brief; carry it out in full.

## Why
The owner is about to open the **light maquette** ("Saat Bahçesi": the white test rig of the hour-light
mechanic) with their own hands for the first time: `Sunturn\Oyna.bat` on their PC. Tonight it builds with
0 errors in the real engine and nineteen unattended captures look right — but **nobody has ever played it in
the engine**: unattended runs have no key input, so the path "key → rules → picture" has never run there.
A scripted play-through exists only natively (`native/demo/demo_tool.cpp` → `native/demo/playthrough.txt`).
You make that same play-through runnable **inside the real engine**, unattended, with an exact check, so that
a helper on the owner's PC can prove tonight that the maquette plays from the first step to the last — and so
that every later change to it (jumping and striking are coming next) has a regression harness.

## Read first
- `docs/handoff/briefs/demo1_hour_garden.md` (what the maquette is), `docs/handoff/reports/demo1__light-maquette.md`
  (what was built), `docs/handoff/pc_runs/2026-11-27/demo1/REPORT.md` (what the real engine showed; round 6).
- `Sunturn/Source/Sunturn/Shell/Demo/st_demo.h`, `st_demo_game.cpp`, `st_demo_rules.cpp` (namespace `stdemo`:
  `Input`, `Game::update`, `Frame`, events, prompts). Portable C++ under the rules of `docs/TECH_SPEC.md` §4.1.
- `native/demo/` (Makefile, `test_demo.cpp`, `demo_tool.cpp` and its `playthrough.txt`, `make_probe_demo.py`).
- The shell side: `Sunturn/Source/Sunturn/Shell/SunturnProbeDemo.cpp` (line ~336: the `stdemo::Input` is filled
  from the player controller's pending input and `DemoGame.update(DeltaSeconds, In)` is called; the per-action
  log lines `LogSunturn: demo <t>s: ...`), `SunturnDirectorDemo.cpp`, `SunturnDirector.cpp` (how the switches
  `-SunturnDemo`, `-SunturnDemoState=`, `-SunturnNoHud` are read; how unattended captures and the quit are
  scheduled: search for "auto", "Shot", "RequestExit"), `SunturnPlayerController.cpp` (keys).
- The Linux gate for shell code: `native/ue_stubs/README.md`, `bash native/mock_compile.sh`, `docs/UE_API_FACTS.md`.
  **Unreal cannot run on this machine.** Shell code you write is checked only by the mock compile and then built
  by the helper on the owner's PC, so keep it thin and conservative, and use only engine API that is in the
  facts table as VERIFIED or KNOWN (add nothing new unless the table already has it).

## What to build

### 1. A replay record, written by the native tool
`native/demo/demo_tool` gains `--record <file>`: while it plays its scripted play-through it writes
- the **input timeline**: exactly the `stdemo::Input` it passed to every `Game::update` call and the `dt` of
  that call, in a compact plain-text form (run-length encoded: "for N updates: these values"), no
  floating-point text that loses bits (write floats so that they read back exactly);
- **marks**: at the play-through's section boundaries and at every "street (...)" summary a named mark
  (`mark <name>`), which the engine uses as capture points;
- the **expected events** in order (every event the game emitted, with its kind, flame / thing index and hour
  as the game reports them);
- a **final digest**: a short hash over the final state as the game exposes it (flames: lit / hour / holder;
  positions rounded to a millimetre; the sky hour; every thing's state; guide ticks; taper state), plus the
  same digest at every mark.
The format is yours; document it in a comment block at the top of the record and in `native/demo/README.md`
(create it if missing). It must be parseable with nothing but the standard library and the three core
foundations the demo may use (`st_json.h`, `st_math.h` — or plain text parsing; no new dependency).

The record of the standard play-through is committed as `Sunturn/Content/Sunturn/Data/probe_demo_replay.txt`
(the shell reads it at run time from the same folder as `probe_demo.json`). A Makefile target
(`make -C native/demo replay`) regenerates it; `make -C native/demo test` fails if the committed file is not
what the tool writes now (the same pattern as `playthrough.txt`).

### 2. A replayer in the portable part
In `Shell/Demo/` (namespace `stdemo`, new files `st_demo_replay.h/.cpp`): parse a record from text, hand out
the input and dt for update number k, tell whether a mark falls on update k, compare an event stream against
the expected one, compute the digest of a `Game`. No allocation per update after loading. Errors are returned
as values with line numbers (no exceptions).
Native test (in `native/demo/test_demo.cpp` or a new test file wired into the Makefile): record → parse →
replay on a fresh `Game` reproduces every mark digest and the final digest, bit for bit, in all five
configurations; a record with one flipped input fails at the right mark; a truncated or corrupt record gives
an error with its line number.

### 3. The engine side: `-SunturnDemoReplay=<file>`
In the shell (only `SunturnProbeDemo.cpp`, `SunturnDirectorDemo.cpp`, `SunturnDirector.cpp/.h`,
`SunturnProbe.h` as needed; no new engine API beyond the facts table):
- With `-SunturnDemoReplay=probe_demo_replay.txt` (and `-SunturnDemo`) the maquette loads the record from the
  data folder and, **once the level is ready**, feeds the game one recorded update per rendered frame with the
  recorded `dt` (NOT the frame's real delta time) and the recorded input (the player controller's input is
  ignored while a replay runs). The picture is drawn from the game's frame as always.
- It logs `LogSunturn: replay mark <name> digest <hex> expected <hex> OK|MISMATCH` at every mark and
  `LogSunturn: replay finished: <n> updates, <m> marks, events <a>/<b> matched, digest <hex> expected <hex>
  RESULT OK|FAILED` at the end; mismatching events are listed with their index.
- At every mark it takes a screenshot through the director's existing capture path
  (`replay_<nn>_<name>.png` beside the other captures); after the last update it quits through the existing
  unattended quit path, with a non-zero exit code if the result is FAILED (if the existing quit path cannot
  carry an exit code, say so and rely on the log line).
- A replay must be deterministic against real time: nothing in the game's update may read the wall clock.
  If anything in `stdemo` does, fix it and say so.
- The helper will also need a way to check the **keyboard path** once: add `-SunturnDemoReplayKeys` which,
  instead of writing the recorded `stdemo::Input` directly, turns it into the player controller's pending
  input struct at the place where real keys are turned into it (so everything after the key read is the real
  path). Injecting OS-level key events is out of scope.

### 4. Two small fixes the PC round found (round 6)
- **Esc** does nothing in the maquette (only Alt+F4 quits). Make Esc quit the maquette cleanly through the
  same call the unattended quit uses. In-game text / help line: Turkish first (`Esc — çıkış`).
- **The prompt at a lit Lokum** still reads "E — Lokum'un fenerini yak". Read `st_demo_rules.cpp` and
  `docs/design/MECHANIC.md` to see what E really does at a lit Lokum (it strikes a fresh flame at the sky's
  hour, replacing the hour he carries) and make the prompt say that: a separate prompt kind and text when he is
  already lit and his hour differs from the sky's (Turkish first: "E — Lokum'un fenerini yeniden yak"; English
  second), and **no kindle prompt at all** when a fresh flame would change nothing (his hour already is the
  sky's). Texts live in `Sunturn/Content/Sunturn/Data/probe_demo.json`, generated by
  `native/demo/make_probe_demo.py` — change the generator and regenerate, keep the PC-tuned numbers.
  Update the tests and the play-through text that mention the prompt.
Do NOT retune exposure or light values (the PC helper tunes those on captures).

## Conditions
- You write only: `Sunturn/Source/Sunturn/Shell/Demo/**`, `Sunturn/Source/Sunturn/Shell/SunturnProbeDemo.cpp`,
  `SunturnDirectorDemo.cpp`, `SunturnDirector.cpp`, `SunturnDirector.h`, `SunturnProbe.h`,
  `SunturnPlayerController.cpp/.h` (only for the replay-keys hook and Esc), `native/demo/**`,
  `Sunturn/Content/Sunturn/Data/probe_demo.json`, `Sunturn/Content/Sunturn/Data/probe_demo_replay.txt`,
  `docs/KURULUM.md` §12 (one short Turkish paragraph: Esc quits), and your brief for the PC helper
  `docs/handoff/briefs/demo1_pc_round8.md`. Nothing in `Core/`, nothing in `native/ue_stubs/` or the facts
  (another agent is updating those right now — if `bash native/mock_compile.sh` reports errors in
  `SunturnSkelTest.cpp` or its headers, they are that agent's business; your files must pass their four
  compile runs and add no lint finding).
- No git command that changes state. The director commits.
- The machine has 4 cores shared with several agents: `nice -n 10`, `JOBS=2`, never two builds at once.
- C++ rules of TECH_SPEC §4.1 for everything under `Shell/Demo/`: C++17, no exceptions / RTTI / macros /
  locale functions, snake_case functions, no ALL_CAPS identifiers. It must also compile with MSVC: no
  designated initialisers beyond C++20 rules, no GNU extensions, explicit `<initializer_list>` / `<cstdint>`
  includes where used.

## Done means
- `make -C native/demo test` green in all its configurations (give the counts), including the committed
  replay record being up to date and the round-trip tests.
- `bash native/mock_compile.sh`: every file you touched passes its four compile runs; no new lint finding from
  your files (quote the lines for your files).
- `docs/handoff/briefs/demo1_pc_round8.md` written for the helper on the owner's PC: pull, build, then run
  (a) the replay unattended with direct input and (b) once with `-SunturnDemoReplayKeys`; what the log must
  say; which screenshots to commit (`docs/handoff/pc_runs/2026-11-27/replay1/`, resized as in earlier rounds);
  what to do on a MISMATCH (report the first mismatching mark and the events around it; do not "fix" the
  expected values); then the round-6 tuning it proposed itself (`exposure_ev_night` +0.4 with lamps 5 cd, judged
  on re-shot `start`, `t0n`, `t3`), a check that Esc quits, and the facts it must record for the Linux gate.
  The helper may fix shell compile errors with the smallest change and must report every one.

## Final answer (plain text, complete — it is saved as your report)
What you built, file by file; the record format in ten lines; the exact test and mock-compile lines; what the
PC round must prove; anything in the maquette that turned out not to be deterministic or not to match its own
play-through; what you are least sure will compile or behave in the real engine.
