# The heroine's body, stage 2 — she stands in the game: one skeletal mesh posed by the lab's own numbers

From the creative director, 2026-11-29. One engineer (portable C++, the Unreal shell, the editor's Python, the
asset pipeline). Working copy: the one the director names. Two reviewers read your work after you.

## Why
The owner asked for the generated heroine on the game's motion, then chose her look himself (a woman in brass and
leather with a long teal coat; our own figure `r3_e`, rigged, `pipeline/_explore/lale_round3/r3_e/rigged_2k.glb`).
Stage 1 built the portable half (`docs/handoff/reports/body__stage1_PROGRESS.md`; read it whole): the lab takes a
figure's measures from its rest file, `Shell/Demo/st_lab_body.{h,cpp}` turns the lab's joints into each driven
bone's change from rest and steps the springs of coat and hair, and the drafts already show her in the game's frame
(`previews/character/body/r3_e_ilk_vurus_taslak.jpg`: open it first). In the game she is still the pale capsule
figure. This stage puts her body into the game. An animator is re-authoring the motion for her body in another
working copy at the same time (`/home/user/wt/feel-j`: `st_lab_figure.*`, `st_lab_body.*`, `pipeline/body/`,
the draft scripts): you do not wait for that and you do not edit those files beyond what this brief names.

## The rule that does not move
The lab's rules, its collision, every strike point and the four records' digests stay byte for byte. With no body
imported the game is exactly what it is today (the capsule figure with pass O's measures).

## What to build
1. **Her body as an asset of the project.** The body the recipe exports (`pipeline/body/out/<tag>/<tag>_body.glb`
   with `manifest.json`: bone names, rest transforms; today for the tags `h1` and `r3_e`) reaches the engine by the
   road the kit's meshes take (`pipeline/cozykit/`, a sidecar, `Sunturn/SourceAssets/`, the headless
   `sunturn_setup.run_blocking()`), as a **skeletal mesh with its skeleton**, into a folder that is cooked and
   stays in the owner's zip (as `Gen/Kit` does). Read first how the project already imported a skeletal figure
   once (`Sunturn/Source/Sunturn/Shell/SunturnSkelTest.cpp`, the facts in `docs/ue_api_facts.json`, the setup's
   importer): reuse what is marked verified there. If the engine's importer may need one of two routes (the
   glTF as exported, or an FBX of the same rig written by Blender), ship both and let the setup try them in a
   fixed order and log which one made a skeletal mesh with how many bones; never guess silently. Lit materials
   from her own textures, as the kit's.
2. **Which figure the game wears is data.** One small data file names the tag, the rest file and the asset
   (`r3_e` now). The rest file the lab reads is the same file Blender wrote; a test proves the copy is byte-equal.
3. **The lab hands the shell her pose.** When a body is set, the lab takes her measures
   (`set_figure_measures(figure_measures_of(rest))`), runs the solve and the springs every step (also through a
   freeze, as its cloth does) and puts the result into its world view: the pelvis position and each driven
   bone's change from rest, in scene space, with the bone names in a fixed order. Presentation only, outside
   every digest. Mind `docs/BUGS.md` B-030 (the probe's state and the 64 KB limit; the lint rule `uht-offset`).
4. **The shell poses one skeletal mesh**, thin and conservative (every line follows a pattern `SunturnSkelTest.cpp`
   or `SunturnProbeDemo.cpp` already uses; `bash native/mock_compile.sh` must pass): when the body's asset is in
   the manifest, the capsule parts of her figure are not drawn and one posed skeletal mesh is; each frame every
   driven bone gets its reference pose turned by the lab's change from rest, converted to Unreal's axes
   (Unreal = 100·(x, −z, y); the stage 1 report's section on the engine's side has the conversion and a bone
   already worked out in Unreal axes), parent first. Her pole, its flame and the ribbon stay as the lab draws
   them. With the asset missing, the capsules are drawn as today: the fallback is proved in a test.
5. **Two reference stills for the PC**, rendered here from the same numbers the game will get: her rest pose and
   the first strike's contact (showpiece step 126), from the lab's camera, each as the draft tool draws them and
   as a plain close-up of her alone (`previews/character/body/<tag>/pcref_rest.jpg`, `pcref_126.jpg`), with the
   Unreal-axes transform of three named bones written beside them.
6. **Tests and data.** The lab's suite gains: the data file's figure exists with its rest file and sidecar; the
   world view's bones equal `solve_body`'s output for the same step; the fallback; nothing changes with no body.
   `probe_feel.json` regenerated. Five configurations green, the mock compile green, the editor setup tests
   green, the four digests unchanged, then the gate in working-tree mode.
7. **The PC brief** `docs/handoff/briefs/feel_lab_pc_roundBody.md`, modelled on
   `docs/handoff/briefs/feel_lab_pc_roundKit.md` (its silent-path lines and its capture-proof rule word for
   word): the headless import and what its log must say for the body (skeletal mesh, bone count, which route);
   **the axes proved with two stills before anything else is judged** (the rest pose and step 126 beside item
   5's references: is she upright, facing +X, feet on the lane, the pole's head at the lamp); the four replays
   and their digests; the frame rate as the median of three starts; stills at the showpiece's marks beside the
   drafts; the fallback proved by renaming her asset for one start; the questions: does she read at the game's
   size against the dusk (give the mean brightness of her figure's patch beside the lit lane, for the director's
   decision about a fill light); do coat and hair move or tear; do her hands meet the pole; the owner's zip with
   her inside, proved from the container listing, only if she looks right.
8. **Reports.** `docs/handoff/reports/body__stage2_PROGRESS.md` kept current after every step;
   `docs/handoff/reports/body__stage2_final.md`: what the shell does now in ten lines, every Unreal call you
   added with the place whose pattern it follows, what is unverified until the PC round, what is weak. Three
   Turkish lines for the owner first.

## Not in this stage
The motion itself, the coat's and hair's rules, the draft scripts (the animator's). Her staff with a clock (a piece
exists, `pipeline/_explore/lale_round3/r3_staff/`; it is fitted by the animator and enters the game in the next
stage: leave the pole's drawing as it is, and say in the final report where a staff's mesh would hook in). New
generation. The kit and the street.

## Rules
Portable code rules of `docs/TECH_SPEC.md` for everything under `Core/` and `Shell/Demo/`. Assets only through the
pipeline; look at every picture you produce. Never run a state-changing git command. At most 2 build jobs; every
Blender command under `nice -n 10` with at most 2 threads, one at a time.
