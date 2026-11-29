"""draw_breath.py - pass M stage M-2: the breath's sheets, drawn as the screen over the dusk backdrop (draw_street.py's
way), from the showpiece record (feel_playthrough_breath_replay.txt) replayed by the lab itself (`feel_tool dump-breath`).

usage: /opt/sunturn/venv/bin/python native/demo/draw_breath.py <out_dir> [--names Q,P] [--strips 1,2,3,4,5,6] [--clips <dir>] [--jpg]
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

Pass O (the strike as a move) adds S7 (the chain: three links of the long line, every 2nd step) and S8 (the landing
that ends the long line, every 4th step), both at twice the scale, and makes the strips true to time: a cell in which
nothing of her and nothing in view moved since the cell before is not drawn again; the cell before carries a small
"\u00d7n" for the cells it stands for. A point light is not drawn (on the engine's emissive cards it does nothing).
--look a:b:every:cx:cy:w:h:cell_w draws any window (named <Q>99.png) for looking at keys while authoring.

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
import draw_body                  # noqa: E402  (body stage 1: --body draws her rendered body in place of the capsules)

REPO = ds.REPO
RECORD = os.path.join(ds.DATA, 'feel_playthrough_breath_replay.txt')
TOOL = os.path.join(HERE, 'build', 'gcc20', 'feel_tool')
RECORD_NOW = [RECORD]   # --record draws another record (for looking only; the jury's strips are the showpiece's)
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
    # pass O: two more close strips at twice the scale. 7 the chain: three links of the long line (port 1206, bell 1238,
    # port 1272), where the recoil of one hit is the wind-up of the next, every 2nd step; 8 the landing that ends the
    # long line (touchdown 1761), every 4th step from four cells before it to the end of the rise
    7: (1198, 1290, 5.0, 3.3, 0.0, 2, 650, (61.85, 1.55)),
    8: (1745, 1849, 5.0, 3.3, 0.0, 4, 650, (82.3, 0.95)),
}
CELL_W = 390
GAP = 6
PAD = 12
PER_ROW = 8
DUSK_TINT = 0.80
POLISH = 8             # LabTint::Polish (draw_motion TINTS)
GLOW_GAIN = 0.12
# the engine's answer to a glow's level after that gain (held against PC round N's K_0.12 stills: the ribbon's core,
# level about 0.5 of its amber, is a warm cream there, about (248, 231, 199))
GLOW_EXPOSURE = 1.1 / GLOW_GAIN


def dump(style, a, b, every, tool=None):
    cmd = [tool or TOOL, 'dump-breath', RECORD_NOW[0], '--style', style, '--from', str(a), '--to', str(b), '--every', str(every)]
    if tool is None:
        cmd += ['--kit', os.path.join(ds.DATA, 'probe_feel.json')]   # stage 2: the moving parts as the kit's pieces
    out = subprocess.check_output(cmd)
    d = json.loads(out)
    # pass O round 2: every glow drawn under the lab's one gain (lab_glow_gain 0.12, the director's verdict on PC round
    # N); an older build's dump has no gain in it: it is put on here, so that old and new are drawn alike
    k = GLOW_GAIN / d.get('glow_gain', 1.0)
    if abs(k - 1.0) > 1e-6:
        for f in d['frames']:
            for g in f['glows']:
                g[8] *= k
    if not d['replay_ok']:
        raise SystemExit('the replay under style %s did not end on its digest' % style)
    return d


class Backdrops:
    def __init__(self):
        with open(os.path.join(ds.DATA, 'probe_feel.json'), encoding='utf-8') as f:
            self.probe = json.load(f)
        self.files = ds.card_files()
        self.kit = ds.Kit(self.probe)      # stage 2: the play line's pieces (stage 1's renders, the ground's GLBs)
        # the engine hides the ground's cards when every tile is there (cards_not_covered)
        self.cards = sorted(self.kit.cards_shown(self.probe.get('backdrop', [])), key=lambda c: (-c['z'], c['x']))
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
        statics = ds.strip_statics(self.probe, self.kit)     # with the ground's blocks or its bed (ground fix)
        depth = ds.Depth(cam)                                # the ground is drawn with a depth test, as in the engine
        for s in statics:
            ds.draw_box(dr, cam, s['pos'], s['scale'], s.get('tint', '#808080'))
            depth.add_box(s['pos'], s['scale'])
        still = ('gallows', 'sign_post', 'door_lamp')
        backs = [q for q in near if q.get('facing', 'front') == 'front' and q['z'] > 0.5]
        ds.draw_kit_statics(canvas, cam, self.kit, roles=still, backs=backs, behind=True)   # behind the lane's back card
        for q in near:
            if q['asset'] in self.files and os.path.exists(self.files[q['asset']]):
                ds.draw_card(canvas, cam, q, self.files[q['asset']], depth)
        dr = ImageDraw.Draw(canvas)
        for s in statics:
            if s['scale'][0] < 0.5 and s['pos'][1] > -1.0 and abs(s['scale'][1] - 0.01) > 1e-6:
                ds.draw_box(dr, cam, s['pos'], s['scale'], s.get('tint', '#808080'))
        # stage 2: the ground's tiles (when complete), the still pieces (gallows, sign posts, door lamps); the moving ones
        # come with each frame
        self.kit.draw_ground(canvas, cam, depth=depth)
        ds.draw_kit_statics(canvas, cam, self.kit, roles=still, backs=backs, behind=False)
        if len(self.cache) > 64:
            self.cache.clear()
        self.cache[key] = canvas
        return canvas.copy()


def dusk(rgb, k=DUSK_TINT):
    return tuple(int(min(255, v * k)) for v in rgb)


def draw_shapes(img, cam, parts, kit=None):
    dr = ImageDraw.Draw(img)
    for q in sorted(parts, key=lambda q: -q[4]):
        z = q[4]
        if len(q) > 8 and kit is not None:
            # stage 2: a piece of the kit (its index into probe_feel.json "kit".pieces), its origin at (x, y, z), turned
            # by its roll: stage 1's render of it; a missing render: the outline of its box
            asset = kit.pieces[int(q[8])]['asset']
            if not kit.draw(img, cam, asset, (q[2], q[3], q[4]), q[7], k=DUSK_TINT):
                dr.rectangle([cam.project((q[2] - 0.15, q[3] - 0.3, z))[0], cam.project((q[2] + 0.15, q[3], z))[0]], outline=(200, 196, 188))
            dr = ImageDraw.Draw(img)
            continue

        def to_px(x, y, z=z):
            return cam.project((x, y, z))[0]
        pts = part_polygon(q, to_px)
        tint = q[1]
        if tint == POLISH:
            # ground fix: a hung piece's strike mark (a worn-brass disc on its surface; probe_feel.json kit "marks"), or
            # without its piece the old patch, in the lab's worn-brass colour at dusk (looks "polish"), no outline
            dr.polygon(pts, fill=ds.hexrgb(ds.MARK_TINT, ds.DUSK))
            continue
        edge = EDGE.get(tint)
        dr.polygon(pts, fill=dusk(TINTS.get(tint, (200, 200, 200))), outline=dusk(edge, 0.7) if edge else None)


def add_glows(img, cam, glows):
    """Every glow as the engine draws it (pass O, held against PC round N's stills): a nearly solid disc about two
    thirds of its quad across with a thin soft rim, white as soon as its level is much above 1, and a faint bloom;
    a glow with a height of its own (a line of light on the lane) is that disc stretched to its width and height."""
    a = np.asarray(img.convert('RGB'), dtype=np.float32) / 255.0
    h, w = a.shape[:2]
    keep = np.ones_like(a)
    for g in glows:
        kind, x, y, z, size, r, gg, b, inten = g[:9]
        height = g[9] if len(g) > 9 and g[9] > 0 else size
        angle = math.radians(g[10]) if len(g) > 10 else 0.0   # stage 2: a streak along its angle
        if kind == 6:           # dust: a pale puff (drawn over, not added)
            continue
        (sx, sy), zc = cam.project((x, y, z))
        if zc <= 0.1:
            continue
        rx = max(0.8, size / 3.0 * cam.fpx / zc)
        ry = max(0.8, height / 3.0 * cam.fpx / zc)
        bloom = 1.9
        reach = max(rx, ry) if angle else 0.0
        x0, x1 = int(max(0, sx - max(rx, reach) * bloom - 2)), int(min(w, sx + max(rx, reach) * bloom + 3))
        y0, y1 = int(max(0, sy - max(ry, reach) * bloom - 2)), int(min(h, sy + max(ry, reach) * bloom + 3))
        if x1 <= x0 or y1 <= y0:
            continue
        yy, xx = np.mgrid[y0:y1, x0:x1]
        ca, sa = math.cos(angle), math.sin(angle)
        u = (xx - sx) * ca - (yy - sy) * sa          # along the streak (the screen's y runs down)
        v = (xx - sx) * sa + (yy - sy) * ca
        d = np.sqrt((u / rx) ** 2 + (v / ry) ** 2)
        disc = np.clip((1.0 - d) / 0.18 + 0.5, 0.0, 1.0)          # solid, a thin soft rim
        halo = np.exp(-np.maximum(d - 1.0, 0.0) ** 2 / 0.35) * (d > 1.0) * 0.10
        col = np.array([r, gg, b], dtype=np.float32) * inten
        val = 1.0 - np.exp(-col * GLOW_EXPOSURE)                    # level 0.12: its colour; 0.7: nearly white
        cover = np.clip(disc + halo * min(1.0, inten / (3.0 * GLOW_GAIN)), 0.0, 1.0)
        keep[y0:y1, x0:x1] *= 1.0 - cover[..., None] * val[None, None, :]
    out = 1.0 - (1.0 - a) * keep          # screen: light added, never clipped flat
    return Image.fromarray((np.clip(out, 0, 1) * 255).astype(np.uint8))


def draw_dust(img, cam, glows):
    """Dust as the engine's soft puffs (round 2: a hard pale ellipse read as a white cushion under her)."""
    a = np.asarray(img.convert('RGB'), dtype=np.float32)
    h, w = a.shape[:2]
    cover = np.zeros((h, w), dtype=np.float32)
    for g in glows:
        kind, x, y, z, size, r, gg, b, inten = g[:9]
        if kind != 6 or inten < 0.02 * GLOW_GAIN:
            continue
        (sx, sy), zc = cam.project((x, y, z))
        rad = max(2.0, size * 0.3 * cam.fpx / zc)
        x0, x1 = int(max(0, sx - rad * 2.5)), int(min(w, sx + rad * 2.5 + 1))
        y0, y1 = int(max(0, sy - rad * 2.0)), int(min(h, sy + rad * 2.0 + 1))
        if x1 <= x0 or y1 <= y0:
            continue
        yy, xx = np.mgrid[y0:y1, x0:x1]
        d2 = ((xx - sx) / rad) ** 2 + ((yy - sy) / (rad * 0.6)) ** 2
        cover[y0:y1, x0:x1] += np.exp(-d2 * 0.9) * 0.40 * min(1.0, inten / GLOW_GAIN)
    cover = np.clip(cover, 0.0, 0.6)[..., None]
    out = a * (1.0 - cover) + np.array([150.0, 144.0, 136.0]) * cover
    img.paste(Image.fromarray(out.astype(np.uint8)))


def frame_image(bd, f):
    cam = bd.cam(f['cam'])
    img = bd.render(f['cam'])
    draw_shapes(img, cam, f['world'] + draw_body.parts(f), bd.kit); draw_body.paste(img, cam, f)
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


def same_bodies(a, b, crop_box):
    """Pass O (the strips true to time): nothing of her and nothing of the things in view moved between two dumps."""
    if a['parts'] != b['parts']:
        return False
    x0, x1, y0, y1 = crop_box

    def seen(w):
        return [q for q in w if x0 - 1.0 <= q[2] <= x1 + 1.0 and y0 - 1.0 <= q[3] <= y1 + 1.0]
    return seen(a['world']) == seen(b['world'])


def sheet(cells, font, held=None):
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
        if held and held[i] > 1:
            # the cell stands for held[i] cells of the even step (a freeze in which nothing of her moved)
            d.text((x + cw - 34, y + 3), '\u00d7%d' % held[i], font=font, fill=(236, 214, 150))
    return out


def main(argv):
    argv = draw_body.take_args(argv)
    out_dir = argv[0]
    names = ('Q', 'P')
    strips = [1, 2, 3, 4]
    clips = None
    tool = None
    styles = ('on', 'off')
    jpeg = False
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
        elif argv[i] == '--look':
            # pass O, for looking while authoring: --look a:b:every:cx:cy:w:h:cell_w draws that window as strip 99
            v = [float(t) for t in argv[i + 1].split(':')]
            STRIPS[99] = (int(v[0]), int(v[1]), v[5], v[6], 0.0, int(v[2]), int(v[7]), (v[3], v[4]))
            strips = [99]
            i += 2
        elif argv[i] == '--record':
            RECORD_NOW[0] = argv[i + 1]
            i += 2
        elif argv[i] == '--jpg':
            jpeg = True
            i += 1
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
            held = []
            prev = None
            box = None
            if fixed is not None:
                box = (fixed[0] - wm / 2, fixed[0] + wm / 2, fixed[1] - hm / 2, fixed[1] + hm / 2)
            for f in d['frames']:
                fb = box
                if fb is None:
                    ground = f['cam'][1] - 2.6
                    fb = (f['cam'][3] - wm / 2, f['cam'][3] + wm / 2, ground + mid - hm / 2, ground + mid + hm / 2)
                if prev is not None and same_bodies(prev, f, fb):
                    held[-1] += 1      # pass O: a cell in which nothing of her moved is not drawn again
                    continue
                img, cam = frame_image(bd, f)
                cells.append(crop(img, cam, f, wm, hm, mid, cell_w, fixed))
                held.append(1)
                prev = f
            path = os.path.join(out_dir, '%s%d.%s' % (name, n, 'jpg' if jpeg else 'png'))
            if jpeg:
                sheet(cells, font, held).save(path, 'JPEG', quality=90)   # repair round: a sheet stays under 8 MB
            else:
                sheet(cells, font, held).save(path)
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
