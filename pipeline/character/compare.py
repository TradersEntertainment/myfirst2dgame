"""charcompare: many characters -> one comparison sheet.

    cd pipeline
    /opt/sunturn/venv/bin/python -m character.compare <id> <id> ... --out previews/character/<name>.jpg
        [--labels "id=label,..."] [--title "..."]

Reads the parts each board wrote (previews/character/<id>/parts/), so nothing is rendered again: every
candidate was rendered by the same command, at the same scale, in the same light. One column per id;
rows (a row is left out when no candidate has it):
  1. the key image (kneeling to light the lantern; rigged candidates only)
  2. atelier three-quarter front (the turnaround's 45 deg view, same px per metre for all)
  3. in the world by night, the 3x enlargement (same camera, same light)
  4. silhouettes at game size, 1:1 (117 px/m): standing, the run's middle, and the 40 px thumbnail
"""
import argparse
import json
import os
import sys

from PIL import Image, ImageDraw

from . import common
from .compose import BG, INK, INK2, INK3, RULE, SIL_GREY, _f, tr_num


def _meta(i, root):
    p = os.path.join(root, i, 'parts', 'parts.json')
    with open(p, encoding='utf-8') as f:
        return json.load(f)


def _img(root, i, *rel):
    p = os.path.join(root, i, *rel)
    return Image.open(p) if os.path.exists(p) else None


def build(ids, out, labels=None, title=None, root=None, row_keys=None):
    root = root or common.PREVIEWS
    metas = [_meta(i, root) for i in ids]
    labels = labels or {}
    n = len(ids)
    M, gap = 64, 24
    col_w = 520 if n <= 6 else max(300, int((3840 - 2 * M - 240 - gap * (n - 1)) / n))
    W = 2 * M + 240 + n * col_w + (n - 1) * gap
    ROWS = {
        'key': ('Kapak', 'gece, diz çökmüş', int(col_w * 1.32)),
        'turn': ('Atölye, üç çeyrek', 'aynı ölçek, aynı ışık', None),
        'front': ('Atölye, ön', 'aynı ölçek, aynı ışık', None),
        'back': ('Atölye, arka', 'aynı ölçek, aynı ışık', None),
        'face': ('Yüz, üç çeyrek', 'atölye ışığı', int(col_w * 1.2)),
        'portrait': ('Yüz, mum ışığında', 'tek sıcak ışık, alçaktan', col_w),
        'hands': ('Eller', 'sağ el', col_w),
        'nape': ('Ense', 'saç ve yaka arkadan', col_w),
        'weights': ('Eteğin bacak ağırlığı', 'sarı: bacağa bağlı', int(col_w * 0.6)),
        'night': ('Gece, oyun boyu ×3', 'aynı kamera, aynı ışık', col_w),
        'sil': ('Siluet, 1:1', 'ayakta · koşu · 40 px', None),
    }
    rows = []
    for r in (row_keys or ['key', 'turn', 'night', 'sil']):
        if r == 'key' and not any(m.get('key') for m in metas):
            continue
        if r == 'night' and not any(m.get('world', {}).get('night') for m in metas):
            continue
        rows.append((r,) + ROWS[r])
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
        st = _img(root, i, 'parts', m.get('sil_standing', {}).get('file', '')) if m.get('sil_standing') else None
        run = next((p for p in m.get('poses', []) if p['id'].startswith('p3')), None)
        rn = _img(root, i, 'parts', run['sil']) if run else None
        sils.append((st, rn))
    sh = max([s.height for pair in sils for s in pair if s is not None] + [100]) + 50
    heights = {r[0]: (r[3] if r[3] else 0) for r in rows}
    heights.update({k: th for k in ('turn', 'front', 'back')})
    heights['sil'] = sh
    H = 200 + sum(heights[r[0]] + 70 for r in rows) + 40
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
            pic = None
            if key == 'key' and m.get('key'):
                pic = _img(root, i, 'key.jpg')
                if pic is not None:      # the figure's part of the frame (her place is fixed by the camera solve)
                    W_, H_ = pic.size
                    pic = pic.crop((int(0.47 * W_), int(0.15 * H_), int(0.79 * W_), int(0.90 * H_)))
            elif key in ('turn', 'front', 'back'):
                pic = turn_imgs[key][c]
                if pic is not None:
                    pic = pic.resize((int(pic.width * ts), int(pic.height * ts)), Image.LANCZOS) if ts < 1 else pic
            elif key == 'night' and m.get('world', {}).get('night'):
                pic = _img(root, i, 'parts', m['world']['night']['crop'])
            elif key == 'face':
                f = next((f for f in m.get('faces', []) if f['yaw'] == 40), None)
                pic = _img(root, i, 'parts', f['file']) if f else None
            elif key == 'portrait' and m.get('portrait'):
                pic = _img(root, i, 'parts', m['portrait']['file'])
            elif key in ('hands', 'nape'):
                k2 = {'hands': 'eller', 'nape': 'ense'}[key]
                dt = next((d for d in m.get('details', []) if d['key'] == k2), None)
                pic = _img(root, i, 'parts', dt['file']) if dt else None
            elif key == 'weights' and m.get('leg_weights'):
                ims = [_img(root, i, 'parts', v['file']) for v in m['leg_weights']['views']]
                ims = [x for x in ims if x is not None]
                if ims:
                    pic = Image.new('RGB', (sum(x.width for x in ims) + 6 * (len(ims) - 1), max(x.height for x in ims)), BG)
                    sx = 0
                    for x_ in ims:
                        pic.paste(x_, (sx, 0))
                        sx += x_.width + 6
            if key == 'sil':
                st, rn = sils[c]
                g = Image.new('RGB', (col_w, h - 10), SIL_GREY)
                gx = 16
                base = g.height - 12
                for s in (st, rn):
                    if s is not None:
                        g.paste((0, 0, 0), (gx, base - s.height), s.split()[-1])
                        gx += s.width + 24
                if st is not None:
                    tn = st.resize((max(1, round(st.width * 40 / st.height)), 40), Image.LANCZOS)
                    g.paste((0, 0, 0), (gx, base - 40), tn.split()[-1])
                im.paste(g, (cx, y))
                continue
            if pic is None:
                d.text((cx + col_w / 2, y + h / 2), '—', font=_f('serif', 40), fill=INK3, anchor='mm')
                continue
            pic = pic.convert('RGB')
            s = min(col_w / pic.width, h / pic.height, 1.0)
            if s < 1:
                pic = pic.resize((int(pic.width * s), int(pic.height * s)), Image.LANCZOS)
            im.paste(pic, (cx + (col_w - pic.width) // 2, y + h - pic.height))
        y += h + 70
    os.makedirs(os.path.dirname(os.path.abspath(out)), exist_ok=True)
    im.save(out, quality=92, subsampling=0)
    return out, (W, H)


def main(argv=None):
    ap = argparse.ArgumentParser(prog='character.compare')
    ap.add_argument('ids', nargs='+')
    ap.add_argument('--out', required=True)
    ap.add_argument('--labels', default='')
    ap.add_argument('--title')
    ap.add_argument('--root', default=None, help='where the boards are (default previews/character)')
    ap.add_argument('--rows', default=None, help='comma list of rows: key,turn,front,back,face,portrait,hands,nape,weights,night,sil')
    ap.add_argument('--sheet', choices=['costume', 'faces'], default=None,
                    help='ROUND1_PROTOCOL 2: costume = a-d (turnaround, face, hands, nape); faces = a, e-h (cover, candle face, night 3x, silhouettes, turnaround)')
    a = ap.parse_args(argv)
    labels = dict(kv.split('=', 1) for kv in a.labels.split(',') if '=' in kv)
    rows = a.rows.split(',') if a.rows else {
        'costume': ['front', 'turn', 'back', 'face', 'hands', 'nape', 'weights'],
        'faces': ['key', 'portrait', 'face', 'night', 'sil', 'turn'],
        None: None}[a.sheet]
    out, size = build(a.ids, a.out, labels, a.title, a.root, rows)
    print('comparison: %s (%dx%d)' % (out, size[0], size[1]))
    return 0


if __name__ == '__main__':
    sys.exit(main())
