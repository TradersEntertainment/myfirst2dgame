# The heroine's body, stage 1 — progress (the engineer's foundations, items 1 to 5)

Brief: `docs/handoff/briefs/body_stage1_measures_and_bones.md`. Study: `docs/handoff/reports/body__wear_study.md`.
Working copy: `/home/user/wt/feel-j`. Machine rules: JOBS=2, everything under `nice -n 10`, Blender 2 threads, one render
at a time.

## Step 0 — the jury's "old" tool (done)
- `cd native/demo && nice -n 10 make -j2 build/gcc20/feel_tool && cp build/gcc20/feel_tool /tmp/feel_tool_passO`
  (built before any change; the capsule figure of pass O).
- Its measures (`figure-measures`, the four records): digests 687493cdf1204f21, e8476e68a6db4556, 34c1bfed92fb8254,
  8425b391d40eb753; pops (style on) A 14 / 0, B 15 / 2, goal 0 / 0, showpiece 28 / 1 (ceilings 14/0, 26/3, 0/0, 49/14).
  Saved in `/tmp/body1/fm_passO_on.txt`, `/tmp/body1/fm_passO_off.txt`.

## Next
Item 1 (the frames accessor).

## Step 0b — the predecessor's start of item 2, reviewed (2026-11-29, the second engineer)
Kept:
- `LabFigure::frames()` and `FigureFrames` (item 1): the lab already kept `pelvis_b_`, `waist_b_`, `chest_b_`, `head_b_`
  and `neck_top_` as members and turns them in the recoil, the vault's flight and `put_kin` (the move layer), so the
  accessor is exact. Kept as written.
- His measuring rules (thigh = |calf - thigh|; the lab's shin = her rest hip height - thigh - ankle, so the lab's
  straight leg is exactly her hip height; arms = her shorter side; trunk from spine_01 / spine_04 / neck_01 / head;
  shoulders down and BACK of the chest's axis: `shoulder_back`, new) and his `leg_scale` (the pose channels of hip
  height and hip ahead are authored in pass O's metres and scaled to her leg as they leave `pose_targets`; a height
  measured on her, `launch_hip_`, is taken back by it; the lean's 0.46 m arm scaled with it).
Thrown away:
- `st_lab_measures.h` (constants WRITTEN into the code by `measures.py` and checked by the test): the binding note says
  a figure's measures enter the lab as DATA read from her rest file, never as numbers in the code. Replaced by a
  runtime `FigureMeasures` (st_lab_figure.h; its defaults are pass O's figure) that `LabFigure::set_measures` /
  `FeelLab::set_figure_measures` take, read from the rest file by the C++ (`st_lab_body.h: figure_measures_of`).
  Every use in st_lab_figure.cpp reads `ms_.` (the move layer's `KinAuthor` and `kin_build` take them too).
- `measures.py`'s header writer and `--check` (no header any more); the script is kept as a printout of the table.
Checked: with the default measures the new build's `figure-measures` over the four records is byte-identical to pass O's
(`/tmp/body1/fm_passO_on.txt`), so nothing moved for the default figure.

## Item 1 — the lab's frames, exact (done)
- `LabFigure::frames()` (st_lab_figure.{h,cpp}): the lab's own `pelvis_b_ / waist_b_ / chest_b_ / head_b_` and `neck_top_`,
  each turned by the least rotation that lays its up along the segment the lab DREW. Found by the new test: the move
  layer's hand-back to the solve (`figure_move_out`, showpiece steps 202-205 and 540-546) blends the drawn segments and
  turns the bases about the depth axis only, which left the chest's up 33 degrees off its drawn chest (cosine 0.839).
  After the alignment every frame of the showpiece is orthonormal and its up agrees with its drawn segment (cos > 0.99999).
  Presentation only (the lab never reads it).

## Item 2 — her measures as the figure's measures (done)
- How the lab carries them: as DATA. `FigureMeasures` (st_lab_figure.h, 13 numbers; defaults = pass O's figure) is set
  at run time by `FeelLab::set_figure_measures` / `LabFigure::set_measures` from `figure_measures_of(BodyRest)`
  (st_lab_body.h), which reads them out of the figure's rest file (`pipeline/body/rest_<tag>.json`) - the same file
  Blender writes and the game's solve reads. feel_tool takes `--body <rest.json>` (dump-breath, figure-measures,
  dump-bones). The rest file is the one thing to ship to the engine for a figure; the shell's one call
  (`lab.set_figure_measures(figure_measures_of(rest))` after it has read the file) is the next stage's (the shell is not
  this stage's).
- The measures of lale_r2_h1 (from rest_h1.json): thigh 0.3574, shin (lab) 0.3559, ankle 0.1135 (leg = hip height
  0.8268), hips 0.2010 apart, upper arm 0.2296, forearm 0.2227, pelvis_up 0.1232, waist 0.1548, chest 0.2862, neck
  0.0843, shoulders 0.3048 apart, 0.1102 below the neck's base, 0.0479 behind the chest's axis.
  Pass O: thigh 0.46, shin 0.45, ankle 0.08 (leg 0.99), hips 0.17, upper arm 0.28, forearm 0.25, 0.09 / 0.15 / 0.21 /
  0.09, shoulders 0.34 apart, 0.04 below, 0 behind.
- Before / after (`/opt/sunturn/venv/bin/python pipeline/body/reach.py`, 2 s): see the table under "Numbers" below.

## Item 3 — the solve's C++ twin (done)
- `Shell/Demo/st_lab_body.{h,cpp}` (namespace stdemo, portable rules, lint clean): `parse_body_rest`,
  `figure_measures_of`, `body_frames_derived` (solve.py's lab_frames) and `body_frames_exact` (LabFigure::frames),
  `body_solve` (solve.py line by line, doubles), `body_delta`, `body_quat`, `body_to_unreal`; plus the skirt's springs
  (item 4) and the braid (`body_hair_apply`).
- Tests `native/demo/test_body.cpp` (target body_tests, in `make test` for every configuration): the three reference
  poses to 1e-4 (positions, rotations, deltas, hand_r in Unreal, drop, shortfalls: worst error ~1e-5), every rotation
  proper and orthonormal, every length kept, rest in -> rest out (torso and legs exact, arms < 0.2 deg), her measures
  as the study's table, the lab's frames over the whole showpiece, no lowering with her measures and no shortfall
  standing, the skirt's springs, the braid, a figure without skirt or braid passed through untouched.
- `feel_tool dump-bones <record> --from a --to b [--every n] [--body rest.json] [--lab body|passO] [--style on|off]
  [--frames exact|derived]` in `native/demo/feel_tool_body.cpp`; registration in feel_tool.cpp: one declaration line and
  one dispatch line (plus `body_arg(lab, argc, argv)` in dump-breath and figure-measures for `--body`). Per step: every
  bone's world head, world rotation and delta (quaternions w, x, y, z), drop, shortfalls, the skirt's bell, the lab's
  pelvis / shoulders / hands / grips / ankles / head, the pole as the lab draws it, the lit lamps' lights, the camera.
  Check: `--lab passO --frames derived` at step 31 gives the study's table (pelvis 53.3449, 0.4186, -0.0118; drop
  -0.1599; upperarm_l short 0.082).

### Numbers (reach.py: largest lowering and shortfall, metres, step in brackets)
| where | pass O's measures: drop / legs / arms | her measures: drop / legs / arms |
|---|---|---|
| standing, step 31 | -0.160 / 0, 0 / 0.082, 0 | 0.000 / 0, 0 / 0, 0 |
| strip 1 (116-260) | -0.165 / 0.058, 0.050 / 0.170, 0.176 | 0 / 0, 0 / 0.046, 0.041 |
| strip 2 (268-556) | -0.207 / 0.270, 0.222 / 0.180, 0.140 | 0 / 0, 0 / 0.055, 0.042 |
| strip 3 (1196-1580) | -0.160 / 0.060, 0.148 / 0.126, 0.121 | 0 / 0, 0 / 0.018, 0.010 |
| strip 4 (1716-1900) | -0.164 / 0.036, 0.146 / 0.182, 0.141 | 0 / 0, 0 / 0.048, 0.006 |
| strip 5 (116-162) | -0.150 / 0.058, 0.050 / 0.125, 0.131 | 0 / 0, 0 / 0.003, 0 |
| strip 6 (286-380) | -0.207 / 0.270, 0.222 / 0.079, 0.129 | 0 / 0, 0 / 0.017, 0 |
| strip 7 (1198-1290) | -0.157 / 0.060, 0.094 / 0.114, 0.117 | 0 / 0, 0 / 0.006, 0.003 |
| strip 8 (1745-1849) | -0.162 / 0.036, 0 / 0.182, 0.141 | 0 / 0, 0 / 0.048, 0.006 |
| whole record | -0.208 / 0.270, 0.222 / 0.245, 0.176 | 0 / 0, 0 / 0.137, 0.042 |
What is left (arms only, never standing): (a) her shoulder (FK of her spine, whose five bones bend as the lab's two
segments do) sits 2-12 cm from the lab's shoulder in crouches and bends (#260 5.7 cm, #545 9-12 cm, #1809 6.6 cm),
and the clavicles only ride the chest (no shrug); (b) at #1082 the lab's own left grip is 0.605 m from its own
shoulder, beyond its own arm (0.452): a lab pose, not the body. Both for the animator (item 6) or a clavicle reach in
the solve (would change solve.py and its reference; not done).

## Item 4 — the coat's bones and springs (built; tuning is item 8's)
Blender, by code: `pipeline/body/rig_extras.py` (7 s). In: `<WORK>/<tag>.blend` + `<WORK>/<tag>_rest.json` (wear.py rest).
Out: `pipeline/body/rest_<tag>.json` (the 80 bones first and unchanged, then the extras; "skirt" / "hair" blocks; an
"extras" report), `<WORK>/<tag>_rig.blend`, `pipeline/body/out/<tag>/<tag>_body.glb` (2.0 MB, textures 2048 JPEG) +
`manifest.json` (every bone: name, parent, rest head and rotation in scene axes, head in Unreal cm),
`previews/character/body/stage1_weights_<tag>.png` (looked at).
- Skirt told from trousers on the fused mesh: within the band below the belt (hip joints + 6 cm) and above the hem, of
  the vertices the generator weighted to the pelvis and legs, the distance d from the nearer leg's axis falls in two
  clusters; Otsu's threshold splits them (h1: 0.105 m; trousers ~0.06-0.10, coat > 0.13). It is a skirt only if the
  outer cluster passes BETWEEN the legs at least 12 cm under the crotch (h1: 139 vertices behind, 1 in front: her
  coat is open in front; trousers never have geometry there), so a figure without one passes untouched. The cluster
  is cleaned by edge majority (3 passes). How much of a vertex is skirt is soft (d within 2 cm of the threshold; the
  whole band from the crotch up, where the coat covers the hips; edge-smoothed) and mixes with the generator's own
  weights: no seam.
- h1: 6061 vertices re-weighted (3453 wholly skirt), hem at 0.448 m, belt 0.887 m, thigh radius 0.104 (the 90th
  percentile of the trousers' d). Chains at 0, 45, ..., 315 degrees, 1 cm inside the shell (its 75th percentile radius:
  the median dipped into a fold of the back seam), parented to the pelvis.
- The weights picture: front / side / back, hue = chain, darker = lower bone. Front: the open front shows the
  trousers and, through the gap, the back panel; the inner edges of the front opening near the crotch take part of
  the skirt (the crotch rule): watch them when the legs part. Side and back: one bell from belt to hem, the calves
  untouched (an earlier pass smeared the back of the calves: fixed by never going below the hem).
- Free hair: the rule (vertices of the head / neck hanging behind the neck 8 cm below the shoulders) finds 0 on h1
  (a bun): no chain. The C++ side is tested on a braid made in the test.
Portable: `st_lab_body.h: body_skirt_step` (BodySkirt state, BodySkirtTuning): each bone's end a damped spring toward its
target direction from its parent joint (k = (2 pi f)^2; f front 1.1, sides 1.25, back 1.4 Hz, blended by angle;
zeta 0.5 per chain, against the root's motion), the target = the rest direction tilted outward by
6 + 18 * min(speed / 4.8, 1) (+10 in the air) degrees, half rigid with the pelvis and half hanging in her heading
(`hang` 0.5); a cone of 50 degrees round the target (added: without gravity a turn threw panels up over the belt,
seen in the first strip test: chains at 80-170 degrees from down after the about-face at steps 65-110); the ring
(neighbours within +-25 % of their spacing in the bell's shape now, two passes); the thighs' capsules (hip to knee,
radius from the rest file + 2 cm, three passes); lengths kept. Deterministic, stepped by the caller every lab step
(dump-bones: every replayed step, a freeze included), outside the rule and every digest. The back chain does NOT follow
the lab's coat tail (the brief's "may": not done).
Seen in a first close look (run, steps 270-286, bright grey diagnostic): the coat reads as a coat skirt and opens at the
run; at 270 it balloons into a sack, small dark slits where neighbouring chains part.

## Item 5 — drafts that are the game's frame (built)
- `native/demo/draw_body.py` + three lines in `draw_breath.py` (the import; `argv = draw_body.take_args(argv)` at the top
  of main; `draw_shapes(img, cam, f['world'] + draw_body.parts(f)); draw_body.paste(img, cam, f)` in frame_image).
  Without --body nothing changes.
- With `--body [rest.json]`: dump-breath is made with `--body` (the pole, its flame and the ribbon where her hands are),
  dump-bones for the same steps, one Blender run per strip (`pipeline/body/wear.py sprites <job>`: her rig blend, the
  lab's camera exactly as draw_street.Cam, a border round her bones and pole, Cycles 2 threads, the dusk: a cool sky
  world and sun from behind, a faint cool fill, the lit lamps as warm point lights), sprites cached in
  `<WORK>/sprites_<tag>/<style>_<step>_<hash>.png` (hash of everything the render reads), pasted over the backdrop and
  the world's shapes and under the dust and the glows; her capsules are not drawn.
- Known: a world part nearer than her is drawn under her sprite (the lab's few swinging things stand behind her plane).

### Commands (from /home/user/wt/feel-j)
- build: `nice -n 10 make -C native/demo -j2 build/gcc20/feel_tool`
- the bones: `native/demo/build/gcc20/feel_tool dump-bones Sunturn/Content/Sunturn/Data/feel_playthrough_breath_replay.txt --from 262 --to 294 --every 3 --body pipeline/body/rest_h1.json > /tmp/bones.json`
- one strip: `nice -n 10 /opt/sunturn/venv/bin/python native/demo/draw_breath.py previews/character/body/stage1_raw --body pipeline/body/rest_h1.json --strips 5 --styles on --names S`
- all eight: the same with `--strips 1,2,3,4,5,6,7,8`
- a window while authoring: `... --body --styles on --names L --look 118:130:4:53.6:1.0:5.0:3.3:650`

## Checks (2026-11-29)
- `nice -n 10 make -C native/demo test JOBS=2`: green in gcc17, gcc20, clang17, clang20, asan (2 min 13 s), with the
  new body_tests and the new "four digests with her measures in the lab, breath style on and off" step.
- `bash native/mock_compile.sh`: all passed (22 s).
- The four digests 687493cdf1204f21, e8476e68a6db4556, 34c1bfed92fb8254, 8425b391d40eb753: unchanged with pass O's
  measures and with hers, breath style on and off.
- NOT green with her measures (information only, not in the suite): the pops ceilings. With her measures in the lab
  pops_ceiling.awk counts A 19 body / 1 cloth (ceiling 14 / 0), B 30 / 1-3 (26 / 3), goal 6 / 0 (0 / 0), showpiece
  cloth 15 with the style off (14). The ceilings guard the game's figure, which is still pass O's until the shell takes
  her measures; the animator (item 6) repairs these in the motion before the shell switches.

## THE RECIPE: a new rigged figure arrived (what to run, in order, how long)
From /home/user/wt/feel-j, the new figure's rigged GLB at <glb>, a short tag <t> (e.g. r3a):
1. `nice -n 10 /opt/sunturn/venv/bin/python pipeline/body/wear.py rest --tag <t> --source <glb>`
   (decodes the meshopt GLB with cozykit's Node tool, brings her to figure.HEIGHT = 1.66 m: edit HEIGHT if her stature
   differs; writes /tmp/sunturn_body_work/<t>.blend and <t>_rest.json). ~20 s first time, 1 s cached.
   Needs the 80-bone UE-mannequin rig (the solve names: pelvis, spine_01-05, neck_01-02, head, clavicle, upperarm,
   lowerarm, hand, middle_01, pinky/index_metacarpal, thigh, calf, foot, ball); a missing one is refused by name.
2. `nice -n 10 /opt/sunturn/venv/bin/python pipeline/body/rig_extras.py --tag <t>` (~10 s): the skirt and braid by rule;
   writes pipeline/body/rest_<t>.json, the rig blend, pipeline/body/out/<t>/ (GLB + manifest) and
   previews/character/body/stage1_weights_<t>.png. LOOK at the picture: the printed "skirt_rule" says what it found
   (no skirt: no skirt bones; free hair: a braid chain).
3. `/opt/sunturn/venv/bin/python pipeline/body/measures.py pipeline/body/rest_<t>.json` and
   `/opt/sunturn/venv/bin/python pipeline/body/reach.py --body pipeline/body/rest_<t>.json` (2 s): her measures beside
   pass O's; the drop must read 0 and standing shortfalls 0.
4. `nice -n 10 make -C native/demo -j2 build/gcc20/feel_tool` (only if the tool is not built; 1-2 min from scratch).
5. One strip to look: `nice -n 10 /opt/sunturn/venv/bin/python native/demo/draw_breath.py previews/character/body/stage1_raw_<t> --body pipeline/body/rest_<t>.json --strips 5 --styles on --names S`
   (~3 min); then all eight with `--strips 1,2,3,4,5,6,7,8` (see the timing below; in the background).
6. To make her the default figure of the tools: set TAG = '<t>' and SOURCE = <glb> in pipeline/body/figure.py
   (draw_body's bare `--body` and reach.py then take her). The game's shell (next stage) loads rest_<t>.json and calls
   `lab.set_figure_measures(figure_measures_of(rest))`; the engine imports out/<t>/<t>_body.glb with manifest.json.
Nothing in the C++ changes for a new figure; the test suite keeps testing the solve on h1 (Makefile BODY_REST).

## The eight raw strips with the test body (done; motion NOT authored for her: faults listed, none repaired)
`previews/character/body/stage1_raw/S1.jpg .. S8.jpg (kept as JPG; the tool writes PNG)` (breath style on; the same steps, crops, scale and "xn" marks as
pass O's jury strips), drawn by:
`nice -n 10 /opt/sunturn/venv/bin/python native/demo/draw_breath.py previews/character/body/stage1_raw --body pipeline/body/rest_h1.json --body-samples 24 --strips 1,2,3,4,5,6,7,8 --styles on --names S`
251 sprites, 17 min 4 s on this machine (2 Blender threads, about 4 s a sprite; a second run with nothing changed
renders nothing). One strip: `--strips 5` about 2-3 min. Every replay ended on 8425b391d40eb753. All eight looked at,
with 2x zooms of chosen cells (cells count left to right, row by row; the step is a + every x (cell - 1) unless a cell
before carries a "xn").
Faults seen:
- LIGHT (all strips, worst S1-S4 at 65 px a metre): her dark coat on the dark dusk reads as a dark smudge; the cool
  fill (0.35) is too weak for the game scale. Lighting of the sprite, not motion.
- H2, the free hand: flung back as a flat open paddle at every contact (S5 6-11, S7 6, S1 3, S3 3, S7 24); at her
  mouth / chin in the recoil (S5 13-14, S1 4-5); raised high with an open palm in the coil and the vault's flight
  (S7 12, S6 17-21, S2 18); both arms reaching forward like a sleepwalker in the catch (S8 6-12, S4 8).
- The coat in the air: with the bell's 34 degrees (6 + 18 + 10) and the 50 degree cone, the skirt stands out as a flat
  tray or fin, not a bell (S8 2-4, S6 17-22, S3 33 and 37, S2 15 and 18, S7 17 and 30). At the run it opens and
  swings behind her (S2 1-3, S6 1-5: the best of it); standing it hangs; at the kneel it settles round her (S8 14+).
  Small dark slits where neighbouring chains part (seen in the close diagnostic, run 270).
- The coat at a turn and a landing: the about-face (steps 65-110) and the landing's rise (170-200) whirl the panels
  out to the cone's edge (40-50 degrees) for half a second (measured in dump-bones).
- The catch (S8 6-12, S4 8): a long low lunge, the rear knee close to the stone but not on it until about S8 14
  (#1797); better than the study's hover (P3), not yet a kneel. The pole is planted on the lane (P1 gone).
- Contacts: the pole's head is on the lamp at every contact seen (S5 6-11, S1 3, S3 3/7, S7 6/24) - the study's P1
  is gone with her measures.
- The vault (S6 7-13, S2 7-8): she rides the bowed pole up with her legs tucked to the side; reads.
- Tucks (S3 43-46, S6 23-24): knees up, the coat bunches into a sack over them.
Not seen as faults: no limb locked straight standing; no torn joint; the bun rides the head; feet on the lane.

## Not built / not verified (end of the foundations, 2026-11-29)
- Nothing ran in Unreal. The shell does not yet read the rest file nor call `set_figure_measures`; the game's figure
  is still pass O's. The GLB in pipeline/body/out/h1/ was written by Blender's exporter and not re-imported anywhere.
- The skirt rule is tested on h1 only (h2 was not run); a figure WITHOUT a skirt has never been fed to rig_extras.py
  (the C++ pass-through is tested). The braid rule found nothing on h1; the braid's bones are tested in C++ on a
  braid made in the test only.
- The back chain does not follow the lab's coat tail (the brief's "may").
- Arms still fall short in motion (up to 5.5 cm in the strips, 13.7 cm at #1082): her shoulder vs the lab's, and one
  lab grip beyond the lab's own arm.
- The pops ceilings are exceeded with her measures (see Checks): the animator's to repair before the shell switches.
- The springs are at the brief's starting numbers plus the cone; the coat in the air is a tray (item 8 tunes it).
- The jury, items 6-8 and body__stage1_final.md: not mine, not started.
- The capsule figure of pass O for the jury: /tmp/feel_tool_passO (left untouched).

---
# Items 6 to 8 on r3_e (the animator, round 1, 2026-11-29)
Figure: `r3_e` (rest `pipeline/body/rest_r3_e.json`; the brass-and-leather woman in the long open teal coat, low ponytail,
heeled boots). Scratch work in `/tmp/bm1/`.

## Step A0 - the jury's "old" tool
`/tmp/feel_tool_passO` exists (from step 0 above, untouched): kept.

## Step A1 - strips 5 and 2 as she comes out of the recipe (before any authoring)
Drawn: `nice -n 10 python native/demo/draw_breath.py /tmp/bm1/raw --body pipeline/body/rest_r3_e.json --strips 5,2 --styles on --names S`
(S5 from the cache, S2: 37 sprites, ~4 min). Looked at whole and at 1.5-2x zooms (`/tmp/bm1/zoom.py`).
What I see:
- S2 at the game's size (1-8 the run, 13-26 the vault and its flight): she is a small teal coat with a pale face; her
  dark trousers, boots and the corset vanish into the dusk (legs read only as a gap under the coat). The run reads as
  a run in silhouette; the head and the coat carry her.
- The coat: the generator weighted its lower tails to the THIGHS and, below the knee, to her FINGERS (thumb_03_l /
  pinky_03_l, up to 40 % of a vertex: her hands hung beside the tails in the A-pose). So the tails follow the thighs as
  boards and the hand bones: in the vault's flight (S2 13, 18, 22, 25) and the coil (S5 13-18) a flat teal wedge stands
  out behind her hips where the raised hand drags the tail up. No bell, no swing of its own.
- The free hand: flung back as a flat open paddle at every contact (S5 6-11); at her face in the recoil (S5 12-14).
- The pole: the plain grey pole, on the lamp at the contact (S5 6-11).
- Feet: on the lane in S5 1-4 and S2 1-8 as far as the game's size shows (to check close).
Pops with her measures (pops_ceiling.awk; rebuilt gcc20 first): B 30 / 2 on, 32 / 4 off (ceiling 26 / 3); goal 7 / 0
on, 8 / 0 off (0 / 0); showpiece 29 / 0 on, 48 / 16 off (49 / 14); A 14 / 0 (14 / 0). First cause looked at: goal #663,
walk -> idle: her walk holds the hip 0.939 of her leg (pass O 0.961), the idle 0.962 of either: the hip rises 1.1 cm
in one step and the planted knee jumps 5 cm (pass O: 4.7 cm, under 6 cm).

## Step A2 - her coat and hair found by rule (pipeline/body/rig_extras.py)
- The generator weighted her coat's tails to the thighs and, below the knee, to her FINGERS (thumb_03_l / pinky_03_l up
  to 40 %: her hands hung beside the tails in its A-pose). Below 0.6 m the old band (leg weights > 90 %) never saw them.
- New rule 3b (the tails rule), tried only when the closed-skirt rule finds nothing between the legs: the band takes
  pelvis + legs + finger weights (none within 10 cm of a hand, above the ankles + 8 cm), Otsu as before, and it is a
  coat when its outer cluster stands round her 15-35 cm under the crotch over >= 180 degrees, >= 4 cm further out than
  the trousers, > 1000 vertices. r3_e: arc 270, 5.5 cm, 5321 vertices: found. The same figure with its coat cut off
  (`--cut-coat`, a check of the rule): arc 120, 3.4 cm: no skirt. h1: the closed-skirt rule as before, and
  `rest_h1.json` comes out byte-identical (checked with cmp).
- Chains only where there is cloth: 7 of the 8 (no front chain: her coat is open in front); weights to the two present
  chains round a vertex, wholly the nearer across the opening; a mesh patch (the generator's UV charts) that is mostly
  coat is coat all through (no panel split between coat and trousers); no finger weight left on the coat (the
  generator's share mixed back is its leg and pelvis weights only). 11177 vertices re-weighted, hem 0.314 m.
  Picture: `previews/character/body/stage1_weights_r3_e.png` (looked at: tails and back one bell; front edges of the
  opening coat; a few white patches are the thigh straps and the holster, which stay on the thigh).
- Her ponytail: the old braid rule (hair hanging 8 cm under the shoulders) finds nothing: it is a short tied tail of
  lumps from 1.55 to 1.35 m, 13-18 cm behind the head joint. New ponytail rule (only when no braid): head-weighted
  vertices 13 cm behind the head joint, more than 300, hanging 10 cm below it: a chain of two bones (braid_01, 02) from
  the tie to its end, blended into the head over its top quarter (620 vertices). The C++ aims them along the lab's own
  braid (body_hair_apply, unchanged). h1 (a bun): 39 such vertices, no chain, file unchanged.
- C++ (st_lab_body.{h,cpp}): a skirt of 2 to 8 chains (`BodySkirtRest::count`); two chains more than 50 degrees apart
  are an opening's edges and the ring does not tie them; the roll at an edge from its one neighbour. New spring term
  `trail_run_deg` (28): every chain tilts toward her back with her speed (the tails fly behind her); bell at a run 18 ->
  14, cone 50 -> 40 (the tray in the air). First close look of the run (steps 262-290, /tmp/bm1/look/RUN99.png): the
  tails fly behind her and swing; the ponytail rides behind her head; heeled boots on the lane.
- The sprite's light (pipeline/body/wear.py setup_dusk): two cool rim suns from behind her (energy 4, 0.58/0.74/1.0),
  against the camera: they light her edges only; her colours are not touched. draw_body.py's cache key carries the
  light's name (`LIGHT = 'rim2'`).

## Step A3 - the pops with her measures (motion repairs; the default figure byte-identical, checked every time)
Reference for "the default stays as it is": the current tree's own figure-measures before my change
(`/tmp/bm1/ref_def_{on,off}.txt`; note the glows counts there already differ from step 0's file: another pass).
1. Stance in proportion: what a planted foot covers in the gait (0.84 m walking, 0.775 running) is pass O's metres;
   scaled by her leg_scale (her walk had to lower her hip to reach: 0.939 of her leg against pass O's 0.961; the walk ->
   idle switch then lifted it 1 cm in a step).
2. A planted foot rolls slower in proportion to its ankle's height (her heeled boot: ankle 0.152 against 0.08: the
   ankle swings 1.6 x further for the same roll; the roll toward flat at 0.16 rad a step threw it 3 cm in a step at
   every walk -> idle).
3. Tried and thrown away: a pass-N-style inertialisation of her knees and elbows (re-solved toward eased joints): it
   doubled the pops (A 29, B 60), not kept.
After 1 + 2: A 7 / 0 (14 / 0), B 27 / 2 on, 31 / 3 off (26 / 3), goal 0 / 0 (0 / 0), showpiece 32 / 1 on, 50 / 16 off
(49 / 14). Slide 0. Digests unchanged.
4. Her pelvis rises out of a sink eased (never more than a fifth of what is left in a step; was 1.1 cm a step).
5. Her standing knees keep a little bend: the sink's reach 0.985 of her leg (pass O 0.996) and a planted foot's reach
   0.987 (0.998): a leg at its full length throws its knee 5-7 cm at the least change (goal #353: a settling step lifted
   a straight rear leg).
6. The capsule coat's tail and flaps in proportion to her legs (links, anchors, the legs' radii x leg_scale): pass O's
   on her shorter legs reached past the knees and were combed by the shins (B #1881, #3649 flap pops).
7. The scarf's end goes with her neck a little more (carry 0.5 -> 0.7): after the freeze at #1431-1434 its link popped.
   Tried and thrown away: her stance's feet apart x leg_scale (no gain, the showpiece worse), the scarf's links x
   leg_scale (no change), a pace limit on the scarf (19 cloth pops).
Every change is gated on "her measures are not the lab's own" (ms_.leg() != the default's, or the ankle 0.08), so the
default figure is byte-identical (cmp of figure-measures on and off against the reference, after every change).
**Result (her measures, pops_ceiling.awk green): A 7 / 0 (14 / 0), B 13 / 1 on, 19 / 2 off (26 / 3), goal 0 / 0
(0 / 0), showpiece 31 / 0 on, 49 / 14 off (49 / 14). Slide 0.00000. Four digests unchanged.**

## Step A4 - her hands, free arm and gaze (item 7) and the staff (the owner's ask)
- `st_lab_body.h: body_present_apply` (after the skirt's springs, before the braid; dump-bones calls it, `--present off`
  for looking without): (1) a free arm (not on the pole) never at full length: its wrist drawn in to 0.86 of her arm
  (a soft elbow, a counterweight, not a flung paddle) and kept 0.22 m off her face (9 cm ahead of / 7 cm above the head
  joint; it is brought out and a little down); the arm re-solved with her lengths, its chain turned as a rigid subtree;
  (2) her fused fingers: the finger bones (index/middle/ring/pinky 01-03) curl toward the palm, 62 degrees a joint on
  the pole (the hand reads as holding), 22 off it (relaxed, in line with the forearm); (3) her gaze: from the snap to
  the contact (dump-bones: the strike's Sweep while the pole is aimed or on the snap step, eased in at 0.35 a step and
  out at 0.08) her head turns onto the pole's lit end (on the lamp), at most 40 degrees. Every bone keeps its length.
  Tests (test_body.cpp `present`): lengths and rotations, a hand at her mouth taken off her face, the head onto the
  point, the held hand's fingers curl, everything off = untouched.
- The staff: `pipeline/body/wear.py: Staff` (draw_body.py `STAFF = True`, `--body-pole` for the plain pole; cache key
  'staff2'). The generated piece (r3_staff/model_2k.glb, 12312 vertices) measured by its radius along its long axis:
  shaft to u 0.70 (radius 0.0155 a unit), collar, clock u 0.775-0.925, lantern cage 0.925-1.0. Fitted at every cell:
  the head and the shaft's thickness at 0.95 m a unit (clock 0.17 m across, shaft 1.5 cm: the pole's own), the shaft's
  LENGTH alone stretched so that the cage's centre is the pole's tip (the flame burns in the cage) and the butt is its
  foot; bent with the lab's pole (every vertex at its arc length along the pole's parts as drawn, the vault's plant and
  the press at a contact bow it); the clock's face toward the camera (first fit had it edge-on: fixed, looked at,
  /tmp/bm1/look/STF99.png). The dial's hand is the generated one, untouched.
- Looked at: strike close 118-150 (/tmp/bm1/look/STR99.png): contact with the head on the lamp, held hands closed round
  the staff, the free arm still behind her at the contact but bent; the staff's clock reads at close scale.

## Step A5 - the jury's sixteen and the checks (round 1 ends)
- Her eight: `nice -n 10 python native/demo/draw_breath.py /tmp/bm1/Q --body pipeline/body/rest_r3_e.json --body-samples 24
  --strips 1,2,3,4,5,6,7,8 --styles on --names Q` (about 20 min, every sprite new: light rim2, staff2). The capsule eight:
  `python native/demo/draw_breath.py /tmp/bm1/P --tool /tmp/feel_tool_passO --strips 1,2,3,4,5,6,7,8 --styles on --names P`.
  Every replay ended on 8425b391d40eb753. All sixteen opened. `/tmp/body_m1/` holds Q1-Q8 and P1-P8 (PNG, nothing
  else); her eight also as JPG in `previews/character/body/r3_e/`.
- What I see in Q1-Q8: at the game's size (Q1-Q4) she reads by the teal coat and the pale face and blouse; the rim
  outlines her trousers and boots thinly (better than the raw S2, still darker than the pale capsules). The run: the
  tails fly behind her. In the air (Q2 13-26, Q6 13-24) the tails open behind and below her, no tray. The contact (Q5
  6-11): the head on the lamp, the staff's cage on the lamp, the free arm still back (now bent, a hand not a paddle).
  The catch (Q8 6-12): still a long low lunge, the rear knee reaches the stone late (Q8 13-16); the tails settle round
  her at the kneel. The vault's flight (Q6 15-21): legs tucked to the side under a bunched coat: the weakest cells.
  Feet on the lane in every grounded cell I zoomed (heels flat, no sinking).
- Checks: `make -C native/demo test JOBS=2` green in gcc17, gcc20, clang17, clang20, asan (body: 8 tests, 135 checks);
  `bash native/mock_compile.sh` all passed; the four digests unchanged with the default measures and with hers, breath
  style on and off; the default figure's figure-measures byte-identical to the tree's own before my changes; her
  pops at or under every ceiling (see Step A3); planted slide 0.00000 m.

---
# Items 6 to 8 on r3_e, round 2 (the animator, 2026-11-29)
Round 1's jury (her body against the capsules): exciting 6 / 6 / 6, watch 6 / 6 / 6, landing 4 / 4 / 4. All three named
the same: (1) the landing that ends the long line (S4, S8) has no weight: a long low lunge that slides, then a stiff
upright walk with the staff stood up like a lamp post; (2) her legs fold into a seated knot under the coat in the
vault's flight (S6 13-24) and the air strikes (S7 21-28, 33-36), the coat flaring as a stiff disc round her hips;
(3) at the game's size her teal coat and dark hair sink into the dark stone (S2 13-16 / 25-37, S3 41-49); (4) the staff
held dead upright beside her as a prop in the run's first cells (S5 1-4), and lost against her arm (S7 1-3, 13-16);
(5) the first jump's landing nearly straight-kneed (S1 7-9). Scratch work in `/tmp/bm2/`.

## Step B0 - what the record does at the landing (dump-bones 1700-1900)
Touchdown 1761/1762 from 5.6 m/s; still from 1766 to 1798 (32 steps); from 1800 a walk at 1.5 m/s with the staff as a
walking stick (its butt set down every stride: the rule's speed, not mine to change). Her hips in the catch: 0.55 m
over the stone (the catch's key is in pass O's metres: kneel 0.56 m over the stone, which her 0.36 m thigh cannot
bring down to a knee on the stone: the long lunge the jury saw; the knee reaches the stone only at #1793).

## Step B1 - the landing that ends the long line, on her (st_lab_figure.cpp apply_move; her measures only)
Every change below is gated on `her` (ms_.leg() != the default's): the default figure's figure-measures stay
byte-identical (cmp against `/tmp/bm1/ref_def_{on,off}.txt`, checked after the change).
- The catch's places in her metres: the rear knee ON the stone (0.055 m over it) half a leg (0.50 x leg_scale) behind
  the front ankle; the rear shin laid back along the stone from it to the toes curled under (ankle at 0.8 of her ankle
  height); her hips a thigh's length over the knee (0.95), the thigh a little forward; the staff's butt struck down
  0.22 x leg_scale ahead of the front foot. (Pass O's 0.56 m kneel was over her 0.36 m thigh: the knee hovered.)
- The weight of the fall: at the touchdown her trunk folds on over her front knee (spine 20-38 degrees forward, head
  down 22), and comes up over the held beat (to 45 % by its end), upright through the rise.
- The beat: the catch is held 22 steps (15 before), the rise is 16 steps (44): she is kneeling from #1765 to #1783,
  rises #1783-1799 and is up as the record walks off at #1800 (before, the rise was only half done when she walked).
- Looked at (`--look 1761:1805:4:82.4:0.35:2.4:2.0:500`, /tmp/bm2/look/L99.png): #1765-1789 folded low over the front
  knee, rear knee down, the staff planted upright in both hands; #1793-1805 she straightens on her knee and rises.

## Step B2 - her flight off the vault (apply_vault_flight, vault_key; her measures only)
- The flight after the release: pass O's tuck (both thighs up, shins hanging back) read on her long coat as "a
  bundle with a head on top". For her: a stride: the near thigh forward and a little up, its shin hanging under the
  knee; the far leg long behind and below her (thigh 60 degrees under the horizontal, its shin on back, knee soft).
- The pivot on the pole (u -> 1): her legs swing up long and nearly straight (thighs 34 / 14, shins 18 / -14 degrees)
  and her trunk opens back (spine to 84-98 degrees) instead of a seated pike under an upright trunk.
- Looked at (`--look 318:344:4:55.8:1.0:2.6:2.0:420` and `348:380:4:57.0:1.7`, /tmp/bm2/look/A99.png, B99.png): the
  two legs read each with a knee and a boot, the far one long behind her.

## Step B3 - her coat's cloth (st_lab_body: body_skirt_step; presentation only, no digest, no pops)
- The trail is against her MOTION (her pelvis' eased velocity, its up-down part at `drag_lift` 0.35), not her heading:
  rising the tails hang lower, at a stop they run on past her.
- `world_drag` 0.15: that share of the damping is against the world, not her pelvis (the coat moved as one stiff piece
  with her: the jury's "a board"). 0.30 was tried: the hem's ring parted 31 % at a sudden start (test bound 30 %).
- The bell in the air 10 -> 4 degrees (the "disc" round her hips in the vault's flight); the ring three passes.
- test_body green with these (h1).

## Step B4 - her light at the game's size (wear.py setup_dusk, draw_body.py paste)
- The fill 0.35 -> 0.70 and the rim suns 4 -> 6 (cool, from behind her); a faint cool halo of the dusk's sky round her
  outline, under her sprite (4.5 cm wide at her depth, 42 %): the rim spilling past her edge. Her colours untouched.
  Cache key LIGHT 'rim3'.

## Pops after B1-B3 (her measures; pops_ceiling.awk green)
A 7 / 0 (14 / 0), B 13 / 1 on, 19 / 2 off (26 / 3), goal 0 / 0 (0 / 0), showpiece 29 / 0 on, 49 / 14 off (49 / 14). Slide
0.00000 m. Four digests unchanged. The default figure byte-identical.

## Step B5 - the coil between the chain's hits (apply_move coil_key; her measures only)
- Pass O's coil (both thighs forward, both shins folded back) is a seat under her coat (the jury's S7 33-36). Hers: the
  near knee drawn up before her, its shin under it; the far leg long below and behind her, its knee soft.
- Looked at (strip 7 drawn whole, /tmp/bm2/r1/S7.png, cells 9-39 at 0.75): in the coil (13-19) and the contacts
  (21-31) each leg reads with its knee and boot below the hem; the far leg trails behind her at the contacts.
- Pops after it (her measures): showpiece 30 / 0 on (49), 49 / 14 off (49 / 14); the rest as in B4's table; slide 0.
- The halo toned down for the close strips (0.34, 3.8 cm).

## Step B6 - the jury's sixteen (round 2)
- Her eight: `nice -n 10 python native/demo/draw_breath.py /tmp/bm2/F --body pipeline/body/rest_r3_e.json --body-samples 24
  --strips 1,2,3,4,5,6,7,8 --styles on --names P`; the capsule eight: `... /tmp/bm2/C --tool /tmp/feel_tool_passO
  --strips 1,2,3,4,5,6,7,8 --styles on --names Q`. Copied to `/tmp/body_m2/` (P = her body now, Q = the capsules).
- All sixteen drawn (every replay ended on 8425b391d40eb753) and opened. `/tmp/body_m2/` holds P1-P8 (her body) and Q1-Q8
  (the capsules), PNG, nothing else. Her eight as JPG in `previews/character/body/r3_e/P1.jpg .. P8.jpg`; round 1's
  eight (named Q there) moved to `previews/character/body/r3_e/round1/`.

## Checks (round 2 ends)
- `nice -n 10 make -C native/demo test JOBS=2`: green in gcc17, gcc20, clang17, clang20, asan (body: 8 tests, 135 checks).
- `bash native/mock_compile.sh`: all passed.
- The four digests 687493cdf1204f21, e8476e68a6db4556, 34c1bfed92fb8254, 8425b391d40eb753: unchanged with the default
  measures and with hers, breath style on and off. The default figure's figure-measures byte-identical to the reference.
- Her pops (pops_ceiling.awk green): A 7 / 0, B 13 / 1 on, 19 / 2 off, goal 0 / 0, showpiece 30 / 0 on, 49 / 14 off.
  Planted slide 0.00000 m.

## Not done this round (weak, named)
- The walk-out after the catch is the record's 1.5 m/s walk with the staff as a walking stick: still upright; a change
  of the walk's posture moves the goal record's pops (ceiling 0) and was not tried.
- The jump from standing (S5 1-4) has no deeper wind-up: the rule's dip is 7 cm before take-off.
- The staff can still line up with her striking arm in S7's first cells.
