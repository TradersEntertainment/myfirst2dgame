# SUNTURN — Audio

State after the independent audio QA pass (2026-11-27). Everything lives in
`Sunturn/SourceAssets/audio/<category>/` and is listed in `Sunturn/SourceAssets/audio/audio_manifest.json`
(215 entries, 239 files, 122.9 MB). Nobody has listened to any of it. Every statement below comes from
measurements (`pipeline/audio/qa.py`) and from looking at spectrograms (`previews/audio/*.jpg`).

## 1. Where things come from

| Category | Files | Source | Pipeline |
|---|---|---|---|
| music | 11 | ElevenLabs music (instrumental forced) | `pipeline/audio/generate.py` + `sounds.json` |
| ambience | 23 | ElevenLabs sound generation, looped by equal-power cross-fade | same |
| loops (positional) | 11 | same | same |
| sfx | 89 files / 65 ids (footsteps: 8 ids × 4 variants) | same | same |
| tuned | 98 | synthesised (exact pitch) | `pipeline/audio/synth/render.py` |
| ui | 7 | synthesised | same |

Format contract (TECH_SPEC §6.3), all verified with ffprobe: music, ambience, positional loops, aurora pad and
beam hum are OGG Vorbis 44.1 kHz stereo; everything else is 16-bit PCM WAV 44.1 kHz (sfx mono, tuned/ui stereo).
Loudness, verified with ffmpeg ebur128: music −18 LUFS (±0.1), ambience and positional loops −24 LUFS
(lantern flame −26.4, small fire −25.3, potter wheel −24.3, on purpose / within tolerance), SFX sample peak
−3 dBFS. Tuned scales are loudness-matched per set and then share one gain (the loudest note of the set is at
−3 dBFS), so individual notes sit between −3 and −7 dBFS — intentional, do not "fix" it per note.

## 2. QA tool

```
/opt/sunturn/venv/bin/python pipeline/audio/qa.py            # measure all, cross-check manifest
/opt/sunturn/venv/bin/python pipeline/audio/qa.py --sheets   # + spectrogram contact sheets -> previews/audio/
/opt/sunturn/venv/bin/python pipeline/audio/qa.py --only sfx_cmn_step
/opt/sunturn/venv/bin/python pipeline/audio/qa.py --zoom loops/loop_cmn_fountain.ogg   # detail view (seam in red)
```
Report: `/tmp/sunturn-audioqa/qa_report.txt` and `.json`. It measures container/codec/rate/channels/bit
depth, integrated LUFS + true peak (ffmpeg ebur128), duration, leading silence, tail level, DC, clipped samples,
spectral centroid/bandwidth, crest factor, sub-40 Hz energy share; **loops**: the wrap of `x||x` is compared
with ~150 random interior cut points of the same file on four statistics (HF click energy, sample step, 100 ms
level jump, log-spectral distance) — a seam fails only if it is more extreme than ≥ 99.5 % of the file's own
interior cuts *and* above an absolute threshold; **tuned notes**: pitch error in cents (strongest peak within
±150 cents of the expected fundamental, 2^19-point FFT); **one-shots**: spectral-flux onsets (a footstep may
only contain events within 0.25 s of its first onset — heel-toe / snow crunch — nothing later).
Manifest cross-check: every listed file exists, every file on disk is listed, ids unique and `[a-z0-9_]`,
category = folder, file name = id, duration / LUFS / channels match the measurement, ambience/loops flagged loop.

Result now: **239 files: 223 PASS, 16 WARN, 0 FAIL; manifest consistent.**
The 16 WARNs are accepted: 6 slow-attack swells (lens caught ×2, wind gusts ×4 — designed to bloom from
nothing), title whisper (85 ms soft attack), astrolabe turn loop (−19.8 LUFS, it is a foreground SFX loop not
an ambience bed), 3 ambience seams at the 99th percentile of their own interior cuts with no visible
discontinuity (valley wind, arctic wind, workshop room — inspected in zoom views), and the 5 incense chimes
(a 90 ms wooden release "tk" precedes the bowl strike, by design).

## 3. What this QA pass changed

| What | Problem found | Fix |
|---|---|---|
| all 32 footstep files (cobble, earth, grass, sand, snow, stone, tortoise, wood) | slicer ran each step to 40 ms before the next step's envelope peak, so slices contained the start of the next step; noisy-bed steps were cut while loud (tail −10 dB) | rewrote `slice_steps` in generate.py (ends at decay / before the next step's rise, rejects undecayed steps, raised-cosine fade); re-sliced from the raw takes |
| grass + sand footsteps | raw takes were continuous rustle with no distinct steps | regenerated with a "single step, then silence" prompt (grass now clearly stepped; sand still mushy — see §7) |
| amb_nil_temple_interior, amb_jpn_snow_wind, amb_pro_town_hush, amb_pro_workshop_room, amb_kap_valley_wind, amb_kap_launch_field | 13–45 % of energy below 40 Hz (temple interior: centroid 91 Hz, mostly rumble); wasted headroom, mud on big speakers | `master.highpass_hz: 55` (new option) and re-mastered; still −24 LUFS, true peaks dropped up to 5.6 dB |
| sfx_cmn_hop | sub-40 Hz thump | `highpass_hz: 60` |
| sfx_cmn_cat_purr, sfx_prg_clockwork_ratchet | take ended while sounding; 80 ms fade gave an audible cut (tail −20 dB) | new `master.fade_out_s` (0.9 s / 0.3 s) |
| new sounds (§5 gaps) | — | snore, shell hide, horse snort, basket creak, marionette clack, snow melt, lighthouse shutter clack, potter's wheel loop |
| loop_kap_potter_wheel first take | irregular kick thumps with tempo change across the seam — wrong kind of sound | regenerated ("steady whirr, no knocks") |
| sfx_kzy_shutter_clack first take | ringing crash + hum floor; second take had three clacks | new `master.window_s` keeps the loudest single clack (0.115 s) |

No synthesised sound failed: all 65 named-pitch notes (bell, glass chime, kalimba, music box, incense chime) are within −1.4…+1.0 cents, the clock and
astrolabe loops are seamless, all decays end below −72 dB. The synth code was not changed.

`generate.py` changes (all opt-in per sound in `sounds.json`, existing sounds unaffected unless they set them):
`master.highpass_hz` (loops and one-shots), `master.fade_out_s`, `master.window_s`, footstep `fade_frac` /
`group_s`; env `SUNTURN_AUDIO_WORK` (work dir; this pass used `/tmp/sunturn-audioqa/work`) with read-only
fallback to the earlier raw downloads in `/tmp/sunturn-audio/raw` (`SUNTURN_AUDIO_LEGACY_RAW`).

## 4. Credits

ElevenLabs account `character_count` 412 326 before this pass, 412 936 after: **610 credits** (local estimate of
the 12 requests: 606; the colleagues' generation run before it used ≈ 29.5–34 k). Budget for this pass was 8 000.

## 5. Coverage by chapter (v1)

Legend: ✓ exists · ↺ reuse of a shared sound · ✗ missing (essential) · – missing (nice to have).

### Prologue — Saatli, 05:17 (time cannot turn)
- Music: `mus_pro_theme` ✓ (solo oud brief; plays after the doorstep intro, silence between plays).
- Ambience: `amb_pro_town_hush` (base, outdoors) ✓, `amb_pro_crickets` ✓, `amb_pro_workshop_room` (interiors, stairs, clock room) ✓. Distant sea line – (could reuse `amb_fin_morning_birds_sea` very low; it has gulls though).
- Positional: fountain `loop_cmn_fountain` ✓; street lamp / Lokum candle `loop_cmn_lantern_flame` ✓. **No clock tick** (by design).
- Puzzles: fish from basin — pickup ✓ (splash ↺ `sfx_jpn_fruit_splash`); cat on pot — `sfx_cmn_cat_meow`, `sfx_cmn_cat_purr` ✓, pot moved ↺ `sfx_cmn_pottery_clink`; key ✓ `sfx_cmn_key_turn`; workshop door ✓ `sfx_cmn_door_wood`; matches ✓ `sfx_cmn_match_strike`; candle ✓ `sfx_cmn_candle_catch`; Lokum wakes — Lokum bell ✓ (stretch/yawn –); send Lokum — tortoise steps ✓; latch ✓ `sfx_cmn_gate_latch`; astrolabe on pedestal, lenses glow ✓ `tun_astrolabe_window_found` / `tun_chime_glass_*`; journal opens ✓ page turn.
- Life: snoring window ✓ `sfx_cmn_snore` (new); moth –; laundry flap ↺ `sfx_nil_sail_flap` (quiet).

### I — Kapadokya, 04:45–07:15 (hour 06:05)
- Music: `mus_kap_theme` ✓.
- Ambience: `amb_kap_valley_wind` (all hours; louder outside the calm window) ✓, `amb_kap_dawn_chorus` ✓, `amb_kap_village_waking` ✓, `amb_kap_launch_field` ✓; gusts `tun_wind_gust_1..4` ✓.
- Positional: kiln `loop_cmn_small_fire` ✓, burner `loop_kap_burner_roar` ✓, potter `loop_kap_potter_wheel` ✓ (new).
- Puzzle 1 rooster: snoring balloonist ✓ `sfx_cmn_snore` (new), corn pickup ✓, rooster crow ✓, rooster pecking –. Puzzle 2 burner: gate latch ✓, tunnel (tortoise steps) ✓, taper ✓, burner ignite ✓, inflate ×3 ✓. Puzzle 3 calm: cart push ✓ `sfx_cmn_cart_roll`, ropes ✓, basket climb ✓ `sfx_kap_basket_creak` (new).
- Set piece: ride (launch field + burner + valley wind), first ray → `tun_lens_caught` + `mus_cmn_light_caught` ✓.
- Life: pigeons ✓, tea glasses ↺ pottery clink, horse ✓ `sfx_kap_horse_snort` (new), potter ✓.

### IV — Nil, 10:00–14:00 (hour 12:00)
- Music: `mus_nil_theme` ✓.
- Ambience: `amb_nil_river_lapping` (always) ✓, `amb_nil_village_day` ✓, `amb_nil_palms_insects` (peak at noon) ✓, `amb_nil_temple_interior` (hall + sanctuary) ✓.
- Positional: channel / water clock `loop_cmn_pouring_water` + `loop_cmn_stream` ✓, landing `loop_kzy_pier_lapping` ↺, sunbeam `tun_beam_hum` ✓.
- Puzzle 1 ferry: boatman naps ✓ `sfx_cmn_snore`, sail fills ✓, boarding ✓ `sfx_nil_boat_creak`. Puzzle 2 water clock: shaduf ✓, pour ✓, Lokum sits (tortoise steps + bell) ✓, stone door ✓. Puzzle 3 mirrors: pivot ✓, beam ✓.
- Set piece: gold ignites → lens caught ✓; dust-mote shimmer –.
- Life: donkey ✓, ibis ✓, cats ✓, scarab –, heat shimmer (insects bed) ✓.

### IX — Prag, 18:30–21:30 (hour 20:00)
- Music: `mus_prg_theme` ✓; busker music box: `tun_music_box_c5..c7` ✓ (notes only — a short busker phrase still has to be sequenced by the game or rendered).
- Ambience: `amb_prg_evening_city` (until ~20:00) ✓, `amb_prg_night_street` (after) ✓, `amb_prg_river_bridge` ✓.
- Positional: gas lamps `loop_cmn_lantern_flame` ✓, clock interior `loop_prg_gears_turning` ✓, bakery steam ↺ `loop_jpn_steam_vent` (low).
- Puzzle 1 lamplighter: lamp ignite ✓, house sign reveal ↺ glass chime. Puzzle 2 marionettes: hang ✓ `sfx_prg_marionette_clack` (new). Puzzle 3 gears: gear click ✓, treadwheel ratchet ✓.
- Set piece 20:00 strike: figures ✓ `sfx_prg_automaton_whirr`, rooster ↺ `sfx_kap_rooster_crow`, **Orloj bell strikes ↺ `tun_bell_town_strike`** (that is Saatli's own bell, G3; pitch it down ~3 semitones or render a second bell in the synth if the two clocks must differ).
- Life: swans ✓, tram ✓, cat ✓.

### X — Japonya, 20:00–23:30 (hour 22:00)
- Music: `mus_jpn_theme` ✓.
- Ambience: `amb_jpn_snow_wind` (base) ✓, `amb_jpn_bamboo_snow` ✓, `amb_jpn_hot_spring` ✓.
- Positional: stream under the bridge `loop_cmn_stream` ✓, vents `loop_jpn_steam_vent` ✓, stone lanterns `loop_cmn_lantern_flame` ✓.
- Puzzle 1 monkeys: tree shake ↺ `sfx_jpn_bamboo_shake`, fruit splash ✓, monkeys ✓. Puzzle 2 lanterns: taper ✓, snow melt ✓ `sfx_jpn_snow_melt` (new). Puzzle 3: incense catch ✓, chimes `tun_incense_chime_*` ✓, log ✓ `sfx_jpn_log_swing`, great bell `tun_bell_bronze_log_touch` + `tun_bell_bronze_strike_1..3` ✓.
- Set piece: bell rolls down the valley ✓, snow slides ✓.
- Life: snow footsteps ✓, breath clouds –, tanuki –.

### XII — Kuzey, 22:30–01:30 (hour 00:00)
- Music: `mus_kzy_theme` ✓; aurora `tun_aurora_pad` ✓ (fade in toward midnight).
- Ambience: `amb_kzy_arctic_wind` (base) ✓, `amb_kzy_fjord_boats` (creaks, pier) ✓, `amb_kzy_seabirds` (thins toward midnight) ✓.
- Positional: pier `loop_kzy_pier_lapping` ✓, sauna `loop_jpn_steam_vent` ↺, cabin stove `loop_cmn_small_fire` ↺, lighthouse beam `tun_beam_hum` ↺.
- Puzzle 1 tide: causeway water ↺ river lapping (a receding-tide swell –). Puzzle 2 lamp: bucket crank ✓, candle ✓, lens wipe ✓, shutter rhythm ✓ `sfx_kzy_shutter_clack` (new). Puzzle 3 boat: lens rotate ✓ `sfx_kzy_lighthouse_rumble`, horn ✓.
- Life: puffins ✓, reindeer ✓, whale ✓, cat ✓.

### F — Saatli finale
- Music: `mus_fin_theme` ✓.
- Ambience: `amb_fin_town_morning` ✓, `amb_fin_morning_birds_sea` ✓, `amb_fin_festival_square` ✓.
- Clock: tick returns ✓ — two versions exist: `tun_clock_tick_loop` (synth, exactly 1 beat/s, recommended) and `loop_cmn_clock_tick` (generated, 1 tick/s, 12 s). Bells ✓ `tun_bell_town_strike`, `tun_bell_town_quarter`.
- Town wakes: shutters opening –, simit cart ✓ cart roll, bunting ↺ sail flap, children/cats ✓ (in festival bed).

### Shared / signature
Astrolabe raise / lower / ratchet ticks ×5 / turn loop / arc limit / window found ✓; light caught (9 s + 2.5 s)
✓; Lokum's bell ×6 ✓; Lokum shell hide ✓ (new); Lale hop / land / pickup / putdown ✓; journal page, pencil,
brush ✓; UI ×7 ✓; menu, arrival, postcard and light-caught stingers ✓.
Not made: Lale humming when idle (a voice — deliberately not generated; needs a real recording or nothing).

**Essential gaps now: none.** Remaining nice-to-haves are marked "–" above.

## 6. Intended mix

Bus targets (dB relative to file level; the files are already at −18 / −24 LUFS / −3 dBFS):

| Bus | Gain | Notes |
|---|---|---|
| Music | 0 dB, duck −6 dB under stingers (light caught, arrival, postcard) and −4 dB while the astrolabe is raised | music plays once, then 20–60 s silence before repeating (patient, not wall-to-wall) |
| Ambience beds | 0 dB per bed, sum of active beds ≤ 3 at once | cross-fade 2–4 s on hour/zone changes, follow the hour continuously while turning time |
| Positional loops | manifest `suggested_base_gain_db`, radius from `spatial.radius_m` | lantern flame is meant to be barely audible (−8 dB) |
| SFX | manifest gain (footsteps −12, tortoise −16 with ±0.05–0.08 pitch variance, round-robin variants) | |
| Tuned / UI | 0 to −6 dB | ratchet ticks: play one per hour-tick while turning, random of 5 |

Ambience layers by hour (from the manifest `hours`):

| Chapter | Always | By hour / zone |
|---|---|---|
| Prologue | town hush 0, crickets −3 | workshop room in interiors (replaces hush + crickets, 1.5 s cross-fade) |
| Kapadokya | valley wind 0 (+3 dB before 05:50 and after 06:40, i.e. outside the calm window) | dawn chorus 05:20→ (full by 06:15), launch field −2 from 05:40 near the field, village waking −2 from 06:00 |
| Nil | river lapping 0 | village day −2 10:00–12:30 (thinning toward noon), palms/insects 0 10:30–13:30 (peak at noon), temple interior 0 inside (outdoor beds −12 dB) |
| Prag | river bridge 0 on the bridge | evening city 18:30–20:30, night street 19:45–21:30 (overlap = cross-fade) |
| Japonya | snow wind 0 | bamboo snow −2 on the path/steps, hot spring 0 at the pool |
| Kuzey | arctic wind 0, fjord boats 0 | seabirds −3 22:30–00:30 thinning, aurora pad rising to 0 dB at 00:00 |
| Finale | — | morning birds/sea 05:00–18:00, town morning 05:30–12:00, festival −2 06:00–20:00, clock tick loop near the tower |

## 7. Adding or regenerating a sound

1. Add / edit the entry in `pipeline/audio/sounds.json` (id `[a-z0-9_]`, category, chapter, kind
   `music | ambience | loop | oneshot | footsteps`, duration, prompt, master settings, gain, note). Prompts end
   with "no music, no voices" (music: "instrumental only, no vocals").
2. `SUNTURN_AUDIO_WORK=/tmp/sunturn-<you>/work /opt/sunturn/venv/bin/python pipeline/audio/generate.py --dry-run --only <id>` (shows credits: ~12/s sfx, ~15/s music).
3. Generate: `... generate.py --budget <limit> --only <id>`; regenerate an existing one: `--regen <id>`;
   re-master from the raw download for free: `--remaster <id>`. The manifest is updated automatically.
4. Synthesised sounds: edit `pipeline/audio/synth/instruments.py` / `render.py`, then
   `/opt/sunturn/venv/bin/python pipeline/audio/synth/render.py --only <prefix>`.
5. Run `pipeline/audio/qa.py --only <id>` and **look** at `--zoom` / `--sheets` output before calling it done.

## 8. Known weak spots / risks

- **Nobody has listened.** Measurements prove format, loudness, seams, pitch, tails and onsets; they cannot prove
  that a prompt produced the *right* or *pleasant* sound. Highest risk: the 11 music pieces (tone, cultural
  feel, "no pastiche", hidden vocals). Spectrogram inspection showed steady instrumental harmonics and no
  vibrato/formant tracks typical of singing, and every piece fades in and rings out to silence — but taste
  cannot be measured. Listen to the music first.
- Footsteps on sand remain mushy (the generator does not produce crisp sand steps); grass steps are soft. Wood
  steps carry small after-rattles (inside 0.25 s).
- `sfx_kzy_shutter_clack` is a 0.115 s bright clack cut out of a generated take — may sound thin; it might be
  better synthesised.
- `loop_kap_potter_wheel` has steady tonal lines (~250 / 600 Hz) and may read as an electric motor.
- `sfx_cmn_shell_hide`, `sfx_kap_basket_creak` spectrograms are noisy/ambiguous: plausible but unverified.
- `sfx_cmn_snore` is a voice-like sound; it reads as "comic snore + whistle" in the spectrogram, check it is
  gentle and not gross.
- `sfx_kzy_boat_horn_far` is a loud (−8 LUFS) sustained low tone with a fairly sudden stop; in fog this could
  feel ominous — keep its gain low (manifest suggests −6 dB or lower) and let distance do the rest.
- The great temple bell (`tun_bell_bronze_strike_*`) has its energy around 65–130 Hz (spectral centroid 70–100 Hz): huge
  on good speakers, weak on laptop speakers. The set-piece may need a brighter strike partial for small speakers.
- Two clock-tick loops exist (synth and generated); use one (synth recommended) to avoid confusion.
- `tun_lens_caught` blooms from silence for ~1.2 s before it becomes audible (by design); trigger it slightly
  before the visual moment.
- Manifest `lufs` for sounds shorter than 0.4 s reads −70 (ebur128 needs 400 ms); ignore it for those.
- Size: 122.9 MB total; **tuned/ is 64.9 MB** (98 stereo 16-bit WAVs; the three 15.8 s bronze strikes are 2.8 MB
  each, town bells 2.1–2.3 MB, 10 s clock-tick loop 1.8 MB). Rendering tuned notes mono, or the long bells/loops
  as OGG, would roughly halve it; not done here because it changes file names/formats other code may expect.
  Music 25 MB (fine for 11 pieces), ambience 15 MB, sfx 12.6 MB.
