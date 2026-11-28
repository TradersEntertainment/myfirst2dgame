"""A very small line / step chart drawn with Pillow (matplotlib is not installed in the project venv)."""
from PIL import Image, ImageDraw, ImageFont

FONT = '/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf'


def font(size):
    try:
        return ImageFont.truetype(FONT, size)
    except Exception:
        return ImageFont.load_default()


def chart(path, title, xlabel, ylabel, series, xlim, ylim, xticks=None, yticks=None, bands=None, notes=None,
          size=(1100, 520), annotations=None, vlines=None):
    """series: list of dict(name, pts=[(x,y)], color, step=False, marker=True, width=3, dash=False).
    bands: list of (x0, x1, label, fill) drawn behind; vlines: list of (x, label, color)."""
    W, H = size
    L, R, T, B = 80, 30, 52, 92
    img = Image.new('RGB', (W, H), (250, 248, 244))
    d = ImageDraw.Draw(img)
    f12, f14, f16 = font(12), font(14), font(17)
    x0, x1 = xlim
    y0, y1 = ylim

    def px(x):
        return L + (x - x0) / float(x1 - x0) * (W - L - R)

    def py(y):
        return H - B - (y - y0) / float(y1 - y0) * (H - T - B)

    for (a, b, lab, fill) in (bands or []):
        d.rectangle([px(a), T, px(b), H - B], fill=fill)
        d.text((px(a) + 3, T + 3), lab, fill=(90, 90, 90), font=f12)
    for yt in (yticks or []):
        d.line([L, py(yt), W - R, py(yt)], fill=(222, 218, 210))
        d.text((L - 8, py(yt)), str(yt), fill=(60, 60, 60), font=f12, anchor='rm')
    for xt in (xticks or []):
        lab = xt[1] if isinstance(xt, tuple) else str(xt)
        xv = xt[0] if isinstance(xt, tuple) else xt
        d.line([px(xv), H - B, px(xv), H - B + 5], fill=(60, 60, 60))
        d.text((px(xv), H - B + 8), lab, fill=(60, 60, 60), font=f12, anchor='ma')
    d.line([L, T, L, H - B], fill=(40, 40, 40), width=2)
    d.line([L, H - B, W - R, H - B], fill=(40, 40, 40), width=2)
    for (xv, lab, col) in (vlines or []):
        d.line([px(xv), T, px(xv), H - B], fill=col, width=2)
        d.text((px(xv) + 4, T + 18), lab, fill=col, font=f12)
    for s in series:
        pts = s['pts']
        col = s.get('color', (40, 70, 130))
        w = s.get('width', 3)
        poly = []
        for i, (x, y) in enumerate(pts):
            if s.get('step') and i > 0:
                poly.append((px(x), py(pts[i - 1][1])))
            poly.append((px(x), py(y)))
        if len(poly) > 1:
            d.line(poly, fill=col, width=w, joint='curve')
        if s.get('marker', True) and not s.get('step'):
            for (x, y) in pts:
                d.ellipse([px(x) - 4, py(y) - 4, px(x) + 4, py(y) + 4], fill=col)
    for (x, y, txt) in (annotations or []):
        d.text((px(x) + 5, py(y) - 16), txt, fill=(30, 30, 30), font=f12)
    d.text((W / 2, 18), title, fill=(20, 20, 20), font=f16, anchor='ma')
    d.text((W / 2, H - B + 26), xlabel, fill=(40, 40, 40), font=f14, anchor='ma')
    d.text((12, T - 30), ylabel, fill=(40, 40, 40), font=f14)
    lx = L + 10
    ly = H - 18
    for s in series:
        col = s.get('color', (40, 70, 130))
        d.line([lx, ly, lx + 24, ly], fill=col, width=4)
        d.text((lx + 30, ly), s['name'], fill=(30, 30, 30), font=f12, anchor='lm')
        lx += 40 + int(d.textlength(s['name'], font=f12))
    for i, n in enumerate(notes or []):
        d.text((W - R - 4, T + 4 + 16 * i), n, fill=(70, 70, 70), font=f12, anchor='ra')
    img.save(path)
