"""Display path for the flame look-dev (numpy): linear nits -> exposure -> flame-safe bloom -> ACES -> sRGB.

The KF1 grade (pipeline/previz/kf1/post.py) blooms everything above an exposed value of 1.0 with kernels of
0.4 %, 1.2 % and 3.5 % of the frame height at intensity 0.35. A 45-nit flame exposed at 0.3 is 13.5: the
bloom then paints a disc several times the flame's own 6 px, and the flame reads as a blob or a bulb
(FLAME_BOOK §6 "why the blob"). The flame-safe bloom keeps the same kind of kernel but measures it on the
energy ABOVE a high threshold, with a tight kernel and a small weight, so the teardrop survives at 6 px.
"""
import os

import numpy as np
from scipy.ndimage import gaussian_filter

FLAME_SAFE_BLOOM = {'threshold': 3.0, 'intensity': 0.10, 'kernels': ((0.0012, 0.55), (0.004, 0.30), (0.012, 0.15))}
KF1_BLOOM = {'threshold': 1.0, 'intensity': 0.35, 'kernels': ((0.004, 0.5), (0.012, 0.3), (0.035, 0.2))}


def aces(x):
    a, b, c, d, e = 2.51, 0.03, 2.43, 0.59, 0.14
    return np.clip((x * (a * x + b)) / (x * (c * x + d) + e), 0, 1)


def lin_to_srgb(x):
    x = np.clip(x, 0, 1)
    return np.where(x <= 0.0031308, x * 12.92, 1.055 * np.power(x, 1 / 2.4) - 0.055)


def bloom(x, B, ref_h=None):
    h = ref_h or x.shape[0]
    lum = x.max(-1, keepdims=True)
    bright = x * np.clip((lum - B['threshold']) / np.maximum(lum, 1e-6), 0, None)
    acc = np.zeros_like(x)
    for sig, w in B['kernels']:
        acc += gaussian_filter(bright, sigma=(sig * h, sig * h, 0)) * w
    return x + acc * B['intensity']


def grade(rgb, exposure=0.3, bloom_cfg=FLAME_SAFE_BLOOM, ref_h=1080, grain=0.0):
    """ref_h: the frame height the bloom kernels refer to (a crop of a 1080p frame keeps 1080)."""
    x = rgb.astype(np.float64) * exposure
    if bloom_cfg:
        x = bloom(x, bloom_cfg, ref_h)
    y = lin_to_srgb(aces(x))
    if grain:
        rng = np.random.default_rng(1717)
        y = y + gaussian_filter(rng.standard_normal(y.shape[:2]), 0.6)[..., None] * grain * 0.35 * (0.35 + 0.65 * (1 - y))
    return np.clip(y, 0, 1)


def tmpdir(*sub):
    """Scratch: $SUNTURN_FLAME_TMP, else the system temp dir + sunturn-flame (Windows-safe)."""
    import tempfile
    root = os.environ.get('SUNTURN_FLAME_TMP') or os.path.join(tempfile.gettempdir(), 'sunturn-flame')
    p = os.path.join(root, *sub)
    os.makedirs(p, exist_ok=True)
    return p
