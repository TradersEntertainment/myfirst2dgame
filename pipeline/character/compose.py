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
    p = os.path.join(parts, name)
    return Image.open(p) if name and os.path.exists(p) else None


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
        C.text((M, 132), meta['idea'], 32, 'serif_italic', INK2)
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

    # ------------------------------------------------------------------ row A: key + turnaround
    yA, hA = 236, 720
    key = _open(out, 'key.jpg') if meta.get('key') else None
    x = M
    if key is not None:
        r, _ = C.place(key.convert('RGB'), (x, yA, 1280, hA), align='left', valign='top')
        C.caption(x, yA + hA + 12, 'Anahtar görüntü — Lokum’un fenerini yakmak için diz çökmüş',
                  'gece; 90 mm, f/1,6, göğüs hizası; önemli tek ışık fenerin mumu, ikincisi elindeki kibrit')
        x = M + 1280 + 56
    turns = meta.get('turnaround', [])
    if turns:
        ims = [_open(parts, t['file']) for t in turns]
        gap = 10
        tw = sum(i.width for i in ims) + gap * (len(ims) - 1)
        avail_w = W - M - x - 70
        avail_h = hA - 10
        s = min(avail_h / ims[0].height, avail_w / tw, 1.0)
        xx = x + 70
        top = yA + (hA - int(ims[0].height * s))
        ppm = turns[0]['px_per_m'] * s
        # the height scale behind: faint lines at 0 / 0,5 / 1 / 1,5 m (exact: projected from the scene)
        tick = {h: top + v * s for h, v in turns[0]['ticks_px'].items()}
        for i, (t, im) in enumerate(zip(turns, ims)):
            im2 = im.resize((int(round(im.width * s)), int(round(im.height * s))), Image.LANCZOS) if s < 1 else im
            C.im.paste(im2, (int(xx), top))
            ann = ImageDraw.Draw(C.im)
            for h, yy in tick.items():
                ann.line([(xx, yy), (xx + im2.width, yy)], fill=(70, 70, 68), width=1)
            C.text((xx + im2.width / 2, top + im2.height + 12), t['label'], 24, 'serif', INK2, anchor='ma')
            xx += im2.width + gap
        for h, yy in tick.items():
            lab = {'0.0': '0', '0.5': '0,5', '1.0': '1', '1.5': '1,5 m'}[h]
            C.text((x + 60, yy), lab, 20, 'serif', INK3, anchor='rm')
        C.caption(x, yA + hA + 12 + 30, '', None)
        C.text((x, yA - 2), 'Dönüş — atölye ışığı', 26, 'serif', INK)
        C.text((x, yA + 30), 'üst sol önden geniş yumuşak ana ışık, alçak soğuk dolgu, dar kenar ışığı; ortografik, beşi aynı ölçekte (%s px/m)' %
               tr_num(ppm, 0), 21, 'serif_italic', INK3)
    C.rule(M, yA + hA + 84, W - M, yA + hA + 84)

    # ------------------------------------------------------------------ row B: in the world + face
    yB, hB = yA + hA + 112, 540
    wd = meta.get('world', {})
    x = M
    if wd:
        nf = _open(parts, wd['night']['full'])
        n3 = _open(parts, wd['night']['crop'])
        r, s = C.place(nf, (x, yB, 960, hB), align='left', valign='top')
        C.caption(x, yB + hB + 12, 'Gece, oyun kamerasıyla (21 m, dikey açı 24,7°)',
                  'tam kare, %%%d boyutunda; figür %s px (1080p’de); ışık: Lokum’un sırtındaki mum + gece göğü' % (round(s * 100), tr_num(wd['night']['figure_px_tall'], 0)))
        x += 960 + 16
        C.place(n3, (x, yB, hB, hB), align='left', valign='top')
        C.caption(x, yB + hB + 12, 'Gece, 3× büyütme', 'aynı kamera, 3× odak uzaklığı (yeniden çizildi, büyütülmedi)')
        x += hB + 36
        sw, sh = 480, 270
        for i, hour in enumerate(('morning', 'noon')):
            f = _open(parts, wd[hour]['full'])
            c3 = _open(parts, wd[hour]['crop'])
            yy = yB + i * (sh + 0)
            C.place(f, (x, yy, sw, sh), align='left', valign='top')
            C.place(c3, (x + sw + 12, yy, sh, sh), align='left', valign='top')
            lab = {'morning': 'sabah: alçak sıcak güneş soldan, soğuk gök dolgusu', 'noon': 'öğle: yüksek sert güneş, kısa gölge'}[hour]
            C.text((x + 8, yy + 8), lab, 20, 'serif', (230, 226, 218))
        C.caption(x, yB + hB + 12, 'Sabah ve öğle', 'her biri tam kare ve 3× büyütme')
        x += sw + 12 + sh + 36
    por = _open(parts, meta.get('portrait', {}).get('file'))
    if por is not None:
        C.place(por, (x, yB, hB, hB), align='left', valign='top')
        C.caption(x, yB + hB + 12, 'Portre', 'göğüs hizasında tutulan bir mum feneri gibi: tek sıcak ışık, alçaktan, yandan')
        x += hB + 32
    faces = meta.get('faces', [])
    rest = W - M - x
    if faces:
        fw = int((rest - 2 * 12) / 3)
        fh = int(fw * 1.2)
        for i, f in enumerate(faces):
            C.place(_open(parts, f['file']), (x + i * (fw + 12), yB, fw, fh), align='left', valign='top')
        C.text((x, yB + fh + 8), 'Yüz — ön · üç çeyrek · profil (doku olduğu gibi, keskinleştirme yok)', 21, 'serif_italic', INK3)
    dets = meta.get('details', [])
    if dets:
        dy = yB + (int(((rest - 24) / 3) * 1.2) if faces else 0) + 44
        dw = int((rest - 3 * 10) / 4)
        dh = min(dw, yB + hB - dy)
        for i, dt in enumerate(dets):
            C.place(_open(parts, dt['file']), (x + i * (dw + 10), dy, dw, dh), align='left', valign='top')
        C.caption(x, yB + hB + 12, 'Ayrıntılar', ' · '.join(dt['label'] for dt in dets))
    C.rule(M, yB + hB + 84, W - M, yB + hB + 84)

    # ------------------------------------------------------------------ row C (footer): silhouettes, poses, palette
    yC = yB + hB + 112
    hC = H - 48 - yC
    x = M
    C.text((x, yC - 4), 'Siluet — oyun boyunda, 1:1', 26, 'serif', INK)
    C.text((x, yC + 28), '1080p’de 117 px/m: düz siyah, orta gri üstünde; küçük resim 64 px', 21, 'serif_italic', INK3)
    sy = yC + 70
    sil_h = hC - 70 - 40
    panel = Image.new('RGB', (10, sil_h), SIL_GREY)
    items = []
    st = _open(parts, meta.get('sil_standing', {}).get('file'))
    if st is not None:
        items.append(('o', st))
        thumb = st.resize((max(1, round(st.width * 64 / st.height)), 64), Image.LANCZOS)
        items.append(('64 px', thumb))
    tt = _open(parts, meta.get('sil_tortoise'))
    if tt is not None:
        items.append(('Lokum', tt))
    for p in meta.get('peers', []):
        im = _open(parts, p['file'])
        if im is not None:
            items.append((p['label'], im))
    pw = sum(im.width + 28 for _, im in items) + 20
    panel = Image.new('RGB', (pw, sil_h), SIL_GREY)
    xx = 20
    base = sil_h - 34
    for lab, im in items:
        a = im.split()[-1]
        panel.paste((0, 0, 0), (xx, base - im.height), a)
        ImageDraw.Draw(panel).text((xx + im.width / 2, base + 6), lab, font=_f('serif', 19), fill=(40, 40, 40), anchor='ma')
        xx += im.width + 28
    C.im.paste(panel, (x, sy))
    x += pw + 48
    # poses: lit above, silhouette below (1:1)
    poses = meta.get('poses', [])
    if poses:
        C.text((x, yC - 4), 'Pozlar — üretilmiş iskelet ve deri ağırlıklarıyla, düzeltilmeden', 26, 'serif', INK)
        C.text((x, yC + 28), 'paltonun yırtıldığı, gerildiği, bacakları yuttuğu yerler olduğu gibi; sırık 2,4 m’lik düz bir yer tutucu', 21, 'serif_italic', INK3)
        sils = [_open(parts, p['sil']) for p in poses]
        lits = [_open(parts, p['file']) for p in poses]
        max_sil = max(s.height for s in sils)
        lit_h = hC - 70 - max_sil - 34 - 10
        pal_w = 640
        avail = W - M - x - pal_w - 48
        widths = [max(l.width * lit_h / l.height, s.width) for l, s in zip(lits, sils)]
        gap = 14
        k = min(1.0, (avail - gap * (len(poses) - 1)) / sum(widths))
        lh = int(lit_h * k)
        xx = x
        for p, l, s, w in zip(poses, lits, sils, widths):
            cw = int(w * k)
            C.place(l, (xx, sy, max(cw, 10), lh), align='center', valign='bottom')
            gy = sy + lit_h + 6
            g = Image.new('RGB', (max(cw, s.width), max_sil + 8), SIL_GREY)
            g.paste((0, 0, 0), ((g.width - s.width) // 2, g.height - s.height - 4), s.split()[-1])
            C.im.paste(g, (xx, gy))
            C.text((xx + max(cw, s.width) / 2, gy + g.height + 6), p['name_tr'], 17, 'serif', INK2, anchor='ma')
            xx += max(cw, s.width) + gap
        x = xx + 34
    # palette
    pal = meta.get('palette', {})
    if pal.get('swatches'):
        px0 = W - M - 640
        C.text((px0, yC - 4), 'Palet — dokudan ölçüldü (OKLCh)', 26, 'serif', INK)
        C.text((px0, yC + 28), 'tavan: dünya yüzeyleri C ≤ 0,065; vurgular ≤ 0,11; atkı tek istisna', 21, 'serif_italic', INK3)
        yy = sy
        sws = [s for s in pal['swatches'] if s['share'] >= 0.01][:8]
        rowh = min(38, int((hC - 70 - 60) / max(len(sws), 1)))
        for s in sws:
            C.d.rectangle([px0, yy, px0 + 70, yy + rowh - 6], fill=common.hex_to_rgb8(s['hex']))
            mark = {'tavanın altında': 'tavan altı', 'vurgu sınırında (≤ 0,11)': 'vurgu sınırı', 'tavanın üstünde': 'TAVAN ÜSTÜ'}[s['verdict']]
            C.text((px0 + 84, yy + (rowh - 6) / 2), '%s  L %s  C %s  h %s°   %%%s   %s' % (
                s['hex'], tr_num(s['L'], 2), tr_num(s['C'], 3), tr_num(s['h'], 0), tr_num(s['share'] * 100, 0), mark),
                19, 'mono', INK2 if s['C'] <= 0.065 else (226, 190, 170), anchor='lm')
            yy += rowh
        sat = pal['saturated']
        C.text((px0, yy + 8), 'Tek doygun renk: %s (%s), C %s — atkı rengi #922B2F’ye uzaklık ΔE %s' % (
            sat['hex'], sat['hue'], tr_num(sat['C'], 3), tr_num(sat['dE_to_scarf_922B2F'], 2)), 20, 'serif', INK)
        C.text((px0, yy + 36), 'yüzeyin %%%s’i C 0,065’in, %%%s’i 0,11’in üstünde' % (
            tr_num(pal['surface_over_ceiling'] * 100, 1), tr_num(pal['surface_over_accent'] * 100, 1)), 19, 'serif_italic', INK3)
    p1 = os.path.join(out, 'board.jpg')
    C.im.save(p1, quality=92, subsampling=0)
    p2 = os.path.join(out, 'board_1920.jpg')
    C.im.resize((1920, 1080), Image.LANCZOS).save(p2, quality=92, subsampling=0)
    return [p1, p2]
