"""Card bushes with a woody base (so they sit on the ground instead of hovering).

cmn_bush_a: a round green bush, 0.9 m.  cmn_bush_b: a wide flowering bush, 1.4 m, cream blossoms.
"""
import math

from cozykit import geo, paint
from cozykit.foliage import foliage_cards
from cozykit.registry import asset


def twigs(k, at_region, rng, n, spread, height):
    parts = []
    for i in range(n):
        a = (i + 0.5) / n * 2 * math.pi + rng.uniform(-0.3, 0.3)
        d = (math.cos(a), math.sin(a) * 0.6)
        pts = [(d[0] * 0.03, d[1] * 0.03, -0.02), (d[0] * spread * 0.35, d[1] * spread * 0.3, height * 0.35),
               (d[0] * spread * 0.6, d[1] * spread * 0.45, height * 0.7)]
        parts.append(geo.tube('twig', pts, [0.035, 0.022, 0.01], sides=5, region=at_region))
    return parts


@asset('cmn_bush_a', category='shrub', layer='play', sway='canopy', tags=['bush', 'foliage', 'green'])
def bush_a(k):
    rng = k.rng()
    wood = k.atlas(px=256)
    wood.add('bark', (0, 0, 1, 1), paint.bark, seed=71, moss_amt=0.4)
    leaves = k.atlas('leaves', px=512, masked=True)
    leaves.add('l', (0, 0, 1, 1), paint.leaf_atlas, seed=72, palette=paint.LEAF_PALETTES['bush'], n_leaves=80)
    k.material('opaque', wood, rough=0.9)
    k.material('foliage', leaves, rough=0.72)
    R = 0.46
    lobes = [((0.0, 0.0, R * 0.95), R)]
    for i in range(4):
        a = i * math.pi / 2 + rng.uniform(-0.4, 0.4)
        lobes.append(((math.cos(a) * R * 0.55, math.sin(a) * R * 0.32, R * rng.uniform(0.62, 0.95)), R * rng.uniform(0.55, 0.7)))
    lobes.append(((0.05, -0.05, R * 1.55), R * 0.5))
    parts = twigs(k, wood.uv('bark'), rng, 5, R * 1.2, R * 1.1)
    parts.append(foliage_cards(k.id + '_leaves', lobes, 300, 0.3, seed=7, region=leaves.uv('l'), shell=(0.5, 1.0),
                               face_camera=0.42, normal_blend=0.86))
    return k.merge(parts, sink=0.02)


@asset('cmn_bush_b', category='shrub', layer='play', sway='canopy', tags=['bush', 'foliage', 'flowering'])
def bush_b(k):
    rng = k.rng()
    wood = k.atlas(px=256)
    wood.add('bark', (0, 0, 1, 1), paint.bark, seed=81, moss_amt=0.3, base_c='#5e4a3e')
    pal = [('#2c4a44', '#3e6150'), ('#3f6a46', '#5c8a46'), ('#6e9644', '#a2b65a')]
    leaves = k.atlas('leaves', px=512, masked=True)
    leaves.add('l', (0.0, 0.25, 0.75, 1.0), paint.leaf_atlas, seed=82, palette=pal, n_leaves=80)
    for j in range(3):
        leaves.add('b%d' % j, (0.75, 0.75 - j * 0.25, 1.0, 1.0 - j * 0.25), paint.bloom_cluster, seed=83 + j,
                   petals=('#f6eedb', '#f3dfe0', '#efe6cf'), centre='#f2c14e', leaf=('#3f6a46', '#6e9644'),
                   heads=8, head_r=0.07)
    k.material('opaque', wood, rough=0.9)
    k.material('foliage', leaves, rough=0.72)
    lobes = [((-0.35, 0.0, 0.42), 0.42), ((0.32, 0.05, 0.4), 0.42), ((0.0, -0.05, 0.58), 0.45),
             ((-0.62, -0.05, 0.3), 0.28), ((0.62, 0.0, 0.3), 0.3), ((0.1, 0.0, 0.85), 0.28)]
    parts = twigs(k, wood.uv('bark'), rng, 6, 0.9, 0.6)
    parts.append(foliage_cards(k.id + '_leaves', lobes, 340, 0.3, seed=8, grid=3, region=leaves.uv('l'),
                               shell=(0.5, 1.0), face_camera=0.42, normal_blend=0.86))
    for j in range(3):
        parts.append(foliage_cards(k.id + '_bloom%d' % j, lobes, 14, 0.24, seed=20 + j, grid=1,
                                   region=leaves.uv('b%d' % j), shell=(0.85, 1.05), face_camera=0.6,
                                   normal_blend=0.85, up_bias=0.8))
    return k.merge(parts, sink=0.02)
