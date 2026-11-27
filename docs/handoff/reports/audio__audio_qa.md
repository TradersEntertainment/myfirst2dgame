# Report: audio:qa (audio workflow)

## SUNTURN audio QA: final report

**Final state:** there are 239 audio files and 215 manifest entries. My checks give **223 PASS, 16 WARN, 0 FAIL**, and the manifest is consistent. Every listed file exists, every file on disk is listed, ids are unique and well-formed, each category matches its folder, and duration, LUFS and channels match my measurements.

### Counts
- **Pass:** 223 files.
- **Fixed:** 41 existing files re-mastered or re-sliced, 8 of them regenerated. On top of that, 8 new sounds were generated.
  - **All 32 footstep files.** The original slicer let each slice run into the start of the next step. Steps on grass and sand were cut off while still loud (the last 50 ms was only 10 to 20 dB below the peak).
    - I rewrote `slice_steps` in `generate.py` and re-sliced all eight surfaces from the raw takes.
    - Grass and sand were regenerated, because their raw takes were continuous rustle with no distinct steps.
  - **6 ambience beds had heavy low-frequency rumble.** In `amb_nil_temple_interior`, `amb_jpn_snow_wind`, `amb_pro_town_hush`, `amb_pro_workshop_room`, `amb_kap_valley_wind` and `amb_kap_launch_field`, 13 to 45 % of the energy was below 40 Hz. I added a 55 Hz high-pass and re-mastered them; they are still at −24 LUFS. `sfx_cmn_hop` got a 60 Hz high-pass.
  - **`sfx_cmn_cat_purr` and `sfx_prg_clockwork_ratchet` ended with an audible cut.** They now have a proper fade-out.
- **Still failing:** 0.
- **16 warnings, all accepted after I inspected them:**
  - 6 sounds that swell in slowly by design (light caught ×2, wind gusts ×4), plus the title whisper.
  - 5 incense chimes, which start with a 90 ms wooden "tk" before the strike, by design.
  - The astrolabe turn loop, at −19.8 LUFS (it is a foreground sound effect loop, not an ambience bed).
  - 3 ambience seams that score at the 99th percentile against their own file but show no visible break in zoom views.

**Synthesised sounds:** none failed. All 65 notes with a named pitch are within −1.4 to +1.0 cents, the synth loops are seamless, and every tail decays below −72 dB. I did not change the synth code.

**Seam checking:** my first, simpler seam metric produced false alarms on wind gusts, cricket pulses and clock ticks. I replaced it with one that compares the loop seam against about 150 random cut points inside the same file.

### Credits consumed
**610 credits**, measured on the account (412,326 before, 412,936 after); my own estimate for the 12 requests was 606. The budget was 8,000. The account count had already moved by 66 credits before I started, so another session may be using the account at the same time.

### Total size
**122.9 MB.** The `tuned/` folder alone is 64.9 MB: 98 stereo 16-bit WAVs, including three 15.8 s bronze bell strikes at 2.8 MB each and town bells at 2.1 to 2.3 MB. Rendering these in mono, or the long ones as OGG, would roughly halve the size. I only flagged this, because it changes formats and file names that other code may expect.

### Coverage gaps by chapter
New sounds I generated to close essential gaps:
- `sfx_cmn_snore`: the prologue's snoring window, plus the cue for the Kapadokya balloonist puzzle and the napping Nil boatman.
- `sfx_kzy_shutter_clack`: the lighthouse shutter rhythm puzzle.
- `sfx_cmn_shell_hide`: Lokum hiding in his shell.
- `sfx_kap_basket_creak`, `sfx_kap_horse_snort` and `loop_kap_potter_wheel`: Kapadokya.
- `sfx_prg_marionette_clack`: the Prag marionette puzzle.
- `sfx_jpn_snow_melt`: the Japonya lantern puzzle.

**No essential gaps remain.** Nice-to-haves still missing or covered by reusing another sound:
- **Prologue:** distant sea, Lokum stretching awake.
- **Kapadokya:** rooster pecking.
- **Nil:** scarab, dust-mote shimmer.
- **Prag:** the Orloj bell reuses Saatli's own town bell (pitch it down, or synthesise a second bell). The busker's music box exists only as single notes and still needs a sequenced phrase.
- **Japonya:** the yuzu tree shake reuses the bamboo shake; breath clouds.
- **Kuzey:** a receding-tide sound.
- **Finale:** shutters opening.
- **Lale humming:** deliberately not generated, because it is a voice.

### Honest risk assessment
Nobody has listened to any of this. The measurements prove format, loudness, seams, pitch, tails and onset counts, and I looked at every contact sheet plus zoomed views of the suspicious files. None of that shows whether a sound is the right sound or pleasant to hear.

- **Highest risk is the 11 music pieces:** tone, regional feel, pastiche, and hidden vocals. The spectrograms show steady instrumental harmonics with no singing-like contours, and every piece fades in and rings out cleanly, but taste cannot be measured. Listen to the music first.
- **Medium risk:**
  - Sand footsteps are still mushy.
  - The shutter clack is a thin 0.115 s piece cut out of a generated take; it might be better synthesised.
  - The potter's wheel has steady tonal lines and may sound like an electric motor.
  - Shell hide and basket creak look ambiguous in the spectrograms.
  - The far boat horn is loud and sustained and could feel ominous in fog; keep its gain low.
  - The great temple bell's energy sits around 65 to 130 Hz, so it will be weak on laptop speakers during its set piece.
  - There are two clock-tick loops (one synthesised, one generated); use one.

Everything else (UI, tuned notes, ambience beds, the bulk of the sound effects) is low risk technically and medium risk on taste.

`generate.py` has new per-sound options, all opt-in: `highpass_hz`, `fade_out_s`, `window_s`, and `fade_frac`/`group_s` for footsteps. It also takes a `SUNTURN_AUDIO_WORK` environment variable for its work directory, and reads the earlier raw downloads without modifying them. Backups of the original `generate.py`, `sounds.json` and manifest are in `/tmp/sunturn-audioqa/`. I ran no git commands that change state.

Files are in /home/user/myfirst2dgame:
- docs/AUDIO.md
- pipeline/audio/qa.py
- pipeline/audio/generate.py
- pipeline/audio/sounds.json
- Sunturn/SourceAssets/audio/audio_manifest.json
- previews/audio/ (13 spectrogram contact sheets)

Measurement reports: /tmp/sunturn-audioqa/qa_report.txt and /tmp/sunturn-audioqa/qa_report.json
