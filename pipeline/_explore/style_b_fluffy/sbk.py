"""Style B Blender kit: geometry, painted-texture materials, UV-into-atlas projection and the
fluffy card-foliage builder. Everything a production `cozykit` would keep.

Material rule (TECH_SPEC 6.1): every material is Principled BSDF fed only by an Image Texture
(base colour, alpha) and constant factors. Alpha-masked materials use the glTF exporter's
recognised clip pattern  Image.alpha -> Math(ROUND) -> Alpha  which exports as alphaMode MASK.
So what Cycles renders here is exactly what the glTF carries; there is no separate bake step.
"""
import math
import os
import random

import bmesh
import bpy
import numpy as np
from mathutils import Vector, Matrix, noise

import texgen

TEX_DIR = texgen.OUT


# --------------------------------------------------------------------------------------------
# scene
# --------------------------------------------------------------------------------------------

def reset_scene():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    _img_cache.clear()
    _mat_cache.clear()


def link(obj, coll=None):
    (coll or bpy.context.scene.collection).objects.link(obj)
    return obj


# --------------------------------------------------------------------------------------------
# textures and materials
# --------------------------------------------------------------------------------------------

_img_cache = {}
_mat_cache = {}


def tex(name, painter, *args, **kw):
    """Paint once (cached on disk), load into Blender."""
    path = os.path.join(TEX_DIR, name)
    if not os.path.exists(path) or os.environ.get('SB_REPAINT'):
        texgen.save(painter(*args, **kw), name)
    return load_image(path)


def load_image(path, colorspace='sRGB'):
    if path in _img_cache:
        return _img_cache[path]
    im = bpy.data.images.load(path, check_existing=True)
    im.colorspace_settings.name = colorspace
    _img_cache[path] = im
    return im


def image_from_array(name, arr):
    """Write a numpy image to disk and load it (used for atlases built at runtime)."""
    p = texgen.save(arr, name)
    if p in _img_cache:
        _img_cache[p].reload()
        return _img_cache[p]
    return load_image(p)


def make_mat(name, image=None, color=(0.8, 0.8, 0.8), rough=0.8, metal=0.0, emit_image=False,
             emit_color=None, emit_strength=0.0, alpha_clip=False, double_sided=None,
             spec=0.35):
    """Plain glTF-PBR material. If emit_image, the base image also drives emission."""
    if name in _mat_cache:
        return _mat_cache[name]
    m = bpy.data.materials.new(name)
    m.use_nodes = True if hasattr(m, 'use_nodes') else None
    nt = m.node_tree
    for n in list(nt.nodes):
        nt.nodes.remove(n)
    out = nt.nodes.new('ShaderNodeOutputMaterial'); out.location = (400, 0)
    bs = nt.nodes.new('ShaderNodeBsdfPrincipled'); bs.location = (100, 0)
    nt.links.new(bs.outputs['BSDF'], out.inputs['Surface'])
    bs.inputs['Roughness'].default_value = rough
    bs.inputs['Metallic'].default_value = metal
    # Specular stays at the glTF default (0.5) so no KHR_materials_specular is exported:
    # TECH_SPEC 6.1 allows only plain PBR + alpha mask / double-sided / emissive strength.
    if image is not None:
        ti = nt.nodes.new('ShaderNodeTexImage'); ti.location = (-400, 0)
        ti.image = image
        ti.interpolation = 'Linear'
        nt.links.new(ti.outputs['Color'], bs.inputs['Base Color'])
        if alpha_clip:
            rnd = nt.nodes.new('ShaderNodeMath'); rnd.operation = 'ROUND'; rnd.location = (-120, -250)
            nt.links.new(ti.outputs['Alpha'], rnd.inputs[0])
            nt.links.new(rnd.outputs[0], bs.inputs['Alpha'])
        if emit_image:
            nt.links.new(ti.outputs['Color'], bs.inputs['Emission Color'])
    else:
        bs.inputs['Base Color'].default_value = (*color, 1.0)
    if emit_color is not None:
        bs.inputs['Emission Color'].default_value = (*emit_color, 1.0)
    bs.inputs['Emission Strength'].default_value = emit_strength
    m.use_backface_culling = not (double_sided if double_sided is not None else alpha_clip)
    if alpha_clip:
        try:
            m.surface_render_method = 'DITHERED'
        except Exception:
            pass
    _mat_cache[name] = m
    return m


def set_emission(mat, strength, color=None):
    bs = mat.node_tree.nodes.get('Principled BSDF')
    bs.inputs['Emission Strength'].default_value = strength
    if color is not None:
        bs.inputs['Emission Color'].default_value = (*color, 1.0)


# --------------------------------------------------------------------------------------------
# geometry primitives (all return a new linked object, origin at world origin, applied)
# --------------------------------------------------------------------------------------------

def obj_from_bm(name, bm, mat=None):
    me = bpy.data.meshes.new(name)
    bm.to_mesh(me)
    bm.free()
    ob = bpy.data.objects.new(name, me)
    link(ob)
    if mat is not None:
        me.materials.append(mat)
    return ob


def obj_from_pydata(name, verts, faces, uvs=None, mat=None, smooth=True):
    me = bpy.data.meshes.new(name)
    me.from_pydata([tuple(v) for v in verts], [], [tuple(f) for f in faces])
    if uvs is not None:
        uvl = me.uv_layers.new(name='UVMap')
        k = 0
        for p in me.polygons:
            for li in p.loop_indices:
                uvl.data[li].uv = uvs[k]
                k += 1
    me.update()
    ob = bpy.data.objects.new(name, me)
    link(ob)
    if mat is not None:
        me.materials.append(mat)
    if smooth:
        me.shade_smooth()
    return ob


def box(name, size, loc=(0, 0, 0), bevel=0.04, segs=2, mat=None, rot=(0, 0, 0)):
    bm = bmesh.new()
    bmesh.ops.create_cube(bm, size=1.0)
    bmesh.ops.scale(bm, vec=Vector(size), verts=bm.verts)
    if bevel > 0:
        bmesh.ops.bevel(bm, geom=list(bm.edges) + list(bm.verts), offset=min(bevel, min(size) * 0.45),
                        segments=segs, affect='EDGES', profile=0.5)
    ob = obj_from_bm(name, bm, mat)
    ob.location = loc; ob.rotation_euler = rot
    apply(ob)
    ob.data.shade_smooth()
    ob.data.set_sharp_from_angle(angle=math.radians(50))
    return ob


def sphere(name, radius=0.5, loc=(0, 0, 0), scale=(1, 1, 1), segs=16, rings=10, mat=None, rot=(0, 0, 0)):
    bm = bmesh.new()
    bmesh.ops.create_uvsphere(bm, u_segments=segs, v_segments=rings, radius=radius)
    ob = obj_from_bm(name, bm, mat)
    ob.location = loc; ob.scale = scale; ob.rotation_euler = rot
    apply(ob)
    ob.data.shade_smooth()
    return ob


def cyl(name, r1, r2, depth, loc=(0, 0, 0), segs=12, mat=None, rot=(0, 0, 0), bevel=0.0, cap=True):
    bm = bmesh.new()
    bmesh.ops.create_cone(bm, cap_ends=cap, cap_tris=False, segments=segs, radius1=r1, radius2=r2,
                          depth=depth)
    if bevel > 0:
        rim = [e for e in bm.edges if not all(len(f.verts) == 4 for f in e.link_faces) or
               (len(e.link_faces) == 2 and e.link_faces[0].normal.dot(e.link_faces[1].normal) < 0.5)]
        bmesh.ops.bevel(bm, geom=rim, offset=bevel, segments=2, affect='EDGES', profile=0.5)
    ob = obj_from_bm(name, bm, mat)
    ob.location = loc; ob.rotation_euler = rot
    apply(ob)
    ob.data.shade_smooth()
    ob.data.set_sharp_from_angle(angle=math.radians(50))
    return ob


def torus(name, R, r, loc=(0, 0, 0), rot=(0, 0, 0), seg=16, rseg=8, mat=None, scale=(1, 1, 1), arc=1.0):
    verts, faces = [], []
    nseg = seg if arc >= 1.0 else seg + 1
    for i in range(nseg):
        a = 2 * math.pi * arc * i / seg
        for j in range(rseg):
            b = 2 * math.pi * j / rseg
            verts.append(((R + r * math.cos(b)) * math.cos(a), (R + r * math.cos(b)) * math.sin(a), r * math.sin(b)))
    for i in range(seg if arc >= 1.0 else seg):
        for j in range(rseg):
            i2 = (i + 1) % nseg
            faces.append((i * rseg + j, i2 * rseg + j, i2 * rseg + (j + 1) % rseg, i * rseg + (j + 1) % rseg))
    ob = obj_from_pydata(name, verts, faces, mat=mat)
    ob.location = loc; ob.rotation_euler = rot; ob.scale = scale
    apply(ob)
    return ob


def lathe(name, profile, segs=16, loc=(0, 0, 0), mat=None, region=None, scale=(1, 1, 1), rot=(0, 0, 0),
          close_top=True, close_bottom=True):
    """profile: list of (radius, z) bottom->top. Generates UVs: u around (with a seam column),
    v along the profile (0 bottom .. 1 top), mapped into `region` (u0, v0, u1, v1)."""
    region = region or (0, 0, 1, 1)
    u0, v0, u1, v1 = region
    n = len(profile)
    # cumulative length for v
    L = [0.0]
    for i in range(1, n):
        L.append(L[-1] + math.hypot(profile[i][0] - profile[i - 1][0], profile[i][1] - profile[i - 1][1]))
    tot = L[-1] or 1.0
    verts, faces, uvs = [], [], []
    for i in range(segs + 1):
        a = 2 * math.pi * i / segs
        for (r, z) in profile:
            verts.append((r * math.cos(a), r * math.sin(a), z))
    for i in range(segs):
        for j in range(n - 1):
            a = i * n + j; b = (i + 1) * n + j
            faces.append((a, b, b + 1, a + 1))
            for (ii, jj) in ((i, j), (i + 1, j), (i + 1, j + 1), (i, j + 1)):
                uvs.append((u0 + (u1 - u0) * ii / segs, v0 + (v1 - v0) * L[jj] / tot))
    # caps
    def cap(j, top):
        nonlocal verts
        if profile[j][0] < 1e-4:
            return
        c = len(verts); verts.append((0, 0, profile[j][1]))
        for i in range(segs):
            a = i * n + j; b = (i + 1) * n + j
            faces.append((a, b, c) if top else (b, a, c))
            vv = v0 + (v1 - v0) * L[j] / tot
            uvs.extend([(u0 + (u1 - u0) * i / segs, vv), (u0 + (u1 - u0) * (i + 1) / segs, vv),
                        (u0 + (u1 - u0) * (i + 0.5) / segs, vv)])
    if close_top:
        cap(n - 1, True)
    if close_bottom:
        cap(0, False)
    ob = obj_from_pydata(name, verts, faces, uvs, mat)
    bm = bmesh.new(); bm.from_mesh(ob.data)
    bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=1e-5)
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    bm.to_mesh(ob.data); bm.free()
    ob.location = loc; ob.scale = scale; ob.rotation_euler = rot
    apply(ob)
    ob.data.shade_smooth()
    ob.data.set_sharp_from_angle(angle=math.radians(60))
    return ob


def tube(name, pts, radii, sides=8, mat=None, region=None, cap_end=True):
    """Generalised cylinder along a polyline (branches, braid, neck, straps). v runs along."""
    region = region or (0, 0, 1, 1)
    u0, v0, u1, v1 = region
    pts = [Vector(p) for p in pts]
    n = len(pts)
    verts, faces, uvs = [], [], []
    prev_side = None
    L = [0.0]
    for i in range(1, n):
        L.append(L[-1] + (pts[i] - pts[i - 1]).length)
    tot = L[-1] or 1
    for i, p in enumerate(pts):
        t = (pts[min(i + 1, n - 1)] - pts[max(i - 1, 0)]).normalized()
        if prev_side is None:
            ref = Vector((0, 0, 1)) if abs(t.z) < 0.9 else Vector((1, 0, 0))
            side = t.cross(ref).normalized()
        else:
            side = (prev_side - t * prev_side.dot(t)).normalized()
        prev_side = side
        up = t.cross(side).normalized()
        for k in range(sides + 1):
            a = 2 * math.pi * k / sides
            d = side * math.cos(a) + up * math.sin(a)
            verts.append(p + d * radii[i])
    for i in range(n - 1):
        for k in range(sides):
            a = i * (sides + 1) + k; b = (i + 1) * (sides + 1) + k
            faces.append((a, a + 1, b + 1, b))
            for (ii, kk) in ((i, k), (i, k + 1), (i + 1, k + 1), (i + 1, k)):
                uvs.append((u0 + (u1 - u0) * kk / sides, v0 + (v1 - v0) * L[ii] / tot))
    if cap_end:
        c = len(verts); verts.append(pts[-1] + (pts[-1] - pts[-2]).normalized() * radii[-1] * 0.5)
        base = (n - 1) * (sides + 1)
        for k in range(sides):
            faces.append((base + k, base + k + 1, c))
            uvs.extend([(u0, v1), (u0, v1), (u0, v1)])
    ob = obj_from_pydata(name, verts, faces, uvs, mat)
    bm = bmesh.new(); bm.from_mesh(ob.data)
    bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=1e-6)
    bm.to_mesh(ob.data); bm.free()
    ob.data.shade_smooth()
    return ob


def blob_rock(name, radius=1.0, loc=(0, 0, 0), scale=(1, 1, 1), seed=0, subdiv=3, rough=0.25,
              flatten_base=True, mat=None):
    """Soft lumpy rock: icosphere displaced by low-frequency noise, flat contact base."""
    bm = bmesh.new()
    bmesh.ops.create_icosphere(bm, subdivisions=subdiv, radius=radius)
    off = Vector((seed * 7.31, seed * 3.17, seed * 1.93))
    for v in bm.verts:
        n = v.co.normalized()
        d = noise.noise(n * 1.3 + off) * rough + noise.noise(n * 3.1 + off) * rough * 0.35
        v.co = n * radius * (1 + d)
    for v in bm.verts:
        v.co = Vector((v.co.x * scale[0], v.co.y * scale[1], v.co.z * scale[2]))
        if flatten_base and v.co.z < -radius * scale[2] * 0.55:
            v.co.z = -radius * scale[2] * 0.55 + (v.co.z + radius * scale[2] * 0.55) * 0.15
    ob = obj_from_bm(name, bm, mat)
    ob.location = loc
    apply(ob)
    ob.data.shade_smooth()
    return ob


# --------------------------------------------------------------------------------------------
# transforms, deformation, UVs
# --------------------------------------------------------------------------------------------

def apply(ob):
    mw = ob.matrix_basis.copy()
    ob.data.transform(mw)
    ob.matrix_basis = Matrix.Identity(4)
    if mw.determinant() < 0:
        ob.data.flip_normals()


def move(ob, loc=(0, 0, 0), rot=(0, 0, 0), scale=(1, 1, 1), pivot=(0, 0, 0)):
    """Transform mesh data about a pivot, then keep transforms applied."""
    P = Matrix.Translation(Vector(pivot))
    M = Matrix.Translation(Vector(loc)) @ P @ (Matrix.Rotation(rot[2], 4, 'Z') @ Matrix.Rotation(rot[1], 4, 'Y') @
                                               Matrix.Rotation(rot[0], 4, 'X')) @ \
        Matrix.Diagonal((*scale, 1)) @ P.inverted()
    ob.data.transform(M)
    ob.data.update()
    return ob


def wonk(ob, amp=0.03, freq=0.8, seed=0, lean=(0.0, 0.0), zmin=None):
    """Hand-made wobble: low-frequency noise displacement plus an optional lean (shear in x/y
    proportional to height). Keeps everything 'chunky and wonky' (ART_DIRECTION rule 4)."""
    off = Vector((seed * 13.1, seed * 5.7, seed * 2.3))
    zs = [v.co.z for v in ob.data.vertices]
    z0 = min(zs) if zmin is None else zmin
    for v in ob.data.vertices:
        p = v.co
        d = noise.noise_vector(p * freq + off)
        h = p.z - z0
        v.co = p + d * amp + Vector((lean[0] * h, lean[1] * h, 0))
    ob.data.update()
    return ob


def uv_box(ob, region=(0, 0, 1, 1), bounds=None, keep_aspect=True, pad=0.01):
    """Per-face box projection (u along the face's horizontal, v = height) normalised to the
    part bounds and squeezed into an atlas region. v is height for walls so painted textures
    can carry a top->base value gradient and contact dirt."""
    me = ob.data
    if not me.uv_layers:
        me.uv_layers.new(name='UVMap')
    uvl = me.uv_layers.active.data
    co = np.array([v.co[:] for v in me.vertices]) if me.vertices else np.zeros((1, 3))
    lo = np.array(bounds[0]) if bounds else co.min(0)
    hi = np.array(bounds[1]) if bounds else co.max(0)
    ext = np.maximum(hi - lo, 1e-4)
    u0, v0, u1, v1 = region
    u0 += pad; v0 += pad; u1 -= pad; v1 -= pad
    for p in me.polygons:
        n = p.normal
        ax = np.argmax(np.abs(n[:]))
        if ax == 0:
            iu, iv = 1, 2
        elif ax == 1:
            iu, iv = 0, 2
        else:
            iu, iv = 0, 1
        su, sv = ext[iu], ext[iv]
        if keep_aspect:
            s = max(su, sv); su = sv = s
        for li in p.loop_indices:
            c = me.vertices[me.loops[li].vertex_index].co
            uu = (c[iu] - lo[iu]) / su
            vv = (c[iv] - lo[iv]) / sv
            uvl[li].uv = (u0 + (u1 - u0) * min(max(uu, 0), 1), v0 + (v1 - v0) * min(max(vv, 0), 1))
    return ob


def uv_fill(ob, region):
    """Collapse all UVs into the centre of a swatch cell (flat painted colour)."""
    me = ob.data
    if not me.uv_layers:
        me.uv_layers.new(name='UVMap')
    return uv_box(ob, region=(region[0] + (region[2] - region[0]) * 0.15, region[1] + (region[3] - region[1]) * 0.15,
                              region[2] - (region[2] - region[0]) * 0.15, region[3] - (region[3] - region[1]) * 0.15))


def cell(i, grid=4, sub=(0, 0, 1, 1)):
    """UV region of swatch i in a grid laid out from the image TOP-left, inside sub-region."""
    cx, cy = i % grid, i // grid
    su0, sv0, su1, sv1 = sub
    w = (su1 - su0) / grid; h = (sv1 - sv0) / grid
    return (su0 + cx * w, sv1 - (cy + 1) * h, su0 + (cx + 1) * w, sv1 - cy * h)


def join(objs, name):
    objs = [o for o in objs if o is not None]
    ctx = bpy.context
    for o in ctx.scene.objects:
        o.select_set(False)
    for o in objs:
        o.select_set(True)
    ctx.view_layer.objects.active = objs[0]
    with ctx.temp_override(active_object=objs[0], selected_editable_objects=objs, selected_objects=objs):
        bpy.ops.object.join()
    ob = objs[0]
    ob.name = name; ob.data.name = name
    return ob


def tri_count(ob):
    return sum(len(p.vertices) - 2 for p in ob.data.polygons)


# --------------------------------------------------------------------------------------------
# fluffy card foliage
# --------------------------------------------------------------------------------------------

def _field(p, lobes):
    """Smooth-union metaball-like field of the canopy lobes; gradient gives a soft normal."""
    s = 0.0
    for (c, r) in lobes:
        d2 = (p - c).length_squared / (r * r)
        s += math.exp(-2.2 * d2)
    return s


def canopy_normal(p, lobes, eps=0.05):
    g = Vector((
        _field(p + Vector((eps, 0, 0)), lobes) - _field(p - Vector((eps, 0, 0)), lobes),
        _field(p + Vector((0, eps, 0)), lobes) - _field(p - Vector((0, eps, 0)), lobes),
        _field(p + Vector((0, 0, eps)), lobes) - _field(p - Vector((0, 0, eps)), lobes)))
    if g.length < 1e-8:
        return Vector((0, 0, 1))
    return (-g).normalized()


def foliage_cards(name, lobes, n_cards, card_size, mat, seed=0, normal_blend=0.9, grid=4,
                  shell=(0.55, 1.05), face_camera=0.55, up_bias=0.25, tint_bias=0.0,
                  size_jitter=(0.75, 1.3), atlas_region=(0, 0, 1, 1), tint_rows=None,
                  max_tilt=None, lobe_weight=0.55):
    """Scatter alpha-masked quads over a union of spherical lobes.

    lobes: list of (centre Vector, radius). Cards sit mostly in an outer shell of each lobe.
    Each card's custom normals = blend(field normal, face normal) so the cluster shades as one
    soft volume. Tint row (atlas row, 0=deep shadow .. grid-1=lit) is picked from depth in
    the volume and up-facing-ness, so inner/lower cards are cool and dark, outer/top warm.
    Geometric fronts all face the camera (-Y) so the camera never sees a back face.
    """
    rng = random.Random(seed)
    lob = [(Vector(c), r) for c, r in lobes]
    wts = [r ** 3 for _, r in lob]
    verts, faces, uvs, nrm = [], [], [], []
    cam = Vector((0, -1, 0))
    au0, av0, au1, av1 = atlas_region
    cw = (au1 - au0) / grid; ch = (av1 - av0) / grid
    placed = 0
    tries = 0
    while placed < n_cards and tries < n_cards * 20:
        tries += 1
        c, r = rng.choices(lob, wts)[0]
        d = Vector((rng.gauss(0, 1), rng.gauss(0, 1), rng.gauss(0, 1))).normalized()
        d.z = d.z * 0.85 + up_bias * 0.3
        d.normalize()
        rr = r * (shell[0] + (shell[1] - shell[0]) * math.sqrt(rng.random()))
        p = c + d * rr
        # skip if deeply buried inside another lobe (no one sees it)
        f = _field(p, lob)
        if f > 2.2 and rng.random() < 0.7:
            continue
        nf = canopy_normal(p, lob)
        # card plane normal: mostly outward, nudged to camera, random tilt
        cn = (nf * (1 - face_camera) + cam * face_camera +
              Vector((rng.gauss(0, 0.35), rng.gauss(0, 0.35), rng.gauss(0, 0.35)))).normalized()
        if cn.dot(cam) < 0.15:
            cn = (cn + cam * (0.15 - cn.dot(cam) + 0.1)).normalized()
        ref = Vector((0, 0, 1)) if abs(cn.z) < 0.95 else Vector((1, 0, 0))
        t1 = cn.cross(ref).normalized(); t2 = cn.cross(t1).normalized()
        ang = rng.uniform(0, 2 * math.pi)
        a1 = t1 * math.cos(ang) + t2 * math.sin(ang)
        a2 = cn.cross(a1).normalized()
        s = card_size * rng.uniform(*size_jitter) * 0.5
        quad = [p - a1 * s - a2 * s, p + a1 * s - a2 * s, p + a1 * s + a2 * s, p - a1 * s + a2 * s]
        # ensure winding gives normal ~ cn
        if (quad[1] - quad[0]).cross(quad[2] - quad[0]).dot(cn) < 0:
            quad = [quad[0], quad[3], quad[2], quad[1]]
            uvq = [(0, 0), (0, 1), (1, 1), (1, 0)]
        else:
            uvq = [(0, 0), (1, 0), (1, 1), (0, 1)]
        depth = min(max((p - c).length / r, 0), 1.1)
        nl = (p - c).normalized()
        key = Vector((-0.25, -0.35, 1.0)).normalized()   # painted 'sky light' direction
        up = (nl.dot(key) * 0.6 + nf.dot(key) * 0.4) * 0.5 + 0.5
        score = 0.3 * depth + 0.65 * up + 0.08 * rng.random() - 0.04 + tint_bias
        if tint_rows is not None:
            row_choices = tint_rows
            row = row_choices[min(int(score * len(row_choices)), len(row_choices) - 1)]
        else:
            row = min(max(int(score * grid), 0), grid - 1)
        col = rng.randrange(grid)
        # atlas row 0 is at the image TOP (deep shadow): v range
        cu0 = au0 + col * cw; cv1 = av1 - row * ch; cv0 = cv1 - ch
        base = len(verts)
        verts.extend(quad)
        faces.append((base, base + 1, base + 2, base + 3))
        for (uu, vv) in uvq:
            uvs.append((cu0 + uu * cw, cv0 + vv * ch))
        for q in quad:
            # each lobe shades as its own soft ball (clump read), merged into the whole volume
            n_s = ((q - c).normalized() * lobe_weight + canopy_normal(q, lob) * (1 - lobe_weight)).normalized()
            nrm.append((n_s * normal_blend + cn * (1 - normal_blend)).normalized())
        placed += 1
    ob = obj_from_pydata(name, verts, faces, uvs, mat, smooth=True)
    set_custom_normals_per_loop(ob, nrm)
    return ob


def set_custom_normals_per_loop(ob, loop_normals):
    me = ob.data
    me.normals_split_custom_set([tuple(n) for n in loop_normals])
    me.update()


def card_cross(name, pos, height, width, mat, region, rot=0.0, n=2, tilt=0.0, normal_up=0.7):
    """Crossed vertical cards for grass/flower tufts; normals bent upward so they shade like
    the ground they grow from (no dark backlit blades)."""
    verts, faces, uvs, nrm = [], [], [], []
    u0, v0, u1, v1 = region
    for k in range(n):
        a = rot + math.pi * k / n
        dx = Vector((math.cos(a), math.sin(a), 0)) * width * 0.5
        top = Vector((math.sin(tilt) * height, 0, height))
        p = Vector(pos)
        q = [p - dx, p + dx, p + dx + top, p - dx + top]
        b = len(verts); verts.extend(q)
        faces.append((b, b + 1, b + 2, b + 3))
        uvs.extend([(u0, v0), (u1, v0), (u1, v1), (u0, v1)])
        fn = (q[1] - q[0]).cross(q[3] - q[0]).normalized()
        if fn.dot(Vector((0, -1, 0))) < 0:
            fn = -fn
        nn = (Vector((0, 0, 1)) * normal_up + fn * (1 - normal_up) + Vector((0, -0.3, 0))).normalized()
        nrm.extend([nn] * 4)
    return verts, faces, uvs, nrm


def mesh_from_cards(name, parts, mat):
    verts, faces, uvs, nrm = [], [], [], []
    for (v, f, u, n) in parts:
        b = len(verts)
        verts.extend(v); faces.extend([tuple(i + b for i in ff) for ff in f]); uvs.extend(u); nrm.extend(n)
    ob = obj_from_pydata(name, verts, faces, uvs, mat, smooth=True)
    set_custom_normals_per_loop(ob, nrm)
    return ob


def boolean(ob, cutter, op='DIFFERENCE', remove_cutter=True):
    """Apply a boolean (exact) and keep the result as plain mesh data."""
    mod = ob.modifiers.new('bool', 'BOOLEAN')
    mod.operation = op
    mod.object = cutter
    try:
        mod.solver = 'EXACT'
    except Exception:
        pass
    dg = bpy.context.evaluated_depsgraph_get()
    ev = ob.evaluated_get(dg)
    me = bpy.data.meshes.new_from_object(ev)
    old = ob.data
    ob.modifiers.remove(mod)
    ob.data = me
    me.name = old.name
    bpy.data.meshes.remove(old)
    if remove_cutter:
        bpy.data.objects.remove(cutter, do_unlink=True)
    return ob


def uv_cyl(ob, region=(0, 0, 1, 1), center=None, pad=0.01):
    """Cylindrical projection: u = angle around Z, v = height (0 base .. 1 top). Faces that
    straddle the seam are shifted so they don't smear across the whole region."""
    me = ob.data
    if not me.uv_layers:
        me.uv_layers.new(name='UVMap')
    uvl = me.uv_layers.active.data
    co = np.array([v.co[:] for v in me.vertices])
    c = co.mean(0) if center is None else np.array(center)
    z0, z1 = co[:, 2].min(), co[:, 2].max()
    u0, v0, u1, v1 = region
    u0 += pad; v0 += pad; u1 -= pad; v1 -= pad
    for p in me.polygons:
        us, vs = [], []
        for li in p.loop_indices:
            q = me.vertices[me.loops[li].vertex_index].co
            a = (math.atan2(q.y - c[1], q.x - c[0]) / (2 * math.pi)) % 1.0
            us.append(a); vs.append((q.z - z0) / max(z1 - z0, 1e-4))
        if max(us) - min(us) > 0.5:
            us = [u if u > 0.5 else u + 1.0 for u in us]
            us = [u - 1.0 if min(us) > 1.0 else u for u in us]
            us = [min(u, 0.999) for u in us]
        for li, uu, vv in zip(p.loop_indices, us, vs):
            uvl[li].uv = (u0 + (u1 - u0) * uu, v0 + (v1 - v0) * vv)
    return ob


def emissive_card(name, loc, size, color, strength, image=None, rot=(math.pi / 2, 0, 0), alpha=True):
    """Soft unlit-ish sprite (glow / mist / moon halo) - scene-only helper (material 'glow')."""
    m = bpy.data.materials.new(name)
    nt = m.node_tree
    for n in list(nt.nodes):
        nt.nodes.remove(n)
    out = nt.nodes.new('ShaderNodeOutputMaterial')
    em = nt.nodes.new('ShaderNodeEmission')
    em.inputs['Color'].default_value = (*color, 1)
    em.inputs['Strength'].default_value = strength
    tr = nt.nodes.new('ShaderNodeBsdfTransparent')
    mix = nt.nodes.new('ShaderNodeMixShader')
    if image is not None:
        ti = nt.nodes.new('ShaderNodeTexImage'); ti.image = image
        nt.links.new(ti.outputs['Alpha'], mix.inputs['Fac'])
    else:
        mix.inputs['Fac'].default_value = 1.0
    nt.links.new(tr.outputs[0], mix.inputs[1]); nt.links.new(em.outputs[0], mix.inputs[2])
    nt.links.new(mix.outputs[0], out.inputs['Surface'])
    bm = bmesh.new()
    bmesh.ops.create_grid(bm, x_segments=1, y_segments=1, size=0.5)
    ob = obj_from_bm(name, bm, m)
    ob.scale = (size[0], size[1], 1); ob.location = loc; ob.rotation_euler = rot
    apply(ob)
    ob.data.uv_layers.new(name='UVMap')
    uvl = ob.data.uv_layers.active.data
    for p in ob.data.polygons:
        for li in p.loop_indices:
            v = ob.data.vertices[ob.data.loops[li].vertex_index].co
            uvl[li].uv = (0, 0)
    # proper 0..1 UVs from local grid
    co = [ob.data.vertices[ob.data.loops[li].vertex_index].co for li in range(len(ob.data.loops))]
    import numpy as _np
    arr = _np.array([c[:] for c in co])
    lo, hi = arr.min(0), arr.max(0)
    ext = _np.maximum(hi - lo, 1e-6)
    axes = (0 if ext[0] > 1e-3 else 1, 2 if ext[2] > 1e-3 else 1)
    for li, c in enumerate(arr):
        uvl[li].uv = ((c[axes[0]] - lo[axes[0]]) / ext[axes[0]], (c[axes[1]] - lo[axes[1]]) / ext[axes[1]])
    ob.visible_shadow = False
    return ob


def half_disc(name, r, thick, center, mat=None, segs=12):
    """Semicircular slab (arched door/window tops), facing -Y, flat side down."""
    cx, cy, cz = center
    verts = []
    for side in (-1, 1):
        y = cy + side * thick / 2
        verts.append((cx, y, cz))
        for i in range(segs + 1):
            a = math.pi * i / segs
            verts.append((cx + r * math.cos(a), y, cz + r * math.sin(a)))
    n = segs + 2
    faces = []
    for i in range(segs):
        faces.append((0, i + 2, i + 1))                 # front fan (normal -Y)
        faces.append((n, n + i + 1, n + i + 2))         # back fan
        faces.append((i + 1, i + 2, n + i + 2, n + i + 1))
    faces.append((0, 1, n + 1, n)); faces.append((0, n, n + segs + 1, segs + 1))
    ob = obj_from_pydata(name, verts, faces, mat=mat, smooth=False)
    bm = bmesh.new(); bm.from_mesh(ob.data)
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    bm.to_mesh(ob.data); bm.free()
    return ob
