"""Saatli as one world: every house, tree, wall and landmark is generated here, deterministically, in W
(x east, y north, h up; metres).  The three studies look at the SAME town from three cameras; a study
file only chooses the camera, the hour, the air and its near dressing.

Output is plain numpy geometry ("parts"): each part is a dict with
    verts (N,3) float64 in W, faces (M,3) int, col (M,3) linear albedo per face, emit (M,3) per face,
    kind (str), anchor (3,) a representative W point (used for the layer split and culling).
The Blender side (`build.py`) only turns parts into meshes.
"""
import math

import numpy as np

from . import land

# ---------------------------------------------------------------------------------------------
# palette (linear albedo).  Chosen to keep the chroma ceiling: lime-wash is warm white, not cream;
# tiles are aged clay, not orange.
# ---------------------------------------------------------------------------------------------
WASH = [(0.62, 0.60, 0.55), (0.66, 0.63, 0.56), (0.58, 0.56, 0.52), (0.60, 0.55, 0.47), (0.52, 0.52, 0.52),
        (0.55, 0.50, 0.46), (0.50, 0.52, 0.55), (0.58, 0.52, 0.50)]
STONE = [(0.30, 0.28, 0.25), (0.26, 0.24, 0.21), (0.34, 0.31, 0.27)]
TILE = [(0.30, 0.15, 0.10), (0.26, 0.14, 0.10), (0.33, 0.18, 0.12), (0.22, 0.13, 0.10), (0.28, 0.17, 0.13)]
CONCRETE = (0.36, 0.35, 0.33)
WIN_DARK = (0.035, 0.035, 0.04)
OLIVE = [(0.075, 0.085, 0.060), (0.085, 0.095, 0.070), (0.065, 0.078, 0.058), (0.095, 0.10, 0.08)]
CYPRESS = (0.030, 0.045, 0.030)
PLANE_AUT = [(0.20, 0.14, 0.06), (0.17, 0.12, 0.06), (0.14, 0.11, 0.06)]
POPLAR_AUT = [(0.30, 0.24, 0.07), (0.26, 0.21, 0.07)]
POPLAR_BARE = (0.16, 0.14, 0.12)
EUCALYPT = (0.10, 0.12, 0.11)
GRAVE = (0.62, 0.62, 0.60)
NETS = [(0.30, 0.08, 0.06), (0.06, 0.16, 0.10), (0.08, 0.10, 0.22), (0.30, 0.22, 0.06)]


def rng_for(*keys):
    h = 2166136261
    for k in keys:
        for c in str(k):
            h = ((h ^ ord(c)) * 16777619) & 0xFFFFFFFF
    return np.random.RandomState(h)


# ---------------------------------------------------------------------------------------------
# primitive builders (faces are triangles; colours per face)
# ---------------------------------------------------------------------------------------------

class Part(object):
    __slots__ = ('verts', 'faces', 'col', 'emit', 'kind', 'anchor', 'tag')

    def __init__(self, kind, anchor, tag=''):
        self.verts, self.faces, self.col, self.emit = [], [], [], []
        self.kind, self.anchor, self.tag = kind, np.asarray(anchor, float), tag

    def add(self, v, f, col, emit=(0, 0, 0)):
        base = sum(len(a) for a in self.verts)
        v = np.asarray(v, float)
        f = np.asarray(f, int)
        self.verts.append(v)
        self.faces.append(f + base)
        c = np.asarray(col, float)
        if c.ndim == 1:
            c = np.tile(c, (len(f), 1))
        e = np.asarray(emit, float)
        if e.ndim == 1:
            e = np.tile(e, (len(f), 1))
        self.col.append(c)
        self.emit.append(e)

    def done(self):
        if not self.verts:
            return None
        return dict(verts=np.concatenate(self.verts), faces=np.concatenate(self.faces),
                    col=np.concatenate(self.col), emit=np.concatenate(self.emit), kind=self.kind,
                    anchor=self.anchor, tag=self.tag)


def quad(a, b, c, d):
    return np.array([a, b, c, d]), np.array([[0, 1, 2], [0, 2, 3]])


def box(cx, cy, z0, w, d, h, yaw=0.0):
    """Axis box rotated by yaw (rad) about z; returns verts, faces (12 tris), and face 'side' ids:
    0 bottom 1 top 2 south(-y) 3 north 4 west 5 east."""
    ca, sa = math.cos(yaw), math.sin(yaw)
    pts = []
    for zz in (z0, z0 + h):
        for (u, v) in ((-w / 2, -d / 2), (w / 2, -d / 2), (w / 2, d / 2), (-w / 2, d / 2)):
            pts.append((cx + u * ca - v * sa, cy + u * sa + v * ca, zz))
    f = [[0, 2, 1], [0, 3, 2], [4, 5, 6], [4, 6, 7], [0, 1, 5], [0, 5, 4], [2, 3, 7], [2, 7, 6],
         [3, 0, 4], [3, 4, 7], [1, 2, 6], [1, 6, 5]]
    side = [0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5]
    return np.array(pts), np.array(f), np.array(side)


def hip_roof(cx, cy, z0, w, d, rise, yaw=0.0, over=0.45):
    """Hipped roof over a w x d footprint (w along local x), eaves at z0, ridge along the long side."""
    ca, sa = math.cos(yaw), math.sin(yaw)
    W, D = w / 2 + over, d / 2 + over
    if W >= D:
        r = W - D
        loc = [(-W, -D, 0), (W, -D, 0), (W, D, 0), (-W, D, 0), (-r, 0, rise), (r, 0, rise)]
        f = [[0, 1, 5], [0, 5, 4], [2, 3, 4], [2, 4, 5], [3, 0, 4], [1, 2, 5]]
    else:
        r = D - W
        loc = [(-W, -D, 0), (W, -D, 0), (W, D, 0), (-W, D, 0), (0, -r, rise), (0, r, rise)]
        f = [[0, 1, 4], [1, 2, 5], [1, 5, 4], [2, 3, 5], [3, 0, 4], [3, 4, 5]]
    pts = [(cx + u * ca - v * sa, cy + u * sa + v * ca, z0 + z) for (u, v, z) in loc]
    # underside (so the overhang is not see-through from below)
    pts += [(cx + u * ca - v * sa, cy + u * sa + v * ca, z0 - 0.05) for (u, v, z) in loc[:4]]
    f += [[6, 8, 7], [6, 9, 8]]
    return np.array(pts), np.array(f)


def blob(cx, cy, cz, rx, ry, rz, rng, sub=1, rough=0.25):
    """A lumpy ellipsoid (tree crown) from an icosphere."""
    v, f = _ico(sub)
    n = v.copy()
    k = 1.0 + rough * (rng.random_sample(len(v)) - 0.5) * 2
    # a few big lobes so crowns are not spheres
    for _ in range(3):
        dvec = rng.normal(size=3)
        dvec /= np.linalg.norm(dvec)
        k += 0.18 * np.maximum(n @ dvec, 0) ** 3
    v = v * k[:, None]
    v[:, 2] = np.where(v[:, 2] < -0.3, -0.3 + (v[:, 2] + 0.3) * 0.4, v[:, 2])   # flattish base
    v = v * np.array([rx, ry, rz]) + np.array([cx, cy, cz])
    return v, f


_ICO = {}


def _ico(sub):
    if sub in _ICO:
        return _ICO[sub][0].copy(), _ICO[sub][1].copy()
    t = (1 + 5 ** 0.5) / 2
    v = [(-1, t, 0), (1, t, 0), (-1, -t, 0), (1, -t, 0), (0, -1, t), (0, 1, t), (0, -1, -t), (0, 1, -t),
         (t, 0, -1), (t, 0, 1), (-t, 0, -1), (-t, 0, 1)]
    f = [(0, 11, 5), (0, 5, 1), (0, 1, 7), (0, 7, 10), (0, 10, 11), (1, 5, 9), (5, 11, 4), (11, 10, 2), (10, 7, 6),
         (7, 1, 8), (3, 9, 4), (3, 4, 2), (3, 2, 6), (3, 6, 8), (3, 8, 9), (4, 9, 5), (2, 4, 11), (6, 2, 10),
         (8, 6, 7), (9, 8, 1)]
    v = [np.array(p, float) / np.linalg.norm(p) for p in v]
    for _ in range(sub):
        cache = {}
        nf = []

        def mid(a, b):
            key = (min(a, b), max(a, b))
            if key not in cache:
                m = v[a] + v[b]
                v.append(m / np.linalg.norm(m))
                cache[key] = len(v) - 1
            return cache[key]
        for (a, b, c) in f:
            ab, bc, ca = mid(a, b), mid(b, c), mid(c, a)
            nf += [(a, ab, ca), (b, bc, ab), (c, ca, bc), (ab, bc, ca)]
        f = nf
    V, F = np.array(v), np.array(f)
    _ICO[sub] = (V, F)
    return V.copy(), F.copy()


def spindle(cx, cy, z0, height, radius, rng, sides=7, rings=9, lean=(0.0, 0.0)):
    """Cypress: a narrow flame-shaped column with a slightly irregular outline."""
    pts, f = [], []
    for i in range(rings + 1):
        t = i / rings
        prof = radius * (0.55 + 1.6 * t) * (1 - t) ** 0.9 if t > 0 else radius * 0.45
        prof *= 1.0 + 0.10 * (rng.random_sample() - 0.5)
        for j in range(sides):
            a = 2 * math.pi * (j + 0.5 * (i % 2)) / sides
            rr = prof * (1 + 0.12 * (rng.random_sample() - 0.5))
            pts.append((cx + rr * math.cos(a) + lean[0] * t * t * height,
                        cy + rr * math.sin(a) + lean[1] * t * t * height, z0 + t * height))
    for i in range(rings):
        for j in range(sides):
            a = i * sides + j
            b = i * sides + (j + 1) % sides
            c = (i + 1) * sides + (j + 1) % sides
            d = (i + 1) * sides + j
            f += [[a, b, c], [a, c, d]]
    top = len(pts)
    pts.append((cx + lean[0] * height, cy + lean[1] * height, z0 + height * 1.03))
    for j in range(sides):
        f.append([rings * sides + j, rings * sides + (j + 1) % sides, top])
    return np.array(pts), np.array(f)


def column(cx, cy, z0, z1, r, sides=6):
    pts = []
    for zz in (z0, z1):
        for j in range(sides):
            a = 2 * math.pi * j / sides
            pts.append((cx + r * math.cos(a), cy + r * math.sin(a), zz))
    f = []
    for j in range(sides):
        a, b = j, (j + 1) % sides
        f += [[a, b, sides + b], [a, sides + b, sides + a]]
    return np.array(pts), np.array(f)


def ground_h(x, y):
    """The ground as the terrain mesh has it (relief AND terraces), so walls, houses and trees stand
    on the surface that is drawn, never on a surface up to one terrace step above or below it."""
    X, Y = np.array([x], float), np.array([y], float)
    return float(land.terraces(X, Y, land.relief(X, Y))[0][0])


# ---------------------------------------------------------------------------------------------
# houses
# ---------------------------------------------------------------------------------------------

def house(rng, x, y, yaw, w, d, storeys, lit=None, flat_roof=False, tag=''):
    """One house standing on the slope: the base goes down to the lowest ground under its footprint
    (the downhill side shows a stone storey); hipped tile roof (or a flat concrete roof with rebar
    and a solar tank); windows on the south and west faces.  lit: None or dict(fraction, ...)"""
    p = Part('house', (x, y, 0), tag)
    ca, sa = math.cos(yaw), math.sin(yaw)
    corners = [(x + u * ca - v * sa, y + u * sa + v * ca) for u in (-w / 2, w / 2) for v in (-d / 2, d / 2)]
    hs = [ground_h(cx, cy) for cx, cy in corners]
    g_lo, g_hi = min(hs), max(hs)
    base = g_lo - 0.6
    eave = g_hi + storeys * 2.9 + 0.3
    p.anchor = np.array([x, y, eave])
    wash = WASH[rng.randint(len(WASH))]
    jit = 1 + 0.06 * (rng.random_sample(3) - 0.5)
    wash = tuple(np.clip(np.array(wash) * jit, 0, 1))
    stone = STONE[rng.randint(len(STONE))]
    plinth = g_hi - base
    # stone lower storey on the downhill side when the drop is large, washed walls above
    if plinth > 1.6:
        v, f, s = box(x, y, base, w, d, plinth + 0.2, yaw)
        p.add(v, f, stone)
        v, f, s = box(x, y, base + plinth + 0.2, w, d, eave - base - plinth - 0.2, yaw)
        p.add(v, f, wash)
    else:
        v, f, s = box(x, y, base, w, d, eave - base, yaw)
        p.add(v, f, wash)
    # a cumba (projecting upper bay) on some two-storey houses, on the south face
    if storeys >= 2 and rng.random_sample() < 0.35:
        bw = min(w * 0.45, 3.2)
        bx = rng.uniform(-w / 2 + bw / 2 + 0.3, w / 2 - bw / 2 - 0.3)
        cxb = x + bx * ca - (-d / 2 - 0.45) * sa
        cyb = y + bx * sa + (-d / 2 - 0.45) * ca
        v, f, s = box(cxb, cyb, eave - 2.6, bw, 0.9, 2.5, yaw)
        p.add(v, f, wash)
    if flat_roof:
        v, f, s = box(x, y, eave, w + 0.2, d + 0.2, 0.25, yaw)
        p.add(v, f, CONCRETE)
        for k in range(rng.randint(3, 7)):                    # rebar stubs "for the son"
            u = rng.uniform(-w / 2, w / 2)
            vv = rng.choice([-d / 2, d / 2])
            v, f = column(x + u * ca - vv * sa, y + u * sa + vv * ca, eave + 0.25, eave + 1.1, 0.05, 4)
            p.add(v, f, (0.12, 0.08, 0.06))
        if rng.random_sample() < 0.7:
            _solar(p, rng, x, y, eave + 0.25, yaw, w, d)
    else:
        rise = min(w, d) / 2 * math.tan(math.radians(rng.uniform(20, 27)))
        v, f = hip_roof(x, y, eave, w, d, rise, yaw)
        tile = TILE[rng.randint(len(TILE))]
        tile = tuple(np.clip(np.array(tile) * (1 + 0.15 * (rng.random_sample() - 0.5)), 0, 1))
        p.add(v, f, tile)
        if rng.random_sample() < 0.45:
            _solar(p, rng, x, y, eave + rise * 0.5, yaw, w, d)
        if rng.random_sample() < 0.4:                          # TV aerial
            u = rng.uniform(-w / 4, w / 4)
            v, f = column(x + u * ca, y + u * sa, eave + rise, eave + rise + 2.2, 0.03, 3)
            p.add(v, f, (0.1, 0.1, 0.1))
    # chimneys (they smoke in November)
    chims = []
    for k in range(1 + (rng.random_sample() < 0.3)):
        u = rng.uniform(-w / 2 + 0.6, w / 2 - 0.6)
        vv = rng.choice([-1, 1]) * rng.uniform(d / 6, d / 3)     # off the ridge
        cxk, cyk = x + u * ca - vv * sa, y + u * sa + vv * ca
        top = eave + (min(w, d) / 2 * 0.45) + rng.uniform(0.9, 1.5)
        v, f, s = box(cxk, cyk, eave - 0.2, 0.45, 0.45, top - eave + 0.2, yaw)
        p.add(v, f, (0.42, 0.40, 0.37))
        # the Aegean village cap: a small pitched tile hood on four stubs, no wider than 1.4 x the
        # stack and never with side vents (a slab cap on a stack reads as a cross at 160 px)
        v, f = hip_roof(cxk, cyk, top + 0.12, 0.40, 0.40, 0.16, yaw, over=0.06)
        p.add(v, f, TILE[rng.randint(len(TILE))])
        if rng.random_sample() < 0.4:                          # or a clay pipe with a tin cowl
            v, f = column(cxk + 0.1, cyk + 0.1, top, top + 0.45, 0.08, 6)
            p.add(v, f, (0.30, 0.20, 0.15))
        chims.append((cxk, cyk, top + 0.1))
    # windows: south face (toward the ravine) and west face; lit ones carry an emission id
    wins = []
    lit_frac = 0.0 if lit is None else lit.get('fraction', 0.0)
    house_lit = rng.random_sample() < (lit.get('house_p', 0.0) if lit else 0.0)
    nfl = max(1, int(round((eave - g_hi) / 2.9)))
    for face in ('S', 'W'):
        L = w if face == 'S' else d
        n = max(1, int(L / 2.6))
        for fl in range(nfl):
            zc = g_hi + 1.5 + fl * 2.9
            if zc > eave - 0.8:
                continue
            for i in range(n):
                if rng.random_sample() < 0.15:
                    continue
                u = -L / 2 + (i + 0.5) * L / n + rng.uniform(-0.2, 0.2)
                ww, hh = 0.8, 1.15
                if face == 'S':
                    loc = [(u - ww / 2, -d / 2 - 0.03, zc - hh / 2), (u + ww / 2, -d / 2 - 0.03, zc - hh / 2),
                           (u + ww / 2, -d / 2 - 0.03, zc + hh / 2), (u - ww / 2, -d / 2 - 0.03, zc + hh / 2)]
                else:
                    loc = [(-w / 2 - 0.03, u + ww / 2, zc - hh / 2), (-w / 2 - 0.03, u - ww / 2, zc - hh / 2),
                           (-w / 2 - 0.03, u - ww / 2, zc + hh / 2), (-w / 2 - 0.03, u + ww / 2, zc + hh / 2)]
                pts = [(x + a * ca - b * sa, y + a * sa + b * ca, c) for (a, b, c) in loc]
                on = house_lit and rng.random_sample() < 0.55
                if on:
                    wid = rng.random_sample()
                    e = (1.0, wid, 0.0 if rng.random_sample() < 0.8 else 1.0)   # R=1, G=id, B=kind (0 bulb, 1 tv)
                    col = (0.05, 0.045, 0.035)
                else:
                    e = (0, 0, 0)
                    col = WIN_DARK if rng.random_sample() < 0.7 else (0.20, 0.18, 0.15)   # shutters
                v, f = quad(*pts)
                p.add(v, f, col, e)
                wins.append(on)
    # a door on the south face at ground level (dark)
    u = rng.uniform(-w / 2 + 0.8, w / 2 - 0.8)
    zc = ground_h(x + u * ca, y + u * sa)
    loc = [(u - 0.5, -d / 2 - 0.03, zc), (u + 0.5, -d / 2 - 0.03, zc), (u + 0.5, -d / 2 - 0.03, zc + 2.1),
           (u - 0.5, -d / 2 - 0.03, zc + 2.1)]
    v, f = quad(*[(x + a * ca - b * sa, y + a * sa + b * ca, c) for (a, b, c) in loc])
    p.add(v, f, (0.06, 0.05, 0.045))
    out = p.done()
    out['chimneys'] = chims
    return out


def _solar(p, rng, x, y, z, yaw, w, d):
    ca, sa = math.cos(yaw), math.sin(yaw)
    u = rng.uniform(-w / 4, w / 4)
    cx, cy = x + u * ca, y + u * sa
    # panel tilted toward the south, white tank behind
    v = np.array([(cx - 1.0, cy - 0.9, z + 0.1), (cx + 1.0, cy - 0.9, z + 0.1), (cx + 1.0, cy + 0.2, z + 1.0),
                  (cx - 1.0, cy + 0.2, z + 1.0)])
    p.add(v, [[0, 1, 2], [0, 2, 3]], (0.05, 0.06, 0.08))
    vv, f, s = box(cx, cy + 0.6, z + 1.0, 1.6, 0.55, 0.55, 0.0)
    p.add(vv, f, (0.60, 0.60, 0.58))


def town_houses(lit=None, cull=None):
    """The whole town: the old quarter on the north bank, the south bank round the square, the lower
    town down the stepped lane to the gate, the upper lane.  Houses stand along the contour in
    irregular rows, with gaps for gardens, cross-lanes and the mosque yard."""
    parts = []
    rows = []
    # north bank (Yukarı Mahalle): rows every ~13 m from y 118 to 345
    yy = 118.0
    rng = rng_for('quarter-rows')
    while yy < 350:
        rows.append(('N', yy))
        yy += rng.uniform(10.5, 16.0)
    yy = -40.0
    while yy > -330:
        rows.append(('S', yy))
        yy -= rng.uniform(11.0, 17.0)
    for side, yrow in rows:
        r = rng_for('row', side, round(yrow, 1))
        if side == 'N':
            x0, x1 = -330.0 + 60 * r.random_sample(), 360.0 + 80 * (yrow > 300)
        else:
            x0, x1 = -900.0 + 300 * (yrow < -200), 330.0
        x = x0 + r.uniform(0, 8)
        while x < x1:
            w = r.uniform(6.0, 10.5)
            d = r.uniform(6.5, 10.0)
            # gaps: gardens, cross-lanes (every ~70 m), the mosque yard, the square, the ravine
            gap = r.random_sample() < 0.16
            if side == 'N' and -100 < x < -35 and 288 < yrow < 340:
                gap = True                       # the mosque and its yard
            if side == 'N' and yrow > 318 and 20 < x < 175:
                gap = True                       # the upper lane opens north at his house (vista C)
            if side == 'S' and abs(x) < 55 and yrow > -60:
                gap = True
            lane = (math.sin(x / 11.0) > 0.985)
            if not gap and not lane:
                if cull is None or cull(x, yrow):
                    town_density = 1.0
                    if side == 'S' and x < -300:
                        town_density = max(0.15, 1 - (-300 - x) / 750.0)
                    if r.random_sample() < town_density:
                        yaw = math.radians(r.uniform(-7, 7))
                        stor = 1 + (r.random_sample() < 0.55) + (r.random_sample() < 0.08)
                        flat = r.random_sample() < 0.12
                        hrng = rng_for('house', side, round(x, 1), round(yrow, 1))
                        hl = None
                        if lit:
                            # lit households come in groups with gaps: a clustered field, not scatter
                            cl = float(land.vnoise(np.array([x / 38.0]), np.array([yrow / 30.0]), 61)[0])
                            hl = dict(lit, house_p=float(np.clip((cl - lit.get('threshold', 0.55)) * 4.0, 0, 0.9)))
                        hp = house(hrng, x + w / 2, yrow + r.uniform(-1.5, 1.5), yaw, w, d, stor, hl, flat,
                                   tag='%s:%d:%d' % (side, x, yrow))
                        parts.append(hp)
            step = w + r.uniform(0.0, 2.5) + (r.uniform(4, 14) if gap else 0)
            # garden and terrace walls along the row where there is no house (stone, 1.2-2.2 m)
            lane_open = side == 'N' and yrow > 318          # no garden walls on the upper lane's side
            if (gap or lane) and not lane_open and (cull is None or cull(x, yrow)) and not (side == 'S' and abs(x) < 60 and yrow > -60):
                wp = Part('wall', (x + step / 2, yrow - 4.5, 0))
                gx0, gx1 = x, x + step
                n = max(1, int(step / 3.0))
                for k in range(n):
                    xa, xb = gx0 + (gx1 - gx0) * k / n, gx0 + (gx1 - gx0) * (k + 1) / n
                    ya = yrow - 4.5
                    ga, gb = ground_h(xa, ya), ground_h(xb, ya)
                    hh = r.uniform(1.2, 2.2)
                    v, f, sd = box((xa + xb) / 2, ya, min(ga, gb) - 1.0, xb - xa + 0.05, 0.5, max(ga, gb) - min(ga, gb) + 1.0 + hh)
                    wp.add(v, f, STONE[k % 3])
                wpd = wp.done()
                wpd['anchor'] = np.array([x + step / 2, yrow - 4.5, ground_h(x + step / 2, yrow - 4.5)])
                parts.append(wpd)
            x += step
    return parts


# ---------------------------------------------------------------------------------------------
# trees and planting
# ---------------------------------------------------------------------------------------------

def olive_tree(rng, x, y, scale=1.0, trunk=False):
    p = Part('olive', (x, y, 0))
    g = ground_h(x, y)
    h = rng.uniform(3.5, 6.0) * scale
    r = rng.uniform(2.0, 3.2) * scale
    v, f = blob(x, y, g + h * 0.58, r, r * rng.uniform(0.8, 1.1), h * 0.42, rng, sub=1, rough=0.35)
    c = np.array(OLIVE[rng.randint(len(OLIVE))]) * (1 + 0.2 * (rng.random_sample() - 0.5))
    p.add(v, f, c)
    if trunk:
        v, f = column(x, y, g - 0.3, g + h * 0.35, 0.22 * scale, 5)
        p.add(v, f, (0.18, 0.16, 0.13))
    p.anchor = np.array([x, y, g + h])
    return p.done()


def plane_tree(rng, x, y, height=22.0, colours=PLANE_AUT, leafless=0.0):
    p = Part('plane', (x, y, 0))
    g = ground_h(x, y)
    v, f = column(x, y, g - 0.5, g + height * 0.45, 0.6, 6)
    p.add(v, f, (0.30, 0.28, 0.24))
    if leafless > 0:
        for k in range(7):                                     # bare limbs (the late November plane)
            a = rng.uniform(0, 2 * math.pi)
            v, f = column(x, y, g + height * 0.4, g + height * rng.uniform(0.75, 0.95), 0.12, 4)
            v[4:, 0] += height * 0.25 * math.cos(a)
            v[4:, 1] += height * 0.25 * math.sin(a)
            p.add(v, f, (0.26, 0.24, 0.21))
    for k in range(int(round(9 * (1 - 0.75 * leafless)))):
        a = rng.uniform(0, 2 * math.pi)
        rr = rng.uniform(0, height * 0.22)
        cz = g + height * rng.uniform(0.55, 0.85)
        R = height * rng.uniform(0.16, 0.26)
        v, f = blob(x + rr * math.cos(a), y + rr * math.sin(a), cz, R, R, R * 0.8, rng, sub=1, rough=0.3)
        c = np.array(colours[rng.randint(len(colours))]) * (1 + 0.25 * (rng.random_sample() - 0.5))
        p.add(v, f, c)
    p.anchor = np.array([x, y, g + height])
    return p.done()


def cypress(rng, x, y, height=None):
    p = Part('cypress', (x, y, 0))
    g = ground_h(x, y)
    h = height or rng.uniform(10.0, 18.0)
    v, f = spindle(x, y, g - 0.2, h, h * rng.uniform(0.065, 0.085), rng,
                   lean=(rng.uniform(-0.02, 0.02), rng.uniform(-0.02, 0.02)))
    p.add(v, f, np.array(CYPRESS) * (1 + 0.3 * (rng.random_sample() - 0.5)))
    p.anchor = np.array([x, y, g + h])
    return p.done()


def poplar(rng, x, y, bare=False):
    p = Part('poplar', (x, y, 0))
    g = ground_h(x, y)
    h = rng.uniform(16, 24)
    v, f = spindle(x, y, g + 1.0, h, h * 0.06, rng, sides=6, rings=7)
    p.add(v, f, POPLAR_BARE if bare else POPLAR_AUT[rng.randint(2)])
    p.anchor = np.array([x, y, g + h])
    return p.done()


def eucalyptus(rng, x, y):
    p = Part('eucalyptus', (x, y, 0))
    g = ground_h(x, y)
    h = rng.uniform(18, 26)
    v, f = column(x, y, g, g + h * 0.5, 0.4, 5)
    p.add(v, f, (0.40, 0.38, 0.34))
    for k in range(4):
        cz = g + h * rng.uniform(0.55, 0.9)
        R = h * rng.uniform(0.12, 0.2)
        v, f = blob(x + rng.uniform(-3, 3), y + rng.uniform(-3, 3), cz, R, R, R * 1.2, rng, sub=1, rough=0.5)
        p.add(v, f, EUCALYPT)
    p.anchor = np.array([x, y, g + h])
    return p.done()


def olive_grove(cam_xy, rmin, rmax, az0, az1, harvest=False, cull_town=True, density=1.0):
    """Olive trees on the flank and the terraces: grafted wild olives, irregular (+-30 %), denser in
    patches, with clearings and field huts.  Harvest: nets (coloured tarps) under ~6 % of the trees
    in the groves where families are working, and ladders."""
    rng = rng_for('grove', rmin, rmax)
    parts = []
    spacing = 9.5 / math.sqrt(density)
    xs = np.arange(-1300.0, 3600.0, spacing)
    ys = np.arange(-2500.0, 6000.0, spacing)
    X, Y = np.meshgrid(xs, ys)
    X = X + rng.uniform(-0.45, 0.45, X.shape) * spacing
    Y = Y + rng.uniform(-0.45, 0.45, Y.shape) * spacing
    dx, dy = X - cam_xy[0], Y - cam_xy[1]
    r = np.hypot(dx, dy)
    az = np.degrees(np.arctan2(dx, dy))
    daz = (az - az0 + 180) % 360 - 180
    span = (az1 - az0) % 360
    ok = (r > rmin) & (r < rmax) & (daz >= -2) & (daz <= span + 2)
    X, Y = X[ok], Y[ok]
    if len(X) == 0:
        return parts
    H = land.relief(X, Y)
    cov = land.cover(X, Y, H, np.zeros_like(H))
    # groves as SHAPES (critique 2026-11-28): patches of 20-80 trees with clean edges, separated by
    # bare terrace bands running along the contour, not one even speckle over the flank
    patch = land.vnoise(X / 85.0, Y / 60.0, 51) + 0.25 * land.vnoise(X / 30.0, Y / 30.0, 54)
    fields = land.vnoise(X / 380.0, Y / 260.0, 52)          # clearings: fields, fallow terraces, huts' yards
    bands = np.sin(H / 23.0 + 2.0 * land.vnoise(X / 300.0, Y / 300.0, 55))   # bare bands along the contour
    keep = (cov['olive'] > 0.5) & (patch > 0.62) & (fields > 0.30) & (cov['town'] < 0.35) & (bands > -0.55)
    # grafted wild olives: some gaps inside the groves too
    keep &= land._hash2(np.floor(X), np.floor(Y), 53) > 0.18
    keep &= ~((np.abs(X - 260) < 70) & (np.abs(Y - 560) < 70))           # the cemetery knoll
    X, Y = X[keep], Y[keep]
    for i in range(len(X)):
        tr = rng_for('olive', int(X[i]), int(Y[i]))
        dist = math.hypot(X[i] - cam_xy[0], Y[i] - cam_xy[1])
        parts.append(olive_tree(tr, X[i], Y[i], scale=tr.uniform(0.6, 1.25), trunk=dist < 250))
        if harvest and land.vnoise(np.array([X[i] / 60.0]), np.array([Y[i] / 60.0]), 77)[0] > 0.80 \
                and tr.random_sample() < 0.55:
            parts.append(net(tr, X[i], Y[i]))
    return parts


def net(rng, x, y):
    """A harvest net (tarp) spread under an olive: 8 x 6 m, laid on the ground, colour faded."""
    p = Part('net', (x, y, 0))
    c = np.array(NETS[rng.randint(len(NETS))])
    a = rng.uniform(0, math.pi)
    pts = []
    for (u, v) in ((-4, -3), (4, -3), (4, 3), (-4, 3)):
        px = x + u * math.cos(a) - v * math.sin(a)
        py = y + u * math.sin(a) + v * math.cos(a)
        pts.append((px, py, ground_h(px, py) + 0.15))
    v, f = quad(*pts)
    p.add(v, f, c)
    # the family at work: two to four people (1.5-1.8 m), one on a ladder in the crown, sacks
    g = ground_h(x, y)
    for k in range(rng.randint(2, 5)):
        a = rng.uniform(0, 2 * math.pi)
        r = rng.uniform(2.0, 4.0)
        px, py = x + r * math.cos(a), y + r * math.sin(a)
        hh = rng.uniform(1.5, 1.8)
        gg = ground_h(px, py)
        coat = [(0.10, 0.09, 0.08), (0.20, 0.10, 0.08), (0.08, 0.09, 0.12), (0.26, 0.24, 0.20)][rng.randint(4)]
        v, f, s = box(px, py, gg, 0.5, 0.35, hh * 0.82, a)
        p.add(v, f, coat)
        v, f, s = box(px, py, gg + hh * 0.82, 0.26, 0.26, hh * 0.18, a)
        p.add(v, f, (0.25, 0.20, 0.17) if rng.random_sample() < 0.5 else (0.45, 0.42, 0.38))   # headscarf
    if rng.random_sample() < 0.5:                    # ladder leaning into the crown
        v, f, s = box(x + 1.2, y, g, 0.45, 0.08, 3.6, 0.3)
        p.add(v, f, (0.30, 0.24, 0.16))
    for k in range(rng.randint(1, 4)):               # sacks
        v, f, s = box(x + rng.uniform(-5, 5), y + rng.uniform(-4, 4), g, 0.5, 0.4, 0.8)
        p.add(v, f, (0.42, 0.38, 0.30))
    p.anchor = np.array([x, y, pts[0][2]])
    return p.done()


def tractor(x, y, yaw=0.3):
    p = Part('tractor', (x, y, 0))
    g = ground_h(x, y)
    v, f, s = box(x, y, g + 0.5, 2.6, 1.5, 1.4, yaw)
    p.add(v, f, (0.30, 0.08, 0.05))
    v, f, s = box(x + 0.4 * math.cos(yaw), y + 0.4 * math.sin(yaw), g + 1.9, 1.0, 1.2, 0.9, yaw)
    p.add(v, f, (0.12, 0.12, 0.12))
    v, f, s = box(x - 3.6 * math.cos(yaw), y - 3.6 * math.sin(yaw), g + 0.6, 3.4, 1.9, 1.0, yaw)
    p.add(v, f, (0.36, 0.33, 0.28))
    p.anchor = np.array([x, y, g + 2])
    return p.done()


# ---------------------------------------------------------------------------------------------
# landmarks
# ---------------------------------------------------------------------------------------------

MOSQUE = (-55.0, 312.0)          # moved from VISTAS_DRAFT (-160,170): see README (north frames)
KNOLL = (260.0, 560.0)
PRESS = (-1350.0, 150.0)
GATE = (-1150.0, 120.0)


def tower():
    """The clock tower at W (0,0) on the square (160 m): ashlar shaft 3.2 m square to 17 m, a cornice,
    the belfry to 20.5 m with a lead-grey pyramid cap; the dial (1.8 m) faces the square at 13 m."""
    p = Part('tower', (0, 0, 180))
    g = 160.0
    stone = (0.40, 0.37, 0.33)
    v, f, s = box(0, 0, g - 1.0, 3.6, 3.6, 1.6)
    p.add(v, f, (0.34, 0.31, 0.28))
    v, f, s = box(0, 0, g + 0.6, 3.2, 3.2, 16.4)
    p.add(v, f, stone)
    v, f, s = box(0, 0, g + 17.0, 3.7, 3.7, 0.35)
    p.add(v, f, (0.44, 0.41, 0.37))
    # belfry: four corner piers, open in between
    for (u, w_) in ((-1.35, -1.35), (1.35, -1.35), (1.35, 1.35), (-1.35, 1.35)):
        v, f, s = box(u, w_, g + 17.35, 0.5, 0.5, 2.6)
        p.add(v, f, stone)
    v, f, s = box(0, 0, g + 19.95, 3.6, 3.6, 0.3)
    p.add(v, f, (0.44, 0.41, 0.37))
    cap = np.array([(-1.8, -1.8, g + 20.25), (1.8, -1.8, g + 20.25), (1.8, 1.8, g + 20.25), (-1.8, 1.8, g + 20.25),
                    (0, 0, g + 22.3)])
    p.add(cap, [[0, 1, 4], [1, 2, 4], [2, 3, 4], [3, 0, 4]], (0.20, 0.21, 0.22))
    # finial
    v, f = column(0, 0, g + 22.3, g + 23.4, 0.05, 4)
    p.add(v, f, (0.15, 0.15, 0.15))
    # dial on the south face (bone enamel, dark hands at 5:17 drawn as a darker centre)
    n = 20
    ang = np.linspace(0, 2 * math.pi, n, endpoint=False)
    pts = [(0, -1.62, g + 13.0)] + [(0.9 * math.cos(a), -1.62, g + 13.0 + 0.9 * math.sin(a)) for a in ang]
    f = [[0, 1 + i, 1 + (i + 1) % n] for i in range(n)]
    p.add(np.array(pts), f, (0.58, 0.56, 0.50))
    # its iron bezel and the dead hands at 5:17
    pts = [(1.0 * math.cos(a), -1.615, g + 13.0 + 1.0 * math.sin(a)) for a in ang]
    pts += [(0.9 * math.cos(a), -1.615, g + 13.0 + 0.9 * math.sin(a)) for a in ang]
    f = []
    for i in range(n):
        j = (i + 1) % n
        f += [[i, n + i, n + j], [i, n + j, j]]
    p.add(np.array(pts), f, (0.10, 0.10, 0.10))
    for ang_c, ln, wd in ((math.radians(90 - 158.5), 0.48, 0.07), (math.radians(90 - 102.0), 0.78, 0.045)):
        ca, sa = math.cos(ang_c), math.sin(ang_c)
        q = [(-wd * sa, 0, wd * ca), (ln * ca - wd * sa, 0, ln * sa + wd * ca), (ln * ca + wd * sa, 0, ln * sa - wd * ca), (wd * sa, 0, -wd * ca)]
        q = [(a, -1.66, g + 13.0 + c) for (a, b, c) in q]
        p.add(np.array(q), [[0, 1, 2], [0, 2, 3]], (0.05, 0.05, 0.05))
    # ashlar courses (a darker joint every 0.48 m) on the two faces the square sees, a door, two slits
    for face in ('S', 'E'):
        for k in range(int(16.0 / 0.48)):
            z = g + 0.6 + k * 0.48
            if face == 'S':
                q = [(-1.6, -1.605, z), (1.6, -1.605, z), (1.6, -1.605, z + 0.05), (-1.6, -1.605, z + 0.05)]
            else:
                q = [(1.605, -1.6, z), (1.605, 1.6, z), (1.605, 1.6, z + 0.05), (1.605, -1.6, z + 0.05)]
            p.add(np.array(q), [[0, 1, 2], [0, 2, 3]], (0.27, 0.25, 0.23))
    q = [(-0.5, -1.63, g), (0.5, -1.63, g), (0.5, -1.63, g + 2.3), (-0.5, -1.63, g + 2.3)]
    p.add(np.array(q), [[0, 1, 2], [0, 2, 3]], (0.07, 0.06, 0.05))
    for z in (g + 6.5, g + 9.5):
        q = [(-0.12, -1.63, z), (0.12, -1.63, z), (0.12, -1.63, z + 1.0), (-0.12, -1.63, z + 1.0)]
        p.add(np.array(q), [[0, 1, 2], [0, 2, 3]], (0.05, 0.05, 0.05))
    out = p.done()
    out['anchor'] = np.array([0.0, 0.0, 170.0])
    return out


def mosque():
    """The mosque on the north bank: a square hall under a hipped tile roof, a portico, one minaret
    (24 m) with its balcony (şerefe) ring; the yard terrace in front (south) is open: the gap."""
    x, y = MOSQUE
    g = ground_h(x, y)
    rng = rng_for('mosque')
    p = Part('mosque', (x, y, g + 10))
    v, f, s = box(x, y + 6, g - 2.0, 14, 14, 9.5)
    p.add(v, f, (0.60, 0.58, 0.53))
    v, f = hip_roof(x, y + 6, g + 7.5, 14, 14, 3.6, 0.0, over=0.6)
    p.add(v, f, (0.27, 0.15, 0.11))
    # portico (son cemaat yeri)
    v, f, s = box(x, y - 2.5, g - 1.0, 14, 3.5, 5.0)
    p.add(v, f, (0.52, 0.50, 0.46))
    v, f = hip_roof(x, y - 2.5, g + 4.0, 14, 3.5, 1.0, 0.0, over=0.3)
    p.add(v, f, (0.27, 0.15, 0.11))
    # windows (dark) on the south wall above the portico
    for i in range(4):
        u = x - 5.25 + i * 3.5
        v, f = quad((u - 0.5, y - 1.05, g + 5.6), (u + 0.5, y - 1.05, g + 5.6), (u + 0.5, y - 1.05, g + 7.0),
                    (u - 0.5, y - 1.05, g + 7.0))
        p.add(v, f, WIN_DARK)
    # minaret at the west-south corner
    mx, my = x - 8.2, y + 0.5
    v, f, s = box(mx, my, g - 1.0, 3.0, 3.0, 4.5)
    p.add(v, f, (0.55, 0.53, 0.49))
    v, f = column(mx, my, g + 3.5, g + 19.0, 1.15, 12)
    p.add(v, f, (0.66, 0.64, 0.60))
    v, f = column(mx, my, g + 18.6, g + 19.0, 1.75, 12)            # balcony slab
    p.add(v, f, (0.60, 0.58, 0.54))
    v, f = column(mx, my, g + 19.0, g + 19.9, 1.75, 12)            # balcony parapet
    p.add(v, f, (0.58, 0.56, 0.52))
    v, f = column(mx, my, g + 19.9, g + 22.0, 0.95, 12)
    p.add(v, f, (0.66, 0.64, 0.60))
    cone = [(mx + 1.0 * math.cos(a), my + 1.0 * math.sin(a), g + 22.0) for a in np.linspace(0, 2 * math.pi, 12, endpoint=False)]
    cone.append((mx, my, g + 26.0))
    p.add(np.array(cone), [[i, (i + 1) % 12, 12] for i in range(12)], (0.24, 0.25, 0.27))
    v, f = column(mx, my, g + 26.0, g + 27.0, 0.04, 4)
    p.add(v, f, (0.3, 0.28, 0.2))
    out = p.done()
    out['anchor'] = np.array([x, y, g + 10.0])
    # the balcony ring of bulbs (lit through Ramadan): positions for the compositor
    out['ring'] = [(mx + 1.8 * math.cos(a), my + 1.8 * math.sin(a), g + 19.6) for a in np.linspace(0, 2 * math.pi, 16, endpoint=False)]
    # yard: low parapet wall at the yard's south and west edge, two cypresses, a plane
    yard = Part('yardwall', (x, y - 18, g))
    for (a, b) in (((x - 18, y - 20), (x + 14, y - 20)), ((x - 18, y - 20), (x - 18, y + 6))):
        L = math.hypot(b[0] - a[0], b[1] - a[1])
        n = int(L / 3)
        for i in range(n):
            t0, t1 = i / n, (i + 1) / n
            p0 = (a[0] + (b[0] - a[0]) * t0, a[1] + (b[1] - a[1]) * t0)
            p1 = (a[0] + (b[0] - a[0]) * t1, a[1] + (b[1] - a[1]) * t1)
            g0, g1 = ground_h(*p0), ground_h(*p1)
            gg = min(g0, g1)
            v, f = quad((p0[0], p0[1], gg - 2), (p1[0], p1[1], gg - 2), (p1[0], p1[1], gg + 1.0),
                        (p0[0], p0[1], gg + 1.0))
            yard.add(v, f, (0.45, 0.43, 0.40))
            v, f = quad((p0[0], p0[1], gg + 1.0), (p1[0], p1[1], gg + 1.0), (p1[0] + 0.5, p1[1] + 0.5, gg + 1.0),
                        (p0[0] + 0.5, p0[1] + 0.5, gg + 1.0))
            yard.add(v, f, (0.55, 0.53, 0.50))
    extra = [yard.done(), cypress(rng_for('mcyp1'), x - 14, y - 14, 14.5), cypress(rng_for('mcyp2'), x - 11.5, y - 16, 12.0),
             plane_tree(rng_for('mplane'), x + 9, y - 13, 21.0)]
    return [out] + extra


def cemetery():
    """The cemetery knoll (Servili Tepe): 25 cypresses 10-18 m in two loose groups, white graves,
    a low wall; the fresh grave (dark turned earth, a temporary wooden marker) - the far secret of B."""
    x0, y0 = KNOLL
    rng = rng_for('cemetery')
    parts = []
    for i in range(25):
        if i < 16:
            a, r = rng.uniform(0, 2 * math.pi), rng.uniform(0, 34)
            cx, cy = x0 - 10 + r * math.cos(a), y0 + 5 + r * math.sin(a) * 0.7
        else:
            a, r = rng.uniform(0, 2 * math.pi), rng.uniform(0, 20)
            cx, cy = x0 + 40 + r * math.cos(a), y0 - 12 + r * math.sin(a)
        parts.append(cypress(rng_for('kcyp', i), cx, cy, rng.uniform(10, 18)))
    g = Part('graves', (x0, y0, ground_h(x0, y0)))
    for i in range(70):
        cx, cy = x0 + rng.uniform(-45, 45), y0 + rng.uniform(-35, 30)
        if math.hypot(cx - x0, cy - y0) > 48:
            continue
        gh = ground_h(cx, cy)
        v, f, s = box(cx, cy, gh - 0.2, 0.9, 2.0, 0.55, math.radians(rng.uniform(-5, 5)))
        g.add(v, f, np.array(GRAVE) * rng.uniform(0.8, 1.05))
        v, f, s = box(cx, cy + 0.95, gh, 0.45, 0.12, 1.1)
        g.add(v, f, np.array(GRAVE) * rng.uniform(0.85, 1.05))
    # the fresh grave: on the camera side of the knoll, near the cypress group's edge
    fx, fy = x0 - 18, y0 - 30
    gh = ground_h(fx, fy)
    v, f, s = box(fx, fy, gh - 0.2, 1.2, 2.2, 0.65)
    g.add(v, f, (0.10, 0.07, 0.05))
    # the temporary marker of a Muslim grave: a plain raw-wood plank at the head (the name is painted on
    # it) and a lower one at the foot - never a crossbar (the first version read as a cross)
    v, f, s = box(fx, fy + 1.15, gh, 0.26, 0.05, 1.0)
    g.add(v, f, (0.46, 0.38, 0.27))
    v, f, s = box(fx, fy - 1.15, gh, 0.22, 0.05, 0.55)
    g.add(v, f, (0.46, 0.38, 0.27))
    parts.append(g.done())
    return parts


def press_and_gate():
    """The olive press (fabrika) on the stream at the hill's foot: a long shed, a brick chimney (18 m);
    the lower gate's otogar shed and the petrol pump canopy."""
    x, y = PRESS
    g = ground_h(x, y)
    p = Part('press', (x, y, g + 6))
    v, f, s = box(x, y, g - 0.5, 36, 14, 7.0)
    p.add(v, f, (0.42, 0.40, 0.36))
    v, f = hip_roof(x, y, g + 6.5, 36, 14, 2.0, 0.0, over=0.3)
    p.add(v, f, (0.30, 0.30, 0.31))
    v, f = column(x + 20, y + 4, g - 0.5, g + 18.0, 0.9, 8)
    p.add(v, f, (0.30, 0.17, 0.12))
    out = p.done()
    out['chimneys'] = [(x + 20, y + 4, g + 18.2)]
    out['anchor'] = np.array([x, y, g + 6.0])
    gx, gy = GATE
    gg = ground_h(gx, gy)
    q = Part('gate', (gx, gy, gg + 3))
    v, f, s = box(gx, gy, gg - 0.3, 24, 10, 5.0)
    q.add(v, f, (0.40, 0.39, 0.37))
    v, f, s = box(gx + 22, gy - 6, gg + 4.2, 10, 6, 0.4)
    q.add(v, f, (0.55, 0.55, 0.55))
    return [out, q.done()]


def plain_planting(cam_xy, rmax, az0, az1, bare=0.35, planes_bare=0.0):
    """The plain: the road north at x ~ -1350 with poplar and eucalyptus rows, poplar lines along the
    stream and field edges, a few farm sheds."""
    parts = []
    rng = rng_for('plain')
    for yy in np.arange(-2500.0, 8800.0, 14.0):
        for side in (-9.0, 9.0):
            if rng.random_sample() < 0.18:
                continue
            x = -1350.0 + side + rng.uniform(-1.5, 1.5) + 30.0 * math.sin(yy / 900.0)
            if not _in_view(cam_xy, x, yy, rmax, az0, az1):
                continue
            if yy > 2000 and (int(yy / 600) % 3 == 1):
                parts.append(eucalyptus(rng_for('eu', int(yy), side), x, yy))
            else:
                parts.append(poplar(rng_for('po', int(yy), side), x, yy, bare=rng.random_sample() < bare))
    # poplar lines along field edges (east-west), irregular, some bare
    for k in range(26):
        y0 = rng.uniform(-1500, 7500)
        x0 = rng.uniform(-2900, -1500)
        L = rng.uniform(150, 450)
        bare_row = rng.random_sample() < bare
        for xx in np.arange(x0, x0 + L, 7.0):
            if xx > land.coast_x(np.array([y0]))[0] + 80 and _in_view(cam_xy, xx, y0, rmax, az0, az1):
                parts.append(poplar(rng_for('pl', k, int(xx)), xx, y0 + rng.uniform(-1, 1), bare=bare_row))
    # stream plane trees (the ravine and its continuation on the plain)
    xx = -1250.0
    while xx < 60.0:
        yy = 90.0 + 6 * math.sin(xx / 70.0) + rng.uniform(-9, 9)
        if _in_view(cam_xy, xx, yy, rmax, az0, az1):
            parts.append(plane_tree(rng_for('rp', int(xx)), xx, yy, rng.uniform(13, 26),
                                    colours=[(0.13, 0.10, 0.05), (0.11, 0.09, 0.05), (0.15, 0.11, 0.05)],
                                    leafless=planes_bare))
        xx += rng.uniform(9.0, 38.0)
    # farm sheds
    for k in range(40):
        x, y = rng.uniform(-2900, -1450), rng.uniform(-2000, 8000)
        if x < land.coast_x(np.array([y]))[0] + 100 or not _in_view(cam_xy, x, y, rmax, az0, az1):
            continue
        g = ground_h(x, y)
        p = Part('farm', (x, y, g + 3))
        w, d = rng.uniform(8, 16), rng.uniform(6, 10)
        v, f, s = box(x, y, g - 0.3, w, d, 3.5, rng.uniform(0, 3))
        p.add(v, f, WASH[rng.randint(len(WASH))])
        v, f = hip_roof(x, y, g + 3.2, w, d, 1.5, 0.0)
        p.add(v, f, TILE[rng.randint(len(TILE))])
        parts.append(p.done())
    return parts


def _in_view(cam_xy, x, y, rmax, az0, az1):
    dx, dy = x - cam_xy[0], y - cam_xy[1]
    if math.hypot(dx, dy) > rmax:
        return False
    az = math.degrees(math.atan2(dx, dy))
    daz = (az - az0 + 180) % 360 - 180
    return -3 <= daz <= ((az1 - az0) % 360) + 3


def huts(cam_xy, rmin, rmax, az0, az1):
    """Field huts on the olive flank (one room, tile or tin roof)."""
    rng = rng_for('huts')
    parts = []
    for k in range(160):
        x, y = rng.uniform(300, 3000), rng.uniform(-1500, 4500)
        r = math.hypot(x - cam_xy[0], y - cam_xy[1])
        if r < rmin or not _in_view(cam_xy, x, y, rmax, az0, az1):
            continue
        g = ground_h(x, y)
        if g > 480:
            continue
        p = Part('hut', (x, y, g + 2))
        w, d = rng.uniform(4, 6), rng.uniform(3.5, 5)
        v, f, s = box(x, y, g - 0.5, w, d, 3.0)
        p.add(v, f, STONE[rng.randint(3)] if rng.random_sample() < 0.6 else WASH[rng.randint(len(WASH))])
        v, f = hip_roof(x, y, g + 2.5, w, d, 0.9)
        p.add(v, f, TILE[rng.randint(len(TILE))] if rng.random_sample() < 0.7 else (0.30, 0.30, 0.31))
        parts.append(p.done())
    return parts
