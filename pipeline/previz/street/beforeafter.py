"""The owner's before / after sheet (from pipeline/):

    python -m previz.street.beforeafter        -> previews/street/once_sonra.jpg

Before = the old code-built first frame (previews/kf1/KF1_A.jpg); after = the street's dusk and arrival finals.
One pair per row, one Turkish line per pair (English below it, smaller). No name of the game anywhere.
"""
import os

from PIL import Image, ImageDraw, ImageFont

from . import common as C

BEFORE = os.path.join(C.REPO, 'previews', 'kf1', 'KF1_A.jpg')
ROWS = [
    ('sokak_gurup.jpg',
     'Önce: eski ilk kare, kodla kurulmuş kutu evler.  Sonra, gurup 18.49: üretilmiş parçalardan sokak; güneş solda yeni battı, pencereler birer birer yanıyor.',
     'Before: the old first frame, code-built boxes.  After, dusk 18:49: the street from generated pieces; the sun has just set on the left, the windows come on one by one.'),
    ('sokak_varis.jpg',
     'Önce: aynı eski kare.  Sonra, varış 05.17: ay ışığında gümüş duvarlar, sağda şafağın ilk ağarması; yalnız fırın ile kapıdaki fener uyanık.',
     'Before: the same old frame.  After, arrival 05:17: silver walls in moonlight, the first paleness on the right; only the bakery and the lantern by the door are awake.'),
]


def font(name, size):
    p = os.path.join(C.PIPE, 'ui', 'fonts', name)
    try:
        return ImageFont.truetype(p, size)
    except OSError:
        return ImageFont.load_default()


def main():
    pw, ph = 940, 529
    gap, pad, lab = 16, 28, 34
    text_h = 92
    W = pad * 2 + pw * 2 + gap
    H = pad + len(ROWS) * (lab + ph + text_h) + pad - 20
    sheet = Image.new('RGB', (W, H), (20, 20, 22))
    d = ImageDraw.Draw(sheet)
    f_lab = font('ui.ttf', 22)
    f_tr = font('ui.ttf', 21)
    f_en = font('ui.ttf', 16)
    before = Image.open(BEFORE).convert('RGB').resize((pw, ph), Image.LANCZOS)
    y = pad
    for name, tr, en in ROWS:
        after = Image.open(os.path.join(C.PREVIEWS, name)).convert('RGB').resize((pw, ph), Image.LANCZOS)
        d.text((pad, y + 4), 'ÖNCE', font=f_lab, fill=(150, 150, 150))
        d.text((pad + pw + gap, y + 4), 'SONRA', font=f_lab, fill=(232, 214, 186))
        y += lab
        sheet.paste(before, (pad, y))
        sheet.paste(after, (pad + pw + gap, y))
        y += ph + 12
        d.text((pad, y), tr, font=f_tr, fill=(236, 230, 218))
        d.text((pad, y + 32), en, font=f_en, fill=(150, 150, 150))
        y += text_h - 12
    out = os.path.join(C.PREVIEWS, 'once_sonra.jpg')
    sheet.save(out, quality=92)
    print('wrote', out, sheet.size)


if __name__ == '__main__':
    main()
