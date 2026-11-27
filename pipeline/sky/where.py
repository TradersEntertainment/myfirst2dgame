"""What is where in the sky at one moment - the list artists place things by.

    python -m sky.where 2004-10-29 05:17 [--lat 38.5 --lon 27.3 --utc-offset 3] [--lantern] [--json]
"""
import argparse
import json
import math

import numpy as np

from . import ephem, events, model, render, timescale

COMPASS_TR = ['K', 'KKD', 'KD', 'DKD', 'D', 'DGD', 'GD', 'GGD', 'G', 'GGB', 'GB', 'BGB', 'B', 'BKB', 'KB', 'KKB']
COMPASS_EN = ['N', 'NNE', 'NE', 'ENE', 'E', 'ESE', 'SE', 'SSE', 'S', 'SSW', 'SW', 'WSW', 'W', 'WNW', 'NW', 'NNW']


def compass(az, tr=False):
    k = int((az % 360) / 22.5 + 0.5) % 16
    return (COMPASS_TR if tr else COMPASS_EN)[k]


def clock_angle(deg):
    """Bright-limb direction from the zenith as a clock-face hour (12 = up, 3 = right... as seen)."""
    # bright_limb_from_zenith is measured from up toward the EAST (= left when facing the moon from
    # the northern hemisphere toward the south). Convert to a clock read on the picture.
    h = (-deg / 30.0) % 12
    return 12 if round(h) == 0 else int(round(h))


def describe(state, n_stars=5):
    st = state.stars()
    su, mo = state.sun, state.moon
    out = dict(utc=state.m.utc.strftime('%Y-%m-%d %H:%M'),
               local=timescale.utc_to_local(state.m.utc).strftime('%Y-%m-%d %H:%M'),
               sun=dict(alt=round(su['alt'], 2), az=round(su['az'], 1)),
               moon=dict(alt=round(mo['alt'], 2), az=round(mo['az'], 1), phase_en=mo['phase_en'],
                         phase_tr=mo['phase_tr'], illuminated=round(mo['illuminated'], 3),
                         waxing=mo['waxing'], diameter_deg=round(2 * mo['semidiameter'], 3),
                         bright_limb_from_zenith_deg=round(mo['bright_limb_from_zenith'], 1),
                         bright_limb_clock=clock_angle(mo['bright_limb_from_zenith']),
                         magnitude=round(mo['magnitude'], 2), eclipse=mo['eclipse']))
    up = np.nonzero((st['alt'] > 0) & (st['vis'] > 0.5))[0]
    order = up[np.argsort(st['mag_obs'][up])]
    stars = [i for i in order if st['kinds'][i] == 'star'][:n_stars]
    out['stars'] = [dict(name=state.star_name(i), mag=round(float(st['mag'][i]), 2),
                         alt=round(float(st['alt'][i]), 1), az=round(float(st['az'][i]), 1),
                         compass=compass(st['az'][i])) for i in stars]
    out['planets'] = [dict(name=n, name_tr=p['name_tr'], mag=round(p['mag'], 1), alt=round(p['alt'], 1),
                           az=round(p['az'], 1), compass=compass(p['az']),
                           visible=bool(p['alt'] > 0 and st['vis'][len(st['names']) - 4 + k] > 0.5))
                      for k, (n, p) in enumerate(state.planets.items())]
    zen = state.sky_rgb(np.array([[0.0, 0.0, 1.0]]))[0] @ model.LUM
    out['zenith_nits'] = float('%.3g' % zen)
    out['zenith_mag_arcsec2'] = round(float(model.nits_to_mag_arcsec2(zen)), 2)
    out['nelm_zenith'] = round(float(model.limiting_magnitude(max(zen, state.set.adaptation_nits()))), 2)
    out['stars_visible'] = int(len(up))
    # galactic centre and anticentre
    for key, (l, b) in (('galactic_centre', (0.0, 0.0)), ('galactic_anticentre', (180.0, 0.0)),
                        ('cygnus_milky_way', (75.0, 0.0))):
        g = np.array([math.cos(math.radians(b)) * math.cos(math.radians(l)),
                      math.cos(math.radians(b)) * math.sin(math.radians(l)), math.sin(math.radians(b))])
        v = (ephem.GAL_FROM_J2000.T @ g) @ ephem.precession_matrix(state.m).T @ state.eq2enu.T
        a, z = ephem.enu_to_horizontal(v)
        out[key] = dict(alt=round(float(a), 1), az=round(float(z), 1))
    return out


def text(d, ev=None):
    L = []
    L.append('%s (yerel / local)  =  %s UTC' % (d['local'], d['utc']))
    s = d['sun']
    L.append('Güneş / Sun: yükseklik %.1f°, azimut %.1f° (%s)' % (s['alt'], s['az'], compass(s['az'])))
    m = d['moon']
    if m['alt'] > -0.5:
        L.append('Ay / Moon: %s / %s, %%%d aydınlık, yükseklik %.1f°, azimut %.1f° (%s), çap %.2f°, '
                 'aydınlık kenar saat %d yönünde (zenitten %.0f°)%s'
                 % (m['phase_tr'], m['phase_en'], round(100 * m['illuminated']), m['alt'], m['az'], compass(m['az']),
                    m['diameter_deg'], m['bright_limb_clock'], m['bright_limb_from_zenith_deg'],
                    (', TUTULMA / ECLIPSE: ' + m['eclipse']) if m['eclipse'] else ''))
    else:
        L.append('Ay / Moon: ufkun altında / below the horizon (%s, %%%d, yükseklik %.1f°, azimut %.0f°)'
                 % (m['phase_tr'], round(100 * m['illuminated']), m['alt'], m['az']))
    vis = [p for p in d['planets'] if p['visible']]
    if vis:
        L.append('Gezegenler / Planets: ' + '; '.join('%s %.1f mag, yük. %.1f°, az. %.0f° (%s)'
                                                      % (p['name_tr'], p['mag'], p['alt'], p['az'], p['compass'])
                                                      for p in vis))
    else:
        L.append('Gezegenler / Planets: görünür gezegen yok / none visible')
    if d['stars']:
        L.append('En parlak 5 yıldız / brightest 5 stars: ' + '; '.join(
            '%s (%.1f) yük. %.0f° az. %.0f° %s' % (x['name'], x['mag'], x['alt'], x['az'], x['compass'])
            for x in d['stars']))
    else:
        L.append('Yıldız yok (gökyüzü çok aydınlık) / no stars visible yet')
    L.append('Zenit parlaklığı / zenith: %.3g nit = %.2f mag/arcsec², çıplak göz sınırı / NELM %.1f, '
             'görünen yıldız / stars visible: %d' % (d['zenith_nits'], d['zenith_mag_arcsec2'], d['nelm_zenith'],
                                                     d['stars_visible']))
    gc, ga = d['galactic_centre'], d['galactic_anticentre']
    L.append('Samanyolu / Milky Way: merkez yük. %.0f° az. %.0f°; karşı-merkez yük. %.0f° az. %.0f°'
             % (gc['alt'], gc['az'], ga['alt'], ga['az']))
    if ev:
        L.append('Gün / day: astr. şafak %s, den. şafak %s, sivil şafak %s, gün doğumu %s, öğle %s, gün batımı %s, '
                 'sivil %s, den. %s, astr. alacakaranlık sonu %s; ay doğuşu %s, ay batışı %s'
                 % tuple(events.fmt(ev[k]) for k in ('astronomical_dawn', 'nautical_dawn', 'civil_dawn', 'sunrise',
                                                     'solar_noon', 'sunset', 'civil_dusk', 'nautical_dusk',
                                                     'astronomical_dusk', 'moonrise', 'moonset')))
    return '\n'.join(L)


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('date')
    ap.add_argument('time')
    ap.add_argument('--lat', type=float, default=38.5)
    ap.add_argument('--lon', type=float, default=27.3)
    ap.add_argument('--utc-offset', type=float, default=None, help='fixed offset; default: Turkish civil time')
    ap.add_argument('--lantern', action='store_true', help='eye adapted to a lantern-lit street')
    ap.add_argument('--json', action='store_true')
    a = ap.parse_args(argv)
    settings = model.SkySettings(adaptation='lantern' if a.lantern else 'dark')
    state = render.moment_state(a.date, a.time, a.lat, a.lon, a.utc_offset, settings)
    d = describe(state)
    if a.json:
        print(json.dumps(d, ensure_ascii=False, indent=1, default=str))
    else:
        print(text(d, events.day_events(a.date, state.obs, a.utc_offset)))


if __name__ == '__main__':
    main()
