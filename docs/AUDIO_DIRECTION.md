# GÜNDÖNDÜ · SUNTURN — Audio direction (v2, the adult game in Saatli)

**Status: signed and binding** (DIRECTOR_NOTES §14.4). Nobody has heard any sound yet: every verdict on a sound is a listener's.
`Signed: the creative director (the director's session)   date: 2026-11-28`
Written 2026-11-27 (night) by the audio director (package `audio-direction-and-theme`, gap plan Q10). Owner's page:
`docs/AUDIO_YON_TR.md`. Companions: `docs/audio/TRIAGE.md` (what survives of the old set), `docs/audio/THEME.md`
(the tower's chime and the iron phrase). Stands on `docs/QUALITY_BAR.md` §0b, §0c, §6 (S-1…S-11),
`docs/quality/audio.md` (bar A1–J3, audit, packages), `docs/design/DIRECTION_V2.md` §2, §2b, §4.7,
`docs/design/ACTION.md` §6.1–6.5, §7 (A7.8, A7.9), `docs/design/SAATLI.md` §2.4 and §3, `docs/design/NOTEBOOK.md`,
`docs/design/saatli/research_the-real-town.md` §0–§2.

**What this replaces.** `docs/AUDIO.md` §5 (coverage by journey chapter) and §6 (intended mix of the journey) are
superseded by this document; AUDIO.md §1–§4 and §7–§8 stay as the pipeline's technical notes. *Request to the
director:* replace AUDIO.md §5–§6 by one line pointing here (this package may not edit AUDIO.md).

**What nobody has done yet: listen.** No sound of this game has been heard by a human, the owner included. Every
statement below about how something sounds is a design intention or a measurement, never a verdict. A sound is
finished only when S-11 holds (§11).

---

## 1. The tone in sound — "a hushed world; the fire speaks"

The look is *suskun dünya, konuşan ışık* (a hushed world, the light speaks). The sound is the same sentence:
**a hushed town in which the fire speaks.** Saatli at 05:17 is quiet in the way a real hill town before dawn is
quiet: not silent, but made of small, far, true things (a mixer behind a bakery window, a dog relaying another dog
down the hill, a wire in the wind, the sea far below). Against that hush the few things that carry meaning are
close and exact: a flame catching, a flame refusing, iron struck in tune, a bell, a voice reading a page.

- **Register.** A good short novel, not a bedtime story (DIRECTION_V2 §2). Melancholy without gloom; consolation
  without sweetness. The town's dry humour survives (§0c): the snore behind the shutter, the cat at her supper,
  the baker talking to his dough are heard, plainly, never as a gag.
- **The bigger the moment, the quieter the bed** (ACTION §6.4). Loudness is not emphasis; silence is.
- **Sound leads every shiver** (DIRECTION_V2 §2b.3; S-1): before each of the game's shivers the scene falls
  ≥ 10 LU for ≥ 2 s, then exactly one sound that was not there before (the second tea glass's spoon; a second
  rhythm of kneading; *"Fatma."*). The "one sound" of each reunion is SAATLI §3's column *The sound*; it is the
  household's, never music.
- **Restraint beats reward** (§0b, §0c): no sound in this game congratulates the player.

**S-1 (tone)**: zero retired timbres or reward sounds; the karaltı never growls; sound leads every shiver.
*How this document meets it:* §6 (the retired list, enforced by `pipeline/audio/build_catalogue.py`, which holds
the list in machine form and fails the build on a hit), §4.3 (the karaltı's voice), and §1 above. *Measured by:*
the catalogue grep (done tonight: `TRIAGE.md` §4) and the judge kit's loudness curve on an engine capture of each
shiver (not yet possible: no engine capture exists).

## 2. What is diegetic

Almost everything. **The town is the orchestra.**
- **Diegetic (tag `diegetic`)**: the town and its people, weather, animals, fire, iron, bells, the tower, the
  bus, the mosque's loudspeaker, radios and the tea house's television, Lale's body and what she carries, Lokum.
  Positioned in the scene, side-on (§8.4).
- **The notebook (tag `notebook`)**: Sabri Efendi's recorded voice reading his pages, and Lale's voice for her
  one line. Not in the street, but a real recorded human voice in the world of the game (NOTEBOOK.md). Turkish
  voice in both languages; English is subtitles. No music under a line, ever.
- **The theme (tag `theme`)**: the tower's chime (`docs/audio/THEME.md`). It is diegetic (real bells in a real
  tower) and is heard **only in F** (ACTION §6.4; S-2). Its intervals live, unrecognised, in the iron of the
  evening (A7.8).
- **Score (non-diegetic music)**: rationed (S-3, §5). It never names a feeling, never stings, never restarts.
  Until the score plan (package `score-plan`) is signed, there is **no non-diegetic music in the game at all**,
  and the first frames the owner hears have none (§10).
- **Interface (tag `ui`)**: quiet sounds of the instrument world (brass, paper, a pencil, a ratchet). Never a
  chime of success (DIRECTION_V2 §4.7).

## 3. The day as sound — the four faces and the seams

The town is a clock (S-4). Its hours are told by **real events at their real hours**, each a positioned emitter
(a source at a place in the street with a schedule), never baked into a bed. Times are those of early October
2004 on summer time, from `research_the-real-town.md` §0–§2 and SAATLI §2.4; the core's sky module will supply the
true times per day.

| Face (SAATLI §2.4) | Play (PREMISE_V3 §2) | The town's events, by ear |
|---|---|---|
| **Tan** (civil dawn → the tooth) — a seam | the reunion hour | the bakery's mixer and peel (04:00→, SAATLI §2.4: Rahmi kneads from 04:00), a cough, dogs in relay down the hill, the far sea, the first bus's diesel below (05:30), **sabah ezanı ~05:40** from the mosque's position, distant; from 15 Oct the **Ramazan davulcusu** before sahur (~03:30, far off, Cemil's drum); **no tick anywhere** |
| **Sabah / kuşluk** (08–12) | think | shutters up, the grocer's awning crank, a tractor going down to the olives (sound only), the school bell at 10:00, pigeons, tea glasses and spoons, women's voices on the steps (walla in Turkish) |
| **Öğle** (12–15) | mixed | **öğle ezanı ~13:00** through a tired loudspeaker, flies, a hose, half-shut shops; October: **no cicadas** (they are done); on Fridays the *sela* before the noon prayer, far |
| **Gurup** (sunset ± 30) — a seam | the reunion hour | **akşam ezanı at sunset** (18:47 on 5 Oct; earlier each day), cutlery and plates, gulls and sparrows settling; **no swallows** (October); in Ramazan, the iftar hush then the town eating |
| **Akşam** (20–23) | move | the tea house's television and football, tavla pieces, a moped below (sound only), **yatsı ~20:10**, dogs |
| **Gece yarısı** (23–04) | mixed | dogs, wind in the aerials, one window, the bakery's mixer from 04:00 |

- **The seams** (tan and gurup) are where both halves meet. As sound a seam is **two hour-voices at once, at their
  meeting line and nowhere else** (package `hour-voices`): the morning half's routine and the evening half's,
  side by side, then the one new sound of the reunion.
- **Hour voices of pools.** Inside a pool of another hour the sky's bed ducks and the pool's hour-voice plays,
  positioned at the flame and spread by its radius; a 0.5–1 m crossfade at the edge (quality/audio.md P7).
- **No pulse while the tower is stopped** (ACTION §6.4; T7): no clock tick, no metronomic loop, no stable tempo
  in any bed or cue before F. Ticks exist only in F's data and in other people's private clocks (the workshop's
  tagged clocks are stopped too; a running kitchen clock in a lit window is allowed as a private clock).
- **Forty days are heard** (T4): calendar states, each differing in ≥ 3 named events —
  `calendar:ilk_gunler` (days 1–6: the house of mourning, condolence visitors, the Yasin murmur through a window,
  the town lowered), `calendar:yedisi` (day 7: lokma frying in the square, plates carried to every door, the yedisi mevlit / Yasin murmur from the house, *"Başın sağ olsun" / "Dostlar sağ olsun"* exchanged in passing), `calendar:ramazan` (15 Oct →
  13 Nov: the drummer before sahur, kitchens lit before dawn, the tea house empty by day and full after iftar),
  `calendar:saat_geri` (the night of 30→31 Oct: every clock in the town set back by hand; radios saying so; the
  akşam ezanı an hour earlier on the clock from the next day), `calendar:kirki_bayram` (14 Nov: Bayram morning and
  the fortieth day; the tekbir far off; visitors to the house, not celebration; the helva stirred in the copper pan at 13:00; the kırk mevlidi through a wall after ikindi, never subtitled — STORY_V3 day 40).
- **Weather is a sound first** (T5): `weather:clear`, `weather:poyraz` (the cold north wind, dry, in the wires),
  `weather:lodos` (the warm south-west wind off the sea, gusty, wet), `weather:rain` (tile, gutters, drips, the
  hiss of drops on a hot lantern glass), `weather:fog` (dew-quiet, the far things gone). Each has its own beds and
  changes how flames sound.

**S-4 (the town is a clock)**: met in design by this section; measured later by the blind 20-s captures (≥ 5/6),
the repeat detector (no bed < 120 s, no audible repeat; the 27-s beds that survive triage are provisional for
exactly this reason) and a beat tracker on beds before F.

## 4. The sound of an action — three layers (ACTION §6.4)

### 4.1 Body, contact, world answer
Every action is written as three layers fired by the core on the contact step:
1. **Body**: cloth, breath, a small effort, never a shout or a grunt. Lale's crêpe soles are the quietest steps in
   the game (S-5; LALE.md 2.6), heel-toe of a woman of 31 at her stride, ≥ 8 round-robin variants per surface,
   6–10 dB under Lokum's bell. From link 2 her breath is held; the exhale is one of three (A7.9).
2. **Contact**: the thing's own material — glass, iron, brass, wood, a wick. **Iron is in tune**: each link plays
   the next note of the street's **iron phrase** (A7.8) within ±5 cents (S-5); the material decides the timbre,
   the phrase decides the note (THEME.md §4). A link bonus is a brighter partial, never > 2 dB louder.
3. **World answer**: the street answering behind her (pigeons off a cornice, awnings shivering, a dog lifting its
   head, a wind chime) — *the loudest thing in a breath is the street answering after she lands* (§6.4).

### 4.2 Fire has a voice per state (S-5)
Strike, catch, the steady flame, guttering, the bloom of a flame that **gives** its hour, the **take**, the dry
**tock** of a fixed flame, the **refusal** (a "no" shape, matching the rumble's H-gap-H), the snuff, putting out
by breath. Each a distinct shape a blind listener sorts into gives / takes / refuses ≥ 4/5. Flame sounds are never
frozen by hit-stop (A8.2).

### 4.3 The karaltı and the others
- **The karaltı has a voice without words** built from its own person's sounds out of their hour (the baker's
  karaltı carries the oven door at the wrong time), breath without lungs, cloth without weight; approach audible
  ≥ 2 s before it is on screen. **Never** a growl, scream, stinger, reversed-cymbal whoosh or braam (S-1, §0b).
- **Lokum sounds like a tortoise** (S-5): claws on stone, plastron scrape, the hiss of withdrawal, slow chewing;
  his bell tells his position and is never sweet.
- **Rumble is written with sound** (S-6): every row of ACTION §6.1 has its paired sound and its keyboard
  substitute (§6.5: a 40–80 Hz sub layer of 60–150 ms, a crisp transient), fired on the same core step, aligned
  ≤ 1 frame. The table `docs/audio/CONTACTS.md` belongs to package `fire-iron-bells`; its pitches come from
  THEME.md.

**S-5, S-6** are met in design here; built and measured by packages `body-foley` and `fire-iron-bells`.

## 5. Music — one theme, rationed

- **S-2 (one theme)**: the theme is **the tower's chime** — four quarter phrases on six bells, written as
  notation before any recording (`pipeline/audio/theme/chime.musicxml`, `.mid`), pitch material from the Uşşak /
  Hüseyni family with the koma-flat second (segâh). The **evening's iron phrase** is built from its intervals:
  the two halves of the hour chime, swapped (THEME.md §3–§4); its link count runs for the whole evening and after
  link 16 only A B repeats, so no breath, however long or however split, plays A B C D (checked in `chime.py`).
  Whether a town tower would ring melodic quarters at all is not yet researched (THEME.md §9 names two fallbacks).
  The chime is never heard whole before F, not in the
  menu, not in a trailer cut inside the game, not in fragments of the tower bell; the fire bell at the tower foot
  is cold iron with its rope tied (SAATLI §2.3), not the chime. A native Turkish musician signs "not pastiche, not
  exotic" (request ready: THEME.md §8). **Generated music never carries the theme.**
- **S-3 (rationed)**: music sounds in ≤ 40 % of ordinary play; it changes by layers on musical boundaries (fade
  ≥ 1 bar or ≥ 2 s), never restarts, never cuts a phrase. Nothing under: puzzle thinking, the 3 minutes before a
  shiver, hush volumes, a notebook line.
- **Instruments true to the place without the cliché**: the tower's bells; a low clarinet played plain (no wedding
  ornament); a sparse cura or tambur; one viola for the grandfather's absence; the town's iron in the evening.
  Refused: Hicaz as an "East" signal, darbuka grooves, bazaar or belly-dance colour, the ney as instant
  mysticism, "Middle Eastern" vocal ahhs, any famous chime (Westminster included).
- **No licensed library music, no procedural music, no generated music in v1**, and none whose licence the legal
  ledger has not cleared (package `m0-ship-proof`).

## 6. What is retired (A1, A2; S-1)

Retired for good, from the catalogue, from prompts and from new work:
- **Timbres**: thumb piano, comb music-box, glass "magic" shimmer and celesta sparkle, glass-harmonica swells,
  toy piano, pizzicato tip-toe, rising "you did it" arpeggios, fanfares and pickup jingles, cartoon snores and
  whistle-exhales, cheering crowds of children, temple bowls and incense chimes, aurora pads.
- **Words in prompts**: the storybook vocabulary (the list lives in `build_catalogue.py` as `RETIRED_WORDS` and in
  `docs/quality/audio.md` §5; it is not repeated here so that this document's own grep stays clean).
- **Footsteps of a child**: every old step was prompted as "a child in small leather boots": all retired.
- **Journey places**: Kapadokya, Nil, Prag, Japonya, Kuzey and the old finale beds and objects.
- **Generated clock ticks** and every pulse before F.

The full id-by-id verdicts are in `docs/audio/TRIAGE.md`; the files are in
`Sunturn/SourceAssets/audio/_archive_storybook/` (moved, not deleted).

## 7. Respect — religion, mourning, the calendar (S-8; T6; package `ezan-calendar-respect`)

- **The ezan** is only ever a **real recording, licensed or made with the müezzin's consent**; never generated,
  never processed into an effect, never pitched, never looped audibly; heard at its true hours, from the mosque's
  position (behind the plane tree, z 15), from a distance, through the town's loudspeaker; **never under action,
  never under music, never a cue, never a trigger**; no gameplay event is placed on it. In 2004 a small town's
  call was often relayed or recorded: a tired loudspeaker is the truth, not a flaw. If no clean licensed or
  consented recording exists, the ezan is absent and its hour is marked by the town's response (an old man's
  steps, a door), never by a substitute.
- **Mourning customs** are heard, never staged: the *sela* for a death belongs to the backstory (not played as a
  cue); the Yasin read at the condolence chairs is a murmur through a window; *"Başın sağ olsun" — "Dostlar sağ
  olsun"* are spoken plainly; the mevlit is heard through a ceiling (STORY_V3 3.1).
- **Ramazan** (from 15 Oct 2004): the drummer far off before sahur, kitchens lit; never exotic spectacle.
- **Bayram on the kırkı** (14 Nov 2004): the tekbir far off; the house of mourning does not celebrate; neighbours
  come to it.
- **Every religious sound carries `source`, `licence` and `reviewed_by`** in the manifest, and a practising
  Turkish listener signs the page of package `ezan-calendar-respect`.

## 8. The mix

### 8.1 Loudness targets (S-9; ASWG/IESD console-home reference)
| What | Target |
|---|---|
| Whole game, 30-min capture of ordinary play | **−24 LUFS integrated ±2; true peak ≤ −1 dBTP** |
| Loudness range | **≥ 12 LU** default; **≤ 8 LU** in the *küçük hoparlör / gece* mode |
| Notebook voice files | −23 LUFS ±1, −1 dBTP; while it speaks every other bus ≥ 10 LU below (short-term); the voice bus is never ducked |
| Hush volumes | ≥ 6 LU quieter than the street within 1 s of entering; per chapter at least one moment < −45 LUFS short-term for ≥ 3 s |
| Source files | beds −24 LUFS; one-shots −3 dBFS sample peak; tuned sets loudness-matched per set |
| Previews for the owner (sketches) | −24 LUFS ±2, ≤ −1 dBTP, measured on the delivered file |

### 8.2 Buses
The five buses of `st_platform.h` — Music, Ambience, Sfx, Ui, Voice — are the catalogue's `category`. The core
decides gains, ducks and hushes (engine-native, no middleware; quality/audio.md §4); the shell only applies them.

### 8.3 Source formats (new work from tonight)
New sources **48 kHz / 24-bit**; **point sounds mono** (a step, a flame, a struck bracket); stereo only for beds and
wide sources; **long bells and loops as OGG** (Vorbis q6) beside a 24-bit WAV master kept out of the import folder.
The existing 44.1 kHz / 16-bit files stay as they are until replaced. *Request:* TECH_SPEC §6.3 and `qa.py`'s
format rule to accept 48 kHz / 24-bit (TRIAGE.md §6).

### 8.4 Space, side-on
Horizontal position → pan (on-screen ±0.7, off-screen to ±1.0); depth (z) → level, low-pass and reverb send: a
sound behind the far layer is darker, not only quieter. The mix folds to mono without losing a gameplay cue.
Stereo, done well; no binaural or surround in v1.

### 8.5 Options (Turkish first)
*Ana ses, Müzik, Ortam, Efektler, Ses (anlatım), Titreşim*; *Dinamik aralık: Geniş / Gece*; *Mono*; altyazı boyutu
ve kutusu; ses altyazıları; *Pencere dışındayken sustur*. Focus loss mutes (S-9).

## 9. Names, tags, the catalogue

- **Ids**: `<cat>_<place>_<thing>_<variant>`, lowercase `[a-z0-9_]`, two-digit variants (`_01`…). `cat` ∈ `amb`
  (bed), `loop` (positional loop), `sfx` (one-shot), `fol` (Lale and Lokum's body foley), `tun` (tuned iron,
  brass, glass of the action layer), `bell` (the tower's bells, F only), `mus` (score stems), `vo` (notebook
  voice, `vo_<page>_<n>_<lang>`), `wal` (walla), `ui`. `place` ∈ `sat` (anywhere in Saatli), `sok` (the upper
  street), `mey` (the square), `atl` (the workshop), `fir` (the bakery), `kul` (the tower), `dam` (the roofs),
  `cam` (the mosque, only for licensed recordings), `ota` (the bus stop and the road), `lal` (Lale), `lok` (Lokum),
  `cmn` (not tied to a place). Example: `fol_lal_step_crepe_cobble_wet_03`, `bell_kul_chime_q4_01`.
  Existing provisional ids keep their old names until replaced (renaming them would break live data).
- **Tags** (in the manifest; the core's `audio.json` does not yet accept tags — TRIAGE.md §6):
  `diegetic` | `notebook` | `theme` | `ui`; `face:tan|sabah|ogle|gurup|aksam|gece`;
  `weather:clear|poyraz|lodos|rain|fog`; `calendar:ilk_gunler|yedisi|ramazan|saat_geri|kirki_bayram|f_only` (`calendar:f_only`: a sound reserved for F, which the data may not play before the clock is wound — the escapement `tun_clock_tick` / `tun_clock_tick_loop`, the whole chime; NOT `tun_clock_tock`, the single wooden tock of a refusal, ACTION §6.1);
  `heard_by` (who listened, on what, when); `verdict` (`kalsın` / `düzelt` / `at`, with a sentence);
  `source` (`synth` / `elevenlabs` / `field:<who>` / `studio:<who>`); `licence` (the ledger row);
  `reviewed_by` (religious and Turkish-language sounds); `status` (`keep` / `provisional` / `held` / `retired`).
- **One catalogue**: `Sunturn/SourceAssets/audio/audio_manifest.json` (truth: every file, every tag, the retired
  list) → `pipeline/audio/build_catalogue.py` → `Sunturn/Content/Sunturn/Data/audio.json` (what the core reads).
  `build_catalogue.py --check` fails on: a missing file, an unlisted file, a retired word in an active prompt, a
  retired file outside the archive, and lists every audio id used in `Content/Sunturn/Data/**` that the catalogue
  does not hold (dangling ids).
- **S-10 (rights)**: every cue has a provenance row (`source`, `licence`); nothing is registered with Content ID; a
  private upload test passes before any public video.

## 10. The sound of the frame

**KF1 B — the square at 05:17, wide (7 October 2004, the third day).** Full night; no ezan yet (it comes at about
05:40), no Ramazan drum (that begins on the 15th), no tick: where the tower should tick there is a hole. The town's
hush is the bed: air, the sea far below on the left, a dew-heavy stillness after the night's rain (the cobbles
are wet; drips fall from the eaves and a gutter). Screen left, behind steamed glass, the bakery: the dough
mixer's low hum muffled by the window, now and then a slap of dough on the trough, the peel scraping the oven
floor — warm, small, the only work in the town. Screen right and above, wind moves in the plane tree and draws a
faint tone out of the wires, rising and falling. Far down the hill a dog barks twice and another answers further
off. In the middle, small, the lantern's flame: at this distance only its flutter when the wind leans on it. A
neighbour's shutter, somewhere up the street, is closed by hand: one wooden clack and a latch. Lale's crêpe soles
cross the wet stones and stop below the lantern; her coat settles. Then the town goes quieter still — the wind
drops, the bakery's slap pauses — a few seconds of near-silence, and then, far below, the first bus's diesel
climbing the switchbacks. **No music.**

**KF1 A — the game camera at his door.** The same minute, closer: the lantern is the nearest thing, its flame a
soft steady flutter with a small sputter at the wick, slightly left of centre; the plane tree is overhead and to
the right, its leaves louder than in B; the bakery is nearer on the left but still behind glass; Nebahat's window
above the door is open (a room's air, nothing more — she is silent). Lale's steps are close enough to hear the
heel and the toe and the wet. The dog and the bus are as far as in B. **No music.**

**The cover — kneeling to light Lokum's lantern (day 3, ≈ 18:30, honey).** Close and dry: her right knee on
the cobbles (a soft cloth-on-stone press), the packet's paper, the cheap plastic lighter failing twice (the
click of the wheel, a spark, nothing; again), then his tin matchbox, the match struck and catching, the candle's
wick taking the flame (a small draw of air), the glass door closed with a tin tick. Lokum's claws on the stone as
he turns his head out. Behind her the square at gurup is far and soft: plates, a sparrow flock settling in the
plane tree, a gull or two over the roofs. The akşam ezan is not under this beat; it comes at its true minute
after it, from the mosque's direction, distant. **No music.** The loudest sound of the shot is the match.

**The first dusk (day 3, 18:44 → after).** At 18:44 his lantern's honey pool disappears into the dusk (never
named): as sound, the pool's hour-voice (its sparrows and far gulls, the sunset band's) thins and is gone, and the
square's real gurup takes its place — the same kind of sound, so the loss is felt more than heard. Then the
working change (the bag on the hook, the pole's brass sleeves clicking together, the braid out, the scarf
loosened) and the cover beat above. After sunset, the town eats: cutlery behind windows, a television starting, the
first moped below; the tea house's football later. The evening's first iron (the bakery's outside stair, the
balcony rail) answers in the iron phrase's first notes — never the bells.

## 11. The listening protocol (S-11)

Agents cannot hear. **Every verdict on how a sound sounds belongs to a human**: the owner, or a listener he names
(for Turkish speech and religious sounds, a native Aegean listener; for the theme, a Turkish musician).
- **The page**: `previews/audio/listen/index.html` (opens offline; Turkish first). Clips are unlabelled where a
  comparison is asked; three questions per clip; answers copied as text and sent back. The judge kit's
  `listen.html` replaces it when it lands.
- **The session**: 10 minutes at most; once on headphones and once on the PC's speakers; volume set once with the
  calibration clip (`previews/audio/listen/kalibrasyon.wav`, pink noise at −24 LUFS: set it to a quiet speaking
  level and do not touch the volume again); notes in his own words, Turkish.
- **The record**: the director writes each answer into the manifest (`heard_by`: who, which device, the date;
  `verdict`: `kalsın` / `düzelt` / `at` and the sentence). **Measured-only is not finished.** Final judgement is on
  an engine capture (packages `engine-capture`, `judge-kit`), not on these previews.
- **What agents may say**: "measured", "within the target", "looks like X in the spectrogram". Never "sounds good".

## 12. The bar, statement by statement (QUALITY_BAR §6)

| Statement | Where this direction meets it | State tonight |
|---|---|---|
| **S-1 Tone** | §1, §4.3, §6; retired list enforced by `build_catalogue.py --check` | **not met**: `--check` exits 1 — 10 held entries (glass chimes, journey beds) still in the active catalogue and 4 active prompts with retired words until R6/R7 (TRIAGE.md §4, §6); shivers not yet capturable |
| **S-2 One theme** | §5; `docs/audio/THEME.md` | notation, renders and verifier exist; F strikes seven (SAATLI day 40); the evening rule keeps A B C D unheard before F (checked); memorability test on the owner page; quarter-chime realism not researched (THEME.md §9); musician's reading requested, not done |
| **S-3 Music rationed** | §5 | no score exists; nothing to measure |
| **S-4 The town is a clock** | §3 | designed; no bed ≥ 120 s exists; package `town-clock-ambience` |
| **S-5 Her, him, fire, iron** | §4.1–4.3; iron pitches in THEME.md §4 | designed; synth crêpe steps prototyped for the sketch only |
| **S-6 Rumble written with sound** | §4.3 | needs `CONTACTS.md` (package `fire-iron-bells`) |
| **S-7 Voice** | §2, §8.1; NOTEBOOK.md | casting not started (ElevenLabs key header still broken) |
| **S-8 Respect** | §7 | rules written; no religious sound exists in the catalogue |
| **S-9 Mix** | §8 | targets set; the two KF1 sketches measured at target (B −24.2 LUFS / −1.5 dBTP, A −24.3 / −2.4, MP4 audio) and every named event ≥ 6 dB above its local bed in 300–6000 Hz (sketch.py prominence check); listening-page clips loudness-matched to −24; no engine capture |
| **S-10 Rights** | §9 tags `source`, `licence` | every active manifest entry has `source`; `licence` rows pending the ledger |
| **S-11 Heard** | §11 | **nothing heard**; verdict lines empty |

**Do not fix (§0c), for sound:** the snore, the cat's supper and the baker's talk stay; murmurs stay
uncaptioned; Lokum is slow and is never carried (his steps are slow); the stopped tower and the 05:17 catch are
never covered by a black-out of sound; the grandfather's voice is a human Turkish voice; restraint beats juice.
