# Rapor · quality / colour-script — aşama 1 kapanışı (v1)

## Türkçe özet
1. Renk şeridi v1 hazır: 16 vuruş, 7 Ekim 05.17 → 14 Kasım 07.35; her kare gerçek güneş/ay ile, tek araziye (kanondaki 1,05°'lik sırt) bağlı.
2. İnceleme 14 bulgu getirdi: 12'si düzeltildi, 2'si kanıtla kısmen reddedildi (dikişler R7.1 renkleriyle en doygun kare olamaz; "en karanlık" tek kare değil, üç eşit dip).
3. Ölçülen kapılar: komşu kareler 15/15, gece kuralı 9/9 (CS13 ve CS14 artık geçiyor), 85 % bant kuralı 16/16, değer hedefi 16/16; yargı takımı 5/16 (kalanlar kaba blok hataları).
4. Kör izleyici turu yine çalıştırılamadı (bu oturumda yeni ajan açma aracı yok); v1 kareleriyle hazır, puanlama sıkılaştırıldı, yönetmen çalıştıracak.
5. Aşama 1'in bitmesi için iki şey kaldı: kör tur (≥ 4/5) ve yönetmenin imzası (§6'daki beş karar). PC turu gerekmiyor.

## What exists and where
- `docs/design/COLOUR_SCRIPT.md` (v1; Turkish summary first; §11 lists v0 → v1).
- `previews/colour_script/colour_script_strip_v1.jpg`, `colour_script_values_v1.jpg`, `colour_script_frames_v1.jpg`,
  `checks_v1.json`, `frames/CS01–CS16.{png,jpg,json}`, `judge/CS01–CS16_report.{json,jpg}`, `blind/RUN.md`.
  The v0 strip/values/frames/checks files were removed (they had been overwritten with v1 content under v0 names).
- Code: `pipeline/previz/colour_script/` (`beats.py`, `build.py`, `post.py`, `strip.py`, `blind_prep.py`, `hourkeys.py`, `exr.py`).
- Neutral blind folder for v1: `/tmp/v94fd7ca8` (the v0 folder `/tmp/v3c363928` was deleted).

## Beat list (v1)
CS01 7 Oct 05:17 arrival (night, L 0.253) · CS02 7 Oct 05:31 Son Tur (0.167) · CS03 8 Oct 13:00 mevlit, **noon** (0.646) ·
CS04 8 Oct 18:31 the cover, gurup (0.510) · CS05 8 Oct 21:05 the stair run, **evening** (0.204) · CS06 9 Oct turned-dawn
seam 1 (0.329) · CS07 10 Oct 08:35 **morning** (0.581) · CS08 12 Oct 18:56 yedisi seam (0.399) · CS09 14 Oct 00:05
Hayri's patrol, **midnight** (0.169) · CS10 15 Oct 03:50 first sahur (0.253) · CS11 21 Oct 18:20 first rain (0.327) ·
CS12 25 Oct 18:34 Meliha's seam (0.396) · CS13 31 Oct 05:17 clocks back, belfry (0.287) · CS14 13 Nov 19:10 the
putting-out (0.169) · CS15 14 Nov 07:00 first sunrise, belfry (0.481) · CS16 14 Nov 07:35 the open blue door, **morning** (0.419).

Arc as a curve (act means, L / C99): P 0.21 / 0.066 · I 0.41 / 0.070 · II 0.33 / 0.096 · III 0.23 / 0.064 · IV 0.45 / 0.080.
Coldest: CS13 (81 % one blue). Darkest: three equal troughs CS02, CS09, CS14 (0.167–0.169). Value peak: CS03 noon.

## Done-means, and how each was checked
| item | status | how checked |
|---|---|---|
| No two adjacent beats share key hue and mean value | **holds, 15 / 15** (measured and declared) | `strip.py` → `checks_v1.json`; smallest ΔL CS15–16 0.061; a planted duplicate neighbour re-tested and caught (ΔL 0, hue 250/250 → fail) |
| Every night frame ≥ 2 light hues each ≥ 1.5 %, no band > 85 % | **holds, 9 / 9** (also 16 / 16 for the 85 % rule on all frames) | `strip.py` with the judge kit's `hue_stats`; per-bin fractions re-measured with a separate script (CS13 warm bin 1.8 %, CS14 violet-blue 300 bin 2.4 %) |
| A blind viewer names the four faces ≥ 4/5 | **not run** | no tool in this session to start fresh agents; round prepared (`blind/RUN.md`, `/tmp/v94fd7ca8`) |
| The director signs phase 1 | **not yet** | §6 of COLOUR_SCRIPT.md has the five decisions |
| Frames marked "taslak renk şeridi", no LUT/filter, one tone curve | holds | looked at every frame and the three sheets after the last render |

## Findings, one line each
1. Blind gate not run — **still open**: no Agent tool here either; RUN.md updated for v1, new neutral folder `/tmp/v94fd7ca8` (strip opened: numbers only).
2. Night gate fails CS13, CS14 — **fixed**: CS13 sahur windows kept chromatic (window gain 1.0; it clipped to white at 2.5–8) and a stronger stop bulb → 2 hues, blue 81 %; CS14 got the seven door flames and Feride's rose and blue wedding lamps (HOUSEHOLDS F1) → 2 hues, 52 %.
3. CS08 lit an 08:00 lamp white-gold — **fixed**: the sleepwalker beat is replaced (see 14); Cevdet's 08:00 door lamp burns **rose** `#FFA8B8` in the new midnight frame CS09.
4. CS16 two hours late — **fixed**: 07:35, sun +6.9° az 120; upper fronts lit over fig shade; L 0.419 vs noon 0.646. The "street in the land's shadow" part is **rejected**: on CANON's 1.05° ridge nothing is in the ridge's shadow at 07:35; the shade comes from the parapet's figs (SAATLI §2.1).
5. CS07 / CS15 assume two ridges — **fixed**: one terrain (CANON's 1.05°) for all frames; the invented 300 m caster removed; CS04's shadow is the house up the hill to the west (SAATLI §2.4), CS07/CS16's is the parapet's figs; the vista-ridge conflict stays logged in §6.4 with what would change.
6. "CS16 is the brightest frame" false — **fixed**: text now says the value peak is CS03 (0.646); CS16 makes no brightness claim.
7. Judge count wrong (3/16, CS15 also passed) — **fixed**: re-run on all v1 frames: **5 / 16** (CS01, CS08, CS10, CS12, CS15), stated in §4.
8. CS14 five flames, text seven — **fixed**: seven door flames built at x −12.4 … 11.8.
9. First reunion not saturated — **partly fixed, partly rejected**: CS06 now has no electric light, sky ×0.45, pools at the 12× cap, the frame's only colours lavender and green — but its C99 did not rise (v0 0.059 → v1 0.057); it cannot be the chroma peak under MECHANIC 4.3: a lavender pool on lime at L 0.75 is C 0.056 against honey 0.135 (computed), so §3 restates the seam as the peak of hue variety (§6.2).
10. No arc shape; darkest/coldest within noise — **fixed in part**: act means stated as a curve; values spread (CS13 0.287, CS14 0.169, CS02 0.167); "darkest" is now honestly three equal troughs because below ≈ 0.17 A-2 fails (CS09 at 0.168 lost both light hues, measured); CS01–02 and CS10–11 still share the measured hue (declared keys differ), ΔL 0.086 / 0.075.
11. CS13 and CS15 were swatches — **fixed**: both from the belfry's fixed camera (40 mm), the bus stop and its bulb in the lower third, terraces with olives on the drop; the same view at 05:17 moon-cold and 07:00 sun-gold.
12. Declared keys not the rendered colours — **fixed**: §2 and `beats.py` carry `#678CCF` / `#809FD7` with ART's values in brackets.
13. Lenient blind scoring — **fixed before any answer**: morning needs 7 AND 16 before 11:00 and not noon; evening needs two of 4, 8, 12; midnight needs 9 later than 5.
14. Midnight beat moved off its story hour — **fixed**: midnight is now Hayri's patrol at 00:05 on 14 Oct (STORY 10.1, his hour 24:00; new moon); the sleepwalker (5.2, ≈ 22:00, rose lamp) goes to phase 2.

Also done without a finding: the 2004 street lamps are cold tubes (SAATLI §2.3) and no electric light stands near a seam (V37); CS15 passes the 85 % rule (0.72) after the belfry's dome took the zenith key.

## What is unverified
- The blind round (the only open done-means gate besides the signature).
- Everything in the engine (Lumen, tone mapper, auto-exposure); the thin margins (A-1 ΔL 0.061–0.086, CS05 band 0.846, CS13 warm bin 1.8 %) may not survive it.
- Figures are cylinders; CS16's open door is kept out of the fig shade but does not read as sunlit at 480 px.
- The belfry frames use the block-out's shorter street (stop ≈ 47 m away, not ≈ 113 m).
- Judge failures that are block-out faults (dead bands, box-edge detail, no light regions) and five sky-vs-wall misses (light-plots).

## Next phase
Phase 2 (≈ 4 more, after the blind round and the signature): re-cut to ≈ 30–40 beats with ids in every scene document
and `canon.json` (sleepwalker 22:00 rose lamp, muvakkithane noon, Feride's five lamps from the clock room, the 04:20
drum, the credits, the two glasses); SAATLI §2's real spaces with true facings; the vista round's signed keys and a
settled ridge; the flame-book's pool targets.

## PC-round brief files to send
None. Nothing in phase 1 touches the engine. The director's own action: run `previews/colour_script/blind/RUN.md`
(5 Explore viewers on `/tmp/v94fd7ca8`, answers to `previews/colour_script/blind/answers/V1–V5.txt`) and sign §6.

Nothing of mine is running.
