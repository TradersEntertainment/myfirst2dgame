"""PROVISIONAL storybook content (pipeline proof; the storybook look was retired on 2026-11-27).
Clay pots (cmn_pot_a/b/c) and planted flowerpots (cmn_flowerpot_a/b).

Pots are lathed with a real lip and an inner wall (no see-through hole from above), painted
terracotta with glazed bands. Flowerpots carry a card plant (foliage slot) instead of B's clay
balls, so the plant reads soft and leafy next to the hard pot.
"""
from cozykit import geo, paint
from cozykit.foliage import foliage_cards
from cozykit.registry import asset

from _cmn import SW, swatches

# (height, radius, outer profile as (r fraction, z fraction) bottom -> rim, colours, bands)
POTS = {
    'a': dict(h=0.72, r=0.27, prof=[(0.0, 0.0), (0.55, 0.0), (0.74, 0.06), (0.97, 0.32), (1.0, 0.48), (0.84, 0.72),
                                     (0.55, 0.85), (0.5, 0.93), (0.6, 0.98), (0.62, 1.0)],
              base='#c26a40', alt='#b05a34', bands=[(0.22, 0.035, '#efe2c4'), (0.27, 0.05, '#3f7f86'),
                                                     (0.34, 0.035, '#efe2c4')], lean=(0.01, 0.0)),
    'b': dict(h=0.5, r=0.21, prof=[(0.0, 0.0), (0.6, 0.0), (0.86, 0.14), (1.0, 0.45), (0.92, 0.74), (0.72, 0.88),
                                    (0.78, 0.97), (0.8, 1.0)],
              base='#b8743e', alt='#a4643a', bands=[(0.2, 0.04, '#efe2c4'), (0.62, 0.03, '#3f7f86')], lean=(-0.015, 0.0)),
    'c': dict(h=0.3, r=0.16, prof=[(0.0, 0.0), (0.72, 0.0), (0.95, 0.18), (1.0, 0.55), (0.94, 0.85), (1.02, 0.96),
                                    (1.0, 1.0)],
              base='#d08a52', alt='#bb7746', bands=[(0.12, 0.06, '#3f7f86'), (0.3, 0.03, '#efe2c4')], lean=(0.0, 0.0)),
}


def pot_parts(k, at, region_body, region_inside, h, r, prof, wall=0.022, segs=20, seed=0, lean=(0, 0)):
    outer = [(a * r, b * h) for a, b in prof]
    rim_r, rim_z = outer[-1]
    lip = [(rim_r, rim_z), (rim_r - wall * 0.5, rim_z + wall * 0.45), (rim_r - wall, rim_z)]
    body = geo.lathe(k.id + '_body', outer + lip[1:], segs=segs, region=region_body, close_top=False,
                     close_bottom=True)
    # inner wall: from the rim's inner edge down to a floor at 25 % height (follows the outside)
    inner = [(max(rr - wall, 0.0), max(z, h * 0.25)) for rr, z in outer if z >= h * 0.25][::-1]
    inner = [(rim_r - wall, rim_z)] + [p for p in inner if p[1] < rim_z - 1e-4]
    inner.append((0.0, inner[-1][1]))
    inside = geo.lathe(k.id + '_inside', inner[::-1], segs=segs, region=region_inside, close_top=False,
                       close_bottom=False, facing='in')
    parts = [body, inside]
    for p in parts:
        geo.wonk(p, 0.006, 3.0, seed=seed, lean=lean)
    return parts


def _pot(k, v):
    P = POTS[v]
    at = k.atlas(px=512)
    at.add('body', (0.0, 0.0, 0.75, 1.0), paint.terracotta, seed=12 + ord(v), base_c=P['base'], alt=P['alt'],
           bands=P['bands'])
    swatches(at, rect=(0.75, 0.75, 1.0, 1.0))
    k.material('opaque', at, rough=0.72)
    parts = pot_parts(k, at, at.uv('body', 0.01), at.cell('sw', SW['soil'], 0.1), P['h'], P['r'], P['prof'],
                      seed=ord(v), lean=P['lean'])
    return k.merge(parts)


@asset('cmn_pot_a', category='prop_small', layer='play', tags=['clay', 'pot', 'container', 'tall', 'provisional'])
def pot_a(k):
    return _pot(k, 'a')


@asset('cmn_pot_b', category='prop_small', layer='play', tags=['clay', 'pot', 'container', 'provisional'])
def pot_b(k):
    return _pot(k, 'b')


@asset('cmn_pot_c', category='prop_small', layer='play', tags=['clay', 'pot', 'container', 'small', 'provisional'])
def pot_c(k):
    return _pot(k, 'c')


PLANTS = {
    'a': dict(petals=('#d0473a', '#e0604a', '#c23a34'), centre='#f2c14e', pot='#c26a40', band='#efe2c4',
              leaf=[('#2b4a3a', '#3e6544'), ('#4a7a3a', '#7aa245')]),      # red geraniums
    'b': dict(petals=('#efb83a', '#f0a23a', '#f6d060'), centre='#9a4a2a', pot='#b8743e', band='#3f7f86',
              leaf=[('#2e4c3c', '#41684a'), ('#55843c', '#8cae4a')]),      # marigolds
}


def _flowerpot(k, v):
    P = PLANTS[v]
    at = k.atlas(px=512)
    at.add('body', (0.0, 0.0, 0.5, 1.0), paint.terracotta, seed=30 + ord(v), base_c=P['pot'], alt=P['pot'],
           bands=[(0.06, 0.05, P['band'])])
    swatches(at, rect=(0.5, 0.5, 1.0, 1.0))
    leaves = k.atlas('plant', px=512, masked=True)
    leaves.add('leaf', (0.0, 0.5, 0.5, 1.0), paint.leaf_atlas, seed=50 + ord(v), palette=P['leaf'], n_leaves=60)
    for j in range(2):
        leaves.add('bloom%d' % j, (0.5, 0.5 - j * 0.5, 1.0, 1.0 - j * 0.5), paint.bloom_cluster, seed=60 + j + ord(v),
                   petals=P['petals'][j:] + P['petals'][:j], centre=P['centre'], leaf=P['leaf'][1], heads=6 + j)
    k.material('opaque', at, rough=0.72)
    k.material('foliage', leaves, rough=0.7)
    h, r = 0.3, 0.17
    prof = [(0.0, 0.0), (0.75, 0.0), (0.95, 0.85), (1.12, 0.88), (1.12, 1.0)]
    parts = pot_parts(k, at, at.uv('body', 0.01), at.cell('sw', SW['soil'], 0.1), h, r, prof, wall=0.025,
                      seed=ord(v))
    soil = geo.cyl(k.id + '_soil', r * 1.05, r * 1.0, 0.02, loc=(0, 0, h * 0.86), segs=16, cap=True)
    geo.uv_fill(soil, at.cell('sw', SW['soil']))
    parts.append(soil)
    lobes = [((0.0, 0.0, h + 0.1), 0.16), ((-0.1, -0.02, h + 0.05), 0.11), ((0.1, 0.01, h + 0.07), 0.11),
             ((0.02, -0.04, h + 0.2), 0.1)]
    # leaves: a 2 x 2 grid (rows from the top: shadow, lit)
    parts.append(foliage_cards(k.id + '_leaves', lobes, 34, 0.16, seed=ord(v), grid=2, region=leaves.uv('leaf'),
                               shell=(0.45, 1.0), face_camera=0.55, normal_blend=0.85))
    blooms = [((0.0, -0.05, h + 0.17), 0.13), ((-0.08, -0.06, h + 0.1), 0.09), ((0.09, -0.05, h + 0.12), 0.09)]
    parts.append(foliage_cards(k.id + '_blooms', blooms, 12, 0.15, seed=ord(v) + 1, grid=1,
                               region=leaves.uv('bloom0'), shell=(0.6, 1.0), face_camera=0.7, normal_blend=0.8))
    parts.append(foliage_cards(k.id + '_blooms2', blooms, 8, 0.13, seed=ord(v) + 2, grid=1,
                               region=leaves.uv('bloom1'), shell=(0.6, 1.0), face_camera=0.7, normal_blend=0.8))
    return k.merge(parts)


@asset('cmn_flowerpot_a', category='prop_small', layer='play', sway='tuft', tags=['clay', 'pot', 'plant', 'flower', 'red', 'provisional'])
def flowerpot_a(k):
    return _flowerpot(k, 'a')


@asset('cmn_flowerpot_b', category='prop_small', layer='play', sway='tuft', tags=['clay', 'pot', 'plant', 'flower', 'yellow', 'provisional'])
def flowerpot_b(k):
    return _flowerpot(k, 'b')
