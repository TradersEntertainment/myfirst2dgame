"""Build KF1 ("Saatli, 05:17, dedenin feneri") in Blender from scene.json and the exported .glb files,
render one camera to a linear multilayer EXR, then grade it (post.py) to the displayed JPEG.

    /opt/sunturn/venv/bin/python pipeline/previz/kf1/build_kf1.py --camera A --res 960 540 --samples 32 \
        --out previews/kf1/pass_01_A.jpg [--exr /tmp/sunturn-kf1/render/x.exr] [--crop name] [--blend f.blend]

No generator code runs here: every asset comes from its .glb (staging root first, then
Sunturn/SourceAssets/meshes); a placement whose file is missing is drawn as its block-out boxes
(and reported). Units (calibrated in this Blender): sun strength = lux, point power = 4 pi cd,
emission strength = nits; the displayed value is set by post.py (exposure, tone curve, grade).

Unreal parity notes: the point lights carry Unreal's inverse-square falloff with the attenuation
radius window (1 - (d/R)^4)^2 as a light node; the fog is the exponential height fog evaluated
from the depth pass in post.py; the lantern's small halo is a local volume (no sphere: density
falls off smoothly and is shadowed by the bracket).
"""
import argparse
import json
import math
import os
import random
import sys
import time

import bpy
import numpy as np
from mathutils import Euler, Matrix, Vector

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)


def srgb(h):
    h = h.lstrip('#')
    c = [int(h[i:i + 2], 16) / 255.0 for i in (0, 2, 4)]
    return tuple(x / 12.92 if x <= 0.04045 else ((x + 0.055) / 1.055) ** 2.4 for x in c)


def S2B(p):
    return Vector((p[0], p[2], p[1]))


# ---------------------------------------------------------------------------------------------
def find_asset(scene, aid):
    for root in scene['asset_roots']:
        r = root if os.path.isabs(root) else os.path.normpath(os.path.join(HERE, root))
        set_name = aid.split('_', 1)[0]
        p = os.path.join(r, set_name, aid + '.glb')
        if os.path.exists(p):
            return p
    return None


_IMPORTED = {}


def import_glb(path):
    """Import once; later placements of the same file are linked duplicates."""
    if path in _IMPORTED:
        src = _IMPORTED[path]
        ob = src.copy()
        bpy.context.scene.collection.objects.link(ob)
        return ob
    before = set(bpy.data.objects)
    bpy.ops.import_scene.gltf(filepath=path)
    new = [o for o in bpy.data.objects if o not in before]
    meshes = [o for o in new if o.type == 'MESH']
    for o in new:
        if o.type != 'MESH':
            bpy.data.objects.remove(o, do_unlink=True)
    ob = meshes[0]
    ob.parent = None
    ob.matrix_world = Matrix.Identity(4)
    _IMPORTED[path] = ob
    return ob


def resolve(pl, by_name):
    """A placement with 'parent' is given in the parent's frame: local [x, y, z] (S) rotated by the
    parent's yaw, its own yaw added."""
    if 'parent' not in pl:
        return pl
    par = by_name[pl['parent']]
    a = math.radians(par.get('yaw', 0.0))
    lx, ly, lz = pl['local']
    # S yaw: +theta turns the front (-Z) toward +X: x' = x cos + z sin ... (about +Y, left-handed S)
    wx = par['pos'][0] + lx * math.cos(a) - lz * math.sin(a)
    wz = par['pos'][2] + lx * math.sin(a) + lz * math.cos(a)
    out = dict(pl)
    out['pos'] = [wx, par['pos'][1] + ly, wz]
    out['yaw'] = par.get('yaw', 0.0) + pl.get('yaw', 0.0)
    return out


def place(ob, pl):
    yaw = math.radians(pl.get('yaw', 0.0))
    roll = math.radians(pl.get('roll', 0.0))
    pitch = math.radians(pl.get('pitch', 0.0))
    s = pl.get('scale', 1.0)
    s = (s, s, s) if isinstance(s, (int, float)) else (s[0], s[2], s[1])
    # S: yaw about +Y (B +Z), roll about +Z into the screen (B +Y): clockwise as seen from the camera
    R = (Matrix.Rotation(yaw, 4, 'Z') @ Matrix.Rotation(pitch, 4, 'X') @ Matrix.Rotation(roll, 4, 'Y'))
    ob.matrix_world = Matrix.Translation(S2B(pl['pos'])) @ R @ Matrix.Diagonal((*s, 1.0))


def block_mat(hexc):
    name = 'block_' + hexc
    m = bpy.data.materials.get(name)
    if m is None:
        m = bpy.data.materials.new(name)
        bs = m.node_tree.nodes['Principled BSDF']
        bs.inputs['Base Color'].default_value = (*srgb(hexc), 1.0)
        bs.inputs['Roughness'].default_value = 0.85
    return m


def add_block(name, b):
    cx, cy, cz, w, h, d, col = b
    me = bpy.data.meshes.new(name)
    import bmesh
    bm = bmesh.new()
    bmesh.ops.create_cube(bm, size=1.0)
    bmesh.ops.scale(bm, vec=Vector((w, d, h)), verts=bm.verts)
    bm.to_mesh(me)
    bm.free()
    ob = bpy.data.objects.new(name, me)
    bpy.context.scene.collection.objects.link(ob)
    ob.location = S2B((cx, cy, cz))
    me.materials.append(block_mat(col))
    return ob


def override_materials(ob, pl):
    """Runtime material parameters the game sets: hour band of the glass slot, emit_* strengths."""
    for slot in ob.material_slots:
        m = slot.material
        if m is None:
            continue
        base = m.name.split('.')[0]
        if base.startswith('glass') and 'glass' in pl:
            g = pl['glass']
            m = m.copy()
            slot.material = m
            bs = next(n for n in m.node_tree.nodes if n.bl_idname == 'ShaderNodeBsdfPrincipled')
            bs.inputs['Emission Color'].default_value = (*srgb(g['color']), 1.0)
            bs.inputs['Emission Strength'].default_value = g['nits']
            if bs.inputs['Base Color'].is_linked:      # a patterned pane (steam, grime): emission follows it
                tex = bs.inputs['Base Color'].links[0].from_node
                mix = m.node_tree.nodes.new('ShaderNodeMix')
                mix.data_type = 'RGBA'
                mix.blend_type = 'MULTIPLY'
                mix.inputs['Factor'].default_value = 1.0
                m.node_tree.links.new(tex.outputs['Color'], mix.inputs['A'])
                mix.inputs['B'].default_value = (*srgb(g['color']), 1.0)
                m.node_tree.links.new(mix.outputs['Result'], bs.inputs['Emission Color'])
        if base.startswith('emit') and base in pl.get('emit', {}):
            e = pl['emit'][base]
            m = m.copy()
            slot.material = m
            bs = next(n for n in m.node_tree.nodes if n.bl_idname == 'ShaderNodeBsdfPrincipled')
            bs.inputs['Emission Strength'].default_value = e['nits']
            if e.get('color'):
                # the emissive texture keeps its pattern; tint it toward the runtime colour
                tex = bs.inputs['Emission Color'].links[0].from_node if bs.inputs['Emission Color'].is_linked else None
                if tex is None:
                    bs.inputs['Emission Color'].default_value = (*srgb(e['color']), 1.0)
                else:
                    mix = m.node_tree.nodes.new('ShaderNodeMix')
                    mix.data_type = 'RGBA'
                    mix.blend_type = 'MULTIPLY'
                    mix.inputs['Factor'].default_value = 1.0
                    m.node_tree.links.new(tex.outputs['Color'], mix.inputs['A'])
                    mix.inputs['B'].default_value = (*[min(1.0, c * 1.6) for c in srgb(e['color'])], 1.0)
                    m.node_tree.links.new(mix.outputs['Result'], bs.inputs['Emission Color'])
        # glass in the previz: transparent + the runtime band emission (pattern from its base colour),
        # no diffuse: a pane lit from 4 cm by its own flame must not turn into a white lamp
        if base.startswith('glass'):
            g = pl.get('glass')
            m = slot.material
            nt = m.node_tree
            bs = next(n for n in nt.nodes if n.bl_idname == 'ShaderNodeBsdfPrincipled')
            out = next(n for n in nt.nodes if n.bl_idname == 'ShaderNodeOutputMaterial')
            tr = nt.nodes.new('ShaderNodeBsdfTransparent')
            gl = nt.nodes.new('ShaderNodeBsdfGlossy')
            gl.inputs['Roughness'].default_value = 0.08
            fr = nt.nodes.new('ShaderNodeLayerWeight')
            fr.inputs['Blend'].default_value = 0.08
            mx = nt.nodes.new('ShaderNodeMixShader')
            nt.links.new(fr.outputs['Fresnel'], mx.inputs['Fac'])
            nt.links.new(tr.outputs[0], mx.inputs[1])
            nt.links.new(gl.outputs[0], mx.inputs[2])
            sh = mx.outputs[0]
            if g:
                em = nt.nodes.new('ShaderNodeEmission')
                col = bs.inputs['Emission Color']
                if col.is_linked:
                    nt.links.new(col.links[0].from_socket, em.inputs['Color'])
                else:
                    em.inputs['Color'].default_value = col.default_value
                em.inputs['Strength'].default_value = g['nits']
                ad = nt.nodes.new('ShaderNodeAddShader')
                nt.links.new(sh, ad.inputs[0])
                nt.links.new(em.outputs[0], ad.inputs[1])
                sh = ad.outputs[0]
            nt.links.new(sh, out.inputs['Surface'])


# ---------------------------------------------------------------------------------------------
def world(scene, sky, moon):
    w = bpy.data.worlds.new('kf1')
    bpy.context.scene.world = w
    nt = w.node_tree
    nt.nodes.clear()
    out = nt.nodes.new('ShaderNodeOutputWorld')
    tc = nt.nodes.new('ShaderNodeTexCoord')
    sep = nt.nodes.new('ShaderNodeSeparateXYZ')
    nt.links.new(tc.outputs['Generated'], sep.inputs[0])
    vis = sky['visible']
    import post as _post
    zl = _post.srgb_lin(vis['zenith'])
    k = float((_post.display_radiance(vis['zenith'], scene['grade']['exposure']) / np.maximum(zl, 1e-6)).mean()) \
        * sky.get('visible_gain', 1.0)
    # elevation ramp: horizon -> zenith on dir.z; the ash-rose seam low on the right (+x)
    ramp = nt.nodes.new('ShaderNodeValToRGB')
    cr = ramp.color_ramp
    cr.elements[0].position = 0.0
    cr.elements[0].color = (*[c * k for c in srgb(vis['horizon'])], 1)
    cr.elements[1].position = 0.75
    cr.elements[1].color = (*[c * k for c in srgb(vis['zenith'])], 1)
    mz = nt.nodes.new('ShaderNodeMath')
    mz.operation = 'MAXIMUM'
    mz.inputs[1].default_value = 0.0
    nt.links.new(sep.outputs['Z'], mz.inputs[0])
    pw = nt.nodes.new('ShaderNodeMath')
    pw.operation = 'POWER'
    pw.inputs[1].default_value = 1.0
    nt.links.new(mz.outputs[0], pw.inputs[0])
    nt.links.new(pw.outputs[0], ramp.inputs['Fac'])
    # seam factor = smoothstep(0.12, 0, z) * smoothstep(0.1, 0.9, x)
    s1 = nt.nodes.new('ShaderNodeMapRange')
    s1.interpolation_type = 'SMOOTHSTEP'
    s1.inputs['From Min'].default_value = 0.10
    s1.inputs['From Max'].default_value = -0.01
    nt.links.new(sep.outputs['Z'], s1.inputs['Value'])
    s2 = nt.nodes.new('ShaderNodeMapRange')
    s2.interpolation_type = 'SMOOTHSTEP'
    s2.inputs['From Min'].default_value = 0.2
    s2.inputs['From Max'].default_value = 0.95
    nt.links.new(sep.outputs['X'], s2.inputs['Value'])
    sm = nt.nodes.new('ShaderNodeMath')
    sm.operation = 'MULTIPLY'
    nt.links.new(s1.outputs[0], sm.inputs[0])
    nt.links.new(s2.outputs[0], sm.inputs[1])
    mix = nt.nodes.new('ShaderNodeMix')
    mix.data_type = 'RGBA'
    nt.links.new(sm.outputs[0], mix.inputs['Factor'])
    nt.links.new(ramp.outputs['Color'], mix.inputs['A'])
    mix.inputs['B'].default_value = (*[c * k for c in srgb(vis.get('seam', vis['horizon']))], 1)
    if 'seam' not in vis:
        mix.inputs['Factor'].default_value = 0.0
        for l in list(mix.inputs['Factor'].links):
            nt.links.remove(l)
    sky_col = mix.outputs['Result']
    if vis.get('stars'):
        # stars: tiny Voronoi points on the direction sphere, above the horizon, camera rays only
        vo = nt.nodes.new('ShaderNodeTexVoronoi')
        vo.feature = 'F1'
        vo.inputs['Scale'].default_value = 120.0
        vo.inputs['Randomness'].default_value = 1.0
        nt.links.new(tc.outputs['Generated'], vo.inputs['Vector'])
        dm = nt.nodes.new('ShaderNodeMapRange')
        dm.inputs['From Min'].default_value = 0.12
        dm.inputs['From Max'].default_value = 0.0
        nt.links.new(vo.outputs['Distance'], dm.inputs['Value'])
        cm = nt.nodes.new('ShaderNodeMath')
        cm.operation = 'MULTIPLY'
        nt.links.new(dm.outputs['Result'], cm.inputs[0])
        rnd = nt.nodes.new('ShaderNodeSeparateColor')
        nt.links.new(vo.outputs['Color'], rnd.inputs['Color'])
        thr = nt.nodes.new('ShaderNodeMath')
        thr.operation = 'GREATER_THAN'
        thr.inputs[1].default_value = 0.8
        nt.links.new(rnd.outputs['Red'], thr.inputs[0])
        nt.links.new(thr.outputs[0], cm.inputs[1])
        hz = nt.nodes.new('ShaderNodeMapRange')
        hz.inputs['From Min'].default_value = 0.02
        hz.inputs['From Max'].default_value = 0.12
        nt.links.new(sep.outputs['Z'], hz.inputs['Value'])
        c2 = nt.nodes.new('ShaderNodeMath')
        c2.operation = 'MULTIPLY'
        nt.links.new(cm.outputs[0], c2.inputs[0])
        nt.links.new(hz.outputs['Result'], c2.inputs[1])
        c3 = nt.nodes.new('ShaderNodeMath')
        c3.operation = 'MULTIPLY'
        c3.inputs[1].default_value = sky.get('star_nits', 0.25) * k
        nt.links.new(c2.outputs[0], c3.inputs[0])
        add = nt.nodes.new('ShaderNodeMix')
        add.data_type = 'RGBA'
        add.blend_type = 'ADD'
        add.inputs['Factor'].default_value = 1.0
        nt.links.new(sky_col, add.inputs['A'])
        cc = nt.nodes.new('ShaderNodeCombineColor')
        for ch in ('Red', 'Green', 'Blue'):
            nt.links.new(c3.outputs[0], cc.inputs[ch])
        nt.links.new(cc.outputs['Color'], add.inputs['B'])
        sky_col = add.outputs['Result']
    bg_cam = nt.nodes.new('ShaderNodeBackground')
    nt.links.new(sky_col, bg_cam.inputs['Color'])
    bg_cam.inputs['Strength'].default_value = 1.0
    # lighting dome: uniform colour, radiance = lux / pi (horizontal illuminance = lux)
    bg_lit = nt.nodes.new('ShaderNodeBackground')
    bg_lit.inputs['Color'].default_value = (*srgb(sky['color']), 1)
    lum = 0.2126 * srgb(sky['color'])[0] + 0.7152 * srgb(sky['color'])[1] + 0.0722 * srgb(sky['color'])[2]
    bg_lit.inputs['Strength'].default_value = sky['lux'] / math.pi / max(lum, 1e-4)
    lp = nt.nodes.new('ShaderNodeLightPath')
    ms = nt.nodes.new('ShaderNodeMixShader')
    nt.links.new(lp.outputs['Is Camera Ray'], ms.inputs['Fac'])
    nt.links.new(bg_lit.outputs[0], ms.inputs[1])
    nt.links.new(bg_cam.outputs[0], ms.inputs[2])
    nt.links.new(ms.outputs[0], out.inputs['Surface'])


def sun_light(L):
    if L.get('lux', 0) <= 0:
        return None
    ld = bpy.data.lights.new(L['name'], 'SUN')
    ld.energy = L['lux']
    ld.color = srgb(L['color'])
    ld.angle = math.radians(L.get('angle_deg', 0.5))
    ob = bpy.data.objects.new(L['name'], ld)
    bpy.context.scene.collection.objects.link(ob)
    d = S2B(L['toward']).normalized()
    ob.rotation_euler = (-d).to_track_quat('-Z', 'Y').to_euler()
    return ob


def point_light(L, scale=1.0):
    ld = bpy.data.lights.new(L['name'], 'SPOT' if L['type'] == 'spot' else 'POINT')
    if L['type'] == 'spot':
        ld.spot_size = math.radians(L.get('cone_deg', 120))
        ld.spot_blend = 0.6
    ld.energy = 4 * math.pi * L['cd'] * scale
    ld.color = srgb(L['color'])
    ld.shadow_soft_size = L.get('source_radius', 0.02)
    ld.use_shadow = bool(L.get('shadow', True))
    # Unreal's attenuation-radius window on the inverse-square falloff
    ld.use_nodes = True
    nt = ld.node_tree
    em = next(n for n in nt.nodes if n.bl_idname == 'ShaderNodeEmission')
    lp = nt.nodes.new('ShaderNodeLightPath')
    d = nt.nodes.new('ShaderNodeMath')
    d.operation = 'DIVIDE'
    nt.links.new(lp.outputs['Ray Length'], d.inputs[0])
    d.inputs[1].default_value = L['radius']
    p4 = nt.nodes.new('ShaderNodeMath')
    p4.operation = 'POWER'
    p4.inputs[1].default_value = 4.0
    nt.links.new(d.outputs[0], p4.inputs[0])
    om = nt.nodes.new('ShaderNodeMath')
    om.operation = 'SUBTRACT'
    om.inputs[0].default_value = 1.0
    om.use_clamp = True
    nt.links.new(p4.outputs[0], om.inputs[1])
    sq = nt.nodes.new('ShaderNodeMath')
    sq.operation = 'MULTIPLY'
    nt.links.new(om.outputs[0], sq.inputs[0])
    nt.links.new(om.outputs[0], sq.inputs[1])
    nt.links.new(sq.outputs[0], em.inputs['Strength'])
    ob = bpy.data.objects.new(L['name'], ld)
    bpy.context.scene.collection.objects.link(ob)
    ob.location = S2B(L['pos'])
    if L['type'] == 'spot':
        d = S2B(L['direction']).normalized()
        ob.rotation_euler = d.to_track_quat('-Z', 'Y').to_euler()
    return ob


def lantern_halo(scene):
    """A small local volume around grandfather's flame: density falls off smoothly from the flame
    (no edge, no sphere); radius of the visible halo <= 0.6 m."""
    at = scene['atmosphere']['volumetric']
    c = S2B(scene['lights'][3]['pos'])
    me = bpy.data.meshes.new('halo')
    import bmesh
    bm = bmesh.new()
    bmesh.ops.create_cube(bm, size=2.2)
    bm.to_mesh(me)
    bm.free()
    ob = bpy.data.objects.new('halo', me)
    bpy.context.scene.collection.objects.link(ob)
    ob.location = c
    m = bpy.data.materials.new('halo')
    nt = m.node_tree
    nt.nodes.clear()
    out = nt.nodes.new('ShaderNodeOutputMaterial')
    vs = nt.nodes.new('ShaderNodeVolumeScatter')
    vs.inputs['Color'].default_value = (*srgb(at['albedo']), 1)
    vs.inputs['Anisotropy'].default_value = at['forward_scattering']
    tc = nt.nodes.new('ShaderNodeTexCoord')
    ln = nt.nodes.new('ShaderNodeVectorMath')
    ln.operation = 'LENGTH'
    nt.links.new(tc.outputs['Object'], ln.inputs[0])
    mr = nt.nodes.new('ShaderNodeMapRange')
    mr.interpolation_type = 'SMOOTHSTEP'
    mr.inputs['From Min'].default_value = 1.05
    mr.inputs['From Max'].default_value = 0.0
    mr.inputs['To Min'].default_value = 0.0
    mr.inputs['To Max'].default_value = at.get('halo_density', 0.06)
    nt.links.new(ln.outputs['Value'], mr.inputs['Value'])
    nt.links.new(mr.outputs['Result'], vs.inputs['Density'])
    nt.links.new(vs.outputs[0], out.inputs['Volume'])
    me.materials.append(m)
    ob.visible_shadow = False
    return ob


def motes(scene):
    M = scene['motes']
    rng = random.Random(M['seed'])
    c = Vector(M['center'])
    att = [Vector(a) for a in M['attractors']]
    mat = bpy.data.materials.new('mote')
    nt = mat.node_tree
    nt.nodes.clear()
    out = nt.nodes.new('ShaderNodeOutputMaterial')
    em = nt.nodes.new('ShaderNodeEmission')
    em.inputs['Color'].default_value = (*srgb('#FFD08A'), 1)
    oi = nt.nodes.new('ShaderNodeObjectInfo')
    mul = nt.nodes.new('ShaderNodeMath')
    mul.operation = 'MULTIPLY'
    nt.links.new(oi.outputs['Random'], mul.inputs[0])
    mul.inputs[1].default_value = M.get('nits', 6.0)
    add = nt.nodes.new('ShaderNodeMath')
    add.operation = 'ADD'
    nt.links.new(mul.outputs[0], add.inputs[0])
    add.inputs[1].default_value = M.get('nits', 6.0) * 0.25
    nt.links.new(add.outputs[0], em.inputs['Strength'])
    tr = nt.nodes.new('ShaderNodeBsdfTransparent')
    ad = nt.nodes.new('ShaderNodeAddShader')
    nt.links.new(tr.outputs[0], ad.inputs[0])
    nt.links.new(em.outputs[0], ad.inputs[1])
    nt.links.new(ad.outputs[0], out.inputs['Surface'])          # light only adds: a speck never darkens the wall
    obs = []
    n = 0
    tries = 0
    while n < M['count'] and tries < 5000:
        tries += 1
        a = att[rng.randrange(len(att))] if rng.random() < 0.55 else c
        p = a + Vector((rng.gauss(0, 0.32), rng.gauss(0, 0.28), rng.gauss(0, 0.18)))
        d = (p - c).length
        if d > M['reach'] or p[2] > 1.07 or p[1] < 0.1:
            continue
        if rng.random() > (1 - d / M['reach']) ** 0.7:     # thinning to nothing at the reach
            continue
        r = rng.uniform(*M['size_m']) / 2
        bpy.ops.mesh.primitive_ico_sphere_add(subdivisions=1, radius=r, location=S2B(p))
        o = bpy.context.object
        o.scale = (1.0, 0.35, 1.0)          # a flake, not a ball
        o.rotation_euler = (rng.random() * 3, rng.random() * 3, rng.random() * 3)
        o.data.materials.append(mat)
        o.visible_shadow = False
        o.visible_diffuse = False
        o.visible_glossy = False
        obs.append(o)
        n += 1
    return obs


def far_layer(scene):
    """Previz-only far layer: hills ridge (east, screen right), the sea (west, left), the lower town."""
    F = scene.get('far')
    if not F:
        return
    import bmesh
    rng = random.Random(F['hills']['seed'])

    def mat(name, hexc, rough=0.9):
        m = bpy.data.materials.new(name)
        bs = m.node_tree.nodes['Principled BSDF']
        bs.inputs['Base Color'].default_value = (*srgb(hexc), 1)
        bs.inputs['Roughness'].default_value = rough
        return m
    h = F['hills']
    x0, x1 = h['x']
    n = 60
    verts, faces = [], []
    ph = [rng.random() * 6.28 for _ in range(4)]
    for i in range(n + 1):
        x = x0 + (x1 - x0) * i / n
        t = i / n
        y = h['height'][0] + (h['height'][1] - h['height'][0]) * (0.5 + 0.5 * math.sin(t * 3.1 + ph[0])) \
            + 14 * math.sin(t * 7 + ph[1]) + 4 * math.sin(t * 19 + ph[2])
        verts += [(x, h['z'], -60.0), (x, h['z'], y)]
    for i in range(n):
        a = 2 * i
        faces.append((a, a + 2, a + 3, a + 1))
    me = bpy.data.meshes.new('hills')
    me.from_pydata(verts, [], faces)
    ob = bpy.data.objects.new('hills', me)
    bpy.context.scene.collection.objects.link(ob)
    me.materials.append(mat('hills', h['color']))
    s_ = F['sea']
    me = bpy.data.meshes.new('sea')
    me.from_pydata([(s_['x'][0], s_['z'][0], s_['y']), (s_['x'][1], s_['z'][0], s_['y']),
                    (s_['x'][1], s_['z'][1], s_['y']), (s_['x'][0], s_['z'][1], s_['y'])], [], [(0, 1, 2, 3)])
    ob = bpy.data.objects.new('sea', me)
    bpy.context.scene.collection.objects.link(ob)
    me.materials.append(mat('sea', s_['color'], 0.15))
    t = F['lower_town']
    r2 = random.Random(t['seed'])
    m = mat('lower_town', t['color'])
    for i in range(t['count']):
        x = r2.uniform(*t['x'])
        z = r2.uniform(*t['z'])
        y = r2.uniform(*t['y'])
        bpy.ops.mesh.primitive_cube_add(size=1.0, location=(x, z, y))
        o = bpy.context.object
        o.scale = (r2.uniform(3, 7), r2.uniform(3, 6), r2.uniform(3, 6))
        o.data.materials.append(m)


def camera(scene, key, res):
    C = scene['cameras'][key]
    cam = bpy.data.cameras.new('cam_' + key)
    ob = bpy.data.objects.new('cam_' + key, cam)
    bpy.context.scene.collection.objects.link(ob)
    pos, at = S2B(C['pos']), S2B(C['look_at'])
    ob.location = pos
    ob.rotation_euler = (at - pos).to_track_quat('-Z', 'Y').to_euler()
    cam.sensor_fit = 'HORIZONTAL'
    cam.sensor_width = C['sensor_width_mm']
    ar = C['aspect'][0] / C['aspect'][1]
    tan_h = ar * math.tan(math.radians(C['vfov_deg']) / 2)       # the full 16:9 frame's horizontal FOV
    cam.lens = (C['sensor_width_mm'] / 2) / tan_h
    cam.dof.use_dof = True
    cam.dof.aperture_fstop = C['fstop']
    cam.dof.focus_distance = C['focus_m']
    cam.clip_start = 0.5
    cam.clip_end = 20000
    bpy.context.scene.camera = ob
    return ob


# ---------------------------------------------------------------------------------------------
def build(scene, args):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    sc = bpy.context.scene
    missing, used = [], []
    by_name = {p['name']: p for p in scene['placements']}
    for pl in scene['placements']:
        if args.only and pl['name'] not in args.only:
            continue
        if 'cameras' in pl and args.camera not in pl['cameras']:
            continue
        pl = resolve(pl, by_name)
        path = find_asset(scene, pl['asset'])
        if path:
            ob = import_glb(path)
            ob.name = pl['name']
            place(ob, pl)
            override_materials(ob, pl)
            used.append((pl['name'], path))
        else:
            missing.append(pl['name'])
            for i, b in enumerate(pl.get('block', [])):
                add_block('%s_block%d' % (pl['name'], i), b)
    lights = {L['name']: L for L in scene['lights']}
    world(scene, lights['sky'], lights['moon'])
    sun_light(lights['moon'])
    for L in scene['lights']:
        if L['type'] in ('point', 'spot'):
            point_light(L)
    far_layer(scene) if scene.get('far') else None
    if args.volume_halo:
        lantern_halo(scene)
    if not args.no_motes:
        motes(scene)
    camera(scene, args.camera, args.res)
    # render
    sc.render.engine = 'CYCLES'
    sc.cycles.device = 'CPU'
    sc.cycles.samples = args.samples
    sc.cycles.use_adaptive_sampling = True
    sc.cycles.adaptive_threshold = 0.02
    sc.cycles.use_denoising = True
    sc.cycles.denoiser = 'OPENIMAGEDENOISE'
    sc.cycles.max_bounces = 6
    sc.cycles.diffuse_bounces = 3
    sc.cycles.glossy_bounces = 2
    sc.cycles.transmission_bounces = 6
    sc.cycles.volume_bounces = 1
    sc.cycles.transparent_max_bounces = 16
    sc.cycles.sample_clamp_indirect = 1.0
    sc.cycles.volume_step_rate = 4.0
    sc.render.threads_mode = 'FIXED'
    sc.render.threads = 2
    sc.render.resolution_x, sc.render.resolution_y = args.res
    sc.render.resolution_percentage = 100
    C = scene['cameras'][args.camera]
    if C.get('letterbox'):
        # render only the visible 2.39:1 band (the bars are added by post.py)
        h = args.res[1]
        vis = int(round(args.res[0] / C['letterbox']))
        sc.render.use_border = True
        sc.render.use_crop_to_border = False
        m = (h - vis) / 2.0 / h
        sc.render.border_min_x, sc.render.border_max_x = 0.0, 1.0
        sc.render.border_min_y, sc.render.border_max_y = m, 1.0 - m
    if args.crop:
        x0, y0, x1, y1 = args.crop
        sc.render.use_border = True
        sc.render.use_crop_to_border = True
        sc.render.border_min_x, sc.render.border_max_x = x0, x1
        sc.render.border_min_y, sc.render.border_max_y = 1 - y1, 1 - y0
    sc.view_settings.view_transform = 'Standard'
    vl = sc.view_layers[0]
    vl.use_pass_z = True
    vl.use_pass_position = True
    st = sc.render.image_settings
    st.media_type = 'MULTI_LAYER_IMAGE'
    st.file_format = 'OPEN_EXR_MULTILAYER'
    st.exr_codec = 'NONE'
    st.color_depth = '32'
    sc.render.filepath = args.exr
    if args.blend:
        bpy.ops.wm.save_as_mainfile(filepath=args.blend)
    return missing, used


def main():
    argv = sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else sys.argv[1:]
    ap = argparse.ArgumentParser()
    ap.add_argument('--scene', default=os.path.join(HERE, 'scene.json'))
    ap.add_argument('--camera', default='A')
    ap.add_argument('--res', type=int, nargs=2, default=[960, 540])
    ap.add_argument('--samples', type=int, default=32)
    ap.add_argument('--out', required=True)
    ap.add_argument('--exr', default=None)
    ap.add_argument('--crop', type=float, nargs=4, default=None, help='x0 y0 x1 y1 as fractions (y down)')
    ap.add_argument('--only', nargs='*', default=None)
    ap.add_argument('--no-halo', action='store_true', help='(kept for old commands; the halo is in post now)')
    ap.add_argument('--volume-halo', action='store_true', help='also add the Cycles volume halo (noisy below ~256 spp)')
    ap.add_argument('--no-motes', action='store_true')
    ap.add_argument('--blend', default=None)
    ap.add_argument('--norender', action='store_true')
    args = ap.parse_args(argv)
    with open(args.scene) as f:
        scene = json.load(f)
    if args.exr is None:
        args.exr = os.path.join('/tmp/sunturn-kf1/render', os.path.splitext(os.path.basename(args.out))[0] + '.exr')
    os.makedirs(os.path.dirname(args.exr), exist_ok=True)
    t0 = time.time()
    missing, used = build(scene, args)
    print('kf1: %d assets from files, %d drawn as block-out: %s' % (len(used), len(missing), ', '.join(missing)))
    if args.norender:
        return
    bpy.ops.render.render(write_still=True)
    print('kf1: rendered %s in %.0fs' % (args.exr, time.time() - t0))
    import post
    post.grade_file(args.exr, args.out, scene, args.camera, crop=bool(args.crop))
    print('kf1: wrote', args.out)


if __name__ == '__main__':
    main()
