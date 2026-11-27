"""Hour Garden scene in bpy, built with the style-B generator code (look-dev only).

Scene -> Blender mapping: scene (x, y_up, z_depth) -> Blender (x - 9, z_depth, y_up + ground).
Every object of the place is built in all its states once; apply_frame() shows the states the
resolver (hourgarden.py) gives, and adds the cue layers asked for.

Light units (TECH_SPEC 7 scale mapped onto style B): noon sun 10 lux == 7 W/m2 in Blender, so
  K = 0.7 Blender W/m2 per lux;  point of I cd -> P = I * K * 4pi W;  N nits -> emission K * N.
"""
import math
import os
import random
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
SB = os.path.join(os.path.dirname(HERE), 'style_b_fluffy')
os.environ.setdefault('SB_TEX', '/tmp/sunturn-hourlight/tex')
sys.path.insert(0, HERE)
sys.path.insert(0, SB)

import bpy  # noqa: E402  (bpy before bmesh)
import numpy as np  # noqa: E402
from mathutils import Vector, Matrix, noise  # noqa: E402

import texgen as tg  # noqa: E402
import sbk  # noqa: E402
import assets as A  # noqa: E402
import environment as E  # noqa: E402
import characters as C  # noqa: E402
import look as LK  # noqa: E402
import hourgarden as HG  # noqa: E402

K = 0.7
CD = K * 4 * math.pi          # Blender watts per candela
NIT = K                       # emission strength per nit
XOFF = 9.0


def srgb2lin(c):
    return tuple(x / 12.92 if x <= 0.04045 else ((x + 0.055) / 1.055) ** 2.4 for x in c)


def hexlin(h):
    return srgb2lin(tuple(tg.hexc(h)))


CANDLE_WARM = hexlin('#ffb066')


# ------------------------------------------------------------------------------------------
# ground: style-B ground with the cottage yards flattened
# ------------------------------------------------------------------------------------------
def gh(x, y):
    d = abs(y - E.path_center(x))
    verge = min(max((d - 0.9) / 1.2, 0), 1)
    yard = 0.25 if 1.0 < y < 7.0 else 1.0
    z = (noise.noise(Vector((x * 0.35, y * 0.35, 1.7))) * 0.18 + noise.noise(Vector((x * 1.1, y * 1.1, 4.2))) * 0.05) * verge * yard
    return z + verge * 0.06 - (1 - verge) * 0.02 + max(y - 8, 0) * 0.05


E.ground_height = gh  # every style-B environment builder now uses this ground


def B(x, y, z):
    """scene point (on top of the local ground) -> Blender Vector"""
    bx, by = x - XOFF, z
    return Vector((bx, by, y + gh(bx, by)))


def build_ground():
    (x0, x1), (ty0, ty1) = E.GROUND_EXT
    y0, y1 = -14.0, ty1          # extended toward the camera (20 m away): v clamps to the grass row
    p = os.path.join(sbk.TEX_DIR, 'ground.jpg')
    m = sbk.make_mat('ground.opaque', image=sbk.load_image(p), rough=0.95)
    nx, ny = 160, 140
    verts, faces, uvs = [], [], []
    for j in range(ny + 1):
        for i in range(nx + 1):
            x = x0 + (x1 - x0) * i / nx; y = y0 + (y1 - y0) * j / ny
            verts.append((x, y, gh(x, y)))
    for j in range(ny):
        for i in range(nx):
            a = j * (nx + 1) + i
            faces.append((a, a + 1, a + nx + 2, a + nx + 1))
            for (ii, jj) in ((i, j), (i + 1, j), (i + 1, j + 1), (i, j + 1)):
                yy = y0 + (y1 - y0) * jj / ny
                vv = (yy - ty0) / (ty1 - ty0)
                if vv < 0.02:
                    vv = 0.02 + 0.03 * ((yy * 0.37) % 1.0)
                uvs.append((ii / nx, vv))
    # foreground falloff: the lawn darkens and cools toward the camera so the play band pops
    nt = m.node_tree
    bs = nt.nodes.get('Principled BSDF')
    ti = [n for n in nt.nodes if n.type == 'TEX_IMAGE'][0]
    tc = nt.nodes.new('ShaderNodeTexCoord')
    sep = nt.nodes.new('ShaderNodeSeparateXYZ')
    nt.links.new(tc.outputs['Object'], sep.inputs[0])
    mr = nt.nodes.new('ShaderNodeMapRange')
    mr.inputs['From Min'].default_value = -2.2; mr.inputs['From Max'].default_value = -10.0
    mr.inputs['To Min'].default_value = 0.0; mr.inputs['To Max'].default_value = 1.0
    nt.links.new(sep.outputs['Y'], mr.inputs['Value'])
    mix = nt.nodes.new('ShaderNodeMix'); mix.data_type = 'RGBA'; mix.blend_type = 'MULTIPLY'
    mix.inputs['B'].default_value = (0.42, 0.5, 0.52, 1)
    nt.links.new(mr.outputs['Result'], mix.inputs['Factor'])
    nt.links.new(ti.outputs['Color'], mix.inputs['A'])
    nt.links.new(mix.outputs['Result'], bs.inputs['Base Color'])
    return sbk.obj_from_pydata('ground', verts, faces, uvs, m)


# ------------------------------------------------------------------------------------------
# textures and materials of this scene
# ------------------------------------------------------------------------------------------
HG_SW = [('#4a6cf0', '#5a7cff'),   # 0 morning-glory blue
         ('#f6f2ff', '#e8e4ff'),   # 1 glory throat white
         ('#7a6a8a', '#6a5a7a'),   # 2 glory bud (shut, muted)
         ('#4f8a3a', '#3f7a30'),   # 3 leaf green
         ('#e0307e', '#d02870'),   # 4 aksam magenta
         ('#f6c63a', '#ecb82a'),   # 5 aksam yellow
         ('#8a3a5a', '#7a3050'),   # 6 aksam bud (shut)
         ('#f4efe4', '#e8e0d0'),   # 7 sheet white
         ('#e9a3a0', '#dc9490'),   # 8 sheet rose
         ('#7fa6d6', '#6f96c6'),   # 9 sheet blue
         ('#cdb48a', '#bca27a'),   # 10 rope
         ('#7a5236', '#6a4630'),   # 11 wood
         ('#2e2a30', '#26222a'),   # 12 iron / eye
         ('#e6eefc', '#d8e4f8'),   # 13 frost
         ('#e2863a', '#d27832'),   # 14 ginger
         ('#f3e3c3', '#e8d6b0')]   # 15 cream


def hsw(i):
    return sbk.cell(i, 4, (0, 0, 1, 1))


def hg_mats():
    img = A.cached_atlas('hg_swatches.jpg', lambda: tg.paint_swatches(HG_SW, grid=4, size=512, seed=91))
    m = sbk.make_mat('hg.opaque', image=img, rough=0.75)
    cloth = sbk.make_mat('hg.cloth', image=img, rough=0.9, double_sided=True)
    return m, cloth


def frost_texture():
    def paint():
        rng = np.random.default_rng(5)
        s = 512
        n1 = tg.value_noise(s, s, 8, rng, 4)
        n2 = tg.value_noise(s, s, 40, rng, 3)
        ys, xs = np.mgrid[0:s, 0:s].astype(np.float32)
        d = np.sqrt(((xs - s / 2) / (s / 2)) ** 2 + ((ys - s / 2) / (s / 2)) ** 2)
        a = ((1 - d) * 1.6 + (n1 - 0.5) * 1.1 + (n2 - 0.5) * 0.5) > 0.35
        col = np.stack([0.86 + 0.1 * n2, 0.91 + 0.07 * n2, 0.98 + 0.02 * n2], -1)
        spark = rng.random((s, s)) > 0.996
        col[spark] = 1.0
        col *= (0.9 + 0.1 * n1)[..., None]
        return np.concatenate([np.clip(col, 0, 1), a[..., None].astype(np.float32)], -1)
    p = os.path.join(sbk.TEX_DIR, 'hg_frost.png')
    if not os.path.exists(p):
        tg.save(paint(), 'hg_frost.png')
    return sbk.load_image(p)


def smoke_texture():
    p = os.path.join(sbk.TEX_DIR, 'hg_smoke.png')
    if not os.path.exists(p):
        rng = np.random.default_rng(9)
        s = 256
        n = tg.value_noise(s, s, 5, rng, 4)
        ys, xs = np.mgrid[0:s, 0:s].astype(np.float32)
        d = np.sqrt(((xs - s / 2) / (s / 2)) ** 2 + ((ys - s / 2) / (s / 2)) ** 2)
        a = np.clip((1 - d) * 1.4 - 0.1 + (n - 0.5) * 0.9, 0, 1) ** 1.3
        col = np.ones((s, s, 3), np.float32) * (0.85 + 0.15 * n[..., None])
        tg.save(np.concatenate([col, a[..., None]], -1), 'hg_smoke.png')
    return sbk.load_image(p)


def soft_alpha_mat(name, img, color, alpha_mul=0.6, rough=1.0):
    """Lit, softly transparent card (smoke). Look-dev only (not glTF MASK)."""
    m = bpy.data.materials.new(name)
    nt = m.node_tree
    bs = nt.nodes.get('Principled BSDF')
    ti = nt.nodes.new('ShaderNodeTexImage'); ti.image = img
    mul = nt.nodes.new('ShaderNodeMath'); mul.operation = 'MULTIPLY'; mul.inputs[1].default_value = alpha_mul
    nt.links.new(ti.outputs['Alpha'], mul.inputs[0])
    nt.links.new(mul.outputs[0], bs.inputs['Alpha'])
    bs.inputs['Base Color'].default_value = (*color, 1)
    bs.inputs['Roughness'].default_value = rough
    m.use_backface_culling = False
    return m


def emit_mat(name, color, strength):
    m = bpy.data.materials.new(name)
    nt = m.node_tree
    for n in list(nt.nodes):
        nt.nodes.remove(n)
    out = nt.nodes.new('ShaderNodeOutputMaterial')
    em = nt.nodes.new('ShaderNodeEmission')
    em.inputs['Color'].default_value = (*color, 1)
    em.inputs['Strength'].default_value = strength
    nt.links.new(em.outputs[0], out.inputs[0])
    return m


def glass_mat(name):
    """Lamp / lantern glass: Principled with a constant emission we set per frame."""
    m = bpy.data.materials.new(name)
    bs = m.node_tree.nodes.get('Principled BSDF')
    bs.inputs['Base Color'].default_value = (0.75, 0.72, 0.62, 1)
    bs.inputs['Roughness'].default_value = 0.25
    return m


def set_emit(mat, color, strength, base=None):
    bs = mat.node_tree.nodes.get('Principled BSDF')
    if bs is None:
        em = [n for n in mat.node_tree.nodes if n.type == 'EMISSION'][0]
        em.inputs['Color'].default_value = (*color, 1); em.inputs['Strength'].default_value = strength
        return
    for l in list(bs.inputs['Emission Color'].links):
        mat.node_tree.links.remove(l)
    bs.inputs['Emission Color'].default_value = (*color, 1)
    bs.inputs['Emission Strength'].default_value = strength
    if base is not None:
        for l in list(bs.inputs['Base Color'].links):
            mat.node_tree.links.remove(l)
        bs.inputs['Base Color'].default_value = (*base, 1)


# ------------------------------------------------------------------------------------------
# cottage (adapted from style-B build_cottage: 4 m wide, door left, window right of centre,
# no roof chimney - the stovepipe carries the smoke)
# ------------------------------------------------------------------------------------------
DOOR_X, WIN_X, WIN_W, WIN_H = -1.0, 0.15, 0.86, 0.86


def build_cottage(name, win_mat, seed=1, W=4.0, D=3.0, H=2.6):
    rng = random.Random(seed)
    img = A.cached_atlas('cottage_atlas.jpg', A.cottage_atlas)
    mat = sbk.make_mat('cottage.opaque', image=img, rough=0.85)
    leaves = A.leaf_material('cottage_vine', A.LEAF_PAL_BUSH, seed=42)
    sw = A.sw
    QA, QB, QC = A.QA, A.QB, A.QC
    parts = []
    walls = sbk.box(name + '_walls', (W, D, H), loc=(0, 0, H / 2), bevel=0.09, segs=3, mat=mat)
    cut = sbk.box('cut_door', (0.96, 0.5, 1.85), loc=(DOOR_X, -D / 2, 0.925), bevel=0.0)
    arch = sbk.cyl('cut_arch', 0.48, 0.48, 0.5, loc=(DOOR_X, -D / 2, 1.85), rot=(math.pi / 2, 0, 0), segs=16)
    sbk.boolean(walls, cut); sbk.boolean(walls, arch)
    cutw = sbk.box('cut_win', (WIN_W + 0.1, 0.36, WIN_H + 0.1), loc=(WIN_X, -D / 2, 1.6), bevel=0.0)
    sbk.boolean(walls, cutw)
    sbk.wonk(walls, amp=0.035, freq=0.7, seed=seed, lean=(0.01, 0.0))
    sbk.uv_box(walls, QA)
    parts.append(walls)
    rh = 1.2
    for sx in (-1, 1):
        x = sx * (W / 2 - 0.06)
        v = [(x - 0.06 * sx, -D / 2 + 0.02, H - 0.02), (x - 0.06 * sx, D / 2 - 0.02, H - 0.02), (x - 0.06 * sx, 0, H + rh),
             (x + 0.06 * sx, -D / 2 + 0.02, H - 0.02), (x + 0.06 * sx, D / 2 - 0.02, H - 0.02), (x + 0.06 * sx, 0, H + rh)]
        f = [(0, 1, 2), (5, 4, 3), (0, 3, 4, 1), (1, 4, 5, 2), (2, 5, 3, 0)]
        g = sbk.obj_from_pydata(name + f'_gable{sx}', v, f, mat=mat, smooth=False)
        sbk.uv_box(g, (QA[0], QA[1] + 0.25, QA[2], QA[3]))
        parts.append(g)
    for sx in (-1, 1):
        z = 0.0; k = 0
        while z < H - 0.2:
            h = rng.uniform(0.32, 0.42)
            long = 0.56 if k % 2 == 0 else 0.38
            q = sbk.box(name + f'_q{sx}{k}', (0.28 if k % 2 else long, 0.28 if k % 2 == 0 else long * 0.8, h - 0.04),
                        loc=(sx * (W / 2 - (0.28 if k % 2 else long) / 2 + 0.06), -D / 2 + 0.12 + (0 if k % 2 == 0 else 0.1), z + h / 2),
                        bevel=0.06, segs=2, mat=mat)
            sbk.wonk(q, 0.015, 2.0, seed + k); sbk.uv_box(q, sw(4)); parts.append(q)
            z += h; k += 1
    x = -W / 2 + 0.1
    while x < W / 2 - 0.1:
        w = rng.uniform(0.35, 0.6)
        if abs(x + w / 2 - DOOR_X) > 0.6:
            p = sbk.box(name + f'_pl{x:.2f}', (w - 0.03, 0.16, rng.uniform(0.2, 0.28)), loc=(x + w / 2, -D / 2 - 0.02, 0.1),
                        bevel=0.05, segs=2, mat=mat)
            sbk.wonk(p, 0.012, 2.5, int(x * 10)); sbk.uv_box(p, sw(11)); parts.append(p)
        x += w
    door = sbk.box(name + '_door', (0.9, 0.1, 1.85), loc=(DOOR_X, -D / 2 + 0.2, 0.925), bevel=0.03, mat=mat)
    sbk.uv_box(door, QC); parts.append(door)
    dtop = sbk.half_disc(name + '_doortop', 0.45, 0.1, (DOOR_X, -D / 2 + 0.2, 1.849), mat=mat, segs=16)
    sbk.uv_box(dtop, QC); parts.append(dtop)
    for zz in (0.45, 1.45):
        st = sbk.box(name + f'_strap{zz}', (0.76, 0.03, 0.07), loc=(DOOR_X - 0.05, -D / 2 + 0.14, zz), bevel=0.012, mat=mat)
        sbk.uv_fill(st, sw(0)); parts.append(st)
    knob = sbk.sphere(name + '_knob', 0.055, loc=(DOOR_X + 0.28, -D / 2 + 0.12, 1.0), segs=10, rings=6, mat=mat)
    sbk.uv_fill(knob, sw(0)); parts.append(knob)
    for i in range(9):
        a = math.pi * (i + 0.5) / 9
        r = 0.6
        v = sbk.box(name + f'_vs{i}', (0.19, 0.2, 0.22), loc=(DOOR_X + math.cos(a) * r, -D / 2 - 0.03, 1.85 + math.sin(a) * r),
                    rot=(0, -(a - math.pi / 2), 0), bevel=0.05, mat=mat)
        sbk.uv_box(v, sw(4)); parts.append(v)
    step = sbk.box(name + '_step', (1.3, 0.5, 0.16), loc=(DOOR_X, -D / 2 - 0.2, 0.06), bevel=0.05, mat=mat)
    sbk.wonk(step, 0.02, 1.5, 9); sbk.uv_box(step, sw(11)); parts.append(step)
    # window frame (the glass is a separate object so it can change per frame)
    for (sx_, sz_, lx, lz) in [(WIN_W + 0.26, 0.14, 0, 0.5), (WIN_W + 0.16, 0.12, 0, -0.5), (0.14, WIN_H + 0.14, -0.5, 0),
                               (0.14, WIN_H + 0.14, 0.5, 0), (0.06, WIN_H + 0.04, 0, 0), (WIN_W + 0.02, 0.06, 0, 0.03)]:
        b = sbk.box(name + f'_wf{lx}{lz}', (sx_, 0.12, sz_),
                    loc=(WIN_X + lx * (WIN_W + 0.12), -D / 2 + 0.07 if sx_ > 0.1 and sz_ > 0.1 else -D / 2 + 0.12, 1.6 + lz * (WIN_H + 0.06)),
                    bevel=0.03, mat=mat)
        sbk.uv_fill(b, sw(14)); parts.append(b)
    sill = sbk.box(name + '_sill', (WIN_W + 0.4, 0.3, 0.1), loc=(WIN_X, -D / 2 - 0.06, 1.12), bevel=0.04, mat=mat)
    sbk.wonk(sill, 0.012, 2, 3); sbk.uv_box(sill, sw(4)); parts.append(sill)
    for sx in (-1, 1):
        sh = sbk.box(name + f'_sh{sx}', (0.46, 0.06, 0.94), loc=(0, 0, 0), bevel=0.02, mat=mat)
        sbk.uv_box(sh, (QC[0] + 0.05, QC[1] + 0.05, QC[0] + 0.3, QC[1] + 0.45))
        hinge = (WIN_X + sx * (WIN_W / 2 + 0.12), -D / 2 - 0.02, 1.6)
        sbk.move(sh, loc=(hinge[0] + sx * 0.23, -D / 2 - 0.04, 1.6))
        sbk.move(sh, rot=(0, 0, -sx * math.radians(35)), pivot=hinge)
        for zz in (-0.28, 0.28):
            bt = sbk.box(name + f'_bt{sx}{zz}', (0.42, 0.03, 0.06), loc=(hinge[0] + sx * 0.25, -D / 2 - 0.08, 1.6 + zz), bevel=0.01, mat=mat)
            sbk.move(bt, rot=(0, 0, -sx * math.radians(35)), pivot=hinge)
            sbk.uv_fill(bt, sw(9)); parts.append(bt)
        parts.append(sh)
    ang = math.atan2(rh, D / 2)
    slope = math.hypot(D / 2, rh) + 0.45
    for sy in (-1, 1):
        cy_ = sy * (D / 4 + 0.12); cz_ = H + rh / 2 - 0.05
        slab = sbk.box(name + f'_roof{sy}', (W + 0.7, slope, 0.2), loc=(0, 0, 0), bevel=0.06, segs=2, mat=mat)
        sbk.uv_box(slab, QB)
        sbk.move(slab, rot=(sy * ang, 0, 0)); sbk.move(slab, loc=(0, cy_ + sy * 0.12, cz_ + 0.12))
        parts.append(slab)
        nrow = 6
        for r in range(nrow):
            t = (r + 0.5) / nrow
            strip = sbk.box(name + f'_row{sy}{r}', (W + 0.72, 0.2, 0.09), loc=(0, 0, 0), bevel=0.04, segs=2, mat=mat)
            sbk.uv_box(strip, (QB[0], QB[1] + 0.06 * r, QB[2], QB[1] + 0.06 * r + 0.06))
            sbk.move(strip, loc=(0, sy * (-slope / 2 + t * slope), 0.13))
            sbk.move(strip, rot=(sy * ang, 0, 0)); sbk.move(strip, loc=(0, cy_ + sy * 0.12, cz_ + 0.12))
            sbk.wonk(strip, 0.02, 1.2, r + sy * 7 + seed)
            parts.append(strip)
    nb = 8
    for i in range(nb):
        x = -W / 2 - 0.3 + (W + 0.6) * (i + 0.5) / nb
        rb = sbk.cyl(name + f'_ridge{i}', 0.16, 0.13, (W + 0.6) / nb + 0.05, loc=(x, 0, H + rh + 0.18), rot=(0, math.pi / 2, 0), segs=10, mat=mat)
        sbk.uv_box(rb, (QB[0], QB[3] - 0.1, QB[2], QB[3])); parts.append(rb)
    for i in range(5):
        x = -W / 2 + 0.3 + i * (W - 0.6) / 4
        be = sbk.box(name + f'_beam{i}', (0.13, 0.5, 0.13), loc=(x, -D / 2 - 0.05, H - 0.02), bevel=0.03, mat=mat)
        sbk.uv_fill(be, sw(9)); parts.append(be)
    body = sbk.join(parts, name)
    lobes = []
    x, z = -1.82, 0.2
    for i in range(8):
        lobes.append(((x, -D / 2 - 0.12, z), 0.24 + 0.05 * math.sin(i + seed)))
        x += rng.uniform(-0.1, 0.08); z += 0.3
    vine = sbk.foliage_cards(name + '_vine', lobes, 110, 0.28, leaves, seed=seed + 5, normal_blend=0.75, face_camera=0.75, shell=(0.2, 1.0))
    body = sbk.join([body, vine], name)
    glass = sbk.box(name + '_glass', (WIN_W, 0.06, WIN_H), loc=(WIN_X, -D / 2 + 0.16, 1.6), bevel=0.01, mat=win_mat)
    return body, glass, D


# ------------------------------------------------------------------------------------------
# objects of the place (each built in all its states)
# ------------------------------------------------------------------------------------------
def trumpet(name, r, depth, mat, region, tilt=60, throat=None):
    prof = [(r * 0.1, 0), (r * 0.22, depth * 0.45), (r * 0.6, depth * 0.85), (r, depth), (r * 0.98, depth * 1.03)]
    t = sbk.lathe(name, prof, segs=10, mat=mat, close_top=False, close_bottom=True)
    sbk.uv_fill(t, region)
    parts = [t]
    if throat is not None:
        th = sbk.cyl(name + 'th', r * 0.3, r * 0.3, 0.004, loc=(0, 0, depth * 0.9), segs=8, mat=mat)
        sbk.uv_fill(th, throat); parts.append(th)
    ob = sbk.join(parts, name) if len(parts) > 1 else t
    sbk.move(ob, rot=(math.radians(tilt), 0, 0))
    return ob


def build_window_box(name, base):
    """Terracotta window box with morning-glory leaves; returns (box+leaves, open flowers, shut buds)."""
    m, _ = hg_mats()
    pm, _, _ = A.prop_mats()
    rng = random.Random(hash(name) % 1000)
    parts = []
    bx = sbk.box(name + '_box', (1.0, 0.24, 0.2), loc=(0, 0, 0), bevel=0.03, mat=pm)
    sbk.uv_fill(bx, A.psw(1)); parts.append(bx)
    for i in range(14):
        x = -0.46 + i * 0.071 + rng.uniform(-0.02, 0.02)
        lf = sbk.sphere(name + f'_lf{i}', 0.065, loc=(x, -0.04 + rng.uniform(-0.04, 0.04), 0.12 + rng.uniform(0, 0.06)),
                        scale=(1, 0.55, 0.9), rot=(0.3, 0, rng.uniform(-0.5, 0.5)), segs=8, rings=5, mat=m)
        sbk.uv_fill(lf, hsw(3)); parts.append(lf)
    for i in range(5):   # trailing leaves down the front
        x = -0.4 + i * 0.2 + rng.uniform(-0.03, 0.03)
        for k in range(2):
            lf = sbk.sphere(name + f'_tl{i}{k}', 0.05, loc=(x + k * 0.03, -0.14, -0.06 - k * 0.09), scale=(1, 0.5, 0.9), segs=8, rings=5, mat=m)
            sbk.uv_fill(lf, hsw(3)); parts.append(lf)
    body = sbk.join(parts, name + '_body')
    opn, sht = [], []
    for i in range(9):
        x = -0.42 + i * 0.105 + rng.uniform(-0.015, 0.015)
        z = 0.17 + rng.uniform(0, 0.07)
        f = trumpet(name + f'_fo{i}', 0.072, 0.06, m, hsw(0), tilt=rng.uniform(55, 75), throat=hsw(1))
        sbk.move(f, loc=(x, -0.1, z)); opn.append(f)
        b = sbk.cyl(name + f'_fb{i}', 0.015, 0.003, 0.06, loc=(x, -0.05, z + 0.0), rot=(rng.uniform(-0.3, 0.3), rng.uniform(-0.3, 0.3), 0), segs=6, mat=m)
        sbk.uv_fill(b, hsw(2)); sht.append(b)
    o = sbk.join(opn, name + '_open'); s = sbk.join(sht, name + '_shut')
    for ob in (body, o, s):
        sbk.move(ob, loc=tuple(base))
    return body, o, s


def build_aksam(name, base, potted=False):
    """Akşam sefasi (four o'clocks): leafy clump, magenta+yellow trumpets open / dark buds shut."""
    m, _ = hg_mats()
    pm, _, _ = A.prop_mats()
    rng = random.Random(abs(hash(name)) % 1000)
    leaves = A.leaf_material('aksam_foliage', A.LEAF_PAL_BUSH, seed=58)
    parts = []
    z0 = 0.0
    r = 0.26
    if potted:
        pot = sbk.lathe(name + '_pot', [(0, 0), (0.15, 0), (0.2, 0.3), (0.23, 0.31), (0.23, 0.36), (0.2, 0.35)], segs=16, mat=pm,
                        region=A.psw(1), close_top=True)
        sbk.uv_fill(pot, A.psw(1)); sbk.wonk(pot, 0.006, 3, 2); parts.append(pot)
        z0 = 0.33; r = 0.24
    lobes = [((0, 0, z0 + r * 0.8), r), ((-r * 0.6, 0.02, z0 + r * 0.6), r * 0.7), ((r * 0.6, -0.02, z0 + r * 0.65), r * 0.7)]
    bush = sbk.foliage_cards(name + '_leaves', lobes, 120, 0.2, leaves, seed=rng.randrange(99), normal_blend=0.85, face_camera=0.45, shell=(0.5, 1.0))
    parts.append(bush)
    body = sbk.join(parts, name + '_body')
    opn, sht = [], []
    for i in range(14):
        a = rng.uniform(-1.3, 1.3)
        x = math.sin(a) * r * 1.05 + rng.uniform(-0.05, 0.05)
        z = z0 + r * 0.8 + math.cos(a) * r * 0.85 + rng.uniform(-0.03, 0.06)
        y = -r * 0.55 + rng.uniform(-0.05, 0.08)
        f = trumpet(name + f'_fo{i}', 0.045, 0.05, m, hsw(4 if i % 3 else 5), tilt=rng.uniform(30, 70))
        sbk.move(f, rot=(0, 0, rng.uniform(-0.5, 0.5)))
        sbk.move(f, loc=(x, y, z)); opn.append(f)
        b = sbk.cyl(name + f'_fb{i}', 0.012, 0.003, 0.06, loc=(x, y + 0.03, z), rot=(rng.uniform(-0.4, 0.4), rng.uniform(-0.4, 0.4), 0), segs=6, mat=m)
        sbk.uv_fill(b, hsw(6)); sht.append(b)
    o = sbk.join(opn, name + '_open'); s = sbk.join(sht, name + '_shut')
    for ob in (body, o, s):
        sbk.move(ob, loc=tuple(base))
    return body, o, s


def _sph(n, r, loc, sc, sw_i, m, rot=(0, 0, 0)):
    o = sbk.sphere(n, r, loc=loc, scale=sc, rot=rot, segs=14, rings=9, mat=m)
    sbk.uv_fill(o, hsw(sw_i))
    return o


def _cone(n, r, h, loc, rot, sw_i, m):
    o = sbk.cyl(n, r, 0.004, h, loc=loc, rot=rot, segs=6, mat=m)
    sbk.uv_fill(o, hsw(sw_i))
    return o


def build_cat_sit(name):
    m, _ = hg_mats()
    P = [_sph(name + 'b', 0.12, (0, 0.02, 0.17), (1, 0.9, 1.4), 14, m),
         _sph(name + 'ch', 0.07, (0, -0.075, 0.21), (1, 0.6, 1.3), 15, m),
         _sph(name + 'h', 0.095, (0, -0.03, 0.385), (1.12, 1, 0.92), 14, m),
         _sph(name + 'mz', 0.042, (0, -0.11, 0.362), (1.25, 0.7, 0.8), 15, m),
         _cone(name + 'e1', 0.04, 0.075, (-0.058, -0.02, 0.47), (0, -0.3, 0), 14, m),
         _cone(name + 'e2', 0.04, 0.075, (0.058, -0.02, 0.47), (0, 0.3, 0), 14, m),
         _sph(name + 'y1', 0.016, (-0.036, -0.115, 0.4), (1, 0.6, 1.2), 12, m),
         _sph(name + 'y2', 0.016, (0.036, -0.115, 0.4), (1, 0.6, 1.2), 12, m),
         _sph(name + 'p1', 0.035, (-0.045, -0.1, 0.025), (1, 1.3, 0.7), 15, m),
         _sph(name + 'p2', 0.035, (0.045, -0.1, 0.025), (1, 1.3, 0.7), 15, m)]
    for k, x in enumerate((-0.045, 0.045)):
        leg = sbk.cyl(name + f'l{k}', 0.03, 0.028, 0.16, loc=(x, -0.085, 0.1), segs=8, mat=m)
        sbk.uv_fill(leg, hsw(14)); P.append(leg)
    tail = sbk.tube(name + 't', [(0.1, 0.06, 0.04), (0.15, -0.04, 0.03), (0.08, -0.14, 0.03), (-0.04, -0.15, 0.03)],
                    [0.032, 0.03, 0.028, 0.022], sides=8, mat=m)
    sbk.uv_fill(tail, hsw(14)); P.append(tail)
    return sbk.join(P, name)


def build_cat_sprawl(name):
    m, _ = hg_mats()
    P = [_sph(name + 'b', 0.2, (0, 0, 0.1), (1.35, 0.72, 0.5), 14, m),
         _sph(name + 'bl', 0.16, (0.02, -0.02, 0.15), (1.15, 0.6, 0.38), 15, m),
         _sph(name + 'h', 0.095, (-0.3, -0.02, 0.09), (1, 1, 0.9), 14, m),
         _sph(name + 'mz', 0.04, (-0.37, -0.05, 0.07), (1, 1, 0.8), 15, m),
         _cone(name + 'e1', 0.038, 0.07, (-0.33, -0.09, 0.02), (0, math.radians(200), 0.6), 14, m),
         _cone(name + 'e2', 0.038, 0.07, (-0.38, 0.04, 0.03), (0, math.radians(220), -0.4), 14, m)]
    for k, (x, y) in enumerate(((-0.14, -0.07), (-0.14, 0.07), (0.15, -0.07), (0.15, 0.07))):
        top = (x + (0.05 if x > 0 else -0.06), y * 1.3, 0.33)
        leg = sbk.tube(name + f'l{k}', [(x, y, 0.14), top], [0.032, 0.028], sides=8, mat=m)
        sbk.uv_fill(leg, hsw(14)); P.append(leg)
        P.append(_sph(name + f'pw{k}', 0.034, top, (1, 1, 1), 15, m))
    tail = sbk.tube(name + 't', [(0.26, 0, 0.08), (0.4, -0.06, 0.04), (0.5, -0.16, 0.03)], [0.034, 0.03, 0.024], sides=8, mat=m)
    sbk.uv_fill(tail, hsw(14)); P.append(tail)
    return sbk.join(P, name)


def build_cat_eat(name):
    m, _ = hg_mats()
    P = [_sph(name + 'b', 0.18, (0.04, 0.02, 0.15), (1.3, 0.8, 0.7), 14, m),
         _sph(name + 'h', 0.09, (-0.24, -0.02, 0.1), (1, 1, 0.92), 14, m),
         _cone(name + 'e1', 0.038, 0.07, (-0.25, -0.07, 0.18), (0.3, -0.5, 0), 14, m),
         _cone(name + 'e2', 0.038, 0.07, (-0.25, 0.04, 0.18), (-0.3, -0.5, 0), 14, m)]
    for k, (x, y) in enumerate(((-0.12, -0.07), (-0.12, 0.07), (0.17, -0.07), (0.17, 0.07))):
        leg = sbk.cyl(name + f'l{k}', 0.032, 0.03, 0.12, loc=(x, y, 0.06), segs=8, mat=m)
        sbk.uv_fill(leg, hsw(14)); P.append(leg)
    tail = sbk.tube(name + 't', [(0.25, 0.02, 0.2), (0.33, 0.02, 0.33), (0.29, 0.0, 0.45)], [0.034, 0.03, 0.024], sides=8, mat=m)
    sbk.uv_fill(tail, hsw(14)); P.append(tail)
    bowl = sbk.lathe(name + 'bw', [(0, 0), (0.07, 0), (0.1, 0.05), (0.09, 0.055)], segs=14, mat=m, close_top=True)
    sbk.uv_fill(bowl, hsw(0)); sbk.move(bowl, loc=(-0.36, -0.03, 0)); P.append(bowl)
    return sbk.join(P, name)


def build_cat_curled(name):
    m, _ = hg_mats()
    ob = A.build_cat(name)
    return ob


def build_figure(name):
    """A woman in a headscarf at the window, head and shoulders (early riser)."""
    m, _ = hg_mats()
    lm = bpy.data.materials.get('chr_lale.opaque')
    P = [_sph(name + 'sh', 0.2, (0, 0.03, -0.2), (1.05, 0.5, 0.55), 9, m),
         _sph(name + 'nk', 0.05, (0, 0.02, -0.05), (1, 1, 1.2), 15, m),
         _sph(name + 'hd', 0.1, (0, 0, 0.06), (0.95, 0.9, 1.05), 15, m),
         _sph(name + 'sc', 0.118, (0, 0.02, 0.09), (1.0, 0.95, 1.0), 4, m),
         _sph(name + 'y1', 0.012, (-0.035, -0.09, 0.07), (1, 0.6, 1.2), 12, m),
         _sph(name + 'y2', 0.012, (0.035, -0.09, 0.07), (1, 0.6, 1.2), 12, m),
         _sph(name + 'cup', 0.04, (0.12, -0.08, -0.14), (1, 1, 1.1), 7, m)]
    # cut the scarf open at the face
    cut = sbk.sphere('fcut', 0.085, loc=(0, -0.1, 0.04), scale=(1, 1, 1.2), segs=12, rings=8)
    sbk.boolean(P[3], cut)
    return sbk.join(P, name)


def build_frost(name, center, rx=1.55, rz=0.85):
    """Rimed ground crust + frosted grass blades, conforming to the ground."""
    img = frost_texture()
    m = sbk.make_mat('hg.frost', image=img, rough=0.45, alpha_clip=True)
    n = 26
    verts, faces, uvs = [], [], []
    cx, cy = center
    for j in range(n + 1):
        for i in range(n + 1):
            u, v = i / n, j / n
            x = cx + (u - 0.5) * 2 * rx; y = cy + (v - 0.5) * 2 * rz
            verts.append((x, y, gh(x, y) + 0.025))
    for j in range(n):
        for i in range(n):
            a = j * (n + 1) + i
            faces.append((a, a + 1, a + n + 2, a + n + 1))
            for (ii, jj) in ((i, j), (i + 1, j), (i + 1, j + 1), (i, j + 1)):
                uvs.append((ii / n, jj / n))
    crust = sbk.obj_from_pydata(name + '_crust', verts, faces, uvs, m)
    # frosted tufts
    gimg = sbk.load_image(os.path.join(sbk.TEX_DIR, 'grass_atlas.png'))
    fm = bpy.data.materials.get('hg.frostgrass')
    if fm is None:
        fm = bpy.data.materials.new('hg.frostgrass')
        nt = fm.node_tree; bs = nt.nodes.get('Principled BSDF')
        ti = nt.nodes.new('ShaderNodeTexImage'); ti.image = gimg
        mix = nt.nodes.new('ShaderNodeMix'); mix.data_type = 'RGBA'; mix.inputs['Factor'].default_value = 0.72
        mix.inputs['B'].default_value = (0.82, 0.88, 0.98, 1)
        nt.links.new(ti.outputs['Color'], mix.inputs['A']); nt.links.new(mix.outputs['Result'], bs.inputs['Base Color'])
        rnd = nt.nodes.new('ShaderNodeMath'); rnd.operation = 'ROUND'
        nt.links.new(ti.outputs['Alpha'], rnd.inputs[0]); nt.links.new(rnd.outputs[0], bs.inputs['Alpha'])
        bs.inputs['Roughness'].default_value = 0.5
        fm.use_backface_culling = False
    rng = random.Random(abs(hash(name)) % 997)
    cards = []
    for i in range(46):
        a = rng.uniform(0, 2 * math.pi); rr = math.sqrt(rng.random()) * 0.85
        x = cx + math.cos(a) * rr * rx; y = cy + math.sin(a) * rr * rz
        h = rng.uniform(0.16, 0.3)
        cards.append(sbk.card_cross('fg', (x, y, gh(x, y) - 0.01), h, h * 1.2, fm, (0, 0.5, 0.5, 1), rot=rng.uniform(0, 3), n=2, normal_up=0.9))
    tufts = sbk.mesh_from_cards(name + '_tufts', cards, fm)
    tufts.visible_shadow = False
    return sbk.join([crust, tufts], name)


def build_laundry(name, x0, x1, y_line, depth):
    """Posts and line (always) + sheets (out)."""
    m, cloth = hg_mats()
    parts = []
    for x in (x0, x1):
        p = sbk.box(name + f'_post{x}', (0.08, 0.08, y_line + 0.15), loc=(x, depth, (y_line + 0.15) / 2), bevel=0.02, mat=m)
        sbk.wonk(p, 0.01, 2, int(x * 10)); sbk.uv_fill(p, hsw(11)); parts.append(p)
        cb = sbk.box(name + f'_cb{x}', (0.06, 0.32, 0.06), loc=(x, depth, y_line + 0.02), bevel=0.015, mat=m)
        sbk.uv_fill(cb, hsw(11)); parts.append(cb)
    pts = [(x0 + (x1 - x0) * t, depth - 0.14, y_line - 0.08 * math.sin(math.pi * t)) for t in np.linspace(0, 1, 7)]
    rope = sbk.tube(name + '_rope', pts, [0.012] * 7, sides=5, mat=m)
    sbk.uv_fill(rope, hsw(10)); parts.append(rope)
    frame = sbk.join(parts, name + '_frame')
    sheets = []
    span = x1 - x0
    specs = [(0.07, 0.33, 7, 0.62), (0.37, 0.64, 8, 0.7), (0.68, 0.93, 9, 0.56)]
    for k, (a, b, swi, hgt) in enumerate(specs):
        xa, xb = x0 + span * a, x0 + span * b
        nx, nz = 6, 5
        verts, faces, uvs = [], [], []
        for j in range(nz + 1):
            for i in range(nx + 1):
                u, v = i / nx, j / nz
                x = xa + (xb - xa) * u
                tt = (x - x0) / span
                top = y_line - 0.08 * math.sin(math.pi * tt) - 0.01
                z = top - hgt * v - 0.03 * math.sin(u * math.pi) * v
                y = depth - 0.14 + 0.04 * math.sin(u * 7 + k) * v
                verts.append((x, y, z))
        for j in range(nz):
            for i in range(nx):
                a_ = j * (nx + 1) + i
                faces.append((a_, a_ + 1, a_ + nx + 2, a_ + nx + 1))
                for (ii, jj) in ((i, j), (i + 1, j), (i + 1, j + 1), (i, j + 1)):
                    uvs.append(((ii / nx), (jj / nz)))
        sh = sbk.obj_from_pydata(name + f'_sheet{k}', verts, faces, uvs, cloth)
        reg = hsw(swi)
        sbk.uv_fill(sh, reg)
        sheets.append(sh)
        for xx in (xa + 0.03, xb - 0.03):
            tt = (xx - x0) / span
            pg = sbk.box(name + f'_peg{k}{xx:.2f}', (0.025, 0.03, 0.07), loc=(xx, depth - 0.16, y_line - 0.08 * math.sin(math.pi * tt) - 0.01),
                         bevel=0.008, mat=m)
            sbk.uv_fill(pg, hsw(11)); sheets.append(pg)
    out = sbk.join(sheets, name + '_sheets')
    return frame, out


def build_stovepipe(name, base_x, wall_y, h_out=2.2, h_top=3.45, out=0.45):
    """Tin stovepipe out of the front wall, elbow, up past the eave. Returns (pipe, smoke, top)."""
    _, _, brass = A.prop_mats()
    m, _ = hg_mats()
    pts = [(base_x, wall_y + 0.05, h_out), (base_x, wall_y - out + 0.08, h_out), (base_x, wall_y - out, h_out + 0.08),
           (base_x, wall_y - out, h_top)]
    pipe = sbk.tube(name + '_pipe', pts, [0.07] * 4, sides=10, mat=m)
    sbk.uv_fill(pipe, hsw(12))
    hat = sbk.cyl(name + '_hat', 0.13, 0.03, 0.08, loc=(base_x, wall_y - out, h_top + 0.12), segs=10, mat=m)
    sbk.uv_fill(hat, hsw(12))
    pipe = sbk.join([pipe, hat], name + '_pipe')
    top = Vector((base_x, wall_y - out, h_top + 0.12))
    return pipe, top


def build_smoke(name, top, seed=1, n=13, rise=2.1, drift=0.8):
    mat = bpy.data.materials.get('hg.smoke') or soft_alpha_mat('hg.smoke', smoke_texture(), (0.9, 0.9, 0.92), alpha_mul=0.9)
    rng = random.Random(seed)
    verts, faces, uvs = [], [], []
    for i in range(n):
        t = i / (n - 1)
        c = top + Vector((drift * t ** 1.4 + rng.uniform(-0.05, 0.05), rng.uniform(-0.05, 0.05), 0.08 + rise * t))
        s = 0.26 + 0.6 * t
        b = len(verts)
        a = rng.uniform(0, math.pi)
        for (u, v) in ((-1, -1), (1, -1), (1, 1), (-1, 1)):
            du = u * math.cos(a) - v * math.sin(a); dv = u * math.sin(a) + v * math.cos(a)
            verts.append((c.x + du * s * 0.5, c.y - 0.01 * i, c.z + dv * s * 0.5))
        faces.append((b, b + 1, b + 2, b + 3))
        uvs += [(0, 0), (1, 0), (1, 1), (0, 1)]
    ob = sbk.obj_from_pydata(name, verts, faces, uvs, mat, smooth=False)
    ob.visible_shadow = False
    return ob


def build_lamp(name, flame, wall_y, glass_m, flame_m):
    """Bracket lamp: iron arm from the wall, hexagonal lantern hanging with its flame at `flame`."""
    m, _ = hg_mats()
    _, _, brass = A.prop_mats()
    fx, fy, fz = flame
    parts = []
    arm_z = fz + 0.42
    arm = sbk.tube(name + '_arm', [(fx, wall_y + 0.02, arm_z - 0.25), (fx, wall_y - 0.1, arm_z - 0.05), (fx, wall_y - 0.3, arm_z),
                                   (fx, fy, arm_z)], [0.022] * 4, sides=6, mat=m)
    sbk.uv_fill(arm, hsw(12)); parts.append(arm)
    plate = sbk.box(name + '_plate', (0.12, 0.03, 0.3), loc=(fx, wall_y - 0.01, arm_z - 0.15), bevel=0.01, mat=m)
    sbk.uv_fill(plate, hsw(12)); parts.append(plate)
    hook = sbk.cyl(name + '_hook', 0.008, 0.008, 0.12, loc=(fx, fy, arm_z - 0.06), segs=6, mat=m)
    sbk.uv_fill(hook, hsw(12)); parts.append(hook)
    capc = sbk.cyl(name + '_cap', 0.13, 0.03, 0.12, loc=(fx, fy, fz + 0.21), segs=6, mat=brass)
    sbk.uv_fill(capc, A.psw(13)); parts.append(capc)
    bot = sbk.cyl(name + '_bottom', 0.095, 0.105, 0.05, loc=(fx, fy, fz - 0.13), segs=6, mat=brass)
    sbk.uv_fill(bot, A.psw(13)); parts.append(bot)
    for k in range(6):
        a = k * math.pi / 3
        bar = sbk.box(name + f'_bar{k}', (0.018, 0.018, 0.29), loc=(fx + math.cos(a) * 0.1, fy + math.sin(a) * 0.1, fz + 0.01),
                      bevel=0.005, segs=1, mat=brass)
        sbk.uv_fill(bar, A.psw(13)); parts.append(bar)
    body = sbk.join(parts, name)
    glass = sbk.cyl(name + '_glass', 0.092, 0.1, 0.27, loc=(fx, fy, fz + 0.01), segs=6, mat=glass_m)
    fl = sbk.sphere(name + '_flame', 0.022, loc=(fx, fy - 0.0, fz - 0.02), scale=(1, 1, 1.8), segs=8, rings=6, mat=flame_m)
    return body, glass, fl


def build_low_wall(name, x, y0, y1, h=1.0):
    m, _ = A.rock_mat()
    rng = random.Random(4)
    parts = []
    y = y0
    k = 0
    while y < y1 - 0.05:
        d = min(rng.uniform(0.3, 0.5), y1 - y)
        z = 0.0
        while z < h - 0.05:
            hh = min(rng.uniform(0.2, 0.28), h - z + 0.02)
            st = sbk.blob_rock(name + f'_{k}', 0.5, loc=(x + rng.uniform(-0.03, 0.03), y + d / 2, z + hh / 2), scale=(0.36, d * 0.95, hh * 1.05),
                               seed=40 + k, subdiv=1, rough=0.15, flatten_base=False, mat=m)
            sbk.uv_box(st, (A.QC[0], A.QC[1], A.QC[0] + 0.2, A.QC[1] + 0.2))
            parts.append(st)
            z += hh; k += 1
        y += d
    return sbk.join(parts, name)


def build_grass_hg(n=1400, seed=8):
    """Style-B tufts, but nothing tall between the camera and the yards: in front of the
    cottages (|x| < 9, -2.2 < y < 3.2) only short tufts, never on the yard objects."""
    p = os.path.join(sbk.TEX_DIR, 'grass_atlas.png')
    mat = sbk.make_mat('grass.foliage', image=sbk.load_image(p), rough=0.8, alpha_clip=True, spec=0.2)
    rng = random.Random(seed)
    regs = [(0, 0.5, 0.5, 1), (0.5, 0.5, 1, 1), (0, 0, 0.5, 0.5), (0.5, 0, 1, 0.5)]
    cards, centres = [], []
    for _ in range(n // 8):
        cx = rng.uniform(-14, 14)
        if rng.random() < 0.45:
            cy = E.path_center(cx) + rng.choice([-1, 1]) * rng.uniform(1.0, 1.7)
        else:
            cy = rng.uniform(-9.0, 10)
        centres.append((cx, cy, rng.uniform(0.25, 0.8)))
    tries = 0
    while len(cards) < n and tries < n * 12:
        tries += 1
        cx, cy, cr = rng.choice(centres)
        x = cx + rng.gauss(0, cr); y = cy + rng.gauss(0, cr * 0.7)
        d = abs(y - E.path_center(x))
        if d < 0.95 + rng.random() * 0.25:
            continue
        if 1.6 < y < 6.4 and any(abs(x - c) < 2.15 for c in (-6, 0, 6)):
            continue      # cottage footprints and the yard objects
        hgt = rng.uniform(0.22, 0.45) * (1.25 if d > 2.5 else 1.0)
        if abs(x) < 9.5 and -2.6 < y < 3.3:
            hgt = rng.uniform(0.1, 0.2)
        elif y < -2.6:
            hgt *= 0.8
        k = rng.choices([0, 1, 2, 3], [5, 4, 1.4, 1.2])[0]
        cards.append(sbk.card_cross(f'g{len(cards)}', (x, y, gh(x, y) - 0.02), hgt, hgt * 1.25, mat, regs[k], rot=rng.uniform(0, math.pi), n=2,
                                    tilt=rng.uniform(-0.15, 0.15), normal_up=0.92))
    ob = sbk.mesh_from_cards('grass', cards, mat)
    ob.visible_shadow = False
    return ob


def build_flowers_hg(n=150, seed=17):
    """Meadow flower drifts (style-B cards) on the verges and in the foreground, never in a yard."""
    mat = bpy.data.materials.get('grass.foliage')
    rng = random.Random(seed)
    regs = [(0, 0, 0.5, 0.5), (0.5, 0, 1, 0.5)]
    cards = []
    for d in range(16):
        cx = rng.uniform(-11, 11)
        cy = rng.choice([rng.uniform(-6.5, -1.6), rng.uniform(6.5, 9.0)])
        for i in range(n // 16):
            x = cx + rng.gauss(0, 0.6); y = cy + rng.gauss(0, 0.35)
            if abs(y - E.path_center(x)) < 1.2 or (-1.6 < y < 6.4):
                continue
            h = rng.uniform(0.16, 0.28)
            cards.append(sbk.card_cross('f', (x, y, gh(x, y) - 0.02), h, h, mat, regs[d % 2], rot=rng.uniform(0, 3), n=2, normal_up=0.95))
    ob = sbk.mesh_from_cards('flowers', cards, mat)
    ob.visible_shadow = False
    return ob


def build_foreground_hg(seed=12):
    """Foreground frames the corners only (STYLE_DECISION): dark low clumps and ferns at the
    lower corners, kept below the path line, plus a few soft stones."""
    dark = [('#121c22', '#1a2a2a'), ('#18282a', '#22382e'), ('#22382e', '#2e4a32'), ('#2e4a32', '#3e5a36')]
    objs = []
    for k, (x, y, r) in enumerate([(-4.6, -9.3, 0.8), (-3.7, -10.1, 0.5), (4.7, -9.5, 0.85), (3.8, -10.3, 0.45)]):
        b = A.build_bush(f'fg_bush{k}', seed=seed + k, radius=r, n_cards=170, card=0.5, pal=dark)
        sbk.move(b, loc=(x, y, gh(x, y) - 0.35 * r))
        objs.append(b)
    gm = bpy.data.materials.get('grass.foliage')
    rng = random.Random(seed)
    cards = []
    for (cx, cy, n, hmax) in ((-3.9, -8.4, 14, 0.75), (4.0, -8.6, 12, 0.75), (-5.2, -6.8, 8, 0.5), (5.3, -7.0, 8, 0.5), (-0.8, -9.8, 6, 0.45)):
        for i in range(n):
            x = cx + rng.gauss(0, 0.5); y = cy + rng.gauss(0, 0.3)
            hgt = rng.uniform(0.35, hmax)
            cards.append(sbk.card_cross('fg', (x, y, gh(x, y) - 0.05), hgt, hgt * 1.1, gm, (0, 0.5, 0.5, 1),
                                        rot=rng.uniform(0, math.pi), n=2, tilt=rng.uniform(-0.3, 0.3), normal_up=0.3))
    # a soft dark band of ferns along the very bottom edge (<= ~10 % of the frame height)
    for i in range(70):
        x = rng.uniform(-5.2, 5.2); y = rng.uniform(-11.2, -9.9)
        hgt = rng.uniform(0.3, 0.75) * (1.3 if abs(x) > 3.2 else 1.0)
        cards.append(sbk.card_cross('fgb', (x, y, gh(x, y) - 0.05), hgt, hgt * 1.1, gm, (0, 0.5, 0.5, 1),
                                    rot=rng.uniform(0, math.pi), n=2, tilt=rng.uniform(-0.35, 0.35), normal_up=0.2))
    fe = sbk.mesh_from_cards('fg_ferns', cards, gm)
    dm = bpy.data.materials.get('hg.fgfern')
    if dm is None:
        dm = bpy.data.materials.new('hg.fgfern')
        nt = dm.node_tree; bs = nt.nodes.get('Principled BSDF')
        ti = nt.nodes.new('ShaderNodeTexImage'); ti.image = gm.node_tree.nodes['Image Texture'].image
        mul = nt.nodes.new('ShaderNodeMix'); mul.data_type = 'RGBA'; mul.blend_type = 'MULTIPLY'; mul.inputs['Factor'].default_value = 1.0
        mul.inputs['B'].default_value = (0.32, 0.4, 0.38, 1)
        nt.links.new(ti.outputs['Color'], mul.inputs['A']); nt.links.new(mul.outputs['Result'], bs.inputs['Base Color'])
        rnd = nt.nodes.new('ShaderNodeMath'); rnd.operation = 'ROUND'
        nt.links.new(ti.outputs['Alpha'], rnd.inputs[0]); nt.links.new(rnd.outputs[0], bs.inputs['Alpha'])
        dm.use_backface_culling = False
    fe.data.materials[0] = dm
    objs.append(fe)
    m, _ = A.rock_mat()
    for k, (x, y, s) in enumerate([(-4.2, -6.0, 0.3), (-3.8, -5.7, 0.18), (4.4, -6.3, 0.28), (1.6, -7.8, 0.16)]):
        r = sbk.blob_rock(f'fg_rock{k}', s, loc=(x, y, gh(x, y) + s * 0.2), scale=(1.4, 1.0, 0.7), seed=k + 30, subdiv=2, rough=0.3, mat=m)
        sbk.uv_box(r, A.QC)
        objs.append(r)
    return objs


# ------------------------------------------------------------------------------------------
# moods: noon and the blue hour (20:00)
# ------------------------------------------------------------------------------------------
MOODS = {
    'noon': dict(LK.MOODS['noon']),
    'blue': dict(
        sun_dir=(0.25, 0.85, 0.55), sun_color=(0.45, 0.58, 1.0), sun_strength=0.10, sun_angle=25.0,   # soft cool sky rim
        sky_top=(0.012, 0.028, 0.11), sky_mid=(0.07, 0.10, 0.30), sky_hor=(0.40, 0.30, 0.46),
        amb_color=(0.15, 0.23, 0.62), amb_strength=0.36,
        haze=(0.12, 0.15, 0.36), haze_emit=0.55, exposure=1.35, look='AgX - Medium High Contrast',
        stars=0.0, moon=False, cloud_tint=(0.46, 0.38, 0.62), cloud_emit=0.35, mist=0.35,
    ),
}
MOODS['noon']['exposure'] = -0.7


def mood_of(sky):
    return 'noon' if 7.0 <= sky <= 17.0 else 'blue'


# ------------------------------------------------------------------------------------------
# the whole scene
# ------------------------------------------------------------------------------------------
class Garden:
    def __init__(self):
        self.h = {}
        self.dyn = []   # per-frame objects/lights to delete

    def build(self):
        sbk.reset_scene()
        self.ground = build_ground()
        m_flame = emit_mat('hg.flame', CANDLE_WARM, 30.0)
        self.flame_mat = m_flame
        self.cot = {}
        for ci, X in enumerate(HG.COTTAGES, start=1):
            c = {}
            win = sbk.make_mat(f'hg.window{ci}', color=(0.08, 0.1, 0.14), rough=0.2)
            c['win_mat'] = win
            body, glass, D = build_cottage(f'cottage{ci}', win, seed=ci)
            base = B(X, 0, 3.0 + D / 2)
            base.z = gh(base.x, 3.0) - 0.06
            for o in (body, glass):
                sbk.move(o, loc=tuple(base))
            c['body'], c['glass'] = body, glass
            wy = 3.0  # front wall plane (Blender y)
            # window box of morning glories (mesh centred under the window, anchor at X)
            bx, o, s = build_window_box(f'glories{ci}', B(X + WIN_X, 1.0, 2.82))
            c['glories'] = dict(open=o, shut=s, _body=bx)
            cb, co, cs = build_aksam(f'aksam_clump{ci}', B(X - 0.42, 0, 1.6))
            c['aksam_clump'] = dict(open=co, shut=cs, _body=cb)
            pb, po, ps = build_aksam(f'aksam_pot{ci}', B(X + 1.0, 0, 2.2), potted=True)
            c['aksam_pot'] = dict(open=po, shut=ps, _body=pb)
            cats = {}
            for pose, fn, dx, yaw in (('door', build_cat_sit, -1.12, 0.25), ('sprawled', build_cat_sprawl, -1.0, 0.15),
                                      ('eating', build_cat_eat, -0.95, -0.2), ('curled', build_cat_curled, -1.05, 0.2)):
                ob = fn(f'cat_{pose}{ci}')
                sbk.move(ob, rot=(0, 0, yaw))
                p = B(X + dx, 0, 2.25)
                p.z = gh(p.x, p.y) + 0.16   # on the door step
                if pose in ('sprawled', 'eating'):
                    p = B(X + dx, 0, 2.05)
                sbk.move(ob, loc=tuple(p))
                cats[pose] = ob
            c['cat'] = cats
            fig = build_figure(f'figure{ci}')
            sbk.move(fig, loc=(X - XOFF + WIN_X - 0.08, 3.12, 1.62 + gh(X - XOFF, 3.0) - 0.06))
            c['figure'] = fig
            fr = build_frost(f'frost{ci}', (X - XOFF, 1.55))
            c['frost'] = dict(on=fr)
            lf, ls = build_laundry(f'laundry{ci}', X - XOFF + 1.55, X - XOFF + 2.85, 1.8 + gh(X - XOFF + 2.2, 2.0), 2.0)
            c['laundry'] = dict(out=ls, _frame=lf)
            pipe, top = build_stovepipe(f'pipe{ci}', X - XOFF + 0.9, wy, h_out=2.2 + gh(X - XOFF, 3.0))
            sm = build_smoke(f'smoke{ci}', top, seed=ci)
            c['smoke'] = dict(on=sm, _pipe=pipe)
            gm = glass_mat(f'hg.lampglass{ci}')
            fl = B(X + HG.LAMP_OFFSET[0], HG.LAMP_OFFSET[1], HG.LAMP_OFFSET[2])
            lb, lg, lfl = build_lamp(f'lamp{ci}', fl, wy, gm, m_flame)
            c['lamp'] = dict(body=lb, glass=lg, flame=lfl, glass_mat=gm, pos=fl)
            wall = build_low_wall(f'wall{ci}', X - XOFF + 0.5, 1.0, 2.6)
            c['wall'] = wall
            self.cot[ci] = c
        self.build_dressing()
        self.build_characters()
        for mood in ('noon', 'blue'):
            m = MOODS[mood]
            objs = E.build_backdrop(m) + E.build_clouds(m) + E.build_mist(m)
            for o in objs:
                o.name = f'{mood}__{o.name}'
            self.h[f'bd_{mood}'] = objs
        self.cam = LK.game_camera(target_x=0.0, path_y=0.0, dist=20.0, height=2.6, look_h=1.4, vfov=24.7, fstop=2.8, focus_y=1.6)

    def build_dressing(self):
        t1, _ = A.build_tree(height=5.8)
        sbk.move(t1, loc=(3.1, 8.6, gh(3.1, 8.6) - 0.05))
        t2, _ = A.build_tree('tree_small', seed=9, height=4.6, n_cards=650, card=0.7, pal=A.LEAF_PAL_OLIVE)
        sbk.move(t2, loc=(-3.2, 7.6, gh(-3.2, 7.6)))
        t3, _ = A.build_tree('tree_far', seed=12, height=5.0, n_cards=600, card=0.75, pal=A.LEAF_PAL_OLIVE)
        sbk.move(t3, loc=(-10.5, 8.8, gh(-10.5, 8.8)))
        for i, (x, y, r) in enumerate([(-3.1, 3.6, 0.6), (3.0, 3.8, 0.55), (-9.4, 3.4, 0.65), (9.3, 3.5, 0.6)]):
            b = A.build_bush(f'bush{i % 3}', seed=20 + i, radius=r, n_cards=int(240 * r), card=0.42)
            sbk.move(b, loc=(x, y, gh(x, y) - 0.12))
        E.build_pebbles()
        build_grass_hg()
        build_flowers_hg()
        build_foreground_hg()

    def build_characters(self):
        P = C.build_lale()
        x, y = HG.LALE_X - XOFF, 0.0
        root = Matrix.Translation((x, y, gh(x, y))) @ Matrix.Rotation(math.radians(28), 4, 'Z')
        idle = {'head': (math.radians(-4), 0, math.radians(-8)), 'upperarm_r': (0, 0, math.radians(-8)),
                'upperarm_l': (0, 0, math.radians(8)), 'forearm_r': (math.radians(-12), 0, 0), 'forearm_l': (math.radians(-12), 0, 0)}
        P.pose(idle, root)
        C.snap(P.objects(), gh(x, y) + 0.004)
        self.lale = P
        # Lokum: settled (rest pose) and walking, both built at the origin then moved per frame
        self.lokum = {}
        for mode, pose, yaw in (('settled', {'neck': (math.radians(-6), 0, 0)}, 20), ('walk', C.LOKUM_WALK, 90)):
            Kp, cpos = C.build_lokum()
            root2 = Matrix.Rotation(math.radians(yaw), 4, 'Z')
            mats = Kp.pose(pose, root2)
            dz = C.snap(Kp.objects(), 0.0)
            flame = (mats['shell'] @ cpos) + Vector((0, 0, dz))
            for o in Kp.objects():
                o.name = f'{mode}__{o.name}'
            self.lokum[mode] = dict(objs=Kp.objects(), flame=flame)
        # one glass material shared by both puppets: chr_lokum.emit_lamp
        self.lokum_glass = bpy.data.materials.get('chr_lokum.emit_lamp')

    # --------------------------------------------------------------------------------------
    def clear_dynamic(self):
        for ob in self.dyn:
            try:
                d = ob.data
                bpy.data.objects.remove(ob, do_unlink=True)
                if d is not None and d.users == 0:
                    if isinstance(d, bpy.types.Light):
                        bpy.data.lights.remove(d)
                    elif isinstance(d, bpy.types.Mesh):
                        bpy.data.meshes.remove(d)
            except ReferenceError:
                pass
        self.dyn = []
        for w in list(bpy.data.worlds):
            if w.users == 0:
                bpy.data.worlds.remove(w)


def link_dyn(g, ob):
    g.dyn.append(ob)
    return ob
