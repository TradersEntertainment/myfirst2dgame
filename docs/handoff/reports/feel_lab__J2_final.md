# Feel lab pass J-2: the first gap, no statue, light them all (final report)

2026-11-28, the J-2 agent. Brief: `docs/handoff/briefs/feel_lab_passJ.md` (J3b, J4, J5). Working copy `/home/user/wt/feel-j`.
PC brief: `docs/handoff/briefs/feel_lab_pc_roundJ2.md`. Pictures: `previews/feel_lab/motion_before_after.png`,
`previews/feel_lab/goal.png` (both looked at).

**Sahip için (Türkçe):**
1. İlk boşluk artık 1.9 m (koşarak zıplamanın %80'i: rahat geçilir); 2.3 m'lik ikinci boşluk "uzanma" olarak kaldı.
2. Manken artık heykel gibi pozdan poza atlamıyor: pozlar 6 adımda geçiyor, zıplarken basılıyor/uzuyor, inişte çöküyor,
   dönerken kafa önden dönüyor, toz kalkıyor.
3. 2. bölgede bir hedef var: "Lambalar 2 / 6": altı lambanın hepsini yakınca gökyüzü akşama döner, iki çan kendiliğinden
   çalar, süre ve en iyi süre görünür; E baştan başlatır. Bilgisayarda henüz denenmedi.

## 1. What a player now sees and does in the first two minutes
(The friends' build starts in zone 2, 0.7 m before post 1: `Hisset.bat` without `A`.)
- **0 s.** Under the title, one line: `Lambalar 2 / 6 · Lamps 2 / 6`. Two lanterns burn (post 1 at 18:30, post 4 at 07:10);
  post 1's port glints on her first input. Nothing else asks anything of her.
- **First strike (J / pad X).** The capped pole takes post 1's flame; the line gains the clock: `... · 0:00`. Running east
  she meets post 2, post 3 (unlit): each sweep gives them the flame (`3 / 6`, `4 / 6`). The bollards on the way are
  iron to plant on; the bell rings if she hits it.
- **Post 6** takes the evening flame too (`5 / 6`). **Post 5** refuses it (the dry "no" and its double flash): it takes
  only a morning hour. If she stays within 2 m of it for 60 s, one short line appears beside it:
  `05:00-09:00 arası bir ateş ister · It takes a flame lit 05:00-09:00`; it goes when she moves on.
- The solution uses only what the strip has: cap the pole (K), take post 4's 07:10 (a copy), give it to post 5. A first
  run by the script takes **20.2 s** of clock (2428 steps); a first-time player who has to find the cap will need minutes.
- **All six burn:** the sky slides to dusk over 3 s, the bell and the high bell swing and ring once by themselves (two
  contact clicks for now), and the line becomes `Hepsi yandı · 0:20`, under it `En iyi · Best 0:20` and `E: yeniden · E: again`
  (cream on the dark sky). **E** lays the lamps out as at the start, caps the pole, takes her back; the best time stays.
- **The dead end and its way out:** striking post 4 with the evening pole overwrites its morning flame (A2.3); then
  post 5 can never be lit. Its line after 60 s says so (`Bu saatin ateşi kalmadı · E: baştan · ...`), and E starts the
  round again (recorded as `left`). No fail state, no text box, no tutorial.
- Her body: the run, the jumps and the landings are the numbers of J-1, now drawn with weight (section 3).

## 2. J3b: the first gap is a welcome
- **Rule** (ACTION 2.6, beside the reach sentence, dated): a gap a plain running jump is MEANT to clear is at most 80 % of
  that jump's length (1.9 m today); 80-95 % is a reach the mantle or coyote time may save; wider needs the pole.
- **Strip** (`Shell/Demo/st_feel_lab.cpp` `default_strip`, comment block): everything west of x 41.2 moved 3.0 m west
  (start 30.4 -> 27.4, west wall 26.0, camera's west stop 35.5 -> 32.5); **first gap P 35.6 -> F 37.5 = 1.9 m**; F a 1.4 m
  slab (37.5-38.9); **the reach F 38.9 -> R 41.2 = 2.3 m**; R (41.2-42.2) is the old F's east metre, so the 2.2 m drop, the
  head-bump slab and everything east of it, zone 2 included, did not move. 2.3 m is the brief's number; it is 96 % of the
  2.40 m jump (0.8 % over the rule's 95 % edge); the windows below show it still behaves as a reach.
- **Measures by name:** `falls into the first gap (1.9 m)` and `falls into the reach (2.3 m)` (each: after a jump /
  walked in, crossings), in the play-through text, the replay summary and the F1 line (`gap falls 0 + 0`). The reach's
  three counts are not in `lab_digest` (records that never meet it keep their digests).
- **Take-off windows** (`test_feel_lab` `gap_windows`, a full run from 1.5 / 1.3 m back, the jump pressed on each step
  and held): **first gap 36 steps** (30 land on F, 6 saved by the mantle; 6 of the 36 are coyote presses), **the reach
  21 steps** (15 land on R, 6 mantles, 1 coyote). J-1 estimated 11 for the old 2.4 m gap by geometry alone; the
  test asserts first >= 24, 8 <= reach < first, some reach saves, the two fall measures never cross.
- Script A re-authored: sections 0-5, 7, 8 at the new x; section 8 now jumps both gaps (35.55 -> 37.95 on F, 38.86 -> 41.26
  on R). `probe_feel.json` regenerated (`lab.strip.reach` added); `draw_feel.py` and `feel_tool dump-landings` follow.
- **Digests old -> new** (the only change of J-2 that moves one):
  - A: 5174 -> 5564 steps, 130 -> 137 events; end **3331b91321eefe32 -> 687493cdf1204f21** (exact 2ad50e258201528b ->
    a532a6793d8a397f). Marks: sec0 25e7657dcca02de1 -> 142f6fa12bddb7ad, sec1 658036ee492621e1 -> 2c76673f957eecf5,
    sec2 6b66b6d218d6b69f -> 2e4bb325efcf2ff0, sec3 741a8865a76014aa -> 8b0e8eabcac67fea, sec4 462490e6b8e875a1 ->
    0022318ad2531b81, sec5 fdc6addbdfba6e0a -> 32e808bdfb28999f, sec6 b81072a730f6e508 -> 6e93de17bde069b4, sec7
    cb12e6107dad6bc8 -> b5fed50119bba471, sec8 b06e7077ffcd90d8 -> f6d550f0b0481816, sec9 d503fc485b8779e5 ->
    94b7357e0de02867, sec10 8f324ba4e5af95a7 -> a2fb0a3f458543e9, sec11 c2504e78d58a75cf -> 4a2c1f72bde9af6d, sec12
    ad02e6b98cd0350e -> 8aa93ef24ba72fee, sec13 846cee405ec33cc3 -> 7329ef7654401cb3, sec14 167cf1159f47ce01 ->
    7204d1d939c69ab4, sec15 423f29a0e84a9207 -> 76196f762eff9bfc, sec16 5b371c9aee0b7e19 -> e0ea4f6d99b02f6f.
  - B: 4122 steps, 60 + 35 events, unchanged positions (her route is all in zone 2); end **97e4a100e475865a ->
    e8476e68a6db4556** (exact f06f895fce37a9e3 -> 9551a4aa4ddd1a98) because the body digest folds the index of her
    support segment and R's outline renumbers zone 2's floor segment. Marks: b0 cb00bc080ce596a1 -> 18954420f9e03c3d,
    b1 052c0a19ab7cf5c1 -> f379f3fb2ab24a2d, b2 768a29478bc26c56 -> d41decc8dcd1ed22, b3 2b6e59e842efc834 ->
    36462a6aeec6abc8, b4 7cfdfe9bd49e45d3 -> aa189b49c0350fb7, b5 cc3063b29ced111b -> 989b6fb794299ad7, b6
    3621f0d1854069da -> da77e43dd46794d6, b7 494005b105af1d55 -> 3f8aee72bfde4c89, b8 3280266e7b7044d7 ->
    a32f113ff2405803, b9 c0d53c91f2234bb6 -> 169701b81e7411fa, b10 50f471d3bdc609ef -> 17a3e927ba9b8483, b11
    deae18167a928c42 -> ec0a58b832cde236, b12 e4e66cea7be866ac -> 5b1d33a884e21a68, b13 d0764e3fcb3cada0 ->
    44eb682eb3782cfc, b14 61bf7dd12864a1f5 -> 797201a307084aa1, b15 b49f031f8f019af9 -> 1a194ae7f1e4655d, b16
    3383104adb3f1a77 -> 1202261a62eb66d3, b17 67498a26b3b307fe -> b013e96a299700a2, b18 343393b6fd6ad32f -> f32b49d85979130b.
  - feel.json hash unchanged (cd29be44d1a30551).

## 3. J4: no statue (visual only)
All in `Shell/Demo/st_feel_lab.{h,cpp}`: a `LabMotion` state advanced once per step from the body's state and events
(held in a hit-stop like the coat), never read by a rule, an event, a record or a digest.
- **Blends.** Rise / apex / fall stay one blend by vertical speed (ACTION 9.1). Every other pose change (a new pose
  kind or pole mode) cross-fades all eleven channels (nine joints, the hip's lift, the roll's rotation, the short way
  round) from what was shown over **6 steps, linearly** (the same share each step; the first already moves a sixth).
- **The turn is a yaw:** her facing is drawn as a rotation seen from the side (x by cos yaw, forward parts swing in
  depth), a half turn in 14 steps; **the head leads**: its yaw is twice as quick and starts with the turn skid (drawn as
  the head carried 6 cm toward the new side); the coat's anchor follows the yaw.
- **Lean** into her acceleration (0.25 deg per m/s², at most 10 deg, eased): forward on the run-up, back on a stop or skid.
- **Weight without input time:** a squash on the take-off step itself (0.96 tall: 1 + 0.06 stretch - 0.10, decaying
  x0.5 a step), the rise's stretch from vertical speed (up to +6 %), the landing squash by impact (3 % at 4 m/s to 10 %
  at the hard speed, half in on the landing step, full on the next, out x0.75 a step), volume kept (x by 1/sqrt(y)), on
  top of the existing pelvis drop.
- **The pole** turns at most 20 deg and slides at most 0.20 m a step, except while it is aimed (ACTION 9.2: its tip
  meets the struck point on the contact step, and the iron on a plant's latch): that snap is kept, measured apart.
- **Dust** (new `LabGlowKind::Dust`, the lab's glow quads, pale stone): a puff at a take-off, at a landing scaled by
  the impact, at a turn skid and every 4 steps of it; it swells, rises, drifts away from her motion and fades in 0.3 s.
- **The camera's landing nudge** (ACTION 6.3: hard landing 3 cm down, back over 10 steps): phase B already had it
  (st_feedback); phase A, which has no feedback layer, now has the lab's own with the same number.
- A void cut's return resets the coat and the pose where she stands (the world-space coat used to swing across 1.4 m).
- **Largest one-step move of any part relative to her feet** (`feel_tool pose-jumps` over both records, 9684 steps;
  the before-binary built from snapshot cf826ca, J3b without J4):

| | before | after |
|---|---:|---:|
| any part (excluding the aim's first step) | 2.878 m (pole hood, a plant's end) | 0.948 m (pole) |
| on a step where the pose kind changes | 2.772 m | 0.616 m |
| the body (pelvis .. coat) outside a roll's own turn | 1.179 m (near shin, skid -> run) | 0.305 m (forearm, entering a mantle) |
| coat tail | 0.973 m (a void cut's return) | 0.264 m |
| the pole on an aim's first step (kept exact) | 3.030 m | 3.023 m |

  Steps with any part moving > 10 cm: 1441 -> 1722 (the change is now spread over several steps instead of one; the
  remaining large ones are the roll's own fast turn, the mantle's arm swing and the pole's 20 deg/step).
- **Proof that no digest moved:** after J4 (and again after J5) `feel_tool play`, `play-b` and their records are byte-equal
  to the J3b files (`cmp`), in all five configurations (`make -C native/demo test`); `test_feel_lab`
  `takeoff_and_poses` still finds the lab's body bit for bit the bare `st::step_body`'s.
- Picture `previews/feel_lab/motion_before_after.png` (`draw_motion.py`, `feel_tool dump-motion`): a running jump, a
  standing jump, the 1.6 m landing and a turn at a run, before and after. Seen: the take-off no longer pops from run to
  rise, the landing crouch eases up instead of snapping to idle, dust at take-off and landing, the turn passes through
  a side-on figure with the pole swinging round.
- **Shell lines for J4: none** (the dust uses the existing glow quads; the nudge goes through `camera()`).

## 4. J5: light them all
- **The lamps that count:** every lamp that is not `fixed` and not Lokum's candle: on the default strip the six posts.
  Proof that a first-time player can light them all: `PlaythroughB::play_goal` (`feel_tool play-goal`, committed text
  `native/demo/feel_playthrough_goal.txt` and record `Content/Sunturn/Data/feel_playthrough_goal_replay.txt`) uses only
  ground sweeps and one cap tap from the start position: post 1 (copy 18:30), posts 2, 3, 6 (give), cap, post 4 (copy
  07:10), post 5 (give): `round 2487 done 2428 6 6`, then E: `Lambalar 2 / 6`, best 0:20, the pole capped.
- **HUD at each stage:** before the first strike `Lambalar 2 / 6 · Lamps 2 / 6`; running `... · m:ss`; after a finished
  round the best (`En iyi · Best m:ss`) under the line; at the end `Hepsi yandı · m:ss`, `En iyi · Best m:ss`,
  `E: yeniden · E: again` in cream; the 60 s hint beside its lamp (three texts: take a flame first / the hour window /
  the hour is gone: E).
- **Session record:** a new line `round <step> done|left <clock steps> <lit> <total>` (after the last step; a comment
  line names it), parsed in format 3, compared exactly on replay (counts in "events matched"; a wrong one is a
  mismatch). `done` when every lamp burns, `left` when E starts again at a dead end.
- **Digests:** none of A's or B's moved (they never finish a round). `lab_digest` folds the goal's stage and round counts
  only once a round has ended (that state decides later steps: E then lays the lamps out again), so only records with a
  finished or abandoned round see it, like the goal record (end 34c1bfed92fb8254).
- **Test** `test_feel_b` `goal_light_them_all`: the count and the exact HUD text; the clock waits, then starts on the
  strike step; the hint not before 60 s, then with the window text at post 5, and gone when she moves; the dead end
  (post 4 overwritten), its line and E's reset (`left`); the scripted run's end, best, dusk at 19.25 h, E again; the
  record has the round, replays byte for byte, a falsified round fails the replay; the committed goal record is equal.
- **Shell lines (unverified until the PC round)**, `Shell/SunturnProbeDemo.cpp` only:
  - `DrawFeelLab`: `SunturnProbeSky::Evaluate(FeelLab.goal_sky_hour(Hour), ...)` (was `Hour`) and its comment.
  - `BuildFeelLabUi`: a new block of 19 lines under the title: the goal lines at (48, 112 + 34 i), 26 / 18 px, ink, or
    cream at the end; the hint projected with `FeelLab.project` 28 px above its lamp's flame, 16 px, centred.
  - The bells' ring is the lab's swing in `world_view` plus `contact_clicks()` += 2 (the shell's existing click).
- Picture `previews/feel_lab/goal.png` (`draw_goal.py`, `feel_tool dump-goal`, in `make feel_previews`): the line while
  running, the end on the dusk sky, the hint at post 5. Looking at it made one change: the end's lines were dark ink on
  a dark sky; the shell now draws them in cream at the end.

## 5. Verification (Linux)
- `make -C native/demo test`: lint 0 findings; all five configurations green (feel lab 21 tests incl. `gap_windows`;
  phase B 16 tests incl. `goal_light_them_all`; A, B and goal play-throughs and records byte-equal and replaying).
- `bash native/mock_compile.sh`: all passed (after the shell edits).
- The gate: section 7.

## 6. NOT verified
- **Everything in the engine**: the HUD line and the hint's place and size on screen, the dusk slide's look (the probe's
  day table at 19.25 h), the cream colour's contrast, the dust quads' look (emissive quads stand in for dust), the
  yaw's thin side-on frame mid-turn, the bells' swing and the two clicks. The engine replays of A, B and the goal record.
- **How it feels**: whether 6-step blends read as weight or as softness, whether the squash is visible at 21 m,
  whether a friend finds the cap and the morning flame without help within minutes, whether the 60 s hint is too late.
- The friends' build starts in zone 2: zone 1 (and so the new first gap) is seen only with `Hisset.bat A`. A player
  in zone 2 cannot walk back into zone 1 (H's 1.6 m wall). Logged here for the director, not changed.
- `draw_motion.py`'s "before" needs a binary built from snapshot cf826ca; it is a one-off picture, not a make target.

## 7. The gate
`GATE_JOBS=3 bash tools/ci/gate.sh` (working-tree mode, from the working copy, HEAD 1dccdaa with every Source and native
file of this pass committed by the snapshot committer). The gate has no step for `native/demo`; that suite ran on its
own (section 5).

| step | result | seconds | what |
|---|---|---:|---|
| tree | green | 0 | needed files in HEAD |
| snapshot | green | 1 | Source+native == HEAD |
| core | green | 340 | lint + 6 configs |
| mock | green | 16 | shell vs stubs |
| mock-selftest | green | 70 | mutations caught |
| setup | green | 2 | editor setup tests |
| data | green | 1 | schemas + V1..V18 |
| sim-check | green | 4 | st_sim --check-data |
| sim-clips | green | 1 | st_sim --check-clips |
| solve | green | 2 | st_sim --solve-all |
| assets | green | 0 | cozykit validate |
| toolchain | green | 0 | pins vs PC report |
| **total** | **green** | 437 | mode worktree, HEAD 1dccdaa |
