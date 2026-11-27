"""PROVISIONAL storybook content (pipeline proof). cmn_crate_a: a chunky slatted wooden crate (small prop, sits on the path edge, carries cats)."""
import math

from cozykit import geo, paint
from cozykit.registry import asset

from _cmn import SW, swatches


@asset('cmn_crate_a', category='prop_small', layer='play', tags=['wood', 'crate', 'container', 'sit_on', 'provisional'])
def crate_a(k):
    rng = k.rng()
    at = k.atlas(px=512)
    at.add('slats', (0.0, 0.5, 0.5, 1.0), paint.wood, seed=14, planks=4, vertical=False, base_c='#9a6a42',
           light='#c08a58', dark='#5e3e28')
    at.add('frame', (0.5, 0.5, 1.0, 1.0), paint.wood, seed=15, planks=3, base_c='#7a5236', light='#a07048',
           dark='#4e3220')
    at.add('lid', (0.0, 0.0, 0.5, 0.5), paint.wood, seed=16, planks=4, vertical=False, base_c='#a87448',
           light='#c99862', dark='#6a4630', dirt=False, top=1.04, base=0.92)
    swatches(at)
    k.material('opaque', at, rough=0.84)

    W, D, H = 0.74, 0.56, 0.5
    parts = []
    # slatted body: three horizontal slats per side with visible gaps (silhouette + shadow lines)
    n = 3
    sh = H / n
    for i in range(n):
        z = sh * (i + 0.5)
        for side in ('front', 'back', 'left', 'right'):
            if side in ('front', 'back'):
                y = -D / 2 if side == 'front' else D / 2
                s = geo.box('slat', (W - 0.04, 0.05, sh - 0.025), loc=(0, y, z), bevel=0.014, segs=1)
            else:
                x = -W / 2 if side == 'left' else W / 2
                s = geo.box('slat', (0.05, D - 0.04, sh - 0.025), loc=(x, 0, z), bevel=0.014, segs=1)
            geo.wonk(s, 0.006, 3.0, seed=i * 7 + len(side))
            geo.move(s, rot=(0, rng.uniform(-0.012, 0.012), 0), pivot=(0, 0, z))
            band = (i + len(side)) % 4            # one painted plank per slat: no stripes
            geo.uv_box(s, at.sub('slats', (0.02, band / 4 + 0.03, 0.98, (band + 1) / 4 - 0.03)), keep_aspect=False)
            parts.append(s)
    # inner core so the gaps read dark, not see-through
    core = geo.box('core', (W - 0.09, D - 0.09, H - 0.03), loc=(0, 0, H / 2), bevel=0.0)
    geo.uv_fill(core, at.cell('sw', SW['ink']))
    parts.append(core)
    # corner posts
    for sx in (-1, 1):
        for sy in (-1, 1):
            p = geo.box('post', (0.075, 0.075, H + 0.03), loc=(sx * (W / 2 - 0.005), sy * (D / 2 - 0.005), (H + 0.03) / 2),
                        bevel=0.02, segs=1)
            geo.wonk(p, 0.004, 4, seed=sx * 3 + sy)
            geo.uv_box(p, at.sub('frame', (0, 0, 0.3, 1)), keep_aspect=False)
            parts.append(p)
    # diagonal braces on front and back (the toy read)
    diag = math.atan2(H - 0.06, W - 0.1)
    for sy in (-1, 1):
        b = geo.box('brace', (math.hypot(W - 0.1, H - 0.06), 0.035, 0.075), loc=(0, sy * (D / 2 + 0.03), H / 2),
                    rot=(0, -diag * sy, 0), bevel=0.012, segs=1)
        geo.uv_box(b, at.sub('frame', (0.3, 0.2, 1, 0.6)), keep_aspect=False)
        parts.append(b)
    # lid: two loose boards, one slightly askew
    for i, (dx, rz) in enumerate(((-0.17, 0.02), (0.18, -0.05))):
        lid = geo.box('lid', (0.36, D + 0.04, 0.04), loc=(dx, 0, H + 0.035), rot=(0, 0, rz), bevel=0.012, segs=1)
        geo.wonk(lid, 0.004, 3, seed=40 + i)
        geo.uv_box(lid, at.sub('lid', (i * 0.5, 0, i * 0.5 + 0.5, 1)), keep_aspect=False)
        parts.append(lid)
    # iron nail heads on the front braces' ends
    for sx in (-1, 1):
        for zz in (0.06, H - 0.04):
            nl = geo.box('nail', (0.024, 0.012, 0.024), loc=(sx * (W / 2 - 0.06), -D / 2 - 0.05, zz), bevel=0)
            geo.uv_fill(nl, at.cell('sw', SW['iron']))
            parts.append(nl)
    return k.merge(parts)
