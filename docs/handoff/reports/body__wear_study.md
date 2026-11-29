# Laboratuvarın hareketi üretilmiş bedeni giyiyor (çalışma) / The lab's motion wears a generated body (study)

**Sahibine (üç satır):**
1. Evet: oyundaki hareket, üretilmiş Lale'yi (2. turun h1 figürü) taşıyor; koşu, zıplama, vuruş, sırıkla atlama ve
   iniş, kapsüllerin yanında aynı adımlarla çizildi (`previews/character/body/`).
2. Bozuk olanlar adlarıyla yazıldı: en büyüğü boylar (laboratuvarın bacakları figürünkinden 16 cm uzun: sırığın
   ucu lambanın altında kalıyor) ve palto eteği (bacaklara yapışık, koşarken tahta gibi kalkıyor).
3. Bir sonraki adım: laboratuvar figürün ölçülerini alsın, palto eteğine kendi kemiklerini ve yaylarını verelim;
   bunun için yeni üretim gerekmiyor.

*(English: yes, the motion carries the generated heroine; the faults are named below; the next step needs no new
generation.)*

Brief: `docs/handoff/briefs/body_wear_study.md`. Progress log: `docs/handoff/reports/body__wear_PROGRESS.md`.
Code: `pipeline/body/`. Strips: `previews/character/body/`.

## The one command that rebuilds the strips

```sh
cd /home/user/myfirst2dgame && nice -n 19 /opt/sunturn/venv/bin/python pipeline/body/strips.py
```
(builds our dumper if missing, decodes the figure, writes its rest pose, renders every cell on one CPU thread and
lays out `previews/character/body/h1_<strip>_<game|close>.jpg`; about 30 min. `--strips strike --sizes close` for
one; `--tag h2 --source <abs path to rigged_export.glb>` for another figure; `--samples` sets the render quality.)
The solve's checks: `/opt/sunturn/venv/bin/python pipeline/body/test_solve.py`.

## What was done

- **Our own dumper.** `feel_tool dump-breath` writes the capsule parts (2D, with a drawing layer for depth), not
  the 3D joints. So `pipeline/body/tools/body_dump.cpp` (built by `tools/build_dump.sh` into
  `/tmp/sunturn_body_build/`, nice 19, one job, against the lab's sources read-only) replays the showpiece record
  exactly as dump-breath does and writes every step's `FigureSkeleton` (all joints in scene metres), the feet, the
  braid/scarf/coat-tail chains, the camera, the capsule parts and zone 2's moving parts. Its parts equalled
  feel_tool's to 5e-5 (same sources); the replay ends on the record's digest. **Pass O was merged while I worked:
  the dumper was rebuilt from scratch on it and every strip below is pass O's motion** (the strike's long bow at
  contact 126, the catch on one knee, the pole drawn in four parts along its bow, which the strips draw too).
- **Derived, not dumped:** the lab keeps its pelvis/chest/head bases private, so the solve derives them: pelvis
  side = the hip line, chest side = the shoulder line, head forward = `head_yaw`, up = the next joint. Pair index
  0 is her LEFT (st_lab_figure.h's `grip_` comment); facing +X her left is +Z (into the screen).
- **The figure** (`pipeline/body/figure.py`, one path): `pipeline/_explore/lale_round2/lale_r2_h1/rigged.glb`
  (meshopt-decoded by cozykit's Node tool), 41 428 triangles, 80 joints with the UE-mannequin names, brought to
  1.66 m with the soles at 0. The generator already faces +X with her left on +Y, which is the scene's +X / +Z: no
  turn. Its own rig and skin weights are used (see Q1).
- **The solve** (`pipeline/body/solve.py`, plain Python for a C++ twin), its checks and three test poses
  (`test_solve.py`, `rest_h1.json`, `test_poses.json`), the Blender half (`wear.py`), the strips (`strips.py`).

## 1. Does it carry?

**Yes.** Every strip shows the generated figure doing what the capsules do, on the same steps, from the lab's
camera, with the same crop and backdrop (top row: the figure; bottom row: the lab's capsules).

- **Binding: the generator's own rig, not an armature of ours.** I tried both. The generated rig already sits on
  the mesh with the engine's names and its weights hold the body, sleeves, boots and face; the lab's joints map
  onto it one to one (pelvis, five spine bones, neck, head, clavicle, upper arm, forearm, hand, thigh, calf, foot)
  and the twist and finger bones simply ride along. The trial of "our own" binding — the same bones, Blender's
  automatic (heat) weights — left 35 vertices unweighted and dragged a long sheet of shoe and trouser geometry
  behind the trailing foot along the ground in every cell: `previews/character/body/h1auto_run_close.jpg`. An
  armature built on the lab's own joint positions cannot fit this mesh anyway, because the lab's limbs are longer
  than hers (Q2, P1).
- **Driving:** torso bones turn by the lab's frames (rest = upright facing +X, so the generator's spine curve is
  kept); limbs are two-bone IK with the FIGURE's lengths toward the lab's ankles and wrists (or grips), bending
  toward the lab's knees and elbows (the bend plane gives the roll); a foot aims at the lab's toe with its roll
  from the shin; a hand on the pole is turned so its knuckle line lies along the shaft.
- **Best strips:** `previews/character/body/h1_run_game.jpg` and `h1_jump_game.jpg` (at game size she reads as a
  woman in a long coat running and leaping, with weight; better than the capsules), `h1_line_close.jpg` cells 5-7
  (#318-334: the vault on the pole reads), `h1_landing_game.jpg`.
- **Worst strips:** `h1_kneel_close.jpg` cells 3-6 (#1766-1781: the lab's knee is on the ground, hers is not —
  the rear leg stretches straight back and hovers; the kneel is lost) and `h1_strike_close.jpg` cells 3-7 (#126-142:
  the long bow carries, but the pole's head lands under the lamp, the free arm is flung back with a flat open hand,
  the near hand sits at her chin). Both are pass O's new poses: exactly where the coordinator expected the hardest
  test, and where the body is worse than the capsules today.
- **The roll** (`h1_roll_close.jpg`, #1572-1624) and the **vault** (`h1_vault_close.jpg`, `h1_line_close.jpg`
  5-7) carry: upside down and in the tuck nothing tears; the faults there are the hands and the coat (Q2).

## 2. What breaks (strip and cell; cells count left to right, row by row, the step is printed under each)

**P — proportions (the root fault).** The lab's figure is longer-limbed than any generated one: legs 0.91 against
0.71 m, arms 0.53 against 0.46 m, hip joints at 0.99 against 0.83 m. The solve keeps the mesh's lengths and lowers
the pelvis by `(0.827/0.99 - 1) * hip_height` (0.14-0.16 m standing).
- **P1, contacts miss** — `h1_strike_close.jpg` 3-6 (#126-138): the pole's head meets the post 0.14 m under the
  lamp the capsules strike; `h1_line_close.jpg` 4-5 (#310-318), `h1_kneel_close.jpg` 3-13 and `h1_landing_close.jpg`
  6-12: a planted pole's butt sinks about 0.14 m into the ground (the pole moves down with her).
- **P2, limbs that cannot reach go straight** — worst over each strip: legs short by 0.27 m at the vault take-offs
  (#329 in `line`, #2729 in `vault`: the trailing leg locks straight), 0.10 m in the run (#280, `h1_run_close.jpg`
  7), arms by up to 0.18 m (run #266, kneel #1812, landing #544): the arm locks straight and the hand stops short of
  the lab's hand.
- **P3, the kneel is lost** — `h1_kneel_close.jpg` 3-6 (#1766-1781): the IK aims her ankle where the lab's is, but
  her shorter thigh then cannot put the knee on the ground; she hovers in a straight-legged lunge. From #1791 (cell 8)
  the knee comes down and the kneel reads.

**T — twists (shoulder, wrist, hip).** No candy-wrapping or flipped joint anywhere in 14 strips once two solve bugs
were fixed (both mine, both found in the run close strip): the foot's roll had been taken from the world's up and
flipped on a pointed trailing foot (now from the shin); a hand on the pole had been rigid with the forearm (now
turned so its knuckles lie along the shaft). Hips are clean in the splits of `h1_jump_close.jpg` 4-7. The
shoulders are the weakest: the clavicles only ride the chest, so a raised arm (jump 3-5, strike 7) lifts from a
fixed shoulder and the coat's shoulder line breaks a little (not ugly at game size).

**H — hands.**
- **H1, no grip:** the generator's fingers are fused paddles (round-2 report); on the pole the palm lies against
  the shaft but nothing closes round it (`h1_run_close.jpg` 8-11, `h1_vault_close.jpg` 1-3).
- **H2, the free hand is a flat open paddle and gestures:** "ta-da" behind her at the contact (`h1_strike_close.jpg`
  3-6), at her chin (strike 5-6, line 4), spread "jazz hands" in the roll (`h1_roll_close.jpg` 6-9), reaching
  forward like a sleepwalker in the kneel (kneel 3-7). The lab gives a wrist and nothing about the hand; the open
  rest hand is what shows. **Worse than the capsules** (their hand is a knob that reads as a fist).

**F — feet on the ground.** Planted feet stay where the lab plants them (the IK reaches the ankle exactly unless
P2); the soles sit flat in the landing and kneel. The trailing foot lifts early when the leg is short (run 7-9).

**G — head and gaze.** The head turns with the lab's yaw and leans with the neck; it never goes through the coat.
The gaze is the sculpted eyes' (straight ahead in the head): she looks down when the head pitches, which reads
right in the run and the landing, and she looks at nothing in particular at the contact (strike 3-6) where the lab
does not aim the head at the lamp.

**R — hair.** The stand-in's bun rides the head with no fault (all strips). The capsules' long braid and scarf have
no counterpart on this mesh: their motion (the lab's braid chain) is simply absent from her.

**C — cloth (the coat), the biggest visual fault.** The generator weighted the coat below the hips to the thighs.
- **C1, the front skirt is a stiff board on the forward thigh:** `h1_run_close.jpg` 1-5 (#262-274), the tucks in
  `h1_strike_close.jpg` 8-9 and `h1_vault_close.jpg` 8-10 (#2762-2782), and as a box on the front thigh in the kneel
  (`h1_kneel_close.jpg` 3-7).
- **C2, the back skirt lifts with the trailing thigh** instead of hanging: `h1_run_close.jpg` 8-10, `h1_jump_close.jpg`
  4-7.
- **C3, between the legs the coat stretches into a sheet** in the splits (jump 4-7, vault 1-2), and in the roll and
  the landing crouch it reads as a sack (`h1_landing_close.jpg` 7-12). There is no bell anywhere: nothing in the rig
  can open it.

**W — weights of our own.** Blender's automatic weights on the same bones are much worse than the generator's:
35 vertices unweighted and a sheet of geometry dragged behind the trailing foot (`h1auto_run_close.jpg`, every
cell). Keep the generator's weights and re-weight only the skirt (3d).

## 3. What the game needs

### 3a. From the generator (words the director can add to the figure's brief)
1. **Rest pose:** an A-pose: arms 40-45° below horizontal, elbows straight, palms toward the thighs; **five
   separate fingers** with a gap between each and the thumb clearly apart (no paddle); legs straight, feet
   parallel and flat, heels about 20 cm apart; head level, eyes ahead; facing straight forward.
2. **Not in the mesh:** no pole, staff or stick; no bag, satchel or strap; no lantern; no scarf ends hanging
   free; nothing held in the hands; nothing touching the ground but the soles; no base or plinth.
3. **The coat:** below the waist the skirt is a **free shell that does not touch the trousers**: an air gap of
   2-4 cm all round; open at the front below the waist (or with a front slit) and a back vent; a straight, level
   hem (at the knee or mid-calf); no geometry joining the skirt to the legs; the trousers and boots **fully
   modelled under the coat up to the hip**. For "Ters Lale": gathered (belted) at the natural waist and the skirt
   flaring 10-15° from vertical at rest, so it never touches the legs. Sleeves end above the wrist.
4. **Hair:** a bun close to the head is fine (it rides the head bone). A braid or loose strands must **hang free
   down the back**, straight, with a clear gap from the collar and the back; nothing fused to the coat.
5. **Rig:** the same 80-joint UE-mannequin rig (the solve uses these names, including the metacarpals for the
   hand on the pole); skin weights of the coat skirt can be anything: we re-weight the skirt by code to our skirt
   bones (3d) — the generator's skirt weights follow the thighs and that is the fault C1.
6. **Proportions:** do not ask the generator to match the lab. Its legs and arms will be whatever they are; the
   **lab takes the figure's measures** (one small data change in the lab, 3b). Measured on h1 at 1.66 m: thigh
   0.357, shin 0.357, ankle 0.113 above the sole, hip joints 0.827; upper arm 0.229, forearm 0.232; shoulders
   0.305 apart; hips 0.20 apart. The lab today: thigh 0.46, shin 0.45, ankle 0.08 (hip 0.99), upper arm 0.28,
   forearm 0.25, shoulders 0.34, hips 0.17.

### 3b. The portable solve
- **Where:** `pipeline/body/solve.py` (reference, ~300 lines, plain floats, 3-vectors as tuples, 3x3 as 9-tuples,
  no library), checks `pipeline/body/test_solve.py`, data `pipeline/body/rest_h1.json` (the rest pose in scene
  space: per bone parent, head, rest rotation) and `pipeline/body/test_poses.json` (three lab frames with the
  expected outputs to 1e-5).
- **In:** one `FigureSkeleton` (+ `pole_foot`, `pole_tip`, `hip_height`). **Out:** per bone a world position and
  rotation in scene space, and the **delta from rest** (what the engine applies, 3c).
- **Rule:** `frame(aim, hint)` = Y along the aim, X the hint made perpendicular, Z = X x Y;
  `delta = frame(target) * frame(rest)^T`; `rotation = delta * rest rotation`. Torso: rest frame = upright, facing
  +X. Limbs: two-bone IK with the figure's lengths, the bend direction by one rule for rest and lab
  (`bend_dir`: the middle joint's offset from the root-to-end line plus a 2 mm lean, forward for a knee and back
  for an elbow). Feet: aim at the lab's toe, roll from the shin. Hand on the pole: knuckle line along the shaft.
  Pelvis: the figure's hip midpoint at the lab's pelvis, lowered by `drop = (figure hip / lab hip - 1) * hip_height`
  (the bridge for P1; it becomes 0 when the lab takes the figure's measures). The hands' targets, the pole and the
  head move down with it.
- **Checks (all pass):** every output rotation proper and orthonormal; every bone keeps its rest length; the feet
  reach the lab's ankles and the hands their targets, or the shortfall is reported; the rest pose fed back as a
  lab skeleton returns the rest (torso and legs exactly, arms within 0.16°).
- **The three test poses** (h1, pass O's record; positions in metres, scene space; deltas as quaternions w, x, y, z):

**Pose 1 - step 31, standing at rest (turned toward the camera, right hand on the pole)** — drop -0.1599 m; reach shortfalls upperarm_l 0.082 m.

| bone | position (x, y, z) | delta from rest (w, x, y, z) |
|---|---|---|
| pelvis | 53.3449, 0.4186, -0.0118 | 0.9246, 0.1064, 0.3645, -0.0292 |
| spine_05 | 53.3355, 0.6945, 0.0110 | 0.9640, -0.0349, 0.2585, 0.0511 |
| head | 53.2904, 0.9911, 0.0021 | 0.9825, 0.0046, 0.1527, 0.1065 |
| thigh_l | 53.3957, 0.3277, 0.0494 | 0.9544, -0.0130, 0.1889, 0.2310 |
| calf_l | 53.5371, 0.0014, 0.0138 | 0.9773, -0.0707, 0.1921, -0.0553 |
| foot_l | 53.4650, -0.3465, 0.0672 | 0.9645, -0.0504, 0.2490, 0.0723 |
| thigh_r | 53.2614, 0.3715, -0.0937 | 0.9106, 0.0406, 0.4100, 0.0333 |
| upperarm_r | 53.2097, 0.7791, -0.1138 | 0.9557, -0.2103, -0.0925, 0.1842 |
| lowerarm_r | 53.2898, 0.5776, -0.1894 | 0.6858, -0.0294, -0.3641, 0.6295 |
| hand_r | 53.5014, 0.6401, -0.2200 | 0.7436, -0.1771, -0.2898, 0.5760 |
| hand_r in Unreal | 5350.14, 22.00, 64.01 cm | 0.7436, -0.1771, -0.5760, -0.2898 |

**Pose 2 - step 126, the strike's contact (the long bow)** — drop -0.1446 m; reach shortfalls upperarm_l 0.025 m, thigh_r 0.048 m.

| bone | position (x, y, z) | delta from rest (w, x, y, z) |
|---|---|---|
| pelvis | 53.2762, 0.8201, 0.0061 | 0.9016, 0.0365, 0.1523, -0.4032 |
| spine_05 | 53.4403, 1.0424, -0.0109 | 0.9608, -0.0145, 0.0430, -0.2737 |
| head | 53.5260, 1.3204, -0.0296 | 0.9858, -0.0101, 0.0106, 0.1676 |
| thigh_l | 53.2433, 0.7585, 0.1047 | 0.4672, -0.0045, 0.0175, 0.8840 |
| calf_l | 53.5451, 0.9478, 0.0760 | 0.9640, -0.0512, 0.0272, 0.2594 |
| foot_l | 53.6904, 0.6195, 0.0899 | 0.9319, -0.1502, 0.3288, -0.0301 |
| thigh_r | 53.1940, 0.7964, -0.0865 | 0.8851, 0.1366, 0.2844, -0.3423 |
| upperarm_r | 53.4471, 1.1503, -0.1747 | 0.6478, 0.3807, -0.6006, 0.2735 |
| lowerarm_r | 53.6694, 1.1940, -0.2124 | 0.5978, 0.3715, -0.6473, 0.2924 |
| hand_r | 53.8839, 1.2407, -0.1750 | 0.7271, -0.3961, -0.4179, 0.3740 |
| hand_r in Unreal | 5388.39, 17.50, 124.07 cm | 0.7271, -0.3961, -0.3740, -0.4179 |

**Pose 3 - step 280, the run (4.8 m/s)** — drop -0.1401 m; reach shortfalls upperarm_r 0.061 m, thigh_l 0.097 m.

| bone | position (x, y, z) | delta from rest (w, x, y, z) |
|---|---|---|
| pelvis | 53.8371, 0.3165, -0.0035 | 0.9910, 0.0155, -0.0136, -0.1319 |
| spine_05 | 53.9544, 0.5606, -0.0361 | 0.8729, -0.1041, 0.1939, -0.4355 |
| head | 54.1629, 0.7548, -0.1306 | 0.9352, -0.0863, 0.0288, -0.3424 |
| thigh_l | 53.8092, 0.2468, 0.0910 | 0.8675, 0.0195, 0.0161, -0.4968 |
| calf_l | 53.4948, 0.0786, 0.0659 | 0.8841, 0.0191, 0.0138, -0.4667 |
| foot_l | 53.1782, -0.0894, 0.0406 | 0.8796, 0.0493, 0.0570, -0.4697 |
| thigh_r | 53.8154, 0.2522, -0.1098 | 0.9503, 0.0174, 0.0584, 0.3054 |
| upperarm_r | 53.9383, 0.6519, -0.2093 | 0.7594, -0.4933, 0.1630, -0.3917 |
| lowerarm_r | 53.7569, 0.5274, -0.1435 | 0.7112, -0.4903, 0.1878, -0.4675 |
| hand_r | 53.5814, 0.4059, -0.0798 | 0.7631, -0.5181, 0.0781, -0.3785 |
| hand_r in Unreal | 5358.14, 7.98, 40.59 cm | 0.7631, -0.5181, 0.3785, 0.0781 |


### 3c. The shell's side (one paragraph)
The shell keeps the lab's figure as it is and adds one skinned mesh beside it (the stand-in's FBX,
`rigged_export.fbx`, imported as a Skeletal Mesh with its 80 bones; PC round 11 already posed such a mesh bone by
bone from code at about 10 µs a frame). Each rendered frame, after the lab's step, the C++ twin of `solve.py` turns
`LabFigure::skeleton()` into per-bone deltas, and a `UPoseableMeshComponent` takes them parent first, only for the
27 driven bones (pelvis, spine_01-05, neck_01-02, head, clavicles, upper arms, forearms, hands, thighs, calves,
feet): component-space rotation = `M * delta * M^T` applied to that bone's **own reference-pose** component
rotation (so whatever axes the FBX import gave the bones do not matter), location `100 * M * (p - actor origin)`
with `M` the axis map (x, y, z) -> (x, -z, y), i.e. Unreal = 100·(x, −z, y); every other bone follows its parent.
Presentation only: nothing reads it back; a hit-stop simply holds the last pose. The capsules stay available behind
a switch for the jury's before/after. **The smallest PC test that proves the axes:** two stills from a fixed
camera that matches the lab's at step 126, compared with ours: (1) the **rest still**: feed the rest pose (every
delta identity) — the mesh must look exactly like the unposed import (`previews/character/body/h1_pcref_rest.jpg`
is ours); a turned or mirrored bone there is an axis error; (2) the **known pose**: test pose 2 (step 126, the
strike's contact; its numbers are in `test_poses.json`, `hand_r_unreal` gives one bone already in Unreal axes)
beside `previews/character/body/h1_pcref_126.jpg`. If both match, the axes, the handedness and the parent order are
proven; then run the record live.

### 3d. Cloth and hair
**The coat (the bell of "Ters Lale")** — what I would build, in this order:
1. **A skirt of our own bones, parented to the pelvis, never to the thighs:** 8 chains round the waist at 45°
   apart (front, front-left, left, back-left, back, ... ), 3 bones each from the belt (the gathered waist) to the
   hem. The skirt's vertices are re-weighted by code: by angle round the pelvis to the two nearest chains, by
   height along the chain, blended into `pelvis`/`spine_01` over the top 6 cm; the legs keep the generator's leg
   weights (this needs the free skirt shell of 3a.3).
2. **Springs:** each skirt bone is a damped angular spring toward its rest direction **in the pelvis' frame**,
   driven by the pelvis' acceleration and gravity, sub-stepped at the lab's step. Stiffness `k = (2πf)^2` with
   LALE's frequencies (front 1.1 Hz, sides 1.25 Hz, back 1.4 Hz) and the damping as **one ratio per chain**
   (ζ ≈ 0.5), not per bone (charmotion found per-bone damping adds up four times).
3. **The bell:** the rest direction of every chain tilts outward by `6° + 18° * min(speed / run speed, 1)`, plus
   10° in the air, so the skirt opens like the inverted tulip when she runs and falls closed when she stops.
4. **The legs part it:** each skirt joint is pushed out of two capsules round the thighs (hip to knee, radius
   about 0.09 m) after the spring step: this is exactly what fixes C1 (the board on the forward thigh) and C2
   (the back panel lifted by the trailing thigh).
5. **The hem stays round:** one distance pass (two iterations) between neighbouring chains' joints keeps them
   within ±25% of their rest spacing, so the hem is one bell, not eight sticks.
6. **The lab already has the back of it:** its `CoatTail` (4 links from the back of the pelvis) can drive the back
   chain directly, so the coat the jury approved in profile is the coat the mesh shows; the other seven follow it
   through the ring pass.

**Hair:** the stand-in's bun is sculpted into the head and needs no bone (it rides `head` well in every strip).
The design's braid loop needs 4-5 bones from the nape (`braid_01..05`) aimed, by the same aim rule, at the lab's
own `braid()` chain points (6 points, already sprung in the lab) and two 2-bone temple strands as stiff springs
(2.2 Hz, ζ 0.2). That needs the braid generated hanging free (3a.4); h1 has none, so it was not tried here.

## 4. The honest look
- **Already better than the capsules:** at game size (`h1_run_game.jpg`, `h1_jump_game.jpg`, `h1_landing_game.jpg`,
  `h1_vault_game.jpg`) she reads at once as a woman in a long dark coat with weight in her legs; the run's lean,
  the leap, the vault on the pole and the roll all survive the change of body. The capsules read as a puppet.
- **Worse than the capsules:** the free hands (H2: open, flat, theatrical; the knob of a capsule reads better);
  the kneel at its first moment (P3); the coat in the run and every tuck (C1-C3: a board and a sack where the
  capsules' coat tail swings); the pole missing the lamp (P1). Under this neutral light the dark coat also reads
  less clearly against the dusk than the pale capsules; that is a lighting question for the engine, not a fault
  of the motion.
- **Stiff, not broken:** limbs that lock straight when short (P2) look stiff rather than wrong; nothing tears,
  flips or pops in 14 strips.
- **The three changes that would do most:**
  1. **One set of measures:** the lab's figure takes the generated figure's lengths (thigh, shin, ankle height,
     upper arm, forearm, shoulder and hip widths from the rest file). The drop goes to 0, P1-P3 disappear, the pole
     lands on the lamp, the kneel kneels; the jury re-judges the motion on her body.
  2. **The skirt of our own (3d):** 8 chains on the pelvis with springs, the bell term and thigh collision. This
     turns C1-C3 into the coat the owner asked to see.
  3. **Hands:** ask the generator for separated fingers (3a.1), and give each hand two poses the solve blends
     (a fist round the pole; a relaxed half-closed hand off it) by curling the finger bones the rig already has.

## The second finalist (h2): shown for the owner
Round 2's second pick, `lale_r2_h2` (the "tired" face, double-breasted, the cheek artefact), wears the same motion
through the same code by one argument: `h2_strike_game.jpg` and `h2_strike_close.jpg` (from its
`rigged_export.glb`, 2048 px texture; its full-resolution `rigged.glb` is in the PC's git-ignored `_big/`). Her
measures are within 1 cm of h1's (hip joints 0.833 m), so every fault above is the same on her. I chose **h1**: it
is the report's first pick and the only single-breasted coat, its bun reads at night, its face is plain and adult,
nothing is fused; h2's stronger face is the case for her, its cheek rod and double row of buttons the case against.
The two are close enough that both strike strips should go to the owner side by side. Round 1 left no usable mesh;
the code-built "Ters Lale" study is not a generated figure and was not considered.

## Not done / not verified
- **Nothing was run in Unreal** (it cannot run here): the shell paragraph and the PC test are written, not tried.
  The Unreal quaternion layout (our `M r M^T` against `FQuat`/`FMatrix` row conventions) is exactly what the PC
  test must prove; I have not verified it.
- **The C++ twin of the solve is not written**; the Python reference and its test numbers are.
- **The skirt bones, springs and the braid are designed, not built**; no picture shows them.
- **The lab's pelvis/chest/head bases are derived** from its joints (hip line, shoulder line, head yaw), not
  dumped: its private `pelvis_b_`, `chest_b_`, `head_b_` would be exact (a public accessor in the lab would remove
  the derivation; the lab's code was read-only for me). The head's pitch comes only through the neck-to-head line.
- **Lighting** is a neutral studio key, rim and grey-blue world, not the game's dusk; the backdrop is the lab's boxes
  drawn flat. The strips judge shape and motion, not the look.
- **Not tuned to flatter:** no cell was chosen or retouched; every strip is every n-th step of the record.
- **Strips I rendered and looked at:** all 22 files in `previews/character/body/`; the earlier versions they
  replaced (before the two solve fixes, before the proportional drop, before pass O) were looked at too and are
  overwritten. `h1auto_run_close.jpg` is from before pass O and before the proportional drop (the run did not
  change in pass O; its point is the weights).
- **Machine:** our dumper is built in `/tmp/sunturn_body_build/` and the work files in `/tmp/sunturn_body_work/`
  (both rebuilt by the one command). `feel_tool` was not rebuilt or touched.

