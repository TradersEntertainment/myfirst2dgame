"""Grade a street EXR (linear, Cycles, film transparent) into the displayed JPEG.

Round 2 order (all in the linear scene domain, before the curve):
  1. aerial haze beyond z ~10 by depth: each layer's contrast cut toward the sky's low colour (dusk) or one cool
     silhouette value (night), each layer lighter than the one in front (LIGHTS[...]['haze']);
  2. the painted sky behind the geometry's alpha: a 2D gradient given in DISPLAY colours (sky_paint) and turned
     back into scene radiance through the inverse of this file's curve, so the hexes are what the eye gets;
     the night's first paleness low on the right;
  3. high thin clouds (dusk), stars in the upper-left two thirds (night);
  4. a soft painted plume from the chimney (the volume was grainy): lit from the left by dusk, from below by
     the bakery at dawn;
  5. the lane darkened toward the bottom edge;
  6. exposure, bloom, ACES-like curve, contrast, split tone, vignette, grain.
Every size in pixels is given for a 1920-wide frame and scaled by width/1920, so the 4K final matches.
Pure numpy/scipy/pillow; reads the uncompressed multilayer EXR with previz/kf1/exr.py.
"""
import sys

import numpy as np
from PIL import Image
from scipy.ndimage import gaussian_filter

from . import common as C

if C.PIPE not in sys.path:
    sys.path.insert(0, C.PIPE)
from previz.kf1.exr import read_exr      # noqa: E402  (namespace package import)

ACES = (2.51, 0.03, 2.43, 0.59, 0.14)


def lin(h):
    h = h.lstrip('#')
    c = np.array([int(h[i:i + 2], 16) / 255.0 for i in (0, 2, 4)])
    return np.where(c <= 0.04045, c / 12.92, ((c + 0.055) / 1.055) ** 2.4)


def to_srgb(x):
    x = np.clip(x, 0, 1)
    return np.where(x <= 0.0031308, x * 12.92, 1.055 * np.power(x, 1 / 2.4) - 0.055)


def aces(x):
    a, b, c, d, e = ACES
    return np.clip((x * (a * x + b)) / (x * (c * x + d) + e), 0, 1)


def aces_inv(y):
    a, b, c, d, e = ACES
    y = np.clip(y, 0, 0.985)
    A = y * c - a
    B_ = y * d - b
    Cc = y * e
    disc = np.maximum(B_ * B_ - 4 * A * Cc, 0)
    return (-B_ - np.sqrt(disc)) / (2 * A)


def _get(ch, suffix):
    for k, v in ch.items():
        if k.endswith(suffix):
            return v
    raise KeyError(suffix)


def load(path, index=False):
    ch = read_exr(path)
    rgb = np.stack([_get(ch, 'Combined.R'), _get(ch, 'Combined.G'), _get(ch, 'Combined.B')], -1).astype(np.float32)
    try:
        alpha = _get(ch, 'Combined.A').astype(np.float32)
    except KeyError:
        alpha = np.ones(rgb.shape[:2], np.float32)
    depth = _get(ch, 'Depth.Z').astype(np.float32)
    if not index:
        return rgb, alpha, depth
    idx = np.zeros(rgb.shape[:2], np.float32)
    for name in ('Object Index.X', 'IndexOB.X'):
        try:
            idx = _get(ch, name).astype(np.float32)
            break
        except KeyError:
            pass
    return rgb, alpha, depth, idx


def load_flame(path):
    """The 'flame' light group's own contribution (Combined_flame), or None."""
    ch = read_exr(path)
    try:
        return np.stack([_get(ch, 'Combined_flame.R'), _get(ch, 'Combined_flame.G'), _get(ch, 'Combined_flame.B')], -1).astype(np.float32)
    except KeyError:
        return None


def flame_colour(rgb, flame, P, k):
    """Round 3, ruling 2: by moonlight nothing keeps its hue; a flame gives colour back. The share of each
    pixel's light that comes from the flames (light group pass) decides how much of its saturation it keeps;
    the rest goes toward a silver value with a cold tint."""
    w = np.array([0.2126, 0.7152, 0.0722], np.float32)
    lt = (rgb * w).sum(-1)
    lf = (np.maximum(flame, 0) * w).sum(-1)
    r = np.clip(lf / np.maximum(lt, 1e-7), 0, 1)
    r = gaussian_filter(r, P.get('blur', 1.5) * k) ** P.get('gamma', 0.7)
    s = P['sat'] + (1 - P['sat']) * r
    lum = lt[..., None]
    tint = lin(P['tint'])
    tint = tint / (tint * w).sum()
    grey = lum * (1 - P['tint_amt'] + P['tint_amt'] * tint[None, None, :])
    grey = grey * (1 - r[..., None]) + lum * r[..., None]
    return grey + (rgb - lum) * s[..., None]


def mist(rgb, alpha, depth, flame, P, Lx, k):
    """A thin low mist lying in the lane: its density falls with height above the street (from the depth
    pass and the camera), grows with the distance looked through; lit by the moon, and warm where a flame's
    light reaches it."""
    from .render import CAM
    h, w = depth.shape
    t = np.tan(np.radians(CAM['vfov']) / 2)
    tan_b = -CAM['h'] / (CAM['dist'] + 2.5)
    tan_c = (CAM['ground_frac'] * 2 * t - t) + tan_b
    vv = (np.arange(h) + 0.5) / h
    ty = (tan_c + (0.5 - vv) * 2 * t)[:, None]
    d = np.where(alpha > 0.5, depth, 60.0)
    y = CAM['h'] + d * ty
    a = P['amt'] * np.exp(-np.maximum(y, 0) / P['height']) * (1 - np.exp(-np.maximum(d - 3.0, 0) / P['dist']))
    a = np.clip(a, 0, 0.9)[..., None] * np.clip(alpha, 0, 1)[..., None]
    col = display_to_scene(lin(P['hex']), Lx)[None, None, :] * np.ones_like(rgb)
    if flame is not None:
        col = col + gaussian_filter(flame, (24 * k, 24 * k, 0)) * P.get('glow', 0.3) * 4.0
    return rgb * (1 - a) + col * a


def reflect(rgb, mask, R, k):
    """The wet line's reflection, painted: inside the mask each pixel takes the picture mirrored about the
    mask's top edge (the kerb), squashed `squash` times (a flat puddle seen from a 2 m eye would mirror only the
    facades' foot; this is the painter's wet street), blurred into streaks, times `amount`."""
    h, w = mask.shape
    cols = np.nonzero(mask.any(0))[0]
    if len(cols) == 0:
        return rgb
    top = np.full(w, -1, int)
    top[cols] = mask[:, cols].argmax(0)
    rk = int(np.median(top[cols]))
    rows = np.arange(h)[:, None]
    src = np.clip(rk - (rows - rk) * R['squash'], 0, h - 1).astype(int)
    src = np.repeat(src, w, 1)
    # small horizontal ripples (the water is not glass)
    xs = np.arange(w)[None, :] + (R.get('ripple', 0.0) * k * np.sin(rows * 0.9 / k + np.arange(w)[None, :] * 0.013)).astype(int)
    ref = rgb[src, np.clip(xs, 0, w - 1)]
    by, bx = R['blur']
    ref = gaussian_filter(ref, sigma=(by * k, bx * k, 0))
    m = gaussian_filter(mask.astype(np.float32), 0.8 * k)[..., None]
    return rgb + m * ref * R['amount']


def display_to_scene(disp_lin, Lx):
    """Linear display colour (what the eye should get, before vignette) -> scene radiance before exposure."""
    G = Lx['grade']
    y = (disp_lin - 0.18) / G['contrast'] + 0.18
    return aces_inv(y) / Lx['exposure']


def paint_sky(h, w, Lx):
    """The painted sky in scene radiance (h, w, 3)."""
    P = Lx['sky_paint']
    yy = (np.arange(h) / (h - 1))[:, None] * np.ones((1, w))
    xx = np.ones((h, 1)) * (np.arange(w) / (w - 1))[None, :]
    v = np.clip(yy / P['horizon_v'], 0, 1) ** P.get('glow', 1.5)        # 0 top .. 1 at the horizon
    cols = {k: lin(P[k]) for k in ('low_left', 'low_right', 'top_left', 'top_right')}
    low = cols['low_left'] * (1 - xx[..., None]) + cols['low_right'] * xx[..., None]
    top = cols['top_left'] * (1 - xx[..., None]) + cols['top_right'] * xx[..., None]
    disp = top * (1 - v[..., None]) + low * v[..., None]
    pale = P.get('pale')
    if pale:
        x0, x1 = pale['x']
        v0, v1 = pale['v']
        ax = np.clip((xx - x0) / (x1 - x0), 0, 1) ** 1.2
        ay = np.clip((yy - v0) / (v1 - v0), 0, 1)
        a = ax * ay ** 1.4 * pale.get('amt', 1.0)
        c = lin(pale['steel'])[None, None, :] * (1 - ay[..., None] ** 2) + lin(pale['rose'])[None, None, :] * ay[..., None] ** 2
        disp = disp * (1 - a[..., None]) + c * a[..., None]
    # a faint large-scale variation so the paint is not a CG ramp
    rng = np.random.default_rng(11)
    n = gaussian_filter(rng.normal(0, 1, (max(4, h // 24), max(4, w // 24))), 3.0)
    n = np.asarray(Image.fromarray((n / (n.std() + 1e-6)).astype(np.float32)).resize((w, h), Image.BICUBIC))
    disp = disp * (1 + 0.025 * n[..., None])
    return display_to_scene(disp, Lx).astype(np.float32)


def haze_share(d, H):
    d0, d1 = H['d0'], H['d1']
    t = np.clip((d - d0) / (d1 - d0), 0, 1)
    first = H['first'] * t * t * (3 - 2 * t)
    far = (H['far'] - H['first']) * np.clip(np.log(np.maximum(d, d1) / d1) / np.log(H['d_far'] / d1), 0, 1)
    return np.where(d > d0, first + far * (d > d1), 0.0)


def plume(h, w, meta, P, sky_level, rgb):
    """A soft chimney plume: a curved strip with gaussian falloff, widening and fading by rise_m."""
    if 'chimney' not in meta:
        return rgb
    u0, v0 = meta['chimney']
    mv = meta['metre_v']                        # frame heights per metre at the chimney
    yy, xx = np.mgrid[0:h, 0:w].astype(np.float32)
    px = mv * h                                 # pixels per metre
    cx, cy = u0 * w, v0 * h
    t = np.clip((cy - yy) / (P['rise_m'] * px), 0, 1)          # 0 at the mouth, 1 at the top
    axis = cx + P['drift_m'] * px * t ** 1.6
    wdt = (P['width_m'][0] + (P['width_m'][1] - P['width_m'][0]) * t) * px
    dx = (xx - axis) / np.maximum(wdt, 1)
    a = np.exp(-dx * dx) * (1 - t) ** 1.3 * (yy < cy + 2) * (t > 0)
    a = a * np.clip((cy - yy) / (0.15 * px), 0, 1)
    rng = np.random.default_rng(5)
    n = gaussian_filter(rng.normal(0, 1, (max(4, h // 8), max(4, w // 8))), (2.0, 1.2))
    n = np.asarray(Image.fromarray((n / (n.std() + 1e-6)).astype(np.float32)).resize((w, h), Image.BICUBIC))
    a = np.clip(a * (0.8 + 0.25 * n), 0, 1) * P['alpha']
    base = lin(P['hex'])
    lit = lin(P['lit'])
    if P.get('from_below'):
        k = (1 - t) ** 2.0                       # warm where the bakery's light reaches the steam
    else:
        k = np.clip(0.5 - dx * 0.5, 0, 1) * 0.8  # the left edge toward the last light
    col = base[None, None, :] * (1 - k[..., None]) + lit[None, None, :] * k[..., None]
    col = col / max(base.mean(), 1e-6) * sky_level * P.get('level', 1.0)
    return rgb * (1 - a[..., None]) + col * a[..., None]


def grade(exr, out, light, Lx, meta=None):
    meta = meta or {}
    rgb, alpha, depth, idx = load(exr, index=True)
    flame = load_flame(exr)
    h, w = depth.shape
    k = w / 1920.0
    yy = (np.arange(h) / (h - 1))[:, None] * np.ones((1, w))
    xx = np.ones((h, 1)) * (np.arange(w) / (w - 1))[None, :]
    al = np.clip(alpha, 0, 1)[..., None]
    sky = paint_sky(h, w, Lx)
    # ---- 0. the wet line's painted reflection (object index 7 = the wet strip)
    if Lx.get('reflect'):
        rgb = reflect(rgb, np.abs(idx - 7) < 0.5, Lx['reflect'], k)
    # ---- 0b. round 3: colour only inside a flame's pool (night)
    if Lx.get('colour') and flame is not None:
        rgb = flame_colour(rgb, flame, Lx['colour'], k)
    # ---- 1. aerial haze on the geometry (premultiplied: the haze colour scaled by alpha)
    H = Lx['haze']
    f = haze_share(np.where(alpha > 0.01, depth, 0.0), H)
    # the index pass is not antialiased: a soft mask, so the mountain's edge against the far roofs never steps
    m5 = gaussian_filter((np.abs(idx - 5) < 0.5).astype(np.float32), 1.0 * k) * (alpha > 0.01)
    if 'mountain' in H:                     # index 5: the mountain, its own share (a dark mass at night)
        f = f * (1 - m5) + H['mountain'] * m5
    if H.get('mountain_gain'):
        rgb = rgb * (1 - (1 - H['mountain_gain']) * m5)[..., None]
    # index 3: the kept silhouettes (tower, two cypresses); the mask is softened so no hard edge shows
    m3 = gaussian_filter((np.abs(idx - 3) < 0.5).astype(np.float32), 1.2 * k)
    f = (f * (1 - (1 - H.get('keep', 0.6)) * m3))[..., None]
    if H['to'] == 'sky':
        row = min(h - 1, int(Lx['sky_paint']['horizon_v'] * h))
        hz = np.repeat(sky[row:row + 1], h, 0)
        hl = hz.mean(-1, keepdims=True)
        hz = (hl + (hz - hl) * (1 - H.get('desat', 0.0))) * H.get('gain', 1.0)
    else:
        hz = display_to_scene(lin(H['to']), Lx)[None, None, :] * np.ones((h, w, 1)) * H.get('gain', 1.0)
    if H.get('mountain_to'):                # the mountain's air: the blue of the shadow side of the sky
        mt = display_to_scene(lin(H['mountain_to']), Lx)[None, None, :] * H.get('gain', 1.0)
        hz = hz * (1 - m5[..., None]) + mt * m5[..., None]
    if H.get('soften'):
        # soft edges far away: the hazed layers lose their fine detail with the contrast (a far-only blur,
        # normalised so the near row does not bleed into it)
        wf = (f[..., 0] > 0.05).astype(np.float32) * al[..., 0] * (1 - m3)
        sg = H['soften'] * k
        bl = gaussian_filter(rgb * wf[..., None], (sg, sg, 0)) / np.maximum(gaussian_filter(wf, sg), 1e-4)[..., None]
        mix = np.clip(f * 1.3, 0, 1) * (wf[..., None] > 0)
        rgb = rgb * (1 - mix) + bl * al * mix
    rgb = rgb * (1 - f) + hz * f * al
    if Lx.get('mist'):
        rgb = mist(rgb, alpha, depth, flame, Lx['mist'], Lx, k)
    # ---- 2. the painted sky behind the geometry
    rgb = rgb + (1 - al) * sky
    skym = (1 - al[..., 0])
    sky_level = float(np.median(sky[: max(2, int(0.3 * h))].mean(-1)))
    # ---- 3. clouds (dusk) and stars (night), in the sky only
    cl = Lx.get('clouds')
    if cl:
        rng = np.random.default_rng(cl.get('seed', 4))
        sh, sw = 180, 320
        nz = rng.normal(0, 1, (sh, sw))
        nz = gaussian_filter(nz, sigma=(1.2, 9.0), mode='wrap') + 0.5 * gaussian_filter(rng.normal(0, 1, (sh, sw)), sigma=(0.6, 3.0), mode='wrap')
        nz = (nz - nz.mean()) / (nz.std() + 1e-6)
        big = np.asarray(Image.fromarray(nz.astype(np.float32)).resize((w, h), Image.BICUBIC))
        a = np.clip((big - cl.get('thr', 0.9)) / 0.9, 0, 1) ** 1.3 * cl.get('amt', 0.5)
        band = np.clip(1 - np.abs(yy - cl.get('y', 0.18)) / cl.get('half', 0.16), 0, 1)
        a = a * band * skym
        under = np.clip(np.gradient(big, axis=0) * 3.0 / k, 0, 1)
        warm = np.clip(0.15 + 0.85 * (1 - xx), 0, 1) * (0.4 + 0.6 * under)
        cw, cc = lin(cl['lit']), lin(cl['shade'])
        ccol = cc[None, None, :] * (1 - warm[..., None]) + cw[None, None, :] * warm[..., None]
        loc = gaussian_filter(sky.mean(-1), sigma=h * 0.05)
        crgb = ccol / max(ccol.mean(), 1e-6) * loc[..., None] * cl.get('gain', 1.05)
        rgb = rgb * (1 - a[..., None]) + crgb * a[..., None]
    stc = Lx.get('stars')
    if stc:
        rng = np.random.default_rng(stc.get('seed', 3))
        n = stc.get('n', 120)
        ys = (rng.random(n) ** 1.4 * 0.42 * h).astype(int)
        xs = (rng.random(n) ** 1.3 * w).astype(int)
        mag = rng.random(n) ** 3
        x0, x1 = stc.get('x_fade', (0.45, 0.7))
        mag = mag * np.clip((x1 - xs / w) / (x1 - x0), 0, 1)
        star = np.zeros((h, w), np.float32)
        star[ys, xs] = mag
        star = gaussian_filter(star, 0.7 * k) * 6.0 * skym
        rgb = rgb + (star * sky_level * stc.get('gain', 0.5) * 20.0)[..., None] * np.array([0.95, 0.97, 1.0])
    # ---- 4. the plume
    if Lx.get('plume'):
        rgb = plume(h, w, meta, Lx['plume'], sky_level, rgb)
    # ---- 5. the lane: darker toward the bottom edge
    ln = Lx.get('lane')
    if ln:
        t = np.clip((yy - ln['v0']) / (1 - ln['v0']), 0, 1)  # noqa
        rgb = rgb * (1 - ln['amt'] * t * t * (3 - 2 * t))[..., None]
    # ---- 6. exposure + curve
    x = rgb * Lx['exposure']
    x = x + bloom_part(x)
    G = Lx['grade']
    y = aces(x)
    y = np.clip((y - 0.18) * G['contrast'] + 0.18, 0, 1)
    lum = (y * np.array([0.2126, 0.7152, 0.0722])).sum(-1, keepdims=True)
    y = lum + (y - lum) * G['sat']
    sh = np.clip(1 - lum / 0.25, 0, 1)
    hi = np.clip((lum - 0.6) / 0.4, 0, 1)
    y = y * (1 - G['shadow_amt'] * sh) + lin(G['shadow']) * G['shadow_amt'] * sh * 0.6
    y = y * (1 - G['high_amt'] * hi) + lin(G['high']) * G['high_amt'] * hi
    r = np.hypot((xx - 0.5) * 1.0, (yy - 0.5) * 0.75)
    v = 1 - Lx.get('vignette', 0.32) * np.clip(r / 0.62, 0, 1) ** 2.2
    y = y * v[..., None]
    s = to_srgb(y)
    # grain sized for a 1920 frame: drawn at 1920 and enlarged (nearest), so the 4K final has the same grain
    gw, gh = 1920, int(round(1920 * h / w))
    g = np.random.default_rng(3).normal(0, 0.012, (gh, gw)).astype(np.float32)
    if (gh, gw) != (h, w):
        g = np.asarray(Image.fromarray(g).resize((w, h), Image.NEAREST))
    s = s + g[..., None]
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
