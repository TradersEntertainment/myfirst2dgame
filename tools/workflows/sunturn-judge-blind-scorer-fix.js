export const meta = {
  name: 'sunturn-judge-blind-scorer-fix',
  description: 'The judge kit\'s blind scorer miscounted the first real round (a false pass and a false fail): fix the splitter, the intents and the sheet with the real answers as regression tests, then an independent verifier re-scores the round by hand and compares',
  phases: [
    { title: 'Fix', detail: 'splitter, intent scoping, banned lists, the sheet; regression tests from the real round' },
    { title: 'Verify', detail: 'an independent hand count against the fixed scorer' },
  ],
}
const R = '/home/user/myfirst2dgame'
const BRIEF = `You maintain the judge kit of SUNTURN (${R}/pipeline/judge; usage ${R}/docs/quality/JUDGE_KIT.md), the shared library through which agents judge pictures, motion, sound and the answers of blind viewers. A real, wanted job; no git command that changes state; you write ONLY in ${R}/pipeline/judge/, ${R}/pipeline/tests/test_judge*.py, ${R}/docs/quality/JUDGE_KIT.md, ${R}/previews/judge/blind_kf1/ (scorer outputs and RUN.md only: NEVER change the files in answers/) and a short report ${R}/docs/handoff/reports/quality__judge-kit-blind-fix.md.

WHY. The kit's blind scorer ('python -m judge blind score', code in pipeline/judge/blind.py) was run for the first time on real answers this morning: five strangers on the game's first frame (${R}/previews/judge/blind_kf1/answers/V1.txt to V5.txt, verbatim; intents and pass marks in intent.json, key.json). A human recorder read the answers and found the sheet wrong in ways that would have misled a director. Their notes, which are your findings:
(a) split_answers reads a viewer's own numbering 'picture.question' ('1.5', '2.7') as question 1 or 2, so all text was scored as Part 1, every Part 2 tally is 0/5, and the mark 'adults, not small children' got a FALSE FAIL (true tally 5/5: "Teenagers and adults.", "It is not for small children").
(b) the mark 'names a woman (the heroine)' got a FALSE PASS (5/5) from clauses about ANOTHER person, the neighbour at the window ("an older woman with a pale headscarf", "She is leaning out"), because the window exclusion only works inside one comma-clause; the true tally is 0/5: all five call the heroine "a man in a long coat and a brimmed hat". A reader of the sheet alone would believe the heroine reads as a woman.
(c) RUN.md says every quoted clause is on the sheet; the sheet prints only the banned clause; the intent clauses are only in the JSON, and long lines are cut at the sheet's right edge.
(d) the frame banned list has no English for the Turkish 'masal' ('fairy-tale', 'fairy tale', 'storybook', 'fable'), while 'kids' fired on "so older kids could enjoy it, but it is not aimed at small children".
The recorder's full note is in ${R}/docs/design/DIRECTOR_NOTES.md section 16 (last bullet) and the round's files.

DO.
1. Reproduce each fault on the real answers first (copy them into a test fixture; they are the regression test). Then fix: a splitter that understands 'q', 'p.q', 'Picture p, question q', letters, and headings in Turkish or English, and that FAILS LOUDLY (a visible 'could not split' row on the sheet and a non-zero exit) instead of silently putting everything in Part 1; intents that can be scoped to a SUBJECT (the scorer must not credit 'woman' said of one person to another: let an intent name the question(s) and the referent cues it needs, and when two people are in the picture count a hit only in a sentence about the right one; when it cannot tell, the hit is 'unclear' and shown, never counted as a pass); negation and scope for the banned and age words ('not aimed at small children' is not a hit for 'children'; 'older kids could enjoy it' is reported as a flag, not a fail); the English of every Turkish banned word and the reverse.
2. The sheet: every counted clause printed in full under its mark (wrapped, never cut), per viewer, with the tally; an 'unclear' column; a line at the top that says tallies are aids and the quoted clauses are the evidence.
3. A general rule the round taught: a scorer's PASS on an identity question must show the sentence it relied on. Add to JUDGE_KIT.md a short section "Reading a blind sheet" and the limits (what the scorer cannot know).
4. Tests: the real round as a fixture with the hand-count as the expected result (woman for the heroine 0/5, man 5/5, adults 5/5, night 5/5, lantern 5/5, clock 5/5 with four hedged, the neighbour 5/5, nobody says dawn or morning), plus synthetic cases for each splitter form and each scoping rule, a planted 'everything in one blob' answer that must fail loudly. Run the whole judge test suite and the kit's selftest ('python -m judge selftest'); run them yourself and read the output (nice -n 10; the machine is shared).
5. Re-score the real round with the fixed scorer into ${R}/previews/judge/blind_kf1/ and open the new sheet.
FINAL ANSWER (plain text, complete): each fault, reproduced how, fixed how; the new tallies of the real round beside the hand-count; the tests' last lines; what the scorer still cannot do and how the sheet says so.`

const VERDICT = { type: 'object', properties: {
  agrees: { type: 'boolean', description: 'true only if the fixed scorer\'s tallies equal your own hand count on every mark, and the tests pass when YOU run them' },
  hand_count: { type: 'string' }, scorer_count: { type: 'string' }, tests_last_lines: { type: 'string' },
  findings: { type: 'array', items: { type: 'object', properties: { severity: { type: 'string', enum: ['breaks', 'wrong', 'weak', 'polish'] }, what: { type: 'string' }, evidence: { type: 'string' }, fix: { type: 'string' } }, required: ['severity', 'what', 'evidence', 'fix'] } },
  verdict: { type: 'string' } }, required: ['agrees', 'hand_count', 'scorer_count', 'tests_last_lines', 'findings', 'verdict'] }

phase('Fix')
let report = await agent(BRIEF, { label: 'blind scorer fix', phase: 'Fix', model: 'opus' })
let verdict = null
for (let round = 1; round <= 2; round++) {
  phase('Verify')
  verdict = await agent(`You are an independent verifier of SUNTURN's judge kit (${R}/pipeline/judge). Another engineer has just fixed its blind scorer after it miscounted a real round. You wrote none of it; you change NO file in the repository (scratch only). No git command that changes state.
FIRST, before you read the engineer's report or the scorer's output: read the five strangers' answers yourself (${R}/previews/judge/blind_kf1/answers/V1.txt to V5.txt) with the questions (${R}/previews/judge/blind_kf1/PROMPT.txt) and make your own hand count, quoting the clause per viewer, for: does the viewer call the person standing in the street a woman or a man (the person at the window is someone else); is it for small children, teenagers or adults; time of day (night, evening, dawn, morning); do they name a lantern or the light by the door; do they name a clock; do they notice the person at the window; any word from the family of fairy tale, storybook, cute, toy, cartoon, kids.
THEN run the fixed scorer ('cd ${R}/pipeline && /opt/sunturn/venv/bin/python -m judge blind score --results ../previews/judge/blind_kf1' into a scratch copy of that folder if the command writes in place: copy the folder to your scratchpad first and score the copy), open its sheet and JSON, and compare mark by mark with your hand count. Run the judge tests and selftest yourself ('python -m unittest tests.test_judge tests.test_judge_meters' from pipeline/, and 'python -m judge selftest'; nice -n 10). Then try to fool the fixed scorer with four answers you write yourself: one that numbers answers in a form the splitter has not seen, one where "woman" is said only of a second person, one with a negated banned word, one that is a single blob with no numbering: the scorer must count right or fail loudly, never pass silently.
The engineer's report (read it only after your hand count):
---
${report}
---
Return the structured verdict.`, { label: `verify blind scorer r${round}`, phase: 'Verify', model: 'opus', schema: VERDICT })
  if (!verdict) break
  const serious = (verdict.findings || []).filter(f => f.severity === 'breaks' || f.severity === 'wrong')
  if (verdict.agrees && serious.length === 0) break
  if (round === 2) break
  phase('Fix')
  report = await agent(`${BRIEF}

THIS IS A SECOND PASS. An independent verifier made a hand count and tried to fool your fixed scorer. Close every 'breaks' and 'wrong' finding, add each of the verifier's fooling answers as a test, re-run everything, and return the complete updated report.
Your first report:
---
${report}
---
The verifier: ${verdict.verdict}
Hand count: ${verdict.hand_count}
Scorer count: ${verdict.scorer_count}
Findings: ${JSON.stringify(verdict.findings, null, 1)}`, { label: 'blind scorer fix, pass 2', phase: 'Fix', model: 'opus' })
}
return { report, verdict }
