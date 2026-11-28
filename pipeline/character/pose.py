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
  "hands":    {"hand_r": {"palm": [x, y, z], "fingers": [x, y, z]}}   after the IK: turn the hand so that
                                                             its palm faces / its fingers point along
                                                             these FIGURE directions (either or both)
  "fingers":  {"l": {...}, "r": {...}, "both": {...}}        finger joints, anatomical, solved per rig:
              "spread": [index, middle, ring, pinky]         degrees about the palm normal, + = towards
                                                             the little finger (a fan is -12, -4, 4, 12)
              "curl":   [j1, j2, j3] or {"index": [...]}     flexion of a finger's three joints
              "thumb":  {"spread": deg, "oppose": deg, "curl": [j2, j3]}
  "use":      "strip" (default) | "cover" | "hand"           which sheet reads the file: the board's pose
                                                             strip takes only "strip" poses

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


def load_all(folder=None, use='strip'):
    """The pose files of a folder, by name. `use` picks a sheet: 'strip' (the board's pose strip: files
    with no "use" key or "use": "strip"), 'cover', 'hand'; None returns every file."""
    folder = folder or common.POSES_DIR
    out = []
    for n in sorted(os.listdir(folder)):
        if n.endswith('.json'):
            p = load(os.path.join(folder, n))
            if use is None or p.get('use', 'strip') == use:
                out.append(p)
    return out


def find(pose_id, folder=None):
    """One pose by id, whatever sheet it is for; the package's own folder is the fallback when a
    caller's folder (--poses) does not hold it. None when it is nowhere."""
    for f in ([folder] if folder else []) + [common.POSES_DIR]:
        for p in load_all(f, use=None):
            if p.get('id') == pose_id:
                return p
    return None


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
    F.turn.location.z = 0.0          # IK targets are figure metres: never solve on a figure still lifted by an earlier pose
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
    for hand, want in pose.get('hands', {}).items():
        if not orient_hand(F, hand, want.get('palm'), want.get('fingers')):
            log.append('hands: %s could not be turned (no such hand on this rig)' % hand)
    if pose.get('fingers'):
        set_fingers(F, pose['fingers'], log)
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


# ---------------------------------------------------------------------------------------------
# hands: where the palm faces, where the fingers point, how the fingers bend. Everything is found
# from the rig's own joints, so it holds on any 80-joint export whatever its bone rolls are.
# ---------------------------------------------------------------------------------------------

FINGERS = ('index', 'middle', 'ring', 'pinky')


def _unit(v):
    v = Vector(v)
    return v.normalized() if v.length > 1e-9 else v


def hand_axes(F, side, posed=True):
    """(wrist, fingers, ulnar, palm) of a hand: the wrist joint; the unit direction wrist -> middle
    knuckle; the unit direction index knuckle -> little-finger knuckle (squared to the first); the
    unit normal out of the PALM. In the world as posed now (posed=True) or in the armature at rest.
    None when the rig has no such joints."""
    arm = F.arm
    names = ['hand_' + side, 'middle_01_' + side, 'index_01_' + side, 'pinky_01_' + side]
    if arm is None or any(n not in arm.pose.bones for n in names):
        return None
    if posed:
        A = arm.matrix_world
        w, km, ki, kp = (A @ arm.pose.bones[n].head for n in names)
    else:
        w, km, ki, kp = (arm.data.bones[n].head_local.copy() for n in names)
    f = _unit(km - w)
    u = (kp - ki)
    u = _unit(u - f * u.dot(f))
    n = u.cross(f) if side == 'l' else -(u.cross(f))
    return w, f, u, _unit(n)


def turn_matrix(F, bone, R_world):
    """Turn a bone about its own joint by a world rotation (3x3)."""
    pb = F.arm.pose.bones.get(bone)
    if pb is None:
        return False
    A = _A(F).to_3x3().normalized()
    h = pb.head.copy()
    pb.matrix = Matrix.Translation(h) @ (A.inverted() @ R_world @ A).to_4x4() @ Matrix.Translation(-h) @ pb.matrix
    _update()
    return True


def orient_hand(F, hand, palm=None, fingers=None):
    """Turn a hand about its wrist so that its palm faces `palm` and / or its fingers point along
    `fingers` (world directions; with both, the fingers win and the palm is squared to them)."""
    ax = hand_axes(F, hand[-1])
    if ax is None or (palm is None and fingers is None):
        return False
    _, f, _, n = ax
    if fingers is not None and palm is not None:
        ft = _unit(fingers)
        nt = Vector(palm)
        nt = _unit(nt - ft * nt.dot(ft))
        cur = Matrix((f, n, f.cross(n))).transposed()
        tgt = Matrix((ft, nt, ft.cross(nt))).transposed()
        R = tgt @ cur.inverted()
    elif fingers is not None:
        R = f.rotation_difference(_unit(fingers)).to_matrix()
    else:
        R = n.rotation_difference(_unit(palm)).to_matrix()
    return turn_matrix(F, hand, R)


def _local_axis_rot(arm, bone, axis_rest, deg):
    """The quaternion, in the bone's own rest frame, of a turn of `deg` about an armature-space axis."""
    b = arm.data.bones[bone]
    ax = b.matrix_local.to_3x3().inverted() @ Vector(axis_rest)
    return Matrix.Rotation(math.radians(deg), 3, ax.normalized()).to_quaternion()


def _finger_dir(arm, name):
    b = arm.data.bones.get(name)
    kids = [c for c in b.children] if b is not None else []
    if b is None or not kids:
        return None
    return _unit(kids[0].head_local - b.head_local)


def set_fingers(F, spec, log=None):
    """Bend and spread the fingers (the "fingers" key of a pose file). Every joint is turned in its
    own bone frame about an axis found from the hand's joints at rest: flexion about the line of the
    knuckles (towards the palm), spreading about the palm's normal (+ towards the little finger); the
    thumb is spread away from the index, opposed about the hand's long axis, and curled across the
    palm. Returns the number of joints turned."""
    arm = F.arm
    n_done = 0
    for side in ('l', 'r'):
        want = dict(spec.get('both', {}))
        want.update(spec.get(side, {}))
        if not want:
            continue
        ax = hand_axes(F, side, posed=False)
        if ax is None:
            if log is not None:
                log.append('fingers: no finger joints on side %s of this rig' % side)
            continue
        _, f, u, n = ax
        spread = want.get('spread')
        curl = want.get('curl')
        for i, g in enumerate(FINGERS):
            c = curl.get(g, curl.get('all')) if isinstance(curl, dict) else curl
            for j in (1, 2, 3):
                name = '%s_%02d_%s' % (g, j, side)
                pb = arm.pose.bones.get(name)
                if pb is None:
                    continue
                d = _finger_dir(arm, name)
                d = f if d is None else d
                q = Matrix.Identity(3).to_quaternion()
                if c is not None and j - 1 < len(c) and c[j - 1]:
                    a = u if u.cross(d).dot(n) > 0 else -u
                    q = _local_axis_rot(arm, name, a, float(c[j - 1])) @ q
                if j == 1 and spread is not None and spread[i]:
                    b = n if n.cross(d).dot(u) > 0 else -n
                    q = _local_axis_rot(arm, name, b, float(spread[i])) @ q
                pb.rotation_mode = 'QUATERNION'
                pb.rotation_quaternion = q
                n_done += 1
        th = want.get('thumb')
        if th:
            n1, n2, n3 = ('thumb_%02d_%s' % (j, side) for j in (1, 2, 3))
            if n1 in arm.pose.bones:
                d = _finger_dir(arm, n1)
                d = f if d is None else d
                q = Matrix.Identity(3).to_quaternion()
                if th.get('spread'):
                    b = n if n.cross(d).dot(-u) > 0 else -n
                    q = _local_axis_rot(arm, n1, b, float(th['spread'])) @ q
                if th.get('oppose'):
                    c = f if f.cross(d).dot(n) > 0 else -f
                    q = _local_axis_rot(arm, n1, c, float(th['oppose'])) @ q
                pb = arm.pose.bones[n1]
                pb.rotation_mode = 'QUATERNION'
                pb.rotation_quaternion = q
                n_done += 1
                tc = th.get('curl') or []
                for name, ang in zip((n2, n3), tc):
                    pb = arm.pose.bones.get(name)
                    dd = _finger_dir(arm, name)
                    dd = d if dd is None else dd
                    if pb is None or not ang:
                        continue
                    at = n - dd * n.dot(dd)
                    at = _unit(at)
                    if at.cross(dd).dot(u) < 0:
                        at = -at
                    pb.rotation_mode = 'QUATERNION'
                    pb.rotation_quaternion = _local_axis_rot(arm, name, at, float(ang))
                    n_done += 1
    _update()
    if log is not None:
        log.append('fingers: %d joints turned' % n_done)
    return n_done


def fingertip(F, finger, side, beyond=0.022):
    """The world position of a fingertip: the last joint plus `beyond` metres (at 1.66 m) along the
    last segment."""
    arm = F.arm
    a = arm.pose.bones.get('%s_02_%s' % (finger, side))
    b = arm.pose.bones.get('%s_03_%s' % (finger, side))
    if a is None or b is None:
        return None
    A = _A(F)
    pa, pb = A @ a.head, A @ b.head
    return np.array(pb + _unit(pb - pa) * beyond * F.height / 1.66)


def solve_arm(F, hand, target, pole, log):
    """Two-bone IK of one arm on the figure as it stands (world metres): the wrist goes to `target`."""
    return _solve_ik(F, hand, [float(v) for v in target], [float(v) for v in pole] if pole is not None else None, log)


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
