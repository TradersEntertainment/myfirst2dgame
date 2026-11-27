"""Style B asset generators. Each build_* returns the created object(s); one material set per
asset, painted atlas per asset. Front faces -Y, origin on the ground at footprint centre.

Atlas convention for hard-surface assets (1024 px): 2x2 quadrants of 512 px, quadrant regions
QA (top-left), QB (top-right), QC (bottom-left), QD (bottom-right). QD is usually a 4x4 grid of
128 px painted swatches for small parts.
"""
import math
import random

import numpy as np
from mathutils import Vector

import sbk
import texgen as tg

QA = (0.0, 0.5, 0.5, 1.0)
QB = (0.5, 0.5, 1.0, 1.0)
QC = (0.0, 0.0, 0.5, 0.5)
QD = (0.5, 0.0, 1.0, 0.5)


def atlas4(name, a, b, c, d):
    """Assemble four 512 paintings into a 1024 atlas image (TL, TR, BL, BR)."""
    img = np.zeros((1024, 1024, 3), np.float32)
    img[:512, :512] = a; img[:512, 512:] = b; img[512:, :512] = c; img[512:, 512:] = d
    return img


def cached_atlas(fname, builder):
    import os
    p = os.path.join(sbk.TEX_DIR, fname)
    if not os.path.exists(p) or os.environ.get('SB_REPAINT'):
        tg.save(builder(), fname)
    return sbk.load_image(p)


# ============================================================================================
# FOLIAGE
# ============================================================================================

LEAF_PAL_TREE = [('#1c3a3d', '#2e5446'), ('#2c5a3c', '#467a36'), ('#4f8634', '#74a23a'),
                 ('#6f9c34', '#a4b843')]
LEAF_PAL_BUSH = [('#223f3a', '#365c45'), ('#33603c', '#56803a'), ('#628f38', '#8fae44'),
                 ('#9db84c', '#dcd27a')]
LEAF_PAL_OLIVE = [('#223a3a', '#35524a'), ('#36584a', '#527456'), ('#5c7f52', '#7e9c62'),
                  ('#8aa468', '#b0bc7c')]


def leaf_material(name, pal=LEAF_PAL_TREE, seed=11, shape='round'):
    img = cached_atlas(f'{name}_leaves.png', lambda: tg.leaf_atlas(seed=seed, palette=pal, shape=shape))
    return sbk.make_mat(name, image=img, rough=0.7, alpha_clip=True, spec=0.25)


def bark_material(name='bark', seed=5):
    img = cached_atlas(f'{name}.jpg', lambda: tg.paint_bark(seed=seed))
    return sbk.make_mat(name, image=img, rough=0.85)


def _branch(p0, p1, r0, r1, bend, steps=6, rng=None):
    pts, rad = [], []
    p0 = Vector(p0); p1 = Vector(p1)
    side = Vector(bend)
    for i in range(steps + 1):
        t = i / steps
        p = p0.lerp(p1, t) + side * math.sin(t * math.pi) + Vector((0, 0, 0))
        pts.append(p)
        rad.append(r0 + (r1 - r0) * t ** 0.8)
    return pts, rad


def build_tree(name='tree_hero', seed=3, height=6.0, n_cards=1100, card=0.78, pal=LEAF_PAL_TREE,
               lobes=None, trunk_h=None, lean=0.0):
    """Hero leafy tree: tapered curved trunk + root flare + branches into canopy lobes, canopy
    of ~1100 alpha cards with volume-blended normals. ~3.5k triangles total."""
    rng = random.Random(seed)
    s = height / 6.0
    if lobes is None:
        lobes = [((0.0, 0.1, 4.05), 1.35), ((-1.35, 0.15, 3.45), 0.95), ((1.35, -0.1, 3.6), 1.05),
                 ((0.4, 0.25, 5.05), 0.95), ((-0.75, -0.3, 4.85), 0.8), ((1.05, 0.35, 4.75), 0.72),
                 ((1.95, -0.2, 2.85), 0.55), ((-2.05, 0.0, 2.95), 0.5), ((0.05, -0.75, 3.15), 0.7),
                 ((-0.25, 0.2, 5.65), 0.5), ((2.1, 0.1, 3.9), 0.45), ((-1.85, -0.25, 4.15), 0.5)]
    lobes = [(Vector(c) * s + Vector((lean * c[2] * s, 0, 0)), r * s) for c, r in lobes]
    bark = bark_material(f'{name}_bark', seed=seed + 2)
    leaves = leaf_material(f'{name}_foliage', pal, seed=seed + 11)
    th = (trunk_h or 2.4) * s
    # trunk: gentle S-curve
    tp = [Vector((0.06 * math.sin(i * 0.9 + seed) + lean * th * i / 8, 0.04 * math.cos(i * 1.3), th * i / 8))
          for i in range(9)]
    tr = [0.32 * s * (1 - 0.5 * (i / 8)) ** 1.2 for i in range(9)]
    tr[0] *= 1.25
    parts = [sbk.tube(name + '_trunk', tp, tr, sides=10, mat=bark)]
    # root flare
    for k in range(5):
        a = k * 2 * math.pi / 5 + rng.uniform(-0.3, 0.3)
        d = Vector((math.cos(a), math.sin(a), 0))
        pts = [Vector((0, 0, 0.45 * s)) + d * 0.1 * s, d * 0.35 * s + Vector((0, 0, 0.12 * s)), d * 0.62 * s + Vector((0, 0, -0.04))]
        parts.append(sbk.tube(name + f'_root{k}', pts, [0.13 * s, 0.08 * s, 0.03 * s], sides=6, mat=bark))
    # branches: from the trunk top to each lobe centre (a little short of it)
    top = tp[-1]
    for i, (c, r) in enumerate(lobes):
        start = tp[rng.randint(5, 8)]
        end = start.lerp(c, 0.85)
        bend = Vector((rng.uniform(-0.2, 0.2), rng.uniform(-0.15, 0.15), rng.uniform(0.0, 0.25)))
        pts, rad = _branch(start, end, 0.11 * s * (0.6 + 0.4 * r / 1.5), 0.025 * s, bend, steps=5)
        parts.append(sbk.tube(name + f'_br{i}', pts, rad, sides=6, mat=bark))
        # twig fork
        mid = pts[3]
        tw_end = mid + (c - mid).normalized() * r * 0.6 + Vector((rng.uniform(-.4, .4), rng.uniform(-.3, .3), rng.uniform(0, .4)))
        p2, r2 = _branch(mid, tw_end, 0.04 * s, 0.012 * s, Vector((0, 0, 0.1)), steps=3)
        parts.append(sbk.tube(name + f'_tw{i}', p2, r2, sides=5, mat=bark))
    wood = sbk.join(parts, name + '_wood')
    # bark UVs: trunk tubes already have tube UVs (u around, v along).
    leaves_ob = sbk.foliage_cards(name + '_leaves', lobes, n_cards, card * s, leaves, seed=seed,
                                  normal_blend=0.88, face_camera=0.45)
    return sbk.join([wood, leaves_ob], name), lobes


def build_bush(name='bush', seed=7, radius=0.8, n_cards=220, card=0.42, pal=LEAF_PAL_BUSH, flowers=False):
    rng = random.Random(seed)
    lobes = [((0, 0, radius * 0.75), radius)]
    for k in range(3):
        a = rng.uniform(0, 2 * math.pi)
        lobes.append(((math.cos(a) * radius * 0.6, math.sin(a) * radius * 0.35, radius * rng.uniform(0.5, 0.8)),
                      radius * rng.uniform(0.55, 0.75)))
    mat = leaf_material(f'{name}_foliage', pal, seed=seed + 31)
    ob = sbk.foliage_cards(name, lobes, n_cards, card, mat, seed=seed, normal_blend=0.85, face_camera=0.4,
                           shell=(0.5, 1.0))
    return ob


# ============================================================================================
# preview helpers
# ============================================================================================

def bounds(objs):
    lo = Vector((1e9, 1e9, 1e9)); hi = -lo
    for o in objs:
        for v in o.data.vertices:
            w = o.matrix_world @ v.co
            lo = Vector(map(min, lo, w)); hi = Vector(map(max, hi, w))
    return lo, hi


# ============================================================================================
# COTTAGE
# ============================================================================================

COTTAGE_SW = [('#3a3438', '#2a2428'),   # 0 iron
              ('#b9653e', '#a0522f'),   # 1 terracotta
              ('#5a4030', '#4a3426'),   # 2 soil
              ('#ffd58a', '#ffbf6a'),   # 3 warm glass
              ('#e2cba4', '#cdb38c'),   # 4 dressed light stone
              ('#4f7a34', '#3d6a2c'),   # 5 leaf green
              ('#d0473a', '#b83a30'),   # 6 red flower
              ('#efb83a', '#e8a030'),   # 7 marigold
              ('#3f8088', '#357078'),   # 8 teal paint
              ('#6a4630', '#5a3a26'),   # 9 dark wood
              ('#a8865e', '#94744e'),   # 10 light wood
              ('#c9b296', '#b49c80'),   # 11 chimney stone
              ('#b84a3a', '#9e3c30'),   # 12 cushion red
              ('#c9a04a', '#e0bc64'),   # 13 brass
              ('#efe2c4', '#e0d0b0'),   # 14 cream
              ('#2a2030', '#221a28')]   # 15 interior dark


def cottage_atlas():
    return atlas4('cottage',
                  tg.paint_stone_wall(seed=1),
                  tg.paint_roof_tiles(seed=3),
                  tg.paint_wood(seed=4, base='#3f7a80', light='#5a9a98', dark='#2a4c52', planks=5),
                  tg.paint_swatches(COTTAGE_SW, grid=4, seed=8))


def sw(i):
    """Region of swatch i in quadrant QD."""
    return sbk.cell(i, 4, QD)


def build_cottage(name='cottage', seed=1, W=4.5, D=3.4, H=2.75, with_dressing=True):
    rng = random.Random(seed)
    img = cached_atlas('cottage_atlas.jpg', cottage_atlas)
    mat = sbk.make_mat(f'{name}.opaque', image=img, rough=0.85)
    win = sbk.make_mat(f'{name}.emit_window', image=img, emit_image=True, emit_strength=2.0, rough=0.3)
    leaves = leaf_material(f'{name}_vine', LEAF_PAL_BUSH, seed=seed + 41)
    parts = []
    # --- walls (with recesses for door and window) ---
    walls = sbk.box(name + '_walls', (W, D, H), loc=(0, 0, H / 2), bevel=0.09, segs=3, mat=mat)
    door_x, win_x = -0.75, 1.05
    cut = sbk.box('cut_door', (1.08, 0.5, 2.0), loc=(door_x, -D / 2, 1.0), bevel=0.0)
    arch = sbk.cyl('cut_arch', 0.54, 0.54, 0.5, loc=(door_x, -D / 2, 2.0), rot=(math.pi / 2, 0, 0), segs=16)
    sbk.boolean(walls, cut); sbk.boolean(walls, arch)
    cutw = sbk.box('cut_win', (1.0, 0.36, 0.95), loc=(win_x, -D / 2, 1.55), bevel=0.0)
    sbk.boolean(walls, cutw)
    sbk.wonk(walls, amp=0.035, freq=0.7, seed=seed, lean=(0.012, 0.0))
    sbk.uv_box(walls, QA)
    parts.append(walls)
    # plinth (darker dressed stones at the base)
    for side in (-1, 1):
        pass
    # gables (stone triangles at the left/right ends)
    rh = 1.25  # roof rise
    for sx in (-1, 1):
        x = sx * (W / 2 - 0.06)
        v = [(x - 0.06 * sx, -D / 2 + 0.02, H - 0.02), (x - 0.06 * sx, D / 2 - 0.02, H - 0.02), (x - 0.06 * sx, 0, H + rh),
             (x + 0.06 * sx, -D / 2 + 0.02, H - 0.02), (x + 0.06 * sx, D / 2 - 0.02, H - 0.02), (x + 0.06 * sx, 0, H + rh)]
        f = [(0, 1, 2), (5, 4, 3), (0, 3, 4, 1), (1, 4, 5, 2), (2, 5, 3, 0)]
        g = sbk.obj_from_pydata(name + f'_gable{sx}', v, f, mat=mat, smooth=False)
        sbk.uv_box(g, (QA[0], QA[1] + 0.25, QA[2], QA[3]))
        parts.append(g)
    # corner quoins: chunky alternating blocks on both front corners
    for sx in (-1, 1):
        z = 0.0
        k = 0
        while z < H - 0.2:
            h = rng.uniform(0.32, 0.42)
            long = 0.62 if k % 2 == 0 else 0.4
            q = sbk.box(name + f'_q{sx}{k}', (0.3 if k % 2 else long, 0.3 if k % 2 == 0 else long * 0.8, h - 0.04),
                        loc=(sx * (W / 2 - (0.3 if k % 2 else long) / 2 + 0.06), -D / 2 + 0.12 + (0 if k % 2 == 0 else 0.1), z + h / 2),
                        bevel=0.06, segs=2, mat=mat)
            sbk.wonk(q, 0.015, 2.0, seed + k)
            sbk.uv_box(q, sw(4))
            parts.append(q)
            z += h; k += 1
    # base plinth stones along the front
    x = -W / 2 + 0.1
    while x < W / 2 - 0.1:
        w = rng.uniform(0.35, 0.6)
        if abs(x + w / 2 - door_x) > 0.62:
            p = sbk.box(name + f'_pl{x:.2f}', (w - 0.03, 0.16, rng.uniform(0.2, 0.28)), loc=(x + w / 2, -D / 2 - 0.02, 0.1),
                        bevel=0.05, segs=2, mat=mat)
            sbk.wonk(p, 0.012, 2.5, int(x * 10))
            sbk.uv_box(p, sw(11))
            parts.append(p)
        x += w
    # --- door ---
    door = sbk.box(name + '_door', (1.0, 0.1, 1.95), loc=(door_x, -D / 2 + 0.2, 0.975), bevel=0.03, mat=mat)
    sbk.uv_box(door, QC)
    parts.append(door)
    dtop = sbk.half_disc(name + '_doortop', 0.5, 0.1, (door_x, -D / 2 + 0.2, 1.949), mat=mat, segs=16)
    sbk.uv_box(dtop, QC); parts.append(dtop)
    for zz in (0.45, 1.5):  # iron straps
        st = sbk.box(name + f'_strap{zz}', (0.82, 0.03, 0.07), loc=(door_x - 0.05, -D / 2 + 0.14, zz), bevel=0.012, mat=mat)
        sbk.uv_fill(st, sw(0)); parts.append(st)
    ring = sbk.torus(name + '_ring', 0.075, 0.016, loc=(door_x + 0.3, -D / 2 + 0.115, 0.95), rot=(0, 0, 0), mat=mat)
    sbk.move(ring, rot=(math.pi / 2 * 0.2, 0, 0), pivot=(door_x + 0.3, -D / 2 + 0.115, 1.02))
    sbk.uv_fill(ring, sw(0)); parts.append(ring)
    knob = sbk.sphere(name + '_knob', 0.055, loc=(door_x + 0.3, -D / 2 + 0.12, 1.03), segs=10, rings=6, mat=mat)
    sbk.uv_fill(knob, sw(0)); parts.append(knob)
    # arch stones (voussoirs) around the door top
    for i in range(9):
        a = math.pi * (i + 0.5) / 9
        r = 0.66
        v = sbk.box(name + f'_vs{i}', (0.2, 0.2, 0.24), loc=(door_x + math.cos(a) * r, -D / 2 - 0.03, 2.0 + math.sin(a) * r),
                    rot=(0, -(a - math.pi / 2), 0), bevel=0.05, mat=mat)
        sbk.uv_box(v, sw(4)); parts.append(v)
    step = sbk.box(name + '_step', (1.4, 0.45, 0.16), loc=(door_x, -D / 2 - 0.15, 0.06), bevel=0.05, mat=mat)
    sbk.wonk(step, 0.02, 1.5, 9); sbk.uv_box(step, sw(11)); parts.append(step)
    # --- window ---
    glass = sbk.box(name + '_glass', (0.9, 0.06, 0.86), loc=(win_x, -D / 2 + 0.16, 1.55), bevel=0.01, mat=win)
    sbk.uv_fill(glass, sw(3))
    parts.append(glass)
    fr = []
    for (sx_, sz_, lx, lz) in [(1.16, 0.14, 0, 0.5), (1.06, 0.12, 0, -0.5), (0.14, 1.0, -0.52, 0), (0.14, 1.0, 0.52, 0),
                               (0.06, 0.9, 0, 0), (0.92, 0.06, 0, 0.03)]:
        b = sbk.box(name + f'_wf{lx}{lz}', (sx_, 0.12, sz_), loc=(win_x + lx, -D / 2 + 0.07 if sx_ > 0.1 and sz_ > 0.1 else -D / 2 + 0.12,
                                                                  1.55 + lz * 0.95), bevel=0.03, mat=mat)
        sbk.uv_fill(b, sw(14)); fr.append(b)
    parts += fr
    sill = sbk.box(name + '_sill', (1.35, 0.32, 0.12), loc=(win_x, -D / 2 - 0.08, 1.02), bevel=0.04, mat=mat)
    sbk.wonk(sill, 0.012, 2, 3); sbk.uv_box(sill, sw(4)); parts.append(sill)
    # shutters, opened outwards at an angle
    for sx in (-1, 1):
        sh = sbk.box(name + f'_sh{sx}', (0.5, 0.06, 1.0), loc=(0, 0, 0), bevel=0.02, mat=mat)
        sbk.uv_box(sh, (QC[0] + 0.05, QC[1] + 0.05, QC[0] + 0.3, QC[1] + 0.45))
        hinge = (win_x + sx * 0.6, -D / 2 - 0.02, 1.55)
        sbk.move(sh, loc=(win_x + sx * 0.6 + sx * 0.25, -D / 2 - 0.04, 1.55))
        sbk.move(sh, rot=(0, 0, -sx * math.radians(35)), pivot=hinge)
        for zz in (-0.3, 0.3):  # slats suggestion: horizontal battens
            bt = sbk.box(name + f'_bt{sx}{zz}', (0.46, 0.03, 0.06), loc=(win_x + sx * 0.85, -D / 2 - 0.08, 1.55 + zz), bevel=0.01, mat=mat)
            sbk.move(bt, rot=(0, 0, -sx * math.radians(35)), pivot=hinge)
            sbk.uv_fill(bt, sw(9)); parts.append(bt)
        parts.append(sh)
    # flower box on the sill
    fb = sbk.box(name + '_fbox', (1.0, 0.22, 0.2), loc=(win_x, -D / 2 - 0.12, 1.18), bevel=0.03, mat=mat)
    sbk.uv_fill(fb, sw(1)); parts.append(fb)
    for i in range(7):
        fx = win_x - 0.4 + i * 0.133
        bl = sbk.sphere(name + f'_fl{i}', 0.09, loc=(fx, -D / 2 - 0.12, 1.33 + rng.uniform(0, 0.05)), segs=8, rings=5,
                        scale=(1, 0.8, 0.8), mat=mat)
        sbk.uv_fill(bl, sw([6, 7, 6, 14, 7, 6, 7][i])); parts.append(bl)
        lf = sbk.sphere(name + f'_lf{i}', 0.08, loc=(fx + 0.06, -D / 2 - 0.08, 1.29), segs=8, rings=5, scale=(1, 0.8, 0.6), mat=mat)
        sbk.uv_fill(lf, sw(5)); parts.append(lf)
    # --- roof ---
    ang = math.atan2(rh, D / 2)
    slope = math.hypot(D / 2, rh) + 0.45
    for sy in (-1, 1):
        cx_ = 0; cy_ = sy * (D / 4 + 0.12); cz_ = H + rh / 2 - 0.05
        slab = sbk.box(name + f'_roof{sy}', (W + 0.7, slope, 0.2), loc=(0, 0, 0), bevel=0.06, segs=2, mat=mat)
        sbk.uv_box(slab, QB)
        sbk.move(slab, rot=(sy * ang, 0, 0))
        sbk.move(slab, loc=(cx_, cy_ + sy * 0.12, cz_ + 0.12))
        parts.append(slab)
        # chunky tile rows: stepped strips give a toy-like scalloped silhouette
        nrow = 6
        for r in range(nrow):
            t = (r + 0.5) / nrow
            strip = sbk.box(name + f'_row{sy}{r}', (W + 0.72, 0.2, 0.09), loc=(0, 0, 0), bevel=0.04, segs=2, mat=mat)
            sbk.uv_box(strip, (QB[0], QB[1] + 0.06 * r, QB[2], QB[1] + 0.06 * r + 0.06))
            sbk.move(strip, loc=(0, sy * (-slope / 2 + t * slope), 0.13))
            sbk.move(strip, rot=(sy * ang, 0, 0))
            sbk.move(strip, loc=(cx_, cy_ + sy * 0.12, cz_ + 0.12))
            sbk.wonk(strip, 0.02, 1.2, r + sy * 7)
            parts.append(strip)
    # ridge cap: a row of fat half-barrels
    nb = 9
    for i in range(nb):
        x = -W / 2 - 0.3 + (W + 0.6) * (i + 0.5) / nb
        rb = sbk.cyl(name + f'_ridge{i}', 0.16, 0.13, (W + 0.6) / nb + 0.05, loc=(x, 0, H + rh + 0.18), rot=(0, math.pi / 2, 0),
                     segs=10, mat=mat)
        sbk.uv_box(rb, (QB[0], QB[3] - 0.1, QB[2], QB[3]))
        parts.append(rb)
    # chimney (squat, wonky) on the back slope near the right
    ch = sbk.box(name + '_chimney', (0.62, 0.62, 1.1), loc=(1.3, 0.5, H + rh + 0.05), bevel=0.06, segs=2, mat=mat)
    sbk.wonk(ch, 0.03, 1.2, 4, lean=(0.04, 0))
    sbk.uv_box(ch, QA)
    parts.append(ch)
    cap = sbk.box(name + '_chcap', (0.82, 0.82, 0.12), loc=(1.33, 0.5, H + rh + 0.66), bevel=0.04, mat=mat)
    sbk.uv_box(cap, sw(11)); parts.append(cap)
    pot = sbk.cyl(name + '_chpot', 0.16, 0.13, 0.25, loc=(1.36, 0.5, H + rh + 0.84), segs=10, mat=mat)
    sbk.uv_fill(pot, sw(1)); parts.append(pot)
    # eave beam ends under the front roof
    for i in range(6):
        x = -W / 2 + 0.3 + i * (W - 0.6) / 5
        be = sbk.box(name + f'_beam{i}', (0.13, 0.5, 0.13), loc=(x, -D / 2 - 0.05, H - 0.02), bevel=0.03, mat=mat)
        sbk.uv_fill(be, sw(9)); parts.append(be)
    body = sbk.join(parts, name)
    # --- vine on the wall left of the door (foliage cards along a wandering stem) ---
    if with_dressing:
        lobes = []
        x, z = -1.75, 0.2
        for i in range(9):
            lobes.append(((x, -D / 2 - 0.12, z), 0.28 + 0.06 * math.sin(i)))
            x += rng.uniform(-0.12, 0.2); z += 0.3
        for i in range(5):
            lobes.append(((x + i * 0.35, -D / 2 - 0.12, H - 0.1 + rng.uniform(-0.15, 0.05)), 0.24))
        vine = sbk.foliage_cards(name + '_vine', lobes, 170, 0.3, leaves, seed=seed + 5, normal_blend=0.75, face_camera=0.75,
                                 shell=(0.2, 1.0))
        stem_pts = [Vector((l[0][0], -D / 2 - 0.05, l[0][2])) for l in lobes[:9]]
        stem = sbk.tube(name + '_stem', stem_pts, [0.035] * len(stem_pts), sides=5, mat=mat, region=sw(9))
        body = sbk.join([body, vine, stem], name)
    return body


# ============================================================================================
# PROPS: lantern post, crate, pots, bench, flowerpots, cat
# ============================================================================================

PROP_SW = [('#3a3438', '#2a2428'), ('#c26a40', '#a8562f'), ('#5a4030', '#4a3426'), ('#ffd58a', '#ffc46a'),
           ('#d89a5a', '#c4864a'), ('#4f7a34', '#3d6a2c'), ('#d0473a', '#b83a30'), ('#efb83a', '#e8a030'),
           ('#3f8088', '#357078'), ('#6a4630', '#5a3a26'), ('#a8865e', '#94744e'), ('#c9b296', '#b49c80'),
           ('#e08a3a', '#c87028'), ('#c9a04a', '#e0bc64'), ('#efe2c4', '#e0d0b0'), ('#2a2030', '#221a28')]


def props_atlas():
    rng = np.random.default_rng(5)
    pots = tg.paint_swatches([('#c26a40', '#b05a34'), ('#b8743e', '#a4643a'), ('#d08a52', '#bb7746'),
                              ('#a85a3a', '#934c30')], grid=2, seed=12)
    # painted bands on the pots (glazed stripes) in the top half of each pot cell
    for i in range(4):
        cx, cy = (i % 2) * 256, (i // 2) * 256
        for k, (y0, col) in enumerate([(70, '#efe2c4'), (92, '#3f7f86'), (150, '#efe2c4')]):
            pots[cy + y0:cy + y0 + 8 + 4 * (k == 1), cx:cx + 256] = tg.hexc(col) * (0.95 + 0.05 * rng.random())
    return atlas4('props', tg.paint_wood(seed=14, planks=4, vertical=False, base='#9a6a42', light='#c08a58', dark='#5e3e28'),
                  pots, tg.paint_wood(seed=15, planks=3, base='#7a5236', light='#a07048', dark='#4e3220'),
                  tg.paint_swatches(PROP_SW, grid=4, seed=9))


def prop_mats():
    img = cached_atlas('props_atlas.jpg', props_atlas)
    m = sbk.make_mat('props.opaque', image=img, rough=0.8)
    lamp = sbk.make_mat('props.emit_lamp', image=img, emit_image=True, emit_strength=3.0, rough=0.2)
    brass = sbk.make_mat('props.brass', image=img, rough=0.35, metal=0.8)
    return m, lamp, brass


def psw(i):
    return sbk.cell(i, 4, QD)


def build_lantern_post(name='lantern_post', seed=2, h=2.35):
    m, lamp, brass = prop_mats()
    parts = []
    base = sbk.box(name + '_base', (0.42, 0.42, 0.3), loc=(0, 0, 0.15), bevel=0.06, mat=m)
    sbk.wonk(base, 0.02, 2, seed); sbk.uv_box(base, psw(11)); parts.append(base)
    post = sbk.box(name + '_post', (0.2, 0.2, h), loc=(0, 0, h / 2 + 0.25), bevel=0.035, segs=2, mat=m)
    sbk.wonk(post, 0.015, 0.8, seed, lean=(0.012, 0)); sbk.uv_box(post, QC); parts.append(post)
    arm = sbk.box(name + '_arm', (0.75, 0.11, 0.11), loc=(0.33, 0, h + 0.05), bevel=0.03, mat=m)
    sbk.uv_box(arm, QC); parts.append(arm)
    brace = sbk.box(name + '_brace', (0.5, 0.08, 0.08), loc=(0.2, 0, h - 0.18), rot=(0, math.radians(-40), 0), bevel=0.02, mat=m)
    sbk.uv_box(brace, QC); parts.append(brace)
    top = sbk.sphere(name + '_finial', 0.1, loc=(0.0, 0, h + 0.33), segs=10, rings=6, mat=m)
    sbk.uv_fill(top, psw(9)); parts.append(top)
    # hanging lantern
    lx, lz = 0.6, h - 0.33
    hook = sbk.torus(name + '_hook', 0.045, 0.012, loc=(lx, 0, h - 0.02), rot=(math.pi / 2, 0, 0), mat=brass)
    sbk.uv_fill(hook, psw(0)); parts.append(hook)
    capc = sbk.cyl(name + '_cap', 0.16, 0.04, 0.14, loc=(lx, 0, lz + 0.22), segs=6, mat=brass)
    sbk.uv_fill(capc, psw(13)); parts.append(capc)
    bot = sbk.cyl(name + '_bottom', 0.12, 0.13, 0.06, loc=(lx, 0, lz - 0.15), segs=6, mat=brass)
    sbk.uv_fill(bot, psw(13)); parts.append(bot)
    glass = sbk.cyl(name + '_glass', 0.115, 0.125, 0.3, loc=(lx, 0, lz + 0.02), segs=6, mat=lamp)
    sbk.uv_fill(glass, psw(3)); parts.append(glass)
    for k in range(6):
        a = k * math.pi / 3
        bar = sbk.box(name + f'_bar{k}', (0.022, 0.022, 0.34), loc=(lx + math.cos(a) * 0.125, math.sin(a) * 0.125, lz + 0.02),
                      bevel=0.006, segs=1, mat=brass)
        sbk.uv_fill(bar, psw(13)); parts.append(bar)
    ob = sbk.join(parts, name)
    return ob, Vector((lx, 0, lz))


def build_crate(name='crate', size=(0.72, 0.55, 0.52), seed=3):
    m, _, _ = prop_mats()
    parts = []
    b = sbk.box(name + '_body', size, loc=(0, 0, size[2] / 2), bevel=0.03, mat=m)
    sbk.wonk(b, 0.01, 2, seed); sbk.uv_box(b, QA); parts.append(b)
    for sx in (-1, 1):
        for sy in (-1, 1):
            c = sbk.box(name + f'_c{sx}{sy}', (0.07, 0.07, size[2] + 0.02), loc=(sx * (size[0] / 2 - 0.02), sy * (size[1] / 2 - 0.02), size[2] / 2),
                        bevel=0.02, mat=m)
            sbk.uv_fill(c, psw(9)); parts.append(c)
    for sy in (-1, 1):
        d = sbk.box(name + f'_d{sy}', (size[0] * 1.08, 0.04, 0.08), loc=(0, sy * (size[1] / 2 + 0.01), size[2] / 2),
                    rot=(0, math.atan2(size[2], size[0]) * sy * 0.9, 0), bevel=0.015, mat=m)
        sbk.uv_fill(d, psw(9)); parts.append(d)
    return sbk.join(parts, name)


def build_pot(name='pot', h=0.6, r=0.25, seed=0, kind=0):
    m, _, _ = prop_mats()
    profs = [
        [(0.0, 0), (0.55, 0.0), (0.72, 0.08), (0.98, 0.35), (1.0, 0.5), (0.8, 0.75), (0.5, 0.86), (0.48, 0.95), (0.6, 1.0), (0.52, 1.0), (0.4, 0.9)],
        [(0.0, 0), (0.6, 0.0), (0.85, 0.15), (1.0, 0.45), (0.9, 0.75), (0.7, 0.88), (0.75, 1.0), (0.62, 1.0), (0.5, 0.92)],
        [(0.0, 0), (0.7, 0.0), (0.95, 0.2), (1.0, 0.55), (0.92, 0.82), (1.0, 0.95), (0.95, 1.0), (0.82, 0.96)],
    ]
    prof = [(a * r, b * h) for a, b in profs[kind % 3]]
    ob = sbk.lathe(name, prof, segs=18, mat=m, region=sbk.cell(seed % 4, 2, QB), close_top=False)
    sbk.wonk(ob, 0.006, 3, seed)
    return ob


def build_bench(name='bench', seed=4):
    m, _, _ = prop_mats()
    parts = []
    seat = sbk.box(name + '_seat', (1.5, 0.42, 0.09), loc=(0, 0, 0.45), bevel=0.03, mat=m)
    sbk.wonk(seat, 0.012, 1.5, seed); sbk.uv_box(seat, QC); parts.append(seat)
    back = sbk.box(name + '_back', (1.5, 0.08, 0.32), loc=(0, 0.2, 0.78), rot=(math.radians(-10), 0, 0), bevel=0.03, mat=m)
    sbk.uv_box(back, QC); parts.append(back)
    for sx in (-1, 1):
        for sy in (-1, 1):
            l = sbk.box(name + f'_leg{sx}{sy}', (0.09, 0.09, 0.45), loc=(sx * 0.62, sy * 0.15, 0.22), bevel=0.02, mat=m)
            sbk.uv_fill(l, psw(9)); parts.append(l)
        up = sbk.box(name + f'_up{sx}', (0.08, 0.08, 0.5), loc=(sx * 0.62, 0.2, 0.68), bevel=0.02, mat=m)
        sbk.uv_fill(up, psw(9)); parts.append(up)
    cush = sbk.box(name + '_cush', (0.55, 0.36, 0.08), loc=(-0.35, -0.02, 0.53), bevel=0.035, segs=3, mat=m)
    sbk.uv_fill(cush, psw(6)); parts.append(cush)
    return sbk.join(parts, name)


def build_flowerpot(name='fpot', seed=0, r=0.17, colors=(6, 7)):
    m, _, _ = prop_mats()
    rng = random.Random(seed)
    pot = sbk.lathe(name + '_pot', [(0, 0), (r * 0.75, 0), (r, r * 1.6), (r * 1.12, r * 1.65), (r * 1.1, r * 1.85), (r * 0.95, r * 1.8)],
                    segs=14, mat=m, region=psw(1), close_top=True)
    parts = [pot]
    for i in range(5):
        a = rng.uniform(0, 2 * math.pi)
        lf = sbk.sphere(name + f'_l{i}', r * 0.6, loc=(math.cos(a) * r * 0.5, math.sin(a) * r * 0.5, r * 2.0 + rng.uniform(0, r * 0.4)),
                        segs=8, rings=5, scale=(1, 1, 0.7), mat=m)
        sbk.uv_fill(lf, psw(5)); parts.append(lf)
    for i in range(4):
        a = rng.uniform(0, 2 * math.pi)
        fl = sbk.sphere(name + f'_f{i}', r * 0.3, loc=(math.cos(a) * r * 0.55, math.sin(a) * r * 0.55 - r * 0.2, r * 2.45 + rng.uniform(0, r * 0.3)),
                        segs=8, rings=5, scale=(1, 1, 0.75), mat=m)
        sbk.uv_fill(fl, psw(colors[i % len(colors)])); parts.append(fl)
    return sbk.join(parts, name)


def build_cat(name='cat', seed=0):
    """Sleeping ginger cat curled up (rounded rigid volumes)."""
    m, _, _ = prop_mats()
    parts = []
    body = sbk.sphere(name + '_body', 0.2, loc=(0, 0, 0.11), scale=(1.15, 0.85, 0.55), segs=16, rings=10, mat=m)
    sbk.uv_fill(body, psw(12)); parts.append(body)
    head = sbk.sphere(name + '_head', 0.1, loc=(-0.17, -0.1, 0.15), scale=(1, 1, 0.85), segs=14, rings=9, mat=m)
    sbk.uv_fill(head, psw(12)); parts.append(head)
    for sx in (-1, 1):
        ear = sbk.cyl(name + f'_ear{sx}', 0.04, 0.005, 0.07, loc=(-0.17 + sx * 0.055, -0.1, 0.235), rot=(0, sx * 0.35, 0), segs=6, mat=m)
        sbk.uv_fill(ear, psw(12)); parts.append(ear)
    muzzle = sbk.sphere(name + '_muz', 0.045, loc=(-0.2, -0.18, 0.13), scale=(1.2, 0.8, 0.8), segs=10, rings=6, mat=m)
    sbk.uv_fill(muzzle, psw(14)); parts.append(muzzle)
    for sx in (-1, 1):  # closed eyes: tiny dark arcs
        e = sbk.torus(name + f'_eye{sx}', 0.018, 0.005, loc=(-0.17 + sx * 0.038, -0.185, 0.165), rot=(math.pi / 2, 0, 0), arc=0.5, seg=8, rseg=4, mat=m)
        sbk.move(e, rot=(0, math.pi, 0), pivot=(-0.17 + sx * 0.038, -0.185, 0.165))
        sbk.uv_fill(e, psw(0)); parts.append(e)
    tail = sbk.tube(name + '_tail', [(0.2, 0.05, 0.05), (0.18, -0.15, 0.04), (0.0, -0.22, 0.05), (-0.12, -0.2, 0.06)],
                    [0.04, 0.038, 0.034, 0.025], sides=8, mat=m, region=psw(12))
    parts.append(tail)
    paw = sbk.sphere(name + '_paw', 0.04, loc=(-0.08, -0.17, 0.04), scale=(1.4, 1, 0.7), segs=8, rings=5, mat=m)
    sbk.uv_fill(paw, psw(14)); parts.append(paw)
    return sbk.join(parts, name)


# ============================================================================================
# ROCKS, FAIRY CHIMNEY, WALL
# ============================================================================================

def rock_atlas():
    return atlas4('rock', tg.paint_rock(seed=6), tg.paint_rock(seed=7, light='#d9b9a0', mid='#bf9a86', shade='#8f7480', strata=True, cap='#6a5a5a'),
                  tg.paint_rock(seed=8, light='#c8b8a0', mid='#a89a88', shade='#7a7070', strata=False),
                  tg.paint_swatches([('#2a2030', '#221a28'), ('#3f8088', '#357078'), ('#ffd58a', '#ffbf6a'), ('#6a4630', '#5a3a26'),
                                     ('#7a8a3e', '#6a7a34'), ('#e2cba4', '#cdb38c'), ('#b9653e', '#a0522f'), ('#efe2c4', '#e0d0b0')] * 2,
                                    grid=4, seed=10))


def rock_mat():
    img = cached_atlas('rock_atlas.jpg', rock_atlas)
    return sbk.make_mat('rock.opaque', image=img, rough=0.9), sbk.make_mat('rock.emit_window', image=img, emit_image=True,
                                                                           emit_strength=2.0, rough=0.3)


def build_boulder(name='boulder', seed=4, size=(0.95, 0.75, 0.6)):
    m, _ = rock_mat()
    ob = sbk.blob_rock(name, 1.0, scale=size, seed=seed, subdiv=3, rough=0.42, mat=m)
    sbk.wonk(ob, 0.07, 2.2, seed)
    sbk.wonk(ob, 0.025, 6.0, seed + 1)
    sbk.move(ob, loc=(0, 0, size[2] * 0.45))
    sbk.uv_cyl(ob, QC)
    ob2 = sbk.blob_rock(name + '_b', 0.45, scale=(1.2, 1.0, 0.75), seed=seed + 3, subdiv=3, rough=0.4, mat=m)
    sbk.move(ob2, loc=(size[0] * 0.95, -size[1] * 0.35, 0.18))
    sbk.uv_cyl(ob2, QC)
    ob = sbk.join([ob, ob2], name)
    moss = leaf_material('moss_foliage', [('#2c4a30', '#3c5e34'), ('#46703a', '#5f8a3e'), ('#6f9440', '#8fae4a'),
                                          ('#8fae4a', '#b8c060')], seed=77)
    lob = [((size[0] * 0.15, -size[1] * 0.1, size[2] * 1.0), size[0] * 0.45), ((-size[0] * 0.35, 0.0, size[2] * 0.85), size[0] * 0.3)]
    lob.append(((size[0] * 0.95, -size[1] * 0.35, 0.45), 0.3))
    mc = sbk.foliage_cards(name + '_moss', lob, 150, 0.24, moss, seed=seed, normal_blend=0.8, face_camera=0.3, shell=(0.35, 0.7), up_bias=2.0)
    return sbk.join([ob, mc], name)


def build_fairy_chimney(name='fairy_chimney', seed=5, h=6.2, r=1.25):
    m, win = rock_mat()
    rng = random.Random(seed)
    prof = [(r * 1.25, 0), (r * 1.1, h * 0.08), (r * 0.95, h * 0.25), (r * 0.82, h * 0.5), (r * 0.62, h * 0.72), (r * 0.48, h * 0.82),
            (r * 0.5, h * 0.84), (r * 0.8, h * 0.85), (r * 0.82, h * 0.9), (r * 0.62, h * 0.97), (r * 0.3, h * 1.0), (0, h * 1.01)]
    col = sbk.lathe(name, prof, segs=22, mat=m)
    sbk.wonk(col, amp=0.12 * r, freq=0.9, seed=seed, lean=(0.03, 0))
    # carved arched door and tiny window (boolean recesses)
    cd = sbk.box('cutd', (0.7, 1.4, 1.3), loc=(0.0, -r * 1.05, 0.65), bevel=0)
    ca = sbk.cyl('cuta', 0.35, 0.35, 1.4, loc=(0.0, -r * 1.05, 1.3), rot=(math.pi / 2, 0, 0), segs=12)
    sbk.boolean(col, cd); sbk.boolean(col, ca)
    cw = sbk.box('cutw', (0.32, 1.2, 0.38), loc=(0.15, -r * 0.75, h * 0.48), bevel=0)
    sbk.boolean(col, cw)
    sbk.uv_cyl(col, QB)
    parts = [col]
    door = sbk.box(name + '_door', (0.62, 0.08, 1.25), loc=(0.0, -r * 0.62, 0.66), bevel=0.02, mat=m)
    sbk.uv_fill(door, sbk.cell(1, 4, QD)); parts.append(door)
    dt = sbk.half_disc(name + '_doortop', 0.31, 0.08, (0.0, -r * 0.62, 1.279), mat=m, segs=12)
    sbk.uv_fill(dt, sbk.cell(1, 4, QD)); parts.append(dt)
    wg = sbk.box(name + '_win', (0.3, 0.05, 0.36), loc=(0.15, -r * 0.42, h * 0.48), bevel=0.01, mat=win)
    sbk.uv_fill(wg, sbk.cell(2, 4, QD)); parts.append(wg)
    # tiny pigeon-hole dots near the top
    for k in range(4):
        a = -math.pi / 2 + (k - 1.5) * 0.35
        ph = sbk.sphere(name + f'_ph{k}', 0.07, loc=(math.cos(a) * r * 0.6, math.sin(a) * r * 0.6, h * (0.64 + 0.03 * (k % 2))), segs=8, rings=5, mat=m)
        sbk.uv_fill(ph, sbk.cell(0, 4, QD)); parts.append(ph)
    return sbk.join(parts, name)


def build_stone_wall(name='stone_wall', length=6.0, h=0.75, seed=6):
    m, _ = rock_mat()
    rng = random.Random(seed)
    parts = []
    x = -length / 2
    k = 0
    while x < length / 2:
        z = 0.0
        w = rng.uniform(0.35, 0.6)
        while z < h:
            hh = rng.uniform(0.18, 0.28)
            st = sbk.blob_rock(name + f'_{k}', 0.5, loc=(x + w / 2 + rng.uniform(-0.05, 0.05), rng.uniform(-0.04, 0.04), z + hh / 2),
                               scale=(w * 0.95, 0.5, hh * 1.05), seed=seed * 100 + k, subdiv=1, rough=0.15, flatten_base=False, mat=m)
            sbk.uv_box(st, (QC[0] + rng.uniform(0, 0.3), QC[1] + rng.uniform(0, 0.3), QC[0] + 0.2 + rng.uniform(0, 0.3) * 0, QC[1] + 0.2))
            parts.append(st)
            z += hh; k += 1
        x += w
    moss = leaf_material('moss_foliage', [('#2c4a30', '#3c5e34'), ('#46703a', '#5f8a3e'), ('#6f9440', '#8fae4a'),
                                          ('#8fae4a', '#b8c060')], seed=77)
    lob = [((-length / 2 + i * length / 5 + 0.4, 0, h + 0.05), 0.35) for i in range(5)]
    parts.append(sbk.foliage_cards(name + '_moss', lob, 70, 0.25, moss, seed=seed, normal_blend=0.8, face_camera=0.4, shell=(0.2, 0.7)))
    return sbk.join(parts, name)
