# Brief: Lale moves — the first motion test (run, jump, strike; braid, scarf and coat on the core's springs)

From the creative director, 2026-11-27 (night). You are a senior character technical artist and animator on
SUNTURN (Gündöndü), an atmospheric 2.5D game FOR ADULTS (Unreal Engine 5; logic in a portable C++ core; art
through a Blender pipeline driven by code). A real, wanted, multi-hour job under the owner's standing brief;
carry it out in full.

## Why
Two sentences of the owner (translated) decide this job: *"Hair and such, the tortoise — they should move
beautifully when moving"* and *"Have you prepared the visual of our main character? I want you to go to
extreme lengths over it."* A character is not a statue on a sheet; the owner will believe in her when they
see her **move**. Tonight we find out, on the draft model, whether our whole chain can do it: a generated
figure with an 80-joint rig → our extra bones for hair and cloth → poses and clips authored as data → **the
game's own core computing every joint and every spring** → a film from the game's camera. Whatever model of
her is chosen later has the same 80 joints with the same names, so everything you build carries over.

## Decisions you work under (binding)
- `docs/design/DIRECTOR_NOTES.md` §8: **characters move by the core.** The core computes every joint; motion
  is authored by us as key poses and timing in the core's data formats; secondary motion is the core's spring
  chains on real bones; no engine sample clips, no motion capture, nothing of the engine vendor's.
- `docs/design/character/LALE.md` — her design. §5 is the list of what moves (bones, frequencies, behaviour,
  what must never happen), §7 the pole, §9 ten poses. A design team is revising this file tonight after three
  critics: read the version on disk when you start and again before your final pass; where it changed, follow
  the newer text and say so.
- `docs/design/ACTION.md` (the action layer; being finalised tonight): speeds, jump, the pole's moves and
  their timing. Use its numbers where it gives them; where it does not, assume walk 1.4 m/s, run 4.8 m/s,
  jump apex 1.15 m with about 0.38 s to the apex, and write down every assumption.
- `docs/design/DIRECTION_V2.md` §4.6c (secondary motion is first-class), `docs/ART_DIRECTION.md` (camera: she
  is about 18 % of the frame height, side-on from 16 m, long lens).

## What exists
- The draft figure: `pipeline/_explore/tripo_test3/chr_lale/rigged.glb` (also `rigged_export.glb`, `.fbx`):
  51k triangles, one mesh, one material, 80 joints with the Unreal mannequin's names (`root, pelvis,
  spine_01…05, neck_01…02, head, clavicle_*, upperarm_*, lowerarm_*, hand_*` + fingers, `thigh_*, calf_*, foot_*,
  ball_*`, twist joints), arms about 20° below horizontal. Facts about such files: meshopt-compressed (decode
  first: `pipeline/cozykit/tools/gltf_decode.mjs`, Node tools in `/tmp/sunturn-tripo-tools`, install line in
  `docs/COZYKIT.md` §4); normalised to a 1-unit box (she is 1.66 m); she faces +X; the coat is **fused to the
  body** (one surface; there may be no legs under it); the hair is a sculpted mass with a bun; Blender's glTF
  importer leaves objects in QUATERNION rotation mode. Downloaded data: parse, never execute.
- The core's puppet runtime (finished, tested): `Sunturn/Source/Sunturn/Core/st_rig.h/.cpp`,
  `st_anim.h/.cpp` — rigs with joints, sockets and **spring chains** (world-space, fixed 1/240 s sub-steps,
  gravity, wind, limits), clips as per-joint quaternion tracks, layers, look-at, breathing, lean, and
  `emit_joints` (every joint's world and parent-relative transform per frame). Formats:
  `docs/DATA_FORMATS.md` §4.1 (rig), §4.2 (clips), §9 P (the puppet dump). Tool:
  `native/build/st_puppet_dump --rig <id> --clip <name> --joints --move <m/s> --wind <m/s> ...` (build with
  `make -C native JOBS=2`); example data `Sunturn/Content/Sunturn/Data/rigs/stick.json`, `clips/stick.json`,
  generator `native/tools/gen_stick_puppet.py`.
- In the real engine (owner's PC) a skinned FBX of this kind was already posed by code, 80 bones per frame
  (`docs/handoff/pc_runs/2026-11-27/REPORT.md`, "Round 7").
- Posing helpers you may read but not edit: `pipeline/cozykit/prep.py` (`pose_figure`, pose files of format
  `sunturn-pose/1`, examples in `pipeline/assets/chr/poses/`); another agent is building presentation boards
  in `pipeline/character/` right now (read-only for you; its light rigs may be worth importing once they
  exist).

## Deliver

### 1. Her skeleton with our bones — `pipeline/charmotion/`
A small package (run from `pipeline/` with `/opt/sunturn/venv/bin/python -m charmotion.<tool>`), driven by a
spec file `pipeline/charmotion/specs/lale_draft.json` that you derive from LALE.md §5:
- read the rigged figure, bring it to metres with the feet at the origin and the core's facing (the rig
  format says: the puppet faces −Z at yaw 0), keep the generator's joint names;
- add our joints by spec: braid chain, temple strands, scarf end, coat skirt panels, bag, astrolabe on its
  chain (count and lengths from LALE.md; fewer is acceptable tonight if you say why);
- build our meshes by code: the **braid** (a real three-strand braid, tapering, with a tie; not a tube), the
  scarf's long end, a plain stand-in pole 1.95 m with a head (the design of §7 comes later), a simple bag;
  material: reuse her texture's colours for hair and scarf by sampling, so that nothing looks pasted on;
- **the coat skirt**: find the part of the fused surface that is skirt (below the hips, outside the leg
  volumes) and weight it to the panel chains so that the panels can part, swing and lift, while the legs —
  if there are legs inside — stay on the leg bones; if there are no legs under the coat, say so, and make the
  smallest honest repair (simple legs and boots tops inside the skirt, so that an open skirt does not show a
  hole). Weights by code (distance / heat-like falloff along the surface), smooth at the waist. Show the
  weights as pictures.
- the generated hair mass: keep the skull shell, cut or hide the sculpted bun if it fights the braid; say
  what you did.
- export: (a) the skinned figure with all joints as GLB for the previz and as **FBX** for the engine
  (`pipeline/_explore/lale/motion/lale_draft_rigged.glb/.fbx`, each under 8 MB; the engine imports skinned
  FBX, a skinned compressed GLB imports nothing there); (b) the rig in the core's format:
  `Sunturn/Content/Sunturn/Data/rigs/lale_draft.json`, with the rest pose taken from the bind pose, the
  sockets (`hand_r`, `hand_l`, `back`, `hip`), `look`, `breath`, `lean`, and one `springs` entry per chain with
  values derived from LALE.md's frequencies and damping ratios (state the conversion to the core's
  `stiffness` / `damping`, and check it by measuring the swing period in a dump).

### 2. Her first clips — `Sunturn/Content/Sunturn/Data/clips/lale_draft.json`
Authored as key poses (pose files in `pipeline/charmotion/poses/`) with timing and curves, baked to the
core's clip format by your tool. Work like an animator on a 2.5D game with a small figure: **few poses, strong
silhouettes from the side, exact timing, weight** — contact / down / pass / up for the walk and the run, a
clear line of action, the pelvis leading, arms opposing, the head stable; no floating, no sliding feet (give
each clip its true `root_speed` so the core can sync it). Tonight, in this order of importance:
1. `idle` (breathing weight shift, 4 s loop), `walk`, `run` (with the pole in the trail carry of LALE.md §7:
   the right hand at hip height, the pole near horizontal behind her — the left arm pumps);
2. `jump`: anticipation-free take-off, rise, apex (knees drawn, coat and braid floating), fall, land (deep
   compression, head two frames late), recover into the run;
3. `strike_overhead`: the two-handed carpet-beater's arc from behind to in front and back (wind-up short,
   contact pose long line from rear toe to pole head, a held frame at contact, follow-through);
4. if time allows: `turn` (plant and reverse), `kneel_light` (kneeling to the tortoise's lantern, back
   straight).
The braid, the scarf end, the skirt panels and the bag are **not** keyed: they move by the core's springs.

### 3. The core plays her
Use the real runtime, not a re-implementation: `st_puppet_dump` for single clips; for a sequence add your own
tool `native/tools/st_motion_dump.cpp` (a new file; one additive target in `native/Makefile`, noted in
`native/INTEGRATION_NOTES.md`) that plays a small script — stand 1 s, walk, run 2 s, jump, land, run, stop,
strike, idle — moving the root accordingly (a simple ballistic arc for the jump with ACTION.md's numbers), with
wind, and writes the same dump format with every joint's world and parent-relative transform at 60 Hz.
**You do not edit anything under `Sunturn/Source/Sunturn/Core/`.** Where the core's springs cannot do what
LALE.md §5 asks (collision with the thighs and the back, per-chain mass, twist limits, a ground plane, wind
noise), first show what happens without it; then, if the result needs it to be judged at all, prototype the
missing piece **in your tool, after the core's output** (clearly separated and switchable), and write the
exact requirement for the core team (`docs/handoff/reports/` in your final report: what, why, the algorithm
you used, the cost). The film must be labelled with what was core and what was prototype.

### 4. The pictures and the film — `previews/character/motion/`
Blender reads the dump and sets the armature's joints from it (no Blender animation, no Blender physics).
- **Strips** (the animator's tool; look at every one with the Read tool and fix the motion before going
  on): each clip as a contact sheet of evenly spaced frames from the side at game-camera proportions, plus a
  silhouette version; the run and the jump also as one wide frame with ghosted figures along the path (the
  arc of the pelvis, the head and the braid tip drawn as lines).
- **Weights and bones**: the skeleton over the figure; each chain's weights as a heat picture.
- **The film**: `lale_motion_test_01.mp4` (and a small looping `.gif` or `.webp` of the run alone): the
  sequence of §3 from the game's camera (side-on, long lens, she about 18–25 % of the frame height — you may
  frame a little closer than the game for this test and say so), at night on a plain dark street strip with a
  wall, lit by a small warm lantern near the ground that travels with her (as her tortoise's will not — it is
  a test light) and a cool sky rim, so that braid, scarf and skirt read against the dark. Size and samples
  chosen for this machine (see Conditions): 960×540 or 640×360, 24 fps, low samples with the denoiser. Then,
  if time allows, the same run by day.
- A 3× slow-motion strip of the landing and of the strike (the frames where cloth and hair make or break it).

### 5. For the real engine
`docs/handoff/briefs/lale_motion_pc_round.md`: what the helper on the owner's PC needs to play **your dump**
on **your FBX** in the real engine tonight — the existing experiment `Shell/SunturnSkelTest.*`
(`-SunturnSkelTest=pose`) writes parent-relative bone transforms each frame; a variant
(`-SunturnSkelTest=dump -SunturnSkelDump=<file>`) would read your dump and write those instead. Specify the
file to read (make a compact engine-side form of the dump: joint names once, then per frame parent-relative
position + quaternion in the ENGINE's axes and centimetres — do the conversion on this side and state it:
scene S metres, +X right, +Y up, +Z into the screen; engine = 100·(x, −z, y); see `st_coords.h` for the
core's own conversion functions and use exactly them), the frame rate, how root motion is carried, which
captures to take (a burst of frames of the run, the jump apex, the landing, the strike) and what each must
show. Do not write shell code yourself.

### 6. `pipeline/charmotion/README.md` and your report
How to rebuild everything from the generated file with one command; the spec format; what is measured (swing
periods, foot sliding in mm per step, penetration counts if you can count them) and what is judged by eye.

## How to judge your own work (be hard on it)
Watch for, and fix or report: sliding feet; twins (both arms or legs doing the same); a run without weight
(no down phase); the coat as a rigid bell or as rubber; panels through the legs; the braid through the
shoulder or standing out stiff; jelly after stopping; pops when a clip starts; a strike without a held
contact frame. The standard is not "it moves" but: *a stranger watching ten seconds would say this is a
particular woman with weight, and that the hair and the coat are beautiful to watch.* If the draft model
makes that impossible somewhere (fused coat, no legs, the bun), show exactly where, with pictures, and say
what the next model must be asked for — that is as valuable tonight as the film.

## Conditions
- Python `/opt/sunturn/venv/bin/python` (bpy 5.3 with Cycles on CPU, numpy, scipy, pillow); Node 22; g++ / clang
  through the native Makefile. No GPU: do not rely on EEVEE or Workbench. The machine has 4 cores shared with
  several agents tonight (some rendering): `threads = 2`, `nice -n 10`, **never two renders or builds at
  once**, leave no process running. Do the heavy rendering late; develop on single frames at 480 px and
  8–16 samples. Budget the film: at most about 200 frames; measure the time per frame first and choose the
  size so the whole film takes under 40 minutes.
- You write only: `pipeline/charmotion/**`, `pipeline/_explore/lale/motion/**`,
  `Sunturn/Content/Sunturn/Data/rigs/lale_draft.json`, `Sunturn/Content/Sunturn/Data/clips/lale_draft.json`,
  `native/tools/st_motion_dump.cpp` (+ the additive Makefile target and one note in
  `native/INTEGRATION_NOTES.md`), `previews/character/motion/**`,
  `docs/handoff/briefs/lale_motion_pc_round.md`, scratch under `/tmp/sunturn-charmotion/`. Nothing else: not
  the core, not the shell, not `pipeline/character/`, `pipeline/cozykit/`, `pipeline/assets/`,
  `pipeline/previz/`, not the design documents.
- Your two data files are picked up by the project's checks: `make -C native sim` (`st_sim --check-data`) and
  `make -C native schemas` must stay clean with them (if the schema or the loader rejects something you need
  — more than N joints, long names — do not bend the data silently: report it as a finding).
  `make -C native JOBS=2 test` is run by others too; a failing test in `tests/test_loc.cpp` belongs to
  another agent's work in progress.
- No git command that changes state. The director commits.
- Never put the owner's or the project's name into a web search or any outside service. Sunturn is original:
  do not copy the motion or the look of an existing character.
- Report honestly. Never describe a strip or a film you did not open; a film cannot be opened with the Read
  tool, so judge it through the strips made from the very same dump and say that this is what you did.

## Final answer (plain text, complete — it is saved as your report)
What you built and the one command that rebuilds it; the joint and spring table as delivered (and the
differences from LALE.md §5, with reasons); what the draft model allowed and what it did not (coat, legs,
hair), with the pictures that show it; each clip in two lines (timing, what works, what does not); what the
core's springs did well, what you had to prototype outside the core, and the exact requirements for the core
team; the measured numbers; the paths of the strips and the film; what the next generated model must be
asked for; what the PC round must show; your honest answer to: do the hair and the coat move beautifully yet,
and if not, what are the three changes that would get there.
