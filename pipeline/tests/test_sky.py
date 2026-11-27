"""Tests of the true-sky tool (pipeline/sky). Plain unittest, no network, < 60 s.

    cd pipeline && /opt/sunturn/venv/bin/python -m unittest tests.test_sky -v
    (or: /opt/sunturn/venv/bin/python pipeline/tests/test_sky.py)

References (all fetched once, the numbers are written here; nothing is downloaded by the tests):
- JPL Horizons (ssd.jpl.nasa.gov/api/horizons.api, fetched 2026-11-27): topocentric apparent,
  AIRLESS azimuth/elevation of the Sun, Moon, Venus, Mars, Jupiter and Saturn for an observer at
  27.3 E, 38.5 N, 0 m; Moon illuminated fraction and angular diameter. Rise/set and twilight
  minutes from Horizons' solar-presence flags at 1-minute steps (refracted).
- New and full moons of 2004: F. Espenak, "Phases of the Moon 2001-2100"
  (astropixels.com/ephemeris/phasescat/phases2001.html; also eclipse.gsfc.nasa.gov): UT times.
  28 Oct 2004 03:07 is marked 't': a total lunar eclipse.
- J2000 positions of Sirius and Betelgeuse: the Yale Bright Star Catalogue (as used) and the
  well-known values (Sirius 06h45m08.9s -16d42m58s; Betelgeuse 05h55m10.3s +07d24m25s).
- Equinoxes and solstices of 2004 (UT): 20 Mar 06:49, 21 Jun 00:57, 22 Sep 16:30, 21 Dec 12:42
  (USNO "Earth's Seasons"); at those instants the Sun's declination is 0, +23.44, 0, -23.44 deg.
"""
import math
import os
import sys
import tempfile
import unittest
from datetime import datetime, timedelta

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.dirname(HERE))

import numpy as np  # noqa: E402

from sky import catalog, ephem, events, model, outputs, render, timescale, tonemap  # noqa: E402

SAATLI = ephem.Observer(38.5, 27.3)

# (body, UT, azimuth, elevation (airless, topocentric), illuminated %, angular diameter ")
HORIZONS = [
    ('sun', '1990-Apr-19 00:00:00.000', 33.231371484, -34.240989461, 100.00000, 1910.181),
    ('sun', '2000-Jan-01 12:00:00.000', 206.612676741, 23.644799929, 100.00000, 1951.024),
    ('sun', '2004-Mar-20 06:00:00.000', 106.504094433, 19.631150241, 100.00000, 1926.207),
    ('sun', '2004-Jun-21 12:00:00.000', 244.417927812, 62.660122823, 100.00000, 1887.697),
    ('sun', '2004-Oct-28 03:04:00.019', 92.771024580, -18.004725290, 100.00000, 1931.105),
    ('sun', '2004-Oct-29 02:17:00.010', 85.680168092, -27.371226665, 100.00000, 1931.590),
    ('sun', '2004-Oct-29 15:29:59.971', 255.492380892, -3.805754378, 100.00000, 1931.904),
    ('sun', '2004-Nov-12 04:30:00.000', 109.278023010, -4.396970673, 100.00000, 1938.316),
    ('sun', '2004-Dec-07 03:17:00.038', 101.761312999, -22.421471321, 100.00000, 1947.345),
    ('sun', '2004-Dec-07 20:44:59.971', 308.005252073, -67.118139501, 100.00000, 1947.480),
    ('sun', '2004-Dec-21 18:00:00.000', 266.766922571, -35.545832606, 100.00000, 1950.242),
    ('sun', '2026-Nov-27 19:59:59.971', 295.615739703, -59.268520615, 100.00000, 1944.237),
    ('moon', '1990-Apr-19 00:00:00.000', 113.855254971, -1.883648969, 42.47038, 1847.942),
    ('moon', '2000-Jan-01 12:00:00.000', 258.564506051, -4.048286811, 23.35271, 1779.320),
    ('moon', '2004-Mar-20 06:00:00.000', 116.370562210, 18.442049377, 0.67430, 1872.483),
    ('moon', '2004-Jun-21 12:00:00.000', 132.531008976, 67.968963112, 12.09684, 1811.915),
    ('moon', '2004-Oct-28 03:04:00.019', 273.048267494, 17.163186934, 99.99403, 1838.613),
    ('moon', '2004-Oct-29 02:17:00.010', 263.145810305, 37.692243868, 99.16186, 1832.116),
    ('moon', '2004-Oct-29 15:29:59.971', 59.646824494, -4.723517212, 97.57180, 1803.249),
    ('moon', '2004-Nov-12 04:30:00.000', 112.550335621, -0.706051994, 0.18551, 1954.437),
    ('moon', '2004-Dec-07 03:17:00.038', 131.080042770, 35.999690672, 28.70953, 1891.608),
    ('moon', '2004-Dec-07 20:44:59.971', 55.977306531, -44.713680586, 21.93954, 1873.609),
    ('moon', '2004-Dec-21 18:00:00.000', 166.419983384, 64.668863557, 79.48306, 1841.433),
    ('moon', '2026-Nov-27 19:59:59.971', 76.445739641, 22.536915396, 84.83419, 1990.781),
    ('venus', '1990-Apr-19 00:00:00.000', 82.420001165, -20.389427676, 58.96891, 19.96402),
    ('venus', '2000-Jan-01 12:00:00.000', 241.850432741, 4.742416005, 75.80631, 14.67013),
    ('venus', '2004-Mar-20 06:00:00.000', 64.803308252, -0.879778680, 56.03775, 21.34396),
    ('venus', '2004-Jun-21 12:00:00.000', 258.567834645, 44.803318197, 5.84086, 53.00072),
    ('venus', '2004-Oct-28 03:04:00.019', 101.682650232, 17.063196066, 78.92112, 13.70325),
    ('venus', '2004-Oct-29 02:17:00.010', 94.335710859, 7.585694393, 79.20820, 13.63650),
    ('venus', '2004-Oct-29 15:29:59.971', 288.332529942, -19.934012703, 79.37248, 13.59876),
    ('venus', '2004-Nov-12 04:30:00.000', 121.448060241, 26.362525034, 83.12832, 12.77001),
    ('venus', '2004-Dec-07 03:17:00.038', 112.626227700, 2.771745250, 88.91582, 11.62067),
    ('venus', '2004-Dec-07 20:44:59.971', 20.771920380, -66.248203253, 89.06379, 11.59272),
    ('venus', '2004-Dec-21 18:00:00.000', 289.422838236, -53.534815118, 91.65572, 11.11899),
    ('venus', '2026-Nov-27 19:59:59.971', 18.234133945, -59.588712405, 25.07973, 41.15216),
    ('mars', '1990-Apr-19 00:00:00.000', 96.230018359, -13.721236038, 89.43949, 5.788093),
    ('mars', '2000-Jan-01 12:00:00.000', 152.942863069, 34.102778205, 92.65059, 5.063244),
    ('mars', '2004-Mar-20 06:00:00.000', 53.722767695, -9.054887804, 91.95905, 5.118642),
    ('mars', '2004-Jun-21 12:00:00.000', 168.641044975, 72.887344405, 97.86488, 3.775026),
    ('mars', '2004-Oct-28 03:04:00.019', 96.260843072, -4.046699925, 99.42710, 3.632925),
    ('mars', '2004-Oct-29 02:17:00.010', 89.418260733, -13.094492286, 99.40082, 3.637531),
    ('mars', '2004-Oct-29 15:29:59.971', 268.679890006, -10.926370146, 99.38577, 3.640200),
    ('mars', '2004-Nov-12 04:30:00.000', 116.597591663, 13.695035226, 98.95108, 3.715228),
    ('mars', '2004-Dec-07 03:17:00.038', 113.981404684, 2.890615405, 97.85929, 3.903833),
    ('mars', '2004-Dec-07 20:44:59.971', 24.679999575, -66.586985237, 97.82216, 3.910302),
    ('mars', '2004-Dec-21 18:00:00.000', 301.499020383, -59.650873938, 97.05608, 4.047197),
    ('mars', '2026-Nov-27 19:59:59.971', 60.512201919, -13.440794171, 89.74905, 7.771171),
    ('jupiter', '1990-Apr-19 00:00:00.000', 320.674224694, -16.924529751, 99.20838, 35.77727),
    ('jupiter', '2000-Jan-01 12:00:00.000', 91.839079757, 16.188002624, 99.07607, 42.66147),
    ('jupiter', '2004-Mar-20 06:00:00.000', 305.211705480, -24.971924238, 99.91853, 44.15822),
    ('jupiter', '2004-Jun-21 12:00:00.000', 113.491874895, 38.333957163, 99.20674, 34.77556),
    ('jupiter', '2004-Oct-28 03:04:00.019', 99.711052980, 9.227814085, 99.81538, 31.26323),
    ('jupiter', '2004-Oct-29 02:17:00.010', 92.842916461, 0.645628409, 99.80609, 31.30050),
    ('jupiter', '2004-Oct-29 15:29:59.971', 281.928431729, -17.466664288, 99.80077, 31.32211),
    ('jupiter', '2004-Nov-12 04:30:00.000', 125.835787380, 32.623274741, 99.65489, 31.95777),
    ('jupiter', '2004-Dec-07 03:17:00.038', 129.231619613, 32.845724051, 99.36926, 33.64990),
    ('jupiter', '2004-Dec-07 20:44:59.971', 58.958449639, -39.059048099, 99.36177, 33.70907),
    ('jupiter', '2004-Dec-21 18:00:00.000', 22.045819976, -54.810608390, 99.24186, 34.94847),
    ('jupiter', '2026-Nov-27 19:59:59.971', 63.566808376, -10.314801810, 99.15487, 38.79280),
    ('saturn', '1990-Apr-19 00:00:00.000', 123.211471860, 6.345547203, 99.74894, 16.77724),
    ('saturn', '2000-Jan-01 12:00:00.000', 79.457200933, 7.038140506, 99.78470, 19.20703),
    ('saturn', '2004-Mar-20 06:00:00.000', 18.967612441, -26.307346394, 99.69943, 18.73649),
    ('saturn', '2004-Jun-21 12:00:00.000', 214.638214349, 71.090436658, 99.98109, 16.58027),
    ('saturn', '2004-Oct-28 03:04:00.019', 153.585702763, 70.432344536, 99.70336, 18.75176),
    ('saturn', '2004-Oct-29 02:17:00.010', 130.421312120, 65.161936798, 99.70495, 18.78530),
    ('saturn', '2004-Oct-29 15:29:59.971', 358.697769688, -30.894757056, 99.70593, 18.80429),
    ('saturn', '2004-Nov-12 04:30:00.000', 240.248154693, 60.613195469, 99.74528, 19.27289),
    ('saturn', '2004-Dec-07 03:17:00.038', 248.800422443, 55.704484917, 99.87126, 20.04506),
    ('saturn', '2004-Dec-07 20:44:59.971', 89.030601647, 33.536745447, 99.87524, 20.06407),
    ('saturn', '2004-Dec-21 18:00:00.000', 73.455069950, 13.078875021, 99.94539, 20.36992),
    ('saturn', '2026-Nov-27 19:59:59.971', 218.135760246, 45.613798067, 99.80433, 18.77760),
]


def sep_deg(alt1, az1, alt2, az2):
    a = ephem.horizontal_to_enu(alt1, az1)
    b = ephem.horizontal_to_enu(alt2, az2)
    return math.degrees(math.acos(max(-1.0, min(1.0, float(a @ b)))))


def moment(s):
    return timescale.Moment(datetime.strptime(s, '%Y-%b-%d %H:%M:%S.%f'))


class TestTime(unittest.TestCase):
    def test_turkey_2004(self):
        self.assertEqual(timescale.local_to_utc(datetime(2004, 10, 29, 5, 17)), datetime(2004, 10, 29, 2, 17))
        self.assertEqual(timescale.local_to_utc(datetime(2004, 11, 12, 6, 30)), datetime(2004, 11, 12, 4, 30))
        self.assertEqual(timescale.local_to_utc(datetime(2004, 12, 7, 5, 17)), datetime(2004, 12, 7, 3, 17))
        self.assertEqual(timescale.turkey_offset_hours_utc(datetime(2004, 10, 30, 22, 59)), 3.0)
        self.assertEqual(timescale.turkey_offset_hours_utc(datetime(2004, 10, 30, 23, 1)), 2.0)

    def test_turkey_rule_matches_tzdata(self):
        try:
            from zoneinfo import ZoneInfo
            from datetime import timezone
            z = ZoneInfo('Europe/Istanbul')
        except Exception:
            self.skipTest('no tz database here')
        t = datetime(1986, 1, 1)
        bad = []
        while t < datetime(2031, 1, 1):
            off = t.replace(tzinfo=timezone.utc).astimezone(z).utcoffset().total_seconds() / 3600.0
            if off != timescale.turkey_offset_hours_utc(t):
                bad.append(t)
            t += timedelta(hours=7)
        self.assertEqual(bad[:5], [])

    def test_fortieth_day(self):
        self.assertEqual((datetime(2004, 10, 28) + timedelta(days=40)).date(), datetime(2004, 12, 7).date())

    def test_julian_day(self):
        self.assertAlmostEqual(timescale.julian_day(datetime(2000, 1, 1, 12)), 2451545.0, places=6)
        self.assertAlmostEqual(timescale.julian_day(datetime(1987, 4, 10)), 2446895.5, places=6)   # Meeus 7.b
        self.assertAlmostEqual(timescale.delta_t_seconds(2004.8), 64.6, delta=0.5)


class TestAgainstHorizons(unittest.TestCase):
    def _err(self, body):
        worst = 0.0
        for b, t, az, el, ill, diam in HORIZONS:
            if b != body:
                continue
            m = moment(t)
            if body == 'sun':
                s = ephem.sun_state(m, SAATLI)
            elif body == 'moon':
                s = ephem.moon_state(m, SAATLI)
                self.assertLess(abs(100 * s['illuminated'] - ill), 1.0, t)
                self.assertLess(abs(7200 * s['semidiameter'] - diam), 10.0, t)
            else:
                s = ephem.planet_state(body, m, SAATLI)
            worst = max(worst, sep_deg(s['alt_true'], s['az'], el, az))
        return worst

    def test_sun_005(self):
        self.assertLess(self._err('sun'), 0.05)

    def test_moon_03(self):
        self.assertLess(self._err('moon'), 0.3)

    def test_planets(self):
        for p in ('venus', 'mars', 'jupiter', 'saturn'):
            self.assertLess(self._err(p), 0.1, p)


class TestFacts(unittest.TestCase):
    def test_polaris_altitude_is_latitude(self):
        cat = catalog.load()
        i = cat.find('Alp UMi')
        for lat in (38.5, 41.0, 10.0, 60.0):
            obs = ephem.Observer(lat, 27.3)
            for h in range(0, 24, 5):
                st = render.SkyState(timescale.Moment(datetime(2004, 10, 29, h)), obs)
                v = ephem.radec_to_vec(*ephem.stars_to_date(cat.ra[i:i + 1], cat.dec[i:i + 1], cat.pmra[i:i + 1],
                                                            cat.pmde[i:i + 1], st.m)) @ st.eq2enu.T
                alt, az = ephem.enu_to_horizontal(v)
                self.assertLess(abs(float(alt[0]) - lat), 1.0)

    def test_sirius_betelgeuse(self):
        cat = catalog.load()
        s, b = cat.find('Alp CMa'), cat.find('Alp Ori')
        self.assertAlmostEqual(cat.ra[s], (6 + 45 / 60 + 8.9 / 3600) * 15, delta=0.01)
        self.assertAlmostEqual(cat.dec[s], -(16 + 42 / 60 + 58 / 3600), delta=0.01)
        self.assertAlmostEqual(cat.ra[b], (5 + 55 / 60 + 10.3 / 3600) * 15, delta=0.01)
        self.assertAlmostEqual(cat.dec[b], 7 + 24 / 60 + 25 / 3600, delta=0.01)
        self.assertAlmostEqual(cat.vmag[s], -1.46, delta=0.01)
        self.assertGreater(cat.bv[b], 1.5)

    def test_seasons(self):
        for t, dec in ((datetime(2004, 3, 20, 6, 49), 0.0), (datetime(2004, 6, 21, 0, 57), 23.44),
                       (datetime(2004, 9, 22, 16, 30), 0.0), (datetime(2004, 12, 21, 12, 42), -23.44)):
            self.assertAlmostEqual(ephem.sun_equatorial(timescale.Moment(t))[1], dec, delta=0.02)

    def test_sunrise_sunset(self):
        # Horizons flag minutes (UT): the event lies between the two minutes; allow 2 min either side
        cases = [(ephem.Observer(41.0082, 28.9784), '2004-06-21', 'sunrise', datetime(2004, 6, 21, 2, 32)),
                 (ephem.Observer(41.0082, 28.9784), '2004-06-21', 'sunset', datetime(2004, 6, 21, 17, 39)),
                 (SAATLI, '2004-10-29', 'sunrise', datetime(2004, 10, 29, 4, 34)),
                 (SAATLI, '2004-10-29', 'sunset', datetime(2004, 10, 29, 15, 14)),
                 (SAATLI, '2004-10-29', 'astronomical_dawn', datetime(2004, 10, 29, 3, 4)),
                 (SAATLI, '2004-10-29', 'nautical_dawn', datetime(2004, 10, 29, 3, 35)),
                 (SAATLI, '2004-10-29', 'civil_dawn', datetime(2004, 10, 29, 4, 6)),
                 (SAATLI, '2004-10-29', 'civil_dusk', datetime(2004, 10, 29, 15, 41)),
                 (SAATLI, '2004-11-12', 'sunrise', datetime(2004, 11, 12, 4, 49)),
                 (SAATLI, '2004-12-07', 'sunrise', datetime(2004, 12, 7, 5, 14)),
                 (SAATLI, '2004-12-07', 'astronomical_dawn', datetime(2004, 12, 7, 3, 40)),
                 (SAATLI, '2004-10-29', 'moonset', datetime(2004, 10, 29, 5, 47)),
                 (SAATLI, '2004-12-07', 'moonset', datetime(2004, 12, 7, 11, 47))]
        for obs, date, key, ut in cases:
            ev = events.day_events(date, obs)
            got = timescale.local_to_utc(ev[key])
            mid = ut + timedelta(seconds=30)
            self.assertLess(abs((got - mid).total_seconds()), 150, (date, key, got))

    def _phase_time(self, guess, target):
        def f(t):
            ph = ephem.moon_phase(timescale.Moment(t))
            return (ph['age_deg'] - target + 180) % 360 - 180
        a, b = guess - timedelta(hours=8), guess + timedelta(hours=8)
        for _ in range(40):
            c = a + (b - a) / 2
            if (f(a) < 0) == (f(c) < 0):
                a = c
            else:
                b = c
        return a

    def test_moon_phases_2004(self):
        for t, target in ((datetime(2004, 10, 14, 2, 48), 0), (datetime(2004, 10, 28, 3, 7), 180),
                          (datetime(2004, 11, 12, 14, 27), 0), (datetime(2004, 11, 26, 20, 7), 180),
                          (datetime(2004, 12, 12, 1, 29), 0)):
            got = self._phase_time(t, target)
            self.assertLess(abs((got - t).total_seconds()), 15 * 60, (t, got))
            k = ephem.moon_phase(timescale.Moment(t))['illuminated']
            self.assertTrue(k > 0.995 if target else k < 0.005, (t, k))

    def test_eclipse_28_october_2004(self):
        st = ephem.moon_state(timescale.Moment(datetime(2004, 10, 28, 3, 4)), SAATLI)
        self.assertEqual(st['eclipse'], 'total')
        st = ephem.moon_state(timescale.Moment(datetime(2004, 10, 29, 2, 17)), SAATLI)
        self.assertIsNone(st['eclipse'])

    def test_orion_and_sirius_0515(self):
        st = render.moment_state('2004-10-29', '05:15')
        s = st.stars()
        cat = catalog.load()
        belt = [cat.find(n) for n in ('Del Ori', 'Eps Ori', 'Zet Ori')]
        alt = float(np.mean(s['alt'][belt]))
        az = float(np.mean(s['az'][belt]))
        self.assertTrue(180 < az < 240 and alt > 30, (alt, az))       # high above the SSW-SW horizon
        si = cat.find('Alp CMa')
        self.assertLess(s['alt'][si], alt)                             # below him
        self.assertLess(s['az'][si], az)                               # and to the left (east) facing him
        self.assertGreater(s['alt'][si], 20)

    def test_moon_waning_crescent_fortieth_day(self):
        st = render.moment_state('2004-12-07', '05:17')
        self.assertFalse(st.moon['waxing'])
        self.assertTrue(0.2 < st.moon['illuminated'] < 0.4)
        self.assertTrue(st.moon['alt'] > 20)


class TestModel(unittest.TestCase):
    def test_limiting_magnitude(self):
        self.assertAlmostEqual(float(model.limiting_magnitude(model.mag_arcsec2_to_nits(21.2))), 5.9, delta=0.1)
        self.assertAlmostEqual(float(model.limiting_magnitude(0.5)), 3.2, delta=0.15)
        self.assertLess(float(model.limiting_magnitude(3000.0)), -3.0)   # Venus (-4) can be found by day

    def test_twilight_order(self):
        z = [float(model.twilight_sky(np.array([90.0]), np.array([0.0]), h)[0] @ model.LUM) for h in (0, -6, -12, -18)]
        self.assertTrue(z[0] > z[1] > z[2] > z[3])
        self.assertGreater(z[0], 30)                  # ~ 100 nits at sunset
        self.assertLess(z[3], 1e-4)                   # the sun no longer lights the sky at -18
        hor = model.twilight_sky(np.array([2.0, 2.0]), np.array([0.0, 180.0]), -6.0)
        self.assertGreater(hor[0] @ model.LUM, 3 * (hor[1] @ model.LUM))   # the glow is on the sun's side
        self.assertGreater(hor[0][0] / hor[0][2], 1.5)                    # and warm

    def test_star_colours(self):
        c = catalog.star_color(np.array([-0.2, 1.8]))
        self.assertGreater(c[0][2], c[0][0])          # hot = blue-white
        self.assertGreater(c[1][0], c[1][2])          # cool = orange
        self.assertTrue(np.allclose(c @ model.LUM, 1.0))

    def test_catalogue(self):
        cat = catalog.load()
        self.assertGreater(int(np.sum(cat.vmag <= 5.5)), 2800)
        self.assertEqual(catalog.load().unresolved(), [])
        self.assertAlmostEqual(float(catalog.magnitude_to_lux(0) / catalog.magnitude_to_lux(1)), 2.512, places=3)


class TestRender(unittest.TestCase):
    def test_projections_roundtrip(self):
        for p in (render.Equirect(64), render.Dome(64), render.Camera(200, 10, 24.7, 64, 36),
                  outputs.BlenderEquirect(64, 123.0)):
            d = p.pixel_dirs()
            x, y, ok = p.project(d.reshape(-1, 3))
            jj, ii = np.meshgrid(np.arange(p.w), np.arange(p.h))
            sel = ok & (np.abs(d.reshape(-1, 3)[:, 2]) < 0.99)
            self.assertLess(np.max(np.abs(x[sel] - jj.ravel()[sel])), 1e-6)
            self.assertLess(np.max(np.abs(y[sel] - ii.ravel()[sel])), 1e-6)

    def test_star_flux_conserved(self):
        st = render.moment_state('2004-12-07', '05:17')
        cam = render.Camera(232, 17, 5.0, 200, 200)        # Sirius in the middle
        res = render.render(st, cam)
        star = (res['linear'] - res['extended']) @ model.LUM
        sx, sy = cam.pixel_scale_deg(np.array([cam.f]))
        e = float(np.sum(star)) * math.radians(sx[0]) * math.radians(sy[0])
        cat = catalog.load()
        i = cat.find('Alp CMa')
        expect = float(catalog.magnitude_to_lux(res['stars']['mag_obs'][i]))
        self.assertGreater(e, 0.95 * expect)
        self.assertLess(e, 1.25 * expect)              # + the faint stars in the field

    def test_moon_bright_limb_orientation(self):
        st = render.moment_state('2004-12-07', '05:17')
        cam = render.Camera(st.moon['az'], st.moon['alt'], 1.5, 160, 160)
        res = render.render(st, cam)
        y = np.where(res['moon_mask'] > 0.5, (res['linear'] @ model.LUM), 0.0)
        jj, ii = np.meshgrid(np.arange(160), np.arange(160))
        cx, cy = float(np.sum(jj * y) / np.sum(y)) - 79.5, float(np.sum(ii * y) / np.sum(y)) - 79.5
        ang = math.degrees(math.atan2(-cx, -cy)) % 360        # from up, toward the left (east)
        self.assertLess(abs((ang - st.moon['bright_limb_from_zenith'] + 180) % 360 - 180), 12.0)

    def test_deterministic(self):
        a = render.render(render.moment_state('2004-10-29', '05:17'), render.Camera(180, 20, 24.7, 96, 54))
        b = render.render(render.moment_state('2004-10-29', '05:17'), render.Camera(180, 20, 24.7, 96, 54))
        self.assertTrue(np.array_equal(a['linear'], b['linear']))
        ia, _ = tonemap.to_png(a)
        ib, _ = tonemap.to_png(b)
        self.assertEqual(ia.tobytes(), ib.tobytes())

    def test_hdr_roundtrip_and_engine_table(self):
        st = render.moment_state('2004-12-07', '05:17')
        rgb = np.random.RandomState(3).random_sample((8, 16, 3)) * np.array([1e-4, 1.0, 3e3])
        with tempfile.TemporaryDirectory() as d:
            p = os.path.join(d, 'x.hdr')
            outputs.write_hdr(p, rgb)
            back = outputs.read_hdr(p)
            # RGBE shares one exponent per pixel: error relative to the brightest channel < 1 %
            self.assertLess(float(np.max(np.abs(back - rgb) / rgb.max(axis=-1, keepdims=True))), 0.01)
            data = outputs.save_engine_table(os.path.join(d, 't.json'), st, n=50, facing_azimuth=180.0)
        stars = data['stars']
        self.assertEqual(len(stars), 50)
        mags = [s['mag_obs'] for s in stars]
        self.assertEqual(mags, sorted(mags))
        for s in stars:
            self.assertAlmostEqual(float(np.linalg.norm(s['scene'])), 1.0, places=4)
            # facing south: a star in the south is in front (+Z), one in the east is to the left (-X)
            if 150 < s['az'] < 210 and s['alt'] < 60:
                self.assertGreater(s['scene'][2], 0)
            if 60 < s['az'] < 120:
                self.assertLess(s['scene'][0], 0)

    def test_blender_world_node_tree(self):
        try:
            import bpy  # noqa: F401
        except Exception:
            self.skipTest('bpy not installed')
        import bpy
        with tempfile.TemporaryDirectory() as d:
            p = os.path.join(d, 'w.hdr')
            outputs.write_hdr(p, np.ones((4, 8, 3)) * 1e-3)
            w = outputs.blender_world_setup(bpy, p, camera_only=True)
            kinds = sorted(n.bl_idname for n in w.node_tree.nodes)
            self.assertIn('ShaderNodeTexEnvironment', kinds)
            self.assertIn('ShaderNodeLightPath', kinds)


if __name__ == '__main__':
    unittest.main()
