"""SERBEST — "Ateşte gölgesi, on sekiz yaşındaki kız" / "In firelight her shadow is the girl she was".

Lale is a designed, reduced, adult figure (8 heads, a sculpted face of planes, a man's coat as a lofted
cloth, the doubled braid loop, the red band, real hands). The one surreal thing is not on her: it is her
SHADOW. Under the sun and the moon (the hour that is now) she casts her own shadow, pole and all. Under any
flame (every flame keeps an hour that is not now) her shadow is the girl who left on the 05:30 bus at
eighteen: a short too-light jacket, one short single braid, the holdall in her hand, no pole. The girl's
shadow walks when she walks, but she never kneels, never strikes and never holds the pole.

How it is honest: nothing on her emits. The girl is an object that is invisible to the camera and to every
ray but shadow rays, and only FIRE lights see it (Cycles shadow linking; in Unreal: a hidden-in-game mesh
with 'cast hidden shadow' plus a lighting channel). Lale's own body blocks only the lights of now.

Run (from pipeline/_explore/lale_surreal):
    nice -n 10 /opt/sunturn/venv/bin/python -m serbest.build [draft|final] [F1,F2,...]
"""
import math
import sys
from pathlib import Path

import bpy
from mathutils import Vector

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent))
from kit import frames, joints  # noqa: E402
from serbest import geo  # noqa: E402
from serbest.geo import V, tube, ortho  # noqa: E402

REPO = HERE.parents[3]
OUT = REPO / 'previews' / 'character' / 'surreal' / 'serbest'

# ---------------------------------------------------------------------------------------------
# materials (all reflect; nothing on her emits)
# ---------------------------------------------------------------------------------------------

PALETTE = {
    'coat': '#3B3631', 'coat_lining': '#7D766C', 'trousers': '#4E4943', 'linen': '#D3CBBB', 'red': '#922B2F',
    'boot': '#5A4434', 'sole': '#C8B48C', 'skin': '#8E6B54', 'hair': '#1F1915', 'wick': '#D8CCAE',
    'glove': '#5C4330', 'brass': '#8C7448', 'steel': '#9A9C9E',
}


def mat(name, hexcol, rough=0.8, sheen=0.0, spec=0.3, metal=0.0, coat=0.0):
    m = bpy.data.materials.get('sb_' + name)
    if m:
        return m
    m = bpy.data.materials.new('sb_' + name)
    b = m.node_tree.nodes['Principled BSDF']
    b.inputs['Base Color'].default_value = (*frames.hex_lin(hexcol), 1)
    b.inputs['Roughness'].default_value = rough
    b.inputs['Metallic'].default_value = metal
    if 'Specular IOR Level' in b.inputs:
        b.inputs['Specular IOR Level'].default_value = spec
    if sheen and 'Sheen Weight' in b.inputs:
        b.inputs['Sheen Weight'].default_value = sheen
        b.inputs['Sheen Roughness'].default_value = 0.45
    if coat and 'Coat Weight' in b.inputs:
        b.inputs['Coat Weight'].default_value = coat
    return m


def M():
    return {
        'coat': mat('coat', PALETTE['coat'], 0.82, sheen=0.6),
        'lining': mat('lining', PALETTE['coat_lining'], 0.55, sheen=0.2, spec=0.45),
        'trousers': mat('trousers', PALETTE['trousers'], 0.85, sheen=0.4),
        'linen': mat('linen', PALETTE['linen'], 0.7, sheen=0.3),
        'red': mat('red', PALETTE['red'], 0.75, sheen=0.5),
        'boot': mat('boot', PALETTE['boot'], 0.45, spec=0.5),
        'sole': mat('sole', PALETTE['sole'], 0.85),
        'skin': mat('skin', PALETTE['skin'], 0.55, spec=0.35),
        'hair': mat('hair', PALETTE['hair'], 0.42, sheen=0.3, spec=0.55),
        'wick': mat('wick', PALETTE['wick'], 0.9),
        'glove': mat('glove', PALETTE['glove'], 0.5, spec=0.45),
        'brass': mat('brass', PALETTE['brass'], 0.3, metal=0.85),
        'steel': mat('steel', PALETTE['steel'], 0.3, metal=0.9),
        'girl': mat('girl', '#808080', 0.9),
    }


# ---------------------------------------------------------------------------------------------
# helpers on the joint table
# ---------------------------------------------------------------------------------------------

def lerp(a, b, t):
    return V(a) * (1 - t) + V(b) * t


def body_frame(J):
    """side (+Y, her left) and forward for the torso of this pose."""
    side = (V(J['clavicle_l']) - V(J['clavicle_r']))
    side.x = 0.0
    side = side.normalized() if side.length > 1e-4 else Vector((0, 1, 0))
    return side


# ---------------------------------------------------------------------------------------------
# the hand: a real hand (palm, four fingers in three segments, a thumb) that grips, pinches or rests
# ---------------------------------------------------------------------------------------------

def hand(name, J, side, mode, mt, axis=None, glove=False):
    """side 'l' or 'r'. mode: 'grip' (round axis through the palm centre), 'pinch' (a match), 'cup',
    'rest'. Fingers are long (a nurse's hands): palm 0.085, middle finger 0.09."""
    wrist = V(J['hand_' + side])
    grip = V(J['grip_' + side])
    elbow = V(J['lowerarm_' + side])
    f = (grip - wrist).normalized()
    sgn = 1.0 if side == 'l' else -1.0
    m = mt['glove'] if glove else mt['skin']
    objs = []
    if mode == 'grip':
        a = V(axis).normalized()
        fp = ortho(f, a)                      # palm long axis, across the pole
        n = fp.cross(a)                       # palm normal, towards the pole
        # the palm faces the pole from the body's side
        mid = V((0, 0, 0))
        if (grip + n * 0.03 - mid).y * sgn < (grip - mid).y * sgn:
            pass
        if n.y * sgn > 0:
            n = -n
        n = -n                                # palm normal points from the palm to the pole axis
        palm_c = grip - n * 0.028
        w = a
    else:
        fp = f
        # palm normal: towards the body's midline and a little down, thumb forward
        n = ortho(Vector((0, -sgn, 0)), fp)
        if mode in ('cup', 'pinch'):
            n = ortho(Vector((0, -sgn * 0.3, -1.0)), fp)
        w = n.cross(fp).normalized()
        palm_c = wrist + fp * 0.045
    # palm: a flattened tube from the wrist to the knuckles
    k_line = palm_c + fp * 0.04
    wr = palm_c - fp * 0.048
    objs.append(tube(name + '_palm', [wr - fp * 0.02, wr, palm_c, k_line], [(0.026, 0.017), (0.03, 0.016), (0.039, 0.015), (0.038, 0.012)], m,
                     ref=w, n=10, subd=1))
    # fingers
    lens = {0: (0.040, 0.025, 0.019), 1: (0.045, 0.028, 0.021), 2: (0.042, 0.026, 0.020), 3: (0.034, 0.021, 0.017)}
    radii = (0.0098, 0.0094, 0.0088, 0.0078)
    for i in range(4):
        off = (-0.025 + 0.0168 * i)
        base = k_line + w * off
        if mode == 'grip':
            # wrap around the pole axis (through grip along a)
            axis_pt = grip + a * off
            rel = base - axis_pt
            R0 = rel.length
            pts = [base - fp * 0.012, base]
            ang0 = 0.0
            for j, step in enumerate((70, 70, 65)):
                ang0 += math.radians(step)
                r = max(0.024, R0 * (0.86 - 0.12 * j))
                d = geo.rot_about(rel.normalized(), a, -ang0 * 1.0)
                pts.append(axis_pt + d * r)
            # make sure the wrap goes over the pole (towards n); flip if it went the other way
            if (pts[-1] - axis_pt).dot(n) < 0 and (pts[2] - axis_pt).dot(n) < (base - axis_pt).dot(n):
                pts = [base - fp * 0.012, base]
                ang0 = 0.0
                for j, step in enumerate((70, 70, 65)):
                    ang0 += math.radians(step)
                    r = max(0.024, R0 * (0.86 - 0.12 * j))
                    d = geo.rot_about(rel.normalized(), a, ang0)
                    pts.append(axis_pt + d * r)
        else:
            curl = {'rest': (28, 34, 22), 'cup': (35, 40, 30), 'pinch': (40, 55, 40) if i else (25, 20, 10)}[mode]
            if mode == 'pinch' and i >= 2:
                curl = (70, 80, 60)
            d = fp.copy()
            p = base.copy()
            pts = [base - fp * 0.012, base]
            for j in range(3):
                d = geo.rot_about(d, w, math.radians(curl[j]) * (1 if True else -1))
                # curl towards the palm side (n)
                if d.dot(n) < 0 and j == 0:
                    d = geo.rot_about(fp, w, -math.radians(curl[j]))
                p = p + d * lens[i][j]
                pts.append(p.copy())
        objs.append(tube('%s_f%d' % (name, i), pts, [radii[i] * 1.05, radii[i], radii[i] * 0.95, radii[i] * 0.85, radii[i] * 0.75], m,
                         ref=n, n=8, subd=1))
    # thumb: from the base of the palm on the index side, opposing the fingers
    tb = wr + fp * 0.02 + w * (-0.03) + n * 0.01
    if mode == 'grip':
        t1 = tb + (fp * 0.5 + n * 0.7 - w * 0.2).normalized() * 0.04
        t2 = t1 + (fp * 0.6 + n * 0.3 + w * 0.3).normalized() * 0.03
        t3 = t2 + (fp * 0.3 + w * 0.6 - n * 0.1).normalized() * 0.024
    elif mode == 'pinch':
        tip = k_line + fp * 0.045 + w * (-0.027) + n * 0.03
        t1 = tb + (fp * 0.6 + n * 0.5 - w * 0.3).normalized() * 0.04
        t2 = lerp(t1, tip, 0.5)
        t3 = tip
    else:
        t1 = tb + (fp * 0.6 + n * 0.3 - w * 0.5).normalized() * 0.04
        t2 = t1 + (fp * 0.8 + n * 0.3 - w * 0.2).normalized() * 0.03
        t3 = t2 + (fp * 0.85 + n * 0.3).normalized() * 0.024
    objs.append(tube(name + '_thumb', [tb, t1, t2, t3], [0.011, 0.0095, 0.0085, 0.0075], m, ref=n, n=8, subd=1))
    return objs


# ---------------------------------------------------------------------------------------------
# head: a long reduced head of planes (brow bar, nose ridge, cheek planes, a chin), hair pulled back flat
# ---------------------------------------------------------------------------------------------

def head_axes(J):
    up = (V(J['head_top']) - V(J['neck_01'])).normalized()
    fwd = ortho(Vector((1, 0, 0)), up)
    side = up.cross(fwd).normalized()          # +Y (her left) when she faces +X
    return fwd, side, up


def gauss(d, s):
    return math.exp(-(d * d) / (2 * s * s))


def sculpt_face(x, y, z):
    # x forward, y side, z up (metres, head centre at the eye line ~ 0.03 above the head joint)
    zn = z / 0.118
    if z < 0:                                   # a long jaw that narrows to a firm chin
        k = min(1.0, -zn)
        y *= (1 - 0.30 * k ** 1.3)
        x *= (1 - 0.06 * k)
    if x > 0.072:                               # the face plane
        x = 0.072 + (x - 0.072) * 0.45
    if z > 0.075 and x > 0:                     # the forehead slopes back a little
        x -= (z - 0.075) * 0.25
    # brow bar (heavy, straight)
    x += 0.0075 * gauss(z - 0.022, 0.008) * gauss(abs(y) - 0.030, 0.026) * (1 if x > 0.04 else 0)
    # eye sockets (shadowed, no eyes drawn)
    x -= 0.0085 * gauss(z - 0.004, 0.011) * gauss(abs(y) - 0.031, 0.012) * (1 if x > 0.04 else 0)
    # nose: a strong straight ridge
    if x > 0.05:
        prof = max(0.0, min(1.0, (0.025 - z) / 0.065)) if z > -0.045 else max(0.0, 1 - (-0.045 - z) / 0.012)
        x += 0.021 * prof * gauss(y, 0.0075)
    # cheekbones high and flat
    x += 0.004 * gauss(z + 0.018, 0.014) * gauss(abs(y) - 0.050, 0.012) * (1 if x > 0.03 else 0)
    # a wide quiet mouth line and the chin plane
    x -= 0.0025 * gauss(z + 0.066, 0.003) * gauss(y, 0.022) * (1 if x > 0.05 else 0)
    x += 0.004 * gauss(z + 0.097, 0.010) * gauss(y, 0.02) * (1 if x > 0.03 else 0)
    return x, y, z


def build_head(J, mt):
    fwd, side, up = head_axes(J)
    C = V(J['head_top']) - up * 0.122
    objs = [geo.ellipsoid('head', C, (fwd, side, up), (0.094, 0.071, 0.118), mt['skin'], seg=48, rings=32, subd=1, deform=sculpt_face)]
    # ears, small and close
    for s in (-1, 1):
        objs.append(geo.ellipsoid('ear', C + side * (0.069 * s) + fwd * (-0.008) + up * (-0.006), (fwd, side, up), (0.014, 0.007, 0.024),
                                  mt['skin'], seg=12, rings=8, subd=1))

    # hair: a flat cap pulled back from the face, a soft parting, covering the back of the skull
    def hair_def(x, y, z):
        x, y, z = sculpt_face(x, y, z)
        return x, y, z

    def smooth(e0, e1, v):
        t = max(0.0, min(1.0, (v - e0) / (e1 - e0)))
        return t * t * (3 - 2 * t)

    def hair_mask(dx, dy, dz):
        """1 where the face/skin shows, 0 under the hair; a smooth hairline (high forehead, hair drawn
        back over the ears, a low clean nape)."""
        face = smooth(0.05, 0.42, dx) * smooth(-0.62, -0.42, -dz)          # front, below the hairline (dz < 0.52)
        jaw = smooth(-0.05, -0.30, dz) * smooth(-0.55, -0.2, dx)           # the jaw and under the ears
        return max(face, jaw)

    bpy.ops.mesh.primitive_uv_sphere_add(radius=1.0, segments=64, ring_count=40)
    hob = bpy.context.active_object
    hob.name = 'hair_cap'
    me = hob.data
    for v in me.vertices:
        dx, dy, dz = v.co.x, v.co.y, v.co.z
        x, y, z = sculpt_face(dx * 0.094, dy * 0.071, dz * 0.118)
        k = hair_mask(dx, dy, dz)
        r = 1.0 + 0.075 * (1 - k) - 0.12 * k          # outside the skull under the hair, tucked inside on the face
        # parting: a shallow groove on the crown, hair pulled flat towards the nape
        r -= 0.03 * gauss(dy, 0.05) * smooth(0.3, 0.7, dz) * smooth(-0.2, 0.3, dx)
        v.co = C + fwd * (x * r) + side * (y * r) + up * (z * r)
    for p in me.polygons:
        p.use_smooth = True
    me.materials.append(mt['hair'])
    m = hob.modifiers.new('subd', 'SUBSURF')
    m.levels = 1
    m.render_levels = 1
    objs.append(hob)
    # heavy straight brows (the left cut by a small gap: the scar), dark, on the brow bar
    for sgn in (-1, 1):
        y0, y1 = 0.011 * sgn, 0.050 * sgn
        pts = []
        for t in (0.0, 0.33, 0.66, 1.0):
            yy = y0 + (y1 - y0) * t
            zz = 0.025 + 0.002 * math.sin(math.pi * t) - 0.004 * t
            xx, _, _ = sculpt_face(0.2, yy, zz)
            pts.append(C + fwd * (xx + 0.0015) + side * yy + up * zz)
        if sgn > 0:      # her left brow: the scar gap
            objs.append(tube('brow_l_a', pts[:2] + [lerp(pts[1], pts[2], 0.35)], [0.0032, 0.0034, 0.003], mt['hair'], ref=up, n=6, subd=1))
            objs.append(tube('brow_l_b', [lerp(pts[1], pts[2], 0.65), pts[2], pts[3]], [0.003, 0.0034, 0.0022], mt['hair'], ref=up, n=6, subd=1))
        else:
            objs.append(tube('brow_r', pts, [0.0032, 0.0035, 0.0032, 0.0022], mt['hair'], ref=up, n=6, subd=1))
    # temple strands (strand_l/r_01 -> 02): two thin loose locks
    for s_ in ('l', 'r'):
        # the rig's strand bones drive them; the mesh lies on the temple, in front of the ear
        sgn = 1 if s_ == 'l' else -1
        a2 = C + fwd * 0.052 + side * (0.072 * sgn) + up * 0.035
        m2 = C + fwd * 0.058 + side * (0.071 * sgn) - up * 0.01
        b2 = C + fwd * 0.050 + side * (0.064 * sgn) - up * 0.055
        objs.append(tube('strand_' + s_, [a2 + up * 0.02 - fwd * 0.01, a2, m2, b2], [0.0045, 0.0045, 0.004, 0.0015], mt['hair'],
                         ref=side, n=6, subd=1, cap=True))
    return objs, (C, fwd, side, up)


def build_braid(J, mt, H):
    """The doubled braid: from the nape down the braid chain and back up into the wick tie, as one rope
    with three-strand lumps; a separate mass with a gap to the collar."""
    C, fwd, side, up = H
    nape = C - fwd * 0.078 - up * 0.072
    chain = [V(J['braid_0%d' % i]) for i in range(1, 5)]
    # the braid chain is the outer edge of the loop; the loop hangs from the nape
    b1, b2, b3, b4 = chain
    down = (b4 - b1)
    if down.length < 1e-3:
        down = -up
    tie = nape - up * 0.012 - fwd * 0.006
    # the loop hangs from the tie along the braid chain, heavier and lower than the chain's own swing
    hang = (b4 - b1)
    L = 0.25
    dirv = hang.normalized() if hang.length > 1e-3 else -up
    dirv = (dirv * 0.6 + (-up) * 0.4).normalized()
    bottom = tie + dirv * L * 0.82
    outer = [tie, tie + dirv * L * 0.3 - fwd * 0.03, tie + dirv * L * 0.62 - fwd * 0.03, bottom]
    inner = [tie + dirv * L * 0.62 + fwd * 0.012 + side * 0.006, tie + dirv * L * 0.3 + fwd * 0.012 + side * 0.008]
    path = geo.catmull(outer + inner + [tie + side * 0.008 + fwd * 0.006], 36)
    rad = [0.019 if 0.05 < i / 35 < 0.95 else 0.013 for i in range(36)]

    def lumps(i, k, th):
        return 0.0035 * math.cos(3 * th + i * 2.1)

    objs = [tube('braid_loop', path, rad, mt['hair'], ref=side, n=10, subd=1, radial=lumps)]
    # the lamp-wick tie: a flat pale band around the root
    td = (path[3] - path[0]).normalized()
    objs.append(tube('braid_wick', [tie - td * 0.008, tie + td * 0.012], [0.024, 0.024], mt['wick'], ref=side, n=12, subd=1))
    return objs


# ---------------------------------------------------------------------------------------------
# legs, boots
# ---------------------------------------------------------------------------------------------

def build_legs(J, mt, side_v, kneel=False):
    objs = []
    for s in ('l', 'r'):
        hip = V(J['thigh_' + s]) + Vector((0, 0, 0.07))
        knee, ankle = V(J['calf_' + s]), V(J['foot_' + s])
        ball, toe = V(J['ball_' + s]), V(J['toe_' + s])
        hem = ankle + (knee - ankle).normalized() * 0.03
        pts = [hip, lerp(hip, knee, 0.45), knee, lerp(knee, ankle, 0.5), hem]
        objs.append(tube('leg_' + s, pts, [(0.078, 0.082), (0.068, 0.070), 0.054, (0.050, 0.052), (0.052, 0.054)], mt['trousers'],
                         ref=side_v, n=12, subd=1))
        # boot: ankle shaft, then the foot (flattened), crêpe sole under it
        fdir = (toe - ankle)
        fdir.z = 0 if not kneel or s == 'l' else fdir.z
        fl = (ball - ankle)
        heel = ankle - fl.normalized() * 0.035 + (ball - ankle) * 0.0
        heel = heel + Vector((0, 0, -(ankle.z - min(ball.z, toe.z)) * 0.78))
        objs.append(tube('boot_' + s, [ankle + (knee - ankle).normalized() * 0.07, ankle, lerp(ankle, ball, 0.5), ball, toe],
                         [0.046, (0.046, 0.05), (0.043, 0.036), (0.041, 0.028), (0.03, 0.02)], mt['boot'], ref=side_v, n=12, subd=1))
        objs.append(tube('heel_' + s, [ankle, heel], [0.044, (0.04, 0.036)], mt['boot'], ref=side_v, n=10, subd=1))
        # the crêpe sole: a pale strip from heel to toe
        sole_dir = (toe - heel)
        nrm = sole_dir.normalized().cross(side_v).normalized()
        if nrm.z > 0:
            nrm = -nrm
        sa, sb = heel + nrm * 0.022, toe + nrm * 0.012 + sole_dir.normalized() * 0.006
        objs.append(tube('sole_' + s, [sa, lerp(sa, sb, 0.5), sb], [(0.040, 0.010), (0.043, 0.010), (0.030, 0.009)], mt['sole'],
                         ref=side_v, n=10, subd=1))
    return objs


# ---------------------------------------------------------------------------------------------
# the coat: body loft (buttoned to the second button), skirt panels on the four coat chains, sleeves
# ---------------------------------------------------------------------------------------------

COAT_PARAMS = {        # vent opening at the hem, fold amplitude, fronts' gap at the hem
    'stand': (0.006, 1.0, 0.05), 'turn': (0.006, 1.0, 0.05), 'run': (0.07, 1.2, 0.12), 'jump': (0.12, 1.3, 0.18),
    'strike': (0.08, 1.2, 0.16), 'kneel': (0.05, 1.5, 0.08),
}


def build_coat(J, mt, pose, side_v):
    objs = []
    pel = V(J['pelvis'])
    s2, s3, s5, n1 = V(J['spine_02']), V(J['spine_03']), V(J['spine_05']), V(J['neck_01'])
    sh = lerp(s5, n1, 0.62)
    top = lerp(s5, n1, 0.9)
    # torso loft: hip, waist break (0.63 H), chest, shoulder, collar
    pts = [pel - (s3 - pel).normalized() * 0.02, lerp(pel, s2, 0.5), s3, s5, sh, top]
    radii = [(0.166, 0.112), (0.156, 0.106), (0.140, 0.098), (0.160, 0.108), (0.184, 0.096), (0.082, 0.072)]
    objs.append(tube('coat_body', pts, radii, mt['coat'], ref=side_v, n=18, subd=2,
                     radial=lambda i, k, th: (0.004 * math.cos(th * 2) if i in (4,) else 0.0)))
    # lapels: two flat lighter-edged panels in a V on the chest, linen shirt in the V, the red band above
    fwd = ortho(Vector((1, 0, 0)), (n1 - s3))
    upv = (n1 - s3).normalized()
    v_bot = lerp(s3, s5, 0.75) + fwd * 0.112
    for sgn in (-1, 1):
        a = lerp(s5, n1, 0.78) + fwd * 0.07 + side_v * (0.045 * sgn)
        b = lerp(s5, sh, 0.5) + fwd * 0.112 + side_v * (0.095 * sgn)
        rows = [[a, a + side_v * 0.02 * sgn], [lerp(a, v_bot, 0.5) + fwd * 0.012 + side_v * 0.02 * sgn, b], [v_bot, v_bot + side_v * 0.01 * sgn]]
        objs.append(geo.grid_panel('lapel_%d' % sgn, rows, mt['coat'], thickness=0.008, subd=1))
    shirt = [[lerp(s5, n1, 0.85) + fwd * 0.062 + side_v * -0.04, lerp(s5, n1, 0.85) + fwd * 0.062 + side_v * 0.04],
             [lerp(s5, sh, 0.7) + fwd * 0.104 + side_v * -0.02, lerp(s5, sh, 0.7) + fwd * 0.104 + side_v * 0.02],
             [v_bot + fwd * -0.003 + side_v * -0.004, v_bot + fwd * -0.003 + side_v * 0.004]]
    objs.append(geo.grid_panel('shirt_v', shirt, mt['linen'], thickness=0.004, subd=1))
    # collar of the coat: a soft roll behind the neck
    cb = lerp(s5, n1, 0.85)
    objs.append(tube('coat_collar', [cb - upv * 0.01, cb + upv * 0.045], [(0.085, 0.07), (0.072, 0.062)], mt['coat'], ref=side_v, n=14,
                     subd=1, cap=False, radial=lambda i, k, th: (-0.03 if math.cos(th - math.pi / 2) > 0.85 else 0.0)))

    # skirt: rows from the four chains (01..04) and an extrapolated hem
    vent, foldk, gap = COAT_PARAMS.get(pose, COAT_PARAMS['stand'])
    lv = []
    for i in range(1, 5):
        lv.append({c: V(J['coat_%s_0%d' % (c, i)]) for c in ('fl', 'fr', 'bl', 'br')})
    hem = {c: lv[3][c] + (lv[3][c] - lv[2][c]) * 0.62 for c in lv[3]}
    lv.append(hem)
    # extra top row at the waist, inside the coat body, so the skirt grows out of it without a step
    c1 = sum(lv[0].values(), Vector()) / 4
    top_c = lerp(pel, s2, 0.9)
    lv.insert(0, {c: top_c + (lv[0][c] - c1) * 0.80 for c in lv[0]})
    rows_r, rows_l = [], []
    nlev = len(lv)
    vent_top = 2.4                                 # in levels: the vent opens from about the hip down
    for li, L in enumerate(lv):
        t = li / (nlev - 1)
        cfront = (L['fl'] + L['fr']) / 2
        cback = (L['bl'] + L['br']) / 2
        bdir = (cback - cfront)
        bdir.z = 0
        bdir = bdir.normalized() if bdir.length > 1e-4 else Vector((-1, 0, 0))
        out = 0.045 + 0.045 * t
        sR = (L['fr'] + L['br']) / 2 + Vector((0, -1, 0)) * out
        sL = (L['fl'] + L['bl']) / 2 + Vector((0, 1, 0)) * out
        bc = cback + bdir * (0.012 + 0.012 * t)
        vo = 0.0 if li < vent_top else vent * min(1.0, (li - vent_top + 1) / (nlev - vent_top))
        bcR = bc + Vector((0, -1, 0)) * vo * 0.5 + bdir * 0.004
        bcL = bc + Vector((0, 1, 0)) * vo * 0.5
        # fronts: close to the centre in the stand, opening with the pose
        fgap = 0.03 + gap * t
        frE = cfront + (L['fr'] - cfront).normalized() * (fgap / 2) + (-bdir) * 0.02
        flE = cfront + (L['fl'] - cfront).normalized() * (fgap / 2) + (-bdir) * 0.02
        right = geo.catmull([frE, L['fr'], sR, L['br'], bcR], 11)
        left = geo.catmull([bcL, L['bl'], sL, L['fl'], flE], 11)
        for row, arr in ((right, rows_r), (left, rows_l)):
            c = (cfront + cback) / 2
            newrow = []
            for k, p in enumerate(row):
                d = p - c
                d.z = 0
                dn = d.normalized() if d.length > 1e-5 else Vector((1, 0, 0))
                amp = foldk * (0.003 + 0.012 * t ** 1.4)
                ph = k / (len(row) - 1)
                q = p + dn * (amp * math.sin(2 * math.pi * 2.5 * ph + li * 0.6) + 0.05 * t * t)
                if q.z < 0.012:                     # pooling on the ground
                    q = q + dn * (0.012 - q.z) * 0.9
                    q.z = 0.012
                newrow.append(q)
            arr.append(newrow)
    objs.append(geo.grid_panel('coat_skirt_r', rows_r, mt['coat'], thickness=0.014, subd=2))
    objs.append(geo.grid_panel('coat_skirt_l', rows_l, mt['coat'], thickness=0.014, subd=2))
    # the grey lining shows at the open fronts and the vent: a slightly smaller inner skirt
    inner = []
    for rr, rl in zip(rows_r, rows_l):
        row = rr + rl
        c = sum(row, Vector()) / len(row)
        inner.append([c + (p - c) * 0.965 for p in row])
    objs.append(geo.grid_panel('coat_lining', inner, mt['lining'], thickness=0.004, subd=1))
    # sleeves: from the shoulder seam to the turned-back striped cuff
    for s in ('l', 'r'):
        cl, ua, la, wr = V(J['clavicle_' + s]), V(J['upperarm_' + s]), V(J['lowerarm_' + s]), V(J['hand_' + s])
        shp = ua + (ua - cl).normalized() * 0.03 + Vector((0, 0, 0.012))
        cuff_a = wr + (la - wr).normalized() * 0.075
        cuff_b = wr + (la - wr).normalized() * 0.02
        objs.append(tube('sleeve_' + s, [shp + (cl - ua).normalized() * 0.04, shp, lerp(shp, la, 0.5), la, lerp(la, cuff_a, 0.5), cuff_a],
                         [0.040, 0.054, 0.051, 0.047, 0.044, 0.043], mt['coat'], ref=side_v, n=12, subd=1))
        objs.append(tube('cuff_' + s, [cuff_a + (la - wr).normalized() * 0.004, cuff_b], [0.048, 0.047], mt['linen'], ref=side_v, n=12,
                         subd=1))
    return objs


def build_neck(J, mt, H):
    C, fwd, side, up = H
    n1 = V(J['neck_01'])
    a = n1 - (V(J['head']) - n1) * 0.4
    b = C - up * 0.06 - fwd * 0.012
    objs = [tube('neck', [a, n1, b], [(0.05, 0.047), (0.046, 0.044), (0.043, 0.041)], mt['skin'], ref=side, n=12, subd=1)]
    # the narrow red band: wound once, close at the throat; it never flies (no bone)
    ba = lerp(n1, b, 0.15)
    bb = lerp(n1, b, 0.55)
    objs.append(tube('red_band', [ba, lerp(ba, bb, 0.5), bb], [(0.056, 0.054), (0.058, 0.055), (0.053, 0.051)], mt['red'], ref=side, n=16,
                     subd=1))
    # the knot's short tail tucked flat under the band at the front (moves with the neck only)
    return objs


def build_extras(J, mt, side_v):
    objs = []
    # the fob watch, upside down on the left lapel (steel)
    w = V(J['watch'])
    w = Vector((lerp(J['spine_05'], J['spine_04'], 0.5).x + 0.108, w.y, w.z + 0.03))
    objs.append(geo.ellipsoid('watch', w, (Vector((1, 0, 0)), side_v, Vector((0, 0, 1))), (0.006, 0.016, 0.016),
                              mt['steel'], seg=16, rings=8, subd=0))
    # the astrolabe at the right hip on its chain (brass), face to her thigh
    ch, dc = V(J['astro_chain']), V(J['astro_disc'])
    objs.append(tube('astro_chain', [ch + Vector((0.0, -0.03, 0.02)), dc + Vector((0, -0.03, 0.06))], [0.003, 0.003], mt['steel'], n=6, subd=0))
    objs.append(geo.ellipsoid('astrolabe', dc + Vector((0, -0.035, 0.0)), (Vector((1, 0, 0)), Vector((0, 1, 0)), Vector((0, 0, 1))),
                              (0.06, 0.008, 0.06), mt['brass'], seg=24, rings=8, subd=0))
    return objs


# ---------------------------------------------------------------------------------------------
# THE GIRL — the shadow of eighteen. Invisible to camera, diffuse and gloss; seen only by fire.
# ---------------------------------------------------------------------------------------------

def girl_joints(pose):
    """Her legs walk with Lale (stand, run, jump); she never kneels and never strikes: in those poses she
    stands where Lale is."""
    if pose in ('stand', 'run', 'jump'):
        G = dict(joints.pose_joints(pose))
    else:
        G = dict(joints.pose_joints('stand'))
        dx = joints.pose_joints(pose)['pelvis'][0] - G['pelvis'][0]
        if pose == 'kneel':
            dx = -0.05
        G = {k: (v[0] + dx, v[1], v[2]) for k, v in G.items()}
    return G


def build_girl(pose, mt):
    G = girl_joints(pose)
    m = mt['girl']
    side_v = Vector((0, 1, 0))
    objs = []
    pel, s3, s5, n1 = V(G['pelvis']), V(G['spine_03']), V(G['spine_05']), V(G['neck_01'])
    sh = lerp(s5, n1, 0.62)
    # a short, too-light jacket to the hip; narrow jeans
    objs.append(tube('girl_jacket', [pel - Vector((0, 0, 0.07)), pel - Vector((0, 0, 0.05)), s3, s5, sh, lerp(s5, n1, 0.92)],
                     [(0.16, 0.115), (0.165, 0.12), (0.13, 0.092), (0.148, 0.10), (0.168, 0.088), (0.07, 0.06)], m, ref=side_v, n=12, subd=1))
    objs.append(tube('girl_hips', [pel - Vector((0, 0, 0.12)), pel + Vector((0, 0, 0.02))], [(0.15, 0.10), (0.14, 0.095)], m, ref=side_v, n=12, subd=1))
    for s in ('l', 'r'):
        hip = V(G['thigh_' + s]) + Vector((0, 0, 0.06))
        knee, ankle, toe = V(G['calf_' + s]), V(G['foot_' + s]), V(G['toe_' + s])
        objs.append(tube('girl_leg_' + s, [hip, knee, ankle], [0.068, 0.05, 0.042], m, ref=side_v, n=10, subd=1))
        objs.append(tube('girl_shoe_' + s, [ankle, toe + Vector((0, 0, 0.01))], [0.04, 0.03], m, ref=side_v, n=8, subd=1))
    # head, smaller crown, one short single braid hanging straight down
    up = (V(G['head_top']) - n1).normalized()
    fwd = ortho(Vector((1, 0, 0)), up)
    C = V(G['head']) + up * 0.035
    objs.append(geo.ellipsoid('girl_head', C, (fwd, up.cross(fwd), up), (0.092, 0.07, 0.112), m, seg=24, rings=16, subd=1, deform=sculpt_face))
    objs.append(tube('girl_neck', [n1 - up * 0.02, C - up * 0.06], [0.042, 0.04], m, ref=side_v, n=8, subd=1))
    nape = C - fwd * 0.07 - up * 0.06
    # one single short braid, swinging a little off her back (Lale's is doubled into a loop)
    swing = -fwd * (0.06 if pose == 'stand' else 0.14)
    objs.append(tube('girl_braid', [nape + up * 0.03, nape, nape - up * 0.11 + swing * 0.6, nape - up * 0.24 + swing, nape - up * 0.27 + swing * 1.05],
                     [0.022, 0.02, 0.017, 0.013, 0.016], m, ref=side_v, n=8, subd=1))
    # arms: the left arm as Lale's when she walks, else hanging; the right hand holds the holdall
    for s in ('l', 'r'):
        ua = V(G['upperarm_' + s])
        if s == 'r':
            el = ua + Vector((-0.02 if pose != 'run' else -0.08, 0, -0.25))
            wr = el + Vector((0.02 if pose != 'run' else -0.06, 0, -0.23))
        elif pose in ('run', 'jump'):
            el, wr = V(G['lowerarm_l']), V(G['hand_l'])
        else:
            el = ua + Vector((-0.01, 0.02, -0.25))
            wr = el + Vector((0.03, 0.0, -0.23))
        objs.append(tube('girl_arm_' + s, [ua + Vector((0, 0, 0.01)), el, wr, wr + (wr - el).normalized() * 0.08],
                         [0.055, 0.045, 0.036, 0.03], m, ref=side_v, n=8, subd=1))
        if s == 'r':
            hand_at = wr + (wr - el).normalized() * 0.08
            # the holdall: a soft canvas bag 0.46 x 0.24 x 0.26 hanging by its handles
            # the holdall: a soft canvas duffel (0.50 long, round), sagging, hanging by its two handles
            bag_c = hand_at + Vector((0, 0, -0.21))
            ax = Vector((1, 0, 0))
            bp = [bag_c - ax * 0.25, bag_c - ax * 0.2 + Vector((0, 0, -0.01)), bag_c + Vector((0, 0, -0.025)), bag_c + ax * 0.2 + Vector((0, 0, -0.01)),
                  bag_c + ax * 0.25]
            objs.append(tube('girl_holdall', bp, [0.06, (0.125, 0.11), (0.13, 0.115), (0.125, 0.11), 0.06], m, ref=Vector((0, 1, 0)), n=12, subd=1))
            for sx in (-1, 1):
                objs.append(tube('girl_handle', [bag_c + Vector((0.08 * sx, 0, 0.1)), hand_at + Vector((0.03 * sx, 0, -0.03)), hand_at + Vector((0.01 * sx, 0, 0.0))],
                                 [0.008] * 3, m, n=6, subd=0))
    for o in objs:
        o.visible_camera = False
        o.visible_diffuse = False
        o.visible_glossy = False
        o.visible_transmission = False
        o.visible_volume_scatter = False
        o.visible_shadow = True
        o['serbest_girl'] = True
    return objs


# ---------------------------------------------------------------------------------------------
# build(pose) for the kit
# ---------------------------------------------------------------------------------------------

GIRL = {'on': True}
POLE_LIT = {'stand': True, 'run': True, 'jump': True, 'strike': True}


def build(pose):
    J = joints.pose_joints(pose)
    mt = M()
    side_v = body_frame(J)
    objs = []
    objs += build_legs(J, mt, side_v, kneel=(pose == 'kneel'))
    objs += build_coat(J, mt, pose, side_v)
    head_objs, H = build_head(J, mt)
    objs += head_objs
    objs += build_neck(J, mt, H)
    objs += build_braid(J, mt, H)
    objs += build_extras(J, mt, side_v)
    info = {}
    pole_axis = None
    if 'pole_butt' in J:
        pole_axis = V(J['pole_tip']) - V(J['pole_butt'])
    gloved = pose not in ('turn',)
    if pose in ('stand', 'run', 'jump'):
        objs += hand('hand_r', J, 'r', 'grip', mt, axis=pole_axis, glove=gloved)
        objs += hand('hand_l', J, 'l', 'rest', mt)
    elif pose == 'strike':
        objs += hand('hand_r', J, 'r', 'grip', mt, axis=pole_axis, glove=True)
        objs += hand('hand_l', J, 'l', 'grip', mt, axis=pole_axis)
    elif pose == 'kneel':
        objs += hand('hand_r', J, 'r', 'pinch', mt, glove=False)
        objs += hand('hand_l', J, 'l', 'cup', mt)
    else:
        objs += hand('hand_r', J, 'r', 'rest', mt)
        objs += hand('hand_l', J, 'l', 'rest', mt)
    if 'pole_butt' in J:
        lit = POLE_LIT.get(pose, False)
        P = frames.pole_prop(J['pole_butt'], J['pole_tip'], lit=lit, flame_w=1.2)
    if GIRL['on'] and pose != 'turn':
        info['exclude_from_silhouette'] = build_girl(pose, mt)
    return info


# ---------------------------------------------------------------------------------------------
# shadow linking: the lights of NOW see Lale; the lights of FIRE see the girl
# ---------------------------------------------------------------------------------------------

FIRE_WORDS = ('flame', 'lamp', 'lantern', 'candle', 'match', 'pool', 'fire')


def is_fire(light_ob):
    n = light_ob.name.lower()
    if light_ob.data.type == 'SUN':
        return False
    return any(w in n for w in FIRE_WORDS)


def apply_shadow_linking():
    sc = bpy.context.scene
    obs = [o for o in sc.objects if o.type in ('MESH', 'CURVE', 'SURFACE', 'META', 'FONT')]
    girl = [o for o in obs if o.get('serbest_girl')]
    if not girl:
        return
    fig = set()
    root = sc.objects.get('figure_root')
    if root:
        for o in root.children_recursive:
            fig.add(o)
    body = [o for o in obs if o in fig and not o.get('serbest_girl')]
    for name in ('sb_now', 'sb_fire'):
        c = bpy.data.collections.get(name)
        if c:
            bpy.data.collections.remove(c)
    now = bpy.data.collections.new('sb_now')
    fire = bpy.data.collections.new('sb_fire')
    for o in obs:
        if o.get('serbest_girl'):
            fire.objects.link(o)
        elif o in body:
            nm = o.name.lower()
            now.objects.link(o)
            if nm.startswith(('lantern', 'match', 'candle')):
                fire.objects.link(o)
        else:
            now.objects.link(o)
            fire.objects.link(o)
    for L in [o for o in sc.objects if o.type == 'LIGHT']:
        L.light_linking.blocker_collection = fire if is_fire(L) else now
    frames.log('serbest: shadow linking, %d fire lights, %d now lights, %d girl parts' % (
        sum(1 for o in sc.objects if o.type == 'LIGHT' and is_fire(o)), sum(1 for o in sc.objects if o.type == 'LIGHT' and not is_fire(o)), len(girl)))


_orig_render = frames.render


def _render(path, res, samples, exposure=0.0, transparent=False):
    apply_shadow_linking()
    return _orig_render(path, res, samples, exposure=exposure, transparent=transparent)


frames.render = _render

KEY = {'id': 'serbest', 'label': 'Serbest — Ateşte gölgesi, giden kız / In firelight her shadow is the girl who left'}


if __name__ == '__main__':
    q = sys.argv[1] if len(sys.argv) > 1 else 'draft'
    only = sys.argv[2].split(',') if len(sys.argv) > 2 else None
    frames.render_all(build, KEY, str(OUT), quality=q, only=only)
