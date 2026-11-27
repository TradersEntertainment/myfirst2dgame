"""Common small props of KF1 (code, cinematic): Lokum's lantern with its harness, grandfather's taper
tin with eight beeswax tapers, and the neighbour's small copper watering can.

cmn_lokum_lantern (origin custom = the lantern's base on the shell top): a square brass candle
lantern 0.08 x 0.08 m, 0.16 m to the top of its ring, four panes (glass slot; the hour band is a
runtime parameter, lavender for 05:17), a short candle stub, domed cap with vent holes, tarnished
brass polished at the edges; on a leather harness (two 2 cm straps round the shell, felt pads
under the base) with decades of wax drips on the leather. Flame point 0.065 above the base.
cmn_taper_tin (origin ground): an old tea tin 0.12 x 0.08 x 0.20, its print worn to the metal at
the edges, hung on a nail through a hole at the back; eight beeswax tapers with undyed paper
collars standing out of it. cmn_watering_can_small (origin ground): hammered copper, tinned
inside, a long spout, dented.
"""
import math
import os
import sys

import numpy as np

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'sat'))

from cozykit import geo, glass, surface  # noqa: E402
from cozykit.registry import asset  # noqa: E402

from _sat import slab, uv_project  # noqa: E402


@asset('cmn_lokum_lantern', category='prop_small', layer='play', origin='custom', tags=['light', 'lantern', 'flame', 'brass',
       'lokum', 'kf1'], profile='cinematic', notes='origin = base on the shell top; flame 0.065 above it.')
def lokum_lantern(k):
    at = surface.MapAtlas(k.id + '_atlas', px=1024)
    m = at.region('brass', (0, 0.5, 0.5, 1), 0, 0, 0.3, 0.3, seed=21)
    edge = surface.smooth(m.noise(0.02, 3, salt=1), 0.3, 0.7)
    surface.metal(m, 'brass', polish=edge * 0.7, tarnish=0.6, hammered=0.0003)
    le = at.region('leather', (0.5, 0.5, 1, 1), 0, 0, 1.2, 0.3, seed=22)
    n = le.noise(0.01, 3, salt=1)
    le.col = surface.lerp(surface.hexc('#5A4434'), surface.hexc('#4A3A2E'), surface.smooth(n, -0.5, 0.5))
    wax = surface.smooth(le.noise(0.03, 3, salt=2), 0.45, 0.8)
    surface.mark(le, wax, '#C9B587', 0.8, rough=0.55, hgt=0.0008)
    le.rough[:] = np.where(wax > 0.5, le.rough, 0.75)
    fe = at.region('felt', (0, 0, 0.25, 0.25), 0, 0, 0.1, 0.1, seed=23)
    fe.col[:] = surface.hexc('#6E6254')
    fe.rough[:] = 1.0
    w = at.region('wax', (0.25, 0, 0.5, 0.25), 0, 0, 0.1, 0.1, seed=24)
    w.col[:] = surface.hexc('#D2C29A')
    w.rough[:] = 0.55
    f = at.region('fire', (0.5, 0, 0.75, 0.25), 0, 0, 0.1, 0.1, seed=25)
    f.col = surface.lerp(surface.hexc('#FFB46B'), surface.hexc('#FFF0D0'), surface.smooth(f.Y, 0.02, 0.07))
    fl = at.files()
    k.material('opaque', fl['base'], normal=fl['normal'], orm=fl['orm'])
    glass.declare(k, 'glass', color=(0.722, 0.787, 0.738), rough=0.07)
    k.material('emit_fire', fl['base'], emit=30.0)
    parts = []
    s = 0.04
    base = slab('base', -s - 0.004, s + 0.004, -s - 0.004, s + 0.004, 0.0, 0.012, bevel=0.002)
    uv_project(base, at, 'brass')
    parts.append(base)
    for sx in (-1, 1):
        for sy in (-1, 1):
            post = geo.box('post', (0.006, 0.006, 0.1), loc=(sx * s, sy * s, 0.062), bevel=0.0012, segs=1)
            uv_project(post, at, 'brass')
            parts.append(post)
    for i in range(4):
        a = i * math.pi / 2
        g = geo.box('pane', (0.074, 0.002, 0.096), loc=(math.cos(a) * s * 0.97, math.sin(a) * s * 0.97, 0.062),
                    bevel=0.0, segs=1, rot=(0, 0, a + math.pi / 2), slot='glass')
        geo.uv_fill(g, at.rect('felt', 0.3))
        parts.append(g)
    top = slab('top', -s - 0.006, s + 0.006, -s - 0.006, s + 0.006, 0.112, 0.12, bevel=0.002)
    uv_project(top, at, 'brass')
    cap = geo.lathe('cap', [(0.05, 0.12), (0.035, 0.135), (0.015, 0.145), (0.0, 0.147)], segs=4,
                    region=at.rect('brass', 0.1), rot=(0, 0, math.pi / 4))
    ring = geo.torus('ring', 0.009, 0.0022, loc=(0, 0, 0.152), rot=(math.pi / 2, 0, 0), seg=12, rseg=5)
    uv_project(ring, at, 'brass')
    parts += [top, cap, ring]
    stub = geo.cyl('stub', 0.013, 0.013, 0.035, loc=(0, 0, 0.03), segs=10)
    uv_project(stub, at, 'wax')
    flame = geo.lathe('flame', [(0.0, 0.049), (0.003, 0.052), (0.005, 0.058), (0.004, 0.066), (0.0, 0.076)], segs=8,
                      region=at.rect('fire', 0.1), slot='emit_fire')
    parts += [stub, flame]
    # harness: two straps round the shell (an ellipse 0.40 x 0.30 at the shell's widest, 0.13 below the
    # base), felt pads under the base, buckles
    for ang in (0.0, math.pi / 2):
        pts = []
        for t in np.linspace(-1.0, 1.0, 13):
            phi = t * math.pi * 0.5
            rx = 0.2 if ang == 0 else 0.15
            x = math.sin(phi) * rx
            z = -0.13 * (1 - math.cos(phi)) - 0.002
            if ang == 0:
                pts.append((x, 0.0, z))
            else:
                pts.append((0.0, x, z))
        strap = geo.tube('strap', pts, [0.011] * len(pts), sides=4)
        geo.move(strap, scale=(1, 1, 1))
        uv_project(strap, at, 'leather')
        parts.append(strap)
    pad = geo.box('pad', (0.1, 0.1, 0.01), loc=(0, 0, -0.004), bevel=0.003, segs=2)
    uv_project(pad, at, 'felt')
    parts.append(pad)
    k.light((0, 0, 0.065), color='#CEACD3', cd=6.0, radius=1.8)
    return k.merge(parts)


@asset('cmn_taper_tin', category='prop_small', layer='play', tags=['tin', 'taper', 'kf1'], profile='cinematic',
       notes='grandfather\'s taper tin; hung on a nail through a hole at the back top.')
def taper_tin(k):
    at = surface.MapAtlas(k.id + '_atlas', px=1024)
    m = at.region('tin', (0, 0.25, 1, 1), 0, 0, 0.4, 0.3, seed=31)
    surface.metal(m, 'tin', tarnish=0.5)
    printed = surface.smooth(np.minimum(np.minimum(m.X % 0.2, 0.2 - m.X % 0.2), np.minimum(m.Y, 0.2 - m.Y)), 0.003, 0.012)
    pal = surface.lerp(surface.hexc('#3E4A44'), surface.hexc('#5E4E3A'), (m.Y > 0.12).astype(np.float32))
    surface.mark(m, printed * surface.smooth(m.noise(0.02, 3, salt=1), -0.6, 0.1), pal, 0.85, rough=0.55)
    m.metal *= 1 - printed * 0.8
    em = surface.disc_mask(m, 0.1, 0.1, 0.03, 0.003)
    surface.mark(m, em * printed, '#8E7A52', 0.8)
    surface.rust(m, surface.smooth(0.02 - m.Y, 0, 0.02) * 0.6)
    w = at.region('wax', (0, 0, 0.5, 0.25), 0, 0, 0.2, 0.1, seed=32)
    n = w.noise(0.005, 3, salt=1)
    w.col = surface.lerp(surface.hexc('#D8C9A2'), surface.hexc('#C4AE80'), surface.smooth(n, -0.5, 0.6))
    w.rough[:] = 0.5
    p = at.region('paper', (0.5, 0, 1, 0.25), 0, 0, 0.2, 0.1, seed=33)
    surface.paper(p, yellow=0.5)
    fl = at.files()
    k.material('opaque', fl['base'], normal=fl['normal'], orm=fl['orm'])
    parts = []
    tin = geo.box('tin', (0.12, 0.08, 0.2), loc=(0, 0, 0.1), bevel=0.006, segs=2)
    geo.wonk(tin, 0.0015, 12.0, seed=2)
    uv_project(tin, at, 'tin')
    parts.append(tin)
    rng = k.rng('tapers')
    for i in range(8):
        x = -0.04 + (i % 4) * 0.027 + rng.uniform(-0.004, 0.004)
        y = -0.015 + (i // 4) * 0.03
        L = rng.uniform(0.22, 0.28)
        tilt = rng.uniform(-0.12, 0.12)
        t = geo.cyl('taper', 0.0045, 0.004, L, loc=(x, y, 0.06 + L / 2), segs=6)
        geo.move(t, rot=(tilt * 0.5, tilt, 0), pivot=(x, y, 0.06))
        uv_project(t, at, 'wax')
        c = geo.cyl('collar', 0.007, 0.007, 0.025, loc=(x, y, 0.06 + L * 0.72), segs=6)
        geo.move(c, rot=(tilt * 0.5, tilt, 0), pivot=(x, y, 0.06))
        uv_project(c, at, 'paper')
        parts += [t, c]
    nail = geo.cyl('nail', 0.0025, 0.0025, 0.05, loc=(0, 0.04, 0.185), segs=6, rot=(math.pi / 2, 0, 0))
    uv_project(nail, at, 'tin')
    parts.append(nail)
    return k.merge(parts)


@asset('cmn_watering_can_small', category='prop_small', layer='play', tags=['copper', 'can', 'kf1'], profile='cinematic')
def watering_can(k):
    at = surface.MapAtlas(k.id + '_atlas', px=512)
    m = at.region('cu', (0, 0, 1, 1), 0, 0, 0.5, 0.5, seed=41)
    surface.metal(m, 'copper', tarnish=0.6, hammered=0.0006)
    surface.mark(m, surface.smooth(m.noise(0.04, 3, salt=1), 0.5, 0.8), '#6F8C80', 0.5, rough=0.8)
    fl = at.files()
    k.material('opaque', fl['base'], normal=fl['normal'], orm=fl['orm'])
    body = geo.lathe('body', [(0.0, 0.0), (0.06, 0.0), (0.065, 0.01), (0.062, 0.09), (0.04, 0.12), (0.02, 0.125),
                              (0.0, 0.125)], segs=16, region=at.rect('cu', 0.05))
    geo.wonk(body, 0.003, 15.0, seed=3)
    spout = geo.tube('spout', [(0.05, 0.0, 0.03), (0.12, 0.0, 0.09), (0.17, 0.0, 0.15)], [0.008, 0.006, 0.005], sides=8,
                     cap_end=True)
    rose = geo.cyl('rose', 0.012, 0.008, 0.02, loc=(0.175, 0, 0.158), segs=10, rot=(0, math.radians(40), 0))
    handle = geo.tube('handle', [(-0.06, 0, 0.09), (-0.08, 0, 0.13), (-0.03, 0, 0.16), (0.02, 0, 0.125)], [0.004] * 4,
                      sides=6)
    for o in (spout, rose, handle):
        uv_project(o, at, 'cu')
    return k.merge([body, spout, rose, handle])
