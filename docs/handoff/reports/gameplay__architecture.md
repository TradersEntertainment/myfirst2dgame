# The gameplay core of the rework — architecture (2026-12-01)

The architect's pass for `docs/design/REWORK_2026_12.md` §1, 2, 5, 7, 8, 9, 10 (the owner's order:
`docs/handoff/briefs/rework_2026_12_order.md`), **with the director's binding rulings of §15** (written while this
pass ran, after the code map `docs/handoff/reports/rework__code_map.md`; this contract follows them). It designs and
writes the interfaces of five portable modules, the data files with every number of the design, a deterministic fight
sandbox on the REAL body, the Makefile registration and the first tests, so that four builders can implement the
modules at the same time without editing each other's files. Working copy `/home/user/wt/combat` (base `6085ee7`).
Nothing here is wired into the feel lab or the Unreal shell yet: that is the integration pass, and §4 is its contract.

Progress of the builders: `docs/handoff/reports/gameplay__PROGRESS.md`.

---

## 1. What exists after this pass

| file | state |
|---|---|
| `Core/st_combat_types.{h,cpp}` | **implemented**: boxes in a facing frame, factions, `HitInfo` / `HitResult`, `AttackBox`, `ProjectileSpawn`, the events (with the breath's link fields), `CombatMods`, `ShellStats`, `DashView`, `CombatAllies`, `CombatInput`, `CombatReport`, hour text, names, `CombatHash` |
| `Core/st_foes.{h,cpp}` | header complete; **implemented**: the terrain view (`terrain_floor_below`, `terrain_sweep_x`, `terrain_box_blocked`, `terrain_ray`), `moth_may_put_out` (§15.14's three guards), the projectiles' / loot / sparks / breakables' defaults, `foe_init`, names, hashes; **stub**: behaviour, parsers, views |
| `Core/st_boss.{h,cpp}` | header complete; **implemented**: the framework's defaults, the ten keepers' identities (ids, names TR/EN, health, poise, reward), names, digest; **stub**: attacks' defaults, parsers, the fight |
| `Core/st_combat.{h,cpp}` | header complete; **implemented**: the seam's pure pieces (`plant_iron_now`, `down_strike_now`, `combat_dash_allowed`, `choose_move`, `move_with_mods`, `combat_strike_feel`, `combat_feedback_numbers`, `combat_interrupt_strike`, `nudge_body_x`, the strike / hurt boxes, damage, invulnerability), the move table, `combat_defaults`, the file-level `parse_combat` (dispatches each section to its module's parser, skips `"lokum"`), `combat_build`, `combat_reset_after_light_out`, `init_lale_combat`, trace, digest; **stub**: `combat_before_body`, `hold_combat`, `combat_after_body`, `step_combat`, the four section parsers, `parse_combat_layout`, most of `combat_view` |
| `Core/st_gear.{h,cpp}` | header complete; **implemented**: `gear_defaults()` (every number and word, generated from the same table as `gear.json`), `gear_mods`, `gear_shell`, `gear_text`, `gear_format`, names, digest; **stub**: parser (returns the defaults), loot, purchases, charms, the forge's page, the save |
| `Core/st_lokum.{h,cpp}` | header complete; **implemented**: defaults, `init_lokum`, `place_lokum`, `lokum_shell_top`, `hold_lokum`, names, trace, digest; **stub**: parser (returns the defaults), `step_lokum`, `lokum_allies` (minimal), `lokum_after_combat`, view |
| `Content/Sunturn/Data/combat.json` | **complete**: every number of §5, §7, §9, §10 as §15 rules them; the five keepers' and five guardians' attack tables; `[arch]` numbers named in each section's `about` |
| `Content/Sunturn/Data/gear.json` | **complete**: §8's levels, prices, charms and every word of the forge (Turkish first) |
| `native/sandbox/combat_sandbox.{h,cpp}`, `st_combat_sandbox.cpp`, `scripts/*.txt` | **working**: the real body, strike, breath and hit-stop clock stepped with the combat modules in the seam's exact order; scripts, trace, marks, expects, digest |
| `native/tests/test_{combat,foes,boss,gear,lokum}.cpp` | smoke and contract tests that hold today |
| `native/Makefile` | the sandbox library linked into `st_tests`; `build/st_combat_sandbox` (in `make` and `make test`); `make combat-test` |

Every `.cpp` that is not finished says `STUB (ARCH)` in its first comment, with what is left and who owns it.

---

## 2. The modules and how they include each other

```
st_combat_types.h  (vocabulary; includes st_math only)
   ^        ^                 ^
   |        |                 |
st_foes.h   |              st_gear.h   (+ st_json: the save section)
 (+ st_body, st_strike, st_rng: the terrain view, the lamps the moth hunts)
   ^        |
   |        |
st_boss.h --+  (keepers spawn projectiles: ProjectileSpawn, ProjectileKind; the terrain view)
   ^
   |
st_combat.h  (her state, CombatData, CombatWorld, the step; + st_body, st_strike, st_feel, st_strike_events)
   ^
   |
st_lokum.h  (reads CombatWorld; hands CombatAllies to the fight)
```

No cycle. `st_gear` depends on nothing but the vocabulary (the fight never reads `Gear`, only `CombatMods`).
`st_combat.cpp` additionally includes `st_feedback.h` (the history size for the fight's hit-stop budget).

**Each module parses its own sections of the data** (`parse_foe_tunings`, `parse_keeper_defs`, `parse_lokum`, ...);
`parse_combat` (st_combat) only dispatches. So builder 2 writes the keepers' loader in `st_boss.cpp` without touching
`st_combat.cpp`, and `parse_combat` already calls it.

---

## 3. Conventions every combat module keeps

- **Combat is a chapter's switch** (§15.2): a chapter file says `"combat": true`. Where it is off (the default strip,
  the four lab records) no function of these modules is called and the lab is what the movement pass leaves.
- 120 Hz fixed steps (`body_step_dt`), every timer an integer step count; seconds of the design are steps in the data
  (0.85 s → 102). The keepers' tempo (V's tolls) is integer thousandths.
- Numbers are default member initializers equal to the design (or marked `[arch]`), loaded from `combat.json` /
  `gear.json` by the module's loader: a missing key warns and keeps its default; an unknown key, a wrong type or an
  out-of-range value is an error and nothing is applied (st_feel's pattern). A native test per module proves
  compiled defaults == file.
- Chance only through `st::Rng`: `CombatWorld::rng` (seeded by `combat_build` from the record or the chapter; foes step
  in slot order) and `KeeperState::rng` (seeded at `keeper_begin` from the world's next draw, so foes' rolls never
  shift the keeper's).
- No allocation in a step: fixed capacities (`combat_max_*` in st_combat_types.h). `CombatLayout`, `KeeperDef` and
  `LokumWorld` hold vectors, built once.
- Digests: `combat_digest`, `keeper_digest`, `lokum_digest`, `gear_digest` (FNV-1a 64 over bit patterns). The sandbox
  folds them with the body's, the strike's, the breath's and the feedback's.
- Portable C++17/20, `native/lint_core.py` clean, warning-free under the Makefile's flags (g++ and clang, c++17 and
  c++20). Turkish strings in C++ as `\x` escapes (split the literal when the next character is a hex digit:
  `"\xC3\x87" "ark"`).
- Scale (§15.3): her body box 0.351 × 1.326 m and the sweep's shoulder 1.076 m come from feel.json (the movement
  pass); world numbers (speeds, the sweep's radii, the plant capsule) do not scale. Her strike boxes in `moves` are
  absolute metres (already at her 0.78); her hurt box is the body's box, so it follows feel.json. The foes' and Lokum's
  boxes are written at their 0.80.

---

## 4. THE SEAM: how the playable loop steps the fight

The feel lab (`Shell/Demo/st_feel_lab.cpp FeelLab::step`) will step these modules in the integration pass, in combat
chapters only. The sandbox (`native/sandbox/combat_sandbox.cpp CombatSandbox::step`) already does it in exactly this
order; copy it.

### 4.1 One step

```
frozen = feedback_begin_step(fb)
if frozen:                                   (a hit-stop step, A8.1: nothing advances, presses are kept)
    hold_combat(her, ci, bin)                   withheld presses go to her buffers
    strike_filter_input(strike, bin)
    hold_body(body, bin, bt); hold_strike(strike, bin); hold_lokum(lokum, li)
else:
    combat_before_body(her, data, mods, ci, bin, body, bt, strike)
    if !combat_dash_allowed(her): clear the body's dash press in bin      (the dash is st_body's, §15.6)
    strike_filter_input(strike, bin)            (the vault keeps a jump, A4.2)
    step_body(body, bin, bt, collision, bev)    (+ the lab's apply_updraft)
    dash = the body's dash as a DashView        (active / began / ended / dir)
    combat_after_body(her, data, body, bt, bev, strike, dash)
    sp = combat_strike_feel(her, data, mods, feel.strike)
    step_strike(strike, body, bin, bt, sp, strike_world, bev, sev, &collision)
    step_lokum(lokum, lokum_world, lokum_tuning, shell, lokum_in, lokum_out)
    io = {&body, &bt, &collision, &strike, &strike_world, &sp, &bev, &sev, ci, lokum_allies(lokum, ..., lokum_out), dash}
    step_combat(world, her, data, mods, io, out)
    lokum_after_combat(lokum, shell, out)
    step_breath(breath, body, bev, sev, strike, bt.p, feel.strike, brev)
    + the fight's breath links: every out event with links_breath (§4.9)
    feedback_strike_events(...); feedback_body_events(...)
    if out.hitstop > 0: feedback_request_hitstop(fb, out.hitstop, out.hitstop_vertical, -1, out.hitstop_at)
    the loop's side of `out` (§4.7)
feedback_end_step(fb, combat_feedback_numbers(feel.feedback, data, out.engaged), options, step_input, fo)
```

### 4.2 What the loop passes in, what it gets back

In: `CombatInput` (move, W up, S down, Space pressed, the strike press, Left Shift, F held, R) built from the keys
next to the body's `BodyInput`; `LokumInput` (Q); `CombatStepIo` (pointers to the loop's body, tuning, collision,
strike, strike world, this step's `FeelStrike`, both event lists; `CombatAllies` from Lokum; the body's `DashView`);
`CombatMods` from `gear_mods(gear, gear_tuning)` (computed again after every purchase, charm or ability); `ShellStats`
from `gear_shell`.

Back (`CombatOut`): the events (`CombatEvents`: hits, parries, the ting, deaths, loot, keeper beats, gates ...; each
with `airborne`, `links_breath`, `breath_key`); the hit-stop asked (steps, vertical, where); the camera kick (metres
this step, at the play plane: the loop scales it with the camera's distance as it scales the feedback's kicks,
§15.4); the loot of this step (sparks by her and by Lokum, cores, fragments → `gear_add_loot`); the golden shell used
and the shell's hits (→ `lokum_after_combat`); `respawn` + `respawn_feet`; `checkpoint_lamp` (→ `gear_set_checkpoint`);
`forge_lamp` (U opens the forge's page); `fade`; the arena (`arena_on`, `arena_x0/x1` for the camera, the two
`GateView`s, `gates_changed`); `keeper_defeated` (→ `gear_mark_keeper` / `gear_mark_guardian`); `broken_floor`;
`engaged`; `slow_left`; and `BodyRequests` (what was asked of her body: for traces and tests). Presentation:
`combat_view`, `keeper_view`, `lokum_view`, `forge_*`.

### 4.3 The strike that lights lamps is the strike that hits foes (one press, one swing; §15.10)

st_strike stays the owner of the press and of the lamps: the strike buffer, auto-aim, the hour rule and refusals, the
hitch, the plant, the vault, the cap and the put-out. Nothing in st_strike changes; its one-target choice stays for
lamps, bells and iron.

- **One timeline.** When st_strike starts a sweep (its phase is `Sweep` with `phase_steps == 1` after `step_strike`),
  `step_combat` starts the move that press makes on the same step: `choose_move` → the up-slash with W held (ground or
  air), the air slash airborne, else combo 1 / 2 / 3 by the chain (`combo_until`: pressed in the previous combo move or
  within `combo_window_steps` (+6 with Hızlı Zemberek) after it). Every later step `combat_strike_feel` hands
  st_strike **that move's** startup, active, recovery and chain point (`sweep_rearm_steps`) and the 35 % speed hold
  (`sweep_run_mult`, during startup and active on the ground), so st_strike's arc meets lamps on the same active steps
  in which the move's box meets foes: the "second pass over foes in the same active steps" of §15.10, with the fight's
  own events (the strike's event list and the lab's 13 contact kinds are not grown). On the press step itself any
  startup ≥ 1 gives st_strike the same result (it only counts), which is why no prediction is needed. A foe and a lamp
  are struck by the same swing.
- **Recovery cancels.** A jump in the recovery ends st_strike's sweep (its own rule) and `step_combat` ends the move on
  the same step (it sees the TookOff in the body events). A dash may begin only in the recovery
  (`combat_dash_allowed`); when it does, `combat_after_body` puts st_strike's sweep away before `step_strike` runs
  (its run cap would clamp the dash). Generally: **when st_strike's phase is no longer that sweep** (a press at the
  chain point became a vault or a plant, a jump cancelled it, a gather began), the move ends on that step; a new sweep
  starting at the chain point begins the next move.
- **What st_strike never sees.** While a fight act is busy (a pogo, focus, the wave, the slam, the hurt lock, her light
  out), `combat_before_body` / `hold_combat` withhold the strike and jump presses from `BodyInput` and release them on
  the first free step while still inside the body's buffer windows, so st_strike never starts a sweep in the middle
  of a fight act.
- **Lokum is never a living target** (§15.13, overriding A10.1–A10.3 for him): the integration never puts him in
  `StrikeWorld::living`, so no check-swing gathers the pole near him and a down strike over his shell can pogo.

### 4.4 The pogo and the plant (never in conflict; §15.9)

A down strike in the air is one input. st_strike makes it a plant press as today (`Plant`, seeking iron in its capsule
from the press step for its window of `plant_startup_steps + plant_seek_steps`, 32 steps). On **every step of that
window** `step_combat` asks `down_strike_now`:

- **Plant** — iron in the capsule: st_strike latches it (on the press step when it is already there) and the plant
  goes exactly as today; the fight does nothing.
- **Pogo** — from the pogo's startup on (step 4), the pogo box (−0.5..0.5, −1.4..0.2 + the staff's reach downward)
  meets a pogo target first: a live foe's hurt box, the keeper's while its fight is on, a pogo-able hazard, a lamp's
  head (a port point in the box: struck with st_strike's `apply_meeting`, the hour rule; the Contact and Kindle events
  are appended to this step's strike events so the feedback rings it), a pogo bulb, Lokum's shell top, an active
  pogo-able projectile (a saw, a keeper's ember) or an unbroken pogo-able breakable. Then
  `combat_interrupt_strike(strike)` puts the plant away, she bounces (`launch_body` to a 1.25 m apex; 2.6 m off Lokum's
  shell), the thing is hit, and the pogo's recovery (8 steps) follows with presses withheld. Once per down strike.
- **Neither** — the window simply ends (st_strike's seek ends: she falls).

The one-key vault (Left Ctrl, the middle button) in the air is a down strike (the integration maps it so). Where combat
is off the plant is exactly today's. A3.6 holds: a full lamp post's bar, bracket and crown put iron in the capsule
above it, so over a full post the plant always wins; only a plain post's head can be pogoed (the code map's surprise 4).

### 4.5 Hit-stop composes with the lab's own (§15.12)

One freeze clock: st_feedback's. The fight asks (`out.hitstop`, `combat.json "hitstop"`, even values only: 6 a hit,
8 a finisher and a kill, 10 a parry and a keeper's stagger, 8 when she is hit) and the loop hands it to
`feedback_request_hitstop` on the same step as the strike's contacts, so a lamp and a foe struck by one swing are one
freeze (the longest, A8.1); the player's On / Reduced / Off holds. **Combat hit-stops have their own budget:** while a
fight is engaged (`out.engaged`: a foe aware of her or a keeper's fight on), `combat_feedback_numbers` hands
`feedback_end_step` the fight's numbers instead of feel.json's A8.4 thinning: no halving on repeats within a combo, at
most 30 frozen steps in any 120. Outside fights ACTION's numbers stand. The camera kick of a hit (0.08 m along the
strike, gone in 14 steps) is the fight's own (`out.camera_kick`), added to the lab's camera offset; it holds while
frozen.

### 4.6 What is asked of her body (BodyRequests) and where it goes

st_body is not changed by this pass (the movement pass owns it). The fight writes only public `BodyMotion` fields, at
fixed points:

| request | how | when |
|---|---|---|
| the dash (15 steps at 18 m/s, no gravity, one in the air, cooldown 50) | **st_body's own dash phase** (§15.6, the movement pass); the fight clears its press while `!combat_dash_allowed(her)`, puts st_strike's sweep away when it begins, singes / burns foes it passes (Kor Pelerini, Kor Atılması) and reads its invulnerability (Kor Atılması) through `DashView` | the loop; `combat_after_body`; `step_combat` |
| bounce (pogo 1.25 m, springboard 2.6 m) | `launch_body(body, bt, apex, vel.x, body_events)` (it restores the double jump; the body's air dash must come back too: §9) | `step_combat` |
| her knockback (4.5 m/s away, 4.0 m/s up) | `launch_body` with the apex of a 4.0 m/s launch (`simulate_arc_rise`) and vx ±4.5; control locked 30 steps (move 0, presses withheld) | `step_combat`, `combat_before_body` |
| lunge 1.2 m/s, recoil 0.25 m, the armour's 0.6 m, the wave's 0.2 m | `nudge_body_x` (a collision-checked shove of the body box against walls, spread over a few steps) | `step_combat` |
| 35 % speed hold | `FeelStrike::sweep_run_mult` given to st_strike (its own grounded cap) | `combat_strike_feel` |
| facing held during startup and active | `body.facing = move_facing` | `combat_after_body` |
| the slam (Güneş Çakılması: S + Space in the air) | the jump press withheld (no double jump), `vel = (0, −slam_speed)` held each step with a fixed arc until the landing (the body's terminal speed caps it: §9) | `combat_before_body` |

### 4.7 Her light out, checkpoints, moths, the arena

- **Lamps are checkpoints (§15.15).** `step_combat` reads every `Kindle` event on a port in this step's strike events
  (her sweep, her pogo, Lokum's shell, which appends a `Kindle` only, so the breath does not count it as her touch).
  Only an **unlit-to-lit** lamp (its `lamp_lit_seen` was 0) saves the checkpoint (`out.checkpoint_lamp`; she will wake
  at the foot of its post on its floor), gives +2 flames **once a life** (`lamp_healed`, cleared when she wakes) and
  throws foes within 4 m back (`HitSource::LampRing`, no damage). An overwrite of a lit lamp's hour does none of these.
  Within 2 m of a lit lamp `out.forge_lamp` says U opens the forge's page.
- **Moths and lamps (§15.14).** A settled moth puts a lamp out (lit false, hour lost) only when
  `moth_may_put_out(world, pole, lamp, checkpoint_lamp)` allows: never the checkpoint lamp, never a fixed flame or
  Lokum's candle, never the only burning source of an hour an unlit counted lamp takes. A moth whose lamp it may not
  put out leaves it.
- **Her light out.** At no flames (and no golden shell ready) she kneels 72 steps, the screen fades 60 (`out.fade`),
  then `out.respawn`: the loop places the body at `out.respawn_feet` (§15.15: through the body's placement, without
  laying the world out again; **kindling uses a monotonic clock that a placement does not reset** — until the movement
  pass gives one, the loop keeps `body.step` across `place_body`, as the sandbox does), ends the breath
  (`BreathEnd::Placed`), puts the strike away (`combat_interrupt_strike`) and places Lokum beside her; the fight has
  already run `combat_reset_after_light_out` (every foe back where it started, projectiles and loose sparks gone, the
  keeper's fight over; breakables stay broken; lamps keep their flames; nothing she owns is lost).
- **The arena.** When her feet pass `ArenaDef::enter_x` the keeper begins: the gates rise (`out.gates`,
  `gates_changed`: the loop adds a wall segment for each solid gate to its collision and removes it when they sink),
  the camera frames `[arena_x0, arena_x1]` and eases out to 21.5 m (§15.4, the camera pass). The arena's updrafts (II)
  go to the lab's `set_updraft` while the fight is on. `requires_ability` (V: the Gündöndü Mührü) keeps the fight from
  starting without it. The chapter ends at its tower lamp after the keeper (§15.16): the integration's.

### 4.8 Records

Combat is a chapter's switch (§15.2): the default strip and the four lab records never call a combat function,
`step_strike` gets `feel.strike` itself and `feedback_end_step` the feel.json numbers, so they replay as the movement
pass re-pins them. A record of a combat chapter (the integration pass's format) carries the new keys per step (W up,
the dash, F, R, Q: new record letters, appended), the `CombatWorld`'s seed, and a header line with the gear and the
abilities it was played with (REWORK 1.3).

### 4.9 The breath (§15.11)

An airborne hit on a foe and every pogo bounce are links of the breath; grounded combo hits are not. The fight marks
those events (`CombatEvent::links_breath`, with `airborne` and `breath_key = combat_breath_key(target, slot)`: one key
per foe, breakable, bulb ..., apart from strike points and karaltılar, so A7.3's "the same thing again" holds). The
loop hands them to the breath after `step_breath`. st_breath links only strike events today: the integration adds one
entry to it (an external link with a key; the feel lab's module, not ours). A pogo on a lamp's head is already a
Contact on the port and links through the existing path (do not link it twice: the fight does not mark a lamp's head).

---

## 5. Data formats

### 5.1 `Content/Sunturn/Data/combat.json`

Top level: `version` (1), `about`, then one object per section; each section has its own `about` naming the design's
conversions, the rulings it follows and the `[arch]` numbers. Keys are the C++ field names. Boxes are
`[x0, x1, y0, y1]` in the owner's facing frame (x forward from its centre line, y up from its feet; flyers from their
body's centre).

| section | read by | holds |
|---|---|---|
| `her` | st_combat `parse_her_tuning` → `HerTuning` | the vessel, the hurt, the light out, energy, focus, the wave, the strike's feel (hold, recoil, kick, combo window, pogo bounce, armour push), reflections, lamps as checkpoints (no dash: feel.json's, §15.6) |
| `moves` | `parse_move_tunings` → `MoveTunings` | `combo1`, `combo2`, `combo3`, `air`, `up`, `pogo`: `startup, active, recovery, box, reach ("forward"/"up"/"down"), damage, lunge, knockback, knockback_steps, poise, finisher, recoil, ground_hold, chain_from` |
| `hitstop` | `parse_hitstop_tuning` → `HitstopTuning` | `hit 6, finisher 8, kill 8, parry 10, stagger 10, reflect 10, hurt 8, golden 10, pogo 6`, the fight's budget `fight_*` (no thinning, 30 in 120) |
| `abilities` | `parse_ability_tuning` → `AbilityTuning` | Kor Atılması, Güneş Çakılması, Yankı Kesmesi, 05:17 Ağır Çekim (`slow_rate_tenths 3`, `slow_steps 78`) |
| `foes` | st_foes `parse_foe_tunings` → `FoeTunings` | `common`, `moth`, `beetle`, `crow` (every number of §5.6 in steps) |
| `projectiles` | `parse_projectile_tunings` → `ProjectileTunings` | one object per `ProjectileKind` key: `speed, life_steps, half, damage, poise, reflectable, pogoable, floor_bound, walls_stop, pierces, pierces_armour, turn_deg_s, turn_steps, gravity, tell_steps, reflected_damage, reflected_poise` |
| `loot` | `parse_loot_tuning` | §8.1's sparks per source, cores, fragments |
| `sparks` | `parse_spark_tuning` | life 2400 steps, draw 1.2 m, Lokum 6 m, physics `[arch]` |
| `breakables` | `parse_breakable_tunings` | `crate`, `niche`, `cracked_floor`: `health, size, pogoable, slam_only` |
| `keeper_framework` | st_boss `parse_keeper_framework` | poise per hit / finisher / wave / parry / parried lunge, drain, kneel 288, ×1.25, phase change 144, tells ×0.85, gates `[arch]` |
| `keepers`, `guardians` | `parse_keeper_defs` | arrays of keepers: `id, idea, chapter, name [tr, en], health, poise, height, walk_speed, hurt [[box] ...], phases [{below, tell_mult}], attacks [{id, weight, phase_from, phase_to, range [lo, hi], cooldown_steps, beats [...]}]`, the ideas' numbers, the reward. A beat: `kind (tell/active/pause/recovery/move), steps, box, box_to, damage, heavy, parryable, parry_poise, parry_fills_poise, lunge, move (approach/leap/lunge/rise/sink/teleport/float/dive), speed, distance, height, spawn {kind, count, speed, fan_deg, offset, both_ways, at_her, spacing, from_walls, aimed}, pose, shimmer, chime, toll` |
| `lokum` | st_lokum `parse_lokum` (st_combat's loader skips it) | §9's numbers; `candle_hour` "18:30" (→ `candle_hour_min`, §15.13), `ground_lamp_height` 0.6 (ground lamps' ports at 0.45 m) |

05:17 Gölge Bekçisi is written exactly as §5.7 gives it (the double halberd: tell 66, slash 14 steps at
0.5..3.6 × 0..2.2, a 48-step pause, the rising slash's tell 30 and 14 steps at 0.3..3.4 × 0.5..3.5, recovery 108; the
leap and crack: tell 54, a 120-step leap, the heavy landing 1.6 m around and two shock waves at 7 m/s, recovery 132;
the lunge: tell 84, 15 m/s to a wall or 10 m, a parried lunge fills the poise, recovery 144; phase 2's orbs: tell 72
rising 2 m with the bell, three orbs in a 40° fan at 5 m/s, recovery 96). The other four keepers and the five guardians
are `[arch]` tables built from the same framework around each one's idea, for builder 2 and the director to tune.

### 5.2 `Content/Sunturn/Data/gear.json`

`version, about, fragments_per_core 3, charm_slots 3`; `upgrades.staff / vessel / shell`: `name [tr, en]`,
`line [tr, en]`, `levels` (level 1 first, `price [sparks, cores]` to reach a level: staff 60; 140 + 1; 260 + 1;
420 + 2, vessel 80; 160 + 1; 300 + 1, shell 70; 150 + 1; 260 + 1); `charms.<key>`: `name, line, source
("bought" with price | "found" with found_in chapter), effect keys = the CombatMods they change`; `texts`: every word
of the forge's page as `[tr, en]`, with `{sparks} {cores} {fragments} {per_core} {n} {max} {price} {need} {have}
{chapter}` patterns (`gear_format`).

### 5.3 The progress file's `"gear"` section (`Saved/SunturnProgress.json`)

```json
"gear": {"wallet": {"sparks": 0, "cores": 0, "fragments": 0},
         "levels": {"staff": 1, "vessel": 1, "shell": 1},
         "charms": ["quick_mainspring"], "worn": ["quick_mainspring", null, null],
         "abilities": ["ember_dash"],
         "chapters": [{"checkpoint": "post_3", "keeper": false, "guardian": true, "niches": ["niche_2"]}, ... x5]}
```

`gear_progress_text(old_text, gear)` writes the whole file back with every other member kept (the shell's
`SaveFeelProgress` builds its text with Printf today and would drop the section: the integration switches it to
this); `gear_from_progress_text` reads it tolerantly (broken or missing: a fresh start in one log line). A replay never
reads or writes it.

### 5.4 A chapter's / probe's `"combat"` block (`parse_combat_layout`)

`{"foes": [{"id", "kind", "at", "elder", "patrol", "hour", "fragment", "pair", "health"}], "breakables": [...],
"hazards": [...], "bulbs": [...], "arena": {"keeper", "x0", "x1", "floor_y", "enter_x", "home", "requires",
"updrafts": [...]}}`, read by builder 1; written by the level builder (§11, another pass). The switch itself
(`"combat": true`) and `lokum_hour` are chapter keys read by the integration.

---

## 6. The fight's rules where the design and §15 are silent (the architect's readings)

1. A reflected projectile is a blow met: +35 energy and a 10-step freeze, like a parry (`energy_per_reflect`).
2. "Cutting one, or meeting its blow, kindles her capped staff with that hour" (§5.0): staff strikes and parries only
   (not the wave, the echo, the slam, the shell), and only a capped pole (a lit pole keeps its hour).
3. Her energy after waking: 0 (`respawn_energy`). Foes come back; breakables stay broken; loose sparks are gone.
4. The slow of 05:17 Ağır Çekim slows the world, not her: foes, projectiles and the keeper step on 3 of every 10
   steps for 78 steps; she moves at full speed.
5. The wave can be cast in the air (no slide back there); her movement is held during its startup and recovery.
6. Cores and fragments are granted at once on the kill (an event for the presentation), not as pickups.
7. The keeper's copy (III) is dispelled by a parry of its blow; striking it otherwise does nothing.
8. A move's `chain_from`: combo 1 and 2 from recovery step 4, the up-slash 6, the air slash 4, the pogo 8, the
   finisher only after its whole recovery ("the combo ends").
9. The down strike's window is st_strike's plant window (32 steps); the pogo box is armed from the pogo's startup
   (step 4) to the window's end (§15.9 names one window; the plant's own is kept so "the plant exactly as today" holds).

---

## 7. The work split (exact file ownership)

Every builder works in `/home/user/wt/combat`, writes only its own files, re-reads a shared data file right before
each edit and edits only its own sections of it. Read-only for all: `Core/st_body`, `st_strike`, `st_strike_events`,
`st_feedback`, `st_breath`, `st_feel`, `st_json`, `st_rng`, `st_math`, `st_str`, the lab and the shell.

| builder | owns (writes) | implements |
|---|---|---|
| **1** combat + foes + the sandbox | `Core/st_combat_types.{h,cpp}` (the shared contract: additions only, announced in PROGRESS first), `Core/st_combat.{h,cpp}`, `Core/st_foes.{h,cpp}`, `native/tests/test_combat.cpp`, `native/tests/test_foes.cpp`, `native/sandbox/combat_sandbox.{h,cpp}`, `native/sandbox/st_combat_sandbox.cpp`, `native/sandbox/scripts/*.txt` except the prefixes below, `combat.json` sections `her`, `moves`, `hitstop`, `abilities`, `foes`, `projectiles`, `loot`, `sparks`, `breakables` (and the top-level `about`) | the step (`combat_before_body`, `hold_combat`, `combat_after_body`, `step_combat`), hit resolution both ways, parries and reflections, the down strike's window and the pogo, the dash's fight rules (through `DashView`), focus, the wave, the slam, the abilities, lamps as checkpoints, her light out, the breath's link marks, the four section parsers, `parse_combat_layout`, `combat_view`; the moth, the beetle, the crow and elders, projectiles, sparks, breakables, their parsers and views |
| **2** keepers | `Core/st_boss.{h,cpp}`, `native/tests/test_boss.cpp`, `combat.json` sections `keeper_framework`, `keepers`, `guardians`, `native/sandbox/scripts/keeper_*.txt` | `keeper_defaults()` equal to the file, the parsers, `keeper_begin`, `step_keeper` (beats, moving boxes, movement, volleys, phases, poise and the kneel, the gates), `keeper_take_hit`, `keeper_parried`, `keeper_hurt_boxes`, `keeper_reset`, the ideas of §5.7, `keeper_view` |
| **3** gear | `Core/st_gear.{h,cpp}`, `native/tests/test_gear.cpp`, `Content/Sunturn/Data/gear.json`, `native/sandbox/scripts/forge_*.txt` | `parse_gear` (defaults == file), `gear_add_loot`, purchases and refusals, charms (find, wear, take off), abilities, chapter progress, the forge's page (`forge_open / forge_refresh / forge_key`), the save (`gear_to_json`, `gear_from_json`, `gear_from_progress_text`, `gear_progress_text`) |
| **4** Lokum | `Core/st_lokum.{h,cpp}`, `native/tests/test_lokum.cpp`, `combat.json` section `lokum`, `native/sandbox/scripts/lokum_*.txt` | `parse_lokum`, `step_lokum` (follow, hurry, the hidden catch-up, the springboard test, Q: withdraw, send, slide, stop, plates, buttons, ground lamps lit with his candle, gathering), `hold_lokum`, `lokum_allies`, `lokum_after_combat`, `lokum_view` |

Nobody edits `native/Makefile` (everything is registered); a builder who needs a change writes it in PROGRESS. The
brief's `test_gear_lokum.cpp` is split into `test_gear.cpp` and `test_lokum.cpp` so builders 3 and 4 never edit one
file.

**Cross-calls** (fixed now; change a declaration another builder calls only after a PROGRESS note): builder 1 calls
every `keeper_*` function and the keeper parsers of st_boss; builder 4 reads `CombatWorld` (foes, sparks),
`foe_alive`, the terrain view, `CombatOut` and st_strike's `apply_meeting`; the sandbox (builder 1) calls every module;
st_gear calls only the vocabulary. Until a callee is finished its stub keeps the caller compiling and running.

---

## 8. How a builder works and proves it

- Build and run only the combat tests: `nice -n 10 make -C native combat-test JOBS=1` (optionally `CONFIG=clang20`,
  `CONFIG=asan`, `FILTER=foes`). The full `make test` has 39 known red movement tests (another pass) and the lab suite
  (`native/demo`) does not compile yet (another agent): neither is yours to fix.
- Play fights: `nice -n 10 make -C native combat-sandbox JOBS=1`, then
  `native/build/st_combat_sandbox native/sandbox/scripts/<script>.txt --trace [--data Sunturn/Content/Sunturn/Data]`.
  The scripts in `native/sandbox/scripts/` are the acceptance targets (smoke and forge_mods pass today; the others are
  written to the design and fail until their builder finishes).
- Lint: `python3 native/lint_core.py Sunturn/Source/Sunturn/Core`. Header self-containment: `make -C native headers`.
- Tests named by section (`combat_5_2_...`, `boss_5_7_...`, `gear_8_3_...`, `lokum_9_...`, `..._15_<n>_...` for a
  ruling), one rule each; a "defaults equal file" test per module; a determinism test (two runs, one digest) for every
  new scenario.

---

## 9. Risks and requests

1. **Requests to the movement pass (st_body, §15.6, §15.7, §15.15):** (a) the body's dash must expose what `DashView`
   needs (active, began, ended, dir) and accept its press through `BodyInput`; (b) `launch_body` must give the air dash
   back as it gives the double jump (the pogo and the springboard); (c) the dash's cooldown needs a caller-written
   multiplier (Kor Pelerini ×0.7), like `run_cap_bonus`; (d) the arc lock (A1.4) in combat chapters for the plant, the
   vault and the pogo only — a down strike in the air locks, an air slash, an up-slash and the cap do not; (e) a
   monotonic kindle clock that `place_body` does not reset. Until (a) lands the sandbox never dashes.
2. **The breath's external link** (§4.9) is an addition to st_breath (the feel lab's module), done by the integration.
3. **The 35 % hold is approximate** (st_strike caps after the body moved, the ground acceleration adds one step's
   gain): about 45 % in effect at run 6 m/s; tune `ground_speed_hold` by measure.
4. **The slam's 20 m/s** exceeds the body's terminal speed (16 today, 18 after §4); without a body hook it falls at
   terminal. The shock is unaffected.
5. **Rumble.** `RumblePatternId` (st_feel) has no fight rows; until it grows, the integration maps hits to `Iron`, a
   kill / finisher to `PlantOrdinary`, a parry to `PlantPerfect`, her hurt to `Refused`.
6. **combat.json is shared by three builders** (by section). Re-read before every edit; never reformat the file.
7. **The progress file** is written by the shell with Printf today; the gear section survives only when the
   integration switches `SaveFeelProgress` to `gear_progress_text`.
8. **The keepers II–V and the guardians** are `[arch]` designs on paper; they need the director's eye and play.
9. **The down strike's window** (§6.9) is my reading of §15.9's "its window"; if the director means the pogo's own
   13 steps, only `step_combat`'s window length changes.

---

## 10. Verification of this pass

Recorded with the exact commands and results in `docs/handoff/reports/gameplay__PROGRESS.md` ("Verification"). Not
verified: anything Unreal-side (nothing of this pass touches the shell); the fight's behaviour (stubs).
