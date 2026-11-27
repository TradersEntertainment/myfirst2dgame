"""Effects meters (vfx FX1; QUALITY_BAR FX-1, FX-2, FX-8) on frames sampled at a fixed dt.

    python -m judge fx flicker --images 'f/*.png' --dt 0.016667 --region flame=0.48,0.40,0.52,0.46
                               [--region wall=...] --out previews/judge/x
    python -m judge fx flash   --video clip.mp4 --dt 0.016667 --out ...
    python -m judge fx pop     --images ... --dt ... [--region r=...] --out ...
    python -m judge fx sixpx   --image f.png --crop a=0.45,0.40,0.55,0.50 [--crop b=...] --px 6 --out ...

Regions are fractions of the frame [x0, y0, x1, y1].
- flicker: per region the mean relative luminance over time, its spectrum (Hann window, peak with parabolic
  interpolation), the idle-band (0.5-3 Hz) amplitude as a fraction of the mean, and the correlation
  between the first two regions (light vs glass vs wall: one signal, FX-2).
- flash: WCAG 2.3.1-style general-flash count. A tile "changes" when its relative luminance moves by
  >= 0.1 and the darker state is < 0.8; a frame-to-frame change covering >= 25 % of the frame in one
  direction is a transition; a flash is a pair of opposing transitions; the worst 1-second window is
  reported (FX-8: <= 3 per second).
- pop: per region the frame-to-frame mean |dL| against its median; a step > 4x the median and > 0.02 L is
  a pop (a light snap, a particle born at full size).
- sixpx: crops taken down so the crop is `px` pixels wide (a wick flame is about 6 px at game size), then
  blown up with nearest neighbour; letters only, shuffled, for the blind viewer's "flame or bulb, which
  band" question (the key goes to a separate JSON).
"""
import argparse
import json
import os
import random

import numpy as np
from PIL import Image, ImageDraw

from . import color, frames as F
from . import sheet as S


# ---------------------------------------------------------------- signal tools

def region_series(clip, rect):
    """Mean relative luminance of a region per frame."""
    out = []
    for fr in clip.frames:
        H, W = fr.shape[:2]
        x0, y0, x1, y1 = rect
        sub = fr[int(y0 * H):max(int(y0 * H) + 1, int(y1 * H)), int(x0 * W):max(int(x0 * W) + 1, int(x1 * W))]
        out.append(float(color.rel_luminance(sub).mean()))
    return np.array(out)


def spectrum(x, dt):
    x = np.asarray(x, float)
    x = x - x.mean()
    n = len(x)
    w = np.hanning(n)
    X = np.fft.rfft(x * w)
    f = np.fft.rfftfreq(n, dt)
    amp = 2 * np.abs(X) / w.sum()          # amplitude of a sinusoid at that bin
    return f, amp


def peak_frequency(x, dt, fmin=0.2):
    f, a = spectrum(x, dt)
    m = f >= fmin
    if not m.any():
        return 0.0, 0.0
    i = int(np.argmax(np.where(m, a, -1)))
    if 0 < i < len(a) - 1:                  # parabolic interpolation on the log amplitude
        la, lb, lc = np.log(a[i - 1] + 1e-12), np.log(a[i] + 1e-12), np.log(a[i + 1] + 1e-12)
        den = la - 2 * lb + lc
        d = 0.5 * (la - lc) / den if den != 0 else 0.0
        return float(f[i] + d * (f[1] - f[0])), float(a[i])
    return float(f[i]), float(a[i])


def band_amplitude(x, dt, f0=0.5, f1=3.0):
    """Peak sinusoid amplitude inside [f0, f1] divided by the mean (fraction)."""
    f, a = spectrum(x, dt)
    m = (f >= f0) & (f <= f1)
    mean = float(np.mean(x))
    return float(a[m].max() / mean) if m.any() and mean > 0 else 0.0


def correlation(x, y):
    x = np.asarray(x, float) - np.mean(x)
    y = np.asarray(y, float) - np.mean(y)
    d = np.sqrt((x * x).sum() * (y * y).sum())
    return float((x * y).sum() / d) if d > 0 else 0.0


def flash_count(frames, dt, grid=(16, 9), dl=0.1, dark_max=0.8, area=0.25):
    """Worst flashes-per-second over any 1 s window and the per-step transition signs."""
    Y = []
    for fr in frames:
        H, W = fr.shape[:2]
        gy, gx = grid[1], grid[0]
        lum = color.rel_luminance(fr[: H // gy * gy, : W // gx * gx])
        Y.append(lum.reshape(gy, H // gy, gx, W // gx).mean(axis=(1, 3)))
    Y = np.array(Y)
    signs = []
    for k in range(1, len(Y)):
        d = Y[k] - Y[k - 1]
        darker = np.minimum(Y[k], Y[k - 1])
        up = ((d >= dl) & (darker < dark_max)).mean()
        dn = ((d <= -dl) & (darker < dark_max)).mean()
        signs.append(1 if up >= area else (-1 if dn >= area else 0))
    # pair opposing transitions in order -> flash times
    times = []
    last = 0
    for k, s in enumerate(signs):
        if s != 0:
            if last != 0 and s == -last:
                times.append((k + 1) * dt)
                last = 0
            else:
                last = s
    times = np.array(times)
    worst = 0
    win = 1.0
    for t in times:
        worst = max(worst, int(((times >= t) & (times < t + win - 1e-9)).sum()))
    return worst, signs, times


def pops(series, ratio=4.0, floor=0.02):
    d = np.abs(np.diff(np.asarray(series, float)))
    if len(d) == 0:
        return [], 0.0
    med = float(np.median(d))
    idx = [int(i) + 1 for i in np.where((d > ratio * max(med, 1e-4)) & (d > floor))[0]]
    return idx, float(d.max() / max(med, 1e-4))


# ---------------------------------------------------------------- plots

def plot_series(series, dt, w=900, h=180, marks=()):
    im = Image.new("RGB", (w, h), (16, 16, 18))
    d = ImageDraw.Draw(im)
    allv = np.concatenate([v for v in series.values()])
    lo, hi = float(allv.min()), float(allv.max())
    if hi - lo < 1e-6:
        hi = lo + 1e-3
    n = max(len(v) for v in series.values())
    f = S.font(10)
    cols = [(240, 200, 80), (110, 190, 240), (240, 110, 110), (140, 220, 140)]
    for c, (name, v) in enumerate(series.items()):
        pts = [(4 + (w - 8) * k / max(1, n - 1), h - 14 - (h - 24) * (y - lo) / (hi - lo)) for k, y in enumerate(v)]
        d.line(pts, fill=cols[c % 4], width=1)
        d.text((6, 4 + 12 * c), name, font=f, fill=cols[c % 4])
    for k in marks:
        x = 4 + (w - 8) * k / max(1, n - 1)
        d.line([(x, 0), (x, h - 14)], fill=(235, 80, 70))
    d.text((w - 120, h - 12), "%.2f s, %.3f..%.3f" % (n * dt, lo, hi), font=f, fill=(140, 140, 140))
    return im


def plot_spectrum(series, dt, w=440, h=180, fmax=12.0):
    im = Image.new("RGB", (w, h), (16, 16, 18))
    d = ImageDraw.Draw(im)
    cols = [(240, 200, 80), (110, 190, 240), (240, 110, 110), (140, 220, 140)]
    f10 = S.font(10)
    specs = {k: spectrum(v, dt) for k, v in series.items()}
    amax = max(float(a[f <= fmax].max()) if (f <= fmax).any() else 0 for f, a in specs.values()) or 1
    for c, (name, (f, a)) in enumerate(specs.items()):
        m = f <= fmax
        pts = [(4 + (w - 8) * fi / fmax, h - 14 - (h - 24) * ai / amax) for fi, ai in zip(f[m], a[m])]
        if len(pts) > 1:
            d.line(pts, fill=cols[c % 4])
    for x0, x1 in ((0.5, 3.0),):
        d.rectangle([4 + (w - 8) * x0 / fmax, 0, 4 + (w - 8) * x1 / fmax, 4], fill=(90, 90, 120))
    for k in range(0, int(fmax) + 1, 2):
        d.text((4 + (w - 8) * k / fmax, h - 12), "%d" % k, font=f10, fill=(120, 120, 120))
    d.text((w - 70, 4), "Hz", font=f10, fill=(120, 120, 120))
    return im


# ---------------------------------------------------------------- sheets

def flicker_sheet(clip, regions, name="flicker"):
    series = {k: region_series(clip, r) for k, r in regions.items()}
    sh = S.Sheet("Flicker meter · " + name, "%d frames at dt %.4f s (%.1f s) · %s" % (len(clip), clip.dt, len(clip) * clip.dt, clip.source),
                 panel_w=900)
    sh.panel(plot_series(series, clip.dt), "relative luminance over time per region")
    sh.panel(plot_spectrum(series, clip.dt), "spectrum (bar = idle band 0.5-3 Hz)", width=440)
    fr = clip.frames[len(clip) // 2]
    ov = Image.fromarray((np.clip(fr, 0, 1) * 255).astype(np.uint8))
    dd = ImageDraw.Draw(ov)
    for k, (x0, y0, x1, y1) in regions.items():
        W, H = ov.size
        dd.rectangle([x0 * W, y0 * H, x1 * W, y1 * H], outline=(255, 220, 80))
        dd.text((x0 * W + 2, y0 * H + 2), k, fill=(255, 220, 80))
    sh.panel(ov, "regions on the middle frame", width=440)
    res = {}
    for k, v in series.items():
        fpk, apk = peak_frequency(v, clip.dt)
        amp = band_amplitude(v, clip.dt)
        res[k] = {"peak_hz": fpk, "peak_amp": apk, "mean": float(v.mean()), "idle_amp": amp}
        sh.check("fx.idle_flicker_amp", amp, label="%s idle 0.5-3 Hz amplitude" % k,
                 note="peak %.3f Hz, mean %.4f" % (fpk, v.mean()))
    names = list(series)
    if len(names) >= 2:
        r = correlation(series[names[0]], series[names[1]])
        res["correlation"] = r
        sh.check("fx.signal_correlation", r, label="corr %s / %s" % (names[0], names[1]))
    sh.data.update({"regions": regions, "series": {k: v.tolist() for k, v in series.items()}, "result": res})
    return sh, res


def flash_sheet(clip, name="flash"):
    worst, signs, times = flash_count(clip.frames, clip.dt)
    Y = np.array([float(color.rel_luminance(f).mean()) for f in clip.frames])
    sh = S.Sheet("Flash meter · " + name, "%d frames at dt %.4f s · %s" % (len(clip), clip.dt, clip.source), panel_w=900)
    sh.panel(plot_series({"frame mean rel. luminance": Y}, clip.dt, marks=[int(round(t / clip.dt)) for t in times]),
             "frame luminance; red = a flash (pair of opposing >= 25 %-area transitions)")
    sh.check("fx.flashes_per_s", worst, label="worst flashes in any 1 s", note="%d flashes in %.2f s" % (len(times), len(clip) * clip.dt))
    sh.data.update({"flash_times": times.tolist(), "worst_per_s": worst})
    return sh, worst


def pop_sheet(clip, regions=None, name="pop"):
    regions = regions or {"frame": (0, 0, 1, 1)}
    sh = S.Sheet("Pop meter · " + name, "%d frames at dt %.4f s · %s" % (len(clip), clip.dt, clip.source), panel_w=900)
    series, allpops = {}, {}
    for k, r in regions.items():
        Lser = []
        for fr in clip.frames:
            H, W = fr.shape[:2]
            sub = fr[int(r[1] * H):max(int(r[1] * H) + 1, int(r[3] * H)), int(r[0] * W):max(int(r[0] * W) + 1, int(r[2] * W))]
            Lser.append(float(color.srgb_to_oklab(sub)[..., 0].mean()))
        Lser = np.array(Lser)
        idx, worst = pops(Lser)
        series[k] = Lser
        allpops[k] = idx
        sh.check("fx.pop_jump_ratio", worst, label="%s largest step / median step" % k,
                 note="pops at frames %s" % idx[:10])
    sh.panel(plot_series(series, clip.dt, marks=sorted(set(i for v in allpops.values() for i in v))),
             "mean OKLab L per region; red = pop")
    sh.data.update({"pops": allpops})
    return sh, allpops


def sixpx_sheet(img, crops, px=6, scale=12, seed=1, key_path=None, name="sixpx"):
    """img: HxWx3 float. crops: {name: rect}. The sheet shows letters only; the key is written apart."""
    items = list(crops.items())
    rnd = random.Random(seed)
    rnd.shuffle(items)
    letters = "ABCDEFGHIJKLMNOP"
    cells = []
    key = {}
    H, W = img.shape[:2]
    for i, (k, (x0, y0, x1, y1)) in enumerate(items):
        sub = img[int(y0 * H):int(y1 * H), int(x0 * W):int(x1 * W)]
        im = S.to_image(sub)
        h = max(1, int(round(im.height * px / im.width)))
        small = im.resize((px, h), Image.BOX)
        cells.append((letters[i], small.resize((px * scale, h * scale), Image.NEAREST), small))
        key[letters[i]] = k
    sh = S.Sheet("Six-pixel sheet", "%d crops at %d px wide, shown x%d (nearest); letters only" % (len(cells), px, scale),
                 panel_w=px * scale)
    for L_, big, small in cells:
        canvas = Image.new("RGB", (big.width + small.width + 14, max(big.height, small.height)), (16, 16, 18))
        canvas.paste(big, (0, 0))
        canvas.paste(small, (big.width + 10, 0))
        sh.panel(canvas, L_, width=0)
    if key_path:
        os.makedirs(os.path.dirname(os.path.abspath(key_path)), exist_ok=True)
        with open(key_path, "w") as f:
            json.dump({"px": px, "key": key}, f, indent=1)
    sh.data["px"] = px
    return sh, key


# ---------------------------------------------------------------- CLI

def _rect(s):
    k, v = s.split("=")
    return k, tuple(float(x) for x in v.split(","))


def _clip(a):
    if a.video:
        return F.from_video(a.video, a.dt, max_w=a.max_w)
    return F.from_images(a.images, a.dt, max_w=a.max_w)


def main(argv=None):
    ap = argparse.ArgumentParser(prog="judge fx")
    ap.add_argument("meter", choices=["flicker", "flash", "pop", "sixpx"])
    ap.add_argument("--images", default="")
    ap.add_argument("--video", default="")
    ap.add_argument("--image", default="")
    ap.add_argument("--dt", type=float, default=1 / 60)
    ap.add_argument("--max-w", type=int, default=480)
    ap.add_argument("--region", action="append", default=[])
    ap.add_argument("--crop", action="append", default=[])
    ap.add_argument("--px", type=int, default=6)
    ap.add_argument("--out", required=True)
    a = ap.parse_args(argv)
    regions = dict(_rect(r) for r in a.region)
    if a.meter == "sixpx":
        img = np.asarray(Image.open(a.image).convert("RGB"), np.float32) / 255
        sh, _ = sixpx_sheet(img, dict(_rect(c) for c in a.crop), a.px, key_path=a.out + "_KEY_not_for_viewers.json")
    else:
        clip = _clip(a)
        if a.meter == "flicker":
            sh, _ = flicker_sheet(clip, regions or {"frame": (0, 0, 1, 1)})
        elif a.meter == "flash":
            sh, _ = flash_sheet(clip)
        else:
            sh, _ = pop_sheet(clip, regions or None)
    jpg, js = sh.write(a.out)
    for c in sh.checks:
        print("%-5s %-40s %s  %s" % ({True: "PASS", False: "FAIL", None: "n/a"}[c["pass"]], c["label"], S.fmt(c["value"]), c["note"]))
    print(jpg)
    return 0 if sh.passed else 1
