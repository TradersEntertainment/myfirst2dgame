"""Interface meters (design-ux DX1; QUALITY_BAR U-3, U-4, U-5).

    python -m judge ux text     <ui_dump.json | dir> --out ...            body height of every text run
    python -m judge ux contrast <ui_dump.json> --over render.jpg --out ...  WCAG ratio over the real picture
    python -m judge ux cvd      <image> --out ...                          normal / protan / deutan / tritan / grey / 25 %
    python -m judge ux bands    [--bands bands.json] --out ...             dE00 matrix of the hour bands per simulation
    python -m judge ux bindings [--source Core/st_ui.cpp] --out ...        one input, two verbs, one context?

- Body height (Xbox Accessibility Guideline 101's method): top of the ascender ('d') to the bottom of the
  descender ('p') of the run's own font at its drawn size, in pixels of the 1920x1080 canvas; scaled by
  2/3 for 1280x800. Fails < 26 px (1080p) and < 9 px (1280x800).
- Contrast: the dump is drawn over the render without the text itself (pipeline/ui/raster.py, reused, not
  copied); copies of a run within 0.3 em (st_ui's halos) are drawn into that background, so the halo is
  credited; for each run the pixels under the inner 80 % of its box give the 10th-percentile worst WCAG
  ratio against the run's colour (alpha-blended over that pixel).
- Colour vision: Machado 2009 at severity 1.0 (judge.color). Bands: the seven hour colours of MECHANIC
  R7.1; cross-side pairs (morning side = before dawn, dawn, day; evening side = night, sunset, blue, evening)
  must stay >= 15 dE00 [P] apart under every simulation.
- Bindings: parses ui_glyph_spec() in Core/st_ui.cpp; contexts and the signed table from ux_contexts.json.
"""
import argparse
import glob
import itertools
import json
import os
import re
import sys
from functools import lru_cache

import numpy as np
from PIL import Image, ImageDraw, ImageFont

from . import color
from . import sheet as S


def _read_json(p):
    with open(p, encoding="utf-8") as f:
        return json.load(f)


def _lines(p):
    with open(p, encoding="utf-8") as f:
        return f.read().splitlines(True)

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(os.path.dirname(HERE))
GAME_FONTS = os.path.join(REPO, "Sunturn/Content/Sunturn/Data/fonts")
ST_UI = os.path.join(REPO, "Sunturn/Source/Sunturn/Core/st_ui.cpp")

BANDS = {  # MECHANIC.md R7.1 (index, Turkish name, English, colour, side)
    "night": ("gece", "#8AFFC8", "evening"), "predawn": ("tan öncesi", "#B4A8F0", "morning"),
    "dawn": ("şafak", "#FFA8B8", "morning"), "day": ("gündüz", "#FFF2B0", "morning"),
    "sunset": ("akşamüstü", "#FFB347", "evening"), "blue": ("mavi saat", "#7EA2FF", "evening"),
    "evening": ("akşam", "#FF5E3A", "evening"),
}


# ---------------------------------------------------------------- text body height

@lru_cache(maxsize=64)
def _font(fonts_dir, name, px):
    for n in (name, "ui"):
        p = os.path.join(fonts_dir, n + ".ttf")
        if os.path.exists(p):
            return ImageFont.truetype(p, max(1, int(round(px))))
    return ImageFont.truetype(S.FONT_PATHS[0], max(1, int(round(px))))


def body_height(font_name, size, fonts_dir=GAME_FONTS):
    """Ascender top of 'd' to descender bottom of 'p' (pixels), measured at 4x and scaled back."""
    f = _font(fonts_dir, font_name, size * 4)
    top = f.getbbox("d", anchor="ls")[1]
    bot = f.getbbox("p", anchor="ls")[3]
    return (bot - top) / 4.0


def text_runs(dump):
    for i, c in enumerate(dump.get("cmds", [])):
        if c.get("k") == "text" and c.get("s"):
            yield i, c


def text_meter(dumps, fonts_dir=GAME_FONTS):
    rows = []
    for name, d in dumps:
        for (i, c), _halo in group_runs(d):
            bh = body_height(c.get("font", "ui"), c.get("size", 32), fonts_dir)
            rows.append({"dump": name, "i": i, "s": c["s"][:40], "font": c.get("font", "ui"), "size": c.get("size"),
                         "body_1080": round(bh, 1), "body_800": round(bh * 2 / 3, 1)})
    sh = S.Sheet("Text body-height meter", "%d text runs in %d dumps · fonts %s" % (len(rows), len(dumps), fonts_dir), panel_w=900)
    if rows:
        worst = min(rows, key=lambda r: r["body_1080"])
        small = [r for r in rows if r["body_1080"] < 26]
        sh.check("ux.text_body_px_1080", worst["body_1080"], label="smallest body height at 1080p (px)",
                 note="%r (%s %s px) in %s; %d of %d runs < 26" % (worst["s"], worst["font"], worst["size"], worst["dump"], len(small), len(rows)))
        sh.check("ux.text_body_px_800", worst["body_800"], label="smallest body height at 1280x800 (px)",
                 note="warn < 12: %d runs" % sum(1 for r in rows if r["body_800"] < 12))
        # histogram panel
        im = Image.new("RGB", (900, 160), (16, 16, 18))
        d = ImageDraw.Draw(im)
        v = np.array([r["body_1080"] for r in rows])
        hist, edges = np.histogram(v, bins=40, range=(0, 80))
        for k, h in enumerate(hist):
            x = 20 + k * 21
            col = (235, 80, 70) if edges[k + 1] <= 26 else (90, 200, 110)
            d.rectangle([x, 140 - 120 * h / max(1, hist.max()), x + 18, 140], fill=col)
        for k in range(0, 81, 10):
            d.text((20 + k / 2 * 21, 143), str(k), font=S.font(10), fill=(140, 140, 140))
        sh.panel(im, "body heights at 1080p (px); red = under 26")
        sh.data["small_runs"] = sorted(small, key=lambda r: r["body_1080"])[:60]
    sh.data["runs"] = len(rows)
    return sh, rows


# ---------------------------------------------------------------- contrast over the picture

def _raster():
    sys.path.insert(0, os.path.join(REPO, "pipeline", "ui"))
    import raster  # noqa: E402  (the UI team's rasteriser, reused as is)
    return raster


def group_runs(dump):
    """Text runs with the same string within 0.3 em of each other are one run: the most opaque member is the
    text, the others are its halo or shadow (st_ui draws halos as offset translucent copies)."""
    groups = []
    for i, c in text_runs(dump):
        size = c.get("size", 32)
        for g in groups:
            h = g[0][1]
            if h["s"] == c["s"] and abs(h.get("x", 0) - c.get("x", 0)) < 0.3 * size and abs(h.get("y", 0) - c.get("y", 0)) < 0.3 * size:
                g.append((i, c))
                break
        else:
            groups.append([(i, c)])
    out = []
    for g in groups:
        main = max(g, key=lambda ic: (ic[1].get("c", [1, 1, 1, 1]) + [1])[3])
        out.append((main, [ic for ic in g if ic is not main]))
    return out


def contrast_meter(dump, render_img, fonts_dir=GAME_FONTS, name="ui"):
    raster = _raster()
    from pathlib import Path
    W, H = dump.get("canvas", [1920, 1080])
    base = render_img.convert("RGB").resize((W, H), Image.LANCZOS)
    groups = group_runs(dump)
    main_ids = {m[0] for m, _ in groups}
    r = raster.Raster(Path(fonts_dir), None, ss=1)
    for i, c in enumerate(dump.get("cmds", [])):
        if i not in main_ids:                       # everything but the text itself: halos and shadows included
            r.draw(c)
    ui = r.result(1.0)
    bg = base.convert("RGBA")
    bg.alpha_composite(ui)
    bga = np.asarray(bg.convert("RGB"), np.float64) / 255.0
    rows = []
    for (i, c), halo in groups:
        size = c.get("size", 32)
        f = _font(fonts_dir, c.get("font", "ui"), size)
        w = f.getlength(c["s"])
        x, y = c.get("x", 0), c.get("y", 0)
        if c.get("align") == "center":
            x -= w / 2
        elif c.get("align") == "right":
            x -= w
        x0, x1 = x + 0.1 * w, x + 0.9 * w
        y0, y1 = y + 0.1 * size * 1.2, y + 0.9 * size * 1.2
        sub = bga[max(0, int(y0)):max(int(y0) + 1, int(y1)), max(0, int(x0)):max(int(x0) + 1, int(x1))]
        if sub.size == 0:
            continue
        col = np.array(c.get("c", [1, 1, 1, 1]), float)
        a = col[3] if len(col) > 3 else 1.0
        fg = col[:3] * a + sub * (1 - a)
        ratios = color.contrast_ratio(fg, sub).ravel()
        rows.append({"i": i, "s": c["s"][:40], "alpha": round(float(a), 3), "halo_copies": len(halo),
                     "ratio_p10": round(float(np.percentile(ratios, 10)), 2)})
    sh = S.Sheet("Contrast meter · " + name, "%d text runs over the picture (halo copies credited to the background)" % len(rows), panel_w=900)
    sh.panel(bg.convert("RGB"), "the picture with the UI's layers and halos, text itself removed")
    if rows:
        worst = min(rows, key=lambda r: r["ratio_p10"])
        sh.check("ux.contrast", worst["ratio_p10"], label="worst text contrast (p10, WCAG)",
                 note="%r; %d of %d runs < 4.5" % (worst["s"], sum(1 for r in rows if r["ratio_p10"] < 4.5), len(rows)))
        for r_ in sorted(rows, key=lambda r: r["ratio_p10"])[:8]:
            sh.info("%5.2f : 1   %-30s alpha %.2f, %d halo copies" % (r_["ratio_p10"], r_["s"], r_["alpha"], r_["halo_copies"]))
    sh.data["runs"] = rows
    return sh, rows


# ---------------------------------------------------------------- colour vision

SIMS = ["normal", "protan", "deutan", "tritan", "grey"]


def cvd_sheet(img_arr, name="image"):
    sh = S.Sheet("Colour-vision sheet · " + name, "Machado 2009 severity 1.0; greyscale by relative luminance", panel_w=520)
    for k in SIMS:
        sh.panel(color.simulate(img_arr, k), k)
    small = S.to_image(img_arr)
    small = small.resize((max(1, small.width // 4), max(1, small.height // 4)), Image.LANCZOS)
    sh.panel(small, "25 % size", width=0)
    return sh


def band_matrix(bands=None, thr=None):
    bands = bands or BANDS
    names = list(bands)
    res = {}
    worst = {}
    for k in SIMS[:4]:
        lab = {n: color.srgb_to_lab(color.simulate(color.hex_to_rgb(bands[n][1]), k)) for n in names}
        M = np.zeros((len(names), len(names)))
        for i, j in itertools.combinations(range(len(names)), 2):
            M[i, j] = M[j, i] = float(color.ciede2000(lab[names[i]], lab[names[j]]))
        res[k] = M
        cross = [(M[i, j], names[i], names[j]) for i, j in itertools.combinations(range(len(names)), 2)
                 if bands[names[i]][2] != bands[names[j]][2]]
        worst[k] = min(cross)
    return names, res, worst


def bands_sheet(bands=None):
    bands = bands or BANDS
    names, res, worst = band_matrix(bands)
    sh = S.Sheet("Hour bands · dE00 under colour-vision simulations",
                 "MECHANIC R7.1 colours; boxed = cross-side pair (morning side vs evening side)", panel_w=440)
    cell = 52
    for k in SIMS[:4]:
        M = res[k]
        n = len(names)
        im = Image.new("RGB", (90 + n * cell, 40 + n * cell), (16, 16, 18))
        d = ImageDraw.Draw(im)
        f = S.font(10)
        for i, nm in enumerate(names):
            sw = color.simulate(color.hex_to_rgb(bands[nm][1]), k)
            colr = tuple(int(255 * v) for v in np.clip(sw, 0, 1))
            d.rectangle([4, 40 + i * cell + 8, 20, 40 + i * cell + 24], fill=colr)
            d.text((24, 40 + i * cell + 10), nm, font=f, fill=(200, 200, 200))
            d.rectangle([90 + i * cell + 8, 4, 90 + i * cell + 24, 20], fill=colr)
            d.text((90 + i * cell + 2, 24), nm[:7], font=f, fill=(160, 160, 160))
        for i in range(n):
            for j in range(n):
                if i == j:
                    continue
                v = M[i, j]
                cross = bands[names[i]][2] != bands[names[j]][2]
                bad = cross and v < 15
                fill = (120, 30, 28) if bad else ((40, 40, 46) if v < 15 else (24, 24, 26))
                x, y = 90 + j * cell, 40 + i * cell
                d.rectangle([x, y, x + cell - 2, y + cell - 2], fill=fill, outline=(200, 200, 200) if cross else None)
                d.text((x + 10, y + 18), "%.1f" % v, font=S.font(12), fill=(235, 235, 235))
        sh.panel(im, k, width=0)
        v, a, b = worst[k]
        sh.check("ux.band_de00_cross", v, label="closest cross-side pair, %s" % k, note="%s / %s" % (a, b))
    sh.data["matrices"] = {k: res[k].round(2).tolist() for k in res}
    sh.data["names"] = names
    return sh, worst


# ---------------------------------------------------------------- binding lint

CASE = re.compile(r'case\s+UiAction::(\w+)\s*:\s*return\s+pad\s*\?\s*GlyphSpec\{GlyphShape::(\w+),\s*"([^"]*)",\s*"([^"]*)"\}\s*:'
                  r'\s*GlyphSpec\{GlyphShape::(\w+),\s*"([^"]*)",\s*"([^"]*)"\}')


def _input_ids(shape, a, b):
    """Physical inputs a glyph stands for (a pair glyph stands for two)."""
    if shape in ("KeyPair", "KeyColumn"):
        return ["Key:%s" % a, "Key:%s" % b]
    if shape == "ShoulderPair":
        return ["Shoulder:%s" % a, "Shoulder:%s" % b]
    if shape in ("Stick", "DpadVertical", "View", "Menu", "SpaceBar", "MouseLeft", "MouseWheel"):
        return [shape + (":" + b if shape == "Stick" and b else "")]
    return ["%s:%s" % (shape, a)]


def parse_glyph_table(src_text):
    table = {}
    for m in CASE.finditer(src_text):
        act, ps, pa, pb, ks, ka, kb = m.groups()
        table[act] = {"pad": _input_ids(ps, pa, pb), "kb": _input_ids(ks, ka, kb),
                      "pad_glyph": "%s:%s" % (ps, pa) if pa else ps, "kb_glyph": "%s:%s" % (ks, ka) if ka else ks}
    return table


def function_uses(src_text, fname):
    m = re.search(r"\n[\w:<>&* ]*\b%s\([^)]*\)\s*\{" % re.escape(fname), src_text)
    if not m:
        return set()
    end = src_text.find("\n}\n", m.end())
    return set(re.findall(r"UiAction::(\w+)", src_text[m.end():end if end > 0 else None]))


def _conflicts(table, contexts):
    conflicts, unbound = [], []
    for cname, acts in contexts.items():
        for dev in ("pad", "kb"):
            use = {}
            for a in acts:
                if a not in table:
                    unbound.append({"context": cname, "action": a})
                    continue
                for inp in table[a][dev]:
                    if inp == "Stick:v" and a in ("Up", "Down"):
                        inp = "Stick:v:" + a                # the stick's two directions are two inputs
                    use.setdefault(inp, []).append(a)
            for inp, a in use.items():
                if len(set(a)) > 1:
                    conflicts.append({"context": cname, "device": dev, "input": inp, "actions": sorted(set(a))})
    return conflicts, unbound


def binding_lint(src_text, ctx=None):
    """Conflicts in the glyph table as written; drift from ACTION 2.2's signed table; and the conflicts a
    one-verb-at-a-time migration to ACTION 2.2 would create (e.g. moving Strike to J while the book is on J)."""
    ctx = ctx or _read_json(os.path.join(HERE, "ux_contexts.json"))
    table = parse_glyph_table(src_text)
    contexts = {k: list(v) for k, v in ctx["contexts"].items()}
    for fname, cname in ctx.get("functions", {}).items():
        if fname.startswith("_"):
            continue
        for a in sorted(function_uses(src_text, fname)):
            if a not in contexts.setdefault(cname, []):
                contexts[cname].append(a)
    conflicts, unbound = _conflicts(table, contexts)
    unbound = [dict(t) for t in sorted({tuple(sorted(u.items())) for u in unbound})]
    drift = []
    for a, exp in ctx.get("expected", {}).items():
        if a in table:
            for dev in ("pad", "kb"):
                got = table[a][dev + "_glyph"]
                if got != exp[dev]:
                    drift.append({"action": a, "device": dev, "glyph": got, "ACTION_2_2": exp[dev]})
    for d in drift:
        moved = {k: dict(v) for k, v in table.items()}
        shp, _, lab = d["ACTION_2_2"].partition(":")
        moved[d["action"]][d["device"]] = _input_ids(shp, lab, "")
        for c in _conflicts(moved, contexts)[0]:
            if d["action"] in c["actions"] and c["device"] == d["device"]:
                c["if_moved"] = "%s to %s" % (d["action"], d["ACTION_2_2"])
                conflicts.append(c)
    hand = []
    for a in ctx.get("right_hand_actions", []):
        if a in table:
            k = table[a]["kb_glyph"]
            if k.startswith("Key:") and k[4:] not in ctx["right_hand_keys"]:
                hand.append({"action": a, "key": k})
    shared = []
    allacts = {a for v in contexts.values() for a in v}
    for dev in ("pad", "kb"):
        use = {}
        for a in sorted(allacts & set(table)):
            for inp in table[a][dev]:
                use.setdefault(inp, []).append(a)
        for inp, a in use.items():
            if len(a) > 1:
                shared.append({"device": dev, "input": inp, "actions": a})
    return {"table": table, "contexts": contexts, "conflicts": conflicts, "unbound": unbound, "drift": drift,
            "wrong_hand": hand, "shared": shared}


def bindings_sheet(src_path=ST_UI, ctx=None, src_text=None):
    text = src_text if src_text is not None else "".join(_lines(src_path))
    r = binding_lint(text, ctx)
    sh = S.Sheet("Binding lint", "%s · %d actions parsed" % (src_path, len(r["table"])), panel_w=900)
    sh.check("ux.binding_conflicts", len(r["conflicts"]), label="one input, two verbs, one context",
             note="; ".join("%s %s %s: %s" % (c["context"], c["device"], c["input"], "/".join(c["actions"])) for c in r["conflicts"])[:150])
    for c in r["conflicts"]:
        sh.info("CONFLICT  %-9s %-3s %-16s %s%s" % (c["context"], c["device"], c["input"], " + ".join(c["actions"]),
                                                  ("   (if %s, as ACTION 2.2 signs)" % c["if_moved"]) if c.get("if_moved") else ""))
    for d in r["drift"]:
        sh.info("DRIFT     %-9s %-3s glyph %s, ACTION 2.2 says %s" % (d["action"], d["device"], d["glyph"], d["ACTION_2_2"]))
    for u in r["unbound"]:
        sh.info("UNBOUND   %s in %s" % (u["action"], u["context"]))
    for h in r["wrong_hand"]:
        sh.info("HAND      %s on %s (not under the right hand)" % (h["action"], h["key"]))
    for s_ in r["shared"]:
        sh.info("shared across contexts (allowed): %s %s: %s" % (s_["device"], s_["input"], ", ".join(s_["actions"])))
    sh.data.update({k: v for k, v in r.items()})
    return sh, r


# ---------------------------------------------------------------- CLI

def _load_dumps(p):
    files = sorted(glob.glob(os.path.join(p, "*.json"))) if os.path.isdir(p) else [p]
    return [(os.path.basename(f), _read_json(f, encoding="utf-8")) for f in files]


def main(argv=None):
    ap = argparse.ArgumentParser(prog="judge ux")
    ap.add_argument("tool", choices=["text", "contrast", "cvd", "bands", "bindings"])
    ap.add_argument("path", nargs="?")
    ap.add_argument("--over", default="")
    ap.add_argument("--fonts", default=GAME_FONTS)
    ap.add_argument("--bands", default="")
    ap.add_argument("--source", default=ST_UI)
    ap.add_argument("--out", required=True)
    a = ap.parse_args(argv)
    if a.tool == "text":
        sh, _ = text_meter(_load_dumps(a.path), a.fonts)
    elif a.tool == "contrast":
        sh, _ = contrast_meter(_read_json(a.path, encoding="utf-8"), Image.open(a.over), a.fonts, os.path.basename(a.path))
    elif a.tool == "cvd":
        sh = cvd_sheet(np.asarray(Image.open(a.path).convert("RGB"), np.float64) / 255, os.path.basename(a.path))
    elif a.tool == "bands":
        sh, _ = bands_sheet(_read_json(a.bands) if a.bands else None)
    else:
        sh, _ = bindings_sheet(a.source)
    jpg, _ = sh.write(a.out)
    for c in sh.checks:
        print("%-5s %-40s %s  %s" % ({True: "PASS", False: "FAIL", None: "n/a"}[c["pass"]], c["label"], S.fmt(c["value"]), c["note"]))
    for t in sh.infos:
        print("      " + t)
    print(jpg)
    return 0 if sh.passed else 1
