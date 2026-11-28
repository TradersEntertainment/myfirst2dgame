"""Run the judge kit on a rendered flame strip and write its pictures (FLAME_BOOK §7).

    cd pipeline && python previz/flame/measure_strips.py kindle --out ../previews/fx/flame/strips

Reads the frames lookdev.py wrote to $SUNTURN_FLAME_TMP/strip_<name>/, finds the flame (the brightest
pixels over the whole strip) and a wall patch beside it, and runs:
  judge strip   (contact sheet, onion skin, spacing, timing bar)
  judge fx flicker  (flame region vs wall region: idle amplitude, peak, correlation: FX-2)
  judge fx pop      (frame-to-frame jumps: FX-3 "none is a cut")
and writes a 60-cell contact grid of every frame, an mp4, and <name>_measures.json.
"""
import argparse
import glob
import json
import os
import subprocess
import sys

import numpy as np
from PIL import Image, ImageDraw

HERE = os.path.dirname(os.path.abspath(__file__))
PIPE = os.path.normpath(os.path.join(HERE, '..', '..'))
sys.path.insert(0, PIPE)
sys.path.insert(0, HERE)
import flame_grade as fg  # noqa: E402
from judge import fx, frames as F, strip as ST  # noqa: E402

FPS = {'kindle': 30, 'meeting': 30, 'cap': 30, 'pinch': 15, 'blowout': 15, 'gutter': 30, 'idle': 30,
       'snuff': 30, 'refuse': 30}


def rel_lum(a):
    lin = np.where(a <= 0.04045, a / 12.92, ((a + 0.055) / 1.055) ** 2.4)
    return lin @ np.array([0.2126, 0.7152, 0.0722])


def regions_for(frames):
    L = np.stack([rel_lum(f) for f in frames])
    mx = L.max(0)
    H, W = mx.shape
    ys, xs = np.where(mx > 0.80)
    if len(xs) == 0:
        ys, xs = np.where(mx >= np.percentile(mx, 99.7))
    x0, x1, y0, y1 = xs.min() - 2, xs.max() + 3, ys.min() - 2, ys.max() + 3
    flame = (max(0, x0) / W, max(0, y0) / H, min(W, x1) / W, min(H, y1) / H)
    cy = (y0 + y1) / 2 / H
    wall = (0.03, max(0.0, cy - 0.12), 0.16, min(1.0, cy + 0.12))
    return {'flame': flame, 'wall': wall}


def grid(paths, cols=10, cell_w=120, fps=30, title=''):
    ims = [Image.open(p).convert('RGB') for p in paths]
    w, h = ims[0].size
    ch = int(round(h * cell_w / w))
    rows = (len(ims) + cols - 1) // cols
    out = Image.new('RGB', (cols * cell_w, rows * (ch + 14) + 24), (16, 16, 18))
    d = ImageDraw.Draw(out)
    d.text((6, 4), title, fill=(230, 224, 210))
    for i, im in enumerate(ims):
        r, c = divmod(i, cols)
        out.paste(im.resize((cell_w, ch), Image.LANCZOS), (c * cell_w, 24 + r * (ch + 14)))
        d.text((c * cell_w + 3, 24 + r * (ch + 14) + ch), '%d · %.2fs' % (i, (i + 1) / fps), fill=(150, 146, 138))
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('name')
    ap.add_argument('--out', required=True)
    a = ap.parse_args()
    name = a.name
    fps = FPS[name]
    src = fg.tmpdir('strip_' + name)
    paths = sorted(glob.glob(os.path.join(src, 'f*.png')))
    out = os.path.abspath(os.path.join(a.out, name))
    os.makedirs(out, exist_ok=True)
    frames = [np.asarray(Image.open(p).convert('RGB'), np.float32) / 255 for p in paths]
    regs = regions_for(frames)
    res = {'name': name, 'frames': len(paths), 'fps': fps, 'regions': regs}
    clip = F.from_images(paths, 1.0 / fps)
    sh = ST.strip_sheet(clip, 'Flame strip · %s' % name, n=12)
    res['strip_sheet'] = sh.write(os.path.join(out, name + '_strip'))[0]
    sh, r = fx.flicker_sheet(clip, regs, name=name)
    res['flicker'] = r
    res['flicker_sheet'] = sh.write(os.path.join(out, name + '_flicker'))[0]
    res['flicker_checks'] = [(c['label'], c['value'], c['pass']) for c in sh.checks]
    sh, pops = fx.pop_sheet(clip, regs, name=name)
    res['pops'] = {k: [int(i) for i in v] for k, v in pops.items()}
    res['pop_checks'] = [(c['label'], c['value'], c['pass']) for c in sh.checks]
    res['pop_sheet'] = sh.write(os.path.join(out, name + '_pop'))[0]
    # FX-3 "none is a cut": the share of the whole change made in the single largest frame step, and the
    # frames the main change takes from 10 % to 90 % (a cut: share ~1.0 and 1 frame)
    cut = {}
    for k, r in regs.items():
        ser = fx.region_series(clip, r)
        tot = float(ser.max() - ser.min())
        st = np.abs(np.diff(ser))
        i = int(np.argmax(st))
        lo, hi = ser.min() + 0.1 * tot, ser.min() + 0.9 * tot
        rising = ser[-1] > ser[0]
        a0 = int(np.argmax(ser >= hi)) if rising else int(np.argmax(ser <= lo))
        b0 = int(np.argmax(ser >= lo)) if rising else int(np.argmax(ser <= hi))
        cut[k] = {'largest_step_share': (float(st[i]) / tot if tot > 0 else 0.0), 'at_frame': i + 1,
                  'frames_10_90': abs(a0 - b0), 'range': tot}
        print('%-6s %-45s %.3f (frame %d), 10-90 %% in %d frames' % (
            'PASS' if (cut[k]['largest_step_share'] < 0.5) else 'FAIL', k + ' largest step / whole change',
            cut[k]['largest_step_share'], i + 1, abs(a0 - b0)))
    res['cut'] = cut
    g = grid(paths, cols=10, fps=fps, title='%s · %d frames at %d fps (every frame)' % (name, len(paths), fps))
    g.save(os.path.join(out, name + '_frames.jpg'), quality=90)
    mp4 = os.path.join(out, name + '.mp4')
    subprocess.run(['ffmpeg', '-y', '-loglevel', 'error', '-framerate', str(fps), '-i', os.path.join(src, 'f%03d.png'),
                    '-vf', 'scale=trunc(iw/2)*2:trunc(ih/2)*2', '-pix_fmt', 'yuv420p', '-crf', '18', mp4], check=False)
    with open(os.path.join(out, name + '_measures.json'), 'w') as f:
        json.dump(res, f, indent=1, default=float)
    for k in ('flicker_checks', 'pop_checks'):
        for c in res[k]:
            print('%-6s %-45s %s' % ({True: 'PASS', False: 'FAIL', None: 'n/a'}[c[2]], c[0], c[1]))
    print('regions', regs)


if __name__ == '__main__':
    main()
