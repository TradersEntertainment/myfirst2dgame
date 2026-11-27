"""The neighbour's two sedir windows (the same kit, two hours) - KF1.

Origin (custom) = the opening's centre at the sill top on the wall face (scene: pool window
(104.45, 2.75, 1.10), shuttered window (107.6, 2.75, 1.10)). Opening 0.80 x 1.00 m in a 0.20 m
timber-frame wall; sedir windows sit 0.40 above the floor (ART_DIRECTION 2.3).

sat_sedir_window_open (18:47, in the lantern's pool): a grey timber frame with old sage paint, two
casements opened inward, six panes each (glass slot), a lace half-curtain gathered to the left on
its rod, and the room behind: plank floor 0.40 below the sill, floor cushions (minder) along the
window wall, a faded kilim, the dark back wall with a shelf and a framed photograph, a ceiling of
boards. Lit only by what comes in (the lantern below throws its light up on to the ceiling).
sat_sedir_window_shut (05:17): the frame and two closed plank shutters in faded sage, worn to the
grey wood at the edges and round the iron hook, strap hinges.
"""
import math

import numpy as np

from cozykit import geo, glass, surface
from cozykit.registry import asset

from _sat import slab, uv_project

W, H, D = 0.80, 1.00, 0.20


def _wood_atlas(k, paint_left=0.55):
    at = surface.MapAtlas(k.id + '_wood', px=1024)
    m = at.region('wood', (0, 0.5, 1, 1), 0, 0, 1.2, 0.6, seed=501)
    surface.timber(m, plank_w=0.1, vertical=False, colors=('#7B766C', '#6E695F', '#4E4A44'), paint='#6C7563',
                   paint_left=paint_left, salt=1)
    sage = surface.smooth(m.noise(0.08, 4, salt=2), -0.2, 0.3)
    surface.mark(m, sage, '#6C7563', 0.75, rough=0.78)
    i = at.region('iron', (0, 0.25, 0.5, 0.5), 0, 0, 0.3, 0.15, seed=502)
    surface.metal(i, 'iron', tarnish=0.6)
    surface.rust(i, surface.smooth(i.noise(0.02, 3, salt=1), 0.1, 0.6))
    v = at.region('wood_v', (0.5, 0.0, 1.0, 0.5), 0, 0, 0.6, 1.2, seed=503)
    surface.timber(v, plank_w=0.13, vertical=True, colors=('#7B766C', '#6E695F', '#4E4A44'), paint='#6C7563',
                   paint_left=paint_left, salt=3)
    sage = surface.smooth(v.noise(0.1, 4, salt=4), -0.35, 0.25) * surface.smooth(np.minimum(v.X, 0.6 - v.X), 0.0, 0.06)
    surface.mark(v, sage, '#6C7563', 0.8, rough=0.78)
    return at


@asset('sat_sedir_window_open', category='prop_medium', layer='play', origin='custom', tags=['window', 'timber', 'lace',
       'room', 'kf1', 'hour'], profile='cinematic', notes='18:47 state. origin = opening centre at the sill top on the wall face.')
def window_open(k):
    at = _wood_atlas(k, 0.5)
    fw = at.files()
    R = surface.MapAtlas(k.id + '_room', px=1024)
    p = R.region('plaster', (0, 0.5, 0.5, 1.0), 0, 0, 3.0, 3.0, seed=511)
    surface.lime_wash(p, colors=('#BDB5A4', '#B2AA98', '#ADB0AA'), cover=0.95, salt=1, stone_show=0.0)
    surface.mark(p, surface.smooth(p.Y - 2.2, 0, 0.6), '#7E776C', 0.5)
    fl = R.region('floor', (0.5, 0.5, 1.0, 1.0), 0, 0, 3.0, 3.0, seed=512)
    surface.timber(fl, plank_w=0.18, vertical=True, colors=('#5E5850', '#54504A', '#3E3A36'), paint='#5E5850',
                   paint_left=0.0, salt=2)
    kl = R.region('kilim', (0, 0, 0.5, 0.5), 0, 0, 1.2, 1.2, seed=513)
    n = kl.noise(0.02, 3, salt=1)
    band = (np.floor(kl.Y / 0.15) % 3).astype(np.float32)
    diamond = (np.abs(((kl.X / 0.3) % 1) - 0.5) + np.abs(((kl.Y / 0.3) % 1) - 0.5) < 0.22).astype(np.float32)
    kl.col = surface.lerp(surface.hexc('#A77A6F'), surface.hexc('#CFC4AE'), band / 2)
    kl.col = surface.lerp(kl.col, surface.hexc('#44506A'), diamond * 0.8)
    kl.col *= (0.88 + 0.12 * n)[..., None]
    surface.mark(kl, surface.smooth(kl.noise(0.2, 3, salt=2), 0.2, 0.7), '#8C8371', 0.5)
    kl.rough[:] = 0.95
    cu = R.region('cushion', (0.5, 0.0, 1.0, 0.5), 0, 0, 1.0, 1.0, seed=514)
    n = cu.noise(0.05, 3, salt=1)
    stripe = (np.abs(np.sin(cu.X * 40)) > 0.8).astype(np.float32)
    cu.col = surface.lerp(surface.hexc('#8C8371'), surface.hexc('#5B4A3C'), stripe * 0.6)
    cu.col *= (0.9 + 0.1 * n)[..., None]
    cu.rough[:] = 0.95
    ph = R.region('photo', (0.0, 0.0, 0.1, 0.1), 0, 0, 0.3, 0.3, seed=515)
    pn = ph.noise(0.04, 3, salt=1)
    ph.col = surface.lerp(surface.hexc('#4A4540'), surface.hexc('#8E8576'), surface.smooth(pn, -0.3, 0.6))
    surface.mark(ph, 1 - surface.rect_mask(ph, 0.03, 0.27, 0.03, 0.27, 0.002), '#3A3028', 1.0)
    fr_ = R.files()
    lace = k.atlas('lace', px=512, masked=True)
    lace.add_array('lace', (0, 0, 1, 1), _lace, 'lacev1', seed=1)
    k.material('opaque', fw['base'], normal=fw['normal'], orm=fw['orm'])
    k.material('opaque_room', fr_['base'], normal=fr_['normal'], orm=fr_['orm'])
    glass.declare(k, 'glass', color=(0.722, 0.787, 0.738), rough=0.08)
    k.material('foliage_lace', lace, rough=0.9)
    parts = []
    hw = W / 2
    # frame in the reveal (y 0.06..0.12)
    for (x0, x1, z0, z1) in ((-hw, -hw + 0.05, 0, H), (hw - 0.05, hw, 0, H), (-hw, hw, H - 0.05, H), (-hw, hw, 0, 0.04)):
        b = slab('frame', x0, x1, 0.06, 0.12, z0, z1, bevel=0.004)
        geo.wonk(b, 0.002, 4.0, seed=int(x0 * 100))
        uv_project(b, at, 'wood')
        parts.append(b)
    # casements opened inward ~70 degrees, hinged on the frame's inner edges
    leaf_w, leaf_h = hw - 0.05, H - 0.09
    for side in (-1, 1):
        hx = side * (hw - 0.05)
        ang = side * math.radians(-72)
        leaf = []
        for (x0, x1, z0, z1) in ((0, 0.04, 0, leaf_h), (leaf_w - 0.04, leaf_w, 0, leaf_h), (0, leaf_w, 0, 0.045),
                                 (0, leaf_w, leaf_h - 0.04, leaf_h), (0, leaf_w, leaf_h * 0.34, leaf_h * 0.34 + 0.02),
                                 (0, leaf_w, leaf_h * 0.67, leaf_h * 0.67 + 0.02), (leaf_w / 2 - 0.01, leaf_w / 2 + 0.01, 0, leaf_h)):
            b = slab('casement', x0, x1, -0.02, 0.015, z0, z1, bevel=0.003)
            uv_project(b, at, 'wood_v')
            leaf.append(b)
        g = slab('pane', 0.02, leaf_w - 0.02, -0.004, 0.0, 0.02, leaf_h - 0.02, slot='glass')
        geo.uv_fill(g, at.rect('iron', 0.4))
        leaf.append(g)
        for o in leaf:
            if side > 0:
                geo.move(o, scale=(-1, 1, 1))
            geo.move(o, rot=(0, 0, ang))
            geo.move(o, loc=(hx, 0.14, 0.045))
            parts.append(o)
    # lace half-curtain on a rod, gathered to the left
    rod = geo.cyl('rod', 0.006, 0.006, W - 0.06, loc=(0, 0.17, 0.52), segs=6, rot=(0, math.pi / 2, 0))
    uv_project(rod, at, 'iron')
    parts.append(rod)
    verts, faces, uvs = [], [], []
    nx, nz = 10, 4
    for j in range(nz + 1):
        for i in range(nx + 1):
            t = i / nx
            x = -hw + 0.04 + t * 0.2
            y = 0.175 + 0.025 * math.sin(t * math.pi * 5)
            z = 0.52 - 0.5 * j / nz
            verts.append((x, y, z))
    for j in range(nz):
        for i in range(nx):
            a = j * (nx + 1) + i
            faces.append((a, a + nx + 1, a + nx + 2, a + 1))
    lc = geo.obj_from_pydata('lace', verts, faces, slot='foliage_lace', smooth=True)
    uvl = lc.data.uv_layers[0].data
    for poly in lc.data.polygons:
        for li in poly.loop_indices:
            vi = lc.data.loops[li].vertex_index
            jj, ii = divmod(vi, nx + 1)
            uvl[li].uv = (ii / nx, 1 - jj / nz)
    parts.append(lc)
    # the room: floor 0.40 below the sill, back wall 2.6 m in, boards ceiling 1.55 above the sill
    F, C, B = -0.40, 1.55, 2.8
    X0, X1 = -1.3, 1.5
    room = []
    room.append(geo.obj_from_pydata('floor', [(X0, D, F), (X1, D, F), (X1, B, F), (X0, B, F)], [(0, 1, 2, 3)],
                                    slot='opaque_room', smooth=False))
    room.append(geo.obj_from_pydata('back', [(X0, B, F), (X1, B, F), (X1, B, C), (X0, B, C)], [(0, 1, 2, 3)],
                                    slot='opaque_room', smooth=False))
    room.append(geo.obj_from_pydata('ceil', [(X0, D, C), (X0, B, C), (X1, B, C), (X1, D, C)], [(0, 1, 2, 3)],
                                    slot='opaque_room', smooth=False))
    room.append(geo.obj_from_pydata('left', [(X0, D, F), (X0, B, F), (X0, B, C), (X0, D, C)], [(0, 1, 2, 3)],
                                    slot='opaque_room', smooth=False))
    room.append(geo.obj_from_pydata('right', [(X1, B, F), (X1, D, F), (X1, D, C), (X1, B, C)], [(0, 1, 2, 3)],
                                    slot='opaque_room', smooth=False))
    room.append(geo.obj_from_pydata('inner_wall', [(X1, D, F), (X0, D, F), (X0, D, C), (X1, D, C)], [(0, 1, 2, 3)],
                                    slot='opaque_room', smooth=False))
    for o in room:
        n = o.data.polygons[0].normal
        reg = 'floor' if o.name.startswith(('floor', 'ceil')) else 'plaster'
        uv_project(o, R, reg)
        parts.append(o)
    kil = geo.box('kilim', (1.4, 1.0, 0.008), loc=(0.1, 1.2, F + 0.004), bevel=0.0, segs=1, slot='opaque_room')
    uv_project(kil, R, 'kilim')
    parts.append(kil)
    for x in (-0.9, -0.25, 0.4, 1.05):
        cus = geo.box('minder', (0.62, 0.62, 0.12), loc=(x, D + 0.34, F + 0.06), bevel=0.05, segs=3, slot='opaque_room')
        geo.wonk(cus, 0.012, 3.0, seed=int(x * 10) + 20)
        uv_project(cus, R, 'cushion')
        parts.append(cus)
    back_c = geo.box('back_cushion', (2.4, 0.16, 0.38), loc=(0.1, D + 0.08, F + 0.31), bevel=0.06, segs=3, slot='opaque_room')
    geo.wonk(back_c, 0.015, 2.0, seed=31)
    uv_project(back_c, R, 'cushion')
    parts.append(back_c)
    shelf = geo.box('shelf', (1.0, 0.22, 0.03), loc=(0.6, B - 0.11, 0.95), bevel=0.005, segs=1, slot='opaque_room')
    uv_project(shelf, R, 'floor')
    photo = geo.box('photo', (0.24, 0.02, 0.3), loc=(-0.4, B - 0.02, 0.85), bevel=0.004, segs=1, slot='opaque_room')
    uv_project(photo, R, 'photo')
    parts += [shelf, photo]
    for i, x in enumerate((0.25, 0.42, 0.75, 0.95)):
        jar = geo.cyl('jar', 0.04 + 0.01 * (i % 2), 0.035, 0.12 + 0.05 * (i % 3), loc=(x, B - 0.12, 1.0 + 0.06), segs=10,
                      slot='opaque_room')
        uv_project(jar, R, 'cushion' if i % 2 else 'plaster')
        parts.append(jar)
    return k.merge(parts)


def _lace(size=512, seed=1):
    yy, xx = np.mgrid[0:size, 0:size].astype(np.float32) / size
    img = np.zeros((size, size, 4), np.float32)
    net = ((np.abs(np.sin(xx * 120)) > 0.75) | (np.abs(np.sin(yy * 120)) > 0.75)).astype(np.float32)
    motif = (np.abs(np.sin(xx * 18) * np.sin(yy * 18)) > 0.55).astype(np.float32)
    scallop = (yy < 0.92 - 0.03 * np.abs(np.sin(xx * 40))).astype(np.float32)
    a = np.clip(net + motif, 0, 1) * scallop
    img[..., :3] = surface.hexc('#D3CBBB')
    img[..., 3] = a
    return img


@asset('sat_sedir_window_shut', category='prop_medium', layer='play', origin='custom', tags=['window', 'shutter', 'kf1', 'hour'],
       profile='cinematic', notes='05:17 state. origin = opening centre at the sill top on the wall face.')
def window_shut(k):
    at = _wood_atlas(k, 0.7)
    fw = at.files()
    k.material('opaque', fw['base'], normal=fw['normal'], orm=fw['orm'])
    parts = []
    hw = W / 2
    for (x0, x1, z0, z1) in ((-hw, -hw + 0.05, 0, H), (hw - 0.05, hw, 0, H), (-hw, hw, H - 0.05, H)):
        b = slab('frame', x0, x1, 0.04, 0.1, z0, z1, bevel=0.004)
        uv_project(b, at, 'wood')
        parts.append(b)
    dark = slab('behind', -hw, hw, 0.12, 0.13, 0, H)
    uv_project(dark, at, 'iron')
    parts.append(dark)
    for side in (-1, 1):
        x0 = -hw + 0.005 if side < 0 else 0.004
        x1 = -0.004 if side < 0 else hw - 0.005
        leaf = slab('shutter', x0, x1, -0.005, 0.03, 0.01, H - 0.01, bevel=0.004)
        geo.wonk(leaf, 0.003, 3.0, seed=side + 5)
        uv_project(leaf, at, 'wood_v', origin=(0.0 if side < 0 else -0.3, 0, 0))
        parts.append(leaf)
        for zz in (0.12, H - 0.15):
            ledge = slab('ledge', x0 + 0.02, x1 - 0.02, -0.025, -0.005, zz, zz + 0.09, bevel=0.004)
            uv_project(ledge, at, 'wood')
            parts.append(ledge)
            strap = slab('hinge', (x0 if side < 0 else x1 - 0.22) if side < 0 else x1 - 0.22, (x0 + 0.22) if side < 0 else x1,
                         -0.03, -0.024, zz + 0.03, zz + 0.06, bevel=0.002)
            uv_project(strap, at, 'iron')
            parts.append(strap)
    gap = slab('missing_slat', 0.06, 0.36, -0.007, -0.004, 0.58, 0.63)
    uv_project(gap, at, 'iron')
    parts.append(gap)
    hook = geo.tube('hook', [(-0.05, -0.04, 0.5), (0.0, -0.045, 0.52), (0.05, -0.04, 0.5)], [0.004] * 3, sides=6)
    eye = geo.torus('eye', 0.012, 0.003, loc=(0.06, -0.035, 0.5), rot=(math.pi / 2, 0, 0), seg=10, rseg=5)
    for o in (hook, eye):
        uv_project(o, at, 'iron')
        parts.append(o)
    return k.merge(parts)
