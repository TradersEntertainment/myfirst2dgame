"""Joint positions of our skeleton for the six frame poses, in KIT axes (no bpy; pure Python).

KIT AXES (the Blender world the frames are rendered in): 1 unit = 1 metre; +Z up; the figure stands
on the ground plane z = 0 with the point between its feet at the origin; it FACES +X (it runs to the
right of the game camera); its LEFT is +Y (away from the game camera, which sits on -Y looking +Y);
its right is -Y (the side the game camera sees). Scene space of TECH_SPEC (x right, y up, z into the
screen) is kit (x, z, y).

Where the numbers come from:
- REST lengths and landmarks: Sunturn/Content/Sunturn/Data/rigs/lale_draft.json (111 joints, 1.66 m).
  The rig's file axes are scene axes with the figure facing -Z (towards the camera), her left +X;
  converted here as kit = (-z, x, y).
- POSES: a HAND-MEASURED table (POSES below) at 1.66 m, solved on those rest lengths: pelvis position,
  a forward lean of the upper body about the pelvis, a head pitch, two-bone IK for each arm and leg to
  a wrist / ankle target with a pole point for the elbow / knee, a toe pitch, and a swing of the
  braid and of the four coat chains. The studio's pose files (pipeline/character/poses/p*.json) were
  read for the stand, the kneel and the jump (their feet and hand targets were converted to kit axes
  and adapted); they are written for the generator's 80-joint rig with a 2.4 m pole and an overhead
  strike, so the run (a PASSING pose here, not their flight phase) and the strike (a HORIZONTAL sweep
  here, not their overhead blow) are new.
- The draft rig's arms are short (upper arm 0.239 m, forearm 0.209 m) and its shoulder joints sit at
  1.27 m. The table respects them (a wrist that cannot be reached is clamped and reported in
  `report()`); a designer who lengthens the arms should move the hands, not the shoulders.

Usage:
    from kit import joints
    J = joints.pose_joints('kneel')          # {name: (x, y, z)}
    joints.BONES                             # [(parent, child), ...] for drawing a stick figure
    joints.report()                          # the clamp / reach notes of every pose
"""
import json
import math
import os
from pathlib import Path

KIT_DIR = str(Path(__file__).resolve().parent)
REPO = str(Path(KIT_DIR).parents[3])
RIG = os.environ.get('SUNTURN_KIT_RIG') or str(Path(REPO) / 'Sunturn' / 'Content' / 'Sunturn' / 'Data' / 'rigs' / 'lale_draft.json')
HEIGHT = 1.66
HEAD_TOP_ABOVE_HEAD = 0.191           # rig head joint 1.469 m -> crown at 1.66 m
GRIP_BEYOND_WRIST = 0.075             # the palm centre of a closed hand beyond the wrist joint

POSE_NAMES = ('stand', 'run', 'jump', 'strike', 'kneel', 'turn')

# ---------------------------------------------------------------------------------------------
# small vector helpers (tuples)
# ---------------------------------------------------------------------------------------------


def _add(a, b):
    return (a[0] + b[0], a[1] + b[1], a[2] + b[2])


def _sub(a, b):
    return (a[0] - b[0], a[1] - b[1], a[2] - b[2])


def _mul(a, s):
    return (a[0] * s, a[1] * s, a[2] * s)


def _dot(a, b):
    return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]


def _len(a):
    return math.sqrt(_dot(a, a))


def _unit(a):
    n = _len(a)
    return _mul(a, 1.0 / n) if n > 1e-9 else (0.0, 0.0, 0.0)


def _rot_y(v, deg):
    """Rotate about kit +Y (her left axis): a positive angle tips +Z towards +X (a forward bow)."""
    a = math.radians(deg)
    c, s = math.cos(a), math.sin(a)
    return (v[0] * c + v[2] * s, v[1], -v[0] * s + v[2] * c)


def _rot_x(v, deg):
    """Rotate about kit +X (her facing): a positive angle tips -Z towards +Y (her left)."""
    a = math.radians(deg)
    c, s = math.cos(a), math.sin(a)
    return (v[0], v[1] * c - v[2] * s, v[1] * s + v[2] * c)


def _about(p, pivot, fn, deg):
    return _add(pivot, fn(_sub(p, pivot), deg))


# ---------------------------------------------------------------------------------------------
# the rest skeleton
# ---------------------------------------------------------------------------------------------

_REST = None


def rest_joints():
    """{name: (x, y, z)} of all 111 rig joints at rest, kit axes, metres (A-pose)."""
    global _REST
    if _REST is not None:
        return dict(_REST)
    with open(RIG, encoding='utf-8') as f:
        d = json.load(f)
    w = {}
    for j in d['joints']:
        p = j['pos']
        par = j['parent']
        base = w[par] if par else (0.0, 0.0, 0.0)
        w[j['name']] = (base[0] + p[0], base[1] + p[1], base[2] + p[2])
    _REST = {n: (-v[2], v[0], v[1]) for n, v in w.items()}
    return dict(_REST)


UPPER = ('spine_01', 'spine_02', 'spine_03', 'spine_04', 'spine_05', 'neck_01', 'neck_02', 'head',
         'clavicle_l', 'clavicle_r', 'upperarm_l', 'upperarm_r', 'watch')
HEADS = ('braid_01', 'braid_02', 'braid_03', 'braid_04', 'strand_l_01', 'strand_l_02', 'strand_r_01', 'strand_r_02')
PELVIS_RIDERS = ('bag_01', 'bag_02', 'astro_chain', 'astro_disc')
COAT = [('coat_f%s_0%d' % (s, i)) for s in 'lr' for i in range(1, 5)] + [('coat_b%s_0%d' % (s, i)) for s in 'lr' for i in range(1, 5)]

BONES = [
    ('pelvis', 'spine_03'), ('spine_03', 'spine_05'), ('spine_05', 'neck_01'), ('neck_01', 'head'), ('head', 'head_top'),
    ('spine_05', 'clavicle_l'), ('clavicle_l', 'upperarm_l'), ('upperarm_l', 'lowerarm_l'), ('lowerarm_l', 'hand_l'), ('hand_l', 'grip_l'),
    ('spine_05', 'clavicle_r'), ('clavicle_r', 'upperarm_r'), ('upperarm_r', 'lowerarm_r'), ('lowerarm_r', 'hand_r'), ('hand_r', 'grip_r'),
    ('pelvis', 'thigh_l'), ('thigh_l', 'calf_l'), ('calf_l', 'foot_l'), ('foot_l', 'ball_l'), ('ball_l', 'toe_l'),
    ('pelvis', 'thigh_r'), ('thigh_r', 'calf_r'), ('calf_r', 'foot_r'), ('foot_r', 'ball_r'), ('ball_r', 'toe_r'),
    ('head', 'braid_01'), ('braid_01', 'braid_02'), ('braid_02', 'braid_03'), ('braid_03', 'braid_04'),
]

# ---------------------------------------------------------------------------------------------
# the hand-measured pose table (kit axes, metres at 1.66 m, degrees)
#   pelvis: where the pelvis joint goes; lean: forward bow of everything above the pelvis;
#   head: extra forward pitch of the head about neck_01 (negative lifts the chin);
#   ik: chain end -> (wrist/ankle target, pole point the elbow/knee points towards);
#   grip: palm centre of each hand (the wrist is solved GRIP_BEYOND_WRIST behind it, towards the shoulder);
#   toe: pitch of each foot (positive drops the toe); trail: degrees the braid / coat chains swing
#   backwards (positive) about their roots; spread: degrees the coat chains swing outwards (open coat);
#   props: points of the kit's props for this pose.
# ---------------------------------------------------------------------------------------------

POSES = {
    'stand': {
        'about': 'standing at rest, weight even, the pole upright in her right hand, butt on the ground by her right foot',
        'pelvis': (0.0, 0.0, 0.865), 'lean': 3, 'head': 5,
        'ik': {'foot_l': ((-0.03, 0.10, 0.125), (1.0, 0.10, 0.5)), 'foot_r': ((-0.05, -0.10, 0.125), (1.0, -0.10, 0.5)),
               'hand_l': ((0.02, 0.215, 0.84), (-0.6, 0.40, 1.05)), 'hand_r': ((0.075, -0.25, 0.975), (-0.45, -0.45, 1.0))},
        'grip': {'hand_l': (0.035, 0.215, 0.77), 'hand_r': (0.12, -0.265, 0.955)},
        'toe': {'l': 0, 'r': 0}, 'braid_trail': 0, 'coat_trail': 0, 'coat_spread': 0,
        'pole': {'hand': 'hand_r', 'dir': (0.0, 0.0, 1.0), 'grip_at': 'ground'},
    },
    'turn': {
        'about': 'the neutral stand of the turnaround: arms hanging a hand away from the coat, no pole',
        'pelvis': (0.0, 0.0, 0.868), 'lean': 1, 'head': 0,
        'ik': {'foot_l': ((-0.04, 0.10, 0.125), (1.0, 0.10, 0.5)), 'foot_r': ((-0.04, -0.10, 0.125), (1.0, -0.10, 0.5)),
               'hand_l': ((0.0, 0.235, 0.83), (-0.6, 0.45, 1.05)), 'hand_r': ((0.0, -0.235, 0.83), (-0.6, -0.45, 1.05))},
        'grip': {'hand_l': (0.01, 0.24, 0.76), 'hand_r': (0.01, -0.24, 0.76)},
        'toe': {'l': 0, 'r': 0}, 'braid_trail': 0, 'coat_trail': 0, 'coat_spread': 0,
        'props': {},
    },
    'run': {
        'about': 'the PASSING pose of a run to the right: right (near) leg under her, left (far) foot passing high behind '
                 'the right knee, body leaning 12 deg, right arm forward carrying the pole tip-up, left arm back',
        'pelvis': (0.0, 0.0, 0.835), 'lean': 12, 'head': -8,
        'ik': {'foot_r': ((0.03, -0.09, 0.125), (1.0, -0.09, 0.5)), 'foot_l': ((-0.17, 0.09, 0.40), (1.0, 0.10, 0.70)),
               'hand_r': ((0.27, -0.20, 1.02), (-0.30, -0.40, 0.75)), 'hand_l': ((-0.17, 0.20, 0.99), (-0.70, 0.30, 1.05))},
        'grip': {'hand_r': (0.34, -0.20, 1.03), 'hand_l': (-0.14, 0.20, 0.93)},
        'toe': {'l': 55, 'r': 0}, 'braid_trail': 28, 'coat_trail': 22, 'coat_spread': 4,
        'pole': {'hand': 'hand_r', 'dir': (math.cos(math.radians(22)), 0.0, math.sin(math.radians(22))), 'grip_at': 0.55},
    },
    'jump': {
        'about': 'the apex of a jump: knees drawn up and forward, toes down, the pole forward tip-up in the right hand, '
                 'left arm back and up for balance, the coat open, the braid lifting',
        'pelvis': (0.02, 0.0, 1.15), 'lean': 10, 'head': -6,
        'ik': {'foot_l': ((-0.03, 0.10, 0.73), (1.0, 0.10, 1.35)), 'foot_r': ((0.07, -0.10, 0.67), (1.0, -0.10, 1.30)),
               'hand_r': ((0.31, -0.22, 1.43), (-0.10, -0.45, 1.05)), 'hand_l': ((-0.27, 0.30, 1.58), (-0.20, 0.45, 1.15))},
        'grip': {'hand_r': (0.38, -0.22, 1.44), 'hand_l': (-0.31, 0.32, 1.64)},
        'toe': {'l': 30, 'r': 30}, 'braid_trail': 65, 'coat_trail': 25, 'coat_spread': 28,
        'pole': {'hand': 'hand_r', 'dir': (math.cos(math.radians(38)), 0.0, math.sin(math.radians(38))), 'grip_at': 0.50},
    },
    'strike': {
        'about': 'a horizontal sweep of the pole at a lamp: a long lunge, left foot forward, both hands near the butt, '
                 'the pole level at 1.3 m crossing a little towards her left',
        'pelvis': (0.0, 0.0, 0.78), 'lean': 10, 'head': -4,
        'ik': {'foot_l': ((0.34, 0.12, 0.125), (1.0, 0.15, 0.6)), 'foot_r': ((-0.36, -0.12, 0.15), (1.0, -0.12, 0.3)),
               'hand_r': ((0.36, -0.06, 1.25), (0.0, -0.55, 0.95)), 'hand_l': ((0.19, 0.0, 1.22), (0.0, 0.45, 0.90))},
        'grip': {'hand_r': (0.43, -0.03, 1.28), 'hand_l': (0.25, -0.08, 1.26)},
        'toe': {'l': 0, 'r': 28}, 'braid_trail': 30, 'coat_trail': 12, 'coat_spread': 10,
        'pole': {'hand': 'hand_l', 'dir': (0.95, 0.29, 0.10), 'grip_at': 0.10},
    },
    'kneel': {
        'about': 'on the right knee, left foot planted forward, bowed from the hips over a small lantern on the ground '
                 'in front of the left foot; the right hand brings a lit match to the lantern door, the left hand '
                 'cups the lantern against the wind; the pole lies on the ground on her left',
        'pelvis': (-0.04, 0.0, 0.44), 'lean': 55, 'head': 12, 'reach': 0.05,
        'ik': {'foot_r': ((-0.31, -0.10, 0.10), (0.6, -0.10, -1.0)), 'foot_l': ((0.42, 0.13, 0.125), (1.0, 0.13, 1.0)),
               'hand_r': ((0.37, -0.08, 0.28), (-0.10, -0.60, 0.40)), 'hand_l': ((0.47, 0.11, 0.33), (0.20, 0.60, 0.70))},
        'grip': {'hand_r': (0.425, -0.065, 0.225), 'hand_l': (0.53, 0.06, 0.29)},
        'toe': {'l': 0, 'r': 45}, 'braid_trail': -20, 'coat_trail': -10, 'coat_spread': 15,
        'match': {'hand': 'hand_r', 'towards': (0.49, -0.04, 0.10), 'flame_beyond_grip': 0.085},
        'props': {'lantern': (0.54, -0.04, 0.0),
                  'pole_butt': (-0.55, 0.45, 0.016), 'pole_tip': (1.24, 0.58, 0.016)},
    },
}

_REPORT = {}


def _two_bone(a, l1, l2, target, pole):
    """Shoulder/hip a, bone lengths, wrist/ankle target, a pole point. Returns (mid, end, shortfall)."""
    d_vec = _sub(target, a)
    d = _len(d_vec)
    short = max(0.0, d - (l1 + l2) * 0.999)
    d = min(max(d, abs(l1 - l2) + 1e-4), (l1 + l2) * 0.999)
    u = _unit(d_vec)
    pv = _sub(pole, a)
    pv = _sub(pv, _mul(u, _dot(pv, u)))
    pu = _unit(pv)
    x = (l1 * l1 - l2 * l2 + d * d) / (2 * d)
    h = math.sqrt(max(0.0, l1 * l1 - x * x))
    mid = _add(_add(a, _mul(u, x)), _mul(pu, h))
    end = _add(a, _mul(u, d))
    return mid, end, short


def _swing_chain(J, names, root, trail, spread, side):
    for n in names:
        p = J[n]
        p = _about(p, root, _rot_y, trail)
        if spread:
            p = _about(p, root, _rot_x, spread * side)
        J[n] = p


def pose_joints(pose, height=HEIGHT):
    """{name: (x, y, z)} for one of POSE_NAMES, kit axes, metres, scaled to `height` (1.66 m native).
    Main joints use the rig's names; added points: head_top, toe_l/r, grip_l/r (palm centres), and for
    some poses pole_butt / pole_tip / pole_cup, lantern (its base centre), match_flame."""
    if pose not in POSES:
        raise KeyError('pose %r: one of %s' % (pose, ', '.join(POSE_NAMES)))
    P = POSES[pose]
    R = rest_joints()
    notes = []
    J = {}
    keep = ['root', 'pelvis'] + list(UPPER) + list(HEADS) + list(PELVIS_RIDERS) + COAT + \
        ['thigh_l', 'thigh_r', 'calf_l', 'calf_r', 'foot_l', 'foot_r', 'ball_l', 'ball_r', 'lowerarm_l', 'lowerarm_r', 'hand_l', 'hand_r']
    pel0 = R['pelvis']
    shift = _sub(P['pelvis'], pel0)
    for n in keep:
        J[n] = _add(R[n], shift)
    J['root'] = (0.0, 0.0, 0.0)
    J['head_top'] = _add(J['head'], (0.0, 0.0, HEAD_TOP_ABOVE_HEAD))
    pel = J['pelvis']
    # upper body bow about the pelvis
    for n in list(UPPER) + list(HEADS) + ['head_top']:
        J[n] = _about(J[n], pel, _rot_y, P['lean'])
    # head pitch about neck_01
    for n in ['neck_02', 'head', 'head_top'] + list(HEADS):
        J[n] = _about(J[n], J['neck_01'], _rot_y, P['head'])
    # braid swing about braid_01
    _swing_chain(J, HEADS[1:4], J['braid_01'], P['braid_trail'], 0, 0)
    # coat chains: hang from their first joint; swing back / open out
    for side_key, side in (('l', 1.0), ('r', -1.0)):
        for fb in 'fb':
            names = ['coat_%s%s_0%d' % (fb, side_key, i) for i in range(1, 5)]
            _swing_chain(J, names[1:], J[names[0]], P['coat_trail'], P['coat_spread'] * (1.0 if fb == 'f' else 0.6), side)
    # limbs
    for side in ('l', 'r'):
        # arm
        up0, lo0, ha0 = R['upperarm_' + side], R['lowerarm_' + side], R['hand_' + side]
        l1, l2 = _len(_sub(lo0, up0)), _len(_sub(ha0, lo0))
        target, pole = P['ik']['hand_' + side]
        shoulder = J['upperarm_' + side]
        reach = P.get('reach', 0.0)
        if reach:
            # scapular protraction: the shoulder slides towards the target by up to `reach`
            need = _len(_sub(target, shoulder)) - (l1 + l2) * 0.98
            if need > 0:
                shoulder = _add(shoulder, _mul(_unit(_sub(target, shoulder)), min(reach, need)))
                J['upperarm_' + side] = shoulder
        mid, end, short = _two_bone(shoulder, l1, l2, target, pole)
        if short > 0.002:
            notes.append('%s: wrist %s short of its target by %.3f m (arm %.3f m)' % (pose, side, short, l1 + l2))
        J['lowerarm_' + side], J['hand_' + side] = mid, end
        g = P['grip'].get('hand_' + side)
        if g is None:
            g = _add(end, _mul(_unit(_sub(end, mid)), GRIP_BEYOND_WRIST))
        else:
            # keep the grip a hand's length from the wrist, in the asked direction
            g = _add(end, _mul(_unit(_sub(g, end)), GRIP_BEYOND_WRIST))
        J['grip_' + side] = g
        # leg
        th0, ca0, fo0 = R['thigh_' + side], R['calf_' + side], R['foot_' + side]
        l1, l2 = _len(_sub(ca0, th0)), _len(_sub(fo0, ca0))
        target, pole = P['ik']['foot_' + side]
        mid, end, short = _two_bone(J['thigh_' + side], l1, l2, target, pole)
        if short > 0.002:
            notes.append('%s: ankle %s short of its target by %.3f m' % (pose, side, short))
        J['calf_' + side], J['foot_' + side] = mid, end
        fv = _sub(R['ball_' + side], R['foot_' + side])
        fv = _rot_y(fv, -P['toe'][side])          # positive toe pitch drops the toe (rotates the foot vector down)
        J['ball_' + side] = _add(end, fv)
        tv = _rot_y((0.075, 0.0, -0.01), -P['toe'][side])
        J['toe_' + side] = _add(J['ball_' + side], tv)
    # props
    props = dict(P.get('props', {}))
    if 'pole' in P:
        pp = P['pole']
        d = _unit(pp['dir'])
        g = J['grip_r'] if pp['hand'] == 'hand_r' else J['grip_l']
        at = g[2] / max(d[2], 1e-6) if pp['grip_at'] == 'ground' else pp['grip_at']
        butt = _sub(g, _mul(d, at))
        props['pole_butt'] = butt
        props['pole_tip'] = _add(butt, _mul(d, 1.80))
    if 'match' in P:
        m = P['match']
        g = J['grip_r'] if m['hand'] == 'hand_r' else J['grip_l']
        props['match_flame'] = _add(g, _mul(_unit(_sub(m['towards'], g)), m['flame_beyond_grip']))
    J.update(props)
    if 'pole_tip' in J:
        J['pole_cup'] = J['pole_tip']
    # coat hems never below the ground
    for n in COAT + list(HEADS):
        x, y, z = J[n]
        if z < 0.01:
            J[n] = (x, y, 0.01)
    _REPORT[pose] = notes
    k = height / HEIGHT
    if abs(k - 1.0) > 1e-9:
        J = {n: _mul(v, k) for n, v in J.items()}
    return J


def report():
    """Notes of every pose solved so far (unreachable targets)."""
    for p in POSE_NAMES:
        if p not in _REPORT:
            pose_joints(p)
    return {p: list(_REPORT.get(p, [])) for p in POSE_NAMES}


def dump(path):
    """Write all six poses to a JSON file (for designers who build outside Python)."""
    out = {'axes': 'kit: metres, +Z up, figure faces +X, her left +Y, origin between the feet on z = 0',
           'height_m': HEIGHT, 'source': os.path.relpath(RIG, REPO), 'poses': {}}
    for p in POSE_NAMES:
        out['poses'][p] = {'about': POSES[p]['about'],
                           'joints': {n: [round(c, 4) for c in v] for n, v in sorted(pose_joints(p).items())}}
    out['notes'] = report()
    with open(path, 'w', encoding='utf-8') as f:
        json.dump(out, f, indent=1, ensure_ascii=False)
    return path


if __name__ == '__main__':
    for p in POSE_NAMES:
        J = pose_joints(p)
        print(p, 'head_top %.3f' % J['head_top'][2], 'grip_r', tuple(round(c, 3) for c in J['grip_r']),
              'foot_l', tuple(round(c, 3) for c in J['foot_l']))
    print(report())
