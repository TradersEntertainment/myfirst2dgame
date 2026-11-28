"""Lokum's scale drawing (LOKUM.md 2): side (walking, head right), top, front, rear, the lantern, and the pair
beside Lale at 1:10. Every number comes from DIMS below, which is the table in LOKUM.md 2; change both together.

Run: /opt/sunturn/venv/bin/python pipeline/_explore/lokum/scale_drawing.py [--out previews/character/lokum/olcek_cizimi.png]
No Blender, no render: a plain PIL line drawing at 1.5 px per mm (supersampled 2x).
"""
import math, argparse
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parents[3]
DIMS = {
    'L': 0.380,            # carapace length (straight line)
    'W': 0.255,            # carapace width (0.67 L)
    'H': 0.170,            # carapace height above the plastron's underside (0.45 L)
    'top_x': 0.165,        # highest point, measured from the rear rim (behind the centre)
    'clear_walk': 0.035,   # plastron clearance walking (legs straight under)
    'clear_settled': 0.0,
    'head_w': 0.050, 'head_l': 0.065, 'head_h': 0.034,
    'neck_walk': 0.060,    # head's back edge beyond the nuchal, walking (level, slow swing)
    'neck_crane': 0.110,   # the hint: neck at full stretch, head raised 0.05
    'fore_x': 0.315, 'hind_x': 0.060,  # leg centre lines from the rear rim
    'lantern_w': 0.080, 'lantern_h': 0.160, 'felt': 0.006, 'saddle_l': 0.100,
    'strap_w': 0.020, 'strap_gap': 0.070, 'bell_d': 0.012,
    'flame_above_base': 0.058,
    'chip_w': 0.026, 'chip_d': 0.014,  # left marginals 9-10
}
PX = 1500 * 2              # supersample: 1.5 px/mm x 2


def P(o, x, y):
    """metres -> pixels, origin o (pixels) at ground under the rear rim; y up."""
    return (o[0] + x * PX, o[1] - y * PX)


def carapace_top(x, d):
    L, H, tx = d['L'], d['H'], d['top_x']
    rear_h, front_h = 0.050, 0.068
    if x <= tx:
        t = x / tx
        return rear_h + (H - rear_h) * math.sin(t * math.pi / 2) ** 0.55
    t = (x - tx) / (L - tx)
    return front_h + (H - front_h) * math.cos(t * math.pi / 2) ** 0.75


def rim(x, d):
    """lower edge of the carapace seen from the side: low over the bridge, raised over the leg openings"""
    pts = [(0.0, 0.046), (0.06, 0.052), (0.11, 0.030), (0.27, 0.028), (0.33, 0.060), (0.38, 0.068)]
    for (x0, y0), (x1, y1) in zip(pts, pts[1:]):
        if x0 <= x <= x1:
            t = (x - x0) / (x1 - x0)
            t = t * t * (3 - 2 * t)
            return y0 + (y1 - y0) * t
    return pts[-1][1]


def font(sz, kind='ui'):
    return ImageFont.truetype(str(ROOT / 'pipeline/ui/fonts' / (kind + '.ttf')), sz)


def dim_h(dr, a, b, y, text, f, col=(150, 60, 40)):
    dr.line([a[0], y, b[0], y], fill=col, width=3)
    for x in (a[0], b[0]):
        dr.line([x, y - 14, x, y + 14], fill=col, width=3)
    tw = dr.textlength(text, font=f)
    dr.text(((a[0] + b[0]) / 2 - tw / 2, y - 44), text, fill=col, font=f)


def dim_v(dr, x, a, b, text, f, col=(150, 60, 40)):
    dr.line([x, a[1], x, b[1]], fill=col, width=3)
    for y in (a[1], b[1]):
        dr.line([x - 14, y, x + 14, y], fill=col, width=3)
    dr.text((x + 12, (a[1] + b[1]) / 2 - 18), text, fill=col, font=f)


def side_view(dr, o, d, f, fs):
    ink, thin = (30, 28, 26), (90, 86, 80)
    c = d['clear_walk']
    L = d['L']
    # ground
    dr.line([P(o, -0.06, 0)[0], o[1], P(o, 0.52, 0)[0], o[1]], fill=(120, 116, 108), width=3)
    # hind leg (column, elephantine) and foreleg (scaled front face)
    for xc, w, kind in ((d['hind_x'], 0.042, 'hind'), (d['fore_x'], 0.036, 'fore')):
        top = rim(xc, d) + c - 0.004
        poly = [P(o, xc - w / 2, top), P(o, xc + w / 2, top), P(o, xc + w / 2 + 0.006, 0.0), P(o, xc - w / 2 - 0.004, 0.0)]
        dr.polygon(poly, fill=(214, 206, 190), outline=ink)
        if kind == 'fore':      # three rows of large flat overlapping scales on the front face
            for r in range(5):
                yy = 0.008 + r * (top - 0.012) / 5
                for k in range(2):
                    xx = xc + w / 2 - 0.004 - k * 0.014
                    dr.arc([*P(o, xx - 0.008, yy + 0.010), *P(o, xx + 0.004, yy - 0.002)], 200, 340, fill=thin, width=2)
            for k in range(5):  # five short blunt claws
                xx = xc + w / 2 + 0.002 - k * 0.006
                dr.line([P(o, xx, 0.004), P(o, xx + 0.004, 0.0)], fill=ink, width=3)
        else:
            for k in range(4):
                xx = xc - w / 2 + 0.006 + k * 0.009
                dr.line([P(o, xx, 0.004), P(o, xx + 0.003, 0.0)], fill=ink, width=3)
            # the thigh spur: one conical horn tubercle behind the thigh
            sx, sy = xc - w / 2 - 0.004, top - 0.012
            dr.polygon([P(o, sx, sy + 0.006), P(o, sx, sy - 0.006), P(o, sx - 0.010, sy - 0.001)], fill=(120, 110, 96), outline=ink)
    # tail stub, tucked to the side
    dr.polygon([P(o, 0.012, c + 0.012), P(o, 0.012, c + 0.030), P(o, -0.022, c + 0.016)], fill=(214, 206, 190), outline=ink)
    # neck and head, walking: level, low
    nx0 = L - 0.012
    hx0 = L + d['neck_walk'] - 0.03
    hy = c + 0.040
    dr.polygon([P(o, nx0, c + 0.060), P(o, hx0 + 0.01, hy + 0.020), P(o, hx0 + 0.01, hy - 0.014), P(o, nx0, c + 0.030)],
               fill=(214, 206, 190), outline=ink)
    hx1 = hx0 + d['head_l']
    dr.rounded_rectangle([*P(o, hx0, hy + d['head_h'] / 2), *P(o, hx1, hy - d['head_h'] / 2)], radius=int(0.014 * PX), fill=(214, 206, 190), outline=ink, width=3)
    dr.ellipse([*P(o, hx1 - 0.024, hy + 0.010), *P(o, hx1 - 0.016, hy + 0.002)], fill=ink)          # the eye, dark, no white
    dr.line([P(o, hx1 - 0.003, hy - 0.004), P(o, hx1 - 0.030, hy - 0.008)], fill=ink, width=3)       # the beak line
    # crane (the hint): dashed outline of the head at full stretch
    cx0 = L + d['neck_crane'] - 0.03
    cy = hy + 0.05
    for k in range(0, 24, 2):
        a0, a1 = k / 24 * 360, (k + 1) / 24 * 360
        dr.arc([*P(o, cx0, cy + d['head_h'] / 2), *P(o, cx0 + d['head_l'], cy - d['head_h'] / 2)], a0, a1, fill=(70, 110, 150), width=3)
    dr.text(P(o, cx0 + 0.005, cy + 0.045), 'uzanma (ipucu) / crane', fill=(70, 110, 150), font=fs)
    # plastron underside
    dr.line([P(o, 0.03, c), P(o, 0.35, c)], fill=ink, width=4)
    # carapace
    pts = [P(o, x / 200 * L, c + carapace_top(x / 200 * L, d)) for x in range(201)]
    low = [P(o, x / 200 * L, c + rim(x / 200 * L, d)) for x in range(200, -1, -1)]
    dr.polygon(pts + low, fill=(196, 178, 140), outline=ink)
    dr.line(pts, fill=ink, width=5)
    # scute seams on the side (vertebral/pleural boundary and pleural seams; marginal row)
    for x in (0.07, 0.13, 0.20, 0.27, 0.32):
        dr.line([P(o, x, c + rim(x, d) + 0.016), P(o, x + 0.006, c + carapace_top(x, d) - 0.030)], fill=thin, width=3)
    dr.line([P(o, x / 50 * L, c + rim(x / 50 * L, d) + 0.016) for x in range(51)], fill=thin, width=3)
    # saddle, felt, straps, lantern
    tx = d['top_x']
    ttop = c + carapace_top(tx, d)
    for sx in (tx - d['strap_gap'] / 2, tx + d['strap_gap'] / 2):
        ys = [c + carapace_top(sx + u, d) for u in (-d['strap_w'] / 2, d['strap_w'] / 2)]
        poly = [P(o, sx - d['strap_w'] / 2, ys[0]), P(o, sx + d['strap_w'] / 2, ys[1]),
                P(o, sx + d['strap_w'] / 2, c + rim(sx, d)), P(o, sx - d['strap_w'] / 2, c + rim(sx, d))]
        dr.polygon(poly, fill=(110, 76, 50), outline=ink)
    bx = tx + d['strap_gap'] / 2
    # the buckle sits under the bridge (not drawable from the side); the bell hangs from the strap's ring at the rim
    by = c + rim(bx, d) - 0.006
    dr.line([P(o, bx, c + rim(bx, d)), P(o, bx, by)], fill=ink, width=3)
    r = d['bell_d'] / 2
    dr.ellipse([*P(o, bx - r, by), *P(o, bx + r, by - 2 * r)], fill=(176, 140, 70), outline=ink, width=3)
    base = ttop + d['felt']
    dr.rectangle([*P(o, tx - d['saddle_l'] / 2, base), *P(o, tx + d['saddle_l'] / 2, ttop - 0.004)], fill=(150, 140, 120), outline=ink)
    lw = d['lantern_w']
    tray, panes, cap, chim, ring = 0.012, 0.095, 0.030, 0.008, 0.015
    y0 = base
    dr.rectangle([*P(o, tx - lw / 2 - 0.004, y0 + tray), *P(o, tx + lw / 2 + 0.004, y0)], fill=(110, 92, 58), outline=ink, width=3)
    y1 = y0 + tray
    dr.rectangle([*P(o, tx - lw / 2, y1 + panes), *P(o, tx + lw / 2, y1)], fill=(236, 232, 214), outline=ink, width=3)
    for xx in (tx - lw / 2, tx + lw / 2):
        dr.rectangle([*P(o, xx - 0.0025, y1 + panes), *P(o, xx + 0.0025, y1)], fill=(110, 92, 58))
    # soot film on the top of the panes
    dr.rectangle([*P(o, tx - lw / 2 + 0.003, y1 + panes), *P(o, tx + lw / 2 - 0.003, y1 + panes - 0.018)], fill=(200, 194, 176))
    # candle stub and flame
    dr.rectangle([*P(o, tx - 0.010, y1 + 0.032), *P(o, tx + 0.010, y1)], fill=(244, 240, 226), outline=thin, width=2)
    fy = y0 + d['flame_above_base']
    dr.ellipse([*P(o, tx - 0.004, fy + 0.010), *P(o, tx + 0.004, fy - 0.006)], fill=(240, 170, 70))
    y2 = y1 + panes
    dr.polygon([P(o, tx - lw / 2 - 0.004, y2), P(o, tx + lw / 2 + 0.004, y2), P(o, tx + 0.012, y2 + cap), P(o, tx - 0.012, y2 + cap)], fill=(110, 92, 58), outline=ink)
    for k in range(5):
        xx = tx - 0.024 + k * 0.012
        dr.ellipse([*P(o, xx - 0.002, y2 + 0.010), *P(o, xx + 0.002, y2 + 0.006)], fill=(40, 34, 28))
    dr.rectangle([*P(o, tx - 0.009, y2 + cap + chim), *P(o, tx + 0.009, y2 + cap)], fill=(110, 92, 58), outline=ink)
    y3 = y2 + cap + chim
    dr.ellipse([*P(o, tx - 0.016, y3 + ring * 2 - 0.004), *P(o, tx + 0.016, y3 - 0.004)], outline=(214, 176, 90), width=7)
    # dimensions
    dim_h(dr, P(o, 0, 0), P(o, L, 0), o[1] + 90, 'kabuk / carapace 380 mm', f)
    dim_v(dr, P(o, -0.05, 0)[0], P(o, 0, c), P(o, 0, c + d['H']), 'kubbe / dome 170 (%.0f %%)' % (100 * d['H'] / L), fs)
    dim_v(dr, P(o, 0.45, 0)[0] + 140, P(o, 0, 0), P(o, 0, c), 'açıklık / clearance 35', fs)
    top_ring = y3 + ring * 2 - 0.004
    dim_v(dr, P(o, tx + 0.09, 0)[0], P(o, 0, 0), P(o, 0, top_ring), 'halka / ring %d' % round(top_ring * 1000), fs)
    dr.line([P(o, tx - 0.03, fy), P(o, tx - 0.11, fy)], fill=(200, 120, 40), width=2)
    dr.text(P(o, tx - 0.19, fy + 0.012), 'alev / flame %d' % round(fy * 1000), fill=(200, 120, 40), font=fs)
    return {'ring_top_m': top_ring, 'flame_m': fy, 'shell_top_m': ttop, 'lantern_base_m': base}


def outline_top(t, d):
    """carapace outline seen from above, t in [0, 2pi): x from rear (0) to front (L); widest behind the centre."""
    L, W = d['L'], d['W']
    cx = 0.48 * L
    x = cx + (L / 2) * math.cos(t)
    # wider behind the centre: modulate the half-width along x
    k = 1.0 - 0.10 * max(0.0, math.cos(t))
    y = (W / 2) * math.sin(t) * k * (1 - 0.06 * math.sin(t) ** 8)
    return x, y


def top_view(dr, o, d, f, fs):
    ink, thin = (30, 28, 26), (90, 86, 80)
    N = 360
    pts = [outline_top(2 * math.pi * i / N, d) for i in range(N)]
    # chip: left rear marginals (the animal's left = +y when the head points +x seen from above)
    out = []
    for (x, y) in pts:
        ang = math.atan2(y, x - 0.48 * d['L'])
        if 2.25 < ang < 2.45:          # rear-left
            s = 1 - (d['chip_d'] / (d['W'] / 2)) * math.sin((ang - 2.25) / 0.20 * math.pi)
            x = 0.48 * d['L'] + (x - 0.48 * d['L']) * s
            y = y * s
        out.append((x, y))
    Q = lambda x, y: (o[0] + x * PX, o[1] - y * PX)
    # legs and head under the shell
    for (lx, ly) in ((d['fore_x'] + 0.01, 0.12), (d['fore_x'] + 0.01, -0.12), (d['hind_x'], 0.115), (d['hind_x'], -0.115)):
        dr.ellipse([*Q(lx - 0.022, ly + 0.024), *Q(lx + 0.022, ly - 0.024)], fill=(214, 206, 190), outline=ink, width=3)
    hx = d['L'] + d['neck_walk'] - 0.03
    dr.rectangle([*Q(d['L'] - 0.02, 0.018), *Q(hx, -0.018)], fill=(214, 206, 190), outline=ink, width=3)
    dr.ellipse([*Q(hx - 0.01, d['head_w'] / 2), *Q(hx + d['head_l'], -d['head_w'] / 2)], fill=(214, 206, 190), outline=ink, width=3)
    dr.polygon([Q(*p) for p in out], fill=(196, 178, 140), outline=ink)
    dr.line([Q(*p) for p in out + out[:1]], fill=ink, width=5)
    # marginal ring: 11 marginals each side + nuchal + undivided supracaudal = 24 segments
    inner = [(0.48 * d['L'] + (x - 0.48 * d['L']) * 0.84, y * 0.80) for (x, y) in pts]
    dr.line([Q(*p) for p in inner + inner[:1]], fill=thin, width=3)
    for k in range(24):
        t = 2 * math.pi * k / 24 + math.pi / 24
        a, b = outline_top(t, d), (0.48 * d['L'] + (outline_top(t, d)[0] - 0.48 * d['L']) * 0.84, outline_top(t, d)[1] * 0.80)
        dr.line([Q(*a), Q(*b)], fill=thin, width=3)
    # vertebrals (5, broader than long) and pleurals (4 a side)
    xs = [0.055, 0.105, 0.160, 0.215, 0.270, 0.330]
    vw = [0.050, 0.064, 0.066, 0.064, 0.048, 0.040]
    for i in range(5):
        a0, a1 = xs[i], xs[i + 1]
        poly = [Q(a0, vw[i] / 2), Q((a0 + a1) / 2, vw[i] / 2 + 0.010), Q(a1, vw[i + 1] / 2), Q(a1, -vw[i + 1] / 2),
                Q((a0 + a1) / 2, -vw[i] / 2 - 0.010), Q(a0, -vw[i] / 2)]
        dr.polygon(poly, outline=thin, width=3)
        cx = (a0 + a1) / 2
        dr.ellipse([*Q(cx - 0.008, 0.008), *Q(cx + 0.008, -0.008)], outline=(160, 150, 130), width=2)   # worn areola
    for side in (1, -1):
        for xb in (0.105, 0.185, 0.255):
            dr.line([Q(xb, side * 0.040), Q(xb + 0.01 * side * 0, side * 0.098)], fill=thin, width=3)
    # saddle and straps seen from above
    tx = d['top_x']
    for sx in (tx - d['strap_gap'] / 2, tx + d['strap_gap'] / 2):
        dr.rectangle([*Q(sx - d['strap_w'] / 2, d['W'] / 2 - 0.004), *Q(sx + d['strap_w'] / 2, -d['W'] / 2 + 0.004)], fill=(110, 76, 50))
    dr.rectangle([*Q(tx - d['saddle_l'] / 2, 0.045), *Q(tx + d['saddle_l'] / 2, -0.045)], fill=(150, 140, 120), outline=ink)
    dr.rectangle([*Q(tx - 0.044, 0.044), *Q(tx + 0.044, -0.044)], fill=(110, 92, 58), outline=ink, width=3)
    dr.ellipse([*Q(tx - 0.016, 0.004), *Q(tx + 0.016, -0.004)], outline=(214, 176, 90), width=7)
    # notes
    dr.text(Q(-0.06, 0.155), 'sol arka kenar pulu, tekerlek çentiği (iyileşmiş) / healed chip, left rear marginals', fill=(150, 60, 40), font=fs)
    dr.line([Q(0.035, 0.135), Q(0.045, 0.105)], fill=(150, 60, 40), width=3)
    dr.text(Q(-0.07, -0.16), 'tek, bölünmemiş kuyruk üstü pulu / single undivided supracaudal', fill=thin, font=fs)
    dr.line([Q(-0.015, -0.14), Q(0.004, -0.01)], fill=thin, width=2)
    dim_v(dr, Q(d['L'] + 0.14, 0)[0], Q(0, d['W'] / 2), Q(0, -d['W'] / 2), 'en / width 255', fs)


def front_view(dr, o, d, fs, rear=False):
    ink, thin = (30, 28, 26), (90, 86, 80)
    c, W, H = d['clear_walk'], d['W'], d['H']
    Q = lambda x, y: (o[0] + x * PX, o[1] - y * PX)
    dr.line([Q(-0.17, 0), Q(0.17, 0)], fill=(120, 116, 108), width=3)
    for side in (1, -1):
        xc = side * 0.095
        dr.polygon([Q(xc - 0.020, c + 0.04), Q(xc + 0.020, c + 0.04), Q(xc + 0.024, 0), Q(xc - 0.024, 0)],   # both feet symmetric
                   fill=(214, 206, 190), outline=ink)
        if rear:
            sx = side * 0.12
            dr.polygon([Q(sx, c + 0.028), Q(sx, c + 0.040), Q(sx + side * 0.010, c + 0.033)], fill=(120, 110, 96), outline=ink)
    prof = []
    for i in range(101):
        u = -1 + 2 * i / 100
        y = c + 0.035 + (H - 0.035) * (1 - abs(u) ** 2.6) ** 0.6
        prof.append(Q(u * W / 2, y))
    prof += [Q(W / 2 * 0.98, c + 0.02), Q(-W / 2 * 0.98, c + 0.02)]
    dr.polygon(prof, fill=(196, 178, 140), outline=ink)
    dr.line(prof[:101], fill=ink, width=5)
    if rear:
        # undivided supracaudal, the chip on the animal's left (viewer's left from behind)
        dr.rectangle([*Q(-0.018, c + 0.058), *Q(0.018, c + 0.022)], outline=ink, width=3)
        dr.polygon([Q(-0.085, c + 0.040), Q(-0.065, c + 0.028), Q(-0.050, c + 0.042)], fill=(232, 226, 210), outline=(150, 60, 40))
        dr.polygon([Q(-0.012, c + 0.022), Q(0.012, c + 0.022), Q(0.004, c - 0.004)], fill=(214, 206, 190), outline=ink)
        dr.text(Q(-0.17, -0.03), 'arka / rear (sol solda / his left on the left)', fill=thin, font=fs)
    else:
        dr.rounded_rectangle([*Q(-d['head_w'] / 2, c + 0.06), *Q(d['head_w'] / 2, c + 0.025)], radius=int(0.012 * PX), fill=(214, 206, 190), outline=ink, width=3)
        for side in (1, -1):   # a tortoise's eyes are lateral: on the head's side edges, not facing forward
            ex = side * (d['head_w'] / 2 - 0.0015)
            dr.ellipse([*Q(ex - 0.0025, c + 0.050), *Q(ex + 0.0025, c + 0.043)], fill=ink)
        dr.text(Q(-0.17, -0.03), 'ön / front', fill=thin, font=fs)
    # lantern
    base = c + H + d['felt']
    dr.rectangle([*Q(-0.044, base + 0.012), *Q(0.044, base)], fill=(110, 92, 58), outline=ink, width=3)
    dr.rectangle([*Q(-0.040, base + 0.107), *Q(0.040, base + 0.012)], fill=(236, 232, 214), outline=ink, width=3)
    dr.polygon([Q(-0.044, base + 0.107), Q(0.044, base + 0.107), Q(0.012, base + 0.137), Q(-0.012, base + 0.137)], fill=(110, 92, 58), outline=ink)
    for side in (1, -1):
        dr.rectangle([*Q(side * 0.050 - 0.010, base - d['felt'] - 0.002), *Q(side * 0.050 + 0.010, base - d['felt'] - 0.000)], fill=(110, 76, 50))


def lantern_detail(dr, o, fs, f):
    """the lantern at 1:1 x 4 (8 px per mm on the final image)"""
    ink, thin = (30, 28, 26), (90, 86, 80)
    k = 4.0
    Q = lambda x, y: (o[0] + x * PX * k / 2, o[1] - y * PX * k / 2)
    lw = 0.080
    tray, panes, cap, chim, ring = 0.012, 0.095, 0.030, 0.008, 0.015
    # felt pads with the old wax, on the saddle
    dr.rectangle([*Q(-0.050, 0.0), *Q(0.050, -0.006)], fill=(150, 140, 120), outline=ink)
    for i in range(7):
        x = -0.045 + i * 0.014
        dr.ellipse([*Q(x, 0.002), *Q(x + 0.008, -0.004)], fill=(238, 228, 196), outline=(200, 190, 160))
    dr.rectangle([*Q(-lw / 2 - 0.004, tray), *Q(lw / 2 + 0.004, 0)], fill=(110, 92, 58), outline=ink, width=3)
    dr.rectangle([*Q(-lw / 2, tray + panes), *Q(lw / 2, tray)], fill=(236, 232, 214), outline=ink, width=3)
    dr.rectangle([*Q(-lw / 2 + 0.003, tray + panes), *Q(lw / 2 - 0.003, tray + panes - 0.018)], fill=(204, 198, 180))
    for x in (-lw / 2, lw / 2):
        dr.rectangle([*Q(x - 0.0025, tray + panes), *Q(x + 0.0025, tray)], fill=(110, 92, 58), outline=ink)
    # the newer pane: the right half here is the door pane; the newer one is the left pane (his left side)
    dr.rectangle([*Q(0.001, tray + panes - 0.001), *Q(lw / 2 - 0.004, tray + 0.001)], outline=(160, 190, 200), width=3)
    dr.rectangle([*Q(-0.010, tray + 0.034), *Q(0.010, tray)], fill=(244, 240, 226), outline=thin, width=2)
    dr.ellipse([*Q(-0.004, tray + 0.058), *Q(0.004, tray + 0.036)], fill=(240, 170, 70))
    y2 = tray + panes
    dr.polygon([Q(-lw / 2 - 0.004, y2), Q(lw / 2 + 0.004, y2), Q(0.012, y2 + cap), Q(-0.012, y2 + cap)], fill=(110, 92, 58), outline=ink)
    for i in range(5):
        x = -0.024 + i * 0.012
        dr.ellipse([*Q(x - 0.002, y2 + 0.012), *Q(x + 0.002, y2 + 0.008)], fill=(40, 34, 28))
    dr.rectangle([*Q(-0.009, y2 + cap + chim), *Q(0.009, y2 + cap)], fill=(110, 92, 58), outline=ink)
    y3 = y2 + cap + chim
    dr.ellipse([*Q(-0.016, y3 + 2 * ring - 0.004), *Q(0.016, y3 - 0.004)], outline=(214, 176, 90), width=10)
    notes = [
        (y3 + 0.026, 'halka: elle tutulan yer, parlak / the ring: bright where hands lift it; hinged, it rocks and taps the cap'),
        (y2 + 0.018, 'şapka: delikli, içi isli / pierced cap, soot inside'),
        (tray + panes - 0.009, 'camların üstünde is bandı / a smoke film on the top 18 mm of the panes'),
        (tray + 0.060, 'yeni cam (sol yan): daha düz, çizik yok / the newer pane (his left side): flatter, unscratched'),
        (tray + 0.020, 'mum dibi, beyaz / a plain white candle stub'),
        (0.003, 'keçe pedler: eski mum damlaları yalnız burada / felt pads: the old wax only here'),
    ]
    for y, t in notes:
        dr.line([Q(lw / 2 + 0.006, y), Q(lw / 2 + 0.020, y)], fill=(150, 60, 40), width=2)
        dr.text(Q(lw / 2 + 0.024, y + 0.004), t, fill=(150, 60, 40), font=fs)
    dr.text(Q(-0.06, -0.016), 'fener 4:1 — pirinç, kararmış / the lantern at 4:1, tarnished brass, 80 x 80 mm, 160 mm to the ring top', fill=ink, font=f)


def pair_inset(dr, o, d, fs, nums):
    ink = (30, 28, 26)
    k = 0.25
    Q = lambda x, y: (o[0] + x * PX * k, o[1] - y * PX * k)
    dr.line([Q(-0.3, 0), Q(1.3, 0)], fill=(120, 116, 108), width=3)
    dr.rectangle([*Q(0.0, 1.66), *Q(0.40, 0.0)], outline=ink, width=3)
    for y, t in ((1.66, 'Lale 1,66 m'), (0.48, 'diz / knee ~0,48'), (0.15, 'bot üstü / boot top ~0,15')):
        dr.line([Q(-0.05, y), Q(0.45, y)], fill=(150, 150, 150), width=2)
        dr.text(Q(-0.30, y + 0.06), t, fill=ink, font=fs)
    # the tortoise side-on (head right): a dome highest behind the middle on four short legs, a head on a level neck
    x0, c, H, L = 0.60, d['clear_walk'], d['H'], d['L']
    dome = [Q(x0 + L * i / 40, c + 0.02 + (H - 0.02) * (math.sin(math.pi * (i / 40) ** 0.85)) ** 0.7) for i in range(41)]
    dr.polygon(dome + [Q(x0 + L, c), Q(x0, c)], fill=(196, 178, 140), outline=ink)
    for lx in (x0 + 0.06, x0 + 0.315):
        dr.rectangle([*Q(lx - 0.02, c + 0.01), *Q(lx + 0.02, 0.0)], fill=(214, 206, 190), outline=ink, width=2)
    dr.rectangle([*Q(x0 + L, c + 0.07), *Q(x0 + L + 0.11, c + 0.04)], fill=(214, 206, 190), outline=ink, width=2)
    dr.rectangle([*Q(0.80 - 0.04, nums['ring_top_m']), *Q(0.80 + 0.04, nums['lantern_base_m'])], outline=(176, 140, 70), width=3)
    dr.ellipse([*Q(0.795, nums['flame_m'] + 0.01), *Q(0.805, nums['flame_m'] - 0.01)], fill=(240, 170, 70))
    dr.text(Q(0.55, 1.0), '1:10 — yan yana / the pair', fill=ink, font=fs)
    dr.text(Q(0.55, 0.85), ('alev / flame %.2f m (incik / shin)' % nums['flame_m']).replace('.', ','), fill=(200, 120, 40), font=fs)
    dr.text(Q(0.55, 0.72), ('halka / ring %.2f m' % nums['ring_top_m']).replace('.', ','), fill=ink, font=fs)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--out', default=str(ROOT / 'previews/character/lokum/olcek_cizimi.png'))
    a = ap.parse_args()
    d = DIMS
    Wpx, Hpx = 2900 * 2, 2050 * 2
    im = Image.new('RGB', (Wpx, Hpx), (246, 243, 236))
    dr = ImageDraw.Draw(im)
    for name in ('rectangle', 'ellipse', 'rounded_rectangle', 'arc'):
        orig = getattr(dr, name)
        def fixed(xy, *args, _o=orig, **kw):
            x0, y0, x1, y1 = xy
            return _o([min(x0, x1), min(y0, y1), max(x0, x1), max(y0, y1)], *args, **kw)
        setattr(dr, name, fixed)
    f, fs, ft = font(36), font(30), font(64, 'title')
    dr.text((80, 50), 'Kaplumbağa ve feneri — ölçek çizimi / the tortoise and his lantern — scale drawing', fill=(30, 28, 26), font=ft)
    dr.text((80, 140), 'Testudo graeca (Anadolu), 72 yaşında; ölçüler mm; sahne birimi metre. Çizgiler LOKUM.md §2 tablosundan üretildi.', fill=(90, 86, 80), font=f)
    nums = side_view(dr, (300, 1500), d, f, fs)
    dr.text((300, 1700), 'yan, yürürken (baş sağda; görünen yan: SAĞ yanı) / side, walking (head right: his RIGHT side shows)', fill=(30, 28, 26), font=f)
    top_view(dr, (450, 2850), d, f, fs)
    dr.text((300, 3550), 'üstten / top (baş sağda; sol yanı yukarıda) / head right, his left side up', fill=(30, 28, 26), font=f)
    front_view(dr, (2500, 1500), d, fs)
    front_view(dr, (3650, 1500), d, fs, rear=True)
    lantern_detail(dr, (2500, 3650), fs, f)
    pair_inset(dr, (4950, 1500), d, fs, nums)
    im = im.resize((Wpx // 2, Hpx // 2), Image.LANCZOS)
    Path(a.out).parent.mkdir(parents=True, exist_ok=True)
    im.save(a.out)
    print('wrote', a.out)
    print({k: round(v, 3) for k, v in nums.items()})


main()
