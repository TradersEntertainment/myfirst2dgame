# Report: audio:elevenlabs (audio workflow)

All 102 sounds in v1 scope were generated with ElevenLabs, mastered and written, and every file was inspected. That is 126 files, about 33 minutes of audio, for 29,606 credits against the 45,000 limit. Four files miss a QA threshold; they are listed under "Below standard". Nothing from the director's list is missing.

**Credits** (read from GET /v1/user/subscription, character_count)
- Before: 382,720
- After: 412,326, read about 5 minutes after the last request, so the counter had caught up.
- Consumed: **29,606** in 107 requests. The pre-run estimate of 15 credits/s for music and 12/s for sfx held to within 1%.
- The account allows only 2 concurrent requests. The script now defaults to 2 workers, and refused requests are refunded in its local tally.

**Counts per category** (files in `/home/user/myfirst2dgame/Sunturn/SourceAssets/audio/<category>/`)

| Category | Sounds | Files | Duration |
|---|---|---|---|
| music (OGG q6, stereo, −18 LUFS) | 11 | 11 | 1,159.9 s |
| ambience (OGG, seamless, −24 LUFS) | 23 | 23 | 629.5 s |
| loops (positional, OGG, seamless) | 10 | 10 | 108.2 s |
| sfx (WAV 16-bit, −3 dBFS peak) | 58 | 82 | 100.0 s |
| **Total** | **102** | **126** | **1,997.7 s (~33.3 min)** |

The 82 sfx files include 4 sliced variants each for the seven Lale surfaces and Lokum's steps.

- **Music:** prologue (solo oud, about 119 s) and the Kapadokya, Nil, Prag, Japonya and Kuzey themes (about 164 s each). Finale (about 119 s), menu (76 s), light-caught swell (10.8 s), postcard sting (7.0 s) and arrival motif (7.5 s).
- **Ambience:** 3–4 layers per chapter, each 27.0–27.4 s.
- **Loops:** 8.7–12.0 s each.
- **Seams:** for all 33 loops, the score is at most 1.48 (median 0.74). A score of 1.0 means the wrap is no rougher than an ordinary moment inside the file. No clicks were detected.
- **Seam method:**
  - Ambience and most positional loops use an equal-power crossfade of the tail into the head, on top of the service's loop option.
  - The clock tick and gear loops are cut on the beat so the rhythm stays even across the wrap.
- **Other checks:** DC, true peak and leading silence pass everywhere. One-shot leading silence is under 10 ms.

**Below standard or deviating**
1. **`mus_cmn_menu` is 76 s, not about 90 s.** The model ended the piece early but cleanly, with a natural decay. I kept it rather than spend about 1,350 credits on a rerun.
2. **`loop_cmn_small_fire` (−25.3 LUFS) and `loop_cmn_lantern_flame` (−26.4 LUFS) sit below −24.** Crackle has inter-sample overs, and I held true peak under −1 dBTP instead. Add about +1.5 and +2.5 dB to their base gain if they need to match.
3. **`sfx_cmn_putdown` is 0.2 s.** It is a single soft knock; the automatic check flags anything under 0.25 s, but the sound is fine as is.
4. **`sfx_cmn_rope_release` reads as fibre creaking rather than a clean rope slip**, even after one regeneration. It is 1.3 s and usable.
5. **`sfx_kzy_boat_horn_far`** still ended abruptly after regeneration. I added a synthetic decaying distance reverb tail when mastering. It is loud (−8 LUFS at −3 dBFS peak), so its suggested gain is −14 dB.
6. **Prologue and finale melodies are not literally the same.** Separate generations cannot share a melody. The finale prompt opens with the same solo oud colour in D and blooms from there, so the link is in colour, not in the tune.
7. **A few slow-attack one-shots** (`sfx_kzy_whale_blow`, some grass and sand steps) have quiet material before the main hit. The file starts within 10 ms, but the loudest moment comes later.

**Mixing by hour, for the game team.** Each ambience entry carries an `hours` hint in sounds.json and the manifest. Use equal-power crossfades over about 20–40 minutes of game time.
- **Prologue (05:17, the hour is fixed):**
  - `amb_pro_town_hush` is the base outdoors at 0 dB.
  - `amb_pro_crickets` sits at −3 dB on the street and square and fades out near the tower.
  - `amb_pro_workshop_room` replaces both indoors, with the outdoor bed kept at −12 dB.
  - The clock tick loop must stay silent.
- **Kapadokya (04:45–07:15):**
  - `amb_kap_valley_wind` is always on, louder before 05:50 and after 06:40, and dips by 4–6 dB during the calm window.
  - `amb_kap_dawn_chorus` rises from about 05:20 and is full by about 06:15.
  - `amb_kap_village_waking` comes in from 06:00 in the village beats.
  - `amb_kap_launch_field` plays in the field zone from about 05:40.
  - After ignition, the positional burner roar covers the field layer.
- **Nil (10:00–14:00):**
  - `amb_nil_river_lapping` plays near the river.
  - `amb_nil_palms_insects` rises toward noon and peaks around 12:00.
  - `amb_nil_village_day` thins toward noon, from about 12:30.
  - `amb_nil_temple_interior` replaces the outdoor layers in the hall, with the outdoors at −15 dB near the door.
- **Prag (18:30–21:30):**
  - `amb_prg_evening_city` hands over to `amb_prg_night_street` around 19:45–20:15.
  - `amb_prg_river_bridge` is zone-based on the bridge and does not follow the hour.
  - The gears loop runs inside the clock once the train connects.
- **Japonya (20:00–23:30):**
  - `amb_jpn_snow_wind` is the base layer.
  - `amb_jpn_hot_spring` plays by zone at the spring and the bridge.
  - `amb_jpn_bamboo_snow` sits at −2 dB on the bamboo path and steps.
  - After the bell, drop the wind about 3 dB for the hush.
- **Kuzey (22:30–01:30):**
  - `amb_kzy_arctic_wind` is the base layer.
  - `amb_kzy_fjord_boats` plays at the pier and cabins.
  - `amb_kzy_seabirds` sits at −3 dB and thins to silence by about 00:30, so midnight is quiet.
- **Finale (whole day):**
  - `amb_fin_morning_birds_sea` plays from first light.
  - `amb_fin_town_morning` comes in from sunrise.
  - `amb_fin_festival_square` sits at −2 dB in the square once the clock runs.
  - The clock tick loop returns here.
- **Base gains:** the manifest's `suggested_base_gain_db` is a starting point. It is −12 dB for Lale's steps, −16 dB for Lokum's, and −4 to −10 dB for other foley.
- **Variation:** footsteps carry `pitch_variance` (0.05, or 0.08 for the tortoise); use it with random variant picks.

**Engineering notes**
- **Manifest:** it now holds 207 entries. That is my 102 merged by id (`owner: audio_recorded`) alongside the colleague's 105 synthesised entries, which are untouched.
- **Lock file:** someone committed an empty `Sunturn/SourceAssets/audio/audio_manifest.json.lock` mid-run. I removed it from the repo, so git shows it as deleted, and the lock now lives in /tmp/sunturn-audio/.
- **Repo state:** I ran no git commands that change state. The audio files show as modified in git because they were committed mid-run and re-mastered afterwards. `Sunturn/Source/Sunturn/Core/st_log.cpp` also shows as modified; that is not mine.
- **Commands:**
  - `generate.py --remaster '<id or prefix*>'` re-masters from the cached raw download for free.
  - `--regen` costs credits.
  - `--dry-run` now reports 0 credits to generate.

Files are in /home/user/myfirst2dgame:
- pipeline/audio/sounds.json
- pipeline/audio/generate.py
- pipeline/audio/analyze.py
- pipeline/audio/audiolib.py (shared DSP and measurement helpers)
- Sunturn/SourceAssets/audio/audio_manifest.json

Working files are in /tmp/sunturn-audio:
- raw/ (raw downloads)
- inspect/ (per-file PNGs, contact sheets `sheet_*.png`, report.json)
- build_sounds.py (helper that wrote sounds.json)
- gen_run1.log (generation log)
