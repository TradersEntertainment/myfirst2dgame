# Blind round — how to run it

Discipline: `fx` · viewers: 5 · neutral folder: `/tmp/v7fff5e` (pictures only).

1. Start 5 fresh agents, **one per viewer**, with no project context: Agent tool, subagent type
   `Explore` (it does not receive the project's instruction file). Never mention the project, the game or
   its folders in any message; do not say what the pictures are or what the test is for.
2. Give each the text of `PROMPT.txt` **verbatim** (nothing before, nothing after). Ask for plain text.
3. Paste each answer **verbatim** into `answers/V1.txt` … `answers/V5.txt` (first line may say the
   agent id and the time; nothing else added).
4. Score: `cd pipeline && /opt/sunturn/venv/bin/python -m judge blind score --results ../previews/fx/flame/blind/round1 --intent F`
   where F is a subject-scoped intent file (`pipeline/judge/intents/kf1_a_frame.json` is the worked example;
   without `--intent`, `intent.json` beside the key, else the key). An identity mark (woman / man) with no
   `subject` is REFUSED: no tally, the check `blind.identity_unscoped` fails, exit 1. Read `blind_report.jpg`. The tallies are aids; the evidence is the sentences: every counted, unclear and
   "about someone else" sentence is printed in full under its mark, per viewer. A red "could not split" row
   means an answer was not scored (exit code 1): fix its markers or split it by hand. Read
   `docs/quality/JUDGE_KIT.md` → "Reading a blind sheet". Then delete the neutral folder.

If the neutral folder is gone (a reboot clears /tmp), prepare again with the command in `key.json` → "command".
