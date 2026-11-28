"""The skies the story really has: every sky moment of the canon (docs/design/canon.json) re-derived
from pipeline/sky at the canon's place, with what is in or out of the north play frame.

    cd pipeline && python -m vista.canon_skies [--out ../docs/design/vistas/skies_canon.json]

Writes the JSON (every number) and prints the table that VISTAS.md section 5 quotes.  Light CPU (a few
seconds): no picture is rendered.  The moments are the colour script's sixteen beats (COLOUR_SCRIPT.md
section 2), the story days that show a sky (STORY_V3, FINALE), the four vista pictures of round 3, and the
real calendar's gifts (checked, not assumed).
"""
import argparse
import json
import math
import os
from datetime import timedelta

from sky import ephem, events, render, timescale

LAT, LON = 38.45, 27.35          # canon.json place
RIDGE_E = 1.05                   # canon: apparent altitude of the low east (fitted to his 06.58)

# The north play camera (TECH_SPEC 8): yaw 0, vfov 24.7, 16:9, pitch -1.91 -> az -21..+21, alt -14.3..+10.4
PLAY = dict(az=(-21.0, 21.0), alt=(-14.3, 10.4))
# KF1 Frame B (LOOK_FRAME_BRIEF 5): yaw 0, vfov 22, 2.39:1, pitch 8 -> az -24.9..+24.9, alt -3..+19
FRAMEB = dict(az=(-24.9, 24.9), alt=(-3.0, 19.0))

MOMENTS = [
    # id, date, time, what (story / beat), group
    ('death', '2004-10-05', '18:47', 'his death: that day\'s seen sunset; the lantern keeps 18:47', 'story'),
    ('burial', '2004-10-06', '13:00', 'burial after the noon prayer (day 1)', 'story'),
    ('CS01', '2004-10-07', '05:17', 'P1-P2 arrival (day 2) - picture A, KF1\'s backdrop', 'beat'),
    ('CS02', '2004-10-07', '05:31', 'P Son Tur: his six lamps', 'beat'),
    ('B_gurup', '2004-10-07', '18:44', 'the first gurup of the game (slice: after 18:44): sun on the sea line, 3 min before his hour - picture B', 'picture'),
    ('B_lantern', '2004-10-07', '18:47', 'his hour on the second evening: the sun 3 min gone', 'story'),
    ('C_morning', '2004-10-08', '07:35', 'the üçü morning, same terrace as B - picture C', 'picture'),
    ('CS03', '2004-10-08', '13:00', '3.1 mevlit at noon', 'beat'),
    ('CS04', '2004-10-08', '18:31', '3.3 the cover (gurup)', 'beat'),
    ('CS05', '2004-10-08', '21:05', '3.4 outside stair (early night)', 'beat'),
    ('CS07', '2004-10-10', '08:35', '4.1/5.1 morning', 'beat'),
    ('CS08', '2004-10-12', '18:56', '7.1 yedisi, gurup seam (sighting 2 in the lokma smoke)', 'beat'),
    ('CS09', '2004-10-14', '00:05', '10.1 Hayri\'s patrol, midnight', 'beat'),
    ('CS10', '2004-10-15', '03:50', 'first sahur (drum 03:30)', 'beat'),
    ('crescent15', '2004-10-15', '18:52', 'first evening of Ramazan, 20 min after sunset: is the crescent there?', 'gift'),
    ('crescent16', '2004-10-16', '18:50', 'second evening, 20 min after sunset: the first crescent', 'gift'),
    ('crescent17', '2004-10-17', '18:49', 'third evening: the crescent unmistakable', 'gift'),
    ('CS11', '2004-10-21', '18:20', 'day 16, first rain (overcast)', 'beat'),
    ('CS12', '2004-10-25', '18:34', 'Meliha (shiver 3), gurup seam', 'beat'),
    ('eclipse_0430', '2004-10-28', '04:30', 'sahur of 28 Oct: the full moon before the eclipse', 'gift'),
    ('eclipse_0545', '2004-10-28', '05:45', 'sahur ends near imsak: the moon copper, low over the sea', 'gift'),
    ('eclipse_0630', '2004-10-28', '06:30', 'totality near its end, the moon nearer the sea, dawn coming from the east', 'gift'),
    ('CS13', '2004-10-31', '05:17', '27.2 the belfry, clocks back (EET) - sighting 4', 'beat'),
    ('venjup_1105', '2004-11-05', '06:00', 'Venus and Jupiter together before dawn', 'gift'),
    ('kadir', '2004-11-09', '22:00', 'Kadir night (27 Ramazan)', 'story'),
    ('arife_sunset', '2004-11-13', '16:59', 'arife (day 39): the last iftar at the real sunset', 'story'),
    ('CS14', '2004-11-13', '19:10', '39.5 the putting-out', 'beat'),
    ('kirk_0440', '2004-11-14', '04:40', '40.2 the girl on the bench; no moon; Venus, Jupiter, Mars over the low east', 'story'),
    ('kirk_0545', '2004-11-14', '05:45', '40.6 she fits the crank (the winding drives the dawn)', 'story'),
    ('CS15', '2004-11-14', '06:58', '40.6 the rim clears the low east - picture D (belfry, east)', 'beat'),
    ('CS16', '2004-11-14', '07:35', '40.9 the door, Bayram morning', 'beat'),
    ('kirk_dusk', '2004-11-14', '17:20', 'epilogue at his step (if she goes): the new crescent of Sevval', 'gift'),
]


def twilight(alt):
    if alt > 6:
        return 'day'
    if alt > -0.833:
        return 'golden (sun up, < 6 deg)'
    if alt > -6:
        return 'civil twilight'
    if alt > -12:
        return 'nautical twilight'
    if alt > -18:
        return 'astronomical twilight'
    return 'night'


def in_frame(alt, az, fr):
    a = (az + 180.0) % 360.0 - 180.0
    return fr['az'][0] <= a <= fr['az'][1] and fr['alt'][0] <= alt <= fr['alt'][1]


def side(az, alt):
    """Where a body is for the north camera: left (west half), right (east half), behind (south)."""
    if alt < -0.5:
        return 'below'
    a = (az + 180.0) % 360.0 - 180.0
    if abs(a) <= 21:
        return 'IN FRAME (north)'
    if abs(a) >= 90:
        return 'behind-%s' % ('right (SE)' if a > 0 else 'left (SW)')
    return 'off-frame %s' % ('right (E)' if a > 0 else 'left (W)')


def moment(mid, date, time, what, group):
    st = render.moment_state(date, time, LAT, LON)
    su, mo = st.sun, st.moon
    pl = []
    for name, p in st.planets.items():
        if p['alt'] > 0.5:
            pl.append(dict(name=name, mag=round(p['mag'], 1), alt=round(p['alt'], 1), az=round(p['az'], 1),
                           north_frame=in_frame(p['alt'], p['az'], PLAY)))
    ev = events.day_events(date, st.obs)
    stars = []
    S = st.stars()
    import numpy as np
    for i in np.nonzero((S['alt'] > 0) & (S['vis'] > 0.5) & (S['mag'] < 2.6))[0]:
        if S['kinds'][i] == 'star' and in_frame(float(S['alt'][i]), float(S['az'][i]), FRAMEB):
            stars.append('%s %.1f (%+.0f/%03.0f)' % (st.star_name(i), float(S['mag'][i]), float(S['alt'][i]), float(S['az'][i])))
    return dict(stars_in_frameB=stars,
        id=mid, group=group, date=date, time=time, what=what,
        utc=st.m.utc.strftime('%Y-%m-%d %H:%M'),
        weekday=timescale.parse_local(date, time).strftime('%a'),
        sun=dict(alt=round(su['alt'], 2), az=round(su['az'], 1), twilight=twilight(su['alt']),
                 for_north_camera=side(su['az'], su['alt'])),
        moon=dict(alt=round(mo['alt'], 1), az=round(mo['az'], 1), illuminated=round(mo['illuminated'], 3),
                  waxing=bool(mo['waxing']), phase=mo['phase_en'], eclipse=mo['eclipse'],
                  for_north_camera=side(mo['az'], mo['alt']),
                  elong_from_sun=round(math.degrees(math.acos(max(-1.0, min(1.0, float(su['enu'] @ mo['enu']))))), 1)),
        planets=pl,
        day=dict((k, events.fmt(ev[k])) for k in ('nautical_dawn', 'civil_dawn', 'sunrise', 'solar_noon',
                                                   'sunset', 'civil_dusk', 'nautical_dusk', 'moonrise', 'moonset')),
    )


def ridge_sunrise(date, ridge=RIDGE_E):
    """Local minute when the sun's upper limb clears the low east at `ridge` degrees apparent."""
    obs = ephem.Observer(LAT, LON)
    start = timescale.local_to_utc(timescale.parse_local(date, '05:00'))
    for k in range(0, 240):
        u = start + timedelta(minutes=k)
        s = ephem.sun_state(timescale.Moment(u), obs)
        if s['alt'] + s['semidiameter'] >= ridge:
            return timescale.utc_to_local(u).strftime('%H:%M'), round(s['az'], 1)
    return None, None


def eclipse_contacts(date='2004-10-28'):
    """Minutes (local) of the umbral phases on the eclipse morning, and the moon's place at each."""
    obs = ephem.Observer(LAT, LON)
    start = timescale.local_to_utc(timescale.parse_local(date, '03:30'))
    rows, last = [], None
    for k in range(0, 300):
        u = start + timedelta(minutes=k)
        mo = ephem.moon_state(timescale.Moment(u), obs)
        e = mo['eclipse'] or 'none'
        if e != last:
            su = ephem.sun_state(timescale.Moment(u), obs)
            rows.append(dict(local=timescale.utc_to_local(u).strftime('%H:%M'), phase=e,
                             moon_alt=round(mo['alt'], 1), moon_az=round(mo['az'], 1), sun_alt=round(su['alt'], 1)))
            last = e
    return rows


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__)
    here = os.path.dirname(os.path.abspath(__file__))
    ap.add_argument('--out', default=os.path.join(here, '..', '..', 'docs', 'design', 'vistas', 'skies_canon.json'))
    a = ap.parse_args(argv)
    rows = [moment(*m) for m in MOMENTS]
    sunrises = {d: ridge_sunrise(d) for d in ('2004-10-07', '2004-10-08', '2004-10-12', '2004-10-31',
                                               '2004-11-13', '2004-11-14')}
    ecl = eclipse_contacts()
    data = dict(place=dict(lat=LAT, lon=LON, ridge_east_deg=RIDGE_E), frames=dict(play=PLAY, kf1_frameB=FRAMEB),
                moments=rows, ridge_sunrises=sunrises, eclipse_2004_10_28=ecl,
                source='pipeline/vista/canon_skies.py on pipeline/sky (<= 2 min vs JPL Horizons)')
    with open(a.out, 'w') as f:
        json.dump(data, f, ensure_ascii=False, indent=1)
    for r in rows:
        s, m = r['sun'], r['moon']
        pl = ', '.join('%s %.1f %+.0f/%03.0f%s' % (p['name'], p['mag'], p['alt'], p['az'], '*' if p['north_frame'] else '')
                       for p in r['planets'])
        print('%-13s %s %s %s | sun %+6.1f az %5.1f %-22s %-18s | moon %3d%% %s %+5.1f az %5.1f %-18s %s | %s'
              % (r['id'], r['weekday'], r['date'], r['time'], s['alt'], s['az'], s['twilight'], s['for_north_camera'],
                 round(100 * m['illuminated']), 'wax' if m['waxing'] else 'wan', m['alt'], m['az'],
                 m['for_north_camera'], (m['eclipse'] or ''), pl))
    print('ridge sunrises (rim over %.2f deg):' % RIDGE_E, sunrises)
    print('eclipse:', ecl)
    for d in ('2004-10-05', '2004-10-07', '2004-10-08', '2004-10-12', '2004-10-15', '2004-10-25', '2004-11-13', '2004-11-14'):
        st = render.moment_state(d, '12:00', LAT, LON)
        ev = events.day_events(d, st.obs)
        su = ephem.sun_state(timescale.Moment(timescale.local_to_utc(ev['sunset'])), st.obs)
        sr = ephem.sun_state(timescale.Moment(timescale.local_to_utc(ev['sunrise'])), st.obs)
        print('%s sunrise %s az %.1f | sunset %s az %.1f | noon %s alt %.1f' % (
            d, events.fmt(ev['sunrise']), sr['az'], events.fmt(ev['sunset']), su['az'], events.fmt(ev['solar_noon']),
            ev['sun_max_alt']))


if __name__ == '__main__':
    main()
