"""SUNTURN style C - environment assets for the 'Yol Kenari' diorama (Cappadocia roadside).

Each make_* function builds ONE mesh object (one asset id) via kit.Asset and returns it.
Blender space: +X right, +Y depth (away from camera), +Z up, fronts face -Y. Origin on the ground.
"""
import math
import random
from mathutils import Vector, Matrix
import bmesh

import kit as K
import texgen as T

PAL = dict(
    leaf_rows=[['#27463a', '#2f5138', '#2a4140'],
               ['#43693a', '#4f7638', '#3d6540'],
               ['#678c3f', '#759845', '#5d8744'],
               ['#9fb555', '#b4bf62', '#8fae4e']],
    leaf_core='#2b4530',
    kraft='#8d6a48',
    stone='#e2c9a2', mortar='#cdb796',
    terracotta='#c3613b',
    wood='#9a6b43', wood_dark='#6e4a33',
    rock_peach='#e6b08c', rock_lav='#b9a2b6', rock_cap='#8e7f86',
    moss='#6f7e3c',
    iron='#3b3436',
    clay='#c87a4f', clay_dark='#a35e3f', glaze_teal='#4f8f8c',
)

# ------------------------------------------------------------------ foliage


def _fib_sphere(n, seed):
    r = random.Random(seed)
    pts = []
    ga = math.pi * (3 - math.sqrt(5))
    for i in range(n):
        z = 1 - 2 * (i + 0.5) / n
        rad = math.sqrt(1 - z * z)
        th = ga * i + r.uniform(-0.3, 0.3)
        pts.append(Vector((rad * math.cos(th), rad * math.sin(th), z)))
    return pts


def foliage_blob(asset, puffs, cards_per_m2=34, card_size=(0.5, 0.75), core_col=PAL['leaf_core'],
                 seed=0, light_dir=Vector((-0.5, -0.4, 0.8)), core_seg=(10, 7), flowers_row=None):
    """Felt-wool core lumps covered with cut-paper leaf-cluster cards.
    puffs: list of (x, y, z, r). Card colour row follows height + light side (painted light)."""
    rnd = random.Random(seed)
    sw = asset.swatch('leafcore', lambda h, w: T.felt(h, w, core_col, seed + 1, fibre=0.25), 128)
    zs = [p[2] for p in puffs]
    zmin, zmax = min(p[2] - p[3] for p in puffs), max(p[2] + p[3] for p in puffs)
    ld = light_dir.normalized()
    cards = []
    for i, (x, y, z, r) in enumerate(puffs):
        core = K.sphere(r * 0.86, core_seg[0], core_seg[1])
        K.wonk(core, amp=r * 0.12, scale=r * 0.7, seed=seed + i)
        asset.add(core, sw, 'cyl', at=K.M((x, y, z)))
        n = max(10, int(cards_per_m2 * 4 * math.pi * r * r * 0.82))
        for d in _fib_sphere(n, seed * 101 + i):
            if d.z < -0.55 and rnd.random() < 0.6:
                continue
            p = Vector((x, y, z)) + d * r * rnd.uniform(0.88, 1.04)
            hidden = False
            for j, (x2, y2, z2, r2) in enumerate(puffs):
                if j != i and (p - Vector((x2, y2, z2))).length < r2 * 0.8:
                    hidden = True
                    break
            if hidden:
                continue
            nrm = (d + Vector((rnd.uniform(-.45, .45), rnd.uniform(-.45, .45), rnd.uniform(-.2, .5)))).normalized()
            hgt = (p.z - zmin) / max(zmax - zmin, 1e-3)
            lit = d.dot(ld)
            val = 0.55 * hgt + 0.45 * (lit * 0.5 + 0.5) + rnd.uniform(-0.18, 0.18)
            row = max(0, min(3, int(val * 4)))
            col = rnd.randrange(4)
            if flowers_row is not None and col == 3 and row < 2:
                col = rnd.randrange(3)
            s = rnd.uniform(*card_size) * (0.75 + 0.25 * min(r, 1.4))
            cards.append((p, nrm, s, rnd.uniform(0, 360), (row, col)))
    asset.cards(cards)
    return len(cards)


def make_tree(name='kap_tree_paper_a', height=6.0, seed=3, puffs=None, leaf_img=None, trunk_lean=0.0):
    a = K.Asset(name, tex=512, rough=0.85, sheen=0.25, seed=seed)
    leaf_img = leaf_img or K.leaf_atlas('leaf_round', PAL['leaf_rows'], seed=11)
    a.slot('foliage', K.mat_foliage(name + '_foliage', leaf_img))
    s = height / 6.0
    if puffs is None:
        puffs = [(0.0, 0.05, 4.45, 1.3), (-1.3, 0.15, 3.85, 0.98), (1.35, -0.05, 3.95, 1.0),
                 (-0.62, -0.18, 5.2, 0.92), (0.74, 0.12, 5.25, 0.86), (0.05, 0.32, 5.68, 0.62),
                 (-2.0, 0.25, 3.35, 0.58), (2.0, 0.05, 3.4, 0.55), (0.3, -0.55, 3.7, 0.72),
                 (-0.9, -0.5, 4.5, 0.66)]
    puffs = [(x * s, y * s, z * s, r * s) for (x, y, z, r) in puffs]
    kr = a.swatch('kraft', lambda h, w: T.grade_vertical(T.kraft(h, w, PAL['kraft'], seed), dark=0.7, light=1.1, dirt=0.35), 256, 512)
    # trunk: S-curve with root flare, then branches to puff centres
    tr = [(0, 0, 0), (0.04, 0.0, 0.6), (0.1 + trunk_lean, 0.02, 1.4), (0.02 + trunk_lean, 0, 2.2), (-0.06 + trunk_lean, 0.02, 2.9)]
    tr = [(x * s, y * s, z * s) for (x, y, z) in tr]
    a.add(K.tube(tr, [0.42 * s, 0.3 * s, 0.26 * s, 0.22 * s, 0.18 * s], seg=10), kr, 'own')
    rnd = random.Random(seed)
    for ang in (20, 110, 200, 290):
        A = math.radians(ang + rnd.uniform(-20, 20))
        d = Vector((math.cos(A), math.sin(A), 0))
        pts = [Vector((0, 0, 0.45 * s)) + d * 0.05, Vector((0, 0, 0.14 * s)) + d * 0.42 * s, Vector((0, 0, -0.02)) + d * 0.78 * s]
        a.add(K.tube(pts, [0.16 * s, 0.1 * s, 0.04 * s], seg=6), kr, 'own')
    top = Vector(tr[-1])
    for (x, y, z, r) in sorted(puffs, key=lambda p: -p[3])[:7]:
        tgt = Vector((x, y, z - r * 0.25))
        mid = top.lerp(tgt, 0.5) + Vector((0, 0, 0.25 * s))
        a.add(K.tube([top - Vector((0, 0, 0.3 * s)), mid, tgt], [0.12 * s, 0.075 * s, 0.03 * s], seg=6), kr, 'own')
    n = foliage_blob(a, puffs, seed=seed, cards_per_m2=21, card_size=(0.62, 0.92))
    obj = a.build()
    obj['cards'] = n
    return obj


def make_bush(name='kap_bush_a', r=0.75, seed=5, flowers=True, leaf_img=None):
    a = K.Asset(name, tex=256, rough=0.85, sheen=0.25, seed=seed)
    if leaf_img is None:
        leaf_img = K.leaf_atlas('leaf_bush', PAL['leaf_rows'], seed=23, shape='long', flowers=2 if flowers else 0)
    a.slot('foliage', K.mat_foliage(name + '_foliage', leaf_img))
    rnd = random.Random(seed)
    puffs = [(0, 0, r * 0.75, r), (-r * 0.85, 0.1, r * 0.55, r * 0.72), (r * 0.8, -0.05, r * 0.5, r * 0.68),
             (r * 0.2, 0.15, r * 1.25, r * 0.62)]
    foliage_blob(a, puffs, seed=seed, cards_per_m2=40, card_size=(0.38, 0.55), core_seg=(8, 6))
    return a.build()

# ------------------------------------------------------------------ rocks


def make_boulder(name='kap_boulder_moss_a', size=1.3, seed=7):
    a = K.Asset(name, tex=512, rough=0.9, sheen=0.0, seed=seed)
    sw = a.swatch('pm', lambda h, w: T.grade_vertical(
        T.papier_mache(h, w, '#c9b09a', seed, moss=PAL['moss'], moss_amount=0.32), dark=0.6, light=1.08, dirt=0.4), 512)
    bm = K.ico(size * 0.5, 3, scale=(1.25, 0.95, 0.72))
    K.wonk(bm, amp=size * 0.12, scale=size * 0.45, seed=seed)
    # flatten the base onto the ground, slightly faceted like paper strips over a form
    for v in bm.verts:
        if v.co.z < -size * 0.12:
            v.co.z = -size * 0.12 + (v.co.z + size * 0.12) * 0.2
    bm.normal_update()
    a.add(bm, sw, 'box', at=K.M((0, 0, size * 0.25)), sharp=50)
    # a smaller companion stone
    bm = K.ico(size * 0.2, 2, scale=(1.2, 1, 0.75))
    K.wonk(bm, amp=0.04, scale=0.3, seed=seed + 1)
    a.add(bm, sw, 'box', at=K.M((size * 0.72, -size * 0.2, size * 0.08)), sharp=50)
    return a.build()


def make_fairy_chimney(name='kap_fairy_chimney_a', height=7.5, seed=9, door=True):
    """Papier-mache cone with a darker basalt cap, a carved painted door and a tiny window."""
    a = K.Asset(name, tex=1024, rough=0.92, seed=seed)
    body = a.swatch('body', lambda h, w: T.grade_vertical(
        T.papier_mache(h, w, PAL['rock_peach'], seed, strips=220), dark=0.66, light=1.06, dirt=0.3), 512, 1024)
    cap = a.swatch('cap', lambda h, w: T.grade_vertical(T.papier_mache(h, w, PAL['rock_cap'], seed + 1), dark=0.7, light=1.1), 256)
    dk = a.swatch('dark', lambda h, w: T.flat(h, w, '#3d2a2e', seed), 32)
    dw = a.swatch('door', lambda h, w: T.grade_vertical(T.wood(h, w, '#3f7f8e', seed, planks=3), dark=0.75), 128)
    fr = a.swatch('frame', lambda h, w: T.paper(h, w, '#f0e2c6', seed), 64)
    H = height
    prof = [(1.75, 0), (1.62, 0.08 * H), (1.38, 0.25 * H), (1.08, 0.45 * H), (0.78, 0.62 * H), (0.58, 0.76 * H),
            (0.46, 0.84 * H), (0.42, 0.86 * H)]
    bm = K.lathe(prof, seg=24)
    # horizontal strata ridges: push alternate rings
    for v in bm.verts:
        ring = round(v.co.z / H * 7)
        v.co.x *= 1 + 0.035 * math.sin(v.co.z * 2.2)
        v.co.y *= 1 + 0.035 * math.sin(v.co.z * 2.2)
    K.wonk(bm, amp=0.14, scale=1.2, seed=seed, lean=(0.03, 0))
    a.add(bm, body, 'cyl', sharp=60)
    capbm = K.lathe([(0.35, 0), (0.95, 0.05), (1.05, 0.22), (0.92, 0.42), (0.55, 0.62), (0.15, 0.72)], seg=20)
    K.wonk(capbm, amp=0.08, scale=0.6, seed=seed + 2)
    a.add(capbm, cap, 'cyl', at=K.M((0.03 * H, 0, 0.845 * H), (0, -6, 0)), sharp=60)
    if door:
        # carved arch door: dark recess + painted wooden door + cream frame
        r0 = 1.5  # radius of the body near the base front
        arch = [(-0.45, 0)] + [(-0.45 + 0.9 * (0.5 - 0.5 * math.cos(t / 10 * math.pi)), 1.45 + 0.45 * math.sin(t / 10 * math.pi)) for t in range(11)] + [(0.45, 0)]
        a.add(K.extrude_poly([(x * 1.18, z * 1.08) for x, z in arch], 0.12, bevel=0.03), fr, 'front', at=K.M((0, -r0 - 0.06, 0.02)))
        a.add(K.extrude_poly(arch, 0.12, bevel=0.025), dw, 'front', at=K.M((0, -r0 - 0.1, 0.02)))
        a.add(K.sphere(0.05, 8, 6), dk, 'box', at=K.M((0.28, -r0 - 0.14, 0.95)))
        # tiny window high up
        wr = 0.82
        a.add(K.extrude_poly([(-0.24, 0), (0.24, 0), (0.24, 0.3), (0, 0.46), (-0.24, 0.3)], 0.1, bevel=0.03), fr, 'front',
              at=K.M((0.05, -wr - 0.12, 0.58 * H)))
        a.add(K.extrude_poly([(-0.15, 0.05), (0.15, 0.05), (0.15, 0.27), (0, 0.37), (-0.15, 0.27)], 0.1, bevel=0.0), dk, 'front',
              at=K.M((0.05, -wr - 0.15, 0.58 * H)))
    return a.build()

# ------------------------------------------------------------------ cottage


def _strip_tiles(h, w, seed):
    return T.roof_tiles(h, w, PAL['terracotta'], seed, cols=18, rows=1)


def make_cottage(name='kap_cottage_a', seed=13, window_mat=None, leaf_img=None):
    """Chunky stone cottage ~4.5 m wide, ridge ~3.9 m, terracotta roof, squat chimney, painted door,
    shuttered glowing window, a climbing vine. Slots: opaque, emit_window, foliage."""
    a = K.Asset(name, tex=1024, rough=0.86, sheen=0.0, seed=seed)
    W, D, Hw = 4.3, 3.0, 2.55
    wall = a.swatch('wall', lambda h, w: T.grade_vertical(T.stone_wall(h, w, PAL['stone'], PAL['mortar'], seed, rows=9),
                                                          dark=0.68, light=1.08, dirt=0.4), 512, 512)
    plinth = a.swatch('plinth', lambda h, w: T.grade_vertical(T.stone_wall(h, w, '#bfa88d', '#a99579', seed + 1, rows=2), dark=0.6, light=1.0, dirt=0.5), 256, 64)
    quoin = a.swatch('quoin', lambda h, w: T.grade_vertical(T.papier_mache(h, w, '#efdcbc', seed, strips=30), dark=0.85, light=1.05), 64)
    cream = a.swatch('cream', lambda h, w: T.stitches(T.grade_vertical(T.wood(h, w, '#efe0c0', seed + 2, rings=8), dark=0.82, light=1.05), '#b89b76', sides='lr', width=1), 64, 128)
    door = a.swatch('door', lambda h, w: T.grade_vertical(T.wood(h, w, '#3c8090', seed + 3, planks=4), dark=0.72, light=1.08, dirt=0.3), 128, 256)
    shut = a.swatch('shutter', lambda h, w: T.grade_vertical(T.wood(h, w, '#d48a3a', seed + 4, planks=3), dark=0.75, light=1.08), 128, 128)
    iron = a.swatch('iron', lambda h, w: T.flat(h, w, PAL['iron'], seed), 32)
    tiles = a.swatch('tiles', lambda h, w: _strip_tiles(h, w, seed), 512, 48)
    ridge = a.swatch('ridge', lambda h, w: T.grade_vertical(T.flat(h, w, '#a8513a', seed, 0.1), dark=0.8, light=1.1), 128, 32)
    slab = a.swatch('slab', lambda h, w: T.flat(h, w, '#6e3f30', seed), 32)
    stone_dk = a.swatch('stonedk', lambda h, w: T.grade_vertical(T.stone_wall(h, w, '#cdb28f', '#b49c7e', seed + 5, rows=3), dark=0.7), 128)
    kraft = a.swatch('kraft', lambda h, w: T.kraft(h, w, '#6d5a37', seed), 64, 128)
    glass_slot = a.slot('emit_window', window_mat or K.mat_emit(name + '_emit_window', (1.0, 0.62, 0.28), 6.0,
                                                               base=(0.95, 0.75, 0.45), vocab='emit_window'))
    leaf_img = leaf_img or K.leaf_atlas('leaf_round', PAL['leaf_rows'], seed=11)
    a.slot('foliage', K.mat_foliage(name + '_foliage', leaf_img))

    # body with gables (pentagon in YZ, extruded along X)
    pent = [(0, 0), (D, 0), (D, Hw), (D / 2, Hw + 1.22), (0, Hw)]
    bm = K.extrude_poly(pent, W, bevel=0.1, seg=2)          # poly in XZ, extruded +Y
    K.xform(bm, K.M((0, 0, 0), (0, 0, -90)))                 # x->-y : depth along +Y, width along X
    K.xform(bm, K.M((-W / 2, 0, 0)))
    # after rotation the extrusion runs along X: verify bbox and recentre
    xs = [v.co.x for v in bm.verts]; ys = [v.co.y for v in bm.verts]
    K.xform(bm, K.M((-(min(xs) + max(xs)) / 2, -min(ys), 0)))
    K.wonk(bm, amp=0.035, scale=0.9, seed=seed, lean=(0.012, 0))
    a.add(bm, wall, 'box', sharp=40)
    a.add(K.box(W + 0.24, D + 0.2, 0.34, bevel=0.08), plinth, 'box', at=K.M((0, D / 2, -0.02)))
    for sx in (-1, 1):
        for i in range(5):
            w_ = 0.42 if i % 2 == 0 else 0.3
            b = K.box(w_, 0.26, 0.4, bevel=0.06)
            K.wonk(b, 0.015, 0.3, seed + i)
            a.add(b, quoin, 'box', at=K.M((sx * (W / 2 - w_ / 2 + 0.06), -0.05, 0.38 + i * 0.44)))
    # door (right of centre)
    dx = 0.95
    a.add(K.box(1.25, 0.24, 2.12, bevel=0.06), cream, 'box', at=K.M((dx, -0.07, 0.3)))
    dbm = K.box(0.98, 0.12, 1.9, bevel=0.035)
    a.add(dbm, door, 'front', at=K.M((dx, -0.11, 0.32)))
    for zz in (0.62, 1.65):  # iron straps
        a.add(K.box(0.86, 0.04, 0.07, bevel=0.015), iron, 'box', at=K.M((dx + 0.02, -0.19, zz)))
    ring = K.lathe([(0.07, -0.012), (0.085, 0), (0.07, 0.012)], seg=12)
    K.xform(ring, K.M((0, 0, 0), (90, 0, 0)))
    for t_ in ring.verts:  # torus-ish ring: hollow look via a dark centre plate
        pass
    a.add(K.cyl(0.07, 0.07, 0.03, 12, 0.008), iron, 'box', at=K.M((dx - 0.3, -0.18, 1.18), (90, 0, 0)))
    tor = bmesh.new()
    bmesh.ops.create_circle(tor, segments=10, radius=0.09)
    tbm = K.tube([(0.09 * math.cos(t / 12 * 2 * math.pi), 0, -0.09 + 0.09 * math.sin(t / 12 * 2 * math.pi)) for t in range(13)],
                 [0.018] * 13, seg=6, cap=False)
    a.add(tbm, iron, 'own', at=K.M((dx - 0.3, -0.24, 1.12), (0, 0, 0)))
    a.add(K.box(1.4, 0.55, 0.16, bevel=0.05), stone_dk, 'box', at=K.M((dx, -0.32, 0.0)))   # step
    # window (left of centre) with frame, sill, muntins, glowing glass, open shutters
    wx, wz, ww, wh = -1.0, 1.02, 0.86, 0.9
    a.add(K.box(ww + 0.24, 0.22, wh + 0.24, bevel=0.05), cream, 'box', at=K.M((wx, -0.06, wz - 0.12)))
    g = K.box(ww - 0.02, 0.04, wh - 0.02, bevel=0.0)
    a.add(g, None, 'keep', mat='emit_window', at=K.M((wx, -0.15, wz - 0.01)), smooth=False)
    a.add(K.box(0.06, 0.06, wh, bevel=0.015), cream, 'box', at=K.M((wx, -0.19, wz)))
    a.add(K.box(ww, 0.06, 0.06, bevel=0.015), cream, 'box', at=K.M((wx, -0.19, wz + wh / 2 - 0.03)))
    a.add(K.box(ww + 0.46, 0.36, 0.12, bevel=0.04), cream, 'box', at=K.M((wx, -0.16, wz - 0.24)))
    for sx in (-1, 1):
        sh = K.box(ww / 2 + 0.02, 0.06, wh + 0.04, bevel=0.02)
        K.xform(sh, K.M((sx * (ww / 4 + 0.01), 0, 0)))
        hinge = (wx + sx * (ww / 2 + 0.12), -0.19, wz - 0.02)
        a.add(sh, shut, 'front', at=K.M(hinge, (0, 0, sx * -118)))
    # flower box under the window
    a.add(K.box(ww + 0.3, 0.26, 0.2, bevel=0.04), shut, 'box', at=K.M((wx, -0.3, wz - 0.4)))
    # roof: slabs + overlapping tile strips (front and back), ridge roll, eave shadow board
    pitch = math.degrees(math.atan2(1.22, D / 2))
    run = math.hypot(D / 2, 1.22) + 0.55
    over = 0.35
    for side in (-1, 1):
        ang = pitch if side < 0 else -pitch
        base_y = -over if side < 0 else D + over
        rot = K.M((0, 0, 0), (ang, 0, 0))
        # slab
        sl = K.box(W + 0.7, run, 0.14, bevel=0.04, base=False)
        K.xform(sl, K.M((0, -side * run / 2 * -1 if False else 0, 0)))
        cy = D / 2 + side * (run / 2 - 0.02) * math.cos(math.radians(pitch))
        cz = Hw + 1.22 + 0.08 - (run / 2) * math.sin(math.radians(pitch))
        a.add(sl, slab, 'box', at=K.M((0, cy, cz), (ang, 0, 0)))
        rows = 8
        for i in range(rows):
            t = (i + 0.5) / rows
            d = (t - 0.5) * run
            st = K.box(W + 0.72, run / rows + 0.1, 0.1, bevel=0.03, base=False)
            K.wonk(st, 0.012, 0.6, seed + i * 3 + (side > 0))
            yy = D / 2 + side * ((run / 2) * math.cos(math.radians(pitch)) + d * math.cos(math.radians(pitch)) * 1) * 0 \
                + side * (0.5 * run + d) * math.cos(math.radians(pitch)) - side * 0.0
            # place strips from ridge (i=0) to eave (i=rows-1)
            s_from_ridge = (i + 0.5) / rows * run
            yy = D / 2 + side * s_from_ridge * math.cos(math.radians(pitch))
            zz = Hw + 1.22 + 0.17 - s_from_ridge * math.sin(math.radians(pitch)) + 0.035 * (i % 2)
            a.add(st, tiles, 'top', at=K.M((0, yy, zz), (ang + side * -4, 0, 0)))
    rr = K.cyl(0.16, 0.16, W + 0.8, 12, 0.03)
    a.add(rr, ridge, 'cyl', at=K.M((-(W + 0.8) / 2, D / 2, Hw + 1.36), (0, 90, 0)))
    # chimney (squat, right side, on the back slope peeking over the ridge)
    ch = K.box(0.66, 0.62, 1.25, bevel=0.07)
    K.wonk(ch, 0.02, 0.4, seed + 9, taper=0.08)
    a.add(ch, stone_dk, 'box', at=K.M((1.3, D / 2 + 0.35, Hw + 0.85)))
    a.add(K.box(0.86, 0.8, 0.12, bevel=0.04), slab, 'box', at=K.M((1.3, D / 2 + 0.35, Hw + 2.1)))
    a.add(K.box(0.34, 0.3, 0.16, bevel=0.03), cream, 'box', at=K.M((1.3, D / 2 + 0.35, Hw + 2.2)))
    # vine: paper-wrapped wire stem with leaf clusters climbing the left of the door
    rnd = random.Random(seed)
    pts = [(-W / 2 + 0.45 + 0.15 * math.sin(i * 0.9), -0.16, 0.25 + i * 0.3) for i in range(9)]
    pts += [(-W / 2 + 0.6 + 0.35 * i, -0.16, 2.6 + 0.08 * math.sin(i)) for i in range(1, 7)]
    a.add(K.tube(pts, [0.035] * len(pts), seg=5), kraft, 'own')
    cards = []
    for p in pts[2:]:
        for k in range(2):
            c = Vector(p) + Vector((rnd.uniform(-0.25, 0.25), -0.08, rnd.uniform(-0.18, 0.18)))
            cards.append((c, Vector((rnd.uniform(-.3, .3), -1, rnd.uniform(-.1, .4))), rnd.uniform(0.38, 0.55),
                          rnd.uniform(0, 360), (rnd.choice([1, 2, 2, 3]), rnd.randrange(4))))
    a.cards(cards)
    obj = a.build()
    obj['socket_window'] = (wx, -0.3, wz + 0.4)
    return obj


def make_bench(name='kap_bench_a', seed=17):
    a = K.Asset(name, tex=256, rough=0.8, seed=seed)
    wd = a.swatch('wood', lambda h, w: T.grade_vertical(T.wood(h, w, PAL['wood'], seed, vertical=False), dark=0.75), 256, 64)
    lg = a.swatch('leg', lambda h, w: T.grade_vertical(T.wood(h, w, PAL['wood_dark'], seed + 1), dark=0.6, dirt=0.4), 64, 128)
    for i in range(2):
        b = K.box(1.5, 0.17, 0.07, bevel=0.025); K.wonk(b, 0.01, 0.5, seed + i)
        a.add(b, wd, 'box', at=K.M((0, -0.1 + i * 0.19, 0.44)))
    for sx in (-0.58, 0.58):
        for sy in (-0.12, 0.16):
            a.add(K.box(0.09, 0.09, 0.45, bevel=0.025), lg, 'box', at=K.M((sx, sy, 0), (0, sx * 4, 0)))
    a.add(K.box(1.5, 0.06, 0.17, bevel=0.025), wd, 'box', at=K.M((0, 0.27, 0.62), (-12, 0, 0)))
    for sx in (-0.58, 0.58):
        a.add(K.box(0.07, 0.07, 0.4, bevel=0.02), lg, 'box', at=K.M((sx, 0.24, 0.44), (-12, 0, 0)))
    return a.build()


def make_pot(name, profile, color, seed=21, glaze=None, band=None, plant=None, leaf_img=None, tex=256):
    """Lathe clay pot. glaze: colour for a glossy dipped top; band: painted cream band; plant: 'flowers'|'herb'."""
    a = K.Asset(name, tex=tex, rough=0.62 if glaze else 0.85, seed=seed)

    def paint(h, w):
        img = T.paper(h, w, color, seed, grain=0.07, fibres=0.02)
        n = T.fbm(h, w, seed + 5, scales=(w / 6,), weights=(1,))
        v = 1 - __import__('numpy').linspace(0, 1, h)[:, None]
        if glaze:
            gm = (v > 0.55 + 0.04 * n)
            gl = T.felt(h, w, glaze, seed + 1, fibre=0.03, mottle=0.18)
            img = __import__('numpy').where(gm[..., None], gl, img)
        if band:
            bm_ = (abs(v - band[0]) < 0.035)
            img = __import__('numpy').where(bm_[..., None], T.hexcol(band[1]) * (0.95 + 0.05 * n[..., None]), img)
            dots = (abs(v - band[0] - 0.09) < 0.03) & ((__import__('numpy').arange(w)[None, :] // 9) % 3 == 0)
            img = __import__('numpy').where(dots[..., None], T.hexcol(band[1]), img)
        return T.grade_vertical(img, dark=0.66, light=1.08, dirt=0.4)
    sw = a.swatch('pot', paint, 256)
    bm = K.lathe(profile, seg=20)
    K.wonk(bm, amp=0.012, scale=0.2, seed=seed)
    a.add(bm, sw, 'cyl', sharp=70)
    top_r, top_z = profile[-1]
    soil = a.swatch('soil', lambda h, w: T.felt(h, w, '#4a3426', seed + 2, fibre=0.3), 64)
    a.add(K.cyl(top_r * 0.82, top_r * 0.82, 0.03, 16), soil, 'cyl', at=K.M((0, 0, top_z - 0.08)))
    if plant:
        leaf_img = leaf_img or K.leaf_atlas('leaf_bush', PAL['leaf_rows'], seed=23, shape='long', flowers=2)
        a.slot('foliage', K.mat_foliage(name + '_foliage', leaf_img))
        rnd = random.Random(seed)
        cards = []
        for i in range(9 if plant == 'flowers' else 7):
            ang = rnd.uniform(0, 2 * math.pi)
            c = Vector((math.cos(ang) * top_r * 0.5, math.sin(ang) * top_r * 0.5, top_z + rnd.uniform(0.08, 0.3)))
            cards.append((c, Vector((math.cos(ang), math.sin(ang), 0.9)), rnd.uniform(0.3, 0.42), rnd.uniform(0, 360),
                          (rnd.choice([1, 2, 3]), 3 if (plant == 'flowers' and i % 2 == 0) else rnd.randrange(3))))
        a.cards(cards)
    return a.build()


def make_crate(name='cmn_crate_a', size=0.62, seed=25):
    a = K.Asset(name, tex=256, rough=0.85, seed=seed)
    wd = a.swatch('wood', lambda h, w: T.stitches(T.grade_vertical(T.wood(h, w, '#b08452', seed, vertical=False, planks=3), dark=0.7, dirt=0.35),
                                                   '#4b3a2c', sides='lr', dash=3, gap=40, width=3, alpha=0.8), 256)
    fr = a.swatch('frame', lambda h, w: T.grade_vertical(T.wood(h, w, '#8a5f3a', seed + 1), dark=0.7), 64, 128)
    s = size
    b = K.box(s * 0.96, s * 0.9, s * 0.86, bevel=0.03); K.wonk(b, 0.008, 0.3, seed)
    a.add(b, wd, 'box')
    for sx in (-1, 1):
        for sy in (-1, 1):
            a.add(K.box(0.08, 0.08, s * 0.9, bevel=0.02), fr, 'box', at=K.M((sx * s * 0.46, sy * s * 0.43, 0)))
    for z in (0.02, s * 0.8):
        a.add(K.box(s, 0.06, 0.08, bevel=0.02), fr, 'box', at=K.M((0, -s * 0.46, z)))
    return a.build()


def make_cat(name='kap_cat_sleeping', seed=27):
    """Curled sleeping ginger cat, needle-felt."""
    import numpy as np
    a = K.Asset(name, tex=256, rough=0.9, sheen=0.6, seed=seed)

    def tabby(h, w):
        img = T.felt(h, w, '#d98a45', seed, fibre=0.25)
        x = np.arange(w)[None, :] / w
        n = T.fbm(h, w, seed + 1, scales=(w / 8,), weights=(1,))
        st = (np.sin(x * 2 * np.pi * 7 + 3 * n) > 0.55)
        img = np.where(st[..., None], img * np.array([0.72, 0.6, 0.55]), img)
        return T.grade_vertical(img, dark=0.8, light=1.08, dirt=0.0)
    fur = a.swatch('fur', tabby, 256)
    cream = a.swatch('cream', lambda h, w: T.felt(h, w, '#f3e3c8', seed + 2, fibre=0.2), 64)
    dark = a.swatch('dark', lambda h, w: T.flat(h, w, '#3a2626', seed), 32)
    pink = a.swatch('pink', lambda h, w: T.felt(h, w, '#e79a8c', seed + 3, fibre=0.1), 32)
    body = K.sphere(0.2, 16, 10, scale=(1.25, 0.95, 0.62)); K.wonk(body, 0.015, 0.2, seed)
    a.add(body, fur, 'cyl', at=K.M((0, 0, 0.12)))
    head = K.sphere(0.105, 14, 10, scale=(1.05, 1.0, 0.9))
    a.add(head, fur, 'cyl', at=K.M((-0.2, -0.1, 0.13), (0, -10, 25)))
    a.add(K.sphere(0.05, 10, 8, scale=(1.1, 0.8, 0.7)), cream, 'cyl', at=K.M((-0.255, -0.17, 0.1)))
    for sx in (-1, 1):
        ear = K.cyl(0.045, 0.004, 0.08, 6)
        a.add(ear, fur, 'cyl', at=K.M((-0.2 + sx * 0.055, -0.075, 0.2), (sx * 20, 0, 25)))
        # closed eyes: little dark arcs
        e = K.tube([(-0.022, 0, 0.004), (0, 0, -0.006), (0.022, 0, 0.004)], [0.006] * 3, seg=4)
        a.add(e, dark, 'own', at=K.M((-0.23 + sx * 0.04, -0.195, 0.145), (0, 0, 25)))
    a.add(K.sphere(0.012, 6, 5), pink, 'cyl', at=K.M((-0.28, -0.205, 0.115)))
    # tail curling around the front
    pts = [(0.22, 0.05, 0.08)] + [(0.22 * math.cos(t), -0.16 * math.sin(t) - 0.02, 0.05) for t in np.linspace(0.3, 2.4, 7)]
    a.add(K.tube(pts, list(np.linspace(0.045, 0.03, len(pts))), seg=7), fur, 'own')
    for sx in (-0.08, 0.02):
        a.add(K.sphere(0.04, 8, 6, scale=(1.3, 1, 0.6)), cream, 'cyl', at=K.M((-0.12 + sx, -0.18, 0.03)))
    return a.build()


def make_lantern_post(name='kap_lantern_post_a', seed=31, glass_mat=None):
    """Wooden lantern post with an arm and a hanging lantern (emit_lamp glass). Socket 'light' recorded."""
    a = K.Asset(name, tex=512, rough=0.8, seed=seed)
    post = a.swatch('post', lambda h, w: T.stitches(T.grade_vertical(T.wood(h, w, '#7b5136', seed, rings=10), dark=0.62, dirt=0.45),
                                                    '#d8c49c', sides='l', width=1, dash=6, gap=30, alpha=0.6), 128, 512)
    arm = a.swatch('arm', lambda h, w: T.grade_vertical(T.wood(h, w, '#7b5136', seed + 1, vertical=False), dark=0.8), 256, 64)
    stone = a.swatch('stone', lambda h, w: T.grade_vertical(T.papier_mache(h, w, '#cbb69a', seed, strips=40), dark=0.65, dirt=0.5), 128)
    metal = a.swatch('metal', lambda h, w: T.grade_vertical(T.flat(h, w, '#4a3b33', seed, 0.12), dark=0.8, light=1.25), 64)
    brass = a.swatch('brass', lambda h, w: T.grade_vertical(T.flat(h, w, '#b8893f', seed, 0.1), dark=0.8, light=1.2), 64)
    gl = a.slot('emit_lamp', glass_mat or K.mat_emit(name + '_emit_lamp', (1.0, 0.6, 0.25), 8.0, vocab='emit_lamp'))
    base = K.box(0.5, 0.5, 0.32, bevel=0.07); K.wonk(base, 0.03, 0.3, seed)
    a.add(base, stone, 'box')
    p = K.box(0.17, 0.17, 2.75, bevel=0.035); K.wonk(p, 0.02, 0.8, seed, lean=(0.012, 0))
    a.add(p, post, 'box', at=K.M((0, 0, 0.2)))
    a.add(K.box(0.24, 0.24, 0.1, bevel=0.03), arm, 'box', at=K.M((0.02, 0, 2.93)))
    a.add(K.cyl(0.09, 0.02, 0.18, 8), arm, 'cyl', at=K.M((0.03, 0, 3.02)))
    ab = K.box(0.92, 0.1, 0.11, bevel=0.03)
    a.add(ab, arm, 'box', at=K.M((0.47, 0, 2.66)))
    a.add(K.box(0.07, 0.07, 0.6, bevel=0.02), arm, 'box', at=K.M((0.2, 0, 2.2), (0, 45, 0)))
    # lantern hanging from the arm end
    lx, lz = 0.82, 2.02   # lantern bottom
    a.add(K.tube([(lx, 0, 2.66), (lx, 0, 2.56)], [0.012, 0.012], seg=5), metal, 'own')
    a.add(K.tube([(lx + 0.05 * math.cos(t / 10 * 2 * math.pi), 0, 2.53 + 0.05 * math.sin(t / 10 * 2 * math.pi)) for t in range(11)],
                 [0.012] * 11, seg=5, cap=False), metal, 'own')
    a.add(K.box(0.3, 0.3, 0.05, bevel=0.015), metal, 'box', at=K.M((lx, 0, lz)))
    a.add(K.box(0.2, 0.2, 0.05, bevel=0.015), metal, 'box', at=K.M((lx, 0, lz - 0.05)))
    glass = K.box(0.22, 0.22, 0.32, bevel=0.0)
    a.add(glass, None, 'keep', mat='emit_lamp', at=K.M((lx, 0, lz + 0.05)), smooth=False)
    for sx in (-1, 1):
        for sy in (-1, 1):
            a.add(K.box(0.035, 0.035, 0.34, bevel=0.008), brass, 'box', at=K.M((lx + sx * 0.12, sy * 0.12, lz + 0.04)))
    roof = K.cyl(0.24, 0.03, 0.17, 4, 0.0)
    a.add(roof, metal, 'cyl', at=K.M((lx, 0, lz + 0.37), (0, 0, 45)))
    a.add(K.box(0.32, 0.32, 0.04, bevel=0.012), brass, 'box', at=K.M((lx, 0, lz + 0.36)))
    a.add(K.sphere(0.035, 8, 6), brass, 'cyl', at=K.M((lx, 0, lz + 0.56)))
    obj = a.build()
    obj['socket_light'] = (lx, 0, lz + 0.2)
    return obj


def make_stone_wall(name='kap_wall_dry_a', length=9.0, seed=33):
    """Low dry-stone wall: stacked papier-mache stones with a felt moss cap here and there."""
    a = K.Asset(name, tex=512, rough=0.9, seed=seed)
    sws = [a.swatch(f's{i}', (lambda i: lambda h, w: T.grade_vertical(T.papier_mache(h, w, c, seed + i, strips=25, newsprint=0.02),
                                                                      dark=0.62, light=1.08, dirt=0.3))(i), 128)
           for i, c in enumerate(['#d5bd9c', '#c9ab8f', '#dcc6a8', '#bfa38c'])]
    moss = a.swatch('moss', lambda h, w: T.felt(h, w, PAL['moss'], seed, fibre=0.3), 64)
    rnd = random.Random(seed)
    for row, (z, hh) in enumerate([(0.0, 0.3), (0.27, 0.28), (0.52, 0.24)]):
        x = -length / 2 + rnd.uniform(0, 0.2) + (0.2 if row % 2 else 0)
        while x < length / 2 - 0.2:
            w = rnd.uniform(0.38, 0.6)
            st = K.ico(0.5, 2, scale=(w, 0.42, hh * 1.1))
            K.wonk(st, 0.03, 0.2, rnd.randrange(999))
            a.add(st, rnd.choice(sws), 'box', at=K.M((x + w / 2, rnd.uniform(-0.04, 0.04), z + hh / 2), (0, rnd.uniform(-6, 6), 0)), sharp=55)
            if row == 2 and rnd.random() < 0.35:
                mb = K.ico(0.5, 1, scale=(w * 0.8, 0.36, 0.08))
                a.add(mb, moss, 'cyl', at=K.M((x + w / 2, 0, z + hh + 0.03)), sharp=80)
            x += w * 0.93
    return a.build()
