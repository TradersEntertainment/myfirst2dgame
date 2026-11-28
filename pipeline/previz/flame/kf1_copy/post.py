"""COPY of pipeline/previz/kf1/post.py for the flame book (bloom kernels configurable; nothing else changed).
"""
"""The KF1 grade: linear EXR (nits, from build_kf1.py) -> the displayed sRGB frame.

Order (Unreal's post chain, simplified): exponential height fog from the position pass ->
exposure -> bloom (threshold on the exposed linear image, practicals only) -> white balance ->
filmic tone curve (per channel, ACES-like, as Unreal's) -> contrast / saturation / shadow and
highlight tint (scene.json 'grade') -> vignette -> grain -> letterbox. No painterly filter, no
chromatic aberration, no lens dirt.
"""
import math

import numpy as np
from PIL import Image
from scipy.ndimage import gaussian_filter

from exr import read_exr


def srgb_lin(h):
    h = h.lstrip('#')
    c = np.array([int(h[i:i + 2], 16) / 255.0 for i in (0, 2, 4)])
    return np.where(c <= 0.04045, c / 12.92, ((c + 0.055) / 1.055) ** 2.4)


def lin_to_srgb(x):
    x = np.clip(x, 0, 1)
    return np.where(x <= 0.0031308, x * 12.92, 1.055 * np.power(x, 1 / 2.4) - 0.055)


def get(ch, suffix):
    for k, v in ch.items():
        if k.endswith(suffix):
            return v
    raise KeyError(suffix)


def load(exr_path):
    ch = read_exr(exr_path)
    rgb = np.stack([get(ch, 'Combined.R'), get(ch, 'Combined.G'), get(ch, 'Combined.B')], -1)
    pos_b = np.stack([get(ch, 'Position.X'), get(ch, 'Position.Y'), get(ch, 'Position.Z')], -1)
    pos_s = pos_b[..., [0, 2, 1]]                    # Blender (x, y, z) -> S (x, z_b -> y, y_b -> z)
    depth = get(ch, 'Depth.Z')
    sky = depth > 5000
    return rgb, pos_s, depth, sky


def blackbody_rgb(k):
    """Approximate linear-sRGB white of a blackbody (Tanner Helland fit), normalised to G."""
    t = k / 100.0
    r = 255.0 if t <= 66 else 329.698727446 * (t - 60) ** -0.1332047592
    g = 99.4708025861 * math.log(t) - 161.1195681661 if t <= 66 else 288.1221695283 * (t - 60) ** -0.0755148492
    b = 255.0 if t >= 66 else (0.0 if t <= 19 else 138.5177312231 * math.log(t - 10) - 305.0447927307)
    c = np.clip(np.array([r, g, b]) / 255.0, 0, 1)
    c = np.where(c <= 0.04045, c / 12.92, ((c + 0.055) / 1.055) ** 2.4)
    return c / c[1]


def aces(x):
    a, b, c, d, e = 2.51, 0.03, 2.43, 0.59, 0.14
    return np.clip((x * (a * x + b)) / (x * (c * x + d) + e), 0, 1)


def aces_inverse(y):
    """x with aces(x) = y (per channel, numeric)."""
    y = np.clip(np.asarray(y, float), 0, 0.98)
    lo, hi = np.zeros_like(y), np.full_like(y, 50.0)
    for _ in range(60):
        mid = (lo + hi) / 2
        m = aces(mid) < y
        lo = np.where(m, mid, lo)
        hi = np.where(m, hi, mid)
    return (lo + hi) / 2


def display_radiance(hexc, exposure):
    """Scene radiance (nits) that the grade displays as this sRGB colour (before contrast / tint)."""
    return aces_inverse(srgb_lin(hexc)) / exposure


def fog(rgb, pos, sky, cam, F, G):
    """Exponential height fog (Unreal form): density(y) = d * exp(-k * y); optical depth along the
    view ray from 'start' metres; inscattered colour = 'inscattering' scaled to nits."""
    # Unreal's units: FogDensity and FogHeightFalloff are per 1000 cm internally -> per metre x 0.1
    d0 = F['density'] * 0.1 * G.get('fog_scale', 1.0)
    k = F['height_falloff'] * 0.1
    cam = np.asarray(cam, np.float64)
    p = np.where(sky[..., None], cam + (pos - cam) / np.maximum(np.linalg.norm(pos - cam, axis=-1, keepdims=True), 1e-6) * 60.0, pos)
    v = p - cam
    L = np.linalg.norm(v, axis=-1)
    s = F['start']
    Leff = np.maximum(L - s, 0.0)
    y0 = cam[1] + v[..., 1] * np.minimum(s / np.maximum(L, 1e-6), 1.0)
    dy = v[..., 1] / np.maximum(L, 1e-6)
    kk = k * dy * Leff
    with np.errstate(over='ignore', invalid='ignore', divide='ignore'):
        integ = np.where(np.abs(kk) > 1e-4, (1 - np.exp(-kk)) / np.where(np.abs(kk) > 1e-4, kk, 1.0), 1.0)
    tau = d0 * np.exp(-k * y0) * Leff * integ
    T = np.exp(-tau)[..., None]
    ins = display_radiance(F['inscattering'], G['exposure']) * G.get('fog_gain', 1.0)
    return rgb * T + ins * (1 - T)


def _cam(C):
    p = np.array(C['pos'], float)
    f = np.array(C['look_at'], float) - p
    f /= np.linalg.norm(f)
    r = np.cross([0, 1.0, 0], f)
    r /= np.linalg.norm(r)
    u = np.cross(f, r)
    t = np.tan(np.radians(C['vfov_deg']) / 2)
    ar = C['aspect'][0] / C['aspect'][1]
    return p, f, r, u, t, ar


def _dir(az, alt):
    az, alt = np.radians(az), np.radians(alt)
    return np.stack([np.cos(alt) * np.sin(az), np.sin(alt), np.cos(alt) * np.cos(az)], -1)


def _proj(C, d, w, h):
    p, f, r, u, t, ar = _cam(C)
    z = d @ f
    x = ((d @ r) / np.maximum(z, 1e-6) / (t * ar) + 1) / 2 * w
    y = (1 - (d @ u) / np.maximum(z, 1e-6) / t) / 2 * h
    return x, y, z


_SKY = None


def _sky_data():
    global _SKY
    if _SKY is None:
        import json
        import os
        with open(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'sky_kf1.json')) as f:
            _SKY = json.load(f)
    return _SKY


def bv_rgb(bv):
    """Approximate star colour from B-V (blue-white .. orange), linear, normalised to max 1."""
    t = np.clip((bv + 0.3) / 2.0, 0, 1)
    r = 0.78 + 0.22 * np.clip(t * 2.2, 0, 1)
    g = 0.86 + 0.1 * (1 - abs(t - 0.35) * 2) - 0.18 * np.clip(t - 0.5, 0, 1)
    b = 1.0 - 0.55 * np.clip(t - 0.2, 0, 1)
    c = np.stack([r, g, b], -1)
    return c / c.max(-1, keepdims=True)


def stars(shape, sky, scene, cam_key):
    """The real sky of 05:17 (sky_kf1.json): every star to mag 5.8 at its computed place, flux by
    magnitude, colour by B-V, ~1 px and sharp (a no-DOF sky layer, ART 6.2); plus the faint Milky Way."""
    S = scene.get('stars')
    h, w = shape
    out = np.zeros((h, w, 3))
    if not S:
        return out
    C = scene['cameras'][cam_key]
    D = _sky_data()
    st = np.array([s[:4] for s in D['stars']], float)
    d = _dir(st[:, 0], st[:, 1])
    x, y, z = _proj(C, d, w, h)
    flux = (10 ** (-0.4 * (st[:, 2] - S.get('ref_mag', 1.0)))) ** S.get('gamma', 0.75)
    # extinction toward the horizon (airmass) and the limiting magnitude of a town before dawn
    am = 1.0 / np.maximum(np.sin(np.radians(np.maximum(st[:, 1], 0.5))), 0.06)
    flux *= 10 ** (-0.4 * 0.25 * (am - 1)) * (st[:, 2] < S.get('limit_mag', 5.6))
    col = bv_rgb(st[:, 3])
    scale = w / 1920.0
    for k in range(len(st)):
        if z[k] < 0.1 or not (1 <= x[k] < w - 2 and 1 <= y[k] < h - 2) or flux[k] < 1e-4:
            continue
        xi, yi = int(x[k]), int(y[k])
        fx, fy = x[k] - xi, y[k] - yi
        v = flux[k] * col[k]
        out[yi, xi] += v * (1 - fx) * (1 - fy)
        out[yi, xi + 1] += v * fx * (1 - fy)
        out[yi + 1, xi] += v * (1 - fx) * fy
        out[yi + 1, xi + 1] += v * fx * fy
    core = gaussian_filter(out, (0.45 * scale + 0.3, 0.45 * scale + 0.3, 0))
    glow = gaussian_filter(out, (2.2 * scale, 2.2 * scale, 0)) * 0.12
    out = (core + glow) * S['nits']
    # the Milky Way: outline polygons rasterised in screen space, soft, very faint
    from PIL import Image, ImageDraw
    mw = Image.new('F', (w, h), 0.0)
    dr = ImageDraw.Draw(mw)
    for poly in D['milky_way']:
        pts = np.array(poly['pts'], float)
        if len(pts) < 3 or pts[:, 1].max() < -5:
            continue
        dd = _dir(pts[:, 0], pts[:, 1])
        px, py, pz = _proj(C, dd, w, h)
        if (pz < 0.2).any():
            continue
        lev = int(''.join(ch for ch in str(poly['level']) if ch.isdigit()) or 1)
        dr.polygon(list(zip(px.tolist(), py.tolist())), fill=0.22 * lev)
    mwa = gaussian_filter(np.asarray(mw, np.float64), 6 * scale + 1)
    mwa = np.clip(mwa, 0, 1.2)
    out += mwa[..., None] * np.array([0.85, 0.9, 1.0]) * S.get('milky_way_nits', 0.0)
    return out * sky[..., None]


def moon(rgb, sky, scene, cam_key):
    """The old moon: a thin waning crescent at the brief's moon direction, lit limb toward the sun
    (below the eastern horizon), earthshine faintly on the dark side. Drawn only where it is in frame."""
    M = scene.get('moon_disc')
    if not M:
        return rgb
    C = scene['cameras'][cam_key]
    h, w = sky.shape
    d = np.array(scene['lights'][1]['toward'], float)
    d /= np.linalg.norm(d)
    x, y, z = _proj(C, d[None], w, h)
    if z[0] < 0.2 or not (-20 < x[0] < w + 20 and -20 < y[0] < h + 20):
        return rgb
    p, f, r, u, t, ar = _cam(C)
    px_per_rad = h / 2 / t
    R = np.radians(M['radius_deg']) * px_per_rad
    yy, xx = np.mgrid[0:h, 0:w].astype(np.float64)
    dx, dy = xx - x[0], yy - y[0]
    disc = np.clip(R + 0.5 - np.hypot(dx, dy), 0, 1)
    sun = _dir(np.array([M['sun_az']]), np.array([M['sun_alt']]))[0]
    sx, sy, _ = _proj(C, (d + (sun - d) * 0.02)[None], w, h)
    v = np.array([sx[0] - x[0], sy[0] - y[0]])
    v /= max(np.linalg.norm(v), 1e-6)
    k = 1 - 2 * M['phase']                       # terminator offset: lit fraction = phase
    lit = np.clip((dx * v[0] + dy * v[1]) / max(R, 1e-6) - k, 0, 1) * 4
    lit = np.clip(lit, 0, 1) * disc
    col = display_radiance('#E8E2D0', scene['grade']['exposure']) * M['gain']
    es = display_radiance('#3E4660', scene['grade']['exposure'])
    glow = gaussian_filter(lit, R * 1.5 + 1) * 0.6
    out = rgb * (1 - disc[..., None]) + es * disc[..., None]
    out = out + col * (lit[..., None] + glow[..., None] * 0.3)
    return np.where(sky[..., None], out, rgb)


def clouds(rgb, sky, scene, cam_key):
    """A few long strokes of thin high cloud, drawn in direction space (azimuth, altitude) so both
    cameras see the same sky; brighter on the side toward the (old) moon, which they catch."""
    S = scene.get('clouds')
    if not S:
        return rgb
    C = scene['cameras'][cam_key]
    h, w = sky.shape
    p, f, r, u, t, ar = _cam(C)
    yy, xx = np.mgrid[0:h, 0:w].astype(np.float64)
    nx = (xx + 0.5) / w * 2 - 1
    ny = 1 - (yy + 0.5) / h * 2
    d = f[None, None] + r[None, None] * (nx * t * ar)[..., None] + u[None, None] * (ny * t)[..., None]
    d /= np.linalg.norm(d, axis=-1, keepdims=True)
    az = np.degrees(np.arctan2(d[..., 0], d[..., 2]))
    alt = np.degrees(np.arcsin(np.clip(d[..., 1], -1, 1)))
    rng = np.random.default_rng(S['seed'])
    dens = np.zeros((h, w))
    for st in S['strokes']:
        pts = np.array(st['pts'], float)
        best = np.full((h, w), 1e9)
        along = np.zeros((h, w))
        L = 0.0
        for (a0, b0), (a1, b1) in zip(pts[:-1], pts[1:]):
            da, db = a1 - a0, b1 - b0
            l2 = da * da + db * db
            tt = np.clip(((az - a0) * da + (alt - b0) * db) / l2, 0, 1)
            dist = np.hypot(az - (a0 + tt * da), (alt - (b0 + tt * db)) * 2.2)
            m = dist < best
            best = np.where(m, dist, best)
            along = np.where(m, L + tt * np.sqrt(l2), along)
            L += np.sqrt(l2)
        taper = np.sin(np.pi * np.clip(along / L, 0, 1)) ** 0.7
        ripple = 0.7 + 0.3 * np.sin(along * 1.7 + rng.uniform(0, 6))
        dens += np.exp(-(best / st['width']) ** 2) * taper * ripple * st['opacity']
    dens = np.clip(dens, 0, 0.85) * sky
    moon = np.array(scene['lights'][1]['toward'], float)
    lit = np.clip((d @ (moon / np.linalg.norm(moon)) + 0.2) / 1.2, 0, 1) ** 2
    col = display_radiance(S['color'], scene['grade']['exposure'])
    col_lit = display_radiance(S['color_lit'], scene['grade']['exposure'])
    c = col[None, None] * (1 - lit[..., None]) + col_lit[None, None] * lit[..., None]
    return rgb * (1 - dens[..., None]) + c * dens[..., None]


def aerial(rgb, pos, sky, scene, cam_key):
    """Aerial perspective for the far layers: with distance every layer moves toward one value a step
    darker than the horizon sky (so the ridge stays a silhouette): lighter, bluer and flatter in steps."""
    A = scene['atmosphere'].get('aerial')
    if not A:
        return rgb
    C = scene['cameras'][cam_key]
    dist = np.linalg.norm(pos - np.asarray(C['pos'], float), axis=-1)
    T = np.exp(-np.maximum(dist - A['start'], 0) / A['length'])
    T = np.where(sky, 1.0, T)[..., None]
    col = display_radiance(A['color'], scene['grade']['exposure'])
    return rgb * T + col * (1 - T)


def halo(shape, pos, sky, scene, cam_key):
    """The lantern's small halo (brief: volumetric scattering low, radius <= 0.6 m, never a sphere):
    a soft additive glow round the flame, falling off with the world distance of each pixel's view ray
    from the flame, only where the ray passes the flame before it hits something."""
    H = scene['atmosphere']['volumetric']
    L = [l for l in scene['lights'] if l['name'] == 'lantern'][0]
    C = scene['cameras'][cam_key]
    p = np.array(C['pos'], float)
    f = np.array(L['pos'], float)
    q = np.where(sky[..., None], p + 1e3, pos)
    v = q - p
    vn = v / np.maximum(np.linalg.norm(v, axis=-1, keepdims=True), 1e-6)
    t = np.clip(((f - p)[None, None] * vn).sum(-1), 0, None)
    d = np.linalg.norm(p + vn * t[..., None] - f, axis=-1)
    in_front = t < np.linalg.norm(q - p, axis=-1) + 0.05
    r = H.get('lantern_halo_max_radius', 0.6)
    g = np.exp(-(d / (r * 0.38)) ** 2) * in_front
    return g[..., None] * srgb_lin(L['color']) * H.get('halo_nits', 1.2)


def bloom(x, thr, inten, kernels=((0.004, 0.5), (0.012, 0.3), (0.035, 0.2)), ref_h=None):
    lum = x.max(-1, keepdims=True)
    bright = x * np.clip((lum - thr) / np.maximum(lum, 1e-6), 0, None)
    h = x.shape[0]
    acc = np.zeros_like(x)
    h = ref_h or h            # flame book: kernels refer to the full frame's height (crops keep 1080)
    for sig, w in kernels:
        acc += gaussian_filter(bright, sigma=(sig * h, sig * h, 0)) * w
    return x + acc * inten


def grade(rgb, pos, sky, scene, cam_key, crop=False):
    G = scene['grade']
    C = scene['cameras'][cam_key]
    x = rgb.astype(np.float64)
    x = aerial(x, pos, sky, scene, cam_key)
    x = moon(x, sky, scene, cam_key)
    x = clouds(x, sky, scene, cam_key)
    x = fog(x, pos, sky, C['pos'], scene['atmosphere']['height_fog'], G)
    x = x + stars(x.shape[:2], sky, scene, cam_key) * np.exp(-0.15 * G.get('fog_scale', 1.0))
    sm = scene['atmosphere'].get('sea_mist')
    if sm and cam_key in sm.get('frames', []):
        # sea mist: a dense layer below top_y (the lower town), thinning upward over 3 m
        depth_below = np.clip(sm['top_y'] - pos[..., 1], 0, None)
        dist = np.linalg.norm(pos - np.asarray(C['pos']), axis=-1)
        a = 1 - np.exp(-sm['density'] * dist * np.clip(depth_below / 3.0, 0, 1))
        a = np.where(sky, 0.0, a)[..., None]
        mist = display_radiance('#4C5466', G['exposure'])
        x = x * (1 - a) + mist * a
    x = x + halo(x.shape[:2], pos, sky, scene, cam_key)
    x = x * G['exposure']
    b = G['bloom']
    x = bloom(x, b['threshold'], b['intensity'], tuple(tuple(k) for k in b.get('kernels', ((0.004, 0.5), (0.012, 0.3), (0.035, 0.2)))), b.get('ref_h'))
    wb = blackbody_rgb(6500) / blackbody_rgb(G['white_balance_k'])
    x = x * wb
    y = aces(x)
    # contrast about mid grey in log space, saturation about luma
    eps = 1e-5
    mid = 0.18
    y = np.exp(np.log(np.maximum(y, eps) / mid) * G['contrast']) * mid
    y = np.clip(y, 0, 1)
    luma = (y * np.array([0.2126, 0.7152, 0.0722])).sum(-1, keepdims=True)
    y = luma + (y - luma) * G['saturation']
    st, sw = G['shadow_tint']
    ht, hw = G['highlight_tint']
    sh = np.clip(1 - luma / 0.18, 0, 1) ** 1.5
    hi = np.clip((luma - 0.5) / 0.5, 0, 1)
    stc = srgb_lin(st)
    stc = stc / max(stc.mean(), 1e-6)
    htc = srgb_lin(ht)
    htc = htc / max(htc.mean(), 1e-6)
    y = y * (1 + (stc - 1) * sw * sh) * (1 + (htc - 1) * hw * hi)
    out = lin_to_srgb(y)
    h, w = out.shape[:2]
    if not crop:
        yy, xx = np.mgrid[0:h, 0:w]
        r = np.sqrt(((xx - w / 2) / (w / 2)) ** 2 * 0.75 + ((yy - h / 2) / (h / 2)) ** 2 * 0.75)
        out = out * (1 - G['vignette'] * np.clip(r - 0.35, 0, None) ** 1.6)[..., None]
    rng = np.random.default_rng(1717)
    g = gaussian_filter(rng.standard_normal((h, w)), 0.6) * G['grain'] * 0.35
    out = out + g[..., None] * (0.35 + 0.65 * (1 - out))
    return np.clip(out, 0, 1)


def letterbox(img, ratio, full_h):
    h, w = img.shape[:2]
    out = np.zeros((full_h, w, 3))
    vis = int(round(w / ratio))
    top = (full_h - vis) // 2
    out[top:top + vis] = img[top:top + vis] if h == full_h else img[:vis]
    return out


def grade_file(exr, out_path, scene, cam_key, crop=False):
    rgb, pos, depth, sky = load(exr)
    img = grade(rgb, pos, sky, scene, cam_key, crop)
    C = scene['cameras'][cam_key]
    if C.get('letterbox') and not crop:
        img = letterbox(img, C['letterbox'], img.shape[0])
    Image.fromarray((img * 255 + 0.5).astype(np.uint8)).save(out_path, quality=93)
    return img
