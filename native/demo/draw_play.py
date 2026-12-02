#!/usr/bin/env python3
"""draw_play.py - drafts of a combat chapter in the game's frame (the integration's engineer B, 2026-12-01): a committed
record of the combat test chapter (Content/Sunturn/Data/combat_lab_<name>_replay.txt) replayed by the lab's real loop to
chosen steps, and each frame drawn as the engine camera sees it (1920 x 1080, the lab's camera: FeelLab::project's
projection), from the lab's own data only:

  - the chapter's statics (probe_combat_lab.json "statics": the floor, the ledges, the walls) as their front faces;
  - her figure (the lab's pose parts) as boxes in the body's tint, the lab's glows (lamp flames, her pole's flame, dust);
  - the fight's view (Shell/Demo/st_play_view.h): every PART as the box of its asset's size (a stand-in: the generated
    pieces do not exist yet; the box is turned by the part's own rotation and named by its asset id), the slash arc in
    its staff level's tint, the rings, the fight's glows (sparks of light, embers, the candle), and the HUD as the shell
    is to draw it (her flames and the energy bar top left, the keeper's health and poise bars at the bottom centre, the
    spark count for 3 s after it changes, E's prompt, the forge's panel, the help strip's lines of the moment).

A sketch of what the shell must draw and where, NOT a lighting prediction.

  /opt/sunturn/venv/bin/python native/demo/draw_play.py <combat_lab_tests> <record> <steps a,b,...> <out dir> [--name n,n,...]

writes <out dir>/<record>_<step>.png (or the given names).
"""
import json
import math
import os
import subprocess
import sys

from PIL import Image, ImageDraw, ImageFilter, ImageFont

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(os.path.dirname(HERE))
DATA = os.path.join(REPO, 'Sunturn', 'Content', 'Sunturn', 'Data')
W, H = 1920, 1080


def font(size, bold=False):
    name = 'DejaVuSans-Bold.ttf' if bold else 'DejaVuSans.ttf'
    path = os.path.join('/usr/share/fonts/truetype/dejavu', name)
    return ImageFont.truetype(path, size) if os.path.exists(path) else ImageFont.load_default()


F12, F14, F16, F18, F22, F26 = font(12), font(14), font(16), font(18), font(22, True), font(26, True)

# the boxes of the assets (metres, in the part's own frame about its pivot: x toward its head, y up, z away from the
# camera): the effects' and props' from their sidecars' sizes, the creatures' from the parts specs' sizes (stand-ins)
BOXES = {
    'pk_foe_moth_body': ((-0.18, 0.20), (-0.08, 0.08), (-0.05, 0.05)),
    'pk_foe_moth_wing_l': ((-0.14, 0.12), (-0.01, 0.01), (0.0, 0.34)),
    'pk_foe_moth_wing_r': ((-0.14, 0.12), (-0.01, 0.01), (-0.34, 0.0)),
    'pk_foe_beetle_body': ((-0.48, 0.34), (-0.20, 0.20), (-0.26, 0.26)),
    'pk_foe_beetle_claw_l': ((0.0, 0.40), (-0.06, 0.06), (-0.03, 0.07)),
    'pk_foe_beetle_claw_r': ((0.0, 0.40), (-0.06, 0.06), (-0.07, 0.03)),
    'pk_foe_beetle_legs_l': ((-0.32, 0.30), (-0.29, 0.0), (0.0, 0.14)),
    'pk_foe_beetle_legs_r': ((-0.32, 0.30), (-0.29, 0.0), (-0.14, 0.0)),
    'pk_foe_crow_body': ((-0.36, 0.28), (-0.11, 0.11), (-0.08, 0.08)),
    'pk_foe_crow_wing_l': ((-0.22, 0.16), (-0.01, 0.01), (0.0, 0.53)),
    'pk_foe_crow_wing_r': ((-0.22, 0.16), (-0.01, 0.01), (-0.53, 0.0)),
    'pk_foe_crow_head': ((-0.02, 0.20), (-0.07, 0.10), (-0.06, 0.06)),
    'pk_lokum_tortoise': ((-0.36, 0.36), (0.0, 0.46), (-0.30, 0.30)),
    'pk_prop_arena_gate': ((-0.60, 0.60), (0.0, 4.50), (-0.125, 0.125)),
    'pk_prop_ground_lamp': ((-0.17, 0.17), (0.0, 0.79), (-0.17, 0.17)),
    'pk_prop_crate': ((-0.385, 0.385), (0.0, 0.76), (-0.385, 0.385)),
    # the repair after the integration's review: a niche's breakable and a cracked floor's slab (st_play_view.cpp)
    'pk_prop_niche': ((-0.50, 0.50), (0.0, 1.20), (-0.30, 0.30)),
    'pk_prop_cracked_slab': ((-1.00, 1.00), (0.0, 0.30), (-1.00, 1.00)),
    'pk_prop_weight_plate': ((-0.60, 0.60), (0.0, 0.08), (-0.60, 0.60)),
    'pk_prop_plate_door': ((-0.155, 0.155), (0.0, 2.99), (-0.62, 0.62)),
    'pk_prop_pogo_bulb': ((-0.11, 0.11), (-1.43, 0.0), (-0.10, 0.10)),
    'pk_prop_gear_platform': ((-1.19, 1.19), (-0.32, 0.0), (-1.19, 1.19)),
    'pk_prop_pendulum_rod': ((-0.04, 0.04), (-1.0, 0.0), (-0.04, 0.04)),
    'pk_fx_ember': ((-0.055, 0.055), (-0.04, 0.04), (-0.045, 0.045)),
    'pk_fx_feather': ((-0.225, 0.225), (-0.045, 0.045), (-0.015, 0.015)),
    'pk_fx_smoke_orb': ((-0.24, 0.24), (-0.25, 0.25), (-0.24, 0.24)),
    'pk_fx_spanner': ((-0.24, 0.24), (-0.05, 0.05), (-0.01, 0.01)),
    'pk_fx_saw_wheel': ((-0.70, 0.70), (-0.70, 0.70), (-0.05, 0.05)),
    'pk_fx_shock_ring': ((-1.0, 1.0), (0.0, 0.06), (-1.0, 1.0)),
    'pk_fx_sun_crescent': ((-0.31, 0.31), (0.0, 1.20), (-0.045, 0.045)),
}
KEEPER_H = 3.63


def keeper_box(asset):
    """keeper1's parts about their pivots (fractions of its height: st_play_view.cpp's rig)"""
    h = KEEPER_H
    part = asset.split('_', 2)[-1]
    if part == 'body':
        # the torso and the upper cloak above the cloak's top (0.42 h): its pivot at the hips (0.46 h)
        return ((-0.13 * h, 0.13 * h), (-0.04 * h, 0.36 * h), (-0.11 * h, 0.11 * h))
    if part in ('head', 'tail'):
        return ((-0.07 * h, 0.07 * h), (0.0, 0.16 * h), (-0.07 * h, 0.07 * h))
    if part in ('arm_r', 'sleeve_r', 'arm_saw'):
        return ((-0.03 * h, 0.03 * h), (-0.62 * h, 0.03 * h), (-0.03 * h, 0.03 * h))   # the arm and its halberd
    if part in ('arm_l', 'sleeve_l', 'arm_hammer'):
        return ((-0.03 * h, 0.03 * h), (-0.36 * h, 0.03 * h), (-0.03 * h, 0.03 * h))
    if part == 'cloak':
        return ((-0.16 * h, 0.16 * h), (-0.42 * h, 0.0), (-0.14 * h, 0.14 * h))
    return ((-0.2, 0.2), (-0.2, 0.2), (-0.2, 0.2))


def qrot(q, v):
    x, y, z, w = q
    vx, vy, vz = v
    # v' = q v q*
    ix = w * vx + y * vz - z * vy
    iy = w * vy + z * vx - x * vz
    iz = w * vz + x * vy - y * vx
    iw = -x * vx - y * vy - z * vz
    return (ix * w + iw * -x + iy * -z - iz * -y,
            iy * w + iw * -y + iz * -x - ix * -z,
            iz * w + iw * -z + ix * -y - iy * -x)


class Camera:
    def __init__(self, c):
        self.c = c['pos']
        t = c['target']
        fw = [t[i] - self.c[i] for i in range(3)]
        n = math.sqrt(sum(a * a for a in fw))
        self.fw = [a / n for a in fw]
        r = [self.fw[2], 0.0, -self.fw[0]]
        rl = math.sqrt(r[0] * r[0] + r[2] * r[2])
        self.r = [a / rl for a in r]
        f, r = self.fw, self.r
        self.u = [f[1] * r[2] - f[2] * r[1], f[2] * r[0] - f[0] * r[2], f[0] * r[1] - f[1] * r[0]]
        self.th = math.tan(0.5 * c['fov_v'] * math.pi / 180.0)

    def p(self, v):
        d = [v[i] - self.c[i] for i in range(3)]
        zc = sum(d[i] * self.fw[i] for i in range(3))
        if zc < 0.01:
            return None
        xc = sum(d[i] * self.r[i] for i in range(3))
        yc = sum(d[i] * self.u[i] for i in range(3))
        return (960.0 + xc / (zc * self.th * 16.0 / 9.0) * 960.0, 540.0 - yc / (zc * self.th) * 540.0)

    def scale_at(self, v):
        """pixels per metre at the point's depth"""
        d = [v[i] - self.c[i] for i in range(3)]
        zc = sum(d[i] * self.fw[i] for i in range(3))
        return 540.0 / (zc * self.th) if zc > 0.01 else 0.0


def hull(pts):
    pts = sorted(set(pts))
    if len(pts) <= 2:
        return pts

    def cross(o, a, b):
        return (a[0] - o[0]) * (b[1] - o[1]) - (a[1] - o[1]) * (b[0] - o[0])
    lo, hi = [], []
    for p in pts:
        while len(lo) >= 2 and cross(lo[-2], lo[-1], p) <= 0:
            lo.pop()
        lo.append(p)
    for p in reversed(pts):
        while len(hi) >= 2 and cross(hi[-2], hi[-1], p) <= 0:
            hi.pop()
        hi.append(p)
    return lo[:-1] + hi[:-1]


def hexrgb(h):
    h = h.lstrip('#')
    return tuple(int(h[i:i + 2], 16) for i in (0, 2, 4))


def draw_frame(fr, probe, out_path, title):
    cam = Camera(fr['camera'])
    img = Image.new('RGB', (W, H))
    # dusk: a plain gradient (the cards are not drawn: a test rig)
    px = img.load()
    for y in range(H):
        k = y / H
        col = (int(58 + 50 * k), int(52 + 40 * k), int(70 + 22 * k))
        for x in range(W):
            px[x, y] = col
    d = ImageDraw.Draw(img, 'RGBA')
    # the statics' front faces
    for s in probe.get('statics', []):
        x, y, z = s['pos']
        sx, sy, sz = s['scale']
        zf = z - 0.5 * sz
        corners = [cam.p((x - sx / 2, y, zf)), cam.p((x + sx / 2, y, zf)), cam.p((x + sx / 2, y + sy, zf)), cam.p((x - sx / 2, y + sy, zf))]
        if None in corners:
            continue
        d.polygon(corners, fill=hexrgb(s.get('tint', '#555555')) + (255,))
        top = [cam.p((x - sx / 2, y + sy, zf)), cam.p((x + sx / 2, y + sy, zf)), cam.p((x + sx / 2, y + sy, z + 0.5 * sz)),
               cam.p((x - sx / 2, y + sy, z + 0.5 * sz))]
        if None not in top:
            d.polygon(top, fill=(120, 112, 100, 255))
    # glows go on a layer of their own, added (they are light)
    glow = Image.new('RGB', (W, H))
    gd = ImageDraw.Draw(glow)

    def add_glow(g, gain=1.0):
        c = cam.p(g['pos'])
        if c is None:
            return
        ppm = cam.scale_at(g['pos'])
        rx = max(1.0, 0.5 * g['size'] * ppm)
        ry = max(1.0, 0.5 * (g['height'] if g['height'] > 0 else g['size']) * ppm)
        lv = min(1.0, g['i'] * gain)
        col = tuple(int(255 * min(1.0, ch * lv)) for ch in g['rgb'])
        if g.get('angle', 0.0):
            a = math.radians(g['angle'])
            dx, dy = math.cos(a) * rx, -math.sin(a) * rx
            gd.line([(c[0] - dx, c[1] - dy), (c[0] + dx, c[1] + dy)], fill=col, width=max(1, int(2 * ry)))
        else:
            gd.ellipse([c[0] - rx, c[1] - ry, c[0] + rx, c[1] + ry], fill=col)
    for g in fr['lab_glows']:
        add_glow(g, 0.9)
    for g in fr['view']['glows']:
        add_glow(g, 0.9)
    glow = glow.filter(ImageFilter.GaussianBlur(4))
    # the parts (stand-in boxes turned by their rotation, named)
    labels = []
    for p in sorted(fr['view']['parts'], key=lambda q: -q['pos'][2]):
        a = p['asset']
        if a == 'pk_fx_slash_arc':
            continue
        # a piece named by the chapter's data stands in as its kind's prop (the dump's "standin")
        box = BOXES.get(a) or BOXES.get(p.get('standin', '')) or (keeper_box(a) if a.startswith('pk_keeper') else
                                                                ((-0.2, 0.2), (-0.2, 0.2), (-0.2, 0.2)))
        s = p['scale']
        pts = []
        for xi in box[0]:
            for yi in box[1]:
                for zi in box[2]:
                    v = qrot(p['rot'], (xi * s[0], yi * s[1], zi * s[2]))
                    q = cam.p((p['pos'][0] + v[0], p['pos'][1] + v[1], p['pos'][2] + v[2]))
                    if q is not None:
                        pts.append((round(q[0], 1), round(q[1], 1)))
        poly = hull(pts)
        if len(poly) < 3:
            continue
        role = p['role']
        base = {'foe': (150, 146, 138), 'keeper': (96, 92, 104), 'keeper_copy': (48, 52, 74), 'projectile': (170, 120, 80),
                'gate': (70, 70, 74), 'prop': (150, 120, 84), 'lokum': (110, 128, 96), 'ring': (240, 200, 120)}.get(role, (140, 140, 140))
        t = p['tint']
        col = tuple(int(base[i] * (1 - t[3]) + 255 * t[i] * t[3]) for i in range(3))
        if p['flash'] > 0:
            col = tuple(int(c + (255 - c) * p['flash']) for c in col)
        alpha = int(255 * max(0.15, min(1.0, p['fade'])))
        d.polygon(poly, fill=col + (alpha,), outline=(30, 28, 26, 255))
        if role in ('foe', 'keeper', 'gate', 'lokum') and a.endswith(('_body', '_gate', '_tortoise')):
            cx = sum(q[0] for q in poly) / len(poly)
            cy = min(q[1] for q in poly)
            labels.append((cx, cy - 18, a.replace('pk_', '')))
    # her figure (the lab's pose parts: boxes in the play plane)
    for part in fr['her']['parts']:
        bx, by, bz = part['base']
        sx, sy, sz = part['size']
        a = math.radians(part['roll'])
        ux, uy = -math.sin(a), math.cos(a)
        rx, ry = math.cos(a), math.sin(a)
        cs = [(bx - rx * sx / 2, by - ry * sx / 2), (bx + rx * sx / 2, by + ry * sx / 2),
              (bx + rx * sx / 2 + ux * sy, by + ry * sx / 2 + uy * sy), (bx - rx * sx / 2 + ux * sy, by - ry * sx / 2 + uy * sy)]
        q = [cam.p((c[0], c[1], bz)) for c in cs]
        if None in q:
            continue
        tint = [(236, 230, 220), (214, 208, 198), (127, 135, 145), (139, 111, 78), (200, 160, 80), (207, 201, 189), (94, 90, 85),
                (233, 238, 240), (154, 120, 64), (142, 140, 143), (74, 66, 58), (146, 43, 47)][min(part['tint'], 11)]
        d.polygon(q, fill=tint + (255,))
    # the slash arc (its tint, fading over its 14 steps)
    for sl in fr['view']['slashes']:
        r = 1.75 * sl['scale']
        n = 24
        pts = []
        half = 36.0
        for i in range(n + 1):
            ang = math.radians(sl['angle'] - half + 2 * half * i / n)
            pts.append(cam.p((sl['centre'][0] + r * math.cos(ang), sl['centre'][1] + r * math.sin(ang), sl['centre'][2])))
        pts = [q for q in pts if q is not None]
        fade = 1.0 - sl['age'] / max(1, sl['steps'])
        col = tuple(int(255 * min(1.0, c * 1.4)) for c in sl['rgb'])
        if len(pts) > 1:
            d.line(pts, fill=col + (int(255 * max(0.3, fade)),), width=9)
            d.line(pts, fill=(255, 250, 235, int(200 * max(0.3, fade))), width=3)
    for rg in fr['view']['rings']:
        c = cam.p(rg['at'])
        if c is None:
            continue
        rr = rg['radius'] * cam.scale_at(rg['at'])
        d.ellipse([c[0] - rr, c[1] - rr, c[0] + rr, c[1] + rr], outline=(255, 220, 140, int(255 * rg['fade'])), width=4)
    # compose the light
    img = Image.composite(img, img, Image.new('L', (W, H), 255))
    base = img.load()
    gl = glow.load()
    for y in range(0, H):
        for x in range(0, W):
            g = gl[x, y]
            if g != (0, 0, 0):
                b = base[x, y]
                base[x, y] = (min(255, b[0] + g[0]), min(255, b[1] + g[1]), min(255, b[2] + g[2]))
    d = ImageDraw.Draw(img, 'RGBA')
    for (x, y, t) in labels:
        d.text((x - 4 * len(t), y), t, fill=(250, 246, 236, 230), font=F14)
    # ---- the HUD (as the shell is to draw it: ruling 22) ----
    h = fr['view']['hud']
    for i in range(h['max_flames']):
        x0 = 40 + i * 34
        lit = i < h['flames']
        d.ellipse([x0, 36, x0 + 22, 64], fill=((255, 170, 70, 255) if lit else (70, 60, 56, 200)), outline=(40, 30, 24, 255))
        if lit:
            d.ellipse([x0 + 6, 46, x0 + 16, 62], fill=(255, 236, 190, 255))
    d.rectangle([40, 76, 40 + 220, 84], fill=(30, 28, 26, 200))
    d.rectangle([40, 76, 40 + int(220 * h['energy']), 84], fill=(255, 214, 120, 255))
    if h['sparks_shown']:
        d.text((1700, 36), '%d kıvılcım · sparks' % h['sparks'], fill=(255, 226, 160, 255), font=F18)
    if h['keeper']:
        x0, w0 = 560, 800
        d.text((x0, 952), '%s · %s' % (h['keeper_name_tr'], h['keeper_name_en']), fill=(240, 232, 220, 255), font=F18)
        d.rectangle([x0, 980, x0 + w0, 996], fill=(20, 18, 18, 220))
        d.rectangle([x0, 980, x0 + int(w0 * h['keeper_health']), 996], fill=(214, 206, 196, 255))
        d.rectangle([x0, 1002, x0 + w0, 1008], fill=(20, 18, 18, 220))
        d.rectangle([x0, 1002, x0 + int(w0 * h['keeper_poise']), 1008], fill=(228, 186, 76, 255))
    if h['prompt'] != 'none':
        c = cam.p(h['prompt_at'])
        if c is not None:
            word = {'talk': 'E Konuş · Talk', 'enter': 'E Gir · Enter', 'room': 'E Gir · Enter', 'leave': 'E Çık · Leave',
                    'ring': 'E Çal · Ring'}.get(h['prompt'], h['prompt'])
            d.rounded_rectangle([c[0] - 80, c[1] - 16, c[0] + 80, c[1] + 16], 10, fill=(20, 18, 16, 190))
            d.text((c[0] - 70, c[1] - 11), word, fill=(255, 240, 210, 255), font=F16)
    if h['fade'] > 0:
        d.rectangle([0, 0, W, H], fill=(12, 8, 6, int(255 * h['fade'])))
    if fr['view']['forge']:
        d.rounded_rectangle([600, 150, 1320, 930], 16, fill=(24, 20, 18, 236), outline=(200, 160, 80, 255), width=2)
        y = 172
        for ln in fr['view']['forge']:
            role = ln['role']
            fnt = F22 if role == 0 else (F18 if role in (3, 4) else F14)
            col = (255, 214, 120, 255) if role == 4 else ((240, 232, 220, 255) if ln['can'] else (170, 160, 150, 255))
            if role == 4:
                d.rectangle([612, y - 2, 1308, y + 22], fill=(80, 62, 30, 200))
            d.text((630 if role not in (5,) else 660, y), ln['tr'], fill=col, font=fnt)
            y += 22 if role not in (0,) else 30
            if ln['en'] and role in (0, 3, 4):
                d.text((630, y), ln['en'], fill=(190, 182, 170, 255), font=F14)
                y += 18
            if y > 910:
                break
    if fr['view']['help']:
        # the director's ruling (2026-12-01): only the moment's lines, at most four, one verb a line
        # ("Shift  atıl · dash"), each faded by its alpha; the reason is the draft's own small note (not drawn in game)
        y = 1080 - 24 * len(fr['view']['help']) - 24
        for ln in fr['view']['help']:
            a = max(0.0, min(1.0, ln['alpha']))
            text = '%s  %s · %s' % (ln['keys'], ln['tr'], ln['en'])
            w = d.textlength(text, font=F16)
            d.rounded_rectangle([1880 - w - 16, y - 3, 1888, y + 20], 8, fill=(16, 14, 12, int(170 * a)))
            d.text((1880 - w - 8, y), text, fill=(240, 232, 218, int(255 * a)), font=F16)
            d.text((1880 - w - 120, y + 3), '(%s)' % ln['why'], fill=(150, 150, 150, int(200 * a)), font=F12)
            y += 24
    # the draft's own caption (not the HUD)
    d.text((40, 1040), title, fill=(255, 255, 255, 200), font=F16)
    img.save(out_path)


def main(argv):
    if len(argv) < 4:
        print(__doc__)
        return 2
    tool, record, steps, out_dir = argv[:4]
    names = argv[argv.index('--name') + 1].split(',') if '--name' in argv else None
    os.makedirs(out_dir, exist_ok=True)
    dump = os.path.join(out_dir, '%s_dump.json' % record)
    r = subprocess.run([tool, 'dump_view', record, steps, dump, DATA], capture_output=True, text=True)
    if r.returncode != 0:
        print(r.stdout, r.stderr)
        return 1
    frames = json.load(open(dump, encoding='utf-8'))['frames']
    probe = json.load(open(os.path.join(DATA, 'probe_combat_lab.json'), encoding='utf-8'))
    for i, fr in enumerate(frames):
        name = names[i] if names and i < len(names) else '%s_%d' % (record, fr['step'])
        path = os.path.join(out_dir, name + '.png')
        title = 'draft: combat_lab_%s, step %d (%.1f s) - parts are stand-in boxes named by their asset ids; pose %s; culled %d, dropped %d' % (
            record, fr['step'], fr['step'] / 120.0, fr['her']['pose'], fr['view']['culled'], fr['view']['dropped'])
        draw_frame(fr, probe, path, title)
        print('wrote ' + path)
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
