"""Dry-stone walls: chunky bevelled, wonky stone blocks (the cottage-quoin chunkiness STYLE_DECISION
asks to keep everywhere), a row of flat cap stones, moss cards on top.

cmn_stone_wall_a: a 2.4 m straight run.  cmn_stone_wall_b: a 1.5 m tumbledown end piece.
"""
import math

from cozykit import geo, paint
from cozykit.foliage import foliage_cards
from cozykit.registry import asset

STONE_PAL = dict(light='#d8cab4', mid='#b9a892', shade='#8e8088')


def _atlases(k, seed):
    at = k.atlas(px=512)
    at.add('stones', (0.0, 0.0, 1.0, 1.0), paint.rock, seed=seed, strata=False, **STONE_PAL)
    moss = k.atlas('moss', px=256, masked=True)
    moss.add('m', (0, 0, 1, 1), paint.leaf_atlas, seed=seed + 5, palette=paint.LEAF_PALETTES['moss'], n_leaves=70,
             leaf_len=(0.1, 0.16))
    k.material('opaque', at, rough=0.88)
    k.material('foliage', moss, rough=0.8)
    return at, moss


def stone(k, at, name, size, loc, rot_z, seed, height_frac, rng):
    s = geo.box(name, size, loc=loc, rot=(rng.uniform(-0.05, 0.05), rng.uniform(-0.06, 0.06), rot_z),
                bevel=min(size) * 0.3, segs=2)
    geo.wonk(s, min(size) * 0.08, 3.0, seed=seed)
    # a random painted window per stone; low stones sample the darker, dirtier bottom of the painting
    w = 0.34
    u = rng.uniform(0.0, 1.0 - w)
    v = min(max(height_frac * (1.0 - w) + rng.uniform(-0.08, 0.08), 0.0), 1.0 - w)
    geo.uv_box(s, at.sub('stones', (u, v, u + w, v + w)))
    return s


def run(k, at, length, height, depth, seed, end_drop=0.0):
    """Courses of stones from x = -length/2 .. +length/2; end_drop lowers the right end (ruin)."""
    rng = k.rng(seed)
    parts = []
    z = 0.0
    row = 0
    while z < height - 0.08:
        hh = rng.uniform(0.17, 0.25)
        x = -length / 2 - (rng.uniform(0.0, 0.18) if row % 2 else 0.0)
        while x < length / 2 - 0.05:
            w = rng.uniform(0.28, 0.5)
            w = min(w, length / 2 - x)
            cx = x + w / 2
            local_h = height - end_drop * max(0.0, (cx + length / 2) / length) ** 1.5
            if z + hh * 0.5 < local_h and w > 0.12:
                parts.append(stone(k, at, 'st', (w - 0.03, depth * rng.uniform(0.85, 1.0), hh - 0.025),
                                   (cx, rng.uniform(-0.03, 0.03), z + hh / 2), rng.uniform(-0.04, 0.04),
                                   seed * 100 + len(parts), z / max(height, 1e-3), rng))
            x += w
        z += hh
        row += 1
    # cap stones: bigger, flatter, overhanging a little
    x = -length / 2 - 0.04
    caps = []
    while x < length / 2 - 0.05:
        w = min(rng.uniform(0.36, 0.56), length / 2 + 0.05 - x)
        cx = x + w / 2
        local_h = height - end_drop * max(0.0, (cx + length / 2) / length) ** 1.5
        top = min(z, local_h + 0.12)
        if w > 0.15:
            caps.append((cx, top + 0.05))
            parts.append(stone(k, at, 'cap', (w - 0.02, depth * 1.12, 0.1), (cx, 0.0, top + 0.05),
                               rng.uniform(-0.06, 0.06), seed * 200 + len(parts), 1.0, rng))
        x += w
    return parts, caps


def moss(k, moss_at, caps, n, seed, depth):
    lobes = []
    for i, (cx, cz) in enumerate(caps):
        if i % 2 == 0 or i == len(caps) - 1:
            lobes.append(((cx, -depth * 0.15, cz + 0.06), 0.17))
    return foliage_cards(k.id + '_moss', lobes, n, 0.17, seed=seed, region=moss_at.uv('m'), shell=(0.3, 0.8),
                         face_camera=0.35, up_bias=2.0, normal_blend=0.8, rows=(1, 2, 3))


@asset('cmn_stone_wall_a', category='prop_medium', layer='play', tags=['stone', 'wall', 'boundary'])
def stone_wall_a(k):
    at, mo = _atlases(k, 61)
    parts, caps = run(k, at, 2.4, 0.72, 0.42, seed=1)
    parts.append(moss(k, mo, caps, 70, 3, 0.42))
    return k.merge(parts)


@asset('cmn_stone_wall_b', category='prop_medium', layer='play', tags=['stone', 'wall', 'boundary', 'ruin'])
def stone_wall_b(k):
    at, mo = _atlases(k, 62)
    parts, caps = run(k, at, 1.5, 0.78, 0.42, seed=2, end_drop=0.5)
    rng = k.rng(9)
    # a tumbled stone at the low end
    parts.append(stone(k, at, 'fallen', (0.36, 0.3, 0.2), (1.0, -0.12, 0.1), math.radians(28), 977, 0.0, rng))
    parts.append(moss(k, mo, caps[:3], 45, 4, 0.42))
    return k.merge(parts)
