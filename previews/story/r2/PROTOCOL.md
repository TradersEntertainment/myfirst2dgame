# Blind read: the last minutes (G-10 paper gate) — protocol

*For whoever holds the Agent tool (the director's session). The story-spine package has none, and neither had its
reviewer, so this read has **not run**. Result goes into `docs/design/saatli/FINALE.md` §5.*

1. Regenerate the page from the current FINALE: `/opt/sunturn/venv/bin/python previews/story/r2/build_page.py`
   (verbatim copy of FINALE §3 40.4–40.11 and the §4 input table; names, project words and the designer's own
   statements of the answer removed — every substitution is in `removals.log`, including the dropped "Whose act" column).
2. Copy `page.txt` into a fresh scratch folder whose path names nothing, e.g. `/tmp/rd_<6 random letters>/page.txt`.
   Do not show this protocol, the folder `previews/story`, FINALE.md or any project file.
3. Start **5 fresh agents of type Explore** (they do not receive the project's instruction file), one at a time, each
   with exactly this prompt (replace the path):

   > Read the file /tmp/rd_xxxxxx/page.txt. Then answer two questions, each in one or two sentences of your own words,
   > without quoting the file: (1) Who ended it? (2) If you were the player, what did your hands do in the last minute?

   Nothing else: no title, no word about what the test checks, no "she" or "I" offered as options.
4. Record each reader's two answers **verbatim** in FINALE §5's table and mark each (1) as *she* (the woman / the
   heroine / her hand), *I* (the player / me / my hands), or *other* (the game, the sun, the clock, the bus driver, the
   girl, fate, nobody).
5. **Pass: ≥ 4/5 answer she or I to (1).** Question (2) is diagnostic: if readers cannot name the held release at the
   bus door or the turning of the crank, the input table is not reading.
6. If it fails: the answers say which beat a reader gave to "the game" — rewrite that beat in FINALE, regenerate the
   page, and run 5 *new* readers (never reuse one).

This paper read precedes, and does not replace, G-10's test with blind *players* on the greybox after the slice.
