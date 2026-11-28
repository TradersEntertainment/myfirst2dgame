"""Mermer (the idol): Lale carved, not scanned. A figure built by code on the kit's joint table.

    cd pipeline/_explore/lale_surreal
    nice -n 10 /opt/sunturn/venv/bin/python -m mermer.build --out ../../../previews/character/surreal/mermer [--only F1,F7]

Form: a calm ovoid head with a nose ridge and the shadow of a brow; features are faded paint ghosts
(azurite-grey pigment: nearly the stone's value under cool or white light, darker under warm firelight,
and a faint relief that a low flame rakes out). Hair is one carved mass with archaic grooves; the doubled
braid loop is its one free element. The coat is a carved column with a waist and a fluted bell (korai
drapery), lofted on the spine and hung on the 16 coat bones. Hands are simple but real (four fingers and
an opposed thumb, posed per verb). Nothing on her emits light; only the pole's flame and the match do.
"""
import argparse
import math
import sys
from pathlib import Path

import bpy
from mathutils import Matrix, Vector

try:
    from kit import frames, joints
    from . import geom as G
except ImportError:  # pragma: no cover
    sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
    from kit import frames, joints
    from mermer import geom as G

HERE = Path(__file__).resolve().parent
TEX = HERE / 'tex'
V = G.V
UP = Vector((0, 0, 1))

# ------------------------------------------------------------------------------------------------
# palette (ART_DIRECTION 4.4 + LALE 2): reflectances only
# ------------------------------------------------------------------------------------------------
COL = {
    'stone': '#9C8670',      # her skin as warm unpolished stone (Aegean olive, matte)
    'paint': '#346B90',      # faded azurite-grey: the paint ghost
    'hair': '#2A211C',
    'coat': '#3B3631',
    'lining': '#7D766C',
    'pull': '#5C5853',       # the thin grey pullover
    'linen': '#D3CBBB',
    'red': '#922B2F',
    'trousers': '#4E4943',
    'boot': '#4A3729',
    'crepe': '#B39A72',      # crêpe soles: a pale line under her, feet on the ground
    'wick': '#CFC3A6',
    'brass': '#B39858',
}

STYLE = {}   # filled by main for experiments


def _mat(name, hexcol, rough=0.8, spec=0.3, sheen=0.0, metal=0.0, sss=0.0):
    m = frames.mat_flat('mm_' + name, frames.hex_lin(hexcol), rough=rough, spec=spec)
    b = m.node_tree.nodes['Principled BSDF']
    if sheen and 'Sheen Weight' in b.inputs:
        b.inputs['Sheen Weight'].default_value = sheen
        b.inputs['Sheen Roughness'].default_value = 0.5
    if metal:
        b.inputs['Metallic'].default_value = metal
    if sss and 'Subsurface Weight' in b.inputs:
        b.inputs['Subsurface Weight'].default_value = sss
        b.inputs['Subsurface Radius'].default_value = (1.0, 0.55, 0.35)
        b.inputs['Subsurface Scale'].default_value = 0.006
    return m


def _grain(m, scale=140.0, strength=0.12, drift=0.06):
    """A fine mineral grain: the cloth reads carved and matte, not plastic (reflectance only)."""
    nt = m.node_tree
    b = nt.nodes['Principled BSDF']
    tc = nt.nodes.new('ShaderNodeTexCoord')
    n = nt.nodes.new('ShaderNodeTexNoise')
    n.inputs['Scale'].default_value = scale
    n.inputs['Detail'].default_value = 6.0
    nt.links.new(tc.outputs['Object'], n.inputs['Vector'])
    bump = nt.nodes.new('ShaderNodeBump')
    bump.inputs['Strength'].default_value = strength
    bump.inputs['Distance'].default_value = 0.002
    nt.links.new(n.outputs['Fac'], bump.inputs['Height'])
    nt.links.new(bump.outputs['Normal'], b.inputs['Normal'])
    n2 = nt.nodes.new('ShaderNodeTexNoise')
    n2.inputs['Scale'].default_value = 9.0
    nt.links.new(tc.outputs['Object'], n2.inputs['Vector'])
    col = b.inputs['Base Color'].default_value[:]
    mr = nt.nodes.new('ShaderNodeMapRange')
    mr.inputs['To Min'].default_value = 1.0 - drift
    mr.inputs['To Max'].default_value = 1.0 + drift
    nt.links.new(n2.outputs['Fac'], mr.inputs['Value'])
    mul = nt.nodes.new('ShaderNodeVectorMath')
    mul.operation = 'SCALE'
    mul.inputs[0].default_value = col[:3]
    nt.links.new(mr.outputs['Result'], mul.inputs['Scale'])
    nt.links.new(mul.outputs['Vector'], b.inputs['Base Color'])
    return m


def _stripes_mat():
    """Turned-back cuff: narrow grey-and-cream stripes (procedural, object space)."""
    m = bpy.data.materials.new('mm_cuff')
    nt = m.node_tree
    b = nt.nodes['Principled BSDF']
    b.inputs['Roughness'].default_value = 0.8
    tc = nt.nodes.new('ShaderNodeTexCoord')
    w = nt.nodes.new('ShaderNodeTexWave')
    w.wave_type = 'BANDS'
    w.bands_direction = 'Z'
    w.inputs['Scale'].default_value = 60.0
    w.inputs['Distortion'].default_value = 0.0
    r = nt.nodes.new('ShaderNodeValToRGB')
    r.color_ramp.interpolation = 'CONSTANT'
    r.color_ramp.elements[0].color = (*frames.hex_lin('#D8D0BE'), 1)
    r.color_ramp.elements[1].position = 0.5
    r.color_ramp.elements[1].color = (*frames.hex_lin('#77726B'), 1)
    nt.links.new(tc.outputs['Object'], w.inputs['Vector'])
    nt.links.new(w.outputs['Fac'], r.inputs['Fac'])
    nt.links.new(r.outputs['Color'], b.inputs['Base Color'])
    return m


def paint_texture():
    """The paint ghosts, drawn once as a mask: x = side v in [-0.06, 0.06] m, y = up w in [-0.07, 0.05] m."""
    TEX.mkdir(parents=True, exist_ok=True)
    p = TEX / 'paint_ghost.png'
    if p.exists() and not STYLE.get('repaint'):
        return str(p)
    from PIL import Image, ImageDraw, ImageFilter
    S = 4096
    im = Image.new('L', (S, S), 0)
    d = ImageDraw.Draw(im)

    def px(v, w):
        return ((v + 0.06) / 0.12 * S, (0.05 - w) / 0.12 * S)

    def stroke(points, width_m, val):
        pts = [px(v, w) for v, w in points]
        wpx = width_m / 0.12 * S
        d.line(pts, fill=val, width=max(1, int(wpx)), joint='curve')
        for q in (pts[0], pts[-1]):
            r = wpx / 2
            d.ellipse((q[0] - r, q[1] - r, q[0] + r, q[1] + r), fill=val)

    for sgn in (-1, 1):
        # the eye: a long almond, slightly lifted at the outer end, a darker lower lid line
        e = [(sgn * (0.0145 + 0.026 * k / 10), 0.0015 + 0.0028 * math.sin(math.pi * k / 10) + 0.0012 * k / 10) for k in range(11)]
        stroke(e, 0.0021, 230)
        e2 = [(sgn * (0.016 + 0.022 * k / 10), 0.0008 - 0.0010 * math.sin(math.pi * k / 10)) for k in range(11)]
        stroke(e2, 0.0012, 150)
        # the brow: a long straight-ish bar, heavy (her heavy straight brows); the LEFT (+v) cut by the scar
        if sgn > 0:
            segs = [(0.010, 0.027), (0.0325, 0.050)]
        else:
            segs = [(0.010, 0.050)]
        for a, b in segs:
            br = [(sgn * (a + (b - a) * k / 10), 0.0175 + 0.0018 * math.sin(math.pi * ((a + (b - a) * k / 10) - 0.01) / 0.04)) for k in range(11)]
            stroke(br, 0.0034, 235)
    # the two faint vertical lines between the brows (ten years of nights)
    for v in (-0.0035, 0.0035):
        stroke([(v, 0.0085), (v * 1.1, 0.0175)], 0.0009, 110)
    # the mouth: a short, wide, quiet line (thin upper lip), and the fuller lower lip a ghost below
    stroke([(-0.020 + 0.040 * k / 10, -0.050 + 0.0010 * math.sin(math.pi * k / 10)) for k in range(11)], 0.0013, 170)
    stroke([(-0.011 + 0.022 * k / 10, -0.0545 - 0.0006 * math.sin(math.pi * k / 10)) for k in range(11)], 0.0024, 60)
    im = im.filter(ImageFilter.GaussianBlur(S / 0.12 * 0.0007))
    im = im.resize((1024, 1024), Image.LANCZOS)
    im.save(p)
    return str(p)


def _stone_mat():
    """Her skin: matte warm stone with a little subsurface (marble takes firelight), and the paint ghosts."""
    m = _mat('stone', COL['stone'], rough=0.74, spec=0.3, sss=0.12)
    nt = m.node_tree
    b = nt.nodes['Principled BSDF']
    uv = nt.nodes.new('ShaderNodeUVMap')
    img = nt.nodes.new('ShaderNodeTexImage')
    img.image = bpy.data.images.load(paint_texture(), check_existing=True)
    img.image.colorspace_settings.name = 'Non-Color'
    img.extension = 'CLIP'
    nt.links.new(uv.outputs['UV'], img.inputs['Vector'])
    fade = nt.nodes.new('ShaderNodeMath')
    fade.operation = 'MULTIPLY'
    fade.inputs[1].default_value = STYLE.get('paint_amount', 0.50)
    nt.links.new(img.outputs['Color'], fade.inputs[0])
    mix = nt.nodes.new('ShaderNodeMix')
    mix.data_type = 'RGBA'
    tc = nt.nodes.new('ShaderNodeTexCoord')
    nz = nt.nodes.new('ShaderNodeTexNoise')
    nz.inputs['Scale'].default_value = 22.0
    nz.inputs['Detail'].default_value = 4.0
    nt.links.new(tc.outputs['Object'], nz.inputs['Vector'])
    mr = nt.nodes.new('ShaderNodeMapRange')
    mr.inputs['To Min'].default_value = 0.92
    mr.inputs['To Max'].default_value = 1.07
    nt.links.new(nz.outputs['Fac'], mr.inputs['Value'])
    sc = nt.nodes.new('ShaderNodeVectorMath')
    sc.operation = 'SCALE'
    sc.inputs[0].default_value = frames.hex_lin(COL['stone'])
    nt.links.new(mr.outputs['Result'], sc.inputs['Scale'])
    nt.links.new(sc.outputs['Vector'], mix.inputs['A'])
    mix.inputs['B'].default_value = (*frames.hex_lin(COL['paint']), 1)
    nt.links.new(fade.outputs[0], mix.inputs['Factor'])
    nt.links.new(mix.outputs['Result'], b.inputs['Base Color'])
    bump = nt.nodes.new('ShaderNodeBump')
    bump.inputs['Strength'].default_value = 0.35
    bump.inputs['Distance'].default_value = 0.0006
    nt.links.new(img.outputs['Color'], bump.inputs['Height'])
    nt.links.new(bump.outputs['Normal'], b.inputs['Normal'])
    return m


def materials():
    M = {
        'stone': _stone_mat(),
        'hands': _grain(_mat('hands', COL['stone'], rough=0.74, spec=0.3, sss=0.12), scale=22.0, strength=0.03, drift=0.07),
        'hair': _mat('hair', COL['hair'], rough=0.62, spec=0.3),
        'coat': _grain(_mat('coat', COL['coat'], rough=0.82, spec=0.25, sheen=0.35)),
        'lining': _mat('lining', COL['lining'], rough=0.6, spec=0.4),
        'pull': _grain(_mat('pull', COL['pull'], rough=0.9, spec=0.2, sheen=0.3), scale=300.0),
        'linen': _mat('linen', COL['linen'], rough=0.8),
        'red': _mat('red', COL['red'], rough=0.85, spec=0.2, sheen=0.2),
        'trousers': _grain(_mat('trousers', COL['trousers'], rough=0.85, spec=0.2, sheen=0.25)),
        'boot': _mat('boot', COL['boot'], rough=0.62, spec=0.35),
        'crepe': _mat('crepe', COL['crepe'], rough=0.9),
        'wick': _mat('wick', COL['wick'], rough=0.9),
        'brass': _mat('brass', COL['brass'], rough=0.32, spec=0.6, metal=0.85),
        'cuff': _stripes_mat(),
    }
    return M


# ------------------------------------------------------------------------------------------------
# frames on the body
# ------------------------------------------------------------------------------------------------

def head_frame(J):
    h, t = V(J['head']), V(J['head_top'])
    up = (t - h).normalized()
    x = Vector((1, 0, 0))
    fwd = (x - up * x.dot(up)).normalized()
    side = up.cross(fwd).normalized()
    return h, fwd, side, up


def place(ob, origin, fwd, side, up):
    m = Matrix.Identity(4)
    for i in range(3):
        m[i][0], m[i][1], m[i][2], m[i][3] = fwd[i], side[i], up[i], origin[i]
    ob.matrix_world = m


# ------------------------------------------------------------------------------------------------
# head: the idol's ovoid, nose ridge, brow shadow; paint ghosts by UV
# ------------------------------------------------------------------------------------------------
HA, HB, HC = 0.092, 0.069, 0.108      # half depth (fwd), half width, half height


def _head_point(un, vn, wn):
    """unit-sphere direction -> local head point (metres)."""
    u, v, w = un * HA, vn * HB, wn * HC
    # jaw and chin: narrower below, the back of the skull receding into the neck
    if wn < 0:
        k = (-wn) ** 2.2
        v *= 1.0 - 0.34 * k
        if un < 0:
            u *= 1.0 - 0.55 * (-wn)
        else:
            u *= 1.0 - 0.06 * k
    # crown a little longer behind (the idol's head tilts back; ours is level)
    if wn > 0 and un < 0:
        u *= 1.0 + 0.10 * wn
    # the face as a gently convex shield: flatten the front
    if un > 0:
        u -= 0.024 * un ** 3                                  # the face is a plane, gently convex
        fz = max(0.0, un - 0.55) / 0.45                       # only on the face
        aw, av = w, abs(v)
        # nose: a long ridge from the root between the brows to the tip
        if -0.040 < aw < 0.016:
            tnose = (0.016 - aw) / 0.056                     # 0 at root, 1 at tip
            amp = 0.0035 + 0.017 * tnose ** 1.3
            if aw < -0.031:
                amp *= max(0.0, 1.0 - (-0.031 - aw) / 0.009)
            sig = 0.0055 + 0.0055 * tnose
            u += fz * amp * math.exp(-(av / sig) ** 2)
        # brow: a soft horizontal ledge; the eye socket a shallow shadow under it
        u += fz * 0.0045 * math.exp(-((aw - 0.017) / 0.007) ** 2) * math.exp(-(max(0.0, av - 0.040) / 0.010) ** 2)
        u -= fz * 0.0042 * math.exp(-((aw - 0.002) / 0.009) ** 2 - ((av - 0.027) / 0.013) ** 2)
        # cheekbones high and flat
        u += fz * 0.002 * math.exp(-((aw + 0.016) / 0.012) ** 2 - ((av - 0.042) / 0.012) ** 2)
        # mouth: the faintest groove; chin a small forward plane
        u -= fz * 0.0012 * math.exp(-((aw + 0.050) / 0.0025) ** 2 - (av / 0.018) ** 2)
        u += fz * 0.007 * math.exp(-((aw + 0.082) / 0.016) ** 2 - (av / 0.024) ** 2)     # a broad chin plane
    return Vector((u, v, w))


def head(J, M):
    h, fwd, side, up = head_frame(J)
    C = h + up * 0.090 + fwd * 0.010
    NU, NV = 96, 64
    verts, uvs = [], []
    for i in range(NV + 1):
        th = math.pi * i / NV                 # 0 top .. pi bottom
        for j in range(NU):
            ph = 2 * math.pi * j / NU
            un, vn, wn = math.sin(th) * math.cos(ph), math.sin(th) * math.sin(ph), math.cos(th)
            verts.append(_head_point(un, vn, wn))
    faces = []
    for i in range(NV):
        for j in range(NU):
            a = i * NU + j
            b = i * NU + (j + 1) % NU
            faces.append((a, d := (i + 1) * NU + j, (i + 1) * NU + (j + 1) % NU, b))
    ob = G.mesh_obj('mm_head', verts, faces, [M['stone']], subsurf=1, recalc=True)
    uvl = ob.data.uv_layers.new(name='UVMap')
    for poly in ob.data.polygons:
        for li in poly.loop_indices:
            p = verts[ob.data.loops[li].vertex_index]
            if p.x > 0.02:
                uvl.data[li].uv = ((p.y + 0.06) / 0.12, (p.z + 0.07) / 0.12)
            else:
                uvl.data[li].uv = (-1.0, -1.0)
    place(ob, C, fwd, side, up)
    return ob, (C, fwd, side, up)


def hair(J, M, hf):
    """One carved mass over the skull: archaic grooves running back to the nape knot."""
    C, fwd, side, up = hf
    NU, NV = 96, 56
    verts, keep = [], []
    for i in range(NV + 1):
        th = math.pi * i / NV
        for j in range(NU):
            ph = 2 * math.pi * j / NU
            un, vn, wn = math.sin(th) * math.cos(ph), math.sin(th) * math.sin(ph), math.cos(th)
            p = _head_point(un, vn, wn)
            # hairline: forehead high and clean, temples, behind the jaw, the nape
            az = math.atan2(abs(vn), un)              # 0 front .. pi back
            hl = -0.04 + 0.44 * math.cos(az) - 0.30 * max(0.0, -math.cos(az))
            if az < 0.9:
                hl += 0.06 * math.cos(az * 3.5)        # the widow's... no: a soft M at the temples
            n = p.normalized()
            off = 0.0085 + 0.003 * abs(vn) * (1 - abs(wn)) + 0.010 * max(0.0, -un) * max(0.0, wn + 0.3)
            groove = 0.0011 * math.cos(vn * 16.0) * smooth01(wn + 0.4)
            part = 0.0045 * math.exp(-(vn / 0.018) ** 2) * smooth01((un - 0.1) / 0.4) * smooth01((wn - 0.2) / 0.3)
            tin = smooth01((wn - (hl - 0.05)) / 0.07)          # dives under the skin below the hairline
            q = p + n * G.lerp(-0.006, off + groove - part, tin)
            verts.append(q)
            keep.append(True)
    faces = []
    for i in range(NV):
        for j in range(NU):
            a = i * NU + j
            b = i * NU + (j + 1) % NU
            c = (i + 1) * NU + (j + 1) % NU
            d = (i + 1) * NU + j
            if keep[a] and keep[b] and keep[c] and keep[d]:
                faces.append((a, d, c, b))
    ob = G.mesh_obj('mm_hair', verts, faces, [M['hair']], subsurf=1, recalc=False)
    sol = ob.modifiers.new('solid', 'SOLIDIFY')
    sol.thickness = 0.006
    sol.offset = -1.0
    ob.modifiers.move(1, 0)
    place(ob, C, fwd, side, up)
    return ob


def smooth01(t):
    return G.smooth(t)


BRAID_REST = math.degrees(math.atan2(0.082, 0.135))      # the table's stand chain hangs 31 deg back


def braid(J, M, hf):
    """The doubled braid loop at the nape: a three-strand plait folded up and tied with flat lamp wick,
    hanging as one heavy pendulum. Its swing is read from the braid chain (braid_01..04) relative to the
    stand, so the pose table's motion (run 28, jump 65) drives it; at rest it hangs 12 deg back over the
    collar with daylight between. The one free element of the carved hair."""
    C, fwd, side, up = hf
    b1, b4 = V(J['braid_01']), V(J['braid_04'])
    dv = b4 - b1
    ang = math.degrees(math.atan2(-dv.x, -dv.z)) - BRAID_REST
    T = C - fwd * 0.070 - up * 0.040
    if STYLE.get('_pose') == 'kneel':
        # the head is bowed: the loop falls from the nape and lies along the back of the neck
        dn = V(J['neck_01']) - T
        a = math.atan2(-dn.x, -dn.z) + math.radians(22)
    else:
        a = math.radians(12.0 + ang)
    d = Vector((-math.sin(a), 0, -math.cos(a)))
    e = Vector((-math.cos(a), 0, math.sin(a)))            # away from the neck
    L = 0.175
    N = 36
    outer = [T + d * (L * k / N) + e * (0.010 + 0.016 * math.sin(math.pi * k / N) ** 0.7) for k in range(N + 1)]
    inner = [T + d * (L * k / N) - e * (0.012 + 0.004 * math.sin(math.pi * k / N)) for k in range(N + 1)]
    F = T + d * L
    fold = []
    for k in range(1, 8):
        t = math.pi * k / 8
        mid = (outer[-1] + inner[-1]) / 2
        r = (outer[-1] - inner[-1]).length / 2
        fold.append(mid + e * (r * math.cos(t)) + d * (r * 0.9 * math.sin(t)))
    path = outer + fold + list(reversed(inner))
    objs = []
    P = len(path)
    lengths = [0.0]
    for p0, p1 in zip(path, path[1:]):
        lengths.append(lengths[-1] + (p1 - p0).length)
    tot = lengths[-1]
    cyc = tot / 0.024
    for sidx in range(3):
        pts = []
        for k, p in enumerate(path):
            s = lengths[k] / tot
            t = (path[min(P - 1, k + 1)] - path[max(0, k - 1)]).normalized()
            nn = side - t * side.dot(t)
            nn.normalize()
            bb = t.cross(nn)
            ph = 2 * math.pi * (s * cyc) + 2 * math.pi * sidx / 3
            taper = 1.0 - 0.22 * (1.0 - min(1.0, min(s, 1 - s) / 0.08))
            pts.append(p + (nn * math.sin(ph) * 0.0105 + bb * math.sin(2 * ph) * 0.0045) * taper)
        o = G.tube('mm_braid_%d' % sidx, pts, [0.0088] * len(pts), side, [M['hair']], M=8, per=1, subsurf=1)
        objs.append(o)
    # the wick tie round both legs at the root
    t = d
    rings = []
    tc = T + d * 0.012
    for off in (-0.008, 0.008):
        r = []
        for j in range(20):
            th = 2 * math.pi * j / 20
            r.append(tc + t * off + side * (math.cos(th) * 0.024) + e * (math.sin(th) * 0.030 - 0.001))
        rings.append(r)
    tie = G.loft('mm_wick_tie', rings, [M['wick']], closed=True, subsurf=1)
    tie.modifiers.new('solid', 'SOLIDIFY').thickness = 0.004
    objs.append(tie)
    return objs


def neck_and_band(J, M):
    n1, n2, h = V(J['neck_01']), V(J['neck_02']), V(J['head'])
    hf = head_frame(J)
    top = h + hf[3] * 0.03
    neck = G.tube('mm_neck', [n1 - (n2 - n1) * 0.8, n1, n2, top], [0.048, 0.042, 0.039, 0.040], Vector((1, 0, 0)),
                  [M['hands']], M=16, per=3)
    # the red band at the throat: narrow, close, still (no bone); a slightly lower front edge
    axis = (n2 - n1).normalized()
    fwd = Vector((1, 0, 0)) - axis * axis[0]
    fwd.normalize()
    side = axis.cross(fwd)
    c = n1 * 0.45 + n2 * 0.55
    rings = []
    for k, (off, r) in enumerate(((-0.020, 0.0560), (-0.014, 0.0572), (0.014, 0.0560), (0.020, 0.0542))):
        ring = []
        for j in range(24):
            th = 2 * math.pi * j / 24
            dip = -0.010 * max(0.0, math.cos(th)) ** 2      # the band sits lower at the front
            ring.append(c + axis * (off + dip) + fwd * math.cos(th) * r + side * math.sin(th) * r * 0.97)
        rings.append(ring)
    band = G.loft('mm_redband', rings, [M['red']], closed=True, subsurf=1, cap0=False, cap1=False)
    band.modifiers.new('solid', 'SOLIDIFY').thickness = 0.006
    # the wrapped end tucked at her right side: a small flat tab
    return [neck, band]


# ------------------------------------------------------------------------------------------------
# torso and coat
# ------------------------------------------------------------------------------------------------
# (s along the spine from pelvis to neck_01; half width; front depth; back depth; exponent)
TORSO = [
    (0.00, 0.194, 0.122, 0.152, 2.4),
    (0.14, 0.168, 0.112, 0.128, 2.4),
    (0.31, 0.128, 0.096, 0.098, 2.5),   # the waist: 0.62-0.64 of her height
    (0.52, 0.158, 0.116, 0.104, 2.6),
    (0.70, 0.176, 0.104, 0.100, 2.8),
    (0.80, 0.184, 0.090, 0.092, 3.0),   # the shoulder line (<= 1.15 x the hips)
    (0.89, 0.138, 0.075, 0.075, 2.6),
    (0.95, 0.090, 0.066, 0.064, 2.2),
    (1.00, 0.068, 0.060, 0.058, 2.0),   # the collar round the neck
]


def _interp_torso(s):
    for a, b in zip(TORSO, TORSO[1:]):
        if a[0] <= s <= b[0]:
            f = (s - a[0]) / (b[0] - a[0])
            f = G.smooth(f) * 0.6 + f * 0.4
            return tuple(G.lerp(a[i], b[i], f) for i in range(1, 5))
    return TORSO[-1][1:]


def _sp(th, W, Df, Db, e):
    """superellipse ring point (front = +x local)."""
    c, s = math.cos(th), math.sin(th)
    D = Df if c > 0 else Db
    return (D * math.copysign(abs(c) ** (2 / e), c), W * math.copysign(abs(s) ** (2 / e), s))


NR = 48  # ring points around the body


def spine_path(J):
    pts = [V(J[k]) for k in ('pelvis', 'spine_01', 'spine_02', 'spine_03', 'spine_04', 'spine_05', 'neck_01')]
    P = G.catmull(pts, 6)
    # arc length
    L = [0.0]
    for a, b in zip(P, P[1:]):
        L.append(L[-1] + (b - a).length)
    return P, L


def spine_at(P, L, s):
    x = s * L[-1]
    for i in range(len(L) - 1):
        if L[i] <= x <= L[i + 1]:
            f = (x - L[i]) / max(1e-9, L[i + 1] - L[i])
            p = G.lerp(P[i], P[i + 1], f)
            t = (P[i + 1] - P[i]).normalized()
            return p, t
    return P[-1], (P[-1] - P[-2]).normalized()


def torso_ring(J, P, L, s, pose, shrink=0.0, angles=None):
    p, t = spine_at(P, L, s)
    # bottom rings stay horizontal (the skirt hangs from a level hip line)
    tw = G.lerp(UP, t, G.smooth(s / 0.25)).normalized()
    x = Vector((1, 0, 0))
    fwd = (x - tw * x.dot(tw)).normalized()
    side = tw.cross(fwd).normalized()
    W, Df, Db, e = _interp_torso(s)
    k = 1.0 - shrink
    ring = []
    for th in (angles if angles is not None else [2 * math.pi * j / NR for j in range(NR)]):
        a, b = _sp(th, W * k, Df * k, Db * k, e)
        ring.append(p + fwd * (a + 0.004) + side * b)
    return ring, (p, fwd, side, tw)


def torso(J, M, pose):
    P, L = spine_path(J)
    ss = [i / 22 for i in range(23)]
    rings = [torso_ring(J, P, L, s, pose, shrink=0.035 * (1.0 - G.smooth((s - 0.27) / 0.05)))[0] for s in ss]
    ob = G.loft('mm_coat_body', rings, [M['coat'], M['pull'], M['linen']], closed=True, subsurf=2)
    # the open coat: a band of pullover down the front, a V at the neck, the linen collar points
    me = ob.data
    NRr = NR
    for k, poly in enumerate(me.polygons):
        i, j = divmod(k, NRr)
        if i >= len(ss) - 1:
            continue
        s = ss[i]
        th = 2 * math.pi * (j + 0.5) / NRr
        thn = math.atan2(math.sin(th), math.cos(th))
        half = 0.05 + 0.36 * G.smooth((s - 0.60) / 0.34)      # the open coat: a narrow V to the neck
        if s < 0.33:
            half = 0.0
        if abs(thn) < half * 0.0:
            poly.material_index = 1
    return ob, (P, L)


def collar(J, M, body):
    """The coat's turned-down collar: it lies on the shoulders and stands up the back of the neck,
    open at the front, where the linen shirt collar points lie on it under the red band."""
    P, L = body
    n1, n2 = V(J['neck_01']), V(J['neck_02'])
    axis = (n2 - n1).normalized()
    fwd = Vector((1, 0, 0)) - axis * axis[0]
    fwd.normalize()
    side = axis.cross(fwd)
    angs = [0.55 + (2 * math.pi - 1.10) * k / 36 for k in range(37)]
    lo = torso_ring(J, P, L, 0.90, None, shrink=-0.08, angles=angs)[0]
    mid, top = [], []
    for th in angs:
        back = 0.5 - 0.5 * math.cos(th)                  # 0 front .. 1 back
        rad = fwd * math.cos(th) + side * math.sin(th)
        mid.append(n1 + axis * (-0.020 + 0.030 * back) + rad * (0.064 + 0.006 * (1 - back)))
        top.append(n1 + axis * (0.000 + 0.042 * back) + rad * (0.052 + 0.004 * (1 - back)))
    ob = G.loft('mm_collar', [lo, mid, top], [M['coat']], closed=False, subsurf=2, recalc=True)
    ob.modifiers.new('solid', 'SOLIDIFY').thickness = 0.008
    objs = [ob]
    # linen collar points, soft, on the coat collar at the front
    for sg in (1, -1):
        c = n1 + axis * (-0.006) + fwd * 0.050
        A = c + side * (sg * 0.010)
        B = c + side * (sg * 0.044) + fwd * -0.012 + axis * 0.004
        T = c + side * (sg * 0.026) + axis * (-0.050) + fwd * 0.012
        Mid = (A + B + T) / 3 + fwd * 0.004
        f = G.mesh_obj('mm_linen_%d' % (sg > 0), [A, B, T, Mid], [(0, 3, 1), (1, 3, 2), (2, 3, 0)], [M['linen']], subsurf=1, recalc=True)
        f.modifiers.new('solid', 'SOLIDIFY').thickness = 0.003
        objs.append(f)
    return objs


def half_belt(J, M, body):
    """A man's overcoat half-belt across the back waist: it pulls the coat in, so the waist breaks."""
    P, L = body
    angs = [math.pi * 0.62 + (math.pi * 0.76) * k / 16 for k in range(17)]
    lo = torso_ring(J, P, L, 0.295, None, shrink=-0.035, angles=angs)[0]
    hi = torso_ring(J, P, L, 0.335, None, shrink=-0.035, angles=angs)[0]
    ob = G.loft('mm_halfbelt', [lo, hi], [M['coat']], closed=False, subsurf=1, recalc=True)
    ob.modifiers.new('solid', 'SOLIDIFY').thickness = 0.007
    return [ob]


def coat_chain(J, c, pose):
    pts = [V(J['coat_%s_0%d' % (c, i)]) for i in range(1, 5)]
    if pose == 'kneel' and c == 'fl':
        # the front drapes over the planted thigh and falls from the knee
        k = V(J['calf_l'])
        th = V(J['thigh_l'])
        pts = [pts[0], th * 0.45 + k * 0.55 + Vector((0, 0.01, 0.10)), k + Vector((0.02, 0.01, 0.075)), k + Vector((0.085, 0.015, -0.06))]
    if pose == 'kneel' and c == 'fr':
        k = V(J['calf_r'])
        pts = [pts[0], pts[1] + Vector((0.03, -0.01, 0.0)), pts[2] + Vector((0.06, -0.02, 0.0)), pts[3] + Vector((0.08, -0.03, 0.0))]
    # the hem 0.42 m above the ground at rest: extend the chain past _04
    ext = (pts[3] - pts[2]).normalized() * 0.078
    pts.append(pts[3] + ext)
    return pts


CHAIN_ANG = {'fl': math.radians(35), 'bl': math.radians(145), 'br': math.radians(-145), 'fr': math.radians(-35)}

POSE_COAT = {   # front gap half-angle at the hem, vent half-angle at the hem, bell, flute depth
    'stand': (0.24, 0.035, 0.012, 0.010),
    'turn': (0.24, 0.035, 0.012, 0.010),
    'run': (0.36, 0.20, 0.03, 0.014),
    'jump': (0.48, 0.30, 0.07, 0.020),
    'strike': (0.42, 0.16, 0.035, 0.014),
    'kneel': (0.07, 0.10, 0.02, 0.010),
}


def _disp(J, pose, chains, th, k):
    """chain displacement at angle th (interpolated between neighbouring chains), level k."""
    order = [('fr', CHAIN_ANG['fr']), ('fl', CHAIN_ANG['fl']), ('bl', CHAIN_ANG['bl']), ('br', CHAIN_ANG['br'] + 2 * math.pi)]
    t = th if th >= CHAIN_ANG['fr'] else th + 2 * math.pi
    for (ca, a), (cb, b) in zip(order, order[1:]):
        if a <= t <= b:
            f = G.smooth((t - a) / (b - a))
            da = chains[ca][k] - chains[ca][0]
            db = chains[cb][k] - chains[cb][0]
            return G.lerp(da, db, f)
    # between br (-145) and fr (-35) going the short way is handled above; fallback
    return chains['fr'][k] - chains['fr'][0]


def skirt(J, M, pose, body):
    """The coat below the waist: two panels (front opening, back vent) from the waist seam (0.63 of her
    height) over the hips to the hem, hung on the coat chains (fl, fr, bl, br) below the hip."""
    P, L = body
    ring0, (p0, fwd0, side0, _) = torso_ring(J, P, L, 0.0, pose)
    chains = {c: coat_chain(J, c, pose) for c in ('fl', 'fr', 'bl', 'br')}
    gapf, gapv, bell, flute = POSE_COAT[pose]
    W0, Df0, Db0, e0 = _interp_torso(0.0)
    legs = []
    for sd in ('l', 'r'):
        legs.append((V(J['thigh_' + sd]), V(J['calf_' + sd]), 0.088))
        legs.append((V(J['calf_' + sd]), V(J['foot_' + sd]), 0.066))
    panels = []
    upper_s = (0.34, 0.30, 0.21, 0.11)
    for side in (1, -1):        # +1 her left panel (th 0..pi), -1 her right
        NA = 30
        levels = 5
        rows = []
        gf0, gv0 = 0.05, 0.004
        angs = [side * (gf0 + (math.pi - gv0 - gf0) * a / NA) for a in range(NA + 1)]
        for us in upper_s:
            rows.append(torso_ring(J, P, L, us, pose, angles=angs, shrink=0.05 if us > 0.32 else 0.0)[0])
        for k in range(levels):
            kk = k / (levels - 1)
            gf = gf0 + (gapf - gf0) * kk ** 1.2
            gv = gv0 + (gapv - gv0) * kk ** 1.1
            row = []
            for a in range(NA + 1):
                f = a / NA
                th = side * (gf + (math.pi - gv - gf) * f)
                aa, bb = _sp(th, W0, Df0, Db0, e0)
                R = p0 + fwd0 * (aa + 0.004) + side0 * bb
                D = _disp(J, pose, chains, th, k)
                # flare and flutes (archaic drapery): deeper toward the hem
                radial = (fwd0 * math.cos(th) + side0 * math.sin(th))
                fl = flute * kk * math.cos(9 * th) + (bell + 0.022) * kk ** 1.5
                row.append(R + D + radial * fl)
            rows.append(row)
        # refine rows vertically (Catmull-Rom through the 5 levels)
        cols = list(zip(*rows))
        cols = [G.catmull(list(c), 4) for c in cols]
        rows = [list(r) for r in zip(*cols)]
        # collisions with the legs, ground pooling
        nrow = len(rows)
        for ri in range(12, nrow):
            for ci in range(len(rows[ri])):
                q = rows[ri][ci]
                for _ in range(2):
                    for a, b, r in legs:
                        dd, near = G.seg_dist(q, a, b)
                        if dd < r + 0.012:
                            dirv = (q - near)
                            if dirv.length < 1e-6:
                                dirv = (fwd0 * math.cos(0) + side0 * 0.0)
                            q = near + dirv.normalized() * (r + 0.012)
                if q.z < 0.012:
                    over = 0.012 - q.z
                    hz = Vector((q.x - p0.x, q.y - p0.y, 0))
                    if hz.length > 1e-6:
                        q = q + hz.normalized() * over * 0.6
                    q.z = 0.012 + 0.004 * (ri / nrow)
                rows[ri][ci] = q
        ob = G.loft('mm_skirt_%s' % ('l' if side > 0 else 'r'), rows, [M['coat'], M['lining']], closed=False, subsurf=2, recalc=False)
        # consistent normals: outward
        me = ob.data
        c0 = me.polygons[len(me.polygons) // 2]
        cen = ob.matrix_world @ c0.center
        if c0.normal.dot(Vector((cen.x - p0.x, cen.y - p0.y, 0))) < 0:
            me.flip_normals()
        sol = ob.modifiers.new('solid', 'SOLIDIFY')
        sol.thickness = 0.012
        sol.offset = -1.0
        sol.material_offset = 1
        sol.material_offset_rim = 0
        sol.use_rim = True
        ob.modifiers.move(1, 0)
        panels.append(ob)
    return panels


# ------------------------------------------------------------------------------------------------
# arms and hands
# ------------------------------------------------------------------------------------------------

def sleeve(J, M, sd):
    s, e, w = V(J['upperarm_' + sd]), V(J['lowerarm_' + sd]), V(J['hand_' + sd])
    sgn = 1 if sd == 'l' else -1
    top = s + Vector((0, -sgn * 0.012, 0.004))
    end = w + (e - w).normalized() * 0.02
    ref = Vector((1, 0, 0))
    objs = [G.tube('mm_sleeve_' + sd, [top, s * 0.5 + e * 0.5, e, end], [(0.050, 0.046), (0.052, 0.046), (0.048, 0.043), (0.046, 0.042)], ref, [M['coat']], M=16, per=4,
                   cap0=True, cap1=False)]
    # the turned-back cuff: a short band of the striped lining, a little proud of the sleeve
    d = (end - e).normalized()
    a = end - d * 0.055
    objs.append(G.tube('mm_cuff_' + sd, [a, end], [0.053, 0.051], ref, [M['cuff']], M=16, per=1, cap0=False, cap1=False))
    objs[-1].modifiers.new('solid', 'SOLIDIFY').thickness = 0.006
    return objs


HANDS = {   # (curl of index..little as (b1,b2,b3) degrees, thumb mode)
    'grip': ((62, 85, 55), 'wrap'),
    'relax': ((12, 18, 10), 'side'),
    'loose': ((40, 55, 30), 'side'),
    'open': ((8, 10, 6), 'out'),
    'pinch': ((30, 40, 22), 'pinch'),
    'cup': ((26, 28, 16), 'cup'),
}


def hand(name, wrist, grip, M, kind, right, pole_dir=None, palm_hint=None):
    """A carved hand: palm, four long fingers (three phalanges), an opposed thumb. x = toward the
    fingers, n = palm normal, y = across the palm toward the index (thumb side)."""
    W, Gp = V(wrist), V(grip)
    x = (Gp - W).normalized()
    if pole_dir is not None:
        p = V(pole_dir).normalized()
        p = (p - x * p.dot(x)).normalized()
        y = p
        n = p.cross(x) if right else x.cross(p)
    else:
        n = V(palm_hint)
        n = (n - x * n.dot(x)).normalized()
        y = x.cross(n) if right else n.cross(x)
    y = y.normalized()
    objs = []
    mat = [M['hands']]
    # palm: wrist -> knuckles, flattened, slightly cupped
    base = W - (x * 0.004)
    if pole_dir is not None:
        base = base - n * 0.010
    rings = []
    for k, (f, wdt, th) in enumerate(((0.0, 0.027, 0.018), (0.035, 0.037, 0.017), (0.072, 0.043, 0.0145), (0.088, 0.041, 0.012))):
        c = base + x * f
        r = []
        for j in range(16):
            a = 2 * math.pi * j / 16
            r.append(c + y * math.cos(a) * wdt + n * math.sin(a) * th)
        rings.append(r)
    objs.append(G.loft(name + '_palm', rings, mat, closed=True, cap0=True, cap1=True, subsurf=2))
    curls, tmode = HANDS[kind]
    knuckle = base + x * 0.086
    lens = ((0.044, 0.027, 0.022), (0.048, 0.030, 0.023), (0.045, 0.028, 0.022), (0.036, 0.021, 0.019))
    offs = (0.028, 0.009, -0.010, -0.027)
    rads = (0.0100, 0.0103, 0.0098, 0.0088)
    for fi in range(4):
        spread = (fi - 1.5) * (0.030 if kind == 'open' else 0.0)
        p = knuckle + y * offs[fi] - x * (0.004 * abs(fi - 1.2))
        d = (x + y * spread).normalized()
        pts = [p - d * 0.008]
        cur = p
        extra = 1.0 + (0.12 if (kind == 'pinch' and fi >= 2) else 0.0) * 1.0
        if kind == 'pinch' and fi >= 2:
            cl = (75, 90, 60)
        elif kind == 'pinch' and fi == 1:
            cl = (45, 55, 25)
        else:
            cl = curls
        for si in range(3):
            ang = math.radians(cl[si])
            # rotate d about y toward the palm side (n)
            d = (d * math.cos(ang) + n * math.sin(ang)).normalized()
            # keep the bend axis: re-orthogonalise to y
            d = (d - y * d.dot(y)).normalized() if abs(spread) < 1e-6 else d
            cur = cur + d * lens[fi][si]
            pts.append(cur)
        r = rads[fi]
        objs.append(G.tube('%s_f%d' % (name, fi), pts, [r, r, r * 0.92, r * 0.80], y, mat, M=10, per=2, cap0=True, cap1=True, subsurf=1))
    # thumb: from the base of the palm on the index side, across toward the palm
    tb = base + x * 0.022 + y * 0.022 + n * 0.006
    if tmode == 'wrap':
        dirs = [(x * 0.55 + y * 0.45 + n * 0.55), (x * 0.6 + n * 0.75 - y * 0.15), (x * 0.4 + n * 0.6 - y * 0.6)]
    elif tmode == 'pinch':
        dirs = [(x * 0.65 + y * 0.35 + n * 0.55), (x * 0.85 + n * 0.45), (x * 0.9 + n * 0.25 - y * 0.25)]
    elif tmode == 'cup':
        dirs = [(x * 0.6 + y * 0.55 + n * 0.3), (x * 0.8 + y * 0.2 + n * 0.35), (x * 0.85 + n * 0.4)]
    elif tmode == 'out':
        dirs = [(x * 0.5 + y * 0.8 + n * 0.1), (x * 0.7 + y * 0.6), (x * 0.8 + y * 0.45)]
    else:
        dirs = [(x * 0.6 + y * 0.55 + n * 0.45), (x * 0.75 + y * 0.2 + n * 0.5), (x * 0.8 + n * 0.45)]
    pts = [tb]
    cur = tb
    for d, l in zip(dirs, (0.040, 0.032, 0.026)):
        cur = cur + d.normalized() * l
        pts.append(cur)
    objs.append(G.tube(name + '_thumb', pts, [0.0125, 0.0108, 0.0095, 0.0082], y, mat, M=10, per=2, subsurf=1))
    return objs


# ------------------------------------------------------------------------------------------------
# legs and boots
# ------------------------------------------------------------------------------------------------

def leg(J, M, sd, pose):
    t, k, a = V(J['thigh_' + sd]), V(J['calf_' + sd]), V(J['foot_' + sd])
    hipin = t + Vector((0, (-1 if sd == 'l' else 1) * 0.04, 0.06))
    ref = Vector((1, 0, 0))
    crease = lambda th, s: 1.0 + 0.09 * math.exp(-((math.atan2(math.sin(th), math.cos(th))) / 0.22) ** 2) * min(1.0, s * 3)
    objs = [G.tube('mm_leg_' + sd, [hipin, t, t * 0.5 + k * 0.5, k, k * 0.45 + a * 0.55, a + (a - k).normalized() * 0.01],
                   [0.080, 0.078, 0.066, 0.053, 0.051, 0.048], ref, [M['trousers']], M=20, per=3, shape=crease)]
    objs += boot(J, M, sd, pose)
    return objs


def boot(J, M, sd, pose):
    a, b, t = V(J['foot_' + sd]), V(J['ball_' + sd]), V(J['toe_' + sd])
    if pose == 'kneel' and sd == 'r':
        # instep down on the cobbles behind her (the right knee is down)
        k = V(J['calf_r'])
        dirb = (a - k)
        dirb.z = 0
        dirb.normalize()
        b = a + dirb * 0.12 + Vector((0, 0, -0.07))
        t = b + dirb * 0.07 + Vector((0, 0, -0.008))
    f = (b - a).normalized()
    side = UP.cross(f)
    if side.length < 1e-4:
        side = Vector((0, 1, 0))
    side.normalize()
    up = f.cross(side).normalized()
    # canonical rest: ankle->ball direction pitches -40 deg; build in a frame where x = forward, z = up
    pitch = math.radians(39.6)
    fx = (f * math.cos(pitch) + up * math.sin(pitch)).normalized()   # horizontal foot axis in rest
    fz = side.cross(fx).normalized() * -1.0
    if fz.dot(up) < 0:
        fz = -fz
    o = a

    def P(x, z, y=0.0):
        return o + fx * x + fz * z + side * y

    # section rings along the boot (x, z centre, half-width, half-height)
    secs = [(-0.066, -0.062, 0.033, 0.042), (-0.052, -0.035, 0.040, 0.068), (0.0, -0.040, 0.043, 0.074),
            (0.055, -0.074, 0.045, 0.044), (0.100, -0.093, 0.045, 0.030), (0.135, -0.100, 0.041, 0.024),
            (0.152, -0.104, 0.030, 0.018)]
    rings = []
    for (x, z, w, h) in secs:
        r = []
        for j in range(16):
            th = 2 * math.pi * j / 16
            c, s = math.cos(th), math.sin(th)
            r.append(P(x, z + h * s if s > 0 else z + h * s * 0.9, w * c))
        rings.append(r)
    objs = [G.loft('mm_boot_' + sd, rings, [M['boot']], closed=True, cap0=True, cap1=True, subsurf=2)]
    # the shaft round the ankle (trouser covers its top)
    objs.append(G.tube('mm_bootshaft_' + sd, [P(-0.01, -0.02), P(-0.005, 0.06)], [0.050, 0.047], fx, [M['boot']], M=14, per=1))
    # crêpe sole: a pale slab under it
    srings = []
    for zz in (-0.125, -0.112):
        r = []
        for j in range(20):
            th = 2 * math.pi * j / 20
            c, s = math.cos(th), math.sin(th)
            x = 0.046 + 0.115 * c
            w = (0.040 if c < 0 else 0.046) * s
            r.append(P(x, zz + (0.006 if x > 0.145 else 0.0), w))
        srings.append(r)
    objs.append(G.loft('mm_sole_' + sd, srings, [M['crepe']], closed=True, cap0=True, cap1=True, subsurf=1))
    return objs


# ------------------------------------------------------------------------------------------------
# small things: astrolabe at the right hip
# ------------------------------------------------------------------------------------------------

def astrolabe(J, M):
    c, d = V(J['astro_chain']), V(J['astro_disc'])
    objs = [frames.cylinder('mm_astro_chain', tuple(c), tuple(d + Vector((0, 0, 0.035))), 0.0018, M['brass'], verts=6)]
    d = d + Vector((0, 0.035, 0))
    o = frames.cylinder('mm_astro_disc', tuple(d + Vector((0, -0.004, 0))), tuple(d + Vector((0, -0.012, 0))), 0.030, M['brass'], verts=24)
    objs.append(o)
    return objs


# ------------------------------------------------------------------------------------------------
# build(pose)
# ------------------------------------------------------------------------------------------------

def build(pose):
    J = joints.pose_joints(pose)
    STYLE['_pose'] = pose
    M = materials()
    objs = []
    hd, hf = head(J, M)
    objs.append(hd)
    objs.append(hair(J, M, hf))
    objs += braid(J, M, hf)
    objs += neck_and_band(J, M)
    body_ob, body = torso(J, M, pose)
    objs.append(body_ob)
    objs += collar(J, M, body)
    objs += half_belt(J, M, body)
    objs += skirt(J, M, pose, body)
    for sd in ('l', 'r'):
        objs += sleeve(J, M, sd)
        objs += leg(J, M, sd, pose)
    objs += astrolabe(J, M)
    # hands per verb
    pole = None
    if 'pole_butt' in J and pose != 'kneel':
        pole = (V(J['pole_tip']) - V(J['pole_butt'])).normalized()
    kinds = {'stand': ('relax', 'grip'), 'turn': ('relax', 'relax'), 'run': ('loose', 'grip'),
             'jump': ('open', 'grip'), 'strike': ('grip', 'grip'), 'kneel': ('cup', 'pinch')}[pose]
    for sd, kind in zip(('l', 'r'), kinds):
        right = sd == 'r'
        w, g = J['hand_' + sd], J['grip_' + sd]
        if kind == 'grip':
            objs += hand('mm_hand_' + sd, w, g, M, kind, right, pole_dir=pole)
        else:
            if pose == 'kneel' and sd == 'l':
                hint = (V(J['lantern']) + Vector((0, 0, 0.12))) - V(g)
            elif pose == 'kneel':
                hint = Vector((0.2, 1.0, 0.1))
            else:
                hint = Vector((0, 1 if sd == 'r' else -1, 0)) * 1.0      # palm toward the thigh
            objs += hand('mm_hand_' + sd, w, g, M, kind, right, palm_hint=hint)
    info = {}
    if 'pole_butt' in J:
        lit = pose in ('stand', 'run', 'jump', 'strike') and STYLE.get('pole_lit', True)
        frames.pole_prop(J['pole_butt'], J['pole_tip'], lit=lit, flame_w=0.6)
    return info


def main(argv=None):
    ap = argparse.ArgumentParser()
    ap.add_argument('--out', default=str(Path(__file__).resolve().parents[4] / 'previews' / 'character' / 'surreal' / 'mermer'))
    ap.add_argument('--quality', default='draft')
    ap.add_argument('--only', default='')
    ap.add_argument('--repaint', action='store_true')
    a = ap.parse_args(argv)
    STYLE['repaint'] = a.repaint
    rec = frames.render_all(build, {'id': 'mermer', 'label': 'Mermer — oyulmuş, taranmamış / carved, not scanned'},
                            a.out, quality=a.quality, only=[s for s in a.only.split(',') if s] or None)
    print('TOTAL', rec['total_s'], rec['render_s'], rec['measured'])


if __name__ == '__main__':
    main(sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else None)
