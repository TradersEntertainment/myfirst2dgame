"""Time: civil time of Turkey, UTC, Julian dates, Delta T.

Civil time of Turkey (checked against the IANA tz database, zone Europe/Istanbul, tzdata 2024+):
  1986-1995  EET (UTC+2), summer time EEST (UTC+3) from the last Sunday of March to the last Sunday of
             September; both changes at 01:00 standard time = 23:00 UTC on the Saturday before
             (1994: spring change on 20 March).
  1996-2006  the same, but summer time ends on the last Sunday of OCTOBER.
             2004: EEST from Sat 27 March 23:00 UTC to Sat 30 October 23:00 UTC.
             So 29 October 2004 is UTC+3 (05:17 local = 02:17 UTC) and 12 November and
             7 December 2004 are UTC+2 (05:17 local = 03:17 UTC). The night of 30/31 October 2004
             is the night the clocks went back: 02:00 EEST became 01:00 EET.
  2007-2015  the EU rule (changes at 01:00 UTC on the last Sundays of March and October), with the
             tz database's exceptions: 2011 spring on Mon 28 March, 2014 spring on Mon 31 March,
             2015 autumn on Sun 8 November.
  2016-      UTC+3 all year (summer time made permanent on 7 September 2016).
Before 1986 this module falls back to the standard library's zoneinfo if it is present, else UTC+2.
"""
import math
from datetime import datetime, timedelta, timezone


def _last_sunday(year, month):
    d = datetime(year, month + 1, 1) - timedelta(days=1) if month < 12 else datetime(year, 12, 31)
    while d.weekday() != 6:
        d -= timedelta(days=1)
    return d


def _turkey_dst_window_utc(year):
    """(start, end) of summer time in UTC as naive datetimes, or None for no change that year."""
    if 1986 <= year <= 2006:
        spring = _last_sunday(year, 3)
        if year == 1994:
            spring = datetime(1994, 3, 20)
        autumn = _last_sunday(year, 9 if year <= 1995 else 10)
        return spring - timedelta(hours=1), autumn - timedelta(hours=1)   # 23:00 UTC on Saturday
    if 2007 <= year <= 2015:
        spring = _last_sunday(year, 3) + timedelta(hours=1)
        autumn = _last_sunday(year, 10) + timedelta(hours=1)
        if year == 2011:
            spring = datetime(2011, 3, 28, 1)
        if year == 2014:
            spring = datetime(2014, 3, 31, 1)
        if year == 2015:
            autumn = datetime(2015, 11, 8, 1)
        return spring, autumn
    return None


def turkey_offset_hours_utc(utc):
    """UTC offset (hours) of Turkish civil time at the naive-UTC datetime `utc`."""
    y = utc.year
    if y >= 2017 or (y == 2016 and utc >= datetime(2016, 3, 27, 1)):
        return 3.0
    win = _turkey_dst_window_utc(y)
    if win is not None:
        return 3.0 if win[0] <= utc < win[1] else 2.0
    try:
        from zoneinfo import ZoneInfo
        z = ZoneInfo('Europe/Istanbul')
        return utc.replace(tzinfo=timezone.utc).astimezone(z).utcoffset().total_seconds() / 3600.0
    except Exception:
        return 2.0


def turkey_local_to_utc(local):
    """Naive local Turkish civil datetime -> naive UTC datetime.

    In the repeated hour of an autumn change the earlier (summer-time) reading is taken; a local time
    that does not exist (spring gap) is read with the standard offset."""
    for off in (3.0, 2.0):
        u = local - timedelta(hours=off)
        if turkey_offset_hours_utc(u) == off:
            return u
    return local - timedelta(hours=2.0)


def utc_to_turkey_local(utc):
    return utc + timedelta(hours=turkey_offset_hours_utc(utc))


def parse_local(date, time):
    """'2004-10-29', '05:17' -> naive datetime."""
    y, m, d = (int(x) for x in date.split('-'))
    parts = [int(x) for x in time.split(':')]
    while len(parts) < 3:
        parts.append(0)
    return datetime(y, m, d, parts[0], parts[1], parts[2])


def local_to_utc(local, utc_offset_hours=None):
    """utc_offset_hours None -> Turkish civil time rules; else a fixed offset."""
    if utc_offset_hours is None:
        return turkey_local_to_utc(local)
    return local - timedelta(hours=float(utc_offset_hours))


def utc_to_local(utc, utc_offset_hours=None):
    if utc_offset_hours is None:
        return utc_to_turkey_local(utc)
    return utc + timedelta(hours=float(utc_offset_hours))


def julian_day(utc):
    """Julian day (UT) of a naive UTC datetime (Gregorian calendar; Meeus, Astronomical Algorithms 7.1)."""
    y, m = utc.year, utc.month
    d = utc.day + (utc.hour + (utc.minute + (utc.second + utc.microsecond * 1e-6) / 60.0) / 60.0) / 24.0
    if m <= 2:
        y -= 1
        m += 12
    a = y // 100
    b = 2 - a + a // 4
    return math.floor(365.25 * (y + 4716)) + math.floor(30.6001 * (m + 1)) + d + b - 1524.5


def from_julian_day(jd):
    jd = jd + 0.5
    z = int(math.floor(jd))
    f = jd - z
    if z < 2299161:
        a = z
    else:
        al = int((z - 1867216.25) / 36524.25)
        a = z + 1 + al - al // 4
    b = a + 1524
    c = int((b - 122.1) / 365.25)
    d = int(365.25 * c)
    e = int((b - d) / 30.6001)
    day = b - d - int(30.6001 * e) + f
    month = e - 1 if e < 14 else e - 13
    year = c - 4716 if month > 2 else c - 4715
    di = int(math.floor(day))
    return datetime(year, month, di) + timedelta(days=day - di)


def delta_t_seconds(year):
    """TT - UT (s). Espenak & Meeus polynomials (NASA eclipse site); 2004.8 -> 64.6 s.
    Error well under 1 s for 1986-2025, a few seconds by 2050; irrelevant at this tool's accuracy."""
    if year < 1986:
        t = year - 1975
        return 45.45 + 1.067 * t - t * t / 260 - t ** 3 / 718
    if year < 2005:
        t = year - 2000
        return (63.86 + 0.3345 * t - 0.060374 * t ** 2 + 0.0017275 * t ** 3 + 0.000651814 * t ** 4
                + 0.00002373599 * t ** 5)
    if year < 2050:
        t = year - 2000
        return 62.92 + 0.32217 * t + 0.005589 * t ** 2
    u = (year - 1820) / 100.0
    return -20 + 32 * u * u - 0.5628 * (2150 - year)


class Moment(object):
    """One instant: UTC datetime plus the derived Julian days."""

    def __init__(self, utc):
        self.utc = utc
        self.jd_ut = julian_day(utc)
        yr = utc.year + (utc.timetuple().tm_yday - 0.5) / 365.25
        self.delta_t = delta_t_seconds(yr)
        self.jd_tt = self.jd_ut + self.delta_t / 86400.0

    @classmethod
    def from_local(cls, date, time, utc_offset_hours=None):
        return cls(local_to_utc(parse_local(date, time), utc_offset_hours))

    def plus_minutes(self, minutes):
        return Moment(self.utc + timedelta(minutes=minutes))
