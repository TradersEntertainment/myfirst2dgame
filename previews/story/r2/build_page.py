"""Build the neutral blind-read page for the "who ended it?" check from docs/design/saatli/FINALE.md.

    /opt/sunturn/venv/bin/python previews/story/r2/build_page.py

Verbatim copy of FINALE §3 40.4-40.11 and the §4 input table, with names, project words and the designer's own
answers to the question removed. Every substitution is listed in REMOVALS and printed into PROTOCOL.md's log.
"""
import os
import re

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(os.path.dirname(os.path.dirname(HERE)))
SRC = os.path.join(REPO, 'docs/design/saatli/FINALE.md')

# (pattern, replacement, why) - applied in order
REMOVALS = [
    (r'\s*\*\(The astrolabe-in-socket beat of the first draft is\s+deleted: the sky never moves by itself\.\)\*', '', 'design history; asserts the answer'),
    (r' This is the game\'s one compression of\s+time and it belongs to her \(the bus waits ≈ 90 min of story time\)\.', ' (The bus waits about ninety minutes.)', 'asserts the answer ("it belongs to her")'),
    (r'\s*FINALE SHIVER \d(?: \(plain\))?\.', '', 'project term'),
    (r'\(an authored run-and-look beat, broken once\)', '', 'project term'),
    (r', a verb\s+and a decision, so neither leg is longer than ≈ 18 s \(G-8\)', '', 'project rule'),
    (r'\s*\*\*The reserved L 0\.9 peak is not spent here\s+\(P-15\)\*\*: recommendation, leave it unspent in the game\.', '', 'project note'),
    (r' \(≈ 90 s; an authored walk-and-look beat, QUALITY_BAR §0c\)', ' (about 90 s)', 'project term'),
    (r'\(P-13: \*"Cuma günleri iki damla yağ"\*; six Fridays were missed\)', '(the note says "Fridays, two drops of oil"; six Fridays were missed)', 'proposal number; Turkish'),
    (r' \(ACTION §6\.1\)', '', 'reference'),
    (r' \(R19\)', '', 'reference'),
    (r'; the tooth is gone', '', 'project term'),
    (r'\*"Son turu\s+zorlama, elin anlar\."\*', '"Don\'t force the last one; your hand will know."', 'Turkish'),
    (r'\*"Ayarı\s+güneşe göre yap"\*', '"Set it by the sun"', 'Turkish'),
    (r'\*"Başın sağ olsun"\*', '"My condolences"', 'Turkish'),
    (r'\*"Dostlar sağ olsun"\*', '"And to all friends"', 'Turkish'),
    (r'\*\*\*"Bu sabah ben kurdum\."\*\*\*', '"This morning, I did."', 'Turkish'),
    (r'\*"Bu sabah ben kurdum\."\* — the last input is hers', '"This morning, I did."', 'Turkish; asserts the answer'),
    (r'The game ends\s+here\*\*; the epilogue is free \(STORY_V3\)\.', 'The game ends here**.', 'reference'),
    (r'\(in P she took her palm away\)', '(on the first morning she took her palm away)', 'project term'),
    (r'Saniye with her copper jug, Hayri in the Prague coat, Fatma\s+with Hilmi on her arm \(if they are whole; else at their doors\)',
     'an old midwife with her copper jug, an old watchman in a borrowed coat, an old woman with her husband on her arm', 'names; project state'),
    (r"Nebahat's can", "the neighbour's can", 'name'),
    (r"Rahmi's lavender lamp", "the baker's lamp", 'name'),
    (r'for Bayram', 'for the holiday', 'project word'),
    (r'the Bayram', 'the holiday', 'project word'),
    (r'Bayram', 'holiday', 'project word'),
    (r'The hush of a shiver', 'The hush', 'project term'),
    (r' Vault and plant work on polish without a flame\.', '', 'project mechanic jargon'),
    (r'\bLale\b', 'the woman', 'name'),
    (r'\(x 0\.5 → x 113\.5, ≈ 36 s in all\)', '(about 36 s)', 'coordinates'),
    (r'\(x 58\)', '', 'coordinates'),
    (r' \(\*\*L 0\.10\*\*, the only rumble of the scene\)', ' (a faint rumble in the controller)', 'numbers'),
    (r'Rumble:\s+each click \*\*H 0\.15 hold 4\*\*; the spring\'s tension as a rising floor \*\*L 0\.12 → 0\.30\*\*\.', 'The controller clicks with each turn and its hum rises with the spring\'s tension.', 'numbers'),
    (r'H 0\.15 once a second in step with\s+the tower', 'a tick in the controller once a second, in step with the tower', 'numbers'),
    (r'Rumble: each stroke H 0\.15 as the tick\.', '', 'numbers'),
    (r'4 % push', 'a slow push in', 'numbers'),
]


def section(text, start, end):
    a = text.index(start)
    b = text.index(end, a)
    return text[a:b]


def main():
    src = open(SRC, encoding='utf-8').read()
    beats = section(src, '- **40.4', '## 4.')
    table = section(src, '| # | Input |', 'The chime of seven (40.8) is not an input')
    rows = []
    for line in table.strip().split('\n'):
        cells = [c.strip() for c in line.strip('|').split('|')]
        rows.append('| ' + ' | '.join(cells[:5]) + ' |')       # drop the "Whose act" column: it is the answer
    body = beats.rstrip() + '\n\nThe last ten inputs (gamepad · keyboard):\n\n' + '\n'.join(rows) + '\n'
    log = []
    for pat, rep, why in REMOVALS:
        body, n = re.subn(pat, rep, body)
        log.append((n, pat, rep, why))
    body = re.sub(r'\*\*(.+?)\*\*', r'\1', body, flags=re.S)
    body = re.sub(r'(?<![\w*])\*([^*\n]+?)\*(?!\w)', r'\1', body)
    body = re.sub(r'- 40\.(\d+) — ', lambda m: '- %d. ' % (int(m.group(1)) - 3), body)
    body = re.sub(r'\(40\.\d+\)', '', body)
    body = re.sub(r'  +', ' ', body).replace(' .', '.').replace('( )', '').replace(' ,', ',').replace(' :', ':')
    body = re.sub(r'([.:]\s+)the woman', lambda m: m.group(1) + 'The woman', body)
    head = ('The last minutes of a game, as written by its designer. Read it, then answer the two questions you are asked.\n\n'
            'It is morning. A woman has come back to a small hill town; a bus has been waiting at the stop since before dawn, '
            'and a girl with a bag sits on the bench beside it.\n\n')
    open(os.path.join(HERE, 'page.txt'), 'w', encoding='utf-8').write(head + body)
    with open(os.path.join(HERE, 'removals.log'), 'w', encoding='utf-8') as fh:
        for n, pat, rep, why in log:
            fh.write('%d x  %s  ->  %r   (%s)\n' % (n, pat, rep, why))
        fh.write('dropped: the "Whose act" column of the input table and the sentence above it (they state the answer)\n')
    print('page.txt written; %d substitutions' % sum(x[0] for x in log))
    for n, pat, rep, why in log:
        if n == 0:
            print('  unused rule:', pat[:60])


if __name__ == '__main__':
    main()
