"""A check sheet: every fitted asset from the front (orthographic, neutral light) with the rule's points as red
crosses and the pivot of a moving part as a blue ring, so a point off its feature shows at a glance.

    nice -n 19 /opt/sunturn/venv/bin/python -m playkit.check        (from pipeline/)
writes previews/feel_lab/kit/check_fit.jpg
"""
import math
import os

import numpy as np

from . import bl
from . import common as C

PPM = 150          # pixels per metre
GAP = 0.35


def main():
    bpy = bl.bpy_()
    fit = C.load_json(C.FIT_JSON)['assets']
    bpy.ops.wm.open_mainfile(filepath=os.path.join(C.CACHE, 'kit.blend'))
    sc = bpy.context.scene
    names = list(fit)
    # rows: posts and lanterns; bollards, bell, gallows; boards and sign posts; door lamps
    rows = [[n for n in names if n.startswith(p)] for p in (('pk_post', 'pk_lantern'), ('pk_bollard', 'pk_bell', 'pk_gallows'),
                                                          ('pk_board', 'pk_signpost'), ('pk_door',))]
    place = {}
    y_top = 0.0
    for r in rows:
        x = 0.0
        hmax = max(fit[n]['bbox'][1][2] - min(0.0, fit[n]['bbox'][0][2]) for n in r)
        for n in r:
            lo, hi = fit[n]['bbox'][0], fit[n]['bbox'][1]
            ox = x - lo[0]
            oz = y_top - hmax - min(0.0, lo[2]) if fit[n]['moving'] else y_top - hmax
            if fit[n]['moving']:
                oz = y_top - hi[2] - 0.1
            place[n] = (ox, oz)
            x += (hi[0] - lo[0]) + GAP
        y_top -= hmax + 0.5
    W = max(place[n][0] + fit[n]['bbox'][1][0] for n in names) + 0.3
    H = -y_top + 0.2
    for n, (ox, oz) in place.items():
        bpy.data.objects[n].location = (ox, 0.0, oz)
    C.setup_cycles(bpy, sc, 12)
    sc.render.resolution_x = int(W * PPM)
    sc.render.resolution_y = int(H * PPM)
    sc.render.film_transparent = True
    sc.view_settings.view_transform = 'Standard'
    w = bpy.data.worlds.new('w')
    sc.world = w
    w.color = (0.55, 0.55, 0.58)
    ld = bpy.data.lights.new('key', 'SUN')
    ld.energy = 2.5
    lo_ = bpy.data.objects.new('key', ld)
    sc.collection.objects.link(lo_)
    lo_.rotation_euler = (math.radians(60), 0, math.radians(-30))
    cam = bpy.data.cameras.new('cam')
    cam.type = 'ORTHO'
    cam.ortho_scale = max(W, H)
    co_ = bpy.data.objects.new('cam', cam)
    sc.collection.objects.link(co_)
    sc.camera = co_
    cx, cz = W / 2 - 0.15, -H / 2 + 0.1
    co_.location = (cx, -30, cz)
    co_.rotation_euler = (math.radians(90), 0, 0)
    out = os.path.join(C.CACHE, 'check.png')
    sc.render.filepath = out
    bpy.ops.render.render(write_still=True)
    from PIL import Image, ImageDraw
    im = Image.open(out).convert('RGBA')
    bg = Image.new('RGBA', im.size, (34, 34, 38, 255))
    bg.alpha_composite(im)
    d = ImageDraw.Draw(bg)
    rw, rh = im.size
    ppm = max(rw, rh) / max(W, H)

    def px(x, z):
        return (rw / 2 + (x - cx) * ppm, rh / 2 - (z - cz) * ppm)

    for n, (ox, oz) in place.items():
        a = fit[n]
        for k, p in a['rule'].items():
            if not isinstance(p, list) or len(p) != 2:
                continue
            X, Y = px(ox + p[0], oz + p[1])
            d.line([(X - 7, Y), (X + 7, Y)], fill=(255, 40, 40, 255), width=2)
            d.line([(X, Y - 7), (X, Y + 7)], fill=(255, 40, 40, 255), width=2)
        if a['moving']:
            X, Y = px(ox, oz)
            d.ellipse([X - 6, Y - 6, X + 6, Y + 6], outline=(80, 160, 255, 255), width=2)
        X, Y = px(ox + a['bbox'][0][0], oz + min(a['bbox'][0][2], 0))
        d.text((X, Y + 4), n.replace('pk_', ''), fill=(230, 230, 230, 255))
        if not a['moving']:
            X0, Y0 = px(ox - 0.3, oz)
            X1, Y1 = px(ox + 0.3, oz)
            d.line([(X0, Y0), (X1, Y1)], fill=(120, 200, 120, 255), width=1)
    os.makedirs(C.PREV, exist_ok=True)
    dst = os.path.join(C.PREV, 'check_fit.jpg')
    bg.convert('RGB').save(dst, quality=90)
    print('wrote', dst, bg.size)


if __name__ == '__main__':
    main()
