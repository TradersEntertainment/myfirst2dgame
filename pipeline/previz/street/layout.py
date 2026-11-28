"""The street's layout: where every piece stands (S metres: +X east/right, +Y up, +Z north/into).

The game camera sees about 18.3 m of street at the facades (21 m from the play lane, vfov 24.7 deg), so
the brief's 34 m table is compressed to the frame's width; its intent is kept (see PROGRESS.md):
left a low tea-house (the tower rises over it in the left third), his house in the middle with the blue
door and the lantern, the stair street climbing into depth to the bakery on the next terrace, the
grocer on the right, the plane tree framing the right edge.
"""

FRONT_Z = 2.5          # the facades' front plane, behind the play lane at z = 0


def ground_y(x, z):
    """Terrain height: flat street, a 3.1 m terrace behind the front row (the stair street climbs to it),
    then the hill rising north."""
    if z < 5.0:
        return 0.0
    if z < 8.5:
        return 3.1 * (z - 5.0) / 3.5
    return 3.1 + 0.075 * (z - 8.5) + 0.00012 * (z - 8.5) ** 2


# name, piece id, S position, yaw (deg), scale (float or (sx, sy, sz) in the piece's frame)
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
    ('house2', 'v2_house_front', (-17.0, 4.8, 31.0), 0, 1.0),
    ('plaster', 'env_house_plaster_stair', (-27.0, 5.6, 41.0), 0, 1.0),
    ('house3', 'v2_house_front', (13.5, 3.75, 16.0), 0, (-1.0, 1.0, 1.05)),
    # ---- the hill (z 20-120) --------------------------------------------------------------------
    ('tower', 'env_clock_tower', (-27.0, 9.4, 75.0), 0, 1.0),
    ('block_a', 'env_hill_block_a', (-40.0, 7.6, 86.0), 0, 1.0),
    ('block_b', 'env_hill_block_b', (14.0, 7.4, 75.0), 0, 1.0),
    ('block_a2', 'env_hill_block_a', (38.0, 9.6, 110.0), 180, 1.0),
    ('block_b2', 'env_hill_block_b', (-6.0, 10.4, 120.0), 180, 0.9),
    ('mid_plaster', 'env_house_plaster_stair', (11.0, 4.6, 28.0), 0, (-1.0, 1.0, 1.0)),
    ('mid_stone', 'env_house_stone', (-22.0, 4.9, 32.0), 0, 0.9),
    ('cypress1', 'env_cypress', (-7.6, 3.6, 16.0), 0, 0.85),
    ('cypress4', 'env_cypress', (-3.6, 3.9, 20.0), 30, 0.7),
    ('cypress2', 'env_cypress', (-19.0, 4.8, 30.0), 0, 0.9),
    ('cypress3', 'env_cypress', (21.0, 5.2, 36.0), 0, 0.8),
    ('olive_far', 'env_olive_tree', (-12.5, 3.4, 13.0), 20, 1.0),
    ('olive_far2', 'env_olive_tree', (5.0, 4.2, 22.0), 140, 1.1),
    # ---- street pieces -------------------------------------------------------------------------
    ('olive_front', 'env_olive_tree', (7.25, 0.0, -2.6), 200, 1.35),
    ('lamp', 'env_lamp_post', (0.35, 0.12, 1.35), 0, 1.0),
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
