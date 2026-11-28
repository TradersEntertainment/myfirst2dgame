# Blind round — how to run it

Discipline: `frame` · viewers: 5 · neutral folder: `/tmp/v280b03` (pictures only).

1. Start 5 fresh agents, **one per viewer**, with no project context: Agent tool, subagent type
   `Explore` (it does not receive the project's instruction file). Never mention the project, the game or
   its folders in any message; do not say what the pictures are or what the test is for.
2. Give each the text of `PROMPT.txt` **verbatim** (nothing before, nothing after). Ask for plain text.
3. Paste each answer **verbatim** into `answers/V1.txt` … `answers/V5.txt` (first line may say the
   agent id and the time; nothing else added).
4. Score: `cd pipeline && /opt/sunturn/venv/bin/python -m judge blind score --results ../previews/judge/blind_kf1 --intent judge/intents/kf1_a_frame.json`
   (`--intent` is needed: `intent.json` here is the round's original, unscoped record, and its woman / man marks
   are REFUSED without it: no tally, `blind.identity_unscoped` fails, exit 1). Read `blind_report.jpg`. The tallies are aids; the evidence is the sentences: every counted, unclear and
   "about someone else" sentence is printed in full under its mark, per viewer. A red "could not split" row
   means an answer was not scored (exit code 1): fix its markers or split it by hand. Read
   `docs/quality/JUDGE_KIT.md` → "Reading a blind sheet". Then delete the neutral folder.

If the neutral folder is gone (a reboot clears /tmp), prepare again with the command in `key.json` → "command".

## Scored 2026-11-28 (after the scorer fix, second pass)

The answers are in `answers/` (verbatim, unchanged; `intent.json` unchanged too). The morning's sheet was wrong
(Part 2 all 0/5 from a numbering fault; a false PASS on "names a woman" from sentences about the neighbour).
Re-scored twice with the fixed scorer; the second time after an independent verifier's hand count and fooling
answers (unknown numbering, a woman in a doorway, "no doubt it is a storybook scene", a short blob):

    cd pipeline && /opt/sunturn/venv/bin/python -m judge blind score --results ../previews/judge/blind_kf1 \
        --intent judge/intents/kf1_a_frame.json

Result (exit 1; equal to the recorder's and the verifier's hand counts): woman for the heroine 0/5 (5 about the
neighbour, 4 unclear), man 5/5, adults 5/5 (Part 1 3/5, Part 2 5/5), night OR evening 5/5 (a merged mark;
night alone 4/5: V3 never says night; evening alone 4/5: V2 never says evening), lantern 5/5, clock 5/5 (4
hedged: "a round clock or sign"), the neighbour at the window 5/5, dawn or morning 0/5; banned: V2 "fairy-tale"
(counted), V1 "older kids could enjoy it" (flag), V1 "nothing childish, bright or cartoonish" (negated). Every
answer split by p.q into questions 1-8. Failing checks: blind.woman_part1, blind.man_any, blind.banned_viewers.

Without `--intent` the same command now refuses the two identity marks (n/a, `blind.identity_unscoped` FAIL,
exit 1) instead of printing woman 5/5. The sheet prints every counted, unclear and "about another" sentence in
full under its mark; it does not print every clause of the answers (read `answers/` for that).
