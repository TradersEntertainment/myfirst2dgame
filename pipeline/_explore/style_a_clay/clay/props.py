"""clay.props -- small/medium built props: pots, crate, bench, lantern post, fence, cat."""
import math

import bmesh
import bpy
import numpy as np
from mathutils import Vector

from . import core as C


def lathe(name, profile, segs=20, coll=None, close_top=False):
    """Revolve a (r, z) profile around Z. Bottom is capped, top optionally."""
    bm = bmesh.new()
    rings = []
    for r, z in profile:
        rings.append([bm.verts.new((r * math.cos(2 * math.pi * k / segs), r * math.sin(2 * math.pi * k / segs), z))
                      for k in range(segs)])
    for a, b in zip(rings[:-1], rings[1:]):
        for k in range(segs):
            bm.faces.new((a[k], a[(k + 1) % segs], b[(k + 1) % segs], b[k]))
    c = bm.verts.new((0, 0, profile[0][1]))
    for k in range(segs):
        bm.faces.new((rings[0][(k + 1) % segs], rings[0][k], c))
    if close_top:
        c2 = bm.verts.new((0, 0, profile[-1][1]))
        for k in range(segs):
            bm.faces.new((rings[-1][k], rings[-1][(k + 1) % segs], c2))
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    me = bpy.data.meshes.new(name)
    bm.to_mesh(me)
    bm.free()
    ob = C.new_mesh_object(name, me, coll)
    return C.shade_smooth(ob)


def clay_pot(name, h=0.5, r=0.22, kind=0, colour=("#9a4a2e", "#e08a55"), loc=(0, 0, 0), seed=0, band="#f3dcb0"):
    """Chunky terracotta pot with a thick lip; kind 0 = round belly, 1 = tall amphora-ish, 2 = squat bowl."""
    if kind == 0:
        prof = [(0.55, 0), (0.8, 0.05), (1.0, 0.35), (0.95, 0.65), (0.7, 0.85), (0.72, 0.92), (0.82, 0.97),
                (0.78, 1.0), (0.62, 0.98), (0.6, 0.85)]
    elif kind == 1:
        prof = [(0.45, 0), (0.7, 0.08), (0.95, 0.4), (0.85, 0.7), (0.45, 0.88), (0.4, 0.94), (0.55, 1.0),
                (0.5, 1.02), (0.33, 0.97), (0.32, 0.85)]
    else:
        prof = [(0.6, 0), (0.95, 0.12), (1.0, 0.45), (0.95, 0.75), (1.02, 0.85), (0.97, 0.92), (0.85, 0.9),
                (0.8, 0.7)]
    prof = [(a * r, b * h) for a, b in prof]
    ob = lathe(name, prof, 22)
    C.subsurf(ob, 1)
    C.wonk(ob, amp=0.012 * r / 0.2, scale=4.0, seed=seed, lean=(0.03, 0.0))
    C.gouache(ob, colour[0], colour[1], noise=0.1, ao=0.6, ao_rays=8, ao_dist=0.2, dirt=0.5,
              dirt_h=0.12, seed=seed, top_light=0.15)
    co = C.get_co(ob)
    z = co[:, 2] / h
    C.tint_where(ob, np.exp(-((z - 0.62) / 0.05) ** 2), band, 0.85)
    C.tint_where(ob, np.exp(-((z - 0.52) / 0.02) ** 2), "#5b2f2a", 0.6)
    C.finish(ob)
    return C.place(ob, loc)


def crate(name="crate", size=(0.62, 0.5, 0.48), loc=(0, 0, 0), rot=0.0, seed=3):
    sx, sy, sz = size
    parts = []
    n = 3
    for i in range(n):   # front/back planks horizontal
        hgt = sz / n
        for y in (-sy / 2 + 0.03, sy / 2 - 0.03):
            p = C.rounded_box("pl", (sx - 0.02, 0.06, hgt - 0.018), bevel=0.02, loc=(0, y, hgt * (i + 0.5)))
            C.wonk(p, amp=0.006, scale=3, seed=seed + i)
            parts.append(p)
        for x in (-sx / 2 + 0.03, sx / 2 - 0.03):
            p = C.rounded_box("pl", (0.06, sy - 0.08, hgt - 0.018), bevel=0.02, loc=(x, 0, hgt * (i + 0.5)))
            parts.append(p)
    lid = C.rounded_box("lid", (sx + 0.02, sy + 0.02, 0.05), bevel=0.02, loc=(0, 0, sz + 0.02))
    parts.append(lid)
    for x in (-sx / 2, sx / 2):
        for y in (-sy / 2, sy / 2):
            parts.append(C.rounded_box("post", (0.075, 0.075, sz + 0.04), bevel=0.025, loc=(x * 0.96, y * 0.96, sz / 2)))
    ob = C.join(parts, name)
    C.gouache(ob, "#6d4a35", "#c79560", noise=0.12, ao=0.65, ao_rays=8, ao_dist=0.25, dirt=0.4, dirt_h=0.15,
              seed=seed, top_light=0.2)
    C.set_mask(ob, "woodh", 1.0)
    C.finish(ob)
    return C.place(ob, loc, (0, 0, rot))


def bench(name="bench", loc=(0, 0, 0), rot=0.0, seed=5):
    parts = []
    for i, y in enumerate((-0.1, 0.06)):
        parts.append(C.rounded_box("seat", (1.3, 0.15, 0.06), bevel=0.025, loc=(0, y, 0.44 + 0.005 * i)))
    for x in (-0.5, 0.5):
        leg = C.rounded_box("leg", (0.1, 0.32, 0.42), bevel=0.03, loc=(x, -0.02, 0.21))
        C.wonk(leg, amp=0.01, taper=0.1, seed=seed)
        parts.append(leg)
    ob = C.join(parts, name)
    C.wonk(ob, amp=0.01, scale=1.5, sag=0.015, seed=seed)
    C.gouache(ob, "#5d3f2f", "#b98a5d", noise=0.12, ao=0.6, ao_rays=8, ao_dist=0.25, dirt=0.3, dirt_h=0.12,
              seed=seed, top_light=0.25)
    C.set_mask(ob, "woodh", 1.0)
    C.finish(ob)
    return C.place(ob, loc, (0, 0, rot))


def lantern_post(name="lantern_post", loc=(0, 0, 0), seed=7):
    """Wooden post with an arm, brace and a hanging lantern. Returns (post_obj, lantern_obj, glass_obj, light_pos)."""
    parts = []
    post = C.rounded_box("post", (0.16, 0.16, 2.55), bevel=0.045, loc=(0, 0, 1.275))
    C.wonk(post, amp=0.015, scale=0.8, lean=(0.012, 0), taper=0.12, seed=seed)
    arm = C.rounded_box("arm", (0.85, 0.12, 0.12), bevel=0.04, loc=(0.36, 0, 2.38))
    C.wonk(arm, amp=0.008, sag=0.02, seed=seed + 1)
    cap = C.rounded_box("cap", (0.24, 0.24, 0.1), bevel=0.04, loc=(0.03, 0, 2.6))
    brace = C.rounded_box("brace", (0.42, 0.08, 0.08), bevel=0.03, loc=(0.21, 0, 2.17), rot=(0, math.radians(40), 0))
    parts += [post, arm, cap, brace]
    wood = C.join(parts, name + "_wood")
    C.gouache(wood, "#4e3428", "#a67a52", noise=0.12, ao=0.55, ao_rays=8, ao_dist=0.3, dirt=0.5, dirt_h=0.35,
              seed=seed, top_light=0.2)
    C.set_mask(wood, "woodv", 1.0)
    # stone footing
    stones = C.blobs("foot", [dict(co=(math.cos(a) * 0.17, math.sin(a) * 0.17, 0.04), r=0.11 + 0.02 * math.sin(a * 3))
                              for a in np.linspace(0, 2 * math.pi, 7)[:-1]], res=0.025)
    C.gouache(stones, "#8c7a72", "#d9c2a5", noise=0.15, ao=0.5, ao_rays=6, ao_dist=0.15, seed=seed)
    # lantern body
    lx, lz = 0.66, 1.98
    lp = []
    lp.append(C.cylinder("ring", r=0.035, h=0.02, loc=(lx, 0, 2.31), rot=(math.pi / 2, 0, 0), bevel=0.0, verts=10, sub=0))
    lp.append(C.cylinder("hook", r=0.012, h=0.08, loc=(lx, 0, 2.24), bevel=0, verts=6, sub=0))
    roof = C.blobs("lroof", [dict(t="CUBE", co=(lx, 0, lz + 0.19), r=0.03, s=(0.1, 0.1, 0.008)),
                             dict(co=(lx, 0, lz + 0.25), r=0.07)], res=0.012)
    lp.append(roof)
    lp.append(C.rounded_box("base", (0.24, 0.24, 0.05), bevel=0.018, loc=(lx, 0, lz - 0.17)))
    for dx in (-0.1, 0.1):
        for dy in (-0.1, 0.1):
            lp.append(C.rounded_box("bar", (0.03, 0.03, 0.33), bevel=0.01, loc=(lx + dx, dy, lz), smooth_sub=0))
    lant = C.join(lp, name + "_lantern")
    C.gouache(lant, "#2d2a33", "#6b5d55", noise=0.1, ao=0.4, ao_rays=6, ao_dist=0.1, seed=seed, hue=0.02)
    glass = C.rounded_box("glass", (0.19, 0.19, 0.3), bevel=0.02, loc=(lx, 0, lz), smooth_sub=0)
    C.finish(glass, C.mat_emit("emit_lamp", "#ffb35c", 8.0, base="#ffd79a"))
    ob = C.join([wood, stones, lant], name)
    C.finish(ob)
    for o in (ob, glass):
        o.location = loc
        C.apply_transform(o)
    light_pos = (loc[0] + lx, loc[1], loc[2] + lz)
    return ob, glass, light_pos


def picket_fence(name="fence", x0=-3, x1=3, loc=(0, 0, 0), seed=11, height=1.0):
    parts = []
    r = C.rng(seed)
    n = int((x1 - x0) / 0.32)
    for i in range(n + 1):
        x = x0 + i * (x1 - x0) / n
        hh = height * (0.85 + 0.25 * r.random())
        p = C.rounded_box("pk", (0.1, 0.06, hh), bevel=0.03, loc=(x, 0, hh / 2), rot=(0, r.uniform(-0.08, 0.08), 0))
        parts.append(p)
    for z in (0.3 * height, 0.72 * height):
        rail = C.rounded_box("rail", (x1 - x0 + 0.2, 0.06, 0.08), bevel=0.025, loc=((x0 + x1) / 2, 0.06, z))
        C.wonk(rail, amp=0.02, scale=0.5, sag=0.03, seed=seed)
        parts.append(rail)
    ob = C.join(parts, name)
    C.gouache(ob, "#6a5040", "#cdb08a", noise=0.15, ao=0.4, ao_rays=6, ao_dist=0.2, dirt=0.4, dirt_h=0.2, seed=seed)
    C.set_mask(ob, "woodv", 1.0)
    C.finish(ob)
    return C.place(ob, loc)


def stone_wall(name="stone_wall", x0=-4, x1=4, loc=(0, 0, 0), seed=13, height=0.8):
    r = C.rng(seed)
    el = []
    x = x0
    row_h = 0.26
    rows = int(height / row_h)
    for row in range(rows):
        x = x0 + (row % 2) * 0.15
        while x < x1:
            w = r.uniform(0.28, 0.48)
            el.append(dict(t="ELLIPSOID", co=(x + w / 2, r.uniform(-0.04, 0.04), row_h * (row + 0.5)),
                           r=0.15, s=(w / 0.3 * 0.15 * 1.1, 0.17, row_h / 0.3 * 0.15 * 1.05),
                           rot=(0, r.uniform(-0.1, 0.1), 0), k=1.6))
            x += w
    ob = C.blobs(name, el, res=0.04)
    C.displace(ob, 0.02, 3.0, seed)
    C.gouache(ob, "#8d7476", "#e6c4a0", noise=0.18, ao=0.75, ao_rays=8, ao_dist=0.25, dirt=0.4, dirt_h=0.2,
              seed=seed, top_light=0.3)
    # moss on top
    n = C.get_normals(ob)
    C.tint_where(ob, np.clip(n[:, 2] - 0.55, 0, 1) * 2.0, "#8a9a52", 0.7)
    C.finish(ob)
    return C.place(ob, loc)


def cat_sleeping(name="cat", loc=(0, 0, 0), rot=0.0, seed=17):
    """A curled sleeping cat loaf, ginger with cream belly, tail wrapped round."""
    el = [dict(t="ELLIPSOID", co=(0, 0, 0.1), r=0.1, s=(0.2, 0.13, 0.1)),      # body loaf
          dict(co=(0.17, -0.04, 0.12), r=0.085),                                # head
          dict(co=(0.21, -0.1, 0.1), r=0.035),                                  # muzzle
          ]
    body = C.blobs(name + "_b", el, res=0.012)
    ears = []
    for dy in (-0.05, 0.04):
        e = C.blobs("ear", [dict(t="ELLIPSOID", co=(0.17, -0.02 + dy, 0.205), r=0.03, s=(0.03, 0.018, 0.045),
                                 rot=(0.3 if dy > 0 else -0.3, 0, 0))], res=0.006)
        ears.append(e)
    tail_pts = [(-0.18, 0.0, 0.05), (-0.17, -0.1, 0.04), (-0.05, -0.15, 0.03), (0.08, -0.14, 0.035), (0.14, -0.1, 0.05)]
    tail = C.tube("tail", tail_pts, [0.03, 0.032, 0.03, 0.027, 0.02], verts=8)
    C.subsurf(tail, 1)
    ob = C.join([body] + ears + [tail], name)
    co = C.get_co(ob)
    C.gouache(ob, "#a8582c", "#f0a560", noise=0.08, ao=0.5, ao_rays=8, ao_dist=0.08, seed=seed, top_light=0.25,
              ao_tint="#6a4a70")
    # tabby stripes on the back
    stripes = (np.sin(co[:, 0] * 70 + np.sin(co[:, 1] * 30) * 1.5) > 0.55) & (co[:, 2] > 0.12)
    C.tint_where(ob, stripes, "#7a3a20", 0.55)
    # cream belly/muzzle/tail tip
    C.tint_where(ob, np.clip((0.08 - co[:, 2]) / 0.04, 0, 1) * (co[:, 1] < 0), "#f4dcb8", 0.8)
    muzzle = np.linalg.norm(co - np.array([0.225, -0.115, 0.1]), axis=1) < 0.04
    C.tint_where(ob, muzzle, "#f6e2c4", 0.9)
    # closed eyes: two little dark crescents, nose pink
    for dy in (-0.06, 0.0):
        eye = np.exp(-(((co[:, 1] - (dy - 0.02)) / 0.016) ** 2 + ((co[:, 2] - 0.14) / 0.006) ** 2)) * (co[:, 0] > 0.2)
        C.tint_where(ob, eye > 0.4, "#3a2420", 0.95)
    nose = np.linalg.norm(co - np.array([0.245, -0.13, 0.11]), axis=1) < 0.012
    C.tint_where(ob, nose, "#d87a7a", 0.9)
    C.tint_where(ob, [False] * 0 or (np.linalg.norm(co - np.array(tail_pts[-1]), axis=1) < 0.04), "#f4dcb8", 0.8)
    C.finish(ob)
    return C.place(ob, loc, (0, 0, rot))
