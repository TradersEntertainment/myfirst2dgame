"""measures.py - her measures as the lab takes them (body stage 1, item 2): a printout.

    /opt/sunturn/venv/bin/python pipeline/body/measures.py [pipeline/body/rest_<tag>.json]

The lab reads them itself at run time from the figure's rest file (st_lab_body.cpp figure_measures_of; feel_tool
--body <rest.json>; the game: FeelLab::set_figure_measures): no number of a figure is written into the code. This
script applies the same rules in Python, to print the table beside pass O's figure:
- the leg: thigh = |calf - thigh| (the joints); ankle = the ankle joints' height above the soles; the lab's SHIN is
  her rest hip height minus thigh and ankle, so that the lab's whole straight leg is exactly her hip height: the
  solve's lowering of the pelvis is then 0, and her own shin (3 mm longer, her legs stand a little apart at rest)
  always reaches where the lab's does.
- the arms: upper arm and forearm, the SHORTER of her two sides: every point the lab's hand reaches, both of hers reach.
- the trunk: pelvis_up = spine_01 above the hip joints; waist = spine_04 above spine_01 (the chest's pivot);
  chest = neck_01 above spine_04 (the neck's base); neck = head above neck_01; shoulders: half their spacing, how
  far below the neck's base and how far behind spine_04 (along her forward) they sit.
- leg_scale = her leg / 0.99 (pass O's): the lab's pose channels of hip height and hip ahead are authored in pass O's
  metres and multiplied by it.
The head (its centre above the neck's top, its radius) and the foot's heel / ball / toe stay the lab's: they only
draw the capsules and aim the foot.
"""
import json
import math
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(os.path.dirname(HERE))
REST = os.path.join(HERE, 'rest_h1.json')
LAB_LEG_PASS_O = 0.99


def measures(rest):
    h = {b['name']: b['head'] for b in rest['bones']}

    def dist(a, b):
        return math.sqrt(sum((h[a][i] - h[b][i]) ** 2 for i in range(3)))

    def avg(f):
        return 0.5 * (f('l') + f('r'))
    hip_h = rest['hip_h']
    ankle_h = rest['ankle_h']
    thigh = avg(lambda s: dist('thigh_' + s, 'calf_' + s))
    m = {}
    m['thigh_len'] = thigh
    m['shin_len'] = hip_h - thigh - ankle_h
    m['ankle_h'] = ankle_h
    m['hip_half'] = 0.5 * abs(h['thigh_l'][2] - h['thigh_r'][2])
    m['upper_arm_len'] = min(dist('upperarm_l', 'lowerarm_l'), dist('upperarm_r', 'lowerarm_r'))
    m['forearm_len'] = min(dist('lowerarm_l', 'hand_l'), dist('lowerarm_r', 'hand_r'))
    m['pelvis_up'] = h['spine_01'][1] - hip_h
    m['waist_len'] = h['spine_04'][1] - h['spine_01'][1]
    m['chest_len'] = h['neck_01'][1] - h['spine_04'][1]
    m['neck_len'] = h['head'][1] - h['neck_01'][1]
    sh_y = 0.5 * (h['upperarm_l'][1] + h['upperarm_r'][1])
    sh_x = 0.5 * (h['upperarm_l'][0] + h['upperarm_r'][0])
    m['shoulder_half'] = 0.5 * abs(h['upperarm_l'][2] - h['upperarm_r'][2])
    m['shoulder_down'] = h['neck_01'][1] - sh_y
    m['shoulder_back'] = h['spine_04'][0] - sh_x
    m['leg_scale'] = hip_h / LAB_LEG_PASS_O
    m['hip_h'] = hip_h
    return m


PASS_O = {'thigh_len': 0.46, 'shin_len': 0.45, 'ankle_h': 0.08, 'hip_half': 0.085, 'upper_arm_len': 0.28, 'forearm_len': 0.25,
          'pelvis_up': 0.09, 'waist_len': 0.15, 'chest_len': 0.21, 'neck_len': 0.09, 'shoulder_half': 0.17, 'shoulder_down': 0.04,
          'shoulder_back': 0.0, 'leg_scale': 1.0, 'hip_h': 0.99}


def main():
    path = sys.argv[1] if len(sys.argv) > 1 else REST
    with open(path) as f:
        rest = json.load(f)
    m = measures(rest)
    print('%-14s %8s %8s' % ('', 'figure', 'pass O'))
    for k, v in m.items():
        print('%-14s %8.4f %8.4f' % (k, v, PASS_O[k]))
    return 0


if __name__ == '__main__':
    sys.exit(main())
