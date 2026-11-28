"""The one sheet format: a titled JPEG of panels with pass / fail lines, and a JSON beside it.

    s = Sheet("Frame report", "pass_10_A.jpg · 1920x1080")
    s.panel(img, "160 px, five values")
    s.check("frame.hue_band_share", 0.94, note="blue 200-290")
    s.info("mean L 0.275")
    s.write("/path/out/name")   ->  name_report.jpg, name_report.json

Lines: green = pass, red = fail, grey = not measurable here (value None). A threshold marked [P] is a
starting value the golden slice will recalibrate. The JSON holds every check, every info line, the
panel captions and any extra data the plug-in attaches (s.data[...]).
"""
import json
import os
import textwrap

import numpy as np
from PIL import Image, ImageDraw, ImageFont

from . import thresholds

FONT_PATHS = ["/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf"]
FONT_BOLD = ["/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf"]
FONT_MONO = ["/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf"]
BG = (22, 22, 24)
FG = (220, 218, 210)
DIM = (140, 140, 140)
GREEN = (90, 200, 110)
RED = (235, 80, 70)


def font(size, bold=False, mono=False):
    for p in (FONT_MONO if mono else FONT_BOLD if bold else FONT_PATHS):
        if os.path.exists(p):
            return ImageFont.truetype(p, size)
    return ImageFont.load_default()


def to_image(a):
    """numpy float (0..1) / uint8 array or PIL image -> RGB PIL image."""
    if isinstance(a, Image.Image):
        return a.convert("RGB")
    a = np.asarray(a)
    if a.dtype != np.uint8:
        a = (np.clip(a, 0, 1) * 255 + 0.5).astype(np.uint8)
    if a.ndim == 2:
        a = np.stack([a] * 3, -1)
    return Image.fromarray(a[..., :3])


def fmt(v):
    if v is None:
        return "-"
    if isinstance(v, (bool, np.bool_)):
        return str(bool(v))
    if isinstance(v, (int, np.integer)):
        return str(int(v))
    if isinstance(v, (float, np.floating)):
        a = abs(float(v))
        return "%.3f" % v if a < 10 else "%.1f" % v
    return str(v)


def _clean(o):
    if isinstance(o, dict):
        return {str(k): _clean(v) for k, v in o.items()}
    if isinstance(o, (list, tuple)):
        return [_clean(v) for v in o]
    if isinstance(o, (np.floating,)):
        return round(float(o), 5)
    if isinstance(o, float):
        return round(o, 5)
    if isinstance(o, (np.integer,)):
        return int(o)
    if isinstance(o, np.bool_):
        return bool(o)
    if isinstance(o, np.ndarray):
        return _clean(o.tolist())
    return o


def d0_textlength(text, fnt):
    return ImageDraw.Draw(Image.new("RGB", (4, 4))).textlength(text, font=fnt)


def wrap_line(text, ncols, indent=2):
    """Wrap one sheet line to ncols characters; continuation lines are indented. Nothing is ever cut."""
    if len(text) <= ncols:
        return [text]
    w = textwrap.TextWrapper(width=ncols, subsequent_indent=" " * min(indent, ncols // 3),
                             break_long_words=True, break_on_hyphens=False)
    return w.wrap(text) or [text]


class Sheet:
    def __init__(self, title, subtitle="", panel_w=480):
        self.title = title
        self.subtitle = subtitle
        self.panel_w = panel_w
        self.panels = []
        self.checks = []
        self.infos = []
        self.info_styles = []
        self.data = {}
        self.min_w = 1300

    def panel(self, img, caption="", width=None):
        im = to_image(img)
        w = self.panel_w if width is None else (width or im.width)   # width=0: keep native size
        if w > 2000:                                                    # never wider than a sheet can show
            caption += " (scaled from %d px wide)" % w
            w = 2000
        if im.width != w:
            h = max(1, int(round(im.height * w / im.width)))
            im = im.resize((w, h), Image.NEAREST if im.width * 3 <= w else Image.LANCZOS)
        self.panels.append((im, caption))
        return im

    def check(self, key, value, note="", lo=None, hi=None, label=None):
        c = thresholds.check(key, value, lo, hi)
        c["note"] = note
        c["label"] = label or key
        self.checks.append(c)
        return c

    def info(self, text, style=None):
        """style: None (plain), "head" (bold heading), "warn" (red), "good" (green), "dim" (grey), "quote"
        (a quoted clause; wrapped lines are indented under it). Long lines are wrapped, never cut."""
        self.infos.append(text)
        self.info_styles.append(style)

    @property
    def failed(self):
        return [c for c in self.checks if c["pass"] is False]

    @property
    def passed(self):
        return not self.failed

    def render(self, max_w=1600):
        pad = 12
        f_t, f_s, f_c, f_l = font(26, True), font(15), font(14), font(14, mono=True)
        # lay panels into rows
        rows, row, x = [], [], pad
        for im, cap in self.panels:
            if row and x + im.width + pad > max_w:
                rows.append(row)
                row, x = [], pad
            row.append((im, cap))
            x += im.width + pad
        if row:
            rows.append(row)
        W = max([pad + sum(im.width + pad for im, _ in r) for r in rows] + [1300])
        W = min(max(W, self.min_w), max(max_w, self.min_w))
        W = max([W] + [im.width + 2 * pad for im, _ in self.panels])   # a wide panel widens the sheet
        H = 70
        for r in rows:
            H += max(im.height for im, _ in r) + 26
        line_h = 21
        cw = max(1.0, d0_textlength("M" * 10, f_l) / 10.0)
        ncols = max(40, int((W - 2 * pad) / cw))
        lines = []                                   # (text, colour, font)
        for c in self.checks:
            rng = "%s..%s" % ("" if c["lo"] is None else fmt(c["lo"]), "" if c["hi"] is None else fmt(c["hi"]))
            mark = "PASS" if c["pass"] else ("FAIL" if c["pass"] is False else "n/a ")
            col = GREEN if c["pass"] else (RED if c["pass"] is False else DIM)
            txt = "%s  %-34s %10s   want %-12s %s%s   %s" % (mark, c["label"], fmt(c["value"]), rng, c["bar"],
                                                       " [P]" if c["P"] else "", c["note"])
            for k, ln in enumerate(wrap_line(txt, ncols, 6)):
                lines.append((ln, col, f_l))
        styles = self.info_styles + [None] * (len(self.infos) - len(self.info_styles))
        for t, st in zip(self.infos, styles):
            col = {"warn": RED, "good": GREEN, "dim": DIM, "head": FG}.get(st, FG)
            ind = len(t) - len(t.lstrip(" ")) + (4 if st == "quote" else 2)
            for ln in wrap_line(t, ncols, ind):
                lines.append((ln, col, font(14, True, mono=False) if st == "head" else f_l))
        H += pad + line_h * (len(lines) + 2)
        out = Image.new("RGB", (W, H), BG)
        d = ImageDraw.Draw(out)
        d.text((pad, 10), self.title, font=f_t, fill=FG)
        n_f = len(self.failed)
        n_m = sum(1 for c in self.checks if c["pass"] is not None)
        verdict = ("%d / %d checks fail" % (n_f, n_m)) if n_f else ("%d / %d checks pass" % (n_m, n_m))
        d.text((W - pad - d.textlength(verdict, font=f_l), 16), verdict, font=f_l, fill=RED if n_f else GREEN)
        d.text((pad, 44), self.subtitle, font=f_s, fill=DIM)
        y = 70
        for r in rows:
            x = pad
            hmax = max(im.height for im, _ in r)
            for im, cap in r:
                out.paste(im, (x, y))
                d.text((x, y + im.height + 3), cap, font=f_c, fill=DIM)
                x += im.width + pad
            y += hmax + 26
        y += 4
        for ln, col, fnt in lines:
            d.text((pad, y), ln, font=fnt, fill=col)
            y += line_h
        return out

    def to_json(self):
        return _clean({"title": self.title, "subtitle": self.subtitle, "pass": self.passed,
                       "checks": self.checks, "info": self.infos,
                       "panels": [cap for _, cap in self.panels], "data": self.data})

    def write(self, prefix, quality=90):
        os.makedirs(os.path.dirname(os.path.abspath(prefix)), exist_ok=True)
        jpg = prefix + "_report.jpg"
        js = prefix + "_report.json"
        self.render().save(jpg, quality=quality)
        with open(js, "w", encoding="utf-8") as f:
            json.dump(self.to_json(), f, indent=1, ensure_ascii=False)
        return jpg, js
