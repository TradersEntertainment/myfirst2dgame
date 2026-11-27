"""Write Sunturn/Content/Sunturn/Data/probe_kf1.json (the shell probe format, read by
Shell/SunturnProbe.cpp) from scene.json.

The probe's built-in figure stands at x = -3 and its built-in lantern post at x = 6 in probe
coordinates, so the whole KF1 scene is SHIFTED by dx = -106.0 m in x (the workshop door's centre,
scene x 106.15, lands at probe x 0.15); y and z are unchanged. The built-in lantern post is moved
out of both frames (probe x 14, z 6). Statics only: every placement of scene.json becomes a static
(characters and animals as their posed static meshes). Rotations: yaw as in scene.json; the probe's
roll turns +X toward +Y (counter-clockwise as seen from the camera), the opposite sense of
scene.json's roll, so roll is negated. The block "kf1" carries what the current shell cannot read yet
(lights, cameras, fog, grade): docs/handoff/briefs/kf1_pc_round.md says what to add.
"""
import json
import math
import os

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.normpath(os.path.join(HERE, '..', '..', '..'))
DX = -106.0


def resolve(pl, by_name):
    if 'parent' not in pl:
        return pl
    par = by_name[pl['parent']]
    a = math.radians(par.get('yaw', 0.0))
    lx, ly, lz = pl['local']
    out = dict(pl)
    out['pos'] = [par['pos'][0] + lx * math.cos(a) - lz * math.sin(a), par['pos'][1] + ly,
                  par['pos'][2] + lx * math.sin(a) + lz * math.cos(a)]
    out['yaw'] = par.get('yaw', 0.0) + pl.get('yaw', 0.0)
    return out


def r4(v):
    return round(float(v), 4)


def main():
    with open(os.path.join(HERE, 'scene.json')) as f:
        sc = json.load(f)
    by = {p['name']: p for p in sc['placements']}
    statics = []
    for pl in sc['placements']:
        p = resolve(pl, by)
        st = {'asset': p['asset'], 'pos': [r4(p['pos'][0] + DX), r4(p['pos'][1]), r4(p['pos'][2])]}
        if p.get('yaw'):
            st['yaw'] = r4(p['yaw'])
        if p.get('roll'):
            st['roll'] = r4(-p['roll'])
        if p.get('pitch'):
            st['pitch'] = r4(p['pitch'])
        s = p.get('scale', 1.0)
        if s != 1.0:
            st['scale'] = [r4(s)] * 3 if isinstance(s, (int, float)) else [r4(v) for v in s]
        if p.get('cameras'):
            st['note'] = 'frame %s only (foreground framer near that lens)' % '/'.join(p['cameras'])
        statics.append(st)

    def shift(v):
        return [r4(v[0] + DX), r4(v[1]), r4(v[2])]
    lights = []
    for L in sc['lights']:
        d = dict(L)
        if 'pos' in d:
            d['pos'] = shift(d['pos'])
        lights.append(d)
    cams = {}
    for k, C in sc['cameras'].items():
        c = dict(C)
        c['pos'] = shift(C['pos'])
        c['look_at'] = shift(C['look_at'])
        cams[k] = c
    probe = {
        'version': 1,
        'about': 'KF1 - Saatli, 05:17, dedenin feneri (pipeline/previz/kf1/scene.json shifted by dx = -106 m: the workshop '
                 'door at probe x 0.15). Statics only; characters are posed static meshes. Load with -SunturnProbeFile=probe_kf1. '
                 'The "kf1" block (lights, cameras, fog, grade) is not read by the current shell: see '
                 'docs/handoff/briefs/kf1_pc_round.md.',
        'start_hour': r4(sc['hour']['sky']),
        'texts': {'title': 'SAATLİ · 05:17', 'hand_line': ''},
        'lantern': {'x': 14.0, 'z': 6.0, 'cd': 0.0},
        'lokum_light_cd': 6.0,
        'statics': statics,
        'kf1': {'shift_x': DX, 'lights': lights, 'cameras': cams, 'atmosphere': sc['atmosphere'],
                'grade': sc['grade'], 'hour': sc['hour'],
                'runtime_materials': {p['name']: {k: p[k] for k in ('glass', 'emit') if k in p}
                                      for p in sc['placements'] if 'glass' in p or 'emit' in p}},
    }
    out = os.path.join(REPO, 'Sunturn', 'Content', 'Sunturn', 'Data', 'probe_kf1.json')
    with open(out, 'w', encoding='utf-8') as f:
        json.dump(probe, f, indent=1, ensure_ascii=False)
        f.write('\n')
    print('wrote', out, len(statics), 'statics')


if __name__ == '__main__':
    main()
