# Gameplay core of the rework — progress (started 2026-12-01)

The architecture and the contract: `docs/handoff/reports/gameplay__architecture.md` (read §3 conventions, §4 "THE
SEAM" and §7 "the work split" first). The design: `docs/design/REWORK_2026_12.md`, **including the director's binding
rulings of §15** (combat is a chapter's switch; the dash lives in st_body; the down strike's window; hit-stops 6/8/10
with the fight's own budget; airborne foe hits and pogo bounces link the breath; Lokum is never a living target; the
moths' three guards; checkpoints unlit-to-lit, +2 once a life). Working copy `/home/user/wt/combat`.

**How this file is kept.** Each builder writes only in its own section (status, what is done, what is left, what it
measured) and appends to "Contract changes" before changing a declaration another builder calls, or anything in
`Core/st_combat_types.h`. Dates and the commands run, never claims without a run.

**Commands** (4 shared cores: at most 2 jobs, everything under `nice -n 10`, long runs in the background; run them
from `native/`, and never put a `cd` inside a backgrounded `&&` list):

```
cd /home/user/wt/combat/native
nice -n 10 make combat-test JOBS=1 [CONFIG=clang20|asan] [FILTER=foes]   # the combat tests alone
nice -n 10 make combat-sandbox JOBS=1                                    # build/st_combat_sandbox
./build/st_combat_sandbox sandbox/scripts/<name>.txt --trace [--data ../Sunturn/Content/Sunturn/Data]
python3 lint_core.py ../Sunturn/Source/Sunturn/Core                      # must stay at 0 findings
nice -n 10 make headers                                                  # every core header alone
```

**Known red, not ours to fix:** 39 failing movement tests in the full core suite (the owner's PC changed the movement
defaults on 2026-12-01; another pass owns them); the lab suite `native/demo` does not compile yet (another agent).
Use `make combat-test`, never `make test`, to judge your work. No state-changing git command, ever.

---

## Architecture pass (2026-12-01) — done

- Headers complete with doc comments: `st_combat_types.h`, `st_combat.h`, `st_foes.h`, `st_boss.h`, `st_gear.h`,
  `st_lokum.h`. Stubs compile and keep every caller running; each unfinished `.cpp` says `STUB (ARCH)` and what is left.
- Implemented now (shared foundations, so nobody waits): the vocabulary (boxes, names, hour text, breath keys, hash),
  the terrain view, `moth_may_put_out`, the seam's pure pieces (`plant_iron_now`, `down_strike_now`,
  `combat_dash_allowed`, `choose_move`, `move_with_mods`, `combat_strike_feel`, `combat_feedback_numbers`,
  `combat_interrupt_strike`, `nudge_body_x`), the move table, every default of the design, `parse_combat`'s dispatch,
  `combat_build`, `gear_defaults`, `gear_mods`, `gear_shell`, the keepers' identities, the digests.
- Data: `Content/Sunturn/Data/combat.json` (every number of §5, 7, 9, 10 as §15 rules them; keeper and guardian attack
  tables) and `gear.json` (§8, every word of the forge).
- Sandbox: `native/sandbox/` (the real body, strike, breath, hit-stop clock + the combat modules, in the seam's order),
  scripts in `native/sandbox/scripts/`.
- Makefile: `make combat-test`, `make combat-sandbox` (also built by `make` and `make test`), the sandbox library linked
  into `st_tests`.
- Measured: see "Verification" at the end of this file.

## Contract changes (append; newest last)

- 2026-12-01, architect: the brief's `test_gear_lokum.cpp` is split into `native/tests/test_gear.cpp` (builder 3) and
  `native/tests/test_lokum.cpp` (builder 4), so no two builders edit one file.
- 2026-12-01, architect: the contract follows REWORK §15 (written during this pass): the dash's motion and numbers are
  st_body's (the fight reads `DashView`, `combat_dash_allowed` gates the press, `combat_after_body` takes the strike and
  the dash); `decide_down_strike` became `plant_iron_now` + `down_strike_now` (asked on every step of the down strike's
  window); `HitstopTuning` 6/8/10 with `stagger` and the fight's budget 30 in 120; checkpoints unlit-to-lit with
  `lamp_healed` once a life (the 30 s cooldown is gone); `CombatEvent` carries `airborne`, `links_breath`,
  `breath_key`; `moth_may_put_out` and `FoeStepIn::pole / checkpoint_lamp`; `LokumTuning::candle_hour_min` (18:30) and
  `ground_lamp_height` 0.6.
- 2026-12-01, builder 2 (st_boss.h; every function signature builder 1 calls stays as it is; additions only):
  - `KeeperStepIn` gains `const ProjectileTunings* projectiles` — **builder 1, please set it to `&data.projectiles`**:
    the keeper places floor kinds (shock waves, saws, fire columns) half their height above the arena floor and the saws
    just inside the gates (null: the compiled defaults are used).
  - `GateView` gains `shown` (0 .. 1, how far the gate's mesh has risen: presentation). `height` is now the gate's full
    height: the loop's wall `bottom .. bottom + height` exists exactly while `solid`, i.e. from the first rising step
    until the sink begins (so she can never leave over a half-risen gate). `KeeperStepOut::gates_changed` fires only
    when solidity changes (the rise begins, the sink begins); the mesh's animation is `shown` (also `KeeperView::gates`).
  - Call `step_keeper` on every world step while `keeper.def >= 0`, Waiting and Done included (then it only animates
    the gates; after `keeper_reset` its next call reports `gates_changed` for the sink).
  - New pure helpers: `keeper_attack_boxes` (the current step's attack boxes from the state, without stepping: for a step
    the world does not step the keeper, e.g. the 05:17 slow), `keeper_beat_length`, `keeper_def_diff` /
    `keeper_framework_diff` (tests). `KeeperView` gains presentation fields (appear, dying, attack id, copy strike).
  - `KeeperState` internals change (the arena bounds and home are kept at `keeper_begin`); `def`, `stage`, `health`,
    `poise`, `phase`, `keeper_digest`, `append_keeper_trace` stay.
- 2026-12-01, builder 1 (additions only; no declaration another builder calls changes):
  - `st_combat_types.h` gains `TuningReader` (a section loader: `num` / `steps` / `flag` / `box` / `vec2` / `finish`;
    a missing key warns and keeps the default, an unknown key / a wrong type / a value out of range is an error;
    "about" is always allowed). Builders 2 and 4 may use it; nobody has to.
  - `st_foes.h` gains `foe_attack_boxes` (a foe's active boxes from its state, without stepping it: the 05:17 slow),
    a few `[arch]` tuning fields (`FoeCommonTuning::gravity`, `MothTuning::lamp_perch`, `BeetleTuning::stop_range`,
    `CrowTuning::circle_radius` / `glide_speed`, `SparkTuning::draw_after_steps`) and `PogoBulb::sparked`.
  - `st_combat.h` gains fields in `HerTuning` (`slash_steps`), `LaleCombat` and `CombatWorld` (fight memory: the
    shell's slide per foe, the last gates, the keeper's reward). Builder 4 reads `CombatWorld::foes / sparks` as before.
  - Builder 1 follows builder 2's note: `KeeperStepIn::projectiles = &data.projectiles`, `step_keeper` on every world
    step while `keeper.def >= 0`, `keeper_attack_boxes` on a step the slow does not step the keeper.

---

## Builder 1 — st_combat + st_foes + their tests + the sandbox

**Owns:** `Core/st_combat_types.{h,cpp}` (additions only, announced above), `Core/st_combat.{h,cpp}`,
`Core/st_foes.{h,cpp}`, `native/tests/test_combat.cpp`, `native/tests/test_foes.cpp`,
`native/sandbox/combat_sandbox.{h,cpp}`, `native/sandbox/st_combat_sandbox.cpp`, `native/sandbox/scripts/*.txt` (except
`keeper_*`, `forge_*`, `lokum_*`), `combat.json` sections `her`, `moves`, `hitstop`, `abilities`, `foes`,
`projectiles`, `loot`, `sparks`, `breakables` and the top-level `about`.

**Status (2026-12-01, 15:20 UTC):** implemented, tests being written. `st_combat.cpp` and `st_foes.cpp` no longer
say STUB: the step (`combat_before_body`, `hold_combat`, `combat_after_body`, `step_combat`), the nine section parsers
(`TuningReader`), `parse_combat_layout`, `combat_view`; the moth, the beetle, the crow and elders; projectiles, sparks,
breakables, views. The sandbox has a stand-in dash (`SandboxDash`: 15 steps at 18 m/s, cooldown 50 x
`CombatMods::dash_cooldown_mult`, one in the air) until st_body has its dash (the movement pass,
`/home/user/wt/feel1` has `dash_body` in progress). Builder 1 builds out of tree (`make BUILD=<scratch>`) and links
its own test binary (test_main + test_combat + test_foes + core + sandbox) so another builder's half-written file never
blocks it.

**To do (in this order):**
1. The section parsers (`parse_her_tuning`, `parse_move_tunings`, `parse_hitstop_tuning`, `parse_ability_tuning`,
   `parse_foe_tunings`, `parse_projectile_tunings`, `parse_loot_tuning`, `parse_spark_tuning`,
   `parse_breakable_tunings`) and a test "combat defaults equal combat.json" (st_feel's pattern: a missing key warns, an
   unknown key / wrong type / out of range is an error, a refused file changes nothing).
2. Her step: `combat_before_body` (press withholding and release, control locks, focus start and break, the wave, the
   slam), `hold_combat`, `combat_after_body` (a dash begun puts the sweep away; facing held); tests on the real body:
   a press withheld during the wave fires after it within the buffer; the 35 % hold measured.
3. `step_combat`: the move begun on st_strike's sweep start (arch §4.3), the down strike's window (§4.4: Plant / Pogo /
   None every step), her boxes vs hurt boxes (once per swing per target), parries and reflections (+35, the 10-step
   freeze, the Ayna Dişlisi window), her hurt (knockback, lock 30, invulnerable 120, the 8-step freeze, the golden
   shell), her light out and the respawn, lamps as checkpoints (unlit-to-lit, +2 once a life, the ring, the forge lamp),
   energy, focus, the wave, the abilities (the dash's singe / burn and invulnerability through `DashView`), loot, the
   breath's link marks (§4.9), the keeper's calls (st_boss), Lokum's shell hits and gathering (from `CombatAllies`).
4. st_foes: the moth (hover, keep away, dive, pairs, ember, the lamp hunt under `moth_may_put_out`), the beetle
   (patrol, slow turn, claw snap, front armour, blocks → counter-slam, flipped), the crow (glide and circle, feathers,
   the dive, crash), elders, projectiles (move, home, floor, reflect), sparks (drop, bounce, settle, draw, gather),
   breakables; `foe_view` etc.
5. `parse_combat_layout`, `combat_view`.
6. Make these sandbox scripts pass (written to the design; adjust only wait lengths, never the expects):
   `crate_combo`, `beetle_ways_in`, `crow_parry`, `light_out`; keep `smoke` and `forge_mods` passing.

**Tests to add:** named by rule (`combat_5_2_combo_window`, `combat_5_3_pogo_bounces_off_a_crate`,
`combat_15_9_iron_first_is_a_plant_target_first_is_a_pogo`, `combat_5_5_parry_reflects_a_feather`,
`combat_15_15_relit_lamp_gives_no_second_heal`, `combat_5_1_light_out_wakes_at_the_lamp`,
`combat_15_11_airborne_hit_links_grounded_does_not`, `foes_5_6_moth_puts_a_lamp_out`,
`foes_5_6_beetle_counter_slams_after_two_blocks`, ...), a determinism test per new scenario (two runs, one digest).

**Log:**
- 2026-12-01 15:20: implemented the step, the foes, the parsers; `combat.json` gains (my sections) `her.slash_steps`,
  `foes.common.gravity / step_up`, `foes.moth.lamp_perch`, `foes.beetle.stop_range`, `foes.crow.circle_radius /
  glide_speed`, `sparks.draw_after_steps`, `breakables.bulb_swing_steps` (all `[arch]`, named in each `about`).
  Scripts: `smoke`, `forge_mods`, `beetle_ways_in`, `crow_parry`, `light_out` pass; `keeper_golge` passes with builder
  2's keeper; `crate_combo` breaks the crate and she gathers 2 sparks (trace), but its `expect sparks >= 2` reads the
  gear wallet, which waits for builder 3's `gear_add_loot`. Waits changed: `beetle_ways_in` run 40 -> 50 (the strike
  now meets the front; with 40 it whiffed), `light_out` run 90 -> 140 (she now reaches the spikes). **Deviation:**
  `crow_parry` gains a side-step and a turn (the crow's two feathers come before its dive, aimed at her: standing still
  she is hit by them, so the design's `flames == 5` could not hold with waits alone); expects unchanged.

---

## Builder 2 — st_boss + its test

**Owns:** `Core/st_boss.{h,cpp}`, `native/tests/test_boss.cpp`, `combat.json` sections `keeper_framework`, `keepers`,
`guardians`, `native/sandbox/scripts/keeper_*.txt`.

**Status:** stubs (architecture pass). Done already: `keeper_framework_defaults`, the ten identities in
`keeper_defaults` (ids, names TR/EN, health, poise, height, reward; no attacks), names, `keeper_digest`,
`append_keeper_trace`, a minimal `keeper_view`, `keeper_fight_on` / `keeper_defeated`.

**To do:**
1. `keeper_defaults()` with every attack, phase and idea number of `combat.json` (the five keepers, then the five
   guardians), `parse_keeper_framework`, `parse_keeper_defs`, and a test "keepers equal combat.json".
2. The framework: `keeper_begin` (gates rise, intro), `step_keeper` (choose an attack by phase / range / weight /
   cooldown with `KeeperState::rng`; run its beats; boxes lerped `box -> box_to` over the active beat in its facing
   frame; movement per beat; volleys on a beat's first step; tells x the phase's `tell_mult`), poise (per hit / finisher
   / wave / parry / lunge x `HitInfo::poise_mult`, drain after 300 steps at 1.5 / s), the kneel (288 steps, x1.25, no
   attacks, the bar empties; the fight asks the 10-step stagger freeze), phases (144 steps invulnerable), defeat
   (reward: `reward_cores`, `reward_sparks`; the gates sink), `keeper_take_hit`, `keeper_parried` (poise; a parried
   lunge fills it; the attack ends in its recovery), `keeper_hurt_boxes`, `keeper_reset`, `keeper_gates`,
   `keeper_view`.
3. The ideas: I's leap (to where she was at the first tell), shock waves both ways, the lunge to a wall or 10 m, phase
   2's rising orbs; II floating at `float_height` drifting over her, fire columns at her x, pogo-able embers, the dive;
   III's chime: the copy left where it stood strikes after `copy_delay_steps`, the shimmer one beat before the arrival
   `copy_behind` behind her; IV's saws from both walls along the floor, spanners to send back; V's phases and, in
   `toll_phase`, a toll every `toll_every_steps` raising `tempo_milli` by x1.08 up to 1400 (integer thousandths).
4. `native/sandbox/scripts/keeper_golge.txt` passes (it is builder 1's file today: copy it to `keeper_golge_*.txt` of
   your own and extend); one script per keeper idea.

**Tests to add:** `boss_5_7_full_poise_kneels_288_steps`, `boss_5_7_poise_drains_after_2_5_s`,
`boss_5_7_phase_change_is_invulnerable`, `boss_5_7_golge_parried_lunge_fills_poise`,
`boss_5_7_golge_double_halberd_timing`, `boss_5_7_orbs_struck_back_hit_for_3_and_2_poise`,
`boss_5_7_v_tolls_quicken_to_1_4`, `boss_no_damage_from_its_body`, determinism.

**Note:** builder 1 calls your functions from `step_combat` (arch §7 cross-calls); the stubs keep it running meanwhile.
The sandbox's `keeper <id> <x0> <x1> <home_x>` places an arena for you.

**Log:**
- 2026-12-01 (builder 2): header additions announced in "Contract changes" (`KeeperStepIn::projectiles`, `GateView::
  shown`, `keeper_attack_boxes`, `keeper_beat_length`, the diffs, view fields). `combat.json`: `keeper_framework` gains
  `turn_steps` 18, `approach_distance` 3.0, `float_rise_speed` 2.0, `fall_speed` 9.0, `flash_steps` 3 ([arch]); every
  weapon box is now a sweep `box -> box_to` whose union is the old (design) box (05:17's slash 1: 0.5..2.2 x 1.0..2.2 ->
  1.8..3.6 x 0..1.2 = 0.5..3.6 x 0..2.2; slash 2 rising: 1.2..3.4 x 0.5..1.7 -> 0.3..2.0 x 2.3..3.5 = 0.3..3.4 x
  0.5..3.5; the same for III's arrival slash and bell slam, IV's press, the guardians' swipes and slashes);
  `toll_phase` -1 for everyone but V (2); II's dive within 8 m, 108 steps at most (it must reach the floor from 3.5 m);
  IV's saw pairs 2 m apart. `st_boss.cpp`: implemented whole (defaults generated from the file, both parsers, the
  diffs, the fight, the ideas, the gates, the view); compiles clean (g++ c++17, clang++ c++20, strict flags); lint 0.
  Tests next.
- 2026-12-01 (builder 2): `native/tests/test_boss.cpp` written (37 tests: data == file, the loader reads every key and
  refuses bad data, 05:17 beat by beat and box by box, poise / kneel / drain / phases / the wait for a kneel, gates,
  her light out, no body damage, every attack of all ten walked against its data, II - V's ideas, determinism, the
  view, and the keeper scripts in the sandbox with her real body). Found and fixed on the way: a keeper whose attacks
  do not cover its approach distance stalled in Idle (it now keeps a distance one of its attacks reaches); a lunge
  reaching a gate on a step boundary ended a step late; II only climbed in its idles (it now climbs through its tells
  and blows, holding still in a recovery: after its dive that is the grounded window); the floating Kapadokya
  guardian's swipe could not reach the floor (its tell now sinks it). Scripts (mine): `keeper_golge_gates`,
  `keeper_golge_parry_lunge`, `keeper_kizil_ruzgar`, `keeper_can_golgesi`, `keeper_cark_ustasi`, `keeper_gundondu`,
  `keeper_muhafiz_saatli` (+ the architect's `keeper_golge`): all pass with builder 1's world, with and without
  `--data` (one digest). `keeper_muhafiz_saatli` could also expect `cores == 1` once st_gear's `gear_add_loot` is in.
  Run: `make combat-test FILTER=boss` (gcc20: 37 / 0).

---

## Builder 3 — st_gear + its part of the tests + gear.json

**Owns:** `Core/st_gear.{h,cpp}`, `native/tests/test_gear.cpp`, `Content/Sunturn/Data/gear.json`,
`native/sandbox/scripts/forge_*.txt`.

**Status:** stubs (architecture pass). Done already: `gear_defaults()` (every number and word, generated from the same
table as `gear.json`), `gear_mods`, `gear_shell`, `gear_owns`, `gear_wears`, `gear_grant_ability`,
`gear_has_ability`, `gear_text`, `gear_format`, names, `gear_digest`; `parse_gear`'s stub returns the defaults;
`forge_mods.txt` passes.

**To do:**
1. `parse_gear` (from the defaults; every key of gear.json; a test "gear defaults equal gear.json").
2. `gear_add_loot` (three fragments make a core), purchases with refusals (`gear_upgrade_refusal`,
   `gear_buy_upgrade`: level 3+ needs cores; `gear_charm_refusal`, `gear_buy_charm`: found charms are not sold),
   `gear_find_charm`, `gear_wear_charm` (three slots), `gear_take_off_charm`, chapter progress (`gear_set_checkpoint`,
   `gear_mark_keeper`, `gear_mark_guardian`, `gear_mark_niche`).
3. The forge's page: `forge_open`, `forge_refresh`, `forge_key` (W / S wrap, Enter buys / wears / takes off / closes,
   Esc closes); every row's name, sentence, level, price, state and the one-line reason when it cannot act; Turkish first
   (`ForgeLanguage::TurkishFirst`: "TR · EN"), English only when chosen. A test renders the page's lines.
4. The save: `gear_to_json`, `gear_from_json` (tolerant: unknown keys ignored, levels clamped, a worn charm not owned
   taken off), `gear_from_progress_text` (a missing / broken file: a fresh start, one log line),
   `gear_progress_text` (keeps every other member of the progress file); fuzz it like `test_save.cpp`.

**Tests to add:** `gear_8_1_three_fragments_make_a_core`, `gear_8_2_level_3_needs_a_core`,
`gear_8_2_max_level_refused`, `gear_8_3_three_slots`, `gear_8_3_found_charms_are_not_sold`,
`gear_8_4_round_trip`, `gear_8_4_broken_file_is_a_fresh_start`, `gear_8_4_other_members_kept`,
`gear_forge_reason_line_says_what_is_missing`.

**Log:**
- (empty)

---

## Builder 4 — st_lokum + its part of the tests

**Owns:** `Core/st_lokum.{h,cpp}`, `native/tests/test_lokum.cpp`, `combat.json` section `lokum`,
`native/sandbox/scripts/lokum_*.txt`.

**Status:** stubs (architecture pass). Done already: `lokum_defaults` (with REWORK 15.13's candle hour 18:30 and ground
lamps), `init_lokum`, `place_lokum`, `lokum_shell_top`, `lokum_holding_plate`, `hold_lokum`, a minimal
`lokum_allies`, names, trace, `lokum_digest`; `parse_lokum`'s stub returns the defaults.

**To do:**
1. `parse_lokum` (the `lokum` member of combat.json only, its `candle_hour` "HH:MM" into `candle_hour_min`; a test
   "Lokum defaults equal combat.json").
2. `step_lokum`: follow 2 - 6 m behind at his walk, hurry beyond `hurry_from` (5 m/s), the hidden catch-up (out of the
   view `[view_x0, view_x1]` and more than 16 m behind: placed `catch_up_offset` behind her, out of view when it can be,
   at her next stop; never seen teleporting); walking on the terrain (`terrain_floor_below`, `terrain_sweep_x` with
   `TerrainUser::Lokum`; the highest floor is NOT his: the floor under his own feet, code map surprise 11).
3. The springboard: her feet coming down onto his shell's top from above faster than 2 m/s → `out.springboard`
   (st_combat bounces her 2.6 m through `CombatAllies::springboard_bounce`); his shell's top as a pogo target
   (`CombatAllies::shell_pogo`, `shell_top`). He is never a living target (REWORK 15.13).
4. Q: within 12 m: withdraw 24 steps, then the slide (12.5 m/s from where he is, in her facing, up to 12 m or a wall:
   `TerrainUser::Shell`), the hit box in `CombatAllies` (`shell_active`, `shell_box`, `shell_slide` id, damage and poise
   from `ShellStats`), ground lamps it passes (ports at 0.45 m) lit with his candle (`apply_meeting`; append only a
   `Kindle` event on the port to the step's strike events), buttons pressed, a weight plate stops it (`OnPlate`,
   `plates_changed`) until Q; cooldown `ShellStats::cooldown_steps`.
5. Gathering (`CombatAllies::gather` when no foe within 3 m of him; radius 6 m or `ShellStats::gather_radius`), the
   golden shell (`golden_ready` when `golden_left == 0`; `lokum_after_combat` starts `shield_steps` when
   `CombatOut::golden_used`), `lokum_view`.
6. `native/sandbox/scripts/lokum_shell.txt` passes once builder 1 applies the flip (copy it to a `lokum_*.txt` of your
   own and extend: the springboard, a plate, the golden shell).

**Tests to add:** `lokum_9_follows_2_to_6_m_behind`, `lokum_9_hurries_when_far`, `lokum_9_never_seen_teleporting`,
`lokum_9_springboard_needs_2_m_s`, `lokum_9_shell_slides_12_m_or_to_a_wall`, `lokum_9_plate_holds_until_q`,
`lokum_15_13_ground_lamp_takes_his_candle_hour`, `lokum_9_gathers_only_without_foes_near`,
`lokum_9_golden_shell_cooldown`.

**Log:**
- (empty)

---

## Verification (architecture pass, 2026-12-01)

- New core files: `g++ -std=c++17` and `clang++ -std=c++20` with the Makefile's flags, `-fsyntax-only`: clean.
- `make headers`: 50 core headers compile on their own (clang++ -std=c++20 -stdlib=libc++).
- `python3 native/lint_core.py Sunturn/Source/Sunturn/Core`: 0 findings.
- `make combat-test` after the §15 adaptation: gcc17 36 tests 0 failed, gcc20 36 / 0, clang20 36 / 0, asan
  (clang ASan + UBSan) 36 / 0.
- `build/st_combat_sandbox`: `smoke.txt` passes with and without `--data ../Sunturn/Content/Sunturn/Data` (digest
  `7f7f36aef93c4929` both ways, 242 steps); `forge_mods.txt` passes; `crate_combo`, `beetle_ways_in`, `crow_parry`,
  `light_out`, `keeper_golge`, `lokum_shell` fail as expected (stubs): they are the builders' targets.
- Not run: the full `make test` (39 known red movement tests, another pass) and `native/demo` (does not compile yet,
  another agent); nothing Unreal-side.
