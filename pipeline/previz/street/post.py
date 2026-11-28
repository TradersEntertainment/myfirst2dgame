"""Grade a street EXR (linear, Cycles) into the displayed JPEG: aerial perspective from depth, a small
sky tint where the sky model is honest but plain, exposure, ACES-like curve, split tone, bloom, vignette,
grain. Pure numpy/scipy/pillow; reads the uncompressed multilayer EXR with previz/kf1/exr.py.
"""
import math
import os
import sys

import numpy as np
from PIL import Image
from scipy.ndimage import gaussian_filter

from . import common as C

if C.PIPE not in sys.path:
    sys.path.insert(0, C.PIPE)
from previz.kf1.exr import read_exr      # noqa: E402  (namespace package import)


def lin(h):
    h = h.lstrip('#')
    c = np.array([int(h[i:i + 2], 16) / 255.0 for i in (0, 2, 4)])
    return np.where(c <= 0.04045, c / 12.92, ((c + 0.055) / 1.055) ** 2.4)


def to_srgb(x):
    x = np.clip(x, 0, 1)
    return np.where(x <= 0.0031308, x * 12.92, 1.055 * np.power(x, 1 / 2.4) - 0.055)


def aces(x):
    a, b, c, d, e = 2.51, 0.03, 2.43, 0.59, 0.14
    return np.clip((x * (a * x + b)) / (x * (c * x + d) + e), 0, 1)


def _get(ch, suffix):
    for k, v in ch.items():
        if k.endswith(suffix):
            return v
    raise KeyError(suffix)


def load(path):
    ch = read_exr(path)
    rgb = np.stack([_get(ch, 'Combined.R'), _get(ch, 'Combined.G'), _get(ch, 'Combined.B')], -1).astype(np.float32)
    depth = _get(ch, 'Depth.Z').astype(np.float32)
    return rgb, depth


def grade(exr, out, light, Lx):
    rgb, depth = load(exr)
    h, w = depth.shape
    sky = depth > 2500
    d = np.where(sky, 3000.0, depth)
    yy = (np.arange(h) / (h - 1))[:, None] * np.ones((1, w))       # 0 top .. 1 bottom
    xx = np.ones((h, 1)) * (np.arange(w) / (w - 1))[None, :]
    F = Lx['fog']
    # ---- aerial perspective: transmittance by depth beyond the play plane; in-scatter colour graded
    #      from the low horizon colour to a cooler upper colour (screen height as a proxy for altitude)
    dd = np.maximum(d - F.get('start', 18.0), 0.0)
    T = np.exp(-F['density'] * dd)
    T = np.where(sky, 1.0, T)
    fc = lin(F['hex'])[None, None, :] * (1 - yy[..., None]) ** 0 * 1.0
    fc = (lin(F['hex'])[None, None, :] * (yy[..., None]) + lin(F['top_hex'])[None, None, :] * (1 - yy[..., None]))
    # fog radiance level: the mean sky radiance near the horizon in this frame
    sky_px = rgb[sky]
    lvl = float(np.percentile(sky_px.mean(-1), 30)) if sky_px.size else float(rgb.mean())
    fogrgb = fc / max(fc.mean(), 1e-6) * lvl * F.get('level', 0.85)
    rgb = rgb * T[..., None] + fogrgb * (1 - T[..., None])
    # ---- the sky's colour toward the sun's side (the model is right, but the frame faces north and a
    #      painter's sky is graded): lighter and warmer low on the sun's side, deeper and cooler upward
    st = Lx.get('sky_tint', {})
    if st:
        key = 'low_left' if 'low_left' in st else 'low_right'
        side = (1 - xx) if key == 'low_left' else xx
        low = np.clip((yy - 0.0) / st.get('low_span', 0.45), 0, 1)                    # 0 at the top, 1 from 45 % down
        wgt = np.clip(side, 0, 1) ** 1.4 * low ** 1.3 * st['amt']
        tint = lin(st[key]) / lin(st[key]).mean()
        up = 1.0 - st.get('top_dark', 0.35) * (1 - low) ** 1.5
        cool = lin(st.get('top_hex', '#8FA2C8'))
        cool = cool / cool.mean()
        cw = (1 - low) ** 2 * st.get('top_amt', 0.25)
        skyrgb = rgb * up[..., None]
        skyrgb = skyrgb * (1 - cw[..., None]) + skyrgb * cool[None, None, :] * cw[..., None]
        skyrgb = skyrgb * (1 - wgt[..., None]) + skyrgb * tint[None, None, :] * (1 + 0.4 * wgt[..., None]) * wgt[..., None]
        rgb = np.where(sky[..., None], skyrgb, rgb)
    # ---- high thin clouds (painted in the sky only): streaks lit from below on the sun's side
    cl = Lx.get('clouds')
    if cl:
        rng = np.random.default_rng(cl.get('seed', 4))
        sh, sw = max(8, h // 6), max(8, w // 6)
        nz = rng.normal(0, 1, (sh, sw))
        nz = gaussian_filter(nz, sigma=(1.2, 9.0), mode='wrap') + 0.5 * gaussian_filter(rng.normal(0, 1, (sh, sw)), sigma=(0.6, 3.0), mode='wrap')
        nz = (nz - nz.mean()) / (nz.std() + 1e-6)
        from PIL import Image as _I
        big = np.asarray(_I.fromarray(nz.astype(np.float32)).resize((w, h), _I.BICUBIC))
        a = np.clip((big - cl.get('thr', 0.9)) / 0.9, 0, 1) ** 1.3 * cl.get('amt', 0.5)
        band = np.clip(1 - np.abs(yy - cl.get('y', 0.18)) / cl.get('half', 0.16), 0, 1)
        a = a * band
        # underside: where the field increases downward -> lit from below
        under = np.clip(np.gradient(big, axis=0) * 3.0, 0, 1)
        side = (1 - xx) if cl.get('sun', 'left') == 'left' else xx
        warm = np.clip(0.25 + 0.75 * side, 0, 1) * (0.4 + 0.6 * under)
        cw, cc = lin(cl['lit']), lin(cl['shade'])
        ccol = cc[None, None, :] * (1 - warm[..., None]) + cw[None, None, :] * warm[..., None]
        loc = gaussian_filter(rgb.mean(-1), sigma=h * 0.05)
        crgb = ccol / max(ccol.mean(), 1e-6) * loc[..., None] * cl.get('gain', 1.05)
        rgb = np.where(sky[..., None], rgb * (1 - a[..., None]) + crgb * a[..., None], rgb)
    # ---- exposure + curve
    x = rgb * Lx['exposure']
    x = x + bloom_part(x)
    G = Lx['grade']
    y = aces(x * 1.0)
    # contrast around mid grey (in display space)
    y = np.clip((y - 0.18) * G['contrast'] + 0.18, 0, 1)
    lum = (y * np.array([0.2126, 0.7152, 0.0722])).sum(-1, keepdims=True)
    y = lum + (y - lum) * G['sat']
    sh = np.clip(1 - lum / 0.25, 0, 1)
    hi = np.clip((lum - 0.6) / 0.4, 0, 1)
    y = y * (1 - G['shadow_amt'] * sh) + lin(G['shadow']) * G['shadow_amt'] * sh * 0.6
    y = y * (1 - G['high_amt'] * hi) + lin(G['high']) * G['high_amt'] * hi
    # vignette
    r = np.hypot((xx - 0.5) * 1.0, (yy - 0.5) * 0.75)
    v = 1 - 0.32 * np.clip(r / 0.62, 0, 1) ** 2.2
    y = y * v[..., None]
    s = to_srgb(y)
    rng = np.random.default_rng(3)
    s = s + rng.normal(0, 0.012, s.shape[:2])[..., None]
    img = Image.fromarray((np.clip(s, 0, 1) * 255 + 0.5).astype(np.uint8))
    img.save(out, quality=92)
    return out


def bloom_part(x):
    lum = x.max(-1, keepdims=True)
    thr = 1.2
    bright = x * np.clip((lum - thr) / np.maximum(lum, 1e-6), 0, None)
    h = x.shape[0]
    acc = np.zeros_like(x)
    for sig, w in ((0.003, 0.5), (0.01, 0.3), (0.03, 0.2)):
        acc += gaussian_filter(bright, sigma=(sig * h, sig * h, 0)) * w
    return acc * 0.5
