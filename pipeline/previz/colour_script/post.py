"""Compose the colour-script frames from build.py's EXR passes; paint the far land and the sky; write the strip.

Per beat: near = sum over light groups of gain x pass (light adds, so a gain is the light's intensity);
exposure is set so that the median displayed L of the lime walls (object index 1) is the beat's `wall_L`
(ART_DIRECTION 5.4); a soft shoulder above linear 0.8 (a tone curve, the same for every frame; no LUT, no
grade). Behind the near set (alpha), the far land and the sky are painted in angle space from the vista
round's hour key of that date and hour (hourkeys.py): sky gradient horizon -> zenith, sea, island, plain,
ridge, flank, terraces, the quarter with its lit windows; stars at night; the sun at the first sunrise only.

Writes previews/colour_script/frames/CSxx.png (unlabelled, measured) and CSxx.jpg (labelled
"taslak renk şeridi"), and per-beat numbers to previews/colour_script/frames/CSxx.json.

Run from pipeline/:  /opt/sunturn/venv/bin/python -m previz.colour_script.post [--only CS01 ...]
"""
import argparse
import json
import math
import os
import sys

import numpy as np
from PIL import Image, ImageDraw, ImageFont

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.dirname(os.path.dirname(HERE)))
from previz.colour_script import beats as B  # noqa: E402
from previz.colour_script import exr  # noqa: E402
from previz.colour_script import hourkeys as HK  # noqa: E402

EXR = "/tmp/sunturn-colour/exr"
ROOT = os.path.abspath(os.path.join(HERE, "..", "..", ".."))
OUTD = os.path.join(ROOT, "previews", "colour_script", "frames")
FONT = "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf"
GROUPS = ("sun", "moon", "sky", "pools", "pract", "win")

# per-beat light balance (gain per group; 1.0 = build.py's energy), set by looking at the frames. The pools'
# gain is then solved so that the lime wall in the pool reads 0.75 L (ART_DIRECTION 5.4: "wall beside a lantern
# 0.65-0.80"), at night and dusk only (by day a pool lights nothing, ART 9.3).
GAINS = {
    "CS01": {"win": 0.35, "pract": 0.5},
    "CS02": {"pract": 0.35, "win": 0.6, "pools": 1.2},
    "CS05": {"win": 0.25, "pract": 0.4, "pools": 1.5},
    "CS06": {"pract": 0.4},
    "CS08": {"pract": 0.8},
    "CS09": {"pools": 2.0, "win": 0.4},
    "CS10": {"win": 0.3},
    "CS13": {"pract": 4.0, "win": 1.0},
    "CS14": {"pools": 1.5, "win": 0.3},
}
POOL_WALL_L = 0.75
SEAM_WALL_L = 0.85   # at a seam the two pools are the loudest thing (PREMISE_V3 4, ART 9). Tried 0.66: chroma fell (0.054-0.067), so 0.85 stays


def lin(c):
    return HK._lin(np.asarray(c, float))


def gam(c):
    return HK._gam(np.asarray(c, float))


def smooth(e0, e1, x):
    t = np.clip((x - e0) / (e1 - e0), 0, 1)
    return t * t * (3 - 2 * t)


def oklab_L(rgb):
    c = lin(rgb)
    l = np.cbrt(0.4122214708 * c[..., 0] + 0.5363325363 * c[..., 1] + 0.0514459929 * c[..., 2])
    m = np.cbrt(0.2119034982 * c[..., 0] + 0.6806995451 * c[..., 1] + 0.1073969566 * c[..., 2])
    s = np.cbrt(0.0883024619 * c[..., 0] + 0.2817188376 * c[..., 1] + 0.6299787005 * c[..., 2])
    return 0.2104542553 * l + 0.7936177850 * m - 0.0040720468 * s


def rays(cam, W, H):
    f = cam["focal"] / 36.0 * W
    j, i = np.meshgrid(np.arange(W) + 0.5 - W / 2, np.arange(H) + 0.5 - H / 2)
    x, y, z = j / f, np.ones_like(j), -i / f          # camera: x right, y forward, z up
    p = math.radians(cam["pitch"])
    y2, z2 = y * math.cos(p) - z * math.sin(p), y * math.sin(p) + z * math.cos(p)
    yaw = math.radians(cam["yaw"])
    ex = x * math.cos(yaw) + y2 * math.sin(yaw)
    ny = -x * math.sin(yaw) + y2 * math.cos(yaw)
    n = np.sqrt(ex * ex + ny * ny + z2 * z2)
    elev = np.degrees(np.arcsin(z2 / n))
    az = (np.degrees(np.arctan2(ex, ny)) + 180) % 360 - 180   # -180..180, 0 = north, +90 = east
    return elev, az


def noise1(az, seed, scale):
    r = np.random.RandomState(seed)
    k = np.arange(-200, 200)
    v = r.rand(k.size)
    return np.interp(az / scale, k, v)


def paint_backdrop(keys, cam, W, H, beat, sky):
    """sRGB HxWx3 painted in angle space. keys: col -> sRGB triple."""
    K = {k: np.asarray(v, float) for k, v in keys.items()}
    elev, az = rays(cam, W, H)
    # horizon colour by azimuth: west edge of a north frame = hW, ahead = hN, east edge = hE
    u = np.clip(az / 31.0, -1, 1)
    hor = np.where(u[..., None] < 0, K["hN"] * (1 + u[..., None]) - K["hW"] * u[..., None],
                   K["hN"] * (1 - u[..., None]) + K["hE"] * u[..., None])
    hor_l = lin(hor)
    zen_l = lin(K["zen"])
    t = smooth(0.0, 28.0, elev)[..., None] ** 0.75
    img = hor_l * (1 - t) + zen_l * t
    sa = sky["sun_alt"]
    # the sun's glow (only where the sun is near the frame and up or just below)
    if sa > -6 and beat["camera"] == "east":
        d = np.degrees(np.arccos(np.clip(
            np.cos(np.radians(elev)) * np.cos(np.radians(sa)) * np.cos(np.radians(az - sky["sun_az"])) +
            np.sin(np.radians(elev)) * np.sin(np.radians(sa)), -1, 1)))
        glow = lin(HK.hex_to_srgb("#FFD692"))
        g = (0.85 * np.exp(-d / 5.0) + 0.35 * np.exp(-d / 18.0))[..., None]
        img = img * (1 - g) + glow * g
        disc = (d < 0.30)[..., None]
        img = np.where(disc, lin(HK.hex_to_srgb("#FFF1D0")) * 1.6, img)
    # stars on a dark sky
    zen_L = float(oklab_L(K["zen"]))
    if zen_L < 0.30 and not beat.get("rain"):
        r = np.random.RandomState(11)
        n = int(220 * (0.30 - zen_L) / 0.12)
        ys, xs = r.randint(0, H, n), r.randint(0, W, n)
        amp = r.rand(n) ** 3 * 0.10 + 0.02
        for yy, xx, a in zip(ys, xs, amp):
            if elev[yy, xx] > 4:
                img[yy, xx] += a
    # far land, painted far -> near (angles in degrees; a north frame spans az -31..31)
    east = beat["camera"] == "east"

    def lay(top, col, mask=None):
        m = elev < top
        if mask is not None:
            m &= mask
        img[m] = lin(K[col])

    lay(np.full_like(az, -0.05), "sea", None)                      # the sea / far plain line under the horizon
    isl = 0.55 * np.clip(1 - ((az + 21) / 7.0) ** 2, 0, None) ** 0.5 - 0.05
    lay(isl, "isl", (az < -13) & (az > -29) & ~np.full_like(az, east, bool))
    if east:
        ridge = 1.05 + 0.25 * noise1(az, 3, 3.0) + 0.6 * smooth(118, 145, az)   # CANON: 1.05 deg at the sun
    else:
        ridge = 0.2 + 3.6 * smooth(-6, 40, az) + 0.35 * noise1(az, 3, 2.5)
        ridge = np.where(az < -6, -0.2, ridge)
    lay(ridge, "ridge")
    lay(np.full_like(az, -1.0), "plain")
    flank = np.where(az > -6, ridge - 1.0 - 0.3 * noise1(az, 5, 1.7), -1.2)
    lay(flank, "flank")
    terr = -1.0 + (1.4 * smooth(-25, 30, az) if not east else 0.9) + 0.25 * noise1(az, 7, 0.9)
    lay(terr, "terr")
    # the quarter: a roofline of small masses (steps of ~0.6 deg) with drawn chimneys and lit windows
    step = np.floor(az / 0.7)
    roof = -1.3 + (1.8 * smooth(-30, 30, az) if not east else 1.2) + 0.7 * noise1(step, 9, 1.0)
    if beat["camera"] != "belfry":   # looking west from the belfry, the quarter (north) is out of frame
        lay(roof, "qtr")
    frac = beat["windows"][0]
    if frac > 0 and beat["camera"] != "belfry":
        r = np.random.RandomState(5)
        n = int(1400 * frac)
        wx, wy = r.randint(0, W, n), r.randint(0, H, n)
        wl = lin(HK.hex_to_srgb(B.PRACT["window"])) * 0.55
        for yy, xx in zip(wy, wx):
            if elev[yy, xx] < roof[yy, xx] - 0.25 and elev[yy, xx] > roof[yy, xx] - 2.5:
                img[yy, xx] = wl
    return img


def shoulder(x):
    k = 0.8
    return np.where(x <= k, x, k + (1 - k) * (1 - np.exp(-(x - k) / (1 - k))))


def lum(c):
    return 0.2126 * c[..., 0] + 0.7152 * c[..., 1] + 0.0722 * c[..., 2]


def balance(beat, ch, A, wall, gains=None):
    """Light-group gains and exposure from the balance pass. Returns (gains, exposure, pool-wall L)."""
    pre = "ViewLayer."
    H, W = A.shape
    passes = {}
    for grp in GROUPS:
        nm = pre + "Combined_%s." % grp + pre + "Combined_%s." % grp
        if nm + "R" in ch:
            passes[grp] = np.stack([ch[nm + c] for c in "RGB"], -1)
    g = dict.fromkeys(GROUPS, 1.0)
    g.update(GAINS.get(beat["id"], {}))
    if gains:
        g.update(gains)

    amb = sum(g[k] * passes[k] for k in ("sun", "moon", "sky") if k in passes)
    Ya = lum(amb)
    wmed = float(np.median(Ya[wall])) if wall.sum() > 50 else float(np.median(Ya[A > 0.5]))
    expo0 = beat["wall_L"] ** 3 / max(wmed, 1e-9)   # the wall lit by the sky's hour only (sun, moon, dome)

    def expose(gg):
        near = sum(gg[k] * v for k, v in passes.items())
        return near, expo0

    pool_L = None
    if beat["pools"] and "pools" in passes and "pools" not in GAINS.get(beat["id"], {}) and \
            not (gains and "pools" in gains):
        P = lum(passes["pools"])
        lo, hi = 0.05, 12.0   # a pool may be at most 12x its authored power
        for _ in range(40):
            gg = dict(g, pools=math.sqrt(lo * hi))
            near, expo = expose(gg)
            m = wall & (gg["pools"] * P > 0.5 * lum(near))
            if m.sum() < 8:
                lo = gg["pools"]
                continue
            Lw = float(np.percentile(oklab_L(gam(shoulder(near[m] * expo))), 95))
            if Lw < (SEAM_WALL_L if "dikiş" in beat["face"] else POOL_WALL_L):
                lo = gg["pools"]
            else:
                hi = gg["pools"]
        g["pools"] = math.sqrt(lo * hi)
        pool_L = SEAM_WALL_L if "dikiş" in beat["face"] else POOL_WALL_L
    near, expo = expose(g)
    return g, expo, near, pool_L


def compose(beat, gains=None, final=False):
    pre = "ViewLayer."
    meta = json.load(open(os.path.join(EXR, beat["id"] + ".json")))
    ch = exr.read_exr(os.path.join(EXR, beat["id"] + ".exr"))
    A = ch[pre + "Combined." + pre + "Combined.A"]
    H, W = A.shape
    idx = ch[pre + "Object Index." + pre + "Object Index.X"]
    wall = np.abs(idx - 1) < 0.5
    g, expo, near, pool_L = balance(beat, ch, A, wall, gains)
    wmed = None
    with open(os.path.join(EXR, beat["id"] + "_balance.json"), "w") as f:
        json.dump(dict(gains=g, exposure=expo), f, indent=1)
    if final and os.path.exists(os.path.join(EXR, beat["id"] + "_final.exr")):
        fm = json.load(open(os.path.join(EXR, beat["id"] + "_final.json")))
        if all(abs(fm["gains_baked"].get(k, 1.0) - v) < 1e-6 * max(1, v) for k, v in g.items()):
            chf = exr.read_exr(os.path.join(EXR, beat["id"] + "_final.exr"))
            near = np.stack([chf[pre + "Combined." + pre + "Combined." + c] for c in "RGB"], -1)
            A = chf[pre + "Combined." + pre + "Combined.A"]
            meta["final"] = True
        else:
            print("  %s: the final render's baked gains differ from the balance; using the balance pass" % beat["id"])
    bg = paint_backdrop(meta["keys"], meta["camera"], W, H, beat, meta["sky"]) * float(beat.get("sky_gain", 1.0))
    out = near * expo + (1 - A[..., None]) * bg
    out = gam(shoulder(out))
    lb = meta["camera"].get("letterbox")
    if lb:
        vis = int(round(W / lb))
        m = (H - vis) // 2
        out[:m] = 0
        out[H - m:] = 0
    return out, dict(exposure=expo, gains=g, sky_desc=meta["sky_desc"], sky=meta["sky"], wall_mask=wall,
                     letterbox=lb, final=bool(meta.get("final")), pool_wall_L=pool_L)


def label(img8, beat, small=False):
    im = Image.fromarray(img8)
    d = ImageDraw.Draw(im)
    f = ImageFont.truetype(FONT, 10)
    txt = "taslak renk şeridi · %s" % beat["id"]
    W, H = im.size
    tw = d.textlength(txt, font=f)
    d.text((W - tw - 5, H - 14), txt, font=f, fill=(200, 196, 186))
    return im


def run(only=None, gains=None, final=False):
    os.makedirs(OUTD, exist_ok=True)
    res = {}
    for b in B.BEATS:
        if only and b["id"] not in only:
            continue
        if not os.path.exists(os.path.join(EXR, b["id"] + ".exr")):
            continue
        img, info = compose(b, gains, final)
        img8 = (np.clip(img, 0, 1) * 255 + 0.5).astype(np.uint8)
        Image.fromarray(img8).save(os.path.join(OUTD, b["id"] + ".png"))
        label(img8, b).save(os.path.join(OUTD, b["id"] + ".jpg"), quality=92)
        L = oklab_L(img8 / 255.0)
        lb = info["letterbox"]
        if lb:
            vis = int(round(img8.shape[1] / lb))
            m = (img8.shape[0] - vis) // 2
            L = L[m:img8.shape[0] - m]
        res[b["id"]] = dict(mean_L=float(L.mean()), exposure=info["exposure"], sky=info["sky_desc"],
                            gains=info["gains"], final=info["final"])
        print("%s mean L %.3f (target %.2f-%.2f) exposure %.3g pools x%.2f %s %s" % (
            b["id"], L.mean(), b["mean_target"][0], b["mean_target"][1], info["exposure"], info["gains"]["pools"],
            "FINAL" if info["final"] else "balance", info["sky_desc"]))
    return res


if __name__ == "__main__":
    ap = argparse.ArgumentParser()
    ap.add_argument("--only", nargs="*", default=None)
    ap.add_argument("--final", action="store_true")
    a = ap.parse_args()
    run(a.only, final=a.final)
