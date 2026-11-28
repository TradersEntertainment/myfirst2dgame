# The theme — the tower's chime and the evening's iron phrase

Package `audio-direction-and-theme`, step 4 (gap plan Q10; absorbs `theme-chime`). 2026-11-27 (night).
Binding sources: `docs/QUALITY_BAR.md` S-2, S-5; `docs/quality/audio.md` M1–M5, F5, P4; `docs/design/ACTION.md`
§6.4 and A7.8; `docs/AUDIO_DIRECTION.md` §5. **Draft: no human has heard it; it needs a Turkish musician's
reading (§8) before it is final. Signed by the director 2026-11-28 as the theme to build on (DIRECTOR_NOTES §14.4): the quarter chime is Sabri Efendi's own work; §7's amendment to ACTION A7.8 is accepted.**

Files: score `pipeline/audio/theme/chime.musicxml` (+ `chime.mid`, `iron_phrase.musicxml`, `theme.json`), bells
`pipeline/audio/synth/bells.py`, composer/renderer `pipeline/audio/theme/chime.py`, verifier
`pipeline/audio/theme/phrase_verify.py` (report `pipeline/audio/theme/out/phrase_verify.json`), renders
`pipeline/audio/theme/out/`, pictures `previews/audio/theme/` (`score.png`, four spectrograms).

## 1. Why the chime

Saatli's tower stopped when Sabri Efendi died. ACTION §6.4 already holds the idea: the town has no pulse and no
chime until F; the player's evening lines play the town's *other* iron; when Lale winds the clock the whole chime
sounds for the first time, and inside it the player can hear the phrase of their own lines. This document turns
that into notes. The theme is diegetic (bells in a tower), it exists as notation before any recording (S-2), and
generated music never carries it.

## 2. The pitch material — Uşşak / Hüseyni on dügâh, in komas

Unit: the Holdrian koma (1/53 octave = 22.64 cents), the unit of Arel-Ezgi-Uzdilek theory. Karar (tonic): dügâh
= A3, 220 Hz, as the strike note (prime) of a bell. Six bells:

| Bell | Name | Komas from dügâh | Cents from dügâh | Prime (strike) Hz | vs 12-TET | Its tierce lands on | Its quint lands on |
|---|---|---|---|---|---|---|---|
| 1 (hour) | **Yegâh** (D) | −31 | −701.9 | 146.672 | −1.9 c | acem (F), −18 k | dügâh (A) |
| 2 | **Dügâh** (A) | 0 | 0 | 220.000 | 0.0 c | çargâh (C), 13 k | hüseynî (E) |
| 3 | **Segâh** (B koma-flat) | +8 | +181.1 | 244.265 | −18.9 c | **nevâ (D)**: tierce tuned +14 k (317 c) | **eviç** (39 k) |
| 4 | **Çargâh** (C) | +13 | +294.3 | 260.772 | −5.7 c | 26 k (589 c): **off the scale** | gerdaniye (G) |
| 5 | **Nevâ** (D) | +22 | +498.1 | 293.345 | −1.9 c | acem (F), 35 k | muhayyer (A) |
| 6 | **Hüseynî** (E) | +31 | +701.9 | 329.987 | +1.9 c | gerdaniye (G), 44 k | buselik (B natural, 62 k) |

- **The koma-flat second "where the partials allow".** A bell's tierce (a minor third above its strike note) is
  its most audible colour. Each tierce was tuned so that it lands on a note of the makam (a founder can move a
  tierce by tens of cents): the dügâh bell's tierce is 13 komas (294 c, a hair narrower than a minor third), so it
  *is* çargâh; the **segâh bell's tierce is widened to 14 komas (317 c) so that it is exactly nevâ**, and its quint
  is exactly **eviç** — the Hüseyni colour appears inside the segâh bell. **Where it does not allow:** the çargâh
  bell's minor third falls between nevâ and hüseynî (26 komas) and stays as a plain bell tierce; the hüseynî bell's
  quint is buselik (B natural), one koma above segâh — when both ring, the koma itself is heard as a slow beat.
  Both are recorded here for the musician to judge.
- **Segâh at 8 komas** is the theoretical value; in performance Uşşak's segâh is often played lower (≈ 150–170 c).
  The synthesiser tunes any value; the musician decides (§8, question 3).
- Partial tables (cents above the prime; amplitude; decay factor): hum −1200; prime 0; tierce as above; quint
  +701.9; nominal +1200 (the strongest partial, as in a real bell); deciem +1586; undeciem +1751; superquint
  +1902; octave nominal +2400 (`bells.partial_table`). Every beating pair keeps its stronger member exactly on the
  table, so the pitch stays on the score.

## 3. The chime — four quarter phrases building to the hour

Degrees: 1 dügâh, 2 segâh, 3 çargâh, 4 nevâ, 5 hüseynî (the Hüseyni pentachord). ♩ = 66, strokes on the beat,
each phrase's last stroke held (dotted half), a bar between phrases.

| Phrase | Degrees | Notes | Intervals (komas) | Character |
|---|---|---|---|---|
| **A** | 3 2 4 1 | çargâh · segâh · nevâ · dügâh | −5 +14 −22 | the first quarter settles on the karar at once |
| **B** | 2 5 4 3 | segâh · hüseynî · nevâ · çargâh | +23 −9 −9 | leaps to the upper güçlü, walks down |
| **C** | 4 3 5 2 | nevâ · çargâh · hüseynî · segâh | −9 +18 −23 | the widest gesture; ends on the koma-flat second |
| **D** | 3 4 2 1 | çargâh · nevâ · segâh · dügâh | +9 −14 −8 | the Uşşak close: nevâ → segâh → dügâh |

- **Quarters** (a real tower's shape): :15 = A; :30 = A B; :45 = A B C; the hour = A B C D, then the yegâh bell
  strikes the hour. **16 strokes at the hour; 4 + 8 + 12 + 16 = 40 quarter strokes in an hour.** The forty days
  are in the clock; this is never said in the game.
- **Hour sequence** (16 notes): C Bk D A · Bk E D C · D C E Bk · C D Bk A (Bk = segâh).
  Intervals in komas: −5 +14 −22 | +8 | +23 −9 −9 | +9 | −9 +18 −23 | +5 | +9 −14 −8.
- **Never a famous chime** (checked by `chime.py`, result in `theme.json` → `checks`): no 3-interval window of
  the hour sequence (rounded to semitones, also retrograde-inverted) equals any of the five Westminster changes'
  interval patterns (−2 −2 −5; +4 −2 −7; +2 +2 −4; −4 +2 −7; +7 +2 −4); no stepwise run longer than two
  intervals in one direction (Whittington-type descending scales are impossible); semitone outline
  −1 +3 −5 +2 +5 −2 −2 +2 −2 +4 −5 +1 +2 −3 −2. **Not checked**: other named chimes (Whittington's changes,
  Guildford, the Ave Maria of Lourdes, St Michael's) by their exact notes — only by the run rule. Listed as a gap.

## 4. The iron phrase — the same intervals, walking (A7.8)

**The evening's iron phrase is the hour chime with its halves swapped: C D A B.**
nevâ çargâh hüseynî segâh · çargâh nevâ segâh dügâh · çargâh segâh nevâ dügâh · segâh hüseynî nevâ çargâh.
Intervals (komas): −9 +18 −23 | +5 | +9 −14 −8 | +13 | −5 +14 −22 | +8 | +23 −9 −9.

- **Why**: the game is two halves of each person that no longer touch (SAATLI: "her morning four and evening
  four"). The player plays the hour's *second* half first, every evening, without knowing it. In F the tower rings
  A B C D, and both halves of what they played sound inside it, in their right order.
- **It walks**: no more than two rising intervals in a row; largest leap 23 komas (a fourth plus a koma); it
  starts on nevâ (the güçlü) and ends on çargâh, unresolved — the resolution to dügâh belongs to the tower.
- **His round line** (A7.7) has sixteen fixtures: the iron phrase has sixteen notes.
- **In the action layer** (package `fire-iron-bells`): the *n*-th link struck **in an evening** plays
  `chime.iron_link_note(n)`, on the struck material's own timbre, any octave the material needs (rendered here two
  octaves up, on cast iron), each within ±5 c of `iron_phrase.musicxml` (S-5). The rule (revised 2026-11-28 after
  review):
  1. **The count runs for the whole evening, across breaths** (A7.8: "each link plays the *next* note"); it resets
     only at the next dusk change. A new breath does **not** restart at link 1.
  2. Links 1–16 play C D A B. **From link 17 on, only the second half repeats: notes 9–16 (A B), again and
     again.** B is therefore never followed by C D.
  - *Why:* the first draft wrapped to note 1, so links 9–24 played A B C D — the whole hour chime, in tower order,
    on any breath of 24+ links (ACTION 7.4–7.5 set no cap), against S-2 ("never heard whole before F"). Restarting
    at link 1 on each new breath is no cure either: a 16-link breath followed by another plays A B | C D.
  - *Checked* (`chime.checks()` → `theme.json`): 512 links of one evening contain the hour chime's 15 intervals
    **0** times (longest run of the hour's intervals: 7); 17 225 ways of splitting an evening into 2 or 3 breaths:
    **0**; the refused restart-per-breath rule, run through the same test, finds it **1 896** times (the check is
    shown to catch the fault). A B → A joins çargâh to çargâh (a repeated note); the walking rules still hold.
- **M2 by construction**: the iron phrase's first 7 intervals (C D) are the hour chime's last 7; its last 7 (A B)
  are the hour chime's first 7. `checks.iron_in_hour_chime_longest_interval_run` = 7.

### 4b. Can it be hummed? (a test for the owner, not yet run)

Before F the player hears the theme only as the iron phrase, one note per link, at the uneven timing of action, and
no 4-note cell repeats inside it (A and D share only their B→A close). Nothing yet shows a person could hum it.
The listening page (`previews/audio/listen/index.html`, section 5) therefore plays the iron phrase **twice at a
steady tempo** (`iron_phrase_steady_x2`, ♩ = 100) and asks the owner to sing, whistle or tap it back and to say
what he remembers. *If he cannot after two hearings:* make phrase A a returning head motif — the hour as A B A C A
D-like shapes (A heard three times per hour), re-derive the iron phrase from that, and re-run every check here.
That is a decision for the director after the owner's answer, not tonight.

## 5. Renders (48 kHz; bells mono 24-bit WAV + OGG; stereo renders OGG only, reproducible from the score)

`pipeline/audio/theme/out/`: `bell_kul_<yegah|dugah|segah|cargah|neva|huseyni>_01_dry` (one full stroke each);
`chime_q1…q4_dry` and `chime_q1…q4_tower` (the belfry heard from the square: house-front reflections, a 2.1 s
tail, distance low-pass); `chime_f_kurulus_tower` (F: the escapement starts — the synth `tun_clock_tick_loop`,
a *keep* sound tagged F-only — then the whole chime with the heaviest first stroke, then **seven** hour strokes:
SAATLI.md's day 40 reads "the first sunrise of the game; the chime of seven" — `HOUR_STROKES = 7`, and the
quarter-4 renders and `chime.musicxml` strike seven too); `iron_phrase_street.wav` (the sixteen links on cast iron, uneven timing).
Pictures: `previews/audio/theme/score.png` (opened and read: staff, names, komas, cents, the iron phrase),
`spectrogram_chime_hour_dry.png`, `spectrogram_chime_F_tower.png`, `spectrogram_iron_phrase.png`,
`spectrogram_bell_segah.png` (all opened and looked at: strokes, partial ladders and the escapement's 1/s
clicks are where the score puts them; the bells' tails decay to silence before the file ends).

## 6. Measured (phrase_verify.py, re-run 2026-11-28 after the seven-stroke re-render; numbers, not verdicts)

`phrase_verify.py` runs as shipped: it reads the OGG beside a missing WAV (`_audio()`), so the stereo renders need
no WAV masters. Re-run with `/opt/sunturn/venv/bin/python pipeline/audio/theme/phrase_verify.py` from the repo.

| Check | Result |
|---|---|
| Bells: hum, prime, tierce, quint, nominal of each dry bell vs `bells.py` (FFT, 4 s) | max error **0.65 c** (hum of yegâh); prime and nominal ≤ 0.38 c → **within ±3 c** |
| Hour chime, dry: blind tracking (hammer onsets + strongest new peak with octave support) vs the MusicXML | **23/23 strokes** (16 + 7 hour), pitch-class error ≤ 0.52 c, interval error ≤ 0.17 c |
| Hour chime, tower space (no escapement) | 21/23 strokes found (the onset detector misses notes 7 and 12 in the reverberant tail), found ones ≤ 2.1 c, interval error ≤ 2.6 c |
| F version (tower + escapement) | 23/23 strokes; 21 within ±10 c, two off by 22 c and 11 c (a tick on top of a stroke, reverberant overlap); interval error ≤ 30 c |
| Iron phrase render vs `iron_phrase.musicxml` | **16/16 strokes**, ≤ 0.16 c interval error (S-5 asks ±5 c) |
| **M2: the iron phrase found inside the F chime, from audio, both tracked blind** | **7 consecutive intervals** (iron notes 1–8 = chime notes 9–16), tolerance ±10 c; the bar asks ≥ 6 → **meets it**. The second half (A B) is matched for only 5 intervals in the tower render and is broken in the F render by the 22 c stroke. |

These measure that the renders play the score. They say nothing about whether the theme is beautiful, Aegean or
memorable — only a listener can.

## 7. Amendment request to the director (ACTION.md; this package does not edit it)

> **ACTION A7.8, the notes.** Replace "a short authored phrase in a pentatonic set native to Saatli" with: "the
> street's **iron phrase**: the sixteen notes of the tower's hour chime with its two halves swapped (C D A B,
> `docs/audio/THEME.md` §4), on the six pitches of the chime — dügâh, segâh (koma-flat), çargâh, nevâ, hüseynî,
> yegâh — tuned in Holdrian komas (Uşşak / Hüseyni on A), each struck note within ±5 cents of
> `pipeline/audio/theme/iron_phrase.musicxml` in any octave the material needs. The link count runs for the whole
> evening across breaths (it resets at the dusk change); after the sixteenth note only the second half (A B)
> repeats, so the hour chime is never heard in order before F (§4)." *Why:* a pentatonic set reads as
> the East-Asian cliché to a Western ear and is not how the Aegean sings; the chime's own intervals make A7.8 and
> §6.4 one idea (the player plays the theme without knowing it, and hears it whole only in F). The rest of A7.8
> ("the phrase walks; it never climbs as a scale"; "the tower chime is never heard until F") stands and is met.

## 8. Request for a native Turkish musician's reading (for the owner to approve; it may cost money)

**Who.** A Turkish musician who knows makam practice and Aegean folk music (a conservatory teacher of Turkish
music, a kanun / ud / bağlama player, or a zeybek ensemble's musician). Native speaker; ideally from or familiar
with the İzmir / Manisa / Aydın hinterland. Not a game composer.

**What they receive (one folder).** `score.png` and `chime.musicxml` (opens in MuseScore; the koma-flat segâh is
written with a slashed flat and `alter −0.189`), `chime.mid`, this page's §2–§4 in Turkish (to be translated by
the director from this English, or read with the owner), and five sound files: `bell_kul_segah_01_dry.ogg`,
`chime_q1_tower.ogg`, `chime_q4_tower.ogg`, `chime_f_kurulus_tower.ogg`, `iron_phrase_street.wav`. They are told
only: *"A clock tower in a small Aegean hill town, 2004. Its chime. And sixteen notes someone strikes on the
street's iron in the evening."* They are **not** told it is for a game until they have answered question 1.

**Questions.**
1. Bu ezgi size nereyi, hangi müziği hatırlatıyor? (What place or music does it remind you of?)
2. Taklit mi, "oryantal" mı, turistik mi geliyor? Hangi notası ya da hangi geçişi yüzünden? (Pastiche,
   exotic, touristy? Because of which note or turn?)
3. Segâh: 8 koma (181 c) mı kalsın, Uşşak'ta çalındığı gibi daha pes mi (kaç sent)? (Keep segâh at 8 komas, or
   lower as Uşşak is played — how many cents?)
4. Çeyrekler bir kule saati gibi mi duruyor; dört cümle Uşşak/Hüseyni seyrine uygun mu? Hangisini değiştirirdiniz?
   (Do the quarters sound like a tower clock and sit in the makam's path? Which would you change?)
5. Akşamki on altı vuruş, çanın iki yarısının yer değiştirmiş hâli: ilişki duyuluyor mu? (Can the relation be
   heard?)

**What comes back.** One page, signed and dated, in Turkish: either *"Taklit değil, oryantal değil, Ege'ye
sadık"* ("not pastiche, not exotic, true to the Aegean") or the corrections (notes, cents, phrase order), and
whether they would allow their name in the credits. **Cost**: an hour or two of a professional's time; the owner
decides whether and whom to pay. Until this page exists, S-2 is not met and the theme is a draft.

## 9. What was not checked

- **Nothing was heard.** Tuning, phrase identity and loudness are measured; beauty, Aegean truth and "is this a
  tower clock" are not.
- **Quarter chimes on a Turkish town tower: a research note (2026-11-28, one search; not finished).** The one
  reference found, TDV İslâm Ansiklopedisi, "Saat kulesi", says tower clocks were made to strike the hour's count
  or one stroke each hour, some also the half hour, and some repeat the hour strokes after a minute or two; a
  tower may have one or more bells; it says **nothing of quarter melodies**. So a melodic six-bell quarter chime
  on a small Aegean town tower in 2004 is **probably atypical** — a north-European church-tower model — and is
  not shown to be true. The fuller sources are Hakkı Acun, *Anadolu Saat Kuleleri* (1994) and *Osmanlı
  İmparatorluğu Saat Kuleleri* (2011); package `ezan-calendar-respect` (or `research_the-real-town.md`) should read
  them **before §8 is sent**, and the musician's question 4 already asks whether it sounds like a tower clock.
  **Fallbacks if the answer is "hours only":** (a) *Sabri's chime* — the town's tower struck only hours until the
  clockmaker Sabri Efendi (SAATÇİ) hung five small bells beside the hour bell himself; the chime is then his, not
  the town's custom, which the story can carry (only he could set it; it stopped with him). The notes stay. (b)
  *Hours only* — the tower keeps one bell (yegâh), striking the count and, in the Ottoman manner, repeating it a
  minute later; the theme lives only in the iron phrase and in F the tower's hour is answered by the street's
  iron (the five upper pitches move from bells to the iron fixtures); M2 becomes "the iron phrase is heard whole in
  F", re-measured. The director chooses; until then the quarters stand as a draft.
  Bells are not an instrument of makam music; tuning them in komas is our invention, to be judged as such.
- Named chimes other than Westminster were excluded by rule (no long stepwise runs), not by their notes.
- The tracker is mine (the judge kit's phrase verifier has not landed); it was written and tuned on these renders
  — a reviewer should rerun it on an engine capture of F when one exists.
- The bells' realism (strike transient, hum bloom, the clapper vs an external hammer) is a synthesis choice;
  a recorded real bell would be measured against the same table.
