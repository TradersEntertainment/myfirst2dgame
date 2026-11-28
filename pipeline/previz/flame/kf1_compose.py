"""KF1 A before / after for the flame book: pass 10, the first flame-book render, the close-out render; the
same crop of 1080p (x 0.30-0.52, y 0.40-0.76), each shown x2.

    python pipeline/previz/flame/kf1_compose.py --out previews/fx/flame/kf1/kf1_before_after.jpg
"""
import argparse
import os

from PIL import Image, ImageDraw, ImageFont

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.normpath(os.path.join(HERE, '..', '..', '..'))
CROP = (0.30, 0.40, 0.52, 0.76)


def font(sz):
    for p in ('/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf', 'C:/Windows/Fonts/arial.ttf'):
        if os.path.exists(p):
            return ImageFont.truetype(p, sz)
    return ImageFont.load_default()


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--out', required=True)
    a = ap.parse_args()
    p10 = Image.open(os.path.join(REPO, 'previews', 'kf1', 'pass_10_A.jpg')).convert('RGB')
    W, H = p10.size
    before = p10.crop((int(CROP[0] * W), int(CROP[1] * H), int(CROP[2] * W), int(CROP[3] * H)))
    kd = os.path.join(REPO, 'previews', 'fx', 'flame', 'kf1')
    panels = [('ÖNCE · KF1 A, geçiş 10', before),
              ('İLK ALEV KİTABI (27 Kasım)', Image.open(os.path.join(kd, 'kf1_after_crop_r1.jpg')).convert('RGB')),
              ('KAPANIŞ (28 Kasım): KF1 eski sert ışığı kaldırıldı, yumuşak kaynak, Lokum camı 0.6 nit', Image.open(os.path.join(kd, 'kf1_after_crop.jpg')).convert('RGB'))]
    pw, ph = before.size[0] * 2, before.size[1] * 2
    sheet = Image.new('RGB', (len(panels) * (pw + 10) + 10, ph + 50), (16, 16, 18))
    d = ImageDraw.Draw(sheet)
    for i, (t, im) in enumerate(panels):
        x = 10 + i * (pw + 10)
        d.text((x, 12), t, font=font(20), fill=(235, 230, 220))
        sheet.paste(im.resize((pw, ph), Image.LANCZOS), (x, 44))
    out = os.path.abspath(a.out)
    sheet.save(out, quality=90)
    print('wrote', out)


if __name__ == '__main__':
    main()
