"""The driven and dressing parts of the shop clock, the death notice and Lokum's brass disc (KF1).

sat_clock_hand_h / sat_clock_hand_m: brass spade hands, origin (custom) at the arbor, pointing to
12 at rest; the scene rolls them (6:47 = hour 203.5 deg, minute 282 deg, clockwise from 12).
sat_aperture_disc: the sun / moon disc behind the dial's window, origin at its centre; painted
enamel: the sun at the top of the disc, the moon opposite, the sky between going from evening
gold through violet dusk to night with a few stars. Rolled 72 deg it shows the sun half under the
sea (18:47). sat_aperture_mask: the static window: a semicircle 0.20 m wide with a brass bead, a
painted sea along its lower edge and a bone-enamel plate hiding the disc's lower half (origin =
the dial centre; it covers the window the generated dial had painted on). sat_clock_straps: the
two iron straps that hold the case 0.10 m off the wall (origin = dial centre on the wall face).
sat_vefat_ilani: the printed death notice (0.21 x 0.30, black border, unreadable lines, a small
photograph), pinned at the top, its lower corner lifted by the wind (origin = pin).
sat_brass_disc: Lokum's place - a 0.12 m brass disc engraved with a small tortoise in a ring, set
flush in a dressed paving stone, polished by feet (origin = disc centre on the ground).
"""
import math
import os

import numpy as np

from cozykit import geo, surface
from cozykit.registry import asset

from _sat import uv_project

H0 = 0.03          # window flat edge above the dial centre
DISC_R = 0.10


def _brass_atlas(k, polish=0.5):
    at = surface.MapAtlas(k.id + '_atlas', px=256)
    m = at.region('brass', (0, 0, 1, 1), 0, 0, 0.3, 0.3, seed=7)
    surface.metal(m, 'brass', polish=np.full_like(m.X, polish), tarnish=0.85)
    m.col *= 0.7
    return at


def _hand(k, length, width, tail):
    at = _brass_atlas(k, 0.35)
    f = at.files()
    k.material('opaque', f['base'], normal=f['normal'], orm=f['orm'])
    # flat spade hand in the XZ plane (front -Y), 2 mm thick: shaft, spade, counterweight tail
    pts = [(0, -tail), (width * 0.9, -tail * 0.9), (width * 0.35, -tail * 0.4), (width * 0.3, 0.0),
           (width * 0.3, length * 0.62), (width * 1.4, length * 0.72), (width * 0.9, length * 0.84), (0.0, length)]
    outline = pts + [(-x, z) for (x, z) in reversed(pts[1:-1])]
    n = len(outline)
    verts = [(x, -0.001, z) for x, z in outline] + [(x, 0.001, z) for x, z in outline]
    faces = [tuple(range(n))[::-1], tuple(range(n, 2 * n))]
    for i in range(n):
        j = (i + 1) % n
        faces.append((i, j, n + j, n + i))
    ob = geo.obj_from_pydata('hand', verts, faces, smooth=False)
    import bmesh
    bm = bmesh.new()
    bm.from_mesh(ob.data)
    bmesh.ops.triangulate(bm, faces=bm.faces[:2])
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    bm.to_mesh(ob.data)
    bm.free()
    uv_project(ob, at, 'brass')
    boss = geo.cyl('boss', 0.009, 0.009, 0.006, loc=(0, -0.002, 0), segs=12, rot=(math.pi / 2, 0, 0))
    uv_project(boss, at, 'brass')
    return k.merge([ob, boss])


@asset('sat_clock_hand_h', category='prop_small', layer='play', origin='custom', tags=['clock', 'brass', 'driven', 'kf1'],
       profile='cinematic', notes='origin = arbor; points to 12 at rest; roll clockwise.')
def hand_h(k):
    return _hand(k, 0.13, 0.012, 0.03)


@asset('sat_clock_hand_m', category='prop_small', layer='play', origin='custom', tags=['clock', 'brass', 'driven', 'kf1'],
       profile='cinematic', notes='origin = arbor; points to 12 at rest; roll clockwise.')
def hand_m(k):
    return _hand(k, 0.195, 0.009, 0.04)


def _disc_paint(size=512, seed=1):
    yy, xx = np.mgrid[0:size, 0:size].astype(np.float32)
    u = (xx + 0.5) / size * 2 - 1
    v = 1 - (yy + 0.5) / size * 2
    r = np.hypot(u, v)
    th = np.arctan2(u, v)                         # 0 at the top, clockwise positive
    d = np.abs(th) / math.pi                      # 0 at the sun .. 1 at the moon
    stops = [(0.0, '#D9A45E'), (0.2, '#C98A5E'), (0.38, '#8E6E7A'), (0.55, '#4E5878'), (0.75, '#263252'),
             (1.0, '#1C2440')]
    col = np.zeros((size, size, 3), np.float32)
    for (a, ca), (b, cb) in zip(stops[:-1], stops[1:]):
        t = np.clip((d - a) / (b - a), 0, 1)[..., None]
        m = ((d >= a) & (d <= b))[..., None]
        col = np.where(m, surface.hexc(ca) * (1 - t) + surface.hexc(cb) * t, col)
    col *= (0.9 + 0.12 * np.clip(r, 0, 1))[..., None]
    sun = np.hypot(u - 0.0, v - 0.65) < 0.21
    col[sun] = surface.hexc('#F0D9A0')
    moon = (np.hypot(u, v + 0.65) < 0.19) & ~(np.hypot(u - 0.08, v + 0.62) < 0.17)
    col[moon] = surface.hexc('#DCD3BC')
    rng = np.random.default_rng(seed)
    for _ in range(14):
        a = rng.uniform(math.pi * 0.62, math.pi * 1.38)
        rr = rng.uniform(0.3, 0.9)
        sx, sy = rr * math.sin(a), rr * math.cos(a)
        col[np.hypot(u - sx, v - sy) < 0.022] = surface.hexc('#CFC6AE')
    col[r > 0.985] = surface.hexc('#6E6142')
    return col


@asset('sat_aperture_disc', category='prop_small', layer='play', origin='custom', tags=['clock', 'enamel', 'driven', 'kf1'],
       profile='cinematic', notes='origin = disc centre; roll 72 deg = the sun half under the sea (18:47).')
def aperture_disc(k):
    at = surface.MapAtlas(k.id + '_atlas', px=512)
    m = at.region('disc', (0, 0, 1, 1), -DISC_R, -DISC_R, 2 * DISC_R, 2 * DISC_R, seed=3, rough=0.3)
    m.col = _disc_paint(512)
    m.hgt += m.noise(0.01, 2, salt=1) * 0.0002
    m.rough[:] = 0.28
    f = at.files()
    k.material('opaque', f['base'], normal=f['normal'], orm=f['orm'])
    disc = geo.cyl('disc', DISC_R, DISC_R, 0.002, loc=(0, 0, 0), segs=48, rot=(math.pi / 2, 0, 0))
    uv = disc.data.uv_layers[0].data
    for p in disc.data.polygons:
        for li in p.loop_indices:
            c = disc.data.vertices[disc.data.loops[li].vertex_index].co
            uv[li].uv = at.uv('disc', c.x, c.z)
    return k.merge([disc])


@asset('sat_aperture_mask', category='prop_small', layer='play', origin='custom', tags=['clock', 'enamel', 'kf1'],
       profile='cinematic', notes='origin = dial centre; static window over the disc (sea painted along its edge).')
def aperture_mask(k):
    at = surface.MapAtlas(k.id + '_atlas', px=512)
    m = at.region('plate', (0, 0, 1, 1), -0.12, -0.12, 0.24, 0.24, seed=5)
    n = m.noise(0.01, 3, salt=1)
    m.col = surface.lerp(surface.hexc('#D8D0BE'), surface.hexc('#C9BFA8'), surface.smooth(n, -0.4, 0.9))
    craze = 1 - surface.smooth(np.abs(m.noise(0.006, 2, salt=2)), 0.0, 0.04)
    surface.mark(m, craze, '#9C9486', 0.35)
    m.rough[:] = 0.3
    sea = surface.rect_mask(m, -0.12, 0.12, H0, H0 + 0.022, soft=0.0008)
    waves = 0.85 + 0.15 * np.sin(m.X * 900 + np.sin(m.Y * 400) * 2)
    surface.mark(m, sea, '#3E5258', 1.0)
    m.col *= np.where(sea[..., None] > 0.5, waves[..., None], 1.0)
    glint = surface.rect_mask(m, 0.035, 0.075, H0 + 0.019, H0 + 0.021, soft=0.0008)
    surface.mark(m, glint, '#C9A46E', 0.9)
    f = at.files()
    k.material('opaque', f['base'], normal=f['normal'], orm=f['orm'])
    parts = []

    def flat(name, verts):
        ob = geo.obj_from_pydata(name, verts, [tuple(range(len(verts)))], smooth=False)
        import bmesh
        bm = bmesh.new()
        bm.from_mesh(ob.data)
        bmesh.ops.triangulate(bm, faces=bm.faces)
        bm.to_mesh(ob.data)
        bm.free()
        uv = ob.data.uv_layers[0].data
        for p in ob.data.polygons:
            for li in p.loop_indices:
                c = ob.data.vertices[ob.data.loops[li].vertex_index].co
                uv[li].uv = at.uv('plate', c.x, c.z)
        parts.append(ob)
    # sea band (in front of the disc) and the lower plate (a half disc below the flat edge)
    flat('sea', [(-DISC_R, -0.001, H0), (DISC_R, -0.001, H0), (DISC_R, -0.001, H0 + 0.022), (-DISC_R, -0.001, H0 + 0.022)])
    half = [(DISC_R * 1.06 * math.cos(math.pi + math.pi * i / 24), -0.001, H0 + DISC_R * 1.06 * math.sin(math.pi + math.pi * i / 24))
            for i in range(25)]
    flat('plate', half)
    bead = geo.torus('bead', DISC_R + 0.003, 0.0028, loc=(0, -0.0015, H0), rot=(math.pi / 2, 0, 0), seg=24, rseg=6, arc=0.5)
    bead2 = geo.box('bead_flat', (2 * DISC_R + 0.006, 0.004, 0.004), loc=(0, -0.0015, H0 - 0.001), bevel=0.0012, segs=1)
    br = at.region('brass', (0.0, 0.0, 0.1, 0.1), 0, 0, 0.05, 0.05, seed=6) if False else None
    for b in (bead, bead2):
        uv_project(b, at, 'plate', origin=(0, 0, 0.11))
        parts.append(b)
    return k.merge(parts)


@asset('sat_clock_straps', category='prop_small', layer='play', origin='custom', tags=['iron', 'clock', 'kf1'],
       profile='cinematic', notes='origin = dial centre projected on the wall face; the case back sits 0.10 m off the wall.')
def clock_straps(k):
    at = surface.MapAtlas(k.id + '_atlas', px=256)
    m = at.region('iron', (0, 0, 1, 1), 0, 0, 0.3, 0.3, seed=9)
    surface.metal(m, 'iron', tarnish=0.6, hammered=0.0005)
    surface.rust(m, surface.smooth(m.noise(0.02, 3, salt=1), 0.2, 0.7) * 0.8)
    f = at.files()
    k.material('opaque', f['base'], normal=f['normal'], orm=f['orm'])
    parts = []
    for z in (0.2, -0.2):
        s = geo.box('strap', (0.03, 0.11, 0.006), loc=(0, -0.055, z), bevel=0.0015, segs=1)
        foot = geo.box('foot', (0.04, 0.006, 0.05), loc=(0, -0.003, z), bevel=0.0015, segs=1)
        for o in (s, foot):
            uv_project(o, at, 'iron')
            parts.append(o)
        for x in (-0.012, 0.012):
            nail = geo.cyl('nail', 0.004, 0.004, 0.006, loc=(x, -0.007, z + 0.015), segs=6, rot=(math.pi / 2, 0, 0))
            uv_project(nail, at, 'iron')
            parts.append(nail)
    return k.merge(parts)


def _notice_texture(px=512):
    from PIL import Image, ImageDraw, ImageFilter
    W, H = px, int(px * 0.30 / 0.21)
    im = Image.new('RGB', (W, H), (214, 206, 186))
    d = ImageDraw.Draw(im)
    b = int(W * 0.05)
    d.rectangle([0, 0, W - 1, H - 1], outline=(22, 21, 20), width=b)
    d.rectangle([b + 6, b + 6, W - b - 7, H - b - 7], outline=(40, 38, 36), width=2)
    rng = np.random.default_rng(4)
    # a heading bar, a photograph, unreadable lines (bars blurred: no glyphs at any distance)
    d.rectangle([int(W * 0.3), int(H * 0.1), int(W * 0.7), int(H * 0.135)], fill=(60, 58, 55))
    d.rectangle([int(W * 0.38), int(H * 0.17), int(W * 0.62), int(H * 0.37)], fill=(92, 88, 82))
    d.ellipse([int(W * 0.45), int(H * 0.2), int(W * 0.55), int(H * 0.28)], fill=(130, 124, 114))
    d.rectangle([int(W * 0.42), int(H * 0.28), int(W * 0.58), int(H * 0.37)], fill=(120, 115, 106))
    y = int(H * 0.42)
    while y < H * 0.86:
        w = rng.uniform(0.45, 0.78) if rng.random() < 0.8 else rng.uniform(0.25, 0.4)
        x0 = int(W * (0.5 - w / 2))
        d.rectangle([x0, y, int(x0 + W * w), y + int(H * 0.012)], fill=(80, 77, 72))
        y += int(H * rng.uniform(0.035, 0.05))
    im = im.filter(ImageFilter.GaussianBlur(1.6))
    a = np.asarray(im, np.float32) / 255.0
    # foxing, a rain run, the pin's rust
    n = surface.fbm(a.shape[:2], 30, rng, 4)
    a *= (0.95 + 0.05 * n)[..., None]
    return a


@asset('sat_vefat_ilani', category='prop_small', layer='play', origin='custom', tags=['paper', 'notice', 'kf1'],
       profile='cinematic', notes='origin = the pin; the printed notice hangs below it; no name, nothing readable.')
def vefat_ilani(k):
    tex = _notice_texture(512)
    at = surface.MapAtlas(k.id + '_atlas', px=512)
    m = at.region('paper', (0, 0, 0.7, 1.0), 0, 0, 0.21, 0.30, seed=11)
    import scipy.ndimage as nd
    hh, ww = m.h, m.w
    m.col = nd.zoom(tex, (hh / tex.shape[0], ww / tex.shape[1], 1), order=1)[:hh, :ww]
    m.rough[:] = 0.9
    m.hgt += m.noise(0.02, 3, salt=2) * 0.0003
    p = at.region('pin', (0.75, 0.0, 1.0, 0.25), 0, 0, 0.02, 0.02, seed=12)
    surface.metal(p, 'iron', tarnish=0.5)
    f = at.files()
    k.material('opaque', f['base'], normal=f['normal'], orm=f['orm'])
    nx, nz = 6, 8
    verts, faces = [], []
    for j in range(nz + 1):
        for i in range(nx + 1):
            x = -0.105 + 0.21 * i / nx
            z = -0.30 * j / nz
            # the lower-right corner lifts toward the camera; the sheet bows a little
            t = max(0.0, (i / nx - 0.55) / 0.45) * max(0.0, (j / nz - 0.6) / 0.4)
            y = -0.002 - 0.045 * t ** 1.3 - 0.003 * math.sin(math.pi * i / nx)
            verts.append((x, y, z + 0.012 * t))
    for j in range(nz):
        for i in range(nx):
            a = j * (nx + 1) + i
            faces.append((a, a + nx + 1, a + nx + 2, a + 1))
    sheet = geo.obj_from_pydata('sheet', verts, faces, smooth=True)
    uv = sheet.data.uv_layers[0].data
    for poly in sheet.data.polygons:
        for li in poly.loop_indices:
            c = sheet.data.vertices[sheet.data.loops[li].vertex_index].co
            uv[li].uv = at.uv('paper', c.x + 0.105, c.z + 0.30)
    back = geo.obj_from_pydata('back', [(v[0], v[1] + 0.0008, v[2]) for v in verts],
                               [tuple(reversed(f_)) for f_ in faces], smooth=True)
    uv = back.data.uv_layers[0].data
    for poly in back.data.polygons:
        for li in poly.loop_indices:
            uv[li].uv = at.uv('paper', 0.2, 0.15)
    pin = geo.sphere('pin', 0.005, loc=(0, -0.006, -0.012), segs=8, rings=6)
    uv_project(pin, at, 'pin')
    return k.merge([sheet, back, pin])


@asset('sat_brass_disc', category='prop_small', layer='play', tags=['brass', 'stone', 'lokum', 'kf1'], profile='cinematic',
       notes="Lokum's place: engraved tortoise in a ring, flush in a dressed paving stone.")
def brass_disc(k):
    at = surface.MapAtlas(k.id + '_atlas', px=512)
    m = at.region('disc', (0, 0, 0.5, 0.5), -0.06, -0.06, 0.12, 0.12, seed=21)
    walk = np.clip(1 - np.hypot(m.X, m.Y) / 0.07, 0, 1)
    surface.metal(m, 'brass', polish=0.5 + 0.5 * walk, tarnish=0.6)
    rr = np.hypot(m.X, m.Y)
    eng = (np.abs(rr - 0.048) < 0.0012).astype(np.float32)
    shell = (((m.X / 0.022) ** 2 + (m.Y / 0.016) ** 2) < 1).astype(np.float32)
    shell_line = shell - ((((m.X / 0.019) ** 2 + (m.Y / 0.013) ** 2) < 1).astype(np.float32))
    head = ((((m.X - 0.027) / 0.007) ** 2 + (m.Y / 0.0055) ** 2) < 1).astype(np.float32)
    legs = sum(((((m.X - sx * 0.016) / 0.005) ** 2 + ((m.Y - sy * 0.015) / 0.0045) ** 2) < 1).astype(np.float32)
               for sx in (-1, 1) for sy in (-1, 1))
    scutes = shell * (np.abs(np.sin(m.X * 260) * np.sin(m.Y * 300)) > 0.92)
    lines = np.clip(eng + shell_line + (head + legs) * 0.8 + scutes * 0.5, 0, 1)
    surface.mark(m, lines, '#3A3424', 0.85, rough=0.6, hgt=-0.0006)
    m.metal *= 1 - lines * 0.7
    s = at.region('stone', (0.5, 0.0, 1.0, 1.0), -0.16, -0.16, 0.32, 0.64, seed=22)
    surface.cobbles(s, size_m=0.5, salt=3, polish=0.8, colors=('#6E6A63', '#66625B'))
    f = at.files()
    k.material('opaque', f['base'], normal=f['normal'], orm=f['orm'])
    disc = geo.cyl('disc', 0.06, 0.06, 0.006, loc=(0, 0, -0.002), segs=40)
    uv = disc.data.uv_layers[0].data
    for p in disc.data.polygons:
        for li in p.loop_indices:
            c = disc.data.vertices[disc.data.loops[li].vertex_index].co
            uv[li].uv = at.uv('disc', c.x, c.y)
    stone = geo.box('stone', (0.32, 0.3, 0.06), loc=(0, 0, -0.031), bevel=0.012, segs=2)
    geo.wonk(stone, 0.003, 6.0, seed=2)
    uv_project(stone, at, 'stone', origin=(-0.16, -0.16, -0.16))
    return k.merge([disc, stone], sink=0.0)


def _dial_paint(px=1024, seed=5):
    """Bone enamel dial, 0.50 m: Arabic numerals (Cormorant Garamond, OFL, the project's title font),
    a minute track, crazing, a hairline crack from the 2, chips at the rim, the maker's small oval."""
    from PIL import Image, ImageDraw, ImageFont
    font_path = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..',
                                              'Sunturn', 'Content', 'Sunturn', 'Data', 'fonts', 'title.ttf'))
    S = px
    im = Image.new('RGB', (S, S), (216, 208, 190))
    d = ImageDraw.Draw(im)
    c = S / 2
    R = S / 2 * 0.98
    for i in range(60):
        a = i * math.pi / 30
        r0 = R * (0.86 if i % 5 == 0 else 0.9)
        w = 5 if i % 5 == 0 else 2
        d.line([(c + r0 * math.sin(a), c - r0 * math.cos(a)), (c + R * 0.94 * math.sin(a), c - R * 0.94 * math.cos(a))],
               fill=(34, 32, 30), width=w)
    d.ellipse([c - R * 0.945, c - R * 0.945, c + R * 0.945, c + R * 0.945], outline=(40, 38, 35), width=3)
    try:
        font = ImageFont.truetype(font_path, int(S * 0.1))
    except OSError:
        font = ImageFont.load_default()
    for n in range(1, 13):
        a = n * math.pi / 6
        x, y = c + R * 0.72 * math.sin(a), c - R * 0.72 * math.cos(a)
        t = str(n)
        bb = d.textbbox((0, 0), t, font=font)
        d.text((x - (bb[2] - bb[0]) / 2 - bb[0], y - (bb[3] - bb[1]) / 2 - bb[1]), t, fill=(30, 28, 26), font=font)
    d.ellipse([c - S * 0.05, c + S * 0.2, c + S * 0.05, c + S * 0.26], outline=(70, 66, 60), width=2)
    a = np.asarray(im, np.float32) / 255.0
    rng = np.random.default_rng(seed)
    n = surface.fbm((S, S), 60, rng, 4)
    a *= (0.93 + 0.07 * n)[..., None]
    yy, xx = np.mgrid[0:S, 0:S].astype(np.float32)
    rr = np.hypot(xx - c, yy - c) / (S / 2)
    a *= (1 - 0.18 * np.clip((rr - 0.8) / 0.2, 0, 1) * (0.5 + 0.5 * n))[..., None]   # grime at the rim
    craze = np.abs(surface.fbm((S, S), 9, rng, 2)) < 0.03
    a[craze] *= 0.82
    crack = [(0.66, 0.24), (0.6, 0.33), (0.62, 0.41), (0.55, 0.47)]
    im2 = Image.fromarray((a * 255).astype(np.uint8))
    d2 = ImageDraw.Draw(im2)
    d2.line([(x * S, y * S) for x, y in crack], fill=(90, 84, 74), width=2)
    a = np.asarray(im2, np.float32) / 255.0
    return a


@asset('sat_clock_dial', category='prop_small', layer='play', origin='custom', tags=['clock', 'enamel', 'kf1'],
       profile='cinematic', notes='origin = dial centre; sits inside the case bezel, in front of the generated dial (its painted hands).')
def clock_dial(k):
    import scipy.ndimage as nd
    at = surface.MapAtlas(k.id + '_atlas', px=1024)
    m = at.region('dial', (0, 0, 1, 1), -0.25, -0.25, 0.5, 0.5, seed=31)
    m.col = _dial_paint(1024)
    m.hgt += m.noise(0.01, 2, salt=1) * 0.0002
    m.rough[:] = 0.3
    f = at.files()
    k.material('opaque', f['base'], normal=f['normal'], orm=f['orm'])
    disc = geo.cyl('dial', 0.245, 0.245, 0.003, loc=(0, 0, 0), segs=64, rot=(math.pi / 2, 0, 0))
    uv = disc.data.uv_layers[0].data
    for p in disc.data.polygons:
        for li in p.loop_indices:
            c = disc.data.vertices[disc.data.loops[li].vertex_index].co
            uv[li].uv = at.uv('dial', c.x, c.z)
    return k.merge([disc])
