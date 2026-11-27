"""Rise, set, transit and twilight times by root finding on the altitude curve.

Definitions (as in the almanacs and JPL Horizons):
- sunrise/sunset: the sun's upper limb on the sea horizon with standard refraction, i.e. the true
  (geometric, topocentric) altitude of the centre = -(34' + semidiameter) ~ -0.833 deg;
- moonrise/moonset: the same for the moon with its topocentric semidiameter (parallax is in the
  topocentric altitude already);
- civil / nautical / astronomical twilight: the sun's centre at -6 / -12 / -18 deg (true altitude).
The day is sampled every 10 minutes and each sign change is bisected to 1 s. A body that grazes the
threshold between two samples (an event pair less than 10 min apart) can be missed; that does not
happen at 38.5 N.
"""
import math
from datetime import timedelta

from . import ephem, timescale

REFRACTION_HORIZON = 34.0 / 60.0


def _alt_fn(body, obs):
    if body == 'sun':
        def f(m):
            s = ephem.sun_state(m, obs)
            return s['alt_true'], s['semidiameter']
    elif body == 'moon':
        def f(m):
            s = ephem.moon_state(m, obs)
            return s['alt_true'], s['semidiameter']
    else:
        raise ValueError(body)
    return f


def find_crossings(body, obs, utc_start, hours, threshold=None, step_min=10):
    """List of (utc, 'rise'|'set') where the body's true altitude crosses the threshold.
    threshold None -> the upper-limb horizon (-(34' + semidiameter))."""
    f = _alt_fn(body, obs)

    def g(t):
        alt, sd = f(timescale.Moment(t))
        thr = -(REFRACTION_HORIZON + sd) if threshold is None else threshold
        return alt - thr

    out = []
    n = int(hours * 60 / step_min)
    t0 = utc_start
    v0 = g(t0)
    for k in range(1, n + 1):
        t1 = utc_start + timedelta(minutes=k * step_min)
        v1 = g(t1)
        if (v0 < 0) != (v1 < 0):
            a, b, va = t0, t1, v0
            while (b - a).total_seconds() > 1.0:
                c = a + (b - a) / 2
                vc = g(c)
                if (vc < 0) == (va < 0):
                    a, va = c, vc
                else:
                    b = c
            out.append((a + (b - a) / 2, 'rise' if v1 > v0 else 'set'))
        t0, v0 = t1, v1
    return out


def transit(body, obs, utc_start, hours=24):
    """Time of the highest altitude within the window (golden-section on 10-min samples)."""
    f = _alt_fn(body, obs)
    best = None
    for k in range(int(hours * 6) + 1):
        t = utc_start + timedelta(minutes=10 * k)
        a = f(timescale.Moment(t))[0]
        if best is None or a > best[1]:
            best = (t, a)
    lo, hi = best[0] - timedelta(minutes=10), best[0] + timedelta(minutes=10)
    for _ in range(40):
        m1 = lo + (hi - lo) * 0.382
        m2 = lo + (hi - lo) * 0.618
        if f(timescale.Moment(m1))[0] < f(timescale.Moment(m2))[0]:
            lo = m1
        else:
            hi = m2
    t = lo + (hi - lo) / 2
    return t, f(timescale.Moment(t))[0]


def day_events(date, obs, utc_offset_hours=None):
    """All events of the local civil day `date` ('YYYY-MM-DD'), local times as naive datetimes."""
    start_local = timescale.parse_local(date, '00:00')
    start_utc = timescale.local_to_utc(start_local, utc_offset_hours)
    hours = 24.0
    loc = lambda u: timescale.utc_to_local(u, utc_offset_hours)   # noqa: E731
    ev = {}
    for kind, body, thr in (('sun', 'sun', None), ('civil', 'sun', -6.0), ('nautical', 'sun', -12.0),
                            ('astronomical', 'sun', -18.0), ('moon', 'moon', None)):
        for t, d in find_crossings(body, obs, start_utc, hours, thr):
            ev.setdefault(kind, []).append((loc(t), d))
    out = {}
    def first(kind, d):
        for t, dd in ev.get(kind, []):
            if dd == d:
                return t
        return None
    out['sunrise'], out['sunset'] = first('sun', 'rise'), first('sun', 'set')
    out['civil_dawn'], out['civil_dusk'] = first('civil', 'rise'), first('civil', 'set')
    out['nautical_dawn'], out['nautical_dusk'] = first('nautical', 'rise'), first('nautical', 'set')
    out['astronomical_dawn'], out['astronomical_dusk'] = first('astronomical', 'rise'), first('astronomical', 'set')
    out['moonrise'], out['moonset'] = first('moon', 'rise'), first('moon', 'set')
    t, a = transit('sun', obs, start_utc)
    out['solar_noon'], out['sun_max_alt'] = loc(t), a
    return out


def fmt(t):
    return '--:--' if t is None else t.strftime('%H:%M')
