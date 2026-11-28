"""Prepare the blind round for the colour script (QUALITY_BAR A-1: a blind viewer names the four faces of the day
from the strip, >= 4 of 5).

Makes a neutral folder /tmp/v<random hex>/ (its path names nothing) with:
  strip.jpg      the 16 unlabelled frames in story order, numbered 1..16 only (no captions, no draft label)
  1.jpg..16.jpg  the same frames, re-encoded, in the same order
  QUESTION.txt   the open question (Turkish and English), the same for every viewer
Prints the folder. The answer key and scoring rule are in previews/colour_script/blind/RUN.md (never shown to a
viewer). Run from pipeline/:  /opt/sunturn/venv/bin/python -m previz.colour_script.blind_prep
"""
import os
import secrets
import sys

from PIL import Image, ImageDraw, ImageFont

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.dirname(os.path.dirname(HERE)))
from previz.colour_script import beats as B  # noqa: E402

ROOT = os.path.abspath(os.path.join(HERE, "..", "..", ".."))
FR = os.path.join(ROOT, "previews", "colour_script", "frames")
FONT = "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf"

QUESTION = """Bu klasörde sırayla 16 küçük resim var (1.jpg ... 16.jpg; strip.jpg hepsini aynı sırayla gösteriyor).
Her resim için: günün hangi saatini gösteriyor sence? Olabildiğince kesin söyle (bir saat söyleyebiliyorsan söyle)
ve resimde sana bunu neyin söylettiğini bir cümleyle yaz. Sonra: resimler gruplara ayrılıyor mu? Ayrılıyorsa
grupları anlat. Son olarak: sıranın başından sonuna bir değişim görüyor musun?

There are 16 small pictures in this folder, in order (1.jpg ... 16.jpg; strip.jpg shows them all in the same
order). For each picture: what time of day does it show, in your view? Be as precise as you can (give an hour if
you can) and say in one sentence what in the picture tells you so. Then: do the pictures fall into groups? If so,
describe the groups. Finally: do you see a change from the start of the sequence to its end?
"""


def main():
    d = "/tmp/v" + secrets.token_hex(4)
    os.makedirs(d)
    tw, th = 240, 135
    strip = Image.new("RGB", (8 * tw, 2 * (th + 18)), (16, 16, 18))
    dr = ImageDraw.Draw(strip)
    f = ImageFont.truetype(FONT, 12)
    for k, b in enumerate(B.BEATS):
        im = Image.open(os.path.join(FR, b["id"] + ".png")).convert("RGB")
        im.save(os.path.join(d, "%d.jpg" % (k + 1)), quality=90)
        x, y = (k % 8) * tw, (k // 8) * (th + 18)
        strip.paste(im.resize((tw, th), Image.LANCZOS), (x, y))
        dr.text((x + 4, y + th + 2), str(k + 1), font=f, fill=(210, 205, 195))
    strip.save(os.path.join(d, "strip.jpg"), quality=90)
    with open(os.path.join(d, "QUESTION.txt"), "w") as fh:
        fh.write(QUESTION)
    print(d)


if __name__ == "__main__":
    main()
