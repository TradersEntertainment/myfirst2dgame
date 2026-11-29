# The heroine's body, stage 1 — the lab's figure takes her measures, her coat gets bones, one set of numbers drives Blender and the game (the portable half)

> **Changed by the owner the same afternoon (`docs/design/DIRECTOR_NOTES.md` §58): `lale_r2_h1` is NOT the
> heroine.** He saw her on the game's motion and rejected her; a new round of figures is asked for
> (`docs/design/character/lale_r3_gen.json`: one striking adult woman in four outfits, two of them rigged).
> **Only "Foundations" (items 1 to 5) is built now, and everything in it must take another figure by changing one
> path:** a figure's measures enter the lab as data read from that figure's rest file, never as numbers typed
> into the code; the skirt tool finds a skirt by rule, and a figure without one (a short jacket, a waistcoat)
> passes through it untouched; hair that hangs free (a braid, a ponytail) gets a chain of its own, driven by the
> lab's own braid points, when the figure has one. `lale_r2_h1` is the test body only. "The motion on her body"
> (items 6 to 8) and the jury wait until the owner has chosen his figure.

From the creative director, 2026-11-29. Two people in turn in one working copy (the one the director names):
first an engineer (the foundations), then an animator who is also an engineer (the motion on her body). A blind
jury sees the result.

## Why
The owner (2026-11-29): the figure in the game "is not the generated heroine, is it? It looks very bad; the
movement is close to right; will you put the generated heroine on top of it?" Two juries of passes N and O said
the same of the pale capsule figure: "a flat paper doll", "a simple puppet", and gave 6. The study
(`docs/handoff/reports/body__wear_study.md`; read it whole; open `previews/character/body/h1_strike_close.jpg`,
`h1_run_game.jpg` and `h1_kneel_close.jpg` first) proved that the lab's joints can drive the generated figure
`lale_r2_h1` by its own 80-joint rig, and named what breaks. **She is the heroine the owner will see** (he has
said: no new generation for now). This stage repairs what breaks, in the portable code and in Blender. The
engine's side (one posed skeletal mesh in the shell) is the next stage and is not yours.

## What the study found (the order of your work follows it)
- **The root fault is proportion.** The lab's figure has legs of 0.91 m against her 0.71, arms of 0.53 against
  0.46, hip joints at 0.99 against 0.83. So the pole's head lands 0.14 m under the lamp, a planted pole sinks into
  the lane, limbs lock straight when they cannot reach, and the kneel of pass O is lost.
- **The coat is the biggest visual fault.** The generator weighted its skirt to the thighs: a stiff board on the
  forward thigh, a flap lifted by the trailing one, a sack in a crouch. No bell anywhere.
- **The hands** are fused paddles; the free hand is flung open in gestures that a capsule could carry and a real
  arm cannot; the gaze is not on the lamp at the contact.

## What to build

### Foundations (the engineer)
1. **The lab's frames, exact.** `LabFigure` gives its pelvis, chest and head frames through a public accessor
   (the study had to derive them). Presentation only: the rule and the four records' digests do not move.
2. **Her measures as the figure's measures.** The lab's figure takes her segment lengths and joint heights from
   the study's table (`pipeline/body/rest_h1.json` is the source; one file feeds Blender and the game: say how
   the lab carries it, in the way its other data is carried). With her measures in, the solve's lowering of the
   pelvis and its reach shortfalls must fall to nothing in a standing pose: show the numbers before and after.
   The poses will look wrong until the animator has been through them: that is expected; list what you see.
3. **The solve's C++ twin**, `Shell/Demo/st_lab_body.{h,cpp}` (namespace `stdemo`, the portable rules of
   `docs/TECH_SPEC.md`): joints and frames in, each driven bone's change from rest out, in scene space, as
   `pipeline/body/solve.py` does line by line. Tests in a file of their own (`native/demo/test_body.cpp`):
   the reference's three test poses to 1e-4, the rest pose in gives rest out, rotations proper, lengths kept.
   A tool command of its own (`feel_tool dump-bones <record> --from <step> --to <step> [--every n]`, in a source
   file of its own with a two-line registration) writes the bones as JSON. **From now on the Blender strips are
   driven by that dump**, never by the Python solve: what a draft shows is what the game will pose.
4. **The coat's bones and springs.** In Blender by code (`pipeline/body/`): eight chains of three bones round
   the skirt, parented to the pelvis and never to the thighs; the skirt's vertices re-weighted to them (say how
   you tell skirt from trouser on a fused mesh, and show the weights as a picture). In the portable code: each
   chain bone a damped angular spring in the pelvis frame (the study's 3d gives starting numbers), a tilt outward
   that grows with her speed and in the air (the bell), a collision against the thighs, a ring distance so that
   the hem stays one round bell; the back chain may follow the lab's own coat tail. Deterministic, stepped with
   the lab, outside the rule and outside every digest; it keeps moving through a freeze as the lab's cloth does.
   The body with its new bones is exported for the next stage (`pipeline/body/out/`, under 8 MB, with a manifest
   of bone names and rest transforms).
5. **Drafts that are the game's frame.** The jury's strips of pass O (`native/demo/draw_breath.py`, strips 1 to
   8: the same steps, crops, scale, "×n" marks) with **her rendered body in place of the capsules**: one small
   hook in `draw_breath.py` (a module of its own, `native/demo/draw_body.py`, and a three-line call site: another
   pass is editing `draw_breath.py` at the same time) that pastes a sprite of the posed body, rendered from the
   lab's camera in the dusk's light (cool from the sky, warm where a lit lamp is near: use the lamps the dump
   says are lit), under the breath's glows. One render at a time; cache sprites by step.

### The motion on her body (the animator)
6. **Every pose is authored for this body.** Go through the showpiece move by move with the close strips: the
   run at 4.8 m/s on her legs (cadence, stride and flight must be a run, not a shuffle), the jump, the strike
   (the snap, the long bow at the contact, the recoil, the coil), the chain, the vault's plant and pivot, the
   landing's fold, **the kneel that ends a breath (her knee is on the stone, the pole planted beside her)**, the
   roll. The pole's head is on the lamp at the contact and a planted pole stands on the lane. A limb never locks
   straight to reach: the body goes there. The rule's points, the records and their digests do not move; the
   planted foot's slide stays zero; the pops ceilings may only go down (a count above its ceiling is repaired in
   the motion, not in the ceiling).
7. **Hands, free arm, gaze.** With fused fingers a hand has two attitudes: on the pole (the palm along the pole,
   the wrist rolled so that the hand reads as holding) and off it (relaxed, in line with the forearm). The free
   arm of a strike is a counterweight with a soft elbow, not a flung paddle. Her head is on the point she strikes
   from the snap to the contact.
8. **The coat reads as a coat.** Tune item 4's springs on the strips: at a walk it hangs, at a run it opens
   behind her and swings, in the air it bells, at the kneel it settles round her. Nothing passes through her
   thighs. If the generated mesh cannot give this, show the best strip and say exactly what stops it.

## The jury
Three blind viewers, the eight strips of two versions side by side: today's capsule figure (pass O, drawn by
`draw_breath.py` from the build you copy to `/tmp/feel_tool_passO` before you change anything) and her body.
The gate is the standing one: 8 of 10 on "exciting" and on "want to go on watching", nobody under 7. Two rounds
at most.

## Not in this stage
The Unreal shell, `st_feel_lab.{h,cpp}`'s strip data, `pipeline/playkit/`, `pipeline/cozykit/`,
`Sunturn/Content/Python/`: another pass (the generated lamps and ground going into the game) is editing those
right now. The rule. New generation. Her face and her textures.

## Rules
Portable code rules for `Shell/Demo/`. Never run a state-changing git command. At most 2 build jobs; builds and
tests under `nice -n 10`; every Blender command under `nice -n 10` with at most 2 threads, one at a time; small
test renders before a long one; anything over five minutes in the background (then wait). Look at every picture
you produce. Keep `docs/handoff/reports/body__stage1_PROGRESS.md` current after every step. The final report
`docs/handoff/reports/body__stage1_final.md` says what was built, what the jury said, what is unverified until
the engine has posed her, and what is weak; three Turkish lines for the owner first.

## Done when
The lab's suite in five configurations and the mock compile are green, the four digests are unchanged, the eight
strips of her body are under `previews/character/body/stage1/`, and the jury has seen them.
