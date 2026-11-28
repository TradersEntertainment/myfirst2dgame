# Kanon — tek tarih, tek saat, tek yaş / Canon — one date, one hour, one age

*Package `story-spine` (N-01 / N-4), 2026-11-27 night. Machine file: `docs/design/canon.json`. Checker:
`pipeline/story/canon_check.py` (tests: `pipeline/tests/test_canon.py`). Report of the last run:
`previews/story/canon_report.txt` (+ `.json`). Status: **signed by the director, 2026-11-28** (P-C1…P-C4; DIRECTOR_NOTES §14.3). The fix list below is open until each owner folds it in and the checker exits 0.
Revised 2026-11-28 after the adversarial review: households, titles, event-date and age rules added; act II starts with
Ramadan.*

## 1. Türkçe özet (sahibi için)

Oyun gerçek bir takvimde geçiyor: **Sabri Efendi Salı 5 Ekim 2004 akşamı 18.47'de, o günün gün batımında öldü**; Çarşamba
6 Ekim'de toprağa verildi; Lale cenazenin ertesi sabahı, **Perşembe 7 Ekim 05.17'de** geldi. Yas günlerini **defin
gününden** sayıyoruz (6 Ekim = 1. gün). Ancak böyle sayınca imzalı iki tarih birlikte tutuyor: varış cenazenin ertesi
sabahı, **kırkı da Pazar 14 Kasım, Ramazan Bayramı'nın ilk sabahı**. Bu sayımla üçü 8 Ekim, yedisi 12 Ekim, arife
(39. gün) Cumartesi 13 Kasım. Ramazan 15 Ekim Cuma başladı; saatler **31 Ekim gecesi 02.00'de 01.00'e** geri alındı (sabah
04.00'te değil). Gün batımı kırk günde 18.44'ten 16.58'e iner; dedenin feneri hep 18.47'de kalır. Oyunun ilk gün doğumu
14 Kasım'da sırtın üstünden 06.58'dir (dedenin kurşun kalemi de bunu yazıyor). Lale'nin dönüş bileti tek:
**"Paz 23.45 / 17"**. Her hanenin rakamı, saatleri ve unvanı da kanondadır (Sabri Efendi, Rahmi Usta, Cevdet Bey,
Bekçi Hayri, Terzi Meliha, Tütüncü İsmail, Saniye Ebe, Nebahat Hanım). Denetleyici 93 belgede **64 açık çelişki** buldu
(kendi sınavında 18 yanlışın 18'ini yakalıyor, 18 doğru satırın hiçbirine ses etmiyor); en önemlileri: ilk karenin göğü 2026 için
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
| Acts | P 7 Oct · I Taziye days 2–9 (7–14 Oct) · II Ramazan 10–25 (15–30 Oct; the act begins with the real Ramadan) · III Saatler Geri 25–39 (night 30/31 Oct – Sat 13 Nov) · IV Kırkı 40 (Sun 14 Nov) | `canon.json` acts |
| Ramadan 2004 | 1 Ramazan Fri 15 Oct (new moon 14 Oct 06:00 local); first sahur night 14/15 Oct; Kadir night 9 Nov; **arife Sat 13 Nov** (last sahur before dawn, last iftar ≈ 16:59); **Bayram Sun 14 Nov** (new moon 12 Nov 17:00) | research [S] + pipeline/sky new moons |
| Clock change | **Sun 31 Oct 2004, 02:00 EEST → 01:00 EET** (01:00–02:00 happens twice) | IANA tzdata; pipeline/sky timescale |
| Sun (sea horizon / over the ridge / sunset) | 7 Oct 07:12 / 07:18 / 18:44 · 12 Oct 07:16 / 07:23 / 18:36 · 15 Oct 07:19 / 07:26 / 18:32 · 30 Oct 07:35 / 07:41 / 18:12 · 31 Oct 06:36 / 06:42 / 17:11 · 13 Nov 06:50 / 06:57 / 16:59 · **14 Nov 06:51 / 06:58 / 16:58** | pipeline/sky; the ridge height 1.05° is **fitted** to his pencil's 06.58, so the 14 Nov ridge sunrise agrees by construction (§5) |
| True noon | 12:58 (7 Oct) → 11:54 (after 31 Oct); the öğle ezan follows it by a few minutes, **never "at 12:58"** | sky |
| The lantern | 18:47; *Akşamlar*'s last five lines (18.53, 18.52, 18.50, 18.49, 18.47) are the sunsets of 1–5 Oct within 1 min (his eye) | sky: 18:53, 18:51, 18:50, 18:48, 18:47 |
| Moon at P (7 Oct 05:17) | **44 % waning (last quarter 6 Oct), 57° high in the east**; Venus (−3.9) low in the east. **Not** "an old moon low in the east" | sky |
| Moon in the story | new 14 Oct · full + **total eclipse 28 Oct ≈ 06:00** (low over the sea) · new 12 Nov · no moon at the finale's dawn; Venus, Jupiter and Mars together in the ESE before sunrise on 14 Nov | sky |
| 1991 | the stub *Saatli–İzmir 05.30, 23.06.1991* (a Sunday); the sun −3.7° at 05:30: day breaking, as he wound | sky |
| Tickets (**P-C2**) | return **"İstanbul — Paz 23.45 / 17"** (Sun 10 Oct, from the İzmir otogar; ink on her hand and the ticket agree); the Sunday dolmuş 19:30; the daily 05:30 İzmir bus | LALE.md v2 wins over NOTEBOOK/STORY "22.00" |
| Ages in 2004 | Sabri 82 (b. 1922; at sea 1946–52) · Lale 31 (b. 1973, before 23 June; 7 in 1980, 18 on 23 Jun 1991) · Feride 1953–1980 (27) · Rahmi 58 · Cevdet 61 · Elif 23 · Hayri 71 (bekçi from 1952) · Hilmi 78 (station 1957–1987) · Meliha 51 · İsmail 52 · Saniye 79 · Nebahat 74 · Kevser 85 (5 in 1924) | HOUSEHOLDS; arithmetic checked |
| Spans | 51 cards 1953–2003 · 52 years Hayri–Sabri · the pole 1972–2004 (32 y) · the double kneading 1971–2004 (33 y) · Sevim 7 months (Mar–Oct) · 42 turns · the lantern 1 h 49 min after the 16:58 sunset of 14 Nov (1 h 48 after 13 Nov's 16:59) | checked |
| Year on screen | 2004, **never shown**; the town has electricity; not "some decades ago" (**P-C3**) | DIRECTOR_NOTES §7, §13 |
| Small facts | candle-tortoises "derler ki", no Sadabad; tile Kütahya, not İznik; Nebahat is "the postman's widow" (**P-C4**) | editor items 24, 36; his Book |

## 2b. Households: numeral, hours, the one form of the name

| # | Household | Morning / evening | Name as written | Version 1 |
|---|---|---|---|---|
| 4 | Rahmi | 04:00 / 16:00 | **Rahmi Usta** | core (slice) |
| 8 | Cevdet | 08:00 / 20:00 | **Cevdet Bey** | core |
| 12 | Hayri | 12:00 / 00:00 | **Bekçi Hayri** (no suffix title) | core |
| 6 | Hilmi & Fatma | 06:00 / 18:00 | **Hilmi Bey**, **Fatma Hanım** | stretch 1 |
| 9 | Meliha | 09:00 / 21:00 | **Terzi Meliha** (no suffix title) | core |
| 2 | İsmail | 14:00 / 02:00 | **Tütüncü İsmail** (no suffix title) | core |
| 1 | Saniye | 13:00 / 01:00 | **Saniye Ebe** | stretch 2 |
| 7 | Nebahat | 07:00 / 19:00 | **Nebahat Hanım** | core (built in M3 with Rahmi) |
| 5 | Lale | 05:17 / 17:17 | Lale | the finale |
| 3 · 10 · 11 | Kemal · Kevser · Selahattin & Gülten | 15:00/03:00 · 10:00/22:00 · 11:00/23:00 | Kemal Bey · Kevser Hanım · Kahveci Selahattin | dark |
| — | the dead | — | **Sabri Efendi** (never "Usta", "Bey", "Dede" as a name) | — |

**The baker's two hours are intended, not a slip** (canon `households.rahmi._hour_note`): the *Kule Saati* page says
*"Fırıncı dörtte kalkar"* (the town's hour, numeral 4); his own page says *"Rahmi üçte kalkar. Sevim de üçte
kalkardı."* He still rises at Sevim's three. After the reunion he rises at four, the town's hour, and the bread comes at
07:40. STORY_REVIEW §3 carries it as a setup and its payoff.

## 3. Proposals the director signs

| # | Proposal | ☐ |
|---|---|---|
| P-C1 | Count from the burial (6 Oct = day 1); P is day 2; every "day N" in the signed files is re-labelled by the table above (fix list rows 3–8). | ☑ signed (director, 2026-11-28; DIRECTOR_NOTES §14.3) |
| P-C2 | One return ticket: "İstanbul — Paz 23.45 / 17". | ☑ signed (director, 2026-11-28; DIRECTOR_NOTES §14.3) |
| P-C3 | DIRECTION_V2 §3's "some decades ago … oil lamps, gas lamps" becomes "autumn 2004, never shown; electricity; the lantern is his habit". | ☑ signed (director, 2026-11-28; DIRECTOR_NOTES §14.3) |
| P-C4 | Nebahat: the postman's widow, everywhere. | ☑ signed (director, 2026-11-28; DIRECTOR_NOTES §14.3) |

## 4. Fix list (what the checker found tonight, with the owner of each fix)

Run (2026-11-28): `/opt/sunturn/venv/bin/python pipeline/story/canon_check.py` → **93 files, 64 errors, 6 warnings, 41 in
superseded files, exit 1, 12–14 s** (the six new errors are the vista round's kırkı 5 Dec, death 27 Oct and clock change
1 Nov, now read as event dates; the superseded count grew with the new title, household and event rules). The full list with line numbers is `previews/story/canon_report.txt`. Grouped:

| # | Owner | Where | Fix |
|---|---|---|---|
| 1 | KF1 artist (round 2) | `previews/kf1/PASSES.md` pass 11 | sky rendered for **2026-10-05**: re-render for 2004-10-07 05:17 (moon 44 % high in the east, outside a north-facing frame; Venus low east) |
| 2 | **vista round** | `docs/design/vistas/VISTAS_DRAFT.md` (§calendar table, l. 148, 538–553, 638, 692), `research_the-real-land.md` l. 35–37, `research_painters-craft.md` l. 305; `previews/vistas/sky/MOMENTS.md`, `study_b_kirk_5dec.jpg` | a **different calendar** (death 27 Oct, arrival 29 Oct, kırkı 5 Dec, full/eclipsed moon at P): every sky moment and the "kırk" study must be redone on the canon dates before the vistas are signed |
| 3 | lead designer | `SAATLI.md` §1 calendar table (l. 104–106) and sun table (l. 111–116) | **re-label the day numbers only; the dates are the real calendar's and never move** (Taziye 7–14 Oct = days 2–9; Ramazan 15–30 Oct = days 10–25); civil-dawn column is 5–10 min late (06:52 → 06:45 etc.; sunrise and sunset columns agree). l. 96 states the other count as a hypothesis (listed as a warning) |
| 4 | lead designer | `SAATLI.md` l. 100, R19 l. 430; `SLICE_V3.md` l. 184; `STORY_V3.md` 27.1 | clock change 02:00 → 01:00; "the double 01:00" |
| 5 | lead designer | `SAATLI.md` §5 l. 537; `STORY_V3.md` P heading l. 152 | P is "the morning after the funeral" (day 2), not "the third day" |
| 6 | lead designer | `STORY_V3.md` "Day 39 · Friday 12 November" (l. 249), "Day 40 · … Saturday 13 November" (l. 267) | day 39 = Sat 13 Nov (arife), day 40 = Sun 14 Nov (Bayram) |
| 7 | lead designer | `STORY_V3.md` 40.1 (l. 268); epilogue "last iftar … (if arife)" (l. 302); 10.1 drum (l. 213) | no drum on Bayram morning; the last iftar is day 39; the first drum is night 9 (STORY_REVIEW P-6…P-8) |
| 8 | lead designer + narrative | `STORY_V3.md` 6.1 (l. 199) and fates table (l. 332); `NOTEBOOK.md` l. 27 | ticket Paz 23.45 / 17 |
| 9 | lead designer | `docs/chapters/P_saatli.md` l. 304 ("getting on it"); l. 40 ("about 21° below": it is 23°) | P ends with her not getting on (SAATLI §4.7); sun −23° |
| 10 | director | `DIRECTION_V2.md` l. 100–101 (decades ago, oil lamps), l. 122 (Sadabad), l. 187 (İznik) | P-C3; "derler ki"; Kütahya |
| 11 | director | `DIRECTOR_NOTES.md` §11 l. 197 | "late-October 05:15 … an old moon low in the east" → "7 Oct 05:17: a half moon high in the east, Venus low" |
| 12 | lead designer | `HOUSEHOLDS.md` l. 572 | "the post-office clerk's widow" → "the postman's widow" (warn) |
| 12b | lead designer | `STORY_V3.md` l. 267 heading | "the fortieth (Saturday 13 November … [?])": the hypothesis goes; day 40 = Sun 14 Nov (warning; the heading rule already lists it as an error) |
| 13 | superseded (no action unless reused) | `SAATLI_DRAFT.md`, `entry_A…D` | the 12:58 öğle ezan (entry A l. 182, draft l. 199), the bus-boarding P ending, the old day labels: fold the fixes in only if text is reused |
| — | outside the scan, seen by hand | `docs/GAME_BIBLE.md`, `docs/quality/narrative-localisation.md` N1 | GAME_BIBLE still carries Sadabad/İznik in its list of DIRECTION_V2 leftovers (correctly flagged there); N1 names "üçü, yedisi" as acts (STORY_REVIEW P-14) |

**Zero contradictions** is reached when rows 1–12 are folded in by their owners; the checker then exits 0 (the
superseded rows never fail the run). Tolerances: sun ±2 min against `pipeline/sky` (itself ≤ 2 min against JPL
Horizons), ±3 min warning / > 5 min error for tables, ages ±1 year where the birthday is unknown.

## 5. How the checker works, and its limits

It recomputes every canon fact with `pipeline/sky` and the standard library (weekdays; the count rule; Ramadan and
Bayram against the computed new moons; the clock change against tzdata; sunrise, ridge sunrise, sunset, noon; the moon
at P and at the finale's dawn; ages; spans; every household's numeral against its hours), then reads every `.md` in
`docs/design` and `docs/chapters`, `previews/kf1/PASSES.md` and the JSON in `Sunturn/Content/Sunturn/Data` line by line:

- weekday + date pairs, and "day N" + date pairs. A row that names a real calendar state (Taziye, Ramazan, Saatler
  Geri, Kırkı, Bayram, arife) is only ever offered a **re-label** of its day numbers, never a moved date;
- **event dates**: any date (12 Nov, 12 Kasım, 2004-11-12, 12.11.2004, a range "4–5 October") that a keyword speaks of
  (died / öldü / death; Ramazan began / ilk oruç; Ramazan; Bayram (not Cumhuriyet or Kurban); kırkı / fortieth / day
  40; arife; clocks go back / saatler geri / clock change) is compared with the canon event. "Speaks of" = the first
  date after the keyword in its clause with no other event keyword or closing bracket between, else a date directly
  before it with only punctuation or "(day N," between. A clause that states a hypothesis ("if", "[?]") is a warning;
- **households**: every `## N · Name … HH:MM / HH:MM` header and `person x: numeral N, M hh:mm, E hh:mm` line against
  §2b; `**Who.** NN` under a dossier header against the person's birth year;
- **titles**: `<Name> Usta / Bey / Efendi / Hanım / Amca / Ebe / Abla / Teyze / Dede / Dayı / Ağa` whenever it is not the
  canon form (a line that discusses the name, quoting the wrong form beside the right one, is exempt);
- **ages**: `<Name>, NN`, `<Name> (NN)`, `<Name> is / was NN`, `<Name> … NN yaşında` and the same in Turkish words
  (*otuz bir yaşında*); a year written beside the age ("18 in 1991") is honoured, otherwise 2004 or an age the canon
  names for another year (Lale's 7 and 18). `<Name> is NN` with NN ≤ 12 or beside "numeral / dial" is read as a numeral;
- the SAATLI sun table, ticket times, the clock-change hour, the noon ezan, the prologue's date and ending, sky dates,
  the year, Sadabad and İznik.

`--self-test` plants **18 faults** — the review's ten (a wrong Ramazan start, a wrong kırkı, a wrong death date, a
wrong fortieth, a wrong Bayram in ISO form, a wrong clock change, Lale 29, Sabri 80, Rahmi's hours wrong in a header and
in a person line, "Sabri Usta") plus a wrong weekday, a wrong arife, a Turkish *yaşında* age, a dossier age, "Meliha
Hanım", and in the canon itself a wrong weekday (Ramadan start "Saturday") and a wrong age (Cevdet 66) — and must catch
each one on its own line by the right kind; **18 correct control lines** must produce nothing. It does both.

**Limits, said plainly.** It reads patterns, not meaning: a date written as "the Thursday after the funeral" is not
checked; an event named without one of the keywords above is not checked; English and Turkish only.
**The 06:58 ridge sunrise agrees by construction**: the ridge height (1.05°) was fitted to his pencil, so the
`kirk_visible_sunrise` fact proves only that one ridge serves every date (it also gives 06:57 on 13 Nov and 07:18 on
7 Oct). It is marked *fitted*; re-check it against the vista team's measured L4 ridge profile when VISTAS is signed.
`docs/GAME_BIBLE.md` and `docs/quality/` are outside the brief's scan list.
