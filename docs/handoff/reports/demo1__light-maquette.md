# Report: "Saat Bahçesi" — the white light maquette, a playable test rig (single agent, 2026-11-27)

Brief: `docs/handoff/briefs/demo1_hour_garden.md`. The director re-ran after the agent finished:
`make -C native/demo test` → lint 3 files 0 findings; **28 tests, 493 checks, 0 failures in gcc17 gcc20 clang17
clang20 asan**, play-through identical to `native/demo/playthrough.txt` in all five;
`bash native/mock_compile.sh` → all passed (17 files × 4 runs), `--selftest` 17/17;
`pipeline/tests/test_setup.py` 70 OK; `make -C native JOBS=2 test` 116 × 6.
**Nothing has run in Unreal: the shell part compiles against the stubs and is unverified.**

## Files
- Portable logic (namespace `stdemo`, no Unreal includes, fixed 1/120 s steps, no allocation per step):
  `Sunturn/Source/Sunturn/Shell/Demo/st_demo.h`, `st_demo_rules.cpp`, `st_demo_game.cpp`. Authored states:
  `start t0d t1 t2 t0n t3 t4 t6 foil`. Movement is a separate `LaleBody` (x, y, vx, vy, on_ground, facing) with
  its own step (gravity and landing already real). A generic `feedback[]` list is emitted (Lokum kindled, lamp
  lit, flame put out, Lokum settled); the shell ignores it for now.
- Native harness `native/demo/`: `Makefile`, `test_demo.cpp`, `demo_tool.cpp` (`play` / `dump` / `dump-play`),
  `draw_state.py`, `make_probe_demo.py`, `playthrough.txt`. Diagrams: `previews/demo1/*.png`.
- Shell: new `Shell/SunturnProbeDemo.cpp`, `Shell/SunturnDirectorDemo.cpp`; small edits in `SunturnProbe.*`,
  `SunturnProbeUi.cpp`, `SunturnDirector.*` (`-SunturnDemo`, `-SunturnDemoState=`, `-SunturnNoHud`),
  `SunturnPlayerController.*` (E / pad X, Q / pad Y), `SunturnFrame.h` (two input fields).
- `Sunturn/Content/Sunturn/Data/probe_demo.json` (generated; its garden equals the compiled defaults — tested),
  `Sunturn/Oyna.bat`, `docs/KURULUM.md` §12, `docs/SHELL_PROBE_STATUS.md` §9,
  **`docs/handoff/briefs/demo1_pc_round.md`** (the build-and-capture brief for the PC helper).

## Rules implemented (each with a test named after it in `native/demo/test_demo.cpp`)
R1.2 / R1.3a / R1.4 kindle and keep; R1.5 the taper goes out when returned; R2.2 an unlit flame takes, the
younger gives (both directions), the giver blooms first; R3 Lokum's two reaches (1.2 m walking, 3.0 m settled
in 0.8 s, back in 0.5 s), taper 0.8 m, lamps 2.8 m; R3.5 exit beyond reach + 0.3 m; R5 non-quiet beats quiet,
nearest wins, 0.25 m switch margin, the quiet rule across midnight, hours never mix; the things' ranges;
R6.5 the cat's 0.5 s dwell; R6.6 0.6 s smoothing; R6.4 only light is added; R7 bands, glass, motes (8–24 at
6.5 per metre, inside the pool, no ring, larger by day); at most three shadowed pool lights; R10 tap / hold
decided on release; determinism bit for bit; no allocation per step; the guide's order.

## The play-through (driven only through the input struct)
Start 18:45 → E at Lokum kindles him at 18:45 → Q: he settles, reach 3.0 m over cottage 1 → Tab + D turns the
sky to 07:00: cottage 1 still lives at 18:45, 17 motes → taper from the tin, lit at Lokum → cottage 3's lamp
takes 18:45 and the hour spreads through its kit → taper back in the tin (out) → Lokum rekindled fresh at
07:00 → toward noon: three hours alive, the closing line. 4,678 steps.

## Unverified (all Unreal-side)
The MSVC build; whether the glow quads face the camera and how bright they are by day; rebuilding the
instanced mote groups every frame; the ambience ids; `-fullscreen` in `Oyna.bat`; gamepad face-button names
at run time; the HUD layout (never rasterised); the exposure of an all-white scene.

## Two decisions to review
`t6` (the decoy) keeps t1's staging and forces six incoherent states onto cottage 2; `foil` uses an added post
lamp at x −1 (no door lamp has its kit outside its reach).
