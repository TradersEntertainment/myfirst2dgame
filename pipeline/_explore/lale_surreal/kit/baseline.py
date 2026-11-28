"""The realistic round-1 finalist "h" through the same frames (the baseline).

The figure is loaded and posed with the character studio (pipeline/character: stage.load_figure,
pose.prepare, pose.apply), which another team is editing: this script imports it at run time and is
only as stable as that code. The poses are NOT the studio's pose files: each kit pose of joints.py is
converted to the studio's pose format (pelvis offset and bow, head bow, IK targets and poles for the
wrists and ankles, toe pitch), so the baseline stands in exactly the poses the designers' figures do.
The generated rig and its generated skin weights are used uncorrected.

    cd pipeline/_explore/lale_surreal
    nice -n 10 /opt/sunturn/venv/bin/python -m kit.baseline --out ../../../previews/character/surreal/_baseline
"""
import argparse
import math
import sys
from pathlib import Path

import bpy
from mathutils import Vector

try:
    from . import frames, joints
except ImportError:
    import frames
    import joints

REPO = Path(frames.REPO)
H_DIR = REPO / 'pipeline' / '_explore' / 'lale_round1' / 'lale_r1_h'
sys.path.insert(0, str(REPO / 'pipeline'))
from character import pose as posemod  # noqa: E402  (the studio; imported, never edited)
from character import stage  # noqa: E402

LOG = []


def _fig(v):
    """kit (x fwd, y left, z up) -> studio figure axes (x her left, y her back, z up)."""
    return [round(v[1], 4), round(-v[0], 4), round(v[2], 4)]


def studio_pose(name):
    P = joints.POSES[name]
    R = joints.rest_joints()
    off = [P['pelvis'][i] - R['pelvis'][i] for i in range(3)]
    d = {'format': 'sunturn-pose/1', 'id': 'kit_' + name, 'height_m': 1.66, 'left_is_plus_x': True,
         'pelvis': {'offset': _fig(off), 'turn': [P['lean'], 0, 0]},
         'turn': [['neck_01', [P['head'] * 0.5, 0, 0]], ['head', [P['head'] * 0.5, 0, 0]]],
         'ik': [], 'after': []}
    for end in ('foot_l', 'foot_r', 'hand_l', 'hand_r'):
        t, p = P['ik'][end]
        d['ik'].append({'bone': end, 'target': _fig(t), 'pole': _fig(p)})
    for s in ('l', 'r'):
        if P['toe'][s]:
            d['after'].append(['foot_' + s, [-P['toe'][s], 0, 0]])
    if name in ('stand', 'turn', 'kneel'):
        d['flat_feet'] = True
    if name == 'jump':
        J = joints.pose_joints(name)
        d['ground'] = {'lift': round(min(J['toe_l'][2], J['toe_r'][2], J['foot_l'][2] - 0.1, J['foot_r'][2] - 0.1), 3)}
    return d


def build(pose):
    rig = str(H_DIR / 'rigged.glb')
    F = stage.load_figure(rig, rig, 1.66, None, name='h')
    posemod.prepare(F)
    log = []
    posemod.apply(F, studio_pose(pose), log)
    stage.set_yaw(F, 90.0)                    # studio front -Y -> kit front +X
    LOG.extend(['%s: %s' % (pose, l) for l in log])
    J = joints.pose_joints(pose)
    P = joints.POSES[pose]
    info = {}
    grips = {h: Vector(posemod.grip_world(F, h)) for h in ('hand_l', 'hand_r')}
    if 'pole' in P:
        pp = P['pole']
        dvec = Vector(pp['dir']).normalized()
        g = grips[pp['hand']]
        at = g.z / max(dvec.z, 1e-6) if pp['grip_at'] == 'ground' else pp['grip_at']
        butt = g - dvec * at
        frames.pole_prop(tuple(butt), tuple(butt + dvec * 1.80))
    elif 'pole_butt' in J:
        frames.pole_prop(J['pole_butt'], J['pole_tip'])
    if pose == 'kneel':
        g = grips['hand_r']
        towards = Vector(P['match']['towards'])
        info['match'] = tuple(g + (towards - g).normalized() * P['match']['flame_beyond_grip'])
    return info


def main(argv=None):
    ap = argparse.ArgumentParser()
    ap.add_argument('--out', required=True)
    ap.add_argument('--quality', default='draft')
    ap.add_argument('--only', default='')
    a = ap.parse_args(argv)
    rec = frames.render_all(build, {'id': 'baseline_h', 'label': 'karşılaştırma: gerçekçi 1. tur finalisti "h" (Sade) / realistic baseline'},
                            a.out, quality=a.quality, only=[s for s in a.only.split(',') if s] or None)
    print('TOTAL', rec['total_s'], rec['render_s'])
    for l in LOG[-40:]:
        print('  studio:', l)


if __name__ == '__main__':
    main(sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else None)
