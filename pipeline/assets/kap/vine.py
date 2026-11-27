"""PROVISIONAL storybook content (pipeline proof; the storybook look was retired on 2026-11-27).
kap_vine_a: a climbing grapevine that grows up a wall and along the eaves.

Origin: on the ground at the root, with the wall plane at y = 0 (Blender) / z = 0 (S); the
leaves sit in front of it (toward the camera). Place it against a front wall. (It was split out of kap_cottage_a, now retired to
pipeline/assets/_retired_storybook/, so the vine can sway on its own.)
"""
from mathutils import Vector

from cozykit import geo, paint
from cozykit.foliage import foliage_cards
from cozykit.registry import asset


@asset('kap_vine_a', category='shrub', layer='close', sway='canopy', tags=['vine', 'grape', 'climber', 'kapadokya', 'provisional'])
def vine_a(k):
    rng = k.rng()
    stem_at = k.atlas('stem', px=128)
    stem_at.add('b', (0, 0, 1, 1), paint.bark, seed=141, base_c='#6a4e3e', light='#8e6e58', dark='#3e2c26',
                moss_amt=0.2)
    leaves = k.atlas('leaves', px=512, masked=True)
    leaves.add('l', (0, 0, 1, 1), paint.leaf_atlas, seed=142, palette=paint.LEAF_PALETTES['vine'], n_leaves=70,
               leaf_len=(0.15, 0.24))
    k.material('opaque', stem_at, rough=0.9)
    k.material('foliage', leaves, rough=0.72)
    lobes = []
    x, z = 0.0, 0.25
    for i in range(9):
        lobes.append(((x, -0.12, z), 0.27 + 0.06 * ((i * 7) % 3) / 2))
        x += rng.uniform(-0.12, 0.2)
        z += 0.29
    top = z - 0.2
    for i in range(5):
        lobes.append(((x + 0.15 + i * 0.36, -0.12, top + rng.uniform(-0.12, 0.06)), 0.24))
    stem_pts = [Vector((0.0, -0.05, -0.02))] + [Vector((c[0], -0.05, c[2])) for c, _ in lobes[:9]] + \
        [Vector((c[0], -0.05, c[2] - 0.05)) for c, _ in lobes[9:]]
    stem = geo.tube('stem', stem_pts, [0.045] + [0.04 - 0.002 * i for i in range(len(stem_pts) - 1)], sides=5,
                    region=stem_at.uv('b'))
    cards = foliage_cards(k.id + '_leaves', lobes, 190, 0.3, seed=5, region=leaves.uv('l'), normal_blend=0.75,
                          face_camera=0.75, shell=(0.2, 1.0))
    return k.merge([stem, cards], sink=0.0)
