# The lab's motion wears a generated body (study)

From the creative director, 2026-11-29. One character technical artist who is also an engineer (Blender by code,
some mathematics). You work in the main checkout `/home/user/myfirst2dgame`, in new folders of your own only.

## The owner's words (2026-11-29)
**"görüntülerde lale tripo çizimi lale değil dimi, çok kötü çünkü; hareketler falan okeye yakın; üstüne tripo
çizimi laleyi mi yerleştireceksin"**: the figure in the game is not the generated heroine, is it? It looks very
bad; the movement is close to right; will you put the generated heroine on top of it? The answer is yes, and this
study is the first step: prove in pictures that the motion we have can wear a generated body, and find what breaks.

## What exists
- **The motion.** `Sunturn/Source/Sunturn/Shell/Demo/st_lab_figure.{h,cpp}` computes her pose every step (her
  joints, the pole in her hands) from the game's state; the lab draws it as pale capsules (the game today:
  `docs/handoff/pc_runs/2026-11-29/feel_lab_roundN/hit_*.jpg`). `native/demo/build/gcc20/feel_tool` is built for
  you (do not rebuild; another agent reads it): `dump-breath <record> --style on --from <step> --to <step>
  [--every n]` writes the frames as JSON, `figure-measures` her measures; the records are
  `native/demo/feel_playthrough*_replay.txt`; `native/demo/draw_breath.py` shows how the drafts read a frame.
  Another pass is changing the strike's poses in another working copy right now: the lab's code is read-only for
  you.
- **Bodies.** Generated figures of earlier rounds, some with rigs: `pipeline/_explore/lale_round1/`,
  `pipeline/_explore/lale_round2/` (each with `REPORT.md` and `manifest.json`), sheets under
  `previews/character/`. What earlier motion work learned about them: `docs/handoff/briefs/lale_motion_rnd.md`
  and the reports it names, `pipeline/charmotion/` (read for ten minutes, not an hour).
- **The body the owner asked to see** ("ters lale": her grandfather's coat gathered at the waist, opening like a
  bell when she runs) is not generated yet: `docs/design/character/lale_ters_gen.json` waits for his approval on
  his PC. Until it comes, take the best earlier figure as the stand-in body. What you build must take the new one
  by changing one path.

## Questions, to be answered with pictures you have looked at
1. **Does it carry?** In Blender, by code: bind the stand-in to a skeleton that the lab's joints can drive (its
   generated rig, or an armature of our own built on the lab's joints and bound with automatic weights: choose
   after trying, say why), drive it from the dumped frames (a bone aims from its parent joint to its child joint;
   its roll comes from the limb's bend plane; pelvis, chest and head as the lab gives them), and render strips of
   the showpiece record at the game's own size (the frame is 16.4 m wide at her plane: she is small) and close:
   the run, a jump, the first strike (steps 116 to 162), a stretch of the long line (286 to 380), the landing, the
   vault. Beside each strip the same steps as the capsule figure.
2. **What breaks?** Proportions (the lab's limb lengths against the mesh's), twists at shoulder, wrist and hip,
   the hands on the pole, the feet on the ground, the head and the gaze, hair, and above all cloth: a coat or a
   skirt on bones that only know legs. Name each fault with strip and cell.
3. **What does the game need?**
   - from the generator: the rest pose, what must not be in the mesh (the pole, a bag), what the hem and the hair
     must be for our bones to move them: words the director can add to the figure's brief;
   - a **portable solve**, joints in and bone transforms out in scene space (metres, +X right, +Y up, +Z into the
     screen), written as a short Python reference that a C++ twin in the lab will mirror line by line, with the
     numbers of three test poses;
   - the shell's side in a paragraph: one skeletal mesh posed bone by bone each frame from that solve (Unreal is
     100·(x, −z, y)), and the smallest PC test that proves the axes (the rest pose and one known pose as stills);
   - cloth and hair: which extra bones, driven by which simple springs, would give the bell of the coat.
4. **The honest look.** Where is the body worse than the capsules (stiff, broken, uncanny), where is it already
   better, and what are the three changes that would do most for it?

## Outputs
Code in a new package `pipeline/body/`; strips as JPG under `previews/character/body/`; the report
`docs/handoff/reports/body__wear_study.md` (three Turkish lines for the owner first; then the answers; the one
command that rebuilds the strips); `docs/handoff/reports/body__wear_PROGRESS.md` kept current after every step.

## Rules
New files only, under `pipeline/body/`, `previews/character/body/` and the two report files. Edit nothing that
exists. Never run a state-changing git command. This machine has 4 cores and three other agents work on it:
**every Blender and build command under `nice -n 19` with one thread**, one render at a time, small test renders
before a long one, anything over five minutes in the background (then wait for it). Look at every render you
produce. Nothing copied from an existing game. The python is `/opt/sunturn/venv/bin/python` (bpy, numpy, pillow,
scipy).
