"""The light of the sky: a physically motivated, analytic model in real units.

Output of every function here: LINEAR Rec.709/sRGB primaries whose luminance (Y = 0.2126 R +
0.7152 G + 0.0722 B) is the sky luminance in cd/m2 (= nits, TECH_SPEC 7). The model is a sum of
independent terms, each from a published measurement or a simple argument:

1. Natural night sky (airglow + unresolved stars + mean zodiacal light): zenith surface brightness
   `zenith_mag` in V mag/arcsec2 (default 21.2: a rural sky with a small town nearby in 2004,
   Bortle 4; a pristine sky is 21.8), brightening toward the horizon by the van Rhijn/Garstang law
   used by Krisciunas & Schaefer (1991, PASP 103, 1033): B(X) = B_zen * X * 10^(-0.4 k (X - 1)).
   L[cd/m2] = 1.08e5 * 10^(-0.4 B).
2. Twilight / day sky from the SUN: the zenith luminance follows the sun's altitude by a table
   fitted to measured clear-sky twilight illuminance (about 400-700 lx at sunset, 3 lx at the end of
   civil, 0.008 lx at the end of nautical and 0.0007 lx - night - at the end of astronomical
   twilight; zenith ~ E / pi). On top: a glow centred on the sun's azimuth whose angular width and
   height shrink as the sun sinks (the twilight arch: 25 deg high at sunset, ~4 deg at -12 deg) and
   whose colour reddens (longer path, Rayleigh extinction) while the zenith turns deep blue (Chappuis
   absorption by ozone); on the opposite side, for sun altitudes +2..-8 deg, the Earth's shadow
   (grey-blue band) rising with the sun's depression and the pink anti-twilight arch above it.
3. Moonlight scattered in the air: Krisciunas & Schaefer (1991) eq. 15-21, with the moon's phase
   angle and the airmasses of moon and sky point; nanoLamberts -> cd/m2 (1 nL = 3.183e-6 cd/m2).
4. The Milky Way, procedural, in galactic coordinates (`milky_way`), 0.2-1.0 x the natural sky at
   its brightest (Sagittarius-Scutum 20.5 mag/arcsec2, Cygnus 21, the anticentre 22.5).
5. Zodiacal light above the mean (Leinert et al. 1998 table, rounded): the faint cone along the
   ecliptic before dawn in autumn (strongest in the east at the October/November mornings here).
6. Optional light domes of towns: [(azimuth, horizon luminance cd/m2, half-width deg)].
Extraterrestrial light (stars, Milky Way, zodiacal light, moon, sun) is dimmed by extinction
k = (0.17, 0.25, 0.40) mag per airmass in R, G, B (V = 0.25: a humid coastal autumn night).

What this is not: a radiative-transfer simulation (no multiple scattering, no aerosol profile, no
clouds, no city lights unless given). Its job is to put the glow in the right place with the right
colour order and the right brightness scale, quietly.
"""
import math

import numpy as np

from . import ephem

LUM = np.array([0.2126, 0.7152, 0.0722])
K_EXT = np.array([0.17, 0.25, 0.40])       # mag per airmass in linear R, G, B
K_V = 0.25
NL_TO_NITS = 3.183e-6


def chroma(rgb):
    c = np.asarray(rgb, dtype=float)
    return c / float(c @ LUM)


def mag_arcsec2_to_nits(b):
    return 1.08e5 * np.power(10.0, -0.4 * np.asarray(b, dtype=float))


def nits_to_mag_arcsec2(l):
    return -2.5 * np.log10(np.maximum(np.asarray(l, dtype=float), 1e-12) / 1.08e5)


def smoothstep(e0, e1, x):
    t = np.clip((np.asarray(x, dtype=float) - e0) / (e1 - e0), 0.0, 1.0)
    return t * t * (3 - 2 * t)


def _interp(x, xs, ys):
    """np.interp for decreasing or increasing xs, with vector ys."""
    xs = np.asarray(xs, dtype=float)
    ys = np.asarray(ys, dtype=float)
    if xs[0] > xs[-1]:
        xs, ys = xs[::-1], ys[::-1]
    if ys.ndim == 1:
        return np.interp(x, xs, ys)
    return np.stack([np.interp(x, xs, ys[:, k]) for k in range(ys.shape[1])], axis=-1)


# ------------------------------------------------------------------------------------------------
# Settings
# ------------------------------------------------------------------------------------------------

class SkySettings(object):
    """zenith_mag: natural+local night sky at the zenith, V mag/arcsec2.
    adaptation: 'dark' (dark-adapted eye, 20+ minutes away from lights) or 'lantern' (eye adapted to a
    lantern-lit street: background adaptation luminance 0.5 cd/m2, about NELM 3.5), or a number (nits).
    """

    def __init__(self, zenith_mag=21.2, k_v=K_V, light_domes=(), adaptation='dark', town_glow_nits=6e-5,
                 milky_way=True, zodiacal=True, ground_reflectance=0.05):
        self.zenith_mag = zenith_mag
        self.k_v = k_v
        self.light_domes = list(light_domes)
        self.adaptation = adaptation
        self.town_glow_nits = town_glow_nits
        self.milky_way = milky_way
        self.zodiacal = zodiacal
        self.ground_reflectance = ground_reflectance

    @property
    def k_rgb(self):
        return K_EXT * (self.k_v / K_V)

    def adaptation_nits(self):
        return {'dark': 0.0, 'lantern': 0.5}.get(self.adaptation, float(self.adaptation)
                                                   if not isinstance(self.adaptation, str) else 0.0)


# ------------------------------------------------------------------------------------------------
# Terms
# ------------------------------------------------------------------------------------------------

NIGHT_CHROMA = chroma([0.92, 1.0, 1.04])
MOONSKY_CHROMA = chroma([0.66, 0.84, 1.25])

# sun altitude (deg) -> log10 zenith luminance of the sunlit/twilight sky (cd/m2)
_TW_H = [20, 15, 10, 5, 2, 0, -2, -4, -6, -8, -10, -12, -14, -16, -18, -20, -24]
_TW_L = [3.55, 3.4, 3.15, 2.75, 2.35, 2.0, 1.55, 0.85, 0.0, -0.85, -1.7, -2.5, -3.15, -3.75, -4.5, -5.6, -8.0]
# glow strength (ratio to zenith), azimuth width (deg), height scale (deg)
_GL_H = [20, 5, 0, -4, -8, -12, -16, -18, -24]
_GL_A = [1.5, 5.0, 14.0, 20.0, 30.0, 40.0, 40.0, 30.0, 20.0]
_GL_S = [90, 80, 70, 55, 45, 38, 30, 28, 25]
_GL_HT = [40, 25, 18, 11, 7, 4.5, 3.0, 2.5, 2.0]
# colours
_ZEN_H = [20, 5, 0, -6, -12, -18]
_ZEN_C = [[0.55, 0.74, 1.0], [0.50, 0.70, 1.0], [0.45, 0.64, 1.0], [0.38, 0.54, 1.0], [0.40, 0.52, 1.0],
          [0.45, 0.55, 1.0]]
_GLC_H = [20, 5, 0, -3, -6, -9, -12, -18]
_GLC_C = [[1.0, 0.95, 0.85], [1.0, 0.85, 0.65], [1.0, 0.68, 0.42], [1.0, 0.55, 0.32], [1.0, 0.48, 0.28],
          [0.95, 0.52, 0.38], [0.80, 0.62, 0.60], [0.70, 0.65, 0.75]]
SHADOW_CHROMA = chroma([0.55, 0.65, 0.95])
BELT_CHROMA = chroma([1.0, 0.70, 0.74])


def twilight_sky(alt, daz, sun_alt):
    """Sunlit/twilight sky (rgb nits). alt: apparent altitude of the view (deg, >= 0); daz: azimuth
    difference from the sun (deg, -180..180); sun_alt: the sun's true altitude (deg)."""
    if sun_alt < -24:
        return np.zeros(np.shape(alt) + (3,))
    a = np.maximum(alt, 0.0)
    lz = 10.0 ** np.interp(sun_alt, _TW_H[::-1], _TW_L[::-1])
    amp = np.interp(sun_alt, _GL_H[::-1], _GL_A[::-1])
    sig = np.interp(sun_alt, _GL_H[::-1], _GL_S[::-1])
    ht = np.interp(sun_alt, _GL_H[::-1], _GL_HT[::-1])
    # horizon brightening that fades as the horizon falls into the Earth's shadow
    hb = np.interp(sun_alt, [-12, -4, 5], [0.3, 1.5, 1.5])
    horizon = 1.0 + hb * np.exp(-a / 12.0)
    haze = 1.0 - 0.35 * np.exp(-a / 1.5)
    lobe = np.exp(-0.5 * (daz / sig) ** 2) * np.exp(-a / ht)
    lum = lz * (horizon + amp * lobe) * haze
    zc = np.array([chroma(c) for c in _ZEN_C])
    gc = np.array([chroma(c) for c in _GLC_C])
    zen_col = _interp(sun_alt, _ZEN_H, zc)
    glow_col = _interp(sun_alt, _GLC_H, gc)
    # warm colour where the lobe dominates and low; yellow-grey transition by linear mixing above
    wcol = np.exp(-0.5 * (daz / (0.65 * sig)) ** 2) * np.exp(-a / (1.3 * ht))
    wcol = np.clip(wcol, 0, 1)[..., None]
    col = zen_col * (1 - wcol) + glow_col * wcol
    rgb = lum[..., None] * col
    # Earth's shadow and the anti-twilight arch, sun +2 .. -8 deg
    s = float(smoothstep(-8.0, -3.5, sun_alt) * (1.0 - smoothstep(1.0, 3.0, sun_alt)))
    if s > 0:
        anti = np.exp(-0.5 * ((np.abs(daz) - 180.0) / 55.0) ** 2) * s
        top = max(0.0, -sun_alt) * 1.1 + 0.6
        band = 1.0 - smoothstep(top - 1.0, top + 1.0, a)
        belt = smoothstep(top, top + 2.0, a) * (1.0 - smoothstep(top + 5.0, top + 12.0, a))
        rgb = rgb * (1.0 - (0.35 * band * anti)[..., None])
        rgb = rgb + (lum * 0.30 * belt * anti)[..., None] * BELT_CHROMA
        rgb = rgb + (lum * 0.10 * band * anti)[..., None] * SHADOW_CHROMA
    return rgb


def night_sky(alt, settings):
    x = ephem.airmass(np.maximum(alt, 0.0))
    l0 = mag_arcsec2_to_nits(settings.zenith_mag)
    lum = l0 * x * np.power(10.0, -0.4 * settings.k_v * (x - 1.0))
    lum = lum + settings.town_glow_nits * np.exp(-np.maximum(alt, 0.0) / 8.0)
    return lum[..., None] * NIGHT_CHROMA


def light_domes(alt, az, settings):
    out = np.zeros(np.shape(alt) + (3,))
    for daz0, l0, hw in settings.light_domes:
        d = (np.asarray(az) - daz0 + 180.0) % 360.0 - 180.0
        w = np.exp(-0.5 * (d / hw) ** 2) * np.exp(-np.maximum(alt, 0.0) / (0.35 * hw + 3.0))
        out += (l0 * w)[..., None] * chroma([1.0, 0.80, 0.55])     # sodium-orange town light, 2004
    return out


def moon_sky(alt, sep_deg, moon_alt, phase_angle, settings):
    """Krisciunas & Schaefer 1991: sky brightness from moonlight (rgb nits)."""
    if moon_alt < -1.0:
        return np.zeros(np.shape(alt) + (3,))
    rho = np.maximum(np.asarray(sep_deg, dtype=float), 4.0)
    a = abs(phase_angle)
    istar = 10.0 ** (-0.4 * (3.84 + 0.026 * a + 4e-9 * a ** 4))
    f = 10.0 ** 5.36 * (1.06 + np.cos(rho * ephem.D2R) ** 2) + 10.0 ** (6.15 - rho / 40.0)
    zm = 90.0 - max(moon_alt, 0.0)
    xm = (1 - 0.96 * math.sin(zm * ephem.D2R) ** 2) ** -0.5
    z = 90.0 - np.maximum(alt, 0.0)
    xz = (1 - 0.96 * np.sin(z * ephem.D2R) ** 2) ** -0.5
    k = settings.k_v
    b_nl = f * istar * 10.0 ** (-0.4 * k * xm) * (1 - 10.0 ** (-0.4 * k * xz))
    fade = float(smoothstep(-1.0, 0.5, moon_alt))
    return (b_nl * NL_TO_NITS * fade)[..., None] * MOONSKY_CHROMA


# Milky Way -----------------------------------------------------------------------------------------

_MW_L = [0, 10, 25, 40, 60, 75, 90, 110, 130, 150, 180, 210, 240, 270, 300, 330, 350, 360]
_MW_A = [1.0, 1.0, 0.95, 0.6, 0.55, 0.75, 0.5, 0.42, 0.36, 0.26, 0.18, 0.22, 0.30, 0.40, 0.55, 0.80, 0.95, 1.0]
_MW_W = [10, 8, 5.5, 5, 5, 5.5, 5, 5, 5, 5.5, 6, 6, 5.5, 5, 5, 6, 8, 10]
MW_PEAK_NITS = 5.0e-4
MW_CHROMA = chroma([1.0, 0.96, 0.90])


def _hash3(ix, iy, iz):
    h = (ix * 73856093) ^ (iy * 19349663) ^ (iz * 83492791)
    h = (h ^ (h >> 13)) * 1274126177
    h = h ^ (h >> 16)
    return (h & 0xFFFF).astype(np.float64) / 65535.0


def value_noise(p):
    """Smooth deterministic value noise in 3D (p: (..., 3)), range ~[0, 1]."""
    p = np.asarray(p, dtype=np.float64)
    i = np.floor(p).astype(np.int64)
    f = p - i
    u = f * f * (3 - 2 * f)
    out = 0.0
    for dx in (0, 1):
        for dy in (0, 1):
            for dz in (0, 1):
                w = ((u[..., 0] if dx else 1 - u[..., 0]) * (u[..., 1] if dy else 1 - u[..., 1])
                     * (u[..., 2] if dz else 1 - u[..., 2]))
                out = out + w * _hash3(i[..., 0] + dx, i[..., 1] + dy, i[..., 2] + dz)
    return out


def fbm(p, octaves=4, base=6.0, gain=0.55):
    tot, amp, norm = 0.0, 1.0, 0.0
    for o in range(octaves):
        tot = tot + amp * value_noise(p * base * (2.0 ** o) + 17.3 * o)
        norm += amp
        amp *= gain
    return tot / norm


def milky_way(gal_vec):
    """Surface luminance (nits, above the atmosphere) of the Milky Way for galactic unit vectors."""
    l = np.degrees(np.arctan2(gal_vec[..., 1], gal_vec[..., 0])) % 360.0
    b = np.degrees(np.arcsin(np.clip(gal_vec[..., 2], -1, 1)))
    amp = np.interp(l, _MW_L, _MW_A)
    wid = np.interp(l, _MW_L, _MW_W)
    lc = np.where(l > 180, l - 360, l)
    b0 = -3.0 * np.exp(-(lc / 12.0) ** 2)                    # the Sagittarius clouds lie below the plane
    band = np.exp(-0.5 * ((b - b0) / wid) ** 2)
    halo = 0.25 * np.exp(-0.5 * ((b - b0) / (2.6 * wid)) ** 2)
    bulge = 0.55 * np.exp(-0.5 * ((lc / 14.0) ** 2 + ((b + 4.0) / 9.0) ** 2))
    # the Great Rift: dark lanes from Cygnus (l ~ 85) to Ophiuchus (l ~ 0) slightly north of the plane
    rift_on = smoothstep(-5, 8, lc) * (1.0 - smoothstep(80, 92, lc))
    rift_b = 1.5 + 4.5 * np.exp(-((lc - 8.0) / 14.0) ** 2) + 1.0 * np.exp(-((lc - 30.0) / 10.0) ** 2)
    rift = 0.65 * rift_on * np.exp(-0.5 * ((b - rift_b) / (1.6 + 1.2 * np.exp(-((lc - 10) / 15.0) ** 2))) ** 2)
    n1 = fbm(gal_vec, octaves=5, base=5.0)
    n2 = fbm(gal_vec + 3.1, octaves=3, base=22.0)
    clump = 0.55 + 0.9 * n1 * (0.7 + 0.6 * n2)
    lum = MW_PEAK_NITS * (amp * (band * clump + halo) + bulge * clump) * (1.0 - rift)
    return np.maximum(lum, 0.0)


# Zodiacal light ------------------------------------------------------------------------------------

_ZL_E = [20, 30, 40, 50, 60, 75, 90, 110, 130, 150, 170, 180]
_ZL_S10 = [7000, 3700, 1900, 1100, 700, 400, 260, 200, 180, 170, 190, 220]
S10_NITS = 8.4e-7


def zodiacal(ecl_lon_from_sun, ecl_lat):
    """Excess zodiacal light (nits, above the atmosphere) over the mean already in zenith_mag."""
    e = np.degrees(np.arccos(np.clip(np.cos(np.radians(ecl_lon_from_sun)) * np.cos(np.radians(ecl_lat)), -1, 1)))
    eq = np.interp(e, _ZL_E, _ZL_S10)
    s10 = eq * np.exp(-np.abs(ecl_lat) / 32.0) - 120.0
    s10 = np.where(e < 20, 0.0, s10)
    return np.maximum(s10, 0.0) * S10_NITS


ZL_CHROMA = chroma([1.0, 0.95, 0.86])


# ------------------------------------------------------------------------------------------------
# Limiting magnitude
# ------------------------------------------------------------------------------------------------

EYE_OFFSET = -0.3   # Schaefer's thresholds are for a trained observer who knows where to look


def limiting_magnitude(background_nits):
    """Naked-eye limiting magnitude of a point source on a background of luminance B (Schaefer 1990,
    PASP 102, 212, after Hecht/Blackwell): threshold illuminance I = c1 (1 + sqrt(c2 B))^2 foot-candles,
    B in nanoLamberts; night branch c1 = 10^-9.8, c2 = 10^-1.9, day branch c1 = 10^-8.35,
    c2 = 10^-5.9; the more sensitive branch wins (continuous); m = -16.57 - 2.5 log10 I.
    With EYE_OFFSET (-0.3, an ordinary attentive person): 21.2 mag/arcsec2 -> 5.9; moonlit 18.5 -> 4.1;
    civil twilight (~5 nits) -> 2.1; 0.5 nits (eye adapted to a lantern-lit wall) -> 3.2; daylight
    sky -> -3.7 (Venus can just be found by day)."""
    b = np.maximum(np.asarray(background_nits, dtype=float), 1e-9) / NL_TO_NITS
    i_night = 10.0 ** -9.8 * (1.0 + np.sqrt(10.0 ** -1.9 * b)) ** 2
    i_day = 10.0 ** -8.35 * (1.0 + np.sqrt(10.0 ** -5.9 * b)) ** 2
    return -16.57 - 2.5 * np.log10(np.minimum(i_night, i_day)) + EYE_OFFSET


def extinction_rgb(alt_apparent, settings):
    x = ephem.airmass(np.maximum(alt_apparent, -0.5))
    return np.power(10.0, -0.4 * np.asarray(x)[..., None] * settings.k_rgb)
