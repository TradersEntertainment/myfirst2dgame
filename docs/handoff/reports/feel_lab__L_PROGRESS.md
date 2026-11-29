# Feel lab pass L: the living body (progress; whoever continues reads this first)

> **Director's notes on round 1's sheets: `docs/handoff/reports/feel_lab__L_DIRECTOR.md` (read before the next change to the body).**

Working copy `/home/user/wt/feel-j` (branch `wt/feel-j`, started on HEAD 3b7e9b7, tree clean). The agent never runs a
state-changing git command; someone else commits (the "wip: feel lab pass L (snapshot n)" commits are not the agent's).
The brief: replace the mannequin's DRAWING with a procedural skeleton animated from the body's state, VISUAL ONLY
(digests A 687493cdf1204f21, B e8476e68a6db4556, goal 34c1bfed92fb8254 must not move), motion sheets old / new for a
jury, clips for the owner.

All clock times below are UTC of 2026-11-28 as the machine's `date` gave them. (Two earlier entries of this file were
headed "21:40" and "23:20": those were guesses and wrong; the real times were about 20:40 and 21:10.)

## Round 1 (ended 22:20)

### What exists (files)
- `Sunturn/Source/Sunturn/Shell/Demo/st_lab_figure.{h,cpp}` (NEW, portable C++17/20, no Unreal include, no macro):
  `stdemo::LabFigure`: the skeleton (pelvis, two-segment spine, chest, neck, head, two-bone IK legs and arms, hands,
  feet), the gait from distance, the feet's plants, the pose channels with their blends, the pole in her hands, the
  spring chains (braid, scarf end, coat tail, two front flaps), and the 40 fixed parts it draws with. No rule reads it.
  The types the drawing shares moved here from st_feel_lab.h (`LabPart`, `LabPose`, `PoseKind`, `LabTint`, `CoatTail`).
- `Shell/Demo/st_feel_lab.{h,cpp}`: `FeelLab::set_figure_style(LabFigureStyle)` (`Living` is the default, `Mannequin`
  is the drawing as it was before pass L: its code path is untouched), `figure()`, `set_run_cap_bonus` (tool / test
  only: the sprint of a full breath; never part of a record).
- `native/demo/feel_tool.cpp`: `dump-sheets [--figure old|new]`, `figure-measures [<record>...]` (digests, planted
  slide, aim error, single-step pops), `pose-jumps ... [--figure old|new]` (the J4 measure, for either drawing).
- `native/demo/draw_motion.py` (REPLACED the J-2 one-off): `strips`, `clips`.
- `native/demo/Makefile`: target `motion_sheets`; every configuration's test run also replays the three records under
  the living body and greps their digests (`build/<cfg>/figure_measures.txt`).
- `native/demo/test_feel_lab.cpp`: 14 new tests `figure_*` (35 in all; no existing test changed).
- `Sunturn/Content/Sunturn/Data/probe_feel.json`: regenerated ("looks" gained "dark", "scarf").
- `previews/feel_lab/motion/`: `new_1..4.png`, `old_1..4.png`, `new_<n>.mp4`, `new_<n>_half.mp4`, `both_<n>.mp4`,
  `measures.txt` (all of 22:16, the final state).
- The jury's folder `/tmp/mv_r1/`: exactly `P1..P4.png` (the body before pass L) and `Q1..Q4.png` (the new body).

### The Unreal shell: what was touched (UNVERIFIED until the PC round)
- `Sunturn/Source/Sunturn/Shell/SunturnProbeDemo.cpp`: two lines in `FeelTintKey` (`LabTint::Dark` -> "dark",
  `LabTint::Scarf` -> "scarf"). Nothing else.
- The part cap: `lab_max_parts` 24 -> 40 (now in st_lab_figure.h). The shell sizes nothing by it on its side: it loops
  `Pose.count` (bounded by the constant) and gives every part the dynamic id `100 + part.id`; ids 100..299 are free
  (zone 2's parts start at 300); components live in a TArray / TMap in `USunturnScenery::ApplyDynamics`. A part whose
  SHAPE changes under one id destroys and recreates its component, so the living body keeps one shape per id for good
  (40 parts every step, measured). UNVERIFIED on the PC: 40 dynamic parts instead of 18, the two new tint keys (a look
  the shell does not know falls back to its default material), and that a part's SIZE may change every frame (the
  chest swells with her breath by 5 %).

### Log
- [x] 19:50 read the lab, the body, the tests, the shell's part drawing; baseline `make -C native/demo test` green.
- [x] ~20:40 skeleton, gait, chains, pole, the sheet tool and the old body's strips; looked at every strip, fixed what
  showed (chains whipped up, the first step hung, hips too low, hair over the face, the tail floated, sticky swing,
  the skid, the hard landing's fold, the pole under the floor).
- [x] ~21:10 tests for the figure, `figure-measures`, the Makefile target, probe_feel.json, mock compile, full test
  green; the walking staff (pole mode 7).
- [x] 21:25 - 22:00 A SECOND PASS ON CONTINUITY, after running the old J4 pop measure on the new body (it had never
  been run on it): it found real jumps the 30-per-second strips hide. Found and fixed, each looked at step by step:
  - hair and scarf WHIPPED ABOUT ON THEIR OWN at rest after a stop or a turn (the "lies in front of her" state had no
    stable place: its end moved 0.3 - 0.6 m a step). Now: thrown, they swing out and fall back by their own weight;
    her back takes them again gently; the surfaces' ends are tapered. Tested (`figure_continuity`).
  - a walk could have BOTH FEET IN THE AIR for a third of a second (out of a skid's stance, walking back). Now a walk
    always keeps a foot down (the foot in the air is hurried down, the other waits). Tested.
  - the walking staff's butt leapt 0.8 m when the cycle passed 0.4; now it goes by distance alone. Tested.
  - the pelvis dropped / rose in one step when a foot planted on a lower stair or let go; now feet on their way down
    bring it down with them and it rises at a pace; a settling foot comes down on her own level.
  - a pose target that leaps with no change of state (a jump cut short, an air jump) is blended like a change of
    state; an air take-off blends too (and its squash is half, without the arm).
  - hands jumped along the pole with every change of grip; the grip's place is now blended (and survives the pole's
    slide off the floor); an elbow comes round at a pace, never flips; the mantle's hand goes to the lip and comes off
    it over a few steps; a foot high in the air at a landing or a mantle's end steps down quickly instead of snapping.
  - quick placements of a foot were 4 - 5 steps whatever the distance (a foot 0.95 m in 5 steps); now never faster
    than a leg goes. The swing foot arrives on its heel / ball where the planted foot's ankle is (no knee snap at
    every contact). A brink she walks off: the foot is not planted on air.
  - the strike: the sweep already swings at what it will meet (the rule's own `choose_sweep_target`, read only) and
    the plant's butt reaches for the iron it is coming over (the rule's capsule, read only); an aim let go is
    blended; the latch puts the butt on the iron at once while the pole still passes through her hand.
  - the pole's "never under the floor" used the floor query that answers "her feet's height" in open air: in the air
    its butt could not go below her feet, and it jumped 0.45 m when the ground left the query's window. Now a true
    floor query, eased over a step's edge.
  - the gait's lock to the body's footsteps is a tenth at most (was a sixth) and to either foot's footstep, and the
    first step from rest is short (0.19 .. 0.26 of a cycle): steps of one length with both feet down between them.
- [x] 22:00 strip 1 lengthened (the walk is 196 steps: 1.75 cycles, so that a walk can be read at all).
- [x] 22:03 - 22:15 THE DIRECTOR'S NOTES (feel_lab__L_DIRECTOR.md, found at 22:02; worked through in its order):
  1. the stance at rest: two stances, never a plumb line. On the back leg: hips forward, shoulders round, the front
     foot at ease ahead (flat, its knee soft because that hip hangs), the staff leaning against her shoulder. On the
     front leg: chest open, the back foot on its ball, the staff at arm's length. She begins in one (spawn), settles
     into the other one after every move, and changes by herself every 3.5 - 6 s: her feet STEP to the new stance.
     Breath: the chest part swells 5 %, shoulders, upper spine and head go with it. Out of breath after a run, a
     sprint, a jump (`exertion()`): faster (3.7 s -> 1.15 s) and deeper, fading in about 6 s. Tested (`figure_stance`).
  2. the walk: more lean and a rocking trunk, a nod a step, the head leading, the free arm swinging from the
     shoulder with an elbow that opens on the way back and folds late on the way forward.
  3. the head's flicker: the hair mass was drawn in front of or behind the skull by the sign of a few degrees of
     head yaw (the chest's counter-rotation each stride). It now stays on the skull's back half; only a head turned
     well toward the camera shows the face in front of it. Looked at: every run cell has the same head.
  4. the landing: the drawn fold is half as deep again as the body's number and takes its time (down in a tenth of
     a second, up through the next half second); the trunk comes forward, the arms come down, the staff's butt
     meets the ground as she folds (a landing she stands in); at a run the fold is shallower and she is out of it
     within a stride. The hard landing keeps its own shape (hand down, pole held back).
  5. start / stop: she settles out of the brace into the stance of note 1 (the other one each time).
  6. no two strides alike: two slow wanderings along the ground she covers vary the arm swing (13 %), the bob, the
     trunk's lean, the elbow and the pole's angle. (Small. See "known weak".)

### Measures (gcc20, `previews/feel_lab/motion/measures.txt`, final state)
- A 687493cdf1204f21, B e8476e68a6db4556, goal 34c1bfed92fb8254: replay OK under the living body, in all five
  configurations (`make -C native/demo test JOBS=3`: all passed; lint 0 findings over 11 files; feel lab 35 tests,
  425 checks). `bash native/mock_compile.sh`: all passed.
- Largest slide of a planted foot: 0.00000 m over the four strips' inputs and the three records (13.2 k planted
  foot-steps). A skid's feet slide by design (0.33 m at most) and are measured apart.
- 328 aimed steps, largest aim error 0.00000 m. 40 parts every step.
- Single-step pops over 6 cm (a part's move in one step more than 2.5 x the steps before and after), body parts over
  the three records: 103 (A 38, B 46, goal 19), cloth and hair 24. A scratch count over all 40 parts (the pole
  too) gave 2432 before the continuity pass and gives 159 now. What is left is by rule or by choice: the strike's
  own wind-up (3 steps from rest to contact: the arms get there in 3 steps; the largest, 0.41 m, is a hand on its
  2nd step) and the take-off's squash on the take-off step itself. Outside those the largest is about 0.20 m: her
  far hand on the first step of turning round out of a stand (the turn's spring starts at its full pace).
- 15 s at rest: in its stillest second a body part still moved 0.026 m.

### Not verified / known weak (the agent's own eye)
- Nothing Unreal-side (see above).
- The clips were looked at only as sampled frames, never played: timing and rhythm are unjudged.
- The stances are sagittal (seen from the side): hip-out and shoulder-tilt happen in depth and barely show; what
  shows is the feet, the knee, the slouch and the staff. Within one stance the cells still differ only by breath.
- The walk is better, not yet good: the trunk moves, but the hips do not visibly drop and the step still reads long
  and deliberate; the staff swings like a metronome.
- Note 6 is only begun: variation is small and smooth; a loop point is still easy to find in the run.
- The skid's brace reads as a stiff plank for a few cells (strip 2 cells 36 - 41, strip 4 cells 227 - 232).
- The strike's wind-up is 3 steps by rule: the arms snap there (the largest pops left).
- At a walk's start the scarf's end flicks out level for two cells.

## Round 2 (began 22:20 UTC)

Round 1's jury (three blind viewers) gave the new body 7 / 7 / 7 for "alive" and for "wants to keep watching" (the
old one 3): NOT 8, so the pass is not done. In round 2 the jury's folder is `/tmp/mv_r2/` and the letters are
SWAPPED: `P1..P4.png` = the NEW body, `Q1..Q4.png` = the body before pass L.

What the viewers named (their frame numbers are the strips' indices), most often first:
1. The stop out of the sprint (strip 1, 99 - 104): "knotted, broken-looking hip and leg poses", "the body suddenly
   shrinks and crumples, an arm flails out and the pole snaps upright: a glitch, a collapse". Wanted: the lead foot
   plants ahead, knees bend, hips drop, the trunk leans back against the momentum, the pole stays low or digs in as
   a brake, and only then she rises.
2. The jumps (strip 3): the standing jump (8 - 17) "sits on an invisible stool, hovering with very little arc", the
   pole "snaps out flat"; the running jump's take-off (49 - 53) "almost flat with the legs splayed, floaty and odd
   rather than powerful". Wanted: a deeper, faster crouch, a full stretch out of the ground, a visible peak and
   fall, the pole held with intent.
3. The strike (strip 4, 131 - 135): its recovery "flails, the pole snapping through weightless angles"; wanted a
   clear anticipation and a settle, a pole that feels heavy.
4. The idle (strip 4, 5 - 120) "still fairly static".
5. The vault (strip 4, 205 - 212): "hangs nearly vertical while travelling sideways: hoisted rather than sprung".
6. "some sprint frames lean so far forward they look unstable"; "a few poses look broken at the hips".

### Log
- [x] 22:20 - 22:27 read the whole figure (st_lab_figure.cpp), its tests, the sheet tool; looked at the jury's places
  step by step at a larger scale (scratch tool, not in the repo). What I found behind their words:
  - the stop: both feet end up TOGETHER ahead of her (the planted foot counts as "front" while the other is in
    the air), she sits back on two straight legs; the coat's tail and flaps (thin dark strips) hang free behind
    her hips and read as a second pair of legs; the body stops dead in 8 steps over 0.13 m, so everything a stop
    shows must be drawn after the body has already stopped; the pole goes from the carry to upright in 8 steps.
  - the jumps: the apex pose is held for 20 - 28 steps (the weights by vy saturate): a hover. The tuck is a chair
    (thighs level, shins down, trunk upright), the pole goes flat in 12 steps. Nothing is on the ground at the
    take-off: the squash is 6 cm for one step.
  - the strike: 3 steps of wind-up by rule, then the aim is held 17 steps (freeze included), then the pole turns
    a whole circle backward in 40 steps in one hand while the body stands.
  - the spring off the pole: the "soar" pose is upright with an arm up.
- [ ] PLAN (in this order): (1) the air: a push-off with the feet still on the ground, poses keyed along the whole
  arc (never held), the pole rocking about upright instead of going flat, the spring flown feet first; (2) the
  stop: one foot ahead, one under her, hips down, back lean, the pole dug in ahead as a brake, then she rocks
  forward over her feet and rises; the coat's skirt flared so it reads as cloth; (3) the strike: a thrust with
  the whole body, then one heavy wheel led by the pole's own weight, a settle; (4) the idle: a sequence of small
  acts inside the first four seconds; (5) less lean in the sprint.
- [x] 22:27 - 22:45 (1) THE AIR, done in st_lab_figure.cpp (builds; tests not yet rerun):
  - a push-off: the feet that stood on the ground hold it for the first steps of a jump (`push_steps_`), the hips
    are held to the ground she left (`launch_floor_`, `launch_hip_`, `dip_at`), dip 17 cm (8.5 at a run) and
    then let go for the pose's height over steps 4 - 10; a foot leaves the ground when its leg is long (never a
    slide: it is released on that step). In the run's flight the foot about to land comes down and pushes.
    The free leg leads in the air (`lead_`), the pushing leg trails.
  - the air's poses are KEYED along the arc (`AirTable`, `air_pose_at`, `air_u_`: 0 take-off, 0.5 top, 1 ground;
    rising by vy / v0, falling by time gone against time to the floor, `seconds_to_ground`): standing jump,
    running jump, the spring off the pole (flown feet first, leaning back, opening over the top), a fall. The
    tuck holds the carried pole in both hands (128 deg, never flat). A long fall treads the air.
- [x] 22:45 - 22:54 (2) THE STOP, done: `enter_skid` chooses a front foot once (`skid_front_`), brace 0.44 m ahead /
  0.25 m behind, the feet slide on into it for a moment after the body has stopped; hips -22 cm, back lean;
  `rock_` (kicked when the body stops) brings her trunk on over the front foot; she rises slowly; the stance she
  settles into keeps the brace's front foot ahead (`stance_lead_`); the pole's butt is dug in 0.9 m ahead
  (`brake_staff_`) and hops to her side as she rises (`staff_hop_`); the coat's tail is free of her legs for 34
  steps at a hard stop. (Tried: a flared coat skirt. Worse at a run, it reads as a club: reverted.)
- [x] 22:54 - 23:03 (3) THE STRIKE: a sweep that will meet something goes STRAIGHT to its aim through the wind-up (the
  pole's end 0.45 m in two steps instead of 1 m a step); the aim is held 3 steps past the contact and its freeze
  (`contact_k_`), then the flourish begins inside the sweep: ONE WHEEL of 66 steps led by the pole's weight
  (`wheel_`, `wheel_from_`: forward and down first, under her hand, up behind her and over), the hub hand placed
  against the world so its end clears the ground, her knees give, the chest and the head follow; a settle
  (`settle_`). A connected sweep without a flame sags and is lifted home. (4) THE IDLE: clocks start earlier
  (look 12, weight shift 136, the hand to the scarf 250 = `tidy_`, tap 345, lean on the staff 470); she looks
  to a LAMP's port before any iron, with her chest; every second look is back over her shoulder.
- [x] 23:03 - 23:10 found by measuring (`pose-jumps --at <step>`, new): a plant pressed in a jump's first steps
  popped the whole body 0.30 m (the plant's pose against the ground-held hips): a plant now lets go of the
  ground. The landing's overshoot was clipped by the feet (0 mm): she now comes up onto the balls of her feet
  for it. The launch's arm throw slowed a little (0.7 x the blend's half-life instead of 0.5 x).
- [x] 23:10 - 23:15 six new tests (figure_push_off, figure_air_never_held, figure_stop_brace, figure_strike_wheel,
  figure_idle_acts, figure_spring); no existing test changed. `make -C native/demo test JOBS=3`: all five
  configurations passed (feel lab 41 tests, 459 checks); the three digests under the living body; largest slide of
  a planted foot 0.00000 m; lint 0 findings; `bash native/mock_compile.sh`: all passed.
- [x] 23:15 - 23:30 looked at every strip of the new body again at full size and as black silhouettes; fixed what
  showed: the standing jump's way down was a second chair (now she opens long and reaches); the running jump's
  trailing leg stays long through the sail and folds only to come through; the pole no longer whips on a
  take-off (its blend is never halved); a leg that trails past a ledge's edge is no longer lifted to "her feet's
  height" (there is no floor there); out of the air she runs on off the foot that landed ahead; a foot within
  one step's fall of the ground simply lands; the coat's tail swings in a curve (it kinked like a limb in the
  stop); a walk off an edge is a STEP: the foot on the edge stays, she sinks over it, the other reaches down
  (`step_off`); the foot that pushes a running jump is planted exactly where it is (it leapt 0.13 m). The
  strike of strip 4 is pressed 2 steps later (482) so that its 3 steps of wind-up fall across a cell.
- [x] 23:31 final state: `make -C native/demo test JOBS=3` all five configurations passed (feel lab 41 tests, 459
  checks; lint 0 findings; A, B, goal replay to their digests under the living body in every configuration);
  `bash native/mock_compile.sh` all passed; `make -C native/demo motion_sheets` rendered (strips, clips,
  measures.txt).
- [x] 23:31 - 23:42 looked at the final strips and found one more thing, in the hard landing: THE BRAID STOOD ON HER
  HEAD LIKE A STICK for 0.15 s and then floated forward for 0.2 s. Three causes, three fixes (all in the chain's
  step): (a) bowed deep (the chest's up axis more than 57 deg off plumb) her back is a roof, not a wall: hair
  and scarf are let go (`bowed`); (b) a braid's links give when PUSHED together (`ChainLook::squeeze` 0.25, down
  to 0.6 of their length): dragged down by her head and then stopped, it folds; (c) on the ground a part of it
  above its root weighs 2.6 x and `follow` no longer slows its fall (`ChainLook::topple`; 0 in the air, where it
  must stream up behind her). Now it flicks up in a curl, falls onto her shoulder and lies down her back as she
  rises. Also: the idle sways a little more (hips 2.4 cm, the spine against it) and breathes a little deeper.
- [x] 23:42 FINAL STATE OF ROUND 2 (after the last change): `make -C native/demo test JOBS=3`: all five
  configurations passed (feel lab 41 tests, 459 checks; lint 0 findings over 11 files; A 687493cdf1204f21,
  B e8476e68a6db4556, goal 34c1bfed92fb8254 replay under the living body in every configuration);
  `bash native/mock_compile.sh`: all passed; `make -C native/demo motion_sheets`: strips, clips and
  `previews/feel_lab/motion/measures.txt` rendered at 23:41; `/tmp/mv_r2/` filled and checked: exactly
  P1..P4.png (NEW body) and Q1..Q4.png (before pass L), same sizes, pixels only.

- [x] 23:45 the push-off test's floor raised from 8 to 12 of 16 (measured: 14); the whole suite and the mock compile
  run once more after it: all five configurations passed, mock compile all passed. Checked: the rendered sheets
  are the final binary's frames (`dump-sheets` equals `build/sheets_new.json` / `sheets_old.json` byte for
  byte), and the old and the new sheets have the same step, feet, pose kind and facing on all 1006 frames.
  ROUND 2 IS HANDED OVER: the jury's folder is `/tmp/mv_r2/` (P = NEW, Q = before pass L). Nothing is running.
  If the jury still does not give 8: start from "Round 2: not verified / known weak" below and from their words.

### Round 2: what changed (files)
- `Sunturn/Source/Sunturn/Shell/Demo/st_lab_figure.{h,cpp}`: everything above (the air's keyed arc and push-off,
  the stop's brace, the strike's thrust and wheel, the idle's acts, the hair's fall). Still portable C++17/20, no
  Unreal include, no macro; still 40 parts, every id one shape, no new tint. The header's opening comment
  describes the new behaviour.
- `native/demo/test_feel_lab.cpp`: 6 new tests (`figure_push_off`, `figure_air_never_held`, `figure_stop_brace`,
  `figure_strike_wheel`, `figure_idle_acts`, `figure_spring`): 41 tests in all, 459 checks. NO existing test was
  changed or loosened.
- `native/demo/feel_tool.cpp`: `pose-jumps ... --at <step>` (what the body, the pole and the feet do on the steps
  around one step: how the pops above were found); strip 4's strike is pressed at step 482 instead of 480.
- `previews/feel_lab/motion/`: all strips, clips and `measures.txt` re-rendered (23:41).
- The Unreal shell: NOT TOUCHED in round 2 (`git diff` against the round's first snapshot shows no file outside
  `Shell/Demo/`). What round 1 left unverified until the PC round still stands, unchanged: 40 dynamic parts instead
  of 18, the two tint keys "dark" and "scarf", part sizes that change every frame.

### Round 2: measures (gcc20, `previews/feel_lab/motion/measures.txt`)
- A 687493cdf1204f21, B e8476e68a6db4556, goal 34c1bfed92fb8254: replay OK under the living body (all five
  configurations).
- Largest slide of a planted foot: 0.00000 m over the four strips' inputs and the three records (13.6 k planted
  foot-steps; a foot that pushes a jump off is measured too, and is let go on the step its leg is long). A skid's
  feet slide by design and are measured apart: 0.456 m at most (round 1: 0.33; the brace is wider and the feet
  slide on into it after the body has stopped).
- 194 aimed steps, largest aim error 0.00000 m. 40 parts every step.
- Single-step pops over 6 cm, body parts over the three records: 93 (A 35, B 49, goal 9; round 1: 103), cloth
  and hair 8 (round 1: 24). The largest: 0.448 m, her left hand on record B step 258 (a sweep pressed on the very
  step a spring throws her: the strike's 3-step wind-up, by rule); outside the strike about 0.23 m (a hand on a
  take-off's first step).
- 15 s at rest: in its stillest second a body part still moved 0.073 m (round 1: 0.026).

### Round 2: not verified / known weak (the agent's own eye)
- Nothing Unreal-side (see above).
- The clips were again looked at only as tiles of consecutive 60-a-second frames, never played: rhythm is unjudged.
- The idle's first second shows only the look up to the lamp; the larger acts come from 1.1 s on. And her FREE arm
  is the far arm whenever she faces right: its acts (the hand to her scarf, the open arm of the wheel) are half
  hidden behind her trunk in that facing.
- The strike's wind-up is 3 steps by rule: an anticipation BEFORE the contact cannot be drawn (it would cost input
  time). What sells it is after: the held aim, the wheel, the settle. At its fastest the wheel turns about 36
  degrees between two cells of the strip; whether that reads as weight or as spinning is the jury's to say.
- The take-off's crouch is 17 cm in 3 steps (it has to be on the take-off steps themselves): a snap, not a wind-up.
- A running jump is pushed off a foot when one is on the ground, has only just left it or is about to land: 14 of
  the 16 moments of the stride the test tries (its floor is 12); in the other 2, the middle of the stride's
  flight, she leaves with both legs blending into the launch.
- The spring off the pole: for about 3 cells her legs are level ahead of her; it may read as sitting in the air.
- Two run cycles still differ only a little (round 1's note 6 was not worked on).

## Round 3 (began 23:46 UTC of 2026-11-28; times below are UTC, most of them past midnight: 2026-11-29)

Round 2's jury (three blind viewers; in round 2's folder P was the NEW body) gave the new body 7 / 6 / 7 for "alive"
and for "wants to keep watching" (the old one 3 / 3 / 3 and 3 / 2 / 2): NOT 8. In round 3 the jury's folder is
`/tmp/mv_r3/` and the letters are swapped back: `Q1..Q4.png` = the NEW body, `P1..P4.png` = the body before pass L.

What the viewers named (frame numbers are the strips' indices), most often first:
1. The turn at a run (strip 2, 16 - 21; two viewers' weakest): "squashes into an unreadable twist, faces the camera,
   the pole snaps to the opposite side: a pop, not a pivot", "a thin edge-on pose... the feet seem to slide". Wanted:
   the outside foot digs in, the body dips and leans into the turn, pole and torso come round over 6 - 8 frames with
   follow-through.
2. The stop (strip 1, 99 - 102 and 108 - 118; two viewers): "hunches abruptly, the pole flips back to upright in a
   jerky way", then "goes noticeably upright and wooden". Wanted: a clear braking lean back, one or two shortening
   steps, a settle onto both feet.
3. The idle (strip 4, 5 - 120; one viewer's weakest): "nearly a still picture, no visible breathing, weight shift or
   head movement".
4. The start from standing (strip 2, 57 - 63; one viewer): "from an upright pose it jumps straight into a full lean".

### Log
- [x] 23:46 - 00:00 read the progress file, the whole figure (st_lab_figure.cpp), the sheet tool, the figure's tests;
  looked at round 2's strips at the jury's places step by step at a larger scale (a scratch viewer, not in the repo)
  and traced the body there. What is behind their words:
  - the turn: the body itself reverses in 17 steps (4.8 -> 0 in 6.5 steps, -> -4.8 in 10 more) and moves 0.10 m on
    and back. The drawn yaw (a spring) is 60 % round after 8 steps while the lean (two springs behind the body's
    acceleration) only shows after 10: at the moment she is seen from behind she stands upright with her arms
    hanging, bent knees pointing into the depth (short legs). The carried pole lies in her own sagittal plane, so it
    foreshortens to a short upright stick and comes out the other way: the "snap". When the foot that plants is her
    left one and she turns with her back to the camera, the legs cross.
  - the stop: the body stops within 8 steps; the brace (hips -22 cm, trunk from +12 deg to -24 deg, head down,
    shoulders up, the pole's butt down 0.5 m) arrives in 4 - 6 steps: one cell. Then the brace is HELD for 8 cells,
    and she rises into a plumb stand.
  - the idle: in profile the far arm's acts are hidden behind her trunk, a weight shift happens in depth, breath
    moves a part 2 px: 16 of 24 cells are copies.
  - the start: the body is at full speed after 12 steps; the drawn lean begins on step 8 and is whole on step 14.
- [x] PLAN (all five parts are in the code as of 00:30; see the entries below): (a) a real yaw: unwrapped, the pivot's sense by the foot that plants (the planted foot is the OUTSIDE
  foot: she opens toward her free leg, through the front or the back), a scripted S over about 20 steps, the lean and
  the dip at once; the free knee leads into the new way; the carried pole keeps its line and swings over the top in
  the picture's plane on a spring with an overshoot; (b) at rest she stands turned a little toward the camera (both
  arms and the hips' shift show), the far foot ahead; (c) the stop: the brace arrives over 3 - 4 cells with overlap,
  is never held, a catch step, a rise with an overshoot into the stance; (d) the start: lean and drop from the first
  step; (e) the idle: acts that show in a cell every sixth of a second.
- [x] 00:00 - 00:14 (about) THE TURN, in st_lab_figure.{h,cpp} (looked at step by step on four footings: the sheet's own, 14 and
  30 steps later, and mirrored, with the new development knobs `FEEL_SHEET_SHIFT=<steps>` / `FEEL_SHEET_MIRROR=1` of
  `feel_tool dump-sheets`; unset, the sheets are the sheets):
  - the yaw is unwrapped (`yaw_base_`, `begin_yaw` before the feet, `step_yaw` after them). A plant and pivot decides
    its sense in `enter_brake`: the planted foot is her OUTSIDE foot (her right foot: her yaw grows; her left: it
    falls), so she opens toward her free leg, through the front or the back as her feet fall. Its yaw is an S over
    about twenty steps (`turn_age_`), chest a little ahead, head at once. Any other change of facing goes the shorter
    way round (from a clean profile: through the front).
  - the brake foot is the one that is ahead or will be soonest; a foot that stands under her is put out ahead in one
    quick step, heel first (no slide). The lean into the new way is there from the first step (`pivot_age_`: back
    against her speed, into the turn, forward into the drive), the hips dip 19 cm, the free knee leads into the new
    way (`knee_fwd`), her arms are thrown on and swing out wide.
  - the carried pole lies in the plane she is turning to and keeps its line in the world: it swings OVER THE TOP into
    its new carry on a spring with an overshoot (`pole_turn_`): one arc, at full length, never seen end on.
- [x] 00:14 - 00:20 (about) THE STOP: the brace arrives over a sixth of a second (hips first, the trunk after them:
  `skid_trunk_`), is never held (the rock forward is kicked at step 17 of the stop: `stop_age_`), the feet take a
  catch step and a recovery step (`settle_stage_`), she rises a little past standing. No hunch (no shrug, the head
  stays up). The staff is dug in 0.64 m ahead at a pace (not thrown down) and held off with a straight arm, so it
  pivots to upright on its butt as she comes forward; it is taken home only when she has settled. Out of breath (after
  a sprint) she leans on it with both hands at arm's length, head down (`winded_`), then stands.
- [x] 00:20 - 00:30 (about) AT REST: she stands turned half a radian toward the camera (`turnout_`: hips most, chest less, head
  hardly), the far foot leading: both arms show, a shift of weight is seen. She has a NOSE (part id 3, which drew her
  neck: the neck is under the scarf's wrap; same shape, a cylinder; 40 parts as before): a look up to the lamp, a look
  back, the head leading a turn can now be read. The first seconds of a rest are one phrase (look up, hand to the
  scarf's knot (put there by IK), shift of weight with a step, tap, look back, lean on the staff). The start: `moving_`
  rises at once, the drive is on from the first step of a run asked for from rest (`FigureFrame::run`, set by the lab).
  The coat's panels are wider (they read as a coat's skirt, not straps). In the SHEETS the far limbs are drawn in
  shade (draw_motion.py TINTS[1]: a far arm's gesture was the paper's own tone and could not be seen; the same for
  both bodies).
- [x] found by the pop measure and fixed: the pole's slide off the floor was carried twice on a change of grip (a
  0.53 m jump of the pole when she walked off out of a hard landing's recovery: record A step 1583); the staff runs
  from its butt to her hand in the picture's plane (it could not be reached while she turned through the front).
- State at 00:30: gcc20 builds; `feel_tests` 40 of 41 pass. The ONE failure is `figure_start_stop_turn`'s old timing
  check ("pelvis yaw > 0.6 rad after 7 steps, in (0.6, 2.6), > 2.6 at the end": it assumed a spring through the back);
  it has to be rewritten for the new pivot (NOT yet done). A, B, goal replay to their digests; planted-foot slide 0;
  pops A 30 / B 42 / goal 2 (round 2: 35 / 49 / 9). Not yet run: the other four configurations, lint, the mock
  compile. Not yet rendered: the final sheets, the clips, /tmp/mv_r3/.
- [x] 00:30 - 00:50 after the first look at the whole sheets:
  - the idle's first phrase re-ordered so that each act shows (look up 0.1 s, shift of weight 0.9 s, hand to the
    scarf's knot 1.6 s (in the open stance, where her chest is clear of the staff), tap 2.5 s (slower: 30 steps up
    and down, then once more, smaller), look back 2.9 s, lean on the staff 3.6 s); out of a stop the first shift comes
    later. The back stance is an S over her rear foot (it leaned back like a plank for a while: seen and undone).
  - a stop's heel throws DUST (`LabFigure::puff`, drawn with the J-2 layer's puffs by `FeelLab::step_figure`, living
    body only: the mannequin's sheets do not change).
  - the brake foot of a pivot is let land before the gait begins anew (on one footing in four it was still in the air
    when the body had already turned: it was carried on as a first step and she pivoted on her inside foot); a gait
    begun anew is blended like a change of state (`regait_`: every channel that rides the cycle leapt at a stroke:
    a hand's pace changed by 0.17 m in a step; now 0.08); a turn out of a stand takes a quarter of a second (her
    arm and the staff were whipped round); the start's lean and drop are the drive's own (not scaled by the moving
    spring) and answer from the first step.
- [x] tests: `figure_start_stop_turn`'s rotation check REWRITTEN (the only existing check changed in round 3, and
  why: it sampled the pelvis yaw on the 7th step and expected it between 0.6 and 2.6 rad, and > 2.6 at the end: a
  spring through the back. The pivot is now an S over about twenty steps whose sense is her feet's, so the check
  takes the distance her hips have turned from the old facing, whichever way round, on the 12th step (same bounds
  0.6 .. 2.6) and within 0.35 rad of half a turn at the end; the chest's lead is taken as a magnitude). THREE NEW
  tests: `figure_pivot` (16 turns: 8 footings x 2 ways), `figure_stop_settles`, `figure_rest_and_start`. 44 tests,
  503 checks in all.
- [x] 00:40 `make -C native/demo test JOBS=3`: all five configurations passed (44 tests, 503 checks; lint 0 findings;
  A, B, goal replay to their digests under the living body). After it, more looking and measuring (all in
  st_lab_figure.{h,cpp} unless said):
  - at rest the staff stands BESIDE her (pinned a hand's width off the play plane on her right, `staff_z_`; it
    wandered in depth with her turn-out and crossed her face), her hand's place on it is her stance's (near her on
    the back leg, out at arm's length on the front leg: `staff_calm_`), and where it would pass her face her hand
    puts it a hand's breadth ahead of her nose (`staff_push_`, eased). The turn-out is two thirds of a radian.
    A second, quicker sway (2.3 s) under the slow one: the stillest second of 15 s at rest moves a part 3.3 cm.
  - legs in the air are posed in the lane's plane (`yaw_legs`), not the plane her hips happen to face (a jump out
    of the turned-out stance or out of a turn leapt 0.43 m at the take-off and showed short legs); the hips' sink
    toward a planted foot was counted twice at a take-off (`launch_hip_`): record B step 3283, 16 parts popped.
  - the carried pole swinging over the top: her hand lifts it to her chest while it stands upright (its butt went
    5 cm into the ground under her dipped hips); the pole comes out of the floor briskly (0.09 m a step; back
    down through her hand at leisure).
  - a staff taken out of another grip is brought to its place at a hand's pace (0.07 m a step) and her hand never
    passes through her own shoulder (it did, coming down out of a strike: the arm folded shut and the elbow
    flipped, 0.48 m of her upper arm in a step: record B step 4018).
  - out of a stop she PANTS while she leans on the staff (quick, deep breath whatever is left of her exertion).
  - the pivot's lean is 0.44 rad (0.50 looked like a fall on one footing).
- [x] 01:01 - 01:04 the state before the last two small changes (superseded by the 01:11 entry further down; kept
  because it says what was checked and how):
  - `make -C native/demo test JOBS=3`: all five configurations passed (gcc17 gcc20 clang17 clang20 asan; feel lab 44
    tests, 503 checks, 0 failures in each; lint 0 findings over 11 files; A 687493cdf1204f21, B e8476e68a6db4556,
    goal 34c1bfed92fb8254 replay under the living body in every configuration; the committed records and
    play-throughs compare byte for byte as before).
  - `bash native/mock_compile.sh`: all passed.
  - `make -C native/demo motion_sheets`: strips, clips and `previews/feel_lab/motion/measures.txt` rendered at 01:02.
    Checked: the rendered strips are the final binary's frames (`dump-sheets` equals `build/sheets_new.json` /
    `sheets_old.json` byte for byte) and the old and the new sheets have the same step, feet, pose kind and facing on
    all 1006 frames. Every strip of the new body was looked at in full after the last change.
  - `/tmp/mv_r3/` made fresh: exactly `Q1..Q4.png` (the NEW body) and `P1..P4.png` (the body before pass L), the
    same sizes strip for strip (3078 x 3343, 2610 x 2241, 3078 x 4981, 3078 x 4695), pixel chunks only.
- [x] 01:05 - 01:09 two last changes, both small, both looked at: the coat's front flaps are combed over a thigh more
  gently (`thigh.most` 0.022 -> 0.014: a settling foot flicked them 9 cm in a step; cloth pops over the three
  records 19 -> 7); the staff's tap is larger and has a shape (lifted 19 cm, its butt swung in toward her so that
  its top tips forward, set down with a knock and a little dust: `LabFigure::puff` again).
- [x] 01:11 FINAL STATE OF ROUND 3 (after the last change to the code, the tap):
  - `make -C native/demo test JOBS=3` (01:09): all five configurations passed (gcc17 gcc20 clang17 clang20 asan;
    feel lab 44 tests, 503 checks, 0 failures in each; lint 0 findings over 11 files; A 687493cdf1204f21,
    B e8476e68a6db4556, goal 34c1bfed92fb8254 replay under the living body in every configuration; the committed
    play-throughs and records compare byte for byte as before).
  - `bash native/mock_compile.sh` (01:10): all passed.
  - `make -C native/demo motion_sheets` (01:10): strips, clips and `previews/feel_lab/motion/measures.txt`.
    Checked again: the rendered strips are the final binary's frames (`dump-sheets` equals `build/sheets_new.json`
    / `sheets_old.json` byte for byte); old and new sheets have the same step, feet, pose kind and facing on all
    1006 frames; strips 1 - 3 of the new body are byte-identical to the ones looked at in full before the tap
    change, strip 4 differs only inside its idle rows, which were looked at again.
  - `/tmp/mv_r3/` made fresh (01:11): exactly `Q1..Q4.png` (the NEW body) and `P1..P4.png` (the body before
    pass L), the same sizes strip for strip (3078 x 3343, 2610 x 2241, 3078 x 4981, 3078 x 4695), pixel chunks only.
  ROUND 3 IS HANDED OVER. Nothing is running. If the jury still does not give 8: start from "Round 3: not verified /
  known weak" below and from their words.

### Round 3: what changed (files)
- `Sunturn/Source/Sunturn/Shell/Demo/st_lab_figure.{h,cpp}`: everything above (the unwrapped yaw and the plant and
  pivot, the pole's swing over the top, the stop that is never held with its catch and recovery steps and its dust,
  the winded lean and the pant, the stance turned toward the camera with the staff beside her, the nose, the idle's
  first phrase, the start that drives from its first step, the fixes the pop measure found). Still portable
  C++17/20, no Unreal include, no macro; still 40 parts, every id one shape, no new tint. The header's opening
  comment describes the new behaviour. New in the interface: `FigureFrame::run`, `FigurePuff`, `LabFigure::puff`,
  `figure_part_nose` (was `figure_part_neck`, the same id 3 and the same shape).
- `Sunturn/Source/Sunturn/Shell/Demo/st_feel_lab.cpp`: `FeelLab::step_figure` sets `FigureFrame::run` and puts the
  figure's dust into the J-2 layer's puffs (living body only). Nothing a digest reads.
- `native/demo/test_feel_lab.cpp`: 3 new tests (`figure_pivot`, `figure_stop_settles`, `figure_rest_and_start`): 44
  tests, 503 checks. ONE existing check was rewritten, none loosened: `figure_start_stop_turn`'s "a turn at speed is
  a rotation" (see the entry above: it sampled the 7th step of a spring through the back; it now takes how far her
  hips have turned, whichever way round, on the 12th step, with the same bounds, and half a turn at the end).
- `native/demo/feel_tool.cpp`: `FEEL_SHEET_SHIFT=<steps>` / `FEEL_SHEET_MIRROR=1` (development only: the sheets'
  turn and stop on other footings; unset, the sheets are the sheets), the part's name "nose", and with
  `FEEL_FIGURE_DEBUG` set every single-step pop is listed.
- `native/demo/draw_motion.py`: the far limbs are drawn in shade (TINTS[1] and its edge), for both bodies.
- `previews/feel_lab/motion/`: all strips, clips and `measures.txt` re-rendered (01:10).
- The Unreal shell: NOT TOUCHED in round 3 (`git diff` against the round's first snapshot shows no file outside
  `Shell/Demo/`, the tools, the tests, this report and the previews). What rounds 1 and 2 left unverified until the
  PC round still stands (40 dynamic parts instead of 18, the tint keys "dark" and "scarf", part sizes that change
  every frame), and round 3 adds two things to look at there, neither needing a line of shell code: part id 3 is
  now her nose (a cylinder 4.4 cm across and 7 cm long on the front of her head: the smallest part), and the stop's
  dust arrives through the existing dust glows.

### Round 3: measures (gcc20, `previews/feel_lab/motion/measures.txt`)
- A 687493cdf1204f21, B e8476e68a6db4556, goal 34c1bfed92fb8254: replay OK under the living body (all five
  configurations).
- Largest slide of a planted foot: 0.00000 m over the four strips' inputs and the three records (13.5 k planted
  foot-steps). A skid's feet slide by design and are measured apart: 0.396 m at most (round 2: 0.456).
- 194 aimed steps, largest aim error 0.00000 m. 40 parts every step.
- Single-step pops over 6 cm, body parts over the three records: 68 (A 20, B 44, goal 4; round 2: 93), cloth and
  hair 7 (A 1, B 6, goal 0; round 2: 8). The largest: 0.449 m, her left hand on record B step 258 (the strike's
  3-step wind-up, by rule); outside the strike 0.232 m (a hand on a take-off's first step, record A step 2977).
- The turn at a run (test `figure_pivot`, 16 turns: 8 footings, both ways): the planted foot is her outside foot in
  16 of 16; 8 through the front, 8 through the back; her hips are between a fifth and four fifths of the way round
  for 10 steps at least; coming round her neck is 0.29 m past her hips at least and her hips 0.67 m at most; the
  carried pole is seen at its full 1.8 m throughout and turns 8.2 degrees in a step at most.
- The stop out of a sprint (test `figure_stop_settles`): the body stops in 10 steps; her hips reach their lowest
  (0.73 m) on step 19 and are within 12 mm of it for 5 steps; 2 steps of her feet after the body has stopped.
- 15 s at rest: in its stillest second a body part still moved 0.033 m (round 2: 0.073, when the staff's lean
  moved her hand with every sway; round 1: 0.026).

### Round 3: not verified / known weak (the agent's own eye)
- Nothing Unreal-side (see above).
- The clips were again looked at only as tiles of consecutive frames, never played: rhythm is unjudged.
- The turn: the body itself reverses in 6 steps and the drawn hips take about 20, so for one or two cells of the
  strip she already travels the new way while still turned away (strip 2, cell 18 is a back view: narrow, the
  head all hair). Its deepest lean is about 45 degrees with the trunk low over the outstretched leg: meant as a
  sprinter's push, it may read as nearly falling.
- The stop: everything it shows is drawn after the body has stopped (it stops within 0.13 m). After a sprint she
  leans on the staff for about two thirds of a second: the last ten cells of strip 1 are one posture that changes
  slowly (her pant moves her shoulders 3 - 6 cm: little at 200 px).
- The idle: the acts of its first four seconds each show in a cell or two (look up, shift and step, hand to the
  scarf, tap, look back, lean); between them only sway and breath move, and breath cannot be seen at this size.
  The standstill before the start in strip 2 (cells 57 - 62) is six near-copies.
- The start: the body is at full speed after 12 steps, so the change from standing to the full lean takes three
  cells (62, 63, 64): an anticipation cannot be drawn without costing input time.
- The strike's wind-up is 3 steps by rule (unchanged); the take-off's crouch is 17 cm in 3 steps (unchanged).
- At rest she is turned toward the camera but her feet and the staff are placed for the side view: seen at the
  engine's camera this has not been checked (the sheets are orthographic side views).

## After round 3 (2026-11-29, written by the pass's verifier)

Round 3's jury (three blind viewers; Q was the NEW body) gave the new body 7 / 7 / 7 for "alive" and for "wants to
keep watching" (the old one 3 / 3 / 3 and 2 / 3 / 3): NOT 8. The workflow ended there, after three rounds, without
the gate of 8; whether a fourth round runs is the director's decision. Read next:
- `docs/handoff/reports/feel_lab__L_final.md`: what the body is, the jury's table and what round 3's viewers still
  named (the idle; the arms and the pole at a run; two or three unreadable frames of the turn; the stop's first
  cells), the checks and the gate (green), every Unreal-side line, what is not verified.
- Two findings of the close that the rounds did not have: a planted foot is drawn turning on the spot with her
  hips (up to 180 degrees in one stance; the slide measure does not see it), and the sheets paint the coat dark
  while the engine's `looks.coat` is pale.
- `docs/handoff/briefs/feel_lab_pc_roundL.md`: the PC round, written for the silent path.

## L2 (pass L2, round 1; 2026-11-29 UTC; written by the round's animator and kept current)

Brief: `docs/handoff/briefs/feel_lab_passL2.md` (the idle's acts, the arms and the pole at a run, the turn, the stop, a
planted foot's direction, a standing about-face). Visual only: no rule, no record and no digest moved.

### L2: what changed (files)
- `Sunturn/Source/Sunturn/Shell/Demo/st_lab_figure.{h,cpp}` (the body: still 40 parts, every id keeps its shape; the
  header's opening comment has a block "Pass L2"):
  - **The idle is a run of acts** (`figure_act_*`; `idle_act()`, `idle_act_age()`, `idle_act_move()`,
    `idle_act_count()`, `rest_steps()`): a hand to the scarf while a gust lifts the scarf's end and the braid; the look
    back along the street (head, then chest; the braid comes over her shoulder; the staff goes to her other side); the
    lean on the staff with both hands, one knee soft, the other foot on its toe crossed behind; the staff across her
    shoulders behind her neck, her back arched (she turns further to the camera for it); the crouch, a forearm on her
    knee, a hand to the stone, and up; the staff turned once in her hand (the wheel); the staff changed to her other
    side with a step. Small acts first (scarf, look back, change of side), then the lean and the wheel, then the
    stretch and the crouch; the order is a fixed function of how many acts she has done and how long she has stood,
    and no act follows itself. The first begins 20 to 54 steps after her stop has settled (the test asks: within 1.2 s
    of her standing still). Each is eased in over 36 to 60 steps and held 96 to 180. **Any input ends an act on that step**: its weights are dropped at once and the pose
    leaves through the same decaying offsets as every other change, so the body answers as from her plain stance.
  - **The run and the sprint**: the pole is in her right hand alone, near its balance point; it see-saws about the hand
    a little after the hand's own swing and jolts with every footfall; the carrying hand pumps at two thirds of the
    free arm's swing, the free arm pumps from the shoulder with a bent elbow; hips and shoulders turn against each
    other; she bobs. At a sprint the pole trails 6 degrees nearer level and swings more (see-saw 16, jolt 7 degrees).
  - **The turn at a run in three beats** (16 footings and ways are tested): the brake (hips keep their profile for the
    first 8 steps over a foot planted out ahead, the trunk back), the pivot (a quarter round in steps 6 - 10, then
    square to the camera until step 20: her front or her back, by the footing; low; both feet down more than 0.6 m
    apart; the pole planted at her right hand's side as her post (pole mode 8, new); both arms outside the trunk), the
    drive (the last quarter in steps 20 - 28 into the low push). Braid and scarf whip round after her.
  - **The about-face at rest is a step round**: head first, then chest, the hips only as far as hips turn over planted
    feet (0.80 rad); the far foot steps round, then the other; the staff is carried round behind her.
  - **The stop's first cells are a brace**: the stride's lean fades (it no longer flips), the trunk goes 3 - 14 cm back
    at no more than 3 cm a step, the hips sink over the planted lead foot, the pole swings forward and through and is
    planted before her. Its end is as round 3 left it.
  - **A planted foot keeps its direction until it lifts**: each foot has a direction of its own (`FigureFoot::yaw`),
    given when it is set down and eased only in the air; the boot is drawn by it and the knee follows it; a leg that
    cannot reach lets its foot go on that step (the planted foot's slide stays 0).
  - The hair draws back to a crescent on the skull's far edge as her head turns toward the camera and is behind the face
    from three quarters round (before, a head coming round through the camera's side was all hair for three cells).
  - Cloth: a gust per chain, a pace limit for the braid through the air, a bound before her trunk while she looks back.
- `native/demo/feel_tool.cpp`: `dump-sheets`: strip 2 gains "a standing about-face" (after the start she walks on 60
  steps and stands 64; a two-step tap of the stick the other way turns her round); strip 4's idle is ten seconds with a cell every 1/5 s (every 24th step: cells
  6 - 300); every frame of the living body carries `"act": [id, age]`. New: `dump-idle [--seconds n]` (a long rest
  alone, in the sheets' format).
- `native/demo/draw_motion.py`: new command `cards` (key postures large, plain and as a black silhouette side by side).
- `native/demo/test_feel_lab.cpp`: 52 tests, 554 checks (see below).
- `previews/feel_lab/motion/`: `new_1..4.png`, `old_1..4.png`, the clips and `measures.txt` are regenerated
  (`make -C native/demo motion_sheets`). **Stale:** `jumps_old_above_new.png` and `pc_reference_L.png` were made by
  pass L's verifier from round 3's body and are not made by the Makefile.

### L2: checks rewritten (the reason stands beside each in the code) and checks added
Rewritten, because the brief changed what is right:
- `figure_start_stop_turn`: the turn was sampled as an even spin; in three beats her hips have come less than 0.35 rad
  round on the 8th step, 1.2 - 1.95 on the 16th, and are within 0.45 of the half turn at the end.
- `figure_continuity`: the braid "hangs and only sways" at rest (0.03 m a step) when she has not looked back in the
  last 150 steps; coming over her shoulder it may move 0.06 m a step.
- `figure_stop_brace`: the planted pole leans more than 12 degrees in the brace (was 20: it swings through, it is not
  thrown out).
- `figure_pivot`: the braking foot is the planted foot furthest out (was: named as her outside foot); the lean is taken
  where she has come more than 2.0 rad round.
- `figure_rest_and_start`: 72 steps of rest before the start (was 300: an act would have begun; the start out of an act
  is `figure_acts_end_on_input`'s).
Added: `figure_acts_run` (the first act within 1.2 s out of a spawn, a walk and a run; holds of 1 to 3 s, eased moves;
never three seconds in one posture, the plain stance included; all seven acts within half a minute; no act follows
itself; the same order whenever asked the same; a rest does not begin as the last one did), `figure_acts_end_on_input`
(every act x the stick, a jump, a strike = 21: the act ends on that step and the body answers on that step as from her
plain stance), `figure_act_postures` (each act by its joints), `figure_foot_keeps_direction` (a play of every verb: no
planted foot turns at all, over more than 6000 planted steps and 60 lifts), `figure_about_face` (both ways: each foot
lifts once, never both; both point the new way within two thirds of a second; the head leads; the hips never leap),
`figure_run_lives` (one hand near the balance point; the hooded end rises and falls more than 0.25 m and 15 degrees at
a run, more and lower at a sprint; both hands pump; hips against shoulders), `figure_pivot_beats` (16 turns: the brake
8 steps at least, square 8 steps at least and low, feet wide 6 steps at least, the post and both arms out, the drive's
lean), `figure_stop_chosen` (the trunk's way back and its pace, the twist, the pole from behind her to before her).

### L2: measures (gcc20, `previews/feel_lab/motion/measures.txt`, final state)
- `make -C native/demo test JOBS=3`: all five configurations pass (gcc17 gcc20 clang17 clang20 asan; lint 11 files,
  0 findings; feel lab 52 tests, 554 checks). `bash native/mock_compile.sh`: all passed.
- The three records replay under the living body to 687493cdf1204f21 (A), e8476e68a6db4556 (B), 34c1bfed92fb8254
  (goal). Largest slide of a planted foot over the four strips and the three records: 0.00000 m.
- Single-step pops over 6 cm: 54 of her body's parts (A 18, B 34, goal 2; round 3: 68 = 20, 44, 4) and 3 of her cloth
  and hair (A 0, B 3, goal 0; round 3: 7 = 1, 6, 0). The largest are round 3's (0.436 m, left hand, B step 258).
- 15 s at rest: in its stillest second a body part still moved 0.071 m (round 3: 0.033; she is never still for a
  second now, which is the point).

### L2: the sheets, the jury's folder and the thirteen moves
`/tmp/mv_l2r1/` holds eight strips, P1 - P4 (the body now) and Q1 - Q4 (the mannequin before pass L): copies of
`new_1..4.png` and `old_1..4.png` (3078 px wide, the same sizes, inputs, scale and ground; a cell every 4th step,
the index printed is step / 4; the idle a cell every 24th step). The moves, the same cells for both figures:

| move | strip | first cell | last cell |
|---|---|---|---|
| walk | 1 | 6 | 54 |
| run | 1 | 55 | 79 |
| sprint | 1 | 80 | 97 |
| stop | 1 | 98 | 118 |
| turn at a run | 2 | 14 | 27 |
| start from standing | 2 | 57 | 72 |
| about-face at rest | 2 | 113 | 130 |
| standing jump | 3 | 3 | 32 |
| running jump | 3 | 39 | 69 |
| landing from a height | 3 | 104 | 128 |
| idle | 4 | 6 | 300 |
| strike | 4 | 333 | 362 |
| pole plant and spring | 4 | 404 | 447 |

(Strip 2's segments are wider than the moves: the turn's is cells 10 - 41 with the run in and a stop after it, the
start's 57 - 84, the about-face's 113 - 134. In the ten seconds of idle: the scarf and the gust from cell 13, the look
back from 59, the lean from 109, the stretch from 166, the crouch from 226, the wheel from 277.)

### L2: key-pose cards (the brief's point 6)
They were made for the animator's eyes and are not kept in the repository. To make them again:
`native/demo/build/gcc20/feel_tool dump-sheets --figure new --data Sunturn/Content/Sunturn/Data > new.json`, then
`/opt/sunturn/venv/bin/python native/demo/draw_motion.py cards --dump new.json --out cards.png --pick <strip>.<segment>:<step>,<step> [--pick ...] [--px 520] [--width 2000]`
(for instance `--pick 2.1:68,76,84,92` for the turn's brake, pivot and drive; `--pick 4.1:120,330,520,760,1000,1150`
for six of the idle's acts). `feel_tool dump-idle --seconds 30` gives a long rest for the later acts.

### L2: not verified / known weak (the animator's own eye)
- Nothing Unreal-side: the shell cannot run here; the acts, the turned-out stance and the pivot's front view have been
  seen only in the sheets' orthographic side view. The clips were looked at as tiles of frames, never played: rhythm
  is unjudged.
- The idle: inside an act's hold (1.2 - 1.5 s) the cells are near-copies; what moves there (her neck in the look back,
  her head in the lean, the staff's tilt in the stretch, her hand to the stone) is small at 200 px. The scarf act
  reads by the cloth alone: the hand that goes to her throat is the far one. The plain stance between acts is a still.
- The sprint: the pole still lies level for about four cells of each stride (strip 1, cells 90 - 93).
- The turn: only the front-view footing is in the strip; in the back-view one the planted pole leans toward her. Cell
  19 (the quarter turn) is a passing pose with the pole across her leg.
- The stop: for one cell (100) the pole passes close behind her head; its last ten cells are one posture that changes
  slowly (kept, as the brief asks).
- The about-face: for two cells the staff is drawn behind her while her hand is before her; the braid hangs down her
  front as she comes round.
- The walk, the jumps, the landing, the strike and the plant were not reworked in this pass.
