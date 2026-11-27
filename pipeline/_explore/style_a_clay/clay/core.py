"""clay.core -- shared helpers for the "clay and gouache" style prototype (technique A).

Everything an asset generator needs:
  * scene / object plumbing (reset, link, join, apply modifiers without operators)
  * soft-volume modelling: metaball unions, rounded boxes, voxel remesh, smoothing,
    noise displacement, "leafy" cellular displacement, free-form deformers
  * procedural *gouache* vertex painting in numpy: gradients, brush noise, coloured AO,
    contact dirt, pattern masks (stone joints / wood grain) consumed by the paint shader
  * the paint material (the same graph is baked to a base-colour texture for export)

Coordinates: Blender authoring space B of TECH_SPEC section 3 (X right, Y depth away from camera,
Z up, fronts face -Y). Units are metres.
"""
import math
import random

import bmesh
import bpy
import numpy as np
from mathutils import Euler, Matrix, Quaternion, Vector
from mathutils.bvhtree import BVHTree
from scipy.spatial import cKDTree

# --------------------------------------------------------------------------------------------
# scene plumbing
# --------------------------------------------------------------------------------------------


def reset_scene():
    for coll in (bpy.data.objects, bpy.data.meshes, bpy.data.metaballs, bpy.data.materials,
                 bpy.data.images, bpy.data.lights, bpy.data.cameras, bpy.data.curves,
                 bpy.data.node_groups, bpy.data.worlds):
        for item in list(coll):
            coll.remove(item)
    for c in list(bpy.data.collections):
        bpy.data.collections.remove(c)


def get_collection(name):
    c = bpy.data.collections.get(name)
    if c is None:
        c = bpy.data.collections.new(name)
        bpy.context.scene.collection.children.link(c)
    return c


def link(ob, coll=None):
    (coll or bpy.context.scene.collection).objects.link(ob)
    return ob


def new_mesh_object(name, me, coll=None):
    ob = bpy.data.objects.new(name, me)
    link(ob, coll)
    return ob


def _ctx(obs, active=None):
    active = active or obs[0]
    return bpy.context.temp_override(active_object=active, object=active,
                                     selected_objects=obs, selected_editable_objects=obs)


def apply_modifiers(ob):
    """Bake the modifier stack into the mesh without operators."""
    dg = bpy.context.evaluated_depsgraph_get()
    ev = ob.evaluated_get(dg)
    me = bpy.data.meshes.new_from_object(ev, preserve_all_data_layers=True, depsgraph=dg)
    old = ob.data
    ob.modifiers.clear()
    ob.data = me
    if old.users == 0:
        bpy.data.meshes.remove(old)
    return ob


def apply_transform(ob):
    ob.data.transform(ob.matrix_basis)
    ob.matrix_basis = Matrix.Identity(4)
    return ob


def join(obs, name):
    obs = [o for o in obs if o is not None]
    if len(obs) == 1:
        obs[0].name = name
        return obs[0]
    for o in obs:
        apply_transform(o)
    with _ctx(obs, obs[0]):
        bpy.ops.object.join()
    obs[0].name = name
    obs[0].data.name = name
    return obs[0]


def duplicate(ob, name, coll=None):
    o2 = ob.copy()
    o2.data = ob.data.copy()
    o2.name = name
    link(o2, coll or (ob.users_collection[0] if ob.users_collection else None))
    return o2


def shade_smooth(ob):
    me = ob.data
    if len(me.polygons):
        me.polygons.foreach_set("use_smooth", np.ones(len(me.polygons), bool))
    return ob


def tri_count(ob):
    me = ob.data
    me.calc_loop_triangles()
    return len(me.loop_triangles)


# --------------------------------------------------------------------------------------------
# numpy noise (seeded, vectorised value noise + fbm + cellular)
# --------------------------------------------------------------------------------------------

_PERM_CACHE = {}


def _perm(seed):
    if seed not in _PERM_CACHE:
        rng = np.random.default_rng(seed)
        _PERM_CACHE[seed] = (rng.permutation(256), rng.random(256) * 2 - 1)
    return _PERM_CACHE[seed]


def vnoise(p, seed=0):
    """3D value noise in [-1,1] for points p (N,3)."""
    perm, vals = _perm(seed)
    p = np.asarray(p, dtype=np.float64)
    i = np.floor(p).astype(np.int64)
    f = p - i
    u = f * f * f * (f * (f * 6 - 15) + 10)

    def h(ix, iy, iz):
        return vals[perm[(perm[(perm[ix & 255] + iy) & 255] + iz) & 255]]

    x0, y0, z0 = i[:, 0], i[:, 1], i[:, 2]
    x1, y1, z1 = x0 + 1, y0 + 1, z0 + 1
    ux, uy, uz = u[:, 0], u[:, 1], u[:, 2]
    c00 = h(x0, y0, z0) * (1 - ux) + h(x1, y0, z0) * ux
    c10 = h(x0, y1, z0) * (1 - ux) + h(x1, y1, z0) * ux
    c01 = h(x0, y0, z1) * (1 - ux) + h(x1, y0, z1) * ux
    c11 = h(x0, y1, z1) * (1 - ux) + h(x1, y1, z1) * ux
    c0 = c00 * (1 - uy) + c10 * uy
    c1 = c01 * (1 - uy) + c11 * uy
    return c0 * (1 - uz) + c1 * uz


def fbm(p, octaves=4, lac=2.0, gain=0.5, seed=0):
    p = np.asarray(p, dtype=np.float64)
    tot = np.zeros(len(p))
    amp, norm = 1.0, 0.0
    for o in range(octaves):
        tot += amp * vnoise(p * (lac ** o) + o * 17.13, seed + o)
        norm += amp
        amp *= gain
    return tot / norm


def cellular(p, cell=0.1, seed=0, jitter=1.0):
    """Return (F1 distance / cell, F2-F1 / cell) using jittered seed points."""
    p = np.asarray(p)
    lo, hi = p.min(0) - cell * 2, p.max(0) + cell * 2
    rng = np.random.default_rng(seed)
    n = np.maximum(((hi - lo) / cell).astype(int), 1)
    g = np.stack(np.meshgrid(*[np.arange(k) for k in n], indexing="ij"), -1).reshape(-1, 3)
    pts = lo + (g + 0.5 + (rng.random(g.shape) - 0.5) * jitter) * cell
    d, _ = cKDTree(pts).query(p, k=2)
    return d[:, 0] / cell, (d[:, 1] - d[:, 0]) / cell


# --------------------------------------------------------------------------------------------
# mesh data access
# --------------------------------------------------------------------------------------------


def get_co(ob):
    me = ob.data
    a = np.empty(len(me.vertices) * 3)
    me.vertices.foreach_get("co", a)
    return a.reshape(-1, 3)


def set_co(ob, co):
    ob.data.vertices.foreach_set("co", np.asarray(co, dtype=np.float64).ravel())
    ob.data.update()


def get_normals(ob):
    me = ob.data
    a = np.empty(len(me.vertices) * 3)
    me.vertices.foreach_get("normal", a)
    return a.reshape(-1, 3)


def world_co(ob):
    co = get_co(ob)
    m = np.array(ob.matrix_world)
    return co @ m[:3, :3].T + m[:3, 3]


# --------------------------------------------------------------------------------------------
# soft-volume modelling
# --------------------------------------------------------------------------------------------

_MB_COUNTER = [0]
VIS = 0.575  # visible radius / element radius for an isolated metaball at stiffness 2, thr 0.6


def blobs(name, elems, res=0.05, coll=None, threshold=0.6):
    """Union of soft metaball primitives -> mesh object.

    elems: dicts with keys
      t: 'BALL' | 'ELLIPSOID' | 'CAPSULE' | 'CUBE'   (default BALL)
      co: centre; r: *visible* radius (m); s: (sx,sy,sz) size multipliers for non-balls
      rot: euler xyz (radians) or Quaternion; k: stiffness (default 2); neg: subtractive
    """
    _MB_COUNTER[0] += 1
    fam = "mbfam%04d" % _MB_COUNTER[0]
    mb = bpy.data.metaballs.new(fam)
    mb.resolution = res
    mb.render_resolution = res
    mb.threshold = threshold
    mob = bpy.data.objects.new(fam, mb)
    bpy.context.scene.collection.objects.link(mob)
    for e in elems:
        el = mb.elements.new()
        el.type = e.get("t", "BALL")
        el.co = e["co"]
        el.radius = e["r"] / VIS
        el.stiffness = e.get("k", 2.0)
        el.use_negative = e.get("neg", False)
        s = e.get("s")
        if s is not None:
            # ELLIPSOID: s = absolute half extents (Blender scales by radius);
            # CUBE / CAPSULE: s = absolute half extents of the inner box / segment (rounded by r)
            if el.type == "ELLIPSOID":
                el.size_x, el.size_y, el.size_z = [v / e["r"] for v in s]
            else:
                el.size_x, el.size_y, el.size_z = s
        rot = e.get("rot")
        if rot is not None:
            q = rot if isinstance(rot, Quaternion) else Euler(rot).to_quaternion()
            el.rotation = q
    dg = bpy.context.evaluated_depsgraph_get()
    me = bpy.data.meshes.new_from_object(mob.evaluated_get(dg))
    bpy.data.objects.remove(mob)
    bpy.data.metaballs.remove(mb)
    me.name = name
    ob = new_mesh_object(name, me, coll)
    return shade_smooth(ob)


def remesh(ob, voxel=0.03, smooth_iter=0, smooth_fac=0.5):
    m = ob.modifiers.new("rm", "REMESH")
    m.mode = "VOXEL"
    m.voxel_size = voxel
    m.adaptivity = 0.0
    if smooth_iter:
        s = ob.modifiers.new("sm", "SMOOTH")
        s.factor = smooth_fac
        s.iterations = smooth_iter
    apply_modifiers(ob)
    return shade_smooth(ob)


def smooth(ob, iters=4, fac=0.5):
    s = ob.modifiers.new("sm", "SMOOTH")
    s.factor = fac
    s.iterations = iters
    return apply_modifiers(ob)


def subsurf(ob, levels=1, simple=False):
    m = ob.modifiers.new("ss", "SUBSURF")
    m.levels = levels
    m.render_levels = levels
    if simple:
        m.subdivision_type = "SIMPLE"
    apply_modifiers(ob)
    return shade_smooth(ob)


def decimate(ob, ratio):
    m = ob.modifiers.new("dc", "DECIMATE")
    m.ratio = ratio
    return apply_modifiers(ob)


def decimate_to(ob, max_tris):
    t = tri_count(ob)
    if t > max_tris:
        decimate(ob, max_tris / t * 0.98)
    return ob


def displace(ob, amp=0.05, scale=1.0, seed=0, octaves=3, world=False):
    co = get_co(ob)
    n = get_normals(ob)
    p = world_co(ob) if world else co
    d = fbm(p * scale, octaves=octaves, seed=seed)
    set_co(ob, co + n * (d * amp)[:, None])
    return ob


def leafy(ob, cell=0.12, amp=0.04, seed=0):
    """Scalloped 'leaf cluster' relief: every cell becomes a small rounded bump."""
    co = get_co(ob)
    n = get_normals(ob)
    f1, _ = cellular(co, cell, seed)
    bump = np.clip(1.0 - f1 * 1.15, 0, 1) ** 0.6
    set_co(ob, co + n * (bump * amp)[:, None])
    return bump


def deform(ob, fn):
    co = get_co(ob)
    set_co(ob, fn(co))
    return ob


def wonk(ob, amp=0.03, scale=0.6, seed=0, lean=(0.0, 0.0), taper=0.0, sag=0.0):
    """Hand-made irregularity: low-frequency jitter, lean (dx/dz, dy/dz), taper with height."""
    co = get_co(ob)
    z0, z1 = co[:, 2].min(), co[:, 2].max()
    h = max(z1 - z0, 1e-6)
    t = (co[:, 2] - z0) / h
    c = co.copy()
    cx, cy = co[:, 0].mean(), co[:, 1].mean()
    c[:, 0] = cx + (co[:, 0] - cx) * (1 - taper * t)
    c[:, 1] = cy + (co[:, 1] - cy) * (1 - taper * t)
    c[:, 0] += lean[0] * (co[:, 2] - z0)
    c[:, 1] += lean[1] * (co[:, 2] - z0)
    if sag:
        w = co[:, 0].max() - co[:, 0].min()
        xr = (co[:, 0] - co[:, 0].min()) / max(w, 1e-6)
        c[:, 2] -= sag * np.sin(np.pi * xr) * t
    for k in range(3):
        c[:, k] += amp * fbm(co * scale + k * 3.1, 2, seed=seed + k)
    set_co(ob, c)
    return ob


def rounded_box(name, size, bevel=0.05, loc=(0, 0, 0), rot=(0, 0, 0), segs=3, smooth_sub=1,
                coll=None, origin="center"):
    """Chunky soft box: bevelled cube + catmull-clark => clay brick. size = full extents."""
    bm = bmesh.new()
    bmesh.ops.create_cube(bm, size=1.0)
    sx, sy, sz = size
    bmesh.ops.scale(bm, vec=Vector((sx, sy, sz)), verts=bm.verts)
    b = min(bevel, min(size) * 0.49)
    bmesh.ops.bevel(bm, geom=list(bm.edges) + list(bm.verts), offset=b, segments=segs,
                    profile=0.5, affect="EDGES", clamp_overlap=True)
    if origin == "bottom":
        bmesh.ops.translate(bm, vec=Vector((0, 0, sz / 2)), verts=bm.verts)
    me = bpy.data.meshes.new(name)
    bm.to_mesh(me)
    bm.free()
    ob = new_mesh_object(name, me, coll)
    if smooth_sub:
        subsurf(ob, smooth_sub)
    ob.rotation_euler = rot
    ob.location = loc
    apply_transform(ob)
    return shade_smooth(ob)


def cylinder(name, r=0.1, h=1.0, verts=16, loc=(0, 0, 0), rot=(0, 0, 0), bevel=0.02, coll=None,
             r_top=None, sub=1):
    bm = bmesh.new()
    bmesh.ops.create_cone(bm, cap_ends=True, cap_tris=False, segments=verts, radius1=r,
                          radius2=r if r_top is None else r_top, depth=h)
    bmesh.ops.translate(bm, vec=Vector((0, 0, h / 2)), verts=bm.verts)
    if bevel:
        edges = [e for e in bm.edges if not e.is_manifold or abs(e.verts[0].co.z - e.verts[1].co.z) < 1e-6]
        bmesh.ops.bevel(bm, geom=edges, offset=bevel, segments=2, profile=0.5, affect="EDGES",
                        clamp_overlap=True)
    me = bpy.data.meshes.new(name)
    bm.to_mesh(me)
    bm.free()
    ob = new_mesh_object(name, me, coll)
    if sub:
        subsurf(ob, sub)
    ob.rotation_euler = rot
    ob.location = loc
    apply_transform(ob)
    return shade_smooth(ob)


def sphere(name, r=0.1, loc=(0, 0, 0), scale=(1, 1, 1), rot=(0, 0, 0), seg=16, rings=10, coll=None):
    bm = bmesh.new()
    bmesh.ops.create_uvsphere(bm, u_segments=seg, v_segments=rings, radius=r)
    me = bpy.data.meshes.new(name)
    bm.to_mesh(me)
    bm.free()
    ob = new_mesh_object(name, me, coll)
    ob.scale = scale
    ob.rotation_euler = rot
    ob.location = loc
    apply_transform(ob)
    return shade_smooth(ob)


def tube(name, pts, radii, verts=10, coll=None, cap=True):
    """Swept tube along a polyline (for trunks, vines, handles, braids)."""
    pts = [Vector(p) for p in pts]
    bm = bmesh.new()
    rings = []
    for i, p in enumerate(pts):
        t = (pts[min(i + 1, len(pts) - 1)] - pts[max(i - 1, 0)]).normalized()
        a = Vector((0, 0, 1)) if abs(t.z) < 0.9 else Vector((1, 0, 0))
        u = t.cross(a).normalized()
        v = t.cross(u).normalized()
        r = radii[i] if hasattr(radii, "__len__") else radii
        ring = [bm.verts.new(p + (u * math.cos(2 * math.pi * k / verts) + v * math.sin(2 * math.pi * k / verts)) * r)
                for k in range(verts)]
        rings.append(ring)
    for a, b in zip(rings[:-1], rings[1:]):
        for k in range(verts):
            bm.faces.new((a[k], a[(k + 1) % verts], b[(k + 1) % verts], b[k]))
    if cap:
        c0 = bm.verts.new(pts[0] - (pts[1] - pts[0]).normalized() * (radii[0] if hasattr(radii, "__len__") else radii) * 0.5)
        c1 = bm.verts.new(pts[-1] + (pts[-1] - pts[-2]).normalized() * (radii[-1] if hasattr(radii, "__len__") else radii) * 0.5)
        for k in range(verts):
            bm.faces.new((rings[0][(k + 1) % verts], rings[0][k], c0))
            bm.faces.new((rings[-1][k], rings[-1][(k + 1) % verts], c1))
    me = bpy.data.meshes.new(name)
    bm.to_mesh(me)
    bm.free()
    ob = new_mesh_object(name, me, coll)
    return shade_smooth(ob)


def place(ob, loc=(0, 0, 0), rot=(0, 0, 0), scale=(1, 1, 1), apply=True):
    ob.location = loc
    ob.rotation_euler = rot
    ob.scale = scale if hasattr(scale, "__len__") else (scale,) * 3
    if apply:
        apply_transform(ob)
    return ob


# --------------------------------------------------------------------------------------------
# gouache vertex painting
# --------------------------------------------------------------------------------------------

def hexc(h):
    h = h.lstrip("#")
    srgb = np.array([int(h[i:i + 2], 16) / 255.0 for i in (0, 2, 4)])
    return np.where(srgb <= 0.04045, srgb / 12.92, ((srgb + 0.055) / 1.055) ** 2.4)


def _attr(ob, name, kind="FLOAT_COLOR"):
    me = ob.data
    a = me.attributes.get(name)
    if a is None:
        a = me.attributes.new(name, kind, "POINT")
    return a


def get_paint(ob):
    a = _attr(ob, "paint")
    arr = np.empty(len(ob.data.vertices) * 4, dtype=np.float32)
    a.data.foreach_get("color", arr)
    return arr.reshape(-1, 4)[:, :3].astype(np.float64)


def set_paint(ob, rgb):
    a = _attr(ob, "paint")
    rgb = np.clip(np.asarray(rgb), 0, 1)
    arr = np.concatenate([rgb, np.ones((len(rgb), 1))], 1).astype(np.float32)
    a.data.foreach_set("color", arr.ravel())


def set_mask(ob, name, values):
    a = _attr(ob, name, "FLOAT")
    v = np.broadcast_to(np.asarray(values, dtype=np.float32), (len(ob.data.vertices),)).copy()
    a.data.foreach_set("value", v)


def init_layers(ob):
    """Make sure every attribute the paint shader reads exists (joins keep them by name)."""
    _attr(ob, "paint")
    for m in ("stone", "woodv", "woodh", "brush"):
        if ob.data.attributes.get(m) is None:
            set_mask(ob, m, 0.0 if m != "brush" else 1.0)
    return ob


def ao_values(ob, rays=12, dist=0.6, others=(), seed=1, bias=0.01):
    """Per-vertex ambient occlusion by ray casting against self (+ other objects)."""
    dg = bpy.context.evaluated_depsgraph_get()
    co = world_co(ob)
    m3 = np.array(ob.matrix_world)[:3, :3]
    n = get_normals(ob) @ m3.T
    n /= np.linalg.norm(n, axis=1, keepdims=True) + 1e-9
    verts, polys = [], []
    off = 0
    for o in (ob,) + tuple(others):
        me = o.data
        me.calc_loop_triangles()
        wc = world_co(o)
        verts.extend(map(tuple, wc))
        tri = np.empty(len(me.loop_triangles) * 3, dtype=np.int64)
        me.loop_triangles.foreach_get("vertices", tri)
        polys.extend(map(tuple, tri.reshape(-1, 3) + off))
        off += len(wc)
    bvh = BVHTree.FromPolygons(verts, polys, epsilon=0.0)
    rng = np.random.default_rng(seed)
    # cosine-weighted hemisphere directions (shared pattern, rotated per vertex)
    u1, u2 = rng.random(rays), rng.random(rays)
    r = np.sqrt(u1)
    th = 2 * np.pi * u2
    local = np.stack([r * np.cos(th), r * np.sin(th), np.sqrt(1 - u1)], 1)
    occ = np.zeros(len(co))
    up = np.array([0, 0, 1.0])
    for i in range(len(co)):
        nn = n[i]
        a = up if abs(nn[2]) < 0.9 else np.array([1.0, 0, 0])
        t = np.cross(nn, a)
        t /= np.linalg.norm(t) + 1e-9
        b = np.cross(nn, t)
        o = Vector(co[i] + nn * bias)
        hits = 0.0
        for d in local:
            w = t * d[0] + b * d[1] + nn * d[2]
            h = bvh.ray_cast(o, Vector(w), dist)
            if h[0] is not None:
                hits += 1.0 - (h[3] / dist) * 0.6
        occ[i] = hits / rays
    return 1.0 - occ


def gouache(ob, dark, light, z_range=None, grad_pow=1.0, noise=0.10, noise_scale=1.6, hue=0.05,
            ao=0.55, ao_tint="#5a4a78", ao_rays=10, ao_dist=0.5, ao_others=(), dirt=0.0,
            dirt_h=0.25, dirt_col="#5b4636", seed=0, top_light=0.0, world=True, mask=None):
    """Paint an object like gouache on clay.

    dark/light: hex colours for the base (bottom / shade side) and top of the gradient.
    ao: strength of the baked occlusion, tinted towards ao_tint (coloured shadows).
    top_light: extra lightening of up-facing surfaces (painted light, not shading).
    mask: optional boolean array -> only those vertices are repainted.
    """
    co = world_co(ob) if world else get_co(ob)
    n = get_normals(ob)
    z = co[:, 2]
    z0, z1 = (z.min(), z.max()) if z_range is None else z_range
    t = np.clip((z - z0) / max(z1 - z0, 1e-6), 0, 1) ** grad_pow
    d, l = hexc(dark), hexc(light)
    col = d[None] * (1 - t[:, None]) + l[None] * t[:, None]
    if top_light:
        col *= 1 + top_light * np.clip(n[:, 2], 0, 1)[:, None]
    if noise:
        v = fbm(co * noise_scale, 3, seed=seed + 11)
        col *= (1 + noise * v)[:, None]
    if hue:
        hv = fbm(co * noise_scale * 0.7 + 5, 2, seed=seed + 23)
        warm = np.array([1.06, 1.0, 0.90])
        cool = np.array([0.93, 0.99, 1.08])
        k = np.clip(hv * 2.5, -1, 1)[:, None] * hue * 10
        col *= np.where(k > 0, 1 + (warm - 1) * k, 1 + (cool - 1) * -k)
    if dirt:
        dz = np.clip(1 - (z - z.min()) / dirt_h, 0, 1) ** 1.5 if world else 0
        dc = hexc(dirt_col)
        col = col * (1 - dirt * dz)[:, None] + dc[None] * (dirt * dz)[:, None]
    if ao:
        a = ao_values(ob, rays=ao_rays, dist=ao_dist, others=ao_others, seed=seed)
        a = np.clip(a, 0, 1) ** 1.2
        tint = hexc(ao_tint)
        shade = (1 - ao) + ao * a
        col = col * shade[:, None] * (1 - 0.5 * ao * (1 - a))[:, None] + \
            col * tint[None] * (0.5 * ao * (1 - a))[:, None] * 2.2
    init_layers(ob)
    if mask is not None:
        old = get_paint(ob)
        col = np.where(np.asarray(mask)[:, None], col, old)
    set_paint(ob, col)
    return ob


def flat(ob, colour, var=0.06, seed=0, scale=3.0):
    co = get_co(ob)
    c = hexc(colour)[None].repeat(len(co), 0)
    if var:
        c *= (1 + var * fbm(co * scale, 2, seed=seed))[:, None]
    init_layers(ob)
    set_paint(ob, c)
    return ob


def tint_where(ob, mask, colour, amount=1.0):
    col = get_paint(ob)
    c = hexc(colour)
    m = np.clip(np.asarray(mask, dtype=float), 0, 1)[:, None] * amount
    set_paint(ob, col * (1 - m) + c[None] * m)


# --------------------------------------------------------------------------------------------
# materials
# --------------------------------------------------------------------------------------------

def _nodes(mat):
    nt = mat.node_tree
    for n in list(nt.nodes):
        nt.nodes.remove(n)
    return nt, nt.nodes, nt.links


def paint_base_color_graph(nt, N, L):
    """Node graph computing the painted base colour from the vertex attributes.
    Returns the output socket. Everything here is baked to a texture at export time."""
    attr = N.new("ShaderNodeAttribute"); attr.attribute_name = "paint"; attr.attribute_type = "GEOMETRY"
    tc = N.new("ShaderNodeTexCoord")
    # brush noise: stretched strokes of slight value/hue variation
    mp = N.new("ShaderNodeMapping"); mp.inputs["Scale"].default_value = (2.2, 2.2, 5.5)
    L.new(tc.outputs["Object"], mp.inputs["Vector"])
    nz = N.new("ShaderNodeTexNoise"); nz.inputs["Scale"].default_value = 2.5
    nz.inputs["Detail"].default_value = 4.0; nz.inputs["Distortion"].default_value = 0.8
    L.new(mp.outputs["Vector"], nz.inputs["Vector"])
    br = N.new("ShaderNodeAttribute"); br.attribute_name = "brush"; br.attribute_type = "GEOMETRY"
    # value multiplier 0.86..1.14
    m1 = N.new("ShaderNodeMapRange"); m1.inputs["To Min"].default_value = 0.86; m1.inputs["To Max"].default_value = 1.14
    m1.inputs["From Min"].default_value = 0.3; m1.inputs["From Max"].default_value = 0.7
    L.new(nz.outputs["Fac"], m1.inputs["Value"])
    mixb = N.new("ShaderNodeMix"); mixb.data_type = "FLOAT"
    mixb.inputs["A"].default_value = 1.0
    L.new(br.outputs["Fac"], mixb.inputs["Factor"])
    L.new(m1.outputs["Result"], mixb.inputs["B"])
    mul = N.new("ShaderNodeVectorMath"); mul.operation = "SCALE"
    L.new(attr.outputs["Color"], mul.inputs[0])
    L.new(mixb.outputs["Result"], mul.inputs["Scale"])
    cur = mul.outputs[0]
    # stone joints: voronoi distance to edge in object space
    st = N.new("ShaderNodeAttribute"); st.attribute_name = "stone"; st.attribute_type = "GEOMETRY"
    mps = N.new("ShaderNodeMapping"); mps.inputs["Scale"].default_value = (2.6, 2.6, 4.2)
    L.new(tc.outputs["Object"], mps.inputs["Vector"])
    wn = N.new("ShaderNodeTexNoise"); wn.inputs["Scale"].default_value = 3.0
    L.new(tc.outputs["Object"], wn.inputs["Vector"])
    wadd = N.new("ShaderNodeVectorMath"); wadd.operation = "MULTIPLY_ADD"
    L.new(wn.outputs["Color"], wadd.inputs[0]); wadd.inputs[1].default_value = (0.18, 0.18, 0.18)
    L.new(mps.outputs["Vector"], wadd.inputs[2])
    vor = N.new("ShaderNodeTexVoronoi"); vor.feature = "DISTANCE_TO_EDGE"; vor.inputs["Scale"].default_value = 1.0
    L.new(wadd.outputs[0], vor.inputs["Vector"])
    vorc = N.new("ShaderNodeTexVoronoi"); vorc.feature = "F1"; vorc.inputs["Scale"].default_value = 1.0
    L.new(wadd.outputs[0], vorc.inputs["Vector"])
    jr = N.new("ShaderNodeMapRange"); jr.inputs["From Min"].default_value = 0.025; jr.inputs["From Max"].default_value = 0.075
    jr.inputs["To Min"].default_value = 1.0; jr.inputs["To Max"].default_value = 0.0
    L.new(vor.outputs["Distance"], jr.inputs["Value"])
    jm = N.new("ShaderNodeMath"); jm.operation = "MULTIPLY"
    L.new(jr.outputs["Result"], jm.inputs[0]); L.new(st.outputs["Fac"], jm.inputs[1])
    # per-stone value variation
    cv = N.new("ShaderNodeSeparateColor"); L.new(vorc.outputs["Color"], cv.inputs[0])
    cvr = N.new("ShaderNodeMapRange"); cvr.inputs["To Min"].default_value = 0.85; cvr.inputs["To Max"].default_value = 1.12
    L.new(cv.outputs[0], cvr.inputs["Value"])
    cvm = N.new("ShaderNodeMix"); cvm.data_type = "FLOAT"; cvm.inputs["A"].default_value = 1.0
    L.new(st.outputs["Fac"], cvm.inputs["Factor"]); L.new(cvr.outputs["Result"], cvm.inputs["B"])
    mul2 = N.new("ShaderNodeVectorMath"); mul2.operation = "SCALE"
    L.new(cur, mul2.inputs[0]); L.new(cvm.outputs["Result"], mul2.inputs["Scale"])
    joint_col = N.new("ShaderNodeVectorMath"); joint_col.operation = "MULTIPLY"
    L.new(attr.outputs["Color"], joint_col.inputs[0]); joint_col.inputs[1].default_value = (0.42, 0.36, 0.44)
    mixj = N.new("ShaderNodeMix"); mixj.data_type = "RGBA"
    L.new(jm.outputs[0], mixj.inputs["Factor"])
    L.new(mul2.outputs[0], mixj.inputs[6]); L.new(joint_col.outputs[0], mixj.inputs[7])
    cur = mixj.outputs[2]
    # wood grain (vertical / horizontal)
    for axis, aname in (("Z", "woodv"), ("X", "woodh")):
        wa = N.new("ShaderNodeAttribute"); wa.attribute_name = aname; wa.attribute_type = "GEOMETRY"
        mpw = N.new("ShaderNodeMapping")
        mpw.inputs["Scale"].default_value = (1.0, 7.0, 0.35) if axis == "Z" else (0.35, 7.0, 7.0)
        if axis == "Z":
            mpw.inputs["Scale"].default_value = (7.0, 7.0, 0.35)
        L.new(tc.outputs["Object"], mpw.inputs["Vector"])
        wv = N.new("ShaderNodeTexNoise"); wv.inputs["Scale"].default_value = 3.0
        wv.inputs["Detail"].default_value = 6.0; wv.inputs["Distortion"].default_value = 1.5
        L.new(mpw.outputs["Vector"], wv.inputs["Vector"])
        wr = N.new("ShaderNodeMapRange"); wr.inputs["From Min"].default_value = 0.35; wr.inputs["From Max"].default_value = 0.65
        wr.inputs["To Min"].default_value = 0.72; wr.inputs["To Max"].default_value = 1.12
        L.new(wv.outputs["Fac"], wr.inputs["Value"])
        wm = N.new("ShaderNodeMix"); wm.data_type = "FLOAT"; wm.inputs["A"].default_value = 1.0
        L.new(wa.outputs["Fac"], wm.inputs["Factor"]); L.new(wr.outputs["Result"], wm.inputs["B"])
        sm = N.new("ShaderNodeVectorMath"); sm.operation = "SCALE"
        L.new(cur, sm.inputs[0]); L.new(wm.outputs["Result"], sm.inputs["Scale"])
        cur = sm.outputs[0]
    return cur


def mat_paint(name="opaque", rough=0.82, double_sided=False):
    """The gouache material. Base colour = painted attributes + brush/stone/wood patterns."""
    key = name
    mat = bpy.data.materials.get(key)
    if mat:
        return mat
    mat = bpy.data.materials.new(key)
    nt, N, L = _nodes(mat)
    out = N.new("ShaderNodeOutputMaterial")
    bs = N.new("ShaderNodeBsdfPrincipled")
    bs.inputs["Roughness"].default_value = rough
    bs.inputs["Specular IOR Level"].default_value = 0.35
    L.new(paint_base_color_graph(nt, N, L), bs.inputs["Base Color"])
    L.new(bs.outputs[0], out.inputs["Surface"])
    mat.use_backface_culling = not double_sided
    mat["clay_kind"] = "paint"
    mat["rough"] = rough
    return mat


def mat_emit(name, colour, strength=6.0, base="#ffd9a0"):
    mat = bpy.data.materials.get(name)
    if mat:
        return mat
    mat = bpy.data.materials.new(name)
    nt, N, L = _nodes(mat)
    out = N.new("ShaderNodeOutputMaterial")
    bs = N.new("ShaderNodeBsdfPrincipled")
    c = tuple(hexc(base)) + (1,)
    bs.inputs["Base Color"].default_value = c
    bs.inputs["Roughness"].default_value = 0.4
    bs.inputs["Emission Color"].default_value = tuple(hexc(colour)) + (1,)
    bs.inputs["Emission Strength"].default_value = strength
    L.new(bs.outputs[0], out.inputs["Surface"])
    mat["clay_kind"] = "emit"
    return mat


def set_emit_strength(name, strength):
    mat = bpy.data.materials.get(name)
    if mat:
        for n in mat.node_tree.nodes:
            if n.type == "BSDF_PRINCIPLED":
                n.inputs["Emission Strength"].default_value = strength


def assign(ob, mat):
    """Give the whole mesh a single material slot."""
    me = ob.data
    me.materials.clear()
    me.materials.append(mat)
    if len(me.polygons):
        me.polygons.foreach_set("material_index", np.zeros(len(me.polygons), np.int32))
    return ob


def finish(ob, mat=None, coll=None):
    init_layers(ob)
    assign(ob, mat or mat_paint())
    if coll is not None:
        for c in list(ob.users_collection):
            c.objects.unlink(ob)
        coll.objects.link(ob)
    return ob


def rng(seed):
    return random.Random(seed)
