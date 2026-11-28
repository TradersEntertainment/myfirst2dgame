"""Boya (the painted figure): Lale as a three-dimensional figure that has stepped out of the town's painted
backdrops. Every surface is a few opaque local colours laid as dabs; each dab is a small plane that takes the
game's real light (paint.py). The face is five painted strokes on a carved planar head.

    cd pipeline/_explore/lale_surreal
    nice -n 10 /opt/sunturn/venv/bin/python -m boya.build [--only F1,F7] [--quality draft]
"""
import argparse
import inspect
import math
import sys
from pathlib import Path

import bpy
from mathutils import Vector
from mathutils.bvhtree import BVHTree

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent))
from kit import frames, joints  # noqa: E402
from boya import geo, paint  # noqa: E402
from boya.geo import V, X, Y, Z  # noqa: E402

REPO = HERE.parents[3]
OUT = REPO / 'previews' / 'character' / 'surreal' / 'boya'

# -------------------------------------------------------------------------------------------------
# palette (local colours only; the light does the rest). LALE.md section 2 values, broken into dabs.
# -------------------------------------------------------------------------------------------------
PAL = {
    'coat': ['#3B3631', '#34302B', '#413932', '#393637', '#443B33'],
    'lining': ['#7D766C', '#71695F', '#8A8277'],
    'pull': ['#66625D', '#5A5652', '#726D66'],
    'linen': ['#D3CBBB', '#C6BDAC', '#DED7C9'],
    'trous': ['#4E4943', '#57514A', '#433F3A', '#4B4A49'],
    'boot': ['#4A3A2E', '#3D3027', '#56453A'],
    'sole': ['#A68E6A', '#958060'],
    'skin': ['#9A7F62', '#93795E', '#A2876A', '#8E7860'],
    'hair': ['#29201B', '#251D19', '#2F251F', '#2A2421'],
    'red': ['#922B2F', '#86262A', '#9C3438'],
    'wick': ['#C4B89D', '#B5A98E'],
    'brass': ['#8E7848', '#7C683E'],
}

# per pose: how far the coat's fronts part at the hem, how far the vent opens, fold strength
POSE_CLOTH = {
    'stand': {'front': 0.035, 'vent': 0.006, 'fold': 1.0},
    'turn': {'front': 0.03, 'vent': 0.004, 'fold': 1.0},
    'run': {'front': 0.10, 'vent': 0.075, 'fold': 1.25},
    'jump': {'front': 0.16, 'vent': 0.10, 'fold': 1.6},
    'strike': {'front': 0.12, 'vent': 0.08, 'fold': 1.3},
    'kneel': {'front': 0.07, 'vent': 0.05, 'fold': 1.1},
}

MATS = {}


def mats():
    if MATS and all(m.name in bpy.data.materials for m in MATS.values()):
        return MATS
    MATS.clear()
    # round 1: bigger, quieter strokes. The dabs differ in hue more than in value (a painter keeps the value
    # of a plane and breaks its colour), and they barely tilt the normal: the planes come from the carved
    # geometry, not from the paint, so the light lands in a few big shapes instead of a mosaic.
    MATS['coat'] = paint.paint('by_coat', PAL['coat'], cell=0.032, stretch=(0.55, 0.55, 2.2), tilt=0.06, rough=0.9,
                               weights=[0.42, 0.2, 0.16, 0.11, 0.11], warp=1.0, seed=0.3, key=0.2)
    MATS['lining'] = paint.paint('by_lining', PAL['lining'], cell=0.05, stretch=(1, 1, 2.2), tilt=0.05, rough=0.6, spec=0.4, warp=1.0, key=0.12)
    MATS['pull'] = paint.paint('by_pull', PAL['pull'], cell=0.035, stretch=(1, 1, 1.4), tilt=0.06, warp=1.0, key=0.15)
    MATS['linen'] = paint.paint('by_linen', PAL['linen'], cell=0.03, stretch=(1, 1, 1.6), tilt=0.04, rough=0.8, key=0.1)
    MATS['trous'] = paint.paint('by_trous', PAL['trous'], cell=0.045, stretch=(0.8, 0.8, 1.8), tilt=0.06, warp=0.7, seed=1.7, key=0.18)
    MATS['boot'] = paint.paint('by_boot', PAL['boot'], cell=0.03, stretch=(1.6, 1, 1), tilt=0.06, rough=0.45, spec=0.5, key=0.15)
    MATS['sole'] = paint.paint('by_sole', PAL['sole'], cell=0.03, tilt=0.0, rough=0.9)
    MATS['skin'] = paint.paint('by_skin', PAL['skin'], cell=0.07, stretch=(1, 1, 1.5), tilt=0.0, rough=0.7, spec=0.3,
                               weights=[0.5, 0.2, 0.18, 0.12], warp=0.8, seed=2.2, key=0.12)
    MATS['hair'] = paint.paint('by_hair', PAL['hair'], cell=0.02, stretch=(4.0, 0.8, 1.0), tilt=0.08, rough=0.55, spec=0.4, warp=0.9, key=0.15)
    MATS['red'] = paint.paint('by_red', PAL['red'], cell=0.03, stretch=(1.6, 1.6, 1), tilt=0.04, rough=0.85, key=0.12)
    MATS['wick'] = paint.paint('by_wick', PAL['wick'], cell=0.012, tilt=0.0)
    MATS['brass'] = paint.paint('by_brass', PAL['brass'], cell=0.02, tilt=0.1, rough=0.35, spec=0.7)
    MATS['brass'].node_tree.nodes['Principled BSDF'].inputs['Metallic'].default_value = 0.85
    MATS['cuff'] = paint.stripes('by_cuff', '#6A665F', '#BDB3A0', period=0.01)
    # the face's strokes: flat, unbroken, matte (paint, not make-up)
    MATS['brow'] = frames.mat_flat('by_stroke_brow', frames.hex_lin('#241C18'), rough=0.9, spec=0.1)
    MATS['eye'] = frames.mat_flat('by_stroke_eye', frames.hex_lin('#4E3B31'), rough=0.9, spec=0.1)
    MATS['mouth'] = frames.mat_flat('by_stroke_mouth', frames.hex_lin('#694740'), rough=0.85, spec=0.15)
    MATS['nose'] = frames.mat_flat('by_stroke_nose', frames.hex_lin('#B99C80'), rough=0.6, spec=0.3)
    MATS['steel'] = frames.mat_flat('by_steel', frames.hex_lin('#77777A'), rough=0.35, spec=0.5)
    return MATS


def _caller():
    """Which kit frame is asking (so the pole is lit by evening, unlit by day / in the atelier / in the pools)."""
    for fr in inspect.stack()[1:12]:
        fn = fr.function
        if fn == 'frame_street':
            return 'day' if fr.frame.f_locals.get('day') else 'night'
        if fn in ('frame_cover', 'frame_turnaround', 'frame_head', 'frame_silhouettes', 'frame_hours'):
            return fn
    return 'night'


# -------------------------------------------------------------------------------------------------
# the body frame of a pose
# -------------------------------------------------------------------------------------------------

class Body:
    def __init__(self, J):
        self.J = {k: V(v) for k, v in J.items()}
        P, S = self.J['pelvis'], self.J['spine_05']
        self.t = (S - P).normalized()                      # torso up
        f = X - self.t * X.dot(self.t)
        self.f = f.normalized()                            # torso forward
        self.l = Y.copy()                                  # her left

    def at(self, name):
        return self.J[name]


def _ellipse_half(C, f, l, af, al, side, front_shift, n, theta0_extra=0.0, sq=1.0):
    """Half ring (front edge -> back centre) of an ellipse around C in the plane (f, l)."""
    th0 = math.asin(min(0.85, max(0.0, front_shift) / al)) + theta0_extra
    pts = []
    for k in range(n):
        th = th0 + (math.pi - th0) * k / (n - 1)
        c, s = math.cos(th), math.sin(th)
        c = math.copysign(abs(c) ** sq, c)
        s = math.copysign(abs(s) ** sq, s)
        pts.append(C + f * (af * c) + l * (side * al * s))
    return pts


NCOL = 11


def build_coat(B, pose):
    M = mats()
    J = B.J
    cl = POSE_CLOTH[pose]
    f, l, t = B.f, B.l, B.t
    n = NCOL
    # torso rows (collar, shoulder, chest, waist): centre, half depth, half width, front opening
    neck = J['neck_01']
    sh_c = (J['clavicle_l'] + J['clavicle_r']) / 2
    rows_def = [
        (neck - f * 0.012 + t * 0.012, 0.064, 0.072, 0.040, 1.0),
        (sh_c - f * 0.02 - t * 0.012, 0.098, 0.168, 0.068, 1.0),
        ((J['spine_05'] + J['spine_04']) / 2 - f * 0.01, 0.112, 0.156, 0.058, 1.0),
        (J['spine_03'] - f * 0.0, 0.086, 0.116, 0.004, 1.0),
    ]
    halves = []
    for side, s_fl, s_bl, s_fr, s_br in ((1, 'fl', 'bl', 'fr', 'br'), (-1, 'fr', 'br', 'fl', 'bl')):
        rows = []
        for ri, (C, af, al, fs, sq) in enumerate(rows_def):
            ring = _ellipse_half(C, f, l, af, al, side, fs, n, sq=sq)
            if ri == 1:     # a woman's shoulder slopes: the coat's shoulder line falls 4 cm to the seam
                ring = [p - t * (0.04 * ((p - C).dot(l) / al) ** 2) for p in ring]
            rows.append(ring)
        # skirt rows from the coat chains (they carry the pose's swing and opening)
        chain = []
        for k in range(1, 5):
            chain.append({c: J['coat_%s_%02d' % (c, k)] for c in ('fl', 'fr', 'bl', 'br')})
        hem = {}
        for c in ('fl', 'fr', 'bl', 'br'):
            p3, p4 = chain[2][c], chain[3][c]
            h = p4 + (p4 - p3) * 0.62
            hem[c] = h
        chain.append(hem)
        nrow = len(chain)
        for k, ch in enumerate(chain):
            depth = k / (nrow - 1)                        # 0 at the hip, 1 at the hem
            fl, fr, bl, br = ch[s_fl], ch[s_fr], ch[s_bl], ch[s_br]
            mid_f = (fl + fr) / 2
            mid_b = (bl + br) / 2
            fwd_h = (mid_f - mid_b)
            fwd_h.z = 0
            fwd_h = fwd_h.normalized() if fwd_h.length > 1e-4 else X.copy()
            lat = Y * side
            front_open = cl['front'] * depth ** 0.8
            vent = cl['vent'] * depth
            FE = mid_f + fwd_h * (0.004 + 0.03 * depth) + lat * (front_open - 0.012)
            if side > 0:
                FE += fwd_h * 0.006                        # the left front laps over the right
            SDp = (fl + bl) / 2
            SD = SDp + lat * (max(abs(fl.y), abs(bl.y)) + 0.078 + 0.045 * depth - abs(SDp.y))
            BE = mid_b - fwd_h * 0.028 + lat * (vent / 2)
            ctrl = [FE, fl + lat * 0.012, SD, bl + lat * 0.012, BE]
            ring = geo.spline_ring(ctrl, n)
            # folds placed on purpose: three deep folds per half, growing to the hem (the side one deepest)
            amp = 0.020 * depth ** 1.3 * cl['fold']
            cen = (mid_f + mid_b) / 2
            for j in range(1, n - 1):
                ph = j / (n - 1)
                w = math.sin(ph * math.pi * 3.0) * (0.6 + 0.4 * math.sin(ph * math.pi))
                o = ring[j] - cen
                o.z = 0
                if o.length > 1e-5:
                    ring[j] = ring[j] + o.normalized() * (amp * w)
            # the kneel: the hem cannot pass through the ground; it pools outward instead
            for j in range(n):
                if ring[j].z < 0.012:
                    d = 0.012 - ring[j].z
                    o = ring[j] - cen
                    o.z = 0
                    o = o.normalized() if o.length > 1e-5 else -X
                    ring[j] = ring[j] + o * (d * 0.8)
                    ring[j].z = 0.012
            rows.append(ring)
        verts, faces = geo.loft(rows, closed=False)
        if side > 0:                                   # keep the wool outside on both halves
            faces = [tuple(reversed(fc)) for fc in faces]
        ob = geo.mesh_obj('by_coat_%s' % ('l' if side > 0 else 'r'), verts, faces, [M['coat'], M['lining']])
        sol = ob.modifiers.new('cloth', 'SOLIDIFY')
        sol.thickness = 0.011
        sol.offset = -1.0
        sol.material_offset = 1
        sol.use_rim = True
        halves.append(ob)
    # pocket flaps (flat planes, a value step lighter on top where the light lands)
    objs = list(halves)
    for side in (1, -1):
        c = J['coat_f%s_01' % ('l' if side > 0 else 'r')]
        b = J['coat_b%s_01' % ('l' if side > 0 else 'r')]
        p = c.lerp(b, 0.42) + Y * side * 0.072 - B.t * 0.03
        tangent = (c - b)
        tangent.z = 0
        tangent.normalize()
        out = Y * side
        w, h = 0.085, 0.045
        vs = [p - tangent * w + B.t * 0.0, p + tangent * w, p + tangent * w - B.t * h + out * 0.006, p - tangent * w - B.t * h + out * 0.006]
        vs = [v + out * 0.012 for v in vs]
        objs.append(geo.mesh_obj('by_pocket', vs + [v - out * 0.008 for v in vs],
                                 [(0, 1, 2, 3), (7, 6, 5, 4), (0, 4, 5, 1), (1, 5, 6, 2), (2, 6, 7, 3), (3, 7, 4, 0)], M['coat'], smooth=False))
    # the half-belt across the back at the waist (a man's 1970s overcoat has one): it pulls the back in, so
    # the waist break and the flare over the hips read from the side and from behind
    wc = rows_def[3][0]
    pts, rad = [], []
    for k in range(9):
        a = math.radians(125 + 110 * k / 8)
        pts.append(wc + f * (0.097 * math.cos(a)) + l * (0.142 * math.sin(a)) - t * 0.005)
    v, fc = geo.tube(pts, [0.012] * 9, sides=6, hint=t, scale_w=[0.35] * 9)
    objs.append(geo.mesh_obj('by_halfbelt', v, fc, M['coat'], smooth=False))
    # notched lapels: two flat planes laid on the chest from the collar to the second button
    for side in (1, -1):
        top = neck + B.l * side * 0.05 + B.f * 0.035 - B.t * 0.01
        mid = rows_def[2][0] + B.f * 0.125 + B.l * side * 0.07
        bot = rows_def[3][0] + B.f * 0.112 + B.l * side * 0.004
        notch = rows_def[1][0] + B.f * 0.10 + B.l * side * 0.105 + B.t * 0.01
        vs = [top, notch, mid, bot, rows_def[2][0] + B.f * 0.128 + B.l * side * 0.035]
        objs.append(geo.mesh_obj('by_lapel', vs, [(0, 1, 2, 4), (4, 2, 3)], M['coat'], smooth=False))
    return objs


def build_inner(B, pose):
    """Pullover torso under the coat, the linen collar points, the neck, the red band."""
    M = mats()
    J = B.J
    f, l, t = B.f, B.l, B.t
    objs = []
    rows = []
    for C, af, al in ((J['pelvis'], 0.095, 0.13), (J['spine_03'], 0.078, 0.104), (J['spine_05'], 0.095, 0.135),
                      ((J['clavicle_l'] + J['clavicle_r']) / 2 - t * 0.02, 0.075, 0.12), (J['neck_01'] - t * 0.005, 0.055, 0.058)):
        rows.append([C + f * (af * math.cos(2 * math.pi * k / 12)) + l * (al * math.sin(2 * math.pi * k / 12)) for k in range(12)])
    v, fc = geo.loft(rows, True, True, False)
    objs.append(geo.mesh_obj('by_pullover', v, fc, M['pull']))
    # the neck: long (Modigliani's lesson, capped at 8 heads)
    h, n1 = J['head'], J['neck_01']
    v, fc = geo.tube([n1 - (h - n1) * 0.4, n1, J['neck_02'], h + (h - n1).normalized() * 0.02], [0.058, 0.055, 0.052, 0.05], sides=12, hint=f)
    objs.append(geo.mesh_obj('by_neck', v, fc, M['skin']))
    # linen collar points over the pullover, either side of the throat
    for side in (1, -1):
        a = n1 + f * 0.05 + l * side * 0.012 - t * 0.012
        b = n1 + f * 0.035 + l * side * 0.06 + t * 0.012
        c = n1 + f * 0.075 + l * side * 0.055 - t * 0.06
        objs.append(geo.mesh_obj('by_collar', [a, b, c, a + f * 0.006, b + f * 0.006, c + f * 0.006],
                                 [(0, 1, 2), (5, 4, 3), (0, 3, 4, 1), (1, 4, 5, 2), (2, 5, 3, 0)], M['linen'], smooth=False))
    # the red band: narrow, close, still. It has no bone and never flies.
    nb = n1.lerp(J['neck_02'], 0.35)
    up = (J['neck_02'] - n1).normalized()
    fw = (f - up * f.dot(up)).normalized()
    lt = up.cross(fw).normalized() * -1
    rows = []
    for dz, r in ((-0.022, 0.057), (-0.008, 0.058), (0.008, 0.056), (0.02, 0.053)):
        rows.append([nb + up * dz + fw * (r * 1.02 * math.cos(2 * math.pi * k / 14)) + lt * (r * math.sin(2 * math.pi * k / 14))
                     for k in range(14)])
    v, fc = geo.loft(rows, True, False, False)
    ob = geo.mesh_obj('by_redband', v, fc, M['red'])
    ob.modifiers.new('s', 'SOLIDIFY').thickness = 0.008
    objs.append(ob)
    return objs


# -------------------------------------------------------------------------------------------------
# head: a carved planar head, the face made of five strokes
# -------------------------------------------------------------------------------------------------

def _head_frame(B):
    J = B.J
    u = (J['head_top'] - J['head']).normalized()
    fw = (X - u * X.dot(u)).normalized()
    lt = u.cross(fw).normalized() * -1   # her left (+Y in the stand)
    if lt.dot(Y) < 0:
        lt = -lt
    return u, fw, lt


def _head_shape(sx, sy, sz):
    """Deform the unit sphere into a long, adult head with planes: flat face, high cheekbones, a firm jaw."""
    x, y, z = sx * 0.096, sy * 0.071, sz * 0.110
    if sz < 0:                                    # jaw taper, chin forward
        k = -sz
        y *= 1.0 - 0.46 * k ** 1.3
        if sx > 0:
            x *= 1.0 - 0.10 * k
        else:
            x *= 1.0 - 0.38 * k
    if sx > 0.55:                                 # the face plane
        x = 0.55 * 0.096 + (sx - 0.55) * 0.096 * 0.55
    if sz > 0.55:                                 # a flatter crown
        z = 0.55 * 0.110 + (sz - 0.55) * 0.110 * 0.8
    return x, y, z


def build_head(B, pose):
    M = mats()
    J = B.J
    u, fw, lt = _head_frame(B)
    c = J['head'] + u * 0.084 + fw * 0.012
    objs = []

    def W(x, y, z):
        return c + fw * x + lt * y + u * z

    # the planar skull: a low sphere so the planes stay big (a painter's block-in of the head)
    seg, rings = 16, 10
    verts, faces = [], []
    for i in range(rings + 1):
        th = math.pi * i / rings
        for j in range(seg):
            ph = 2 * math.pi * j / seg
            sx, sy, sz = math.sin(th) * math.cos(ph), math.sin(th) * math.sin(ph), math.cos(th)
            verts.append(W(*_head_shape(sx, sy, sz)))
    for i in range(rings):
        for j in range(seg):
            a = i * seg + j
            b = i * seg + (j + 1) % seg
            faces.append((a, b, b + seg, a + seg))
    hd = geo.mesh_obj('by_head', verts, faces, M['skin'], smooth=False)   # a painter's block-in: planes
    bm_ok = True
    objs.append(hd)
    bpy.context.view_layer.update()
    bvh = BVHTree.FromObject(hd, bpy.context.evaluated_depsgraph_get())

    def surf(y, z):
        o = W(0.3, y, z)
        hit = bvh.ray_cast(o, -fw)
        if hit[0] is None:
            return W(0.08, y, z), fw.copy()
        nrm = hit[1] if hit[1].dot(fw) > 0 else -hit[1]       # the sphere is wound inward
        return hit[0], nrm

    def stroke(name, mat, y, z, w, h, rot=0.0, lift=0.0015, depth=0.003):
        p, nrm = surf(y, z)
        p = p + nrm * lift
        # stroke axes on the surface
        a = (lt * math.cos(rot) + u * math.sin(rot))
        a = (a - nrm * a.dot(nrm)).normalized()
        b = nrm.cross(a).normalized()
        if b.dot(u) < 0:
            b = -b
        vs = []
        for s in (-1, 1):
            for r in (-1, 1):
                for d in (0, 1):
                    vs.append(p + a * (s * w / 2) + b * (r * h / 2) + nrm * (d * depth - depth * 0.5))
        # a slightly tapered box (a brush stroke is fatter in the middle)
        faces = [(0, 2, 6, 4), (1, 5, 7, 3), (0, 1, 3, 2), (4, 6, 7, 5), (0, 4, 5, 1), (2, 3, 7, 6)]
        objs.append(geo.mesh_obj(name, vs, faces, mat, smooth=False))

    def ribbon(name, mat, y0, z0, y1, z1, h, lift=0.0012, bow=0.0, n=9, blunt=0.35):
        """One brush stroke laid ON the carved face: fat in the middle, thinning to its ends."""
        top, bot = [], []
        for i in range(n):
            tt = i / (n - 1)
            y = y0 + (y1 - y0) * tt
            z = z0 + (z1 - z0) * tt + bow * math.sin(math.pi * tt)
            p, nrm = surf(y, z)
            hh = h / 2 * (blunt + (1 - blunt) * math.sin(math.pi * tt) ** 0.7)
            vv = (u - nrm * u.dot(nrm)).normalized()
            top.append(p + nrm * lift + vv * hh)
            bot.append(p + nrm * lift - vv * hh)
        vs = top + bot
        fcs = [(i, i + 1, n + i + 1, n + i) for i in range(n - 1)]
        if (vs[1] - vs[0]).cross(vs[n] - vs[0]).dot(fw) < 0:
            fcs = [tuple(reversed(f_)) for f_ in fcs]
        objs.append(geo.mesh_obj(name, vs, fcs, mat, smooth=True))

    # 1: the shadow of the eyes: one soft dark plane under each brow (no eye, no white, no pupil)
    for s in (1, -1):
        ribbon('by_eyeshadow', M['eye'], s * 0.010, 0.0175, s * 0.044, 0.019, 0.0125, lift=0.0009, bow=-0.0012, blunt=0.75)
    # 2-3: the brows, heavy and straight (her one inherited fact), the inner end a little lower
    for s in (1, -1):
        ribbon('by_brow', M['brow'], s * 0.009, 0.0235, s * 0.046, 0.027, 0.0085, lift=0.0016, blunt=0.55)
    # 4: the nose: a carved wedge, its lit plane one stroke lighter
    top = surf(0.0, 0.016)[0]
    tip = W(0, 0, -0.03)
    tip = surf(0.0, -0.03)[0] + fw * 0.02
    base_l = surf(0.011, -0.036)[0]
    base_r = surf(-0.011, -0.036)[0]
    objs.append(geo.mesh_obj('by_nose', [top, tip, base_l, base_r], [(0, 2, 1), (0, 1, 3), (1, 2, 3)], M['skin'], smooth=False))
    objs.append(geo.mesh_obj('by_nose_lit', [top + fw * 0.001 + lt * 0.001, tip + fw * 0.001, (top + base_r) / 2 + fw * 0.001],
                             [(0, 1, 2)], M['nose'], smooth=False))
    # 5: the mouth: one stroke, wide, the lower lip implied by a lighter plane below it
    ribbon('by_mouth', M['mouth'], -0.021, -0.057, 0.021, -0.057, 0.0042, lift=0.0012, bow=0.0012, blunt=0.25)

    # the hair: pulled back flat over the skull, an open face, the hairline a clean line
    # a cap whose lower edge IS the hairline (a clean painted line, no staircase): for each azimuth find the
    # polar angle where the hairline is, and lay the rows from the crown down to it
    def hairline_ok(th, ph):
        sx, sy, sz = math.sin(th) * math.cos(ph), math.sin(th) * math.sin(ph), math.cos(th)
        k = min(1.0, max(0.0, (sx + 0.15) / 0.75))
        return sz > -0.40 + 0.86 * k - 0.05 * abs(sy) * k     # high at the forehead, sloping to the nape
    seg, rings = 64, 18
    edge = []
    for j in range(seg):
        ph = 2 * math.pi * j / seg
        lo, hi = 0.05, math.pi
        for _ in range(30):
            mid = (lo + hi) / 2
            if hairline_ok(mid, ph):
                lo = mid
            else:
                hi = mid
        edge.append(lo)
    # smooth the edge a little (a brush line, not a computed contour)
    for _ in range(4):
        edge = [(edge[j - 1] + 2 * edge[j] + edge[(j + 1) % seg]) / 4 for j in range(seg)]
    hrows = []
    for i in range(1, rings + 1):
        row = []
        for j in range(seg):
            ph = 2 * math.pi * j / seg
            th = edge[j] * (i / rings) ** 0.9
            sx, sy, sz = math.sin(th) * math.cos(ph), math.sin(th) * math.sin(ph), math.cos(th)
            x, y, z = _head_shape(sx, sy, sz)
            # the hair sits close at the hairline and fuller over the crown
            g = 1.014 + 0.045 * (1 - (i / rings) ** 3)
            row.append(W(x * g - 0.003, y * (g + 0.008), z * g + 0.002))
        hrows.append(row)
    hv, hf = geo.loft(hrows, True, True, False)
    objs.append(geo.mesh_obj('by_hair', hv, hf, M['hair']))
    # the braid, doubled up into a loop and tied at the nape with lamp wick; a separate, heavy mass
    b1 = J['braid_01'] - u * 0.03 - fw * 0.005
    sw = math.radians(BRAID_SWING[pose])
    hdir = V((-math.sin(sw), 0.0, -math.cos(sw)))
    b2, b3, b4 = (b1 + hdir * (0.075 * k) for k in (1, 2, 3))
    nape = J['neck_02']
    back = (b1 - nape)
    back = back - u * back.dot(u)
    back = back.normalized() if back.length > 1e-4 else -fw
    root = b1 + u * 0.01 - back * 0.012
    # outer strand along the chain, inner strand returning nearer the nape: a loop with daylight in it
    hang = (b4 - b1)
    side = lt * 0.012
    outer = [root, b2 + back * 0.03 + side, b3 + back * 0.03 + side, b4 + back * 0.014 + side,
             b4 + hang.normalized() * 0.03 - back * 0.012]
    inner = [b4 - back * 0.038 - side, b3 - back * 0.032 - side, b2 - back * 0.02 - side, root - u * 0.012]
    pts = outer + inner
    # the doubled braid: a dark core and three strands plaited round it, so that close up it is a braid and
    # at 194 px it is one heavy loop with daylight in it
    loop = geo.curve_obj('by_braidloop', [tuple(p) for p in pts], 0.011, M['hair'], closed=True, res=6,
                         taper=[1.0, 1.05, 1.1, 1.08, 1.0, 1.0, 1.05, 1.05, 1.0])
    objs.append(loop)
    m = len(pts)
    cl = []
    for i in range(m):                          # closed Catmull-Rom centreline
        p0, p1, p2, p3 = pts[(i - 1) % m], pts[i], pts[(i + 1) % m], pts[(i + 2) % m]
        for k in range(10):
            tt = k / 10
            t2, t3 = tt * tt, tt * tt * tt
            cl.append(0.5 * ((2 * p1) + (-p0 + p2) * tt + (2 * p0 - 5 * p1 + 4 * p2 - p3) * t2 + (-p0 + 3 * p1 - 3 * p2 + p3) * t3))
    Lc = sum((cl[(i + 1) % len(cl)] - cl[i]).length for i in range(len(cl)))
    turns = Lc / 0.034                          # one crossing every 3.4 cm, as a thick plait
    for st in range(3):
        sp, acc = [], 0.0
        for i, c0 in enumerate(cl):
            d = (cl[(i + 1) % len(cl)] - cl[i - 1]).normalized()
            uu, ww = geo.frame_for(d, lt)
            ang = 2 * math.pi * (turns * acc / Lc + st / 3)
            sp.append(c0 + (uu * math.cos(ang) + ww * math.sin(ang)) * 0.0085)
            acc += (cl[(i + 1) % len(cl)] - c0).length
        sp.append(sp[0])
        v, fc = geo.tube(sp, [0.0088] * len(sp), sides=6, hint=lt, cap=False)
        objs.append(geo.mesh_obj('by_braidstrand', v, fc, M['hair']))
    # the wick tie: a narrow pale band round the root of the loop
    tie_c = root - u * 0.018 + back * 0.002
    dirn = (b2 - root).normalized()
    v, fc = geo.tube([tie_c - dirn * 0.009, tie_c + dirn * 0.009], [0.024, 0.024], sides=12)
    objs.append(geo.mesh_obj('by_wick', v, fc, M['wick']))
    # two loose strands at the temples (they lift in the run, settle at rest)
    for s in ('l', 'r'):
        sg = 1 if s == 'l' else -1
        a = W(0.05, sg * 0.066, 0.035)
        pts = [a, W(0.053, sg * 0.07, 0.012), W(0.05, sg * 0.069, -0.008)]
        objs.append(geo.curve_obj('by_strand', [tuple(p) for p in pts], 0.0026, M['hair'], res=5, taper=[1.0, 0.8, 0.35]))
    return objs


# -------------------------------------------------------------------------------------------------
# limbs, hands, boots
# -------------------------------------------------------------------------------------------------

def build_legs(B, pose):
    M = mats()
    J = B.J
    objs = []
    for s in ('l', 'r'):
        th, ca, fo = J['thigh_' + s], J['calf_' + s], J['foot_' + s]
        knee_out = (ca - th).normalized()
        v, fc = geo.tube([th + V((0, 0, 0.05)), th, th.lerp(ca, 0.5), ca, ca.lerp(fo, 0.55), fo + (fo - ca).normalized() * 0.01],
                         [0.07, 0.078, 0.068, 0.056, 0.05, 0.05], sides=9, hint=X)
        objs.append(geo.mesh_obj('by_trouser_' + s, v, fc, M['trous']))
        # the boot: a flat crepe-soled lace-up ankle boot, sole a light step (feet on the ground read)
        toe = J['toe_' + s]
        d = (toe - fo)
        hz = V((d.x, d.y, 0.0))
        hz = hz.normalized() if hz.length > 1e-4 else X.copy()
        pitch = math.atan2(d.z, V((d.x, d.y, 0)).length) - math.atan2(-0.101, 0.186)
        d_h = (hz * math.cos(pitch) + Z * math.sin(pitch)).normalized()
        up = (Z * math.cos(pitch) - hz * math.sin(pitch)).normalized()
        side = up.cross(d_h).normalized()
        sole_z = -0.121                                # from the ankle joint down to the sole
        heel = fo - d_h * 0.055
        rows = []
        prof = [(-0.06, 0.068, 0.11, 0.032), (0.0, 0.08, 0.13, 0.04), (0.08, 0.088, 0.075, 0.046), (0.15, 0.08, 0.05, 0.044),
                (0.195, 0.06, 0.035, 0.036)]
        for along, wdt, ht, _ in prof:
            cen = fo + d_h * along + up * (sole_z + ht / 2)
            ring = []
            for k in range(10):
                a = 2 * math.pi * k / 10
                ring.append(cen + side * (wdt / 2 * math.cos(a)) + up * (ht / 2 * math.sin(a) * (1.0 if math.sin(a) > 0 else 0.92)))
            rows.append(ring)
        v, fc = geo.loft(rows, True, True, True)
        objs.append(geo.mesh_obj('by_boot_' + s, v, fc, M['boot']))
        # the ankle boot's shaft over the trouser hem: a lace-up boot, not a slipper
        sh_dir = (ca - fo).normalized()
        v, fc = geo.tube([fo - sh_dir * 0.04 - d_h * 0.01, fo + sh_dir * 0.035 - d_h * 0.004],
                         [0.05, 0.049], sides=10, hint=d_h, scale_w=[0.82, 0.82])
        objs.append(geo.mesh_obj('by_bootshaft_' + s, v, fc, M['boot']))
        # the crepe sole
        srows = []
        for along, wdt, ht, _ in prof:
            cen = fo + d_h * along + up * (sole_z + 0.008)
            srows.append([cen + side * (wdt / 2 * 1.04 * math.cos(2 * math.pi * k / 10)) + up * (0.012 * math.sin(2 * math.pi * k / 10))
                          for k in range(10)])
        v, fc = geo.loft(srows, True, True, True)
        objs.append(geo.mesh_obj('by_sole_' + s, v, fc, M['sole']))
    return objs


def _on_pole(J, g):
    if 'pole_butt' not in J:
        return None
    a, b = J['pole_butt'], J['pole_tip']
    d = (b - a)
    t = (g - a).dot(d) / d.length_squared
    if t < -0.02 or t > 1.02:
        return None
    if (a + d * t - g).length < 0.03:
        return d.normalized()
    return None


def fist(name, w, g, p, side_sign):
    """A hand closed round the pole: the back of the hand from the wrist, four finger rolls stacked along
    the pole, the thumb wrapping the other way. p = pole direction."""
    M = mats()
    objs = []
    r0 = (w - g)
    r0 = r0 - p * r0.dot(p)
    r0.normalize()
    q = p.cross(r0).normalized()
    # back of the hand: a flattened box from the wrist to just past the pole
    a = (g - w).normalized()
    nrm = a.cross(p).normalized()
    rows = []
    for t_, wd, th in ((0.0, 0.058, 0.03), (0.6, 0.08, 0.03), (1.0, 0.082, 0.028)):
        cen = w.lerp(g - r0 * 0.0, t_) + nrm * 0.0 + (-r0) * 0.0
        cen = cen + q * (0.012 * t_)
        rows.append([cen + p * (wd / 2 * math.cos(2 * math.pi * k / 8)) + q * (th / 2 * math.sin(2 * math.pi * k / 8)) for k in range(8)])
    v, fc = geo.loft(rows, True, True, True)
    objs.append(geo.mesh_obj(name + '_back', v, fc, M['skin']))
    # finger rolls round the pole
    for i, off in enumerate((-0.027, -0.009, 0.009, 0.026)):
        R = 0.0215 - (0.0015 if i in (0, 3) else 0.0)
        pts, rad = [], []
        for k in range(9):
            ang = math.radians(-40 + 260 * k / 8)
            pts.append(g + p * off + (r0 * math.cos(ang) + q * math.sin(ang)) * R)
            rad.append(0.0102 - 0.0018 * k / 8)
        v, fc = geo.tube(pts, rad, sides=7, hint=p, scale_w=[0.85] * len(rad))
        objs.append(geo.mesh_obj(name + '_finger', v, fc, M['skin']))
    # the thumb wraps from the other side, at the top of the fist (towards the tip for a right hand)
    end = 0.04 * side_sign
    pts = []
    for k in range(6):
        ang = math.radians(60 - 200 * k / 5)
        pts.append(g + p * end + (r0 * math.cos(ang) - q * math.sin(ang)) * 0.023)
    v, fc = geo.tube(pts, [0.011, 0.0105, 0.01, 0.0095, 0.009, 0.008], sides=6, hint=p)
    objs.append(geo.mesh_obj(name + '_thumb', v, fc, M['skin']))
    return objs


def open_hand(name, w, g, palm_n, right, curl=0.35, spread=0.0, thumb_curl=0.4, length=1.0):
    """A long nurse's hand: palm block, four fingers of three segments, a thumb. palm_n: the palm's normal."""
    M = mats()
    objs = []
    a = (g - w).normalized()
    n = (palm_n - a * palm_n.dot(a)).normalized()
    s = a.cross(n).normalized()
    tsign = 1.0 if right else -1.0
    L = 0.098 * length
    rows = []
    for t_, wd, th in ((0.0, 0.055, 0.03), (0.5, 0.078, 0.027), (1.0, 0.084, 0.022)):
        cen = w + a * (L * t_)
        rows.append([cen + s * (wd / 2 * math.cos(2 * math.pi * k / 8)) + n * (-0.004 + th / 2 * math.sin(2 * math.pi * k / 8))
                     for k in range(8)])
    v, fc = geo.loft(rows, True, True, True)
    objs.append(geo.mesh_obj(name + '_palm', v, fc, M['skin']))
    for i, (off, ln) in enumerate(((-0.0255, 0.064), (-0.0086, 0.078), (0.0086, 0.083), (0.0255, 0.074))):
        off *= tsign
        base = w + a * (L - 0.004) + s * off
        d = a.copy()
        sp = math.radians((i - 1.5) * 4 * spread)
        d = (d * math.cos(sp) + s * math.sin(sp) * tsign).normalized()
        pts, rad = [base], []
        for k, frac in enumerate((0.45, 0.30, 0.25)):
            ang = curl * (0.8, 1.0, 0.85)[k]
            d = (d * math.cos(ang) + n * math.sin(ang)).normalized()
            pts.append(pts[-1] + d * (ln * length * frac))
        v, fc = geo.tube(pts, [0.0098, 0.0093, 0.0086, 0.0078], sides=7, hint=n, scale_w=[0.9] * 4)
        objs.append(geo.mesh_obj(name + '_finger', v, fc, M['skin']))
    # thumb: from the heel of the palm, out to the side and forward
    base = w + a * 0.025 + s * (0.026 * tsign) + n * 0.006
    d = (a * 0.8 + s * 0.3 * tsign + n * 0.3).normalized()
    pts = [base]
    for k, ln in enumerate((0.034, 0.03, 0.024)):
        pts.append(pts[-1] + d * ln * length)
        d = (d * math.cos(thumb_curl) + (a * 0.3 + n).normalized() * math.sin(thumb_curl)).normalized()
    v, fc = geo.tube(pts, [0.0125, 0.011, 0.0095, 0.008], sides=6, hint=n)
    objs.append(geo.mesh_obj(name + '_thumb', v, fc, M['skin']))
    return objs


POLE_FLAME_W = 5.0     # the pole's flame: a real point light at the cup (see boya.md, 'light')

BRAID_SWING = {'stand': 14, 'turn': 14, 'run': 32, 'jump': 70, 'strike': 26, 'kneel': 8}

HANDS = {   # per pose and side: palm normal hint and curl for an open hand (fists are found on the pole)
    'stand': {'l': (V((0.15, -1, 0)), 0.2)},
    'turn': {'l': (V((0.1, -1, 0)), 0.2), 'r': (V((0.1, 1, 0)), 0.2)},
    'run': {'l': (V((0.4, -1, 0)), 0.55)},
    'jump': {'l': (V((0.0, -0.4, -1)), 0.25)},
    'kneel': {'l': (V((0.0, -1, 0.5)), 0.5), 'r': (V((0.3, 1, 0.6)), 0.75)},
}


def build_arms(B, pose):
    M = mats()
    J = B.J
    objs = []
    for s in ('l', 'r'):
        ua, la, ha, gr = J['upperarm_' + s], J['lowerarm_' + s], J['hand_' + s], J['grip_' + s]
        fa = (ha - la).normalized()
        cuff_end = ha - fa * 0.015
        # the coat sleeve: a man's sleeve, a little wide, turned back once at the wrist
        sh = ua - V((0, 0, 0.004)) - (Y if s == 'l' else -Y) * 0.016
        dome = sh + Z * 0.03 - (Y if s == 'l' else -Y) * 0.025      # the sleeve head rounds into the shoulder
        v, fc = geo.tube([dome, sh, ua.lerp(la, 0.5), la, la.lerp(cuff_end, 0.55), cuff_end - fa * 0.03],
                         [0.025, 0.054, 0.054, 0.05, 0.047, 0.046], sides=10, hint=X)
        objs.append(geo.mesh_obj('by_sleeve_' + s, v, fc, M['coat']))
        # the turned-back cuff: the striped lining shows: a light point at each wrist
        v, fc = geo.tube([cuff_end - fa * 0.034, cuff_end - fa * 0.002], [0.0475, 0.048], sides=12, hint=X)
        ob = geo.mesh_obj('by_cuff_' + s, v, fc, M['cuff'])
        objs.append(ob)
        # the wrist and the hand
        p = _on_pole(J, gr)
        w = ha + fa * 0.005
        if p is not None:
            objs += fist('by_hand_' + s, w, gr, p if (p.dot(Z) >= 0 or True) else -p, 1 if s == 'r' else -1)
        else:
            hint, curl = HANDS.get(pose, {}).get(s, (V((0, -1 if s == 'l' else 1, 0)), 0.3))
            objs += open_hand('by_hand_' + s, w, w + (gr - ha).normalized() * 0.08, hint, s == 'r', curl=curl, length=1.04)
    return objs


def build_extras(B, pose):
    """The brass astrolabe at the right hip on its chain, the upside-down fob watch on the left lapel."""
    M = mats()
    J = B.J
    objs = []
    a, d = J['astro_chain'], J['astro_disc']
    dirn = (d - a).normalized()
    out = Z.copy() if pose == "kneel" else -Y
    v, fc = geo.tube([d - out * 0.004, d + out * 0.006], [0.04, 0.04], sides=14)
    v, fc = geo.tube([d + out * 0.004, d + out * 0.011], [0.042, 0.042], sides=14)
    objs.append(geo.mesh_obj('by_astrolabe', v, fc, M['brass'], smooth=False))
    objs.append(geo.curve_obj('by_chain', [tuple(a + out * 0.01), tuple(d - dirn * 0.042 + out * 0.01)], 0.0018, M['steel']))
    wt = J['watch'] - B.f * 0.004
    v, fc = geo.tube([wt, wt + B.f * 0.005], [0.0135, 0.0135], sides=12)
    objs.append(geo.mesh_obj('by_watch', v, fc, M['steel'], smooth=False))
    return objs


KNEEL_COAT = {   # the kneel, authored: the left front drapes over the planted thigh and falls past the knee,
                 # the back panels run down behind her and pool on the cobbles over the right calf
    'coat_fl_01': (0.06, 0.10, 0.50), 'coat_fl_02': (0.17, 0.125, 0.535), 'coat_fl_03': (0.29, 0.135, 0.53),
    'coat_fl_04': (0.36, 0.145, 0.44),
    'coat_bl_02': (-0.22, 0.13, 0.30), 'coat_bl_03': (-0.27, 0.155, 0.15), 'coat_bl_04': (-0.33, 0.175, 0.04),
    'coat_br_02': (-0.22, -0.13, 0.30), 'coat_br_03': (-0.27, -0.155, 0.15), 'coat_br_04': (-0.33, -0.175, 0.04),
    'astro_chain': (-0.03, -0.21, 0.43), 'astro_disc': (-0.10, -0.26, 0.035),   # swung down onto the pooled coat
}
KNEEL_MATCH = (0.452, -0.082, 0.168)     # at the door's near corner, where the camera can see it


def build(pose):
    MATS.clear()
    J = dict(joints.pose_joints(pose))
    if pose == 'kneel':
        J.update(KNEEL_COAT)
    B = Body(J)
    who = _caller()
    objs = []
    objs += build_legs(B, pose)
    objs += build_inner(B, pose)
    objs += build_coat(B, pose)
    objs += build_arms(B, pose)
    objs += build_head(B, pose)
    objs += build_extras(B, pose)
    info = {}
    if 'pole_butt' in J:
        lit = who == 'night'
        P = frames.pole_prop(J['pole_butt'], J['pole_tip'], lit=lit, flame_w=POLE_FLAME_W)
        for o in P['objects']:
            if o.name.startswith(('pole_cup', 'pole_neck')):
                o.visible_shadow = False      # the cup does not shade its own flame's light off her (boya.md)
    if pose == 'kneel':
        info['match'] = KNEEL_MATCH
    return info


def main(argv=None):
    ap = argparse.ArgumentParser()
    ap.add_argument('--out', default=str(OUT))
    ap.add_argument('--quality', default='draft')
    ap.add_argument('--only', default='')
    a = ap.parse_args(argv)
    rec = frames.render_all(build, {'id': 'boya', 'label': 'Boya — boyanmış figür / the painted figure'},
                            a.out, quality=a.quality, only=[s for s in a.only.split(',') if s] or None)
    print('TOTAL', rec['total_s'], rec['render_s'], rec['measured'])


if __name__ == '__main__':
    main(sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else None)
