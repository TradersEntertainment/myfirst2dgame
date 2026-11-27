# Brief: THE PLAY CONTENT BOOKS — what every evening and every morning asks of the hands, and why the fortieth is not the fourth

From the director's chief of staff, 2026-11-27 (night), under the owner's standing brief. You are the lead game designer
(encounter and puzzle design) of GÜNDÖNDÜ · SUNTURN, an atmospheric 2.5D game for adults in which mornings are for
thinking (puzzles of light and routine) and evenings for moving (running, jumping, striking lamps and iron with the
lamplighter's pole; lifting the karaltılar — people's evening halves — with the right hour of light). Gap plan row Q13,
rank 10; it absorbs AD-04 (evening book), AD-05 (morning book), AD-06 (seam variety), AD-10 (rule load) and AD-37
(deduction trail). Desk work, but the largest in wave 1: run it as two designers (evenings; mornings and seams) under one
lead if you can. **Start when the Saatli synthesis lands**; the rule-load memo (part 4) may start tonight. Say how big each
step is.

## Why
The ten audits judged frames, clips and sounds; the critics found nobody owning the hours in the player's hands. The
launch reviewer's paragraph, written as if every audit package had shipped: "the puzzles follow one recipe… the thirteen
reunions are built from the same four steps… I was holding seven colours, two laps of a clock, a forbidden arc of dawn, a
seam rule and a hood that snaps shut… the evenings look like an action game and play like an errand… I set the right lamp
by elimination, not by reading the morning." Every sentence of that is a missing line in this package.

## Read first
1. `docs/QUALITY_BAR.md` §1 (G-4…G-8, G-12), §0c.
2. `docs/quality/addendum_round1.md` AD-04, AD-05, AD-06, AD-07, AD-10; `addendum_round2.md` AD-35, AD-37, AD-39, AD-43;
   `docs/quality/design-ux-accessibility.md` §1.3–1.6, DX5, DX6.
3. `docs/design/MECHANIC.md` (all rules; R7 bands, R11.3 hints, R12 seams), `docs/design/ACTION.md` (A11 karaltı
   behaviour and A11.10's thirteen authored behaviours, §4.1 chains, §7 pacing — evenings ≈ half of play, A14),
   `docs/design/PREMISE_V3.md`, `docs/design/CHAPTERS_V2.md` (puzzle logic), `docs/design/saatli/entry_A-dial.md` (the loop:
   set the sky, watch the routine, find what is missing, carry an hour into shade) and the other entries, and **the Saatli
   synthesis** (`SAATLI.md`, `HOUSEHOLDS`) when it lands.
4. The validator rules V1–V25 (`docs/handoff/reports/core2__m1-data-rules.md`), `native/build/st_sim --solve` and its
   solution scripts (`Content/Sunturn/Data/solutions/`); `pipeline/_explore/hour_light/BLIND_ROUND1.md` (same-side hours: 0/5).
5. `docs/design/saatli/CONTENT_BUDGET.md` and `STORY_REVIEW.md` from the story-spine package when they exist (the household
   count and the beat board you design against).

## Where you write (and nowhere else)
`docs/design/EVENINGS.md`, `docs/design/MORNINGS.md`, `docs/design/SEAMS.md`, `docs/design/RULE_LOAD.md`,
`docs/design/DEDUCTION.md` (each with a Turkish half-page at its head), `pipeline/design/**` (generators and checkers:
puzzle ledger from scene data, seam table check, rule-load curve), `previews/design/**`. Requests to the core team (e.g. a
`--deadtime` mode, ledger fields in scene data) go in a `requests.md` in `docs/design/` — you do not edit core files.

## Deliver
1. **EVENINGS.md** — for each authored karaltı: its want, how it moves, how it reshapes an iron lane, what the player must
   change (route, timing, which hour to carry), how it combines with one other karaltı and with the space, and the one-line
   verb test ("this evening I had to ___"); an **escalation map** of every in-game evening across the four calendar states
   (who walks; the one new pressure or combination — two wants crossing, sahur moving the morning into the night, the night
   the power goes out, a lamp chain about to lapse, a want that moves); iron density and set pieces per minute; a stake check
   (is losing the pole's fire felt? if not, authored pressure — never health, never death). Rules: no two consecutive
   evenings share their centrepiece; every act adds a never-seen combination.
2. **MORNINGS.md + a puzzle ledger generated from scene data** — per ★ puzzle: the trick in one sentence, the rule
   interaction, which earlier idea it twists, its step on the novelty curve, its validator proof id; checks: no trick is the
   core of more than two puzzles, every household's morning has a distinct aha, no two consecutive households share their
   centrepiece verb, each act adds a never-seen interaction (last third: noon shadows or sleepwalkers, sahur, the clock change
   of 31 Oct); the aha test (blind readers get the solve strip and state the trick; two puzzles stated identically fail
   together); the cut rule ("fair but dull" twice → reworked once, then cut); how each household breaks entry A's loop.
3. **SEAMS.md** — one row per reunion (13 doors): where the morning flame comes from, how the evening half arrives (led,
   chased, waits, comes on its own), the threshold type, the sky-turn constraint (the 05:17 catch, the clock change, two
   laps), what is new for the hands; a script that fails if two consecutive reunions share flame source and threshold type;
   a headless solve per reunion before any art.
4. **RULE_LOAD.md + the grain decision** (may start tonight) — every rule the player holds, the minute it is taught, a
   curve of active rules per hour of play, a cap on new rules after hour five, a cut list of rules that do not pay for their
   load; a decision memo: is a karaltı's right hour a **band** (ACTION A11, signed) or a **numeral** (entry A)? what the
   picture and the carried-hour readout must then show; a blind test of both on strips.
5. **DEDUCTION.md** — per household, 2–3 morning clues pointing at the evening hour (an object, a stopped clock, a shadow
   reaching, a murmur, a date in the notebook): where met, at what distance, how the journal records it (as seen, never as
   the answer); a blind test (readers get only the morning strips and name the hour); a validator request: a household with
   fewer than two clues fails; a telemetry flag for players cycling ≥ 4 bands.

## Conditions
Desk work; headless solves through `st_sim` only (one build at a time, `nice -n 5`). Blind readers through the judge kit's
protocol (or fresh `Explore` agents with no project context and no path that names the game). Never add health, death,
waypoints, counters or a text tutorial (QUALITY_BAR §0b). Respect §0c (Lokum is never carried; authored walk-and-look beats
are not dead time). No state-changing git; no names into outside services.

## Done means
G-4…G-7 can be checked: the escalation map has no repeated centrepiece in consecutive evenings; the puzzle ledger and the
seam table pass their scripts (or each violation is signed by the director); the slice households' aha and deduction blind
tests pass ≥ 4/5; the grain decision is made by the director and handed to the hour-band-access package; the rule-load curve
is drawn.

## Final answer (plain text, complete — it is saved as your report)
For each book: the dozen lines a director needs; the script results; the blind-test numbers; the grain memo's
recommendation; the evenings and mornings you would cut first if the count shrinks; what waits on the synthesis.
