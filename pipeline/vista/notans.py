"""The four hand notans of round 3 (VISTAS P1): 192-px value plans, four flat greys, drawn from the
design before any render.  The land's skyline is the land's own (ray-cast on land.py, as a painter traces
the mountain he sits in front of); every value and every mass is the plan.  Writes
studies/<id>.notan.png.   cd pipeline && python -m vista.notans
"""
import math
import os

import numpy as np
from PIL import Image, ImageDraw

from . import land

HERE = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'studies')
V0, V1, V2, V3 = 25, 70, 150, 215          # darkest .. lightest (8-bit)


def proj(cam, w, h):
    vf = math.radians(cam['vfov'])
    tv = math.tan(vf / 2)
    th = tv * cam['aspect']

    def xy(az, el):
        da = math.radians((az - cam['yaw'] + 180) % 360 - 180)
        de = math.radians(el - cam['pitch'])
        return (0.5 + math.tan(da) / (2 * th)) * w, (0.5 - math.tan(de) / (2 * tv)) * h

    def az_of(x):
        return cam['yaw'] + math.degrees(math.atan((x / w - 0.5) * 2 * th))
    return xy, az_of


def skyline(cam, w, h, rmin=0.0, rmax=40000.0):
    xy, az_of = proj(cam, w, h)
    azs = [az_of(x + 0.5) for x in range(w)]
    if rmin or rmax < 40000.0:
        els = []
        for az in azs:
            a = math.radians(az)
            d = np.concatenate([np.arange(max(rmin, 5.0), 2000.0, 15.0), np.arange(2000.0, 40000.0, 40.0)])
            d = d[d <= rmax]
            xs, ys = cam['pos_W'][0] + d * math.sin(a), cam['pos_W'][1] + d * math.cos(a)
            hs = np.maximum(land.relief(xs, ys), 0.0)
            el = np.degrees(np.arctan2(hs - cam['pos_W'][2] - land.apparent_drop(d), d))
            els.append(float(max(el.max(), -land.sea_dip_deg(cam['pos_W'][2]))))
    else:
        els = land.horizon_profile(cam['pos_W'], azs)
    return [xy(az, el)[1] for az, el in zip(azs, els)], xy


def spec(name):
    import json
    return json.load(open(os.path.join(HERE, name + '.vista.json')))


def draw_a():
    s = spec('r3_a_arrival')
    cam = s['camera']
    w, h = 192, int(round(192 / cam['aspect']))
    im = Image.new('L', (w, h), V2)                          # the sky: the light value (moonlit, lifted right)
    d = ImageDraw.Draw(im)
    far, xy = skyline(cam, w, h, rmin=2500.0)                 # the mountain beyond 2.5 km
    near, _ = skyline(cam, w, h, rmin=60.0, rmax=2500.0)      # the quarter and the near foothills
    for x in range(w):
        d.line([(x, far[x]), (x, h)], fill=V1)                # the mountain: one mid-dark mass
        d.line([(x, max(near[x], far[x] + 1)), (x, h)], fill=V0)
    # the quarter is one dark mass up to its roofs (~ +3.5 m over its ground)
    tx, ty = xy(math.degrees(math.atan2(0 - cam['pos_W'][0], 0 - cam['pos_W'][1])), math.degrees(math.atan2(183 - cam['pos_W'][2], 50.6)))
    d.rectangle([tx - 5, ty, tx + 5, h], fill=V0)            # the tower: the darkest vertical, a third from the left
    d.ellipse([tx - 2.5, ty + 12, tx + 2.5, ty + 17], fill=V3)   # the dial: the lightest object on the land
    # the mist in the ravine: a pale band low across the quarter's foot
    d.rectangle([0, int(h * 0.80), w, int(h * 0.86)], fill=V1)
    im.save(os.path.join(HERE, 'r3_a_arrival.notan.png'))


def draw_bc(name, morning):
    s = spec(name)
    cam = s['camera']
    w, h = 192, 108
    sl, xy = skyline(cam, w, h, rmin=150.0)
    im = Image.new('L', (w, h), V2 if not morning else V3)
    d = ImageDraw.Draw(im)
    sea_y = xy(cam['yaw'], -land.sea_dip_deg(cam['pos_W'][2]))[1]
    if not morning:
        # evening: the sky mid-light; the aureole and the glitter road the lightest; the sea a step under
        # the sky; the land below (plain, roofs, parapet, Lale) one dark silhouette; the island mid-dark
        sx, sy = xy(263.2, -0.2)
        d.ellipse([sx - 22, sy - 12, sx + 22, sy + 10], fill=V3)
        d.rectangle([0, sea_y, w, h], fill=V2)
        d.polygon([(sx - 2, sea_y), (sx + 2, sea_y), (sx + 9, h * 0.80), (sx - 9, h * 0.80)], fill=V3)
        for x in range(w):
            if sl[x] < sea_y - 0.5:
                d.line([(x, sl[x]), (x, sea_y)], fill=V1)       # the island
        d.rectangle([0, int(h * 0.80), w, h], fill=V0)        # plain edge, roofs below, parapet: one dark band
    else:
        # morning: the sky lightest low, a step darker high; the sea the DARK flat band (cool, in the earth's
        # shadow); the island and the land front-lit, mid-light; the parapet in the mosque's shadow, dark
        d.rectangle([0, 0, w, int(h * 0.25)], fill=V2)
        d.rectangle([0, sea_y, w, h], fill=V1)
        for x in range(w):
            if sl[x] < sea_y - 0.5:
                d.line([(x, sl[x]), (x, sea_y)], fill=V2)
        d.rectangle([0, int(h * 0.80), w, int(h * 0.90)], fill=V2)   # plain and roofs in the first sun; the mist
        d.rectangle([0, int(h * 0.90), w, h], fill=V0)
    im.save(os.path.join(HERE, name + '.notan.png'))


def draw_d():
    s = spec('r3_d_last_sunrise')
    cam = s['camera']
    w, h = 192, 108
    sl, xy = skyline(cam, w, h, rmin=10.0)
    im = Image.new('L', (w, h), V2)
    d = ImageDraw.Draw(im)
    sx, sy = xy(114.0, 0.8)
    d.ellipse([sx - 30, sy - 22, sx + 30, sy + 8], fill=V3)   # the sun and its aureole: the lightest
    for x in range(w):
        d.line([(x, sl[x]), (x, h)], fill=V1)                 # the low hills and the valley's mist
    d.rectangle([0, int(h * 0.74), w, h], fill=V0)            # the roofs below, backlit
    # the belfry: the SE pier a dark vertical at the right third, the sill along the bottom
    px_ = xy(math.degrees(math.atan2(1.6 + 1.1, -1.6 - 0.4)), 0)[0]
    d.rectangle([px_ - 8, 0, px_ + 10, h], fill=V0)
    d.rectangle([0, int(h * 0.93), w, h], fill=V0)
    im.save(os.path.join(HERE, 'r3_d_last_sunrise.notan.png'))


def main():
    draw_a()
    draw_bc('r3_b_gurup', False)
    draw_bc('r3_c_morning', True)
    draw_d()
    print('notans written to', HERE)


if __name__ == '__main__':
    main()
