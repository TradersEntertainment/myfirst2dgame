"""The painter: numpy-only procedural 'hand-painted' textures, the per-asset atlas builder,
deterministic image encoders and the content-hash texture cache. No bpy here.

Conventions: images are float32 arrays in [0, 1], shape (H, W, 3|4), row 0 = TOP of the image
(PIL convention). Blender UV v = 0 is the BOTTOM, so a UV rect (u0, v0, u1, v1) covers image rows
(1 - v1) * H .. (1 - v0) * H. Painters that carry a vertical value gradient paint the TOP of
their image light and the BOTTOM dark, which matches uv_box / uv_cyl / lathe 'height as v'.

Every painter takes `size` (pixels, square) and a `seed`, returns an array, and is deterministic.
The atlas cache key is a SHA-1 of the atlas spec plus this file's own bytes, so editing a painter
re-paints everything that uses it and nothing is ever stale.
"""
import hashlib
import io
import json
import os

import numpy as np
from PIL import Image

from . import paths

_SRC_HASH = None


def source_hash():
    global _SRC_HASH
    if _SRC_HASH is None:
        with open(os.path.abspath(__file__), 'rb') as f:
            _SRC_HASH = hashlib.sha1(f.read()).hexdigest()
    return _SRC_HASH


def hexc(h):
    h = h.lstrip('#')
    return np.array([int(h[i:i + 2], 16) / 255.0 for i in (0, 2, 4)], np.float32)


def mix(a, b, t):
    return np.asarray(a, np.float32) * (1 - t) + np.asarray(b, np.float32) * t


# ---------------------------------------------------------------------------------------------
# noise helpers
# ---------------------------------------------------------------------------------------------

def value_noise(h, w, cells, rng, octaves=4, persistence=0.5):
    """Smooth tileable-ish value noise in [0, 1]."""
    out = np.zeros((h, w), np.float32)
    amp, tot = 1.0, 0.0
    c = cells
    for _ in range(octaves):
        g = rng.random((c + 1, c + 1)).astype(np.float32)
        g[-1, :] = g[0, :]
        g[:, -1] = g[:, 0]
        ys = np.linspace(0, c, h, endpoint=False)
        xs = np.linspace(0, c, w, endpoint=False)
        y0 = ys.astype(int)
        x0 = xs.astype(int)
        fy = ys - y0
        fx = xs - x0
        fy = fy * fy * (3 - 2 * fy)
        fx = fx * fx * (3 - 2 * fx)
        a = g[y0][:, x0]
        b = g[y0][:, x0 + 1]
        cc = g[y0 + 1][:, x0]
        d = g[y0 + 1][:, x0 + 1]
        top = a + (b - a) * fx[None, :]
        bot = cc + (d - cc) * fx[None, :]
        out += amp * (top + (bot - top) * fy[:, None])
        tot += amp
        amp *= persistence
        c *= 2
    return out / tot


def blur(a, r):
    from scipy.ndimage import gaussian_filter
    if a.ndim == 3:
        return np.stack([gaussian_filter(a[..., i], r) for i in range(a.shape[2])], -1)
    return gaussian_filter(a, r)


# ---------------------------------------------------------------------------------------------
# the brush
# ---------------------------------------------------------------------------------------------

def stroke(img, cx, cy, ang, length, width, color, opacity=0.8, soft=0.35, alpha_img=None, wrap=False):
    """Stamp one tapered elliptical brush stroke in place. color: RGB array.
    If alpha_img is given the stroke's coverage is also painted into it."""
    H, W = img.shape[:2]
    r = int(max(length, width) * 0.5 + 2)
    x0, x1 = int(cx) - r, int(cx) + r + 1
    y0, y1 = int(cy) - r, int(cy) + r + 1
    if not wrap:
        xa, xb = max(x0, 0), min(x1, W)
        ya, yb = max(y0, 0), min(y1, H)
        if xa >= xb or ya >= yb:
            return
        ys, xs = np.mgrid[ya:yb, xa:xb].astype(np.float32)
    else:
        ys, xs = np.mgrid[y0:y1, x0:x1].astype(np.float32)
    dx = xs - cx
    dy = ys - cy
    ca, sa = np.cos(ang), np.sin(ang)
    u = (dx * ca + dy * sa) / (length * 0.5)
    v = (-dx * sa + dy * ca) / (width * 0.5)
    v = v / np.clip(1.0 - 0.45 * (u + 1) * 0.5, 0.3, 1)        # taper toward the stroke end
    d = u * u + v * v
    m = np.clip((1.0 - d) / max(soft, 1e-3), 0, 1) * opacity
    m *= 0.82 + 0.18 * np.sin(v * 7.0 + cx * 0.37)               # bristles
    if wrap:
        yi = ys.astype(int) % H
        xi = xs.astype(int) % W
        sub = img[yi, xi]
        img[yi, xi] = sub + (color[None, None, :3] - sub[..., :3]) * m[..., None] if sub.shape[-1] == 3 else sub
        if alpha_img is not None:
            alpha_img[yi, xi] = np.maximum(alpha_img[yi, xi], m)
        return
    sub = img[ya:yb, xa:xb, :3]
    sub += (color[None, None, :3] - sub) * m[..., None]
    if alpha_img is not None:
        alpha_img[ya:yb, xa:xb] = np.maximum(alpha_img[ya:yb, xa:xb], m)


def jitter(c, rng, amt=0.06, hue=0.03):
    """Value-dominant jitter with a small warm/cool temperature shift. Per-channel jitter gives
    rainbow 'candy' noise; never use it."""
    c = np.asarray(c, np.float32)
    v = 1 + rng.normal(0, amt)
    t = rng.normal(0, hue * 0.5)
    return np.clip(c * v + t * np.array([1.0, 0.25, -0.8], np.float32) * c.mean(), 0, 1)


def paint_strokes(img, rng, n, palette, length=(10, 30), width=(4, 9), ang=None, opacity=(0.3, 0.7),
                  mask=None, wrap=True, ang_jit=0.35):
    """Scatter n strokes. palette: list of RGB arrays or a callable(x, y) -> RGB."""
    H, W = img.shape[:2]
    for _ in range(n):
        x = rng.random() * W
        y = rng.random() * H
        if mask is not None and mask[int(y) % H, int(x) % W] < 0.5:
            continue
        base = palette(x, y) if callable(palette) else palette[rng.integers(len(palette))]
        a = (rng.random() * np.pi) if ang is None else (ang + rng.normal(0, ang_jit))
        stroke(img, x, y, a, rng.uniform(*length), rng.uniform(*width), jitter(base, rng),
               rng.uniform(*opacity), wrap=wrap)


def vgrad(h, w, top, bottom, gamma=1.0):
    t = (np.linspace(0, 1, h, dtype=np.float32) ** gamma)[:, None, None]
    return np.broadcast_to(top * (1 - t) + bottom * t, (h, w, 3)).copy()


def top_light(img, top=1.08, base=0.74, gamma=1.0):
    """ART_DIRECTION 3: lighter top, darker base. Multiplies a vertical value ramp in place."""
    t = (np.linspace(0, 1, img.shape[0], dtype=np.float32) ** gamma)[:, None, None]
    img[..., :3] *= top * (1 - t) + base * t
    return img


def contact_dirt(img, start=0.82, color='#5a4636', amount=0.38, rng=None, ragged=0.06):
    """Darker, warmer dirt in the bottom band of the image (the contact with the ground)."""
    H, W = img.shape[:2]
    t = np.linspace(0, 1, H, dtype=np.float32)[:, None]
    edge = start
    if rng is not None and ragged > 0:
        edge = start + (value_noise(1, W, 6, rng, 2)[0][None, :] - 0.5) * 2 * ragged
    d = np.clip((t - edge) / max(1 - start, 1e-3), 0, 1)[..., None]
    img[..., :3] = img[..., :3] * (1 - amount * d) + hexc(color) * amount * d
    return img


def bleed(img, alpha):
    """Fill transparent pixels with nearby opaque colour so filtering never pulls in black."""
    from scipy.ndimage import gaussian_filter
    m = alpha > 0.5
    out = img.copy()
    acc = gaussian_filter(img * m[..., None], [6, 6, 0])
    w = gaussian_filter(m.astype(np.float32), 6)[..., None]
    fill = acc / np.maximum(w, 1e-4)
    out[~m] = fill[~m]
    return out


# ---------------------------------------------------------------------------------------------
# surfaces (RGB). All carry a top-light gradient and most a contact-dirt band.
# ---------------------------------------------------------------------------------------------

def stone_wall(size=512, seed=1, light='#d9c2a0', mid='#b39a7c', dark='#7d6a5e', mortar='#8f7f74', rows=9,
               top=1.08, base=0.74, dirt=True):
    """Chunky irregular stone courses with painted mortar, per-stone painted bevel, cracks."""
    rng = np.random.default_rng(seed)
    L, M, D, MO = hexc(light), hexc(mid), hexc(dark), hexc(mortar)
    img = np.empty((size, size, 3), np.float32)
    img[:] = MO
    k = size / 512.0
    paint_strokes(img, rng, int(900 * k * k), [MO, MO * 0.9, D * 1.05], (8 * k, 20 * k), (3 * k, 6 * k))
    row_h = size / rows
    y = 0.0
    while y < size:
        h = row_h * rng.uniform(0.8, 1.2)
        x = -rng.uniform(0, 40 * k)
        while x < size:
            w = row_h * rng.uniform(1.1, 2.3)
            cx, cy = x + w / 2, y + h / 2
            base_c = jitter([L, M, M * 1.04, L * 0.95, D * 1.25][rng.integers(5)], rng, 0.05, 0.04)
            ya, yb = max(int(y) - 2, 0), min(int(y + h) + 3, size)
            xa, xb = max(int(x) - 2, 0), min(int(x + w) + 3, size)
            if ya < yb and xa < xb:
                yy, xx = np.mgrid[ya:yb, xa:xb].astype(np.float32)
                nx = (xx - cx) / (w / 2 - 2.5 * k)
                ny = (yy - cy) / (h / 2 - 2.5 * k)
                wob = 1 + 0.08 * np.sin(xx * 0.21 / k + seed + cy) + 0.08 * np.cos(yy * 0.17 / k + cx)
                d = (np.abs(nx) ** 3.2 + np.abs(ny) ** 3.2) * wob
                inside = np.clip((1 - d) * 6, 0, 1)
                shade = 1 + 0.16 * (-ny) * 0.8 + 0.05 * (-nx) - 0.10 * np.clip(d - 0.55, 0, 1) * 2
                col = base_c[None, None, :] * shade[..., None]
                sub = img[ya:yb, xa:xb]
                sub += (col - sub) * inside[..., None]
            x += w + rng.uniform(2, 5) * k
        y += h + rng.uniform(1.5, 4) * k
    paint_strokes(img, rng, int(2200 * k * k), lambda x, y: img[int(y) % size, int(x) % size].copy(),
                  (6 * k, 16 * k), (2.5 * k, 5 * k), opacity=(0.4, 0.8), wrap=True)
    paint_strokes(img, rng, int(500 * k * k), [L * 1.08, M * 1.05], (5 * k, 12 * k), (2 * k, 3.5 * k), ang=0.0,
                  opacity=(0.25, 0.5))
    for _ in range(int(14 * k * k)):
        x, y = rng.random() * size, rng.random() * size
        a = rng.random() * np.pi
        for _ in range(int(rng.integers(4, 9))):
            stroke(img, x, y, a, 7 * k, 1.3 * k, D * 0.6, 0.7, wrap=True)
            x += np.cos(a) * 5 * k
            y += np.sin(a) * 5 * k
            a += rng.normal(0, 0.5)
    top_light(img, top, base)
    if dirt:
        contact_dirt(img, 0.82, '#5a4636', 0.35, rng)
    return img


def plaster(size=512, seed=2, base_c='#e8d6b8', shade='#c9b190', top=1.06, base=0.78):
    rng = np.random.default_rng(seed)
    B, S = hexc(base_c), hexc(shade)
    n = value_noise(size, size, 4, rng)[..., None]
    img = B * (1 - 0.5 * n) + S * 0.5 * n
    k = size / 512.0
    paint_strokes(img, rng, int(2500 * k * k), [B, S, B * 1.04], (12 * k, 34 * k), (5 * k, 11 * k), opacity=(0.2, 0.5))
    top_light(img, top, base)
    contact_dirt(img, 0.85, '#6a5444', 0.3, rng)
    return img


def roof_tiles(size=512, seed=3, rows=11, cols=9, t1='#c8643c', t2='#b0502e', t3='#d9834f', dk='#6e2f26'):
    """Terracotta barrel tiles in rows. v runs down the slope (row 0 = ridge)."""
    rng = np.random.default_rng(seed)
    T1, T2, T3 = hexc(t1), hexc(t2), hexc(t3)
    DK = hexc(dk)
    img = np.empty((size, size, 3), np.float32)
    img[:] = DK
    rh = size / rows
    cw = size / cols
    k = size / 512.0
    for r in range(rows + 1):
        off = (r % 2) * cw * 0.5
        for c in range(-1, cols + 1):
            cx = c * cw + off + cw / 2
            y0 = r * rh - rh * 0.15
            base_c = jitter([T1, T2, T3, T1][rng.integers(4)], rng, 0.05, 0.04)
            ya, yb = max(int(y0), 0), min(int(y0 + rh * 1.15), size)
            xa, xb = max(int(cx - cw / 2), 0), min(int(cx + cw / 2), size)
            if ya >= yb or xa >= xb:
                continue
            yy, xx = np.mgrid[ya:yb, xa:xb].astype(np.float32)
            nx = (xx - cx) / (cw / 2)
            ny = (yy - y0) / (rh * 1.15)
            prof = np.cos(np.clip(nx, -1, 1) * np.pi / 2)
            shade = 0.55 + 0.55 * prof + 0.12 * (-nx)
            shade *= 1.0 - 0.25 * ny
            shade *= np.where(ny < 0.12, 0.75 + ny * 2, 1.0)
            inside = (np.abs(nx) < 0.96).astype(np.float32)
            col = base_c[None, None, :] * shade[..., None]
            sub = img[ya:yb, xa:xb]
            sub += (col - sub) * inside[..., None]
    paint_strokes(img, rng, int(2600 * k * k), lambda x, y: img[int(y) % size, int(x) % size].copy(),
                  (6 * k, 14 * k), (2.5 * k, 5 * k), opacity=(0.4, 0.8), ang=np.pi / 2, ang_jit=0.25)
    paint_strokes(img, rng, int(120 * k * k), [hexc('#a8a070'), hexc('#cfc08a')], (3 * k, 8 * k), (2 * k, 5 * k),
                  opacity=(0.3, 0.6))
    top_light(img, 1.05, 0.9)
    return img


def wood(size=512, seed=4, base_c='#8a5a3a', light='#b07a4e', dark='#5a3826', planks=5, vertical=True,
         top=1.08, base=0.8, dirt=True, gaps=True):
    rng = np.random.default_rng(seed)
    B, Lc, Dk = hexc(base_c), hexc(light), hexc(dark)
    img = np.empty((size, size, 3), np.float32)
    pw = size / planks
    k = size / 512.0
    for p in range(planks):
        c = jitter([B, Lc * 0.92, B * 1.08][p % 3], rng, 0.06, 0.03)
        if vertical:
            img[:, int(p * pw):int((p + 1) * pw)] = c
        else:
            img[int(p * pw):int((p + 1) * pw), :] = c
    ang = np.pi / 2 if vertical else 0.0
    paint_strokes(img, rng, int(2600 * k * k), lambda x, y: img[int(y) % size, int(x) % size] *
                  rng.uniform(0.85, 1.15), (20 * k, 60 * k), (2 * k, 4 * k), ang=ang, ang_jit=0.04,
                  opacity=(0.4, 0.8))
    if gaps:
        for p in range(1, planks):
            x = int(p * pw)
            g = max(int(2 * k), 1)
            if vertical:
                img[:, max(x - g, 0):x + g] = Dk * 0.8
                img[:, x + g:x + 2 * g] *= 1.12
            else:
                img[max(x - g, 0):x + g, :] = Dk * 0.8
                img[x + g:x + 2 * g, :] *= 1.12
    for _ in range(planks * 2):
        x, y = rng.random() * size, rng.random() * size
        stroke(img, x, y, ang, 10 * k, 7 * k, Dk, 0.8)
        stroke(img, x - 1, y - 1, ang, 5 * k, 3 * k, Dk * 0.7, 0.9)
    top_light(img, top, base)
    if dirt:
        contact_dirt(img, 0.86, '#4a3626', 0.3, rng)
    return img


def bark(size=512, seed=5, base_c='#6b5040', light='#9a7a5e', dark='#3e2e2a', moss='#7a8a3e', moss_amt=0.8):
    """Vertical bark furrows, lit ridges, moss at the base (bottom of the image)."""
    rng = np.random.default_rng(seed)
    B, Lc, Dk, Mo = hexc(base_c), hexc(light), hexc(dark), hexc(moss)
    img = np.empty((size, size, 3), np.float32)
    img[:] = B
    k = size / 512.0
    paint_strokes(img, rng, int(3500 * k * k), [B, Lc, B * 0.9, Dk * 1.2], (20 * k, 55 * k), (3 * k, 7 * k),
                  ang=np.pi / 2, ang_jit=0.12, opacity=(0.4, 0.85))
    paint_strokes(img, rng, int(700 * k * k), [Dk], (18 * k, 40 * k), (1.5 * k, 2.5 * k), ang=np.pi / 2,
                  ang_jit=0.15, opacity=(0.6, 0.9))
    paint_strokes(img, rng, int(600 * k * k), [Lc * 1.15], (10 * k, 30 * k), (1.5 * k, 2.5 * k), ang=np.pi / 2,
                  ang_jit=0.1, opacity=(0.3, 0.6))
    n = value_noise(size, size, 6, rng)
    t = np.linspace(0, 1, size, dtype=np.float32)[:, None]
    mm = np.clip((n - 0.55) * 4 + (t - 0.75) * 3, 0, 1) * moss_amt
    img = img * (1 - mm[..., None]) + Mo * mm[..., None]
    top_light(img, 1.06, 0.82)
    return img


def terracotta(size=512, seed=12, base_c='#c26a40', alt='#b05a34', bands=(), top=1.1, base=0.72):
    """Clay pot body: vertical value gradient, brush strokes, optional glazed bands.
    bands: [(v_from_top 0..1, height 0..1, '#hex'), ...]"""
    rng = np.random.default_rng(seed)
    B, A = hexc(base_c), hexc(alt)
    img = vgrad(size, size, B * 1.04, B * 0.95)
    k = size / 512.0
    n = value_noise(size, size, 5, rng)[..., None]
    img = img * (0.92 + 0.16 * n)
    paint_strokes(img, rng, int(1400 * k * k), [B, A, B * 1.06, B * 0.94], (8 * k, 20 * k), (5 * k, 10 * k), ang=0.0,
                  ang_jit=0.9, opacity=(0.2, 0.45))
    for (v, hgt, col) in bands:
        y0, y1 = int(v * size), int((v + hgt) * size)
        C = hexc(col)
        img[y0:y1] = C * (0.96 + 0.06 * value_noise(y1 - y0, size, 8, rng)[..., None])
        paint_strokes(img[y0:y1], rng, int(60 * k), [C * 1.05, C * 0.93], (10 * k, 30 * k), (2 * k, 3 * k),
                      ang=0.0, ang_jit=0.05, opacity=(0.3, 0.6))
    top_light(img, top, base)
    contact_dirt(img, 0.88, '#5a3a2a', 0.4, rng, 0.03)
    return img


def rock(size=512, seed=6, light='#e3c4a4', mid='#c9a585', shade='#9d7f7a', strata=True, cap=None):
    """Soft tuff with horizontal strata bands (walls, boulders). The landform specialist owns
    the final rock painting; this one serves the dry-stone walls."""
    rng = np.random.default_rng(seed)
    Lc, M, S = hexc(light), hexc(mid), hexc(shade)
    n = value_noise(size, size, 3, rng)
    img = (M * (1 - n[..., None]) + Lc * n[..., None]).astype(np.float32)
    k = size / 512.0
    if strata:
        t = np.linspace(0, 1, size, dtype=np.float32)
        bands = 0.5 + 0.5 * np.sin(t * 38 + 3 * np.sin(t * 7))
        wob = value_noise(size, size, 8, rng) * 0.3
        b = np.clip(bands[:, None] + wob - 0.15, 0, 1)
        img = img * (0.76 + 0.34 * b[..., None])
    paint_strokes(img, rng, int(3000 * k * k), lambda x, y: img[int(y) % size, int(x) % size].copy() *
                  rng.uniform(0.9, 1.1), (14 * k, 34 * k), (4 * k, 9 * k), ang=0.0, ang_jit=0.25, opacity=(0.4, 0.8))
    paint_strokes(img, rng, int(260 * k * k), [S * 0.95], (20 * k, 60 * k), (2 * k, 3 * k), ang=np.pi / 2,
                  ang_jit=0.08, opacity=(0.3, 0.6))
    paint_strokes(img, rng, int(260 * k * k), [Lc * 1.08], (16 * k, 40 * k), (2 * k, 3 * k), ang=np.pi / 2,
                  ang_jit=0.08, opacity=(0.3, 0.6))
    top_light(img, 1.06, 0.8)
    if cap is not None:
        C = hexc(cap)
        t = np.linspace(0, 1, size, dtype=np.float32)[:, None, None]
        kk = np.clip((0.2 - t) / 0.06, 0, 1)
        img = img * (1 - kk) + (C * (0.9 + 0.2 * n[..., None])) * kk
    return img


def swatches(cells, grid=4, size=512, seed=7):
    """Grid of small painted swatches. cells: list of (hex_base, hex_alt or None). Swatch i is cell
    (i % grid, i // grid) counted from the image TOP-left. Each swatch has a top-light ramp."""
    rng = np.random.default_rng(seed)
    img = np.zeros((size, size, 3), np.float32)
    cs = size // grid
    for i, spec in enumerate(cells):
        base_c = hexc(spec[0])
        alt = hexc(spec[1]) if spec[1] else base_c * 0.85
        cx, cy = (i % grid) * cs, (i // grid) * cs
        sub = vgrad(cs, cs, base_c * 1.08, base_c * 0.84)
        paint_strokes(sub, rng, int(cs * cs / 60), [base_c, alt, base_c * 1.08], (cs * 0.08, cs * 0.25),
                      (cs * 0.03, cs * 0.07), opacity=(0.25, 0.6), wrap=True)
        img[cy:cy + cs, cx:cx + cs] = sub
    return img


def glow_panel(size=256, seed=9, inner='#fff0c4', outer='#ffb45a', frame=None, panes=(2, 2), bar=0.06):
    """Emissive window / lamp glass: warm centre, hotter middle, optional painted mullions.
    Used as base colour AND emission of an emit_* slot, so it must read as light."""
    rng = np.random.default_rng(seed)
    ys, xs = np.mgrid[0:size, 0:size].astype(np.float32) / size
    d = np.sqrt((xs - 0.5) ** 2 + (ys - 0.55) ** 2) / 0.7
    I, O = hexc(inner), hexc(outer)
    img = I[None, None] * (1 - np.clip(d, 0, 1)[..., None]) + O[None, None] * np.clip(d, 0, 1)[..., None]
    paint_strokes(img, rng, int(size * size / 300), [I, O, I * 0.97], (size * 0.05, size * 0.15),
                  (size * 0.02, size * 0.04), ang=np.pi / 2, ang_jit=0.3, opacity=(0.15, 0.35), wrap=True)
    if frame is not None:
        F = hexc(frame)
        nx, ny = panes
        b = int(bar * size)
        for i in range(1, nx):
            x = int(i * size / nx)
            img[:, x - b // 2:x + b // 2] = F
        for j in range(1, ny):
            y = int(j * size / ny)
            img[y - b // 2:y + b // 2, :] = F
    return np.clip(img, 0, 1)


# ---------------------------------------------------------------------------------------------
# alpha cards (RGBA)
# ---------------------------------------------------------------------------------------------

def leaf_cluster(size, rng, tint_lo, tint_hi, light_dir=(-0.5, -0.8), n_leaves=110, leaf_len=(0.12, 0.2),
                 shape='round', blob=0.36):
    """A ragged clump of painted leaves on transparent; darker inner leaves first, lit on top."""
    img = np.zeros((size, size, 3), np.float32)
    alpha = np.zeros((size, size), np.float32)
    lx, ly = light_dir
    c = size / 2
    pts = []
    for _ in range(n_leaves):
        r = blob * size * np.sqrt(rng.random()) * 0.95
        a = rng.random() * 2 * np.pi
        pts.append((c + r * np.cos(a), c + r * np.sin(a) * 0.9))
    pts.sort(key=lambda p: (p[0] - c) * lx + (p[1] - c) * ly)
    for k, (x, y) in enumerate(pts):
        f = k / max(len(pts) - 1, 1)
        col = jitter(tint_lo * (1 - f) + tint_hi * f, rng, 0.07, 0.05)
        L = size * rng.uniform(*leaf_len)
        ang = np.arctan2(y - c, x - c) + rng.normal(0, 0.6)
        W = L * (rng.uniform(0.55, 0.75) if shape == 'round' else rng.uniform(0.28, 0.4))
        stroke(img, x, y, ang, L, W, col, 1.0, soft=0.12, alpha_img=alpha)
        stroke(img, x + lx * W * 0.18, y + ly * W * 0.18, ang, L * 0.7, W * 0.35, np.clip(col * 1.22, 0, 1), 0.55, soft=0.3)
        stroke(img, x, y, ang, L * 0.75, max(W * 0.08, 1.0), col * 0.72, 0.5, soft=0.5)
    alpha = (np.clip(alpha * 1.4, 0, 1) > 0.5).astype(np.float32)
    return np.concatenate([bleed(img, alpha), alpha[..., None]], -1)


def leaf_atlas(size=1024, seed=11, palette=None, shape='round', n_leaves=80, leaf_len=(0.13, 0.22)):
    """grid x grid atlas: columns = clump shape variants, rows = tint level from the image TOP
    (row 0 = deep cool shadow .. last row = warm lit). palette: [(lo, hi) hex pairs] per row."""
    rng = np.random.default_rng(seed)
    palette = palette or LEAF_PALETTES['tree']
    grid = len(palette)
    cell = size // grid
    img = np.zeros((size, size, 4), np.float32)
    for row in range(grid):
        lo, hi = hexc(palette[row][0]), hexc(palette[row][1])
        for col in range(grid):
            cl = leaf_cluster(cell, rng, lo, hi, n_leaves=n_leaves + col * 8, shape=shape, blob=0.33 + 0.02 * col,
                              leaf_len=leaf_len)
            img[row * cell:(row + 1) * cell, col * cell:(col + 1) * cell] = cl
    return img


# Leaf palettes: shadow rows are coloured (teal / lavender), never near-black (STYLE_DECISION:
# night canopies must keep their form). Row 0 = deepest.
LEAF_PALETTES = {
    'tree': [('#284a4c', '#36594f'), ('#33603f', '#4d7a3a'), ('#558a36', '#79a43c'), ('#7aa23a', '#b2c052')],
    'bush': [('#2b4a46', '#3c6150'), ('#386644', '#5a8640'), ('#66923a', '#92b046'), ('#a0ba50', '#d8d27c')],
    'kap_tree': [('#3c4a5e', '#4a5f5e'), ('#4a6a4c', '#5f8248'), ('#6f9244', '#93ac4e'), ('#a4b45a', '#d8cc7c')],
    'vine': [('#2e4c48', '#3e6450'), ('#3d6a44', '#5c8a42'), ('#6a9440', '#8fb04a'), ('#a2bc54', '#d0d07a')],
    'moss': [('#324e3a', '#3f6038'), ('#4a7238', '#628a3e'), ('#709444', '#8fae4a'), ('#92ae4c', '#b8c060')],
}


def grass_card(size=256, seed=21, cols=('#4f7a34', '#8aa646', '#c4c069'), n=34, lean_amt=0.35, height=(0.45, 0.95)):
    """Tuft of tapered blades from the bottom centre (RGBA). Blades darker at the root."""
    rng = np.random.default_rng(seed)
    img = np.zeros((size, size, 3), np.float32)
    alpha = np.zeros((size, size), np.float32)
    C = [hexc(c) for c in cols]
    for i in range(n):
        x0 = size / 2 + rng.normal(0, size * 0.12)
        h = size * rng.uniform(*height)
        lean = rng.normal(0, lean_amt)
        steps = 14
        for s in range(steps):
            t = s / steps
            x = x0 + lean * h * t * t
            y = size - 2 - h * t
            w = size * 0.05 * (1 - t * 0.85) + 1.2 * size / 256
            col = C[0] * (1 - t) + C[1 + (i % 2)] * t
            stroke(img, x, y, np.pi / 2 + lean * t, h / steps * 2.2, w, jitter(col, rng, 0.04), 1.0, soft=0.15,
                   alpha_img=alpha)
    alpha = (alpha > 0.5).astype(np.float32)
    return np.concatenate([bleed(img, alpha), alpha[..., None]], -1)


def flower_card(size=256, seed=31, petals=('#f3e9d2',), centre='#e8a030', leaf=('#3f6a34', '#7a9e44', '#a8b858'),
                heads=5, petal_n=5, head_r=0.05, stem_h=(0.45, 0.85)):
    """A little flowering plant (RGBA): leafy base, thin stems, readable round heads. Heads are
    big on purpose: the art direction wants the meadow to read at play distance."""
    rng = np.random.default_rng(seed)
    img = np.zeros((size, size, 3), np.float32)
    alpha = np.zeros((size, size), np.float32)
    L = [hexc(c) for c in leaf]
    # leafy base
    for i in range(18):
        x0 = size / 2 + rng.normal(0, size * 0.1)
        h = size * rng.uniform(0.15, 0.4)
        lean = rng.normal(0, 0.5)
        for s in range(8):
            t = s / 8
            x = x0 + lean * h * t * t
            y = size - 2 - h * t
            w = size * 0.05 * (1 - t * 0.7) + 1
            stroke(img, x, y, np.pi / 2 + lean * t, h / 8 * 2.4, w, jitter(L[0] * (1 - t) + L[1 + i % 2] * t, rng, 0.05),
                   1.0, soft=0.15, alpha_img=alpha)
    P = [hexc(c) for c in petals]
    C = hexc(centre)
    r = size * head_r
    for k in range(heads):
        hx = size / 2 + rng.normal(0, size * 0.17)
        hy = size * (1 - rng.uniform(*stem_h))
        x0 = size / 2 + rng.normal(0, size * 0.05)
        for s in range(10):     # stem
            t = s / 10
            stroke(img, x0 + (hx - x0) * t, size - 2 + (hy - (size - 2)) * t, np.arctan2(hy - size, hx - x0),
                   size * 0.08, max(size * 0.012, 1.2), jitter(L[0] * 1.1, rng, 0.04), 1.0, soft=0.2, alpha_img=alpha)
        pc = P[k % len(P)]
        for p in range(petal_n):
            a = p * 2 * np.pi / petal_n + rng.random() * 0.5
            stroke(img, hx + np.cos(a) * r * 0.8, hy + np.sin(a) * r * 0.8, a, r * 1.8, r * 1.55,
                   jitter(pc, rng, 0.05), 1.0, soft=0.15, alpha_img=alpha)
            stroke(img, hx + np.cos(a) * r * 0.7 - r * 0.25, hy + np.sin(a) * r * 0.7 - r * 0.3, a, r * 1.0,
                   r * 0.5, np.clip(jitter(pc, rng, 0.03) * 1.12, 0, 1), 0.5, soft=0.3)
        stroke(img, hx, hy, 0, r * 1.0, r * 1.0, C, 1.0, soft=0.2, alpha_img=alpha)
        stroke(img, hx - r * 0.15, hy - r * 0.2, 0, r * 0.45, r * 0.45, np.clip(C * 1.25, 0, 1), 0.7, soft=0.3)
    alpha = (alpha > 0.5).astype(np.float32)
    return np.concatenate([bleed(img, alpha), alpha[..., None]], -1)


def bloom_cluster(size=256, seed=41, petals=('#d0473a', '#e0604a'), centre='#f2c14e',
                  leaf=('#2f5a36', '#5e8a3e'), heads=7, head_r=0.075, n_leaves=40):
    """A clump of leaves crowned with round flower heads (RGBA): potted plants, window boxes."""
    rng = np.random.default_rng(seed)
    out = leaf_cluster(size, rng, hexc(leaf[0]), hexc(leaf[1]), n_leaves=n_leaves, blob=0.34)
    img = out[..., :3].copy()
    alpha = out[..., 3].copy()
    r = size * head_r
    P = [hexc(c) for c in petals]
    C = hexc(centre)
    for k in range(heads):
        a = rng.random() * 2 * np.pi
        d = size * 0.26 * np.sqrt(rng.random())
        hx = size / 2 + np.cos(a) * d
        hy = size / 2 + np.sin(a) * d * 0.8 - size * 0.06
        pc = P[k % len(P)]
        for p in range(6):
            b = p * np.pi / 3 + rng.random() * 0.4
            stroke(img, hx + np.cos(b) * r * 0.55, hy + np.sin(b) * r * 0.55, b, r * 1.2, r * 1.0,
                   jitter(pc, rng, 0.06), 1.0, soft=0.15, alpha_img=alpha)
        stroke(img, hx - r * 0.2, hy - r * 0.25, 0.3, r * 0.9, r * 0.6, np.clip(pc * 1.2, 0, 1), 0.6, soft=0.3)
        stroke(img, hx, hy, 0, r * 0.55, r * 0.55, C, 1.0, soft=0.2, alpha_img=alpha)
    alpha = (alpha > 0.5).astype(np.float32)
    return np.concatenate([bleed(img, alpha), alpha[..., None]], -1)


# ---------------------------------------------------------------------------------------------
# the per-asset atlas
# ---------------------------------------------------------------------------------------------

_MEMO = {}


def _call(painter, size, kw):
    key = (painter.__name__, size, json.dumps(kw, sort_keys=True, default=str))
    if key not in _MEMO:
        _MEMO[key] = painter(size=size, **kw)
    return _MEMO[key]


class Atlas:
    """A per-asset texture with named regions.

        at = Atlas('cmn_crate_a', px=512, masked=False)
        at.add('planks', (0, 0.5, 0.5, 1.0), paint.wood, seed=14, planks=4)
        at.add_swatches('sw', (0.5, 0.0, 1.0, 0.5), [('#3a3438', None), ...], grid=4)
        at.uv('planks')          -> (u0, v0, u1, v1)   for geo.uv_box / uv_cyl / lathe
        at.cell('sw', 3)         -> UV rect of swatch 3
        path = at.file()         -> encoded, cached file (JPEG or PNG) to load in Blender

    Regions are UV rects (u0, v0, u1, v1) with v up, like Blender. Each region is painted at
    `paint_px` scale (default 2 x px) and the whole atlas is downsampled once to `px`.
    masked=True makes an RGBA atlas for foliage slots (binary alpha, colour bled, PNG).
    """

    def __init__(self, name, px=512, masked=False, paint_px=None, quality=88, palette_png=True):
        self.name = name
        self.px = int(px)
        self.paint_px = int(paint_px or min(self.px * 2, 2048))
        self.masked = masked
        self.quality = quality
        self.palette_png = palette_png and os.environ.get('COZYKIT_PNG_MODE', 'palette') == 'palette'
        self.regions = {}
        self.order = []

    # -- spec --------------------------------------------------------------------------------
    def add(self, name, rect, painter, **kw):
        self.regions[name] = ('paint', tuple(float(v) for v in rect), painter, kw)
        self.order.append(name)
        return self

    def add_swatches(self, name, rect, cells, grid=4, seed=7):
        self.regions[name] = ('swatch', tuple(float(v) for v in rect), swatches,
                              {'cells': [list(c) for c in cells], 'grid': grid, 'seed': seed})
        self.order.append(name)
        self._grid = getattr(self, '_grid', {})
        self._grid[name] = grid
        return self

    def add_array(self, name, rect, array_fn, key, **kw):
        """A region painted by any callable(size=..., **kw); `key` names it for the cache."""
        array_fn.__name__ = key
        return self.add(name, rect, array_fn, **kw)

    # -- uv helpers --------------------------------------------------------------------------
    def uv(self, name, inset=0.0):
        u0, v0, u1, v1 = self.regions[name][1]
        du, dv = (u1 - u0) * inset, (v1 - v0) * inset
        return (u0 + du, v0 + dv, u1 - du, v1 - dv)

    def cell(self, name, i, inset=0.18):
        grid = self._grid[name]
        u0, v0, u1, v1 = self.regions[name][1]
        cx, cy = i % grid, i // grid
        w = (u1 - u0) / grid
        h = (v1 - v0) / grid
        r = (u0 + cx * w, v1 - (cy + 1) * h, u0 + (cx + 1) * w, v1 - cy * h)
        du, dv = w * inset, h * inset
        return (r[0] + du, r[1] + dv, r[2] - du, r[3] - dv)

    def sub(self, name, rect):
        """A sub-rect (fractions of the region) of a region, e.g. the left half of 'wood'."""
        u0, v0, u1, v1 = self.regions[name][1]
        a, b, c, d = rect
        return (u0 + (u1 - u0) * a, v0 + (v1 - v0) * b, u0 + (u1 - u0) * c, v0 + (v1 - v0) * d)

    # -- painting ----------------------------------------------------------------------------
    def spec_key(self):
        spec = {'name': self.name, 'px': self.px, 'paint_px': self.paint_px, 'masked': self.masked,
                'q': self.quality, 'pal': self.palette_png,
                'regions': [[n, self.regions[n][0], self.regions[n][1], self.regions[n][2].__name__,
                             self.regions[n][3]] for n in self.order], 'src': source_hash()}
        return hashlib.sha1(json.dumps(spec, sort_keys=True, default=str).encode()).hexdigest()

    def paint(self):
        P = self.paint_px
        ch = 4 if self.masked else 3
        img = np.zeros((P, P, ch), np.float32)
        if not self.masked:
            img[:] = hexc('#7a6a5e')
        for n in self.order:
            kind, (u0, v0, u1, v1), painter, kw = self.regions[n]
            x0, x1 = int(round(u0 * P)), int(round(u1 * P))
            y0, y1 = int(round((1 - v1) * P)), int(round((1 - v0) * P))
            w, h = x1 - x0, y1 - y0
            size = max(w, h)
            arr = _call(painter, size, kw)
            if arr.shape[2] != ch:
                if ch == 4:
                    arr = np.concatenate([arr, np.ones(arr.shape[:2] + (1,), np.float32)], -1)
                else:
                    arr = arr[..., :3]
            if (w, h) != (size, size):
                arr = _resize(arr, w, h)
            img[y0:y1, x0:x1] = arr
        return img

    def encode(self):
        """Deterministic bytes of the final texture (baseline JPEG or optimised PNG)."""
        img = self.paint()
        return encode(img, self.px, masked=self.masked, quality=self.quality, palette=self.palette_png)

    def file(self):
        ext = 'png' if self.masked else 'jpg'
        key = self.spec_key()
        # the file's basename becomes the glTF image name, so the hash goes into the folder
        path = os.path.join(paths.cache_dir('tex/' + key[:20]), '%s.%s' % (self.name, ext))
        if not os.path.exists(path) or os.environ.get('COZYKIT_REPAINT'):
            data = self.encode()
            tmp = path + '.tmp%d' % os.getpid()
            with open(tmp, 'wb') as f:
                f.write(data)
            os.replace(tmp, path)
        return path


def _resize(arr, w, h):
    a8 = (np.clip(arr, 0, 1) * 255 + 0.5).astype(np.uint8)
    mode = 'RGBA' if a8.shape[2] == 4 else 'RGB'
    im = Image.fromarray(a8, mode).resize((w, h), Image.LANCZOS)
    return np.asarray(im, np.float32) / 255.0


def encode(img, px, masked=False, quality=88, palette=True):
    """float image -> deterministic JPEG (opaque) or PNG with binary alpha (masked) bytes."""
    a8 = (np.clip(img, 0, 1) * 255 + 0.5).astype(np.uint8)
    buf = io.BytesIO()
    if not masked:
        im = Image.fromarray(a8[..., :3], 'RGB')
        if im.size != (px, px):
            im = im.resize((px, px), Image.LANCZOS)
        im.save(buf, 'JPEG', quality=quality, optimize=True, progressive=False, subsampling=2)
        return buf.getvalue()
    im = Image.fromarray(a8, 'RGBA')
    if im.size != (px, px):
        rgb = im.convert('RGB').resize((px, px), Image.LANCZOS)
        al = im.getchannel('A').resize((px, px), Image.LANCZOS)
        arr = np.concatenate([np.asarray(rgb, np.float32) / 255.0, np.asarray(al, np.float32)[..., None] / 255.0], -1)
    else:
        arr = a8.astype(np.float32) / 255.0
    alpha = (arr[..., 3] > 0.5).astype(np.float32)
    rgb = bleed(arr[..., :3], alpha)
    out = np.concatenate([rgb, alpha[..., None]], -1)
    a8 = (np.clip(out, 0, 1) * 255 + 0.5).astype(np.uint8)
    im = Image.fromarray(a8, 'RGBA')
    if palette:
        im = im.quantize(colors=256, method=Image.Quantize.FASTOCTREE, dither=Image.Dither.NONE)
    im.save(buf, 'PNG', optimize=True)
    return buf.getvalue()
