# Brief: AUDIO DIRECTION AND THE THEME — the sound of the new game, a clean catalogue, KF1 heard, and the tower's chime

From the director's chief of staff, 2026-11-27 (night), under the owner's standing brief. You are the audio director
(sound designer and composer) of GÜNDÖNDÜ · SUNTURN, an atmospheric 2.5D game for adults about time, loss and letting
go, set in Saatli, an Aegean hill town in October–November 2004. Gap plan row Q10, rank 4; it absorbs `audio-direction`,
`audio-triage`, `sounded-frames`, `audio-assets-format` and `theme-chime`. Four steps in order; each ends in something
the owner hears. Say how big each step is before you start it.

## Why
The game has no sound of its own. The 239 files on disk were made for the retired storybook world journey: every
footstep is "a child in small leather boots", the music is "cosy, playful, never melancholy". The engine can play almost
none of it (`Content/Sunturn/Data/audio.json` lists 45 ids, many pointing at files that do not exist). **Nobody has
listened to a single sound, the owner included**, and he has judged the new direction with one sense. There is no theme;
the action layer's iron notes need a pitch set (ACTION §7.8 says "pentatonic", the East-Asian cliché in a Western ear,
not how the Aegean sings).

## Read first
1. `docs/QUALITY_BAR.md` §6 (S-1…S-11), §0b, §0c.
2. `docs/quality/audio.md` — all (bar, audit, packages P1, P2, P4, P14, P16, §4 refuse, §5 retired-timbre list).
3. `docs/design/DIRECTION_V2.md` §2, §2b (sound leads every shiver), §4.7; `docs/design/ACTION.md` §6.1–6.5 (rumble
   written with sound; "the tower chime is heard only in F"), §7.8 (the iron phrase), §7.9; `docs/design/NOTEBOOK.md`
   (voice direction); `docs/design/saatli/research_the-real-town.md` §0–§2 (the real day, Ramadan from 15 Oct, the 31 Oct
   clock change, Bayram on the kırkı).
4. `docs/AUDIO.md`, `pipeline/audio/` (`sounds.json`, `qa.py`, `analysis.py`, `synth/instruments.py` — the modal
   synthesiser is the project's best audio asset), the audio reports `docs/handoff/reports/audio__*.md`,
   `Sunturn/SourceAssets/audio/`, `Content/Sunturn/Data/audio.json`.
5. `previews/kf1/KF1_A.jpg`, `KF1_B.jpg` (what 05:17 sounds like must match what it looks like).
6. `docs/quality/JUDGE_KIT.md` — use its audio plug-in and `listen.html` when they land; until then `qa.py`.

## Where you write (and nowhere else)
`docs/AUDIO_DIRECTION.md`, `docs/AUDIO_YON_TR.md` (one page for the owner), `docs/audio/TRIAGE.md`, `docs/audio/THEME.md`,
`pipeline/audio/build_catalogue.py` (new), `pipeline/audio/sketch.py` (new), `pipeline/audio/theme/**`, new instrument
tables as a **new** file `pipeline/audio/synth/bells.py` (do not edit `instruments.py`; import from it),
`Sunturn/SourceAssets/audio/_archive_storybook/**` (moves only — nothing is deleted from history),
`Sunturn/SourceAssets/audio/audio_manifest.json` (retired list and tags), `Content/Sunturn/Data/audio.json` (generated),
`previews/audio/**`, `previews/kf1/KF1_A_sound.mp4`, `KF1_B_sound.mp4`. A one-paragraph ACTION amendment request
(pentatonic → the signed pitch set) goes in THEME.md for the director; do not edit ACTION.md.

## Deliver (in this order)
1. **Direction** — AUDIO_DIRECTION.md (binding once the director signs; replaces AUDIO.md §5–§6, which becomes a pointer):
   the tone in sound (a hushed world; *the fire speaks*), what is diegetic, the four faces of the day and the seams as
   sound, the three layers of an action, the retired-timbre list, the respect rules (ezan only as a licensed or consented
   real recording, mourning customs, Ramadan, Bayram), loudness targets, the listening protocol, naming
   `<cat>_<place>_<thing>_<variant>`, tags (`diegetic`, `notebook`, `theme`, `face:`, `weather:`, `calendar:`,
   `heard_by`, `verdict`, `source`, `licence`), and a "sound of the frame" paragraph for KF1 A and B, the cover frame and the
   first dusk. AUDIO_YON_TR.md: one page, plain Turkish.
2. **Triage and one true catalogue** — every id → retire / provisional / keep with the reason (prompt words, place,
   timbre); retired files moved to `_archive_storybook/`; `build_catalogue.py` generates `audio.json` (gain, loop,
   positional, radius, pitch variance, bus, tags); no dangling id in `Content/Sunturn/Data/**` (add the check to the data
   validator as a request if it needs core changes); new sources 48 kHz / 24-bit, point sounds mono, long bells OGG.
3. **The owner hears KF1** — `sketch.py` (a JSON timeline → stereo mix → MP4 with a still or a slow push); a 60-second
   sketch each for KF1 B and A at 05:17: the town's hush, the lantern's flame close, the bakery behind steamed glass, a dog
   far off, the neighbour's shutter, wind in the plane tree and on the wires, Lale's steps stopping, **no music**, ending in
   silence before the first bus is heard far below; mixed to −24 LUFS ±2, ≤ −1 dBTP. Provisional sounds only from the
   "provisional" triage set and the synthesiser; nothing from the retired list.
4. **The theme** — the tower's chime composed as notation (MusicXML + MIDI): four quarter phrases of 4–5 strokes building
   to the hour, on 5–6 bells, never Westminster's or any famous chime's intervals; pitch material from the Uşşak /
   Hüseyni family with the koma-flat second where the bell partials allow (cents recorded); the **iron phrase** derived from
   the same intervals in a walking order; bells rendered with new partial tables (hum, prime, tierce, quint, nominal), dry
   and in the tower's space: whole, by quarters, and the F version in which the player's iron phrase is heard inside it;
   spectrograms and a score image in `previews/audio/theme/`; a one-page request for a native Turkish musician's reading
   ("not pastiche, not exotic, true to the Aegean") for the owner to approve (it may cost money).

## Conditions
Python venv (numpy, scipy, soundfile); ffmpeg for MP4s; light CPU, `nice -n 10`; leave nothing running. No new
generation with ElevenLabs (the key header is broken and the music licence is under review by `m0-ship-proof`); generated
music never carries the theme. You cannot listen: say so, measure everything, and route every verdict to the owner's
`listen.html` page or a named listener. No state-changing git; no names into outside services.

## Done means
- AUDIO_DIRECTION.md quotes or references QUALITY_BAR §6 statement by statement; a grep for "cosy", "playful", "magical",
  "cute" returns nothing; signed by the director.
- `qa.py` cross-check green; zero dangling audio ids; zero retired words in active prompts; tuned folder < 25 MB.
- `KF1_A_sound.mp4` and `KF1_B_sound.mp4` exist at the loudness target; the owner's verdict line is recorded in the
  manifest (`heard_by`) — the director collects it.
- The phrase verifier finds the iron phrase inside the F chime (≥ 6 consecutive intervals); bells within ±3 cents of the
  score; the musician's request is ready.

## Final answer (plain text, complete — it is saved as your report)
The direction in ten lines; the triage counts (retired / provisional / kept); the two sketches' timelines and measured
loudness; the theme's intervals and how the iron phrase derives from them; what the owner must hear and answer; what you
could not check (everything you did not hear).
