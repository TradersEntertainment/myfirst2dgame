# Brief: "Saat Bahçesi" — the white light maquette (a playable test rig for the mechanic)

From the creative director, 2026-11-27. You are a senior gameplay / engine engineer on SUNTURN (Gündöndü).
This is a real, wanted, multi-hour job under the owner's standing brief (build the game with Opus sub-agents);
carry it out in full.

## Why
The owner asked to play something at the first possible moment, and — in the same hour — that no moment of the
game may ever be artless. The real core (rules engine, world simulation, UI) is many hours away, and the first
real demo will be one fully dressed scene. Before that, tonight, the mechanic itself must become something a
person can hold in their hands: **walk, kindle the tortoise's lantern, turn the sky, watch his light keep its
hour, carry the fire to a door lamp with a taper, and end with a street living at several hours at once.**
It is a TEST RIG, and it has two more jobs: its authored states are the Unreal half of the readability frames
(`docs/design/CORE_DELTA.md` §6, S0), and it is the first place a human can feel the rules of
`docs/design/MECHANIC.md` and tell us what is wrong with them.

Because nothing artless may be shown, the rig is dressed as a deliberate object: **a chalk-white architect's
maquette in which the only colour is light.** Every surface matte chalk white (about `#ECE7DD`), a pale stone
ground, a few brass-coloured accents (lamp brackets, the lantern, the astrolabe dial), simple but well
proportioned forms (pitched roofs, inset windows, door frames, steps) — and then the hour-light: rose dawn,
white-gold noon, honey sunset, blue hour, vermilion evening, green midnight, falling on white. It must look
like something made on purpose. No toy shapes, no faces, no bright material colours.

## Read first
`docs/design/DIRECTION_V2.md` and `docs/design/DIRECTOR_NOTES.md` (direction; binding), `docs/design/MECHANIC.md`
(the rules — you implement a subset exactly; cite rule numbers in code comments and tests),
`docs/design/CORE_DELTA.md` §6 (the Hour Garden and the S0 frames), `docs/TECH_SPEC.md` (§3 coordinates,
§4.1 the hard rules for portable C++ — they apply to your logic code, MSVC compiles it —, §7 lighting, §9 the
shell and §9.6), `docs/SHELL_PROBE_STATUS.md`, `docs/handoff/pc_runs/2026-11-27/REPORT.md` (what the real
engine has verified, round by round; the switches `-SunturnShot`, `-SunturnShotName`, `-SunturnShotQuit`,
`-SunturnHour`, `-SunturnProbeFile`), `docs/UE_API_FACTS.md` where you need an engine API, and ALL of
`Sunturn/Source/Sunturn/Shell/` (the probe: `SunturnProbe.*` loads `Content/Sunturn/Data/probe.json` and
simulates a walking stand-in and a turning sky; `SunturnFrame.h` is the frame the rest of the shell draws;
`SunturnScenery.*`, `SunturnSkyRig.*`, `SunturnHUD.*`, `SunturnPlayerController.*`, `SunturnDirector.*`).
Look at `docs/handoff/pc_runs/2026-11-27/auto4/*.jpg` to see what the probe looks like in the real engine.

## What to build

### 1. The logic — portable C++, tested here
`Sunturn/Source/Sunturn/Shell/Demo/` (new folder): a small self-contained mini-game, namespace `stdemo`, with
NO Unreal includes, obeying TECH_SPEC §4.1 (direct std includes, no exceptions / RTTI / locale functions, no
macros, snake_case, explicit casts, no shadowing, no file-scope objects with dynamic initialisation). It may
include `Core/st_math.h`, `Core/st_str.h`, `Core/st_json.h`; do NOT edit or add anything under `Core/` and do
not touch `native/Makefile`, `native/tests/` or `native/sim/` (the core team is rebuilding those right now).
Fixed 1/120 s sub-steps, deterministic, no allocation per step.

The garden (scene space: metres, +X right, +Y up, +Z into the screen): a flat path along X from −2 to 26;
four identical cottages at X = 3, 9, 15, 21 with fronts at z = 3.0; per cottage the same kit of "things of the
place", each a pure function of its LOCAL hour (CORE_DELTA §6.1 table): a window (lit 05:00–06:45 and
18:30–23:00), a window box of morning glories (open 05:45–11:30), an evening-flower clump by the step (open
16:30–02:00), a cat in four poses (curled 22:00–05:00, at the door 05:00–08:30, stretched out 11:00–15:30, at
her bowl 18:00–20:30, curled otherwise), frost on the ground (03:00–06:45), a laundry line at X + 1.8
(08:30–17:30), chimney smoke (05:15–08:00 and 18:00–20:30), and a small house sign that shows a sun or a moon
(sun 06:00–18:30). One bracket lamp per door at (X − 0.3, 2.0, 2.4), reach 2.8 m, unlit at the start. A tin of
tapers on the wall of cottage 2. Hour ranges are wrap-aware.

Rules (MECHANIC.md as revised; implement exactly these):
- The sky hour turns with the astrolabe (hold Tab / LT, then A / D, wheel, LB / RB: the probe already does
  this; full 24 h loop).
- Flames: Lokum's candle, the taper in Lale's hand, the four lamps. A lit flame stores the hour it was kindled
  with and a kindle serial (R1). E at Lokum with empty hands kindles him with a fresh flame at the sky's hour
  (rekindling replaces his hour); holding E 0.6 s at Lokum puts his candle out (R9).
- The taper: E at the tin with empty hands takes one (unlit); E at the tin while holding it puts it back (it
  goes out). When two flames meet (E with the taper at Lokum or at a lamp): an unlit one takes the other's
  hour; if both burn, the more recently kindled one gives (R2.2 "the younger flame gives"). Holding E 0.6 s at
  a lamp with empty hands puts it out.
- Lokum follows Lale at tortoise pace; Q tells him to stay where he is / to come (in the rig, anywhere).
  Following, his reach is 1.2 m; settled, it grows to 3.0 m in 0.8 s and shrinks back in 0.5 s (R2.2, R2.3).
  Taper reach 0.8 m; lamps 2.8 m. Flame points are fixed offsets as in the revised R2.
- Which hour a thing lives by (R5): among the lit flames whose reach contains the thing's anchor (it leaves
  only beyond reach + 0.3 m), a pool that is not quiet beats a quiet one (quiet = within 0.25 h of the sky on
  the 24 h circle), then the nearest wins, switching only when another is 0.25 m nearer; with none, the sky's
  hour. Hours never mix. Things change with output smoothing of 0.6 s; the cat reacts after 0.5 s (R6).
- A pool only adds light (R6.4).
- Seven bands with their colours (R7.1); a flame's glass shows its band; every pool that is not quiet has dust
  motes (about 6.5 per metre of reach, 8 to 24) drifting INSIDE the pool, never as a ring, never as a globe,
  deterministic; by day they are larger.
- A gentle guide, not a tutorial: four things to try, ticked off when done, in this order of appearance —
  kindle Lokum; turn the sky at least three hours away from his flame while it burns; light a door lamp with
  the taper; have three different hours alive on the street at once. No fail states, no score, no text that
  explains the rule. When all four are done one quiet line appears.
- Authored states for stills (`set_state(name)`): `t0d`, `t1`, `t2`, `t0n`, `t3`, `t4`, `t6` (the decoy) and
  `foil` exactly as the S0 table of CORE_DELTA §6.1 describes them, plus `start` (the playable start: sky
  18:45, everything unlit, Lale at x 6, Lokum behind her).

Output of the logic per frame: plain structs the shell can draw without thinking — for every thing its
visibility / blend 0..1 and (for windows, glass, motes) a colour and an emissive level; flames with position,
lit, hour, band colour, current reach, light candela; Lale and Lokum positions and facing; the taper state;
the guide's four flags; the focus prompt (what E / Q would do now, as an id the HUD turns into words).

Tests, runnable here without Unreal: `native/demo/` with its own small build script or Makefile (g++ and
clang++, `-std=c++17` and `-std=c++20`, the warning flags of TECH_SPEC §4.1, plus an ASan + UBSan run), unit
tests for every rule above BY RULE NUMBER (reach and exit margin, the two reaches of Lokum, non-quiet beats
quiet, nearest wins and the switch margin, the quiet rule across midnight, the younger flame gives in both
directions, the taper going out when returned, things' ranges across midnight, smoothing and the cat's dwell,
determinism bit for bit), and a scripted PLAY-THROUGH that drives the game only through its input struct
(walk, press, hold, turn) from `start` to all four guide flags and prints a readable timeline — commit that
timeline as `native/demo/playthrough.txt`, the director will read it. Also `native/demo/draw_state.py`
(pillow): a plain side-view diagram of a state (cottages, things by their state, flames with their reach and
band colour, the sky hour) written as PNG for `start`, `t1`, `t3`, `t4` and the end of the play-through into
`previews/demo1/` — so that the layout and the states can be looked at before any engine has run. LOOK at
those pictures yourself.

### 2. The shell — thin, and only with what the engine has already verified
- A probe file `Sunturn/Content/Sunturn/Data/probe_demo.json` (loaded with `-SunturnProbeFile=probe_demo`; the
  default `probe.json` scene must keep working exactly as it does) holding the maquette: ground, path, the
  four cottages built from the engine's basic shapes with the tint material in chalk white and brass, and the
  garden's numbers (positions, ranges, reaches, candela, colours) so that they can be tuned on the PC with F5
  and without a rebuild. The logic reads its configuration from that file (through the shell, as parsed JSON
  or as plain values); defaults compiled in.
- The probe driver runs the demo game when the probe file declares it (a `"demo": "hour_garden"` key or the
  switch `-SunturnDemo`): feeds the input, steps it, and maps its output onto what the shell already draws —
  placements with tint and visibility, point lights (colour = 70 % band colour over candle warm; candela from
  the file; AT MOST THREE shadow-casting pool lights at once), the glow material where the manifest has it and
  bright tint where it does not, motes as instanced small spheres.
- Input: add E (gamepad X) and Q (gamepad Y) with press and hold; keep everything else.
- HUD (the canvas HUD that exists): the dial as it is, plus a small flame mark on its rim at the hour of
  Lokum's flame (so that turning the sky visibly leaves it behind); the prompt line; the four-item guide; a
  short Turkish-first help panel for this rig. Adult, plain wording — no exclamation marks, no mascots. Suggested
  Turkish (improve it, keep it short): prompt "E — feneri yak" / "E — mumu al" / "E — ateşi fenere ver" /
  "E'yi basılı tut — söndür" / "Q — Lokum: kal" / "Q — Lokum: gel"; guide "Lokum'un fenerini yak" · "Göğü
  çevir; ışığı yerinde kalsın" · "Ateşi mumla bir kapı fenerine taşı" · "Sokakta üç ayrı saat yaşat"; closing
  line "Ateş, yakıldığı saati unutmaz."
- New switches: `-SunturnDemoState=<name>` (start in an authored state), `-SunturnNoHud` (no HUD at all, for
  stills). They work together with the existing shot switches.
- `Sunturn/Oyna.bat` (ASCII, CRLF like `Derle.bat`, same engine discovery): starts the rig full-screen-windowed
  with `-game -SunturnProbeFile=probe_demo`, and says in two Turkish lines what it is ("ışık maketi: mekaniğin
  deneme düzeneği; oyunun görüntüsü değildir") and which keys do what. A short section "Işık maketini denemek"
  in `docs/KURULUM.md`.
- Use ONLY engine API that is already in `docs/ue_api_facts.json` as VERIFIED or KNOWN and already used by the
  shell, wherever that is possible. If you truly need a new one (key names for E and Q are the likely case),
  add it to the facts honestly (status KNOWN, with where you know it from) and to the stub generator, exactly as
  the previous rounds did (`native/ue_stubs/README.md` explains how).

### 3. Gates you must leave green
`bash native/mock_compile.sh` (all files, both compilers, lint) and `bash native/mock_compile.sh --selftest`;
`/opt/sunturn/venv/bin/python pipeline/tests/test_setup.py`; your own `native/demo` tests in every
configuration; and `make -C native JOBS=2 test` must still pass (you add nothing to it, but your files under
`Shell/Demo/` must not disturb it). Nothing Unreal-side can run here: say exactly what is unverified, and write
`docs/handoff/briefs/demo1_pc_round.md` — the brief for the helper on the owner's PC who will build this with
the real engine: the build command, the runs to make unattended (each authored state at its hour with and
without HUD, `-SunturnShot` + `-SunturnShotName` + `-SunturnShotQuit`), what each picture must show, what to
tune in `probe_demo.json` if the light is wrong (candela, mote size, exposure), and what to tell the owner in
Turkish when it works.

## Conditions
- Other teams are in the repository right now (core: `Sunturn/Source/Sunturn/Core/`, `native/` except your
  `native/demo/`; story and art documents under `docs/`; the asset pipeline under `pipeline/`). You write ONLY:
  `Sunturn/Source/Sunturn/Shell/` (your `Demo/` folder and the smallest possible edits to the probe, director,
  player controller and HUD files), `Sunturn/Content/Sunturn/Data/probe_demo.json`, `Sunturn/Oyna.bat`,
  `native/demo/`, `previews/demo1/`, `docs/KURULUM.md` (one new section), `docs/SHELL_PROBE_STATUS.md` (one
  new section), `docs/handoff/briefs/demo1_pc_round.md`, and — only if needed — `docs/ue_api_facts.json`,
  `docs/UE_API_FACTS.md`, `native/ue_stubs/`, `pipeline/tests/` for the facts.
- Never run a git command that changes state. The director commits snapshots; HEAD moves.
- 4 CPU cores shared with other teams: build with `-j2`, `nice -n 5` for long runs, leave no process running.
- Report honestly. Never claim something Unreal-side works; say "compiles against the stubs, unverified".

## Final answer (plain text, complete — it is saved as your report)
What you built (files); the rule subset with rule numbers and where each is tested; test counts and the exact
passing commands; the play-through timeline in ten lines; what you saw in the state diagrams; every engine API
you added to the facts; what is unverified; and the PC round brief's path.
