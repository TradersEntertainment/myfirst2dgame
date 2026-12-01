# The Linux safety net after the v1.0 sprint — progress log and report

Working copy `/home/user/wt/stubs` (base commit `75d53b1`), 2026-12-01. The v1.0 sprint (commit `a7e4c95` and the three
after it) was written and built on the owner's PC (UE 5.8.4: the editor target and a Shipping package installed as
`0.1.0+2a77abe.dirty`; the message of `a7e4c95` says the package was built from exactly that state), but the Linux
checks were not run on it. This pass repairs the checks; it changes no tuning and no test. Every build here ran under
`nice -n 10` with at most two jobs; the mock compile's logs and the self-test's work folders went to this session's
scratch folder (`MOCK_LOGS`, `SUNTURN_SELFTEST_WORK`), not to the shared `/tmp/sunturn-stubs` (the lint's header check
still writes its one-line test files to `/tmp/sunturn-stubs/selfcontained`, as it always does).

## Before (measured at `75d53b1`, unmodified)
- `native/mock_compile.sh`: 44 compile runs failed in 10 files (AssetLibrary, Audio, Body, Director, PlayerController,
  ProbeDemo, ProbeFinale, ProbeNpcs, ProbeSeams, UserSettings); the lint: 5 errors, 12 warnings (non-ASCII bytes at
  `SunturnProbe.h:433` and `SunturnProbeDemo.cpp:323`; `Animation/AnimSequence.h` twice and `BoneIndices.h` unknown to the
  facts: three `build-modules` errors). The lint names only the FIRST non-ASCII line of a file: there were 3 such lines
  in `SunturnProbe.h` and 15 in `SunturnProbeDemo.cpp`, all in comments.
- `native/demo` (the lab): did not compile, `st_feel_lab.cpp:4461` (an `int32` used as a `float`, `-Werror`).

## Step 1 — the lab's compile error
- `Shell/Demo/st_feel_lab.cpp:4461`: `0.25f * layer` and `layer * 1.4f` (`layer` is `std::int32_t`) became
  `static_cast<float>(layer)` (the line is now two lines). The value is the one the implicit conversion produced, so
  nothing moves.
- Then `make -C native/demo all` (`-k -j2`) built every binary of the five configurations (gcc17, gcc20, clang17,
  clang20, asan: 9 binaries each) with no further error or warning. `native/lint_core.py` on `Shell/Demo`: 17 files,
  0 findings.

## Step 2 — the mock compile

### What the sprint's shell code used that the stubs did not have
Found by compiling each red file with no error limit (clang and gcc, both text modes). Every entry below went into
`docs/ue_api_facts.json` (and `docs/UE_API_FACTS.md`: new §2g, rows in the §10 tables, new §10i, §11 counts) with its
module and header, marked `[real build 2026-12-01, v1.0 sprint]`, and every evidence line cites commit `a7e4c95` and the
shell line **of that commit** in the grammar `check_evidence.py` checks (108 evidence sites of 77 notes, 0 false).

Epic's C++ API pages could not be read from this machine: `dev.epicgames.com/documentation/en-us/unreal-engine/API/...`
is script-rendered, and the JSON endpoint its script calls (`/community/api/documentation/document.json`) answers every
request with a Cloudflare challenge (HTTP 403). So, as the brief allows, the C++-only members are recorded as the call
form the PC build compiled (README of the stubs, "Rounds 9 and 11" rule: one arity, no default argument, no second
overload), and everything taken from memory is said so in the note. The Python reference pages could still be read and
settle the reflected names (`GameUserSettings`, `WindowMode`, `IntPoint`, `Matrix`, `AnimSequence`,
`AnimSequenceBase`, `AnimationAsset.get_play_length`, `SceneComponent.set_relative_location_and_rotation`).

| family | added (facts entry: members) | label | shell use (commit `a7e4c95`) |
|---|---|---|---|
| core math | `FMath`: `RoundToInt(float) -> int32`, `FInterpTo` / `FInterpConstantTo` (four floats), `VInterpTo(FVector, FVector, float, float)`, `IsNearlyEqual(float, float)`, `Fmod(double, double)` | VERIFIED call form | `SunturnUserSettings.cpp:42`, `SunturnBody.cpp:827, 667, 1087, 513`, `SunturnAudio.cpp:119` |
| | `FMath`: `PI` | KNOWN (type from memory: the float literal of `UE_PI`) | `SunturnProbeSeams.cpp:290`, `SunturnProbeFinale.cpp:321`, `SunturnProbeNpcs.cpp:279` |
| | `FVector`: `FVector()`, `IsNearlyZero()`, `CrossProduct`, `DotProduct`, `XAxisVector`, `double * FVector` | VERIFIED call form | `SunturnBody.cpp:205, 199, 227, 1149, 1158, 235` |
| | `FQuat`: `FindBetweenNormals`, `ToAxisAndAngle(FVector&, float&)`, `FastLerp`, `Inverse` | VERIFIED call form | `SunturnBody.cpp:204, 207, 310, 1095` |
| | `FTransform`: `SetLocation`, `NormalizeRotation` | VERIFIED call form | `SunturnBody.cpp:116, 535` |
| | new `FIntPoint` (`Math/IntPoint.h`): `(int32, int32)`, `X`, `Y`, `!=`; new `FMatrix` (`Math/Matrix.h`): `ToQuat`; new `FRotationMatrix` (`Math/RotationMatrix.h`): `MakeFromZX` — all three through `CoreMinimal.h` | VERIFIED (Python + call form); `FRotationMatrix` class KNOWN | `SunturnDirector.cpp:745-746`, `SunturnBody.cpp:1159` |
| strings, files | `FString`: `operator[](int32) const`, `Left(int32)`; `IFileManager`: `Move(Dest, Src, bool, bool)` | VERIFIED call form | `SunturnProbeNpcs.cpp:178, 182`, `SunturnUserSettings.cpp:65` |
| keys, build | `EKeys`: `N`, `F6`, `B`, `V`; new `BuildMacros` (`Misc/Build.h`): `UE_BUILD_SHIPPING` | VERIFIED call form | `SunturnPlayerController.cpp:542, 543, 545, 549`, `SunturnDirector.cpp:158`, `SunturnProbeDemo.cpp:1518` |
| settings | `UGameUserSettings`: `GetDesktopResolution`, `GetFullscreenMode`, `GetScreenResolution`, `SetFullscreenMode`, `SetScreenResolution`, `ApplyResolutionSettings`; new enum `EWindowMode` (`Fullscreen` 0, `WindowedFullscreen` 1, `Windowed` 2) | VERIFIED (Python names, compiled) | `SunturnDirector.cpp:743-750` |
| scene | `USceneComponent::SetRelativeLocationAndRotation(FVector, const FQuat&)` | VERIFIED (Python name; the FQuat overload as call form) | `SunturnBody.cpp:1160` |
| animation | `UAnimationAsset::GetPlayLength()`; new `UAnimSequenceBase` (`Animation/AnimSequenceBase.h`); new `UAnimSequence` (`Animation/AnimSequence.h`): `GetBoneTransform(FTransform&, FSkeletonPoseBoneIndex, const FAnimExtractContext&, bool) const`; new `FAnimExtractContext` (header from memory: `Animation/AnimationAsset.h`): `(double, bool)`, `bLooping`; new `FSkeletonPoseBoneIndex` (`BoneIndices.h`): `explicit (int32)`; `USkinnedAsset::GetSkeleton() const` (`result_include` `Animation/Skeleton.h`); `USkeleton::GetReferenceSkeleton() const` | VERIFIED (Python classes + call forms) | `SunturnAssetLibrary.cpp:5, 579`, `SunturnBody.cpp:8, 10, 440, 442, 509, 523, 524, 534` |
| facts | `real_builds`: the sprint's record; the `TWeakObjectPtr` and `USkeleton` class notes | — | — |

The uht_lint's three `build-modules` errors went away with the entries for `Animation/AnimSequence.h` and
`BoneIndices.h` (module Engine).

### Where the stubs were extended (the way the existing ones are written)
- `handwritten/_stub/math.h`: the `FMath`, `FVector`, `FQuat`, `FTransform` members above; `FIntPoint`; `FMatrix` and
  `FRotationMatrix` (protected default constructors: no constructor is in the facts); `PI`; a free
  `template <stub_detail::exactly<double> T> FVector operator*(T, const FVector&)`. `RoundToInt`, `FInterpTo`,
  `FInterpConstantTo` and `IsNearlyEqual` take exactly `float` (through `stub_detail::exactly`, like round 9's `Max3`),
  `Fmod` exactly two `float`s or exactly two `double`s.
- `handwritten/_stub/string.h`: `const TCHAR& operator[](int32) const`, `FString Left(int32) const`.
- `handwritten/_stub/base.h`: `UE_BUILD_SHIPPING` (0 unless the command line defines it; no other configuration macro).
- `gen_stubs.py`: `CORE_WRAPPERS` / `CoreMinimal.h` gain `Misc/Build.h`, `Math/IntPoint.h`, `Math/Matrix.h`,
  `Math/RotationMatrix.h`; `HEADERS` gains `Animation/AnimSequenceBase.h`, `Animation/AnimSequence.h` (forward-declares
  `FSkeletonPoseBoneIndex`), `BoneIndices.h`, `FAnimExtractContext` in `Animation/AnimationAsset.h`, `EWindowMode` in
  `GameFramework/GameUserSettings.h`, forward declarations of `USkeleton` in `Engine/SkinnedAsset.h` and of
  `FReferenceSkeleton` in `Animation/Skeleton.h`; `ENUMS["EWindowMode"]` (namespace, int32).
- `check_evidence.py`: a subscript (`operator[]`, called as `X[i]`) is checked by its opening bracket on the cited line
  (the old rule looked for the text "[]", which no subscript call contains). Nothing else changed in it.
- `README.md` of the stubs: the v1.0 sprint paragraph, the default-constructor sentence, the self-test list.

### Shell lines fixed (README point 6: the gate's own rules, not missing stubs)
- `SunturnProbe.h:433, 434, 496`: the non-ASCII characters of three comments that quote string values are now the
  `\u` escapes the code itself writes in `TEXT()` (`"I \u00B7 SAATL\u0130 \u2014 DURAN SAAT"`).
- `SunturnProbeDemo.cpp:323, 327, 335, 337, 3122, 3566, 4616, 4657, 4671, 4685, 4699, 4713, 4944, 4954, 5148`: Turkish
  letters, `—` and `·` in comments replaced by plain ASCII letters and `-` (e.g. "Gece Yesili", "Safak Oncesi Moru").
- `SunturnBody.cpp`: `#include "UObject/WeakObjectPtrTemplates.h"` added (it uses `TWeakObjectPtr<UAnimSequence>`; the
  stubs keep the strict model of round 11: only that header provides the template).
- No implicit narrowing conversion and no other rule break was found in the sprint's shell code.

### Self-test cases added (18; every existing case kept unchanged, none of their anchors had moved)
`roundtoint-double-not-in-facts`, `finterpto-double-speed-not-in-facts`, `isnearlyequal-tolerance-not-in-facts`,
`fmod-double-and-float`, `vinterpto-double-delta`, `isnearlyzero-tolerance-not-in-facts`, `int-times-vector-not-in-facts`,
`toaxisandangle-double-not-in-facts`, `rotation-matrix-not-constructible`, `bone-index-from-int`,
`animextract-time-only-not-in-facts`, `animsequence-without-header`, `weak-object-ptr-without-header`,
`window-mode-from-int`, `intpoint-equality-not-in-facts`, `move-three-arguments-not-in-facts`,
`fstring-subscript-write-not-in-facts`, `ue-build-test-not-in-facts`.

## Step 3 — the checks
- `bash native/mock_compile.sh`: exit 0, every file PASS in every run (25 files x clang/gcc x wide/format, and the
  fallback / cand-a / cand-b / cand-ab runs of the two files with `requires`); lint **0 errors**, 12 warnings (the same
  12 as before: five `gc-safety` raw pointers in plain structs, two system headers in `SunturnProbeDemo.cpp`, the
  ApplicationCore reach-through, four ini lines). About 27 s with two jobs.
- `bash native/mock_compile.sh --selftest`: **70 / 70 injected errors caught** (52 existing + 18 new; the baseline
  over the unmodified sources: "mock_compile: all passed"), about 2.5 min.
- `native/lint_core.py` (with `/opt/sunturn/venv/bin/python`): its self-test 59/59; `Core`: 84 files, 0 findings;
  `Shell/Demo`: 17 files, 0 findings.
- `pipeline/tests/test_setup.py` (the facts' other reader): 83 tests OK. `check_evidence.py`: 0 false.

## Step 4 — measured, not fixed (these failures belong to the movement rework)

Nothing below was changed: no test, no tuning, no record. `make -C native/demo test JOBS=2` and
`make -C native test JOBS=2` were run as given; both stop at their first red configuration, so every step and every
configuration was then measured on its own (the lab's recipe run with every step kept going, a copy of its Makefile in
the scratch folder; each core configuration's `st_tests`; each phase B test by its filter, because that binary aborts).

### The lab (`native/demo`)
`make -C native/demo test JOBS=2`: lint 59/59 and 17 files 0 findings; then in gcc20 and gcc17 `demo_tests` PASS (30
tests), `replay_tests` PASS (7), the rumble page 14 tests 0 failed, the garden play-through and its record identical to
the committed files; then **`feel_tests` FAIL: 54 tests, 755 checks, 60 failures** and make stops (rc 2). Every step of
all five configurations, measured on its own:

| step | gcc17, gcc20, clang17, clang20, asan |
|---|---|
| `demo_tests`, `replay_tests`, rumble page, garden play-through + record | pass |
| `feel_tests` (phase A, `test_feel_lab.cpp`) | FAIL: 20 of 54 tests, 60 of 755 checks; the same checks in all five (the gcc and clang messages differ only where a message reads a value its own check fills: argument order) |
| `feel_tool play` (A), `play-b` (B), `play-goal`, `play-breath` (showpiece) | exit 1, each differs from its committed text and record (every verb no longer seen) |
| the four committed records replay | no (table below) |
| `--trace feel` steps | red, but not from nondeterminism: the recipe chains `play && play && replay`, the first `play` exits 1, so the second trace is never written. Measured directly: A and B played twice trace byte-equal, and gcc20's traces equal clang20's; the showpiece twice per hit-stop setting is byte-equal |
| `probe_feel.json == feel_tool probe-json` | differs (see cause E) |
| `feel_b_tests` (phase B) | the binary aborts (`std::out_of_range` from `std::string::replace` at `npos`, `test_feel_b.cpp:842`, in `goal_light_them_all`: the goal run no longer finishes a round, so `" done "` is not found and the test replaces at `npos`). Run test by test: 13 of 24 red, 11 pass |
| `figure-measures` (pass L) | stops at the first record that does not replay (A); the four pinned digests moved |
| `pops_ceiling.awk` (pass N) | red: A has 43 body / 3 cloth pops (ceiling 14 / 0) and only 2 of 8 lines were printed (above) |
| `body_tests` | FAIL: 8 tests, 135 checks, 3 failures (`lab_frames_and_her_measures`: the showpiece does not replay to its digest with pass O's or her measures; "standing (1065 steps) no limb falls short (0.001352 m)") |
| body stage 1 (`figure-measures --body`) | a record does not replay with her measures |
| `wear_tests` | FAIL: 6 tests, 86 checks, 8 failures (`view_equals_solve` for r3_e and h1: the world view's bones differ from the solve's from step 947 on, 2182 / 2671 steps in gcc17, gcc20, clang17 and 2170 / 2670 in clang20 and asan, and the showpiece does not end on its digest; `digests_with_body`: the four new digests below) |

**The four records** (the same result in all five configurations, `feel_tool replay <record>`):

| record | pinned digest | replays? | new end digest | marks | events matched | first divergence |
|---|---|---|---|---|---|---|
| A (`feel_playthrough_A_replay.txt`) | `687493cdf1204f21` | **no** | `d700a28d69d47f41` | 0 OK, 17 mismatch | 0 / 137 | the first mark (`sec1_run_stop_turn`, step 60); first event, step 88: an unexpected footstep at 6.0 m/s |
| B (`feel_playthrough_B_replay.txt`) | `e8476e68a6db4556` | **no** | `3373bb8230968bf1` | 0 OK, 19 mismatch | 7 / 95 | the first mark (`b1_copy`, step 60); first event, step 190: a footstep at 6.0 m/s |
| goal (`feel_playthrough_goal_replay.txt`) | `34c1bfed92fb8254` | **no** | `7b573b6f53a69603` | 0 OK, 8 mismatch | 4 / 50 | the first mark (`g1_copy`, step 60); first event, step 151: a footstep at 1.8 m/s (the new walk speed) |
| showpiece (`feel_playthrough_breath_replay.txt`) | `8425b391d40eb753` | **no** | `26eca4f73da54dbf` | 0 OK, 29 mismatch | 3 / 128 | the first mark (`s1_beginner`, step 60); first event, step 112: the take-off at 12.52 m/s where the record has 7.70 |

The same four new digests come out with her body worn (`wear_tests` `digests_with_body`). The body's pops per record
under the new code (gcc20, breath style on / off): A 43 / 43 body parts, 3 / 3 cloth (largest 0.752 m, left thigh);
B 18 / 27, 2 / 3; goal 8 / 11, 0 / 0; showpiece 25 / 23, 5 / 5 (largest 0.891 m, right thigh).

**Causes of the lab failures, grouped** (what moved in `a7e4c95`):
- **A. The movement retune** (`Core/st_feel.h` `FeelBody` and `Data/feel.json`, the same values in both): walk 1.5 -> 1.8
  m/s, run 4.8 -> 6.0, run_accel_time 0.09 -> 0.065 s, stop 9 -> 6 steps / skid 0.10 -> 0.06 m, turn bonus 0.75 -> 1.25,
  turn skid 10 -> 8 steps (min speed 2.5 -> 3.0), run-cap bonus 0.9 -> 1.2, jump apex 1.10 -> 2.10 m on step 33 -> 46,
  standing 0.90 -> 1.85, standstill assist 3.3 -> 4.2, fall gravity 51.2 -> 34.0, terminal 15 -> 16, min jump 0.40 ->
  0.65, hang 0.65 / 0.8 -> 0.42 / 2.4, air control 0.85 -> 1.0, air_min_cap 0 -> 5.6, a double jump (max_air_jumps 1,
  apex 1.85), coyote gravity 10 steps x 0.3 -> 2 x 0.85, jump buffer 13 -> 14, mantle 43 / 24 -> 18 / 8 steps, hard
  landing 12.7 -> 13.5 m/s, recovery 2 / 12 -> 0 / 5, roll 38 / 8 / 0.90 -> 24 / 5 / 0.95, void cut 30 -> 22; the blind
  jump-length presets 29 / 33 / 38 -> 38 / 46 / 54 steps. Phase A: `update_loop` (a tap's apex 0.648, wants 0.40),
  `takeoff_and_poses` and `pose_kinds` (land_light, roll and mantle no longer reached by the play-through), `coat_tail`,
  `presets_and_reload` (keys 3 / 5 / 1), `measures` (the falls and crossings at P), `gap_windows` (take-off windows 5 and
  4 steps, want at least 24 and 8), `committed_record`, `figure_gait`, `figure_stance` (the measured stretch leaves the
  flat floor), `figure_start_stop_turn`, `figure_jump`, `figure_stop_settles`, `figure_acts_run`, `figure_pivot_beats`.
  Phase B: `freeze_holds_camera_and_coat` (the running sweep meets nothing), `marks_and_first_glint`,
  `pigeon_and_pole_flame`, `measures`, `playthrough_b_records`, `layer_leaves_the_body_alone`,
  `spring_landings_light_and_under_the_spring` (0 light bollard landings), `goal_light_them_all` (the abort). All four
  records, every play-through text, `body_tests`, `wear_tests` `digests_with_body`, pass L and pass N.
- **B. The strip** (`Shell/Demo/st_feel_lab.cpp` `default_strip()`): the foothold moved to x 48.6-49.8, the void is a
  2.6 m chasm x 49.8-52.4, and a second 3.0 m chasm x 97.5-100.5 was added: `strip_measures` (the void channel x
  51.4-52.4, the foothold before it safe), `strip_seamless`, part of `probe_feel_json`.
- **C. The lab camera** (`st_feel_lab.h`): distance 21 -> 15.5 m, the action zone 15 -> 12.5 m, height 2.6 -> 2.0, FOV
  24.7 -> 25.0, f/1.4 -> f/2.0: `camera` (7 checks: 21 m / FOV 24.7, 2.6 m above the path, Up 15 m and back, the jump
  frame, about 117 px per metre at 21 m (now 157)), `probe_feel_json`'s camera check.
- **D. The lab's own presentation** (`st_feel_lab.cpp`: new flames, chasm glows and lights in `world_view`):
  phase B `zone2_statics` (the start no longer shows exactly 4 flames and 2 lights).
- **E. `Data/probe_feel.json` was rewritten by hand on the PC as chapter I's file** (pretty-printed; `chapter`,
  `chapter_title*`, `next_chapter: probe_chapter2`; 21 collision segments against the generator's 55; 4 backdrop
  cards against 44; start 17.85 h / goal end 19.35 h against 18.3 / 20.6; its own look, kit, lab, statics and texts) and
  is no longer what `feel_tool probe-json` writes: the recipe's `probe_feel.json` step, `probe_feel_json`,
  `no_teaching_text` (16 checks: the test cuts the `"help"` key line out of a one-line array, the new file spreads it
  over lines, so "sırık" is found in the rest; the new key line reads "Boşluk / W zıpla (2× çift zıpla)" and "R uzun
  bas: baştan" where the keys round's words are pinned), phase B `backdrop_cards` (4 checks), `street_look` (fog,
  grade, key light), `kit_fallback` (4) and `kit_ground_seen`.
- **F. A test that does not guard its own `find()`**: `test_feel_b.cpp:842` (`goal_light_them_all`) replaces at `npos`
  when the goal record has no `" done "`; the abort hides the summary of the whole phase B binary (cause A triggers it).

### The core (`native`)
`make -C native test JOBS=2`: lint 59/59 and 84 files 0 findings, 44 core headers compile on their own; gcc17 and gcc20
each **397 tests, 39 failed**, and make stops (rc 2). clang17, clang20, asan (no sanitizer report) and libcxx run
directly: the same 39 tests in all six configurations. Grouped by cause, with the `FeelBody` field that moved (the test
names still carry the old numbers):

| cause (field: old -> new) | failing tests |
|---|---|
| ground speed and acceleration (`walk_speed` 1.5 -> 1.8, `run_speed` 4.8 -> 6.0, `run_accel_time` 0.09 -> 0.065, `stop_steps` 9 -> 6, `stop_skid` 0.10 -> 0.06, `turn_accel_bonus` 0.75 -> 1.25, `turn_skid_steps` 10 -> 8, `run_cap_bonus_max` 0.9 -> 1.2) | `body_2_3_run_accel_11_steps`, `body_2_3_stop_9_steps_skid_0_10`, `body_2_2_walk_below_0_6_and_walk_key`, `body_2_3_turn_bonus_and_skid_pose`, `body_A7_6_run_cap_bonus_table` (6.9 vs 5.7), `breath_A7_6_the_body_runs_at_the_grown_cap`, `body_A1_6_held_down_keeps_velocity_16_steps`, `strike_2_5_grounded_sweep_keeps_her_running_at_85_percent`, `body_edge_footsteps_alternate` |
| air steering (`air_control` 0.85 -> 1.0, `air_min_cap` 0 -> 5.6, with the faster acceleration) | `body_2_3_momentum_storage_12_steps` (the stored 2.0 m/s arrives as 1.81) |
| the jump arc (`jump_apex_run` 1.10 -> 2.10, `jump_apex_steps` 33 -> 46, `jump_apex_stand` 0.90 -> 1.85, `standstill_assist_speed` 3.3 -> 4.2, `min_jump_apex` 0.40 -> 0.65, `fall_gravity` 51.2 -> 34.0, `hang_*`, the double jump) | `body_2_3_running_jump_apex_1_10_step_33_length_2_4` (apex 2.10, length 4.95), `body_2_3_standing_jump_apex_0_90`, `body_2_3_standstill_assist_3_3`, `body_A1_4_min_jump_0_40_released_at_step_4`, `body_A1_4_running_tap_min_jump_0_40`, `body_A1_4_strike_at_10_release_at_12_apex_1_10`, `vault_A4_5_a_living_thing_near_the_path_makes_a_plain_jump`, `vault_2_5_clears_lip_to_lip_3_0_ordinary_3_6_only_perfect` (the vault now clears 3.36, 3.6 and 3.75 m), `strike_A3_5_press_0_10_11_40_steps_before_resolve_perfect_perfect_ordinary_ordinary`, `strike_A3_5_perfect_spring_keeps_vx_and_adds_0_4_capped` |
| forgiveness (`coyote_gravity_steps` 10 -> 2, `coyote_gravity_mult` 0.3 -> 0.85, `jump_buffer_steps` 13 -> 14) | `body_2_3_coyote_14_steps_gravity_x0_3_for_10`, `body_2_3_jump_buffer_13_steps_through_landing` |
| the mantle (`mantle_steps` 43 -> 18, `mantle_cancel_steps` 24 -> 8) | `body_2_3_mantle_0_30_below_lip_43_steps_cancel_from_24`, `body_2_3_mantle_from_a_running_jump_at_the_1_2_ledge` |
| landings (`hard_landing_speed` 12.7 -> 13.5, `light_recovery_steps` 2 -> 0, `hard_recovery_steps` 12 -> 5, `terminal_speed` 15 -> 16, `fall_gravity`) | `body_2_3_landing_light_from_1_10_recovery_2`, `body_2_3_light_up_to_1_55_hard_from_1_6_recovery_12`, `body_2_3_pelvis_drop_range` (0.2375 vs 0.25 at 15 m/s), `spring_R2_ordinary_spring_off_a_0_6_m_bollard_lands_light`, `spring_R2_a_jump_or_fixed_arc_with_no_spring_is_unchanged` (the 1.6 m drop no longer lands hard) |
| the roll (`roll_steps` 38 -> 24, `roll_cancel_steps` 8 -> 5, `roll_speed_keep` 0.90 -> 0.95; a roll needs the hard landing above) | `body_2_3_roll_from_1_6_forward_2_6_steps_38_cancel_8`, `body_2_3_roll_needs_stick_forward_and_2_6`, `body_2_3_roll_boundary_2_6_m_s_ground_speed`, `body_edge_jump_buffered_during_roll_fires_on_step_8` |
| the tuning file and its presets (`feel.json` mirrors the new defaults; the blind lengths 29 / 33 / 38 -> 38 / 46 / 54 steps) | `feel_blind_choices_runup_and_length`, `feel_derived_constants_pinned_as_bits` (every preset's derived constants are pinned as bits), `feel_bad_reload_changes_nothing` (its "bad" files are made by replacing `"run_speed": 4.8` and `"jump_apex_stand": 0.9`, which the file no longer holds, so they parse), `feel_partial_file_warns_and_uses_defaults` (walk 1.5), `feel_field_table_round_trip` ("run_speed 4.8") |
| a pinned determinism value | `strike_determinism_same_inputs_same_trace_and_digest`: the two runs still agree with each other; the pinned trace hash `0x787a163b726e3e46` / digest `0xabd6738023d1ccff` are now `0x6a5aa9af9d54b2e4` / `0x8f313653afd2bd68` |

## End state (all re-run on the final tree)
- `bash native/mock_compile.sh`: exit 0, 25 files PASS in every run; uht_lint 0 errors, 12 warnings (unchanged set);
  facts-evidence 108 sites of 77 notes, 0 false.
- `bash native/mock_compile.sh --selftest`: 70 / 70 caught (baseline "all passed").
- `native/lint_core.py`: 59/59 self-test; Core 84 files and Shell/Demo 17 files, 0 findings.
- `make -C native/demo`: all nine binaries of all five configurations build; its tests fail as measured above.
- `make -C native test`: 397 tests, the same 39 fail in all six configurations, as measured above.
- Nothing was committed (no state-changing git command); the changed files are listed by `git status` in the
  working copy.

## Open (for the director and the next pass)
1. **The failures of step 4 are the movement rework's** (the task's rule): the tests, the four records and their
   pinned digests, the play-through texts and `probe_feel.json` must be brought to the sprint's tuning there, or the
   tuning back to the tests; this pass decided nothing about the feel. Three findings for that pass besides the
   numbers: (a) `Data/probe_feel.json` is now a hand-edited chapter-I file and no longer the generator's output (cause E):
   either the generator learns the chapter file or the file is regenerated; (b) `test_feel_b.cpp:842` replaces at
   `npos` when the goal run has no round and aborts the whole phase B binary (cause F) - a guard there would let it
   report; (c) `wear_tests` `view_equals_solve` now differs between compilers in how many steps differ (2182 in gcc and
   clang17, 2170 in clang20 and asan; the record digests themselves agree everywhere): the view and the solve no longer
   compute the same bones, worth a look when the body is fitted to the new arc.
2. **The PC's next build** should compile the five shell lines this pass changed: the include in `SunturnBody.cpp`
   (a real CoreUObject header) and comments only in `SunturnProbe.h` / `SunturnProbeDemo.cpp`.
3. **Facts from memory that a PC helper could settle by quoting the 5.8.4 headers:** the type of `PI`; the return
   type of `FMath::RoundToInt(double)` (believed `int64`: not declared); `FInterpTo`'s template shape; the header of
   `FAnimExtractContext` (believed `Animation/AnimationAsset.h`) and of the C++ `EWindowMode` (believed
   `GenericPlatform/GenericWindow.h`, ApplicationCore); `DotProduct`'s `double`; the tolerance defaults left out; and
   whether the sprint's build printed any deprecation warning (`GetBoneTransform`, `PI`), which nobody recorded.
4. The mock compile checks only the non-shipping side of `#if !UE_BUILD_SHIPPING` (the stub defines 0). A run with
   `-DUE_BUILD_SHIPPING=1` for the files that use it would cover the Shipping side too (the real Shipping build did
   compile it); not added here (a new mode is a new mechanism).
5. Stale, outside this task: the `EKeys::R / LeftControl / MiddleMouseButton` notes still say "unverified until the
   keys_defaults PC round builds it" although PC round Keys built them; `UE_PI` in the stubs is a double literal while
   `PI` is modelled as the engine's float.
6. The owner's break: the newest HANDOFF entry says that after the v1.0 order a new session asks him before starting
   anything new; this pass was started by the director's workflow (task list: "Faz 0 - Linux güvenlik ağı onarımı").
