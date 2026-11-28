"""The street's layout: where every piece stands (S metres: +X east/right, +Y up, +Z north/into).

The game camera sees about 18.3 m of street at the facades (21 m from the play lane, vfov 24.7 deg), so
the brief's 34 m table is compressed to the frame's width; its intent is kept (see PROGRESS.md):
left a low tea-house (the tower rises over it in the left third), his house in the middle with the blue
door and the lantern, the stair street climbing into depth to the bakery on the next terrace, the
grocer on the right, a dark olive framing the right edge.

The hill: from the game camera only a band above the front roofs shows the town behind (between the
roofs' sight line, tan 0.213 above the lens, and the frame's top, tan 0.300). The terrain therefore climbs
just under that sight line, so that every layer of the town shows its roofs and upper windows above the one
in front (roofs above roofs), and lower behind the low tea-house (tan 0.157) where the tower stands.
"""
import math

FRONT_Z = 2.5          # the facades' front plane, behind the play lane at z = 0
CAM_Z = -21.0
CAM_H = 2.0


def _smooth(e0, e1, x):
    t = min(1.0, max(0.0, (x - e0) / (e1 - e0)))
    return t * t * (3 - 2 * t)


def sight_tan(x, z):
    """tan of the sight line over the first row at this point: the front roofs (0.213), lower behind the
    tea-house in the left fifth of the frame (0.157)."""
    d = z - CAM_Z
    sx = 0.5 + x / (2 * 0.389 * d)
    k = _smooth(0.25, 0.17, sx)
    return 0.213 - 0.056 * k


def ground_y(x, z):
    """Terrain height: flat street, a 3.1 m terrace behind the front row (the stair street climbs to it),
    then the hill climbing north just under the sight line over the roofs."""
    if z < 5.0:
        return 0.0
    if z < 8.5:
        return 3.1 * (z - 5.0) / 3.5
    base = 3.1 + 0.25 * (z - 8.5)
    if z > 18.0:
        line = CAM_H + sight_tan(x, z) * (z - CAM_Z) - 3.4
        base = max(base, min(line, base + (z - 18.0) * 0.8))
    return base


def T(above):
    """y placeholder: the piece's TOP stands `above` metres over the sight line across the first row, so that
    each layer shows only its roofs and upper windows and the sky keeps the upper part of the band."""
    return ('t', above)


def G(dy=0.0):
    """y placeholder: the terrain height at the piece's (x, z) plus dy."""
    return ('g', dy)


# name, piece id, S position (y may be G(dy)), yaw (deg), scale (float or (sx, sy, sz) in the piece's frame)
PIECES = [
    # ---- front row -------------------------------------------------------------------------------
    ('teahouse', 'env_teahouse_front', (-10.0, 0.0, FRONT_Z), 0, 1.0),
    ('cumba', 'env_house_cumba', (-3.0, 0.0, FRONT_Z), 0, 1.0),
    ('steps', 'env_step_street', (2.07, 0.0, FRONT_Z), 0, (0.8, 1.0, 1.0)),
    ('grocer', 'env_grocer_front', (7.55, 0.0, FRONT_Z), 0, 1.0),
    # ---- second terrace (z 9-17) -------------------------------------------------------------------
    ('bakery', 'env_bakery_front', (2.1, 3.1, 9.0), 0, 1.0),
    ('gate', 'env_garden_gate', (7.1, 3.15, 9.4), 0, 1.0),
    ('stone', 'env_house_stone', (-1.6, 3.6, 15.5), 0, 0.92),
    ('house3', 'v2_house_front', (13.5, 3.75, 16.0), 0, (-1.0, 1.0, 1.05)),
    ('t2_a', 'v2_house_front', (7.4, G(-0.4), 18.5), 0, (0.9, 0.9, 0.9)),
    ('t2_b', 'env_house_plaster_stair', (-17.5, G(-0.6), 25.0), 0, 0.8),
    ('t2_c', 'env_house_stone', (-23.0, G(-0.5), 36.0), 0, 0.75),
    ('t2_wall', 'env_garden_gate', (-13.0, G(-0.1), 22.0), 0, 1.0),
    ('tw_gate1', 'env_garden_gate', (-1.4, 0.4, 7.9), 0, 1.0),
    ('tw_gate2', 'env_garden_gate', (6.6, 0.4, 8.0), 180, 1.0),
    # ---- layer 1 (z 40-60): roofs and upper windows of houses a little smaller than the street's ----------
    ('l1_a', 'v2_house_front', (-14.0, T(2.4), 44.0), 0, 0.95),
    ('l1_b', 'env_house_plaster_stair', (-2.0, T(2.6), 50.0), 0, (-0.85, 0.85, 0.85)),
    ('l1_c', 'env_house_stone', (9.0, T(2.5), 46.0), 0, 0.75),
    ('l1_d', 'v2_house_front', (20.0, T(2.7), 52.0), 0, (-0.95, 0.95, 0.9)),
    ('l1_e', 'env_house_cumba', (30.0, T(2.8), 56.0), 0, 0.85),
    ('l1_f', 'env_house_plaster_stair', (-26.0, T(2.4), 40.0), 0, 0.8),
    # ---- the tower, in the left third over the tea-house ----------------------------------------------
    ('tower', 'env_clock_tower', (-27.0, T(11.5), 75.0), 0, 1.0),
    # ---- layer 2 (z 90-120) and layer 3 (z 170-220): the far town --------------------------------------
    ('block_b', 'env_hill_block_b', (14.0, T(4.6), 105.0), 0, 0.95),
    ('block_a', 'env_hill_block_a', (-6.0, T(4.8), 115.0), 0, 0.62),
    ('block_b3', 'env_hill_block_b', (-44.0, T(5.0), 100.0), 180, 0.9),
    ('block_a2', 'env_hill_block_a', (40.0, T(8.0), 190.0), 180, 1.0),
    ('block_b2', 'env_hill_block_b', (-10.0, T(8.4), 210.0), 0, 1.25),
    ('block_a3', 'env_hill_block_a', (-58.0, T(8.2), 200.0), 90, 0.9),
    # ---- trees on the hill ---------------------------------------------------------------------------
    ('cypress1', 'env_cypress', (-7.6, 3.6, 16.0), 0, 0.85),
    ('cypress4', 'env_cypress', (-3.6, 3.9, 20.0), 30, 0.7),
    ('cypress2', 'env_cypress', (-20.0, T(3.6), 47.0), 0, 0.9),
    ('cypress3', 'env_cypress', (14.5, T(3.4), 58.0), 0, 0.8),
    ('cypress5', 'env_cypress', (-36.0, T(5.0), 90.0), 60, 1.0),
    ('olive_far', 'env_olive_tree', (-12.5, 3.4, 13.0), 20, 1.0),
    ('olive_far2', 'env_olive_tree', (4.5, T(1.6), 40.0), 140, 1.0),
    ('olive_far3', 'env_olive_tree', (-31.0, T(2.0), 62.0), 260, 1.1),
    # ---- street pieces -------------------------------------------------------------------------
    ('olive_front', 'env_olive_tree', (7.35, 0.0, -2.6), 200, 1.12),
    ('lamp', 'env_lamp_post', (0.45, 0.0, 0.75), 0, 1.0),
    ('bollard', 'env_bollard_chain', (3.75, 0.12, 2.05), 0, 1.0),
    ('fountain', 'v2_fountain', (-0.55, 0.12, FRONT_Z + 0.05), 0, 0.95),
    ('arbor', 'env_vine_arbor', (-8.3, 0.12, 1.35), 0, (1.0, 0.75, 1.0)),
    ('table', 'env_tea_table_chairs', (-8.2, 0.12, 1.15), 15, 1.0),
    ('moped', 'env_moped', (5.2, 0.12, 1.55), 0, 1.0),
    ('pots', 'v2_flower_pots', (-6.0, 0.12, 2.25), 0, 1.0),
    ('pots2', 'sat_pots', (3.3, 3.15, 8.4), 0, 1.0),
    ('cat_sit', 'v2_street_cat', (2.9, 0.12, 1.95), -25, 1.0),
    ('solar1', 'env_roof_solar_aerial', (8.4, 7.05, 4.6), 0, 1.0),
    ('solar2', 'env_roof_solar_aerial', (-0.6, 10.7, 17.0), 0, 0.9),
]

# far pieces whose dark painted windows get a few tiny warm lights by dusk
FAR_LIT = ('l1_a', 'l1_b', 'l1_c', 'l1_d', 'l1_e', 'l1_f', 'block_b', 'block_a', 'block_b3', 'block_a2',
           'block_b2', 'block_a3')


def resolve(pos, height=None):
    """pos with its y placeholder resolved; height = the piece's height in metres after scale (for T)."""
    x, y, z = pos
    if isinstance(y, tuple) and y[0] == 'g':
        y = ground_y(x, z) + y[1]
    elif isinstance(y, tuple):
        y = CAM_H + sight_tan(x, z) * (z - CAM_Z) + y[1] - height
    return (x, y, z)


def ridge_y(x):
    """The mountain's shoulder to the north (z ~ 700): low under the sunset on the left, rising to the east."""
    return 166.0 + 0.045 * x + 7.0 * math.sin(x * 0.011 + 0.7) + 3.0 * math.sin(x * 0.037 + 2.0)


def scatter(seed=11):
    """Extra far houses and trees standing ON the hill (instances): (piece id, S pos, yaw, scale). They cover the
    slope where the first row is low (behind the tea-house and up the stair street) and stand in the band
    above the roofs further away."""
    import random
    rng = random.Random(seed)
    out = []
    houses = ['env_hill_block_a', 'env_hill_block_b', 'v2_house_front', 'env_house_plaster_stair',
              'env_house_stone', 'env_house_cumba']
    for i in range(70):
        z = 26.0 + rng.random() ** 1.5 * 380.0
        d = z - CAM_Z
        x = rng.uniform(-0.62, 0.62) * 0.778 * d
        pid = rng.choice(houses)
        big = pid.startswith('env_hill')
        sc = rng.uniform(0.45, 0.75) if big else rng.uniform(0.75, 1.0)
        out.append((pid, (x, G(-1.2), z), rng.choice([0, 0, 180, 90, -90]) + rng.uniform(-12, 12), sc))
    for i in range(150):
        z = 45.0 + rng.random() ** 1.6 * 300.0
        d = z - CAM_Z
        x = rng.uniform(-0.65, 0.65) * 0.778 * d
        if rng.random() < 0.22:
            out.append(('env_cypress', (x, G(-0.3), z), rng.uniform(0, 360), rng.uniform(0.6, 0.95)))
        else:
            out.append(('env_olive_tree', (x, G(-0.2), z), rng.uniform(0, 360), rng.uniform(0.9, 1.3)))
    # olive groves on the slopes the low first row leaves open (behind the tea-house; beside the bakery)
    for i in range(46):
        if i < 34:
            x, z = rng.uniform(-34.0, -9.0), rng.uniform(17.0, 46.0)
        else:
            x, z = rng.uniform(5.5, 12.0), rng.uniform(17.0, 30.0)
        out.append(('env_olive_tree', (x, G(-0.15), z), rng.uniform(0, 360), rng.uniform(0.85, 1.25)))
    return out


def cap_top(x, z, y, h, cap=0.03):
    """Keep the sky: a scattered piece's top may stand at most cap * distance over the sight line; the
    tower's column (screen 0.08-0.22) stays clear above the sight line."""
    d = z - CAM_Z
    line = CAM_H + sight_tan(x, z) * d
    sx = 0.5 + x / (2 * 0.389 * d)
    c = 0.004 if 0.08 < sx < 0.22 else cap
    return min(y, line + c * d - h)
