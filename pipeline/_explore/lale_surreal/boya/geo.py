"""Boya: small geometry helpers (lofts, tubes, splines) for the painted figure. Pure bpy + mathutils."""
import math

import bpy
from mathutils import Vector, Matrix

X, Y, Z = Vector((1, 0, 0)), Vector((0, 1, 0)), Vector((0, 0, 1))


def V(p):
    return Vector(p)


def mesh_obj(name, verts, faces, mats, smooth=True, mat_idx=None):
    me = bpy.data.meshes.new(name)
    me.from_pydata([tuple(v) for v in verts], [], faces)
    me.validate(clean_customdata=False)
    me.update()
    ob = bpy.data.objects.new(name, me)
    bpy.context.scene.collection.objects.link(ob)
    for m in (mats if isinstance(mats, (list, tuple)) else [mats]):
        me.materials.append(m)
    for i, p in enumerate(me.polygons):
        p.use_smooth = smooth
        if mat_idx is not None:
            p.material_index = mat_idx[i]
    return ob


def loft(rows, closed=True, cap_start=False, cap_end=False):
    """rows: list of rings (lists of Vector, all the same length). Returns verts, faces."""
    n = len(rows[0])
    verts = [v for r in rows for v in r]
    faces = []
    m = n if closed else n - 1
    for i in range(len(rows) - 1):
        for j in range(m):
            a = i * n + j
            b = i * n + (j + 1) % n
            faces.append((a, b, b + n, a + n))
    if cap_start and closed:
        faces.append(tuple(reversed(range(n))))
    if cap_end and closed:
        k = (len(rows) - 1) * n
        faces.append(tuple(range(k, k + n)))
    return verts, faces


def frame_for(d, hint=None):
    """Two unit vectors perpendicular to d."""
    d = d.normalized()
    h = hint if hint is not None else (Z if abs(d.z) < 0.9 else X)
    u = (h - d * h.dot(d))
    if u.length < 1e-6:
        u = Y - d * Y.dot(d)
    u.normalize()
    w = d.cross(u).normalized()
    return u, w


def tube(points, radii, sides=8, hint=None, scale_w=None, cap=True):
    """A tube through points with per-point radii (ellipse: radius along u, radius*scale_w along w).
    Rings are oriented by parallel transport starting from `hint`."""
    pts = [V(p) for p in points]
    rows = []
    u_prev = None
    for i, p in enumerate(pts):
        if i == 0:
            d = pts[1] - pts[0]
        elif i == len(pts) - 1:
            d = pts[-1] - pts[-2]
        else:
            d = (pts[i + 1] - pts[i - 1])
        d.normalize()
        if u_prev is None:
            u, w = frame_for(d, hint)
        else:
            u = u_prev - d * u_prev.dot(d)
            if u.length < 1e-6:
                u, w = frame_for(d, hint)
            else:
                u.normalize()
            w = d.cross(u).normalized()
        u_prev = u
        r = radii[i]
        sw = scale_w[i] if scale_w is not None else 1.0
        rows.append([p + u * (r * math.cos(2 * math.pi * k / sides)) + w * (r * sw * math.sin(2 * math.pi * k / sides))
                     for k in range(sides)])
    verts, faces = loft(rows, True, cap, cap)
    return verts, faces


def catmull(points, samples_per_seg=12):
    p = [V(q) for q in points]
    p = [p[0] * 2 - p[1]] + p + [p[-1] * 2 - p[-2]]
    out = []
    for i in range(1, len(p) - 2):
        p0, p1, p2, p3 = p[i - 1], p[i], p[i + 1], p[i + 2]
        for s in range(samples_per_seg):
            t = s / samples_per_seg
            t2, t3 = t * t, t * t * t
            out.append(0.5 * ((2 * p1) + (-p0 + p2) * t + (2 * p0 - 5 * p1 + 4 * p2 - p3) * t2 + (-p0 + 3 * p1 - 3 * p2 + p3) * t3))
    out.append(p[-2])
    return out


def resample(poly, n):
    L = [0.0]
    for i in range(1, len(poly)):
        L.append(L[-1] + (poly[i] - poly[i - 1]).length)
    tot = L[-1] or 1.0
    out = []
    j = 0
    for k in range(n):
        s = tot * k / (n - 1)
        while j < len(L) - 2 and L[j + 1] < s:
            j += 1
        seg = (L[j + 1] - L[j]) or 1.0
        t = (s - L[j]) / seg
        out.append(poly[j].lerp(poly[j + 1], min(max(t, 0.0), 1.0)))
    return out


def spline_ring(ctrl, n):
    return resample(catmull(ctrl, 16), n)


def curve_obj(name, points, bevel, mat, closed=False, res=2, taper=None):
    cu = bpy.data.curves.new(name, 'CURVE')
    cu.dimensions = '3D'
    cu.resolution_u = res
    cu.bevel_depth = bevel
    cu.bevel_resolution = 2
    cu.use_fill_caps = True
    sp = cu.splines.new('NURBS' if closed else 'BEZIER')
    if closed:
        sp.points.add(len(points) - 1)
        for i, p in enumerate(points):
            sp.points[i].co = (p[0], p[1], p[2], 1.0)
            if taper:
                sp.points[i].radius = taper[i]
        sp.use_cyclic_u = True
        sp.order_u = 4
    else:
        sp.bezier_points.add(len(points) - 1)
        for i, p in enumerate(points):
            bp = sp.bezier_points[i]
            bp.co = p
            bp.handle_left_type = 'AUTO'
            bp.handle_right_type = 'AUTO'
            if taper:
                bp.radius = taper[i]
    ob = bpy.data.objects.new(name, cu)
    bpy.context.scene.collection.objects.link(ob)
    cu.materials.append(mat)
    return ob
