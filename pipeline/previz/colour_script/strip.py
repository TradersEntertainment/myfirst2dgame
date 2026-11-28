"""The strip, the value strip and the strip checks of the colour script (v0).

Reads previews/colour_script/frames/CSxx.png (the unlabelled frames post.py wrote) and writes
  previews/colour_script/colour_script_strip_v1.jpg    2 rows x 8, story order, captions, a mean-L / colour bar
  previews/colour_script/colour_script_values_v1.jpg   the same frames as OKLab L only, and as five values
  previews/colour_script/checks_v1.json                every number below
Checks (QUALITY_BAR A-1, A-2; art-environment B2, B3), measured with the judge kit's own colour code and hue
statistics (pipeline/judge/color.py, frame.hue_stats; C > 0.03 is "chromatic"):
  adjacent   no two neighbours share BOTH key hue (dominant 30 deg band centres within 30 deg) and mean value
             (|dL| < 0.05); tested on the measured dominant hue and, separately, on the declared key colour
  night      every frame with mean L < 0.35 (the judge's night rule): >= 2 light hues each >= 1.5 % of the frame
             and no 30 deg band > 85 % of the chromatic pixels
Run from pipeline/:  /opt/sunturn/venv/bin/python -m previz.colour_script.strip
"""
import json
import os
import sys

import numpy as np
from PIL import Image, ImageDraw, ImageFont

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.dirname(os.path.dirname(HERE)))
from judge import color  # noqa: E402
from judge.frame import hue_stats, letterbox  # noqa: E402
from previz.colour_script import beats as B  # noqa: E402
from previz.colour_script import hourkeys as HK  # noqa: E402

ROOT = os.path.abspath(os.path.join(HERE, "..", "..", ".."))
OUT = os.path.join(ROOT, "previews", "colour_script")
FR = os.path.join(OUT, "frames")
FONT = "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf"


def hue_dist(a, b):
    d = abs(a - b) % 360
    return min(d, 360 - d)


def measure(b):
    rgb = np.asarray(Image.open(os.path.join(FR, b["id"] + ".png")).convert("RGB"), float) / 255.0
    top, bot = letterbox(rgb)
    rgb = rgb[top:bot]
    L, C, h = color.oklch(rgb)
    share, n_light, hist, band, clusters = hue_stats(C, h, L.size)
    dom = (band[0] + 15) % 360
    kL, kC, kh = HK.oklch_of(HK.hex_to_srgb(b["key_hex"]))
    chrom = C > 0.03
    return dict(id=b["id"], mean_L=float(L.mean()), p5_L=float(np.percentile(L, 5)),
                p98_L=float(np.percentile(L, 98)), chroma_mean=float(C.mean()), chroma_p99=float(np.percentile(C, 99)),
                chromatic_share=float(chrom.mean()), dominant_hue=float(dom), dominant_band_share=share,
                light_hues=n_light, light_hue_bins=["%d-%d" % (c[0] * 30, (c[-1] + 1) * 30) for c in clusters],
                key_hex=b["key_hex"], key_hue=kh, key_C=kC, night=bool(L.mean() < 0.35),
                target=list(b["mean_target"]),
                in_target=bool(b["mean_target"][0] - 1e-3 <= L.mean() <= b["mean_target"][1] + 1e-3))


def checks(ms):
    adj = []
    for a, b in zip(ms, ms[1:]):
        dL = abs(a["mean_L"] - b["mean_L"])
        same_dom = hue_dist(a["dominant_hue"], b["dominant_hue"]) < 30
        same_key = hue_dist(a["key_hue"], b["key_hue"]) < 30
        adj.append(dict(pair="%s-%s" % (a["id"], b["id"]), dL=round(dL, 3),
                        dom_hues=[round(a["dominant_hue"]), round(b["dominant_hue"])],
                        key_hues=[round(a["key_hue"]), round(b["key_hue"])],
                        fail_measured=bool(same_dom and dL < 0.05), fail_declared=bool(same_key and dL < 0.05)))
    night = []
    for m in ms:
        if m["night"]:
            night.append(dict(id=m["id"], light_hues=m["light_hues"], bins=m["light_hue_bins"],
                              band_share=round(m["dominant_band_share"], 3),
                              ok=bool(m["light_hues"] >= 2 and m["dominant_band_share"] <= 0.85)))
    return adj, night


def strip(ms, values=False):
    tw, th = 240, 135
    cap = 34
    cols = 8
    rows = (len(ms) + cols - 1) // cols
    W, H = cols * tw, rows * (th + cap + 10) + 30
    im = Image.new("RGB", (W, H), (16, 16, 18))
    d = ImageDraw.Draw(im)
    f = ImageFont.truetype(FONT, 11)
    fs = ImageFont.truetype(FONT, 10)
    d.text((6, 6), "GÜNDÖNDÜ · Saatli renk betiği v1 — taslak renk şeridi (16 vuruş, 7 Ekim → 14 Kasım 2004)" +
           ("  ·  yalnız değer (OKLab L)" if values else ""), font=f, fill=(210, 205, 195))
    for k, (b, m) in enumerate(zip(B.BEATS, ms)):
        x, y = (k % cols) * tw, 30 + (k // cols) * (th + cap + 10)
        fr = Image.open(os.path.join(FR, b["id"] + ".png")).convert("RGB").resize((tw, th), Image.LANCZOS)
        if values:
            a = np.asarray(fr, float) / 255.0
            L = color.oklch(a)[0]
            g = (np.clip(L, 0, 1) * 255).astype(np.uint8)
            fr = Image.fromarray(np.stack([g] * 3, -1))
        im.paste(fr, (x, y))
        # bar: width = mean L, colour = the key colour
        kc = tuple(int(255 * v) for v in HK.hex_to_srgb(b["key_hex"]))
        d.rectangle([x + 2, y + th + 2, x + 2 + int((tw - 4) * m["mean_L"]), y + th + 7],
                    fill=(int(m["mean_L"] * 255),) * 3 if values else kc)
        d.text((x + 3, y + th + 9), "%s  %s %s" % (b["id"], b["date"][8:10] + "." + b["date"][5:7], b["time"]),
               font=fs, fill=(220, 215, 205))
        d.text((x + 3, y + th + 21), "%s · L %.2f" % (b["face"], m["mean_L"]), font=fs, fill=(165, 160, 150))
    return im


def five_values(ms):
    tw, th = 160, 90
    im = Image.new("RGB", (8 * tw, 2 * th), (0, 0, 0))
    for k, b in enumerate(B.BEATS):
        fr = Image.open(os.path.join(FR, b["id"] + ".png")).convert("RGB").resize((tw, th), Image.LANCZOS)
        L = color.oklch(np.asarray(fr, float) / 255.0)[0]
        q = np.clip(np.floor(L / 0.2), 0, 4) * 0.25
        im.paste(Image.fromarray((np.stack([q] * 3, -1) * 255).astype(np.uint8)), ((k % 8) * tw, (k // 8) * th))
    return im


def main():
    ms = [measure(b) for b in B.BEATS]
    adj, night = checks(ms)
    strip(ms).save(os.path.join(OUT, "colour_script_strip_v1.jpg"), quality=92)
    v = strip(ms, values=True)
    fv = five_values(ms)
    canvas = Image.new("RGB", (v.width, v.height + fv.height + 10), (16, 16, 18))
    canvas.paste(v, (0, 0))
    canvas.paste(fv, ((v.width - fv.width) // 2, v.height + 5))
    canvas.save(os.path.join(OUT, "colour_script_values_v1.jpg"), quality=92)
    # the big frames, labelled (the CSxx.jpg post.py wrote), 4 x 4
    sheet = Image.new("RGB", (4 * 480, 4 * 270), (0, 0, 0))
    for k, bb in enumerate(B.BEATS):
        sheet.paste(Image.open(os.path.join(FR, bb["id"] + ".jpg")).convert("RGB"), ((k % 4) * 480, (k // 4) * 270))
    sheet.save(os.path.join(OUT, "colour_script_frames_v1.jpg"), quality=90)
    # the arc as a curve: mean L and mean chroma per act (P, I, II, III, IV)
    acts = {}
    for bb, m in zip(B.BEATS, ms):
        acts.setdefault(bb["act"], []).append(m)
    arc = {a: dict(beats=[m["id"] for m in v], mean_L=round(float(np.mean([m["mean_L"] for m in v])), 3),
                   chroma_p99=round(float(np.mean([m["chroma_p99"] for m in v])), 3)) for a, v in acts.items()}
    res = dict(frames=ms, adjacent=adj, night=night, arc=arc,
               summary=dict(adjacent_fail_measured=sum(a["fail_measured"] for a in adj),
                            adjacent_fail_declared=sum(a["fail_declared"] for a in adj),
                            night_frames=len(night), night_fail=sum(not n["ok"] for n in night),
                            mean_in_target=sum(m["in_target"] for m in ms)))
    with open(os.path.join(OUT, "checks_v1.json"), "w") as f:
        json.dump(res, f, indent=1, ensure_ascii=False)
    for m in ms:
        print("%s L %.3f %s C̄ %.3f dom h %3d (%.0f%%) lights %d %s key h %3d" % (
            m["id"], m["mean_L"], "in " if m["in_target"] else "OUT", m["chroma_mean"], m["dominant_hue"],
            100 * m["dominant_band_share"], m["light_hues"], m["light_hue_bins"], m["key_hue"]))
    for a in adj:
        print(a)
    for n in night:
        print(n)
    print(res["summary"])
    print(arc)


if __name__ == "__main__":
    main()
