"""kap_cottage_a: a Cappadocian tuff-stone cottage (building).

Ported from the B prototype and re-coloured into chapter I's script: peach-rose tuff walls with
lavender mortar (dominant + secondary), terracotta roof, turquoise door and shutters (accent),
marigold window box, a warm window (emit_window). The climbing vine is its own asset (kap_vine_a)
so this file stays small: B's cottage was 637 KB with the vine's 1024 leaf atlas inside it.

Slots: opaque (everything hard; one 1024 JPEG atlas), emit_window (the glass; same atlas, glow
region), foliage (window-box flowers; a 256 PNG). Light socket 'light_window' just inside the glass
so the game can add a soft local light when the window is lit.
"""
import math

from cozykit import geo, paint
from cozykit.foliage import foliage_cards
from cozykit.registry import asset

QA = (0.0, 0.5, 0.5, 1.0)        # stone
QB = (0.5, 0.5, 1.0, 1.0)        # roof tiles
QC = (0.0, 0.0, 0.5, 0.5)        # turquoise planks (door, shutters)
GLOW = (0.5, 0.25, 0.75, 0.5)
TRIM = (0.75, 0.25, 1.0, 0.5)    # cream dressed stone (sill, frames, quoins)
SWR = (0.5, 0.0, 0.75, 0.25)     # swatches
BEAM = (0.75, 0.0, 1.0, 0.25)    # dark wood

SW = ['#3a3438', '#c2643c', '#5a4030', '#ffd58a', '#e8c8a4', '#4f7a34', '#d0473a', '#e8a33d',
      '#2fa7a0', '#6a4630', '#a8865e', '#d6b49a', '#b84a3a', '#c9a04a', '#efe2c4', '#2a2030']
IRON, TERRA, SOIL, GLASS, DRESSED, LEAF, RED, MARIGOLD, TURQ, DARKWOOD, LIGHTWOOD, CHIMNEY, CUSHION, BRASS, CREAM, \
    INTERIOR = range(16)


def atlas(k):
    at = k.atlas(px=1024, quality=84)
    at.add('stone', QA, paint.stone_wall, seed=1, light='#efc8a6', mid='#ddae8e', dark='#a6807e', mortar='#9a8292',
           rows=9)
    at.add('roof', QB, paint.roof_tiles, seed=3)
    at.add('door', QC, paint.wood, seed=4, base_c='#2fa7a0', light='#58c0b4', dark='#1e6a6a', planks=5)
    at.add('glow', GLOW, paint.glow_panel, seed=6, inner='#fff0c8', outer='#ffb35c')
    at.add('trim', TRIM, paint.plaster, seed=7, base_c='#f0dcc0', shade='#d8bca0')
    at.add_swatches('sw', SWR, [(c, None) for c in SW], grid=4, seed=8)
    at.add('beam', BEAM, paint.wood, seed=9, base_c='#6a4630', light='#8a5e40', dark='#46301e', planks=3)
    return at


@asset('kap_cottage_a', category='building', layer='close', tags=['building', 'house', 'tuff', 'kapadokya', 'window'],
       notes='Vine: kap_vine_a, placed against the front wall left of the door at about (-1.75, 0, -1.75) in S.')
def cottage_a(k):
    rng = k.rng()
    at = atlas(k)
    fl = k.atlas('flowers', px=256, masked=True)
    fl.add('b0', (0.0, 0.5, 0.5, 1.0), paint.bloom_cluster, seed=21, petals=('#e8a33d', '#f0b84a'), centre='#9a4a2a',
           leaf=('#3c6640', '#6e9446'), heads=6, head_r=0.08)
    fl.add('b1', (0.5, 0.5, 1.0, 1.0), paint.bloom_cluster, seed=22, petals=('#d0473a', '#e0604a'), centre='#f2c14e',
           leaf=('#3c6640', '#6e9446'), heads=6, head_r=0.08)
    fl.add('lv', (0.0, 0.0, 0.5, 0.5), paint.bloom_cluster, seed=23, petals=('#e8a33d',), centre='#9a4a2a',
           leaf=('#335c3c', '#5e8a42'), heads=2, head_r=0.06, n_leaves=60)
    k.material('opaque', at, rough=0.86)
    k.material('emit_window', at, rough=0.3, emit=6.0)
    k.material('foliage', fl, rough=0.72)

    def sw(i):
        return at.cell('sw', i, 0.22)

    W, D, H = 4.5, 3.4, 2.75
    parts = []
    walls = geo.box('walls', (W, D, H), loc=(0, 0, H / 2), bevel=0.09, segs=2)
    door_x, win_x = -0.75, 1.05
    geo.boolean(walls, geo.box('cut_door', (1.08, 0.5, 2.0), loc=(door_x, -D / 2, 1.0), bevel=0.0))
    geo.boolean(walls, geo.cyl('cut_arch', 0.54, 0.54, 0.5, loc=(door_x, -D / 2, 2.0), rot=(math.pi / 2, 0, 0), segs=14))
    geo.boolean(walls, geo.box('cut_win', (1.0, 0.36, 0.95), loc=(win_x, -D / 2, 1.55), bevel=0.0))
    geo.wonk(walls, amp=0.035, freq=0.7, seed=1, lean=(0.012, 0.0))
    geo.uv_box(walls, QA)
    parts.append(walls)
    rh = 1.25
    for sx in (-1, 1):            # gables
        x = sx * (W / 2 - 0.06)
        v = [(x - 0.06 * sx, -D / 2 + 0.02, H - 0.02), (x - 0.06 * sx, D / 2 - 0.02, H - 0.02), (x - 0.06 * sx, 0, H + rh),
             (x + 0.06 * sx, -D / 2 + 0.02, H - 0.02), (x + 0.06 * sx, D / 2 - 0.02, H - 0.02), (x + 0.06 * sx, 0, H + rh)]
        f = [(0, 1, 2), (5, 4, 3), (0, 3, 4, 1), (1, 4, 5, 2), (2, 5, 3, 0)]
        g = geo.obj_from_pydata('gable', v, f, smooth=False)
        import bmesh
        bm = bmesh.new()
        bm.from_mesh(g.data)
        bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
        bm.to_mesh(g.data)
        bm.free()
        geo.uv_box(g, (QA[0], QA[1] + 0.25, QA[2], QA[3]))
        parts.append(g)
    # chunky quoins on both front corners
    for sx in (-1, 1):
        z, kq = 0.0, 0
        while z < H - 0.2:
            h = rng.uniform(0.32, 0.42)
            long_ = 0.62 if kq % 2 == 0 else 0.4
            sz = (0.3 if kq % 2 else long_, 0.3 if kq % 2 == 0 else long_ * 0.8, h - 0.04)
            q = geo.box('quoin', sz, loc=(sx * (W / 2 - sz[0] / 2 + 0.06), -D / 2 + 0.12 + (0 if kq % 2 == 0 else 0.1),
                                         z + h / 2), bevel=0.06, segs=1)
            geo.wonk(q, 0.015, 2.0, seed=kq + sx * 10)
            geo.uv_box(q, (TRIM[0] + 0.02 * kq % 0.1, TRIM[1], TRIM[2], TRIM[3]))
            parts.append(q)
            z += h
            kq += 1
    x = -W / 2 + 0.1
    while x < W / 2 - 0.1:        # plinth stones
        w = rng.uniform(0.38, 0.62)
        if abs(x + w / 2 - door_x) > 0.62:
            p = geo.box('plinth', (w - 0.03, 0.16, rng.uniform(0.2, 0.28)), loc=(x + w / 2, -D / 2 - 0.02, 0.1),
                        bevel=0.05, segs=1)
            geo.wonk(p, 0.012, 2.5, seed=int(x * 10))
            geo.uv_box(p, sw(CHIMNEY))
            parts.append(p)
        x += w
    # door: turquoise planks, arched top, iron straps, oversized ring and knob
    door = geo.box('door', (1.0, 0.1, 1.95), loc=(door_x, -D / 2 + 0.2, 0.975), bevel=0.03, segs=1)
    geo.uv_box(door, QC)
    dtop = geo.half_disc('doortop', 0.5, 0.1, (door_x, -D / 2 + 0.2, 1.949), segs=12)
    geo.uv_box(dtop, QC)
    parts += [door, dtop]
    for zz in (0.45, 1.5):
        st = geo.box('strap', (0.82, 0.03, 0.07), loc=(door_x - 0.05, -D / 2 + 0.14, zz), bevel=0.012, segs=1)
        geo.uv_fill(st, sw(IRON))
        parts.append(st)
    ring = geo.torus('ring', 0.075, 0.016, loc=(door_x + 0.3, -D / 2 + 0.115, 0.95), seg=12, rseg=6)
    geo.move(ring, rot=(math.pi / 2 * 1.2, 0, 0), pivot=(door_x + 0.3, -D / 2 + 0.115, 1.02))
    geo.uv_fill(ring, sw(IRON))
    knob = geo.sphere('knob', 0.055, loc=(door_x + 0.3, -D / 2 + 0.12, 1.03), segs=10, rings=6)
    geo.uv_fill(knob, sw(BRASS))
    parts += [ring, knob]
    for i in range(9):            # voussoirs
        a = math.pi * (i + 0.5) / 9
        vs = geo.box('vs', (0.2, 0.2, 0.24), loc=(door_x + math.cos(a) * 0.66, -D / 2 - 0.03, 2.0 + math.sin(a) * 0.66),
                     rot=(0, -(a - math.pi / 2), 0), bevel=0.05, segs=1)
        geo.uv_box(vs, (TRIM[0], TRIM[1] + 0.1 * (i % 3), TRIM[2] - 0.1, TRIM[1] + 0.1 * (i % 3) + 0.12))
        parts.append(vs)
    step = geo.box('step', (1.4, 0.45, 0.16), loc=(door_x, -D / 2 - 0.15, 0.06), bevel=0.05, segs=1)
    geo.wonk(step, 0.02, 1.5, seed=9)
    geo.uv_box(step, sw(CHIMNEY))
    parts.append(step)
    # window: emissive glass, cream frame with a cross, sill, open shutters, window box
    glass = geo.box('glass', (0.9, 0.06, 0.86), loc=(win_x, -D / 2 + 0.16, 1.55), bevel=0.0, slot='emit_window')
    geo.uv_box(glass, GLOW, keep_aspect=False)
    parts.append(glass)
    for (sx_, sz_, lx, lz) in [(1.16, 0.14, 0, 0.5), (1.06, 0.12, 0, -0.5), (0.14, 1.0, -0.52, 0), (0.14, 1.0, 0.52, 0),
                               (0.06, 0.9, 0, 0), (0.92, 0.06, 0, 0.03)]:
        inner = not (sx_ > 0.1 and sz_ > 0.1)
        b = geo.box('wf', (sx_, 0.12, sz_), loc=(win_x + lx, -D / 2 + (0.12 if inner else 0.07), 1.55 + lz * 0.95),
                    bevel=0.02 if inner else 0.03, segs=1)
        geo.uv_fill(b, sw(CREAM))
        parts.append(b)
    sill = geo.box('sill', (1.35, 0.32, 0.12), loc=(win_x, -D / 2 - 0.08, 1.02), bevel=0.04, segs=1)
    geo.wonk(sill, 0.012, 2, seed=3)
    geo.uv_box(sill, TRIM)
    parts.append(sill)
    for sx in (-1, 1):
        hinge = (win_x + sx * 0.6, -D / 2 - 0.02, 1.55)
        sh = geo.box('shutter', (0.5, 0.06, 1.0), loc=(win_x + sx * 0.85, -D / 2 - 0.04, 1.55), bevel=0.02, segs=1)
        geo.uv_box(sh, (QC[0] + 0.05, QC[1] + 0.05, QC[0] + 0.3, QC[1] + 0.45), keep_aspect=False)
        geo.move(sh, rot=(0, 0, -sx * math.radians(35)), pivot=hinge)
        parts.append(sh)
        for zz in (-0.3, 0.3):
            bt = geo.box('batten', (0.46, 0.03, 0.06), loc=(win_x + sx * 0.85, -D / 2 - 0.08, 1.55 + zz), bevel=0.01, segs=1)
            geo.move(bt, rot=(0, 0, -sx * math.radians(35)), pivot=hinge)
            geo.uv_fill(bt, sw(DARKWOOD))
            parts.append(bt)
    fb = geo.box('flowerbox', (1.0, 0.22, 0.2), loc=(win_x, -D / 2 - 0.12, 1.18), bevel=0.03, segs=1)
    geo.uv_fill(fb, sw(TERRA))
    parts.append(fb)
    box_lobes = [((win_x - 0.3 + i * 0.2, -D / 2 - 0.15, 1.36), 0.13) for i in range(4)]
    for j, reg in enumerate(('b0', 'b1', 'lv')):
        parts.append(foliage_cards('box%d' % j, box_lobes, 14 if j < 2 else 18, 0.22, seed=30 + j, grid=1,
                                   region=fl.uv(reg), shell=(0.3, 0.9), face_camera=0.75, normal_blend=0.75,
                                   up_bias=1.0))
    # roof: slabs + chunky stepped tile rows + ridge barrels
    ang = math.atan2(rh, D / 2)
    slope = math.hypot(D / 2, rh) + 0.45
    for sy in (-1, 1):
        cy_ = sy * (D / 4 + 0.12)
        cz_ = H + rh / 2 - 0.05
        slab = geo.box('roof', (W + 0.7, slope, 0.2), bevel=0.06, segs=1)
        geo.uv_box(slab, QB)
        geo.move(slab, rot=(sy * ang, 0, 0))
        geo.move(slab, loc=(0, cy_ + sy * 0.12, cz_ + 0.12))
        parts.append(slab)
        nrow = 6
        for r in range(nrow):
            t = (r + 0.5) / nrow
            strip = geo.box('row', (W + 0.72, 0.2, 0.09), bevel=0.04, segs=1)
            geo.uv_box(strip, (QB[0], QB[1] + 0.06 * r, QB[2], QB[1] + 0.06 * r + 0.06))
            geo.move(strip, loc=(0, sy * (-slope / 2 + t * slope), 0.13))
            geo.move(strip, rot=(sy * ang, 0, 0))
            geo.move(strip, loc=(0, cy_ + sy * 0.12, cz_ + 0.12))
            geo.wonk(strip, 0.02, 1.2, seed=r + sy * 7)
            parts.append(strip)
    nb = 9
    for i in range(nb):
        x = -W / 2 - 0.3 + (W + 0.6) * (i + 0.5) / nb
        rb = geo.cyl('ridge', 0.16, 0.13, (W + 0.6) / nb + 0.05, loc=(x, 0, H + rh + 0.18), rot=(0, math.pi / 2, 0), segs=8)
        geo.uv_box(rb, (QB[0], QB[3] - 0.1, QB[2], QB[3]))
        parts.append(rb)
    ch = geo.box('chimney', (0.62, 0.62, 1.1), loc=(1.3, 0.5, H + rh + 0.05), bevel=0.06, segs=1)
    geo.wonk(ch, 0.03, 1.2, seed=4, lean=(0.04, 0))
    geo.uv_box(ch, QA)
    cap = geo.box('chcap', (0.82, 0.82, 0.12), loc=(1.33, 0.5, H + rh + 0.66), bevel=0.04, segs=1)
    geo.uv_box(cap, TRIM)
    pot = geo.cyl('chpot', 0.16, 0.13, 0.25, loc=(1.36, 0.5, H + rh + 0.84), segs=8)
    geo.uv_fill(pot, sw(TERRA))
    parts += [ch, cap, pot]
    for i in range(6):            # eave beam ends
        x = -W / 2 + 0.3 + i * (W - 0.6) / 5
        be = geo.box('beam', (0.13, 0.5, 0.13), loc=(x, -D / 2 - 0.05, H - 0.02), bevel=0.03, segs=1)
        geo.uv_box(be, BEAM)
        parts.append(be)
    k.socket('light_window', (win_x, -D / 2 + 0.3, 1.55), color='#ffb870', cd=12.0, radius=5.0)
    k.socket('interact_door', (door_x, -D / 2 - 0.35, 0.0))
    k.socket('emit_chimney', (1.36, 0.5, H + rh + 0.98))
    return k.merge(parts)
