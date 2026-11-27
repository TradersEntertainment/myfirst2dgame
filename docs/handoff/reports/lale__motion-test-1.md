# Report: Lale's first motion test (single agent, 2026-11-27) — unchanged

## Lale's first motion test: report (charmotion, 2026-11-27 night)

**Short answer:** she moves. The core computes every joint and every spring chain, Blender only draws what the core dumps, and the whole chain rebuilds with one command. Do the hair and coat move beautifully yet? **Not yet.** The best version comes close:
- the coat reads as a dark column that splits into tails over her legs;
- the doubled braid loop swings;
- the hem opens like a bell in the jump.

But that best version uses keyed cloth plus two prototypes of mine. With the core's springs alone the cloth is either faked by a spring bug or a dull hanging column (both explained below).

The director's notes 1 and 2 and LALE.md v2 are folded in throughout: no scarf chain, 29 added joints, a 1.80 m pole carried low behind her, she faces screen right, and the keyed-cloth versus springs comparison. LALE.md has not changed since 20:27, and I worked from that version.

### What I built, and the one command
- **Package:** `pipeline/charmotion/`. Modules: `build_rig`, `bake` (with `skeleton` and `qmath`), `sequence`, `proto`, `measure`, `render`, `film`, `engine_dump`, `stick`, `build_all`. Also `specs/lale_draft.json`, `specs/lale_draft_clips.json`, 37 pose files in `poses/`, and `README.md`.
- **Rebuild everything:** `cd pipeline && /opt/sunturn/venv/bin/python -m charmotion.build_all`. That runs tools, rig, bake, dumps, measurements, pictures and the engine file. Add `--stages film` for the film.
- **On another figure with the same 80 joints:** add `--source <rigged_export.glb> --tag <id>`. Its rig and clips go to a private data folder under `_explore/lale/motion/<id>/`, never into the game's Data.
- **Run time on this machine:**

| Part | Time |
|---|---|
| Rig | 28 s |
| Bake | 30 s |
| Six dumps | 20 s |
| Measurements | 10 s |
| Pictures | ~12 min |
| Film (640×360, about 8.6 s a frame) | ~28 min |
| Day run gif | ~1 min |

  The finalists will take about 90 s each without pictures, or about 40 min with pictures and film.
- **Data files:**
  - `Sunturn/Content/Sunturn/Data/rigs/lale_draft.json`: 111 joints. Rest pose is the bind pose, rest rotations are identity. It has the `hand_r`, `hand_l`, `back` and `hip` sockets, `look`, `breath`, `lean`, `upper`, and 10 spring chains.
  - `Sunturn/Content/Sunturn/Data/clips/lale_draft.json`: 1.9 MB at 120 fps (the strike's timing needs 120 Hz).
  - `st_sim --check-data` is clean (35 files) and `make schemas` passes both files.
- **New tool:** `native/tools/st_motion_dump.cpp`, plus one additive Makefile target and one note in `native/INTEGRATION_NOTES.md`.
  - It plays a scripted sequence on the real `st::Puppet`: ground speed with acceleration, a ballistic jump arc, and hit-stop.
  - It writes the §9 P dump plus `"l"` (every joint's parent-relative transform) and per-frame clip, speed and frozen flags.
  - It feeds her apparent wind (field minus her own velocity) through the core's own wind input.
  - `make -C native JOBS=2 build/st_motion_dump` failed early in the night because another agent's `st_world` was mid-edit. It builds now, and its output is byte-identical to the build I used meanwhile.
- **Engine file:** `pipeline/_explore/lale/motion/lale_motion_test_01.engine.json` (60 Hz, 479 frames, UE centimetres and axes).
- **Engine brief:** `docs/handoff/briefs/lale_motion_pc_round.md`.
- **Exports:** `_explore/lale/motion/lale_draft_rigged.glb` (3.5 MB) and `.fbx` (6.4 MB, textures embedded, real size in metres).

### Joints and springs as delivered
80 generated joints + 29 ours + the pole prop (`pole`, `hood`) = **111**. In the core's units, stiffness = (2πf)² and damping = ζ.

| Chain | Joints | Stiffness | Damping (LALE) | Gravity | Limit per bone (LALE) | Wind |
|---|---|---|---|---|---|---|
| braid | braid_01–04, from `head` | 32 | **0.8** (0.35) | 1.2 | **15** (30) | 0.05 |
| strand_l / strand_r | 2 + 2, from `head` | 191 | 0.2 | 0.3 | 25 | 0.25 |
| coat_fl | 01–04 from `pelvis`, at 0.88 / 0.755 / 0.63 / 0.505 m | 48 | **0.85** (0.5) | 1.3 | **13** (25) | 0.12 |
| coat_fr | same heights | 57 | 0.85 | 1.0 | 13 | 0.14 |
| coat_bl / coat_br | same heights | 77 | 0.85 | 1.0 | 13 | 0.16 |
| bag (morning only, hidden tonight) | bag_01–02 | 39 | 0.6 | 2.0 | 15 | 0.03 |
| astro | astro_chain, astro_disc | 101 | 0.3 | 1.0 | 20 | 0.02 |
| watch | 1 bone | 355 | 0.5 | 1.0 | 15 | 0 |

Differences from LALE v2 §5, and why:
- **Damping and limit for braid and coat are tuned.** I measured that the core applies both per bone, and four bones add up. With LALE's values the hem and braid swung 90–100° on a hard stop and rang for 3–4 swings. LALE's values are kept in the spec as `lale_*`.
- **No tip joints.** The core gives the last bone of a chain a default tip 0.1 m down its own -Y axis. With identity rest rotations that means straight down, which suits every chain here.
- **Temple strands use the generator's own two locks** (284 and 167 vertices), not new 0.10 m cards.
- **No collar or lapel bones, no scarf bones** (the draft's scarf is fused into the body).
- **The pole is a keyed prop joint on `hand_r`**, not a rigid part set. Its pose per clip is solved from a pole angle and a grip point, and the left hand goes onto the shaft by IK.
- **Wind response per chain is my own number.** LALE gives none.

Measured swing frequency of each chain tip after a stop from 2 m/s:

| Chain | LALE f | Core as it is | Core + limit fix |
|---|---|---|---|
| braid | 0.9 Hz | 0.49 Hz | 1.31 Hz |
| coat back | 1.4 Hz | 0.81–0.91 Hz | 1.05 Hz |
| coat front | 1.1–1.2 Hz | 1.00 Hz | 1.03–1.06 Hz |
| strands | 2.2 Hz | 2.12 Hz | 2.14 Hz |
| astrolabe | 1.6 Hz | 1.77 Hz | 1.62 Hz |
| watch | 3 Hz | not measurable with this test | not measurable |

Settling is 2–3 half-swings, which meets LALE's one and a half swings. The stiffness-to-frequency formula holds for one bone. Chains with heavy damping swing slower; if the 1.4 Hz back tails matter, raise their stiffness by about 1.7×.

### What the draft model allowed, and what it did not
Pictures: `lale_skirt_weights_before_after_run.png`, `lale_weights_heat.png`, `lale_skeleton.png`, `lale_coat_length_long_vs_knee_run_gamesize.png`.

- **Legs exist under the coat only below 0.585 m** (886 vertices). Above that the thighs are fused into the coat surface.
- **The generator's weights put the skirt on the legs.** All 7,088 outer skirt vertices carried more than 0.3 leg weight, and pelvis weight averaged 0.04. In a run the skirt moves like trousers; the before strip shows it.
- **What I did to the skirt:**
  - stripped the leg weight;
  - re-weighted the skirt to pelvis plus the 4 chains (sides blended between front and back, falloff along the chain, 8 rounds of smoothing on the surface);
  - cut a real vent (48 edges, back centre, hem to 0.70 m);
  - gave the 7,774 vertices duplicated along texture seams identical weights (they had opened as cracks);
  - added simple charcoal trouser legs inside the skirt.
- **Leg weight left on the skirt below the hip line:** 125 of 9,605 skirt vertices, at the leg/skirt junction inside the coat. The 0.86–0.93 m hip band keeps the generator's weights on purpose, as the blend.
- **The "bun" is a red scarf knot fused at the nape.** The hair ends at 1.52 m. The doubled braid loop (about 0.25 m, 4 bones, 2.2k triangles, tied with a wick-coloured band) is tied at the hair's edge and hangs over the knot.
- **The scarf has a long fused front end over the chest**, against LALE v2. It cannot be removed without opening a hole.
- **Coat length:** hem at 0.373 m against a knee joint at 0.47 m. The design wants 0.42 m, so the draft is only 4.7 cm longer. The knee-length cut shows little difference at game size (196 px); the knees read in both.

### Each clip (all authored facing screen right, at 120 fps; foot drift measured on the core's dump)
- **idle (4 s loop):** weight on the left leg shifting toward centre, pole planted upright, a slow breath. Quiet, but the weight shift barely reads at game size. There are no hands-in-pockets.
- **walk (1.067 s cycle, 1.4 m/s):** opposed arm, the staff's butt taps every second step. Feet drift 11–28 mm per contact because the long toe-off is at the edge of the leg's reach. Starting from idle the feet slide 280 mm: there is no start clip.
- **run (0.70 s cycle, 3.6 m/s), with run_keyed:** contact/down/pass/up, pelvis leading, left arm pumping, pole carried low behind with the flame end at about 0.9 m. Feet drift 0.1 mm per contact. The right arm is locked by the pole, and the arm swing could be bigger.
- **jump (1.033 s), with jump_keyed:**
  - the tool drives the root arc: 4.87 m/s up, rising gravity 12.49, falling gravity 22.5 m/s²; apex 0.95 m at 0.39 s, touchdown at 0.68 s;
  - no anticipation, deep compression (0.20 m at 0.775 s), the head dips late, and the clip ends on the run's first frame; the pop there is fixed;
  - landing drift is 2.3 mm;
  - the keyed hem flare at touchdown is a little too wide.
- **stop (0.30 s, 3.6 → 0 m/s in 0.12 s):** feet planted with 0.0 mm drift. The coat swings forward and settles in about 0.2 s.
- **strike_overhead (0.208 s):**
  - ACTION timing: startup 3, active 8, recovery 14 steps; contact on frame 7;
  - the 8-step hit-stop comes from the tool, not the clip (frozen t 6.35–6.40);
  - the arc runs from behind her head, through vertical, to the contact at 25° above horizontal, then to −35°;
  - the contact pose is one long line, both hands on the shaft;
  - the rear foot misses its target by up to 25 mm.
- **Not done:** turn, kneel_light.
- **Biggest jumps at clip changes** (frame-to-frame movement of hands, feet and head):

| Change | Largest jump | Typical |
|---|---|---|
| idle → walk | 218 mm | 2 mm (the start slide) |
| walk → run | 58 mm | 21 mm |
| run → jump | 111 mm | 22 mm |
| jump → run | 46 mm | 27 mm |
| run → stop | 94 mm | 23 mm |
| stop → strike | 436 mm | 15 mm (the strike's 3-step wind-up itself, as authored) |
| strike → idle | 118 mm | 13 mm |

### What the core's springs did well, the bug I found, and what I prototyped
**Did well:** stable at any frame rate, cheap, true lag on starts and stops, and the per-chain frequencies are respected.

**Bug (measured):** a chain that reaches its limit stays pinned there for as long as the root moves at constant speed. At a steady 1.4 m/s the lean is:
- braid +33°, strands +50°;
- coat +34–52°;
- astrolabe +40°;
- bag +30°.

The cause is that `step_springs` halves the absolute velocity when it clamps (`s.v *= 0.5f`). Damping it relative to the target fixes it (`s.v = target_vel + (s.v - target_vel) * 0.5f`); with that one line the lean drops to between −10° and +3°.

**Prototyped, outside the core, clearly labelled:**
1. That one-line fix, in a copy of `st_anim.cpp` compiled into the scratch folder only (`st_motion_dump_fix`).
2. `proto.py`, applied after the core's output: capsule push-out (thighs and calves for the coat; spine, neck and head for the braid) plus a ground plane. It has no memory between frames.

**The A/B comparison you asked for** (`lale_compare_run_variants.png`, `lale_compare_jump_variants.png`, same camera). "Hits" below means bone tips inside the leg capsules during 1.6 s of run (193 frames).
- **(a) Springs only, core as it is:** looks lively, but the life is the pinning bug. Front panels inside the thighs: fl 324 hits, fr 330.
- **(a′) Springs only, with the fix:** honest physics and a dull hanging column. Merely acceptable.
- **(b) Keyed tails and braid + core springs:** the liveliest look, but sitting on the bug.
- **(b′) Keyed + fixed springs:** close to beautiful.
- **(c) (b′) + capsule push-out:** the cleanest. Front-panel hits fall from 312/350 to 59/45.
- **Authoring cost:** springs only, zero per clip after about 30 min of tuning once. Keyed cloth, about 15 min for the run and 25 min for the jump with these tools. The push-out costs nothing per clip.

**Requirements for the core team:**
1. The limit-clamp fix above. Zero cost; for a native test, run a chain at constant root speed and assert zero lean.
2. **Capsule collision.** A list of (joint a, joint b, radius) per chain. After the length constraint in each sub-step: push the tip out to the capsule's surface, keep the bone length, remove the inward component of its velocity relative to the capsule. About 430 point-to-segment tests per 60 Hz frame for her, which is negligible.
3. **Ground half-space** (needed for the kneel and the landing hem): the same projection.
4. **Air drag per node, against the node's own velocity**, in place of my workaround (the root's velocity fed through the wind input).
5. **Chain-level controls.** Either document that limit and damping act per bone, or add `limit_total` and a taper of mass and damping toward the tip (LALE wants a lighter tip).
6. **`set_spring_weight(chain, w, fade_s)`** (LALE asks for it; not tested here).
7. **Twist limit** (not measured).
8. **Format:** fps per clip, or dropping constant tracks. A single fps for the whole file forces 120 fps everywhere and 1.9 MB.
9. **Mirroring** (whole character with her facing): either mirrored clip variants from the bake (the mirror function exists) or a joint-pair table in the rig plus `Puppet::set_mirror`. The PC round tests negative scale on a skinned mesh.

### Measured numbers
Full results: `previews/character/motion/lale_motion_measurements.json`.
- Foot drift per contact: run 0.0–0.1 mm, stop 0.0, landing 2.3, strike 8.6, walk 11–28. Lowest foot point −8 mm.
- Bone tips inside body capsules in the jump, before → after push-out: fl 148 → 55, fr 148 → 9, braid 57 → 2.
- Judged by eye: weight, twins, bell or boards, jelly, silhouette at game size.

### Pictures and film
All in `previews/character/motion/`:
- **Every clip** (contact sheet plus silhouette): `lale_strip_{idle,walk,run,jump,stop}.png`, `lale_strip_strike_120hz.png`.
- **Ghost frames with the arcs of pelvis, head and braid:** `lale_ghost_run.png`, `lale_ghost_jump.png`.
- **3× slow motion:** `lale_slowmo_landing.png`, `lale_slowmo_strike.png`.
- **The A/B comparisons:** `lale_compare_run_variants.png`, `lale_compare_jump_variants.png`.
- **Skin and skeleton:** `lale_weights_heat.png`, `lale_skeleton.png`, `lale_skirt_weights_before_after_run.png`, `lale_coat_length_long_vs_knee_run_gamesize.png`.
- **The film:** `lale_motion_test_01.mp4`.
  - 192 frames, 24 fps, 640×360, 10 samples with the denoiser.
  - At night: a travelling warm lantern near the ground and a cool rim from behind.
  - She is about 30% of the frame height, closer than the game's 18%.
  - It shows variant (c), with a caption bar saying what is core and what is prototype.
  - I judged it from the strips of the same dump and from sheets of its own frames, not by playing it.
- **Run loops:** `lale_run_loop.gif` (night) and `lale_run_loop_day.gif`.

### What the next generated model must be asked for
1. A coat skirt that is a separate shell from the hip down, with a real back vent, not welded to the legs.
2. Full trouser legs up to the hip under the coat.
3. Hem at 0.42 m.
4. A bare neck with a close band: no fused front scarf end, no scarf knot at the nape.
5. Hair ending clean at the nape, so the braid has somewhere to be tied.
6. A mesh without split seams (we unify them, but it costs a pass).

### What the PC round must show
Our dump played on our FBX through a `-SunturnSkelTest=dump` variant. Captures: a run burst, the jump apex, every frame of the landing and the strike, a full recording, and one frame with the component's X scale at −1 to test mirroring. The brief spells out the import checks, the per-bone formula and the frame numbers.

### Do the hair and coat move beautifully yet?
No. The coat is acceptable to good only when its arcs are keyed and the core's springs have the fix and a collision step. The braid is a believable loop but small at game size, and the scarf adds nothing. Three changes would get there:
1. **In the core:** the one-line limit fix, capsule and ground collision, and per-node air drag. Then springs alone give real trailing and real settling, instead of a column or a bug.
2. **In the model:** a separate skirt shell with a real vent, legs underneath, and a clean nape and neck.
3. **In the authoring:** keep keying the big arcs (path b), with limits set per chain rather than per bone.

