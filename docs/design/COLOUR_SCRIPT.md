# Saatli'nin renk betiği · The colour script of Saatli — v0 (taslak renk şeridi)

*Paket `colour-script` (GAP_PLAN Q14 / art-environment WP2), aşama 1, 2026-11-28 gecesi. Kaynaklar: imzalı
`saatli/STORY_V3.md`, `SAATLI.md`, `CANON.md` (takvim), `saatli/STORY_REVIEW.md` (vuruş tahtası), `MECHANIC.md` R7.1
(bant renkleri), `ART_DIRECTION.md` §4–§5, §9, manzara ekibinin saat anahtarları (`vistas/VISTAS_DRAFT.md` §4.2) ve
`pipeline/sky` (her tarih ve saatin gerçek güneşi ve ayı).*

**Şerit:** `previews/colour_script/colour_script_strip_v0.jpg` · **değer şeridi:**
`previews/colour_script/colour_script_values_v0.jpg` · **büyük kareler:** `previews/colour_script/colour_script_frames_v0.jpg`
· **sayılar:** `previews/colour_script/checks_v0.json`, yargı takımının kare raporları `previews/colour_script/judge/`.

## Türkçe özet (sahip için)

- Oyunun duygusunun baştan sona nasıl değiştiğini gösteren **ilk renk şeridi** hazır: 7 Ekim 05.17'deki varıştan
  14 Kasım Bayram sabahına kadar **16 vuruş**, her biri 480×270'lik küçük bir kare. Kareler kaba bloklardan yapıldı
  (ayrıntı yok; amaç ışık, değer ve renk). Her karede "taslak renk şeridi" yazıyor: bu bir **taslak**, oyunun
  görüntüsü değil.
- Gökyüzü ve uzak toprak uydurma değil: her karenin tarihi ve saati için gerçek güneş ve ay hesaplandı, renkler
  manzara ekibinin saat tablosundan alındı.
- **Yay (kısaca):** Oyun **en soğuk** yerinde 31 Ekim sabahı, saatlerin geri alındığı gece (CS13, ay ışığı, gümüş);
  **en karanlık** yerinde 13 Kasım akşamı dedenin feneri söndürülürken (CS14). İlk sıcaklık daha ilk karede var
  (dedenin bal rengi feneri) ama **ilk sıcak gök** 8 Ekim akşamı, kapak karesinde (CS04). Dikişler (CS06, CS09, CS12)
  iki ayrı saatin ışığının **değdiği** yerler: oyunun en çok renk **çeşidi** orada. Son gün doğumu (CS15) oyunun
  güneşe bakan tek gök karesi.
- **Dürüst durum:** Komşu kareler hiç çakışmıyor (15/15). Gece karelerinin 7'si 9'undan "iki ayrı ışık rengi" kuralını
  geçiyor; 2'si geçmiyor (CS13 en soğuk kare tek renk mavi kalıyor; CS14 en karanlık kare tek renk bal kalıyor).
  Tasarlanan iki iddia ölçülünce **tutmadı**: dikişler oyunun en doygun karesi değil (bal rengi ve yağmurdaki
  yansıma daha doygun), son gün doğumunun göğü de öğle göğünden belirgin biçimde doygun değil. Bunların nedeni ve
  önerilen karar §6'da. Kör izleyici turu hazır ama bu oturumda çalıştırılamadı (yeni ajan açma aracı yoktu).
- Yönetmenin imzası gereken bir görünüm kararı var: gece ay ışığını daha mavi yaptım (`#678CCF`), yoksa gece gri
  kalıyor ve kalite çıtası (A-2) geçmiyor (§6.1).

---

## 0. What this is, and what it is not

A **provisional strip of the whole story** (brief phase 1), cut from the signed story, not from the retired journey.
One block-out frame per beat: KF1's street of Muvakkit Yokuşu as simple masses (the lime-washed row, Sabri's blue
door and lantern bracket, the bakery and its outside stair, Cevdet's shop, Meliha's landing stair, the tower behind,
a second row up the hill, the bus stop), people as simple masses, the far land and the sky **painted from the vista
round's hour key at the true sun altitude of that date and minute** (`hourkeys.py`). No painterly filter, no LUT, no
grade: one tone curve (a soft shoulder above linear 0.8) for every frame, and exposure set per frame so that the lime
wall lit only by the sky's own hour reads the beat's target (ART §5.4). Hour-light pools are point lights in their
MECHANIC R7.1 band colour (70 % band over candle warm), solved so that the wall in the pool reads 0.75 L
(0.85 at a seam). It is **not** a look-dev of any scene; the shapes are boxes and must never be shown as the game.

## 1. The rules the strip keeps

1. **Only light has colour** (DIRECTION_V2 §4.3): every surface is from the ART §3.2 / §4.3 P–F palettes; every
   colour in a frame comes from the sky key, the sun or moon, a practical, or an hour band.
2. **The four faces** (PREMISE_V3 §2): **morning** cool and bright, lit tops over a street still in the hill's
   shadow; **noon** high, hard and short-shadowed under the deepest blue; **evening** warm-dark, the street lit by
   practicals and the honey of his lamps; **midnight** deep, nearly every window dark, one small island of
   morning light where a sleeper works. **Seams** (tan, gurup) are the only frames with two hour bands touching.
3. **No "colour returns to a grey world"** (QUALITY_BAR §0b, art-environment §4): colour is present from the first
   frame (his honey lantern at 05:17) and belongs to the hour, never to progress. The finale's sunrise is earned by
   the *camera* (the first time the game looks into the sun, VISTAS §0: the street cameras face north and never see
   the disc), not by the world turning colourful.
4. **The calendar is real** (CANON.md): death 5 Oct 18:47, arrival Thu 7 Oct 05:17, clocks back 31 Oct, the fortieth
   on Bayram morning Sun 14 Nov; the sun over the ridge at 06:58.

## 2. The beats (v0: 16)

Columns: **key** and its colour (one readable key, ART §5.1); **L** = mean OKLab L of the displayed frame, target
→ measured; **dom h** = centre of the largest 30° hue band of chromatic pixels (C > 0.03) and its share;
**band** = hour bands in play (MECHANIC R7.1); **sky** = the vista key interpolated at the true sun altitude
(`pipeline/sky`). Story refs are STORY_V3 beat numbers.

| id | when (2004) · story | face · camera | key · colour | L target → measured | dom h (share) | band(s) | sky (true sun / moon) |
|---|---|---|---|---|---|---|---|
| CS01 | Thu 7 Oct 05:17 · P1–P2 | night, before dawn · poster 2.39 | moon and dome · `#8FA3C8` | 0.20–0.26 → **0.258** | 250 (78 %) | honey (his 18:47), lavender (Lokum) | N0 + moon 44 % at +57° E; sun −23.3° |
| CS02 | 7 Oct 05:31 · Son Tur | night, before dawn · game | his six lamps · `#FFB347` | 0.15–0.22 → **0.194** | 250 (75 %) | honey ×6 | as CS01, sun −20.6° |
| CS03 | Fri 8 Oct 13:00 · 3.1 (mevlit, üçü) | **noon** · game | sun high · `#FFF3E2` | 0.55–0.65 → **0.646** | 240 (70 %) | — | N6, sun +45.4° S |
| CS04 | 8 Oct 18:31 · 3.3 (the cover) | evening, sunset · poster 2.39 | low gold sky from the west · `#F3BF91` | 0.40–0.52 → **0.510** | 275 (47 %) | honey (his match) | N8–N9, sun +1.8°; town in the coast's shadow, tower top lit |
| CS05 | 8 Oct 21:05 · 3.4 (outside stair) | **evening** · game | practicals over the blue · `#FFD1A0` | 0.20–0.26 → **0.204** | 57 (85 %) | honey ×2 | N0, sun −28.4°, no moon |
| CS06 | 9 Oct, sky turned to dawn · 4.2 (seam 1, shiver 2) | **tan seam** · game | the turned sky · `#958EA2` | 0.26–0.34 → **0.344** | 271 (79 %) | lavender (Lokum 04:00) + night green (Sevim 03:00) | N3 forced (the astrolabe) |
| CS07 | Sun 10 Oct 08:35 · 4.1 / 5.1 | **morning** · game | sun from the ESE, hill shadow on the street · `#EDD3B0` | 0.50–0.60 → **0.595** | 244 (73 %) | — | N4–N5, sun +14.3° az 117 |
| CS08 | 10 Oct 23:45 · 5.2 (Gece Defteri) | **midnight** · game | the sleeper's morning pool · `#FFF2B0` | 0.16–0.22 → **0.212** | 73 (80 %) | white-gold (shop lamp 08:00) | N0, sun −54.5°, no moon |
| CS09 | Tue 12 Oct 18:56 · 7.1 (yedisi) | **gurup seam** · game | dusk sky, Belt of Venus · `#887B8C` | 0.32–0.42 → **0.405** | 277 (56 %) | rose (08:00) + blue (20:00); lokma fire | N10–N11, sun −4.6° |
| CS10 | Fri 15 Oct 03:50 · 10.1 (first sahur) | night, sahur · poster 2.39 | kitchen windows · `#FFC27E` | 0.18–0.24 → **0.250** (over) | 253 (44 %) | night green (Hayri's 00:00) | N0, new moon |
| CS11 | Thu 21 Oct 18:20 · day 16, first rain | evening, rain · game | overcast dome · `#6E7380` | 0.26–0.34 → **0.329** | 252 (66 %) | honey (his pool, apart from the dusk) | N8–N9 overcast, sun +0.5° |
| CS12 | Mon 25 Oct 18:34 · Meliha (shiver 3) | **gurup seam** · game | dusk sky + two hours · `#DFAB7F` | 0.30–0.40 → **0.384** | 277 (57 %) | white-gold (09:00) + vermilion (21:00) | N9–N10, sun −3.7° |
| CS13 | Sun 31 Oct 05:17 (EET) · 27.2 | night, clocks back · high | moon, silver · `#B7C3D9` | 0.20–0.26 → **0.250** | 261 (92 %) | — (the bus-stop bulb) | N0–N2 + moon 91 % at +49°; sun −16.0° |
| CS14 | Sat 13 Nov 19:10 · 39.5 (the putting-out) | evening, his lantern closing · game | his lantern · `#FFB347` | 0.14–0.20 → **0.190** | 63 (86 %) | honey (closing) + seven door flames | N0, sun −25.6°, new moon |
| CS15 | Sun 14 Nov 07:05 · 40.6 (first sunrise) | dawn, sunrise · east 2.39 | the sun on the ridge · `#FFB27A` | 0.45–0.58 → **0.578** | 72 (83 %) | — | N3–N4, sun +1.9° az 114 |
| CS16 | 14 Nov 09:40 · 40.9 / credits | **morning**, Bayram · game | sun, low and white · `#EDD3B0` | 0.58–0.68 → **0.634** | 62 (59 %) | — (the blue door open) | N5–N6, sun +24.9° |

**One line of feeling and what the neighbours do** (contrast logic: each beat is set against the one before and
after by value, by key hue, or by both):

- **CS01** — *Between sleep and waking; everything waits, only his lantern is warm.* Opens cold-blue and dark with a
  single warm voice; CS02 keeps the hour but goes darker and gives the key to his six lamps.
- **CS02** — *Between two doors, the house's and the bus's. Not yet.* Darkest of the prologue, key turned warm (the
  chain of honey up the hill) against CS01's moon key; CS03 then breaks into full noon (+0.45 L).
- **CS03** — *Hard short shadows; nobody can hide. Grief by day, in front of everyone.* The first white, the
  highest value until the end; between two dark frames, so the condolence day reads as exposure.
- **CS04** — *The town has gone into shade, the ridge is still pink; the first fire she strikes herself.* The first
  warm sky (275 dominant: mauve-gold), mid value; between noon's white and the evening run's dark.
- **CS05** — *Footsteps, breath; the karaltı swallows the light. Evening is run.* Warm-dark (dom 57°), against CS04's
  mauve sky and CS06's cool dawn; the most "practical-lit" frame of act I.
- **CS06** — *A still shiver: two lights touch at the threshold, flour dust hangs in the air.* The first seam: a cool
  turned dawn sky with lavender and green meeting at the door; a hue jump from CS05's honey (57° → 271°).
- **CS07** — *Cool, clear, everyone at work: the hour for thinking.* Sunlit tops over a blue street: the morning
  signature; bright (0.60) after the seam's mid value.
- **CS08** — *The deepest hour; a fragile island of morning inside the night.* Dark (0.21), warm-white pool, almost
  no windows; the morning's opposite, and darker and emptier than the evening run CS05.
- **CS09** — *Funny and warm: hot oil, a crowd, two ice creams owed.* Second seam in lokma smoke: rose and blue
  pools under a mauve dusk; the most mixed frame (no band above 56 %).
- **CS10** — *The town is lit from inside; a table is being laid in the dark.* Many small warm windows in the dark
  (the sahur constellation), the night green of Hayri's lantern; cooler and darker than CS09.
- **CS11** — *Wet stone, lead-grey air; his hour no longer matches the dusk and nobody says so.* The greyest frame
  (dome C held low on purpose) with the one honey pool doubled in the wet street.
- **CS12** — *Grave and saturated: the game's most intense colour, its quietest moment.* Third seam, white-gold and
  vermilion on the landing among white cloths; brighter than CS11, warmer than CS13. (Measured: not the most
  intense; §6.2.)
- **CS13** — *Uncanny and cold: the coldest frame; below, her own eighteenth year.* Silver-blue (92 % one blue band),
  seen from above; the only frame without an hour band.
- **CS14** — *Like a breath let out: the darkest, plainest frame; seven door lamps where they belong.* Warm-dark,
  low (0.19): the hue turns from CS13's silver to honey; the pool closes.
- **CS15** — *The game's only full-chroma sky; consolation without sweetness.* The first time the camera looks into
  the sun: a big warm sky over a dark town; +0.39 L from CS14.
- **CS16** — *An ordinary morning, for the first time: the door open, the clock ticking, nobody says a thing.* Full
  sun on the street, the brightest frame (0.63) and calmer in the sky than CS15.

## 3. The arc in one paragraph

The game is **coldest** at the clock-change dawn of 31 October (CS13: a silver moon over a town that has just set its
clocks by hand, the only frame with no hour band, 92 % one blue), and **darkest** at the putting-out on 13 November
(CS14, mean L 0.19, his honey pool closing among seven small door flames). It is **never without warmth**: his
lantern's honey is in the first frame, at 05:17, before any sky colour; but the **first warm sky** is the cover, the
first dusk on 8 October (CS04), after a noon of white condolence (CS03). The middle of the story alternates the four
faces so that the same street never repeats a feeling: run evenings warm-dark (CS05), mornings cool with lit tops
(CS07), midnights deep and nearly windowless with one island of morning (CS08), and the **seams** (CS06, CS09, CS12)
are the only frames where two hour colours touch: there the **number of hues** peaks (CS09 has no band above 56 %).
Act III cools and empties (rain, the clock-change dawn), the putting-out is the plainest frame, and the last morning
opens the first sun-facing sky of the game (CS15) and then settles into an ordinary, brighter, quieter street
(CS16). **What the measurements say against this design:** the seams are the peak of hue *variety* but not of
*chroma* (pool C p90 0.072–0.092 against 0.125 for his match at the cover and 0.135 for the honey reflection in the
rain), because three of the six seam bands (lavender, rose, white-gold) are pale by MECHANIC R7.1; and the sunrise
sky's chroma (sky C p99 0.085) only equals the vista key's noon zenith (0.083). So in v0 the last sunrise is the only
**sun-facing** sky, not yet the only **full-chroma** sky; §6.2–6.3 say what would make the claim true.

## 4. The checks (measured; `checks_v0.json`, `judge/CS*_report.json`)

Strip check (`strip.py`, the judge kit's own `color.oklch` and `frame.hue_stats`):

| check (QUALITY_BAR) | rule | result |
|---|---|---|
| A-1 neighbours | no two adjacent beats share both key hue (dominant 30° band centres within 30°) and mean value (\|ΔL\| < 0.05) | **15 / 15 pairs pass** on measured dominant hue, 15 / 15 on declared key colour. Closest: CS11–CS12 ΔL 0.055 (hues 252 / 277), CS13–CS14 ΔL 0.060 (hues 261 / 63), CS15–CS16 ΔL 0.056 (72 / 62) |
| A-2 night (mean L < 0.35, judge's rule: 9 frames) | ≥ 2 light hues each ≥ 1.5 % of the frame, no 30° band > 85 % | **7 / 9 pass.** Fail: **CS13** (1 hue, blue 92 %: the warm windows and the bus-stop bulb stay under 1.5 %), **CS14** (1 hue, honey 86 %: at L 0.19 the cool walls stay under C 0.03) |
| A-2 all frames | no 30° band > 85 % | 14 / 16 (CS13 0.92, CS14 0.86; CS05 at 0.846, CS15 at 0.83 by a hair) |
| mean L in the beat's target | ART §5.4 ranges, narrowed per beat | 14 / 16 (CS06 0.344 vs ≤ 0.34; CS10 0.250 vs ≤ 0.24) |

Judge kit `frame` tool on every frame (A-2…A-4; its thresholds file unchanged): **3 / 16 pass outright** (CS09, CS10,
CS12). What fails, and why:
- **block-out faults, expected and not colour:** dead bands (the empty street tenths in CS05, CS07, CS08, CS13,
  CS14), detail share > 40 % (CS03, CS04, CS16: box edges count as composition-scale detail), light-chroma ratio
  by day (CS03, CS07, CS16: no light regions were given, so the sky's blue outranks the sun-lit wall);
- **sky vs wall** (A-3): CS01 −0.038 (needs −0.04), CS02 +0.001, CS14 −0.022 — the night sky of the vista key is
  within 0.04 L of the moonlit wall at these exposures; a light-plots item;
- **the judge's night mean (0.20–0.26) applied to every frame darker than 0.35:** CS06 (a seam at dawn, 0.344) and
  CS11 (a rain dusk, 0.329) are not night by design; CS02 (0.194) and CS14 (0.19) are darker than night on purpose.
  I did not darken the seams to pass it; a threshold question for §12 of the bar (§6.5);
- **CS13, CS14:** as the strip check.

## 5. The blind round

**Not run.** This session had no tool to start fresh agents. The round is prepared: `previews/colour_script/blind/RUN.md`
(the neutral folder maker, the verbatim message, the key and the scoring rule fixed in advance: a viewer passes when
picture 7 or 16 is morning, 3 is noon, one of 4/9/12 is evening and 8 is late night; pass = ≥ 4 of 5). A neutral
folder was made: `/tmp/v3c363928` (16 unlabelled frames + a strip numbered 1–16, no captions, no draft mark). My
own guess, worth nothing until tested: noon and evening will be named; morning (7) may be read as "afternoon" because
the block-out's sun is still high-ish (+14°); midnight (8) may be read as "evening".

## 6. Decisions for the director

1. **The night key is bluer than ART §5.2** (`#678CCF`, OKLCh 0.64 0.11 262, instead of `#8FA3C8`; moonlight
   `#809FD7` instead of `#B7C3D9`). Measured reason: with `#8FA3C8` a moonlit lime wall at displayed L 0.20–0.25 has
   C 0.015–0.018, under the judge's 0.03 line, and 5 of 8 night frames failed A-2 ("the night is grey"). It is the
   opposite of KF1's fault (97 % one blue): here the warm practicals keep every passing night frame under 85 %.
   ☐ sign · ☐ keep ART's key and change A-2's chroma line for night frames.
2. **Seams are the peak of hue variety, not of chroma.** Lavender, rose and white-gold are pale bands; honey and
   vermilion outrank them. Options: (a) restate the arc (the seam = two hues touching, the most varied frame),
   (b) hold honey pools outside seams to ≤ 0.10 C on the wall (the light-plots package can), (c) a MECHANIC change to
   band chroma (not recommended: the bands are tested for readability). Recommendation: **(a) + (b)**.
3. **The last sunrise vs the noon sky.** VISTAS §4.2's noon zenith (C 0.085) equals the sunrise glow. For the
   sunrise to be the only full-chroma sky, either the street frames keep the zenith out of frame by day (the game
   camera at +7° pitch shows only the sky's lower 25°, C ≤ 0.08) and the finale frames include the sun's glow at
   full HDR, or the vista team's noon key is lowered. A question for the vista round, not a change made here.
4. **The vista draft's calendar differs from the canon** (VISTAS_DRAFT §5: death 27 Oct, kırkı 5 Dec; CANON: death
   5 Oct, kırkı 14 Nov). I used only its hour **keys** (by sun altitude, date-free) with the canon dates through
   `pipeline/sky`. Also: CANON says the ridge stands 1.05° above the tower's horizon (sunrise over it 06:58);
   VISTAS_DRAFT puts an 850–1 050 m ridge 3.8 km away, which is ~12° from a town at 160 m. CS15 uses CANON's 1.05°.
   One of the two must change.
5. **The judge's night rule** applies mean 0.20–0.26 to any frame under 0.35, which fails a dawn seam and a rain
   dusk that are not night. Proposal for QUALITY_BAR §12: the night band applies to frames whose sun is below −6°
   and whose sky is not turned.

## 7. What phase 2 needs from the Saatli synthesis (now signed) and the beat board

- **A beat id per scene**: STORY_REVIEW's board has 11 rows; phase 2 re-cuts to ≈ 30–40 beats (each household's
  morning puzzle, its evening action, its seam; the four faces on the main street; Son Tur; the clock-change night
  and the Street of Four Hours morning; the muvakkithane at noon (31 Oct 11:54, a blade of sun on the noon line);
  Feride's wedding lamps at 17:00 on 13 Nov (five bands at once: the frame with the most hues in the game);
  the kırkı's 04:20 drum and 05:30 bus; the epilogue's two glasses at dusk). Every scene document then cites its
  beat id; the list belongs in `canon.json` so the validator can check it.
- **The real spaces**: the block-out has one street. Phase 2 needs SAATLI §2's spaces with their camera directions
  (the kneading room inside, the tower's clock room, the shop step, the landing, the bus stop, the yard gates of
  Saniye and Nebahat, the Gurup Sekisi facing west), each as a simple mass model with its true facing so the sun
  and the hill shadows fall correctly.
- **From the vista round**: the signed `VISTAS.md` keys (I used the draft), the calendar redone on the canon, the
  ridge height settled, and the weather plan by date (lodos and rain days, fog mornings) on the canon dates.
- **From the flame-book / hour-look packages**: the final pool sizes and wall targets at night and dusk (I solved
  them to 0.75 / 0.85 L), and whether the glass and motes change the read at 480 px.
- **The blind round** run on v0 (or v1) before phase 2 frames are drawn.

## 8. Hand-over notes for the light-plots package (WP9)

- Expose every night frame on the **sky-lit wall only** (sun, moon, dome): exposure keyed to the whole wall runs
  away when a pool lights most of it (measured here: a ×400 pool gain).
- At night keep the dome's light at `#678CCF` (or the director's choice, §6.1) so moonlit walls carry C ≥ 0.03;
  put the sky ≥ 0.04 L under the moonlit wall (three frames here miss it by 0.002–0.04).
- Low sun: shade the town with the land (a caster on the sun's line, 300 m out): the cover frame (CS04) and the
  morning (CS07) read only because of it.
- Dead street bands: the play path needs a light shape (a window's throw, a puddle, a door's spill) in the lower
  third of every night frame.

## 9. What I could not check

- The blind round (§5): prepared, not run.
- Anything in the engine: these are Cycles block-outs graded by one shared curve; Lumen, the engine's tone mapper
  and auto-exposure will move every number (grade parity is WP10). No PC round is needed for phase 1.
- Motes, glass emission at a readable size, fog, smoke and rain as volumes (only the lokma smoke is a volume): the
  pools are read here by light alone.
- The people: Lale, the girl and the karaltılar are cylinders and cones, too small to judge; no frame tests whether
  she reads at 320 px.
- Phase 2 (≈ 30–40 beats) is not started.

## 10. Files and how to run (from `pipeline/`, `nice -n 10`, two threads, one render at a time)

| file | what |
|---|---|
| `previz/colour_script/beats.py` | the 16 beats: dates, faces, lights, targets, feelings |
| `previz/colour_script/hourkeys.py` | VISTAS_DRAFT §4.2 north table as data; interpolation by true sun altitude; `pipeline/sky` call |
| `previz/colour_script/build.py` | Blender block-out and render (balance pass: light-group passes; `--final`: balance baked, OpenImageDenoise) |
| `previz/colour_script/post.py` | light balance, exposure, painted far land and sky, letterbox, labels |
| `previz/colour_script/strip.py` | strip, value strip (L and five values), checks → `checks_v0.json` |
| `previz/colour_script/blind_prep.py` | the neutral blind folder |
| `previz/colour_script/exr.py` | EXR reader (copied from `previz/kf1/exr.py`) |

```
nice -n 10 /opt/sunturn/venv/bin/python -m previz.colour_script.build --samples 48          # balance passes (~5 min)
nice -n 10 /opt/sunturn/venv/bin/python -m previz.colour_script.post                        # solve the balance
nice -n 10 /opt/sunturn/venv/bin/python -m previz.colour_script.build --samples 64 --final  # denoised (~5 min)
nice -n 10 /opt/sunturn/venv/bin/python -m previz.colour_script.post --final
nice -n 10 /opt/sunturn/venv/bin/python -m previz.colour_script.strip
```
EXRs live in `/tmp/sunturn-colour/exr/` (scratch; a reboot clears them; the run above remakes them).
