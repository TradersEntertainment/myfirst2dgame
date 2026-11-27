"""Composition of the board (PIL only): reads <out>/parts/ and parts.json, writes board.jpg (3840x2160)
and board_1920.jpg. Every picture keeps its rendered pixels (only downscaled to fit, never upscaled,
never sharpened or retouched); silhouettes are placed 1:1, at game size.
"""
import os

from PIL import Image, ImageDraw, ImageFont

from . import common

W, H = 3840, 2160
M = 72
BG = (19, 18, 17)
RULE = (58, 55, 51)
INK = (206, 199, 186)
INK2 = (146, 139, 128)
INK3 = (104, 99, 91)
SIL_GREY = (128, 128, 128)


def _f(kind, size):
    return ImageFont.truetype(common.font_path(kind), size)


def tr_num(x, nd=2):
    return ('%.*f' % (nd, x)).replace('.', ',')


class Canvas:
    def __init__(self, w=W, h=H):
        self.im = Image.new('RGB', (w, h), BG)
        self.d = ImageDraw.Draw(self.im)

    def text(self, xy, s, size=26, kind='serif', fill=INK2, anchor='la'):
        self.d.text(xy, s, font=_f(kind, size), fill=fill, anchor=anchor)

    def text_w(self, s, size=26, kind='serif'):
        return self.d.textlength(s, font=_f(kind, size))

    def rule(self, x0, y0, x1, y1, fill=RULE, w=1):
        self.d.line([(x0, y0), (x1, y1)], fill=fill, width=w)

    def place(self, img, box, align='center', valign='bottom'):
        """Fit img inside box (x, y, w, h), never upscaled. Returns the placed rectangle."""
        x, y, w, h = box
        s = min(w / img.width, h / img.height, 1.0)
        if s < 1.0:
            img = img.resize((max(1, int(round(img.width * s))), max(1, int(round(img.height * s)))), Image.LANCZOS)
        px = x + {'left': 0, 'center': (w - img.width) // 2, 'right': w - img.width}[align]
        py = y + {'top': 0, 'center': (h - img.height) // 2, 'bottom': h - img.height}[valign]
        if img.mode == 'RGBA':
            self.im.paste(img, (px, py), img)
        else:
            self.im.paste(img, (px, py))
        return (px, py, img.width, img.height), s

    def caption(self, x, y, title, sub=None, w=None):
        self.text((x, y), title, 26, 'serif', INK)
        if sub:
            self.text((x, y + 32), sub, 21, 'serif_italic', INK3)


def _open(parts, name):
    if not name:
        return None
    p = os.path.join(parts, name)
    return Image.open(p) if os.path.exists(p) else None


def _sil_on_grey(sil_img, pad=(14, 12)):
    g = Image.new('RGB', (sil_img.width + 2 * pad[0], sil_img.height + 2 * pad[1]), SIL_GREY)
    g.paste((0, 0, 0), (pad[0], pad[1]), sil_img.split()[-1])
    return g


def board(out, meta):
    parts = os.path.join(out, 'parts')
    C = Canvas()
    d = C.d
    # ------------------------------------------------------------------ title
    title = meta.get('title') or meta['id']
    C.text((M, 52), title, 64, 'serif', INK)
    if meta.get('idea'):
        words, lines_, cur = meta['idea'].split(), [], ''
        for w_ in words:
            t = (cur + ' ' + w_).strip()
            if C.text_w(t, 28, 'serif_italic') > 2350 and cur:
                lines_.append(cur)
                cur = w_
            else:
                cur = t
        lines_.append(cur)
        for k_, ln in enumerate(lines_[:2]):
            C.text((M, 128 + k_ * 34), ln + (' …' if k_ == 1 and len(lines_) > 2 else ''), 28, 'serif_italic', INK2)
    fr = meta.get('front', {})
    conf = {'high': 'yüksek', 'medium': 'orta', 'low': 'düşük', 'given': 'elle verildi'}.get(fr.get('confidence'), '?')
    how = 'iskeletten (ayak parmakları ve omuzlar)' if fr.get('method') == 'rig' else 'geometriden (tabanlar, kucak, ayna simetrisi)'
    lines = [
        'boy %s m · %s üçgen · %s' % (tr_num(meta.get('height_m', 0), 2), '{:,}'.format(meta.get('triangles', 0)).replace(',', '.'),
                                      ('%d eklemli iskelet' % meta['joints']) if meta.get('joints') else 'iskelet yok'),
        'ön yön %s bulundu; güven: %s' % (how, conf),
        'kaynak: %s' % (meta.get('rig') or meta.get('source') or ''),
    ]
    for i, s in enumerate(lines):
        C.text((W - M, 60 + i * 34), s, 23, 'serif', INK3, anchor='ra')
    C.rule(M, 206, W - M, 206)

    # ------------------------------------------------------------------ row A: turnaround | KEY (the largest picture)
    yA, hA = 236, 720
    key = _open(out, 'key.jpg') if meta.get('key') else None
    kw = int(hA * 16 / 9) if key is not None else 0
    kx = W - M - kw
    turns = meta.get('turnaround', [])
    x = M
    if turns:
        ims = [_open(parts, t['file']) for t in turns]
        gap = 8
        tw = sum(i.width for i in ims) + gap * (len(ims) - 1)
        avail_w = (kx - 56 if key is not None else W - M) - x - 64
        avail_h = hA - 92
        s = min(avail_h / ims[0].height, avail_w / tw, 1.0)
        xx = x + 64 + max(0, (avail_w - tw * s) / 2)
        top = yA + hA - int(round(ims[0].height * s))
        ppm = turns[0]['px_per_m'] * s
        tick = {h: top + v * s for h, v in turns[0]['ticks_px'].items()}
        for h, yy in tick.items():
            lab = {'0.0': '0', '0.5': '0,5', '1.0': '1', '1.5': '1,5 m'}[h]
            C.text((xx - 10, yy), lab, 19, 'serif', INK3, anchor='rm')
        for t, im in zip(turns, ims):
            im2 = im.resize((int(round(im.width * s)), int(round(im.height * s))), Image.LANCZOS) if s < 1 else im
            C.im.paste(im2, (int(xx), top))
            for h, yy in tick.items():                     # a faint height scale behind (projected, exact)
                C.d.line([(xx, yy), (xx + im2.width, yy)], fill=(74, 74, 72), width=1)
            C.text((xx + im2.width / 2, top + im2.height + 10), t['label'], 22, 'serif', INK2, anchor='ma')
            xx += im2.width + gap
        C.text((x, yA - 4), 'Dönüş — atölye ışığı', 26, 'serif', INK)
        C.text((x, yA + 28), 'üst sol önden geniş yumuşak ana ışık, alçak soğuk dolgu, dar kenar ışığı; ortografik,', 20, 'serif_italic', INK3)
        C.text((x, yA + 52), 'beşi aynı ölçekte (%s px/m), koyu nötr zemin' % tr_num(ppm, 0), 20, 'serif_italic', INK3)
    if key is not None:
        C.place(key.convert('RGB'), (kx, yA, kw, hA), align='left', valign='top')
        sti = meta.get('key', {}).get('standins') or []
        tr = {'scarf': 'atkı bandı', 'braid': 'örgü halkası', 'lighter': 'çakmak', 'pole': '1,80 m sırık'}
        C.caption(kx, yA + hA + 10, 'Anahtar görüntü — Lokum’un fenerini yakmak için diz çökmüş',
                  'gece; 90 mm, f/1,6, göğüs hizası; ışık: elindeki kibrit ve fenerin mumu%s' % (
                      ('; yer tutucular: ' + ', '.join(tr.get(k, k) for k in sti)) if sti else ''))
    C.rule(M, yA + hA + 80, W - M, yA + hA + 80)

    # ------------------------------------------------------------------ row B: night | day | portrait | face | details
    yB, hB = yA + hA + 104, 470
    x = M
    wd = meta.get('world', {})
    if wd.get('night'):
        nf = _open(parts, wd['night']['full'])
        n3 = _open(parts, wd['night']['crop'])
        nw = int(hB * 16 / 9)
        r, s = C.place(nf, (x, yB, nw, hB), align='left', valign='top')
        C.caption(x, yB + hB + 10, 'Gece, oyun kamerasıyla (21 m, dikey açı 24,7°)',
                  'tam kare %%%d küçültülmüş; 1080p’de figür %s px; ışık: Lokum’un mumu, gece göğü, gök kenar ışığı' % (
                      round(s * 100), tr_num(wd['night']['figure_px_tall'], 0)))
        x += nw + 12
        C.place(n3, (x, yB, hB, hB), align='left', valign='top')
        C.caption(x, yB + hB + 10, 'Gece, 3× büyütme', 'aynı kamera, 3× odak: yeniden çizildi')
        x += hB + 28
    days = [h for h in ('morning', 'noon') if h in wd]
    if days:
        th = int((hB - 10) / 2)
        fw = int(th * 16 / 9)
        for i, hour in enumerate(days):
            yy = yB + i * (th + 10)
            C.place(_open(parts, wd[hour]['full']), (x, yy, fw, th), align='left', valign='top')
            C.place(_open(parts, wd[hour]['crop']), (x + fw + 8, yy, th, th), align='left', valign='top')
            C.text((x + 8, yy + 6), {'morning': 'sabah', 'noon': 'öğle'}[hour], 19, 'serif', (236, 232, 224))
        C.caption(x, yB + hB + 10, 'Sabah ve öğle', 'sabah: alçak sıcak güneş soldan; öğle: yüksek sert güneş')
        x += fw + 8 + th + 28
    por = _open(parts, meta.get('portrait', {}).get('file'))
    if por is not None:
        C.place(por, (x, yB, hB, hB), align='left', valign='top')
        C.caption(x, yB + hB + 10, 'Portre', 'tek sıcak ışık, alçaktan, yandan')
        x += hB + 28
    faces = meta.get('faces', [])
    rest = W - M - x
    lw = meta.get('leg_weights')
    dets = meta.get('details', [])
    dd = int((hB - 8) / 2)
    det_w = 2 * dd + 8 if dets else 0
    if faces:
        fw = int(min((rest - det_w - 24 - 16) / 3, (hB if not lw else hB * 0.62) / 1.2))
        fh = int(fw * 1.2)
        for i, f in enumerate(faces):
            C.place(_open(parts, f['file']), (x + i * (fw + 8), yB, fw, fh), align='left', valign='top')
        C.caption(x, yB + hB + 10, 'Yüz — ön, üç çeyrek, profil', 'doku olduğu gibi: keskinleştirme yok')
        if lw:
            ims = [_open(parts, v['file']) for v in lw['views']]
            strip = Image.new('RGB', (sum(i.width for i in ims) + 6 * (len(ims) - 1), max(i.height for i in ims)), BG)
            sx = 0
            for i in ims:
                strip.paste(i, (sx, 0))
                sx += i.width + 6
            wy = yB + fh + 10
            C.place(strip, (x, wy, 3 * fw + 16, yB + hB - wy - 24), align='left', valign='top')
            st = lw.get('stats', {})
            C.text((x, yB + hB - 20), 'eteğin bacak ağırlığı (siyah 0 · kırmızı 0,5 · sarı 1): kalça altının %%%s’i ≥ 0,9' % (
                tr_num((st.get('share_over_0.9') or 0) * 100, 0)), 16, 'serif', INK2)
        x += 3 * fw + 16 + 24
    if dets:
        for i, dt in enumerate(dets):
            C.place(_open(parts, dt['file']), (x + (i % 2) * (dd + 8), yB + (i // 2) * (dd + 8), dd, dd), align='left', valign='top')
        C.caption(x, yB + hB + 10, 'Ayrıntılar', 'el · yaka · etek ve çizme · ense')
    C.rule(M, yB + hB + 80, W - M, yB + hB + 80)

    # ------------------------------------------------------------------ row C (footer): silhouettes, poses, palette
    yC = yB + hB + 104
    hC = H - 40 - yC
    x = M
    C.text((x, yC - 4), 'Siluet — oyun boyunda, 1:1', 26, 'serif', INK)
    C.text((x, yC + 28), '117 px/m (1080p), gri üstünde düz siyah', 20, 'serif_italic', INK3)
    sy = yC + 64
    sil_h = hC - 64
    items = []
    st = _open(parts, meta.get('sil_standing', {}).get('file'))
    if st is not None:
        items.append(('bu figür', st))
        items.append(('64 px', st.resize((max(1, round(st.width * 64 / st.height)), 64), Image.LANCZOS)))
        items.append(('40 px', st.resize((max(1, round(st.width * 40 / st.height)), 40), Image.LANCZOS)))
    tt = _open(parts, meta.get('sil_tortoise'))
    if tt is not None:
        items.append(('Lokum', tt))
    for p in meta.get('peers', []):
        im = _open(parts, p['file'])
        if im is not None:
            items.append((p['label'], im))
    lf = _f('serif', 17)
    cells = [max(im.width, int(C.d.textlength(lab, font=lf)) + 6) for lab, im in items]
    pw = sum(cells) + 18 * (len(items) - 1) + 36
    tallest = max(im.height for _, im in items) if items else 100
    full_h = sil_h
    sil_h = min(sil_h, tallest + 64)
    sy = sy + (full_h - sil_h)
    panel = Image.new('RGB', (pw, sil_h), SIL_GREY)
    pd = ImageDraw.Draw(panel)
    xx = 18
    base = sil_h - 32
    for (lab, im), cw in zip(items, cells):
        panel.paste((0, 0, 0), (xx + (cw - im.width) // 2, base - im.height), im.split()[-1])
        pd.text((xx + cw / 2, base + 6), lab, font=lf, fill=(34, 34, 34), anchor='ma')
        xx += cw + 18
    C.im.paste(panel, (x, sy))
    x += pw
    sil_top = sy
    if st is not None:
        # the same silhouette on the 05:17 night value (ART_DIRECTION 5.2 shadow #20283A): the karaltı problem
        nv = Image.new('RGB', (st.width + 40, sil_h), common.hex_to_rgb8('#20283A'))
        sy = sil_top
        nv.paste((0, 0, 0), (20, base - st.height), st.split()[-1])
        ImageDraw.Draw(nv).text((nv.width / 2, base + 6), 'gece', font=lf, fill=(150, 156, 170), anchor='ma')
        C.im.paste(nv, (x, sy))
        x += nv.width
    x += 48
    sy, sil_h = yC + 64, full_h
    poses = meta.get('poses', [])
    pal_w = 600
    if poses:
        C.text((x, yC - 4), 'Pozlar — üretilmiş iskelet ve deri ağırlıklarıyla, düzeltilmeden; altta siluetleri (1:1)', 26, 'serif', INK)
        C.text((x, yC + 28), 'paltonun yırtıldığı, gerildiği, bacakları yuttuğu yerler olduğu gibi; sırık 2,4 m’lik düz bir yer tutucu', 20, 'serif_italic', INK3)
        sils = [_open(parts, p['sil']) for p in poses]
        lits = [_open(parts, p['file']) for p in poses]
        max_sil = max(s.height for s in sils)
        lit_h = sil_h - max_sil - 8 - 30
        avail = W - M - x - pal_w - 48
        gap = 12
        k = 1.0
        for _ in range(20):
            cw = [max(l.width * lit_h * k / l.height, s.width) for l, s in zip(lits, sils)]
            if sum(cw) + gap * (len(cw) - 1) <= avail:
                break
            k *= 0.95
        lh = int(lit_h * k)
        xx = x
        for p, l, s, w in zip(poses, lits, sils, cw):
            w = int(w)
            C.place(l, (xx, sy + (lit_h - lh), w, lh), align='center', valign='bottom')
            gy = sy + lit_h + 4
            g = Image.new('RGB', (w, max_sil + 8), SIL_GREY)
            g.paste((0, 0, 0), ((w - s.width) // 2, g.height - s.height - 4), s.split()[-1])
            C.im.paste(g, (xx, gy))
            C.text((xx + w / 2, gy + g.height + 6), p['name_tr'], 16, 'serif', INK2, anchor='ma')
            xx += w + gap
    pal = meta.get('palette', {})
    if pal.get('swatches'):
        px0 = W - M - pal_w
        C.text((px0, yC - 4), 'Palet — dokudan ölçüldü (OKLCh)', 26, 'serif', INK)
        C.text((px0, yC + 28), 'tavan: yüzeyler C ≤ 0,065; vurgular ≤ 0,11; atkı tek istisna', 20, 'serif_italic', INK3)
        yy = sy
        sws = [s for s in pal['swatches'] if s['share'] >= 0.01][:8]
        rowh = min(34, int((sil_h - 70) / max(len(sws), 1)))
        for s in sws:
            C.d.rectangle([px0, yy, px0 + 64, yy + rowh - 6], fill=common.hex_to_rgb8(s['hex']))
            mark = {'tavanın altında': 'tavan altı', 'vurgu sınırında (≤ 0,11)': 'vurgu sınırı', 'tavanın üstünde': 'TAVAN ÜSTÜ'}[s['verdict']]
            C.text((px0 + 76, yy + (rowh - 6) / 2), '%s L%s C%s h%s° %%%s %s' % (
                s['hex'], tr_num(s['L'], 2), tr_num(s['C'], 3), tr_num(s['h'], 0).rjust(3), tr_num(s['share'] * 100, 0).rjust(2), mark),
                17, 'mono', INK2 if s['C'] <= 0.065 else (226, 190, 170), anchor='lm')
            yy += rowh
        sat = pal['saturated']
        C.text((px0, yy + 4), 'Tek doygun renk: %s, %s (C %s);' % (sat['hex'], sat['hue'].split(' /')[0], tr_num(sat['C'], 3)), 19, 'serif', INK)
        C.text((px0, yy + 28), 'tasarımdaki atkı #922B2F’ye uzaklığı ΔE %s' % tr_num(sat['dE_to_scarf_922B2F'], 2), 19, 'serif', INK)
        C.text((px0, yy + 52), 'yüzeyin %%%s’i C 0,065’in, %%%s’i 0,11’in üstünde' % (
            tr_num(pal['surface_over_ceiling'] * 100, 1), tr_num(pal['surface_over_accent'] * 100, 1)), 18, 'serif_italic', INK3)
    p1 = os.path.join(out, 'board.jpg')
    C.im.save(p1, quality=92, subsampling=0)
    p2 = os.path.join(out, 'board_1920.jpg')
    C.im.resize((1920, 1080), Image.LANCZOS).save(p2, quality=92, subsampling=0)
    return [p1, p2]
