#!/usr/bin/env python3
"""make_stand_ins.py - stand-in images for the UI previews, drawn procedurally with PIL.

They are NOT game assets: grandfather's sketches (graphite on transparent ground with one wash of
the band the place needs, MECHANIC R11.3 / ART_DIRECTION 10), Lale's watercolour postcards and two
line icons for the bubble mechanism. They exist so the notebook and the journal can be judged as
pages with drawings on them, the way the art team's images will sit there; the ids are the UI image
ids of CORE_ARCHITECTURE 10 (sketch_<id>, postcard_<chapter>, icon_<name>).

Usage: /opt/sunturn/venv/bin/python pipeline/ui/make_stand_ins.py [--out pipeline/ui/images]
"""
from __future__ import annotations

import argparse
import math
import sys
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, ImageFilter

ROOT = Path(__file__).resolve().parents[2]
GRAPHITE = (52, 48, 46)


class Pencil:
    """Graphite lines with a hand's wobble, drawn twice like a quick sketch."""

    def __init__(self, size, seed):
        self.im = Image.new("RGBA", size, (0, 0, 0, 0))
        self.d = ImageDraw.Draw(self.im)
        self.rng = np.random.default_rng(seed)

    def line(self, pts, w=2.2, a=170, passes=2, wobble=1.4):
        pts = np.asarray(pts, dtype=float)
        for p in range(passes):
            # resample, then wobble each point a little
            seg = []
            for i in range(len(pts) - 1):
                n = max(2, int(np.linalg.norm(pts[i + 1] - pts[i]) / 6))
                for k in range(n):
                    seg.append(pts[i] + (pts[i + 1] - pts[i]) * k / n)
            seg.append(pts[-1])
            seg = np.array(seg)
            drift = np.cumsum(self.rng.normal(0, wobble * 0.35, seg.shape), axis=0)
            drift -= np.linspace(0, 1, len(seg))[:, None] * drift[-1]  # ends stay put
            seg = seg + drift * 0.6 + self.rng.normal(0, 0.25, seg.shape) * p
            alpha = int(a * (0.85 if p == 0 else 0.45))
            self.d.line([tuple(q) for q in seg], fill=GRAPHITE + (alpha,), width=max(1, int(round(w - 0.6 * p))), joint="curve")

    def arc(self, cx, cy, rx, ry, a0, a1, **kw):
        t = np.radians(np.linspace(a0, a1, max(6, int(abs(a1 - a0) / 6))))
        self.line(np.stack([cx + rx * np.cos(t), cy + ry * np.sin(t)], axis=1), **kw)

    def hatch(self, box, angle=60, gap=7, a=70, w=1.3):
        x0, y0, x1, y1 = box
        dx, dy = math.cos(math.radians(angle)), math.sin(math.radians(angle))
        L = (x1 - x0) + (y1 - y0)
        for k in np.arange(-L, L, gap):
            px, py = x0 + k, y0
            p0 = (px, py)
            p1 = (px + dx * L, py + dy * L)
            # clip to box crudely by sampling
            ts = np.linspace(0, 1, 60)
            xs, ys = p0[0] + (p1[0] - p0[0]) * ts, p0[1] + (p1[1] - p0[1]) * ts
            inside = (xs >= x0) & (xs <= x1) & (ys >= y0) & (ys <= y1)
            if inside.sum() < 2:
                continue
            idx = np.where(inside)[0]
            self.line([(xs[idx[0]], ys[idx[0]]), (xs[idx[-1]], ys[idx[-1]])], w=w, a=a, passes=1, wobble=0.6)


def wash(size, blobs, color, seed, strength=0.55):
    """A watercolour wash: soft blobs, a darker drying edge, paper grain."""
    W, H = size
    rng = np.random.default_rng(seed)
    m = np.zeros((H, W), np.float32)
    yy, xx = np.mgrid[0:H, 0:W]
    for (cx, cy, rx, ry) in blobs:
        n = rng.normal(0, 1, (H // 8 + 1, W // 8 + 1))
        n = np.asarray(Image.fromarray(((n - n.min()) / (np.ptp(n) + 1e-6) * 255).astype(np.uint8)).resize((W, H), Image.BICUBIC)) / 255.0
        d = ((xx - cx) / rx) ** 2 + ((yy - cy) / ry) ** 2 + (n - 0.5) * 0.7
        m = np.maximum(m, np.clip(1.0 - d, 0, 1))
    m = np.asarray(Image.fromarray((m * 255).astype(np.uint8)).filter(ImageFilter.GaussianBlur(3))) / 255.0
    edge = np.clip(m * (1 - m) * 4, 0, 1) ** 2 * 0.35
    grain = rng.normal(1.0, 0.08, (H, W))
    alpha = np.clip((np.clip(m * 1.4, 0, 1) * 0.75 + edge) * strength * grain, 0, 1)
    out = np.zeros((H, W, 4), np.uint8)
    out[..., :3] = color
    out[..., 3] = (alpha * 255).astype(np.uint8)
    return Image.fromarray(out, "RGBA")


def sketch_saatli(path: Path):
    """P: the workshop doorstep at sundown - his lantern on its bracket, the cat at a dish on the
    bakery step across the square - washed in honey."""
    W, H = 580, 460
    p = Pencil((W, H), 11)
    # ground and the far step
    p.line([(20, 380), (560, 384)], w=1.8, a=120)
    # the workshop door: jambs, a flat arch, planks, the step
    p.line([(90, 380), (92, 150)])
    p.line([(220, 380), (218, 150)])
    p.arc(155, 152, 64, 24, 180, 360)
    for x in (122, 154, 186):
        p.line([(x, 168), (x + 1, 372)], w=1.2, a=80, passes=1)
    p.line([(70, 380), (240, 380), (244, 396), (66, 398), (70, 380)], w=1.8)
    p.hatch((96, 175, 120, 372), angle=70, gap=8, a=55)
    # wall stones, a few
    for (x, y, w_) in ((250, 120, 60), (300, 170, 46), (240, 230, 52), (40, 120, 40), (30, 250, 44)):
        p.line([(x, y), (x + w_, y + 2)], w=1.1, a=70, passes=1)
    # the bracket: a bar out from the wall with a scroll, the chain
    p.line([(222, 112), (300, 112)], w=2.4)
    p.arc(244, 128, 16, 16, 180, 420, w=1.6, a=140)
    p.line([(292, 112), (292, 128)], w=1.6)
    # the lantern: cap, glass, base, ring
    p.arc(292, 132, 5, 5, 0, 360, w=1.4)
    p.line([(276, 150), (292, 137), (308, 150)], w=1.8)
    p.line([(278, 150), (278, 196), (306, 196), (306, 150), (278, 150)], w=1.8)
    p.line([(292, 150), (292, 196)], w=1.0, a=90, passes=1)
    p.line([(274, 196), (310, 196), (306, 204), (278, 204), (274, 196)], w=1.6)
    # across the square: the bakery step and the cat at her dish
    p.line([(390, 352), (548, 352), (548, 382)], w=1.6, a=130)
    p.arc(420, 352, 14, 4, 0, 360, w=1.2, a=120)  # the dish
    p.arc(468, 330, 22, 18, 150, 390, w=1.8)  # the cat's body
    p.arc(447, 312, 9, 9, 0, 360, w=1.6)  # head
    p.line([(441, 305), (443, 296), (447, 304)], w=1.3)
    p.line([(450, 304), (454, 296), (455, 306)], w=1.3)
    p.line([(489, 340), (506, 344), (512, 332)], w=1.5)  # tail
    p.line([(440, 318), (430, 346)], w=1.3, a=120)  # head bowed to the dish
    honey = (255, 179, 71)
    base = wash((W, H), [(292, 180, 70, 64), (250, 360, 150, 26), (440, 348, 70, 22)], honey, 3, 0.42)
    out = Image.alpha_composite(base, p.im)
    out.save(path)


def sketch_kapadokya(path: Path):
    """I: the field at the mouth of the side valley in the hour before dawn - a stool, a tea glass,
    the balloon's mouth held open over a straw fire, a limp cloth on a pole - washed in lavender."""
    W, H = 580, 460
    p = Pencil((W, H), 23)
    # far chimneys of tuff
    p.line([(0, 250), (60, 248), (80, 170), (96, 160), (112, 172), (128, 246), (210, 244), (226, 196), (240, 190), (254, 200),
            (268, 242), (580, 240)], w=1.4, a=90)
    p.line([(20, 380), (560, 376)], w=1.6, a=110)
    # the envelope lying, its mouth held open on a hoop
    p.arc(300, 300, 150, 70, 190, 350, w=1.9)
    p.line([(160, 324), (300, 372), (440, 320)], w=1.6, a=120)
    for k in (220, 260, 300, 340, 380):
        p.line([(k, 236 + abs(300 - k) * 0.25), (k + 6, 360 - abs(300 - k) * 0.1)], w=1.0, a=70, passes=1)
    p.arc(452, 318, 16, 34, 0, 360, w=1.8)  # the mouth
    # the straw fire under the mouth
    for dx in (-10, -2, 7):
        p.line([(470 + dx, 372), (474 + dx, 356), (468 + dx, 344), (476 + dx, 330)], w=1.2, a=130, passes=1)
    p.line([(452, 376), (496, 376)], w=1.5)
    # the stool and the tea glass
    p.line([(80, 318), (140, 318)], w=1.8)
    p.line([(86, 318), (78, 376)], w=1.5)
    p.line([(134, 318), (142, 376)], w=1.5)
    p.line([(110, 320), (110, 376)], w=1.2, a=110)
    p.line([(103, 316), (100, 300), (104, 290), (116, 290), (120, 300), (117, 316)], w=1.3)
    # the pole and the limp cloth
    p.line([(540, 376), (536, 170)], w=1.6)
    p.line([(536, 176), (518, 184), (514, 230), (522, 262)], w=1.4, a=130)
    p.line([(536, 178), (528, 212), (531, 250)], w=1.0, a=90, passes=1)
    lav = (180, 168, 240)
    base = wash((W, H), [(300, 300, 150, 70), (300, 214, 260, 30)], lav, 5, 0.38)
    Image.alpha_composite(base, p.im).save(path)


def watercolour_postcard(path: Path, sky_top, sky_low, land, shapes, seed, accents=()):
    W, H = 580, 400
    rng = np.random.default_rng(seed)
    y = np.linspace(0, 1, H)[:, None, None]
    img = np.array(sky_top)[None, None, :] * (1 - y) + np.array(sky_low)[None, None, :] * y
    img = np.repeat(img, W, axis=1).astype(np.float32)
    canvas = Image.fromarray(img.astype(np.uint8), "RGB").convert("RGBA")
    for poly, col, blur in shapes:
        layer = Image.new("RGBA", (W, H), (0, 0, 0, 0))
        jit = [(x + rng.normal(0, 1.2), y_ + rng.normal(0, 1.2)) for x, y_ in poly]
        ImageDraw.Draw(layer).polygon(jit, fill=tuple(col) + (215,))
        canvas = Image.alpha_composite(canvas, layer.filter(ImageFilter.GaussianBlur(blur)))
    for (cx, cy, r, col) in accents:
        layer = Image.new("RGBA", (W, H), (0, 0, 0, 0))
        ImageDraw.Draw(layer).ellipse([cx - r, cy - r, cx + r, cy + r], fill=tuple(col) + (220,))
        canvas = Image.alpha_composite(canvas, layer.filter(ImageFilter.GaussianBlur(1.0)))
    a = np.asarray(canvas).astype(np.float32)
    grain = rng.normal(0, 5.0, a.shape[:2])[..., None]
    fib = np.asarray(Image.fromarray((rng.random((H // 3, W // 3)) * 255).astype(np.uint8)).resize((W, H), Image.BICUBIC)).astype(np.float32)[..., None]
    a[..., :3] = a[..., :3] + grain + (fib - 128) * 0.05
    out = Image.fromarray(np.clip(a, 0, 255).astype(np.uint8), "RGBA").filter(ImageFilter.GaussianBlur(0.6))
    out.convert("RGB").save(path)


def postcards(out: Path):
    # Saatli at sundown: sea on the left, white houses, the clock tower
    houses = []
    x = 140
    rng = np.random.default_rng(4)
    while x < 580:
        w = int(rng.integers(50, 90))
        h = int(rng.integers(60, 110))
        houses.append(([(x, 300), (x, 300 - h), (x + w // 2, 300 - h - 18), (x + w, 300 - h), (x + w, 300)], (214, 206, 190), 1.2))
        x += w + 4
    watercolour_postcard(out / "postcard_prologue.png", (70, 84, 120), (236, 176, 110), (60, 60, 60),
                         [([(0, 250), (200, 246), (200, 400), (0, 400)], (58, 82, 110), 2.0)] + houses +
                         [([(300, 300), (300, 120), (318, 104), (336, 120), (336, 300)], (200, 190, 172), 1.0),
                          ([(0, 300), (580, 300), (580, 400), (0, 400)], (96, 84, 70), 2.0)], 9,
                         accents=[(318, 140, 7, (250, 236, 200)), (420, 250, 4, (255, 190, 110))])
    # Kapadokya at dawn: rose sky, tuff chimneys, three balloons
    chimneys = []
    for cx, h, w in ((60, 170, 70), (150, 120, 60), (430, 190, 80), (520, 140, 60), (250, 90, 50)):
        chimneys.append(([(cx - w // 2, 330), (cx - w // 5, 330 - h), (cx, 330 - h - 26), (cx + w // 5, 330 - h), (cx + w // 2, 330)],
                         (206, 170, 150), 1.4))
    watercolour_postcard(out / "postcard_kapadokya.png", (150, 140, 196), (250, 196, 190), (0, 0, 0),
                         chimneys + [([(0, 330), (580, 330), (580, 400), (0, 400)], (170, 140, 120), 2.0)], 12,
                         accents=[(330, 120, 18, (200, 90, 70)), (380, 160, 11, (230, 200, 120)), (290, 190, 8, (120, 140, 180))])


def icons(out: Path):
    for name in ("icon_bell", "icon_cup"):
        im = Image.new("RGBA", (192, 192), (0, 0, 0, 0))
        d = ImageDraw.Draw(im)
        c = (255, 255, 255, 255)
        if name == "icon_bell":
            d.arc([50, 40, 142, 150], 180, 360, fill=c, width=7)
            d.line([(50, 95), (40, 140), (152, 140), (142, 95)], fill=c, width=7, joint="curve")
            d.ellipse([86, 142, 106, 162], outline=c, width=6)
            d.line([(96, 22), (96, 40)], fill=c, width=7)
        else:
            d.line([(60, 60), (72, 150), (120, 150), (132, 60)], fill=c, width=7, joint="curve")
            d.arc([118, 80, 160, 124], 270, 90, fill=c, width=6)
            d.line([(40, 160), (152, 160)], fill=c, width=6)
            for x in (80, 96, 112):
                d.arc([x - 6, 20, x + 6, 52], 90, 270, fill=c, width=4)
        im.save(out / f"{name}.png")


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--out", default=str(ROOT / "pipeline/ui/images"))
    a = ap.parse_args()
    out = Path(a.out)
    out.mkdir(parents=True, exist_ok=True)
    sketch_saatli(out / "sketch_sat_doorstep.png")
    sketch_kapadokya(out / "sketch_kap_field.png")
    postcards(out)
    icons(out)
    print("stand-ins:", ", ".join(sorted(p.stem for p in out.glob("*.png"))))
    return 0


if __name__ == "__main__":
    sys.exit(main())
