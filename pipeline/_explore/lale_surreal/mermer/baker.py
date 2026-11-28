"""Mermer, the cast: the baker Rahmi (about sixty, heavy, white cap and apron, kneads at four) in the same
carved language as Lale, and the extra night frame F9_with_baker.jpg (the kit's F1 street, both figures).

    cd pipeline/_explore/lale_surreal
    nice -n 10 /opt/sunturn/venv/bin/python -m mermer.baker [--out DIR]
"""
import argparse
import math
import sys
from pathlib import Path

import bpy
from mathutils import Matrix, Vector

from kit import frames, joints
from . import build as B
from . import geom as G

V = G.V

BAKER_TORSO = [   # heavy: the belly forward, shoulders round, no waist
    (0.00, 0.200, 0.165, 0.150, 2.2),
    (0.20, 0.212, 0.200, 0.132, 2.2),
    (0.42, 0.214, 0.200, 0.124, 2.2),
    (0.62, 0.218, 0.150, 0.124, 2.4),
    (0.78, 0.214, 0.112, 0.114, 2.6),
    (0.89, 0.150, 0.085, 0.085, 2.4),
    (0.95, 0.098, 0.072, 0.070, 2.2),
    (1.00, 0.074, 0.066, 0.062, 2.0),
]


def baker_joints():
    J = dict(joints.pose_joints('turn', height=1.70))
    for k in list(J):
        p = Vector(J[k])
        if k.endswith('_l') or k.endswith('_r'):
            sg = 1 if k.endswith('_l') else -1
            if k.startswith(('upperarm', 'lowerarm', 'hand', 'grip')):
                w = 0.045 if k.startswith('upperarm') else 0.075
                p = p + Vector((0.02 if not k.startswith('upperarm') else 0.0, sg * w, 0))
            if k.startswith(('thigh', 'calf', 'foot', 'ball', 'toe')):
                p = p + Vector((0, sg * 0.025, 0))
        J[k] = tuple(p)
    return J


def build_baker():
    J = baker_joints()
    M = B.materials()
    M['coat'] = B._grain(B._mat('cardigan', '#4F4A3E', rough=0.9, spec=0.2, sheen=0.3))
    M['cuff'] = M['coat']
    M['apron'] = B._grain(B._mat('apron', '#DCD6C8', rough=0.9, spec=0.2), scale=200.0, strength=0.05, drift=0.03)
    M['cap'] = B._mat('cap', '#E2DDD0', rough=0.9, spec=0.2)
    M['trousers'] = B._grain(B._mat('btrousers', '#3E3B37', rough=0.85))
    objs = []
    hd, hf = B.head(J, M)
    objs.append(hd)
    C, fwd, side, up = hf
    # short grey hair at the nape and the temples, under the cap
    hm = B._mat('greyhair', '#7E7A74', rough=0.8)
    hb = G.tube('bk_hair', [C - fwd * 0.050 - up * 0.02, C - fwd * 0.07 + up * 0.03], [0.068, 0.072], side, [hm], M=16, per=1)
    objs.append(hb)
    # the white baker's cap: a soft drum, a little proud of the skull
    rings = []
    for k, (h, r) in enumerate(((0.030, 0.093), (0.060, 0.094), (0.088, 0.083), (0.106, 0.058), (0.115, 0.020))):
        c = C + up * h - fwd * 0.006
        rings.append([c + fwd * (math.cos(2 * math.pi * j / 24) * r) + side * (math.sin(2 * math.pi * j / 24) * r * 0.92)
                      for j in range(24)])
    objs.append(G.loft('bk_cap', rings, [M['cap']], closed=True, cap1=True, subsurf=2))
    # neck, short and thick
    n1, n2 = V(J['neck_01']), V(J['neck_02'])
    objs.append(G.tube('bk_neck', [n1 - (n2 - n1), n2, V(J['head']) + up * 0.03], [0.062, 0.058, 0.055], Vector((1, 0, 0)), [M['hands']], M=16, per=2))
    old = B.TORSO
    B.TORSO = BAKER_TORSO
    try:
        body_ob, body = B.torso(J, M, 'turn')
        objs.append(body_ob)
        P, L = body
        # the apron: from the chest over the belly to the knee, tied at the waist
        angs = [-1.15 + 2.3 * k / 24 for k in range(25)]
        rows = [B.torso_ring(J, P, L, s, None, shrink=-0.012, angles=angs)[0] for s in (0.62, 0.48, 0.34, 0.18, 0.02)]
        base = rows[-1]
        for z in (0.78, 0.66, 0.54):
            drop = base[0].z - z
            rows.append([Vector((p.x - 0.03 * drop, p.y * (1 + 0.05 * drop), z)) for p in base])
        ap = G.loft('bk_apron', rows, [M['apron']], closed=False, subsurf=2, recalc=True)
        ap.modifiers.new('solid', 'SOLIDIFY').thickness = 0.006
        objs.append(ap)
        st = B.torso_ring(J, P, L, 0.30, None, shrink=-0.04, angles=[2 * math.pi * k / 40 for k in range(40)])[0]
        st2 = B.torso_ring(J, P, L, 0.33, None, shrink=-0.04, angles=[2 * math.pi * k / 40 for k in range(40)])[0]
        objs.append(G.loft('bk_string', [st, st2], [M['apron']], closed=True, subsurf=1))
    finally:
        B.TORSO = old
    for sd in ('l', 'r'):
        s, e, w = V(J['upperarm_' + sd]), V(J['lowerarm_' + sd]), V(J['hand_' + sd])
        # cardigan sleeves pushed above the elbow; forearms bare (flour work)
        objs.append(G.tube('bk_sleeve_' + sd, [s, s * 0.5 + e * 0.5, e + (w - e) * 0.15], [0.068, 0.066, 0.062], Vector((1, 0, 0)), [M['coat']], M=16, per=3))
        objs.append(G.tube('bk_forearm_' + sd, [e, w], [0.050, 0.040], Vector((1, 0, 0)), [M['hands']], M=14, per=2))
        objs += B.leg(J, M, sd, 'turn')
        objs += B.hand('bk_hand_' + sd, w, J['grip_' + sd], M, 'relax', sd == 'r', palm_hint=Vector((0, 1 if sd == 'r' else -1, 0)))
    return objs


def build_pair(pose='stand', at=(1.05, 0.30), facing_deg=180.0):
    """Lale (the kit's stand) and the baker beside her, turned towards her."""
    info = B.build(pose)
    before = set(bpy.data.objects)
    objs = build_baker()
    objs = [o for o in bpy.data.objects if o not in before]
    root = frames.empty('baker_root')
    for o in objs:
        if o.parent is None:
            o.parent = root
    root.location = (at[0], at[1], 0)
    root.rotation_euler.z = math.radians(facing_deg)
    root.scale = (1.2, 1.22, 0.985)          # a heavy man: broad and deep, a little shorter
    return info


def build_baker_only(pose):
    build_baker()
    return {}


def render_f9(out_dir, quality='draft'):
    frames.SIZES['F9'] = (1920, 1080)
    frames.FILES['F9'] = 'F9_with_baker.jpg'
    frames.CAPTIONS['F9'] = ('gece, fırıncı Rahmi ile', 'night, with the baker Rahmi')
    C = frames.Ctx()
    C.q = frames.QUALITY[quality]
    frames._DIFFUSE_BOUNCES = C.q.get('diffuse_bounces')
    C.out = str(Path(out_dir))
    C.parts = str(Path(out_dir) / 'parts')
    Path(C.parts).mkdir(parents=True, exist_ok=True)
    C.kneel_props, C.lantern_lit = ('lantern',), True
    C.times, C.done, C.meta = {}, {}, {}
    p = frames.frame_street(C, lambda pose: build_pair(pose), 'stand', 'F9')
    print('F9', p, C.times, C.meta)
    return p


def main(argv=None):
    ap = argparse.ArgumentParser()
    ap.add_argument('--out', default=str(Path(__file__).resolve().parents[4] / 'previews' / 'character' / 'surreal' / 'mermer'))
    ap.add_argument('--quality', default='draft')
    a = ap.parse_args(argv)
    render_f9(a.out, a.quality)


if __name__ == '__main__':
    main(sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else None)
