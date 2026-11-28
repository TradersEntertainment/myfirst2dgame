# Feel lab B.1: progress (rulings R2, R3, R5)

Scratch build root: /tmp/claude-0/-home-user-myfirst2dgame/15480a4c-07ce-5a01-8ddb-a63250d70878/scratchpad/b1
(core build: b1/core; demo build: b1/demo)

## Done
- Read the report, ACTION sections, DIRECTOR_NOTES 22. Working copy clean at 158829a.
- feel.json rows added: strike.spring_light_fall 1.6, feedback.spring_landing_factor 0.6 (+ loader tables).
- API stubs: BodyEvent::spring, BodyMotion spring fields, mark_body_spring (no-op), spring_landing_pattern (no-op).
- Tests written and SEEN FAILING (gcc20, 373 tests, 4 failed, all new):
  - test_strike.cpp: spring_R2_ordinary_spring_off_a_0_6_m_bollard_lands_light (FAIL),
    spring_R2_perfect_spring_off_a_0_6_m_bollard_lands_light (FAIL),
    spring_R2_spring_then_a_2_0_m_further_drop_lands_hard (pass: today's rule),
    spring_R2_a_jump_or_fixed_arc_with_no_spring_is_unchanged (pass),
    strike_R3_lit_pole_cap_0_to_3_steps_after_the_strike_gives_then_caps (FAIL),
    strike_R3_cap_pressed_1_step_before_the_strike_caps_at_once_no_give (pass),
    strike_R3_capped_pole_cap_after_the_strike_changes_nothing (pass).
    Removed: strike_R10_strike_then_cap_inside_the_startup_is_a_tap_then_a_copy (contradicts R3).
  - test_feedback.cpp: feedback_R2_spring_landing_thump_at_most_0_6_and_under_the_spring (FAIL).

- R2 implemented (st_body land/mark_body_spring/apex, st_strike marks after the plant's launch, st_feedback
  spring_landing_pattern + spring pulse memory). R3 implemented (st_strike: press_later, cap_after_meeting,
  sweep_in_flight, release on contact/whiff/gather). strike_A8_1 test updated (a chord pressed during a freeze:
  the cap now waits for the bell's meeting). gcc20: 373 tests, 0 failed. Pinned strike/feedback hashes unchanged.

- Docs: ACTION 2.5 sentence (plant seeks from the press, 32 steps); st_feedback.h A8.4 lab-reading note.
- R5 implemented: LabInput stick_x/y (shell passes LabStickX/Y), record format 3 ('stick' lines, counts + 1),
  formats 1/2 still read, input_at returns the stick, lab measures (stick near cone edge; R2 spring landings),
  feel_tool replay prints the confusion count per session; the script's pad presses carry a stick.
  Lab tests written first, seen failing with stubs (15 tests, 15 failures), then pass:
  record_keeps_the_stick, spring_landings_light_and_under_the_spring (test_feel_b.cpp).
- Regenerated (gcc20): feel_playthrough_A.txt byte-equal; A record differs only in its feel line
  (4d6ca1564a585ba7, feel.json gained two rows); B play-through + record (format 3) regenerated.
  gcc20 feel_b_tests 15/133/0, feel_tests 20/318/0.

- Lints: core 82 files 0 findings; Shell/Demo 9 files 0 findings.
- Docs done: PC brief (B.1 digests, format 3, R2/R3 text, F5 rows), feel_lab.md phase B questions aligned.
- Lab: E (back to start) also clears strike_.cap_after_meeting (after the regen; no effect on the script).
- CORE GATE PASSED (exit 0): lint 59/59, 82 files 0 findings; 43 headers; 373 tests 0 failed in gcc17 gcc20
  clang17 clang20 asan libcxx; 'all 6 configurations passed'. DEMO GATE PASSED (exit 0): 'demo: all configurations passed (gcc17 gcc20 clang17 clang20 asan)'.
  Mock compile next.

- MOCK COMPILE PASSED ('mock_compile: all passed', uht_lint 0 errors 11 warnings); SELFTEST 51/51 caught (baseline
  all passed); test_setup.py 70 tests OK; HEAD's phase-A record replays: end digest e06ff4bfe487ebf8 OK, RESULT OK.
- Report section "B.1" written in feel_lab__B_final.md.

## Next
- Nothing left in B.1. (Merge, the whole gate on the pushed commit and the PC round are the director's.)

## Numbers
- Baseline (158829a): 366 core tests. Now 373 (gcc20).
- New B play-through: 4784 steps, 19 marks, end digest cbc7a8223cfa5e66 (exact aed18399310ce889); was f686f6fec081f832.
  Landings light/hard/roll 4/1/1 (was 2/3/1); bollard bounces light (8.40, 9.30 m/s; thump low 0.18 / 0.23).
