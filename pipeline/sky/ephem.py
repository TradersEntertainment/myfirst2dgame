"""Positions of the sun, the moon, the bright planets and the stars, for an observer on the Earth.

Angles are degrees unless a name says otherwise. Directions in the local horizon frame are
ENU unit vectors: x = east, y = north, z = up; azimuth is measured from north through east.

Formulas (all published, low precision; errors measured against JPL Horizons in tests/test_sky.py):
- Sun: Meeus, Astronomical Algorithms (2nd ed. 1998), ch. 25 "low accuracy" (geometric longitude
  + aberration + nutation in longitude); stated error 0.01 deg.
- Moon: P. Schlyter, "How to compute planetary positions" (stjarnhimlen.se): Keplerian mean orbit of
  date + the 12 largest longitude, 5 latitude and 2 distance perturbation terms; stated error about
  2 arcmin. Then topocentric parallax (up to 1 deg!) on the WGS84 ellipsoid.
- Planets (Venus, Mars, Jupiter, Saturn; Mercury computed but not drawn): Schlyter's mean elements
  of date with his Jupiter/Saturn perturbations; error of order 1-2 arcmin.
- Sidereal time: Meeus 12.4 (+ equation of the equinoxes from a 4-term nutation).
- Precession of stars J2000 -> date: IAU 1976 (Lieske) angles zeta, z, theta (Meeus 21.2-21.4);
  proper motion applied; annual aberration (<= 20") and nutation (<= 17") of stars are NOT applied
  (both < 0.006 deg).
- Refraction: Saemundsson (Meeus 16.4), 1010 hPa, 10 C; scalable for pressure/temperature.
"""
import math

import numpy as np

D2R = math.pi / 180.0
R2D = 180.0 / math.pi
AU_KM = 149597870.7
EARTH_RADIUS_KM = 6378.137
MOON_RADIUS_KM = 1737.4
SUN_RADIUS_KM = 696000.0


def _sind(x):
    return np.sin(np.asarray(x) * D2R)


def _cosd(x):
    return np.cos(np.asarray(x) * D2R)


def rev(x):
    return np.mod(x, 360.0)


# ------------------------------------------------------------------------------------------------
# Earth orientation
# ------------------------------------------------------------------------------------------------

def centuries_tt(m):
    return (m.jd_tt - 2451545.0) / 36525.0


def nutation(m):
    """(dpsi, deps) in degrees, 4-term series (Meeus 22, accuracy 0.5" / 0.1")."""
    t = centuries_tt(m)
    om = 125.04452 - 1934.136261 * t
    ls = 280.4665 + 36000.7698 * t
    lm = 218.3165 + 481267.8813 * t
    dpsi = (-17.20 * _sind(om) - 1.32 * _sind(2 * ls) - 0.23 * _sind(2 * lm) + 0.21 * _sind(2 * om)) / 3600.0
    deps = (9.20 * _cosd(om) + 0.57 * _cosd(2 * ls) + 0.10 * _cosd(2 * lm) - 0.09 * _cosd(2 * om)) / 3600.0
    return float(dpsi), float(deps)


def mean_obliquity(m):
    t = centuries_tt(m)
    return 23.0 + 26.0 / 60 + (21.448 - 46.8150 * t - 0.00059 * t * t + 0.001813 * t ** 3) / 3600.0


def true_obliquity(m):
    return mean_obliquity(m) + nutation(m)[1]


def gmst(m):
    """Greenwich mean sidereal time (deg), Meeus 12.4."""
    t = (m.jd_ut - 2451545.0) / 36525.0
    return float(rev(280.46061837 + 360.98564736629 * (m.jd_ut - 2451545.0)
                     + 0.000387933 * t * t - t ** 3 / 38710000.0))


def gast(m):
    dpsi, _ = nutation(m)
    return float(rev(gmst(m) + dpsi * math.cos(true_obliquity(m) * D2R)))


def local_sidereal(m, lon_deg):
    return float(rev(gast(m) + lon_deg))


# ------------------------------------------------------------------------------------------------
# Coordinate conversions
# ------------------------------------------------------------------------------------------------

def ecliptic_to_equatorial(lon, lat, eps):
    lon = np.asarray(lon) * D2R
    lat = np.asarray(lat) * D2R
    e = eps * D2R
    ra = np.arctan2(np.sin(lon) * math.cos(e) - np.tan(lat) * math.sin(e), np.cos(lon))
    dec = np.arcsin(np.sin(lat) * math.cos(e) + np.cos(lat) * math.sin(e) * np.sin(lon))
    return rev(ra * R2D), dec * R2D


def equatorial_to_horizontal(ra, dec, lst, lat):
    """(alt, az) in degrees; az from north through east."""
    h = (lst - np.asarray(ra)) * D2R
    d = np.asarray(dec) * D2R
    p = lat * D2R
    alt = np.arcsin(math.sin(p) * np.sin(d) + math.cos(p) * np.cos(d) * np.cos(h))
    az = np.arctan2(-np.cos(d) * np.sin(h), np.sin(d) * math.cos(p) - np.cos(d) * np.cos(h) * math.sin(p))
    return alt * R2D, rev(az * R2D)


def horizontal_to_enu(alt, az):
    a = np.asarray(alt) * D2R
    z = np.asarray(az) * D2R
    return np.stack([np.cos(a) * np.sin(z), np.cos(a) * np.cos(z), np.sin(a)], axis=-1)


def enu_to_horizontal(v):
    v = np.asarray(v, dtype=float)
    alt = np.arcsin(np.clip(v[..., 2] / np.linalg.norm(v, axis=-1), -1, 1)) * R2D
    az = rev(np.arctan2(v[..., 0], v[..., 1]) * R2D)
    return alt, az


def radec_to_vec(ra, dec):
    r = np.asarray(ra) * D2R
    d = np.asarray(dec) * D2R
    return np.stack([np.cos(d) * np.cos(r), np.cos(d) * np.sin(r), np.sin(d)], axis=-1)


def vec_to_radec(v):
    v = np.asarray(v, dtype=float)
    n = np.linalg.norm(v, axis=-1)
    return rev(np.arctan2(v[..., 1], v[..., 0]) * R2D), np.arcsin(np.clip(v[..., 2] / n, -1, 1)) * R2D


def equatorial_to_enu_matrix(lst, lat):
    """3x3 matrix taking an equatorial-of-date unit vector to ENU."""
    t = lst * D2R
    p = lat * D2R
    # equatorial -> (hour-angle frame) -> ENU
    rz = np.array([[math.cos(t), math.sin(t), 0], [-math.sin(t), math.cos(t), 0], [0, 0, 1]])
    # in the frame where x points to the meridian (south-up-ish) at the equator: x=(H=0), y=west?, z=pole
    # (x toward the local meridian on the celestial equator, y toward the east point, z the pole)
    m = np.array([[0.0, 1.0, 0.0],                        # east  = y
                  [-math.sin(p), 0.0, math.cos(p)],      # north
                  [math.cos(p), 0.0, math.sin(p)]])      # up
    return m @ rz


def refraction(alt_true, pressure_hpa=1010.0, temp_c=10.0):
    """Refraction (deg) to add to a true altitude; Saemundsson. Smoothly held below -1 deg."""
    h = np.maximum(np.asarray(alt_true, dtype=float), -1.0)
    r = 1.02 / np.tan((h + 10.3 / (h + 5.11)) * D2R) / 60.0
    r = r * (pressure_hpa / 1010.0) * (283.0 / (273.0 + temp_c))
    return np.where(np.asarray(alt_true) < -1.9, 0.0, np.maximum(r, 0.0))


def airmass(alt_apparent):
    """Kasten & Young 1989 relative air mass; capped at 40 below the horizon."""
    h = np.maximum(np.asarray(alt_apparent, dtype=float), -0.5)
    x = 1.0 / (np.sin(h * D2R) + 0.50572 * np.power(h + 6.07995, -1.6364))
    return np.minimum(x, 40.0)


# ------------------------------------------------------------------------------------------------
# Sun
# ------------------------------------------------------------------------------------------------

def sun_ecliptic(m):
    """Apparent geocentric ecliptic longitude, latitude (0) and distance (AU), Meeus ch. 25."""
    t = centuries_tt(m)
    l0 = 280.46646 + 36000.76983 * t + 0.0003032 * t * t
    mm = 357.52911 + 35999.05029 * t - 0.0001537 * t * t
    e = 0.016708634 - 0.000042037 * t - 0.0000001267 * t * t
    c = ((1.914602 - 0.004817 * t - 0.000014 * t * t) * _sind(mm) + (0.019993 - 0.000101 * t) * _sind(2 * mm)
         + 0.000289 * _sind(3 * mm))
    true_lon = l0 + c
    nu = mm + c
    r = 1.000001018 * (1 - e * e) / (1 + e * _cosd(nu))
    om = 125.04 - 1934.136 * t
    lam = true_lon - 0.00569 - 0.00478 * _sind(om)
    return float(rev(lam)), 0.0, float(r)


def sun_equatorial(m):
    lam, beta, r = sun_ecliptic(m)
    t = centuries_tt(m)
    eps = mean_obliquity(m) + 0.00256 * math.cos((125.04 - 1934.136 * t) * D2R)
    ra, dec = ecliptic_to_equatorial(lam, beta, eps)
    return float(ra), float(dec), r


# ------------------------------------------------------------------------------------------------
# Schlyter orbital elements (day number d = JD - 2451543.5; equinox of date)
# ------------------------------------------------------------------------------------------------

def _d(m):
    return m.jd_tt - 2451543.5


def _kepler(mdeg, e):
    mr = math.radians(mdeg % 360.0)
    ea = mr + e * math.sin(mr) * (1 + e * math.cos(mr))
    for _ in range(30):
        de = (ea - e * math.sin(ea) - mr) / (1 - e * math.cos(ea))
        ea -= de
        if abs(de) < 1e-12:
            break
    return ea


def _orbit_xyz(n, i, w, a, e, mdeg):
    ea = _kepler(mdeg, e)
    xv = a * (math.cos(ea) - e)
    yv = a * math.sqrt(1 - e * e) * math.sin(ea)
    v = math.atan2(yv, xv)
    r = math.hypot(xv, yv)
    n, i, w = math.radians(n), math.radians(i), math.radians(w)
    x = r * (math.cos(n) * math.cos(v + w) - math.sin(n) * math.sin(v + w) * math.cos(i))
    y = r * (math.sin(n) * math.cos(v + w) + math.cos(n) * math.sin(v + w) * math.cos(i))
    z = r * math.sin(v + w) * math.sin(i)
    return x, y, z


def _sun_schlyter(d):
    w = 282.9404 + 4.70935e-5 * d
    e = 0.016709 - 1.151e-9 * d
    mm = rev(356.0470 + 0.9856002585 * d)
    ea = _kepler(mm, e)
    xv = math.cos(ea) - e
    yv = math.sqrt(1 - e * e) * math.sin(ea)
    v = math.degrees(math.atan2(yv, xv))
    r = math.hypot(xv, yv)
    lon = rev(v + w)
    return float(mm), float(w), float(lon), r


PLANET_ELEMENTS = {
    # name: (N0, N1, i0, i1, w0, w1, a, e0, e1, M0, M1)
    'mercury': (48.3313, 3.24587e-5, 7.0047, 5.00e-8, 29.1241, 1.01444e-5, 0.387098, 0.205635, 5.59e-10,
                168.6562, 4.0923344368),
    'venus': (76.6799, 2.46590e-5, 3.3946, 2.75e-8, 54.8910, 1.38374e-5, 0.723330, 0.006773, -1.302e-9,
              48.0052, 1.6021302244),
    'mars': (49.5574, 2.11081e-5, 1.8497, -1.78e-8, 286.5016, 2.92961e-5, 1.523688, 0.093405, 2.516e-9,
             18.6021, 0.5240207766),
    'jupiter': (100.4542, 2.76854e-5, 1.3030, -1.557e-7, 273.8777, 1.64505e-5, 5.20256, 0.048498, 4.469e-9,
                19.8950, 0.0830853001),
    'saturn': (113.6634, 2.38980e-5, 2.4886, -1.081e-7, 339.3939, 2.97661e-5, 9.55475, 0.055546, -9.499e-9,
               316.9670, 0.0334442282),
}


def _planet_helio(name, d):
    n0, n1, i0, i1, w0, w1, a, e0, e1, m0, m1 = PLANET_ELEMENTS[name]
    x, y, z = _orbit_xyz(n0 + n1 * d, i0 + i1 * d, w0 + w1 * d, a, e0 + e1 * d, m0 + m1 * d)
    if name in ('jupiter', 'saturn'):
        mj = rev(19.8950 + 0.0830853001 * d)
        ms = rev(316.9670 + 0.0334442282 * d)
        lon = math.degrees(math.atan2(y, x))
        lat = math.degrees(math.atan2(z, math.hypot(x, y)))
        r = math.sqrt(x * x + y * y + z * z)
        s = lambda q: math.sin(math.radians(q))   # noqa: E731
        c = lambda q: math.cos(math.radians(q))   # noqa: E731
        if name == 'jupiter':
            lon += (-0.332 * s(2 * mj - 5 * ms - 67.6) - 0.056 * s(2 * mj - 2 * ms + 21) + 0.042 * s(3 * mj - 5 * ms + 21)
                    - 0.036 * s(mj - 2 * ms) + 0.022 * c(mj - ms) + 0.023 * s(2 * mj - 3 * ms + 52)
                    - 0.016 * s(mj - 5 * ms - 69))
        else:
            lon += (0.812 * s(2 * mj - 5 * ms - 67.6) - 0.229 * c(2 * mj - 4 * ms - 2) + 0.119 * s(mj - 2 * ms - 3)
                    + 0.046 * s(2 * mj - 6 * ms - 69) + 0.014 * s(mj - 3 * ms + 32))
            lat += -0.020 * c(2 * mj - 4 * ms - 2) + 0.018 * s(2 * mj - 6 * ms - 49)
        x = r * c(lon) * c(lat)
        y = r * s(lon) * c(lat)
        z = r * s(lat)
    return x, y, z


PLANET_MAG = {
    'mercury': (-0.36, 0.027, 2.2e-13, 6),
    'venus': (-4.34, 0.013, 4.2e-7, 3),
    'mars': (-1.51, 0.016, 0.0, 1),
    'jupiter': (-9.25, 0.014, 0.0, 1),
    'saturn': (-9.0, 0.044, 0.0, 1),
}
PLANET_RADIUS_KM = {'mercury': 2440, 'venus': 6052, 'mars': 3390, 'jupiter': 69911, 'saturn': 58232}
# Linear-sRGB tint of the planets as seen by eye (not saturated): Venus white, Mars ochre, Jupiter
# cream, Saturn pale yellow.
PLANET_TINT = {'mercury': (1.0, 0.95, 0.88), 'venus': (1.0, 0.98, 0.93), 'mars': (1.0, 0.70, 0.48),
               'jupiter': (1.0, 0.95, 0.85), 'saturn': (1.0, 0.92, 0.75)}
PLANET_NAMES_TR = {'mercury': 'Merkür', 'venus': 'Venüs (Çoban Yıldızı)', 'mars': 'Mars',
                   'jupiter': 'Jüpiter', 'saturn': 'Satürn'}


def planet_geocentric(name, m):
    """dict(ra, dec, dist_au, mag, elong, phase_angle, lon, lat) - geocentric, apparent equinox of date."""
    d = _d(m)
    xh, yh, zh = _planet_helio(name, d)
    _, _, slon, rs = _sun_schlyter(d)
    xs, ys = rs * math.cos(math.radians(slon)), rs * math.sin(math.radians(slon))
    xg, yg, zg = xh + xs, yh + ys, zh
    lon = math.degrees(math.atan2(yg, xg)) % 360
    lat = math.degrees(math.atan2(zg, math.hypot(xg, yg)))
    dist = math.sqrt(xg * xg + yg * yg + zg * zg)
    dpsi, deps = nutation(m)
    ra, dec = ecliptic_to_equatorial(lon + dpsi, lat, mean_obliquity(m) + deps)
    r = math.sqrt(xh * xh + yh * yh + zh * zh)
    fv = math.degrees(math.acos(max(-1, min(1, (r * r + dist * dist - rs * rs) / (2 * r * dist)))))
    elong = math.degrees(math.acos(max(-1, min(1, (rs * rs + dist * dist - r * r) / (2 * rs * dist)))))
    a0, a1, a2, p = PLANET_MAG[name]
    mag = a0 + 5 * math.log10(r * dist) + a1 * fv + a2 * fv ** p
    if name == 'saturn':
        ir, nr = 28.06, 169.51 + 3.82e-5 * d
        b = math.asin(math.sin(math.radians(lat)) * math.cos(math.radians(ir))
                      - math.cos(math.radians(lat)) * math.sin(math.radians(ir)) * math.sin(math.radians(lon - nr)))
        mag += -2.6 * abs(math.sin(b)) + 1.2 * math.sin(b) ** 2
    return dict(ra=float(ra), dec=float(dec), dist_au=dist, mag=mag, elong=elong, phase_angle=fv,
                lon=lon, lat=lat, diameter_arcsec=2 * PLANET_RADIUS_KM[name] / (dist * AU_KM) * R2D * 3600)


# ------------------------------------------------------------------------------------------------
# Moon
# ------------------------------------------------------------------------------------------------

def moon_geocentric(m):
    """Geocentric ecliptic lon, lat (apparent, of date) and distance (km). Schlyter + perturbations."""
    d = _d(m)
    n = 125.1228 - 0.0529538083 * d
    i = 5.1454
    w = 318.0634 + 0.1643573223 * d
    a = 60.2666
    e = 0.054900
    mm = rev(115.3654 + 13.0649929509 * d)
    x, y, z = _orbit_xyz(n, i, w, a, e, mm)
    lon = math.degrees(math.atan2(y, x))
    lat = math.degrees(math.atan2(z, math.hypot(x, y)))
    r = math.sqrt(x * x + y * y + z * z)
    ms, ws, _, _ = _sun_schlyter(d)
    ls = ms + ws
    lm = n + w + mm
    dd = lm - ls
    f = lm - n
    s = lambda q: math.sin(math.radians(q))   # noqa: E731
    c = lambda q: math.cos(math.radians(q))   # noqa: E731
    lon += (-1.274 * s(mm - 2 * dd) + 0.658 * s(2 * dd) - 0.186 * s(ms) - 0.059 * s(2 * mm - 2 * dd)
            - 0.057 * s(mm - 2 * dd + ms) + 0.053 * s(mm + 2 * dd) + 0.046 * s(2 * dd - ms) + 0.041 * s(mm - ms)
            - 0.035 * s(dd) - 0.031 * s(mm + ms) - 0.015 * s(2 * f - 2 * dd) + 0.011 * s(mm - 4 * dd))
    lat += (-0.173 * s(f - 2 * dd) - 0.055 * s(mm - f - 2 * dd) - 0.046 * s(mm + f - 2 * dd)
            + 0.033 * s(f + 2 * dd) + 0.017 * s(2 * mm + f))
    r += -0.58 * c(mm - 2 * dd) - 0.46 * c(2 * dd)
    dpsi, _ = nutation(m)
    return float(rev(lon + dpsi)), float(lat), float(r * EARTH_RADIUS_KM)


def moon_equatorial(m):
    lon, lat, dist = moon_geocentric(m)
    ra, dec = ecliptic_to_equatorial(lon, lat, true_obliquity(m))
    return float(ra), float(dec), dist


def observer_geocentric(lat, height_m=0.0):
    """(rho cos phi', rho sin phi') in Earth equatorial radii, WGS84 (Meeus ch. 11)."""
    f = 1 / 298.257223563
    u = math.atan((1 - f) * math.tan(lat * D2R))
    h = height_m / 6378137.0
    return math.cos(u) + h * math.cos(lat * D2R), (1 - f) * math.sin(u) + h * math.sin(lat * D2R)


def topocentric(ra, dec, dist_km, lst, lat, height_m=0.0):
    """Topocentric (ra, dec, dist_km) by vector subtraction of the observer's position."""
    rc, rs = observer_geocentric(lat, height_m)
    v = np.array(radec_to_vec(ra, dec)) * dist_km
    o = np.array([rc * math.cos(lst * D2R), rc * math.sin(lst * D2R), rs]) * EARTH_RADIUS_KM
    t = v - o
    ra2, dec2 = vec_to_radec(t)
    return float(ra2), float(dec2), float(np.linalg.norm(t))


def moon_phase(m):
    """Elongation, phase angle, illuminated fraction, position angle of the bright limb (geocentric)."""
    ra, dec, dist = moon_equatorial(m)
    sra, sdec, sr = sun_equatorial(m)
    cos_psi = (math.sin(sdec * D2R) * math.sin(dec * D2R)
               + math.cos(sdec * D2R) * math.cos(dec * D2R) * math.cos((sra - ra) * D2R))
    psi = math.acos(max(-1.0, min(1.0, cos_psi)))
    rsun = sr * AU_KM
    i = math.atan2(rsun * math.sin(psi), dist - rsun * math.cos(psi))
    k = (1 + math.cos(i)) / 2
    chi = math.atan2(math.cos(sdec * D2R) * math.sin((sra - ra) * D2R),
                     math.sin(sdec * D2R) * math.cos(dec * D2R)
                     - math.cos(sdec * D2R) * math.sin(dec * D2R) * math.cos((sra - ra) * D2R))
    # waxing if the moon is east of the sun (ecliptic longitude difference in (0, 180))
    mlon, _, _ = moon_geocentric(m)
    slon, _, _ = sun_ecliptic(m)
    age_deg = (mlon - slon) % 360.0
    return dict(elongation=psi * R2D, phase_angle=i * R2D, illuminated=k, bright_limb_pa=rev(chi * R2D),
                waxing=age_deg < 180.0, age_deg=age_deg)


def phase_name(ph):
    k = ph['illuminated']
    if k < 0.02:
        return ('new moon', 'yeni ay (görünmez)')
    if k > 0.98:
        return ('full moon', 'dolunay')
    if 0.45 <= k <= 0.55:
        return ('first quarter', 'ilk dördün') if ph['waxing'] else ('last quarter', 'son dördün')
    if k < 0.5:
        return ('waxing crescent', 'büyüyen hilal') if ph['waxing'] else ('waning crescent', 'küçülen hilal')
    return ('waxing gibbous', 'büyüyen şişkin ay') if ph['waxing'] else ('waning gibbous', 'küçülen şişkin ay')


def moon_magnitude(phase_angle_deg, dist_km):
    """Visual magnitude of the moon (Allen: -12.73 + 0.026|i| + 4e-9 i^4) scaled to its distance."""
    i = abs(phase_angle_deg)
    return -12.73 + 0.026 * i + 4e-9 * i ** 4 + 5 * math.log10(dist_km / 384400.0)


def earth_shadow(m):
    """Radii (deg, as seen from the Earth's centre at the moon's distance) of the umbra and penumbra
    and the shadow axis direction (equatorial unit vector), Meeus ch. 54 (with the 1.02 enlargement)."""
    sra, sdec, sr = sun_equatorial(m)
    _, _, mdist = moon_equatorial(m)
    pi_m = math.degrees(math.asin(EARTH_RADIUS_KM / mdist))
    pi_s = 8.794 / 3600.0 / sr
    s_s = math.degrees(math.asin(SUN_RADIUS_KM / (sr * AU_KM)))
    umbra = 1.02 * (0.998340 * pi_m - s_s + pi_s)
    penumbra = 1.02 * (0.998340 * pi_m + s_s + pi_s)
    axis = -np.array(radec_to_vec(sra, sdec))
    return umbra, penumbra, axis


# ------------------------------------------------------------------------------------------------
# One observer, one moment: everything in the local frame
# ------------------------------------------------------------------------------------------------

class Observer(object):
    def __init__(self, lat=38.5, lon=27.3, height_m=0.0, pressure_hpa=1010.0, temp_c=10.0):
        self.lat, self.lon, self.height_m = lat, lon, height_m
        self.pressure_hpa, self.temp_c = pressure_hpa, temp_c


def body_horizontal(ra, dec, m, obs, dist_km=None, refract=True):
    """(alt_apparent, az, alt_true, ra_topo, dec_topo, dist_topo)."""
    lst = local_sidereal(m, obs.lon)
    if dist_km is not None:
        ra, dec, dist_km = topocentric(ra, dec, dist_km, lst, obs.lat, obs.height_m)
    alt, az = equatorial_to_horizontal(ra, dec, lst, obs.lat)
    alt = float(alt)
    app = alt + float(refraction(alt, obs.pressure_hpa, obs.temp_c)) if refract else alt
    return app, float(az), alt, ra, dec, dist_km


def sun_state(m, obs):
    ra, dec, r = sun_equatorial(m)
    app, az, alt, rt, dt, _ = body_horizontal(ra, dec, m, obs, dist_km=r * AU_KM)
    sd = math.degrees(math.asin(SUN_RADIUS_KM / (r * AU_KM)))
    return dict(ra=ra, dec=dec, dist_au=r, alt=app, alt_true=alt, az=az, semidiameter=sd,
                enu=horizontal_to_enu(app, az))


def moon_state(m, obs):
    ra, dec, dist = moon_equatorial(m)
    app, az, alt, rt, dt, dtopo = body_horizontal(ra, dec, m, obs, dist_km=dist)
    ph = moon_phase(m)
    sd = math.degrees(math.asin(MOON_RADIUS_KM / dtopo))
    lst = local_sidereal(m, obs.lon)
    # parallactic angle: angle between the direction to the zenith and to the celestial north pole
    h = (lst - rt) * D2R
    q = math.atan2(math.sin(h), math.tan(obs.lat * D2R) * math.cos(dt * D2R) - math.sin(dt * D2R) * math.cos(h))
    um, pen, axis = earth_shadow(m)
    sep = math.degrees(math.acos(max(-1, min(1, float(np.dot(axis, radec_to_vec(ra, dec)))))))
    sd_geo = math.degrees(math.asin(MOON_RADIUS_KM / dist))
    if sep < um - sd_geo:
        ecl = 'total'
    elif sep < um + sd_geo:
        ecl = 'partial (umbral)'
    elif sep < pen + sd_geo:
        ecl = 'penumbral'
    else:
        ecl = None
    st = dict(ra=ra, dec=dec, ra_topo=rt, dec_topo=dt, dist_km=dist, dist_topo_km=dtopo, alt=app, alt_true=alt,
              az=az, semidiameter=sd, parallactic_angle=math.degrees(q),
              bright_limb_from_zenith=rev(ph['bright_limb_pa'] - math.degrees(q)),
              magnitude=moon_magnitude(ph['phase_angle'], dist), eclipse=ecl,
              enu=horizontal_to_enu(app, az))
    st.update(ph)
    st['phase_en'], st['phase_tr'] = phase_name(ph)
    return st


def planet_state(name, m, obs):
    g = planet_geocentric(name, m)
    app, az, alt, _, _, _ = body_horizontal(g['ra'], g['dec'], m, obs)
    g.update(alt=app, alt_true=alt, az=az, enu=horizontal_to_enu(app, az), name=name, name_tr=PLANET_NAMES_TR[name])
    return g


# ------------------------------------------------------------------------------------------------
# Stars: J2000 -> date -> horizon
# ------------------------------------------------------------------------------------------------

def precession_matrix(m):
    """J2000 mean equator -> mean equator of date (IAU 1976)."""
    t = centuries_tt(m)
    zeta = (2306.2181 * t + 0.30188 * t * t + 0.017998 * t ** 3) / 3600.0 * D2R
    z = (2306.2181 * t + 1.09468 * t * t + 0.018203 * t ** 3) / 3600.0 * D2R
    th = (2004.3109 * t - 0.42665 * t * t - 0.041833 * t ** 3) / 3600.0 * D2R

    def rz(a):
        return np.array([[math.cos(a), -math.sin(a), 0], [math.sin(a), math.cos(a), 0], [0, 0, 1]])

    def ry(a):
        return np.array([[math.cos(a), 0, -math.sin(a)], [0, 1, 0], [math.sin(a), 0, math.cos(a)]])

    return rz(z) @ ry(th) @ rz(zeta)


def stars_to_date(ra2000, dec2000, pm_ra_mas, pm_dec_mas, m):
    """Proper motion (mu_alpha* in mas/yr) to the date, then precession. Returns (ra, dec) of date."""
    years = (m.jd_tt - 2451545.0) / 365.25
    dec = np.asarray(dec2000) + np.asarray(pm_dec_mas) * years / 3.6e6
    cosd = np.maximum(np.cos(np.asarray(dec2000) * D2R), 1e-6)
    ra = np.asarray(ra2000) + np.asarray(pm_ra_mas) * years / 3.6e6 / cosd
    v = radec_to_vec(ra, dec) @ precession_matrix(m).T
    return vec_to_radec(v)


def j2000_to_enu_matrix(m, obs):
    """3x3: J2000 equatorial unit vector -> ENU (precession + sidereal rotation, no refraction)."""
    return equatorial_to_enu_matrix(local_sidereal(m, obs.lon), obs.lat) @ precession_matrix(m)


def apply_refraction_enu(v, obs):
    """Lift ENU directions by the refraction at their altitude."""
    alt, az = enu_to_horizontal(v)
    alt2 = alt + refraction(alt, obs.pressure_hpa, obs.temp_c)
    return horizontal_to_enu(alt2, az)


# Galactic frame (IAU 1958, J2000 rotation; Hipparcos vol. 1 sec. 1.5.3)
GAL_FROM_J2000 = np.array([[-0.0548755604, -0.8734370902, -0.4838350155],
                           [0.4941094279, -0.4448296300, 0.7469822445],
                           [-0.8676661490, -0.1980763734, 0.4559837762]])
