#!/usr/bin/env python3
"""draw_motion.py - pass L (the living body): motion sheets and clips of the feel lab's figure, drawn from the
lab's own frame data (`feel_tool dump-sheets [--figure old|new]`: scripted inputs, the figure's parts as the shell
draws them, every 2nd lab step).

    draw_motion.py strips --dump <sheets.json> --out <dir> [--prefix strip_] [--silhouette]
        one PNG per strip (<prefix>1.png ..): consecutive moments left to right, 1/30 s apart (the idle 1/6 s),
        the figure as her parts over the ground she stands on, a faint onion skin of the two moments before,
        the same scale everywhere, no words: only a small frame index (the moment's number, 30 a second).
    draw_motion.py clips --dump <sheets.json> --out <dir> [--prefix clip_] [--other <sheets.json>]
        one MP4 per strip at 60 frames a second, real time (<prefix>1.mp4 ..), and a half-speed copy
        (<prefix>1_half.mp4); with --other the second figure moves beside the first (left: --other).

Shapes are drawn as the engine has them: a box and a cylinder are a rectangle, a sphere is an ellipse (base =
the bottom centre, size = width x length, roll in the play plane); far parts first. Nothing is typed here that
the lab did not compute. (Before pass L this file drew pass J-2's one-off before / after picture; its "before"
needed a binary of an old snapshot. The body as it was before pass L is now a flag of the lab itself:
`--figure old`.)"""
import argparse
import json
import math
import os
import subprocess

from PIL import Image, ImageDraw, ImageFont

SCALE = 130.0          # pixels per metre: she stands about 220 px tall (on a 1080p screen she is about 200)
SS = 2                 # supersampling
CELL_M = 1.8           # a cell's width in metres
MAX_W = 3200
PAD = 18

BG = (207, 200, 188)
GROUND = (86, 78, 68)
TICK = (128, 119, 106)
INDEX = (120, 112, 100)
ONION = [(190, 182, 169), (198, 191, 178)]     # one and two moments before
WORLD = (226, 220, 208)
WORLD_EDGE = (168, 160, 147)
# (the far limbs are drawn in shade, well off the paper's tone: a far arm's gesture must read at 200 px)
# LabTint: 0 body, 1 body far, 2 coat, 3 pole, 4 brass, 5 chalk, 6 iron, 7 glass, 8 polish, 9 pigeon, 10 dark, 11 scarf
TINTS = {0: (246, 240, 228), 1: (190, 180, 163), 2: (66, 60, 56), 3: (124, 92, 58), 4: (214, 170, 78), 5: (232, 227, 217),
         6: (94, 90, 85), 7: (233, 238, 240), 8: (246, 231, 190), 9: (142, 140, 143), 10: (50, 43, 39), 11: (152, 44, 48)}
EDGE = {0: (150, 140, 124), 1: (126, 116, 100), 5: (168, 160, 147), 7: (150, 160, 166), 8: (176, 160, 110)}
BLACK = (18, 16, 15)


def font(size):
    for name in ("DejaVuSans.ttf", "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf"):
        try:
            return ImageFont.truetype(name, size)
        except OSError:
            pass
    return ImageFont.load_default()


def part_polygon(part, to_px):
    """The outline of one engine shape in pixels."""
    shape, _tint, bx, by, _bz, w, h, roll = part[:8]
    r = math.radians(roll)
    ux, uy = -math.sin(r), math.cos(r)       # the shape's up axis
    px, py = math.cos(r), math.sin(r)        # across it
    hw = w * 0.5
    if shape == 2:
        cx, cy = bx + ux * h * 0.5, by + uy * h * 0.5
        hh = h * 0.5
        pts = []
        for i in range(30):
            a = 2.0 * math.pi * i / 30.0
            ex, ey = math.cos(a) * hw, math.sin(a) * hh
            pts.append(to_px(cx + px * ex + ux * ey, cy + py * ex + uy * ey))
        return pts
    return [to_px(bx - px * hw, by - py * hw), to_px(bx + px * hw, by + py * hw),
            to_px(bx + px * hw + ux * h, by + py * hw + uy * h), to_px(bx - px * hw + ux * h, by - py * hw + uy * h)]


def draw_figure(d, parts, to_px, flat=None):
    """Far parts first (larger z), the list's order among equals. flat: one colour for all (onion skin, silhouette)."""
    for q in sorted(parts, key=lambda q: -q[4]):
        pts = part_polygon(q, to_px)
        if flat is not None:
            d.polygon(pts, fill=flat)
        else:
            tint = q[1]
            d.polygon(pts, fill=TINTS.get(tint, (200, 200, 200)), outline=EDGE.get(tint))


def draw_dust(img, glows, to_px, k):
    """Dust: pale puffs, blended over what is there (a faded puff hides nothing)."""
    for g in glows:
        kind, gx, gy, size, inten = g[:5]
        a = max(0.0, min(1.0, inten * 2.0))
        if kind != 6 or a < 0.03:
            continue
        c = to_px(gx, gy)
        rad = max(2, int(size * 0.5 * k))
        puff = Image.new("RGBA", (2 * rad + 2, 2 * rad + 2), (0, 0, 0, 0))
        ImageDraw.Draw(puff).ellipse([0, 0, 2 * rad, 2 * rad], fill=(236, 232, 224, int(255 * a)))
        img.paste(puff, (int(c[0]) - rad, int(c[1]) - rad), puff)


def draw_glows(d, glows, to_px, k):
    for g in glows:
        kind, gx, gy, size, inten = g[:5]
        c = to_px(gx, gy)
        if kind in (0, 1):  # a flame (a lamp's, the pole's): its own colour
            r, g2, b = g[5], g[6], g[7]
            col = (int(255 * min(1.0, r)), int(255 * min(1.0, 0.25 + 0.75 * g2)), int(255 * min(1.0, 0.15 + 0.6 * b)))
            rad = max(size * 0.5, 0.055) * k
            halo = tuple(int(0.55 * BG[i] + 0.45 * col[i]) for i in range(3))
            d.ellipse([c[0] - rad * 1.7, c[1] - rad * 1.7, c[0] + rad * 1.7, c[1] + rad * 1.7], fill=halo)
            d.ellipse([c[0] - rad, c[1] - rad, c[0] + rad, c[1] + rad], fill=col)
        elif kind == 4:       # the flash on a struck spot
            rad = max(size * 0.5, 0.05) * k
            d.ellipse([c[0] - rad, c[1] - rad, c[0] + rad, c[1] + rad], fill=(255, 246, 214))


def draw_ground(d, collision, to_px, x0, x1, y0, y1, k):
    """The floors and walls of the strip inside a window, with a tick every half metre of the world."""
    for ax, ay, bx, by in collision:
        if max(ax, bx) < x0 or min(ax, bx) > x1 or max(ay, by) < y0 or min(ay, by) > y1:
            continue
        if abs(ay - by) < 1e-4:
            lo, hi = max(min(ax, bx), x0), min(max(ax, bx), x1)
            if hi <= lo:
                continue
            a, b = to_px(lo, ay), to_px(hi, ay)
            d.line([a, b], fill=GROUND, width=max(2, int(0.018 * k)))
            t = math.ceil(lo * 2.0 - 1e-6) / 2.0
            while t <= hi + 1e-6:
                p = to_px(t, ay)
                long_tick = abs(t - round(t)) < 1e-6
                d.line([p, (p[0], p[1] + (0.07 if long_tick else 0.04) * k)], fill=TICK, width=max(1, int(0.010 * k)))
                t += 0.5
        elif abs(ax - bx) < 1e-4 and x0 <= ax <= x1:
            lo, hi = max(min(ay, by), y0), min(max(ay, by), y1)
            if hi > lo:
                d.line([to_px(ax, lo), to_px(ax, hi)], fill=GROUND, width=max(2, int(0.018 * k)))


def draw_world(d, statics, world, to_px, x0, x1):
    for q in sorted(list(statics) + list(world), key=lambda q: -q[4]):
        if q[2] < x0 - 0.4 or q[2] > x1 + 0.4:
            continue
        tint = q[1]
        fill = WORLD if tint in (5, 7) else TINTS.get(tint, WORLD)
        d.polygon(part_polygon(q, to_px), fill=fill, outline=WORLD_EDGE if tint in (5, 7) else None)


def picked(seg):
    first, last, every = seg["show"]
    return [f for f in seg["frames"] if first <= f["step"] <= last and (f["step"] - first) % every == 0]


def layout(strip):
    """Cells per row and the rows of every segment (a segment begins on a new row)."""
    cell = CELL_M * SCALE
    total = sum(len(picked(s)) for s in strip["segments"])
    mean_h = sum((s["height"] + 0.3) * len(picked(s)) for s in strip["segments"]) / max(total, 1) * SCALE
    cols = int(min((MAX_W - 2 * PAD) // cell, max(6, round(math.sqrt(total * mean_h / cell * 1.35)))))
    rows = []
    for s in strip["segments"]:
        sel = picked(s)
        for i in range(0, len(sel), cols):
            rows.append((s, sel[i:i + cols], i))
    return cols, rows


def draw_strip(data, strip, silhouette=False, boxes=None):
    cols, rows = layout(strip)
    cell = CELL_M * SCALE
    w = int(2 * PAD + cols * cell)
    h = int(2 * PAD + sum((s["height"] + 0.3) * SCALE + 10 for s, _, _ in rows))
    img = Image.new("RGB", (w * SS, h * SS), (255, 255, 255) if silhouette else BG)
    d = ImageDraw.Draw(img)
    k = SCALE * SS
    f_idx = font(11 * SS)
    y = PAD
    for seg, sel, start in rows:
        row_h = (seg["height"] + 0.3) * SCALE
        all_sel = picked(seg)
        for j, fr in enumerate(sel):
            cx = PAD + (j + 0.5) * cell
            base = y + seg["height"] * SCALE          # the pixel row of the segment's floor
            rx = fr["root"][0]

            def to_px(x, yy, cx=cx, base=base, rx=rx, by=seg["base_y"]):
                return ((cx + (x - rx) * SCALE) * SS, (base - (yy - by) * SCALE) * SS)

            x0, x1 = rx - CELL_M * 0.5, rx + CELL_M * 0.5
            if boxes is not None:
                boxes.append([strip["segments"].index(seg), fr["step"] // 4, int(cx - cell * 0.5), int(y), int(cx + cell * 0.5), int(y + row_h)])
            if not silhouette:
                draw_ground(d, data["collision"], to_px, x0, x1, seg["base_y"] - 0.25, seg["base_y"] + seg["height"], k)
                draw_world(d, data["statics"], fr.get("world", []), to_px, x0, x1)
                # the onion skin: the two moments before, where they were
                idx = start + j
                for back in (2, 1):
                    if idx - back >= 0:
                        draw_figure(d, all_sel[idx - back]["parts"], to_px, flat=ONION[back - 1])
                near = [g for g in fr.get("glows", []) if x0 - 0.2 <= g[1] <= x1 + 0.2]
                draw_dust(img, near, to_px, k)
                draw_figure(d, fr["parts"], to_px)
                draw_glows(d, near, to_px, k)
                d.text(((cx - cell * 0.5 + 4) * SS, (y + 2) * SS), str(fr["step"] // 4), fill=INDEX, font=f_idx)
            else:
                d.line([to_px(x0, seg["base_y"]), to_px(x1, seg["base_y"])], fill=(170, 170, 170), width=SS)
                draw_figure(d, fr["parts"], to_px, flat=BLACK)
        y += row_h + 10
    return img.resize((w, h), Image.LANCZOS)


def cmd_strips(a):
    data = json.load(open(a.dump))
    os.makedirs(a.out, exist_ok=True)
    for i, strip in enumerate(data["strips"]):
        boxes = [] if a.boxes else None
        img = draw_strip(data, strip, a.silhouette, boxes)
        path = os.path.join(a.out, "%s%d.png" % (a.prefix, i + 1))
        img.save(path)
        if boxes is not None:
            json.dump(boxes, open(os.path.join(a.out, "%s%d.boxes.json" % (a.prefix, i + 1)), "w"))
        print("wrote", path, img.size)


# ---- clips ----
CLIP_W, CLIP_H, CLIP_SCALE = 960, 540, 118.0


def render_clip_frame(data, seg, fr, cam_x, other=None, other_seg=None):
    img = Image.new("RGB", (CLIP_W * SS, CLIP_H * SS), BG)
    d = ImageDraw.Draw(img)
    k = CLIP_SCALE * SS
    base = CLIP_H - 62
    view_w = CLIP_W / CLIP_SCALE
    panes = [(0.0, fr, seg)]
    if other is not None:
        panes = [(-CLIP_W * 0.25, other, other_seg), (CLIP_W * 0.25, fr, seg)]
    for shift, f, s in panes:
        def to_px(x, yy, shift=shift, by=s["base_y"]):
            return ((CLIP_W * 0.5 + shift + (x - cam_x) * CLIP_SCALE) * SS, (base - (yy - by) * CLIP_SCALE) * SS)

        half = view_w * (0.25 if other is not None else 0.5)
        x0, x1 = cam_x - half, cam_x + half
        draw_ground(d, data["collision"], to_px, x0, x1, s["base_y"] - 0.4, s["base_y"] + 4.2, k)
        draw_world(d, data["statics"], f.get("world", []), to_px, x0 + 0.4, x1 - 0.4)
        draw_dust(img, f.get("glows", []), to_px, k)
        draw_figure(d, f["parts"], to_px)
        draw_glows(d, f.get("glows", []), to_px, k)
    if other is not None:
        d.rectangle([(CLIP_W * 0.5 - 2) * SS, 0, (CLIP_W * 0.5 + 2) * SS, CLIP_H * SS], fill=BG)
        d.line([(CLIP_W * 0.5 * SS, 0), (CLIP_W * 0.5 * SS, CLIP_H * SS)], fill=TICK, width=SS)
    return img.resize((CLIP_W, CLIP_H), Image.BILINEAR)


def encode(frames, path, rate):
    cmd = ["ffmpeg", "-y", "-loglevel", "error", "-f", "rawvideo", "-pix_fmt", "rgb24", "-s", "%dx%d" % (CLIP_W, CLIP_H), "-r", str(rate), "-i", "-",
           "-c:v", "libx264", "-pix_fmt", "yuv420p", "-crf", "23", "-preset", "slow", "-r", "60", path]
    p = subprocess.Popen(cmd, stdin=subprocess.PIPE)
    for im in frames:
        p.stdin.write(im.tobytes())
    p.stdin.close()
    if p.wait() != 0:
        raise SystemExit("ffmpeg failed for " + path)


def cmd_clips(a):
    data = json.load(open(a.dump))
    other = json.load(open(a.other)) if a.other else None
    os.makedirs(a.out, exist_ok=True)
    for i, strip in enumerate(data["strips"]):
        images = []
        for si, seg in enumerate(strip["segments"]):
            first, last, _every = seg["show"]
            frames = [f for f in seg["frames"] if first <= f["step"] <= last]
            oseg = other["strips"][i]["segments"][si] if other else None
            oframes = {f["step"]: f for f in oseg["frames"]} if oseg else {}
            cam = None
            for f in frames:
                # the camera follows her feet, eased (it never follows the arc)
                target = f["root"][0]
                cam = target if cam is None else cam + (target - cam) * 0.12
                of = oframes.get(f["step"])
                images.append(render_clip_frame(data, seg, f, cam, of, oseg if of is not None else None))
            if images:
                images.extend([images[-1]] * 20)     # a breath between the moves
        path = os.path.join(a.out, "%s%d.mp4" % (a.prefix, i + 1))
        encode(images, path, 60)
        if not a.no_half:
            encode(images, os.path.join(a.out, "%s%d_half.mp4" % (a.prefix, i + 1)), 30)
        print("wrote", path, len(images), "frames", "" if a.no_half else "(and its half-speed copy)")


# ---- key-pose cards (pass L2): a few postures large, plain and as a black silhouette side by side ----
def card_extent(parts, rx, base_y):
    """The window of a posture in metres relative to her feet: every part's outline, with a margin."""
    xs, ys = [], []
    for q in parts:
        for px, py in part_polygon(q, lambda x, y: (x, y)):
            xs.append(px - rx)
            ys.append(py - base_y)
    return min(min(xs) - 0.12, -0.45), max(max(xs) + 0.12, 0.45), max(max(ys) + 0.12, 1.95)


def cmd_cards(a):
    data = json.load(open(a.dump))
    k = a.px / 1.70                      # pixels per metre: she stands a.px tall
    picks = []
    for spec in a.pick:
        where, steps = spec.split(":")
        strip_i, seg_i = (int(v) for v in where.split("."))
        seg = data["strips"][strip_i - 1]["segments"][seg_i - 1]
        by_step = {f["step"]: f for f in seg["frames"]}
        for st in steps.split(","):
            st = int(st)
            st -= st % 2                 # (every 2nd lab step is in the dump)
            if st in by_step:
                picks.append((seg, by_step[st], "%d.%d step %d (cell %d)" % (strip_i, seg_i, st, st // 4)))
            else:
                print("no frame", spec, st)
    f_lab = font(13)
    rows, row, row_w = [], [], 0
    for seg, fr, label in picks:
        x0, x1, top = card_extent(fr["parts"], fr["root"][0], seg["base_y"])
        w = int((x1 - x0) * k) * 2 + 26
        if row and row_w + w > a.width:
            rows.append(row)
            row, row_w = [], 0
        row.append((seg, fr, label, x0, x1, top, w))
        row_w += w
    if row:
        rows.append(row)
    total_h = sum(int(max(c[5] for c in r) * k) + 46 for r in rows) + 10
    total_w = max(sum(c[6] for c in r) for r in rows) + 10
    img = Image.new("RGB", (total_w, total_h), (255, 255, 255))
    y = 5
    for r in rows:
        top = max(c[5] for c in r)
        h = int(top * k) + 20
        x = 5
        for seg, fr, label, x0, x1, _top, w in r:
            half = (w - 26) // 2
            for side, sil in ((0, False), (1, True)):
                pane = Image.new("RGB", (half * SS, h * SS), (255, 255, 255) if sil else BG)
                d = ImageDraw.Draw(pane)

                def to_px(xx, yy, rx=fr["root"][0], by=seg["base_y"], x0=x0, h=h):
                    return ((xx - rx - x0) * k * SS, (h - 12 - (yy - by) * k) * SS)

                d.line([to_px(fr["root"][0] + x0, seg["base_y"]), to_px(fr["root"][0] + x1, seg["base_y"])], fill=(170, 170, 170) if sil else GROUND, width=2 * SS)
                if sil:
                    draw_figure(d, fr["parts"], to_px, flat=BLACK)
                else:
                    draw_dust(pane, fr.get("glows", []), to_px, k * SS)
                    draw_figure(d, fr["parts"], to_px)
                img.paste(pane.resize((half, h), Image.LANCZOS), (x + side * (half + 6), y))
            ImageDraw.Draw(img).text((x + 2, y + h + 4), label, fill=(60, 60, 60), font=f_lab)
            x += w
        y += h + 46
    os.makedirs(os.path.dirname(os.path.abspath(a.out)), exist_ok=True)
    img.save(a.out)
    print("wrote", a.out, img.size)


def main():
    ap = argparse.ArgumentParser()
    sub = ap.add_subparsers(dest="cmd", required=True)
    k = sub.add_parser("cards", help="key-pose cards: picked postures large, plain and as a black silhouette side by side")
    k.add_argument("--dump", required=True)
    k.add_argument("--out", required=True)
    k.add_argument("--pick", action="append", required=True, help="<strip>.<segment>:<step>,<step>.. (1-based; lab steps)")
    k.add_argument("--px", type=float, default=520.0, help="her standing height in pixels")
    k.add_argument("--width", type=int, default=2000, help="wrap the row of cards at this width")
    s = sub.add_parser("strips")
    s.add_argument("--dump", required=True)
    s.add_argument("--out", required=True)
    s.add_argument("--prefix", default="strip_")
    s.add_argument("--silhouette", action="store_true")
    s.add_argument("--boxes", action="store_true", help="also write <prefix><n>.boxes.json: every cell's [segment, frame index, x0, y0, x1, y1]")
    c = sub.add_parser("clips")
    c.add_argument("--dump", required=True)
    c.add_argument("--out", required=True)
    c.add_argument("--prefix", default="clip_")
    c.add_argument("--other")
    c.add_argument("--no-half", action="store_true")
    a = ap.parse_args()
    if a.cmd == "strips":
        cmd_strips(a)
    elif a.cmd == "cards":
        cmd_cards(a)
    else:
        cmd_clips(a)


if __name__ == "__main__":
    main()
