"""Render the one-page A3 beat board of the Saatli story (story-spine package).

    nice -n 10 /opt/sunturn/venv/bin/python previews/story/beat_board.py
Writes previews/story/beat_board.png (A3 landscape, 150 dpi: 2480 x 1754). Rows = docs/design/saatli/STORY_REVIEW.md §1.
"""
import os
from PIL import Image, ImageDraw, ImageFont

HERE = os.path.dirname(os.path.abspath(__file__))
W, H = 2480, 1754
FONT = '/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf'
BOLD = '/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf'
SERIF_B = '/usr/share/fonts/truetype/dejavu/DejaVuSerif-Bold.ttf'

COLS = [('Act · days · 2004', 260), ('Household', 180), ('Seam: flames · door · window', 340),
        ('Shiver or detail', 330), ('Kind of cost', 350), ("Lale's beat", 380), ('Her own split', 250), ('Tone', 250)]

# (act colour key, cells..., shiver?, core?)  core: 'core' | 'stretch' | 'always'
ROWS = [
    ('P', ['P · day 2\nThu 7 Oct 05:17', '— (he is absent)', "none: his lantern's 18:47 kept before dawn",
           'SHIVER 1\nthe second glass', '(no reunion)\nshe cannot put his lantern out', 'the 05:30 not taken (not yet 1); palm off the house door',
           'the house refused', 'hush; the cat\'s supper'], True, 'always'),
    ('I', ['I Taziye · days 2–3\n7–8 Oct', '4 Rahmi', 'Lokum 04:00 + Sevim 03:00\nkneading room · tan', 'SHIVER 2\na second rhythm of kneading',
           'a private comfort given up\n(no more talk to the dough)', 'first reunion by her hands; flame up to the 4', 'the house refused', 'warm grief'], True, 'core'),
    ('I', ['I · days 4–7\n9–12 Oct (yedisi)', '8 Cevdet', 'shop 08:00 + bracket 20:00\nshop step · gurup', 'detail: the pen nib on\n"2 dondurma — Ağustos 1989"',
           'a debt called in\n(two households stop coming)', 'Sunday dolmuş not taken (not yet 2)', '—', 'FUNNY'], False, 'core'),
    ('I', ['I · days 8–10\n13–15 Oct', '12 Hayri', 'Lokum 12:00 + lantern 00:00\ntower gate · tan', 'detail: one long whistle\nat first light',
           'a post handed back\n(the kiosk key)', 'the 1991 stub: her leaving handed to her', 'her leaving named', 'WARM'], False, 'core'),
    ('II', ['II Ramazan · 11–25\n16–30 Oct (free order)', '6 Hilmi & Fatma', 'Fatma 06:00 walking + door 17:00\nhis step · gurup', 'detail: "Fatma." …\n19:05 he forgets again',
            'no cure; the pain moves\nto the one who stayed', 'her chart: 18.40 / 19.05', '—', 'tender'], False, 'stretch'),
    ('II', ['II', '9 Meliha', 'landing 09:00 + Lokum 21:00\nlanding · gurup', 'SHIVER 3\na snip; "Doğruydu, dedim."', 'his wrong nothing redeems\n(learned by Lale)',
            'measured: the same as her mother', "mother's leaving understood", 'grave'], True, 'core'),
    ('II', ['II', '2 İsmail', 'landing 14:00 + bracket 02:00\nvertical seam · gurup', 'detail: the receipt\nin the stove', 'a refusal that stays',
            'HER RIGHT QUESTIONED:\nher plate comes back full', '—', 'dry, bitter'], False, 'core'),
    ('III', ['III Saatler geri\nnight 25/26 · 30/31 Oct', '— clock change', 'none (a puzzle of four doors)', 'detail: from the belfry,\na girl at the bus stop',
             '(no reunion)\na kindness he hid: 51 cards', 'unpaid leave (not yet 3)', 'THE GIRL SEEN', 'uncanny'], False, 'always'),
    ('III', ['III · days 27–38\n1–12 Nov', '1 Saniye', 'lantern 13:00 sleepwalking\n+ bracket 01:00 · yard · tan', 'SHIVER 4\na spoon on a saucer',
             "Lale's watch given +\nno helva for another house", 'she has no watch now', 'the girl every 17:17', 'hush'], True, 'stretch'),
    ('III', ['III · day 39\nSat 13 Nov (arife)', '7 Nebahat', 'Lokum 07:00 + his 18:47\nworkshop door · gurup', 'detail: "Sabri Efendi…\nçayın soğudu."',
             'a ritual of love ends\n(her window dark)', 'puts out his lantern (held)', 'the girl on the stool', 'last iftar; still'], False, 'core'),
    ('IV', ['IV Kırkı · day 40\nSun 14 Nov (Bayram)', '5 Lale', 'the real sunrise\n(06:58 over the ridge)', 'SHIVERS 5 + 6\nthe chime of seven;\nthe bus goes',
            'a self let go\n(a renunciation she performs)', 'winds 42 turns; comes down; sees the girl off; opens the door', 'the girl in colour, leaves',
            'consolation'], True, 'always'),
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


def main():
    im = Image.new('RGB', (W, H), PAPER)
    d = ImageDraw.Draw(im)
    f_t = ImageFont.truetype(SERIF_B, 44)
    f_s = ImageFont.truetype(FONT, 22)
    f_h = ImageFont.truetype(BOLD, 20)
    f = ImageFont.truetype(FONT, 21)
    fb = ImageFont.truetype(BOLD, 21)
    x0, y = 70, 50
    d.text((x0, y), 'SAATLİ — the beat board (story-spine, proposed)', font=f_t, fill=INK)
    d.text((x0, y + 58), 'Kırk gün, 2004 sonbaharı · forty days, autumn 2004 · dates by the canon (day 1 = the burial, Wed 6 Oct) · '
           'gold = the act\'s shiver · grey text = stretch household (not in the recommended six)', font=f_s, fill=(90, 86, 80))
    y += 110
    xs = [x0]
    for _, w in COLS:
        xs.append(xs[-1] + w)
    # header
    d.rectangle([x0, y, xs[-1], y + 40], fill=(52, 48, 44))
    for (name, w), x in zip(COLS, xs):
        d.text((x + 8, y + 9), name, font=f_h, fill=(240, 236, 228))
    y += 40
    row_h = 120
    for act, cells, shiver, tier in ROWS:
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
            for line in wrap(d, txt, font, w - 18)[:5]:
                d.text((x + (16 if i == 0 else 8), ly), line, font=font, fill=col)
                ly += 23
        d.line([x0, top + row_h, xs[-1], top + row_h], fill=(200, 194, 184), width=1)
        y += row_h
    for x in xs:
        d.line([x, 150 + 10, x, y], fill=(200, 194, 184), width=1)
    # footer counts
    y += 24
    counts = ('COUNTS (N-1)   shivers 6 (P, I, II, III, finale ×2)   ·   kinds of cost 9   ·   warm / funny 2 (Hayri, Cevdet) + two spoons   ·   '
              'refusal that stays 1 (İsmail) + 3 dark households   ·   her right questioned 1 (the full plate)')
    for line in wrap(d, counts, fb, xs[-1] - x0):
        d.text((x0, y), line, font=fb, fill=INK)
        y += 30
    y += 6
    six = ('AT SIX (recommended core: Rahmi, Cevdet, Hayri, Meliha, İsmail, Nebahat + Lale)   the grey rows wait for the measured numbers; '
           "act III's shiver moves to the girl seen from the belfry; costs fall to 7 kinds (8 with the hidden kindness): the honest price of six.")
    for line in wrap(d, six, f, xs[-1] - x0):
        d.text((x0, y), line, font=f, fill=(90, 86, 80))
        y += 28
    im.save(os.path.join(HERE, 'beat_board.png'), optimize=True)
    small = im.resize((W // 2, H // 2), Image.LANCZOS)
    small.save(os.path.join(HERE, 'beat_board_half.png'), optimize=True)
    print('wrote', os.path.join(HERE, 'beat_board.png'))


if __name__ == '__main__':
    main()
