# Kanon — tek tarih, tek saat, tek yaş / Canon — one date, one hour, one age

*Package `story-spine` (N-01 / N-4), 2026-11-27 night. Machine file: `docs/design/canon.json`. Checker:
`pipeline/story/canon_check.py` (tests: `pipeline/tests/test_canon.py`). Report of tonight's run:
`previews/story/canon_report.txt` (+ `.json`). Status: **proposed**; P-C1…P-C4 below need the director's signature.*

## 1. Türkçe özet (sahibi için)

Oyun gerçek bir takvimde geçiyor: **Sabri Efendi Salı 5 Ekim 2004 akşamı 18.47'de, o günün gün batımında öldü**; Çarşamba
6 Ekim'de toprağa verildi; Lale cenazenin ertesi sabahı, **Perşembe 7 Ekim 05.17'de** geldi. Yas günlerini **defin
gününden** sayıyoruz (6 Ekim = 1. gün). Ancak böyle sayınca imzalı iki tarih birlikte tutuyor: varış cenazenin ertesi
sabahı, **kırkı da Pazar 14 Kasım, Ramazan Bayramı'nın ilk sabahı**. Bu sayımla üçü 8 Ekim, yedisi 12 Ekim, arife
(39. gün) Cumartesi 13 Kasım. Ramazan 15 Ekim Cuma başladı; saatler **31 Ekim gecesi 02.00'de 01.00'e** geri alındı (sabah
04.00'te değil). Gün batımı kırk günde 18.44'ten 16.58'e iner; dedenin feneri hep 18.47'de kalır. Oyunun ilk gün doğumu
14 Kasım'da sırtın üstünden 06.58'dir (dedenin kurşun kalemi de bunu yazıyor). Lale'nin dönüş bileti tek:
**"Paz 23.45 / 17"**. Denetleyici bu gece 93 belgede **58 açık çelişki** buldu; en önemlileri: ilk karenin göğü 2026 için
hesaplanmış; manzara ekibi bambaşka bir takvim kullanıyor (ölüm 27 Ekim, kırkı 5 Aralık); belgeler girişe "üçüncü gün"
diyor; saat değişimi yanlış saatte; dönüş bileti iki farklı saat; girişin sonu bir belgede otobüse biniyor.

## 2. The canon in one table

| Thing | Canon | How it is known |
|---|---|---|
| Death | **Tue 5 Oct 2004, 18:47** — the sunset of that day; his lantern keeps it | sky: sunset 18:47 at 38.45° N 27.35° E |
| Burial | Wed 6 Oct 2004, after the noon prayer | "the morning after the funeral" (DIRECTOR_NOTES §13) |
| Count of the days (**P-C1**) | **from the burial: day N = 5 Oct + N** (6 Oct = day 1) | the only count where arrival = 7 Oct and kırkı = 14 Nov both hold |
| P (arrival) | **Thu 7 Oct, 05:17, day 2** — "the morning after the funeral", not "the third day" | |
| Observances | üçü Fri 8 Oct (3) · yedisi Tue 12 Oct (7) · **kırkı Sun 14 Nov (40) = Bayram morning** | count rule; faith-and-mourning confirms the custom |
| Acts | P 7 Oct · I Taziye days 2–10 (7–15 Oct) · II Ramazan 11–25 (16–30 Oct) · III Saatler Geri 25–39 (night 30/31 Oct – Sat 13 Nov) · IV Kırkı 40 (Sun 14 Nov) | `canon.json` acts |
| Ramadan 2004 | 1 Ramazan Fri 15 Oct (new moon 14 Oct 06:00 local); first sahur night 14/15 Oct; Kadir night 9 Nov; **arife Sat 13 Nov** (last sahur before dawn, last iftar ≈ 16:59); **Bayram Sun 14 Nov** (new moon 12 Nov 17:00) | research [S] + pipeline/sky new moons |
| Clock change | **Sun 31 Oct 2004, 02:00 EEST → 01:00 EET** (01:00–02:00 happens twice) | IANA tzdata; pipeline/sky timescale |
| Sun (sea horizon / over the ridge / sunset) | 7 Oct 07:12 / 07:18 / 18:44 · 12 Oct 07:16 / 07:23 / 18:36 · 15 Oct 07:19 / 07:26 / 18:32 · 30 Oct 07:35 / 07:41 / 18:12 · 31 Oct 06:36 / 06:42 / 17:11 · 13 Nov 06:50 / 06:57 / 16:59 · **14 Nov 06:51 / 06:58 / 16:58** | pipeline/sky; the ridge is 1.05° high (his pencil 06.58) |
| True noon | 12:58 (7 Oct) → 11:54 (after 31 Oct); the öğle ezan follows it by a few minutes, **never "at 12:58"** | sky |
| The lantern | 18:47; *Akşamlar*'s last five lines (18.53, 18.52, 18.50, 18.49, 18.47) are the sunsets of 1–5 Oct within 1 min (his eye) | sky: 18:53, 18:51, 18:50, 18:48, 18:47 |
| Moon at P (7 Oct 05:17) | **44 % waning (last quarter 6 Oct), 57° high in the east**; Venus (−3.9) low in the east. **Not** "an old moon low in the east" | sky |
| Moon in the story | new 14 Oct · full + **total eclipse 28 Oct ≈ 06:00** (low over the sea) · new 12 Nov · no moon at the finale's dawn; Venus, Jupiter and Mars together in the ESE before sunrise on 14 Nov | sky |
| 1991 | the stub *Saatli–İzmir 05.30, 23.06.1991* (a Sunday); the sun −3.7° at 05:30: day breaking, as he wound | sky |
| Tickets (**P-C2**) | return **"İstanbul — Paz 23.45 / 17"** (Sun 10 Oct, from the İzmir otogar; ink on her hand and the ticket agree); the Sunday dolmuş 19:30; the daily 05:30 İzmir bus | LALE.md v2 wins over NOTEBOOK/STORY "22.00" |
| Ages in 2004 | Sabri 82 (b. 1922; at sea 1946–52) · Lale 31 (b. 1973, before 23 June; 7 in 1980, 18 on 23 Jun 1991) · Feride 1953–1980 (27) · Rahmi 58 · Cevdet 61 · Elif 23 · Hayri 71 (bekçi from 1952) · Hilmi 78 (station 1957–1987) · Meliha 51 · İsmail 52 · Saniye 79 · Nebahat 74 · Kevser 85 (5 in 1924) | HOUSEHOLDS; arithmetic checked |
| Spans | 51 cards 1953–2003 · 52 years Hayri–Sabri · the pole 1972–2004 (32 y) · the double kneading 1971–2004 (33 y) · Sevim 7 months (Mar–Oct) · 42 turns · the lantern 1 h 48 min after the sunset of 14 Nov | checked |
| Year on screen | 2004, **never shown**; the town has electricity; not "some decades ago" (**P-C3**) | DIRECTOR_NOTES §7, §13 |
| Small facts | candle-tortoises "derler ki", no Sadabad; tile Kütahya, not İznik; Nebahat is "the postman's widow" (**P-C4**) | editor items 24, 36; his Book |

## 3. Proposals the director signs

| # | Proposal | ☐ |
|---|---|---|
| P-C1 | Count from the burial (6 Oct = day 1); P is day 2; every "day N" in the signed files is re-labelled by the table above (fix list rows 3–8). | ☐ signed ☐ rejected |
| P-C2 | One return ticket: "İstanbul — Paz 23.45 / 17". | ☐ signed ☐ rejected |
| P-C3 | DIRECTION_V2 §3's "some decades ago … oil lamps, gas lamps" becomes "autumn 2004, never shown; electricity; the lantern is his habit". | ☐ signed ☐ rejected |
| P-C4 | Nebahat: the postman's widow, everywhere. | ☐ signed ☐ rejected |

## 4. Fix list (what the checker found tonight, with the owner of each fix)

Run: `/opt/sunturn/venv/bin/python pipeline/story/canon_check.py` → **93 files (other agents are adding files tonight), 58
errors, 4 warnings, 21 in superseded files, exit 1, 7–9 s.** The full list with line numbers is `previews/story/canon_report.txt`. Grouped:

| # | Owner | Where | Fix |
|---|---|---|---|
| 1 | KF1 artist (round 2) | `previews/kf1/PASSES.md` pass 11 | sky rendered for **2026-10-05**: re-render for 2004-10-07 05:17 (moon 44 % high in the east, outside a north-facing frame; Venus low east) |
| 2 | **vista round** | `docs/design/vistas/VISTAS_DRAFT.md` (§calendar table, l. 148, 538–553, 638, 692), `research_the-real-land.md` l. 35–37, `research_painters-craft.md` l. 305; `previews/vistas/sky/MOMENTS.md`, `study_b_kirk_5dec.jpg` | a **different calendar** (death 27 Oct, arrival 29 Oct, kırkı 5 Dec, full/eclipsed moon at P): every sky moment and the "kırk" study must be redone on the canon dates before the vistas are signed |
| 3 | lead designer | `SAATLI.md` §1 calendar table (l. 104–106) and sun table (l. 111–116) | day labels by P-C1; civil-dawn column is 5–10 min late (06:52 → 06:45 etc.; sunrise and sunset columns agree) |
| 4 | lead designer | `SAATLI.md` l. 100, R19 l. 430; `SLICE_V3.md` l. 184; `STORY_V3.md` 27.1 | clock change 02:00 → 01:00; "the double 01:00" |
| 5 | lead designer | `SAATLI.md` §5 l. 537; `STORY_V3.md` P heading l. 152 | P is "the morning after the funeral" (day 2), not "the third day" |
| 6 | lead designer | `STORY_V3.md` "Day 39 · Friday 12 November" (l. 249), "Day 40 · … Saturday 13 November" (l. 267) | day 39 = Sat 13 Nov (arife), day 40 = Sun 14 Nov (Bayram) |
| 7 | lead designer | `STORY_V3.md` 40.1 (l. 268); epilogue "last iftar … (if arife)" (l. 302); 10.1 drum (l. 213) | no drum on Bayram morning; the last iftar is day 39; the first drum is night 9 (STORY_REVIEW P-6…P-8) |
| 8 | lead designer + narrative | `STORY_V3.md` 6.1 (l. 199) and fates table (l. 332); `NOTEBOOK.md` l. 27 | ticket Paz 23.45 / 17 |
| 9 | lead designer | `docs/chapters/P_saatli.md` l. 304 ("getting on it"); l. 40 ("about 21° below": it is 23°) | P ends with her not getting on (SAATLI §4.7); sun −23° |
| 10 | director | `DIRECTION_V2.md` l. 100–101 (decades ago, oil lamps), l. 122 (Sadabad), l. 187 (İznik) | P-C3; "derler ki"; Kütahya |
| 11 | director | `DIRECTOR_NOTES.md` §11 l. 197 | "late-October 05:15 … an old moon low in the east" → "7 Oct 05:17: a half moon high in the east, Venus low" |
| 12 | lead designer | `HOUSEHOLDS.md` l. 572 | "the post-office clerk's widow" → "the postman's widow" (warn) |
| 13 | superseded (no action unless reused) | `SAATLI_DRAFT.md`, `entry_A…D` | the 12:58 öğle ezan (entry A l. 182, draft l. 199), the bus-boarding P ending, the old day labels: fold the fixes in only if text is reused |
| — | outside the scan, seen by hand | `docs/GAME_BIBLE.md`, `docs/quality/narrative-localisation.md` N1 | GAME_BIBLE still carries Sadabad/İznik in its list of DIRECTION_V2 leftovers (correctly flagged there); N1 names "üçü, yedisi" as acts (STORY_REVIEW P-14) |

**Zero contradictions** is reached when rows 1–12 are folded in by their owners; the checker then exits 0 (the
superseded rows never fail the run). Tolerances: sun ±2 min against `pipeline/sky` (itself ≤ 2 min against JPL
Horizons), ±3 min warning / > 5 min error for tables, ages ±1 year where the birthday is unknown.

## 5. How the checker works, and its limits

It recomputes every canon fact with `pipeline/sky` and the standard library (weekdays; the count rule; Ramadan and
Bayram against the computed new moons; the clock change against tzdata; sunrise, ridge sunrise, sunset, noon; the moon
at P and at the finale's dawn; ages; spans), then reads every `.md` in `docs/design` and `docs/chapters`,
`previews/kf1/PASSES.md` and the JSON in `Sunturn/Content/Sunturn/Data` line by line for weekday+date pairs, "day N"
+ date pairs, the SAATLI sun table, ticket times, the clock-change hour, the noon ezan, the prologue's date and
ending, sky dates, the year, Sadabad/İznik and ages. `--self-test` plants a wrong weekday and a wrong age (in a
document and in the canon) and must catch all of them; it does. **Limits:** it reads patterns, not meaning; a date
written in an unusual form ("the Thursday after the funeral") is not checked; English and Turkish month and weekday
names only; `docs/GAME_BIBLE.md` and `docs/quality/` are outside the brief's scan list.
