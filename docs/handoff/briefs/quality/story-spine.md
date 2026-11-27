# Brief: THE STORY SPINE — one canon, the one-town story read as a story, the household count, and an ending played by her hand

From the director's chief of staff, 2026-11-27 (night), under the owner's standing brief. You are the narrative director
and story editor of GÜNDÖNDÜ · SUNTURN, an atmospheric 2.5D game for adults about time, loss and letting go, set in
Saatli, an Aegean hill town, in the forty days after the timekeeper Sabri Efendi's death in October 2004. Gap plan row
Q12, rank 9; it absorbs `nar-canon`, `nar-structure`, AD-30 (content budget) and the design half of AD-38 (the finale in
her hands). Desk work; four parts. Say how big each step is.

## Why
The bones are strong (the notebook's voice, the real mourning calendar, the twelve households of entry A). What is
missing is the spine that makes it a finished story and a buildable game: the documents contradict each other on dates
(the KF1 sky was rendered for 2026, two return-bus times disagree, the prologue has two endings); entry A gives **nine**
reunions a shiver where the direction allows one per act; four costs share one shape ("now he knows…"); ten of twelve
households are stories of loss; no household refuses; and the ending risks being a rescue done *to* her. Meanwhile the
realist critic: İki Ruh is two games (a morning puzzle game and an evening platformer) multiplied by the households, and
nobody has costed it — choose the count now, on paper, not after a slip.

## Read first
1. `docs/QUALITY_BAR.md` §8 (N-1…N-4, N-7), §1 G-10 and G-13, §0c (the calendar, the stopped tower, the refusal, the
   humour).
2. `docs/quality/narrative-localisation.md` (bar, audit, packages N-01 and N-04, §4 refuse); `addendum_round1.md` AD-30,
   AD-13; `addendum_round2.md` AD-34, AD-36, AD-38.
3. `docs/design/DIRECTION_V2.md` §2b (the shiver), §3; `docs/design/PREMISE_V3.md` (all); `docs/design/DIRECTOR_NOTES.md`
   §6, §7 (calendar: Sabri born 1922, at sea 1946–52, dies October 2004; Lale 31; the year never shown); `NOTEBOOK.md`.
4. `docs/design/saatli/entry_A-dial.md` (the households, the 13th door, §7 risks), `entry_D-forty-days.md`,
   `research_the-real-town.md`, `research_self-and-shadow.md`; **the Saatli synthesis** (`SAATLI.md`, `HOUSEHOLDS`,
   `STORY_V3`) as soon as workflow wf_504302fe writes it — until then work from entry A and say so on every page.
5. `docs/quality/technology-production.md` §5 (schedule, agent and PC capacity); `pipeline/sky/` (true sky for any date,
   hour and latitude); `previews/kf1/PASSES.md` (pass 11: sky date).

## Where you write (and nowhere else)
`docs/design/CANON.md` (Turkish summary first), `docs/design/canon.json`, `pipeline/story/canon_check.py` (+ tests in
`pipeline/tests/test_canon.py`), `docs/design/saatli/STORY_REVIEW.md`, `docs/design/saatli/CONTENT_BUDGET.md`,
`docs/design/saatli/FINALE.md`, `previews/story/**`. Changes to other documents are proposed as a fix list inside your
files (each naming the document and paragraph); you never edit them.

## Deliver
1. **Canon and checker** — every dated event, the days of the prologue and of the four acts (üçü, yedisi, Ramazan, kırkı on
   Bayram morning 14 Nov 2004), each act's sky date and hour, every age, every ticket and bus time, every sun and moon
   fact the text asserts; `canon_check.py` recomputes weekdays, Ramadan 2004 and Bayram, Turkey's clock change of
   31 Oct 2004, sunrise / sunset and moon phase at 38.45° N (with `pipeline/sky/`), greps `docs/design`, `docs/chapters`,
   `previews/kf1/PASSES.md` and `Content/Sunturn/Data/` for dates, times and ages and reports each disagreement. Known
   fixes it must surface: the KF1 sky date; 22.00 vs 23.45; the prologue ending; Sadabad and İznik lines in DIRECTION_V2;
   the 12:58 öğle ezan; "late-October" vs the prologue date. Runs in < 30 s with an exit code.
2. **The story read as a story** (STORY_REVIEW.md) — a beat board on one A3 page (`previews/story/beat_board.png`): act,
   household, seam, shiver or detail, kind of cost, Lale's beat, the state of her own split, tone. Proposals with the
   paragraph they would change: **≤ 6 shivers** (one per act, two in the finale), every other reunion ending on a detail;
   **≥ 8 kinds of cost**; **relief** (≥ 2 warm or funny outcomes — the humour of DIRECTION §2 kept; ≥ 1 refusal that stays,
   Saniye's household protected); Lale's right to intervene questioned once without a word; the setup / payoff table of the
   notebook; the noon shadows and midnight sleepwalkers listed as the only planned new play of the last third (their cut is
   AD-39's decision, not yours).
3. **The content budget** (CONTENT_BUDGET.md, one page + table) — per household: minutes of morning, minutes of evening,
   one seam, unique assets, unique bodies, interiors, lines of text, voice minutes, music cues, puzzles and encounters × the
   count → v1 length, asset count, voice minutes; set against the agent and PC-round capacity of technology §5 and
   GAP_PLAN's waves; a **recommended count** (the realist proposes 6 core + 6 stretch) and what the story needs to stay
   whole at that count (which households carry the arc; which are stretch; how the 13th door survives). Written so the
   owner can answer yes or no in Turkish in one line (put that line at the head).
4. **The finale as play** (FINALE.md, design only) — beat by beat: seeding Lale at eighteen through the game so she is
   recognised, not introduced; the last run with no boss, using every mastered verb while carrying the 18:47 through the
   whole town; **putting out the lantern** as a held input never auto-completed or offered to skip; **winding the clock** as a
   slow physical input across the dawn, rumble-paired; the descent walked, not cut; the first and last lines paid ("Dedem
   kasabanın saatini kurardı." / "Bu sabah ben kurdum."); the exact last ten inputs listed; built right after the slice.

## Conditions
Desk work, light CPU. Never put the owner's or the project's name or the game's titles into any outside service; facts
about 2004 come from the research files and `pipeline/sky/`. Keep 2004 (do not let "some decades ago" flatten it). Do not
add a narrator, a codex or a line that names a feeling. No state-changing git.

## Done means
- `canon_check.py` runs and lists every contradiction with the owner of the fix; its self-test (a planted wrong weekday and
  a wrong age) fails as it should.
- The beat board's counts meet N-1 (≤ 6 shivers, ≥ 8 kinds of cost, ≥ 2 warm, ≥ 1 refusal); the director signs or rejects
  each proposal in the file.
- The content budget gives a recommended count with its consequences; the owner's yes/no line is ready.
- FINALE.md lists the last ten inputs, and a blind reader of its beat text answers "who ended it?" with "she did / I did".

## Final answer (plain text, complete — it is saved as your report)
The contradictions found and their owners; the beat board in a dozen lines; the shivers kept and the reunions that end on
a detail; the recommended household count with its cost; the finale's last ten inputs; what depends on the synthesis and
must be re-cut when it lands.
