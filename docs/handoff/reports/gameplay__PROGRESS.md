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


- 2026-12-01 evening, builders 3 and 4 (the finishing pass after the usage limit; additions unless said):
  - `st_gear.h`: `GearRefusal` gains `NeedBoth`, `NotAtForge`; `GearTexts` gains `price_one_core`, `next_staff`,
    `next_vessel`, `next_shell`, `why_need_both`, `why_owned`, `why_not_at_forge`; `ForgeRow` gains `next`; new
    `gear_tuning_diff`, `gear_line_levels`, `gear_refusal_text`, `gear_number`, `gear_roman`, `forge_action_name`,
    `gear_record_text`, `gear_from_record_text`, `gear_equal`. `ForgePlace::Book` is now the book's gear page away
    from a forge (read-only); the forge itself is `Townsperson` or `Lamp`.
  - `st_lokum.h`: `LokumTuning` gains `step_up`, `gravity`, `lost_fall_speed`, `walk_stride` (`view_margin` now counts
    beyond the view's edge); `LokumState` gains `prev_feet`, `walked`, `shell_blocked`, `shell_hits`, `golden_pending`;
    `LokumOut` gains `gather`; new `lokum_tuning_diff`, `lokum_candle`, `add_ground_lamp`, `lokum_out_of_view`. No
    signature another builder calls changed; `LokumStepIn::body_tuning` is now required (her box: the springboard).
  - `st_combat.cpp` (builder 1's, behaviour): a larger vessel's new flames come lit; one bounce a step (the springboard
    not on a step her pogo bounced her). The sandbox (builder 1's): commands, expects and accessors listed under
    "Builders 3 and 4: what else changed". `test_combat.cpp`: the 15.9 test's heights.
  - `st_boss.cpp`, combat.json `keepers` (builder 2's): 05:17 Gölge Bekçisi's health 300 (the play check);
    `test_boss.cpp`: its mechanics tests at the design's 20.
- 2026-12-01 night, the combat-balance engineer (the balance pass; additions unless said):
  - `st_combat.h`: `HerTuning::parry_window_steps` (8, combat.json `her`); `CombatWorld::foe_blow_met`,
    `keeper_blow_met`, `copy_blow_met` (the blow each attacker holds that has already reached her; folded into
    `combat_digest`, cleared by `combat_reset_after_light_out`); the pure helper `her_parry_age`.
  - `st_combat.cpp` (behaviour): the parry of section 6 is the timing rule of "Balance with the owner's numbers" below;
    projectiles are still struck back by her box as before.
  - `st_boss.h` / `st_boss.cpp` / combat.json (data and comments only): `KeeperFramework` poise and idle defaults, 05:17
    Gölge Bekçisi back at 20 and its beats, the recoveries of III - V and the guardians, V's lunge no longer fills the bar.
  - The sandbox: `feedback()`, `dash_left()`, `dash_dir()` accessors and the `keeper_poise` expect; the play check
    `native/sandbox/st_play_check.cpp` (`make play-check`) and `native/sandbox/play_check.py`.
  - Tests: `test_combat.cpp` gains three parry tests (5.5); `test_boss.cpp`'s numbers follow the data; five keeper
    scripts re-timed for the timing rule (`keeper_golge`, `_parry_lunge`, `keeper_can_golgesi`, `keeper_cark_ustasi`,
    `keeper_gundondu`), `keeper_muhafiz_saatli`'s check reads the health.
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

**Status (2026-12-01, evening): done.** `st_gear.cpp` no longer says STUB. Done by the engineer who finished builders 3
and 4 after the usage limit stopped them (one session, both sections).

- **The data.** `parse_gear` reads every key of gear.json from the defaults (`TuningReader`; a missing key warns and keeps
  its default; an unknown key, a wrong type, a value out of range, a level 1 that is not free, a line with the wrong
  number of levels, a found charm with a price or a bought one without, a text that is not `[tr, en]` are errors and
  nothing is applied). A charm's effect keys are optional (left out: the compiled value, with a warning when that is not
  the neutral one). `gear_tuning_diff` compares two tunings field by field and word by word (the defaults-equal-file test).
- **What she gathers (8.1).** `gear_add_loot`: sparks, cores, fragments (every `fragments_per_core` = 3 make a core),
  never negative, capped at 999 999 999.
- **The forge (8.2) and the charms (8.3).** Every price of the three lines and its refusal (`MaxLevel`, `NeedSparks`,
  `NeedCores`, `NeedBoth`); charms bought (120 / 150 / 90) or found (II, III, IV: `FoundOnly`), owned once (`Owned`),
  worn in the data's slots (3: `SlotsFull`, `NotOwned`), taken off; `gear_mods` now counts a worn charm only when it is
  owned and only once; the abilities; chapter progress (checkpoint, keeper, guardian, niches).
- **The forge's page as a text model.** `forge_open / forge_refresh / forge_key`: ten rows (three lines, six charms,
  Close), W/S wrapping, Enter buys a level, buys a charm (and puts it on when a slot is free), wears or takes off, closes
  on Close; Esc closes; a closed page does nothing. Each row: name, sentence, level, price, **what the next level brings**
  (a line nobody asked for: "Sonraki seviye: vuruş 1,9, erim +0,3 m · Next level: damage 1.9, reach +0.3 m"), the state
  of a charm, and the one-line reason when it cannot act (`gear_refusal_text`, e.g. "Kıvılcım yetmiyor: 60 gerekli, 0
  var. · Not enough sparks: 60 needed, you have 0."). Turkish first ("TR · EN"), English alone when chosen; numbers with
  a decimal comma in Turkish (`gear_number`, locale-free); chapters as Roman numerals ("II. bölümde bulunur"). The book's
  gear page away from a forge (`ForgePlace::Book`) only shows: every change is refused with "Bunu yalnız atölyede
  yapabilirsin ..." (8.3: charms change at the forge).
- **Kept between sittings (8.4).** `gear_to_json / gear_from_json` (tolerant: unknown keys ignored, broken values
  defaulted with a warning each, levels clamped, a charm worn but not owned or worn twice taken off, niches deduplicated),
  `gear_from_progress_text` (missing, empty, broken, not an object or no "gear": a fresh start in exactly one log line),
  `gear_progress_text` (the progress file the shell writes today — `last_chapter`, `completed_mask`, `memories_mask`,
  `finale_seen`, `best_sec`, Shell/SunturnProbeDemo.cpp `SaveFeelProgress` — with "gear" set and every other member kept
  in its order). A replay never reads or writes the file: `gear_record_text / gear_from_record_text` give the one line of
  gear a combat record names (REWORK 1.3, 15.33) for the integration's record header. `gear_equal`, `gear_digest`.

**gear.json** (mine): the texts grow by `price_one_core` (English "1 core"), `next_staff / next_vessel / next_shell`,
`why_need_both`, `why_owned`, `why_not_at_forge`; the English wallet line reads "Sparks 60, cores 1, fragments 2/3" and
both languages separate a line's parts with commas or semicolons so that " · " only ever joins the two languages; the
help line names the mouse ("W/S: seç; Enter ya da sol tık: al, tak ya da çıkar; Esc ya da sağ tık: kapat"); every
"Üç yuva" became "Bütün yuvalar" (the slot count is data). Numbers unchanged.

**Tests (test_gear.cpp, 26):** the design's numbers; defaults equal the file (no warnings) and the diff sees a changed
number, price, flame, word and effect; 21 kinds of bad data each refused with nothing applied; a missing key warns and
keeps its default; three fragments make a core (and four with the data's 4); **every price of every line one spark and
one core short, both short, exact, and at the top**; every level's damage, reach, flames, focus, shell damage, poise,
cooldown and shield; **every charm alone is exactly its effect and nothing else**; the three slots (and two from the
data); found charms not sold, bought ones cost their price; abilities and chapter progress; the digest sees every
field; the page's lines in both languages and in English (exact strings); selection, buying, wearing, taking off,
refusals, closing; the book's page refuses; the round trip (and 300 random gears); other members kept in order and the
gear replaced in place; ten broken files are each a fresh start in one log line; unknown and broken values tolerated
with each warning said; a 1500-round corruption fuzz never crashes and always writes back what it read (ASan clean); the
forge scripts pass, repeat and equal their data.

**Scripts:** `forge_buy.txt` (every line's first price, `need_both`, `need_cores`, three fragments make a core, level
3, a charm bought then worn, a found charm not sold and not wearable until found), `forge_page.txt` (the page used with
W/S/Enter/Esc at a lamp; the book's page refuses), `forge_loot.txt` (an elder moth marked with a fragment: one fragment
at once, its 12 sparks gathered by walking over them, three fragments a core, the forge takes them). `forge_mods.txt`
(the architect's) and `crate_combo.txt` (builder 1's, waiting on `gear_add_loot`) pass.

**Log:**
- 2026-12-01 evening: implemented as above. Contract changes listed above (all additions). Readings where the design is
  silent: a bought charm is put on at once when a slot is free (one Enter: "buy or wear"); a larger vessel comes with its
  new flame lit (st_combat, see below); the book away from a forge is read-only; when both sparks and cores are short the
  reason names both.

---

## Builder 4 — st_lokum + its part of the tests

**Owns:** `Core/st_lokum.{h,cpp}`, `native/tests/test_lokum.cpp`, `combat.json` section `lokum`,
`native/sandbox/scripts/lokum_*.txt`.

**Status (2026-12-01, evening): done.** `st_lokum.cpp` no longer says STUB.

- **Data.** `parse_lokum` reads the `lokum` member of combat.json (`TuningReader`; `candle_hour` "HH:MM"; follow_near <=
  follow_far <= hurry_from; boxes with a height), `lokum_tuning_diff`, `lokum_candle` (the chapter's lokum_hour or the
  tuning's 18:30, kindled 0: the oldest flame), `add_ground_lamp` (REWORK 15.13: a lamp and one port 0.45 m up).
- **Following (9).** He waits while she is within 6 m of him, walks at 1.1 m/s until 2 m from her beyond it, hurries at
  5 m/s beyond 9 m until he is within 6 m; he keeps to his side of her and faces her; he walks on the floor under his
  own feet (steps of 0.2 m, walls stop him, off an edge he falls; a fall with no floor below: lost, hidden).
- **The never-seen catch-up.** Out of the camera's view (his shell `view_margin` beyond its edge) and more than 16 m
  from her: Hidden (not drawn, no springboard, no gathering, Q does nothing). At her next stop (grounded and slower than
  0.5 m/s for 30 steps) he is placed behind her on her floor: just out of view when a clear floor leads from there to her
  (then he hurries in: a placement is never seen), else 3 m behind her, else at her feet.
- **The springboard.** Her feet came down through his shell's top this step from above it, airborne, falling faster than
  2 m/s, her box over his: `out.springboard` → the fight bounces her 2.6 m and gives back the double jump (and the air
  dash, the sandbox's stand-in). A pogo on his shell (the fight's `shell_pogo`, `shell_top`) bounces the same 2.6 m.
- **Q, the shell.** Within 12 m, grounded, cooldown over: he withdraws 24 steps, then the shell slides from where he is
  in her facing at the press at 12.5 m/s, along its floor, up to 12 m or a wall (a lokum-only barrier stops it too); its
  hit box is swept over the step (`CombatAllies::shell_box`, a new slide id each time: each foe once a slide); the fight
  flips beetles and hits foes and the keeper by the shell's level (2 / 3 / 4 / 5, poise 3 - 6) and gives +10 energy a
  hit. An **unlit** ground lamp it passes takes his candle's hour through the meeting rule (a lamp that refuses the hour
  stays dark, a lit one keeps its own, a lamp post's high port is not his); the Kindle on the port is appended to the
  step's strike events, so the fight saves her checkpoint (+2 flames once a life). Buttons it passes are pressed. On a
  weight plate it stops on its middle and he stays, holding it (`plates_changed`, `lokum_holding_plate`) however far she
  goes, until Q calls him back from anywhere. A stopped shell: he comes out in 24 steps. Cooldown by level 2.8 / 2.3 /
  1.9 / 1.5 s from the press.
- **Gathering.** While he is out of his shell (Follow, Hurry, Wait, on a plate) and no live foe (or a fighting keeper)
  is within 3 m of him: sparks within 6 m (14 m with the magnet) are drawn to him.
- **The golden shell.** Ready (`golden_ready`) whenever its cooldown is over, wherever he is (hidden too: it is his, not
  his presence); the fight stops the blow; `lokum_after_combat` starts 25 / 22 / 19 / 16 s by level; GoldenUsed after the
  gold flash's freeze, GoldenReady when it is over. He is never harmed and never a living target (15.13).
- `lokum_view` (withdraw 0 .. 1, walk phase, the candle's trail in the slide, the gold flash, visible), trace, digest.

**combat.json "lokum"** gains `step_up` 0.2, `gravity` 30, `lost_fall_speed` 60, `walk_stride` 0.36 (all [arch], named in
its about); `view_margin` now reads "beyond the view's edge".

**Tests (test_lokum.cpp, 21):** the design's numbers and the candle; defaults equal the file; bad data refused with
nothing applied, a changed hour read, a missing key warned; placing; Q kept over a hit-stop; following at 1.1 m/s to 2 m
and waiting within 6 m, on her other side after she passes him; hurrying at 5 m/s until 6 m; **the never-seen catch-up
over 1700 steps of her running (one placement, he was hidden before it and is out of the camera's view after it, then he
walks in to 2 - 6 m)**; the catch-up 3 m behind her when a wall bars the way in, and from her right when she faces left;
the springboard (2.6 m, the double jump back), no bounce from a slow hop or a landing beside him; a pogo on his shell
bounces 2.6 m, not 1.25; the shell's withdraw (24 steps), speed, 12 m in 116 steps, a wall, Q in the cooldown and beyond
12 m, her facing left; the cooldown and the hit by each of the four levels, a beetle flipped, +10 energy, once a slide; a
button, a plate held on its middle, the door open while held and shut when Q calls him back from 14 m off, a bridge
there only while held; ground lamps (lit 18:30, refused, a lit one kept, a lamp post not his, her checkpoint, his
candle unchanged, the chapter's hour, an unlit candle lights nothing); gathering within 6 m, not at 7, 14 m with the
magnet, not with a foe within 3 m, not in his shell; the golden shell at levels 1 and 4 (stopped, 3000 / 1920 steps, the
next blow not stopped, ready again); never a living target; the view; the seven scripts pass, repeat and equal their data.

**Scripts:** `lokum_shell.txt` (the architect's: the wait is 120 steps, it was 60 — 24 to withdraw and 73 to slide the
7.6 m to the beetle at the design's numbers; the expect is unchanged, an energy expect added), `lokum_springboard.txt`,
`lokum_plate.txt`, `lokum_lamp.txt`, `lokum_follow.txt` (hidden, caught up out of view, walks in), `lokum_golden.txt`,
`lokum_gather.txt`.

**Log:**
- 2026-12-01 evening: implemented as above (readings in st_lokum.h's header comment). Requests for the integration:
  pass the camera's view at the play plane as `LokumStepIn::view_x0 / view_x1` (else he is never hidden); on
  `plates_changed` collapse or restore each plate's door or bridge segments (REWORK 15.25; the sandbox's `apply_plates`
  is the pattern); place ground lamps with `add_ground_lamp`; build his candle with `lokum_candle(tuning, chapter's
  lokum_hour)`.

---

## Builders 3 and 4: what else changed (the finishing pass, 2026-12-01 evening)

- **The one red test (`combat_15_9_the_window_is_asked_every_step_and_ends_with_the_plants`).** The code was right
  against ruling 15.9: on every step of st_strike's plant window (the press and 31 more) `step_combat` asks
  `down_strike_now`, iron first, a pogo target from the pogo's startup on, and the window ends with neither. The test
  was wrong: it lifted her to a fixed 3.2 m, and with the v1.0 body's apex hang (gravity x 0.42 while |vy| < 2.4 m/s)
  she falls only 0.6 m in the whole window, so the crate never came into the 1.4 m box. The test now places the crate
  from the body's own fall (it comes into the box on the 24th step: the bounce is on that step) and its "late" case four
  steps after the window (no bounce, the strike idle).
- **st_combat.cpp (builder 1's, two lines):** a larger vessel comes with its new flames lit (a vessel bought at the
  forge gives its flame at once; a smaller one keeps what fits); the springboard does not bounce her a second time on a
  step her pogo already bounced her off his shell.
- **The sandbox (builder 1's, additions):** `door`, `bridge` (an id -> segment table, collapsed never erased), `button`,
  `groundlamp`, `view`, and the gear at any time: `wallet`, `loot`, `buy`, `find`, `wear` (st_gear's rule), `takeoff`,
  `forge`, `forgekey`; expects `fragments level:<line> owned:<c> worn:<c> refusal forge_open forge_selected forge_action
  reach_add focus_steps parry_window spark_mult poise_mult dash_cooldown lokum_y lokum_visible lokum_cooldown
  lokum_golden lokum_sparks plate_held:<i> button:<i> door_open:<i> lamp_hour:<i>`; `lokum <x>` lights his candle with
  combat.json's 18:30 (REWORK 15.13; `candle off` for none); `charm` wears through st_gear; the digest folds Lokum's
  plates, buttons and gathered sparks (only where there is a Lokum or a plate: the other scripts' digests are unchanged).
- **05:17 Gölge Bekçisi's health 20 -> 300** (combat.json and st_boss.cpp `keeper_defaults`, the reason in
  `keeper_framework.about`): the play check below. test_boss.cpp's mechanics tests run at the design's 20
  (`boss_test::at_design_health`), its table expects 300; `keeper_golge_parry_lunge.txt` expects `keeper_health < 297`
  (3 health gone, as `< 17` said at 20); `keeper_muhafiz_saatli.txt` also expects the guardian's core in the wallet.

## Play check (05:17 Gölge Bekçisi, 2026-12-01 evening)

*Superseded by "Balance with the owner's numbers" below: the director kept the owner's 20; 05:17 has 20 again and the
causes found here are fixed there (the parry's timing, the lunge's poise, the windows).*

A reactive player (`/tmp/play_check/bot.cpp`, built against the gcc20 core and sandbox objects) reads each step what a
player sees (the keeper's beat and pose, the projectiles, her state) and chooses the keys; it writes the keys it played
as a sandbox script, and `build/st_combat_sandbox /tmp/play_check/<player>_<seed>.txt` replays the same fight (same
digest, with and without `--data`). Arena 0 - 40, gates at 6 and 34, keeper home 28, staff 1, vessel 1 (five flames),
shell 1, no charms, no abilities.
- **competent**: dashes through the keeper on the first halberd slash (16 steps before it), stands 4.3 m off and
  strikes three or four steps before the rising slash (a parry), stands 6 m off for the lunge and strikes as its box
  comes within reach (a parry: it kneels), runs 3.4 m from the leap's landing and jumps each shock wave, strikes the
  orbs back (the up-slash for one coming from above), punishes recoveries and kneels with combos and the sun-crescent
  wave, heals with focus when it can.
- **naive**: walks up to the keeper and presses the strike whenever it can.

| keeper health | competent (8 seeds) | naive (8 seeds) |
|---|---|---|
| 20 (the design) | wins in 8.7 - 11.2 s, never hurt; one parried lunge's kneel takes 13.5 - 18.75 of its 20 | **wins** in 7.4 - 8.4 s, hurt once or twice (her strikes meet nearly every halberd slash: parries; hits and parries fill the poise) |
| 300 (now) | wins in 67.2 - 73.9 s (median 70.8), hurt 0 - 3 times, her light never out; 10 - 13 parries, 11 - 12 kneels; damage strike 111 - 130, waves 150 - 166, orbs sent back 3 - 38 | loses in 24.9 - 33.3 s, the keeper at 164 - 206 of 300 |

Why the design's numbers miss: about 85 % of the damage is dealt in kneels (2.4 s at x1.25, combos and the waves the
hits' energy pays for: +14 a hit, a wave 2.5 x for 33), and the lunge's parry fills the poise at once. Only the keeper's
health was changed (no structure, no shared number). Not measured: keepers II - V and the guardians (their healths are
probably short by the same economy: a play check each before they ship); a human will be slower than this player.

---

## Balance with the owner's numbers (the combat-balance engineer, 2026-12-01 night)

The director's order: keep the owner's numbers (keepers 20 / 26 / 32 / 38 / 50, the 2.4 s kneel at x1.25, the parry's
+35 energy, the staff 1.0 ... 3.2, five flames) and fix the causes the play check found, then measure every keeper and
guardian. Keeper I's 300 is gone: 20 again in combat.json, the compiled defaults, the tests and the scripts.

**The rules changed.**
- **The parry is timing, not pressing often (REWORK 5.5, in st_combat.cpp section 6, the window in combat.json
  `her.parry_window_steps`).** In 5.5's words: *a strike meets a blow only on the step the blow first reaches her body,
  and only if her strike's box meets it there, is still out (its active steps, or Ayna Dişlisi's four more) and came out
  at most 8 steps before (12 with Ayna Dişlisi). A strike pressed too early (in its recovery) or too late (after the blow
  has reached her: it hurt her, or found her invulnerable) does not meet it, and that blow can no longer be met; a blow
  that never reaches her body is not met at all (she was out of its reach). Projectiles are struck back by her box as
  before.* With her 6 active steps the window that binds is her strike's: a press meets a blow in 6 of the steps before
  it lands (10 with Ayna Dişlisi). Under the old rule any overlap of her active box with an active blow was a parry, so
  pressing often met nearly every 14-step halberd slash, and a strike made while invulnerable met the blow that had just
  hurt her.
- **A parried lunge gives a large poise, not the whole bar:** 05:17's lunge (and V's, which borrows it)
  `parry_fills_poise` false: the lunge's own 8 (`poise_per_parry_lunge`, of 05:17's 10). A kneel needs a parry plus hits.
- One thing to know when reading fights: a lunging keeper's body comes within her reach before its blade reaches her
  body, so a strike timed for the lunge first hits the keeper (1 health, 0.25 poise), then meets the blade (the parry).

**Numbers changed (data; the compiled defaults equal the file).** Before -> after, with what each was for.
| where | number | before | after | why |
|---|---|---:|---:|---|
| her | parry_window_steps (new) | - | 8 | the rule above |
| keeper_framework | poise_per_hit / finisher / wave | 1 / 2 / 2 | 0.25 / 0.5 / 0.5 | spammers knelt keepers with hits alone |
| keeper_framework | poise_per_parry | 6 | 4 | two halberd parries knelt 05:17 (12 of 10) |
| keeper_framework | poise_drain_delay_steps | 300 | 240 | sloppy play loses the bar sooner |
| keeper_framework | idle_lo / idle_hi_steps ([arch]) | 30 / 72 | 6 / 18 | the idle was a free window |
| 05:17 | health | 300 | 20 | the owner's |
| 05:17 | double_halberd weight; tell; pause; recovery | 3; 66; 48; 108 | 2; 42; 30; 24 | windows (a spammer hit through the tell and the pause) |
| 05:17 | leap_crack weight; range; tell; height; recovery | 2; 3-30; 54; 3.0; 132 | 4; 0-30; 42; 5.5; 24 | it leaps at any distance (a heavy landing on whoever stands still); out of reach sooner in the air |
| 05:17 | lunge recovery; parry_fills_poise | 144; true | 30; false | the second rule |
| 05:17 | shadow_orbs recovery | 96 | 24 | window |
| III | chime_arrival / bell_slam / ring_wave recovery | 96 / 100 / 90 | 42 / 42 / 42 | punish windows |
| IV | saw_wheels / spanner_throw / gear_press / saw_pairs recovery | 60 / 72 / 120 / 60 | 36 / 36 / 48 / 36 | punish windows |
| V | halberd / lunge / columns / chime / orbs recovery; lunge fills | 108 / 144 / 90 / 96 / 96; true | 36 / 42 / 42 / 42 / 36; false | windows; the second rule |
| guardians | every recovery (swipe 72, hop 90, ember 72, columns 90, chime 96, ring 90, saws 72, spanner 72, press 110, slash 90, lunge 144, orbs 96) | as listed | 36 - 42 | punish windows |
Not changed: II's recoveries (90 / 72 / 120: its floating body is reached in them; at 48 / 42 / 60 the competent player
lost all 8 fights), every tell but 05:17's halberd and leap, every blow, box and damage, her strikes, the energy (+14 a
hit, the wave's 33: they are the owner's order too, and the waves were 0 - 9 % of the damage at these healths).

**How it was measured.** `native/sandbox/st_play_check.cpp` (`make play-check`), `native/sandbox/play_check.py`: each
fight on the sandbox with her real body and strike, written as a sandbox script that replays to the same digest (all 240
fights of the table: replays ok; 60 checked also with `--data`: same digests). Gear by chapter: keeper or guardian n at
staff n, vessel min(n, 4), shell 1, no charms; keepers in a 28 m arena, guardians in 18 m; 8 seeds each.
- *competent* ("steady"): reads an attack once it has been under way a human's reaction (16 - 28 steps, drawn per
  attack) and knows it from then on (it steps a copy of the keeper ahead), never what comes next; parries each parryable
  blow that reaches it, aiming its strike to be 2 steps old when the blow lands, with an error drawn per blow (normal,
  sigma 2 steps: about 85 % land); dodges the rest by trying standing, running, jumping and dashing in her real body;
  strikes back reflectable projectiles; punishes only in recoveries, the idle and kneels, and only when it will be free
  again before the next blow; pours combos and waves into a kneel; heals with focus when no blow can come for its length;
  jumps and up-slashes at a floating keeper. `--greedy` also strikes into tells it can prove safe.
- *naive*: walks up and presses the strike whenever her strike is free (the old bot's naive). *masher*: presses it on
  every step (a hammered button: presses are buffered and chain the combo).

**Fight lengths (seconds from the gates rising; "lost" = her light went out).** Before = the old rule and the old data
with 05:17 at 20 (measured with the same bot on commit 10e1c6e's code); after = now.
| fight (staff, vessel) | competent before | competent after | naive before | naive after | masher before | masher after |
|---|---|---|---|---|---|---|
| I 05:17 Gölge Bekçisi (1, 1) | won 8/8, 5.4-8.5 (5.8) | won 8/8, 6.8-13.8 (11.2), flames lost 0.8 | won 8/8, 7.0-8.4 | won 2/8 (lost 6/8 at 6.6-10.8) | won 8/8, 5.8-6.5 | won 6/8 |
| II Kızıl Rüzgâr (2, 2) | won 8/8, 26.5-95.4 (45.4) | won 8/8, 38.5-93.7 (50.6), flames lost 2.4 | lost 8/8 | lost 8/8 | lost 8/8 | lost 8/8 |
| III Çan Gölgesi (3, 3) | won 8/8, 4.8-5.2 (5.0) | won 8/8, 4.9-11.9 (8.2), 0.2 | won 8/8, 6.0-7.5 | won 8/8, 7.6-8.5 | won 8/8 | won 8/8 |
| IV Çark Ustası (4, 4) | won 8/8, 6.7-18.0 (8.3) | won 7/8, 9.7-52.7 (42.2), 3.8 | won 8/8, 7.0-8.5 | won 8/8, 7.8-8.8 | won 8/8 | won 8/8 |
| V Gündöndü'nün Gölgesi (5, 4) | won 8/8, 4.7-7.5 (5.0) | won 8/8, 8.6-12.6 (10.1), 0.6 | won 8/8, 5.8-6.0 | won 8/8, 8.8-9.1 | won 8/8 | won 8/8 |
| g. Saatli (1, 1) | won, 3.7-4.2 | won, 4.7-5.8 (5.8), 0.0 | won, 3.9-4.5 | won, 4.4-5.2 | won | won |
| g. Kapadokya (2, 2) | won, 3.6-8.0 | won, 8.2-71.8 (26.1), 1.2 | won, 3.6-4.2 | won, 4.5-5.5 | won | won |
| g. Kyoto (3, 3) | won, 3.1-4.6 | won, 4.1-9.4 (5.1), 0.1 | won, 3.4-4.0 | won, 3.7-4.2 | won | won |
| g. Prag (4, 4) | won, 3.0-3.3 | won, 3.5-7.2 (5.1), 0.0 | won, 3.1-3.6 | won, 3.1-3.6 | won | won |
| g. Kuzey (5, 4) | won, 3.7-4.3 | won, 4.2-7.5 (4.5), 0.5 | won, 4.2-4.7 | won, 4.6-5.4 | won | won |
Medians in brackets; "flames lost" = flames the competent player lost per fight on average. Accidental parries in 8
fights, naive / masher: against 05:17 5 / 5 before, 1 / 1 after; against V 8 / 8 before, 3 / 3 after. Kneel share of the damage, competent, 05:17: 82 %
before, 25 % after. With the old data and only the new rule (05:17 at 20): the spammers' parries go to 0, they still win
in 7 s by chip. A weaker competent player (sigma 3) takes 05:17 in 7.8-17.3 s (13.1), losing 1.1 flames; the greedy one
in 5.8-14.4 s.

**What the numbers say, and what is still weak.** The targets (05:17 60 - 120 s with 1 - 3 flames lost and the spammer
losing; II - V 60 - 150 s; guardians 30 - 60 s) are not reached with data alone, and cannot be at these healths: her
staff deals about 6.7 health a second while she can hit (a three-hit combo, 3.5, every 0.53 s at level 1; x1.4 ... x3.2
later), so 05:17's 20 is three seconds of hitting, and a keeper is hittable in every tell, idle and recovery it has.
The chip a disciplined player takes in the first 0.2 s of each tell (before it is read) and in 0.2 s recoveries already
ends 05:17 in about 11 s; one kneel (2.4 s x1.25) is 12 - 17 health at staff 1, 75 % of it. The staff grows faster than
the healths (x3.2 against x2.5), so III - V and every guardian are shorter still; II alone is long, because its body
floats out of reach. Measured alternatives for the director (not applied: they change the owner's numbers or the
design's structure):
- 05:17 at 120 / 160 health with this pass's data: the competent player wins in 38-53 s / 57-67 s (losing 2.1 / 3.1
  flames, healing 0.9 / 1.6 times); the naive and the masher lose 8/8 (they deal 16 - 24 before their light goes out).
  The spammers' damage before they fall (16 - 24) is why 20 sits on the edge for them.
- A guard rule (a keeper takes x0.25 outside its kneel, the kneel's damage as now; emulated with the staff x0.25 and the
  kneel x5): 05:17 8-25 s (the masher loses 6/8), III 6-14 s, V 9-21 s, the Kyoto guardian 7-16 s - the kneel then
  carries 55 - 75 % and still ends each fight early; it would need a smaller kneel or more health as well.
- Remaining weak points: the masher still wins 05:17 6 times in 8 and every later fight; III - V and the guardians end
  in 4 - 12 s for the competent player (IV 42 s: its saws, with one loss in 8); keeper I's tells are now 0.35 s for the
  halberd and the leap (the design's 0.55 / 0.45 s) - fast for a human; the bot's dodges are exact once an attack is
  read (a human's would not be), so a human loses more flames than the table says; II - V's own ideas were not tuned
  beyond their recoveries.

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

## Verification (builders 3 and 4, 2026-12-01 evening)

Run in `/home/user/wt/combat/native` (2 jobs, `nice -n 10`):
- `make combat-test CONFIG=<c>` for gcc20, gcc17, clang20, asan (clang ASan + UBSan), clang17 and libcxx: **144 tests,
  0 failed** in each (30 combat, 30 foes, 37 boss, 26 gear, 21 lokum). Before this pass: 106 tests, 1 failed.
- `make headers`: 50 core headers compile on their own. `python3 lint_core.py ../Sunturn/Source/Sunturn/Core`: 96
  files, 0 findings. No `STUB` left in st_gear or st_lokum.
- `build/st_combat_sandbox sandbox/scripts/<s>.txt`: all 24 scripts pass (exit 0); each run twice gives one digest, and
  with `--data ../Sunturn/Content/Sunturn/Data` the same digest (the files equal the compiled defaults). The sandbox's
  additions leave the digest of a script without a Lokum or a plate as it was; `crate_combo`'s moved with the wallet
  (`gear_add_loot`, it passes now) and the three of 05:17 Gölge Bekçisi with its health; `lokum_shell` passes with its
  wait at 120.
- The play check's 16 scripts (`/tmp/play_check/<competent|naive>_<1-8>.txt`, regenerated by `sh /tmp/play_check/run.sh`)
  replay to the reactive player's own digests; the defaults-equal-file tests fail when a price, a word or one of Lokum's
  numbers is changed in a copy of the data (checked by hand with `ST_DATA_DIR`).
- Not run: the full `make test` (the movement pass's known red tests), `native/demo` (the lab: not touched), anything
  Unreal-side. The working copy's backup loop committed snapshots ("wip: pass Gameplay (snapshot n)") during the pass;
  no git command was run by this pass.

## Verification (the balance pass, 2026-12-01 night)

Run in `/home/user/wt/combat/native` (2 jobs, `nice -n 10`):
- `make combat-test CONFIG=<c>` for gcc20, gcc17, clang20, clang17, asan (clang ASan + UBSan) and libcxx: **147 tests,
  0 failed** in each (144 before, plus the three 5.5 parry tests). `make headers`: 50 core headers compile on their
  own. `python3 lint_core.py ../Sunturn/Source/Sunturn/Core`: 96 files, 0 findings.
- `build/st_combat_sandbox sandbox/scripts/<s>.txt`: all 24 scripts pass; each run twice gives one digest, and with
  `--data ../Sunturn/Content/Sunturn/Data` the same digest.
- `make play-check && python3 sandbox/play_check.py --seeds 8 --scripts <dir>`: the table of "Balance with the owner's
  numbers"; every one of its 240 fights written as a script replays to the player's own digest (60 of them also checked
  with `--data`: the same digests). The "before" column: the same bot built against commit `10e1c6e`'s code and data
  (05:17 set to 20 in a copy of its combat.json).
- Not run: the full `make test` (the movement pass's known red tests), `native/demo`, anything Unreal-side. No
  state-changing git command was run by this pass (the backup loop's "wip" snapshots are the director's).
