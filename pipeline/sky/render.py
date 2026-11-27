"""Render the sky of one moment: equirectangular map, all-sky dome, or a camera view.

Linear output (.npy, float32, H x W x 3): Rec.709 primaries in cd/m2 (luminance Y = nits), with
stars and planets drawn as small Gaussian points whose integrated flux is their true illuminance
(lux, 2.512x per magnitude, after extinction) and only the stars the chosen eye can see
(soft cut at the limiting magnitude computed from the local sky brightness). The moon is a lit
sphere with its true phase, orientation, maria, earthshine and (if any) the Earth's shadow.

Tone-mapped output (.png, sRGB): see tonemap.py.
"""
import math

import numpy as np

from . import catalog, ephem, model, timescale

LUM = model.LUM


# ------------------------------------------------------------------------------------------------
# Projections
# ------------------------------------------------------------------------------------------------

class Equirect(object):
    """Full sphere; x: azimuth 0 (north) at the left edge, east, south (centre), west; y: zenith at top."""
    kind = 'equirect'

    def __init__(self, width, height=None):
        self.w = int(width)
        self.h = int(height or width // 2)

    def pixel_dirs(self, rows=None, dx=0.0, dy=0.0):
        r0, r1 = rows if rows else (0, self.h)
        j = np.arange(self.w) + 0.5 + dx
        i = np.arange(r0, r1) + 0.5 + dy
        az = j / self.w * 360.0
        alt = 90.0 - i / self.h * 180.0
        alt, az = np.meshgrid(alt, az, indexing='ij')
        return ephem.horizontal_to_enu(alt, az)

    def project(self, v):
        alt, az = ephem.enu_to_horizontal(v)
        x = az / 360.0 * self.w - 0.5
        y = (90.0 - alt) / 180.0 * self.h - 0.5
        return x, y, np.ones_like(x, dtype=bool)

    def pixel_scale_deg(self, v):
        """(sx, sy): degrees per pixel along x and y at directions v (x shrinks with cos alt)."""
        alt, _ = ephem.enu_to_horizontal(v)
        return 360.0 / self.w * np.maximum(np.cos(np.radians(alt)), 1e-3), 180.0 / self.h * np.ones_like(alt)


class Dome(object):
    """All-sky chart seen from below: zenith at the centre, horizon the circle, north up, EAST LEFT
    (azimuthal equidistant)."""
    kind = 'dome'

    def __init__(self, size):
        self.w = self.h = int(size)
        self.r = self.w / 2.0 - 2.0

    def pixel_dirs(self, rows=None, dx=0.0, dy=0.0):
        r0, r1 = rows if rows else (0, self.h)
        j = np.arange(self.w) + 0.5 + dx - self.w / 2.0
        i = np.arange(r0, r1) + 0.5 + dy - self.h / 2.0
        y, x = np.meshgrid(i, j, indexing='ij')
        rr = np.hypot(x, y) / self.r
        alt = 90.0 - rr * 90.0
        az = np.degrees(np.arctan2(-x, -y)) % 360.0
        return ephem.horizontal_to_enu(alt, az)

    def project(self, v):
        alt, az = ephem.enu_to_horizontal(v)
        rr = (90.0 - alt) / 90.0 * self.r
        x = self.w / 2.0 - rr * np.sin(np.radians(az)) - 0.5
        y = self.h / 2.0 - rr * np.cos(np.radians(az)) - 0.5
        return x, y, alt > -0.5

    def pixel_scale_deg(self, v):
        s = 90.0 / self.r
        return s * np.ones(v.shape[:-1]), s * np.ones(v.shape[:-1])


class Camera(object):
    """Rectilinear camera. yaw: compass azimuth of the optical axis; pitch: its altitude; vfov:
    vertical field of view (TECH_SPEC 8: 24.7 deg; the game camera looks 1.9 deg down)."""
    kind = 'camera'

    def __init__(self, yaw, pitch, vfov, width, height):
        self.w, self.h = int(width), int(height)
        self.yaw, self.pitch, self.vfov = yaw, pitch, vfov
        self.ty = math.tan(math.radians(vfov) / 2.0)
        self.tx = self.ty * self.w / self.h
        self.hfov = math.degrees(2 * math.atan(self.tx))
        f = ephem.horizontal_to_enu(pitch, yaw)
        up = np.array([0.0, 0.0, 1.0])
        r = np.cross(f, up)
        r /= np.linalg.norm(r)
        u = np.cross(r, f)
        self.f, self.r, self.u = f, r, u

    def pixel_dirs(self, rows=None, dx=0.0, dy=0.0):
        r0, r1 = rows if rows else (0, self.h)
        j = np.arange(self.w) + 0.5 + dx
        i = np.arange(r0, r1) + 0.5 + dy
        x = (2.0 * j / self.w - 1.0) * self.tx
        y = (1.0 - 2.0 * i / self.h) * self.ty
        y, x = np.meshgrid(y, x, indexing='ij')
        d = self.f + x[..., None] * self.r + y[..., None] * self.u
        return d / np.linalg.norm(d, axis=-1, keepdims=True)

    def project(self, v):
        z = v @ self.f
        ok = z > 1e-6
        zz = np.where(ok, z, 1.0)
        x = (v @ self.r) / zz
        y = (v @ self.u) / zz
        px = (x / self.tx + 1.0) * 0.5 * self.w - 0.5
        py = (1.0 - y / self.ty) * 0.5 * self.h - 0.5
        return px, py, ok

    def pixel_scale_deg(self, v):
        s = math.degrees(2 * self.ty / self.h)
        z = np.clip(v @ self.f, 1e-3, 1)
        return s * z * z * np.ones(v.shape[:-1]), s * z * z * np.ones(v.shape[:-1])


# ------------------------------------------------------------------------------------------------
# The sky of one moment
# ------------------------------------------------------------------------------------------------

class SkyState(object):
    def __init__(self, moment, observer=None, settings=None):
        self.m = moment
        self.obs = observer or ephem.Observer()
        self.set = settings or model.SkySettings()
        self.sun = ephem.sun_state(moment, self.obs)
        self.moon = ephem.moon_state(moment, self.obs)
        self.planets = {n: ephem.planet_state(n, moment, self.obs) for n in ('venus', 'mars', 'jupiter', 'saturn')}
        self.lst = ephem.local_sidereal(moment, self.obs.lon)
        self.eq2enu = ephem.equatorial_to_enu_matrix(self.lst, self.obs.lat)       # of date
        self.j2k2enu = self.eq2enu @ ephem.precession_matrix(moment)
        self.eps = ephem.true_obliquity(moment)
        self.sun_lon = ephem.sun_ecliptic(moment)[0]

    # --- extended light -------------------------------------------------------------------------
    def sky_rgb(self, d):
        """Extended sky radiance (rgb nits) for apparent ENU directions d (..., 3); below the horizon a
        dark ground placeholder (sky light reflected by `ground_reflectance`)."""
        alt, az = ephem.enu_to_horizontal(d)
        st = self.set
        a = np.maximum(alt, 0.0)
        daz = (az - self.sun['az'] + 180.0) % 360.0 - 180.0
        rgb = model.night_sky(a, st)
        rgb = rgb + model.twilight_sky(a, daz, self.sun['alt_true'])
        msep = np.degrees(np.arccos(np.clip(d @ self.moon['enu'], -1, 1)))
        rgb = rgb + model.moon_sky(a, msep, self.moon['alt'], self.moon['phase_angle'], st)
        if st.light_domes:
            rgb = rgb + model.light_domes(a, az, st)
        ext = model.extinction_rgb(a, st)
        if st.milky_way or st.zodiacal:
            eq = d @ self.eq2enu                               # ENU -> equatorial of date (inverse = transpose)
            if st.milky_way:
                j2k = eq @ ephem.precession_matrix(self.m)     # date -> J2000 (transpose of P)
                gal = j2k @ ephem.GAL_FROM_J2000.T
                rgb = rgb + (model.milky_way(gal))[..., None] * model.MW_CHROMA * ext
            if st.zodiacal:
                e = math.radians(self.eps)
                ex, ey, ez = eq[..., 0], eq[..., 1] * math.cos(e) + eq[..., 2] * math.sin(e), \
                    -eq[..., 1] * math.sin(e) + eq[..., 2] * math.cos(e)
                lon = np.degrees(np.arctan2(ey, ex))
                lat = np.degrees(np.arcsin(np.clip(ez, -1, 1)))
                rgb = rgb + model.zodiacal(lon - self.sun_lon, lat)[..., None] * model.ZL_CHROMA * ext
        below = alt < 0
        if np.any(below):
            # ground placeholder: the horizon sky colour, reflected, darkening downward
            hor = self.sky_rgb_horizon(az)
            hor = (hor @ LUM)[..., None] * (0.35 * hor / np.maximum((hor @ LUM)[..., None], 1e-12) + 0.65 * model.NIGHT_CHROMA)
            g = st.ground_reflectance * hor * (0.6 + 0.4 * np.exp(alt / 3.0))[..., None]
            rgb = np.where(below[..., None], g, rgb)
        return rgb

    def sky_rgb_horizon(self, az):
        az = np.asarray(az, dtype=float)
        d = ephem.horizontal_to_enu(np.full(az.shape, 0.5), az)
        alt, _ = ephem.enu_to_horizontal(d)
        st = self.set
        daz = (az - self.sun['az'] + 180.0) % 360.0 - 180.0
        msep = np.degrees(np.arccos(np.clip(d @ self.moon['enu'], -1, 1)))
        rgb = model.night_sky(alt, st) + model.twilight_sky(alt, daz, self.sun['alt_true'])
        rgb = rgb + model.moon_sky(alt, msep, self.moon['alt'], self.moon['phase_angle'], st)
        return rgb

    # --- point sources ---------------------------------------------------------------------------
    def stars(self):
        """Arrays for every catalogue star + the four planets: apparent ENU dir, observed V magnitude
        (after extinction), linear-sRGB colour (Y = 1, extinction-reddened), limiting magnitude at that
        point, visibility weight 0..1, names."""
        cat = catalog.load()
        ra, dec = ephem.stars_to_date(cat.ra, cat.dec, cat.pmra, cat.pmde, self.m)
        v = ephem.radec_to_vec(ra, dec) @ self.eq2enu.T
        v = ephem.apply_refraction_enu(v, self.obs)
        mag = cat.vmag.copy()
        col = catalog.star_color(cat.bv)
        names = [None] * len(cat)
        kinds = ['star'] * len(cat)
        extra_v, extra_m, extra_c, extra_n = [], [], [], []
        for n, p in self.planets.items():
            extra_v.append(p['enu'])
            extra_m.append(p['mag'])
            c = np.array(ephem.PLANET_TINT[n])
            extra_c.append(c / float(c @ LUM))
            extra_n.append(n)
        v = np.concatenate([v, np.array(extra_v)])
        mag = np.concatenate([mag, np.array(extra_m)])
        col = np.concatenate([col, np.array(extra_c)])
        names = names + extra_n
        kinds = kinds + ['planet'] * len(extra_n)
        alt, az = ephem.enu_to_horizontal(v)
        x = ephem.airmass(np.maximum(alt, -0.5))
        mobs = mag + self.set.k_v * x
        ext = np.power(10.0, -0.4 * x[:, None] * self.set.k_rgb) / np.power(10.0, -0.4 * x[:, None] * self.set.k_v)
        col = col * ext
        col = col / (col @ LUM)[:, None]
        bg = (self.sky_rgb(v) @ LUM)
        bg = np.maximum(bg, self.set.adaptation_nits())
        mlim = model.limiting_magnitude(bg)
        vis = 1.0 / (1.0 + np.power(10.0, (mobs - mlim) / 0.18))
        vis = np.where(alt > 0.0, vis, 0.0)
        # occulted by the moon's disk
        sep = np.degrees(np.arccos(np.clip(v @ self.moon['enu'], -1, 1)))
        vis = np.where(sep < self.moon['semidiameter'], 0.0, vis)
        return dict(dir=v, alt=alt, az=az, mag=mag, mag_obs=mobs, color=col, mlim=mlim, vis=vis, names=names,
                    kinds=kinds, n_catalog=len(cat))

    def star_name(self, i):
        cat = catalog.load()
        if i < len(cat):
            return cat.name(i)
        return list(self.planets.keys())[i - len(cat)]


# ------------------------------------------------------------------------------------------------
# The moon's disk
# ------------------------------------------------------------------------------------------------

# Maria and bright craters: (selenographic lat, lon [east +], radius lat, radius lon, albedo factor)
_MARIA = [
    (33.0, -16.0, 16.0, 18.0, 0.58),   # Imbrium
    (28.0, 17.5, 10.0, 11.0, 0.55),    # Serenitatis
    (8.5, 31.0, 11.0, 14.0, 0.55),     # Tranquillitatis
    (17.0, 59.0, 7.5, 9.5, 0.55),      # Crisium
    (-8.0, 51.0, 13.0, 7.0, 0.60),     # Fecunditatis
    (-15.0, 35.0, 5.5, 5.5, 0.60),     # Nectaris
    (-21.0, -17.0, 10.0, 12.0, 0.62),  # Nubium
    (-24.0, -39.0, 6.0, 6.5, 0.60),    # Humorum
    (18.0, -57.0, 28.0, 15.0, 0.62),   # Oceanus Procellarum
    (56.0, 1.0, 5.0, 40.0, 0.66),      # Frigoris
    (13.0, 3.6, 4.0, 4.0, 0.64),       # Vaporum
    (-10.0, -23.0, 5.0, 6.0, 0.63),    # Cognitum
    (7.5, -31.0, 7.0, 8.0, 0.64),      # Insularum
    (-3.0, -15.0, 6.0, 6.0, 0.66),     # (south of Copernicus)
]
_CRATERS = [(-43.3, -11.2, 1.6, 1.8), (9.6, -20.1, 1.3, 1.45), (23.7, -47.4, 0.8, 1.8), (8.1, -38.0, 0.9, 1.35),
            (-7.0, 61.0, 0.8, 1.25), (36.0, 39.0, 0.9, 1.15), (-29.0, -56.0, 1.0, 1.15)]
MOON_CHROMA = model.chroma([1.0, 0.95, 0.87])


def moon_albedo(lat, lon):
    """Relative albedo (highlands ~1) from approximate maria outlines, crater rays and noise."""
    lat = np.asarray(lat)
    lon = np.asarray(lon)
    a = np.ones_like(lat)
    p = np.stack([np.cos(np.radians(lat)) * np.cos(np.radians(lon)), np.cos(np.radians(lat)) * np.sin(np.radians(lon)),
                  np.sin(np.radians(lat))], axis=-1)
    edge = model.fbm(p, octaves=4, base=4.0)
    dark = np.zeros_like(lat)
    for la, lo, rla, rlo, f in _MARIA:
        dl = (lon - lo + 180) % 360 - 180
        d = np.sqrt(((lat - la) / (1.25 * rla)) ** 2 + (dl / (1.25 * rlo)) ** 2) + 0.55 * (edge - 0.5)
        w = 1.0 - model.smoothstep(0.55, 1.3, d)
        dark = np.maximum(dark, w * (1.0 - f))           # maria merge into one dark sea, no stacking
    a = a * (1.0 - dark)
    tex = 0.95 + 0.10 * model.fbm(p + 9.0, octaves=5, base=9.0)
    a = a * tex
    for la, lo, r, f in _CRATERS:
        dl = (lon - lo + 180) % 360 - 180
        d = np.sqrt((lat - la) ** 2 + (dl * np.cos(np.radians(la))) ** 2)
        a = a * (1 + (f - 1) * np.exp(-(d / r) ** 2))
    # Tycho's rays: faint long streaks
    dl = (lon + 11.2 + 180) % 360 - 180
    ang = np.arctan2(lat + 43.3, dl * np.cos(np.radians(-43.3)))
    dist = np.hypot(lat + 43.3, dl * np.cos(np.radians(-43.3)))
    rays = np.clip(model.value_noise(np.stack([np.cos(ang) * 6, np.sin(ang) * 6, np.zeros_like(ang)], -1)) - 0.55, 0, 1)
    a = a * (1 + 0.6 * rays * np.exp(-dist / 35.0) * (dist > 2))
    return a


def moon_disk_rgb(state, d, ss=None):
    """Moon radiance (rgb nits) for apparent ENU directions d; zeros off the disk. Supersampling is
    the caller's job. Returns (rgb, coverage)."""
    mo = state.moon
    mc = mo['enu']
    s = math.radians(mo['semidiameter'])
    pole = np.array([0.0, math.cos(math.radians(state.obs.lat)), math.sin(math.radians(state.obs.lat))])
    en = pole - mc * float(pole @ mc)
    en /= np.linalg.norm(en)
    ew = np.cross(mc, en)
    cosang = d @ mc
    q = d - cosang[..., None] * mc
    u = (q @ ew) / math.tan(s)
    v = (q @ en) / math.tan(s)
    rr = u * u + v * v
    on = (rr < 1.0) & (cosang > 0)
    z = np.sqrt(np.clip(1.0 - rr, 0.0, 1.0))
    n = u[..., None] * ew + v[..., None] * en - z[..., None] * mc
    # sun direction from the moon (true, ENU) - geometry from true positions
    sun_true = ephem.horizontal_to_enu(state.sun['alt_true'], state.sun['az'])
    moon_true = ephem.horizontal_to_enu(mo['alt_true'], mo['az'])
    sv = sun_true * state.sun['dist_au'] * ephem.AU_KM - moon_true * mo['dist_topo_km']
    sv /= np.linalg.norm(sv)
    mu0 = n @ sv
    lit = np.where(mu0 > 0, mu0 / (mu0 + np.maximum(z, 1e-3)), 0.0)
    # selenographic coordinates (no libration): lunar north ~ sky north, east (Crisium) toward sky west
    lat = np.degrees(np.arcsin(np.clip(v, -1, 1)))
    lon = np.degrees(np.arctan2(u, np.maximum(z, 1e-6)))
    alb = moon_albedo(lat, lon)
    # normalisation: the disk-integrated sunlit light must equal the magnitude formula
    k = _moon_norm(state)
    ill = k * alb * lit
    # Danjon limit: no crescent closer than ~7 deg to the sun
    ill = ill * float(model.smoothstep(7.0, 12.0, mo['elongation']))
    # Earth's shadow (umbra/penumbra as seen from the Earth's centre)
    um, pen, axis_eq = ephem.earth_shadow(state.m)
    axis = axis_eq @ state.eq2enu.T
    obs_geo = np.array([0.0, 0.0, ephem.EARTH_RADIUS_KM])
    pgeo = (moon_true * mo['dist_topo_km'] + obs_geo) + n * ephem.MOON_RADIUS_KM
    pgeo = pgeo / np.linalg.norm(pgeo, axis=-1, keepdims=True)
    th = np.degrees(np.arccos(np.clip(pgeo @ axis, -1, 1)))
    vis_sun = model.smoothstep(um, pen, th)
    umbral = 2e-4 * np.exp(-((um - np.minimum(th, um)) / max(um, 1e-3)) * 2.5)   # Danjon L ~ 2-3
    rgb = (ill * vis_sun)[..., None] * MOON_CHROMA
    # inside the umbra: sunlight refracted through the Earth's atmosphere, deep red, ~1e-4 of full
    red = np.where(th < um * 1.02, umbral, 0.0) * (k * alb * lit)
    rgb = rgb + red[..., None] * model.chroma([1.0, 0.38, 0.20])
    # earthshine: Earth's phase angle = 180 - moon's phase angle; Lambert-sphere phase law
    ae = math.radians(180.0 - mo['phase_angle'])
    phi = (math.sin(ae) + (math.pi - ae) * math.cos(ae)) / math.pi
    es = 1.2e-4 * phi * k * alb * 0.5
    rgb = rgb + es[..., None] * model.chroma([0.85, 0.95, 1.10])
    ext = model.extinction_rgb(mo['alt'], state.set)
    rgb = rgb * ext / (ext @ LUM) * float(np.power(10.0, -0.4 * state.set.k_v * ephem.airmass(max(mo['alt'], -0.5))))
    rgb = np.where(on[..., None], rgb, 0.0)
    return rgb, on.astype(np.float64)


_NORM_CACHE = {}


def _moon_norm(state):
    """Radiance scale k so that sum(k * albedo * lit * dOmega) = illuminance of the magnitude formula
    (above the atmosphere)."""
    mo = state.moon
    key = (round(mo['phase_angle'], 3), round(mo['dist_km']), round(mo['semidiameter'], 6))
    if key in _NORM_CACHE:
        return _NORM_CACHE[key]
    n = 160
    g = (np.arange(n) + 0.5) / n * 2 - 1
    v, u = np.meshgrid(g, g, indexing='ij')
    rr = u * u + v * v
    on = rr < 1
    z = np.sqrt(np.clip(1 - rr, 0, 1))
    i = math.radians(mo['phase_angle'])
    # sun direction in the disk frame: phase angle i from the line of sight, along +u (orientation is
    # irrelevant for the integral up to the albedo map's asymmetry, which is ignored here)
    sv = np.array([math.sin(i), 0.0, -math.cos(i)])        # components on (u, v, -mc)
    mu0 = u * sv[0] + z * (-sv[2])
    lit = np.where(mu0 > 0, mu0 / (mu0 + np.maximum(z, 1e-3)), 0.0)
    lat = np.degrees(np.arcsin(np.clip(v, -1, 1)))
    lon = np.degrees(np.arctan2(u, np.maximum(z, 1e-6)))
    alb = moon_albedo(lat, lon)
    s = math.radians(mo['semidiameter'])
    integral = float(np.sum(alb * lit * on)) * (2.0 / n) ** 2 * s * s
    pa = min(mo['phase_angle'], 150.0)
    e = catalog.magnitude_to_lux(-12.73 + 0.026 * pa + 4e-9 * pa ** 4 + 5 * math.log10(mo['dist_km'] / 384400.0))
    k = float(e) / max(integral, 1e-30)
    _NORM_CACHE[key] = k
    return k


# ------------------------------------------------------------------------------------------------
# Rendering
# ------------------------------------------------------------------------------------------------

def _splat(img, x, y, flux, color, sx_px, sy_px, sigma_px=0.6, wrap=False):
    """Add Gaussian points to img (H, W, 3), integrated over each pixel (anti-aliased, flux-conserving:
    the sum of the added values = flux). sx_px, sy_px stretch the kernel (equirect near the pole)."""
    from math import erf, sqrt
    h, w, _ = img.shape
    for k in range(len(x)):
        sgx = max(sigma_px * sx_px[k], 0.45)
        sgy = max(sigma_px * sy_px[k], 0.45)
        rx, ry = int(math.ceil(3.2 * sgx)), int(math.ceil(3.2 * sgy))
        cx, cy = float(x[k]), float(y[k])
        xs = np.arange(int(math.floor(cx)) - rx, int(math.floor(cx)) + rx + 2)
        ys = np.arange(max(int(math.floor(cy)) - ry, 0), min(int(math.floor(cy)) + ry + 2, h))
        if len(ys) == 0:
            continue
        ex = np.array([erf((e - cx) / (sqrt(2) * sgx)) for e in np.append(xs - 0.5, xs[-1] + 0.5)])
        ey = np.array([erf((e - cy) / (sqrt(2) * sgy)) for e in np.append(ys - 0.5, ys[-1] + 0.5)])
        wgt = (np.diff(ey) * 0.5)[:, None] * (np.diff(ex) * 0.5)[None, :]
        sub = ((flux[k] * wgt)[..., None] * color[k][None, None, :]).astype(np.float32)
        cols = xs % w if wrap else xs
        for jj, xx in enumerate(cols):
            if 0 <= xx < w:
                img[ys[0]:ys[-1] + 1, xx] += sub[:, jj]


def render(state, proj, chunk_rows=128, moon_ss=4, star_sigma_deg=None):
    """Render the moment through a projection. Returns dict(linear=HxWx3 float32 nits, stars=star
    table, star_px=(x, y, idx) of visible point sources, moon_mask=HxW coverage)."""
    h, w = proj.h, proj.w
    img = np.zeros((h, w, 3), dtype=np.float32)
    alt_map = np.zeros((h, w), dtype=np.float32)
    for r0 in range(0, h, chunk_rows):
        r1 = min(h, r0 + chunk_rows)
        d = proj.pixel_dirs(rows=(r0, r1))
        img[r0:r1] = state.sky_rgb(d).astype(np.float32)
        alt_map[r0:r1] = ephem.enu_to_horizontal(d)[0]
        if proj.kind == 'dome':
            jj = np.arange(w) + 0.5 - w / 2.0
            ii = np.arange(r0, r1) + 0.5 - h / 2.0
            yy, xx = np.meshgrid(ii, jj, indexing='ij')
            out = np.hypot(xx, yy) > proj.r
            img[r0:r1][out] = 0.0
    # moon disk (supersampled), replacing what lies behind it, sky light in front added back
    moon_mask = np.zeros((h, w), dtype=np.float32)
    moon_lux = 0.0
    mo = state.moon
    if mo['alt'] > -1.0:
        mx, my, ok = proj.project(mo['enu'][None, :])
        sx, sy = proj.pixel_scale_deg(mo['enu'][None, :])
        if ok[0]:
            rpx = mo['semidiameter'] / min(sx[0], sy[0]) + 3
            rpx_x = mo['semidiameter'] / sx[0] + 3
            rpx_y = mo['semidiameter'] / sy[0] + 3
            x0, x1 = int(mx[0] - rpx_x), int(mx[0] + rpx_x) + 1
            y0, y1 = max(0, int(my[0] - rpx_y)), min(h, int(my[0] + rpx_y) + 1)
            if y1 > y0 and x1 > x0 and rpx < 4000:
                acc = np.zeros((y1 - y0, x1 - x0, 3))
                cov = np.zeros((y1 - y0, x1 - x0))
                for a in range(moon_ss):
                    for b in range(moon_ss):
                        dx = (a + 0.5) / moon_ss - 0.5
                        dy = (b + 0.5) / moon_ss - 0.5
                        dd = _dirs_window(proj, y0, y1, x0, x1, dx, dy)
                        rgb, on = moon_disk_rgb(state, dd)
                        acc += rgb
                        cov += on
                acc /= moon_ss * moon_ss
                cov /= moon_ss * moon_ss
                dmid = _dirs_window(proj, y0, y1, x0, x1, 0.0, 0.0)
                sxw, syw = proj.pixel_scale_deg(dmid)
                moon_lux = float(np.sum((acc @ LUM) * np.radians(sxw) * np.radians(syw)))
                xs = np.arange(x0, x1)
                if proj.kind == 'equirect':
                    xs = xs % w
                valid = (xs >= 0) & (xs < w)
                for j in np.nonzero(valid)[0]:
                    col = xs[j]
                    base = img[y0:y1, col].astype(np.float64)
                    # behind the moon: the Milky Way and zodiacal light are hidden; the air's own
                    # glow (twilight, airglow, moonlight scatter) stays in front - approximated by
                    # keeping the sky value under the disk (the hidden starlight is < 1 % of it)
                    img[y0:y1, col] = (base + acc[:, j]).astype(np.float32)
                    moon_mask[y0:y1, col] = np.maximum(moon_mask[y0:y1, col], cov[:, j])
    # sun disk, if up (limb-darkened, extinguished; the tone map clips it)
    su = state.sun
    if su['alt'] > -0.6:
        _draw_sun(state, proj, img)
    extended = img.copy()
    # point sources
    st = state.stars()
    sel = np.nonzero(st['vis'] > 0.01)[0]
    v = st['dir'][sel]
    x, y, ok = proj.project(v)
    inside = ok & (x > -4) & (x < w + 3) & (y > -4) & (y < h + 3)
    sel, x, y = sel[inside], x[inside], y[inside]
    sxd, syd = proj.pixel_scale_deg(st['dir'][sel])
    flux_lux = catalog.magnitude_to_lux(st['mag_obs'][sel]) * st['vis'][sel]
    # radiance per pixel = E / Omega_pixel; Omega in sr from the local pixel scale
    omega = np.radians(sxd) * np.radians(syd)
    flux = flux_lux / omega
    sig_deg = star_sigma_deg if star_sigma_deg is not None else None
    if sig_deg is None:
        sx_px = np.ones(len(sel))
        sy_px = np.ones(len(sel))
        if proj.kind == 'equirect':
            sy0 = 180.0 / proj.h
            sx_px = sy0 / sxd
    else:
        sx_px = sig_deg / sxd / 0.6
        sy_px = sig_deg / syd / 0.6
    _splat(img, x, y, flux, st['color'][sel], sx_px, sy_px, wrap=(proj.kind == 'equirect'))
    return dict(linear=img, extended=extended, moon_lux=moon_lux, stars=st, star_px=(x, y, sel), moon_mask=moon_mask, alt=alt_map,
                proj=proj)


def _dirs_window(proj, y0, y1, x0, x1, dx, dy):
    d = proj.pixel_dirs(rows=(y0, y1), dx=dx, dy=dy)
    xs = np.arange(x0, x1)
    if proj.kind == 'equirect':
        xs = xs % proj.w
        return d[:, xs]
    xs = np.clip(xs, 0, proj.w - 1)
    return d[:, xs]


def _draw_sun(state, proj, img):
    su = state.sun
    sx, sy, ok = proj.project(su['enu'][None, :])
    if not ok[0]:
        return
    sxd, syd = proj.pixel_scale_deg(su['enu'][None, :])
    r = su['semidiameter']
    rx, ry = r / sxd[0] + 2, r / syd[0] + 2
    x0, x1 = int(sx[0] - rx), int(sx[0] + rx) + 1
    y0, y1 = max(0, int(sy[0] - ry)), min(proj.h, int(sy[0] + ry) + 1)
    if y1 <= y0:
        return
    d = _dirs_window(proj, y0, y1, x0, x1, 0.0, 0.0)
    alt, _ = ephem.enu_to_horizontal(d)
    ang = np.degrees(np.arccos(np.clip(d @ su['enu'], -1, 1)))
    mu = np.sqrt(np.clip(1 - (ang / r) ** 2, 0, 1))
    limb = 1 - 0.6 * (1 - mu)
    l0 = 1.6e9                                 # mean solar disk luminance, nits
    ext = model.extinction_rgb(np.maximum(alt, 0.0), state.set) * np.power(10.0, -0.4 * 0.0)
    rgb = (l0 * limb * (ang < r) * (alt > 0))[..., None] * ext * model.chroma([1.0, 0.97, 0.92])
    xs = np.arange(x0, x1)
    if proj.kind == 'equirect':
        xs = xs % proj.w
    for j, col in enumerate(xs):
        if 0 <= col < proj.w:
            img[y0:y1, col] += rgb[:, j].astype(np.float32)


def moment_state(date, time, lat=38.5, lon=27.3, utc_offset_hours=None, settings=None):
    m = timescale.Moment.from_local(date, time, utc_offset_hours)
    return SkyState(m, ephem.Observer(lat, lon), settings)
