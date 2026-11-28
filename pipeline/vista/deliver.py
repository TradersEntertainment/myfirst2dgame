"""Deliverables of the three look-dev studies (paintings, sheets, measures) into previews/vistas/.

    cd pipeline
    nice -n 10 /opt/sunturn/venv/bin/python -m vista.deliver a --width 1920      # needs plates_1920
    nice -n 10 /opt/sunturn/venv/bin/python -m vista.deliver a --parallax        # needs plates_480_par

Compose-only: the Blender plates are made by `vista.run build` (one render at a time).
"""
import argparse
import copy
import json
import os
import time

import numpy as np
from PIL import Image, ImageDraw

from . import compose, sheets, parallax
from .run import plates_dir, load_spec

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
OUT = os.path.join(ROOT, 'previews', 'vistas')
STUDIES = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'studies')
SPECS = dict(a='study_a_0517', b='study_b_gurup', c='study_c_morning')


def save(img, path, q=93):
    Image.fromarray(compose.to_srgb8(img)).save(path, quality=q)
    print('  wrote', path)


def crop0(res):
    """Drop the overscan (if any) to the frame proper."""
    w0 = res['cam'].w0
    res = dict(res)
    res['final'] = res['final'][:, :w0]
    res['cover'] = res['cover'][:, :w0]
    res['layers'] = [(l, r[:, :w0]) for l, r in res['layers']]
    return res


def key_spec(spec, key):
    s = copy.deepcopy(spec)
    t = key.get('targets', {})
    g = s.setdefault('grades', {})
    if 'zen' in t:
        g.setdefault('sky', {})['top_L'] = t['zen']
    for lid, k in (('L6_island', 'isl'), ('L5_plain', 'coast'), ('L4_roofs', 'roofs'), ('L1_near', 'near')):
        if k in t:
            g.setdefault(lid, {})['target_L'] = t[k]
    if 'roofs' in t and g.get('L1_near', {}).get('flatten_below'):
        g['L1_near']['flatten_below'] = dict(g['L1_near']['flatten_below'], L=t['roofs'] - 0.02)
    if 'boats' in key:
        s['boats'] = key['boats']
    if 'date' in key:
        s['date'] = key['date']
    s['time'] = key.get('time', s['time'])
    for k, v in key.get('override', {}).items():            # a key's own air, paint, lights (e.g. the kirk)
        if isinstance(v, dict) and isinstance(s.get(k), dict):
            s[k] = deep_merge(s[k], v)
        else:
            s[k] = copy.deepcopy(v)
    return s


def deep_merge(a, b):
    out = copy.deepcopy(a)
    for k, v in b.items():
        if isinstance(v, dict) and isinstance(out.get(k), dict):
            out[k] = deep_merge(out[k], v)
        else:
            out[k] = copy.deepcopy(v)
    return out


def calendar_gate(spec):
    """The forty-day calendar (VISTAS.md section 5) is the authority for what a frame of a given date must
    show.  Every item listed for the study's date must be 'present' or 'waived' with a reason; otherwise the
    study is not delivered (critique 2026-11-28: no study showed its own date's events)."""
    bad = []
    for it in spec.get('calendar', []):
        st = it.get('status')
        if st == 'present':
            continue
        if st == 'waived' and it.get('reason'):
            continue
        bad.append(it.get('item', '?'))
    if not spec.get('calendar'):
        bad.append('(no calendar checklist in the scene file)')
    if bad:
        raise SystemExit('calendar gate: %s cannot be delivered; missing: %s' % (spec['id'], '; '.join(bad)))
    print('  calendar gate: %d items present or waived' % len(spec['calendar']))


def study(which, width, parallax_only=False, play=True, extra=None):
    name = SPECS[which]
    spec = load_spec(os.path.join(STUDIES, name + '.vista.json'))
    if not parallax_only:
        calendar_gate(spec)
    os.makedirs(OUT, exist_ok=True)
    pd = plates_dir(spec, width)
    t0 = time.time()
    measures = {}
    if not parallax_only:
        if which == 'b':
            keyframes = spec['keys'] + [spec['extra_key']]
            strip = []
            only = (extra or {}).get('keys') if isinstance(extra, dict) else None
            for key in keyframes:
                if only and key['name'] not in only:
                    continue
                ks = key_spec(spec, key)
                kpd = pd
                if key.get('plates_tag'):
                    # a key with its own near layer (the kirk's people at the parapet): the rest falls back
                    kpd2 = plates_dir(spec, width, key['plates_tag'])
                    if os.path.exists(os.path.join(kpd2, 'plates.json')):
                        kpd = kpd2
                        ks['_plates_fallback'] = pd
                r = crop0(compose.compose(ks, kpd, ks.get('date'), ks['time'], exclude=('L2_play', 'L0_framer')))
                strip.append((key['name'], r))
                measures[key['name']] = sheets.measure(r)
            # the painting: sunset (W4) and the blue hour (W7)
            pick = dict(strip)
            for nm, fn in (('W4_0', 'study_b_gurup.jpg'), ('W7_-9', 'study_b_blue_hour.jpg'),
                           ('kirk_5dec', 'study_b_kirk_5dec.jpg')):
                if nm in pick:
                    save(pick[nm]['final'], os.path.join(OUT, fn))
            for nm in [k for k in ('W4_0', 'W7_-9') if k in pick]:
                sheets.breakdown(pick[nm]['layers'], pick[nm]['final'],
                                 os.path.join(OUT, 'study_b_%s_layers.jpg' % ('gurup' if nm == 'W4_0' else 'blue_hour')),
                                 title='%s  %s  - layers alone, then the composite' % (name, nm))
                sheets.thumbs_values(pick[nm]['final'], os.path.join(OUT, 'study_b_%s_values.jpg' % ('gurup' if nm == 'W4_0' else 'blue_hour')),
                                     title='%s %s: 160 px, 96 px, L, five values' % (name, nm))
            if len(strip) >= 6:
                key_strip(strip, os.path.join(OUT, 'study_b_keys_strip.jpg'))
            for nm, r in strip:
                save(r['final'], os.path.join(OUT, 'study_b_key_%s.jpg' % nm.replace('+', 'p').replace('-', 'm')))
        else:
            r = crop0(compose.compose(spec, pd))
            measures['main'] = sheets.measure(r)
            out_name = 'study_a_0517' if which == 'a' else 'study_c_morning'
            save(r['final'], os.path.join(OUT, out_name + '.jpg'))
            sheets.breakdown(r['layers'], r['final'], os.path.join(OUT, out_name + '_layers.jpg'),
                             title='%s - each layer alone (on a checker), then the composite' % name)
            sheets.thumbs_values(r['final'], os.path.join(OUT, out_name + '_values.jpg'),
                                 title='%s: 160 px, 96 px, OKLab L, five values' % name)
            if which == 'a' and play and not spec.get('poster'):
                ps = copy.deepcopy(spec)
                ps['lamps'] = [spec['play_lamp']]
                rp = crop0(compose.compose(ps, pd, exclude=()))
                measures['with_play'] = sheets.measure(rp)
                measures['with_play']['p14'] = p14(rp, spec)
                save(rp['final'], os.path.join(OUT, 'study_a_0517_with_play.jpg'))
            if which == 'c' and extra:
                pd2 = plates_dir(spec, width, '_0930')
                if os.path.exists(os.path.join(pd2, 'plates.json')):
                    s2 = copy.deepcopy(spec)
                    s2['time'] = '09:30'
                    s2.update(spec.get('later', {}))
                    r2 = crop0(compose.compose(s2, pd2, None, '09:30'))
                    measures['0930'] = sheets.measure(r2)
                    save(r2['final'], os.path.join(OUT, 'study_c_0930.jpg'))
    json.dump(measures, open(os.path.join(OUT, '%s_measures.json' % name), 'w'), indent=1)
    print('%s done in %.0fs' % (name, time.time() - t0))
    return measures


def p14(r, spec):
    """Calm and opposite behind the meaning: mean L of the lantern's pool wall vs the vista behind."""
    from . import oklab
    cam = r['cam']
    lp = spec['play_lamp']['pos']
    px, py, z, d = cam.project(np.array([lp]))
    x, y = int(px[0]), int(py[0])
    lab = oklab.from_linear(np.maximum(r['final'], 0))
    L = lab[..., 0]
    pool = L[max(y - 6, 0):y + 10, max(x - 14, 0):x + 14]
    # the vista just above the row's roofs around the pool's column
    play = dict(r['layers']).get('L2_play')
    col = slice(max(x - 30, 0), x + 30)
    above = []
    for c in range(col.start, min(col.stop, L.shape[1])):
        rows = np.where(play[:, c, 3] > 0.5)[0] if play is not None else []
        top = rows.min() if len(rows) else L.shape[0] // 2
        above.append(L[max(top - 25, 0):max(top - 3, 1), c])
    vis = np.concatenate(above) if above else np.array([0.0])
    return dict(pool_wall_L=float(np.percentile(pool, 90)), vista_behind_L=float(vis.mean()),
                delta=float(np.percentile(pool, 90) - vis.mean()))


def key_strip(strip, path):
    n = len(strip)
    tw = 320
    th = int(round(tw * strip[0][1]['final'].shape[0] / strip[0][1]['final'].shape[1]))
    W = 10 + n * (tw + 10)
    sheet = Image.new('RGB', (W, th + 60), sheets.BG)
    d = ImageDraw.Draw(sheet)
    for i, (nm, r) in enumerate(strip):
        im = Image.fromarray(compose.to_srgb8(r['final'])).resize((tw, th), Image.LANCZOS)
        sheet.paste(im, (10 + i * (tw + 10), 30))
        d.text((10 + i * (tw + 10), 8), nm, fill=sheets.INK, font=sheets._font(13))
        im96 = im.resize((96, int(96 * th / tw)), Image.LANCZOS)
    sheet.save(path, quality=92)
    print('  wrote', path)


def interp_key(spec, date, time_):
    """The art key of any minute: targets interpolated piecewise-linearly in sun altitude between the
    named keys (so the astrolabe can turn the hour without a pop)."""
    alts, tg = [], []
    for k in spec['keys']:
        st = compose.sky_state(spec, spec['date'], k['time'])
        alts.append(st.sun['alt'])
        tg.append(k['targets'])
    a = compose.sky_state(spec, date, time_).sun['alt']
    order = np.argsort(alts)
    alts = np.array(alts)[order]
    tg = [tg[i] for i in order]
    out = {}
    for name in tg[0]:
        out[name] = float(np.interp(a, alts, [t[name] for t in tg]))
    return dict(time=time_, date=date, targets=out), a


def seam_film(width=240, start='16:44', n=60, step_s=30):
    """60 frames at 30-s steps through the sunset, at 240 x 135: does anything pop or double?"""
    spec = load_spec(os.path.join(STUDIES, SPECS['b'] + '.vista.json'))
    pd = plates_dir(spec, width)
    h0, m0 = map(int, start.split(':'))
    frames, stats = [], []
    for i in range(n):
        t = h0 * 3600 + m0 * 60 + i * step_s
        tm = '%02d:%02d:%02d' % (t // 3600, (t // 60) % 60, t % 60)
        key, alt = interp_key(spec, spec['date'], tm[:5] if t % 60 == 0 else tm)
        ks = key_spec(spec, key)
        r = crop0(compose.compose(ks, pd, ks['date'], key['time'], exclude=('L2_play', 'L0_framer')))
        frames.append(r['final'])
        from . import oklab
        L = oklab.from_linear(np.maximum(r['final'], 0))[..., 0]
        land = r['cover'] > 0.5
        stats.append((tm, alt, float(L[~land].mean()), float(L[land].mean()), float(L.max())))
        print(' ', tm, '%.2f' % alt, '%.3f %.3f' % stats[-1][2:4])
    h, w = frames[0].shape[:2]
    cols = 10
    rows = (n + cols - 1) // cols
    sheet = Image.new('RGB', (cols * (w + 4) + 4, rows * (h + 16) + 4 + 170), sheets.BG)
    d = ImageDraw.Draw(sheet)
    for i, f in enumerate(frames):
        r_, c_ = divmod(i, cols)
        sheet.paste(Image.fromarray(compose.to_srgb8(f)), (4 + c_ * (w + 4), 4 + r_ * (h + 16) + 14))
        d.text((4 + c_ * (w + 4), 4 + r_ * (h + 16)), '%s  %+.1f' % (stats[i][0], stats[i][1]), fill=sheets.INK, font=sheets._font(10))
    # the curves: mean L of the sky and of the land, and the frame's brightest value
    y0 = rows * (h + 16) + 20
    W = cols * (w + 4)
    for k, col in ((2, (150, 170, 220)), (3, (200, 160, 120)), (4, (230, 230, 230))):
        pts = [(4 + i * (W - 8) / (n - 1), y0 + 140 - 140 * stats[i][k]) for i in range(n)]
        d.line(pts, fill=col, width=2)
    d.text((8, y0), 'mean L: sky (blue), land (brown); max L (white) - each frame interpolated by sun altitude', fill=sheets.INK, font=sheets._font(12))
    out = os.path.join(OUT, 'study_b_seam_60frames.jpg')
    sheet.save(out, quality=90)
    print('  wrote', out)
    return stats


def parallax_sheet(which, width=480):
    name = SPECS[which]
    spec = load_spec(os.path.join(STUDIES, name + '.vista.json'))
    pd = plates_dir(spec, width, '_par')
    r = compose.compose(spec, pd, exclude=('L2_play', 'L0_framer'))
    deltas = [0.0, 10.0, 20.0, 30.0]
    frames, holes = parallax.warp_all(r, deltas)
    labels = ['camera +%d m along the street%s  (tears: %.2f %% of frame)' % (dl, '' if dl else ' (as baked)', 100 * h.mean())
              for dl, h in zip(deltas, holes)]
    out = os.path.join(OUT, '%s_parallax.jpg' % name)
    sheets.parallax_strip(frames, out, labels, title='%s - plates re-projected on their own relief (magenta = torn)' % name,
                          holes=holes)
    print('  wrote', out)
    return [float(h.mean()) for h in holes]


OWNER_LINES = {
    'a': ('(a) 05:17, iki saatin gecesi — 29 Ekim, ay batıda: durmuş kule, sahur pencereleri, bayraklar. '
          'Uzak sır: mezarlık tepesinde taze mezar, toprak ve tahta işaret.'),
    'b': ('(b) Gurup — 14 Kasım, Bayram akşamı, güneş adanın yamacına batıyor; Lale korkulukta. '
          'Uzak sır: kırkıncı gün (5 Aralık) güneş ilk kez burnun ucundan açık denize batar; taşta tarihsiz son çentik.'),
    'c': ('(c) Üçüncü hafta, berrak sabah — 20 Kasım 08:05: ovada sis gölü, zeytin hasadı, çıplak kavaklar. '
          'Uzak sır: sabah 05:30 otobüsünün yolu — sisin içinde çıplak kavak tepeleri ovayı bölen tek düz çizgiyi çiziyor.'),
}


def owner_sheet(out=None, width=1920, inset_kirk=True):
    """The owner's sheet: the three studies large, one Turkish line under each (and the fortieth day as a
    small inset beside the sunset, so its difference is seen)."""
    names = [('a', 'study_a_0517.jpg'), ('b', 'study_b_gurup.jpg'), ('c', 'study_c_morning.jpg')]
    ims = [(k, Image.open(os.path.join(OUT, f)).convert('RGB')) for k, f in names]
    pad, cap = 24, 64
    f_t = sheets._font(30)
    f_c = sheets._font(21)
    H = 90 + sum(int(im.size[1] * width / im.size[0]) + cap + pad for _, im in ims)
    sheet = Image.new('RGB', (width + 2 * pad, H), (16, 16, 18))
    d = ImageDraw.Draw(sheet)
    d.text((pad, 26), 'Saatli — üç manzara çalışması (eleştiri sonrası, 28 Kasım 2026)', fill=(225, 222, 212), font=f_t)
    y = 90
    for k, im in ims:
        h = int(im.size[1] * width / im.size[0])
        sheet.paste(im.resize((width, h), Image.LANCZOS), (pad, y))
        if k == 'b' and inset_kirk and os.path.exists(os.path.join(OUT, 'study_b_kirk_5dec.jpg')):
            kk = Image.open(os.path.join(OUT, 'study_b_kirk_5dec.jpg')).convert('RGB')
            iw = width // 4
            ih = int(kk.size[1] * iw / kk.size[0])
            sheet.paste(Image.new('RGB', (iw + 6, ih + 34), (16, 16, 18)), (pad + width - iw - 18, y + 12))
            sheet.paste(kk.resize((iw, ih), Image.LANCZOS), (pad + width - iw - 15, y + 15))
            d.text((pad + width - iw - 12, y + 18 + ih), '5 Aralık, kırkıncı gün', fill=(225, 222, 212), font=sheets._font(18))
        y += h + 10
        words = OWNER_LINES[k].split(' ')
        line, lines = '', []
        for w_ in words:
            t = (line + ' ' + w_).strip()
            if d.textlength(t, font=f_c) > width:
                lines.append(line)
                line = w_
            else:
                line = t
        lines.append(line)
        for i, ln in enumerate(lines[:2]):
            d.text((pad, y + i * 26), ln, fill=(205, 202, 192), font=f_c)
        y += cap - 10 + pad
    out = out or os.path.join(OUT, 'manzaralar.jpg')
    sheet.save(out, quality=92)
    print('  wrote', out)


def dof_still(which, width=1920, fstop=1.4):
    """The engine's depth of field on a delivered still (TECH_SPEC section 8: 64 mm sensor, focus 21 m), per
    layer by its median distance.  NOTE: small lights are blurred too here; in the engine they are After-DOF sprites."""
    from scipy import ndimage
    name = SPECS[which]
    spec = load_spec(os.path.join(STUDIES, name + '.vista.json'))
    pd = plates_dir(spec, width)
    r = crop0(compose.compose(spec, pd, exclude=('L2_play', 'L0_framer')))
    cam = r['cam']
    sensor_w = 64.0
    hfov = 2 * np.arctan(cam.tx0)
    f = (sensor_w / 2) / np.tan(hfov / 2)
    s_focus = 21000.0
    final = np.zeros_like(r['final'])
    for lid, rgba in r['layers']:
        pos = r['pos'].get(lid)
        if lid == 'sky' or pos is None:
            dist = 1e9
        else:
            dd = np.linalg.norm(pos[:, :cam.w0] - cam.pos, axis=-1)
            a = rgba[..., 3] > 0.5
            dist = float(np.median(dd[a])) * 1000.0 if a.any() else 1e9
        c_mm = f * f / (fstop * (s_focus - f)) * abs(dist - s_focus) / max(dist, 1.0)
        c_px = c_mm / sensor_w * cam.w0
        sig = max(c_px / 2.355, 0.01)
        blurred = np.stack([ndimage.gaussian_filter(rgba[..., k], sig) for k in range(4)], -1)
        a = blurred[..., 3:4]
        final = final * (1 - a) + blurred[..., :3]
        print('  %s at %.0f m: blur %.1f px' % (lid, dist / 1000.0, c_px))
    out = os.path.join(OUT, '%s_engine_dof_f%s.jpg' % (name, str(fstop).replace('.', '')))
    save(final, out)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('which', choices=['a', 'b', 'c'])
    ap.add_argument('--width', type=int, default=960)
    ap.add_argument('--parallax', action='store_true')
    ap.add_argument('--extra', action='store_true')
    ap.add_argument('--seam', action='store_true')
    ap.add_argument('--keys', nargs='*')
    ap.add_argument('--sheet', action='store_true')
    ap.add_argument('--dof', type=float)
    a = ap.parse_args()
    if a.sheet:
        owner_sheet()
        return
    if a.dof:
        dof_still(a.which, a.width, a.dof)
        return
    if a.keys:
        a.extra = dict(keys=a.keys)
    if a.seam:
        seam_film()
    elif a.parallax:
        print(parallax_sheet(a.which))
    else:
        study(a.which, a.width, extra=a.extra)


if __name__ == '__main__':
    main()
