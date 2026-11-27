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
    p = np.where(sky[..., None], cam + (pos - cam) / np.maximum(np.linalg.norm(pos - cam, axis=-1, keepdims=True), 1e-6) * 600.0, pos)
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


def stars(shape, sky, scene, cam_key):
    """No-DOF star layer: fixed directions (seeded) above the horizon, projected through the camera,
    splatted as ~1 px gaussians on sky pixels only. Returns an (h, w, 3) radiance image in nits."""
    S = scene.get('stars')
    h, w = shape
    out = np.zeros((h, w, 3))
    if not S:
        return out
    C = scene['cameras'][cam_key]
    rng = np.random.default_rng(S['seed'])
    n = S['count']
    az = rng.uniform(0, 2 * np.pi, n)
    el = np.arcsin(rng.uniform(np.sin(np.radians(S['min_elev_deg'])), 1.0, n))
    d = np.stack([np.cos(el) * np.sin(az), np.sin(el), np.cos(el) * np.cos(az)], -1)
    mag = np.exp(rng.normal(0, S.get('sigma', 0.9), n))
    mag = np.minimum(mag / np.percentile(mag, 99.5), 1.0) * 6 + 0.05
    p = np.array(C['pos'], float)
    f = np.array(C['look_at'], float) - p
    f /= np.linalg.norm(f)
    r = np.cross([0, 1.0, 0], f)
    r /= np.linalg.norm(r)
    u = np.cross(f, r)
    t = np.tan(np.radians(C['vfov_deg']) / 2)
    ar = C['aspect'][0] / C['aspect'][1]
    z = d @ f
    ok = z > 0.1
    xs = ((d @ r) / z / (t * ar) + 1) / 2 * w
    ys = (1 - (d @ u) / z / t) / 2 * h
    acc = np.zeros((h, w))
    for x, y, m, o in zip(xs, ys, mag, ok):
        if not o or x < 1 or y < 1 or x >= w - 2 or y >= h - 2:
            continue
        xi, yi = int(x), int(y)
        fx, fy = x - xi, y - yi
        acc[yi, xi] += m * (1 - fx) * (1 - fy)
        acc[yi, xi + 1] += m * fx * (1 - fy)
        acc[yi + 1, xi] += m * (1 - fx) * fy
        acc[yi + 1, xi + 1] += m * fx * fy
    acc = gaussian_filter(acc, 0.5 * w / 1920.0 + 0.35) * S['nits'] * sky
    tint = np.array([0.92, 0.95, 1.0])
    return acc[..., None] * tint


def clouds(rgb, sky, scene, cam_key):
    """Thin night cloud on the sky layer: a fixed field in direction space (azimuth, elevation),
    densest low over the hills, faintly lit by the moon; mixed over sky pixels only."""
    S = scene.get('clouds')
    if not S:
        return rgb
    from scipy.ndimage import map_coordinates
    C = scene['cameras'][cam_key]
    h, w = sky.shape
    p = np.array(C['pos'], float)
    f = np.array(C['look_at'], float) - p
    f /= np.linalg.norm(f)
    r = np.cross([0, 1.0, 0], f)
    r /= np.linalg.norm(r)
    u = np.cross(f, r)
    t = np.tan(np.radians(C['vfov_deg']) / 2)
    ar = C['aspect'][0] / C['aspect'][1]
    yy, xx = np.mgrid[0:h, 0:w].astype(np.float64)
    nx = (xx + 0.5) / w * 2 - 1
    ny = 1 - (yy + 0.5) / h * 2
    d = f[None, None] + r[None, None] * (nx * t * ar)[..., None] + u[None, None] * (ny * t)[..., None]
    d /= np.linalg.norm(d, axis=-1, keepdims=True)
    az = np.degrees(np.arctan2(d[..., 0], d[..., 2]))
    el = np.degrees(np.arcsin(np.clip(d[..., 1], -1, 1)))
    rng = np.random.default_rng(S['seed'])
    field = np.zeros((90, 360))
    for octv, amp in ((6, 1.0), (14, 0.5), (34, 0.25)):
        g = rng.standard_normal((octv, octv * 4))
        from scipy.ndimage import zoom
        field += zoom(g, (90 / octv, 360 / (octv * 4)), order=3)[:90, :360] * amp
    field = (field - field.mean()) / field.std()
    # streaks: stretch along azimuth
    v = map_coordinates(field, [np.clip(el * 1.6, 0, 89), (az + 180) % 360], order=1, mode='wrap')
    dens = np.clip((v - S['threshold']) / 1.2, 0, 1) * np.exp(-np.clip(el, 0, 90) / S['height_deg'])
    dens *= S['opacity'] * sky
    col = display_radiance(S['color'], scene['grade']['exposure'])
    return rgb * (1 - dens[..., None]) + col * dens[..., None]


def halo(shape, pos, sky, scene, cam_key):
    """The lantern's small halo (brief: volumetric scattering low, radius <= 0.6 m, never a sphere):
    a soft additive glow round the projected flame, falling off with the world distance of the
    pixel's ray from the flame, weighted toward pixels in front of it (forward scattering)."""
    H = scene['atmosphere']['volumetric']
    h, w = shape
    L = [l for l in scene['lights'] if l['name'] == 'lantern'][0]
    C = scene['cameras'][cam_key]
    p = np.array(C['pos'], float)
    f = np.array(L['pos'], float)
    q = np.where(sky[..., None], p + (pos - p) * 0 + 1e3, pos)
    v = q - p
    vn = v / np.maximum(np.linalg.norm(v, axis=-1, keepdims=True), 1e-6)
    t = np.clip(((f - p)[None, None] * vn).sum(-1), 0, None)
    closest = p + vn * t[..., None]
    d = np.linalg.norm(closest - f, axis=-1)
    in_front = t < np.linalg.norm(q - p, axis=-1) + 0.05
    r = H.get('lantern_halo_max_radius', 0.6)
    g = np.exp(-(d / (r * 0.38)) ** 2) * in_front
    col = srgb_lin(L['color'])
    return g[..., None] * col * H.get('halo_nits', 1.2)


def bloom(x, thr, inten):
    lum = x.max(-1, keepdims=True)
    bright = x * np.clip((lum - thr) / np.maximum(lum, 1e-6), 0, None)
    h = x.shape[0]
    acc = np.zeros_like(x)
    for sig, w in ((0.004, 0.5), (0.012, 0.3), (0.035, 0.2)):
        acc += gaussian_filter(bright, sigma=(sig * h, sig * h, 0)) * w
    return x + acc * inten


def grade(rgb, pos, sky, scene, cam_key, crop=False):
    G = scene['grade']
    C = scene['cameras'][cam_key]
    x = rgb.astype(np.float64)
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
    x = bloom(x, b['threshold'], b['intensity'])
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
