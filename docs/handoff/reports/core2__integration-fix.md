# Report: core integration round (workflow `sunturn-core-integrate`), 2026-11-27 — the fix engineer's final answer

**Director's verification (after every team of the night had finished):** `nice -n 5 make -C native JOBS=2 test`: lint
self-test 59/59, lint 77 files 0 findings, 40 headers; **293 tests, 0 failed** in each of gcc17, gcc20, clang17,
clang20, asan, libcxx (the count includes the feel lab's body and feel tests). `make -C native/demo test`: all five
configurations passed. `bash native/mock_compile.sh`: all passed (0 errors, 11 warnings); `--selftest`: 27 / 27;
`pipeline/tests/test_setup.py`: 70 tests OK. Not verified by anyone: MSVC on this state (PC round 9).

---

CORE FIX ROUND: review findings, 2026-11-27 (night)

The core is green with my changes: 289 tests, 0 failed, in all six configurations (gcc17, gcc20, clang17, clang20, asan, libcxx). One condition: the gate ran with the feel lab's files (st_body.*, st_feel.*, test_body.cpp, test_feel.cpp, Data/feel.json) as they are in HEAD bd6eec9. In the shared working tree those files are half-edited right now and fail 2 of their own tests (details under "For the feel-lab team"). Nothing is committed (I ran no state-changing git command).

## Per finding

Portability
1. st_body std::pow / std::tan: not mine. Copied verbatim under "For the feel-lab team".
2. Partial snapshot (Linux tests the working tree, the PC builds the commit): FIXED with two new Makefile targets.
   - `make -C native snapshot-check` (0 s): refuses if anything under Sunturn/Source or native is untracked or modified.
   - `make -C native committed`: git archive of HEAD (Core + Data + native) into /tmp, then gcc20 tests and st_sim --solve-all on that tree. I ran it on HEAD bd6eec9: tests and solves pass in 2 min 10 s.
   - It leaves its tree behind: /tmp/sunturn-committed.1Bz6kp. Please delete it by hand. A safety check blocked an `rm` inside the target, so the target never deletes anything.
3. Unity premise: FIXED in documentation. CORE_STATUS §6 item 7 says bUseUnity must stay false. New `make unity` target confirms the core does not build as one blob (9 errors).
4. Strike acts on press for taper acts too: REJECTED. "Taper acts" in R10 keep tap-or-hold on keyboard E and on the Cap. The Strike has no hold meaning with a taper (it never puts out), and ACTION 2.2 says the strike fires on press. The director may rule otherwise.
5. MSVC /fp and /arch never checked: handed to the PC round. The brief §2 asks the helper to copy the switches from an st_*.cpp.obj.rsp; recorded as CORE_STATUS §6 item 8.
6. Lint gaps: FIXED. Three new rules with 9 self-tests (59/59 pass): `adl-std` (unqualified std algorithm / cmath calls), `assign-in-cond` (MSVC C4706), `unsigned-neg` (C4146). 77 files, 0 findings.

Logic
7. After a reload the older flame gives (R2.2): FIXED.
   - Serials now come from a monotonic counter (`World::next_serial_`); restore continues after the largest restored serial.
   - Reviewer's serial.cpp now prints "reloaded: … brazier 7.000".
   - Test: review_R2_2_…
8. A ride started during the kneel freezes Lale: FIXED. The kneel's end returns to Walk only from Kneel. Reviewer's ride.cpp now completes the ride. Test: review_a_ride_started_by_the_kneels_kindle_completes.
9. Cap held beyond 1.2 m pinches the taper: FIXED. With a lit flame in focus out of range, the cap now does nothing. Reviewer's cap.cpp: taper lit, Lokum lit. Test added.
10. NaN / inf from the PlayerBody seam: FIXED.
    - New `GuardedBody` wraps every body: it keeps the last good position, reads a bad velocity as zero, facing as ±1, and logs the first fault once.
    - The PlayerBody interface is unchanged; a good body passes through bit for bit (tested).
    - I re-ran hostile.cpp kinds 0, 1, 4 and 6 (not all 7): no NaN in camera, Lokum or save. Two tests.
11. 16+ kindlings in one step alias: FIXED by the same counter (no dedicated test).
12. Kindle prompt hidden by a hands / Up / companion focus: FIXED (shown beside the other prompt). Test checks "J" and "Q" are both on canvas at a paw mark.
13. R6.2 hour gate on Lale's way only warned: FIXED, now a V11 error.
    - Constant open_if is skipped; portals stay legal.
    - Fixture v11_pass.json: its gated segment is now who: companion. Test updated.
14. Dead World hold-edge buffer: FIXED (members removed; comments now say Game keeps the edges).

Authoring
15. Packed Lokum always the fire focus (ladder lamp soft-locks): FIXED.
    - A packed Lokum yields to a wick the hand flame may meet.
    - Test plays the reviewer's street chapter with the stay-spot workaround removed (native/tests/fixtures/review/).
    - NOT done: V3/V7 treating player-only stand points as "Lokum aboard".
16. P2 cannot be expressed: needs a director decision. Recorded as DATA_FORMATS Appendix B 34; options under "For the designers of the town".
17. V2/V11 too strict and leaky: documented as a known gap in DATA_FORMATS §6.2, to be decided together with P2. No code change.
18. Prompts projected with the previous frame()'s camera: FIXED.
    - update() now projects with World::camera (`GameImpl::ui_cam`).
    - Slice foil / foil_l1 regenerated; the only change is the prompt moving from −1000 to on-canvas. The other 12 frames are byte-identical, and two runs are identical.
    - Test: the same prompt position whether or not frame() is called each tick.
19. st_sim --validate dropped loader warnings: FIXED. It now prints loader + validator + references and counts all three.
20. No check of rigs, clips or loc keys: FIXED.
    - New Core/st_validate_refs.cpp (`check_chapter_references`) reports R1 rigs, R2 clip names, R3 loc keys as warnings.
    - Wired into st_sim --validate and st_validate_data. DATA_FORMATS §6.1 corrected. Test added.
21. Loop-mode t wraps at 24: documented in DATA_FORMATS §1. The day concept goes to the designers.
22. Day and night with persistence across chapters: goes to the designers.
23. goto cannot climb a ladder: FIXED. RailBody::navigate sends Up/Down at the node of a steep next segment and sideways when leaving one (covered by the street test). The timeout message text is unchanged.
24. Appendix A P2 script used `expect has_key`: FIXED to `wait_until has_key timeout 2`, plus a §8 note on press.
25. The shell cannot install the image query: FIXED. New optional `PlatformHooks::has_image`, wired to Ui::set_image_query in Game::init.
26. Id reuse and ChapterLoaded timing on a chapter change: DOCUMENTED in CORE_STATUS §3 (detect by the chapter id or revision jump, rebuild everything; ChapterLoaded is informative). No code change.
27. Pad LB double meaning: DOCUMENTED and TESTED. The shell sends Cap+TurnBack together; the core takes the one that applies. A/D are always move_x.
28. F1 high lamp vs the 2.6 m cap: documented in DATA_FORMATS §5.12; goes to the designers.
29. Shadowed lights over the cap: DOCUMENTED (the cap covers pool lights only) in CORE_ARCHITECTURE §4.8 and CORE_STATUS §4.

## Final checks I ran and read

- **Gate:** in an isolated tree (/tmp/sunturn-core/fixtree: working tree, feel-lab files and Data/feel.json from HEAD), `nice -n 5 make JOBS=2 BUILD=… test`:
  - lint self-test 59/59; 77 files, 0 findings
  - 40 headers compile on their own
  - 289 tests, 0 failed × 6 configurations
- **Same gate on the live working tree:** gcc20 fails test_body + test_feel and gcc17 fails test_feel. Feel-lab files only.
- **st_sim --solve-all:** PASS calibration 4.3 s, sandbox 177.6 s, sandbox_hour 125.8 s.
- **Data checks:**
  - --check-data: 36 files, 0 with errors
  - --check-clips: 0 missing
  - st_validate_data --all: 0 errors, 11 warnings (sandbox 2, sandbox_hour 9)
  - st_sim --validate: calibration 0/0, sandbox 0 errors / 2 warnings, sandbox_hour 0 errors / 9 warnings (7 loader, 1 V14, 1 R1 for the missing sbx_cat rig)
- **Soak:** st_sim_asan `--soak 600 --recover` on sandbox_hour seeds 11 and 12, sandbox seeds 13 and 14, calibration seed 15. About 50 simulated minutes; invariants held every frame, recover PASS, no sanitizer report.
- **Slice:** regenerated twice; byte-identical run to run; foil and foil_l1 committed to Data/slice.
- **Not verified:**
  - MSVC and Unreal.
  - mock_compile.sh (no shell file uses the core facade yet).
  - make schemas (no schema touched).
  - That every new test fails on the old code: I checked this through the reviewers' repros, not by reverting.
  - I did not look at a rendered picture of the foil prompt.

## For the feel-lab team

- **Verbatim finding** (portability, risky, likely): "[feel lab] The body's integrator constants come from std::pow / std::tan, so a feel record replayed on the other compiler can mismatch after a retune" — Sunturn/Source/Sunturn/Core/st_body.cpp, body_detail::derive_stop line 290 (std::pow(r, nf)); derive_body_tuning line 1068 (std::tan).
  - Evidence: glibc powf is not correctly rounded in 2130 bisection calls; in 31375 of 64015 tunings the constants differ between powf implementations. At the shipped defaults they agree, so 'tune' lines (F5 retunes) are the exposure.
  - Fix: an integer power loop instead of std::pow; floor_slope_tan as a constexpr or data field instead of std::tan; assert derive_body_tuning's outputs as bit patterns in the native test.
- **Observed tonight:** the live working tree fails tests/test_body.cpp:144 (`expected r.had(BodyEventKind::TurnSkid)`, body_2_3_turn_bonus_and_skid_pose) and tests/test_feel.cpp:100 (`run_accel_time 0.11 vs 0.14`, feel_presets_1_2_3_blind_choices, with the modified Data/feel.json). With your HEAD files both pass.

## For the designers of the town (smallest format addition for each)

- **P2 / availability:** an interactable key `"gate": "availability"`. Its if may read a clock:here state after the dwell; V2/V11 exempt it; it may set no var except through a latched solution trigger. Or redesign P2 to latch only at `state(cat, supper) && lokum.settled`.
- **V2 leaks:** trace integrator `rate` and in_zone / at / dist / pos_x / pos_y of clock:here actors as local-hour reads, unless they sit under the availability gate above.
- **Day:** a built-in `day`, with `t = day·24 + hour` in loop mode. It advances when the sky is turned forward past `time.day_boundary`, or by a `sleep` action. Turning back never lowers it.
- **Pass order and per-pass resets:**
  - a built-in `side` (0 morning bands 1–3, 1 evening bands 4–7), with trigger conditions `entered(side, 1)`;
  - a `"reset_on": "evening" | "morning"` key on vars and flames.
- **Persistence across chapters:** a `town` id on chapters, plus a save block `town` holding flames {id: hour, serial}, vars marked `"persist": true`, and item places. It is restored into any chapter with the same town id. A director decision on the unit of play is needed first.
- **IX2, a second authored state of one place:** `"initial": {"by_side": {...}}` per prop / flame / var.
- **F1 lamp too high for a hand:** an item key `flame.reach_up` (default 2.6 m) used by the focus rule; mark F1 UNDER REDESIGN until then.

## Still open

- Director: P2, V2 tracing, unit of play, F1.
- PC round 9: MSVC on everything after abdfe0f; the /fp and /arch switches.
- Unrelated to me: native/mock_compile.sh and native/ue_stubs/* are modified in the working tree by another team.

## Files

New:
- /home/user/myfirst2dgame/Sunturn/Source/Sunturn/Core/st_validate_refs.cpp
- /home/user/myfirst2dgame/native/tests/test_review_fixes.cpp
- /home/user/myfirst2dgame/native/tests/fixtures/review/street.json
- /home/user/myfirst2dgame/native/tests/fixtures/review/street_pack.sol
- /home/user/myfirst2dgame/docs/handoff/briefs/core_pc_round9.md (PC brief: pull, check git status is clean, Derle.bat expecting 0 errors / 0 warnings with every diagnostic quoted, the /fp and /arch switches, round 8 run (a) must still be RESULT OK, report with the commit id; no core edits)

Changed core (Sunturn/Source/Sunturn/Core/): st_world.cpp, st_world.h, st_world_hour.cpp, st_world_frame.cpp, st_player.h, st_player.cpp, st_game.cpp, st_platform.h, st_validate.cpp, st_validate.h

Changed native/: Makefile, lint_core.py, sim/st_sim.cpp, tools/st_validate_data.cpp, tests/test_validate.cpp, tests/fixtures/validate/v11_pass.json, INTEGRATION_NOTES.md

Changed data: Sunturn/Content/Sunturn/Data/slice/foil.json, foil_l1.json

Changed docs: docs/CORE_STATUS.md (new §1a, §3, §4, §5, §6 items 7–9, §7, §9, §10, Turkish summary), docs/CORE_ARCHITECTURE.md, docs/DATA_FORMATS.md
