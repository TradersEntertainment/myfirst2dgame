#!/usr/bin/env python3
"""draw_goal.py - pass J-2 (J5, "light them all"): zone 2 with the HUD's goal line, the hint beside a lamp and
the end state, from `feel_tool dump-goal` (the lab's own lines, lamps and sky hour).

    draw_goal.py --dump <goal.json> --out previews/feel_lab/goal.png

A diagram of what the shell draws (the line under the title, Turkish first; the hint projected beside its lamp;
the sky's hour), not a render: the real look is for the PC round's stills."""
import argparse
import json

from PIL import Image, ImageDraw, ImageFont

INK = (40, 38, 36)
FAINT = (120, 114, 106)
CHALK = (236, 231, 221)
G = -0.46


def font(size):
    for name in ("DejaVuSans.ttf", "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf"):
        try:
            return ImageFont.truetype(name, size)
        except OSError:
            pass
    return ImageFont.load_default()


F13, F16, F20, F24, F28 = font(13), font(16), font(20), font(24), font(28)


def hour_colour(h):
    if h < 0:
        return None
    hh = (h // 60) % 24
    if hh >= 21 or hh < 4:
        return (140, 158, 255)
    if hh < 10:
        return (255, 184, 140)
    if hh < 16:
        return (255, 230, 178)
    return (255, 128, 46)


def sky(hour):
    # a day sky toward a dusk sky (a diagram of the slide, not the engine's table)
    k = max(0.0, min(1.0, (hour - 9.0) / (19.25 - 9.0)))
    day, dusk = (226, 230, 232), (120, 92, 110)
    return tuple(int(day[i] + (dusk[i] - day[i]) * k) for i in range(3))


def panel(img, m, x0, y0, w, h):
    d = ImageDraw.Draw(img)
    d.rectangle([x0, y0, x0 + w, y0 + h], fill=sky(m["sky_hour"]))
    xs0, xs1 = 52.6, 74.8
    k = w / (xs1 - xs0)
    ground = y0 + h - 70

    def p(x, y):
        return (x0 + (x - xs0) * k, ground - (y - G) * k)

    d.rectangle([x0, ground, x0 + w, y0 + h], fill=(206, 200, 188))
    for lamp in m["lamps"]:
        fx, fy = lamp["x"], lamp["y"]
        a, b = p(fx - 0.05, G), p(fx + 0.05, G + 2.48)
        d.rectangle([a[0], b[1], b[0], a[1]], fill=CHALK, outline=(150, 144, 134))
        c = p(fx, fy)
        col = hour_colour(lamp["hour"]) if lamp["lit"] else None
        r = 0.16 * k
        if col:
            for rr, al in ((2.6, 40), (1.7, 80)):
                ov = Image.new("RGBA", img.size, (0, 0, 0, 0))
                ImageDraw.Draw(ov).ellipse([c[0] - r * rr, c[1] - r * rr, c[0] + r * rr, c[1] + r * rr], fill=col + (al,))
                img.alpha_composite(ov)
            d.ellipse([c[0] - r, c[1] - r, c[0] + r, c[1] + r], fill=col, outline=(120, 90, 50))
        else:
            d.ellipse([c[0] - r, c[1] - r, c[0] + r, c[1] + r], fill=(180, 182, 186), outline=(110, 110, 116))
        hh = "%d:%02d" % (lamp["hour"] // 60, lamp["hour"] % 60) if lamp["lit"] else "-"
        d.text((c[0] - 20, ground + 8), lamp["id"].replace("post_", "post "), fill=FAINT, font=F13)
        d.text((c[0] - 20, ground + 24), hh, fill=FAINT, font=F13)
    hx, hy = m["her"]
    a, b = p(hx - 0.2, hy), p(hx + 0.2, hy + 1.7)
    d.rectangle([a[0], b[1], b[0], a[1]], fill=(222, 214, 200), outline=(60, 56, 52))
    pc = hour_colour(m["pole_hour"]) if m["pole_lit"] else None
    tip = p(hx - 0.55, hy + 2.3)
    d.line([p(hx + 0.2, hy + 0.5), tip], fill=(70, 60, 50), width=3)
    if pc:
        d.ellipse([tip[0] - 6, tip[1] - 6, tip[0] + 6, tip[1] + 6], fill=pc)
    # the HUD (the shell: x 48, y 112 on the 1920 x 1080 canvas: under the title)
    dusk = m["sky_hour"] > 15.0      # the shell draws the end's lines in cream on the darkened sky
    ink, faint = ((244, 233, 208), (230, 218, 196)) if dusk else (INK, FAINT)
    for i, line in enumerate(m["lines"]):
        d.text((x0 + 18, y0 + 14 + 34 * i), line, fill=ink if i == 0 else faint, font=F28 if i == 0 else F20)
    if m["hint"]:
        c = p(m["hint"]["x"], m["hint"]["y"])
        tw = d.textlength(m["hint"]["text"], font=F16)
        d.text((min(max(c[0] - tw / 2, x0 + 4), x0 + w - tw - 4), c[1] - 22), m["hint"]["text"], fill=INK, font=F16)
    d.text((x0 + w - 300, y0 + h - 22), "sky %.2f h" % m["sky_hour"], fill=INK, font=F13)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--dump", required=True)
    ap.add_argument("--out", required=True)
    a = ap.parse_args()
    moments = json.load(open(a.dump))["moments"]
    W, PH = 1600, 420
    img = Image.new("RGBA", (W, 90 + len(moments) * (PH + 50)), (246, 243, 237, 255))
    d = ImageDraw.Draw(img)
    d.text((30, 16), "Feel lab J5 (pass J-2): \"light them all\" - the HUD line, the hint, the end (zone 2, from the lab's own state)",
           fill=INK, font=F24)
    d.text((30, 52), "lamps that count: the six posts; post 5 takes only 05:00-09:00; the clock starts at the first strike; "
           "at the end the sky slides to dusk over 3 s and E starts again", fill=FAINT, font=F16)
    y = 90
    for m in moments:
        d.text((30, y + 8), m["label"], fill=INK, font=F20)
        panel(img, m, 30, y + 38, W - 60, PH)
        y += PH + 50
    img.convert("RGB").save(a.out)
    print("wrote", a.out)


if __name__ == "__main__":
    main()
