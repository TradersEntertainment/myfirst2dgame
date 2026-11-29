"""draw_breath.py - pass M stage M-2: the breath's sheets, drawn as the screen over the dusk backdrop (draw_street.py's
way), from the showpiece record (feel_playthrough_breath_replay.txt) replayed by the lab itself (`feel_tool dump-breath`).

usage: /opt/sunturn/venv/bin/python native/demo/draw_breath.py <out_dir> [--names Q,P] [--strips 1,2,3,4,5,6] [--clips <dir>]
                                                             [--tool <feel_tool>] [--styles on,off]
writes <out_dir>/<Q>1.png .. <Q>4.png (the breath's layer and her body's heat ON) and <P>1.png .. <P>4.png (both OFF):
the four strips of the brief, S1 the beginner's breath, S2 the vault and the upper route, S3 the long line with its two
answers, S4 the exhale. Consecutive cells 1/15 s apart (every 8th lab step), left to right and row by row; the same
record, steps, crop, scale and backdrop under both; a small frame index in each cell and no other text. With --clips,
an MP4 per strip and style at 30 frames a second (every 4th step) for the owner.

Pass N adds two close strips, her figure at twice the size, over a window that stands still in the world: S5 one hit
(the beginner's strike, every 2nd step for 48 steps, 5 m round her and the lamp), S6 the vault (every 4th step for 96
steps, 6 m). --tool draws from another build of feel_tool (the jury's "before": the same script, the same crops);
--styles on draws only the style that is on, under the first name.

Drawn from the lab's own data only: the cards and statics of probe_feel.json and their pictures (draw_street.py), her
parts and zone 2's moving parts as engine shapes (draw_motion.py's outlines, in their tint darkened for the dusk), every
glow as an additive light (a sketch of the engine's emissive quads, not a lighting prediction). The camera is the lab's
(its breath moves off in both, so the crop is the same; 6.3's dolly and apex rise act in the game only).
"""
import json
import math
import os
import subprocess
import sys

import numpy as np
from PIL import Image, ImageDraw, ImageFont

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import draw_street as ds          # noqa: E402
from draw_motion import part_polygon, TINTS, EDGE   # noqa: E402

REPO = ds.REPO
RECORD = os.path.join(ds.DATA, 'feel_playthrough_breath_replay.txt')
TOOL = os.path.join(HERE, 'build', 'gcc20', 'feel_tool')
EVERY = 8
# (from step, to step, crop width m, crop height m, how far above the camera's ground the crop's middle is,
#  every n-th step, the cell's width in pixels, a fixed window's middle in the world (x, y) or None: the camera's)
STRIPS = {
    1: (116, 260, 6.0, 3.6, 1.45, 8, 390, None),    # round 2: from the jump (the idle start cut)
    2: (268, 556, 6.4, 6.2, 2.75, 8, 390, None),
    3: (1196, 1580, 6.4, 4.8, 2.1, 8, 390, None),
    4: (1716, 1900, 6.4, 4.4, 1.85, 8, 390, None),  # round 2: the long walk-out cut (ends as the last embers die)
    # pass N: the close strips (twice the scale of 1 to 4: 130 px a metre against 65)
    5: (116, 162, 5.0, 3.3, 0.0, 2, 650, (53.6, 1.0)),   # one hit: the beginner's strike on post 1's lamp (contact 126)
    6: (286, 380, 6.0, 4.0, 0.0, 4, 780, (56.0, 1.0)),   # the vault over bollard 1 (plant 294, release 329) onto post 2
}
CELL_W = 390
GAP = 6
PAD = 12
PER_ROW = 8
DUSK_TINT = 0.80


def dump(style, a, b, every, tool=None):
    out = subprocess.check_output([tool or TOOL, 'dump-breath', RECORD, '--style', style, '--from', str(a), '--to', str(b),
                                   '--every', str(every)])
    d = json.loads(out)
    if not d['replay_ok']:
        raise SystemExit('the replay under style %s did not end on its digest' % style)
    return d


class Backdrops:
    def __init__(self):
        with open(os.path.join(ds.DATA, 'probe_feel.json'), encoding='utf-8') as f:
            self.probe = json.load(f)
        self.files = ds.card_files()
        self.cards = sorted(self.probe.get('backdrop', []), key=lambda c: (-c['z'], c['x']))
        self.cache = {}

    def cam(self, c):
        cp = dict(self.probe['lab']['camera'])
        return ds.Cam(c[0], c[1] - cp['height'], cp)

    def render(self, c):
        key = (round(c[0], 3), round(c[1], 3))
        if key in self.cache:
            return self.cache[key].copy()
        cam = self.cam(c)
        canvas = Image.new('RGBA', (ds.W, ds.H), (20, 22, 30, 255))
        far = [q for q in self.cards if q['z'] >= ds.NEAR]
        near = [q for q in self.cards if q['z'] < ds.NEAR]
        for q in far:
            if q['asset'] in self.files and os.path.exists(self.files[q['asset']]):
                ds.draw_card(canvas, cam, q, self.files[q['asset']])
        dr = ImageDraw.Draw(canvas)
        statics = [s for s in self.probe['statics'] if s['asset'] in ('shape_cube', 'shape_cylinder')]
        statics.sort(key=lambda s: -(s['pos'][2] + s['scale'][2] / 2))
        for s in statics:
            ds.draw_box(dr, cam, s['pos'], s['scale'], s.get('tint', '#808080'))
        for q in near:
            if q['asset'] in self.files and os.path.exists(self.files[q['asset']]):
                ds.draw_card(canvas, cam, q, self.files[q['asset']])
        dr = ImageDraw.Draw(canvas)
        for s in statics:
            if s['scale'][0] < 0.5 and s['pos'][1] > -1.0 and abs(s['scale'][1] - 0.01) > 1e-6:
                ds.draw_box(dr, cam, s['pos'], s['scale'], s.get('tint', '#808080'))
        if len(self.cache) > 64:
            self.cache.clear()
        self.cache[key] = canvas
        return canvas.copy()


def dusk(rgb, k=DUSK_TINT):
    return tuple(int(min(255, v * k)) for v in rgb)


def draw_shapes(img, cam, parts):
    dr = ImageDraw.Draw(img)
    for q in sorted(parts, key=lambda q: -q[4]):
        z = q[4]

        def to_px(x, y, z=z):
            return cam.project((x, y, z))[0]
        pts = part_polygon(q, to_px)
        tint = q[1]
        edge = EDGE.get(tint)
        dr.polygon(pts, fill=dusk(TINTS.get(tint, (200, 200, 200))), outline=dusk(edge, 0.7) if edge else None)


def add_glows(img, cam, glows):
    """Every glow as light added over the picture: a hot core and a soft halo, in its own colour."""
    a = np.asarray(img.convert('RGB'), dtype=np.float32) / 255.0
    light = np.zeros_like(a)
    h, w = a.shape[:2]
    for g in glows:
        kind, x, y, z, size, r, gg, b, inten = g
        if kind == 6:           # dust: a pale puff (drawn over, not added)
            continue
        (sx, sy), zc = cam.project((x, y, z))
        if zc <= 0.1:
            continue
        rad = max(1.2, size * 0.5 * cam.fpx / zc)
        # pass N round 2 (held beside the engine's stills): the breath's own glows (kind 7: the ribbon, sparks, rings)
        # are beads with a hot core and a short bloom in the engine, not a soft wide band: their halo is short
        halo = rad * (3.2 if kind in (0, 1) else (1.9 if kind == 7 else 2.6))
        x0, x1 = int(max(0, sx - halo * 2)), int(min(w, sx + halo * 2 + 1))
        y0, y1 = int(max(0, sy - halo * 2)), int(min(h, sy + halo * 2 + 1))
        if x1 <= x0 or y1 <= y0:
            continue
        yy, xx = np.mgrid[y0:y1, x0:x1]
        d2 = (xx - sx) ** 2 + (yy - sy) ** 2
        col = np.array([r, gg, b], dtype=np.float32)
        k = min(1.0, inten / 6.0)
        core = np.exp(-d2 / (2.0 * (rad * 0.75) ** 2)) * (0.9 * k + 0.1)
        soft = np.exp(-d2 / (2.0 * (halo * 0.6) ** 2)) * (0.18 if kind == 7 else 0.30) * min(1.5, inten / 6.0)
        # (a hot core goes toward white as the engine's does: the hue lives in its rim and its bloom)
        wht = 0.30 + 0.45 * min(1.0, max(0.0, (inten - 2.0) / 8.0))
        light[y0:y1, x0:x1] += core[..., None] * ((1.0 - wht) * col + wht) + soft[..., None] * col
    out = 1.0 - (1.0 - a) * np.exp(-light * 1.6)     # a soft screen: bright, never clipped flat
    return Image.fromarray((np.clip(out, 0, 1) * 255).astype(np.uint8))


def draw_dust(img, cam, glows):
    """Dust as the engine's soft puffs (round 2: a hard pale ellipse read as a white cushion under her)."""
    a = np.asarray(img.convert('RGB'), dtype=np.float32)
    h, w = a.shape[:2]
    cover = np.zeros((h, w), dtype=np.float32)
    for g in glows:
        kind, x, y, z, size, r, gg, b, inten = g
        if kind != 6 or inten < 0.02:
            continue
        (sx, sy), zc = cam.project((x, y, z))
        rad = max(2.0, size * 0.3 * cam.fpx / zc)
        x0, x1 = int(max(0, sx - rad * 2.5)), int(min(w, sx + rad * 2.5 + 1))
        y0, y1 = int(max(0, sy - rad * 2.0)), int(min(h, sy + rad * 2.0 + 1))
        if x1 <= x0 or y1 <= y0:
            continue
        yy, xx = np.mgrid[y0:y1, x0:x1]
        d2 = ((xx - sx) / rad) ** 2 + ((yy - sy) / (rad * 0.6)) ** 2
        cover[y0:y1, x0:x1] += np.exp(-d2 * 0.9) * 0.40 * min(1.0, inten)
    cover = np.clip(cover, 0.0, 0.6)[..., None]
    out = a * (1.0 - cover) + np.array([150.0, 144.0, 136.0]) * cover
    img.paste(Image.fromarray(out.astype(np.uint8)))


def frame_image(bd, f):
    cam = bd.cam(f['cam'])
    img = bd.render(f['cam'])
    draw_shapes(img, cam, f['world'] + f['parts'])
    draw_dust(img, cam, f['glows'])
    return add_glows(img, cam, f['glows']), cam


def crop(img, cam, f, wm, hm, mid, cell_w=CELL_W, fixed=None):
    if fixed is None:
        ground = f['cam'][1] - 2.6
        cx, cy = cam.project((f['cam'][3], ground + mid, 0.0))[0]
    else:
        cx, cy = cam.project((fixed[0], fixed[1], 0.0))[0]
    ppm = cam.fpx / 21.0
    wpx, hpx = wm * ppm, hm * ppm
    box = (int(round(cx - wpx / 2)), int(round(cy - hpx / 2)), int(round(cx + wpx / 2)), int(round(cy + hpx / 2)))
    cell_h = int(round(cell_w * hm / wm))
    return img.crop(box).resize((cell_w, cell_h), Image.LANCZOS)


def sheet(cells, font):
    n = len(cells)
    cw, ch = cells[0].size
    per_row = max(1, min(PER_ROW, (3200 - 2 * PAD + GAP) // (cw + GAP)))   # never wider than 3200 px
    rows = (n + per_row - 1) // per_row
    cols = min(n, per_row)
    out = Image.new('RGB', (2 * PAD + cols * cw + (cols - 1) * GAP, 2 * PAD + rows * ch + (rows - 1) * GAP), (14, 14, 16))
    for i, c in enumerate(cells):
        x = PAD + (i % per_row) * (cw + GAP)
        y = PAD + (i // per_row) * (ch + GAP)
        out.paste(c, (x, y))
        d = ImageDraw.Draw(out)
        d.text((x + 5, y + 3), str(i + 1), font=font, fill=(210, 204, 192))
    return out


def main(argv):
    out_dir = argv[0]
    names = ('Q', 'P')
    strips = [1, 2, 3, 4]
    clips = None
    tool = None
    styles = ('on', 'off')
    i = 1
    while i < len(argv):
        if argv[i] == '--names':
            names = tuple(argv[i + 1].split(','))
            i += 2
        elif argv[i] == '--strips':
            strips = [int(v) for v in argv[i + 1].split(',')]
            i += 2
        elif argv[i] == '--clips':
            clips = argv[i + 1]
            i += 2
        elif argv[i] == '--tool':
            tool = argv[i + 1]
            i += 2
        elif argv[i] == '--styles':
            styles = tuple(argv[i + 1].split(','))
            i += 2
        else:
            raise SystemExit('unknown argument %s' % argv[i])
    os.makedirs(out_dir, exist_ok=True)
    try:
        font = ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf', 13)
    except OSError:
        font = ImageFont.load_default()
    bd = Backdrops()
    for n in strips:
        a, b, wm, hm, mid, every, cell_w, fixed = STRIPS[n]
        for style, name in zip(styles, names):
            d = dump(style, a, b, every, tool)
            cells = []
            for f in d['frames']:
                img, cam = frame_image(bd, f)
                cells.append(crop(img, cam, f, wm, hm, mid, cell_w, fixed))
            path = os.path.join(out_dir, '%s%d.png' % (name, n))
            sheet(cells, font).save(path)
            print('wrote %s (%d cells, digest %s)' % (path, len(cells), d['digest']))
            if clips:
                os.makedirs(clips, exist_ok=True)
                dc = dump(style, a, b, 4, tool)
                tmp = os.path.join(clips, '_frames_%s_%d' % (style, n))
                os.makedirs(tmp, exist_ok=True)
                for k, f in enumerate(dc['frames']):
                    img, cam = frame_image(bd, f)
                    c = crop(img, cam, f, wm, hm, mid, cell_w, fixed).resize((CELL_W * 2, int(round(CELL_W * 2 * hm / wm))), Image.LANCZOS)
                    c.save(os.path.join(tmp, '%04d.png' % k))
                mp4 = os.path.join(clips, 'S%d_%s.mp4' % (n, style))
                subprocess.run(['ffmpeg', '-y', '-loglevel', 'error', '-framerate', '30', '-i', os.path.join(tmp, '%04d.png'),
                                '-pix_fmt', 'yuv420p', '-vf', 'scale=trunc(iw/2)*2:trunc(ih/2)*2', mp4], check=False)
                for fn in os.listdir(tmp):
                    os.remove(os.path.join(tmp, fn))
                os.rmdir(tmp)
                print('wrote %s' % mp4)
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
