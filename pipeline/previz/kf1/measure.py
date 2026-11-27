"""Measure the targets of LOOK_FRAME_BRIEF.md §6 on the DISPLAYED frame (the graded JPEG), with region
masks from the render's position pass (the EXR next to it), and print a pass / fail table.

    python measure.py <frame.jpg> <render.exr> [A|B] [--json out.json]

OKLab from the displayed sRGB pixels. Regions (scene space S):
  moonlit wall   façade pixels (z 1.05..1.40) with x 109..110, y 0.6..3.6, > 2.4 m from the lantern
  pool wall      neighbour-house face (z 1.05..1.15) 0.45..0.55 m from the flame, below the soot (y < 1.9)
  coat / wall    Lale's coat (within 0.32 m of her axis, y 0.45..1.3, in front of the wall) against the
                 lantern-lit wall beside her (face z 1.05..1.15, lantern distance < 1.6, x 104.0..105.0)
  outside pool   everything not sky, > 2.25 m from the lantern, > 1.2 m from the bakery window, the
                 street lamp's bulb and Lokum's flame
Sizes in pixels at 1920 x 1080 (the brief's 1080p) by projection: the shop-clock dial (0.50 m) and its
aperture (0.20 m). DOF blur of the tower shaft and the fig framer by the thin-lens formula.
"""
import json
import math
import os
import sys

import numpy as np
from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import post  # noqa: E402


def srgb_to_oklab(rgb):
    c = np.where(rgb <= 0.04045, rgb / 12.92, ((rgb + 0.055) / 1.055) ** 2.4)
    l = 0.4122214708 * c[..., 0] + 0.5363325363 * c[..., 1] + 0.0514459929 * c[..., 2]
    m = 0.2119034982 * c[..., 0] + 0.6806995451 * c[..., 1] + 0.1073969566 * c[..., 2]
    s = 0.0883024619 * c[..., 0] + 0.2817188376 * c[..., 1] + 0.6299787005 * c[..., 2]
    l, m, s = np.cbrt(l), np.cbrt(m), np.cbrt(s)
    L = 0.2104542553 * l + 0.7936177850 * m - 0.0040720468 * s
    a = 1.9779984951 * l - 2.4285922050 * m + 0.4505937099 * s
    b = 0.0259040371 * l + 0.7827717662 * m - 0.8086757660 * s
    return L, np.hypot(a, b)


def cam_basis(C):
    p = np.array(C['pos'], float)
    f = np.array(C['look_at'], float) - p
    f /= np.linalg.norm(f)
    up = np.array([0, 1.0, 0])
    r = np.cross(up, f)          # S is left-handed (+Z into the screen): right = up x forward
    r /= np.linalg.norm(r)
    u = np.cross(f, r)
    return p, f, r, u


def project(C, pts, W=1920, H=1080):
    """Pixel coordinates (x right, y down) in the FULL 16:9 frame of the camera."""
    p, f, r, u = cam_basis(C)
    t = math.tan(math.radians(C['vfov_deg']) / 2)
    ar = C['aspect'][0] / C['aspect'][1]
    out = []
    for q in pts:
        d = np.array(q, float) - p
        z = d @ f
        x = (d @ r) / z / (t * ar)
        y = (d @ u) / z / t
        out.append(((x + 1) / 2 * W, (1 - y) / 2 * H, z))
    return out


def blur_px(C, dist, W=1920):
    sw = C['sensor_width_mm'] / 1000.0
    ar = C['aspect'][0] / C['aspect'][1]
    tan_h = ar * math.tan(math.radians(C['vfov_deg']) / 2)
    fl = (sw / 2) / tan_h
    A = fl / C['fstop']
    s = C['focus_m']
    coc = A * fl * abs(dist - s) / (dist * (s - fl))
    return coc / sw * W


def measure(jpg, exr, cam_key, scene):
    img = np.asarray(Image.open(jpg).convert('RGB'), np.float32) / 255.0
    rgb, pos, depth, sky = post.load(exr)
    H, W = img.shape[:2]
    if pos.shape[:2] != (H, W):
        raise SystemExit('frame and EXR sizes differ')
    C = scene['cameras'][cam_key]
    L, Cc = srgb_to_oklab(img)
    valid = np.ones((H, W), bool)
    if C.get('letterbox'):
        vis = int(round(W / C['letterbox']))
        top = (H - vis) // 2
        valid[:top] = False
        valid[top + vis:] = False
    lights = {l['name']: l for l in scene['lights']}
    flame = np.array(lights['lantern']['pos'])
    dl = np.linalg.norm(pos - flame, axis=-1)
    X, Y, Z = pos[..., 0], pos[..., 1], pos[..., 2]
    geo_ = valid & ~sky
    res = []

    def row(name, value, lo, hi, note=''):
        ok = (lo is None or value >= lo) and (hi is None or value <= hi)
        res.append({'target': name, 'value': round(float(value), 3), 'lo': lo, 'hi': hi, 'pass': bool(ok), 'note': note})
    v = valid
    row('frame mean L', L[v].mean(), 0.20, 0.26)
    row('darkest 5 % L', np.percentile(L[v], 5), 0.06, None)
    m = geo_ & (Z > 1.05) & (Z < 1.40) & (X > 109) & (X < 110) & (Y > 0.6) & (Y < 3.6) & (dl > 2.4)
    row('moonlit lime wall L (x 109-110)', np.median(L[m]) if m.sum() > 20 else -1, 0.24, 0.30, 'n=%d' % m.sum())
    m = geo_ & (Z > 1.05) & (Z < 1.15) & (np.abs(dl - 0.5) < 0.05) & (Y < 1.9)
    row('lime wall 0.5 m from the lantern L', np.median(L[m]) if m.sum() > 5 else -1, 0.75, 0.85, 'n=%d' % m.sum())
    clip = geo_ & (L > 0.97)
    far_clip = clip & (dl > 0.25) & (Z > 1.05) & (Z < 1.15)
    row('clipped wall px beyond 0.25 m of the flame', far_clip.sum(), None, 0, '')
    lale = [p for p in scene['placements'] if p['name'] == 'lale'][0]['pos']
    rad = np.hypot(X - lale[0], Z - lale[2])
    coat = geo_ & (rad < 0.32) & (Y > 0.45) & (Y < 1.3)
    wall = geo_ & (Z > 1.05) & (Z < 1.15) & (dl < 1.6) & (X > 104.0) & (X < 105.0) & (Y > 0.45) & (Y < 1.6)
    if coat.sum() > 10 and wall.sum() > 10:
        row('Lale coat vs lit wall dL', np.median(L[wall]) - np.median(L[coat]), 0.30, None,
            'coat %.2f (n=%d) wall %.2f' % (np.median(L[coat]), coat.sum(), np.median(L[wall])))
    emit_pts = [np.array(lights[n]['pos']) for n in ('bakery_bulb', 'street_lamp', 'lokum_candle')]
    out = geo_ & (dl > 2.25)
    for e in emit_pts:
        out &= np.linalg.norm(pos - e, axis=-1) > 1.2
    out &= ~((X > 97.0) & (X < 99.5) & (Z > 2.3) & (Z < 4.5) & (Y < 2.6))     # bakery window and room
    row('chroma outside the pool, 95th pct', np.percentile(Cc[out], 95), None, 0.07, 'n=%d' % out.sum())
    pool = geo_ & (dl < 1.5)
    if pool.sum() > 20:
        row('honey pool C 95th pct (must exceed outside)', np.percentile(Cc[pool], 95), np.percentile(Cc[out], 99.5), None)
    bk = geo_ & (X > 97.6) & (X < 98.9) & (Z > 2.4) & (Z < 2.75) & (Y > 0.95) & (Y < 2.15)
    lg = geo_ & (dl < 0.13)
    if bk.sum() > 5 and lg.sum() > 5:
        row('bakery window L - lantern glass L (must be < 0)', np.median(L[bk]) - np.median(L[lg]), None, -0.02,
            'bakery %.2f lantern %.2f' % (np.median(L[bk]), np.median(L[lg])))
    # sizes at 1080p by projection
    clock = (105.2, 2.50, 0.95)
    s_ = [p for p in scene['placements'] if p['name'] == 'clock'][0].get('scale', 1.0)
    pts = project(C, [clock, (105.2 + 0.25 * s_, 2.50, 0.95), (105.2 - 0.1 * s_, 2.6, 0.95), (105.2 + 0.1 * s_, 2.6, 0.95)])
    dial = 2 * abs(pts[1][0] - pts[0][0])
    ap = abs(pts[3][0] - pts[2][0])
    row('shop-clock dial px at 1080p', dial, 59 if cam_key == 'A' else None, None)
    row('aperture px at 1080p (20 px floor)', ap, 20 if cam_key == 'A' else None, None,
        '' if cam_key == 'A' else 'Frame B: the brief judges B at 2160p (x2)')
    if cam_key == 'B':
        tw = project(C, [(102.6, 13.0, 8.0), (103.5, 13.0, 8.0)])
        row('tower face px at 1080p', 2 * abs(tw[1][0] - tw[0][0]), None, None)
    p, f, r, u = cam_basis(C)
    tower_d = (np.array([102.6, 8.0, 9.6]) - p) @ f
    row('tower shaft DOF blur px (<= 2)', blur_px(C, tower_d), None, 2.0 if cam_key == 'A' else None)
    if cam_key == 'A':
        fig_d = (np.array([103.2, 3.6, -14.0]) - p) @ f
        row('fig framer DOF blur px (~13)', blur_px(C, fig_d), 8, 20)
    return res


def main():
    a = [x for x in sys.argv[1:] if not x.startswith('--')]
    with open(os.path.join(HERE, 'scene.json')) as f:
        scene = json.load(f)
    cam = a[2] if len(a) > 2 else 'A'
    res = measure(a[0], a[1], cam, scene)
    print('KF1 frame %s  %s' % (cam, os.path.basename(a[0])))
    print('%-52s %8s  %-14s %s' % ('target', 'value', 'range', 'result'))
    for r in res:
        rng = '%s..%s' % ('' if r['lo'] is None else ('%.2f' % r['lo']), '' if r['hi'] is None else ('%.2f' % r['hi']))
        print('%-52s %8.3f  %-14s %s %s' % (r['target'], r['value'], rng, 'PASS' if r['pass'] else 'FAIL', r['note']))
    if '--json' in sys.argv:
        with open(sys.argv[sys.argv.index('--json') + 1], 'w') as f:
            json.dump(res, f, indent=1, default=float)


if __name__ == '__main__':
    main()
