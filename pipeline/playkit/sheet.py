"""The per-piece renders (render.py pieces) on one sheet, on a dusk-street grey, at their true relative size
(all were rendered at 351 px per metre at the play plane).

    /opt/sunturn/venv/bin/python -m playkit.sheet        (from pipeline/) -> previews/feel_lab/kit/pieces_sheet.jpg
"""
import os

from PIL import Image, ImageDraw

from . import common as C


def main():
    d = os.path.join(C.PREV, 'pieces')
    names = sorted(f for f in os.listdir(d) if f.endswith('.png'))
    ims = [(n[:-4], Image.open(os.path.join(d, n)).convert('RGBA')) for n in names]
    k = 0.5
    ims = [(n, im.resize((max(1, int(im.width * k)), max(1, int(im.height * k))), Image.LANCZOS)) for n, im in ims]
    W = 2400
    rows, row, x, h = [], [], 0, 0
    for n, im in ims:
        if x + im.width + 20 > W and row:
            rows.append((row, h))
            row, x, h = [], 0, 0
        row.append((n, im, x))
        x += im.width + 20
        h = max(h, im.height)
    rows.append((row, h))
    H = sum(h + 40 for _, h in rows) + 20
    sheet = Image.new('RGBA', (W, H), (52, 50, 58, 255))
    dr = ImageDraw.Draw(sheet)
    y = 10
    for row, h in rows:
        for n, im, x in row:
            sheet.alpha_composite(im, (x + 10, y + h - im.height))
            dr.text((x + 10, y + h + 4), n.replace('pk_', ''), fill=(225, 225, 225, 255))
        y += h + 40
    out = os.path.join(C.PREV, 'pieces_sheet.jpg')
    sheet.convert('RGB').save(out, quality=90)
    print('wrote', out, sheet.size)


if __name__ == '__main__':
    main()
