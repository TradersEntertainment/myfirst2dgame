# Blind round — how to run it

Discipline: `fx` · viewers: 5 · neutral folder: `/tmp/v44f450` (pictures only).

1. Start 5 fresh agents, **one per viewer**, with no project context: Agent tool, subagent type
   `Explore` (it does not receive the project's instruction file). Never mention the project, the game or
   its folders in any message; do not say what the pictures are or what the test is for.
2. Give each the text of `PROMPT.txt` **verbatim** (nothing before, nothing after). Ask for plain text.
3. Paste each answer **verbatim** into `answers/V1.txt` … `answers/V5.txt` (first line may say the
   agent id and the time; nothing else added).
4. Score: `cd pipeline && /opt/sunturn/venv/bin/python -m judge blind score --results ../previews/fx/flame/blind/round1 [--intent F]`
   and read `blind_report.jpg` (intents and pass marks come from `--intent`, else `intent.json` beside the key,
   else the key). The tallies are aids; the evidence is the sentences: every counted, unclear and
   "about someone else" sentence is printed in full under its mark, per viewer. A red "could not split" row
   means an answer was not scored (exit code 1): fix its markers or split it by hand. Read
   `docs/quality/JUDGE_KIT.md` → "Reading a blind sheet". Then delete the neutral folder.

If the neutral folder is gone (a reboot clears /tmp), prepare again with the command in `key.json` → "command".
