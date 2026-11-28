"""Mermer: small geometry helpers (no Unreal, plain bpy + mathutils). Lofts, tubes, splines, meshes."""
import math

import bpy
from mathutils import Vector

UP = Vector((0, 0, 1))


def V(p):
    return Vector(p)


def lerp(a, b, t):
    return a + (b - a) * t


def smooth(t):
    t = max(0.0, min(1.0, t))
    return t * t * (3 - 2 * t)


def catmull(pts, per=6):
    """Catmull-Rom through pts (Vectors); `per` samples per segment; ends kept."""
    P = [V(p) for p in pts]
    if len(P) < 3:
        out = []
        for i in range(per + 1):
            out.append(lerp(P[0], P[-1], i / per))
        return out
    ext = [P[0] * 2 - P[1]] + P + [P[-1] * 2 - P[-2]]
    out = []
    for i in range(1, len(ext) - 2):
        p0, p1, p2, p3 = ext[i - 1], ext[i], ext[i + 1], ext[i + 2]
        for k in range(per):
            t = k / per
            t2, t3 = t * t, t * t * t
            out.append(0.5 * ((2 * p1) + (-p0 + p2) * t + (2 * p0 - 5 * p1 + 4 * p2 - p3) * t2 + (-p0 + 3 * p1 - 3 * p2 + p3) * t3))
    out.append(P[-1].copy())
    return out


def mesh_obj(name, verts, faces, mats, subsurf=1, smooth_shade=True, recalc=False):
    me = bpy.data.meshes.new(name)
    me.from_pydata([tuple(v) for v in verts], [], faces)
    me.update()
    if recalc:
        import bmesh
        bm = bmesh.new()
        bm.from_mesh(me)
        bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
        bm.to_mesh(me)
        bm.free()
    ob = bpy.data.objects.new(name, me)
    bpy.context.scene.collection.objects.link(ob)
    for m in mats:
        me.materials.append(m)
    if smooth_shade:
        for p in me.polygons:
            p.use_smooth = True
    if subsurf:
        md = ob.modifiers.new('sub', 'SUBSURF')
        md.levels = 1
        md.render_levels = subsurf
    return ob


def loft(name, rings, mats, closed=True, cap0=False, cap1=False, subsurf=1, recalc=True, mat_idx=None):
    """rings: list of rings, each a list of M Vectors. closed: wrap around the ring."""
    M = len(rings[0])
    verts = [p for r in rings for p in r]
    faces = []
    for i in range(len(rings) - 1):
        for j in range(M if closed else M - 1):
            a = i * M + j
            b = i * M + (j + 1) % M
            c = (i + 1) * M + (j + 1) % M
            d = (i + 1) * M + j
            faces.append((a, b, c, d))
    if cap0:
        verts.append(sum(rings[0], Vector()) / M)
        ci = len(verts) - 1
        for j in range(M):
            faces.append((ci, (j + 1) % M, j))
    if cap1:
        verts.append(sum(rings[-1], Vector()) / M)
        ci = len(verts) - 1
        base = (len(rings) - 1) * M
        for j in range(M):
            faces.append((ci, base + j, base + (j + 1) % M))
    ob = mesh_obj(name, verts, faces, mats, subsurf=subsurf, recalc=recalc)
    if mat_idx is not None:
        for k, p in enumerate(ob.data.polygons):
            p.material_index = mat_idx(k)
    return ob


def frames_along(pts, ref):
    """Parallel-ish frames: tangent t, normal n (closest to ref), binormal b."""
    out = []
    n = len(pts)
    for i in range(n):
        if i == 0:
            t = pts[1] - pts[0]
        elif i == n - 1:
            t = pts[-1] - pts[-2]
        else:
            t = pts[i + 1] - pts[i - 1]
        t = t.normalized()
        r = ref(i / max(1, n - 1)) if callable(ref) else V(ref)
        nn = r - t * r.dot(t)
        if nn.length < 1e-6:
            nn = Vector((0, 1, 0)) - t * t[1]
        nn.normalize()
        b = t.cross(nn)
        out.append((t, nn, b))
    return out


def tube(name, pts, radii, ref, mats, M=14, cap0=True, cap1=True, subsurf=1, per=5, shape=None):
    """A tube through pts (Catmull-Rom resampled). radii: per input point, a float or (r_n, r_b).
    shape(theta, s) -> radial multiplier (optional). Rounded caps."""
    P = catmull(pts, per) if len(pts) > 2 or per > 1 else [V(p) for p in pts]
    # radii resampled linearly by index
    R = []
    nseg = len(pts) - 1
    for k in range(len(P)):
        u = k / (len(P) - 1) * nseg
        i = min(int(u), nseg - 1)
        f = u - i
        ra, rb = radii[i], radii[i + 1]
        ra = ra if isinstance(ra, tuple) else (ra, ra)
        rb = rb if isinstance(rb, tuple) else (rb, rb)
        R.append((lerp(ra[0], rb[0], f), lerp(ra[1], rb[1], f)))
    F = frames_along(P, ref)
    rings = []
    for k, (p, (t, n, b)) in enumerate(zip(P, F)):
        s = k / (len(P) - 1)
        ring = []
        for j in range(M):
            th = 2 * math.pi * j / M
            m = shape(th, s) if shape else 1.0
            ring.append(p + n * (R[k][0] * math.cos(th) * m) + b * (R[k][1] * math.sin(th) * m))
        rings.append(ring)
    # rounded caps: two shrinking rings beyond each end
    if cap0:
        t, n, b = F[0]
        for f, sh in ((0.55, 0.75), (0.85, 0.35)):
            r0 = R[0]
            rings.insert(0, [P[0] - t * (r0[0] * f * 0.6) + n * (r0[0] * sh * math.cos(2 * math.pi * j / M)) +
                             b * (r0[1] * sh * math.sin(2 * math.pi * j / M)) for j in range(M)])
    if cap1:
        t, n, b = F[-1]
        for f, sh in ((0.55, 0.75), (0.85, 0.35)):
            r1 = R[-1]
            rings.append([P[-1] + t * (r1[0] * f * 0.6) + n * (r1[0] * sh * math.cos(2 * math.pi * j / M)) +
                          b * (r1[1] * sh * math.sin(2 * math.pi * j / M)) for j in range(M)])
    return loft(name, rings, mats, closed=True, cap0=cap0, cap1=cap1, subsurf=subsurf)


def seg_dist(p, a, b):
    ab = b - a
    t = max(0.0, min(1.0, (p - a).dot(ab) / max(1e-9, ab.dot(ab))))
    q = a + ab * t
    return (p - q).length, q
