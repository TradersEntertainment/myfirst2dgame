"""Contact sheets with small labels.

usage: python sheet.py out.jpg cols 'label|path' 'label|path' ...  [--w 640] [--title "..."]
"""
import sys
from PIL import Image, ImageDraw, ImageFont


def font(sz):
    for p in ('/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf', '/usr/share/fonts/dejavu/DejaVuSans.ttf'):
        try:
            return ImageFont.truetype(p, sz)
        except OSError:
            pass
    return ImageFont.load_default()


def main():
    args = sys.argv[1:]
    w, title = 640, ''
    if '--w' in args:
        i = args.index('--w'); w = int(args[i + 1]); del args[i:i + 2]
    if '--title' in args:
        i = args.index('--title'); title = args[i + 1]; del args[i:i + 2]
    out, cols = args[0], int(args[1])
    items = [a.split('|', 1) for a in args[2:]]
    ims = []
    for lab, p in items:
        if p == '-':
            ims.append((lab, None)); continue
        im = Image.open(p).convert('RGB')
        im = im.resize((w, int(im.height * w / im.width)), Image.LANCZOS)
        ims.append((lab, im))
    h = max(im.height for _, im in ims if im is not None)
    lab_h, pad, top = 22, 6, (30 if title else 0)
    rows = (len(ims) + cols - 1) // cols
    sheet = Image.new('RGB', (cols * w + (cols + 1) * pad, top + rows * (h + lab_h + pad) + pad), (24, 22, 28))
    d = ImageDraw.Draw(sheet)
    if title:
        d.text((pad + 2, 6), title, fill=(235, 228, 210), font=font(17))
    f = font(14)
    for k, (lab, im) in enumerate(ims):
        r, c = divmod(k, cols)
        x = pad + c * (w + pad); y = top + pad + r * (h + lab_h + pad)
        d.text((x + 2, y + 3), lab, fill=(235, 228, 210), font=f)
        if im is not None:
            sheet.paste(im, (x, y + lab_h))
    sheet.save(out, quality=90)
    print(out, sheet.size)


if __name__ == '__main__':
    main()
