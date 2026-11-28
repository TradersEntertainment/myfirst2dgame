"""Karaltı look-dev, phase 1 (KARALTI.md §8). Revision 2 (after the adversarial review).

A code-built proxy person (a joint graph with radii, skinned by Blender's skin modifier) is built ONCE at rest,
bound to a skeleton named after the Lale rig's joints (pelvis, spine_01.., clavicle_l, upperarm_l, ...), and
posed by that skeleton: the living person and its karaltı are the same mesh on the same bones; the karaltı
differs only by the pull pose (KARALTI.md §2) and the night cloth (§3): a shell skinned with the body's own
weights, a bell bound to 8 hem chains x 4 joints, and fibre cards at the hem.

Run (from the repository root), one at a time, niced, two threads:
  nice -n 10 /opt/sunturn/venv/bin/python pipeline/_explore/karalti/lookdev.py --shot materials --hour 20:00 \
      --out previews/character/karalti/p1_malzemeler_2000 [--samples 24] [--scale 1.5] [--tiny] [--masks-only]
Shots: materials (living Rahmi + three karaltı materials + a hole control, all at one yaw), pairs (living +
karaltı, Rahmi side view; Cevdet at his door), lineup (four karaltılar + four living, side view, masks only: the
40 px strip and B16), rig (writes the skeleton json and checks the binding; no render).
Every rendered shot writes <out>.png, <out>_1x.png (game size), <out>_mask(_1x).png and <out>.json.

Blender: +Z up, the street runs along X, the wall behind at +Y, the camera at -Y (scene +Z into the screen = +Y).
A person faces -Y at rest; their left is +X.
"""
import argparse
import json
import math
import os
import sys

import bpy
import numpy as np
from mathutils import Matrix, Vector

HERE = os.path.dirname(os.path.abspath(__file__))

# ---------------------------------------------------------------- colours

def srgb_to_lin(c):
    c = np.asarray(c, dtype=float)
    return np.where(c <= 0.04045, c / 12.92, ((c + 0.055) / 1.055) ** 2.4)


def hexlin(h):
    h = h.lstrip('#')
    return tuple(float(x) for x in srgb_to_lin([int(h[i:i + 2], 16) / 255.0 for i in (0, 2, 4)]))


BAND = {
    'lavender': hexlin('#B4A8F0'), 'rose': hexlin('#FFA8B8'), 'honey': hexlin('#FFB347'),
    'green': hexlin('#8AFFC8'), 'white_gold': hexlin('#FFF2B0'),
}
NIGHT_SHEEN = hexlin('#5A6070')

# ---------------------------------------------------------------- persons (rest graph)
# name: (parent, offset at rest (m), skin radius (x, y), label of the segment parent->joint)

def mirror(spec):
    out = {}
    for k, v in spec.items():
        out[k] = v
        if k.endswith('_l'):
            p, o, r, lab = v
            pr = p[:-2] + '_r' if p and p.endswith('_l') else p
            out[k[:-2] + '_r'] = (pr, (-o[0], o[1], o[2]), r, lab)
    return out


RAHMI = mirror({   # household 4: 58, heavy and broad, 1.74 m
    'pelvis': (None, (0, 0.0, 0.98), (0.17, 0.15), 'torso'),
    'spine1': ('pelvis', (0, -0.025, 0.13), (0.195, 0.20), 'torso'),
    'spine2': ('spine1', (0, 0.0, 0.13), (0.19, 0.165), 'torso'),
    'chest': ('spine2', (0, 0.015, 0.13), (0.18, 0.13), 'torso'),
    'neck': ('chest', (0, 0.01, 0.11), (0.068, 0.068), 'neck'),
    'head': ('neck', (0, -0.005, 0.115), (0.095, 0.105), 'head'),
    'crown': ('head', (0, 0.0, 0.065), (0.09, 0.095), 'head'),   # flat-ish crown (the cap)
    'jaw': ('head', (0, -0.055, -0.04), (0.06, 0.05), 'head'),
    'ear_l': ('head', (0.088, 0.01, 0.0), (0.018, 0.03), 'head'),
    'shoulder_l': ('chest', (0.19, 0.01, 0.03), (0.07, 0.07), 'torso'),
    'elbow_l': ('shoulder_l', (0, 0, -0.29), (0.058, 0.058), 'uarm'),
    'wrist_l': ('elbow_l', (0, 0, -0.26), (0.042, 0.04), 'farm'),
    'hand_l': ('wrist_l', (0, 0, -0.17), (0.045, 0.022), 'hand'),
    'hip_l': ('pelvis', (0.11, 0.0, -0.06), (0.115, 0.115), 'thigh'),
    'knee_l': ('hip_l', (0, 0, -0.43), (0.066, 0.066), 'thigh'),
    'ankle_l': ('knee_l', (0, 0, -0.42), (0.045, 0.045), 'shin'),
    'toe_l': ('ankle_l', (0, -0.15, -0.035), (0.042, 0.035), 'foot'),
})

CEVDET = mirror({  # household 8: 61, lean, 1.80 m
    'pelvis': (None, (0, 0.0, 1.01), (0.145, 0.12), 'torso'),
    'spine1': ('pelvis', (0, -0.005, 0.135), (0.14, 0.11), 'torso'),
    'spine2': ('spine1', (0, 0.0, 0.135), (0.145, 0.105), 'torso'),
    'chest': ('spine2', (0, 0.01, 0.135), (0.15, 0.10), 'torso'),
    'neck': ('chest', (0, 0.01, 0.115), (0.052, 0.052), 'neck'),
    'head': ('neck', (0, -0.005, 0.12), (0.085, 0.10), 'head'),
    'crown': ('head', (0, 0.01, 0.06), (0.07, 0.08), 'head'),
    'jaw': ('head', (0, -0.05, -0.05), (0.05, 0.045), 'head'),
    'brow': ('head', (0, -0.085, 0.045), (0.06, 0.02), 'head'),   # the glasses pushed up on the forehead
    'ear_l': ('head', (0.08, 0.01, 0.0), (0.017, 0.03), 'head'),
    'shoulder_l': ('chest', (0.175, 0.01, 0.03), (0.055, 0.055), 'torso'),
    'elbow_l': ('shoulder_l', (0, 0, -0.31), (0.045, 0.045), 'uarm'),
    'wrist_l': ('elbow_l', (0, 0, -0.27), (0.034, 0.032), 'farm'),
    'hand_l': ('wrist_l', (0, 0, -0.18), (0.04, 0.02), 'hand'),
    'hip_l': ('pelvis', (0.095, 0.0, -0.06), (0.095, 0.095), 'thigh'),
    'knee_l': ('hip_l', (0, 0, -0.45), (0.056, 0.056), 'thigh'),
    'ankle_l': ('knee_l', (0, 0, -0.44), (0.04, 0.04), 'shin'),
    'toe_l': ('ankle_l', (0, -0.16, -0.035), (0.038, 0.03), 'foot'),
})

HILMI = mirror({   # household 6: 78, tall and thin, 1.82 m (his karaltı is himself at twenty-five)
    'pelvis': (None, (0, 0.0, 1.03), (0.14, 0.115), 'torso'),
    'spine1': ('pelvis', (0, -0.005, 0.135), (0.135, 0.10), 'torso'),
    'spine2': ('spine1', (0, 0.0, 0.135), (0.145, 0.10), 'torso'),
    'chest': ('spine2', (0, 0.01, 0.135), (0.155, 0.10), 'torso'),
    'neck': ('chest', (0, 0.01, 0.115), (0.05, 0.05), 'neck'),
    'head': ('neck', (0, -0.005, 0.12), (0.082, 0.098), 'head'),
    'crown': ('head', (0, 0.01, 0.06), (0.07, 0.08), 'head'),
    'jaw': ('head', (0, -0.05, -0.05), (0.048, 0.044), 'head'),
    'ear_l': ('head', (0.078, 0.01, 0.0), (0.016, 0.03), 'head'),
    'shoulder_l': ('chest', (0.18, 0.01, 0.03), (0.052, 0.052), 'torso'),
    'elbow_l': ('shoulder_l', (0, 0, -0.32), (0.043, 0.043), 'uarm'),
    'wrist_l': ('elbow_l', (0, 0, -0.28), (0.032, 0.03), 'farm'),
    'hand_l': ('wrist_l', (0, 0, -0.19), (0.04, 0.02), 'hand'),
    'hip_l': ('pelvis', (0.095, 0.0, -0.06), (0.09, 0.09), 'thigh'),
    'knee_l': ('hip_l', (0, 0, -0.46), (0.054, 0.054), 'thigh'),
    'ankle_l': ('knee_l', (0, 0, -0.45), (0.04, 0.04), 'shin'),
    'toe_l': ('ankle_l', (0, -0.16, -0.035), (0.038, 0.03), 'foot'),
})

MELIHA = mirror({  # household 9: 51, thin, 1.62 m (her karaltı is herself at nineteen)
    'pelvis': (None, (0, 0.0, 0.90), (0.15, 0.11), 'torso'),
    'spine1': ('pelvis', (0, -0.005, 0.12), (0.12, 0.095), 'torso'),
    'spine2': ('spine1', (0, 0.0, 0.12), (0.125, 0.09), 'torso'),
    'chest': ('spine2', (0, 0.01, 0.12), (0.13, 0.095), 'torso'),
    'neck': ('chest', (0, 0.01, 0.10), (0.042, 0.042), 'neck'),
    'head': ('neck', (0, -0.005, 0.11), (0.078, 0.092), 'head'),
    'crown': ('head', (0, 0.02, 0.055), (0.07, 0.075), 'head'),
    'knot': ('head', (0, 0.085, -0.03), (0.04, 0.035), 'head'),   # the low knot (a karaltı keeps its person's hair mass)
    'jaw': ('head', (0, -0.045, -0.045), (0.042, 0.04), 'head'),
    'shoulder_l': ('chest', (0.155, 0.01, 0.03), (0.045, 0.045), 'torso'),
    'elbow_l': ('shoulder_l', (0, 0, -0.27), (0.038, 0.038), 'uarm'),
    'wrist_l': ('elbow_l', (0, 0, -0.24), (0.028, 0.026), 'farm'),
    'hand_l': ('wrist_l', (0, 0, -0.16), (0.035, 0.017), 'hand'),
    'hip_l': ('pelvis', (0.09, 0.0, -0.06), (0.095, 0.095), 'thigh'),
    'knee_l': ('hip_l', (0, 0, -0.40), (0.052, 0.052), 'thigh'),
    'ankle_l': ('knee_l', (0, 0, -0.39), (0.036, 0.036), 'shin'),
    'toe_l': ('ankle_l', (0, -0.14, -0.03), (0.034, 0.027), 'foot'),
})

SPECS = {'rahmi': RAHMI, 'cevdet': CEVDET, 'hilmi': HILMI, 'meliha': MELIHA}

# bone names: the segment parent->joint is named after the Lale rig's joint (charmotion / rigs/lale_draft.json);
# x_* are proxy helpers with no Lale equivalent
BONE = {'spine1': 'pelvis', 'spine2': 'spine_01', 'chest': 'spine_03', 'neck': 'spine_05', 'head': 'neck_01',
        'crown': 'head', 'jaw': 'x_jaw', 'brow': 'x_brow', 'knot': 'x_knot',
        'ear_l': 'x_ear_l', 'ear_r': 'x_ear_r',
        'shoulder_l': 'clavicle_l', 'elbow_l': 'upperarm_l', 'wrist_l': 'lowerarm_l', 'hand_l': 'hand_l',
        'shoulder_r': 'clavicle_r', 'elbow_r': 'upperarm_r', 'wrist_r': 'lowerarm_r', 'hand_r': 'hand_r',
        'hip_l': 'x_hip_l', 'knee_l': 'thigh_l', 'ankle_l': 'calf_l', 'toe_l': 'foot_l',
        'hip_r': 'x_hip_r', 'knee_r': 'thigh_r', 'ankle_r': 'calf_r', 'toe_r': 'foot_r'}

# ---------------------------------------------------------------- posing
# joint: ('l', (rx, ry, rz)) local degrees; ('w', (rx, ry, rz)) world-absolute degrees; ('d', Vector) the world
# direction of the joint's child bone(s). +rx bends an upward bone forward (toward -Y); +rz turns to own left (+X).

def _euler(e):
    return Matrix.Rotation(math.radians(e[2]), 3, 'Z') @ Matrix.Rotation(math.radians(e[1]), 3, 'Y') @ \
        Matrix.Rotation(math.radians(e[0]), 3, 'X')


def fk(spec, pose, hips_back=0.0, ground=True):
    """Returns (pos, rot): joint positions and the world rotation that orients each joint's child bones."""
    rot, pos = {}, {}
    def visit(n):
        if n in pos:
            return
        par = spec[n][0]
        if par:
            visit(par)
        kind, e = pose.get(n, ('l', (0, 0, 0)))
        if kind == 'd':
            E = Vector((0, 0, -1)).rotation_difference(Vector(e).normalized()).to_matrix()
        else:
            E = _euler(e)
        off = Vector(spec[n][1])
        if par is None:
            pos[n] = off + Vector((0, hips_back, 0))
            rot[n] = E
        else:
            pos[n] = pos[par] + rot[par] @ off
            rot[n] = E if kind in ('w', 'd') else rot[par] @ E
    for n in spec:
        visit(n)
    if ground:
        zmin = min(pos[n].z - spec[n][2][1] for n in pos if n.startswith(('toe', 'ankle')))
        for n in pos:
            pos[n] = pos[n] - Vector((0, 0, zmin))
    return pos, rot


def two_bone(shoulder, a, b, target, pole):
    """Elbow position for a two-bone chain reaching target, bending toward pole. Returns (elbow, reached)."""
    d = target - shoulder
    L = d.length
    L2 = min(max(L, abs(a - b) + 1e-4), a + b - 1e-4)
    dn = d.normalized()
    x = (a * a - b * b + L2 * L2) / (2 * L2)
    h = math.sqrt(max(a * a - x * x, 0.0))
    pv = (pole - dn * pole.dot(dn))
    pv = pv.normalized() if pv.length > 1e-6 else Vector((1, 0, 0))
    return shoulder + dn * x + pv * h, L <= a + b


def solve_arm(spec, pose, hb, side, target_fn, pole_fn, hand_fn):
    """Adds 'd' entries for one arm so that its wrist reaches target_fn(pos, rot)."""
    pos, rot = fk(spec, pose, hb)
    sh = pos['shoulder_' + side]
    a = Vector(spec['elbow_' + side][1]).length
    b = Vector(spec['wrist_' + side][1]).length
    T = target_fn(pos, rot)
    el, ok = two_bone(sh, a, b, T, pole_fn(pos, rot))
    pose['shoulder_' + side] = ('d', tuple(el - sh))
    pose['elbow_' + side] = ('d', tuple(T - el))
    pose['wrist_' + side] = ('d', tuple(hand_fn(pos, rot)))
    return ok


def frame(rot, joint):
    """Forward (-Y), up (+Z) and left (+X) of a joint's frame, in the world."""
    R = rot[joint]
    return R @ Vector((0, -1, 0)), R @ Vector((0, 0, 1)), R @ Vector((1, 0, 0))


BIND = {'shoulder_l': ('w', (0, -40, 0)), 'shoulder_r': ('w', (0, 40, 0))}


def ease_rest():
    return {'knee_l': ('l', (-4, 0, 0)), 'knee_r': ('l', (-4, 0, 0)), 'elbow_l': ('l', (-8, 0, 0)),
            'elbow_r': ('l', (-8, 0, 0))}


def living_pose(kind):
    p = ease_rest()
    if kind == 'rahmi':
        p.update({'spine2': ('l', (3, 0, 0)), 'neck': ('l', (6, 0, 0)), 'shoulder_l': ('w', (-6, 0, 4)),
                  'shoulder_r': ('w', (-6, 0, -4)), 'elbow_l': ('w', (-12, 0, 4)), 'elbow_r': ('w', (-12, 0, -4))})
    elif kind == 'cevdet':
        p.update({'chest': ('l', (8, 0, 0)), 'neck': ('l', (8, 0, 0)), 'shoulder_l': ('w', (-4, 0, 3)),
                  'shoulder_r': ('w', (-4, 0, -3))})
    elif kind == 'hilmi':
        p.update({'spine2': ('l', (5, 0, 0)), 'chest': ('l', (8, 0, 0)), 'neck': ('l', (10, 0, 0)),
                  'knee_l': ('l', (-8, 0, 0)), 'knee_r': ('l', (-8, 0, 0))})
    else:
        p.update({'neck': ('l', (4, 0, 0)), 'shoulder_l': ('w', (-3, 0, 2)), 'shoulder_r': ('w', (-3, 0, -2))})
    return p, 0.0


def pull_pose(kind, w=1.0):
    """KARALTI.md §2 and §6: the held gesture, one spine curve, the head toward what they will not look at."""
    s = lambda a: a * w
    if kind == 'rahmi':
        # §6.1 rev 3: waist 24 in one curve; head lifted back toward level and turned 22 to its left;
        # hands together low under the belly, forearms in against it (no reach); hips back half
        # rev 3: waist 18 in one curve (was 28: the bend itself made the figure 1.5x as wide as the man);
        # the knees stay nearly straight - a weightless thing does not brace its legs
        p = {'spine1': ('l', (s(9), 0, 0)), 'spine2': ('l', (s(6), 0, 0)), 'chest': ('l', (s(3), 0, 0)),
             'neck': ('l', (s(-2), 0, s(8))), 'head': ('l', (s(-2), 0, s(14))),
             'knee_l': ('l', (s(-4), 0, 0)), 'knee_r': ('l', (s(-4), 0, 0))}
        hb = 0.02 * w
        for side, sg in (('l', 1), ('r', -1)):
            def tgt(pos, rot, sg=sg):
                f, u, l = frame(rot, 'spine1')
                belly = pos['spine1'] + f * 0.21
                down = Vector((0, 0, -1))
                return belly + f * 0.0 + down * 0.15 + l * (0.07 * sg)
            def pole(pos, rot, sg=sg):
                f, u, l = frame(rot, 'chest')
                return l * sg * 1.0 - f * 0.3 + Vector((0, 0, -0.4))
            def hand(pos, rot, sg=sg):
                f, u, l = frame(rot, 'spine1')
                return f * 0.55 + Vector((0, 0, -0.75)) - l * (0.35 * sg)
            solve_arm(RAHMI, p, hb, side, tgt, pole, hand)
        return p, hb
    if kind == 'cevdet':
        # §6.2 rev 2: counter stoop; the right fist raised a forearm's length ahead of the head, toward the door
        p = ease_rest()
        p.update({'spine2': ('l', (s(6), 0, 0)), 'chest': ('l', (s(16), 0, 0)), 'neck': ('l', (s(8), 0, s(-6))),
                  'head': ('l', (s(6), 0, s(-8))),
                  'shoulder_l': ('w', (4, 0, 3)), 'elbow_l': ('w', (-6, 0, -10)), 'wrist_l': ('w', (-6, 0, -14))})
        hb = 0.02 * w
        def tgt(pos, rot):
            f = Vector((0, -1, 0))
            return pos['head'] + f * 0.26 + Vector((-0.06, 0, -0.10))
        def pole(pos, rot):
            return Vector((-0.8, 0.2, -1.0))
        def hand(pos, rot):
            return Vector((0, -1.0, 0.35))      # the knuckles toward the door, a fist at head height
        solve_arm(CEVDET, p, hb, 'r', tgt, pole, hand)
        return p, hb
    if kind == 'hilmi':
        # himself at twenty-five: straight, the station jacket over his left forearm, head turned to the window
        p = ease_rest()
        p.update({'spine1': ('l', (s(-2), 0, 0)), 'chest': ('l', (s(-3), 0, 0)), 'neck': ('l', (s(2), 0, 0)),
                  'head': ('l', (s(-2), 0, s(-35))),
                  'shoulder_r': ('w', (-2, 0, -3)), 'elbow_r': ('w', (-6, 0, -3))})
        hb = 0.0
        def tgt(pos, rot):
            return pos['hip_l'] + Vector((0.02, -0.30, 0.10))
        def pole(pos, rot):
            return Vector((0.6, 0.4, -1.0))
        def hand(pos, rot):
            return Vector((-0.1, -1.0, -0.15))
        solve_arm(HILMI, p, hb, 'l', tgt, pole, hand)
        return p, hb
    # meliha: herself at nineteen, a bundle (the bag) held against her chest; head bowed, turned from the white
    p = ease_rest()
    p.update({'chest': ('l', (s(8), 0, 0)), 'neck': ('l', (s(10), 0, s(10))), 'head': ('l', (s(8), 0, s(14)))})
    hb = 0.01
    for side, sg in (('l', 1), ('r', -1)):
        def tgt(pos, rot, sg=sg):
            f, u, l = frame(rot, 'chest')
            return pos['spine2'] + f * 0.20 + l * (0.10 * sg) + Vector((0, 0, -0.02))
        def pole(pos, rot, sg=sg):
            return Vector((sg * 1.0, 0.3, -0.8))
        def hand(pos, rot, sg=sg):
            f, u, l = frame(rot, 'chest')
            return u * 0.9 - l * (0.6 * sg) + f * 0.2
        solve_arm(MELIHA, p, hb, side, tgt, pole, hand)
    return p, hb


# ---------------------------------------------------------------- mesh building

def link(obj):
    bpy.context.scene.collection.objects.link(obj)
    return obj


SUBSURF_COMP = 1.28   # the skin modifier + subdivision shrinks a blob by ~22 %: radii are given as the true body


def skin_mesh(name, spec, pos):
    names = list(spec.keys())
    idx = {n: i for i, n in enumerate(names)}
    me = bpy.data.meshes.new(name)
    me.from_pydata([tuple(pos[n]) for n in names],
                   [(idx[spec[n][0]], idx[n]) for n in names if spec[n][0]], [])
    ob = link(bpy.data.objects.new(name, me))
    sk = ob.modifiers.new('skin', 'SKIN')
    sk.use_smooth_shade = True
    for n in names:
        sv = me.skin_vertices[0].data[idx[n]]
        sv.radius = (spec[n][2][0] * SUBSURF_COMP, spec[n][2][1] * SUBSURF_COMP)
        sv.use_root = (spec[n][0] is None)
    sub = ob.modifiers.new('sub', 'SUBSURF')
    sub.levels = 2
    sub.render_levels = 2
    dg = bpy.context.evaluated_depsgraph_get()
    me2 = bpy.data.meshes.new_from_object(ob.evaluated_get(dg))
    bpy.data.objects.remove(ob)
    co = np.zeros(len(me2.vertices) * 3)
    me2.vertices.foreach_get('co', co)
    faces = [tuple(p.vertices) for p in me2.polygons]
    bpy.data.meshes.remove(me2)
    return co.reshape(-1, 3), faces


def segments(spec, pos):
    return [(n, np.array(pos[par]), np.array(pos[n]), lab) for n, (par, _o, _r, lab) in spec.items() if par]


def seg_dist(pts, segs):
    D = np.empty((len(pts), len(segs)))
    for k, (_n, a, b, _l) in enumerate(segs):
        ab = b - a
        t = np.clip(((pts - a) @ ab) / max(ab @ ab, 1e-9), 0, 1)
        D[:, k] = np.linalg.norm(pts - (a + t[:, None] * ab), axis=1)
    return D


def vertex_normals(co, faces):
    n = np.zeros_like(co)
    for f in faces:
        p = co[list(f)]
        fn = np.cross(p[1] - p[0], p[2] - p[0])
        if len(f) == 4:
            fn = fn + np.cross(p[2] - p[0], p[3] - p[0])
        for i in f:
            n[i] += fn
    return n / np.maximum(np.linalg.norm(n, axis=1, keepdims=True), 1e-9)


class Person:
    """The person's own mesh at rest, bound to its skeleton (bone weights by distance to the segments)."""

    def __init__(self, kind):
        self.kind = kind
        self.spec = SPECS[kind]
        # bind in an A-pose: with the arms hanging, the outer thigh lies within 1 cm of the forearm bone and takes
        # its weight (lifting the forearm then pulls a membrane off the thigh: the 'wing' of review rev 2)
        self.pos0, self.rot0 = fk(self.spec, BIND)
        self.co, self.faces = skin_mesh(kind + '_rest', self.spec, self.pos0)
        self.no = vertex_normals(self.co, self.faces)
        self.segs = segments(self.spec, self.pos0)
        D = seg_dist(self.co, self.segs)
        self.label = np.array([self.segs[k][3] for k in D.argmin(1)], dtype=object)
        self.nearest = np.array([self.segs[k][0] for k in D.argmin(1)], dtype=object)
        # soft weights: the nearest segments within 3 cm of the closest one, gaussian falloff, at most 3
        W = np.exp(-((D - D.min(1, keepdims=True)) / 0.025) ** 2)
        order = np.argsort(-W, axis=1)
        W2 = np.zeros_like(W)
        rows = np.arange(len(W))[:, None]
        W2[rows, order[:, :3]] = W[rows, order[:, :3]]
        self.W = W2 / W2.sum(1, keepdims=True)
        self.bones = [BONE[s[0]] for s in self.segs]

    def bone_matrices(self, pos, rot):
        """Per segment parent->n: M = T(pos[p]) R(rot[p]) R0(p)^-1 T(-pos0[p]) (R0: the bind pose's rotation)."""
        Ms = []
        for n, _a, _b, _l in self.segs:
            p = self.spec[n][0]
            M = Matrix.Translation(pos[p]) @ (rot[p] @ self.rot0[p].transposed()).to_4x4() @ \
                Matrix.Translation(-self.pos0[p])
            Ms.append(np.array(M))
        return Ms

    def skin_lbs(self, co, W, Ms):
        h = np.c_[co, np.ones(len(co))]
        out = np.zeros_like(co)
        for k, M in enumerate(Ms):
            w = W[:, k]
            if w.max() <= 0:
                continue
            out += w[:, None] * (h @ M.T)[:, :3]
        return out


def make_armature(person, name):
    arm = bpy.data.armatures.new(name)
    ob = link(bpy.data.objects.new(name, arm))
    bpy.context.view_layer.objects.active = ob
    bpy.ops.object.mode_set(mode='EDIT')
    eb = {}
    child_of = {}
    for (n, a, b, _l), bn in zip(person.segs, person.bones):
        e = arm.edit_bones.new(bn)
        e.head = Vector(a)
        e.tail = Vector(b) if np.linalg.norm(b - a) > 1e-4 else Vector(a) + Vector((0, 0, 0.02))
        eb[bn] = (e, person.spec[n][0])
        child_of[n] = bn
    for bn, (e, p) in eb.items():
        if p in child_of:
            e.parent = eb[child_of[p]][0]
    bpy.ops.object.mode_set(mode='OBJECT')
    return ob


def pose_armature(arm_ob, person, Ms):
    order = []
    def depth(b):
        d = 0
        while b.parent:
            b = b.parent
            d += 1
        return d
    for b in sorted(arm_ob.data.bones, key=depth):
        order.append(b.name)
    idx = {bn: k for k, bn in enumerate(person.bones)}
    for bn in order:
        pb = arm_ob.pose.bones[bn]
        pb.matrix = Matrix(Ms[idx[bn]].tolist()) @ arm_ob.data.bones[bn].matrix_local
        bpy.context.view_layer.update()


def bound_mesh(name, co, faces, person, W, arm_ob):
    me = bpy.data.meshes.new(name)
    me.from_pydata([tuple(c) for c in co], [], faces)
    for p in me.polygons:
        p.use_smooth = True
    ob = link(bpy.data.objects.new(name, me))
    for k, bn in enumerate(person.bones):
        w = W[:, k]
        idx = np.nonzero(w > 1e-4)[0]
        if len(idx) == 0:
            continue
        vg = ob.vertex_groups.new(name=bn)
        for i in idx:
            vg.add([int(i)], float(w[i]), 'REPLACE')
    md = ob.modifiers.new('rig', 'ARMATURE')
    md.object = arm_ob
    return ob


def evaluated_co(ob):
    dg = bpy.context.evaluated_depsgraph_get()
    ev = ob.evaluated_get(dg)
    me = ev.to_mesh()
    co = np.zeros(len(me.vertices) * 3)
    me.vertices.foreach_get('co', co)
    ev.to_mesh_clear()
    return co.reshape(-1, 3)


# the night cloth's offsets by zone (KARALTI.md §3 rev 3): the neck tight so the head stays a head on a neck
SHELL = {'head': 0.03, 'neck': 0.012, 'uarm': 0.03, 'farm': 0.03, 'hand': 0.03, 'torso': 0.035,
         'thigh': 0.04, 'shin': 0.035, 'foot': 0.04}
CLOTH = {   # bell start ('knee' = just above the knee; 'midshin'), coat skirt step to the knee (m), bib (m)
    'rahmi': {'bell': 'knee', 'coat': 0.0, 'bib': 0.02},
    'cevdet': {'bell': 'midshin', 'coat': 0.035, 'bib': 0.0},
    'hilmi': {'bell': 'midshin', 'coat': 0.025, 'bib': 0.0},
    'meliha': {'bell': 'knee', 'coat': 0.0, 'bib': 0.0},
}


def shell_rest(person):
    """The shell at rest: the body offset along its normals by zone. Same vertex order as the body, so it is
    skinned with the body's own weights. Returns (all offset vertices, the rest-space keep mask)."""
    spec, pos0, co, no, lab = person.spec, person.pos0, person.co, person.no, person.label
    cl = CLOTH[person.kind]
    off = np.array([SHELL[l] for l in lab])
    knee_z = pos0['knee_l'].z
    if cl['coat']:
        # the coat's skirt: from the hips to the knee it stands off further, and ends in a step at the knee
        skirt = (lab == 'thigh') & (co[:, 2] > knee_z + 0.01)
        off[skirt] += cl['coat']
    if cl['bib']:
        front = (lab == 'torso') & (co[:, 1] < pos0['spine1'].y - 0.05)
        off[front] += cl['bib']
    return co + no * off[:, None], (lab != 'foot')


def bell_top(pos, start):
    kl, kr, al, ar = pos['knee_l'], pos['knee_r'], pos['ankle_l'], pos['ankle_r']
    if start == 'knee':
        # mid-thigh, where the thighs meet: the bell's top is the shell's own width there (no collar, no vase)
        return (kl.z + kr.z) / 2 + 0.22
    return (kl.z + kr.z + al.z + ar.z) / 4 + 0.02


def bell_geometry(pos, hip_half, z_top, top_c, rx_t, ry_t, rng):
    """From the top (just above the knee, or mid-shin), a cloth that lets go of the legs and pools on the ground.
    The top section is sized from the shell itself (it wraps the shell's legs there, never cuts through them)."""
    al, ar = pos['ankle_l'], pos['ankle_r']
    bot_c = Vector((top_c.x, top_c.y - 0.03, 0.0))   # it hangs plumb, a little forward of its top
    # it flares: at the ground at least 1.15 x hip width and 1.4 x its top (never a column, never a pedestal)
    rx_b = max(1.15 * hip_half + 0.02, 1.4 * rx_t)
    ry_b = max(1.15 * hip_half * 0.85, 1.4 * ry_t)
    N, M = 72, 16
    verts = []
    ph = rng.uniform(0, 6.28)
    rings = []
    for j in range(M + 1):
        t = j / M
        z = z_top * (1 - t) + 0.02 * t
        c = top_c * (1 - t) + bot_c * t
        e = t ** 2.0
        rx = rx_t + (rx_b - rx_t) * e
        ry = ry_t + (ry_b - ry_t) * e
        pool = 0.0
        if j == M:
            pool, z = 0.08, 0.004
        ring = []
        for i in range(N):
            th = 2 * math.pi * i / N
            # long soft folds; their depth falls off toward the pool so no lobe rounds into a "foot"
            amp = (0.035 * math.sin(9 * th + ph) + 0.015 * math.sin(17 * th + 2 * ph)) * (0.4 + 0.6 * t) * \
                (1.0 - 0.6 * max(0.0, (t - 0.75) / 0.25))
            fold = 1 + amp
            ring.append((c.x + (rx * fold + pool) * math.cos(th), c.y + (ry * fold + pool) * math.sin(th), z))
        verts += ring
        rings.append((c.x, c.y, z, rx, ry))
    # the tuck: one ring 6 cm above the top, drawn in to 80 %, hidden inside the shell (no ledge at the top)
    tuck = [(top_c.x + rx_t * 0.8 * math.cos(2 * math.pi * i / N), top_c.y + ry_t * 0.8 * math.sin(2 * math.pi * i / N),
             z_top + 0.06) for i in range(N)]
    verts = tuck + verts
    M += 1
    faces = []
    for j in range(M):
        for i in range(N):
            a = j * N + i
            b = j * N + (i + 1) % N
            faces.append((a, b, b + N, a + N))
    return verts, faces, rings, z_top


def inside_bell(p, rings, margin=0.0):
    """Is a point inside the bell's elliptic section at its height (margin m inside the wall)?"""
    zs = [r[2] for r in rings]
    if p[2] > zs[0] or p[2] < zs[-1]:
        return True
    for k in range(len(rings) - 1):
        z0, z1 = rings[k][2], rings[k + 1][2]
        if z1 <= p[2] <= z0:
            t = (z0 - p[2]) / max(z0 - z1, 1e-9)
            cx, cy, _z, rx, ry = [rings[k][i] * (1 - t) + rings[k + 1][i] * t for i in range(5)]
            q = ((p[0] - cx) / max(rx - margin, 1e-3)) ** 2 + ((p[1] - cy) / max(ry - margin, 1e-3)) ** 2
            return q <= 1.0
    return True


def hem_cards(verts, N, M, rng, count=180, wind=(0.35, 0.0)):
    """Fibres as cards (KARALTI.md §3): short flat tapered tufts rooted on the last rings of the bell, leaning
    out and downwind, 3-7 cm long, 1.2 cm wide at the root (a 1 mm fibre is a tenth of a pixel at the game
    camera: only tufts can break the outline). Cards, not hair, so the engine pays the same."""
    V, F = [], []
    rows = [M - 1, M]
    for _ in range(count):
        j = rows[int(rng.integers(0, 2))]
        i = int(rng.integers(0, N))
        t = rng.uniform(0, 1)
        a = np.array(verts[j * N + i])
        b = np.array(verts[j * N + (i + 1) % N])
        root = a * (1 - t) + b * t
        c = np.array([np.mean([verts[j * N + k][0] for k in range(N)]),
                      np.mean([verts[j * N + k][1] for k in range(N)]), root[2]])
        out = root - c
        out[2] = 0
        out /= max(np.linalg.norm(out), 1e-6)
        L = rng.uniform(0.03, 0.07)
        d = out * 0.75 + np.array([wind[0], wind[1], 0.0]) * 0.4 + np.array([0, 0, rng.uniform(0.05, 0.35)])
        d /= np.linalg.norm(d)
        tang = np.cross(d, [0, 0, 1])
        tang /= max(np.linalg.norm(tang), 1e-6)
        wr = 0.012
        base = len(V)
        tip = root + d * L
        V += [tuple(root - tang * wr / 2), tuple(root + tang * wr / 2), tuple(tip + tang * wr * 0.15),
              tuple(tip - tang * wr * 0.15)]
        F.append((base, base + 1, base + 2, base + 3))
    return V, F


def ellipsoid(name, loc, size, mat, rot=None):
    me = bpy.data.meshes.new(name)
    ob = link(bpy.data.objects.new(name, me))
    import bmesh
    bm = bmesh.new()
    bmesh.ops.create_uvsphere(bm, u_segments=24, v_segments=12, radius=1.0)
    bm.to_mesh(me)
    bm.free()
    for p in me.polygons:
        p.use_smooth = True
    ob.location = loc
    ob.scale = size
    if rot is not None:
        ob.rotation_euler = rot
    ob.data.materials.append(mat)
    return ob


def cylinder(name, loc, r, h, mat, rot=(0, 0, 0)):
    bpy.ops.mesh.primitive_cylinder_add(vertices=32, radius=r, depth=h, location=loc, rotation=rot)
    ob = bpy.context.active_object
    ob.name = name
    ob.data.materials.append(mat)
    return ob


def head_cap(name, pos, r, h, mat, brim=0.0):
    """Rahmi's flat cloth cap; with brim > 0 a lower band brim m wider (the cap's step, KARALTI.md §6.1)."""
    ax = (pos['crown'] - pos['neck']).normalized()
    parts = []
    ob = cylinder(name, tuple(pos['crown'] + ax * 0.005), r, h, mat)
    ob.rotation_euler = Vector((0, 0, 1)).rotation_difference(ax).to_euler()
    bev = ob.modifiers.new('b', 'BEVEL'); bev.width = 0.012; bev.segments = 3
    for p in ob.data.polygons:
        p.use_smooth = True
    parts.append(ob)
    if brim:
        b = cylinder(name + '_brim', tuple(pos['crown'] - ax * (h * 0.5 - 0.006)), r + brim, 0.014, mat)
        b.rotation_euler = ob.rotation_euler.copy()
        bev = b.modifiers.new('b', 'BEVEL'); bev.width = 0.005; bev.segments = 2
        parts.append(b)
    return parts


# ---------------------------------------------------------------- materials

def principled(name, col, rough=0.8, spec=0.3, sheen=0.0):
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    b = m.node_tree.nodes['Principled BSDF']
    b.inputs['Base Color'].default_value = (*col, 1)
    b.inputs['Roughness'].default_value = rough
    b.inputs['Specular IOR Level'].default_value = spec
    if sheen:
        b.inputs['Sheen Weight'].default_value = sheen
    return m


# base albedo (linear) of the core and of the grazing rim (the velvet's pile catching the sky at its edge)
BASE = {'kadife': (0.15, 0.155, 0.18), 'tul': (0.08, 0.083, 0.098), 'tasvir': (0.15, 0.155, 0.18),
        'delik': (0.004, 0.004, 0.005)}
RIM = {'kadife': (0.95, 0.97, 1.0), 'tul': (0.3, 0.31, 0.36), 'tasvir': (0.45, 0.47, 0.53),
       'delik': (0.004, 0.004, 0.005)}


def karalti_material(kind, band=None, edge=0.0):
    """KARALTI.md §4. edge = proximity x 0.35 of a band flame (0 = no band flame near).
    `delik` is the hole control (a near-black figure, used only to show that the hole check fails it)."""
    m = bpy.data.materials.new('karalti_' + kind)
    m.use_nodes = True
    nt = m.node_tree
    N, L = nt.nodes, nt.links
    out = N['Material Output']
    b = N['Principled BSDF']
    tint = np.array(NIGHT_SHEEN)
    if band:
        tint = tint * (1 - edge) + np.array(BAND[band]) * edge
    rim = np.array(RIM[kind])
    if band and kind != 'delik':
        rim = rim * (1 - edge) + np.array(BAND[band]) * np.mean(rim) * edge * 1.6
    b.inputs['Roughness'].default_value = 1.0
    b.inputs['Specular IOR Level'].default_value = 0.0
    b.inputs['Sheen Weight'].default_value = {'kadife': 1.0, 'tul': 0.6, 'tasvir': 0.4, 'delik': 0.0}[kind]
    b.inputs['Sheen Roughness'].default_value = 0.35
    b.inputs['Sheen Tint'].default_value = (*tint, 1)
    lw = N.new('ShaderNodeLayerWeight')
    lw.inputs['Blend'].default_value = 0.5
    # velvet albedo ramp: core colour facing the camera, rim colour at grazing (pow 1.15: a 2-3 px rim at 1x)
    pwr = N.new('ShaderNodeMath'); pwr.operation = 'POWER'; pwr.inputs[1].default_value = 1.15
    L.new(lw.outputs['Facing'], pwr.inputs[0])
    mixc = N.new('ShaderNodeMix'); mixc.data_type = 'RGBA'
    mixc.inputs['A'].default_value = (*BASE[kind], 1)
    mixc.inputs['B'].default_value = (*rim, 1)
    L.new(pwr.outputs[0], mixc.inputs['Factor'])
    L.new(mixc.outputs['Result'], b.inputs['Base Color'])
    if kind in ('kadife', 'delik'):
        return m
    if kind == 'tul':
        pw = N.new('ShaderNodeMath'); pw.operation = 'POWER'; pw.inputs[1].default_value = 1.5
        L.new(lw.outputs['Facing'], pw.inputs[0])
        cov = N.new('ShaderNodeMapRange')
        cov.inputs['From Min'].default_value = 0.0; cov.inputs['From Max'].default_value = 1.0
        cov.inputs['To Min'].default_value = 0.66; cov.inputs['To Max'].default_value = 0.36
        L.new(pw.outputs[0], cov.inputs['Value'])
        geo = N.new('ShaderNodeNewGeometry')
        inv = N.new('ShaderNodeMath'); inv.operation = 'SUBTRACT'; inv.inputs[0].default_value = 1.0
        L.new(geo.outputs['Backfacing'], inv.inputs[1])
        mul = N.new('ShaderNodeMath'); mul.operation = 'MULTIPLY'
        L.new(cov.outputs['Result'], mul.inputs[0]); L.new(inv.outputs[0], mul.inputs[1])
        tr = N.new('ShaderNodeBsdfTransparent')
        tr.inputs['Color'].default_value = (0.92, 0.93, 0.96, 1)
        mix = N.new('ShaderNodeMixShader')
        L.new(mul.outputs[0], mix.inputs['Fac'])
        L.new(tr.outputs[0], mix.inputs[1]); L.new(b.outputs[0], mix.inputs[2])
        L.new(mix.outputs[0], out.inputs['Surface'])
        return m
    # tasvir: the light of a band flame behind it, passing through where the cloth is thin (grazing): an engine
    # back-light term fed by the core (nearest band flame x edge); emulated here, bounded below the pool
    pw3 = N.new('ShaderNodeMath'); pw3.operation = 'POWER'; pw3.inputs[1].default_value = 3.0
    L.new(lw.outputs['Facing'], pw3.inputs[0])
    em = N.new('ShaderNodeEmission')
    bc = BAND[band] if band else NIGHT_SHEEN
    em.inputs['Color'].default_value = (*bc, 1)
    sc_ = N.new('ShaderNodeMath'); sc_.operation = 'MULTIPLY'; sc_.inputs[1].default_value = 0.3 * edge
    L.new(pw3.outputs[0], sc_.inputs[0])
    L.new(sc_.outputs[0], em.inputs['Strength'])
    add = N.new('ShaderNodeAddShader')
    L.new(b.outputs[0], add.inputs[0]); L.new(em.outputs[0], add.inputs[1])
    L.new(add.outputs[0], out.inputs['Surface'])
    return m


KARALTI_OBJECTS = []
RIG_LOG = []


def no_shadow(ob):
    ob.visible_shadow = False   # FX-6: the karaltı throws no shadow
    KARALTI_OBJECTS.append(ob)


def fire_does_not_land():
    """KARALTI.md §4: evening fire never lights a karaltı's body (light linking: lamps exclude it).
    Its edge takes the band colour through the sheen tint and the rim instead (the core's `edge`, `band_colour`)."""
    coll = bpy.data.collections.new('karalti_excluded')
    for o in KARALTI_OBJECTS:
        coll.objects.link(o)
    for co in coll.collection_objects:
        co.light_linking.link_state = 'EXCLUDE'
    for o in bpy.context.scene.objects:
        if o.type == 'LIGHT' and o.data.type in ('POINT', 'SPOT'):
            o.light_linking.receiver_collection = coll


# ---------------------------------------------------------------- figures

LIVING_TABLES = {
    'rahmi': {'head': 'skin', 'neck': 'skin', 'torso': 'vest', 'uarm': 'shirt', 'farm': 'skin_flour',
              'hand': 'skin_flour', 'thigh': 'trousers', 'shin': 'trousers', 'foot': 'slipper'},
    'cevdet': {'head': 'skin', 'neck': 'shirt_w', 'torso': 'coat', 'uarm': 'coat', 'farm': 'coat',
               'hand': 'skin', 'thigh': 'coat', 'shin': 'trousers', 'foot': 'slipper'},
    'hilmi': {'head': 'skin', 'neck': 'shirt_w', 'torso': 'suit', 'uarm': 'suit', 'farm': 'suit',
              'hand': 'skin', 'thigh': 'suit', 'shin': 'suit', 'foot': 'slipper'},
    'meliha': {'head': 'skin', 'neck': 'skin', 'torso': 'navy', 'uarm': 'navy', 'farm': 'navy',
               'hand': 'skin', 'thigh': 'navy', 'shin': 'stocking', 'foot': 'slipper'},
}


def posed_person(kind, pose, hb, tag):
    """The person's own mesh, bound to its skeleton and posed by it. Returns (body object, armature, pos, rot,
    person). The armature check: Blender's deformed vertices against our own linear-blend skinning."""
    person = Person(kind)
    pos, rot = fk(person.spec, pose, hb)
    Ms = person.bone_matrices(pos, rot)
    arm = make_armature(person, f'{kind}_{tag}_rig')
    pose_armature(arm, person, Ms)
    body = bound_mesh(f'{kind}_{tag}_body', person.co, person.faces, person, person.W, arm)
    ev = evaluated_co(body)
    ref = person.skin_lbs(person.co, person.W, Ms)
    err = float(np.abs(ev - ref).max())
    lens0 = {bn: float(np.linalg.norm(b - a)) for (n, a, b, _l), bn in zip(person.segs, person.bones)}
    lens1 = {bn: float((pos[n] - pos[person.spec[n][0]]).length) for (n, _a, _b, _l), bn in
             zip(person.segs, person.bones)}
    scale_err = max(abs(lens0[k] - lens1[k]) for k in lens0)
    RIG_LOG.append({'figure': f'{kind}_{tag}', 'bones': len(person.bones), 'max_skin_error_m': round(err, 6),
                    'max_bone_length_change_m': round(scale_err, 6)})
    return body, arm, pos, rot, person, Ms


def make_living(kind, x, yaw, mats):
    pose, hb = living_pose(kind)
    body, arm, pos, rot, person, Ms = posed_person(kind, pose, hb, 'living')
    me = body.data
    cent_rest = np.array([np.mean(person.co[list(f)], axis=0) for f in person.faces])
    lab = np.array([person.label[f[0]] for f in person.faces], dtype=object)
    table = LIVING_TABLES[kind]
    names = sorted(set(table.values()) | {'white'})
    for n in names:
        me.materials.append(mats[n])
    nrm_rest = np.array([np.mean(person.no[list(f)], axis=0) for f in person.faces])
    knee_z0 = person.pos0['knee_l'].z
    for p, l, c, nr in zip(me.polygons, lab, cent_rest, nrm_rest):
        if kind == 'cevdet' and l == 'thigh' and c[2] < knee_z0 + 0.02:
            p.material_index = names.index('trousers')
        elif kind == 'rahmi' and l in ('torso', 'thigh') and nr[1] < -0.25 and 0.45 < c[2] < 1.32 \
                and abs(c[0]) < 0.2:
            p.material_index = names.index('white')   # the apron, chest to knee
        else:
            p.material_index = names.index(table[l])
    parts = [body, arm]
    h = pos['head']
    if kind == 'rahmi':
        parts += head_cap('cap', pos, 0.098, 0.06, mats['white'], brim=0.012)
    elif kind == 'cevdet':
        parts.append(ellipsoid('glasses', (h.x, h.y - 0.092, h.z + 0.045), (0.06, 0.012, 0.012), mats['glass']))
        parts.append(ellipsoid('ribbon', (pos['chest'].x + 0.07, pos['chest'].y - 0.105, pos['chest'].z - 0.04),
                               (0.012, 0.006, 0.035), mats['ribbon']))
    elif kind == 'meliha':
        # the dress's skirt to below the knee
        kz = (pos['knee_l'].z + pos['ankle_l'].z) / 2 + 0.06
        pz = pos['pelvis'].z
        parts.append(cylinder('skirt', (0, pos['pelvis'].y, (kz + pz) / 2), 0.17, pz - kz, mats['navy']))
        parts[-1].scale = (1.0, 0.8, 1.0)
    return place(parts, x, yaw)


def make_karalti(kind, x, yaw, mat, rng, report=None):
    pose, hb = pull_pose(kind)
    body, arm, pos, rot, person, Ms = posed_person(kind, pose, hb, 'karalti')
    cl = CLOTH[kind]
    sco_all, keep_rest = shell_rest(person)
    z_top = bell_top(pos, cl['bell'])
    posed = person.skin_lbs(sco_all, person.W, Ms)
    keep = keep_rest & (posed[:, 2] >= z_top - 0.03)       # the shell ends 3 cm inside the bell's top
    remap = -np.ones(len(keep), dtype=int)
    remap[keep] = np.arange(keep.sum())
    sfaces = [tuple(int(remap[i]) for i in f) for f in person.faces if all(keep[i] for i in f)]
    shell = bound_mesh(f'{kind}_k_shell', sco_all[keep], sfaces, person, person.W[keep], arm)
    bpy.data.objects.remove(body)          # the cloth covers the body entirely: only the shell is drawn
    shell.data.materials.append(mat)
    band = posed[keep & (posed[:, 2] < z_top + 0.02)]
    tc = Vector((float(band[:, 0].mean()), float(band[:, 1].mean()), z_top))
    rx_t = float(np.abs(band[:, 0] - tc.x).max())
    ry_t = float(np.abs(band[:, 1] - tc.y).max())
    q = float(np.sqrt(((band[:, 0] - tc.x) / rx_t) ** 2 + ((band[:, 1] - tc.y) / ry_t) ** 2).max())
    rx_t, ry_t = rx_t * q + 0.012, ry_t * q + 0.012       # the ellipse that holds every shell point there
    parts = [shell]
    if kind == 'rahmi':
        # the cap's flat crown and its band survive under the cloth: a 2 cm brim step (KARALTI.md §6.1)
        parts += head_cap('k_cap', pos, 0.098 + 0.02, 0.045, mat, brim=0.02)
    if kind == 'hilmi':
        # the station jacket over his left forearm, hanging (an object he carries, under the same cloth)
        w, e = pos['wrist_l'], pos['elbow_l']
        mid = (w + e) / 2
        parts.append(ellipsoid('k_jacket', (mid.x + 0.01, mid.y - 0.03, mid.z - 0.13), (0.06, 0.09, 0.17), mat))
    if kind == 'meliha':
        f, u, l = frame(rot, 'chest')
        c = pos['spine2'] + f * 0.17 + Vector((0, 0, 0.06))
        parts.append(ellipsoid('k_bundle', tuple(c), (0.15, 0.11, 0.16), mat))
    hip_half = person.spec['hip_l'][1][0] + person.spec['hip_l'][2][0]
    verts, faces, rings, z_top = bell_geometry(pos, hip_half, z_top, tc, rx_t, ry_t, rng)
    me = bpy.data.meshes.new(f'{kind}_k_bell')
    me.from_pydata(verts, [], faces)
    for p in me.polygons:
        p.use_smooth = True
    bl = link(bpy.data.objects.new(f'{kind}_k_bell', me))
    sub = bl.modifiers.new('sub', 'SUBSURF'); sub.levels = 1; sub.render_levels = 1
    bl.data.materials.append(mat)
    cv, cf = hem_cards(verts, 72, 17, rng)
    cme = bpy.data.meshes.new(f'{kind}_k_fibres')
    cme.from_pydata(cv, [], cf)
    cards = link(bpy.data.objects.new(f'{kind}_k_fibres', cme))
    cards.data.materials.append(mat)
    parts += [bl, cards]
    # the no-feet check (geometric): every shell vertex below the bell's top lies inside the bell, 1 cm in
    sev = evaluated_co(shell)
    below = sev[sev[:, 2] < z_top]
    out = [p for p in below if not inside_bell(p, rings, margin=0.0)]
    chk = {'figure': kind, 'bell_top_z': round(z_top, 3), 'shell_min_z': round(float(sev[:, 2].min()), 3),
           'shell_vertices_below_bell_top': int(len(below)), 'outside_bell': int(len(out)),
           'no_feet': len(out) == 0}
    if report is not None:
        report.append(chk)
    for p in parts:
        no_shadow(p)
    parts.append(arm)
    return place(parts, x, yaw)


def place(parts, x, yaw, y=0.0):
    root = link(bpy.data.objects.new('root', None))
    for p in parts:
        p.parent = root
    root.location = (x, y, 0)
    root.rotation_euler = (0, 0, math.radians(yaw))
    return root


def person_mats():
    return {
        'skin': principled('skin', hexlin('#8A6450'), 0.6, 0.3),
        'skin_flour': principled('skin_flour', hexlin('#B59C8C'), 0.8, 0.2),
        'vest': principled('vest', hexlin('#55565A'), 0.9, 0.2),
        'shirt': principled('shirt', hexlin('#C9C4B8'), 0.9, 0.2),
        'shirt_w': principled('shirt_w', hexlin('#D2CFC6'), 0.9, 0.2),
        'trousers': principled('trousers', hexlin('#2E2D2C'), 0.9, 0.2),
        'slipper': principled('slipper', hexlin('#141414'), 0.5, 0.4),
        'white': principled('white', hexlin('#D8D4CA'), 0.9, 0.2),
        'coat': principled('coat', hexlin('#5B4636'), 0.85, 0.2),
        'glass': principled('glass', hexlin('#2A2A2A'), 0.2, 0.6),
        'ribbon': principled('ribbon', hexlin('#0E0E0E'), 0.6, 0.2),
        'suit': principled('suit', hexlin('#5C5E60'), 0.85, 0.2),
        'navy': principled('navy', hexlin('#2C3448'), 0.85, 0.2),
        'stocking': principled('stocking', hexlin('#6B5A50'), 0.7, 0.2),
    }


# ---------------------------------------------------------------- the street and the hour

FLOOR_OBJECTS = []
LANTERN_GLASS = []


def street(hour, xs, behind=None, door_x=None):
    """The test street: wall, plinth, cobbles, a honey street lamp, a small lavender lantern per figure.
    behind: index of the figure whose lantern hangs behind it (the band-edge test); door_x: a shop door."""
    sc = bpy.context.scene
    world = bpy.data.worlds.new('w')
    sc.world = world
    world.use_nodes = True
    bg = world.node_tree.nodes['Background']
    # ART_DIRECTION P Saatli 05:17: zenith #182033 -> horizon #4A4A62, sky key #8FA3C8. 20:00 early October:
    # full night too, a shade bluer (blue hour has ended at ~19:40) and the town's lamps on.
    if hour == '05:17':
        sky, strength, moon = hexlin('#2A3554'), 0.55, (hexlin('#B7C3D9'), 0.035)
        lamp_e = 70     # before dawn: the street lamp is the only one still on; fewer windows
    else:
        sky, strength, moon = hexlin('#26355E'), 0.6, (hexlin('#B7C3D9'), 0.03)
        lamp_e = 140
    bg.inputs['Color'].default_value = (*sky, 1)
    bg.inputs['Strength'].default_value = strength
    wall = principled('limewash', hexlin('#D6D0C3'), 0.95, 0.1)
    cob = principled('cobble', hexlin('#5E5B55'), 0.75, 0.35)
    plinth = principled('plinth', hexlin('#8E877B'), 0.95, 0.1)
    bpy.ops.mesh.primitive_plane_add(size=1, location=(0, 0.5, 0))
    g = bpy.context.active_object; g.scale = (40, 14, 1); g.data.materials.append(cob)
    sub = g.modifiers.new('s', 'SUBSURF')
    sub.subdivision_type = 'SIMPLE'; sub.levels = 7; sub.render_levels = 7
    tex = g.modifiers.new('d', 'DISPLACE')
    t = bpy.data.textures.new('cob', 'VORONOI'); t.noise_scale = 0.12
    tex.texture = t; tex.strength = 0.012
    FLOOR_OBJECTS.append(g)
    bpy.ops.mesh.primitive_cube_add(size=1, location=(0, 1.6, 3.0))
    w = bpy.context.active_object; w.scale = (40, 0.4, 6.0); w.data.materials.append(wall)
    bpy.ops.mesh.primitive_cube_add(size=1, location=(0, 1.38, 0.3))
    pl = bpy.context.active_object; pl.scale = (40, 0.05, 0.6); pl.data.materials.append(plinth)
    sun = bpy.data.lights.new('moon', 'SUN'); sun.color = moon[0]; sun.energy = moon[1]; sun.angle = 0.02
    so = link(bpy.data.objects.new('moon', sun)); so.rotation_euler = (math.radians(55), 0, math.radians(35))
    lamp = bpy.data.lights.new('wall_lamp', 'POINT'); lamp.color = BAND['honey']; lamp.energy = lamp_e
    lamp.shadow_soft_size = 0.05
    link(bpy.data.objects.new('wall_lamp', lamp)).location = (sum(xs) / len(xs) - 0.2, -2.5, 4.2)
    if door_x is not None:
        wood = principled('door', hexlin('#6E5844'), 0.8, 0.2)
        frame_m = principled('door_frame', hexlin('#4A3B2E'), 0.8, 0.2)
        bpy.ops.mesh.primitive_cube_add(size=1, location=(door_x, 1.36, 1.05))
        d = bpy.context.active_object; d.scale = (0.9, 0.06, 2.1); d.data.materials.append(wood)
        for dx in (-0.5, 0.5):
            bpy.ops.mesh.primitive_cube_add(size=1, location=(door_x + dx, 1.30, 1.1))
            j = bpy.context.active_object; j.scale = (0.1, 0.1, 2.2); j.data.materials.append(frame_m)
        bpy.ops.mesh.primitive_cube_add(size=1, location=(door_x, 1.30, 2.25))
        j = bpy.context.active_object; j.scale = (1.1, 0.12, 0.12); j.data.materials.append(frame_m)
        bpy.ops.mesh.primitive_cube_add(size=1, location=(door_x, 1.15, 0.06))
        j = bpy.context.active_object; j.scale = (1.2, 0.35, 0.12); j.data.materials.append(plinth)
    # the small lavender lanterns: a glass that keeps its hue (low emission), an iron cap and tray, a pool
    glass = bpy.data.materials.new('lantern_glass'); glass.use_nodes = True
    # the glass is tinted deeper than its light (coloured glass), so at its low brightness it keeps its hue
    em = glass.node_tree.nodes.new('ShaderNodeEmission'); em.inputs['Strength'].default_value = 0.2
    em.inputs['Color'].default_value = (*hexlin('#6A50E0'), 1)
    glass.node_tree.links.new(em.outputs[0], glass.node_tree.nodes['Material Output'].inputs['Surface'])
    iron = principled('iron', hexlin('#1E1E20'), 0.6, 0.3)
    for k, x in enumerate(xs):
        if behind is not None and k == behind:
            loc = (x + 0.36, 0.5, 1.05)          # hung behind the figure's back, at chest height, half shown
        else:
            loc = (x - 0.45, 0.55, 0.32)
        ll = bpy.data.lights.new('lantern', 'POINT'); ll.color = BAND['lavender']; ll.energy = 4
        ll.shadow_soft_size = 0.04
        link(bpy.data.objects.new('lantern', ll)).location = loc
        bpy.ops.mesh.primitive_cube_add(size=1, location=loc)
        c = bpy.context.active_object; c.scale = (0.08, 0.08, 0.12); c.data.materials.append(glass)
        c.visible_shadow = False
        LANTERN_GLASS.append(c)
        for dz, sx in ((0.075, 0.11), (-0.07, 0.1)):
            bpy.ops.mesh.primitive_cube_add(size=1, location=(loc[0], loc[1], loc[2] + dz))
            cap = bpy.context.active_object; cap.scale = (sx, sx, 0.025); cap.data.materials.append(iron)
            cap.visible_shadow = False
        bpy.ops.mesh.primitive_cube_add(size=1, location=(loc[0], loc[1], loc[2] + 0.11))
        ring = bpy.context.active_object; ring.scale = (0.012, 0.012, 0.05); ring.data.materials.append(iron)


def game_camera(x_centre):
    """ART_DIRECTION 6.1: 21 m, 2.6 m high, looking at 1.9 m, vertical FOV 24.7 deg."""
    cam = bpy.data.cameras.new('cam')
    cam.sensor_fit = 'VERTICAL'
    cam.angle_y = math.radians(24.7)
    co = link(bpy.data.objects.new('cam', cam))
    co.location = (x_centre, -21.0, 2.6)
    d = Vector((x_centre, 0, 1.9)) - co.location
    co.rotation_euler = d.to_track_quat('-Z', 'Y').to_euler()
    bpy.context.scene.camera = co
    return co


# ---------------------------------------------------------------- measuring

def oklab(rgb):
    l = srgb_to_lin(rgb)
    L = 0.4122214708 * l[..., 0] + 0.5363325363 * l[..., 1] + 0.0514459929 * l[..., 2]
    M = 0.2119034982 * l[..., 0] + 0.6806995451 * l[..., 1] + 0.1073969566 * l[..., 2]
    S = 0.0883024619 * l[..., 0] + 0.2817188376 * l[..., 1] + 0.6299787005 * l[..., 2]
    l_, m_, s_ = np.cbrt(L), np.cbrt(M), np.cbrt(S)
    Lo = 0.2104542553 * l_ + 0.7936177850 * m_ - 0.0040720468 * s_
    a = 1.9779984951 * l_ - 2.4285922050 * m_ + 0.4505937099 * s_
    b = 0.0259040371 * l_ + 0.7827717662 * m_ - 0.8086757660 * s_
    return Lo, a, b


def oklab_L(rgb):
    return oklab(rgb)[0]


ID_FLOOR, ID_LANTERN = 14, 13


def render_masks(path, figures):
    """Cycles emission ids: figure k = (k+1)/16, the lantern glass 13/16, the floor 14/16, everything else 0."""
    sc = bpy.context.scene
    def emis(v):
        m = bpy.data.materials.new('id')
        m.use_nodes = True
        nt = m.node_tree
        e = nt.nodes.new('ShaderNodeEmission')
        e.inputs['Color'].default_value = (v, 0, 0, 1)
        nt.links.new(e.outputs[0], nt.nodes['Material Output'].inputs['Surface'])
        return m
    black = emis(0.0)
    for o in sc.objects:
        if o.type == 'MESH':
            if not o.material_slots:
                o.data.materials.append(black)
            for s in o.material_slots:
                s.material = black
    for o, v in [(o, ID_FLOOR) for o in FLOOR_OBJECTS] + [(o, ID_LANTERN) for o in LANTERN_GLASS]:
        mv = emis(v / 16.0)
        for s in o.material_slots:
            s.material = mv
    ids = {}
    for k, (name, root) in enumerate(figures):
        v = (k + 1) / 16.0
        ids[name] = k + 1
        mv = emis(v)
        for o in root.children_recursive:
            if o.type == 'MESH':
                for s in o.material_slots:
                    s.material = mv
    sc.world.node_tree.nodes['Background'].inputs['Strength'].default_value = 0.0
    sc.cycles.samples = 1
    sc.cycles.use_denoising = False
    sc.cycles.filter_width = 0.01
    sc.view_settings.view_transform = 'Standard'
    sc.render.filepath = path
    bpy.ops.render.render(write_still=True)
    return ids


def id_mask(msk, k):
    v = k / 16.0
    v = 12.92 * v if v <= 0.0031308 else 1.055 * v ** (1 / 2.4) - 0.055   # the PNG is sRGB-encoded
    return np.abs(msk - v) < 0.015


def silhouette_widths(m, knee_frac=0.27):
    """Row widths (px) of a silhouette above its knee line (knee_frac of the height up from the lowest row)."""
    rows = np.where(m.any(1))[0]
    top, bot = rows.min(), rows.max()
    knee = bot - int(round(knee_frac * (bot - top + 1)))
    ws = []
    for r in range(top, knee):
        c = np.where(m[r])[0]
        if len(c):
            ws.append(c.max() - c.min() + 1)
    ws = np.array(ws)
    return {'max_px': int(ws.max()), 'mean_px': round(float(ws.mean()), 1),
            'area_above_knee_px': int(m[top:knee].sum())}


def measure(img_path, mask_path, ids, px_per_m, living=None):
    """living: {karaltı name: its living person's name} for the width ratio (same yaw only)."""
    from PIL import Image
    from scipy import ndimage
    img = np.asarray(Image.open(img_path).convert('RGB')).astype(float) / 255.0
    msk = np.asarray(Image.open(mask_path).convert('RGB')).astype(float)[..., 0] / 255.0
    Lm, am, bm = oklab(img)
    any_fig = np.zeros(msk.shape, bool)
    for k in ids.values():
        any_fig |= id_mask(msk, k)
    floor = id_mask(msk, ID_FLOOR)
    lant = id_mask(msk, ID_LANTERN)
    out = {}
    for name, k in ids.items():
        m = id_mask(msk, k)
        if m.sum() < 10:
            out[name] = {'pixels': int(m.sum())}
            continue
        r_in = max(1, int(round(0.3 * px_per_m)))
        r_out = max(2, int(round(0.8 * px_per_m)))
        d_in = ndimage.binary_dilation(m, iterations=r_in)
        d_out = ndimage.binary_dilation(m, iterations=r_out)
        ring = d_out & ~d_in & ~any_fig & ~lant
        ring_wall = ring & ~floor        # the lanterns' and the lamp's floor pools are left out
        core = ndimage.binary_erosion(m, iterations=3)
        inner = ndimage.binary_erosion(m, iterations=1)
        rim = inner & ~core                                        # a 2 px rim, inside the antialiased edge
        body = Lm[ndimage.binary_erosion(m, iterations=1)] if inner.sum() > 10 else Lm[m]
        # fibres: pixels of the hem band that an opening of 2 px removes (thin things breaking the outline)
        rows = np.where(m.any(1))[0]
        hb0 = rows.max() - int(0.12 * (rows.max() - rows.min()))
        band = np.zeros_like(m); band[hb0:] = True
        opened = ndimage.binary_opening(m, iterations=2)
        fibre_px = int((m & ~opened & band).sum())
        rec = {
            'pixels': int(m.sum()), 'height_px': int(np.ptp(rows) + 1),
            'body_L_mean': round(float(body.mean()), 4), 'body_L_p05': round(float(np.percentile(body, 5)), 4),
            'body_L_p95': round(float(np.percentile(body, 95)), 4),
            'ring_L_mean': round(float(Lm[ring].mean()), 4),
            'ring_wall_L_mean': round(float(Lm[ring_wall].mean()), 4) if ring_wall.sum() > 10 else None,
            'delta_L': round(float(Lm[ring].mean() - body.mean()), 4),
            'delta_L_wall': round(float(Lm[ring_wall].mean() - body.mean()), 4) if ring_wall.sum() > 10 else None,
            'edge_minus_core_L': round(float(Lm[rim].mean() - Lm[core].mean()), 4) if core.sum() > 10 else None,
            'hem_fibre_px': fibre_px,
            'width_above_knee': silhouette_widths(m),
        }
        out[name] = rec
    if lant.sum() > 3:
        C = np.sqrt(am[lant] ** 2 + bm[lant] ** 2)
        out['_lantern_glass'] = {'pixels': int(lant.sum()), 'L_mean': round(float(Lm[lant].mean()), 3),
                                 'C_mean': round(float(C.mean()), 3)}
    for name, ref in (living or {}).items():
        if name in out and ref in out and 'width_above_knee' in out[name]:
            wl = out[ref]['width_above_knee']
            rec = out[name]
            w = rec['width_above_knee']
            rec['width_ratio_reference'] = ref
            rec['width_ratio_to_living'] = {'max': round(w['max_px'] / wl['max_px'], 2),
                                            'mean': round(w['mean_px'] / wl['mean_px'], 2)}
    return out


CONTRACT = {'floor': 0.04, 'upper_provisional': 0.28, 'p05_min': 0.06, 'edge_min': 0.05, 'width_ratio_max': 1.2}


def checks(meas, karalti_names, rig_feet):
    """The look's checks, each pass/fail with its number. The value contract is measured on the wall ring
    (pools left out). The upper bound is provisional until the blind 'hole' ladder answers (LOOKDEV_P1)."""
    res = {}
    feet = {r['figure']: r for r in rig_feet}
    for name in karalti_names:
        r = meas.get(name)
        if not r or 'delta_L_wall' not in r:
            continue
        dl = r['delta_L_wall'] if r['delta_L_wall'] is not None else r['delta_L']
        c = {
            'value_floor (dL_wall >= 0.04)': [dl, dl >= CONTRACT['floor']],
            'not_a_hole (p05 >= 0.06 and dL_wall <= 0.28)': [[r['body_L_p05'], dl],
                                                             r['body_L_p05'] >= CONTRACT['p05_min'] and
                                                             dl <= CONTRACT['upper_provisional']],
            'edge (edge - core >= 0.05)': [r['edge_minus_core_L'], (r['edge_minus_core_L'] or 0) >=
                                           CONTRACT['edge_min']],
            'hem_fibres_break_outline (px > 0)': [r['hem_fibre_px'], r['hem_fibre_px'] > 0],
        }
        if 'width_ratio_to_living' in r:
            wr = r['width_ratio_to_living']['max']
            c['width_ratio_max (<= 1.2, same yaw)'] = [wr, wr <= CONTRACT['width_ratio_max']]
        res[name] = c
    res['_no_feet_geometry'] = {k: [v['outside_bell'], v['no_feet']] for k, v in feet.items()}
    return res


# ---------------------------------------------------------------- shots

def setup_render(samples, threads=2):
    sc = bpy.context.scene
    sc.render.engine = 'CYCLES'
    sc.cycles.device = 'CPU'
    sc.cycles.samples = samples
    sc.cycles.use_denoising = True
    sc.render.threads_mode = 'FIXED'
    sc.render.threads = threads
    sc.cycles.max_bounces = 4
    sc.view_settings.view_transform = 'AgX'
    sc.view_settings.look = 'None'
    sc.render.image_settings.file_format = 'PNG'


def write_rig_json(path):
    """The skeleton of each proxy person (Lale rig names), its bind check, and the hem chains (KARALTI.md §3)."""
    out = {'format': 'karalti_proxy_rig_v1', 'note': 'proxy persons; bone = segment parent->joint named after '
           'the Lale rig (rigs/lale_draft.json); x_* are proxy helpers', 'persons': {}}
    for kind in SPECS:
        p = Person(kind)
        joints = []
        for (n, a, b, _l), bn in zip(p.segs, p.bones):
            par = p.spec[n][0]
            pb = next((BONE[m] for m, (pp, *_r) in p.spec.items() if m == par and pp), None)
            joints.append({'name': bn, 'parent': pb if pb else 'root', 'head': [round(float(v), 4) for v in a],
                           'tail': [round(float(v), 4) for v in b]})
        springs = [{'name': f'hem_{c:02d}', 'joints': [f'cloth_hem_{c:02d}_{j:02d}' for j in range(1, 5)],
                    'parent': 'pelvis', 'angle_deg': c * 45, 'stiffness': round((2 * math.pi * 0.55) ** 2, 2),
                    'damping': 0.35, 'gravity': 0.3, 'wind': 1.4, 'limit': 20} for c in range(8)]
        springs += [{'name': f'forearm_{s}_{c}', 'joints': [f'cloth_farm_{s}_{c}_01', f'cloth_farm_{s}_{c}_02'],
                     'parent': f'lowerarm_{s}', 'stiffness': round((2 * math.pi * 0.8) ** 2, 2), 'damping': 0.4,
                     'gravity': 0.3, 'wind': 1.0, 'limit': 15} for s in ('l', 'r') for c in (1, 2)]
        out['persons'][kind] = {'bones': joints, 'vertices': int(len(p.co)), 'cloth': CLOTH[kind],
                                'shell_offsets_m': SHELL, 'springs': springs,
                                'springs_status': 'named and parented only; the core solves them in phase 2'}
    with open(path, 'w') as f:
        json.dump(out, f, indent=1)


def main():
    argv = sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else sys.argv[1:]
    ap = argparse.ArgumentParser()
    ap.add_argument('--shot', default='materials', choices=['materials', 'pairs', 'lineup', 'rig'])
    ap.add_argument('--hour', default='20:00', choices=['20:00', '05:17'])
    ap.add_argument('--material', default='kadife')
    ap.add_argument('--out', required=True)
    ap.add_argument('--samples', type=int, default=32)
    ap.add_argument('--scale', type=float, default=1.0)
    ap.add_argument('--tiny', action='store_true')
    ap.add_argument('--masks-only', action='store_true')
    a = ap.parse_args(argv)
    bpy.ops.wm.read_factory_settings(use_empty=True)
    os.makedirs(os.path.dirname(os.path.abspath(a.out)), exist_ok=True)
    if a.shot == 'rig':
        write_rig_json(a.out + '.json')
        rng = np.random.default_rng(7)
        feet = []
        for k in SPECS:
            make_living(k, 0, 0, person_mats())
            make_karalti(k, 0, 0, karalti_material('kadife'), rng, feet)
        rec = json.load(open(a.out + '.json'))
        rec['bind_check'] = RIG_LOG
        rec['no_feet_check'] = feet
        json.dump(rec, open(a.out + '.json', 'w'), indent=1)
        print(json.dumps({'bind_check': RIG_LOG, 'no_feet_check': feet}, indent=1))
        return
    rng = np.random.default_rng(7)
    sp = 1.6
    figures, feet = [], []
    pm = person_mats()
    behind, door_x, living, kar = None, None, None, []
    if a.shot == 'materials':
        xs = [-2.0 * sp, -1.0 * sp, 0.0, 1.0 * sp, 2.0 * sp]
        living = {k: 'living_rahmi' for k in ('kadife', 'tul', 'tasvir', 'kontrol_delik')}
        figures.append(('living_rahmi', make_living('rahmi', xs[0], -55, pm)))   # the same yaw as the karaltılar
        for x, kind in zip(xs[1:4], ['kadife', 'tul', 'tasvir']):
            prox = 1 - 0.53 / 1.5 if kind != 'tasvir' else 1 - 0.45 / 1.5
            figures.append((kind, make_karalti('rahmi', x, -55, karalti_material(kind, 'lavender', 0.35 * prox),
                                               rng, feet)))
            feet[-1]['figure'] = kind
            kar.append(kind)
        figures.append(('kontrol_delik', make_karalti('rahmi', xs[4], -55, karalti_material('delik'), rng, feet)))
        feet[-1]['figure'] = 'kontrol_delik'
        kar.append('kontrol_delik')
        behind = 3
    elif a.shot == 'pairs':
        xs = [-1.5 * sp, -0.5 * sp, 0.6 * sp, 1.6 * sp]
        living = {'karalti_rahmi': 'living_rahmi'}    # Cevdet's karaltı stands at another yaw: no ratio
        figures.append(('living_rahmi', make_living('rahmi', xs[0], -90, pm)))
        figures.append(('karalti_rahmi', make_karalti('rahmi', xs[1], -90,
                                                      karalti_material(a.material, 'lavender', 0.23), rng, feet)))
        figures.append(('living_cevdet', make_living('cevdet', xs[2], -90, pm)))
        # Cevdet's karaltı at his door: turned to the door (yaw 145: away from us, toward the wall and screen left)
        k_root = make_karalti('cevdet', xs[3], 145, karalti_material(a.material, 'rose', 0.2), rng, feet)
        k_root.location = (xs[3] + 0.05, 0.78, 0)
        figures.append(('karalti_cevdet', k_root))
        kar = ['karalti_rahmi', 'karalti_cevdet']
        door_x = xs[3] - 0.15
    else:   # lineup: four karaltılar, then four living, side view, masks only
        kinds = ['rahmi', 'cevdet', 'hilmi', 'meliha']
        xs = [(-3.5 + k) * 1.3 for k in range(8)]
        for k, kind in enumerate(kinds):
            figures.append(('karalti_' + kind, make_karalti(kind, xs[k], -90, karalti_material('kadife'), rng, feet)))
        for k, kind in enumerate(kinds):
            figures.append(('living_' + kind, make_living(kind, xs[4 + k], -90, pm)))
        a.masks_only = True
    street(a.hour, xs, behind=behind, door_x=door_x)
    fire_does_not_land()
    xc = sum(xs) / len(xs)
    game_camera(xc)
    beauty_samples = 4 if a.tiny else a.samples
    setup_render(beauty_samples)
    sc = bpy.context.scene
    W, H = (480, 270) if a.tiny else (int(1920 * a.scale), int(1080 * a.scale))
    sc.render.resolution_x, sc.render.resolution_y = W, H
    sc.render.use_border = True
    sc.render.use_crop_to_border = True
    half_w = (max(xs) - min(xs) + 2.6) / 2 * 117 / 1920
    sc.render.border_min_x, sc.render.border_max_x = max(0.0, 0.5 - half_w), min(1.0, 0.5 + half_w)
    sc.render.border_min_y, sc.render.border_max_y = (1080 - 810) / 1080, (1080 - 425) / 1080
    if not a.masks_only:
        sc.render.filepath = os.path.abspath(a.out + '.png')
        bpy.ops.render.render(write_still=True)
    ids = render_masks(os.path.abspath(a.out + '_mask.png'), figures)
    from PIL import Image
    mk = Image.open(a.out + '_mask.png').convert('RGB')
    s = 1.0 / a.scale if not a.tiny else 1.0
    rec = {'shot': a.shot, 'hour': a.hour, 'material': a.material, 'samples': beauty_samples,
           'resolution': [W, H], 'scale': a.scale, 'rig_bind_check': RIG_LOG, 'no_feet_check': feet,
           'note': 'OKLab L. ring = 0.3-0.8 m round the silhouette excluding figures and lantern glass; '
                   'ring_wall also excludes the floor (the lamps\' pools); delta = ring - body. edge_minus_core = '
                   'a 2 px inner rim minus the core (3 px in). width_above_knee: rows above 27 % of the height.'}
    if a.masks_only:
        if a.scale > 1.0:
            mk.resize((round(mk.width * s), round(mk.height * s)), Image.NEAREST).save(a.out + '_mask_1x.png')
        msk = np.asarray(Image.open(a.out + ('_mask_1x.png' if a.scale > 1.0 else '_mask.png')).convert('RGB'))
        msk = msk.astype(float)[..., 0] / 255.0
        rec['figures'] = {}
        for name, k in ids.items():
            m = id_mask(msk, k)
            rows = np.where(m.any(1))[0]
            rec['figures'][name] = {'pixels': int(m.sum()), 'height_px': int(np.ptp(rows) + 1) if len(rows) else 0,
                                    'width_above_knee': silhouette_widths(m) if len(rows) else None}
        rec['ids'] = ids
    else:
        im = Image.open(a.out + '.png').convert('RGB')
        if a.scale > 1.0 and not a.tiny:
            im.resize((round(im.width * s), round(im.height * s)), Image.LANCZOS).save(a.out + '_1x.png')
            mk.resize((round(mk.width * s), round(mk.height * s)), Image.NEAREST).save(a.out + '_mask_1x.png')
            meas = measure(a.out + '_1x.png', a.out + '_mask_1x.png', ids, 117, living)
        else:
            meas = measure(a.out + '.png', a.out + '_mask.png', ids, 117 * (W / 1920), living)
        rec['figures'] = meas
        rec['checks'] = checks(meas, kar, feet)
        rec['contract'] = CONTRACT
        rec['ids'] = ids
    with open(a.out + '.json', 'w') as f:
        json.dump(rec, f, indent=1, default=lambda o: bool(o) if isinstance(o, np.bool_) else str(o))
    print(json.dumps(rec, indent=1, default=lambda o: bool(o) if isinstance(o, np.bool_) else str(o)))


if __name__ == '__main__':
    main()
