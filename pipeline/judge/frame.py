"""Frame report (art WP1; QUALITY_BAR A-1..A-4) on any displayed frame (JPEG / PNG).

    python -m judge frame previews/kf1/pass_10_A.jpg --out previews/judge/kf1/pass_10_A [--regions r.json]
                         [--night | --day]

Measures on the displayed sRGB pixels, in OKLab (letterbox bars are found and cropped first):
  1. 160 px thumbnail and its five-value posterisation (equal L steps between p2 and p98);
  2. OKLab L histogram with mean / p5 / p98; row-band and column-band means (tenths);
  3. chroma heat map; hue histogram of chromatic pixels (C > 0.03); largest 30 deg hue-band share;
     number of distinct light hues each >= 1.5 % of the frame;
  4. detail-density map (local band-pass energy of L) with rest % and detail %;
  5. dead-band detector (a horizontal tenth flat against its neighbours and empty of detail);
  6. sky vs wall (regions from --regions, else estimated: sky = per column the unbroken smooth run from the
     top edge, fine-texture free, within 0.05 L of the top rows, never below 0.6 of the height;
     wall = the brightest broad low-chroma field below it); layer steps when the regions give layers;
  7. the 320 px legibility view and a screen-width strip (wide images cut into 16:9 screens).

regions.json (all rectangles in 0..1 of the cropped frame: [x0, y0, x1, y1]):
  {"sky": [[...]], "wall": [[...]], "layers": {"near": [[...]], "play": [[...]], "far": [[...]]},
   "focal": {"pool": [[...]], "lale": {"rects": [[...]], "polarity": "dark"}, ...},  # A-3 detail, A-4 320 px
            (polarity "dark" / "bright" says which tail of the region must stand off its ring; default either)
   "play": [[...]],                                                       # the play path band (A-3)
   "light": [[...]]}                                                      # the hour-light (A-2); else estimated
  8. A-2 light chroma: the light region's peak chroma over the rest of the frame's (>= 1);
  9. A-3 detail on focal + play regions over the frame mean; A-4 each focal region's dL to a ring around it,
     measured on the frame at 320 px wide.
"""
import argparse
import json
import os

import numpy as np
from PIL import Image, ImageDraw
from scipy import ndimage as ndi

from . import color
from . import sheet as S
from . import thresholds as T

ANALYSIS_W = 960
CHROMA_MIN = 0.03
REST_E = 0.012     # composition-scale local RMS of L under 0.6 of a just-noticeable OKLab step (~0.02): "rest"  [P]
DETAIL_E = 0.030   # over 1.5 JND: clearly visible structure, "detail"                                       [P]


# ---------------------------------------------------------------- helpers

def letterbox(rgb, thr=0.02):
    """(top, bottom) rows of the picture inside black bars."""
    rowmax = rgb.max(axis=(1, 2))
    rows = np.where(rowmax > thr + 0.03)[0]
    if len(rows) == 0:
        return 0, rgb.shape[0]
    top, bot = rows[0], rows[-1] + 1
    if top < 0.03 * rgb.shape[0]:
        top = 0
    if bot > 0.97 * rgb.shape[0]:
        bot = rgb.shape[0]
    return int(top), int(bot)


def resize_arr(a, w):
    h = int(round(a.shape[0] * w / a.shape[1]))
    return np.asarray(S.to_image(a).resize((w, h), Image.LANCZOS), np.float32) / 255.0


def detail_energy(L):
    """Local band-pass energy of L at COMPOSITION scale: L is taken to 480 px wide, band-passed between
    gaussians of 2 and 6 px (structures of about 8-24 px at 1920 wide: objects, edges, openings; fine
    surface texture such as cobbles or render grain is below the band) and smoothed over 10 px; the map
    is returned at L's own size. Measured on KF1 A: the cobble field's fine texture is not detail."""
    H, W = L.shape
    k = 480.0 / W
    small = ndi.zoom(L, k, order=1) if abs(k - 1) > 1e-3 else L
    small = ndi.median_filter(small, 3)      # specks (stars, grain, motes) are allowed on a rest surface
    bp = ndi.gaussian_filter(small, 2.0) - ndi.gaussian_filter(small, 6.0)
    e = np.sqrt(ndi.gaussian_filter(bp * bp, 10.0))
    if abs(k - 1) > 1e-3:
        e = ndi.zoom(e, (H / e.shape[0], W / e.shape[1]), order=1)
    return e


def colormap(v, lo=0.0, hi=1.0):
    """Dark -> purple -> orange -> pale yellow."""
    u = np.clip((v - lo) / (hi - lo + 1e-9), 0, 1)[..., None]
    stops = np.array([[0.02, 0.02, 0.05], [0.35, 0.08, 0.45], [0.90, 0.40, 0.10], [1.0, 0.95, 0.70]])
    x = u * (len(stops) - 1)
    i = np.clip(np.floor(x).astype(int), 0, len(stops) - 2)
    f = x - i
    return stops[i[..., 0]] * (1 - f) + stops[i[..., 0] + 1] * f


def rect_mask(shape, rects):
    H, W = shape
    m = np.zeros((H, W), bool)
    for x0, y0, x1, y1 in rects:
        m[int(y0 * H):int(np.ceil(y1 * H)), int(x0 * W):int(np.ceil(x1 * W))] = True
    return m


SKY_FINE = 0.0035   # fine-scale texture (L minus its 1.5 px blur, RMS over 3 px) of open sky; KF1: sky 0.002,
                    # cobbles 0.005-0.007, plaster 0.003-0.004 at 960 px wide                                  [P]
SKY_LOWEST = 0.6    # no estimated sky below 0.6 of the frame height (a street can be as dark and flat as a sky)


def auto_sky(L, E):
    """Estimated open sky: per column, the unbroken run from the top edge of pixels that are smooth at
    composition scale (E), smooth at fine scale (no cobble, plaster or foliage texture), free of edges
    (small vertical gradient) and within 0.05 L of the top rows' median; never below SKY_LOWEST of the
    height. A run stops at the first roof line, wire or tree, so nothing below the highest roofline of
    that column is taken. Under 2 % of the frame -> no sky."""
    H, W = L.shape
    Lm = ndi.median_filter(L, 5)                      # stars and grain out
    hp = Lm - ndi.gaussian_filter(Lm, 1.5)
    fine = np.sqrt(ndi.gaussian_filter(hp * hp, 3.0))
    gy = np.abs(ndi.sobel(ndi.gaussian_filter(Lm, 2.0), axis=0)) / 8.0
    top = np.median(Lm[:max(2, H // 50)])
    cand = (E < REST_E * 1.5) & (np.abs(Lm - top) < 0.05) & (fine < SKY_FINE) & (gy < 0.004)
    cand[int(SKY_LOWEST * H):] = False
    m = np.cumprod(cand, axis=0).astype(bool)         # top-down run per column
    m = ndi.binary_opening(m, np.ones((1, 5), bool))  # single stray columns out
    if m.mean() < 0.02:
        return np.zeros_like(m)
    return m


def auto_wall(L, C, E, sky, block=24):
    """Broad, low-chroma, not-emitter field outside the sky: blocks at or above the 75th percentile of block L
    (a stand-in for "the moonlit wall"; give a regions file when it matters)."""
    H, W = L.shape
    # skyline: per column the lowest sky row, widened to neighbouring columns (a sky run can stop early at a
    # wire or a star); blocks above it are sky the estimator missed, not wall
    has = sky.any(axis=0)
    low = np.where(has, H - 1 - np.argmax(sky[::-1], axis=0), -1)
    skyline = ndi.maximum_filter1d(low, size=5 * block)
    vals, boxes = [], []
    for y in range(0, H - block + 1, block):
        for x in range(0, W - block + 1, block):
            sl = (slice(y, y + block), slice(x, x + block))
            if sky[sl].mean() > 0.2 or y < skyline[x:x + block].max():
                continue
            l, c = L[sl], C[sl]
            if l.max() > 0.75 or np.median(c) > 0.08 or l.std() > 0.06:
                continue
            vals.append(float(np.median(l)))
            boxes.append((x, y))
    if len(vals) < 8:
        return None, np.zeros_like(sky)
    vals = np.array(vals)
    thr = np.percentile(vals, 75)
    m = np.zeros_like(sky)
    for v, (x, y) in zip(vals, boxes):
        if v >= thr:
            m[y:y + block, x:x + block] = True
    return float(np.median(L[m])), m


def hue_stats(C, h, n_frame):
    chrom = C > CHROMA_MIN
    hist = np.bincount(np.floor(h[chrom]).astype(int) % 360, minlength=360).astype(float)
    tot = hist.sum()
    if tot == 0:
        return 0.0, 0, hist, (0, 30), []
    win = np.array([hist[np.arange(s, s + 30) % 360].sum() for s in range(360)])
    s0 = int(np.argmax(win))
    share = win[s0] / tot
    # distinct light hues: 12 fixed 30-deg bins, each >= 1.5 % of the frame; adjacent bins merge
    bins = np.array([hist[b * 30:(b + 1) * 30].sum() for b in range(12)]) / n_frame
    ok = bins >= 0.015
    clusters = []
    b = 0
    seen = np.zeros(12, bool)
    for b in range(12):
        if ok[b] and not seen[b]:
            k = b
            members = []
            while ok[k % 12] and not seen[k % 12]:
                seen[k % 12] = True
                members.append(k % 12)
                k += 1
            k = b - 1
            while ok[k % 12] and not seen[k % 12]:
                seen[k % 12] = True
                members.append(k % 12)
                k -= 1
            clusters.append(sorted(members))
    return float(share), len(clusters), hist, (s0, s0 + 30), clusters


def focal_at_320(rgb, rects, polarity=None):
    """Legibility of one focal thing at 320 px wide: L of the frame at 320 px (Lanczos), the region's p10 and
    p90 against the median of a ring around it (the region grown by half its size, at least 3 px, minus the
    region). dL = the larger of |p10 - ring| and |p90 - ring| (a dark figure or a bright pool both count);
    Weber = dL / ring."""
    v = resize_arr(rgb, 320)
    L = color.oklch(v)[0]
    m = rect_mask(L.shape, rects)
    if m.sum() < 2:
        return None
    ys, xs = np.where(m)
    g = max(3, int(0.5 * max(ys.max() - ys.min() + 1, xs.max() - xs.min() + 1)))
    ring = ndi.binary_dilation(m, np.ones((2 * g + 1, 2 * g + 1), bool)) & ~m
    rl = float(np.median(L[ring]))
    p10, p90 = float(np.percentile(L[m], 10)), float(np.percentile(L[m], 90))
    if polarity == "dark":          # a figure against its ground: only its darkest tenth counts
        dl = rl - p10
    elif polarity == "bright":      # a pool or a lit window: only its brightest tenth counts
        dl = p90 - rl
    else:
        dl = max(abs(p10 - rl), abs(p90 - rl))
    return {"dL": dl, "polarity": polarity or "either", "weber": dl / max(rl, 1e-3), "ring_L": rl, "p10": p10, "p90": p90}


def light_chroma(C, L, rects=None):
    """A-2 'the hour-light is the most saturated thing in its frame': the peak chroma (C smoothed over 2 px,
    99th percentile) inside the light region against the same outside it. Light region from regions 'light',
    else estimated as the brightest 0.5 % of pixels grown by 6 px (lanterns, lit windows)."""
    Cs = ndi.gaussian_filter(C, 2.0)
    if rects:
        m = rect_mask(C.shape, rects)
        src = "regions file"
    else:
        m = ndi.binary_dilation(L >= np.percentile(L, 99.5), np.ones((13, 13), bool))
        src = "estimated: brightest 0.5 % grown 6 px"
    if not m.any() or m.all():
        return None, None, None, src
    cin, cout = float(np.percentile(Cs[m], 99)), float(np.percentile(Cs[~m], 99))
    return cin / max(cout, 1e-4), cin, cout, src


# ---------------------------------------------------------------- panels

def panel_histogram(L, mean, p5, p98, w=480, h=160):
    im = Image.new("RGB", (w, h), (16, 16, 18))
    d = ImageDraw.Draw(im)
    hist, _ = np.histogram(L, bins=w, range=(0, 1))
    hist = hist / max(1, hist.max())
    for x, v in enumerate(hist):
        d.line([(x, h - 14), (x, h - 14 - v * (h - 24))], fill=(170, 170, 170))
    f = S.font(10)
    for v, lab, col in ((p5, "p5", (110, 170, 240)), (mean, "mean", (240, 220, 90)), (p98, "p98", (240, 130, 90))):
        x = v * w
        d.line([(x, 0), (x, h - 14)], fill=col)
        d.text((min(w - 60, x + 2), 2 if lab != "mean" else 14), "%s %.3f" % (lab, v), font=f, fill=col)
    for k in range(0, 11, 2):
        d.text((k / 10 * w + 1, h - 12), "%.1f" % (k / 10), font=f, fill=(120, 120, 120))
    return im


def panel_bands(rows, cols, dead, w=480, h=160):
    im = Image.new("RGB", (w, h), (16, 16, 18))
    d = ImageDraw.Draw(im)
    f = S.font(10)
    half = w // 2 - 10
    mx = max(max(rows), max(cols), 0.05)
    for i, v in enumerate(rows):          # rows: top to bottom as horizontal bars
        y = 6 + i * (h - 12) / 10
        col = (235, 80, 70) if i in dead else (170, 170, 170)
        d.rectangle([40, y, 40 + (half - 40) * v / mx, y + (h - 12) / 10 - 3], fill=col)
        d.text((2, y), "%.3f" % v, font=f, fill=col)
    for i, v in enumerate(cols):          # columns: left to right as vertical bars
        x = half + 20 + i * (half - 10) / 10
        d.rectangle([x, h - 16 - (h - 30) * v / mx, x + (half - 10) / 10 - 3, h - 16], fill=(150, 170, 200))
    d.text((half + 20, h - 13), "columns L (tenths, left to right)", font=f, fill=(140, 140, 140))
    return im


def panel_hue(hist, band, w=480, h=160):
    im = Image.new("RGB", (w, h), (16, 16, 18))
    d = ImageDraw.Draw(im)
    if hist.sum() == 0:
        d.text((8, 8), "no chromatic pixels", font=S.font(12), fill=(150, 150, 150))
        return im
    hv = hist / hist.max()
    bw = w / 360
    for deg in range(360):
        # the swatch colour of this OKLCh hue at L 0.7 C 0.12
        a, b = 0.12 * np.cos(np.radians(deg)), 0.12 * np.sin(np.radians(deg))
        rgb = oklab_to_srgb(np.array([0.7, a, b]))
        col = tuple(int(255 * np.clip(c, 0, 1)) for c in rgb)
        d.rectangle([deg * bw, h - 14 - hv[deg] * (h - 30), (deg + 1) * bw, h - 14], fill=col)
    s0, s1 = band
    for x in (s0 % 360, s1 % 360):
        d.line([(x * bw, 0), (x * bw, h - 14)], fill=(255, 255, 255))
    f = S.font(10)
    for deg in range(0, 361, 60):
        d.text((deg * bw, h - 12), str(deg), font=f, fill=(120, 120, 120))
    return im


def oklab_to_srgb(lab):
    L, a, b = lab[..., 0], lab[..., 1], lab[..., 2]
    l_ = L + 0.3963377774 * a + 0.2158037573 * b
    m_ = L - 0.1055613458 * a - 0.0638541728 * b
    s_ = L - 0.0894841775 * a - 1.2914855480 * b
    l, m, s = l_ ** 3, m_ ** 3, s_ ** 3
    r = 4.0767416621 * l - 3.3077115913 * m + 0.2309699292 * s
    g = -1.2684380046 * l + 2.6097574011 * m - 0.3413193965 * s
    bb = -0.0041960863 * l - 0.7034186147 * m + 1.7076147010 * s
    return color.linear_to_srgb(np.stack([r, g, bb], -1))


def five_values(L, lo, hi):
    q = np.clip((L - lo) / max(hi - lo, 1e-6), 0, 0.9999)
    return (np.floor(q * 5) + 0.5) / 5


# ---------------------------------------------------------------- the report

def analyse(rgb, regions=None, night=None, name="frame"):
    """rgb: HxWx3 float 0..1 (displayed frame). Returns a Sheet."""
    H0, W0 = rgb.shape[:2]
    top, bot = letterbox(rgb)
    rgb = rgb[top:bot]
    a = resize_arr(rgb, ANALYSIS_W) if rgb.shape[1] != ANALYSIS_W else rgb
    L, C, h = color.oklch(a)
    E = detail_energy(L)
    H, W = L.shape
    n = L.size
    mean, p5, p98 = float(L.mean()), float(np.percentile(L, 5)), float(np.percentile(L, 98))
    if night is None:
        night = mean < 0.35
    sh = S.Sheet("Frame report · " + name,
                 "%dx%d, letterbox rows %d..%d cropped · analysed at %dx%d · %s frame" %
                 (W0, H0, top, bot, W, H, "night" if night else "day"))
    # bands
    rb = np.array_split(np.arange(H), 10)
    cb = np.array_split(np.arange(W), 10)
    rows = [float(L[r].mean()) for r in rb]
    cols = [float(L[:, c].mean()) for c in cb]
    rowE = [float(E[r].mean()) for r in rb]
    medE = float(np.median(E))
    # hue
    share, n_light, hist, band, clusters = hue_stats(C, h, n)
    # detail / rest
    rest = float((E < REST_E).mean())
    detail = float((E > DETAIL_E).mean())
    # regions
    reg = regions or {}
    if "sky" in reg:
        sky = rect_mask(L.shape, reg["sky"])
        src = "regions file"
    else:
        sky = auto_sky(L, E)
        src = "estimated"
    if "wall" in reg:
        wall = rect_mask(L.shape, reg["wall"])
        wall_L = float(np.median(L[wall])) if wall.any() else None
    else:
        wall_L, wall = auto_wall(L, C, E, sky)
    sky_L = float(L[sky].mean()) if sky.mean() >= 0.02 else None
    # dead bands (B7): flat against its neighbours AND empty of composition-scale detail; tenths that are
    # mostly sky are rest by design and are not judged here
    # The exemption uses the regions-file sky OR the estimated sky, and only in the upper 60 %: the lower four
    # tenths (street, play path) are always judged, whatever a sky mask says.
    sky_ex = sky | (auto_sky(L, E) if "sky" in reg else sky)
    dead = []
    for i in range(10):
        if i < 6 and sky_ex[rb[i]].mean() > 0.5:
            continue
        nb = [j for j in (i - 1, i + 1) if 0 <= j < 10]
        flat = all(abs(rows[i] - rows[j]) <= 0.02 for j in nb)
        empty = rowE[i] < 0.6 * medE
        if flat and empty:
            dead.append(i)
    # ---- checks
    if night:
        sh.check("frame.mean_L_night", mean, label="frame mean L")
        sh.check("frame.p5_L_night", p5, label="darkest 5 % L")
    sh.check("frame.hue_band_share", share, label="largest 30 deg hue band",
             note="h %d-%d of chromatic px (C > %.2f: %.1f %% of frame)" % (band[0] % 360, band[1] % 360, CHROMA_MIN,
                                                                         100 * (C > CHROMA_MIN).mean()))
    if night:
        sh.check("frame.light_hues_night", n_light, label="light hues >= 1.5 % each",
                 note="bins " + ", ".join("%d-%d" % (c[0] * 30, (c[-1] + 1) * 30) for c in clusters))
    d_sw = None if (sky_L is None or wall_L is None) else sky_L - wall_L
    sh.check("frame.sky_minus_wall_L", d_sw if night else None, label="sky L - wall L",
             note=("sky %.3f (%.0f %% of frame) wall %.3f, %s" % (sky_L, 100 * sky.mean(), wall_L, src))
             if d_sw is not None else "no %s found (%s)%s" % (
                 "sky" if sky_L is None and wall_L is not None else ("wall" if sky_L is not None else "sky or wall"), src,
                 "; wall %.3f" % wall_L if wall_L is not None else ""))
    sh.check("frame.dead_bands", len(dead), label="dead horizontal tenths",
             note="tenths %s (0 = top); median detail %.4f" % (dead, medE))
    sh.check("frame.rest_share", rest, label="rest share (energy < %.3f)" % REST_E)
    sh.check("frame.detail_share", detail, label="detail share (energy > %.3f)" % DETAIL_E)
    if "layers" in reg:
        names = list(reg["layers"].keys())
        vals = [float(np.median(L[rect_mask(L.shape, reg["layers"][k])])) for k in names]
        for i in range(1, len(names)):
            sh.check("frame.layer_step_L", abs(vals[i] - vals[i - 1]), label="layer step %s->%s" % (names[i - 1], names[i]),
                     note="%.3f -> %.3f" % (vals[i - 1], vals[i]))
    # A-2: the light is the most saturated thing
    lr, cin, cout, lsrc = light_chroma(C, L, reg.get("light"))
    sh.check("frame.light_chroma_ratio", lr, label="light chroma / rest of frame",
             note=("light C %.3f, elsewhere C %.3f (p99), %s" % (cin, cout, lsrc)) if lr is not None else "no light found")
    # A-3: detail peaks on the focal point and the play path
    foc = reg.get("focal") or {}
    fp = [r for v in foc.values() for r in (v["rects"] if isinstance(v, dict) else v)] + list(reg.get("play") or [])
    if fp:
        fm = rect_mask(L.shape, fp)
        fdr = float(E[fm].mean() / max(float(E.mean()), 1e-6))
        sh.check("frame.focal_detail_ratio", fdr, label="detail on focal + play / frame",
                 note="mean energy %.4f there, %.4f frame (%.0f %% of frame)" % (float(E[fm].mean()), float(E.mean()), 100 * fm.mean()))
    else:
        sh.check("frame.focal_detail_ratio", None, label="detail on focal + play / frame",
                 note="needs 'focal' and 'play' in a regions file")
    # A-4: at 320 px the focal things still read
    f320 = {}
    for k, spec in foc.items():
        rects, pol = (spec["rects"], spec.get("polarity")) if isinstance(spec, dict) else (spec, None)
        r = focal_at_320(rgb, rects, pol)
        if r is None:
            continue
        f320[k] = r
        sh.check("frame.focal_dL_320", r["dL"], label="320 px: %s dL to its ring" % k,
                 note="%s; ring L %.3f, region p10 %.3f p90 %.3f, Weber %.2f" % (r["polarity"], r["ring_L"], r["p10"], r["p90"], r["weber"]))
    if not foc:
        sh.check("frame.focal_dL_320", None, label="320 px: focal things read",
                 note="needs 'focal' in a regions file (pool, Lale, story window)")
    sh.info("L mean %.3f  p5 %.3f  p98 %.3f · rows %s" % (mean, p5, p98, " ".join("%.2f" % r for r in rows)))
    sh.info("columns %s · median chroma of chromatic px %.3f" % (" ".join("%.2f" % c for c in cols),
                                                               float(np.median(C[C > CHROMA_MIN])) if (C > CHROMA_MIN).any() else 0))
    # ---- panels
    sh.panel(a, "the frame (letterbox cropped)")
    t160 = resize_arr(a, 160)
    Lt = color.oklch(t160)[0]
    lo, hi = np.percentile(Lt, 2), np.percentile(Lt, 98)
    fv = five_values(Lt, lo, hi)
    pair = np.concatenate([t160, np.ones((t160.shape[0], 4, 3)) * 0.1, np.stack([fv] * 3, -1)], 1)
    sh.panel(np.kron(pair, np.ones((3, 3, 1))), "160 px and its five values (x3, nearest)", width=0)
    sh.panel(panel_histogram(L, mean, p5, p98), "OKLab L histogram")
    sh.panel(panel_bands(rows, cols, dead), "row bands (red = dead) and column bands")
    sh.panel(colormap(C, 0, 0.15), "chroma heat map (0..0.15)")
    sh.panel(panel_hue(hist, band), "hue of chromatic pixels; white = largest 30 deg band")
    dm = np.zeros(L.shape + (3,), np.float32)
    dm[...] = colormap(E, 0, DETAIL_E * 2)
    dm[E < REST_E] = dm[E < REST_E] * 0.4 + np.array([0.1, 0.25, 0.45]) * 0.6
    sh.panel(dm, "detail density; blue tint = rest, bright = detail")
    ov = a * 0.55
    ov[sky] = ov[sky] * 0.4 + np.array([0.2, 0.5, 1.0]) * 0.6
    ov[wall] = ov[wall] * 0.4 + np.array([1.0, 0.8, 0.2]) * 0.6
    for i in dead:
        r = rb[i]
        ov[r[0]:r[-1] + 1, :4] = (1, 0.2, 0.2)
        ov[r[0]:r[-1] + 1, -4:] = (1, 0.2, 0.2)
    for rects, col in [(rr["rects"] if isinstance(rr, dict) else rr, (0.3, 1.0, 0.4)) for rr in foc.values()] + \
            [(reg.get("play") or [], (1.0, 1.0, 1.0)), (reg.get("light") or [], (1.0, 0.5, 0.1))]:
        for x0, y0, x1, y1 in rects:
            ya, yb = int(y0 * H), min(H - 1, int(np.ceil(y1 * H)))
            xa, xb = int(x0 * W), min(W - 1, int(np.ceil(x1 * W)))
            ov[ya:yb + 1, [xa, xb]] = col
            ov[[ya, yb], xa:xb + 1] = col
    sh.panel(ov, "regions: blue sky, yellow wall (%s); red edge = dead band; green focal, white play, orange light" % src)
    v320 = resize_arr(rgb, 320)
    sh.panel(np.kron(v320, np.ones((2, 2, 1))), "the frame at 320 px wide (x2, nearest)", width=0)
    sw = H0 * 16 / 9
    if rgb.shape[1] > sw * 1.05:
        k = int(np.ceil(rgb.shape[1] / sw))
        cells = []
        for i in range(k):
            c = rgb[:, int(i * sw):int(min(rgb.shape[1], (i + 1) * sw))]
            cells.append(S.to_image(c).resize((240, int(240 * c.shape[0] / max(1, c.shape[1])))))
        strip = Image.new("RGB", (sum(c.width + 4 for c in cells), max(c.height for c in cells) + 16), (10, 10, 10))
        x = 0
        for i, c in enumerate(cells):
            strip.paste(c, (x, 16))
            ImageDraw.Draw(strip).text((x + 2, 1), str(i + 1), font=S.font(12), fill=(230, 230, 230))
            x += c.width + 4
        sh.panel(strip, "screen-width strip (%d screens)" % k, width=0)
    sh.data.update({"mean_L": mean, "p5_L": p5, "p98_L": p98, "rows_L": rows, "cols_L": cols, "rows_detail": rowE,
                    "median_detail": medE, "dead_tenths": dead, "hue_band": [band[0] % 360, band[1] % 360],
                    "hue_band_share": share, "light_hue_bins": clusters, "rest": rest, "detail": detail,
                    "sky_L": sky_L, "sky_share": float(sky.mean()), "wall_L": wall_L, "regions": src,
                    "letterbox": [top, bot], "night": night, "light_chroma_ratio": lr,
                    "focal_320": f320})
    return sh


def main(argv=None):
    ap = argparse.ArgumentParser(prog="judge frame")
    ap.add_argument("image")
    ap.add_argument("--out", required=True, help="prefix: writes <out>_report.jpg/.json")
    ap.add_argument("--regions", default="")
    g = ap.add_mutually_exclusive_group()
    g.add_argument("--night", action="store_true")
    g.add_argument("--day", action="store_true")
    a = ap.parse_args(argv)
    rgb = np.asarray(Image.open(a.image).convert("RGB"), np.float32) / 255.0
    reg = json.load(open(a.regions)) if a.regions else None
    night = True if a.night else (False if a.day else None)
    sh = analyse(rgb, reg, night, os.path.basename(a.image))
    jpg, js = sh.write(a.out)
    for c in sh.checks:
        print("%-5s %-34s %s" % ({True: "PASS", False: "FAIL", None: "n/a"}[c["pass"]], c["label"], S.fmt(c["value"])), c["note"])
    print(jpg)
    return 0 if sh.passed else 1
