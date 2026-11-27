# Report: audio:synth (audio workflow)

## SUNTURN tuned and designed synth audio: report

A note on scope first. The relayed user request ("unreal engine 5 kullanırsak çok iyi görsel istiyorum", i.e. "if we use UE5 I want very good visuals") is about visuals. This audio step doesn't conflict with it, so I did the computed task as given. No git state was changed.

All 105 sounds are rendered and verified, and the 105 synth entries are merged into the shared manifest. Pitch, clipping, tail, loop-seam and set-loudness checks all pass. Two re-renders gave byte-identical files (md5 matched).

### Code (`/home/user/myfirst2dgame/pipeline/audio/synth/`)
- `dsp.py`: the building blocks.
  - Oscillators, periodic noise, biquads and a time-varying band-pass.
  - A modal model with beating split pairs (the stronger partner sits exactly on pitch, the weaker one a few tenths of a Hz above), a slow-bloom rise term, and mallet-contact excitation.
  - Stereo radiation spread, early-reflection rooms and circular reverb for loops.
  - Tail trim, float64 internal processing, TPDF dither to 16-bit WAV, and OGG via ffmpeg/libvorbis q6.
- `instruments.py`: every sound design.
- `analysis.py`: the measurements and pictures.
  - Pitch two ways: a Gaussian-window FFT peak with log-parabolic interpolation, and a band-limited autocorrelation.
  - BS.1770 integrated loudness and maximum momentary loudness; peak, clip count, tail level.
  - Loop seam scores: sample step, curvature and spectral flux across the seam.
  - Spectrogram and waveform contact sheets (log-frequency spectrogram, dB waveform).
- `render.py`: `/opt/sunturn/venv/bin/python pipeline/audio/synth/render.py [--only PREFIX] [--no-manifest]` regenerates everything in about 36 s.

### Inventory (98 tuned + 7 UI)
WAV 16-bit/44.1 kHz stereo, except the two pads, which are OGG Vorbis q6.
- **Bells and notes** (`Sunturn/SourceAssets/audio/tuned/`):
  - `tun_bell_small_{c5..c7}`: 15 notes, full C-major diatonic; the pentatonic ones are flagged in the manifest note.
  - `tun_chime_glass_{c5..c7}`: 15 notes.
  - `tun_kalimba_{c4..c6}`: 15 notes.
  - `tun_music_box_{c5..c7}`: 15 notes.
  - `tun_bell_bronze_strike_{1,2,3}` (about 15.9 s each) and `tun_bell_bronze_log_touch`.
  - `tun_bell_town_strike` (G3) and `tun_bell_town_quarter`. The quarter is an original phrase, E4 D4 E4 C4 . D4 G3.
  - `tun_bell_lokum_{1..6}` (A6).
  - `tun_incense_chime_{g5,a5,c6,d6,e6}`.
- **Clock:** `tun_clock_tick`, `tun_clock_tock`, and `tun_clock_tick_loop` (10 s loop, one beat per second).
- **Astrolabe:**
  - `tun_astrolabe_raise` and `_lower`
  - `tun_astrolabe_tick_{1..5}` (round-robin)
  - `tun_astrolabe_turn_loop` (4 s loop, 4 ticks/s, built for 0.7x–1.5x pitching)
  - `tun_astrolabe_arc_limit`
  - `tun_astrolabe_window_found` (a C(add9) glass chord)
- **Lens and atmosphere:**
  - `tun_lens_caught` (9.6 s) and `tun_lens_caught_short` (2.5 s)
  - `tun_aurora_pad.ogg` (30 s) and `tun_beam_hum.ogg` (6 s)
  - `tun_wind_gust_{1..4}` (3.9–5.3 s)
- **UI** (`Sunturn/SourceAssets/audio/ui/`): `ui_menu_move`, `ui_select`, `ui_back`, `ui_page_turn`, `ui_title_whisper`, `ui_not_yet` (a wooden tock-tock), `ui_checkpoint`.

### Manifest
- My entries are merged by id into the `"sounds"` array of `Sunturn/SourceAssets/audio/audio_manifest.json`, under a file lock.
- The colleague's 102 entries were kept: 207 entries in total, no duplicates.
- Each entry has: id, file, category (tuned/ui), loop, duration_s, lufs, lufs_momentary_max, peak_db, midi_note, base_gain, suggested_base_gain_db (matching the colleague's field name), pitch_variance, channels, sample_rate, source "synth", owner "audio_synth", note.
- Tuned notes also carry pitch_hz and pitch_error_cents; loops carry their seam scores.

### Loudness rules
- **Playable sets** (each scale, Lokum, the round-robin ticks, the gusts): every member is matched by maximum momentary loudness, then one common gain puts the loudest peak at −3 dBFS. The spread inside every set is 0.00 LU. I used momentary maximum because integrated loudness's −70 LUFS gate can flip on decaying tails.
- **Groups with intended dynamics** (bronze strikes, town bell, clock): one common gain, so the levels between members are kept on purpose. For the bronze bell, peaks are −9.8, −7.0 and −3.0 dBFS for strikes 1–3, and −18.7 for the log touch.
- **Single one-shots:** peak −3 dBFS (TECH_SPEC §6.3).
- **Pads:** −24 LUFS integrated (−23.98 and −23.95).

### Pitch accuracy (78 pitched files; target ±5 cents)
| Family | FFT max error | Autocorrelation max error |
|---|---|---|
| bell_small | 0.59 c | 0.48 c |
| chime_glass | 1.72 c | 1.37 c |
| kalimba | 0.41 c | 0.50 c |
| music_box | 0.97 c | 0.70 c |
| bronze strikes (C2, 65.40 Hz) | 0.26 c | 1.86 c |
| bronze log touch | 3.52 c | 2.13 c |
| town bell (prime G3) | 0.56 c | 0.51 c |
| Lokum | 0.01 c | 0.86 c |
| incense | 0.65 c | 0.39 c |
| window_found (C4 root) | 0.08 c | 0.19 c |

- Overall worst: 3.52 c by FFT and 2.13 c by autocorrelation, both on the log touch.
- In the first pass the bronze bell measured −4.6 to −11 c depending on the analysis window. My probe showed a beating pair with unequal partners reads at the stronger partner, so I redesigned the split pairs to put the stronger one exactly on pitch.
- On the town bell, the measured note is the prime. The nominal (an octave up) is the loudest partial in the attack, and the hum dominates the long sustain; both are normal for church bells.

### Other checks
- 0 clipped samples; maximum peak −3.00 dBFS.
- Every one-shot ends at −84.8 dBFS RMS or lower over its last 50 ms (requirement: below −70).
- The loops are periodic by construction (all frequencies are multiples of 1/L and the reverb wraps around).

| Loop | Seam step / 99.9th-percentile step | Spectral flux at seam / 95th percentile |
|---|---|---|
| clock tick loop | 0.000 | 0.00 |
| astrolabe turn loop | 0.085 | 1.06 |
| aurora pad, decoded OGG | 0.23 | 0.97 |
| beam hum, decoded OGG | 0.70 | 0.98 |

- Decoded OGG length is exactly 30.000 s and 6.000 s. The codec error was the same level at the start, middle and end, so the encoder adds nothing at the edges.

### What the spectrograms showed (all looked at)
Sheets are in `/tmp/sunturn-synth/inspect/<family>.png`.
- **Small bells:** clear, separate inhar­monic partials; upper ones die faster; slow beating visible. In the first pass the fundamental beat went to full silence; I made the beating partial.
- **Bronze bell, three iterations:**
  1. Too dark, nothing above about 600 Hz (the log contact time was 7–14 ms), a click where the ringing was cut off at the end, and the log touch was only noise.
  2. Contact shortened to 2.4–4.8 ms and short-lived shell modes added: a brief bright "gon" up to about 1.5 kHz, fades instead of hard cuts, and the touch made audible.
  3. Hum and second partial now swell in after the strike, then a long beating bloom with about 3.2 s lobes that lasts to 16 s.
- **Lens, three iterations:**
  1. The swell entries were inaudible and the chord sat flat like an organ.
  2. A convex crescendo, a rising lead-in arpeggio, and a chord that decays — but there was a broadband click at the opening, caused by the swell voices restarting their attack.
  3. Voices continue smoothly through the opening. The final picture: single glass note → three-voice bloom → open C-major chord with a sparkle shower → clean tail. The short version has the same shape.
- **Astrolabe, three iterations:**
  1. The raise and lower were noise blobs, and the turning loop was a wall of broadband ticks.
  2. High-passed brass slide plus a visible rising/falling glass glide and arpeggio.
  3. Felted (soft) pawl ticks in the loop with a 7 kHz low-pass and less friction noise. The shimmer lines are now clear between ticks.
- **Glass chimes:** the high notes had a sub-fundamental haze, caused by a fixed mallet contact time. Fixed with contact relative to the note's period plus a 4th-order high-pass. A faint diffuse cone remains in the early reverb.
- **Pads:** the aurora pad is smooth, with slowly breathing partials and moving air formants. The beam hum is steady with shimmer.
- **Other fixes:** the title whisper and wind gusts had heavy energy below 200 Hz, which I removed. Gust formants are now visible and moving.

### Honest assessment
**Strongest:**
- The bronze temple bell.
- Small bells, Lokum's bell and the incense chimes (the bounce and release click read well).
- The town bell and its quarter phrase.
- The lens swell, both versions.
- The kalimba.
- The clock tick/tock and its loop.

**Good:**
- Music box.
- window_found.
- The astrolabe tick set.
- The aurora pad: smooth, but a bit regular and organ-like.

**Merely acceptable:**
- Glass chimes: clean pitch, but the attack reverb haze is still visible and the sound is fairly plain.
- Astrolabe raise/lower: a nice glide, but the detent clicks are still broadband transients. They last 2.4 s with the reverb tail, although the audible gesture is about 0.8 s.
- Astrolabe turn loop: still denser and more hissy than ideal. It needs a listen at 0.7x and 1.5x in the engine.
- Wind gusts: these are the most "synthetic" — good shapes, but generic noise texture.
- Beam hum: works, but simple.
- UI set: functional; ui_title_whisper runs 5.0 s because of the hall tail.

**Not verified:**
- No human has listened to any of this.
- Perceived loudness between sets is a judgement call; the base gains in the manifest are starting points, not measured mix levels.
- How the 65 Hz bronze fundamental comes across on small speakers.
- How anything behaves inside Unreal.

Scratch files are under `/tmp/sunturn-synth/` (`report.json` with every measurement, `summary.txt`, `inspect/*.png`).

