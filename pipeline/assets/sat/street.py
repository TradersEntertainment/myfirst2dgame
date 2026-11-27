"""sat_street: the street of KF1 and its small leftovers.

sat_street (origin custom = scene (106, 0, 0)): andesite cobbles x 92..120, z -20..12 (scene),
gently uneven, as a TILING 2048 material (2.4 m repeat, ~850 px/m: the near street is the closest
surface to the lens); a dressed-stone gutter along z -1.0, dished, with a kerb line; the damp
band either side of the gutter in a wet variant (darker, lower roughness); weeds in the joints at
the foot of the house wall and in the gutter; at the left end (x 92) a low parapet where the
street drops to the lower town. Slots: opaque (cobbles), opaque_wet, opaque_stone, foliage.
sat_cigarette_ends (origin custom = scene (106, 0, 0)): six flattened ends from the condolence
visits, in the gutter and against the step (x 104.5..107.5) - nobody has swept since.
"""
import math

import numpy as np

from cozykit import geo, surface
from cozykit.foliage import tuft_cards
from cozykit.registry import asset

import _flora
from _sat import uv_project

TILE = 2.4
GUTTER_Y = -1.0      # Blender y = scene z


def _cobble_atlas(name, wet=False, px=2048):
    at = surface.MapAtlas(name, px=px)
    m = at.region('cob', (0, 0, 1, 1), 0, 0, TILE, TILE, seed=301)
    surface.cobbles(m, size_m=0.15, salt=1, polish=0.6)
    # grit and dust in the joints, a few lighter worn tops, oil-dark spots
    j = surface.smooth(m.hgt, 0.002, -0.006)
    surface.mark(m, j * surface.smooth(m.noise(0.05, 3, salt=4), -0.2, 0.6), '#4A463F', 0.5)
    if wet:
        m.col = m.col * 0.62
        m.rough = np.clip(m.rough * 0.3, 0.06, 1)
        m.hgt *= 0.6
    # make the tile seamless: cross-fade the borders with the opposite side
    for arr in ('col', 'hgt', 'rough', 'ao'):
        a = getattr(m, arr)
        w = 48
        ramp = np.linspace(0, 1, w, dtype=np.float32)
        if a.ndim == 3:
            ramp3 = ramp[None, :, None]
            a[:, :w] = a[:, :w] * ramp3 + a[:, -w:] * (1 - ramp3)
            a[:w, :] = a[:w, :] * ramp[:, None, None] + a[-w:, :] * (1 - ramp[:, None, None])
        else:
            a[:, :w] = a[:, :w] * ramp[None, :] + a[:, -w:] * (1 - ramp[None, :])
            a[:w, :] = a[:w, :] * ramp[:, None] + a[-w:, :] * (1 - ramp[:, None])
    return at


def _tile_uv(ob, rot=0.0, scale=1.0):
    """Tiling UVs in metres; each ground piece gets its own rotation and scale so the 2.4 m repeat
    does not line up across the street."""
    uv = ob.data.uv_layers[0].data
    ca, sa = math.cos(rot), math.sin(rot)
    for p in ob.data.polygons:
        for li in p.loop_indices:
            c = ob.data.vertices[ob.data.loops[li].vertex_index].co
            x, y = (c.x * ca - c.y * sa) * scale, (c.x * sa + c.y * ca) * scale
            uv[li].uv = (x / TILE, y / TILE)
    return ob


def _ground(name, x0, x1, y0, y1, step, slot, z_fn, rot=0.0, scale=1.0):
    nx = max(1, int((x1 - x0) / step))
    ny = max(1, int((y1 - y0) / step))
    verts, faces = [], []
    for j in range(ny + 1):
        for i in range(nx + 1):
            x = x0 + (x1 - x0) * i / nx
            y = y0 + (y1 - y0) * j / ny
            verts.append((x, y, z_fn(x, y)))
    for j in range(ny):
        for i in range(nx):
            a = j * (nx + 1) + i
            faces.append((a, a + 1, a + nx + 2, a + nx + 1))
    ob = geo.obj_from_pydata(name, verts, faces, slot=slot, smooth=True)
    return _tile_uv(ob, rot, scale)


@asset('sat_street', category='landform', layer='play', origin='custom', tags=['andesite', 'cobble', 'street', 'kf1'],
       profile='cinematic', size_reason='tiling 2048 cobbles + a wet variant + stone and weeds: the nearest surface to the lens',
       notes='origin = scene (106, 0, 0); cobble UVs tile every 2.4 m (sampler REPEAT).')
def street(k):
    from mathutils import noise, Vector
    A = _cobble_atlas(k.id + '_cob').files()
    W = _cobble_atlas(k.id + '_wet', wet=True, px=1024).files()
    S = surface.MapAtlas(k.id + '_stone', px=1024)
    m = S.region('stone', (0, 0, 1, 1), 0, 0, 2.0, 2.0, seed=311)
    n = m.noise(0.25, 4, salt=1)
    m.col = surface.lerp(surface.hexc('#5E5B55'), surface.hexc('#706B63'), surface.smooth(n, -0.6, 0.6))
    joints = (np.abs(((m.X / 0.6) % 1.0) - 0.5) > 0.49).astype(np.float32)
    surface.mark(m, joints, '#2E2C29', 0.8, hgt=-0.004)
    surface.mark(m, surface.smooth(m.noise(0.05, 4, salt=2), 0.4, 0.8), '#5E6150', 0.4)
    m.hgt += m.noise(0.02, 3, salt=3) * 0.002
    m.rough[:] = 0.6 + 0.1 * n
    fs = S.files()
    leaf_at = k.atlas('weeds', px=512, masked=True)
    for c in range(4):
        leaf_at.add_array('w%d' % c, (c / 4, 0.5, (c + 1) / 4, 1), _flora.leaves, 'weedsv1', seed=330 + c, n=8,
                          shape='ovate', length=(0.25, 0.45), width=0.3, cols=('#4A5240', '#565C48', '#3E4436'))
    for c in range(2):
        leaf_at.add_array('d%d' % c, (c / 2, 0.0, (c + 1) / 2, 0.5), _flora.leaves, 'planeleafv1', seed=340 + c, n=3,
                          shape='fig', length=(0.5, 0.7), width=1.0, cols=('#7A6A50', '#8C7A5A', '#5E5040'), spread=2.5,
                          centre=(0.5, 0.75))
    k.material('opaque', A['base'], normal=A['normal'], orm=A['orm'])
    k.material('opaque_wet', W['base'], normal=W['normal'], orm=W['orm'])
    k.material('opaque_stone', fs['base'], normal=fs['normal'], orm=fs['orm'])
    k.material('foliage', leaf_at, rough=0.75)

    def z_fn(x, y):
        p = Vector((x * 0.35, y * 0.35, 0.0))
        z = noise.noise(p) * 0.025 + noise.noise(p * 4.1) * 0.006
        # the street is crowned toward the gutter: a gentle fall to z -1.0
        z -= 0.03 * math.exp(-((y - GUTTER_Y) / 0.8) ** 2)
        return z
    parts = []
    X0, X1 = -14.0, 14.0
    # near street split in two strips with different UV rotation; the far side again; the wet bands
    # along the gutter; a puddle in the dip on the walking line (it holds the lantern's reflection)
    parts.append(_ground('cob_near', X0, X1, -20.0, -10.5, 0.4, 'opaque', z_fn, rot=0.41, scale=1.07))
    parts.append(_ground('cob_mid', X0, X1, -10.5, -1.6, 0.3, 'opaque', z_fn, rot=-0.17, scale=0.94))
    parts.append(_ground('wet_a', X0, X1, -1.6, -1.15, 0.15, 'opaque_wet', z_fn))
    parts.append(_ground('wet_b', X0, X1, -0.85, -0.45, 0.15, 'opaque_wet', z_fn, rot=0.3))
    parts.append(_ground('cob_far', X0, X1, -0.45, 12.0, 0.3, 'opaque', z_fn, rot=0.12, scale=1.03))
    pud = []
    pv, pf = [], []
    cx, cy = -1.25, -7.9
    nseg = 28
    pv.append((cx, cy, z_fn(cx, cy) + 0.004))
    prng = k.rng('puddle')
    rad = [1.0 + 0.25 * math.sin(i * 0.9) + prng.uniform(-0.12, 0.12) for i in range(nseg)]
    for i in range(nseg):
        a = 2 * math.pi * i / nseg
        x = cx + math.cos(a) * 1.15 * rad[i]
        y = cy + math.sin(a) * 0.75 * rad[i]
        pv.append((x, y, z_fn(x, y) + 0.004))
    for i in range(nseg):
        pf.append((0, 1 + i, 1 + (i + 1) % nseg))
    puddle = geo.obj_from_pydata('puddle', pv, pf, slot='opaque_wet', smooth=True)
    _tile_uv(puddle)
    parts.append(puddle)
    for j, (cx2, cy2, rx, ry) in enumerate(((-6.9, -2.6, 0.9, 0.5), (3.4, -3.4, 0.7, 0.35), (-2.6, -4.6, 0.5, 0.3))):
        pv2 = [(cx2, cy2, z_fn(cx2, cy2) + 0.003)]
        for i in range(20):
            a = 2 * math.pi * i / 20
            rr = 1.0 + prng.uniform(-0.25, 0.25)
            x, y = cx2 + math.cos(a) * rx * rr, cy2 + math.sin(a) * ry * rr
            pv2.append((x, y, z_fn(x, y) + 0.003))
        p2 = geo.obj_from_pydata('wet%d' % j, pv2, [(0, 1 + i, 1 + (i + 1) % 20) for i in range(20)], slot='opaque_wet',
                                 smooth=True)
        _tile_uv(p2)
        parts.append(p2)
    # the gutter: dished dressed slabs (0.3 wide, 4 cm deep)
    nx = 280
    verts, faces = [], []
    for i in range(nx + 1):
        x = X0 + (X1 - X0) * i / nx
        for j, (yy, dz) in enumerate(((-1.15, 0.0), (-1.08, -0.025), (-1.0, -0.04), (-0.92, -0.025), (-0.85, 0.0))):
            verts.append((x, yy, z_fn(x, yy) + dz))
    for i in range(nx):
        for j in range(4):
            a = i * 5 + j
            faces.append((a, a + 5, a + 6, a + 1))
    g = geo.obj_from_pydata('gutter', verts, faces, slot='opaque_stone', smooth=True)
    uv = g.data.uv_layers[0].data
    for p in g.data.polygons:
        for li in p.loop_indices:
            c = g.data.vertices[g.data.loops[li].vertex_index].co
            uv[li].uv = S.uv('stone', (c.x - X0) % 2.0, (c.y + 1.15) * 4.0 % 2.0)
    parts.append(g)
    # the parapet where the street drops to the lower town (left end)
    par = geo.box('parapet', (0.45, 32.0, 0.9), loc=(X0 - 0.2, -4.0, 0.42), bevel=0.03, segs=1, slot='opaque_stone')
    geo.wonk(par, 0.02, 0.5, seed=5)
    uv_project(par, S, 'stone')
    parts.append(par)
    # weeds: along the foot of the house wall (y 1.1 - 0.05) and here and there in the gutter
    rng = k.rng('weeds')
    cards = []
    for i in range(70):
        if i < 45:
            x = rng.uniform(-3.4, 3.6)
            if abs(x) < 0.85:
                continue
            y = 1.03 + rng.uniform(-0.03, 0.02)
        else:
            x = rng.uniform(-10, 10)
            y = GUTTER_Y + rng.uniform(-0.12, 0.12)
        z = z_fn(x, y) - 0.01
        cards.append(dict(pos=(x, y, z), w=rng.uniform(0.08, 0.16), h=rng.uniform(0.06, 0.16), yaw=rng.uniform(-0.6, 0.6),
                          lean=rng.uniform(-0.1, 0.2), bend=0.1, region=leaf_at.uv('w%d' % rng.randrange(4), inset=0.01),
                          segs=2))
    for i in range(110):
        if i >= 55:
            x = rng.uniform(-8, 6)
            y = rng.uniform(-12, 0.2)
            cards.append(dict(pos=(x, y, z_fn(x, y) - 0.004), w=rng.uniform(0.11, 0.17), h=rng.uniform(0.035, 0.06),
                              yaw=rng.uniform(-0.9, 0.9), lean=rng.uniform(1.1, 1.3), bend=0.0,
                              region=leaf_at.uv('d%d' % rng.randrange(2), inset=0.01), segs=1))
            continue
        if i < 35:
            x = rng.uniform(-3.4, 3.6)
            y = rng.uniform(0.85, 1.05)
        else:
            x = rng.uniform(-6, 6)
            y = GUTTER_Y + rng.uniform(-0.1, 0.1)
        cards.append(dict(pos=(x, y, z_fn(x, y) - 0.005), w=rng.uniform(0.12, 0.18), h=rng.uniform(0.04, 0.07),
                          yaw=rng.uniform(-0.8, 0.8), lean=rng.uniform(0.9, 1.2), bend=0.0,
                          region=leaf_at.uv('d%d' % rng.randrange(2), inset=0.01), segs=1))
    parts.append(tuft_cards('weeds', cards))
    return k.merge(parts)


@asset('sat_cigarette_ends', category='prop_small', layer='play', origin='custom', tags=['litter', 'funeral', 'kf1'],
       profile='cinematic', notes='origin = scene (106, 0, 0); six flattened ends in the gutter and against the step.')
def cigarette_ends(k):
    at = surface.MapAtlas(k.id + '_atlas', px=256)
    m = at.region('paper', (0, 0, 0.5, 1), 0, 0, 0.05, 0.1, seed=1)
    surface.paper(m, yellow=0.6)
    m.col *= 0.85
    f_ = at.region('filter', (0.5, 0, 1, 1), 0, 0, 0.05, 0.1, seed=2)
    n = f_.noise(0.005, 2, salt=1)
    f_.col = surface.lerp(surface.hexc('#A88A62'), surface.hexc('#8E7454'), surface.smooth(n, -0.5, 0.5))
    f_.rough[:] = 0.85
    fl = at.files()
    k.material('opaque', fl['base'], normal=fl['normal'], orm=fl['orm'])
    spots = [(-1.3, -1.02, 0.0), (-0.6, -0.95, 1.3), (0.4, -1.05, 2.4), (1.2, -0.98, 0.6), (-0.35, 0.21, 2.0),
             (0.55, 0.2, 0.9)]
    parts = []
    for i, (x, y, a) in enumerate(spots):
        L = 0.028 + 0.008 * (i % 3)
        z = -0.03 if abs(y - GUTTER_Y) < 0.1 else 0.004
        body = geo.cyl('butt', 0.0042, 0.0042, L, loc=(x, y, z + 0.003), segs=8, rot=(0, math.pi / 2, a))
        geo.move(body, scale=(1, 1, 0.6), pivot=(x, y, z))
        uv_project(body, at, 'paper' if i % 2 else 'filter')
        parts.append(body)
    return k.merge(parts)
