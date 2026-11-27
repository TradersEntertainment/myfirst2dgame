"""The landscape behind Saatli, built as LAYERS (each one asset, each a far card in the engine).

Geography (scene space S: +X east = screen right, +Z north = into the screen, +Y up): the town lies on a
hillside that falls to the Aegean on the WEST (screen left). Behind the street the old quarter climbs to
the east and north in broken terraces; above it the olive terraces held by dry-stone walls, the cemetery's
cypresses on one shoulder (he was buried there yesterday), then the bare ridge. To the left the land falls
away to a plain with a few lights, the sea as a thin band and the long back of an island.

sat_far_quarter  (L2, z 22..95)  houses of 3-6 m with gable, hipped and flat roofs at varied angles, set in
                 broken terraces with gaps: garden walls with a fig and a pomegranate, a paler lane cutting
                 up as a diagonal, a vine pergola, chimneys, an electricity pole with sagging wires, one big
                 plane crown on the skyline, a few warm kitchen windows (emit_window).
sat_far_hill     (L3 + L4, z 120..1600) olive terraces as soft bands (dry-stone walls, rows of grey olives),
                 the cemetery's cypress group on the eastern shoulder, the bare ridge with one notch.
sat_far_sea      (L5, z 2500..12000) the plain far below with four tiny lights, the sea band, an island.
Origins (custom) at scene (105, 0, 0); exported as plain meshes here, as baked far cards in the engine.
"""
import math

import numpy as np

from cozykit import geo, surface
from cozykit.foliage import tuft_cards
from cozykit.registry import asset

import _flora
from _sat import slab, uv_project

OX = 105.0


def _atlas(k, px=512):
    at = surface.MapAtlas(k.id + '_atlas', px=px)
    w = at.region('wall', (0, 0.5, 0.5, 1), 0, 0, 6, 6, seed=1)
    w.col = surface.lerp(surface.hexc('#A39C8E'), surface.hexc('#8E8779'), surface.smooth(w.noise(1.2, 3, salt=1), -0.6, 0.6))
    surface.mark(w, surface.smooth(w.Y - 4.5, 0, 1.5), '#7E786C', 0.4)
    w.rough[:] = 0.92
    r = at.region('roof', (0.5, 0.5, 1, 1), 0, 0, 6, 6, seed=2)
    r.col = surface.lerp(surface.hexc('#6E584C'), surface.hexc('#5A4A42'), surface.smooth(r.noise(0.8, 3, salt=1), -0.5, 0.5))
    rows = (np.abs(((r.Y / 0.35) % 1) - 0.5) < 0.08).astype(np.float32)
    surface.mark(r, rows, '#3E3430', 0.5)
    r.rough[:] = 0.9
    d = at.region('dark', (0, 0.25, 0.25, 0.5), 0, 0, 2, 2, seed=3)
    d.col[:] = surface.hexc('#26272A')
    g = at.region('glow', (0.25, 0.25, 0.5, 0.5), 0, 0, 2, 2, seed=4)
    g.col[:] = surface.hexc('#F2C98E')
    s = at.region('stone', (0.5, 0.25, 1, 0.5), 0, 0, 6, 3, seed=5)
    s.col = surface.lerp(surface.hexc('#8E8A80'), surface.hexc('#7A766C'), surface.smooth(s.noise(0.3, 3, salt=1), -0.5, 0.5))
    lane = at.region('lane', (0, 0, 0.5, 0.25), 0, 0, 6, 3, seed=6)
    lane.col = surface.lerp(surface.hexc('#B5AFA2'), surface.hexc('#A39C8E'), surface.smooth(lane.noise(0.4, 3, salt=1), -0.5, 0.5))
    ea = at.region('earth', (0.5, 0, 1, 0.25), 0, 0, 6, 3, seed=7)
    ea.col = surface.lerp(surface.hexc('#5E584E'), surface.hexc('#4E4A42'), surface.smooth(ea.noise(0.5, 3, salt=1), -0.5, 0.5))
    ea.rough[:] = 0.95
    return at


def _house(parts, at, x, z, w, d, h, yb, kind, rng, lit=False, win=True):
    body = slab('house', x, x + w, z, z + d, yb - 6.0, yb + h)
    uv_project(body, at, 'wall')
    parts.append(body)
    top = yb + h
    if kind == 'gable_x':       # ridge along x, slopes front and back
        p = rng.uniform(0.9, 1.6)
        v = [(x - 0.3, z - 0.35, top), (x + w + 0.3, z - 0.35, top), (x + w + 0.3, z + d / 2, top + p), (x - 0.3, z + d / 2, top + p)]
        ob = geo.obj_from_pydata('roof', v, [(0, 1, 2, 3)], smooth=False)
        v2 = [(x - 0.3, z + d / 2, top + p), (x + w + 0.3, z + d / 2, top + p), (x + w + 0.3, z + d + 0.3, top), (x - 0.3, z + d + 0.3, top)]
        ob2 = geo.obj_from_pydata('roof', v2, [(0, 1, 2, 3)], smooth=False)
        gab = geo.obj_from_pydata('gable', [(x, z, top), (x, z + d / 2, top + p), (x, z + d, top)], [(0, 2, 1)], smooth=False)
        gab2 = geo.obj_from_pydata('gable', [(x + w, z, top), (x + w, z + d / 2, top + p), (x + w, z + d, top)], [(0, 1, 2)], smooth=False)
        for o in (ob, ob2):
            uv_project(o, at, 'roof')
            parts.append(o)
        for o in (gab, gab2):
            uv_project(o, at, 'wall')
            parts.append(o)
    elif kind == 'gable_z':     # ridge into the depth: a gable wall faces the camera
        p = rng.uniform(1.0, 1.8)
        gab = geo.obj_from_pydata('gable', [(x, z, top), (x + w, z, top), (x + w / 2, z, top + p)], [(0, 1, 2)], smooth=False)
        uv_project(gab, at, 'wall')
        r1 = geo.obj_from_pydata('roof', [(x - 0.3, z - 0.3, top - 0.1), (x + w / 2, z - 0.3, top + p), (x + w / 2, z + d + 0.3, top + p),
                                          (x - 0.3, z + d + 0.3, top - 0.1)], [(0, 3, 2, 1)], smooth=False)
        r2 = geo.obj_from_pydata('roof', [(x + w / 2, z - 0.3, top + p), (x + w + 0.3, z - 0.3, top - 0.1), (x + w + 0.3, z + d + 0.3, top - 0.1),
                                          (x + w / 2, z + d + 0.3, top + p)], [(0, 3, 2, 1)], smooth=False)
        for o in (r1, r2):
            uv_project(o, at, 'roof')
            parts.append(o)
        parts.append(gab)
    elif kind == 'hip':
        p = rng.uniform(0.8, 1.3)
        cx, cz = x + w / 2, z + d / 2
        apex = [(cx - w * 0.15, cz, top + p), (cx + w * 0.15, cz, top + p)]
        base = [(x - 0.3, z - 0.3, top), (x + w + 0.3, z - 0.3, top), (x + w + 0.3, z + d + 0.3, top), (x - 0.3, z + d + 0.3, top)]
        for f in ((base[0], base[1], apex[1], apex[0]), (base[1], base[2], apex[1]), (base[2], base[3], apex[0], apex[1]), (base[3], base[0], apex[0])):
            ob = geo.obj_from_pydata('roof', list(f), [tuple(range(len(f)))], smooth=False)
            uv_project(ob, at, 'roof')
            parts.append(ob)
    else:                       # flat roof with a low parapet
        par = slab('parapet', x - 0.05, x + w + 0.05, z - 0.05, z + d + 0.05, top, top + 0.35)
        uv_project(par, at, 'wall')
        parts.append(par)
    if rng.random() < 0.45:
        cxx = x + w * rng.uniform(0.2, 0.8)
        ch = slab('chimney', cxx, cxx + 0.45, z + d * 0.4, z + d * 0.4 + 0.45, top, top + rng.uniform(1.4, 2.2))
        uv_project(ch, at, 'wall')
        parts.append(ch)
    if win:
        for _ in range(rng.randint(1, 2)):
            wx = x + rng.uniform(0.4, max(0.5, w - 1.0))
            wz = yb + rng.uniform(0.8, max(0.9, h - 1.3))
            ob = slab('win', wx, wx + 0.55, z - 0.04, z, wz, wz + 0.8, slot='emit_window' if lit else 'opaque')
            uv_project(ob, at, 'glow' if lit else 'dark')
            parts.append(ob)
            lit = False


def _leafy(k, at_name='trees', cols=('#3E4636', '#4A5240', '#343C2E')):
    la = k.atlas(at_name, px=512, masked=True)
    for c in range(4):
        la.add_array('t%d' % c, (c / 4, 0, (c + 1) / 4, 1), _flora.leaves, 'farleafv1', seed=2000 + c, n=14,
                     shape='round', length=(0.25, 0.4), width=1.0, cols=cols, spread=3.0, centre=(0.5, 0.6))
    return la


@asset('sat_far_quarter', category='far_silhouette', layer='distant', origin='custom', tags=['town', 'far', 'layer', 'kf1'],
       budget=8000, profile='cinematic', notes='L2: the old quarter climbing behind the street (z 22..95). origin = scene (105, 0, 0).')
def far_quarter(k):
    at = _atlas(k)
    f = at.files()
    la = _leafy(k)
    k.material('opaque', f['base'], normal=f['normal'], orm=f['orm'])
    k.material('emit_window', f['base'], emit=4.0)
    k.material('foliage', la, rough=0.8)
    rng = k.rng('quarter')
    parts, cards = [], []

    def ground(x, z):
        """The hillside: rising east (x) and north (z), falling away west to the sea."""
        return 1.5 + 0.11 * max(x + 12.0, 0.0) + 0.09 * (z - 22.0) - 0.15 * max(-12.0 - x, 0.0)
    # terraces of houses in broken rows; gaps hold garden walls and trees
    lit_plan = {(1, 9), (2, 5), (3, 11)}      # the few lit kitchens (plus a rare chance), leading the eye to the tower
    for row, (z0, xs, xe) in enumerate(((24.0, -22, 30), (36.0, -18, 40), (50.0, -14, 50), (66.0, -6, 58), (84.0, 4, 64))):
        x = xs + rng.uniform(-2, 2)
        i = 0
        while x < xe:
            gap = rng.random() < 0.18
            w = rng.uniform(3.0, 6.0)
            if gap:
                # a garden: low wall, a fig or pomegranate, sometimes a vine pergola
                yb = ground(x, z0)
                gw = slab('garden_wall', x, x + w, z0 - 0.2, z0 + 0.2, yb - 1.0, yb + 1.4)
                uv_project(gw, at, 'stone')
                parts.append(gw)
                cx = x + w / 2
                for t in range(rng.randint(5, 9)):
                    cards.append(dict(pos=(cx + rng.gauss(0, 1.0), z0 + 1.0 + rng.uniform(0, 1.5), yb + rng.uniform(1.0, 3.2)),
                                      w=rng.uniform(1.6, 2.6), h=rng.uniform(1.6, 2.4), yaw=rng.uniform(-0.6, 0.6),
                                      lean=rng.uniform(-0.2, 0.2), bend=0.0, region=la.uv('t%d' % rng.randrange(4), inset=0.01), segs=1))
                if rng.random() < 0.5:
                    for px in (x + 0.4, x + w - 0.4):
                        post = slab('pergola_post', px, px + 0.12, z0 + 0.6, z0 + 0.72, yb - 0.5, yb + 2.4)
                        uv_project(post, at, 'stone')
                        parts.append(post)
                    beam = slab('pergola', x + 0.3, x + w - 0.3, z0 + 0.6, z0 + 2.4, yb + 2.4, yb + 2.5)
                    uv_project(beam, at, 'dark')
                    parts.append(beam)
            else:
                d = rng.uniform(4.0, 6.5)
                h = rng.uniform(2.8, 4.8)
                zz = z0 + rng.uniform(-1.5, 1.5)
                kind = rng.choice(['gable_x', 'gable_x', 'gable_z', 'hip', 'flat'])
                _house(parts, at, x, zz, w, d, h, ground(x, zz), kind, rng, lit=(row, i) in lit_plan or rng.random() < 0.05)
            x += w + rng.uniform(0.0, 0.8) + (rng.uniform(1.0, 3.0) if rng.random() < 0.2 else 0.0)
            i += 1
    # the lane: a paler diagonal stair climbing through the quarter
    lane_pts = [(-9.0, 22.0), (-2.0, 34.0), (6.0, 47.0), (14.0, 62.0), (22.0, 80.0), (27.0, 95.0)]
    for (xa, za), (xb, zb) in zip(lane_pts[:-1], lane_pts[1:]):
        v = [(xa - 0.9, za, ground(xa, za) + 0.05), (xa + 0.9, za, ground(xa, za) + 0.05),
             (xb + 0.9, zb, ground(xb, zb) + 0.05), (xb - 0.9, zb, ground(xb, zb) + 0.05)]
        ob = geo.obj_from_pydata('lane', v, [(0, 1, 2, 3)], smooth=False)
        uv_project(ob, at, 'lane')
        parts.append(ob)
    # the hillside itself under and between the houses (earth and rubble terraces)
    for (za, zb) in ((20.0, 40.0), (40.0, 70.0), (70.0, 100.0)):
        v = [(-40.0, za, ground(-40, za) - 0.2), (80.0, za, ground(80, za) - 0.2), (80.0, zb, ground(80, zb) - 0.2), (-40.0, zb, ground(-40, zb) - 0.2)]
        ob = geo.obj_from_pydata('hillside', v, [(0, 1, 2, 3)], smooth=False)
        uv_project(ob, at, 'earth')
        parts.append(ob)
    # one big plane-tree crown on the skyline and its trunk
    px, pz = 21.0, 44.0
    trunk = geo.cyl('plane_trunk', 0.5, 0.35, 7.0, loc=(px, pz, ground(px, pz) + 3.5), segs=8)
    uv_project(trunk, at, 'stone')
    parts.append(trunk)
    for t in range(26):
        a = rng.uniform(0, 2 * math.pi)
        r = rng.uniform(0, 4.5)
        cards.append(dict(pos=(px + math.cos(a) * r, pz - 1.5 + rng.uniform(-1, 1), ground(px, pz) + 6.0 + rng.uniform(0, 5.5) * (1 - r / 6)),
                          w=rng.uniform(2.8, 4.0), h=rng.uniform(2.5, 3.5), yaw=rng.uniform(-0.5, 0.5), lean=0.0, bend=0.0,
                          region=la.uv('t%d' % rng.randrange(4), inset=0.01), segs=1))
    # an electricity pole and its wires sagging across the roofs
    for (qx, qz) in ((-4.0, 30.0), (12.0, 31.0), (27.0, 33.0)):
        pole = geo.cyl('pole', 0.13, 0.09, 8.5, loc=(qx, qz, ground(qx, qz) + 4.25), segs=6)
        arm = slab('pole_arm', qx - 0.6, qx + 0.6, qz - 0.05, qz + 0.05, ground(qx, qz) + 8.0, ground(qx, qz) + 8.12)
        for o in (pole, arm):
            uv_project(o, at, 'dark')
            parts.append(o)
    for dx in (-0.5, 0.5):
        pts = []
        for (qa, za), (qb, zb) in (((-4.0, 30.0), (12.0, 31.0)), ((12.0, 31.0), (27.0, 33.0))):
            for t in np.linspace(0, 1, 9):
                x = qa + (qb - qa) * t
                z = za + (zb - za) * t
                y = ground(qa, za) * (1 - t) + ground(qb, zb) * t + 8.05 - 0.9 * (1 - (2 * t - 1) ** 2)
                pts.append((x + dx, z, y))
        wire = geo.tube('wire', pts, [0.025] * len(pts), sides=4)
        uv_project(wire, at, 'dark')
        parts.append(wire)
    # the minaret: thinner and further than the tower, on the left (west) of the quarter
    mx, mz = -27.0, 72.0
    mb = ground(mx, mz)
    for (r0, r1, z0, z1, reg) in ((1.05, 0.95, mb - 1.0, mb + 6.0, 'wall'), (0.85, 0.8, mb + 6.0, mb + 19.0, 'wall'),
                                  (1.25, 1.25, mb + 19.0, mb + 19.5, 'stone'), (0.78, 0.75, mb + 19.5, mb + 22.0, 'wall'),
                                  (0.8, 0.02, mb + 22.0, mb + 26.5, 'roof')):
        o = geo.cyl('minaret', r0, r1, z1 - z0, loc=(mx, mz, (z0 + z1) / 2), segs=12)
        uv_project(o, at, reg)
        parts.append(o)
    parts.append(tuft_cards('quarter_trees', cards))
    return k.merge(parts)


@asset('sat_far_hill', category='landform', layer='distant', origin='custom', tags=['olive', 'cypress', 'ridge', 'far',
       'layer', 'kf1'], budget=20000, profile='cinematic',
       notes='L3 olive terraces + the cemetery cypresses (z 120..420), L4 the bare ridge with one notch (z 1500). origin = scene (105, 0, 0).')
def far_hill(k):
    at = _atlas(k)
    f = at.files()
    la = k.atlas('olives', px=512, masked=True)
    for c in range(2):
        la.add_array('o%d' % c, (c / 2, 0.5, (c + 1) / 2, 1), _flora.leaves, 'olivev2', seed=2100 + c, n=60, shape='ovate',
                     length=(0.08, 0.14), width=0.4, cols=('#8E9484', '#9CA092', '#7E8474'), spread=3.0, centre=(0.5, 0.65))
        la.add_array('c%d' % c, (c / 2, 0.0, (c + 1) / 2, 0.5), _flora.spray, 'cypv1', seed=2110 + c,
                     cols=('#2E3830', '#34403A', '#283028'))
    k.material('opaque', f['base'], normal=f['normal'], orm=f['orm'])
    k.material('foliage', la, rough=0.85)
    rng = k.rng('hill')
    parts, cards = [], []

    CAM = (-0.2, 1.2, -34.0)            # Frame B's lens in this asset's frame (origin scene x 105)

    def elev(x, d, base=9.0, slope=0.17):
        """Skyline elevation (degrees) as seen from the poster camera: low toward the sea (west, left),
        rising to the eastern shoulder (right)."""
        az = math.degrees(math.atan2(x - CAM[0], d))
        e = base + slope * az + 0.8 * math.sin(az * 0.21 + 0.7)
        if az < -12:
            e -= (-12 - az) * 0.32                # the land falls away to the sea
        return e

    def hill(x, z):
        d = 330.0 - CAM[2]
        top = CAM[1] + d * math.tan(math.radians(elev(x, d)))
        return 4.0 + (top - 4.0) * (0.3 + 0.7 * (z - 120.0) / 210.0)
    # the hill in bands; terraces: dry-stone walls along the contours, broken, irregularly spaced;
    # olive trees in loose rows, silver-grey
    zs = [110.0]
    while zs[-1] < 330.0:
        zs.append(zs[-1] + rng.uniform(6.0, 13.0))
    for za, zb in zip(zs[:-1], zs[1:]):
        xs = np.linspace(-170.0, 190.0, 19)
        verts, faces = [], []
        for zz in (za, zb):
            for x in xs:
                verts.append((x, zz, hill(x, zz) + (0.0 if zz == za else -0.8)))
        n = len(xs)
        for i in range(n - 1):
            faces.append((i, i + 1, n + i + 1, n + i))
        band = geo.obj_from_pydata('terrace', verts, faces, smooth=True)
        uv_project(band, at, 'earth')
        parts.append(band)
        x = -170.0
        while x < 190.0:
            seg = rng.uniform(15, 45)
            if rng.random() < 0.75:
                wall = [(xx, za + 0.2, hill(xx, za) + 0.5) for xx in np.linspace(x, min(x + seg, 190.0), 5)]
                wl = geo.tube('drystone', wall, [0.45] * len(wall), sides=4)
                uv_project(wl, at, 'stone')
                parts.append(wl)
            x += seg + rng.uniform(3, 12)
        for t in range(int(rng.uniform(10, 18))):
            x = rng.uniform(-160, 180)
            zz = za + rng.uniform(1.5, max(2.0, zb - za - 1.0))
            cards.append(dict(pos=(x, zz, hill(x, zz) - 0.3), w=rng.uniform(5.0, 7.5), h=rng.uniform(4.0, 5.5),
                              yaw=rng.uniform(-0.4, 0.4), lean=0.0, bend=0.0, region=la.uv('o%d' % rng.randrange(2), inset=0.01),
                              segs=1))
    # the cemetery's cypress group on the eastern shoulder (and its low white wall)
    cx, cz = 95.0, 285.0
    cw = slab('cemetery_wall', cx - 14, cx + 14, cz - 0.4, cz + 0.4, hill(cx, cz) - 1.0, hill(cx, cz) + 1.6)
    uv_project(cw, at, 'lane')
    parts.append(cw)
    for t in range(11):
        x = cx + rng.uniform(-12, 12)
        zz = cz + rng.uniform(1, 14)
        hgt = rng.uniform(11, 17)
        cards.append(dict(pos=(x, zz, hill(x, zz) - 0.5), w=rng.uniform(2.0, 2.8), h=hgt, yaw=rng.uniform(-0.3, 0.3),
                          lean=0.0, bend=0.0, region=la.uv('c%d' % rng.randrange(2), inset=0.01), segs=1))
    # L4: the bare ridge (z 1500): a soft line above the hill, one notch, falling to the sea in the west
    xs = np.linspace(-1300.0, 1300.0, 120)
    top = []
    d = 1500.0 - CAM[2]
    for x in xs:
        e = elev(x, d, base=11.2, slope=0.2) + 0.5 * math.sin(x / 140.0 + 0.4) + 0.2 * math.sin(x / 37.0)
        az = math.degrees(math.atan2(x - CAM[0], d))
        e -= 1.4 * math.exp(-((az - 6.0) / 1.6) ** 2)                  # the notch (a saddle) right of the tower
        top.append(CAM[1] + d * math.tan(math.radians(max(e, -1.0))))
    verts = [(x, 1500.0, -60.0) for x in xs] + [(x, 1500.0, y) for x, y in zip(xs, top)]
    n = len(xs)
    faces = [(i, i + 1, n + i + 1, n + i) for i in range(n - 1)]
    ridge = geo.obj_from_pydata('ridge', verts, faces, smooth=False)
    uv_project(ridge, at, 'earth')
    parts.append(ridge)
    parts.append(tuft_cards('hill_trees', cards))
    return k.merge(parts)


@asset('sat_far_sea', category='far_silhouette', layer='distant', origin='custom', tags=['sea', 'island', 'plain', 'far', 'layer', 'kf1'],
       budget=2000, profile='cinematic', notes='L5: the plain far below with four lights, the sea band, the island (west, screen left).')
def far_sea(k):
    at = surface.MapAtlas(k.id + '_atlas', px=256)
    p = at.region('plain', (0, 0.5, 0.5, 1), 0, 0, 1, 1, seed=1)
    p.col[:] = surface.hexc('#3A3E40')
    s = at.region('sea', (0.5, 0.5, 1, 1), 0, 0, 1, 1, seed=2)
    s.col[:] = surface.hexc('#2E3644')
    s.rough[:] = 0.2
    i = at.region('island', (0, 0, 0.5, 0.5), 0, 0, 1, 1, seed=3)
    i.col[:] = surface.hexc('#303438')
    g = at.region('glow', (0.5, 0, 1, 0.5), 0, 0, 1, 1, seed=4)
    g.col[:] = surface.hexc('#F2C98E')
    f = at.files()
    k.material('opaque', f['base'], normal=f['normal'], orm=f['orm'])
    k.material('emit_window', f['base'], emit=12.0)
    parts = []
    plain = geo.obj_from_pydata('plain', [(-9000, 1500, -95), (-60, 1500, -95), (-60, 5000, -95), (-9000, 5000, -95)],
                                [(0, 1, 2, 3)], smooth=False)
    uv_project(plain, at, 'plain')
    sea = geo.obj_from_pydata('sea', [(-30000, 5000, -96), (-60, 5000, -96), (-60, 40000, -96), (-30000, 40000, -96)],
                              [(0, 1, 2, 3)], smooth=False)
    uv_project(sea, at, 'sea')
    parts += [plain, sea]
    xs = np.linspace(-9500, -3000, 30)
    top = [-96 + 330 * math.sin(math.pi * (x + 9500) / 6500) ** 0.7 + 30 * math.sin(x / 300) for x in xs]
    verts = [(x, 12000, -100) for x in xs] + [(x, 12000, y) for x, y in zip(xs, top)]
    n = len(xs)
    isl = geo.obj_from_pydata('island', verts, [(i, i + 1, n + i + 1, n + i) for i in range(n - 1)], smooth=False)
    uv_project(isl, at, 'island')
    parts.append(isl)
    for (x, z) in ((-420, 1900), (-900, 2400), (-1500, 2100), (-700, 3300)):
        lamp = geo.sphere('light', 2.5, loc=(x, z, -92), segs=6, rings=4, slot='emit_window')
        uv_project(lamp, at, 'glow')
        parts.append(lamp)
    return k.merge(parts)
