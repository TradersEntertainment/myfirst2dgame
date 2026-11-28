"""Rahmi the baker in the Serbest language: lofted cloth, a head of planes, real hands, no generated human.

A heavy man of about sixty, 1.70 m, standing, his weight back on his heels, forearms bare and floured,
a white cloth cap pulled flat, a white apron tied high over the belly and falling to the shin, a grey
moustache. He is one of the living: under any light his shadow is his own (only Lale's is not).
"""
import math

from mathutils import Vector

from serbest import geo
from serbest.geo import V, tube
from serbest import build as B


def build_baker(at=(-0.95, 0.15), facing=1.0):
    """facing +1: he faces +X (towards her), -1: away."""
    mt = B.M()
    flour = B.mat('flour_skin', '#A98C78', 0.75, spec=0.2)
    white = B.mat('apron', '#D9D4C8', 0.85, sheen=0.3, bump=('wool', 380.0, 0.2))
    cardigan = B.mat('cardigan', '#4F5049', 0.9, sheen=0.3, bump=('wool', 220.0, 0.4))
    trous = B.mat('b_trousers', '#3E3C3A', 0.85, sheen=0.25, bump=('wool', 300.0, 0.25))
    shoe = B.mat('b_shoe', '#2E2622', 0.5, spec=0.4)
    grey = B.mat('moustache', '#8F8A84', 0.6)
    skin = B.mat('b_skin', '#8A6650', 0.58, spec=0.3)
    ox, oy = at
    f = facing
    X = Vector((f, 0, 0))
    Y = Vector((0, 1, 0))
    Z = Vector((0, 0, 1))

    def P(x, y, z):
        return Vector((ox, oy, 0)) + X * x + Y * y + Z * z

    objs = []
    # legs: short, heavy, a little apart, feet turned out
    for s in (-1, 1):
        hip, knee, ank = P(0.0, 0.11 * s, 0.86), P(0.02, 0.12 * s, 0.47), P(-0.02, 0.13 * s, 0.10)
        objs.append(tube('baker_leg', [hip, knee, ank], [(0.10, 0.10), 0.072, 0.058], trous, ref=Y, n=12, subd=1))
        toe = P(0.20, 0.17 * s, 0.03)
        objs.append(tube('baker_shoe', [ank + Z * 0.02, ank, P(0.07, 0.15 * s, 0.045), toe], [0.055, (0.056, 0.05), (0.05, 0.035), (0.04, 0.022)],
                         shoe, ref=Y, n=12, subd=1))
    # body: a barrel, belly forward, the chest broad, the shoulders round and low (cardigan)
    body = [P(-0.01, 0, 0.80), P(0.03, 0, 0.92), P(0.06, 0, 1.06), P(0.03, 0, 1.22), P(-0.01, 0, 1.36), P(-0.02, 0, 1.44)]
    objs.append(tube('baker_body', body, [(0.20, 0.15), (0.255, 0.20), (0.26, 0.21), (0.215, 0.18), (0.20, 0.13), (0.09, 0.08)],
                     cardigan, ref=Y, n=18, subd=2))
    # the apron: tied high over the belly, a slightly bowed panel to the shin, its strings round the waist
    rows = []
    BZ = [(0.80, -0.01, 0.20, 0.15), (0.92, 0.03, 0.255, 0.20), (1.06, 0.06, 0.26, 0.21), (1.22, 0.03, 0.215, 0.18), (1.36, -0.01, 0.20, 0.13)]

    def body_at(z):
        z = min(max(z, BZ[0][0]), BZ[-1][0])
        for (z0, x0, r0, s0), (z1, x1, r1, s1) in zip(BZ, BZ[1:]):
            if z0 <= z <= z1:
                t = (z - z0) / (z1 - z0)
                return x0 + (x1 - x0) * t, r0 + (r1 - r0) * t, s0 + (s1 - s0) * t
        return BZ[-1][1:]

    for i, z in enumerate((1.33, 1.22, 1.10, 0.98, 0.88, 0.72, 0.54, 0.36)):
        if z >= 0.88:
            cx, rx, ry = body_at(z)
            rx += 0.012
            ry += 0.012
            span = 0.55 if z > 1.25 else 0.75 if z > 1.15 else 1.15
        else:                                     # below the belly it hangs straight, a little back towards the shins
            cx, rx, ry = body_at(0.95)
            rx = rx + 0.012 - (0.88 - z) * 0.16
            ry = ry + 0.01
            span = 1.15
        row = []
        for k in range(9):
            ang = (-1 + 2 * k / 8) * span
            x = cx + math.cos(ang) * rx + 0.005 * math.sin(k * 2.2 + i) * max(0.0, 0.9 - z)
            row.append(P(x, math.sin(ang) * ry, z))
        rows.append(row)
    objs.append(geo.grid_panel('baker_apron', rows, white, thickness=0.006, subd=2))
    objs.append(tube('baker_string', [P(0.06 + 0.2, -0.2, 1.0), P(-0.05, -0.215, 1.0), P(-0.2, 0, 1.0), P(-0.05, 0.215, 1.0), P(0.06 + 0.2, 0.2, 1.0)],
                     [0.008] * 5, white, ref=Z, n=6, subd=1))
    # neck and head: broad, a heavy jaw, a short nose of planes, grey moustache, the cap
    neck_a, neck_b = P(-0.02, 0, 1.40), P(0.0, 0, 1.50)
    objs.append(tube('baker_neck', [neck_a, neck_b], [0.07, 0.065], skin, ref=Y, n=12, subd=1))
    C = P(0.01, 0, 1.585)
    axes = (X, Y if f > 0 else -Y, Z)

    def sculpt(x, y, z):
        if z < 0:                                     # a wide heavy jaw, jowls
            y *= 1.0 + 0.10 * min(1.0, -z / 0.09)
        if x > 0.07:
            x = 0.07 + (x - 0.07) * 0.5
        if x > 0.05:                                  # a short broad nose
            prof = max(0.0, min(1.0, (0.02 - z) / 0.05)) if z > -0.03 else max(0.0, 1 - (-0.03 - z) / 0.012)
            x += 0.022 * prof * B.gauss(y, 0.011)
        x += 0.007 * B.gauss(z - 0.022, 0.009) * B.gauss(abs(y) - 0.032, 0.03) * (1 if x > 0.04 else 0)
        x -= 0.008 * B.gauss(z - 0.004, 0.011) * B.gauss(abs(y) - 0.032, 0.012) * (1 if x > 0.04 else 0)
        return x, y, z

    objs.append(geo.ellipsoid('baker_head', C, axes, (0.098, 0.082, 0.112), skin, seg=40, rings=24, subd=1, deform=sculpt))
    # moustache: a heavy grey bar under the nose
    mz = -0.040
    pts = [C + X * 0.083 + Y * (yy) + Z * (mz - 0.012 * abs(yy) / 0.04) for yy in (-0.042, -0.02, 0.0, 0.02, 0.042)]
    objs.append(tube('baker_moustache', pts, [0.006, 0.009, 0.010, 0.009, 0.006], grey, ref=Z, n=8, subd=1))
    for s in (-1, 1):                                   # lowered lids, heavy brows (grey)
        objs.append(tube('baker_lid', [C + X * 0.080 + Y * (0.018 * s) + Z * 0.004, C + X * 0.078 + Y * (0.040 * s) + Z * 0.0],
                         [0.0016, 0.0013], mt['hair'], ref=Z, n=6, subd=1))
        objs.append(tube('baker_brow', [C + X * 0.088 + Y * (0.012 * s) + Z * 0.026, C + X * 0.083 + Y * (0.048 * s) + Z * 0.022],
                         [0.0045, 0.0035], grey, ref=Z, n=6, subd=1))
    # the cap: a soft white cloth cap pulled flat on the skull, a fold at the band
    cap = geo.ellipsoid('baker_cap', C + Z * 0.05 - X * 0.008, axes, (0.104, 0.09, 0.075), white, seg=32, rings=16, subd=1,
                        deform=lambda x, y, z: (x, y, max(z, -0.012) * (0.75 if z > 0 else 1.0)))
    objs.append(cap)
    objs.append(tube('baker_capband', [C + Z * 0.035 - X * 0.12, C + Z * 0.035 + X * 0.12], [(0.0, 0.0)] * 2, white, n=4, subd=0))
    objs[-1].hide_render = True
    # arms: cardigan sleeves pushed to the elbow, bare floured forearms, the hands loose and heavy at his sides
    for s in (-1, 1):
        sh = P(-0.02, 0.215 * s, 1.34)
        el = P(-0.03, 0.25 * s, 1.06)
        wr = P(0.06, 0.24 * s, 0.84)
        objs.append(tube('baker_sleeve', [sh + Z * 0.02, sh, el], [0.08, 0.078, 0.07], cardigan, ref=Y, n=12, subd=1))
        objs.append(tube('baker_cuff', [el + (el - sh).normalized() * -0.01, el + (wr - el).normalized() * 0.04], [0.074, 0.072], cardigan,
                         ref=Y, n=12, subd=1))
        objs.append(tube('baker_forearm', [el, B.lerp(el, wr, 0.5), wr], [0.056, 0.05, 0.038], flour, ref=Y, n=12, subd=1))
        side = 'l' if s * f > 0 else 'r'
        hd = wr + (wr - el).normalized() * 0.08
        J = {'hand_' + side: tuple(wr), 'grip_' + side: tuple(hd), 'lowerarm_' + side: tuple(el)}
        objs += B.hand('baker_hand_' + side, J, side, 'rest', {'skin': flour, 'glove': flour}, glove=False)
    for o in objs:
        o['serbest_baker'] = True
    return objs
