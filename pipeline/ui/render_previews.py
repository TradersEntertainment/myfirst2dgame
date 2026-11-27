#!/usr/bin/env python3
"""render_previews.py - render every UI widget and screen of the core, in Turkish and English, to
previews/ui/<scenario>_<lang>.png.

Steps: (1) extract the notebook's lines verbatim from docs/design/NOTEBOOK.md (notebook_text.py);
(2) run native/build/st_ui_preview (the real st::Ui, from hand-made UiInputs) to write UI draw-list
dumps; (3) rasterise each dump with raster.py over a stand-in backdrop; (4) a contact sheet.

Fonts: the proposed set in pipeline/ui/fonts (EB Garamond, Cedarville Cursive, Caveat; see
pipeline/ui/fonts/FONTS.txt) unless --game-fonts asks for the fonts the game ships today.
Images: stand-ins drawn by make_stand_ins.py into pipeline/ui/images (sketches, postcards); the UI
only draws an image that the tool is told exists (--have), never a placeholder box.

Usage: /opt/sunturn/venv/bin/python pipeline/ui/render_previews.py [--only SUBSTR] [--tool PATH]
       [--game-fonts] [--out previews/ui] [--keep-dumps DIR]
"""
from __future__ import annotations

import argparse
import subprocess
import sys
import tempfile
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

sys.path.insert(0, str(Path(__file__).resolve().parent))
import raster  # noqa: E402

ROOT = Path(__file__).resolve().parents[2]
DATA = ROOT / "Sunturn/Content/Sunturn/Data"

# scenario prefix -> backdrop (the picture under the UI; stand-ins, see raster.backdrop)
BACKDROPS = [
    ("title_kapadokya", "dawn"), ("title_saatli", "night"), ("title_kuzey", "blue"),
    ("astrolabe_1", "night"), ("astrolabe_2", "dawn"), ("astrolabe_3", "blue"), ("astrolabe_4", "night"),
    ("astrolabe_5", "night"), ("astrolabe_6", "day"), ("astrolabe_7", "dawn"), ("astrolabe_8", "night"),
    ("prompts_kindle_lens", "day"), ("prompts_kindle", "night"), ("prompts_meet", "night"),
    ("prompts_controls_keyboard", "dawn"), ("prompts_controls_gamepad", "day"), ("prompts_astrolabe", "dawn"),
    ("notebook", "night"), ("caption", "blue"), ("bubble", "day"), ("pause_menu_volume", "blue"),
    ("pause", "night"), ("language", "black"), ("journal", "night"), ("debug", "day"),
]


def backdrop_for(name: str) -> str:
    for prefix, bg in BACKDROPS:
        if name.startswith(prefix):
            return bg
    return "night"


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--only", default="")
    ap.add_argument("--tool", default=str(ROOT / "native/build/st_ui_preview"))
    ap.add_argument("--game-fonts", action="store_true")
    ap.add_argument("--out", default=str(ROOT / "previews/ui"))
    ap.add_argument("--keep-dumps", default="")
    ap.add_argument("--ss", type=int, default=3)
    a = ap.parse_args()

    subprocess.run([sys.executable, str(ROOT / "pipeline/ui/notebook_text.py")], check=True)
    images = ROOT / "pipeline/ui/images"
    if not images.exists() or not any(images.glob("*.png")):
        subprocess.run([sys.executable, str(ROOT / "pipeline/ui/make_stand_ins.py")], check=True)
    have = sorted(p.stem for p in images.glob("*.png"))
    out = Path(a.out)
    out.mkdir(parents=True, exist_ok=True)
    dumps = Path(a.keep_dumps) if a.keep_dumps else Path(tempfile.mkdtemp(prefix="st_ui_dumps_"))
    dumps.mkdir(parents=True, exist_ok=True)
    cmd = [a.tool, "--data", str(DATA), "--text", str(ROOT / "pipeline/ui/preview_text.json"), "--out", str(dumps),
           "--have", ",".join(have)]
    r = subprocess.run(cmd, capture_output=True, text=True)
    sys.stderr.write(r.stderr)
    if r.returncode == 2:
        print("st_ui_preview failed", file=sys.stderr)
        return 2
    fonts = raster.GAME_FONTS if a.game_fonts else raster.PROPOSED_FONTS
    rendered = []
    for dump in sorted(dumps.glob("*.json")):
        name = dump.stem
        if a.only and a.only not in name:
            continue
        scen = name.rsplit("_", 1)[0]
        png = out / f"{name}{'_gamefonts' if a.game_fonts else ''}.png"
        missing, n = raster.render(dump, png, fonts, images, backdrop_for(scen), a.ss)
        rendered.append(png)
        print(f"{png.name}  ({n} commands{', MISSING ' + ','.join(sorted(missing)) if missing else ''})")
    if not a.only and not a.game_fonts:
        contact_sheet(sorted(rendered), out / "_contact_sheet.jpg")
    return 0


def contact_sheet(pngs, path: Path, cols: int = 4, w: int = 480):
    pngs = [p for p in pngs if p.name.endswith("_tr.png")]
    if not pngs:
        return
    h = w * 9 // 16
    rows = (len(pngs) + cols - 1) // cols
    sheet = Image.new("RGB", (cols * w, rows * (h + 26)), (18, 18, 20))
    d = ImageDraw.Draw(sheet)
    f = ImageFont.truetype(str(raster.PROPOSED_FONTS / "ui.ttf"), 16)
    for i, p in enumerate(pngs):
        im = Image.open(p).convert("RGB").resize((w, h), Image.LANCZOS)
        x, y = (i % cols) * w, (i // cols) * (h + 26)
        sheet.paste(im, (x, y))
        d.text((x + 8, y + h + 4), p.stem, font=f, fill=(216, 208, 190))
    sheet.save(path, quality=88)
    print(path.name)


if __name__ == "__main__":
    sys.exit(main())
