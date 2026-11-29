# Feel lab pass L: the living body (final report, written by the pass's verifier)

Progress log (three rounds, in the animator's words): `docs/handoff/reports/feel_lab__L_PROGRESS.md`. The director's notes:
`feel_lab__L_DIRECTOR.md`. PC brief: `docs/handoff/briefs/feel_lab_pc_roundL.md`. Gate table: `feel_lab__L_gate_1587f37.txt`.
Date 2026-11-29 (UTC). Start HEAD 3b7e9b7; checked at snapshot 33 (1587f37); later commits add only previews and docs.

**Sahip için:** Hareket düzeneğindeki manken artık kutu kutu çizilmiyor. Yerinde, omurgası eğilen, başı ve göğsü ayrı
dönen, ayakları yere basan bir beden var; saç örgüsü, kırmızı atkısı ve ceketinin etekleri arkasından geliyor, sırığı elinde
taşıyor, dururken nefes alıyor ve ağırlığını değiştiriyor. Oyunun kuralları değişmedi: üç kayıt aynı sonuçla yeniden oynuyor.
**Jüri 8 vermedi.** Üç turda üçer kör izleyici yeni bedene 10 üzerinden 7, 6,7 ve 7 verdi (eski mankene 3); "8 olmadan
geçmez" eşiği aşılmadı. Son turda hâlâ zayıf bulunanlar: dururken neredeyse hiç kıpırdamaması, koşarken kolların ve sırığın
ray üstündeymiş gibi sabit kalması, koşarken dönüşte iki üç karenin karışması, hızlı duruşun ilk anı. Motorda (PC'de) henüz
hiçbir şey denenmedi; ayrıca motorda ceketi açık renk olacak, jürinin gördüğü resimlerde koyuydu. Bakmanız için,
`previews/feel_lab/motion/` klasöründe: `new_1.mp4` … `new_4.mp4` (gerçek hız), `new_1_half.mp4` … `new_4_half.mp4`
(yarı hız) ve `jumps_old_above_new.png` (zıplamalar: her çiftte üstte eski beden, altta yenisi).

## 1. What the living body is
`Sunturn/Source/Sunturn/Shell/Demo/st_lab_figure.{h,cpp}` (new, portable C++17/20, 450 + 3465 lines), drawn by
`FeelLab::step_figure` (`st_feel_lab.cpp`). Presentation only: it reads the body, the strike and the strip's
collision and writes engine shapes; no rule, event, record or digest reads it. The old drawing stays reachable as
`LabFigureStyle::Mannequin` (its code path is untouched); the shell never selects it.

- **Skeleton.** Three-dimensional, seen from the side: pelvis, a spine of two segments (lumbar, thoracic: it
  bends, leans to the side and twists), chest, neck, head with a nose, two-bone arms and legs solved by IK, hands,
  feet. An adult of 1.70 m (thigh 0.46 m, shin 0.45 m, hips 0.98 m above her feet, pole 1.8 m). Her facing is a yaw
  that is never wrapped: the head leads, the chest follows, the pelvis comes last, so a turn is a rotation and not a
  mirror, and the pole stays in her right hand. 28 pose channels; a change of state leaves an offset that decays
  (half-life 0.05 s), so poses do not pop.
- **Parts.** Always the same 40, each id one shape for good: 22 spheres (stretched: the trunk's three masses, head,
  hair, limbs, braid, scarf wrap), 13 boxes (boots, the scarf's end, the coat's back tail and two front flaps),
  5 cylinders (nose, pole, its hood, two sleeves). Two new tints: `dark` (hair, boots), `scarf` (red).
- **Gait.** One cycle for walk, run and sprint, driven by distance travelled: stride, bounce, flight phase, arm
  swing, hip sway, counter-rotation of hips and shoulders, lean and head stabilisation grow with speed. It is held
  to the body's own footstep events. A foot on the ground keeps its plant (heel first, then the ball) until it
  lifts; a walk always has a foot down. A start drives from its first step (low, leaning).
- **Turn at a run.** A plant and pivot: the foot ahead is put out as a brake and is her outside foot, she leans
  into the new way and dips 19 cm, her hips come round over about 20 steps with the free knee leading, and the
  carried pole swings over the top into its new carry.
- **Stop.** A brace that is never held: one foot out ahead with its heel in (dust), hips down, trunk back, the
  pole's butt dug in ahead at arm's length; then a catch step, a recovery step, and she rises a little past
  standing. Out of breath she leans on the staff with both hands, panting.
- **Jump silhouettes.** The air is poses keyed along the arc (take-off, top, ground), never one held pose.
  A push-off costs no input time: the body leaves on the press step, the drawn feet hold the ground a few steps
  while the hips dip (17 cm; 8.5 cm at a run). Standing jump: stretch, gather, a tuck at the top with the pole
  across her in both hands, open, reach. Running jump: off one leg, the free knee drives, a long sail, the back
  leg comes through. The spring off the planted pole is flown feet first and opens over the top. A light landing
  comes up onto the balls of her feet and settles; a hard one folds deep with a hand down.
- **Idle.** At rest she stands turned 0.66 rad toward the camera (hips; the chest less, the head hardly), the
  far foot leading, the staff beside her. Two stances that change by themselves every 3.3 to 5.8 s, with a step.
  Breath: the chest part swells and sinks (about 8.5 % at rest, period 3.7 s; deeper and down to 1.15 s out of
  breath, fading in about 6 s). The first four seconds are one phrase: a look up to the lamp, a shift of weight
  with a step, a hand to the scarf's knot, a tap of the staff, a look back over her shoulder, a lean on the staff.
- **Pole.** Always in her hands: a staff at rest, carried low and trailing at a run, a walking staff at a walk;
  two-hand grips for the sweep (a thrust straight to what it will meet), the plant and the gather; after a flame
  passed, one wheel of the pole led by its own weight, and a settle. Its aimed end is exact (section 4).
- **Chains.** Springs with drag and follow-through: a braid of five links with a red tie, the scarf's free end
  (three links), the coat's back tail (four) and two front flaps (two each). Thrown by a stop or a turn they
  swing out and fall back by their own weight.

## 2. What I ran, and the result
All on the tree of snapshot 33 (Source and native equal to HEAD), 2026-11-29 01:15 to 01:45 UTC.

| check | result |
|---|---|
| `make -C native/demo test JOBS=3` (the working copy's build folder; nothing needed rebuilding) | all five configurations passed (gcc17, gcc20, clang17, clang20, asan): lint 11 files 0 findings; demo 30 tests, replay 7, rumble page 14, feel lab **44 tests 503 checks**, phase B 18; 0 failures in each |
| the same suite built from nothing into a scratch folder (115 compiles, 35 links) | all five configurations passed, same counts |
| `bash native/mock_compile.sh` | all passed (19 shell files, clang and gcc, both text modes); uht_lint 0 errors, 11 warnings, the same eleven as pass K2's gate log |
| the three records | section 3 |
| the gate | section 10: green |
| `previews/feel_lab/motion/measures.txt` | byte-identical to `feel_tool figure-measures` of the fresh build |
| the eight strips `new_1..4.png`, `old_1..4.png` | byte-identical to strips re-rendered from the fresh build's dump |
| the jury's round 3 folder `/tmp/mv_r3` | byte-identical to those strips (Q = new, P = old): the jury saw the final state |
| old and new sheets, 1006 frames | the same step, pose kind, facing and feet in every frame; 40 parts in every new frame, 18 in every old one; no part id changes shape |
| tests that existed before pass L | untouched: `git diff 3b7e9b7` on `test_feel_lab.cpp` has 1497 added lines and none removed or changed. 23 new `figure_*` tests. (Inside the pass, round 3 rewrote one check of round 1's `figure_start_stop_turn`; the progress log says why.) |

One thing the suite does not ask and I measured: **the drawing is not bit-equal across compilers.** The dumps of
gcc17, gcc20 and clang17 are byte-equal; clang20 and asan differ from them in 181 of 241,440 part numbers
(positions by at most 0.1 mm, one scarf link's roll by at most 0.016 degrees). The body's digests are equal
everywhere. So the engine (MSVC) may draw her a hair differently from the sheets; nobody could see it.

## 3. The three records still replay to their digests
How I checked, each independently of the others:
1. The record files have not changed since the pass began (`git diff 3b7e9b7 HEAD` on the three files is empty) and
   end with `end 5564 687493cdf1204f21`, `end 4122 e8476e68a6db4556`, `end 2974 34c1bfed92fb8254`.
2. `feel_tool replay <record>` with each of the five freshly built configurations, 15 runs: A `marks 17 OK,
   events 137/137, end digest 687493cdf1204f21 expected 687493cdf1204f21 OK`; B `marks 19 OK, events 95/95,
   e8476e68a6db4556 OK`; goal `marks 8 OK, events 50/50, 34c1bfed92fb8254 OK`; every one `record written again from
   the replay: identical, byte for byte`, `replay RESULT OK`.
3. `feel_tool figure-measures` (the replay under the living body, as the Makefile greps it): the same three digests
   in all five configurations.
4. A scratch harness of my own (not in the repository) that links the lab and replays the three records twice,
   once per drawing: the same three digests with the living body and with the mannequin.

## 4. The largest slide of a planted foot
**By the pass's own measure: 0.00000 m**, over the four strips' inputs and the three records (the records alone:
13,480 planted foot-steps in 310 stances). Re-derived from the fresh build; and my harness confirms what it
means: the plant point of a foot (the ground point under its flat ankle) never moved while the foot stayed
planted, 0 times. A skid's feet slide by design and are counted apart: 0.396 m at most (record B). Aim: 194 aimed
steps, largest error 0.00000 m.

**What that measure does not see (my own check, from the drawn parts).** A planted foot is drawn turning on the
spot with her hips, about the point under its ankle, so the heel and toe sweep the ground while the foot counts as
planted:
- in the three records a planted foot turns by more than 10 degrees in 79 of the 310 stances and by more than
  90 degrees in 32; the largest is a full 180 degrees in one stance, an about-face out of a stand (in record B her
  right foot stays planted from step 332 to 519 and turns with her through the about-face of steps 403 to 448;
  record A has the same on her left foot at steps 3830 to 3860), the fastest 11.8 degrees in one step;
- the contact point itself (heel or ball) then moves up to 2.5 cm in one step (300 of 13,174 step pairs over 1 cm);
- in the sheets a planted foot's contact point moves from one frame to the next 236 times: 57 are the foot
  rolling between heel and ball (not a slide), 175 are this turning by under 3 mm a frame, and four are the turn
  at a run: strip 2, steps 72 to 80 (cells 18 to 20), up to 4.8 cm a frame, 16 cm in all. That is where two of
  round 3's viewers could not read "which foot is planted".
The jury never saw an about-face out of a stand: no strip shows one (the sheet tool's scripts turn her round only
between the parts they show).

## 5. The jury: scores per round, and the gate of 8
Three fresh blind viewers a round, eight strips each (four per body, letters swapped between rounds), two scores
from 1 to 10 for each body: "alive" and "keeps me watching".

| round | new body: alive | new body: keeps me watching | old body: alive | old body: keeps me watching | lowest score given to the new body |
|---|---|---|---|---|---|
| 1 | 7, 7, 7 (mean 7.0) | 7, 7, 7 (7.0) | 3, 3, 3 (3.0) | 3, 3, 2 (2.7) | 7 |
| 2 | 7, 6, 7 (6.7) | 7, 6, 7 (6.7) | 3, 3, 3 (3.0) | 3, 2, 2 (2.3) | 6 |
| 3 | 7, 7, 7 (7.0) | 7, 7, 7 (7.0) | 3, 3, 3 (3.0) | 2, 3, 3 (2.7) | 7 |

**The gate of 8 was not reached, in any round.** No viewer gave the new body an 8; the highest score was 7.
All nine viewers named the old body as the stiffer one.

What round 3's viewers still named (frame numbers are the strips' cell indices):
1. **The turn at a run** (strip 2, 19 to 22): "the limbs and pole cross into a tangled knot, and for a couple of
   frames you cannot read which way she faces or which foot is planted" (one viewer's weakest, another's second).
   Wanted: one clear frame with the pole planted and the feet readable. Two viewers named the same turn their
   best moment: what is weak is two or three frames inside it.
2. **The stop out of the sprint** (strip 1, 99 to 104): "suddenly pitches backward and twists, with the pole
   swinging upright: a glitch or a stumble" (one viewer's weakest; another's best moment).
3. **The idle** (strip 4, 5 to 120): "about four seconds of almost nothing: tiny shifts but no real breathing,
   weight change or look-around". Named in all three rounds.
4. **Arms and pole at a run** (strip 1, 70 to 95; two viewers, new in round 3): "the hand holding the pole stays
   locked to a horizontal pole while the free arm barely pumps"; wanted the shoulders against the legs and the
   pole bobbing with each stride "instead of gliding level like it is on a rail".
No longer named after their round's fix: the jumps and the strike (round 1), the start from standing (round 2).

The score did not move in three rounds although each round fixed what the round before named. The two items
that are not single moments are the idle (three rounds) and the upper body at speed (round 3); a fourth round
would start there, then the pivot's planted foot (section 4).

## 6. Unreal side: every line changed, all unverified until the PC round
- `Sunturn/Source/Sunturn/Shell/SunturnProbeDemo.cpp`, `FeelTintKey`, two new lines (288 and 289):
  `case stdemo::LabTint::Dark: return TEXT("dark");` and `case stdemo::LabTint::Scarf: return TEXT("scarf");`.
  Nothing else in the shell changed in the whole pass (`git diff 3b7e9b7` outside `Shell/Demo/`).
- Compiled by Unreal but never by MSVC: `Shell/Demo/st_lab_figure.h` and `.cpp` (new), `st_feel_lab.h` (+22, -35:
  the shared types moved to the new header) and `st_feel_lab.cpp` (+117, -15). `Sunturn.Build.cs` has no unity
  build and no PCH for them, and the project's lint (banned names, MSVC rules) has 0 findings.
- `Content/Sunturn/Data/probe_feel.json`: `"looks"` gained `"dark": "#4A423A"` and `"scarf": "#922B2F"`.
- What the shell now does with unchanged code, for the first time: **40 dynamic parts instead of 18**, all casting
  shadows (ids 100 to 139; at the zone-2 start the lab hands over 72 dynamic ids in all, 50 before); parts
  whose **size changes every frame** (the chest breathes, limbs shorten as they turn into the depth); and ten limb
  parts whose **tint switches at runtime** between `body` and `body_far` when a limb passes to the far side
  (`ApplyDynamics` then calls `ApplyTint`; the mannequin's far limbs kept one tint for good).
- The stop's and the staff's dust arrives through the existing dust glows; the nose is the smallest part (a
  cylinder 4.4 cm across).

## 7. For the owner to look at: `previews/feel_lab/motion/`
| file | what |
|---|---|
| `new_1.mp4`, `new_2.mp4`, `new_3.mp4`, `new_4.mp4` | the new body at real time, 60 frames a second (4.2 s, 2.6 s, 4.1 s, 7.3 s): walk into run into sprint and a stop; a turn at a run and a start; the three jumps; idle, strike and pole plant |
| `new_1_half.mp4` … `new_4_half.mp4` | the same at half speed (every frame twice: 8.3 s, 5.3 s, 8.2 s, 14.6 s) |
| `jumps_old_above_new.png` | strip 3 as nine pairs of rows: in every pair the body before pass L above, the living body below, the same moments (3268 x 10448) |
| `both_1.mp4` … `both_4.mp4` | before and after side by side, real time |
| `new_1..4.png`, `old_1..4.png` | the strips the jury saw |
| `pc_reference_L.png` | for the PC round: the four moments as the sheets draw them, and eight exact steps in the engine's own tints |
| `measures.txt` | the pass's measures |

Checked: every clip is 960 x 540 h264 at 60 frames a second with the frame count its strip gives (249, 158, 247,
439; the half-speed copies exactly twice that); frame 100 of `new_3.mp4` is frame 200 of `new_3_half.mp4`. I opened
the first frames of `new_3.mp4` and `new_1_half.mp4` (she stands with the staff, the new body) and looked at the
whole of `jumps_old_above_new.png`, pair by pair. The sheet and `pc_reference_L.png` were made with scratch
scripts from the committed strips and the lab's own frame data; `make -C native/demo motion_sheets` does not
rebuild them.

## 8. The PC brief, and two things made for it
`docs/handoff/briefs/feel_lab_pc_roundL.md`. It follows the director's silent path
(`docs/handoff/briefs/pc_silent_path.md`, binding since round K2; that page and round K2's PC report are on the
main branch, not in this working copy): build, the three replays, the stills, the frame rate and the zip's build
need no key, no window and no sound; stills by hand in `Hisset.bat`, the F1 line, a ten-second recording and the
zip's keyed smoke test stand under "needs the screen". Its head says that the jury gave 7 and not 8, and leaves it
to the director whether the round runs and whom its zip is for.
- **Exact stills without a key.** A replay stands still on each of its marks and writes a picture, but every mark of
  the three records is a standing moment. `docs/handoff/briefs/feel_lab_pc_roundL_stills_replay.txt` is record B
  with five more marks (a run, the apex of a running jump, the pole planted, the spring off it, the landing):
  six lines differ from the committed record (the count and the five marks). `feel_tool replay` passes on it in
  all five configurations (`marks 24 OK`, `events 95/95`, end digest `e8476e68a6db4556`, written again byte for
  byte). It is an attachment of the brief, not game data: the helper copies it into `Data` for one run and deletes
  it. It was written by a scratch harness (the lab's own recorder, with the extra marks); if a rule of the lab
  changes, its digests go stale with record B's, and `feel_tool` has no option yet that would write it again.
- **`previews/feel_lab/motion/pc_reference_L.png`.** Row A: the four moments (standing, at a run, the apex of a
  running jump, the landing) as the motion sheets draw them. Rows B and C: the figure on eight of that replay's
  marks, the very steps the engine will stand still on, in the engine's own tints.
- **A count to read without a key:** the diagnostics report of a start should say 72 props (her 40 parts and
  zone 2's 32); 50 before the pass.

## 9. Not verified
- **Nothing in the engine** (section 6), and nothing of the body through the engine's perspective camera: at rest
  she is turned toward the camera, but feet and staff were placed for the sheets' straight side view.
- **The coat's colour.** The sheets paint the coat dark (the sheet tool's own tint table). The engine takes
  `looks.coat` = `#C9C1B3`, pale, as before the pass. So the jury judged a dark trunk under pale limbs, and the
  engine will show a pale trunk under pale limbs: arms across the body and the coat's panels over the legs will
  read less clearly there (`pc_reference_L.png`, rows B and C, shows it flat). Which of the two is meant is a
  decision for the director; a darker coat would also have to pass round K2's "she reads against the street" ratio.
- **Rhythm.** Nobody has watched the clips play: the animator saw tiles of frames, the jury saw strips, I opened
  frames.
- **The idle and breath at the screen's size**, the standing about-face (section 4), and whether two run cycles
  can be told apart.
- **Round K2's tuned dusk look is not in this tree.** `probe_feel.json` still has K2's first values (key colour
  `[0.8, 0.88, 1]`, cards at 0.8 nits, lane `#3A3B3E`), not the ones the PC helper measured (`[0.6, 0.75, 1.0]`,
  sky-light tint `[0.75, 0.85, 1.0]`, lane `#313D44`, 1.1 nits). The helper's report told the owner they would
  come with this build. They have to be regenerated on Linux before the zip.
- The gate does not run the feel lab's suite; I ran it apart (section 2).

## 10. The gate
`GATE_JOBS=3 GATE_TMP=/tmp/feel-l-gate bash tools/ci/gate.sh`, working-tree mode, run once, exit 0. No step was
red; nothing was fixed.

| step | result | seconds | what |
|---|---|---:|---|
| tree | green | 0 | needed files in HEAD |
| snapshot | green | 1 | Source+native == HEAD |
| core | green | 214 | lint + 6 configs |
| mock | green | 11 | shell vs stubs |
| mock-selftest | green | 60 | mutations caught |
| setup | green | 2 | editor setup tests |
| data | green | 2 | schemas + V1..V18 |
| sim-check | green | 4 | st_sim --check-data |
| sim-clips | green | 0 | st_sim --check-clips |
| solve | green | 2 | st_sim --solve-all |
| assets | green | 0 | cozykit validate |
| toolchain | green | 0 | pins vs PC report |
| **total** | **green** | 296 | mode worktree, HEAD 1587f37 |

## Added by the director after the verifier (2026-11-29)

**The pass is NOT signed.** The owner's gate is a jury mean of 8; the body got 7.0, 6.7 and 7.0 (the old one 3).
It is merged as the lab's default body all the same, because it is far above the mannequin, changes no rule and
no digest, and the engine has to be asked early whether it can draw it (40 parts, two new tints). The work on the
body goes on as pass L2 (the four things the last jury named: the idle, the arms and the pole at a run, the
tangle in the turn, the first cells of the stop), with a jury that also scores each move by itself, so that the
score can show where it is short instead of standing at one number.

Changed in this tree after the verifier's gate (the lab's tests in five configurations and the mock compile ran
green again; the gate ran again on the commit):
- **Round K2's tuned dusk values are in the generator** (`native/demo/feel_tool.cpp`, `st_feel_lab.h`) and
  `probe_feel.json` is regenerated: `key_color` [0.6, 0.75, 1], `sky_light_tint` [0.75, 0.85, 1], the lane's top
  `#313D44` (17 statics), the four cards 1.1 nits. Measured off-screen on the PC (run t8); provisional until an
  on-screen still has been compared.
- **A dark plate behind the words at the top left** when a backdrop is present (`BuildFeelLabUi`, eleven lines,
  unverified until the PC round): at the goal's end "Hepsi yandı" stood on a lit window and could not be read.
- **The coat's colour** stays pale in the engine for this round; the PC round tries one mid blue-grey and reports
  which lets her arms and the coat's panels be told apart while her whole body still stands out from the street.
- The motion sheets are stored as 256-colour PNGs (mean difference under 0.31 of 255); `make motion_sheets`
  writes full-colour ones again.

## Pass L2, round 1 (2026-11-29): merged, still 7, not signed
One animator on the last jury's four faults (`docs/handoff/briefs/feel_lab_passL2.md`; its own log is the
section "L2" of `feel_lab__L_PROGRESS.md`): the idle as a run of acts (a hand to the scarf with a gust, a look
back along the street, leaning on the staff with an ankle crossed, the staff across her shoulders, a crouch, the
staff's wheel, a change of side with a step), the pole in one hand at a run and see-sawing with the stride, the
turn at a run in three beats with the pole planted as her post, the about-face at rest as a step round, the
stop's first cells as a brace, a planted foot that keeps its direction. 40 parts, visual only: the three
records replay to their digests, 52 tests, five configurations, mock compile green; the gate ran on the commit.

**The jury (three fresh blind viewers): alive 7.0, want to go on watching 7.0** (the mannequin 3.0 / 2.0); nobody
under 7; the gate is 8. Each move by itself (mean of three; the mannequin in brackets):

| move | score | move | score |
|---|---|---|---|
| landing from a height | 7.7 (2.7) | turn at a run | 7.0 (3.0) |
| sprint | 7.3 (3.3) | walk | 6.7 (3.3) |
| start from standing | 7.3 (3.3) | standing jump | 6.7 (3.0) |
| pole plant and spring | 7.3 (4.0) | running jump | 6.7 (3.0) |
| run | 7.0 (3.3) | strike | 6.7 (3.0) |
| stop | 7.0 (2.7) | idle | 6.3 (1.0) |
| | | about-face at rest | 5.3 (2.7) |

All three viewers answered "what holds it back" with **"specific moments that look wrong"**, none with "the
drawing is too simple" and none with "nothing exciting happens". So it is the motion itself: awkward passing
poses in the stop, the turn and the about-face; holds inside the idle's acts that are stills; a plain walk.

**The director's reading:** four animator rounds (three of pass L, one of L2) have stood at 7.0, 6.7, 7.0, 7.0.
Each fixed what was named; none moved the score. Hand-building procedural motion from strips has reached its
ceiling here. The second round of L2 did not run (the model's weekly limit); its unfinished edits broke three
tests and are kept only as `docs/handoff/wip/feel_L2_round2_partial.patch`, not merged. The next step for the
body is a different base, not a fifth round of the same (DIRECTOR_NOTES 47).

Also in this commit: the coat `#7F8791` (decided from PC round L's pair of stills). The sheets in
`previews/feel_lab/motion/` are round 1's; `jumps_old_above_new.png` and `pc_reference_L.png` are older (pass L).
