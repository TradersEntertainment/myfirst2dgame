"""PROVISIONAL storybook content (pipeline proof). cmn_lantern_post_a: a leaning wooden post on a stone block with a hanging brass lantern.

Slots: opaque (wood, stone), opaque_metal (brass frame, metallic factor), emit_lamp (the glass:
painted glow used as base colour and emission). All three share ONE 512 atlas image.
The light socket sits just in front of the lantern glass: warm, 20 cd, radius 8 m. Flames
remember the hour they were lit, so the emissive slot and the socket must be exact.
"""
import math

from cozykit import geo, paint
from cozykit.registry import asset

from _cmn import SW, swatches

LAMP_COLOR = '#ffc070'


@asset('cmn_lantern_post_a', category='prop_medium', layer='play', tags=['light', 'lantern', 'flame', 'wood', 'provisional'])
def lantern_post_a(k):
    at = k.atlas(px=512)
    at.add('post', (0.0, 0.5, 0.5, 1.0), paint.wood, seed=34, planks=3, base_c='#6e4a30', light='#946640',
           dark='#46301e')
    at.add('stone', (0.0, 0.0, 0.5, 0.5), paint.stone_wall, seed=35, rows=4, light='#d6c6ae', mid='#b8a68e',
           dark='#8a7a6e', mortar='#8f8074')
    at.add('glow', (0.5, 0.5, 0.75, 0.75), paint.glow_panel, seed=36, inner='#fff2cc', outer='#ffb257',
           frame='#a9782a', panes=(1, 2), bar=0.07)
    swatches(at, rect=(0.75, 0.75, 1.0, 1.0))
    k.material('opaque', at, rough=0.82)
    k.material('opaque_metal', at, rough=0.38, metal=0.85)
    k.material('emit_lamp', at, rough=0.3, emit=8.0)

    h = 2.3
    parts = []
    base = geo.box('base', (0.46, 0.46, 0.32), loc=(0, 0, 0.16), bevel=0.06, segs=2)
    geo.wonk(base, 0.02, 2.0, seed=2)
    geo.uv_box(base, at.uv('stone', 0.02))
    parts.append(base)
    post = geo.box('post', (0.19, 0.19, h), loc=(0, 0, 0.3 + h / 2), bevel=0.035, segs=1)
    geo.wonk(post, 0.012, 0.9, seed=3, lean=(0.012, 0.0))
    geo.uv_box(post, at.sub('post', (0.0, 0.0, 0.34, 1.0)), keep_aspect=False)
    parts.append(post)
    top = h + 0.3
    fin = geo.lathe('finial', [(0.0, 0.0), (0.12, 0.0), (0.12, 0.05), (0.07, 0.09), (0.1, 0.16), (0.0, 0.22)],
                    segs=10, loc=(0.03, 0, top))
    geo.uv_box(fin, at.cell('sw', SW['wood_dark']))
    parts.append(fin)
    arm = geo.box('arm', (0.78, 0.12, 0.12), loc=(0.36, 0, top - 0.12), bevel=0.03, segs=1)
    geo.wonk(arm, 0.008, 2.0, seed=4, sag=0.02)
    geo.uv_box(arm, at.sub('post', (0.34, 0.1, 0.67, 0.9)), keep_aspect=False)
    parts.append(arm)
    brace = geo.box('brace', (0.52, 0.08, 0.08), loc=(0.2, 0, top - 0.36), rot=(0, math.radians(-42), 0), bevel=0.02,
                    segs=1)
    geo.uv_box(brace, at.sub('post', (0.67, 0.1, 1.0, 0.9)), keep_aspect=False)
    parts.append(brace)
    # the lantern
    lx, lz = 0.62, top - 0.52          # glass centre
    m = 'opaque_metal'
    hook = geo.torus('hook', 0.045, 0.012, loc=(lx, 0, top - 0.2), rot=(math.pi / 2, 0, 0), seg=12, rseg=5, slot=m)
    geo.uv_fill(hook, at.cell('sw', SW['brass']))
    ring = geo.torus('ring', 0.03, 0.01, loc=(lx, 0, lz + 0.3), rot=(math.pi / 2, 0, 0), seg=10, rseg=5, slot=m)
    geo.uv_fill(ring, at.cell('sw', SW['brass']))
    cap = geo.lathe('cap', [(0.0, 0.0), (0.17, 0.0), (0.17, 0.025), (0.12, 0.07), (0.05, 0.13), (0.04, 0.16),
                            (0.0, 0.17)], segs=6, loc=(lx, 0, lz + 0.15), slot=m)
    geo.uv_fill(cap, at.cell('sw', SW['brass']))
    tray = geo.lathe('tray', [(0.0, 0.0), (0.07, 0.0), (0.13, 0.04), (0.14, 0.06), (0.0, 0.065)], segs=6,
                     loc=(lx, 0, lz - 0.2), slot=m)
    geo.uv_fill(tray, at.cell('sw', SW['brass']))
    glass = geo.cyl('glass', 0.115, 0.125, 0.3, loc=(lx, 0, lz - 0.0), segs=6, slot='emit_lamp')
    geo.move(glass, rot=(0, 0, math.pi / 6), pivot=(lx, 0, lz))
    geo.uv_cyl(glass, at.uv('glow', 0.03))
    parts += [hook, ring, cap, tray, glass]
    for i in range(6):
        a = i * math.pi / 3
        bar = geo.box('bar', (0.024, 0.024, 0.34), loc=(lx + math.cos(a) * 0.128, math.sin(a) * 0.128, lz), bevel=0.006,
                      segs=1, slot=m)
        geo.uv_fill(bar, at.cell('sw', SW['brass']))
        parts.append(bar)
    # the socket sits just in front of the glass, outside the mesh: a light inside an opaque emitter
    # is shadowed by it (in Cycles and in Unreal when the lamp mesh casts shadows)
    k.light((lx, -0.17, lz - 0.02), color=LAMP_COLOR, cd=20, radius=8)
    k.socket('hang', (lx, 0.0, top - 0.2))
    return k.merge(parts)
