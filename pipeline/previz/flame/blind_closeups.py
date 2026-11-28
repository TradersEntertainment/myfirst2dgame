"""Blind round 2 (FLAME_BOOK §7): close-up cells, one question - "fire, or a glowing shape?".

Cuts the close-up sheet (lookdev.py closeup: cells W x H on a 6 px gutter under a 56 px title, a 40 px label
bar at each cell's foot) into unlabelled cells, shuffles them, letters them, and writes:
  <out>/sheet_closeups.png        the lettered sheet (what viewers see; labels cut off)
  <out>/KEY_not_for_viewers.json  letter -> cell index, type, sheet label
  <out>/PROMPT.txt                the prompt, verbatim (Turkish first)
  <neutral>/1.png                 the neutral copy for the viewers' folder (no name says what it is)

    python pipeline/previz/flame/blind_closeups.py --sheet previews/fx/flame/closeup_sheet.jpg \
        --measures previews/fx/flame/closeup_sheet_measures.json --out previews/fx/flame/blind/round2 \
        --neutral <a folder in the system temp dir whose name does not say what it is>
"""
import argparse
import json
import os
import random

from PIL import Image, ImageDraw

LET = 'ABCDEFGHIJKLMNOPQRSTUVWXYZ'
# the cells shown: every lit flame type (row 1 minus nothing), the counter-examples, and the states whose
# drawing is a flame (kindle climb, the giver's swell, blow-out lean, gutter, running, flare)
SHOW = [0, 1, 2, 3, 4, 5, 6, 8, 9, 11, 13, 18, 23, 24, 25]

PROMPT = """Bu klasördeki resme bakmanızı istiyoruz: {folder}
Resimde harflerle işaretli kareler var. Size ne olduklarını söylemiyoruz; doğru cevap yok, açık yüreklilikle cevap verin.
Please look at the picture in this folder: {folder}
It holds squares marked with letters. We are not telling you what they are; there is no right answer; be frank.

Her harf için tek satır / One line per letter:
<harf>: ateş mi, yoksa parlayan bir şekil mi? (ateş / parlayan şekil / emin değilim) + gördüğünüzü üç-beş sözcükle
<letter>: fire, or a glowing shape? (fire / glowing shape / not sure) + what you see in three to five words

Örnek biçim / format example:  A: ... | ...
"""


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--sheet', required=True)
    ap.add_argument('--measures', required=True)
    ap.add_argument('--out', required=True)
    ap.add_argument('--neutral', required=True)
    ap.add_argument('--cols', type=int, default=9)
    ap.add_argument('--seed', type=int, default=41)
    a = ap.parse_args()
    meas = json.load(open(a.measures))
    W, H = meas['cell']
    sheet = Image.open(a.sheet).convert('RGB')
    by_idx = {m['cell']: m for m in meas['cells']}
    order = [i for i in SHOW if i in by_idx]
    k = {m['cell']: n for n, m in enumerate(meas['cells'])}      # position on the sheet
    cells = []
    for i in order:
        r, c = divmod(k[i], a.cols)
        x, y = 6 + c * (W + 6), 56 + 6 + r * (H + 6)
        cells.append((i, sheet.crop((x, y, x + W, y + H - 40))))
    random.Random(a.seed).shuffle(cells)
    cols = 5
    rows = (len(cells) + cols - 1) // cols
    s = 0.6
    cw, ch = int(W * s), int((H - 40) * s)
    out = Image.new('RGB', (cols * (cw + 10) + 10, rows * (ch + 34) + 10), (18, 18, 20))
    d = ImageDraw.Draw(out)
    key = {}
    for n, (i, im) in enumerate(cells):
        r, c = divmod(n, cols)
        x, y = 10 + c * (cw + 10), 10 + r * (ch + 34)
        d.text((x, y + 4), LET[n], fill=(235, 230, 220))
        out.paste(im.resize((cw, ch), Image.LANCZOS), (x, y + 24))
        key[LET[n]] = {'cell': i, 'type': by_idx[i]['type'], 'label': by_idx[i]['label']}
    os.makedirs(a.out, exist_ok=True)
    os.makedirs(a.neutral, exist_ok=True)
    out.save(os.path.join(a.out, 'sheet_closeups.png'))
    out.save(os.path.join(a.neutral, '1.png'))
    with open(os.path.join(a.out, 'KEY_not_for_viewers.json'), 'w') as f:
        json.dump({'neutral_folder': os.path.abspath(a.neutral), 'key': key}, f, indent=1, ensure_ascii=False)
    with open(os.path.join(a.out, 'PROMPT.txt'), 'w') as f:
        f.write(PROMPT.format(folder=os.path.abspath(a.neutral)))
    os.makedirs(os.path.join(a.out, 'answers'), exist_ok=True)
    print('wrote', os.path.join(a.out, 'sheet_closeups.png'), 'and', os.path.join(a.neutral, '1.png'))


if __name__ == '__main__':
    main()
