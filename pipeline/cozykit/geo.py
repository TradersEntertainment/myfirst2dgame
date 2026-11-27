"""Blender geometry for asset generators (bpy 5.3).

Every function builds mesh data directly in its final place (transforms are kept applied, object
matrices stay identity) and returns a linked object tagged with a material SLOT name
(ob['cozy_slot'], default 'opaque'). `merge(parts, ...)` joins all parts into ONE mesh object
whose material slots follow the asset's declared slot order. Parts carry a 'UVMap' layer, so
every part either projects UVs into an atlas region (uv_box, uv_cyl, uv_fill) or builds them
(lathe, tube, cards).

Authoring space is Blender B: +X right, +Z up, FRONT TOWARD -Y (the camera), metres, origin on
the ground at the footprint centre. (TECH_SPEC 3.)
"""
import math

import bpy          # noqa: F401  (import bpy before bmesh: bpy 5.3 pitfall 1)
import bmesh
import numpy as np
from mathutils import Matrix, Vector, noise

UV = 'UVMap'


# ---------------------------------------------------------------------------------------------
# scene
# ---------------------------------------------------------------------------------------------

def reset_scene():
    bpy.ops.wm.read_factory_settings(use_empty=True)


def link(ob):
    bpy.context.scene.collection.objects.link(ob)
    return ob


def tag(ob, slot):
    ob['cozy_slot'] = slot
    return ob


def slot_of(ob):
    return ob.get('cozy_slot', 'opaque')


def obj_from_bm(name, bm, slot='opaque'):
    me = bpy.data.meshes.new(name)
    bm.to_mesh(me)
    bm.free()
    ob = link(bpy.data.objects.new(name, me))
    return tag(ob, slot)


def obj_from_pydata(name, verts, faces, uvs=None, slot='opaque', smooth=True):
    """uvs: one (u, v) per face corner, in face order."""
    me = bpy.data.meshes.new(name)
    me.from_pydata([tuple(v) for v in verts], [], [tuple(f) for f in faces])
    uvl = me.uv_layers.new(name=UV)
    if uvs is not None:
        flat = np.asarray(uvs, np.float32).reshape(-1)
        if len(flat) != len(me.loops) * 2:
            raise ValueError('%s: %d uv values for %d loops' % (name, len(flat) // 2, len(me.loops)))
        uvl.data.foreach_set('uv', flat)
    me.update()
    ob = link(bpy.data.objects.new(name, me))
    if smooth:
        me.shade_smooth()
    return tag(ob, slot)


def _finish(ob, sharp_deg=50):
    ob.data.shade_smooth()
    if sharp_deg:
        ob.data.set_sharp_from_angle(angle=math.radians(sharp_deg))
    if not ob.data.uv_layers:
        ob.data.uv_layers.new(name=UV)
    return ob


# ---------------------------------------------------------------------------------------------
# transforms (always baked into the mesh data)
# ---------------------------------------------------------------------------------------------

def apply(ob):
    mw = ob.matrix_basis.copy()
    ob.data.transform(mw)
    ob.matrix_basis = Matrix.Identity(4)
    if mw.determinant() < 0:
        ob.data.flip_normals()
    return ob


def move(ob, loc=(0, 0, 0), rot=(0, 0, 0), scale=(1, 1, 1), pivot=(0, 0, 0)):
    """Transform mesh data about a pivot: scale, then rotate (X, Y, Z euler), then translate."""
    P = Matrix.Translation(Vector(pivot))
    R = Matrix.Rotation(rot[2], 4, 'Z') @ Matrix.Rotation(rot[1], 4, 'Y') @ Matrix.Rotation(rot[0], 4, 'X')
    M = Matrix.Translation(Vector(loc)) @ P @ R @ Matrix.Diagonal((*scale, 1)) @ P.inverted()
    ob.data.transform(M)
    if M.determinant() < 0:
        ob.data.flip_normals()
    ob.data.update()
    return ob


_NV_OFFS = (Vector((0.0, 0.0, 0.0)), Vector((31.416, -47.853, 12.679)), Vector((-63.94, 18.71, -52.43)))


def noise_vec(p):
    """Deterministic noise vector in about [-1, 1]^3. Do NOT use mathutils.noise.noise_vector: it
    reads hidden global state (it changes after read_factory_settings and between processes), which
    breaks byte-stable output (bpy pitfall 12). Scalar noise.noise is stable."""
    return Vector([noise.noise(p + o) for o in _NV_OFFS])


def wonk(ob, amp=0.03, freq=0.8, seed=0, lean=(0.0, 0.0), zmin=None, sag=0.0):
    """Hand-made wobble: low-frequency noise displacement, a lean (shear proportional to height)
    and an optional sag of the top. ART_DIRECTION rule 4: no perfectly straight long edges."""
    off = Vector((seed * 13.1, seed * 5.7, seed * 2.3))
    zs = [v.co.z for v in ob.data.vertices]
    if not zs:
        return ob
    z0 = min(zs) if zmin is None else zmin
    z1 = max(zs)
    xs = [v.co.x for v in ob.data.vertices]
    xc, xw = (min(xs) + max(xs)) / 2, max((max(xs) - min(xs)) / 2, 1e-4)
    for v in ob.data.vertices:
        p = v.co.copy()
        d = noise_vec(p * freq + off)
        h = p.z - z0
        s = -sag * (1 - ((p.x - xc) / xw) ** 2) * (h / max(z1 - z0, 1e-4)) if sag else 0.0
        v.co = p + d * amp + Vector((lean[0] * h, lean[1] * h, s))
    ob.data.update()
    return ob


# ---------------------------------------------------------------------------------------------
# solids
# ---------------------------------------------------------------------------------------------

def box(name, size, loc=(0, 0, 0), bevel=0.04, segs=2, slot='opaque', rot=(0, 0, 0)):
    """Bevelled box. Bevel is clamped to 45 % of the smallest side."""
    bm = bmesh.new()
    bmesh.ops.create_cube(bm, size=1.0)
    bmesh.ops.scale(bm, vec=Vector(size), verts=bm.verts)
    if bevel > 0:
        bmesh.ops.bevel(bm, geom=list(bm.edges) + list(bm.verts), offset=min(bevel, min(size) * 0.45),
                        segments=segs, affect='EDGES', profile=0.5)
    ob = obj_from_bm(name, bm, slot)
    move(ob, loc=loc, rot=rot)
    return _finish(ob)


def sphere(name, radius=0.5, loc=(0, 0, 0), scale=(1, 1, 1), segs=16, rings=10, slot='opaque', rot=(0, 0, 0)):
    bm = bmesh.new()
    bmesh.ops.create_uvsphere(bm, u_segments=segs, v_segments=rings, radius=radius)
    ob = obj_from_bm(name, bm, slot)
    move(ob, loc=loc, rot=rot, scale=scale)
    return _finish(ob, 0)


def cyl(name, r1, r2, depth, loc=(0, 0, 0), segs=12, slot='opaque', rot=(0, 0, 0), bevel=0.0, cap=True):
    """Cone / cylinder along Z centred on loc, optional rim bevel."""
    bm = bmesh.new()
    bmesh.ops.create_cone(bm, cap_ends=cap, cap_tris=False, segments=segs, radius1=r1, radius2=r2, depth=depth)
    if bevel > 0:
        rim = [e for e in bm.edges if len(e.link_faces) == 2 and e.link_faces[0].normal.dot(e.link_faces[1].normal) < 0.5]
        bmesh.ops.bevel(bm, geom=rim, offset=bevel, segments=2, affect='EDGES', profile=0.5)
    ob = obj_from_bm(name, bm, slot)
    move(ob, loc=loc, rot=rot)
    return _finish(ob)


def torus(name, R, r, loc=(0, 0, 0), rot=(0, 0, 0), seg=16, rseg=8, slot='opaque', scale=(1, 1, 1), arc=1.0):
    verts, faces = [], []
    closed = arc >= 1.0
    nseg = seg if closed else seg + 1
    for i in range(nseg):
        a = 2 * math.pi * arc * i / seg
        for j in range(rseg):
            b = 2 * math.pi * j / rseg
            verts.append(((R + r * math.cos(b)) * math.cos(a), (R + r * math.cos(b)) * math.sin(a), r * math.sin(b)))
    for i in range(seg):
        i2 = (i + 1) % nseg
        for j in range(rseg):
            faces.append((i * rseg + j, i2 * rseg + j, i2 * rseg + (j + 1) % rseg, i * rseg + (j + 1) % rseg))
    ob = obj_from_pydata(name, verts, faces, slot=slot)
    move(ob, loc=loc, rot=rot, scale=scale)
    return ob


def lathe(name, profile, segs=16, loc=(0, 0, 0), slot='opaque', region=None, scale=(1, 1, 1), rot=(0, 0, 0),
          close_top=True, close_bottom=True, sharp_deg=60, facing='out'):
    """Surface of revolution with built-in UVs. profile: [(radius, z)] bottom -> top.
    u runs around (seam column duplicated), v along the profile length (0 bottom .. 1 top, i.e.
    'height as v' so painted top-light gradients and base dirt land right), squeezed into region."""
    u0, v0, u1, v1 = region or (0, 0, 1, 1)
    n = len(profile)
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
            a = i * n + j
            b = (i + 1) * n + j
            faces.append((a, b, b + 1, a + 1))
            for (ii, jj) in ((i, j), (i + 1, j), (i + 1, j + 1), (i, j + 1)):
                uvs.append((u0 + (u1 - u0) * ii / segs, v0 + (v1 - v0) * L[jj] / tot))

    def cap(j, top):
        if profile[j][0] < 1e-4:
            return
        c = len(verts)
        verts.append((0, 0, profile[j][1]))
        vv = v0 + (v1 - v0) * L[j] / tot
        for i in range(segs):
            a = i * n + j
            b = (i + 1) * n + j
            faces.append((a, b, c) if top else (b, a, c))
            uvs.extend([(u0 + (u1 - u0) * i / segs, vv), (u0 + (u1 - u0) * (i + 1) / segs, vv),
                        (u0 + (u1 - u0) * (i + 0.5) / segs, vv)])
    if close_top:
        cap(n - 1, True)
    if close_bottom:
        cap(0, False)
    ob = obj_from_pydata(name, verts, faces, uvs, slot)
    bm = bmesh.new()
    bm.from_mesh(ob.data)
    bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=1e-5)
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    score = 0.0
    for f in bm.faces:
        c = f.calc_center_median()
        radial = Vector((c.x, c.y, 0.0))
        if radial.length > 1e-6:
            score += f.normal.dot(radial.normalized()) * f.calc_area()
    if (score < 0) == (facing == 'out'):
        bmesh.ops.reverse_faces(bm, faces=bm.faces)
    bm.to_mesh(ob.data)
    bm.free()
    move(ob, loc=loc, rot=rot, scale=scale)
    return _finish(ob, sharp_deg)


def tube(name, pts, radii, sides=8, slot='opaque', region=None, cap_end=True, cap_start=False):
    """Generalised cylinder along a polyline (branches, stems, tails, straps); v runs along it."""
    u0, v0, u1, v1 = region or (0, 0, 1, 1)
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
            verts.append(p + (side * math.cos(a) + up * math.sin(a)) * radii[i])
    for i in range(n - 1):
        for k in range(sides):
            a = i * (sides + 1) + k
            b = (i + 1) * (sides + 1) + k
            faces.append((a, a + 1, b + 1, b))
            for (ii, kk) in ((i, k), (i, k + 1), (i + 1, k + 1), (i + 1, k)):
                uvs.append((u0 + (u1 - u0) * kk / sides, v0 + (v1 - v0) * L[ii] / tot))
    if cap_end:
        c = len(verts)
        verts.append(pts[-1] + (pts[-1] - pts[-2]).normalized() * radii[-1] * 0.5)
        base = (n - 1) * (sides + 1)
        for k in range(sides):
            faces.append((base + k, base + k + 1, c))
            uvs.extend([(u0, v1), (u0, v1), (u0, v1)])
    if cap_start:
        c = len(verts)
        verts.append(pts[0] - (pts[1] - pts[0]).normalized() * radii[0] * 0.3)
        for k in range(sides):
            faces.append((k + 1, k, c))
            uvs.extend([(u0, v0), (u0, v0), (u0, v0)])
    ob = obj_from_pydata(name, verts, faces, uvs, slot)
    bm = bmesh.new()
    bm.from_mesh(ob.data)
    bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=1e-6)
    bm.to_mesh(ob.data)
    bm.free()
    ob.data.shade_smooth()
    return ob


def blob(name, radius=1.0, loc=(0, 0, 0), scale=(1, 1, 1), seed=0, subdiv=2, rough=0.25, flatten_base=True,
         slot='opaque'):
    """Soft lumpy volume (stones, cushions, cat bodies): icosphere displaced by low-frequency noise,
    optionally with a flat contact base. The landform specialist owns rocks proper (style A)."""
    bm = bmesh.new()
    bmesh.ops.create_icosphere(bm, subdivisions=subdiv, radius=radius)
    off = Vector((seed * 7.31, seed * 3.17, seed * 1.93))
    for v in bm.verts:
        n = v.co.normalized()
        d = noise.noise(n * 1.3 + off) * rough + noise.noise(n * 3.1 + off) * rough * 0.35
        v.co = n * radius * (1 + d)
    for v in bm.verts:
        v.co = Vector((v.co.x * scale[0], v.co.y * scale[1], v.co.z * scale[2]))
        lim = -radius * scale[2] * 0.55
        if flatten_base and v.co.z < lim:
            v.co.z = lim + (v.co.z - lim) * 0.15
    ob = obj_from_bm(name, bm, slot)
    move(ob, loc=loc)
    return _finish(ob, 0)


def half_disc(name, r, thick, center, slot='opaque', segs=12):
    """Semicircular slab facing -Y, flat side down (arched door / window tops). bpy pitfall 7:
    a rotated cylinder used as an arch rendered black in the prototype; this explicit slab is the
    workaround."""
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
        faces.append((0, i + 2, i + 1))
        faces.append((n, n + i + 1, n + i + 2))
        faces.append((i + 1, i + 2, n + i + 2, n + i + 1))
    faces.append((0, 1, n + 1, n))
    faces.append((0, n, n + segs + 1, segs + 1))
    ob = obj_from_pydata(name, verts, faces, slot=slot, smooth=False)
    bm = bmesh.new()
    bm.from_mesh(ob.data)
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    bm.to_mesh(ob.data)
    bm.free()
    return ob


def boolean(ob, cutter, op='DIFFERENCE'):
    """Exact boolean, kept as plain mesh data; the cutter is deleted. bpy pitfall 6: the result of
    new_from_object can carry an EMPTY material slot (from the cutter) that crashes the glTF
    exporter, so all material slots are cleared here (merge assigns the real ones)."""
    mod = ob.modifiers.new('bool', 'BOOLEAN')
    mod.operation = op
    mod.object = cutter
    mod.solver = 'EXACT'
    dg = bpy.context.evaluated_depsgraph_get()
    me = bpy.data.meshes.new_from_object(ob.evaluated_get(dg))
    old = ob.data
    ob.modifiers.remove(mod)
    ob.data = me
    keep = old.name
    bpy.data.meshes.remove(old)
    me.name = keep
    bpy.data.objects.remove(cutter, do_unlink=True)
    me.materials.clear()
    if not me.uv_layers:
        me.uv_layers.new(name=UV)
    return ob


# ---------------------------------------------------------------------------------------------
# UVs into atlas regions
# ---------------------------------------------------------------------------------------------

def _uvl(ob):
    me = ob.data
    if not me.uv_layers:
        me.uv_layers.new(name=UV)
    return me.uv_layers[0].data


def uv_box(ob, region=(0, 0, 1, 1), bounds=None, keep_aspect=True, pad=0.01, scale=1.0):
    """Per-face box projection squeezed into an atlas region. Side faces get u along the face and
    v = HEIGHT (normalised to the part bounds), so a painted top-light ramp and base dirt land
    right. scale < 1 uses a smaller window of the region (bigger texels: chunkier strokes)."""
    me = ob.data
    uvl = _uvl(ob)
    co = np.array([v.co[:] for v in me.vertices]) if len(me.vertices) else np.zeros((1, 3))
    lo = np.array(bounds[0]) if bounds else co.min(0)
    hi = np.array(bounds[1]) if bounds else co.max(0)
    ext = np.maximum(hi - lo, 1e-4)
    u0, v0, u1, v1 = region
    u0 += pad
    v0 += pad
    u1 -= pad
    v1 -= pad
    for p in me.polygons:
        ax = int(np.argmax(np.abs(p.normal[:])))
        iu, iv = ((1, 2), (0, 2), (0, 1))[ax]
        su, sv = ext[iu], ext[iv]
        if keep_aspect:
            su = sv = max(su, sv)
        for li in p.loop_indices:
            c = me.vertices[me.loops[li].vertex_index].co
            uu = (c[iu] - lo[iu]) / su * scale
            vv = (c[iv] - lo[iv]) / sv * scale
            uvl[li].uv = (u0 + (u1 - u0) * min(max(uu, 0), 1), v0 + (v1 - v0) * min(max(vv, 0), 1))
    return ob


def uv_fill(ob, region):
    """Map the whole part into the middle of a small swatch cell (flat painted colour + ramp)."""
    u0, v0, u1, v1 = region
    return uv_box(ob, (u0 + (u1 - u0) * 0.1, v0 + (v1 - v0) * 0.1, u1 - (u1 - u0) * 0.1, v1 - (v1 - v0) * 0.1),
                  keep_aspect=False, pad=0)


def uv_cyl(ob, region=(0, 0, 1, 1), center=None, pad=0.01, z_range=None):
    """Cylindrical projection: u = angle around Z, v = height (0 base .. 1 top). Faces across the
    seam are shifted so they do not smear across the region."""
    me = ob.data
    uvl = _uvl(ob)
    co = np.array([v.co[:] for v in me.vertices])
    c = co.mean(0) if center is None else np.array(center)
    z0, z1 = z_range or (co[:, 2].min(), co[:, 2].max())
    u0, v0, u1, v1 = region
    u0 += pad
    v0 += pad
    u1 -= pad
    v1 -= pad
    for p in me.polygons:
        us, vs = [], []
        for li in p.loop_indices:
            q = me.vertices[me.loops[li].vertex_index].co
            us.append((math.atan2(q.y - c[1], q.x - c[0]) / (2 * math.pi)) % 1.0)
            vs.append(min(max((q.z - z0) / max(z1 - z0, 1e-4), 0), 1))
        if max(us) - min(us) > 0.5:
            us = [u if u > 0.5 else u + 1.0 for u in us]
            us = [u - 1.0 if min(us) > 1.0 else u for u in us]
            us = [min(u, 0.999) for u in us]
        for li, uu, vv in zip(p.loop_indices, us, vs):
            uvl[li].uv = (u0 + (u1 - u0) * uu, v0 + (v1 - v0) * vv)
    return ob


# ---------------------------------------------------------------------------------------------
# merging parts into the one exported object
# ---------------------------------------------------------------------------------------------

def tri_count(ob):
    return sum(len(p.vertices) - 2 for p in ob.data.polygons)


def merge(parts, name, materials):
    """Join parts into ONE mesh object named `name`.

    materials: ordered {slot_name: bpy Material}; the order becomes the glTF material order.
    Each part's slot comes from ob['cozy_slot']. Every part gets the full material list so the
    join keeps that order; polygons are assigned their part's slot index. Unused slots are an
    error (declare only what you use)."""
    parts = [p for p in parts if p is not None]
    if not parts:
        raise ValueError('merge: no parts')
    slots = list(materials)
    used = set()
    for p in parts:
        s = slot_of(p)
        if s not in materials:
            raise ValueError('%s: part %s uses slot %r, declared slots are %s' % (name, p.name, s, slots))
        if p.matrix_basis != Matrix.Identity(4):
            apply(p)
        me = p.data
        if not me.uv_layers:
            raise ValueError('%s: part %s has no UVs' % (name, p.name))
        if me.uv_layers[0].name != UV:
            me.uv_layers[0].name = UV
        while len(me.uv_layers) > 1:
            me.uv_layers.remove(me.uv_layers[-1])
        me.materials.clear()
        for s2 in slots:
            me.materials.append(materials[s2])
        idx = slots.index(s)
        for poly in me.polygons:
            poly.material_index = idx
        used.add(s)
    unused = [s for s in slots if s not in used]
    if unused:
        raise ValueError('%s: declared slots %s are not used by any part' % (name, unused))
    ctx = bpy.context
    for o in ctx.scene.objects:
        o.select_set(False)
    for o in parts:
        o.select_set(True)
    ctx.view_layer.objects.active = parts[0]
    if len(parts) > 1:
        with ctx.temp_override(active_object=parts[0], selected_editable_objects=parts, selected_objects=parts):
            bpy.ops.object.join()
    ob = parts[0]
    ob.name = name
    ob.data.name = name
    for k in list(ob.keys()):
        del ob[k]
    if [m.name for m in ob.data.materials] != [materials[s].name for s in slots]:
        raise RuntimeError('%s: material order after join is %r' % (name, [m.name for m in ob.data.materials]))
    return ob


def bounds(ob):
    co = np.array([v.co[:] for v in ob.data.vertices])
    return co.min(0), co.max(0)


def ground(ob, z=0.0):
    """Translate so the lowest vertex sits at z (default: on the ground)."""
    lo, _ = bounds(ob)
    move(ob, loc=(0, 0, z - lo[2]))
    return ob
