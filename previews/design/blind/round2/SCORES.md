# Blind round 2 (play-content-books): scores by the pass rules written before any answer

The strangers' answers are filed verbatim, never corrected, in `aha2.json`, `deduction2.json` and `read2.json` beside
this file. Each file holds the exact prompt. This page only scores them. The pass rules are quoted from the books as
they stood before the answers came back (MORNINGS §5 round 2, DEDUCTION §3 round 2, SEAMS §4 round 2, EVENINGS §7
round 2). Where a rule needs an operational reading, it is the same reading as round 1 (`../round1/SCORES.md`). The
one new reading, for the place family, is written below and applied the same way to every reader.

## aha2 (`/tmp/q7_ukayoa`): MORNINGS §5, round 2

Rules: M1 counts only when the Q3 sentence names both (a) taking the crock out of the lamp's light and (b) bringing
the 4 a.m. in. M6b counts when the Q4 sentence names reading the doors' numbers to know whose flame carries each hour
(20 → the eight's door, or 24 → the twelve's, or "the hours are the house numbers on the other lap"). Pass at ≥ 4/5.
M6b also fails if ≥ 3 readers call it the same idea as puzzle 1 (Q6). The identical-statement rule and the "fair but
dull" rule stand (dull ≥ 4 from ≥ 3 readers).

| viewer | M1 (a) | M1 (b) | M1 counts | M6b doors' numbers | M6b counts | Q6 same idea? |
|---|---|---|---|---|---|---|
| 1 | yes ("taking something out of a frozen lamp's light lets time move") | yes | **yes** | yes ("the bare 24-hour times in the plan are the house numbers read on the evening lap") | **yes** | different |
| 2 | yes ("the starter must first leave the dead wife's 3 a.m. lamp") | yes | **yes** | yes ("20.00 is house VIII, 24.00 is house XII") | **yes** | different |
| 3 | yes ("why the starter has to leave the 3 a.m. lamp before it can revive") | yes | **yes** | yes ("house numbers on the second lap of the clock") | **yes** | different |
| 4 | yes ("take the starter out of her hour to let it rise") | yes | **yes** | yes ("a house number on the other lap of the clock") | **yes** | different |
| 5 | yes ("it has to be moved out of that light") | yes | **yes** | yes ("map onto the 12-hour house numbers on their evening lap") | **yes** | different |

Scores (surprising / fair / dull):
- M1: 4/4/2, 4/4/2, 4/4/1, 4/4/2, 4/4/2. Means 4.0 / 4.0 / 1.8 (round 1: 4.0 / 3.8 / 1.4).
- M6b: 2/4/3, 2/4/3, 2/5/3, 2/4/3, 2/4/3. Means 2.0 / 4.2 / 3.0 (M6 in round 1: 2.0 / 3.6 / 3.2).

**M1 Ekşi Maya: PASS 5/5** (round 1: 4/5; the reader whose (a) was a half now names it).
**M6b Öbür Yarı: PASS 5/5 by the rule.** Same idea as puzzle 1: 0/5 (round 1, M6: 4/5 called it a rerun). Identical
statements: no. "Fair but dull": no (dull 3 from all five, never ≥ 4).

**Stated next to the pass, not hidden.** The rule measured whether the trick is *read*. It did not measure whether
the trick *surprises*, and it does not:
- Surprise 2 from all five readers, the same as the failed M6.
- 5/5 call the solving mechanical: "mostly decoding numbers and errands"; "close to a lookup"; "the solving is mostly
  fetching and lighting".
- 4/5 say the page gives the trick away: "The two-laps rule is stated outright in rule 8, so the decoding is close to
  direct application"; "a mapping the rules have already spelled out".

Rule 8 teaching both laps was round 1's fairness fix, so fairness and surprise now trade against each other on the
page. In the game the other lap would be taught by an earlier morning, not printed next to the puzzle. The paper test
cannot show that.
- One reader's best line on the payoff: "The dust curtain at the end is the most rewarding part, and it is a reward,
  not something the player solves."
- Readers found M1 fairer under the corrected page: fairness 4 from all five, against one 3 in round 1. One reader
  says the "nothing changes" signal under the 3 a.m. lamp could be read as a bug (viewer 2; viewer 3 calls it
  "subtle"). That is a note for the feedback design. It is not a fault of the rule.

## deduction2 (`/tmp/q7_fwlksu`): DEDUCTION §3, round 2

Rule: a household passes when ≥ 4 of 5 readers give a time inside its cell (baker 04:00–04:44, grocer 08:00–08:29,
widow 07:00–07:44). The other lap is wrong. The packet has no crown lines.

| viewer | baker | grocer | widow |
|---|---|---|---|
| 1 | 04:00 in | 09:00 **out** | 07:00 in |
| 2 | 04:00 in | 09:00 **out** | 07:00 in |
| 3 | 04:00 in | 08:00 in | 07:00 in |
| 4 | 04:00 in | 09:00 **out** | 07:00 in |
| 5 | 04:00 in | 09:00 **out** | 07:00 in |

**Baker: PASS 5/5. Widow: PASS 5/5. Grocer: FAIL 1/5.** This time the test is diagnostic: no crown was printed, and
every reader worked from the clues.
- **Baker.** 5/5 read the alarm as a 12-hour clock and reject its 4 p.m. ring because he sleeps in the afternoon.
- **Widow.** 5/5 carry "the first bread" from the baker's file to her: "Her hour can only be worked out from the baker's
  file, by connecting the first bread to seven o'clock." The cross-household link, which is the deduction trail's
  aim, works.
- **Grocer, the cause, named by 5/5.** The school bell's hour is never given. Readers fill it from their own world
  ("School bells usually ring around 8:45 to 9:00"; "If the school bell in this town rings at 8:00, the answer would
  be 8:00 instead"). The radio pips only say "on the hour". The trail has two clues, so it passes `deduction_check`
  (G-6). But one of them leans on outside knowledge. The checker cannot see that; this round can.
- **Distractors held 5/5 again:** the 4 p.m. alarm, the clock stopped at ten, the evening rituals, and the bread at
  seven as a trap for the baker.

The baker and the widow gate the slice and both pass. The grocer is the third data point and needs one in-world clue
that fixes the school's hour.

## read2 (`/tmp/q7_icgwpd`): SEAMS §4 and EVENINGS §7, round 2

The rules:
- (R1) ≥ 4 of 5 readers give one-liners that are different acts for ≥ 7 of the 9 reunions.
- (R2) Any pair named "most alike" by ≥ 3 readers goes to rework.
- (R3, new) The place family passes only if, for ≥ 4 readers, ≤ 5 of the 9 one-liners end by laying or giving an
  object.
- (R4) ≥ 4/5 name an action on evenings 10–12 that is absent from 1–3.
- (R5) An evening called a repeat of an earlier one by ≥ 3 readers goes to rework.

R5 keeps round 1's operational reading: a reader "calls" evening X a repeat when Q5 names X as repeating, or as the
closest or nearest repeat of, an earlier **evening**. A match with a reunion scene in 1.txt is noted apart.

R3 has a new operational reading, fixed before counting and taken at its strictest. A one-liner "ends by laying or
giving" when its last hand-act leaves an object resting on something, or in someone's hand:
- Counted: the apron laid (A), the coins counted onto the book (B), the receipt laid (E), the dice thrown onto the
  board (H) and the watch put in a palm (I).
- Not counted: the bolt drawn (C), the lid held open (D), the oil poured (F) and the clock wound (G).

**R1, distinct acts: PASS 5/5.** All 9 are distinct for every reader: apron, coins, bolt, lid, receipt, oil, winding,
dice, watch.

**R2, most alike: PASS (no pair at ≥ 3).**
- Most-alike votes: A/E 2 (viewers 1 and 5, "set down an object tied to the person's past … in a fixed place … and
  then let go"); B/E 1; A/C 1; B/D 1.
- A/C, the round-1 trigger at 5/5, falls to 1/5, so the Hayri rework worked.
- Below the trigger, and watched: A/E (Rahmi / İsmail) is the residue of the place family. B/D (Cevdet / Meliha)
  appears in 3 answers, but as "most alike" in only one, so it does not trigger.

**R3, place family: PASS 5/5.** On the strictest reading, 5 of 9 for every reader, exactly at the limit. Without
counting the dice as laying, 4 of 9; without the coins too, 3 of 9. Round 1 was 7 of 9 for every reader.

**R4, new play on 10–12: PASS 5/5.**
- Healed households lighting the way and holding back the unhealed: 5.
- Putting a lantern out with her held breath: 4.
- The tower, or the girl the pole cannot touch: 5.

**R5, repeats: PASS (no evening at ≥ 3).** The packet's evening n maps to the book's evenings as follows: 1–4 →
E01–E04, 5 → E06, 6 → E07, 7 → E08, 8 → E09, 9 → E10, 10 → E11, 11 → E12, 12 → E13.
- Packet 7 (E08) as a repeat of 6 (E07): 2/5. Viewer 1: "Evening 7 replays Evening 6: the same watchman and the same
  round, this time solved". Viewer 4 names it the "nearest".
- Packet 5 (E06) as a return to 3 and 4: 1/5 (viewer 4, "nearest").
- Packet 12 (E13) as the closest repeat of 11 (E12): 1/5 (viewer 2). Round 1 was 3/5, so the E12 rework (its round
  stays dark) worked.
- Packet 8 (E09) as bringing back E04's cloth-layer: 1/5 (viewer 1).
- Every other mention of a pair is called "a new task" or "follows on, rather than repeating".

Watched, below the trigger:
- The watchman pair E07/E08 is mentioned by 5/5 as two evenings about one person, though only 2 call it a repeat.

Noted apart, as in round 1:
- 5/5 say packet evening 2 is scene A told again, because the lead evening and its reunion are one night.
- Viewer 2 adds that the run-ups of evenings 5, 7, 8 and 9 match scenes B, C, D and E. This comes from printing the
  night's two halves in two files; it is not a repeat between evenings.

Not scored (no rule was written for it), recorded for the tone:
- 5/5 read a quiet, melancholy puzzle-platformer about grief.
- 3/5 name adults or older teens as the audience, and 5/5 name story-led players rather than action players.
- No reader read it as a children's game or as cozy.
