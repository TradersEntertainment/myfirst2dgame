"""test_solve.py - the portable solve's checks and its three test poses (the numbers a C++ twin must reproduce).

    /opt/sunturn/venv/bin/python pipeline/body/test_solve.py            # check against pipeline/body/test_poses.json
    /opt/sunturn/venv/bin/python pipeline/body/test_solve.py --write    # (re)write test_poses.json from the record

Inputs are in the repository: rest_h1.json (the figure's rest pose in scene space, written by wear.py rest) and, in
test_poses.json, three of the lab's frames of the showpiece record (step 31 standing, step 126 the strike's contact,
step 280 the run) with the solve's expected output for the bones a reader checks first.
Checks: every rotation proper and orthonormal; every bone keeps its rest length; the feet reach the lab's ankles and
the hands the lab's wrists / grips (or the shortfall is reported); the rest pose of the lab's own proportions,
fed back, returns the rest rotations of the torso; and the expected numbers to 1e-5.
"""
import json
import math
import os
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import solve  # noqa: E402

REST = os.path.join(HERE, 'rest_h1.json')
POSES = os.path.join(HERE, 'test_poses.json')
STEPS = (31, 126, 280)
SHOW = ('pelvis', 'spine_05', 'head', 'thigh_l', 'calf_l', 'foot_l', 'thigh_r', 'calf_r', 'foot_r',
        'upperarm_l', 'lowerarm_l', 'hand_l', 'upperarm_r', 'lowerarm_r', 'hand_r')


def det(m):
    return (m[0] * (m[4] * m[8] - m[5] * m[7]) - m[1] * (m[3] * m[8] - m[5] * m[6]) + m[2] * (m[3] * m[7] - m[4] * m[6]))


def check_frame(rest, lab, pos, rot, info):
    bad = []
    for i, r in enumerate(rot):
        rr = solve.m_mul(r, solve.m_t(r))
        if max(abs(rr[k] - solve.IDENT[k]) for k in range(9)) > 1e-5 or abs(det(r) - 1.0) > 1e-5:
            bad.append('not a rotation: ' + rest.bones[i]['name'])
        p = rest.parent[i]
        if p > 0:                                  # (the root stays at the origin: the engine's actor carries her)
            l0 = solve.length(solve.sub(rest.head[i], rest.head[p]))
            l1 = solve.length(solve.sub(pos[i], pos[p]))
            if abs(l0 - l1) > 1e-5:
                bad.append('length changed: %s %.6f -> %.6f' % (rest.bones[i]['name'], l0, l1))
    ix = rest.index
    up = rest.ankle_h - solve.LAB_ANKLE_H
    for s, k in solve.SIDES:
        want = solve.add(lab['ankle'][k], (0.0, up, 0.0))
        miss = solve.length(solve.sub(pos[ix['foot_' + s]], want))
        if miss > 1e-4 + info['short'].get('thigh_' + s, 0.0):
            bad.append('foot_%s misses its ankle by %.4f' % (s, miss))
        tgt = lab['grip'][k] if lab['on_pole'][k] else lab['hand'][k]
        want = solve.add(tgt, (0.0, info['drop'], 0.0))
        miss = solve.length(solve.sub(pos[ix['hand_' + s]], want))
        if miss > 1e-4 + info['short'].get('upperarm_' + s, 0.0):
            bad.append('hand_%s misses its target by %.4f' % (s, miss))
    return bad


def rest_check(rest):
    """The lab's skeleton built standing upright from the figure's own rest joints: the torso must come back as rest."""
    h = {b['name']: tuple(b['head']) for b in rest.bones}
    mid = rest.hip_mid
    lab = {'pelvis': solve.sub(mid, (0.0, rest.hip_h - solve.LAB_HIP_H, 0.0))}
    lab['waist'] = solve.add(lab['pelvis'], (0.0, 0.09, 0.0))
    lab['chest'] = solve.add(lab['waist'], (0.0, 0.15, 0.0))
    lab['neck'] = solve.add(lab['chest'], (0.0, 0.21, 0.0))
    lab['head'] = solve.add(lab['neck'], (0.0, 0.19, 0.0))
    lab['head_yaw'] = 0.0
    lab['hip_height'] = solve.LAB_HIP_H
    drop = rest.hip_h - solve.LAB_HIP_H
    for key, bone, ofs in (('hip', 'thigh', solve.LAB_ANKLE_H - rest.ankle_h), ('knee', 'calf', solve.LAB_ANKLE_H - rest.ankle_h),
                           ('ankle', 'foot', solve.LAB_ANKLE_H - rest.ankle_h),
                           ('toe', 'ball', 0.0), ('shoulder', 'upperarm', -drop), ('elbow', 'lowerarm', -drop), ('hand', 'hand', -drop)):
        lab[key] = [solve.add(h[bone + '_l'], (0.0, ofs, 0.0)), solve.add(h[bone + '_r'], (0.0, ofs, 0.0))]
    lab['grip'] = lab['hand']
    lab['on_pole'] = [False, False]
    lab['pole_foot'], lab['pole_tip'] = (0.0, 0.0, 0.0), (0.0, 1.0, 0.0)
    pos, rot, info = solve.solve(rest, lab)
    worst = 0.0
    for name in ('pelvis', 'spine_03', 'spine_05', 'head', 'thigh_l', 'calf_r', 'upperarm_l', 'lowerarm_r'):
        i = rest.index[name]
        rr = solve.m_mul(rot[i], solve.m_t(rest.rot[i]))
        ang = math.degrees(math.acos(max(-1.0, min(1.0, (rr[0] + rr[4] + rr[8] - 1.0) / 2.0))))
        worst = max(worst, ang)
        print('  rest in, rest out: %-11s turned %.3f deg from rest' % (name, ang))
    return worst


def expected(rest, lab):
    pos, rot, info = solve.solve(rest, lab)
    out = {}
    for name in SHOW:
        i = rest.index[name]
        d = solve.m_mul(rot[i], solve.m_t(rest.rot[i]))          # the delta from rest: what the engine applies
        out[name] = {'pos': [round(c, 6) for c in pos[i]], 'quat_wxyz': [round(c, 6) for c in solve.m_to_quat(rot[i])],
                     'delta_wxyz': [round(c, 6) for c in solve.m_to_quat(d)]}
    i = rest.index['hand_r']
    up, uq = solve.to_unreal(pos[i], solve.m_mul(rot[i], solve.m_t(rest.rot[i])))
    out['hand_r_unreal'] = {'pos_cm': [round(c, 4) for c in up], 'delta_wxyz': [round(c, 6) for c in solve.m_to_quat(uq)]}
    out['drop'] = round(info['drop'], 6)
    out['short'] = {k: round(v, 6) for k, v in info['short'].items()}
    return out, (pos, rot, info)


def main():
    with open(REST) as f:
        rest = solve.Rest(json.load(f))
    if '--write' in sys.argv:
        import figure
        d = json.loads(subprocess.check_output([figure.DUMP_TOOL, figure.RECORD, '--from', str(STEPS[0]), '--to',
                                                str(STEPS[-1]), '--every', '1']))
        frames = {f['step']: f for f in d['frames']}
        poses = []
        for s in STEPS:
            k = frames[s]['sk']
            lab = {key: k[key] for key in ('pelvis', 'waist', 'chest', 'neck', 'head', 'hip', 'knee', 'ankle', 'toe', 'shoulder',
                                          'elbow', 'hand', 'grip', 'head_yaw', 'pole_foot', 'pole_tip', 'hip_height')}
            lab['on_pole'] = [bool(v) for v in k['on_pole']]
            exp, _ = expected(rest, lab)
            poses.append({'step': s, 'lab': lab, 'expect': exp})
        with open(POSES, 'w') as f:
            json.dump({'rest': 'rest_h1.json', 'poses': poses}, f, indent=1)
        print('written', POSES)
    with open(POSES) as f:
        poses = json.load(f)['poses']
    fails = 0
    worst = rest_check(rest)
    if worst > 0.5:
        print('FAIL: the rest pose does not come back (%.3f deg)' % worst)
        fails += 1
    for p in poses:
        lab = p['lab']
        got, (pos, rot, info) = expected(rest, lab)
        bad = check_frame(rest, lab, pos, rot, info)
        for name, e in p['expect'].items():
            if name in ('drop', 'short'):
                continue
            g = got[name]
            for key in e:
                if max(abs(a - b) for a, b in zip(e[key], g[key])) > 1e-5:
                    bad.append('%s.%s differs: %s vs %s' % (name, key, e[key], g[key]))
        print('step %d: %s; drop %.4f m; shortfalls %s' % (p['step'], 'ok' if not bad else 'FAIL', info['drop'],
                                                            {k: round(v, 4) for k, v in info['short'].items() if v > 0}))
        for b in bad:
            print('   ', b)
        fails += len(bad)
    print('all checks passed' if fails == 0 else '%d failures' % fails)
    return 1 if fails else 0


if __name__ == '__main__':
    sys.exit(main())
