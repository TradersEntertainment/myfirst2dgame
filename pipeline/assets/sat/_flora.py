"""Leaf and flower card painters for the cinematic `sat` set (RGBA numpy, binary alpha after encode).

Muted, naturalistic colour (ART_DIRECTION 4.1: leaves olive / grey-green within C 0.065; the
geranium's faded red and the four o'clock's cream are small accents <= C 0.11). Shapes are real
leaf outlines (ovate-acuminate Mirabilis, scalloped Pelargonium, lobed fig, cypress scale
sprays) with a midrib and veins, lit only by a gentle across-the-leaf value change: the scene's
light does the shading. Used through paint.Atlas.add_array (the Atlas caches by these arguments).
"""
import math

import numpy as np
from scipy import ndimage


def _hex(h):
    h = h.lstrip('#')
    return np.array([int(h[i:i + 2], 16) / 255.0 for i in (0, 2, 4)], np.float32)


def _canvas(size):
    return np.zeros((size, size, 4), np.float32)


def _over(img, mask, col):
    a = np.clip(mask, 0, 1)[..., None]
    img[..., :3] = img[..., :3] * (1 - a) + col * a
    img[..., 3:] = np.maximum(img[..., 3:], a)


def _leaf_mask(size, cx, cy, L, W, ang, shape='ovate'):
    """Leaf of length L, width W (pixels), base at (cx, cy), pointing at ang. Returns (mask,
    along 0..1, across -1..1)."""
    yy, xx = np.mgrid[0:size, 0:size].astype(np.float32)
    dx, dy = xx - cx, yy - cy
    ca, sa = math.cos(ang), math.sin(ang)
    u = (dx * ca + dy * sa) / L                 # along the leaf
    v = (-dx * sa + dy * ca) / (W / 2)          # across
    if shape == 'ovate':        # Mirabilis: broad base, long acuminate tip
        half = np.where(u < 0.35, np.sqrt(np.clip(u / 0.35, 0, 1)) * 1.0, np.clip(1 - (u - 0.35) / 0.65, 0, 1) ** 1.4)
    elif shape == 'round':      # Pelargonium: round, scalloped, heart base
        r = np.sqrt((u - 0.5) ** 2 * 4 + (v * W / L) ** 2 * 1.0)
        th = np.arctan2(v, u - 0.5)
        edge = 1 + 0.07 * np.cos(th * 9)
        m = (r < edge).astype(np.float32) * (u > -0.02)
        return m, u, v
    elif shape == 'fig':        # three to five lobes
        r = np.sqrt((u - 0.45) ** 2 * 4 + (v * W / L) ** 2)
        th = np.arctan2(v, u - 0.45)
        lob = 0.62 + 0.38 * np.abs(np.cos(th * 2.5)) ** 0.6
        m = (r < lob).astype(np.float32) * (u > -0.02)
        return m, u, v
    else:
        half = np.clip(np.sin(np.clip(u, 0, 1) * math.pi), 0, 1) ** 0.8
    m = ((np.abs(v) < half) & (u > 0) & (u < 1)).astype(np.float32)
    return m, u, v


def leaves(size=512, seed=1, n=9, shape='ovate', cols=('#4E5640', '#5E6650', '#3E4636'), length=(0.28, 0.42),
           width=0.45, vein='#6E7458', spread=1.0, centre=(0.5, 0.95), up=True):
    rng = np.random.default_rng(seed)
    img = _canvas(size)
    pal = [_hex(c) for c in cols]
    for i in range(n):
        L = rng.uniform(*length) * size
        W = L * width * rng.uniform(0.85, 1.15)
        ang = -math.pi / 2 + rng.uniform(-1.0, 1.0) * spread if up else rng.uniform(0, 2 * math.pi)
        cx = centre[0] * size + rng.uniform(-0.08, 0.08) * size
        cy = centre[1] * size + rng.uniform(-0.05, 0.05) * size
        m, u, v = _leaf_mask(size, cx, cy, L, W, ang, shape)
        c = pal[rng.integers(len(pal))] * rng.uniform(0.85, 1.1)
        # across-the-leaf value and veins
        shade = (1 - 0.12 * np.abs(v)) * (0.9 + 0.12 * np.clip(u, 0, 1))
        rib = np.exp(-(v / 0.06) ** 2) * (u > 0) * (u < 0.95)
        veins = np.exp(-(((np.abs(v) - u * 0.0) % 0.33 - 0.165) / 0.03) ** 2) * 0.0
        col = c[None, None, :] * shade[..., None]
        col = col * (1 - rib[..., None] * 0.35) + _hex(vein)[None, None, :] * rib[..., None] * 0.35
        a = m * (img[..., 3] < 0.5 + 0.5 * (i % 2))
        img[..., :3] = np.where(m[..., None] > 0, col, img[..., :3])
        img[..., 3] = np.maximum(img[..., 3], m)
    return img


def flowers(size=512, seed=2, state='open', n=7, leaf_n=8):
    """Four o'clock (Mirabilis), the cream-white variety with a yellow throat: open trumpets
    (five-lobed discs seen at angles) or shut (twisted, spent tubes)."""
    img = leaves(size, seed, n=leaf_n, shape='ovate', length=(0.3, 0.44))
    rng = np.random.default_rng(seed + 100)
    yy, xx = np.mgrid[0:size, 0:size].astype(np.float32)
    for i in range(n):
        cx = rng.uniform(0.2, 0.8) * size
        cy = rng.uniform(0.12, 0.55) * size
        if state == 'open':
            r = rng.uniform(0.07, 0.1) * size
            tilt = rng.uniform(0.45, 1.0)
            rot = rng.uniform(0, math.pi)
            dx, dy = xx - cx, yy - cy
            ca, sa = math.cos(rot), math.sin(rot)
            u = dx * ca + dy * sa
            v = (-dx * sa + dy * ca) / tilt
            rr = np.sqrt(u * u + v * v) / r
            th = np.arctan2(v, u)
            edge = 1 - 0.1 * np.abs(np.cos(th * 2.5))
            m = (rr < edge).astype(np.float32)
            col = np.ones((size, size, 3), np.float32) * _hex('#E4DDCB')
            col = col * (0.88 + 0.12 * rr[..., None])
            throat = np.exp(-(rr / 0.28) ** 2)[..., None]
            col = col * (1 - throat) + _hex('#CDB060')[None, None] * throat
            folds = (0.92 + 0.08 * np.cos(th * 5))[..., None]
            col = col * folds
            # the tube behind the flower
            tube, _, tv = _leaf_mask(size, cx, cy, r * 1.6, r * 0.32, rot + math.pi / 2 + rng.uniform(-0.3, 0.3), 'tube')
            _over(img, tube * (1 - m), _hex('#C9C2AE'))
            img[..., :3] = np.where(m[..., None] > 0, col, img[..., :3])
            img[..., 3] = np.maximum(img[..., 3], m)
        else:
            L = rng.uniform(0.1, 0.15) * size
            ang = -math.pi / 2 + rng.uniform(-0.7, 0.7)
            m, u, v = _leaf_mask(size, cx, cy + L, L, L * 0.22, ang, 'tube')
            twist = 0.85 + 0.15 * np.sin(u * 30)
            col = _hex('#B9AE9A')[None, None] * twist[..., None]
            img[..., :3] = np.where(m[..., None] > 0, col, img[..., :3])
            img[..., 3] = np.maximum(img[..., 3], m)
    return img


def geranium(size=512, seed=3, n_umbels=3):
    img = leaves(size, seed, n=10, shape='round', cols=('#4F5A44', '#5A6450', '#46503C'), length=(0.22, 0.3),
                 width=1.0, spread=1.3)
    rng = np.random.default_rng(seed + 7)
    yy, xx = np.mgrid[0:size, 0:size].astype(np.float32)
    # the darker zone ring of Pelargonium zonale leaves is in the leaf colour variation; umbels:
    for i in range(n_umbels):
        cx = rng.uniform(0.25, 0.75) * size
        cy = rng.uniform(0.1, 0.35) * size
        stem, _, _ = _leaf_mask(size, cx, cy, size * 0.35, size * 0.025, math.pi / 2 + rng.uniform(-0.2, 0.2), 'tube')
        _over(img, stem, _hex('#5E6650'))
        for j in range(9):
            a = rng.uniform(0, 2 * math.pi)
            d = rng.uniform(0, 0.07) * size
            px, py = cx + math.cos(a) * d, cy + math.sin(a) * d * 0.7
            r = rng.uniform(0.022, 0.032) * size
            m = (np.hypot(xx - px, yy - py) < r).astype(np.float32)
            c = _hex(['#8E5049', '#9A5A50', '#7E4A45'][j % 3]) * rng.uniform(0.9, 1.08)
            _over(img, m, c)
    return img


def spray(size=512, seed=4, cols=('#2A322C', '#34403A', '#222A26'), n=60):
    """Cypress: dense flattened scale sprays (a dark, fine texture with a ragged edge)."""
    rng = np.random.default_rng(seed)
    img = _canvas(size)
    yy, xx = np.mgrid[0:size, 0:size].astype(np.float32)
    for i in range(n):
        cx, cy = rng.uniform(0.15, 0.85) * size, rng.uniform(0.1, 0.95) * size
        r = rng.uniform(0.04, 0.1) * size
        noise = ndimage.zoom(rng.standard_normal((8, 8)), size / 8.0, order=1)[:size, :size]
        m = (np.hypot(xx - cx, (yy - cy) * 0.8) < r * (1 + 0.35 * noise)).astype(np.float32)
        c = _hex(cols[rng.integers(len(cols))]) * rng.uniform(0.85, 1.15)
        _over(img, m, c)
    fine = ndimage.zoom(rng.standard_normal((64, 64)), size / 64.0, order=1)[:size, :size]
    img[..., :3] *= (0.9 + 0.1 * fine)[..., None]
    return img
