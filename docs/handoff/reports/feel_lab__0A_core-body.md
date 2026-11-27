# Report: feel lab phases 0 and A — builder "core-body" (workflow sunturn-feel-lab-0A, 2026-11-27), unchanged

ENGINEER 1: THE BODY IN THE CORE (feel lab Phase A, core side). REPORT

Bottom line: the core gate is not green, and the failures are not in my files. `make test` ran every configuration; gcc17 and gcc20 each failed 5 tests (277 run). The other four configurations were cut off by make before running their full suites. All 5 failures are in core M3's files that are mid-edit right now: git shows st_game.cpp, st_world.cpp, test_game.cpp and test_world.cpp as modified. No core file includes st_body.h or st_feel.h (st_player.h only names them in a comment), so my files cannot be the cause. My 47 tests (40 in test_body.cpp, 7 in test_feel.cpp) pass in all six configurations, the lint is clean and the header check passes. The gate lines and output are in section 8.

FILES (all new; no existing file edited)
- Sunturn/Source/Sunturn/Core/st_feel.h, st_feel.cpp: feel.json loader into one plain struct; hot reload; compiled-in defaults equal to the file
- Sunturn/Source/Sunturn/Core/st_body.h, st_body.cpp: the body
- native/tests/test_body.cpp (40 tests), native/tests/test_feel.cpp (7 tests)
- Sunturn/Content/Sunturn/Data/feel.json: every tunable of ACTION 2.3 and A1, plus presets "1", "2", "3"
- Scratch only, nothing depends on it: /tmp/sunturn-feel/body/ (probe tools, the private build directory, gate logs)

1. PUBLIC API: st_feel.h (namespace st)

`struct FeelBody` holds every body tunable. Units are m, m/s, s; timers are integer steps at 120 Hz.
- Box: box_width 0.45, box_height 1.70.
- Ground movement:
  - walk_speed 1.4, run_speed 3.6, walk_stick_below 0.6
  - run_accel_time 0.11 s
  - stop_steps 14, stop_skid 0.10
  - turn_accel_bonus 0.75, turn_skid_steps 22, turn_skid_min_speed 1.5
  - step_up 0.20, max_floor_slope_deg 45
  - run_cap_link_bonus_early 0.15, run_cap_link_bonus_late 0.075, run_cap_bonus_max 0.9
- Jump:
  - jump_apex_run 0.95, jump_apex_steps 47, jump_apex_stand 0.50
  - standstill_assist_speed 2.5, standstill_stick_min 0.3
  - fall_gravity 22.5, terminal_speed 9.5
  - min_jump_apex 0.35, release_min_steps 6
  - hang_gravity_mult 0.65, hang_speed 0.8
  - air_control 0.40, air_min_cap 0
  - momentum_store_steps 12
- Forgiveness:
  - coyote_steps 14, coyote_gravity_steps 10, coyote_gravity_mult 0.3
  - jump_buffer_steps 13, strike_buffer_steps 13
  - corner_correction 0.20, ceiling_grace_steps 6, ledge_pop 0.06
  - mantle_reach_below 0.30, mantle_reach_side 0.15, mantle_stick_min 0.3, mantle_steps 43, mantle_cancel_steps 24
- Landings:
  - hard_landing_speed 7.2, light_recovery_steps 4, hard_recovery_steps 12
  - roll_min_ground_speed 2.6, roll_stick_min 0.5, roll_steps 38, roll_cancel_steps 8, roll_speed_keep 0.90
  - pelvis_drop_min 0.05, pelvis_drop_max 0.25
- held_down_steps 16
- Void: void_cut_steps 30, void_drop_depth 4.0, safe_foothold_steps 6
- Footsteps: footstep_walk_stride 0.70, footstep_run_stride 1.25

Fields marked [lab] in the header are my engineering choices; ACTION does not state them.

Other declarations:
- `struct Feel { int32 version; FeelBody body; std::string preset; uint64 source_hash; }`
- `Feel feel_defaults();`
- `struct FeelReport { vector<string> errors, warnings; bool ok(); }`
- `bool parse_feel(string_view text, string_view preset, Feel& out, FeelReport& rep, string_view file_name = "feel.json");`
  - This is the hot reload (F5). It applies defaults, then the file's "body", then the preset's "body".
  - On any error it returns false and leaves `out` untouched, so a bad edit on the PC keeps the old values.
  - Errors are reported as file:line:col for: unknown keys, out-of-range values, fractions in step counts, cross-field rules, unknown presets. A base key missing from the file is only a warning (its default is used).
- `bool list_feel_presets(text, vector<FeelPresetInfo{key,label}>&, FeelReport&);`
- `uint64 feel_text_hash(text);`: FNV-1a 64 that skips '\r', so a Windows checkout hashes the same. This is the "feel.json hash" for records.
- Field table helpers (used by the loader, the tests and an F1 overlay):
  - `feel_body_field_count()`, `feel_body_field(i)` returning {key, kind, lo, hi}
  - `feel_body_get` / `feel_body_set`
  - `feel_body_equal`, `feel_body_diff`
  - `append_feel_body_lines(out, body)`: one "key value" line per field, ready for the overlay.

feel.json shape: {"version":1, "about":..., "body":{all fields}, "presets":{"1":{"label":"1","about":..,"body":{overrides}}, "2":.., "3":..}}.

The three blind presets for keys 1–3. Labels are just "1"/"2"/"3", never shown to the player.
- 1: 0.11 s run-up, 2.55 m running jump (the signed default)
- 2: 0.14 s run-up, 2.25 m (jump_apex_steps 42, fall_gravity 28.2, terminal_speed 10.64, hard_landing_speed 8.06)
- 3: 0.11 s run-up, 2.82 m (jump_apex_steps 52, fall_gravity 18.2, terminal_speed 8.55, hard_landing_speed 6.5)

A different jump length is the same 0.95 m arc in a shorter or longer time. The landing threshold is scaled so falls up to 1.15 m stay light. Three presets cannot separate the 2 accelerations from the 3 lengths without confounding them; the director or the lab may re-pair them in feel.json without touching code.

2. PUBLIC API: st_body.h (namespace st). Plain structs, value semantics, no globals.

It depends only on st_feel, st_math, st_json (for parse_collision) and st_str. It does not depend on st_game, st_world, st_rail or st_player.
- `body_step_dt = 1/120`.

Collision data (CORE_DELTA 10.2). The same data serves a chapter and the lab strip; the caller owns it and may change it between steps.
- `enum class SegmentKind { Ground, OneWay, Barrier }`
- `struct CollisionSegment { Vec2 a, b; SegmentKind kind; bool safe; bool lokum_only; Vec2 velocity; }`
  - Ground: its slope decides what it is. Up to max_floor_slope_deg it is a floor (walkable, and a ceiling from below); steeper, it is a wall.
  - OneWay: standable from above only; never blocks sideways or from below.
  - Barrier: solid, unless lokum_only. I read lokum_only as a dog gate: it stops only Lokum, and Lale passes.
  - safe: authored safe ground, a footing for the void cut.
  - velocity: a moving support (cart, lift). The caller moves a/b itself each step and sets velocity; the body rides it and stores it for momentum.
- `struct CollisionBox { Vec2 lo, hi; }`. The fields are lo/hi because min/max are banned identifiers; in JSON they are "min"/"max".
- `struct Collision { float plane_z; vector<CollisionSegment> segments; vector<CollisionBox> voids, no_vault; }`
- `bool parse_collision(const json::Value&, Collision& out, json::Diag&);`
  - Reads exactly the CORE_DELTA 10.2 object: segments (kind "ground"/"wall"/"ceiling", safe, optional velocity), one_way, voids, no_vault, barriers (id, lokum_only).
  - Unknown keys are errors.
  - Zero-length segments and inverted boxes are warnings and are skipped.
- `collision_segment_usable(s)`, `collision_box_usable(b)`, `int32 check_collision(const Collision&, vector<string>& messages)`
  - The stepper never crashes on bad data. It silently ignores non-finite or zero-length segments and inverted or NaN boxes, and treats a NaN velocity as still.
  - check_collision lists each bad entry once, for load-time reporting.
- Strike points are never collision. No hour changes collision.

Tuning:
- `BodyTuning derive_body_tuning(const FeelBody&)`. Call it at load and after every reload.
- Fields:
  - p: a copy of the source numbers
  - run_accel
  - g_up, g_cut
  - v0_run, v0_stand
  - stop_mult, stop_sub
  - the apex table (256 entries)
- Defaults derive to: g_up 14.34, g_cut 25.59, v0_run 5.254, v0_stand 3.812, stop curve speed' = speed × 0.798 − 0.0324.
- `float apex_launch_vy(const BodyTuning&, float rise)`: A3.4. The launch vy whose integrated fixed arc peaks exactly `rise` metres above the launch point. It uses the table as a bracket, then refines against the integrator itself; accuracy is about 1e-4 m.
- `float simulate_arc_rise(t, vy0, cut_after, int32* apex_step)`: the integrator alone, for tests and tools.
- `run_cap_bonus_for_links(p, links)`: A7.6, for st_breath.
- `landing_pelvis_drop(p, speed)`
- `stick_in_down_cone(x, y)`: 2.2, y ≤ −0.5 and |x| ≤ 0.7·|y|.

Input: `struct BodyInput`. The shell or input layer applies the stick deadzone and the down cone; the body never reads devices.

| field | meaning |
|---|---|
| move | −1..1; NaN is read as 0 |
| walk | keyboard Left Shift; the pad walks below 0.6 deflection |
| down | the stick in the down cone, or S |
| jump_pressed | an edge, this step only |
| jump_held | held this step |
| strike_pressed / strike_held | carried for st_strike |
| cap_pressed / cap_held | carried; a strike or cap press locks the arc (A1.4) |

State: `struct BodyMotion`.
- Read by everyone:
  - pos: feet, the bottom centre of the box, play-plane metres
  - vel: m/s; while grounded vel.x is relative to the support
  - phase: Grounded / Airborne / Mantle / Roll / VoidCut
  - facing: ±1
  - support: index into segments, −1 when not grounded
  - support_safe
  - in_no_vault: feet inside a no-vault box, for st_strike's vault (A4.1)
  - step
- Written by the caller: run_cap_bonus (st_breath).
- Airborne stretch: arc (None / Jump / WalkOff / Fixed), air_steps (the take-off step is 1), takeoff_speed, takeoff_dir, stretch_locked, cut_active, ground_ref_y.
- Timers:
  - jump_buffer_age, strike_buffer_age (steps since the press, −1 when none)
  - recovery_left: recovery steps still to come; recovery_class
  - phase_steps: step index inside Mantle / Roll / VoidCut
  - ceiling_grace_left, grace_vy
  - down_steps
  - stored_vel, stored_left
  - turn_skid_left
- Mantle: mantle_from, mantle_lip, mantle_dir.
- Void: foothold, safe_steps, void_entry.
- Last landing: last_landing (class), last_landing_speed. Useful for the F1 overlay.
- Footsteps: stride_acc, next_foot.

Events: `struct BodyEvents { array<BodyEvent,8> items; int32 count, dropped; }`. Each `BodyEvent` is { kind, detail, speed, at, segment }. Kinds, in emission order within a step:

| kind | detail / speed / at |
|---|---|
| TookOff | detail TakeoffKind (Jump, CoyoteJump, WalkOff, Launch); speed = launch vy |
| Landed | detail LandingClass (Light, Hard, Roll); speed = impact m/s; segment = the ground |
| Rolled | follows Landed when the class is Roll |
| RollEnded | detail 0 completed, 1 cancelled by a jump, 2 rolled off an edge |
| Mantled | at = the lip |
| MantleEnded | detail 1 = jump-cancelled |
| HeadBump | speed = vy at the bump |
| CornerCorrected | speed = the signed sideways shift |
| TurnSkid | — |
| Footstep | detail 0 left / 1 right; speed = |vx|; segment = the ground |
| VoidCut | at = where she entered |
| Respawned | at = the foothold she stands on again |

3. HOW TO STEP IT AND HOW TO RELOAD

```
Feel feel = feel_defaults();                      // or parse_feel(text, preset, feel, rep)
BodyTuning t = derive_body_tuning(feel.body);
place_body(body, {x, y}, t, collision);           // teleport / start / M3's `goto`
every 1/120 s: step_body(body, input, t, collision, events);   // clears events first
hit-stop step: hold_body(body, input, t);         // presses buffered, nothing moves, no timer advances
```

- place_body clears every timer, velocity and buffer. If ground lies within 0.5 m below (or 0.05 m above) she stands on it; otherwise she is airborne. The foothold becomes this position.
- F5: re-read the text, call parse_feel. Only if it returns true, call derive_body_tuning again. The body state carries over unchanged.
- For st_strike:
  - `launch_body(body, t, apex_rise, vx, events)` starts a fixed arc for bounces, vaults and hitches. It is never cut.
  - `strike_buffered(body, t)` and `consume_strike_buffer(body)`.
  - Also available: `jump_buffered`, `body_grounded` (Grounded or Roll), `body_recovering`, `body_box`.
- Traces:
  - `append_body_trace(out, body, input, events)`: one line per step, floats written as IEEE-754 bit patterns, so byte-equal means bit-equal.
  - `body_digest(body)`: FNV-1a 64 over every state field.
  - Names: `body_phase_name`, `body_event_name`, `landing_class_name`, `takeoff_kind_name`.
- No allocation per step: 7200 steps on 600 segments, including a launch_body, made 0 allocations, about 7 µs per step at -O2 (scratch harness /tmp/sunturn-feel/body/alloc.cpp with an operator new counter). I did not put the counter into the shared test binary, because a global operator new override there could clash with other teams' tests.

4. RULES IMPLEMENTED AND THEIR TESTS
Measured values are the defaults.

Running, walking, turning:
- 2.3 run 0 → 3.6 m/s in 13 ± 1: 14 steps. `body_2_3_run_accel_13_steps`
- 2.3 stop in 14 ± 1, skid 0.10 ± 0.02: 14 steps, 0.1000 m. `body_2_3_stop_14_steps_skid_0_10`
- 2.2 walk below 0.6 deflection, and the walk key. `body_2_2_walk_below_0_6_and_walk_key`
- 2.3 turn bonus +75 % and the 22-step skid pose. `body_2_3_turn_bonus_and_skid_pose`
- A7.6 run-cap bonus (+0.6 at link 4, +0.9 cap, 4.5 m/s reached). `body_A7_6_run_cap_bonus_table`

The jump:
- 2.3 running jump apex 0.95 ± 0.01 at step 47 ± 1, length 2.5 ± 0.1:
  - apex 0.9500 at step 47 (the press step counted as 1), length 2.55 m, landing 6.54 m/s (light).
  - `body_2_3_running_jump_apex_0_95_step_47_length_2_5`
- 2.3 take-off within 1 step. `body_2_3_takeoff_within_1_step`
- 2.3 standing jump 0.50 ± 0.01. `body_2_3_standing_jump_apex_0_50`
- 2.3 standstill assist 2.5 m/s, with a standing jump's height. `body_2_3_standstill_assist_2_5`
- A1.4 minimum jump 0.35 ± 0.02 when released at step 6: 0.3500. Releasing earlier gives the same apex. `body_A1_4_min_jump_0_35_released_at_step_6`
- A1.4 strike pressed at step 10, release at step 12, apex 0.95 ± 0.01. The cap locks too, and a control run without the strike is cut below 0.85. `body_A1_4_strike_at_10_release_at_12_apex_0_95`
- A1.5 held and unheld fixed arcs reach the same apex, 1.00 ± 0.01. `body_A1_5_fixed_arc_held_and_unheld_same_apex`
- A1.5 apex hang on every arc. `body_A1_5_apex_hang_on_every_arc`
- A3.4 apex table hits every target 0.5–2.5 m within 0.01 (41 targets). Also through the body itself from 0–0.15 m above an iron top, to top + 1.00 and top + 1.35. `body_A3_4_apex_table_targets_0_5_to_2_5`

Forgiveness:
- 2.3 coyote 14 steps, gravity ×0.3 for the first 10, then the ×0.65 hang. Step 14 jumps, step 15 does not. `body_2_3_coyote_14_steps_gravity_x0_3_for_10`
- 2.3 jump buffer 13 steps through a landing: a press 13 steps before the first ground step jumps, 14 does not. `body_2_3_jump_buffer_13_steps_through_landing`
- 2.3 corner correction up to 0.20 m: an overlap of 0.125 is nudged aside; 0.30 gives a head bump. `body_2_3_corner_correction_up_to_0_20`
- 2.3 ceiling grace 6 steps: held at the ceiling, then she falls; if the ceiling goes away during the grace, the rise resumes with the saved vy. `body_2_3_ceiling_grace_6_steps`
- 2.3 mantle at 0.30 m below a lip, 43 steps, jump-cancel from 24:
  - 0.299 below mantles, 0.302 does not; no stick, no mantle
  - 43 steps to MantleEnded
  - a press on step 23 fires on step 24; a press on step 10 expires and the mantle completes
  - `body_2_3_mantle_0_30_below_lip_43_steps_cancel_from_24`
- The strip's 1.2 m ledge mantles from a running jump. `body_2_3_mantle_from_a_running_jump_at_the_1_2_ledge`

Landings:
- 2.3 light from 0.95 m, 4 steps. `body_2_3_landing_light_from_0_95_recovery_4`
- Light up to 1.15 m; hard from 1.6 m, 12 steps (she only brakes, then runs again). `body_2_3_light_up_to_1_15_hard_from_1_6_recovery_12`
- Roll from 1.6 m with the stick forward at ≥ 2.6 m/s: 38 steps, 90 % of speed kept, jump-cancel at 8 (a press at step 7 fires at 8). `body_2_3_roll_from_1_6_forward_2_6_steps_38_cancel_8`
- Slow, or the stick released, means hard, not a roll. `body_2_3_roll_needs_stick_forward_and_2_6`
- Pelvis drop range. `body_2_3_pelvis_drop_range`

Void cut:
- A14.2 void cut ≤ 60 steps (30 at default) to the last ≥ 6-step safe landing. 5 steps on a ledge do not make a foothold; 6 do. `body_A14_2_void_cut_60_steps_to_last_6_step_safe_landing`
- Drops deeper than 4 m cut back; a 3.9 m drop is only a hard landing. `body_A14_2_drop_deeper_than_4_m_cuts_back`

Held down and momentum:
- A1.6 held down keeps velocity 16 steps, plus the down cone (a 45° diagonal is not down). `body_A1_6_held_down_keeps_velocity_16_steps`
- 2.3 momentum storage: a jump on the 12th still step after the cart stops gets +2 m/s; on the 13th it does not. `body_2_3_momentum_storage_12_steps`

Edge cases:
- A jump buffered during a roll fires on roll step 8. `body_edge_jump_buffered_during_roll_fires_on_step_8`
- Coyote off a moving support; the cart's speed is not added twice. `body_edge_coyote_off_a_moving_support`
- Ceiling exactly at the head: she bumps, lands, never penetrates, and can walk under it. `body_edge_ceiling_directly_above`
- Landing exactly on a one-way ledge's lip: 1 cm of overlap lands on it; zero overlap passes to the floor; jumping up through a one-way lands on it. `body_edge_landing_exactly_on_a_one_way_lip`
- Zero-length, NaN and inf segments, a NaN velocity, an inverted void box and a NaN box: 6 reported, ignored; 1200 random steps stay finite. `body_edge_bad_collision_data_is_reported_and_ignored`
- Garden steps of 3 × 0.18 m are walked up; a 0.6 m wall blocks. `body_edge_step_up_garden_steps`
- A lokum_only barrier is passed; no-vault volumes are flagged. `body_edge_lokum_only_barrier_and_no_vault`
- hold_body buffers jump and strike through 30 frozen steps. `body_edge_hold_body_buffers_presses_through_hit_stop`
- Footsteps alternate. `body_edge_footsteps_alternate`
- `body_place_on_ground_and_in_air`

Determinism:
- The same 3000-step input stream twice gives byte-equal traces and digests. One flipped input changes the trace, and only from that step on. `body_determinism_same_input_byte_equal_trace`

st_feel:
- `feel_A1_2_defaults_equal_file`: field by field, no warnings.
- `feel_presets_1_2_3_blind_choices`: accelerations and lengths 2.5 / 2.25 / 2.8 within 0.1; apex 0.95 in all three.
- `feel_bad_reload_changes_nothing`
- `feel_partial_file_warns_and_uses_defaults`
- `feel_text_hash_ignores_crlf`
- `feel_field_table_round_trip`
- `feel_collision_json_core_delta_10_2`

5. DECISIONS WHERE ACTION'S NUMBERS DISAGREE (please confirm with the director)
- **Rise gravity.** ACTION's g_up 12.49 / v0 4.87 ignore the apex hang. With the hang they give 0.964 m at step about 51, which fails the brief's 0.95 at step 47. So feel.json holds the targets (0.95 m, 47 steps) and the core derives g_up 14.34 and v0 5.25 with the hang included.
  - Fall gravity is kept absolute at 22.5. Not ×1.8 of the new g_up, because the 7.2 m/s light/hard boundary ("falls up to 1.15 m") is calibrated to 22.5.
- **Release-cut gravity.** It is derived so that a standing jump released after 6 steps peaks at 0.35 (g_cut 25.6, close to ACTION's 33.9). Defined on the running jump instead, it would need about 100 m/s². I chose the standing jump as "the minimum jump". A running tap gives about 0.63 m.
- **Stop.** A constant 30 m/s² from 3.6 m/s travels 0.20 m, not 0.10. The brief demands both 14 steps and 0.10 m, so the stop is a curve, speed' = speed × 0.798 − 0.032. It sheds about 21 % of the speed on the first step. This is the number I am least sure feels good; it is tunable through stop_skid.
- **Mantle "hands".** If "hands" meant the top of the box, every 1.2 m wall would mantle from standing. Following research_feel ("a narrowly missed ledge"), the reach is measured at the feet: feet within 0.30 m below a lip, stick toward it, airborne, and she would not clear it herself. The strip's 1.2 m ledge is exactly a 0.95 m jump that misses by 0.25.
  - Path: rise to lip height by step 24 with the body centre at the lip (so a jump-cancel stands on it), then step in by step 43.
- **Air control.** Taken literally: air speed is capped at the take-off speed (air_min_cap 0). A standing jump without the stick cannot drift sideways.
- **Recovery.** Light recovery is a 4-step pose window and movement continues. Hard recovery ignores input and brakes. A buffered or pressed jump cancels both.
- **Momentum storage** adds only an upward vertical support velocity.
- **Additions of mine, all tunable:** step_up 0.20 (garden steps), ledge_pop 0.06 (a falling body catches a floor up to 6 cm above its feet), turn-skid minimum speed, footstep strides, void_cut_steps 30.

6. FOR THE LAB ENGINEER
- Collision for probe_feel.json: put a CORE_DELTA "collision" object in it and call parse_collision.
- F1 overlay:
  - append_feel_body_lines for the live tunables
  - body_box for the body box
  - last_landing / last_landing_speed for the last landing
  - recovery_left, phase_steps, jump_buffer_age, ceiling_grace_left, stored_left, turn_skid_left for the active timers
  - derived values from BodyTuning (g_up, g_cut, v0_run)
- Records: write feel.source_hash (or feel_text_hash) next to the input stream.
- st_player.h (M3) already expects st::BodyInput, hold_body and the Landed event; a PlatformBody can wrap BodyMotion directly. Nothing in my files needs an edit to an existing file.

7. RENAME DONE TONIGHT
My state struct is BodyMotion, not BodyState: st::BodyState already exists in st_sky.h (the sun and moon). Including st_body.h, st_sky.h and st_player.h together compiles. Collision, CollisionSegment and CollisionBox are new in namespace st; if M3 adds a chapter collision type, it should use these.

8. GATE LINES RUN AND OUTPUT
The shared native/build was busy with M3's build, so I used a private build directory, as the brief allows.
- `nice -n 5 make -C native JOBS=2 BUILD=/tmp/sunturn-feel/body/build test`:
  - lint self-test 50/50; lint 76 files, 0 findings
  - [headers] 40 core headers compile on their own
  - gcc17 and gcc20: 277 tests, 5 failed. All 5 are M3's tests:
    - game_first_run_language_menu_freezes_the_world
    - game_readiness_a_second_body_plays_the_sandbox_behind_the_same_interface
    - world_R2_2_younger_flame_gives_and_R1_4_rekindling
    - world_R1_6_fixed_flame_never_takes_and_snuff_if
    - world_R11_3_hint_walk_dips_the_pool_and_K2_load_cancels_it
  - make then stopped; the other configurations did not run their full suites. Exit 2. Log: /tmp/sunturn-feel/body/gate2.log
- `make -C native -j2 BUILD=/tmp/sunturn-feel/body/build test-one CONFIG=<c> FILTER=body_`, then `FILTER=feel_`, for each of gcc17 gcc20 clang17 clang20 asan libcxx: every run reported "45 tests, 0 failed" and "7 tests, 0 failed".
  - The body_ filter also matches names outside my files, for example M3's `game_readiness_a_second_body_plays_...`, which passed in this filtered run but failed in the full run.
- `make headers` with the same BUILD: 40 headers OK. `python3 native/lint_core.py`: 0 findings.
- Not run: the full gate in the shared native/build. It should be rerun once M3's work is consistent. No process of mine is left running.

9. UNVERIFIED, AND WHAT I AM LEAST SURE OF
- MSVC 14.44 has never compiled these files. I followed the rules: every std header included, explicit casts, named detail namespaces (feel_detail, body_detail), no designated initialisers. Points to watch on the PC:
  - the constexpr table of member pointers in st_feel.cpp
  - `float_big * 10.0f` in a test (it makes inf on purpose)
  - possible C4244-style warnings
- Bit-equal traces are proven within one build only. Gcc and MSVC may differ in float rounding, so cross-compiler replays should compare with tolerances, as the maquette's replay does.
- The feel itself is judged only by the owner: above all the front-loaded stop curve, the literal air-speed cap, and the mantle trigger and path.
- Collision is an axis-aligned box against segments with a horizontal-then-vertical sweep. Slopes up to 45° are walkable; the box rests on the highest point under its footprint, so on slopes it floats over the downhill side. Wall tops act as tiny standable points. Moving supports carry her; a moving support pushing her into a wall is not handled.
- The 3-preset pairing (accelerations confounded with lengths) needs a director decision.
