# Audio triage — the storybook set retired, one true catalogue

Package `audio-direction-and-theme`, step 2 (gap plan Q10; absorbs `audio-triage`, `audio-assets-format`).
2026-11-27 (night). Direction: `docs/AUDIO_DIRECTION.md`. Tool: `pipeline/audio/build_catalogue.py`.
**Nobody has listened to any of these sounds.** "Keep" and "provisional" are verdicts on kind, prompt, place and
timbre (read from prompts, notes, synth code and earlier measurements), never on how they sound.

## 1. Counts (from `build_catalogue.py --check`, run tonight)

| | ids | files |
|---|---|---|
| Before | 215 manifest ids | 239 files, 122.9 MB; `audio.json` 45 ids, **30 of them pointing at files that never existed** |
| **Retired** (moved to `Sunturn/SourceAssets/audio/_archive_storybook/`, out of the catalogue) | **153** (152 + the cat, 2026-11-28) | 174 (98 MB) |
| **Held** (retired by content, still used by live game data; active until the data is re-pointed, §5) | **10** | 13 |
| **Provisional** (placeholders for previews and the maquette; must be heard and are expected to be replaced) | **45** | 45 |
| **Keep** (right in kind for the new game; still need a human verdict) | **7** | 7 |
| Active after triage | 62 manifest ids → **65 catalogue ids** (the held stone-step set is listed per variant) | 65 files, 20.5 MB; **tuned/ 11.3 MB** (was 64.9) |

Statuses, tags (`diegetic`, `ui`, `face:`, `weather:`, `calendar:`), `heard_by: null`, `verdict: null` and
`licence` are now in every active manifest entry; the retired entries keep their full history under `retired`
with `retired_reason`. Nothing was deleted.

## 2. Rules used

- **Retire**: every music piece (storybook prompts; and the theme can never be generated, S-2); every footstep
  (all prompted as a child's boots), hop, land, the comic snore (the snore itself stays in the game, §0c: a new
  plain take is needed), monkey chatter; every journey place (Kapadokya, Nil, Prag, Japonya, Kuzey, the old
  finale); the toy and glass timbres (thumb piano, comb music-box, glass chimes, incense/temple chimes, aurora pad,
  light-caught swells, the astrolabe's glass layers); the generated clock tick (no pulse before F); the old town
  bell and its quarter phrase (replaced by the theme's bells, F only); the shop bells tuned to the retired
  pentatonic; reward-shaped UI (`ui_checkpoint`) and UI with glass shimmer.
- **Provisional**: neutral prompts whose object exists in Saatli (the three prologue beds, five positional loops,
  the fire and household one-shots, the neighbour's shutter, Lokum's bell v0, the astrolabe ticks, four UI sounds).
  Journey ids with a place-neutral sound (`sfx_kzy_shutter_clack`, `sfx_nil_water_pour`, `sfx_kap_rooster_crow`,
  `sfx_prg_clockwork_ratchet`, `sfx_prg_gear_click`) keep their old names until replaced (renaming them now would
  only move the problem; their replacements take Saatli names).
- **Keep**: the synthesised escapement (F and private clocks only, tagged `calendar:f_only`) and four synth wind
  gusts.
- **Held**: see §5.

## 3. Formats (S-9, §8.3 of the direction)
Existing files are unchanged (44.1 kHz, 16-bit WAV / Vorbis). New sources from tonight are 48 kHz / 24-bit, mono
for point sounds, long bells as OGG beside a 24-bit WAV master; the theme's bells follow this
(`pipeline/audio/theme/out/`). The tuned folder target (< 25 MB) is met by retirement alone (11.3 MB).

## 4. Checks run tonight (and their output)
- `build_catalogue.py --check` (re-run 2026-11-28 after review, stricter): **exits 1 — CHECK FAILED.** What holds:
  every active file exists, no unlisted active file, no retired file outside the archive, `audio.json` equals the
  build of the manifest, tuned/ 11.3 MB. What fails, and stays failing until the named step is done:
  - **27 dangling ids** in `Content/Sunturn/Data/**` (§5; needs R6).
  - **10 HELD entries are in the active catalogue** (5 glass chimes, 3 journey beds, the gas-lamp ignite, the
    stone-step set): retired by content (S-1), kept only because live data plays them. Each is now a PROBLEM line,
    not a note (it was a note before review). They leave with R6, then `build_catalogue.py --retire <ids>`.
  - **Retired words in active prompts: 4 entries.** The held `amb_prg_evening_city` ("cosy") and
    `sfx_cmn_step_stone` ("child") go with R6. `sfx_cmn_candle_catch` ("a tiny crackle") and
    `sfx_kzy_shutter_clack` ("a tiny brass latch click") fail too: the self-granted `PROMPT_WORD_EXCEPTIONS` list was
    **removed** on review. They pass only by re-prompting (the prompts live in `pipeline/audio/sounds.json`, not
    this package's to edit) or by the director's written sign-off, cited in `DIRECTOR_SIGNED_EXCEPTIONS` (empty) —
    request R7.
  - "sweet" and "friendly" were added to `RETIRED_WORDS`; the only active hit, `sfx_cmn_cat_meow` ("friendly small
    cat … sweet and curious"), used by no data, was retired with `--retire` (file moved to the archive).
  Seven manifest notes saying "tiny" were reworded on 2026-11-27 (the original kept in `note_original`).
- `build_catalogue.py --qa` (qa.py's own `measure`, `judge` and `manifest_check` on the active set):
  **66 files: 61 PASS, 5 WARN, 0 FAIL; manifest consistent.** The WARNs are the four wind gusts' designed slow
  attack and the workshop bed's seam statistic, both accepted in AUDIO.md §2 before tonight.
  *Not run:* plain `qa.py` over the whole folder. By its code it walks `_archive_storybook/` too and would list the
  173 archived files as "unlisted file on disk" (request R2 below).
- Core data validator (`native/build/st_validate_data --all`): 0 errors, 12 warnings (was 11). The catalogue now
  holds only sounds that exist, so the validator newly names the phantom ids that `game.json` used: `amb_hour_*`,
  `tun_band_shimmer`, `sfx_cmn_tortoise_settle`, `sfx_cmn_taper_fwip`, `sfx_cmn_snuff` (they were silent before;
  now they are visible). The seven stone-step warnings of `sandbox_hour` are gone (the held step set is listed per
  variant).
- Core tests against the new data (`native/build/gcc20/st_tests`, existing binary, no build): 293 tests, 3 failed —
  **the same 3 failures with the old `audio.json`** (all in `feel_bad_reload_changes_nothing`, from the feel lab's
  close-out editing `feel.json` tonight against a binary built before it). Before tonight's feel edits the suite
  was 293/0 against the old data. No failure is caused by the catalogue.

## 5. Dangling ids and the data re-point (request to the data owners)

`build_catalogue.py --check` lists **27 dangling audio ids** in `Content/Sunturn/Data/**`. **All 27 existed before
tonight** as catalogue entries for files that were never made (19 `tmp_*`, 3 `amb_hour_*`, 3 `vo_sbx_*`, and
`tun_band_shimmer`, `sfx_cmn_snuff`, `sfx_cmn_taper_fwip`, `sfx_cmn_tortoise_settle` with no file); the core's
loader also accepts any `tmp_*` id silently. Tonight's catalogue stops pretending they exist. **Zero dangling ids
is not reached**: it needs edits in `chapters/sandbox.json`, `chapters/sandbox_hour.json`, `game.json` and the
three probe files, which this package may not touch (and `sandbox` / `game.json` are the core tests' fixtures:
`catalog_real_data_loads` asserts the lens note `tun_chime_glass_c6`). The exact table, generated by
`build_catalogue.py --repoint-plan`:

| Id in data | Files | Re-point to |
|---|---|---|
| `amb_hour_evening` | game.json | amb_pro_town_hush |
| `amb_hour_night` | game.json | amb_pro_crickets |
| `amb_hour_sunset` | game.json | '' until amb_sat_gurup_* (town-clock-ambience) |
| `amb_kap_dawn_chorus` | game.json, probe.json, probe_demo.json, probe_gallery.json | amb_pro_town_hush (dawn) — then retire the held bed |
| `amb_nil_palms_insects` | game.json | '' (day voice until amb_sat_ogle_*) — then retire |
| `amb_prg_evening_city` | game.json | '' (sunset voice until amb_sat_gurup_*) — then retire |
| `sfx_cmn_snuff` | chapters/sandbox.json, game.json | '' until the fire voice set (fire-iron-bells) |
| `sfx_cmn_step_stone_01` | chapters/sandbox_hour.json | '' until fol_lal_step_crepe_cobble_* (body-foley) — then retire sfx_cmn_step_stone |
| `sfx_cmn_taper_fwip` | game.json | sfx_cmn_candle_catch |
| `sfx_cmn_tortoise_settle` | game.json | sfx_cmn_shell_hide (until Lokum's foley) |
| `sfx_prg_gas_lamp_ignite` | game.json | sfx_cmn_candle_catch — then retire |
| `tmp_amb_dawn` | chapters/sandbox.json | amb_pro_town_hush |
| `tmp_amb_night` | chapters/sandbox.json | amb_pro_crickets |
| `tmp_amb_room` | chapters/sandbox.json | amb_pro_workshop_room |
| `tmp_amb_wind` | chapters/sandbox.json | amb_pro_town_hush (+ tun_wind_gust_1..4 as scatter) |
| `tmp_bell` | chapters/sandbox.json | '' (no bell before F; the fire bell is cold iron: P9 fire-iron-bells) |
| `tmp_chime` | chapters/sandbox.json | '' (reward chime: retired, A2) |
| `tmp_click` | chapters/sandbox.json | sfx_cmn_gate_latch |
| `tmp_finale_theme` | chapters/sandbox.json | '' (the theme's F chime: THEME.md; bells are F-only data) |
| `tmp_fire_loop` | chapters/sandbox.json | loop_cmn_small_fire |
| `tmp_gate_open` | chapters/sandbox.json | sfx_cmn_gate_latch |
| `tmp_kettle_loop` | chapters/sandbox.json | loop_cmn_pouring_water (until a kettle exists) |
| `tmp_light_caught` | chapters/sandbox.json | '' (reward swell: retired, A2) |
| `tmp_pigeons` | chapters/sandbox.json | sfx_cmn_pigeon_flurry |
| `tmp_rooster` | chapters/sandbox.json | sfx_kap_rooster_crow |
| `tmp_step_stone` | chapters/sandbox.json | '' until fol_lal_step_crepe_* (body-foley) |
| `tmp_step_wood` | chapters/sandbox.json | '' until fol_lal_step_crepe_* (body-foley) |
| `tmp_theme` | chapters/sandbox.json | '' (no score before SCORE.md) |
| `tun_band_shimmer` | game.json | '' (glass shimmer: retired, A1) |
| `tun_chime_glass_a6` | game.json | '' — then retire |
| `tun_chime_glass_c6` | game.json | '' (journey lens notes; lenses are retired with the journey) — then retire |
| `tun_chime_glass_d6` | game.json | '' — then retire |
| `tun_chime_glass_e6` | game.json | '' — then retire |
| `tun_chime_glass_g6` | game.json | '' — then retire |
| `vo_sbx_close_1` | chapters/sandbox.json | '' (notebook-voice) |
| `vo_sbx_open_1` | chapters/sandbox.json | '' (no voice recorded; notebook-voice) |
| `vo_sbx_open_2` | chapters/sandbox.json | '' (notebook-voice) |

After the re-point: run `build_catalogue.py --check` (dangling must read 0), then retire the 10 held entries
(move their files to the archive and their manifest entries to `retired`; `--check` then fails on anything left
behind).

## 6. Requests (one line each; none of these files is this package's to edit)
- **R1 (director)**: replace `docs/AUDIO.md` §5–§6 by a pointer to `docs/AUDIO_DIRECTION.md`.
- **R2 (`qa.py` owner)**: skip `_archive_storybook/` when walking, and accept 48 kHz / 24-bit PCM and mono OGG for
  new sources (TECH_SPEC §6.3 needs the same amendment).
- **R3 (`Sunturn/Content/Python/sunturn_setup/scan.py` owner, PC import)**: skip folders whose name starts with
  `_` under `SourceAssets/audio/`. Until then the PC import **still imports the 173 archived files** (same ids, no
  errors, unused).
- **R4 (`pipeline/audio/synth/render.py`, `generate.py` owners)**: do not re-create retired ids (`--check` reports
  a retired id that reappears in an active folder).
- **R5 (core team, validator)**: (a) the `tmp_` exemption in `st_chapter_load.cpp` hides dangling sound ids —
  report them as warnings like any other; (b) let `audio.json` carry `tags` (the parser rejects unknown fields
  today, so tags live only in the manifest); (c) a V-rule "every audio id used by chapter, feel or probe data
  exists in audio.json" as an error once the re-point (§5) is done.
- **R6 (data owners)**: the re-point table of §5, together with the core test that asserts the old lens note
  (`native/tests/test_catalog.cpp:29` expects `tun_chime_glass_c6`). Then re-run `build_catalogue.py --check` until
  the dangling count is 0, and retire the ten held ids with `--retire`.
- **R7 (director)**: `sfx_cmn_candle_catch` ("a tiny crackle") and `sfx_kzy_shutter_clack` ("a tiny brass latch
  click"): either a one-line written sign-off that "tiny" there names the size of one event (then cite it in
  `DIRECTOR_SIGNED_EXCEPTIONS`), or a re-prompt by the `sounds.json` owner. The shutter is in both KF1 sketches.

## 7. The full table (generated by `build_catalogue.py --triage-table`, 2026-11-28)

| Verdict | Id | Cat. | Files | Reason |
|---|---|---|---|---|
| keep | `tun_clock_tick` | tuned | 1 | synth escapement; F and private clocks only (T7: never before F in Saatli's street) |
| keep | `tun_clock_tick_loop` | tuned | 1 | synth 1 beat/s loop: F only (the reserved peak, the clock ticking) |
| keep | `tun_clock_tock` | tuned | 1 | synth escapement; the dry 'tock' of a fixed flame / refusal (ACTION §6.1); F clocks |
| keep | `tun_wind_gust_1` | tuned | 1 | synth wind gust, neutral; weather:poyraz/lodos scatter |
| keep | `tun_wind_gust_2` | tuned | 1 | synth wind gust, neutral; weather scatter |
| keep | `tun_wind_gust_3` | tuned | 1 | synth wind gust, neutral; weather scatter |
| keep | `tun_wind_gust_4` | tuned | 1 | synth wind gust, neutral; weather scatter |
| provisional | `amb_pro_crickets` | ambience | 1 | neutral prompt; plausible early October; 27.4 s loop |
| provisional | `amb_pro_town_hush` | ambience | 1 | neutral prompt (pre-dawn hush, far sea); 27.4 s: too short for S-4 (<120 s) -> replace in town-clock-ambience |
| provisional | `amb_pro_workshop_room` | ambience | 1 | neutral room tone for the workshop/clock room; 27.4 s loop |
| provisional | `loop_cmn_fountain` | loops | 1 | neutral; Saatli's fountain/trough |
| provisional | `loop_cmn_lantern_flame` | loops | 1 | neutral; his lantern and the oil brackets (fire voice v0) |
| provisional | `loop_cmn_pouring_water` | loops | 1 | neutral; Fatma's can, a hose at noon |
| provisional | `loop_cmn_small_fire` | loops | 1 | neutral; the bakery oven mouth, a stove |
| provisional | `loop_cmn_stream` | loops | 1 | neutral; gutter run-off after rain |
| provisional | `sfx_cmn_candle_catch` | sfx | 1 | neutral; fire voice 'catch' v0 |
| provisional | `sfx_cmn_cart_roll` | sfx | 1 | neutral; a handcart (P1-P2 body only) |
| provisional | `sfx_cmn_cat_purr` | sfx | 1 | the cat at her supper (§0c dry humour) |
| provisional | `sfx_cmn_crank` | sfx | 1 | the grocer's awning crank / the tower's crank lifted and hung back |
| provisional | `sfx_cmn_door_wood` | sfx | 1 | workshop door, house doors |
| provisional | `sfx_cmn_gate_latch` | sfx | 1 | the tower gate, P's stair gate |
| provisional | `sfx_cmn_key_turn` | sfx | 1 | neutral |
| provisional | `sfx_cmn_lever` | sfx | 1 | neutral |
| provisional | `sfx_cmn_match_strike` | sfx | 1 | his matchbox (P1, the cover) |
| provisional | `sfx_cmn_page_turn` | sfx | 1 | the notebook |
| provisional | `sfx_cmn_pencil_scribble` | sfx | 1 | Lale's one line in her own hand |
| provisional | `sfx_cmn_pickup` | sfx | 1 | neutral cloth grab |
| provisional | `sfx_cmn_pigeon_flurry` | sfx | 1 | the world answer (A7.7: pigeons off a cornice) |
| provisional | `sfx_cmn_pottery_clink` | sfx | 1 | plates, pots on the steps |
| provisional | `sfx_cmn_putdown` | sfx | 1 | referenced by game.json hour_light.sounds.knee; neutral |
| provisional | `sfx_cmn_shell_hide` | sfx | 1 | Lokum's withdrawal (S-5); spectrogram ambiguous -> listen |
| provisional | `sfx_kap_rooster_crow` | sfx | 1 | roosters are in Saatli's tan; place-neutral take (rename sfx_sat_rooster_01 when replaced) |
| provisional | `sfx_kzy_shutter_clack` | sfx | 1 | a wooden shutter closing with a latch: the neighbour's shutter (KF1); journey id, neutral sound |
| provisional | `sfx_nil_water_pour` | sfx | 1 | water from a jar: Fatma's can; journey id, neutral sound |
| provisional | `sfx_prg_clockwork_ratchet` | sfx | 1 | winding ratchet: the tower's crank in F, the workshop clocks |
| provisional | `sfx_prg_gear_click` | sfx | 1 | the watch repairer's bench in the workshop |
| provisional | `tun_astrolabe_arc_limit` | tuned | 1 | padded stop, not an error sound |
| provisional | `tun_astrolabe_tick_1` | tuned | 1 | astrolabe ratchet tick (brass, synth) |
| provisional | `tun_astrolabe_tick_2` | tuned | 1 | astrolabe ratchet tick |
| provisional | `tun_astrolabe_tick_3` | tuned | 1 | astrolabe ratchet tick |
| provisional | `tun_astrolabe_tick_4` | tuned | 1 | astrolabe ratchet tick |
| provisional | `tun_astrolabe_tick_5` | tuned | 1 | astrolabe ratchet tick |
| provisional | `tun_bell_lokum_1` | tuned | 1 | Lokum's bell v0 (synth A6); re-render heavier, brass on a lantern (S-5) |
| provisional | `tun_bell_lokum_2` | tuned | 1 | Lokum's bell v0 |
| provisional | `tun_bell_lokum_3` | tuned | 1 | Lokum's bell v0 |
| provisional | `tun_bell_lokum_4` | tuned | 1 | Lokum's bell v0 |
| provisional | `tun_bell_lokum_5` | tuned | 1 | Lokum's bell v0 |
| provisional | `tun_bell_lokum_6` | tuned | 1 | Lokum's bell v0 |
| provisional | `ui_back` | ui | 1 | two muted plucks; instrument-world UI v0 |
| provisional | `ui_menu_move` | ui | 1 | soft wooden tik |
| provisional | `ui_not_yet` | ui | 1 | wooden tock-tock, no fail sound |
| provisional | `ui_select` | ui | 1 | two plucks; referenced by probe data; check it is not a rising reward figure |
| held | `amb_kap_dawn_chorus` | ambience | 1 | journey place (Kapadokya); a spring-like chorus is wrong for October; game.json band 'dawn' voice + probes use it |
| held | `amb_nil_palms_insects` | ambience | 1 | journey place (Nil); cicadas are wrong for October in Saatli; game.json band 'day' voice uses it |
| held | `amb_prg_evening_city` | ambience | 1 | journey place (Prag); prompt carries a retired word; game.json band 'sunset' voice uses it |
| held | `sfx_cmn_step_stone` | sfx | 4 | a child's boots (prompt); sandbox_hour's footstep surface uses sfx_cmn_step_stone_01 |
| held | `sfx_prg_gas_lamp_ignite` | sfx | 1 | Saatli's lamps are oil, not gas; game.json hour_light.sounds.lamp_catch uses it |
| held | `tun_chime_glass_a6` | tuned | 1 | glass chime; game.json lens note |
| held | `tun_chime_glass_c6` | tuned | 1 | glass chime (retired timbre); game.json lens note |
| held | `tun_chime_glass_d6` | tuned | 1 | glass chime; game.json lens note |
| held | `tun_chime_glass_e6` | tuned | 1 | glass chime; game.json lens note |
| held | `tun_chime_glass_g6` | tuned | 1 | glass chime; game.json lens note |
| retired | `amb_fin_festival_square` | ambience | 1 | journey place (old finale); words: cheerful, children, happy |
| retired | `amb_fin_morning_birds_sea` | ambience | 1 | journey place (old finale); words: happily |
| retired | `amb_fin_town_morning` | ambience | 1 | journey place (old finale); words: cheerful, children |
| retired | `amb_jpn_bamboo_snow` | ambience | 1 | journey place (Japonya) |
| retired | `amb_jpn_hot_spring` | ambience | 1 | journey place (Japonya) |
| retired | `amb_jpn_snow_wind` | ambience | 1 | journey place (Japonya) |
| retired | `amb_kap_launch_field` | ambience | 1 | journey place (Kapadokya) |
| retired | `amb_kap_valley_wind` | ambience | 1 | journey place (Kapadokya) |
| retired | `amb_kap_village_waking` | ambience | 1 | journey place (Kapadokya) |
| retired | `amb_kzy_arctic_wind` | ambience | 1 | journey place (Kuzey) |
| retired | `amb_kzy_fjord_boats` | ambience | 1 | journey place (Kuzey) |
| retired | `amb_kzy_seabirds` | ambience | 1 | journey place (Kuzey) |
| retired | `amb_nil_river_lapping` | ambience | 1 | journey place (Nil) |
| retired | `amb_nil_temple_interior` | ambience | 1 | journey place (Nil) |
| retired | `amb_nil_village_day` | ambience | 1 | journey place (Nil); words: children |
| retired | `amb_prg_night_street` | ambience | 1 | journey place (Prag) |
| retired | `amb_prg_river_bridge` | ambience | 1 | journey place (Prag) |
| retired | `loop_cmn_clock_tick` | loops | 1 | generated tick: no pulse before F (T7); the synth escapement replaces it |
| retired | `loop_jpn_steam_vent` | loops | 1 | journey place (Japonya) |
| retired | `loop_kap_burner_roar` | loops | 1 | journey place (Kapadokya) |
| retired | `loop_kap_potter_wheel` | loops | 1 | journey place (Kapadokya) |
| retired | `loop_kzy_pier_lapping` | loops | 1 | journey place (Kuzey) |
| retired | `loop_prg_gears_turning` | loops | 1 | journey place (Prag) |
| retired | `mus_cmn_arrival` | music | 1 | generated storybook score; music never carries the theme (S-2); no score before SCORE.md; words: picture book |
| retired | `mus_cmn_light_caught` | music | 1 | generated storybook score; music never carries the theme (S-2); no score before SCORE.md; words: celesta, glass harmonica, magical, shimmer |
| retired | `mus_cmn_menu` | music | 1 | generated storybook score; music never carries the theme (S-2); no score before SCORE.md; words: cosy, happy, music box, pizzicato |
| retired | `mus_cmn_postcard` | music | 1 | generated storybook score; music never carries the theme (S-2); no score before SCORE.md; words: cheerful, music box, pizzicato, playful, tiny |
| retired | `mus_fin_theme` | music | 1 | generated storybook score; music never carries the theme (S-2); no score before SCORE.md; words: celesta, happy, joyful, sparkle |
| retired | `mus_jpn_theme` | music | 1 | generated storybook score; music never carries the theme (S-2); no score before SCORE.md; words: cosy |
| retired | `mus_kap_theme` | music | 1 | generated storybook score; music never carries the theme (S-2); no score before SCORE.md; words: playful |
| retired | `mus_kzy_theme` | music | 1 | generated storybook score; music never carries the theme (S-2); no score before SCORE.md; words: celesta, cosy, lullaby |
| retired | `mus_nil_theme` | music | 1 | generated storybook score; music never carries the theme (S-2); no score before SCORE.md |
| retired | `mus_prg_theme` | music | 1 | generated storybook score; music never carries the theme (S-2); no score before SCORE.md; words: cosy, music box, pizzicato, playful, sparkle, tiny |
| retired | `mus_pro_theme` | music | 1 | generated storybook score; music never carries the theme (S-2); no score before SCORE.md; words: child |
| retired | `sfx_cmn_brush_paper` | sfx | 1 | not needed in Saatli |
| retired | `sfx_cmn_cat_meow` | sfx | 1 | prompt register 'friendly small cat ... sweet and curious' (retired words sweet, friendly; review 2026-11-28); not used by any data; the town's cat needs a new plain prompt (a street cat, unsentimental) |
| retired | `sfx_cmn_door_stone` | sfx | 1 | not needed in Saatli |
| retired | `sfx_cmn_hop` | sfx | 1 | a child's jump/landing; words: child |
| retired | `sfx_cmn_land` | sfx | 1 | a child's jump/landing; words: child |
| retired | `sfx_cmn_rope_release` | sfx | 1 | not needed in Saatli |
| retired | `sfx_cmn_snore` | sfx | 1 | comic snore + whistle (the snore stays in the game: a new plain take is needed); words: comically, funny, whistling exhale |
| retired | `sfx_cmn_step_cobble` | sfx | 4 | footsteps prompted as a child's boots; words: child |
| retired | `sfx_cmn_step_earth` | sfx | 4 | footsteps prompted as a child's boots; words: child |
| retired | `sfx_cmn_step_grass` | sfx | 4 | footsteps prompted as a child's boots; words: child |
| retired | `sfx_cmn_step_sand` | sfx | 4 | footsteps prompted as a child's boots; words: child |
| retired | `sfx_cmn_step_snow` | sfx | 4 | footsteps prompted as a child's boots; words: child |
| retired | `sfx_cmn_step_tortoise` | sfx | 4 | footsteps prompted as a child's boots; words: tiny |
| retired | `sfx_cmn_step_wood` | sfx | 4 | footsteps prompted as a child's boots; words: child |
| retired | `sfx_jpn_bamboo_shake` | sfx | 1 | journey place (Japonya) |
| retired | `sfx_jpn_fruit_splash` | sfx | 1 | journey place (Japonya) |
| retired | `sfx_jpn_incense_catch` | sfx | 1 | journey place (Japonya); words: incense, tiny |
| retired | `sfx_jpn_log_swing` | sfx | 1 | journey place (Japonya) |
| retired | `sfx_jpn_monkey_chatter` | sfx | 1 | journey place (Japonya); words: cheerful |
| retired | `sfx_jpn_snow_melt` | sfx | 1 | journey place (Japonya); words: tiny |
| retired | `sfx_jpn_snow_slide` | sfx | 1 | journey place (Japonya) |
| retired | `sfx_kap_balloon_inflate` | sfx | 1 | journey place (Kapadokya) |
| retired | `sfx_kap_basket_creak` | sfx | 1 | journey place (Kapadokya) |
| retired | `sfx_kap_burner_ignite` | sfx | 1 | journey place (Kapadokya) |
| retired | `sfx_kap_horse_snort` | sfx | 1 | journey place (Kapadokya); words: jingle |
| retired | `sfx_kzy_boat_horn_far` | sfx | 1 | journey place (Kuzey) |
| retired | `sfx_kzy_bucket_crank` | sfx | 1 | journey place (Kuzey) |
| retired | `sfx_kzy_lens_squeak` | sfx | 1 | journey place (Kuzey) |
| retired | `sfx_kzy_lighthouse_rumble` | sfx | 1 | journey place (Kuzey) |
| retired | `sfx_kzy_puffin` | sfx | 1 | journey place (Kuzey) |
| retired | `sfx_kzy_reindeer_snort` | sfx | 1 | journey place (Kuzey) |
| retired | `sfx_kzy_whale_blow` | sfx | 1 | journey place (Kuzey) |
| retired | `sfx_nil_boat_creak` | sfx | 1 | journey place (Nil) |
| retired | `sfx_nil_donkey` | sfx | 1 | journey place (Nil) |
| retired | `sfx_nil_ibis` | sfx | 1 | journey place (Nil) |
| retired | `sfx_nil_mirror_pivot` | sfx | 1 | journey place (Nil) |
| retired | `sfx_nil_sail_flap` | sfx | 1 | journey place (Nil) |
| retired | `sfx_nil_shaduf` | sfx | 1 | journey place (Nil) |
| retired | `sfx_prg_automaton_whirr` | sfx | 1 | journey place (Prag) |
| retired | `sfx_prg_marionette_clack` | sfx | 1 | journey place (Prag) |
| retired | `sfx_prg_swans` | sfx | 1 | journey place (Prag) |
| retired | `sfx_prg_tram_pass` | sfx | 1 | journey place (Prag) |
| retired | `tun_astrolabe_lower` | tuned | 1 | astrolabe motion with a glass shimmer layer (A1); re-render as dry brass (the ticks stay) |
| retired | `tun_astrolabe_raise` | tuned | 1 | astrolabe motion with a glass shimmer layer (A1); re-render as dry brass (the ticks stay) |
| retired | `tun_astrolabe_turn_loop` | tuned | 1 | astrolabe motion with a glass shimmer layer (A1); re-render as dry brass (the ticks stay) |
| retired | `tun_astrolabe_window_found` | tuned | 1 | glass swell / reward chord of the journey's light-caught moment (A1, A2) |
| retired | `tun_aurora_pad` | tuned | 1 | glass swell / reward chord of the journey's light-caught moment (A1, A2) |
| retired | `tun_beam_hum` | tuned | 1 | glass swell / reward chord of the journey's light-caught moment (A1, A2) |
| retired | `tun_bell_bronze_log_touch` | tuned | 1 | the Japonya temple bell (journey place) |
| retired | `tun_bell_bronze_strike_1` | tuned | 1 | the Japonya temple bell (journey place) |
| retired | `tun_bell_bronze_strike_2` | tuned | 1 | the Japonya temple bell (journey place) |
| retired | `tun_bell_bronze_strike_3` | tuned | 1 | the Japonya temple bell (journey place) |
| retired | `tun_bell_small_a5` | tuned | 1 | shop bells tuned to the retired C-pentatonic; the iron/brass set is re-rendered in the theme's pitch set |
| retired | `tun_bell_small_a6` | tuned | 1 | shop bells tuned to the retired C-pentatonic; the iron/brass set is re-rendered in the theme's pitch set |
| retired | `tun_bell_small_b5` | tuned | 1 | shop bells tuned to the retired C-pentatonic; the iron/brass set is re-rendered in the theme's pitch set |
| retired | `tun_bell_small_b6` | tuned | 1 | shop bells tuned to the retired C-pentatonic; the iron/brass set is re-rendered in the theme's pitch set |
| retired | `tun_bell_small_c5` | tuned | 1 | shop bells tuned to the retired C-pentatonic; the iron/brass set is re-rendered in the theme's pitch set |
| retired | `tun_bell_small_c6` | tuned | 1 | shop bells tuned to the retired C-pentatonic; the iron/brass set is re-rendered in the theme's pitch set |
| retired | `tun_bell_small_c7` | tuned | 1 | shop bells tuned to the retired C-pentatonic; the iron/brass set is re-rendered in the theme's pitch set |
| retired | `tun_bell_small_d5` | tuned | 1 | shop bells tuned to the retired C-pentatonic; the iron/brass set is re-rendered in the theme's pitch set |
| retired | `tun_bell_small_d6` | tuned | 1 | shop bells tuned to the retired C-pentatonic; the iron/brass set is re-rendered in the theme's pitch set |
| retired | `tun_bell_small_e5` | tuned | 1 | shop bells tuned to the retired C-pentatonic; the iron/brass set is re-rendered in the theme's pitch set |
| retired | `tun_bell_small_e6` | tuned | 1 | shop bells tuned to the retired C-pentatonic; the iron/brass set is re-rendered in the theme's pitch set |
| retired | `tun_bell_small_f5` | tuned | 1 | shop bells tuned to the retired C-pentatonic; the iron/brass set is re-rendered in the theme's pitch set |
| retired | `tun_bell_small_f6` | tuned | 1 | shop bells tuned to the retired C-pentatonic; the iron/brass set is re-rendered in the theme's pitch set |
| retired | `tun_bell_small_g5` | tuned | 1 | shop bells tuned to the retired C-pentatonic; the iron/brass set is re-rendered in the theme's pitch set |
| retired | `tun_bell_small_g6` | tuned | 1 | shop bells tuned to the retired C-pentatonic; the iron/brass set is re-rendered in the theme's pitch set |
| retired | `tun_bell_town_quarter` | tuned | 1 | old town bell and an un-themed quarter phrase: replaced by the theme's bells (THEME.md), F only |
| retired | `tun_bell_town_strike` | tuned | 1 | old town bell and an un-themed quarter phrase: replaced by the theme's bells (THEME.md), F only |
| retired | `tun_chime_glass_a5` | tuned | 1 | retired toy/glass/temple timbre (A1) |
| retired | `tun_chime_glass_b5` | tuned | 1 | retired toy/glass/temple timbre (A1) |
| retired | `tun_chime_glass_b6` | tuned | 1 | retired toy/glass/temple timbre (A1) |
| retired | `tun_chime_glass_c5` | tuned | 1 | retired toy/glass/temple timbre (A1) |
| retired | `tun_chime_glass_c7` | tuned | 1 | retired toy/glass/temple timbre (A1) |
| retired | `tun_chime_glass_d5` | tuned | 1 | retired toy/glass/temple timbre (A1) |
| retired | `tun_chime_glass_e5` | tuned | 1 | retired toy/glass/temple timbre (A1) |
| retired | `tun_chime_glass_f5` | tuned | 1 | retired toy/glass/temple timbre (A1) |
| retired | `tun_chime_glass_f6` | tuned | 1 | retired toy/glass/temple timbre (A1) |
| retired | `tun_chime_glass_g5` | tuned | 1 | retired toy/glass/temple timbre (A1) |
| retired | `tun_incense_chime_a5` | tuned | 1 | retired toy/glass/temple timbre (A1) |
| retired | `tun_incense_chime_c6` | tuned | 1 | retired toy/glass/temple timbre (A1) |
| retired | `tun_incense_chime_d6` | tuned | 1 | retired toy/glass/temple timbre (A1) |
| retired | `tun_incense_chime_e6` | tuned | 1 | retired toy/glass/temple timbre (A1) |
| retired | `tun_incense_chime_g5` | tuned | 1 | retired toy/glass/temple timbre (A1) |
| retired | `tun_kalimba_a4` | tuned | 1 | retired toy/glass/temple timbre (A1) |
| retired | `tun_kalimba_a5` | tuned | 1 | retired toy/glass/temple timbre (A1) |
| retired | `tun_kalimba_b4` | tuned | 1 | retired toy/glass/temple timbre (A1) |
| retired | `tun_kalimba_b5` | tuned | 1 | retired toy/glass/temple timbre (A1) |
| retired | `tun_kalimba_c4` | tuned | 1 | retired toy/glass/temple timbre (A1) |
| retired | `tun_kalimba_c5` | tuned | 1 | retired toy/glass/temple timbre (A1) |
| retired | `tun_kalimba_c6` | tuned | 1 | retired toy/glass/temple timbre (A1) |
| retired | `tun_kalimba_d4` | tuned | 1 | retired toy/glass/temple timbre (A1) |
| retired | `tun_kalimba_d5` | tuned | 1 | retired toy/glass/temple timbre (A1) |
| retired | `tun_kalimba_e4` | tuned | 1 | retired toy/glass/temple timbre (A1) |
| retired | `tun_kalimba_e5` | tuned | 1 | retired toy/glass/temple timbre (A1) |
| retired | `tun_kalimba_f4` | tuned | 1 | retired toy/glass/temple timbre (A1) |
| retired | `tun_kalimba_f5` | tuned | 1 | retired toy/glass/temple timbre (A1) |
| retired | `tun_kalimba_g4` | tuned | 1 | retired toy/glass/temple timbre (A1) |
| retired | `tun_kalimba_g5` | tuned | 1 | retired toy/glass/temple timbre (A1) |
| retired | `tun_lens_caught` | tuned | 1 | glass swell / reward chord of the journey's light-caught moment (A1, A2) |
| retired | `tun_lens_caught_short` | tuned | 1 | glass swell / reward chord of the journey's light-caught moment (A1, A2) |
| retired | `tun_music_box_a5` | tuned | 1 | retired toy/glass/temple timbre (A1) |
| retired | `tun_music_box_a6` | tuned | 1 | retired toy/glass/temple timbre (A1) |
| retired | `tun_music_box_b5` | tuned | 1 | retired toy/glass/temple timbre (A1) |
| retired | `tun_music_box_b6` | tuned | 1 | retired toy/glass/temple timbre (A1) |
| retired | `tun_music_box_c5` | tuned | 1 | retired toy/glass/temple timbre (A1) |
| retired | `tun_music_box_c6` | tuned | 1 | retired toy/glass/temple timbre (A1) |
| retired | `tun_music_box_c7` | tuned | 1 | retired toy/glass/temple timbre (A1) |
| retired | `tun_music_box_d5` | tuned | 1 | retired toy/glass/temple timbre (A1) |
| retired | `tun_music_box_d6` | tuned | 1 | retired toy/glass/temple timbre (A1) |
| retired | `tun_music_box_e5` | tuned | 1 | retired toy/glass/temple timbre (A1) |
| retired | `tun_music_box_e6` | tuned | 1 | retired toy/glass/temple timbre (A1) |
| retired | `tun_music_box_f5` | tuned | 1 | retired toy/glass/temple timbre (A1) |
| retired | `tun_music_box_f6` | tuned | 1 | retired toy/glass/temple timbre (A1) |
| retired | `tun_music_box_g5` | tuned | 1 | retired toy/glass/temple timbre (A1) |
| retired | `tun_music_box_g6` | tuned | 1 | retired toy/glass/temple timbre (A1) |
| retired | `ui_checkpoint` | ui | 1 | C-E-G arpeggio: a reward figure (A2) |
| retired | `ui_page_turn` | ui | 1 | UI with a glass shimmer layer (A1) |
| retired | `ui_title_whisper` | ui | 1 | UI with a glass shimmer layer (A1) |
