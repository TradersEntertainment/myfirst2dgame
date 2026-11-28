# Feel lab pass J — progress

**J-2 DONE: full gate GREEN at HEAD 1dccdaa (12 steps, 437 s); table in feel_lab__J2_final.md section 7.**

## J-2 (second agent, 2026-11-28): J3b, then J4, then J5
### J3b — done (code + regenerated files), tests: gcc20 feel_tests / feel_b_tests green; full demo suite pending
- Strip: everything west of x 41.2 moved 3.0 m west (start 27.4, west wall 26.0, camera_x_lo 32.5); first gap
  P 35.6 -> F 37.5 (1.9 m), F 37.5-38.9 (slab), the reach 38.9 -> R 41.2 (2.3 m), R 41.2-42.2 (= the old F's east
  metre). Everything east of 41.2 and zone 2 unmoved. Strip.reach_x0/x1, LabMeasures reach_falls /
  reach_falls_after_jump / reach_crossings (NOT in lab_digest), probe_feel "lab.strip.reach".
- Take-off windows (test_feel_lab gap_windows): first 36 steps (30 land, 6 mantle, 6 coyote), reach 21 (15 land,
  6 mantle, 1 coyote).
- Digests: A end 3331b91321eefe32 -> 687493cdf1204f21 (exact 2ad50e258201528b -> a532a6793d8a397f), 5174 -> 5564 steps;
  B end 97e4a100e475865a -> e8476e68a6db4556 (exact f06f895fce37a9e3 -> 9551a4aa4ddd1a98): B's positions are
  unchanged, the body digest folds its support segment index and R's outline renumbers zone 2's floor segment.
- ACTION 2.6: the gap rule sentence. draw_feel.py coordinates.
- Before-J3b copies of A/B texts and records in the scratchpad (not needed any more).
- J3b mark digests old -> new (A then B):
  sec0_start 25e7657dcca02de1 -> 142f6fa12bddb7ad
  sec1_run_stop_turn 658036ee492621e1 -> 2c76673f957eecf5
  sec2_jumps 6b66b6d218d6b69f -> 2e4bb325efcf2ff0
  sec3_wall_steps 741a8865a76014aa -> 8b0e8eabcac67fea
  sec4_ledge_mantle 462490e6b8e875a1 -> 0022318ad2531b81
  sec5_gap_fall fdc6addbdfba6e0a -> 32e808bdfb28999f
  sec6_ceiling b81072a730f6e508 -> 6e93de17bde069b4
  sec7_second_pass cb12e6107dad6bc8 -> b5fed50119bba471
  sec8_gap_jump b06e7077ffcd90d8 -> f6d550f0b0481816
  sec9_drop_roll d503fc485b8779e5 -> 94b7357e0de02867
  sec10_mantle_cancel 8f324ba4e5af95a7 -> a2fb0a3f458543e9
  sec11_drop_hard c2504e78d58a75cf -> 4a2c1f72bde9af6d
  sec12_void_cut ad02e6b98cd0350e -> 8aa93ef24ba72fee
  sec13_coyote 846cee405ec33cc3 -> 7329ef7654401cb3
  sec14_buffer 167cf1159f47ce01 -> 7204d1d939c69ab4
  sec15_choices 423f29a0e84a9207 -> 76196f762eff9bfc
  sec16_end 5b371c9aee0b7e19 -> e0ea4f6d99b02f6f
  b0_start cb00bc080ce596a1 -> 18954420f9e03c3d
  b1_copy 052c0a19ab7cf5c1 -> f379f3fb2ab24a2d
  b2_bounce_give 768a29478bc26c56 -> d41decc8dcd1ed22
  b3_take_younger 2b6e59e842efc834 -> 36462a6aeec6abc8
  b4_iron 7cfdfe9bd49e45d3 -> aa189b49c0350fb7
  b5_check_swing cc3063b29ced111b -> 989b6fb794299ad7
  b6_give 3621f0d1854069da -> da77e43dd46794d6
  b7_bell 494005b105af1d55 -> 3f8aee72bfde4c89
  b8_overwrite 3280266e7b7044d7 -> a32f113ff2405803
  b9_perfect_refused c0d53c91f2234bb6 -> 169701b81e7411fa
  b10_put_out 50f471d3bdc609ef -> 17a3e927ba9b8483
  b11_cap deae18167a928c42 -> ec0a58b832cde236
  b12_dry_tock e4e66cea7be866ac -> 5b1d33a884e21a68
  b13_high_bell d0764e3fcb3cada0 -> 44eb682eb3782cfc
  b14_staircase 61bf7dd12864a1f5 -> 797201a307084aa1
  b15_sign b49f031f8f019af9 -> 1a194ae7f1e4655d
  b16_seek 3383104adb3f1a77 -> 1202261a62eb66d3
  b17_whiff 67498a26b3b307fe -> b013e96a299700a2
  b18_end 343393b6fd6ad32f -> f32b49d85979130b
- J3b DONE: make -C native/demo test green in all 5 configs.


### J4 — code done (Shell/Demo/st_feel_lab.*: LabMotion, advance_motion, build_pose crossfade, dust glows,
phase-A camera nudge; feel_tool pose-jumps / dump-motion; native/demo/draw_motion.py). Play-throughs A/B byte-equal
to the J3b baseline (checked with gcc20). Picture previews/feel_lab/motion_before_after.png looked at.
- Pose jumps (A+B records, 9684 steps), before -> after: largest 2.878 -> 0.948 m (pole); at a pose-kind change
  2.772 -> 0.616; body parts (pelvis..coat) outside a roll 1.179 -> 0.305; coat tail 0.973 -> 0.264; pole on an
  aim's first step (ACTION 9.2, kept exact) 3.030 -> 3.023. Before-binary: scratchpad/before (built from snapshot cf826ca).
- No shell file touched for J4 (dust uses the generic glow quads; nudge goes through camera()).
- NEXT: J5 (goal), then full demo test, gate, report, PC brief.

### J5 — code done: LabGoal in st_feel_lab.* (count, clock, end, again, dead end, hint, dusk, bells), "round" record
lines + replay compare, PlaythroughB::play_goal + feel_tool play-goal/dump-goal, committed
native/demo/feel_playthrough_goal.txt + Content/.../feel_playthrough_goal_replay.txt (Makefile compares them),
test_feel_b goal_light_them_all, previews/feel_lab/goal.png (draw_goal.py; in make feel_previews). Shell edits
(SunturnProbeDemo.cpp): sky via goal_sky_hour, HUD goal lines + hint in BuildFeelLabUi. mock_compile green.
A/B play-throughs and records byte-equal after J5 (no digest moved; lab_digest folds the goal only after a round ended).
- NEXT: full `make -C native/demo test`, gate, J2_final report, PC brief roundJ2.
- DONE: demo test green (5 configs, lint 0 after renaming `near` - a banned identifier); mock green;
  docs/handoff/reports/feel_lab__J2_final.md and docs/handoff/briefs/feel_lab_pc_roundJ2.md written; full gate running
  (GATE_TMP=/tmp/feel-j-gate/full2, log /tmp/feel-j-gate/full2.log) at HEAD 1dccdaa. Paste its table into J2_final section 7.


Brief: `docs/handoff/briefs/feel_lab_passJ.md`, J-1 only (J0..J3). Working copy `/home/user/wt/feel-j`.

## J0 (B-025)
- [x] `native/ue_stubs/gen_stubs.py`: `REQUIRES_GUARDED` += `APlayerController::PlayDynamicForceFeedback` (the
  handle overload) and `IInputInterface::SetForceFeedbackChannelValues`; stale header comment fixed.
- [x] `native/ue_stubs/selftest.sh`: `rumble-neither-falls-back` now looks in `*.clang++.fallback.log`;
  `rumble-candidate-b-selected` re-modelled (SelectPath asked about a controller type without the native overload,
  normal clang wide run); reasons written above CASES.
- [x] `SunturnPlayerController.cpp`: comment-only edit (two comments no longer call verified API unverified).
- [ ] `gate.sh --only mock,mock-selftest` green.

## J1/J2 numbers — not started
## J3 — not started

## Update: J0 GREEN (mock green 11 s, mock-selftest green 61 s, 51/51). J1/J2 numbers applied
- feel.json body + presets + about lines, st_feel.h defaults: run 4.8 / walk 1.5 / run-up 0.09 / stop 9 /
  skid 10 above 2.5 / apex 1.10 at 33 / stand 0.90 / tap 0.40 / release_min_steps 4 (6x33/47) / fall 51.2
  (1.6 x derived g_up 32.0) / terminal 15 / air 0.85 / hard 12.7 (free fall 1.575 m) / light recovery 2 /
  standstill assist 3.3; feedback landing 6.03 / 9.05 / 5.28 (x sqrt(51.2/22.5)). Presets: 2 = 0.12 s;
  3 = steps 29, fall 65.62, term 16.98, hard 14.2; 5 = steps 38, fall 39.11, term 13.11, hard 11.05.
- Harness used for measurements: scratchpad h/arcs.cpp (not in the repo).
- NEXT: core tests (`make -C native test JOBS=3`): 31 failing tests to re-derive (test_body, test_feel,
  test_strike, test_feedback), then demo tests, scripts, records, ACTION, picture, gate, docs.

## Update: core tests GREEN (`make -C native test JOBS=3`: 6 configs, 373 tests, 0 failed)
- Re-derived (comments carry the derivation): test_body (renamed number-named tests: run_accel_11_steps,
  stop_9_steps, running_jump_apex_1_10_step_33_length_2_4, standing_jump_apex_0_90, standstill_assist_3_3,
  min_jump_0_40_released_at_step_4, running_tap_min_jump_0_40, strike_at_10_release_at_12_apex_1_10,
  landing_light_from_1_10_recovery_2, light_up_to_1_55_hard_from_1_6), test_feel (blind choices, pinned bits),
  test_strike (sweep 85 % of 4.8, A3.5 rise 0.30, hitch retimed 23 steps, digests), test_feedback (landing
  speeds, trace hashes).
- Extra derived change: strike hitch_vy 1.8 -> 2.8 (keeps the hitch's 0.115 m lift under g_up 32; 1.8 would
  lift 0.048 m). feel.json strike about + st_feel.h comment say so. ACTION 2.5 hitch cell to update.
- NEXT: `make -C native/demo test`, then scripts A/B, records, probe_feel, ACTION, picture.

## Update: scripts A/B re-authored, records regenerated (make feel_playthrough probe_feel)
- A: sec3 a tap mantles the 0.6 m wall (a held standing jump clears it); sec10 a tap mantles S, the cancel
  jump straight up; sec11 a standing jump from S mantles H; sec15 jump held 0.34 s. Reference texts updated.
- B: sec9 jump held 0.3 s; sec13 bell pressed by a 6-step look-ahead (in_air_arc_ahead, new helper);
  sec14 bar pressed while rising (wait_for_apex vy_below 2.0) so it stays ordinary.
- Digests: A end e06ff4bfe487ebf8 (exact 30b76c1a62680d5c) -> 3331b91321eefe32 (exact 2ad50e258201528b),
  6132 -> 5174 steps; B end cbc7a8223cfa5e66 (exact aed18399310ce889) -> 97e4a100e475865a (exact
  f06f895fce37a9e3), 4784 -> 4122 steps; feel hash 4d6ca1564a585ba7 -> cd29be44d1a30551; probe_feel.json
  unchanged. (If feel.json changes again, regenerate both records.)
- Lab labels "run-up 1 (0.09 s)", "length 3 (2.1 m)" etc. in st_feel_lab.cpp + header comment.
- NEXT: `make -C native/demo test` (all configs), then ACTION, picture, gate, docs.

## Update: demo tests GREEN (all 5 configs); ACTION, picture, previews done
- ACTION.md: 2.3 amendment outcomes + dated line, 2.3 table and forgiveness rows, pelvis drop /15, 2.5 hitch
  +2.8 and bounce timings, 2.6 reach (feet <= 1.10 m, never the bar), A1.4 (4 steps, 0.40, 1.10), 6.1 landing
  row, 6.3 hard-landing kick threshold.
- Picture: previews/feel_lab/jump_old_vs_new.png (native/tools/st_jump_arcs.cpp + draw_jump_old_vs_new.py),
  looked at. feel_previews regenerated (draw_feel.py labels; feel_tool landings label 1.10 m).
- Strip comments (st_feel_lab.cpp header) updated; no block moved.
- DIRECTOR_NOTES has no section 32 yet (the dated line cites it as the brief asks).
- NEXT: full gate (GATE_TMP=/tmp/feel-j-gate/full), then J1_final report + PC brief roundJ.

## Update: docs written
- docs/handoff/reports/feel_lab__J1_final.md (section 7 = the gate table, to paste) and
  docs/handoff/briefs/feel_lab_pc_roundJ.md written.
- Full gate run 1 (GATE_TMP=/tmp/feel-j-gate/full): snapshot RED only because files were not yet committed by the
  10-minute committer; the other steps were still running. Re-run the gate after the next snapshot commit.

## DONE (J-1): full gate GREEN at HEAD f86d6a9 (12 steps, 305 s); table pasted in feel_lab__J1_final.md section 7.
J-2 (J4, J5) is for the next agent.
