"""Style B texture painter: numpy-only procedural 'hand-painted' textures.

Every texture here is a plain image (sRGB PNG/JPEG) so that the material that uses it is a
plain glTF PBR material. Painting = soft value gradients + many stamped brush strokes with
colour jitter + a few crisp details. Nothing here depends on bpy.

Conventions: images are float32 arrays in [0,1], shape (H, W, 3|4), row 0 = TOP of the image
(PIL convention). Blender UV v=0 is the BOTTOM, so `uv_v = 1 - row/H`.
"""
import os
import numpy as np
from PIL import Image

OUT = os.environ.get("SB_TEX", "/tmp/sunturn-style-b_fluffy/tex")


def hexc(h):
    h = h.lstrip('#')
    return np.array([int(h[i:i + 2], 16) / 255.0 for i in (0, 2, 4)], np.float32)


def save(img, name, quality=92):
    os.makedirs(OUT, exist_ok=True)
    a = np.clip(img, 0, 1)
    arr = (a * 255 + 0.5).astype(np.uint8)
    path = os.path.join(OUT, name)
    mode = 'RGBA' if arr.shape[2] == 4 else 'RGB'
    im = Image.fromarray(arr, mode)
    if path.endswith('.jpg'):
        im.save(path, quality=quality)
    else:
        im.save(path)
    return path


# --------------------------------------------------------------------------------------------
# noise helpers
# --------------------------------------------------------------------------------------------

def value_noise(h, w, cells, rng, octaves=4, persistence=0.5):
    """Smooth tileable-ish value noise in [0,1]."""
    out = np.zeros((h, w), np.float32)
    amp, tot = 1.0, 0.0
    c = cells
    for _ in range(octaves):
        g = rng.random((c + 1, c + 1)).astype(np.float32)
        g[-1, :] = g[0, :]
        g[:, -1] = g[:, 0]
        ys = np.linspace(0, c, h, endpoint=False)
        xs = np.linspace(0, c, w, endpoint=False)
        y0 = ys.astype(int); x0 = xs.astype(int)
        fy = ys - y0; fx = xs - x0
        fy = fy * fy * (3 - 2 * fy); fx = fx * fx * (3 - 2 * fx)
        a = g[y0][:, x0]; b = g[y0][:, x0 + 1]
        cc = g[y0 + 1][:, x0]; d = g[y0 + 1][:, x0 + 1]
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


# --------------------------------------------------------------------------------------------
# the brush
# --------------------------------------------------------------------------------------------

def stroke(img, cx, cy, ang, length, width, color, opacity=0.8, soft=0.35, alpha_img=None,
           wrap=False):
    """Stamp one tapered elliptical brush stroke (in place). color: RGB array.
    If alpha_img is given the stroke is also painted into it (coverage)."""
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
    dx = xs - cx; dy = ys - cy
    ca, sa = np.cos(ang), np.sin(ang)
    u = (dx * ca + dy * sa) / (length * 0.5)
    v = (-dx * sa + dy * ca) / (width * 0.5)
    # taper: narrower at the stroke end (u>0)
    v = v / np.clip(1.0 - 0.45 * (u + 1) * 0.5, 0.3, 1)
    d = u * u + v * v
    m = np.clip((1.0 - d) / max(soft, 1e-3), 0, 1) * opacity
    # bristle texture along the stroke
    m *= 0.82 + 0.18 * np.sin(v * 7.0 + cx * 0.37)
    if wrap:
        yi = (ys.astype(int)) % H; xi = (xs.astype(int)) % W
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
    """Mostly-value jitter with a small warm/cool temperature shift (no rainbow noise)."""
    c = np.asarray(c, np.float32)
    v = 1 + rng.normal(0, amt)
    t = rng.normal(0, hue * 0.5)
    return np.clip(c * v + t * np.array([1.0, 0.25, -0.8], np.float32) * c.mean(), 0, 1)


def paint_strokes(img, rng, n, palette, length=(10, 30), width=(4, 9), ang=None, opacity=(0.3, 0.7),
                  mask=None, wrap=True, ang_jit=0.35):
    """Scatter n strokes. palette: list of RGB arrays or a callable(x,y)->RGB."""
    H, W = img.shape[:2]
    for _ in range(n):
        x = rng.random() * W; y = rng.random() * H
        if mask is not None and mask[int(y) % H, int(x) % W] < 0.5:
            continue
        base = palette(x, y) if callable(palette) else palette[rng.integers(len(palette))]
        a = (rng.random() * np.pi) if ang is None else (ang + rng.normal(0, ang_jit))
        stroke(img, x, y, a, rng.uniform(*length), rng.uniform(*width), jitter(base, rng),
               rng.uniform(*opacity), wrap=wrap)


def vgrad(h, w, top, bottom, gamma=1.0):
    t = (np.linspace(0, 1, h, dtype=np.float32) ** gamma)[:, None, None]
    return np.broadcast_to(top * (1 - t) + bottom * t, (h, w, 3)).copy()


# --------------------------------------------------------------------------------------------
# surface paints (each returns an RGB array; region covers a whole object face set)
# --------------------------------------------------------------------------------------------

def paint_stone_wall(size=512, seed=1, light='#d9c2a0', mid='#b39a7c', dark='#7d6a5e',
                     mortar='#8f7f74', rows=9, top_light=1.08, base_dark=0.72):
    """Chunky irregular stone courses with painted mortar, value gradient top->base and
    contact dirt at the bottom."""
    rng = np.random.default_rng(seed)
    L, M, D, MO = hexc(light), hexc(mid), hexc(dark), hexc(mortar)
    img = np.empty((size, size, 3), np.float32); img[:] = MO
    paint_strokes(img, rng, 900, [MO, MO * 0.9, D * 1.05], (8, 20), (3, 6))
    row_h = size / rows
    y = 0.0
    edge = np.zeros((size, size), np.float32)
    while y < size:
        h = row_h * rng.uniform(0.8, 1.2)
        x = -rng.uniform(0, 40)
        while x < size:
            w = row_h * rng.uniform(1.1, 2.3)
            cx, cy = x + w / 2, y + h / 2
            base = [L, M, M * 1.04, L * 0.95, D * 1.25][rng.integers(5)]
            base = jitter(base, rng, 0.05, 0.04)
            ys, xs = np.mgrid[0:size, 0:size]
            # rounded rectangle via superellipse; only compute in a window
            ya, yb = max(int(y) - 2, 0), min(int(y + h) + 3, size)
            xa, xb = max(int(x) - 2, 0), min(int(x + w) + 3, size)
            if ya < yb and xa < xb:
                yy, xx = np.mgrid[ya:yb, xa:xb].astype(np.float32)
                nx = (xx - cx) / (w / 2 - 2.5); ny = (yy - cy) / (h / 2 - 2.5)
                wob = 1 + 0.08 * np.sin(xx * 0.21 + seed + cy) + 0.08 * np.cos(yy * 0.17 + cx)
                d = (np.abs(nx) ** 3.2 + np.abs(ny) ** 3.2) * wob
                inside = np.clip((1 - d) * 6, 0, 1)
                # per stone: lit top-left, shaded bottom-right (chunky painted bevel)
                shade = 1 + 0.16 * (-ny) * 0.8 + 0.05 * (-nx) - 0.10 * np.clip(d - 0.55, 0, 1) * 2
                col = base[None, None, :] * shade[..., None]
                sub = img[ya:yb, xa:xb]
                sub += (col - sub) * inside[..., None]
                edge[ya:yb, xa:xb] = np.maximum(edge[ya:yb, xa:xb], inside)
            x += w + rng.uniform(2, 5)
        y += h + rng.uniform(1.5, 4)
    # brush texture over the stones
    paint_strokes(img, rng, 2200, lambda x, y: img[int(y) % size, int(x) % size].copy(),
                  (6, 16), (2.5, 5), opacity=(0.4, 0.8), wrap=True)
    paint_strokes(img, rng, 500, [L * 1.08, M * 1.05], (5, 12), (2, 3.5), ang=0.0,
                  opacity=(0.25, 0.5))
    # cracks
    for _ in range(14):
        x, y = rng.random() * size, rng.random() * size
        a = rng.random() * np.pi
        for k in range(int(rng.integers(4, 9))):
            stroke(img, x, y, a, 7, 1.3, D * 0.6, 0.7, wrap=True)
            x += np.cos(a) * 5; y += np.sin(a) * 5; a += rng.normal(0, 0.5)
    # value gradient (light top, darker & warmer-dirty base)
    t = np.linspace(0, 1, size, dtype=np.float32)[:, None, None]
    g = top_light * (1 - t) + base_dark * t
    img *= g
    dirt = np.clip((t - 0.82) / 0.18, 0, 1)
    img = img * (1 - 0.35 * dirt) + hexc('#5a4636') * 0.35 * dirt
    return img


def paint_plaster(size=512, seed=2, base='#e8d6b8', shade='#c9b190'):
    rng = np.random.default_rng(seed)
    B, S = hexc(base), hexc(shade)
    n = value_noise(size, size, 4, rng)[..., None]
    img = B * (1 - 0.5 * n) + S * 0.5 * n
    paint_strokes(img, rng, 2500, [B, S, B * 1.04], (12, 34), (5, 11), opacity=(0.2, 0.5))
    t = np.linspace(0, 1, size, dtype=np.float32)[:, None, None]
    img *= 1.06 * (1 - t) + 0.78 * t
    return img


def paint_roof_tiles(size=512, seed=3, rows=11, cols=9):
    """Terracotta barrel tiles in rows. v down the slope (row 0 = ridge)."""
    rng = np.random.default_rng(seed)
    T1, T2, T3 = hexc('#c8643c'), hexc('#b0502e'), hexc('#d9834f')
    DK = hexc('#6e2f26')
    img = np.empty((size, size, 3), np.float32); img[:] = DK
    rh = size / rows; cw = size / cols
    for r in range(rows + 1):
        off = (r % 2) * cw * 0.5
        for c in range(-1, cols + 1):
            cx = c * cw + off + cw / 2
            y0 = r * rh - rh * 0.15
            base = jitter([T1, T2, T3, T1][rng.integers(4)], rng, 0.05, 0.04)
            ya, yb = max(int(y0), 0), min(int(y0 + rh * 1.15), size)
            xa, xb = max(int(cx - cw / 2), 0), min(int(cx + cw / 2), size)
            if ya >= yb or xa >= xb:
                continue
            yy, xx = np.mgrid[ya:yb, xa:xb].astype(np.float32)
            nx = (xx - cx) / (cw / 2)
            ny = (yy - y0) / (rh * 1.15)
            # barrel profile shading: lit left crest, dark gutters
            prof = np.cos(np.clip(nx, -1, 1) * np.pi / 2)
            shade = 0.55 + 0.55 * prof + 0.12 * (-nx)
            shade *= 1.0 - 0.25 * ny  # lower end slightly darker? no: overlap shadow at top
            shade *= np.where(ny < 0.12, 0.75 + ny * 2, 1.0)
            inside = (np.abs(nx) < 0.96).astype(np.float32)
            col = base[None, None, :] * shade[..., None]
            sub = img[ya:yb, xa:xb]
            sub += (col - sub) * inside[..., None]
    paint_strokes(img, rng, 2600, lambda x, y: img[int(y) % size, int(x) % size].copy(),
                  (6, 14), (2.5, 5), opacity=(0.4, 0.8), ang=np.pi / 2, ang_jit=0.25)
    # lichen / weathering
    paint_strokes(img, rng, 120, [hexc('#a8a070'), hexc('#cfc08a')], (3, 8), (2, 5),
                  opacity=(0.3, 0.6))
    t = np.linspace(0, 1, size, dtype=np.float32)[:, None, None]
    img *= 1.05 - 0.15 * t
    return img


def paint_wood(size=512, seed=4, base='#8a5a3a', light='#b07a4e', dark='#5a3826', planks=5,
               vertical=True):
    rng = np.random.default_rng(seed)
    B, Lc, Dk = hexc(base), hexc(light), hexc(dark)
    img = np.empty((size, size, 3), np.float32)
    pw = size / planks
    for p in range(planks):
        c = jitter([B, Lc * 0.92, B * 1.08][p % 3], rng, 0.06, 0.03)
        img[:, int(p * pw):int((p + 1) * pw)] = c
    ang = np.pi / 2 if vertical else 0.0
    paint_strokes(img, rng, 2600, lambda x, y: img[int(y) % size, int(x) % size] *
                  rng.uniform(0.85, 1.15), (20, 60), (2, 4), ang=ang, ang_jit=0.04,
                  opacity=(0.4, 0.8))
    # plank gaps
    for p in range(1, planks):
        x = int(p * pw)
        img[:, max(x - 2, 0):x + 2] = Dk * 0.8
        img[:, x + 2:x + 4] *= 1.12
    # knots
    for _ in range(planks * 2):
        x, y = rng.random() * size, rng.random() * size
        stroke(img, x, y, ang, 10, 7, Dk, 0.8)
        stroke(img, x - 1, y - 1, ang, 5, 3, Dk * 0.7, 0.9)
    t = np.linspace(0, 1, size, dtype=np.float32)[:, None, None]
    img *= 1.08 - 0.25 * t
    return img


def paint_bark(size=512, seed=5, base='#6b5040', light='#9a7a5e', dark='#3e2e2a', moss='#7a8a3e'):
    rng = np.random.default_rng(seed)
    B, Lc, Dk, Mo = hexc(base), hexc(light), hexc(dark), hexc(moss)
    img = np.empty((size, size, 3), np.float32); img[:] = B
    paint_strokes(img, rng, 3500, [B, Lc, B * 0.9, Dk * 1.2], (20, 55), (3, 7),
                  ang=np.pi / 2, ang_jit=0.12, opacity=(0.4, 0.85))
    paint_strokes(img, rng, 700, [Dk], (18, 40), (1.5, 2.5), ang=np.pi / 2, ang_jit=0.15,
                  opacity=(0.6, 0.9))
    # light catching ridges on the left of each furrow
    paint_strokes(img, rng, 600, [Lc * 1.15], (10, 30), (1.5, 2.5), ang=np.pi / 2,
                  ang_jit=0.1, opacity=(0.3, 0.6))
    # moss patches at the base region (bottom quarter of v)
    n = value_noise(size, size, 6, rng)
    t = np.linspace(0, 1, size, dtype=np.float32)[:, None]
    mm = np.clip((n - 0.55) * 4 + (t - 0.75) * 3, 0, 1)
    img = img * (1 - 0.8 * mm[..., None]) + Mo * 0.8 * mm[..., None]
    return img


def paint_rock(size=512, seed=6, light='#e3c4a4', mid='#c9a585', shade='#9d7f7a', strata=True,
               cap=None):
    """Soft peachy tuff with horizontal strata bands (fairy chimneys, boulders)."""
    rng = np.random.default_rng(seed)
    Lc, M, S = hexc(light), hexc(mid), hexc(shade)
    n = value_noise(size, size, 3, rng)
    img = (M * (1 - n[..., None]) + Lc * n[..., None]).astype(np.float32)
    if strata:
        t = np.linspace(0, 1, size, dtype=np.float32)
        bands = 0.5 + 0.5 * np.sin(t * 38 + 3 * np.sin(t * 7))
        wob = value_noise(size, size, 8, rng) * 0.3
        b = np.clip(bands[:, None] + wob - 0.15, 0, 1)
        img = img * (0.76 + 0.34 * b[..., None])
    paint_strokes(img, rng, 3000, lambda x, y: img[int(y) % size, int(x) % size].copy() *
                  rng.uniform(0.92, 1.08), (14, 34), (4, 9), ang=0.0, ang_jit=0.25,
                  opacity=(0.4, 0.8))
    # vertical erosion runnels
    paint_strokes(img, rng, 260, [S * 0.95], (20, 60), (2, 3), ang=np.pi / 2, ang_jit=0.08,
                  opacity=(0.3, 0.6))
    paint_strokes(img, rng, 260, [Lc * 1.08], (16, 40), (2, 3), ang=np.pi / 2, ang_jit=0.08,
                  opacity=(0.3, 0.6))
    t = np.linspace(0, 1, size, dtype=np.float32)[:, None, None]
    img *= 1.06 - 0.22 * t ** 1.5
    if cap is not None:
        C = hexc(cap)
        k = np.clip((0.2 - t) / 0.06, 0, 1)
        img = img * (1 - k) + (C * (0.9 + 0.2 * n[..., None])) * k
    return img


def paint_swatches(cells, grid=4, size=512, seed=7):
    """A grid of small painted swatches. cells: list of (hex_base, hex_alt or None).
    Returns image; swatch i occupies cell (i % grid, i // grid)."""
    rng = np.random.default_rng(seed)
    img = np.zeros((size, size, 3), np.float32)
    cs = size // grid
    for i, spec in enumerate(cells):
        base = hexc(spec[0]); alt = hexc(spec[1]) if spec[1] else base * 0.85
        cx, cy = (i % grid) * cs, (i // grid) * cs
        sub = vgrad(cs, cs, base * 1.06, base * 0.88)
        paint_strokes(sub, rng, int(cs * cs / 60), [base, alt, base * 1.08], (cs * 0.08, cs * 0.25),
                      (cs * 0.03, cs * 0.07), opacity=(0.25, 0.6), wrap=True)
        img[cy:cy + cs, cx:cx + cs] = sub
    return img


# --------------------------------------------------------------------------------------------
# alpha cards (RGBA)
# --------------------------------------------------------------------------------------------

def leaf_cluster(size, rng, tint_lo, tint_hi, light_dir=(-0.5, -0.8), n_leaves=110,
                 leaf_len=(0.12, 0.2), shape='round', blob=0.36):
    """A ragged clump of painted leaves on transparent. Leaves are drawn back-to-front:
    darker inner leaves first, lit leaves on top. Light comes from light_dir (image coords)."""
    img = np.zeros((size, size, 3), np.float32)
    alpha = np.zeros((size, size), np.float32)
    lx, ly = light_dir
    c = size / 2
    pts = []
    for i in range(n_leaves):
        r = blob * size * np.sqrt(rng.random()) * 0.95
        a = rng.random() * 2 * np.pi
        x = c + r * np.cos(a); y = c + r * np.sin(a) * 0.9
        pts.append((x, y))
    # sort by how "lit" a position is (darker first)
    pts.sort(key=lambda p: (p[0] - c) * lx + (p[1] - c) * ly)
    for k, (x, y) in enumerate(pts):
        f = k / max(len(pts) - 1, 1)
        col = tint_lo * (1 - f) + tint_hi * f
        col = jitter(col, rng, 0.07, 0.05)
        L = size * rng.uniform(*leaf_len)
        ang = np.arctan2(y - c, x - c) + rng.normal(0, 0.6)
        if shape == 'round':
            W = L * rng.uniform(0.55, 0.75)
        else:
            W = L * rng.uniform(0.28, 0.4)
        stroke(img, x, y, ang, L, W, col, 1.0, soft=0.12, alpha_img=alpha)
        # lit edge sliver
        stroke(img, x + lx * W * 0.18, y + ly * W * 0.18, ang, L * 0.7, W * 0.35,
               np.clip(col * 1.22, 0, 1), 0.55, soft=0.3)
        # vein
        stroke(img, x, y, ang, L * 0.75, max(W * 0.08, 1.0), col * 0.72, 0.5, soft=0.5)
    alpha = np.clip(alpha * 1.4, 0, 1)
    alpha = (alpha > 0.5).astype(np.float32)
    # dilate colour into transparent area so mip/bilinear edges don't go black
    img = bleed(img, alpha)
    return np.concatenate([img, alpha[..., None]], -1)


def bleed(img, alpha, iters=6):
    from scipy.ndimage import grey_dilation, gaussian_filter
    m = alpha > 0.5
    out = img.copy()
    acc = gaussian_filter(img * m[..., None], [6, 6, 0])
    w = gaussian_filter(m.astype(np.float32), 6)[..., None]
    fill = acc / np.maximum(w, 1e-4)
    out[~m] = fill[~m]
    return out


def leaf_atlas(seed=11, cell=256, palette=None, shape='round', n_leaves=95):
    """4x4 atlas: columns = clump shape variants, rows = tint level (0 = deep cool shadow,
    3 = warm sunlit top). Returns RGBA (1024x1024 for cell=256)."""
    rng = np.random.default_rng(seed)
    if palette is None:
        palette = [('#24413f', '#3b5e46'),   # deep cool shadow (teal-green)
                   ('#36603f', '#55803f'),   # shadow
                   ('#5b8a3c', '#86a845'),   # mid
                   ('#8fae48', '#d2cf6a')]   # sunlit (warm yellow-green)
    img = np.zeros((cell * 4, cell * 4, 4), np.float32)
    for row in range(4):
        lo, hi = hexc(palette[row][0]), hexc(palette[row][1])
        for col in range(4):
            cl = leaf_cluster(cell, rng, lo, hi, n_leaves=n_leaves + col * 10, shape=shape,
                              blob=0.33 + 0.02 * col)
            # rows from the TOP of the image; atlas row r sits at image rows r*cell
            img[row * cell:(row + 1) * cell, col * cell:(col + 1) * cell] = cl
    return img


def grass_card(size=256, seed=21, cols=('#4f7a34', '#8aa646', '#c4c069'), n=34, flowers=None):
    """Tuft of tapered grass blades from the bottom centre; optional flower heads."""
    rng = np.random.default_rng(seed)
    img = np.zeros((size, size, 3), np.float32)
    alpha = np.zeros((size, size), np.float32)
    C = [hexc(c) for c in cols]
    for i in range(n):
        x0 = size / 2 + rng.normal(0, size * 0.12)
        h = size * rng.uniform(0.45, 0.95)
        lean = rng.normal(0, 0.35)
        steps = 14
        for s in range(steps):
            t = s / steps
            x = x0 + lean * h * t * t
            y = size - 2 - h * t
            w = size * 0.035 * (1 - t) + 1.2
            col = C[0] * (1 - t) + C[1 + (i % 2)] * t
            stroke(img, x, y, np.pi / 2 + lean * t, h / steps * 2.2, w, jitter(col, rng, 0.04), 1.0,
                   soft=0.15, alpha_img=alpha)
    if flowers:
        for k in range(rng.integers(3, 6)):
            x = size / 2 + rng.normal(0, size * 0.16)
            y = size * rng.uniform(0.08, 0.35)
            fc = hexc(flowers[rng.integers(len(flowers))])
            for p in range(5):
                a = p * 2 * np.pi / 5 + rng.random()
                stroke(img, x + np.cos(a) * size * 0.022, y + np.sin(a) * size * 0.022, a,
                       size * 0.05, size * 0.032, jitter(fc, rng, 0.05), 1.0, soft=0.2,
                       alpha_img=alpha)
            stroke(img, x, y, 0, size * 0.025, size * 0.025, hexc('#e8b030'), 1.0, soft=0.2,
                   alpha_img=alpha)
    alpha = (alpha > 0.5).astype(np.float32)
    img = bleed(img, alpha)
    return np.concatenate([img, alpha[..., None]], -1)


def cloud_card(w=512, h=256, seed=31, lit='#fff4e4', shade='#b8aac8'):
    """Fluffy cumulus: overlapping round puffs along a hump profile; each puff lit at its top,
    cool towards the flat base. Painted, not simulated."""
    rng = np.random.default_rng(seed)
    img = np.zeros((h, w, 3), np.float32)
    alpha = np.zeros((h, w), np.float32)
    Lc, S = hexc(lit), hexc(shade)
    ys, xs = np.mgrid[0:h, 0:w].astype(np.float32)
    base_y = h * 0.78
    puffs = []
    n = int(rng.integers(9, 14))
    for i in range(n):
        fx = 0.14 + 0.72 * (i + rng.random() * 0.6) / n
        hump = 1 - (2 * (fx - 0.5)) ** 2
        r = h * (0.12 + 0.22 * hump * rng.uniform(0.7, 1.1))
        cy = base_y - r * rng.uniform(0.5, 0.95) - h * 0.12 * hump * rng.random()
        puffs.append((fx * w, cy, r))
    for _ in range(8):  # small bumps on the big puffs
        x, y, r = puffs[rng.integers(len(puffs))]
        a = rng.uniform(-2.6, -0.5)
        puffs.append((x + np.cos(a) * r * 0.8, y + np.sin(a) * r * 0.75, r * rng.uniform(0.35, 0.55)))
    puffs.sort(key=lambda p: p[1] + p[2])  # higher puffs painted first? no: lower last
    puffs = puffs[::-1]
    for x, y, r in puffs:
        d = np.sqrt((xs - x) ** 2 + (ys - y) ** 2) / r
        m = np.clip((1 - d) * 8, 0, 1) * (ys < base_y + 2)
        # top-lit sphere-ish shading, lavender core shadow
        ny = (ys - y) / r; nx = (xs - x) / r
        lit_amt = np.clip(0.55 - 0.6 * ny - 0.2 * nx, 0, 1)
        yy = np.clip((ys - h * 0.2) / (base_y - h * 0.2), 0, 1)
        col = (S[None, None] * (1 - lit_amt[..., None]) + Lc[None, None] * lit_amt[..., None])
        col = col * (1 - 0.25 * yy[..., None]) + S * 0.25 * yy[..., None]
        img += (col - img) * m[..., None]
        alpha = np.maximum(alpha, m)
    paint_strokes(img, rng, 700, lambda x, y: img[int(y) % h, int(x) % w].copy(), (8, 18), (4, 8),
                  opacity=(0.3, 0.6), wrap=True)
    img = bleed(img, (alpha > 0.5).astype(np.float32))
    return np.concatenate([img, alpha[..., None]], -1)


def soft_card(size=256, color='#ffffff', falloff=2.0, hstretch=1.0):
    """Radial soft sprite (glow / mist)."""
    ys, xs = np.mgrid[0:size, 0:size].astype(np.float32)
    d = np.sqrt(((xs - size / 2) / (size / 2)) ** 2 * hstretch + ((ys - size / 2) / (size / 2)) ** 2)
    a = np.clip(1 - d, 0, 1) ** falloff
    img = np.broadcast_to(hexc(color), (size, size, 3)).copy()
    return np.concatenate([img, a[..., None]], -1)


def mist_card(w=1024, h=128, seed=41):
    rng = np.random.default_rng(seed)
    n = value_noise(h, w, 6, rng, 4)
    t = np.linspace(-1, 1, h, dtype=np.float32)[:, None]
    a = np.clip(1 - np.abs(t) ** 1.6, 0, 1) * (0.45 + 0.75 * n)
    xs = np.linspace(-1, 1, w, dtype=np.float32)[None, :]
    a *= np.clip((1 - np.abs(xs) ** 6), 0, 1)
    img = np.ones((h, w, 3), np.float32)
    return np.concatenate([img, np.clip(a, 0, 1)[..., None]], -1)


# --------------------------------------------------------------------------------------------
# ground
# --------------------------------------------------------------------------------------------

def paint_ground(W=3072, H=1536, extent=((-15, 15), (-8, 7)), path_y=0.0, path_w=1.7, seed=51):
    """Top-down painted ground in world XY: packed-earth path with cobbles through grassy
    verges. Row 0 = max Y (far)."""
    rng = np.random.default_rng(seed)
    (x0, x1), (y0, y1) = extent
    xs = np.linspace(x0, x1, W, dtype=np.float32)[None, :]
    ys = np.linspace(y1, y0, H, dtype=np.float32)[:, None]
    ppm = W / (x1 - x0)
    n1 = value_noise(H, W, 10, rng, 4)
    n2 = value_noise(H, W, 40, rng, 3)
    wob = (np.sin(xs * 0.45) * 0.25 + np.sin(xs * 1.3 + 1) * 0.1 + (n1 - 0.5) * 0.5)
    dpath = np.abs(ys - path_y - wob)
    path = np.clip((path_w * 0.5 - dpath) / 0.25 + 0.5 * (n2 - 0.5) * 2, 0, 1)
    G1, G2, G3 = hexc('#5d7a30'), hexc('#7e943c'), hexc('#a2a64e')
    E1, E2 = hexc('#c9a47c'), hexc('#dfc095')
    big = value_noise(H, W, 4, rng, 2)[..., None]
    grass = G1 * (1 - n1[..., None]) + G2 * n1[..., None]
    grass = grass * (0.78 + 0.4 * big) + hexc('#6a5a8a') * 0.06 * (1 - big)
    earth = E1 * (1 - n2[..., None]) + E2 * n2[..., None]
    img = (grass * (1 - path[..., None]) + earth * path[..., None]).astype(np.float32)
    # dry edge between path and grass
    edge = np.clip(1 - np.abs(path - 0.5) * 2.2, 0, 1)
    img = img * (1 - 0.5 * edge[..., None]) + hexc('#a39a5a') * 0.5 * edge[..., None]
    pm = path
    # grass strokes (verges) - short, mostly pointing "up the screen"
    def gcol(x, y):
        return [G1 * 0.9, G2, G3, G1 * 1.1, hexc('#5e7d3a')][rng.integers(5)]
    for _ in range(int(W * H / 140)):
        x = rng.random() * W; y = rng.random() * H
        if pm[int(y), int(x)] > 0.4:
            continue
        stroke(img, x, y, np.pi / 2 + rng.normal(0, 0.5), rng.uniform(8, 20), rng.uniform(3, 6),
               jitter(gcol(x, y), rng), rng.uniform(0.4, 0.8))
    # earth strokes along the path
    for _ in range(int(W * H / 260)):
        x = rng.random() * W; y = rng.random() * H
        if pm[int(y), int(x)] < 0.5:
            continue
        stroke(img, x, y, rng.normal(0, 0.3), rng.uniform(10, 26), rng.uniform(4, 8),
               jitter([E1, E2, E2 * 1.05, E1 * 0.9][rng.integers(4)], rng), rng.uniform(0.3, 0.6))
    # cobbles: rounded painted stones, more in the middle of the path
    for _ in range(int(W * H / 2600)):
        x = rng.random() * W; y = rng.random() * H
        if pm[int(y), int(x)] < 0.8 or rng.random() < 0.35:
            continue
        r = ppm * rng.uniform(0.07, 0.14)
        c = jitter([hexc('#c8b49a'), hexc('#b7a28e'), hexc('#d6c0a0'), hexc('#a89484')][rng.integers(4)], rng)
        stroke(img, x + r * 0.15, y + r * 0.2, rng.random() * np.pi, r * 2.1, r * 1.7, hexc('#6e5a4a'), 0.6, soft=0.4)
        stroke(img, x, y, rng.random() * np.pi, r * 2, r * 1.6, c, 1.0, soft=0.15)
        stroke(img, x - r * 0.25, y - r * 0.3, 0.2, r * 1.0, r * 0.6, np.clip(c * 1.15, 0, 1), 0.6, soft=0.4)
    # wheel ruts / darker tracks
    for yy in (path_y - 0.35, path_y + 0.35):
        for _ in range(500):
            xw = rng.uniform(x0, x1)
            wy = yy + np.sin(xw * 0.45) * 0.25 + np.sin(xw * 1.3 + 1) * 0.1
            px = (xw - x0) * ppm; py = (y1 - wy) * ppm
            stroke(img, px, py, rng.normal(0, 0.1), rng.uniform(20, 40), rng.uniform(5, 9),
                   hexc('#9c7a5c'), rng.uniform(0.15, 0.3))
    # small flowers dots in verges
    for _ in range(int(W * H / 9000)):
        x = rng.random() * W; y = rng.random() * H
        if pm[int(y), int(x)] > 0.2:
            continue
        c = hexc(['#f3e9d2', '#f2c14e', '#e98a3a', '#b9a3d6', '#f0a0a8'][rng.integers(5)])
        stroke(img, x, y, 0, 5, 5, c, 0.9, soft=0.3)
    return img, (x0, x1, y0, y1)


def paint_poncho(W=1024, H=512, seed=61):
    """Indigo poncho with cream geometric (diamond/zigzag) border near the hem.
    u = around the body, v = 0 at hem (image bottom) .. 1 at neck (image top)."""
    rng = np.random.default_rng(seed)
    IND, IND2, CR, MAR = hexc('#2f3f86'), hexc('#3c4f9c'), hexc('#efe2c4'), hexc('#e8a33a')
    img = vgrad(H, W, IND2 * 1.05, IND * 0.85)
    paint_strokes(img, rng, 2500, [IND, IND2, IND * 0.9], (16, 40), (5, 10), ang=np.pi / 2,
                  ang_jit=0.2, opacity=(0.25, 0.55))
    # border band: rows from H*0.72 .. H*0.93 (image rows; bottom = hem)
    b0, b1 = int(H * 0.70), int(H * 0.92)
    img[b0:b1] = CR
    paint_strokes(img[b0:b1], rng, 500, [CR, CR * 0.95], (10, 22), (3, 6), ang=0.0,
                  opacity=(0.3, 0.5))
    # diamonds in the band
    bh = b1 - b0
    n = 16
    for i in range(n):
        cx = (i + 0.5) * W / n
        cy = b0 + bh / 2
        ys, xs = np.mgrid[b0:b1, int(cx - W / n / 2):int(cx + W / n / 2)].astype(np.float32)
        d = np.abs(xs - cx) / (W / n * 0.42) + np.abs(ys - cy) / (bh * 0.42)
        m = (d < 1).astype(np.float32)
        m2 = (d < 0.5).astype(np.float32)
        sub = img[b0:b1, int(cx - W / n / 2):int(cx + W / n / 2)]
        col = IND if i % 2 == 0 else hexc('#b8442e')
        sub[:] = sub * (1 - m[..., None]) + col * m[..., None]
        sub[:] = sub * (1 - m2[..., None]) + MAR * m2[..., None]
    # thin stripes either side + fringe zone
    img[b0 - 8:b0 - 3] = MAR
    img[b1 + 3:b1 + 8] = MAR
    img[b1 + 8:] = IND * 0.8
    paint_strokes(img[b1 + 8:], rng, 400, [CR * 0.9, IND * 0.8], (8, 14), (2, 3), ang=np.pi / 2,
                  ang_jit=0.05, opacity=(0.5, 0.9))
    return img


def paint_shell(W=512, H=512, seed=71):
    """Tortoise carapace in spherical-ish UV (u around, v from rim (bottom) to top)."""
    rng = np.random.default_rng(seed)
    HON, OLV, DK, RIM = hexc('#d29a46'), hexc('#8d8a3c'), hexc('#5a4426'), hexc('#7a5a30')
    img = np.empty((H, W, 3), np.float32); img[:] = DK
    # top central scutes (rows near image top), ring of 6 around, rim ring of 12
    rings = [(0.0, 0.25, 1), (0.25, 0.62, 6), (0.62, 0.86, 12)]
    for (v0, v1, n) in rings:
        for i in range(n):
            u0 = i / n; u1 = (i + 1) / n
            ya, yb = int(v0 * H), int(v1 * H)
            xa, xb = int(u0 * W), int(u1 * W)
            yy, xx = np.mgrid[ya:yb, xa:xb].astype(np.float32)
            cu = (xx - (xa + xb) / 2) / ((xb - xa) / 2)
            cv = (yy - (ya + yb) / 2) / ((yb - ya) / 2)
            d = np.maximum(np.abs(cu) ** 1.6 + 0 * cv, np.abs(cv) ** 1.6)
            d = np.abs(cu) ** 2.5 + np.abs(cv) ** 2.5 if n > 1 else np.abs(cv) ** 2.5 + 0 * cu
            base = jitter(HON if (i + int(v0 * 10)) % 2 == 0 else OLV * 1.15, rng, 0.06, 0.03)
            # concentric growth rings
            ringv = 0.9 + 0.1 * np.cos(d * 14)
            m = np.clip((0.92 - d) * 10, 0, 1)
            col = base * (1.12 - 0.35 * d)[..., None] * ringv[..., None]
            sub = img[ya:yb, xa:xb]
            sub += (col - sub) * m[..., None]
    paint_strokes(img, rng, 1400, lambda x, y: img[int(y) % H, int(x) % W].copy(), (6, 16),
                  (2, 4), opacity=(0.3, 0.7))
    img[int(0.88 * H):] = RIM
    return img


if __name__ == '__main__':
    import time
    t = time.time()
    save(paint_stone_wall(), 'test_stone.png')
    save(leaf_atlas(), 'test_leaves.png')
    save(paint_roof_tiles(), 'test_roof.png')
    save(cloud_card(), 'test_cloud.png')
    save(grass_card(flowers=['#f2c14e', '#f3e9d2']), 'test_grass.png')
    save(paint_poncho(), 'test_poncho.png')
    save(paint_shell(), 'test_shell.png')
    print('done', time.time() - t)
