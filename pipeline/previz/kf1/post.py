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


def fog(rgb, pos, sky, cam, F, G):
    """Exponential height fog (Unreal form): density(y) = d * exp(-k * y); optical depth along the
    view ray from 'start' metres; inscattered colour = 'inscattering' scaled to nits."""
    d0 = F['density'] * G.get('fog_scale', 1.0)
    k = F['height_falloff']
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
    ins = srgb_lin(F['inscattering']) * G.get('fog_nits', 0.25) / max(srgb_lin(F['inscattering']).max(), 1e-6)
    return rgb * T + ins * (1 - T)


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
    x = fog(x, pos, sky, C['pos'], scene['atmosphere']['height_fog'], G)
    sm = scene['atmosphere'].get('sea_mist')
    if sm and cam_key in sm.get('frames', []):
        # sea mist: a dense layer below top_y (the lower town), thinning upward over 3 m
        depth_below = np.clip(sm['top_y'] - pos[..., 1], 0, None)
        dist = np.linalg.norm(pos - np.asarray(C['pos']), axis=-1)
        a = 1 - np.exp(-sm['density'] * dist * np.clip(depth_below / 3.0, 0, 1))
        a = np.where(sky, 0.0, a)[..., None]
        mist = srgb_lin('#8A93A6') * G.get('fog_nits', 0.25) * 1.6
        x = x * (1 - a) + mist * a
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
