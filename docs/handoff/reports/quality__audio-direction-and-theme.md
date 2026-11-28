# Package audio-direction-and-theme: closing report (2026-11-28, night)

**Özet (Türkçe)**
1. Ses yönü, kule çanı teması, demir ezgisi, iki KF1 ses taslağı ve sahibin dinleme sayfası var. Hiçbir sesi bir insan dinlemedi; hepsi ölçüldü, hiçbiri "iyi" ilan edilmedi.
2. İncelemenin 13 bulgusu ele alındı: 7'si tam düzeltildi, 4'ü kısmen düzeltildi. 1'i veri sahiplerini bekliyor (sahipsiz kimlikler, R6). 1'i kanıtla reddedildi: doğrulayıcı OGG'den zaten çalışıyor. Bir bulgunun bir parçası da reddedildi: `tun_clock_tock` yalnız finale ait değil; oyunda ret sesi olarak çalıyor.
3. Kule F'de artık **yedi** vuruyor (SAATLI). Akşamın demiri saatin bütün ezgisini finalden önce hiçbir zaman çalmıyor: vuruş sayacı akşam boyunca sürüyor ve 16. vuruştan sonra yalnız A B tekrar ediyor. Kod bunu 17 225 farklı nefes bölünmesinde denetliyor.
4. KF1 taslaklarında küçük sesler artık bas uğultusunun altında kalmıyor: adımlar, kepenk, köpekler ve fırının her biri 300–6000 Hz bandında yerel zeminin en az 6 dB üstünde. Dinleme sayfasındaki tüm klipler −24 LUFS'ye eşitlendi.
5. Paket "bitti" sayılmaz: `build_catalogue --check` 1 ile çıkıyor. 27 sahipsiz ses kimliği var, cam çanlar dahil 10 "held" ses hâlâ etkin katalogda ve 4 etkin istemde emekliye ayrılmış kelime geçiyor. Bunlar için veri yeniden bağlanmalı (R6) ve yönetmen imzası ya da yeni istem gerekiyor (R7). Ayrıca sahibin dinlemesi ve müzisyenin okuması bekleniyor.

## 1. What exists and where
- **Direction:** `docs/AUDIO_DIRECTION.md` (a draft awaiting the director's signature) and the owner's page `docs/AUDIO_YON_TR.md`.
- **Triage and catalogue:**
  - `docs/audio/TRIAGE.md` (§4 checks, §5 re-point table, §6 requests R1–R7, §7 full table)
  - `pipeline/audio/build_catalogue.py` (build, `--check`, `--qa`, `--triage-table`, `--repoint-plan`, and the new `--retire ID… --reason`)
  - `Sunturn/SourceAssets/audio/audio_manifest.json` and the generated `Sunturn/Content/Sunturn/Data/audio.json` (65 ids)
  - The archive `Sunturn/SourceAssets/audio/_archive_storybook/` (153 retired ids, 174 files, moved and not deleted)
- **KF1 sound:**
  - Tool: `pipeline/audio/sketch.py`, which now has a `low_shelf` event option, an `--audio-only` trial mode, a per-event prominence check and a low-frequency share
  - Timelines: `previews/audio/kf1/kf1_{a,b}.json`
  - Reports and loudness strips: `previews/audio/kf1/KF1_{A,B}_sound.json` and `_loudness.png`
  - Films: `previews/kf1/KF1_{A,B}_sound.mp4`
- **Theme:**
  - The document: `docs/audio/THEME.md`
  - The bells: `pipeline/audio/synth/bells.py`
  - Code: `pipeline/audio/theme/chime.py` (the score, the checks, the renders and the new `iron_link_note`/`iron_evening` rule), `phrase_verify.py` and the new `listen_clips.py`
  - Score files: `chime.musicxml`/`.mid` (now 7 hour strokes), `iron_phrase.musicxml` and `theme.json`
  - Renders in `out/`, including the new `iron_phrase_steady_x2.wav`
  - Pictures in `previews/audio/theme/`. I opened `score.png` and the F spectrogram again tonight.
- **Listening page:** `previews/audio/listen/index.html`, plus `kalibrasyon.wav` and the new `clips/` folder (11 loudness-matched OGGs with `clips.json`).

## 2. Done-means items: state and how each was checked
- **Direction written:**
  - **Holds as a draft.** The director's signature is missing.
  - `AUDIO_DIRECTION.md` §3 now names ≥3 events for every calendar state. The bakery starts at 04:00 to match SAATLI. The tag vocabulary has `calendar:f_only`.
  - The quality bar's grep for "cosy", "playful", "magical" and "cute" finds no hits in the direction or on the owner page. The doc names other retired timbres only in its own "what is retired" list.
- **One true catalogue:**
  - **Not met.** I ran `build_catalogue.py --check` and it **exits 1**:
    - 27 dangling ids
    - 10 held entries listed as PROBLEMs
    - 4 active prompts with retired words
  - What holds:
    - Every file exists; no file is unlisted; no retired file sits outside the archive.
    - `audio.json` equals the build of the manifest.
    - tuned/ is 11.3 MB.
    - `--qa` on the 65 active files: 60 PASS / 5 WARN (the same accepted ones) / 0 FAIL, and the manifest is consistent.
    - `st_validate_data --all`: 0 errors and 12 warnings.
    - Core tests, run from `native/` with the existing gcc20 binary on the new data: **296 tests, 0 failed**.
- **KF1 heard-ready, −24 ±2, ≤ −1 dBTP, no music, silence before the bus:**
  - **Holds by measurement.** MP4 audio: B −24.2 LUFS / −1.5 dBTP / LRA 14.2; A −24.3 / −2.4 / 15.3.
  - The short-term loudness falls to about −40 LUFS between 49 and 56 s, then the bus rises. I opened both strips.
  - All 18 named events in each sketch are ≥6 dB above their local bed (minimum B 6.2, A 6.9). At random times the same statistic gives a median of 1.6 dB (B) and 3.8 dB (A).
- **Theme as notation, pitch set, no famous chime, iron phrase, renders, M2:**
  - **Holds by measurement, except the musician's reading (S-2 is not met until it exists).**
  - `chime.py --notation` gives `pass: true`:
    - no Westminster triple
    - stepwise run 2; iron rising run 2; largest leap 23 k
    - M2 by construction 7
    - 512 links of one evening contain the hour chime 0 times; 17 225 ways of splitting an evening into breaths contain it 0 times; the refused restart-per-breath rule contains it 1 896 times (proof that the check catches the fault)
  - `phrase_verify.py`, re-run from the shipped OGGs:
    - bells ≤0.65 c
    - dry hour 23/23 strokes, ≤0.52 c
    - tower 21/23
    - F 23/23 (two strokes off by 22 c and 11 c, as before)
    - iron 16/16, interval error ≤0.16 c
    - **M2 = 7**
  - The steady double iron clip: 32/32 strokes, interval error 0.08 c.
- **Owner page:**
  - **Holds.** Every `src` resolves (checked with a script).
  - Every clip measures −24 ±0.3 LUFS with true peak ≤ −3.8 dBTP (`clips/clips.json`, measured after encoding).
  - Nothing on the page has been heard.

## 3. Findings, one line each
1. **Dangling ids (breaks): verified, not fixable here.** The fix needs data and test files I may not write. The report now says "check exits 1". R6 in TRIAGE §6 now includes `test_catalog.cpp:29`.
2. **Held and retired words in the active set (breaks): verified and partly fixed.**
   - `--check` now counts every held entry and every retired-word hit as a PROBLEM.
   - The self-granted `PROMPT_WORD_EXCEPTIONS` is deleted. What replaces it is an empty `DIRECTOR_SIGNED_EXCEPTIONS`, which only the director's sign-off can fill (R7).
   - The ten held ids leave after R6 via `--retire`.
3. **The wrapping phrase plays A B C D (wrong): reproduced and fixed.**
   - The link count now runs across the evening's breaths, and after link 16 only A B repeats (`chime.iron_link_note`).
   - Checked over 512 links and 17 225 breath splits. Restarting the count each breath was also refused, because it fails 1 896 times.
   - The new rule is in THEME §4, the ACTION amendment §7, AUDIO_DIRECTION S-2 and AUDIO_YON_TR.
4. **F strikes six; SAATLI says seven (wrong): verified and fixed.**
   - `HOUR_STROKES = 7`, and the MusicXML writes an odd hour correctly (7 yegâh notes).
   - Everything was re-rendered and re-verified (23 strokes). I opened the F spectrogram: 7 strokes.
5. **Bells 7–8 LU louder on the page (wrong): reproduced and fixed.**
   - Source levels were −16.2 / −16.9 / −17.1 / −15.7 LUFS.
   - `listen_clips.py` makes copies at −24 ±2 with true peak ≤ −1, measured after encoding, and refuses to finish otherwise. The page points at the copies; the renders are unchanged.
6. **KF1 B buried under a rumble (weak): reproduced and fixed.**
   - Before the fix: 78.9% of the energy below 150 Hz, and most events 1–4 dB above the bed.
   - Changes: low shelves and high-passes on the hush, the bakery and the steps; the events lifted; the peel made audible through the glass.
   - After the fix: 50.1% below 150 Hz, and every event ≥6 dB.
   - `sketch.py` writes the per-event check into `KF1_B_sound.json`. A got the same check and the same fix.
7. **Two calendar states with fewer than 3 events (weak): verified and fixed.**
   - The yedisi adds the mevlit / Yasin and the condolence exchange.
   - The kırkı adds the helva at 13:00 and the kırk mevlidi through a wall (STORY_V3).
8. **Not shown to be hummable (weak): accepted and handled.**
   - THEME §4b sets up the test and its fallback (A as a returning head motif).
   - The page's §5 plays the phrase twice at ♩ = 100 and asks him to sing it back.
   - Not run: it waits for the owner.
9. **Quarter chimes unresearched (weak): accepted and partly done.**
   - THEME §9 has a research note from one source, the TDV İslâm Ansiklopedisi article "Saat kulesi": hours, sometimes half hours, a repeated hour, no quarter melodies. So a melodic quarter chime is probably atypical.
   - It names Acun's two books for the full answer and two fallbacks: Sabri's own chime, or hours only with the theme moved to the iron.
   - The research must happen before §8 is sent.
10. **Verifier not re-runnable (polish): rejected.** `phrase_verify._audio()` already falls back to the OGG beside a missing WAV. I re-ran it tonight from the shipped state with no WAVs present: 23/23/21, M2 = 7.
11. **Leading questions and "sopayla" (polish): fixed.**
    - The question is now "Adımlar duyuluyor mu? Kim yürüyor?".
    - The sentence explaining the iron is removed, and the section is titled neutrally.
    - "sırığıyla" replaces "sopayla" in AUDIO_YON_TR. "sopa" appears nowhere else in my files.
12. **Mixer at 03:00 against SAATLI's 04:00 (polish): fixed** in both rows.
13. **Tags and words (polish): partly fixed, partly rejected.**
    - Fixed: "sweet" and "friendly" are added to `RETIRED_WORDS`. The cat, used by no data, is retired with `--retire`. `calendar:f_only` is added to the vocabulary in §9.
    - Rejected: tagging `tun_clock_tock` as F-only. It is the refusal tock that `game.json` plays (`refusal`) under ACTION §6.1. The F-only escapement is `tun_clock_tick` / `_tick_loop`, and both already carry `calendar:f_only`.

## 4. Unverified
- **Nothing was heard:** not the sketches, the bells, the iron or any catalogue sound. The fixes to KF1 make the events stand out by measurement only; whether they now sound too close or too loud is for a listener.
- **The synthesised sounds** (dog, bus, bakery, wind, wires, crêpe steps) are still the most likely to sound fake. The steps are now the loudest moment of each sketch (short-term about −20.5 LUFS at 14 s).
- **Measured, not checked by ear:**
  - The prominence check ran on the WAV mix, not on the AAC; the MP4 loudness was measured.
  - The low-frequency share has no target in the bar; 50% (B) and 41% (A) are measured, not judged.
- **Quarter-chime realism:** from one encyclopaedia article only; Acun's books are not read.
- **Musician and owner:** the musician's reading has not been sent, and the owner's memorability test has not been run.
- **The tracker** is still my own.
- **The new rules** (the evening count, and A B repeating) live in my code and documents only. Package `fire-iron-bells` must implement them, and ACTION A7.8 is amended only once the director accepts THEME §7.
- **Core tests:** run with the existing gcc20 binary built at 23:48, not rebuilt (the feel close-out is building). They ran against the data with the cat removed: 296/0.
- **R1–R7** are all open.
- **Git:** I ran no state-changing git command.

## 5. Next phase
The brief has no numbered phases. What remains to reach "done":
1. The data owners do R6 and the core test change. Then run `--check` until it exits 0, and `--retire` the ten held ids.
2. The director signs off or re-prompts R7, signs AUDIO_DIRECTION.md and accepts the THEME §7 amendment.
3. Package `ezan-calendar-respect` reads Acun on quarter chimes and the director picks the chime or a fallback; then the musician request (THEME §8) is sent.
4. The owner hears the listening page, including the hum-back test.
5. Package `fire-iron-bells` implements `iron_link_note` with the evening count.

## 6. PC-round brief files to send
None. This package needs nothing from the owner's PC.

To the owner (not a PC round), send `previews/audio/listen/index.html`. It opens offline from the repo. What must come back is the JSON text the page produces:
- his words per section
- kalsın / düzelt / at for each section
- the device
- the hum-back answer

The director writes them into the manifest as heard_by / verdict.

If the archive should stay out of the engine import, that is request R3 (`scan.py`).
