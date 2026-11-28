"""Blender side of character.mvinput, part 1: load a generated rigged figure into figure space, weld
its UV-split vertices, read weights and base colours, name its surfaces (coat, trousers, shirt, skin,
hair, boots), pose it and freeze the pose. Runs inside bpy.

Figure space: metres, Z up, front -Y, her left +X, feet on z = 0. After `load_rigged` the armature
and the mesh both sit at the world origin with identity transforms, so a bone's head is a figure
point and a vertex coordinate is a figure point.
"""
import math
import os

import bmesh
import bpy
import numpy as np
from mathutils import Matrix, Vector

from . import common
from . import mvinput_geo as geo

ZONES = ('other', 'coat', 'trousers', 'shirt', 'skin', 'hair', 'boots')
ZONE_ID = {n: i for i, n in enumerate(ZONES)}
LEG_KEYS = ('thigh', 'calf', 'foot', 'ball')
ARM_KEYS = ('upperarm', 'lowerarm', 'hand', 'thumb', 'index', 'middle', 'ring', 'pinky')
FINGERS = ('index', 'middle', 'ring', 'pinky')


class Fig:
    """One figure being corrected: its mesh object, its armature (None once the pose is frozen), the
    posed joints (figure space), the head graft and the small extra objects the steps add."""

    def __init__(self):
        self.ob = None
        self.arm = None
        self.height = 1.66
        self.src = None
        self.front = {}
        self.joints = {}        # bone name -> np.array(3), figure space; valid after bake_pose
        self.rest_joints = {}   # the same before any posing
        self.head = None        # the grafted head object
        self.extras = {}        # name -> object (bridge, knot, lining ...)
        self.notes = {}         # facts later steps need (hip line, body axis, cut plane ...)

    def objects(self):
        out = [o for o in (self.ob, self.head) if o is not None]
        out += [o for o in self.extras.values() if o is not None]
        return out


def _update():
    bpy.context.view_layer.update()


def _activate(ob):
    for o in bpy.context.view_layer.objects:
        o.select_set(False)
    bpy.context.view_layer.objects.active = ob
    ob.select_set(True)


# ---------------------------------------------------------------------------------------------
# arrays in and out of a mesh
# ---------------------------------------------------------------------------------------------

def coords(ob):
    me = ob.data
    co = np.empty(len(me.vertices) * 3)
    me.vertices.foreach_get('co', co)
    return co.reshape(-1, 3)


def set_coords(ob, co):
    me = ob.data
    me.vertices.foreach_set('co', np.ascontiguousarray(co, dtype=np.float64).reshape(-1))
    me.update()


def triangles(ob):
    """(T, 3) vertex indices and (T, 3) loop indices of the mesh's triangles (the mesh is triangulated
    by the loader, so these are the polygons themselves)."""
    me = ob.data
    n = len(me.polygons)
    ls = np.empty(n, dtype=np.int32)
    me.polygons.foreach_get('loop_start', ls)
    lt = np.empty(n, dtype=np.int32)
    me.polygons.foreach_get('loop_total', lt)
    if not (lt == 3).all():
        raise ValueError('%s is not triangulated' % ob.name)
    loops = ls[:, None] + np.arange(3, dtype=np.int32)[None, :]
    lv = np.empty(len(me.loops), dtype=np.int32)
    me.loops.foreach_get('vertex_index', lv)
    return lv[loops], loops


def loop_uvs(ob):
    me = ob.data
    uv = np.empty(len(me.loops) * 2)
    me.uv_layers.active.data.foreach_get('uv', uv)
    return uv.reshape(-1, 2)


def weights(ob):
    """(names, W) with W (V, G) float32: every vertex group's weight on every vertex."""
    me = ob.data
    names = [g.name for g in ob.vertex_groups]
    W = np.zeros((len(me.vertices), len(names)), dtype=np.float32)
    for v in me.vertices:
        for g in v.groups:
            W[v.index, g.group] = g.weight
    return names, W


def family_weight(names, W, keys, side=None):
    """Total weight of the groups whose name contains one of `keys` (and ends with _<side> if given)."""
    cols = [i for i, n in enumerate(names) if any(k in n for k in keys) and (side is None or n.endswith('_' + side))]
    return W[:, cols].sum(1) if cols else np.zeros(len(W), dtype=np.float32)


def base_image(ob):
    """The image behind the first material's base colour, or None."""
    for m in ob.data.materials:
        if m is None or not m.use_nodes:
            continue
        b = next((n for n in m.node_tree.nodes if n.type == 'BSDF_PRINCIPLED'), None)
        if b is None or not b.inputs['Base Color'].is_linked:
            continue
        n = b.inputs['Base Color'].links[0].from_node
        seen = 0
        while n is not None and n.type != 'TEX_IMAGE' and seen < 6:
            ins = [i for i in n.inputs if i.is_linked]
            n = ins[0].links[0].from_node if ins else None
            seen += 1
        if n is not None and n.type == 'TEX_IMAGE' and n.image is not None:
            return n.image
    return None


def image_pixels(img):
    """(H, W, 3) float32 sRGB-encoded 0..1, row 0 at the bottom (as Blender keeps them)."""
    w, h = img.size
    px = np.empty(w * h * 4, dtype=np.float32)
    img.pixels.foreach_get(px)
    px = px.reshape(h, w, 4)[:, :, :3]
    if img.is_float:
        px = common.linear_to_srgb(px).astype(np.float32)
    return px


def face_colours(ob, px=None):
    """One sRGB colour per triangle: the mean of four texels inside it (never on its edges, where the
    atlas bleeds)."""
    if px is None:
        img = base_image(ob)
        if img is None:
            return None
        px = image_pixels(img)
    h, w = px.shape[:2]
    tv, tl = triangles(ob)
    uv = loop_uvs(ob)[tl]                                      # (T, 3, 2)
    out = np.zeros((len(tv), 3))
    for bary in ((1 / 3, 1 / 3, 1 / 3), (0.6, 0.2, 0.2), (0.2, 0.6, 0.2), (0.2, 0.2, 0.6)):
        p = (uv * np.array(bary)[None, :, None]).sum(1)
        x = np.clip((p[:, 0] % 1.0) * w, 0, w - 1).astype(int)
        y = np.clip((p[:, 1] % 1.0) * h, 0, h - 1).astype(int)
        out += px[y, x]
    return out / 4.0


def face_adjacency(tv):
    """Pairs of triangles that share an edge (welded topology): (E, 2) int array."""
    T = len(tv)
    e = np.concatenate([tv[:, [0, 1]], tv[:, [1, 2]], tv[:, [2, 0]]])
    e.sort(axis=1)
    f = np.tile(np.arange(T), 3)
    key = e[:, 0].astype(np.int64) * (int(tv.max()) + 1) + e[:, 1]
    order = np.argsort(key, kind='stable')
    key, f = key[order], f[order]
    same = key[1:] == key[:-1]
    return np.stack([f[:-1][same], f[1:][same]], 1)


def classify_faces(lab, z, region_head, region_feet, adj, boots_top=0.26, waist=1.04, rounds=3):
    """Name every triangle from its base colour (OKLab), its height and where it sits on the rig.
    Rules on colour first (they are the generator's usual palette for this brief: a dark neutral coat,
    khaki-to-grey trousers, a light neutral shirt or knit, orange-pink skin, dark brown hair and boots),
    then three rounds of majority vote among neighbours to clean the speckle. Trousers exist only below
    `waist`; a light warm surface below it is the trousers' lit side, not the shirt.
    Returns an int array of ZONE_ID values."""
    L = lab[:, 0]
    C = np.hypot(lab[:, 1], lab[:, 2])
    h = (np.degrees(np.arctan2(lab[:, 2], lab[:, 1])) + 360.0) % 360.0
    Z = ZONE_ID
    out = np.full(len(L), Z['other'], dtype=np.int32)
    low = z < waist
    skin = (C >= 0.05) & (h >= 15) & (h <= 78) & (L >= 0.42)
    warm = (h >= 55) & (h <= 110) & (C >= 0.018)
    light = (L >= 0.46) & ~skin & ((C < 0.027) | ((C < 0.05) & ~(low & warm)))
    mid = (L >= 0.31) & (L < 0.70) & warm & (C < 0.07) & ~skin & ~light & low
    dark = (L < 0.36) & ~mid
    brown = (L < 0.42) & (C >= 0.022) & (h >= 30) & (h <= 85) & ~skin
    out[dark] = Z['coat']
    out[mid] = Z['trousers']
    out[light] = Z['shirt']
    out[skin] = Z['skin']
    feet = region_feet & (z < boots_top)
    out[feet & (brown | dark)] = Z['boots']
    # on the head: dark means hair, unless it has the coat's own colour (a collar standing at the neck)
    body_dark = dark & ~region_head & ~feet
    if body_dark.sum() > 20:
        ab = np.median(lab[body_dark][:, 1:], axis=0)
        Lc = float(np.median(L[body_dark]))
        coat_like = (np.hypot(lab[:, 1] - ab[0], lab[:, 2] - ab[1]) < 0.011) & (np.abs(L - Lc) < 0.09)
    else:
        coat_like = np.zeros(len(L), dtype=bool)
    out[region_head & (brown | dark) & ~skin & ~coat_like] = Z['hair']
    # boots can only be on the feet, hair only on the head
    out[(out == Z['boots']) & ~feet] = Z['coat']
    for _ in range(rounds):
        votes = np.zeros((len(out), len(ZONES)), dtype=np.int32)
        np.add.at(votes, (adj[:, 0], out[adj[:, 1]]), 1)
        np.add.at(votes, (adj[:, 1], out[adj[:, 0]]), 1)
        votes[np.arange(len(out)), out] += 1                   # a face counts for itself
        votes[:, Z['other']] = 0
        new = votes.argmax(1).astype(np.int32)
        has = votes.max(1) > 0
        keep = (votes[np.arange(len(out)), out] >= votes.max(1)) & (out != Z['other'])  # ties stay
        out = np.where(keep | ~has, out, new)
    return out


def set_face_int(ob, name, values):
    me = ob.data
    a = me.attributes.get(name)
    if a is None or a.domain != 'FACE' or a.data_type != 'INT':
        if a is not None:
            me.attributes.remove(a)
        a = me.attributes.new(name, 'INT', 'FACE')
    a.data.foreach_set('value', np.ascontiguousarray(values, dtype=np.int32))


def get_face_int(ob, name):
    a = ob.data.attributes.get(name)
    if a is None:
        return None
    v = np.empty(len(ob.data.polygons), dtype=np.int32)
    a.data.foreach_get('value', v)
    return v


def vertex_any(tv, face_mask, count):
    """Vertices that belong to at least one masked triangle."""
    m = np.zeros(count, dtype=bool)
    m[tv[face_mask].reshape(-1)] = True
    return m


def vertex_majority(tv, face_values, count, classes):
    """For every vertex the commonest value among its triangles."""
    votes = np.zeros((count, classes), dtype=np.int32)
    for k in range(3):
        np.add.at(votes, (tv[:, k], face_values), 1)
    return votes.argmax(1)


# ---------------------------------------------------------------------------------------------
# loading
# ---------------------------------------------------------------------------------------------

def front_from_rig(arm):
    """The board's rig cue: the toes (foot -> ball joints) and the left-right axis of the shoulders."""
    mw = arm.matrix_world
    P = {b.name: np.array(mw @ b.head_local) for b in arm.data.bones}
    votes = []

    def horiz(v):
        v = np.array([v[0], v[1], 0.0])
        n = np.linalg.norm(v)
        return v / n if n > 1e-9 else v
    if all(k in P for k in ('ball_l', 'ball_r', 'foot_l', 'foot_r')):
        votes.append(('toes', horiz((P['ball_l'] + P['ball_r']) / 2 - (P['foot_l'] + P['foot_r']) / 2)))
    if 'upperarm_l' in P and 'upperarm_r' in P:
        votes.append(('shoulders', np.cross(horiz(P['upperarm_l'] - P['upperarm_r']), [0, 0, 1.0])))
    elif 'thigh_l' in P and 'thigh_r' in P:
        votes.append(('hips', np.cross(horiz(P['thigh_l'] - P['thigh_r']), [0, 0, 1.0])))
    if not votes:
        raise ValueError('the rig has no feet, shoulders or hips to find the front from')
    f = horiz(sum(v for _, v in votes))
    spread = max(geo.angle_deg(v, f) for _, v in votes) * 2 if len(votes) > 1 else 90.0
    return {'method': 'rig (toes and shoulders)', 'vector': [round(float(x), 4) for x in f],
            'disagreement_deg': round(spread, 1),
            'confidence': 'high' if (len(votes) > 1 and spread < 20) else ('medium' if spread < 45 else 'low')}


def import_glb(path):
    before = set(bpy.data.objects)
    bpy.ops.import_scene.gltf(filepath=common.decode(path))
    return [o for o in bpy.data.objects if o not in before]


def weld(ob, dist=2e-5):
    """Merge vertices that sit on the same point (generator meshes are split along every UV seam). UVs
    live on the face corners, so the texture stays as it was. Triangulates, drops custom normals and
    shades smooth. Returns (vertices before, after)."""
    me = ob.data
    n0 = len(me.vertices)
    bm = bmesh.new()
    bm.from_mesh(me)
    bmesh.ops.triangulate(bm, faces=bm.faces[:])
    bmesh.ops.remove_doubles(bm, verts=bm.verts[:], dist=dist)
    bm.to_mesh(me)
    bm.free()
    a = me.attributes.get('custom_normal')
    if a is not None:
        me.attributes.remove(a)
    for p in me.polygons:
        p.use_smooth = True
    me.update()
    return n0, len(me.vertices)


def load_rigged(path, height=1.66, name='fig'):
    """Import a rigged GLB (decoded through the kit's Node helper), keep its skinned mesh and its
    armature, turn the front to -Y, scale it to `height` crown to sole with the feet on the ground and
    the body axis on the origin, and bake all of that into the data. Returns a Fig."""
    F = Fig()
    F.height = float(height)
    F.src = path
    new = import_glb(path)
    arm = next((o for o in new if o.type == 'ARMATURE'), None)
    if arm is None:
        raise ValueError('%s has no armature' % path)
    meshes = [o for o in new if o.type == 'MESH' and (o.parent is arm or any(m.type == 'ARMATURE' for m in o.modifiers))]
    if not meshes:
        raise ValueError('%s has no skinned mesh' % path)
    for o in [o for o in new if o not in meshes and o is not arm]:
        if o.type == 'MESH' or not o.children:
            bpy.data.objects.remove(o, do_unlink=True)
    if len(meshes) > 1:
        _activate(meshes[0])
        for o in meshes[1:]:
            o.select_set(True)
        bpy.ops.object.join()
    ob = meshes[0]
    _update()
    # everything into world space, then front to -Y, scale, ground
    me = ob.data
    me.transform(ob.matrix_world)
    amat = arm.matrix_world.copy()
    for o in (ob, arm):
        o.parent = None
        o.matrix_world = Matrix.Identity(4)
    arm.data.transform(amat)
    _update()
    front = front_from_rig(arm)
    fv = front['vector']
    yaw = math.atan2(fv[1], fv[0])
    co = coords(ob)
    R = Matrix.Rotation(-math.pi / 2 - yaw, 4, 'Z')
    cr = co @ np.array(R.to_3x3()).T
    z0, z1 = cr[:, 2].min(), cr[:, 2].max()
    s = F.height / (z1 - z0)
    band = cr[(cr[:, 2] > z0 + 0.05 * (z1 - z0)) & (cr[:, 2] < z0 + 0.45 * (z1 - z0))]
    c = (band.min(0) + band.max(0)) / 2 if len(band) else (cr.min(0) + cr.max(0)) / 2
    M = Matrix.Diagonal((s, s, s, 1.0)) @ Matrix.Translation((-c[0], -c[1], -z0)) @ R
    me.transform(M)
    arm.data.transform(M)
    me.update()
    ob.parent = arm
    ob.matrix_parent_inverse = Matrix.Identity(4)
    mod = next((m for m in ob.modifiers if m.type == 'ARMATURE'), None)
    if mod is None:
        mod = ob.modifiers.new('armature', 'ARMATURE')
    mod.object = arm
    _update()
    front['yaw_in_file_deg'] = round(math.degrees(yaw), 1)
    front['scale_applied'] = round(float(s), 5)
    F.front = front
    F.ob, F.arm = ob, arm
    ob.name = name
    arm.name = name + '_rig'
    n0, n1 = weld(ob)
    F.notes['welded'] = [int(n0), int(n1)]
    prepare_bones(F)
    F.rest_joints = {b.name: np.array(b.head_local) for b in arm.data.bones}
    F.joints = dict(F.rest_joints)
    return F


def prepare_bones(F):
    """Give every bone with one real child its true length (glTF bones have token lengths), so that a
    bone's own Y axis runs along it and scaling 'along the bone' means something. Joints do not move."""
    arm = F.arm
    _activate(arm)
    bpy.ops.object.mode_set(mode='EDIT')
    n = 0
    for eb in arm.data.edit_bones:
        kids = [c for c in eb.children if not any(t in c.name for t in ('twist', 'ik_', 'end', 'metacarpal'))]
        if len(kids) == 1 and (kids[0].head - eb.head).length > 1e-4:
            roll_ref = eb.z_axis.copy()
            eb.tail = kids[0].head.copy()
            eb.align_roll(roll_ref)
            n += 1
    bpy.ops.object.mode_set(mode='OBJECT')
    arm.select_set(False)
    _update()
    return n


# ---------------------------------------------------------------------------------------------
# zones
# ---------------------------------------------------------------------------------------------

def name_surfaces(F):
    """Write the face attribute 'zone' (ZONES) on the figure's mesh from its texture and rig. Returns
    the area share of each zone."""
    ob = F.ob
    tv, _ = triangles(ob)
    co = coords(ob)
    fc = face_colours(ob)
    if fc is None:
        raise ValueError('no base-colour texture on %s' % ob.name)
    lab = common.linear_to_oklab(common.srgb_to_linear(np.clip(fc, 0, 1)))
    names, W = weights(ob)
    head_w = family_weight(names, W, ('head', 'neck'))
    feet_w = family_weight(names, W, ('foot', 'ball', 'calf'))
    ankle = float(max(F.rest_joints[k][2] for k in ('foot_l', 'foot_r'))) if 'foot_l' in F.rest_joints else 0.076 * F.height
    fz = co[tv][:, :, 2].mean(1)
    region_head = (head_w[tv].mean(1) > 0.5) if len(names) else (fz > 0.86 * F.height)
    region_feet = (feet_w[tv].mean(1) > 0.5) if len(names) else (fz < 0.16 * F.height)
    hip = float(min(F.rest_joints[k][2] for k in ('thigh_l', 'thigh_r') if k in F.rest_joints)) if 'thigh_l' in F.rest_joints else 0.54 * F.height
    F.notes['hip_joint_z'] = hip
    zone = classify_faces(lab, fz, region_head, region_feet, face_adjacency(tv), boots_top=ankle + 0.05 * F.height / 1.66,
                          waist=hip + 0.14 * F.height / 1.66)
    set_face_int(ob, 'zone', zone)
    P = co[tv]
    area = 0.5 * np.linalg.norm(np.cross(P[:, 1] - P[:, 0], P[:, 2] - P[:, 0]), axis=1)
    return {n: round(float(area[zone == i].sum() / area.sum()), 4) for i, n in enumerate(ZONES)}


def zone_masks(ob):
    """(face zone array, {zone name: vertex mask}) from the 'zone' attribute; a vertex takes the
    commonest zone of its triangles."""
    tv, _ = triangles(ob)
    zone = get_face_int(ob, 'zone')
    vz = vertex_majority(tv, zone, len(ob.data.vertices), len(ZONES))
    return zone, {n: vz == i for i, n in enumerate(ZONES)}


# ---------------------------------------------------------------------------------------------
# posing (figure space = armature space)
# ---------------------------------------------------------------------------------------------

def joint(F, name):
    return np.array(F.arm.pose.bones[name].head)


def joints_now(F):
    return {pb.name: np.array(pb.head) for pb in F.arm.pose.bones}


def turn_bone(F, name, R3):
    """Turn a bone (and what hangs from it) about its own joint by the figure-space rotation R3."""
    pb = F.arm.pose.bones[name]
    h = pb.head.copy()
    R = Matrix([list(r) for r in np.asarray(R3)]).to_4x4()
    pb.matrix = Matrix.Translation(h) @ R @ Matrix.Translation(-h) @ pb.matrix
    _update()


def point_bone(F, name, child, direction):
    """Turn `name` about its joint (the smallest turn) so that `child`'s joint lies in `direction`."""
    cur = joint(F, child) - joint(F, name)
    R = geo.rotation_between(cur, direction)
    turn_bone(F, name, R)
    return geo.angle_deg(cur, direction)


def scale_bone_along(F, name, factor, free_children=()):
    """Lengthen a bone along itself. Children named in free_children move with its far end but keep
    their own size (a hand at the end of a lengthened forearm)."""
    arm = F.arm
    for c in free_children:
        if c in arm.data.bones:
            arm.data.bones[c].inherit_scale = 'NONE'
    pb = arm.pose.bones[name]
    pb.scale = (pb.scale[0], pb.scale[1] * factor, pb.scale[2])
    _update()


def bake_pose(F):
    """Freeze the pose: the mesh takes the positions the armature gives it, the armature goes, the posed
    joints stay in F.joints. Vertex groups are kept (they still say which bone owned a vertex)."""
    ob, arm = F.ob, F.arm
    _update()
    dg = bpy.context.evaluated_depsgraph_get()
    ev = ob.evaluated_get(dg)
    me = ev.to_mesh()
    co = np.empty(len(me.vertices) * 3)
    me.vertices.foreach_get('co', co)
    ev.to_mesh_clear()
    F.joints = joints_now(F)
    F.joints.update({pb.name + '.tail': np.array(pb.tail) for pb in arm.pose.bones})
    for m in list(ob.modifiers):
        ob.modifiers.remove(m)
    ob.parent = None
    ob.matrix_world = Matrix.Identity(4)
    ob.data.vertices.foreach_set('co', co)
    ob.data.update()
    bpy.data.objects.remove(arm, do_unlink=True)
    F.arm = None
    _update()


def ground_and_scale(F, objs=None, height=None):
    """Put the lowest point on z = 0 and scale everything about the origin so the crown is at
    `height`. Returns (shift, scale). Joints and notes that hold points are carried along."""
    objs = objs or F.objects()
    height = height or F.height
    cos = [coords(o) for o in objs]
    z0 = min(float(c[:, 2].min()) for c in cos)
    z1 = max(float(c[:, 2].max()) for c in cos)
    s = height / (z1 - z0)
    for o, c in zip(objs, cos):
        c = c.copy()
        c[:, 2] -= z0
        set_coords(o, c * s)
    for k in list(F.joints):
        p = np.array(F.joints[k], dtype=float)
        p[2] -= z0
        F.joints[k] = p * s
    return -z0, s


def smooth_vertices(ob, mask, iterations=10, factor=0.5, limit=None):
    """Laplacian smoothing of the vertices in `mask` (each moves `factor` of the way to the mean of its
    neighbours, `iterations` times); vertices outside the mask stay, so the patch keeps its border.
    With `limit` no vertex ends further than that from where it started. Returns the largest move in
    metres."""
    co = coords(ob).copy()
    tv, _ = triangles(ob)
    e = np.concatenate([tv[:, [0, 1]], tv[:, [1, 2]], tv[:, [2, 0]]])
    e = np.concatenate([e, e[:, ::-1]])
    n = len(co)
    deg = np.bincount(e[:, 0], minlength=n).astype(float)
    start = co.copy()
    idx = np.nonzero(mask)[0]
    if not len(idx):
        return 0.0
    sel = mask[e[:, 0]]
    e = e[sel]
    for _ in range(iterations):
        acc = np.zeros((n, 3))
        np.add.at(acc, e[:, 0], co[e[:, 1]])
        mean = acc[idx] / np.maximum(deg[idx], 1.0)[:, None]
        co[idx] += factor * (mean - co[idx])
    if limit is not None:
        d = co - start
        n_ = np.linalg.norm(d, axis=1)
        over = n_ > limit
        co[over] = start[over] + d[over] * (limit / n_[over])[:, None]
    set_coords(ob, co)
    return float(np.linalg.norm(co - start, axis=1).max())
