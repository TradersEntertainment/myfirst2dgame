# Feel lab phase B (strike and plant): final report of the phase's lead

Working copy `/home/user/wt/feel-b`, 2026-11-28. Builds in the lead's scratch directory only. No git command that
changes state was run. Nothing runs any more. Hand-overs this builds on: `feel_lab__0A_final.md`; the feedback
engineer's and the lab engineer's reports (quoted in the task); the strike engineer left no report, so section 6 of
this file is the strike's hand-over (finding 15).

**Kısa not (sahibe):** Aşama B kapandı ve tüm kapılar yeşil. Gözden geçirmede 33 bulgu çıktı. İkinci doğrulama
turundan sonra 26'sı düzeltildi, 6'sı tasarımcıya kaldı, 1'i (bulgu 9) aşama C'ye ertelendi; hiçbiri reddedilmedi.
Şeride bir şey eklendi: **yüksek çan**. İlk turda bir açık kalmıştı: sıradan bir basamak dizisi de (çubuk, sonra
tabela kolu) çana yetişiyordu. Artık çanın altındaki 5. ve 6. direkler sade (yalnız basamak ve fener). Sıradan hiçbir
sıçrayış ona yetişmiyor; bunu 33.858 sıçrayışlık bir test kanıtlıyor. Yalnız 5. direğin basamağından yapılan *kusursuz*
sıçrayış ulaşıyor. PC turu brifi hazır: `docs/handoff/briefs/feel_lab_pc_roundB.md`.

**Round 2 (after the independent verifier).** The verifier found one wrong claim (finding 25) and three partial
fixes (0, 9, 30), plus two new notes. All are closed below. Round 2's changes are listed in section 2a, and the gates
in section 3 were re-run after them.

## B.1 (the designer's rulings 2, 3 and 5; DIRECTOR_NOTES 22), 2026-11-28

**Kısa not (sahibe):** B.1 bitti, tüm kapılar yeşil. (2) Sıçrayış artık cezayla bitmiyor: bir babadan sıçrayıp yere
inmek hafif iniş (sarsıntı yaygın inişin en çok %60'ı ve sıçrayışın kendi titreşiminin hep altında); merdiven
çubuğundan sıçrayıp 2,4 m'den düşmek hâlâ sert. (3) Vuruşla birlikte ya da hemen ardından basılan kapak artık sırığın
saatini yemiyor: önce alev verir, sonra kapak kapanır. (5) Kayıt artık her vuruşta çubuğun açısını tutuyor (biçim 3);
`feel_tool replay` her oturum için koninin kenarına yakın basışları sayıyor. Yeni özetler PC brifinde.

Built in this working copy, tests first (each new test was seen failing before the change; the run that showed it is
in `feel_lab__B1_PROGRESS.md`). No git command that changes state was run.

### What changed

- **R2, a bounce never ends in a punishment.**
  - `Core/st_body`: `mark_body_spring(body, perfect, light_fall, extra)` marks the airborne stretch after a plant's
    `launch_body`. The body tracks the highest feet since the spring (a later hitch's rise counts). The landing that
    ends the stretch is **Light** when `apex - landing <= light_fall + extra + 0.01` (A3.4's ±0.01 m apex tolerance).
    Beyond it the ordinary rule applies (hard, or a roll).
  - The new fields are cleared with the stretch. `BodyEvent::spring` (1 ordinary, 2 perfect) marks such a landing,
    as does `BodyMotion::last_landing_spring`. `body_digest` folds the new fields only once a spring has marked a
    stretch, so a body that never sprang hashes as before (phase A stays bit-equal).
  - `Core/st_strike`: the plant calls the mark with `strike.spring_light_fall` (**feel.json, 1.6**) and, for a perfect
    spring, `extra = plant_apex_perfect - plant_apex_ordinary` (0.35).
  - **Reading, for the designer.** Taken literally ("1.6 m from its apex"), the ruling's own test fails: a perfect
    spring off a 0.6 m bollard peaks 1.95 m above the floor. So the perfect's extra height is not counted, and a
    perfect spring is never punished where an ordinary one is not. If the designer prefers the literal reading, the
    alternative is `spring_light_fall` 1.95 with no extra.
  - `Core/st_feedback`: `spring_landing_pattern(t, speed, spring_low, spring_high)` takes the light landing pattern
    and sets each motor's peak to `spring_landing_factor` × min(its own peak, the spring's played peak on that motor)
    (**feel.json `feedback.spring_landing_factor` 0.6**; the loader refuses 1 and more).
  - `FeedbackState` remembers the last spring's played pulse: `spring_low/high`, cleared on each `PlantResolve` and
    set when the plant's pattern sounds. The result is at most 60 % of an ordinary landing at that speed and strictly
    under the spring's own pulse. A light landing has no high piece and no kick.
- **R3, a rolled chord never eats the pole's hour** (`Core/st_strike`).
  - With a LIT pole, a fresh cap press is decided after this step's strike. While a sweep is in flight (from its press
    to its contact or its whiff), the press sets `StrikeState::cap_after_meeting`, and the hood closes right after the
    meeting on the contact step.
  - It also closes after a whiff or when the sweep turns into a check-swing.
  - Otherwise the press acts at once, as before. A press on the strike's own step counts as after the strike; a press
    on the contact step comes after the meeting.
  - A cap pressed before the strike (a waiting hold, resolved as a tap when the strike starts, or an immediate cap) and
    every capped-pole case are unchanged.
  - The lab's E (back to the start) clears the waiting flag.
  - **Reading:** "cap pressed 1 step before: capped at once, no meeting" is read as no *give*. The capped pole's sweep
    still copies the lamp (A6), and the lamp's hour is unchanged.
- **R5, the record keeps the stick** (`Shell/Demo/st_feel_lab`, `native/demo`).
  - `LabInput::stick_x/stick_y`: the shell passes the raw stick, `FSunturnInput::LabStickX/Y`, in
    `SunturnProbeDemo.cpp` (one line each). The lab latches it with the strike press.
  - **Record format 3** = format 2 + `counts … <stick presses>` + one `stick <step> <x> <y> <angle> <magnitude>` line per
    strike or plant press. The angle comes from `st::det_atan2_deg`, the magnitude from a correctly rounded sqrt. A
    pressed key records 0 0.
  - Formats 1 and 2 are still read. `FeelRecord::input_at` returns the recorded stick, so a replay writes the record
    again byte for byte.
  - The lab measures the presses with the stick deflected (≥ the 0.30 deadzone) within 10° of the plant cone's edge
    (atan 0.7 = 35.0° from straight down), inside and outside the cone. `append_measures` prints them, and so do the
    R2 landing counts.
  - `feel_tool replay` prints the same count per session from the record's own stick lines (or "not recorded" for
    formats 1 and 2).
  - The script's two pad presses carry a stick 20° off down. In `-SunturnDemoReplayKeys` mode the controller reads no
    stick, so a re-written session record has 0 0 there (information only).
- **Also.** ACTION §2.5 gains the sentence "the plant seeks from the press … 32 steps in all". `st_feedback.h` marks
  A8.4's windows on the presentation clock as a lab reading (DIRECTOR_NOTES 22.4).
  `docs/handoff/briefs/feel_lab.md`'s phase B questions now match the PC brief's §7: the open Q1, the new Q5 wording,
  and asking after the keyboard minutes. The PC brief has the new digests, format 3, the R2/R3 text and two F5 rows.

### Tests (named after the rulings)

- `native/tests/test_strike.cpp`:
  - `spring_R2_ordinary_spring_off_a_0_6_m_bollard_lands_light`: the fall is 8.4 m/s; a hitch near the apex lifts her
    higher in the same stretch.
  - `spring_R2_perfect_spring_off_a_0_6_m_bollard_lands_light`: presses 0, 5 and 10 steps before the resolve.
  - `spring_R2_spring_then_a_2_0_m_further_drop_lands_hard`: ordinary and perfect.
  - `spring_R2_a_jump_or_fixed_arc_with_no_spring_is_unchanged`: a walk-off and an unmarked fixed arc, both 1.6 m.
  - `strike_R3_lit_pole_cap_0_to_3_steps_after_the_strike_gives_then_caps`: pole 05:00, lamp 10:00 and older, at
    1.2 m and at 1.5 m.
  - `strike_R3_cap_pressed_1_step_before_the_strike_caps_at_once_no_give`.
  - `strike_R3_capped_pole_cap_after_the_strike_changes_nothing`.
  - Removed: round 2's `strike_R10_strike_then_cap_inside_the_startup_is_a_tap_then_a_copy`, which contradicts R3.
  - Updated: `strike_A8_1_hold_keeps_presses_and_moves_nothing`. A chord pressed during a freeze now caps after the
    bell's meeting.
  - The waiting-cap test `strike_R10_cap_held_then_a_strike_at_a_lit_lamp_is_a_tap_then_a_copy` passes unchanged.
- `native/tests/test_feedback.cpp`: `feedback_R2_spring_landing_thump_at_most_0_6_and_under_the_spring`. It covers
  ordinary and perfect springs, speeds 4.0–9.5 m/s, both motors, the pattern and the mixer output, the pure function,
  an unchanged plain landing, and the loader refusing a factor of 1.
- `native/demo/test_feel_b.cpp`:
  - `record_keeps_the_stick`: the angle measure; a session record in format 3 with bit-exact stick lines; the
    confusion count (3 near the edge: 2 inside, 1 outside); the lab measures; a byte-for-byte replay; a format-2 copy
    that still replays; a bad `stick` line refused.
  - `spring_landings_light_and_under_the_spring`: in the play-through, the two bollard bounces land light and the two
    bar bounces land by the ordinary rule; 0 thumps at or over their spring.
- Pinned hashes are unchanged: strike trace `d3c37c8aefa2cc6a`, digest `ae7d7d0b7438bfab`; feedback traces on
  `6c813e703bc0d458`, reduced `b9f1a9a81b3bc973`, off `dc2c3619f9b00de8`; det trig `a9c5f16b26c55163`.

### Gates (run by me one at a time after the last change, in scratch BUILD dirs; last lines)

- `nice -n 5 make -C native JOBS=2 BUILD=<scratch>/core test` (exit 0):
  - `lint self-test: 59/59 passed`, `lint: 82 files, 0 findings`
  - `[headers] 43 core headers compile on their own`
  - `[gcc17|gcc20|clang17|clang20|asan|libcxx] 373 tests, 0 failed`
  - `all 6 configurations passed: gcc17 gcc20 clang17 clang20 asan libcxx`
- `nice -n 10 make -C native/demo JOBS=2 BUILD=<scratch>/demo test` (exit 0), in each of the 5 configurations:
  - `PASS: 30 tests, 525 checks, 0 failures`
  - `replay PASS: 7 tests, 275 checks, 0 failures`
  - `rumble page: 14 tests, 18800 checks, 0 failed`
  - `feel lab PASS: 20 tests, 318 checks, 0 failures`
  - `feel lab phase B PASS: 15 tests, 133 checks, 0 failures`
  - both play-throughs and records identical to the committed files and replaying byte for byte
  - then `[all] --trace feel (phase B): byte-equal across gcc17 gcc20 clang17 clang20 asan` and
    `demo: all configurations passed (gcc17 gcc20 clang17 clang20 asan)`
- `MOCK_LOGS=<scratch> bash native/mock_compile.sh` (exit 0): `uht_lint: 0 error(s), 11 warning(s)`,
  `mock_compile: all passed`.
- `bash native/mock_compile.sh --selftest` (exit 0): `baseline (unmodified sources): mock_compile: all passed [rc=0]`,
  `selftest: 51 / 51 injected errors caught`.
- `/opt/sunturn/venv/bin/python pipeline/tests/test_setup.py`: `Ran 70 tests in 2.748s` / `OK`.
- **HEAD's phase-A record** (`git show 158829a:…/feel_playthrough_A_replay.txt`), replayed by this build:
  `marks 17 OK, 0 MISMATCH; events 129/129 matched; end digest e06ff4bfe487ebf8 expected e06ff4bfe487ebf8 OK`,
  `record written again from the replay: identical, byte for byte`, `replay RESULT OK`.
  `native/demo/feel_playthrough_A.txt` is byte-equal to HEAD. The regenerated A record differs from HEAD only in its
  information-only `feel` line (`3c57640c1e163439` → `4d6ca1564a585ba7`), because feel.json gained the two rows.
- HEAD's format-2 B record parses and plays to the end under B.1. It does not match, as expected, since R2 changes
  what it recorded: `marks 0 OK, 19 MISMATCH; events 77/97`; the first mismatch is the bollard landing, hard then and
  light now.

### The new phase-B digests

- Play-through B (`native/demo/feel_playthrough_B.txt`, record `feel_playthrough_B_replay.txt`, format 3):
  - 4784 steps, 19 marks, 63 body and 34 strike events, 21 stick presses
  - end digest **`cbc7a8223cfa5e66`** (was `f686f6fec081f832`), exact `aed18399310ce889` (was `48e10e783126c890`)
  - landings light / hard / roll 4 / 1 / 1 (was 2 / 3 / 1); the bollard landings are now light at 8.40 and 9.30 m/s
    with a low thump of 0.18 and 0.23 (was hard at 0.53 and 0.67)
  - hit-stops unchanged: 16 hit-stops, 94 frozen steps, at most 16 in any 120
- Marks:
  - `b0_start e9f6199f00361917`, `b1_copy e97d9ea2bad2be67`, `b2_bounce_give 25283cb1541e9118`
  - `b3_take_younger 39592aa99373f9c8`, `b4_iron fa423c6b1a188daf`, `b5_check_swing b733b37a1f62b6bf`
  - `b6_give c9c1fc45c4c793e3`, `b7_bell 300672e613851ced`, `b8_overwrite 86ce5852bb17ecff`
  - `b9_perfect_refused d86f7623734521f2`, `b10_put_out 85735d033816cfb2`, `b11_cap e2925f97c443f35d`
  - `b12_dry_tock 6a6125ae8398f19a`, `b13_high_bell b1537aa8ea2c966d`, `b14_staircase 2f6e16e03ae82c68`
  - `b15_sign 02f66425c145c44b`, `b16_seek 92b4226a7d4f975a`, `b17_whiff 1cb8f8818577b457`
  - `b18_end befe884550c83cc6`
- Every mark changed, b0 included, because `lab_digest` (phase B part) now also holds R2's body fields and R3's
  waiting flag.

### For the designer (B.1)

1. **R2's limit leaves the ladder-bar bounces hard.** Off a 1.4 m bar the fall is 2.4 m (ordinary) or 2.75 m
   (perfect), above 1.6 m + 0.35. In the play-through, both bar bounces still land hard or roll at 9.5 m/s with low 0.70.
   Is that the intended edge of "never a punishment"? (One row: `strike.spring_light_fall`.)
2. **The perfect's extra 0.35 m is not counted** (the reading above). Accept it, or use 1.95 m flat?
3. **A deferred chord cap acts as a tap even standing at a lamp.** It never starts a put-out hold. This is a reading;
   the ruling did not say.

### Files changed in B.1

- Core:
  - `Core/st_body.h/.cpp`, `Core/st_strike.h/.cpp`, `Core/st_feedback.h/.cpp`, `Core/st_feel.h/.cpp`
  - `Content/Sunturn/Data/feel.json` (two rows)
- Lab: `Shell/Demo/st_feel_lab.h/.cpp`. Shell: `Shell/SunturnProbeDemo.cpp` (two lines).
- Tests: `native/tests/test_strike.cpp`, `test_feedback.cpp`; `native/demo/test_feel_b.cpp`.
- Demo: `native/demo/feel_script_b.cpp`, `feel_tool.cpp`.
- Regenerated: `native/demo/feel_playthrough_B.txt`, `feel_playthrough_B_replay.txt`, `feel_playthrough_A_replay.txt`
  (the `feel` line). `probe_feel.json` is unchanged.
- Docs:
  - `docs/design/ACTION.md` §2.5
  - `docs/handoff/briefs/feel_lab_pc_roundB.md`, `docs/handoff/briefs/feel_lab.md`
  - this section, and `feel_lab__B1_PROGRESS.md`
- Not redrawn: `previews/feel_lab/*.png`. The route did not move (the same steps and positions); only the landing
  class changed.

## 1. The lab as the owner will meet it

- **Starting it.** Plain `Hisset.bat` opens zone 2. Feet are at x 53.3, 0.7 m before post 1. Post 1's lantern burns
  amber (18:30) and its port is in reach. The void's channel is 0.9 m behind him.
- **The first input re-arms the glint.** Post 1's port glints again on the first input, so the invitation is not
  used up while the game loads.
- **The first J is a copy.** The pole slides to the lantern and the world holds 6 steps while the flame moves. The
  polished spot flashes for 2 frames and the pad gives low 0.22, then high 0.25. A stand-in click sounds. The
  camera kicks 1 cm and does not keep scrolling during the freeze. The coat tail also holds. The pole's tip burns
  amber.
- **Zone 2 from west to east:**
  - post 1, lit at 18:30;
  - bollard 1, then post 2 (unlit);
  - bollard 2, then post 3 (unlit), with the pigeon walking east of it;
  - the cold bell;
  - post 4, lit at 07:10 and older than post 1;
  - bollard 3, then post 5. Post 5 is unlit and takes only 05:00 to 09:00. It wears a small steady rose-gold sun
    above its lantern, so the "no" has a visible reason. The "no" is two flashes and two clicks, against one for a
    dry tock;
  - bollard 4;
  - **the high bell** at x 70.0, G+5.25, on a gallows 1.2 m to its east (just past post 6's shaft);
  - post 6 (unlit);
  - two swinging signs.
  - Posts 1 to 4 are full posts (bar, port, crown, bracket). Posts 5 and 6 are plain posts: bar and port only.
- **The high bell is the grin.** From bollard 3 at a run, the bounce lands on post 5's ladder bar. A perfect press
  there gives a 1.35 m spring (feet G+2.75), and from that apex the high bell is in the air arc. No ordinary spring
  off any plantable point on the strip brings it into the arc, including real sweeps and their hitches. Proof: test
  `zone2_layout`, 33,858 springs. Round 1 had wrongly claimed this. With full posts, an ordinary bar → bracket
  staircase on post 5 reached G+3.1 and rang it (finding 25).
- **Rounds 0 and A.** `Hisset.bat A` (`-SunturnFeelPhase=A`) opens the old lab: zone 1, no strike layer, format-1
  records.

## 2. Every finding

| # | Title (short) | Status | Evidence |
|---|---|---|---|
| 0 | Cap then strike overwrites the lamp | fixed (round 2: both orders) | Round 1 fixed cap → strike only. Round 2 found strike → cap 1 or 2 steps later (inside the sweep's 3-step startup) still overwrote a lamp within 1.2 m. Reproduced with new test `strike_R10_strike_then_cap_inside_the_startup_is_a_tap_then_a_copy` (lags 0, 1, 2), which failed on lags 1 and 2 (8 lines) before the fix. Fix: one helper, `resolve_waiting_cap_as_tap`, runs when a strike starts AND on every sweep step that may make the contact (`advance_sweep`). Both tests pass in 6 configurations; the pinned strike hashes are unchanged. |
| 1 | Every bollard bounce lands hard on the floor | needs-designer | Built reading: ACTION's 7.2 m/s threshold for every landing. In the play-through, bounces end at 8.4 to 9.5 m/s (hard, or a roll). The brief tells the helper to note the owner's words on it. A threshold for fixed arcs only would contradict A1's "1.6 m drop is hard" test if it were global, so this is the director's call. |
| 2 | 45° test pins a function no input path calls | fixed (shell); core edit listed | `SunturnPlayerController.cpp` now calls `st::stick_in_down_cone`. Mock compile passes in all 8 modes. `st_world.cpp:750` belongs to the core team (section 7). |
| 3 | No test for "living always wins over a karaltı" | fixed | Added to `strike_A2_2_karalti_in_the_arc_is_chosen_over_the_port`: a cat and a karaltı both in the arc give Living. |
| 4 | Capsule's +0.25 m margin untested | fixed | Added to `strike_A10_3_pigeon_in_the_arc_plus_0_25_gathers_no_contact`: 0.15 m outside gathers, 0.35 m outside latches. |
| 5 | "Three within 60" can't tell the many-rule | fixed | Contacts at 0, 20 and 55 give 4; with the rule off, 6 (cap-held 8). The many-rule mutant now fails `feedback_A8_4_three_contacts_within_60_get_4` (run). |
| 6 | Cap remainder rounding untested | fixed | Bell 0, plant 31, bell 62 gives 0 (not 2). With all freezes even and an even cap, the leftover room is always even (the loop can only stop at an unfrozen window edge). So the even rounding is tested with cap 15, which the loader accepts: 7 becomes 6. The even_down and below-min mutants each fail `feedback_A8_4_rolling_cap_16_per_120` (run). |
| 7 | Brief's mixer test can't hold on the high motor | needs-designer | Built for the low (weight) motor. The test is renamed `..._under_the_socket_release_on_the_low_motor` with a comment. A perfect plant's high motor (0.40) exceeds the release (0.30) already at link 0. |
| 8 | Plant seeks from the press: 32 steps | needs-designer | No code change; the reading satisfies A3.5 (tested). ACTION §2.5 should say: "the capsule looks from the press; startup 2 is the pose only; the plant ends after 32 steps with nothing". |
| 9 | Hitch memory resets on every grounded step | **deferred to phase C (st_breath)**, not fixed | Behaviour unchanged: a landing then a re-jump inside A7.4's 24 steps allows a second hitch off the same fixture. Phase B has no breath that outlives a landing, so the reset is correct for this phase. The TODO on `strike_end_breath` (`st_strike.h`) names the owner (st_breath) and the test to write: a landing, a re-jump within 24 steps and the same fixture give no second hitch. Round 1 wrongly labelled this "fixed". |
| 10 | libm atan2/cos/sin on rule paths and record bits | fixed | New `st::det_atan2_deg` and `st::det_dir_from_deg` use only + − × ÷ and floor, through range reduction and series. Errors are below 2e-5° and 1e-6. `st_strike.cpp` calls no libm trig any more (grep). Test `strike_det_trig_accuracy_and_bits_pinned` pins the bits. It passes in 6 configurations. The exact-10° margin test is rebuilt from angles every implementation gives exactly (0° and 45°, centre 27.5°); the old one rode on libm's last bit. |
| 11 | Digests leave out state | fixed | New `st::feedback_digest` (every field) is folded into `lab_exact_digest`. New `st::feedback_hitstop_digest` (integer contact ages and the frozen bits of the cap window) is in `lab_digest`. `pigeon_wait`, `pigeon_dir` and `hands_carry` are hashed in both. `frozen_now` was dropped. Test `feedback_digest_sees_the_state_that_decides_the_next_freeze`. |
| 12 | A8.5 not proven end to end | fixed | `feedback_A8_5_body_strike_and_flames_identical_on_reduced_off` runs body, strike and feedback, with the input indexed by world step. On, Reduced and Off give byte-equal strike traces, event lists with body steps, and strike⊕body digests. On freezes more steps than Reduced, which freezes more than 0. |
| 13 | Strike determinism pins no hash | fixed | The trace hash `0xd3c37c8aefa2cc6a` and the digest `0xae7d7d0b7438bfab` are pinned; they pass in 6 configurations. `native/demo/Makefile` now compares `feel_b_trace_1.txt` across all 5 demo configurations ("[all] … byte-equal"). |
| 14 | PC brief never asks for /fp:, /arch: | fixed | Brief §2: copy the `/fp:` and `/arch:` switches from `st_strike.cpp`'s UBT response file into the report. |
| 15 | st_strike has no hand-over | fixed | Section 6 of this report. |
| 16 | Perfect flag can land on the wrong event | fixed | `emit` takes `perfect` and sets it before the push. |
| 17 | Loader accepts unreachable many_count | fixed | Max is `feel_hitstop_many_count_max = 9`, with a `static_assert` against `feedback_contact_memory`. A file with 10 is refused (test). |
| 18 | Duplicated clamp01 / append_int | fixed | Copies deleted; `st::clamp01` and `st::append_int` are used (the INT64_MIN negation is gone with the copy). |
| 19 | Follow camera scrolls through hit-stop | fixed | `step_camera(snap, frozen)` skips the smooth_damps on frozen steps. Test `freeze_holds_camera_and_coat`: a running contact froze at least 4 steps, and the camera moved at most 0.0005 m between frozen steps. |
| 20 | Shiver 0.7 px / kick 1.2 px at 21 m | fixed (brief); question to director | F5 row added: `shiver_amplitude 0.006 → 0.02`, `kick_sweep 0.01 → 0.02`. Director: should A8.3's 6 mm be specified in pixels at the camera in use? |
| 21 | Lab silent on contact | fixed (unverified in engine) | One `ui_select` click per contact pattern and per delayed flash, through `FSunturnProbe::GetFeelSounds`. `ASunturnDirector` plays them through `USunturnAudio::PlayUi`, the verified path. The refusal clicks twice (test `refusal_flashes_twice`, clicks == 2). The brief marks Q3 and Q5 answers as given "without the real sound". |
| 22 | Refusal flashes once like a tock | fixed | `st_feedback` emits one Flash cue per high piece, carrying `delay` (piece start); the lab counts the delay down. Core test (refusal delays 0 and 8; tock one at 0) and lab test (two flash onsets 8 steps apart). The pinned feedback trace hashes changed for this reason only: flash cues now print `:d<delay>`, and the refusal has a second flash. |
| 23 | Post 5's refusal has no visible reason | fixed | A steady `LabGlowKind::Mark` disc in the colour of the hours it takes, on any lamp with a takes-window. Test `marks_and_first_glint`: exactly one mark, on post 5. Also drawn in zone2.png. |
| 24 | Floor thump stronger than the bounce | needs-designer | F5 row added (`landing_low_gain 0.55 → 0.20`). Play-through: landings up to low 0.70 against a perfect plant's 0.38. Question to the director: cap the landing at the end of a fixed arc below the plant that launched it? (Same root as 1.) |
| 25 | No grin moment | fixed (round 2) | **Round 1's claim was wrong.** Its test bounded ordinary arcs by a bar bounce plus one hitch and never looked at the plantable bracket and crown. Round 2 reproduced the verifier's result: with full posts, 2,221 ordinary springs rang the bell and 8,082 brought it into the arc (scratch `r2h/reach.cpp`). Fix: posts 5 and 6 are plain (core `LampPostShape::has_crown / has_bracket`, `st::plain_lamp_post()`); the bell is unchanged. The test is rewritten: `zone2_layout` springs her ordinary off **every** plantable point (18), with 19 exit speeds, 9 air inputs (held, none, turning at 15/30/45 steps) and no sweep or a sweep every step from 10 phases (real hitches). That is 33,858 springs: 0 ring it and 0 bring it into the arc. One ideal hitch added at every step of the no-sweep paths also gives 0. A perfect spring off post 5's bar rings it (counted). Mutant (posts 5 and 6 full again): the test fails with "3080 of 41382 ... first: post_5.crown". Deliberate two-press search off posts 5 and 6's bars (1,618,380 springs, two presses at 2-step resolution up to 70 steps apart, turns at 5-step resolution; scratch `r2h/reach2.cpp`): 18,291 make two real hitches, their best feet reach G+2.33, and none rings the bell. Play-through B: marks, events and every lab digest are unchanged (the script never used those brackets). The record changed only in the point indices after post 5, and the exact digest changed. Not checked: the perfect bar→bar→bar line across posts 4–6 (section 7). |
| 26 | Every session starts in zone 2 with strike on | fixed | `-SunturnFeelPhase=A` and `Hisset.bat A` give zone 1, the layer off and format-1 records. Round 0 and A briefs gained a note. The round-B brief runs B's session separately, after round A's questions. Mock compile passes. |
| 27 | Sweep-for-plant confusion can't be counted | fixed (count); stick angle open | New measure "air sweeps pressed over plantable iron (a possible sweep-for-plant, whatever they met)"; it is 1 in the play-through. The pad stick angle at the press is not recorded: a record field means a format-3 decision, left to the director. |
| 28 | Glint spent at load; void 0.5 m behind | fixed | `start_b` is now 53.3, and the body box is 0.675 m clear of the channel. The first input clears `in_reach` so the glint fires again. Tests in `zone2_layout` and `marks_and_first_glint`. |
| 29 | Question order ambiguous, Q1 teaches | fixed (PC brief); feel_lab.md list for director | Questions now come after the keyboard minutes (or at once if declined). New open Q1 "Neler yapabildiğini kendi sözlerinle anlatır mısın?". Q4 is replaced by "Titreşimler birbirinden ayrılıyor mu? Kaç farklı titreşim fark ettin, her biri sana ne söyledi?" |
| 30 | Helper's still lines not blind | fixed (round 2) | Round 2 found section 1 still listed zone 2's inventory and post 5's mark. There was a second leak too: the replay pictures are named after their marks (`replay_13_b13_high_bell`), and section 3's log example named the first contact. Now section 1 lists files only. Section 3 holds only the build-independent HUD-less day and dusk stills (neutral names), and the blind lines are written from those two alone, before reading on. The replay runs moved to section 4, and their pictures are marked "not blind" (the helper says only whether the named thing is recognisable). What the files do, the strip, the aim and the answer table are in section 9. The helper is told not to open the background documents before the lines. |
| 31 | Coat tail swings through hit-stop | fixed | `step_coat` is skipped on frozen steps. Same test as 19: tip movement 0. |
| 32 | Play-through prints 0.00 high motor | fixed | The line now prints "the motors' highest frame from the contact to the end of the freeze", e.g. bollard 1 "low 0.30 high 0.28". |

**Found while fixing:**
- The lab's "most frozen in any 120" double-counted the current step: it took a 119-step window that already held
  the step, then added it again. It now uses a plain 120-step window. The earlier "13" was overcounted by at most 1.
  The new play-through peaks at exactly 16, the cap.
- My first staircase script used stale resolve counts after the high-bell section was inserted. Caught by reading
  the output; fixed.
- The KURULUM wording broke the no-teaching-text test; reworded.

**Must-not-be-lost list:** checked and kept.
- Target choice, the plant, the hit-stop clock, the mixer and the three-call loop are unchanged in logic.
- `lab_digest` still uses integers only.
- Phase A's play-through is byte-identical, and its record differs only in the `feel` line (end `e06ff4bfe487ebf8`).
- The first press is a copy, bollards stay 1.15 m before the next post, and the HUD still lists bare keys.

## 2a. Round 2: the verifier's new items

| Item | Status | Evidence |
|---|---|---|
| Ordinary bar → bracket staircase reaches the "perfect-only" bell | fixed | Finding 25 above. |
| Cap during a sweep's startup overwrites (finding 0's other half) | fixed | Finding 0 above. |
| Reduced can freeze more than On under dense contacts | fixed | Reproduced first with a new core test, `feedback_A8_5_reduced_never_freezes_more_than_on`. It runs 32 random barrages (8 seeds × gaps of 12/25/40/80 world steps; contacts scheduled in world steps, so a frozen step delivers nothing). Before the fix, Reduced froze more in 3 of 32 (850/852, 764/772, 780/788). Fix ([lab]): Reduced halves the rolling cap too (8 in any 120). Now 0 of 32, and Reduced never exceeds 8 in any 120. Only the pinned Reduced trace hash moved (`14cacebd685bc60b` → `b9f1a9a81b3bc973`); On and Off are unchanged, and the play-throughs (On) are unchanged. The brief and `st_feedback.h` claim only what the test shows. |
| The demo gate's phase-A record check compares with the modified working copy | noted (no code) | True. Once the A record is regenerated, `make -C native/demo test` cannot catch a phase-A regression against HEAD. My own check this round: the phase-A play-through is byte-equal to HEAD (`git diff` empty). The record differs from HEAD in its one `feel` line only, and that line is unchanged since round 1 (feel.json was not touched in round 2). **Director:** before merging, replay HEAD's A record once (the verifier did: `e06ff4bfe487ebf8 OK`). |

## 3. Gates (round 2: each re-run by me after every change above, one at a time, in my own BUILD dirs; last lines)

- `nice -n 5 make -C native JOBS=2 BUILD=<scratch>/r2core test` (exit 0):
  - `lint self-test: 59/59 passed`, `lint: 82 files, 0 findings`
  - `[headers] 43 core headers compile on their own`
  - `[gcc20|gcc17|clang20|clang17|asan|libcxx] 366 tests, 0 failed` (each)
  - `all 6 configurations passed: gcc17 gcc20 clang17 clang20 asan libcxx`
- `nice -n 5 make -C native/demo JOBS=2 BUILD=<scratch>/r2demo test` (exit 0), in each of the 5 configurations:
  - `PASS: 30 tests, 525 checks, 0 failures`
  - `replay PASS: 7 tests, 275 checks, 0 failures`
  - `rumble page: 14 tests, 18800 checks, 0 failed`
  - `feel lab PASS: 20 tests, 318 checks, 0 failures`
  - `feel lab phase B PASS: 13 tests, 110 checks, 0 failures`
  - the play-throughs A and B and both records are identical to the working copy and replay byte for byte;
    `probe_feel.json` is identical
  - then `[all] --trace feel (phase B): byte-equal across gcc17 gcc20 clang17 clang20 asan` and
    `demo: all configurations passed (gcc17 gcc20 clang17 clang20 asan)`
- `MOCK_LOGS=<scratch> bash native/mock_compile.sh` (exit 0): `uht_lint: 0 error(s), 11 warning(s)`,
  `mock_compile: all passed`.
- `bash native/mock_compile.sh --selftest` (exit 0): `baseline (unmodified sources): mock_compile: all passed [rc=0]`,
  `selftest: 51 / 51 injected errors caught`.
- `/opt/sunturn/venv/bin/python pipeline/tests/test_setup.py`: `Ran 70 tests in 2.028s` / `OK`.
- `make -C native BUILD=<scratch>/r2core sim`: `st_sim --check-data: 36 files checked, 0 with errors`.
- Against HEAD: `native/demo/feel_playthrough_A.txt` is byte-equal to HEAD. HEAD's A record, replayed by this build:
  `marks 17 OK, 0 MISMATCH; events 129/129 matched; end digest e06ff4bfe487ebf8 expected e06ff4bfe487ebf8 OK`,
  `replay RESULT OK`.
- Play-through B (`native/demo/feel_playthrough_B.txt`):
  - 4784 steps, 19 marks, 63 body and 34 strike events; end digest `f686f6fec081f832` (unchanged), exact
    `48e10e783126c890` (round 1: `50af34e6dd6da9fe`; posts 5 and 6 now have fewer points)
  - 16 hit-stops, 94 frozen steps, at most 16 in any 120
  - 6 bounces, 2 of them perfect; every verb seen
  - `feel_tool replay`: `marks 19 OK, 0 MISMATCH; events 97/97 matched; end digest f686f6fec081f832 expected
    f686f6fec081f832 OK`, `replay RESULT OK`
  - The PC brief's 19 mark digests and the end digest are unchanged (the lab digest holds no point indices).
- Pinned hashes:
  - feedback trace: on `6c813e703bc0d458`, reduced `b9f1a9a81b3bc973` (round 2; was `14cacebd685bc60b`), off
    `dc2c3619f9b00de8`
  - strike: trace `d3c37c8aefa2cc6a`, digest `ae7d7d0b7438bfab` (unchanged by the finding 0 fix)
  - deterministic trig bits: `a9c5f16b26c55163`
- Drawings looked at (round 2): zone2.png shows posts 5 and 6 plain and the high bell's gallows east of post 6,
  clear of it. route_b.png shows the plain posts and section 13 still rising off post 5's bar to the bell.

## 4. For the designer

1. **Landing after a bounce (findings 1, 24).** Every bounce comes down on the floor at 8.4–9.5 m/s. The result is
   a hard landing (a 12-step recovery or a roll) and the strongest rumble on the strip (low 0.70, against 0.38 for
   a perfect plant). Should a landing that ends a fixed plant arc use light recovery below about 9.0 m/s, and a
   landing rumble capped below the plant that launched it? This is the cheapest "fun" lever left in phase B.
2. **Finding 7.** Amend the brief or ACTION 6.1: "never exceeds the socket release on the low (weight) motor". Or
   raise the release's high motor to 0.50 or more.
3. **Finding 8.** One sentence in ACTION §2.5 (the capsule looks from the press; 32 steps in all).
4. **Finding 20.** Should A8.3's 6 mm (and the kicks) be specified in pixels at the camera in use?
5. **Finding 25.** Is one high bell the right kind of reward, or should a perfect plant open a line of lamps (the
   lamp-port-on-a-tall-bracket variant)? The bar→bar→bar line across posts 4–6 is unmeasured. Round 2 also made
   posts 5 and 6 plain (no crown, no sign arm), a [lab] level-design choice, so that no ordinary staircase reaches the
   bell. Does the designer accept plain posts as a kind of post, or prefer the bell moved instead?
6. **Finding 27.** Record the pad stick's angle at each press (record format 3) to see near-misses of the 35° cone?
7. **Finding 29.** The phase-B question list in `docs/handoff/briefs/feel_lab.md` should match the PC brief: the
   open first question, the new Q4 wording, and asking after the keyboard minutes.

## 5. Edits other teams must make

- **Core team, `Core/st_world.cpp:750`:** `bi.down = is_down(in, Button::Down) || stick_in_down_cone(in.move_x,
  in.move_y);`. Today a 45° stick plants once the strike is wired into the game (finding 2).
- **`st_frame.h`** (from the feedback engineer, unchanged):
  - a per-frame `RumbleView { float low, high; }`;
  - presentation fields: `frozen`, `presentation_step`, the shiver point and offset, the camera offset and roll,
    and the cues (sub-bass, flash with its delay, swell);
  - a camera roll field (also `FSunturnCameraState`).
- **Lab demo, `Shell/Demo/st_rumble_page.*`:** build the page's items from `st::rumble_pattern_defaults()` so there
  is one pattern table.
- **Director:** ACTION §2.5, §6.1 and A8.3 sentences, and feel_lab.md's question list (section 4).
- **Phase C, `st_breath`:** take over `strike_end_breath` and add the 24-step hitch test (TODO in `st_strike.h`;
  finding 9, deferred).
- **Director, before merge:** replay HEAD's phase-A record once (section 2a, the demo gate cannot see it).

## 6. The strike's hand-over (finding 15)

- **API.** As in `st_strike.h`.
- **[lab] numbers with no ACTION figure:**
  - `resolve_under 0.10 m`: the feet may be up to 0.10 m below the iron's top and still resolve, which is more than
    one step's fall;
  - `put_out_height 3.2`;
  - `swing_frequency`, `swing_decay`, `swing_impulse`: the presentation swing of lanterns, bells and signs;
  - `edge_strength 0.7`: a contact at the arc's edge has 0.7 of the strength of one at the centre;
  - bollard half-width 0.10;
  - bracket arm 0.45;
  - 4 soft-glint samples over `glint_lookahead`.
- **Readings.**
  - The plant seeks from the press, 32 steps in all (finding 8).
  - "Ahead of her motion" is read as a vector, not as the sign of vx.
  - A2.3's margin counts only other ports, inclusive at 10°, and only for real overwrites.
  - A waiting cap hold resolves as a tap when a strike starts and on every sweep step that may make the contact
    (finding 0, both orders).
  - `LampPostShape::has_crown / has_bracket` and `plain_lamp_post()` ([lab]): a plain post for level design that keeps
    a perfect-only reward out of the ordinary staircase.
- **Determinism.** Rule angles use `det_atan2_deg` and `det_dir_from_deg` (pinned bits). `strike_digest` covers the
  whole state and every flame.
- **Not verified.** MSVC and a real pad. Hitch chains toward the high bell are now measured (finding 25): real
  sweeps from 10 phases, plus a 1.6 M-spring two-press search off posts 5 and 6. A three-hitch chain is not
  searched; no third sweepable fixture is in reach near the bell's two windows.

## 7. Unverified

- **Everything Unreal-side:**
  - the MSVC build of st_strike, st_feedback, the lab and the shell edits;
  - whether `det_*` gives the same bits under MSVC's switches (asked in the brief);
  - the engine replay within its digests;
  - the stand-in click actually sounding (`ui_select` resolving in the feel lab's asset library);
  - `-SunturnFeelPhase=A` and `Hisset.bat A` on Windows;
  - the mark, glow and flash sizes at 21 m;
  - the camera hold reading as weight;
  - both motors playing the mixer's levels.
- **Feel, open until the PC round:**
  - whether the high bell can be read and wanted from the screen (it hangs at G+5.25, within the 21 m frame by
    calculation, not seen);
  - all the owner's gate questions.
- **Not checked natively:** the perfect bar→bar→bar line across posts 4–6.

## 8a. Files changed in round 2 (lead)

- `Core/st_strike.h/.cpp`: `resolve_waiting_cap_as_tap` (finding 0), `LampPostShape::has_crown / has_bracket` and
  `plain_lamp_post()` (finding 25).
- `Core/st_feedback.h/.cpp`: Reduced halves the rolling cap (with a comment).
- `native/tests/test_strike.cpp`: `strike_R10_strike_then_cap_inside_the_startup_is_a_tap_then_a_copy`.
- `native/tests/test_feedback.cpp`: `feedback_A8_5_reduced_never_freezes_more_than_on`; the pinned Reduced hash.
- `Shell/Demo/st_feel_lab.cpp`: posts 5 and 6 plain; the gallows clearance 0.3 → 0.45 m; the layout comment.
- `native/demo/test_feel_b.cpp`: `zone2_layout`'s plain-post checks and the simulated high-bell test.
- Regenerated: `feel_playthrough_B_replay.txt` (point indices), `native/demo/feel_playthrough_B.txt` (the exact
  digest line), `probe_feel.json`, `previews/feel_lab/{zone2,route_b,strip,route}.png` (zone2 and route_b looked at).
  `feel_playthrough_A_replay.txt` was rewritten byte-identically.
- `docs/handoff/briefs/feel_lab_pc_roundB.md` (restructured for blind stills; sections renumbered 1-9), this report.

## 8. Files changed in round 1 (lead)

- **Core:**
  - `Core/st_strike.h/.cpp`: det trig, the cap-then-strike fix, the perfect flag, the TODO;
  - `Core/st_feedback.h/.cpp`: flash per high piece with delay, the digests, shared helpers;
  - `Core/st_feel.h/.cpp`: the many_count maximum.
- **Core tests:** `native/tests/test_strike.cpp`, `native/tests/test_feedback.cpp`.
- **Lab:** `Shell/Demo/st_feel_lab.h/.cpp`: start 53.3, the high bell and its gallows, the camera and coat hold, the
  delayed flash and clicks, the mark, the glint re-arm, the new measure, the digests, the max-frozen fix.
- **Demo:**
  - `native/demo/feel_script_b.h/.cpp`: new section 13 (marks b13–b18 renamed), the per-freeze motor maximum;
  - `native/demo/test_feel_b.cpp`: three new tests and the layout checks;
  - `native/demo/Makefile`: the cross-configuration trace comparison;
  - `native/demo/draw_feel.py`.
- **Shell:** `SunturnProbe.h`, `SunturnProbeDemo.cpp`, `SunturnDirector.cpp`, `SunturnPlayerController.cpp`,
  `Sunturn/Hisset.bat` (ASCII, CRLF).
- **Data:** `probe_feel.json`, `feel_playthrough_B_replay.txt`, `feel_playthrough_A_replay.txt` (regenerated; one
  line); `native/demo/feel_playthrough_B.txt`.
- **Drawings:** `previews/feel_lab/*.png`.
- **Docs:**
  - `docs/handoff/briefs/feel_lab_pc_roundB.md` (rewritten, with digests);
  - `feel_lab_pc_round0.md` and `feel_lab_pc_roundA.md` (a note each);
  - `docs/KURULUM.md` 13b;
  - `docs/SHELL_PROBE_STATUS.md` §11;
  - this report.
