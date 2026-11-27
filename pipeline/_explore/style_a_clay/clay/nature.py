"""clay.nature -- organic assets: trees, bushes, rocks, fairy chimneys, ground, grass, hills, clouds."""
import math

import bpy
import numpy as np
from mathutils import Vector

from . import core as C

# Chapter I (Kapadokya) five-colour script, used across the diorama
PEACH = "#e9b48c"      # dominant: rock
SAGE = "#8fa765"       # secondary: vegetation
LAVENDER = "#7c6e9f"   # shadow
MARIGOLD = "#eaa23a"   # accent
CREAM = "#fbe6c2"      # light


# --------------------------------------------------------------------------------------------
# foliage
# --------------------------------------------------------------------------------------------

def cluster_layout(rng, clusters, r_scale=1.0):
    """Storybook foliage: a cluster of billows at every branch end.

    clusters: list of (centre xyz, size). Each cluster = 1 big billow, 2-4 medium ones pushed
    outwards/upwards and 3-6 small ones along its rim: big-medium-small rhythm with gaps
    between clusters so the crown reads as layered billows, never as a sphere."""
    clumps = []
    allc = np.array([c[0] for c in clusters])
    gc = allc.mean(0)
    for (c, s) in clusters:
        c = np.array(c, float)
        out = c - gc
        out[2] = max(out[2], 0) * 0.5 + 0.35 * np.linalg.norm(out) + 0.3
        out /= np.linalg.norm(out) + 1e-9
        rb = s * rng.uniform(0.85, 1.0) * r_scale
        clumps.append((c, rb, 0))
        for k in range(rng.randint(2, 4)):
            a = rng.uniform(0, 2 * math.pi)
            d = np.array([math.cos(a), math.sin(a) * 0.7, rng.uniform(-0.1, 0.6)])
            d = d / np.linalg.norm(d) * 0.6 + out * 0.5
            clumps.append((c + d * rb * 0.95, rb * rng.uniform(0.48, 0.64), 1))
        for k in range(rng.randint(1, 3)):
            a = rng.uniform(0, 2 * math.pi)
            d = np.array([math.cos(a), math.sin(a) * 0.6, rng.uniform(-0.6, 0.3)])
            d = d / np.linalg.norm(d) * 0.75 + out * 0.45
            d = d / np.linalg.norm(d)
            clumps.append((c + d * rb * 1.12, rb * rng.uniform(0.28, 0.42), 2))
    return clumps


def _billow(name, p, r, rng, res):
    """One leafy clump: a ball with a flatter underside and 2-3 lumps on top (a little cumulus)."""
    el = [dict(t="ELLIPSOID", co=tuple(p), r=r, s=(r * 1.15, r * 1.0, r * 0.66))]
    for k in range(rng.randint(2, 3)):
        a = rng.uniform(0, 2 * math.pi)
        q = p + np.array([math.cos(a) * r * 0.42, math.sin(a) * r * 0.32, r * rng.uniform(0.18, 0.38)])
        el.append(dict(t="ELLIPSOID", co=tuple(q), r=r * 0.6, s=(r * 0.62, r * 0.6, r * 0.48)))
    return C.blobs(name, el, res=res)


def leaf_shape(name, length=0.14, width=0.07, thick=0.018):
    ob = C.sphere(name, 1.0, seg=10, rings=6, scale=(length / 2, width / 2, thick / 2))
    co = C.get_co(ob)
    x = co[:, 0] / (length / 2)
    co[:, 1] *= (1 - np.abs(x) ** 2) ** 0.5 * 1.1          # pointed tips
    co[:, 2] += (x ** 2) * length * 0.12                     # cupped
    C.set_co(ob, co)
    return ob


def canopy(name, clusters, seed=1, res=0.07, voxel=0.045, leaf_cell=0.17, leaf_amp=0.05,
           dark="#22433f", mid="#5c9a52", light="#e2e585", ao_tint="#25406a", loose_leaves=26, r_scale=1.0,
           core=None):
    rng = C.rng(seed)
    clumps = cluster_layout(rng, clusters, r_scale)
    obs = [_billow("cl", np.array(p), r, rng, res) for p, r, _ in clumps]
    if core is not None:   # a recessed dark inner mass so gaps are not see-through
        obs.append(C.blobs("core", [dict(t="ELLIPSOID", co=core[0], r=1.0, s=core[1])], res=res))
    ob = C.join(obs, name)
    C.remesh(ob, voxel)
    C.smooth(ob, 2, 0.35)
    C.displace(ob, 0.05, 1.1, seed)
    bump = C.leafy(ob, leaf_cell, leaf_amp, seed)
    C.smooth(ob, 1, 0.3)
    co = C.get_co(ob)
    allc = np.array([c[0] for c in clumps])
    zr = (allc[:, 2].min() - 1.0, allc[:, 2].max() + 0.8)
    # gradient dark->mid->light with height (sky-lit painting, valid at every hour)
    C.gouache(ob, dark, mid, z_range=zr, grad_pow=0.8, noise=0.10, noise_scale=1.3, hue=0.05, ao=0.65,
              ao_tint=ao_tint, ao_rays=10, ao_dist=0.6, seed=seed, top_light=0.0)
    col = C.get_paint(ob)
    n = C.get_normals(ob)
    # each billow: lit cap, dark cool underside -> layered billows readable even in flat light
    centres = allc
    rads = np.array([c[1] for c in clumps])
    d = np.linalg.norm(co[:, None, :] - centres[None], axis=2) - rads[None]
    near = d.argmin(1)
    local = np.clip((co[:, 2] - centres[near, 2]) / rads[near], -1, 1)
    up = np.clip(n[:, 2], -1, 1)
    litc = C.hexc(light)
    k = np.clip(0.55 * (local + 0.25) + 0.45 * up, 0, 1) ** 1.3
    col = col * (1 - k[:, None] * 0.75) + litc[None] * (k[:, None] * 0.75) * (col.mean(1, keepdims=True) * 0 + 1)
    under = np.clip(-local - 0.1, 0, 1) * np.clip(-up + 0.2, 0, 1)
    col = col * (1 - 0.45 * under[:, None]) + C.hexc(ao_tint)[None] * 0.45 * under[:, None] * 0.6
    col *= (0.86 + 0.24 * bump)[:, None]
    jitter = np.array([[rng.uniform(0.9, 1.1), rng.uniform(0.96, 1.06), rng.uniform(0.85, 1.05)] for _ in clumps])
    col *= jitter[near]
    C.set_paint(ob, col)
    C.set_mask(ob, "brush", 1.0)
    leaves = []
    smalls = [c for c in clumps if c[2] == 2] or clumps
    gc = allc.mean(0)
    for i in range(loose_leaves):
        p, r, _ = smalls[rng.randrange(len(smalls))]
        p = np.array(p)
        out = p - gc
        out /= np.linalg.norm(out) + 1e-9
        q = p + out * r * rng.uniform(1.05, 1.5) + np.array([rng.uniform(-0.1, 0.1), rng.uniform(-0.1, 0.1), rng.uniform(-0.25, 0.05)])
        lf = leaf_shape("lf", rng.uniform(0.13, 0.19), rng.uniform(0.06, 0.085))
        C.place(lf, tuple(q), (rng.uniform(-0.9, 0.9), rng.uniform(-0.7, 0.7), rng.uniform(0, 6.28)))
        C.gouache(lf, mid, light, z_range=zr, noise=0.05, ao=0.0, seed=i, top_light=0.2)
        leaves.append(lf)
    if leaves:
        ob = C.join([ob] + leaves, name)
    return ob


def trunk(name, base=(0, 0, 0), height=2.6, r0=0.26, limbs=None, seed=2, lean=0.08):
    rng = C.rng(seed)
    bx, by, bz = base
    pts = [(bx, by, bz - 0.1), (bx + lean * 0.3, by, bz + height * 0.35), (bx + lean * 0.8, by + 0.02, bz + height * 0.7),
           (bx + lean, by + 0.05, bz + height)]
    tubes = [C.tube("tr", pts, [r0 * 1.25, r0, r0 * 0.85, r0 * 0.7], verts=14)]
    top = Vector(pts[-1])
    limbs = limbs or [((-0.9, 0.1, 1.3), 0.15), ((0.85, -0.2, 1.5), 0.14), ((0.1, 0.4, 1.8), 0.12), ((-0.3, -0.35, 1.2), 0.1)]
    for d, r in limbs:
        mid = top + Vector(d) * 0.5 + Vector((0, 0, 0.15))
        end = top + Vector(d)
        tubes.append(C.tube("lb", [top - Vector((0, 0, 0.3)), mid, end], [r * 1.5, r, r * 0.55], verts=10))
        # a twig pair
        tw = end + Vector((rng.uniform(-0.3, 0.3), rng.uniform(-0.2, 0.2), 0.35))
        tubes.append(C.tube("tw", [mid, tw], [r * 0.6, r * 0.3], verts=8))
    roots = []
    for k in range(5):
        a = k * 2 * math.pi / 5 + rng.uniform(-0.3, 0.3)
        roots.append(dict(t="ELLIPSOID", co=(bx + math.cos(a) * r0 * 1.2, by + math.sin(a) * r0 * 1.2, bz + 0.05),
                          r=r0 * 0.55, s=(r0 * 1.0, r0 * 0.45, r0 * 0.35), rot=(0, 0, a)))
    rb = C.blobs("roots", roots, res=0.03)
    ob = C.join(tubes + [rb], name)
    C.remesh(ob, 0.03)
    C.smooth(ob, 6, 0.6)
    C.displace(ob, 0.025, 3.0, seed)
    C.gouache(ob, "#4d3b40", "#a3876d", noise=0.15, ao=0.6, ao_rays=8, ao_dist=0.4, dirt=0.5, dirt_h=0.4,
              ao_tint="#4a3f6b", seed=seed, top_light=0.15)
    C.set_mask(ob, "woodv", 0.6)
    return ob


HERO_CLUSTERS = [((-1.55, 0.1, 3.4), 0.9), ((1.6, -0.15, 3.3), 0.85), ((-0.45, 0.25, 5.0), 1.15),
                 ((1.0, 0.0, 4.75), 0.95), ((0.1, -0.7, 3.65), 0.75), ((-1.85, -0.3, 4.45), 0.62),
                 ((2.1, 0.3, 4.2), 0.58), ((0.45, 0.5, 5.75), 0.6), ((-1.0, 0.7, 4.1), 0.8),
                 ((0.55, 0.75, 3.5), 0.7), ((-0.75, -0.55, 3.15), 0.55)]


def hero_tree(name="tree_hero", loc=(0, 0, 0), seed=21):
    t = trunk(name + "_trunk", (0, 0, 0), height=2.5, r0=0.3, seed=seed, lean=0.12,
              limbs=[((-1.15, 0.1, 0.95), 0.17), ((1.15, -0.15, 0.85), 0.16), ((-0.4, 0.2, 2.1), 0.15),
                     ((0.7, 0.0, 1.9), 0.14), ((0.0, -0.45, 1.1), 0.12)])
    C.finish(t)
    can = canopy(name + "_canopy", HERO_CLUSTERS, seed=seed, core=((0.1, 0.4, 4.1), (1.4, 0.8, 0.9)))
    C.finish(can, C.mat_paint("foliage", rough=0.85, double_sided=True))
    for o in (t, can):
        C.place(o, loc)
    return t, can


def small_tree(name="tree_small", loc=(0, 0, 0), seed=31, scale=1.0):
    t = trunk(name + "_trunk", (0, 0, 0), height=1.6, r0=0.17, seed=seed, lean=-0.06,
              limbs=[((-0.55, 0.1, 0.8), 0.09), ((0.5, -0.1, 0.9), 0.08), ((0.0, 0.2, 1.2), 0.07)])
    C.finish(t)
    cl = [((-0.7, 0.0, 2.45), 0.6), ((0.65, -0.1, 2.5), 0.58), ((0.0, 0.1, 3.15), 0.66), ((0.1, -0.35, 2.3), 0.5)]
    can = canopy(name + "_canopy", cl, seed=seed, res=0.05, voxel=0.035, leaf_cell=0.12, leaf_amp=0.025,
                 dark="#253f44", mid="#5a8a55", light="#b2cd74", loose_leaves=12,
                 core=((0, 0.2, 2.6), (0.8, 0.5, 0.6)))
    C.finish(can, C.mat_paint("foliage", rough=0.85, double_sided=True))
    for o in (t, can):
        C.place(o, loc, scale=(scale,) * 3)
    return t, can


def bush(name="bush", loc=(0, 0, 0), size=(1.1, 0.8, 0.75), seed=41, dark="#203f3a", mid="#4f8048",
         light="#b4cf6c", flowers=None, loose=8):
    sx, sy, sz = size
    rng = C.rng(seed)
    cl = [((-sx * 0.45, 0, sz * 0.45), sz * 0.55), ((sx * 0.45, 0.05, sz * 0.42), sz * 0.5),
          ((0.0, -0.05, sz * 0.75), sz * 0.62), ((rng.uniform(-0.2, 0.2) * sx, sy * 0.3, sz * 0.6), sz * 0.5)]
    ob = canopy(name, cl, seed=seed, res=0.04, voxel=0.028, leaf_cell=0.1, leaf_amp=0.022,
                dark=dark, mid=mid, light=light, loose_leaves=loose)
    co = C.get_co(ob)
    co[:, 2] = np.maximum(co[:, 2], -0.02)
    C.set_co(ob, co)
    parts = [ob]
    if flowers:
        co = C.get_co(ob)
        n = C.get_normals(ob)
        idx = [i for i in range(len(co)) if n[i, 2] > -0.1 and co[i, 2] > sz * 0.4]
        for k in range(flowers[1]):
            i = rng.choice(idx)
            f = C.blobs("fl", [dict(co=tuple(co[i] + n[i] * 0.02 + np.array([math.cos(t), math.sin(t), 0]) * 0.022), r=0.02)
                               for t in np.linspace(0, 6.28, 6)[:-1]], res=0.008)
            C.flat(f, flowers[0], 0.08, seed=k)
            parts.append(f)
    ob = C.join(parts, name)
    C.finish(ob, C.mat_paint("foliage", rough=0.85, double_sided=True))
    return C.place(ob, loc)


# --------------------------------------------------------------------------------------------
# rocks
# --------------------------------------------------------------------------------------------

def boulder(name="boulder", loc=(0, 0, 0), size=1.0, seed=51, moss=True, dark="#7b6a7e", light="#e2c4a2"):
    rng = C.rng(seed)
    el = [dict(t="ELLIPSOID", co=(0, 0, 0.35 * size), r=0.5 * size, s=(0.75 * size, 0.55 * size, 0.45 * size))]
    for k in range(4):
        a = rng.uniform(0, 6.28)
        el.append(dict(t="ELLIPSOID", co=(math.cos(a) * 0.35 * size, math.sin(a) * 0.25 * size, rng.uniform(0.2, 0.5) * size),
                       r=0.3 * size, s=(0.42 * size, 0.33 * size, 0.3 * size), rot=(0, rng.uniform(-0.5, 0.5), a)))
    ob = C.blobs(name, el, res=0.04 * size)
    C.remesh(ob, 0.03 * size)
    # chunky planar facets: quantise the noise slightly
    C.displace(ob, 0.08 * size, 1.4 / size, seed, octaves=2)
    C.displace(ob, 0.02 * size, 5.0 / size, seed + 1, octaves=2)
    C.smooth(ob, 2, 0.4)
    co = C.get_co(ob)
    co[:, 2] = np.maximum(co[:, 2], -0.05)
    C.set_co(ob, co)
    C.gouache(ob, dark, light, noise=0.16, noise_scale=2.0, ao=0.7, ao_rays=10, ao_dist=0.5 * size, dirt=0.4,
              dirt_h=0.2 * size, seed=seed, top_light=0.35)
    if moss:
        n = C.get_normals(ob)
        co = C.get_co(ob)
        m = np.clip((n[:, 2] - 0.45) * 2.2, 0, 1) * np.clip(0.6 + C.fbm(co * 3, 2, seed=seed) * 1.5, 0, 1)
        C.tint_where(ob, m, "#7f9b4a", 0.85)
        C.tint_where(ob, m * np.clip(C.fbm(co * 7, 2, seed=seed + 3), 0, 1) * 2, "#b8c86a", 0.5)
    C.finish(ob)
    return C.place(ob, loc)


def fairy_chimney(name="fairy_chimney", loc=(0, 0, 0), height=7.5, seed=61, door=True):
    """Cone of soft tuff with a dark basalt cap, erosion strata, a carved door and a tiny window."""
    rng = C.rng(seed)
    el = []
    n = 14
    for i in range(n):
        t = i / (n - 1)
        r = 1.55 * (1 - t) ** 0.8 + 0.42
        el.append(dict(t="ELLIPSOID", co=(rng.uniform(-0.05, 0.05) + t * 0.25, rng.uniform(-0.05, 0.05), t * height * 0.86),
                       r=r, s=(r * 1.05, r, r * 0.8)))
    body = C.blobs(name + "_body", el, res=0.12)
    cap = C.blobs(name + "_cap", [dict(t="ELLIPSOID", co=(0.3, 0, height * 0.9), r=0.7, s=(0.95, 0.85, 0.5)),
                                  dict(co=(0.45, 0.1, height * 0.98), r=0.38)], res=0.06)
    C.displace(cap, 0.06, 2.0, seed)
    ob = C.join([body, cap], name)
    C.remesh(ob, 0.06)
    C.smooth(ob, 2, 0.5)
    co = C.get_co(ob)
    n = C.get_normals(ob)
    # erosion strata: horizontal soft grooves
    groove = np.sin(co[:, 2] * 4.2 + C.fbm(co * 0.8, 2, seed=seed) * 2.0)
    C.set_co(ob, co + n * (0.07 * np.clip(groove, -1, 0.2) + 0.08 * C.fbm(co * 0.9, 3, seed=seed))[:, None])
    co = C.get_co(ob)
    n = C.get_normals(ob)
    # carved door (arched recess facing the camera) and a tiny window
    def recess(cx, cz, w, h, depth):
        u = (co[:, 0] - cx) / (w / 2)
        v = (co[:, 2] - cz) / (h / 2)
        arch = np.where(v > 0.4, u ** 2 + ((v - 0.4) / 0.6) ** 2, u ** 2)
        inside = (arch < 1.0) & (v > -1) & (n[:, 1] < -0.3)
        soft = np.clip((1 - arch) * 4, 0, 1) * inside
        return soft, inside
    door_soft, door_in = recess(-0.05, 1.0, 0.95, 1.9, 0.25) if door else (np.zeros(len(co)), np.zeros(len(co), bool))
    win_soft, win_in = recess(0.3, 3.6, 0.42, 0.5, 0.15)
    co2 = co.copy()
    co2[:, 1] += 0.22 * door_soft + 0.14 * win_soft
    C.set_co(ob, co2)
    zt = height * 0.86
    C.gouache(ob, "#a77f85", "#f4c69a", z_range=(0, zt), grad_pow=0.8, noise=0.14, noise_scale=1.0, hue=0.06,
              ao=0.7, ao_rays=10, ao_dist=1.2, dirt=0.25, dirt_h=1.0, dirt_col="#8a6a6a", seed=seed, top_light=0.25)
    col = C.get_paint(ob)
    strata = np.clip(np.sin(co[:, 2] * 4.2 + C.fbm(co * 0.8, 2, seed=seed) * 2.0), 0, 1)
    col *= (1 - 0.2 * strata)[:, None]
    capm = np.clip((co[:, 2] - (height * 0.84)) * 4, 0, 1)
    capcol = C.hexc("#5d4a55")
    col = col * (1 - capm[:, None]) + capcol[None] * capm[:, None] * (0.75 + 0.5 * np.clip(n[:, 2], 0, 1))[:, None]
    C.set_paint(ob, col)
    C.tint_where(ob, door_soft, "#3a2a3a", 0.9)
    C.tint_where(ob, win_soft, "#2c2233", 0.95)
    C.finish(ob)
    parts = [ob]
    if door:
        # painted blue door with frame inside the recess
        sel = door_soft > 0.6
        dy = float(np.median(co2[sel, 1])) - 0.03 if sel.any() else -1.5
        d = C.rounded_box("door", (0.62, 0.08, 1.45), bevel=0.04, loc=(-0.05, dy, 0.78))
        C.gouache(d, "#2d5f86", "#5c9bc3", noise=0.1, ao=0.4, ao_rays=6, ao_dist=0.2, seed=seed)
        C.set_mask(d, "woodv", 1.0)
        C.finish(d)
        parts.append(d)
    return [C.place(p, loc) for p in parts]


# --------------------------------------------------------------------------------------------
# ground, grass, flowers, pebbles
# --------------------------------------------------------------------------------------------

def path_mask(x, y):
    """Soft mask of the path band (wavy edges)."""
    edge = 1.12 + 0.16 * np.sin(x * 0.9 + 1.3) + 0.08 * np.sin(x * 2.3)
    centre = 0.05 * np.sin(x * 0.4)
    return np.clip((edge - np.abs(y - centre)) / 0.18, 0, 1)


def _front_drop(y):
    """The diorama falls away gently in front of the path (foreground layer sits lower)."""
    t = np.clip((-y - 1.6) / 5.0, 0, 1)
    return -0.45 * t * t


def ground(name="ground", x0=-16, x1=16, y0=-13, y1=45, seed=71):
    xs = np.arange(x0, x1 + 1e-6, 0.12)
    ys = np.concatenate([np.arange(y0, 6, 0.12), np.arange(6, 16, 0.35), np.arange(16, y1 + 1e-6, 1.2)])
    X, Y = np.meshgrid(xs, ys, indexing="ij")
    p = np.stack([X.ravel(), Y.ravel(), np.zeros(X.size)], 1)
    pm = path_mask(p[:, 0], p[:, 1])
    z = 0.06 * C.fbm(p * 0.6, 3, seed=seed) + 0.03 * C.fbm(p * 2.5, 2, seed=seed + 1)
    z = z * (1 - 0.7 * pm) + 0.04 * (1 - pm)          # verges slightly raised
    back = np.clip((p[:, 1] - 3.0) / 10, 0, 1)
    z += back * (0.4 * C.fbm(p * 0.15, 3, seed=seed + 2) + 0.3)
    z += _front_drop(p[:, 1])
    p[:, 2] = z
    nx, ny = len(xs), len(ys)
    faces = []
    idx = np.arange(nx * ny).reshape(nx, ny)
    a = idx[:-1, :-1].ravel(); b = idx[1:, :-1].ravel(); c = idx[1:, 1:].ravel(); d = idx[:-1, 1:].ravel()
    faces = np.stack([a, b, c, d], 1)
    me = bpy.data.meshes.new(name)
    me.from_pydata(p.tolist(), [], faces.tolist())
    me.update()
    ob = C.new_mesh_object(name, me)
    C.shade_smooth(ob)
    # paint
    grass_d, grass_l = C.hexc("#6a8748"), C.hexc("#cdd377")
    g = np.clip(0.5 + 0.8 * C.fbm(p * 0.5, 3, seed=seed + 4), 0, 1)
    col = grass_d[None] * (1 - g[:, None]) + grass_l[None] * g[:, None]
    dry = np.clip(C.fbm(p * 0.3, 2, seed=seed + 9) * 2, 0, 1)
    col = col * (1 - 0.35 * dry[:, None]) + C.hexc("#c8b071")[None] * 0.35 * dry[:, None]
    earth_d, earth_l = C.hexc("#c08a66"), C.hexc("#f6d3a6")
    e = np.clip(0.55 + 0.9 * C.fbm(p * np.array([0.8, 3.0, 1]), 3, seed=seed + 5), 0, 1)
    ruts = np.exp(-((np.abs(p[:, 1] - 0.05 * np.sin(p[:, 0] * 0.4)) - 0.42) / 0.09) ** 2)
    ecol = earth_d[None] * (1 - e[:, None]) + earth_l[None] * e[:, None]
    ecol *= (1 - 0.18 * ruts)[:, None]
    edge = np.clip(pm * (1 - pm) * 4, 0, 1)
    col = col * (1 - pm[:, None]) + ecol * pm[:, None]
    col = col * (1 - 0.25 * edge[:, None]) + C.hexc("#8e7a4e")[None] * 0.25 * edge[:, None]
    front = np.clip((-p[:, 1] - 1.8) / 4.0, 0, 1)
    col = col * (1 - 0.35 * front[:, None]) + C.hexc("#2c3d34")[None] * 0.2 * front[:, None]
    # far ground lavender-peach (rock valley floor)
    far = np.clip((p[:, 1] - 8) / 20, 0, 1)
    col = col * (1 - far[:, None]) + C.hexc("#c99d84")[None] * far[:, None] * (0.9 + 0.2 * g[:, None])
    C.init_layers(ob)
    C.set_paint(ob, col)
    C.finish(ob)
    return ob


def ground_height(x, y, seed=71):
    p = np.array([[x, y, 0.0]])
    pm = path_mask(p[:, 0], p[:, 1])
    z = 0.06 * C.fbm(p * 0.6, 3, seed=seed) + 0.03 * C.fbm(p * 2.5, 2, seed=seed + 1)
    z = z * (1 - 0.7 * pm) + 0.04 * (1 - pm)
    back = np.clip((p[:, 1] - 3.0) / 10, 0, 1)
    z += back * (0.4 * C.fbm(p * 0.15, 3, seed=seed + 2) + 0.3)
    z += _front_drop(p[:, 1])
    return float(z[0])


def grass_tuft(name, seed=0, blades=9, height=0.32, dark="#4c6b3c", light="#c4d06c", flower=None):
    rng = C.rng(seed)
    parts = []
    for i in range(blades):
        a = rng.uniform(0, 6.28)
        lean = rng.uniform(0.15, 0.6)
        h = height * rng.uniform(0.6, 1.1)
        bx, by = math.cos(a) * 0.04, math.sin(a) * 0.04
        pts = [(bx, by, 0), (bx + math.cos(a) * lean * h * 0.25, by + math.sin(a) * lean * h * 0.25, h * 0.5),
               (bx + math.cos(a) * lean * h * 0.7, by + math.sin(a) * lean * h * 0.7, h * 0.85),
               (bx + math.cos(a) * lean * h * 1.1, by + math.sin(a) * lean * h * 1.1, h * 0.95)]
        w = 0.032 * rng.uniform(0.8, 1.3)
        b = C.tube("bl", pts, [w, w * 0.8, w * 0.5, w * 0.12], verts=4, cap=False)
        co = C.get_co(b)
        co[:, 1] = by + (co[:, 1] - by) * 0.5
        C.set_co(b, co)
        parts.append(b)
    ob = C.join(parts, name)
    C.gouache(ob, dark, light, z_range=(0, height), grad_pow=0.8, noise=0.08, ao=0.0, seed=seed)
    if flower:
        heads = []
        for k in range(rng.randint(2, 4)):
            a = rng.uniform(0, 6.28)
            hz = height * rng.uniform(0.9, 1.25)
            st = C.tube("st", [(0, 0, 0), (math.cos(a) * 0.05, math.sin(a) * 0.05, hz)], [0.008, 0.006], verts=4)
            C.flat(st, "#5c7a40", 0.05)
            fl = C.blobs("fh", [dict(co=(math.cos(a) * 0.05 + math.cos(t) * 0.022, math.sin(a) * 0.05 + math.sin(t) * 0.022, hz),
                                     r=0.018) for t in np.linspace(0, 6.28, 6)[:-1]] +
                         [dict(co=(math.cos(a) * 0.05, math.sin(a) * 0.05, hz + 0.008), r=0.014)], res=0.006)
            C.flat(fl, flower, 0.08, seed=k)
            cco = C.get_co(fl)
            cent = np.linalg.norm(cco[:, :2] - np.array([math.cos(a) * 0.05, math.sin(a) * 0.05]), axis=1) < 0.014
            C.tint_where(fl, cent, "#e59a2a", 0.9)
            heads += [st, fl]
        ob = C.join([ob] + heads, name)
    C.finish(ob, C.mat_paint("foliage", rough=0.85, double_sided=True))
    return ob


def pebble(name, seed=0, size=0.1, dark="#8a7a7c", light="#e2cdb2"):
    rng = C.rng(seed)
    ob = C.sphere(name, size, seg=12, rings=7, scale=(rng.uniform(0.9, 1.4), rng.uniform(0.8, 1.1), rng.uniform(0.45, 0.65)))
    C.subsurf(ob, 1)
    C.displace(ob, size * 0.12, 3.0 / size * 0.1, seed)
    C.gouache(ob, dark, light, noise=0.12, ao=0.0, seed=seed, top_light=0.3)
    C.finish(ob)
    return ob


def instance(template, name, loc, rot=(0, 0, 0), scale=1.0, coll=None):
    o = bpy.data.objects.new(name, template.data)
    C.link(o, coll)
    o.location = loc
    o.rotation_euler = rot
    o.scale = (scale,) * 3 if not hasattr(scale, "__len__") else scale
    return o


def scatter_verges(seed=81, x0=-13, x1=13, coll=None, avoid=()):
    """Grass tufts, flowers and pebbles along the verges and on the path edges."""
    rng = C.rng(seed)
    tmpl = C.get_collection("_templates")
    tufts = [grass_tuft("tuft%d" % i, seed=i, blades=rng.randint(6, 9)) for i in range(4)]
    tufts += [grass_tuft("tuftd%d" % i, seed=10 + i, dark="#3f5c3c", light="#93b25e", height=0.42) for i in range(2)]
    flowers = [grass_tuft("flw%d" % i, seed=20 + i, blades=6, flower=c, height=0.26)
               for i, c in enumerate(["#fbf1df", "#f2c14a", "#c9a3e6", "#fbf1df", "#ef8f6a"])]
    pebbles = [pebble("peb%d" % i, seed=30 + i, size=0.06 + 0.03 * (i % 3)) for i in range(5)]
    for o in tufts + flowers + pebbles:
        for c in list(o.users_collection):
            c.objects.unlink(o)
        tmpl.objects.link(o)
    tmpl.hide_render = True
    out = []

    def ok(x, y):
        for (ax0, ax1, ay0, ay1) in avoid:
            if ax0 < x < ax1 and ay0 < y < ay1:
                return False
        return True

    for i in range(1700):
        x = rng.uniform(x0, x1)
        side = rng.random()
        if side < 0.32:
            y = rng.uniform(-3.2, -1.0)
        elif side < 0.9:
            y = rng.uniform(0.85, 4.5)
        else:
            y = rng.uniform(-0.9, 0.9)
        pm = path_mask(np.array([x]), np.array([y]))[0]
        if pm > 0.6 and rng.random() < 0.85:
            continue
        dens = C.fbm(np.array([[x * 0.8, y * 0.8, 3.0]]), 2, seed=77)[0]
        if dens < 0.0 and rng.random() < 0.92:
            continue
        if not ok(x, y):
            continue
        z = ground_height(x, y)
        r = rng.random()
        if r < 0.72:
            t = rng.choice(tufts)
            s = rng.uniform(0.7, 1.4) * (0.75 if pm > 0.3 else 1.0)
            if -1.6 < y < 0:
                s *= 0.7
        elif r < 0.88:
            t = rng.choice(flowers)
            s = rng.uniform(0.8, 1.2)
        else:
            t = rng.choice(pebbles)
            s = rng.uniform(0.6, 1.6)
        out.append(instance(t, "sc", (x, y, z - 0.01), (0, 0, rng.uniform(0, 6.28)), s, coll))
    # front verge (between camera and path): odd-numbered flower patches and pebble groups
    for k in range(26):
        cxp, cyp = rng.uniform(x0 * 0.5, x1 * 0.5), rng.uniform(-4.6, -2.6)
        if not ok(cxp, cyp):
            continue
        fl = rng.choice(flowers)
        for j in range(rng.choice([3, 5, 7])):
            x, y = cxp + rng.gauss(0, 0.25), cyp + rng.gauss(0, 0.18)
            t = fl if rng.random() < 0.7 else rng.choice(tufts)
            out.append(instance(t, "fp", (x, y, ground_height(x, y) - 0.01), (0, 0, rng.uniform(0, 6.28)),
                                rng.uniform(0.8, 1.3), coll))
        if rng.random() < 0.4:
            for j in range(3):
                x, y = cxp + rng.uniform(-0.5, 0.5), cyp + rng.uniform(-0.3, 0.3)
                out.append(instance(rng.choice(pebbles), "fpb", (x, y, ground_height(x, y) - 0.02),
                                    (0, 0, rng.uniform(0, 6.28)), rng.uniform(1.0, 2.2), coll))
    # cobbles in the path: flattened stones, in loose clusters
    for i in range(260):
        x = rng.uniform(x0, x1)
        y = rng.gauss(0, 0.45)
        pm = path_mask(np.array([x]), np.array([y]))[0]
        if pm < 0.7 or not ok(x, y):
            continue
        if C.fbm(np.array([[x * 0.5, y, 0]]), 2, seed=5)[0] < -0.1:
            continue
        z = ground_height(x, y)
        t = rng.choice(pebbles)
        out.append(instance(t, "cb", (x, y, z - 0.03), (0, 0, rng.uniform(0, 6.28)),
                            (rng.uniform(1.3, 2.2), rng.uniform(1.2, 1.8), 0.6), coll))
    return out


# --------------------------------------------------------------------------------------------
# backdrop layers
# --------------------------------------------------------------------------------------------

def hill_layer(name, y, x0, x1, base_h, var_h, seed, dark, light, spires=0, spire_h=(6, 10), res=0.6, flat_res=None):
    rng = C.rng(seed)
    el = []
    x = x0
    while x < x1:
        w = rng.uniform(0.6, 1.2) * base_h * 2.2
        h = base_h + rng.uniform(-var_h, var_h)
        el.append(dict(t="ELLIPSOID", co=(x, y + rng.uniform(-base_h, base_h) * 0.5, 0), r=h,
                       s=(w * 0.6, base_h * 0.9, h)))
        x += w * 0.55
    for k in range(spires):
        sx = rng.uniform(x0, x1)
        sh = rng.uniform(*spire_h)
        sr = sh * 0.16
        for j in range(5):
            t = j / 4
            el.append(dict(t="ELLIPSOID", co=(sx, y - base_h * 0.3, base_h * 0.4 + t * sh), r=sr * (1.2 - 0.6 * t),
                           s=(sr * (1.3 - 0.7 * t),) * 2 + (sr * 0.9,)))
        el.append(dict(t="ELLIPSOID", co=(sx, y - base_h * 0.3, base_h * 0.4 + sh * 1.08), r=sr * 0.8,
                       s=(sr * 0.9, sr * 0.9, sr * 0.45)))
    ob = C.blobs(name, el, res=res)
    C.displace(ob, base_h * 0.06, 0.6 / base_h * 3, seed)
    co = C.get_co(ob)
    co[:, 2] = np.maximum(co[:, 2], -1.0)
    C.set_co(ob, co)
    C.gouache(ob, dark, light, z_range=(0, base_h + var_h + (spire_h[1] if spires else 0) * 0.6), noise=0.08,
              noise_scale=0.4 / base_h * 3, hue=0.03, ao=0.0, seed=seed, top_light=0.25)
    C.finish(ob)
    return ob


def cloud(name, loc, size=20, seed=91):
    rng = C.rng(seed)
    el = []
    for i in range(9):
        x = rng.uniform(-1, 1) * size * 0.6
        r = size * rng.uniform(0.18, 0.32) * (1 - abs(x) / size * 0.8)
        el.append(dict(co=(x, rng.uniform(-0.15, 0.15) * size, r * 0.5 + rng.uniform(0, 0.15) * size), r=r))
    el.append(dict(t="ELLIPSOID", co=(0, 0, size * 0.08), r=size * 0.2, s=(size * 0.7, size * 0.25, size * 0.12)))
    ob = C.blobs(name, el, res=size * 0.025)
    co = C.get_co(ob)
    co[:, 2] = np.maximum(co[:, 2], size * 0.02)   # flat bottom
    C.set_co(ob, co)
    C.smooth(ob, 3, 0.5)
    C.gouache(ob, "#b9a6c8", "#fff1df", noise=0.05, ao=0.0, seed=seed, top_light=0.2)
    C.finish(ob)
    return C.place(ob, loc)


def fern(name, seed=0, fronds=7, length=0.9, dark="#1f3330", light="#4f6e4a"):
    rng = C.rng(seed)
    parts = []
    for i in range(fronds):
        a = rng.uniform(0, 6.28)
        el = rng.uniform(0.6, 1.1)
        L = length * rng.uniform(0.75, 1.15)
        pts = []
        for t in np.linspace(0, 1, 6):
            pts.append((math.cos(a) * L * t * 0.8, math.sin(a) * L * t * 0.8, L * (math.sin(el) * t - 0.55 * t * t)))
        rad = [0.07 * (1 - t) ** 0.6 + 0.01 for t in np.linspace(0, 1, 6)]
        f = C.tube("fr", pts, rad, verts=6, cap=True)
        co = C.get_co(f)
        # flatten frond into a leafy blade (scale perpendicular in horizontal, squash vertical)
        co[:, 2] = co[:, 2] * 1.0
        C.set_co(f, co)
        parts.append(f)
    ob = C.join(parts, name)
    C.gouache(ob, dark, light, z_range=(0, length * 0.5), noise=0.1, ao=0.0, seed=seed)
    C.finish(ob, C.mat_paint("foliage", rough=0.85, double_sided=True))
    return ob
