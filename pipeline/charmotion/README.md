# charmotion — Lale moves (the first motion test)

Turkish first, English second.

> **Kısaca:** Bu paket, üretilmiş (Tripo) 80 eklemli taslak Lale figürünü alır; örgü, şakak tutamları, palto
> eteği panelleri, çanta, usturlap, saat ve sırık için kendi kemiklerimizi ve örgü/sırık/çanta/usturlap
> modellerimizi kodla ekler; eteğin bacak ağırlıklarını söküp paneller üzerine yeniden dağıtır; anahtar
> pozları oyun çekirdeğinin klip biçimine pişirir; **her eklemi ve her yay zincirini çekirdeğin kendisi
> hesaplar** (`native/tools/st_motion_dump`); Blender yalnızca bu dökümü okuyup çizer. Tek komut:
> `cd pipeline && /opt/sunturn/venv/bin/python -m charmotion.build_all`.

## One command

```sh
cd pipeline
/opt/sunturn/venv/bin/python -m charmotion.build_all                       # rig, clips, dumps, numbers, pictures, engine file
/opt/sunturn/venv/bin/python -m charmotion.build_all --stages film          # the film + the run gif (20-40 min)
# another generated figure with the same 80 joint names (e.g. a round-1 finalist):
/opt/sunturn/venv/bin/python -m charmotion.build_all --source pipeline/_explore/lale_round1/<id>/rigged_export.glb --tag <id>
```
Without pictures and film the chain takes **about 90 s** on this machine (rig 28 s, bake 30 s, six dumps
20 s, measurements 10 s); the pictures about 12 min, the film 20-40 min. A `--tag` run writes its rig and
clips into a private data mirror `pipeline/_explore/lale/motion/<tag>/data/` (never into the game's Data
folder) and its pictures under `previews/character/motion/<tag>/` (film) — the draft's files stay.
Downloaded/generated GLBs are meshopt-compressed: `build_rig` decodes them with
`pipeline/cozykit/tools/gltf_decode.mjs` (Node tools in `/tmp/sunturn-tripo-tools`, see `docs/COZYKIT.md` §4).

## Stages and files

| Stage | Module | In → out |
|---|---|---|
| tools | `build_all.tools()` | `native/tools/st_motion_dump.cpp` → `native/build/st_motion_dump` (or, if the core does not build at that moment, the tool alone into `/tmp/sunturn-charmotion/bin/`); the **PROTOTYPE** copy `st_motion_dump_fix` (scratch only: `st_anim.cpp` with the one-line spring-limit fix) |
| rig | `build_rig.py` (bpy) | generated `rigged.glb` + `specs/lale_draft.json` → `rigs/lale_draft.json`, `_explore/lale/motion/lale_draft_rigged.glb/.fbx`, scratch `lale_build.blend`, `build_report.json` |
| bake | `bake.py` (+ `skeleton.py`, `qmath.py`) | `poses/*.json` + `specs/lale_draft_clips.json` → `clips/lale_draft.json` |
| dumps | `sequence.py`, `proto.py` | the test sequence played by the core → scratch `d_core_*.json`, `d_fix_*.json`, `d_fix_*_proto.json` (120 Hz), `d60_fix_keyed_proto.json` (60 Hz) |
| measure | `measure.py` | → `previews/character/motion/lale_motion_measurements.json` |
| pictures | `render.py deliver` (bpy) | → `previews/character/motion/*.png` |
| film | `film.py` (bpy + ffmpeg) | → `lale_motion_test_01.mp4`, `lale_run_loop.gif` |
| engine | `engine_dump.py` | → `_explore/lale/motion/lale_motion_test_01.engine.json` (UE cm/axes, see `docs/handoff/briefs/lale_motion_pc_round.md`) |
| quick look | `stick.py` | PIL stick-figure strips of a bake preview or a dump (seconds, no Blender) |

## The spec (`specs/lale_draft.json`)
`source` (rigged figure), `height` (m), `hair.braid` (bones, bone length, width, loop gap), `hair.strands`
(the generator's own temple locks get the bones), `coat` (panel angles round the pelvis axis: 0 = front,
+90 = her left; `joint_heights` of `_01…_04`; the hip-line blend band; leg cut height and leg radius for the
leg/skirt separation; vent top; front soft-blend angle; smoothing iterations; `repair_legs`; `knee_cut`),
`bag`, `astrolabe`, `pole` (1.8 m), and `springs` (per chain: design f, **stiffness = (2πf)²**, damping = ζ,
gravity multiplier, limit_deg — LALE.md v2 §5 — and our wind response). Positions of our joints are found on
the mesh by code (back profile for the braid, coat surface radius per angle and height for the panels, coat
surface for bag and astrolabe, the hand for the pole).

## Pose files (`poses/*.json`, format `charmotion-pose/1`)
`base` (inherit another pose), `pelvis.pos` (offset, m) / `pelvis.rot`, `fk.<joint>` = [rx, ry, rz] degrees
in the parent-aligned frame (S axes; she faces −Z at yaw 0, her left = +X: +rx swings a hanging bone forward,
+ry turns her front to her right, +rz tips toward her right / raises the left arm), `legs.<l|r>.ankle`
(model-space IK target, m) / `pitch` (toe down +) / `knee` (twist), `arms.<l|r>.wrist` + `elbow` (IK) or
`on_pole` (distance from the butt: the hand goes onto the shaft), `hands.<l|r>.fist`, `pole.grip` or
`pole.butt` + `angle` (sagittal: 0 forward, 90 up, 180 back) + `slide` (grip distance from the butt) + `side`,
`head_level` (0-1). Clips (`specs/lale_draft_clips.json`): `frames` at 120 fps, `loop`, `root_speed`, keys
(`t`, `pose`, `mirror`, `arms`, `cloth`, `set`, `curve`: spline / ease / ease_in / ease_out / snap / linear /
hold), `gait` (stance windows, contact distance and pitches, swing keys `[u, dz, height, pitch]`, a planted
pole butt), `speed_profile` (one-shot clips whose root speed changes), `keyed_cloth` (tracks the chain joints).
Every frame is solved: feet planted during stance move back at exactly the clip's speed (no sliding by
construction; the solver reports its worst reach error), arms and pole by two-bone IK.

## What is measured (and what is judged by eye)
Measured (`measure.py`, on the core's dumps): each chain's swing period and settling after a stop, and its
steady lean at constant speed (the core-vs-prototype finding); foot drift per ground contact in mm and the
lowest foot point; joint jumps at every clip change (pops); bone tips inside body capsules per variant
(`proto.count_penetrations`). Judged by eye (strips, silhouettes, ghosts, slow-motion, film): weight, line of
action, twins, the coat as bell / boards / rubber, the braid's pendulum, jelly, silhouette at game size.

## Rules kept
Nothing under `Sunturn/Source/Sunturn/Core/` or the shell is edited: the prototype copy of `st_anim.cpp` lives
only in `/tmp/sunturn-charmotion/patched/`. Renders run with `nice -n 10`, two threads, one at a time.
