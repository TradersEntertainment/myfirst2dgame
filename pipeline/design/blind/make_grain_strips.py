"""Draw the 12 neutral pictures of the grain test (band against numeral), RQ in RULE_LOAD.md §3.

    /opt/sunturn/venv/bin/python pipeline/design/blind/make_grain_strips.py OUT_DIR

Türkçe: Bant mı rakam mı kararının kör testi için 12 sade resim çizer (1-6 bant, 7-12 rakam). Resimlerde
oyunun, kasabanın ya da karakterlerin adı, beklenen cevap ya da testin amacı yoktur. Cevap anahtarı
KEY.json olarak AYRI bir klasöre (previews/design/blind/) yazılır, okurların klasörüne asla.
"""
import json
import math
import os
import sys

from PIL import Image, ImageDraw, ImageFilter, ImageFont

FONT = '/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf'
BAND = {0: (138, 255, 200), 1: (180, 168, 240), 2: (255, 168, 184), 3: (255, 242, 176),
        4: (255, 179, 71), 5: (126, 162, 255), 6: (255, 94, 58)}
W, H = 960, 540

# (kind, door_sign, glass_band, readout_hour or None, match)
ITEMS = [
    ('B', 1, 1, None, True),
    ('B', 2, 3, None, False),
    ('B', 3, 3, None, True),
    ('B', 1, 2, None, False),
    ('B', 2, 2, None, True),
    ('B', 3, 4, None, False),
    ('N', 'IV', 1, 4, True),
    ('N', 'VIII', 2, 7, False),
    ('N', 'II', 3, 2, True),
    ('N', 'IX', 3, 10, False),
    ('N', 'XII', 3, 12, True),
    ('N', 'II', 0, 2, False),
]


def glow(base, xy, radius, color, strength=0.55):
    layer = Image.new('RGB', base.size, (0, 0, 0))
    d = ImageDraw.Draw(layer)
    x, y = xy
    d.ellipse([x - radius, y - radius, x + radius, y + radius], fill=tuple(int(c * strength) for c in color))
    layer = layer.filter(ImageFilter.GaussianBlur(radius * 0.45))
    return Image.fromarray(__import__('numpy').minimum(
        __import__('numpy').asarray(base, dtype='int32') + __import__('numpy').asarray(layer, dtype='int32'), 255).astype('uint8'))


def scene():
    img = Image.new('RGB', (W, H), (24, 30, 44))
    d = ImageDraw.Draw(img)
    d.rectangle([0, 430, W, H], fill=(36, 38, 44))                      # street
    for i in range(0, W, 60):                                            # cobbles hint
        d.line([i, 430, i + 30, H], fill=(44, 46, 52))
    d.rectangle([60, 70, 520, 430], fill=(52, 50, 58))                   # house wall
    d.rectangle([210, 230, 330, 430], fill=(70, 46, 34))                 # door
    d.rectangle([222, 242, 318, 430], outline=(56, 36, 28), width=3)
    d.ellipse([300, 330, 310, 340], fill=(150, 130, 90))                 # knob
    d.line([340, 220, 380, 220], fill=(30, 30, 30), width=4)             # bracket
    d.rectangle([366, 222, 392, 258], fill=(60, 60, 60))                 # door lamp body
    return img


def draw_numeral(img, text):
    mask = Image.new('L', (420, 200), 0)
    md = ImageDraw.Draw(mask)
    f = ImageFont.truetype(FONT, 150)
    md.text((210, 100), text, fill=255, font=f, anchor='mm')
    out = img.copy()
    d = ImageDraw.Draw(out)
    ox, oy = 270 - 210, 140 - 100
    for y in range(0, 200, 11):
        for x in range(0, 420, 11):
            if mask.getpixel((x, y)) > 128:
                cx, cy = ox + x, oy + y
                d.ellipse([cx - 3, cy - 3, cx + 3, cy + 3], fill=(255, 236, 190))
    return glow(out, (270, 140), 120, (90, 80, 60), 0.35)


def draw_sign(img, band):
    d = ImageDraw.Draw(img)
    d.rectangle([215, 95, 325, 205], fill=(40, 36, 34), outline=(90, 80, 60), width=3)
    c = BAND[band]
    d.ellipse([235, 115, 305, 185], fill=c)
    d.ellipse([256, 136, 284, 164], fill=(40, 36, 34))   # a plain ring: no sun or moon picture
    return img


def draw_carrier(img, glass_band):
    d = ImageDraw.Draw(img)
    # figure (plain silhouette, coat)
    d.ellipse([668, 248, 700, 282], fill=(14, 14, 18))
    d.polygon([(660, 284), (708, 284), (722, 420), (646, 420)], fill=(14, 14, 18))
    d.rectangle([660, 420, 676, 432], fill=(14, 14, 18))
    d.rectangle([692, 420, 708, 432], fill=(14, 14, 18))
    # pole held up and left
    d.line([700, 330, 610, 150], fill=(90, 70, 50), width=6)
    # glass lantern at the tip: the glow first, the coloured glass drawn over it so its colour stays true
    c = BAND[glass_band]
    img = glow(img, (610, 138), 70, c, 0.45)
    d = ImageDraw.Draw(img)
    d.rectangle([588, 112, 632, 164], fill=c, outline=(60, 50, 40), width=3)
    d.ellipse([605, 132, 615, 148], fill=(255, 248, 225))
    return img


def draw_readout(img, hour, glass_band):
    d = ImageDraw.Draw(img)
    cx, cy, r = 860, 450, 62
    d.ellipse([cx - r - 8, cy - r - 8, cx + r + 8, cy + r + 8], fill=(30, 26, 22), outline=(150, 120, 70), width=4)
    for k in range(12):
        a = math.radians(k * 30 - 90)
        x, y = cx + r * math.cos(a), cy + r * math.sin(a)
        d.ellipse([x - 4, y - 4, x + 4, y + 4], fill=(170, 140, 80))
    a = math.radians((hour % 12) * 30 - 90)
    x, y = cx + (r - 20) * math.cos(a), cy + (r - 20) * math.sin(a)
    c = BAND[glass_band]
    d.rectangle([x - 9, y - 12, x + 9, y + 12], fill=c, outline=(60, 50, 40), width=2)
    d.line([cx, cy, cx + (r - 34) * math.cos(a), cy + (r - 34) * math.sin(a)], fill=(170, 140, 80), width=3)
    return img


def main(out_dir, key_dir):
    os.makedirs(out_dir, exist_ok=True)
    key = []
    for i, (kind, sign, glass, hour, match) in enumerate(ITEMS, 1):
        img = scene()
        if kind == 'B':
            img = draw_sign(img, sign)
        else:
            img = draw_numeral(img, sign)
        img = draw_carrier(img, glass)
        if kind == 'N':
            img = draw_readout(img, hour, glass)
        img.save(os.path.join(out_dir, '%d.png' % i))
        key.append({'file': '%d.png' % i, 'kind': kind, 'door': sign, 'glass_band': glass, 'readout_hour': hour, 'match': match})
    if key_dir:
        os.makedirs(key_dir, exist_ok=True)
        json.dump(key, open(os.path.join(key_dir, 'grain_KEY.json'), 'w'), indent=1)


if __name__ == '__main__':
    main(sys.argv[1], sys.argv[2] if len(sys.argv) > 2 else None)
