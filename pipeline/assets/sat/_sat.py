"""Shared helpers of the `sat` (Saatli) set: metric UV projection into cozykit.surface atlases,
and small geometry builders used by several KF1 assets. Authoring space B: +X right, +Z up, front
toward -Y, metres (TECH_SPEC 3)."""
import math

import bmesh
import bpy  # noqa: F401
import numpy as np
from mathutils import Vector

from cozykit import geo

UV = 'UVMap'


def uv_project(ob, at, region, wrap=True, origin=(0.0, 0.0, 0.0), axes=None, scale=1.0):
    """Per-face planar projection in METRES into a surface.MapAtlas region (consistent texel
    density across a part): front/back faces use (x, z), sides (y, z), tops (x, y). With wrap the
    metric coordinate is folded into the region's frame (small parts reuse one patch)."""
    me = ob.data
    if not me.uv_layers:
        me.uv_layers.new(name=UV)
    uvl = me.uv_layers[0].data
    x0, y0, w_m, h_m = at.frames[region]
    ox, oy, oz = origin
    for p in me.polygons:
        n = p.normal
        ax = axes or (int(np.argmax(np.abs(n[:]))))
        iu, iv = ((1, 2), (0, 2), (0, 1))[ax]
        for li in p.loop_indices:
            c = me.vertices[me.loops[li].vertex_index].co
            a = (c[iu] - (ox, oy, oz)[iu]) * scale
            b = (c[iv] - (ox, oy, oz)[iv]) * scale
            if ax == 1 and n[1] > 0:
                a = -a
            if ax == 0 and n[0] < 0:
                a = -a
            if wrap:
                a = x0 + (a - x0) % w_m
                b = y0 + (b - y0) % h_m
            a = min(max(a, x0), x0 + w_m)
            b = min(max(b, y0), y0 + h_m)
            uvl[li].uv = at.uv(region, a, b)
    return ob


def uv_front(ob, at, region):
    """Exact (x, z) projection (no wrap) - for façade panels painted in façade metres."""
    me = ob.data
    if not me.uv_layers:
        me.uv_layers.new(name=UV)
    uvl = me.uv_layers[0].data
    for p in me.polygons:
        for li in p.loop_indices:
            c = me.vertices[me.loops[li].vertex_index].co
            uvl[li].uv = at.uv(region, c[0], c[2])
    return ob


def grid(name, x0, x1, z0, z1, y=0.0, nx=8, nz=8, slot='opaque', facing=-1, holes=()):
    """A subdivided vertical panel in the plane y (facing -Y by default); holes = [(x0, x1, z0, z1)]
    removed (cells whose centre lies inside)."""
    verts, faces = [], []
    xs = np.linspace(x0, x1, nx + 1)
    zs = np.linspace(z0, z1, nz + 1)
    for z in zs:
        for x in xs:
            verts.append((x, y, z))
    for j in range(nz):
        for i in range(nx):
            cx, cz = (xs[i] + xs[i + 1]) / 2, (zs[j] + zs[j + 1]) / 2
            if any(h[0] <= cx <= h[1] and h[2] <= cz <= h[3] for h in holes):
                continue
            a = j * (nx + 1) + i
            f = (a, a + 1, a + nx + 2, a + nx + 1)
            faces.append(f if facing < 0 else tuple(reversed(f)))
    ob = geo.obj_from_pydata(name, verts, faces, slot=slot, smooth=False)
    bm = bmesh.new()
    bm.from_mesh(ob.data)
    bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=1e-6)
    loose = [v for v in bm.verts if not v.link_faces]
    bmesh.ops.delete(bm, geom=loose, context='VERTS')
    bm.to_mesh(ob.data)
    bm.free()
    return ob


def quad(name, pts, slot='opaque'):
    return geo.obj_from_pydata(name, pts, [(0, 1, 2, 3)], slot=slot, smooth=False)


def slab(name, x0, x1, y0, y1, z0, z1, slot='opaque', bevel=0.0):
    sx, sy, sz = x1 - x0, y1 - y0, z1 - z0
    return geo.box(name, (sx, sy, sz), loc=((x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2), bevel=bevel, segs=1,
                   slot=slot)


def displace(ob, fn):
    """Move every vertex by fn(co) -> Vector (metres)."""
    for v in ob.data.vertices:
        v.co = v.co + Vector(fn(v.co))
    ob.data.update()
    return ob


def hex_prism_pts(r, z, phase=0.0, n=6):
    return [(r * math.cos(phase + 2 * math.pi * i / n), r * math.sin(phase + 2 * math.pi * i / n), z) for i in range(n)]
