"""Small geometry helpers for the Serbest direction (bpy + bmesh only; no generated humans).

Everything is built from lofted rings: a ring is (centre, u, v, ru, rv) sampled at N points, optionally
with a radial function (folds). Tubes close at their ends; panels (cloth) stay open and are given a
thickness by a Solidify modifier. A Subdivision modifier smooths everything.
"""
import math

import bmesh
import bpy
from mathutils import Vector, Matrix


def V(p):
    return Vector(p)


def ortho(ref, t):
    """ref made perpendicular to t, normalised (falls back to another axis when parallel)."""
    t = t.normalized()
    u = ref - t * ref.dot(t)
    if u.length < 1e-5:
        alt = Vector((1, 0, 0)) if abs(t.x) < 0.9 else Vector((0, 1, 0))
        u = alt - t * alt.dot(t)
    return u.normalized()


def _obj(name, me, mat=None, subd=1, smooth=True):
    if smooth:
        for p in me.polygons:
            p.use_smooth = True
    ob = bpy.data.objects.new(name, me)
    bpy.context.scene.collection.objects.link(ob)
    if mat is not None:
        ob.data.materials.append(mat)
    if subd:
        m = ob.modifiers.new('subd', 'SUBSURF')
        m.levels = subd
        m.render_levels = subd
    return ob


def tube(name, pts, radii, mat, ref=Vector((0, 1, 0)), n=12, cap=True, subd=1, radial=None, flat=None):
    """A tube through pts. radii: list of r or (r_u, r_v) where u is the ref direction (side) and v the
    other. radial(i, k, theta) -> extra radius. flat: optional list of v-axis vectors (overrides)."""
    pts = [V(p) for p in pts]
    bm = bmesh.new()
    rings = []
    for i, c in enumerate(pts):
        if i == 0:
            t = pts[1] - pts[0]
        elif i == len(pts) - 1:
            t = pts[-1] - pts[-2]
        else:
            t = (pts[i + 1] - pts[i - 1])
        u = ortho(V(ref), t)
        v = t.normalized().cross(u)
        r = radii[i]
        ru, rv = (r, r) if not isinstance(r, (tuple, list)) else r
        ring = []
        for k in range(n):
            th = 2 * math.pi * k / n
            extra = radial(i, k, th) if radial else 0.0
            p = c + u * (math.cos(th) * (ru + extra)) + v * (math.sin(th) * (rv + extra))
            ring.append(bm.verts.new(p))
        rings.append(ring)
    for a, b in zip(rings, rings[1:]):
        for k in range(n):
            bm.faces.new((a[k], a[(k + 1) % n], b[(k + 1) % n], b[k]))
    if cap:
        for ring, rev in ((rings[0], True), (rings[-1], False)):
            c = bm.verts.new(sum((v.co for v in ring), Vector()) / n)
            for k in range(n):
                f = (ring[k], ring[(k + 1) % n], c)
                bm.faces.new(f[::-1] if rev else f)
    me = bpy.data.meshes.new(name)
    bm.to_mesh(me)
    bm.free()
    return _obj(name, me, mat, subd)


def grid_panel(name, rows, mat, thickness=0.012, subd=2, weld=None):
    """rows: list of lists of points (all the same length). Quads between consecutive rows; a Solidify
    modifier gives it thickness (cloth). weld: merge distance for coincident vertices (a closed vent top)."""
    bm = bmesh.new()
    vr = [[bm.verts.new(V(p)) for p in r] for r in rows]
    for a, b in zip(vr, vr[1:]):
        for k in range(len(a) - 1):
            bm.faces.new((a[k], a[k + 1], b[k + 1], b[k]))
    if weld:
        bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=weld)
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    me = bpy.data.meshes.new(name)
    bm.to_mesh(me)
    bm.free()
    ob = _obj(name, me, mat, 0)
    s = ob.modifiers.new('solid', 'SOLIDIFY')
    s.thickness = thickness
    s.offset = 0.0
    if subd:
        m = ob.modifiers.new('subd', 'SUBSURF')
        m.levels = subd
        m.render_levels = subd
    return ob


def catmull(pts, samples, closed=False):
    """Centripetal-ish (uniform) Catmull-Rom through pts, sampled evenly in parameter."""
    P = [V(p) for p in pts]
    n = len(P)
    segs = n if closed else n - 1
    out = []
    for s in range(samples):
        t = s / (samples - 1) * segs if not closed else s / samples * segs
        i = min(int(t), segs - 1)
        f = t - i
        if closed:
            p0, p1, p2, p3 = P[(i - 1) % n], P[i % n], P[(i + 1) % n], P[(i + 2) % n]
        else:
            p0 = P[max(i - 1, 0)]
            p1 = P[i]
            p2 = P[min(i + 1, n - 1)]
            p3 = P[min(i + 2, n - 1)]
        f2, f3 = f * f, f * f * f
        out.append(0.5 * ((2 * p1) + (-p0 + p2) * f + (2 * p0 - 5 * p1 + 4 * p2 - p3) * f2 + (-p0 + 3 * p1 - 3 * p2 + p3) * f3))
    return out


def ellipsoid(name, centre, axes, radii, mat, seg=32, rings=20, subd=1, deform=None):
    """An ellipsoid with local axes (f, s, u) and radii (rf, rs, ru). deform(x, y, z) -> (x, y, z) in local
    metres lets a sculpt act before it is placed."""
    bpy.ops.mesh.primitive_uv_sphere_add(radius=1.0, segments=seg, ring_count=rings, location=(0, 0, 0))
    ob = bpy.context.active_object
    ob.name = name
    me = ob.data
    f, s, u = [V(a).normalized() for a in axes]
    C = V(centre)
    for v in me.vertices:
        x, y, z = v.co.x * radii[0], v.co.y * radii[1], v.co.z * radii[2]
        if deform:
            x, y, z = deform(x, y, z)
        v.co = C + f * x + s * y + u * z
    for p in me.polygons:
        p.use_smooth = True
    if mat is not None:
        me.materials.append(mat)
    if subd:
        m = ob.modifiers.new('subd', 'SUBSURF')
        m.levels = subd
        m.render_levels = subd
    return ob


def box_between(name, a, b, w, h, mat, up=Vector((0, 0, 1)), subd=0, bevel=0.0):
    """A box from a to b (length axis), w across (side), h along up."""
    a, b = V(a), V(b)
    d = b - a
    L = d.length
    t = d.normalized()
    uu = ortho(V(up), t)
    s = t.cross(uu)
    bpy.ops.mesh.primitive_cube_add(size=1.0)
    ob = bpy.context.active_object
    ob.name = name
    M = Matrix((t, s, uu)).transposed()
    ob.matrix_world = Matrix.Translation((a + b) / 2) @ M.to_4x4() @ Matrix.Diagonal((L, w, h, 1.0))
    if mat is not None:
        ob.data.materials.append(mat)
    if bevel:
        m = ob.modifiers.new('bev', 'BEVEL')
        m.width = bevel
        m.segments = 3
    if subd:
        m = ob.modifiers.new('subd', 'SUBSURF')
        m.levels = subd
        m.render_levels = subd
    return ob


def rot_about(v, axis, ang):
    return Matrix.Rotation(ang, 3, V(axis).normalized()) @ V(v)
