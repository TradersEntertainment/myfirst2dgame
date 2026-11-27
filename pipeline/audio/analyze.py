#!/opt/sunturn/venv/bin/python
"""Measure and visualise the Sunturn recorded-style audio.

For every sound in sounds.json that has final files: duration, integrated LUFS and true peak (ffmpeg
ebur128), sample peak, leading silence, tail level, DC offset, and for loops the seam score (level and
spectral continuity across the wrap, click detection at the wrap point). Renders a spectrogram +
waveform PNG per file into /tmp/sunturn-audio/inspect/ (loops also get a zoom across the wrap point)
and contact sheets per category. Prints a QA table and writes /tmp/sunturn-audio/inspect/report.json.

  analyze.py                 everything
  analyze.py --only ID ...   some ids (prefix* allowed)
  analyze.py --no-images     numbers only
"""
from __future__ import annotations

import argparse
import json
import os
import sys

import numpy as np
from PIL import Image, ImageDraw, ImageFont
from scipy import signal

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import audiolib as al  # noqa: E402
from generate import final_files, load_sounds  # noqa: E402

INSPECT = "/tmp/sunturn-audio/inspect"
W, H = 900, 400

# ----------------------------------------------------------------------------- QA thresholds
LIMITS = {
    "music": {"lufs": (-18.0, 1.0), "tp_max": -1.0},
    "ambience": {"lufs": (-24.0, 1.0), "tp_max": -1.0},
    "loops": {"lufs": (-24.0, 1.0), "tp_max": -1.0},
    "sfx": {"peak": (-3.0, 0.2)},
}


def _lut():
    # perceptual-ish dark-blue -> magenta -> orange -> pale-yellow ramp (256 x 3)
    stops = np.array([[0, 0, 4], [40, 11, 84], [101, 21, 110], [159, 42, 99], [212, 72, 66], [245, 125, 21],
                      [250, 193, 39], [252, 255, 164]], float)
    xs = np.linspace(0, 1, len(stops))
    t = np.linspace(0, 1, 256)
    return np.stack([np.interp(t, xs, stops[:, i]) for i in range(3)], 1).astype(np.uint8)


LUT = _lut()


def font(sz):
    for p in ["/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf", "/usr/share/fonts/dejavu/DejaVuSans.ttf"]:
        if os.path.exists(p):
            return ImageFont.truetype(p, sz)
    return ImageFont.load_default()


def spectrogram_img(m: np.ndarray, w: int, h: int) -> Image.Image:
    nper = 2048 if len(m) > 4096 else 512
    f, t, z = signal.stft(m, al.SR, nperseg=nper, noverlap=nper * 3 // 4)
    mag = 20 * np.log10(np.abs(z) + 1e-9)
    # log-frequency rows from 30 Hz to 20 kHz
    rows = np.geomspace(30, 20000, h)[::-1]
    idx = np.clip(np.searchsorted(f, rows), 0, len(f) - 1)
    img = mag[idx]
    top = img.max()
    img = np.clip((img - (top - 90)) / 90, 0, 1)
    col = LUT[(img * 255).astype(np.uint8)]
    return Image.fromarray(col).resize((w, h), Image.BILINEAR)


def waveform_img(m: np.ndarray, w: int, h: int, marker: int | None = None) -> Image.Image:
    im = Image.new("RGB", (w, h), (18, 20, 28))
    d = ImageDraw.Draw(im)
    n = len(m)
    edges = np.linspace(0, n, w + 1).astype(int)
    for i in range(w):
        seg = m[edges[i]:max(edges[i + 1], edges[i] + 1)]
        lo, hi = float(seg.min()), float(seg.max())
        y0 = int((1 - (hi + 1) / 2) * (h - 1))
        y1 = int((1 - (lo + 1) / 2) * (h - 1))
        d.line([(i, y0), (i, y1)], fill=(120, 200, 255))
    for dbl in (-3, -12):  # reference lines
        a = 10 ** (dbl / 20)
        for s in (a, -a):
            y = int((1 - (s + 1) / 2) * (h - 1))
            d.line([(0, y), (w, y)], fill=(70, 70, 90))
    d.line([(0, h // 2), (w, h // 2)], fill=(60, 60, 60))
    if marker is not None:
        d.line([(marker, 0), (marker, h)], fill=(255, 80, 80), width=2)
    return im


def measure(path: str, cat: str, loop: bool) -> dict:
    x = al.load(path)
    r = al.ebur128(x)
    m = x.mean(axis=1)
    res = {"file": path, "duration_s": round(len(x) / al.SR, 3), "channels": int(x.shape[1]),
           "lufs": round(r["lufs"], 1) if np.isfinite(r["lufs"]) else None, "true_peak_db": round(r["true_peak_db"], 2),
           "sample_peak_db": round(al.peak_db(x), 2), "leading_silence_ms": round(al.leading_silence_ms(x), 1),
           "tail_db": round(al.rms_db(x[-int(0.02 * al.SR):]), 1), "dc": float(f"{float(np.abs(x.mean(axis=0)).max()):.2e}"),
           "rms_db": round(al.rms_db(x), 1)}
    if loop:
        res["seam"] = {k: float(v) for k, v in al.seam_metrics(x).items()}
    # crude "noisiness" = spectral flatness median (helps spot hiss where tone was asked)
    f, t, z = signal.stft(m, al.SR, nperseg=1024)
    p = np.abs(z) ** 2 + 1e-12
    res["flatness"] = round(float(np.median(np.exp(np.mean(np.log(p), 0)) / np.mean(p, 0))), 3)
    res["_x"] = x
    return res


def qa(s: dict, r: dict) -> list[str]:
    cat = s["category"]
    issues = []
    L = LIMITS[cat]
    if r["rms_db"] < -60:
        issues.append("silent")
    if r["sample_peak_db"] > -0.1:
        issues.append("clipped")
    if r["dc"] > 1e-3:
        issues.append(f"dc {r['dc']}")
    if "lufs" in L and (r["lufs"] is None or abs(r["lufs"] - L["lufs"][0]) > L["lufs"][1]):
        issues.append(f"lufs {r['lufs']}")
    if "tp_max" in L and r["true_peak_db"] > L["tp_max"]:
        issues.append(f"true peak {r['true_peak_db']}")
    if "peak" in L and abs(r["sample_peak_db"] - L["peak"][0]) > L["peak"][1]:
        issues.append(f"peak {r['sample_peak_db']}")
    if cat == "sfx":
        if r["leading_silence_ms"] >= 10:
            issues.append(f"lead {r['leading_silence_ms']} ms")
        if r["tail_db"] > -40:
            issues.append(f"tail {r['tail_db']} dB")
        mx = 0.65 if s["kind"] == "footsteps" else 4.05
        if r["duration_s"] > mx:
            issues.append(f"too long {r['duration_s']} s")
        if r["duration_s"] < (0.08 if s["kind"] == "footsteps" else 0.25):
            issues.append(f"too short {r['duration_s']} s")
    if cat == "music":
        want = float(s["duration_s"])
        if want >= 60 and r["duration_s"] < want * 0.85:
            issues.append(f"short {r['duration_s']} s of {want}")
        if r["tail_db"] > -45:
            issues.append(f"tail {r['tail_db']} dB")
    if cat in ("ambience", "loops"):
        lo, hi = (20, 30) if cat == "ambience" else (8, 15)
        if not lo <= r["duration_s"] <= hi:
            issues.append(f"length {r['duration_s']} s")
        if r["seam"]["score"] > 1.5:
            issues.append(f"seam {r['seam']['score']}")
        if r["seam"]["click_ratio"] > 2.0:
            issues.append(f"click {r['seam']['click_ratio']}")
    return issues


def render(s: dict, r: dict, issues: list[str]) -> str:
    x = r["_x"]
    m = x.mean(axis=1)
    im = Image.new("RGB", (W, H), (10, 10, 14))
    d = ImageDraw.Draw(im)
    f = font(14)
    head = 34
    loop = "seam" in r
    sw = W if not loop else W - 300
    im.paste(spectrogram_img(m, sw, 230), (0, head))
    im.paste(waveform_img(m, sw, H - head - 236), (0, head + 236))
    if loop:  # wrap zoom: last 0.5 s + first 0.5 s
        z = int(0.5 * al.SR)
        wrap = np.concatenate([m[-z:], m[:z]])
        im.paste(spectrogram_img(wrap, 296, 230), (W - 296, head))
        im.paste(waveform_img(wrap / max(1e-6, np.abs(wrap).max()), 296, H - head - 236, marker=148),
                 (W - 296, head + 236))
        d.text((W - 296, head + 2), "wrap: end | start", fill=(255, 220, 220), font=font(12))
    col = (255, 120, 120) if issues else (170, 255, 170)
    t1 = f"{os.path.basename(r['file'])}   {r['duration_s']} s  {r['channels']}ch  LUFS {r['lufs']}  TP {r['true_peak_db']}  pk {r['sample_peak_db']}"
    t2 = f"lead {r['leading_silence_ms']} ms  tail {r['tail_db']} dB  flat {r['flatness']}"
    if loop:
        sm = r["seam"]
        t2 += f"  seam {sm['score']} (lvl {sm['level_jump_db']} dB, spec x{sm['spec_ratio']}, click x{sm['click_ratio']})"
    if issues:
        t2 += "  !! " + "; ".join(issues)
    d.text((6, 2), t1, fill=(230, 230, 230), font=f)
    d.text((6, 18), t2, fill=col, font=font(12))
    os.makedirs(INSPECT, exist_ok=True)
    out = os.path.join(INSPECT, os.path.splitext(os.path.basename(r["file"]))[0] + ".png")
    im.save(out)
    return out


def contact_sheets(pngs: dict[str, list[str]]) -> list[str]:
    outs = []
    cols, tw, th = 3, 600, 267
    per = 15
    for cat, lst in pngs.items():
        for k in range(0, len(lst), per):
            chunk = lst[k:k + per]
            rows = (len(chunk) + cols - 1) // cols
            sheet = Image.new("RGB", (cols * tw, rows * th), (0, 0, 0))
            for i, p in enumerate(chunk):
                sheet.paste(Image.open(p).resize((tw, th), Image.LANCZOS), ((i % cols) * tw, (i // cols) * th))
            o = os.path.join(INSPECT, f"sheet_{cat}_{k // per + 1}.png")
            sheet.save(o)
            outs.append(o)
    return outs


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--only", nargs="+")
    ap.add_argument("--no-images", action="store_true")
    a = ap.parse_args()
    doc = load_sounds()
    report, pngs = [], {}
    for s in doc["sounds"]:
        if a.only and not any(s["id"] == p or (p.endswith("*") and s["id"].startswith(p[:-1])) for p in a.only):
            continue
        for p in final_files(s):
            if not os.path.exists(p):
                continue
            r = measure(p, s["category"], bool(s.get("loop")))
            iss = qa(s, r)
            if not a.no_images:
                pngs.setdefault(s["category"], []).append(render(s, r, iss))
            r.pop("_x")
            r["id"], r["issues"] = s["id"], iss
            report.append(r)
            sm = f" seam={r['seam']['score']}" if "seam" in r else ""
            print(f"{os.path.basename(p):36s} {r['duration_s']:7.2f}s lufs={r['lufs']} tp={r['true_peak_db']} "
                  f"lead={r['leading_silence_ms']}ms tail={r['tail_db']}{sm} {'!! ' + '; '.join(iss) if iss else 'ok'}")
    os.makedirs(INSPECT, exist_ok=True)
    json.dump(report, open(os.path.join(INSPECT, "report.json"), "w"), indent=1)
    if not a.no_images and not a.only:
        for o in contact_sheets(pngs):
            print("sheet:", o)
    bad = [r for r in report if r["issues"]]
    print(f"\n{len(report)} files, {len(bad)} with issues")


if __name__ == "__main__":
    main()
