"""Neutral blind sheets for the karaltı round (LOOKDEV_P1.md §Blind). No words on any sheet but letters/numbers.

  /opt/sunturn/venv/bin/python pipeline/_explore/karalti/sheets.py

Reads the judged frames in previews/character/karalti/ and writes previews/character/karalti/sheets/:
  sheet_01.png  the pairs frame at game size (two people, two dark figures, one at a door)
  sheet_02.png  one dark figure alone (Rahmi's) at game size, cut from the pairs frame
  sheet_03.png  one dark figure at a door (Cevdet's) at game size
  sheet_04a.png / sheet_04b.png  B16: one morning person's silhouette above, four dark silhouettes 1-4 below
  sheet_05.png  the hole ladder: the same dark figure on the same street at five body values A-E (shuffled)
  sheets_key.json  the answers (never shown to viewers)
"""
import json
import os

import numpy as np
from PIL import Image, ImageDraw, ImageFont

REPO = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..'))
SRC = os.path.join(REPO, 'previews', 'character', 'karalti')
OUT = os.path.join(SRC, 'sheets')


def font(n):
    try:
        return ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf', n)
    except OSError:
        return ImageFont.load_default()


def srgb_to_lin(c):
    return np.where(c <= 0.04045, c / 12.92, ((c + 0.055) / 1.055) ** 2.4)


def lin_to_srgb(c):
    c = np.clip(c, 0, 1)
    return np.where(c <= 0.0031308, 12.92 * c, 1.055 * c ** (1 / 2.4) - 0.055)


def oklab_L(rgb):
    l = srgb_to_lin(rgb)
    L = 0.4122214708 * l[..., 0] + 0.5363325363 * l[..., 1] + 0.0514459929 * l[..., 2]
    M = 0.2119034982 * l[..., 0] + 0.6806995451 * l[..., 1] + 0.1073969566 * l[..., 2]
    S = 0.0883024619 * l[..., 0] + 0.2817188376 * l[..., 1] + 0.6299787005 * l[..., 2]
    return 0.2104542553 * np.cbrt(L) + 0.7936177850 * np.cbrt(M) - 0.0040720468 * np.cbrt(S)


def id_mask(msk, k):
    v = k / 16.0
    v = 12.92 * v if v <= 0.0031308 else 1.055 * v ** (1 / 2.4) - 0.055
    return np.abs(msk - v) < 0.015


def load(name):
    js = json.load(open(os.path.join(SRC, name + '.json')))
    im = np.asarray(Image.open(os.path.join(SRC, name + '_1x.png')).convert('RGB')).astype(float) / 255.0
    mk = np.asarray(Image.open(os.path.join(SRC, name + '_mask_1x.png')).convert('RGB')).astype(float)[..., 0] / 255.0
    return js, im, mk


def bbox(m, pad_x=40, pad_top=60, pad_bot=12, shape=None):
    ys, xs = np.where(m)
    H, W = shape
    return (max(0, xs.min() - pad_x), max(0, ys.min() - pad_top), min(W, xs.max() + pad_x), min(H, ys.max() + pad_bot))


def to_img(a):
    return Image.fromarray((np.clip(a, 0, 1) * 255).round().astype(np.uint8))


def main():
    os.makedirs(OUT, exist_ok=True)
    key = {}
    js, im, mk = load('p1_ciftler_2000')
    ids = js['ids']
    to_img(im).save(os.path.join(OUT, 'sheet_01.png'))
    key['sheet_01'] = 'pairs frame 20:00: living Rahmi, his karaltı, living Cevdet, his karaltı at a door (kadife)'
    for sheet, name in (('sheet_02', 'karalti_rahmi'), ('sheet_03', 'karalti_cevdet')):
        m = id_mask(mk, ids[name])
        x0, y0, x1, y1 = bbox(m, shape=m.shape, pad_x=70 if name == 'karalti_cevdet' else 45)
        y0 = 0
        to_img(im[y0:y1, x0:x1]).save(os.path.join(OUT, sheet + '.png'))
        key[sheet] = name + ' alone, game size'

    # B16: one morning silhouette, four karaltı silhouettes; silhouettes at game size, dark on a mid street grey
    ljs = json.load(open(os.path.join(SRC, 'p1_dizi_siluet.json')))
    lm = np.asarray(Image.open(os.path.join(SRC, 'p1_dizi_siluet_mask_1x.png')).convert('RGB')).astype(float)[..., 0] / 255.0
    lids = ljs['ids']
    def cut(name):
        m = id_mask(lm, lids[name])
        ys, xs = np.where(m)
        return m[ys.min():ys.max() + 1, xs.min():xs.max() + 1], ys.max()
    rng = np.random.default_rng(16)
    kinds = ['rahmi', 'cevdet', 'hilmi', 'meliha']
    for tag, living in (('a', 'rahmi'), ('b', 'hilmi')):
        order = list(rng.permutation(kinds))
        Wc, Hc = 130, 240
        S = Image.new('RGB', (Wc * 4 + 40, Hc * 2 + 70), (118, 112, 108))
        d = ImageDraw.Draw(S)
        d.font = font(18)
        def paste(m, cx, base):
            h, w = m.shape
            tile = np.zeros((h, w, 4), np.uint8)
            tile[m] = (34, 36, 44, 255)
            S.paste(Image.fromarray(tile, 'RGBA'), (int(cx - w / 2), int(base - h)), Image.fromarray(tile, 'RGBA'))
        m, _ = cut('living_' + living)
        paste(m, S.width / 2, Hc + 10)
        for k, kd in enumerate(order):
            m, _ = cut('karalti_' + kd)
            cx = 20 + Wc * k + Wc / 2
            paste(m, cx, 2 * Hc + 30)
            d.text((cx - 5, 2 * Hc + 38), str(k + 1), fill=(240, 240, 240))
        S.save(os.path.join(OUT, f'sheet_04{tag}.png'))
        key[f'sheet_04{tag}'] = {'top': 'living_' + living, 'numbers': {str(k + 1): v for k, v in enumerate(order)},
                                 'answer': str(order.index(living) + 1)}

    # the hole ladder: Rahmi's karaltı, body L set to five values on the same street, shuffled A-E
    m = id_mask(mk, ids['karalti_rahmi'])
    x0, y0, x1, y1 = bbox(m, shape=m.shape)
    y0 = 0
    crop = im[y0:y1, x0:x1]
    cm = m[y0:y1, x0:x1]
    Lb = oklab_L(crop)[cm].mean()
    targets = [0.02, 0.06, 0.10, 0.14, 0.18]
    order = list(rng.permutation(len(targets)))
    tiles = []
    for t in targets:
        lin = srgb_to_lin(crop.copy())
        f = (t / Lb) ** 3                       # OKLab L ~ cube root of luminance: scale linear light by (t/L)^3
        lin[cm] *= f
        out = lin_to_srgb(lin)
        tiles.append((t, out, float(oklab_L(out)[cm].mean())))
    h, w = crop.shape[:2]
    S = Image.new('RGB', (w * 5 + 60, h + 40), (20, 20, 22))
    d = ImageDraw.Draw(S)
    d.font = font(18)
    letters = 'ABCDE'
    rec = {}
    for slot, ti in enumerate(order):
        t, out, meas = tiles[ti]
        S.paste(to_img(out), (10 + slot * (w + 10), 0))
        d.text((10 + slot * (w + 10) + w / 2 - 6, h + 10), letters[slot], fill=(230, 230, 230))
        rec[letters[slot]] = {'target_body_L': t, 'measured_body_L': round(meas, 3),
                              'delta_L_wall_approx': None}
    S.save(os.path.join(OUT, 'sheet_05.png'))
    ring_wall = js['figures']['karalti_rahmi']['ring_wall_L_mean']
    for v in rec.values():
        v['delta_L_wall_approx'] = round(ring_wall - v['measured_body_L'], 3)
    key['sheet_05'] = {'figure': 'karalti_rahmi from p1_ciftler_2000, body L remapped (2D, same street)',
                       'ring_wall_L': ring_wall, 'letters': rec}
    json.dump(key, open(os.path.join(OUT, 'sheets_key.json'), 'w'), indent=1)
    print(json.dumps(key, indent=1))


if __name__ == '__main__':
    main()
