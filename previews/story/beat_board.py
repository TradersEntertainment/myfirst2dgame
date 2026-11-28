"""Render the A3 beat boards of the Saatli story (story-spine package): the signed eight and the recommended six.

    nice -n 10 /opt/sunturn/venv/bin/python previews/story/beat_board.py
Writes previews/story/beat_board.png (eight households) and beat_board_six.png (the recommended six), A3 landscape at
150 dpi (2480 x 1754), plus half-size copies. Rows = docs/design/saatli/STORY_REVIEW.md §1 (revised 2026-11-28).
Cost column = what is lost · who bears it (STORY_REVIEW §1b).
"""
import os
from PIL import Image, ImageDraw, ImageFont

HERE = os.path.dirname(os.path.abspath(__file__))
W, H = 2480, 1754
FONT = '/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf'
BOLD = '/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf'
SERIF_B = '/usr/share/fonts/truetype/dejavu/DejaVuSerif-Bold.ttf'

COLS = [('Act · days · 2004', 260), ('Household', 180), ('Seam: flames · door', 330),
        ('Shiver or detail', 340), ('Cost: what is lost · who bears it', 370), ("Lale's beat", 370), ('Her own split', 250), ('Tone', 240)]

P_ROW = ('P', ['P · day 2\nThu 7 Oct 05:17', '— (he is absent)', "none: his lantern's 18:47 kept before dawn",
               'SHIVER 1\nthe second glass', '(no reunion)\nshe cannot put his lantern out', 'the 05:30 not taken (not yet 1); palm off the house door',
               'the house refused', "hush; the cat's supper"], True)
RAHMI = ('I', ['I Taziye · days 2–3\n7–8 Oct', '4 Rahmi', 'Lokum 04:00 + Sevim 03:00\nkneading room · tan', 'SHIVER 2\na second rhythm of kneading',
               "THE TOWN'S MORNING MOVES\nbread at 07:40 for good · the street", 'first reunion by her hands; he rises at four now, not at Sevim\'s three', 'the house refused', 'warm grief'], True)
CEVDET = ('I', ['I · days 4–7\n9–12 Oct (yedisi)', '8 Cevdet', 'shop 08:00 + bracket 20:00\nshop step · gurup', 'detail: he crosses out "2 dondurma — 1989" and writes the 2004 price beneath',
                'CREDIT WITHDRAWN\ntwo households stop coming · the poor of the street', 'Sunday dolmuş not taken (not yet 2); a far girl in the lokma smoke', '—', 'FUNNY (dry, his)'], False)
HAYRI = ('I', ['I · days 8–10\n13–15 Oct (hinge: 1st dawn of Ramazan)', '12 Hayri', 'Lokum 12:00 + lantern 00:00\ntower gate · tan', 'detail: one long whistle\nat first light',
               'A POST\nthe kiosk key handed back · him', 'the 1991 stub: her leaving handed to her', 'her leaving named', 'WARM'], False)
HILMI = ('II', ['II Ramazan · 10–25\n15–30 Oct (free order)', '6 Hilmi & Fatma', 'Fatma 06:00 walking + door 17:00\nhis step · gurup', 'detail: "Fatma." …\n19:05 he forgets again',
                'HOPE\ncured for one dusk, then not · the one who stayed', 'her chart: 18.40 / 19.05', '—', 'tender'], False)
MELIHA = ('II', ['II Ramazan · 10–25\n15–30 Oct', '9 Meliha', 'landing 09:00 + Lokum 21:00\nlanding · gurup', 'SHIVER 3\none snip of the shears (his page found later, unvoiced)',
                 "A DEAD MAN'S GOOD NAME\nhis wrong, nothing redeems it · Lale", 'measured: the same as her mother; a braid at the bus stop below', "mother's leaving understood", 'grave'], True)
ISMAIL = ('II', ['II', '2 İsmail', 'landing 14:00 + bracket 02:00\nvertical seam · gurup', 'detail: the receipt\nin the stove',
                 "A BOND\nthe greeting, his last tie to Sabri's name · him", 'HER RIGHT QUESTIONED:\nher plate comes back full', '—', 'dry, bitter'], False)
CLOCK = ('III', ['III Saatler Geri\nnight 25/26 · 30/31 Oct', '— clock change', 'none (a puzzle of four doors)', 'detail: from the belfry,\na girl at the bus stop (4th sighting)',
                 'HER WAGE (P-16)\nunpaid leave, 1 Nov · Lale\n(+ a kindness he hid: 51 cards)', 'İzin istedim. Ücretsiz. (not yet 3)', 'THE GIRL SEEN', 'uncanny'], False)
CLOCK6 = ('III', CLOCK[1][:3] + ['SHIVER 4 (at six)\nfrom the belfry, the girl at the bus stop (4th sighting)'] + CLOCK[1][4:], True)
SANIYE = ('III', ['III · days 27–38\n1–12 Nov', '1 Saniye', 'lantern 13:00 sleepwalking\n+ bracket 01:00 · yard · tan', 'SHIVER 4\na spoon set on a saucer',
                  'A THING OF HER OWN\nher watch given · Lale', 'she has no watch now', 'the girl every 17:17', 'hush'], True)
NEBAHAT = ('III', ['III · day 39\nSat 13 Nov (arife)', '7 Nebahat', 'Lokum 07:00 + his 18:47\nworkshop door · gurup', 'detail: "Sabri Efendi…\nçayın soğudu."',
                   'A PRIVATE RITUAL OF LOVE\nher evening call ends · her', 'puts out his lantern (held)', 'the girl on the stool', 'last iftar; still'], False)
LALE = ('IV', ['IV Kırkı · day 40\nSun 14 Nov (Bayram)', '5 Lale', 'the real sunrise, brought by her 42 turns (06:58)', 'SHIVERS 5 + 6\nthe chime of seven (plain); her hand leaves the bus door',
               'THE SELF\nthe girl let go · Lale', 'winds; sets the hands where she chooses; walks down; lets go; opens the door', 'the girl in colour, leaves', 'consolation'], True)

PAGES = [
    ('beat_board', 'SAATLİ — the beat board, eight households (signed target)', [P_ROW, RAHMI, CEVDET, HAYRI, HILMI, MELIHA, ISMAIL, CLOCK, SANIYE, NEBAHAT, LALE],
     ('COUNTS (N-1)   shivers 6 (P, I, II, III, finale ×2)   ·   kinds of cost 9 by what is lost · who bears it (10 with P-16, her wage)   ·   '
      'warm / funny 2 (Hayri warm, Cevdet funny) + the two spoons   ·   refusal that stays 1 (İsmail) + 3 dark households   ·   her right questioned 1 (the full plate)   ·   '
      'sightings of the girl before the belfry 3'),
     'Grey rows are the two stretch households: built only if measured cost × 1.25 fits what is left of M5 after the six (CONTENT_BUDGET §3).'),
    ('beat_board_six', 'SAATLİ — the beat board at SIX households (recommended for version 1)', [P_ROW, RAHMI, CEVDET, HAYRI, MELIHA, ISMAIL, CLOCK6, NEBAHAT, LALE],
     ('COUNTS (N-1)   shivers 6 (P, I, II, III = the belfry, finale ×2)   ·   kinds of cost 7 (8 only with P-16, her wage) — the bar is 8: the director signs P-16 or waives N-1 at six   ·   '
      'warm / funny 2 (Hayri, Cevdet)   ·   refusal 1 (İsmail) + 5 dark households   ·   her right questioned 1'),
     'Lost at six: Fatma (the reunion that cures nothing), Lale\'s watch, the last third\'s only new play (Saniye\'s light-for-one, dark-for-the-other; days 27–38 pass in one sleep), '
     'two of Feride\'s five lamps (Lale lights them), 5 of 12 numerals dark. The belfry is the girl\'s 4th sighting, so it is recognised, not introduced.'),
]
ACT_COL = {'P': (60, 62, 72), 'I': (92, 78, 60), 'II': (58, 74, 92), 'III': (74, 64, 86), 'IV': (110, 86, 48)}
INK = (34, 32, 30)
PAPER = (244, 240, 232)
GOLD = (176, 128, 52)


def wrap(draw, text, font, width):
    out = []
    for para in text.split('\n'):
        words, line = para.split(' '), ''
        for w in words:
            t = (line + ' ' + w).strip()
            if draw.textlength(t, font=font) <= width:
                line = t
            else:
                if line:
                    out.append(line)
                line = w
        out.append(line)
    return out


def render(fname, title, rows, counts, foot):
    im = Image.new('RGB', (W, H), PAPER)
    d = ImageDraw.Draw(im)
    f_t = ImageFont.truetype(SERIF_B, 44)
    f_s = ImageFont.truetype(FONT, 22)
    f_h = ImageFont.truetype(BOLD, 20)
    f = ImageFont.truetype(FONT, 21)
    fb = ImageFont.truetype(BOLD, 21)
    x0, y = 70, 50
    d.text((x0, y), title, font=f_t, fill=INK)
    d.text((x0, y + 58), 'Kırk gün, 2004 sonbaharı · forty days, autumn 2004 · dates by the canon (day 1 = the burial, Wed 6 Oct) · '
           "gold = the act's shiver · grey = stretch household · story-spine, proposed, 2026-11-28", font=f_s, fill=(90, 86, 80))
    y += 110
    ytab = y
    xs = [x0]
    for _, w in COLS:
        xs.append(xs[-1] + w)
    d.rectangle([x0, y, xs[-1], y + 40], fill=(52, 48, 44))
    for (name, w), x in zip(COLS, xs):
        d.text((x + 8, y + 9), name, font=f_h, fill=(240, 236, 228))
    y += 40
    avail = H - y - 210
    row_h = min(132, avail // len(rows))
    for act, cells, shiver in rows:
        tier = 'stretch' if cells[1] in ('6 Hilmi & Fatma', '1 Saniye') else 'core'
        top = y
        d.rectangle([x0, top, x0 + 10, top + row_h], fill=ACT_COL[act])
        if shiver:
            d.rectangle([xs[3], top, xs[4], top + row_h], fill=(246, 226, 180))
        for i, (txt, x, (_, w)) in enumerate(zip(cells, xs, COLS)):
            font = fb if (i in (0, 1) or (i == 3 and shiver)) else f
            col = (140, 136, 130) if tier == 'stretch' else INK
            if i == 3 and shiver:
                col = (120, 72, 10)
            ly = top + 8
            for line in wrap(d, txt, font, w - 18)[:(row_h - 10) // 23]:
                d.text((x + (16 if i == 0 else 8), ly), line, font=font, fill=col)
                ly += 23
        d.line([x0, top + row_h, xs[-1], top + row_h], fill=(200, 194, 184), width=1)
        y += row_h
    for x in xs:
        d.line([x, ytab, x, y], fill=(200, 194, 184), width=1)
    y += 24
    for line in wrap(d, counts, fb, xs[-1] - x0):
        d.text((x0, y), line, font=fb, fill=INK)
        y += 30
    y += 6
    for line in wrap(d, foot, f, xs[-1] - x0):
        d.text((x0, y), line, font=f, fill=(90, 86, 80))
        y += 28
    im.save(os.path.join(HERE, fname + '.png'), optimize=True)
    im.resize((W // 2, H // 2), Image.LANCZOS).save(os.path.join(HERE, fname + '_half.png'), optimize=True)
    print('wrote', os.path.join(HERE, fname + '.png'), 'bottom', y)


def main():
    for page in PAGES:
        render(*page)


if __name__ == '__main__':
    main()
