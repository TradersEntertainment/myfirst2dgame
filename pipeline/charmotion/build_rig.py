"""Build Lale's draft skeleton with our bones, our meshes and the re-weighted coat skirt.

    cd pipeline && /opt/sunturn/venv/bin/python -m charmotion.build_rig [--spec lale_draft]

Reads the generated rigged figure (meshopt GLB, decoded first), brings it to metres with the feet at
the origin and the core's facing (-Z in scene space S = -Y in Blender), keeps the generator's 80 joint
names and adds ours (spec + LALE.md section 5 as amended by the director). Writes:
  scratch/lale_build.blend            the working scene (renderer input)
  <out_dir>/lale_draft_rigged.glb/.fbx the skinned figure (all joints) for the previz and the engine
  rigs/lale_draft.json                the core's rig (rest pose = bind pose, identity rest rotations)
  scratch/build_report.json           numbers found on the mesh (hem height, leg radii, ...)
Weights by code: see coat_weights(). Every number found on the mesh is printed and kept in the report.
"""
import argparse
import json
import math
import os
import subprocess
import sys

import bpy  # noqa: F401  (bpy must be imported before bmesh)
import bmesh
import bpy
import numpy as np
from mathutils import Matrix, Vector

from . import common, qmath

REPORT = {}
HAIR_MASK = None  # vertices whose texture is hair (dark, not red), set in main


def log(*a):
    print("[build_rig]", *a, flush=True)


# ------------------------------------------------------------------------------------- import
def decode(src):
    dst = common.scratch("rigged_plain.glb")
    if os.path.exists(dst) and os.path.getmtime(dst) >= os.path.getmtime(src):
        return dst
    tool = os.path.join(common.PIPELINE, "cozykit", "tools", "gltf_decode.mjs")
    subprocess.run(["node", tool, src, dst], check=True)
    return dst


def import_figure(path):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.gltf(filepath=path)
    for o in list(bpy.data.objects):
        if o.type == "MESH" and not o.data.vertex_groups if hasattr(o.data, "vertex_groups") else False:
            pass
    arm = [o for o in bpy.data.objects if o.type == "ARMATURE"][0]
    meshes = [o for o in bpy.data.objects if o.type == "MESH"]
    body = max(meshes, key=lambda o: len(o.data.vertices))
    for o in meshes:
        if o is not body:
            bpy.data.objects.remove(o, do_unlink=True)  # the importer's bone-shape icosphere
    arm.name = "lale_rig"
    arm.data.name = "lale_rig"
    body.name = "lale_body"
    for o in (arm, body):
        o.rotation_mode = "XYZ"
    return arm, body


def normalise(arm, body, height):
    """Generator file: 1-unit box, facing +X (Blender). Result: metres, facing -Y (Blender) = -Z (S)."""
    assert arm.matrix_world == Matrix.Identity(4) and body.matrix_world == Matrix.Identity(4)
    co = np.array([v.co[:] for v in body.data.vertices])
    h = co[:, 2].max() - co[:, 2].min()
    s = height / h
    M = Matrix.Translation((0, 0, -co[:, 2].min() * s)) @ Matrix.Rotation(-math.pi / 2, 4, "Z") @ Matrix.Scale(s, 4)
    body.data.transform(M)
    bpy.context.view_layer.objects.active = arm
    bpy.ops.object.mode_set(mode="EDIT")
    for eb in arm.data.edit_bones:
        eb.transform(M)
    bpy.ops.object.mode_set(mode="OBJECT")
    REPORT["scale_from_generator"] = s
    log("scale", s)


# ------------------------------------------------------------------------------------- helpers
def S(p):
    """Blender -> scene S."""
    return np.array([p[0], p[2], p[1]])


def B(p):
    return Vector((p[0], p[2], p[1]))


def bone_heads(arm):
    return {b.name: S(b.head_local) for b in arm.data.bones}


def bone_tails(arm):
    return {b.name: S(b.tail_local) for b in arm.data.bones}


def mesh_arrays(body):
    me = body.data
    n = len(me.vertices)
    co = np.empty(n * 3)
    me.vertices.foreach_get("co", co)
    V = co.reshape(-1, 3)[:, [0, 2, 1]].copy()  # S
    names = [g.name for g in body.vertex_groups]
    W = np.zeros((n, len(names)))
    for v in me.vertices:
        for g in v.groups:
            W[v.index, g.group] = g.weight
    return V, W, names


def vertex_uv(body):
    me = body.data
    uv = me.uv_layers.active.data
    n = len(me.vertices)
    acc = np.zeros((n, 2))
    cnt = np.zeros(n)
    li = np.empty(len(me.loops), dtype=np.int64)
    me.loops.foreach_get("vertex_index", li)
    luv = np.empty(len(me.loops) * 2)
    uv.foreach_get("uv", luv)
    luv = luv.reshape(-1, 2)
    np.add.at(acc, li, luv)
    np.add.at(cnt, li, 1)
    return acc / np.maximum(cnt, 1)[:, None]


def base_image(body):
    mat = body.data.materials[0]
    for n in mat.node_tree.nodes:
        if n.type == "TEX_IMAGE" and n.image and "Color" in n.image.name:
            return n.image
    for n in mat.node_tree.nodes:
        if n.type == "TEX_IMAGE" and n.image:
            return n.image
    return None


def sample_texture(img, uv):
    w, h = img.size
    px = np.empty(w * h * 4, dtype=np.float32)
    img.pixels.foreach_get(px)
    px = px.reshape(h, w, 4)
    x = np.clip((uv[:, 0] % 1.0) * (w - 1), 0, w - 1).astype(int)
    y = np.clip((uv[:, 1] % 1.0) * (h - 1), 0, h - 1).astype(int)
    return px[y, x, :3]


def neighbours(body):
    me = body.data
    n = len(me.vertices)
    e = np.empty(len(me.edges) * 2, dtype=np.int64)
    me.edges.foreach_get("vertices", e)
    e = e.reshape(-1, 2)
    return e


def seg_dist(P, a, b):
    ab = b - a
    t = np.clip(((P - a) @ ab) / max(ab @ ab, 1e-12), 0.0, 1.0)
    return np.linalg.norm(P - (a + t[:, None] * ab), axis=1), t


# ------------------------------------------------------------------------------------- rig additions
class NewBones:
    def __init__(self):
        self.items = []  # (name, parent, head_S, tail_S)

    def add(self, name, parent, head, tail):
        self.items.append((name, parent, np.asarray(head, float), np.asarray(tail, float)))

    def chain(self, names, parent, pts, end_name):
        prev = parent
        for i, nm in enumerate(names):
            self.add(nm, prev, pts[i], pts[i + 1] if i + 1 < len(pts) else pts[i] + np.array([0, -0.1, 0]))
            prev = nm
        if end_name:
            d = pts[-1] - pts[-2]
            self.add(end_name, prev, pts[-1], pts[-1] + d * 0.3)

    def create(self, arm):
        bpy.context.view_layer.objects.active = arm
        bpy.ops.object.mode_set(mode="EDIT")
        eb = arm.data.edit_bones
        for name, parent, h, t in self.items:
            b = eb.new(name)
            b.head = B(h)
            b.tail = B(t) if np.linalg.norm(t - h) > 1e-4 else B(h + np.array([0, 0.02, 0]))
            b.parent = eb[parent]
            b.use_connect = False
            b.roll = 0.0
        bpy.ops.object.mode_set(mode="OBJECT")


def surface_back_z(V, y, x0=0.0, half=0.025, band=0.012):
    m = (np.abs(V[:, 1] - y) < band) & (np.abs(V[:, 0] - x0) < half)
    return V[m, 2].max() if m.any() else None


def surface_radius(V, centre, y, phi_deg, band=0.015, dphi=9.0):
    d = V[:, [0, 2]] - centre[None, :]
    ang = np.degrees(np.arctan2(d[:, 0], -d[:, 1]))
    m = (np.abs(V[:, 1] - y) < band) & (np.abs(((ang - phi_deg + 180) % 360) - 180) < dphi)
    if not m.any():
        return None
    return float(np.percentile(np.linalg.norm(d[m], axis=1), 85))


def polar(centre, phi_deg, r, y):
    a = math.radians(phi_deg)
    return np.array([centre[0] + r * math.sin(a), y, centre[1] - r * math.cos(a)])


# ------------------------------------------------------------------------------------- coat
def coat_weights(body, V, W, names, heads, spec, col):
    """Strip the generator's leg influence from the skirt; weight it to pelvis + six panel chains.

    1. skirt region = below the hip line (blend band spec.coat.hip_line), above the hem;
    2. leg vertices = below leg_cut_height AND inside a capsule of leg_radius around the thigh /
       calf axes (the separate legs modelled under the coat): they keep the generator's leg weights;
    3. everything else in the region is coat: pelvis above the first panel joint, then the panel
       bones (tent functions along each chain), blended across panels by the angle around the
       pelvis axis; hard split at the back vent (the mesh is ripped there), soft at the front;
    4. Laplacian smoothing of the new weights over the mesh edges (coat vertices only), max 4
       influences, renormalised.
    """
    c = spec["coat"]
    n = len(V)
    idx = {nm: i for i, nm in enumerate(names)}
    pel = heads["pelvis"]
    centre = np.array([pel[0], pel[2]])
    hem = REPORT["hem_y"]
    legs = []
    for side in ("l", "r"):
        legs.append((heads["thigh_" + side], heads["calf_" + side]))
        legs.append((heads["calf_" + side], heads["foot_" + side]))
    dleg = np.full(n, 9.0)
    for a, b in legs:
        d, _ = seg_dist(V, a, b)
        dleg = np.minimum(dleg, d)
    y = V[:, 1]
    rad = np.linalg.norm(V[:, [0, 2]] - centre[None, :], axis=1)
    region = (y < c["hip_line"][1]) & (y > hem - 0.03) & (rad < 0.34)
    is_leg = region & (y < c["leg_cut_height"]) & (dleg < c["leg_radius"])
    coat = region & ~is_leg
    REPORT["skirt_vertices"] = int(coat.sum())
    REPORT["leg_vertices_under_coat"] = int(is_leg.sum())
    # angle around the pelvis axis: 0 = front (-Z), +90 = her left (+X)
    d = V[:, [0, 2]] - centre[None, :]
    phi = np.degrees(np.arctan2(d[:, 0], -d[:, 1]))
    panels = c["panels"]
    left = sorted([(a, k) for k, a in panels.items() if a > 0])
    right = sorted([(-a, k) for k, a in panels.items() if a < 0])
    hs = c["joint_heights"]
    seg = [hs[i] - hs[i + 1] for i in range(len(hs) - 1)]
    seg.append(hs[-1] - hem)

    def chain_param(yy):
        # s = 0 at joint 1, k at joint k+1 (fractional along bones)
        s = np.zeros_like(yy)
        s = np.where(yy >= hs[0], -(yy - hs[0]) / seg[0], s)
        for i in range(len(hs)):
            top = hs[i]
            bot = hs[i + 1] if i + 1 < len(hs) else hem
            m = (yy < top) & (yy >= bot - (0.2 if i == len(hs) - 1 else 0.0))
            s = np.where(m, i + (top - yy) / seg[i], s)
        return s

    def tent(s, centre_):
        return np.clip(1.0 - np.abs(s - centre_), 0.0, 1.0)

    newW = np.zeros((n, len(names) + 0))
    panel_bones = {}
    ci = np.where(coat)[0]
    s = chain_param(y[ci])
    # bone weights along the chain: pelvis centred at -0.5, bone k at k + 0.5
    nb = len(hs)
    along = [tent(np.clip(s, -0.5, nb - 0.5), -0.5)] + [tent(np.clip(s, -0.5, nb - 0.5), k + 0.5) for k in range(nb)]
    along = np.stack(along, 1)
    along /= along.sum(1, keepdims=True)
    # across panels
    soft = c["front_soft_deg"]
    pw = {}
    ph = phi[ci]
    for side, lst, sign in (("l", left, 1.0), ("r", right, -1.0)):
        angs = [a for a, _ in lst]
        keys = [k for _, k in lst]
        a = ph * sign  # 0..180 on this side
        for k in keys:
            pw.setdefault(k, np.zeros(len(ci)))
        on = a >= 0
        for j, k in enumerate(keys):
            lo = angs[j - 1] if j > 0 else None
            hi = angs[j + 1] if j + 1 < len(angs) else None
            w = np.zeros(len(ci))
            aj = angs[j]
            if lo is None:
                w = np.where(a <= aj, 1.0, w)
            else:
                w = np.where((a <= aj) & (a > lo), (a - lo) / (aj - lo), w)
            if hi is None:
                w = np.where(a >= aj, 1.0, w)
            else:
                w = np.where((a >= aj) & (a < hi), (hi - a) / (hi - aj), w)
            pw[k] += np.where(on, w, 0.0)
    # soft front: within +-soft of the front centre, share front panels across the opening
    fr = np.abs(ph) < soft
    share = np.clip(0.5 - ph / (2 * soft), 0, 1)  # 1 at -soft (right side) ... 0 at +soft
    tot = pw["fl"] + pw["fr"]
    pw["fr"] = np.where(fr, tot * share, pw["fr"])
    pw["fl"] = np.where(fr, tot * (1 - share), pw["fl"])
    for k in panels:
        names_k = ["coat_%s_%02d" % (k, i + 1) for i in range(nb)]
        panel_bones[k] = names_k
    # assemble into a dict of columns
    cols = {}
    def addw(bone, arr):
        cols.setdefault(bone, np.zeros(len(ci)))
        cols[bone] += arr
    addw("pelvis", along[:, 0])
    for k in panels:
        for b in range(nb):
            addw(panel_bones[k][b], along[:, b + 1] * pw[k])
    # hip-line blend from the generator's own weights (above) to ours (below)
    h0, h1 = c["hip_line"]
    t = np.clip((y[ci] - h0) / (h1 - h0), 0.0, 1.0)
    t = t * t * (3 - 2 * t)  # 1 = keep generator weights
    return ci, cols, t, is_leg, dleg, phi


def apply_weights(body, ci, cols, keep, W, names, smooth_iter, edges):
    """Write the new weights for vertices ci: (1-keep)*ours + keep*generator's; smooth; limit 4."""
    me = body.data
    allnames = list(names) + [k for k in cols if k not in names]
    idx = {nm: i for i, nm in enumerate(allnames)}
    n = len(me.vertices)
    Wn = np.zeros((n, len(allnames)))
    Wn[:, :len(names)] = W
    ours = np.zeros((len(ci), len(allnames)))
    for k, arr in cols.items():
        ours[:, idx[k]] = arr
    gen = W[ci]
    gen_full = np.zeros_like(ours)
    gen_full[:, :len(names)] = gen
    Wn[ci] = (1 - keep)[:, None] * ours + keep[:, None] * gen_full
    # Laplacian smoothing restricted to the coat set (neighbours outside count as fixed)
    mask = np.zeros(n, bool)
    mask[ci] = True
    a, b = edges[:, 0], edges[:, 1]
    deg = np.zeros(n)
    np.add.at(deg, a, 1)
    np.add.at(deg, b, 1)
    for _ in range(smooth_iter):
        acc = np.zeros_like(Wn)
        np.add.at(acc, a, Wn[b])
        np.add.at(acc, b, Wn[a])
        avg = acc / np.maximum(deg, 1)[:, None]
        Wn[mask] = 0.5 * Wn[mask] + 0.5 * avg[mask]
    # the importer splits vertices along UV seams: co-located copies must carry identical weights,
    # or the skin opens along every seam ("cracks")
    co = np.empty(n * 3)
    me.vertices.foreach_get("co", co)
    key = np.round(co.reshape(-1, 3) / 2e-5).astype(np.int64)
    _, inv = np.unique(key, axis=0, return_inverse=True)
    inv = inv.ravel()
    sums = np.zeros((inv.max() + 1, Wn.shape[1]))
    np.add.at(sums, inv, Wn)
    cnt = np.bincount(inv)
    shared = cnt[inv] > 1
    Wn[shared] = (sums[inv] / cnt[inv][:, None])[shared]
    mask |= shared & (co.reshape(-1, 3)[:, 2] < 1.0)
    REPORT["seam_vertices_unified"] = int(shared.sum())
    # four influences
    order = np.argsort(-Wn, axis=1)
    keep4 = np.zeros_like(Wn, dtype=bool)
    rows = np.arange(n)[:, None]
    keep4[rows, order[:, :4]] = True
    Wn = np.where(keep4, Wn, 0.0)
    Wn /= np.maximum(Wn.sum(1, keepdims=True), 1e-9)
    # write vertex groups
    for nm in allnames:
        if nm not in body.vertex_groups:
            body.vertex_groups.new(name=nm)
    vgs = {g.name: g for g in body.vertex_groups}
    changed = np.where(mask)[0]
    for vi in changed:
        for nm in allnames:
            g = vgs[nm]
            w = Wn[vi, idx[nm]]
            if w > 1e-4:
                g.add([int(vi)], float(w), "REPLACE")
            else:
                g.remove([int(vi)])
    return Wn, allnames


def rip_vent(body, V, heads, spec):
    """Split the skirt along the back centre line from the hem up to vent_top: a real vent."""
    c = spec["coat"]
    pel = heads["pelvis"]
    bm = bmesh.new()
    bm.from_mesh(body.data)
    bm.edges.ensure_lookup_table()
    hem = REPORT["hem_y"]
    seam = []
    for e in bm.edges:
        if len(e.link_faces) != 2:
            continue
        cs = []
        for f in e.link_faces:
            cc = f.calc_center_median()
            cs.append(S(cc))
        y = 0.5 * (cs[0][1] + cs[1][1])
        if not (hem - 0.02 < y < c["vent_top"]):
            continue
        if cs[0][2] < pel[2] + 0.04 or cs[1][2] < pel[2] + 0.04:
            continue  # only the back
        sides = [np.sign(cc[0] - pel[0]) for cc in cs]
        if sides[0] != sides[1]:
            ev = [S(v.co) for v in e.verts]
            if all(abs(p[0] - pel[0]) < 0.03 for p in ev):
                seam.append(e)
    bmesh.ops.split_edges(bm, edges=seam)
    bm.to_mesh(body.data)
    bm.free()
    REPORT["vent_edges_split"] = len(seam)
    log("vent edges split", len(seam))


# ------------------------------------------------------------------------------------- meshes
def make_object(name, verts_S, faces, arm, groups, material):
    me = bpy.data.meshes.new(name)
    me.from_pydata([tuple(B(v)) for v in verts_S], [], faces)
    me.update()
    ob = bpy.data.objects.new(name, me)
    bpy.context.scene.collection.objects.link(ob)
    bm = bmesh.new()
    bm.from_mesh(me)
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    bm.to_mesh(me)
    bm.free()
    for poly in me.polygons:
        poly.use_smooth = True
    me.materials.append(material)
    ob.parent = arm
    mod = ob.modifiers.new("Armature", "ARMATURE")
    mod.object = arm
    for bone, (vids, ws) in groups.items():
        g = ob.vertex_groups.get(bone) or ob.vertex_groups.new(name=bone)
        for v, w in zip(vids, ws):
            if w > 1e-4:
                g.add([int(v)], float(w), "ADD")
    return ob


def material(name, rgb, rough=0.7, metal=0.0, sheen=0.0):
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    p = m.node_tree.nodes.get("Principled BSDF")
    p.inputs["Base Color"].default_value = (rgb[0], rgb[1], rgb[2], 1)
    p.inputs["Roughness"].default_value = rough
    p.inputs["Metallic"].default_value = metal
    if sheen > 0 and "Sheen Weight" in p.inputs:
        p.inputs["Sheen Weight"].default_value = sheen
    m.diffuse_color = (rgb[0], rgb[1], rgb[2], 1)
    return m


def srgb(hexs):
    h = hexs.lstrip("#")
    c = [int(h[i:i + 2], 16) / 255.0 for i in (0, 2, 4)]
    return [x / 12.92 if x <= 0.04045 else ((x + 0.055) / 1.055) ** 2.4 for x in c]


def tube(path, radii, sides, frames=None, cap=True, ellipse=(1.0, 1.0)):
    """Tube along path (k x 3) with radius per point. frames: optional (k x 2 x 3) side/normal axes."""
    k = len(path)
    verts, faces = [], []
    T = np.gradient(path, axis=0)
    T /= np.maximum(np.linalg.norm(T, axis=1, keepdims=True), 1e-9)
    ref = np.array([1.0, 0.0, 0.0])
    for i in range(k):
        if frames is not None:
            a, b = frames[i]
        else:
            a = ref - T[i] * np.dot(ref, T[i])
            if np.linalg.norm(a) < 1e-3:
                a = np.array([0.0, 0.0, 1.0]) - T[i] * T[i][2]
            a /= np.linalg.norm(a)
            b = np.cross(T[i], a)
        for j in range(sides):
            th = 2 * math.pi * j / sides
            verts.append(path[i] + radii[i] * (ellipse[0] * math.cos(th) * a + ellipse[1] * math.sin(th) * b))
    for i in range(k - 1):
        for j in range(sides):
            a0 = i * sides + j
            a1 = i * sides + (j + 1) % sides
            faces.append((a0, a1, a1 + sides, a0 + sides))
    if cap:
        c0 = len(verts)
        verts.append(path[0])
        c1 = len(verts)
        verts.append(path[-1])
        for j in range(sides):
            faces.append((c0, (j + 1) % sides, j))
            faces.append((c1, (k - 1) * sides + j, (k - 1) * sides + (j + 1) % sides))
    return np.array(verts), faces


def catmull(points, n_per):
    P = np.asarray(points, float)
    P = np.vstack([2 * P[0] - P[1], P, 2 * P[-1] - P[-2]])
    out = []
    for i in range(1, len(P) - 2):
        p0, p1, p2, p3 = P[i - 1], P[i], P[i + 1], P[i + 2]
        for t in np.linspace(0, 1, n_per, endpoint=False):
            out.append(0.5 * ((2 * p1) + (-p0 + p2) * t + (2 * p0 - 5 * p1 + 4 * p2 - p3) * t * t + (-p0 + 3 * p1 - 3 * p2 + p3) * t ** 3))
    out.append(P[-2])
    return np.array(out)


def resample(path, step):
    seg = np.linalg.norm(np.diff(path, axis=0), axis=1)
    s = np.concatenate([[0], np.cumsum(seg)])
    L = s[-1]
    ss = np.arange(0, L + 1e-9, step)
    return np.stack([np.interp(ss, s, path[:, i]) for i in range(3)], 1), ss, L


def chain_weights(s_vals, joint_s, names, parent, root_blend=0.015):
    """Tent weights along a chain: vertex at arc length s -> the bone it lies on, blended at joints."""
    groups = {nm: ([], []) for nm in names + [parent]}
    for vi, s in enumerate(s_vals):
        if s <= joint_s[0] + root_blend:
            t = np.clip((s - (joint_s[0] - root_blend)) / (2 * root_blend), 0, 1)
            groups[parent][0].append(vi)
            groups[parent][1].append(1 - t)
            groups[names[0]][0].append(vi)
            groups[names[0]][1].append(t)
            continue
        k = int(np.searchsorted(joint_s, s) - 1)
        k = max(0, min(k, len(names) - 1))
        L = joint_s[min(k + 1, len(joint_s) - 1)] - joint_s[k] if k + 1 < len(joint_s) else 0.07
        f = (s - joint_s[k]) / max(L, 1e-6)
        # blend with the previous bone in the first 30 % of each bone
        if k > 0 and f < 0.3:
            t = 0.5 + f / 0.6
            groups[names[k]][0].append(vi)
            groups[names[k]][1].append(t)
            groups[names[k - 1]][0].append(vi)
            groups[names[k - 1]][1].append(1 - t)
        else:
            groups[names[k]][0].append(vi)
            groups[names[k]][1].append(1.0)
    return groups


def build_braid(V, heads, spec, hair_rgb, arm, nb):
    """LALE v2 5.1: a DOUBLED three-strand braid: tied at the nape (under the generator's knot), hanging
    as a heavy loop of about 0.25 m, folded at the bottom. Four bones down the loop."""
    hs = spec["hair"]["braid"]
    head = heads["head"]
    # the generator's knot: the back-most HAIR-coloured vertices at the nape (the red scarf bulges
    # further back below it; the loop is tied under the knot and hangs over the scarf)
    hair = HAIR_MASK if HAIR_MASK is not None else np.ones(len(V), bool)
    Vh = V[hair]
    best = None
    for y in np.arange(1.50, 1.535, 0.005):
        z = surface_back_z(Vh, y, head[0], 0.03, 0.006)
        if z is not None and (best is None or z > best[1]):
            best = (y, z)
    REPORT["bun_peak"] = [float(best[0]), float(best[1])]
    root = np.array([head[0], best[0] - 0.008, best[1] + 0.006])
    pts = [root]
    clear = hs["width"] * 0.5 + hs["clearance"]
    L = hs["bone_length"]
    for i in range(hs["bones"]):
        cur = pts[-1]
        cand = None
        for dy in np.arange(0.02, L + 1e-4, 0.002):
            yy = cur[1] - dy
            z = surface_back_z(V, yy, head[0], 0.03, 0.01)
            z = (z + clear) if z is not None else cur[2]
            z = max(z, cur[2] - 0.03)
            p = np.array([head[0], yy, z])
            if np.linalg.norm(p - cur) >= L:
                cand = cur + (p - cur) / np.linalg.norm(p - cur) * L
                break
        if cand is None:
            cand = cur + np.array([0, -L, 0])
        pts.append(cand)
    pts = np.array(pts)
    names = ["braid_%02d" % (i + 1) for i in range(hs["bones"])]
    nb.chain(names, "head", pts, None)
    REPORT["braid_joints"] = pts.tolist()
    joint_s = [0.0]
    for i in range(1, len(pts)):
        joint_s.append(joint_s[-1] + np.linalg.norm(pts[i] - pts[i - 1]))
    joint_s = np.array(joint_s)
    # centre line of the doubled braid: down on one side, a U-turn at the fold, back up on the other
    spine = catmull(pts, 10)
    spine, sv, Lsp = resample(spine, 0.004)
    g = hs["loop_gap"]
    side = np.array([1.0, 0, 0])
    down_leg = spine + side * (g / 2)
    up_leg = (spine - side * (g / 2) + np.array([0, 0, 0.006]))[::-1]
    fold = spine[-1]
    Tf = spine[-1] - spine[-2]
    Tf /= np.linalg.norm(Tf)
    turn = []
    for th in np.linspace(0, math.pi, 12)[1:-1]:
        turn.append(fold + side * (g / 2) * math.cos(th) + Tf * (g / 2) * math.sin(th) + np.array([0, 0, 0.003 * math.sin(th)]))
    centre = np.vstack([down_leg, np.array(turn), up_leg])
    centre, svals, Ltot = resample(centre, 0.0055)
    T = np.gradient(centre, axis=0)
    T /= np.linalg.norm(T, axis=1, keepdims=True)
    depth = np.array([0, 0, 1.0])
    verts_all, faces_all = [], []
    pitch = 0.05
    w = hs["width"]
    for k in range(3):
        ph = 2 * math.pi * k / 3
        path, rad = [], []
        for i in range(len(centre)):
            s = svals[i]
            a = np.cross(T[i], depth)
            a /= max(np.linalg.norm(a), 1e-6)
            bvec = np.cross(T[i], a)
            th = 2 * math.pi * s / pitch + ph
            r = w * 0.26
            off = a * (w * 0.5 - r * 0.85) * math.sin(th) + bvec * r * 0.75 * math.sin(2 * th)
            path.append(centre[i] + off)
            rad.append(r)
        vv, ff = tube(np.array(path), np.array(rad), 5, cap=True, ellipse=(1.25, 0.85))
        base = sum(len(x) for x in verts_all)
        verts_all.append(vv)
        faces_all += [tuple(i + base for i in f) for f in ff]
    hair_v = np.vstack(verts_all)
    # weights: arc length along the chain of the nearest point on the bone polyline
    def chain_s(P):
        best_s = np.zeros(len(P))
        best_d = np.full(len(P), 9.0)
        for i in range(len(pts) - 1):
            d, t = seg_dist(P, pts[i], pts[i + 1])
            m = d < best_d
            best_d = np.where(m, d, best_d)
            best_s = np.where(m, joint_s[i] + t * (joint_s[i + 1] - joint_s[i]), best_s)
        return best_s
    groups = chain_weights(chain_s(hair_v), joint_s, names, "head")
    mat = material("lale_hair", hair_rgb * 0.8, rough=0.55)
    ob = make_object("lale_braid", hair_v, faces_all, arm, groups, mat)
    # the tie: a flat band of lamp wick round both layers at the nape
    cen = root + np.array([0, -0.012, 0.002])
    path = np.array([cen + np.array([0, 0.009, 0]), cen - np.array([0, 0.009, 0])])
    vv, ff = tube(path, np.array([1.0, 1.0]), 14, cap=True)
    vv = cen + (vv - cen) * np.array([g / 2 + w * 0.62, 1.0, w * 0.6])
    vv[:, 1] = np.clip(vv[:, 1], cen[1] - 0.009, cen[1] + 0.009)
    g2 = chain_weights(np.zeros(len(vv)), joint_s, names, "head")
    ob2 = make_object("lale_braid_tie", vv, ff, arm, g2, material("lale_wick", srgb("#CFC4A8"), rough=0.9))
    ob.data.calc_loop_triangles()
    REPORT["braid_triangles"] = len(ob.data.loop_triangles)
    return [ob, ob2]


def strands(V, cols_rgb, heads, body, nb, spec):
    """The generator modelled two thin locks at the temples: bones for them, and their vertices."""
    head = heads["head"]
    lum = cols_rgb @ np.array([0.2126, 0.7152, 0.0722])
    out = {}
    for side, sx in (("l", 1.0), ("r", -1.0)):
        dx = (V[:, 0] - head[0]) * sx
        m = (dx > 0.035) & (dx < 0.11) & (V[:, 1] > 1.37) & (V[:, 1] < 1.49) & (V[:, 2] < head[2] - 0.02) & (lum < 0.16)
        idx = np.where(m)[0]
        # keep only the hanging lock: below the temple, outside the cheek
        if len(idx) < 10:
            log("no strand vertices on", side)
            continue
        top = V[idx, 1].max()
        bot = V[idx, 1].min()
        xs = V[idx]
        a = xs[xs[:, 1] > top - 0.02].mean(0)
        b = xs[xs[:, 1] < bot + 0.02].mean(0)
        mid = 0.5 * (a + b)
        names = ["strand_%s_01" % side, "strand_%s_02" % side]
        nb.chain(names, "head", np.array([a, mid, b]), None)
        L = top - bot
        t = (top - V[idx, 1]) / max(L, 1e-6)
        out[side] = (idx, t, names)
        REPORT["strand_" + side] = {"vertices": int(len(idx)), "top": float(top), "bottom": float(bot)}
    return out


def build_pole(heads, spec, arm, nb, rgb):
    p = spec["pole"]
    L = p["length"]
    grip = 0.5 * (heads["hand_r"] + heads["middle_01_r"])
    REPORT["grip_r"] = grip.tolist()
    butt = grip - np.array([0, p["rest_grip_from_butt"], 0])
    head_start = L - p["head_len"]
    nb.add("pole", "hand_r", butt, butt + np.array([0, head_start, 0]))
    nb.add("hood", "pole", butt + np.array([0, L - 0.05, 0]), butt + np.array([0, L, 0]))
    up = np.array([0, 1.0, 0])
    parts = []
    # ferrule (iron), shaft (ash), collar + tube (brass), hood (brass), hook (iron)
    def cyl(y0, y1, r0, r1, sides=12):
        path = np.array([butt + up * y0, butt + up * y1])
        return tube(path, np.array([r0, r1]), sides, cap=True)
    pieces = [
        ("iron", cyl(0.0, 0.07, 0.012, 0.0165), "pole"),
        ("wood", cyl(0.06, head_start + 0.01, p["butt_d"] / 2, p["head_d"] / 2), "pole"),
        ("brass", cyl(head_start, head_start + 0.035, 0.0165, 0.0165), "pole"),
        ("brass", cyl(head_start + 0.03, L - 0.04, 0.011, 0.010), "pole"),
        ("brass", cyl(L - 0.05, L, 0.016, 0.012, 10), "hood"),
    ]
    # hook: a bent rod on the side
    hk = []
    for t in np.linspace(0, math.pi * 1.2, 9):
        hk.append(butt + up * (head_start + 0.06 + 0.03 * math.sin(t)) + np.array([0.012 + 0.03 * (1 - math.cos(t)), 0, 0]))
    pieces.append(("iron", tube(np.array(hk), np.full(9, 0.004), 6, cap=True), "pole"))
    mats = {"iron": material("pole_iron", srgb("#3A3835"), 0.5, 0.7), "wood": material("pole_ash", srgb("#6B5646"), 0.55),
            "brass": material("pole_brass", srgb("#B39858"), 0.35, 0.9)}
    obs = []
    for i, (mk, (vv, ff), bone) in enumerate(pieces):
        ob = make_object("lale_pole_%d" % i, vv, ff, arm, {bone: (list(range(len(vv))), [1.0] * len(vv))}, mats[mk])
        obs.append(ob)
    return obs


def build_bag(V, heads, spec, arm, nb):
    b = spec["bag"]
    pel = heads["pelvis"]
    w, h, d = b["size"]
    y = b["centre_y"]
    zc = pel[2] + b["back_offset"]
    # coat surface on the left side at that height
    m = (np.abs(V[:, 1] - y) < 0.03) & (np.abs(V[:, 2] - zc) < 0.06) & (V[:, 0] > pel[0])
    xs = V[m, 0].max()
    REPORT["coat_left_surface_x_at_bag"] = float(xs)
    cx = xs + d / 2 + 0.006
    top = np.array([cx, y + h / 2, zc])
    centre = np.array([cx, y, zc])
    bottom = np.array([cx, y - h / 2, zc])
    strap_tab = top + np.array([0, 0.05, 0])
    nb.add("bag_01", "spine_02", strap_tab, top)
    nb.add("bag_02", "bag_01", top, bottom)
    flap_hinge = top + np.array([d / 2, 0, 0])
    canvas = material("bag_canvas", srgb("#8C8371"), 0.85)
    leather = material("bag_leather", srgb("#5A4434"), 0.6)
    # body: a rounded box (bevelled cube via bmesh)
    def box(cen, size):
        bm = bmesh.new()
        bmesh.ops.create_cube(bm, size=1.0)
        for v in bm.verts:
            v.co = Vector((v.co.x * size[0], v.co.y * size[1], v.co.z * size[2]))
        bmesh.ops.bevel(bm, geom=list(bm.edges), offset=min(size) * 0.25, segments=2, affect="EDGES")
        vv = np.array([[v.co.x, v.co.y, v.co.z] for v in bm.verts]) + cen
        ff = [tuple(v.index for v in f.verts) for f in bm.faces]
        bm.free()
        return vv, ff
    vv, ff = box(centre, (d, h, w))
    obs = [make_object("lale_bag", vv, ff, arm, {"bag_02": (list(range(len(vv))), [1.0] * len(vv))}, canvas)]
    vv, ff = box(flap_hinge + np.array([0.004, -0.06, 0]), (0.008, 0.12, w * 1.02))
    obs.append(make_object("lale_bag_flap", vv, ff, arm, {"bag_02": (list(range(len(vv))), [1.0] * len(vv))}, leather))
    # strap: from the bag's two upper corners, over the body to the right shoulder (front and back runs)
    sh = heads["clavicle_r"] + np.array([-0.02, 0.07, 0.0])
    strap_obs = []
    for zsign in (-1, 1):
        start = top + np.array([0, 0, zsign * w * 0.42])
        pts = []
        for t in np.linspace(0, 1, 24):
            p = start * (1 - t) + sh * t
            # push out of the body: radial distance from the spine axis
            ax = np.array([pel[0], p[1], pel[2] + 0.01])
            band = (np.abs(V[:, 1] - p[1]) < 0.02)
            dirv = p - ax
            dirv[1] = 0
            nrm = np.linalg.norm(dirv)
            if nrm > 1e-6 and band.any():
                dirv /= nrm
                proj = (V[band] - ax) @ dirv
                lat = np.linalg.norm((V[band] - ax) - np.outer(proj, dirv) - np.outer(V[band][:, 1] - ax[1], [0, 1, 0]), axis=1)
                near = lat < 0.04
                r = proj[near].max() + 0.008 if near.any() else nrm
                p = ax + dirv * max(r, 0.05)
                p[1] = (start * (1 - t) + sh * t)[1]
            pts.append(p)
        pts = np.array(pts)
        pts = catmull(pts[::3], 4)
        k = len(pts)
        # a flat band: two rows offset along the local "across" axis
        T = np.gradient(pts, axis=0)
        T /= np.linalg.norm(T, axis=1, keepdims=True)
        out = pts - np.array([pel[0], 0, pel[2]])
        out[:, 1] = 0
        out /= np.maximum(np.linalg.norm(out, axis=1, keepdims=True), 1e-6)
        across = np.cross(T, out)
        across /= np.maximum(np.linalg.norm(across, axis=1, keepdims=True), 1e-6)
        vv = np.vstack([pts + across * 0.017, pts - across * 0.017, pts + across * 0.017 + out * 0.004, pts - across * 0.017 + out * 0.004])
        ff = []
        for i in range(k - 1):
            ff.append((i, i + 1, k + i + 1, k + i))
            ff.append((2 * k + i, 3 * k + i, 3 * k + i + 1, 2 * k + i + 1))
        # weights: bag_strap at the bottom, pelvis, spine_03, spine_05 up to the shoulder
        ys = vv[:, 1]
        grp = {"bag_01": ([], []), "pelvis": ([], []), "spine_03": ([], []), "spine_05": ([], []), "clavicle_r": ([], [])}
        keys = [("bag_01", top[1]), ("pelvis", top[1] + 0.10), ("spine_03", 1.12), ("spine_05", 1.32), ("clavicle_r", sh[1])]
        for vi, yy in enumerate(ys):
            for j in range(len(keys) - 1):
                (n0, y0), (n1, y1) = keys[j], keys[j + 1]
                if yy <= y1 or j == len(keys) - 2:
                    t = float(np.clip((yy - y0) / (y1 - y0), 0, 1))
                    grp[n0][0].append(vi)
                    grp[n0][1].append(1 - t)
                    grp[n1][0].append(vi)
                    grp[n1][1].append(t)
                    break
        strap_obs.append(make_object("lale_bag_strap_%d" % (zsign + 1), vv, ff, arm, grp, leather))
    return obs + strap_obs


def build_astrolabe(V, heads, spec, arm, nb):
    a = spec["astrolabe"]
    pel = heads["pelvis"]
    y = a["centre_y"]
    m = (np.abs(V[:, 1] - y) < 0.03) & (np.abs(V[:, 2] - (pel[2] - 0.02)) < 0.05) & (V[:, 0] < pel[0])
    xs = V[m, 0].min()
    top = np.array([xs - 0.012, y, pel[2] - 0.03])
    disc = top + np.array([0, -a["chain"], 0])
    end = disc + np.array([0, -a["diameter"], 0])
    nb.add("astro_chain", "pelvis", top, disc)
    nb.add("astro_disc", "astro_chain", disc, end)
    brass = material("astro_brass", srgb("#8A7444"), 0.45, 0.9)
    steel = material("astro_chain", srgb("#8A8A88"), 0.4, 0.9)
    cen = disc + np.array([0, -a["diameter"] / 2, 0])
    path = np.array([cen + np.array([-0.005, 0, 0]), cen + np.array([0.005, 0, 0])])
    vv, ff = tube(path, np.array([a["diameter"] / 2, a["diameter"] / 2]), 20, cap=True)
    obs = [make_object("lale_astrolabe", vv, ff, arm, {"astro_disc": (list(range(len(vv))), [1.0] * len(vv))}, brass)]
    for poly in obs[0].data.polygons:
        poly.use_smooth = False  # a flat disc, not a ball
    path = np.array([top, disc])
    vv, ff = tube(path, np.array([0.0025, 0.0025]), 5, cap=True)
    obs.append(make_object("lale_astro_chain", vv, ff, arm, {"astro_chain": (list(range(len(vv))), [1.0] * len(vv))}, steel))
    return obs


def knee_variant(body, ci, V, cut):
    """A copy of the figure with the skirt cut at `cut` metres (the design's 'just below the knee')."""
    kb = body.copy()
    kb.data = body.data.copy()
    kb.name = "lale_body_knee"
    bpy.context.scene.collection.objects.link(kb)
    coat = np.zeros(len(V), bool)
    coat[ci] = True
    bm = bmesh.new()
    bm.from_mesh(kb.data)
    bm.verts.ensure_lookup_table()
    kill = [f for f in bm.faces if all(coat[v.index] and v.co.z < cut for v in f.verts)]
    bmesh.ops.delete(bm, geom=kill, context="FACES")
    bm.to_mesh(kb.data)
    bm.free()
    kb.hide_render = True
    REPORT["knee_cut_faces_removed"] = len(kill)
    return kb


def build_repair_legs(heads, arm, rgb):
    """Simple trouser legs inside the skirt (hip to knee) so that an open skirt shows a thigh."""
    obs = []
    mat = material("lale_trouser_repair", rgb, 0.85)
    for side in ("l", "r"):
        hip = heads["thigh_" + side]
        knee = heads["calf_" + side]
        path = np.array([hip + (knee - hip) * t for t in np.linspace(0.08, 1.05, 8)])
        rad = np.linspace(0.072, 0.052, 8)
        vv, ff = tube(path, rad, 12, cap=True)
        _, t = seg_dist(vv, hip, knee)
        grp = {"thigh_" + side: (list(range(len(vv))), list(1 - np.clip((t - 0.85) / 0.3, 0, 1))),
               "calf_" + side: (list(range(len(vv))), list(np.clip((t - 0.85) / 0.3, 0, 1)))}
        obs.append(make_object("lale_leg_repair_" + side, vv, ff, arm, grp, mat))
    return obs


# ------------------------------------------------------------------------------------- rig json
def ordered_bones(arm):
    out = []
    def walk(b):
        out.append(b)
        for c in b.children:
            walk(c)
    roots = [b for b in arm.data.bones if b.parent is None]
    for r in roots:
        walk(r)
    return out


def write_rig_json(arm, spec, chains, path):
    bones = ordered_bones(arm)
    order = [b.name for b in bones]
    idx = {n: i for i, n in enumerate(order)}
    heads = {b.name: S(b.head_local) for b in bones}
    joints = []
    for b in bones:
        p = heads[b.name] - (heads[b.parent.name] if b.parent else 0.0)
        joints.append({"name": b.name, "parent": b.parent.name if b.parent else None, "pos": [round(float(x), 5) for x in p]})
    sp = spec["springs"]
    springs = []
    for name, js in chains:
        c = sp[name]
        springs.append({"name": name, "joints": js, "stiffness": c["stiffness"], "damping": c["damping"],
                        "gravity": c["gravity"], "wind": c["wind"], "limit": c["limit"]})
    hr = heads["hand_r"]
    hl = heads["hand_l"]
    rig = {"format": 1, "id": spec["id"], "height": spec["height"], "clips": spec["id"],
           "joints": joints,
           "sockets": [
               {"name": "hand_r", "joint": "hand_r", "pos": [round(float(x), 4) for x in (0.5 * (heads["middle_01_r"] - hr))]},
               {"name": "hand_l", "joint": "hand_l", "pos": [round(float(x), 4) for x in (0.5 * (heads["middle_01_l"] - hl))]},
               {"name": "back", "joint": "spine_04", "pos": [0.0, 0.02, 0.16]},
               {"name": "hip", "joint": "pelvis", "pos": [-0.2, -0.04, 0.0]}],
           "springs": springs,
           "look": {"head": "head", "neck": "neck_02", "max_yaw": 60, "max_pitch": 30, "neck_share": 0.4, "speed": 6},
           "breath": {"joint": "spine_04", "amplitude": 0.012, "rate": 0.22},
           "lean": {"joint": "spine_01", "max": 10},
           "upper": "spine_01"}
    write_rig_pretty(path, rig)
    return rig


def write_rig_pretty(path, rig):
    lines = ["{"]
    keys = list(rig.keys())
    for i, k in enumerate(keys):
        v = rig[k]
        end = "," if i + 1 < len(keys) else ""
        if isinstance(v, list) and v and isinstance(v[0], dict):
            lines.append(' "%s": [' % k)
            for j, item in enumerate(v):
                lines.append("  " + json.dumps(item, ensure_ascii=False) + ("," if j + 1 < len(v) else ""))
            lines.append(" ]" + end)
        else:
            lines.append(' "%s": %s%s' % (k, json.dumps(v, ensure_ascii=False), end))
    lines.append("}")
    with open(path, "w", encoding="utf-8") as f:
        f.write("\n".join(lines) + "\n")


# ------------------------------------------------------------------------------------- export
def export(arm, objs, out_dir):
    os.makedirs(out_dir, exist_ok=True)
    glb = os.path.join(out_dir, "lale_draft_rigged.glb")
    fbx = os.path.join(out_dir, "lale_draft_rigged.fbx")
    bpy.ops.object.select_all(action="DESELECT")
    arm.select_set(True)
    for o in objs:
        o.select_set(True)
    bpy.context.view_layer.objects.active = arm
    bpy.ops.export_scene.gltf(filepath=glb, export_format="GLB", use_selection=True, export_skins=True,
                              export_animations=False, export_image_format="JPEG", export_jpeg_quality=88,
                              export_yup=True, export_apply=False)
    # The figure's texture is unpacked to the scratch folder so that FBX can embed it.
    bpy.ops.export_scene.fbx(filepath=fbx, use_selection=True, object_types={"ARMATURE", "MESH"},
                             add_leaf_bones=False, bake_anim=False, path_mode="COPY", embed_textures=True,
                             apply_unit_scale=True, apply_scale_options="FBX_SCALE_NONE", axis_forward="-Y", axis_up="Z",
                             primary_bone_axis="Y", secondary_bone_axis="X", use_armature_deform_only=False,
                             mesh_smooth_type="FACE")
    for p in (glb, fbx):
        REPORT[os.path.basename(p) + "_MB"] = round(os.path.getsize(p) / 1e6, 2)
    log("exported", glb, fbx)


# ------------------------------------------------------------------------------------- main
def main(argv=None):
    ap = argparse.ArgumentParser()
    ap.add_argument("--spec", default="lale_draft")
    ap.add_argument("--no-export", action="store_true")
    ap.add_argument("--source", default="", help="another rigged figure (same 80 joint names)")
    ap.add_argument("--tag", default="", help="output tag for a re-run on another figure")
    args = ap.parse_args(argv)
    spec = common.load_spec(args.spec)
    if args.tag:
        common.SCRATCH = common.work_dir(args.tag)
    src = decode(common.repo_path(args.source or spec["source"]))
    arm, body = import_figure(src)
    normalise(arm, body, spec["height"])
    heads = bone_heads(arm)
    before = body.copy()
    before.data = body.data.copy()
    before.name = "lale_body_before"
    bpy.context.scene.collection.objects.link(before)
    before.hide_render = True
    V, W, names = mesh_arrays(body)
    uv = vertex_uv(body)
    img = base_image(body)
    img.pixels[0]  # load
    cols = sample_texture(img, uv)
    lum = cols @ np.array([0.2126, 0.7152, 0.0722])
    # ---- measurements
    pel = heads["pelvis"]
    skirt_band = (V[:, 1] > 0.3) & (V[:, 1] < 0.6)
    d = np.linalg.norm(V[:, [0, 2]] - np.array([pel[0], pel[2]]), axis=1)
    outer = skirt_band & (d > 0.20)
    REPORT["hem_y"] = float(V[outer, 1].min()) if outer.any() else 0.42
    REPORT["knee_y"] = float(heads["calf_l"][1])
    REPORT["pelvis_y"] = float(pel[1])
    log("hem", REPORT["hem_y"], "knee", REPORT["knee_y"])
    hair_m = (V[:, 1] > 1.58) & (lum < 0.06)
    hair_rgb = cols[hair_m].mean(0) if hair_m.any() else np.array([0.02, 0.018, 0.016])
    trouser_m = (V[:, 1] > 0.22) & (V[:, 1] < 0.36)
    trouser_rgb = np.minimum(np.median(cols[trouser_m], axis=0), np.array(srgb("#33302C")))  # LALE 2.5 dark charcoal
    REPORT["hair_rgb_linear"] = hair_rgb.tolist()
    REPORT["trouser_rgb_linear"] = trouser_rgb.tolist()
    # ---- the generator's weights on the skirt, before (for the report)
    idx = {n: i for i, n in enumerate(names)}
    cband = (V[:, 1] < 0.6) & (V[:, 1] > REPORT["hem_y"]) & (d > 0.15)
    before = {}
    for nm in ("pelvis", "thigh_l", "thigh_r", "thigh_twist_01_l", "thigh_twist_01_r", "calf_l", "calf_r"):
        before[nm] = round(float(W[cband, idx[nm]].mean()), 3)
    REPORT["skirt_weights_before_mean"] = before
    np.save(common.scratch("weights_before.npy"), W)
    np.save(common.scratch("verts_rest_S.npy"), V)
    with open(common.scratch("weights_before_names.json"), "w") as f:
        json.dump(names, f)
    # ---- the vent (topology changes: re-read the arrays afterwards)
    rip_vent(body, V, heads, spec)
    V, W, names = mesh_arrays(body)
    uv = vertex_uv(body)
    cols = sample_texture(img, uv)
    edges = neighbours(body)
    # ---- new bones
    nb = NewBones()
    chains = []
    global HAIR_MASK
    lum2 = cols @ np.array([0.2126, 0.7152, 0.0722])
    HAIR_MASK = (lum2 < 0.16) & ~((cols[:, 0] > 1.8 * cols[:, 1]) & (cols[:, 0] > 0.04)) & (V[:, 1] > 1.38)
    braid_objs = build_braid(V, heads, spec, hair_rgb, arm, nb)
    chains.append(("braid", ["braid_%02d" % (i + 1) for i in range(spec["hair"]["braid"]["bones"])]))
    st = strands(V, cols, heads, body, nb, spec)
    for side in ("l", "r"):
        if side in st:
            chains.append(("strand_" + side, st[side][2]))
    # coat panels
    c = spec["coat"]
    centre = np.array([pel[0], pel[2]])
    hs = c["joint_heights"]
    red = (cols[:, 0] > 1.8 * cols[:, 1]) & (cols[:, 0] > 0.04)  # the scarf hangs in front of the coat
    Vc = V[~red]
    REPORT["panel_joints"] = {}
    for k, phi in c["panels"].items():
        pts = []
        for yy in hs:
            r = surface_radius(Vc, centre, yy, phi)
            r = (r if r is not None else 0.15) - 0.01
            pts.append(polar(centre, phi, r, yy))
        p3, p4 = pts[-2], pts[-1]
        pts.append(p4 + (p4 - p3) * (p4[1] - REPORT["hem_y"]) / (p3[1] - p4[1]))
        pts = np.array(pts)
        names_k = ["coat_%s_%02d" % (k, i + 1) for i in range(len(hs))]
        nb.chain(names_k, "pelvis", pts, None)
        chains.append(("coat_" + k, names_k))
        REPORT["panel_joints"][k] = pts.tolist()
    if c.get("collar"):
        for side, sx in (("l", 1), ("r", -1)):
            base = heads["spine_05"] + np.array([0.07 * sx, 0.13, 0.02])
            nb.add("collar_" + side, "spine_05", base, base + np.array([0.02 * sx, 0.06, 0.0]))
    bag_objs = build_bag(V, heads, spec, arm, nb)
    chains.append(("bag", ["bag_01", "bag_02"]))
    astro_objs = build_astrolabe(V, heads, spec, arm, nb)
    chains.append(("astro", ["astro_chain", "astro_disc"]))
    wbase = heads["spine_05"] + np.array([0.09, 0.02, -0.13])
    nb.add("watch", "spine_05", wbase, wbase + np.array([0, -0.04, 0]))
    chains.append(("watch", ["watch"]))
    pole_objs = build_pole(heads, spec, arm, nb, None)
    nb.create(arm)
    heads = bone_heads(arm)
    # ---- coat weights
    ci, colsw, keep, is_leg, dleg, phi = coat_weights(body, V, W, names, heads, spec, cols)
    np.save(common.scratch("skirt_vertices.npy"), ci)
    np.save(common.scratch("leg_vertices.npy"), np.where(is_leg)[0])
    # strands: replace the generator's head weight on the lock vertices
    for side, (sidx, t, snames) in st.items():
        colsw2 = {}
        # strands get their own write: head at the top, strand bones down the lock
        w1 = np.clip(t * 2.0, 0, 1) * np.clip(2.0 - t * 2.0, 0, 1)
        w2 = np.clip(t * 2.0 - 1.0, 0, 1)
        wh = np.clip(1.0 - t * 3.0, 0, 1)
        tot = w1 + w2 + wh + 1e-9
        for g in list(body.vertex_groups):
            g.remove([int(v) for v in sidx])
        for nm, arr in (("head", wh / tot), (snames[0], w1 / tot), (snames[1], w2 / tot)):
            g = body.vertex_groups.get(nm) or body.vertex_groups.new(name=nm)
            for v, w in zip(sidx, arr):
                if w > 1e-4:
                    g.add([int(v)], float(w), "REPLACE")
    V, W, names = mesh_arrays(body)
    Wn, allnames = apply_weights(body, ci, colsw, keep, W, names, c["smooth_iterations"], edges)
    np.save(common.scratch("weights_after.npy"), Wn)
    with open(common.scratch("weights_after_names.json"), "w") as f:
        json.dump(allnames, f)
    after = {}
    cband = np.zeros(len(V), bool)
    cband[ci] = True
    cband &= (V[:, 1] < 0.6)
    aidx = {n: i for i, n in enumerate(allnames)}
    for nm in ("pelvis", "thigh_l", "thigh_r", "thigh_twist_01_l", "thigh_twist_01_r", "calf_l", "calf_r"):
        after[nm] = round(float(Wn[cband, aidx[nm]].mean()), 3)
    after["coat panels"] = round(float(sum(Wn[cband, aidx[n]].sum() for n in allnames if n.startswith("coat_")) / max(cband.sum(), 1)), 3)
    REPORT["skirt_weights_after_mean"] = after
    objs = [body] + braid_objs + bag_objs + astro_objs + pole_objs
    if c.get("knee_cut"):
        objs_knee = knee_variant(body, ci, V, c["knee_cut"])
    for o in bag_objs:
        o["evening_hidden"] = not spec["bag"].get("evening", False)
    if c.get("repair_legs"):
        objs += build_repair_legs(heads, arm, trouser_rgb)
    # ---- outputs
    rig_path = common.rig_path(spec, args.tag)
    write_rig_json(arm, spec, chains, rig_path)
    REPORT["joints"] = len(arm.data.bones)
    REPORT["chains"] = chains
    tris = 0
    for o in objs:
        o.data.calc_loop_triangles()
        tris += len(o.data.loop_triangles)
    REPORT["triangles"] = tris
    # unpack textures for the FBX embed
    for im in bpy.data.images:
        if im.packed_file is not None:
            im.filepath_raw = common.scratch("tex", im.name + (".png" if "Normal" in im.name else ".jpg"))
            im.file_format = "PNG" if "Normal" in im.name else "JPEG"
            im.save()
    bpy.ops.wm.save_as_mainfile(filepath=common.scratch("lale_build.blend"))
    if not args.no_export:
        export(arm, objs, os.path.join(common.repo_path(spec["out_dir"]), args.tag) if args.tag else common.repo_path(spec["out_dir"]))
    with open(common.scratch("build_report.json"), "w") as f:
        json.dump(REPORT, f, indent=1)
    log("joints", REPORT["joints"], "triangles", tris)
    log(json.dumps({k: REPORT[k] for k in ("skirt_weights_before_mean", "skirt_weights_after_mean")}))


if __name__ == "__main__":
    main(sys.argv[1:] if "--" not in sys.argv else sys.argv[sys.argv.index("--") + 1:])
