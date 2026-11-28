"""charcompare: many characters -> one comparison sheet.

    cd pipeline
    /opt/sunturn/venv/bin/python -m character.compare <id> <id> ... --out previews/character/<name>.jpg
        [--labels "id=label,..."] [--title "..."] [--sheet costume|faces] [--rows key,turn,...] [--root DIR]

Reads the parts each board wrote (previews/character/<id>/parts/), so nothing is rendered again: every
candidate was rendered by the same command, at the same scale, in the same light. One column per id; a
row is left out when no candidate has it. An id without a board (no parts/parts.json) is skipped, and the
sheet and the console say so.

Rows:
  key       the cover (the whole frame; a round-1 board's key frame is cut to the figure, as it was)
  keyface   the cover's face and hands: the middle of the 2x frame (rendered at twice the focal length)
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
    return Image.open(p) if os.path.isfile(p) else None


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
        'keyface': ('Kapakta yüz ve eller', '2× odakla yeniden çizildi', col_w),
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
        'midwall1': ('Gündüz, orta değerli duvar 1:1', 'öğle ışığı, koyu sıva', 300),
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
        if key == 'keyface' and m.get('key', {}).get('crop2x'):
            pic = _img(root, i, 'parts', m['key']['crop2x'])
            if pic is not None:
                W_, H_ = pic.size
                s = min(W_, H_)
                pic = pic.crop(((W_ - s) // 2, (H_ - s) // 2, (W_ + s) // 2, (H_ + s) // 2))
            return pic, None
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
    H = 200 + sum(heights[r[0]] + 70 + CAP for r in rows) + 40 + note_h
    im = Image.new('RGB', (W, H), BG)
    d = ImageDraw.Draw(im)
    d.text((M, 48), title or 'Karşılaştırma — %d aday' % n, font=_f('serif', 56), fill=INK)
    d.text((M, 118), 'Her aday aynı komutla, aynı ölçekte ve aynı ışıkta çizildi (character.board); hiçbiri rötuşlanmadı.',
           font=_f('serif_italic', 28), fill=INK3)
    x0 = M + 240
    for c, (i, m) in enumerate(zip(ids, metas)):
        cx = x0 + c * (col_w + gap)
        lab = labels.get(i) or m.get('title') or i
        d.text((cx, 168), i, font=_f('serif', 28), fill=INK)
        if lab != i:
            d.text((cx, 168 + 32), lab.replace(i + ' — ', ''), font=_f('serif_italic', 22), fill=INK2)
    y = 240
    for key, t1, t2, _ in rows:
        h = heights[key]
        d.line([(M, y - 16), (W - M, y - 16)], fill=RULE, width=1)
        d.text((M, y), t1, font=_f('serif', 26), fill=INK)
        d.text((M, y + 34), t2, font=_f('serif_italic', 20), fill=INK3)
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


def main(argv=None):
    ap = argparse.ArgumentParser(prog='character.compare', description=__doc__.split('\n')[0])
    ap.add_argument('ids', nargs='+')
    ap.add_argument('--out', required=True)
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
