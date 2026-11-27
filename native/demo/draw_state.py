#!/usr/bin/env python3
"""draw_state.py - a plain side-view diagram of a light-maquette state (pillow), so the layout and the
authored states can be looked at before any engine has run.

Side view (x right, y up; depth z is drawn only as a small number), one picture per state:
  - the four cottages (outline), the path, the post lamp, the tin;
  - every thing of the place at its anchor, drawn by its state, labelled with its local hour; the
    label colour is the band colour of the hour it lives by (grey = the sky's hour);
  - every flame with its reach (the circle is the pool's section through the flame point, filled
    faintly in the band colour; fainter when quiet), its hour and band;
  - the motes, Lale and Lokum, the sky hour and the guide.

  python draw_state.py --tool native/demo/build/gcc20/demo_tool --out previews/demo1 [states...]
Default states: start t0d t1 t2 t0n t3 t4 t6 foil and end (the end of the play-through).
"""
import argparse
import json
import math
import os
import subprocess

from PIL import Image, ImageDraw, ImageFont

W, H = 1800, 760
X0, X1 = -3.5, 27.5          # metres shown
Y_GROUND = 560               # pixel row of y = 0
PX = W / (X1 - X0)           # pixels per metre

BAND_NAMES = ["gece", "tan öncesi", "şafak", "gündüz", "akşamüstü", "mavi saat", "akşam"]
SKY_TINT = ["#1d2a33", "#2c2a40", "#4a3a48", "#8fa6b8", "#8a6a4a", "#22305a", "#3a2428"]


def sx(x):
    return int(round((x - X0) * PX))


def sy(y):
    return int(round(Y_GROUND - y * PX))


def font(size):
    for path in ["/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
                 "/usr/share/fonts/TTF/DejaVuSans.ttf"]:
        if os.path.exists(path):
            return ImageFont.truetype(path, size)
    return ImageFont.load_default()


def hex_rgb(h):
    h = h.lstrip("#")
    return tuple(int(h[i:i + 2], 16) for i in (0, 2, 4))


def mix(a, b, k):
    return tuple(int(round(a[i] * (1 - k) + b[i] * k)) for i in range(3))


def band_of(hour):
    froms = [23.0, 4.0, 5.75, 8.5, 15.5, 19.5, 21.0]
    h = hour % 24.0
    for i in range(7):
        a, b = froms[i], froms[(i + 1) % 7]
        if (a < b and a <= h < b) or (a > b and (h >= a or h < b)):
            return i
    return 0


BAND_COLORS = ["#8affc8", "#b4a8f0", "#ffa8b8", "#fff2b0", "#ffb347", "#7ea2ff", "#ff5e3a"]


def draw_state(d, img, s):
    f_big, f_mid, f_small = font(26), font(17), font(13)
    sky_band = s["sky_band"]
    # sky strip and ground
    top = hex_rgb(SKY_TINT[sky_band])
    for row in range(0, Y_GROUND):
        k = row / Y_GROUND
        d.line([(0, row), (W, row)], fill=mix(top, (236, 231, 221), 0.55 + 0.35 * k))
    d.rectangle([0, Y_GROUND, W, H], fill=(70, 66, 60))
    d.rectangle([sx(-3.0), Y_GROUND, sx(27.0), Y_GROUND + 14], fill=(210, 203, 190))
    d.rectangle([sx(s["path_x0"]), Y_GROUND - 2, sx(s["path_x1"]), Y_GROUND + 2], fill=(225, 219, 207))

    # pools first (behind everything)
    overlay = Image.new("RGBA", img.size, (0, 0, 0, 0))
    od = ImageDraw.Draw(overlay)
    for fl in s["flames"]:
        if not fl["lit"] or fl["reach"] <= 0.0:
            continue
        cx, cy = fl["point"][0], fl["point"][1]
        r = fl["reach"] * PX
        col = hex_rgb(fl["color"])
        alpha = 30 if fl["quiet"] else 70
        od.ellipse([sx(cx) - r, sy(cy) - r, sx(cx) + r, sy(cy) + r], fill=col + (alpha,))
        # the exit margin (R3.5) as a thin ring
        r2 = (fl["reach"] + 0.3) * PX
        od.ellipse([sx(cx) - r2, sy(cy) - r2, sx(cx) + r2, sy(cy) + r2], outline=col + (90,), width=1)
    img.alpha_composite(overlay)
    d = ImageDraw.Draw(img)

    # cottages (outline): body, gable roof, door, window
    for cx in s["cottage_x"]:
        body = [sx(cx - 1.8), sy(2.6), sx(cx + 1.8), sy(0.0)]
        d.rectangle(body, fill=(240, 236, 228), outline=(150, 144, 134), width=2)
        d.polygon([(sx(cx - 1.95), sy(2.5)), (sx(cx), sy(4.45)), (sx(cx + 1.95), sy(2.5))],
                  fill=(244, 240, 233), outline=(150, 144, 134))
        d.rectangle([sx(cx + 0.8), sy(5.0), sx(cx + 1.2), sy(3.5)], fill=(236, 231, 221), outline=(150, 144, 134))
        d.rectangle([sx(cx - 1.3), sy(1.9), sx(cx - 0.5), sy(0.0)], outline=(150, 144, 134), width=2)
        d.rectangle([sx(cx + 0.15), sy(1.9), sx(cx + 0.95), sy(1.0)], outline=(150, 144, 134), width=2)
        d.line([(sx(cx - 0.3), sy(2.36)), (sx(cx - 0.3), sy(1.84))], fill=(168, 134, 79), width=3)
        d.text((sx(cx) - 26, sy(4.45) - 22), "ev %d" % (s["cottage_x"].index(cx) + 1), fill=(90, 84, 76), font=f_small)
    # post lamp and tin
    d.line([(sx(-1.0), sy(0.0)), (sx(-1.0), sy(2.0))], fill=(150, 144, 134), width=3)
    tx, ty = s["tin"][0], s["tin"][1]
    d.rectangle([sx(tx) - 5, sy(ty) - 8, sx(tx) + 5, sy(ty) + 8], fill=(168, 134, 79))
    d.text((sx(tx) - 10, sy(ty) + 10), "mum", fill=(110, 100, 86), font=f_small)

    # things at their anchors
    glyph = {"window": "W", "morning_glory": "G", "evening_flower": "A", "cat": "C", "frost": "F",
             "laundry": "L", "smoke": "S", "sign": "T"}
    short = {"lit": "lit", "dark": "dark", "open": "open", "closed": "shut", "curled": "curled",
             "at_door": "door", "stretched": "stretch", "at_bowl": "bowl", "frost": "frost", "none": "-",
             "out": "out", "in": "in", "smoke": "smoke", "sun": "sun", "moon": "moon"}
    # labels stacked under each cottage so they never overlap
    per_cottage = {}
    for t in s["things"]:
        per_cottage.setdefault(t["cottage"], []).append(t)
    for c, things in per_cottage.items():
        cx = s["cottage_x"][c]
        for i, t in enumerate(things):
            ax, ay = t["anchor"][0], t["anchor"][1]
            band = band_of(t["local_hour"])
            col = hex_rgb(BAND_COLORS[band]) if t["owner"] >= 0 else (120, 120, 120)
            dark = mix(col, (0, 0, 0), 0.45) if t["owner"] >= 0 else (90, 90, 90)
            active = t["state_name"] not in ("dark", "closed", "none", "in")
            r = 7 if active else 4
            d.ellipse([sx(ax) - r, sy(ay) - r, sx(ax) + r, sy(ay) + r], fill=col if active else (245, 245, 245),
                      outline=dark, width=2)
            d.text((sx(ax) + 6, sy(ay) - 16), glyph[t["kind"]], fill=dark, font=f_small)
            # table under the cottage
            row = Y_GROUND + 22 + 16 * i
            label = "%s %s %s%s" % (glyph[t["kind"]], short.get(t["state_name"], t["state_name"]), t["clock"],
                                    " *" if t["forced"] else "")
            d.text((sx(cx - 1.8), row), label, fill=mix(col, (255, 255, 255), 0.25) if t["owner"] >= 0 else (200, 200, 200),
                   font=f_small)

    # motes
    for m in s["motes"]:
        x, y = m["pos"][0], m["pos"][1]
        r = max(1.5, m["scale"] * PX * 0.9)
        d.ellipse([sx(x) - r, sy(y) - r, sx(x) + r, sy(y) + r], fill=hex_rgb(m["color"]))

    # flames
    for fl in s["flames"]:
        if not fl["exists"]:
            continue
        x, y = fl["point"][0], fl["point"][1]
        if fl["lit"]:
            col = hex_rgb(fl["color"])
            d.ellipse([sx(x) - 7, sy(y) - 7, sx(x) + 7, sy(y) + 7], fill=col, outline=(60, 50, 40), width=2)
            label = "%s %s r%.1f%s" % (fl["name"], fl["clock"], fl["reach"], " sessiz" if fl["quiet"] else "")
            d.text((sx(x) + 9, sy(y) - 26), label, fill=mix(col, (0, 0, 0), 0.55), font=f_small)
        else:
            d.ellipse([sx(x) - 4, sy(y) - 4, sx(x) + 4, sy(y) + 4], outline=(120, 110, 100), width=1)

    # Lale and Lokum
    lx = s["lale"][0]
    d.rectangle([sx(lx) - 5, sy(1.3), sx(lx) + 5, sy(0.0)], fill=(250, 248, 244), outline=(80, 76, 70), width=2)
    d.ellipse([sx(lx) - 7, sy(1.6), sx(lx) + 7, sy(1.32)], fill=(250, 248, 244), outline=(80, 76, 70), width=2)
    d.text((sx(lx) - 14, sy(1.6) - 18), "Lale", fill=(60, 56, 50), font=f_small)
    kx = s["lokum"][0]
    d.chord([sx(kx) - 13, sy(0.3), sx(kx) + 13, sy(-0.3)], 180, 360, fill=(236, 231, 221), outline=(80, 76, 70), width=2)
    d.text((sx(kx) - 18, sy(0.0) + 4 - 40), "Lokum" + (" (kal)" if s["lokum_staying"] else ""), fill=(60, 56, 50), font=f_small)

    # header
    d.rectangle([0, 0, W, 44], fill=(28, 26, 24))
    title = "Saat Bahçesi · %s · gök %s (%s)" % (s["state"], s["sky_clock"], BAND_NAMES[sky_band])
    d.text((16, 8), title, fill=(244, 233, 208), font=f_big)
    info = "saatler: %d · zerre: %d · rehber: %s" % (
        s["distinct_hours"], len(s["motes"]), "".join(str(i + 1) if g else "-" for i, g in enumerate(s["guide"])))
    d.text((W - 16 - d.textlength(info, font=f_mid), 13), info, fill=(216, 180, 106), font=f_mid)
    legend = ("W pencere · G sabah sefası · A akşam sefası · C kedi · F kırağı · L çamaşır · S duman · T tabela  "
              "| renk: yaşadığı saatin bandı (gri = gök) · daire: alevin erimi (x-y kesiti; sessiz havuz soluk) · ince halka: erim + 0.3 m (çıkış payı)")
    d.text((16, H - 22), legend, fill=(200, 194, 184), font=f_small)
    return img


def run_tool(tool, args):
    return json.loads(subprocess.run([tool] + args, check=False, capture_output=True, text=True).stdout)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--tool", required=True)
    ap.add_argument("--out", required=True)
    ap.add_argument("states", nargs="*")
    a = ap.parse_args()
    os.makedirs(a.out, exist_ok=True)
    states = a.states or ["start", "t0d", "t1", "t2", "t0n", "t3", "t4", "t6", "foil", "end"]
    for name in states:
        s = run_tool(a.tool, ["dump-play"] if name == "end" else ["dump", name])
        img = Image.new("RGBA", (W, H), (0, 0, 0, 255))
        d = ImageDraw.Draw(img)
        img = draw_state(d, img, s)
        path = os.path.join(a.out, "%s.png" % name)
        img.convert("RGB").save(path, optimize=True)
        print("wrote", path)


if __name__ == "__main__":
    main()
