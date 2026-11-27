"""Near dressing per study (the play plane's surroundings), as world.Part geometry tagged 'near'.

Each item of a study file's "near" list names one builder here.  Items carry an explicit "layer"
so the layer split does not depend on their anchor's distance.
"""
import math

import numpy as np

from . import land, world
from .world import Part, box, quad, column, blob, hip_roof, ground_h, rng_for


def build(item, spec):
    fn = globals().get('n_' + item['kind'])
    if fn is None:
        raise ValueError('unknown near item %s' % item['kind'])
    parts = fn(item, spec)
    for p in parts:
        p['tag'] = 'near:' + item['kind']
        if item.get('layer'):
            p['layer'] = item['layer']
        if p.get('framer') and item.get('framer_layer'):
            p['layer'] = item['framer_layer']
    return parts


def _wall_run(p, pts, h, thick, col, top_col=None, base_drop=1.5, ground=None, seg=2.0):
    for (a, b) in zip(pts[:-1], pts[1:]):
        L = math.hypot(b[0] - a[0], b[1] - a[1])
        n = max(1, int(L / seg))
        for i in range(n):
            t0, t1 = i / n, (i + 1) / n
            p0 = (a[0] + (b[0] - a[0]) * t0, a[1] + (b[1] - a[1]) * t0)
            p1 = (a[0] + (b[0] - a[0]) * t1, a[1] + (b[1] - a[1]) * t1)
            g0 = ground if ground is not None else ground_h(*p0)
            g1 = ground if ground is not None else ground_h(*p1)
            ang = math.atan2(p1[1] - p0[1], p1[0] - p0[0])
            cx, cy = (p0[0] + p1[0]) / 2, (p0[1] + p1[1]) / 2
            gl = min(g0, g1)
            v, f, s = box(cx, cy, gl - base_drop, math.hypot(p1[0] - p0[0], p1[1] - p0[1]) + 0.02, thick,
                          max(g0, g1) - gl + base_drop + h, ang)
            p.add(v, f, col)
            if top_col is not None:
                v, f, s = box(cx, cy, max(g0, g1) + h, math.hypot(p1[0] - p0[0], p1[1] - p0[1]) + 0.04,
                              thick + 0.12, 0.12, ang)
                p.add(v, f, top_col)


# ---------------------------------------------------------------------------------------------
# study (a): the square's far side and the plain street row
# ---------------------------------------------------------------------------------------------

def n_square_edge(item, spec):
    """The square's north edge: the retaining wall over the ravine with an iron rail, two benches,
    a lamp post, a young plane tree, a low kiosk."""
    p = Part('square', (0, 14, 161))
    _wall_run(p, [(-13, 16), (20, 16.5), (48, 13)], 0.9, 0.5, (0.38, 0.36, 0.33), (0.46, 0.44, 0.41),
              base_drop=30.0, ground=160.0, seg=40.0)
    for x in np.arange(-12, 47, 2.2):
        v, f = column(x, 15.5 + 1.0 * math.cos(x / 25), 160.9, 161.9, 0.025, 4)
        p.add(v, f, (0.06, 0.06, 0.06))
    # the stepped lane's head on the west side: an iron railing only (the eye sees down over it)
    for yy in np.arange(-24, 14, 1.6):
        v, f = column(-11.0 - 0.05 * yy, yy, 160.0, 161.0, 0.02, 4)
        p.add(v, f, (0.06, 0.06, 0.06))
    v, f, s = box(-11.0, -5.0, 160.95, 0.05, 38.0, 0.05, math.radians(-3))
    p.add(v, f, (0.06, 0.06, 0.06))
    for (x, y) in ((-6, 12), (12, 12.5)):
        v, f, s = box(x, y, 160.0, 1.8, 0.5, 0.45)
        p.add(v, f, (0.22, 0.18, 0.14))
    v, f = column(16, 11, 160, 164.5, 0.08, 6)
    p.add(v, f, (0.08, 0.08, 0.08))
    v, f, s = box(16, 11, 164.5, 0.35, 0.35, 0.45)
    p.add(v, f, (0.25, 0.24, 0.20))
    out = [p.done()]
    out[0]['anchor'] = np.array([0, 14, 161])
    out.append(world.plane_tree(rng_for('sqplane'), 30, 6, 13.0, colours=[(0.18, 0.13, 0.06)]))
    k = Part('kiosk', (26, -2, 161))
    v, f, s = box(26, -2, 160, 4, 3, 2.8)
    k.add(v, f, (0.45, 0.43, 0.40))
    v, f = hip_roof(26, -2, 162.8, 4, 3, 0.8)
    k.add(v, f, (0.25, 0.25, 0.26))
    out.append(k.done())
    return out


def n_street_row(item, spec):
    """A plain dark street row (the play's houses) in front of the camera of Frame B: house fronts on
    the line W y = -8.5, eaves 4.0-4.6 m above the street (160 m), with a gap at the square."""
    p = Part('row', (0, -8.5, 162))
    rng = rng_for('row')
    x = -40.0
    while x < 45:
        w = rng.uniform(6, 9)
        if -12 < x < -2:
            x += 1.0
            continue
        eave = 160.0 + rng.uniform(4.0, 4.6)
        v, f, s = box(x + w / 2, -5.6, 159.5, w, 5.8, eave - 159.5)
        p.add(v, f, (0.30, 0.29, 0.27))
        v, f = hip_roof(x + w / 2, -5.6, eave, w, 5.8, 1.4, 0.0, over=0.6)
        p.add(v, f, (0.22, 0.13, 0.10))
        x += w
    # the street itself (cobbles) between row and camera
    v, f = quad((-60, -40, 159.98), (60, -40, 159.98), (60, -8.5, 159.98), (-60, -8.5, 159.98))
    p.add(v, f, (0.16, 0.15, 0.14))
    out = p.done()
    out['anchor'] = np.array([0, -8.5, 162])
    return [out]


# ---------------------------------------------------------------------------------------------
# study (b): the mosque yard's parapet (Gurup Sekisi)
# ---------------------------------------------------------------------------------------------

def n_parapet(item, spec):
    """The yard's levelled floor, its WSW parapet with a cut-stone coping (his chisel sight-marks are
    a detail for the near pass), a cypress at the right edge, the plane's lowest branch as framer."""
    cx, cy = item['at']
    yaw = math.radians(spec['camera']['yaw'])
    g = item['level']
    fx, fy = math.sin(yaw), math.cos(yaw)            # view direction
    rx, ry = math.cos(yaw), -math.sin(yaw)           # screen right
    p = Part('parapet', (cx, cy, g))
    # yard paving from camera to the parapet
    cam = spec['camera']['pos_W']
    a = (cx - 40 * rx, cy - 40 * ry)
    b = (cx + 40 * rx, cy + 40 * ry)
    back = 26.0
    v, f = quad((a[0], a[1], g), (b[0], b[1], g), (b[0] - back * fx, b[1] - back * fy, g),
                (a[0] - back * fx, a[1] - back * fy, g))
    p.add(v, f, (0.30, 0.29, 0.27))
    # parapet: 0.75 m high, 0.5 m thick, coping 0.6 m; a retaining wall dropping 6 m below it
    _wall_run(p, [a, b], 0.75, 0.5, (0.42, 0.40, 0.37), (0.52, 0.50, 0.47), base_drop=16.0, ground=g, seg=80.0)
    # his sight-marks: small chisel cuts along the coping (a darker notch every ~0.3 m near Lale)
    for k in range(-6, 7):
        mx, my = cx + (2.7 + 0.31 * k) * rx, cy + (2.7 + 0.31 * k) * ry
        v, f, _ = box(mx, my, g + 0.87, 0.03, 0.30, 0.012, math.atan2(ry, rx))
        p.add(v, f, (0.22, 0.21, 0.20))
    out = [p.done()]
    out[0]['anchor'] = np.array([cx, cy, g])
    # cypress near the right edge (just inside the frame), plane trunk + branch at the top-left
    c1 = (cx + 8.6 * rx - 3.0 * fx, cy + 8.6 * ry - 3.0 * fy)
    cyp = world.cypress(rng_for('pcyp'), c1[0], c1[1], 15.0)
    cyp['verts'][:, 2] += g - ground_h(*c1)
    cyp['framer'] = True
    out.append(cyp)
    pl = Part('planebranch', (cx, cy, g + 10))
    # the plane's lowest branch entering the top-left corner: a few late leaves on twigs, not a cloud
    bx, by = cx - 8.5 * rx - 9 * fx, cy - 8.5 * ry - 9 * fy
    rng = rng_for('pbranch')
    for k in range(5):
        t = k / 4.0
        px = bx + (t * 4.0) * rx + t * 1.0 * fx
        py = by + (t * 4.0) * ry + t * 1.0 * fy
        for j in range(3):
            v, f = blob(px + rng.uniform(-0.4, 0.4), py + rng.uniform(-0.4, 0.4), g + 6.9 - 0.9 * t + rng.uniform(-0.35, 0.2),
                        0.32, 0.32, 0.22, rng, sub=1, rough=0.35)
            pl.add(v, f, (0.13, 0.09, 0.045))
    v, f, _ = box(bx + 1.5 * rx, by + 1.5 * ry, g + 6.9, 4.5, 0.07, 0.07, math.atan2(ry, rx))
    pl.add(v, f, (0.16, 0.14, 0.12))
    plo = pl.done()
    plo['framer'] = True
    out.append(plo)
    if item.get('lale'):
        # Lale seated on the coping in the right third, facing the sea: a silhouette (1.66 m figure)
        lx, ly = cx + 2.7 * rx, cy + 2.7 * ry
        z0 = g + 0.87
        q = Part('lale', (lx, ly, z0))
        coat = (0.045, 0.040, 0.036)
        ang = math.atan2(ry, rx)
        v, f, _ = box(lx, ly, z0, 0.40, 0.30, 0.34, ang)            # hips on the coping
        q.add(v, f, coat)
        v, f, _ = box(lx + 0.02 * fx, ly + 0.02 * fy, z0 + 0.32, 0.36, 0.24, 0.36, ang)   # torso
        q.add(v, f, coat)
        v, f, _ = box(lx + 0.05 * fx, ly + 0.05 * fy, z0 + 0.66, 0.30, 0.22, 0.10, ang)   # shoulders, scarf
        q.add(v, f, (0.12, 0.035, 0.035))
        rng = rng_for('lale')
        v, f = blob(lx + 0.06 * fx, ly + 0.06 * fy, z0 + 0.86, 0.105, 0.11, 0.125, rng, sub=1, rough=0.05)
        q.add(v, f, (0.05, 0.04, 0.035))
        # braid down the back, satchel at the hip
        v, f, _ = box(lx - 0.08 * fx, ly - 0.08 * fy, z0 + 0.45, 0.06, 0.05, 0.35, ang)
        q.add(v, f, (0.04, 0.03, 0.025))
        v, f, _ = box(lx - 0.24 * rx, ly - 0.24 * ry, z0 + 0.05, 0.10, 0.28, 0.26, ang)
        q.add(v, f, (0.10, 0.08, 0.06))
        # legs over the outer side of the parapet
        for sgn in (-1, 1):
            v, f, _ = box(lx + 0.35 * fx + sgn * 0.1 * rx, ly + 0.35 * fy + sgn * 0.1 * ry, z0 - 0.45, 0.13, 0.15, 0.50, ang)
            q.add(v, f, coat)
        out.append(q.done())
    return out


# ---------------------------------------------------------------------------------------------
# study (c): his garden wall, the persimmon, the bus shelter, the pole and wires
# ---------------------------------------------------------------------------------------------

def n_upper_lane(item, spec):
    y0 = item.get('y', 352.0)
    g = ground_h(100, y0)
    out = []
    p = Part('gardenwall', (100, y0 + 4, g))
    # his garden wall: a low rubble wall either side of the gate, ending in a broken stub
    _wall_run(p, [(91, y0 + 4.6), (98, y0 + 4.5)], 0.75, 0.55, (0.34, 0.32, 0.29), (0.42, 0.40, 0.37), seg=0.6)
    _wall_run(p, [(101.5, y0 + 4.5), (121.8, y0 + 4.3)], 0.75, 0.55, (0.34, 0.32, 0.29), (0.42, 0.40, 0.37), seg=0.6)
    # the garden's east wall running down to the lane: its shadow (sun from behind-right) lies across
    # the verge toward the left - where the frost stays
    _wall_run(p, [(122.0, y0 + 4.3), (121.0, y0 - 2.5)], 0.95, 0.55, (0.34, 0.32, 0.29), (0.42, 0.40, 0.37), seg=0.6)
    # a heap of field stones and a low step by the gate
    rng0 = rng_for('stones')
    for k in range(9):
        v, f = blob(90 + rng0.uniform(-1.5, 1.5), y0 + 2.4 + rng0.uniform(-0.6, 0.6), g + 0.2, 0.35, 0.3, 0.25, rng0, sub=1, rough=0.3)
        p.add(v, f, (0.30, 0.29, 0.27))
    out.append(p.done())
    # the persimmon: bare branches (as a light crown of twigs = sparse blobs) and orange fruit
    rng = rng_for('persimmon')
    t = Part('persimmon', (112, y0 + 8, g))
    v, f = column(112, y0 + 8, g - 0.3, g + 2.6, 0.16, 6)
    t.add(v, f, (0.12, 0.10, 0.09))
    for k in range(14):
        a = rng.uniform(0, 2 * math.pi)
        r = rng.uniform(0.3, 2.6)
        v, f = column(112 + r * math.cos(a) * 0.5, y0 + 8 + r * math.sin(a) * 0.5, g + 2.2, g + 2.6 + rng.uniform(0.8, 2.5), 0.04, 4)
        v[3:, 0] += r * math.cos(a) * 0.6
        v[3:, 1] += r * math.sin(a) * 0.6
        t.add(v, f, (0.10, 0.09, 0.08))
    for k in range(9):
        a = rng.uniform(0, 2 * math.pi)
        r = rng.uniform(0.6, 2.4)
        v, f = blob(112 + r * math.cos(a), y0 + 8 + r * math.sin(a), g + 3.2 + rng.uniform(0, 1.6), 0.09, 0.09, 0.09, rng, sub=1, rough=0.05)
        t.add(v, f, (0.55, 0.20, 0.04))
    out.append(t.done())
    # bus shelter: concrete back, tin roof, a bench
    s = Part('shelter', (84, y0 + 2, g))
    v, f, _ = box(84, y0 + 3.0, g, 3.2, 0.15, 2.3)
    s.add(v, f, (0.42, 0.41, 0.39))
    v, f, _ = box(84, y0 + 2.3, g + 2.3, 3.6, 1.6, 0.08)
    s.add(v, f, (0.30, 0.31, 0.32))
    for xx in (82.6, 85.4):
        v, f = column(xx, y0 + 1.6, g, g + 2.3, 0.04, 4)
        s.add(v, f, (0.2, 0.2, 0.2))
    v, f, _ = box(84, y0 + 2.6, g + 0.45, 2.6, 0.4, 0.06)
    s.add(v, f, (0.25, 0.2, 0.15))
    out.append(s.done())
    # wooden poles (wires are drawn by the compositor between their tops)
    pl = Part('poles', (120, y0, g))
    for (x, yy) in ((60, y0 - 1), (120, y0 - 1.5), (178, y0 - 3)):
        gg = ground_h(x, yy)
        v, f = column(x, yy, gg - 0.5, gg + 7.5, 0.11, 6)
        pl.add(v, f, (0.18, 0.15, 0.12))
        v, f, _ = box(x, yy, gg + 7.0, 1.2, 0.1, 0.1)
        pl.add(v, f, (0.18, 0.15, 0.12))
    out.append(pl.done())
    return out


def n_north_fringe(item, spec):
    """Where the town frays north of the upper lane: a few houses with gardens and sheds down the
    slope, a half-built concrete house, fig and pomegranate trees."""
    out = []
    rng = rng_for('fringe')
    for k in range(26):
        x, y = rng.uniform(-260, 90), rng.uniform(372, 640)
        if math.hypot(x - 100, y - 330) < 45:
            continue
        stor = 1 + (rng.random_sample() < 0.35)
        out.append(world.house(rng_for('fr', k), x, y, math.radians(rng.uniform(-10, 10)), rng.uniform(6, 9),
                               rng.uniform(6, 8.5), stor, None, flat_roof=rng.random_sample() < 0.2))
        for j in range(rng.randint(1, 3)):
            out.append(world.olive_tree(rng, x + rng.uniform(-12, 12), y + rng.uniform(6, 14), 0.7, trunk=True))
    return out
