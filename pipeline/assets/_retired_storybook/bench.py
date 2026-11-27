"""cmn_bench_a: a chunky two-seat garden bench with a sagging seat, back slats and a cushion."""
import math

from cozykit import geo, paint
from cozykit.registry import asset

from _cmn import SW, swatches


@asset('cmn_bench_a', category='prop_medium', layer='play', tags=['wood', 'bench', 'seat'])
def bench_a(k):
    rng = k.rng()
    at = k.atlas(px=512)
    at.add('planks', (0.0, 0.5, 0.5, 1.0), paint.wood, seed=24, planks=4, vertical=False, base_c='#9a6a42',
           light='#c08a58', dark='#5e3e28', dirt=False, top=1.05, base=0.9)
    at.add('legs', (0.5, 0.5, 1.0, 1.0), paint.wood, seed=25, planks=3, base_c='#6e4a30', light='#946640',
           dark='#46301e')
    at.add('cushion', (0.0, 0.0, 0.5, 0.5), paint.plaster, seed=26, base_c='#b84a3a', shade='#9a3a2e', top=1.08,
           base=0.85)
    swatches(at)
    k.material('opaque', at, rough=0.82)

    L, D = 1.5, 0.44
    parts = []
    # seat: three planks with a gentle sag in the middle
    for i in range(3):
        y = -D / 2 + 0.075 + i * 0.145
        p = geo.box('seat', (L, 0.13, 0.06), loc=(0, y, 0.46), bevel=0.02, segs=1)
        geo.wonk(p, 0.006, 2.0, seed=i, sag=0.018)
        geo.uv_box(p, at.sub('planks', (0.02, i / 4 + 0.03, 0.98, (i + 1) / 4 - 0.03)), keep_aspect=False)
        parts.append(p)
    # back: two wide slats on posts, leaning back
    tilt = math.radians(-12)
    for i, z in enumerate((0.7, 0.88)):
        p = geo.box('back', (L - 0.06, 0.05, 0.12), loc=(0, D / 2 - 0.02, z), bevel=0.02, segs=1)
        geo.move(p, rot=(tilt, 0, 0), pivot=(0, D / 2, 0.48))
        geo.wonk(p, 0.005, 2.0, seed=10 + i, sag=0.01)
        geo.uv_box(p, at.sub('planks', (0.02, 0.78, 0.98, 0.97)), keep_aspect=False)
        parts.append(p)
    # legs, back posts, side rails
    for sx in (-1, 1):
        x = sx * (L / 2 - 0.14)
        for sy in (-1, 1):
            leg = geo.box('leg', (0.09, 0.09, 0.44), loc=(x, sy * (D / 2 - 0.07), 0.22), bevel=0.025, segs=1)
            geo.wonk(leg, 0.006, 3, seed=int(sx * 3 + sy), lean=(sx * 0.02, 0))
            geo.uv_box(leg, at.sub('legs', (0, 0, 0.33, 1)), keep_aspect=False)
            parts.append(leg)
        post = geo.box('post', (0.08, 0.07, 0.56), loc=(x, D / 2 - 0.05, 0.74), bevel=0.02, segs=1)
        geo.move(post, rot=(tilt, 0, 0), pivot=(x, D / 2 - 0.05, 0.46))
        geo.uv_box(post, at.sub('legs', (0.33, 0, 0.66, 1)), keep_aspect=False)
        parts.append(post)
        rail = geo.box('rail', (0.06, D - 0.04, 0.06), loc=(x, 0, 0.14), bevel=0.015, segs=1)
        geo.uv_box(rail, at.sub('legs', (0.66, 0.2, 1, 0.6)), keep_aspect=False)
        parts.append(rail)
        arm = geo.box('arm', (0.09, D + 0.06, 0.05), loc=(sx * (L / 2 - 0.06), 0.0, 0.66), bevel=0.02, segs=1)
        geo.wonk(arm, 0.004, 3, seed=20 + sx)
        geo.uv_box(arm, at.sub('planks', (0.1, 0.52, 0.5, 0.72)), keep_aspect=False)
        parts.append(arm)
        for sy in (-1, 1):
            spindle = geo.cyl('spindle', 0.025, 0.022, 0.18, loc=(sx * (L / 2 - 0.06), sy * (D / 2 - 0.05), 0.57), segs=6)
            geo.uv_fill(spindle, at.cell('sw', SW['wood_dark']))
            parts.append(spindle)
    # a plump cushion on the left seat, slightly askew
    cu = geo.box('cushion', (0.52, 0.36, 0.09), loc=(-0.33, -0.01, 0.535), rot=(0, 0, math.radians(rng.uniform(4, 7))),
                 bevel=0.04, segs=2)
    geo.wonk(cu, 0.012, 4.0, seed=31)
    geo.uv_box(cu, at.uv('cushion', 0.05))
    parts.append(cu)
    return k.merge(parts)
