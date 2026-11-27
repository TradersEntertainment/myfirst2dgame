# Ses yönetimi — ses, müzik, seslendirme, miks: kalite çıtası, denetim, iş paketleri

*Audio direction — sound, music, voice, mix: the bar, the audit, the work packages.*
Written 2026-11-27 (night) by the audio director brought in for the AAA quality-bar round. Scope: everything
heard and everything felt in the hands that is written together with sound. Binding sources above this
document: `docs/design/DIRECTION_V2.md`, `DIRECTOR_NOTES.md`, `PREMISE_V3.md`, `ACTION.md` (signed, its §6 and
§7 are the best audio writing in the project), `docs/TECH_SPEC.md`.

## Sahip için özet (Türkçe)

- **Oyunun sesi henüz yok; olan ses eski "masal kitabı" oyununun sesi.** 239 dosyanın neredeyse hepsi dünya
  turu ve "sevimli" görünüm için yapıldı. Üretim komutlarının 110'undan 30'u açıkça çocuksu: Lale'nin bütün
  ayak sesleri *"küçük deri botlu bir çocuk yürüyor"* diye üretildi; horlama "komik"; müzikler "cosy",
  "playful", "picture book", "never melancholy". Bunlar emekliye ayrılır. **Sağ kalan asıl hazine kod:**
  ölçüm aracı (`qa.py`), sentezleyici (çan, saat mekanizması, ayarlı metal) ve çekirdeğin ses yönetmeni.
- **Kimse hiçbir sesi dinlemedi** — siz dahil. İlk iş: size 60 saniyelik *sesli* bir KF1 (dedenin feneri,
  05:17) dinletmek; yönü resimle değil kulakla da yargılayın.
- **Oyunun bir müzik teması yok.** Teklif: tema, durmuş kule saatinin **çan ezgisi**dir. Oyuncu akşamları
  sopayla demire vurdukça bu ezginin parçalarını, aralıklarını bilmeden çalar; ezgiyi bütün hâlinde yalnızca
  finalde, Lale saati kurduğunda duyar. Makam Ege'nin kendi sesinden (Uşşak/Hüseyni ailesi), klişeden uzak
  (ne "oryantal" darbuka, ne Hicaz kısayolu, ne Westminster çanı).
- **Kasabanın günü bir saat gibi duyulmalı:** fırın, ilk otobüs, sabah ezanı (uzaktan, saygıyla, gerçek bir
  kayıtla — asla yapay zekâyla üretilmiş değil), çay bardakları, zeytin silkelemesi, akşam ezanı, köpekler,
  Ramazan davulcusu, 31 Ekim'de saatlerin geri alınması, kırkıncı gün = bayram sabahı. Kırk gün için dört-beş
  ses durumu yeterli.
- **Dedenin ve Lale'nin sesleri** için oyuncu seçimi: üretici (ElevenLabs) ile üç aday + bir gerçek insan
  seçeneği; karar sizin (zevk ve para). ElevenLabs anahtarı hâlâ yanlış başlıkta kayıtlı (`xi-api-key`
  olmalı) — bu yalnızca sizin düzeltebileceğiniz tek engel.
- **Ajanlar duyamaz; bu yüzden ölçen araçlar** (motorun kendi çıkışını kaydetmesi, 30 dakikalık ses yüksekliği
  raporu, ezgi doğrulayıcı, tekrar dedektörü, sizin için kör A/B dinleme sayfası) ilk paketler arasında.
- Aşağıda 16 iş paketi sıralı; her biri bu gece başlayabilir ya da neyi beklediği yazılı. Reddettiklerimiz
  de listede.

---

## 1. The bar (testable statements)

"AAA" here means the sound of the best small-team atmospheric games (one person or a handful of people did
the whole soundscape of several of them), not their budget. Each statement can be checked by a script, a
measured capture, a blind listener or the owner's ears, and each one's absence is what makes a player say
"this is not finished". Numbers marked [P] are my proposals, to be confirmed on the owner's speakers.

### 1.1 Tone
- A1. **No storybook timbre ships.** No kalimba, music box, celesta sparkle, glass "magic" shimmer, pizzicato
  "tiptoe", cartoon snore, cheerful children's bed, or rising "you did it" arpeggio anywhere in the game.
  Check: the retired-timbre list (§5) grepped against the catalogue and the prompts; zero hits.
- A2. **No celebratory or scoring sound** (DIRECTION_V2 §4.7, ACTION §11.12): no fanfare, no victory sting, no
  combo counter tick, no pickup jingle. Check: every `AudioCmd` id in the core's event table maps to a
  sound tagged `diegetic` or `notebook`, never `reward`.
- A3. **Sound leads every shiver** (DIRECTION_V2 §2b.3): in each authored shiver the capture shows, in this
  order, a fall of ≥ 10 LU in short-term loudness lasting ≥ 2 s, then exactly one new sound source. Check: the
  engine capture of the shiver beat (P13) and its loudness curve.
- A4. **No horror language.** The karaltı never growls, roars, screams, gets a dissonant string stab or a
  jump-scare impact. Check: catalogue tags, and the owner's description test of ACTION's phase D extended to
  sound ("what did it sound like?" — none of *canavar, korkunç, hırlama*).

### 1.2 The score
- M1. **One theme carries the game:** the tower's chime phrase. It exists as notation (MusicXML + MIDI) before
  any recording; every cue that quotes it does so from that file. Check: the phrase verifier (P3) finds its
  interval sequence in every cue tagged `theme`.
- M2. **The player plays the theme without knowing it.** The iron phrase of the evening (ACTION §7.8) is built
  from the chime's intervals; the F chime contains a recognisable quotation of the phrase the player's links
  play. Check: pitch-track the link notes of a replay and the F chime; the verifier reports a match of ≥ 6
  consecutive intervals.
- M3. **The chime is never heard whole before F**, not in the menu, not in a trailer cut inside the game, not
  in fragments of the tower bell (ACTION §6.4). Check: the bell sample ids are referenced only by F's data.
- M4. **Music is rationed.** Over a 30-minute capture of ordinary play, music sounds in ≤ 40 % of the time [P];
  every cue enters and leaves on a reason the data names (place, face of the day, threshold), never on a timer
  alone. Check: the core's music-state log against the capture.
- M5. **The score is true to the place without cliché:** makam-derived pitch material of the Aegean (Uşşak /
  Hüseyni family) and the town's own instruments, read by a native Turkish musician who signs a one-page note
  "not pastiche, not exotic". No Hicaz used as an "East" signal, no darbuka groove, no belly-dance or bazaar
  colour, no ney as instant mysticism.
- M6. **The music adapts by layers, not by restarts:** morning and evening, stillness and *tek nefes* change
  stems and density on musical boundaries; a change never cuts a phrase mid-note (fade ≥ 1 bar or ≥ 2 s).

### 1.3 The town as a clock (ambience)
- T1. **A blind listener can tell the hour.** From 20-second captures of the same street, listeners name the
  face of the day (morning, noon, evening, midnight, dawn, dusk) in ≥ 5 of 6 cases (5 listeners or the owner).
- T2. **The day is made of real events at their real hours** (research_the-real-town §2): bakery ~03:00–06:00,
  first bus ~05:30, sabah ezanı ~05:40, bread and first tea 06:00–07:30, school, the women's hour, öğle,
  ikindi at the tea house, akşam ezanı at 18:47, yatsı ~20:10, the tea house's TV and cards, dogs after 23:00.
  Each is a scheduled emitter with a position, not baked into a bed.
- T3. **Nothing repeats audibly.** No bed shorter than 120 s [P]; one-shot scatter from ≥ 6 variants with
  no repeat within 4 plays; the repetition detector (P3) finds no autocorrelation peak above 0.6 at lags
  under 90 s in a 10-minute capture of one place.
- T4. **Forty days are heard:** at least four calendar states of the town (the morning after the funeral; the
  seventh day; Ramadan nights with the drummer before sahur; the night of 31 October when every clock is set
  back; the kırkı = Bayram morning) differ in ≥ 3 named sound events each.
- T5. **Weather is a sound first:** rain on tile, gutters, drips; the hiss of drops on a hot lantern glass;
  poyraz and lodos distinct; dew-quiet dawn. Every weather state has its own bed set and changes the
  behaviour of the flames' sound.
- T6. **The call to prayer is handled with respect:** only a real recording, licensed or recorded with the
  müezzin's consent, never generated, never processed into an effect, never used as a sting or under action;
  heard at its true hours from the mosque's position, distant; no gameplay event is placed on it.
- T7. **Saatli has no pulse while the tower is stopped** (ACTION §6.4): no clock tick, no metronomic loop in
  any bed or cue before F. Check: a beat tracker finds no stable tempo in beds; the clock-tick ids appear only
  in F's data and in other people's private clocks (a shop, a kitchen).

### 1.4 Her, him, the fire, the iron
- F1. **Lale's steps are the quietest in the game** (LALE.md 2.6): crêpe soles on every surface the town has
  (dry and wet cobble, lime-washed steps, workshop boards, earth terrace, gravel, iron bar, roof tile, awning
  canvas), ≥ 8 round-robin variants each, heel-toe of an adult woman of 31 at her real stride timing, levels
  6–10 dB under Lokum's bell.
- F2. **Every moving thing she carries has a sound, and only when it moves:** the coins in the coat's hem on
  landings, the astrolabe's tick on her thigh when the music is quiet, the pole's ferrule *tak* every second
  step, the brass sleeves as it is joined at dusk, the hood's hinge (*Kapa*), the bag's strap, the matchbox, the
  failing plastic lighter, the sunflower seed.
- F3. **Her body sound is breath and effort, never a shout or a grunt.** Breath falls silent from link 2 and
  returns as one of three exhales (ACTION §7.9).
- F4. **Fire has a voice per state:** striking, catching, the steady flame, guttering, the bloom of a flame that
  *gives* its hour, the *take*, the dry *tock* of a fixed flame, the refusal, the snuff, putting out by breath.
  Each is a distinct shape a blind listener can sort into "gives / takes / refuses" in ≥ 4 of 5 trials.
- F5. **Iron is in tune.** Every struck fixture plays the next note of the street's phrase within ±5 cents of
  its written pitch (synthesised, P9); the material decides the timbre (cast-iron bracket, brass cap,
  fountain spout, knocker), the phrase decides the note.
- F6. **Lokum sounds like a tortoise:** claws on stone, plastron scrape, the hiss of withdrawal, slow chewing;
  his bell tells his position off-screen and is never cute.
- F7. **The karaltı has a voice without words,** built from its own person's sounds out of their hour (the
  baker's karaltı carries the oven door at the wrong time), breath without lungs, cloth without weight; its
  approach is audible ≥ 2 s before it is on screen.

### 1.5 Voice
- V1. **The notebook's two voices are cast, directed and signed off by the owner** against three candidates
  each, in Turkish; every line of `NOTEBOOK.md` exists as a file at −23 LUFS integrated ±1 [P], −1 dBTP,
  room-matched, with no music under it (NOTEBOOK "Notes for the recording").
- V2. **A native Aegean speaker has listened to every Turkish line** and passed stress, vowel length and the
  "nearly right" foreign names.
- V3. **Subtitles and captions:** on by default; ≥ 46 px at 1080p [S: Hamilton], 4.5:1 contrast on an optional
  background box, speaker named on change (XAG 104); murmurs stay unsubtitled by design, but a caption option
  names gameplay-relevant sounds ("[arkada bir karaltı]", "[Lokum'un zili, solda]").
- V4. **Townspeople murmur in real Turkish,** at walla intelligibility, regionally right; never gibberish
  syllables, never the "Simlish" kind of invented language.

### 1.6 Mix, space, hands
- X1. **Loudness:** a 30-minute capture of ordinary play measures −24 LUFS integrated ±2, true peak ≤ −1 dBTP
  (the console/home reference of [S: ASWG / IESD]); loudness range ≥ 12 LU in the default mode, ≤ 8 LU in a
  "küçük hoparlör / gece" mode [P].
- X2. **The voice is always understood:** while the notebook speaks, every other bus sits ≥ 10 LU below it
  (short-term), and the voice bus is never ducked (already the core's rule).
- X3. **The bigger the moment, the quieter the bed** (ACTION §6.4): the capture shows ambience ducking by link
  count and the street's answer as the loudest event of a breath.
- X4. **Silence is authored:** every hush volume measures ≥ 6 LU quieter than the street outside it within 1 s
  of entering; the game holds at least one moment per chapter of < −45 LUFS short-term for ≥ 3 s.
- X5. **Space reads side-on:** horizontal position maps to pan (on-screen ±0.7, off-screen to ±1.0), depth to
  level, low-pass and reverb send; a sound behind the far layer is darker, not just quieter; the mix folds to
  mono without losing any gameplay cue.
- X6. **Rumble is written with sound:** every row of ACTION §6.1 has its paired sound and its keyboard
  substitute (§6.5), fired on the same core step; a capture aligned to the rumble log shows ≤ 1 frame offset.
- X7. **Options, Turkish first:** master, music, ambience, effects, voice, rumble; dynamic range mode; mono;
  subtitle size and box; captions; "hush on focus loss".

### 1.7 Pipeline and judgement
- J1. **Every shipped sound has been heard by a human** (the owner, or a listener the owner names) and has a
  verdict line in the catalogue (`heard_by`, `verdict`, date). Measured-only is not finished.
- J2. **The engine can record what it plays** in an unattended run, and the Linux side measures that capture
  (P13). No mix decision is made from file levels alone.
- J3. **Names and data:** one catalogue (`Content/Sunturn/Data/audio.json`) generated from one manifest; ids
  `<cat>_<place>_<thing>_<variant>`; every id referenced by data exists, every file is referenced.

---

## 2. Audit — what exists tonight (2026-11-27), item by item

States: **missing** · **weak** · **under-scoped** (in progress but the brief is too small) · **fine**.

| # | Item | State | Evidence | Verdict |
|---|---|---|---|---|
| 1 | The 11 music pieces | weak → retire | `pipeline/audio/sounds.json` prompts: pro theme "like a child humming… never dark"; prg "cosy waltz… never melancholy"; fin "joyful… a warm hug"; arrival "a new page of a picture book"; postcard "cheerful sting". Six of eleven are chapters of the retired world journey. Measured LRA: menu 2.0 LU, prg 3.9, arrival 4.2 — flat; `previews/audio/music.jpg` shows wall-to-wall density in kap/jpn/kzy/nil/prg after short intros. No shared theme (report `audio__audio_elevenlabs.md` item 6: separate generations cannot share a melody) | Nothing survives as score. `mus_pro_theme` may serve as a temp reference for "one plucked instrument, much air" only. |
| 2 | 23 ambience beds | weak | All 27.0–27.4 s long (repetition audible within a minute). 19 belong to journey places. `amb_fin_town_morning`, `amb_fin_festival_square` prompted "cheerful… children". | Provisional for P only: `amb_pro_town_hush`, `amb_pro_crickets`, `amb_pro_workshop_room` (neutral prompts), until a human listens. Rest archived. |
| 3 | 11 positional loops | weak | 8.7–12 s each; two clock ticks (`loop_cmn_clock_tick`, `tun_clock_tick_loop`) contradict T7 for Saatli before F | Provisional: fountain, lantern flame, small fire, stream, pouring water. Generated clock tick retired. |
| 4 | 65 SFX ids / 89 files | weak | 30 of 110 prompts carry storybook words: every footstep and `sfx_cmn_hop`/`land` = "a child… small leather boots"; `sfx_cmn_snore` "comically… funny"; tortoise steps "tiny". | Retire all footsteps, hop, land, snore, monkey chatter. Provisional pending a listen: match strike, candle catch, taper, snuff, door wood, key turn, gate latch, page turn, pencil, cat meow/purr, pigeon flurry, cart roll, rope. |
| 5 | 98 synthesised tuned / 7 UI | under-scoped | `pipeline/audio/synth/instruments.py`: modal synthesis (`modal_stereo`, `tower_bell`, `_escapement`, `lokum_tinkle`), all 65 named notes within ±1.4 cents (AUDIO.md §3). But 45 notes are toy timbres (kalimba ×15, music box ×15, glass chime ×15); tuned folder 64.9 MB stereo WAV. | **The synth engine is the project's best audio asset** (exact pitch for iron and bells). Retire kalimba, music box, glass chime, aurora pad, incense chimes; re-tune town bells to the theme; keep escapement for F and private clocks; Lokum bell provisional. UI set re-judged against "no celebratory sound" (`ui_checkpoint`, `ui_title_whisper` suspect). |
| 6 | The catalogue the core reads | missing | `Sunturn/Content/Sunturn/Data/audio.json` has 45 entries: 19 `tmp_*` and 3 `amb_hour_*` files that do not exist anywhere, 3 `vo_sbx_*` that do not exist; the 239 imported sounds are not in it (HANDOFF §3 "convert the manifest" never done). | The game can play almost none of its sounds. |
| 7 | Core audio director `st_audio` | fine (foundation) | `Core/st_audio.h/.cpp`: music states with silence gaps, ambience gain = base × hour bindings × zone, notebook duck with an unducked Voice bus, pool voices (7000 + pool id). `st_platform.h`: buses Music/Ambience/Sfx/Ui/Voice, subtitles flag. | Right architecture. Missing: stems and musical-boundary transitions, hush volumes and breath ducking (ACTION, M3b), concurrency/priority, a mix snapshot per face of day. |
| 8 | Shell audio `SunturnAudio.cpp` | missing (beyond the probe) | 122 lines: non-spatial looping beds with `FadeIn`/`AdjustVolume`, and `PlaySound2D`. No positional one-shots, no attenuation, no submix or bus volumes, no music component, no limiter, no options. | Never heard: HANDOFF §3 "never exercised on the PC: anything with sound". |
| 9 | The theme | missing | ACTION §6.4 states the idea (the tower's chime heard only in F, the player's lines quoted inside it) — excellent; ACTION §7.8 says "pentatonic set native to Saatli", which is not how the Aegean sings and is the East-Asian cliché in a Western ear. No composer, no notation, no bell tuning. | Under-scoped design, no work started. |
| 10 | Adaptive score plan | missing | Nothing for morning/evening, stillness, *tek nefes*, seams, reunions; `docs/AUDIO.md` §6 is the journey's per-chapter plan. | — |
| 11 | Saatli's day as sound | missing | `docs/design/saatli/research_the-real-town.md` §0–§2 hold the true day, Ramadan from 15 Oct, the 31 Oct clock change, Bayram on the kırkı — superb research, nothing built or planned from it for sound. | — |
| 12 | Call to prayer policy | missing | Mentioned as "the town's clock" in research; no rule on source, use, respect. | — |
| 13 | Hour voices of pools (the mechanic by ear) | under-scoped | `st_audio` has pool voice slots; no data, no design of what an hour sounds like inside a pool, no crossfade at the edge. ACTION §7.9 "the hour voices of everything she lit come in together" presumes them. | The mechanic's readability by ear rests on this. |
| 14 | Lale's foley | missing | LALE.md specifies crêpe soles, coins in the hem, astrolabe tick, ferrule *tak*, glove, lighter (good writing); no sound exists; the old steps are a child's. | — |
| 15 | Lokum | weak | `tun_bell_lokum_1..6` (synth, provisional), `sfx_cmn_step_tortoise` "tiny", `sfx_cmn_shell_hide` ambiguous (AUDIO.md §8). | — |
| 16 | Fire, iron, bells for the action layer | under-scoped | ACTION §6.1 rumble table and §6.4 three layers are designed; `feel_lab.md` builds rumble and hit-stop; no sound list per rumble row, no tuned iron set. | The feel lab will ship to the owner's hands silent or with wrong sounds unless this lands with it. |
| 17 | Karaltı voice | missing | PREMISE_V3 §5, ACTION §11 define behaviour; no sound concept at all. | — |
| 18 | Notebook voice-over | under-scoped | `NOTEBOOK.md` direction and recording notes are fine; no casting, no takes; ElevenLabs secret under header `Authorization` → 401 (HANDOFF §5); English VO undecided. | Blocked by one owner action. |
| 19 | Subtitles and captions | under-scoped | Core has `subtitles`, `voice_language` (st_platform.h:86–91); no style spec, no sound captions. | — |
| 20 | Townspeople murmurs | missing | NOTEBOOK: "the murmurs included"; nothing exists. | — |
| 21 | Mix, loudness, dynamic range | weak | File targets only (music −18, ambience −24 LUFS); no whole-game target, no capture, no limiter. | — |
| 22 | Spatialisation side-on | missing | Beds non-spatial; no rule for pan, depth or listener placement. | — |
| 23 | Haptics written with sound | fine (design) | ACTION §6.1, §6.5, §7 and research_haptics.md: restraint, classes, keyboard substitutes. | Needs its sound half (#16). |
| 24 | Middleware vs engine-native | missing (as a decision) | Implicitly engine-native; never written; no Quartz/MetaSounds facts in `docs/ue_api_facts.json`. | Decide: engine-native, core decides (§3 P12). |
| 25 | Measurement tool `qa.py` | fine | Loudness, true peak, seams, pitch in cents, onsets, spectrogram sheets (AUDIO.md §2). | Keep; extend (P3). |
| 26 | Listening | missing | AUDIO.md §8: "Nobody has listened." No protocol, no owner session. | The single largest risk. |
| 27 | Sound in previews | missing | `previews/kf1/` passes 1–11, `KF1_B.jpg` brief, demo1 captures: all silent. The owner is judging the direction with one sense. | — |
| 28 | Asset formats | weak | 44.1 kHz sources; tuned/ stereo WAV 64.9 MB. | New sources 48 kHz / 24-bit; mono where the sound is a point. |

What is **in hand tonight and not a gap**: ACTION's feedback map and pacing rules; the feel lab's rumble phase
0; the core's audio director and bus model; `qa.py`; the synthesiser; NOTEBOOK's voice direction; the real-town
research; the KF1 frame (which tells the sound exactly what 05:17 is: lime walls, one honey lantern, a lit
bakery, a neighbour at a window, a plane tree, wires, a stopped tower — see `previews/kf1/pass_10_A.jpg`).

---

## 3. Work packages (ordered)

Order logic: first the direction and the instruments that let agents judge; then what the owner can hear
soonest; then the theme, because the action layer's notes depend on it; then the town and the bodies; the mix
last before the PC round. Impact and cost are 1–10 (cost 1 = one agent, one hour).

### P1 · `audio-direction` — Audio direction v2 (impact 9, cost 2, needs: nothing)
**Owner would have said:** "Sesler hâlâ çocuk oyunu gibi; yeni yönün sesi ne?"
- Write `docs/AUDIO_DIRECTION.md` (binding once the director signs) and `docs/AUDIO_YON_TR.md` (one page for
  the owner). Replace AUDIO.md §5–§6 (journey plan) with a pointer; keep §1–§4 and §7 as pipeline doc.
- Contents: the tone in sound (a hushed world; the light speaks → *the fire speaks*); what is diegetic; the
  theme concept (P4); the four faces and the seams as sound; the three layers of an action (ACTION §6.4);
  the retired-timbre list; the respect rules (ezan, mourning customs, Ramadan, Bayram); loudness targets
  (§1.6); the listening protocol (P3); naming `<cat>_<place>_<thing>_<variant>`; tags (`diegetic`, `notebook`,
  `theme`, `face:<x>`, `weather:<x>`, `calendar:<x>`, `heard_by`, `verdict`).
- A "sound of the frame" paragraph for each key frame already designed (KF1 A and B; the cover frame of LALE.md
  §9; the first dusk).
- Done: the bar of §1 is quoted or referenced statement by statement; `grep` of the doc for "cosy", "playful",
  "magical", "cute" returns nothing; the director's signature line at the head.

### P2 · `audio-triage` — Retire the storybook set and make one true catalogue (impact 7, cost 2, needs: P1 draft)
**Owner would have said:** "Eski sesler neden hâlâ oyunda?"
- Move retired files to `Sunturn/SourceAssets/audio/_archive_storybook/` and their entries to a
  `retired` list in the manifest (keep raw downloads; nothing is deleted from history).
- Triage table `docs/audio/TRIAGE.md`: every one of the 215 ids → retire / provisional / keep, with the
  reason (prompt words, place, timbre) — §2 rows 1–5 are the starting verdicts.
- Write `pipeline/audio/build_catalogue.py`: manifest → `Content/Sunturn/Data/audio.json` (gain, loop,
  positional, radius, pitch variance, bus, tags). Remove every `tmp_*`, `amb_hour_*`, `vo_sbx_*` reference or
  make the data point at a real provisional id; validator V-rule: every audio id used by chapter, feel or probe
  data exists.
- Done: `qa.py` cross-check green; the validator finds zero dangling audio ids in `Content/Sunturn/Data/**`;
  a grep of active prompts for the retired words returns zero; the import on the PC still reports 0 errors.

### P3 · `audio-judge-tools` — Instruments to judge sound without ears (impact 9, cost 4, needs: nothing)
**Owner would have said:** "Bunu kim dinledi? Dinlemeden nasıl 'bitti' diyorsunuz?"
- Extend `pipeline/audio/qa.py` into `pipeline/audio/judge/`:
  1. `capture_report.py`: a long WAV (engine capture, P13) + the core's event log → integrated / short-term /
     momentary loudness curves, LRA, true peak, per-bus estimate where stems are captured, a PNG strip with
     the timeline of events (strikes, links, hush volumes, notebook lines) under the loudness curve.
  2. `repeat_detect.py`: autocorrelation of loudness and chroma over 10 min; flags lags < 90 s above 0.6 (T3).
  3. `phrase_verify.py`: pitch-tracks link notes and the chime, compares interval sequences to the theme's
     MusicXML (M1, M2, F5), reports cents error per note.
  4. `voice_detect.py`: formant / vibrato tracks to catch hidden vocals in music and to check walla
     intelligibility (V4).
  5. `tone_probe.py` (experimental, CPU): an open audio-text embedding model scores each file against
     "children's cartoon" vs "naturalistic field recording" vs "horror" prompts; a flag, never a verdict.
  6. `listen.html`: a blind A/B page for the owner (Turkish first) — two unlabeled clips, three questions,
     answers saved to a JSON the owner sends back; and a listening protocol doc (10-minute sessions, headphones
     and the PC's speakers, volume set once with the calibration clip, notes in their own words).
- Native-style tests on synthetic signals (a known −24 LUFS tone, a looped 30 s bed, a known phrase).
- Done: each tool runs on the existing 239 files and on synthetic fixtures with expected numbers; the A/B page
  opens offline in a browser; one example report is in `previews/audio/judge/`.

### P4 · `theme-chime` — The tower's chime, the theme (impact 10, cost 5, needs: P1)
**Owner would have said:** "Oyunun bir müziği, insanın aklında kalan bir ezgisi yok."
- Compose the chime as notation: 4 quarter phrases of 4–5 bell strokes each, building to the hour (the shape
  of a real tower chime, never Westminster's or any famous chime's intervals), on 5–6 bells. Pitch material:
  Uşşak / Hüseyni (the Aegean's zeybek and türkü family), with the segâh / koma-flat second where the bell
  partials allow it (the synthesiser tunes any frequency; record the cents in the score).
- Derive the **iron phrase** (ACTION §7.8) from it: the same intervals in a walking order, never a climbing
  scale; replace ACTION's word "pentatonic" by a pitch set the director signs (an ACTION amendment request,
  not an edit by this package).
- Render the bells with `instruments.py` (`tower_bell`, new partial tables for a minor-third bell: hum, prime,
  tierce, quint, nominal), dry and in the tower's space; render the chime whole, by quarters, and as the
  F version where the player's phrase is heard inside it.
- Native check: a Turkish musician (the owner names one, or a paid session reader) reads the score and hears
  the render; one page "not pastiche, not exotic, true to the Aegean" or the corrections.
- Deliverables: `docs/audio/THEME.md`, `pipeline/audio/theme/chime.musicxml`, `.mid`, bell renders,
  `previews/audio/theme/` spectrogram + score image. Done: `phrase_verify.py` matches the iron phrase inside
  the F chime (≥ 6 intervals); bells within ±3 cents of the score; the reviewer's page exists.

### P5 · `score-plan` — The score and its adaptive system (impact 9, cost 5, needs: P4)
**Owner would have said:** "Müzik hep aynı çalıyor, sabahla akşam farkı yok."
- `docs/audio/SCORE.md`: the cue list for Saatli (morning, noon, evening, midnight, seams, each reunion, the
  shiver of each household, F) with entries, exits, stems and what never has music (puzzle thinking, the 3
  minutes before a shiver, hush volumes).
- Instrumentation true to the place: the tower's bells; a low Aegean clarinet played breathy and plain (no
  wedding ornament); a plucked cura or tambur, sparse; a small string group (or a single viola) for the
  grandfather's absence; the town's own iron for the evening. Morning = clear, rubato, plucked; evening =
  a low drone in the phrase's tonic under the links so every note sits; stillness = nothing.
- Who records: notation by an agent composer; mock-up rendered with our synth + a sample library on the
  owner's PC; the final recording by two or three real players is an **owner decision (money)**, quoted.
- Core change request (for the core team): `st_audio` music v2 — stems with per-stem gain targets, changes
  on bar boundaries from the cue's tempo map (sample accuracy not required; ±1 frame), "hold until phrase
  end". Native tests for each rule.
- Done: SCORE.md signed; a 3-minute mock-up of morning → dusk seam → evening with stems switching, captured
  and passed through `capture_report.py`; M4 and M6 measured on it.

### P6 · `town-clock-ambience` — Saatli's day, weather and forty days (impact 9, cost 6, needs: P1, P2)
**Owner would have said:** "Kasaba ölü gibi; sabahı akşamdan kulağımla ayıramıyorum."
- `docs/audio/TOWN_DAY.md`: a 24-hour sound score of the town as a table (time, event, position, variants,
  calendar states, weather), from `research_the-real-town.md` §0–§2: bakery (peel, oven door, the boy),
  roosters, the first bus and its agent's stove, sabah ezanı, bread queue, tea glasses and spoons, tavla dice,
  school bell and children (unsentimental), tractors to the olive terraces, olive harvest (sticks beating
  branches, nets), the tüpçü's call, the simitçi, the tea-house TV and the football, dogs, the duty pharmacy's
  buzzer, Ramadan drummer before sahur, the 31 October night, Bayram morning.
- Long beds (≥ 120 s) per face × weather (clear, wind poyraz, lodos, rain, fog) + scatter emitters. Sources:
  generator for beds and scatter (prompts reviewed against the retired words), the synth for bells and
  clocks, licensed field recordings for the ezan and anything the generator cannot do (P1 respect rules).
- Walla: Turkish murmur beds for tea house, bread queue, condolence chairs; generated speech in Turkish
  processed to walla intelligibility, checked by `voice_detect.py` and a native ear.
- Done: T1 blind test passed on 6 captures; T3 by `repeat_detect.py`; T4's four states each differing in ≥ 3
  events; every file `heard_by` set.

### P7 · `hour-voices` — What an hour sounds like inside a pool (impact 9, cost 4, needs: P6 beds, core M3)
**Owner would have said:** "Işığın içine girince bir şey değişmiyor; o saat duyulmuyor."
- Design: each face of the day has a short, dense "voice" (a reduction of its bed: morning = birds and the
  bakery's activity, noon = cicada-less heat and a distant hammer, evening = swifts and kitchen plates,
  midnight = crickets and one dog); inside a pool, the sky's bed ducks and the pool's voice plays, positioned
  at the flame, spread by the pool's radius; at the pool's edge a 0.5–1 m crossfade; two touching pools (a
  seam) play both voices at their meeting line, and nowhere else.
- Data for `st_audio`'s pool voices; native tests (gain at centre, edge, outside; seam both present).
- Done: a blind listener, eyes closed, says "inside / outside / on the seam" correctly in ≥ 8 of 10 positions
  of a replay capture; the readability slice's blind protocol gains an audio-only round.

### P8 · `body-foley` — Lale and Lokum (impact 8, cost 4, needs: P1; LALE.md final pole numbers)
**Owner would have said:** "Lale yürürken çocuk gibi tıpırdıyor; kaplumbağanın sesi yok."
- Lale: crêpe-sole steps per surface (F1) at walk / run / land classes (ACTION's three), 8+ variants each, a
  woman's weight; cloth (wool overcoat, the vent, sleeves), the hem's coins on landings, the astrolabe tick,
  the fob watch, the bag strap, matches and the failing lighter, the sunflower seed, the kneel on the right
  knee, the pole set (ferrule *tak*, sleeves clicking at dusk, hood hinge open/close, hook catch).
- Breath set: idle, run, held, three exhales, effort on vault and mantle, the yawn; recorded by the chosen
  Lale voice (P11) or generated non-verbals, judged by the owner; never a shout.
- Lokum: claws on cobble, earth, boards; plastron scrape on a step; withdrawal hiss; chewing; his bell
  re-rendered as a small brass bell strapped to a lantern (heavier, less tinkle), with position.
- Done: every clip of the first motion test (`lale_motion_rnd.md`) has its foley track rendered to an MP4 strip
  (P14 tooling); levels per F1; `heard_by` the owner for the walk, run, land and kneel.

### P9 · `fire-iron-bells` — The action layer's sound, paired with rumble (impact 9, cost 4, needs: P4 pitch set)
**Owner would have said:** "Vuruyorum ama hissetmiyorum; ses titreşimle aynı anda değil."
- One table `docs/audio/CONTACTS.md` with a row for each row of ACTION §6.1: body / contact / world-answer
  sounds, the keyboard substitute (§6.5: sub layer 40–80 Hz, transient), gains, hush behaviour.
- Fire states (F4): strike, catch, steady, gutter, give-bloom, take, dry tock, refused ("no" shape), snuff,
  breath-out; flame sounds unaffected by hit-stop (ACTION A8.2).
- Iron and brass by modal synthesis: bracket, lamp cap, fountain spout, knocker, bollard, hanging bell, tram
  wire — each a material table; the note chosen by the core from the iron phrase (F5); link bonus as a
  brighter partial, never louder by more than 2 dB.
- The street's world answers (pigeons, awnings, a dog, a wind chime) as positioned scatter.
- Delivered as data the feel lab reads (`feel.json` ids) so phase B arrives in the owner's hands with sound.
- Done: `phrase_verify.py` on a lab replay: notes within ±5 cents; sound/rumble alignment ≤ 1 frame in the
  capture; blind sort of give / take / refuse ≥ 4 of 5.

### P10 · `karalti-voice` — The evening halves, without words (impact 8, cost 4, needs: the household list of the Saatli design)
**Owner would have said:** "Karaltılar sessiz ya da canavar gibi; insan olduklarını duymuyorum."
- A voice kit per karaltı type: built from its person's own day sounds displaced in time (oven door, scissors,
  a lamp's chain), breath without lungs (granular breath, no pitch), cloth without weight, a presence bed that
  pulls the street's ambience toward its hour; reach telegraph (with ACTION's H 0.14); the wrong-hour "cold
  answer" (thin high tick); the lift (a rising low swell, the night coming off like a cloth); the calmed
  state; following.
- For each reunion: the authored sound moment (A3): silence, then the one new sound — the person's real voice
  saying one word or the sound of their routine whole again.
- Done: A4 description test with the owner; approach audible ≥ 2 s before on screen in a capture; no file
  tagged with horror words; the reunion's A3 shape measured.

### P11 · `notebook-voice` — Casting and recording the two voices (impact 9, cost 4, needs: owner fixes the ElevenLabs header)
**Owner would have said:** "Dedenin sesini hiç duymadım; kim okuyacak?"
- Casting sheet: Sabri Efendi (an Aegean man in his eighties, flat, exact; NOTEBOOK direction) and Lale (31,
  tired, dry, close-miked). Three generated candidates each from voice design in Turkish, high stability, plus
  one **human option** quoted (an actor recorded remotely; written consent; no cloning of any real person
  without a signed release). The owner chooses — taste and money.
- Language: Turkish voice for both languages; English is subtitles (the voice is the man; an English dub is
  refused for v1, §4).
- Pipeline: `pipeline/audio/voice/` reads `NOTEBOOK.md` lines with their ids, renders takes (several per
  line), loudness to −23 LUFS ±1, room tone matched, breaths trimmed per NOTEBOOK, writes `vo_<page>_<n>_tr`.
  A native Aegean reader passes each line (V2); generator limits (stress on numbers, foreign names, very old
  timbre) logged per line with the fix.
- Subtitles and captions spec for the UI team (V3).
- Done: the opening line and P's first page exist in the chosen voices, heard by the owner; all lines pass V2;
  catalogue entries live on the Voice bus.

### P12 · `mix-space-shell` — Buses, space, loudness and options in the engine (impact 8, cost 5, needs: P2; PC helper)
**Owner would have said:** "Sesler birbirine giriyor, bazı yerler çok yüksek."
- Decision recorded: **engine-native audio, the core decides the mix** (gains, ducks, hush, stems are core
  state in the FrameView; the shell only applies them). No middleware in v1 (§4).
- Shell: positional one-shots and loops with attenuation built in code (no editor assets), pan by screen x and
  depth by z (X5), listener on the camera with distance measured from Lale (verify the listener-override API
  on the real headers first; add to `docs/ue_api_facts.json`), five bus volumes, a master limiter at −1 dBTP,
  the dynamic-range mode, mono, options menu Turkish first (X7), zero on focus loss.
- Mock compile and stub facts updated on Linux; one PC round with captures (P13).
- Done: X1–X5 measured on a 30-minute capture of the maquette with the provisional set; options persist.

### P13 · `engine-capture` — The engine records itself (impact 9, cost 3, needs: PC helper)
**Owner would have said:** "Oyunu açtım, ses yoktu / ses berbattı — siz hiç denemediniz mi?"
- Shell switch `-SunturnAudioCapture=<name>`: record the master output (and, if the API allows, per-bus
  submixes) to WAV during an unattended replay, with the core's event log; verify the recording call on the
  real headers.
- The PC helper runs the replay of the maquette (and later the feel lab and the dressed scene), pushes WAV +
  log to `docs/handoff/pc_runs/<date>/audio/`; the Linux side runs P3's `capture_report.py`.
- Done: one capture of ≥ 10 minutes with a report PNG in the repo; the first loudness numbers of the real
  engine written into AUDIO_DIRECTION's mix section.

### P14 · `sounded-frames` — The owner hears the look (impact 8, cost 2, needs: P1; provisional set)
**Owner would have said:** "Hep resim gösteriyorsunuz; bu yer nasıl duyuluyor?"
- A 60-second sound sketch for KF1 B and A (05:17): the town hush, the lantern's flame close, the bakery's
  activity behind the steamed window, a dog far off, the neighbour's shutter, wind in the plane tree and on the
  wires, Lale's crêpe steps stopping, no music; ending in silence before the first bus is heard far below.
  Mixed to the bar (X1), rendered with the still frame (slow push) as MP4 via ffmpeg.
- Tool `pipeline/audio/sketch.py`: a JSON timeline (id, time, position, gain) → stereo mix → MP4 with a frame
  or a strip; reused for every motion strip (P8) and every scene design.
- Done: `previews/kf1/KF1_B_sound.mp4` and `_A_sound.mp4`; the owner's verdict line recorded; the same tool
  renders the first motion test with foley.

### P15 · `ezan-calendar-respect` — Religious and mourning sound, done right (impact 7, cost 2, needs: P6 draft)
**Owner would have said:** "Ezanı/Ramazanı yanlış ya da hiç koymamışsınız; Türk oyuncu ilk bunu fark eder."
- A short policy with the sources: ezan only from a licensed or consented recording, at true times from the
  mosque's position, never under action or music, never a trigger; sela for the death announcement (in the
  backstory, not played as a cue); the Yasin reading at the condolence chairs heard as a murmur through a
  window; the Ramadan drummer far off; Bayram tekbir on the last morning, distant.
- A Turkish reviewer (a practising listener) signs the page.
- Done: every religious sound in the catalogue carries `source`, `licence`, `reviewed_by`; zero generated.

### P16 · `audio-assets-format` — Sources, sizes, names (impact 4, cost 1, needs: P2)
**Owner would have said:** "Depo neden bu kadar büyük?"
- New sources 48 kHz / 24-bit; point sounds mono; long bells and loops OGG; the tuned folder re-rendered
  mono where the sound is a point; names `<cat>_<place>_<thing>_<variant>`; the manifest carries `heard_by`,
  `verdict`, `tags`, `source`, `licence`.
- Done: tuned/ under 25 MB; the import on the PC 0 errors; `qa.py` green.

---

## 4. What to refuse

- **Wall-to-wall music.** Silence and the town are the score most of the time (M4).
- **Generated music as the carrier of the theme.** A generator cannot repeat a melody across cues (proved
  here); it may make beds or mock-ups, never the theme.
- **The "East" in a sample pack:** Hicaz as a shortcut, darbuka grooves, belly-dance or bazaar colour, the ney
  as instant mysticism, "Middle Eastern" vocal ahhs; and the Westminster or any famous chime.
- **Storybook timbres** (A1) and **reward sounds** (A2), combo counters and pickup jingles.
- **Horror grammar for the karaltı:** growls, screams, stingers, reversed-cymbal whooshes, trailer braams.
- **A generated or processed call to prayer**, or any religious sound used as an effect.
- **Middleware (Wwise, FMOD) in v1.** They would hold the audio logic outside the core's native tests and add a
  licence, an editor and a second tool to a beginner's Windows machine. Engine-native, core-decided.
- **HRTF / binaural, object-based or surround mixes** for a side-on game in v1: stereo done perfectly first.
- **An English dub in v1.** The grandfather is a Turkish voice; English is subtitles.
- **Cloning any real person's voice** without a signed release; no famous-actor sound-alikes.
- **Effort grunts and shouts** for Lale; mocap-style vocal sets.
- **Rumble on footsteps or continuous hums** (ACTION §7.8 already refuses; keep it).
- **Loudness-war mastering** (−14 LUFS game mixes, brick-walled music).
- **Procedural music generation** at run time; licensed library music anywhere.
- **Shipping any sound that only a meter has heard** (J1).

## 5. Retired-timbre list (for A1's grep)

kalimba, music box, celesta (as sparkle), glass harmonica swell, toy piano, pizzicato tiptoe, cartoon snore,
whistle-exhale, "cheerful children", "cosy", "playful", "magical", "picture book", "tiny", "cute", "comic",
"funny", "joyful", "happy" in prompts; ids `tun_kalimba_*`, `tun_music_box_*`, `tun_chime_glass_*`,
`tun_incense_chime_*`, `tun_aurora_pad`, `mus_cmn_postcard`, `mus_cmn_arrival`, `mus_cmn_light_caught`,
`sfx_cmn_snore`, `sfx_cmn_step_*`, `sfx_cmn_hop`, `sfx_cmn_land`.

## 6. What I could not check

- I did not listen to anything (no audio device; same limit as every agent). Verdicts on the provisional set
  rest on prompts, measurements and spectrograms.
- The ASWG-R001 document itself was not read; its −24 LUFS ±2 / −1 dBTP figures come from secondary sources.
- Unreal APIs named here (listener override, output recording, Quartz, submix creation at run time) are from
  Epic's docs and memory, not from the real headers: each must be verified by the PC helper before the shell
  uses it (TECH_SPEC §9.1).
- ElevenLabs' current Turkish quality for very old voices and its music terms of use were not verified; the
  key is still broken.
- Whether a real Aegean town's tower in 2004 had a quarter chime is not researched; the chime is a design
  choice to be checked by P4's native reviewer and P15.

## 7. Sources

- Sony / IESD loudness references: Designing Sound, "Video games and loudness standards — interview with
  Sony's Garry Taylor" (2012) https://designingsound.org/2012/07/30/video-games-and-loudness-standards-interview-with-sonys-garry-taylor/ ;
  IESD Mix Reference Levels v03.02 https://www.audiogang.org/wp-content/uploads/2015/04/IESD-Mix-Ref-Levels-v03.02.pdf ;
  Audiokinetic, "Mastering a game with Wwise, part 1" https://audiokinetic.com/en/mastering-a-game-with-wwise-part1 ;
  GDC Vault, "Game Loudness, Industry Standards" https://gdcvault.com/play/1017781/
- Martin Stig Andersen, "A Game That Listens — The Audio of INSIDE", GDC 2016
  https://gdcvault.com/play/1023731/ ; Designing Sound, Limbo interview (diegetic/non-diegetic divide)
  https://designingsound.org/2011/08/01/limbo-exclusive-interview-with-martin-stig-andersen/
- Austin Wintory on Journey (a solo instrument as the player, the world as the orchestra):
  https://gamespot.com/articles/sound-byte-meet-the-composer-austin-wintory/1100-6371141/ ;
  https://www.gamedeveloper.com/audio/reimagining-the-journey-score-a-decade-on-to-create-a-new-symphony
- Small-team soundscapes: Hollow Knight score (Game Developer) https://gamedeveloper.com/audio/crafting-an-evocative-score-for-i-hollow-knight-i- ;
  Gris sound design notes https://medium.com/@rubenrincon/gris-eng-873e9a3fa374 ;
  Ori and the Will of the Wisps sound https://asoundeffect.com/ori-will-of-the-wisps-sound/ ;
  Dolby, "A 2D game with 3D sound" https://professional.dolby.com/ja/gaming/gaming-blog/a-2d-game-with-3d-sound-ori-and-the-will-of-wisps
- Housemarque haptic restraint (via `docs/design/action/research_haptics.md`, which cites its sources).
- Unreal: Audio Insights loudness metering https://dev.epicgames.com/documentation/unreal-engine/analyzers-and-output-metering-in-audio-insights-in-unreal-engine ;
  Quartz https://dev.epicgames.com/documentation/unreal-engine/overview-of-quartz-in-unreal-engine ;
  MetaSounds https://www.unrealengine.com/en-US/blog/exploring-metasounds-a-new-high-performance-audio-system-in-unreal-engine-5
- Subtitles: Xbox Accessibility Guideline 104 https://devdocs.xbox.com/gaming/accessibility/xbox-accessibility-guidelines/104 ;
  80.lv, "10 golden rules on subtitles for games" (Hamilton's 46 px at 1080p) https://80.lv/articles/10-golden-rules-on-subtitles-for-games ;
  Game Accessibility Guidelines https://gameaccessibilityguidelines.com/
- ElevenLabs Turkish TTS (marketing page; capabilities unverified) https://elevenlabs.io/text-to-speech/turkish
- In-project: `docs/AUDIO.md`, `docs/handoff/reports/audio__*.md`, `pipeline/audio/sounds.json`,
  `Sunturn/SourceAssets/audio/audio_manifest.json`, `Sunturn/Content/Sunturn/Data/audio.json`,
  `Core/st_audio.*`, `Core/st_platform.h`, `Shell/SunturnAudio.cpp`, `docs/design/ACTION.md` §6–§7,
  `docs/design/character/LALE.md`, `docs/design/NOTEBOOK.md`, `docs/design/saatli/research_the-real-town.md`,
  `previews/audio/music.jpg`, `previews/kf1/pass_10_A.jpg`, `pass_11_B.jpg`.
