# Feel lab pass J — progress (J-1 agent)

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
