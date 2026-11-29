"""The street's east end: the house row ends and the street opens to the valley (feel lab pass S stage 2a, brief
docs/handoff/briefs/feel_lab_passS2_east_end.md). From pipeline/:

    python -m previz.street.east --part front      (then band, view: ONE render at a time)
    python -m previz.street.east --assemble        (grade: previews/street/east/{layer_front_4.png, layer_view_1.jpg,
                                                    east.json})
    python -m previz.street.east --test            (every part small in one process, then assemble)

The light, the world and the grade are the backdrop's own (backdrop.build(): the round-3 dusk, the long street;
backdrop.grade_card for the front tile, post.grade with a far-camera setting for the view), so the new tile continues
layer_front_3.png at x 92 and the view is graded as the far card is. What this module adds stands EAST of game x 92
(scene x 34.5); nothing west of it is moved, so the existing tiles stay what they are.

  front : orthographic, looking north, game x RENDER_GX, y 0..12 (front and ground objects), as backdrop 'front':
          the row's last house (a cumba house turned side-on, a cypress behind it) and the parapet of the
          street's end, lime over rubble with a dressed coping, 1 m over the lane
  band  : orthographic, 30 deg down, the ground under the tile, y -3.5..0, as backdrop 'band'
  view  : what stands beyond the parapet as the game camera sees it at its rest over the vault gap (x 97, 2.6 m
          over the terrace, 21 m before the lane): the land falling away, the valley, the far quarter of the town on
          its far slope with its tower and a few lit windows, the mountains low in the middle and high to the right,
          the dusk sky. Rendered through the rectangle VIEW (game x, y) of the plane z VIEW_Z with a level camera,
          so the picture IS that rectangle: one opaque card at z VIEW_Z (layer 'far' in the lab's list).
          Why so near (z 3.5, a metre behind the parapet): the finished stretch's frames (x 54, 62, 70) see the old
          far card through every gap above the roofs (fy 11..43), so the far card cannot change; a card this near is
          out of every frame west of camera x 85 and its west edge stays behind the last house (its chimney stack
          and the cypress) from camera x 85 to 97. The price: during the 11 m walk to the rest the view slides as a
          near layer.

Game x = scene x + 57.5; game y = scene y; the lane plane game z 0 = scene z 0. render.py, post.py, backdrop.py and
strip.py produce what they did.
"""
import argparse
import json
import math
import os
import random
import sys
import time

import numpy as np

from . import common as C

OFFSET = 57.5
SEAM = 92.0                       # game x where layer_front_3.png ends and the new tile starts
RENDER_GX = (78.5, 112.0)         # the front and band renders (round 2: from x 78.5, see FRONT_W / REPLACE_W)
TILE_GX = (SEAM, 112.0)
SEAM_FADE = 0.6                   # m: the seam's brightness match fades out over this (see match_seam)
Y_TOP = 12.0
Y_BAND = 3.5
EXR = os.path.join(C.HERE, '_tmp', 'east')            # git-ignored (pipeline/**/_tmp/)
OUT = os.path.join(C.PIPE, '..', 'previews', 'street', 'east')
# the view: the game camera at rest over the gap (probe_feel.json lab.camera: 21 m before the lane, 2.6 m over her
# feet; the terrace top is y 0.14), and the card's rectangle on the plane z VIEW_Z
CAM_X, CAM_Y, CAM_D = 97.0, 0.14 + 2.6, 21.0
VIEW_Z = 3.5
VIEW = (94.5, 110.0, -1.5, 11.5)  # x0, x1, y0, y1 (game metres on z VIEW_Z)
VIEW_PPM = 100
# what the front tile adds (game x)
HOUSE_X = (92.3, 96.0)            # the row's last house, side-on
CHIMNEY_X = 94.35                 # its chimney stack (covers the view card's west edge, see above)
PARAPET_X0 = 95.4
PARAPET_TOP = 0.55                # scene y (game y): 1.0 m over the lane (-0.46)
# the valley's deep air: post.grade hazes every far thing at most 56 % toward 42 % of the sky's horizon colour (the far
# card's dark flank); the land beyond the parapet (object index LAND_INDEX) is taken further, by depth, toward the
# painted sky's own colour at the horizon, so the valley dissolves into the dusk as a deep valley does
LAND_INDEX = 6
DEEP_AIR = dict(d0=550.0, d1=6000.0, amt=0.52, near_dark=0.3)   # round 2: less (the fields must show)
# ---- pass S2a round 2 (the jury: "no warm light anywhere after F0", "the flat terrace wall", "the blue polygon in
# the sky gap"): the front render reaches west to FRONT_W and replaces layer_front_3.png from REPLACE_W on (the
# finished stretch's frame at x 70 sees the house tiles to x 79.15); a few rooms of the row are lit (a curtain, a
# lamp behind it, the room's light spilling out onto sills, balcony and street); a house on the upper terrace fills
# the gap between the townhouse and the stair house (where the old far card's mountain showed as a flat polygon);
# the terrace wall gets its coping; a lantern on the last house. The same lights stand in strip.py's world, so the
# lane's tops and the kerb face below catch their pools.
FRONT_W = 78.5
REPLACE_W = (79.2, 79.4)          # old tile's pixels to x 79.2, a crossfade to 79.4, the new render beyond
# lit panes: name, game x0, x1, y0, y1 (the window's opening as the tiles show it), colour, nits, curtain phase,
# spill watts (an area light at the pane, facing the street)
LIT_PANES = [
    ('bdF_door', 81.72, 82.48, 3.18, 5.28, '#F0B07C', 50.0, 0.2, 520.0),
    ('bdF_up_r', 83.90, 84.68, 3.90, 5.32, '#EDBC92', 30.0, 0.7, 260.0),
    ('bdF_low_r', 83.55, 84.99, 1.05, 2.28, '#EEA878', 44.0, 1.3, 620.0),
    ('last_up', 93.62, 94.28, 4.12, 5.72, '#F0B07C', 46.0, 0.5, 380.0),
    ('last_low', 93.58, 94.28, 0.98, 2.52, '#E89E70', 20.0, 1.1, 160.0),
    ('t4_door', 86.70, 87.32, 5.52, 7.12, '#EDB888', 40.0, 0.9, 0.0),
]
T4 = ('env_house_stone', 87.0, 3.1, 10.8, (0.75, 0.75, 0.72))      # piece, game x, y, z, scale
LANTERN = (92.78, 2.42)            # game x, y of the last house's wall lantern (on its street face)
COPING_X = (84.8, 93.4)            # the terrace wall's coping (the wall: z 8.2-8.6, top y 3.1)


def s(x):
    return x - OFFSET


# ------------------------------------------------------------------------------------------------
# the world east of x 92
# ------------------------------------------------------------------------------------------------
def build(samples, bare=False):
    import bpy
    from . import backdrop as BD
    sc = BD.build(samples)
    if not bare:
        add_east(sc)
        add_town(sc)
    drop = os.environ.get('EAST_DROP', '')           # development: leave named objects out (light tests)
    for o in list(bpy.data.objects):
        if drop and any(o.name.startswith(d) for d in drop.split(',')):
            bpy.data.objects.remove(o)
    bpy.context.view_layer.update()
    return sc


def smooth(e0, e1, x):
    t = np.clip((np.asarray(x, np.float64) - e0) / (e1 - e0), 0.0, 1.0)
    return t * t * (3 - 2 * t)


def valley_y(x, z):
    """The land beyond the parapet (scene x, z -> y): it falls steeply from the street's foot, lies in a valley
    floor ~70 m down, and rises again to the far slope where the town's far quarter stands."""
    x = np.asarray(x, np.float64)
    z = np.asarray(z, np.float64)
    near = -0.6 - 44.0 * smooth(4.0, 70.0, z) ** 0.8
    floor = -30.0 * smooth(60.0, 700.0, z)
    far = 92.0 * smooth(900.0, 2300.0, z) + 25.0 * smooth(2300.0, 3200.0, z)
    y = near + floor + far
    y += (6.0 * np.sin(x * 0.0041 + z * 0.0017) + 3.0 * np.sin(x * 0.013 - z * 0.006) + 1.5 * np.sin(x * 0.037 + z * 0.021)) \
        * smooth(40.0, 300.0, z)
    # the far ridge: an uneven skyline of low hills, not a ruled line
    y += (38.0 * np.sin(x * 0.0021 + 0.7) + 21.0 * np.sin(x * 0.0057 + 2.1) + 9.0 * np.sin(x * 0.017)) * smooth(1600.0, 3200.0, z)
    return y


def terrain_mesh(name, xr, zr, nx, nz, fn, mat, zpow=2.0):
    from .r3 import _mesh_ob
    xs = np.linspace(*xr, nx + 1)
    zs = zr[0] + (zr[1] - zr[0]) * np.linspace(0, 1, nz + 1) ** zpow
    X, Z = np.meshgrid(xs, zs)
    Y = fn(X, Z)
    verts = np.stack([X, Y, Z], -1).reshape(-1, 3)
    faces = []
    for j in range(nz):
        for i in range(nx):
            a = j * (nx + 1) + i
            faces.append((a, a + 1, a + nx + 2, a + nx + 1))
    return _mesh_ob(name, verts, faces, mat)


def add_east(sc):
    import bpy
    from . import build as B
    from . import r3 as R3
    from . import strip as ST
    rng = random.Random(2911)
    made = []
    # ---- the terrace wall behind the gardens ends inside the last house (a boolean: its texture stays put)
    tw = bpy.data.objects.get('terrace_wall')
    if tw is not None:
        cut = B.box('east_tw_cut', (s(HOUSE_X[0] + 1.2) + 50.0, 1.55, 8.4), (100.0, 8.0, 3.0), B.mat_simple('east_cut', '#000000'))
        cut.hide_render = True
        cut.visible_camera = False
        md = tw.modifiers.new('east_end', 'BOOLEAN')
        md.operation = 'DIFFERENCE'
        md.object = cut
    # ---- the street floor on to the parapet: cobbles, the kerb's line, the pavement along the parapet
    sm = bpy.data.materials.get('stones_wet')
    if sm is not None:
        R3.cobbles('east_cobbles', (s(93.0), s(113.0)), (-5.0, 1.5), 0.0, sm, seed=41, gutter=(1.12, 1.5), frustum=False)
        R3.cobbles('east_cobbles_pave', (s(93.0), s(113.0)), (1.76, 2.45), 0.09, sm, seed=42, size=(0.07, 0.12), frustum=False,
                   sunk=0.04, arc=0.0)
    bed = bpy.data.materials.get('bed_wet') or B.mat_simple('east_bed', '#221E1A', rough=0.4)
    made.append(B.quad('east_lane_bed', [(s(92.5), 0.0, -14), (s(114), 0.0, -14), (s(114), 0.0, 2.5), (s(92.5), 0.0, 2.5)], bed))
    kerb_m = bpy.data.materials['kerb']
    x = s(93.0)
    while x < s(113.0):
        ln = rng.uniform(0.45, 1.1)
        if rng.random() > 0.06:
            B.box('east_kerb_%.1f' % x, (x + ln / 2, 0.05 + rng.uniform(-0.02, 0.02), 1.62 + rng.uniform(-0.03, 0.03)),
                  (ln - 0.03, 0.1, 0.22), kerb_m, rot_deg=rng.uniform(-1.5, 1.5))
        x += ln
    B.leaves('east_leaves_k', 60, (s(93.0), s(112.0)), (1.75, 2.45), y=0.135, seed=71, size=(0.07, 0.13))
    B.leaves('east_leaves_g', 50, (s(93.0), s(112.0)), (1.0, 1.5), y=0.02, seed=72, size=(0.08, 0.14))
    # ---- the row's last house, side-on (its cumba toward the valley), a chimney stack on its ridge, a cypress
    hx = 0.5 * (HOUSE_X[0] + HOUSE_X[1])
    house = B.piece('env_house_cumba', 'east_house', (s(hx) + 0.71, 0.0, 5.25), 90, (0.8, 0.76, 1.14))
    bpy.context.view_layer.update()
    from mathutils import Vector
    bb = [house.matrix_world @ Vector(c) for c in house.bound_box]
    top = max(v.z for v in bb)
    xs_ = [v.x + OFFSET for v in bb]
    print('[east] last house x %.2f..%.2f, top %.2f' % (min(xs_), max(xs_), top), flush=True)
    # its rooms: dark behind the panes (the piece is a shell; the view must not show through its windows)
    zs_ = [v.y for v in bb]
    made.append(B.box('east_house_rooms', (s(hx), 0.5 * (0.2 + top - 1.4), 0.5 * (min(zs_) + max(zs_))),
                      (HOUSE_X[1] - HOUSE_X[0] - 0.9, top - 1.6, max(zs_) - min(zs_) - 1.1), B.mat_simple('east_rooms', '#0A0908', rough=1.0)))
    m_ch = B.mat_plaster('east_chimney', '#6E665C', stain='#3A342E', scale=2.0)
    ch_top = 9.7
    made.append(B.box('east_chimney', (s(CHIMNEY_X), (top - 1.2 + ch_top) / 2, 4.6), (0.78, ch_top - top + 1.2, 0.7), m_ch))
    made.append(B.box('east_chimney_cap', (s(CHIMNEY_X), ch_top + 0.05, 4.6), (0.96, 0.1, 0.86), kerb_m))
    B.piece('env_cypress', 'east_cypress', (s(HOUSE_X[1] - 0.2), 0.0, 8.2), 40, 0.86)
    # round 2: the old tile is replaced from x 79.2 (REPLACE_W), so the house shades and bounces as it should; the
    # parapet is no longer in the tile: it stands at the lane's back as a card of its own (strip.py back_e, z 1.22),
    # where its lit coping is the line the jury asked for (in the tile it showed as a black notched bar above it)
    # ---- beyond the parapet (the view only: everything here stands beyond z 12 or is hidden from the front)
    mtn = bpy.data.objects.get('mountain')
    if mtn is not None:                         # the range opens behind the gap and stands up again to the right
        me = mtn.data
        co = np.zeros(len(me.vertices) * 3)
        me.vertices.foreach_get('co', co)
        co = co.reshape(-1, 3)
        w = smooth(-450.0, -120.0, co[:, 0]) * (1.0 - smooth(650.0, 1150.0, co[:, 0]))
        right = smooth(650.0, 1400.0, co[:, 0])
        # round 2 (the jury: "a flat cut-out wedge"): the right-hand range stands higher, so its summit holds the
        # last sun above the earth's shadow line (the round-3 alpenglow, its own light), and its ridge is broken
        # (fbm, ~150 m and ~45 m), not a ruled edge
        rough = 55.0 * fbm2(co[:, 0] / 160.0, co[:, 1] / 160.0, 11) + 18.0 * fbm2(co[:, 0] / 45.0, co[:, 1] / 45.0, 12)
        co[:, 2] = (co[:, 2] * (1.0 + 0.3 * right) + rough * smooth(0.0, 300.0, co[:, 2])) * (1.0 - w) - 80.0 * w
        me.vertices.foreach_set('co', co.reshape(-1))
        me.update()
        mtn.data.materials.clear()
        mtn.data.materials.append(mat_range('east_range'))
    es = bpy.data.objects.get('earth_shadow')            # its shadow reaches the range's near foot too (no lit patch)
    if es is not None:
        es.scale[1] *= 10000.0 / 7000.0
    land_m = mat_land('east_land')       # round 2: fields, groves and scrub, not one flat colour
    val = terrain_mesh('east_valley', (-2500.0, 3200.0), (4.0, 5200.0), 240, 150, valley_y, land_m, zpow=2.2)
    val.pass_index = LAND_INDEX  # its own index: assemble() gives the land the valley's deep air (see deep_air)
    # the town's far quarter on the far slope: blocks of houses, the tower, a few lit windows; cypresses
    houses = ['env_hill_block_a', 'env_hill_block_b', 'env_hill_block_a', 'env_hill_block_b']
    cam_sx = s(CAM_X)

    def place(tan_x, z):
        x = cam_sx + tan_x * (z + CAM_D)
        return x, float(valley_y(x, z))
    qrng = random.Random(77)
    lit = []
    spots = [(0.268, 1010.0), (0.296, 1090.0), (0.322, 990.0), (0.35, 1150.0), (0.376, 1040.0), (0.404, 1200.0),
             (0.43, 1000.0), (0.458, 1120.0), (0.486, 1060.0), (0.514, 1180.0), (0.31, 1300.0), (0.37, 1340.0),
             (0.44, 1290.0), (0.5, 1360.0)]
    for i, (tx, z) in enumerate(spots):
        x, y = place(tx, z)
        pid = houses[i % len(houses)]
        ob = B.piece(pid, 'east_far_%d' % i, (x, y - 2.0, z), qrng.uniform(-12, 12), qrng.uniform(0.85, 1.1), unique=True)
        lit.append(ob)
    x, y = place(0.282, 1060.0)
    tower = B.piece('env_clock_tower', 'east_tower', (x, y - 1.0, 1060.0), 8, 1.5, unique=True)
    tower.pass_index = 3
    bpy.context.view_layer.update()
    # a few lit windows: small warm panes on the blocks' fronts (one in five a little cooler: a lamp, a stair light)
    from mathutils import Vector
    warm = B.mat_emit('east_win_warm', '#FFB45E', 260.0)
    cool = B.mat_emit('east_win_cool', '#FFD7A8', 180.0)
    nwin = 0
    for k, ob in enumerate(lit):
        bb = [ob.matrix_world @ Vector(c) for c in ob.bound_box]
        x0_, x1_ = min(v.x for v in bb), max(v.x for v in bb)
        zf = min(v.y for v in bb) - 0.3
        y0_, y1_ = min(v.z for v in bb), max(v.z for v in bb)
        for j in range(qrng.randint(2, 5)):
            wx = qrng.uniform(x0_ + 2.0, x1_ - 2.0)
            wy = qrng.uniform(y0_ + 2.5, y0_ + 0.75 * (y1_ - y0_))
            o = B.box('east_win_%d_%d' % (k, j), (wx, wy, zf), (1.1, 1.4, 0.2), cool if qrng.random() < 0.2 else warm)
            o.visible_shadow = False
            nwin += 1
    print('[east] %d lit windows in the far quarter' % nwin, flush=True)
    ty_ = [(y - CAM_Y) / (z + CAM_D) for (tx, z) in spots for (_, y) in [place(tx, z)]]
    print('[east] far quarter: %d blocks, tan y %.3f..%.3f (parapet at %.3f)' % (
        len(spots), min(ty_), max(ty_), (PARAPET_TOP - CAM_Y) / (2.5 + CAM_D)), flush=True)
    for i in range(44):                 # cypresses among the houses and down the slopes
        tx = qrng.choice((qrng.uniform(0.25, 0.54), qrng.uniform(0.25, 0.54), qrng.uniform(-0.06, 0.24)))
        z = qrng.uniform(600.0, 1500.0)
        x, y = place(tx, z)
        B.piece('env_cypress', 'east_cyp_%d' % i, (x, y - 0.5, z), qrng.uniform(0, 360), qrng.uniform(1.0, 1.5))
    # round 2 (the jury: "tiny identical tree sprites stamped across it"): groves, not singletons: olive groves on
    # the terraces as clumps of 8-18 crowns, cypress rows along the field edges; none in the air she flies through
    # (tan x 0.0 .. 0.2, the middle of the view, stays open fields)
    k = 0
    for g in range(11):
        tx = qrng.choice((qrng.uniform(-0.07, -0.01), qrng.uniform(0.22, 0.56), qrng.uniform(0.26, 0.5)))
        zc = qrng.uniform(760.0, 1350.0)
        for i in range(qrng.randint(8, 18)):
            z = zc + qrng.gauss(0.0, 28.0)
            x, y = place(tx + qrng.gauss(0.0, 0.012), z)
            o = B.piece('env_olive_tree', 'east_olv_%d' % k, (x, y - 0.3, z), qrng.uniform(0, 360), qrng.uniform(1.0, 1.6))
            o.pass_index = 0
            k += 1
    for r in range(5):
        tx0 = qrng.choice((qrng.uniform(-0.07, -0.02), qrng.uniform(0.24, 0.48)))
        z = qrng.uniform(650.0, 1300.0)
        for i in range(qrng.randint(5, 11)):
            x, y = place(tx0 + i * 0.006, z + i * 3.0)
            B.piece('env_cypress', 'east_cyprow_%d_%d' % (r, i), (x, y - 0.5, z + i * 3.0), qrng.uniform(0, 360), qrng.uniform(1.2, 1.5))
    print('[east] %d olives in groves, 5 cypress rows' % k, flush=True)
    return made


def fbm2(x, y, seed):
    """Value-noise fbm in [-0.5, 0.5] (pipeline/vista/land.fbm), numpy arrays."""
    import sys
    if C.PIPE not in sys.path:
        sys.path.insert(0, C.PIPE)
    from vista import land
    return land.fbm(np.asarray(x, np.float64), np.asarray(y, np.float64), octaves=4, seed=seed)


def mat_range(name):
    """Round 2: the mountain as rock and maquis: limestone where it is steep (gullies and crags, streaked), dark
    maquis and pine where it is gentle, scree fans; textured at 20-150 m so the face reads at 3-6 km."""
    import bpy
    from .build import _nodes
    from .common import srgb
    m = bpy.data.materials.new(name)
    nt, out = _nodes(m)
    bs = nt.nodes.new('ShaderNodeBsdfPrincipled')
    geo = nt.nodes.new('ShaderNodeNewGeometry')

    def noise(scale, detail=6.0):
        n = nt.nodes.new('ShaderNodeTexNoise')
        n.inputs['Scale'].default_value = scale
        n.inputs['Detail'].default_value = detail
        nt.links.new(geo.outputs['Position'], n.inputs['Vector'])
        return n

    def ramp(src, stops):
        r = nt.nodes.new('ShaderNodeValToRGB')
        cr = r.color_ramp
        cr.elements[0].position, cr.elements[0].color = stops[0][0], (*srgb(stops[0][1]), 1)
        cr.elements[1].position, cr.elements[1].color = stops[-1][0], (*srgb(stops[-1][1]), 1)
        for pos, hexc in stops[1:-1]:
            e = cr.elements.new(pos)
            e.color = (*srgb(hexc), 1)
        nt.links.new(src, r.inputs['Fac'])
        return r.outputs['Color']

    def mix(a, b, fac):
        n = nt.nodes.new('ShaderNodeMix')
        n.data_type = 'RGBA'
        nt.links.new(fac, n.inputs['Factor'])
        nt.links.new(a, n.inputs['A'])
        nt.links.new(b, n.inputs['B'])
        return n.outputs['Result']
    sep = nt.nodes.new('ShaderNodeSeparateXYZ')
    nt.links.new(geo.outputs['Normal'], sep.inputs[0])
    steep = nt.nodes.new('ShaderNodeMapRange')              # 0 where the normal points up, 1 on crags
    steep.inputs['From Min'].default_value = 0.82
    steep.inputs['From Max'].default_value = 0.55
    nt.links.new(sep.outputs['Z'], steep.inputs['Value'])
    veg = ramp(noise(0.012, 8.0).outputs['Fac'], [(0.35, '#1E211A'), (0.55, '#2B2A22'), (0.7, '#3A362C')])
    rock = ramp(noise(0.03, 10.0).outputs['Fac'], [(0.3, '#4E4A42'), (0.5, '#6E685C'), (0.7, '#8A8272')])
    streak = noise(0.05, 4.0)
    sf = nt.nodes.new('ShaderNodeMapRange')
    sf.inputs['From Min'].default_value = 0.45
    sf.inputs['From Max'].default_value = 0.6
    nt.links.new(streak.outputs['Fac'], sf.inputs['Value'])
    mx = nt.nodes.new('ShaderNodeMath')
    mx.operation = 'MAXIMUM'
    nt.links.new(steep.outputs['Result'], mx.inputs[0])
    nt.links.new(sf.outputs['Result'], mx.inputs[1])
    mx2 = nt.nodes.new('ShaderNodeMath')
    mx2.operation = 'MULTIPLY'
    mx2.use_clamp = True
    nt.links.new(mx.outputs[0], mx2.inputs[0])
    mx2.inputs[1].default_value = 0.85
    col = mix(veg, rock, mx2.outputs[0])
    nt.links.new(col, bs.inputs['Base Color'])
    bs.inputs['Roughness'].default_value = 0.95
    bs.inputs['Specular IOR Level'].default_value = 0.1
    bump = nt.nodes.new('ShaderNodeBump')
    bump.inputs['Strength'].default_value = 0.6
    nt.links.new(noise(0.08, 8.0).outputs['Fac'], bump.inputs['Height'])
    nt.links.new(bump.outputs['Normal'], bs.inputs['Normal'])
    nt.links.new(bs.outputs[0], out.inputs['Surface'])
    return m


def mat_land(name):
    """Round 2: the valley's land: fields of uneven size (Voronoi cells ~60-140 m) each its own colour (stubble,
    ploughed earth, dark olive groves, grey-green scrub), furrows in a field, hedge-dark seams between them."""
    import bpy
    from .build import _nodes
    from .common import srgb
    m = bpy.data.materials.new(name)
    nt, out = _nodes(m)
    bs = nt.nodes.new('ShaderNodeBsdfPrincipled')
    geo = nt.nodes.new('ShaderNodeNewGeometry')
    vor = nt.nodes.new('ShaderNodeTexVoronoi')
    vor.inputs['Scale'].default_value = 0.011
    vor.inputs['Randomness'].default_value = 0.9
    nt.links.new(geo.outputs['Position'], vor.inputs['Vector'])
    sep = nt.nodes.new('ShaderNodeSeparateColor')
    nt.links.new(vor.outputs['Color'], sep.inputs[0])
    r = nt.nodes.new('ShaderNodeValToRGB')
    cr = r.color_ramp
    cr.interpolation = 'CONSTANT'
    pal = ['#3E3828', '#66573A', '#23241B', '#76664A', '#2E2F25', '#55493A', '#1E1F18']
    cr.elements[0].color = (*srgb(pal[0]), 1)
    cr.elements[1].position = 0.999
    cr.elements[1].color = (*srgb(pal[-1]), 1)
    for i, c in enumerate(pal[1:-1]):
        e = cr.elements.new((i + 1) / (len(pal) - 1))
        e.color = (*srgb(c), 1)
    nt.links.new(sep.outputs[0], r.inputs['Fac'])
    edge = nt.nodes.new('ShaderNodeTexVoronoi')               # the seams: hedges and walls between the fields
    edge.feature = 'DISTANCE_TO_EDGE'
    edge.inputs['Scale'].default_value = 0.011
    edge.inputs['Randomness'].default_value = 0.9
    nt.links.new(geo.outputs['Position'], edge.inputs['Vector'])
    em = nt.nodes.new('ShaderNodeMapRange')
    em.inputs['From Min'].default_value = 0.0
    em.inputs['From Max'].default_value = 0.06
    em.inputs['To Min'].default_value = 0.45
    em.inputs['To Max'].default_value = 1.0
    nt.links.new(edge.outputs['Distance'], em.inputs['Value'])
    nz = nt.nodes.new('ShaderNodeTexNoise')
    nz.inputs['Scale'].default_value = 0.07
    nz.inputs['Detail'].default_value = 6.0
    nt.links.new(geo.outputs['Position'], nz.inputs['Vector'])
    nm = nt.nodes.new('ShaderNodeMapRange')
    nm.inputs['To Min'].default_value = 0.75
    nm.inputs['To Max'].default_value = 1.2
    nt.links.new(nz.outputs['Fac'], nm.inputs['Value'])
    k = nt.nodes.new('ShaderNodeMath')
    k.operation = 'MULTIPLY'
    nt.links.new(em.outputs['Result'], k.inputs[0])
    nt.links.new(nm.outputs['Result'], k.inputs[1])
    mul = nt.nodes.new('ShaderNodeMix')
    mul.data_type = 'RGBA'
    mul.blend_type = 'MULTIPLY'
    mul.inputs['Factor'].default_value = 1.0
    nt.links.new(r.outputs['Color'], mul.inputs['A'])
    comb = nt.nodes.new('ShaderNodeCombineColor')
    for i in range(3):
        nt.links.new(k.outputs[0], comb.inputs[i])
    nt.links.new(comb.outputs[0], mul.inputs['B'])
    nt.links.new(mul.outputs['Result'], bs.inputs['Base Color'])
    bs.inputs['Roughness'].default_value = 0.95
    bs.inputs['Specular IOR Level'].default_value = 0.15
    nt.links.new(bs.outputs[0], out.inputs['Surface'])
    return m


def mat_curtain(name, hexc, nits, phase, y0=0.0, y1=1.0):
    """A lit window seen from the street: warm light through a thin curtain, its folds (bands along x), brighter
    toward the top (the lamp hangs high), a little mottled."""
    import bpy
    from .build import _nodes
    from .common import srgb
    m = bpy.data.materials.new(name)
    nt, out = _nodes(m)
    em = nt.nodes.new('ShaderNodeEmission')
    em.inputs['Color'].default_value = (*srgb(hexc), 1)
    geo = nt.nodes.new('ShaderNodeNewGeometry')
    sep = nt.nodes.new('ShaderNodeSeparateXYZ')
    nt.links.new(geo.outputs['Position'], sep.inputs[0])

    def mth(op, a, b):
        n = nt.nodes.new('ShaderNodeMath')
        n.operation = op
        for i, v in enumerate((a, b)):
            if isinstance(v, (int, float)):
                n.inputs[i].default_value = v
            else:
                nt.links.new(v, n.inputs[i])
        return n.outputs[0]
    folds = mth('SINE', mth('ADD', mth('MULTIPLY', sep.outputs['X'], 23.0), phase), 0.0)
    folds = mth('ADD', mth('MULTIPLY', folds, 0.32), 0.68)
    nz = nt.nodes.new('ShaderNodeTexNoise')
    nz.inputs['Scale'].default_value = 3.0
    nt.links.new(geo.outputs['Position'], nz.inputs['Vector'])
    mot = mth('ADD', mth('MULTIPLY', nz.outputs['Fac'], 0.5), 0.75)
    up = nt.nodes.new('ShaderNodeMapRange')                  # 0 at the sill .. 1 at the head
    up.inputs['From Min'].default_value = y0
    up.inputs['From Max'].default_value = y1
    nt.links.new(sep.outputs['Z'], up.inputs['Value'])
    hi = mth('ADD', mth('MULTIPLY', up.outputs['Result'], 0.45), 0.7)
    k = mth('MULTIPLY', mth('MULTIPLY', folds, mot), hi)
    nt.links.new(mth('MULTIPLY', k, nits), em.inputs['Strength'])
    nt.links.new(em.outputs[0], out.inputs['Surface'])
    return m


def add_town(sc, camera_seen=True):
    """Pass S2a round 2: the house on the upper terrace, the terrace wall's coping, the lit rooms (curtain panes and
    their spill) and the last house's lantern. camera_seen False (strip.py's world): only their light counts."""
    import bpy
    from mathutils import Vector
    from . import build as B
    from .common import srgb
    made = []
    pid, gx, gy, gz, sca = T4
    t4 = B.piece(pid, 'east_t4', (s(gx), gy, gz), 0, sca)
    made.append(t4)
    kerb_m = bpy.data.materials['kerb']
    rng = random.Random(4113)
    x = s(COPING_X[0])
    k = 0
    while x < s(COPING_X[1]):
        ln = rng.uniform(0.6, 1.2)
        ob = B.box('east_tcop_%d' % k, (x + ln / 2, 3.1 + 0.055, 8.4), (ln - 0.012, 0.11, 0.5), kerb_m, rot_deg=rng.uniform(-0.5, 0.5))
        made.append(ob)
        x += ln
        k += 1
    bpy.context.view_layer.update()
    dg = bpy.context.evaluated_depsgraph_get()
    for name, x0, x1, y0, y1, hexc, nits, phase, watts in LIT_PANES:
        # the opening's back: the deepest of nine rays from the street into the opening (frames stay in front)
        owner = {'bdF': 'bd_F', 'last': 'east_house', 't4': 'east_t4'}[name.split('_')[0]]
        if bpy.data.objects.get(owner) is None:
            print('[east] pane %s: %s not in this world, skipped' % (name, owner), flush=True)
            continue
        hits = []
        for fx in (0.25, 0.5, 0.75):
            for fy in (0.25, 0.5, 0.75):
                o = B.S2B((s(x0 + (x1 - x0) * fx), y0 + (y1 - y0) * fy, -30.0))
                for _ in range(12):                          # through whatever stands in front of the house (a tree)
                    hit, loc, nor, idx, ob, mx = sc.ray_cast(dg, o, Vector((0, 1, 0)), distance=60.0)
                    if not hit:
                        break
                    if ob is not None and ob.name == owner:
                        hits.append(loc.y)
                        break
                    o = loc + Vector((0, 0.002, 0))
        if not hits:
            print('[east] pane %s: no surface behind it, skipped' % name, flush=True)
            continue
        hits.sort()
        zb = hits[len(hits) // 2]
        zp = min(zb, hits[0] + 0.45) - 0.004
        pane = B.quad('east_pane_' + name, [(s(x0), y0, zp), (s(x1), y0, zp), (s(x1), y1, zp), (s(x0), y1, zp)],
                      mat_curtain('east_curtain_' + name, hexc, nits, phase, y0, y1))
        pane.visible_shadow = False
        if not camera_seen:
            pane.visible_camera = False
        made.append(pane)
        print('[east] pane %s at z %.2f (hits %.2f..%.2f)' % (name, zp, hits[0], hits[-1]), flush=True)
        if watts > 0:
            ld = bpy.data.lights.new('east_spill_' + name, 'AREA')
            ld.shape = 'RECTANGLE'
            ld.size, ld.size_y = x1 - x0, y1 - y0
            ld.energy = watts
            ld.color = srgb(hexc)
            lo = bpy.data.objects.new('east_spill_' + name, ld)
            bpy.context.scene.collection.objects.link(lo)
            lo.location = B.S2B((s(0.5 * (x0 + x1)), 0.5 * (y0 + y1), zp - 0.03))
            lo.rotation_euler = (math.radians(-90), 0, 0)          # its -Z (the light) toward the street
            lo.visible_camera = False
            lo.visible_glossy = False
    # the last house's wall lantern, its panes lit, its light on the pavement and the parapet
    hz = 2.79
    lan = B.piece('env_wall_lantern_arm', 'east_lantern', (s(LANTERN[0]), LANTERN[1], hz - 0.18), 0, 0.9)
    made.append(lan)
    gl = B.glow_panes(lan, (0.0, -0.3, -0.6, 0.6, 0.3, 0.2), 'east_lantern_panes')
    if gl is not None:
        gl.data.materials.clear()
        gl.data.materials.append(B.mat_emit('east_lantern_glass', '#FFB860', 300.0))
        gl.visible_shadow = False
    p = lan.matrix_world @ Vector((0.24, -0.12, -0.12)) * 1.0
    ld = bpy.data.lights.new('east_lantern_light', 'POINT')
    ld.energy = 4 * math.pi * 1500.0
    ld.color = srgb('#FFA94D')
    ld.shadow_soft_size = 0.04
    lo = bpy.data.objects.new('east_lantern_light', ld)
    bpy.context.scene.collection.objects.link(lo)
    lo.location = p
    if not camera_seen:
        for o in made:
            o.visible_camera = False
        if gl is not None:
            gl.visible_camera = False
    return made


# ------------------------------------------------------------------------------------------------
# cameras
# ------------------------------------------------------------------------------------------------
def view_tans():
    D = VIEW_Z + CAM_D
    x0, x1, y0, y1 = VIEW
    return (x0 - CAM_X) / D, (x1 - CAM_X) / D, (y0 - CAM_Y) / D, (y1 - CAM_Y) / D


def set_view(sc, ppm):
    from .build import S2B
    cam = sc.camera
    cd = cam.data
    sc.render.use_border = False
    sc.render.use_crop_to_border = False
    cd.dof.use_dof = False
    cd.type = 'PERSP'
    cd.sensor_fit = 'HORIZONTAL'
    cd.sensor_width = 36.0
    u0, u1, t0, t1 = view_tans()
    half = (u1 - u0) / 2
    cd.lens = 18.0 / half
    cd.shift_x = (u0 + u1) / 2 / (2 * half)
    cd.shift_y = (t0 + t1) / 2 / (2 * half)
    cam.location = S2B((s(CAM_X), CAM_Y, -CAM_D))
    cam.rotation_euler = (math.radians(90), 0, 0)
    cd.clip_start, cd.clip_end = 0.3, 9000.0
    x0, x1, y0, y1 = VIEW
    sc.render.resolution_x = int(round((x1 - x0) * ppm))
    sc.render.resolution_y = int(round((y1 - y0) * ppm))
    sc.render.resolution_percentage = 100


def render_parts(parts, ppm, view_ppm, samples, test=False, bare=False):
    import bpy
    from . import backdrop as BD
    os.makedirs(EXR, exist_ok=True)
    t0 = time.time()
    sc = build(samples, bare)
    kinds = BD.classify(bpy)
    for n, k in list(kinds.items()):                       # the valley's own objects belong to the view only
        if n.startswith(('east_valley', 'east_far_', 'east_tower', 'east_cyp_', 'east_win_', 'east_olv_')):
            kinds[n] = 'far'
    sc.cycles.samples = C.samples(samples)
    print('[east] built in %.0f s' % (time.time() - t0), flush=True)
    BD.SX = (s(RENDER_GX[0]), s(RENDER_GX[1]))
    for p in parts:
        t1 = time.time()
        if p == 'view':
            BD.set_part(bpy, 'far', 64, kinds)        # the far kinds only; the camera is set again below
            hill = bpy.data.objects.get('hill')       # the town's hill stands west of the street's end: not in view
            if hill is not None:
                hill.visible_camera = False
            set_view(sc, view_ppm)
        else:
            BD.set_part(bpy, p, ppm, kinds)
        sc.render.filepath = os.path.join(EXR, ('test_' if test else '') + p + '.exr')
        print('[east] rendering %s %dx%d, %d spp' % (p, sc.render.resolution_x, sc.render.resolution_y, sc.cycles.samples), flush=True)
        bpy.ops.render.render(write_still=True)
        print('[east] %s rendered in %.0f s' % (p, time.time() - t1), flush=True)


# ------------------------------------------------------------------------------------------------
# grading (numpy only)
# ------------------------------------------------------------------------------------------------
def view_lights():
    """post.grade's dusk settings for the view: the frame-relative pieces (the painted sky's left/right colours and
    its horizon row, the clouds' band) moved from the round-3 frame (tan x -0.389..0.389, y -0.138..0.300) to this
    camera's rectangle, so the sky stands where it stands in the round-3 frame for the same directions; vignette,
    lane darkening and plume off (as backdrop.far_lights)."""
    from . import post as P
    from .render import LIGHTS
    Lx = json.loads(json.dumps(LIGHTS['gurup']))
    u0, u1, t0, t1 = view_tans()
    r3_top, r3_h, r3_w = 0.300, 0.438, 0.389

    def v_of(v_r3):
        return (t1 - (r3_top - v_r3 * r3_h)) / (t1 - t0)
    sp = Lx['sky_paint']
    sp['horizon_v'] = v_of(LIGHTS['gurup']['sky_paint']['horizon_v'])
    Lx['clouds']['y'] = v_of(LIGHTS['gurup']['clouds']['y'])
    Lx['clouds']['half'] = LIGHTS['gurup']['clouds']['half'] * r3_h / (t1 - t0)
    a = (u0 + r3_w) / (2 * r3_w)
    b = (u1 + r3_w) / (2 * r3_w)

    def hexof(lin3):
        v = np.clip(P.to_srgb(np.clip(np.asarray(lin3, np.float32), 0, None)), 0, 1)
        return '#%02X%02X%02X' % tuple(int(round(c * 255)) for c in v)
    for lo, hi in (('low_left', 'low_right'), ('top_left', 'top_right')):
        L0, L1 = P.lin(LIGHTS['gurup']['sky_paint'][lo]), P.lin(LIGHTS['gurup']['sky_paint'][hi])
        sp[lo], sp[hi] = hexof(L0 + (L1 - L0) * a), hexof(L0 + (L1 - L0) * b)
    if sp.get('pale'):
        x0, x1 = sp['pale']['x']
        sp['pale']['x'] = ((x0 - a) / (b - a), (x1 - a) / (b - a))
        v0, v1 = sp['pale']['v']
        sp['pale']['v'] = (v_of(v0), v_of(v1))
    Lx['vignette'] = 0.0
    Lx['lane'] = None
    Lx['plume'] = None
    # round 2: a little less aerial haze than the far card (the fields and the range must hold some form: "one flat
    # pink gradient"); still lighter with distance, still toward the sky's low colour
    Lx['haze'] = dict(Lx['haze'], far=0.44, mountain=0.4)
    return Lx


def display_of(scene_rgb, Lx):
    """post.grade's step 6 (exposure, ACES-like curve, contrast, saturation, split tone) without bloom, vignette
    or grain: the display colour post.grade gives a scene radiance."""
    from . import post as P
    y = P.aces(scene_rgb * Lx['exposure'])
    G = Lx['grade']
    y = np.clip((y - 0.18) * G['contrast'] + 0.18, 0, 1)
    lum = (y * np.array([0.2126, 0.7152, 0.0722])).sum(-1, keepdims=True)
    y = lum + (y - lum) * G['sat']
    sh = np.clip(1 - lum / 0.25, 0, 1)
    hi = np.clip((lum - 0.6) / 0.4, 0, 1)
    y = y * (1 - G['shadow_amt'] * sh) + P.lin(G['shadow']) * G['shadow_amt'] * sh * 0.6
    y = y * (1 - G['high_amt'] * hi) + P.lin(G['high']) * G['high_amt'] * hi
    return P.to_srgb(y)


def deep_air(exr, jpg, Lx):
    """The land (object index LAND_INDEX) of the graded view taken by depth toward the painted sky's colour just
    above the horizon, column by column (DEEP_AIR: 0 at d0, amt at d1, log in between)."""
    from PIL import Image
    from scipy.ndimage import gaussian_filter
    from . import post as P
    rgb, alpha, depth, idx = P.load(exr, index=True)
    h, w = depth.shape
    img = np.asarray(Image.open(jpg).convert('RGB'), np.float32) / 255.0
    sky = display_of(P.paint_sky(h, w, Lx), Lx)
    row = int(Lx['sky_paint']['horizon_v'] * h)
    band = sky[max(0, row - max(2, h // 60)):max(1, row)].mean(0)            # (w, 3): just above the horizon
    m = gaussian_filter((np.abs(idx - LAND_INDEX) < 0.5).astype(np.float32), 1.0 * w / 1920.0) * np.clip(alpha, 0, 1)
    A = DEEP_AIR
    t = np.clip(np.log(np.maximum(depth, A['d0']) / A['d0']) / np.log(A['d1'] / A['d0']), 0, 1)
    k = (m * A['amt'] * t)[..., None]
    shade = 1.0 - (m * A['near_dark'] * (1.0 - t))[..., None]           # the near valley lies in its own shadow
    # round 2 (the jury: "one flat pink gradient haze"): the land's own structure as a painter puts it in -- terraces
    # and field strips as bands along the contours (log depth), their edges wandering across the view, a dark hedge
    # line at some of them; strongest in the middle distance, gone in the far haze and in the near shadow
    xs = np.arange(w, dtype=np.float64)[None, :] / w
    ld = np.log(np.maximum(depth, 1.0)).astype(np.float64)
    rng = np.random.default_rng(29)
    wob = gaussian_filter(rng.normal(0, 1, w), w / 40.0)
    wob = (wob / (np.abs(wob).max() + 1e-6))[None, :]
    ph = ld * 12.0 + 1.6 * wob + 0.9 * np.sin(xs * 7.0)
    strip = 0.5 + 0.5 * np.sin(ph)
    tone = gaussian_filter(rng.normal(0, 1, (8, 24)), 1.0)
    from PIL import Image as _I
    tone = np.asarray(_I.fromarray(tone.astype(np.float32)).resize((w, h), _I.BILINEAR), np.float64)
    hedge = np.clip(1.0 - np.abs(np.sin(ph * 0.5)) / 0.06, 0, 1) * (tone > 0.2)
    mid = np.clip(1.0 - np.abs(np.log(np.maximum(depth, 1.0) / 1100.0)) / 1.2, 0, 1) * m
    mod = 1.0 + mid * (0.3 * (strip - 0.5) * 2.0 + 0.1 * np.clip(tone, -1.5, 1.5) - 0.38 * hedge)
    img = img * mod[..., None].astype(np.float32)
    out = img * shade * (1 - k) + band[None] * k
    Image.fromarray((np.clip(out, 0, 1) * 255 + 0.5).astype(np.uint8)).save(jpg, quality=92)


# the street's own tile as the cards were made from it (pipeline/backdrop/gurup/, verified in the engine; it differs
# from previews/street/backdrop/ by 1/255 in 5898 band pixels): read from the commit that holds it, so assembling
# again never blends a blend (the working copy's file is the amended one once cozykit.cards has appended east.json)
OLD_FRONT3 = ('baa6a6b', 'pipeline/backdrop/gurup/layer_front_3.png')
FRONT3_GX = (69.75, 92.0)


def old_front3():
    import io
    import subprocess
    from PIL import Image
    raw = subprocess.check_output(['git', '-C', os.path.join(C.PIPE, '..'), 'show', '%s:%s' % OLD_FRONT3])
    return np.asarray(Image.open(io.BytesIO(raw)), np.float32) / 255.0


def match_seam(S, old, c_new, c_old, ppm):
    """Round 2: the seam at REPLACE_W against layer_front_3.png (the same world, but the new render carries the lit
    rooms, the terrace house and the house's shading). Per row, the ratio of the old tile to the new render over
    the half metre west of the seam (both graded, both opaque there), smoothed, applied at the seam and faded out
    over SEAM_FADE m, so nothing steps where the crossfade runs. c_new / c_old: the seam's column in each."""
    from scipy.ndimage import gaussian_filter1d
    n = int(round(0.5 * ppm))
    o = old[:, c_old - n:c_old]
    nw = S[:, c_new - n:c_new]
    ok = (o[..., 3] > 0.5) & (nw[..., 3] > 0.5)
    lo = (o[..., :3].mean(-1) * ok).sum(1)
    ln = (nw[..., :3].mean(-1) * ok).sum(1)
    cnt = ok.sum(1)
    r = np.where((cnt > n // 4) & (ln > 1e-3), lo / np.maximum(ln, 1e-3), 1.0)
    r = np.clip(gaussian_filter1d(r, 0.08 * ppm), 0.6, 1.6)
    w = np.clip(1.0 - (np.arange(S.shape[1] - c_new) / (SEAM_FADE * ppm)), 0, 1)
    out = S.copy()
    out[:, c_new:, :3] = S[:, c_new:, :3] * (1.0 + (r[:, None, None] - 1.0) * w[None, :, None])
    print('[east] seam at x %g: row gain %.2f..%.2f (median %.2f), faded over %.1f m' % (
        REPLACE_W[0], r.min(), r.max(), float(np.median(r)), SEAM_FADE), flush=True)
    return np.clip(out, 0, 1)


def assemble(ppm, view_ppm, test=False):
    """layer_front_3.png amended (its own pixels to REPLACE_W[0], a crossfade over REPLACE_W, the new render beyond),
    layer_front_4.png (x 92..112) and layer_view_1.jpg, east.json listing all three (append_from replaces a tile of the
    same file name in place: its card id stays)."""
    from PIL import Image
    from . import post as P
    from . import backdrop as BD
    from .render import LIGHTS
    Lx = LIGHTS['gurup']
    pre = 'test_' if test else ''
    os.makedirs(OUT, exist_ok=True)
    rgb, al, _ = P.load(os.path.join(EXR, pre + 'front.exr'))
    fs, fa = BD.grade_card(rgb, al, Lx, ppm)
    rb, ab, _ = P.load(os.path.join(EXR, pre + 'band.exr'))
    bs, ba = BD.grade_card(rb, ab, Lx, ppm, band=True)
    S = np.concatenate([fs, bs], 0)
    A = np.concatenate([fa, np.ones_like(ba)], 0)
    g = np.random.default_rng(31).normal(0, 0.012, S.shape[:2]).astype(np.float32)
    S = np.clip(S + g[..., None], 0, 1)
    rgba = np.concatenate([S, A[..., None]], -1)
    c92 = int(round((TILE_GX[0] - RENDER_GX[0]) * ppm))
    files = []
    if not test:
        old = old_front3()
        if old.shape[0] != rgba.shape[0]:
            raise SystemExit('layer_front_3.png has %d rows, the render %d' % (old.shape[0], rgba.shape[0]))
        cs_new = int(round((REPLACE_W[0] - RENDER_GX[0]) * ppm))
        cs_old = int(round((REPLACE_W[0] - FRONT3_GX[0]) * ppm))
        rgba = match_seam(rgba, old, cs_new, cs_old, ppm)
        # the new render's columns for x 69.75..92 (it starts at RENDER_GX[0]: west of that the old tile only)
        c_from = int(round((RENDER_GX[0] - FRONT3_GX[0]) * ppm))
        new3 = old.copy()
        new3[:, c_from:] = rgba[:, :c92]
        wgt = np.zeros(old.shape[1], np.float32)            # weight of the NEW render per column
        b0 = int(round((REPLACE_W[0] - FRONT3_GX[0]) * ppm))
        b1 = int(round((REPLACE_W[1] - FRONT3_GX[0]) * ppm))
        wgt[b0:b1] = np.linspace(0.0, 1.0, b1 - b0)
        wgt[b1:] = 1.0
        out3 = old * (1 - wgt[None, :, None]) + new3 * wgt[None, :, None]
        Image.fromarray((np.clip(out3, 0, 1) * 255 + 0.5).astype(np.uint8), 'RGBA').save(os.path.join(OUT, 'layer_front_3.png'))
        files.append(dict(file='layer_front_3.png', layer='front', rect=[FRONT3_GX[0], FRONT3_GX[1], -Y_BAND, Y_TOP], z=2.5,
                          ppm=ppm, px=[int(old.shape[1]), int(old.shape[0])],
                          how="the street's tile (backdrop.py) to x %g, a crossfade to x %g, beyond: the east end's render "
                              "(previz/street/east.py round 2: the same world with the row's rooms lit, a house on the upper "
                              "terrace, the terrace wall's coping), graded with backdrop.grade_card" % REPLACE_W))
    Image.fromarray((rgba * 255 + 0.5).astype(np.uint8), 'RGBA').save(os.path.join(OUT, pre + 'front_render.png'))
    Image.fromarray((rgba[:, c92:] * 255 + 0.5).astype(np.uint8), 'RGBA').save(os.path.join(OUT, pre + 'layer_front_4.png'))
    view_jpg = os.path.join(OUT, pre + 'layer_view_1.jpg')
    Lv = view_lights()
    P.grade(os.path.join(EXR, pre + 'view.exr'), view_jpg, 'gurup', Lv, {})
    deep_air(os.path.join(EXR, pre + 'view.exr'), view_jpg, Lv)
    vw = Image.open(view_jpg)
    x0, x1, y0, y1 = VIEW
    tiles = files + [
        dict(file=pre + 'layer_front_4.png', layer='front', rect=[TILE_GX[0], TILE_GX[1], -Y_BAND, Y_TOP], z=2.5, ppm=ppm,
             px=[rgba.shape[1] - c92, rgba.shape[0]],
             how='the row\'s end (previz/street/east.py): Blender Cycles, orthographic camera looking north as '
                 'backdrop.py front + band, round-3 dusk light, %s; alpha = geometry; graded with backdrop.grade_card; '
                 'one render with layer_front_3.png\'s new part (no seam at x %g)' % ('test' if test else '64 spp + OIDN', SEAM)),
        dict(file=pre + 'layer_view_1.jpg', layer='far', rect=[x0, x1, y0, y1], z=VIEW_Z, ppm=view_ppm, px=list(vw.size),
             how='the view beyond the parapet (previz/street/east.py): Blender Cycles, the game camera at its rest '
                 'over the vault gap (x %g, y %.2f, %g m before the lane, level) through this rectangle of the plane '
                 'z %g; only what stands beyond z 12 (the land falling to the valley, the far quarter, the mountains); '
                 'sky, haze and grade by post.grade (view_lights)' % (CAM_X, CAM_Y, CAM_D, VIEW_Z))]
    meta = dict(about='Sunturn street backdrop, the east end (feel lab pass S stage 2a): tiles to append to '
                      'pipeline/backdrop/gurup/backdrop.json (a tile of the same file name replaces the one there, in place). '
                      'Metres: +X right, +Y up, z behind the play lane.',
                game_x_minus_scene_x=OFFSET, tiles=tiles)
    with open(os.path.join(OUT, pre + 'east.json'), 'w', encoding='utf-8', newline='\n') as f:
        json.dump(meta, f, indent=1, ensure_ascii=False)
        f.write('\n')
    print('[east] assembled: front_3 amended %s, front_4 %dx%d, view %dx%d' % (
        'yes' if files else 'no (test)', rgba.shape[1] - c92, rgba.shape[0], vw.size[0], vw.size[1]), flush=True)


def main():
    argv = sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else sys.argv[1:]
    ap = argparse.ArgumentParser()
    ap.add_argument('--part', default=None, help='front | band | view (comma list in one process)')
    ap.add_argument('--ppm', type=int, default=100)
    ap.add_argument('--view-ppm', type=int, default=VIEW_PPM)
    ap.add_argument('--samples', type=int, default=64)
    ap.add_argument('--assemble', action='store_true')
    ap.add_argument('--test', action='store_true', help='front,band,view small (20 px/m, 16 spp) + assemble')
    ap.add_argument('--bare', action='store_true', help='test only: without the east additions')
    ap.add_argument('--test-parts', default='front,band,view')
    ap.add_argument('--test-ppm', type=int, default=20)
    a = ap.parse_args(argv)
    if a.test:
        render_parts(a.test_parts.split(','), a.test_ppm, a.test_ppm, 16 if a.samples == 64 else a.samples, test=True, bare=a.bare)
        if a.test_parts == 'front,band,view':
            assemble(a.test_ppm, a.test_ppm, test=True)
        return
    if a.part:
        render_parts(a.part.split(','), a.ppm, a.view_ppm, a.samples)
    if a.assemble:
        assemble(a.ppm, a.view_ppm)


if __name__ == '__main__':
    main()
