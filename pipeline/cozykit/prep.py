"""Pre-ingest fixes for outside-generated models (added for KF1), driven by the intent's "prep" key.

    "prep": {
      "rig":   {"source": "<rigged.glb>", "pose": "<pose.json>", "transfer": true},   pose a figure
      "keep":  [x0, y0, z0, x1, y1, z1],         keep only loose parts whose centre is inside
      "cut":   [[x0, y0, z0, x1, y1, z1], ...],  delete faces whose centre is inside
      "stretch": [sx, sy, sz],                   non-uniform scale after the yaw (fit a generated door to its opening)
      "weld":  0.0001,                           merge split vertices (metres of the input) before decimation
      "grade": {"saturation": 0.5, "value": 0.9, "tint": "#D8D0BE", "tint_amount": 0.5}
    }
Boxes are FRACTIONS of the model's bounds after the intent yaw (0 = min, 1 = max; x right, y depth
with 0 = the front, z up), so they do not depend on the generator's unit scale.

rig: the model is skinned for one still and posed from data. With "transfer", the target mesh
has no skin of its own (a generator's static model): weights are copied from the rig source's
skinned mesh (nearest surface, interpolated) after the source's arms are turned to match the
target's arm angle (the source pose is then made the rest pose), so a model of a different
person can borrow a rig of the same naming (Unreal mannequin). The pose file holds IK targets
and look-at points in the figure's own metres (front -Y, origin between the feet) and the
solved bone rotations are written back into it (`solved`), so the pose is kept as data.
The posed result is applied as a static mesh (TECH_SPEC 6.2: until bone-setting is verified in the
engine, posed statics stand in for skinned characters).

grade: base-colour re-grade into the palette (ART_DIRECTION 11.5 "re-grade the base colour into
the palette at ingest"): saturation about luma, a value scale, a multiplicative tint. The
graded bytes replace the image's packed data, so the normal ingest re-encode picks them up.
"""
import io
import json
import math
import os

import numpy as np

from . import paths


# ---------------------------------------------------------------------------------------------
def _bounds(ob):
    co = np.array([v.co[:] for v in ob.data.vertices])
    return co.min(0), co.max(0)


def _frac_box(ob, box):
    lo, hi = _bounds(ob)
    ext = np.maximum(hi - lo, 1e-9)
    a = lo + ext * np.array(box[:3])
    b = lo + ext * np.array(box[3:])
    return a, b


def cut(ob, boxes):
    import bmesh
    bm = bmesh.new()
    bm.from_mesh(ob.data)
    kill = set()
    for box in boxes:
        a, b = _frac_box(ob, box)
        for f in bm.faces:
            c = f.calc_center_median()
            if all(a[i] <= c[i] <= b[i] for i in range(3)):
                kill.add(f)
    bmesh.ops.delete(bm, geom=list(kill), context='FACES')
    loose = [v for v in bm.verts if not v.link_faces]
    bmesh.ops.delete(bm, geom=loose, context='VERTS')
    bm.to_mesh(ob.data)
    bm.free()
    ob.data.update()
    return len(kill)


def keep(ob, box):
    """Keep the connected parts whose bounding-box centre lies inside box (fractions)."""
    import bmesh
    a, b = _frac_box(ob, box)
    bm = bmesh.new()
    bm.from_mesh(ob.data)
    bm.verts.ensure_lookup_table()
    seen = set()
    kill = []
    for v in bm.verts:
        if v.index in seen:
            continue
        stack, island = [v], []
        seen.add(v.index)
        while stack:
            x = stack.pop()
            island.append(x)
            for e in x.link_edges:
                o = e.other_vert(x)
                if o.index not in seen:
                    seen.add(o.index)
                    stack.append(o)
        co = np.array([q.co[:] for q in island])
        c = (co.min(0) + co.max(0)) / 2
        if not all(a[i] <= c[i] <= b[i] for i in range(3)):
            kill += island
    bmesh.ops.delete(bm, geom=kill, context='VERTS')
    bm.to_mesh(ob.data)
    bm.free()
    ob.data.update()
    return len(kill)


def grade_image(im, g):
    from PIL import Image
    if im.packed_file is not None:
        raw = bytes(im.packed_file.data)
    else:
        import bpy
        with open(bpy.path.abspath(im.filepath_raw), 'rb') as f:
            raw = f.read()
    pil = Image.open(io.BytesIO(raw))
    has_a = pil.mode in ('RGBA', 'LA')
    rgba = np.asarray(pil.convert('RGBA'), np.float32) / 255.0
    c = rgba[..., :3]
    lin = np.where(c <= 0.04045, c / 12.92, ((c + 0.055) / 1.055) ** 2.4)
    Y = (lin * np.array([0.2126, 0.7152, 0.0722])).sum(-1, keepdims=True)
    lin = Y + (lin - Y) * float(g.get('saturation', 1.0))
    lin = lin * float(g.get('value', 1.0))
    if g.get('tint'):
        h = g['tint'].lstrip('#')
        t = np.array([int(h[i:i + 2], 16) / 255.0 for i in (0, 2, 4)])
        t = np.where(t <= 0.04045, t / 12.92, ((t + 0.055) / 1.055) ** 2.4)
        t = t / max((t * np.array([0.2126, 0.7152, 0.0722])).sum(), 1e-6)
        a = float(g.get('tint_amount', 0.5))
        lin = lin * (1 - a + a * t)
    lin = np.clip(lin, 0, 1)
    c = np.where(lin <= 0.0031308, lin * 12.92, 1.055 * np.power(lin, 1 / 2.4) - 0.055)
    out = np.concatenate([c, rgba[..., 3:]], -1) if has_a else c
    buf = io.BytesIO()
    Image.fromarray((out * 255 + 0.5).astype(np.uint8), 'RGBA' if has_a else 'RGB').save(buf, 'PNG')
    data = buf.getvalue()
    im.pack(data=data, data_len=len(data))
    return im


def grade(ob, g):
    done = set()
    for slot in ob.material_slots:
        m = slot.material
        if m is None or not m.node_tree:
            continue
        bs = next((n for n in m.node_tree.nodes if n.bl_idname == 'ShaderNodeBsdfPrincipled'), None)
        if bs is None or not bs.inputs['Base Color'].is_linked:
            continue
        n = bs.inputs['Base Color'].links[0].from_node
        while n.bl_idname != 'ShaderNodeTexImage' and n.inputs and any(i.is_linked for i in n.inputs):
            n = next(i for i in n.inputs if i.is_linked).links[0].from_node
        if n.bl_idname == 'ShaderNodeTexImage' and n.image and n.image.name not in done:
            grade_image(n.image, g)
            done.add(n.image.name)
    return len(done)


# ---------------------------------------------------------------------------------------------
# posing from a rig
# ---------------------------------------------------------------------------------------------

def _resolve(p, base):
    if os.path.isabs(p):
        return p
    for root in (os.path.dirname(base), paths.REPO_ROOT if hasattr(paths, 'REPO_ROOT') else '', os.getcwd()):
        q = os.path.normpath(os.path.join(root, p))
        if os.path.exists(q):
            return q
    return os.path.normpath(os.path.join(os.path.dirname(base), p))


def _desc(o):
    out = [o]
    for c in o.children:
        out += _desc(c)
    return out


def _fit(ob_list, height, feet_at_zero=True):
    """Scale and move root objects so their (evaluated) meshes are `height` tall, feet on z 0,
    centred in x / y."""
    import bpy
    from mathutils import Matrix
    dg = bpy.context.evaluated_depsgraph_get()
    meshes = [d for o in ob_list for d in _desc(o) if d.type == 'MESH']
    pts = []
    for o in meshes:
        ev = o.evaluated_get(dg)
        me = ev.to_mesh()
        mw = o.matrix_world
        pts.append(np.array([(mw @ v.co)[:] for v in me.vertices]))
        ev.to_mesh_clear()
    co = np.concatenate(pts)
    lo, hi = co.min(0), co.max(0)
    s = height / (hi[2] - lo[2])
    c = np.array([(lo[0] + hi[0]) / 2, (lo[1] + hi[1]) / 2, lo[2]])
    M = Matrix.Diagonal((s, s, s, 1.0)) @ Matrix.Translation(tuple(-c))
    for o in ob_list:
        o.matrix_world = M @ o.matrix_world
    bpy.context.view_layer.update()


def _fit_skeleton(arm, roots, head_tail_z):
    import bpy
    from mathutils import Matrix
    bpy.context.view_layer.update()
    mw = arm.matrix_world
    pts = [mw @ b.head_local for b in arm.data.bones] + [mw @ b.tail_local for b in arm.data.bones]
    z0 = min(p.z for p in pts)
    hb = arm.data.bones.get('head')
    z1 = (mw @ hb.tail_local).z if hb else max(p.z for p in pts)
    pel = mw @ (arm.data.bones.get('pelvis') or arm.data.bones[0]).head_local
    s = head_tail_z / (z1 - z0)
    M = Matrix.Translation((0, 0, 0)) @ Matrix.Diagonal((s, s, s, 1.0)) @ Matrix.Translation((-pel.x, -pel.y, -z0))
    for o in roots:
        o.matrix_world = M @ o.matrix_world
    bpy.context.view_layer.update()


def _connect_tails(arm):
    """glTF-imported bones have token lengths (a skin stores joints, not tails): point every bone
    that has one main child (not a twist / ik / end helper) at that child's head, so IK chains
    have their real lengths. Heads (the joints) do not move."""
    import bpy
    bpy.context.view_layer.objects.active = arm
    arm.select_set(True)
    bpy.ops.object.mode_set(mode='EDIT')
    n = 0
    for eb in arm.data.edit_bones:
        kids = [c for c in eb.children if not any(t in c.name for t in ('twist', 'ik_', 'end', 'metacarpal'))]
        if len(kids) == 1 or (kids and eb.name.startswith(('spine', 'neck'))):
            k = kids[0]
            if (k.head - eb.head).length > 1e-4:
                eb.tail = k.head.copy()
                n += 1
    bpy.ops.object.mode_set(mode='OBJECT')
    return n


def _turn(ob_list, yaw_deg):
    import bpy
    from mathutils import Matrix
    R = Matrix.Rotation(math.radians(yaw_deg), 4, 'Z')
    for o in ob_list:
        o.matrix_world = R @ o.matrix_world
    bpy.context.view_layer.update()


def _face_axis(arm, pb, world_dir):
    """The damped-track axis of a bone that points closest to world_dir in the rest pose."""
    from mathutils import Vector
    m = (arm.matrix_world @ pb.bone.matrix_local).to_3x3().normalized()
    best = None
    for name, v in (('TRACK_X', (1, 0, 0)), ('TRACK_NEGATIVE_X', (-1, 0, 0)), ('TRACK_Y', (0, 1, 0)),
                    ('TRACK_NEGATIVE_Y', (0, -1, 0)), ('TRACK_Z', (0, 0, 1)), ('TRACK_NEGATIVE_Z', (0, 0, -1))):
        d = (m @ Vector(v)).normalized().dot(Vector(world_dir).normalized())
        if best is None or d > best[0]:
            best = (d, name)
    return best[1]


def _arm_extreme(ob, side):
    co = np.array([(ob.matrix_world @ v.co)[:] for v in ob.data.vertices])
    i = np.argmax(co[:, 0]) if side > 0 else np.argmin(co[:, 0])
    return co[i]


def pose_figure(target, cfg, intent_path, log):
    """target: the static mesh object. Returns the posed (applied) mesh object."""
    import bpy
    from mathutils import Vector
    from . import ingest
    src_path = _resolve(cfg['source'], intent_path)
    pose_path = _resolve(cfg['pose'], intent_path)
    with open(pose_path, encoding='utf-8') as f:
        pose = json.load(f)
    H = float(pose.get('height_m', 1.66))
    plain, _, _ = ingest.decode_if_needed(src_path)
    before = set(bpy.data.objects)
    bpy.ops.import_scene.gltf(filepath=plain)
    new = [o for o in bpy.data.objects if o not in before]
    arm = next(o for o in new if o.type == 'ARMATURE')
    skinned = [o for o in new if o.type == 'MESH']
    for o in new:
        o.select_set(False)
    # remove the source's empties etc., keep armature and its meshes
    # turn both figures to face -Y, bring them to the same height, feet at 0
    roots = [o for o in new if o.parent is None]
    _turn(roots, float(cfg.get('source_yaw', 0.0)))
    _turn([target], float(cfg.get('target_yaw', 0.0)))
    _fit([target], H)
    if cfg.get('weights', 'transfer') == 'auto':
        # the skeleton is fitted by its OWN bones (a glTF skin's mesh need not share its scale):
        # feet on 0, the head bone's tail at crown_frac * H, centred on the pelvis
        names = {o.name for o in skinned}
        for o in skinned:
            bpy.data.objects.remove(o, do_unlink=True)
        skinned = []
        roots = [o for o in bpy.context.scene.objects if o.parent is None and o is not target and o.name not in names]
        _fit_skeleton(arm, roots, H * float(cfg.get('crown_frac', 0.95)))
        log.append('skeleton: %d bone tails set to their child joints' % _connect_tails(arm))
    else:
        _fit(roots, H)
    bpy.context.view_layer.update()
    if cfg.get('transfer', True):
        src = max(skinned, key=lambda o: len(o.data.vertices)) if skinned else None
        # turn the source's arms to the target's arm angle, so weights land on the right parts
        bpy.context.view_layer.objects.active = arm
        arm.select_set(True)
        bpy.ops.object.mode_set(mode='POSE')
        for side, ua, hand in ((1, 'upperarm_l', 'hand_l'), (-1, 'upperarm_r', 'hand_r')):
            pb = arm.pose.bones.get(ua)
            hb = arm.pose.bones.get(hand)
            if pb is None or hb is None:
                continue
            sh = arm.matrix_world @ pb.head
            cur = (arm.matrix_world @ hb.head) - sh
            tgt = Vector(_arm_extreme(target, side if pose.get('left_is_plus_x', True) else -side)) - sh
            tgt = tgt.normalized() * cur.length
            q = cur.rotation_difference(tgt)
            mw = arm.matrix_world.to_3x3()
            rest = (mw @ pb.bone.matrix_local.to_3x3())
            local = rest.inverted() @ q.to_matrix() @ rest
            pb.rotation_mode = 'QUATERNION'
            pb.rotation_quaternion = local.to_quaternion() @ pb.rotation_quaternion
            log.append('arm %s turned %.1f deg to the target' % (ua, math.degrees(cur.angle(tgt))))
        bpy.context.view_layer.update()
        bpy.ops.object.mode_set(mode='OBJECT')
        mode = cfg.get('weights', 'transfer')
        if mode != 'auto':
            # copy weights from the (deformed) source, nearest surface, interpolated
            for g in src.vertex_groups:
                if target.vertex_groups.get(g.name) is None:
                    target.vertex_groups.new(name=g.name)
            dt = target.modifiers.new('dt', 'DATA_TRANSFER')
            dt.object = src
            dt.use_vert_data = True
            dt.data_types_verts = {'VGROUP_WEIGHTS'}
            dt.vert_mapping = 'POLYINTERP_NEAREST'
            dt.layers_vgroup_select_src = 'ALL'
            dt.layers_vgroup_select_dst = 'NAME'
            with bpy.context.temp_override(object=target, active_object=target, selected_objects=[target]):
                bpy.ops.object.modifier_apply(modifier='dt')
        # make the matched pose the rest pose
        for o in bpy.context.scene.objects:
            o.select_set(False)
        arm.select_set(True)
        bpy.context.view_layer.objects.active = arm
        bpy.ops.object.mode_set(mode='POSE')
        bpy.ops.pose.select_all(action='SELECT')
        bpy.ops.pose.armature_apply(selected=False)
        bpy.ops.object.mode_set(mode='OBJECT')
        for o in skinned:
            bpy.data.objects.remove(o, do_unlink=True)
        if mode == 'auto':
            # Blender's heat weights from the fitted skeleton (deform bones only)
            target.select_set(True)
            arm.select_set(True)
            bpy.context.view_layer.objects.active = arm
            bpy.ops.object.parent_set(type='ARMATURE_AUTO')
            mw = target.matrix_world.copy()
            target.parent = None
            target.matrix_world = mw
            for m in list(target.modifiers):
                target.modifiers.remove(m)
            empty_groups = [g.name for g in target.vertex_groups]
            log.append('weights: automatic (heat) from the fitted rig, %d groups' % len(empty_groups))
        else:
            log.append('weights: %d groups transferred' % len(target.vertex_groups))
    am = target.modifiers.new('arm', 'ARMATURE')
    am.object = arm
    # solve the pose: IK targets, look-at, extra local rotations (degrees, bone XYZ euler)
    empties = []

    def empty(name, p):
        e = bpy.data.objects.new(name, None)
        bpy.context.scene.collection.objects.link(e)
        e.location = Vector(p)
        empties.append(e)
        return e
    bpy.context.view_layer.objects.active = arm
    bpy.ops.object.mode_set(mode='POSE')
    for bone, rot in pose.get('rotate', {}).items():
        pb = arm.pose.bones.get(bone)
        if pb is not None:
            pb.rotation_mode = 'XYZ'
            pb.rotation_euler = tuple(math.radians(a) for a in rot)
    for ik in pose.get('ik', []):
        pb = arm.pose.bones[ik['bone']]
        c = pb.constraints.new('IK')
        c.target = empty('ik_' + ik['bone'], ik['target'])
        c.chain_count = ik.get('chain', 2)
        c.use_tail = bool(ik.get('use_tail', True))
        if 'pole' in ik:
            c.pole_target = empty('pole_' + ik['bone'], ik['pole'])
            c.pole_angle = math.radians(ik.get('pole_angle', -90))
    for lk in pose.get('look', []):
        pb = arm.pose.bones[lk['bone']]
        c = pb.constraints.new('DAMPED_TRACK')
        c.target = empty('look_' + lk['bone'], lk['target'])
        ax = lk.get('axis', 'auto')
        c.track_axis = _face_axis(arm, pb, (0, -1, 0)) if ax == 'auto' else ax
        c.influence = lk.get('influence', 1.0)
    bpy.context.view_layer.update()
    bpy.ops.pose.select_all(action='SELECT')
    bpy.ops.pose.visual_transform_apply()
    bpy.context.view_layer.update()
    for ik in pose.get('ik', []):
        pb = arm.pose.bones[ik['bone']]
        w = arm.matrix_world @ (pb.tail if ik.get('use_tail', True) else pb.head)
        g = target.vertex_groups.get(ik['bone'])
        log.append('ik %s: tail at (%.2f, %.2f, %.2f) for target %s; group %s' % (
            ik['bone'], w.x, w.y, w.z, ik['target'], 'present' if g else 'MISSING'))
    for pb in arm.pose.bones:
        for c in list(pb.constraints):
            pb.constraints.remove(c)
    bpy.ops.object.mode_set(mode='OBJECT')
    solved = {}
    for pb in arm.pose.bones:
        q = pb.matrix_basis.to_quaternion()
        if abs(q.angle) > math.radians(0.5):
            solved[pb.name] = [round(q.x, 5), round(q.y, 5), round(q.z, 5), round(q.w, 5)]
    pose['solved'] = {'about': 'bone-local rotations [x, y, z, w] (Blender pose basis) after the IK solve, on the rest pose matched to this model; written by cozykit.prep', 'bones': solved}
    try:
        with open(pose_path, 'w', encoding='utf-8') as f:
            json.dump(pose, f, indent=1, ensure_ascii=False)
            f.write('\n')
    except OSError:
        pass
    # apply the deformation to a static mesh
    dg = bpy.context.evaluated_depsgraph_get()
    me = bpy.data.meshes.new_from_object(target.evaluated_get(dg))
    old = target.data
    target.modifiers.clear()
    target.data = me
    for g in list(target.vertex_groups):
        target.vertex_groups.remove(g)
    bpy.data.meshes.remove(old)
    for e in empties:
        bpy.data.objects.remove(e, do_unlink=True)
    for o in [o for o in bpy.data.objects if o.type in ('ARMATURE', 'EMPTY') or (o.type == 'MESH' and o is not target)]:
        bpy.data.objects.remove(o, do_unlink=True)
    log.append('posed with %d bones moved' % len(solved))
    return target


def before_flatten(cfg, intent_path, log):
    """Hook: called by ingest right after the import (scene holds only the imported model)."""
    import bpy
    if 'rig' not in cfg:
        return
    meshes = [o for o in bpy.context.scene.objects if o.type == 'MESH']
    if len(meshes) > 1:
        from . import ingest
        ingest._flatten('__prep_target')
        meshes = [o for o in bpy.context.scene.objects if o.type == 'MESH']
    target = meshes[0]
    for o in list(bpy.context.scene.objects):
        if o is not target:
            bpy.data.objects.remove(o, do_unlink=True)
    from . import geo
    geo.apply(target)
    if cfg.get('weld'):                     # weld before skinning: split seams would tear when posed
        after_orient(target, {'weld': cfg['weld']}, log)
    pose_figure(target, cfg['rig'], intent_path, log)


def after_orient(ob, cfg, log):
    """Hook: called by ingest after flatten + yaw (before decimation, scale and materials)."""
    if cfg.get('weld'):
        import bmesh
        bm = bmesh.new()
        bm.from_mesh(ob.data)
        n0 = len(bm.verts)
        bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=float(cfg['weld']))
        bm.to_mesh(ob.data)
        bm.free()
        log.append('weld: %d -> %d verts' % (n0, len(ob.data.vertices)))
    if cfg.get('stretch'):
        from . import geo
        geo.move(ob, scale=tuple(float(v) for v in cfg['stretch']))
        log.append('stretch: %s' % (cfg['stretch'],))
    if cfg.get('keep'):
        log.append('keep: removed %d verts outside the box' % keep(ob, cfg['keep']))
    if cfg.get('cut'):
        log.append('cut: removed %d faces' % cut(ob, cfg['cut']))
    if cfg.get('grade'):
        log.append('grade: %d base-colour images' % grade(ob, cfg['grade']))
