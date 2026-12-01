"""Numpy meshes for code-built assets (no bpy): triangle soups, auto-smoothed normals, welding, GLB packing.

Used by cozykit/fxprops.py (the combat effects and the props of the rework, REWORK_2026_12 §16) and by the parts
splitter's synthetic creature (cozykit/parts.py). Everything here is deterministic: the same calls give the same
bytes (float64 maths, float32 output, no dict or set order reaches a file).

Space: glTF (G), metres: +X right, +Y up, +Z TOWARD the camera (scene S = (x, y, -z); an asset's front faces +Z here,
-Z in S). Triangles wind counter-clockwise seen from outside (right-handed), so a face's outward normal is
(b - a) x (c - a). UVs are glTF's: (0, 0) is the TOP-LEFT of the picture (v grows downward).

A Soup is a bag of triangles of one material: corners (m, 3, 3) and their UVs (m, 3, 2), plus the angle below which
neighbouring faces are shaded smooth. Builders return soups; `pack` turns {slot: [soups]} into a GLB: per slot the
corners get auto-smoothed normals (faces that share a corner position and differ by less than the soup's angle are
averaged, area-weighted), then identical (position, normal, uv) corners are welded into one vertex.
"""
import math

import numpy as np

from . import glb as glbmod

EPS_AREA = 1e-12          # a triangle with less than this (m^2 * 2) is dropped
WELD_Q = 1e-6             # positions within this are one corner position (m)


class Soup:
    def __init__(self, tris, uvs=None, smooth=60.0):
        self.tris = np.asarray(tris, np.float64).reshape(-1, 3, 3)
        if uvs is None:
            uvs = np.zeros((len(self.tris), 3, 2))
        self.uvs = np.asarray(uvs, np.float64).reshape(-1, 3, 2)
        if len(self.uvs) != len(self.tris):
            raise ValueError('%d triangles, %d uv triples' % (len(self.tris), len(self.uvs)))
        self.smooth = np.full(len(self.tris), float(smooth)) if np.isscalar(smooth) else np.asarray(smooth, float)

    def __len__(self):
        return len(self.tris)

    def copy(self):
        return Soup(self.tris.copy(), self.uvs.copy(), self.smooth.copy())

    # -- transforms ---------------------------------------------------------------------------------
    def apply(self, m, t=(0.0, 0.0, 0.0)):
        """p -> m @ p + t (m 3x3). A mirror (det < 0) reverses the winding so the outside stays outside."""
        m = np.asarray(m, np.float64)
        tris = np.einsum('ij,mkj->mki', m, self.tris) + np.asarray(t, np.float64)
        uvs = self.uvs
        if np.linalg.det(m) < 0:
            tris = tris[:, [0, 2, 1]]
            uvs = uvs[:, [0, 2, 1]]
        return Soup(tris, uvs.copy(), self.smooth.copy())

    def moved(self, t):
        return self.apply(np.eye(3), t)

    def scaled(self, s):
        s = np.broadcast_to(np.asarray(s, np.float64), (3,))
        return self.apply(np.diag(s))

    def rotated(self, axis, deg, about=(0.0, 0.0, 0.0)):
        c = np.asarray(about, np.float64)
        r = rot(axis, deg)
        return self.moved(-c).apply(r, c)

    def flipped(self):
        return Soup(self.tris[:, [0, 2, 1]], self.uvs[:, [0, 2, 1]], self.smooth.copy())

    def map_uv(self, rect):
        """Squeeze this soup's UVs (0..1) into rect (u0, v0, u1, v1) of an atlas (glTF v: top = 0)."""
        u0, v0, u1, v1 = rect
        uv = self.uvs.copy()
        uv[..., 0] = u0 + uv[..., 0] * (u1 - u0)
        uv[..., 1] = v0 + uv[..., 1] * (v1 - v0)
        return Soup(self.tris.copy(), uv, self.smooth.copy())

    def keep(self, mask):
        mask = np.asarray(mask, bool)
        return Soup(self.tris[mask], self.uvs[mask], self.smooth[mask])

    def bounds(self):
        p = self.tris.reshape(-1, 3)
        return p.min(0), p.max(0)


def join(soups):
    soups = [s for s in soups if s is not None and len(s)]
    if not soups:
        return Soup(np.zeros((0, 3, 3)))
    return Soup(np.concatenate([s.tris for s in soups]), np.concatenate([s.uvs for s in soups]),
                np.concatenate([s.smooth for s in soups]))


def rot(axis, deg):
    """Rotation matrix about 'x' / 'y' / 'z' or an axis vector, right-handed, degrees."""
    if isinstance(axis, str):
        axis = {'x': (1, 0, 0), 'y': (0, 1, 0), 'z': (0, 0, 1)}[axis]
    a = np.asarray(axis, np.float64)
    a = a / np.linalg.norm(a)
    t = math.radians(deg)
    c, s = math.cos(t), math.sin(t)
    x, y, z = a
    return np.array([[c + x * x * (1 - c), x * y * (1 - c) - z * s, x * z * (1 - c) + y * s],
                     [y * x * (1 - c) + z * s, c + y * y * (1 - c), y * z * (1 - c) - x * s],
                     [z * x * (1 - c) - y * s, z * y * (1 - c) + x * s, c + z * z * (1 - c)]])


# ------------------------------------------------------------------------------------------------
# builders
# ------------------------------------------------------------------------------------------------

def grid(P, u=None, v=None, wrap_u=False, wrap_v=False, smooth=60.0, flip=False):
    """A quad grid as a soup. P: (nu, nv, 3) points; quad (i, j) -> (i+1, j) -> (i+1, j+1) -> (i, j+1) faces where
    dP/du x dP/dv points (flip=True turns it). wrap_u / wrap_v close the grid (the last column joins the first).
    u: nu (+1 when wrapped) values along the first index, v: nv (+1) along the second; default 0..1."""
    P = np.asarray(P, np.float64)
    nu, nv = P.shape[:2]
    cu = nu if wrap_u else nu - 1
    cv = nv if wrap_v else nv - 1
    if u is None:
        u = np.linspace(0.0, 1.0, cu + 1)
    if v is None:
        v = np.linspace(0.0, 1.0, cv + 1)
    u = np.asarray(u, np.float64)
    v = np.asarray(v, np.float64)
    if len(u) != cu + 1 or len(v) != cv + 1:
        raise ValueError('grid: %d x %d points need %d u and %d v values (got %d, %d)' % (nu, nv, cu + 1, cv + 1, len(u), len(v)))
    i = np.arange(cu)
    j = np.arange(cv)
    I, J = np.meshgrid(i, j, indexing='ij')
    I1, J1 = (I + 1) % nu, (J + 1) % nv
    p00, p10, p11, p01 = P[I, J], P[I1, J], P[I1, J1], P[I, J1]
    uv00 = np.stack([u[I], v[J]], -1)
    uv10 = np.stack([u[I + 1], v[J]], -1)
    uv11 = np.stack([u[I + 1], v[J + 1]], -1)
    uv01 = np.stack([u[I], v[J + 1]], -1)
    t1 = np.stack([p00, p10, p11], -2).reshape(-1, 3, 3)
    t2 = np.stack([p00, p11, p01], -2).reshape(-1, 3, 3)
    w1 = np.stack([uv00, uv10, uv11], -2).reshape(-1, 3, 2)
    w2 = np.stack([uv00, uv11, uv01], -2).reshape(-1, 3, 2)
    tris = np.stack([t1, t2], 1).reshape(-1, 3, 3)
    uvs = np.stack([w1, w2], 1).reshape(-1, 3, 2)
    s = Soup(tris, uvs, smooth)
    return s.flipped() if flip else s


def fan(points, centre, uv_points=None, uv_centre=(0.5, 0.5), smooth=0.0, flip=False):
    """Close a loop with a fan of triangles around `centre` (a cap). Faces where (p[k]-c) x (p[k+1]-c) points."""
    P = np.asarray(points, np.float64)
    c = np.asarray(centre, np.float64)
    n = len(P)
    k = np.arange(n)
    k1 = (k + 1) % n
    tris = np.stack([np.broadcast_to(c, (n, 3)), P[k], P[k1]], 1)
    if uv_points is None:
        uv_points = np.zeros((n, 2))
    W = np.asarray(uv_points, np.float64)
    uvs = np.stack([np.broadcast_to(np.asarray(uv_centre, float), (n, 2)), W[k], W[k1]], 1)
    s = Soup(tris, uvs, smooth)
    return s.flipped() if flip else s


def lathe(profile, segs, a0=0.0, a1=360.0, smooth=60.0, v=None, closed=None, flip=False):
    """Turn a profile [(r, y), ...] (listed bottom to top for an outward surface) about +Y. u runs round (0..1), v along
    the profile (default: by its length, 0 at the first point). Full turns wrap; partial turns end open."""
    prof = np.asarray(profile, np.float64)
    full = closed if closed is not None else abs((a1 - a0) - 360.0) < 1e-9
    n = segs if full else segs + 1
    ang = np.radians(a0 + (a1 - a0) * np.arange(n) / segs)
    # angle measured from +Z toward +X (so u = 0 faces the camera and the seam is behind at 180 degrees: a0 = -180)
    sx, sz = np.sin(ang), np.cos(ang)
    P = np.stack([prof[None, :, 0] * sx[:, None], np.broadcast_to(prof[None, :, 1], (n, len(prof))),
                  prof[None, :, 0] * sz[:, None]], -1)
    if v is None:
        seg = np.hypot(np.diff(prof[:, 0]), np.diff(prof[:, 1]))
        L = np.concatenate([[0.0], np.cumsum(seg)])
        v = L / max(L[-1], 1e-9)
    u = np.linspace(0.0, 1.0, segs + 1)
    # dP/du goes round (+X at the front when going from +Z toward +X: clockwise seen from above), dP/dv up the profile:
    # their cross product points outward for a profile listed bottom to top
    return grid(P, u, v, wrap_u=full, smooth=smooth, flip=flip)


def tube(path, radius, segs=12, closed=False, caps=True, smooth=70.0, up=None, u_scale=None):
    """Sweep a circle of `radius` (scalar or one per path point) along a polyline (parallel transport frames).
    u runs along the path (by length, 0..1 or * u_scale), v round the circle."""
    path = np.asarray(path, np.float64)
    n = len(path)
    r = np.broadcast_to(np.asarray(radius, np.float64), (n,))
    T = np.zeros_like(path)
    if closed:
        T = np.roll(path, -1, 0) - np.roll(path, 1, 0)
    else:
        T[1:-1] = path[2:] - path[:-2]
        T[0] = path[1] - path[0]
        T[-1] = path[-1] - path[-2]
    T /= np.linalg.norm(T, axis=1, keepdims=True)
    ref = np.asarray(up if up is not None else (0.0, 0.0, 1.0))
    if abs(np.dot(ref, T[0])) > 0.9:
        ref = np.array([1.0, 0.0, 0.0]) if abs(T[0][0]) < 0.9 else np.array([0.0, 1.0, 0.0])
    N = np.cross(T[0], ref)
    N /= np.linalg.norm(N)
    Ns = [N]
    for k in range(1, n):
        b = np.cross(T[k - 1], T[k])
        nb = np.linalg.norm(b)
        if nb > 1e-9:
            ang = math.degrees(math.atan2(nb, float(np.dot(T[k - 1], T[k]))))
            N = rot(b / nb, ang) @ N
        N = N - T[k] * np.dot(N, T[k])
        N /= np.linalg.norm(N)
        Ns.append(N)
    Ns = np.array(Ns)
    B = np.cross(T, Ns)
    th = 2 * np.pi * np.arange(segs) / segs
    ring = np.cos(th)[None, :, None] * Ns[:, None, :] + np.sin(th)[None, :, None] * B[:, None, :]
    P = path[:, None, :] + r[:, None, None] * ring
    seg_len = np.linalg.norm(np.diff(path, axis=0), axis=1)
    L = np.concatenate([[0.0], np.cumsum(seg_len)])
    if closed:
        L = np.concatenate([L, [L[-1] + np.linalg.norm(path[0] - path[-1])]])
    u = L / max(L[-1], 1e-9) * (u_scale or 1.0)
    v = np.linspace(0.0, 1.0, segs + 1)
    # dP/du along the path x dP/dv round (N -> B): T x (B-ish) ... outward when the ring turns N -> B about T
    body = grid(P, u, v, wrap_u=closed, wrap_v=True, smooth=smooth, flip=True)
    out = [body]
    if caps and not closed:
        uvc = np.stack([0.5 + 0.5 * np.cos(th), 0.5 + 0.5 * np.sin(th)], -1)
        # a fan's face looks along N x B = T: the start cap must look back (-T), the end cap ahead
        out.append(fan(P[0], path[0], uvc, flip=True))
        out.append(fan(P[-1], path[-1], uvc, flip=False))
    s = join(out)
    return _outward(s, path)


def _outward(s, axis_points):
    """Orient a tube's faces away from its path (the transport frame's handedness decides the winding otherwise)."""
    if not len(s):
        return s
    c = s.tris.mean(1)
    n = np.cross(s.tris[:, 1] - s.tris[:, 0], s.tris[:, 2] - s.tris[:, 0])
    ap = np.asarray(axis_points)
    # nearest path point per face (paths are short: a direct distance table is fine)
    d = np.linalg.norm(c[:, None, :] - ap[None, :, :], axis=2)
    near = ap[np.argmin(d, 1)]
    out = np.einsum('ij,ij->i', n, c - near)
    if (out < 0).sum() > (out > 0).sum():
        return s.flipped()
    return s


def box(size, centre=(0.0, 0.0, 0.0), bevel=0.0, uv_scale=1.0, uv_offset=(0.0, 0.0, 0.0)):
    """An axis-aligned box (sx, sy, sz) with chamfered edges (bevel in metres, 0 = sharp), hard-shaded faces, UVs by
    box projection (boxmap: metres * uv_scale)."""
    h = np.array([float(v) / 2.0 for v in size])
    b = min(float(bevel), *(h * 0.98))
    corners = []
    for ix in (-1, 1):
        for iy in (-1, 1):
            for iz in (-1, 1):
                s = np.array([ix, iy, iz], float)
                # the corner's three points, one on each face that meets there (all equal when b = 0)
                corners.append([s * (h - b * (1 - np.eye(3)[a])) for a in range(3)])
    C = {}
    k = 0
    for ix in (-1, 1):
        for iy in (-1, 1):
            for iz in (-1, 1):
                C[(ix, iy, iz)] = corners[k]
                k += 1
    tris = []
    # faces: axis a, side sg: the four corners' points on that face
    for a in range(3):
        for sg in (-1, 1):
            quad = []
            o1, o2 = [(1, 2), (0, 2), (0, 1)][a]
            for s1, s2 in ((-1, -1), (1, -1), (1, 1), (-1, 1)):
                key = [0, 0, 0]
                key[a], key[o1], key[o2] = sg, s1, s2
                quad.append(C[tuple(key)][a])
            tris += [[quad[0], quad[1], quad[2]], [quad[0], quad[2], quad[3]]]
    if b > 0:
        # edges: along axis a, between the faces of the other two axes
        for a in range(3):
            o1, o2 = [(1, 2), (0, 2), (0, 1)][a]
            for s1 in (-1, 1):
                for s2 in (-1, 1):
                    q = []
                    for sa in (-1, 1):
                        key = [0, 0, 0]
                        key[a], key[o1], key[o2] = sa, s1, s2
                        q.append((C[tuple(key)][o1], C[tuple(key)][o2]))
                    tris += [[q[0][0], q[1][0], q[1][1]], [q[0][0], q[1][1], q[0][1]]]
        for key in sorted(C):
            tris.append(list(C[key]))
    s = _orient_out(Soup(np.array(tris), None, 0.0), np.zeros(3))
    s = s.moved(centre)
    return boxmap(s, uv_scale, uv_offset)


def boxmap(s, scale=1.0, offset=(0.0, 0.0, 0.0)):
    """UVs by box projection: each face takes the two axes across its dominant normal axis, in metres * scale
    (scale: one number or one per axis), v downward (glTF)."""
    sc = np.broadcast_to(np.asarray(scale, np.float64), (3,))
    p = (s.tris - np.asarray(offset, np.float64)) * sc
    n = np.cross(s.tris[:, 1] - s.tris[:, 0], s.tris[:, 2] - s.tris[:, 0])
    ax = np.argmax(np.abs(n), 1)
    sgn = np.sign(n[np.arange(len(n)), ax])
    uv = np.zeros(s.tris.shape[:2] + (2,))
    # x-facing: (z, y); y-facing: (x, z); z-facing: (x, y); mirrored on the far sides so the picture reads the right way
    m = ax == 0
    uv[m, :, 0] = -p[m, :, 2] * sgn[m, None]
    uv[m, :, 1] = -p[m, :, 1]
    m = ax == 1
    uv[m, :, 0] = p[m, :, 0]
    uv[m, :, 1] = p[m, :, 2] * sgn[m, None]
    m = ax == 2
    uv[m, :, 0] = p[m, :, 0] * sgn[m, None]
    uv[m, :, 1] = -p[m, :, 1]
    return Soup(s.tris.copy(), uv, s.smooth.copy())


def _orient_out(s, centre):
    """Flip each face of a convex-ish soup whose normal points toward `centre`."""
    n = np.cross(s.tris[:, 1] - s.tris[:, 0], s.tris[:, 2] - s.tris[:, 0])
    out = np.einsum('ij,ij->i', n, s.tris.mean(1) - centre) < 0
    tris = s.tris.copy()
    uvs = s.uvs.copy()
    tris[out] = tris[out][:, [0, 2, 1]]
    uvs[out] = uvs[out][:, [0, 2, 1]]
    return Soup(tris, uvs, s.smooth.copy())


def prism(outline, z0, z1, smooth=30.0, cap_uv=None, side_v=None, caps=True):
    """Extrude a closed 2D outline (counter-clockwise in x, y) from z0 to z1 (glTF z; z1 toward the camera). Caps are
    ear-clipped (concave outlines without holes). Side u runs along the outline by length, v from z1 (0) to z0 (1)."""
    o = np.asarray(outline, np.float64)
    if _area2(o) < 0:
        o = o[::-1]
    n = len(o)
    seg = np.linalg.norm(np.roll(o, -1, 0) - o, axis=1)
    L = np.concatenate([[0.0], np.cumsum(seg)])
    u = L / L[-1]
    P = np.stack([np.stack([o[:, 0], o[:, 1], np.full(n, z1)], -1), np.stack([o[:, 0], o[:, 1], np.full(n, z0)], -1)], 1)
    # (along the outline) x (front -> back) points inward for a counter-clockwise outline: turned
    side = grid(P, u, side_v if side_v is not None else [0.0, 1.0], wrap_u=True, smooth=smooth, flip=True)
    out = [side]
    if caps:
        tri = ear_clip(o)
        lo, hi = o.min(0), o.max(0)
        span = max(hi[0] - lo[0], hi[1] - lo[1], 1e-9)
        uvo = np.stack([(o[:, 0] - lo[0]) / span, 1.0 - (o[:, 1] - lo[1]) / span], -1) if cap_uv is None else cap_uv(o)
        front = np.array([[np.r_[o[a], z1], np.r_[o[b], z1], np.r_[o[c], z1]] for a, b, c in tri])
        back = np.array([[np.r_[o[a], z0], np.r_[o[c], z0], np.r_[o[b], z0]] for a, b, c in tri])
        out.append(Soup(front, np.array([[uvo[a], uvo[b], uvo[c]] for a, b, c in tri]), 0.0))
        out.append(Soup(back, np.array([[uvo[a], uvo[c], uvo[b]] for a, b, c in tri]), 0.0))
    return join(out)


def _area2(o):
    x, y = o[:, 0], o[:, 1]
    return float(np.sum(x * np.roll(y, -1) - np.roll(x, -1) * y))


def ear_clip(o):
    """Triangulate a simple counter-clockwise polygon (no holes): [(a, b, c)] index triples. Deterministic."""
    idx = list(range(len(o)))
    out = []

    def cross(a, b, c):
        return (b[0] - a[0]) * (c[1] - a[1]) - (b[1] - a[1]) * (c[0] - a[0])

    def inside(p, a, b, c):
        return cross(a, b, p) >= -1e-12 and cross(b, c, p) >= -1e-12 and cross(c, a, p) >= -1e-12
    guard = 0
    while len(idx) > 3 and guard < 100000:
        guard += 1
        best = None
        for k in range(len(idx)):
            i0, i1, i2 = idx[k - 1], idx[k], idx[(k + 1) % len(idx)]
            a, b, c = o[i0], o[i1], o[i2]
            if cross(a, b, c) <= 1e-14:
                continue
            ok = True
            for j in idx:
                if j in (i0, i1, i2):
                    continue
                if inside(o[j], a, b, c):
                    ok = False
                    break
            if ok:
                # the fattest ear first (fewer slivers), ties by position in the loop
                e = [np.linalg.norm(b - a), np.linalg.norm(c - b), np.linalg.norm(a - c)]
                q = cross(a, b, c) / (max(e) ** 2 + 1e-18)
                if best is None or q > best[0] + 1e-12:
                    best = (q, k)
        if best is None:
            # numerically stuck (collinear run): drop the middle point of the flattest corner
            k = min(range(len(idx)), key=lambda k: abs(cross(o[idx[k - 1]], o[idx[k]], o[idx[(k + 1) % len(idx)]])))
            idx.pop(k)
            continue
        k = best[1]
        out.append((idx[k - 1], idx[k], idx[(k + 1) % len(idx)]))
        idx.pop(k)
    if len(idx) == 3:
        out.append((idx[0], idx[1], idx[2]))
    return out


def strip(outer, inner, z, uv_outer=None, uv_inner=None, smooth=0.0, flip=False):
    """The flat band between two loops of the same count (x, y) at glTF z = z, facing +z (flip: facing -z): a ring face.
    u runs round the loop, v from the outer loop (0) to the inner (1), unless uv_outer / uv_inner give them."""
    o = np.asarray(outer, np.float64)
    i = np.asarray(inner, np.float64)
    P = np.stack([np.c_[o, np.full(len(o), z)], np.c_[i, np.full(len(i), z)]], 1)
    n = len(o)
    u = np.linspace(0.0, 1.0, n + 1)
    s = grid(P, u, [0.0, 1.0], wrap_u=True, smooth=smooth)
    if uv_outer is not None:
        uvo = np.asarray(uv_outer)
        uvi = np.asarray(uv_inner)
        P2 = np.stack([uvo, uvi], 1)
        k = np.arange(n)
        k1 = (k + 1) % n
        a, b, c, d = P2[k, 0], P2[k1, 0], P2[k1, 1], P2[k, 1]
        s.uvs = np.stack([np.stack([a, b, c], 1), np.stack([a, c, d], 1)], 1).reshape(-1, 3, 2)
    # the grid faces where dP/du x dP/dv points: (round the loop) x (outer -> inner), +z for a counter-clockwise loop
    return s.flipped() if flip else s


def sphere(radius=1.0, rows=12, cols=24, centre=(0.0, 0.0, 0.0), smooth=89.0, displace=None):
    """A latitude-longitude sphere; displace(unit_dirs (n, 3)) -> radius factors (n,) bends it (blobs, coals)."""
    th = np.linspace(0.0, np.pi, rows + 1)
    ph = 2 * np.pi * np.arange(cols) / cols
    d = np.stack([np.sin(th)[None, :] * np.sin(ph)[:, None], np.broadcast_to(-np.cos(th)[None, :], (cols, rows + 1)),
                  np.sin(th)[None, :] * np.cos(ph)[:, None]], -1)
    r = np.full(d.shape[:2], float(radius))
    if displace is not None:
        r = r * np.asarray(displace(d.reshape(-1, 3)), np.float64).reshape(d.shape[:2])
        # the poles are one point each: one radius for all their copies
        r[:, 0] = r[:, 0].mean()
        r[:, -1] = r[:, -1].mean()
    P = d * r[..., None] + np.asarray(centre, np.float64)
    u = np.linspace(0.0, 1.0, cols + 1)
    v = np.linspace(1.0, 0.0, rows + 1)
    # dP/du goes round from +Z toward +X (clockwise from above), dP/dv from the bottom pole up: outward
    return grid(P, u, v, wrap_u=True, smooth=smooth)


# ------------------------------------------------------------------------------------------------
# finishing: normals, welding, the GLB
# ------------------------------------------------------------------------------------------------

def finish(soup):
    """(pos (n,3), nrm (n,3), uv (n,2), idx (m,3)) with auto-smoothed normals and welded vertices."""
    tris = soup.tris
    cr = np.cross(tris[:, 1] - tris[:, 0], tris[:, 2] - tris[:, 0])
    area = np.linalg.norm(cr, axis=1)
    keep = area > EPS_AREA
    tris, uvs, ang, cr, area = tris[keep], soup.uvs[keep], soup.smooth[keep], cr[keep], area[keep]
    m = len(tris)
    if m == 0:
        raise ValueError('a soup with no triangle of any area')
    fn = cr / area[:, None]
    corners = tris.reshape(-1, 3)
    cface = np.repeat(np.arange(m), 3)
    key = np.round(corners / WELD_Q).astype(np.int64)
    # group corners by position
    order = np.lexsort((key[:, 2], key[:, 1], key[:, 0]))
    ks = key[order]
    start = np.r_[0, np.nonzero(np.any(ks[1:] != ks[:-1], axis=1))[0] + 1, len(ks)]
    nrm = np.zeros_like(corners)
    cosang = np.cos(np.radians(ang))
    for g in range(len(start) - 1):
        cs = order[start[g]:start[g + 1]]
        fs = cface[cs]
        if len(cs) == 1:
            nrm[cs[0]] = fn[fs[0]]
            continue
        uf, first = np.unique(fs, return_index=True)
        dots = fn[fs] @ fn[uf].T                         # (corners, faces of the group)
        thr = np.minimum(cosang[fs][:, None], cosang[uf][None, :])
        w = (dots >= thr - 1e-9) * area[uf][None, :]
        acc = w @ fn[uf]
        nl = np.linalg.norm(acc, axis=1)
        bad = nl < 1e-12
        acc[bad] = fn[fs[bad]]
        nl[bad] = 1.0
        nrm[cs] = acc / nl[:, None]
    uvc = uvs.reshape(-1, 2)
    # weld identical (position, normal, uv) corners; first-seen order keeps the file stable
    qk = np.concatenate([key, np.round(nrm / 1e-5).astype(np.int64), np.round(uvc / 1e-6).astype(np.int64)], 1)
    _, first, inv = np.unique(qk, axis=0, return_index=True, return_inverse=True)
    inv = inv.reshape(-1)
    rank = np.argsort(np.argsort(first, kind='stable'), kind='stable')
    remap = rank[inv]
    nv = len(first)
    pos = np.zeros((nv, 3))
    nn = np.zeros((nv, 3))
    uv = np.zeros((nv, 2))
    pos[remap] = corners
    nn[remap] = nrm
    uv[remap] = uvc
    idx = remap.reshape(-1, 3)
    return pos, nn, uv, idx


def pack(name, slots, materials, images=(), generator='cozykit solid'):
    """GLB bytes. slots: [(soup, material index)] in material order; materials: glTF material dicts."""
    plist = []
    for soup, mi in slots:
        pos, nrm, uv, idx = finish(soup)
        nrm = nrm / np.linalg.norm(nrm, axis=1, keepdims=True)
        plist.append({'pos': [float(v) for v in np.round(pos.astype(np.float32), 6).ravel()],
                      'nrm': [float(v) for v in nrm.astype(np.float32).ravel()],
                      'uv': [float(v) for v in uv.astype(np.float32).ravel()],
                      'idx': [int(v) for v in idx.ravel()], 'material': mi})
    return glbmod.write_glb(name, plist, materials, images=images, generator=generator)


def triangles(slots):
    return sum(len(finish(s)[3]) for s, _ in slots)
