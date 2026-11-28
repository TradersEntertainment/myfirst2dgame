# Sabahlar Kitabı · The Morning Book

*Package `play-content-books` (gap plan Q13; absorbs AD-05), 2026-11-28. Stands on `SAATLI.md` §3–§4 (binding),
`saatli/HOUSEHOLDS.md` (each household's morning problem, signed), `MECHANIC.md` R1–R7 and the marks of
2026-11-27, `saatli/entry_A-dial.md` (the loop), `pipeline/_explore/hour_light/BLIND_ROUND1.md`. The **puzzle
ledger** is generated, not written: `pipeline/design/ledger.py` → `previews/design/puzzle_ledger.json`, `.md`,
`novelty_curve.png`, `ledger_check.txt`. It reads `pipeline/design/data/books.json` today and the chapters'
`ledger` blocks when they exist (requests.md RQ-8), so it cannot drift from the scene data once there is scene data.*

> **Sahibi için yarım sayfa.** Her sabah bir bulmacadır ve her birinin tek bir "aha"sı vardır: bir cümlede
> söylenebilen bir hile. Bu kitap her bulmacanın hilesini, hangi iki kuralı birbirine düşürdüğünü, önceki hangi fikri
> büktüğünü ve kırk gün içindeki yerini yazar; denetim betiği her çalışmada sınar (altı ve sekiz hanede **yeşil**).
> **Yabancılar okudu (1. kör tur):** fırıncının "Ekşi Maya"sı **geçti** (beşte dördü hileyi kendi sözüyle söyledi,
> şaşırtıcılık 4/5, sıkıcılık 1,4/5). Nebahat'ın günündeki "Feride'nin Fenerleri" **kaldı** (beşte biri; şaşırtıcılık
> 2/5; dördü "ilk bulmacanın tekrarı" dedi): çünkü bakkalla bekçi doğru lambalarla kendiliğinden çıkıyordu, okunacak
> bir şey kalmıyordu. Kitabın kendi kuralıyla yıldızını kaybetti ve **yürü-bak** sahnesi oldu. Yerine aday bir bulmaca
> yazdım: **"Öbür Yarı"**: planda yalnız saatler var; kapılar kapalı; oyuncu tacın rakamını okuyup kadranın öbür
> yarısını dolaşarak (20.00 = VIII'in kapısı, 24.00 = XII'ninki) kimin kapısını çalacağını bulur. İkinci kör turda
> geçerse yıldızı alır. Bu denetimler etiketlerimin tutarlılığını kanıtlar; bulmacaların iyi olduğunu yabancılar söyler.

---

## 1. The ledger (one line per ★ puzzle; generated table in `previews/design/puzzle_ledger.md`)

| id | Puzzle (household, date) | The trick in one sentence | Rules it sets against each other | What earlier idea it twists | Novelty / difficulty [P] | Proof |
|---|---|---|---|---|---|---|
| M0 | *Kedinin Akşam Yemeği* (prologue, 7 Oct) | Put an evening on the doorstep and the cat goes to her supper, leaving the key she was lying on. | R3 pool + R6.3 routine | — (the template) | 1 / 1 | P_saatli.sol#P2, needs RQ-4 |
| M1 | *Ekşi Maya* (Rahmi, 8 Oct) | Carry the dead starter **out** of the light that has kept it so time can reach it, then bring the baker's four o'clock back into his room with Lokum so the living man is there to smell it. | R6.7 kept light stops time-counters + R4 rooms + R5.2 | M0 changed a routine with light; here light has **stopped** a thing and the answer is to take light away | 2 / 3 | rahmi_morning.sol (RQ-9) |
| M2 | *Gece Defteri* (Cevdet, 9 Oct, 22:00) | Light a sleeping man's way through two rooms and a step with morning light under a night sky, so his sleepwalking morning half opens the book he cannot open awake. | R17.4 sleepwalker + R4 rooms + R3.6 wrap (his own lamp is the wrong one) | M1's rooms: three spaces need three sources | 3 / 4 | cevdet_morning.sol |
| M3 | *Kulübe ve Öğle Nöbeti* (Hayri, 13–14 Oct) | By day, carry his midnight in your own hand so his shadow can stand up and walk the round he no longer dares, stopping where your light stops. | R16.4 loose shadow + R3.3a carried lantern (counts only grounded) | M2 lit a fixed route for a walker; here **you are** the moving light, and you give up the iron to carry it | 4 / 4 | hayri_morning.sol |
| M4 | *Beyaz* (Meliha, Ramazan) | Make one corner of her room evening and keep her chair morning, by a quarter metre: the margin of "the nearer flame wins" is the lock. | R5.2 margin + R6.3 (her routine packs the dress) | M1's two hours in one room made a seam; here two hours in one room **fight**, and the border is a hand's width | 5 / 5 | meliha_morning.sol |
| M5 | *Dolambaç* (İsmail, Ramazan) | People are walled by routines, not light: make both his detours read evening at two in the afternoon, one behind a door, so the only way left is past the shop. | R13 fixtures by a neighbour's hour + R4 portal | M0's routine-by-light, applied to a **neighbour** (a dark household) as a tool; the person helped is never touched by light | 6 / 5 | ismail_morning.sol |
| M7 | *Dört Saat* (the town, 31 Oct) | Hold four hours on one street at once, one per door, none spilling onto its neighbour, so four people who never share an hour stand at their windows together, each with a clock set back. | R5.2 margin ×4 + R4 + R21 (kept lamps) | M4's margin four times + M5's dark households as players; the clocks in their hands **state** each hour (the one place same-half hours are read, BLIND_ROUND1 lesson 2) | 8 / 8 | four_hours.sol |
| M6 | *Feride'nin Fenerleri* (Nebahat's day, 13 Nov) — **no longer a ★: walk-and-look** | (as signed) the neighbours bring the right lamps; from the tower the five lamps are a pattern of seams | R2.2 + R12 | — | 3 (design 7) / 3 | blind round 1: trick stated **1/5**, surprise 2.0, fair 3.6, dull 3.2 |
| *M6b* | ***Öbür Yarı* (candidate ★, day 39)** | His plan lists only hours and nobody brings a flame unasked: read each door's crown and go round the other lap of the dial to know whose fire carries the hour (20.00 is the door of VIII, 24.00 the door of XII); what the town cannot give, strike yourself. | R22 öbür yarı + R12 the numerals + R1 match | M7 read four hours from clocks in people's hands; here the hours are read off the town's own doors, on the lap the plan does not say | 6 / 4 | feride_lamps_b.sol; blind round 2 |
| *S1* | *Hah!* (Hilmi, stretch) | Beat his wife's dawn habit at his own bench with a nearer lamp lit at seven in the evening, before she comes for him at eleven. | R5.2 nearest + R3.4 per-entry anchor | M4's nearer-wins used to **win** rather than to split; the deadline is a person's walk | 5 / 4 | hilmi_morning.sol |
| *S2* | *İlk Sayfa* (Saniye, stretch) | Let her light her own lamp, then give it your hour: rekindled, her own flame keeps the night of the page. | R1.4 rekindle + R3.5 hysteresis | every earlier morning fought a person's flame; here you **let it be lit** and change its hour | 7 / 6 | saniye_morning.sol |

Novelty and difficulty are my design steps (1–10); after a blind round the strangers' surprise score moves the novelty (M6: 7 → 3 at surprise 2.0 of 5; M1 stays at 2, its place on the curve, with surprise 4.0 of 5), drawn in `previews/design/novelty_curve.png`. Difficulty drops
deliberately on day 39 (the last morning before the finale is the town, not a wall).

**Check results (`ledger.py`, closing pass 2026-11-28):** run on the **signed stars** (M6 out) and again **with the
candidate** M6b. Six: 7 stars, 7 distinct tricks (8 and 8 with M6b); every household morning a distinct aha; no two
consecutive share a centre verb; act P adds *pool drives routine*, act I *light freezes time, midnight, noon*, act II
*margin lock, neighbour's routine as a wall*, act III *four at once with the clock change* (+ *the town's dial read on
both laps* with M6b); the last third carries the clock change (M7). Eight: 9 stars (10 with M6b), same passes; **R5.2
(nearest wins) carries three puzzles (M4, S1, M7): at the edge**. 0 FAIL, 0 WARN. At six, Nebahat's day has **no ★
until M6b passes**: her household's aha is then only her reunion's hidden gate (SEAMS), which is honest but thin.

## 2. How each household breaks entry A's loop

Entry A's loop is *set the sky to a number, watch the routine, find what is missing, carry an hour into shade*. M0
**is** that loop (the prologue teaches it). After it, each breaks it at a different joint:
- **M1** runs it backwards: the hour is first taken **away** from the thing (into the sky's hour) and only then is an
  hour carried in, to bring the person, not to change the thing.
- **M2** sets the sky to **night** and the person comes to the thing; nothing is carried into shade.
- **M3** makes the carried hour a **moving room**; the routine is a shadow's.
- **M4** finds no hour at all: it finds a **distance**.
- **M5** never touches the person with light: it changes a **neighbour's** hour.
- **M7** runs **four** routines at once; the reward is a picture of the town.
- **M6b** watches no routine and carries nothing into shade: the solve is **reading** the town's numerals on the lap the
  plan does not say (M6 as signed broke the loop only by being an errand).

## 3. What makes a morning survive BLIND_ROUND1

The first blind round of the mechanic taught three things that every morning above is built to survive:
1. **Night inside day reads; a carried hour from the same half of the day does not (0/5).** So no morning's solution
   depends on a stranger seeing the difference between two morning hours by light. Where two morning hours meet (M4,
   M7, S1) the hour is read through **a person doing a thing** (the dress on the form, Hilmi's tavla, four people at
   four windows with clocks in their hands), never through the light's colour.
2. **The flame must be the visible sun of its pool.** Every solving flame in this book is a thing on screen the player
   placed or carried (Lokum on a disc, a lamp moved to a shelf, a lantern in her hand); no solution rests on a pool
   whose source is off frame. M3's carried lantern is the case where the pool *walks with* its sun.
3. **Day needs shade** (SAATLI 4.6): every evening-in-day morning is staged in shade the camera sees (M3 under the
   plane tree and the arch; M4 indoors; M5's barn; S1 under the cumba).

## 4. The cut rule, and the two mornings most at risk

**The rule (AD-05, binding):** a puzzle that two reviewers call "fair but dull" is reworked once; called it again, it
is cut. The reviewers are (a) the blind aha readers (the "was it dull?" question), (b) the owner's playtest at M3.
- **M6 *Feride'nin Fenerleri*: the rule has been applied.** As signed it was a collection, and its aha a picture. Blind
  round 1 (`previews/design/blind/round1/SCORES.md`): the trick (matching each lamp's hour to the house of that number)
  was stated by **1 of 5** readers (2 with a half); surprise 2/5 from all five; 4 of 5 called it a rerun of M1's
  tortoise move ("practice of a learned mechanic", "a gentler, more mechanical rerun"). The cause is in the strip: the
  grocer and the watchman **walked out with the right lamps**, so nothing was read. By this section as written, M6 is
  **cut as a puzzle** and kept as a walk-and-look beat (no ★): the lamps are still lit and the picture from the tower
  still happens, as the day-39 gathering it honestly is.
- **M6b *Öbür Yarı* (new candidate ★, not a re-run of M6).** The plan lists only hours, no names; the doors stay shut;
  after dark each crown throws its number on the wall; the player must read 20.00 as **eight on the other lap** and knock
  under VIII, 24.00 as twelve and knock under XII; the VI door stays shut (P-10: at six, Hilmi's household is dark) and
  she strikes 06.00 herself, noon too; sunset comes from his lantern. **No tortoise** (the reuse the readers named). It
  is the only morning whose solve is the other lap (R22), which hours one to five teach and nothing else asks.
  It gets the ★ only if blind round 2 passes it.
- **M3's kiosk half** (the stub falling from a coat by a kept midnight) is the same trick as M0 (a pool changes a
  routine) and is not counted as M3's aha; the noon escort is.

## 5. The aha test (blind, run by the director's workflow)

**Round 1** (`/tmp/q7_vfwtco`; answers filed verbatim in `previews/design/blind/round1/aha.json`, scored in
`SCORES.md` there). `page.txt` (the rules a player knows by then, no names), `1.txt` (M1 as a solve strip), `2.txt` (M6).
**Pass rule, written before any answer:** a puzzle passes when ≥ 4 of 5 readers state its trick in their own words.
M1's trick is stated when a sentence names both (a) taking the crock **out of** the lamp's light so that time passes for
it, and (b) bringing **the 4 a.m.** into the room so the baker is there; (a) alone is a half and does not pass. M6's
trick is stated when a sentence names **matching each lamp's hour to the house of that number**; "lighting five lamps at
the right hours" does not pass. Two puzzles whose sentences are the same for ≥ 3 readers fail together. "Dull" ≥ 4 from
≥ 3 readers counts as one "fair but dull" verdict.
**Result:** **M1 PASS 4/5** (surprise 4.0, fair 3.8, dull 1.4). **M6 FAIL 1/5** (surprise 2.0, fair 3.6, dull 3.2); no
"fair but dull" verdict (dull ≥ 4 from one reader). The readers' best words: M1, "Reading 'dead' as 'stuck at 3 a.m.' is
a real turn"; M6, "It is mostly a matching job: pair each hour with its obvious source." Two rules on the page were wrong
and cost fairness: rule 4 said the sky never goes past sunrise (R19 blocks only crossing sunrise forward), rule 8 never
taught the other lap (the grocer's lamp burned at 8 p.m.). Both are corrected in round 2's page.

**Round 2** (`/tmp/q7_ukayoa`; packet `pipeline/design/blind/packets/aha2/`): the corrected page (rule 4 states the
tooth; rule 8 teaches both laps; rule 1 adds that a flame lit from a flame carries its hour), `1.txt` M1 unchanged,
`2.txt` **M6b**. **Pass rule, written before any answer:** M1 as above (a re-check under the corrected page). **M6b counts
when the sentence names reading the doors' numbers to know whose flame carries each hour (20 → the eight's door, or 24 →
the twelve's, or "the hours are the house numbers on the other lap")**; "light each lamp from a flame of its hour"
without the doors' numbers does not count. Pass at ≥ 4/5. Further, M6b fails if ≥ 3 readers call it the same idea as
puzzle 1 (Q6), and the identical-statement and "fair but dull" rules stand. If M6b fails, Nebahat's day keeps no ★ and
the director decides between a third attempt and none (the cut rule allows one rework; M6b is a new puzzle, not M6
reworked, so this is its only round).

## 6. What waits on others

The `.sol` proof of every morning (RQ-9: st_sim cannot yet express a karaltı, a seam, a day or a side; today it solves
the three sandbox chapters, PASS, re-run 2026-11-28); the `availability` gate every routine-witness latch needs (RQ-4:
not only P2, but **every** Saatli morning latch reads a person's local hour); the ledger block in chapter data (RQ-8).
