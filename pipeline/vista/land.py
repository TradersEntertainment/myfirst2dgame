"""The land of Saatli as functions of the world frame W (metres; x east, y north, h above sea level;
origin at the clock tower's foot; the canon's place 38.45 N 27.35 E).  Pure numpy, used by the Blender builder and by the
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
    """The island (round 3, 2026-11-28): moved to the SOUTH-WEST so that every seen sunset of the story
    (5 Oct 18:47 at az 264 down to 14 Nov at az 247) goes into OPEN SEA, as the canon needs (the death minute
    is that day's seen sunset).  From the gurup terrace it spans az ~210-240 at 17-20 km: the evening's
    counterweight on the left of a west frame, and the morning's first lit land (its east face) seen from
    the same terrace.  Summit 1050 m at 40 % of the axis, a second shoulder at 70 %, a saddle; the north
    toe (nearest the sun's side) falls steeply to the sea, never tangent to a sun the story shows."""
    ax0 = np.array([-9000.0, -17000.0])
    ax1 = np.array([-14800.0, -8300.0])
    d = ax1 - ax0
    L = np.hypot(*d)
    t = ((x - ax0[0]) * d[0] + (y - ax0[1]) * d[1]) / (L * L)
    off = ((x - ax0[0]) * d[1] - (y - ax0[1]) * d[0]) / L          # signed distance across
    u = _clamp(t, -0.2, 1.2)
    prof = (1050.0 * np.exp(-np.abs((u - 0.40) / 0.10) ** 1.4)
            + 760.0 * np.exp(-((u - 0.70) / 0.09) ** 2)
            + 560.0 * np.exp(-np.abs((u - 0.20) / 0.06) ** 1.3)
            + 420.0 * np.exp(-((u - 0.55) / 0.05) ** 2)
            + 380.0 * np.exp(-((u - 0.90) / 0.07) ** 2))
    prof = prof - 160.0 * np.exp(-((u - 0.30) / 0.03) ** 2)            # a saddle
    prof = prof * smoothstep(-0.02, 0.06, u) * (1.0 - smoothstep(0.98, 1.04, u))
    hw = 2500.0 * (0.85 + 0.3 * np.exp(-((u - 0.45) / 0.25) ** 2))
    across = np.exp(-(off / hw) ** 2 * 1.6)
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


# ---------------------------------------------------------------------------------------------
# round 3 (2026-11-28): the mountain to the NORTH, the low EAST, the sea WEST (DIRECTOR_NOTES 17.4)
# ---------------------------------------------------------------------------------------------

SUMMIT = (900.0, 7800.0)          # the mountain's summit (W), ~1320 m: az 7 deg, 7.9 km from the tower
EAST_HILLS_H = 251.0              # the low east hills' rise over the valley floor (fitted: see horizon_profile)


def crest_x(y):
    """The saddle's crest line: under the bus stop at the street (x -110) and under the mosque on the
    quarter's high ground (x -80), so the gurup terrace stands on the crest and looks down to the sea."""
    return -110.0 + 30.0 * smoothstep(100.0, 300.0, np.asarray(y, dtype=np.float64))


def west_profile(x, y=0.0):
    """The town's saddle seen in section west-east: the coastal plain (25 m) rises to the crest at
    x ~ -120 (172 m: the bus stop and the road's top), then falls gently east through the square (160,
    levelled) into the east valley (~110 m)."""
    x = np.asarray(x, dtype=np.float64)
    xc = crest_x(y)
    t = _clamp((x + 1300.0) / (xc + 1300.0), 0.0, 1.0)
    west = 25.0 + 147.0 * t ** 1.1                    # falls away at once west of the crest (the gurup terrace sees down)
    east = 172.0 - 62.0 * (1.0 - np.exp(-np.maximum(x - xc, 0.0) / 900.0))
    return np.where(x < xc, west, east)


def north_climb(x, y):
    """The foothills: from the ravine north the ground climbs toward the mountain; it never reaches
    south of the town (y < 60), so no sunrise or sunset ray of the autumn crosses it."""
    y = np.asarray(y, dtype=np.float64)
    lin = 0.04 * np.clip(y - 60.0, 0.0, 3000.0)
    climb = lin + 160.0 * smoothstep(600.0, 4000.0, y)
    lat = smoothstep(-1800.0, -600.0, x) * (1.0 - smoothstep(3500.0, 7000.0, x))
    return climb * lat


def mountain_h(x, y):
    """The mountain (no name on any map of ours; the town says 'dağ'): a massif whose summit takes the
    first light and keeps the last, with spurs and ravines that run SOUTH toward the town, so that their
    east faces are the morning's and their west faces the evening's (the land's clock).  Two shoulders
    (east and west), the west one falling into the bay.  Heights add to the foothill climb."""
    sx, sy = SUMMIT
    dx, dy = x - sx, y - sy
    r = np.hypot(dx, dy)
    mass = 860.0 * np.exp(-(((dx / 3000.0) ** 2 + (dy / 2300.0) ** 2) ** 0.8))
    mass = mass + 300.0 * np.exp(-((((x - 4400.0) / 2000.0) ** 2 + ((y - 7400.0) / 1500.0) ** 2) ** 0.9))
    mass = mass + 300.0 * np.exp(-((((x + 1700.0) / 1300.0) ** 2 + ((y - 6800.0) / 1200.0) ** 2) ** 0.9))
    cap = 170.0 * np.exp(-(r / 650.0) ** 1.6)                     # the rocky summit
    # spurs and ravines: radial ridges every ~32 deg on the town's (south) side, strongest mid-slope
    th = np.arctan2(dx, -dy)                                   # 0 = due south of the summit
    south = np.exp(-(th / 1.6) ** 2)
    # spurs bend as they fall and are unequal (never a starfish): phase drifts with distance, amplitude by noise
    ph = 11.0 * (th + 0.22 * np.sin(r / 1700.0 + 0.8 * th)) + 0.4
    amp = 0.12 + 0.16 * vnoise(th * 3.0 + 7.0, r / 2500.0, 43)
    spur = 1.0 + amp * np.cos(ph) * smoothstep(500.0, 2200.0, r) * (1 - smoothstep(6500.0, 9000.0, r)) * south
    return (mass + cap) * spur


def east_hills(x, y):
    """The LOW east: a line of rolling hills ~9-11 km east whose crest stands ~1.05 deg over the belfry's
    eye (the canon's ridge, fitted to his pencil's 06.58), and the valley floor before it."""
    xr = 9800.0 + 600.0 * np.sin(y / 2700.0 + 0.6)
    across = np.where(x < xr, np.exp(-((x - xr) / 1700.0) ** 2), np.exp(-((x - xr) / 4000.0) ** 2))
    along = smoothstep(-13000.0, -9000.0, y) * (1.0 - smoothstep(4000.0, 7000.0, y))
    roll = 1.0 + 0.035 * np.sin(y / 900.0 + 0.3) + 0.02 * np.sin(y / 340.0)
    return EAST_HILLS_H * across * along * roll


def relief(x, y, detail=True):
    """Ground height h (m) at W (x, y).  Sea is <= 0 (see is_sea).  Round 3: the high land is the
    mountain to the north; the east is low; the west is the plain and the sea."""
    x = np.asarray(x, dtype=np.float64)
    y = np.asarray(y, dtype=np.float64)
    land = west_profile(x, y)
    b = smoothstep(-1450.0, -1150.0, x)                       # off the plain
    town = 1.0 - smoothstep(1500.0, 2600.0, np.hypot(x, y))   # the old town relief terms stay local
    rib = 6.0 * (1 - smoothstep(40.0, 130.0, y)) * b * town
    ravine = -35.0 * np.exp(-((y - 90.0) / 70.0) ** 2) * b * (1 - smoothstep(1500.0, 3500.0, x))
    knoll = 75.0 * np.exp(-((x - 260.0) ** 2 + (y - 560.0) ** 2) / 110.0 ** 2)
    vd = side_valley(x, y) * b
    h = land + rib + ravine + knoll + vd + north_climb(x, y) + mountain_h(x, y) + east_hills(x, y)
    if detail:
        g = (vnoise(x / 260.0, y / 140.0, 5) - 0.5)
        h = h + 18.0 * g * smoothstep(250.0, 900.0, h) * b         # gullies, higher up the mountain
        h = h + 4.0 * fbm(x / 90.0, y / 90.0, 3, seed=9) * b
        h = h + 30.0 * (vnoise(x / 600.0, y / 300.0, 3) - 0.5) * smoothstep(600.0, 1100.0, h)   # limestone steps
        h = h + 10.0 * (vnoise(x / 1400.0, y / 1100.0, 41) - 0.5) * smoothstep(1500.0, 3000.0, x)   # east rolls
    sq = np.exp(-((x / 75.0) ** 2 + ((y + 20.0) / 45.0) ** 2) ** 2) * (1 - smoothstep(10.0, 30.0, y))
    sq = sq * (1 - (1 - smoothstep(-17.0, -9.0, x)) * smoothstep(-40.0, -26.0, y))
    h = h * (1 - sq) + 160.0 * sq
    cx = coast_x(y)
    shore = smoothstep(cx - 60.0, cx + 250.0, x)
    h = h * shore + (-20.0) * (1 - shore)
    h = np.maximum(h, np.where(cape_h(x, y) > 1.0, cape_h(x, y) + 2.0, -50.0))
    h = np.maximum(h, island_h(x, y))
    return h


def horizon_profile(eye, az_list, rmax=40000.0, step=12.0):
    """Apparent elevation (deg, with curvature and refraction) of the land's skyline seen from eye
    (x, y, h) at each azimuth; the sea horizon's dip where no land rises over it."""
    out = []
    for az in az_list:
        a = math.radians(az)
        d = np.arange(step, rmax, step * 1.0)
        d = np.concatenate([d[d < 2000], np.arange(2000.0, rmax, 40.0)])
        xs, ys = eye[0] + d * math.sin(a), eye[1] + d * math.cos(a)
        hs = np.maximum(relief(xs, ys), 0.0)
        el = np.degrees(np.arctan2(hs - eye[2] - apparent_drop(d), d))
        out.append(float(max(el.max(), -sea_dip_deg(eye[2]))))
    return out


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
