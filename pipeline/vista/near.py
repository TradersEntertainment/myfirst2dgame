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
            ang = math.atan2(p1[1] - p0[1], p1[0] - p0[0])
            cx, cy = (p0[0] + p1[0]) / 2, (p0[1] + p1[1]) / 2
            ln = math.hypot(p1[0] - p0[0], p1[1] - p0[1])
            if ground is not None:
                # a retaining wall over a known level (the square's edge, the parapet): as before
                gl, gt = ground - base_drop, ground + h
            else:
                # a free-standing wall on a slope follows the ground: each course stands on the ground
                # at its own mid-point with a 0.3 m plinth, and the coping steps with it (critique
                # 2026-11-28: the base at the lowest ground under a long segment made 2-4 m walls)
                gm = ground_h(cx, cy)
                gl, gt = min(gm, ground_h(*p0), ground_h(*p1)) - 0.3, gm + h
            v, f, s = box(cx, cy, gl, ln + 0.02, thick, gt - gl, ang)
            p.add(v, f, col)
            if top_col is not None:
                v, f, s = box(cx, cy, gt, ln + 0.04, thick + 0.12, 0.12, ang)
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
    # the square's young plane: late October, half its leaves gone (a broken edge, not a blob)
    if not item.get('no_plane'):
        out.append(world.plane_tree(rng_for('sqplane'), 30, 6, 13.0, colours=[(0.12, 0.09, 0.05)],
                                    leafless=item.get('plane_bare', 0.0)))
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
    la = item.get('lale_at', 2.7)
    side = item.get('lale_faces', 1)
    for k in range(0, 16):
        # his sight-marks: one chisel cut per evening, walking toward the sun's side; the first, beside her
        # hand, is the only one with no date cut under it (the fortieth day's)
        u = la - side * 0.42 + side * 0.24 * k
        mx, my = cx + u * rx - 0.05 * fx, cy + u * ry - 0.05 * fy
        ln = 0.42 if k == 0 else 0.30
        v, f, _ = box(mx, my, g + 0.868, 0.04, ln, 0.016, math.atan2(ry, rx))
        p.add(v, f, (0.12, 0.115, 0.11))
        if k > 0:                                          # the date: two short cuts on the coping's face
            v, f, _ = box(mx + 0.30 * -fx, my + 0.30 * -fy, g + 0.80, 0.10, 0.012, 0.025, math.atan2(ry, rx))
            p.add(v, f, (0.16, 0.155, 0.15))
    out = [p.done()]
    out[0]['anchor'] = np.array([cx, cy, g])
    # cypress near the right edge (just inside the frame), plane trunk + branch at the top-left
    if item.get('cypress', True):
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
    if item.get('branch', True):
        out.append(plo)
    if item.get('lale'):
        out.append(_lale_seated(cx, cy, g, rx, ry, fx, fy, item.get('lale_at', 2.7), item.get('lale_faces', 1)))
    for k, (u, hgt) in enumerate(item.get('figures', [])):
        out.append(_standing(rng_for('fig', k), cx + u * rx - 1.2 * fx, cy + u * ry - 1.2 * fy, g, rx, ry, fx, fy, hgt))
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
        xs_, ys_ = 90 + rng0.uniform(-1.5, 1.5), y0 + 2.4 + rng0.uniform(-0.6, 0.6)
        v, f = blob(xs_, ys_, ground_h(xs_, ys_) + 0.08, 0.22, 0.2, 0.14, rng0, sub=1, rough=0.3)
        p.add(v, f, (0.20, 0.195, 0.19))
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
        v[4:, 0] += r * math.cos(a) * 0.6          # the top ring only (v[3:] also moved a base vertex:
        v[4:, 1] += r * math.sin(a) * 0.6          # the black "shark fins" of the first delivery)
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
        v, f, _ = box(x, yy, gg + 7.42, 1.2, 0.1, 0.1)      # the crossarm at the very top: a T, never a cross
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


def _lale_seated(cx, cy, g, rx, ry, fx, fy, at, side):
    """Lale (1.66 m) seated sideways on the coping, facing along the parapet toward the sun (side = +1:
    screen right).  A drawn silhouette, not a stack of boxes: sloped shoulders and neck, the head turned a
    little toward the light, loose hair breaking the outline, one knee drawn up under her arm, the near leg
    hanging on the yard side below the coping's top, the back hand flat on the stone, a coat to the knee."""
    rng = rng_for('lale2')
    z0 = g + 0.87
    bx, by = cx + at * rx, cy + at * ry
    q = Part('lale', (bx, by, z0))
    coat = (0.050, 0.046, 0.043)
    hair = (0.035, 0.028, 0.024)
    skin = (0.30, 0.22, 0.17)

    def P(u, w, z):            # u along the parapet toward her face, w into the screen, z up from the coping
        return (bx + side * u * rx + w * fx, by + side * u * ry + w * fy, z0 + z)

    def limb(a, b, r0, r1, col, sides=7):
        a, b = np.array(a), np.array(b)
        ax = b - a
        L = np.linalg.norm(ax)
        ax = ax / L
        t = np.cross(ax, [0, 0, 1.0])
        if np.linalg.norm(t) < 1e-3:
            t = np.cross(ax, [1.0, 0, 0])
        t /= np.linalg.norm(t)
        bb = np.cross(ax, t)
        pts = []
        for (c, r) in ((a, r0), (b, r1)):
            for j in range(sides):
                an = 2 * math.pi * j / sides
                pts.append(c + r * (math.cos(an) * t + math.sin(an) * bb))
        f = []
        for j in range(sides):
            k = (j + 1) % sides
            f += [[j, k, sides + k], [j, sides + k, sides + j]]
        pts.append(a)
        pts.append(b)
        for j in range(sides):
            k = (j + 1) % sides
            f += [[2 * sides, k, j], [2 * sides + 1, sides + j, sides + k]]
        q.add(np.array(pts), np.array(f), col)
        for c, r in ((a, r0), (b, r1)):                    # round joints
            v, f2 = blob(c[0], c[1], c[2], r, r, r, rng, sub=1, rough=0.02)
            q.add(v, f2, col)

    # seat and coat skirt (flares a little over the coping)
    v, f = blob(*P(-0.02, 0.0, 0.13), 0.21, 0.19, 0.13, rng, sub=1, rough=0.06)
    q.add(v, f, coat)
    # torso: leaning 12 deg toward the light, narrower at the waist; the back is rounded
    limb(P(-0.04, 0.0, 0.16), P(0.06, 0.0, 0.52), 0.15, 0.135, coat, 9)
    # shoulders: sloped, the far one a little higher (her turn)
    limb(P(0.05, -0.17, 0.50), P(0.07, 0.17, 0.53), 0.075, 0.075, coat)
    # neck and head (turned toward the sun), hair loose to the shoulders, breaking the outline
    limb(P(0.07, 0.0, 0.58), P(0.10, 0.0, 0.68), 0.045, 0.042, skin, 6)
    v, f = blob(*P(0.12, 0.0, 0.79), 0.095, 0.085, 0.115, rng, sub=1, rough=0.03)
    q.add(v, f, hair)
    v, f = blob(*P(0.02, 0.0, 0.70), 0.10, 0.11, 0.15, rng, sub=1, rough=0.35)
    q.add(v, f, hair)
    v, f = blob(*P(-0.02, 0.03, 0.62), 0.07, 0.09, 0.10, rng, sub=1, rough=0.45)
    q.add(v, f, hair)
    # the far knee drawn up, the arm round it
    knee = P(0.40, 0.10, 0.36)
    limb(P(0.02, 0.10, 0.12), knee, 0.075, 0.06, coat)
    limb(knee, P(0.50, 0.10, 0.03), 0.055, 0.045, coat)
    limb(P(0.07, 0.12, 0.49), P(0.25, 0.08, 0.30), 0.045, 0.04, coat)
    limb(P(0.25, 0.08, 0.30), P(0.42, 0.06, 0.40), 0.04, 0.035, coat)
    # the near leg hanging on the yard side, below the coping's top
    limb(P(0.04, -0.12, 0.10), P(0.30, -0.24, 0.06), 0.075, 0.06, coat)
    limb(P(0.30, -0.24, 0.06), P(0.34, -0.30, -0.42), 0.055, 0.045, (0.06, 0.055, 0.05))
    v, f, _ = box(*P(0.38, -0.31, -0.47), 0.20, 0.09, 0.07, math.atan2(ry, rx))      # shoe
    q.add(v, f, (0.03, 0.03, 0.03))
    # the back arm, hand flat on the stone beside the first mark
    limb(P(0.03, -0.16, 0.49), P(-0.22, -0.14, 0.24), 0.04, 0.035, coat)
    limb(P(-0.22, -0.14, 0.24), P(-0.36, -0.10, 0.02), 0.035, 0.03, coat)
    v, f = blob(*P(-0.40, -0.10, 0.015), 0.06, 0.04, 0.015, rng, sub=1, rough=0.05)
    q.add(v, f, skin)
    # a sliver of wine scarf at the neck (where the light reaches it)
    v, f = blob(*P(0.09, 0.0, 0.58), 0.06, 0.07, 0.03, rng, sub=1, rough=0.1)
    q.add(v, f, (0.16, 0.05, 0.05))
    out = q.done()
    return out


def _limb(q, a, b, r0, r1, col, rng, sides=7):
    a, b = np.array(a, float), np.array(b, float)
    ax = b - a
    ax = ax / np.linalg.norm(ax)
    t = np.cross(ax, [0, 0, 1.0])
    if np.linalg.norm(t) < 1e-3:
        t = np.cross(ax, [1.0, 0, 0])
    t /= np.linalg.norm(t)
    bb = np.cross(ax, t)
    pts = []
    for (c, r) in ((a, r0), (b, r1)):
        for j in range(sides):
            an = 2 * math.pi * j / sides
            pts.append(c + r * (math.cos(an) * t + math.sin(an) * bb))
    f = []
    for j in range(sides):
        k = (j + 1) % sides
        f += [[j, k, sides + k], [j, sides + k, sides + j]]
    pts += [a, b]
    for j in range(sides):
        k = (j + 1) % sides
        f += [[2 * sides, k, j], [2 * sides + 1, sides + j, sides + k]]
    q.add(np.array(pts), np.array(f), col)


def _standing(rng, x, y, g, rx, ry, fx, fy, height):
    """A townsperson standing at the parapet after the kirk mevlid, seen from behind against the sea: a long
    dark coat (wider at the hem), sloped shoulders, the head dark (a headscarf or a flat cap)."""
    p = Part('figure', (x, y, g))
    h = height
    s_ = h / 1.7
    lean = rng.uniform(-0.04, 0.04)
    coat = tuple(np.array((0.045, 0.042, 0.040)) * (1 + 0.3 * rng.random_sample()))
    P = lambda u, z: (x + (u + lean * z) * rx, y + (u + lean * z) * ry, g + z)
    for sg in (-1, 1):
        _limb(p, P(0.09 * sg * s_, 0.0), P(0.08 * sg * s_, 0.5 * h), 0.06 * s_, 0.07 * s_, (0.03, 0.03, 0.03), rng)
    _limb(p, P(0, 0.30 * h), P(0, 0.80 * h), 0.20 * s_, 0.17 * s_, coat, rng, 9)     # coat, hem wider
    _limb(p, P(-0.19 * s_, 0.80 * h), P(0.19 * s_, 0.80 * h), 0.065 * s_, 0.065 * s_, coat, rng)  # shoulders
    v, f = blob(*P(0, 0.885 * h), 0.085 * s_, 0.09 * s_, 0.075 * h, rng, sub=1, rough=0.12)
    p.add(v, f, (0.05, 0.045, 0.045))
    if rng.random_sample() < 0.5:                     # a headscarf falling to the shoulders
        v, f = blob(*P(0, 0.84 * h), 0.12 * s_, 0.11 * s_, 0.06 * h, rng, sub=1, rough=0.2)
        p.add(v, f, (0.07, 0.06, 0.06))
    return p.done()


# ---------------------------------------------------------------------------------------------
# round 3, picture D: inside the belfry, looking east at the last sunrise (14 Nov 2004, 06:58)
# ---------------------------------------------------------------------------------------------

def n_belfry(item, spec):
    """The tower's open belfry seen from inside (world.tower's dimensions: floor at the square + 17.35 m,
    four corner piers 0.5 m square to + 19.95 m, the cornice band above).  Four piers, a sill wall 0.95 m
    on every face, the lintel band; the rail along the east sill where her hands rest; the crank's nail on
    the NE pier.  No cross, star or crescent anywhere: piers and plain bands only (P19)."""
    g = item.get('ground', 160.0)
    f0 = g + 17.35
    p = Part('belfry', (0.0, 0.0, f0 + 1.3))
    stone = (0.30, 0.28, 0.25)
    for sx in (-1.6, 1.6):
        for sy in (-1.6, 1.6):
            v, f_, _ = box(sx, sy, f0, 0.55, 0.55, 2.62)
            p.add(v, f_, stone)
    # sill walls (0.95 m) on the four faces, 0.3 m thick, with a worn coping
    for (cx, cy, w, d) in ((1.72, 0.0, 0.3, 3.2), (-1.72, 0.0, 0.3, 3.2), (0.0, 1.72, 3.2, 0.3), (0.0, -1.72, 3.2, 0.3)):
        v, f_, _ = box(cx, cy, f0, w, d, 0.95)
        p.add(v, f_, (0.27, 0.25, 0.23))
        v, f_, _ = box(cx, cy, f0 + 0.95, w + 0.06, d + 0.06, 0.07)
        p.add(v, f_, (0.36, 0.34, 0.31))
    # the lintel band and the cornice above the openings
    for (cx, cy, w, d) in ((1.72, 0.0, 0.4, 3.75), (-1.72, 0.0, 0.4, 3.75), (0.0, 1.72, 3.75, 0.4), (0.0, -1.72, 3.75, 0.4)):
        v, f_, _ = box(cx, cy, f0 + 2.62, w, d, 0.55)
        p.add(v, f_, stone)
    # the floor (boards) and the iron rail along the east sill (her hands' place)
    v, f_ = quad((-1.9, -1.9, f0), (1.9, -1.9, f0), (1.9, 1.9, f0), (-1.9, 1.9, f0))
    p.add(v, f_, (0.18, 0.15, 0.12))
    v, f_, _ = box(1.55, 0.0, f0 + 1.06, 0.05, 2.7, 0.05)
    p.add(v, f_, (0.06, 0.06, 0.06))
    out = p.done()
    out['anchor'] = np.array([0.0, 0.0, f0 + 1.3])
    out['framer'] = True
    return [out]
