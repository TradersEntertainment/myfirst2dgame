"""The owner's comparison sheet: four surreal directions and the realistic baseline, the same rows for all.

    /opt/sunturn/venv/bin/python pipeline/_explore/lale_surreal/sheet/make_sheet.py

Writes previews/character/lale_surreal_yonler.jpg and previews/character/surreal/yonler_1920.jpg.
Pillow only (no render). Text on the sheet: a Turkish title and one Turkish line per column, nothing else.

Rows, top to bottom (identical for every column; an empty cell means the frame does not exist):
  1  F1 night stand, whole frame scaled          2  F1 at 1:1 around her (what the player sees)
  3  F2 night run at 1:1                          4  F4 the cover (kneel with the match)
  5  F6 the head (plain light | one low flame)    6  F7 silhouettes: stand + run at 194 px, all five at 40 px
  7  F8 the three hour pools                      8  F9 with the baker (small)
  9  the frame that shows the idea itself (only Serbest has one: F10b)
"""
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

REPO = Path(__file__).resolve().parents[4]
SRC = REPO / 'previews' / 'character' / 'surreal'
FONTS = REPO / 'pipeline' / 'ui' / 'fonts'
OUT_BIG = REPO / 'previews' / 'character' / 'lale_surreal_yonler.jpg'
OUT_1920 = SRC / 'yonler_1920.jpg'

COLUMNS = [
    ('ters_lale', 'Ters Lale · çan',
     'Dedesinin paltosu belde toplanır, koşarken bir ters lale gibi açılır.'),
    ('serbest', 'Serbest · iki gölge',
     'Ateşin ışığında gölgesi, on sekizinde bavuluyla giden kızdır.'),
    ('boya', 'Boya · boyalı figür',
     'Az renkle boyanmış oyma bir kadın; kasabanın ışığını tuval gibi alır.'),
    ('mermer', 'Mermer · taş put',
     'Taş gibi sakin bir yüz; boyalı gözleri yalnız ateşte geri gelir.'),
    ('_baseline', 'Gerçekçi · 1. tur',
     'Karşılaştırma için: bırakmak istediğimiz gerçekçi model.'),
]

CW = 540            # cell width
GAP_X = 22
GAP_Y = 14
MARGIN = 40
HEAD_H = 150
BG = (24, 24, 26)
EMPTY = (34, 34, 37)
TITLE = (232, 226, 214)
LINE = (178, 172, 162)

# the game camera puts her feet at about (775, 760) in every F1/F2; this window is 540 x 320 at 1:1
CROP_1TO1 = (505, 480, 1045, 800)


def _font(name, size):
    return ImageFont.truetype(str(FONTS / name), size)


def _fit_w(im, w):
    return im.resize((w, int(round(im.height * w / im.width))), Image.LANCZOS)


def _cell(h):
    return Image.new('RGB', (CW, h), EMPTY)


def _open(d, name):
    p = SRC / d / name
    return Image.open(p).convert('RGB') if p.exists() else None


def row_f1_full(d):
    im = _open(d, 'F1_night_stand.jpg')
    return _fit_w(im, CW) if im else _cell(304)


def row_crop(d, name):
    im = _open(d, name)
    return im.crop(CROP_1TO1) if im else _cell(CROP_1TO1[3] - CROP_1TO1[1])


def row_cover(d, h=560):
    im = _open(d, 'F4_cover.jpg')
    c = Image.new('RGB', (CW, h), (12, 12, 13))
    if im:
        s = im.resize((int(round(im.width * h / im.height)), h), Image.LANCZOS)
        c.paste(s, ((CW - s.width) // 2, 0))
    return c


def row_head(d):
    im = _open(d, 'F6_head.jpg')
    return _fit_w(im.crop((0, 40, 1920, 780)), CW) if im else _cell(208)


def row_sil(d, h=320):
    c = Image.new('RGB', (CW, h), (128, 128, 128))
    parts = SRC / d / 'parts'

    def sil(pose, k=1.0):
        a = Image.open(parts / ('F7_%s.png' % pose)).convert('RGBA').split()[3]
        bb = a.getbbox()
        a = a.crop((bb[0], 60, bb[2], a.height))       # keep the common ground line (bottom of the part)
        if k != 1.0:
            a = a.resize((max(1, int(round(a.width * k))), max(1, int(round(a.height * k)))), Image.LANCZOS)
        return a

    # 194 px row, 1:1
    st, ru = sil('stand'), sil('run')
    x = (CW - (st.width + 40 + ru.width)) // 2
    y = 6
    for a in (st, ru):
        c.paste((0, 0, 0), (x, y, x + a.width, y + a.height), a)
        x += a.width + 40
    # 40 px row: all five poses
    k = 40.0 / 194.0
    small = [sil(p, k) for p in ('stand', 'run', 'jump', 'strike', 'kneel')]
    tw = sum(a.width for a in small) + 22 * (len(small) - 1)
    x = (CW - tw) // 2
    y = h - small[0].height - 4
    for a in small:
        c.paste((0, 0, 0), (x, y, x + a.width, y + a.height), a)
        x += a.width + 22
    return c


def row_scaled(d, name):
    im = _open(d, name)
    return _fit_w(im, CW) if im else _cell(304)


def row_idea(d):
    if d == 'serbest':
        return _fit_w(_open(d, 'F10b_run_shadows.jpg'), CW)
    return _cell(304)


ROWS = [
    row_f1_full,
    lambda d: row_crop(d, 'F1_night_stand.jpg'),
    lambda d: row_crop(d, 'F2_night_run.jpg'),
    row_cover,
    row_head,
    row_sil,
    lambda d: row_scaled(d, 'F8_hours.jpg'),
    lambda d: row_scaled(d, 'F9_with_baker.jpg'),
    row_idea,
]


def _wrap(draw, text, font, width):
    words, lines, cur = text.split(), [], ''
    for w in words:
        t = (cur + ' ' + w).strip()
        if draw.textlength(t, font=font) <= width:
            cur = t
        else:
            lines.append(cur)
            cur = w
    lines.append(cur)
    return lines


def main():
    cells = [[r(d) for r in ROWS] for d, _, _ in COLUMNS]
    row_h = [max(cells[c][r].height for c in range(len(COLUMNS))) for r in range(len(ROWS))]
    W = 2 * MARGIN + len(COLUMNS) * CW + (len(COLUMNS) - 1) * GAP_X
    H = MARGIN + HEAD_H + sum(row_h) + GAP_Y * (len(ROWS) - 1) + MARGIN
    sheet = Image.new('RGB', (W, H), BG)
    dr = ImageDraw.Draw(sheet)
    ft, fl = _font('title.ttf', 46), _font('ui.ttf', 27)
    for ci, (d, title, line) in enumerate(COLUMNS):
        x = MARGIN + ci * (CW + GAP_X)
        dr.text((x, MARGIN), title, font=ft, fill=TITLE)
        yy = MARGIN + 62
        for ln in _wrap(dr, line, fl, CW):
            dr.text((x, yy), ln, font=fl, fill=LINE)
            yy += 33
        y = MARGIN + HEAD_H
        for ri, im in enumerate(cells[ci]):
            sheet.paste(im, (x, y + (row_h[ri] - im.height) // 2))
            y += row_h[ri] + GAP_Y
    # the baseline is the control: a thin rule before its column
    xr = MARGIN + 4 * (CW + GAP_X) - GAP_X // 2
    dr.line([(xr, MARGIN + HEAD_H), (xr, H - MARGIN)], fill=(70, 70, 74), width=2)
    sheet.save(OUT_BIG, quality=90)
    OUT_1920.parent.mkdir(parents=True, exist_ok=True)
    _fit_w(sheet, 1920).save(OUT_1920, quality=88)
    print(OUT_BIG, sheet.size)
    print(OUT_1920)


if __name__ == '__main__':
    main()
