"""Assemble the street from the normalised pieces (pieces.json, _cache/norm/*.blend) in Blender.

Scene space S (TECH_SPEC 3): metres, +X right (east), +Y up, +Z into the screen (north).
Blender: S (x, y, z) -> B (x, z, y). Pieces face B -Y (the camera) after normalisation.
The layout table is LAYOUT in layout.py; the lights and the camera are in render.py.
"""
import math
import os
import random

import bpy
import bmesh
import numpy as np
from mathutils import Matrix, Vector

from . import common as C
from .common import srgb


def S2B(p):
    return Vector((p[0], p[2], p[1]))


_SRC = {}


def piece(pid, name, pos, yaw=0.0, scale=1.0, unique=False):
    """Place one piece. pos in S; yaw in degrees (counter-clockwise seen from above); scale float or (sx, sy, sz)
    along the piece's own (x across, y depth, z up). unique=True gives it its own mesh (it will be edited)."""
    if pid not in _SRC:
        path = os.path.join(C.CACHE, 'norm', pid + '.blend')
        with bpy.data.libraries.load(path, link=False) as (src, dst):
            dst.objects = [n for n in src.objects if n == pid]
        _SRC[pid] = dst.objects[0]
        ob = _SRC[pid]
        bpy.context.scene.collection.objects.link(ob)
        grade_material(ob, *GRADE.get(pid, GRADE['default']))
    else:
        ob = _SRC[pid].copy()
        bpy.context.scene.collection.objects.link(ob)
    if unique:
        ob.data = ob.data.copy()
    ob.name = name
    s = (scale, scale, scale) if isinstance(scale, (int, float)) else tuple(scale)
    ob.matrix_world = Matrix.Translation(S2B(pos)) @ Matrix.Rotation(math.radians(yaw), 4, 'Z') @ Matrix.Diagonal((*s, 1.0))
    return ob


# the generated albedo carries daylight (delit, but bright and saturated): (saturation, value) per piece
GRADE = {
    'default': (0.78, 0.7),
    'env_olive_tree': (0.6, 0.38),
    'env_cypress': (0.6, 0.45),
    'env_house_cumba': (0.85, 0.8),
    'sat_shop_clock': (0.7, 0.85),
    'cmn_street_cat_loaf': (0.9, 0.8),
    'v2_street_cat': (0.9, 0.8),
    'env_moped': (0.85, 0.8),
}


def grade_material(ob, sat, val):
    for m in ob.data.materials:
        if not m or not m.node_tree:
            continue
        nt = m.node_tree
        for n in list(nt.nodes):
            if n.bl_idname == 'ShaderNodeBsdfPrincipled' and n.inputs['Base Color'].is_linked:
                l = n.inputs['Base Color'].links[0]
                hsv = nt.nodes.new('ShaderNodeHueSaturation')
                hsv.inputs['Saturation'].default_value = sat
                hsv.inputs['Value'].default_value = val
                nt.links.new(l.from_socket, hsv.inputs['Color'])
                nt.links.new(hsv.outputs['Color'], n.inputs['Base Color'])


# ------------------------------------------------------------------------------------------------
# materials
# ------------------------------------------------------------------------------------------------
def _nodes(m):
    m.use_nodes = True
    nt = m.node_tree
    for n in list(nt.nodes):
        nt.nodes.remove(n)
    return nt, nt.nodes.new('ShaderNodeOutputMaterial')


def mat_simple(name, hexc, rough=0.85, metal=0.0):
    m = bpy.data.materials.get(name)
    if m:
        return m
    m = bpy.data.materials.new(name)
    bs = m.node_tree.nodes['Principled BSDF']
    bs.inputs['Base Color'].default_value = (*srgb(hexc), 1)
    bs.inputs['Roughness'].default_value = rough
    bs.inputs['Metallic'].default_value = metal
    return m


def mat_emit(name, hexc, nits):
    m = bpy.data.materials.new(name)
    nt, out = _nodes(m)
    em = nt.nodes.new('ShaderNodeEmission')
    em.inputs['Color'].default_value = (*srgb(hexc), 1)
    em.inputs['Strength'].default_value = nits
    nt.links.new(em.outputs[0], out.inputs['Surface'])
    return m


def mat_cobble(name='cobble', scale=2.6, wet=None):
    """Rounded river cobbles in a sandy mortar; optional wet line (S z range) with low roughness."""
    m = bpy.data.materials.new(name)
    nt, out = _nodes(m)
    tc = nt.nodes.new('ShaderNodeTexCoord')
    vo = nt.nodes.new('ShaderNodeTexVoronoi')
    vo.feature = 'DISTANCE_TO_EDGE'
    vo.inputs['Scale'].default_value = scale
    vo.inputs['Randomness'].default_value = 0.9
    vc = nt.nodes.new('ShaderNodeTexVoronoi')
    vc.inputs['Scale'].default_value = scale
    vc.inputs['Randomness'].default_value = 0.9
    for v in (vo, vc):
        nt.links.new(tc.outputs['Object'], v.inputs['Vector'])
    mr = nt.nodes.new('ShaderNodeMapRange')
    mr.inputs['From Min'].default_value = 0.0
    mr.inputs['From Max'].default_value = 0.12
    mr.interpolation_type = 'SMOOTHSTEP'
    nt.links.new(vo.outputs['Distance'], mr.inputs['Value'])
    # stone colour per cell: mix of greys and warm browns
    ramp = nt.nodes.new('ShaderNodeValToRGB')
    cr = ramp.color_ramp
    cr.elements[0].color = (*srgb('#4A4540'), 1)
    cr.elements[1].color = (*srgb('#6E665C'), 1)
    e = cr.elements.new(0.5)
    e.color = (*srgb('#5A5047'), 1)
    sep = nt.nodes.new('ShaderNodeSeparateColor')
    nt.links.new(vc.outputs['Color'], sep.inputs[0])
    nt.links.new(sep.outputs['Red'], ramp.inputs['Fac'])
    noise = nt.nodes.new('ShaderNodeTexNoise')
    noise.inputs['Scale'].default_value = 30.0
    nt.links.new(tc.outputs['Object'], noise.inputs['Vector'])
    mortar = (*srgb('#3B362F'), 1)
    mix = nt.nodes.new('ShaderNodeMix')
    mix.data_type = 'RGBA'
    nt.links.new(mr.outputs[0], mix.inputs['Factor'])
    mix.inputs['A'].default_value = mortar
    nt.links.new(ramp.outputs['Color'], mix.inputs['B'])
    dirt = nt.nodes.new('ShaderNodeMix')
    dirt.data_type = 'RGBA'
    dirt.blend_type = 'MULTIPLY'
    dirt.inputs['Factor'].default_value = 0.35
    nt.links.new(mix.outputs['Result'], dirt.inputs['A'])
    nt.links.new(noise.outputs['Color'], dirt.inputs['B'])
    bs = nt.nodes.new('ShaderNodeBsdfPrincipled')
    nt.links.new(dirt.outputs['Result'], bs.inputs['Base Color'])
    # roughness: stones polished on top (0.45) vs mortar 0.95; wet line lower
    rr = nt.nodes.new('ShaderNodeMapRange')
    rr.inputs['To Min'].default_value = 0.95
    rr.inputs['To Max'].default_value = 0.72
    nt.links.new(mr.outputs[0], rr.inputs['Value'])
    rough = rr.outputs[0]
    if wet:
        # wetness band along S z (Blender y) in object space -> lower roughness, darker colour
        sxyz = nt.nodes.new('ShaderNodeSeparateXYZ')
        nt.links.new(tc.outputs['Object'], sxyz.inputs[0])
        z0, z1, soft = wet
        a = nt.nodes.new('ShaderNodeMapRange')
        a.interpolation_type = 'SMOOTHSTEP'
        a.inputs['From Min'].default_value = z0 - soft
        a.inputs['From Max'].default_value = z0
        nt.links.new(sxyz.outputs['Y'], a.inputs['Value'])
        b = nt.nodes.new('ShaderNodeMapRange')
        b.interpolation_type = 'SMOOTHSTEP'
        b.inputs['From Min'].default_value = z1 + soft
        b.inputs['From Max'].default_value = z1
        nt.links.new(sxyz.outputs['Y'], b.inputs['Value'])
        w = nt.nodes.new('ShaderNodeMath')
        w.operation = 'MULTIPLY'
        nt.links.new(a.outputs[0], w.inputs[0])
        nt.links.new(b.outputs[0], w.inputs[1])
        wn = nt.nodes.new('ShaderNodeTexNoise')
        wn.inputs['Scale'].default_value = 1.3
        nt.links.new(tc.outputs['Object'], wn.inputs['Vector'])
        wm = nt.nodes.new('ShaderNodeMath')
        wm.operation = 'MULTIPLY'
        nt.links.new(w.outputs[0], wm.inputs[0])
        nt.links.new(wn.outputs['Fac'], wm.inputs[1])
        wm2 = nt.nodes.new('ShaderNodeMath')
        wm2.operation = 'MULTIPLY'
        wm2.inputs[1].default_value = 1.6
        wm2.use_clamp = True
        nt.links.new(wm.outputs[0], wm2.inputs[0])
        rl = nt.nodes.new('ShaderNodeMix')
        rl.data_type = 'FLOAT'
        nt.links.new(wm2.outputs[0], rl.inputs['Factor'])
        nt.links.new(rough, rl.inputs[2])
        rl.inputs[3].default_value = 0.06
        rough = rl.outputs[0]
        dk = nt.nodes.new('ShaderNodeMix')
        dk.data_type = 'RGBA'
        dk.blend_type = 'MULTIPLY'
        nt.links.new(wm2.outputs[0], dk.inputs['Factor'])
        nt.links.new(dirt.outputs['Result'], dk.inputs['A'])
        dk.inputs['B'].default_value = (0.45, 0.45, 0.47, 1)
        nt.links.new(dk.outputs['Result'], bs.inputs['Base Color'])
    nt.links.new(rough, bs.inputs['Roughness'])
    bump = nt.nodes.new('ShaderNodeBump')
    bump.inputs['Strength'].default_value = 0.9
    bump.inputs['Distance'].default_value = 0.04
    nt.links.new(mr.outputs[0], bump.inputs['Height'])
    nt.links.new(bump.outputs['Normal'], bs.inputs['Normal'])
    nt.links.new(bs.outputs[0], out.inputs['Surface'])
    out.target = 'ALL'
    # real displacement of the cobble domes is left to the bump (cheap)
    return m


def mat_plaster(name, hexc, stain='#6B5E4E', scale=1.5):
    m = bpy.data.materials.new(name)
    nt, out = _nodes(m)
    tc = nt.nodes.new('ShaderNodeTexCoord')
    n1 = nt.nodes.new('ShaderNodeTexNoise')
    n1.inputs['Scale'].default_value = scale
    n1.inputs['Detail'].default_value = 8
    nt.links.new(tc.outputs['Object'], n1.inputs['Vector'])
    ramp = nt.nodes.new('ShaderNodeValToRGB')
    ramp.color_ramp.elements[0].position = 0.35
    ramp.color_ramp.elements[0].color = (*srgb(stain), 1)
    ramp.color_ramp.elements[1].position = 0.65
    ramp.color_ramp.elements[1].color = (*srgb(hexc), 1)
    nt.links.new(n1.outputs['Fac'], ramp.inputs['Fac'])
    bs = nt.nodes.new('ShaderNodeBsdfPrincipled')
    bs.inputs['Roughness'].default_value = 0.92
    nt.links.new(ramp.outputs['Color'], bs.inputs['Base Color'])
    n2 = nt.nodes.new('ShaderNodeTexNoise')
    n2.inputs['Scale'].default_value = 18
    nt.links.new(tc.outputs['Object'], n2.inputs['Vector'])
    bump = nt.nodes.new('ShaderNodeBump')
    bump.inputs['Strength'].default_value = 0.25
    nt.links.new(n2.outputs['Fac'], bump.inputs['Height'])
    nt.links.new(bump.outputs['Normal'], bs.inputs['Normal'])
    nt.links.new(bs.outputs[0], out.inputs['Surface'])
    return m


def mat_glass(name, frost=0.0, tint='#FFFFFF', steam_nits=0.0, steam_col='#FFD9A0'):
    """Window glass: mostly transparent with a fresnel reflection; frost > 0 mixes in a translucent
    diffusion (steamed pane); steam_nits adds a faint glow of the room's light caught in the steam."""
    m = bpy.data.materials.new(name)
    nt, out = _nodes(m)
    tr = nt.nodes.new('ShaderNodeBsdfTransparent')
    tr.inputs['Color'].default_value = (*srgb(tint), 1)
    gl = nt.nodes.new('ShaderNodeBsdfGlossy')
    gl.inputs['Roughness'].default_value = 0.04 + 0.2 * frost
    fr = nt.nodes.new('ShaderNodeLayerWeight')
    fr.inputs['Blend'].default_value = 0.12
    mx = nt.nodes.new('ShaderNodeMixShader')
    sh = tr.outputs[0]
    if frost > 0:
        tl = nt.nodes.new('ShaderNodeBsdfTranslucent')
        tl.inputs['Color'].default_value = (0.9, 0.88, 0.85, 1)
        nz = nt.nodes.new('ShaderNodeTexNoise')
        nz.inputs['Scale'].default_value = 9.0
        nz.inputs['Detail'].default_value = 6
        mr = nt.nodes.new('ShaderNodeMapRange')
        mr.inputs['To Min'].default_value = frost * 0.55
        mr.inputs['To Max'].default_value = min(1.0, frost * 1.15)
        nt.links.new(nz.outputs['Fac'], mr.inputs['Value'])
        mf = nt.nodes.new('ShaderNodeMixShader')
        nt.links.new(mr.outputs[0], mf.inputs['Fac'])
        nt.links.new(tr.outputs[0], mf.inputs[1])
        nt.links.new(tl.outputs[0], mf.inputs[2])
        sh = mf.outputs[0]
        if steam_nits > 0:
            em = nt.nodes.new('ShaderNodeEmission')
            em.inputs['Color'].default_value = (*srgb(steam_col), 1)
            mm = nt.nodes.new('ShaderNodeMath')
            mm.operation = 'MULTIPLY'
            mm.inputs[1].default_value = steam_nits
            nt.links.new(mr.outputs[0], mm.inputs[0])
            nt.links.new(mm.outputs[0], em.inputs['Strength'])
            ad = nt.nodes.new('ShaderNodeAddShader')
            nt.links.new(sh, ad.inputs[0])
            nt.links.new(em.outputs[0], ad.inputs[1])
            sh = ad.outputs[0]
    nt.links.new(fr.outputs['Fresnel'], mx.inputs['Fac'])
    nt.links.new(sh, mx.inputs[1])
    nt.links.new(gl.outputs[0], mx.inputs[2])
    nt.links.new(mx.outputs[0], out.inputs['Surface'])
    return m


# ------------------------------------------------------------------------------------------------
# geometry helpers
# ------------------------------------------------------------------------------------------------
def box(name, cS, size, mat, rot_deg=0.0):
    """Axis box at S centre cS, size (sx along x, sy up, sz depth)."""
    me = bpy.data.meshes.new(name)
    bm = bmesh.new()
    bmesh.ops.create_cube(bm, size=1.0)
    bmesh.ops.scale(bm, vec=Vector((size[0], size[2], size[1])), verts=bm.verts)
    bm.to_mesh(me)
    bm.free()
    ob = bpy.data.objects.new(name, me)
    bpy.context.scene.collection.objects.link(ob)
    ob.location = S2B(cS)
    ob.rotation_euler = (0, 0, math.radians(rot_deg))
    me.materials.append(mat)
    return ob


def quad(name, corners_S, mat):
    me = bpy.data.meshes.new(name)
    me.from_pydata([tuple(S2B(c)) for c in corners_S], [], [(0, 1, 2, 3)])
    me.uv_layers.new()
    ob = bpy.data.objects.new(name, me)
    bpy.context.scene.collection.objects.link(ob)
    me.materials.append(mat)
    return ob


def _face_arrays(me):
    n = len(me.polygons)
    nr = np.empty(n * 3, np.float32); me.polygons.foreach_get('normal', nr)
    ce = np.empty(n * 3, np.float32); me.polygons.foreach_get('center', ce)
    return nr.reshape(-1, 3), ce.reshape(-1, 3)


def base_image(ob):
    for m in ob.data.materials:
        if m and m.node_tree:
            for n in m.node_tree.nodes:
                if n.bl_idname == 'ShaderNodeBsdfPrincipled' and n.inputs['Base Color'].is_linked:
                    t = n.inputs['Base Color'].links[0].from_node
                    while t.bl_idname != 'ShaderNodeTexImage' and t.inputs:
                        ls = [l for i in t.inputs for l in i.links]
                        if not ls:
                            break
                        t = ls[0].from_node
                    if t.bl_idname == 'ShaderNodeTexImage':
                        return t.image
    return None


_PIX = {}


def face_colours(ob):
    """sRGB-ish base colour at each face's UV centre (0..1), from the piece's base texture."""
    me = ob.data
    img = base_image(ob)
    key = img.name
    if key not in _PIX:
        w, h = img.size
        a = np.empty(w * h * 4, np.float32)
        img.pixels.foreach_get(a)
        _PIX[key] = a.reshape(h, w, 4)
    arr = _PIX[key]
    h, w = arr.shape[:2]
    uv = np.empty(len(me.loops) * 2, np.float32)
    me.uv_layers[0].data.foreach_get('uv', uv)
    uv = uv.reshape(-1, 2)
    ls = np.empty(len(me.polygons), np.int32); me.polygons.foreach_get('loop_start', ls)
    lt = np.empty(len(me.polygons), np.int32); me.polygons.foreach_get('loop_total', lt)
    # mean of first three corners
    u = (uv[ls] + uv[ls + 1] + uv[ls + np.minimum(2, lt - 1)]) / 3.0
    x = np.clip((u[:, 0] % 1) * w, 0, w - 1).astype(int)
    y = np.clip((u[:, 1] % 1) * h, 0, h - 1).astype(int)
    return arr[y, x, :3]


def split_faces(ob, mask, name):
    """Move the faces in mask into a new object (same transform); returns it."""
    me = ob.data
    bm = bmesh.new()
    bm.from_mesh(me)
    bm.faces.ensure_lookup_table()
    sel = [bm.faces[i] for i in np.nonzero(mask)[0]]
    keep = bmesh.new()
    # build the new mesh from a copy
    me2 = me.copy()
    bm2 = bmesh.new()
    bm2.from_mesh(me2)
    bm2.faces.ensure_lookup_table()
    bmesh.ops.delete(bm2, geom=[bm2.faces[i] for i in np.nonzero(~mask)[0]], context='FACES')
    bm2.to_mesh(me2)
    bm2.free()
    bmesh.ops.delete(bm, geom=sel, context='FACES')
    bm.to_mesh(me)
    bm.free()
    keep.free()
    ob2 = bpy.data.objects.new(name, me2)
    bpy.context.scene.collection.objects.link(ob2)
    ob2.matrix_world = ob.matrix_world.copy()
    return ob2


def delete_faces(ob, mask):
    bm = bmesh.new()
    bm.from_mesh(ob.data)
    bm.faces.ensure_lookup_table()
    bmesh.ops.delete(bm, geom=[bm.faces[i] for i in np.nonzero(mask)[0]], context='FACES')
    bm.to_mesh(ob.data)
    bm.free()


def cut_window(ob, rect, depth=(0.015, 0.9), ny=-0.2):
    """Open a window in a facade piece: delete the faces whose centres lie inside rect (local x0, z0, x1, z1)
    and behind the front plane (local y in depth). Returns the number of faces removed."""
    if not isinstance(ob.data, bpy.types.Mesh):
        return 0
    nr, ce = _face_arrays(ob.data)
    x0, z0, x1, z1 = rect
    m = ((ce[:, 0] > x0) & (ce[:, 0] < x1) & (ce[:, 2] > z0) & (ce[:, 2] < z1)
         & (ce[:, 1] > depth[0]) & (ce[:, 1] < depth[1]) & (nr[:, 1] < ny))
    yl = float(np.median(ce[m, 1])) if m.any() else None
    delete_faces(ob, m)
    return int(m.sum()), yl


def glow_panes(ob, region, name, rule='pale'):
    """Painted lantern panes -> a separate emissive object that casts no shadow. region: local
    (x0, y0, z0, x1, y1, z1). rule 'pale': light, unsaturated texels."""
    nr, ce = _face_arrays(ob.data)
    x0, y0, z0, x1, y1, z1 = region
    inside = ((ce[:, 0] > x0) & (ce[:, 0] < x1) & (ce[:, 1] > y0) & (ce[:, 1] < y1) & (ce[:, 2] > z0) & (ce[:, 2] < z1))
    col = face_colours(ob)
    mx = col.max(1); mn = col.min(1)
    sat = (mx - mn) / np.maximum(mx, 1e-4)
    m = inside & (mx > 0.42) & (sat < 0.35)
    if m.sum() == 0:
        return None
    return split_faces(ob, m, name)


# ------------------------------------------------------------------------------------------------
def room(name, win_S, size_S, wall_hex, light, curtain=None, shelf=True, seed=0):
    """A room behind a window. win_S: (x0, y0, x1, y1, z_front) of the opening in S; size: (extra width,
    depth). The room is a box open at the front with a back wall, sides, floor, ceiling; a shelf with a
    few objects; a curtain edge; one point light near the ceiling (out of sight from the street).
    light: dict(hex, watts) or None. Returns the objects."""
    rng = random.Random(seed)
    x0, y0, x1, y1, zf = win_S
    ew, dep = size_S
    X0, X1 = x0 - ew, x1 + ew
    Y0, Y1 = y0 - 1.0, y1 + 0.7
    Z0, Z1 = zf + 0.05, zf + dep
    obs = []
    wm = mat_plaster(name + '_wall', wall_hex, stain='#8A7A66', scale=2.0)
    fm = mat_simple(name + '_floor', '#4A3628', 0.7)
    obs.append(quad(name + '_back', [(X0, Y0, Z1), (X1, Y0, Z1), (X1, Y1, Z1), (X0, Y1, Z1)], wm))
    obs.append(quad(name + '_l', [(X0, Y0, Z0), (X0, Y0, Z1), (X0, Y1, Z1), (X0, Y1, Z0)], wm))
    obs.append(quad(name + '_r', [(X1, Y0, Z1), (X1, Y0, Z0), (X1, Y1, Z0), (X1, Y1, Z1)], wm))
    obs.append(quad(name + '_floor', [(X0, Y0, Z0), (X1, Y0, Z0), (X1, Y0, Z1), (X0, Y0, Z1)], fm))
    obs.append(quad(name + '_ceil', [(X0, Y1, Z1), (X1, Y1, Z1), (X1, Y1, Z0), (X0, Y1, Z0)], wm))
    # a front wall around the opening from inside (so the room is closed to light leaks)
    obs.append(quad(name + '_fl', [(X0, Y0, Z0), (x0, Y0, Z0), (x0, Y1, Z0), (X0, Y1, Z0)], wm))
    obs.append(quad(name + '_fr', [(x1, Y0, Z0), (X1, Y0, Z0), (X1, Y1, Z0), (x1, Y1, Z0)], wm))
    if shelf:
        sh_m = mat_simple(name + '_shelf', '#5A3E2A', 0.6)
        sy = y0 + rng.uniform(0.2, 0.6)
        sx = rng.uniform(X0 + 0.3, X1 - 1.2)
        obs.append(box(name + '_shelf', (sx + 0.5, sy, Z1 - 0.15), (1.0, 0.04, 0.25), sh_m))
        for k in range(rng.randint(3, 6)):
            c = rng.choice(['#C9B79A', '#7A2E22', '#2F4A5A', '#D8CFC0', '#8B6B3A'])
            w = rng.uniform(0.06, 0.16)
            h = rng.uniform(0.1, 0.3)
            obs.append(box(name + '_obj%d' % k, (sx + 0.1 + k * 0.17, sy + 0.02 + h / 2, Z1 - 0.15), (w, h, 0.12),
                           mat_simple(name + '_o%d' % k, c, 0.6)))
        # a picture frame on the back wall
        obs.append(box(name + '_frame', (rng.uniform(X0 + 0.5, X1 - 0.5), y1 + 0.2, Z1 - 0.02), (0.4, 0.5, 0.03),
                       mat_simple(name + '_fr', rng.choice(['#3A2A1E', '#6B5A3A']), 0.5)))
    if curtain:
        side, frac, hexc = curtain
        cm = bpy.data.materials.new(name + '_curt')
        nt, out = _nodes(cm)
        tl = nt.nodes.new('ShaderNodeBsdfTranslucent')
        tl.inputs['Color'].default_value = (*srgb(hexc), 1)
        df = nt.nodes.new('ShaderNodeBsdfDiffuse')
        df.inputs['Color'].default_value = (*srgb(hexc), 1)
        mx = nt.nodes.new('ShaderNodeMixShader')
        mx.inputs['Fac'].default_value = 0.5
        nt.links.new(df.outputs[0], mx.inputs[1])
        nt.links.new(tl.outputs[0], mx.inputs[2])
        nt.links.new(mx.outputs[0], out.inputs['Surface'])
        w = (x1 - x0) * frac
        cx0, cx1 = (x0 - 0.1, x0 + w) if side == 'l' else (x1 - w, x1 + 0.1)
        cz = zf + 0.18
        # a folded curtain: a zig-zag strip
        n = 9
        verts = []
        for i in range(n + 1):
            x = cx0 + (cx1 - cx0) * i / n
            z = cz + (0.05 if i % 2 else 0.0)
            verts += [S2B((x, y0 - 0.1, z)), S2B((x, y1 + 0.1, z))]
        faces = [(2 * i, 2 * i + 2, 2 * i + 3, 2 * i + 1) for i in range(n)]
        me = bpy.data.meshes.new(name + '_curtain')
        me.from_pydata([tuple(v) for v in verts], [], faces)
        ob = bpy.data.objects.new(name + '_curtain', me)
        bpy.context.scene.collection.objects.link(ob)
        me.materials.append(cm)
        obs.append(ob)
    if light:
        ld = bpy.data.lights.new(name + '_lamp', 'POINT')
        ld.energy = light['watts']
        ld.color = srgb(light['hex'])
        ld.shadow_soft_size = light.get('radius', 0.15)
        lo = bpy.data.objects.new(name + '_lamp', ld)
        bpy.context.scene.collection.objects.link(lo)
        lx = light.get('x', (X0 + X1) / 2 + rng.uniform(-0.25, 0.25))
        lo.location = S2B((lx, Y1 - 0.2, Z0 + dep * light.get('zfrac', 0.55)))
        obs.append(lo)
    return obs


def terrain(name, mat, x=(-160, 160), z=(4.0, 400.0), height=None, nx=64, nz=60, seed=3):
    rng = np.random.default_rng(seed)
    xs = np.linspace(*x, nx + 1)
    zs = z[0] + (z[1] - z[0]) * np.linspace(0, 1, nz + 1) ** 2.2
    ph = rng.uniform(0, 6.28, 6)
    verts = []
    for zz in zs:
        for xx in xs:
            yy = height(xx, zz) + 0.6 * math.sin(xx * 0.05 + ph[0]) * min(1, zz / 30) + 1.5 * math.sin(xx * 0.013 + zz * 0.02 + ph[1]) * min(1, zz / 60)
            verts.append(S2B((xx, yy, zz)))
    faces = []
    for j in range(nz):
        for i in range(nx):
            a = j * (nx + 1) + i
            faces.append((a, a + 1, a + nx + 2, a + nx + 1))
    me = bpy.data.meshes.new(name)
    me.from_pydata([tuple(v) for v in verts], [], faces)
    me.shade_smooth()
    ob = bpy.data.objects.new(name, me)
    bpy.context.scene.collection.objects.link(ob)
    me.materials.append(mat)
    return ob


def leaves(name, n, xr, zr, y=0.012, seed=5, size=(0.07, 0.14)):
    """Fallen plane leaves: small irregular cards lying on the cobbles."""
    rng = random.Random(seed)
    m = bpy.data.materials.new(name)
    nt, out = _nodes(m)
    bs = nt.nodes.new('ShaderNodeBsdfPrincipled')
    oi = nt.nodes.new('ShaderNodeObjectInfo')
    ramp = nt.nodes.new('ShaderNodeValToRGB')
    ramp.color_ramp.elements[0].color = (*srgb('#8A5A26'), 1)
    ramp.color_ramp.elements[1].color = (*srgb('#D69A3A'), 1)
    e = ramp.color_ramp.elements.new(0.5)
    e.color = (*srgb('#8E5A26'), 1)
    nt.links.new(oi.outputs['Random'], ramp.inputs['Fac'])
    nt.links.new(ramp.outputs['Color'], bs.inputs['Base Color'])
    bs.inputs['Roughness'].default_value = 0.75
    nt.links.new(bs.outputs[0], out.inputs['Surface'])
    bm = bmesh.new()
    for i in range(n):
        cx, cz = rng.uniform(*xr), rng.uniform(*zr)
        s = rng.uniform(*size)
        a = rng.uniform(0, 6.28)
        k = 5
        pts = []
        for j in range(k):
            t = a + j * 6.283 / k
            r = s * (0.55 + 0.45 * rng.random())
            pts.append(bm.verts.new(S2B((cx + r * math.cos(t), y + rng.uniform(0, 0.02), cz + r * 0.8 * math.sin(t)))))
        bm.faces.new(pts)
    me = bpy.data.meshes.new(name)
    bm.to_mesh(me)
    bm.free()
    ob = bpy.data.objects.new(name, me)
    bpy.context.scene.collection.objects.link(ob)
    me.materials.append(m)
    return ob


def puddle(name, c, r, mat, seed=0, n=24):
    """A shallow puddle: an irregular flat ellipse 4 mm above the cobbles."""
    rng = random.Random(seed)
    bm = bmesh.new()
    vs = []
    for i in range(n):
        t = i / n * 2 * math.pi
        k = 0.75 + 0.25 * math.sin(3 * t + rng.uniform(0, 6)) + rng.uniform(-0.08, 0.08)
        vs.append(bm.verts.new(S2B((c[0] + r[0] * k * math.cos(t), 0.004, c[1] + r[1] * k * math.sin(t)))))
    bm.faces.new(vs)
    me = bpy.data.meshes.new(name)
    bm.to_mesh(me)
    bm.free()
    ob = bpy.data.objects.new(name, me)
    bpy.context.scene.collection.objects.link(ob)
    me.materials.append(mat)
    return ob


def smoke(name, top_S, height=7.0, drift=1.6, width0=0.25, width1=1.3, density=0.9, hexc='#9A9AA2', seed=1):
    """A thin chimney plume: a volume box whose density is a bending, widening, noisy column."""
    me = bpy.data.meshes.new(name)
    bm = bmesh.new()
    bmesh.ops.create_cube(bm, size=1.0)
    bm.to_mesh(me)
    bm.free()
    ob = bpy.data.objects.new(name, me)
    bpy.context.scene.collection.objects.link(ob)
    w = max(width1 * 4.0, drift + width1 * 3.2)
    ob.scale = (w, w * 0.6, height)
    ob.location = S2B((top_S[0] + drift / 2, top_S[1] + height / 2, top_S[2]))
    m = bpy.data.materials.new(name)
    nt, out = _nodes(m)
    tc = nt.nodes.new('ShaderNodeTexCoord')
    sep = nt.nodes.new('ShaderNodeSeparateXYZ')
    nt.links.new(tc.outputs['Object'], sep.inputs[0])      # object space: -0.5 .. 0.5 on each axis
    def math_node(op, a=None, b=None):
        n = nt.nodes.new('ShaderNodeMath')
        n.operation = op
        for i, v in enumerate((a, b)):
            if v is None:
                continue
            if isinstance(v, (int, float)):
                n.inputs[i].default_value = v
            else:
                nt.links.new(v, n.inputs[i])
        return n.outputs[0]
    t = math_node('ADD', sep.outputs['Z'], 0.5)                            # 0 at the chimney, 1 at the top
    # axis x (in object units of the box width): starts at the left edge, bends right as it rises
    x0 = -0.5 + (width1 * 1.2) / w
    axis = math_node('ADD', math_node('MULTIPLY', math_node('POWER', t, 1.6), drift / w), x0)
    dx = math_node('MULTIPLY', math_node('SUBTRACT', sep.outputs['X'], axis), w)
    dy = math_node('MULTIPLY', sep.outputs['Y'], w * 0.6)
    r2 = math_node('ADD', math_node('MULTIPLY', dx, dx), math_node('MULTIPLY', dy, dy))
    width = math_node('ADD', math_node('MULTIPLY', t, width1 - width0), width0)
    q = math_node('DIVIDE', r2, math_node('MULTIPLY', width, width))
    core = math_node('EXPONENT', math_node('MULTIPLY', q, -1.0))
    fade = math_node('SUBTRACT', 1.0, math_node('POWER', t, 0.9))
    nz = nt.nodes.new('ShaderNodeTexNoise')
    nz.inputs['Scale'].default_value = 3.0
    nz.inputs['Detail'].default_value = 4.0
    nz.inputs['Roughness'].default_value = 0.6
    nt.links.new(tc.outputs['Object'], nz.inputs['Vector'])
    nzm = math_node('POWER', math_node('MULTIPLY', nz.outputs['Fac'], 1.7), 1.3)
    dens = math_node('MULTIPLY', math_node('MULTIPLY', math_node('MULTIPLY', core, fade), nzm), density)
    pv = nt.nodes.new('ShaderNodeVolumePrincipled')
    pv.inputs['Color'].default_value = (*srgb(hexc), 1)
    pv.inputs['Anisotropy'].default_value = 0.3
    nt.links.new(dens, pv.inputs['Density'])
    nt.links.new(pv.outputs[0], out.inputs['Volume'])
    me.materials.append(m)
    ob.visible_shadow = False
    return ob


def ridge(name, fy, z, mat, x=(-900, 900), n=180):
    verts, faces = [], []
    for i in range(n + 1):
        xx = x[0] + (x[1] - x[0]) * i / n
        verts += [tuple(S2B((xx, -20.0, z))), tuple(S2B((xx, fy(xx), z)))]
    for i in range(n):
        faces.append((2 * i, 2 * i + 2, 2 * i + 3, 2 * i + 1))
    me = bpy.data.meshes.new(name)
    me.from_pydata(verts, [], faces)
    ob = bpy.data.objects.new(name, me)
    bpy.context.scene.collection.objects.link(ob)
    me.materials.append(mat)
    return ob


def produce(name, cS, size, hexc, seed=0, r=0.045):
    """A crate's top layer of fruit: small spheres, slightly varied."""
    rng = random.Random(seed)
    bm = bmesh.new()
    nx, nz = int(size[0] / (2 * r)), int(size[1] / (2 * r))
    for i in range(nx):
        for j in range(nz):
            rr = r * rng.uniform(0.85, 1.1)
            m = Matrix.Translation(S2B((cS[0] - size[0] / 2 + (i + 0.5) * size[0] / nx + rng.uniform(-0.01, 0.01),
                                        cS[1] + rr * 0.8, cS[2] - size[1] / 2 + (j + 0.5) * size[1] / nz)))
            bmesh.ops.create_uvsphere(bm, u_segments=8, v_segments=6, radius=rr, matrix=m)
    me = bpy.data.meshes.new(name)
    bm.to_mesh(me)
    bm.free()
    me.shade_smooth()
    ob = bpy.data.objects.new(name, me)
    bpy.context.scene.collection.objects.link(ob)
    me.materials.append(mat_simple(name, hexc, 0.45))
    return ob


def far_windows(ob, name, seed=0, share=0.15, cell=0.9):
    """Light a few windows of a far piece: faces that look at the camera and whose texel is dark (an empty
    painted window), grouped in cells of about a window's size; a share of the cells is lit warm, one in
    twelve with a television's blue."""
    me = ob.data
    nr, ce = _face_arrays(me)
    R = ob.matrix_world.to_3x3().normalized()
    nw = np.asarray([R @ Vector(v) for v in nr])
    col = face_colours(ob)
    val = col.max(1)
    cand = (nw[:, 1] < -0.6) & (val < 0.16)
    if not cand.any():
        return None
    sc = np.asarray(ob.matrix_world.to_scale())
    keys = np.floor(ce[:, [0, 2]] * sc[[0, 2]] / cell).astype(np.int64)
    rng = random.Random(seed)
    lit = {}
    sel = np.zeros(len(ce), bool)
    tv = np.zeros(len(ce), bool)
    for i in np.nonzero(cand)[0]:
        k = (int(keys[i, 0]), int(keys[i, 1]))
        if k not in lit:
            r = rng.random()
            lit[k] = 0 if r > share else (2 if r < share / 12 else 1)
        if lit[k]:
            sel[i] = True
            tv[i] = lit[k] == 2
    if not sel.any():
        return None
    o = split_faces(ob, sel, name)
    o.data.materials.clear()
    o.data.materials.append(mat_emit(name + '_warm', '#FFB45E', 260.0))
    o.data.materials.append(mat_emit(name + '_tv', '#7FA6FF', 160.0))
    # faces of o are in the same order as the selected ones
    idx = np.nonzero(sel)[0]
    mi = np.where(tv[idx], 1, 0).astype(np.int32)
    o.data.polygons.foreach_set('material_index', mi)
    o.visible_shadow = False
    return o
