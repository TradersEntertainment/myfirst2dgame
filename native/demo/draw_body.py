"""draw_body.py - body stage 1, item 5: the heroine's rendered body in the breath's strips, in place of the capsules.

draw_breath.py calls it from three lines (the import, `argv = draw_body.take_args(argv)` at the top of main, and the
line in frame_image that draws her parts); with no --body argument it changes nothing.

    /opt/sunturn/venv/bin/python native/demo/draw_breath.py <out_dir> --body [<rest.json>] [--body-samples 24]
                                [--body-tool <feel_tool>] [--strips 1,..,8] [--styles on] ...

With --body (the rest file of a figure: default pipeline/body/figure.py's, today pipeline/body/rest_h1.json):
- the breath's dump is made with the lab wearing her measures (`feel_tool dump-breath ... --body <rest>`), so the
  pole, its flame and the ribbon are where her hands hold them;
- the same steps are dumped by `feel_tool dump-bones` (the C++ solve the game will run: every bone, the skirt from
  its springs, a braid from the lab's), and each cell's body is rendered by Blender (pipeline/body/wear.py sprites:
  the rigged figure of rig_extras.py, the lab's camera, the dusk's light: cool from the sky, warm from the lit lamps
  the dump names) - one Blender run per strip and style, one render at a time, 2 threads; sprites are cached by step
  (<WORK>/sprites_<tag>/, keyed by everything the render depends on), so a strip drawn again renders nothing;
- frame_image pastes the sprite over the backdrop and the world's shapes and under the glows and the dust; her
  capsules are not drawn.
Nothing here poses her: what a strip shows is what the dump says the game will pose.
"""
import hashlib
import json
import os
import subprocess
import sys

import numpy as np
from PIL import Image, ImageFilter

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, os.path.join(REPO, 'pipeline', 'body'))
import figure  # noqa: E402

STATE = {'on': False, 'rest': None, 'tag': None, 'samples': 24, 'tool': None, 'frames': {}, 'sprites': {}, 'style': 'on'}
MARGIN = 0.45          # metres round her bones and pole that the sprite's border keeps
LIGHT = 'rim3'         # the sprite's light (pipeline/body/wear.py setup_dusk): part of the cache key
HALO_RGB = (150, 178, 226)   # the halo round her outline (paste): the dusk's sky colour, how strong, how wide (m)
HALO_LEVEL = 0.34
HALO_M = 0.038
STAFF = True           # the clock-headed staff in place of the plain pole (pipeline/body/wear.py Staff; --body-pole: the pole)


def take_args(argv):
    """Strips --body [rest], --body-samples n, --body-tool path, --body-pole from argv; with --body, replaces
    draw_breath's dump."""
    global STAFF
    out = []
    i = 0
    while i < len(argv):
        a = argv[i]
        if a == '--body':
            STATE['on'] = True
            if i + 1 < len(argv) and argv[i + 1].endswith('.json'):
                STATE['rest'] = os.path.abspath(argv[i + 1])
                i += 1
        elif a == '--body-samples':
            STATE['samples'] = int(argv[i + 1])
            i += 1
        elif a == '--body-pole':
            STAFF = False
        elif a == '--body-tool':
            STATE['tool'] = os.path.abspath(argv[i + 1])
            i += 1
        else:
            out.append(a)
        i += 1
    if STATE['on']:
        STATE['rest'] = STATE['rest'] or figure.REST
        with open(STATE['rest']) as f:
            rest = json.load(f)
        STATE['tag'] = os.path.splitext(os.path.basename(STATE['rest']))[0].replace('rest_', '')
        STATE['names'] = [b['name'] for b in rest['bones']]
        main = sys.modules.get('__main__')
        if main is not None and hasattr(main, 'dump'):
            STATE['orig_dump'] = main.dump
            main.dump = dump
    return out


def parts(f):
    """Her parts for draw_shapes: none when her body is drawn (the pole is in her sprite)."""
    return [] if STATE['on'] else f['parts']


def _tool(tool):
    return STATE['tool'] or tool or os.path.join(HERE, 'build', 'gcc20', 'feel_tool')


def dump(style, a, b, every, tool=None):
    """draw_breath.dump with the lab in her measures, then her bones for the same steps and their sprites."""
    db = sys.modules["__main__"]
    t = _tool(tool)
    out = subprocess.check_output(['nice', '-n', '10', t, 'dump-breath', db.RECORD_NOW[0], '--style', style, '--from', str(a), '--to', str(b),
                                   '--every', str(every), '--body', STATE['rest']])
    d = json.loads(out)
    k = db.GLOW_GAIN / d.get('glow_gain', 1.0)
    if abs(k - 1.0) > 1e-6:
        for f in d['frames']:
            for g in f['glows']:
                g[8] *= k
    if not d['replay_ok']:
        raise SystemExit('the replay under style %s did not end on its digest' % style)
    bones = json.loads(subprocess.check_output(['nice', '-n', '10', t, 'dump-bones', db.RECORD_NOW[0], '--style', style, '--from', str(a),
                                                '--to', str(b), '--every', str(every), '--body', STATE['rest']]))
    if not bones['replay_ok']:
        raise SystemExit('dump-bones did not end on the digest')
    STATE['style'] = style
    for f in bones['frames']:
        STATE['frames'][(style, f['step'])] = f
    _render(d['frames'], style)
    return d


def _cam(f):
    db = sys.modules["__main__"]
    bd_cam = db.Backdrops.cam(BD_PROBE, f['cam'])
    return bd_cam


class _Probe:
    """Just enough of draw_breath.Backdrops for its cam()."""

    def __init__(self):
        import draw_street as ds
        with open(os.path.join(ds.DATA, 'probe_feel.json'), encoding='utf-8') as fh:
            self.probe = json.load(fh)


BD_PROBE = None


def _border(cam, bf):
    import draw_street as ds
    pts = [b[:3] for b in bf['b'][1:]] + [p for s in bf['pole'] for p in s]     # (not the root: it stays at the origin)
    xs, ys = [], []
    for q in pts:
        for dx in (-MARGIN, MARGIN):
            for dy in (-MARGIN, MARGIN):
                (sx, sy), zc = cam.project((q[0] + dx, q[1] + dy, q[2]))
                if zc > 0.1:
                    xs.append(sx)
                    ys.append(sy)
    x0 = int(max(0, min(xs)))
    x1 = int(min(ds.W, max(xs) + 1))
    y0 = int(max(0, min(ys)))
    y1 = int(min(ds.H, max(ys) + 1))
    return [x0, y0, x1, y1]


def _render(frames, style):
    global BD_PROBE
    import draw_street as ds
    if BD_PROBE is None:
        BD_PROBE = _Probe()
    cache = os.path.join(figure.WORK, 'sprites_' + STATE['tag'])
    os.makedirs(cache, exist_ok=True)
    blend = os.path.join(figure.WORK, STATE['tag'] + '_rig.blend')
    cells = []
    for f in frames:
        bf = STATE['frames'].get((style, f['step']))
        if bf is None:
            continue
        cam = _cam(f)
        border = _border(cam, bf)
        if border[2] - border[0] < 4 or border[3] - border[1] < 4:
            continue
        names = STATE['names']
        cell = {'bones': {names[i]: bf['b'][i][:7] for i in range(len(names))}, 'pole': bf['pole'], 'tip': bf['lab']['pole_tip'],
                'lights': bf['lights'], 'cam': [[float(v) for v in cam.p], _target(cam), BD_PROBE.probe['lab']['camera']['fov_v']],
                'border': border}
        key = hashlib.sha1(json.dumps([cell, STATE['samples'], os.path.getmtime(blend), LIGHT, STAFF and 'staff2'], sort_keys=True).encode()).hexdigest()[:16]
        out = os.path.join(cache, '%s_%05d_%s.png' % (style, f['step'], key))
        STATE['sprites'][(style, f['step'])] = (out, border)
        if not os.path.exists(out):
            cell['out'] = out
            cells.append(cell)
    if not cells:
        return
    job = {'blend': blend, 'W': ds.W, 'H': ds.H, 'samples': STATE['samples'], 'cells': cells, 'staff': STAFF}
    jp = os.path.join(cache, 'job_%s.json' % style)
    with open(jp, 'w') as fh:
        json.dump(job, fh)
    print('[draw_body] rendering %d sprites (%s)' % (len(cells), STATE['tag']), flush=True)
    subprocess.run(['nice', '-n', '10', figure.PY, os.path.join(REPO, 'pipeline', 'body', 'wear.py'), 'sprites', jp], check=True,
                   stdout=subprocess.DEVNULL)


def px_per_m(cam, bf):
    """The frame's pixels a metre at her pelvis (her sprite's scale)."""
    if bf is None:
        return 60.0
    p = bf['lab']['pelvis']
    (ax, _), z = cam.project((p[0], p[1], p[2]))
    (bx, _), _ = cam.project((p[0] + 1.0, p[1], p[2]))
    return abs(bx - ax) if z > 0.1 else 60.0


def _target(cam):
    """A point the camera looks at (along its forward), in scene metres."""
    return [float(v) for v in (np.asarray(cam.p) + 21.0 * np.asarray(cam.f))]


def paste(img, cam, f):
    """Her sprite over what is drawn so far (the backdrop and the world's shapes), under the dust and the glows."""
    if not STATE['on']:
        return
    s = STATE['sprites'].get((STATE['style'], f['step']))
    if s is None or not os.path.exists(s[0]):
        return
    path, (x0, y0, x1, y1) = s
    sp = Image.open(path).convert('RGBA')
    if sp.size != (x1 - x0, y1 - y0):
        sp = sp.resize((x1 - x0, y1 - y0))
    layer = Image.new('RGBA', img.size, (0, 0, 0, 0))
    # (round 2, the jury: "at the game's size she melts into the dark stone": the dusk's sky behind her is a faint
    # cool glow round her outline, under her sprite: the rim's light spilling past her edge; her colours untouched)
    a = sp.split()[3].point(lambda v: 255 if v > 40 else 0)
    px = max(2, int(round(HALO_M * px_per_m(cam, STATE['frames'].get((STATE['style'], f['step']))))))
    halo_a = a.filter(ImageFilter.MaxFilter(2 * (px // 2) + 1)).filter(ImageFilter.GaussianBlur(px))
    halo_a = halo_a.point(lambda v: int(v * HALO_LEVEL))
    halo = Image.new('RGBA', sp.size, HALO_RGB + (0,))
    halo.putalpha(halo_a)
    layer.paste(halo, (x0, y0))
    img.alpha_composite(layer)
    layer = Image.new('RGBA', img.size, (0, 0, 0, 0))
    layer.paste(sp, (x0, y0))
    img.alpha_composite(layer)
