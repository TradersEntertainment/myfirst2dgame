"""Blind sheets for "flame or bulb, which colour" (FLAME_BOOK §7): from the sixpx renders (1080p game
camera, 117 px/m), crop each lamp at its NATIVE pixels (64 x 96 px: the lamp, its glass, the wall beside it),
show it x5 with nearest neighbour and at 1:1, lettered in a shuffled order. The key goes beside the sheet,
never into the viewers' folder.

    python pipeline/previz/flame/blind_sheets.py --src previews/fx/flame/sixpx --out previews/fx/flame/blind
"""
import argparse
import glob
import json
import os
import random

from PIL import Image, ImageDraw

LET = 'ABCDEFGHIJKLMNOP'


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--src', required=True)
    ap.add_argument('--out', required=True)
    ap.add_argument('--seed', type=int, default=29)
    a = ap.parse_args()
    os.makedirs(a.out, exist_ok=True)
    allkey = {}
    for png in sorted(glob.glob(os.path.join(a.src, 'sixpx_*_?.png'))):
        tag = os.path.basename(png)[6:-4]
        key = json.load(open(png.replace('.png', '_key.json')))
        im = Image.open(png).convert('RGB')
        cells = []
        for k, (ft, bd, fy) in enumerate(key['order']):
            cx = key['center_x_px'][k]
            row = int(round((2.45 - fy) * key['px_per_m']))
            box = (cx - 32, max(0, row - 52), cx + 32, max(0, row - 52) + 96)
            cells.append(((ft, bd), im.crop(box)))
        rnd = random.Random(a.seed + len(allkey))
        rnd.shuffle(cells)
        S = 5
        cw, ch = 64 * S, 96 * S
        cols = 4
        rows = (len(cells) + cols - 1) // cols
        sheet = Image.new('RGB', (cols * (cw + 64 + 30) + 20, rows * (ch + 40) + 20), (18, 18, 20))
        d = ImageDraw.Draw(sheet)
        k2 = {}
        for i, ((ft, bd), c) in enumerate(cells):
            r, cc = divmod(i, cols)
            x, y = 10 + cc * (cw + 64 + 30), 10 + r * (ch + 40)
            sheet.paste(c.resize((cw, ch), Image.NEAREST), (x, y + 30))
            sheet.paste(c, (x + cw + 10, y + 30))
            d.text((x, y + 6), LET[i], fill=(235, 230, 220))
            k2[LET[i]] = {'type': ft, 'band': bd}
        out = os.path.join(a.out, 'sheet_%s.png' % tag)
        sheet.save(out)
        allkey[tag] = k2
        print('wrote', out)
    with open(os.path.join(a.out, 'KEY_not_for_viewers.json'), 'w') as f:
        json.dump(allkey, f, indent=1)


if __name__ == '__main__':
    main()
