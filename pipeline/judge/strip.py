"""The one strip engine: what an agent uses instead of watching.

    python -m judge strip --images 'dir/*.png' --dt 0.0333 --out previews/judge/x
    python -m judge strip --video clip.mp4 --dt 0.1 --n 12 --out ...
    python -m judge strip --dump core_dump.json --t0 2.3 --t1 3.4 --dt 0.0333 --out ...

One sheet with: a contact sheet (N frames at fixed dt, time stamped), an onion skin (early frames cool,
late frames warm), a silhouette row at 194 px and at 40 px (game size and far / thumbnail size), a
spacing chart (tracked points per frame: even spacing = no ease; the curve shows the arc) and a timing
bar with event markers. Silhouettes need masks (dumps carry them; for pictures they are estimated
against the median frame).
"""
import numpy as np
from PIL import Image, ImageDraw
from scipy import ndimage as ndi

from . import sheet as S

TRACK_COL = [(240, 200, 80), (110, 190, 240), (240, 110, 110), (140, 220, 140), (220, 140, 240), (250, 250, 250)]


def _img(a):
    return S.to_image(a)


def contact_sheet(clip, cols=6, cell_w=200, label=True):
    n = len(clip)
    cols = min(cols, n)
    rows = (n + cols - 1) // cols
    h0, w0 = clip.frames[0].shape[:2]
    cell_h = int(round(cell_w * h0 / w0))
    out = Image.new("RGB", (cols * cell_w, rows * (cell_h + (14 if label else 0))), (10, 10, 10))
    d = ImageDraw.Draw(out)
    f = S.font(11)
    for k, fr in enumerate(clip.frames):
        x, y = (k % cols) * cell_w, (k // cols) * (cell_h + (14 if label else 0))
        out.paste(_img(fr).resize((cell_w, cell_h), Image.LANCZOS), (x, y))
        if label:
            d.text((x + 3, y + cell_h), "%d  t=%.3f" % (k, clip.t[k]), font=f, fill=(170, 170, 170))
    return out


def onion_skin(clip, width=600):
    """Ghosts of every frame over the median frame; early = blue, late = orange; the last frame solid."""
    F = np.stack([np.asarray(f, np.float32) for f in clip.frames])
    if clip.masks is not None:
        M = np.stack(clip.masks).astype(np.float32)
        base = np.zeros_like(F[0])
    else:
        med = np.median(F, 0)
        M = (np.abs(F - med).max(-1) > 0.08).astype(np.float32)
        base = med * 0.5
    out = base.copy()
    n = len(F)
    for k in range(n):
        u = k / max(1, n - 1)
        tint = np.array([0.35 + 0.65 * u, 0.45, 1.0 - 0.7 * u], np.float32)
        a = (0.30 if k < n - 1 else 0.85) * M[k][..., None]
        src = F[k] * 0.5 + tint * 0.5 if clip.masks is None else tint
        out = out * (1 - a) + src * a
    im = _img(out)
    return im.resize((width, int(round(im.height * width / im.width))), Image.LANCZOS)


def picture_mask(frame, med, thr=0.08):
    """Figure mask of a picture against the clip's median frame: difference above thr, opened (grain out),
    closed, and only the largest blob plus blobs that touch its bounding box (a pole, a braid) kept."""
    m = np.abs(frame - med).max(-1) > thr
    m = ndi.binary_closing(ndi.binary_opening(m, iterations=1), iterations=2)
    lab, n = ndi.label(m)
    if n == 0:
        return m
    sizes = ndi.sum(m, lab, range(1, n + 1))
    big = int(np.argmax(sizes)) + 1
    ys, xs = np.where(lab == big)
    y0, y1, x0, x1 = ys.min(), ys.max(), xs.min(), xs.max()
    keep = {big}
    for k, sl in enumerate(ndi.find_objects(lab), 1):
        if sl and sizes[k - 1] >= 0.02 * sizes[big - 1] and sl[0].start <= y1 and sl[0].stop >= y0 and sl[1].start <= x1 and sl[1].stop >= x0:
            keep.add(k)
    return np.isin(lab, list(keep))


def silhouette_row(clip, height, max_cells=12):
    """Black figures on paper white. One scale for the whole row: the median figure height becomes
    `height` pixels (194 = Lale at game size, 40 = far), so a crouch is shorter and a jump stays its size."""
    idx = np.round(np.linspace(0, len(clip) - 1, min(max_cells, len(clip)))).astype(int)
    med = None
    if clip.masks is None:
        med = np.median(np.stack(clip.frames), 0)
    crops = []
    for k in idx:
        m = clip.masks[k] if clip.masks is not None else picture_mask(clip.frames[k], med)
        ys, xs = np.where(m)
        if len(ys) == 0:
            crops.append(None)
            continue
        crops.append(m[ys.min():ys.max() + 1, max(0, xs.min() - 2):xs.max() + 3])
    hs = [c.shape[0] for c in crops if c is not None]
    sc = height / float(np.median(hs)) if hs else 1.0
    H = int(round(max(hs) * sc)) + 4 if hs else height + 4
    cells = []
    for crop in crops:
        if crop is None:
            cells.append(Image.new("L", (max(4, height // 2), H), 235))
            continue
        h, w = crop.shape
        im = Image.fromarray(((~crop) * 235).astype(np.uint8)).resize(
            (max(1, int(round(w * sc))), max(1, int(round(h * sc)))), Image.LANCZOS)
        cell = Image.new("L", (im.width + 6, H), 235)
        cell.paste(im, (3, H - 2 - im.height))
        cells.append(cell)
    out = Image.new("L", (sum(c.width for c in cells), H), 235)
    x = 0
    for c in cells:
        out.paste(c, (x, 0))
        x += c.width
    return out.convert("RGB")


def spacing_chart(clip, width=600, height=260):
    """Tracked points per frame on one plate: dots joined in time order; the dot size grows with time.
    Beside it, per-point displacement per frame as bars (equal bars = linear, no ease)."""
    out = Image.new("RGB", (width, height), (16, 16, 18))
    d = ImageDraw.Draw(out)
    if not clip.points:
        d.text((10, 10), "no tracked points", font=S.font(13), fill=(150, 150, 150))
        return out
    allp = np.concatenate([v for v in clip.points.values()])
    lo, hi = allp.min(0), allp.max(0)
    span = np.maximum(hi - lo, 1e-6)
    plot_w = int(width * 0.62)
    sc = min((plot_w - 20) / span[0], (height - 30) / span[1])
    f = S.font(11)
    for c, (name, pts) in enumerate(clip.points.items()):
        col = TRACK_COL[c % len(TRACK_COL)]
        q = (pts - lo) * sc + 10
        d.line([tuple(p) for p in q], fill=tuple(int(v * 0.5) for v in col), width=1)
        for k, p in enumerate(q):
            r = 1.5 + 2.5 * k / max(1, len(q) - 1)
            d.ellipse([p[0] - r, p[1] - r, p[0] + r, p[1] + r], fill=col)
        d.text((10, height - 14 - 12 * c), name, font=f, fill=col)
        # displacement bars
        disp = np.linalg.norm(np.diff(pts, axis=0), axis=1)
        bx0 = plot_w + 10
        bw = (width - bx0 - 6) / max(1, len(disp))
        row_h = (height - 10) / len(clip.points)
        y0 = 5 + c * row_h
        mx = disp.max() if disp.max() > 0 else 1
        for k, v in enumerate(disp):
            h = (row_h - 6) * v / mx
            d.rectangle([bx0 + k * bw, y0 + row_h - 4 - h, bx0 + (k + 1) * bw - 1, y0 + row_h - 4], fill=col)
    return out


def timing_bar(clip, width=1200, height=46):
    out = Image.new("RGB", (width, height), (16, 16, 18))
    d = ImageDraw.Draw(out)
    f = S.font(10)
    t0, t1 = float(clip.t[0]), float(clip.t[-1]) if len(clip) > 1 else float(clip.t[0]) + 1
    if t1 <= t0:
        t1 = t0 + 1
    X = lambda t: 8 + (width - 16) * (t - t0) / (t1 - t0)
    d.line([(8, 14), (width - 8, 14)], fill=(120, 120, 120))
    for t in clip.t:
        d.line([(X(t), 10), (X(t), 18)], fill=(170, 170, 170))
    lane = 0
    for t, lab in clip.events:
        if t0 - 1e-6 <= t <= t1 + 1e-6:
            x = X(t)
            d.line([(x, 6), (x, 30)], fill=(240, 180, 60))
            d.text((x + 2, 20 + 12 * (lane % 2)), str(lab)[:18], font=f, fill=(240, 180, 60))
            lane += 1
    d.text((8, 0), "%.3f s" % t0, font=f, fill=(150, 150, 150))
    d.text((width - 60, 0), "%.3f s" % t1, font=f, fill=(150, 150, 150))
    return out


def strip_sheet(clip, title, subtitle="", n=12):
    """All five views of one clip on one Sheet (no checks: meters add their own)."""
    c = clip.pick(n) if len(clip) > n else clip
    sh = S.Sheet(title, subtitle or "%d frames, dt %.4f s, %s" % (len(c), c.dt, clip.source), panel_w=1200)
    sh.panel(contact_sheet(c, cols=min(6, len(c))), "contact sheet: %d frames at fixed dt" % len(c))
    sh.panel(onion_skin(clip), "onion skin (all frames; early blue, late orange)", width=590)
    sh.panel(spacing_chart(clip), "spacing chart (tracked points; bars = step per frame)", width=590)
    est = "" if clip.masks is not None else " · ESTIMATED against the median frame (moving light enters it; give RGBA frames for a gate)"
    sh.panel(silhouette_row(clip.pick(8), 194), "silhouettes at 194 px (game size), 8 frames" + est, width=0)
    sh.panel(silhouette_row(c, 40), "silhouettes at 40 px (far), native pixels", width=0)
    sh.panel(timing_bar(clip), "timing bar with events")
    sh.data["t"] = [float(x) for x in c.t]
    sh.data["events"] = [[float(t), str(l)] for t, l in clip.events]
    return sh
