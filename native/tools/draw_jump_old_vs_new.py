#!/usr/bin/env python3
"""draw_jump_old_vs_new.py - feel lab pass J: the old and the new jump from the body's real arcs (pillow).

Builds native/tools/st_jump_arcs.cpp (Core/st_body as it is, no copy of its physics), runs it on the old
feel.json (from git, commit 91cc586, before pass J) and on the working copy's, and draws
previews/feel_lab/jump_old_vs_new.png: height against distance (left) and against time (right) of the
running jump, the standing jump and the tap, old dashed and new solid, with ACTION 2.6's lamp post (ladder
bar 1.4 m, port 2.2 m, crown 2.6 m) and a bollard (0.6 m) at their true heights.

  /opt/sunturn/venv/bin/python native/tools/draw_jump_old_vs_new.py      (run from the repository root)
"""
import csv
import io
import os
import subprocess
import sys
import tempfile

from PIL import Image, ImageDraw, ImageFont

REPO = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
OLD_COMMIT = "91cc586"
FEEL = "Sunturn/Content/Sunturn/Data/feel.json"
OUT = os.path.join(REPO, "previews", "feel_lab", "jump_old_vs_new.png")

BG = (250, 249, 246)
INK = (40, 38, 34)
FAINT = (130, 126, 118)
GRID = (232, 230, 224)
OLD = (150, 146, 138)
NEW = {"run": (196, 74, 40), "stand": (40, 108, 196), "stand_assist": (40, 108, 196), "tap": (40, 146, 92),
       "run_tap": (40, 146, 92)}
IRON = (90, 84, 76)


def font(size, bold=False):
    name = "DejaVuSans-Bold.ttf" if bold else "DejaVuSans.ttf"
    path = os.path.join("/usr/share/fonts/truetype/dejavu", name)
    if os.path.exists(path):
        return ImageFont.truetype(path, size)
    return ImageFont.load_default()


def arcs():
    src = os.path.join(REPO, "Sunturn", "Source", "Sunturn")
    core = [os.path.join(src, "Core", n) for n in ("st_math.cpp", "st_str.cpp", "st_json.cpp", "st_feel.cpp", "st_body.cpp")]
    tmp = tempfile.mkdtemp(prefix="st_jump_arcs_")
    exe = os.path.join(tmp, "st_jump_arcs")
    subprocess.run(["g++", "-std=c++20", "-O1", "-I" + src, os.path.join(REPO, "native", "tools", "st_jump_arcs.cpp")] + core +
                   ["-o", exe], check=True)
    old_feel = os.path.join(tmp, "feel_old.json")
    with open(old_feel, "wb") as f:
        f.write(subprocess.run(["git", "-C", REPO, "show", OLD_COMMIT + ":" + FEEL], check=True, capture_output=True).stdout)
    text = subprocess.run([exe, old_feel, "old"], check=True, capture_output=True, text=True).stdout
    text += subprocess.run([exe, os.path.join(REPO, FEEL), "new"], check=True, capture_output=True, text=True).stdout
    out = {}
    for row in csv.reader(io.StringIO(text)):
        out.setdefault((row[0], row[1]), []).append((int(row[2]), float(row[3]), float(row[4])))
    return out


class View:
    def __init__(self, x0, x1, y0, y1, left, top, w, h):
        self.x0, self.x1, self.y0, self.y1 = x0, x1, y0, y1
        self.left, self.top, self.w, self.h = left, top, w, h

    def p(self, x, y):
        return (self.left + (x - self.x0) / (self.x1 - self.x0) * self.w,
                self.top + (self.y1 - y) / (self.y1 - self.y0) * self.h)


def dashed(d, pts, col, width):
    for i in range(0, len(pts) - 1, 2):
        d.line([pts[i], pts[i + 1]], fill=col, width=width)


def panel(d, v, title, xlabel, xticks, xfmt, curves, data, F):
    d.text((v.left, v.top - 46), title, fill=INK, font=F["h"])
    for x in xticks:
        p = v.p(x, v.y0)
        d.line([p, v.p(x, v.y1)], fill=GRID)
        d.text((p[0] - 12, p[1] + 6), xfmt % x, fill=FAINT, font=F["s"])
    for y10 in range(0, 29, 2):
        y = y10 / 10.0
        p = v.p(v.x0, y)
        d.line([p, v.p(v.x1, y)], fill=GRID)
        d.text((p[0] - 44, p[1] - 8), "%.1f m" % y, fill=FAINT, font=F["s"])
    d.text((v.left + v.w / 2 - 60, v.top + v.h + 26), xlabel, fill=FAINT, font=F["s"])
    # the lamp post and the bollard at their true heights (ACTION 2.6)
    for h, name in ((0.6, "bollard 0.6 m"), (1.4, "ladder bar 1.4 m (plant only)"), (2.2, "port 2.2 m"),
                    (2.6, "crown 2.6 m (plant only)")):
        a, b = v.p(v.x0, h), v.p(v.x1, h)
        d.line([a, b], fill=IRON, width=2 if h != 0.6 else 1)
        d.text((b[0] - 250, a[1] - 18), name, fill=IRON, font=F["s"])
    d.line([v.p(v.x0, 0), v.p(v.x1, 0)], fill=INK, width=2)
    row = 0
    for kind, label, use_x in curves:
        for which in ("old", "new"):
            pts = data[(which, kind)]
            xy = [v.p(p[1] if use_x else p[0] / 120.0, p[2]) for p in pts]
            col = OLD if which == "old" else NEW[kind]
            if which == "old":
                dashed(d, xy, col, 2)
            else:
                d.line(xy, fill=col, width=3)
            top = max(pts, key=lambda p: p[2])
            q = v.p(top[1] if use_x else top[0] / 120.0, top[2])
            d.ellipse([q[0] - 4, q[1] - 4, q[0] + 4, q[1] + 4], fill=col)
            note = "%s %s: apex %.2f m at %.3f s" % (which, label, top[2], top[0] / 120.0)
            if use_x:
                note += ", %.2f m long" % pts[-1][1]
            else:
                note += ", lands at %.3f s" % (pts[-1][0] / 120.0)
            # the notes stand in the empty band between the bar and the port, one row each
            at = v.p(v.x0, 2.08)
            d.text((at[0] + 14, at[1] + 22 * row), ("- - " if which == "old" else "--- ") + note, fill=col, font=F["s"])
            row += 1


def main():
    data = arcs()
    F = {"t": font(26, True), "h": font(18, True), "s": font(13)}
    img = Image.new("RGB", (1900, 960), BG)
    d = ImageDraw.Draw(img)
    d.text((30, 18), "Ziplama: eski (kesik gri) ve yeni (renkli) / The jump, old (dashed grey) and new (colour) - feel lab pass J",
           fill=INK, font=F["t"])
    d.text((30, 58), "From the body's own integrator (native/tools/st_jump_arcs.cpp on Core/st_body): old = feel.json at %s "
           "(run 3.6 m/s, apex 0.95 m on step 47, fall 22.5), new = this working copy (run 4.8 m/s, apex 1.10 m on step 33, "
           "fall 51.2)." % OLD_COMMIT, fill=FAINT, font=F["s"])
    d.text((30, 78), "Left: height against distance (the running jump; the standing jump with the stick held = the standstill "
           "assist; a running tap). Right: height against time (running jump, standing jump, standing tap). Feet above the floor.",
           fill=FAINT, font=F["s"])
    left = View(-0.1, 2.8, -0.1, 2.85, 90, 170, 820, 680)
    right = View(0.0, 0.75, -0.1, 2.85, 1040, 170, 820, 680)
    panel(d, left, "Yukseklik / mesafe - height against distance", "metres from the take-off", [x / 2.0 for x in range(0, 6)],
          "%.1f", [("run", "running jump", True), ("stand_assist", "standing jump, stick held", True),
                   ("run_tap", "running tap", True)], data, F)
    panel(d, right, "Yukseklik / zaman - height against time", "seconds from the press", [x / 10.0 for x in range(0, 8)],
          "%.1f", [("run", "running jump", False), ("stand", "standing jump", False), ("tap", "tap", False)], data, F)
    os.makedirs(os.path.dirname(OUT), exist_ok=True)
    img.save(OUT)
    print("wrote " + os.path.relpath(OUT, REPO))
    return 0


if __name__ == "__main__":
    sys.exit(main())
