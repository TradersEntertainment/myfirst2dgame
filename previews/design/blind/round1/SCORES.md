# Blind round 1 (play-content-books): scores by the pass rules written before any answer

The strangers' answers are filed verbatim, never corrected, in `grain.json`, `aha.json`, `deduction.json` and
`read.json` beside this file (each holds the exact prompt). This page only scores them. The pass rules are quoted
from the books as they stood before the answers came back: MORNINGS §5, DEDUCTION §3, RULE_LOAD §3, SEAMS §4,
EVENINGS §7. Where a rule needed an operational reading, the reading is written here and applied the same way to
every reader.

## grain (`/tmp/q7_qbfavg`): RULE_LOAD §3

Rule: a grain passes when ≥ 4 of 5 viewers judge ≥ 5 of its 6 pictures right (key `../grain_KEY.json`).
Scored by script against the key (the parse of each "n: yes/no, c" line).

| viewer | band 1–6 right | numeral 7–12 right | confidence band | confidence numeral |
|---|---|---|---|---|
| 1 | 6 | 6 | 5 5 5 5 5 5 | 4 4 4 4 5 5 |
| 2 | 6 | 6 | 5 5 5 5 5 4 | 4 4 4 4 5 5 |
| 3 | 6 | 6 | 5 5 5 5 5 4 | 4 3 4 3 5 4 |
| 4 | 6 | 6 | 5 5 5 5 5 4 | 4 4 4 4 5 5 |
| 5 | 6 | 6 | 5 5 5 5 5 4 | 4 4 4 4 5 5 |

**Band: PASS 5/5. Numeral: PASS 5/5.** Decision rule (written before): both pass → numeral. **The test did not
discriminate** (both perfect), so the recommendation rests on the memo's reasons, not on this round. What it did
measure: the numeral readout is harder (confidence 3–4 against 5; 5/5 name pictures 8 and 10, one hour off), and
5/5 name the same causes: the dial is small (~140 px at 960×540), its ticks carry no number, the glyph covers the
tick it points to; 3/5 call the dotted X "blobby"; 4/5 flag amber against pale gold in picture 6 as close. These go
to hour-band-access as measured findings (RULE_LOAD §4).

## aha (`/tmp/q7_vfwtco`): MORNINGS §5

Rule: a puzzle passes when ≥ 4 of 5 readers state its trick (Q3/Q4). M1 counts only when the sentence names both
(a) taking the crock out of the lamp's light so time passes for it and (b) bringing the 4 a.m. in so the baker is
there; (a) or (b) alone is a half and does not count. M6 counts only when the sentence names matching each lamp's
hour to the house of that number. Identical statements for both puzzles by ≥ 3 readers fail both. Dull ≥ 4 from
≥ 3 readers = one "fair but dull" verdict.

| viewer | M1 (a) out of the light | M1 (b) the 4 a.m. brought in | M1 counts | M6 house-number matching | M6 counts |
|---|---|---|---|---|---|
| 1 | yes ("get the starter out of the dead flame's frozen hour") | yes | **yes** | half ("a person's lamp (house numbers and habits)": a source kind, not the matching) | no |
| 2 | yes ("it has to be taken out of that light") | yes | **yes** | no ("a source that already carries its hour") | no |
| 3 | half ("why the starter can never change under the wife's 3 a.m. lamp": the freeze, not the move) | yes | no | **yes** ("House numbers and habits tell you which neighbour's flame carries which hour") | **yes** |
| 4 | yes ("the starter has to leave the dead wife's 3 a.m. light") | yes | **yes** | no ("a flame that already holds the hour") | no |
| 5 | yes ("it has to leave that light to live again") | yes | **yes** | no ("collect flames already lit at those hours") | no |

Scores (surprising / fair / dull): M1 4/4/1, 4/4/1, 4/4/2, 4/3/2, 4/4/1 (means 4.0 / 3.8 / 1.4). M6 2/4/3, 2/4/3,
2/3/3, 2/3/4, 2/4/3 (means 2.0 / 3.6 / 3.2). Q6: 4 of 5 say puzzle 2 reuses puzzle 1's move ("practice of a learned
mechanic", "a gentler, more mechanical rerun of the tortoise trick"); 1 of 5 calls them the same idea.

**M1 Ekşi Maya: PASS 4/5.** **M6 Feride's Lamps: FAIL 1/5** (2/5 if the half is counted; still below 4/5).
Identical statements: no (M1 and M6 sentences differ for 5/5). "Fair but dull": no (dull ≥ 4 from 1 reader only).
Fairness complaints with a fixable cause: rule 4 misstated the tooth (viewer 4, both puzzles), rule 8 never taught
the other lap (viewers 1, 2, 4). Consequence, by MORNINGS §4 as written: M6 loses its ★ (MORNINGS §1, §4, round 2).

## deduction (`/tmp/q7_yiqmyp`): DEDUCTION §3

Rule: a household passes when ≥ 4 of 5 readers give a time inside its cell (baker 04:00–04:44, grocer 08:00–08:29,
widow 07:00–07:44); the other lap is wrong.

| viewer | baker | grocer | widow |
|---|---|---|---|
| 1 | 04:20 in | 08:15 in | 07:15 in |
| 2 | 04:15 in | 08:15 in | 07:15 in |
| 3 | 04:10 in | 08:00 in | 07:10 in |
| 4 | 04:15 in | 08:15 in | 07:15 in |
| 5 | 04:15 in | 08:15 in | 07:15 in |

**By the rule: PASS 5/5, 5/5, 5/5.** **Not diagnostic:** every packet printed the answer as the crown numeral
(IV, VIII, VII) and 5/5 cite it ("the lamp's IV agrees"; viewer 3: "The lamp numerals seem to give the answers
away"). The pass is recorded as "the trail is sufficient with the crown", not as "the hour can be deduced from the
morning". Distractors held 5/5 (the 4 p.m. alarm, the clock stopped at ten, the evening rituals). Re-run without the
crown lines in round 2 (`../round2/`).

## read (`/tmp/q7_zaprhv`): SEAMS §4 and EVENINGS §7

Rules: (R1) ≥ 4 of 5 readers give one-liners that are different acts for ≥ 7 of the 9 reunions; (R2) any pair named
"most alike" by ≥ 3 goes to rework; (R3) ≥ 4 of 5 name an action on evenings 10–12 absent from 1–3; (R4) an evening
called a repeat of an earlier one by ≥ 3 goes to rework. Operational reading of R4: a reader "calls" evening X a
repeat when Q5 names X as repeating, or as the closest repeat of, an earlier **evening** (a match with a reunion
scene in 1.txt is not an earlier evening and is noted apart).

- **R1: PASS 5/5** (each reader's nine one-liners name nine different acts: apron, coins, coat, dress, receipt, oil,
  winding, dice, watch). Family level, which the rule did not ask: 7/9 end by laying or giving an object; this is the
  reviewer's "same four steps" and is answered in SEAMS §1 (act verb classes).
- **R2: A/C (Rahmi / Hayri) named most alike by 5/5 → REWORK.** Reasons given 5/5: the tortoise lantern, the sky
  turned forward to first light, a garment laid at the end. B/D (Cevdet / Meliha) is everyone's second pair (5/5,
  "close second": not "most alike", so no trigger; noted).
- **R3: PASS 5/5** (put a flame out with her own breath: 4; healed doorsteps holding the unhealed: 4; the tower: 3).
- **R4: packet evening 6 (E06) called a repeat of 5 (E05) by 5/5 → REWORK.** **Packet evening 12 (E13, the last run)
  named as going over 11's round (E12) by 3/5** (viewers 2, 3, 4: "builds on 11", "goes back over evening 11's
  clockmaker's round", "also runs the clockmaker's round again") → **REWORK**, applied to E12 because E13 is the
  signed finale (EVENINGS §2). Noted apart: 5/5 say evening 2 replays reunion A (the lead evening and its reunion
  are one night; E02 has no play of its own beyond the lead); 2/5 hear E07's cloths as E04's again (below 3).
- Also seen (polish): 2/5 read the seamstress's figure as "the girl" / "a girl's night self" (packet said
  "girl-shaped").
