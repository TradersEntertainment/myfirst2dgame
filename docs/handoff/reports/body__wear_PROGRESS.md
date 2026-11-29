# body__wear — progress (the lab's motion wears a generated body)

Brief: `docs/handoff/briefs/body_wear_study.md`. Code: `pipeline/body/`. Strips: `previews/character/body/`.
Scratch (rebuildable): `/tmp/sunturn_body_work/` (decoded GLB, rest JSON, .blend, cells), `/tmp/sunturn_body_build/` (our dumper).

## Steps
1. **Done.** Read the brief, the lab's `FigureSkeleton`, `feel_tool dump-breath`. The breath JSON carries only the
   capsule parts (2D + layer depth), not the 3D joints, so I wrote our own dumper
   `pipeline/body/tools/body_dump.cpp` (built by `tools/build_dump.sh` into /tmp, nice 19, one job) that replays the
   showpiece record exactly like dump-breath and writes the full 3D skeleton, feet, chains, camera, parts and world
   parts. Its capsule parts equal feel_tool's to 5e-5 at step 126 (same sources); the replay ends on its digest.
   Index 0 of every pair is her LEFT (`grip_` comment in st_lab_figure.h), her left is +Z when she faces +X.
2. **Done.** Coordinator (owner): no new generation for now; the body chosen is the heroine he will see. Read the
   round-2 report, the finalist sheet and the quick-look sheet: round 1 left no usable mesh; of round 2, h1 (the
   only single-breasted coat, the bun, A-pose ~40 deg, separate trousers) is the report's first pick, h2 (the
   strongest "tired" face, cheek artefact, double-breasted) the second. Chosen: **lale_r2_h1** (`figure.py`);
   the first-strike strip is also rendered with h2.
3. **Done.** Measured: the lab's figure is longer-legged than h1: lab thigh 0.46 + shin 0.45 + ankle 0.08 = hip
   0.99 m, upper arm 0.28, forearm 0.25; h1 at 1.66 m: thigh 0.357, calf 0.357, ankle 0.113 = hip 0.827 m, upper
   arm 0.229, forearm 0.232. The solve keeps the mesh's lengths (two-bone IK to the lab's ankles / wrists) and
   lowers the pelvis by 0.163 m.
4. **Done.** `solve.py` (portable reference, plain Python), `wear.py` (bpy: rest + render), `strips.py` (driver +
   layout), `test_solve.py` + `rest_h1.json` + `test_poses.json` (steps 31, 126, 280; all checks pass; "rest in,
   rest out" to 0.16 deg). Fixed on the way: rest rotations re-orthonormalised; one bend rule for rest and lab
   (`bend_dir`); the root is not moved (the actor carries her).
5. **Done.** First strip `h1_strike_game.jpg` (old solve) looked at: the motion carries; first faults seen:
   pole head 0.16 m under the lamp (the drop), hands beside the pole not round it, coat front flap on the forward
   thigh in the run (`h1_run_game.jpg`, cells 5-8).
6. **Done.** Close run strip looked at: two SOLVE faults found and fixed (not figure faults): the foot's roll was
   taken from the world's up and flipped on a pointed trailing foot (now from the shin); a hand on the pole was
   rigid with the forearm (now turned so its knuckle line lies along the pole). Tests re-written and pass.
   Faults of the figure seen so far: coat front panel rides the forward thigh as a stiff board (run close 1-4),
   back skirt lifts with the trailing thigh (run close 8-10), trailing foot short of the ground (leg 8.7 cm short
   at #280), hands are paddles (no grip).
7. **Done.** All twelve h1 strips rendered and looked at (constant drop). New faults: the pole's head 0.16 m under
   the lamp at contact (strike close 4-7), the planted pole's butt sinks into the ground in the vault (line close
   5-6), she sits on her heels in the deep landing crouch (landing close 7-12; a constant pelvis drop), coat
   skirt as a flat apron over raised thighs (strike close 9, line close 10-11, vault close 8-10), the off-pole
   hand open beside her face (strike close 4-5). Solve change: the pelvis drop is now proportional to the lab's
   hip height (`drop = (fig_hip/lab_hip - 1) * hip_height`); tests re-written, pass.
8. **Done.** Automatic (heat) weights on the same bones (`--weights auto --tag h1auto`): 35 vertices unweighted
   and a sheet of shoe/trouser geometry drags behind the trailing foot along the ground in every cell
   (`h1auto_run_close.jpg`). Verdict: keep the generator's own rig and weights.
9. **Done.** Pass O merged under my feet (the strike as whole-body poses with a long bow at contact 126, the
   catch on one knee after the long line, the pole drawn in four parts along its bow; 43 parts). Stopped the
   batch, rebuilt our dumper from scratch on the new sources (record replays to its digest), re-wrote the
   test poses (pass), drew the pole from the lab's bowed pole parts, moved the strike strip to 118-162 so the
   contact step 126 is a cell, and added the strip `kneel` (1572-1624). Looked at the new strike close.
10. **Done.** Final batch on pass O: seven h1 strips x two sizes (run, jump, strike 118-162, line, landing, vault,
    roll 1572-1624, kneel 1756-1816 — the first "kneel" render was really the roll; renamed and the true catch on
    one knee added), the two PC stills (`h1_pcref_rest.jpg`, `h1_pcref_126.jpg`; the rest still re-framed to show
    her whole), h2's strike (game + close). Every file in `previews/character/body/` opened and looked at.
11. **Done.** Report written: `docs/handoff/reports/body__wear_study.md` (Turkish lines, the one command, Q1-Q4,
    faults by strip and cell, generator words, the solve and its three test poses, shell paragraph and PC test,
    cloth/hair design, h2, what was not done).

## State for a successor
Everything is rebuilt by `cd /home/user/myfirst2dgame && nice -n 19 /opt/sunturn/venv/bin/python pipeline/body/strips.py`
(+ `--pc-ref`, + `--tag h2 --source <abs>/pipeline/_explore/lale_round2/lale_r2_h2/rigged_export.glb --strips strike`).
Checks: `/opt/sunturn/venv/bin/python pipeline/body/test_solve.py` (after a lab change: rebuild the dumper by deleting
`/tmp/sunturn_body_build/obj`, then `test_solve.py --write`). Next work (not started): the C++ twin of `solve.py`,
the lab taking the figure's measures, the skirt chains and springs, hand poses.
