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


def _noise1d(n, rng, scale, octaves=3):
    out = np.zeros(n)
    for o in range(octaves):
        k = max(2, int(n / (scale / (2 ** o))))
        pts = rng.normal(0, 1.0 / (2 ** o), k + 2)
        out += np.interp(np.linspace(0, k, n), np.arange(k + 2), pts)
    return out


class Painting:
    """A small watercolour: layers of washes with soft, uneven edges, granulation and paper."""

    def __init__(self, W, H, seed):
        self.W, self.H = W, H
        self.rng = np.random.default_rng(seed)
        self.img = np.zeros((H, W, 3), np.float32)

    def sky(self, top, mid, low, horizon):
        y = np.linspace(0, 1, self.H)[:, None]
        t = np.clip(y / horizon, 0, 1)
        a = np.where(t < 0.55, t / 0.55, 1.0)[..., None]
        b = np.clip((t - 0.55) / 0.45, 0, 1)[..., None]
        col = np.array(top) * (1 - a) + np.array(mid) * a
        col = col * (1 - b) + np.array(low) * b
        self.img[:] = np.repeat(col, self.W, axis=1)

    def streaks(self, y0, y1, color, n, alpha):
        lay = Image.new("L", (self.W, self.H), 0)
        d = ImageDraw.Draw(lay)
        for _ in range(n):
            cx, cy = self.rng.uniform(0, self.W), self.rng.uniform(y0, y1) * self.H
            w, h = self.rng.uniform(80, 220), self.rng.uniform(4, 10)
            d.ellipse([cx - w, cy - h, cx + w, cy + h], fill=255)
        self.blend(np.asarray(lay.filter(ImageFilter.GaussianBlur(6))) / 255.0 * alpha, color)

    def blend(self, mask, color, edge=0.0):
        m = np.clip(mask, 0, 1)[..., None]
        grain = self.rng.normal(1.0, 0.06, m.shape)
        col = np.array(color, np.float32)
        self.img = self.img * (1 - m * grain) + col * m * grain
        if edge > 0:  # the darker rim of a drying wash
            e = np.clip(m * (1 - m) * 4, 0, 1) ** 2 * edge
            self.img = self.img * (1 - e) + (col * 0.7) * e

    def ridge(self, base_y, amp, scale, color, soft=1.5, edge=0.25):
        x = np.arange(self.W)
        h = base_y * self.H + _noise1d(self.W, self.rng, scale) * amp
        yy = np.arange(self.H)[:, None]
        mask = (yy > h[None, :]).astype(np.float32)
        mask = np.asarray(Image.fromarray((mask * 255).astype(np.uint8)).filter(ImageFilter.GaussianBlur(soft))) / 255.0
        self.blend(mask, color, edge)
        return h

    def shape(self, poly, color, soft=0.8, edge=0.3, alpha=1.0):
        lay = Image.new("L", (self.W, self.H), 0)
        jit = [(x + self.rng.normal(0, 0.6), y + self.rng.normal(0, 0.6)) for x, y in poly]
        ImageDraw.Draw(lay).polygon(jit, fill=255)
        self.blend(np.asarray(lay.filter(ImageFilter.GaussianBlur(soft))) / 255.0 * alpha, color, edge)

    def ellipse(self, box, color, soft=0.8, alpha=1.0):
        lay = Image.new("L", (self.W, self.H), 0)
        ImageDraw.Draw(lay).ellipse(box, fill=255)
        self.blend(np.asarray(lay.filter(ImageFilter.GaussianBlur(soft))) / 255.0 * alpha, color, 0.2)

    def save(self, path):
        fib = np.asarray(Image.fromarray((self.rng.random((self.H // 2, self.W // 2)) * 255).astype(np.uint8))
                         .resize((self.W, self.H), Image.BICUBIC)).astype(np.float32)[..., None]
        img = self.img * (0.97 + (fib / 255.0) * 0.05)
        vig = np.ones((self.H, self.W, 1), np.float32)
        yy, xx = np.mgrid[0:self.H, 0:self.W]
        vig[..., 0] = 1.0 - 0.10 * (((xx / self.W - 0.5) ** 2 + (yy / self.H - 0.5) ** 2) * 3)
        out = Image.fromarray(np.clip(img * vig, 0, 255).astype(np.uint8), "RGB").filter(ImageFilter.GaussianBlur(0.5))
        out.save(path)


def postcards(out: Path):
    W, H = 580, 400
    # Saatli at sundown: the sea to the west, the town on its hill, the clock tower, cypresses
    p = Painting(W, H, 31)
    p.sky((92, 104, 140), (196, 160, 150), (240, 190, 120), 0.62)
    p.streaks(0.18, 0.45, (236, 200, 170), 7, 0.35)
    p.ridge(0.60, 6, 300, (118, 128, 150), 2.0, 0.1)  # far headland
    p.shape([(0, 0.63 * H), (W * 0.45, 0.63 * H), (W * 0.45, H), (0, H)], (86, 110, 136), 1.5, 0.0)  # the sea
    p.shape([(30, 0.655 * H), (210, 0.655 * H), (210, 0.66 * H), (30, 0.662 * H)], (246, 214, 160), 1.5, 0.0, 0.7)  # glitter
    # the hill rises from the shore (left) to the east (right); the town covers its slope
    hill_y = lambda x: 0.66 * H - (x - W * 0.30) * 0.20
    p.shape([(W * 0.26, 0.67 * H), (W * 0.30, hill_y(W * 0.30))] + [(x, hill_y(x) + 6 * math.sin(x / 37.0)) for x in np.linspace(W * 0.32, W, 14)]
            + [(W, H), (W * 0.26, H)], (138, 122, 98), 1.5, 0.3)
    rng = np.random.default_rng(5)
    houses = []
    for _ in range(70):
        x = rng.uniform(W * 0.33, W * 0.99)
        top = hill_y(x) - 6 + rng.uniform(0, 0.16 * H)
        w, h = rng.uniform(13, 26), rng.uniform(10, 20)
        houses.append((top, x, w, h))
    tx = W * 0.70
    p.shape([(tx, hill_y(tx) - 92), (tx + 20, hill_y(tx) - 92), (tx + 20, hill_y(tx) + 10), (tx, hill_y(tx) + 10)], (222, 210, 188), 0.6, 0.35)
    p.shape([(tx - 3, hill_y(tx) - 92), (tx + 10, hill_y(tx) - 106), (tx + 23, hill_y(tx) - 92)], (150, 96, 80), 0.6, 0.3)
    p.ellipse([tx + 5, hill_y(tx) - 84, tx + 15, hill_y(tx) - 74], (246, 236, 210), 0.5)
    for top, x, w, h in sorted(houses):
        p.shape([(x, top), (x + w, top), (x + w, top + h), (x, top + h)], (226, 216, 196), 0.6, 0.35)
        p.shape([(x + w * 0.62, top), (x + w, top), (x + w, top + h), (x + w * 0.62, top + h)], (170, 150, 140), 0.5, 0.0, 0.6)
        if rng.random() < 0.35:
            p.ellipse([x + w * 0.3, top + h * 0.4, x + w * 0.3 + 3, top + h * 0.4 + 4], (250, 200, 120), 0.4, 0.9)
    for cx in (W * 0.36, W * 0.385, W * 0.95):
        p.ellipse([cx - 6, hill_y(cx) - 40, cx + 6, hill_y(cx) + 14], (52, 62, 50), 1.0)
    p.ridge(0.86, 4, 200, (96, 84, 70), 1.5, 0.2)
    p.save(out / "postcard_prologue.png")

    # Kapadokya at dawn: lavender and rose, ridges of tuff, the chimneys, balloons far off
    p = Painting(W, H, 41)
    p.sky((132, 126, 178), (214, 168, 186), (246, 206, 184), 0.60)
    p.streaks(0.10, 0.40, (240, 206, 214), 6, 0.30)
    p.ridge(0.55, 14, 240, (176, 150, 168), 2.5, 0.1)
    p.ridge(0.62, 18, 180, (186, 150, 140), 2.0, 0.2)
    rng = np.random.default_rng(8)
    for cx, h, w in ((70, 120, 46), (110, 90, 36), (160, 140, 50), (410, 150, 54), (455, 110, 40), (520, 130, 46), (300, 80, 30)):
        base = 0.80 * H
        p.shape([(cx - w * 0.62, base), (cx - w * 0.2, base - h * 0.6), (cx - w * 0.14, base - h), (cx, base - h - 6), (cx + w * 0.14, base - h), (cx + w * 0.2, base - h * 0.6), (cx + w * 0.62, base)],
                (214, 178, 150), 0.8, 0.4)
        p.shape([(cx + w * 0.05, base - h + 4), (cx + w * 0.16, base - h), (cx + w / 2, base), (cx + w * 0.2, base)],
                (176, 136, 120), 0.8, 0.0, 0.6)
        p.ellipse([cx - w * 0.17, base - h - 10, cx + w * 0.17, base - h + 1], (122, 96, 86), 0.6)
    for bx, by, r, col in ((250, 120, 14, (176, 84, 70)), (330, 160, 9, (196, 160, 96)), (205, 185, 6, (112, 120, 150)),
                           (380, 95, 7, (150, 110, 90))):
        p.ellipse([bx - r, by - r * 1.15, bx + r, by + r * 0.9], col, 0.5)
        p.shape([(bx - r * 0.55, by + r * 0.85), (bx + r * 0.55, by + r * 0.85), (bx + r * 0.15, by + r * 1.25), (bx - r * 0.15, by + r * 1.25)],
                tuple(int(c * 0.8) for c in col), 0.4, 0.0)
        p.shape([(bx - 2, by + r * 1.3), (bx + 2, by + r * 1.3), (bx + 2, by + r * 1.6), (bx - 2, by + r * 1.6)], (70, 56, 50), 0.3, 0.0)
    p.ridge(0.84, 6, 200, (160, 128, 110), 1.5, 0.25)
    p.save(out / "postcard_kapadokya.png")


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
