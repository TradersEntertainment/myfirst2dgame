"""Step 3b: the game camera's frames with the fitted pieces in place, beside the engine's stills.

    /opt/sunturn/venv/bin/python -m playkit.compose [--ground] [x ...]     (from pipeline/; default 54 62 70 80)
writes previews/feel_lab/kit/frame_<x>.jpg (1920 x 1080: the draft frame) and frame_<x>_vs_engine.jpg for
the x where an engine still was taken (PAIRS), each half 960 x 540.

The frame behind is native/demo/draw_street.py's (imported, read only; its own main() is never called: it would
write into previews/feel_lab/): the street's cards far to near, the strip's blocks and stone faces. Left out: the
pale shapes of the iron (zone 2 statics at the play plane z 0.35), the zone 3 dressing (door-lamp rods and the
house boxes, which the engine hides behind its cards). On top: the iron layer that render.py made at the same
camera (_cache/frames/iron_<x>.png), with --ground also the generated wall and lane top (ground_<x>.png) laid
over the strip's own stone, then the figure's box and the HUD's first lines, as draw_street draws them.
"""
import json
import os
import subprocess
import sys

sys.dont_write_bytecode = True

from PIL import Image, ImageDraw, ImageFont

from . import common as C

sys.path.insert(0, os.path.join(C.REPO, 'native', 'demo'))
import draw_street as DS          # noqa: E402  (read only)

# The engine's stills and the camera x each was taken at, found by matching each still's house row against
# draw_street's composite (x 50..85 in 0.5 m steps, best normalised correlation; the match script's numbers are in
# docs/handoff/reports/playkit__fit_study.md). strip_S_62 and strip_S_70 were taken a few metres off their names.
PAIRS = {
    54.0: ('feel_lab_roundS/strip_S_54.jpg', 'left', 'engine, round S: strip_S_54 (camera x ~54.5, corr 0.78)'),
    60.0: ('feel_lab_roundS/strip_S_70.jpg', 'left', 'engine, round S: strip_S_70 (camera x ~60.0, corr 0.76)'),
    72.0: ('feel_lab_roundN/hit_13_s3_answer_12.jpg', 'full', 'engine, round N: hit_13 (camera x ~72, weak match 0.25)'),
    79.0: ('feel_lab_roundN/hit_15_s3_exhale.jpg', 'full', 'engine, round N: hit_15 (camera x ~79 from the post at 76.5)'),
}
RUNS = os.path.join(C.REPO, 'docs', 'handoff', 'pc_runs', '2026-11-29')


def iron_static(s):
    """The pale shapes this stage replaces: everything at the play plane of zone 2 (z 0.35) and the zone 3
    dressing (door-lamp rods at z 1.66, house boxes at z 4.1)."""
    z = s['pos'][2]
    return s['asset'] in ('shape_cube', 'shape_cylinder', 'shape_sphere') and (abs(z - 0.35) < 0.2 or abs(z - 1.66) < 0.01 or abs(z - 4.1) < 0.01)


def background(x, probe, strip, files, cards, ground_layer=None):
    W, H = DS.W, DS.H
    cam_p = probe['lab']['camera']
    fy = DS.feet_y(strip['blocks'], x)
    cam = DS.Cam(x, fy, cam_p)
    canvas = Image.new('RGBA', (W, H), (20, 22, 30, 255))
    far = [c for c in cards if c['z'] >= DS.NEAR]
    near = [c for c in cards if c['z'] < DS.NEAR]
    for c in far:
        if c['asset'] in files and os.path.exists(files[c['asset']]):
            DS.draw_card(canvas, cam, c, files[c['asset']])
    dr = ImageDraw.Draw(canvas)
    statics = [s for s in probe['statics'] if s['asset'] in ('shape_cube', 'shape_cylinder') and not iron_static(s)]
    statics.sort(key=lambda s: -(s['pos'][2] + s['scale'][2] / 2))
    for s in statics:
        skin = abs(s['scale'][1] - 0.01) < 1e-6
        DS.draw_box(dr, cam, s['pos'], s['scale'], s.get('tint', '#808080'), response=DS.K2_RESPONSE if skin else None)
    for c in near:
        if c['asset'] in files and os.path.exists(files[c['asset']]):
            DS.draw_card(canvas, cam, c, files[c['asset']])
    if ground_layer is not None:
        canvas.alpha_composite(ground_layer)
    return canvas, cam, fy


def hud(canvas, probe, cam, fy, x, fonts, figure=True):
    dr = ImageDraw.Draw(canvas)
    if figure:
        DS.draw_box(dr, cam, (x, fy, 0.0), (0.45, 1.7, 0.3), probe['looks']['body'], k=0.9)
    font_t, font_u = fonts
    t = probe['texts']
    dr.text((48, 30), t['title'], font=font_t, fill=(244, 233, 208))
    dr.text((48, 72), t['not_game'] + '   ' + t['title_en'] + ' · ' + t['not_game_en'], font=font_u, fill=(244, 233, 208))


def engine_still(x):
    if x not in PAIRS:
        return None, None
    path, half, label = PAIRS[x]
    im = Image.open(os.path.join(RUNS, path)).convert('RGB')
    if half == 'left':
        im = im.crop((0, 0, im.width // 2, im.height))
    return im.resize((960, 540), Image.LANCZOS), label


def glows(canvas, cam, lamps):
    """The lab's flame glow at each lit lamp (a soft disc in the hour's colour, as the engine's Flame glow quad):
    drawn so the lantern can be judged around its light. Size 0.20 m and 0.07 m (world_view)."""
    import numpy as np
    W, H = canvas.size
    acc = np.zeros((H, W, 3), np.float32)
    yy, xx = np.mgrid[0:H, 0:W]
    for L in lamps:
        (sx, sy), zc = cam.project(L['at'])
        for size, rgb, gain in ((0.20, L['rgb'], 0.9), (0.07, (1.0, 0.85, 0.6), 1.0)):
            r = size / zc * cam.fpx
            d2 = ((xx - sx) ** 2 + (yy - sy) ** 2) / (r * r + 1e-6)
            g = np.exp(-d2 * 2.0) * gain
            acc += g[..., None] * np.array(rgb, np.float32)[None, None, :]
    base = np.asarray(canvas.convert('RGB'), np.float32) / 255.0
    out = 1.0 - (1.0 - base) * (1.0 - np.clip(acc, 0, 1))
    canvas.paste(Image.fromarray((out * 255).astype('uint8')).convert('RGBA'))


def main(argv):
    ground = '--ground' in argv
    xs = [float(a) for a in argv if not a.startswith('--')] or [54.0, 60.0, 62.0, 70.0, 72.0, 79.0, 80.0]
    probe = json.loads(subprocess.check_output([C.FEEL_TOOL, 'probe-json']))
    with open(os.path.join(DS.DATA, 'probe_feel.json'), encoding='utf-8') as f:
        probe['backdrop'] = json.load(f).get('backdrop', [])      # the cards (the tool's probe has the same)
    strip = json.loads(subprocess.check_output([C.FEEL_TOOL, 'dump-strip']))
    files = DS.card_files()
    cards = sorted(probe.get('backdrop', []), key=lambda c: (-c['z'], c['x']))
    try:
        fonts = (ImageFont.truetype(os.path.join(DS.DATA, 'fonts', 'title.ttf'), 30),
                 ImageFont.truetype(os.path.join(DS.DATA, 'fonts', 'ui.ttf'), 15))
    except OSError:
        fonts = (ImageFont.load_default(), ImageFont.load_default())
    os.makedirs(C.PREV, exist_ok=True)
    for x in xs:
        xi = int(round(x))
        gl = None
        if ground:
            gp = os.path.join(C.CACHE, 'frames', 'ground_%d.png' % xi)
            gl = Image.open(gp).convert('RGBA')
        canvas, cam, fy = background(x, probe, strip, files, cards, gl)
        iron = Image.open(os.path.join(C.CACHE, 'frames', 'iron_%d.png' % xi)).convert('RGBA')
        canvas.alpha_composite(iron)
        with open(os.path.join(C.CACHE, 'frames', 'iron_%d.png.json' % xi)) as f:
            glows(canvas, cam, json.load(f)['lamps'])
        hud(canvas, probe, cam, fy, x, fonts)
        dr = ImageDraw.Draw(canvas)
        dr.text((DS.W - 520, DS.H - 30), 'playkit draft x = %g m: generated pieces fitted to the rule%s' % (x, ' + generated ground' if ground else ''),
                font=fonts[1], fill=(200, 200, 200))
        tag = '_ground' if ground else ''
        full = os.path.join(C.PREV, 'frame_%d%s.jpg' % (xi, tag))
        canvas.convert('RGB').save(full, 'JPEG', quality=92)
        still, label = engine_still(x)
        if still is None:
            print('wrote', os.path.relpath(full, C.REPO))
            continue
        pair = Image.new('RGB', (1920, 540 + 40), (16, 16, 18))
        pair.paste(canvas.convert('RGB').resize((960, 540), Image.LANCZOS), (0, 40))
        pair.paste(still, (960, 40))
        pd = ImageDraw.Draw(pair)
        pd.text((12, 10), 'playkit draft (Cycles, dusk light; street = draw_street cards): x %g' % x, font=fonts[1], fill=(230, 222, 200))
        pd.text((972, 10), label, font=fonts[1], fill=(230, 222, 200))
        out = os.path.join(C.PREV, 'frame_%d%s_vs_engine.jpg' % (xi, tag))
        pair.save(out, 'JPEG', quality=90)
        print('wrote', os.path.relpath(full, C.REPO), '+', os.path.relpath(out, C.REPO))
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
