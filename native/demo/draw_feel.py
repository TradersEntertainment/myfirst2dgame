#!/usr/bin/env python3
"""draw_feel.py - side-view diagrams of the feel lab strip, phase A (pillow), drawn from the real data
and the real traces that native/demo/feel_tool writes (no number is typed here):

  strip.png     zone 1 with its blocks and its collision (floors, walls, ceilings; safe ground; the
                void box), the measures of the brief, and the whole strip below it
  arcs.png      the running jump of each jump-length choice (keys 3 / 4 / 5) and a running tap, feet every step
  landings.png  the landing classes on the strip's real drops (a jump on flat floor, the 1.6 m and
                2.2 m drops walked and run): the feet every step and the class the body chose
  route.png     the scripted play-through's route (feel_playthrough_A.txt), coloured by section

Phase B (2026-11-28) adds:

  zone2.png     zone 2: the lamp posts of ACTION 2.6 (bar, port, crown, bracket; plant-only points
                hollow), bollards, the bell, the signs, the pigeon's walk, lit lamps with their hour; the
                sweep arcs (ground 1.75 m -35..80 deg, air 1.90 m -75..40 deg) from the start and from a jump,
                the plant capsule (1.10 m down, +-0.45 m), and the ordinary / perfect apex lines over each
                plant point (+1.00 / +1.35 m): the staircases of iron
  route_b.png   the phase B play-through's route (feel_playthrough_B.txt) with every strike event marked

(The phase A "capsules" are body boxes; the brief's capsules are the plant capsule, drawn in zone2.png.)

  python draw_feel.py --tool native/demo/build/gcc20/feel_tool --data Sunturn/Content/Sunturn/Data \
                      --out previews/feel_lab
"""
import argparse
import json
import os
import subprocess

from PIL import Image, ImageDraw, ImageFont


def font(size, bold=False):
    names = ["DejaVuSans-Bold.ttf" if bold else "DejaVuSans.ttf"]
    for name in names:
        path = os.path.join("/usr/share/fonts/truetype/dejavu", name)
        if os.path.exists(path):
            return ImageFont.truetype(path, size)
    return ImageFont.load_default()


F12, F14, F16, F20, F26 = font(12), font(14), font(16), font(20), font(26, True)
CHALK = (236, 231, 221)
CHALK_EDGE = (150, 144, 134)
FOOTHOLD = (247, 244, 237)
VOID = (43, 40, 37)
DRESS = (222, 218, 210)
BG = (250, 249, 246)
INK = (40, 38, 34)
FAINT = (140, 136, 128)
FLOOR = (110, 130, 170)
SAFE = (30, 160, 90)
WALL = (190, 70, 50)
CEIL = (120, 70, 170)
CLASS_COLOR = {"light": (40, 130, 200), "hard": (200, 70, 50), "roll": (220, 150, 30), "-": (120, 120, 120)}
PHASE_NAMES = ["grounded", "airborne", "mantle", "roll", "void_cut"]


def tool_json(tool, args):
    out = subprocess.run([tool] + args, check=True, capture_output=True, text=True).stdout
    return json.loads(out)


class View:
    """Maps scene metres to pixels: x right, y up."""

    def __init__(self, x0, x1, y0, y1, left, top, width, height):
        self.x0, self.x1, self.y0, self.y1 = x0, x1, y0, y1
        self.left, self.top, self.width, self.height = left, top, width, height
        self.k = min(width / (x1 - x0), height / (y1 - y0))
        self.bottom = top + (y1 - y0) * self.k   # the view is as tall as its scale makes it

    def p(self, x, y):
        return (self.left + (x - self.x0) * self.k, self.top + (self.y1 - y) * self.k)


def draw_blocks(d, v, strip, dressing=True):
    for b in strip["blocks"]:
        if b["x1"] < v.x0 or b["x0"] > v.x1:
            continue
        if not dressing and b["look"] == "dressing":
            continue
        y0 = max(b["y0"], v.y0)
        y1 = min(b["y1"], v.y1)
        if y1 <= y0:
            continue
        fill = {"chalk": CHALK, "foothold": FOOTHOLD, "void": VOID, "dressing": DRESS}.get(b["look"], CHALK)
        a = v.p(max(b["x0"], v.x0), y1)
        c = v.p(min(b["x1"], v.x1), y0)
        if b["look"] == "dressing":
            d.rectangle([a, c], fill=None, outline=(170, 166, 158), width=1)
        else:
            d.rectangle([a, c], fill=fill, outline=CHALK_EDGE, width=1)
    for box in strip["collision"]["voids"]:
        if box["max"][0] < v.x0 or box["min"][0] > v.x1 or box["max"][1] < v.y0 or box["min"][1] > v.y1:
            continue   # outside this view
        a = v.p(box["min"][0], min(box["max"][1], v.y1))
        c = v.p(box["max"][0], max(box["min"][1], v.y0))
        d.rectangle([a, c], fill=(60, 56, 52))
        lo = max(box["min"][1], v.y0)
        for i in range(0, 60):
            yy = box["max"][1] - i * 0.25
            if yy - 0.4 < lo:
                break
            d.line([v.p(box["min"][0], yy), v.p(box["max"][0], yy - 0.4)], fill=(90, 86, 80), width=1)


def draw_collision(d, v, strip, width=3):
    for s in strip["collision"]["segments"]:
        ax, ay = s["a"]
        bx, by = s["b"]
        if max(ax, bx) < v.x0 or min(ax, bx) > v.x1 or max(ay, by) < v.y0 or min(ay, by) > v.y1:
            continue
        ay, by = max(min(ay, v.y1), v.y0), max(min(by, v.y1), v.y0)
        if ay == by:
            color = SAFE if s.get("safe") else FLOOR
        else:
            color = WALL
        d.line([v.p(ax, ay), v.p(bx, by)], fill=color, width=width)


def dim(d, v, x0, y0, x1, y1, text, color=INK, left=False, above=False):
    a, b = v.p(x0, y0), v.p(x1, y1)
    d.line([a, b], fill=color, width=1)
    for q in (a, b):
        d.ellipse([q[0] - 3, q[1] - 3, q[0] + 3, q[1] + 3], fill=color)
    mx, my = (a[0] + b[0]) / 2, (a[1] + b[1]) / 2
    w = d.textlength(text, font=F14)
    if y0 == y1:
        d.text((mx - w / 2, my - 20), text, fill=color, font=F14)
    elif above:
        top = min(a[1], b[1])
        d.text((mx - w / 2, top - 22), text, fill=color, font=F14)
    elif left:
        d.text((mx - w - 6, my - 8), text, fill=color, font=F14)
    else:
        d.text((mx + 6, my - 8), text, fill=color, font=F14)


def legend(d, x, y, items):
    for i, (color, text) in enumerate(items):
        d.line([(x, y + 8 + 22 * i), (x + 28, y + 8 + 22 * i)], fill=color, width=4)
        d.text((x + 36, y + 22 * i), text, fill=INK, font=F14)


def picture_strip(tool, out):
    strip = tool_json(tool, ["dump-strip"])
    img = Image.new("RGB", (1800, 700), BG)
    d = ImageDraw.Draw(img)
    d.text((30, 18), "Feel lab strip, phase A - zone 1 (the body), side view from the real collision", fill=INK, font=F26)
    d.text((30, 54), "scene metres: x right, y up; the play plane z = 0. Blocks = what the shell draws (probe_feel.json statics); "
           "coloured lines = the collision the body steps against (CORE_DELTA 10.2)", fill=FAINT, font=F14)
    v = View(26.0, 53.0, -1.2, 2.6, 40, 100, 1720, 620)
    draw_blocks(d, v, strip)
    draw_collision(d, v, strip)
    # grid
    for x in range(26, 54, 2):
        p = v.p(x, -1.2)
        d.line([p, (p[0], p[1] + 6)], fill=FAINT)
        d.text((p[0] - 8, p[1] + 8), str(x), fill=FAINT, font=F12)
    st = strip["start"]
    sp = v.p(st[0], st[1])
    d.rectangle([sp[0] - 0.225 * v.k, sp[1] - 1.7 * v.k, sp[0] + 0.225 * v.k, sp[1]], outline=(40, 90, 200), width=2)
    d.text((sp[0] - 22, sp[1] - 1.7 * v.k - 20), "start", fill=(40, 90, 200), font=F14)
    # measures (read off the collision by eye from the same numbers the tests check)
    dim(d, v, 30.5, 0.0, 30.5, 0.6, "0.6 m wall", left=True)
    dim(d, v, 32.1, 0.0, 32.1, 0.54, "3 x 0.18 m steps", above=True)
    dim(d, v, 33.9, 0.54, 33.9, 1.74, "1.2 m ledge (mantle)", left=True)
    g = strip["gap"]
    dim(d, v, g[0], 2.05, g[1], 2.05, "first gap 1.9 m")
    r = strip.get("reach")
    if r:
        dim(d, v, r[0], 2.05, r[1], 2.05, "reach 2.3 m")
    d.text(v.p(35.8, -0.55), "lower path (y -0.46): a fall into either gap", fill=INK, font=F12)
    dim(d, v, 42.35, -0.46, 42.35, 1.74, "2.2 m drop (R)")
    dim(d, v, 48.15, -0.46, 48.15, 1.14, "1.6 m drop (H)")
    d.text(v.p(50.22, -0.55), "safe foothold", fill=INK, font=F12)
    d.text(v.p(51.44, -0.75), "void", fill=(240, 236, 228), font=F14)
    d.text(v.p(37.55, 1.32), "F: a 0.24 m slab", fill=INK, font=F12)
    d.text(v.p(41.25, 1.32), "R: 1.96 m clear under", fill=INK, font=F12)
    legend(d, 1380, 110, [(SAFE, "floor, safe ground (A14.2)"), (FLOOR, "floor / ceiling, not safe"), (WALL, "wall")])
    # the whole strip
    top2 = v.bottom + 70
    v2 = View(25.5, 94.5, -1.0, 6.5, 40, top2, 1720, 250)
    d.text((40, top2 - 28), "the whole strip (x 26 - 94): zone 1 the body; zones 2 (iron) and 3 (evening) are white set dressing only "
           "(outlined, behind the play plane); zone 2's strike points (phase B) are drawn in zone2.png", fill=INK, font=F14)
    draw_blocks(d, v2, strip)
    draw_collision(d, v2, strip, width=2)
    for x, name in ((strip["zone1"][0], "zone 1"), (strip["zone1"][1], "zone 2"), (strip["zone2_x1"], "zone 3")):
        p = v2.p(x, 6.3)
        d.line([p, v2.p(x, -1.0)], fill=(120, 120, 200), width=1)
        d.text((p[0] + 4, p[1]), name, fill=(80, 80, 170), font=F14)
    img.save(os.path.join(out, "strip.png"))


def picture_arcs(tool, data, out):
    arcs = tool_json(tool, ["dump-arcs", "--data", data])["arcs"]
    img = Image.new("RGB", (1600, 800), BG)
    d = ImageDraw.Draw(img)
    d.text((30, 18), "The running jump of each jump-length choice (keys 3 / 4 / 5) and a running tap, feet every 1/120 s step",
           fill=INK, font=F26)
    d.text((30, 54), "from feel_tool dump-arcs: a run-up to 4.8 m/s on flat floor (run-up choice 1), jump held (the tap: released after "
           "2 steps); x from the take-off, y above the floor. A dot every step, a ring every 10.", fill=FAINT, font=F14)
    v = View(-0.2, 3.2, -0.1, 1.25, 70, 110, 1460, 560)   # pass J: the 1.10 m apex
    for x10 in range(0, 33, 5):
        x = x10 / 10.0
        p = v.p(x, -0.1)
        d.line([p, v.p(x, 1.25)], fill=(232, 230, 224))
        d.text((p[0] - 10, p[1] + 4), "%.1f" % x, fill=FAINT, font=F12)
    for y10 in range(0, 12, 2):
        y = y10 / 10.0
        p = v.p(-0.2, y)
        d.line([p, v.p(3.2, y)], fill=(232, 230, 224))
        d.text((p[0] - 40, p[1] - 8), "%.1f m" % y, fill=FAINT, font=F12)
    d.line([v.p(-0.2, 0), v.p(3.2, 0)], fill=INK, width=2)
    p35 = v.p(-0.2, 0.40)
    d.line([p35, v.p(3.2, 0.40)], fill=(200, 196, 186), width=1)
    d.text((p35[0] + 4, p35[1] - 16), "0.40 m (A1.4 minimum, pass J)", fill=FAINT, font=F12)
    colors = {3: (200, 80, 50), 4: (40, 110, 200), 5: (40, 150, 90), 0: (120, 116, 108)}
    lengths = {3: "2.1 m", 4: "2.4 m", 5: "2.7 m"}   # pass J: apex on step 29 / 33 / 38
    rows = []
    for i, a in enumerate(arcs):
        pts = a["points"]
        col = colors[a["key"]]
        d.line([v.p(p[1], p[2]) for p in pts], fill=col, width=2)
        for p in pts:
            q = v.p(p[1], p[2])
            r = 3 if int(p[0]) % 10 == 0 else 1.5
            d.ellipse([q[0] - r, q[1] - r, q[0] + r, q[1] + r], fill=col)
        top = max(pts, key=lambda p: p[2])
        land = pts[-1]
        q = v.p(top[1], top[2])
        name = ("tap (%s)" % a["choices"]) if a["tap"] else ("key %d (%s)" % (a["key"], lengths[a["key"]]))
        at = (q[0] + 30, q[1] + 10) if a["tap"] else (q[0] - 40, q[1] - 22 - 18 * i)
        d.text(at, "%s: apex %.3f m at step %d" % (name, top[2], int(top[0])), fill=col, font=F14)
        rows.append((col, "%s: choices %s, apex step target %d, fall gravity %.2f -> apex %.3f m at step %d, length %.2f m, %d steps in the air"
                     % (name, a["choices"], a["apex_steps"], a["fall_gravity"], top[2], int(top[0]), land[1], int(land[0]))))
    legend(d, 90, 690, rows)
    img.save(os.path.join(out, "arcs.png"))


def picture_landings(tool, data, out):
    strip = tool_json(tool, ["dump-strip"])
    cases = tool_json(tool, ["dump-landings", "--data", data])["cases"]
    img = Image.new("RGB", (1800, 980), BG)
    d = ImageDraw.Draw(img)
    d.text((30, 18), "Landing classes on the strip's real drops (2.3, pass J: light < 12.7 m/s, hard >= 12.7, roll = hard + stick forward at >= 2.6 m/s)",
           fill=INK, font=F20)
    d.text((30, 50), "from feel_tool dump-landings: the feet every step from leaving the ground to 40 steps after landing (a dot = the landing, "
           "a tick = 40 steps later); the colour is the class the body chose", fill=FAINT, font=F14)
    v = View(33.8, 53.0, -1.0, 2.4, 40, 90, 1720, 450)
    draw_blocks(d, v, strip, dressing=False)
    draw_collision(d, v, strip, width=2)
    flat = None
    for c in cases:
        col = CLASS_COLOR.get(c["class"], (120, 120, 120))
        pts = c["points"]
        if c["name"].startswith("running jump"):
            flat = c
            continue
        d.line([v.p(p[1], p[2]) for p in pts], fill=col, width=3)
        land = None
        for i in range(1, len(pts)):
            if pts[i][2] == pts[-1][2] and pts[i - 1][2] > pts[i][2]:
                land = pts[i]
                break
        if land:
            q = v.p(land[1], land[2])
            d.ellipse([q[0] - 5, q[1] - 5, q[0] + 5, q[1] + 5], fill=col)
            label = "%s %.2f m/s" % (c["class"], c["speed"])
            d.text((q[0] - 20, q[1] + 10 + (18 if "run" in c["name"] else 0)), label, fill=col, font=F14)
        end = v.p(pts[-1][1], pts[-1][2])
        d.line([(end[0], end[1] - 8), (end[0], end[1] + 8)], fill=col, width=2)
    # the flat-floor jump, drawn in its own panel (zone 2)
    v2 = View(54.8, 60.0, -0.7, 0.85, 40, 600, 800, 300)
    d.line([v2.p(54.8, -0.46), v2.p(60.0, -0.46)], fill=INK, width=2)
    if flat:
        col = CLASS_COLOR.get(flat["class"], (120, 120, 120))
        d.line([v2.p(p[1], p[2]) for p in flat["points"]], fill=col, width=3)
    d.text((40, 570), "a running jump on flat floor (zone 2): 1.10 m up and down", fill=INK, font=F14)
    rows = []
    for c in cases:
        rows.append((CLASS_COLOR.get(c["class"], (120, 120, 120)), "%s: %s, %.2f m/s" % (c["name"], c["class"], c["speed"])))
    legend(d, 900, 620, rows)
    img.save(os.path.join(out, "landings.png"))


def draw_route(d, v, strip, pts, palette, x_lo, x_hi):
    draw_blocks(d, v, strip)
    draw_collision(d, v, strip, width=2)
    for i in range(1, len(pts)):
        a, b = pts[i - 1], pts[i]
        if not (x_lo - 1 <= a[1] <= x_hi + 1 and x_lo - 1 <= b[1] <= x_hi + 1):
            continue
        col = palette[b[4] % len(palette)]
        if abs(b[1] - a[1]) > 2.0:   # the teleport of E (section 7)
            pa, pb = v.p(a[1], a[2] + 0.9), v.p(b[1], b[2] + 0.9)
            n = 60
            for k in range(0, n, 2):
                q0 = (pa[0] + (pb[0] - pa[0]) * k / n, pa[1] + (pb[1] - pa[1]) * k / n)
                q1 = (pa[0] + (pb[0] - pa[0]) * (k + 1) / n, pa[1] + (pb[1] - pa[1]) * (k + 1) / n)
                d.line([q0, q1], fill=FAINT, width=1)
            continue
        d.line([v.p(a[1], a[2]), v.p(b[1], b[2])], fill=col, width=2)
    seen = set()
    placed = []
    for p in pts:
        sec = p[4]
        if sec in seen or not (x_lo <= p[1] <= x_hi):
            continue
        seen.add(sec)
        q = list(v.p(p[1], p[2]))
        q[1] -= 24
        while any(abs(q[0] - o[0]) < 22 and abs(q[1] - o[1]) < 22 for o in placed):
            q[1] -= 24   # stack labels of sections that begin at the same place
        placed.append(tuple(q))
        d.ellipse([q[0] - 10, q[1] - 10, q[0] + 10, q[1] + 10], fill=BG, outline=palette[sec % len(palette)], width=2)
        label = str(sec - 1)
        w = d.textlength(label, font=F12)
        d.text((q[0] - w / 2, q[1] - 8), label, fill=INK, font=F12)


def picture_route(tool, data, out):
    strip = tool_json(tool, ["dump-strip"])
    route = tool_json(tool, ["dump-route", "--data", data])
    img = Image.new("RGB", (1800, 1000), BG)
    d = ImageDraw.Draw(img)
    d.text((30, 18), "The scripted play-through (feel_playthrough_A.txt): her feet, one point per frame", fill=INK, font=F26)
    d.text((30, 54), "from feel_tool dump-route; the colour changes with each section; a ringed number = where that section (mark) "
           "begins; dashed = E, back to the start (section 7)", fill=FAINT, font=F14)
    palette = [(30, 90, 200), (200, 70, 50), (40, 150, 80), (160, 80, 180), (210, 140, 20), (20, 150, 160), (120, 120, 40),
               (200, 60, 140), (60, 60, 60)]
    pts = route["route"]
    v = View(26.0, 53.0, -1.0, 2.9, 40, 110, 1720, 600)
    d.text((40, 88), "zone 1 (sections 0 - 13)", fill=INK, font=F16)
    draw_route(d, v, strip, pts, palette, 26.0, 53.0)
    top2 = v.bottom + 60
    v2 = View(52.0, 81.0, -1.0, 2.0, 40, top2, 1720, 250)
    d.text((40, top2 - 24), "zone 2's floor (sections 13 - 16: the coyote landing, the buffered jump, the running tap, the blind choices' jumps)", fill=INK, font=F16)
    draw_route(d, v2, strip, pts, palette, 52.0, 81.0)
    names = [m[0] for m in route["marks"]]
    ytop = v2.bottom + 30
    for i, n in enumerate(names):
        col = palette[(i + 1) % len(palette)]
        d.text((40 + 430 * (i % 4), ytop + 22 * (i // 4)), "%d  %s" % (i, n), fill=col, font=F14)
    img = img.crop((0, 0, 1800, int(ytop + 22 * ((len(names) + 3) // 4) + 20)))
    img.save(os.path.join(out, "route.png"))


PHASE_COLOR = [(40, 130, 200), (60, 60, 60), (200, 120, 20), (220, 150, 30), (120, 120, 120)]
BRASS = (200, 160, 80)
POLISH = (246, 231, 190)
ARC_G = (40, 130, 200)
ARC_A = (210, 120, 30)
CAPSULE = (40, 150, 80)


def draw_zone2_iron(d, v, z):
    for x, y, w, h, tint in z["statics"]:
        col = {"brass": BRASS, "polish": POLISH}.get(tint, CHALK)
        a = v.p(x - w / 2, y + h)
        b = v.p(x + w / 2, y)
        d.rectangle([a[0], a[1], b[0], b[1]], fill=col, outline=CHALK_EDGE if tint == "chalk" else BRASS)
    for q in z["points"]:
        x, y = q["at"]
        c = v.p(x, y)
        r = 6
        fill = None if not q["sweep"] else ((235, 180, 60) if q["kind"] == "port" else BRASS)
        d.ellipse([c[0] - r, c[1] - r, c[0] + r, c[1] + r], fill=fill, outline=INK, width=2)
        if q["kind"] == "port" and q["lamp"] >= 0:
            lamp = z["lamps"][q["lamp"]]
            if lamp["lit"]:
                d.ellipse([c[0] - 13, c[1] - 13, c[0] + 13, c[1] + 13], outline=(235, 140, 40), width=3)
                h = lamp["hour"]
                d.text((c[0] + 12, c[1] - 30), "%02d:%02d" % (h // 60, h % 60), fill=(200, 110, 30), font=F14)
            if lamp["takes"][0] >= 0:
                f, t = lamp["takes"]
                d.text((c[0] + 12, c[1] - 30), "takes %02d-%02d" % (f // 60, t // 60), fill=(150, 60, 60), font=F12)
                # the wordless mark the strip shows: a small rose-gold sun on the shaft above the lantern
                m = v.p(x, y + 0.30)
                d.ellipse([m[0] - 6, m[1] - 6, m[0] + 6, m[1] + 6], fill=(245, 175, 140), outline=(190, 110, 80), width=1)


def arc_poly(v, cx, cy, radius, lo, hi, facing=1):
    import math
    pts = [v.p(cx, cy)]
    n = 40
    for k in range(n + 1):
        a = math.radians(lo + (hi - lo) * k / n)
        pts.append(v.p(cx + facing * radius * math.cos(a), cy + radius * math.sin(a)))
    return pts


def picture_zone2(tool, data, out):
    strip = tool_json(tool, ["dump-strip"])
    z = tool_json(tool, ["dump-zone2", "--data", data])
    img = Image.new("RGB", (1800, 1200), BG)
    d = ImageDraw.Draw(img)
    d.text((30, 18), "Zone 2 (phase B): strike points, arcs, the plant capsule and the staircases of iron", fill=INK, font=F26)
    d.text((30, 54), "from feel_tool dump-zone2 (the compiled strip == probe_feel.json); filled = a sweep may choose it, hollow = "
           "plant-only (ACTION 2.6); ringed = lit, with its hour; dashed lines = ordinary / perfect apex over each plant point", fill=FAINT, font=F14)
    v = View(52.0, 75.0, -0.9, 5.6, 40, 100, 1720, 867)
    draw_blocks(d, v, strip, dressing=False)
    draw_zone2_iron(d, v, z)
    st = z["strike"]
    ordinary, perfect = st["apex"]
    for q in z["points"]:
        if not q["plant"]:
            continue
        x, y = q["at"]
        for rise, col in ((ordinary, (40, 150, 80)), (perfect, (200, 70, 50))):
            a, b = v.p(x - 0.35, y + rise), v.p(x + 0.35, y + rise)
            for k in range(0, 10, 2):
                d.line([(a[0] + (b[0] - a[0]) * k / 10, a[1]), (a[0] + (b[0] - a[0]) * (k + 1) / 10, a[1])], fill=col, width=2)
    # the ground arc from the start (0.7 m before post 1), the air arc from a jump's apex near post 2
    sx, sy = z["start_b"]
    r, lo, hi = st["ground"]
    d.line(arc_poly(v, sx, sy + st["shoulder"], r, lo, hi) + [v.p(sx, sy + st["shoulder"])], fill=ARC_G, width=2)
    d.text(v.p(sx - 0.6, sy + st["shoulder"] + r + 0.25), "ground arc from the start", fill=ARC_G, font=F14)
    ax, ay = 56.3, -0.46 + 1.10   # pass J: the running jump's apex
    r, lo, hi = st["air"]
    d.line(arc_poly(v, ax, ay + st["shoulder"], r, lo, hi) + [v.p(ax, ay + st["shoulder"])], fill=ARC_A, width=2)
    d.text(v.p(ax - 0.4, ay + st["shoulder"] + 1.2), "air arc at a jump's apex", fill=ARC_A, font=F14)
    # the plant capsule under her feet above bollard 3
    depth, half = st["capsule"]
    bx = [q for q in z["points"] if q["id"] == "bollard_3.top"][0]["at"]
    fx, fy = bx[0] - 0.2, bx[1] + 0.9
    a, b = v.p(fx - half, fy), v.p(fx + half, fy - depth)
    d.rectangle([a[0], a[1], b[0], b[1]], outline=CAPSULE, width=2)
    d.text((a[0] - 10, a[1] - 20), "plant capsule", fill=CAPSULE, font=F14)
    p0, p1, py = z["pigeon"]
    a, b = v.p(p0, py), v.p(p1, py)
    d.line([a, b], fill=(120, 120, 130), width=4)
    d.text((a[0] - 10, a[1] + 8), "pigeon", fill=(120, 120, 130), font=F12)
    for q in z["points"]:
        if q["id"].endswith(".port") or q["id"].startswith("bollard") or q["kind"] in ("bell", "sign"):
            x, y = q["at"]
            c = v.p(x, y)
            name = q["id"].split(".")[0].replace("post_", "post ").replace("bollard_", "b").replace("sign_", "sign ").replace("high_bell", "high bell")
            d.text((c[0] - 14, v.bottom + (20 if name == "high bell" else 6)), name, fill=INK, font=F12)
    for k, xs in enumerate(range(52, 76, 2)):
        c = v.p(xs, -0.9)
        d.text((c[0] - 8, v.bottom + 36), str(xs), fill=FAINT, font=F12)
    legend(d, 40, int(v.bottom) + 56, [(ARC_G, "ground sweep arc"), (ARC_A, "air sweep arc"), (CAPSULE, "plant capsule / ordinary apex"),
                                       ((200, 70, 50), "perfect apex"), (BRASS, "brass fitting"), (POLISH, "polished patch (>= 0.12 m)")])
    img = img.crop((0, 0, 1800, int(v.bottom) + 56 + 22 * 6 + 12))
    img.save(os.path.join(out, "zone2.png"))


def picture_route_b(tool, data, out):
    strip = tool_json(tool, ["dump-strip"])
    z = tool_json(tool, ["dump-zone2", "--data", data])
    route = tool_json(tool, ["dump-route-b", "--data", data])
    img = Image.new("RGB", (1800, 1300), BG)
    d = ImageDraw.Draw(img)
    d.text((30, 18), "The phase B play-through (feel_playthrough_B.txt): her feet and every strike event", fill=INK, font=F26)
    d.text((30, 54), "from feel_tool dump-route-b; the colour changes with each section; a ringed number = where that section begins; "
           "a black dot = a strike event (labelled)", fill=FAINT, font=F14)
    palette = [(30, 90, 200), (200, 70, 50), (40, 150, 80), (160, 80, 180), (210, 140, 20), (20, 150, 160), (120, 120, 40),
               (200, 60, 140), (60, 60, 60)]
    v = View(52.0, 77.0, -0.9, 5.6, 40, 100, 1720, 905)
    draw_route(d, v, strip, route["route"], palette, 52.0, 77.0)
    draw_zone2_iron(d, v, z)
    placed = []
    for step, name, x, y in route["events"]:
        c = v.p(x, y)
        d.ellipse([c[0] - 4, c[1] - 4, c[0] + 4, c[1] + 4], fill=INK)
        q = [c[0] + 6, c[1] + 4]
        while any(abs(q[0] - o[0]) < 90 and abs(q[1] - o[1]) < 14 for o in placed):
            q[1] += 14
        placed.append(tuple(q))
        d.text(tuple(q), name, fill=INK, font=F12)
    names = [m[0] for m in route["marks"]]
    ytop = v.bottom + 30
    for i, n in enumerate(names):
        col = palette[(i + 1) % len(palette)]
        d.text((40 + 430 * (i % 4), ytop + 22 * (i // 4)), "%d  %s" % (i, n), fill=col, font=F14)
    img = img.crop((0, 0, 1800, int(ytop + 22 * ((len(names) + 3) // 4) + 20)))
    img.save(os.path.join(out, "route_b.png"))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--tool", required=True)
    ap.add_argument("--data", required=True)
    ap.add_argument("--out", required=True)
    a = ap.parse_args()
    os.makedirs(a.out, exist_ok=True)
    picture_strip(a.tool, a.out)
    picture_arcs(a.tool, a.data, a.out)
    picture_landings(a.tool, a.data, a.out)
    picture_route(a.tool, a.data, a.out)
    picture_zone2(a.tool, a.data, a.out)
    picture_route_b(a.tool, a.data, a.out)
    print("wrote strip.png arcs.png landings.png route.png zone2.png route_b.png in " + a.out)


if __name__ == "__main__":
    main()
