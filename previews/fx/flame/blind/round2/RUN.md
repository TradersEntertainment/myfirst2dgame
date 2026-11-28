# Blind round 2 (close-ups) — how to run it

Question: **"fire, or a glowing shape?"** for 15 lettered close-up cells (every burning flame type, three
burning states, the bulb and the tube as controls). Neutral folder: `/tmp/q7m3k2` (one picture, `1.png`).

1. Start 5 fresh agents, one per viewer, with no project context: Agent tool, subagent type `Explore`. Never
   mention the project, the game or its folders; do not say what the pictures are or what the test is for.
2. Give each the text of `PROMPT.txt` verbatim (nothing before, nothing after).
3. Paste each answer verbatim into `answers/V1.txt` … `answers/V5.txt` (first line may say the agent id and the time).
4. Score by hand against `KEY_not_for_viewers.json` (one line per letter, so no splitting is needed):
   pass = for every burning cell ≥ 4/5 "fire" (ateş); for the bulb and the tube ≥ 4/5 "glowing shape"; and no
   viewer uses "magic", "sparkle", "firefly", "glitter" (or the Turkish words in round 1's `key.json` → `banned`).
   Write the tally and every cell under 4/5 with its sentences verbatim into `answers/SCORE.md`.
5. Delete the neutral folder afterwards.

If `/tmp/q7m3k2` is gone, make it again (from the repository root):
`/opt/sunturn/venv/bin/python pipeline/previz/flame/blind_closeups.py --sheet previews/fx/flame/closeup_sheet.jpg --measures previews/fx/flame/closeup_sheet_measures.json --out previews/fx/flame/blind/round2 --neutral /tmp/q7m3k2`
