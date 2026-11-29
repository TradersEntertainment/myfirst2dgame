"""solve.py - the PORTABLE SOLVE: the lab's joints in, the skinned figure's bone transforms out.

Reference for a C++ twin in the lab (Shell/Demo), to be mirrored line by line: plain floats, 3-vectors as tuples,
3x3 rotations as row-major tuples of 9, no numpy, no library. Everything is in SCENE SPACE (metres, +X right, +Y up,
+Z into the screen; her left is +Z when she faces +X). The engine converts at the very end (to_unreal below).

Inputs
- REST: the figure's bind pose in scene space (made once by wear.py from the generator's file; JSON):
    bones: list in parent-first order of {name, parent (index or -1), head [x,y,z], rot [9]} where rot is the
    bone's rest orientation (its local axes as columns; the generator's own axis convention is NOT assumed:
    the solve only ever applies a DELTA rotation to it). Plus measures: hip_h, ankle_h (heights above the soles).
- LAB: one frame of the lab's FigureSkeleton (st_lab_figure.h): pelvis, waist, chest, neck, head; hip/knee/ankle/
    toe/shoulder/elbow/hand/grip as [left, right] (index 0 = her LEFT); on_pole; head_yaw.
Output
- per bone: (world head position, world rotation 3x3), scene space. A bone the solve does not drive follows its
  parent rigidly (fingers, twist joints, ball of the foot).

The rule ("a bone aims from its parent joint to its child joint; its roll comes from the limb's bend plane"):
    frame(aim, hint) = the rotation whose Y axis is `aim` and whose X axis is `hint` made perpendicular to it;
    delta = frame(target aim, target hint) * transpose(frame(rest aim, rest hint));
    world rotation = delta * rest rotation.
Torso bones use the canonical rest frame (aim +Y, hint +X: upright, facing +X), so the generator's own spine curve is
kept and the lab's frames turn it. Limbs are TWO-BONE IK with the FIGURE's own bone lengths toward the lab's ankle /
wrist, bending toward the lab's knee / elbow: the mesh keeps its proportions and the feet stay where the lab plants
them. The lab's figure is longer-legged than the generated one; the difference is taken out of the pelvis height
(`drop`), which also carries the hands, the pole and the head down with it (see the report, fault P1).
"""
import math

# ------------------------------------------------------------------------------------------------- vector maths
def add(a, b):
    return (a[0] + b[0], a[1] + b[1], a[2] + b[2])


def sub(a, b):
    return (a[0] - b[0], a[1] - b[1], a[2] - b[2])


def mul(a, s):
    return (a[0] * s, a[1] * s, a[2] * s)


def dot(a, b):
    return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]


def cross(a, b):
    return (a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0])


def length(a):
    return math.sqrt(dot(a, a))


def norm(a, fallback=(0.0, 1.0, 0.0)):
    n = length(a)
    return mul(a, 1.0 / n) if n > 1e-9 else fallback


def lerp(a, b, t):
    return add(a, mul(sub(b, a), t))


def perp(v, axis):
    """v without its component along the unit axis."""
    return sub(v, mul(axis, dot(v, axis)))


# ------------------------------------------------------------------------------------------------- 3x3 maths
IDENT = (1.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 1.0)


def m_cols(x, y, z):
    """The matrix with the columns x, y, z."""
    return (x[0], y[0], z[0], x[1], y[1], z[1], x[2], y[2], z[2])


def m_mul(a, b):
    r = [0.0] * 9
    for i in range(3):
        for j in range(3):
            r[i * 3 + j] = a[i * 3] * b[j] + a[i * 3 + 1] * b[3 + j] + a[i * 3 + 2] * b[6 + j]
    return tuple(r)


def m_t(a):
    return (a[0], a[3], a[6], a[1], a[4], a[7], a[2], a[5], a[8])


def m_v(a, v):
    return (a[0] * v[0] + a[1] * v[1] + a[2] * v[2], a[3] * v[0] + a[4] * v[1] + a[5] * v[2],
            a[6] * v[0] + a[7] * v[1] + a[8] * v[2])


def frame(aim, hint):
    """Y = aim, X = hint made perpendicular to it, Z = X x Y (a proper rotation: determinant +1)."""
    y = norm(aim)
    x = norm(perp(hint, y), None)
    if x is None:                      # the hint lies along the aim: any perpendicular will do
        x = norm(perp((1.0, 0.0, 0.0) if abs(y[0]) < 0.9 else (0.0, 0.0, 1.0), y))
    z = cross(x, y)
    return m_cols(x, y, z)


def delta(target_aim, target_hint, rest_aim, rest_hint):
    return m_mul(frame(target_aim, target_hint), m_t(frame(rest_aim, rest_hint)))


def m_to_quat(m):
    """(w, x, y, z) of a proper rotation matrix (row-major), w >= 0."""
    tr = m[0] + m[4] + m[8]
    if tr > 0.0:
        s = math.sqrt(tr + 1.0) * 2.0
        q = (0.25 * s, (m[7] - m[5]) / s, (m[2] - m[6]) / s, (m[3] - m[1]) / s)
    elif m[0] > m[4] and m[0] > m[8]:
        s = math.sqrt(1.0 + m[0] - m[4] - m[8]) * 2.0
        q = ((m[7] - m[5]) / s, 0.25 * s, (m[1] + m[3]) / s, (m[2] + m[6]) / s)
    elif m[4] > m[8]:
        s = math.sqrt(1.0 + m[4] - m[0] - m[8]) * 2.0
        q = ((m[2] - m[6]) / s, (m[1] + m[3]) / s, 0.25 * s, (m[5] + m[7]) / s)
    else:
        s = math.sqrt(1.0 + m[8] - m[0] - m[4]) * 2.0
        q = ((m[3] - m[1]) / s, (m[2] + m[6]) / s, (m[5] + m[7]) / s, 0.25 * s)
    return q if q[0] >= 0.0 else tuple(-c for c in q)


# ------------------------------------------------------------------------------------------------- two-bone IK
def two_bone(root, target, l1, l2, bend_hint):
    """The middle joint and the reached end of a two-bone limb of lengths l1, l2 from root toward target, bending
    toward bend_hint (a direction). The reach is clamped (an unreachable target is reported by `short`)."""
    d = sub(target, root)
    dist = length(d)
    dh = norm(d, (0.0, -1.0, 0.0))
    lo = abs(l1 - l2) + 1e-4
    hi = l1 + l2 - 1e-6
    reach = min(max(dist, lo), hi)
    a = (l1 * l1 - l2 * l2 + reach * reach) / (2.0 * reach)
    h = math.sqrt(max(l1 * l1 - a * a, 0.0))
    k = norm(perp(bend_hint, dh), None)
    if k is None:
        k = norm(perp((1.0, 0.0, 0.0), dh))
    mid = add(add(root, mul(dh, a)), mul(k, h))
    end = add(root, mul(dh, reach))
    return mid, end, k, max(dist - hi, 0.0)


# ------------------------------------------------------------------------------------------------- the map
# Which figure bone takes which lab frame (UE-mannequin names: what the generator's rig and the engine's import share).
TORSO = {'pelvis': 'pelvis', 'spine_01': 'waist', 'spine_02': 'waist', 'spine_03': 'waist', 'spine_04': 'chest',
         'spine_05': 'chest', 'neck_01': 'neck', 'neck_02': 'neck', 'head': 'head'}
SIDES = (('l', 0), ('r', 1))           # suffix, the lab's index (0 = her left)


def bend_dir(root, mid, end, lean):
    """Which way a limb bends: its middle joint's offset from the root-end line, plus a small lean (a knee leans
    forward, an elbow back) so that a straight limb still has a direction. The same rule for the rest and the lab."""
    dh = norm(sub(end, root))
    return add(perp(sub(mid, root), dh), mul(lean, 0.002))


class Rest:
    """The figure's rest pose, indexed (built once)."""

    def __init__(self, js):
        self.bones = js['bones']
        self.index = {b['name']: i for i, b in enumerate(self.bones)}
        self.head = [tuple(b['head']) for b in self.bones]
        # the file's rotations are rounded: made orthonormal again (columns X, Y kept as the frame's aim and hint)
        self.rot = []
        for b in self.bones:
            r = b['rot']
            self.rot.append(frame((r[1], r[4], r[7]), (r[0], r[3], r[6])))
        self.parent = [b['parent'] for b in self.bones]
        self.hip_h = js['hip_h']        # the hip joints' height above the soles, at rest
        self.ankle_h = js['ankle_h']    # the ankle joints' height above the soles
        h = self.head
        i = self.index
        self.hip_mid = mul(add(h[i['thigh_l']], h[i['thigh_r']]), 0.5)
        self.len = {}
        self.bend = {}                  # each limb's rest bend direction, by the same rule as the lab's (bend_dir)
        for s, _ in SIDES:
            self.len['thigh_' + s] = length(sub(h[i['calf_' + s]], h[i['thigh_' + s]]))
            self.len['calf_' + s] = length(sub(h[i['foot_' + s]], h[i['calf_' + s]]))
            self.len['upperarm_' + s] = length(sub(h[i['lowerarm_' + s]], h[i['upperarm_' + s]]))
            self.len['lowerarm_' + s] = length(sub(h[i['hand_' + s]], h[i['lowerarm_' + s]]))
            self.bend['thigh_' + s] = bend_dir(h[i['thigh_' + s]], h[i['calf_' + s]], h[i['foot_' + s]], (1.0, 0.0, 0.0))
            self.bend['upperarm_' + s] = bend_dir(h[i['upperarm_' + s]], h[i['lowerarm_' + s]], h[i['hand_' + s]],
                                                  (-1.0, 0.0, 0.0))

    def aim(self, a, b):
        return sub(self.head[self.index[b]], self.head[self.index[a]])


# The lab's own measures at rest (st_lab_figure: thigh 0.46, shin 0.45, ankle 0.08 above the sole).
LAB_HIP_H = 0.46 + 0.45 + 0.08
LAB_ANKLE_H = 0.08


def lab_frames(lab):
    """The lab's torso frames as (aim, hint) pairs, derived from its joints (the lab keeps its bases private: the
    pelvis' side is the hip line, the chest's the shoulder line, the head's forward its yaw)."""
    up_p = sub(lab['waist'], lab['pelvis'])
    side_p = sub(lab['hip'][0], lab['hip'][1])               # toward her left
    side_c = sub(lab['shoulder'][0], lab['shoulder'][1])
    fwd_p = cross(norm(up_p), norm(side_p))                   # left-handed scene: up x left = forward
    fwd_c = cross(norm(sub(lab['neck'], lab['chest'])), norm(side_c))
    yaw = lab['head_yaw']
    fwd_h = (math.cos(yaw), 0.0, math.sin(yaw))
    return {
        'pelvis': (up_p, fwd_p),
        'waist': (sub(lab['chest'], lab['waist']), norm(add(norm(fwd_p), norm(fwd_c)))),
        'chest': (sub(lab['neck'], lab['chest']), fwd_c),
        'neck': (sub(lab['head'], lab['neck']), norm(add(norm(fwd_c), fwd_h))),
        'head': (sub(lab['head'], lab['neck']), fwd_h),
    }


def solve(rest, lab, drop=None):
    """One frame. Returns (positions, rotations, info): lists indexed like rest.bones, scene space."""
    n = len(rest.bones)
    ix = rest.index
    if drop is None:
        # < 0: the figure's legs are shorter than the lab's. The pelvis comes down in proportion to how high the lab
        # holds it above her feet (a constant drop sat her on her heels in a deep landing crouch: landing 7-12)
        hh = lab.get('hip_height', LAB_HIP_H)
        drop = (rest.hip_h / LAB_HIP_H - 1.0) * max(hh, 0.0)
    dv = (0.0, drop, 0.0)
    up_shift = (0.0, rest.ankle_h - LAB_ANKLE_H, 0.0)         # the ankle sits higher above the sole on the figure
    fr = lab_frames(lab)
    D = [None] * n                                            # each bone's delta rotation (None: follow the parent)
    for name, key in TORSO.items():
        aim, hint = fr[key]
        D[ix[name]] = delta(aim, hint, (0.0, 1.0, 0.0), (1.0, 0.0, 0.0))
    for s, _ in SIDES:                                        # the clavicles ride the chest
        D[ix['clavicle_' + s]] = D[ix['spine_05']]
    pos = [None] * n
    rot = [None] * n
    info = {'short': {}}

    def place(i):
        p = rest.parent[i]
        if p < 0:
            pos[i] = rest.head[i]
            dl = D[i] if D[i] is not None else IDENT
        else:
            dp = m_mul(rot[p], m_t(rest.rot[p]))              # the parent's delta
            pos[i] = add(pos[p], m_v(dp, sub(rest.head[i], rest.head[p])))
            dl = D[i] if D[i] is not None else dp
        rot[i] = m_mul(dl, rest.rot[i])

    # 1. the root and the pelvis: the figure's hip midpoint goes to the lab's pelvis (lowered by drop)
    pelvis_i = ix['pelvis']
    target_mid = add(lab['pelvis'], dv)
    for i in range(n):
        if i == pelvis_i:
            break
        place(i)                                              # root (and anything above the pelvis): rest
    D_p = D[pelvis_i]
    pos[pelvis_i] = add(target_mid, m_v(D_p, sub(rest.head[pelvis_i], rest.hip_mid)))
    rot[pelvis_i] = m_mul(D_p, rest.rot[pelvis_i])
    done = {pelvis_i}
    # 2. the torso and everything without IK, parent first; limbs are solved when their root is placed
    limbs = {}
    for s, k in SIDES:
        limbs[ix['thigh_' + s]] = ('leg', s, k)
        limbs[ix['upperarm_' + s]] = ('arm', s, k)
    for i in range(pelvis_i + 1, n):
        if i in limbs:
            kind, s, k = limbs[i]
            place(i)                                          # its head (the hip / the shoulder) by FK
            if kind == 'leg':
                a, b, c = 'thigh_' + s, 'calf_' + s, 'foot_' + s
                target = add(lab['ankle'][k], up_shift)
                bend = bend_dir(lab['hip'][k], lab['knee'][k], lab['ankle'][k], norm(fr['pelvis'][1]))
            else:
                a, b, c = 'upperarm_' + s, 'lowerarm_' + s, 'hand_' + s
                target = add(lab['grip'][k] if lab['on_pole'][k] else lab['hand'][k], dv)
                bend = bend_dir(lab['shoulder'][k], lab['elbow'][k], lab['hand'][k], mul(norm(fr['chest'][1]), -1.0))
            rest_hint = rest.bend[a]
            mid, end, kdir, short = two_bone(pos[i], target, rest.len[a], rest.len[b], bend)
            info['short'][a] = short
            D[i] = delta(sub(mid, pos[i]), kdir, rest.aim(a, b), rest_hint)
            rot[i] = m_mul(D[i], rest.rot[i])
            D[ix[b]] = delta(sub(end, mid), kdir, rest.aim(b, c), rest_hint)
            if kind == 'leg':
                # the foot aims at the lab's toe; its roll from the shin (the knee above the ankle), not from the
                # world's up: a foot pointed down (a trailing leg, a tuck) then keeps its sole under it
                toe = sub(lab['toe'][k], lab['ankle'][k])
                D[ix[c]] = delta(toe, sub(mid, end), rest.aim(c, 'ball_' + s), rest.aim(c, b))
            elif lab['on_pole'][k]:
                # a hand on the pole: turned about the wrist so that its knuckle line lies along the pole (the
                # palm then faces the shaft); the side of the pole nearest to its rigid pose, so it never flips
                d_fore = D[ix[b]]
                aim_now = m_v(d_fore, rest.aim(c, 'middle_01_' + s))
                knuck_now = m_v(d_fore, rest.aim('pinky_metacarpal_' + s, 'index_metacarpal_' + s))
                pd = norm(sub(lab['pole_tip'], lab['pole_foot']))
                if dot(pd, knuck_now) < 0.0:
                    pd = mul(pd, -1.0)
                aim_t = perp(aim_now, pd)
                if length(aim_t) > 1e-4:
                    D[ix[c]] = delta(aim_t, pd, rest.aim(c, 'middle_01_' + s),
                                     rest.aim('pinky_metacarpal_' + s, 'index_metacarpal_' + s))
            done.add(i)
            continue
        place(i)
    info['drop'] = drop
    return pos, rot, info


# ------------------------------------------------------------------------------------------------- the engine
def to_unreal(p, r):
    """Scene (m) -> Unreal (cm): position 100*(x, -z, y); rotation M r M^T with M the same axis map."""
    M = (1.0, 0.0, 0.0, 0.0, 0.0, -1.0, 0.0, 1.0, 0.0)
    return mul(m_v(M, p), 100.0), m_mul(m_mul(M, r), m_t(M))
