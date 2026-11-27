"""SUNTURN style C - "felt and paper craft" texture generator (pure numpy, no bpy).

Every function returns float32 arrays in display (sRGB-ish) space, values 0..1.
Swatches are painted *per part*: v=0 is the part's base (dirt, darker), v=1 its top
(lighter, warmer). The cell border maps to the part's silhouette edges, so stitches
painted along the border read as seams on the finished puppet / set piece.
"""
import numpy as np
from scipy import ndimage as ndi

# ---------------------------------------------------------------- helpers

def rng(seed):
    return np.random.default_rng(seed)


def fbm(h, w, seed=0, scales=(64, 24, 8, 3), weights=(0.5, 0.3, 0.15, 0.05), wrap=True):
    """Fractal noise in ~[-1,1] built from blurred white noise (tileable when wrap)."""
    r = rng(seed)
    out = np.zeros((h, w), np.float32)
    mode = 'wrap' if wrap else 'reflect'
    for s, wt in zip(scales, weights):
        n = r.standard_normal((h, w)).astype(np.float32)
        n = ndi.gaussian_filter(n, s / 3.0, mode=mode)
        n /= (n.std() + 1e-6)
        out += wt * n
    return out / (sum(weights) * 2.2)


def smoothstep(a, b, x):
    t = np.clip((x - a) / (b - a + 1e-9), 0, 1)
    return t * t * (3 - 2 * t)


def stroke_layer(h, w, n, length, seed, curl=0.6, thickness=1.0, angle=None, angle_jit=np.pi):
    """Rasterise n short curved strokes (fibres). Returns (h,w) coverage 0..1, wrap-around."""
    r = rng(seed)
    acc = np.zeros(h * w, np.float32)
    steps = max(4, int(length))
    x0 = r.uniform(0, w, n); y0 = r.uniform(0, h, n)
    if angle is None:
        a0 = r.uniform(0, 2 * np.pi, n)
    else:
        a0 = angle + r.uniform(-angle_jit, angle_jit, n)
    bend = r.uniform(-curl, curl, n) / steps
    L = r.uniform(0.5, 1.0, n) * length
    t = np.arange(steps, dtype=np.float32)
    ang = a0[:, None] + bend[:, None] * t[None, :] * 2
    ds = (L / steps)[:, None]
    xs = x0[:, None] + np.cumsum(np.cos(ang) * ds, axis=1)
    ys = y0[:, None] + np.cumsum(np.sin(ang) * ds, axis=1)
    xi = np.mod(np.round(xs).astype(np.int64), w)
    yi = np.mod(np.round(ys).astype(np.int64), h)
    np.add.at(acc, (yi * w + xi).ravel(), 1.0)
    acc = acc.reshape(h, w)
    if thickness > 0.3:
        acc = ndi.gaussian_filter(acc, thickness * 0.5, mode='wrap')
    return np.clip(acc / (acc.max() * 0.35 + 1e-6), 0, 1)


def hexcol(c):
    if isinstance(c, str):
        c = c.lstrip('#')
        return np.array([int(c[i:i + 2], 16) / 255.0 for i in (0, 2, 4)], np.float32)
    return np.array(c, np.float32)


def colorize(lum, base, var=None, hue_jit=0.0):
    """lum (h,w) around 1.0 -> RGB = base * lum, with optional per-pixel hue jitter field."""
    base = hexcol(base)
    img = lum[..., None] * base[None, None, :]
    if var is not None:
        # gentle warm/cool shift following a noise field (painterly colour variation)
        img = img + hue_jit * var[..., None] * np.array([0.6, 0.2, -0.6], np.float32)
    return img


def grade_vertical(img, dark=0.62, light=1.12, warm=0.04, dirt=0.25, seed=0, top_band=0.08):
    """Painted-light: darker base with contact dirt, lighter warm top."""
    h, w = img.shape[:2]
    v = np.linspace(1, 0, h, dtype=np.float32)[:, None]  # row 0 = top of image = v 1
    n = fbm(h, w, seed + 7, scales=(w / 6, w / 20), weights=(0.7, 0.3))
    g = dark + (light - dark) * smoothstep(-0.05, 0.85, v + 0.12 * n)
    out = img * g[..., None]
    # warm the lit top a touch, cool the base (coloured shade, never grey)
    out = out + warm * smoothstep(0.5, 1.0, v)[..., None] * np.array([1.0, 0.45, -0.3], np.float32)
    out = out + 0.03 * (1 - smoothstep(0.0, 0.4, v))[..., None] * np.array([-0.2, -0.25, 0.25], np.float32)
    # dirt at the contact line
    d = dirt * (1 - smoothstep(0.0, 0.12 + 0.05 * n, v)) * (0.7 + 0.3 * n)
    out = out * (1 - d[..., None] * np.array([0.55, 0.62, 0.7], np.float32))
    return out


def stitches(img, color='#f3e6c8', inset=0.035, dash=10, gap=7, width=2, sides='lrtb', seed=0, alpha=0.9):
    """Running stitch along the cell border = a seam along the part's silhouette."""
    h, w = img.shape[:2]
    c = hexcol(color)
    out = img.copy()
    r = rng(seed)
    mask = np.zeros((h, w), np.float32)
    ix, iy = int(inset * w), int(inset * h)
    period = dash + gap
    def run(n, fixed, axis):
        pos = np.arange(n)
        on = ((pos + r.integers(0, period)) % period) < dash
        for k in range(-(width // 2), width - width // 2):
            f = np.clip(fixed + k, 0, (w if axis == 'v' else h) - 1)
            if axis == 'h':
                mask[f, on] = 1
            else:
                mask[on, f] = 1
    if 't' in sides: run(w, iy, 'h')
    if 'b' in sides: run(w, h - 1 - iy, 'h')
    if 'l' in sides: run(h, ix, 'v')
    if 'r' in sides: run(h, w - 1 - ix, 'v')
    mask = ndi.gaussian_filter(mask, 0.7)
    shadow = ndi.shift(mask, (1.5, 1.5), order=1, mode='wrap')
    out = out * (1 - 0.35 * shadow[..., None])
    out = out * (1 - alpha * mask[..., None]) + alpha * mask[..., None] * c
    return out


# ---------------------------------------------------------------- materials

def felt(h, w, color, seed=0, fibre=0.22, mottle=0.12, fibre_len=None, hue_jit=0.05):
    """Needle felt: mottled wool + light and dark short curly fibres."""
    fl = fibre_len or max(6, w / 28)
    m = fbm(h, w, seed, scales=(w / 5, w / 14, w / 40, 2), weights=(0.4, 0.3, 0.2, 0.1))
    light = stroke_layer(h, w, int(h * w / 18), fl, seed + 1, curl=1.2, thickness=1.0)
    dark = stroke_layer(h, w, int(h * w / 24), fl, seed + 2, curl=1.2, thickness=1.0)
    lum = 1.0 + mottle * m + fibre * 0.9 * light - fibre * dark
    img = colorize(lum, color, fbm(h, w, seed + 3, scales=(w / 3,), weights=(1,)), hue_jit)
    return img


def paper(h, w, color, seed=0, grain=0.05, fibres=0.06, speckle=0.03):
    m = fbm(h, w, seed, scales=(w / 4, w / 12, 3, 1), weights=(0.35, 0.25, 0.2, 0.2))
    f = stroke_layer(h, w, int(h * w / 90), w / 10, seed + 1, curl=0.4, thickness=0.6)
    sp = (rng(seed + 2).random((h, w)) < 0.0015).astype(np.float32)
    sp = ndi.gaussian_filter(sp, 0.6) * 6
    lum = 1.0 + grain * m * 2 + fibres * f - speckle * sp
    return colorize(lum, color, fbm(h, w, seed + 3, scales=(w / 3,), weights=(1,)), 0.04)


def kraft(h, w, color, seed=0):
    """Paper-wrapped wire armature (tree trunks): crinkled kraft with spiral wrap creases."""
    img = paper(h, w, color, seed, grain=0.08, fibres=0.08)
    y, x = np.mgrid[0:h, 0:w].astype(np.float32)
    n = fbm(h, w, seed + 5, scales=(w / 6, w / 18), weights=(0.6, 0.4))
    wrap = np.sin((y * 0.9 + x * 0.55) / h * 2 * np.pi * 9 + 3 * n)
    crease = smoothstep(0.82, 0.98, wrap)
    shade = smoothstep(-1, 1, wrap)
    img = img * (0.86 + 0.18 * shade)[..., None]
    img = img * (1 - 0.25 * crease)[..., None]
    wr = stroke_layer(h, w, int(h * w / 160), w / 6, seed + 6, curl=0.3, thickness=0.8, angle=-1.05, angle_jit=0.3)
    img = img * (1 - 0.12 * wr)[..., None]
    return img


def wood(h, w, color, seed=0, rings=22, knots=2, vertical=True, planks=0):
    y, x = np.mgrid[0:h, 0:w].astype(np.float32)
    along, across = (y, x) if vertical else (x, y)
    size_across = w if vertical else h
    n = fbm(h, w, seed, scales=(w / 3, w / 10), weights=(0.7, 0.3), wrap=False)
    r = rng(seed)
    warp = across / size_across * rings + 2.2 * n
    for _ in range(knots):
        ky, kx = r.uniform(0.15, 0.85) * h, r.uniform(0.15, 0.85) * w
        d = np.sqrt((y - ky) ** 2 + (x - kx) ** 2) + 1
        warp = warp + 9.0 / (d / (w / 18) + 1.5)
    g = np.sin(warp * 2 * np.pi)
    lines = smoothstep(0.55, 0.95, g)
    lum = 1.0 + 0.05 * g - 0.16 * lines + 0.07 * n
    img = colorize(lum, color, n, 0.05)
    if planks:
        pw = size_across / planks
        pos = across % pw
        gap = (pos < 2.2) | (pos > pw - 1.2)
        img = img * np.where(gap, 0.45, 1.0)[..., None]
        k = (across // pw).astype(np.int64)
        tint = 1 + 0.08 * rng(seed + 9).standard_normal(planks + 2)[np.clip(k, 0, planks + 1)]
        img = img * tint[..., None]
    return img


def stone_wall(h, w, color, mortar='#d9c7a9', seed=0, rows=7, jitter=0.35):
    """Painted fieldstone wall: chunky rounded stones, each a slightly different tone."""
    r = rng(seed)
    y, x = np.mgrid[0:h, 0:w].astype(np.float32)
    pts, cols = [], []
    rh = h / rows
    for i in range(rows + 1):
        n = int(w / (rh * r.uniform(1.2, 1.6))) + 2
        xs = np.sort(r.uniform(0, w, n))
        for xx in xs:
            pts.append((i * rh + r.uniform(-jitter, jitter) * rh * 0.5, xx))
            cols.append(r.uniform(-1, 1))
    pts = np.array(pts, np.float32)
    from scipy.spatial import cKDTree
    t = cKDTree(pts * np.array([1.35, 1.0]))
    q = np.stack([y.ravel() * 1.35, x.ravel()], 1)
    d, idx = t.query(q, k=2)
    edge = (d[:, 1] - d[:, 0]).reshape(h, w)
    cell = idx[:, 0].reshape(h, w)
    cv = np.array(cols, np.float32)[cell]
    n = fbm(h, w, seed + 1, scales=(w / 8, w / 30, 3), weights=(0.5, 0.3, 0.2), wrap=False)
    stone_mask = smoothstep(rh * 0.05, rh * 0.12, edge + 1.2 * n)
    bulge = smoothstep(0, rh * 0.6, edge)  # domed stones: lighter centres
    base = hexcol(color)
    stone = base[None, None] * (0.86 + 0.12 * cv[..., None] + 0.16 * bulge[..., None] + 0.08 * n[..., None])
    stone = stone + 0.035 * cv[..., None] * np.array([0.8, 0.3, -0.5], np.float32)
    mort = hexcol(mortar)[None, None] * (0.82 + 0.08 * n[..., None])
    img = stone * stone_mask[..., None] + mort * (1 - stone_mask[..., None])
    # painted outline around stones (dark, slightly offset, like a brush line)
    outline = smoothstep(rh * 0.16, rh * 0.08, edge + 1.2 * n) * smoothstep(rh * 0.02, rh * 0.07, edge + 1.2 * n)
    img = img * (1 - 0.16 * outline[..., None])
    return img


def papier_mache(h, w, color, seed=0, strips=140, newsprint=0.04, moss=None, moss_amount=0.0):
    """Torn paper strips glued over a form, then painted (rocks, fairy chimneys)."""
    r = rng(seed)
    base = hexcol(color)
    y, x = np.mgrid[0:h, 0:w].astype(np.float32)
    lum = np.ones((h, w), np.float32)
    edges = np.zeros((h, w), np.float32)
    n = fbm(h, w, seed + 1, scales=(w / 10, w / 30), weights=(0.6, 0.4), wrap=False)
    for i in range(strips):
        cx, cy = r.uniform(0, w), r.uniform(0, h)
        a = r.uniform(0, np.pi)
        L, T = r.uniform(0.15, 0.4) * w, r.uniform(0.04, 0.09) * w
        dx, dy = x - cx, y - cy
        u = dx * np.cos(a) + dy * np.sin(a)
        v = -dx * np.sin(a) + dy * np.cos(a)
        torn = 3.0 * n * w / 64
        m = (np.abs(u) < L / 2 + torn) & (np.abs(v) < T / 2 + torn)
        lum = np.where(m, lum * (1 + r.uniform(-0.05, 0.05)), lum)
        e = (np.abs(np.abs(v) - T / 2 - torn) < 1.2) & (np.abs(u) < L / 2)
        edges = np.maximum(edges, e.astype(np.float32))
    img = colorize(lum + 0.1 * n, base, n, 0.06)
    edges = ndi.gaussian_filter(edges, 0.8)
    img = img * (1 + 0.12 * edges[..., None])
    if newsprint > 0:
        # ghost of newsprint lines showing through the paint
        lines = ((y % 7) < 1.3) & (rng(seed + 3).random((h, w)) < 0.6)
        blk = ndi.uniform_filter((rng(seed + 4).random((h // 24 + 1, w // 18 + 1)) < 0.55).astype(np.float32), 1)
        blk = np.kron(blk, np.ones((24, 18)))[:h, :w]
        img = img * (1 - newsprint * (lines * blk)[..., None])
    # painted cracks
    cr = stroke_layer(h, w, 6, w / 5, seed + 9, curl=1.6, thickness=0.6)
    img = img * (1 - 0.1 * smoothstep(0.3, 0.9, cr)[..., None])
    if moss is not None and moss_amount > 0:
        mv = smoothstep(1 - moss_amount, 1 - moss_amount + 0.15, np.linspace(1, 0, h)[:, None] + 0.25 * n)
        mtex = felt(h, w, moss, seed + 11, fibre=0.3, fibre_len=w / 30)
        img = img * (1 - mv[..., None]) + mtex * mv[..., None]
    return img


def roof_tiles(h, w, color, seed=0, cols=10, rows=6):
    """Chunky barrel tiles in rows, each tile its own terracotta tone."""
    r = rng(seed)
    y, x = np.mgrid[0:h, 0:w].astype(np.float32)
    cw, rh = w / cols, h / rows
    row = np.floor(y / rh).astype(int)
    off = (row % 2) * 0.5 * cw
    col = np.floor((x + off) / cw).astype(int)
    fu = ((x + off) % cw) / cw
    fv = (y % rh) / rh
    barrel = np.sin(fu * np.pi)
    tone = r.uniform(-1, 1, (rows + 2, cols + 3))[np.clip(row, 0, rows + 1), np.clip(col, 0, cols + 2)]
    n = fbm(h, w, seed + 1, scales=(w / 12, 3), weights=(0.7, 0.3), wrap=False)
    lum = 0.62 + 0.45 * barrel + 0.1 * tone + 0.06 * n
    lum = lum * (0.78 + 0.22 * smoothstep(0, 0.25, fv))     # shadow under the row above
    lum = lum * (1 - 0.4 * smoothstep(0.9, 1.0, fv))         # lip at the bottom of a row
    img = colorize(lum, color, tone, 0.06)
    img = img + 0.05 * tone[..., None] * np.array([0.6, 0.15, -0.2])
    # lichen dots
    lich = (rng(seed + 5).random((h, w)) < 0.00025).astype(np.float32)
    lich = ndi.gaussian_filter(lich, 1.6) * 12
    img = img * (1 - np.clip(lich, 0, 1)[..., None]) + np.clip(lich, 0, 1)[..., None] * hexcol('#c9c27a')
    return img


def straw(h, w, color, seed=0, band=None, band_color='#f0a32a', band_v=(0.0, 0.0)):
    y, x = np.mgrid[0:h, 0:w].astype(np.float32)
    p = w / 18
    wx = np.sin(x / p * np.pi) * np.sign(np.sin(y / p * np.pi * 0.5) + 1e-3)
    wy = np.sin(y / p * np.pi)
    weave = 0.5 + 0.5 * np.where(((x // p + y // p) % 2) == 0, wx, wy)
    n = fbm(h, w, seed, scales=(w / 6, 2), weights=(0.6, 0.4))
    lum = 0.85 + 0.22 * weave + 0.08 * n
    img = colorize(lum, color, n, 0.05)
    f = stroke_layer(h, w, int(h * w / 120), p * 1.5, seed + 2, curl=0.2, thickness=0.5, angle=0, angle_jit=0.1)
    img = img * (1 + 0.1 * f[..., None])
    if band is not None:
        v = 1 - y / h
        m = (v > band_v[0]) & (v < band_v[1])
        bt = felt(h, w, band_color, seed + 3, fibre=0.15)
        img = np.where(m[..., None], bt, img)
    return img


def cotton(h, w, color='#fbf6ee', seed=0):
    m = fbm(h, w, seed, scales=(w / 4, w / 10, 3), weights=(0.5, 0.3, 0.2))
    fib = stroke_layer(h, w, int(h * w / 10), w / 8, seed + 1, curl=2.0, thickness=1.2)
    lum = 0.92 + 0.1 * m + 0.1 * fib
    return colorize(lum, color)


def scutes(h, w, honey='#d79a3c', olive='#7c7a35', seed=0, cols=4.5):
    """Tortoise shell plates: hexagonal scutes, honey centres, olive rims, growth rings."""
    y, x = np.mgrid[0:h, 0:w].astype(np.float32)
    s = w / cols
    pts = []
    for j in range(-1, int(h / (s * 0.87)) + 2):
        for i in range(-1, int(cols) + 3):
            pts.append((j * s * 0.87, i * s + (j % 2) * s / 2))
    pts = np.array(pts, np.float32) + rng(seed).uniform(-0.08, 0.08, (len(pts), 2)) * s
    from scipy.spatial import cKDTree
    d, idx = cKDTree(pts).query(np.stack([y.ravel(), x.ravel()], 1), k=2)
    edge = (d[:, 1] - d[:, 0]).reshape(h, w) / s
    centre = 1 - d[:, 0].reshape(h, w) / (s * 0.6)
    rings = 0.5 + 0.5 * np.sin(edge * 40)
    t = smoothstep(0.02, 0.35, edge)
    c = hexcol(olive)[None, None] * (1 - t[..., None]) + hexcol(honey)[None, None] * t[..., None]
    n = fbm(h, w, seed + 1, scales=(w / 10, 3), weights=(0.6, 0.4))
    img = c * (0.88 + 0.08 * rings[..., None] + 0.12 * np.clip(centre, 0, 1)[..., None] + 0.08 * n[..., None])
    groove = smoothstep(0.05, 0.0, edge)
    img = img * (1 - 0.5 * groove[..., None])
    return img


def poncho(h, w, color='#2f3a78', border='#efe2c2', accent='#d9822b', seed=0, band=(0.0, 0.22)):
    """Indigo felt with a cream geometric border band (diamonds + zigzag) at the hem."""
    img = felt(h, w, color, seed, fibre=0.18, hue_jit=0.03)
    y, x = np.mgrid[0:h, 0:w].astype(np.float32)
    v = 1 - y / h
    b0, b1 = band
    m = (v > b0 + 0.02) & (v < b1)
    bt = felt(h, w, border, seed + 1, fibre=0.12)
    img = np.where(m[..., None], bt, img)
    # pattern inside the band
    bv = (v - b0) / (b1 - b0)
    p = w / 9
    zig = np.abs(((x / p) % 1) - 0.5) * 2
    diamond = (np.abs(((x / p) % 1) - 0.5) * 2 + np.abs(bv - 0.5) * 2.2) < 0.75
    inner = (np.abs(((x / p) % 1) - 0.5) * 2 + np.abs(bv - 0.5) * 2.2) < 0.35
    zz = np.abs(bv - (0.12 + 0.1 * zig)) < 0.05
    zz2 = np.abs(bv - (0.88 - 0.1 * zig)) < 0.05
    pat_ind = m & (diamond & ~inner | zz | zz2)
    pat_acc = m & inner
    img = np.where(pat_ind[..., None], img * 0.0 + felt(h, w, color, seed + 2, fibre=0.12), img)
    img = np.where(pat_acc[..., None], felt(h, w, accent, seed + 3, fibre=0.12), img)
    return img


def leaf_sprite(size, greens, seed=0, n_leaves=9, shape='round', flowers=0):
    """RGBA cluster of cut-paper leaves stacked on each other (for alpha-masked cards)."""
    r = rng(seed)
    S = size
    y, x = np.mgrid[0:S, 0:S].astype(np.float32) / S
    rgba = np.zeros((S, S, 4), np.float32)
    order = sorted(range(n_leaves), key=lambda i: r.random())
    paper_t = paper(S, S, '#ffffff', seed + 50, grain=0.06, fibres=0.05)[..., 0]
    for k in order:
        ang = r.uniform(0, 2 * np.pi)
        dist = r.uniform(0.0, 0.2)
        cx, cy = 0.5 + dist * np.cos(ang), 0.5 + dist * np.sin(ang)
        a = ang + r.uniform(-0.5, 0.5) if dist > 0.05 else r.uniform(0, 2 * np.pi)
        L = r.uniform(0.34, 0.5)
        W = L * (0.66 if shape == 'round' else 0.38)
        dx, dy = x - cx, y - cy
        u = (dx * np.cos(a) + dy * np.sin(a)) / L + 0.5
        v = (-dx * np.sin(a) + dy * np.cos(a)) / W
        # leaf outline: pointed tip, round base
        prof = np.sin(np.clip(u, 0, 1) * np.pi) ** 0.8 * (1 - 0.25 * np.clip(u, 0, 1))
        inside = (np.abs(v) < 0.5 * prof) & (u > 0) & (u < 1)
        edge = inside & (np.abs(v) > 0.5 * prof - 0.022)
        g = hexcol(greens[r.integers(len(greens))]) * r.uniform(0.9, 1.1)
        # folded along the midrib: one half catches light
        fold = np.where(v > 0, 1.08, 0.86)
        vein = np.abs(v) < 0.025
        col = g[None, None] * (fold * (0.92 + 0.12 * paper_t) * (1 - 0.25 * vein))[..., None]
        col = col * (0.95 + 0.12 * u)[..., None]
        # cut-paper edge: a thin light rim (the paper core catching light) inside a darker cut line
        rim = inside & (np.abs(v) > 0.5 * prof - 0.06) & ~edge
        col = np.where(rim[..., None], col * 0.55 + 0.45 * hexcol('#f1edc8')[None, None] * 0.9, col)
        col = np.where(edge[..., None], col * 0.62, col)
        m = inside[..., None]
        # contact shadow of this leaf on what is below
        sh = ndi.shift(inside.astype(np.float32), (2, 2), order=0)
        rgba[..., :3] *= (1 - 0.18 * sh * (rgba[..., 3] > 0))[..., None]
        rgba[..., :3] = np.where(m, col, rgba[..., :3])
        rgba[..., 3] = np.where(inside, 1.0, rgba[..., 3])
    for f in range(flowers):
        cx, cy = r.uniform(0.3, 0.7), r.uniform(0.3, 0.7)
        rr = np.sqrt((x - cx) ** 2 + (y - cy) ** 2)
        th = np.arctan2(y - cy, x - cx)
        petal = rr < 0.07 * (0.6 + 0.4 * np.abs(np.cos(th * 2.5)))
        fc = hexcol(['#f4e9d7', '#f2b8c6', '#f6d25a'][f % 3])
        rgba[..., :3] = np.where(petal[..., None], fc, rgba[..., :3])
        rgba[..., :3] = np.where((rr < 0.022)[..., None], hexcol('#e09a2a'), rgba[..., :3])
        rgba[..., 3] = np.where(petal, 1.0, rgba[..., 3])
    return rgba


def flat(h, w, color, seed=0, var=0.04):
    n = fbm(h, w, seed, scales=(w / 4, 2), weights=(0.6, 0.4))
    return colorize(1 + var * n, color)


def sky(h, w, stops, seed=0, stars=0.0, horizon_glow=None):
    """Vertical gradient (stops: list of (v, hex)) with optional stars; v=0 bottom."""
    v = np.linspace(1, 0, h, dtype=np.float32)
    vs = np.array([s[0] for s in stops], np.float32)
    cs = np.array([hexcol(s[1]) for s in stops], np.float32)
    col = np.stack([np.interp(v, vs, cs[:, i]) for i in range(3)], 1)
    img = np.repeat(col[:, None, :], w, axis=1)
    n = fbm(h, w, seed, scales=(w / 6, w / 20), weights=(0.7, 0.3), wrap=False)
    img = img * (1 + 0.025 * n[..., None])
    if horizon_glow is not None:
        gx, gcol, gstr = horizon_glow
        y, x = np.mgrid[0:h, 0:w].astype(np.float32)
        d = np.sqrt(((x / w - gx) * 1.3) ** 2 + ((1 - y / h) * 2.2) ** 2)
        img = img + gstr * np.exp(-d * 3.0)[..., None] * hexcol(gcol)
    if stars > 0:
        r = rng(seed + 1)
        sm = np.zeros((h, w), np.float32)
        k = int(stars * w * h / 900)
        ys = (r.random(k) ** 1.6) * h * 0.8
        xs = r.random(k) * w
        br = r.random(k) ** 3
        sm[ys.astype(int), xs.astype(int)] = 0.5 + 3 * br
        sm = ndi.gaussian_filter(sm, 0.8) * 4
        img = img + np.clip(sm, 0, 3)[..., None] * hexcol('#fff3d6')
    return img


def to_uint8(img):
    return (np.clip(img, 0, 1) * 255 + 0.5).astype(np.uint8)
