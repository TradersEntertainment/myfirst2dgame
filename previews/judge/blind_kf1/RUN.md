# Blind round — how to run it

Discipline: `frame` · viewers: 5 · neutral folder: `/tmp/v280b03` (pictures only).

1. Start 5 fresh agents, **one per viewer**, with no project context: Agent tool, subagent type
   `Explore` (it does not receive the project's instruction file). Never mention the project, the game or
   its folders in any message; do not say what the pictures are or what the test is for.
2. Give each the text of `PROMPT.txt` **verbatim** (nothing before, nothing after). Ask for plain text.
3. Paste each answer **verbatim** into `answers/V1.txt` … `answers/V5.txt` (first line may say the
   agent id and the time; nothing else added).
4. Score: `cd pipeline && /opt/sunturn/venv/bin/python -m judge blind score --results ../previews/judge/blind_kf1 [--intent F]`
   and read `blind_report.jpg` (intents and pass marks come from `--intent`, else `intent.json` beside the key,
   else the key). The tallies are aids; the evidence is the sentences: every counted, unclear and
   "about someone else" sentence is printed in full under its mark, per viewer. A red "could not split" row
   means an answer was not scored (exit code 1): fix its markers or split it by hand. Read
   `docs/quality/JUDGE_KIT.md` → "Reading a blind sheet". Then delete the neutral folder.

If the neutral folder is gone (a reboot clears /tmp), prepare again with the command in `key.json` → "command".

## Scored 2026-11-28 (after the scorer fix)

The answers are in `answers/` (verbatim, unchanged). The morning's sheet was wrong (Part 2 all 0/5 from a
numbering fault; a false PASS on "names a woman" from sentences about the neighbour). Re-scored with the fixed
scorer and the subject-scoped intents in `pipeline/judge/intents/kf1_a_frame.json` (`intent.json` here is the
round's original, unscoped record):

    cd pipeline && /opt/sunturn/venv/bin/python -m judge blind score --results ../previews/judge/blind_kf1 \
        --intent judge/intents/kf1_a_frame.json

Result (equal to the recorder's hand-count): woman for the heroine 0/5 (5 about the neighbour, 4 unclear), man
5/5, adults 5/5, night 5/5, lantern 5/5, clock 5/5 (4 hedged: "a round clock or sign"), the neighbour at the
window 5/5, dawn or morning 0/5; banned: V2 "fairy-tale" (counted), V1 "older kids could enjoy it" (flag).
