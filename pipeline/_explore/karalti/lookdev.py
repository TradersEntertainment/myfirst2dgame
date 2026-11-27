"""Karaltı look-dev, phase 1 (KARALTI.md §8).

Code-built proxy persons (a joint graph with radii, skinned by Blender's skin modifier), posed by FK.
The living person and its karaltı share one graph and one set of radii; the karaltı differs only by
the pull pose (KARALTI.md §2) and the night cloth (§3). Three materials (§4): kadife, tul, tasvir.

Run (from the repository root), one at a time, niced, two threads:
  nice -n 10 /opt/sunturn/venv/bin/python pipeline/_explore/karalti/lookdev.py --shot materials --hour 20:00 \
      --out previews/character/karalti/p1_materials_2000 [--samples 32] [--scale 1.5] [--tiny]
Shots: materials (living Rahmi + three karaltı materials), pairs (living + karaltı, Rahmi and Cevdet, side view).
Every shot writes <out>.png (rendered), <out>_1x.png (game size), <out>_mask.png and <out>.json (OKLab L numbers).

Blender: +Z up, the street runs along X, the wall behind at +Y, the camera at -Y (scene +Z into the screen = +Y).
A person faces -Y at rest; their left is +X.
"""
import argparse
import json
import math
import os
import sys

import bpy
import numpy as np
from mathutils import Matrix, Vector

# ---------------------------------------------------------------- colours

def srgb_to_lin(c):
    c = np.asarray(c, dtype=float)
    return np.where(c <= 0.04045, c / 12.92, ((c + 0.055) / 1.055) ** 2.4)


def hexlin(h):
    h = h.lstrip('#')
    return tuple(float(x) for x in srgb_to_lin([int(h[i:i + 2], 16) / 255.0 for i in (0, 2, 4)]))


BAND = {
    'lavender': hexlin('#B4A8F0'), 'rose': hexlin('#FFA8B8'), 'honey': hexlin('#FFB347'),
    'green': hexlin('#8AFFC8'), 'white_gold': hexlin('#FFF2B0'),
}
NIGHT_SHEEN = hexlin('#5A6070')

# ---------------------------------------------------------------- persons (rest graph)
# name: (parent, offset at rest (m), skin radius (x, y), label of the segment parent->joint)

def mirror(spec):
    out = {}
    for k, v in spec.items():
        out[k] = v
        if k.endswith('_l'):
            p, o, r, lab = v
            pr = p[:-2] + '_r' if p and p.endswith('_l') else p
            out[k[:-2] + '_r'] = (pr, (-o[0], o[1], o[2]), r, lab)
    return out


RAHMI = mirror({
    'pelvis': (None, (0, 0.0, 0.98), (0.17, 0.15), 'torso'),
    'spine1': ('pelvis', (0, -0.025, 0.13), (0.195, 0.20), 'torso'),
    'spine2': ('spine1', (0, 0.0, 0.13), (0.19, 0.165), 'torso'),
    'chest': ('spine2', (0, 0.015, 0.13), (0.18, 0.13), 'torso'),
    'neck': ('chest', (0, 0.01, 0.11), (0.075, 0.075), 'neck'),
    'head': ('neck', (0, -0.005, 0.115), (0.095, 0.105), 'head'),
    'crown': ('head', (0, 0.0, 0.065), (0.09, 0.095), 'head'),   # flat-ish crown (the cap)
    'jaw': ('head', (0, -0.055, -0.04), (0.06, 0.05), 'head'),
    'shoulder_l': ('chest', (0.19, 0.01, 0.03), (0.07, 0.07), 'torso'),
    'elbow_l': ('shoulder_l', (0, 0, -0.29), (0.058, 0.058), 'uarm'),
    'wrist_l': ('elbow_l', (0, 0, -0.26), (0.042, 0.04), 'farm'),
    'hand_l': ('wrist_l', (0, 0, -0.17), (0.045, 0.022), 'hand'),
    'hip_l': ('pelvis', (0.11, 0.0, -0.06), (0.115, 0.115), 'thigh'),
    'knee_l': ('hip_l', (0, 0, -0.43), (0.066, 0.066), 'thigh'),
    'ankle_l': ('knee_l', (0, 0, -0.42), (0.045, 0.045), 'shin'),
    'toe_l': ('ankle_l', (0, -0.15, -0.035), (0.042, 0.035), 'foot'),
})

CEVDET = mirror({
    'pelvis': (None, (0, 0.0, 1.01), (0.145, 0.12), 'torso'),
    'spine1': ('pelvis', (0, -0.005, 0.135), (0.14, 0.11), 'torso'),
    'spine2': ('spine1', (0, 0.0, 0.135), (0.145, 0.105), 'torso'),
    'chest': ('spine2', (0, 0.01, 0.135), (0.15, 0.10), 'torso'),
    'neck': ('chest', (0, 0.01, 0.115), (0.058, 0.058), 'neck'),
    'head': ('neck', (0, -0.005, 0.12), (0.085, 0.10), 'head'),
    'crown': ('head', (0, 0.01, 0.06), (0.07, 0.08), 'head'),
    'jaw': ('head', (0, -0.05, -0.05), (0.05, 0.045), 'head'),
    'brow': ('head', (0, -0.085, 0.045), (0.06, 0.02), 'head'),   # the glasses pushed up on the forehead
    'shoulder_l': ('chest', (0.175, 0.01, 0.03), (0.055, 0.055), 'torso'),
    'elbow_l': ('shoulder_l', (0, 0, -0.31), (0.045, 0.045), 'uarm'),
    'wrist_l': ('elbow_l', (0, 0, -0.27), (0.034, 0.032), 'farm'),
    'hand_l': ('wrist_l', (0, 0, -0.18), (0.04, 0.02), 'hand'),
    'hip_l': ('pelvis', (0.095, 0.0, -0.06), (0.095, 0.095), 'thigh'),
    'knee_l': ('hip_l', (0, 0, -0.45), (0.056, 0.056), 'thigh'),
    'ankle_l': ('knee_l', (0, 0, -0.44), (0.04, 0.04), 'shin'),
    'toe_l': ('ankle_l', (0, -0.16, -0.035), (0.038, 0.03), 'foot'),
})

# ---------------------------------------------------------------- poses
# joint: ('l', (rx, ry, rz)) local degrees, or ('w', (rx, ry, rz)) world-absolute degrees.
# +rx bends an upward bone forward (toward -Y); for a hanging bone a world rx of -a points it forward-down by a.
# +rz turns the head to its own left (+X).

def ease_rest():
    return {'knee_l': ('l', (-4, 0, 0)), 'knee_r': ('l', (-4, 0, 0)), 'elbow_l': ('l', (-8, 0, 0)),
            'elbow_r': ('l', (-8, 0, 0))}


def rahmi_living():
    p = ease_rest()
    p.update({'spine2': ('l', (3, 0, 0)), 'neck': ('l', (6, 0, 0)), 'shoulder_l': ('w', (-6, 0, 4)),
              'shoulder_r': ('w', (-6, 0, -4)), 'elbow_l': ('w', (-12, 0, 4)), 'elbow_r': ('w', (-12, 0, -4))})
    return p, 0.0


def rahmi_pull(w=1.0):
    """KARALTI.md §6.1: waist 28, chest 10, neck 15, head 22 left, arms kneading nothing; hips back half."""
    s = lambda a: a * w
    p = {
        'spine1': ('l', (s(14), 0, 0)), 'spine2': ('l', (s(14), 0, 0)), 'chest': ('l', (s(10), 0, 0)),
        'neck': ('l', (s(10), 0, s(8))), 'head': ('l', (s(2), 0, s(14))),
        'shoulder_l': ('w', (-4, 0, 10)), 'shoulder_r': ('w', (-4, 0, -10)),
        'elbow_l': ('w', (-58, 0, 40)), 'elbow_r': ('w', (-58, 0, -40)),
        'wrist_l': ('w', (-62, 0, 20)), 'wrist_r': ('w', (-62, 0, -20)),
        'hip_l': ('l', (s(-8), 0, 0)), 'hip_r': ('l', (s(-8), 0, 0)),
        'knee_l': ('l', (s(-16), 0, 0)), 'knee_r': ('l', (s(-16), 0, 0)),
        'ankle_l': ('l', (s(8), 0, 0)), 'ankle_r': ('l', (s(8), 0, 0)),
    }
    return p, 0.04 * w   # hips back: half of a living man's counterweight


def cevdet_living():
    p = ease_rest()
    p.update({'chest': ('l', (8, 0, 0)), 'neck': ('l', (8, 0, 0)), 'shoulder_l': ('w', (-4, 0, 3)),
              'shoulder_r': ('w', (-4, 0, -3))})
    return p, 0.0


def cevdet_pull(w=1.0):
    """KARALTI.md §6.2: upper back 18, neck 10; right hand raised to knock, never knocking; head to the hand."""
    s = lambda a: a * w
    p = ease_rest()
    p.update({
        'spine2': ('l', (s(6), 0, 0)), 'chest': ('l', (s(18), 0, 0)), 'neck': ('l', (s(10), 0, s(-6))),
        'head': ('l', (s(6), 0, s(-10))),
        'shoulder_r': ('w', (-62, 0, -12)), 'elbow_r': ('w', (-172, 0, 0)), 'wrist_r': ('w', (-150, 0, 0)),
        'shoulder_l': ('w', (4, 0, 3)), 'elbow_l': ('w', (-6, 0, -10)), 'wrist_l': ('w', (-6, 0, -14)),
    })
    return p, 0.02 * w


def fk(spec, pose, hips_back=0.0):
    rot, pos = {}, {}
    order = []
    def visit(n):
        if n in pos:
            return
        par = spec[n][0]
        if par:
            visit(par)
        kind, e = pose.get(n, ('l', (0, 0, 0)))
        E = Matrix.Rotation(math.radians(e[2]), 3, 'Z') @ Matrix.Rotation(math.radians(e[1]), 3, 'Y') @ \
            Matrix.Rotation(math.radians(e[0]), 3, 'X')
        off = Vector(spec[n][1])
        if par is None:
            pos[n] = off + Vector((0, hips_back, 0))
            rot[n] = E
        else:
            # the bone parent->n is oriented by the parent's rotation
            pos[n] = pos[par] + rot[par] @ off
            rot[n] = E if kind == 'w' else rot[par] @ E
        order.append(n)
    for n in spec:
        visit(n)
    # world-rotation joints orient their *child* bones: recompute children positions in order
    pos2 = {}
    for n in order:
        par = spec[n][0]
        pos2[n] = pos[n] if par is None else pos2[par] + rot[par] @ Vector(spec[n][1])
    # ground the lowest foot point
    zmin = min(pos2[n].z - spec[n][2][1] for n in pos2 if n.startswith(('toe', 'ankle')))
    for n in pos2:
        pos2[n].z -= zmin
    return pos2


# ---------------------------------------------------------------- mesh building

def link(obj):
    bpy.context.scene.collection.objects.link(obj)
    return obj


SUBSURF_COMP = 1.28   # the skin modifier + subdivision shrinks a blob by ~22 %: radii are given as the true body


def skin_body(name, spec, pos):
    names = list(spec.keys())
    idx = {n: i for i, n in enumerate(names)}
    me = bpy.data.meshes.new(name)
    me.from_pydata([tuple(pos[n]) for n in names],
                   [(idx[spec[n][0]], idx[n]) for n in names if spec[n][0]], [])
    ob = link(bpy.data.objects.new(name, me))
    sk = ob.modifiers.new('skin', 'SKIN')
    sk.use_smooth_shade = True
    for n in names:
        sv = me.skin_vertices[0].data[idx[n]]
        sv.radius = (spec[n][2][0] * SUBSURF_COMP, spec[n][2][1] * SUBSURF_COMP)
        sv.use_root = (spec[n][0] is None)
    sub = ob.modifiers.new('sub', 'SUBSURF')
    sub.levels = 2
    sub.render_levels = 2
    dg = bpy.context.evaluated_depsgraph_get()
    me2 = bpy.data.meshes.new_from_object(ob.evaluated_get(dg))
    bpy.data.objects.remove(ob)
    ob2 = link(bpy.data.objects.new(name, me2))
    for p in me2.polygons:
        p.use_smooth = True
    return ob2


def segments(spec, pos):
    segs = []
    for n, (par, _o, _r, lab) in spec.items():
        if par:
            segs.append((np.array(pos[par]), np.array(pos[n]), lab))
    return segs


def label_points(pts, segs):
    best = np.full(len(pts), 1e9)
    lab = np.empty(len(pts), dtype=object)
    for a, b, l in segs:
        ab = b - a
        t = np.clip(((pts - a) @ ab) / max(ab @ ab, 1e-9), 0, 1)
        d = np.linalg.norm(pts - (a + t[:, None] * ab), axis=1)
        m = d < best
        best[m] = d[m]
        lab[m] = l
    return lab


def mesh_arrays(me):
    co = np.zeros(len(me.vertices) * 3)
    me.vertices.foreach_get('co', co)
    no = np.zeros(len(me.vertices) * 3)
    me.vertices.foreach_get('normal', no)
    return co.reshape(-1, 3), no.reshape(-1, 3)


SHELL = {'head': 0.03, 'neck': 0.03, 'uarm': 0.03, 'farm': 0.03, 'hand': 0.03, 'torso': 0.035,
         'thigh': 0.04, 'shin': 0.04, 'foot': 0.04}


def night_shell(body, spec, pos, extra_chest=0.0):
    me = body.data.copy()
    co, no = mesh_arrays(me)
    lab = label_points(co, segments(spec, pos))
    off = np.array([SHELL[l] for l in lab])
    if extra_chest:
        front = (lab == 'torso') & (co[:, 1] < pos['spine1'].y - 0.05)
        off[front] += extra_chest
    co2 = co + no * off[:, None]
    me.vertices.foreach_set('co', co2.ravel())
    me.update()
    # below the knee the bell is the cloth: drop the shell's shins and feet (no toe pokes through)
    import bmesh
    bm = bmesh.new(); bm.from_mesh(me)
    kz = min(pos['knee_l'].z, pos['knee_r'].z) - 0.05
    bmesh.ops.delete(bm, geom=[v for v in bm.verts if v.co.z < kz], context='VERTS')
    bm.to_mesh(me); bm.free()
    return link(bpy.data.objects.new(body.name + '_shell', me))


def bell(name, pos, hip_half, rng):
    """From just above the knee, a cloth that lets go of the legs and pools on the ground (KARALTI.md §3)."""
    kl, kr = pos['knee_l'], pos['knee_r']
    al, ar = pos['ankle_l'], pos['ankle_r']
    top_c = (kl + kr) / 2
    bot_c = (al + ar) / 2
    z_top = top_c.z + 0.08
    rx_t = abs(kl.x - kr.x) / 2 + 0.085
    ry_t = 0.10
    rx_b, ry_b = 1.15 * hip_half + 0.02, 1.15 * hip_half * 0.85
    N, M = 64, 14
    verts, faces = [], []
    ph = rng.uniform(0, 6.28)
    for j in range(M + 1):
        t = j / M
        z = z_top * (1 - t) + 0.012 * t
        c = top_c * (1 - t) + bot_c * t
        e = t ** 1.6
        rx = rx_t + (rx_b - rx_t) * e
        ry = ry_t + (ry_b - ry_t) * e
        pool = 0.0
        if j == M:
            pool = 0.10
            z = 0.004
        for i in range(N):
            th = 2 * math.pi * i / N
            fold = 1 + (0.05 * math.sin(7 * th + ph) + 0.03 * math.sin(13 * th + 2 * ph)) * (0.3 + t)
            verts.append((c.x + (rx * fold + pool) * math.cos(th), c.y + (ry * fold + pool) * math.sin(th), z))
    for j in range(M):
        for i in range(N):
            a = j * N + i
            b = j * N + (i + 1) % N
            faces.append((a, b, b + N, a + N))
    me = bpy.data.meshes.new(name)
    me.from_pydata(verts, [], faces)
    for p in me.polygons:
        p.use_smooth = True
    ob = link(bpy.data.objects.new(name, me))
    sub = ob.modifiers.new('sub', 'SUBSURF')
    sub.levels = 1
    sub.render_levels = 1
    # the hem's fibres (KARALTI.md §3): short, soft, downwind, never tendrils
    vg = ob.vertex_groups.new(name='hem')
    vg.add([k for k, v in enumerate(verts) if v[2] < 0.09], 1.0, 'REPLACE')
    try:
        ob.modifiers.new('fibres', 'PARTICLE_SYSTEM')
        ps = ob.particle_systems[-1]
        ps.vertex_group_density = 'hem'
        st = ps.settings
        st.type = 'HAIR'
        st.count = 1800
        st.hair_length = 0.045
        st.emit_from = 'FACE'
        st.use_advanced_hair = True
        st.normal_factor = 0.045
        st.factor_random = 0.02
        st.object_align_factor = (0.02, 0.0, 0.0)
        st.root_radius = 1.0
        st.tip_radius = 0.2
        st.radius_scale = 0.0012
        st.display_step = 3
        st.render_step = 3
    except Exception as ex:  # noqa: BLE001
        print('fibres: not made:', ex)
    return ob


def ellipsoid(name, loc, size, mat, rot=None):
    me = bpy.data.meshes.new(name)
    ob = link(bpy.data.objects.new(name, me))
    import bmesh
    bm = bmesh.new()
    bmesh.ops.create_uvsphere(bm, u_segments=24, v_segments=12, radius=1.0)
    bm.to_mesh(me)
    bm.free()
    for p in me.polygons:
        p.use_smooth = True
    ob.location = loc
    ob.scale = size
    if rot is not None:
        ob.rotation_euler = rot
    ob.data.materials.append(mat)
    return ob


def head_cap(name, pos, r, h, mat):
    ax = (pos['crown'] - pos['neck']).normalized()
    loc = pos['crown'] + ax * 0.0
    ob = cylinder(name, tuple(loc), r, h, mat)
    ob.rotation_euler = Vector((0, 0, 1)).rotation_difference(ax).to_euler()
    bev = ob.modifiers.new('b', 'BEVEL'); bev.width = 0.015; bev.segments = 3
    for p in ob.data.polygons:
        p.use_smooth = True
    return ob


def cylinder(name, loc, r, h, mat, rot=(0, 0, 0)):
    bpy.ops.mesh.primitive_cylinder_add(vertices=32, radius=r, depth=h, location=loc, rotation=rot)
    ob = bpy.context.active_object
    ob.name = name
    ob.data.materials.append(mat)
    return ob


# ---------------------------------------------------------------- materials

def principled(name, col, rough=0.8, spec=0.3, sheen=0.0):
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    b = m.node_tree.nodes['Principled BSDF']
    b.inputs['Base Color'].default_value = (*col, 1)
    b.inputs['Roughness'].default_value = rough
    b.inputs['Specular IOR Level'].default_value = spec
    if sheen:
        b.inputs['Sheen Weight'].default_value = sheen
    return m


BASE = {'kadife': (0.15, 0.155, 0.18), 'tul': (0.08, 0.083, 0.098), 'tasvir': (0.15, 0.155, 0.18)}


def karalti_material(kind, band=None, edge=0.0):
    """KARALTI.md §4. edge = proximity x 0.35 of a band flame (0 = no band flame near)."""
    m = bpy.data.materials.new('karalti_' + kind)
    m.use_nodes = True
    nt = m.node_tree
    N, L = nt.nodes, nt.links
    out = N['Material Output']
    b = N['Principled BSDF']
    base = BASE[kind]
    tint = np.array(NIGHT_SHEEN)
    if band:
        tint = tint * (1 - edge) + np.array(BAND[band]) * edge
    b.inputs['Base Color'].default_value = (*base, 1)
    b.inputs['Roughness'].default_value = 1.0
    b.inputs['Specular IOR Level'].default_value = 0.0
    b.inputs['Sheen Weight'].default_value = {'kadife': 1.0, 'tul': 0.6, 'tasvir': 0.4}[kind]
    b.inputs['Sheen Roughness'].default_value = 0.5
    b.inputs['Sheen Tint'].default_value = (*tint, 1)
    lw = N.new('ShaderNodeLayerWeight')
    lw.inputs['Blend'].default_value = 0.5
    if kind == 'kadife':
        return m
    if kind == 'tul':
        # cover 0.78 facing -> 0.45 at the silhouette; the back faces pass everything (one layer of gauze)
        pw = N.new('ShaderNodeMath'); pw.operation = 'POWER'; pw.inputs[1].default_value = 1.5
        L.new(lw.outputs['Facing'], pw.inputs[0])
        cov = N.new('ShaderNodeMapRange')
        cov.inputs['From Min'].default_value = 0.0; cov.inputs['From Max'].default_value = 1.0
        cov.inputs['To Min'].default_value = 0.66; cov.inputs['To Max'].default_value = 0.36
        L.new(pw.outputs[0], cov.inputs['Value'])
        geo = N.new('ShaderNodeNewGeometry')
        inv = N.new('ShaderNodeMath'); inv.operation = 'SUBTRACT'; inv.inputs[0].default_value = 1.0
        L.new(geo.outputs['Backfacing'], inv.inputs[1])
        mul = N.new('ShaderNodeMath'); mul.operation = 'MULTIPLY'
        L.new(cov.outputs['Result'], mul.inputs[0]); L.new(inv.outputs[0], mul.inputs[1])
        tr = N.new('ShaderNodeBsdfTransparent')
        tr.inputs['Color'].default_value = (0.92, 0.93, 0.96, 1)
        mix = N.new('ShaderNodeMixShader')
        L.new(mul.outputs[0], mix.inputs['Fac'])
        L.new(tr.outputs[0], mix.inputs[1]); L.new(b.outputs[0], mix.inputs[2])
        L.new(mix.outputs[0], out.inputs['Surface'])
        return m
    # tasvir: translucent only where thin (grazing), coloured by the flame behind
    pw = N.new('ShaderNodeMath'); pw.operation = 'POWER'; pw.inputs[1].default_value = 2.0
    L.new(lw.outputs['Facing'], pw.inputs[0])
    k = N.new('ShaderNodeMath'); k.operation = 'MULTIPLY'; k.inputs[1].default_value = 0.55
    L.new(pw.outputs[0], k.inputs[0])
    # the light of a band flame behind it, passing through where the cloth is thin (grazing): an engine
    # back-light term fed by the core (nearest band flame x edge); emulated here, bounded below the pool
    pw3 = N.new('ShaderNodeMath'); pw3.operation = 'POWER'; pw3.inputs[1].default_value = 3.0
    L.new(lw.outputs['Facing'], pw3.inputs[0])
    em = N.new('ShaderNodeEmission')
    bc = BAND[band] if band else NIGHT_SHEEN
    em.inputs['Color'].default_value = (*bc, 1)
    sc_ = N.new('ShaderNodeMath'); sc_.operation = 'MULTIPLY'; sc_.inputs[1].default_value = 0.3 * edge
    L.new(pw3.outputs[0], sc_.inputs[0])
    L.new(sc_.outputs[0], em.inputs['Strength'])
    add = N.new('ShaderNodeAddShader')
    L.new(b.outputs[0], add.inputs[0]); L.new(em.outputs[0], add.inputs[1])
    L.new(add.outputs[0], out.inputs['Surface'])
    return m


KARALTI_OBJECTS = []


def no_shadow(ob):
    ob.visible_shadow = False   # FX-6: the karaltı throws no shadow
    KARALTI_OBJECTS.append(ob)


def fire_does_not_land():
    """KARALTI.md §4: evening fire never lights a karaltı's body (light linking: lamps exclude it).
    Its edge takes the band colour through the sheen tint instead (the core's `edge`, `band_colour`)."""
    coll = bpy.data.collections.new('karalti_excluded')
    for o in KARALTI_OBJECTS:
        coll.objects.link(o)
    for co in coll.collection_objects:
        co.light_linking.link_state = 'EXCLUDE'
    for o in bpy.context.scene.objects:
        if o.type == 'LIGHT' and o.data.type == 'POINT':
            o.light_linking.receiver_collection = coll


# ---------------------------------------------------------------- figures

def make_living(kind, x, yaw, mats):
    spec = RAHMI if kind == 'rahmi' else CEVDET
    pose, hb = rahmi_living() if kind == 'rahmi' else cevdet_living()
    pos = fk(spec, pose, hb)
    body = skin_body(f'{kind}_living', spec, pos)
    me = body.data
    cent = np.array([p.center[:] for p in me.polygons])
    lab = label_points(cent, segments(spec, pos))
    if kind == 'rahmi':
        table = {'head': 'skin', 'neck': 'skin', 'torso': 'vest', 'uarm': 'shirt', 'farm': 'skin_flour',
                 'hand': 'skin_flour', 'thigh': 'trousers', 'shin': 'trousers', 'foot': 'slipper'}
    else:
        table = {'head': 'skin', 'neck': 'shirt_w', 'torso': 'coat', 'uarm': 'coat', 'farm': 'coat',
                 'hand': 'skin', 'thigh': 'coat', 'shin': 'trousers', 'foot': 'slipper'}
    names = sorted(set(table.values()) | ({'white'} if kind == 'rahmi' else set()))
    for n in names:
        me.materials.append(mats[n])
    for p, l in zip(me.polygons, lab):
        if kind == 'cevdet' and l == 'thigh' and p.center.z < pos['knee_l'].z + 0.02:
            p.material_index = names.index('trousers')
        elif kind == 'rahmi' and l in ('torso', 'thigh') and p.normal.y < -0.25 and 0.45 < p.center.z < 1.32 \
                and abs(p.center.x) < 0.2:
            p.material_index = names.index('white')   # the apron, chest to knee
        else:
            p.material_index = names.index(table[l])
    parts = [body]
    h, c = pos['head'], pos['crown']
    if kind == 'rahmi':
        # flat white cloth cap; white apron chest to knee
        parts.append(head_cap('cap', pos, 0.098, 0.06, mats['white']))
    else:
        parts.append(ellipsoid('glasses', (h.x, h.y - 0.092, h.z + 0.045), (0.06, 0.012, 0.012),
                               mats['glass']))
        parts.append(ellipsoid('ribbon', (pos['chest'].x + 0.07, pos['chest'].y - 0.105, pos['chest'].z - 0.04),
                               (0.012, 0.006, 0.035), mats['ribbon']))
    return place(parts, x, yaw)


def make_karalti(kind, x, yaw, mat, rng):
    spec = RAHMI if kind == 'rahmi' else CEVDET
    pose, hb = rahmi_pull() if kind == 'rahmi' else cevdet_pull()
    pos = fk(spec, pose, hb)
    body = skin_body(f'{kind}_k_body', spec, pos)
    parts = []
    if kind == 'rahmi':
        # the cap and the apron's bib survive under the cloth as mass (KARALTI.md §6.1)
        parts.append(head_cap('k_cap', pos, 0.098, 0.04, mat))
    shell = night_shell(body, spec, pos, extra_chest=0.02 if kind == 'rahmi' else 0.0)
    bpy.data.objects.remove(body)
    shell.data.materials.append(mat)
    hip_half = spec['hip_l'][1][0] + spec['hip_l'][2][0]
    bl = bell(f'{kind}_k_bell', pos, hip_half, rng)
    bl.data.materials.append(mat)
    parts += [shell, bl]
    for p in parts:
        no_shadow(p)
    return place(parts, x, yaw)


def place(parts, x, yaw):
    root = link(bpy.data.objects.new('root', None))
    for p in parts:
        p.parent = root
    root.location = (x, 0, 0)
    root.rotation_euler = (0, 0, math.radians(yaw))
    return root


def person_mats():
    return {
        'skin': principled('skin', hexlin('#8A6450'), 0.6, 0.3),
        'skin_flour': principled('skin_flour', hexlin('#B59C8C'), 0.8, 0.2),
        'vest': principled('vest', hexlin('#55565A'), 0.9, 0.2),
        'shirt': principled('shirt', hexlin('#C9C4B8'), 0.9, 0.2),
        'shirt_w': principled('shirt_w', hexlin('#D2CFC6'), 0.9, 0.2),
        'trousers': principled('trousers', hexlin('#2E2D2C'), 0.9, 0.2),
        'slipper': principled('slipper', hexlin('#141414'), 0.5, 0.4),
        'white': principled('white', hexlin('#D8D4CA'), 0.9, 0.2),
        'coat': principled('coat', hexlin('#5B4636'), 0.85, 0.2),
        'glass': principled('glass', hexlin('#2A2A2A'), 0.2, 0.6),
        'ribbon': principled('ribbon', hexlin('#0E0E0E'), 0.6, 0.2),
    }


# ---------------------------------------------------------------- the street and the hour

def street(hour, xs):
    sc = bpy.context.scene
    world = bpy.data.worlds.new('w')
    sc.world = world
    world.use_nodes = True
    bg = world.node_tree.nodes['Background']
    # ART_DIRECTION P Saatli 05:17: zenith #182033 -> horizon #4A4A62, sky key #8FA3C8. 20:00 early October:
    # full night too, a shade bluer (blue hour has ended at ~19:40) and the town's lamps on.
    if hour == '05:17':
        sky, strength, moon = hexlin('#2A3554'), 0.55, (hexlin('#B7C3D9'), 0.035)
    else:
        sky, strength, moon = hexlin('#26355E'), 0.6, (hexlin('#B7C3D9'), 0.03)
    bg.inputs['Color'].default_value = (*sky, 1)
    bg.inputs['Strength'].default_value = strength
    wall = principled('limewash', hexlin('#D6D0C3'), 0.95, 0.1)
    cob = principled('cobble', hexlin('#5E5B55'), 0.75, 0.35)
    plinth = principled('plinth', hexlin('#8E877B'), 0.95, 0.1)
    bpy.ops.mesh.primitive_plane_add(size=1, location=(0, 0.5, 0))
    g = bpy.context.active_object; g.scale = (40, 14, 1); g.data.materials.append(cob)
    sub = g.modifiers.new('s', 'SUBSURF')
    sub.subdivision_type = 'SIMPLE'; sub.levels = 7; sub.render_levels = 7
    tex = g.modifiers.new('d', 'DISPLACE')
    t = bpy.data.textures.new('cob', 'VORONOI'); t.noise_scale = 0.12
    tex.texture = t; tex.strength = 0.012
    bpy.ops.mesh.primitive_cube_add(size=1, location=(0, 1.6, 3.0))
    w = bpy.context.active_object; w.scale = (40, 0.4, 6.0); w.data.materials.append(wall)
    bpy.ops.mesh.primitive_cube_add(size=1, location=(0, 1.38, 0.3))
    pl = bpy.context.active_object; pl.scale = (40, 0.05, 0.6); pl.data.materials.append(plinth)
    sun = bpy.data.lights.new('moon', 'SUN'); sun.color = moon[0]; sun.energy = moon[1]; sun.angle = 0.02
    so = link(bpy.data.objects.new('moon', sun)); so.rotation_euler = (math.radians(55), 0, math.radians(35))
    # one shared honey wall lamp (a street lamp lit at dusk) and, per figure, a small lavender lantern
    # on the ground behind-left of it (Lokum's size: reach 1.5 m) -> the band flame that colours the edge
    lamp = bpy.data.lights.new('wall_lamp', 'POINT'); lamp.color = BAND['honey']; lamp.energy = 140
    lamp.shadow_soft_size = 0.05
    link(bpy.data.objects.new('wall_lamp', lamp)).location = (sum(xs) / len(xs) - 0.2, -2.5, 4.2)
    glass = bpy.data.materials.new('lantern_glass'); glass.use_nodes = True
    em = glass.node_tree.nodes.new('ShaderNodeEmission'); em.inputs['Strength'].default_value = 0.8
    em.inputs['Color'].default_value = (*BAND['lavender'], 1)
    glass.node_tree.links.new(em.outputs[0], glass.node_tree.nodes['Material Output'].inputs['Surface'])
    for x in xs:
        ll = bpy.data.lights.new('lantern', 'POINT'); ll.color = BAND['lavender']; ll.energy = 9
        ll.shadow_soft_size = 0.04
        link(bpy.data.objects.new('lantern', ll)).location = (x - 0.45, 0.55, 0.32)
        bpy.ops.mesh.primitive_cube_add(size=1, location=(x - 0.45, 0.55, 0.32))
        c = bpy.context.active_object; c.scale = (0.05, 0.05, 0.08); c.data.materials.append(glass)
        c.visible_shadow = False


def game_camera(x_centre):
    """ART_DIRECTION 6.1: 21 m, 2.6 m high, looking at 1.9 m, vertical FOV 24.7 deg."""
    cam = bpy.data.cameras.new('cam')
    cam.sensor_fit = 'VERTICAL'
    cam.angle_y = math.radians(24.7)
    co = link(bpy.data.objects.new('cam', cam))
    co.location = (x_centre, -21.0, 2.6)
    d = Vector((x_centre, 0, 1.9)) - co.location
    co.rotation_euler = d.to_track_quat('-Z', 'Y').to_euler()
    bpy.context.scene.camera = co
    return co


# ---------------------------------------------------------------- measuring

def oklab_L(rgb):
    l = srgb_to_lin(rgb)
    L = 0.4122214708 * l[..., 0] + 0.5363325363 * l[..., 1] + 0.0514459929 * l[..., 2]
    M = 0.2119034982 * l[..., 0] + 0.6806995451 * l[..., 1] + 0.1073969566 * l[..., 2]
    S = 0.0883024619 * l[..., 0] + 0.2817188376 * l[..., 1] + 0.6299787005 * l[..., 2]
    return 0.2104542553 * np.cbrt(L) + 0.7936177850 * np.cbrt(M) - 0.0040720468 * np.cbrt(S)


def render_masks(path, figures):
    """Workbench flat pass: each figure a pure colour id, everything else black."""
    sc = bpy.context.scene
    # (Workbench needs a GPU context this machine does not have: Cycles, emission only, one sample, no filter)
    def emis(v):
        m = bpy.data.materials.new('id')
        m.use_nodes = True
        nt = m.node_tree
        e = nt.nodes.new('ShaderNodeEmission')
        e.inputs['Color'].default_value = (v, 0, 0, 1)
        nt.links.new(e.outputs[0], nt.nodes['Material Output'].inputs['Surface'])
        return m
    black = emis(0.0)
    for o in sc.objects:
        if o.type == 'MESH':
            for s in o.material_slots:
                s.material = black
    ids = {}
    for k, (name, root) in enumerate(figures):
        v = (k + 1) / 16.0
        ids[name] = k + 1
        mv = emis(v)
        for o in root.children_recursive:
            if o.type == 'MESH':
                for s in o.material_slots:
                    s.material = mv
    sc.world.node_tree.nodes['Background'].inputs['Strength'].default_value = 0.0
    sc.cycles.samples = 1
    sc.cycles.use_denoising = False
    sc.cycles.filter_width = 0.01
    sc.view_settings.view_transform = 'Standard'
    sc.render.filepath = path
    bpy.ops.render.render(write_still=True)
    return ids


def measure(img_path, mask_path, ids, px_per_m):
    from PIL import Image
    from scipy import ndimage
    img = np.asarray(Image.open(img_path).convert('RGB')).astype(float) / 255.0
    msk = np.asarray(Image.open(mask_path).convert('RGB')).astype(float)[..., 0] / 255.0
    Lm = oklab_L(img)
    any_fig = msk > 0.02
    out = {}
    for name, k in ids.items():
        v = k / 16.0
        v = 12.92 * v if v <= 0.0031308 else 1.055 * v ** (1 / 2.4) - 0.055   # the PNG is sRGB-encoded
        m = np.abs(msk - v) < 0.015
        if m.sum() < 10:
            out[name] = {'pixels': int(m.sum())}
            continue
        r_in = max(1, int(round(0.3 * px_per_m)))
        r_out = max(2, int(round(0.8 * px_per_m)))
        d_in = ndimage.binary_dilation(m, iterations=r_in)
        d_out = ndimage.binary_dilation(m, iterations=r_out)
        ring = d_out & ~d_in & ~any_fig
        core = ndimage.binary_erosion(m, iterations=1)
        body = Lm[core] if core.sum() > 10 else Lm[m]
        out[name] = {
            'pixels': int(m.sum()), 'height_px': int(np.ptp(np.where(m)[0]) + 1),
            'body_L_mean': round(float(body.mean()), 4), 'body_L_p05': round(float(np.percentile(body, 5)), 4),
            'body_L_p95': round(float(np.percentile(body, 95)), 4),
            'ring_L_mean': round(float(Lm[ring].mean()), 4),
            'delta_L': round(float(Lm[ring].mean() - body.mean()), 4),
        }
    return out


# ---------------------------------------------------------------- shots

def setup_render(samples, threads=2):
    sc = bpy.context.scene
    sc.render.engine = 'CYCLES'
    sc.cycles.device = 'CPU'
    sc.cycles.samples = samples
    sc.cycles.use_denoising = True
    sc.render.threads_mode = 'FIXED'
    sc.render.threads = threads
    sc.cycles.max_bounces = 4
    sc.view_settings.view_transform = 'AgX'
    sc.view_settings.look = 'None'
    sc.render.image_settings.file_format = 'PNG'


def main():
    argv = sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else sys.argv[1:]
    ap = argparse.ArgumentParser()
    ap.add_argument('--shot', default='materials', choices=['materials', 'pairs'])
    ap.add_argument('--hour', default='20:00', choices=['20:00', '05:17'])
    ap.add_argument('--material', default='kadife')
    ap.add_argument('--out', required=True)
    ap.add_argument('--samples', type=int, default=32)
    ap.add_argument('--scale', type=float, default=1.0)
    ap.add_argument('--tiny', action='store_true')
    a = ap.parse_args(argv)
    bpy.ops.wm.read_factory_settings(use_empty=True)
    rng = np.random.default_rng(7)
    sp = 1.6
    figures = []
    pm = person_mats()
    if a.shot == 'materials':
        xs = [-1.5 * sp, -0.5 * sp, 0.5 * sp, 1.5 * sp]
        figures.append(('living_rahmi', make_living('rahmi', xs[0], -55, pm)))
        for x, kind in zip(xs[1:], ['kadife', 'tul', 'tasvir']):
            figures.append((kind, make_karalti('rahmi', x, -55, karalti_material(kind, 'lavender', 0.35), rng)))
    else:
        xs = [-1.5 * sp, -0.5 * sp, 0.6 * sp, 1.6 * sp]
        figures.append(('living_rahmi', make_living('rahmi', xs[0], -90, pm)))
        figures.append(('karalti_rahmi', make_karalti('rahmi', xs[1], -90,
                                                      karalti_material(a.material, 'lavender', 0.35), rng)))
        figures.append(('living_cevdet', make_living('cevdet', xs[2], -90, pm)))
        figures.append(('karalti_cevdet', make_karalti('cevdet', xs[3], -90,
                                                       karalti_material(a.material, 'lavender', 0.35), rng)))
    street(a.hour, xs)
    fire_does_not_land()
    xc = sum(xs) / len(xs)
    game_camera(xc)
    setup_render(4 if a.tiny else a.samples)
    sc = bpy.context.scene
    W, H = (480, 270) if a.tiny else (int(1920 * a.scale), int(1080 * a.scale))
    sc.render.resolution_x, sc.render.resolution_y = W, H
    # crop to the band of the street the figures stand in (rows for z -0.4 .. 2.6 m)
    sc.render.use_border = True
    sc.render.use_crop_to_border = True
    half_w = (len(xs) * sp / 2 + 1.0) * 117 / 1920
    sc.render.border_min_x, sc.render.border_max_x = 0.5 - half_w, 0.5 + half_w
    sc.render.border_min_y, sc.render.border_max_y = (1080 - 810) / 1080, (1080 - 425) / 1080
    os.makedirs(os.path.dirname(os.path.abspath(a.out)), exist_ok=True)
    sc.render.filepath = os.path.abspath(a.out + '.png')
    bpy.ops.render.render(write_still=True)
    ids = render_masks(os.path.abspath(a.out + '_mask.png'), figures)
    from PIL import Image
    im = Image.open(a.out + '.png').convert('RGB')
    mk = Image.open(a.out + '_mask.png').convert('RGB')
    s = 1.0 / a.scale if not a.tiny else 1.0
    if a.scale > 1.0 and not a.tiny:
        im.resize((round(im.width * s), round(im.height * s)), Image.LANCZOS).save(a.out + '_1x.png')
        mk.resize((round(mk.width * s), round(mk.height * s)), Image.NEAREST).save(a.out + '_mask_1x.png')
        meas = measure(a.out + '_1x.png', a.out + '_mask_1x.png', ids, 117)
    else:
        meas = measure(a.out + '.png', a.out + '_mask.png', ids, 117 * (W / 1920))
    rec = {'shot': a.shot, 'hour': a.hour, 'material': a.material, 'samples': sc.cycles.samples,
           'resolution': [W, H], 'scale': a.scale, 'figures': meas,
           'note': 'OKLab L; ring = 0.3-0.8 m around the silhouette excluding figures; delta_L = ring - body'}
    with open(a.out + '.json', 'w') as f:
        json.dump(rec, f, indent=1)
    print(json.dumps(rec, indent=1))


if __name__ == '__main__':
    main()
