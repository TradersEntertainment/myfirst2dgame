"""Lale and Lokum as rigid-part puppets with visible ball joints (TECH_SPEC 6.2).

Each part is its own mesh object named chr_<who>_<part>, modelled in a rest pose facing -Y,
with a joint pivot and a parent. pose() applies a tiny forward-kinematics pass (rotate each
part about its joint, composed down the chain) directly on the mesh data so the result is
exactly what the core would do with the rig JSON at runtime.
"""
import math
import random

import numpy as np
from mathutils import Vector, Matrix, Euler

import sbk
import texgen as tg
from assets import atlas4, cached_atlas, QA, QB, QC, QD

LALE_SW = [('#c99a72', '#bb8c66'),   # 0 skin (warm olive)
           ('#e88a7c', '#e07a6e'),   # 1 blush
           ('#2a1c1a', '#2a1c1a'),   # 2 eye
           ('#f8f0e0', '#f8f0e0'),   # 3 highlight
           ('#3e2a22', '#33221c'),   # 4 hair
           ('#c8392b', '#b03024'),   # 5 red tie
           ('#eaa53a', '#e0962c'),   # 6 marigold
           ('#efe2c4', '#e2d2b0'),   # 7 cream
           ('#b65a3a', '#a44e32'),   # 8 terracotta trousers
           ('#5e3a26', '#4e3020'),   # 9 boots
           ('#8a6040', '#7a5236'),   # 10 frame wood
           ('#d8c8a0', '#b84a3a'),   # 11 bedroll (cream with red strokes)
           ('#c47448', '#d8885a'),   # 12 copper
           ('#c9a04a', '#e0bc64'),   # 13 brass
           ('#7a7a4a', '#6a6a40'),   # 14 canvas olive
           ('#b08458', '#9a7048')]   # 15 joint wood


def straw(size=512, seed=81):
    rng = np.random.default_rng(seed)
    S1, S2, S3 = tg.hexc('#e8c87a'), tg.hexc('#d4ac5e'), tg.hexc('#f2dc98')
    img = np.empty((size, size, 3), np.float32); img[:] = S2
    # woven rows: alternating short strokes
    rows = 26
    for r in range(rows):
        y = (r + 0.5) * size / rows
        for k in range(30):
            x = (k + 0.5 * (r % 2)) * size / 30
            tg.stroke(img, x, y, 0.0, size / 30 * 1.05, size / rows * 0.9, tg.jitter([S1, S3, S2][(k + r) % 3], rng, 0.05), 0.95, soft=0.3)
    tg.paint_strokes(img, rng, 900, [S3, S1 * 0.9], (6, 14), (1.5, 2.5), ang=0.0, opacity=(0.3, 0.6))
    return img


def lale_atlas():
    poncho = tg.paint_poncho(1024, 512)
    img = np.zeros((1024, 1024, 3), np.float32)
    img[:512] = poncho
    img[512:, :512] = tg.paint_swatches(LALE_SW, grid=4, seed=82)
    img[512:, 512:] = straw()
    return img


def lokum_atlas():
    sw = [('#9a9a62', '#8a8a56'),   # 0 skin sage-olive
          ('#2a1c1a', '#2a1c1a'),   # 1 eye
          ('#f8f0e0', '#f8f0e0'),   # 2 highlight
          ('#6e4a2e', '#5e3e26'),   # 3 leather strap
          ('#c9a04a', '#e0bc64'),   # 4 brass
          ('#f4e6c8', '#ecd8b4'),   # 5 candle wax
          ('#ffd27a', '#ffb84a'),   # 6 flame/glass
          ('#5a4426', '#4a3820'),   # 7 rim dark
          ('#b4ae7a', '#a8a070'),   # 8 belly / plastron
          ('#e88a7c', '#e07a6e'),   # 9 blush
          ('#7a7a50', '#6a6a44'),   # 10 darker skin
          ('#d29a46', '#c08a3a')] + [('#888888', None)] * 4
    return atlas4('lokum', tg.paint_shell(512, 512), tg.paint_swatches(sw, grid=4, seed=83),
                  tg.paint_swatches(sw, grid=4, seed=84), tg.paint_swatches(sw, grid=4, seed=85))


def lsw(i):
    return sbk.cell(i, 4, QC)


def ksw(i):
    return sbk.cell(i, 4, QB)


class Puppet:
    def __init__(self, who):
        self.who = who
        self.parts = {}     # name -> (obj, pivot Vector, parent name or None)

    def add(self, name, objs, pivot, parent=None):
        objs = [o for o in (objs if isinstance(objs, (list, tuple)) else [objs]) if o is not None]
        ob = sbk.join(objs, f'chr_{self.who}_{name}') if len(objs) > 1 else objs[0]
        ob.name = f'chr_{self.who}_{name}'; ob.data.name = ob.name
        self.parts[name] = (ob, Vector(pivot), parent)
        return ob

    def pose(self, rots, root=Matrix.Identity(4)):
        """rots: part -> (rx, ry, rz) radians about the part's pivot, in the parent's frame."""
        mats = {}

        def world(name):
            if name in mats:
                return mats[name]
            ob, piv, parent = self.parts[name]
            pm = world(parent) if parent else root
            r = rots.get(name, (0, 0, 0))
            R = Euler(r, 'XYZ').to_matrix().to_4x4()
            M = pm @ Matrix.Translation(piv) @ R @ Matrix.Translation(-piv)
            mats[name] = M
            return M
        for n in self.parts:
            world(n)
        for n, (ob, piv, parent) in self.parts.items():
            ob.data.transform(mats[n]); ob.data.update()
        return mats

    def objects(self):
        return [p[0] for p in self.parts.values()]


def ball(name, r, loc, mat, region):
    b = sbk.sphere(name, r, loc=loc, segs=12, rings=8, mat=mat)
    sbk.uv_fill(b, region)
    return b


def capsule(name, p0, p1, r0, r1, mat, region, sides=10):
    p0 = Vector(p0); p1 = Vector(p1)
    d = (p1 - p0)
    n = 6
    pts, rad = [], []
    for i in range(n + 1):
        t = i / n
        pts.append(p0 + d * t)
        rad.append((r0 + (r1 - r0) * t) * (0.86 + 0.14 * math.sin(t * math.pi)))
    ob = sbk.tube(name, pts, rad, sides=sides, mat=mat, region=region)
    c0 = sbk.sphere(name + 'c0', r0 * 0.93, loc=p0, segs=sides, rings=6, mat=mat)
    sbk.uv_fill(c0, region)
    sbk.uv_fill(ob, region)
    return sbk.join([ob, c0], name)


# ============================================================================================
# LALE
# ============================================================================================

def build_lale(pose='walk'):
    img = cached_atlas('lale_atlas.jpg', lale_atlas)
    M = sbk.make_mat('chr_lale.opaque', image=img, rough=0.75, spec=0.3)
    MET = sbk.make_mat('chr_lale.metal', image=img, rough=0.35, metal=0.85)
    P = Puppet('lale')
    hipz, kneez, anklez = 0.50, 0.29, 0.10
    lx = 0.07
    # --- pelvis / torso + poncho (one rigid part) ---
    torso = capsule('torso', (0, 0, 0.47), (0, 0, 0.8), 0.12, 0.1, M, lsw(7))
    sbk.move(torso, scale=(1, 0.8, 1), pivot=(0, 0, 0.6))
    # poncho: flared bell, wider side to side, cream geometric border at the hem
    prof = [(0.255, 0.40), (0.25, 0.43), (0.235, 0.52), (0.205, 0.62), (0.165, 0.71), (0.12, 0.78), (0.075, 0.82), (0.06, 0.835)]
    poncho = sbk.lathe('poncho', prof, segs=28, mat=M, region=(0.0, 0.5, 1.0, 1.0), close_top=False, close_bottom=False)
    sbk.move(poncho, scale=(1.08, 0.86, 1))
    # thickness: an inner copy pushed inward, flipped (so the hem has a visible lip)
    inner = sbk.lathe('poncho_in', [(r - 0.018, z) for r, z in prof[:3]], segs=28, mat=M, region=(0.0, 0.5, 1.0, 0.52),
                      close_top=False, close_bottom=False)
    sbk.move(inner, scale=(1.08, 0.86, 1))
    inner.data.flip_normals()
    # wonky hem: a slight lift at the front-right
    for v in poncho.data.vertices:
        if v.co.z < 0.45:
            v.co.z += 0.02 * math.sin(math.atan2(v.co.y, v.co.x) * 2 + 0.6)
    collar = sbk.torus('collar', 0.07, 0.022, loc=(0, 0, 0.83), mat=M)
    sbk.uv_fill(collar, lsw(6))
    neckb = ball('neckball', 0.045, (0, 0, 0.86), M, lsw(15))
    P.add('torso', [torso, poncho, inner, collar, neckb], (0, 0, hipz))
    # --- head (+ face, hair, braid root) ---
    hz = 1.0
    hr = 0.165
    head = sbk.sphere('head', hr, loc=(0, 0, hz), scale=(1.0, 0.95, 0.97), segs=24, rings=16, mat=M)
    sbk.uv_fill(head, lsw(0))
    hair = sbk.sphere('hair', hr * 1.06, loc=(0, 0.012, hz + 0.012), segs=24, rings=16, mat=M)
    cutter = sbk.sphere('hcut', hr * 1.25, loc=(0, -0.2, hz - 0.1), scale=(1.15, 1, 1.0), segs=20, rings=12)
    sbk.boolean(hair, cutter)
    sbk.uv_fill(hair, lsw(4))
    face = []
    # bangs: three soft locks over the forehead
    for k, (x, rz) in enumerate([(-0.07, 0.4), (0.0, 0.0), (0.075, -0.35)]):
        b = sbk.sphere(f'bang{k}', 0.06, loc=(x, -0.128, hz + 0.085), scale=(1.1, 0.55, 0.7), rot=(0.5, 0, rz), segs=12, rings=8, mat=M)
        sbk.uv_fill(b, lsw(4)); face.append(b)
    for sx in (-1, 1):
        ex = sx * 0.062
        eye = sbk.sphere(f'eye{sx}', 0.024, loc=(ex, -hr * 0.93, hz - 0.0), scale=(0.85, 0.5, 1.1), segs=12, rings=8, mat=M)
        sbk.uv_fill(eye, lsw(2)); face.append(eye)
        hl = sbk.sphere(f'hl{sx}', 0.0075, loc=(ex - 0.007, -hr * 0.93 - 0.011, hz + 0.011), segs=8, rings=5, mat=M)
        sbk.uv_fill(hl, lsw(3)); face.append(hl)
        bl = sbk.sphere(f'blush{sx}', 0.03, loc=(sx * 0.094, -0.124, hz - 0.045), scale=(0.95, 0.28, 0.65), segs=10, rings=6, mat=M)
        sbk.uv_fill(bl, lsw(1)); face.append(bl)
        brow = capsule(f'brow{sx}', (ex - 0.022, -hr * 0.9, hz + 0.045 + sx * 0.0), (ex + 0.022, -hr * 0.9, hz + 0.05 - sx * 0.004), 0.006, 0.005, M, lsw(4), sides=6)
        face.append(brow)
        ear = sbk.sphere(f'ear{sx}', 0.03, loc=(sx * hr * 0.98, 0.0, hz - 0.01), scale=(0.5, 0.8, 1.0), segs=10, rings=6, mat=M)
        sbk.uv_fill(ear, lsw(0)); face.append(ear)
    nose = sbk.sphere('nose', 0.02, loc=(0, -hr * 0.99, hz - 0.03), scale=(1.0, 0.8, 0.85), segs=10, rings=6, mat=M)
    sbk.uv_fill(nose, lsw(0)); face.append(nose)
    mouth = sbk.torus('mouth', 0.017, 0.0045, loc=(0, -hr * 0.92, hz - 0.068), rot=(math.pi / 2 + 0.25, 0, 0), arc=0.5, seg=10, rseg=5, mat=M)
    sbk.move(mouth, rot=(0, math.pi, 0), pivot=(0, -hr * 0.92, hz - 0.068))
    sbk.uv_fill(mouth, lsw(9)); face.append(mouth)
    P.add('head', [head, hair] + face, (0, 0, 0.86), 'torso')
    # --- hat (separate part for brim/secondary motion) ---
    hat_prof = [(0.0, 0.0), (0.33, -0.04), (0.34, -0.025), (0.29, -0.002), (0.15, 0.012), (0.14, 0.03), (0.135, 0.09), (0.11, 0.125), (0.0, 0.135)]
    hat = sbk.lathe('hat', hat_prof, segs=28, mat=M, region=(0.52, 0.02, 0.98, 0.48), close_top=False, close_bottom=True)
    rib = sbk.lathe('ribbon', [(0.145, 0.02), (0.145, 0.055)], segs=28, mat=M, region=lsw(6), close_top=False, close_bottom=False)
    sbk.uv_fill(rib, lsw(6))
    tails = []
    for k, ang in enumerate((0.25, -0.15)):
        t = sbk.box(f'rtail{k}', (0.035, 0.008, 0.14), loc=(0.03 * (k * 2 - 1), 0.15, -0.03), rot=(0.35, ang, 0), bevel=0.003, mat=M)
        sbk.uv_fill(t, lsw(6)); tails.append(t)
    bow = sbk.sphere('bow', 0.03, loc=(0, 0.148, 0.04), scale=(1.4, 0.6, 0.9), segs=10, rings=6, mat=M)
    sbk.uv_fill(bow, lsw(6))
    hat_ob = sbk.join([hat, rib, bow] + tails, 'hat_tmp')
    sbk.move(hat_ob, rot=(-0.18, 0.08, 0), loc=(0, 0.02, hz + 0.105))
    P.add('hat', hat_ob, (0, 0, hz + 0.1), 'head')
    # --- braid: chain of fat beads over her right shoulder (camera side) ending in a red tie ---
    bp = []
    beads = []
    nb = 10
    for k in range(nb):
        t = k / (nb - 1)
        p = Vector((-0.115 - 0.04 * math.sin(t * 1.6), 0.07 - 0.18 * t, hz - 0.04 - 0.39 * t))
        p.x += 0.009 * (1 if k % 2 else -1)
        bp.append(tuple(p))
        r = 0.036 - 0.01 * t
        b = sbk.sphere(f'braid{k}', r, loc=p, scale=(1, 1, 1.35), rot=(0.5, 0.35 * (1 if k % 2 else -1), 0), segs=12, rings=8, mat=M)
        sbk.uv_fill(b, lsw(4)); beads.append(b)
    tie = sbk.torus('tie', 0.022, 0.011, loc=(bp[-1][0], bp[-1][1] - 0.01, hz - 0.46), mat=M)
    sbk.uv_fill(tie, lsw(5)); beads.append(tie)
    tuft = sbk.sphere('tuft', 0.026, loc=(bp[-1][0], bp[-1][1] - 0.012, hz - 0.5), scale=(1, 1, 1.4), segs=10, rings=6, mat=M)
    sbk.uv_fill(tuft, lsw(4)); beads.append(tuft)
    P.add('braid', beads, bp[0], 'head')
    # --- arms (cream sleeves under the poncho, ball joints, small skin hands) ---
    for side, sx in (('r', -1), ('l', 1)):
        sh = Vector((sx * 0.19, 0.0, 0.70)); el = Vector((sx * 0.22, 0.0, 0.58)); wr = Vector((sx * 0.23, -0.01, 0.47))
        shb = ball(f'shb{side}', 0.04, sh, M, lsw(15))
        up = capsule(f'uarm{side}', sh, el, 0.042, 0.037, M, lsw(7))
        P.add(f'upperarm_{side}', [shb, up], sh, 'torso')
        elb = ball(f'elb{side}', 0.034, el, M, lsw(15))
        fo = capsule(f'farm{side}', el, wr, 0.035, 0.03, M, lsw(7))
        cuff = sbk.torus(f'cuff{side}', 0.031, 0.011, loc=wr + Vector((0, 0, 0.015)), mat=M)
        sbk.uv_fill(cuff, lsw(6))
        hand = sbk.sphere(f'hand{side}', 0.036, loc=wr + Vector((0, -0.005, -0.03)), scale=(0.85, 0.9, 1.1), segs=12, rings=8, mat=M)
        sbk.uv_fill(hand, lsw(0))
        P.add(f'forearm_{side}', [elb, fo, cuff, hand], el, f'upperarm_{side}')
    # --- legs: terracotta trousers, brown boots, ball joints at hip and knee ---
    for side, sx in (('r', -1), ('l', 1)):
        hp = Vector((sx * lx, 0, hipz)); kn = Vector((sx * lx, 0, kneez)); an = Vector((sx * lx, 0, anklez))
        hb = ball(f'hipb{side}', 0.05, hp, M, lsw(15))
        th = capsule(f'thigh{side}', hp, kn, 0.055, 0.047, M, lsw(8))
        P.add(f'thigh_{side}', [hb, th], hp, 'torso')
        kb = ball(f'kneeb{side}', 0.043, kn, M, lsw(15))
        sh = capsule(f'shin{side}', kn, an + Vector((0, 0, 0.03)), 0.045, 0.05, M, lsw(8))
        boot = sbk.box(f'boot{side}', (0.1, 0.17, 0.1), loc=(sx * lx, -0.03, 0.055), bevel=0.04, segs=3, mat=M)
        sbk.uv_fill(boot, lsw(9))
        cuffb = sbk.torus(f'bcuff{side}', 0.05, 0.016, loc=(sx * lx, -0.0, 0.11), mat=M)
        sbk.uv_fill(cuffb, lsw(9))
        P.add(f'shin_{side}', [kb, sh, boot, cuffb], kn, f'thigh_{side}')
    # --- frame pack: wooden rails, olive sack, bedroll on top, copper kettle at the side ---
    pk = []
    for sx in (-1, 1):
        rail = sbk.box(f'rail{sx}', (0.035, 0.035, 0.5), loc=(sx * 0.12, 0.2, 0.71), bevel=0.01, mat=M)
        sbk.uv_fill(rail, lsw(10)); pk.append(rail)
        knob = ball(f'rknob{sx}', 0.025, (sx * 0.12, 0.2, 0.97), M, lsw(10)); pk.append(knob)
    for z in (0.5, 0.8):
        cb = sbk.box(f'cbar{z}', (0.27, 0.03, 0.03), loc=(0, 0.2, z), bevel=0.008, mat=M)
        sbk.uv_fill(cb, lsw(10)); pk.append(cb)
    sack = sbk.box('sack', (0.22, 0.14, 0.3), loc=(0, 0.17, 0.66), bevel=0.05, segs=3, mat=M)
    sbk.wonk(sack, 0.008, 6, 2); sbk.uv_fill(sack, lsw(14)); pk.append(sack)
    roll = sbk.cyl('bedroll', 0.062, 0.062, 0.34, loc=(0, 0.22, 0.9), rot=(0, math.pi / 2, 0), segs=14, bevel=0.02, mat=M)
    sbk.uv_box(roll, lsw(11)); pk.append(roll)
    for x in (-0.12, 0.12):
        st = sbk.torus(f'rstrap{x}', 0.065, 0.009, loc=(x, 0.22, 0.9), rot=(0, math.pi / 2, 0), mat=M)
        sbk.uv_fill(st, lsw(9)); pk.append(st)
    for sx in (-1, 1):
        strap = capsule(f'sstrap{sx}', (sx * 0.08, 0.12, 0.84), (sx * 0.1, -0.03, 0.83), 0.012, 0.012, M, lsw(9), sides=6)
        pk.append(strap)
    kett = sbk.lathe('kettle', [(0.0, 0.0), (0.05, 0.0), (0.065, 0.03), (0.06, 0.07), (0.035, 0.09), (0.03, 0.1), (0.0, 0.105)], segs=14,
                     mat=MET, region=lsw(12), loc=(-0.19, 0.22, 0.52))
    sbk.uv_fill(kett, lsw(12)); pk.append(kett)
    spout = capsule('spout', (-0.19, 0.17, 0.55), (-0.2, 0.12, 0.6), 0.013, 0.008, MET, lsw(12), sides=6); pk.append(spout)
    kh = sbk.torus('khandle', 0.04, 0.006, loc=(-0.19, 0.22, 0.63), rot=(0, math.pi / 2, 0), arc=0.5, seg=10, rseg=5, mat=MET)
    sbk.uv_fill(kh, lsw(12)); pk.append(kh)
    P.add('pack', pk, (0, 0.15, 0.8), 'torso')
    # --- astrolabe at her right hip (camera side), hanging from a strap ---
    ax, ay, az = -0.25, -0.02, 0.44
    disc = sbk.cyl('astro', 0.06, 0.06, 0.016, loc=(ax, ay, az), rot=(0, math.pi / 2, 0), segs=20, bevel=0.004, mat=MET)
    sbk.uv_fill(disc, lsw(13))
    rim = sbk.torus('astro_rim', 0.06, 0.008, loc=(ax - 0.002, ay, az), rot=(0, math.pi / 2, 0), mat=MET)
    sbk.uv_fill(rim, lsw(13))
    ring = sbk.torus('astro_ring', 0.016, 0.005, loc=(ax, ay, az + 0.072), rot=(0, math.pi / 2, 0), mat=MET)
    sbk.uv_fill(ring, lsw(13))
    rete = sbk.box('astro_rete', (0.006, 0.1, 0.012), loc=(ax - 0.011, ay, az), rot=(0.6, 0, 0), bevel=0.002, mat=M)
    sbk.uv_fill(rete, lsw(2))
    gem = ball('astro_gem', 0.012, (ax - 0.01, ay, az), M, lsw(5))
    strap = capsule('astro_strap', (ax + 0.03, ay, az + 0.08), (-0.2, -0.02, 0.6), 0.008, 0.008, M, lsw(9), sides=5)
    P.add('astrolabe', [disc, rim, ring, rete, gem, strap], (-0.21, -0.02, 0.6), 'torso')
    return P


LALE_WALK = {
    # +X rotation swings a hanging limb backwards (+Y); fronts face -Y in rest pose
    'torso': (math.radians(5), 0, math.radians(-3)),
    'head': (math.radians(-6), math.radians(4), math.radians(-14)),
    'hat': (0, 0, 0),
    'braid': (math.radians(6), 0, 0),
    # right side (camera side): right leg forward, right arm back (contralateral)
    'thigh_r': (math.radians(-27), 0, 0), 'shin_r': (math.radians(10), 0, 0),
    'thigh_l': (math.radians(22), 0, 0), 'shin_l': (math.radians(38), 0, 0),
    'upperarm_r': (math.radians(24), 0, math.radians(-6)), 'forearm_r': (math.radians(-16), 0, 0),
    'upperarm_l': (math.radians(-28), 0, math.radians(6)), 'forearm_l': (math.radians(-34), 0, 0),
    'astrolabe': (math.radians(10), 0, 0),
    'pack': (0, 0, 0),
}


# ============================================================================================
# LOKUM
# ============================================================================================

def build_lokum():
    img = cached_atlas('lokum_atlas.jpg', lokum_atlas)
    M = sbk.make_mat('chr_lokum.opaque', image=img, rough=0.7, spec=0.35)
    MET = sbk.make_mat('chr_lokum.metal', image=img, rough=0.35, metal=0.85)
    EM = sbk.make_mat('chr_lokum.emit_lamp', image=img, emit_image=True, emit_strength=6.0, rough=0.3)
    P = Puppet('lokum')
    # shell: lathe dome, lengthened along Y (body axis, head toward -Y)
    prof = [(0.155, 0.045), (0.16, 0.06), (0.152, 0.1), (0.13, 0.145), (0.095, 0.18), (0.05, 0.198), (0.0, 0.203)]
    shell = sbk.lathe('shell', prof, segs=24, mat=M, region=QA, close_top=False, close_bottom=False)
    sbk.move(shell, scale=(1.0, 1.2, 1.0))
    sbk.wonk(shell, 0.004, 12, 3)
    rim = sbk.torus('rim', 0.158, 0.018, loc=(0, 0, 0.05), scale=(1.0, 1.2, 0.8), seg=24, rseg=8, mat=M)
    sbk.uv_fill(rim, ksw(7))
    belly = sbk.sphere('belly', 0.15, loc=(0, 0, 0.055), scale=(1.0, 1.2, 0.25), segs=16, rings=8, mat=M)
    sbk.uv_fill(belly, ksw(8))
    # strap over the shell + candle lantern on top + bell
    strap = sbk.torus('strap', 0.155, 0.011, loc=(0, 0.0, 0.055), rot=(math.pi / 2, 0, 0), seg=16, rseg=6, mat=M, arc=0.5)
    sbk.move(strap, scale=(1.08, 1, 1.0), pivot=(0, 0, 0.055))
    sbk.uv_fill(strap, ksw(3))
    buckle = sbk.box('buckle', (0.03, 0.012, 0.03), loc=(-0.163, 0, 0.09), bevel=0.004, mat=MET)
    sbk.uv_fill(buckle, ksw(4))
    lz = 0.205
    base = sbk.cyl('lbase', 0.04, 0.045, 0.014, loc=(0, 0.0, lz), segs=8, mat=MET); sbk.uv_fill(base, ksw(4))
    glass = sbk.cyl('lglass', 0.032, 0.032, 0.07, loc=(0, 0, lz + 0.045), segs=8, mat=EM); sbk.uv_fill(glass, ksw(6))
    cap = sbk.cyl('lcap', 0.045, 0.01, 0.035, loc=(0, 0, lz + 0.095), segs=8, mat=MET); sbk.uv_fill(cap, ksw(4))
    loop = sbk.torus('lloop', 0.014, 0.004, loc=(0, 0, lz + 0.12), rot=(math.pi / 2, 0, 0), mat=MET); sbk.uv_fill(loop, ksw(4))
    bars = []
    for k in range(4):
        a = math.pi / 4 + k * math.pi / 2
        b = sbk.box(f'lbar{k}', (0.008, 0.008, 0.075), loc=(math.cos(a) * 0.036, math.sin(a) * 0.036, lz + 0.045), bevel=0.002, segs=1, mat=MET)
        sbk.uv_fill(b, ksw(4)); bars.append(b)
    bell = sbk.sphere('bell', 0.02, loc=(-0.172, -0.02, 0.06), scale=(1, 1, 1.1), segs=10, rings=6, mat=MET)
    sbk.uv_fill(bell, ksw(4))
    clap = ball('clapper', 0.006, (-0.172, -0.02, 0.038), M, ksw(7))
    P.add('shell', [shell, rim, belly, strap, buckle, base, glass, cap, loop, bell, clap] + bars, (0, 0, 0.06))
    # neck (wrinkled: stacked rings) + head with big gentle eyes
    neck_pts = [(0, -0.16, 0.07), (0, -0.215, 0.1), (0, -0.25, 0.135)]
    neck = sbk.tube('neck', neck_pts, [0.042, 0.038, 0.034], sides=10, mat=M, region=ksw(0))
    sbk.uv_fill(neck, ksw(0))
    wr = []
    for k, p in enumerate(neck_pts[:2]):
        w = sbk.torus(f'wr{k}', 0.04, 0.008, loc=p, rot=(math.radians(60), 0, 0), mat=M)
        sbk.uv_fill(w, ksw(10)); wr.append(w)
    P.add('neck', [neck] + wr, (0, -0.15, 0.07), 'shell')
    hz = 0.155
    head = sbk.sphere('lhead', 0.058, loc=(0, -0.285, hz), scale=(0.95, 1.15, 0.9), segs=18, rings=12, mat=M)
    sbk.uv_fill(head, ksw(0))
    feats = []
    for sx in (-1, 1):
        e = sbk.sphere(f'leye{sx}', 0.017, loc=(sx * 0.036, -0.318, hz + 0.018), scale=(0.7, 0.8, 1.0), segs=12, rings=8, mat=M)
        sbk.uv_fill(e, ksw(1)); feats.append(e)
        h = sbk.sphere(f'lhl{sx}', 0.0055, loc=(sx * 0.036 - 0.004, -0.33, hz + 0.027), segs=8, rings=5, mat=M)
        sbk.uv_fill(h, ksw(2)); feats.append(h)
        lid = sbk.sphere(f'lid{sx}', 0.019, loc=(sx * 0.036, -0.315, hz + 0.024), scale=(0.8, 0.85, 0.55), segs=10, rings=6, mat=M)
        sbk.uv_fill(lid, ksw(10)); feats.append(lid)
        bl = sbk.sphere(f'lbl{sx}', 0.012, loc=(sx * 0.045, -0.322, hz - 0.012), scale=(1, 0.4, 0.7), segs=8, rings=5, mat=M)
        sbk.uv_fill(bl, ksw(9)); feats.append(bl)
    smile = sbk.torus('lsmile', 0.018, 0.003, loc=(0, -0.345, hz - 0.012), rot=(math.pi / 2 + 0.2, 0, 0), arc=0.5, seg=10, rseg=4, mat=M)
    sbk.move(smile, rot=(0, math.pi, 0), pivot=(0, -0.345, hz - 0.012))
    sbk.uv_fill(smile, ksw(10)); feats.append(smile)
    P.add('head', [head] + feats, (0, -0.25, 0.135), 'neck')
    # stubby legs and tail
    for name, (x, y) in (('leg_fr', (-0.12, -0.13)), ('leg_fl', (0.12, -0.13)), ('leg_br', (-0.12, 0.14)), ('leg_bl', (0.12, 0.14))):
        leg = capsule(name, (x * 1.05, y, 0.075), (x * 1.25, y - 0.01, 0.012), 0.034, 0.036, M, ksw(0))
        foot = sbk.sphere(name + 'f', 0.036, loc=(x * 1.25, y - 0.012, 0.016), scale=(1.1, 1.2, 0.55), segs=10, rings=6, mat=M)
        sbk.uv_fill(foot, ksw(10))
        P.add(name, [leg, foot], (x, y, 0.075), 'shell')
    tail = sbk.cyl('tail', 0.022, 0.004, 0.06, loc=(0, 0.2, 0.06), rot=(math.radians(-70), 0, 0), segs=8, mat=M)
    sbk.uv_fill(tail, ksw(0))
    P.add('tail', tail, (0, 0.18, 0.06), 'shell')
    return P, Vector((0, 0, lz + 0.05))


LOKUM_WALK = {
    'neck': (math.radians(-12), 0, math.radians(-10)),
    'head': (math.radians(-10), 0, math.radians(-12)),
    'leg_fr': (math.radians(-24), 0, 0), 'leg_bl': (math.radians(-18), 0, 0),
    'leg_fl': (math.radians(18), 0, 0), 'leg_br': (math.radians(16), 0, 0),
    'tail': (0, 0, math.radians(10)),
}


def place_characters(lale_xy, lokum_xy, ground_h, lale_yaw=58, lokum_yaw=72):
    """Pose both puppets and drop them on the path. Returns {'candle': world pos, ...}."""
    P = build_lale()
    x, y = lale_xy
    root = Matrix.Translation((x, y, ground_h(x, y))) @ Matrix.Rotation(math.radians(lale_yaw), 4, 'Z')
    P.pose(LALE_WALK, root)
    snap(P.objects(), ground_h(x, y) + 0.004)
    K, cpos = build_lokum()
    x2, y2 = lokum_xy
    root2 = Matrix.Translation((x2, y2, ground_h(x2, y2))) @ Matrix.Rotation(math.radians(lokum_yaw), 4, 'Z')
    mats = K.pose(LOKUM_WALK, root2)
    dz = snap(K.objects(), ground_h(x2, y2) + 0.002)
    return {'candle': (mats['shell'] @ cpos) + Vector((0, 0, dz)), 'lale': P, 'lokum': K}


def snap(objs, z):
    """Drop a posed puppet so its lowest point touches the ground (feet planted)."""
    lo = min(v.co.z for o in objs for v in o.data.vertices)
    for o in objs:
        sbk.move(o, loc=(0, 0, z - lo))
    return z - lo
