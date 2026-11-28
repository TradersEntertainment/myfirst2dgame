# Report: quality / story-spine (Q12), closing round, 2026-11-28

## Türkçe özet (5 satır)
1. Kanon denetleyicisi yeniden yazıldı. Artık hanelerin rakamlarını, saatlerini ve unvanlarını, Ramazan/Bayram/kırkı/arife/saat değişimi/ölüm tarihlerini ve yaşları da (Türkçe "otuz bir yaşında" dahil) yakalıyor. İnceleyicinin 10 tuzağının 10'unu yakalıyor (önce 2'siydi). Kendi sınavı 18 yanlışın hepsini buluyor ve 18 doğru satırın hiçbirini yanlış diye işaretlemiyor.
2. Kanonda 2. perde (Ramazan) artık gerçek takvimle 15 Ekim'de başlıyor. Takvim satırlarında araç yalnız gün numarasını düzeltmeyi öneriyor; tarihi asla kaydırmıyor.
3. Finalde şafağı Lale'nin turları getiriyor: elini çekerse gök de duruyor. Akrep ile yelkovan onun bıraktığı yerde kalıyor ve oyun düzeltmiyor. Yedinin vuruşu sade. Son on girdinin hepsi onun. "Sonu kim bitirdi?" kör okuması hâlâ YAPILMADI: bu pakette Agent aracı yok. Paket ve yönerge hazır.
4. Bedeller "ne kaybediliyor, kim ödüyor" kuralıyla sıkı sayıldı: sekiz hanede 9, altı hanede 7 çıktı (çıta 8). Altıda N-1 tutmuyor. Yönetmen ya P-16'yı (Lale'nin ücretsiz izni = maaşı) imzalar ya da çıtadan yazılı olarak vazgeçer.
5. Sahibin evet/hayır satırına eksik kısım eklendi: "beş rakam karanlık, son üçte yeni oynanış yok, bedel çeşidi yedi". Altı hanelik ikinci A3 tahta da çizildi. PC turu gerekmiyor.

## What exists and where (all inside the brief's write list)
- `docs/design/canon.json`, which now contains:
  - `households[]`: numeral, morning and evening hours, title and tier for all 12 numerals and for Sabri;
  - act I as days 2–9 (7–14 Oct) and act II as days 10–25 (15–30 Oct), with Hayri as the hinge between them;
  - `range_states`;
  - the lantern gap as 1 h 49 min against the 16:58 sunset of 14 Nov;
  - the ridge marked **fitted**;
  - the intent behind Rahmi's two rising hours.
- `docs/design/CANON.md`:
  - new §2b: households and the one written form of each name;
  - §4: the fix list as of 28 Nov;
  - §5: rewritten. It covers every rule, the 18 plants and 18 controls, and the limits. It also says the 06:58 agrees by construction.
- `pipeline/story/canon_check.py`, which now has:
  - `find_dates` (forms: 12 Nov, 12 Kasım, ISO, 12.11.2004, ranges);
  - `scan_events` (7 event rules; a date counts only when it is the nearest one to its keyword; a stated hypothesis is reported as a warning);
  - `scan_titles`;
  - `scan_ages` (`, NN` / `(NN)` / `is NN` / `NN yaşında` / Turkish number words; a year written next to an age is honoured);
  - `scan_households` for headers and person lines, run on every file;
  - fixes that only re-label calendar-state rows;
  - a canon check that each household's numeral matches its hours;
  - `PLANTS` / `CONTROLS` and a new `--self-test`.
- `pipeline/tests/test_canon.py`: 14 tests (6 new). They cover each plant on its own, the controls, the re-label-only fix, the acts following the calendar, the households in the canon, and a line that discusses a name.
- `docs/design/saatli/STORY_REVIEW.md`:
  - the §1 board is revised;
  - new §1b defines a cost kind strictly and re-counts at eight and at six;
  - a new at-six paragraph;
  - P-2 and P-12 revised;
  - new P-15 (the chime is plain; the reserved rumble is left unspent), P-16 (her wage), P-17 (Meliha ends on the snip) and P-18 (Rahmi's three/four);
  - §3 gains three rows;
  - §4 adds what is lost at six;
  - the Turkish wording fixes are in.
- `docs/design/saatli/CONTENT_BUDGET.md`: the owner's line is completed, and §1 and §4 state the N-1 failure at six and its two remedies.
- `docs/design/saatli/FINALE.md`:
  - §1 now has 7 real sightings, 3 of them before the belfry, with objects listed apart;
  - 40.4 is an authored beat, broken once at the square;
  - 40.6: the turns drive the dawn;
  - 40.7: the hands stop where she releases them;
  - 40.8: the chime is plain;
  - 40.10: only the engine's idle under her palm;
  - the astrolabe beat is deleted;
  - §4 has a new list of ten inputs, every one of them hers;
  - §5: G-10 is marked open, with a results table.
- `previews/story/`:
  - `beat_board.png` (eight) and `beat_board_six.png` (six), A3, with half-size copies; I opened both;
  - `beat_board.py`;
  - `canon_report.txt` / `.json`;
  - `r2/page.txt`: a verbatim neutral packet generated from FINALE by `r2/build_page.py`, with every substitution in `r2/removals.log`;
  - `r2/PROTOCOL.md`;
  - the old `r1/` (a cleaned-up paraphrase) is deleted.

## Done-means: what holds, and how it was checked
- **The checker runs and lists every contradiction with its owner.** Holds. I ran `canon_check.py`: 93 files, **64 errors, 6 warnings, 41 superseded**, exit 1, 12–19 s (the machine is shared; under 30 s). The 6 new errors are the vista round's kırkı on 5 Dec, death on 27 Oct and clock change on 1 Nov, now caught as event dates. Recomputing the canon itself gives 0 errors.
- **Its self-test fails as it should.** Holds. I ran `--self-test`: "SELF-TEST OK (18 plants, 18 controls)", all 20 checks "yes". I re-ran the reviewer's own plant tree (`/tmp/sunturn-review-story-spine/root`) with the new checker and all 10 of its plants are reported.
- **Unit tests.** `python -m unittest tests.test_canon`: 14/14 OK.
- **Beat board meets N-1.**
  - At eight: 6 shivers, 9 cost kinds (strict count), 2 warm or funny, 1 refusal, her right questioned once. Holds.
  - At six: **fails N-1**, with 7 cost kinds. It holds only if the director signs P-16 (8 kinds) or waives the bar. Checked by reading the board; both A3 pages were opened and looked at.
- **Content budget gives a count and the owner's line is ready.** Holds. The line now includes the five dark numerals, the last third with no new play, and the seven cost kinds.
- **FINALE lists the last ten inputs.** Holds, and every one is hers.
- **A blind reader answers "she did / I did".** **Does not hold. The read was not run.** This toolset has no Agent tool; I confirmed this with a ToolSearch. The packet and protocol are ready.

## Findings, one line each
1. **Checker caught 2/10 plants (breaks).** Reproduced on the reviewer's tree. Fixed: households in the canon, title rule, event-date rule (ISO and ranges included), age patterns, and all 10 plants are now in `--self-test`. All 10 are caught.
2. **G-10 blind read not run; packet was a paraphrase (breaks).** The packet is fixed: it is now a verbatim copy of 40.4–40.11 plus the input table, with 40.6–40.8 kept whole. **The read itself is still not run** (no Agent tool), and G-10 is marked OPEN in FINALE §5.
3. **Winding not across the dawn; inputs 2 and 4 were the game acting (wrong).** Fixed: each turn advances the sky about 1.75 min, the 42nd turn lets the rim clear the ridge, the astrolabe beat is deleted, the hands stop where she releases them, and nothing is corrected for her.
4. **Act II started a day after Ramadan; the fix text suggested moving Ramazan (wrong).** Fixed: act II now starts 15 Oct (day 10) and act I ends 14 Oct. Calendar-state rows now get "re-label only", which is covered by a unit test.
5. **The six fails N-1, and the owner's line hid it (weak).** Fixed: the owner's line now includes the reviewer's clause, and §4 states the failure. Remedy: P-16 (an eighth cost kind inside the core) or a written waiver.
6. **The count of nine cost kinds was generous (weak).** Accepted. The strict rule (what is lost · who bears it) gives 9 at eight and 7 at six. İsmail's cost is now the bond, and the borderline merges are named.
7. **Two shivers announced, not earned (weak).** Fixed:
   - Meliha ends on the snip, and his page is found later, unvoiced (P-17).
   - The chime is plain: no quotation, no swell, no belfry view.
   - The reserved rumble is left unspent (P-15); the bus door carries only the engine's idle under her palm, L 0.10.
8. **"Funny" was tender (weak).** Fixed: he crosses out the line and writes the 2004 price beneath it in old lira (P-2). The exact price is to be checked by the 2004 research.
9. **"Seen 8 times" was really one sighting before the belfry (weak).** Fixed: two far, missable sightings were added (the lokma smoke on yedisi; a braid seen from Meliha's landing during Ramazan). The table now counts only sightings: 3 before the belfry, all in core households.
10. **The board drew eight, not the recommended six (weak).** Fixed: a second page, `beat_board_six.png`, with its own counts line. I opened and looked at it.
11. **Rahmi rising at three vs. "Fırıncı dörtte kalkar" (weak).** Fixed as intent: canon `_hour_note`, CANON §2b, STORY_REVIEW §3 and P-18.
12. **Lantern gap 1 h 48 min vs 1 h 49 min (polish).** Verified with pipeline/sky (sunset 16:58:26 on 14 Nov). Fixed to 1 h 49 min (1 h 48 min against 13 Nov), and the check now uses the canon's minutes with ±1 min.
13. **The 06:58 sunrise check agrees by construction (polish).** Accepted. It is said in CANON §5 and marked "fitted, re-check against VISTAS L4".
14. **The 36 s run in 40.4 exceeds G-8's 30 s cap (polish).** Fixed: it is now an authored run-and-look beat, broken at the square (two legs of about 18 s).
15. **Stiff Turkish and inconsistent capitals (polish).** Fixed: sınırlanması / bırakılışı / saatin yediyi çalışı, and "Saatler Geri" everywhere I write, in the canon and on the board.
16. **Self-test claim broader than the code (polish).** Fixed: the canon now also gets a weekday plant (Ramadan start "Saturday") and an age plant (Cevdet 66), and both are caught.

## What is still unverified
- **G-10 "who ended it?"**: not run. Run it by `previews/story/r2/PROTOCOL.md` (5 fresh Explore readers, from a scratch folder whose path names nothing).
- The checker reads patterns, not meaning. An event named without one of its keywords, or a date written as "the Thursday after…", is not checked.
- No blind reader has seen a beat strip, so the tone and cost judgements are an editor's reading.
- The 2004 ice-cream price is not lettered yet.
- The custom behind P-C1 belongs to faith-and-mourning.
- `docs/GAME_BIBLE.md` and `docs/quality/` are outside the scan.

## Next phase of this package
The brief has no phases. What remains:
1. The director runs the G-10 paper read and records the answers in FINALE §5.
2. The director signs or rejects P-C1 to P-C4, P-1 to P-18, and P-16 or the N-1 waiver at six.
3. The owners fold in fix-list rows 1–12b; the checker then exits 0.
4. When `nar-beatstrips` exists, it runs N-2 on the six shivers.

## PC-round brief files to send
None. Nothing in this package touches the engine.
