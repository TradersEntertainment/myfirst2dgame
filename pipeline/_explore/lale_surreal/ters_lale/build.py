"""TERS LALE (the bell): Lale as her grandfather's overcoat hung like a crown imperial's bell.

    cd pipeline/_explore/lale_surreal
    nice -n 10 /opt/sunturn/venv/bin/python -m ters_lale.build --only F1,F7          # draft frames
    nice -n 10 /opt/sunturn/venv/bin/python -m ters_lale.build --first-look

Everything is lofted or deformed by rules written here on the kit's joint table (kit/joints.py, 1.66 m):
the coat is one lofted shell (wool outside, a pale satin lining inside via Solidify's material offset),
belted at the waist and flaring into a bell whose hem rolls outward like a petal lip; the collar stands up
at the back; the doubled braid loop hangs at the nape; a narrow red band sits at the throat; real hands
with four fingers and a thumb are posed per verb. Nothing on her emits light. The lining shows the hour
because it is a pale reflector cupped round her own carried flame (the pole's), see ters_lale.md.
"""
import argparse
import math
import shutil
import sys
from pathlib import Path

import bpy
from mathutils import Vector

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent))
from kit import frames, joints  # noqa: E402

from ters_lale.geo import (V, smoothstep, lerp, rot_about, perp, tube, grid_obj, mat, mat_stripes, catmull,  # noqa: E402
                           mesh_obj, subsurf)

REPO = HERE.parents[3]
OUT = REPO / 'previews' / 'character' / 'surreal' / 'ters_lale'

# ---------------------------------------------------------------------------------------------
# the carried hour: the pole's flame (the visible sun of its pool). None = unlit pole.
# ---------------------------------------------------------------------------------------------
HOURS = {
    'predawn': {'core': '#DCE0FF', 'light': '#8FA3C8', 'w': 4.0},
    'noon':    {'core': '#FFF8E0', 'light': '#FFF3E2', 'w': 4.0},
    'sunset':  {'core': '#FFD9A0', 'light': '#FF9E5E', 'w': 4.0},
}
FLAME = {'hour': 'sunset'}          # set by the driver per frame; {'hour': None} = unlit

# per-pose cloth authoring: how the bell hangs and opens
CLOTH = {
    #          trail  flare  gap_hem vent  tail  length hinge(near, far)
    'stand':  (0.0,   1.02,  7.0,    3.0,  0.0,  1.00, (9.0, 5.0)),
    'turn':   (0.0,   1.00,  7.0,    2.0,  0.0,  1.00, (6.0, 6.0)),
    'run':    (16.0,  1.22,  30.0,   20.0, 22.0, 0.97, (112.0, 70.0)),
    'jump':   (20.0,  1.50,  40.0,   34.0, 14.0, 0.88, (120.0, 105.0)),
    'strike': (10.0,  1.22,  28.0,   26.0, 10.0, 0.98, (80.0, 45.0)),
    'kneel':  (0.0,   1.06,  20.0,   26.0, 0.0,  1.00, (4.0, 0.0)),
}

_MATS = {}


def mats():
    _MATS.clear()
    _MATS.update({
        'wool': mat('tl_wool', '#3B3631', rough=0.88, spec=0.25, sheen=0.5, sheen_tint='#8C8274', bump=0.25, bump_scale=140),
        'lining': mat('tl_lining', '#BFB5A4', rough=0.40, spec=0.5, sheen=0.3, sheen_tint='#FFFFFF', aniso=0.4),
        'belt': mat('tl_belt', '#2C2824', rough=0.8, spec=0.3, sheen=0.3),
        'trouser': mat('tl_trouser', '#5A544B', rough=0.85, spec=0.25, sheen=0.3, bump=0.15, bump_scale=200),
        'boot': mat('tl_boot', '#4A3628', rough=0.45, spec=0.45, coat=0.15),
        'sole': mat('tl_sole', '#9C8662', rough=0.75, spec=0.2),
        'skin': mat('tl_skin', '#9A7860', rough=0.55, spec=0.4, sss=0.15),
        'hair': mat('tl_hair', '#1F1814', rough=0.62, spec=0.3, sheen=0.35, sheen_tint='#6A5A4C', bump=0.4, bump_scale=900),
        'red': mat('tl_red', '#922B2F', rough=0.8, spec=0.3, sheen=0.4, sheen_tint='#D06060'),
        'wick': mat('tl_wick', '#CBBE9E', rough=0.85),
        'pullover': mat('tl_pullover', '#6B6660', rough=0.9, spec=0.2, sheen=0.4),
        'linen': mat('tl_linen', '#D3CBBB', rough=0.8, spec=0.3),
        'cuff': mat_stripes('tl_cuff', '#8E877C', '#D8CFBD', freq=260.0),
    })
    return _MATS


# ---------------------------------------------------------------------------------------------
# frames along the spine
# ---------------------------------------------------------------------------------------------
CHAIN = ('pelvis', 'spine_01', 'spine_02', 'spine_03', 'spine_04', 'spine_05', 'neck_01')


def chain_at(J, L):
    """Point and tangent at arc length L (m) along pelvis -> neck_01."""
    pts = [V(J[n]) for n in CHAIN]
    acc = 0.0
    for a, b in zip(pts, pts[1:]):
        seg = (b - a).length
        if acc + seg >= L or b is pts[-1]:
            t = (L - acc) / seg if seg > 1e-9 else 0.0
            return a.lerp(b, t), (b - a).normalized()
        acc += seg
    return pts[-1], (pts[-1] - pts[-2]).normalized()


def body_frame(up):
    fwd = perp(up, Vector((1, 0, 0)))
    left = up.cross(fwd)
    return fwd, left


def sexp(c, n=2.4):
    return math.copysign(abs(c) ** (2.0 / n), c)


# ---------------------------------------------------------------------------------------------
# the coat: one lofted shell, collar -> shoulders -> belt -> bell -> rolled hem
# ---------------------------------------------------------------------------------------------
UPPER = [  # (arc length from pelvis, half-width W, half-depth D, forward offset)
    (0.175, 0.116, 0.098, 0.004),     # the belt: the waist break, 1.04 m
    (0.235, 0.146, 0.114, 0.008),
    (0.300, 0.162, 0.122, 0.010),
    (0.345, 0.170, 0.124, 0.008),     # armpit / chest
    (0.395, 0.172, 0.114, -0.004),    # the shoulder (sleeve tops)
    (0.430, 0.172, 0.104, -0.010),
    (0.462, 0.128, 0.092, -0.010),
    (0.492, 0.090, 0.080, -0.008),
    (0.512, 0.078, 0.074, -0.006),    # neck base: the collar rises from here
]


def coat(J, pose, M, capsules):
    trail, flare, gap_hem, vent_hem, tail, length, hinge = CLOTH[pose]
    ncol = 30
    rows_l, rows_r = [], []

    def gaps_upper(L):
        # the fronts: open V from the neck (42 deg) closing to the belt (4 deg)
        t = smoothstep(0.175, 0.512, L)
        return 4.0 + 38.0 * t ** 1.3

    def ring_upper(L, W, D, dx, th):
        c, up = chain_at(J, L)
        fwd, left = body_frame(up)
        return c + fwd * (dx + D * sexp(math.cos(th))) + left * (W * sexp(math.sin(th))), c, up

    def panel_angles(gap, vent):
        a0, a1 = math.radians(gap), math.radians(180.0 - vent)
        left = [lerp(a0, a1, j / (ncol - 1)) for j in range(ncol)]
        b0, b1 = math.radians(180.0 + vent), math.radians(360.0 - gap)
        right = [lerp(b0, b1, j / (ncol - 1)) for j in range(ncol)]
        return left, right

    # -- collar (turned up): per-angle height, highest at the back, flaring a little outward
    L0, W0, D0, dx0 = UPPER[-1]
    c0, up0 = chain_at(J, L0)
    fwd0, left0 = body_frame(up0)
    ncollar = 5
    collar_rows = []
    for i in range(ncollar, 0, -1):
        t = i / ncollar
        gap = 42.0 + 6.0 * t
        la, ra = panel_angles(gap, 0.0)
        rowL, rowR = [], []
        for angs, row in ((la, rowL), (ra, rowR)):
            for th in angs:
                back = (1 - math.cos(th)) / 2           # 0 front, 1 back
                h = (0.022 + 0.044 * back ** 1.2) * t
                fl = 1.0 + 0.16 * t * (0.6 + 0.4 * back)
                p = c0 + up0 * h + fwd0 * (dx0 + D0 * fl * sexp(math.cos(th))) + left0 * (W0 * fl * sexp(math.sin(th)))
                row.append(p)
        collar_rows.append((rowL, rowR))
    for rl, rr in collar_rows:
        rows_l.append(rl)
        rows_r.append(rr)

    # -- upper body rows (densified between the table's keys)
    ups = []
    keys = UPPER[::-1]
    for (La, Wa, Da, xa), (Lb, Wb, Db, xb) in zip(keys, keys[1:]):
        for k in range(2):
            t = k / 2
            ups.append((lerp(La, Lb, t), lerp(Wa, Wb, t), lerp(Da, Db, t), lerp(xa, xb, t)))
    ups.append(keys[-1])
    for (L, W, D, dx) in ups:
        la, ra = panel_angles(gaps_upper(L), 0.0)
        rows_l.append([ring_upper(L, W, D, dx, th)[0] for th in la])
        rows_r.append([ring_upper(L, W, D, dx, th)[0] for th in ra])

    # -- the bell, from the belt down
    Lw = UPPER[0][0]
    wc, wup = chain_at(J, Lw)
    pel = V(J['pelvis'])
    sp2 = V(J['spine_02'])
    down_body = (pel - sp2).normalized()
    a = math.radians(trail)
    axis = Vector((-math.sin(a), 0.0, -math.cos(a)))
    Ltot = 0.62 * length
    nb = 22
    lip_rows = []
    for i in range(1, nb + 1):
        s = i / nb
        # radii profile: waist -> hips (s .27) -> hem, a bell
        Ww, Dw = UPPER[0][1], UPPER[0][2]
        Wh, Dh = 0.182, 0.156
        WH, DH = 0.300 * flare, 0.285 * flare
        if s <= 0.27:
            u = smoothstep(0.0, 0.27, s)
            W, D = lerp(Ww, Wh, u), lerp(Dw, Dh, u)
        else:
            u = ((s - 0.27) / 0.73) ** 1.45
            W, D = lerp(Wh, WH, u), lerp(Dh, DH, u)
        gap = lerp(4.0, gap_hem, smoothstep(0.0, 1.0, s) ** 0.8)
        vent = 0.0 if s < 0.30 else lerp(0.0, vent_hem, smoothstep(0.30, 1.0, s))
        la, ra = panel_angles(gap, vent)
        w = smoothstep(0.05, 0.55, s)
        cb = wc + down_body * (Ltot * s)
        fb, lb = body_frame(-down_body)
        ch = wc + axis * (Ltot * s)
        fh, lh = body_frame(-axis)
        out = []
        for angs in (la, ra):
            row = []
            for th in angs:
                fold = 1.0 + (0.045 * math.sin(6 * th + 0.4) + 0.018 * math.sin(11 * th + 1.3)) * s ** 1.6
                cx, sy = sexp(math.cos(th)), sexp(math.sin(th))
                pb = cb + fb * (D * fold * cx) + lb * (W * fold * sy)
                ph = ch + fh * (D * fold * cx) + lh * (W * fold * sy)
                p = pb.lerp(ph, w)
                # the back tails lift more than the fronts in motion
                back = max(0.0, -math.cos(th))
                if tail and back > 0:
                    v = p - wc
                    p = wc + rot_about(v, Vector((0, 1, 0)), math.radians(tail) * back ** 1.5 * s)
                # the fronts open like petals from the closed belt: each front quarter turns about its side
                # seam (vertical hinge); near = her right (camera side), far = her left
                c_th = math.cos(th)
                if c_th > 0 and s > 0.04:
                    sgn = 1.0 if math.sin(th) > 0 else -1.0
                    hg = hinge[1] if sgn > 0 else hinge[0]
                    u = c_th ** 0.8
                    ang = math.radians(hg) * smoothstep(0.02, 0.75, s) * smoothstep(0.0, 1.0, u)
                    seam_th = math.pi / 2 if sgn > 0 else 3 * math.pi / 2
                    hp = cb.lerp(ch, w) + (fb.lerp(fh, w)) * (D * sexp(math.cos(seam_th))) + (lb.lerp(lh, w)) * (W * sexp(math.sin(seam_th)))
                    v = p - hp
                    v2 = rot_about(Vector((v.x, v.y, 0.0)), Vector((0, 0, 1)), sgn * ang)
                    p = hp + Vector((v2.x, v2.y, v.z))
                # the rolled lip: the hem's last 6 % turns outward and up, showing the lining
                if s > 0.94:
                    q = (s - 0.94) / 0.06
                    rad = (p - (ch.lerp(cb, 1 - w)))
                    rad.z = 0.0
                    if rad.length > 1e-6:
                        p = p + rad.normalized() * (0.028 * q * q) + Vector((0, 0, 0.012 * q * q))
                row.append(p)
            out.append(row)
        rows_l.append(out[0])
        rows_r.append(out[1])

    # push the bell out of legs, hands and pole; pool on the ground
    def resolve(p, s_row):
        for (a_, b_, r_) in capsules:
            ab = b_ - a_
            t = max(0.0, min(1.0, (p - a_).dot(ab) / max(ab.length_squared, 1e-9)))
            q = a_ + ab * t
            d = p - q
            if d.length < r_:
                n = d.normalized() if d.length > 1e-6 else Vector((0, -1, 0))
                p = q + n * r_
        if p.z < 0.014:
            ex = 0.014 - p.z
            rad = p - wc
            rad.z = 0.0
            if rad.length > 1e-6:
                p = p + rad.normalized() * (0.75 * ex)
            p.z = 0.014
        return p

    nupper = ncollar + len(ups)
    for rows in (rows_l, rows_r):
        for i in range(nupper, len(rows)):
            s = (i - nupper + 1) / nb
            rows[i] = [resolve(p, s) for p in rows[i]]

    obs = []
    for nm, rows in (('coat_l', rows_l), ('coat_r', rows_r)):
        # the right panel's columns run 180 -> 360, still counter-clockwise seen from above: same winding
        obs.append(grid_obj('tl_' + nm, rows, [M['wool'], M['lining']], solid=0.011, sub=1))
    return obs, (wc, wup)


def belt(J, M):
    Lw = UPPER[0][0]
    c, up = chain_at(J, Lw)
    fwd, left = body_frame(up)
    W, D, dx = UPPER[0][1] + 0.010, UPPER[0][2] + 0.010, UPPER[0][3]
    pts = []
    for k in range(40):
        th = 2 * math.pi * k / 40
        pts.append(c + fwd * (dx + D * sexp(math.cos(th))) + left * (W * sexp(math.sin(th))))
    obs = [tube('tl_belt', pts, [(0.016, 0.006)] * 40, M['belt'], n=6, ref=[up] * 40, closed=True, caps=False)]
    # the tied end: hangs short at her front left, never flies
    k0 = c + fwd * (dx + D * 0.92) + left * (W * 0.38)
    end = [k0, k0 - up * 0.07 + fwd * 0.012, k0 - up * 0.15 + fwd * 0.02 + left * 0.01]
    obs.append(tube('tl_belt_end', end, [(0.014, 0.004)] * 3, M['belt'], n=6, ref=[left] * 3))
    return obs


# ---------------------------------------------------------------------------------------------
# the inner layers seen in the V: pullover, linen collar, the red band at the throat
# ---------------------------------------------------------------------------------------------

def inner(J, M):
    obs = []
    pts, rad, refs = [], [], []
    for L, W, D in ((0.12, 0.11, 0.095), (0.25, 0.135, 0.105), (0.36, 0.14, 0.11), (0.46, 0.10, 0.085), (0.52, 0.062, 0.058)):
        c, up = chain_at(J, L)
        pts.append(c + body_frame(up)[0] * 0.0)
        rad.append((D, W))
        refs.append(body_frame(up)[0])
    obs.append(tube('tl_pullover', pts, rad, M['pullover'], n=14, ref=refs))
    # the neck
    c, up = chain_at(J, 0.50)
    hd = V(J['head'])
    htop = V(J['head_top'])
    hup = (htop - hd).normalized()
    neck = [c, V(J['neck_01']) * 0.5 + V(J['neck_02']) * 0.5, hd + hup * 0.02]
    obs.append(tube('tl_neck', neck, [0.056, 0.051, 0.048], M['skin'], n=14))
    # linen collar points: two small soft triangles at the base of the throat, out over the pullover
    fwd, left = body_frame(up)
    for sgn in (1, -1):
        base = c + fwd * 0.050 + left * (sgn * 0.030) + up * 0.005
        tri = [base + left * (sgn * 0.035) + fwd * -0.010, base, base + fwd * 0.018 - up * 0.050 + left * (sgn * 0.010)]
        obs.append(tube('tl_linen', tri, [0.008, 0.010, 0.004], M['linen'], n=6, sub=1))
    # the red band: evening, loosened to the collarbones; a narrow still band (no bones, never flies)
    rc = V(J['neck_01']) - up * 0.010
    rpts = []
    for k in range(36):
        th = 2 * math.pi * k / 36
        dip = 0.020 * (1 + math.cos(th)) / 2          # lower in front
        rpts.append(rc + fwd * (0.004 + 0.066 * math.cos(th)) + left * (0.064 * math.sin(th)) - up * dip)
    obs.append(tube('tl_redband', rpts, [(0.024, 0.011)] * 36, M['red'], n=8, ref=[up] * 36, closed=True, caps=False))
    return obs


# ---------------------------------------------------------------------------------------------
# head and hair: a long reduced head (plane of the face, brow bar, nose ridge, shadowed sockets)
# ---------------------------------------------------------------------------------------------
AX, AY, AZ = 0.092, 0.068, 0.1025


def head_frame(J):
    hd, ht = V(J['head']), V(J['head_top'])
    up = (ht - hd).normalized()
    fwd = perp(up, Vector((1, 0, 0)))
    left = up.cross(fwd)
    centre = ht - up * AZ + fwd * 0.010
    return centre, fwd, left, up


def head_shape(dx, dy, dz):
    x = AX * dx * (1.08 if dx < 0 else 1.0)
    y = AY * dy
    z = AZ * dz
    if dz < 0:
        z *= 1.14                      # a longer jaw: the chin comes down over the neck
        k = 1 - 0.24 * (-dz) ** 1.3
        y *= k
        if dx > 0:
            x *= 1 - 0.10 * (-dz) ** 2
        else:
            x *= 1 - 0.32 * (-dz) ** 1.6
    if dx > 0.2:
        f = smoothstep(0.2, 0.6, dx)
        zn = dz
        # nose ridge: from the bridge (dz .15) to the tip (dz -.30)
        if -0.38 < zn < 0.18:
            amp = 0.004 + 0.022 * smoothstep(0.18, -0.30, zn)
            if zn < -0.30:
                amp *= max(0.0, 1 - (-0.30 - zn) / 0.08)
            x += f * amp * 1.25 * math.exp(-(y / 0.0075) ** 2)
        # brow bar
        x += f * 0.011 * math.exp(-((z - 0.20 * AZ) / 0.018) ** 2) * smoothstep(0.060, 0.040, abs(y))
        # sockets: in shadow unless a flame is low and in front
        x -= f * 0.013 * math.exp(-(((abs(y) - 0.031) / 0.015) ** 2 + ((z - 0.10 * AZ) / 0.013) ** 2))
        # high flat cheekbones: a plane, not a ball
        x -= f * 0.006 * smoothstep(0.035, 0.060, abs(y)) * math.exp(-((z + 0.05 * AZ) / 0.05) ** 2)
        # a wide mouth line, barely
        x -= f * 0.002 * math.exp(-((z + 0.47 * AZ) / 0.004) ** 2) * smoothstep(0.03, 0.02, abs(y))
    return x, y, z


def head(J, M, strands=False):
    centre, fwd, left, up = head_frame(J)
    nlat, nlon = 44, 96
    def P(i, j, off=0.0, extra=None):
        phi = -math.pi / 2 + math.pi * i / nlat
        lam = 2 * math.pi * j / nlon
        dx, dy, dz = math.cos(phi) * math.cos(lam), math.cos(phi) * math.sin(lam), math.sin(phi)
        x, y, z = head_shape(dx, dy, dz)
        if off:
            x, y, z = x + dx * off, y + dy * off, z + dz * off
            if extra:
                x, y, z = extra(dx, dy, dz, x, y, z)
        return centre + fwd * x + left * y + up * z, (dx, dy, dz)
    verts, faces = [], []
    for i in range(nlat + 1):
        for j in range(nlon):
            verts.append(P(i, j)[0])
    for i in range(nlat):
        for j in range(nlon):
            j2 = (j + 1) % nlon
            faces.append((i * nlon + j, i * nlon + j2, (i + 1) * nlon + j2, (i + 1) * nlon + j))
    ob = mesh_obj('tl_head', verts, faces, [M['skin']])
    subsurf(ob, 1)
    obs = [ob]

    # hair: pulled back flat, a hairline, a mass at the low back where the braid roots
    def hairline(dx, dy):
        lam = math.atan2(dy, dx)
        return 0.40 + (-0.62 - 0.40) * ((1 - math.cos(lam)) / 2) ** 0.9

    def mass(dx, dy, dz, x, y, z):
        b = math.exp(-(((dx + 0.85) / 0.35) ** 2 + ((dz + 0.25) / 0.30) ** 2))
        return x - 0.020 * b, y, z
    nlh = nlat
    hv, hf = [], []
    for i in range(nlh + 1):
        for j in range(nlon):
            phi = -math.pi / 2 + math.pi * i / nlh
            lam = 2 * math.pi * j / nlon
            dx, dy, dz = math.cos(phi) * math.cos(lam), math.cos(phi) * math.sin(lam), math.sin(phi)
            h = hairline(dx, dy)
            off = -0.006 + 0.014 * smoothstep(h - 0.10, h + 0.03, dz)
            x, y, z = head_shape(dx, dy, dz)
            x, y, z = mass(dx, dy, dz, x + dx * off, y + dy * off, z + dz * off)
            if off > 0.0:
                # hair pulled back: faint combed ridges running back from the hairline
                rid = 0.0012 * math.sin(lam * 26) * smoothstep(h, h + 0.3, dz)
                x, y, z = x + dx * rid, y + dy * rid, z + dz * rid
            hv.append(centre + fwd * x + left * y + up * z)
    for i in range(nlh):
        for j in range(nlon):
            j2 = (j + 1) % nlon
            hf.append((i * nlon + j, i * nlon + j2, (i + 1) * nlon + j2, (i + 1) * nlon + j))
    hob = mesh_obj('tl_hair', hv, hf, [M['hair']])
    subsurf(hob, 1)
    obs.append(hob)
    # her one face mark: heavy straight dark brows (LALE 1.2), and two short dark eye slits beneath -
    # no eyes to look into, no lit points; read only when a flame is low and in front
    def surf(yl, zl, out=0.0025):
        dy, dz = yl / AY, zl / AZ
        dx = math.sqrt(max(0.05, 1 - dy * dy - dz * dz))
        x, y, z = head_shape(dx, dy, dz)
        return centre + fwd * (x + out) + left * yl + up * zl
    for sgn in (1, -1):
        bp = [surf(sgn * yy, 0.200 * AZ + 0.004 - 0.05 * (yy - 0.012), 0.003) for yy in (0.010, 0.024, 0.038, 0.050)]
        obs.append(tube('tl_brow', bp, [(0.0035, 0.002), (0.0045, 0.0022), (0.0042, 0.002), (0.0028, 0.0015)], M['hair'], n=6,
                        ref=[up] * 4, sub=0))
        ep = [surf(sgn * yy, 0.085 * AZ, 0.0) for yy in (0.022, 0.031, 0.039)]
        obs.append(tube('tl_eye', ep, [(0.0018, 0.0012), (0.0024, 0.0014), (0.0016, 0.001)], M['hair'], n=6, ref=[up] * 3, sub=0))
    if not strands:
        return obs
    # temple strands (strand_l/r): short, loose, they lift in a run
    for side in ('l', 'r'):
        a, b = V(J['strand_%s_01' % side]), V(J['strand_%s_02' % side])
        sgn = 1 if side == 'l' else -1
        top = centre + fwd * 0.018 + left * (sgn * 0.068) + up * 0.030
        d = (b - a)
        tip = top - up * 0.075 + fwd * 0.004 + left * (sgn * 0.004)
        obs.append(tube('tl_strand', catmull([top, top.lerp(tip, 0.5) + left * (sgn * 0.006), tip], 3), [0.0035] * 7, M['hair'], n=5, sub=0))
    return obs


def braid_loop(J, M):
    """The doubled braid, folded up and tied at the nape with lamp wick: a heavy teardrop loop in the
    sagittal plane (its hole reads in profile), rooted at the LOW nape and hanging along the four braid
    bones (a 0.25 m pendulum: it swings, it never streams)."""
    names = ('braid_01', 'braid_02', 'braid_03', 'braid_04')
    ch = [V(J[n]) for n in names]
    centre, fwd, left, up = head_frame(J)
    tie = centre - fwd * (AX * 1.02) - up * (AZ * 0.52)
    # the chain's own shape, moved to the tie, then followed by arc length for 0.235 m
    off = tie - ch[0]
    pts = [c + off for c in ch]
    d = pts[-1] - pts[0]
    # gravity pulls the free loop: blend the chain's direction toward straight down by 35 %
    want = 0.235
    segs = [(b - a) for a, b in zip(pts, pts[1:])]
    total = sum(sg.length for sg in segs) or 1.0
    path = [tie]
    for sg in segs:
        dirn = (sg.normalized() * 0.65 + Vector((0, 0, -1)) * 0.35).normalized()
        path.append(path[-1] + dirn * (sg.length / total * want))
    def along(sv):
        x = sv * 3
        i0 = min(2, int(x))
        return path[i0].lerp(path[i0 + 1], x - i0)
    axis = (path[-1] - path[0]).normalized()
    pa = perp(axis, fwd)                               # in the sagittal plane
    n = 40
    centre_line = []
    for k in range(n):
        u = k / n
        sv = u / 0.5 if u <= 0.5 else (1 - u) / 0.5
        side = -1 if u <= 0.5 else 1
        w = 0.026 * math.sin(math.pi * min(1.0, sv)) ** 0.6 + 0.004
        centre_line.append(along(sv) + pa * (side * w))
    centre_line = catmull(centre_line + [centre_line[0]], 2)[:-1]
    md = len(centre_line)
    dt = [(centre_line[(i + 1) % md] - centre_line[(i - 1) % md]).normalized() for i in range(md)]
    obs = []
    for strand in range(3):
        pts3 = []
        for i in range(md):
            ph = 2 * math.pi * (i / md) * 9 + strand * 2 * math.pi / 3
            a1 = perp(dt[i], left)
            b1 = dt[i].cross(a1)
            pts3.append(centre_line[i] + a1 * (0.009 * math.cos(ph)) + b1 * (0.008 * math.sin(ph)))
        obs.append(tube('tl_braid', pts3, [0.0140] * md, M['hair'], n=6, closed=True, caps=False, sub=0))
    obs.append(tube('tl_wick', [tie - axis * 0.004, tie + axis * 0.020], [(0.026, 0.022), (0.026, 0.022)], M['wick'], n=10,
                    ref=pa, sub=0))
    # the hair gathered from the skull into the tie
    obs.append(tube('tl_hairtail', [tie + fwd * 0.030 + up * 0.030, tie + fwd * 0.008 + up * 0.008, tie], [0.030, 0.024, 0.020],
                    M['hair'], n=10, sub=1))
    return obs


# ---------------------------------------------------------------------------------------------
# arms, sleeves, hands
# ---------------------------------------------------------------------------------------------

def sleeve(J, side, M):
    sh, el, wr = V(J['upperarm_' + side]), V(J['lowerarm_' + side]), V(J['hand_' + side])
    cl = V(J['clavicle_' + side])
    fore = (wr - el).normalized()
    cuff_end = wr - fore * 0.020
    cuff_start = wr - fore * 0.075
    pts = catmull([cl.lerp(sh, 0.5), sh, el, cuff_start], 3)
    rad = []
    for i, p in enumerate(pts):
        t = i / (len(pts) - 1)
        rad.append(lerp(0.056, 0.046, t))
    obs = [tube('tl_sleeve_' + side, pts, rad, M['wool'], n=12)]
    # the cuff turned back one fold: the striped sleeve lining at the wrist (a light point by night)
    obs.append(tube('tl_cuff_' + side, [cuff_start - fore * 0.005, cuff_end], [0.054, 0.052], M['cuff'], n=12, sub=1))
    # the bare wrist
    obs.append(tube('tl_wrist_' + side, [cuff_end - fore * 0.01, wr + fore * 0.01], [0.030, 0.027], M['skin'], n=10))
    return obs


def hand(J, side, mode, M, axis=None, target=None, pinch_at=None):
    """A real hand: palm, four fingers of three segments, a thumb; posed per verb.
    mode: 'grip' (round a pole, axis = the pole's direction), 'relax', 'pinch' (match), 'cup' (lantern), 'open'."""
    w = V(J['hand_' + side])
    g = V(J['grip_' + side])
    torso = V(J['spine_03'])
    f = (g - w)
    if mode == 'grip' and axis is not None:
        a = axis.normalized()
        f = f - a * f.dot(a)
    f = f.normalized()
    if mode == 'grip':
        n = f.cross(a)
        if n.dot(torso - g) < 0:
            n = -n
        palm_c = g - n * 0.024 - f * 0.012
    elif mode == 'pinch':
        n = perp(f, Vector((0, 0, -1)))
        palm_c = w + f * 0.050
    elif mode == 'cup':
        n = perp(f, (target - g) if target is not None else Vector((0, 0, -1)))
        palm_c = w + f * 0.050
    else:
        y = -1 if side == 'r' else 1
        n = perp(f, Vector((0, -y, 0)))
        palm_c = w + f * 0.050
    thumb = f.cross(n) if side == 'r' else n.cross(f)
    obs = []
    # palm: a flattened loft from the wrist to the knuckles, wider at the knuckles
    p0 = w + f * 0.004
    p1 = palm_c
    p2 = palm_c + f * 0.040
    obs.append(tube('tl_palm_' + side, [p0, p1, p2], [(0.024, 0.014), (0.040, 0.016), (0.042, 0.012)], M['skin'], n=10,
                    ref=[thumb] * 3))
    curls = {
        'grip': [(70, 95, 60)] * 4,
        'relax': [(18, 22, 12), (22, 26, 14), (26, 30, 16), (30, 34, 18)],
        'open': [(40, 50, 30), (44, 54, 30), (48, 58, 32), (52, 60, 34)],
        'cup': [(20, 26, 18), (22, 28, 18), (24, 30, 18), (26, 32, 20)],
        'pinch': [(38, 42, 20), (60, 75, 45), (70, 85, 55), (75, 90, 60)],
    }[mode]
    lens = [(0.044, 0.027, 0.021), (0.048, 0.030, 0.022), (0.045, 0.028, 0.021), (0.036, 0.022, 0.018)]
    offs = [0.027, 0.009, -0.009, -0.026]
    spread = [-2, 0, 1, 3] if mode in ('relax', 'cup') else [0, 0, 0, 0]
    k_ax = f.cross(n)
    for i in range(4):
        base = palm_c + f * 0.040 + thumb * offs[i]
        d = rot_about(f, n, math.radians(spread[i]) * (1 if side == 'r' else -1))
        pts = [base]
        for seg, c in zip(lens[i], curls[i]):
            d = rot_about(d, k_ax, math.radians(c))
            pts.append(pts[-1] + d * seg)
        r0 = 0.0095 if i < 3 else 0.0085
        obs.append(tube('tl_finger_' + side, pts, [r0, r0 * 0.92, r0 * 0.85, r0 * 0.75], M['skin'], n=7, sub=1))
    # thumb: from the heel of the palm on the thumb side
    tb = palm_c - f * 0.018 + thumb * 0.030
    if mode == 'grip':
        d1 = (f * 0.55 + thumb * 0.35 + n * 0.75).normalized()
        d2 = (f * 0.75 + n * 0.45 - thumb * 0.25).normalized()
        d3 = (f * 0.70 - thumb * 0.55 + n * 0.20).normalized()
    elif mode == 'pinch' and pinch_at is not None:
        tip = V(pinch_at)
        mid = tb.lerp(tip, 0.5) + n * 0.012 + thumb * 0.008
        obs.append(tube('tl_thumb_' + side, [tb, mid, tip], [0.011, 0.0095, 0.008], M['skin'], n=7))
        return obs
    else:
        d1 = (f * 0.55 + thumb * 0.60 + n * 0.45).normalized()
        d2 = (f * 0.80 + thumb * 0.20 + n * 0.45).normalized()
        d3 = (f * 0.85 + n * 0.45).normalized()
    pts = [tb, tb + d1 * 0.040, tb + d1 * 0.040 + d2 * 0.030, tb + d1 * 0.040 + d2 * 0.030 + d3 * 0.024]
    obs.append(tube('tl_thumb_' + side, pts, [0.012, 0.0105, 0.0095, 0.008], M['skin'], n=7))
    return obs


# ---------------------------------------------------------------------------------------------
# legs and boots (trousers to the ankle; crêpe soles as a light line on the ground)
# ---------------------------------------------------------------------------------------------

def leg(J, side, M):
    th, kn, an = V(J['thigh_' + side]), V(J['calf_' + side]), V(J['foot_' + side])
    ball, toe = V(J['ball_' + side]), V(J['toe_' + side])
    up_from_pelvis = V(J['pelvis']) + (th - V(J['pelvis'])) * 0.6 + Vector((0, 0, 0.05))
    pts = catmull([up_from_pelvis, th, th.lerp(kn, 0.55), kn, kn.lerp(an, 0.5), an + (kn - an).normalized() * 0.02], 3)
    rad = []
    for i in range(len(pts)):
        t = i / (len(pts) - 1)
        rad.append(lerp(0.080, 0.056, smoothstep(0.0, 0.6, t)) if t < 0.6 else lerp(0.056, 0.050, (t - 0.6) / 0.4))
    obs = [tube('tl_trouser_' + side, pts, rad, M['trouser'], n=12)]
    # boot
    fd = (toe - ball)
    fd = fd.normalized() if fd.length > 1e-6 else Vector((1, 0, 0))
    leg_dir = (kn - an).normalized()
    uf = perp(fd, leg_dir)
    sd = fd.cross(uf)
    heel = ball - fd * 0.165
    sole0 = heel - uf * 0.0
    obs.append(tube('tl_boot_' + side, [heel + uf * 0.038 - fd * 0.008, ball.lerp(heel, 0.5) + uf * 0.046, ball + uf * 0.030, toe + uf * 0.016 + fd * 0.012],
                    [(0.040, 0.036), (0.044, 0.040), (0.046, 0.030), (0.034, 0.018)], M['boot'], n=10, ref=[sd] * 4))
    obs.append(tube('tl_ankle_' + side, [an + leg_dir * 0.06, an, heel.lerp(ball, 0.35) + uf * 0.05], [0.046, 0.046, 0.044], M['boot'], n=10))
    obs.append(tube('tl_sole_' + side, [sole0 - fd * 0.012 + uf * 0.006, ball + uf * 0.006, toe + uf * 0.004 + fd * 0.016],
                    [(0.042, 0.008), (0.048, 0.008), (0.034, 0.007)], M['sole'], n=8, ref=[sd] * 3))
    return obs


# ---------------------------------------------------------------------------------------------
# the figure
# ---------------------------------------------------------------------------------------------

def build(pose):
    J = joints.pose_joints(pose)
    M = mats()
    obs = []
    for s in ('l', 'r'):
        obs += leg(J, s, M)
    obs += inner(J, M)
    obs += head(J, M, strands=False)   # temple strands: close shots only (they read as cables)
    obs += braid_loop(J, M)
    for s in ('l', 'r'):
        obs += sleeve(J, s, M)
    pole_axis = None
    if 'pole_butt' in J and pose != 'kneel':
        pole_axis = (V(J['pole_tip']) - V(J['pole_butt'])).normalized()
    # hands per verb
    modes = {
        'stand': {'r': 'grip', 'l': 'relax'},
        'turn': {'r': 'relax', 'l': 'relax'},
        'run': {'r': 'grip', 'l': 'open'},
        'jump': {'r': 'grip', 'l': 'open'},
        'strike': {'r': 'grip', 'l': 'grip'},
        'kneel': {'r': 'pinch', 'l': 'cup'},
    }[pose]
    info = {}
    for s in ('l', 'r'):
        md = modes[s]
        if md == 'grip':
            obs += hand(J, s, 'grip', M, axis=pole_axis)
        elif md == 'pinch':
            mf = V(J['match_flame'])
            towards = V(J['lantern']) + Vector((0, 0, 0.07))
            dd = (towards - mf).normalized()
            obs += hand(J, s, 'pinch', M, pinch_at=mf - dd * 0.050)
        elif md == 'cup':
            obs += hand(J, s, 'cup', M, target=V(J['lantern']) + Vector((0, 0, 0.12)))
        else:
            obs += hand(J, s, md, M)
    # the coat, pushed clear of the legs, the hands and the pole
    caps = []
    for s in ('l', 'r'):
        caps.append((V(J['thigh_' + s]), V(J['calf_' + s]), 0.088))
        caps.append((V(J['calf_' + s]), V(J['foot_' + s]), 0.066))
        caps.append((V(J['hand_' + s]), V(J['grip_' + s]), 0.050))
    if pole_axis is not None:
        caps.append((V(J['pole_butt']), V(J['pole_tip']), 0.030))
    co, _ = coat(J, pose, M, caps)
    obs += co
    obs += belt(J, M)
    # the pole: the kit's 1.80 m shaft and brass cup; lit with the carried hour when there is one
    if 'pole_butt' in J:
        P = frames.pole_prop(J['pole_butt'], J['pole_tip'], cup=True, lit=False)
        hr = FLAME.get('hour') if pose != 'kneel' else None
        if hr:
            h = HOURS[hr]
            frames.flame('pole_flame', tuple(V(P['cup']) + Vector((0, 0, 0.022))), h['w'], core_hex=h['core'], light_hex=h['light'],
                         size=0.017, radius=0.014)
    return info



# ---------------------------------------------------------------------------------------------
# a townsperson in the same language: Rahmi the baker (F9). His figure is his garment too: a loaf,
# not a bell - a broad round torso under a flat white apron plane, a low flat white cap, bare floured
# forearms, a grey moustache. No loop, no red, no pole, nothing lined: the apron only RECEIVES light.
# ---------------------------------------------------------------------------------------------

def build_baker(at=(1.30, 0.05), facing_deg=180.0):
    global AX, AY, AZ
    J = joints.pose_joints('turn', height=1.70)
    M = mats()
    shirt = mat('rb_shirt', '#5C5850', rough=0.9, sheen=0.3)
    apron = mat('rb_apron', '#DCD5C5', rough=0.85, spec=0.25, sheen=0.3)
    flour = mat('rb_skin', '#A27F66', rough=0.7, spec=0.3, sss=0.1)
    grey = mat('rb_grey', '#8E8A84', rough=0.8)
    trou = mat('rb_trou', '#3C3833', rough=0.85)
    before = set(bpy.data.objects)
    obs = []
    # torso: a loaf, belly forward, shoulders round and low
    rings = [(-0.05, 0.170, 0.150, 0.00), (0.06, 0.225, 0.205, 0.03), (0.17, 0.240, 0.255, 0.08), (0.28, 0.240, 0.240, 0.07),
             (0.38, 0.230, 0.190, 0.03), (0.44, 0.215, 0.150, -0.01), (0.50, 0.120, 0.100, 0.0), (0.53, 0.080, 0.080, 0.01)]
    pts, rad, refs = [], [], []
    for L, W, D, dx in rings:
        c, up = chain_at(J, max(0.0, L))
        if L < 0:
            c = c + Vector((0, 0, L))
        fwd, left = body_frame(up)
        pts.append(c + fwd * dx)
        rad.append((D, W))
        refs.append(fwd)
    obs.append(tube('rb_torso', pts, rad, shirt, n=18, ref=refs))
    # legs: straight dark trousers, flat shoes
    for sd in ('l', 'r'):
        th, kn, an = V(J['thigh_' + sd]), V(J['calf_' + sd]), V(J['foot_' + sd])
        obs.append(tube('rb_leg', [th + Vector((0, 0, 0.08)), th, kn, an], [0.115, 0.110, 0.080, 0.068], trou, n=12))
        toe = V(J['toe_' + sd])
        obs.append(tube('rb_shoe', [an + Vector((-0.06, 0, -0.07)), an.lerp(toe, 0.5) + Vector((0, 0, -0.06)), toe + Vector((0.01, 0, 0.0))],
                        [(0.050, 0.040), (0.052, 0.034), (0.040, 0.022)], M['boot'], n=10, ref=[Vector((0, 1, 0))] * 3))
    # arms: rolled sleeves to the elbow, bare floured forearms; his hands meet over his belly
    for sd in ('l', 'r'):
        sh, el, wr = V(J['upperarm_' + sd]), V(J['lowerarm_' + sd]), V(J['hand_' + sd])
        sgn = 1 if sd == 'l' else -1
        el = el + Vector((0.03, sgn * 0.08, 0.02))
        wr = Vector((0.24, sgn * 0.035, 1.00))
        obs.append(tube('rb_sleeve', [sh + Vector((0, -sgn * 0.02, 0)), el], [0.075, 0.066], shirt, n=12))
        obs.append(tube('rb_roll', [el - (el - sh).normalized() * 0.01, el + (wr - el).normalized() * 0.03], [0.070, 0.068], shirt, n=12))
        obs.append(tube('rb_fore', [el, wr], [0.052, 0.044], flour, n=12))
        J['hand_' + sd] = tuple(wr)
        J['grip_' + sd] = tuple(wr + Vector((0.025, -sgn * 0.07, -0.01)))
        obs += hand(J, sd, 'relax', {'skin': flour})
    # the apron: a flat plane from the chest to below the knee, following the belly, a neck strap
    rows = []
    for i in range(14):
        z = 1.30 - i * (0.88 / 13)
        row = []
        for j in range(11):
            u = -1 + 2 * j / 10
            yy = u * (0.15 + 0.09 * smoothstep(1.30, 0.95, z))
            if z > 0.80:
                Lz = z - 0.868
                c, up = chain_at(J, max(0.0, Lz))
                bulge = 0.19 * math.exp(-((z - 1.04) / 0.22) ** 2) + 0.12
                xx = c.x + bulge * (1 - 0.5 * u * u) + 0.03
            else:
                xx = 0.16 - (0.80 - z) * 0.04 + 0.02 * (1 - u * u)
            row.append(Vector((xx, -yy, z)))
        rows.append(row)
    obs.append(grid_obj('rb_apron', rows, [apron, apron], solid=0.006, sub=1))
    nb = chain_at(J, 0.50)[0]
    for sgn in (1, -1):
        obs.append(tube('rb_strap', [Vector((rows[0][5].x - 0.01, sgn * 0.13, 1.30)), nb + Vector((0.02, sgn * 0.075, 0.02)),
                                     nb + Vector((-0.06, sgn * 0.06, 0.04))], [0.010] * 3, apron, n=6))
    # the head: same reduced planes, rounder and heavier; a grey moustache; a low flat white cap
    sav = (AX, AY, AZ)
    AX, AY, AZ = 0.100, 0.080, 0.108
    try:
        hd = head(J, M, strands=False)
    finally:
        AX, AY, AZ = sav
    for o in hd:
        if o.name.startswith('tl_head'):
            o.data.materials[0] = flour
        else:
            o.data.materials[0] = grey      # cropped grey hair at the sides
    obs += hd
    AX2 = 0.100
    centre, fwd, left, up = head_frame(J)
    centre = V(J['head_top']) - up * 0.108 + fwd * 0.010
    mpts = [centre + fwd * (AX2 + 0.012) + left * (k * 0.030) - up * (0.050 + 0.008 * abs(k)) for k in (-1.2, -0.5, 0.0, 0.5, 1.2)]
    obs.append(tube('rb_moust', mpts, [0.008, 0.012, 0.012, 0.012, 0.008], grey, n=8))
    cap_c = centre + up * 0.060
    obs.append(tube('rb_cap', [cap_c - up * 0.020, cap_c + up * 0.060], [(0.106, 0.090), (0.112, 0.096)], apron, n=20, ref=fwd, sub=1))
    # place him: a heavy man a step in front of her, facing her
    new = [o for o in bpy.data.objects if o not in before]
    root = bpy.data.objects.new('baker_root', None)
    bpy.context.scene.collection.objects.link(root)
    for o in new:
        if o.parent is None:
            o.parent = root
    root.location = (at[0], at[1], 0.0)
    root.rotation_euler.z = math.radians(facing_deg)
    return root


def build_with_baker(pose):
    info = build(pose)
    build_baker()
    return info

# ---------------------------------------------------------------------------------------------
# driver
# ---------------------------------------------------------------------------------------------
KEY = {'id': 'ters_lale', 'label': 'Ters Lale — çan / the bell'}
FRAME_HOUR = {'F1': 'sunset', 'F2': 'sunset', 'F3': None, 'F4': None, 'F5': None, 'F6': None, 'F7': None}


def run_frames(names, quality='draft', out=OUT):
    out.mkdir(parents=True, exist_ok=True)
    recs = {}
    for n in names:
        if n == 'F9':
            print('FRAME F9', flush=True)
            FLAME['hour'] = 'sunset'
            tmp = out / '_f9'
            frames.render_all(build_with_baker, KEY, str(tmp), quality=quality, only=['F1'])
            shutil.copy(tmp / 'F1_night_stand.jpg', out / 'F9_with_baker.jpg')
            continue
        if n == 'F8':
            seq = iter(['predawn', 'noon', 'sunset'])

            def b8(pose, _s=seq):
                FLAME['hour'] = next(_s, 'sunset')
                return build(pose)
            recs[n] = frames.render_all(b8, KEY, str(out), quality=quality, only=[n])
        else:
            FLAME['hour'] = FRAME_HOUR.get(n)
            recs[n] = frames.render_all(build, KEY, str(out), quality=quality, only=[n])
        print('FRAME', n, recs[n]['render_s'], recs[n].get('measured'), flush=True)
    return recs


def first_look(out=OUT):
    """Three silhouettes (stand, run, kneel) at 194 px and the rough night frame, side by side."""
    from PIL import Image, ImageDraw
    parts = out / 'parts'
    W, H = 1920, 1080
    im = Image.new('RGB', (W, H), (128, 128, 128))
    x = 40
    base = 470
    ground_row = int(round((2.45 - 0.0) * frames.SIL_PX_PER_M))
    for pose in ('stand', 'run', 'kneel'):
        c = Image.open(parts / ('F7_%s.png' % pose)).convert('RGBA')
        bb = c.split()[3].getbbox()
        c = c.crop((max(0, bb[0] - 6), 0, min(c.width, bb[2] + 6), c.height))
        black = Image.new('RGB', c.size, (0, 0, 0))
        im.paste(black, (x, base - ground_row), c.split()[3])
        x += c.width + 40
    # the night frame, scaled into the right part
    f1 = Image.open(out / 'F1_night_stand.jpg').convert('RGB')
    s = (W - x - 40) / f1.width
    f1s = f1.resize((int(f1.width * s), int(f1.height * s)), Image.LANCZOS)
    im.paste(f1s, (x + 20, 40))
    # and the 40 px row under the silhouettes
    xs = 60
    for pose in ('stand', 'run', 'jump', 'strike', 'kneel'):
        c = Image.open(parts / ('F7_%s.png' % pose)).convert('RGBA')
        bb = c.split()[3].getbbox()
        c = c.crop((max(0, bb[0] - 6), 0, min(c.width, bb[2] + 6), c.height))
        k = 40.0 / 194.0
        c = c.resize((max(1, int(c.width * k)), max(1, int(c.height * k))), Image.LANCZOS)
        black = Image.new('RGB', c.size, (0, 0, 0))
        im.paste(black, (xs, 620 - int(ground_row * k)), c.split()[3])
        xs += c.width + 18
    # the night frame at 1:1 crop around her (what the player sees)
    crop = f1.crop((420, 560, 1060, 1040))
    im.paste(crop, (40, 640 - 30 + 30))
    p = out / 'first_look.png'
    im.save(p)
    return p


def main(argv=None):
    ap = argparse.ArgumentParser()
    ap.add_argument('--only', default='F1,F2,F3,F4,F5,F6,F7,F8')
    ap.add_argument('--quality', default='draft')
    ap.add_argument('--first-look', action='store_true')
    ap.add_argument('--sheet', action='store_true')
    a = ap.parse_args(argv)
    if a.first_look:
        run_frames(['F1', 'F7'], a.quality)
        print('FIRST_LOOK', first_look())
        return
    names = [s for s in a.only.split(',') if s]
    run_frames(names, a.quality)
    print('SHEET', frames.contact_sheet(str(OUT), KEY['label']))


if __name__ == '__main__':
    main(sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else None)
