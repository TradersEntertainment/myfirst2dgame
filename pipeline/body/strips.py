"""strips.py - the study's strips: the lab's motion worn by the generated figure, beside the lab's capsules.

    cd /home/user/myfirst2dgame && nice -n 19 /opt/sunturn/venv/bin/python pipeline/body/strips.py [--strips a,b] [--sizes game,close]
        [--tag h1] [--source <rigged.glb>] [--samples 24] [--force]

Chain: pipeline/body/tools/build_dump.sh (our own dumper, built into /tmp against the lab's sources, read-only) ->
body_dump replays the showpiece record (feel_playthrough_breath_replay.txt) -> solve.py poses the figure from the lab's
joints -> wear.py renders every cell in Blender (Cycles, CPU, one thread) -> PIL lays each strip out: the body on the
top row, the lab's own capsule drawing of the same steps below, the same camera, crop and backdrop.
Writes previews/character/body/<tag>_<strip>_<size>.jpg.
"""
import argparse
import json
import math
import os
import subprocess
import sys

from PIL import Image, ImageDraw, ImageFont

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import figure  # noqa: E402
import solve  # noqa: E402

sys.path.insert(0, os.path.join(figure.REPO, 'native', 'demo'))
from draw_motion import part_polygon, TINTS, EDGE  # noqa: E402  (read-only use of the lab's drawing)

OUT = os.path.join(figure.REPO, 'previews', 'character', 'body')
PROBE = os.path.join(figure.REPO, 'Sunturn', 'Content', 'Sunturn', 'Data', 'probe_feel.json')
FONT = os.path.join(figure.REPO, 'Sunturn', 'Content', 'Sunturn', 'Data', 'fonts', 'ui.ttf')

# name: (from, to, every, Turkish title, English title)
STRIPS = {
    'run': (262, 294, 3, 'koşu', 'the run (4.8 m/s), steps 262-294'),
    'jump': (2600, 2662, 6, 'zıplama', 'a jump onto the step, 2600-2662'),
    'strike': (118, 162, 4, 'ilk vuruş', 'the first strike (contact 126), 118-162'),
    'line': (286, 380, 8, 'uzun çizgi', 'the long line (plant, vault, strike), 286-380'),
    'landing': (496, 544, 4, 'iniş', 'the landing from 2.2 m, 496-544'),
    'vault': (2692, 2812, 10, 'sırıkla atlama', 'the second vault, 2692-2812'),
    'roll': (1572, 1624, 4, 'yuvarlanma', 'the roll after the long line, 1572-1624'),
    'kneel': (1756, 1816, 5, 'diz üstü karşılama', 'the catch on one knee, the pole planted, 1756-1816'),
}
# size: (full frame width in px for the lab's 16.4 m, the crop window in metres (w, h))
SIZES = {'game': (1920, (3.0, 2.6)), 'close': (4800, (2.6, 2.4))}
BG = (38, 40, 48)


class Cam:
    """The lab's camera (draw_street.Cam's projection) for a W x H frame."""

    def __init__(self, cam, W, H):
        self.p = cam[0]
        t = cam[1]
        f = solve.sub(t, self.p)
        self.f = solve.norm(f)
        self.r = (1.0, 0.0, 0.0)
        self.u = (0.0, self.f[2], -self.f[1])
        self.W, self.H = W, H
        self.fpx = (H / 2.0) / math.tan(math.radians(cam[2]) / 2.0)
        self.off = (0.0, 0.0)

    def project(self, q):
        d = solve.sub(q, self.p)
        zc = solve.dot(d, self.f)
        return ((self.W / 2.0 + solve.dot(d, self.r) / zc * self.fpx - self.off[0],
                 self.H / 2.0 - solve.dot(d, self.u) / zc * self.fpx - self.off[1]), zc)


def run_dump(a, b):
    tool = figure.DUMP_TOOL
    if not os.path.exists(tool):
        subprocess.run(['nice', '-n', '19', 'sh', os.path.join(HERE, 'tools', 'build_dump.sh')], check=True)
    out = subprocess.check_output(['nice', '-n', '19', tool, figure.RECORD, '--from', str(a), '--to', str(b), '--every', '1'])
    d = json.loads(out)
    if not d['replay_ok']:
        raise SystemExit('the record did not replay to its digest')
    return {f['step']: f for f in d['frames']}


def lab_of(f):
    k = f['sk']
    lab = dict(k)
    lab['on_pole'] = [bool(v) for v in k['on_pole']]
    return lab


def crop_of(cam, f, win):
    """The crop rectangle (pixels) of a window win metres round her (centred on her pelvis, at her depth 0)."""
    px, py = f['sk']['pelvis'][0], f['sk']['pelvis'][1] + 0.05
    (x0, y0), _ = cam.project((px - win[0] / 2, py + win[1] / 2, 0.0))
    (x1, y1), _ = cam.project((px + win[0] / 2, py - win[1] / 2, 0.0))
    return [int(round(x0)), int(round(y0)), int(round(x1)), int(round(y1))]


def pole_segments(f, dv):
    """The pole as the lab draws it (pass O: up to four parts along its bow, tint 3), lowered with her; the depth of
    each joint is taken along the skeleton's pole line (the parts' own z is a drawing layer). A straight pole when
    the lab draws none."""
    a, b = f['sk']['pole_foot'], f['sk']['pole_tip']
    ab = solve.sub(b, a)
    L2 = max(solve.dot(ab, ab), 1e-9)
    segs = []
    for q in f['parts']:
        if q[1] != 3 or q[0] != 1:
            continue
        r = math.radians(q[7])
        p0 = (q[2], q[3])
        p1 = (q[2] - math.sin(r) * q[6], q[3] + math.cos(r) * q[6])
        pts = []
        for x, y in (p0, p1):
            t = max(0.0, min(1.0, ((x - a[0]) * ab[0] + (y - a[1]) * ab[1]) / max(ab[0] ** 2 + ab[1] ** 2, 1e-9)))
            pts.append(solve.add((x, y, a[2] + ab[2] * t), dv))
        segs.append(pts)
    if not segs:
        segs = [[solve.add(a, dv), solve.add(b, dv)]]
    segs.sort(key=lambda sg: solve.length(solve.sub(sg[0], solve.add(a, dv))))
    del L2
    return segs


def statics():
    with open(PROBE, encoding='utf-8') as fh:
        probe = json.load(fh)
    st = [s for s in probe['statics'] if s['asset'] in ('shape_cube', 'shape_cylinder')]
    st.sort(key=lambda s: -(s['pos'][2] + s['scale'][2] / 2))
    return st


def hexrgb(h, k=0.8):
    h = h.lstrip('#')
    return tuple(int(min(255, int(h[i:i + 2], 16) * k)) for i in (0, 2, 4))


def backdrop(cam, crop, f, sts):
    w, h = crop[2] - crop[0], crop[3] - crop[1]
    img = Image.new('RGBA', (w, h), BG + (255,))
    cam.off = (crop[0], crop[1])
    dr = ImageDraw.Draw(img)
    for s in sts:
        cx, y0, cz = s['pos']
        sw, sh, sd = s['scale']
        x0, x1, y1 = cx - sw / 2, cx + sw / 2, y0 + sh
        z0, z1 = cz - sd / 2, cz + sd / 2
        for face, k in (([(x0, y1, z0), (x1, y1, z0), (x1, y1, z1), (x0, y1, z1)], 0.9),
                        ([(x0, y0, z0), (x1, y0, z0), (x1, y1, z0), (x0, y1, z0)], 0.75)):
            pts = [cam.project(q)[0] for q in face]
            dr.polygon(pts, fill=hexrgb(s.get('tint', '#808080'), k))
    for q in sorted(f['world'], key=lambda q: -q[4]):
        z = q[4]
        pts = part_polygon(q, lambda x, y, z=z: cam.project((x, y, z))[0])
        dr.polygon(pts, fill=tuple(int(c * 0.8) for c in TINTS.get(q[1], (200, 200, 200))))
    return img


def capsules(img, cam, f):
    dr = ImageDraw.Draw(img)
    for q in sorted(f['parts'], key=lambda q: -q[4]):
        z = q[4]
        pts = part_polygon(q, lambda x, y, z=z: cam.project((x, y, z))[0])
        dr.polygon(pts, fill=TINTS.get(q[1], (200, 200, 200)), outline=EDGE.get(q[1]))


def font(size):
    try:
        return ImageFont.truetype(FONT, size)
    except OSError:
        return ImageFont.load_default()


def build(args):
    rest_path = os.path.join(figure.WORK, args.tag + '_rest.json')
    if not os.path.exists(rest_path) or args.prepare:
        cmd = ['nice', '-n', '19', figure.PY, os.path.join(HERE, 'wear.py'), 'rest', '--tag', args.tag, '--weights', args.weights]
        if args.source:
            cmd += ['--source', args.source]
        subprocess.run(cmd, check=True)
    with open(rest_path) as fh:
        rest = solve.Rest(json.load(fh))
    sts = statics()
    os.makedirs(OUT, exist_ok=True)
    report = {}
    for name in args.strips.split(','):
        a, b, every, tr, en = STRIPS[name]
        frames = run_dump(a, b)
        steps = list(range(a, b + 1, every))
        for size in args.sizes.split(','):
            W, win = SIZES[size]
            H = int(round(W * 9 / 16))
            cells = []
            for s in steps:
                f = frames[s]
                lab = lab_of(f)
                pos, rot, info = solve.solve(rest, lab)
                cam = Cam(f['cam'], W, H)
                crop = crop_of(cam, f, win)
                dv = (0.0, info['drop'], 0.0)
                pole = pole_segments(f, dv)
                cells.append({'name': '%s_%s_%05d' % (name, size, s), 'step': s, 'pos': pos, 'rot': rot, 'pole': pole,
                              'cam': f['cam'], 'crop': crop})
                report.setdefault(name, {})[s] = {k: round(v, 4) for k, v in info['short'].items() if v > 0.0005}
            poses = {'tag': args.tag, 'W': W, 'H': H, 'samples': args.samples, 'force': args.force, 'cells': cells}
            ppath = os.path.join(figure.WORK, 'poses_%s_%s_%s.json' % (args.tag, name, size))
            with open(ppath, 'w') as fh:
                json.dump(poses, fh)
            cell_dir = os.path.join(figure.WORK, 'cells_' + args.tag)
            subprocess.run(['nice', '-n', '19', figure.PY, os.path.join(HERE, 'wear.py'), 'render', ppath, cell_dir], check=True,
                           stdout=subprocess.DEVNULL)
            # the layout: body row over capsule row
            cw = max(c['crop'][2] - c['crop'][0] for c in cells)
            ch = max(c['crop'][3] - c['crop'][1] for c in cells)
            per_row = min(len(cells), 7 if size == 'close' else 13)
            nrows = (len(cells) + per_row - 1) // per_row
            gap, pad, head = 4, 10, 46 if size == 'game' else 70
            sheet = Image.new('RGB', (pad * 2 + per_row * cw + (per_row - 1) * gap,
                                      head + pad + nrows * (2 * ch + gap + 18) + pad), (16, 16, 18))
            dr = ImageDraw.Draw(sheet)
            ft = font(22 if size == 'game' else 40)
            fs = font(13 if size == 'game' else 22)
            dr.text((pad, 8), '%s / %s  -  %s  [%s]  üst: üretilmiş figür (%s)  alt: laboratuvarın kapsülleri' %
                    (tr, en, 'oyun boyu' if size == 'game' else 'yakın', size, args.tag), fill=(230, 226, 216), font=ft)
            for i, c in enumerate(cells):
                f = frames[c['step']]
                r, col = divmod(i, per_row)
                x = pad + col * (cw + gap)
                y = head + r * (2 * ch + gap + 18)
                cam = Cam(f['cam'], W, H)
                body = backdrop(cam, c['crop'], f, sts)
                fig = Image.open(os.path.join(cell_dir, c['name'] + '.png')).convert('RGBA')
                if fig.size != body.size:
                    fig = fig.resize(body.size)
                body.alpha_composite(fig)
                caps = backdrop(cam, c['crop'], f, sts)
                capsules(caps, cam, f)
                sheet.paste(body.convert('RGB'), (x, y))
                sheet.paste(caps.convert('RGB'), (x, y + ch + gap))
                dr.text((x + 4, y + 2 * ch + gap + 1), '%d  #%d' % (i + 1, c['step']), fill=(200, 196, 186), font=fs)
            out = os.path.join(OUT, '%s_%s_%s.jpg' % (args.tag, name, size))
            sheet.save(out, quality=90)
            print('[strips]', out, flush=True)
    with open(os.path.join(figure.WORK, 'short_%s.json' % args.tag), 'w') as fh:
        json.dump(report, fh, indent=1)


def pc_reference(args):
    """The two stills of the smallest PC test: the rest pose (every delta identity) and the lab's step 126 (the
    strike's contact, test pose 2), both from the lab's camera at step 126, the figure alone on grey."""
    with open(os.path.join(figure.WORK, args.tag + '_rest.json')) as fh:
        rest = solve.Rest(json.load(fh))
    f = run_dump(126, 126)[126]
    W, win = SIZES['close']
    H = int(round(W * 9 / 16))
    cam = Cam(f['cam'], W, H)
    crop = crop_of(cam, f, win)
    pos, rot, info = solve.solve(rest, lab_of(f))
    dv = (0.0, info['drop'], 0.0)
    pole = pole_segments(f, dv)
    px = f['sk']['pelvis'][0] - rest.hip_mid[0]              # the rest pose stood where she stands at 126
    rpos = [solve.add(h, (px, -0.46, 0.0)) for h in rest.head]
    far = [[(0.0, -50.0, 0.0), (0.0, -50.0, 0.1)]]
    fr = {'sk': {'pelvis': (px + rest.hip_mid[0], rest.hip_mid[1] - 0.46 + 0.05, 0.0)}}   # frame the whole rest figure
    rcrop = crop_of(cam, fr, win)
    cells = [{'name': 'pcref_rest', 'step': 126, 'pos': rpos, 'rot': rest.rot, 'pole': far, 'cam': f['cam'], 'crop': rcrop},
             {'name': 'pcref_126', 'step': 126, 'pos': pos, 'rot': rot, 'pole': pole, 'cam': f['cam'], 'crop': crop}]
    ppath = os.path.join(figure.WORK, 'poses_%s_pcref.json' % args.tag)
    with open(ppath, 'w') as fh:
        json.dump({'tag': args.tag, 'W': W, 'H': H, 'samples': args.samples, 'force': True, 'cells': cells}, fh)
    cell_dir = os.path.join(figure.WORK, 'cells_' + args.tag)
    subprocess.run(['nice', '-n', '19', figure.PY, os.path.join(HERE, 'wear.py'), 'render', ppath, cell_dir], check=True,
                   stdout=subprocess.DEVNULL)
    for c in cells:
        cc = c['crop']
        img = Image.new('RGBA', (cc[2] - cc[0], cc[3] - cc[1]), (120, 120, 120, 255))
        img.alpha_composite(Image.open(os.path.join(cell_dir, c['name'] + '.png')).convert('RGBA').resize(img.size))
        out = os.path.join(OUT, '%s_%s.jpg' % (args.tag, c['name']))
        img.convert('RGB').save(out, quality=92)
        print('[strips]', out, flush=True)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--strips', default=','.join(STRIPS))
    ap.add_argument('--sizes', default='game,close')
    ap.add_argument('--tag', default='h1')
    ap.add_argument('--source', default=None)
    ap.add_argument('--weights', default='own')
    ap.add_argument('--samples', type=int, default=24)
    ap.add_argument('--prepare', action='store_true')
    ap.add_argument('--force', action='store_true')
    ap.add_argument('--pc-ref', action='store_true', help='only the two stills of the PC axis test')
    a = ap.parse_args()
    pc_reference(a) if a.pc_ref else build(a)


if __name__ == '__main__':
    main()
