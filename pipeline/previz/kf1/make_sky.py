"""Compute the real sky of KF1 (Saatli, 05:17 local = 02:17 UTC on 2026-10-05, the brief's "early
October"; latitude 38.45 N, longitude 27.15 E, a town on the Aegean coast of Anatolia) and write
sky_kf1.json: every star to magnitude 5.8 above the horizon as (azimuth from north toward east,
altitude, magnitude, B-V), and the Milky Way outline polygons as (az, alt) lists.

Source data (downloaded, read as data only): d3-celestial by Olaf Frohn (BSD licence),
data/stars.6.json (Hipparcos stars to magnitude 6: RA, Dec J2000, V, B-V) and data/mw.json (Milky Way
outlines). Method: Julian date -> Greenwich mean sidereal time (IAU 1982 series, Meeus 12.4) -> local
sidereal time -> hour angle -> alt / az (Meeus 13.5, 13.6). Precession J2000 -> 2026.8 (about 0.37
degrees) and refraction are ignored: smaller than a star's drawn size.
usage: python make_sky.py <stars.6.json> <mw.json>
"""
import datetime
import json
import math
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
WHEN = datetime.datetime(2026, 10, 5, 2, 17, 0)      # UTC
LAT, LON = 38.45, 27.15


def jd(dt):
    a = (14 - dt.month) // 12
    y = dt.year + 4800 - a
    m = dt.month + 12 * a - 3
    jdn = dt.day + (153 * m + 2) // 5 + 365 * y + y // 4 - y // 100 + y // 400 - 32045
    return jdn + (dt.hour - 12) / 24.0 + dt.minute / 1440.0 + dt.second / 86400.0


def altaz(ra_deg, dec_deg, lst_deg, lat_deg=LAT):
    H = math.radians((lst_deg - ra_deg) % 360.0)
    d, p = math.radians(dec_deg), math.radians(lat_deg)
    alt = math.asin(math.sin(p) * math.sin(d) + math.cos(p) * math.cos(d) * math.cos(H))
    az = math.atan2(-math.cos(d) * math.sin(H), math.sin(d) * math.cos(p) - math.cos(d) * math.sin(p) * math.cos(H))
    return math.degrees(az) % 360.0, math.degrees(alt)


def main():
    stars_path, mw_path = sys.argv[1], sys.argv[2]
    J = jd(WHEN)
    T = (J - 2451545.0) / 36525.0
    gmst = (280.46061837 + 360.98564736629 * (J - 2451545.0) + 0.000387933 * T * T - T ** 3 / 38710000.0) % 360.0
    lst = (gmst + LON) % 360.0
    with open(stars_path) as f:
        data = json.load(f)
    stars = []
    for ft in data['features']:
        ra, dec = ft['geometry']['coordinates']
        mag = ft['properties']['mag']
        if mag > 5.8:
            continue
        try:
            bv = float(ft['properties'].get('bv') or 0.6)
        except ValueError:
            bv = 0.6
        az, alt = altaz(ra % 360.0, dec, lst)
        if alt > -2.0:
            stars.append([round(az, 3), round(alt, 3), mag, round(bv, 3), ft.get('id')])
    with open(mw_path) as f:
        mw = json.load(f)
    polys = []
    for ft in mw['features']:
        lev = ft['id']
        g = ft['geometry']
        rings = []
        if g['type'] == 'MultiPolygon':
            for poly in g['coordinates']:
                rings += poly
        else:
            rings = g['coordinates']
        for ring in rings:
            pts = []
            for ra, dec in ring[::2]:
                az, alt = altaz(ra % 360.0, dec, lst)
                pts.append([round(az, 2), round(alt, 2)])
            polys.append({'level': lev, 'pts': pts})
    named = {32349: 'Sirius', 27989: 'Betelgeuse', 21421: 'Aldebaran', 24608: 'Capella', 91262: 'Vega', 102098: 'Deneb',
             37826: 'Pollux', 49669: 'Regulus', 11767: 'Polaris', 54061: 'Dubhe', 67301: 'Alkaid', 17702: 'Pleiades (Alcyone)'}
    notable = {named[s[4]]: {'az': s[0], 'alt': s[1], 'mag': s[2]} for s in stars if s[4] in named}
    out = {'about': __doc__.strip().splitlines()[0], 'utc': WHEN.isoformat() + 'Z', 'lat': LAT, 'lon': LON,
           'lst_deg': round(lst, 4), 'source': 'd3-celestial (Olaf Frohn, BSD): stars.6.json, mw.json (Hipparcos)',
           'notable': notable, 'stars': stars, 'milky_way': polys,
           'facing': 'scene +Z = north, +X = east (the town faces west: the sea is screen left)'}
    with open(os.path.join(HERE, 'sky_kf1.json'), 'w') as f:
        json.dump(out, f, separators=(',', ':'))
    print('lst %.2f deg; %d stars above the horizon; %d Milky Way rings' % (lst, len(stars), len(polys)))
    for k, v in sorted(notable.items(), key=lambda kv: -kv[1]['alt']):
        print('  %-20s az %6.1f alt %6.1f mag %.2f' % (k, v['az'], v['alt'], v['mag']))


if __name__ == '__main__':
    main()
