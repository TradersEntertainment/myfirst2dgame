# PACKAGE play-content-books: REPORT (closing pass, 2026-11-28)

**Türkçe özet**
1. Yabancıların dört turu dosyalandı (`previews/design/blind/round1/`, cevaplar kelimesi kelimesine) ve önceden yazdığım kurallarla puanlandı: fırıncının bulmacası geçti (4/5), son akşamların yeni oyunu geçti (5/5); Nebahat'ın günündeki "Feride'nin Fenerleri" kaldı (1/5).
2. Kitapların kendi kuralları uygulandı: Feride'nin Fenerleri yıldızını kaybetti; yerine "Öbür Yarı" adayı yazıldı (kapıların rakamını okuyup kadranın öbür yarısını dolaşmak). 5. akşam 6.'ya katıldı. Kesinti akşamında saatçinin turu artık karanlık. Bekçinin, Meliha'nın ve Hilmi'nin kavuşma hareketleri değişti (öneri).
3. Rakam/bant sınavı ikisini ayıramadı: ikisi de 5/5. Kural "rakam" diyor, ama dayanak sınav değil. Çıkarım sınavında cevap taçta yazılıydı, bu yüzden taçsız yeniden yapılacak.
4. Betikler sıkılaştı: kavuşmalarda el fiili, akşamlarda demir payı, aynı anda tutulan kural tavanı (20) ve tacın dışında en az iki sabah ipucu. On bir kasıtlı hatanın on biri yakalanıyor. Dikiş tablosu hâlâ KIRMIZI: İsmail'in imzalı ölçüleri. Kontrolü gevşetmedim; yönetmenin imzası (D-7) gerekiyor.
5. Üç yeni kör tur hazır (aha2, deduction2, read2). PC işi yok.

Step sizes, as said when each started: filing and scoring, small; the data, checker and packet changes, medium; the
book edits, medium.

## 1. What exists and where

- **Books** (docs/design): `EVENINGS.md`, `MORNINGS.md`, `SEAMS.md`, `RULE_LOAD.md`, `DEDUCTION.md`, `requests.md`. Each opens with a Turkish half page, and each now carries the strangers' results.
- **Data and checkers** (pipeline/design):
  - `data/books.json` (version 2);
  - `ledger.py`, `evenings_check.py`, `seam_check.py`, `rule_load.py`, `deduction_check.py`;
  - `run_all.py` (with `--self-test`).
- **Blind packets:** `pipeline/design/blind/packets/{aha,deduction,read,grain}` for round 1 and `{aha2,deduction2,read2}` for round 2. The round-2 copies for strangers are in `/tmp/q7_ukayoa`, `/tmp/q7_fwlksu` and `/tmp/q7_icgwpd`; I compared each with `cmp` and they are identical to the packets.
- **Round 1, filed** (previews/design/blind/round1): `grain.json`, `aha.json`, `deduction.json`, `read.json` hold the prompts and answers verbatim. `SCORES.md` scores them.
- **Outputs** (previews/design):
  - `CHECKS.md`;
  - `puzzle_ledger.json` and `.md`, which now have a star column, a blind column and the old design novelty;
  - `novelty_curve.png` and `rule_load.png`, both opened and looked at after the changes. The new green line on `rule_load.png` is rules held at once, with its cap;
  - `rule_load.csv`, which now has a `reasoning_held` column;
  - the `*_check.txt` files.

## 2. Script results (re-run at the end of this pass)

| Check | Result | What it says |
|---|---|---|
| ledger | GREEN, 0 FAIL / 0 WARN | Signed stars at six: 7 (M6 is no longer a star); with candidate M6b: 8. All rules pass at six and at eight. R5.2 carries three puzzles, at the edge. |
| evenings | GREEN, 0 FAIL / 12 WARN | Twelve evenings at six, fourteen at eight. No centrepiece repeats on consecutive evenings. Every act adds new play. **Each WARN is an evening under the 25 % iron target** (shares 13–26 %). |
| seams | **RED, 1 FAIL / 3 WARN** | The FAIL is İsmail as signed (5.23 m between the lamps, reach 5.00 m). Two WARNs are "place" acts next to each other at eight. The third is the fixed İsmail, which passes only at chest height. All ten modelled seams other than İsmail hold, including the four [P] stretch and dark ones. Nebahat's hidden gate still fails on 30 Oct, as designed. |
| rule load | GREEN, 0 FAIL / 1 WARN | At most 20 reasoning rules are held at once, exactly at the cap (4:15, worst Ramazan order). The WARN is that hour one teaches 16 rules. |
| deduction | GREEN, 0 FAIL / 0 WARN | Each of the six households has ≥ 2 morning clues besides the crown. |
| `run_all.py --self-test` | 11/11 planted faults caught | The four new ones: a consecutive act verb class, an errand evening (iron < 10 %), the rule cap with the merged families undone, and a single morning clue. |
| canon_check | 0 findings in my files | 73 open errors in the repository, all in other files. I planted a wrong weekday in SEAMS.md: it was caught (74), then removed. |

**For the director:** a snapshot commit (`3d9ea03`) was taken during the 19 seconds of that plant test. HEAD's
`docs/design/SEAMS.md` therefore ends with the planted line "She arrives on Fri 7 Oct 2004." The working copy is
correct (checked with `cmp`), so the next snapshot clears it. I ran no git command.

The checks prove that my tags and data are consistent and that each check can fail. They do not prove that the
evenings or the mornings are good. The strangers and the slice playtest judge that.

## 3. Done-means items: what holds and how each was checked

**1. The escalation map has no repeated centrepiece on consecutive evenings: holds.**
- Checked by `evenings_check.py`, at six and at eight.
- Strangers: the last evenings' play is new, 5/5. In their words: "On evening 12 she puts a lantern out, using her own held breath. On evenings 1 to 3 she only fetched, carried and lit flames."
- Two repeats were found and reworked:
  - E06 was a repeat of E05 for 5/5 readers ("Evening 6 is nearly evening 5 again").
  - The last run read as a rerun of E12 for 3/5 ("Evening 12 goes back over evening 11's clockmaker's round"). I found this one by my own rule; the reviewer did not list it.
- Read2 re-tests the map.

**2. The puzzle ledger passes its script: holds.**

**3. The seam table passes its script, or each violation is signed: NOT MET.**
- The only violation is İsmail. It is real (the reviewer confirmed it against HOUSEHOLDS) and it is unsigned.
- It needs D-7 and RQ-6a, and then the HOUSEHOLDS owner writing the new coordinates (RQ-15f).

**4. The slice households' aha and deduction blind tests pass ≥ 4/5: half met.**
- **Rahmi's aha PASSES 4/5** (surprise 4.0, dull 1.4). One reader: "Reading 'dead' as 'stuck at 3 a.m.' is a real turn".
- **Nebahat's aha FAILED 1/5.** One reader: "It is mostly a matching job: pair each hour with its obvious source". Four of five called it a rerun of the first puzzle's move. M6b goes to round 2.
- **Deduction passed 5/5 for all three households, but the test was not diagnostic.** One reader: "The lamp numerals seem to give the answers away". It is re-run without the crowns in round 2.

**5. The grain decision is made by the director: NOT YET.**
- Both grains passed 5/5, every viewer 12 of 12. The decision rule gives numeral, but the test did not tell the two apart.
- What the strangers did measure: the dial readout is the hard part. "The lantern icon covers the tip of the hand"; "the hours must be counted from 12". That goes to hour-band-access as RQ-16.

**6. The rule-load curve is drawn: holds**, and it now shows the cap on rules held at once.

## 4. Per finding (one line each)

1. **M6 fails its aha test (breaks).** Verified: 1/5 (2/5 counting a half). Applied the book's own rule: M6 loses its star and stays as a walk-and-look beat; its novelty goes from 7 to 3 and the blind scores are in the ledger. I wrote a new candidate, **M6b *Öbür Yarı***: the plan lists hours only, the doors stay shut, the player reads the crowns and goes round the other lap, and the tortoise is gone. It goes to round 2 with its pass rule written first.
2. **The seam table is RED and unsigned (breaks).** Verified: `seam_check` FAIL. The fix lies outside my files. It is escalated as D-7, RQ-6a and RQ-15f. The table stays RED; I did not weaken the check.
3. **A/C most alike 5/5 (wrong).** Verified. Hayri's act is reworked [P]: Lale **draws his own last bolt** (the door beside the tower gate), and he puts the coat on himself. The seam rows now carry `sky_turn`, `act_kind` and `act_class`. `seam_check` now warns when two reunions of one act share morning source, sky turn and act kind. With the coat restored it names *rahmi and hayri*, so the checker sees what the readers saw.
4. **"Same four steps" (weak).** Verified: 7 of 9 acts placed an object. Changes:
   - Added act verb classes. The check FAILs if two consecutive reunions share a class (in every Ramazan order) or if fewer than 3 core reunions are outside the place family.
   - Meliha [P]: Lale holds the chest lid; Meliha takes the dress out herself.
   - Hilmi [P]: Lale throws the dice onto the tavla board. The new check had caught a dice/watch "give" pair at eight.
   - Result: 5 of 7 core reunions are not "place"; 4 if *count* is counted as place.
5. **E06 repeats E05 (wrong).** Verified 5/5. E05 is folded into E06's dusk, which keeps the bus. E12 is reworked too (the 3/5 above).
6. **The deduction round tested nothing (weak).** Verified. Changes:
   - The deduction2 packet drops the crown lines; the page says "shortly after it" instead of "three quarters of an hour".
   - The checker now requires ≥ 2 morning clues besides the crown (G-6).
   - The reviewer's prompt is used as given.
7. **The grain round did not discriminate (weak).** Recorded in RULE_LOAD §3 in the reviewer's terms. The measured readout fixes go to hour-band-access (RQ-16). A test where the two grains differ is offered under D-1.
8. **P-E2 dates and fence (wrong).** Verified against FINALE rows 5 and 6. Changed to 1–12 Nov. The fence now covers 13 Nov from 17:17 and 14 Nov (`walls_ignored: [day39, day40]`, RQ-15a).
9. **The aha page misstated rules 4 and 8 (weak).** Verified: viewers 2 and 4 marked fairness down for it. Corrected in `aha2/page.txt`: rule 4 now states the tooth; rule 8 now teaches both laps; rule 1 adds that a flame lit from a flame keeps its hour.
10. **Iron share (weak): answered in part.**
    - The default upper-line lane (35 s a crossing [P]) is now in every evening's figures. The check WARNs under 25 % and FAILs under 10 %.
    - Shares went from 2–17 % to 13–26 %. **Only E09 and E10 reach 25 %.**
    - E02 went from 20 to 10 minutes: the 20 counted the tan reunion, which is seam time (5/5 readers saw it as reunion A). This lowers the denominator. I state it so the director can judge it; it is not hidden.
    - P-E4 (leading from the upper line) and the dead-time meter would close the gap. Neither is counted until measured.
11. **No ceiling on rules held (weak).**
    - Cap: ≤ 20 reasoning rules held at once (hand verbs excluded). It FAILs above 20.
    - Five merged families: R13/R14/R18, R12/R27, R07/R22, R10/R19, R17/R31.
    - I merged R17 with R31 instead of the suggested R30/R31. R31 is the margin of R17 ("nearer wins"); R30 is the pin rule, a different idea.
    - R40 is now taught at 296. The peak sits on the cap.
    - Merging changes what is held, not what is taught.
12. **No solve per reunion; the stretch and dark rows had no geometry (weak).**
    - Coordinates for Hilmi, Saniye, Kemal & Kevser (two curtains) and Selahattin & Gülten are placed [P] and checked; all hold on paper.
    - D-9 asks the director to sign eleven reunions instead of thirteen.
    - RQ-9 stays the st_sim gate.
13. **Meliha "girl-shaped" (polish).** Fixed. She is "a young woman holding a bundle" in EVENINGS and in read2. RQ-15e adds the silhouette note for the karaltı team: the bundle in both arms with the head bowed; the holdall in one hand with the head up.
14. **Language slips (polish).** Fixed: "an hour", and "öğleden sonra dörtte de" in both DEDUCTION and books.json.

**Kept as the reviewer asked (must not be lost):**
- İsmail's seam fault and its fix (RQ-7 and RQ-15f).
- Nebahat's hidden gate: the seam fails on 30 Oct and holds on 13 Nov.
- M1 passes.
- E10–E12 pass 5/5; P-E1 and E12 stay.
- The grain memo's reasoning and the U-5 lavender/blue fail.
- The self-test, and the line that the checks prove consistency, not quality.
- D-0/RQ-1: one dated day per sitting.
- The distractors held 5/5.

## 5. What is unverified

- Every minute, second, novelty step and coordinate is [P]. So are the four stretch and dark seam positions, which I placed myself.
- No reunion or morning has an st_sim solve. RQ-9 waits on the core's karaltı, seam, day and side.
- The four reworked acts (Hayri, Meliha, Hilmi, and E12's dark round) have not yet been seen by strangers. They are in read2.
- M6b has never been read by a stranger. Neither has the crown-less deduction.
- Whether players really hold each merged pair as one rule is a question for the slice playtest.
- The iron target is unmet in 10 of 12 evenings at six.

## 6. Next phase

The brief has no numbered phases. What comes next for this package:
1. File and score round 2 by the rules already written:
   - MORNINGS §5 (M6b);
   - DEDUCTION §3 (crown-less);
   - SEAMS §4, now with a limit on the place family;
   - EVENINGS §7.
2. Once the core has RQ-1, RQ-2 and RQ-9, write the per-reunion and per-morning `.sol` files.
3. Re-time the evenings with `st_sim --deadtime` (AD-07) against the 25 % target.

**PC-round briefs to send: none.** This package needs nothing from the PC.

## 7. Decisions needed from the director (with my recommendation)

| # | Decision | Recommendation |
|---|---|---|
| **D-7** | Sign İsmail's seam fix and RQ-6a (threshold tested at chest height) | Sign. It is the only reason the seam table is RED. |
| **D-1** | Grain | Numeral. The memo's reasons carry it, not the non-discriminating round. Order the discriminating test only if you want the decision to rest on a test. |
| **D-10** | M6 loses its star now; M6b gets the star only if round 2 passes it | Yes. |
| **D-11** | E05 folded into E06; E12's round stays dark | Yes. |
| **D-12** | The reworked acts of Hayri, Meliha and Hilmi [P] | Yes, pending read2. Then the HOUSEHOLDS owner writes them in (RQ-15b–d). |
| **D-13** | Cap of 20 reasoning rules held at once, with the five merged families taught as one rule each | Yes. |
| **D-9** | Eleven reunions, not thirteen | Sign. |
| **D-4** | P-E2 amended: 1–12 Nov, fenced from 13 Nov 17:17 | Yes. |
| **D-0, D-2, D-3, D-5, D-6, D-8** | Still open from the first pass | As in requests.md. |
