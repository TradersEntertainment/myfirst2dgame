#!/usr/bin/env python3
"""Drafts of a chapter built by tools/levels (the content brief's item 6): a schematic of the street and of the memory
dungeon (collision, storeys, lamps, foes, plates, doors, the critical path, the niches, the stand-ins), and the frames
the game's camera sees at a few places (draft renders in the game's frame at 19 m: `frames`).

    /opt/sunturn/venv/bin/python tools/levels/draft.py schematic <id> [--reach] [--out previews/levels]
    /opt/sunturn/venv/bin/python tools/levels/draft.py frames <id> --at x,y[,label] ... [--out previews/levels]

Read from the chapter file the builder wrote (Content/Sunturn/Data/<probe>) and the description (for the stand-ins'
table and the notes). A schematic is a diagram, not a picture of the game: solid ground black, one-way ledges blue,
doors orange, hazards red, the water and pits pale blue, stand-ins grey, lamps yellow (lit: filled), foes by letter.
The frames are drawn by draw_frame (the lab's camera pose: st_feel_lab, phase1__final.md section 3): the backdrop cards
as labelled rectangles in their depth (their pictures live on the PC), the stand-ins and the scenery as flat boxes
by their size (the scenery's real meshes live on the PC: their boxes are guesses and say so), her 0.78 figure as a box
1.295 m tall, the HUD's safe area.
"""
import argparse
import json
import math
import os
import sys

import numpy as np
from PIL import Image, ImageDraw, ImageFont

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import build  # noqa: E402

REPO = build.REPO
OUT = os.path.join(REPO, 'previews', 'levels')


def font(size):
    for f in ('/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf', '/usr/share/fonts/dejavu/DejaVuSans.ttf'):
        if os.path.exists(f):
            return ImageFont.truetype(f, size)
    return ImageFont.load_default()


FOE_COL = {'moth': (150, 90, 200), 'beetle': (150, 95, 40), 'crow': (40, 40, 50)}


class Canvas:
    def __init__(self, x0, x1, y0, y1, ppm, title):
        self.x0, self.x1, self.y0, self.y1, self.ppm = x0, x1, y0, y1, ppm
        self.pad_l, self.pad_t, self.pad_b = 60, 46, 30
        self.w = int((x1 - x0) * ppm) + self.pad_l + 20
        self.h = int((y1 - y0) * ppm) + self.pad_t + self.pad_b
        self.im = Image.new('RGB', (self.w, self.h), (248, 246, 240))
        self.d = ImageDraw.Draw(self.im)
        self.f = font(13)
        self.fs = font(11)
        self.d.text((8, 8), title, fill=(20, 20, 20), font=font(17))

    def p(self, x, y):
        return (self.pad_l + (x - self.x0) * self.ppm, self.pad_t + (self.y1 - y) * self.ppm)

    def grid(self):
        for x in range(int(math.ceil(self.x0)), int(self.x1) + 1):
            a = self.p(x, self.y0)
            b = self.p(x, self.y1)
            c = (232, 230, 222) if x % 5 else (214, 210, 200)
            self.d.line([a, b], fill=c, width=1)
            if x % 10 == 0:
                self.d.text((a[0] - 8, a[1] + 4), str(x), fill=(90, 90, 90), font=self.fs)
        for y in range(int(math.ceil(self.y0)), int(self.y1) + 1):
            a = self.p(self.x0, y)
            b = self.p(self.x1, y)
            self.d.line([a, b], fill=(232, 230, 222) if y % 2 else (220, 216, 206), width=1)
            if y % 2 == 0:
                self.d.text((8, a[1] - 7), '%d m' % y, fill=(90, 90, 90), font=self.fs)

    def rect(self, x0, y0, x1, y1, fill=None, outline=None, width=1):
        a = self.p(x0, y1)
        b = self.p(x1, y0)
        self.d.rectangle([a, b], fill=fill, outline=outline, width=width)

    def line(self, a, b, fill, width=2):
        self.d.line([self.p(*a), self.p(*b)], fill=fill, width=width)

    def dashed(self, a, b, fill, width=3, dash=6):
        pa = self.p(*a)
        pb = self.p(*b)
        L = math.hypot(pb[0] - pa[0], pb[1] - pa[1])
        n = max(1, int(L / dash))
        for i in range(0, n, 2):
            t0 = i / n
            t1 = min(1.0, (i + 1) / n)
            self.d.line([(pa[0] + (pb[0] - pa[0]) * t0, pa[1] + (pb[1] - pa[1]) * t0),
                         (pa[0] + (pb[0] - pa[0]) * t1, pa[1] + (pb[1] - pa[1]) * t1)], fill=fill, width=width)

    def circle(self, x, y, r_px, fill=None, outline=None, width=1):
        c = self.p(x, y)
        self.d.ellipse([c[0] - r_px, c[1] - r_px, c[0] + r_px, c[1] + r_px], fill=fill, outline=outline, width=width)

    def text(self, x, y, s, fill=(30, 30, 30), small=False, anchor_mid=True):
        c = self.p(x, y)
        f = self.fs if small else self.f
        w = self.d.textlength(s, font=f)
        self.d.text((c[0] - (w / 2 if anchor_mid else 0), c[1] - 7), s, fill=fill, font=f)


def load_chapter(cid, data=build.DATA, path=None):
    desc = build.load_desc(cid)
    p = path or os.path.join(data, desc['probe'])
    with open(p, encoding='utf-8') as f:
        root = json.load(f)
    street, dungeon, chapter = build.assemble(desc)
    return desc, root, street, dungeon, chapter


def draw_schematic(cv, root, chapter, x0, x1, reach=None, waypoints=None):
    cv.grid()
    col = root['collision']
    cb = root.get('combat', {})
    # stand-ins (grey) and scenery footprints first
    for s in chapter.standins:
        if s['x1'] < x0 - 1 or s['x0'] > x1 + 1:
            continue
        what = s['what']
        if 'back wall' in what or 'wall gear' in what or 'ceiling' in what:
            continue                      # behind the play: drawn in the frames, not in the diagram
        fill = (226, 222, 214) if ('machine block' in what or 'water' in what) else (214, 210, 204)
        cv.rect(s['x0'], s['y0'], s['x1'], s['y1'], fill=fill)
    for v in col.get('voids', []):
        cv.rect(v['min'][0], v['min'][1], v['max'][0], v['max'][1], fill=(196, 222, 240))
    for h in cb.get('hazards', []):
        cv.rect(h['min'][0], h['min'][1], h['max'][0], h['max'][1], fill=(226, 70, 60))
    # collision
    for s in col['segments']:
        a, b = s['a'], s['b']
        if max(a[0], b[0]) < x0 - 1 or min(a[0], b[0]) > x1 + 1:
            continue
        flat = abs(b[0] - a[0]) > 1e-6 and abs((b[1] - a[1]) / (b[0] - a[0])) <= 1.0
        colr = (20, 20, 20) if s.get('safe', False) or not flat else (150, 60, 60)
        if s.get('kind') == 'ceiling':
            colr = (90, 70, 50)
        cv.line(a, b, colr, 3 if flat else 2)
    for s in col.get('one_way', []):
        cv.dashed(s['a'], s['b'], (40, 90, 200), 3)
    for s in col.get('barriers', []):
        cv.line(s['a'], s['b'], (235, 140, 20), 5)
    for g in cb.get('geometry', []):
        if 'a' in g and 'b' in g:
            cv.dashed(g['a'], g['b'], (40, 170, 90) if g['kind'] == 'bridge' else (235, 140, 20), 4)
            cv.text(0.5 * (g['a'][0] + g['b'][0]), g['a'][1] + 0.6, g['id'], fill=(30, 120, 70), small=True)
    for p in cb.get('platforms', []):
        a, b = p['a'], p['b']
        cv.line(a, b, (160, 110, 20), 4)
        if 'travel' in p:
            t = p['travel']
            cv.dashed((a[0] + t[0], a[1] + t[1]), (b[0] + t[0], b[1] + t[1]), (160, 110, 20), 3)
            cv.line((0.5 * (a[0] + b[0]), a[1]), (0.5 * (a[0] + b[0]) + t[0], a[1] + t[1]), (160, 110, 20), 1)
            cv.text(0.5 * (a[0] + b[0]), a[1] - 0.5, 'gear (moves)', fill=(130, 90, 10), small=True)
        else:
            # stage 2a: a turning gear: the path its middle follows (a circle, or an arc there and back)
            for (px, py) in turning_path(p):
                cv.circle(px, py, 2, fill=(160, 110, 20))
            cv.circle(p['centre'][0], p['centre'][1], 3, outline=(160, 110, 20), width=1)
            cv.text(0.5 * (a[0] + b[0]), a[1] - 0.5, 'turning gear (%s)' % p['path'], fill=(130, 90, 10), small=True)
    # stage 2a: the warm columns (the chapter's, and the keeper's arena's while its fight is on) and cracked floors
    for u in root.get('updrafts', []) + (cb.get('arena') or {}).get('updrafts', []):
        cv.rect(u['x0'], -2.0, u['x1'], u['top_y'], outline=(230, 120, 40), width=2)
        cv.text(0.5 * (u['x0'] + u['x1']), u['top_y'] + 0.3, 'warm column %.1f m/s' % u['up_speed'], fill=(190, 90, 20), small=True)
    for bk in cb.get('breakables', []):
        if bk['kind'] == 'cracked_floor':
            w, h = bk.get('size', [2.0, 0.3])
            x, y = bk['at']
            cv.rect(x - 0.5 * w, y, x + 0.5 * w, y + h, fill=(200, 150, 110), outline=(150, 60, 30), width=2)
    for p in cb.get('plates', []):
        cv.rect(p['min'][0], p['min'][1], p['max'][0], p['max'][1] + 0.12, fill=(60, 170, 80))
        cv.text(0.5 * (p['min'][0] + p['max'][0]), p['max'][1] + 0.55, 'plate', fill=(30, 120, 50), small=True)
    # the arena gates
    for key in ('arena', 'guardian'):
        a = cb.get(key)
        if a:
            for gx in (a['x0'], a['x1']):
                cv.line((gx, a['floor_y']), (gx, a['floor_y'] + 4.5), (200, 30, 30), 3)
            cv.text(0.5 * (a['x0'] + a['x1']), a['floor_y'] + 4.9, '%s (%s)' % ('keeper' if key == 'arena' else 'guardian', a['keeper']),
                    fill=(170, 20, 20))
            cv.line((a['enter_x'], a['floor_y']), (a['enter_x'], a['floor_y'] + 0.6), (200, 30, 30), 2)
    # lamps and points
    st = root['strike']
    for p in st['points']:
        cv.circle(p['at'][0], p['at'][1], 2, fill=(120, 120, 120))
    for l in st['lamps']:
        x, y = l['flame']
        cv.circle(x, y, 6, fill=(250, 200, 40) if l['lit'] else None, outline=(200, 150, 0), width=2)
        cv.text(x, y + 0.6, l['id'], fill=(150, 110, 0), small=True)
    for g in cb.get('ground_lamps', []):
        cv.circle(g['x'], g['y'] + 0.45, 5, fill=(250, 200, 40) if g.get('lit') else None, outline=(200, 150, 0), width=2)
        cv.text(g['x'], g['y'] + 1.0, g['id'], fill=(150, 110, 0), small=True)
    for f in cb.get('foes', []):
        x, y = f['at']
        letter = {'moth': 'M', 'beetle': 'B', 'crow': 'C'}[f['kind']]
        c = FOE_COL[f['kind']]
        cv.circle(x, y + (0.35 if f['kind'] == 'beetle' else 0.0), 9, fill=c if not f.get('elder') else (90, 20, 120),
                  outline=(250, 250, 250))
        cv.text(x, y + (0.35 if f['kind'] == 'beetle' else 0.0) + 0.05, letter + ('e' if f.get('elder') else ''), fill=(255, 255, 255))
        if 'patrol' in f:
            cv.line((f['patrol'][0], y + 0.05), (f['patrol'][1], y + 0.05), c, 1)
    labels = []
    for b in cb.get('breakables', []):
        x, y = b['at']
        if b['kind'] == 'crate':
            cv.rect(x - 0.4, y, x + 0.4, y + 0.8, fill=(190, 140, 80), outline=(120, 80, 40))
        elif b['kind'] == 'niche':
            cv.rect(x - 0.5, y, x + 0.5, y + 1.2, fill=(250, 215, 80), outline=(160, 110, 0), width=2)
            labels.append((x, y, 'niche %d%s' % (b.get('loot', 0), (' + ' + b['charm']) if 'charm' in b else '')))
    for x, y, t in labels:                 # beside the niche, over a crate there (above it: a house's title)
        cv.text(x + 1.7, y + 0.6, t, fill=(140, 90, 0), small=True)
    for b in cb.get('bulbs', []):
        cv.circle(b['at'][0], b['at'][1], 6, fill=(120, 210, 230), outline=(40, 120, 150))
    if 'lokum' in cb:
        x, y = cb['lokum']['at']
        cv.rect(x - 0.45, y, x + 0.45, y + 0.5, fill=(110, 140, 90))
        cv.text(x, y + 1.0, 'Lokum', fill=(60, 90, 40), small=True)
    for s in root.get('seams', []):
        x, y = s['at']
        cv.rect(x - 2.6, y, x + 2.6, y + 5.6, outline=(120, 60, 140), width=2)
        cv.text(x, y + 6.0, '%s%s' % (s['title'][0], ' -> dungeon' if s.get('dungeon') else ' (memory room)'), fill=(110, 50, 130))
        if 'bridge' in s:
            b = s['bridge']
            cv.dashed((b[0], b[2] - 0.1), (b[1], b[2] - 0.1), (120, 60, 140), 2)
    t = root.get('townsperson')
    if t:
        cv.rect(t['x'] - 0.3, 0, t['x'] + 0.3, 1.6, fill=(200, 120, 60))
        cv.text(t['x'], 2.0, 'townsperson (forge)', fill=(150, 70, 20), small=True)
    lab = root['lab']['strip']
    if 'gate' in lab:
        gx, gy = lab['gate']
        cv.rect(gx - 0.3, gy, gx + 0.3, gy + 2.2, outline=(20, 120, 20), width=3)
        cv.text(gx, gy - 0.8, 'gate', fill=(20, 120, 20))
    sx, sy = st['start']
    cv.rect(sx - 0.18, sy, sx + 0.18, sy + 1.3, fill=(20, 60, 160))
    cv.text(sx, sy + 1.7, 'start', fill=(20, 60, 160), small=True)
    for r in root.get('regions', []):
        lo, hi = r['camera_x']
        if hi < x0 or lo > x1:
            continue
        yb = cv.y0 + 0.3
        cv.line((max(lo, x0), yb), (min(hi, x1), yb), (60, 60, 180), 2)
        cv.text(max(lo, x0) + 1.0, yb + 0.5, 'camera clamp (%s)' % r['id'], fill=(60, 60, 180), small=True, anchor_mid=False)
    # the critical path (waypoints in order) and the reach results
    if waypoints:
        pts = [(w['x'], w['y'] + 0.7) for w in waypoints if x0 - 2 <= w['x'] <= x1 + 2]
        for a, b in zip(pts, pts[1:]):
            cv.line(a, b, (230, 40, 90), 2)
        for w in waypoints:
            if x0 - 2 <= w['x'] <= x1 + 2:
                cv.circle(w['x'], w['y'] + 0.7, 4, fill=(230, 40, 90))
    if reach:
        for (xa, xb, y, ok) in reach:
            if xb < x0 or xa > x1:
                continue
            cv.line((xa, y + 0.12), (xb, y + 0.12), (40, 180, 60) if ok else (230, 20, 20), 2)
    for n in chapter.notes:
        if x0 <= n['x'] <= x1:
            cv.text(n['x'], n['y'], n['text'], fill=(60, 60, 60), small=True)


def turning_path(p, n=24):
    """The middle of a turning platform along its path (a circle, or an arc), n points."""
    cx, cy = p['centre']
    mx = 0.5 * (p['a'][0] + p['b'][0])
    my = 0.5 * (p['a'][1] + p['b'][1])
    r = math.hypot(mx - cx, my - cy)
    a0 = math.degrees(math.atan2(my - cy, mx - cx))
    sweep = float(p['sweep_deg']) if p.get('path') == 'arc' else (-360.0 if p.get('clockwise') else 360.0)
    return [(cx + r * math.cos(math.radians(a0 + sweep * k / n)), cy + r * math.sin(math.radians(a0 + sweep * k / n)))
            for k in range(n + 1)]


def schematic(cid, out_dir, path=None, reach_rows=None, tag=''):
    desc, root, street, dungeon, chapter = load_chapter(cid, path=path)
    wps = chapter.waypoints
    files = []
    rows = [(street.x0, 0.5 * (street.x0 + street.x1)), (0.5 * (street.x0 + street.x1), street.x1)]
    ims = []
    for i, (a, b) in enumerate(rows):
        cv = Canvas(a - 1.0, b + 1.0, -7.0, 16.5, 22, '%s - street, part %d of 2 (x %.0f - %.0f m)%s' % (desc['title'], i + 1, a, b, tag))
        draw_schematic(cv, root, chapter, a - 1.0, b + 1.0, reach_rows, [w for w in wps if street.x0 - 1 <= w['x'] <= street.x1 + 1])
        ims.append(cv.im)
    W = max(im.width for im in ims)
    H = sum(im.height for im in ims)
    legend_h = 54
    sheet = Image.new('RGB', (W, H + legend_h), (248, 246, 240))
    y = 0
    for im in ims:
        sheet.paste(im, (0, y))
        y += im.height
    legend(sheet, H)
    os.makedirs(out_dir, exist_ok=True)
    p = os.path.join(out_dir, 'ch%s_schematic_street.png' % cid)
    sheet.save(p)
    files.append(p)
    if dungeon.x1 > dungeon.x0:
        cv = Canvas(dungeon.x0 - 1.0, dungeon.x1 + 1.0, -3.0, 16.5, 26, '%s - the memory dungeon (%s), x %.0f - %.0f m%s'
                    % (desc['title'], desc.get('dungeon_name', 'grandfather\'s workshop'), dungeon.x0, dungeon.x1, tag))
        draw_schematic(cv, root, chapter, dungeon.x0 - 1.0, dungeon.x1 + 1.0, reach_rows,
                       [w for w in wps if dungeon.x0 - 1 <= w['x'] <= dungeon.x1 + 1])
        sheet = Image.new('RGB', (cv.im.width, cv.im.height + legend_h), (248, 246, 240))
        sheet.paste(cv.im, (0, 0))
        legend(sheet, cv.im.height)
        p = os.path.join(out_dir, 'ch%s_schematic_dungeon.png' % cid)
        sheet.save(p)
        files.append(p)
    return files


def legend(sheet, y):
    d = ImageDraw.Draw(sheet)
    f = font(12)
    items = [((20, 20, 20), 'solid ground / wall'), ((40, 90, 200), 'one-way ledge'), ((235, 140, 20), 'door (plate)'),
             ((40, 170, 90), 'bridge'), ((226, 70, 60), 'hazard'), ((196, 222, 240), 'void / water'),
             ((214, 210, 204), 'stand-in (no generated piece yet)'), ((250, 200, 40), 'lamp (filled: lit)'),
             ((150, 90, 200), 'M moth'), ((150, 95, 40), 'B beetle'), ((40, 40, 50), 'C crow'), ((90, 20, 120), 'Me elder'),
             ((190, 140, 80), 'crate'), ((250, 215, 80), 'niche'), ((120, 210, 230), 'pogo bulb'), ((60, 170, 80), 'plate'),
             ((230, 40, 90), 'critical path'), ((40, 180, 60), 'reachable (reach.py)'), ((230, 20, 20), 'NOT reachable')]
    x = 10
    yy = y + 8
    for c, t in items:
        d.rectangle([x, yy + 2, x + 14, yy + 14], fill=c)
        d.text((x + 18, yy), t, fill=(30, 30, 30), font=f)
        x += 26 + int(d.textlength(t, font=f))
        if x > sheet.width - 220:
            x = 10
            yy += 22


# =================================================================================================
# Frames: what the game's camera sees (the lab's pose at 19 m), drawn flat
# =================================================================================================

# The chapter's scenery meshes live on the PC: their boxes here are guesses from their names and chapter I's engine
# still (site/assets/ch1_closed.jpg), drawn so that a bare stretch or a missing piece shows; the captions say so.
SCENERY_BOX = {
    'terrace_4m': (4.0, -3.6, 0.0, -0.9, 1.5, '#C9A77C'), 'bridge_arch': (4.4, -3.6, 0.0, -0.9, 1.5, '#C2A074'),
    'cliff_end': (2.2, -5.0, 0.0, -0.9, 1.5, '#B8976C'), 'stairs_low': (2.4, -0.6, 0.6, -0.9, 1.5, '#BFA078'),
    'parapet': (1.6, 0.0, 0.95, -0.1, 0.1, '#7E5F42'), 'planter': (0.7, 0.0, 0.85, -0.3, 0.3, '#B5603A'),
    # stage 2a (guesses from the old files' placements; the meshes live on the PC): Kapadokya and Kyoto
    'arch_bridge': (4.4, -3.6, 0.0, -0.9, 1.5, '#C99A8A'), 'chimney_edge': (2.2, -5.0, 0.0, -0.9, 1.5, '#B88A7C'),
    'ramp_4m': (4.0, -0.6, 0.6, -0.9, 1.5, '#C29C8C'), 'balustrade': (1.8, 0.0, 0.9, -0.1, 0.1, '#A07C6C'),
    'amphora': (0.6, 0.0, 0.9, -0.3, 0.3, '#B06A48'),
    'stone_lantern': (0.7, 0.0, 1.6, -0.3, 0.3, '#9A9488'), 'fern_cluster': (1.2, 0.0, 0.7, -0.5, 0.5, '#5E7A48'),
    'fox_statue': (0.6, 0.0, 1.2, -0.3, 0.3, '#C8C0B0'), 'torii_gate': (3.4, 0.0, 4.2, -0.2, 0.2, '#B8402E'),
    'torii_corridor': (8.0, 0.0, 3.6, -0.6, 0.6, '#B04A36'), 'maple_tree': (4.2, 0.0, 6.5, -1.6, 1.6, '#A8452E'),
    'cedar_tree': (3.4, 0.0, 9.0, -1.4, 1.4, '#3E5A3E'), 'bamboo_grove': (5.0, 0.0, 11.0, -1.5, 1.5, '#6E8A4A'),
    'temple_pavilion': (8.0, 0.0, 7.0, -2.5, 2.5, '#7A4A36'), 'waterfall': (6.0, -2.0, 14.0, -0.5, 0.5, '#9EB8C8'),
    # stage 2b (guesses from the old files' placements; the meshes live on the PC): Prag and Kuzey
    'mooring_posts': (1.4, 0.0, 1.1, -0.2, 0.2, '#5E4A3A'), 'pier_4m': (4.0, -3.6, 0.0, -0.9, 1.5, '#8E8070'),
    'railing': (1.8, 0.0, 1.0, -0.05, 0.05, '#4A4440'), 'pine_tree': (3.0, 0.0, 9.0, -1.2, 1.2, '#2E4438'),
}


class Cam:
    def __init__(self, cx, ground, camp, W, H, distance=None):
        D = distance or camp['distance']
        self.p = np.array([cx, ground + camp['height'], -D])
        t = np.array([cx, ground + camp['target_height'], 0.0])
        f = t - self.p
        self.f = f / np.linalg.norm(f)
        self.r = np.array([1.0, 0.0, 0.0])
        self.u = np.array([0.0, self.f[2], -self.f[1]])
        self.W, self.H = W, H
        self.fpx = (H / 2.0) / math.tan(math.radians(camp['fov_v']) / 2.0)

    def project(self, q):
        d = np.asarray(q, dtype=float) - self.p
        zc = float(d @ self.f)
        if zc < 0.1:
            zc = 0.1
        return (self.W / 2.0 + float(d @ self.r) / zc * self.fpx, self.H / 2.0 - float(d @ self.u) / zc * self.fpx)


def hexrgb(h, k=1.0):
    h = h.lstrip('#')
    return tuple(int(max(0, min(255, int(h[i:i + 2], 16) * k))) for i in (0, 2, 4))


GEN_TINT = {'pk_ege_': '#C8B08A', 'pk_mem_': '#8A6A3A', 'pk_prop_': '#A08050'}
_GEN = {}


def gen_box(st):
    """A generated piece's box as placed (genpieces.py: its sidecar's bounds, the static's scale and pitch), or None
    when no sidecar of it is present: drawn so a draft shows where a round's pieces went."""
    from genpieces import GenPieces, _pitched, _scaled
    meshes = os.environ.get('SUNTURN_LEVELS_MESHES') or None
    if meshes not in _GEN:
        _GEN[meshes] = GenPieces({}, meshes)
    b = _GEN[meshes].bounds(st['asset'])
    if b is None:
        return None
    lo, hi = _pitched(b[0], b[1], int(st.get('pitch', 0)))
    sx, sy, sz = st.get('scale', [1, 1, 1])
    slo, shi = _scaled(lo, hi, sx, sy, sz)
    x, y, z = st['pos']
    return x + slo[0], x + shi[0], y + slo[1], y + shi[1], z + slo[2], z + shi[2]


def frame_items(root, chapter):
    """Boxes (x0, x1, y0, y1, z0, z1, rgb, kind) of everything a frame draws, and the glows. A generated piece placed
    by the builder (its sidecar present: in Sunturn/SourceAssets/meshes or $SUNTURN_LEVELS_MESHES) is its fitted box."""
    items = []
    for c in root.get('backdrop', []):
        s = c.get('scale', [1, 1])
        o = c.get('offset', [0, 0])
        x = c['x'] + o[0]
        y = c['y'] + o[1]
        w = c['width'] * s[0]
        h = c['height'] * s[1]
        col = (196, 182, 170) if 'far' in c['asset'] else (214, 196, 170)
        items.append((x - w / 2, x + w / 2, y, y + h, c['z'], c['z'] + 0.01, col, 'card:' + c['asset']))
    for st in root.get('statics', []):
        a = st['asset']
        x, y, z = st['pos']
        if a.startswith('shape_'):
            sc = st.get('scale', [1, 1, 1])
            kind = 'disc' if a == 'shape_sphere' else 'standin'
            items.append((x - sc[0] / 2, x + sc[0] / 2, y, y + sc[1], z - sc[2] / 2, z + sc[2] / 2, hexrgb(st.get('tint', '#888888')), kind))
            continue
        gb = gen_box(st) if a.startswith('pk_') else None
        if gb is not None:
            tint = next((t for k, t in GEN_TINT.items() if a.startswith(k)), '#B09070')
            items.append(gb + (hexrgb(tint), 'generated'))
            continue
        for key, (w, ylo, yhi, zlo, zhi, tint) in SCENERY_BOX.items():
            if a.endswith(key):
                items.append((x - w / 2, x + w / 2, y + ylo, y + yhi, z + zlo, z + zhi, hexrgb(tint), 'scenery'))
    for pc in root.get('kit', {}).get('pieces', []):
        x, y, z = pc['pos']
        role = pc['role']
        if pc.get('stand_in'):
            for sh in pc['stand_in']:
                sx, sy, sz = sh['pos']
                sc = sh['scale']
                items.append((sx - sc[0] / 2, sx + sc[0] / 2, sy, sy + sc[1], sz - sc[2] / 2, sz + sc[2] / 2, hexrgb(sh.get('tint', '#888888'), 0.75), 'kit'))
        elif role == 'lantern':
            items.append((x - 0.14, x + 0.14, y - 0.45, y, z - 0.1, z + 0.1, (60, 52, 44), 'kit'))
        elif role == 'bell':
            items.append((x - 0.2, x + 0.2, y - 0.5, y, z - 0.15, z + 0.15, (150, 110, 50), 'kit'))
        elif role == 'board':
            items.append((x - 0.32, x + 0.32, y - 0.75, y - 0.3, z - 0.03, z + 0.03, (90, 70, 50), 'kit'))
    cb = root.get('combat', {})
    for b in cb.get('breakables', []):
        x, y = b['at']
        if b['kind'] == 'crate':
            items.append((x - 0.4, x + 0.4, y, y + 0.8, -0.4, 0.4, (150, 105, 60), 'crate'))
        elif b['kind'] == 'niche':
            items.append((x - 0.5, x + 0.5, y, y + 1.2, 0.2, 0.6, (120, 96, 40), 'niche'))
    for s in root['collision'].get('barriers', []):
        items.append((s['a'][0] - 0.15, s['a'][0] + 0.15, min(s['a'][1], s['b'][1]), max(s['a'][1], s['b'][1]), -0.6, 0.6, (120, 90, 60), 'door'))
    for h in cb.get('hazards', []):
        items.append((h['min'][0], h['max'][0], h['min'][1], h['max'][1], -0.4, 0.8, (110, 70, 50), 'hazard'))
    for p in cb.get('plates', []):
        items.append((p['min'][0], p['max'][0], p['min'][1], p['max'][1] + 0.05, -0.4, 0.4, (90, 110, 80), 'plate'))
    for p in cb.get('platforms', []):
        items.append((p['a'][0], p['b'][0], p['a'][1] - 0.3, p['a'][1], -0.6, 0.6, (150, 120, 50), 'gear'))
    for b in cb.get('breakables', []):
        if b['kind'] == 'cracked_floor':
            w, h = b.get('size', [2.0, 0.3])
            x, y = b['at']
            items.append((x - 0.5 * w, x + 0.5 * w, y, y + h, -0.9, 1.5, (176, 140, 112), 'cracked'))
    for g in cb.get('geometry', []):
        if g['kind'] == 'bridge' and 'a' in g:
            # a level bridge as one plank; a gangway (stage 2b, V) as its steps along the slope
            n = 1 if abs(g['b'][1] - g['a'][1]) < 0.05 else 10
            for k in range(n):
                xa = g['a'][0] + (g['b'][0] - g['a'][0]) * k / n
                xb = g['a'][0] + (g['b'][0] - g['a'][0]) * (k + 1) / n
                ya = g['a'][1] + (g['b'][1] - g['a'][1]) * (k + 1) / n
                items.append((xa, xb, ya - 0.25, ya, -0.6, 0.8, (236, 214, 150), 'bridge'))
    for key, h in (('arena', 3.7), ('guardian', 2.6)):
        a = cb.get(key)
        if a:
            hx, hy = a['home']
            items.append((hx - 0.6, hx + 0.6, hy, hy + h, -0.3, 0.3, (52, 44, 60), 'keeper'))
            for gx in (a['x0'], a['x1']):
                items.append((gx - 0.2, gx + 0.2, a['floor_y'], a['floor_y'] + 0.25, -0.6, 0.6, (90, 90, 96), 'gate'))
    for s in root.get('seams', []):
        x, y = s['at']
        items.append((x - 2.8, x + 2.8, y, y + 5.8, s.get('z', 4.6) - 0.5, s.get('z', 4.6) + 0.5, (220, 200, 170), 'house'))
        items.append((x - 3.1, x + 3.1, y + 5.8, y + 6.6, s.get('z', 4.6) - 0.6, s.get('z', 4.6) + 0.6, (180, 90, 60), 'house'))
    t = root.get('townsperson')
    if t:
        items.append((t['x'] - 0.25, t['x'] + 0.25, 0.0, 1.35, t.get('z', 0.85) - 0.1, t.get('z', 0.85) + 0.1, (120, 90, 80), 'person'))
    glows = []
    for l in root['strike']['lamps']:
        glows.append((l['flame'][0], l['flame'][1], 0.35, l['lit']))
    for g in cb.get('ground_lamps', []):
        items.append((g['x'] - 0.12, g['x'] + 0.12, g['y'], g['y'] + 0.45, -0.1, 0.1, (60, 52, 44), 'kit'))
        glows.append((g['x'], g['y'] + 0.45, 0.25, g.get('lit', False)))
    foes = [(f['at'][0], f['at'][1], f['kind'], f.get('elder', False)) for f in cb.get('foes', [])]
    bulbs = [(b['at'][0], b['at'][1]) for b in cb.get('bulbs', [])]
    lokum = cb.get('lokum', {}).get('at')
    return items, glows, foes, bulbs, lokum


def draw_frame(root, chapter, her, ground, region, W=1600, H=900, distance=None, label='', facing=1):
    """One frame: her feet at `her` (x, y), the camera framing `ground` (the last floor she stood on), clamped to
    the region's camera range (look-ahead 1.5 m her way: REWORK 3.3)."""
    camp = root['lab']['camera']
    lo, hi = region['camera_x']
    cx = min(max(her[0] + 1.5 * facing, lo), hi)
    cam = Cam(cx, ground, camp, W, H, distance)
    im = Image.new('RGB', (W, H), (60, 66, 82))
    # the sky behind everything (where no card covers: the engine shows its sky; a card edge in view would show here)
    d = ImageDraw.Draw(im)
    for yy in range(H):
        k = yy / H
        d.line([(0, yy), (W, yy)], fill=(int(70 + 60 * k), int(80 + 50 * k), int(110 + 30 * k)))
    items, glows, foes, bulbs, lokum = frame_items(root, chapter)
    # painter's order: far to near by the box's front depth, then by its height
    vis = []
    for it in items:
        x0, x1, y0, y1, z0, z1, col, kind = it
        if z0 > 300:
            continue
        vis.append(it)
    vis.sort(key=lambda it: (-it[4], it[3]))
    for x0, x1, y0, y1, z0, z1, col, kind in vis:
        quad = [cam.project((x0, y1, z0)), cam.project((x1, y1, z0)), cam.project((x1, y0, z0)), cam.project((x0, y0, z0))]
        xs = [q[0] for q in quad]
        if max(xs) < -50 or min(xs) > W + 50:
            continue
        if kind.startswith('card:'):
            d.polygon(quad, fill=col, outline=(150, 130, 115))
            # the row's outer edges red (an edge in view is the fault the check is for); a seam between two cards of a
            # row is drawn thin (the cards meet there: phase 1 placed them so)
            row = [it for it in vis if it[7].startswith('card:') and abs(it[4] - z0) < 1e-6]
            if x0 <= min(it[0] for it in row) + 1e-6:
                d.line([quad[0], quad[3]], fill=(200, 30, 30), width=4)
            if x1 >= max(it[1] for it in row) - 1e-6:
                d.line([quad[1], quad[2]], fill=(200, 30, 30), width=4)
            d.line([quad[0], quad[1]], fill=(200, 30, 30), width=4)
            d.line([quad[2], quad[3]], fill=(200, 30, 30), width=4)
            c = cam.project((0.5 * (x0 + x1), y0 + 0.75 * (y1 - y0), z0))
            d.text((c[0] - 40, c[1]), kind[5:], fill=(110, 80, 70), font=font(16))
            continue
        if kind == 'disc':
            c = cam.project((0.5 * (x0 + x1), 0.5 * (y0 + y1), z0))
            e = cam.project((x1, 0.5 * (y0 + y1), z0))
            rp = abs(e[0] - c[0])
            d.ellipse([c[0] - rp, c[1] - rp, c[0] + rp, c[1] + rp], fill=col, outline=tuple(int(v * 0.7) for v in col), width=3)
            d.ellipse([c[0] - rp * 0.3, c[1] - rp * 0.3, c[0] + rp * 0.3, c[1] + rp * 0.3], outline=tuple(int(v * 0.6) for v in col), width=2)
            continue
        # top face when the camera is above it
        if cam.p[1] > y1 + 0.01 and z1 > z0 + 0.02:
            top = [cam.project((x0, y1, z1)), cam.project((x1, y1, z1)), cam.project((x1, y1, z0)), cam.project((x0, y1, z0))]
            d.polygon(top, fill=tuple(min(255, int(c * 1.12)) for c in col))
        d.polygon(quad, fill=col, outline=tuple(int(c * 0.7) for c in col))
    # stage 2a: the warm columns (presentation in the game: the shell's shimmer and embers), outlined so a reader sees
    # where the air lifts her; the keeper's only while its fight is on
    for u in root.get('updrafts', []) + (root.get('combat', {}).get('arena') or {}).get('updrafts', []):
        q = [cam.project((u['x0'], u['top_y'], 0.0)), cam.project((u['x1'], u['top_y'], 0.0)),
             cam.project((u['x1'], u['top_y'] - 12.0, 0.0)), cam.project((u['x0'], u['top_y'] - 12.0, 0.0))]
        for a, b in zip(q, q[1:] + q[:1]):
            d.line([a, b], fill=(240, 150, 60), width=3)
        d.text((q[0][0] + 6, q[0][1] + 6), 'warm column', fill=(240, 150, 60), font=font(16))
    # stage 2b: the moving platforms' paths (a line's travel, a circle, an arc and its rod from the pivot), faint, so a
    # reader sees where each one goes (the frame draws the platform where it starts)
    for p in root.get('combat', {}).get('platforms', []):
        if p.get('path', 'line') == 'line':
            t = p['travel']
            m = (0.5 * (p['a'][0] + p['b'][0]), p['a'][1])
            pts = [m, (m[0] + t[0], m[1] + t[1])]
        else:
            pts = turning_path(p, 32)
        q = [cam.project((x, y, 0.0)) for x, y in pts]
        for k in range(len(q) - 1):
            if k % 2 == 0:
                d.line([q[k], q[k + 1]], fill=(200, 160, 60), width=2)
        if p.get('path') == 'arc':
            c = p['centre']
            m = (0.5 * (p['a'][0] + p['b'][0]), p['a'][1])
            d.line([cam.project((c[0], c[1], 0.3)), cam.project((m[0], m[1] + 0.3, 0.3))], fill=(150, 120, 50), width=4)
    # glows, bulbs, foes, Lokum, her
    for x, y, r, lit in glows:
        c = cam.project((x, y, 0.35))
        rp = r * cam.fpx / 19.0 * (1.6 if lit else 0.45)
        d.ellipse([c[0] - rp, c[1] - rp, c[0] + rp, c[1] + rp], fill=(255, 214, 120) if lit else (70, 64, 58))
    for x, y in bulbs:
        c = cam.project((x, y, 0.0))
        rp = 0.3 * cam.fpx / 19.0
        d.line([c, cam.project((x, y + 1.4, 0.0))], fill=(60, 55, 50), width=2)
        d.ellipse([c[0] - rp, c[1] - rp, c[0] + rp, c[1] + rp], fill=(170, 160, 120), outline=(80, 70, 50))
    for x, y, kind, elder in foes:
        c = cam.project((x, y + (0.3 if kind == 'beetle' else 0.0), 0.0))
        w = {'moth': 0.55, 'beetle': 0.8, 'crow': 0.75}[kind] * cam.fpx / 19.0
        h = {'moth': 0.35, 'beetle': 0.5, 'crow': 0.4}[kind] * cam.fpx / 19.0
        col = {'moth': (110, 100, 120), 'beetle': (110, 80, 50), 'crow': (40, 40, 48)}[kind]
        if elder:
            col = (90, 50, 120)
        d.ellipse([c[0] - w, c[1] - h, c[0] + w, c[1] + h], fill=col, outline=(20, 20, 20))
    if lokum:
        q = [cam.project((lokum[0] - 0.36, lokum[1] + 0.44, 0.0)), cam.project((lokum[0] + 0.36, lokum[1], 0.0))]
        d.ellipse([q[0][0], q[0][1], q[1][0], q[1][1]], fill=(120, 140, 90))
    hx, hy = her
    q = [cam.project((hx - 0.18, hy + 1.295, 0.0)), cam.project((hx + 0.18, hy, 0.0))]
    d.rectangle([q[0][0], q[0][1], q[1][0], q[1][1]], fill=(40, 90, 110), outline=(240, 240, 240), width=2)
    d.text((10, 8), label, fill=(255, 255, 255), font=font(20))
    d.text((10, H - 26), 'Draft, not a render: cards as labelled panels (red edges), stand-ins and guessed scenery boxes flat-shaded; '
           'her 0.78 figure as a 1.295 m box. Camera %.0f m.' % (distance or camp['distance']), fill=(230, 230, 230), font=font(14))
    return im


def frames(cid, out_dir, places, path=None, prefix='frame', W=1600, H=900):
    desc, root, street, dungeon, chapter = load_chapter(cid, path=path)
    files = []
    for (x, y, ground, label, dist) in places:
        reg = None
        for r in root['regions']:
            if r['x'][0] <= x <= r['x'][1]:
                reg = r
        im = draw_frame(root, chapter, (x, y), ground, reg, W, H, dist, label)
        os.makedirs(out_dir, exist_ok=True)
        p = os.path.join(out_dir, '%s_%s.jpg' % (prefix, label.split(' ')[0].lower().replace(':', '')))
        im.save(p, quality=88)
        files.append(p)
    return files


def contact_sheet(cid, out_dir, path=None, step=12.0):
    """Frames every `step` m along the street's critical path (her on the path's floor there) and through the dungeon,
    small, in a grid: the density check (REWORK 11: never a camera-wide stretch of bare ground or empty air)."""
    desc, root, street, dungeon, chapter = load_chapter(cid, path=path)
    wps = chapter.waypoints
    tiles = []
    for lo, hi, reg_i in ((street.x0 + 6, street.x1 - 3, 0), (dungeon.x0 + 4, dungeon.x1 - 4, 1)):
        x = lo
        while x <= hi:
            # the path's floor nearest this x (the waypoint at or before it)
            cand = [w for w in wps if root['regions'][reg_i]['x'][0] <= w['x'] <= root['regions'][reg_i]['x'][1]]
            best = min(cand, key=lambda w: abs(w['x'] - x))
            y = best['y']
            im = draw_frame(root, chapter, (x, y), y, root['regions'][reg_i], 640, 360, None, 'x %.0f' % x)
            tiles.append(im)
            x += step
    cols = 4
    rows = (len(tiles) + cols - 1) // cols
    sheet = Image.new('RGB', (cols * 640, rows * 360), (20, 20, 20))
    for i, t in enumerate(tiles):
        sheet.paste(t, ((i % cols) * 640, (i // cols) * 360))
    os.makedirs(out_dir, exist_ok=True)
    p = os.path.join(out_dir, 'ch%s_contact_sheet.jpg' % cid)
    sheet.save(p, quality=85)
    return p


def main(argv=None):
    ap = argparse.ArgumentParser()
    ap.add_argument('what', choices=['schematic', 'frames', 'contact'])
    ap.add_argument('chapter')
    ap.add_argument('--probe', help='read this chapter file instead of the data folder\'s')
    ap.add_argument('--out', default=OUT)
    ap.add_argument('--reach', action='store_true', help='colour the surfaces by reach.py\'s verdict')
    ap.add_argument('--at', action='append', default=[], help='x,y[,ground[,label[,distance]]] (frames)')
    a = ap.parse_args(argv)
    if a.what == 'schematic':
        rows = None
        if a.reach:
            import reach
            res = reach.check(a.chapter, probe_path=a.probe)
            rows = res.surface_rows()
        for p in schematic(a.chapter, a.out, a.probe, rows):
            print('draft.py: wrote %s' % os.path.relpath(p, REPO))
    elif a.what == 'frames':
        places = []
        for s in a.at:
            parts = s.split(',')
            x, y = float(parts[0]), float(parts[1])
            g = float(parts[2]) if len(parts) > 2 and parts[2] else y
            label = parts[3] if len(parts) > 3 else 'x %.0f' % x
            dist = float(parts[4]) if len(parts) > 4 else None
            places.append((x, y, g, label, dist))
        for p in frames(a.chapter, a.out, places, a.probe, prefix='ch%s_frame' % a.chapter):
            print('draft.py: wrote %s' % os.path.relpath(p, REPO))
    else:
        print('draft.py: wrote %s' % os.path.relpath(contact_sheet(a.chapter, a.out, a.probe), REPO))


if __name__ == '__main__':
    sys.exit(main())
