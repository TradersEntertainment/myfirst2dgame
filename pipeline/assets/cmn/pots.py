"""PROVISIONAL storybook content (pipeline proof): cmn_flowerpot_a, a planted clay pot. The pot is
lathed with a lip and an inner wall (no see-through hole); the plant is card foliage (opaque +
foliage slots)."""
from cozykit import geo, paint
from cozykit.foliage import foliage_cards
from cozykit.registry import asset

from _cmn import SW, swatches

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


PLANTS = {
    'a': dict(petals=('#d0473a', '#e0604a', '#c23a34'), centre='#f2c14e', pot='#c26a40', band='#efe2c4',
              leaf=[('#2b4a3a', '#3e6544'), ('#4a7a3a', '#7aa245')]),      # red geraniums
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
