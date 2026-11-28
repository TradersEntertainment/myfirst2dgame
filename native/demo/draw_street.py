"""Pass K: what the engine camera should see with the street behind the strip (the PC helper's reference).

usage: /opt/sunturn/venv/bin/python native/demo/draw_street.py [x ...]      (default 35 54 62 70)
writes previews/feel_lab/street_behind_<x>.jpg (1920 x 1080).

Drawn from the lab's own data only: probe_feel.json ("backdrop" cards, "statics", "lab".camera, the HUD's
words), the strip's solid blocks (feel_tool dump-strip, for the height she stands at) and the picture tiles
the cards were made from (pipeline/backdrop/gurup/backdrop.json, the same ids as cozykit/cards.py). The
camera is the lab's at rest (TECH_SPEC 8: 21 m before the play plane, 2.6 m above her feet, aimed 1.9 m above
them, vertical FOV 24.7). Cards are drawn far to near with their picture's alpha as a cut-out at 0.5; the
strip's engine shapes flat in their tint, darkened x0.8 for the dusk light (a sketch of the colours, NOT a
lighting prediction: the engine lights them by the dusk sky and the lamps); the figure is a 0.45 x 1.7 m
box in the body's tint. The cards are shown at the picture's own values (nits tuned so the dusk exposure
shows them as authored; feel_lab__K_final.md).
"""
import json
import math
import os
import subprocess
import sys

import numpy as np
from PIL import Image, ImageDraw, ImageFont

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(os.path.dirname(HERE))
DATA = os.path.join(REPO, 'Sunturn', 'Content', 'Sunturn', 'Data')
BACKDROP = os.path.join(REPO, 'pipeline', 'backdrop', 'gurup', 'backdrop.json')
OUT = os.path.join(REPO, 'previews', 'feel_lab')
W, H = 1920, 1080
DUSK = 0.8


def card_files(street='gurup'):
    with open(BACKDROP, encoding='utf-8') as f:
        doc = json.load(f)
    n = {}
    out = {}
    for t in doc['tiles']:
        k = n.get(t['layer'], 0)
        n[t['layer']] = k + 1
        out['bkd_%s_%s_%d' % (street, t['layer'], k)] = os.path.join(os.path.dirname(BACKDROP), t['file'])
    return out


class Cam:
    def __init__(self, x, feet_y, cam):
        self.p = np.array([x, feet_y + cam['height'], -cam['distance']])
        t = np.array([x, feet_y + cam['target_height'], 0.0])
        f = t - self.p
        self.f = f / np.linalg.norm(f)
        self.r = np.array([1.0, 0.0, 0.0])
        self.u = np.array([0.0, self.f[2], -self.f[1]])
        self.fpx = (H / 2.0) / math.tan(math.radians(cam['fov_v']) / 2.0)

    def project(self, q):
        d = np.asarray(q, dtype=float) - self.p
        zc = d @ self.f
        return (W / 2.0 + (d @ self.r) / zc * self.fpx, H / 2.0 - (d @ self.u) / zc * self.fpx), zc


def perspective_coeffs(dst, src):
    """PIL PERSPECTIVE coefficients mapping output pixels (dst quad) to input pixels (src quad)."""
    a = []
    b = []
    for (x, y), (u, v) in zip(dst, src):
        a.append([x, y, 1, 0, 0, 0, -u * x, -u * y])
        a.append([0, 0, 0, x, y, 1, -v * x, -v * y])
        b += [u, v]
    return np.linalg.solve(np.array(a, dtype=float), np.array(b, dtype=float)).tolist()


def draw_card(canvas, cam, card, path):
    pic = Image.open(path).convert('RGBA')
    pw, ph = pic.size
    x0 = card['x'] - card['width'] / 2.0
    x1 = card['x'] + card['width'] / 2.0
    y0 = card['y']
    y1 = card['y'] + card['height']
    z = card['z']
    corners = [(x0, y1, z), (x1, y1, z), (x1, y0, z), (x0, y0, z)]   # image TL, TR, BR, BL
    dst = [cam.project(c)[0] for c in corners]
    coeffs = perspective_coeffs(dst, [(0, 0), (pw, 0), (pw, ph), (0, ph)])
    layer = pic.transform((W, H), Image.PERSPECTIVE, coeffs, Image.BILINEAR)
    a = np.array(layer)
    a[..., 3] = np.where(a[..., 3] >= 128, 255, 0)   # the cut-out (alphaMode MASK, 0.5)
    canvas.alpha_composite(Image.fromarray(a))


def hexrgb(h, k=1.0):
    h = h.lstrip('#')
    return tuple(int(min(255, int(h[i:i + 2], 16) * k)) for i in (0, 2, 4))


def draw_box(dr, cam, pos, scale, tint, k=DUSK):
    cx, y0, cz = pos
    w, h, d = scale
    x0, x1, y1 = cx - w / 2, cx + w / 2, y0 + h
    z0, z1 = cz - d / 2, cz + d / 2
    col = hexrgb(tint, k)
    top = hexrgb(tint, k * 1.08)
    front = [(x0, y0, z0), (x1, y0, z0), (x1, y1, z0), (x0, y1, z0)]
    lid = [(x0, y1, z0), (x1, y1, z0), (x1, y1, z1), (x0, y1, z1)]
    for face, c in ((lid, top), (front, col)):
        pts = []
        for q in face:
            (sx, sy), zc = cam.project(q)
            if zc <= 0.1:
                return
            pts.append((sx, sy))
        dr.polygon(pts, fill=c)


def feet_y(blocks, x):
    best = None
    for b in blocks:
        if b['solid'] and b['x0'] <= x <= b['x1'] and b['y1'] < 3.0 and b['look'] != 'void':
            best = b['y1'] if best is None else max(best, b['y1'])
    return -0.46 if best is None else best


def main(argv):
    xs = [float(a) for a in argv] or [35.0, 54.0, 62.0, 70.0]
    with open(os.path.join(DATA, 'probe_feel.json'), encoding='utf-8') as f:
        probe = json.load(f)
    tool = os.path.join(HERE, 'build', 'gcc20', 'feel_tool')
    strip = json.loads(subprocess.check_output([tool, 'dump-strip']))
    files = card_files()
    cards = sorted(probe.get('backdrop', []), key=lambda c: (-c['z'], c['x']))
    cam_p = probe['lab']['camera']
    texts = probe['texts']
    try:
        font_t = ImageFont.truetype(os.path.join(DATA, 'fonts', 'title.ttf'), 30)
        font_u = ImageFont.truetype(os.path.join(DATA, 'fonts', 'ui.ttf'), 15)
    except OSError:
        font_t = font_u = ImageFont.load_default()
    os.makedirs(OUT, exist_ok=True)
    for x in xs:
        fy = feet_y(strip['blocks'], x)
        cam = Cam(x, fy, cam_p)
        canvas = Image.new('RGBA', (W, H), (20, 22, 30, 255))
        for c in cards:
            if c['asset'] in files and os.path.exists(files[c['asset']]):
                draw_card(canvas, cam, c, files[c['asset']])
        dr = ImageDraw.Draw(canvas)
        statics = [s for s in probe['statics'] if s['asset'] in ('shape_cube', 'shape_cylinder')]
        statics.sort(key=lambda s: -(s['pos'][2] + s['scale'][2] / 2))
        for s in statics:
            draw_box(dr, cam, s['pos'], s['scale'], s.get('tint', '#808080'))
        # the figure: a 0.45 x 1.7 m box in the body's tint, on the play plane
        draw_box(dr, cam, (x, fy, 0.0), (0.45, 1.7, 0.3), probe['looks']['body'], k=0.9)
        # the HUD's first lines as the shell draws them at dusk (cream on the picture)
        dr.text((48, 30), texts['title'], font=font_t, fill=(244, 233, 208))
        dr.text((48, 72), texts['not_game'] + '   ' + texts['title_en'] + ' · ' + texts['not_game_en'], font=font_u,
                fill=(244, 233, 208))
        dr.text((W - 360, H - 30), 'reference x = %g m (feet y %.2f) - draw_street.py' % (x, fy), font=font_u, fill=(200, 200, 200))
        out = os.path.join(OUT, 'street_behind_%d.jpg' % int(round(x)))
        canvas.convert('RGB').save(out, 'JPEG', quality=90)
        print('wrote %s' % os.path.relpath(out, REPO))
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
