"""Render the reference moments of Saatli (2004) for the artists.

    python -m sky.moments [--out ../previews/vistas/sky] [--scratch /tmp/sunturn-vistas/sky] [--quick]

For each moment: the whole sky (equirect, and a dome chart with a debug overlay of constellation
lines and names), the game camera (TECH_SPEC 8: vertical FOV 24.7 deg, 16:9, looking 1.9 deg
down) toward east, south and west, the same lens raised 12 deg (an authored look-up shot), a
contact sheet, the list of what is where (MOMENTS.md, moments.json) and an engine star table.
Pictures are JPEG (q 92); linear float (.npy) and the Blender world (.hdr, 4096 x 2048, facing south)
go to the scratch folder (too big for the repo).
"""
import argparse
import json
import math
import os
from datetime import timedelta

import numpy as np
from PIL import Image, ImageDraw, ImageFont

from . import catalog, ephem, events, outputs, render, tonemap, where

GAME_PITCH = -math.degrees(math.atan2(2.6 - 1.9, 21.0))      # -1.91 deg
LOOKUP_PITCH = 12.0
DIRS = (('E', 90.0), ('S', 180.0), ('W', 270.0))


def moments():
    obs = ephem.Observer()
    ev = events.day_events('2004-10-29', obs)
    sunset = ev['sunset'].replace(second=0, microsecond=0)
    ev12 = events.day_events('2004-12-07', obs)
    dawn = ev12['civil_dawn'].replace(second=0, microsecond=0)
    return [
        ('m1_20041029_0517', '2004-10-29', '05:17', '29 Ekim 2004, 05:17 - ölümün ertesi sabahı / the morning after the death'),
        ('m2_20041029_sunset', '2004-10-29', sunset.strftime('%H:%M'), '29 Ekim 2004, gün batımı / sunset'),
        ('m3_20041029_sunset40', '2004-10-29', (sunset + timedelta(minutes=40)).strftime('%H:%M'),
         '29 Ekim 2004, gün batımından 40 dk sonra / 40 min after sunset'),
        ('m4_20041112_0630', '2004-11-12', '06:30', '12 Kasım 2004, 06:30'),
        ('m5_20041207_0517', '2004-12-07', '05:17', '7 Aralık 2004 (kırkıncı gün / fortieth day), 05:17'),
        ('m6_20041207_dawn', '2004-12-07', dawn.strftime('%H:%M'),
         '7 Aralık 2004, şafak (sivil şafak, güneş -6°) / dawn (civil dawn, sun -6 deg)'),
        ('x1_20041028_0517_eclipse', '2004-10-28', '05:17',
         '28 Ekim 2004, 05:17 - ölüm gecesi: tam ay tutulması / the night of the death: total lunar eclipse'),
    ]


def _font(size=13):
    for f in ('/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf', 'DejaVuSans.ttf'):
        try:
            return ImageFont.truetype(f, size)
        except Exception:
            pass
    return ImageFont.load_default()


def chart_overlay(im, res, state, label=True):
    """Debug overlay on a dome or camera picture: constellation lines, names of the bright, the
    horizon's compass points. Never for the game."""
    proj = res['proj']
    d = ImageDraw.Draw(im, 'RGBA')
    d.font = _font(13)
    cat = catalog.load()
    st = res['stars']
    v = st['dir']
    x, y, ok = proj.project(v)
    for con, i, j in cat.line_segments():
        if st['alt'][i] < -2 and st['alt'][j] < -2:
            continue
        if not (ok[i] and ok[j]):
            continue
        if abs(x[i] - x[j]) > proj.w / 2:
            continue
        d.line([(x[i], y[i]), (x[j], y[j])], fill=(120, 150, 200, 90), width=1)
    if label:
        for con, (en, tr) in catalog.CONSTELLATION_NAMES.items():
            idx = [i for c, i, j in cat.line_segments() if c == con]
            idx = [i for i in idx if ok[i] and st['alt'][i] > 0]
            if not idx:
                continue
            cx, cy = float(np.mean(x[idx])), float(np.mean(y[idx]))
            if 0 <= cx < proj.w and 0 <= cy < proj.h:
                d.text((cx + 6, cy + 6), tr, fill=(150, 175, 215, 150))
        bright = np.nonzero((st['alt'] > 0) & (st['vis'] > 0.5) & (st['mag'] < 1.6))[0]
        for i in bright:
            if ok[i] and 0 <= x[i] < proj.w and 0 <= y[i] < proj.h:
                nm = state.star_name(i)
                nm = ephem.PLANET_NAMES_TR.get(nm, nm)
                d.text((x[i] + 5, y[i] - 14), nm, fill=(220, 215, 190, 170))
        mo = state.moon
        mx, my, mok = proj.project(mo['enu'][None, :])
        if mok[0] and mo['alt'] > 0 and 0 <= mx[0] < proj.w and 0 <= my[0] < proj.h:
            d.text((mx[0] + 8, my[0] + 4), 'Ay / Moon %d%%' % round(100 * mo['illuminated']), fill=(230, 225, 200, 190))
    if proj.kind == 'dome':
        r = proj.r
        c = proj.w / 2.0
        for lab, az in (('K/N', 0), ('D/E', 90), ('G/S', 180), ('B/W', 270)):
            px = c - (r - 14) * math.sin(math.radians(az))
            py = c - (r - 14) * math.cos(math.radians(az))
            d.text((px - 8, py - 6), lab, fill=(200, 200, 200, 200))
    return im


def camera_labels(im, cam, state):
    d = ImageDraw.Draw(im, 'RGBA')
    d.font = _font(12)
    # altitude ticks every 5 deg along the left edge and azimuth along the bottom of the sky
    for alt in range(-10, 60, 5):
        v = ephem.horizontal_to_enu(alt, cam.yaw - cam.hfov / 2 + 0.5)
        x, y, ok = cam.project(v[None, :])
        if ok[0] and 0 <= y[0] < cam.h:
            d.line([(0, y[0]), (8, y[0])], fill=(200, 200, 200, 140))
            d.text((11, y[0] - 6), '%d°' % alt, fill=(200, 200, 200, 140))
    for az in range(0, 360, 5):
        v = ephem.horizontal_to_enu(0.0, az)
        x, y, ok = cam.project(v[None, :])
        if ok[0] and 0 <= x[0] < cam.w and 0 <= y[0] < cam.h:
            d.line([(x[0], y[0]), (x[0], y[0] + 5)], fill=(200, 200, 200, 120))
            if az % 15 == 0:
                d.text((x[0] - 10, y[0] + 7), '%d°' % az, fill=(200, 200, 200, 140))
    return im


def run(out_dir, scratch, quick=False, only=None):
    os.makedirs(out_dir, exist_ok=True)
    os.makedirs(scratch, exist_ok=True)
    eq_w = 1024 if quick else 2048
    dome_w = 600 if quick else 1100
    cam_w, cam_h = (640, 360) if quick else (1280, 720)
    hdr_w = 1024 if quick else 4096
    md = ['# Saatli 2004 - gerçek gökyüzü / the true sky', '',
          'Konum / place: 38.5° K, 27.3° D; saat / time: Türkiye yerel saati (2004: 31 Ekim\'e kadar UTC+3, sonra UTC+2).',
          'Üretildi / made by `python -m sky.moments` (pipeline/sky). Yükseklik = ufuktan derece, azimut = kuzeyden '
          'doğuya derece. / Altitude above the horizon, azimuth from north through east.', '',
          'Göz / eye: karanlığa alışmış göz, 2004 küçük kasaba gökyüzü (zenit 21.2 mag/arcsec²). Fenerli sokakta '
          '(`--lantern`) yalnız ~3.2 kadirden parlak yıldızlar görünür. / dark-adapted eye; with a lantern only stars '
          'brighter than ~3.2.', '']
    js = []
    for key, date, time, title in moments():
        if only and key not in only:
            continue
        state = render.moment_state(date, time)
        ev = events.day_events(date, state.obs)
        info = where.describe(state)
        info['key'], info['title'] = key, title
        js.append(info)
        md += ['## ' + title, '', '`' + key + '`', '', '```', where.text(info, ev), '```', '']
        # whole sky
        res = render.render(state, render.Equirect(eq_w))
        tonemap.to_png(res, os.path.join(out_dir, key + '_sky_equirect.jpg'), state=state)
        np.save(os.path.join(scratch, key + '_sky_equirect.npy'), res['linear'])
        res = render.render(state, render.Dome(dome_w))
        im, _ = tonemap.to_png(res, None, state=state)
        im.save(os.path.join(out_dir, key + '_sky_dome.jpg'), quality=92)
        chart_overlay(im, res, state).save(os.path.join(out_dir, key + '_sky_dome_chart.jpg'), quality=92)
        # cameras
        cams = []
        for tag, pitch in (('game', GAME_PITCH), ('lookup', LOOKUP_PITCH)):
            for dn, az in DIRS:
                cam = render.Camera(az, pitch, 24.7, cam_w, cam_h)
                res = render.render(state, cam)
                im, _ = tonemap.to_png(res, None, state=state)
                name = '%s_cam_%s_%s' % (key, tag, dn)
                im.save(os.path.join(out_dir, name + '.jpg'), quality=92)
                np.save(os.path.join(scratch, name + '.npy'), res['linear'])
                lab = camera_labels(chart_overlay(im.copy(), res, state), cam, state)
                cams.append((tag, dn, im, lab))
        # contact sheet: dome chart + 6 views (labelled)
        sw = cam_w // 2
        sh = cam_h // 2
        sheet = Image.new('RGB', (sh * 3 + sw * 2 + 40, max(sh * 3, sh * 3) + 70), (12, 12, 14))
        dome = Image.open(os.path.join(out_dir, key + '_sky_dome_chart.jpg')).resize((sh * 3, sh * 3), Image.LANCZOS)
        sheet.paste(dome, (0, 60))
        for k, (tag, dn, im, lab) in enumerate(cams):
            col = 0 if tag == 'game' else 1
            row = [d for d, _ in DIRS].index(dn)
            sheet.paste(lab.resize((sw, sh), Image.LANCZOS), (sh * 3 + 20 + col * (sw + 20), 60 + row * sh))
        dr = ImageDraw.Draw(sheet)
        dr.font = _font(14)
        dr.text((10, 8), title, fill=(220, 220, 220))
        dr.text((10, 26), 'sol: tüm gök (kuzey yukarı, doğu solda) | orta: oyun kamerası D/G/B | sağ: aynı objektif 12° yukarı',
                fill=(170, 170, 170))
        dr.text((10, 42), 'left: whole sky (north up, east left) | middle: game camera E/S/W | right: same lens raised 12 deg',
                fill=(170, 170, 170))
        sheet.save(os.path.join(out_dir, key + '_sheet.jpg'), quality=90)
        # the moon up close (3 deg field, north of the sky as it is, zenith up)
        if state.moon['alt'] > 0:
            cam = render.Camera(state.moon['az'], state.moon['alt'], 3.0, 600, 600)
            res = render.render(state, cam)
            im, _ = tonemap.to_png(res, None, state=state)
            im.save(os.path.join(out_dir, key + '_moon_3deg.jpg'), quality=92)
            # and a game-lens view that contains it (horizon low in the frame where possible)
            pitch = max(GAME_PITCH, state.moon['alt'] - 8.0)
            cam = render.Camera(state.moon['az'], pitch, 24.7, cam_w, cam_h)
            res = render.render(state, cam)
            im, _ = tonemap.to_png(res, None, state=state)
            im.save(os.path.join(out_dir, key + '_cam_moon.jpg'), quality=92)
        # Blender world and engine table (facing south)
        outputs.blender_world_image(state, 180.0, width=hdr_w, path_hdr=os.path.join(scratch, key + '_world_facing_S.hdr'))
        outputs.save_engine_table(os.path.join(out_dir, key + '_stars_engine.json'), state, n=300, facing_azimuth=180.0)
        print('done', key, flush=True)
    if not only:
        with open(os.path.join(out_dir, 'MOMENTS.md'), 'w', encoding='utf-8') as f:
            f.write('\n'.join(md) + '\n')
        with open(os.path.join(out_dir, 'moments.json'), 'w', encoding='utf-8') as f:
            json.dump(js, f, ensure_ascii=False, indent=1, default=str)


def main(argv=None):
    here = os.path.dirname(os.path.abspath(__file__))
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--out', default=os.path.join(here, '..', '..', 'previews', 'vistas', 'sky'))
    ap.add_argument('--scratch', default='/tmp/sunturn-vistas/sky')
    ap.add_argument('--quick', action='store_true')
    ap.add_argument('--only', nargs='*')
    a = ap.parse_args(argv)
    run(os.path.abspath(a.out), a.scratch, a.quick, a.only)


if __name__ == '__main__':
    main()
