"""Posing a generated 80-joint rig (UE5 mannequin names) from a pose file of format `sunturn-pose/1`.

The format is that of `pipeline/assets/chr/poses/*.json` (cozykit.prep.pose_figure): figure metres,
front -Y, her left +X, origin between the feet, `ik`, `look`, `rotate` (bone-local XYZ degrees).
This module reads those keys and adds a few optional ones, ignored by readers that do not know them
(documented in README.md):

  "pelvis":   {"offset": [x, y, z], "turn": [rx, ry, rz]}   move / turn the pelvis (figure axes, degrees)
  "turn":     [["spine_03", [rx, ry, rz]], ...]             turn a bone about its own joint, in FIGURE
                                                             axes (X her left, Y her back, Z up),
                                                             extrinsic X then Y then Z, in list order
  "ik":       entries may name the chain end ("hand_l", "foot_r"); the target is the wrist / ankle;
              "pole" is a point the elbow / knee should point at (the pole angle is solved, not given)
  "after":    [["hand_r", [rx, ry, rz]], ...]               turns applied after the IK (wrists, feet)
  "flat_feet": true                                          feet keep their rest orientation (on the
                                                             ground) after the leg IK, before "after"
  "ground":   "auto" | {"lift": 0.6}                         put the lowest point on the ground, or
                                                             that many metres above it (a jump)
  "props":    [{"kind": "pole", "hands": ["hand_r", "hand_l"], "length": 2.4, "head_beyond": 0.8}]
              [{"kind": "match", "hand": "hand_r"}]
  "set":      [{"kind": "step", "size": [w, d, h], "at": [x, y, z]},
               {"kind": "tortoise", "at": [x, y], "yaw": deg}]
  "view":     {"yaw": deg}                                   the turn for its lit picture

Angles: a positive rx tips the top of a bone forward (towards -Y): a bow; a positive ry tips it
towards her right (-X)... use the sign that reads in the picture; every pose is checked by eye.
"""
import json
import math
import os

import bpy
import numpy as np
from mathutils import Matrix, Vector

from . import common

SIDES = {'hand_l': ('upperarm_l', 'lowerarm_l'), 'hand_r': ('upperarm_r', 'lowerarm_r'),
         'foot_l': ('thigh_l', 'calf_l'), 'foot_r': ('thigh_r', 'calf_r')}


def load(path):
    with open(path, encoding='utf-8') as f:
        p = json.load(f)
    if p.get('format') != 'sunturn-pose/1':
        raise ValueError('%s: not a sunturn-pose/1 file' % path)
    return p


def load_all(folder=None):
    folder = folder or common.POSES_DIR
    out = []
    for n in sorted(os.listdir(folder)):
        if n.endswith('.json'):
            out.append(load(os.path.join(folder, n)))
    return out


def _update():
    bpy.context.view_layer.update()


def prepare(F):
    """Give every bone with one main child its real length (glTF bones have token lengths), so
    two-bone IK chains end at the wrist / ankle. Joints (heads) do not move: the skin is unchanged."""
    arm = F.arm
    for o in bpy.context.view_layer.objects:
        o.select_set(False)
    bpy.context.view_layer.objects.active = arm
    arm.select_set(True)
    bpy.ops.object.mode_set(mode='EDIT')
    n = 0
    for eb in arm.data.edit_bones:
        kids = [c for c in eb.children if not any(t in c.name for t in ('twist', 'ik_', 'end'))]
        if eb.name.startswith(('hand_', 'foot_')):
            continue
        if len(kids) == 1:
            k = kids[0]
            if (k.head - eb.head).length > 1e-4:
                eb.tail = k.head.copy()
                n += 1
    bpy.ops.object.mode_set(mode='OBJECT')
    arm.select_set(False)
    _update()
    return n


def reset(F):
    for pb in F.arm.pose.bones:
        pb.matrix_basis = Matrix.Identity(4)
    for c in [c for pb in F.arm.pose.bones for c in pb.constraints]:
        pass
    _update()


def _A(F):
    return F.arm.matrix_world


def _to_arm_point(F, p):
    return _A(F).inverted() @ Vector(p)


def _rot_world(rot_deg):
    rx, ry, rz = (math.radians(a) for a in rot_deg)
    return (Matrix.Rotation(rz, 3, 'Z') @ Matrix.Rotation(ry, 3, 'Y') @ Matrix.Rotation(rx, 3, 'X'))


def _rot_arm(F, rot_deg):
    A = _A(F).to_3x3().normalized()
    return (A.inverted() @ _rot_world(rot_deg) @ A).to_4x4()


def turn(F, bone, rot_deg):
    pb = F.arm.pose.bones.get(bone)
    if pb is None:
        return False
    h = pb.head.copy()
    pb.matrix = Matrix.Translation(h) @ _rot_arm(F, rot_deg) @ Matrix.Translation(-h) @ pb.matrix
    _update()
    return True


def move(F, bone, offset):
    pb = F.arm.pose.bones.get(bone)
    if pb is None:
        return False
    d = _A(F).inverted().to_3x3() @ Vector(offset)
    pb.matrix = Matrix.Translation(d) @ pb.matrix
    _update()
    return True


def head_world(F, bone):
    pb = F.arm.pose.bones[bone]
    return np.array(_A(F) @ pb.head)


def grip_world(F, hand):
    """The middle of the palm: between the wrist and the knuckle of the middle finger."""
    s = hand[-1]
    w = head_world(F, hand)
    k = F.arm.pose.bones.get('middle_01_' + s)
    if k is None:
        return w
    return (w + np.array(_A(F) @ k.head)) / 2


def _solve_ik(F, end, target, pole, log):
    upper, lower = SIDES[end]
    arm = F.arm
    pb = arm.pose.bones[lower]
    tgt = bpy.data.objects.new('ik_t_' + end, None)
    bpy.context.scene.collection.objects.link(tgt)
    tgt.location = Vector(target)
    objs = [tgt]
    c = pb.constraints.new('IK')
    c.target = tgt
    c.chain_count = 2
    c.use_tail = True
    c.use_stretch = False
    best = None
    if pole is not None:
        pt = bpy.data.objects.new('ik_p_' + end, None)
        bpy.context.scene.collection.objects.link(pt)
        pt.location = Vector(pole)
        objs.append(pt)
        c.pole_target = pt
        # the pole angle depends on the bone rolls of this rig: solve it, keep the angle whose
        # mid joint points closest to the pole
        root = Vector(head_world(F, upper))
        for a in list(range(-180, 180, 15)):
            c.pole_angle = math.radians(a)
            _update()
            mid = _A(F) @ arm.pose.bones[lower].head
            axis = (Vector(target) - root).normalized()
            v = mid - root
            v = (v - axis * v.dot(axis))
            w = Vector(pole) - root
            w = (w - axis * w.dot(axis))
            score = v.normalized().dot(w.normalized()) if v.length > 1e-6 and w.length > 1e-6 else -2
            if best is None or score > best[0]:
                best = (score, a)
        for a in (best[1] - 10, best[1] - 5, best[1] + 5, best[1] + 10):
            c.pole_angle = math.radians(a)
            _update()
            mid = _A(F) @ arm.pose.bones[lower].head
            axis = (Vector(target) - root).normalized()
            v = mid - root
            v = (v - axis * v.dot(axis))
            w = Vector(pole) - root
            w = (w - axis * w.dot(axis))
            score = v.normalized().dot(w.normalized()) if v.length > 1e-6 and w.length > 1e-6 else -2
            if score > best[0]:
                best = (score, a)
        c.pole_angle = math.radians(best[1])
    _update()
    mats = [(n, arm.pose.bones[n].matrix.copy()) for n in (upper, lower)]
    pb.constraints.remove(c)
    for o in objs:
        bpy.data.objects.remove(o, do_unlink=True)
    _update()
    for n, m in mats:
        arm.pose.bones[n].matrix = m
        _update()
    got = head_world(F, end)
    err = float(np.linalg.norm(got - np.array(target)))
    log.append('ik %s: off its target by %.1f cm%s' % (end, err * 100, '' if best is None else ', pole angle %d' % best[1]))
    return err


def _flat_foot(F, foot):
    """Give the foot its rest orientation back (sole on the ground) at its posed position."""
    pb = F.arm.pose.bones.get(foot)
    if pb is None:
        return
    h = pb.head.copy()
    rest = pb.bone.matrix_local.to_3x3().to_4x4()
    pb.matrix = Matrix.Translation(h) @ rest
    _update()


def apply(F, pose, log):
    """Pose the figure's armature (the figure at yaw 0). Returns {'ground_shift': z, 'grips': {...}}.
    A pose that sits on a step ("set": step "under": "pelvis") is solved twice: the pelvis is moved
    so that the seat rests on the step while the feet stay on the ground."""
    seat = next((s for s in pose.get('set', []) if s.get('kind') == 'step' and s.get('under') == 'pelvis'), None)
    if seat is None:
        return _apply(F, pose, log)
    from . import stage
    p2 = json.loads(json.dumps(pose))
    for it in range(3):
        sub = []
        res = _apply(F, p2, sub)
        p = head_world(F, 'pelvis')
        co = stage.world_points(F.meshes)
        m = (np.abs(co[:, 0] - p[0]) < 0.15) & (np.abs(co[:, 1] - p[1]) < 0.12) & (co[:, 2] < p[2])
        top = float(co[m, 2].min()) if m.any() else 0.0
        h = float(seat['size'][2]) * F.height / float(pose.get('height_m', F.height))
        dz = h - top
        if abs(dz) < 0.005:
            break
        off = p2.setdefault('pelvis', {}).setdefault('offset', [0, 0, 0])
        off[2] = float(off[2]) + dz * float(pose.get('height_m', F.height)) / F.height
    log.extend(sub)
    log.append('seat: pelvis offset solved to %.3f m so the seat rests on the %.2f m step (%d passes)' % (
        p2['pelvis']['offset'][2], h, it + 1))
    res['seat_top'] = h
    return res


def _apply(F, pose, log):
    from . import stage
    stage.set_yaw(F, 0)
    reset(F)
    H = F.height
    k = H / float(pose.get('height_m', H))                 # poses scale with the figure's height
    sc = lambda v: [float(a) * k for a in v]
    pel = pose.get('pelvis', {})
    if 'offset' in pel:
        move(F, 'pelvis', sc(pel['offset']))
    if 'turn' in pel:
        turn(F, 'pelvis', pel['turn'])
    for bone, rot in pose.get('rotate', {}).items():          # the format's bone-local euler
        pb = F.arm.pose.bones.get(bone)
        if pb is not None:
            pb.rotation_mode = 'XYZ'
            pb.rotation_euler = tuple(math.radians(a) for a in rot)
            _update()
    for bone, rot in pose.get('turn', []):
        if not turn(F, bone, rot):
            log.append('turn: no bone %s' % bone)
    errs = {}
    for ik in pose.get('ik', []):
        end = ik['bone']
        if end not in SIDES:
            log.append('ik: %s is not a hand or foot of this rig; skipped' % end)
            continue
        errs[end] = _solve_ik(F, end, sc(ik['target']), sc(ik['pole']) if 'pole' in ik else None, log)
    if pose.get('flat_feet'):
        for ik in pose.get('ik', []):
            if ik['bone'].startswith('foot_'):
                _flat_foot(F, ik['bone'])
    for bone, rot in pose.get('after', []):
        turn(F, bone, rot)
    for lk in pose.get('look', []):
        _look(F, lk['bone'], sc(lk['target']), lk.get('influence', 1.0))
    _update()
    # on the ground
    co = stage.world_points(F.meshes)
    g = pose.get('ground', 'auto')
    lift = float(g.get('lift', 0.0)) * k if isinstance(g, dict) else 0.0
    shift = lift - float(co[:, 2].min())
    F.turn.location.z = shift
    _update()
    log.append('pose %s: lowest point moved %.1f cm to %s' % (pose.get('id'), shift * 100,
                                                                'the ground' if not lift else '%.2f m up' % lift))
    grips = {h: grip_world(F, h) for h in ('hand_l', 'hand_r')}
    return {'ground_shift': shift, 'ik_error': errs, 'grips': grips}


def _look(F, bone, target, influence):
    """Turn a bone (neck / head) so that its face direction (rest -Y) points at the target."""
    pb = F.arm.pose.bones.get(bone)
    if pb is None:
        return
    h = _A(F) @ pb.head
    cur = (_A(F).to_3x3() @ pb.matrix.to_3x3() @ pb.bone.matrix_local.to_3x3().inverted() @ (
        _A(F).to_3x3().inverted() @ Vector((0, -1, 0)))).normalized()
    want = (Vector(target) - h).normalized()
    q = cur.rotation_difference(want)
    q = Matrix.Identity(3).to_quaternion().slerp(q, influence)
    e = q.to_euler('XYZ')
    turn(F, bone, [math.degrees(e.x), math.degrees(e.y), math.degrees(e.z)])


def unpose(F):
    reset(F)
    F.turn.location.z = 0
    _update()


def _keep_with(F, objs):
    """Parent objects to the figure's turntable, keeping where they are now."""
    _update()
    for o in objs:
        mw = o.matrix_world.copy()
        o.parent = F.turn
        o.matrix_parent_inverse = F.turn.matrix_world.inverted()
        o.matrix_world = mw
    _update()


def build_props(F, pose, res, log, lit=True):
    """Poles, matches, steps and the tortoise named by the pose. Returns a dict of what it made:
    {'objects': [...], 'lights': [...], 'flames': [world points], 'step': obj or None, 'tortoise': [...]}"""
    from . import stage
    out = {'objects': [], 'lights': [], 'flames': [], 'step': None, 'tortoise': [], 'markers': {}}
    k = F.height / float(pose.get('height_m', F.height))
    for pr in pose.get('props', []):
        if pr['kind'] == 'pole':
            a = Vector(grip_world(F, pr['through']))
            if 'toward' in pr:
                d = (Vector(grip_world(F, pr['toward'])) - a).normalized()
            else:
                d = (a - Vector(grip_world(F, pr['away_from']))).normalized()
            objs = stage.pole(a - d * 0.01, a, length=float(pr.get('length', 2.4)), head_beyond=float(pr.get('head_beyond', 0.8)))
            out['objects'] += objs
            log.append('prop pole %.1f m through %s' % (float(pr.get('length', 2.4)), pr['through']))
        elif pr['kind'] == 'match':
            s = pr.get('hand', 'hand_r')[-1]
            pts = [head_world(F, n) for n in ('thumb_03_' + s, 'index_03_' + s) if n in F.arm.pose.bones]
            base = Vector(np.mean(pts, 0) if pts else grip_world(F, pr.get('hand', 'hand_r')))
            # held between thumb and forefinger, standing up out of the fist: the stick starts at the
            # top of the hand's skin there, so the hand never swallows the flame
            co = stage.world_points(F.meshes)
            near = co[np.linalg.norm(co[:, :2] - np.array(base[:2]), axis=1) < 0.025]
            near = near[np.abs(near[:, 2] - base.z) < 0.08]
            if len(near):
                base.z = max(base.z, float(near[:, 2].max()) - 0.012)
            log.append('prop match: base at (%.2f, %.2f, %.2f)' % tuple(base))
            objs, lights, flame = stage.match(base, lit=lit)
            out['objects'] += objs
            out['lights'] += lights
            out['flames'].append(np.array(flame))
            out['markers']['match'] = _marker(F, 'mk_match', flame)
    for st in pose.get('set', []):
        if st['kind'] == 'step':
            w, d, h = (float(v) * k for v in st['size'])
            if st.get('under') == 'pelvis':
                p = head_world(F, 'pelvis')
                at = (0.0, float(p[1]) + d * 0.3, h / 2)
            else:
                at = tuple(st['at'])
            o = stage.step_block((w, d, h), at)
            _update()
            out['objects'].append(o)
            out['step'] = o
        elif st['kind'] == 'tortoise':
            x, y = (float(v) * k for v in st['at'][:2])
            pair, flame, objs = stage.tortoise_with_lantern(loc=(x, y, 0.0), yaw_deg=float(st.get('yaw', 0)), lit=lit)
            out['tortoise'] = [pair] + objs
            out['flames'].append(flame)
            _keep_with(F, [pair])
            out['markers']['lantern'] = _marker(F, 'mk_lantern', flame)
    _keep_with(F, [o for o in out['objects'] if o.parent is None] + [l for l in out['lights'] if l.parent is None])
    return out


def _marker(F, name, p):
    e = bpy.data.objects.new(name, None)
    bpy.context.scene.collection.objects.link(e)
    e.location = Vector(p)
    _keep_with(F, [e])
    return e


def marker_world(m):
    return np.array(m.matrix_world.translation)


def clear_props(made):
    for m in made.get('markers', {}).values():
        try:
            bpy.data.objects.remove(m, do_unlink=True)
        except ReferenceError:
            pass
    for key in ('objects', 'lights', 'tortoise'):
        for o in made.get(key, []):
            try:
                for c in list(o.children_recursive):
                    bpy.data.objects.remove(c, do_unlink=True)
                bpy.data.objects.remove(o, do_unlink=True)
            except ReferenceError:
                pass
