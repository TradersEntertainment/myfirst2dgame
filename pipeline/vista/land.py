"""The land of Saatli as functions of the world frame W (metres; x east, y north, h above sea level;
origin at the clock tower's foot, 38.5 N 26.9 E).  Pure numpy, used by the Blender builder and by the
compositor (sea, fog, ray tests).

Follows VISTAS_DRAFT §2.2's proxy relief, with the changes the look-dev needed (each written in the
README): a bay north-west of the plain closed by the cape (so the north frames have their sea gap), the
cape as a real headland of 300 m hills, the island as a designed ridge with shoulders instead of one
smooth hump, gullies on the flank, and terraces on the olive belt.  Everything is deterministic.
"""
import math

import numpy as np

R_EARTH = 6371000.0
K_REFR = 0.13                       # standard refraction coefficient
R_EFF = R_EARTH / (1.0 - K_REFR)    # effective radius for apparent drop


def _clamp(x, a, b):
    return np.minimum(np.maximum(x, a), b)


def smoothstep(e0, e1, x):
    t = _clamp((x - e0) / (e1 - e0), 0.0, 1.0)
    return t * t * (3 - 2 * t)


# ---------------------------------------------------------------------------------------------
# deterministic value noise (no random state; same numbers everywhere)
# ---------------------------------------------------------------------------------------------

def _hash2(ix, iy, seed=0):
    h = (ix.astype(np.int64) * 374761393 + iy.astype(np.int64) * 668265263 + seed * 2246822519) & 0xFFFFFFFF
    h = ((h ^ (h >> 13)) * 1274126177) & 0xFFFFFFFF
    h = h ^ (h >> 16)
    return (h & 0xFFFFFF).astype(np.float64) / float(0xFFFFFF)


def vnoise(x, y, seed=0):
    """Smooth value noise in [0, 1] with unit cell."""
    x = np.asarray(x, dtype=np.float64)
    y = np.asarray(y, dtype=np.float64)
    ix, iy = np.floor(x), np.floor(y)
    fx, fy = x - ix, y - iy
    ux, uy = fx * fx * (3 - 2 * fx), fy * fy * (3 - 2 * fy)
    a = _hash2(ix, iy, seed)
    b = _hash2(ix + 1, iy, seed)
    c = _hash2(ix, iy + 1, seed)
    d = _hash2(ix + 1, iy + 1, seed)
    return (a * (1 - ux) + b * ux) * (1 - uy) + (c * (1 - ux) + d * ux) * uy


def fbm(x, y, octaves=4, seed=0, gain=0.5, lac=2.03):
    s, a, n = 0.0, 1.0, 0.0
    for o in range(octaves):
        s = s + a * (vnoise(x, y, seed + 17 * o) - 0.5)
        n += a
        x, y = x * lac + 3.7, y * lac - 1.3
        a *= gain
    return s / n          # about -0.5 .. 0.5


# ---------------------------------------------------------------------------------------------
# the coast
# ---------------------------------------------------------------------------------------------

def coast_x(y):
    """x of the shoreline at northing y (land is east of it).  Straight-ish coast 3 km west of the
    town; north of 3.5 km a shallow bay bends it east to -2.3 km, closed at 9-11 km by the cape,
    which runs out to the west; past the cape the coast swings far west."""
    y = np.asarray(y, dtype=np.float64)
    base = -3000.0 + 90.0 * np.sin(y / 700.0) + 60.0 * np.sin(y / 260.0 + 1.0)
    bay = 750.0 * smoothstep(3500.0, 6200.0, y) * (1.0 - smoothstep(8200.0, 9400.0, y))
    cape = -4600.0 * smoothstep(8600.0, 9800.0, y) * (1.0 - smoothstep(11200.0, 12600.0, y))
    north = -3500.0 * smoothstep(11800.0, 14000.0, y)
    return base + bay + cape + north


# ---------------------------------------------------------------------------------------------
# the relief
# ---------------------------------------------------------------------------------------------

def island_h(x, y):
    """The island: a long ridge 18-26 km WSW-W, south cape (-19000,-10500) to (-23000, 8400).
    Summit 1050 m at 40 % of the axis, a second shoulder at 70 %, a low saddle between, steep south
    end (the sun's 40th-day mark), long northern fall to 400 m and then to the sea."""
    ax0 = np.array([-19000.0, -10500.0])
    ax1 = np.array([-23000.0, 8400.0])
    d = ax1 - ax0
    L = np.hypot(*d)
    t = ((x - ax0[0]) * d[0] + (y - ax0[1]) * d[1]) / (L * L)
    off = ((x - ax0[0]) * d[1] - (y - ax0[1]) * d[0]) / L          # signed distance across
    u = _clamp(t, -0.2, 1.2)
    prof = (1050.0 * np.exp(-np.abs((u - 0.40) / 0.10) ** 1.4)
            + 760.0 * np.exp(-((u - 0.70) / 0.09) ** 2)
            + 560.0 * np.exp(-np.abs((u - 0.20) / 0.06) ** 1.3)
            + 420.0 * np.exp(-((u - 0.55) / 0.05) ** 2)
            + 380.0 * np.exp(-((u - 0.92) / 0.10) ** 2))
    prof = prof - 160.0 * np.exp(-((u - 0.30) / 0.03) ** 2)            # a saddle the sun drops through
    prof = prof * smoothstep(-0.02, 0.06, u) * (1.0 - smoothstep(1.02, 1.12, u))
    hw = 2500.0 * (0.85 + 0.3 * np.exp(-((u - 0.45) / 0.25) ** 2))
    across = np.exp(-(off / hw) ** 2 * 1.6)
    # gentle erosion ribs across the axis only (not fractal mountains)
    ribs = 1.0 + 0.05 * np.sin(t * L / 900.0 + 1.3) * np.cos(off / 700.0)
    return np.maximum(prof * across * ribs - 20.0, -1.0)


def cape_h(x, y):
    """Cape hills closing the NW: a chain of 200-300 m hills on the headland."""
    # designed, not noise: a main summit with a steep sea-cliff end (west), a saddle, a lower eastern
    # hill with a notch, a long low spur running toward the bay; then a faint erosion texture
    h = (300.0 * np.exp(-(((x + 5200.0) / 1500.0) ** 2 + ((y - 9900.0) / 1000.0) ** 2) ** 0.8)
         + 150.0 * np.exp(-(((x + 6300.0) / 700.0) ** 2 + ((y - 10100.0) / 700.0) ** 2))
         + 225.0 * np.exp(-(((x + 3200.0) / 800.0) ** 2 + ((y - 9500.0) / 800.0) ** 2) ** 0.9)
         + 120.0 * np.exp(-(((x + 2500.0) / 1400.0) ** 2 + ((y - 8800.0) / 500.0) ** 2))
         + 180.0 * np.exp(-(((x + 7600.0) / 1100.0) ** 2 + ((y - 10600.0) / 900.0) ** 2)))
    notch = 1.0 - 0.25 * np.exp(-(((x + 4100.0) / 300.0) ** 2))
    cliff = smoothstep(-8600.0, -7300.0, x)
    h = h * notch * (0.35 + 0.65 * cliff)
    h = h * (1.0 + 0.06 * np.sin(x / 260.0 + np.sin(y / 400.0)))
    return h


def relief(x, y, detail=True):
    """Ground height h (m) at W (x, y).  Sea is <= 0 (see is_sea)."""
    x = np.asarray(x, dtype=np.float64)
    y = np.asarray(y, dtype=np.float64)
    s = _clamp((x + 1300.0) / 5100.0, 0.0, 1.0)
    flank = 25.0 + 835.0 * s ** 1.35
    plain = 3.0 + 22.0 * _clamp((x + 3000.0) / 1700.0, 0.0, 1.0)
    # blend plain/flank over 200 m at the hill's foot
    b = smoothstep(-1450.0, -1150.0, x)
    land = plain * (1 - b) + flank * b
    rib = 25.0 * np.cos(2 * np.pi * (y - 300.0) / 900.0) * b * (1 - smoothstep(2500.0, 3500.0, x))
    rib = rib * smoothstep(40.0, 130.0, y) + 6.0 * (1 - smoothstep(40.0, 130.0, y)) * b * (1 - smoothstep(2500.0, 3500.0, x))
    ravine = -35.0 * np.exp(-((y - 90.0) / 70.0) ** 2) * b
    knoll = 75.0 * np.exp(-((x - 260.0) ** 2 + (y - 560.0) ** 2) / 110.0 ** 2)
    ridge = (60.0 * np.sin(y / 1300.0) + 140.0 * np.exp(-((y - 2600.0) / 700.0) ** 2)
             + 70.0 * np.exp(-((y + 1500.0) / 900.0) ** 2) + 50.0 * np.exp(-((y - 5200.0) / 800.0) ** 2)) \
        * np.exp(-((x - 3800.0) / 500.0) ** 2)
    # the side valley (Cami Deresi): a tributary of the ravine opening NNW past the mosque; from the
    # square it is the one notch in the quarter through which the plain and the bay are seen
    vd = side_valley(x, y) * b
    # the square's levelled terrace (160 m) and the mosque yard terrace (see places)
    h = land + rib + ravine + knoll + ridge + vd
    if detail:
        # gullies running down the flank (east-west), stronger higher up
        g = (vnoise(x / 260.0, y / 140.0, 5) - 0.5)
        h = h + 18.0 * g * smoothstep(200.0, 1200.0, x) * b
        h = h + 4.0 * fbm(x / 90.0, y / 90.0, 3, seed=9) * b
        # the ridge's limestone: a few broken steps, not noise mountains
        h = h + 25.0 * (vnoise(x / 600.0, y / 300.0, 3) - 0.5) * smoothstep(2400.0, 3600.0, x)
    # the square's levelled terrace (160 m); its west end is the head of the stepped lane, where
    # the ground falls away north of y -30 (the one place a standing eye sees down to the bay)
    sq = np.exp(-((x / 75.0) ** 2 + ((y + 20.0) / 45.0) ** 2) ** 2) * (1 - smoothstep(10.0, 30.0, y))
    sq = sq * (1 - (1 - smoothstep(-17.0, -9.0, x)) * smoothstep(-40.0, -26.0, y))
    h = h * (1 - sq) + 160.0 * sq
    # the coast and the sea floor
    cx = coast_x(y)
    shore = smoothstep(cx - 60.0, cx + 250.0, x)
    h = h * shore + (-20.0) * (1 - shore)
    # the cape and the island
    h = np.maximum(h, np.where(cape_h(x, y) > 1.0, cape_h(x, y) + 2.0, -50.0))
    h = np.maximum(h, island_h(x, y))
    return h


VALLEY_P0 = (-40.0, 110.0)
VALLEY_AZ = -22.0


def side_valley(x, y):
    dx, dy = math.sin(math.radians(VALLEY_AZ)), math.cos(math.radians(VALLEY_AZ))
    px, py = x - VALLEY_P0[0], y - VALLEY_P0[1]
    t = px * dx + py * dy
    off = px * dy - py * dx                     # + east of the axis
    w = 24.0 + 0.07 * np.maximum(t, 0)
    prof = 1.0 - smoothstep(0.45 * w, 1.1 * w, np.abs(off))
    depth = 36.0 * smoothstep(-20.0, 100.0, t) * (1.0 - smoothstep(1400.0, 2000.0, t))
    return -depth * prof


def is_sea(x, y):
    return relief(x, y, detail=False) <= 0.5


def terraces(x, y, h):
    """Olive terraces (seki) with dry-stone risers on the flank between 150 and 480 m, irregular in
    spacing (+-30 %), broken by gullies.  Returns (new h, riser mask 0..1, tread mask 0..1)."""
    x = np.asarray(x, dtype=np.float64)
    y = np.asarray(y, dtype=np.float64)
    band = smoothstep(120.0, 170.0, h) * (1 - smoothstep(430.0, 520.0, h))
    band = band * smoothstep(-1300.0, -1000.0, x)
    # no terraces where the hill is too steep to hold them (there the slope is maquis and rock): a
    # 3 m riser on a 35 deg slope folds into saw-teeth on the mesh (critique 2026-11-28)
    e = 2.0
    hx = relief(x + e, y) - relief(x - e, y)
    hy = relief(x, y + e) - relief(x, y - e)
    slope = np.hypot(hx, hy) / (2 * e)
    band = band * (1 - smoothstep(0.30, 0.50, slope))
    # and none inside the town (its gardens are walled, its lanes are the steps)
    town = np.exp(-((np.maximum(np.abs(x - 50.0) - 300.0, 0) / 120.0) ** 2
                    + (np.maximum(np.abs(y - 160.0) - 220.0, 0) / 100.0) ** 2))
    band = band * (1 - smoothstep(0.3, 0.7, town))
    step = 2.0 * (0.75 + 0.5 * vnoise(x / 70.0, y / 55.0, 21))     # 1.5-2.5 m risers (Aegean seki)
    q = h / step + 0.6 * (vnoise(x / 140.0, y / 90.0, 23) - 0.5)
    f = q - np.floor(q)
    riser = smoothstep(0.80, 0.97, f)
    ht = (np.floor(q) + riser - 0.6 * (vnoise(x / 140.0, y / 90.0, 23) - 0.5)) * step
    newh = h * (1 - band) + ht * band
    rmask = band * (smoothstep(0.78, 0.86, f) * (1 - smoothstep(0.98, 1.0, f)))
    return newh, rmask, band


def apparent_drop(d):
    """How far below a level plane a point at ground distance d appears (curvature with refraction)."""
    return d * d / (2.0 * R_EFF)


def sea_dip_deg(eye_h):
    return math.degrees(math.sqrt(2.0 * eye_h / R_EFF))


# ---------------------------------------------------------------------------------------------
# land-cover (what grows where); returns weights per class
# ---------------------------------------------------------------------------------------------

def cover(x, y, h, slope):
    """Weights (dict of arrays) for: field, olive, maquis, pine, rock, town, reed, burn."""
    x = np.asarray(x, dtype=np.float64)
    y = np.asarray(y, dtype=np.float64)
    n1 = vnoise(x / 400.0, y / 400.0, 31)
    n2 = vnoise(x / 1500.0, y / 1100.0, 33)
    plain = 1 - smoothstep(30.0, 60.0, h)
    olive = smoothstep(30.0, 70.0, h) * (1 - smoothstep(380.0 + 120 * n1, 520.0 + 100 * n1, h))
    maquis = smoothstep(380.0 + 120 * n1, 520.0 + 100 * n1, h) * (1 - smoothstep(560.0 + 80 * n2, 680.0 + 60 * n2, h))
    pine = smoothstep(560.0 + 80 * n2, 680.0 + 60 * n2, h) * (1 - smoothstep(760.0 + 90 * n1, 880.0 + 60 * n1, h))
    rock = smoothstep(760.0 + 90 * n1, 880.0 + 60 * n1, h) + smoothstep(0.55, 0.9, slope) * 0.6
    burn = pine * smoothstep(0.62, 0.7, vnoise(x / 700.0, y / 500.0, 37))
    town = np.exp(-((np.maximum(np.abs(x - 50.0) - 300.0, 0) / 120.0) ** 2
                    + (np.maximum(np.abs(y - 160.0) - 220.0, 0) / 100.0) ** 2))
    island = (island_h(x, y) > 5) | (cape_h(x, y) > 5)
    reed = plain * np.exp(-((y - 120.0) / 60.0) ** 2) * smoothstep(-3200.0, -2600.0, x)
    w = dict(field=plain, olive=olive, maquis=maquis, pine=pine, rock=np.minimum(rock, 1.0), burn=burn,
             town=town, reed=reed, island=island.astype(np.float64))
    return w
