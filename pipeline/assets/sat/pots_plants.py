"""The pots and plants of KF1 (code; Tripo set 3's pots came fused into one welded mass).

sat_pot_s / _m / _l: old terracotta pots 0.22, 0.35, 0.55 m: sun-faded, white salt bloom, moss on
the shaded (back-left) side, chips at the rim; the large one cracked and mended with a twist of
wire; soil inside. sat_aksam_sefasi_open (18:47: cream-white four o'clocks, yellow throat, in the
small pot) and _shut (05:17: spent twisted tubes, the same kit, in the large pot behind the cat).
sat_pot_m_leaves: plain leaves and a snail on the rim. sat_geranium_tin: an olive-oil tin, its
print faded to a ghost, with a geranium of faded red flowers (sill of both windows).
"""
import math

from cozykit import geo, surface
from cozykit.foliage import foliage_cards
from cozykit.registry import asset

import _flora
from _sat import uv_project

POTS = {'s': 0.22, 'm': 0.35, 'l': 0.55}


def _pot(k, key):
    H = POTS[key]
    R = H * 0.52
    at = surface.MapAtlas(k.id + '_atlas', px=1024)
    per = 2 * math.pi * R
    m = at.region('body', (0.0, 0.25, 1.0, 1.0), 0, 0, per, H * 1.25, seed=40 + int(H * 100))
    moss = surface.smooth(-((m.X / per * 2 * math.pi) - math.pi * 0.75) ** 2 + 1.2, 0.0, 1.0) * \
        surface.smooth(H * 0.6 - m.Y, 0.0, H * 0.4)
    surface.terracotta(m, salt=1, bloom=0.55, moss_side=moss * 0.9, fade=0.55)
    # wear: rim chips (a band at the top), dirt splash at the foot, the water line
    surface.mark(m, surface.smooth(m.Y - H * 1.05, 0, 0.01) * surface.smooth(m.noise(0.02, 3, salt=3), 0.3, 0.6),
                 '#8A6250', 0.8, hgt=-0.002)
    surface.mark(m, surface.smooth(H * 0.12 - m.Y, 0, H * 0.1), '#5E5850', 0.45)
    if key == 'l':
        crack = surface.line_mask(m, [(per * 0.3, 0.0), (per * 0.32, H * 0.3), (per * 0.29, H * 0.55),
                                      (per * 0.31, H * 0.9)], 0.003)
        surface.mark(m, crack, '#3A302A', 0.9, hgt=-0.002)
    s = at.region('soil', (0.0, 0.0, 0.25, 0.25), 0, 0, 0.3, 0.3, seed=48)
    n = s.noise(0.01, 3, salt=1)
    s.col = surface.lerp(surface.hexc('#3E3632'), surface.hexc('#5A4E44'), surface.smooth(n, -0.5, 0.8))
    s.hgt += n * 0.003
    s.rough[:] = 0.95
    w = at.region('wire', (0.25, 0.0, 0.5, 0.25), 0, 0, 0.1, 0.1, seed=49)
    surface.metal(w, 'iron', tarnish=0.6)
    surface.rust(w, surface.smooth(w.noise(0.01, 3, salt=2), 0.0, 0.6))
    f = at.files()
    k.material('opaque', f['base'], normal=f['normal'], orm=f['orm'])
    prof = [(0.0, 0.0), (R * 0.62, 0.0), (R * 0.66, 0.012), (R * 0.9, H * 0.86), (R * 0.93, H * 0.87),
            (R * 1.02, H * 0.885), (R * 1.03, H * 0.99), (R * 0.98, H), (R * 0.89, H * 0.995), (R * 0.86, H * 0.9),
            (R * 0.62, H * 0.06), (0.0, H * 0.06)]
    pot = geo.lathe('pot', prof, segs=40, region=at.rect('body'), close_top=False, close_bottom=False)
    geo.wonk(pot, H * 0.006, 6.0, seed=int(H * 100))
    parts = [pot]
    soil = geo.cyl('soil', R * 0.87, R * 0.87, 0.01, loc=(0, 0, H * 0.9), segs=24)
    uv_project(soil, at, 'soil')
    parts.append(soil)
    if key == 'l':
        # the mend: a twist of wire round the neck, knotted over the crack
        pts = [(R * 0.94 * math.cos(a), R * 0.94 * math.sin(a), H * 0.8 + 0.004 * math.sin(a * 7))
               for a in [i * 2 * math.pi / 48 for i in range(49)]]
        wire = geo.tube('wire', pts, [0.0025] * len(pts), sides=5)
        uv_project(wire, at, 'wire')
        knot = geo.tube('knot', [(R * 0.95 * math.cos(-1.9), R * 0.95 * math.sin(-1.9), H * 0.8),
                                 (R * 1.0 * math.cos(-1.9), R * 1.0 * math.sin(-1.9), H * 0.78),
                                 (R * 1.0 * math.cos(-1.85), R * 1.0 * math.sin(-1.85), H * 0.75)], [0.003] * 3, sides=5)
        uv_project(knot, at, 'wire')
        parts += [wire, knot]
    k.socket('sit', (0, 0, H * 0.9))
    return k.merge(parts)


@asset('sat_pot_s', category='prop_small', layer='play', tags=['terracotta', 'pot', 'kf1'], profile='cinematic')
def pot_s(k):
    return _pot(k, 's')


@asset('sat_pot_m', category='prop_small', layer='play', tags=['terracotta', 'pot', 'kf1'], profile='cinematic')
def pot_m(k):
    return _pot(k, 'm')


@asset('sat_pot_l', category='prop_small', layer='play', tags=['terracotta', 'pot', 'kf1'], profile='cinematic',
       notes='cracked and mended with a twist of wire; the key lies under it (unseen).')
def pot_l(k):
    return _pot(k, 'l')


def _bush(k, painter, kw, lobes, n_cards, card, seed, rows=2):
    at = k.atlas('cards', px=1024, masked=True)
    for r in range(rows):
        for c in range(2):
            at.add_array('c%d%d' % (r, c), (c / 2, r / rows, (c + 1) / 2, (r + 1) / rows), painter,
                         painter.__name__ + 'v1', seed=seed + r * 2 + c, **kw)
    k.material('foliage', at, rough=0.7)
    ob = foliage_cards(k.id, lobes, n_cards, card, seed=seed, grid=2)
    return ob, at


def _cards(k, painter, kw, lobes, n_cards, card, seed):
    import random
    at = k.atlas('cards', px=1024, masked=True)
    regions = []
    for r in range(2):
        for c in range(2):
            name = 'c%d%d' % (r, c)
            at.add_array(name, (c / 2, r / 2, (c + 1) / 2, (r + 1) / 2), painter, painter.__name__ + 'v1',
                         seed=seed + r * 2 + c, **kw)
            regions.append(name)
    k.material('foliage', at, rough=0.7)
    rng = random.Random(seed)
    from cozykit.foliage import tuft_cards
    cards = []
    for i in range(n_cards):
        lc, lr = lobes[rng.randrange(len(lobes))]
        cards.append(dict(pos=(lc[0] + rng.gauss(0, lr * 0.5), lc[1] + rng.gauss(0, lr * 0.3), lc[2]),
                          w=card * rng.uniform(0.8, 1.2), h=card * rng.uniform(0.9, 1.3),
                          yaw=rng.uniform(-0.9, 0.9), lean=rng.uniform(-0.15, 0.15), bend=rng.uniform(0.0, 0.2),
                          region=at.uv(regions[rng.randrange(4)], inset=0.01), segs=2))
    return tuft_cards(k.id, cards)


@asset('sat_aksam_sefasi_open', category='shrub', layer='play', sway='tuft', tags=['plant', 'flower', 'kf1', 'hour'],
       profile='cinematic', notes='18:47 state: flowers open (the pool hour).')
def aksam_open(k):
    ob = _cards(k, _flora.flowers, {'state': 'open', 'n': 6}, [((0, 0, 0.0), 0.12)], 16, 0.3, seed=60)
    return k.merge([ob])


@asset('sat_aksam_sefasi_shut', category='shrub', layer='play', sway='tuft', tags=['plant', 'flower', 'kf1', 'hour'],
       profile='cinematic', notes='05:17 state: flowers shut. Planted at the back of the large pot, behind the cat.')
def aksam_shut(k):
    ob = _cards(k, _flora.flowers, {'state': 'shut', 'n': 7}, [((0.0, 0.08, 0.0), 0.16)], 18, 0.32, seed=70)
    return k.merge([ob])


@asset('sat_pot_m_leaves', category='shrub', layer='play', sway='tuft', tags=['plant', 'kf1'], profile='cinematic',
       notes='plain leaves; the snail sits on the pot rim (an opaque part).')
def pot_m_leaves(k):
    ob = _cards(k, _flora.leaves, {'n': 10, 'shape': 'ovate'}, [((0, 0, 0.0), 0.1)], 12, 0.26, seed=80)
    # the snail on the rim (front-right): a spiral shell and a body
    k.material('opaque', None, color=(0.32, 0.27, 0.22), rough=0.45)
    shell = geo.sphere('shell', 0.012, loc=(0.13, -0.08, 0.035), scale=(1.0, 0.8, 0.9), segs=12, rings=8)
    body = geo.tube('body', [(0.115, -0.07, 0.03), (0.13, -0.09, 0.028), (0.148, -0.1, 0.03)], [0.004, 0.005, 0.003],
                    sides=6)
    geo.uv_fill(shell, (0, 0, 1, 1))
    geo.uv_fill(body, (0, 0, 1, 1))
    return k.merge([ob, shell, body], sink=0.0)


@asset('sat_geranium_tin', category='prop_small', layer='play', sway='tuft', tags=['plant', 'tin', 'kf1'],
       profile='cinematic')
def geranium_tin(k):
    at = surface.MapAtlas(k.id + '_tin', px=512)
    m = at.region('tin', (0, 0, 1, 1), 0, 0, 0.5, 0.5, seed=91)
    surface.metal(m, 'tin', tarnish=0.55)
    # the faded print: a ghost band and a round emblem, almost gone
    band = surface.rect_mask(m, 0.0, 0.5, 0.05, 0.11, soft=0.004) * surface.smooth(m.noise(0.03, 3, salt=1), -0.4, 0.3)
    surface.mark(m, band, '#6C7563', 0.6, rough=0.6)
    m.metal *= 1 - band * 0.8
    em = surface.disc_mask(m, 0.06, 0.08, 0.025, 0.003) * surface.smooth(m.noise(0.02, 3, salt=2), -0.4, 0.3)
    surface.mark(m, em, '#8E7A52', 0.6, rough=0.6)
    surface.rust(m, surface.smooth(0.03 - m.Y, 0, 0.03) + surface.smooth(m.noise(0.02, 3, salt=3), 0.5, 0.9) * 0.5)
    f = at.files()
    leaves_ob = _cards(k, _flora.geranium, {}, [((0, 0, 0.12), 0.06)], 9, 0.2, seed=95)
    k.material('opaque', f['base'], normal=f['normal'], orm=f['orm'])
    tin = geo.box('tin', (0.12, 0.09, 0.14), loc=(0, 0, 0.07), bevel=0.006, segs=2)
    geo.wonk(tin, 0.002, 10.0, seed=3)
    uv_project(tin, at, 'tin')
    return k.merge([leaves_ob, tin])
