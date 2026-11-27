# Report: core architect — the hour-light delta (single agent, 2026-11-27)

The director re-ran after the agent finished: `make -C native JOBS=2 test` → lint self-test 50/50, lint 67 files
0 findings, **116 tests, 0 failed in each of gcc17 gcc20 clang17 clang20 asan libcxx** (89 before; 26 new in
`test_hourlight`, one data test); `st_sim --check-data` → 17 files, 0 with errors; `make -C native schemas` → ok.

## What exists now
- **`Core/st_hourlight.{h,cpp}`** — the pure resolver, implemented and tested rule by rule. A source is a
  candidate when it is in the same room (room 0 = outdoors) and within reach; the owner of the last resolve keeps
  an anchor up to reach + 0.3 m. Ranking: non-quiet beats quiet, then a point pool beats the beam, then the
  nearest, then authored order; a switch needs another candidate more than 0.25 m nearer. Lale's 0.45 × 1.25 m
  box blocks hour-light only for `lale_shade` objects, never her own hand flame. The beam band is
  `half_width + spread·d` in the x/z plane. Memory: one owner per anchor plus `HourDwell` (the 0.5 s actor
  delay). Helpers: bands, tints, flame points, reach animation, pool views, deterministic motes. Pool ids:
  1 Lokum, 2 the hand flame, 100 + prop index, 900 + beam puzzle index; pool lights 5000 + id; voices 7000 + id.
- **FrameView** (`st_frame.h`, dump in DATA_FORMATS §9 D): `hour_pools`, `motes` (≤ 256, one mesh `cmn_mote`),
  glass `tint` on dynamics and puppet parts, `dressing`, `LightView.pool`, a stable id's asset may change
  between frames; **skinned joints** (`PuppetView.first_joint/joint_count` → `puppet_joints`, names once per rig);
  `hour_anchors` (debug), `AudioBus::Voice`; **the feedback channel** (`FeedbackKind` Rumble / RumbleLow /
  RumbleHigh / CameraShake / Hitstop; `FeedbackEvent` kind, strength 0..1, duration, position, source id) —
  declared, nothing produces events yet.
- **Binding documents updated:** `docs/CORE_ARCHITECTURE.md` (step order with the hour field at step 6; §7.2
  kindle / meet / put out with kindle serials; §7.5 snapshot; §11 ownership), `docs/DATA_FORMATS.md` (§5.12
  flames, of_place, rooms; §5.13 the notebook; the Rules Reference rewritten; §6 validator V1–V18 and D1–D5;
  §7 snapshot; §8 `.sol` commands; appendix A: P2 "The Cat's Supper" and I3 "The Calm" as complete data
  fragments, replayed through the real resolver in three `hourlight_proof_*` tests; appendix B: 21 departures
  from CORE_DELTA), `docs/design/SLICE_ASSETS.md`, `native/INTEGRATION_NOTES.md` (per-header changes and a to-do
  list per engineer).
- **Notebook facility:** pages of timed handwritten lines, a voice-over per line (`<stem>_<voice_language>`,
  falling back to `_tr`), subtitles when voice and text languages differ; a `notebook` action, `UiNotebook`,
  `Settings.voice_language`, `subtitles`.
- **Defaults:** camera f/5.6 on a 36 mm sensor; `Settings.on_twos` false.
- **Sample data:** `chapters/sandbox.json` exercises every new feature; `chapters/sandbox_hour.json` (the Hour
  Garden) with a `.sol` that dumps `foil t0d t1 t2 t0n t3 t4`. Neither can be loaded or played yet (the loader
  and the world are stubs): only syntax and schema are checked.

## Ownership (full table: CORE_ARCHITECTURE §11)
ARCH: foundations (signatures frozen — the shell and the maquette include them), `st_types`, `st_platform`,
`st_frame`, `st_frame_dump`, `st_hourlight`, the native harness. M1: `st_expr`, `st_chapter` (+ load),
`st_catalog`, `st_rules`, `st_bind`, `st_puzzle`, `st_validate` (contracts written; stubs). M2: done. M3:
`st_rail`, `st_player`, `st_companion`, `st_actors`, `st_props`, `st_items`, `st_camera`, `st_audio`,
`st_particles`, `st_world`, `st_game`, `sim/st_sim.cpp` (contracts updated; stubs; **rail and player under
redesign**). M4: `st_ui`, `st_text`, `st_loc`, `st_save`.

## Departures from CORE_DELTA worth knowing (all 21 in DATA_FORMATS appendix B)
`hour_at` is half-open `[a, b)` (inclusive bounds would let the sky alone solve I3 at exactly 05:45); non-quiet
beats quiet first, then point beats beam; clock hands jump with `"smooth": 0, "blink": 0.15`; one `cmn_mote`
mesh; no general occluders; glass is a tint; integrators `per: "second" | "sky_forward"`; `start.matches`;
validator obligations phrased over a **stand set** (where Lale can stand) that the movement model supplies.

## Findings for the designers
- F1: P2's taper try is 0.15 m from the reach edge → move the cat's anchor to (108.4, 0.85, 0.45).
- F2: I3's answer C at the sock is 0.08 m from the edge → move the sock's anchor to (173.0, 0.9, 0.4).
- F3: P2's second answer only works if Lale lifts the pot from the right → put `lift_pot` at x 108.9.
- F4: assumed P's rail at z 0 and the paw mark at z 0.9 — confirm.

## The action layer (director's four points)
Hour-light finished as briefed. Player movement NOT frozen: locomotion, the rail-only assumption, the hop and
the interaction-reach model are marked "UNDER REDESIGN – see docs/design/ACTION.md"; the hour-light reads only
Lale's position and facing. Once she can jump, V3, V7, V8, V14, V18 (defined on the stand set), V11, D2's soak
tokens and `goto` / `walk` in `.sol` need rework. The feedback channel is declared.

## Risks
MSVC may still reject what six local configurations accept; a pool's "quiet" state has no hysteresis (motes and
voice switch at ± 0.25 h; only the presentation fade can smooth it); the 0.5 ms budget is unmeasured until M3;
hour-voice audio files do not exist yet; M2's `Puppet` still defaults `on_twos_` to true (M3 must apply the
setting); the shell must handle `AudioBus::Voice` and a mesh change on a stable id.
