"""Compose previews/character/surreal/boya/first_look.png from the kit's raw parts (F7 cells) and F1."""
import sys
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont

OUT = Path(sys.argv[1]) if len(sys.argv) > 1 else Path(__file__).resolve().parents[4] / 'previews/character/surreal/boya'
FONT = Path(__file__).resolve().parents[3] / 'ui/fonts'
parts = OUT / 'parts'
W, H = 1920, 1080
im = Image.new('RGB', (W, H), (128, 128, 128))
x, base = 60, 560
for pose in ('stand', 'run', 'kneel'):
    c = Image.open(parts / ('F7_%s.png' % pose)).convert('RGBA')
    a = c.split()[3]
    bb = a.getbbox()
    c = c.crop((bb[0] - 4, 0, bb[2] + 4, c.height))
    ground = c.height - int(round(0.05 * 194 / 1.66))
    im.paste(Image.new('RGB', c.size, (0, 0, 0)), (x, base - ground), c.split()[3])
    x += c.width + 50
f1 = Image.open(OUT / 'F1_night_stand.jpg').convert('RGB')
crop = f1.crop((300, 360, 1260, 900))
im.paste(crop, (W - 960, H - 540))
im.paste(f1.resize((480, 270), Image.LANCZOS), (W - 960 - 500, H - 290))
d = ImageDraw.Draw(im)
fonts = [FONT / 'ui.ttf']
f = ImageFont.truetype(str(fonts[0]), 30) if fonts else ImageFont.load_default()
d.text((60, 40), 'Boya — ilk bakış: siluet 194 px (dur, koş, diz çök) ve kaba bir gece karesi (1:1 kesit ve bütün)', fill=(20, 20, 20), font=f)
d.text((60, 80), 'Boya — first look: silhouette at 194 px (stand, run, kneel) and a rough night frame (1:1 crop and whole)', fill=(40, 40, 40), font=f)
im.save(OUT / 'first_look.png')
print(OUT / 'first_look.png')
