"""The wall the lane stands on: the retaining wall of the old street, straight-on, in the round-3 dusk
(brief docs/handoff/briefs/feel_lab_passS_strip_stone.md, stage 1). From pipeline/:

    python -m previz.street.strip --part wall               (then --part pillars,kerb: ONE render at a time)
    python -m previz.street.strip --assemble                 (grade, previews/street/strip/{wall.jpg, kerb.jpg, strip.json})
    python -m previz.street.strip --test                     (every part small in one process, then assemble)

The light is backdrop.build(): render.build_scene('gurup') with the long street, so wall and houses are lit by
the same sky and graded by the same curve (backdrop.grade_card). The street's ground is deleted (it would roof
the wall's foot) and a dark wet ground lies at the wall's foot instead; every street object is hidden from the
camera. The wall is built from the street's own makers: coursed rubble (the cobbles' palette and attributes,
r3.mat_stones' recipe in a dry, damp-footed version), dressed courses and piers in the kerb's stone (the street's 'kerb' material
recipe), old lime plaster (build.mat_plaster), iron rings (r3.torus), drain mouths, roots (r3.tube).
Nothing on it is strikable or standable-looking: no ledge, no brass, no lantern; it is the quietest surface.

Game metres: +X right, +Y up, z behind the lane; the wall's face at game z -0.8 (the strip's blocks' front);
scene x = game x - 57.5 (backdrop.OFFSET). render.py / post.py / backdrop.py are not changed.
"""
import argparse
import json
import math
import os
import random
import sys
import time

import numpy as np

from . import common as C

OFFSET = 57.5
FACE_Z = -0.8                       # the strip's blocks' front face (game z; scene z is the same)
GX = (24.0, 96.0)                   # game x of the pictures
CANVAS_Y = (-4.0, 6.2)              # the wall picture's rows (only the parts' rects are rendered)
KERB_Y = 8.0                        # the kerb course is built up here, away from the wall picture
KERB_H = 0.18
PARTS = {                           # game x0, x1, y0, y1
    'wall': (24.0, 96.0, -4.0, 2.2),
    'pillar_w': (25.6, 27.0, 2.0, 4.2),     # the west end wall (x 26 - 26.6) is drawn to y 4
    'pillar_e': (92.6, 94.0, 2.0, 6.2),     # the east end wall (x 93 - 93.6) to y 6
    'kerb': (24.0, 96.0, KERB_Y - 0.04, KERB_Y + KERB_H + 0.04),
}
EXR = os.path.join(C.CACHE, 'strip')
# The wall faces only the dusk sky (the street's lamps and windows are behind it): straight from the render it
# sits at the dark lane band's level and bluer than the houses' ground floors. Before the shared grade it gets
# this exposure and white balance (linear), so it reads as the houses' own masonry at dusk and stays below them.
WALL_GAIN = 1.25
WALL_WB = (1.08, 1.0, 0.86)
KERB_LIFT = 1.15              # the kerb's face a little paler than the wall it crowns (it takes the sky)
OUT = os.path.join(C.PIPE, '..', 'previews', 'street', 'strip')

# what stands on the wall (game x, y): chosen by eye along the strip; nothing in front of a lamp post's foot
PIERS = [(29.4, 1.0), (43.2, 1.15), (60.9, 0.95), (76.2, 1.2), (88.8, 1.0)]         # dressed piers (x centre, width)
ASHLAR = [(47.8, 53.6), (80.4, 84.6)]                                               # dressed coursed stretches
SEGMENTS = [   # rubble between the piers: stone size (m) per stretch, so no two stretches are twins
    (23.4, 28.9, (0.2, 0.34)), (29.9, 37.0, (0.24, 0.42)), (37.0, 42.6, (0.16, 0.27)),
    (43.8, 47.8, (0.22, 0.36)), (53.6, 60.4, (0.26, 0.44)), (61.4, 68.5, (0.18, 0.3)),
    (68.5, 75.6, (0.24, 0.4)), (76.8, 80.4, (0.15, 0.25)), (84.6, 88.3, (0.2, 0.38)), (89.3, 96.6, (0.2, 0.34)),
]
DRAINS = [(33.3, -1.9), (45.6, -2.3), (57.2, -1.7), (71.0, -2.1), (86.4, -1.8)]       # mouth centre
RINGS = [(40.1, -1.05), (64.6, -1.25), (82.2, -0.95)]
PLASTER = [(36.0, -0.9, 1.9, 1.3), (55.6, -1.3, 2.3, 1.5), (66.8, -0.5, 1.4, 1.0), (91.0, -1.6, 1.7, 1.2)]
ROOTS = [(31.6, -0.25, 1.5), (47.4, -0.6, 1.1), (63.2, -0.75, 1.7), (73.9, -0.7, 0.9), (90.2, -0.7, 1.3)]


def s(x):
    """game x -> scene x"""
    return x - OFFSET


# ------------------------------------------------------------------------------------------------
# materials
# ------------------------------------------------------------------------------------------------
def _pos_y(nt):
    """world height (scene y = Blender z) as a socket"""
    g = nt.nodes.new('ShaderNodeNewGeometry')
    sep = nt.nodes.new('ShaderNodeSeparateXYZ')
    nt.links.new(g.outputs['Position'], sep.inputs['Vector'])
    return sep.outputs['Z']


def _mix(nt, a, b, fac, mode='MIX'):
    m = nt.nodes.new('ShaderNodeMix')
    m.data_type = 'RGBA'
    m.blend_type = mode
    for k, v in (('A', a), ('B', b)):
        if isinstance(v, tuple):
            m.inputs[k].default_value = v
        else:
            nt.links.new(v, m.inputs[k])
    if isinstance(fac, (int, float)):
        m.inputs['Factor'].default_value = fac
    else:
        nt.links.new(fac, m.inputs['Factor'])
    return m.outputs['Result']


def _low(nt, y_hi, y_lo):
    """0 above y_hi, 1 below y_lo (smooth)"""
    mr = nt.nodes.new('ShaderNodeMapRange')
    mr.interpolation_type = 'SMOOTHSTEP'
    mr.inputs['From Min'].default_value = y_hi
    mr.inputs['From Max'].default_value = y_lo
    nt.links.new(_pos_y(nt), mr.inputs['Value'])
    return mr.outputs['Result']


def _noise(nt, scale, detail=4.0):
    tc = nt.nodes.new('ShaderNodeTexCoord')
    nz = nt.nodes.new('ShaderNodeTexNoise')
    nz.inputs['Scale'].default_value = scale
    nz.inputs['Detail'].default_value = detail
    nt.links.new(tc.outputs['Object'], nz.inputs['Vector'])
    return nz


def mat_wall_stones(name):
    """The cobbles' palette (r3.mat_stones), dry: rubble stones of the same river greys and warm browns,
    mottled, grime at their feet, moss on the low ones, roughness of dry stone."""
    import bpy
    from .build import _nodes
    from .r3 import _attr, _math
    from .common import srgb
    m = bpy.data.materials.new(name)
    nt, out = _nodes(m)
    bs = nt.nodes.new('ShaderNodeBsdfPrincipled')
    ramp = nt.nodes.new('ShaderNodeValToRGB')
    cr = ramp.color_ramp
    cr.interpolation = 'CONSTANT'
    cols = ['#5E5852', '#77706A', '#6A5E52', '#4E4B48', '#857A6C', '#5A5247', '#6F6B66']
    cr.elements[0].color = (*srgb(cols[0]), 1)
    cr.elements[1].position = 0.999
    cr.elements[1].color = (*srgb(cols[-1]), 1)
    for i, c in enumerate(cols[1:-1]):
        e = cr.elements.new((i + 1) / (len(cols) - 1))
        e.color = (*srgb(c), 1)
    nt.links.new(_attr(nt, 'rnd'), ramp.inputs['Fac'])
    nz = _noise(nt, 9.0, 6.0)
    quiet = _mix(nt, ramp.outputs['Color'], (*srgb('#655E57'), 1), 0.4)   # a wall is quieter than a lane
    col = _mix(nt, quiet, nz.outputs['Color'], 0.45, 'MULTIPLY')
    nz2 = _noise(nt, 2.2, 3.0)                               # weathering: lichen-grey and dark blotches
    col = _mix(nt, col, nz2.outputs['Color'], 0.35, 'OVERLAY')
    crown = _attr(nt, 'crown')
    col = _mix(nt, (*srgb('#2B2723'), 1), col, _math(nt, 'POWER', crown, 0.5))
    # moss: on the low stones' shoulders, in patches
    mz = _noise(nt, 1.6, 3.0)
    mm = nt.nodes.new('ShaderNodeMapRange')
    mm.inputs['From Min'].default_value = 0.5
    mm.inputs['From Max'].default_value = 0.66
    nt.links.new(mz.outputs['Fac'], mm.inputs['Value'])
    moss = _math(nt, 'MULTIPLY', mm.outputs['Result'], _low(nt, 0.2, -2.5))
    moss = _math(nt, 'MULTIPLY', moss, _math(nt, 'SUBTRACT', 1.0, _math(nt, 'POWER', crown, 2.0)))
    col = _mix(nt, col, (*srgb('#3C4430'), 1), _math(nt, 'MULTIPLY', moss, 0.8))
    nt.links.new(col, bs.inputs['Base Color'])
    bs.inputs['Roughness'].default_value = 0.82
    bs.inputs['Specular IOR Level'].default_value = 0.3
    bp = _noise(nt, 14.0, 8.0)
    bump = nt.nodes.new('ShaderNodeBump')
    bump.inputs['Strength'].default_value = 0.55
    bump.inputs['Distance'].default_value = 0.012
    nt.links.new(bp.outputs['Fac'], bump.inputs['Height'])
    nt.links.new(bump.outputs['Normal'], bs.inputs['Normal'])
    nt.links.new(bs.outputs[0], out.inputs['Surface'])
    return m


def mat_dressed(name, hexc='#5E5850', stain='#38342E'):
    """The street's kerb stone (build.mat_plaster('kerb', '#5E5850', '#38342E', 3.0)) with each block its own
    shade (Object Info random) and a tooled, weathered face."""
    import bpy
    from .build import mat_plaster
    from .r3 import _math
    m = mat_plaster(name, hexc, stain=stain, scale=3.0)
    nt = m.node_tree
    bs = [n for n in nt.nodes if n.bl_idname == 'ShaderNodeBsdfPrincipled'][0]
    src = bs.inputs['Base Color'].links[0].from_socket
    oi = nt.nodes.new('ShaderNodeObjectInfo')
    mr = nt.nodes.new('ShaderNodeMapRange')
    mr.inputs['To Min'].default_value = 0.72
    mr.inputs['To Max'].default_value = 1.22
    nt.links.new(oi.outputs['Random'], mr.inputs['Value'])
    hsv = nt.nodes.new('ShaderNodeHueSaturation')
    nt.links.new(src, hsv.inputs['Color'])
    nt.links.new(mr.outputs['Result'], hsv.inputs['Value'])
    hsv.inputs['Hue'].default_value = 0.5
    nt.links.new(hsv.outputs['Color'], bs.inputs['Base Color'])
    # world position, not each block's own coordinates (they would all wear the same stain: stripes)
    geo = nt.nodes.new('ShaderNodeNewGeometry')
    for ln in list(nt.links):
        if ln.from_node.bl_idname == 'ShaderNodeTexCoord' and ln.from_socket.name == 'Object':
            dst = ln.to_socket
            nt.links.remove(ln)
            nt.links.new(geo.outputs['Position'], dst)
    return m


def mat_mortar(name):
    """Old lime mortar in the joints, dirty, greening toward the foot."""
    import bpy
    from .build import _nodes
    from .r3 import _math
    from .common import srgb
    m = bpy.data.materials.new(name)
    nt, out = _nodes(m)
    bs = nt.nodes.new('ShaderNodeBsdfPrincipled')
    nz = _noise(nt, 5.0, 6.0)
    ramp = nt.nodes.new('ShaderNodeValToRGB')
    ramp.color_ramp.elements[0].position = 0.35
    ramp.color_ramp.elements[0].color = (*srgb('#433E37'), 1)
    ramp.color_ramp.elements[1].position = 0.7
    ramp.color_ramp.elements[1].color = (*srgb('#726B60'), 1)
    nt.links.new(nz.outputs['Fac'], ramp.inputs['Fac'])
    mz = _noise(nt, 2.4, 3.0)
    mm = nt.nodes.new('ShaderNodeMapRange')
    mm.inputs['From Min'].default_value = 0.42
    mm.inputs['From Max'].default_value = 0.6
    nt.links.new(mz.outputs['Fac'], mm.inputs['Value'])
    moss = _math(nt, 'MULTIPLY', mm.outputs['Result'], _math(nt, 'ADD', 0.25, _low(nt, 0.5, -2.0), clamp=True))
    col = _mix(nt, ramp.outputs['Color'], (*srgb('#36402B'), 1), moss)
    nt.links.new(col, bs.inputs['Base Color'])
    bs.inputs['Roughness'].default_value = 0.95
    bs.inputs['Specular IOR Level'].default_value = 0.2
    nt.links.new(bs.outputs[0], out.inputs['Surface'])
    return m


# ------------------------------------------------------------------------------------------------
# geometry
# ------------------------------------------------------------------------------------------------
def rubble(name, x0, x1, y0, y1, mat, seed, course, holes):
    """Coursed rubble on the wall's face (game x0..x1, y0..y1): rough-squared stones of uneven length in
    courses of uneven height, corners knocked off, faces proud of the mortar by 2-6 cm, edges rounded, each
    face a little tilted. Attributes as r3.cobbles ('rnd' per stone, 'crown' 0 at the joint .. 1 on the face),
    so the cobbles' palette (mat_wall_stones) dresses them. Returns (object, stones)."""
    from .r3 import _mesh_ob
    rng = np.random.default_rng(seed)
    verts, faces, crown, rnd = [], [], [], []
    y = y0
    n = 0
    while y < y1:
        h = rng.uniform(*course)
        x = x0 - rng.uniform(0.0, 0.3)
        while x < x1:
            w = h * rng.uniform(0.9, 2.3)
            if rng.random() < 0.12:
                w *= 1.6                                          # a long through-stone
            j = rng.uniform(0.012, 0.03)
            hh = h * rng.uniform(0.84, 1.0)
            yc = y + h / 2 + rng.uniform(-0.06, 0.06) * h
            xa, xb = max(x, x0) + j / 2, min(x + w, x1) - j / 2
            ya, yb = yc - hh / 2 + j / 2, yc + hh / 2 - j / 2
            cx, cy = (xa + xb) / 2, (ya + yb) / 2
            x += w
            if xb - xa < 0.06 or any(a < cx < b and c < cy < d for a, b, c, d in holes):
                continue
            m = min(xb - xa, yb - ya)
            ch = rng.uniform(0.0, 0.38, 4) * m
            out = [(xa + ch[0], ya), (xb - ch[1], ya), (xb, ya + ch[1]), (xb, yb - ch[2]), (xb - ch[2], yb),
                   (xa + ch[3], yb), (xa, yb - ch[3]), (xa, ya + ch[0])]
            pts = []
            for k in range(8):                                   # each edge split once, the points wobbled
                p, q = np.array(out[k]), np.array(out[(k + 1) % 8])
                pts.append(p + rng.uniform(-0.008, 0.008, 2))
                pts.append((p + q) / 2 + rng.uniform(-0.012, 0.012, 2))
            pts = np.array(pts)
            proud = rng.uniform(0.025, 0.06)
            bev = rng.uniform(0.02, 0.045)
            tx, ty = rng.uniform(-0.07, 0.07, 2)
            bulge = rng.uniform(0.004, 0.018)
            base = len(verts)
            N = len(pts)
            for px, py in pts:
                verts.append((s(px), py, FACE_Z + 0.006))
                crown.append(0.0)
            kx = max(0.3, 1.0 - bev / (0.5 * (xb - xa)))       # the face: the outline scaled in (affine: never folds)
            ky = max(0.3, 1.0 - bev / (0.5 * (yb - ya)))
            for px, py in pts:
                ix, iy = cx + (px - cx) * kx, cy + (py - cy) * ky
                verts.append((s(ix), iy, FACE_Z - proud - tx * (ix - cx) - ty * (iy - cy)))
                crown.append(0.75)
            verts.append((s(cx), cy, FACE_Z - proud - bulge))
            crown.append(1.0)
            for k in range(N):
                a, b = base + k, base + (k + 1) % N
                faces.append((a, b, b + N, a + N))
                faces.append((a + N, b + N, base + 2 * N))
            rnd += [rng.random()] * (2 * N + 1)
            n += 1
        y += h
    ob = _mesh_ob(name, verts, faces, mat)
    me = ob.data
    for an, arr in (('rnd', rnd), ('crown', crown)):
        a = me.attributes.new(an, 'FLOAT', 'POINT')
        a.data.foreach_set('value', np.asarray(arr, np.float32))
    return ob, n


def bevelled(ob, w=0.012, seg=2):
    md = ob.modifiers.new('bevel', 'BEVEL')
    md.width = w
    md.segments = seg
    md.limit_method = 'NONE'
    return ob


def dressed_course(prefix, x0, x1, y0, y1, mat, rng, course=(0.22, 0.4), length=(0.35, 1.1), proud=0.02):
    """Coursed dressed blocks (ashlar) filling game x0..x1, y0..y1 on the wall's face."""
    from . import build as B
    y = y0
    k = 0
    row = 0
    while y < y1:
        h = rng.uniform(*course)
        x = x0 - (rng.uniform(0.1, 0.4) if row % 2 else 0.0)
        while x < x1:
            ln = rng.uniform(*length)
            a, b = max(x, x0), min(x + ln, x1)
            if b - a > 0.08:
                dz = proud + rng.uniform(-0.006, 0.006)
                ob = B.box('%s_%d' % (prefix, k), (s((a + b) / 2), y + h / 2, FACE_Z - dz + 0.1),
                           (b - a - 0.012, h - 0.012, 0.2), mat, rot_deg=rng.uniform(-0.3, 0.3))
                bevelled(ob, 0.014, 2)
                k += 1
            x += ln
        y += h
        row += 1
    return k


def ngon(name, cx, cy, w, h, z, mat, rng, n=28, rough=0.18):
    """A ragged patch (old plaster) in the wall's plane at depth z (scene)."""
    from .r3 import _mesh_ob
    pts = []
    ph = [rng.uniform(0, 6.28) for _ in range(3)]
    for i in range(n):
        t = 2 * math.pi * i / n
        r = 1.0 + rough * (math.sin(3 * t + ph[0]) * 0.5 + math.sin(7 * t + ph[1]) * 0.3 + math.sin(13 * t + ph[2]) * 0.2)
        r += rng.uniform(-0.05, 0.05)
        pts.append((s(cx) + 0.5 * w * r * math.cos(t), cy + 0.5 * h * r * math.sin(t), z))
    pts.append((s(cx), cy, z))
    c = len(pts) - 1
    faces = [(i, (i + 1) % n, c) for i in range(n)]
    ob = _mesh_ob(name, pts, faces, mat, smooth=False)
    return ob


def root(name, gx, gy, length, mat, rng):
    from .r3 import tube
    pts = [(gx, gy)]
    x, y = gx, gy
    seg = 0.12
    while gy - y < length:
        x += rng.uniform(-0.05, 0.05)
        y -= seg * rng.uniform(0.7, 1.1)
        pts.append((x, y))
    obs = []
    for i in range(len(pts) - 1):
        t = i / max(1, len(pts) - 2)
        r = 0.026 * (1 - t) + 0.007 * t
        a = (s(pts[i][0]), pts[i][1], FACE_Z - 0.035)
        b = (s(pts[i + 1][0]), pts[i + 1][1], FACE_Z - 0.035)
        obs.append(tube('%s_%d' % (name, i), a, b, r, mat, seg=6))
        if rng.random() < 0.18 and t < 0.7:      # a rootlet
            bx = pts[i][0] + rng.choice((-1, 1)) * rng.uniform(0.08, 0.2)
            by = pts[i][1] - rng.uniform(0.1, 0.3)
            obs.append(tube('%s_b%d' % (name, i), a, (s(bx), by, FACE_Z - 0.03), r * 0.5, mat, seg=5))
    return obs


def build_wall(samples):
    import bpy
    from . import backdrop as BD
    from . import build as B
    from . import r3 as R3
    from .common import srgb
    sc = BD.build(samples)
    # the street's ground would roof the wall's foot: deleted; everything else stays for the light but is not seen
    from mathutils import Vector
    gone = []
    for o in list(bpy.data.objects):
        if o.type not in ('MESH', 'CURVE'):
            continue
        if o.name.startswith(BD.GROUND) or o.name.startswith(('lane_bed', 'leaves')):
            gone.append(o.name)
            bpy.data.objects.remove(o)
            continue
        zs = [(o.matrix_world @ Vector(c)).y for c in o.bound_box]
        if max(zs) - min(zs) < 60.0 and min(zs) < FACE_Z + 0.1:   # in front of the wall: it would shade it
            gone.append(o.name)
            bpy.data.objects.remove(o)
    print('[strip] removed %d objects (ground and what stood in front of the wall): %s' % (len(gone), ', '.join(sorted(gone)[:40])), flush=True)
    for o in sc.objects:
        if o.type in ('MESH', 'CURVE'):
            o.visible_camera = False
    rng = random.Random(1129)
    m_st = mat_wall_stones('strip_stones')
    m_mo = mat_mortar('strip_mortar')
    m_dr = mat_dressed('strip_dressed', '#686258', '#3E3933')                       # the street's kerb recipe, block by block
    m_kb = mat_dressed('strip_kerb', '#706A60', '#46413A')    # the kerb itself: the same stone, worn paler
    m_pl = B.mat_plaster('strip_plaster', '#6A6257', stain='#3F3A33', scale=1.1)
    m_ir = B.mat_simple('strip_iron', '#292522', rough=0.6, metal=0.7)
    m_hole = B.mat_simple('strip_hole', '#090807', rough=1.0)
    m_bark = B.mat_simple('strip_bark', '#3A3028', rough=0.85)
    m_gr = bpy.data.materials.get('bed_wet') or B.mat_simple('strip_ground', '#221E1A', rough=0.4)
    made = []
    # the bed (mortar) and the ground at the wall's foot
    made.append(B.quad('strip_bed', [(s(GX[0] - 1), -4.6, FACE_Z), (s(GX[1] + 1), -4.6, FACE_Z),
                                     (s(GX[1] + 1), KERB_Y + 0.5, FACE_Z), (s(GX[0] - 1), KERB_Y + 0.5, FACE_Z)], m_mo))
    made.append(B.quad('strip_ground', [(s(GX[0] - 4), -4.6, -14.0), (s(GX[1] + 4), -4.6, -14.0),
                                        (s(GX[1] + 4), -4.6, FACE_Z), (s(GX[0] - 4), -4.6, FACE_Z)], m_gr))
    # rubble, one stretch at a time, around the dressed work and the drains
    holes = [(x - w / 2 - 0.02, x + w / 2 + 0.02, -9, 9) for x, w in PIERS] + [(a - 0.02, b + 0.02, -9, 9) for a, b in ASHLAR]
    holes += [(x - 0.34, x + 0.34, y - 0.27, y + 0.27) for x, y in DRAINS]
    stones = 0
    for i, (x0, x1, course) in enumerate(SEGMENTS):
        ob, n = rubble('strip_rubble_%d' % i, x0, x1, -4.6, 6.6, m_st, 200 + i, course, holes)
        stones += n
        made.append(ob)
    print('[strip] rubble: %d stones' % stones, flush=True)
    # dressed piers and coursed stretches (the kerb's stone)
    nd = 0
    for x, w in PIERS:
        nd += dressed_course('strip_pier%d' % int(x), x - w / 2, x + w / 2, -4.6, 6.6, m_dr, rng, course=(0.3, 0.4),
                             length=(0.35, w), proud=0.025)
    for a, b in ASHLAR:
        nd += dressed_course('strip_ashlar%d' % int(a), a, b, -4.6, 6.6, m_dr, rng)
    print('[strip] dressed blocks: %d' % nd, flush=True)
    # drain mouths: a dark mouth in a frame of dressed stones
    for k, (x, y) in enumerate(DRAINS):
        w, h = rng.uniform(0.24, 0.3), rng.uniform(0.16, 0.2)
        made.append(B.box('strip_drain%d' % k, (s(x), y, FACE_Z - 0.004), (w, h, 0.004), m_hole))
        for j, (dx, dy, sw, sh) in enumerate(((0, h / 2 + 0.05, w + 0.2, 0.1), (0, -h / 2 - 0.045, w + 0.24, 0.09),
                                              (-w / 2 - 0.05, 0, 0.1, h), (w / 2 + 0.05, 0, 0.1, h))):
            bevelled(B.box('strip_drainf%d_%d' % (k, j), (s(x + dx), y + dy, FACE_Z - 0.03 + 0.1), (sw, sh, 0.2), m_dr), 0.01, 2)
    # iron rings (dark, never brass)
    for k, (x, y) in enumerate(RINGS):
        made.append(B.box('strip_ringplate%d' % k, (s(x), y + 0.07, FACE_Z - 0.008), (0.06, 0.06, 0.016), m_ir))
        made.append(R3.torus('strip_ring%d' % k, (s(x), y - 0.01, FACE_Z - 0.03), 0.075, 0.011, m_ir, axis='z'))
    # old lime plaster, stones showing through where they stand proud of it
    for k, (x, y, w, h) in enumerate(PLASTER):
        made.append(ngon('strip_plaster%d' % k, x, y, w, h, FACE_Z - 0.048, m_pl, rng))
    for k, (x, y, ln) in enumerate(ROOTS):
        made += root('strip_root%d' % k, x, y, ln, m_bark, rng)
    # the kerb course, built high above the wall picture: long dressed stones, worn upper edge
    x = GX[0] - 0.6
    k = 0
    while x < GX[1] + 0.6:
        ln = rng.uniform(0.55, 1.3)
        hh = KERB_H + rng.uniform(-0.003, 0.002)
        ob = B.box('strip_kerb%d' % k, (s(x + ln / 2), KERB_Y + hh / 2, FACE_Z - 0.03 + 0.17), (ln - 0.008, hh, 0.34), m_kb,
                   rot_deg=rng.uniform(-0.35, 0.35))
        md = ob.modifiers.new('wear', 'BEVEL')
        md.width = rng.uniform(0.018, 0.03)
        md.segments = 3
        md.limit_method = 'NONE'
        x += ln
        k += 1
    print('[strip] kerb stones: %d' % k, flush=True)
    bpy.context.view_layer.update()
    return sc


def set_camera(sc, part, ppm):
    from .build import S2B
    x0, x1, y0, y1 = PARTS[part]
    cam = sc.camera
    cd = cam.data
    sc.render.use_border = False
    cd.shift_x = cd.shift_y = 0.0
    cd.dof.use_dof = False
    cd.type = 'ORTHO'
    cd.sensor_fit = 'HORIZONTAL'
    cd.ortho_scale = x1 - x0
    cam.location = S2B((s((x0 + x1) / 2), (y0 + y1) / 2, -40.0))
    cam.rotation_euler = (math.radians(90), 0, 0)
    cd.clip_start, cd.clip_end = 1.0, 80.0
    sc.render.resolution_x = int(round((x1 - x0) * ppm))
    sc.render.resolution_y = int(round((y1 - y0) * ppm))
    sc.render.resolution_percentage = 100


def render_parts(parts, ppm, samples, test=False):
    import bpy
    os.makedirs(EXR, exist_ok=True)
    t0 = time.time()
    sc = build_wall(samples)
    sc.cycles.samples = C.samples(samples)
    print('[strip] built in %.0f s' % (time.time() - t0), flush=True)
    for p in parts:
        t1 = time.time()
        set_camera(sc, p, ppm)
        sc.render.filepath = os.path.join(EXR, ('test_' if test else '') + p + '.exr')
        print('[strip] rendering %s %dx%d, %d spp' % (p, sc.render.resolution_x, sc.render.resolution_y, sc.cycles.samples), flush=True)
        bpy.ops.render.render(write_still=True)
        print('[strip] %s rendered in %.0f s' % (p, time.time() - t1), flush=True)


# ------------------------------------------------------------------------------------------------
# grading and assembly (numpy only)
# ------------------------------------------------------------------------------------------------
def damp(h, w, y0, y1, x0, ppm, seed=5):
    """A multiplier field: the wall darkens toward its foot (damp), with streaks under the drains and rust under
    the rings. Rows from y1 (top) down to y0, columns from game x0."""
    from scipy.ndimage import gaussian_filter
    rng = np.random.default_rng(seed)
    ys = y1 - (np.arange(h) + 0.5) / ppm
    xs = x0 + (np.arange(w) + 0.5) / ppm
    t = np.clip((0.3 - ys) / 4.0, 0, 1)                     # 0 at y 0.3, 1 at y -3.7
    low = 1.0 - 0.38 * (t * t * (3 - 2 * t))
    patches = gaussian_filter(rng.normal(0, 1, (max(2, h // 8), max(2, w // 8))), 3.0)
    patches = patches / (patches.std() + 1e-6)
    from PIL import Image
    pz = np.asarray(Image.fromarray(patches.astype(np.float32)).resize((w, h), Image.BILINEAR))
    k = low[:, None] * (1.0 - 0.07 * np.clip(pz, -1.5, 2.0))
    X, Y = np.meshgrid(xs, ys)
    for x, y in DRAINS:                                      # the wet tongue under a drain mouth
        dy = np.clip((y - 0.1 - Y) / 1.3, 0, 1)
        wid = 0.1 + 0.12 * dy
        k *= 1.0 - 0.32 * (Y < y - 0.08) * np.exp(-((X - x) / wid) ** 2) * (1 - dy) ** 0.7
    for x, y in RINGS:                                       # a faint rust run under a ring
        dy = np.clip((y - 0.08 - Y) / 0.6, 0, 1)
        k *= 1.0 - 0.12 * (Y < y - 0.08) * np.exp(-((X - x) / 0.04) ** 2) * (1 - dy)
    return k.astype(np.float32)


def assemble(ppm, test=False):
    from PIL import Image
    from . import post as P
    from .backdrop import grade_card
    from .render import LIGHTS
    Lx = LIGHTS['gurup']
    pre = 'test_' if test else ''
    os.makedirs(OUT, exist_ok=True)
    GAIN = (WALL_GAIN * np.asarray(WALL_WB, np.float32)).astype(np.float32)
    W = int(round((GX[1] - GX[0]) * ppm))
    H = int(round((CANVAS_Y[1] - CANVAS_Y[0]) * ppm))
    canvas = np.zeros((H, W, 3), np.float32)
    valid = []
    for p in ('wall', 'pillar_w', 'pillar_e'):
        path = os.path.join(EXR, pre + p + '.exr')
        if not os.path.exists(path):
            print('[strip] %s missing: skipped' % path, flush=True)
            continue
        rgb, al, _ = P.load(path)
        x0, x1, y0, y1 = PARTS[p]
        g, _ = grade_card(rgb * GAIN, np.ones_like(al), Lx, ppm)
        g = g * damp(g.shape[0], g.shape[1], y0, y1, x0, ppm)[..., None]
        c0 = int(round((x0 - GX[0]) * ppm))
        r0 = int(round((CANVAS_Y[1] - y1) * ppm))
        hh, ww = g.shape[:2]
        cc0, cc1 = max(0, c0), min(W, c0 + ww)
        canvas[r0:r0 + hh, cc0:cc1] = g[:, cc0 - c0:cc1 - c0]
        valid.append([max(x0, GX[0]), min(x1, GX[1]), y0, y1])
    # one grain field (as the house tiles: sigma 0.012 per pixel)
    gr = np.random.default_rng(11).normal(0, 0.012, canvas.shape[:2]).astype(np.float32)
    canvas = np.clip(canvas + gr[..., None], 0, 1)
    Image.fromarray((canvas * 255 + 0.5).astype(np.uint8)).save(os.path.join(OUT, pre + 'wall.jpg'), quality=93, subsampling=0)
    # the kerb: rows KERB_Y .. KERB_Y + KERB_H of its render
    rgb, al, _ = P.load(os.path.join(EXR, pre + 'kerb.exr'))
    x0, x1, y0, y1 = PARTS['kerb']
    g, _ = grade_card(rgb * GAIN, np.ones_like(al), Lx, ppm)
    r_top = int(round((y1 - (KERB_Y + KERB_H)) * ppm))
    r_bot = r_top + int(round(KERB_H * ppm))
    kerb = g[r_top:r_bot]
    # the worn upper edge catches the sky (its rounded lip, 2 cm); a shadow line where it meets what is below
    rows = np.ones(kerb.shape[0], np.float32) * KERB_LIFT
    lip = max(1, int(round(0.02 * ppm)))
    rows[:lip] *= 1.3
    rows[-max(1, int(round(0.01 * ppm))):] *= 0.7
    kerb = np.clip(kerb * rows[:, None, None], 0, 1)
    gk = np.random.default_rng(12).normal(0, 0.012, kerb.shape[:2]).astype(np.float32)
    kerb = np.clip(kerb + gk[..., None], 0, 1)
    Image.fromarray((kerb * 255 + 0.5).astype(np.uint8)).save(os.path.join(OUT, pre + 'kerb.jpg'), quality=93, subsampling=0)
    meta = dict(about='Sunturn: the retaining wall under the lane and its kerb (feel lab pass S), round-3 dusk light and grade '
                      '(previz/street/strip.py). Game metres: +X right, +Y up; rect = [x0, x1, y0, y1]. The wall picture is '
                      'valid only inside its "valid" rects; the kerb is one course 0.18 m tall, its top = the top of a face.',
                ppm=ppm, face_z=FACE_Z,
                wall=dict(file=pre + 'wall.jpg', rect=[GX[0], GX[1], CANVAS_Y[0], CANVAS_Y[1]], px=[W, H], valid=valid),
                kerb=dict(file=pre + 'kerb.jpg', rect=[GX[0], GX[1], 0.0, KERB_H], px=[W, int(kerb.shape[0])]),
                how='Blender Cycles, orthographic camera looking north, round-3 dusk (backdrop.build), %s; graded with '
                    'backdrop.grade_card (the house tiles\' curve), damp toward the foot, one grain field' %
                    ('test' if test else '%d spp + OIDN' % C.samples(64)))
    with open(os.path.join(OUT, pre + 'strip.json'), 'w', encoding='utf-8', newline='\n') as f:
        json.dump(meta, f, indent=1, ensure_ascii=False)
        f.write('\n')
    print('[strip] assembled: wall %dx%d, kerb %dx%d' % (W, H, kerb.shape[1], kerb.shape[0]), flush=True)


def main():
    argv = sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else sys.argv[1:]
    ap = argparse.ArgumentParser()
    ap.add_argument('--part', default=None, help='wall | pillars | kerb (comma list in one process)')
    ap.add_argument('--ppm', type=int, default=100)
    ap.add_argument('--samples', type=int, default=64)
    ap.add_argument('--assemble', action='store_true')
    ap.add_argument('--test', action='store_true', help='every part at 20 px/m, 16 spp, then assemble')
    ap.add_argument('--test-ppm', type=int, default=20)
    ap.add_argument('--window', default=None, help='test only: x0,x1 (game) for the wall and the kerb, at --test-ppm')
    a = ap.parse_args(argv)
    if a.test:
        parts = ['wall', 'pillar_w', 'pillar_e', 'kerb']
        if a.window:
            w0, w1 = [float(v) for v in a.window.split(',')]
            for p in ('wall', 'kerb'):
                PARTS[p] = (w0, w1) + PARTS[p][2:]
            parts = ['wall', 'kerb']
        render_parts(parts, a.test_ppm, a.samples if a.samples != 64 else 16, test=True)
        assemble(a.test_ppm, test=True)
        return
    if a.part:
        parts = []
        for p in a.part.split(','):
            parts += ['pillar_w', 'pillar_e'] if p == 'pillars' else [p]
        render_parts(parts, a.ppm, a.samples)
    if a.assemble:
        assemble(a.ppm)


if __name__ == '__main__':
    main()
