"""Boya: the baker Rahmi (about sixty, heavy, white cap and apron, kneads at four in the morning), in the same
painted language as Lale, and frame F9: the two of them in the night street of F1.

The language is the same (paint.py: a few opaque local colours laid as strokes, the planes carved in the
geometry, the painter's key in the albedo, nothing self-lit); the SHAPE is the opposite of hers: a wide,
low, horizontal mass, a white block of apron from the chest to the shin, a white cap, bare floured forearms,
no long line, no loop, no red.

    cd pipeline/_explore/lale_surreal
    nice -n 10 /opt/sunturn/venv/bin/python -m boya.baker
"""
import math
import sys
from pathlib import Path

import bpy
from mathutils import Vector, Matrix
from mathutils.bvhtree import BVHTree

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent))
from kit import frames, joints  # noqa: E402
from boya import geo, paint  # noqa: E402
from boya import build as lale  # noqa: E402
from boya.geo import V, X, Y, Z  # noqa: E402

OUT = lale.OUT

PAL = {
    'cardigan': ['#5B5A55', '#53524D', '#62605A', '#56544F'],      # a grey knitted hırka, sleeves pushed up
    'apron': ['#D9D3C6', '#CEC7B8', '#E0DACE', '#C9C2B3'],         # white cotton, washed grey-white, flour
    'cap': ['#DDD8CC', '#D2CCBE', '#E3DED3'],
    'trous': ['#3F4247', '#393C41', '#45474B'],                      # dark blue-grey work trousers
    'shoe': ['#2E2925', '#36302B'],
    'skin': ['#9C7559', '#93694F', '#A67F62', '#8D6D58'],           # ruddier, older, oven-warm
    'flour': ['#B8A895', '#AE9E8B', '#C2B4A3'],                     # forearms dusted with flour
    'grey': ['#8E8A84', '#837F79', '#9A968F'],                      # moustache and the hair under the cap
}


def mats():
    M = {}
    M['cardigan'] = paint.paint('rb_cardigan', PAL['cardigan'], cell=0.035, stretch=(1, 1, 2.0), tilt=0.06, warp=1.0, key=0.18)
    M['apron'] = paint.paint('rb_apron', PAL['apron'], cell=0.05, stretch=(0.7, 0.7, 2.4), tilt=0.04, warp=1.0, rough=0.85, key=0.12)
    M['cap'] = paint.paint('rb_cap', PAL['cap'], cell=0.03, tilt=0.04, key=0.12)
    M['trous'] = paint.paint('rb_trous', PAL['trous'], cell=0.045, stretch=(0.8, 0.8, 1.8), tilt=0.06, warp=0.7, key=0.18)
    M['shoe'] = paint.paint('rb_shoe', PAL['shoe'], cell=0.03, tilt=0.05, rough=0.5, spec=0.45, key=0.12)
    M['skin'] = paint.paint('rb_skin', PAL['skin'], cell=0.06, stretch=(1, 1, 1.4), tilt=0.0, rough=0.7, warp=0.8, key=0.12)
    M['flour'] = paint.paint('rb_flour', PAL['flour'], cell=0.04, tilt=0.0, rough=0.8, warp=1.0, key=0.1)
    M['grey'] = paint.paint('rb_grey', PAL['grey'], cell=0.012, stretch=(2, 1, 1), tilt=0.05, key=0.1)
    M['brow'] = frames.mat_flat('rb_brow', frames.hex_lin('#5E5850'), rough=0.9, spec=0.1)
    M['eye'] = frames.mat_flat('rb_eye', frames.hex_lin('#4A3529'), rough=0.9, spec=0.1)
    M['mouth'] = frames.mat_flat('rb_mouth', frames.hex_lin('#5E3B33'), rough=0.85, spec=0.1)
    return M


def _ring(C, f, l, af, al, n=14, drop=None):
    pts = []
    for k in range(n):
        a = 2 * math.pi * k / n
        p = C + f * (af * math.cos(a)) + l * (al * math.sin(a))
        pts.append(p)
    return pts


def head(J, M, objs):
    u = (J['head_top'] - J['head']).normalized()
    fw = (X - u * X.dot(u)).normalized()
    lt = Y.copy()
    c = J['head'] + u * 0.088 + fw * 0.012

    def W(x, y, z):
        return c + fw * x + lt * y + u * z

    seg, rings = 16, 10
    verts, faces = [], []
    for i in range(rings + 1):
        th = math.pi * i / rings
        for j in range(seg):
            ph = 2 * math.pi * j / seg
            sx, sy, sz = math.sin(th) * math.cos(ph), math.sin(th) * math.sin(ph), math.cos(th)
            x, y, z = sx * 0.100, sy * 0.080, sz * 0.112
            if sz < 0:                       # a heavy jaw and jowls: wide at the bottom, not tapered
                k = -sz
                y *= 1.0 - 0.18 * k ** 2
                x *= 1.0 - 0.15 * k
            if sx > 0.6:
                x = 0.6 * 0.100 + (sx - 0.6) * 0.100 * 0.6
            verts.append(W(x, y, z))
    for i in range(rings):
        for j in range(seg):
            a = i * seg + j
            b = i * seg + (j + 1) % seg
            faces.append((a, b, b + seg, a + seg))
    hd = geo.mesh_obj('rb_head', verts, faces, M['skin'], smooth=False)
    objs.append(hd)
    bpy.context.view_layer.update()
    bvh = BVHTree.FromObject(hd, bpy.context.evaluated_depsgraph_get())

    def surf(y, z):
        hit = bvh.ray_cast(W(0.3, y, z), -fw)
        if hit[0] is None:
            return W(0.09, y, z), fw.copy()
        n = hit[1] if hit[1].dot(fw) > 0 else -hit[1]
        return hit[0], n

    def ribbon(name, mat, y0, z0, y1, z1, h, lift=0.0012, bow=0.0, n=9, blunt=0.35):
        top, bot = [], []
        for i in range(n):
            tt = i / (n - 1)
            p, nrm = surf(y0 + (y1 - y0) * tt, z0 + (z1 - z0) * tt + bow * math.sin(math.pi * tt))
            hh = h / 2 * (blunt + (1 - blunt) * math.sin(math.pi * tt) ** 0.7)
            vv = (u - nrm * u.dot(nrm)).normalized()
            top.append(p + nrm * lift + vv * hh)
            bot.append(p + nrm * lift - vv * hh)
        objs.append(geo.mesh_obj(name, top + bot, [(i, i + 1, n + i + 1, n + i) for i in range(n - 1)], mat))

    # five strokes, as hers, but another man: heavy grey brows drooping at the outer end, deep eye shadow,
    # a broad nose, and the grey moustache over a short mouth
    for s in (1, -1):
        ribbon('rb_eye', M['eye'], s * 0.012, 0.012, s * 0.046, 0.006, 0.014, lift=0.0009, blunt=0.6)
        ribbon('rb_brow', M['brow'], s * 0.008, 0.027, s * 0.05, 0.017, 0.011, lift=0.0016, blunt=0.6)
    top = surf(0.0, 0.012)[0]
    tip = surf(0.0, -0.034)[0] + fw * 0.026
    bl, br = surf(0.017, -0.042)[0], surf(-0.017, -0.042)[0]
    objs.append(geo.mesh_obj('rb_nose', [top, tip, bl, br], [(0, 2, 1), (0, 1, 3), (1, 2, 3)], M['skin'], smooth=False))
    ribbon('rb_moustache', M['grey'], -0.034, -0.052, 0.034, -0.052, 0.015, lift=0.004, bow=0.004, blunt=0.3)
    ribbon('rb_mouth', M['mouth'], -0.016, -0.068, 0.016, -0.068, 0.004, lift=0.0012, blunt=0.3)
    # the white cotton cap of a bakery: a soft low cylinder pulled over the skull, grey hair below it
    rows = []
    for zz, r in ((0.035, 1.03), (0.07, 1.04), (0.105, 0.98), (0.125, 0.75)):
        rows.append([W(0.100 * r * math.cos(2 * math.pi * k / 20) - 0.008, 0.083 * r * math.sin(2 * math.pi * k / 20), zz)
                     for k in range(20)])
    v, fc = geo.loft(rows, True, False, True)
    objs.append(geo.mesh_obj('rb_cap', v, fc, M['cap']))
    rows = []
    for zz, r in ((-0.02, 1.0), (0.04, 1.02)):
        rows.append([W(0.100 * r * math.cos(a) - 0.01, 0.084 * r * math.sin(a), zz)
                     for a in [math.radians(110 + 140 * k / 12) for k in range(13)]])
    v, fc = geo.loft(rows, False)
    objs.append(geo.mesh_obj('rb_hair', v, fc, M['grey']))
    # ears (a sixty-year-old's ears are large; they hold the cap's edge)
    for s in (1, -1):
        e = W(-0.005, s * 0.082, 0.0)
        v, fc = geo.tube([e - u * 0.03, e + u * 0.025], [0.012, 0.016], sides=6, hint=fw, scale_w=[0.5, 0.5])
        objs.append(geo.mesh_obj('rb_ear', v, fc, M['skin']))


def build_baker(at_x=1.0, facing=-1):
    """Build Rahmi standing, in the kit's 'turn' pose at 1.70 m, widened; at_x along the street, facing -X
    (towards her) when facing = -1."""
    M = mats()
    J0 = joints.pose_joints('turn', height=1.70)
    J = {}
    for k, p in J0.items():                       # widen the frame: a heavy man, the shoulders sloped and broad
        p = V(p)
        if k.startswith(('upperarm', 'lowerarm', 'hand', 'grip')):
            p.y *= 1.32
        elif k.startswith(('thigh', 'calf', 'foot', 'toe')):
            p.y *= 1.25
        if k in ('head', 'head_top', 'neck_02'):           # a short neck, the head carried forward: sixty years
            p = p + V((0.035, 0.0, -0.06))
        elif k == 'neck_01':
            p = p + V((0.015, 0.0, -0.03))
        J[k] = p
    objs = []
    f, l = X.copy(), Y.copy()
    # legs and shoes
    for s in ('l', 'r'):
        th, ca, fo = J['thigh_' + s], J['calf_' + s], J['foot_' + s]
        v, fc = geo.tube([th + V((0, 0, 0.05)), th, th.lerp(ca, 0.5), ca, fo + V((0, 0, 0.02))], [0.115, 0.11, 0.095, 0.075, 0.066], sides=10, hint=X)
        objs.append(geo.mesh_obj('rb_leg', v, fc, M['trous']))
        toe = J['toe_' + s]
        rows = []
        for along, w, h in ((-0.06, 0.075, 0.09), (0.0, 0.09, 0.1), (0.09, 0.095, 0.065), (0.17, 0.07, 0.04)):
            cen = V((fo.x + along, fo.y, 0.0 + h / 2))
            rows.append([cen + Y * (w / 2 * math.cos(2 * math.pi * k / 10)) + Z * (h / 2 * math.sin(2 * math.pi * k / 10))
                         for k in range(10)])
        v, fc = geo.loft(rows, True, True, True)
        objs.append(geo.mesh_obj('rb_shoe', v, fc, M['shoe']))
    # the body: a barrel with the belly forward and low; the cardigan
    P, S3, S5 = J['pelvis'], J['spine_03'], J['spine_05']
    sh = (J['clavicle_l'] + J['clavicle_r']) / 2
    rows = []
    for C, af, al, dx in ((P - Z * 0.06, 0.16, 0.2, 0.0), (P + Z * 0.06, 0.2, 0.21, 0.05), (S3, 0.23, 0.215, 0.08),
                          (S5, 0.18, 0.21, 0.04), (sh - Z * 0.02, 0.12, 0.2, 0.0), (J['neck_01'], 0.075, 0.08, 0.0)):
        rows.append(_ring(C + f * dx, f, l, af, al))
    v, fc = geo.loft(rows, True, True, True)
    objs.append(geo.mesh_obj('rb_body', v, fc, M['cardigan']))
    # neck: short and thick
    v, fc = geo.tube([J['neck_01'] - Z * 0.02, J['head'] + Z * 0.02], [0.07, 0.066], sides=12, hint=X)
    objs.append(geo.mesh_obj('rb_neck', v, fc, M['skin']))
    # the apron: one white block from the chest to the shin, tied at the back, curving over the belly
    rows = []
    for C, af, al, dx in ((sh - Z * 0.1, 0.13, 0.12, 0.0), (S5, 0.185, 0.17, 0.04), (S3, 0.235, 0.2, 0.08),
                          (P + Z * 0.06, 0.205, 0.21, 0.05), (P - Z * 0.15, 0.17, 0.22, 0.02), (V((0, 0, 0.36)), 0.15, 0.22, 0.0)):
        ring = []
        for k in range(13):
            a = math.radians(-66 + 132 * k / 12)
            ring.append(C + f * (dx + (af + 0.008) * math.cos(a)) + l * ((al + 0.008) * math.sin(a)))
        rows.append(ring)
    v, fc = geo.loft(rows, False)
    ob = geo.mesh_obj('rb_apron', v, fc, M['apron'])
    ob.modifiers.new('s', 'SOLIDIFY').thickness = 0.006
    objs.append(ob)
    # the apron's neck strap and waist tie (a thin white line round the barrel)
    pts = [S3 + f * (0.08 + 0.24 * math.cos(math.radians(a))) + l * (0.222 * math.sin(math.radians(a))) for a in range(80, 281, 20)]
    v, fc = geo.tube(pts, [0.008] * len(pts), sides=6, hint=Z)
    objs.append(geo.mesh_obj('rb_tie', v, fc, M['apron']))
    # the bib's neck strap
    for sgn in (1, -1):
        a0 = sh - Z * 0.1 + f * 0.12 + l * (sgn * 0.1)
        pts = [a0, J['neck_01'] + l * (sgn * 0.085) + f * 0.02, J['neck_01'] + l * (sgn * 0.07) - f * 0.07]
        v, fc = geo.tube(pts, [0.008] * 3, sides=6, hint=Z)
        objs.append(geo.mesh_obj('rb_strap', v, fc, M['apron']))
    # arms: cardigan sleeves pushed above the elbow, bare floured forearms, big hands
    for s in ('l', 'r'):
        ua, la, ha, gr = J['upperarm_' + s], J['lowerarm_' + s], J['hand_' + s], J['grip_' + s]
        v, fc = geo.tube([ua + Z * 0.01, la + (la - ua).normalized() * 0.03], [0.075, 0.07], sides=10, hint=X)
        objs.append(geo.mesh_obj('rb_sleeve', v, fc, M['cardigan']))
        v, fc = geo.tube([la + (la - ua).normalized() * 0.01, ha], [0.055, 0.042], sides=9, hint=X)
        objs.append(geo.mesh_obj('rb_forearm', v, fc, M['flour']))
        fa = (ha - la).normalized()
        sgn = 1 if s == 'l' else -1
        objs += lale.open_hand('rb_hand_' + s, ha, ha + (gr - ha).normalized() * 0.08, V((0.1, -sgn, 0)), s == 'r', curl=0.35, length=1.12)
    head(J, M, objs)
    # stand him at at_x, turned to face her
    root = bpy.data.objects.new('rahmi_root', None)
    bpy.context.scene.collection.objects.link(root)
    for o in objs:
        o.parent = root
    if facing < 0:
        root.matrix_world = Matrix.Translation((at_x, 0.05, 0)) @ Matrix.Rotation(math.pi, 4, 'Z')
    else:
        root.location = (at_x, 0.05, 0)
    return objs


def frame_f9(out_dir=OUT, quality='draft'):
    """F9: her (the stand, pole lit) and Rahmi 1.0 m to her front, in F1's night street and game camera."""
    q = frames.QUALITY[quality]
    frames.new_scene()
    lale.build('stand')                     # caller is not a kit frame -> 'night' (pole lit)
    build_baker(at_x=1.0, facing=-1)
    frames.street()
    frames.night_sky(0.8)
    frames.moon(0.8)
    frames.wall_lamp(0.55, z=2.55, watts=150.0)
    cam = frames.camera()
    frames.game_camera(cam, frames.GAME_CAM['lookahead'])
    parts = Path(out_dir) / 'parts'
    parts.mkdir(parents=True, exist_ok=True)
    s = q['scale']
    res = (int(1920 * s), int(1080 * s))
    p = str(parts / 'F9.png')
    frames.render(p, res, q['game'], exposure=0.55)
    from PIL import Image
    im = Image.open(p).convert('RGB').resize((1920, 1080), Image.LANCZOS)
    im.save(str(Path(out_dir) / 'F9_with_baker.jpg'), quality=92)
    # a 3x crop of the pair (for reading, not for the strangers)
    pa = frames.project(cam, (0.5, 0.0, 1.0), (1920, 1080))
    cx, cy = int(pa[0]), int(pa[1])
    crop = im.crop((cx - 220, cy - 150, cx + 220, cy + 150)).resize((1320, 900), Image.LANCZOS)
    crop.save(str(Path(out_dir) / 'F9_with_baker_crop3x.jpg'), quality=92)
    return str(Path(out_dir) / 'F9_with_baker.jpg')


def frame_f9_atelier(out_dir=OUT, quality='draft'):
    """The pair in the atelier light, front three-quarter, so the cast can be compared as figures."""
    q = frames.QUALITY[quality]
    frames.new_scene()
    lale.build('turn')
    build_baker(at_x=0.95, facing=-1)
    frames.atelier()
    cam = frames.camera()
    cam.location = (0.45 - 4.2 * math.sin(math.radians(12)), -4.2 * math.cos(math.radians(12)), 1.1)   # the game's side
    frames.look_at(cam, (0.45, 0.0, 0.88))
    cam.data.lens = 50
    s = q['scale']
    p = str(Path(out_dir) / 'parts' / 'F9b.png')
    frames.render(p, (int(1600 * s), int(1000 * s)), q['atelier'] * 2, exposure=0.0)
    from PIL import Image
    Image.open(p).convert('RGB').resize((1600, 1000), Image.LANCZOS).save(str(Path(out_dir) / 'F9b_pair_atelier.jpg'), quality=92)


if __name__ == '__main__':
    qual = 'final' if '--final' in sys.argv else 'draft'
    print(frame_f9(quality=qual))
    frame_f9_atelier(quality=qual)
