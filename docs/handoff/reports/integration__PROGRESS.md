# The rework's integration — progress (started 2026-12-01)

Brief: `docs/handoff/briefs/rework_integration.md`. Binding: `docs/design/REWORK_2026_12.md` (§15 and §17 win). Working
copy `/home/user/wt/integrate` (branch `wt/integrate`). Each engineer writes only in their own section.

---

## Engineer A: the loop

Owns: the brief's items 1-4 in the portable code (`Shell/Demo/st_play.{h,cpp}` new, the lab's hooks in
`Shell/Demo/st_feel_lab.{h,cpp}`, the breath's external link in `Core/st_breath`, the monotonic kindle clock and the
segment ids in `Core/st_body`), their tests (`native/demo/test_play.cpp`, three core tests), the first combat record
and this section.

**Sahip için (Türkçe):** Savaş bölümlerinde laboratuvar artık dövüşü kendi adımında oynuyor: beden, vuruş, savaş
dünyası, Lokum, nefes ve geri bildirim tek, sabit bir sırayla. Atılma yalnız bedenin atılması. Fener son yakılan
yerdir; ışığı sönünce dünya yeniden kurulmadan o fenerin dibinde uyanıyor. Bölüm verisi (yaratıklar, arenalar, Lokum,
plakalar, kapılar, köprüler, hareketli dişli platformlar, bölgeler, zaman dikişi evleri, kasabalı) artık dosyada.
Kayıtlar yeni biçimde (5) prob'u, donanımı ve yetenekleri adıyla söylüyor ve o prob'un şeridinde oynuyor. Eski dört
kayıt aynen eski özetlerine oynuyor.

### Plan (2026-12-01, evening)

1. **The loop.** `LabPlay` (st_play) owns the fight: one `CombatWorld` per region (the street, its memory dungeon:
   each region has at most one arena), her `LaleCombat`, Lokum (`LokumState`, `LokumWorld`), the gear (`Gear`, mods,
   shell stats), the forge's page, the geometry table and the moving platforms. `FeelLab::step` calls it in place of
   its own body / strike / breath block when the strip's combat switch is on; the seam's order is the sandbox's
   (`native/sandbox/combat_sandbox.cpp`). With the switch off nothing of it runs.
2. **The data.** The probe's root gains `"combat"`, `"regions"`, `"seams"`, `"townsperson"`, `"updrafts"` (any chapter)
   and `lab.strip.gate`, read by `read_probe_feel_value` into `Strip::play`.
3. **Checkpoints and death** through st_combat's rules; the loop places her (the body's placement keeps its step in a
   combat chapter: the monotonic kindle clock), ends the breath, puts the strike away, places Lokum, resets the
   regions' foes.
4. **Geometry and input.** An id -> segment table (collapsed, never erased); platforms moved each step; the updraft as
   data; `LabInput` gains focus, wave, Lokum, forge, a screen open and "back to the last lamp" (letters `FRQGML`); record
   format 5 names the probe, the seed, the gear and the abilities.

### Log

- **19:20** Baseline: `make -C native/demo run-gcc20` green at `e507340` (the four records at their phase-1 digests).
- **19:45** `Shell/Demo/st_play.{h,cpp}` written; the lab's hooks; `Core/st_breath` `breath_link_external`;
  `Core/st_body` `place_body` keeps `step` when `combat`, `Collision::names` + `collision_named` (every segment kind may
  carry an `"id"`; a duplicate is an error). The lab suite links st_combat, st_combat_types, st_foes, st_boss, st_gear,
  st_lokum and st_rng (ruling 27). gcc20: the four records replay unchanged.
- **19:58** The chapters' data: the two seam houses and the townsperson of each of the five chapter probes and
  Kapadokya's column moved from the shell's C++ tables into the files (extracted from `SunturnProbeDemo.cpp`
  `SetupFeelDioramas`, `SunturnProbeNpcs.cpp` `NpcDefs`, `SunturnProbeSeams.cpp`; "Shōkei" written "Shokei", ruling
  36). The shell's tables are untouched.
- **20:01** `native/demo/test_play.cpp` (16 tests) and the first combat record (`play_first_record.txt` +
  `probe_play_test.json`, compared and replayed by `feel_tool` in every configuration).
- **20:05** **Found red at the base `e507340`, not caused here:** `make -C native combat-test` (and `make test`) had 5
  failures and 7 of the 24 sandbox scripts failed: phase 1's movement (merged with the gameplay core, never run
  together) moved the fights' timings. Fixed (scripts re-timed, expects unchanged except where they encoded her old
  stop; reasons written in each file): `crow_parry` (wait 171, was 168), `keeper_golge_parry_lunge` (111, was 112),
  `keeper_gundondu` (116, was 117), `keeper_cark_ustasi` (a double jump over the saws: one jump is 58 steps in the air
  now), `keeper_muhafiz_saatli` (re-played by the play check's competent player, seed 8: 47.0 s, hurt 2), `lokum_springboard`
  (waits 59 / 37 / 29), `lokum_follow` (her 4-step stop: he waits at 72.95, the bounds 72.9 - 73.0);
  `test_combat.cpp`'s two parry-window tests check the timing rule press by press (combo 1's lunge now carries her into
  the slash a step sooner for the earlier presses: one more parrying press, the rule unchanged); `test_lokum.cpp`'s
  slow crossing of his shell is set by hand (the new fall makes a tap hop cross at 8 m/s).
- **20:13** **The sandbox's stand-in dash is retired** (REWORK 15.6, the brief's "the body's dash is the only dash"):
  `CombatSandbox::step` hands the press to the body (gated by `combat_dash_allowed`), reads the body's dash phase as
  the `DashView`, gives Kor Pelerini's x0.7 to `body.dash_cooldown_left`; `SandboxDash` is gone; `dashing()`,
  `dash_left()`, `dash_cooldown_left()` read the body; the play check's planner steps the body's own dash. Every
  script passes with and without `--data`; the combat tests 148 / 0.
- **20:18** clang's `-Wunused-private-field` and `-Wdouble-promotion` fixed; E's heights are data (`seams[].reach_up`,
  `regions[].door_reach_up`, 1.5 m); `FeelLab::init` resets the fight's seed override (a replay sets its own). The first
  record regenerated (its probe line's hash moved with the data's new keys; its digest did not).
- **20:23** The lab suite green in all five configurations (below). The first full core run stopped at "No space
  left on device" (the machine's shared disk, 20:20 - 20:30; the director freed it): the lab suite's run in that
  window had passed whole (every record compared and replayed); the core suite, `combat-test`, the lint and the lab
  suite were run again after it (the checks below).

### What was built (items 1-4)

**1. The loop** (`Shell/Demo/st_play.cpp` `LabPlay::step`, called by `FeelLab::step_play` from `FeelLab::step` only
when `strip().combat`). One world step, in the seam's order of `Core/st_combat.h`: the platforms move;
`combat_before_body`; the dash press gated (below); `strike_filter_input`; `step_body`; the chapter's updrafts (and the
arena's while its fight is on); the body's dash read as a `DashView` (Dashed / DashEnded events, the Dash phase, its
direction); Kor Pelerini's cooldown; `combat_after_body`; `combat_strike_feel`; `step_strike`; `step_lokum` (the view:
her x +- the chapter's `view_half`); doors and bridges; `step_combat` on her region's world; `lokum_after_combat`;
`step_breath`; **the fight's breath links** (`breath_link_external` for every event with `links_breath`: an airborne foe
hit, a pogo bounce, ruling 11); the feedback's strike and body events and the exhale; **the fight's hit-stop**
(`feedback_request_hitstop` on the same step as the strike's contacts) and `feedback_end_step` with
`combat_feedback_numbers` (the fight's budget while engaged, ruling 12). Then the loop's side: loot to the gear, the
checkpoint lamp to the gear's chapter progress, a beaten keeper or guardian, the gates and a broken floor into the
geometry, her wake. A frozen step: `hold_combat`, `hold_body`, `hold_strike`, `hold_lokum`; E, U and "back" are carried
to the next free step.
- **The body's dash is the only dash.** The press reaches `BodyInput::dash_pressed` only while
  `combat_dash_allowed(her)`; a press made in a strike's startup or active steps (or focus, the wave, a hurt) waits as
  the body's buffer would (8 steps) and reaches the body on the first step that allows a dash. Nothing writes her
  velocity for the dash: the body's own 18 m/s (tested). Kor Pelerini: `body.dash_cooldown_left = round(50 x 0.7) = 35`
  on the step the dash begins (tested). The sandbox follows (above).
- With the switch off nothing runs: `play().begun()` stays false on the default strip; the six new inputs are dropped
  (a lab stepped with them equals one stepped without, digest for digest); the four records replay to `d7c27cca8c3a693b`,
  `49e19c47460284cd`, `3b3a1a6e86e4e6de`, `a497135f402f0e0f` in every configuration.

**2. The data** (`read_probe_play`, called by `read_probe_feel_value`; every problem is a "file:line:col" message, an
unknown key an error):
- `"combat"`: `seed`, `view_half` (7.5 m: Lokum's "out of view" is data, records never depend on the camera),
  `lokum` `{at, lokum_hour}`, the layout's `foes` / `breakables` / `hazards` / `bulbs` / `arena` (st_combat's own
  parser), `guardian` (a second arena), `ground_lamps` `[{id, x, y, lit, hour, kindled, takes, port}]` (added to the
  strike world: a lamp and its port 0.45 m up), `plates` / `buttons` `[{id, min, max}]`, `geometry`
  `[{id, kind: door|bridge|wall, a, b, one_way, safe, plate | button}]` (no `a`/`b`: the collision's segment of that id),
  `platforms` `[{id, a, b, travel, period_steps, phase_steps}]`, `tower_lamp`.
- `"regions"` `[{id, x, camera_x, look, entry, door, door_reach, seam, entry_checkpoint}]`: each placed thing belongs to
  the region its x lies in, at most one arena per region, regions do not overlap.
- `"seams"` `[{id, at, z, depth_offset, bridge, asset, title, hour_tag, memory_title, secret, dungeon, reach}]` and
  `"townsperson"` `{asset, x, z, name, before, after, talk_range}` (texts `["Turkish", "English"]`): **written into the
  five chapter files from the shell's tables** (the test compares them with the tables' numbers).
- `"updrafts"` `[{x0, x1, top_y, up_speed, accel}]`: Kapadokya's column is in `probe_chapter2.json` (76.3 - 79.1 m, top
  2.9, 1.7 m/s, 30 m/s^2), stepped by the lab in live play and records alike; the shell's live `set_updraft` is ignored
  where the chapter has one (ruling 28).
- `lab.strip.gate` `[x, y]`: the east gate. Without it `play_gate_point` takes the street region's rightmost low safe
  floor less 0.85 m, **with no x limit** (the lab's `x < 160 m` went; the five chapters' gates are where they were:
  their floors end at 104 - 107 m).
- `Strip::probe` (the stem, set by the loader), `Strip::probe_hash` (`play_strip_hash` as read: collision, strike world,
  play data, switch, start).

**3. Checkpoints and death** (st_combat's rules; the loop's part): an unlit-to-lit lamp saves the checkpoint (and the
gear's chapter checkpoint id); each lamp gives +2 flames once a life (a lamp put out and lit again: a checkpoint again,
no heal; tested); at no flames she kneels, the fade runs, and the loop wakes her at the checkpoint lamp's foot: the
breath ends (Placed), the body is placed **keeping its step** (`place_body` in a combat chapter: the strike's monotonic
kindle clock - a lamp lit after her wake is younger than one lit before, tested; R1.4), the strike is put away, Lokum
placed beside her, every region's foes back (st_combat resets hers, the loop the others); lamps keep their flames,
nothing she owns is lost. Entering a dungeon saves its entry as the checkpoint (10). "Son fenere don" (`back_pressed`)
places her at the checkpoint without a death.

**4. Geometry and input.**
- The id -> segment table (`LabPlay::geometry`): the data's doors, bridges and walls (a named barrier is taken over by
  its id), the platforms, two gate rows per arena (`gate.<region>.0/1`), one row per cracked floor (`floor.<id>`). Every
  row is a segment of the lab's collision found again by its name (`Collision::names`), so an index never changes; a row
  not there is collapsed to zero length (`b = a`), never erased. A platform's ends move each world step on a there-and-
  back path and its `velocity` is set from the step's displacement, so the body rides it (st_body). Doors and bridges
  follow the plates Lokum holds (and pressed buttons), the gates follow `CombatOut::gates`, a floor goes when broken.
  `FeelLab::set_strip` puts the rows back into a replaced collision (an F5 reload, the shell's added Time Bridge).
- Inputs: `LabInput` gains `focus_held` (F), `wave_pressed` (R), `lokum_pressed` (Q), `forge_pressed` (U), `screen`
  (a screen open) and `back_pressed` ("Son fenere don"); record letters `F R Q G M L` appended after `A`; E (the lab's
  hands) interacts in a combat chapter: the townsperson's talk, a seam house's dungeon, its exit door, the other
  house's small memory room - nearest first, one meaning. U opens the forge's page within 2 m of a lit lamp or at the
  townsperson; the page holds the fight and reads W (up), S (the held down's edge), the strike or jump (Enter) and the
  cap, U or E (close).
- Ruling 23: `FeelLab::set_screen(bool)` sets `LabInput::screen` on every step of a frame (recorded as `M`); in a
  combat chapter such a step holds the fight whole (no feedback step, no body, nothing of the fight; the drawing holds as
  in a hit-stop). Ignored while her light is out: the fade is the fight's own curtain and her wake must come.
- Record format 5 (`feel_record_format_combat`): `strip probe`, `probe <stem> <hash>`, `combat <seed>`,
  `gear <gear_record_text>`, `abilities <keys>|-`; `FeelReplay::begin` plays it only on that strip (hash) with the
  record's gear and seed; `feel_tool replay` loads `<data>/<probe>.json` (and combat.json, gear.json) first. Formats
  1 - 4 refuse the new letters.

### Tests and records

- `native/demo/test_play.cpp`, `play_tests` in every configuration (16 tests): off_nothing_runs, data_reads,
  data_refused (12 kinds of bad data), chapters_seams_and_townspeople (the five files against the shell's tables),
  gate_without_limit (a 175 m street: 174.15), updraft_is_data, dash_is_the_body, checkpoint_heals_once,
  death_and_wake (with Lokum's golden shell stopping one blow, the wake through an open screen, the kindle clock),
  back_to_the_lamp, breath_and_hitstop (a pogo links, the same crate repeats, a grounded hit does not; the freeze),
  geometry (the lift at y 2.0 and 2 m/s after 60 steps; Lokum's shell on the plate collapses the door and raises the
  bridge, she walks through, Q shuts it; the slam breaks the cracked floor and she falls in the pit),
  interact_and_regions (talk, enter, the dungeon's camera and checkpoint, the door back, the small room, the guardian's
  gates at x 220), screen_and_forge (120 held steps move nothing; the staff bought for 60 sparks; a refusal; U closes),
  record_format_5 (header, letters, replay with the record's gear, refused elsewhere), first_record.
- Core: `body_15_15_a_placement_keeps_the_kindle_clock_in_a_combat_chapter`, `body_15_25_segment_ids_survive_the_parser`
  (test_body.cpp), `breath_15_11_the_fights_links` (test_breath.cpp).
- **The first combat record** `native/demo/play_first_record.txt` on `native/demo/probe_play_test.json` (the tests'
  strip): lamp_b lit (the checkpoint), the moth hit 5 times, the beetle's armour blocks 17 strikes, she is hurt until her
  light goes out (Lokum's golden shell stops one blow), she wakes at lamp_b, then pogoes the beetle twice from above.
  3303 steps, digest **`c43c834bfb2b6dff`** (pinned in `test_play.cpp` and the Makefile's `DIGEST_PLAY_FIRST`); played
  twice to the same text, compared with the committed file and replayed by `feel_tool` (which loads its probe) in every
  configuration. Regenerate: `make -C native/demo play_record`.

### What is left or weak

- `native/demo/play_first_record.txt` and `native/demo/probe_play_test.json` are new and still untracked: the next
  snapshot must add them (the lab suite compares its play with them in every configuration).
- **The Memory Bell's reward** (§10: ringing it after the guardian gives a core, the ability and wakes the Time Bridge)
  is not wired: the shell still decides the bridge in its small rooms; a dungeon's bell, its ability grant and the
  bridge as a geometry row are the next step (data hooks exist: a `bridge` row can name a plate or a button only).
- Platforms move on a straight there-and-back path; turning gear platforms are not modelled.
- Kapadokya's column keeps v1.0's numbers (1.7 m/s at 30 m/s^2 against v1.0's 34 m/s^2 fall); the rework's fall is
  107 m/s^2, so it slows her fall and no longer floats her. Measured with the lab (a standing full jump inside the
  test's column): top 2.443 m and 87 steps in the air, against 2.400 m and 61 steps without it. Its numbers are the
  content pass's to tune (whether she still crosses Kapadokya's second gully on it was not measured).
- Lokum's "out of view" is a data half-width about her (7.5 m), not the drawn camera (records never depend on the
  camera).
- A light out resets the foes of every region (the design's "zone" read as the chapter).
- The moved texts keep the shell's ‘ ’ quotes (ruling 36 lists only · — … “ ”: for the content pass).
- The sandbox's balance tables (`gameplay__PROGRESS.md`) were measured with the stand-in dash and the old movement; the
  play check builds and plays with the body's dash now but was not re-run across its 240 fights.

### Checks (2026-12-01, after the disk-full window; `nice -n 10`, at most 2 jobs)

- `make -C native test JOBS=2`: the lint's self-test 59 / 59, the lint, `make headers`; **561 tests, 0 failed** in each
  of gcc17, gcc20, clang17, clang20, asan and libcxx ("all 6 configurations passed").
- `make -C native combat-test`: [gcc20] **148 tests, 0 failed**; every one of the 24 sandbox scripts passes with and
  without `--data` (48 runs, `build/st_combat_sandbox`).
- `make -C native/demo test JOBS=2`: **all five configurations passed** (gcc17, gcc20, clang17, clang20, asan). In
  each: A, B, goal and the showpiece replay to `d7c27cca8c3a693b`, `49e19c47460284cd`, `3b3a1a6e86e4e6de`,
  `a497135f402f0e0f` (also with her measures, breath style on and off); `play PASS: 16 tests, 155 checks, 0 failures`;
  the first combat record is played to the committed text (3303 steps, digest `c43c834bfb2b6dff`) and `feel_tool` loads
  its probe and replays it byte for byte. The phase B trace is byte-equal across the five.
- `/opt/sunturn/venv/bin/python native/lint_core.py`: 96 files, 0 findings; on `Shell/Demo`: 19 files, 0 findings.
- `native/mock_compile.sh` (MOCK_JOBS=2; the shell includes the lab's header): all 25 shell files pass in every mode (108
  compiles); `uht_lint`: 0 errors, 11 warnings, none about a file this work touches (GC notes in shell headers, system
  headers, ini lines). The mutation self-test (`--selftest`) was not run.
- Machine note: the first full core run (20:23) stopped at "No space left on device" (the shared disk, 20:20 - 20:30).
  Every check above was run again after the director freed it; the files written in that window (this report, the
  notes in `native/INTEGRATION_NOTES.md`, `native/demo/README.md`, `gameplay__PROGRESS.md`) were checked whole.

### For engineer B (the world view: every new field of the lab's state the view needs)

All through `FeelLab::play()` (`const stdemo::LabPlay&`, `Shell/Demo/st_play.h`); presentation only reads it.
- `begun()`; `region()`, `region_count()`, `region_def(i)` (`look`, `camera_x_lo/hi`, `entry`, `door`, `seam`),
  `region_state(i)` (`world`, `arena`, `gate_geometry`, `keeper_beaten`); `world()` = her region's `st::CombatWorld`
  (foes, projectiles, sparks, breakables, hazards, bulbs, the keeper).
- Her: `her()` (`st::LaleCombat`: flames, max_flames, energy, act, act_steps, move, invulnerable_left, checkpoint),
  `mods()` (`staff_level`: the slash's colour, ruling 19), `dash()` (`st::DashView`), `engaged()`.
- `out()`: the last world step's `st::CombatOut` (events, `camera_kick` - already added to the lab camera x D/15.8 -,
  `fade`, `arena_on/x0/x1`, `gates`, `slow_left`, `forge_lamp`). It is kept through hit-stops and screens; `report()`
  says whether this step was a world step (`world_step`), held, frozen, and what E did.
- The core's views: `st::combat_view(play.world(), play.her(), play.data(), play.mods(), view)`, `st::keeper_view`,
  `st::lokum_view(play.lokum(), play.lokum_tuning(), view)`.
- Lokum: `lokum_on()`, `lokum()`, `lokum_world()` (plates held, buttons), `lokum_out()`.
- The forge: `forge_open()`, `forge()` (`st::ForgePage`: title, wallet, slots, rows with name / sentence / level /
  price / next / state / reason, selected, help - Turkish first unless `set_language(1)`); `gear()` (wallet: the spark
  count for the HUD).
- Geometry: `geometry_count()`, `geometry(i)` (`id`, `kind`: door / bridge / wall / gate / cracked_floor / platform,
  `shape` = where it is when there, `there`, `segment`); the gates' mesh rise is `out().gates[k].shown`.
- Data: `chapter()` (the `PlayChapter`: seams, townsperson, regions, arenas, plates, ground lamps are ordinary lamps of
  `FeelLab::world()` with a port 0.45 m up - a `pk_prop_ground_lamp` there).
- The camera: its x clamp is her region's (`FeelLab::camera()` already applies it); `FeelLab::gate_point()`.
- A screen-held step reads `frozen()` true (the drawing holds as in a hit-stop).

### For engineer C (every new lab call and input the shell must make)

- **Data:** read `combat.json` and `gear.json` and call `FeelLab.set_play_texts(combat, gear, messages)` once (before
  `init`, or before a restart: it takes effect at the next one). Set `Strip.probe = <the probe's stem>` before `init`.
- **Gear and saving:** at start `st::gear_from_progress_text(file, gear, log)` -> `FeelLab.set_gear(gear)`; save when
  `play().report().gear_changed` (never in a replay) with `st::gear_progress_text(old_text, play().gear())`, a temp file
  then a rename.
- **Inputs** (LabInput, combat chapters): `up_pressed / up_held` = W, `dash_pressed` = Left Shift / RB, `focus_held` = F
  / Y, `wave_pressed` = R / B (R is no longer "back"), `lokum_pressed` = Q / LT (no more chime and hint there),
  `forge_pressed` = U (and Tab's forge page at a lamp or the townsperson), `hands_pressed` = E / D-pad up (interact),
  `back_pressed` = the pause screen's "Son fenere don". On the open forge page: W -> `up_pressed`, S -> `down`,
  Enter / left click -> `strike_pressed`, Esc / right click -> `cap_pressed` (or `forge_pressed`).
- **Screens (ruling 23):** `FeelLab.set_screen(true)` every frame the title, the book, the pause, the settings, the
  townsperson's talk, the finale or a small memory room is open; false otherwise (never during a replay: the record
  carries its own `M` steps). Not for the death fade: draw the curtain from `play().out().fade` (the lab ignores the
  hold while her light is out). The shell's `LabInput` builder (`SunturnProbeDemo.cpp`, where `In.hands_pressed` is
  set) gains the six new fields.
- **E:** `play().report().talk` -> open the talk; `.room` / `.room_seam` -> the house's small memory room; enter and
  leave a dungeon are the lab's own placements (no teleport in the shell). The prompt: `play().interact_now(body, &subject)`.
- **Seam houses and the townsperson:** read `FeelLab.strip().play.seams` / `.townsperson` instead of
  `SetupFeelDioramas`'s `AddDio` calls and `NpcDefs` (same numbers and words; `reach` 4.1 = the shell's `BestDist`).
- **The gate:** replace the two `x < 160` searches (`SunturnProbeDemo.cpp` ~2202 and ~3987) with
  `FeelLab.gate_point(G)`.
- **Kapadokya's column:** the probe carries it; stop calling `set_updraft` with `SunturnProbeSeams.cpp`'s constants (the
  lab ignores a live column where the chapter has one); the whisper and the embers can read `strip().play.updrafts`. It
  now acts in replays too (the shell's `!bReplayStarted` guard on it goes), so a chapter 2 record replays with the
  column it was played with.
- **Lokum** in a combat chapter: draw `st::lokum_view(play().lokum(), ...)` instead of `UpdateFeelLokum`.
- **The chapter's end** in a combat chapter: `play().chapter_end(FeelLab.world())` (the tower lamp after the keeper,
  ruling 16) instead of `goal().stage == Done`.
- **Replays:** a format-5 record (`-SunturnDemoReplay`) names its probe: load that probe's strip (and
  `set_play_texts`) before `FeelReplay::begin`, which refuses another strip.
- **The arena camera:** `play().out().arena_on`, `arena_x0/x1` (21.0 m, ruling 20).

---

## Engineer B: the view, the test chapter, the records

Owns: the brief's items 5 and 7 (the world view for the shell, `Content/Sunturn/Data/probe_combat_lab.json` and its
records), the Memory Bell's reward and the turning platforms in `LabPlay`, the play check's re-run, the lab's pose kinds
for the new verbs (ruling 31) and the body view's squash (ruling 29); `Shell/Demo` (with st_play), the lab's Makefile
and tests, Core only where a rule needs it (said why), this section.

### Plan (2026-12-01, 20:45)

1. **The Memory Bell (design 10) in `LabPlay`, data first** (below, for the content pass), then its tests.
2. **Turning platforms** beside the straight ones (a circle or an arc about a centre, constant angular speed, the
   period and phase from data; she rides them by their velocity), tests.
3. **The play check's 240 fights re-run** after the dash change, the numbers against `DIRECTOR_NOTES.md` 69.
4. **The world view** (`Shell/Demo/st_play_view.{h,cpp}`, new): foes and keepers as parts (asset ids of design 16,
   transforms from their state), projectiles, sparks as light, slash arcs, rings, gates, Lokum's pose, the HUD numbers,
   the forge's lines, the help strip; culled by the camera, counted (no silent cap); the shell's glow ids kept apart from
   the lab's. The lab's figure gains pose kinds for the new verbs (ruling 31); the body view a squash (ruling 29).
5. **`probe_combat_lab.json`** and its records through the real loop (foes, the keeper at staff 1 with five flames,
   Lokum's acts, the forge, a death and a wake), digests pinned; drafts at four moments, looked at.

### For the content pass: the Memory Bell's data (fields and meaning; written 20:45, before the code)

A dungeon region of `"regions"` carries its bell:

```json
{"id": "dungeon", "x": [200, 262], "camera_x": [208, 254], "look": "memory", "entry": [203, 0],
 "door": [201.5, 0], "seam": "seam_a",
 "bell": {"point": "memory_bell", "ability": "ember_dash", "cores": 1, "bridge": "time_bridge",
          "reach": 1.5, "reach_up": 1.5}}
```

- `point` (required): the id of a strike point of kind `"bell"` in the probe's `"strike": {"points": [...]}` (A9.1:
  `{"id": "memory_bell", "kind": "bell", "at": [x, y]}`, `at` the bell's mouth she strikes), inside the region's x range.
- `ability` (required): the chapter's ability for good, by its key: `"ember_dash"` (I Kor Atilmasi), `"sun_slam"` (II
  Gunes Cakilmasi), `"echo_cut"` (III Yanki Kesmesi), `"slow_parry"` (IV 05:17 Agir Cekim), `"seal"` (V Gundondu
  Muhru).
- `cores` (optional, default 1): mainspring cores it gives. **The director's answer (21:10):** one core a dungeon, and it
  comes from the bell (design 10's "a core" and 8.1's "a guardian 1" are the same core: the bell rings only after the
  guardian falls). So every guardian's `reward_cores` is **0** in combat.json and the compiled defaults (their 25 sparks
  stay); the keepers keep 1 (done 21:12; `test_boss.cpp` and `keeper_muhafiz_saatli.txt` follow, each with the reason).
- `bridge` (optional): the id of a `"combat"` `"geometry"` row of kind `"bridge"` with its own `"a"` and `"b"` (no plate
  or button needed): the Time Bridge outside. It is there from the ring on, and at every later start of the chapter
  (because the gear then owns the ability: the save is the gear's).
- `reach`, `reach_up` (optional, 1.5 m and 3.0 m): E rings it while her feet are within `reach` of it in x and the bell
  hangs at most `reach_up` above her feet (and at most 0.5 m below them).

**How it rings:** E (nearest first, like the house's door and the exit) within reach, or her strike meeting the bell
(a sweep's contact on that point: the bell sings as any bell). **Only after the region's guardian is beaten** (the
arena of that region, beaten in this sitting or recorded as beaten in the gear's chapter progress); a region without an
arena: at once. Before that the bell only sings and gives nothing. **What it gives, once** (when the gear does not own
the ability yet): the cores, the ability (`gear_grant_ability`, the fight's mods at once), the bridge row there; the
shell saves the gear (`report().gear_changed`) and reads `report().bell_rung` (the region) for its sound and words.
Rung again later: it sings, nothing more.

**Gates by an ability** (V: "Gundondu Muhru opening the last keeper's gate"): a `"geometry"` row of kind `"door"` may
name `"ability": "seal"` instead of a plate or a button: it stands until she owns that ability and is open from then on
(a bridge row may name one too: there while she owns it). The keeper's own arena keeps `"requires": "seal"` (the
fight does not begin without it).

### Log

- **20:45** Read the brief, the design (15, 16, 17), the reports and A's notes. The bell's data above.
- **20:51** The bell and the turning platforms are in `LabPlay` (`Shell/Demo/st_play.{h,cpp}`), as written above:
  `PlayRegion::bell` (`PlayBell`), `PlayInteract::Ring`, `report().bell_rung` / `bell_waits`, `bell_ready(region)`; a
  geometry row's `"ability"` (`PlayGeometryDef::ability`); platforms gain `"path": "line" | "circle" | "arc"`,
  `"centre"`, `"sweep_deg"` (arc), `"clockwise"` (circle) beside `period_steps` / `phase_steps` (a circle: one turn a
  period; an arc: there and back a period; the radius and the starting angle are those of its middle at "a"/"b"; kept
  level; the deterministic angle functions `st::det_atan2_deg` / `det_dir_from_deg`). A probe without them keeps its hash
  (the first record's header is unchanged). Tests (test_play.cpp): `bell_rings_after_its_guardian` (20 checks: waits
  before the guardian, rung by E and by her strike, once, the core, the ability, the mods, the bridge, the seal's door, a
  later start, a gear set mid-session, five refusals), `turning_platforms` (12: a quarter, half and whole turn, clockwise,
  the phase, the arc, level, the chord's velocity 1.57 m/s, she rides half a turn on it every step to its top, one
  digest twice). gcc20: 18 tests, 185 checks, 0 failures; the first record still `c43c834bfb2b6dff`.
- **20:51** The play check re-run (below, "The play check after the dash change").

### The play check after the dash change (2026-12-01, 20:50 - 21:05)

`make -C native play-check && python3 native/sandbox/play_check.py --seeds 8 --scripts <dir>` (the balance pass's
protocol: 10 fights x 3 players x seeds 1 - 8, every fight written as a sandbox script and replayed to the player's own
digest) on the integration copy, where the sandbox steps the body's own dash (A, 20:13) and phase 1's movement. The
targets (`DIRECTOR_NOTES.md` 69, its second ruling): the competent player at the chapter's gear I 50 - 80 s, II 60 - 90,
III 70 - 100, IV 80 - 110, V 100 - 150, guardians 30 - 50; the naive player and the masher lose every fight.

**Before (the data as it came, seeds 1 - 8):** I 100.7 s (68.7 - 131.1, 4.0 flames lost, 41 % of the damage in kneels:
**missed**), II 47.1 (**missed**, short), III 98.1, IV 116.2 (**missed**), V 120.4, Saatli 46.9, Kapadokya 42.5, Kyoto
56.9 (**missed**), Prag 76.0 (**missed**), Kuzey 48.3 with **the naive player and the masher each winning 1 of 8**
(**missed**). Every other spammer lost. The competent player now loses more flames than the balance pass measured (I:
4.0 a fight against 0.6): it is hit more with the body's dash (no stand-in) and phase 1's jump and fall, heals more and
hits less, so the fights grew long; the spammers do not dodge and did not change.

**What I changed (data only, combat.json and the compiled defaults `st_boss.cpp` `keeper_defaults`; the reason is in
combat.json `keeper_framework.about`):** I's health 160 -> **100**; II 62 -> **105**; IV 275 -> **245**; the Kyoto
guardian 235 -> **175** and its bar 12 -> **16**; the Prag guardian 295 -> **210** and its `gear_press` blow **heavy**
(2 flames); the North's guardian 460 -> **430** and its `single_slash` blow **heavy**. Why the two heavy blows: health
alone could not meet both targets there - the masher (hammering at the guardian's feet) deals 11 - 12 health a second and
lives 15 - 19 s, the competent player (dodging) only 4 - 5; with a heavy blow at its feet the masher dies sooner while the
competent player parries or dodges it (design 5.1: "a keeper's heavy blow 2"). Tried and not taken: Prag at 220 / 200 /
190 (the masher won 14 / 5 / 5 of 32), Prag with a bar of 20 (the masher still 5 of 32), Kuzey with a bar of 20 (the
naive player won 4 of 32), Kyoto 170 (the masher 2 of 32). Nothing else changed (her strikes, energy, the framework,
tells, recoveries, every other keeper).

**After (seeds 1 - 8 | seeds 9 - 32; median of the competent player's wins; every fight's script replays):**

| fight (staff, vessel) | health | competent | target | naive / masher |
|---|---:|---|---|---|
| I 05:17 Golge Bekcisi (1, 1) | 100 | 8/8, **65.2** s (49.0 - 97.4), 3.1 flames lost, 35 % in kneels / 24/24, 64.5 | 50 - 80 | lost 32/32 each |
| II Kizil Ruzgar (2, 2) | 105 | 8/8, **75.5** / 24/24, 73.6 | 60 - 90 | lost all |
| III Can Golgesi (3, 3) | 480 | 8/8, **98.1** / 24/24, 93.3 (unchanged) | 70 - 100 | lost all |
| IV Cark Ustasi (4, 4) | 245 | 8/8, **107.0** / 24/24, 106.5 | 80 - 110 | lost all |
| V Gundondu'nun Golgesi (5, 4) | 1200 | 8/8, **120.4** / 24/24, 119.3 (unchanged) | 100 - 150 | lost all |
| g. Saatli (1, 1) | 135 | 8/8, **46.9** / 24/24, 47.8 (unchanged) | 30 - 50 | lost all |
| g. Kapadokya (2, 2) | 95 | 8/8, **42.5** / 24/24, 43.5 (unchanged) | 30 - 50 | lost 8/8; **the masher won 3 of 24** on seeds 9 - 32 (2 of 24 in the balance pass) |
| g. Kyoto (3, 3) | 175, bar 16 | 8/8, **48.0** / 24/24, 44.4 | 30 - 50 | lost all |
| g. Prag (4, 4) | 210, heavy press | 8/8, **50.4** / 24/24, 54.1 | 30 - 50 | lost all |
| g. Kuzey (5, 4) | 430, heavy slash | **7/8** (lost 1 at 25.5 s), **45.5** / 24/24, 45.1 | 30 - 50 | lost all |

Targets met on the protocol's seeds 1 - 8 but: the Prag guardian sits on the band's edge (50.4 s; 54.1 on seeds 9 - 32:
its fight is bimodal, 24 - 76 s); the competent player loses 1 of 8 to the North's guardian (its heavy slash); the
Kapadokya guardian (data unchanged) still falls to the masher 3 times in 24 on the robustness seeds (the balance pass's
known weak point: a floating guardian the masher reaches with up-slashes). Checks after the change: `make -C native
combat-test` 148 / 0 (test_boss.cpp's tables follow the data, each with its reason); all 24 sandbox scripts pass with and
without `--data` with one digest (the three keeper scripts' "health went down" expects follow: < 99, < 105, < 245).

### Log (continued)

- **21:12** The director's ruling on the bell's core applied: the five guardians' `reward_cores` 1 -> 0 (combat.json,
  `st_boss.cpp`: `identity` gives a guardian 0 and each guardian's block says so); `test_boss.cpp` expects 1 for a keeper
  and 0 for a guardian; `keeper_muhafiz_saatli.txt` expects `cores == 0` after its guardian (it was 1). `make -C native
  combat-test`: 148 / 0; the 24 sandbox scripts pass with and without `--data`, one digest each.
- **21:23** The world view (item 5), written and compiled (gcc20, every lab suite green): `Shell/Demo/st_play_view.{h,cpp}`
  (new). `play_view(lab, view)` fills a `PlayView`: foes and keepers as **parts** with the asset ids of design 16
  (`pk_foe_<kind>_<part>`, `pk_keeper<n>_<part>`; guardians wear their chapter keeper's parts at 0.6 with their own
  tint), posed from their state (the moth's and the crow's wings at 10 Hz, folded for a dive; the beetle's claws open
  through its tell, its hop, on its back when flipped; the crow's head; a keeper's weapon arm sweeping from its tell's
  key to its blow's along an active beat, the other arm, its lean and crouch, the cloak opening, the kneel, its intro and
  its breaking into light, III's shadow copy and its shimmer); projectiles as `pk_fx_*` meshes (the fire column and the
  sparks as light); the props (`pk_prop_arena_gate` rising with the fight, crates, pogo bulbs swinging, weight plates
  pressed when held, plate doors and bridges as one leaf on its hinge, gear platforms turning, ground lamps' cups);
  Lokum (`PlayLokum`: walk, wait, withdrawn, sliding, on a plate, the golden flash; his part at 0.80 x, the candle and
  its trail as light); her slash (`PlaySlash`: the move, the arc's angle, mirrored for combo 2, age 0 - 14 steps, scale
  reach / 1.75, the staff level's tint copper -> sun-white, ruling 19) and rings (`PlayRing`: a lamp's ring of light, a
  parry, a reflection, a slam's shock) from a small presentation memory in `LabPlay` (`fx()`, held by a hit-stop as the
  fight is); the HUD's numbers (`PlayHud`: flames and max, energy, focus, aura, fade, the keeper's or guardian's bars and
  names, sparks shown 3 s after they change, cores, fragments, what E and U would do and where the pill hangs, the help
  strip's first minute). `play_forge_lines(page, out)` (the panel's lines, each split into Turkish and English at the
  forge's " · ") and `play_help_lines(out)` (design 2's keys, Turkish first). Every list has a stable id block
  (`play_view_dynamic_base` 30000, `play_view_glow_base` 26000, `play_view_light_base` 5400), counts `culled` and
  `dropped` (no silent cap), and keeps only what lies within the camera's half width at 21:9 plus 3 m.
- **21:23** The lab's own world view (`FeelLab::world_view`): its glows now carry ids `lab_glow_id_base` (20000) + index
  (the shell's `600 + id` lands at 20600+, above every glow id it picks by hand: 690 - 1451); its moving parts have stable
  ids (`lab_part_id_base` 40000 + a strike point's index x 6 + k, then the posts, the pigeon, the birds); strike points
  and standing pieces beyond the camera's half width at 21:9 plus 8 m (a lamp light's reach) are culled
  (`LabWorldView::culled`); a full list counts what it could not hold (`parts_dropped`, `glows_dropped`,
  `lights_dropped`); `set_view_cull(false)` gives a tool (and three phase B tests that count the whole strip's pieces) the
  whole strip. A ground lamp's port (`PlayChapter::ground_lamps`) shows its flame, marks and light in its cup, unswung,
  with no lantern shapes (the fight's view stands `pk_prop_ground_lamp` there).
- **21:23** Ruling 31: `PoseKind` gains `Hurt, Focus, LightOut, UpSlash, Pogo, Combo2, Combo3, Wave, Parry` (appended);
  `FeelLab::read_pose_kind` reads them from the fight in a combat chapter (a parry for 12 steps after the blow was met);
  the Mannequin style has a Tier 0 pose for each; the living figure draws the hurt (thrown back, arms up), focus (one
  knee down, the staff planted upright in both hands), her light out (both knees, head bowed, the staff leaning) and the
  wave (a lunge, the staff thrust ahead in both hands) as targets of their own, and aims a sweep that meets no strike point
  where its move goes (the up-slash overhead, the pogo under her feet, combo 2 back low, combo 3 long and down). Ruling
  29: `LabBodyView::scale_x / scale_y` (about her feet): a hard landing 0.92 for 4 steps and back over 4, a take-off 1.06
  gone in 10, x widening by half of what y loses; the shell multiplies them into her 0.78 picture scale (the staff never).
- **21:35** The combat test chapter (item 7): `Content/Sunturn/Data/probe_combat_lab.json`, written by
  `native/demo/make_probe_combat_lab.py` (`make -C native/demo probe_combat_lab`; the lab suite fails when the file differs
  from what the script writes). A white test rig like `probe_lab.json`, never a chapter of the game. The street (x 0 -
  124, floor y 0): ground lamps (`lamp_start` 4 and `lamp_forge` 13 lit at 18:30, `lamp_1` 8, `lamp_2` 45, `lamp_3` 81
  lit, `lamp_tower` 120: the chapter's end), the townsperson at 17 (the forge's second door), two seam houses (the
  Clockmaker's House at 21: the dungeon; the Bakery at 30: a memory room), a moth (27), two beetles on patrol (30, 41.5),
  a crow (55) and the marked elder moth (58) over a one-way balcony (47 - 61), two crates, the weight plate (34.5 - 35.5)
  and its 7 m door at 38, the pit (66 - 78, 2.6 m deep) with the pogo chain's four bulbs over it and the Time Bridge (the
  bell's), 05:17 Golge Bekcisi's arena (86 - 114). The memory dungeon (x 200 - 264): its door, a lamp, the turning gear
  platform (a circle about (212, 3.4), 600 steps a turn), the guardian `muhafiz_saatli`'s arena (220 - 248) and the
  Memory Bell at (256, 2.2) (Kor Atilmasi, one core, the Time Bridge). Lokum at 0.8 with his 18:30. Tests:
  `native/demo/test_combat_lab.cpp` (new; `combat_lab_tests`, in every configuration of the lab suite).
- **21:35** Its six records through the real loop (`FeelLab::step`), each played twice to the same text, the committed
  file compared with what each configuration writes and replayed by `feel_tool` byte for byte (it loads their probe),
  the digests pinned (`test_combat_lab.cpp` and `DIGEST_LAB_*` in `native/demo/Makefile`; `make -C native/demo
  combat_lab_records` rewrites them):

  | record | steps (s) | digest | what it shows |
  |---|---:|---|---|
  | foes | 12263 (102.2) | `12b9f61ab39320b8` | a competent scripted player (it sees each foe's next steps on a copy) lights `lamp_1` and breaks both moths, both beetles, the crow and the marked elder (its fragment); hurt 2, parried 3, a reflection, 12 sparks gathered, her light never out |
  | keeper | 10706 (89.2) | `edfb2726b63c6292` | the play check's own competent player (`native/sandbox/play_check_players.h`, now shared) wins 05:17 Golge Bekcisi at staff level 1 with five flames: **the fight 82.2 s**, hurt once, 6 parries, 2 kneels; the tower lamp after it (the chapter's end) |
  | lokum | 3332 (27.8) | `3843236d0bfed623` | his shell flips `beetle_1` and she breaks it on its back; the springboard bounces her; his shell on the plate holds the door open and she walks through |
  | forge | 352 (2.9) | `ec66d89d7fe848a7` | U at the lit forge lamp: the staff's second level (60) and Kivilcim Miknatisi (90) bought, worn, taken off and worn again; U at the townsperson opens the same forge (50 sparks left) |
  | death | 1837 (15.3) | `53ecae4ea9175513` | Lokum's golden shell stops one blow; then her light goes out and she wakes at `lamp_1`'s foot (x 8.0, the last lamp she lit) |
  | dungeon | 8667 (72.2) | `28f46c662a41fde6` | E into the Clockmaker's House, past the turning platform, the guardian beaten by the competent player (**52.0 s**, hurt 6, her light never out), the Memory Bell rung (Kor Atilmasi for good, one core, the guardian's 25 sparks, the Time Bridge over the pit), back out through its door |

  The old records replay unchanged in every configuration: the four lab records at `d7c27cca8c3a693b`,
  `49e19c47460284cd`, `3b3a1a6e86e4e6de`, `a497135f402f0e0f`, the first combat record at `c43c834bfb2b6dff`.
- **21:35** The keeper in the lab's loop against the sandbox: the same competent player, staff 1, five flames, seeds 1 -
  8 (`combat_lab_tests explore_keeper_seeds`): won 8 of 8 in **74.2 - 91.0 s** (median 83.3 s; hurt 0 - 4 times, 3 - 7
  parries, 1 - 2 kneels, her light never out), against the sandbox's 65.2 s median (above). Inside the brief's 60 - 120
  s; above `DIRECTOR_NOTES.md` 69's 50 - 80 s for keeper I. The lab's hit-stop holds 3.6 - 4.8 s of each fight (the
  sandbox has none); the other 14 s or so are not explained yet (not measured: the lab's strike timing and reach against
  the sandbox's, the walk into the arena, Lokum). The guardian in the dungeon record: 52.0 s (69: 30 - 50; the sandbox's
  median 46.9).
- **21:50** The drafts (`native/demo/draw_play.py`, new: a committed record replayed by the lab's loop to chosen steps,
  each frame dumped by `combat_lab_tests dump_view` and drawn in the game's frame, 1920 x 1080 from `FeelLab::project`;
  parts as stand-in boxes named by their asset ids, the HUD as the shell is to draw it). What I saw and fixed:
  - the keeper's stand-in rig tipped its whole body about its hips and sank its origin by the crouch: in a kneel its
    cloak and its halberd went a metre into the floor. Now its feet stay on the floor: the crouch squashes the cloak from
    its top and lowers what is above it, the lean bends the body at its hips (a keeper without a cloak squashes over its
    feet and leans from them at half the angle), the cloak's hem trails the lean a little, and the weapon arm swings
    forward rather than into the floor when the crouch lowers its shoulder (the stand-in's reach below the shoulder: 0.62
    of its height); the kneel's arms 40 / 30 (were 5 / 5). `view_fights` checks every keeper part's pivot and the
    halberd's foot above its feet in every frame of the keeper record;
  - the help strip (then all eleven verbs, two lines each) lay over the keeper's bars: replaced at 22:20 by the
    director's ruling below (the moment's lines only, at most four);
  - E's pill flashed over her mid-jump past a door: it now shows only when E would act (she stands, her light not out:
    LabPlay's own test for E; checked in every frame of the keeper record);
  - the draft drew only the help strip's Turkish lines: it now draws the moment's lines, one a verb, each faded by its
    alpha, with its reason as a small note of the draft's own.

  The four moments kept (in my scratch folder; `draw_play.py <combat_lab_tests> <record> <steps> <dir>` draws them
  again from the committed records; drawn last at 22:27 with the final view): **foes 1300** (10.8 s: her strike landing
  on a beetle, the copper slash arc, the hit's sparks along the blow, the beetle's flash, four flames of five; the help
  strip's three lines: jump (the start), F and R (the energy allows; a flame lost) - the strike's and the run's lines are
  already gone, used); **keeper 6000** (50.0 s: 05:17 Golge Bekcisi kneeling with its poise broken, its halberd lowered
  to the floor ahead of it, her third combo blow at its head, its name and bars at the bottom centre); **lokum 3140**
  (26.2 s: Lokum on the weight plate with his candle, the door open beyond, the beetle past it; R's line only - Q's
  stopped when he sat on the plate, where Q would call him back); **forge 120** (1.0 s: the forge's page: Atolye / The
  Forge, the wallet, the slots, the staff's next level greyed for the core it lacks, the charms and where the unfound
  ones are found, the selection's bar; no help lines while it is open).

### The director's three additions (2026-12-01, 22:05 - 22:30)

1. **An arena's fight begins only when her feet are on or near its floor.** Core (a rule: `st_boss.h`
   `arena_entry_band` / `arena_entered`, used by `st_combat`'s start): past `enter_x` **and** her feet's y within
   `"enter_y0"` - `"enter_y1"` of the `"arena"` (either may be given; the other keeps its default) or, without them,
   the floor -/+ `arena_enter_reach_y` (2.5 m, [arch]); `enter_y0` above `enter_y1` is refused. LabPlay folds the two
   into the chapter's hash only where given (old probes keep their hash: every record replays unchanged). Test
   (`test_play.cpp arena_waits_for_her_floor`, 9 checks): on a storey 4 m over the guardian's floor, past its enter_x,
   it waits (walking on too); down off the storey it wakes; on its floor at once; a data band of 3 - 6 m reverses both;
   the refusal; `arena_entered` alone at the band's edges.
2. **A found charm in a breakable.** `"breakables": [{..., "charm": "<charm key>"}]` (Core: `BreakableSpawn::charm`,
   read by `parse_combat_layout`; an unknown key is refused with the six keys named). When it breaks, LabPlay gives it
   to the gear (`st::gear_find_charm`: owned, not worn), `report().charm_found` names it and `gear_changed` asks for the
   save; a later sitting lays the world out anew, and breaking the niche again gives nothing more (the gear owns it).
   Folded into the hash only where used. Test (`test_play.cpp charm_in_a_niche`, 5 checks): Ayna Dislisi in a niche,
   given once with the save, a later sitting gives nothing, the refusal. With it the loot table's unread
   `guardian_cores` is 0 (combat.json and `st_foes.h`) and its about no longer says "a guardian 1" (the bell ruling).
3. **The help strip shows only what the moment teaches** (`PlayHud::help`, at most four `PlayHelpLine`s: the verb,
   why it shows, its keys, the Turkish, the English, an alpha; the shell draws "keys  tr · en" and nothing else). The
   choice, most urgent first: the strike while an awake foe is within 6 m (or the keeper's fight is on); the dash, the
   parry (any verb) where the chapter teaches it (combat `"teach": [{"verb": "dash", "x": [x0, x1]}]`, presentation
   only, not hashed: this chapter teaches the dash by the second beetle, 36 - 44, and the parry under the crow, 50 - 62,
   and in the keeper's arena); the run and the jump in the chapter's first minute; Q near a weight plate or a beetle his
   shell can flip while Lokum can be sent; U at a lit lamp or the townsperson, E at the townsperson; F when the energy
   allows a flame back, R when it allows the wave with a foe within 12 m. None while the forge's page is open or her
   light is out. LabPlay counts her uses of each verb (presentation memory, no digest: a second's walk, a jump, a strike
   begun, a dash begun, a blow parried - the parry is her strike meeting a blow, 5.5 -, focus begun, the wave cast, Q, E,
   U); after 3, 3, 4, 3, 2, 2, 2, 3, 2, 2 uses a verb's line fades out over a second and stays away for the sitting.
   `play_help_lines` stays as the pause screen's full list. Tests (`test_combat_lab.cpp help_moments`, 14 checks: the
   start at a lit lamp - run, jump, U; the run's line fading at alpha 0.5 a half second after it is learned and gone a
   second on; three jumps; U at the lamp, U and E at the townsperson, none with the page open; the dash's place by a
   beetle - strike, dash, run, jump, four and no more; the parry under the crow; the lokum and keeper records replayed
   with the view: Q 1563 frames, F 660, R 7695, the parry taught 1708, never a line without its reason, never more than
   four); `view` and `view_fights` check the same in their frames.

  Every record replays to the same digest (the six above, the four lab records, the first combat record).

### Checks (2026-12-01, 22:30 - 22:50; `nice -n 10`, at most 2 jobs, builds in my scratch folder)

- `make -C native/demo test` (gcc17, gcc20, clang17, clang20, asan): all green. play 20 tests / 201 checks, combat lab
  10 tests / 91 checks; the six combat lab records identical to the committed files in every configuration and replayed
  by `feel_tool` byte for byte, their digests also checked against `DIGEST_LAB_*` (the Makefile's pins are live now);
  the four lab records at `d7c27cca8c3a693b`, `49e19c47460284cd`, `3b3a1a6e86e4e6de`, `a497135f402f0e0f`; the first
  combat record at `c43c834bfb2b6dff`; `probe_combat_lab.json` identical to its generator's output.
- `make -C native test` (six configurations): 561 tests, 0 failed each. `make -C native combat-test`: 148, 0 failed.
- `native/lint_core.py` on Core (96 files) and on Shell/Demo (21 files): 0 findings.
- `native/mock_compile.sh`: every shell file compiles in every mode; its lint found two non-ASCII bytes of mine (the
  middle dot in two comments of `st_play_view.{h,cpp}`), now written as words: run again, all passed (its lint 0
  errors; the 11 warnings are older than this work). `native/mock_compile.sh --selftest`: 105 / 105 injected errors
  caught, the unmodified baseline passing. (The fix touched comments only; the suites above ran on the same code.)
- My scratch builds are deleted; the four drafts are kept outside the repository (the final report names them).

### For engineer C (the view's contract: `Shell/Demo/st_play_view.h`)

- **When:** every frame of a combat chapter, after `lab.step(...)`: `stdemo::play_view(lab, view)` into one kept
  `PlayView` (fixed arrays: 320 parts, 256 glows, 8 lights, 2 slashes, 8 rings); draw none of it while `view.on` is
  false. Log `view.dropped` when it is not 0 (never a silent cap); `view.culled` is what lay beyond the camera.
- **Parts** (`view.parts`): the dynamics map at `play_view_dynamic_base + id` (30000+); a static mesh by `asset`
  (design 16's ids: until a generated piece is imported, the shell's stand-in shape and one log line per missing id);
  location `100 (x, -z, y)` of `pos` (the part's pivot); rotation **from `rot`** (a quaternion in scene axes: in Unreal
  `(x, -z, y, w)`), not from the three angles (a posed part turns about more axes than they name); `scale` multiplies
  the mesh's own size; `flash` 0 - 1 the hit's white-gold emissive add; `tint_r/g/b` mixed in by `tint`; `fade` 1 - 0
  (a keeper gathering out of the stopped time, breaking into light; a slash's last steps). The slash (`pk_fx_slash_arc`,
  id 600) and the rings (`pk_fx_shock_ring`, 610+) are parts too; `view.slashes` / `view.rings` carry what their
  materials need (the arc's age of its 14 steps, the staff level's colour, whether it landed; a ring's radius and fade).
- **Glows** (`view.glows`): glow quads at `play_view_glow_base + id` (26000+): `size` (and `height` for a line),
  `angle_deg` (a streak), colour x `intensity` (already at the lab's gain and ceiling). **The lab's own glows** now carry
  `lab_glow_id_base` (20000) + index, so the shell's existing `600 + G.id` puts them at 20600+ (clear of its hand-picked
  690 - 1451); nothing in the shell needs to change for that.
- **Lights** (`view.lights`): point lights at `play_view_light_base + id` (5400+), `candela`, `radius`.
- **Lokum** (`view.lokum`): his pose (walk, wait, withdrawn, sliding, on a plate), feet, facing, `withdraw`, the walk
  cycle, the slide's spin, the golden shell's flash; his part `pk_lokum_tortoise` (id 430) is in `parts`, his candle and
  its trail in `glows`.
- **HUD** (`view.hud`): flames of `max_flames` and the energy bar top left; `focus`, `aura`, `kneel`, `slow`; `fade`
  (the screen to black when her light goes out); the keeper's or guardian's bars (`keeper_health`, `keeper_poise`) and
  its name Turkish · English at the bottom centre while `keeper`; the spark count while `sparks_shown` at
  `sparks_alpha` (3 s after it changes); cores and fragments; `prompt`: E's pill (`interact`: talk, enter, room, leave,
  **ring**; `at` in scene metres; only while E would act) and `forge` (U opens the forge here); `help` /
  `help_count`: the moment's lines (at most four, bottom right): draw each as its `keys`, two spaces, `tr`, " · ", `en`
  at its `alpha`; `why` is for the log. `play_help_lines(...)` is the pause screen's full list (each verb's Turkish
  line, its English under it).
- **The forge's page:** while `lab.play().forge_open()`, `play_forge_lines(lab.play().forge(), lines)`: a role a line
  (title, wallet, slots, row, the selected row, detail, reason), Turkish first and English under it, `can_act` for
  greying a row.
- **Her figure:** the new `PoseKind`s (ruling 31: hurt, focus, light out, up-slash, pogo, combo 2 and 3, the wave, the
  parry) come through `read_pose_kind` as before; `LabBodyView::scale_x / scale_y` (ruling 29) multiply into her picture
  scale about her feet (never the staff).
- **The bell:** `PlayInteract::Ring` (the pill hangs at the bell), `report().bell_rung` (the region: its sound and words;
  the gear changed, so save it) and `report().bell_waits` (rung before its guardian fell: it only sings).
- **A found charm:** `report().charm_found` (a `CharmId`): its words ("Ayna Dislisi" ...) and the save.
- **The lab's world view** now culls beyond the camera's half width at 21:9 plus 8 m (`LabWorldView::culled`) and counts
  what a full list could not hold (`parts_dropped`, `glows_dropped`, `lights_dropped`); its moving parts' ids are
  stable (`lab_part_id_base` 40000 + ...); a tool that wants the whole strip calls `set_view_cull(false)`.
- No new Unreal name came from me (no `docs/ue_api_facts.json` entry): all of the above is portable lab code.

### What is left or weak (engineer B)

- **Every part is a stand-in rig.** The pivots are the parts specs' fractions (keeper I's is the only keeper spec;
  the foes' are theirs) applied to each kind's size in the game; the real pivots come with the generated pieces'
  sidecars. Keepers II - IV have no cloak part, so they lean from their feet at half the angle; the weapon's reach
  (0.62 of the height) is a guess until the halberd's piece exists. The drafts draw boxes, not the meshes or the light.
- **The keeper in the lab's loop is slower than in the sandbox** (median about 83 s against 65 s, same player and
  seeds); inside the brief's 60 - 120 s, above 69's 50 - 80 s. The hit-stop explains about 4 s of the 18; the rest is
  not explained. If 69's band is to hold in the game's own loop, the keeper's health wants measuring there, not in
  the sandbox. The guardian in the dungeon record took 52.0 s (one seed; 69: 30 - 50).
- **The help strip's choices are mine where the ruling left room:** the distances (a foe within 6 m, the wave's
  target within 12 m, Lokum's task within 6 m), the uses that make a verb learned, the parry's line naming the strike
  ("Sol tik  darbeyi karsila · parry the blow": the parry is her strike meeting a blow). A player who never casts the
  wave sees R's line whenever the energy allows (7695 frames of the keeper record); the director may want lines to stop
  after a while unused too. The five chapter files have no `"teach"` rows yet (the content pass: the format above).
- The play check's remaining edges (above): the Prag guardian on its band's edge, the North's guardian beating the
  competent player once in 8, the Kapadokya guardian falling to the masher 3 times in 24 on the robustness seeds.

---

## Engineer C: the shell

Owns: the brief's items 4 and 6 (the controller; `Shell/SunturnProbeCombat.cpp` new: the fight on the screen), the
editor setup's routing and its safety, `Paketle.bat`'s guard for the creatures' parts, the PC brief
(`docs/handoff/briefs/rework_pc_round1.md`), the shell-facing portable helpers (`Shell/Demo/st_play_view` additions,
the lab's frame-merged report), their tests, this section and `integration__final.md`. Working copy
`/home/user/wt/shell` (base `b9d5611`).

**Sahip için (Türkçe):** Kabuk artık savaş bölümünü çiziyor: yaratıklar ve bekçiler parçalarından (parça yoksa gri
kutu, asla parlayan küre değil), vuruşun beyaz-altın parlaması, sol üstte alevler ve enerji, altta bekçinin çubukları,
yalnızca anın yardım satırları, demirci sayfası, ışığı sönünce perde. Tuşlar tasarımdaki gibi (F, R, Q, U, Shift,
W yalnız yukarı). Editör kurulumu artık başka araçların yaptığı kayıtları düşürmüyor, taşımıyor, kartların 2K
malzemesini değiştirmiyor; PC turu yalnızca yeni parçaları içe aktarıyor ve listenin yedeğiyle karşılaştırıyor.

### Plan (2026-12-01, late evening)
1. The portable seams the shell needs first, tested on Linux: the lab's report merged over a frame's steps (the shell
   runs 1 - 4 steps a frame), the arena camera (ruling 20), the stand-in boxes of every asset the view emits.
2. The controller of design 2 (item 4), its facts entry, the rumble page out of the pad and Shipping.
3. `SunturnProbeCombat.cpp` (item 6) and its wiring in `SunturnProbeDemo.cpp`; the scenery's per-part material
   instances (ruling 30); the gear's save; the sounds (ruling 32) and the glyphs (ruling 36) with `uht_lint` checks and
   self-test cases.
4. The editor setup (`_` folders skipped, the foes' emissive add), `use_enemies.py --check` in `Paketle.bat`.
5. The seven stills' switch, the records' steps for them, the PC brief; the mock compile and its self-test; the reports.

### Log
- **Frame report** (`st_play.h` `play_report_merge`, `FeelLab::play_frame_report / play_frame_events`): flags OR'd over
  the frame's world steps, the last interact / forge action / room, the first `region_from`, the last `region_to`,
  `bell_rung`, `bell_waits`, `charm_found`; the events of every world step. Test `frame_report` (`test_play.cpp`).
- **Arena camera** (`st_feel_lab.cpp` `step_camera`): 19 m on the street, 21.0 m while `out().arena_on` (eased in 0.6 s,
  out 1.0 s), the arena's middle framed (or her, clamped inside it). Test `shell_view` (`test_combat_lab.cpp`): 19 m,
  20.95 - 21.05 m in the keeper's and the guardian's fights, the arena framed in every frame, back to 19 m.
- **Stand-ins** (`play_part_box`): a box for every asset the view emits (the creatures' from the parts specs, the
  props' and solid projectiles' from their sidecars, keeper n by its height); false for the three light effects.
- **Controller** (`SunturnPlayerController.cpp`, `SunturnFrame.h`): W up only; Space / pad A jump; F / Y focus; R / B
  wave; Q / LT Lokum; U the forge; Left Shift / RB dash; E / V / D-pad up the hands; Tab / View the book; Esc / Menu
  pause; pad B back; Enter confirm; T the rumble page only `#if !UE_BUILD_SHIPPING` and only from the keyboard.
  `EKeys::U` added to `docs/ue_api_facts.json` (KNOWN, unverified).
- **`SunturnProbeCombat.cpp`**: the view's parts as dynamics by asset id (a missing mesh: a grey `shape_cube` of its
  stand-in box, logged once; a missing light effect not drawn), glows and lights; the HUD of ruling 22; E's and U's
  pills; the help strip (at most four lines, small, bottom right) and the pause screen's full list; the forge's page
  (the menus' pattern, Turkish first); the curtain (ruling 34); sounds mapped onto kept ones; the gear loaded from and
  saved to `Saved/SunturnProgress.json` (temp file + rename, never in a replay).
- **Scenery** (`SunturnScenery.cpp` `ApplyPartLook`): one dynamic material instance per slot, `EmissiveFactor` (the
  flash white-gold, the tint), `EmissiveStrength` 1, `BaseColorFactor`; logged once per asset (`part look: ...`).
- **`SunturnProbeDemo.cpp`**: the lab's new inputs; screens stop the fight (`set_screen`, ruling 23); keys a screen
  used never reach the lab (`bScreenUsedKeys`); the pause screen's "SON FENERE DÖN"; the forge owns its keys; the gate
  from `gate_point`; the seam houses and the townsperson from the data; Lokum's v1.0 walk skipped in combat; retired
  sounds and the music beds unwired; the header of ruling 22.
- **Checks in the mock compile:** `uht_lint` "retired-sound" (a retired id from `audio_manifest.json` wired in the
  shell) and "glyph" (a player string outside the Turkish / English letters and `· — … “ ”`); self-test cases for both.
- **Setup:** `_` / `.` folders never entered (the phase 1 round's bogus `model`); the foes' emissive add at import
  (`cards._foe_emissive_add`); `use_enemies.py --check` (17 parts, exit 0 / 2 / 1, Turkish lines) run by `Paketle.bat`.
- **Stills:** `-SunturnReplayStills=<step>:<name>,...` (non-shipping) and the steps found by replaying the records:
  chapter I 812 (the wide jump), 7412 (the dungeon), 12896 (the boss); foes 1300; forge 120; Lokum 1302.
- `Content/Sunturn/Data/chapter1_replay.txt`: a byte copy of `native/demo/chapter1_record.txt` the shell can replay
  (`-SunturnProbeFile=probe_feel`); the Makefile checks the copy in every configuration.

### The director's findings of 2 December and what caused each (fixed in the setup)
- **The townspeople dropped:** `runner._phase_discover` built the manifest only from the scan's files; the townspeople
  are dot-files the scan skips (their own tool imports them into `Gen/TripoNpcs`), so their entries fell out as
  "source file removed". Now every previous entry with no source in the scan is kept (intermediate manifests too).
- **Hero / diorama / kit / creature ids moved into `Gen/Meshes`:** the destination came only from the source's set
  folder (`config.mesh_root_for`), and every set without a root of its own goes to `Gen/Meshes`; the other tools' ids
  had no import-state record (imported as "new") or a record of an earlier run's stand-in import (rebuilt from it).
  Now an id whose previous entry names an existing asset in a cooked folder other than the setup's own for it is
  neither imported nor moved (`config.is_cooked_path`, `runner._held_elsewhere`), force included.
- **The bogus `model`:** the scan walked into `tripo_enemies/_raw` (fixed before: `_` / `.` folders are never entered).
- **The 17 chapter cards' 2K materials replaced:** the cards had no import-state record (another tool imported them),
  so the run imported them as new; an import empties the card's folder (`MeshJob.prepare`) and the glTF importer puts
  its `emit_card` with the GLB's own (1376 px) picture back. The 2K `MI_<id>_Card` is made by `cards.use_unlit_cards`
  (parent `M_Sunturn_Card`, its `Picture` the card's texture) or by the PC's own script. Now a card that has an
  `MI_<id>_Card` (under `Gen/Backdrops`, or on its mesh wherever it lives) is never imported again
  (`runner._held_cards`, `cards.own_card_material`).
- **The targeted mode:** `run_blocking(sets=[...])` / `run(sets=...)` scans only `SourceAssets/meshes/<set>/`, merges
  the entries, builds no enhancement material, saves only the imported folders, keeps every earlier `errors` line not
  about its sets. `tools/manifest_guard.py` is the PC's own check against the copy taken before.
- Tests (`pipeline/tests/test_setup.py`, 96 -> 115): `NeverDropOrMoveTests` (6), `CardMaterialTests` (3),
  `NamedSetsTests` (5), `ManifestGuardTests` (5); each rule's removal (8 mutations) turns at least one red.

### The director's two shell items after content stage 2a
- **The dungeon's house from the data:** `stdemo::play_dungeon_house(chapter, region)` (the seam whose `dungeon` names
  the region); the shell parts that house as she goes in, counts the dungeon's Memory Bell as that house's memory
  (ruling 21: "n / 10" stays; saved at once, never in a replay) and draws it as the dungeon's door (no small room's bell
  or relic); `-SunturnEnterDiorama` picks the first house that is not a door. Test `shell_houses_and_columns`: the combat
  lab's dungeon record replayed byte for byte with its two houses swapped enters through house 1.
- **Every warm column:** `stdemo::play_warm_columns(lab, ...)` (every chapter column, then her region's arena's while its
  fight is on, as the lab steps them); `SunturnProbeSeams.cpp` shows each one's embers, heat glow and warm light (placed
  from its top; v1.0's gully column keeps its picture) and the gust and whisper for any of them. Test: the keeper record
  with one far chapter column and two in the keeper's arena: 3 during the fight, 1 outside, the record byte for byte.

### Checks (2026-12-02, `nice -n 10`, at most 2 jobs, builds in my scratch folder)
| check | result |
|---|---|
| `make -C native/demo test` (gcc17 gcc20 clang17 clang20 asan, the final state) | all configurations passed (ended 00:17:16 UTC, before the machine's restart at 00:17:52; the binaries still current after it) |
| `native/mock_compile.sh` | all passed; `uht_lint` 0 errors, 11 warnings (none new) |
| `native/mock_compile.sh --selftest` | 107 / 107 injected errors caught |
| `pipeline/tests/test_setup.py` | 115 tests OK |
| `native/lint_core.py` | 96 files, 0 findings |

### For the content pass
- Ruling 36 in the data: the curly apostrophe U+2019 is in `probe_chapter2..5.json` (seams, the townsperson,
  subtitles), `probe_feel.json` `chapter_subtitle_en` and `probe_combat_lab.json` `seams[0].title`: write a plain `'`.
- A dungeon may open from any house (`seams[].dungeon`); the shell draws that house as its door and the other as the
  small room. Arena columns (`combat.arena.updrafts`) are shown while the arena's fight is on.

### What is left or weak (engineer C)
- **Nothing of the shell has been compiled by Unreal.** It passes the mock compile against the stubs generated from the
  facts; `EKeys::U`, the per-part material instances' parameter names and the emissive add's `EmissiveTexture` are
  unverified until PC round 1.
- The help strip, the forge's page and the HUD were laid out on the virtual 1920 x 1080 canvas by numbers, never seen.
- Sounds: every combat cue borrows a kept sound; steps, landings, the crow, a bell's theme, a crate, the keeper's
  toll and the music have none of their own (`GAP_PLAN.md`).

---

## The repair after the review (the repair engineer)

Owns: the review's findings 1 - 13 on engineer C's final state, the director's item 14 (the gate's audio catalogue), the
content pass's three requests for the portable side, the PC brief's updates, `integration__final.md` section 7 and this
section. Working copy `/home/user/wt/repair` (base `d4c278f`: phase 1, the gameplay core, integration A, B and C, chapters
I - III rebuilt).

**Sahip için (Türkçe):** Gözden geçirmenin bulgularının hepsi onarıldı; kayıt oynatmalar ve test başlangıçları artık
kayıt dosyanızdaki donanımı silmiyor, deneme bölümü dosyanıza hiç yazmıyor, anı zindanının kendi koyu altın ışığı var,
içerik ekibinin üç isteği yapıldı. Hiçbiri henüz Unreal'da derlenmedi; Linux'taki sınamalar yeşil.

### Plan (2026-12-02, morning)
1. Item 14 first (the director's): the gate's extract gets the audio catalogue; `uht_lint` never passes silently without it.
2. The shell's blockers and majors: the list switches (finding 1) with a lint check and self-test cases; the progress
   file's writes (finding 3) through one gate, the gear read before any write, a portable keep of the file's gear, a lint
   order check and its cases; the memory dungeon's look (finding 5) as portable data and an eased weight, the shell drawing
   it with the patterns it has.
3. The minors and nits in the shell and the scenery; `use_enemies.py` (finding 4) with its tests.
4. The content pass's three requests in `st_play` / `st_play_view` (and the breakable's `"asset"` in Core), tested.
5. The brief, the reports, the checks.

### Log
- **Item 14:** `tools/ci/gate.sh` adds the catalogue to its extract (a second `git archive` of that one path);
  `uht_lint.check_sounds` reports a catalogue it cannot read, or one without `"sounds"`, as an ERROR; a self-test case
  `audio-catalogue-missing` (after the shell's cases: the lint against a folder without the catalogue must be red).
- **Finding 1:** the two `FParse::Value` calls pass `false`; `uht_lint` **comma-list** (an `FParse::Value` filling an
  FString that the rest of its block splits on `TEXT(",")` must pass `false` as its fourth argument); cases
  `replay-stills-list-stops-at-comma`, `macro-pose-list-stops-at-comma` (checked by hand on copies first: each caught).
- **Finding 3:** `SetReplayRequested` (the director, before `Probe.Load`), `CanWriteFeelProgress`, `LoadFeelGearOnce` (beside
  `LoadFeelProgress`; nothing read in a replay run), `ReadFeelProgressText` (the `.tmp` when the file is missing),
  `WriteFeelProgressText(Text, Why)` with its non-shipping log line; `SaveFeelProgress` keeps the file's gear through
  `st::gear_progress_keep` (Core) when the gear was not read; `uht_lint` **progress-order** and cases
  `replay-told-after-the-first-load`, `gear-not-read-before-the-first-write`.
- **Finding 5:** `LabLook` gains `sun`, `sky_luminance`, `cards` (the probe look's tables: one reader, `read_look_object`,
  for the street's look and a region's); `read_region_looks`, `find_region_look`, `blend_lab_sky`; `LabSkyFields` gains the
  sun and the sky's luminance; the lab's `step_region_look` (72 integer steps each way, snapped at a start, held in a
  hit-stop); `Content/Sunturn/Data/region_looks.json`; the shell's `SkyFieldsOf` / `SetSkyFields` (the street look's copy
  code moved into them), the blend after the street's sky is finished, the cards hidden by asset (`HiddenStaticAssets`,
  `USunturnScenery::SetStaticAssetsHidden`), the street's beds faded.
- **Findings 9 - 13, 11:** the gear's save throttled and flushed (a quit, a chapter switch), the retry's back-off; the tint
  instances reused (`PropTintInstances`); `"test_rig": true` in `make_probe_combat_lab.py` and honoured for the session;
  the unused members gone; the asset-name cache.
- **Finding 4:** `use_enemies.py` warns for a creature not split (exit 0), errs for a split part out of place or a creature
  split in part (exit 2); `test_setup.py` 115 -> 117.
- **The content pass's requests:** echo buttons (`PlayChapter::echo_buttons`, pressed by her echo after `step_combat`,
  `report().echo_struck`, hashed and digested only where present); `PlayVerb::Slam`, `Echo`; the view's breakables
  (niche, cracked floor, `"asset"` with `PlayPart::standin`).
- **01:40 UTC:** the container restarted mid-work; the director committed the copy as `3f14c26`; every file was whole
  (checked against that commit) and the scratch folder survived. Continued: `native/lint_core.py` on `Shell/Demo` flagged
  a default argument on a continuation line as a file-scope object (`read_boxes`): the default dropped, the call passes
  `nullptr`.
- **The checks** (below), run one after another in the background, 2 jobs, `nice -n 10`.
- **While they ran,** a last read of the gear's save found three small things in the shell, fixed before the self-test
  copied the tree (its baseline compiled them, every mode, and the lint): the chapter's end was a lasting state among the
  save's moments, so after it every gear change saved at once (now the end's own `SaveFeelProgress` writes the gear, and the
  2 s rule holds after it); a chapter switch to the test rig marked the rig before the chapter it left could save a gear
  change still waiting (the flush now comes first); the hidden cards' list was copied into the frame every frame inside
  the dungeon (now once, at the door).

### The checks (2026-12-02)
| check | result |
|---|---|
| `make -C native test` (six configurations) | all passed: 562 tests each, 0 failed; headers on their own; lint 96 files, 0 findings |
| `make -C native combat-test` | 149 tests, 0 failed |
| `make -C native/demo test JOBS=2` (five configurations) | all passed (play 24 / 221, combat lab 13 / 125 with the new tests); every record at its digest, none re-pinned |
| `bash native/mock_compile.sh` | 26 files PASS in every mode; `uht_lint` 0 errors, 11 warnings (the base's) |
| `bash native/mock_compile.sh --selftest` | 112 / 112 caught (the four new shell cases and `audio-catalogue-missing` among them); the baseline, with the last edits: all passed |
| item 14, the gate's way (a copy without the sounds, the catalogue kept) | 111 / 111 caught (`retired-sound-wired` and `audio-catalogue-missing` CAUGHT, the facts-evidence case skipped without history); the gate on the director's snapshot `d2109b9` (`--head --only mock-selftest`): green, 111 / 111 |
| `pipeline/tests/test_setup.py` | 117 tests OK |
| `native/lint_core.py` (Core; `Shell/Demo`) | 96 files, 0 findings; 21 files, 0 findings |
| `st_sim --check-data` | 48 files checked, 0 with errors |

### What is left or weak (the repair)
- **Nothing of the shell has run in Unreal.** The memory look's numbers are first guesses; whether a black sky leaves the
  sky light any ambience is the PC round's to see (the brief's `verify_memory_dungeon` asks). The dungeon has no sound
  bed of its own yet (`GAP_PLAN.md`).
- `uht_lint`'s two new checks guard the places of findings 1 and 3, not every future form of the same mistake.
- The gong (the echo button) and Lokum's buttons are not drawn by the view; Kyoto's gate is still a door by ability until
  the builder names the gong (`GAP_PLAN.md`).
- The niche and the slab are grey boxes until generated pieces exist (`GAP_PLAN.md`); a data-named piece is fitted to its
  kind's box (its mesh is assumed to be made at that size, as the crate's is).
- The pause screen's list does not show the abilities she owns (`GAP_PLAN.md`).

### After content stage 2b's merge (the director's follow-up, 2026-12-02, from 02:13 UTC)
The director committed the repair (`07050c3`) and merged content stage 2b into it (`8c82e3f`): chapters IV and V, the
dungeons of I - III rebuilt, every chapter record made again, chapter I's replay copy refreshed. His four items: chapter
I's stills found again on the new record; the curly apostrophe of `probe_combat_lab.json`; the content pass's new requests
where small and safe; every check again on the merged state.

**Sahip için (Türkçe):** Bölüm I'in yeni kaydında üç fotoğrafın anları yeniden bulundu (zıplama aynı, zindan artık Anı
Muhafızı ile dövüş, bekçi düellosu); sallanan platformların çubuğu çiziliyor, yardım şeridinde ağır çekim ve mühür
satırları var; sallanan lambanın ters yanda çizilen ışığı düzeltildi. İki istek bırakıldı (dövüşün kuralını ve kayıtları
değiştirir).

- **02:13** Read the merge (`git show --stat 8c82e3f`, `content__stage2b.md`, the requests). The gcc20 lab built in
  `native/demo/build`; a scratch tool (the lab's loop replaying `chapter1_replay.txt` on `probe_feel`) wrote every step's
  region, look, camera frame, bars, foes, help lines, projectiles and ridden platform, and dumped chosen frames for
  `draw_play.py`'s drawer. The record ends at `f0aec0be1b0e640f` (the director's). Its inputs equal the old record's for
  4005 steps (the street run and the dungeon's door at 3978); the guardian's fight is 6916 - 10166, keeper I's 11719 -
  14192.
- **02:20** Drafts of 18 candidates looked at: 812 stays (the same apex, the beetle ahead, the balcony in the frame);
  7412 is now the guardian's fight on the loft (she over it at her apex, both centred); 12896 stays (keeper I's fight, a
  strike in the air, the keeper flashing). Second choices 628; 8300 (the guardian's leap; first taken for a lamp in the
  frame: the drawer's lit box was her sun crescent, corrected) and 6360 (the great movement's wheel); 12988, 14090 (the
  smoke orbs). The brief and `integration__final.md` section 7.6 say so.
- **02:24** The apostrophe: `make_probe_combat_lab.py` writes "The Clockmaker's House"; the probe written again (one
  line). A seam's title is not hashed: the records stand.
- **02:26** Requests 2 and 3 of stage 2b: the arc platforms' rod (`pk_prop_pendulum_rod`, `view_rod`), `PlayVerb::Slow`
  and `Seal` (`help_slow_and_seal`). Drawn on IV's record at its pendulum (step 5226) and looked at: the rod reaches the
  platform. Requests 1 and 4 left (`GAP_PLAN.md`: a change of the fight's rule; the content pass's data and bot).
- **02:27** Found while measuring the work lamps: a swinging pogo bulb's glow at -sin, its glass at +sin (0.47 m apart on
  the record); fixed, `bulb_glow` (fails with the old sign: 0.5486 m). The objects of a scratch tool built against the old
  header crashed once (the verb count grew): rebuilt, measured again.
- **02:30** The checks, one after another in the background (below).

#### The checks on the merged state
| check | result |
|---|---|
| `make -C native test` (six configurations) | all passed: 562 tests each, 0 failed; headers on their own; lint 96 files, 0 findings |
| `make -C native combat-test` | 149 tests, 0 failed |
| `make -C native/demo test JOBS=2` (five configurations) | all passed (play 26 / 226, combat lab 14 / 128); every record at its digest (chapters I - V at the content pass's new ones), none re-pinned |
| `bash native/mock_compile.sh` | 26 files PASS in every mode; `uht_lint` 0 errors, 11 warnings (the base's) |
| `bash native/mock_compile.sh --selftest` | 112 / 112 caught |
| the gate's mock self-test my way (a copy without the sounds, the catalogue kept) | 111 / 111 caught (`retired-sound-wired`, `audio-catalogue-missing` CAUGHT) |
| `pipeline/tests/test_setup.py` | 117 tests OK |
| `native/lint_core.py` (Core; `Shell/Demo`) | 96 files, 0 findings; 21 files, 0 findings |
| `st_sim --check-data` | 48 files checked, 0 with errors |

#### Left after the follow-up
- Stage 2b's requests 1 (the slow parry reaching moving platforms: a change of the fight's rule, the records with it) and
  4 (a burner under II's column: the content pass's data and bot) are open (`GAP_PLAN.md`).
- The rod is a grey box until its piece exists; no chapter's data teaches the slow or the seal yet (the content pass adds
  the rows where IV's and V's gates are).
- Nothing Unreal-side has run; the stills' steps are the Linux replay's.
