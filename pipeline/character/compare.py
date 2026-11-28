"""charcompare: many characters -> one comparison sheet.

    cd pipeline
    /opt/sunturn/venv/bin/python -m character.compare <id> <id> ... --out previews/character/<name>.jpg
        [--labels "id=label,..."] [--title "..."] [--sheet costume|faces] [--rows key,turn,...] [--root DIR]
    /opt/sunturn/venv/bin/python -m character.compare <id> <id> ... --blind-pack <neutral folder outside the repository>

Reads the parts each board wrote (previews/character/<id>/parts/), so nothing is rendered again: every
candidate was rendered by the same command, at the same scale, in the same light. One column per id; a
row is left out when no candidate has it. An id without a board (no parts/parts.json) is skipped, and the
sheet and the console say so.

Rows:
  key       the cover (the whole frame; a round-1 board's key frame is cut to the figure, as it was)
  keyface   the cover's face and hands: the middle of the close frame (the same camera, a longer lens; rendered)
  portrait  the face in one low warm source          face      the face, three-quarter, atelier light
  turn / front / back   the turnaround's views, one common scale
  hands     both hands, spread and as fists, with the counted gaps and the drag
  nape      hair and collar from behind
  weights   the skirt's leg weights (front, profile, back) and the mid-thigh section
  section   the mid-thigh horizontal section, larger, with its verdict
  night1 / noon1 / midwall1   the game camera's frame at 1:1, cut round the figure, NOT scaled: night1 is
            the frame the "a woman at game size by night" gate uses
  night     the night frame's 3x enlargement (evidence only, never the gate)
  sil       silhouettes at game size, 1:1: standing without and with her two shapes, the run, the 40 px thumb
"""
import argparse
import json
import os
import sys

from PIL import Image, ImageDraw

from . import common
from .compose import BG, INK, INK2, INK3, RULE, SIL_GREY, _f, tr_num

SHEETS = {
    'costume': ['front', 'turn', 'back', 'face', 'hands', 'nape', 'weights', 'section', 'night1', 'midwall1'],
    'faces': ['key', 'keyface', 'portrait', 'face', 'night1', 'night', 'sil', 'turn'],
    None: ['key', 'turn', 'night1', 'night', 'sil'],
}
ONE_TO_ONE = {'night1': 'night', 'noon1': 'noon', 'midwall1': 'midwall'}


def _meta(i, root):
    p = os.path.join(root, i, 'parts', 'parts.json')
    try:
        with open(p, encoding='utf-8') as f:
            return json.load(f)
    except (OSError, ValueError):
        return None


def _img(root, i, *rel):
    if any(r is None for r in rel):
        return None
    p = os.path.join(root, i, *rel)
    if not os.path.isfile(p):
        return None
    with Image.open(p) as im:                    # read it now and let go of the file (Windows keeps open files locked)
        return im.copy()


def split_ids(ids, root):
    """(ids that have a board, their metas, ids that have none)."""
    have, metas, missing = [], [], []
    for i in ids:
        m = _meta(i, root)
        if m is None:
            missing.append(i)
        else:
            have.append(i)
            metas.append(m)
    return have, metas, missing


def one_to_one(root, i, m, hour, col_w, h):
    """The game frame of `hour` cut round the figure at its own pixels (never scaled): the gate's view."""
    w = m.get('world', {}).get(hour)
    im = _img(root, i, 'parts', w.get('full')) if w else None
    if im is None:
        return None
    cx, cy = w.get('crop_centre_px', [im.width / 2, im.height / 2])
    x0 = int(round(cx - col_w / 2 + 20))
    y0 = int(round(cy - h * 0.60))
    x0 = max(0, min(im.width - col_w, x0))
    y0 = max(0, min(im.height - h, y0))
    return im.crop((x0, y0, x0 + col_w, y0 + h))


def build(ids, out, labels=None, title=None, root=None, row_keys=None):
    root = root or common.PREVIEWS
    ids, metas, missing = split_ids(ids, root)
    if not ids:
        raise SystemExit('comparison: none of the ids has a board under %s' % root)
    labels = labels or {}
    n = len(ids)
    M, gap = 64, 24
    col_w = 520 if n <= 6 else max(300, int((3840 - 2 * M - 240 - gap * (n - 1)) / n))
    W = 2 * M + 240 + n * col_w + (n - 1) * gap
    ROWS = {
        'key': ('Kapak', 'gece; diz çökmüş, kibritle', int(col_w * 9 / 16)),
        'keyface': ('Kapakta yüz ve eller', 'uzun odakla yeniden çizildi', col_w),
        'turn': ('Atölye, üç çeyrek', 'aynı ölçek, aynı ışık', None),
        'front': ('Atölye, ön', 'aynı ölçek, aynı ışık', None),
        'back': ('Atölye, arka', 'aynı ölçek, aynı ışık', None),
        'face': ('Yüz, üç çeyrek', 'atölye ışığı', int(col_w * 1.2)),
        'portrait': ('Yüz, mum ışığında', 'tek sıcak ışık, alçaktan', col_w),
        'hands': ('Eller', 'iki el: açık ve yumruk', col_w),
        'nape': ('Ense', 'saç ve yaka arkadan', col_w),
        'weights': ('Eteğin bacak ağırlığı', 'sarı: bacağa bağlı; sağda kesit', int(col_w * 0.5)),
        'section': ('Uyluk ortası kesiti', 'yukarıdan; açık dolgu: katı', 360),
        'night1': ('Gece, oyun boyu 1:1', 'kapının karesi: büyütülmedi', 300),
        'noon1': ('Öğle, oyun boyu 1:1', 'kireç badanalı duvar', 300),
        'midwall1': ('Gündüz, orta değerli duvar, 1:1', 'öğle ışığı, koyu sıva', 300),
        'night': ('Gece ×3', 'yalnızca kanıt, kapı değil', col_w),
        'sil': ('Siluet, 1:1', 'çıplak · iki şekliyle · koşu · 40 px', None),
    }
    wanted = row_keys or SHEETS[None]
    unknown = [r for r in wanted if r not in ROWS]
    if unknown:
        raise SystemExit('comparison: unknown row(s) %s; known: %s' % (', '.join(unknown), ', '.join(ROWS)))
    # the atelier rows: one common scale (the smallest that fits every view in its column)
    def turn_set(yaw):
        out = []
        for i, m in zip(ids, metas):
            t = next((t for t in m.get('turnaround', []) if t['yaw'] == yaw), None)
            out.append(_img(root, i, 'parts', t['file']) if t else None)
        return out
    turn_imgs = {'turn': turn_set(45), 'front': turn_set(0), 'back': turn_set(180)}
    allt = [im for v in turn_imgs.values() for im in v if im is not None]
    ts = min([1.0] + [min(col_w / im.width, 700 / im.height) for im in allt])
    th = int(max(im.height for im in allt) * ts) if allt else 0
    sils = []
    for i, m in zip(ids, metas):
        ss = m.get('sil_standing') or {}
        st = _img(root, i, 'parts', ss.get('file')) if ss else None
        bare = _img(root, i, 'parts', ss.get('bare')) if ss.get('bare') else None
        run = next((p for p in m.get('poses', []) if p['id'].startswith('p3')), None)
        rn = _img(root, i, 'parts', run['sil']) if run else None
        sils.append((bare, st, rn))
    sh = max([s.height for trio in sils for s in trio if s is not None] + [100]) + 50

    def cell(key, c, i, m):
        """(picture or None, caption or None) of one cell."""
        if key == 'key' and m.get('key'):
            pic = _img(root, i, m['key'].get('file', 'key.jpg'))
            if pic is not None and 'frame' not in m['key']:      # a round-1 key frame: the figure's part, as before
                W_, H_ = pic.size
                pic = pic.crop((int(0.47 * W_), int(0.15 * H_), int(0.79 * W_), int(0.90 * H_)))
            cap = None
            if m['key'].get('face_px_tall'):
                cap = 'yüz ≈ %s px (1080p)' % tr_num(m['key']['face_px_tall'] * 1080.0 / m['key'].get('size', [1920, 1080])[1], 0)
            return pic, cap
        if key == 'keyface' and m.get('key', {}).get('close'):
            pic = _img(root, i, 'parts', m['key']['close'])
            if pic is not None:
                W_, H_ = pic.size
                s = min(W_, H_)
                pic = pic.crop(((W_ - s) // 2, (H_ - s) // 2, (W_ + s) // 2, (H_ + s) // 2))
            f_ = m['key'].get('close_factor')
            return pic, ('aynı kamera, %s× odak' % tr_num(f_, 2)) if f_ else None
        if key in ('turn', 'front', 'back'):
            pic = turn_imgs[key][c]
            if pic is not None and ts < 1:
                pic = pic.resize((int(pic.width * ts), int(pic.height * ts)), Image.LANCZOS)
            return pic, None
        if key == 'night' and m.get('world', {}).get('night', {}).get('crop'):
            return _img(root, i, 'parts', m['world']['night']['crop']), None
        if key in ONE_TO_ONE:
            w = m.get('world', {}).get(ONE_TO_ONE[key])
            pic = one_to_one(root, i, m, ONE_TO_ONE[key], col_w, ROWS[key][2])
            cap = None
            if pic is not None:
                bits = ['figür %s px' % tr_num(w.get('figure_px_tall', 0), 0)]
                if w.get('standins'):
                    bits.append('atkı bandı ve örgü halkası var' if len(w['standins']) > 1 else 'yer tutucu: ' + w['standins'][0])
                else:
                    bits.append('yer tutucu YOK')
                if w.get('wall_L') is not None:
                    bits.append('duvar L %s' % tr_num(w['wall_L'], 2))
                cap = ' · '.join(bits)
            return pic, cap
        if key == 'face':
            f = next((f for f in m.get('faces', []) if f['yaw'] == 40), None)
            return (_img(root, i, 'parts', f['file']) if f else None), None
        if key == 'portrait' and m.get('portrait'):
            return _img(root, i, 'parts', m['portrait']['file']), None
        if key == 'hands':
            hs = m.get('hands')
            if hs and hs.get('tiles'):
                ims = [_img(root, i, 'parts', t['file']) for t in hs['tiles']]
                ims = [x for x in ims if x is not None]
                if ims:
                    w0, h0 = ims[0].size
                    cols = 2
                    rows_ = (len(ims) + 1) // 2
                    pic = Image.new('RGB', (w0 * cols + 6, h0 * rows_ + 6 * (rows_ - 1)), BG)
                    for k, x_ in enumerate(ims):
                        pic.paste(x_, ((k % 2) * (w0 + 6), (k // 2) * (h0 + 6)))
                    cap = None
                    nums = hs.get('numbers') or {}
                    if nums:
                        cap = ' · '.join('%s: boşluk %s/4, sürüklenme %s mm' % (
                            'sağ' if s == 'r' else 'sol', nums[s].get('gaps_open', '?'), tr_num(nums[s].get('drag_mm', 0), 1))
                            for s in ('r', 'l') if s in nums)
                    elif hs.get('note'):
                        cap = 'iskelet yok: geldiği gibi'
                    return pic, cap
            dt = next((d for d in m.get('details', []) if d['key'] == 'eller'), None)       # a round-1 board: the right hand only
            return (_img(root, i, 'parts', dt['file']) if dt else None), ('yalnızca sağ el (1. tur)' if dt else None)
        if key == 'nape':
            dt = next((d for d in m.get('details', []) if d['key'] == 'ense'), None)
            return (_img(root, i, 'parts', dt['file']) if dt else None), None
        if key == 'weights' and m.get('leg_weights'):
            ims = [_img(root, i, 'parts', v['file']) for v in m['leg_weights']['views']]
            ims = [x for x in ims if x is not None]
            if not ims:
                return None, None
            hh = max(x.height for x in ims)
            pic = Image.new('RGB', (sum(x.width for x in ims) + 6 * (len(ims) - 1), hh), BG)
            sx = 0
            for x_ in ims:
                pic.paste(x_, (sx, 0))
                sx += x_.width + 6
            st = m['leg_weights'].get('stats', {})
            cap = 'kalça altının %%%s’i bacağa ≥ 0,9 bağlı' % tr_num((st.get('share_over_0.9') or 0) * 100, 0)
            return pic, cap
        if key == 'section' and m.get('section'):
            sec = m['section']
            bits = []
            if sec.get('legs') is not None:
                bits.append('bacak çekirdeği %d' % sec['legs'])
            if sec.get('air_share_in_outline') is not None:
                bits.append('çevrenin %%%s’i hava' % tr_num(sec['air_share_in_outline'] * 100, 0))
            bits.append('kapı: %s' % ('geçti' if sec.get('gate_two_legs_and_gap') else 'geçmedi'))
            return _img(root, i, 'parts', sec.get('file')), ' · '.join(bits)
        return None, None

    rows = []
    for r in wanted:
        if not any(cell(r, c, i, m)[0] is not None for c, (i, m) in enumerate(zip(ids, metas))) and r != 'sil':
            continue
        rows.append((r,) + ROWS[r])
    heights = {r[0]: (r[3] if r[3] else 0) for r in rows}
    heights.update({k: th for k in ('turn', 'front', 'back')})
    heights['sil'] = sh
    CAP = 30
    note_h = 40 if missing else 0
    H = 214 + sum(heights[r[0]] + 70 + CAP for r in rows) + 40 + note_h
    im = Image.new('RGB', (W, H), BG)
    d = ImageDraw.Draw(im)

    def fit(text, kind, size, width, smallest=18):
        while size > smallest and d.textlength(text, font=_f(kind, size)) > width:
            size -= 2
        return _f(kind, size)

    def wrap(text, font, width):
        lines, cur = [], ''
        for w_ in text.split():
            t = (cur + ' ' + w_).strip()
            if cur and d.textlength(t, font=font) > width:
                lines.append(cur)
                cur = w_
            else:
                cur = t
        return lines + [cur]
    head = title or 'Karşılaştırma — %d aday' % n
    d.text((M, 48), head, font=fit(head, 'serif', 56, W - 2 * M, 26), fill=INK)
    sub = 'Her aday aynı komutla, aynı ölçekte ve aynı ışıkta çizildi (character.board); hiçbiri rötuşlanmadı.'
    d.text((M, 118), sub, font=fit(sub, 'serif_italic', 28, W - 2 * M, 14), fill=INK3)
    x0 = M + 240
    for c, (i, m) in enumerate(zip(ids, metas)):
        cx = x0 + c * (col_w + gap)
        lab = labels.get(i) or m.get('title') or i
        d.text((cx, 168), i, font=_f('serif', 28), fill=INK)
        if lab != i:
            d.text((cx, 168 + 32), lab.replace(i + ' — ', ''), font=_f('serif_italic', 22), fill=INK2)
    y = 254                                      # clear of the second line under each model's id
    for key, t1, t2, _ in rows:
        h = heights[key]
        d.line([(M, y - 16), (W - M, y - 16)], fill=RULE, width=1)
        ly = y
        for ln in wrap(t1, _f('serif', 26), 224):
            d.text((M, ly), ln, font=_f('serif', 26), fill=INK)
            ly += 31
        for ln in wrap(t2, _f('serif_italic', 20), 224):
            d.text((M, ly + 3), ln, font=_f('serif_italic', 20), fill=INK3)
            ly += 24
        for c, (i, m) in enumerate(zip(ids, metas)):
            cx = x0 + c * (col_w + gap)
            if key == 'sil':
                bare, st, rn = sils[c]
                g = Image.new('RGB', (col_w, h - 10), SIL_GREY)
                gx = 16
                base = g.height - 12
                for s in (bare, st, rn):
                    if s is not None and gx + s.width < col_w:
                        g.paste((0, 0, 0), (gx, base - s.height), s.split()[-1])
                        gx += s.width + 20
                if st is not None:
                    tn = st.resize((max(1, round(st.width * 40 / st.height)), 40), Image.LANCZOS)
                    if gx + tn.width < col_w:
                        g.paste((0, 0, 0), (gx, base - 40), tn.split()[-1])
                im.paste(g, (cx, y))
                ss = m.get('sil_standing') or {}
                if ss.get('added_px') is not None:
                    d.text((cx, y + h - 6), 'iki şekil +%d px; halka konturun %d px gerisinde' % (ss['added_px'], ss.get('behind_px', 0)),
                           font=_f('serif', 18), fill=INK2)
                continue
            pic, cap = cell(key, c, i, m)
            if pic is None:
                d.text((cx + col_w / 2, y + h / 2), '—', font=_f('serif', 40), fill=INK3, anchor='mm')
                continue
            pic = pic.convert('RGB')
            s = min(col_w / pic.width, h / pic.height, 1.0)
            if s < 1:
                pic = pic.resize((max(1, int(pic.width * s)), max(1, int(pic.height * s))), Image.LANCZOS)
            im.paste(pic, (cx + (col_w - pic.width) // 2, y + h - pic.height))
            if cap:
                d.text((cx, y + h + 4), cap, font=_f('serif', 18), fill=INK2)
        y += h + 70 + CAP
    if missing:
        d.text((M, H - 40 - note_h + 8), 'Bu sayfada yok (panosu bulunamadı): ' + ', '.join(missing), font=_f('serif_italic', 24), fill=INK2)
    os.makedirs(os.path.dirname(os.path.abspath(out)), exist_ok=True)
    im.save(out, quality=92, subsampling=0)
    return out, (W, H)


# ---------------------------------------------------------------------------------------------
# the blind round's neutral folders (docs/design/character/BLIND_ROUND2.md)
# ---------------------------------------------------------------------------------------------

# no path a stranger is shown may carry the game's, the town's or the character's name
TELLING = ('sunturn', 'gundondu', 'gündöndü', 'lale', 'saatli', 'lokum', 'tortoise', 'nurse', 'myfirst2dgame')
BLIND_FILES = [                                  # the viewer's picture <- the board's file (in this order)
    ('P1', ('parts', 'world_night_full.jpg'), 'the game camera by night, 1:1 (the gate frame)'),
    ('P2', ('parts', 'world_noon_full.jpg'), 'the game camera at noon, 1:1'),
    ('P3', ('parts', 'world_midwall_full.jpg'), 'the game camera by day against a mid-value wall, 1:1'),
    ('P4', ('key.jpg',), 'the cover'),
    ('P5', None, 'the turnaround: five views side by side'),
    ('P6', ('parts', 'face_040.jpg'), 'the face, three-quarter, plain light'),
    ('P7', ('parts', 'portrait.jpg'), 'the face by one low warm light'),
]


def filler_cards(seed=20041031):
    """The two filler pictures of the delayed recall: F1, a counting card (grey shapes on a plain
    ground: how many triangles?), and F2, a grid of coloured tiles (which colour is most frequent, and
    what colour is the top right tile?). Nothing in them has to do with her, the town or the game.
    Returns (F1 image, F2 image, {'F1': answers, 'F2': answers})."""
    import random
    rnd = random.Random(seed)
    W, H = 1280, 720
    f1 = Image.new('RGB', (W, H), (214, 210, 202))
    d = ImageDraw.Draw(f1)
    counts = {'circle': 0, 'square': 0, 'triangle': 0}
    placed = []
    while sum(counts.values()) < 23:
        x, y, r = rnd.randint(70, W - 70), rnd.randint(70, H - 70), rnd.randint(22, 44)
        if any((x - a) ** 2 + (y - b) ** 2 < (r + c + 14) ** 2 for a, b, c in placed):
            continue
        placed.append((x, y, r))
        kind = rnd.choice(['circle', 'square', 'triangle'])
        counts[kind] += 1
        g = rnd.randint(60, 150)
        col = (g, g, g)
        if kind == 'circle':
            d.ellipse([x - r, y - r, x + r, y + r], fill=col)
        elif kind == 'square':
            d.rectangle([x - r, y - r, x + r, y + r], fill=col)
        else:
            d.polygon([(x, y - r), (x - r, y + r), (x + r, y + r)], fill=col)
    names = {'ochre': (196, 150, 70), 'blue': (72, 110, 160), 'green': (96, 140, 96), 'plum': (130, 84, 120), 'grey': (140, 140, 140)}
    f2 = Image.new('RGB', (W, H), (40, 40, 42))
    d = ImageDraw.Draw(f2)
    cols, rows = 6, 4
    cw, ch = (W - 140) // cols, (H - 120) // rows
    pick = ['ochre'] * 8 + ['blue'] * 5 + ['green'] * 5 + ['plum'] * 3 + ['grey'] * 3
    rnd.shuffle(pick)
    for i, nm in enumerate(pick):
        cx, cy = 70 + (i % cols) * cw, 60 + (i // cols) * ch
        d.rectangle([cx + 8, cy + 8, cx + cw - 8, cy + ch - 8], fill=names[nm])
    return f1, f2, {'F1': dict(counts), 'F2': {'most_frequent': 'ochre', 'top_right': pick[cols - 1]}}


def blind_pack(ids, dest, root=None, seed=2, key_path=None, window=(1280, 720), max_side=1536):
    """Lay out one neutral folder per model for the blind round: <dest>/<code>/P1.jpg ... P7.jpg, F1.jpg,
    F2.jpg, with nothing in a file name, a folder name or a picture that says which model it is. The
    key (code -> id, and what is missing) is written BESIDE the folder, never inside it (default
    <dest>_KEY.json): it stays with the scorer and is never shown to a viewer. Returns the key.

    The three game-camera frames (P1-P3) are CUT, never scaled: a `window` of the 1920x1080 frame round
    the figure, at the frame's own pixels, small enough that no viewer's software resamples it (an
    agent's image reader shrinks pictures wider than about 1500 px, which would make the 194 px figure
    smaller than the game shows her). window=None keeps the whole frame, for a person at a 1080p screen
    at 100 %. The other pictures are only made smaller when a side is longer than `max_side`."""
    import random
    root = root or common.PREVIEWS
    dest = os.path.abspath(dest)
    key_path = os.path.abspath(key_path or (dest.rstrip('/\\') + '_KEY.json'))
    try:
        inside = os.path.commonpath([dest, key_path]) == dest
    except ValueError:                           # two drives (Windows): certainly not inside
        inside = False
    if inside:
        raise SystemExit('blind pack: the key %s would lie inside the folder the viewers are shown' % key_path)
    low = dest.replace(os.sep, '/').lower()
    if any(w in low for w in TELLING) or low.startswith(os.path.abspath(common.REPO).replace(os.sep, '/').lower() + '/'):
        raise SystemExit('blind pack: the folder %s would show a stranger the name of the game, the town or the character, or lies '
                         'inside the repository; choose a neutral folder outside it (for example <temp>/blind_r2)' % dest)
    have, metas, missing = split_ids(ids, root)
    rnd = random.Random(seed)
    codes = []
    while len(codes) < len(have):
        c = ''.join(rnd.choice('bcdfghjkmnpqrstvwxz') + rnd.choice('aeiou') for _ in range(2)) + str(rnd.randint(2, 9))
        if c not in codes and not any(w in c for w in TELLING):
            codes.append(c)
    order = list(range(len(have)))
    rnd.shuffle(order)
    f1, f2, answers = filler_cards()
    key = {'about': 'Blind round 2: which folder is which model. Keep this file from the viewers.', 'fillers': answers,
           'models': {}, 'without_a_board': missing}
    for code, k in zip(codes, order):
        i, m = have[k], metas[k]
        d = os.path.join(dest, code)
        os.makedirs(d, exist_ok=True)
        got, lack = {}, []
        for name, rel, what in BLIND_FILES:
            if name == 'P5':
                ims = [_img(root, i, 'parts', t['file']) for t in m.get('turnaround', [])]
                ims = [x.convert('RGB') for x in ims if x is not None]
                if len(ims) < 3:
                    lack.append(name)
                    continue
                hh = min(x.height for x in ims)
                ims = [x if x.height == hh else x.resize((int(x.width * hh / x.height), hh), Image.LANCZOS) for x in ims]
                strip = Image.new('RGB', (sum(x.width for x in ims) + 8 * (len(ims) - 1), hh), (19, 18, 17))
                sx = 0
                for x_ in ims:
                    strip.paste(x_, (sx, 0))
                    sx += x_.width + 8
                if max(strip.size) > max_side:
                    k_ = max_side / float(max(strip.size))
                    strip = strip.resize((int(round(strip.width * k_)), int(round(strip.height * k_))), Image.LANCZOS)
                strip.save(os.path.join(d, 'P5.jpg'), quality=93, subsampling=0)
                got[name] = 'turn_*.jpg joined (%dx%d)' % strip.size
                continue
            src = os.path.join(root, i, *rel)
            if not os.path.isfile(src):
                lack.append(name)
                continue
            with Image.open(src) as im:                                    # re-saved: no metadata travels
                pic = im.convert('RGB')
            how = 'as it is, %dx%d' % pic.size
            if name in ('P1', 'P2', 'P3'):
                hour = {'P1': 'night', 'P2': 'noon', 'P3': 'midwall'}[name]
                if window and (pic.width > window[0] or pic.height > window[1]):
                    cx, cy = m.get('world', {}).get(hour, {}).get('crop_centre_px', [pic.width * 0.41, pic.height * 0.62])
                    x0 = int(max(0, min(pic.width - window[0], round(cx - 0.41 * window[0]))))
                    y0 = int(max(0, min(pic.height - window[1], round(cy - 0.62 * window[1]))))
                    pic = pic.crop((x0, y0, x0 + window[0], y0 + window[1]))
                    how = 'cut at 1:1, %dx%d from (%d, %d); not scaled' % (window[0], window[1], x0, y0)
            elif max(pic.size) > max_side:
                k_ = max_side / float(max(pic.size))
                pic = pic.resize((int(round(pic.width * k_)), int(round(pic.height * k_))), Image.LANCZOS)
                how = 'made smaller to %dx%d' % pic.size
            pic.save(os.path.join(d, name + '.jpg'), quality=95, subsampling=0)
            got[name] = '%s (%s)' % ('/'.join(rel), how)
        f1.save(os.path.join(d, 'F1.jpg'), quality=92)
        f2.save(os.path.join(d, 'F2.jpg'), quality=92)
        w = m.get('world', {}).get('night', {})
        key['models'][code] = {'id': i, 'pictures': got, 'missing': lack,
                               'night_frame': {'figure_px_tall': w.get('figure_px_tall'), 'standins': w.get('standins')},
                               'gate_frame_ok': bool('P1' in got and w.get('standins') and len(w['standins']) >= 2)}
    os.makedirs(dest, exist_ok=True)
    key['key_file'] = key_path
    with open(key_path, 'w', encoding='utf-8') as f:
        json.dump(key, f, indent=1, ensure_ascii=False)
        f.write('\n')
    return key


def main(argv=None):
    ap = argparse.ArgumentParser(prog='character.compare', description=__doc__.split('\n')[0])
    ap.add_argument('ids', nargs='+')
    ap.add_argument('--out', help='the sheet to write (needed unless --blind-pack is given)')
    ap.add_argument('--blind-pack', metavar='DIR', help="instead of a sheet: lay out the blind round's neutral folders under DIR "
                                                        '(docs/design/character/BLIND_ROUND2.md); DIR must be outside the repository')
    ap.add_argument('--blind-key', metavar='FILE', help='where --blind-pack writes its key (default: DIR_KEY.json beside DIR, never inside it)')
    ap.add_argument('--blind-window', default='1280x720', metavar='WxH|full',
                    help='the 1:1 window of the game frames in the blind folders (cut, never scaled); "full" keeps 1920x1080 for a person '
                         'at a 1080p screen at 100 %%')
    ap.add_argument('--labels', default='')
    ap.add_argument('--title')
    ap.add_argument('--root', default=None, help='where the boards are (default previews/character)')
    ap.add_argument('--rows', default=None, help='comma list of rows: key,keyface,turn,front,back,face,portrait,hands,nape,weights,'
                                                 'section,night1,noon1,midwall1,night,sil')
    ap.add_argument('--sheet', choices=['costume', 'faces'], default=None,
                    help='costume = front, three-quarter, back, face, both hands, nape, skirt weights, the mid-thigh section, the 1:1 night '
                         'and mid-wall frames; faces = the cover, its face and hands, the candle face, the face, the 1:1 night frame, '
                         'night 3x, silhouettes, three-quarter')
    a = ap.parse_args(argv)
    if a.blind_pack:
        win = None if a.blind_window == 'full' else tuple(int(v) for v in a.blind_window.lower().split('x'))
        key = blind_pack(a.ids, a.blind_pack, a.root, key_path=a.blind_key, window=win)
        for code, r in sorted(key['models'].items()):
            print('blind pack: %s%s%s' % (code, ' (missing: %s)' % ', '.join(r['missing']) if r['missing'] else '',
                                          '' if r['gate_frame_ok'] else ' -- NO GATE FRAME: its night frame lacks the two stand-ins'))
        for i in key['without_a_board']:
            print('blind pack: %s has no board (no parts/parts.json); skipped' % i)
        print('blind pack: %d folders under %s; the key is %s (never shown to a viewer)' % (
            len(key['models']), os.path.abspath(a.blind_pack), key['key_file']))
        return 0
    if not a.out:
        ap.error('--out is required (or give --blind-pack DIR)')
    labels = dict(kv.split('=', 1) for kv in a.labels.split(',') if '=' in kv)
    rows = a.rows.split(',') if a.rows else SHEETS[a.sheet]
    missing = split_ids(a.ids, a.root or common.PREVIEWS)[2]
    out, size = build(a.ids, a.out, labels, a.title, a.root, rows)
    for i in missing:
        print('comparison: %s has no board (no parts/parts.json); skipped' % i)
    print('comparison: %s (%dx%d)' % (out, size[0], size[1]))
    return 0


if __name__ == '__main__':
    sys.exit(main())
