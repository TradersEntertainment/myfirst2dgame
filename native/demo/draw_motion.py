#!/usr/bin/env python3
"""draw_motion.py - pass J-2 (J4, "no statue"): the mannequin through one running jump, one standing jump, one
landing and one turn, before and after the motion layer, as film strips (one cell every 4 lab steps = 1/30 s).

    draw_motion.py --before <dump.json> --after <dump.json> --out previews/feel_lab/motion_before_after.png

Each dump is `feel_tool dump-motion` (native/demo/feel_tool.cpp): the mannequin's parts as the shell draws them
(base, size, roll; the play plane seen from the camera) and the dust glows. Before = the lab without the motion
layer (blocked poses), after = with it. Only the drawing is compared: the body under both is the same, step for
step (the play-through digests prove it)."""
import argparse
import json
import math

from PIL import Image, ImageDraw, ImageFont

BG = (246, 243, 237)
INK = (40, 38, 36)
FAINT = (150, 145, 138)
GROUND = (120, 112, 100)
TINTS = {0: (222, 214, 200), 1: (176, 168, 156), 2: (120, 104, 92), 3: (70, 60, 50), 4: (190, 150, 70), 5: (236, 231, 221),
         6: (90, 90, 96), 7: (200, 220, 230), 8: (230, 200, 120), 9: (110, 110, 120)}
OUTLINE = (60, 56, 52)

# (move index, first step, last step, cell step, the ground y the cells are drawn from)
STRIPS = [(0, 36, 84, 4, -0.46), (1, 18, 70, 4, -0.46), (2, 88, 140, 4, -0.46), (3, 46, 98, 4, -0.46)]
PX = 64.0            # pixels per metre
CELL_M = 1.25        # cell width in metres
Y_LO, Y_HI = -0.25, 3.15


def font(size):
    for name in ("DejaVuSans.ttf", "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf"):
        try:
            return ImageFont.truetype(name, size)
        except OSError:
            pass
    return ImageFont.load_default()


F12, F14, F18, F24 = font(12), font(14), font(18), font(24)


def draw_part(d, part, ox, oy, rx, gy):
    shape, tint, bx, by, _bz, w, h, roll = part
    r = math.radians(roll)
    ux, uy = -math.sin(r), math.cos(r)
    px, py = math.cos(r), math.sin(r)

    def p(x, y):
        return (ox + (x - rx) * PX, oy - (y - gy) * PX)

    col = TINTS.get(tint, (200, 200, 200))
    if shape == 2:
        cx, cy = bx + ux * h * 0.5, by + uy * h * 0.5
        c = p(cx, cy)
        rad = w * 0.5 * PX
        d.ellipse([c[0] - rad, c[1] - rad, c[0] + rad, c[1] + rad], fill=col, outline=OUTLINE)
        return
    hw = w * 0.5
    pts = [p(bx - px * hw, by - py * hw), p(bx + px * hw, by + py * hw), p(bx + px * hw + ux * h, by + py * hw + uy * h),
           p(bx - px * hw + ux * h, by - py * hw + uy * h)]
    d.polygon(pts, fill=col, outline=OUTLINE)


def draw_strip(img, d, frames, first, last, every, gy, x0, y0, label):
    sel = [f for f in frames if first <= f["step"] <= last and (f["step"] - first) % every == 0]
    h = (Y_HI - Y_LO) * PX
    d.text((x0, y0 - 18), label, fill=INK, font=F14)
    for i, f in enumerate(sel):
        cx0 = x0 + i * CELL_M * PX
        d.rectangle([cx0, y0, cx0 + CELL_M * PX, y0 + h], outline=(225, 220, 212))
        oy = y0 + h - (-Y_LO) * PX
        ox = cx0 + CELL_M * PX * 0.5
        rx = f["root"][0]
        # ground under her (her own ground: the frame's lowest support is drawn as the move's floor)
        d.line([(cx0, oy), (cx0 + CELL_M * PX, oy)], fill=GROUND, width=2)
        # dust first (behind)
        overlay = Image.new("RGBA", img.size, (0, 0, 0, 0))
        od = ImageDraw.Draw(overlay)
        for g in f.get("glows", []):
            kind, gx, gyy, size, inten = g
            if kind != 6:
                continue
            c = (ox + (gx - rx) * PX, oy - (gyy - gy) * PX)
            rad = size * 0.5 * PX
            a = int(max(0, min(255, inten * 300)))
            od.ellipse([c[0] - rad, c[1] - rad, c[0] + rad, c[1] + rad], fill=(150, 135, 115, a))
        img.alpha_composite(overlay)
        parts = sorted(f["parts"], key=lambda q: -q[4])     # far (larger z) first
        for q in parts:
            draw_part(d, q, ox, oy, rx, gy)
        d.text((cx0 + 3, y0 + 2), str(f["step"]), fill=FAINT, font=F12)
        d.text((cx0 + 3, y0 + h - 15), f["kind"], fill=FAINT, font=F12)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--before", required=True)
    ap.add_argument("--after", required=True)
    ap.add_argument("--out", required=True)
    a = ap.parse_args()
    before = json.load(open(a.before))["moves"]
    after = json.load(open(a.after))["moves"]
    ncell = max((s[2] - s[1]) // s[3] + 1 for s in STRIPS)
    row_h = (Y_HI - Y_LO) * PX + 30
    W = int(40 + ncell * CELL_M * PX + 40)
    H = int(110 + len(STRIPS) * (2 * row_h + 40) + 20)
    img = Image.new("RGBA", (W, H), BG + (255,))
    d = ImageDraw.Draw(img)
    d.text((30, 16), "Feel lab J4 (pass J-2): the mannequin before / after the motion layer - one cell every 4 steps (1/30 s)",
           fill=INK, font=F24)
    d.text((30, 52), "the same body under both (digests equal); after: poses blend over 6 steps, the take-off squash, the rise's stretch, "
           "the landing squash by impact, the lean, the turn as a yaw with the head leading, dust", fill=FAINT, font=F14)
    y = 110
    for (m, first, last, every, gy) in STRIPS:
        name = before[m]["name"]
        draw_strip(img, d, before[m]["frames"], first, last, every, gy, 40, y + 20, name + " - before (blocked poses)")
        y += row_h
        draw_strip(img, d, after[m]["frames"], first, last, every, gy, 40, y + 20, name + " - after")
        y += row_h + 40
    img.convert("RGB").save(a.out)
    print("wrote", a.out)


if __name__ == "__main__":
    main()
