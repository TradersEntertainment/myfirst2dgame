"""The mountain as the land's clock: a plan drawing of its lit faces and cast shadows at five hours of
one canon day, from the true sun (pipeline/sky) on the round-3 relief (vista/land.py).

    cd pipeline && python -m vista.sundial [--date 2004-10-08] [--out ../previews/vistas/r3/sundial.png]

Numpy only (a few seconds).  North is up; the town is the white mark; the wedge is the north play
camera's view; each panel is one hour, lit by that minute's sun: Lambert shade plus a cast-shadow march
toward the sun over the relief.
"""
import argparse
import math
import os

import numpy as np
from PIL import Image, ImageDraw, ImageFont

from sky import render
from . import land

LAT, LON = 38.45, 27.35


def _font(size):
    for f in ('/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf',):
        try:
            return ImageFont.truetype(f, size)
        except Exception:
            pass
    return ImageFont.load_default()


def grid(x0=-5000.0, x1=8000.0, y0=-1500.0, y1=11000.0, n=300):
    xs = np.linspace(x0, x1, n)
    ys = np.linspace(y1, y0, int(n * (y1 - y0) / (x1 - x0)))
    X, Y = np.meshgrid(xs, ys)
    return X, Y, land.relief(X, Y, detail=True)


def shade(X, Y, H, sun_alt, sun_az):
    dx = X[0, 1] - X[0, 0]
    dhdy, dhdx = np.gradient(H, Y[1, 0] - Y[0, 0], dx)     # spacing along rows is negative: d/dY directly
    nx, ny, nz = -dhdx, -dhdy, np.ones_like(H)
    nrm = np.sqrt(nx * nx + ny * ny + nz * nz)
    a, z = math.radians(sun_alt), math.radians(sun_az)
    s = np.array([math.cos(a) * math.sin(z), math.cos(a) * math.cos(z), math.sin(a)])
    lam = np.clip((nx * s[0] + ny * s[1] + nz * s[2]) / nrm, 0, 1)
    # cast shadows: march toward the sun
    lit = np.ones_like(H, dtype=bool)
    if sun_alt <= 0:
        return lam * 0, ~lit
    step = dx * 1.5
    tan_a = math.tan(a)
    for k in range(1, 260):
        d = k * step
        hx, hy = X + d * s[0] / math.cos(a), Y + d * s[1] / math.cos(a)
        hh = land.relief(hx, hy, detail=False)
        lit &= ~(hh > H + d * tan_a + 2.0)
        if d * tan_a > 1500:
            break
    return lam * lit, ~lit


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__)
    here = os.path.dirname(os.path.abspath(__file__))
    ap.add_argument('--date', default='2004-10-08')
    ap.add_argument('--times', default='07:35,09:30,12:57,16:00,18:30')
    ap.add_argument('--out', default=os.path.join(here, '..', '..', 'previews', 'vistas', 'r3', 'sundial.png'))
    a = ap.parse_args(argv)
    os.makedirs(os.path.dirname(a.out), exist_ok=True)
    X, Y, H = grid()
    sea = H <= 0.5
    panels = []
    fnt, fsm = _font(16), _font(12)
    for t in a.times.split(','):
        st = render.moment_state(a.date, t, LAT, LON)
        alt, az = st.sun['alt'], st.sun['az']
        lam, sh = shade(X, Y, H, alt, az)
        # paint: lit land warm by the sun's height, shadow cool; sea flat
        warm = np.array([0.93, 0.80, 0.62]) if alt < 12 else np.array([0.90, 0.88, 0.82])
        cool = np.array([0.30, 0.34, 0.44])
        v = lam[..., None]
        img = cool * (1 - v) + warm * v
        img = img * (0.55 + 0.45 * np.clip(H / 1400.0, 0, 1))[..., None]
        img[sea] = np.array([0.42, 0.50, 0.56]) * (0.7 if alt < 12 else 1.0)
        # contour every 200 m, thin
        c = (np.floor(H / 200.0) != np.floor(np.roll(H, 1, 0) / 200.0)) & ~sea
        img[c] *= 0.82
        im = Image.fromarray((np.clip(img, 0, 1) * 255).astype(np.uint8))
        dr = ImageDraw.Draw(im)
        w, h = im.size
        px = lambda x, y: ((x - X[0, 0]) / (X[0, -1] - X[0, 0]) * (w - 1), (Y[0, 0] - y) / (Y[0, 0] - Y[-1, 0]) * (h - 1))  # noqa
        tx, ty = px(0, 0)
        # the north camera's wedge (+-21 deg) and the town
        for s in (-21, 21):
            ex, ey = px(9000 * math.sin(math.radians(s)), 9000 * math.cos(math.radians(s)))
            dr.line([(tx, ty), (ex, ey)], fill=(255, 255, 255), width=1)
        dr.ellipse([tx - 4, ty - 4, tx + 4, ty + 4], fill=(255, 255, 255))
        sx, sy = px(*land.SUMMIT)
        dr.polygon([(sx, sy - 6), (sx - 5, sy + 4), (sx + 5, sy + 4)], outline=(20, 20, 20))
        # the sun's direction arrow
        ax_, ay_ = tx + 40 * math.sin(math.radians(az)), ty - 40 * math.cos(math.radians(az))
        dr.line([(tx, ty), (ax_, ay_)], fill=(255, 210, 120), width=3)
        dr.rectangle([0, 0, w, 40], fill=(16, 16, 18))
        dr.text((6, 3), '%s %s' % (a.date, t), fill=(235, 235, 235), font=fnt)
        dr.text((6, 22), 'sun %+.1f deg, az %.0f' % (alt, az), fill=(200, 200, 200), font=fsm)
        panels.append(im)
    W = sum(p.size[0] for p in panels) + 8 * (len(panels) - 1)
    Hh = panels[0].size[1] + 60
    sheet = Image.new('RGB', (W, Hh), (16, 16, 18))
    x = 0
    for p in panels:
        sheet.paste(p, (x, 0))
        x += p.size[0] + 8
    dr = ImageDraw.Draw(sheet)
    dr.text((8, Hh - 52), 'Dağ güneş saati gibi: sabah sırtların doğu yüzleri, akşam batı yüzleri; zirve ilk ışığı alır, sonuncuyu tutar.',
            fill=(230, 230, 230), font=fsm)
    dr.text((8, Hh - 32), 'The mountain as a sundial (north up; white dot = the town, wedge = the north play camera; yellow = the sun\'s bearing). '
            'Relief: pipeline/vista/land.py round 3.', fill=(190, 190, 190), font=fsm)
    sheet.save(a.out)
    print('wrote', a.out, sheet.size)


if __name__ == '__main__':
    main()
