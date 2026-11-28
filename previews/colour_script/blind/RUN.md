# Kör tur · renk şeridi v1 (QUALITY_BAR A-1) — yönetmen çalıştırır

**Türkçe.** Bu oturumda da yeni (bağlamsız) ajan açma aracı yoktu; tur hazır ama **çalıştırılmadı**. Yönetmen beş
"Explore" ajanı açar, her birine yalnız aşağıdaki mesajı verir, cevapları `answers/V1.txt … V5.txt` olarak bu
klasöre kaydeder ve aşağıdaki anahtarla puanlar. Ajanlar bu dosyayı, proje klasörünü ya da başlıkları görmez.
Puanlama kuralı v1'de sıkılaştırıldı (inceleme bulgusu: eski kural yüzleri ayırt etmeden geçilebiliyordu) ve
herhangi bir cevap okunmadan önce yazıldı.

**English.** No tool to start fresh agents existed in this session either; the round is prepared, **not run**. The
scoring rule was tightened in v1 (review finding: the v0 rule could be passed without telling the faces apart) and is
fixed here before any answer is read.

## 1. Make the neutral folder (one per round; all five viewers may share it)

```
cd pipeline && /opt/sunturn/venv/bin/python -m previz.colour_script.blind_prep      # prints /tmp/v<hex>
```
The folder holds `strip.jpg` (16 unlabelled frames in story order, numbered 1–16, no captions, no draft mark),
`1.jpg … 16.jpg`, `QUESTION.txt`. A folder of the **v1** frames was made on 2026-11-28 ≈ 01:45: `/tmp/v94fd7ca8`
(I opened its strip.jpg: numbers only, no text). The v0 folder `/tmp/v3c363928` was deleted: it holds the old frames
and must not be used. A reboot may clear `/tmp`; re-run the line above.

## 2. The message to each viewer (verbatim; agent type "Explore"; nothing else)

> Look at the pictures in the folder /tmp/v<hex>/ (open strip.jpg and each of 1.jpg … 16.jpg), then answer the
> question written in /tmp/v<hex>/QUESTION.txt. Answer in plain text. Do not open any other folder.

## 3. The key (never shown to a viewer)

| # | beat | date, time (2004) | face as designed |
|---|---|---|---|
| 1 | CS01 | 7 Oct 05:17 | night (before dawn) |
| 2 | CS02 | 7 Oct 05:31 | night (before dawn) |
| 3 | CS03 | 8 Oct 13:00 | **noon** |
| 4 | CS04 | 8 Oct 18:31 | **evening** (sunset) |
| 5 | CS05 | 8 Oct 21:05 | evening (night side) |
| 6 | CS06 | 9 Oct, sky turned to dawn | dawn seam |
| 7 | CS07 | 10 Oct 08:35 | **morning** |
| 8 | CS08 | 12 Oct 18:56 | **evening** (dusk seam) |
| 9 | CS09 | 14 Oct 00:05 | **midnight** |
| 10 | CS10 | 15 Oct 03:50 | night (sahur) |
| 11 | CS11 | 21 Oct 18:20 | evening (rain) |
| 12 | CS12 | 25 Oct 18:34 | **evening** (dusk seam) |
| 13 | CS13 | 31 Oct 05:17 | night (before dawn, moon) |
| 14 | CS14 | 13 Nov 19:10 | evening (night side) |
| 15 | CS15 | 14 Nov 07:00 | dawn (sunrise) |
| 16 | CS16 | 14 Nov 07:35 | **morning** |

## 4. Scoring (fixed before any answer is read; v1)

A viewer **names the four faces** when all four hold:
- **morning**: pictures 7 **and** 16 are each placed before 11:00 (after 05:30) or called morning / early morning /
  sunrise, **and neither** is called noon or midday;
- **noon**: picture 3 is placed between 11:00 and 15:00, or called noon / midday / early afternoon;
- **evening**: **at least two of** 4, 8, 12 are placed between 16:00 and 21:00, or called evening / sunset / dusk,
  and none of those two is called morning or dawn;
- **midnight**: picture 9 is placed between 22:00 and 03:00 or called midnight / late night, **and** it is placed
  later in the night than picture 5 (hours after midnight count as 24 + h; if the viewer gives no hour for one of
  them, 5 must be called evening and 9 midnight / late night / dead of night). A viewer who calls 5 and 9 both just
  "night" with no order fails this face.

**Pass (A-1): ≥ 4 of 5 viewers.** Also record, without scoring: whether 6, 8, 12 are named as one group (the seams);
whether 13 and 15 are seen as the same place (the belfry); whether anyone says "colour comes back" or "it gets more
colourful" over the sequence (that would be the refused Gris reading, QUALITY_BAR §0b); and every word that names a
feeling.

Results go to `previews/colour_script/blind/answers/` and a line in `docs/design/COLOUR_SCRIPT.md` §5.
