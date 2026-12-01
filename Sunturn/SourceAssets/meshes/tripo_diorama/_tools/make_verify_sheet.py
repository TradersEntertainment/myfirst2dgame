"""Turn the in-engine stills of ..\\verify into JPEGs and one labelled overview sheet.

    python -I make_verify_sheet.py [--keep-png] [--verify <folder>] [--out <file.jpg>]

Expects verify/<cc>_ch<N>_<state>.png (written by ue_silent.ps1 -Mode shot) or the .jpg made from it earlier.
Writes verify/<same name>.jpg for every PNG and verify/overview.jpg: five rows (one building each) and six
columns of 800 x 450 tiles, one per state: closed, parted (-SunturnPartDiorama), inside (-SunturnEnterDiorama),
parted_w and parted_e (parted, with the camera in the west / in the east), closed_b (the building's second
placement in the chapter, closed). A still that was not shot is no error: its tile is dark and says so.
--verify takes the stills from another folder; --out writes the sheet to another .jpg file (default:
overview.jpg in the folder of the stills).
"""
import argparse
import os

from PIL import Image, ImageDraw, ImageFont

HERE = os.path.dirname(os.path.abspath(__file__))
VERIFY = os.path.join(os.path.dirname(HERE), "verify")
ROWS = [("ege_ch1", "I · Saatli (Ege)"), ("kap_ch2", "II · Kapadokya"), ("jpn_ch3", "III · Kyoto"),
        ("prg_ch4", "IV · Prag"), ("kzy_ch5", "V · Kuzey")]
COLS = [("closed", "kapalı"), ("parted", "-SunturnPartDiorama"), ("inside", "-SunturnEnterDiorama"),
        ("parted_w", "yarık, kamera batıda"), ("parted_e", "yarık, kamera doğuda"), ("closed_b", "ikinci yerleşim, kapalı")]
NOT_SHOT = "çekilmedi"


def label_font(size):
    """A font that has the Turkish letters and the dash of the labels (Pillow's built-in one does not)."""
    for name in ("segoeui.ttf", "arial.ttf", "DejaVuSans.ttf"):
        try:
            return ImageFont.truetype(name, size)
        except OSError:
            continue
    return ImageFont.load_default()


def main():
    ap = argparse.ArgumentParser(description="Make the JPEGs and the overview sheet of the in-engine stills.")
    ap.add_argument("--keep-png", action="store_true", help="do not delete a PNG once its JPEG is written")
    ap.add_argument("--verify", default=VERIFY, help="the folder of the stills (default: ../verify)")
    ap.add_argument("--out", default=None, help="the sheet to write (default: overview.jpg in the folder of the stills)")
    a = ap.parse_args()
    verify = os.path.abspath(a.verify)
    out = os.path.abspath(a.out) if a.out else os.path.join(verify, "overview.jpg")
    if not os.path.isdir(verify):
        raise SystemExit(f"make_verify_sheet: no such folder: {verify}")
    stills = {os.path.normcase(os.path.join(verify, f"{stem}_{state}{ext}"))
              for stem, _ in ROWS for state, _ in COLS for ext in (".png", ".jpg")}
    if os.path.normcase(out) in stills:
        raise SystemExit(f"make_verify_sheet: --out {out} is the name of a still; give the sheet another name")
    if not out.lower().endswith((".jpg", ".jpeg")):
        raise SystemExit(f"make_verify_sheet: --out {out}: the sheet is a JPEG, name it .jpg")
    tw, th = 800, 450
    head = 26
    font = label_font(16)
    big = label_font(30)
    sheet = Image.new("RGB", (tw * len(COLS), (th + head) * len(ROWS)), (24, 24, 24))
    draw = ImageDraw.Draw(sheet)
    made = 0
    not_shot = []
    for r, (stem, title) in enumerate(ROWS):
        for c, (state, label) in enumerate(COLS):
            x, y = c * tw, r * (th + head) + head
            draw.text((x + 8, y - head + 3), f"{title} — pk_dio_{stem[:3]} — {label}", fill=(235, 235, 235), font=font)
            base = os.path.join(verify, f"{stem}_{state}")
            src = base + ".png" if os.path.isfile(base + ".png") else base + ".jpg"
            if not os.path.isfile(src):
                # not shot: a dark tile that says so; the label above it still tells which still it would be
                draw.rectangle([x + 2, y + 2, x + tw - 3, y + th - 3], fill=(36, 36, 36), outline=(58, 58, 58))
                left, top, right, bottom = draw.textbbox((0, 0), NOT_SHOT, font=big)
                draw.text((x + (tw - left - right) / 2, y + (th - top - bottom) / 2), NOT_SHOT, fill=(150, 150, 150), font=big)
                not_shot.append(f"{stem}_{state}")
                continue
            with Image.open(src) as opened:
                img = opened.convert("RGB")
            if src.endswith(".png"):
                img.save(base + ".jpg", quality=90, optimize=True)
                made += 1
                if not a.keep_png:
                    os.remove(src)
            sheet.paste(img.resize((tw, th), Image.LANCZOS), (x, y))
    os.makedirs(os.path.dirname(out), exist_ok=True)
    tmp = out + ".tmp"
    sheet.save(tmp, "JPEG", quality=88, optimize=True)
    os.replace(tmp, out)
    print(f"{made} stills converted to JPEG; overview: {out} ({os.path.getsize(out)} bytes, {sheet.width} x {sheet.height}, "
          f"{len(ROWS) * len(COLS) - len(not_shot)} stills)")
    if not_shot:
        print(f"not shot ({len(not_shot)} dark tiles): " + ", ".join(not_shot))


if __name__ == "__main__":
    main()
