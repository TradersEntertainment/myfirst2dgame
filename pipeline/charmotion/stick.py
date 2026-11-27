"""Fast stick-figure strips (PIL) of solved poses or core dumps: the animator's quick check before
any Blender render. Side view (camera on her right when she faces screen right), ground line, the
left limbs drawn darker (far side), the pole, the spring chains in colour.

    python -m charmotion.stick --preview /tmp/x.json --clip run --out strip.png [--n 12]
    python -m charmotion.stick --dump dump.json --out strip.png --t0 0 --t1 2 --n 16
"""
import argparse
import json

import numpy as np
from PIL import Image, ImageDraw

from . import qmath as Q

COL = {"far": (90, 90, 110), "near": (230, 225, 210), "body": (200, 200, 200), "pole": (190, 140, 70),
       "braid": (220, 80, 60), "coat": (90, 170, 230), "bag": (150, 200, 110), "astro": (230, 200, 60),
       "strand": (240, 120, 160)}


def classify(name):
    if name.startswith(("pole", "hood")):
        return "pole"
    if name.startswith("braid"):
        return "braid"
    if name.startswith("coat"):
        return "coat"
    if name.startswith("bag"):
        return "bag"
    if name.startswith("astro") or name.startswith("watch"):
        return "astro"
    if name.startswith("strand"):
        return "strand"
    if name.endswith("_l"):
        return "far_or_near_l"
    if name.endswith("_r"):
        return "far_or_near_r"
    return "body"


HIDE_COAT = False


def draw_frame(d, names, parents, P, ox, oy, scale, view_yaw, facing_right=True, width=3):
    """P: (n, 3) world positions. Projection: side view looking along +Z (scene camera)."""
    for j, p in enumerate(parents):
        if p < 0 or names[p] == "root":
            continue
        c = classify(names[j])
        if c.startswith("far_or_near"):
            side = c[-1]
            # facing screen right (yaw 90), her right side is toward the camera
            c = "near" if (side == "r") == facing_right else "far"
        if names[j].startswith(("index", "middle", "ring", "pinky", "thumb")) or "twist" in names[j]:
            continue
        a = P[p]
        b = P[j]
        if c in ("coat", "braid", "strand", "bag", "astro") and names[p] in ("pelvis", "head", "spine_02", "spine_05"):
            continue  # do not draw the offset from the parent to the chain root
        if c == "coat" and HIDE_COAT:
            continue
        if names[j] in ("pole_head", "hood"):
            c = "pole"
        w = width + (1 if c == "pole" else 0)
        d.line([(ox + a[0] * scale, oy - a[1] * scale), (ox + b[0] * scale, oy - b[1] * scale)], fill=COL[c], width=w)
    hj = names.index("head") if "head" in names else None
    if hj is not None:
        h = P[hj]
        r = 0.1 * scale
        d.ellipse([ox + h[0] * scale - r, oy - (h[1] + 0.09) * scale - r, ox + h[0] * scale + r, oy - (h[1] + 0.09) * scale + r], outline=COL["body"], width=2)


def strip(frames, names, parents, out, labels=None, cell=(190, 330), scale=165.0, follow=True, ghost=False, title=""):
    n = len(frames)
    W = cell[0] * n if not ghost else max(cell[0] * 4, int(scale * (frames[-1][:, 0].max() - frames[0][:, 0].min() + 1.2)))
    img = Image.new("RGB", (W, cell[1] + 18), (24, 24, 28))
    d = ImageDraw.Draw(img)
    gy = cell[1] - 14
    for k, P in enumerate(frames):
        if ghost:
            ox = 40 - frames[0][:, 0].min() * scale + 30
        else:
            ox = cell[0] * k + cell[0] / 2 - (P[names.index("pelvis"), 0] * scale if follow else 0)
        d.line([(cell[0] * k if not ghost else 0, gy), (cell[0] * (k + 1) if not ghost else W, gy)], fill=(70, 70, 70), width=1)
        draw_frame(d, names, parents, P, ox, gy, scale, 0)
        if labels and not ghost:
            d.text((cell[0] * k + 4, cell[1] + 2), labels[k], fill=(200, 200, 200))
    if title:
        d.text((4, 2), title, fill=(255, 255, 255))
    img.save(out)
    return img


def from_preview(path, clip, n, yaw=90.0, speed=None):
    js = json.load(open(path))
    names, parents = js["joints"], js["parents"]
    c = js["clips"][clip]
    fr = c["frames"]
    fps = c["fps"]
    idx = np.linspace(0, len(fr) - 1, n).round().astype(int) if n < len(fr) else np.arange(len(fr))
    R = Q.qyaw(yaw)
    out, labels = [], []
    for i in idx:
        A = np.array(fr[i])
        P = np.array([Q.qrot(R, a[:3]) for a in A])
        if speed:
            P[:, 0] += speed * i / fps
        out.append(P)
        labels.append("%d (%.3fs)" % (i, i / fps))
    return out, names, parents, labels


def from_dump(path, t0, t1, n):
    js = json.load(open(path))
    names = [j["name"] for j in js["joints"]]
    parents = [j["parent"] for j in js["joints"]]
    S = js["samples"]
    ts = np.array([s["t"] for s in S])
    want = np.linspace(t0, min(t1, ts[-1]), n)
    out, labels = [], []
    for w in want:
        i = int(np.argmin(np.abs(ts - w)))
        P = np.array([r[:3] for r in S[i]["j"]])
        out.append(P)
        labels.append("%.3fs" % ts[i])
    return out, names, parents, labels


def main(argv=None):
    ap = argparse.ArgumentParser()
    ap.add_argument("--preview")
    ap.add_argument("--dump")
    ap.add_argument("--clip", default="")
    ap.add_argument("--out", required=True)
    ap.add_argument("--n", type=int, default=12)
    ap.add_argument("--t0", type=float, default=0.0)
    ap.add_argument("--t1", type=float, default=99.0)
    ap.add_argument("--ghost", action="store_true")
    ap.add_argument("--speed", type=float, default=0.0)
    ap.add_argument("--no-coat", action="store_true")
    args = ap.parse_args(argv)
    global HIDE_COAT
    HIDE_COAT = args.no_coat
    if args.preview:
        fr, names, parents, labels = from_preview(args.preview, args.clip, args.n, speed=args.speed if args.ghost else None)
    else:
        fr, names, parents, labels = from_dump(args.dump, args.t0, args.t1, args.n)
    strip(fr, names, parents, args.out, labels, ghost=args.ghost, follow=not args.dump or True, title=args.clip)


if __name__ == "__main__":
    main()
