"""Sheets: layer breakdown, thumbnail-and-values, parallax strip, and the principle measures."""
import math

import numpy as np
from PIL import Image, ImageDraw, ImageFont
from scipy import ndimage

from . import oklab
from .compose import to_srgb8, LUM

BG = (24, 24, 26)
INK = (200, 198, 190)


def _font(size=14):
    for p in ('/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf', '/usr/share/fonts/dejavu/DejaVuSans.ttf'):
        try:
            return ImageFont.truetype(p, size)
        except Exception:
            pass
    return ImageFont.load_default()


def checker(h, w, s=12):
    yy, xx = np.mgrid[0:h, 0:w]
    c = ((yy // s + xx // s) % 2).astype(float)
    return (0.10 + 0.05 * c)[..., None] * np.ones(3)


def breakdown(layers, final, path, cols=3, cell_w=480, title=''):
    """Each layer alone (on a dark checker, with its alpha), then the composite."""
    items = [(lid, rgba) for lid, rgba in layers] + [('composite', None)]
    h0, w0 = final.shape[:2]
    cw = cell_w
    ch = int(round(cw * h0 / w0))
    rows = int(math.ceil(len(items) / cols))
    pad, lab = 10, 22
    W = cols * cw + (cols + 1) * pad
    H = rows * (ch + lab) + (rows + 1) * pad + 30
    sheet = Image.new('RGB', (W, H), BG)
    d = ImageDraw.Draw(sheet)
    d.text((pad, 8), title, fill=INK, font=_font(15))
    for i, (lid, rgba) in enumerate(items):
        r, c = divmod(i, cols)
        if rgba is None:
            img = final
        else:
            a = rgba[..., 3:4]
            img = rgba[..., :3] + checker(h0, w0) * (1 - a)
        im = Image.fromarray(to_srgb8(img)).resize((cw, ch), Image.LANCZOS)
        x = pad + c * (cw + pad)
        y = 30 + pad + r * (ch + lab + pad)
        sheet.paste(im, (x, y + lab))
        d.text((x, y + 3), lid, fill=INK, font=_font(14))
    sheet.save(path, quality=92)


def posterize_values(final, n=5):
    lab = oklab.from_linear(np.maximum(final, 0))
    L = lab[..., 0]
    qs = np.quantile(L, np.linspace(0, 1, n + 1)[1:-1])
    idx = np.digitize(L, qs)
    levels = np.array([np.median(L[idx == k]) if np.any(idx == k) else 0 for k in range(n)])
    return levels[idx], qs


def thumbs_values(final, path, title='', thumb_w=160):
    """The picture at 160 px (and 96 px, the bible's test), its greyscale, and posterised to 5 values."""
    h0, w0 = final.shape[:2]
    big = Image.fromarray(to_srgb8(final))
    th = big.resize((thumb_w, int(round(thumb_w * h0 / w0))), Image.LANCZOS)
    t96 = big.resize((96, int(round(96 * h0 / w0))), Image.LANCZOS)
    lab = oklab.from_linear(np.maximum(final, 0))
    L = lab[..., 0]
    grey = np.clip(L, 0, 1)
    post, qs = posterize_values(final, 5)
    sc = 3
    tw, thh = thumb_w * sc, th.size[1] * sc
    pad = 12
    W = pad * 5 + tw * 2
    H = 40 + (thh + 30) * 2 + pad * 2
    sheet = Image.new('RGB', (W, H), BG)
    d = ImageDraw.Draw(sheet)
    d.text((pad, 10), title, fill=INK, font=_font(15))
    # 160 px shown enlarged 3x with nearest (so the 160-px read is what is judged)
    sheet.paste(th.resize((tw, thh), Image.NEAREST), (pad, 40 + 24))
    d.text((pad, 40), '160 px (x3, nearest)', fill=INK, font=_font(13))
    t96b = t96.resize((96 * 3, t96.size[1] * 3), Image.NEAREST)
    sheet.paste(t96b, (pad * 2 + tw, 40 + 24))
    d.text((pad * 2 + tw, 40), '96 px (x3)', fill=INK, font=_font(13))
    g8 = Image.fromarray((np.clip(grey, 0, 1) * 255).astype(np.uint8)).resize((thumb_w, th.size[1]), Image.LANCZOS)
    p8 = Image.fromarray((np.clip(post, 0, 1) * 255).astype(np.uint8)).resize((thumb_w, th.size[1]), Image.NEAREST)
    y2 = 40 + 24 + thh + 30
    sheet.paste(g8.resize((tw, thh), Image.NEAREST).convert('RGB'), (pad, y2))
    d.text((pad, y2 - 22), 'OKLab L (greyscale)', fill=INK, font=_font(13))
    sheet.paste(p8.resize((tw, thh), Image.NEAREST).convert('RGB'), (pad * 2 + tw, y2))
    d.text((pad * 2 + tw, y2 - 22), 'five values (quantiles of L)', fill=INK, font=_font(13))
    sheet.save(path, quality=92)


def parallax_strip(frames, path, labels, title='', holes=None):
    h0, w0 = frames[0].shape[:2]
    cw = 640
    ch = int(round(cw * h0 / w0))
    pad = 10
    W = pad * 3 + cw * 2
    rows = int(math.ceil(len(frames) / 2))
    H = 36 + rows * (ch + 26 + pad) + pad
    sheet = Image.new('RGB', (W, H), BG)
    d = ImageDraw.Draw(sheet)
    d.text((pad, 10), title, fill=INK, font=_font(15))
    for i, f in enumerate(frames):
        r, c = divmod(i, 2)
        img = f.copy()
        if holes is not None and holes[i] is not None:
            m = holes[i] > 0.5
            img[m] = np.array([0.6, 0.0, 0.5])
        im = Image.fromarray(to_srgb8(img)).resize((cw, ch), Image.LANCZOS)
        x, y = pad + c * (cw + pad), 36 + r * (ch + 26 + pad)
        sheet.paste(im, (x, y + 22))
        d.text((x, y + 3), labels[i], fill=INK, font=_font(13))
    sheet.save(path, quality=92)


# ---------------------------------------------------------------------------------------------
# measures (VISTAS_DRAFT §1)
# ---------------------------------------------------------------------------------------------

def measure(res, play_band=None):
    final = res['final']
    h, w = final.shape[:2]
    lab = oklab.from_linear(np.maximum(final, 0))
    L, C, hue = oklab.lch(lab)
    out = {}
    out['frame_mean_L'] = float(L.mean())
    out['frac_C_gt_0.08'] = float((C > 0.08).mean())
    cover = res['cover']
    out['sky_share'] = float((cover < 0.5).mean())
    land = cover > 0.5
    out['land_mean_L'] = float(L[land].mean()) if land.any() else None
    out['land_C95'] = float(np.percentile(C[land], 95)) if land.any() else None
    out['land_min_L_p1'] = float(np.percentile(L[land], 1)) if land.any() else None
    # per layer (where the layer is the front-most)
    acc = np.zeros((h, w))
    per = []
    fronts = {}
    for lid, rgba in reversed(res['layers']):
        a = rgba[..., 3]
        front = (a > 0.5) & (acc < 0.5)
        acc = np.maximum(acc, a)
        fronts[lid] = front
        if front.sum() > 50:
            per.append(dict(layer=lid, share=float(front.mean()), mean_L=float(L[front].mean()),
                            std_L=float(L[front].std()), C95=float(np.percentile(C[front], 95)),
                            meanC=float(C[front].mean())))
    out['layers'] = list(reversed(per))
    # thumbnail value masses at 96 x ~54: count distinct value clusters
    small = np.array(Image.fromarray(to_srgb8(final)).resize((96, max(1, int(96 * h / w))), Image.LANCZOS)) / 255.0
    Ls = oklab.from_linear(oklab.srgb_decode(small))[..., 0]
    hist, edges = np.histogram(Ls, bins=24, range=(0, 1))
    peaks = [i for i in range(24) if hist[i] > 0.04 * Ls.size and hist[i] >= hist[max(i - 1, 0)] and hist[i] >= hist[min(i + 1, 23)]]
    out['thumb96_value_peaks'] = len(peaks)
    # masses, not mosaics (VISTAS P1/P3b): the thumbnail blurred (sigma 1 px) and posterised to 4 levels;
    # per level, the share of its area held by its largest connected region (1.0 = one mass)
    from scipy import ndimage as _nd
    Lb = _nd.gaussian_filter(Ls, 1.0)
    thr = np.quantile(Lb, [0.25, 0.5, 0.75])
    lev = np.digitize(Lb, thr)
    coh = []
    for k in range(4):
        lab_, n_ = _nd.label(lev == k)
        if n_:
            sizes = np.bincount(lab_.ravel())[1:]
            coh.append(float(sizes.max() / sizes.sum()))
    out['thumb96_largest_region_per_level'] = coh
    out['thumb96_mass_coherence'] = float(np.mean(coh)) if coh else None
    # skyline: first land row per column -> straight runs
    land_rows = np.argmax(cover > 0.5, axis=0).astype(float)
    land_rows[~(cover > 0.5).any(0)] = np.nan
    if np.isfinite(land_rows).sum() > 10:
        d1 = np.abs(np.diff(land_rows))
        flat = d1 < 0.5
        runs, cur = [], 0
        for f in flat:
            cur = cur + 1 if f else 0
            runs.append(cur)
        out['skyline_longest_flat_run_frac'] = float(max(runs) / w)
        out['skyline_top_row_frac'] = float(np.nanmin(land_rows) / h)
    return out


def measure_text(m):
    lines = []
    for k, v in m.items():
        if k == 'layers':
            for p in v:
                lines.append('  %-16s share %.2f  L %.3f (std %.3f)  C95 %.3f' % (p['layer'], p['share'], p['mean_L'], p['std_L'], p['C95']))
        else:
            lines.append('%s: %s' % (k, ('%.3f' % v) if isinstance(v, float) else v))
    return '\n'.join(lines)
