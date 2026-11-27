"""Cinematic surfaces: procedural PBR maps painted in METRES (base colour, height -> normal, ORM).

The storybook painters in paint.py are a retired look. This module paints the materials library of
docs/ART_DIRECTION.md 3.2 (lime wash over rubble, andesite, grey timber, brass, iron, terracotta,
glass grime) as plain glTF PBR maps: base colour (sRGB JPEG), tangent-space normal (OpenGL +Y,
from a height field), and ORM (occlusion R, roughness G, metallic B). Everything is numpy +
scipy, deterministic for a seed, no bpy: the same function always writes the same bytes.

    at = surface.MapAtlas('sat_house_neighbour', px=2048)
    m = at.region('wall_a', (0, 0.5, 0.5, 1.0), x0=-3.4, y0=0.0, w_m=1.8, h_m=2.35)   # metres
    surface.rubble(m, seed=3); surface.lime_wash(m, ...); surface.soot(m, x=-1.4, y0=1.95, y1=2.9)
    paths = at.files()        # {'base': .jpg, 'normal': .jpg, 'orm': .jpg}  (cached by content hash)
    k.material('opaque', paths['base'], normal=paths['normal'], orm=paths['orm'])

A region is a window of the atlas that knows its own metric frame: m.X / m.Y are the metres of
every texel (x to the right, y up), so wear is placed where its cause acts (soot above the lamp,
damp at the foot of the wall, polish at hand height) in the asset's own coordinates. UVs are
made to match with `region_uv(rect, x, y)` / at.uv().

Value conventions: col is sRGB 0..1; hgt in metres (relief, a few mm); rough 0..1; metal 0..1;
ao 0..1 (cavity occlusion only; ART_DIRECTION 3.1: at most 10 % occlusion baked into base colour,
which `files()` applies).
"""
import hashlib
import io
import os

import numpy as np
from PIL import Image
from scipy import ndimage
from scipy.spatial import cKDTree

from . import paths

KIT_VERSION = 'surface/1'


# ---------------------------------------------------------------------------------------------
# colour and noise helpers
# ---------------------------------------------------------------------------------------------

def hexc(h):
    h = h.lstrip('#')
    return np.array([int(h[i:i + 2], 16) / 255.0 for i in (0, 2, 4)], np.float32)


def fbm(shape, cell_px, rng, octaves=4, persistence=0.5):
    """Smooth value noise in about [-1, 1]: sum of bicubically enlarged random grids."""
    h, w = shape
    out = np.zeros((h, w), np.float32)
    amp, tot = 1.0, 0.0
    c = max(float(cell_px), 1.0)
    for _ in range(octaves):
        gh, gw = int(np.ceil(h / c)) + 3, int(np.ceil(w / c)) + 3
        g = rng.standard_normal((gh, gw)).astype(np.float32)
        z = ndimage.zoom(g, c, order=3, mode='reflect', grid_mode=False)
        out += amp * z[:h, :w]
        tot += amp
        amp *= persistence
        c = max(c / 2.0, 1.0)
    out /= tot
    return np.clip(out / 0.75, -1, 1)


def smooth(x, e0, e1):
    t = np.clip((x - e0) / (e1 - e0), 0, 1)
    return t * t * (3 - 2 * t)


def blur(a, px):
    return ndimage.gaussian_filter(a, px) if px > 0 else a


def lerp(a, b, t):
    """a + (b - a) t; a 2-D t broadcasts over colour channels."""
    a = np.asarray(a, np.float32)
    b = np.asarray(b, np.float32)
    t = np.asarray(t, np.float32)
    if t.ndim == 2 and (a.shape[-1:] == (3,) or b.shape[-1:] == (3,)):
        t = t[..., None]
    return a + (b - a) * t


# ---------------------------------------------------------------------------------------------
# maps
# ---------------------------------------------------------------------------------------------

class Maps:
    """One metric canvas: arrays (h, w); X, Y metres of each texel centre (y up)."""

    def __init__(self, w_px, h_px, x0, y0, w_m, h_m, seed=0, base='#808080', rough=0.85, metal=0.0):
        self.w, self.h = int(w_px), int(h_px)
        self.x0, self.y0, self.w_m, self.h_m = x0, y0, w_m, h_m
        self.ppm = self.w / float(w_m)
        xs = x0 + (np.arange(self.w) + 0.5) / self.w * w_m
        ys = y0 + h_m - (np.arange(self.h) + 0.5) / self.h * h_m
        self.X, self.Y = np.meshgrid(xs.astype(np.float32), ys.astype(np.float32))
        self.col = np.ones((self.h, self.w, 3), np.float32) * hexc(base)
        self.hgt = np.zeros((self.h, self.w), np.float32)
        self.rough = np.full((self.h, self.w), rough, np.float32)
        self.metal = np.full((self.h, self.w), metal, np.float32)
        self.ao = np.ones((self.h, self.w), np.float32)
        self.seed = seed
        self.rng = np.random.default_rng(seed)

    def noise(self, cell_m, octaves=4, persistence=0.5, salt=0):
        """fbm with features of about cell_m metres, sampled in GLOBAL metres so neighbouring
        regions with the same seed and salt continue each other (approximately)."""
        r = np.random.default_rng(abs(hash((self.seed, salt, round(self.x0, 3), round(self.y0, 3)))) % (2 ** 32))
        return fbm((self.h, self.w), cell_m * self.ppm, r, octaves, persistence)

    def px(self, metres):
        return metres * self.ppm


def normal_from_height(hgt, ppm, strength=1.0):
    """Tangent-space normal (OpenGL: +Y = up the image) from a height field in metres."""
    dy, dx = np.gradient(hgt * ppm * strength)
    # rows go down the image, so d/dv = -d/drow
    n = np.stack([-dx, dy, np.ones_like(hgt)], -1)
    n /= np.linalg.norm(n, axis=-1, keepdims=True)
    return n * 0.5 + 0.5


class MapAtlas:
    """A 2048 (or smaller) atlas of metric regions, written as three images."""

    def __init__(self, name, px=2048, normal_strength=1.0):
        self.name = name
        self.px = int(px)
        self.col = np.ones((self.px, self.px, 3), np.float32) * hexc('#6E6A63')
        self.hgt = np.zeros((self.px, self.px), np.float32)
        self.rough = np.full((self.px, self.px), 0.85, np.float32)
        self.metal = np.zeros((self.px, self.px), np.float32)
        self.ao = np.ones((self.px, self.px), np.float32)
        self.nrm = np.zeros((self.px, self.px, 3), np.float32)
        self.nrm[..., 2] = 1.0
        self.nrm[..., :2] = 0.5
        self.nrm = self.nrm * 0 + np.array([0.5, 0.5, 1.0], np.float32)
        self.rects = {}
        self.frames = {}
        self.normal_strength = normal_strength
        self._open = {}

    def region(self, name, rect, x0, y0, w_m, h_m, seed=0, base='#808080', rough=0.85, metal=0.0, fit='stretch'):
        """rect = (u0, v0, u1, v1) in UV (v up). The region maps the metric window
        [x0, x0 + w_m] x [y0, y0 + h_m]. Returns a Maps to paint; it is copied in on files()."""
        u0, v0, u1, v1 = rect
        c0, c1 = int(round(u0 * self.px)), int(round(u1 * self.px))
        r0, r1 = int(round((1 - v1) * self.px)), int(round((1 - v0) * self.px))
        m = Maps(c1 - c0, r1 - r0, x0, y0, w_m, h_m, seed=seed, base=base, rough=rough, metal=metal)
        self.rects[name] = (u0, v0, u1, v1)
        self.frames[name] = (x0, y0, w_m, h_m)
        self._open[name] = (m, (r0, r1, c0, c1))
        return m

    def canvas(self, x0, y0, w_m, h_m, ppm, seed=0, base='#808080', rough=0.85):
        """A free metric canvas (painted once across several atlas regions, so noise and wear run
        on without seams); cut into the atlas with blit()."""
        return Maps(int(round(w_m * ppm)), int(round(h_m * ppm)), x0, y0, w_m, h_m, seed=seed, base=base, rough=rough)

    def blit(self, name, u0, v0, cv, x0, y0, w_m, h_m):
        """Copy the window [x0, x0 + w_m] x [y0, y0 + h_m] of canvas cv into the atlas with its
        lower-left corner at UV (u0, v0), at the canvas's own texel density. Registers `name` for
        uv() / rect()."""
        ppm = cv.ppm
        c0 = int(round((x0 - cv.x0) * ppm))
        r0 = int(round((cv.y0 + cv.h_m - (y0 + h_m)) * ppm))
        wp, hp = int(round(w_m * ppm)), int(round(h_m * ppm))
        wp = min(wp, cv.w - c0)
        hp = min(hp, cv.h - r0)
        ac0 = int(round(u0 * self.px))
        ar1 = int(round((1 - v0) * self.px))
        ar0 = ar1 - hp
        if ar0 < 0 or ac0 + wp > self.px:
            raise ValueError('%s: %dx%d px does not fit at uv (%.3f, %.3f)' % (name, wp, hp, u0, v0))
        sl = (slice(r0, r0 + hp), slice(c0, c0 + wp))
        dst = (slice(ar0, ar1), slice(ac0, ac0 + wp))
        if not hasattr(cv, '_nrm'):
            cv._nrm = normal_from_height(cv.hgt, cv.ppm, self.normal_strength)
        self.col[dst] = cv.col[sl]
        self.hgt[dst] = cv.hgt[sl]
        self.rough[dst] = cv.rough[sl]
        self.metal[dst] = cv.metal[sl]
        self.ao[dst] = cv.ao[sl]
        self.nrm[dst] = cv._nrm[sl]
        u1 = (ac0 + wp) / float(self.px)
        v1 = (self.px - ar0) / float(self.px)
        self.rects[name] = (ac0 / float(self.px), (self.px - ar1) / float(self.px), u1, v1)
        self.frames[name] = (x0, y0, wp / ppm, hp / ppm)
        return self.rects[name]

    def uv(self, name, x, y):
        """UV of metric point (x, y) inside region `name`."""
        u0, v0, u1, v1 = self.rects[name]
        x0, y0, w_m, h_m = self.frames[name]
        return (u0 + (u1 - u0) * (x - x0) / w_m, v0 + (v1 - v0) * (y - y0) / h_m)

    def rect(self, name, inset=0.0):
        u0, v0, u1, v1 = self.rects[name]
        du, dv = (u1 - u0) * inset, (v1 - v0) * inset
        return (u0 + du, v0 + dv, u1 - du, v1 - dv)

    def _commit(self):
        for name, (m, (r0, r1, c0, c1)) in self._open.items():
            self.col[r0:r1, c0:c1] = m.col
            self.hgt[r0:r1, c0:c1] = m.hgt
            self.rough[r0:r1, c0:c1] = m.rough
            self.metal[r0:r1, c0:c1] = m.metal
            self.ao[r0:r1, c0:c1] = m.ao
            self.nrm[r0:r1, c0:c1] = normal_from_height(m.hgt, m.ppm, self.normal_strength)
        self._open = {}

    def images(self):
        self._commit()
        ao = np.clip(self.ao, 0, 1)
        base = np.clip(self.col * (0.9 + 0.1 * ao[..., None]), 0, 1)      # <= 10 % occlusion in base colour
        orm = np.stack([ao, np.clip(self.rough, 0.02, 1), np.clip(self.metal, 0, 1)], -1)
        return base, np.clip(self.nrm, 0, 1), orm

    def files(self):
        """Encode and cache: {'base', 'normal', 'orm'} -> paths named <atlas>_<kind>.jpg (the
        basename becomes the glTF image name; the content hash goes into the folder)."""
        base, nrm, orm = self.images()
        out = {}
        h = hashlib.sha1()
        blobs = {}
        for kind, arr, q, sub in (('base', base, 90, 2), ('normal', nrm, 92, 0), ('orm', orm, 90, 2)):
            a8 = (np.clip(arr, 0, 1) * 255 + 0.5).astype(np.uint8)
            buf = io.BytesIO()
            Image.fromarray(a8, 'RGB').save(buf, 'JPEG', quality=q, optimize=True, progressive=False, subsampling=sub)
            blobs[kind] = buf.getvalue()
            h.update(blobs[kind])
        d = paths.cache_dir('surface/' + h.hexdigest()[:20])
        for kind, data in blobs.items():
            p = os.path.join(d, '%s_%s.jpg' % (self.name, kind))
            if not os.path.exists(p):
                with open(p, 'wb') as f:
                    f.write(data)
            out[kind] = p
        return out


# ---------------------------------------------------------------------------------------------
# materials of the library (ART_DIRECTION 3.2)
# ---------------------------------------------------------------------------------------------

def cells(m, size_m, jitter=0.85, aspect=1.0, salt=0, rows=False):
    """Voronoi cells over the region (in metres). Returns (id, f1, f2) arrays: cell index, distance
    to the nearest and second-nearest site (metres). aspect > 1 widens cells (coursed stone);
    rows=True lays sites in courses."""
    rng = np.random.default_rng(m.seed * 7919 + salt)
    pad = size_m * 2
    xs, ys = [], []
    if rows:
        y = m.y0 - pad
        while y < m.y0 + m.h_m + pad:
            hgt = size_m * rng.uniform(0.75, 1.25)
            x = m.x0 - pad + rng.uniform(0, size_m * aspect)
            while x < m.x0 + m.w_m + pad:
                wdt = size_m * aspect * rng.uniform(0.6, 1.5)
                xs.append(x + wdt / 2)
                ys.append(y + hgt / 2 + rng.uniform(-0.15, 0.15) * hgt)
                x += wdt
            y += hgt
    else:
        n = int((m.w_m + 2 * pad) * (m.h_m + 2 * pad) / (size_m * size_m * aspect)) + 4
        xs = rng.uniform(m.x0 - pad, m.x0 + m.w_m + pad, n)
        ys = rng.uniform(m.y0 - pad, m.y0 + m.h_m + pad, n)
    pts = np.stack([np.asarray(xs) / aspect, np.asarray(ys)], -1)
    tree = cKDTree(pts)
    q = np.stack([m.X.ravel() / aspect, m.Y.ravel()], -1)
    # warp the lookup a little: hand-laid, not a perfect diagram
    wx = m.noise(size_m * 0.7, 3, salt=salt + 11).ravel() * size_m * 0.12
    wy = m.noise(size_m * 0.7, 3, salt=salt + 12).ravel() * size_m * 0.12
    q = q + np.stack([wx / aspect, wy], -1)
    d, i = tree.query(q, k=2)
    sh = (m.h, m.w)
    return i[:, 0].reshape(sh), d[:, 0].reshape(sh), d[:, 1].reshape(sh)


def per_cell(ids, rng_seed, n_max=None):
    rng = np.random.default_rng(rng_seed)
    n = int(ids.max()) + 1 if n_max is None else n_max
    return rng.random(n).astype(np.float32)


def rubble(m, size_m=0.24, mortar_m=0.018, stones=('#6E6A63', '#8E8576', '#5E5B55', '#7C766B'),
           mortar='#8F887A', relief=0.012, rows=True, aspect=1.6, salt=0):
    """Rubble stone wall: coursed, irregular stones, recessed mortar. Height in metres."""
    ids, f1, f2 = cells(m, size_m, aspect=aspect, salt=salt, rows=rows)
    edge = (f2 - f1)
    r = per_cell(ids, m.seed + salt)
    r2 = per_cell(ids, m.seed + salt + 1)
    pal = np.array([hexc(c) for c in stones])
    sc = pal[(r * len(pal)).astype(int) % len(pal)][ids]
    sc = sc * (0.88 + 0.24 * r2[ids])[..., None]
    mortar_mask = 1 - smooth(edge, mortar_m * 0.6, mortar_m * 1.6)
    dome = smooth(edge, 0.0, size_m * 0.45)
    hn = m.noise(size_m * 0.25, 3, salt=salt + 3)
    m.hgt += (dome * relief * (0.6 + 0.4 * r2[ids]) + hn * relief * 0.25) * (1 - mortar_mask) - mortar_mask * relief * 0.4
    m.col = lerp(sc, hexc(mortar), mortar_mask)
    m.ao *= 1 - mortar_mask * 0.45
    m.rough[:] = 0.86 + 0.06 * hn
    return mortar_mask


def lime_wash(m, colors=('#D6D0C3', '#CFC8B8', '#C9CCC8'), cover=0.82, flake=None, salt=0, stone_show=0.35):
    """Many coats of lime wash over what is painted: thin where the stone domes, flaking where the
    mask says (corners, hand height). flake: array 0..1 of extra flaking. Keeps the relief of the
    stones (the wash follows it) and adds a little of its own."""
    n1 = m.noise(0.6, 4, salt=salt + 21)
    n2 = m.noise(0.08, 3, salt=salt + 22)
    n3 = m.noise(1.8, 3, salt=salt + 23)
    under = m.col.copy()
    fresh, aged, blue = (hexc(c) for c in colors)
    wash = lerp(aged, fresh, smooth(n3, -0.4, 0.6))
    wash = lerp(wash, blue, smooth(n1, 0.35, 0.8) * 0.7)          # an older blue-tinged coat
    hn = m.hgt / max(np.abs(m.hgt).max(), 1e-6)
    thin = smooth(hn * 0.8 + n2 * 0.4, 0.55, 1.1) * stone_show     # tops of stones wear through
    fl = np.zeros_like(n1) if flake is None else flake
    lost = smooth(fl + n2 * 0.2 + n1 * 0.12, 0.72, 0.86)             # flaked to the stone (only where flake says)
    keep = np.clip(cover - thin, 0, 1) * (1 - lost)
    # flaking edges are a step: the old coat stands 0.5 mm proud of the stone
    m.hgt += keep * 0.0006 + n2 * 0.0003
    m.col = lerp(under * 0.95, wash, keep)
    # streaks of the wash's own grain, very low contrast
    m.col *= (1 + n2 * 0.025)[..., None]
    m.rough[:] = np.clip(0.90 + 0.05 * n2 - lost * 0.04, 0, 1)
    return keep


def soot(m, x, y0, y1, w0=0.12, w1=0.55, strength=0.85, color='#3A3634', salt=0):
    """A soot tongue above a flame: from y0 (narrow) widening to y1, densest just above y0."""
    t = np.clip((m.Y - y0) / max(y1 - y0, 1e-3), 0, 1)
    inside = (m.Y >= y0 - 0.03) & (m.Y <= y1 + 0.25)
    wid = w0 + (w1 - w0) * t ** 0.8
    n = m.noise(0.12, 4, salt=salt + 31)
    dx = np.abs(m.X - x + n * 0.04) / np.maximum(wid, 1e-3)
    across = np.clip(1 - dx ** 1.6, 0, 1)
    along = smooth(m.Y, y0 - 0.04, y0 + 0.08) * (1 - smooth(m.Y, y1 - 0.25 * (y1 - y0), y1 + 0.25))
    a = across * along * (1 - 0.55 * t) * strength * (0.85 + 0.3 * n)
    a = np.where(inside, np.clip(a, 0, 1), 0)
    m.col = lerp(m.col, hexc(color), a)
    m.rough = np.clip(m.rough - a * 0.08, 0, 1)
    return a


def damp(m, height=0.4, color='#5F6157', strength=0.45, salt=0):
    """Rising damp: darker and faintly green below `height` with a ragged tide line."""
    n = m.noise(0.25, 4, salt=salt + 41)
    line = height + n * 0.08
    a = (1 - smooth(m.Y, line - 0.12, line)) * strength
    tide = np.exp(-((m.Y - line) / 0.015) ** 2) * 0.12
    m.col = lerp(m.col, hexc(color), np.clip(a, 0, 1))
    m.col *= (1 - tide)[..., None]
    m.rough = np.clip(m.rough - a * 0.1, 0, 1)
    return a


def stain(m, x0, x1, y_top, length, color='#7A5240', strength=0.5, salt=0):
    """Drip streaks running down from a fixing (rust under iron, dirt under a sill)."""
    rng = np.random.default_rng(m.seed + salt + 51)
    a = np.zeros((m.h, m.w), np.float32)
    for _ in range(int(max(3, (x1 - x0) * 40))):
        xc = rng.uniform(x0, x1)
        L = length * rng.uniform(0.3, 1.0)
        w = rng.uniform(0.004, 0.012)
        g = np.exp(-((m.X - xc) / w) ** 2) * (m.Y <= y_top) * np.clip(1 - (y_top - m.Y) / L, 0, 1) ** 1.5
        a = np.maximum(a, g * rng.uniform(0.4, 1.0))
    m.col = lerp(m.col, hexc(color), np.clip(a * strength, 0, 1))
    return a


def mark(m, mask, color, alpha=1.0, rough=None, hgt=None):
    """Composite a mask (0..1) of a colour; optional roughness and height changes."""
    a = np.clip(mask, 0, 1) * alpha
    m.col = lerp(m.col, hexc(color) if isinstance(color, str) else color, a)
    if rough is not None:
        m.rough = lerp(m.rough, rough, a)
    if hgt is not None:
        m.hgt = m.hgt + mask * hgt
    return a


def rect_mask(m, x0, x1, y0, y1, soft=0.004):
    return smooth(m.X, x0 - soft, x0 + soft) * (1 - smooth(m.X, x1 - soft, x1 + soft)) * \
        smooth(m.Y, y0 - soft, y0 + soft) * (1 - smooth(m.Y, y1 - soft, y1 + soft))


def disc_mask(m, cx, cy, r, soft=0.003):
    d = np.hypot(m.X - cx, m.Y - cy)
    return 1 - smooth(d, r - soft, r + soft)


def line_mask(m, pts, width, soft=0.6):
    """Polyline stroke of `width` metres (pencil lines, scratches, cracks)."""
    a = np.zeros((m.h, m.w), np.float32)
    for (xa, ya), (xb, yb) in zip(pts[:-1], pts[1:]):
        dx, dy = xb - xa, yb - ya
        L2 = max(dx * dx + dy * dy, 1e-9)
        t = np.clip(((m.X - xa) * dx + (m.Y - ya) * dy) / L2, 0, 1)
        d = np.hypot(m.X - (xa + t * dx), m.Y - (ya + t * dy))
        a = np.maximum(a, 1 - smooth(d, width * 0.5 * soft, width * 0.5))
    return a


def timber(m, plank_w=0.15, vertical=True, colors=('#8B857A', '#7B766C', '#5E5850'), paint='#5D7A8A',
           paint_left=0.35, gap=0.006, salt=0, grain_m=0.012, plank_x0=None):
    """Weathered grey planks: raised grain, checks, darker gaps, old paint surviving in the cracks."""
    U = (m.X if vertical else m.Y) - (plank_x0 if plank_x0 is not None else 0.0)
    V = m.Y if vertical else m.X
    idx = np.floor(U / plank_w).astype(int)
    fu = U / plank_w - idx
    r = np.random.default_rng(m.seed + salt + 61).random(int(idx.max() - idx.min()) + 3).astype(np.float32)
    rr = r[idx - idx.min()]
    pal = np.array([hexc(c) for c in colors])
    base = lerp(pal[0], pal[1], rr)
    gr = m.noise(grain_m, 2, salt=salt + 62)
    # grain: long streaks along V
    rng = np.random.default_rng(m.seed + salt + 63)
    ph = rng.random(64).astype(np.float32) * 6.28
    gstreak = np.sin((U * 260.0 + np.sin(V * 3.1 + rr * 9) * 0.6 + gr * 0.4) * 6.28 / plank_w * 0.05 + ph[(idx - idx.min()) % 64])
    lowf = m.noise(0.5, 3, salt=salt + 64)
    col = base * (0.92 + 0.08 * gstreak[..., None]) * (0.95 + 0.07 * lowf[..., None])
    gapm = 1 - smooth(np.minimum(fu, 1 - fu) * plank_w, gap * 0.3, gap)
    # checks: thin dark cracks along the grain
    chk = np.clip(m.noise(0.05, 3, salt=salt + 65) * 3 - 2.2, 0, 1) * smooth(np.abs(gstreak), 0.85, 1.0)
    paintm = np.clip(gapm * 1.2 + chk * 1.0, 0, 1) * smooth(m.noise(0.3, 3, salt=salt + 66), 0.3 - paint_left, 0.6 - paint_left)
    col = lerp(col, pal[2] * 0.6, gapm * 0.7)
    col = lerp(col, hexc(paint), paintm)
    m.col = col
    m.hgt += gstreak * 0.0006 - gapm * 0.004 - chk * 0.0015 + lowf * 0.0008
    m.rough[:] = np.clip(0.82 + 0.06 * gstreak - paintm * 0.1, 0, 1)
    m.ao *= 1 - gapm * 0.5
    return idx, fu


def metal(m, kind='brass', polish=None, tarnish=0.5, salt=0, hammered=0.0):
    """Brass / iron / tin. polish: mask 0..1 where hands keep it bright. Metal = 1."""
    n = m.noise(0.03, 4, salt=salt + 71)
    nl = m.noise(0.2, 3, salt=salt + 72)
    if kind == 'brass':
        aged, bright, dark = hexc('#B39858'), hexc('#CDB47A'), hexc('#6E6142')
        r_pol, r_tar = 0.28, 0.62
    elif kind == 'iron':
        aged, bright, dark = hexc('#4A4744'), hexc('#6A6660'), hexc('#2E2D2C')
        r_pol, r_tar = 0.45, 0.78
    elif kind == 'tin':
        aged, bright, dark = hexc('#8F8C86'), hexc('#C8C4BC'), hexc('#5A5855')
        r_pol, r_tar = 0.35, 0.6
    elif kind == 'copper':
        aged, bright, dark = hexc('#8E6650'), hexc('#B27B5E'), hexc('#4E3A30')
        r_pol, r_tar = 0.35, 0.6
    else:
        raise ValueError(kind)
    t = np.clip(tarnish + nl * 0.25 + n * 0.1, 0, 1)
    col = lerp(aged, dark, t * 0.8)
    p = np.zeros_like(n) if polish is None else np.clip(polish, 0, 1)
    col = lerp(col, bright, p)
    m.col = col
    m.metal[:] = 1.0
    m.rough[:] = np.clip(lerp(np.full_like(n, r_tar), np.full_like(n, r_pol), p) + n * 0.05, 0.2, 1)
    if hammered:
        dim = m.noise(0.012, 2, salt=salt + 73)
        m.hgt += dim * hammered
    return t


def rust(m, amount, salt=0):
    """Rust (dielectric) over iron: amount mask 0..1."""
    n = m.noise(0.02, 4, salt=salt + 81)
    a = np.clip(amount * (0.7 + 0.5 * n), 0, 1)
    m.col = lerp(m.col, hexc('#7A5240') * (0.85 + 0.2 * n[..., None]), a)
    m.metal = m.metal * (1 - a)
    m.rough = lerp(m.rough, np.full_like(a, 0.88), a)
    m.hgt += a * 0.0005 * n
    return a


def terracotta(m, salt=0, bloom=0.4, moss_side=None, fade=0.5):
    """Terracotta: sun-faded, white salt bloom, moss on the shaded side (mask)."""
    n = m.noise(0.05, 4, salt=salt + 91)
    nl = m.noise(0.3, 3, salt=salt + 92)
    col = lerp(hexc('#9C705C'), hexc('#AE8770'), np.clip(fade + nl * 0.15, 0, 1))
    col = col * (0.94 + 0.06 * n[..., None])
    # salt bloom: fine crystalline crust, densest in a band above the soil line and at the foot
    fine = m.noise(0.012, 3, salt=salt + 93)
    band = smooth(m.noise(0.25, 3, salt=salt + 95), -0.2, 0.6)
    salt_m = np.clip(smooth(fine, 0.25, 0.7) * band * bloom, 0, 1)
    col = lerp(col, hexc('#C9C0B0'), salt_m * 0.6)
    if moss_side is not None:
        mm = np.clip(moss_side * smooth(m.noise(0.06, 4, salt=salt + 94), -0.1, 0.5), 0, 1)
        col = lerp(col, hexc('#5E6150'), mm * 0.8)
    m.col = col
    m.hgt += n * 0.0006
    m.rough[:] = np.clip(0.88 + 0.05 * n, 0, 1)


def cobbles(m, size_m=0.16, salt=0, joint_m=0.02, polish=0.5, colors=('#5E5B55', '#6E6A63', '#4F4E4A', '#66625B')):
    """Andesite setts / cobbles: dished and polished on top, dark joints with grit and weeds."""
    ids, f1, f2 = cells(m, size_m, aspect=1.25, salt=salt, rows=True)
    edge = f2 - f1
    r = per_cell(ids, m.seed + salt + 3)
    r2 = per_cell(ids, m.seed + salt + 4)
    pal = np.array([hexc(c) for c in colors])
    sc = pal[(r * len(pal)).astype(int) % len(pal)][ids] * (0.9 + 0.18 * r2[ids])[..., None]
    joint = 1 - smooth(edge, joint_m * 0.5, joint_m * 1.4)
    dome = smooth(edge, 0, size_m * 0.5)
    n = m.noise(0.03, 3, salt=salt + 5)
    m.hgt += dome * 0.012 * (0.5 + 0.5 * r2[ids]) + n * 0.0015 - joint * 0.01
    top = smooth(dome, 0.45, 0.95)
    m.col = lerp(sc, hexc('#2C2B28'), joint * 0.85)
    m.col = lerp(m.col, m.col * 1.08, top[..., None] * polish * 0.6)
    m.rough[:] = np.clip(0.82 - top * polish * 0.3 + n * 0.04, 0, 1)
    m.ao *= 1 - joint * 0.5
    return joint


def paper(m, salt=0, yellow=0.4):
    n = m.noise(0.02, 3, salt=salt + 101)
    m.col = lerp(hexc('#D9D1BE'), hexc('#CFC2A2'), np.clip(yellow + 0.2 * n, 0, 1))
    m.rough[:] = 0.9
    m.hgt += n * 0.0002


def plaster_over(m, wounds, colors=('#C9C2B2', '#BDB5A4'), thick=0.004, salt=0):
    """Lime plaster laid over what is painted (rubble), whole except where `wounds` (0..1) say it
    has fallen: there the stone and mortar show, framed by a crisp broken edge a few mm high.
    Plaster is smooth with low-frequency trowel variation; call lime_wash after it (stone_show=0)."""
    n = m.noise(0.4, 4, salt=salt + 111)
    nf = m.noise(0.03, 3, salt=salt + 112)
    w = np.clip(wounds, 0, 1)
    hard = smooth(w + nf * 0.15, 0.45, 0.55)
    pc = lerp(hexc(colors[0]), hexc(colors[1]), smooth(n, -0.6, 0.6))
    under_c, under_h = m.col.copy(), m.hgt.copy()
    m.col = lerp(pc, under_c, hard)
    m.hgt = under_h * hard + (1 - hard) * (thick + n * 0.0012 + nf * 0.0003)
    edge = np.clip(blur(hard, 1.2) - hard, 0, 1)
    m.col = lerp(m.col, m.col * 0.8, edge * 2.0)
    m.ao = m.ao * hard + (1 - hard)          # plaster hides the mortar's cavities
    m.ao *= 1 - edge * 0.5
    return hard
