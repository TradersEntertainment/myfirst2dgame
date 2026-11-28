# Saatli'nin renk betiği · The colour script of Saatli — v1 (taslak renk şeridi)

*Paket `colour-script` (GAP_PLAN Q14 / art-environment WP2), aşama 1, 2026-11-28 gecesi; v1 = inceleme bulgularının
kapatılması. Kaynaklar: imzalı `saatli/STORY_V3.md`, `SAATLI.md`, `saatli/HOUSEHOLDS.md`, `CANON.md` (takvim ve
1,05°'lik doğu sırtı), `MECHANIC.md` R7.1 ve 4.3 (bant renkleri, havuz ışığı), `ART_DIRECTION.md` §4–§5, §9, manzara
ekibinin saat anahtarları (`vistas/VISTAS_DRAFT.md` §4.2) ve `pipeline/sky` (her tarih ve dakikanın gerçek güneşi ve ayı).*

**Şerit:** `previews/colour_script/colour_script_strip_v1.jpg` · **değer şeridi:**
`previews/colour_script/colour_script_values_v1.jpg` · **büyük kareler:** `previews/colour_script/colour_script_frames_v1.jpg`
· **sayılar:** `previews/colour_script/checks_v1.json`, yargı takımının kare raporları `previews/colour_script/judge/`.

## Türkçe özet (sahip için)

- Oyunun duygusunun baştan sona nasıl değiştiğini gösteren **renk şeridi v1** hazır: 7 Ekim 05.17'deki varıştan
  14 Kasım Bayram sabahı 07.35'e kadar **16 vuruş**, her biri 480×270'lik kaba bloklardan bir kare (ayrıntı yok;
  amaç ışık, değer ve renk). Her karede "taslak renk şeridi" yazıyor: bu oyunun görüntüsü değil, bir **taslak**.
- Gökyüzü ve güneş uydurma değil: her karenin gerçek tarihi ve dakikası için güneş ve ay hesaplandı. v1'de bütün
  kareler **tek bir araziye** bağlandı (kanondaki 1,05°'lik doğu sırtı); gölge yalnız adı konmuş yakın kütlelerden
  geliyor (batıdaki üst ev, korkuluğun incirleri).
- İnceleme 14 bulgu getirdi; 12'si düzeltildi, 2'si kanıtla kısmen reddedildi. En önemlileri: gece kuralı artık
  **9 gece karesinin 9'unda** geçiyor (CS13 ve CS14 düzeltildi), komşu kareler **15/15** ayrışıyor, son sabah
  (CS16) artık hikâyedeki saatinde (07.35) ve öğleden açıkça ayrı, "yanlış saat rengi" hataları düzeltildi.
- **Yay:** gece–gündüz değil, beş perdelik bir eğri: giriş koyu (ort. L 0,21), I. perde açık (0,41), Ramazan orta
  (0,33), III. perde koyu ve soğuk (0,23), son sabah en açık perde (0,45). En koyu üç an aynı derinlikte: Son Tur,
  gece yarısı devriyesi ve fenerin söndürülmesi (L 0,17).
- **Hâlâ eksik:** kör izleyici turu bu oturumda da çalıştırılamadı (yeni ajan açma aracı yok); tur hazır,
  yönetmen çalıştıracak. Yönetmenin imzası ve beş kararı (§6) bekleniyor.

---

## 0. What this is, and what it is not

A **provisional strip of the whole story** (brief phase 1), cut from the signed story. One block-out frame per beat:
KF1's street of Muvakkit Yokuşu as simple masses (the lime-washed row, Sabri's blue door and lantern bracket, the
bakery and its outside stair, Cevdet's shop, Meliha's landing stair, the tower behind, a second row up the hill, the
bus stop), people as simple masses, the far land and the sky **painted from the vista round's hour key at the true
sun altitude of that date and minute** (`hourkeys.py`). No painterly filter, no LUT, no grade: one tone curve (a soft
shoulder above linear 0.8) for every frame; exposure per frame keyed to the lime wall lit only by the sky's own hour
(ART §5.4). Hour-light pools are point lights at **MECHANIC 4.3's 70 % band colour over candle warm**, solved so the
wall in the pool reads 0.75 L (0.85 at a seam). It is **not** a look-dev of any scene; the shapes are boxes.

**One terrain (v1).** CANON's east ridge stands 1.05° above the town (fitted to his pencil's 06.58); once the sun is
up it shades nothing. Every low-sun shadow in the strip therefore comes from a **named near mass** at its real
bearing: the house up the hill to the west at gurup (SAATLI §2.1 the street climbs west; §2.4 "the doorways in the
shade of the house to their west"), and the **fig branches over the parapet** on the street's near side in the
morning (SAATLI §2.1: no houses on the near side, a parapet with fig branches and the drop). The 300 m "hill" caster
of v0 is gone.

**2004 lamps (v1).** The slope's street lamps are cold fluorescent tubes on poles (SAATLI §2.3); the block-out's warm
pole bulb became a tube, and no electric light stands within reach of a seam (V37).

## 1. The rules the strip keeps

1. **Only light has colour** (DIRECTION_V2 §4.3): surfaces from the ART §3.2 / §4.3 palettes; every colour comes from
   the sky key, the sun or moon, a practical, or an hour band.
2. **The four faces** (PREMISE_V3 §2, SAATLI §2.4): **morning** low raking sun from screen right (east), long shadows
   to the left, fig shade on the street, upper fronts lit; **noon** high, hard, short-shadowed under the deepest blue;
   **evening** warm-dark, the street lit by practicals and the honey of his lamps (gurup: upper fronts gold, the
   doorways in the shade of the house to their west); **midnight** deep, new-moon dark, one or two windows, the late
   hour colours (Hayri's green). **Seams** (tan, gurup) are the only frames where two hour bands touch at a threshold.
3. **No "colour returns to a grey world"** (QUALITY_BAR §0b): colour is present from the first frame (his honey
   lantern at 05:17) and belongs to the hour, never to progress.
4. **The calendar is real** (CANON.md): death 5 Oct 18:47, arrival Thu 7 Oct 05:17, Ramazan from 15 Oct, clocks back
   31 Oct, day 39 = Sat 13 Nov (sunset 16:59), the fortieth on Bayram morning Sun 14 Nov; sun over the ridge 06:58.
5. **Every hour band is the band of the clock hour the flame was lit** (MECHANIC R7.1): 08:00 is rose (05:45–08:30),
   17:00 honey, 20:00 blue, 24:00 green.

## 2. The beats (v1: 16)

Columns: **key** (one readable key, ART §5.1) and the colour **actually rendered** (ART's value in brackets where it
differs; §6.1); **L** = mean OKLab L of the displayed frame (letterbox cropped), target → measured; **dom h** = centre
of the largest 30° hue band of chromatic pixels (C > 0.03) and its share; **C99** = p99 chroma of the frame;
**band** = hour bands in play.

| id | when (2004) · story | face · camera | key · rendered colour | L target → measured | dom h (share) · C99 | band(s) |
|---|---|---|---|---|---|---|
| CS01 | Thu 7 Oct 05:17 · P1–P2 | night, before dawn · poster 2.39 | moon and night dome · `#678CCF` (ART `#8FA3C8`); moonlight `#809FD7` | 0.20–0.26 → **0.253** | 250 (76 %) · 0.086 | honey (his 18:47), lavender (Lokum) |
| CS02 | 7 Oct 05:31 · Son Tur | night, before dawn · game | his six lamps · `#FFB347` | 0.13–0.19 → **0.167** | 247 (67 %) · 0.047 | honey ×6 |
| CS03 | Fri 8 Oct 13:00 · 3.1 (mevlit) | **noon** · game | sun high · `#FFF3E2` | 0.55–0.65 → **0.646** | 240 (70 %) · 0.081 | — |
| CS04 | 8 Oct 18:31 · 3.3 (the cover) | evening, gurup · poster 2.39 | low gold sun from the west · `#F3BF91` | 0.40–0.52 → **0.510** | 51 (47 %) · 0.074 | honey (his match) |
| CS05 | 8 Oct 21:05 · 3.4 (outside stair) | **evening** · game | practicals over the blue · `#FFD1A0` | 0.20–0.26 → **0.204** | 57 (85 %) · 0.083 | honey ×2; cold tube |
| CS06 | 9 Oct, sky turned to dawn · 4.2 (seam 1) | **tan seam** · game | the turned sky · `#958EA2` | 0.28–0.36 → **0.329** | 271 (69 %) · 0.057 | lavender (Lokum 04:00) + night green (Sevim 03:00) |
| CS07 | Sun 10 Oct 08:35 · 4.1 / 5.1 | **morning** · game | raking sun from the ESE, fig shade on the street · `#EDD3B0` | 0.50–0.60 → **0.581** | 244 (71 %) · 0.071 | — |
| CS08 | Tue 12 Oct 18:56 · 7.1 (yedisi) | **gurup seam** · game | dusk sky, Belt of Venus · `#887B8C` | 0.32–0.42 → **0.399** | 277 (55 %) · 0.082 | rose (08:00) + blue (20:00); lokma fire |
| CS09 | Thu 14 Oct 00:05 · 10.1 (Hayri's patrol) | **midnight** · game | Hayri's green lantern · `#8AFFC8` | 0.14–0.19 → **0.169** | 25 (57 %) · 0.045 | night green (24:00) + rose (Cevdet's 08:00 door lamp); cold tube |
| CS10 | Fri 15 Oct 03:50 · 10.1 (first sahur) | night, sahur · poster 2.39 | kitchen windows · `#FFC27E` | 0.20–0.26 → **0.253** | 251 (41 %) · 0.094 | night green (Hayri's lantern); cold tube |
| CS11 | Thu 21 Oct 18:20 · day 16, first rain | evening, rain · game | overcast dome · `#6E7380` | 0.28–0.34 → **0.327** | 252 (64 %) · 0.112 | honey (his pool, apart from the dusk); cold tube |
| CS12 | Mon 25 Oct 18:34 · Meliha (shiver 3) | **gurup seam** · game | dusk sky + two hours · `#DFAB7F` | 0.38–0.45 → **0.396** | 276 (61 %) · 0.082 | white-gold (09:00) + vermilion (21:00) |
| CS13 | Sun 31 Oct 05:17 (EET) · 27.2 | night, clocks back · **belfry** | the moon, silver · `#809FD7` (ART `#B7C3D9`) | 0.25–0.31 → **0.287** | 265 (81 %) · 0.080 | — (the bus-stop bulb, sahur windows) |
| CS14 | Sat 13 Nov 19:10 · 39.3–39.5 (the putting-out) | evening · game | his lantern, closing · `#FFB347` | 0.13–0.18 → **0.169** | 40 (52 %) · 0.049 | honey (closing) + 7 door flames (lit 17:00, honey) + Feride's rose (06.00) and blue (20.00) wedding lamps |
| CS15 | Sun 14 Nov 07:00 · 40.6 (first sunrise) | dawn · **belfry** | the sun just over the ridge, behind · `#FFB27A` | 0.40–0.50 → **0.481** | 41 (72 %) · 0.098 | — |
| CS16 | 14 Nov 07:35 · 40.9 (the door) | **morning**, Bayram · game | the first sun, low, over the fig shade · `#FFD9B0` | 0.38–0.46 → **0.419** | 243 (51 %) · 0.062 | — (the blue door open) |

Sun and moon (pipeline/sky): CS03 +45.4° S; CS04 +1.8° az 261; CS07 +14.3° az 111; CS08 −4.6°; CS09 −57.5°, new moon;
CS13 −16.0°, moon 91 % at +48.8° az 266; CS14 −25.6°, new moon; CS15 +1.1° az 114; CS16 +6.9° az 120.

**One line of feeling and what the neighbours do:**

- **CS01** — *Between sleep and waking; everything waits, only his lantern is warm.* Cold-blue, one warm voice; CS02
  keeps the hour, goes darker (−0.086 L) and gives the key to his six lamps.
- **CS02** — *Between two doors, the house's and the bus's. Not yet.* One of the three dark troughs; CS03 then breaks
  into full noon (+0.48 L).
- **CS03** — *Hard short shadows; nobody can hide. Grief by day, in front of everyone.* The value peak of the whole
  strip (0.646), between two darker frames: the condolence day reads as exposure.
- **CS04** — *The doorways in the shade of the house to the west, the upper fronts gold; the first fire she strikes
  herself.* The first warm sky; mid value; between noon's white and the run's dark.
- **CS05** — *Footsteps, breath; the karaltı swallows the light. Evening is run.* Warm-dark (dom 57°) between CS04's
  gold and CS06's cool turned dawn.
- **CS06** — *A still shiver: two lights touch at the threshold, flour dust hangs in the air.* The first seam: the
  turned sky held down (sky ×0.45, wall 0.14), no electric light, only lavender and night green; hue jump from
  CS05's honey (57° → 271°).
- **CS07** — *Cool, clear, everyone at work: the hour for thinking.* Raking sun from the right, fig shadows across
  the street, fronts lit: bright (0.58) after the seam.
- **CS08** — *Funny and warm: hot oil, a crowd, two ice creams owed.* Second seam in lokma smoke: rose and blue under a
  mauve dusk; the most mixed frame (no band above 55 %).
- **CS09** — *The deepest hour: new moon, shutters shut; a dead man's round in her hand, a morning left burning at a
  door.* Hayri's green against Cevdet's rose; −0.23 L from CS08.
- **CS10** — *The town is lit from inside; a table is being laid in the dark.* The sahur constellation of kitchen
  windows; +0.08 L from the midnight.
- **CS11** — *Wet stone, lead-grey air; his hour no longer matches the dusk and nobody says so.* The greyest sky, the
  honey pool doubled in the wet street (the highest C99, 0.112).
- **CS12** — *Grave and saturated: the game's quietest moment.* Third seam, white-gold and vermilion on the landing
  among white cloths; +0.07 L, mauve against CS11's lead blue.
- **CS13** — *Uncanny and cold: sahur in the kitchens, below, her own eighteenth year.* The belfry's fixed camera: the
  bus stop and its bulb in the lower third, moonlit roofs, the coldest frame (81 % one blue).
- **CS14** — *Like a breath let out: the darkest, plainest frame; seven door flames where they belong, the wedding
  lamps away.* Hue turns from CS13's silver to honey; −0.12 L.
- **CS15** — *The first sun after forty days, from the belfry: roofs and the bus stop gold, shadows very long.* The
  same camera as CS13 (the rhyme: moon-cold at 05:17 on 31 Oct, sun-gold at 07:00 on 14 Nov); +0.31 L.
- **CS16** — *An ordinary morning, for the first time: the upper fronts in the sun, the street still cool.* The
  morning signature at its strongest (fig shade over the street, lit upper fronts); cooler than CS15 (dom 243 vs 41).

## 3. The arc

**As a curve (act means from `checks_v1.json`):**

| act | beats | mean L | mean C99 |
|---|---|---|---|
| P (arrival) | CS01–02 | **0.21** | 0.066 |
| I (Rahmi, Cevdet, Hayri) | CS03–09 | **0.41** | 0.070 |
| II (Ramazan) | CS10–12 | **0.33** | 0.096 |
| III (clocks back → putting-out) | CS13–14 | **0.23** | 0.064 |
| IV (the fortieth) | CS15–16 | **0.45** | 0.080 |

The game opens dark (0.21), opens out in the first week of days (0.41, the only act with full noon and morning),
settles into Ramazan's indoor-lit nights and rain (0.33, the most chromatic act because of the sahur windows and the
wet honey), drops into the coldest and darkest stretch (0.23: the clock-change dawn and the putting-out), and ends on
the brightest act (0.45) — **the sun is what the last act adds**, not colour: the last morning's C99 (0.080) is below
Ramazan's (0.096).

**In one paragraph.** The game is **coldest** at the clock-change dawn of 31 October (CS13, moonlight over a town that
has just set its clocks by hand, 81 % one blue, seen from the belfry). Its **darkest** moments are three equal troughs
— Son Tur (CS02, 0.167), Hayri's midnight (CS09, 0.169) and the putting-out (CS14, 0.169) — each kept by A-2 from
going lower: at 0.168 the midnight lost both of its light hues (§4). It is **never without warmth**: his honey
lantern is in the first frame; the **first warm sky** is the cover (CS04). The middle alternates the four faces so
the same street never repeats a feeling. The **seams** (CS06, CS08, CS12) are where two hour colours touch: they are
the peak of hue **variety** (CS08 has no band above 55 %), not of chroma (§6.2: under MECHANIC 4.3 a lavender pool
cannot out-saturate a honey one). The last act brings **the first sun the story allows**: from the belfry, the light
reaches the bus stop (CS15, the same frame that was moon-cold in CS13), and then an ordinary street with the sun on
its upper fronts and the door open (CS16).

**What v1 measures against the brief's wording.** "The last sunrise is the only full-chroma sky" does not hold: CS15's
C99 (0.098) is matched by the sahur (0.094) and passed by the rain (0.112). The strip's claim is the **sun**, not
chroma (§6.3).

## 4. The checks (measured; `checks_v1.json`, `judge/CS*_report.json`)

Strip check (`strip.py`, the judge kit's own `color.oklch` and `frame.hue_stats`):

| check (QUALITY_BAR) | rule | result |
|---|---|---|
| A-1 neighbours | no two adjacent beats share both key hue (dominant 30° band centres within 30°) and mean value (\|ΔL\| < 0.05) | **15 / 15 pass** on measured dominant hue and on declared key colour. Smallest ΔL: CS15–16 0.061 (hues 41 / 243), CS11–12 0.069, CS10–11 0.075, CS09–10 0.084, CS01–02 0.086. Same measured hue, passing on value only: **CS01–02** (250 / 247) and **CS10–11** (251 / 252); their declared keys differ (262 / 72, 68 / 269). A planted duplicate neighbour is caught (re-tested: ΔL 0, hue 250 / 250 → fail on both) |
| A-2 night (mean L < 0.35: 9 frames) | ≥ 2 light hues each ≥ 1.5 % of the frame, no 30° band > 85 % | **9 / 9 pass.** Thin: CS13 (warm 60–90 bin 1.8 %, blue 81 %), CS05 (band 0.846), CS09 (green 1.9 %, warm 1.8 %) |
| A-2 all frames | no 30° band > 85 % | **16 / 16** (CS05 0.846 by a hair; CS15 0.72 after the belfry's dome took the zenith key) |
| mean L in the beat's target | ART §5.4 ranges, narrowed per beat | **16 / 16** (CS06, CS09, CS10, CS12, CS14 targets re-set in v1; see §11) |

Judge kit `frame` tool on every frame (thresholds file unchanged): **5 / 16 pass outright** (CS01, CS08, CS10, CS12,
CS15). What fails, and why:
- **block-out faults, not colour:** dead bands (CS05, CS07, CS14, CS16: empty street tenths), detail share > 40 %
  (CS03, CS04, CS07: box edges), light-chroma ratio by day (CS03, CS07, CS16: no light regions given);
- **sky vs wall** (A-3, needs ≤ −0.04): CS02 +0.014, CS06 +0.036, CS11 +0.185, CS13 −0.004, CS14 −0.039 — a
  light-plots item;
- **the judge's night mean (0.20–0.26) applied to every frame under 0.35:** CS02, CS09, CS14 (0.167–0.169) are darker
  than that on purpose (the troughs); CS06 (a dawn seam, 0.329), CS11 (rain dusk, 0.327), CS13 (moonlit, 0.287) are
  not night by design. Not darkened or brightened to pass (§6.5).

## 5. The blind round

**Run on 2026-11-28 by the director's session: FAIL, 0 of 5** (noon 5/5, evening 5/5, midnight 1/5, morning 0/5; every answer and count in `previews/colour_script/blind/RESULT.md`). The dawn half of the day is read as its mirror in the dusk half by every viewer: the last morning as "late afternoon, 16:00–17:00", the first sunrise as "golden hour before sunset", 05:17 as "about 22:00". Phase 2 answers this with DIRECTOR_NOTES §18 (morning and evening are never mirror images). The text below was written before the run. **(Was: Not run.)** This session had no tool to start fresh agents. The round is prepared for the v1 frames:
`previews/colour_script/blind/RUN.md` (folder maker, verbatim message, key, scoring). The **v1 scoring is stricter**
(review finding): morning = 7 **and** 16 before 11:00 and neither called noon; evening = at least two of 4, 8, 12;
midnight = 9 placed later in the night than 5. Pass = ≥ 4 of 5. Neutral folder: `/tmp/v94fd7ca8` (numbers only; I
opened its strip). My guess, worth nothing until tested: noon, the dusk seams and the morning of 7 will be named;
16 may be read as late afternoon (low sun, shaded street); 9 against 5 is the hardest pair.

**Run 2026-11-28 (the recorder's line; the paragraph above was written before the run):** five Explore viewers on `/tmp/v94fd7ca8`, scored by `blind/RUN.md` §4 as written — **FAIL, 0 of 5 name the four faces** (pass = ≥ 4): noon 5/5, evening 5/5, midnight 1/5 (four of five do not place 9 later than 5), morning 0/5 (all five lead with late afternoon, 16:00–17:00, for 16; 2/5 if a bracketed morning alternative counts, and the total is still 0/5); answers in `previews/colour_script/blind/answers/V1–V5.txt`, every quoted clause, the unscored records and the conditions of the run in `previews/colour_script/blind/RESULT.md`.

## 6. Decisions for the director

1. **The night key is bluer than ART §5.2** (`#678CCF` dome, `#809FD7` moonlight, instead of `#8FA3C8` / `#B7C3D9`).
   With ART's key a moonlit lime wall at displayed L 0.20–0.25 has C 0.015–0.018, under the judge's 0.03, and 5 of 8
   night frames failed A-2 in v0. ☐ sign · ☐ keep ART's key and change A-2's chroma line for night frames.
2. **Seams are the peak of hue variety, not of chroma — and under MECHANIC 4.3 they cannot be.** On a lime wall at
   L 0.75 the pool chroma is: lavender 0.056, night green 0.087, rose 0.100, blue 0.061, white-gold 0.084 —
   against honey 0.135 and vermilion 0.161 (computed from the band hexes × 70 % over candle warm; even at 100 % band
   lavender is 0.081, green 0.115). v1 made CS06 as loud as the rule allows (sky ×0.45, no electric light, pools at the
   12× cap): C99 0.057, no higher than v0's 0.059. Options: (a) restate the arc (the seam = two hues touching, the most varied frame) — done in §3;
   (b) hold honey pools outside seams to ≤ 0.10 C on the wall (light-plots); (c) change band chroma in MECHANIC (not
   recommended). Recommendation: **(a) + (b)**.
3. **The last sunrise vs the noon and rain skies.** The finale's claim in v1 is the sun, not chroma (§3). If the
   director wants "the only full-chroma sky", the vista round must lower the noon zenith key and the light-plots
   package must hold the rain's honey reflection; not changed here.
4. **The vista draft's calendar and ridge differ from the canon** (VISTAS_DRAFT §5: death 27 Oct, kırkı 5 Dec; an
   850–1 050 m ridge 3.8 km away stands ≈ 12° above a town at 160 m; CANON: 1.05°). v1 uses **CANON's ridge in every
   frame** and names the near masses that cast the low-sun shadows; the vista draft's "toprak saattir" (the ridge's
   shadow withdrawing across the plain to the town at 08:19) is **not** used. One of the two must change; if the
   vista ridge wins, CS07 and CS16 must be re-lit (the street would be in the ridge's shadow until ≈ 08:30).
5. **The judge's night rule** applies mean 0.20–0.26 to any frame under 0.35, which fails a dawn seam, a rain dusk, a
   moonlit dawn and the three deliberate troughs. Proposal for QUALITY_BAR §12: the night band applies to frames whose
   sun is below −6° and whose sky is not turned, and the trough frames (≤ 3 per game) may go to 0.15.

## 7. What phase 2 needs

- **A beat id per scene**: re-cut to ≈ 30–40 beats; every scene document cites its beat id; the list in `canon.json`.
  Beats to add: the sleepwalker's night (5.2, ≈ 22:00, Cevdet's door lamp **rose**: removed from v1 for Hayri's
  midnight); each household's morning puzzle and evening action; the muvakkithane at noon (27.4); Feride's five
  wedding lamps at 17:00 on 13 Nov from the clock room (five bands at once); the kırkı's 04:20 drum and 05:30 bus;
  the credits at the open door (Bayram mid-morning, which v0 drew at 09:40 as "40.9"); the epilogue's two glasses.
- **The real spaces** of SAATLI §2 with their true facings (the kneading room, the clock room, the shop step, the
  landing, the bus stop at the top of the street, the Gurup Sekisi facing west, the tower at the square) — the
  block-out puts the stop and the tower at KF1's positions; the belfry frames fake the relation (§0, §10).
- **From the vista round**: the signed `VISTAS.md` keys, its calendar on the canon dates, the ridge settled (§6.4),
  the weather plan by date.
- **From flame-book / hour-look**: final pool sizes and wall targets (I used 0.75 / 0.85 L).
- **The blind round** on v1 before phase 2 frames are drawn.

## 8. Hand-over notes for the light-plots package (WP9)

- Expose every night frame on the **sky-lit wall only** (sun, moon, dome).
- At night keep the dome's light at `#678CCF` (or §6.1's choice) so moonlit walls carry C ≥ 0.03; keep the sky
  ≥ 0.04 L under the moonlit wall (five frames miss it, §4).
- **Low sun: shade only from named near masses on the sun's real line** (CANON's ridge shades nothing once the sun is
  up): the house up the hill to the west at gurup; the parapet's figs in the morning (at 07:35 on 14 Nov, sun +6.9°
  az 120, a 5.5 m canopy on the parapet shades the facades to ≈ 3 m; at 08:35 on 10 Oct, +14.3°, only the street).
- **Windows must stay chromatic**: at exposure × gain > ≈ 1 a warm window clips to white and stops counting as a
  light hue (CS10, CS13 failed A-2 until the window gain came down to 0.3–1.0).
- **Darkness is bounded by A-2**: below ≈ 0.17 mean L the light hues fall under 1.5 % of the frame.
- Dead street bands: the play path needs a light shape (a window's throw, a puddle, a door's spill) in the lower
  third of every night frame.

## 9. What I could not check

- The blind round (§5): run 2026-11-28, FAIL 0/5 (see §5 and `blind/RESULT.md`).
- Anything in the engine: Lumen, the engine's tone mapper and auto-exposure will move every number (grade parity is
  WP10); the thin margins (A-1 ΔL 0.061–0.086, CS05 band 0.846, CS13 warm bin 1.8 %) may not survive it. No PC round
  is needed for phase 1.
- Motes, glass emission at a readable size, fog and rain as volumes (only the lokma smoke is a volume).
- The people are cylinders and cones; the open blue door of CS16 is kept out of the fig shade but at 480 px it does
  not read as "catching the sun".
- The belfry frames use the block-out's street, shorter than SAATLI's (the stop ≈ 47 m from the camera instead of
  ≈ 113 m) and with an extension of boxes east of KF1's row.
- Phase 2 is not started.

## 10. Files and how to run (from `pipeline/`, `nice -n 10`, two threads, one render at a time)

| file | what |
|---|---|
| `previz/colour_script/beats.py` | the 16 beats: dates, faces, lights, targets, feelings, named casters, figs |
| `previz/colour_script/hourkeys.py` | VISTAS_DRAFT §4.2 north table as data; interpolation by true sun altitude; `pipeline/sky` call |
| `previz/colour_script/build.py` | Blender block-out and render (balance pass: light-group passes; `--final`: balance baked, OpenImageDenoise); cameras `game`, `poster`, `belfry` |
| `previz/colour_script/post.py` | light balance, exposure, painted far land and sky (`sky_gain`), letterbox, labels |
| `previz/colour_script/strip.py` | strip, value strip, frames sheet, checks and act means → `checks_v1.json` |
| `previz/colour_script/blind_prep.py` | the neutral blind folder |
| `previz/colour_script/exr.py` | EXR reader (copied from `previz/kf1/exr.py`) |

```
nice -n 10 /opt/sunturn/venv/bin/python -m previz.colour_script.build --samples 48          # balance passes (~4 min)
nice -n 10 /opt/sunturn/venv/bin/python -m previz.colour_script.post                        # solve the balance
nice -n 10 /opt/sunturn/venv/bin/python -m previz.colour_script.build --samples 64 --final  # denoised (~5 min)
nice -n 10 /opt/sunturn/venv/bin/python -m previz.colour_script.post --final
nice -n 10 /opt/sunturn/venv/bin/python -m previz.colour_script.strip
for i in $(seq -w 1 16); do python -m judge frame ../previews/colour_script/frames/CS$i.png --out ../previews/colour_script/judge/CS$i; done
```
EXRs live in `/tmp/sunturn-colour/exr/` (scratch; the run above remakes them).

## 11. v0 → v1 (the review, 2026-11-28)

- CS08 is now the yedisi seam (was CS09); **CS09 is Hayri's midnight patrol** (STORY 10.1, his hour 24:00) in place
  of the sleepwalker, whose story hour is ≈ 22:00 (5.2) and whose lamp v0 lit white-gold for an 08:00 flame (R7.1
  makes it rose). Cevdet's 08:00 door lamp burns **rose** in CS09.
- CS13 and CS15 share **the belfry camera** (STORY 27.2, 40.6): the stop and its bulb in the lower third. CS15 is
  07:00 (the chime after the 06:58 ridge sunrise), looking west with the sun behind; the v0 east-looking frame (80 %
  sky, a 3 px sun) is gone, and so is its invented south row of houses (SAATLI §2.1 has none).
- CS16 is **07:35** (40.6–40.9: sunrise 06:58, the chime, the bus, then the door), not 09:40.
- One terrain (§0); the 2004 tube lamps; no electric light at a seam.
- CS14 has the **seven** door flames (v0 had five) and two of Feride's wedding lamps (HOUSEHOLDS F1: rose 06.00 by
  the bakery, blue 20.00 from Cevdet's door).
- Value spread: CS02 0.194 → 0.167, CS10 kept ≈ 0.25, CS11 0.327, CS12 0.384 → 0.396, CS13 0.250 → 0.287, CS14
  0.190 → 0.169; act means in §3.
- Keys in §2 are the rendered colours.
- Blind scoring tightened before any answer (§5).
