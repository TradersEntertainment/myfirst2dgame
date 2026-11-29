"""reach.py - the solve's pelvis lowering and the limbs' shortfalls over the showpiece, the lab's own figure (pass O's
measures) against the lab with the figure's measures (body stage 1, item 2), from `feel_tool dump-bones`.

    /opt/sunturn/venv/bin/python pipeline/body/reach.py [--body pipeline/body/rest_<tag>.json] [--tool native/demo/build/gcc20/feel_tool]

Prints, for both labs: at rest (step 31, and every step she has stood still for a second), over the eight strips'
steps of native/demo/draw_breath.py and over the whole record: the largest lowering and each limb's largest
shortfall (metres) and where it falls.
"""
import argparse
import json
import os
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import figure  # noqa: E402

LIMBS = ('leg_l', 'leg_r', 'arm_l', 'arm_r')
STRIPS = {1: (116, 260), 2: (268, 556), 3: (1196, 1580), 4: (1716, 1900), 5: (116, 162), 6: (286, 380), 7: (1198, 1290), 8: (1745, 1849)}


def dump(tool, body, lab):
    out = subprocess.check_output(['nice', '-n', '10', tool, 'dump-bones', figure.RECORD, '--from', '1', '--to', '99999', '--every', '1',
                                   '--body', body, '--lab', lab])
    d = json.loads(out)
    return d['frames']


def worst(frames, steps=None):
    w = {'drop': (0.0, 0)}
    for k in LIMBS:
        w[k] = (0.0, 0)
    for f in frames:
        if steps is not None and f['step'] not in steps:
            continue
        if abs(f['drop']) > abs(w['drop'][0]):
            w['drop'] = (f['drop'], f['step'])
        for k, v in zip(LIMBS, f['short']):
            if v > w[k][0]:
                w[k] = (v, f['step'])
    return w


def line(name, w):
    return '%-28s drop %7.4f (#%d)   ' % (name, w['drop'][0], w['drop'][1]) + '  '.join(
        '%s %.4f (#%d)' % (k, w[k][0], w[k][1]) for k in LIMBS)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--body', default=figure.REST)
    ap.add_argument('--tool', default=figure.FEEL_TOOL)
    a = ap.parse_args()
    for lab in ('passO', 'body'):
        frames = dump(a.tool, a.body, lab)
        print('== the lab with %s measures' % ("pass O's" if lab == 'passO' else "the figure's"))
        print(line('standing, step 31', worst(frames, {31})))
        still = set()
        run = 0
        for f in frames:
            run = run + 1 if f['speed'] < 0.01 and not f['air'] else 0
            if run > 120:
                still.add(f['step'])
        print(line('standing still (%d steps)' % len(still), worst(frames, still)))
        for n, (s0, s1) in STRIPS.items():
            print(line('strip %d (%d-%d)' % (n, s0, s1), worst(frames, set(range(s0, s1 + 1)))))
        print(line('the whole record', worst(frames)))


if __name__ == '__main__':
    main()
