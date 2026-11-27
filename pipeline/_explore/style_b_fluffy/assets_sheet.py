"""3x2 asset sheet on a neutral studio backdrop (1600x1200).

usage: python assets_sheet.py [out.png] [samples]
"""
import math
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bpy
from mathutils import Vector, Matrix
from PIL import Image, ImageDraw, ImageFont

import sbk
import look
import assets as A
import characters as C

OUT = sys.argv[1] if len(sys.argv) > 1 else '/home/user/myfirst2dgame/previews/_explore/style_b_fluffy/assets.png'
SAMPLES = int(sys.argv[2]) if len(sys.argv) > 2 else 48
TMP = '/tmp/sunturn-style-b_fluffy/sheet'
CW, CH = 533, 600

STUDIO = dict(sun_dir=(-0.55, -0.6, 0.6), sun_color=(1.0, 0.9, 0.78), sun_strength=5.5, sun_angle=4.0,
              sky_top=(0.55, 0.55, 0.6), sky_mid=(0.62, 0.6, 0.62), sky_hor=(0.66, 0.63, 0.62),
              amb_color=(0.55, 0.58, 0.75), amb_strength=0.7)


def studio(build, name, target, dist, look_h, extra=None):
    sbk.reset_scene()
    objs = build()
    floor = sbk.box('floor', (60, 60, 0.2), loc=(0, 10, -0.1), bevel=0, mat=sbk.make_mat('floor', color=(0.50, 0.47, 0.45), rough=1.0))
    look.setup_render((CW, CH), SAMPLES, exposure=-0.1, look='AgX - Medium High Contrast')
    look.world_sky(STUDIO); look.add_sun(STUDIO)
    # rim light from behind-right
    look.area_light('rim', (target[0] + 4, target[1] + 6, 5), (math.radians(-50), 0, math.radians(145)), 4, (0.8, 0.85, 1.0), 400)
    if extra:
        extra()
    cam = look.game_camera(target[0], target[1], dist=dist, height=look_h + dist * 0.1, look_h=look_h, vfov=30, fstop=22)
    p = os.path.join(TMP, name + '.png')
    look.render(p)
    return p


def main():
    os.makedirs(TMP, exist_ok=True)
    cells = []
    cells.append((studio(lambda: A.build_tree(), 'tree', (0, 0), 17.0, 3.0), 'Hero tree  ·  3.7k tris  ·  1,100 cards'))
    cells.append((studio(lambda: A.build_cottage(), 'cottage', (0, 0), 13.5, 2.2), 'Cottage  ·  10.2k tris'))

    def props():
        lp, _ = A.build_lantern_post(); sbk.move(lp, loc=(-0.9, 0.2, 0))
        cr = A.build_crate(); sbk.move(cr, loc=(0.35, 0, 0))
        cat = A.build_cat(); sbk.move(cat, loc=(0.35, 0, 0.52))
        for i, (x, y, h, r, k) in enumerate([(1.15, 0.0, 0.72, 0.27, 0), (1.6, 0.35, 0.5, 0.2, 1), (1.3, -0.45, 0.3, 0.15, 2)]):
            p = A.build_pot(f'pot{i}', h=h, r=r, seed=i, kind=k); sbk.move(p, loc=(x, y, 0))
        fp = A.build_flowerpot('fp', seed=1, r=0.16); sbk.move(fp, loc=(-0.3, -0.5, 0))
    cells.append((studio(props, 'props', (0.3, 0), 6.5, 1.0,
                         extra=lambda: look.point_light('lamp', (-0.3, 0.2, 2.0), (1, 0.62, 0.3), 25, 0.05)),
                  'Lantern post, crate, cat, pots'))

    def rocks():
        fc = A.build_fairy_chimney(); sbk.move(fc, loc=(-1.0, 1.5, 0))
        b = A.build_boulder(); sbk.move(b, loc=(1.6, -0.6, 0))
        bu = A.build_bush('bush', seed=21, radius=0.7, n_cards=200, card=0.45); sbk.move(bu, loc=(2.6, 0.4, -0.1))
    cells.append((studio(rocks, 'rocks', (0.7, 0.5), 16.0, 2.9), 'Fairy chimney, mossy boulder, bush'))

    def lale():
        P = C.build_lale()
        P.pose(C.LALE_WALK, Matrix.Rotation(math.radians(40), 4, 'Z'))
        C.snap(P.objects(), 0.0)
    cells.append((studio(lale, 'lale', (0, 0), 3.0, 0.68), 'Lale  ·  rigid-part puppet, 16 parts'))

    def lokum():
        K, cpos = C.build_lokum()
        mats = K.pose(C.LOKUM_WALK, Matrix.Rotation(math.radians(55), 4, 'Z'))
        dz = C.snap(K.objects(), 0.0)
        look.point_light('candle', mats['shell'] @ cpos + Vector((0, 0, dz)), (1, 0.6, 0.25), 2.0, 0.01)
    cells.append((studio(lokum, 'lokum', (0, 0), 1.25, 0.15), 'Lokum  ·  candle lantern is a real light'))
    sheet = Image.new('RGB', (1600, 1200), (38, 34, 40))
    d = ImageDraw.Draw(sheet)
    try:
        font = ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf', 17)
    except Exception:
        font = ImageFont.load_default()
    for i, (p, label) in enumerate(cells):
        im = Image.open(p).convert('RGB')
        x, y = (i % 3) * CW + (1 if i % 3 == 2 else 0), (i // 3) * CH
        sheet.paste(im, (x, y))
        d.rectangle([x + 10, y + CH - 36, x + 20 + d.textlength(label, font=font), y + CH - 10], fill=(30, 26, 32))
        d.text((x + 15, y + CH - 33), label, fill=(240, 228, 210), font=font)
    sheet.save(OUT)
    print('saved', OUT)


if __name__ == '__main__':
    main()
