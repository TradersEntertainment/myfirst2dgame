"""Command line: build plates, compose, and make the sheets.

    cd pipeline
    nice -n 10 /opt/sunturn/venv/bin/python -m vista.run build   vista/studies/study_a_0517.vista.json --width 960 --samples 16
    nice -n 10 /opt/sunturn/venv/bin/python -m vista.run compose vista/studies/study_a_0517.vista.json --width 960 --out /tmp/x.jpg
"""
import argparse
import json
import os
import sys
import time

import numpy as np

SCRATCH = '/tmp/sunturn-vistas/lookdev'


def load_spec(path):
    return json.load(open(path))


def plates_dir(spec, width, tag=''):
    return os.path.join(SCRATCH, spec['id'], 'plates_%d%s' % (width, tag))


def key_dirs(spec, date=None, time_=None):
    from . import compose
    st = compose.sky_state(spec, date, time_)
    ks = compose.key_lights(st)
    out = [list(map(float, k[1])) for k in ks[:1]] or [[0.0, 0.0, -1.0]]
    # earlier sun positions of the same morning: the sun-time map (frost where the sun has not been)
    for t in spec.get('frost', {}).get('times', []):
        k2 = compose.key_lights(compose.sky_state(spec, date, t))
        out.append(list(map(float, k2[0][1])) if k2 else [0.0, 0.0, -1.0])
    return out


def main(argv=None):
    ap = argparse.ArgumentParser()
    ap.add_argument('cmd', choices=['build', 'compose', 'export'])
    ap.add_argument('spec')
    ap.add_argument('--width', type=int, default=960)
    ap.add_argument('--samples', type=int, default=16)
    ap.add_argument('--overscan', type=float, default=0.0)
    ap.add_argument('--tag', default='')
    ap.add_argument('--layers', nargs='*')
    ap.add_argument('--date')
    ap.add_argument('--time')
    ap.add_argument('--out')
    a = ap.parse_args(argv)
    spec = load_spec(a.spec)
    pd = plates_dir(spec, a.width, a.tag)
    if a.cmd == 'build':
        from . import build
        t = time.time()
        lights = key_dirs(spec, a.date, a.time)
        build.build_and_bake(spec, pd, a.width, a.samples, overscan=a.overscan, layers_only=a.layers, lights=lights)
        print('build done in %.0fs -> %s' % (time.time() - t, pd))
    elif a.cmd == 'export':
        # every layer as a straight-alpha sRGB PNG + the backdrop composite (for a still's backplate, e.g. KF1)
        from . import compose
        from PIL import Image
        out = a.out or os.path.join(pd, 'export')
        os.makedirs(out, exist_ok=True)
        r = compose.compose(spec, pd, a.date, a.time, exclude=tuple(spec.get('export_exclude', ['L2_play'])))
        for lid, rgba in r['layers']:
            al = np.clip(rgba[..., 3:4], 0, 1)
            rgb = rgba[..., :3] / np.maximum(al, 1e-4)
            im = np.concatenate([compose.to_srgb8(rgb), (al * 255 + 0.5).astype(np.uint8)], -1)
            Image.fromarray(im, 'RGBA').save(os.path.join(out, '%s.png' % lid))
        Image.fromarray(compose.to_srgb8(r['final'])).save(os.path.join(out, 'backdrop.png'))
        json.dump(dict(camera=spec['camera'], date=spec['date'], time=spec['time'], layers=[l for l, _ in r['layers']]),
                  open(os.path.join(out, 'export.json'), 'w'), indent=1)
        print('exported to', out)
    else:
        from . import compose
        from PIL import Image
        t = time.time()
        r = compose.compose(spec, pd, a.date, a.time)
        Image.fromarray(compose.to_srgb8(r['final'])).save(a.out or os.path.join(pd, 'compose.jpg'), quality=93)
        print('compose done in %.0fs' % (time.time() - t))


if __name__ == '__main__':
    main()
