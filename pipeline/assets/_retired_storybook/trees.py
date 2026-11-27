"""Kapadokya trees: kap_tree_hero_a (a 6 m shade tree, the B-prototype hero ported) and
kap_tree_small_a (a 3.4 m apricot with fruit).

Colour script I (docs/chapters/I_kapadokya.md): shadows lean lavender-teal (secondary #8F86B8,
shadow plum #4A3A5E), lit leaves warm toward pale gold (#FFE2A8). Canopies are cards over lobes
(cozykit.foliage) with tint rows chosen mostly by depth, so the dawn sun from screen-right still
lights the right side of the crown.
"""
import math

import numpy as np
from mathutils import Vector

from cozykit import geo, paint
from cozykit.foliage import foliage_cards
from cozykit.registry import asset

KAP_LEAVES = paint.LEAF_PALETTES['kap_tree']


def _branch(p0, p1, r0, r1, bend, steps=5):
    pts, rad = [], []
    p0, p1, side = Vector(p0), Vector(p1), Vector(bend)
    for i in range(steps + 1):
        t = i / steps
        pts.append(p0.lerp(p1, t) + side * math.sin(t * math.pi))
        rad.append(r0 + (r1 - r0) * t ** 0.8)
    return pts, rad


def wood(k, rng, lobes, s, bark_region, trunk_h, lean, seed, trunk_r=0.32, roots=5):
    th = trunk_h * s
    tp = [Vector((0.06 * math.sin(i * 0.9 + seed) + lean * th * i / 8, 0.04 * math.cos(i * 1.3), th * i / 8))
          for i in range(9)]
    tr = [trunk_r * s * (1 - 0.5 * (i / 8)) ** 1.2 for i in range(9)]
    tr[0] *= 1.25
    parts = [geo.tube('trunk', tp, tr, sides=10, region=bark_region, cap_end=True)]
    for kk in range(roots):
        a = kk * 2 * math.pi / roots + rng.uniform(-0.3, 0.3)
        d = Vector((math.cos(a), math.sin(a), 0))
        pts = [Vector((0, 0, 0.45 * s)) + d * 0.1 * s, d * 0.35 * s + Vector((0, 0, 0.12 * s)),
               d * 0.62 * s + Vector((0, 0, -0.04))]
        parts.append(geo.tube('root', pts, [0.13 * s, 0.08 * s, 0.03 * s], sides=6, region=bark_region))
    for i, (c, r) in enumerate(lobes):
        start = tp[rng.randint(5, 8)]
        end = start.lerp(c, 0.85)
        bend = Vector((rng.uniform(-0.2, 0.2), rng.uniform(-0.15, 0.15), rng.uniform(0.0, 0.25)))
        pts, rad = _branch(start, end, 0.11 * s * (0.6 + 0.4 * r / 1.5), 0.025 * s, bend)
        parts.append(geo.tube('br', pts, rad, sides=6, region=bark_region))
        mid = pts[3]
        tw_end = mid + (c - mid).normalized() * r * 0.6 + Vector((rng.uniform(-.4, .4), rng.uniform(-.3, .3),
                                                                  rng.uniform(0, .4)))
        p2, r2 = _branch(mid, tw_end, 0.04 * s, 0.012 * s, Vector((0, 0, 0.1)), steps=3)
        parts.append(geo.tube('tw', p2, r2, sides=5, region=bark_region))
    return parts


@asset('kap_tree_hero_a', category='tree', layer='close', sway='canopy', tags=['tree', 'shade', 'hero', 'kapadokya'])
def tree_hero_a(k):
    rng = k.rng()
    bark = k.atlas('bark', px=512)
    bark.add('b', (0, 0, 1, 1), paint.bark, seed=105, base_c='#6a5048', light='#9a7e6c', dark='#3e2e34',
             moss='#7a8a52', moss_amt=0.6)
    leaves = k.atlas('leaves', px=512, masked=True)
    leaves.add('l', (0, 0, 1, 1), paint.leaf_atlas, seed=114, palette=KAP_LEAVES, n_leaves=80)
    k.material('opaque', bark, rough=0.88)
    k.material('foliage', leaves, rough=0.72)
    s = 1.0
    lobes = [((0.0, 0.1, 4.05), 1.35), ((-1.35, 0.15, 3.45), 0.95), ((1.35, -0.1, 3.6), 1.05),
             ((0.4, 0.25, 5.05), 0.95), ((-0.75, -0.3, 4.85), 0.8), ((1.05, 0.35, 4.75), 0.72),
             ((1.95, -0.2, 2.85), 0.55), ((-2.05, 0.0, 2.95), 0.5), ((0.05, -0.75, 3.15), 0.7),
             ((-0.25, 0.2, 5.65), 0.5), ((2.1, 0.1, 3.9), 0.45), ((-1.85, -0.25, 4.15), 0.5)]
    lobes = [(Vector(c), r) for c, r in lobes]
    parts = wood(k, rng, lobes, s, bark.uv('b'), 2.4, 0.0, 3)
    parts.append(foliage_cards(k.id + '_leaves', lobes, 1150, 0.8, seed=3, region=leaves.uv('l'), normal_blend=0.88,
                               face_camera=0.45))
    return k.merge(parts, sink=0.04)


def apricot_atlas(size=1024, seed=124):
    """Leaf atlas whose two lit rows carry a few ripe apricots."""
    img = paint.leaf_atlas(size=size, seed=seed, palette=KAP_LEAVES, n_leaves=72)
    rng = np.random.default_rng(seed + 1)
    cell = size // 4
    alpha = img[..., 3].copy()
    rgb = img[..., :3].copy()
    for row in (1, 2, 3):
        for col in range(4):
            for _ in range(int(rng.integers(1, 4))):
                cx = col * cell + cell * rng.uniform(0.3, 0.7)
                cy = row * cell + cell * rng.uniform(0.3, 0.7)
                r = cell * rng.uniform(0.07, 0.09)
                tone = paint.hexc('#e8903a') if row < 3 else paint.hexc('#f0a848')
                paint.stroke(rgb, cx, cy, 0.0, r * 2, r * 1.9, tone, 1.0, soft=0.12, alpha_img=alpha)
                paint.stroke(rgb, cx - r * 0.3, cy - r * 0.35, 0.5, r * 0.9, r * 0.6, np.clip(tone * 1.2, 0, 1), 0.7,
                             soft=0.3)
                paint.stroke(rgb, cx + r * 0.35, cy + r * 0.3, 0.5, r * 1.0, r * 0.7, paint.hexc('#c0502e'), 0.5,
                             soft=0.4)
    alpha = (alpha > 0.5).astype(np.float32)
    return np.concatenate([paint.bleed(rgb, alpha), alpha[..., None]], -1)


@asset('kap_tree_small_a', category='tree', layer='play', sway='canopy', tags=['tree', 'apricot', 'fruit', 'kapadokya'])
def tree_small_a(k):
    rng = k.rng()
    bark = k.atlas('bark', px=256)
    bark.add('b', (0, 0, 1, 1), paint.bark, seed=125, base_c='#6e5248', light='#a08470', dark='#42323a',
             moss='#8a8a5a', moss_amt=0.35)
    leaves = k.atlas('leaves', px=512, masked=True)
    leaves.add_array('l', (0, 0, 1, 1), apricot_atlas, key='apricot_atlas', seed=124)
    k.material('opaque', bark, rough=0.88)
    k.material('foliage', leaves, rough=0.72)
    s = 0.58
    lobes = [((0.0, 0.0, 3.9), 1.25), ((-1.15, 0.1, 3.4), 0.85), ((1.2, -0.05, 3.5), 0.9), ((0.35, 0.2, 4.7), 0.8),
             ((-0.6, -0.35, 4.5), 0.65), ((0.9, 0.3, 4.4), 0.6), ((-1.7, 0.0, 3.0), 0.45), ((1.75, -0.1, 3.0), 0.45)]
    lobes = [(Vector(c) * s + Vector((0, 0, 0.35)), r * s) for c, r in lobes]
    parts = wood(k, rng, lobes, s, bark.uv('b'), 2.7, 0.05, 11, trunk_r=0.36, roots=4)
    parts.append(foliage_cards(k.id + '_leaves', lobes, 520, 0.5, seed=13, region=leaves.uv('l'), normal_blend=0.88,
                               face_camera=0.45))
    return k.merge(parts, sink=0.03)
