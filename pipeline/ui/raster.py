#!/usr/bin/env python3
"""raster.py - rasterise a Sunturn UI draw-list dump (docs/DATA_FORMATS.md section 9 "U") with PIL.

The dump is what the core's st::Ui put into FrameView::ui (st_sim `dump`, native/build/st_ui_preview).
Every command kind is drawn: rect, round_rect, line, arc, circle, image, text, clip_push / clip_pop.
Rendering is supersampled (default 3x) with premultiplied-alpha downsampling, so hairlines and arcs
look like they will in the engine, not like aliased PIL strokes.

Conventions shared with the core (st_ui.cpp) and the Unreal HUD:
  - canvas 1920 x 1080, origin top-left, +y down; colours sRGB 0..1 with straight alpha;
  - angles in degrees, 0 = +x, clockwise on screen; arcs and circle outlines are centred on the radius;
  - text: x is the left edge / centre / right edge by "align"; y is the top of the line box and the
    baseline sits 0.8 em below it; "ls" is extra spacing between glyphs (kerning is lost when ls != 0,
    as in the HUD);
  - fonts: <fonts>/<font>.ttf for font ids title, ui, hand, hand_lale (hand_lale falls back to hand);
  - images: <images>/<id>.png (tinted by the command colour, rotated by "ang"); a missing image is a
    labelled magenta box, exactly as the HUD draws it.

Usage:
  raster.py DUMP.json -o OUT.png [--fonts DIR] [--images DIR] [--backdrop night|dawn|day|blue|black|none|FILE]
            [--ss 3] [--scale 1.0]
"""
from __future__ import annotations

import argparse
import json
import math
import sys
from functools import lru_cache
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont

ROOT = Path(__file__).resolve().parents[2]
GAME_FONTS = ROOT / "Sunturn/Content/Sunturn/Data/fonts"
PROPOSED_FONTS = ROOT / "pipeline/ui/fonts"
CANVAS = (1920, 1080)


def rgba(c, ss_alpha=1.0):
    r, g, b, a = (list(c) + [1.0])[:4]
    to8 = lambda v: max(0, min(255, int(round(v * 255.0))))
    return (to8(r), to8(g), to8(b), to8(a * ss_alpha))


class Raster:
    def __init__(self, fonts: Path, images: Path | None, ss: int = 3):
        self.ss = ss
        self.fonts_dir = Path(fonts)
        self.images_dir = Path(images) if images else None
        self.W, self.H = CANVAS[0] * ss, CANVAS[1] * ss
        self.im = Image.new("RGBA", (self.W, self.H), (0, 0, 0, 0))
        self.clips: list[tuple[int, int, int, int]] = []
        self.missing_images: set[str] = set()

    # ---------------------------------------------------------------- resources
    @lru_cache(maxsize=64)
    def font(self, name: str, px: int) -> ImageFont.FreeTypeFont:
        for cand in (name, "hand" if name == "hand_lale" else None, "ui"):
            if cand and (self.fonts_dir / f"{cand}.ttf").exists():
                return ImageFont.truetype(str(self.fonts_dir / f"{cand}.ttf"), max(1, px))
        return ImageFont.load_default()

    @lru_cache(maxsize=64)
    def image(self, img_id: str):
        if self.images_dir is None:
            return None
        p = self.images_dir / f"{img_id}.png"
        if not p.exists():
            p = self.images_dir / f"{img_id}.jpg"
        if not p.exists():
            return None
        return Image.open(p).convert("RGBA")

    # ---------------------------------------------------------------- compositing
    def clip_box(self):
        x0, y0, x1, y1 = 0, 0, self.W, self.H
        for cx0, cy0, cx1, cy1 in self.clips:
            x0, y0, x1, y1 = max(x0, cx0), max(y0, cy0), min(x1, cx1), min(y1, cy1)
        return x0, y0, x1, y1

    def layer(self, box):
        """A transparent layer for the canvas region box = (x0, y0, x1, y1) (ss pixels)."""
        x0, y0, x1, y1 = box
        cx0, cy0, cx1, cy1 = self.clip_box()
        x0, y0 = max(int(math.floor(x0)), cx0), max(int(math.floor(y0)), cy0)
        x1, y1 = min(int(math.ceil(x1)), cx1), min(int(math.ceil(y1)), cy1)
        if x1 <= x0 or y1 <= y0:
            return None, (0, 0)
        return Image.new("RGBA", (x1 - x0, y1 - y0), (0, 0, 0, 0)), (x0, y0)

    def put(self, lay, origin):
        if lay is not None:
            self.im.alpha_composite(lay, dest=origin)

    # ---------------------------------------------------------------- commands
    def draw(self, cmd: dict):
        k = cmd.get("k")
        s = self.ss
        if k == "clip_push":
            x, y, w, h = (cmd.get(n, 0) * s for n in ("x", "y", "w", "h"))
            self.clips.append((int(x), int(y), int(x + w), int(y + h)))
            return
        if k == "clip_pop":
            if self.clips:
                self.clips.pop()
            return
        col = rgba(cmd.get("c", [1, 1, 1, 1]))
        if col[3] == 0 and k != "image":
            return
        if k in ("rect", "round_rect"):
            x, y, w, h = (cmd.get(n, 0) * s for n in ("x", "y", "w", "h"))
            th = cmd.get("th", 0) * s
            if w <= 0 or h <= 0:
                return
            lay, o = self.layer((x - 2, y - 2, x + w + 2, y + h + 2))
            if lay is None:
                return
            d = ImageDraw.Draw(lay)
            box = [x - o[0], y - o[1], x - o[0] + w - 1, y - o[1] + h - 1]
            if k == "rect":
                if th > 0:
                    d.rectangle(box, outline=col, width=max(1, int(round(th))))
                else:
                    d.rectangle(box, fill=col)
            else:
                r = min(cmd.get("r", 0) * s, w / 2, h / 2)
                if th > 0:
                    d.rounded_rectangle(box, radius=r, outline=col, width=max(1, int(round(th))))
                else:
                    d.rounded_rectangle(box, radius=r, fill=col)
            self.put(lay, o)
        elif k == "line":
            x0, y0, x1, y1 = (cmd.get(n, 0) * s for n in ("x", "y", "x2", "y2"))
            th = max(1.0, cmd.get("th", 1) * s)
            m = th + 2
            lay, o = self.layer((min(x0, x1) - m, min(y0, y1) - m, max(x0, x1) + m, max(y0, y1) + m))
            if lay is None:
                return
            ImageDraw.Draw(lay).line([(x0 - o[0], y0 - o[1]), (x1 - o[0], y1 - o[1])], fill=col, width=int(round(th)))
            self.put(lay, o)
        elif k in ("arc", "circle"):
            cx, cy, r = cmd.get("x", 0) * s, cmd.get("y", 0) * s, cmd.get("r", 0) * s
            th = cmd.get("th", 0) * s
            if r <= 0:
                return
            m = th + 3
            lay, o = self.layer((cx - r - m, cy - r - m, cx + r + m, cy + r + m))
            if lay is None:
                return
            d = ImageDraw.Draw(lay)
            lx, ly = cx - o[0], cy - o[1]
            if k == "circle" and th <= 0:
                d.ellipse([lx - r, ly - r, lx + r, ly + r], fill=col)
            else:
                w = max(1.0, th if th > 0 else s)
                R = r + w / 2.0  # PIL strokes inward from the box: centre the stroke on r
                bb = [lx - R, ly - R, lx + R, ly + R]
                if k == "circle":
                    d.ellipse(bb, outline=col, width=int(round(w)))
                else:
                    a0, a1 = cmd.get("a0", 0.0), cmd.get("a1", 0.0)
                    if a1 < a0:
                        a0, a1 = a1, a0
                    if a1 - a0 >= 360.0:
                        d.ellipse(bb, outline=col, width=int(round(w)))
                    elif a1 - a0 > 0.01:
                        start = a0 % 360.0
                        d.arc(bb, start, start + (a1 - a0), fill=col, width=int(round(w)))
            self.put(lay, o)
        elif k == "image":
            self.draw_image(cmd)
        elif k == "text":
            self.draw_text(cmd, col)

    def draw_image(self, cmd):
        s = self.ss
        x, y, w, h = (cmd.get(n, 0) * s for n in ("x", "y", "w", "h"))
        if w <= 0 or h <= 0:
            return
        img_id = cmd.get("img", "")
        src = self.image(img_id)
        lay, o = self.layer((x - w, y - h, x + 2 * w, y + 2 * h))
        if lay is None:
            return
        if src is None:
            self.missing_images.add(img_id)
            d = ImageDraw.Draw(lay)
            warn = (204, 51, 128, 204)
            d.rectangle([x - o[0], y - o[1], x - o[0] + w, y - o[1] + h], outline=warn, width=2 * s)
            d.line([(x - o[0], y - o[1]), (x - o[0] + w, y - o[1] + h)], fill=warn, width=2 * s)
            f = self.font("ui", int(14 * s))
            d.text((x - o[0] + 4 * s, y - o[1] + 4 * s), img_id, font=f, fill=warn)
            self.put(lay, o)
            return
        im = src.resize((max(1, int(round(w))), max(1, int(round(h)))), Image.LANCZOS)
        tint = cmd.get("c", [1, 1, 1, 1])
        arr = np.asarray(im).astype(np.float32)
        arr[..., 0] *= tint[0]
        arr[..., 1] *= tint[1]
        arr[..., 2] *= tint[2]
        arr[..., 3] *= tint[3] if len(tint) > 3 else 1.0
        im = Image.fromarray(np.clip(arr, 0, 255).astype(np.uint8), "RGBA")
        ang = cmd.get("ang", 0.0)
        if abs(ang) > 0.01:
            im = im.rotate(-ang, resample=Image.BICUBIC, expand=True)
        cx, cy = x + w / 2 - o[0], y + h / 2 - o[1]
        lay.alpha_composite(im, dest=(int(round(cx - im.width / 2)), int(round(cy - im.height / 2))))
        self.put(lay, o)

    def draw_text(self, cmd, col):
        s = self.ss
        text = cmd.get("s", "")
        if not text:
            return
        size = cmd.get("size", 32) * s
        f = self.font(cmd.get("font", "ui"), int(round(size)))
        ls = cmd.get("ls", 0.0) * s
        if abs(ls) < 0.05 * s:
            width = f.getlength(text)
            glyphs = None
        else:
            glyphs = [(ch, f.getlength(ch)) for ch in text]
            width = sum(a for _, a in glyphs) + ls * (len(glyphs) - 1)
        x, y = cmd.get("x", 0) * s, cmd.get("y", 0) * s
        align = cmd.get("align", "left")
        if align == "center":
            x -= width / 2
        elif align == "right":
            x -= width
        base = y + 0.8 * size
        m = size * 0.8
        lay, o = self.layer((x - m, y - m, x + width + m, y + size * 1.6 + m))
        if lay is None:
            return
        d = ImageDraw.Draw(lay)
        if glyphs is None:
            d.text((x - o[0], base - o[1]), text, font=f, fill=col, anchor="ls")
        else:
            pen = x
            for ch, adv in glyphs:
                d.text((pen - o[0], base - o[1]), ch, font=f, fill=col, anchor="ls")
                pen += adv + ls
        self.put(lay, o)

    # ---------------------------------------------------------------- output
    def result(self, scale: float = 1.0) -> Image.Image:
        """Downsample with premultiplied alpha (no dark fringes)."""
        a = np.asarray(self.im).astype(np.float32) / 255.0
        rgb, al = a[..., :3] * a[..., 3:4], a[..., 3:4]
        s = self.ss
        H, W = CANVAS[1], CANVAS[0]
        rgb = rgb.reshape(H, s, W, s, 3).mean(axis=(1, 3))
        al = al.reshape(H, s, W, s, 1).mean(axis=(1, 3))
        out = np.concatenate([np.where(al > 1e-6, rgb / np.maximum(al, 1e-6), 0.0), al], axis=2)
        img = Image.fromarray((np.clip(out, 0, 1) * 255.0 + 0.5).astype(np.uint8), "RGBA")
        if abs(scale - 1.0) > 1e-3:
            img = img.resize((int(W * scale), int(H * scale)), Image.LANCZOS)
        return img


# ---------------------------------------------------------------- backdrops
# Stand-ins for the game picture under the UI: quiet, painterly gradients with a distant skyline,
# a practical's glow and film grain. They are NOT game art; they only let the UI be judged "on the
# picture" (ART_DIRECTION 10: bone text on the picture with a soft halo).

BACKDROPS = {
    #           sky top        sky low        ground         skyline        glow colour     glow (x, y, r)
    "night": ((14, 20, 38), (36, 44, 70), (12, 13, 18), (18, 21, 32), (255, 179, 92), (0.63, 0.62, 0.20)),
    "dawn": ((70, 66, 112), (214, 160, 160), (40, 36, 44), (58, 50, 66), (255, 196, 160), (0.80, 0.70, 0.30)),
    "day": ((150, 176, 196), (228, 222, 204), (150, 138, 112), (176, 168, 150), (255, 246, 214), (0.25, 0.30, 0.45)),
    "blue": ((24, 36, 74), (70, 96, 150), (20, 22, 32), (30, 36, 56), (255, 190, 110), (0.70, 0.64, 0.18)),
    "black": None,
}


def backdrop(kind: str, size=CANVAS, seed: int = 7) -> Image.Image:
    W, H = size
    if kind == "black":
        return Image.new("RGB", size, (0, 0, 0))
    if kind not in BACKDROPS:
        p = Path(kind)
        return Image.open(p).convert("RGB").resize(size, Image.LANCZOS)
    top, low, ground, sky_line, glow_c, (gx, gy, gr) = BACKDROPS[kind]
    rng = np.random.default_rng(seed)
    y = np.linspace(0.0, 1.0, H)[:, None]
    horizon = 0.70
    t = np.clip(y / horizon, 0, 1) ** 1.6
    sky = (np.array(top)[None, None, :] * (1 - t[..., None]) + np.array(low)[None, None, :] * t[..., None])
    img = np.repeat(sky, W, axis=1)
    # distant skyline: rooftops, a tower, chimneys (value-noise silhouette)
    xs = np.arange(W)
    h = np.zeros(W)
    x = 0
    while x < W:
        w = int(rng.integers(60, 190))
        hh = rng.uniform(0.06, 0.15)
        roof = rng.random() < 0.5
        seg = np.arange(x, min(W, x + w))
        prof = hh + (0.025 * (1 - np.abs((seg - x) / max(1, w) * 2 - 1)) if roof else 0.0)
        h[seg] = prof
        if rng.random() < 0.25:
            cx = x + int(w * rng.uniform(0.2, 0.8))
            h[cx:cx + 10] = hh + rng.uniform(0.03, 0.05)
        x += w
    tower = int(W * 0.34)
    h[tower:tower + 46] = 0.27
    h[tower + 14:tower + 32] = 0.31
    h = np.convolve(h, np.ones(3) / 3, mode="same")
    line_y = (horizon - h) * H
    mask = (np.arange(H)[:, None] > line_y[None, :]).astype(np.float32)
    img = img * (1 - mask[..., None]) + np.array(sky_line)[None, None, :] * mask[..., None]
    # near ground and a street edge
    g = np.clip((y - 0.80) / 0.05, 0, 1)
    img = img * (1 - g[..., None]) + np.array(ground)[None, None, :] * g[..., None]
    # a practical's glow (a lantern), soft
    yy, xx = np.mgrid[0:H, 0:W]
    d2 = ((xx - gx * W) ** 2 + (yy - gy * H) ** 2) / (gr * H) ** 2
    glow = np.exp(-d2 * 3.0)[..., None]
    img = img + glow * (np.array(glow_c)[None, None, :] - img) * (0.55 if kind in ("night", "blue") else 0.3)
    # air: a little haze near the horizon, vignette, grain
    haze = np.exp(-((y - horizon) / 0.08) ** 2)[..., None]
    img = img + haze * (np.array(low)[None, None, :] - img) * 0.25
    vig = 1.0 - 0.35 * (((xx / W - 0.5) ** 2 + (yy / H - 0.5) ** 2) * 2.2)[..., None]
    img = img * np.clip(vig, 0.55, 1.0)
    img = img + rng.normal(0, 3.0, img.shape)
    out = Image.fromarray(np.clip(img, 0, 255).astype(np.uint8), "RGB")
    return out.filter(ImageFilter.GaussianBlur(1.2))


def render(dump_path: Path, out: Path, fonts: Path, images: Path | None, bg: str, ss: int = 3, scale: float = 1.0):
    data = json.loads(Path(dump_path).read_text(encoding="utf-8"))
    if "ui" in data and "cmds" not in data:
        data = data["ui"]
    r = Raster(fonts, images, ss)
    for cmd in data.get("cmds", []):
        r.draw(cmd)
    ui = r.result(scale)
    if bg == "none":
        ui.save(out)
    else:
        base = backdrop(bg, size=ui.size).convert("RGBA")
        base.alpha_composite(ui)
        base.convert("RGB").save(out)
    return r.missing_images, len(data.get("cmds", []))


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("dump")
    ap.add_argument("-o", "--out", required=True)
    ap.add_argument("--fonts", default=str(GAME_FONTS))
    ap.add_argument("--images", default=None)
    ap.add_argument("--backdrop", default="night")
    ap.add_argument("--ss", type=int, default=3)
    ap.add_argument("--scale", type=float, default=1.0)
    a = ap.parse_args()
    missing, n = render(Path(a.dump), Path(a.out), Path(a.fonts), Path(a.images) if a.images else None, a.backdrop, a.ss, a.scale)
    print(f"{a.out}: {n} commands" + (f", missing images: {', '.join(sorted(missing))}" if missing else ""))
    return 0


if __name__ == "__main__":
    sys.exit(main())
