# SUNTURN (Gündöndü) — Handoff

Written when the first production session was paused because the owner's usage quota was
running out and the project is moving to a new Claude account. **A new session has none of
the previous conversation. This file plus `docs/` is the whole memory. Read it first.**

Owner: Turkish-speaking, beginner with Unreal, on Windows. Talk to them in Turkish.
The owner asked for: a cozy 2.5D world-journey adventure/puzzle game with very good visuals,
in **Unreal Engine 5**, with the coding done by **Opus sub-agents** while the main session
acts as the idea person / creative director.

---

## 1. Read these, in this order
1. `docs/GAME_BIBLE.md` — the game (story, astrolabe mechanic, twelve-hour world tour, v1 scope).
2. `docs/TECH_SPEC.md` — **binding** architecture and rules. §0 explains why it looks the way it does.
3. `docs/ART_DIRECTION.md`, `docs/STYLE_DECISION.md`, `docs/CHARACTERS.md`.
4. `docs/chapters/*.md` — scene designs (P and I are fully detailed; IV, IX, X, XII, finale are director's briefs).
5. `docs/CORE_ARCHITECTURE.md`, `docs/DATA_FORMATS.md`, `native/INTEGRATION_NOTES.md` — the core's design.
6. `docs/UE_API_FACTS.md`, `docs/SETUP_SCRIPT.md`, `docs/AUDIO.md`.
7. `docs/handoff/reports/*.md` — the final reports of every agent that finished (what they
   built, what they verified, what they are unsure about). Read the one for whatever you touch.

## 2. The one constraint that shapes everything
Unreal cannot run in the cloud environment (no GPU, no engine download). The owner compiles
on their own PC. Therefore: all game logic is a **portable C++ core** tested here; Unreal is a
**thin shell**; content is **glTF / OGG / JSON** verified here with Blender renders.
Nothing Unreal-side has ever been compiled. Say so honestly whenever it matters.

Two questions to the owner are **still unanswered** — ask again, they matter:
1. Is UE5 installed? Which version, which OS? Is Visual Studio 2022 with the C++ game workload installed?
2. Can they attach their PC to the session (Claude desktop app, or `claude remote-control` in
   the project folder)? With it, the session can compile, run and screenshot Unreal itself.

## 3. State of the work (as of the pause)

### Finished and verified here
| Area | What exists | Evidence |
|---|---|---|
| Design | bible, tech spec, art direction, characters, 7 chapter designs | `docs/` |
| Audio v1 | 239 files: 11 music pieces, 23 ambience layers, 10 positional loops, ~90 foley, 105 synthesised tuned / UI sounds | `docs/AUDIO.md`; QA 223 pass / 16 accepted warnings / 0 fail. Nobody has *listened* to any of it. |
| Calibration assets | `cal_board`, `cal_axes`, `cal_cube` + generator + expected-scene render | `Sunturn/SourceAssets/meshes/cal/`, `previews/assets/cal/` |
| Unreal API reference | every engine API the shell may use, labelled VERIFIED / KNOWN / UNSURE | `docs/UE_API_FACTS.md`, `docs/ue_api_facts.json` |
| Art style | technique chosen with export proof | `docs/STYLE_DECISION.md`, `previews/_explore/` |
| Core architecture | module map, data formats, all headers, foundations (math, JSON, curves, strings, rng), native Makefile, lint, sample chapters | `docs/CORE_ARCHITECTURE.md`; report `core__core_architect.md` |
| Editor setup script v1 | `Sunturn/Content/Python/` + strict fake `unreal` module | `python pipeline/tests/test_setup.py` → 36 tests OK |

### Written but NOT verified
- **Unreal project scaffold and shell probe** (`Sunturn/Sunturn.uproject`, `Config/`,
  `Source/`, about 5,300 lines in `Source/Sunturn/Shell/`). Author's self-review only.
  The mock-compile harness, the three adversarial reviews and the fix pass **never ran**.
  Expect compile errors. Do not tell the owner it is ready to build until §4 step 1 is done.
- Editor setup script: tests pass against a fake module written by the same author; the
  independent review never ran.

### Interrupted mid-flight (partial work is on disk)
- **Core M1** (data loading, expressions, rules, puzzle evaluators, validator) and **M2** (sky,
  puppet animation): both were roughly 30 minutes in when stopped. All 28 core `.cpp` files
  pass a g++ syntax check, but `make -C native test` currently **fails at lint**
  (`st_anim.cpp:364` file-scope object with dynamic initialisation). Unit-test status of the
  half-done modules is unknown. Treat every M1/M2 file as "started, unfinished".
- **Style A** finished its renders but returned no report; **style C** never started. Neither is needed.

### Not started
Core M3 (world simulation, `st::Game` facade, `st_sim`), core M4 (UI draw list, loc, save),
core integration + reviews; the Blender production toolkit (`pipeline/cozykit`); Lale and
Lokum puppets, rigs, clips; every chapter's assets and scene files; wiring the shell to the
core; the owner-facing setup guide.

### Small follow-ups
- `Sunturn/SourceAssets/audio/tuned/` is 63 MB of stereo WAV: render long bells as OGG or mono.
- Convert `SourceAssets/audio/audio_manifest.json` into the core's `Content/Sunturn/Data/audio.json`.
- Two clock-tick loops exist (one generated, one synthesised): keep one.
- `mus_cmn_menu` is 76 s instead of ~90 s; prologue and finale themes share colour, not melody.

## 4. What to do next, in order
The owner's quota is limited. **Run one workflow at a time, and tell the owner roughly how
big each step is before starting it.** The workflow scripts of the first session are saved in
`tools/workflows/` — they cannot be resumed by run id in a new session, but their prompts are
the tested briefs: reuse them stage by stage.

1. **Verify and fix the Unreal shell** (≈ 5 agents): from
   `tools/workflows/sunturn-ue-shell-probe-*.js` run only the *Verify* phase (stub-header mock
   compile, then the compile / runtime / setup review lenses) and the *Fix* phase.
   Then write the Turkish setup guide and ask the owner to build the probe and send back a
   screenshot of the calibration scene, `Saved/SunturnDiagnostics.txt` and
   `Saved/Logs/SunturnSetup.log`. Real compiler feedback is worth more than any review here.
2. **Finish the core** (≈ 8 agents): from `tools/workflows/sunturn-portable-core-*.js` skip the
   architect; re-run M1 and M2 with one extra line in their prompts — "your module was started
   by a previous engineer and left unfinished; read what exists, make `make -C native test`
   green first, then complete it" — then M3 ∥ M4, the integrator, the three reviews, the fix.
3. **Production toolkit and characters**: build `pipeline/cozykit` per `docs/STYLE_DECISION.md`
   (seed from `pipeline/_explore/style_b_fluffy/`, rock / terrain from `style_a_clay/`), then
   Lale and Lokum as rigid-part puppets with rigs and clips in the core's formats, with
   rendered frame strips for every clip.
4. **Vertical slice**: prologue (`docs/chapters/P_saatli.md`) and Kapadokya
   (`docs/chapters/I_kapadokya.md`): asset sets, scene files, rules, previz renders through the
   game camera at several hours, and a headless playthrough in `st_sim`.
5. **Wire the shell to the core** (replace the probe driver with `st::Game`'s FrameView), mock
   compile, review, push, owner builds.
6. Then chapters IV, IX, X, XII and the finale.

Cheaper ways to work if quota is tight: fewer reviewers per stage; a lighter model for
mechanical stages (lint fixes, format conversion, manifest work); never run three workflows at once.

## 5. Environment needed in a new session
- Network: the first session ran with unrestricted network. If the new environment is limited,
  it needs package registries (PyPI, npm, apt) plus `raw.githubusercontent.com` (fonts),
  `dev.epicgames.com` (Unreal Python API reference used for verification) and, only if more
  audio is generated, `api.elevenlabs.io`.
- ElevenLabs: the first session used an API key stored by the owner as a **network secret**
  for `api.elevenlabs.io` (header `xi-api-key`). It does not travel with the repository. Only
  needed to generate more audio; about 30,200 credits were used for the v1 set.
- Tools: `pipeline/setup_env.sh` recreates the Python environment with Blender
  (`/opt/sunturn/venv`, about three minutes). Optional apt packages for extra compiler
  configurations: `libc++-18-dev libc++abi-18-dev libclang-rt-18-dev`.
- Branch: all work is on `claude/brave-shannon-hfl19u`.

## 6. Decisions already made — do not reopen without the owner
- Engine: Unreal Engine 5 (owner's explicit choice, for visuals).
- Title, story, characters, the astrolabe mechanic, the twelve-hour dial, v1 = prologue +
  chapters I, IV, IX, X, XII + finale.
- Architecture of TECH_SPEC §0–§9 (portable core, thin shell, glTF content, Blender previz).
- Art technique: `docs/STYLE_DECISION.md`.
- Sub-agents doing the coding run on Opus (owner's request); the main session directs.
- Sunturn is original: never copy characters, names, levels or UI from an existing game.
