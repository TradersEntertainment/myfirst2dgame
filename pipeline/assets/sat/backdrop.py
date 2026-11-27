"""KF1 backdrop and dressing: the clock tower, the row of houses on the right, the bakery corner,
the street lamp (with its moth), the cypress, the fig framer and the condolence chairs.

sat_clock_tower (origin ground at the footprint centre, scene (102.6, 0, 9.6)): ashlar shaft
3.2 m square to 17 m with a base plinth and a string course, a dark clock face 1.8 m across centred
at 13 m on the front, its iron hands stopped at 5:17, a cornice at 16.6..17 with a swallow's nest
under it (front-right), an open belfry to 20.5 with four arches and a pyramid cap. Lime-washed
long ago, the wash surviving in the lee; streaks from the cornice; pigeon white on the ledges.
sat_house_row (origin custom = scene (114.8, 0, 1.30)): three narrow houses x 109.6..120 with
eaves 4.0..4.6, lime over rubble and plaster, closed doors, shuttered and dark windows, the
wall the street lamp hangs on. sat_bakery_corner (origin custom = scene (98.25, 0, 2.5)): the
corner bakery x 91.5..100.5, face at z 2.5, its steamed shop window x 97.5..99.0 / y 0.9..2.2
(glass_steam; the previz lights it 8 nits), the baker's shape inside against the bulb, the oven's
stoking hatch with glowing vents in the lane wall (emit_oven), the side step with flour dust and a
tin dish where the cat is fed. sat_street_lamp (origin custom = the bulb, scene (116, 3.2, 1.0)):
an enamel shade on a wall arm, a visible bulb (emit_bulb), a moth. sat_cypress (ground, 11 m).
sat_fig_branch (origin custom = the branch's base, off the top-left of Frame A). sat_condolence_chairs
(ground): six grey slatted folding chairs stacked, a stencilled number on each back.
"""
import math

import numpy as np

from cozykit import geo, glass, surface
from cozykit.foliage import foliage_cards, tuft_cards
from cozykit.registry import asset

import _flora
from _sat import displace, grid, slab, uv_front, uv_project

# ---------------------------------------------------------------------------------------------
# the clock tower
# ---------------------------------------------------------------------------------------------
TW = 3.2


def _ashlar(cv, salt=0, wash=0.5):
    s = surface
    course = 0.38
    row = np.floor(cv.Y / course)
    off = (row % 2) * 0.35
    blk = np.floor((cv.X + off) / 0.7)
    r = np.random.default_rng(cv.seed + salt).random(4096).astype(np.float32)
    key = ((row * 37 + blk * 11).astype(int)) % 4096
    cv.col = s.lerp(s.hexc('#8E8576'), s.hexc('#A39B8C'), r[key])
    fu = ((cv.X + off) / 0.7) % 1.0
    fv = (cv.Y / course) % 1.0
    joint = np.maximum((np.minimum(fu, 1 - fu) * 0.7 < 0.008).astype(np.float32),
                       (np.minimum(fv, 1 - fv) * course < 0.008).astype(np.float32))
    joint = s.blur(joint, 0.7)
    s.mark(cv, joint, '#5E5B55', 0.7, hgt=-0.004)
    n = cv.noise(0.6, 4, salt=salt + 1)
    cv.col *= (0.92 + 0.08 * n)[..., None]
    cv.hgt += cv.noise(0.05, 3, salt=salt + 2) * 0.002
    keep = s.smooth(cv.noise(2.5, 3, salt=salt + 3), -0.6 - wash, 0.9 - wash)
    s.mark(cv, keep, '#BDB6A8', 0.4)
    cv.rough[:] = 0.88


@asset('sat_clock_tower', category='building', layer='mid', tags=['stone', 'tower', 'clock', 'kf1'], profile='cinematic',
       notes='the town clock, stopped at 5:17 (hour hand 158.5 deg, minute 102 deg); face centre 13 m on the front.')
def clock_tower(k):
    A = surface.MapAtlas(k.id + '_stone', px=2048)
    cv = A.canvas(0, 0, TW, 17.0, 110.0, seed=601)
    _ashlar(cv, 1, 0.45)
    # streaks from the cornice, pigeon white on the string course, damp at the foot
    surface.stain(cv, 0.0, TW, 16.6, 4.0, color='#5E5B55', strength=0.5, salt=3)
    surface.stain(cv, 0.0, TW, 6.0, 1.2, color='#D3CDC0', strength=0.35, salt=4)
    surface.damp(cv, 0.8, salt=5)
    A.blit('front', 0.0, 0.0, cv, 0, 0, TW, 17.0)
    cs = A.canvas(0, 0, TW, 17.0, 110.0, seed=602)
    _ashlar(cs, 7, 0.3)
    surface.stain(cs, 0.0, TW, 16.6, 5.0, color='#5E5B55', strength=0.55, salt=8)
    surface.damp(cs, 0.8, salt=9)
    A.blit('side', 0.2, 0.0, cs, 0, 0, TW, 17.0)
    # the dial: old enamel gone grey-dark, hour marks; hands are iron (separate faces)
    d = A.region('dial', (0.4, 0.5, 0.9, 1.0), -1.0, -1.0, 2.0, 2.0, seed=603)
    rr = np.hypot(d.X, d.Y)
    n = d.noise(0.1, 4, salt=1)
    d.col = surface.lerp(surface.hexc('#9C968A'), surface.hexc('#B5AE9F'), surface.smooth(n, -0.5, 0.6))
    for i in range(12):
        a = i * math.pi / 6
        m = surface.line_mask(d, [(0.72 * math.sin(a), 0.72 * math.cos(a)), (0.84 * math.sin(a), 0.84 * math.cos(a))],
                              0.05 if i % 3 == 0 else 0.03)
        surface.mark(d, m, '#2E2D2C', 0.9)
    ring = (np.abs(rr - 0.88) < 0.012).astype(np.float32)
    surface.mark(d, ring, '#3A3836', 0.8)
    surface.mark(d, surface.smooth(d.noise(0.15, 3, salt=2), 0.3, 0.8), '#6E6A63', 0.4)
    surface.mark(d, 1 - surface.smooth(rr, 0.88, 0.9), '#6E6A63', 0.0)
    surface.mark(d, surface.smooth(rr, 0.9, 0.95), '#7C766B', 1.0)
    d.rough[:] = 0.5
    ir = A.region('iron', (0.4, 0.3, 0.6, 0.5), 0, 0, 0.5, 0.5, seed=604)
    surface.metal(ir, 'iron', tarnish=0.7)
    surface.rust(ir, surface.smooth(ir.noise(0.05, 3, salt=1), 0.2, 0.7) * 0.7)
    nest = A.region('nest', (0.6, 0.3, 0.75, 0.45), 0, 0, 0.3, 0.3, seed=605)
    nn = nest.noise(0.01, 3, salt=1)
    nest.col = surface.lerp(surface.hexc('#6E6254'), surface.hexc('#8A7C68'), surface.smooth(nn, -0.5, 0.5))
    nest.hgt += nn * 0.004
    roof = A.region('roof', (0.75, 0.3, 1.0, 0.5), 0, 0, 2.0, 2.0, seed=606)
    roof.col[:] = surface.hexc('#5E5B55')
    roof.col *= (0.9 + 0.1 * roof.noise(0.2, 3, salt=1))[..., None]
    f = A.files()
    k.material('opaque', f['base'], normal=f['normal'], orm=f['orm'])
    h = TW / 2
    parts = []
    # shaft: front (-y) and sides with their own projection; back is plain
    shaft = slab('shaft', -h, h, -h, h, 0.0, 17.0, bevel=0.02)
    me = shaft.data
    uvl = me.uv_layers[0].data
    for p in me.polygons:
        n = p.normal
        reg = 'front' if n.y < -0.5 else 'side'
        for li in p.loop_indices:
            c = me.vertices[me.loops[li].vertex_index].co
            a = (c.x + h) if abs(n.y) > 0.5 else (c.y + h)
            if abs(n.z) > 0.5:
                a, c_z = c.x + h, c.y + h
            uvl[li].uv = A.uv(reg, min(max(a, 0), TW), min(max(c.z, 0), 17.0))
    parts.append(shaft)
    for (z0, z1, out) in ((0.0, 0.9, 0.12), (6.0, 6.25, 0.08), (16.6, 17.0, 0.18)):
        b = slab('course', -h - out, h + out, -h - out, h + out, z0, z1, bevel=0.03)
        uv_project(b, A, 'side')
        parts.append(b)
    # belfry: four corner piers, arches, cap
    for sx in (-1, 1):
        for sy in (-1, 1):
            x0, x1 = (h - 0.55, h) if sx > 0 else (-h, -h + 0.55)
            y0, y1 = (h - 0.55, h) if sy > 0 else (-h, -h + 0.55)
            pier = slab('pier', x0, x1, y0, y1, 17.0, 19.6, bevel=0.02)
            uv_project(pier, A, 'side')
            parts.append(pier)
    lint = slab('belfry_band', -h - 0.08, h + 0.08, -h - 0.08, h + 0.08, 19.6, 20.0, bevel=0.03)
    uv_project(lint, A, 'side')
    parts.append(lint)
    cap = geo.lathe('cap', [(h * 1.45, 20.0), (h * 1.4, 20.06), (0.05, 20.5), (0.0, 20.52)], segs=4,
                    region=A.rect('roof'), rot=(0, 0, math.pi / 4))
    parts.append(cap)
    bell = geo.lathe('bell', [(0.0, 18.0), (0.35, 18.0), (0.33, 18.15), (0.22, 18.6), (0.12, 18.75), (0.0, 18.76)],
                     segs=16, region=A.rect('iron'))
    parts.append(bell)
    # the dial on the front face at 13 m, a stone surround, iron hands at 5:17
    face_y = -h - 0.005
    disc = geo.cyl('dial', 0.9, 0.9, 0.04, loc=(0, face_y + 0.0, 13.0), segs=48, rot=(math.pi / 2, 0, 0))
    uvl = disc.data.uv_layers[0].data
    for p in disc.data.polygons:
        for li in p.loop_indices:
            c = disc.data.vertices[disc.data.loops[li].vertex_index].co
            uvl[li].uv = A.uv('dial', c.x, c.z - 13.0)
    parts.append(disc)
    sur = geo.torus('surround', 0.98, 0.09, loc=(0, face_y - 0.01, 13.0), rot=(math.pi / 2, 0, 0), seg=40, rseg=8)
    uv_project(sur, A, 'side')
    parts.append(sur)
    for (L, w, ang) in ((0.5, 0.05, 158.5), (0.75, 0.035, 102.0)):
        a = math.radians(ang)
        hand = geo.box('hand', (w, 0.02, L), loc=(0, face_y - 0.04, 13.0 + L / 2 - 0.1), bevel=0.004, segs=1)
        geo.move(hand, rot=(0, a, 0), pivot=(0, face_y - 0.04, 13.0))
        uv_project(hand, A, 'iron')
        parts.append(hand)
    boss = geo.cyl('boss', 0.06, 0.06, 0.05, loc=(0, face_y - 0.06, 13.0), segs=12, rot=(math.pi / 2, 0, 0))
    uv_project(boss, A, 'iron')
    parts.append(boss)
    # the swallows' nest under the cornice, front-right
    nest_ob = geo.blob('nest', 0.12, loc=(h - 0.35, -h - 0.12, 16.48), scale=(1.2, 0.8, 0.7), seed=4, subdiv=2)
    uv_project(nest_ob, A, 'nest')
    parts.append(nest_ob)
    # a small door at the foot (the stair to the clock room)
    door = slab('door', -0.45, 0.45, -h - 0.06, -h - 0.01, 0.0, 2.1, bevel=0.01)
    uv_project(door, A, 'iron')
    parts.append(door)
    return k.merge(parts)


# ---------------------------------------------------------------------------------------------
# the row of houses on the right
# ---------------------------------------------------------------------------------------------
ROW = [(-5.2, -2.0, 4.3), (-2.0, 1.6, 4.6), (1.6, 5.2, 4.0)]      # x0, x1, eave (origin scene x 114.8)


@asset('sat_house_row', category='building', layer='play', origin='custom', tags=['lime', 'stone', 'house', 'kf1'],
       profile='cinematic', size_reason='three façades and their roofs in two 2048 atlases',
       notes='origin = scene (114.8, 0, 1.30); the street lamp hangs on the middle house at x 116.')
def house_row(k):
    from house_neighbour import paint_roof
    A = surface.MapAtlas(k.id + '_wall', px=2048)
    cv = A.canvas(-5.2, 0.0, 10.4, 4.6, 196.0, seed=701)
    surface.rubble(cv, size_m=0.22, relief=0.008, aspect=1.6, salt=1)
    wounds = surface.smooth(0.3 + cv.noise(0.3, 3, salt=7) * 0.15 - cv.Y, 0, 0.05) \
        + surface.smooth(cv.noise(0.6, 3, salt=8), 0.55, 0.7)
    surface.plaster_over(cv, wounds, salt=9)
    keep = surface.lime_wash(cv, cover=0.92, flake=surface.smooth(0.3 - cv.Y, 0, 0.3) * 0.5, salt=2, stone_show=0.0)
    surface.damp(cv, 0.45, salt=3)
    for (x0, x1, e) in ROW:
        surface.mark(cv, surface.smooth(0.3 - np.abs(cv.X - x1), 0, 0.3) * 0.0 + surface.smooth(cv.Y - (e - 0.3), 0, 0.3)
                     * (cv.X >= x0) * (cv.X < x1), '#8C887E', 0.4)
    # a blue-grey older coat on the middle house, a faded ochre band on the last
    surface.mark(cv, (cv.X > -2.0) * (cv.X < 1.6) * surface.smooth(cv.noise(0.5, 3, salt=4), -0.9, 0.2), '#A9B2B6', 0.7)
    surface.mark(cv, (cv.X > 1.6) * surface.smooth(cv.noise(0.5, 3, salt=5), -0.9, 0.2), '#BFAE8C', 0.65)
    surface.mark(cv, (cv.X < -2.0) * (cv.Y < 1.1) * surface.smooth(cv.noise(0.3, 3, salt=6), -0.5, 0.3), '#8E8576', 0.5)
    A.blit('wall_a', 0.0, 0.5, cv, -5.2, 0.0, 5.2, 4.6)
    A.blit('wall_b', 0.0, 0.0, cv, 0.0, 0.0, 5.2, 4.6)
    wd = A.region('wood', (0.5, 0.5, 1.0, 1.0), 0, 0, 1.4, 2.4, seed=702)
    surface.timber(wd, plank_w=0.12, vertical=True, colors=('#6E695F', '#5E5850', '#3E3A36'), paint='#5D7A8A',
                   paint_left=0.45, salt=1)
    dk = A.region('dark', (0.5, 0.0, 1.0, 0.5), 0, 0, 1.0, 1.0, seed=703)
    dk.col[:] = surface.hexc('#26282A')
    dk.col *= (0.8 + 0.2 * dk.noise(0.1, 3, salt=1))[..., None]
    sh = A.region('shutter', (0.5, 0.25, 0.75, 0.5), 0, 0, 0.8, 1.0, seed=704)
    surface.timber(sh, plank_w=0.1, vertical=True, colors=('#6E695F', '#5E5850', '#3E3A36'), paint='#6C7563',
                   paint_left=0.7, salt=2)
    fa = A.files()
    C = surface.MapAtlas(k.id + '_roof', px=1024)
    ct = C.canvas(0.0, 0.0, 7.4, 3.8, 138.0, seed=705)
    paint_roof(ct)
    C.blit('tiles', 0.0, 0.48, ct, 0.0, 0.0, 7.4, 3.8)
    fc = C.files()
    k.material('opaque', fa['base'], normal=fa['normal'], orm=fa['orm'])
    k.material('opaque_roof', fc['base'], normal=fc['normal'], orm=fc['orm'])
    parts = []
    for i, (x0, x1, e) in enumerate(ROW):
        reg = 'wall_a' if x1 <= 0.0 else 'wall_b'
        segs = [(x0, x1)] if (x0 >= 0 or x1 <= 0) else [(x0, 0.0), (0.0, x1)]
        for (a, b) in segs:
            g = grid('face', a, b, 0.0, e, y=0.0, nx=max(1, int((b - a) * 3)), nz=max(1, int(e * 3)))
            uv_front(g, A, 'wall_a' if b <= 0.0 else 'wall_b')
            parts.append(g)
        # a door and two windows per house, recessed
        dx = x0 + 0.9 + 0.4 * i
        door = slab('door', dx - 0.45, dx + 0.45, 0.05, 0.12, 0.0, 2.0, bevel=0.01)
        uv_project(door, A, 'wood')
        parts.append(door)
        for wx in (x0 + 0.7 + 0.5 * (i % 2), x1 - 1.0):
            shut = (i + int(wx)) % 2 == 0
            w_ = slab('win', wx - 0.4, wx + 0.4, 0.04 if shut else 0.12, 0.14, 2.75, 3.75, bevel=0.005)
            uv_project(w_, A, 'shutter' if shut else 'dark')
            parts.append(w_)
            sill = slab('sill', wx - 0.5, wx + 0.5, -0.06, 0.1, 2.69, 2.75, bevel=0.006)
            uv_project(sill, A, 'wood')
            parts.append(sill)
        # roof: a simple tiled slope from the eave (y -0.5) to a ridge 1.2 m higher, 3 m back
        L = math.hypot(3.0, 1.2)
        verts = [(x0 - 0.05, -0.5, e), (x1 + 0.05, -0.5, e), (x1 + 0.05, 2.5, e + 1.2), (x0 - 0.05, 2.5, e + 1.2)]
        rf = geo.obj_from_pydata('roof', verts, [(0, 1, 2, 3)], slot='opaque_roof', smooth=False)
        uvl = rf.data.uv_layers[0].data
        for p in rf.data.polygons:
            for li in p.loop_indices:
                c = rf.data.vertices[rf.data.loops[li].vertex_index].co
                s_ = math.hypot(c.y + 0.5, c.z - e)
                uvl[li].uv = C.uv('tiles', (c.x - x0) % 7.4, min(s_, 3.79))
        parts.append(rf)
        eave = slab('eave', x0 - 0.05, x1 + 0.05, -0.5, 0.0, e - 0.04, e, slot='opaque_roof')
        uv_project(eave, C, 'tiles')
        parts.append(eave)
        side = geo.obj_from_pydata('side', [(x1, 0, 0), (x1, 2.5, 0), (x1, 2.5, e + 1.2), (x1, 0, e)], [(3, 2, 1, 0)],
                                   smooth=False)
        uv_project(side, A, 'dark')
        parts.append(side)
    return k.merge(parts)


# ---------------------------------------------------------------------------------------------
# the bakery corner
# ---------------------------------------------------------------------------------------------
BX0, BX1 = -6.75, 2.25           # scene x 91.5 .. 100.5 (origin 98.25)
WIN = (-0.75, 0.75, 0.9, 2.2)    # the shop window


@asset('sat_bakery_corner', category='building', layer='play', origin='custom', tags=['lime', 'bakery', 'window', 'kf1'],
       profile='cinematic', notes='origin = scene (98.25, 0, 2.5): the shop-window centre line on the face, ground.')
def bakery_corner(k):
    A = surface.MapAtlas(k.id + '_wall', px=2048)
    cv = A.canvas(BX0, 0.0, 9.0, 6.2, 160.0, seed=801)
    surface.rubble(cv, size_m=0.22, relief=0.008, aspect=1.6, salt=1)
    surface.plaster_over(cv, surface.smooth(0.35 + cv.noise(0.3, 3, salt=7) * 0.15 - cv.Y, 0, 0.05)
                         + surface.smooth(cv.noise(0.7, 3, salt=8), 0.6, 0.72), salt=9)
    surface.lime_wash(cv, colors=('#D6D0C3', '#CFC8B8', '#C9CCC8'), cover=0.9,
                      flake=surface.smooth(0.35 - cv.Y, 0, 0.3) * 0.5 + surface.smooth(0.4 - np.abs(cv.X - BX1), 0, 0.4) * 0.6,
                      salt=2, stone_show=0.0)
    surface.damp(cv, 0.4, salt=3)
    # flour on the wall round the window, the old sign board above it (faded, unreadable)
    surface.mark(cv, surface.rect_mask(cv, WIN[0] - 0.2, WIN[1] + 0.2, 0.0, 0.5, 0.1) * 0.3, '#E2DDD2', 0.4)
    sign = surface.rect_mask(cv, -1.3, 1.3, 2.45, 2.85, 0.01)
    surface.mark(cv, sign, '#6E695F', 0.9, hgt=0.01)
    ghost = surface.rect_mask(cv, -1.1, 1.1, 2.55, 2.75, 0.01) * surface.smooth(cv.noise(0.03, 3, salt=4), -0.1, 0.3)
    surface.mark(cv, ghost, '#A39B8C', 0.35)
    A.blit('wall_a', 0.0, 0.5, cv, BX0, 0.0, 4.5, 6.2)
    A.blit('wall_b', 0.0, 0.0, cv, BX0 + 4.5, 0.0, 4.5, 6.2)
    ls = A.canvas(0.0, 0.0, 5.5, 6.2, 150.0, seed=802)
    surface.rubble(ls, size_m=0.22, relief=0.008, aspect=1.6, salt=5)
    surface.lime_wash(ls, cover=0.85, salt=6)
    surface.damp(ls, 0.5, salt=7)
    A.blit('lane', 0.5, 0.5, ls, 0.0, 0.0, 5.5, 6.2)
    ir = A.region('iron', (0.5, 0.0, 0.75, 0.25), 0, 0, 0.6, 0.6, seed=803)
    surface.metal(ir, 'iron', tarnish=0.7)
    surface.rust(ir, surface.smooth(ir.noise(0.03, 3, salt=1), 0.1, 0.6) * 0.8)
    wd = A.region('wood', (0.75, 0.0, 1.0, 0.25), 0, 0, 0.6, 0.6, seed=804)
    surface.timber(wd, plank_w=0.08, vertical=False, colors=('#6E695F', '#5E5850', '#3E3A36'), paint='#5D7A8A', salt=2)
    inn = A.region('inside', (0.5, 0.25, 0.75, 0.5), 0, 0, 3.0, 3.0, seed=805)
    inn.col[:] = surface.hexc('#9C9080')
    inn.col *= (0.85 + 0.15 * inn.noise(0.3, 3, salt=1))[..., None]
    fig = A.region('figure', (0.75, 0.25, 1.0, 0.5), 0, 0, 1.0, 1.0, seed=806)
    fig.col[:] = surface.hexc('#3A3632')
    fl = A.region('flour', (0.5, 0.25, 0.75, 0.3), 0, 0, 1.0, 0.2, seed=807)
    fa = A.files()
    G = surface.MapAtlas(k.id + '_vents', px=256)
    v = G.region('vents', (0, 0, 1, 1), 0, 0, 0.4, 0.4, seed=808)
    v.col[:] = surface.hexc('#FF8A3D')
    v.col *= (0.6 + 0.4 * surface.smooth(0.2 - np.abs(v.X - 0.2), 0, 0.2))[..., None]
    fv = G.files()
    k.material('opaque', fa['base'], normal=fa['normal'], orm=fa['orm'])
    S = k.atlas('steam', px=512)
    S.add_array('steam', (0, 0, 1, 1), _steam, 'steamv1', seed=3)
    steam = glass.declare(k, 'glass_steam', S, color=(0.80, 0.76, 0.68), rough=0.6)
    bs = next(n for n in steam.node_tree.nodes if n.bl_idname == 'ShaderNodeBsdfPrincipled')
    bs.inputs['Alpha'].default_value = 0.55
    k.material('emit_oven', fv['base'], emit=10.0)
    parts = []
    # façade with the window hole, in two UV regions
    for (a, b, reg) in ((BX0, -2.25, 'wall_a'), (-2.25, BX1, 'wall_b')):
        holes = [(WIN[0], WIN[1], WIN[2], WIN[3])] if b > 0 else []
        for piece in _holed(a, b, 0.0, 6.0, holes):
            g = grid('face', *piece, y=0.0, nx=max(1, int((piece[1] - piece[0]) * 3)), nz=max(1, int((piece[3] - piece[2]) * 3)))
            uv_front(g, A, reg)
            parts.append(g)
    # the lane side wall (faces +x) running back from the corner
    lane = grid('lane', 0.0, 5.5, 0.0, 6.0, y=0.0, nx=10, nz=10)
    geo.move(lane, rot=(0, 0, math.pi / 2))
    geo.move(lane, loc=(BX1, 0.0, 0.0))
    uvl = lane.data.uv_layers[0].data
    for p in lane.data.polygons:
        for li in p.loop_indices:
            c = lane.data.vertices[lane.data.loops[li].vertex_index].co
            uvl[li].uv = A.uv('lane', min(c.y, 5.5), c.z)
    for p in lane.data.polygons:
        pass
    import bmesh
    bm = bmesh.new()
    bm.from_mesh(lane.data)
    for f_ in bm.faces:
        if f_.normal.x < 0:
            f_.normal_flip()
    bm.to_mesh(lane.data)
    bm.free()
    parts.append(lane)
    # window reveal, frame, steamed glass; inside: back wall, counter, the baker's shape
    for (x0, x1, z0, z1) in ((WIN[0] - 0.06, WIN[0], WIN[2], WIN[3]), (WIN[1], WIN[1] + 0.06, WIN[2], WIN[3]),
                             (WIN[0] - 0.06, WIN[1] + 0.06, WIN[3], WIN[3] + 0.06), (WIN[0] - 0.08, WIN[1] + 0.08, WIN[2] - 0.06, WIN[2])):
        fr = slab('frame', x0, x1, -0.03, 0.12, z0, z1, bevel=0.005)
        uv_project(fr, A, 'wood')
        parts.append(fr)
    bar = slab('bar', -0.02, 0.02, 0.05, 0.08, WIN[2], WIN[3])
    uv_project(bar, A, 'wood')
    parts.append(bar)
    glass = slab('steam', WIN[0], WIN[1], 0.08, 0.085, WIN[2], WIN[3], slot='glass_steam')
    uvg = glass.data.uv_layers[0].data
    for p_ in glass.data.polygons:
        for li in p_.loop_indices:
            c = glass.data.vertices[glass.data.loops[li].vertex_index].co
            uvg[li].uv = ((c.x - WIN[0]) / (WIN[1] - WIN[0]), (c.z - WIN[2]) / (WIN[3] - WIN[2]))
    parts.append(glass)
    for o in (grid('inner_back', -1.4, 1.4, 0.0, 3.0, y=1.6, nx=2, nz=2),
              grid('inner_floor', -1.4, 1.4, 0.1, 1.6, y=0.0, nx=2, nz=2)):
        uv_project(o, A, 'inside')
        parts.append(o)
    geo.move(parts[-1], rot=(math.radians(-90), 0, 0), pivot=(0, 0.1, 0.0))
    counter = slab('counter', -1.2, 1.2, 0.6, 1.1, 0.0, 0.95, bevel=0.02)
    uv_project(counter, A, 'wood')
    parts.append(counter)
    baker = geo.blob('baker', 0.3, loc=(0.35, 1.25, 1.35), scale=(0.75, 0.55, 1.6), seed=3, subdiv=2, flatten_base=False)
    head = geo.sphere('baker_head', 0.11, loc=(0.35, 1.25, 1.95), segs=10, rings=8)
    for o in (baker, head):
        uv_project(o, A, 'figure')
        parts.append(o)
    # the oven's stoking hatch in the lane wall, its vents glowing
    hatch = slab('hatch', BX1 - 0.02, BX1 + 0.03, 1.2, 1.8, 0.35, 0.85, bevel=0.01)
    uv_project(hatch, A, 'iron')
    parts.append(hatch)
    for i in range(4):
        vt = slab('vent', BX1 + 0.031, BX1 + 0.034, 1.3 + 0.1 * i, 1.36 + 0.1 * i, 0.68, 0.71, slot='emit_oven')
        geo.uv_fill(vt, (0.2, 0.2, 0.8, 0.8))
        parts.append(vt)
    # the side step (scene (99.5, 0, 2.0)) with flour dust, and the cat's tin dish
    step = slab('step', 0.9, 1.6, -0.8, -0.05, 0.0, 0.16, bevel=0.02)
    uv_project(step, A, 'flour', origin=(0.5, 0, 0))
    parts.append(step)
    dish = geo.lathe('dish', [(0.0, 0.0), (0.06, 0.0), (0.075, 0.025), (0.07, 0.028), (0.0, 0.006)], segs=16,
                     loc=(1.15, -0.4, 0.16), region=A.rect('iron'))
    parts.append(dish)
    # the upper storey: two shuttered windows, a balcony door's iron rail; the shop door; a downpipe
    for wx in (-4.6, -2.4, 0.0):
        sh = slab('up_shutter', wx - 0.42, wx + 0.42, -0.03, 0.05, 3.5, 4.75, bevel=0.006)
        uv_project(sh, A, 'wood')
        sl = slab('up_sill', wx - 0.52, wx + 0.52, -0.08, 0.05, 3.44, 3.5, bevel=0.006)
        uv_project(sl, A, 'lane')
        parts += [sh, sl]
    door = slab('shop_door', -3.4, -2.45, 0.02, 0.1, 0.0, 2.15, bevel=0.01)
    uv_project(door, A, 'wood')
    lin = slab('door_lintel', -3.55, -2.3, -0.03, 0.05, 2.15, 2.35, bevel=0.01)
    uv_project(lin, A, 'lane')
    pipe = geo.cyl('downpipe', 0.045, 0.045, 6.0, loc=(BX1 - 0.12, -0.08, 3.0), segs=10)
    uv_project(pipe, A, 'iron')
    rail = slab('rail', -1.0, 1.0, -0.35, -0.3, 4.9, 4.94)
    uv_project(rail, A, 'iron')
    parts += [door, lin, pipe]
    for i in range(9):
        bar = slab('rail_bar', -0.95 + i * 0.237, -0.94 + i * 0.237, -0.34, -0.31, 3.9, 4.9)
        uv_project(bar, A, 'iron')
        parts.append(bar)
    parts.append(rail)
    bal = slab('balcony', -1.05, 1.05, -0.4, 0.0, 3.84, 3.92, bevel=0.01)
    uv_project(bal, A, 'lane')
    parts.append(bal)
    # the far end of the lane: the gable of a house across it (scene z 12), a dark window
    back = grid('lane_end', BX1 - 0.3, BX1 + 4.5, 0.0, 7.0, y=9.5, nx=6, nz=6)
    uv_project(back, A, 'lane')
    win = slab('lane_end_win', BX1 + 1.2, BX1 + 1.9, 9.44, 9.5, 2.9, 3.9, bevel=0.01)
    uv_project(win, A, 'wood')
    parts += [back, win]
    # eaves and roof line of the corner house
    eave = slab('eave', BX0, BX1 + 0.4, -0.5, 0.0, 6.0, 6.08)
    uv_project(eave, A, 'wood')
    parts.append(eave)
    rf = grid('roof', BX0, BX1 + 0.4, 0.0, 3.2, y=0.0, nx=4, nz=2)
    geo.move(rf, rot=(math.radians(-68), 0, 0))
    geo.move(rf, loc=(0, -0.5, 6.08))
    uv_project(rf, A, 'wood')
    parts.append(rf)
    k.socket('light_bulb', (0.05, 0.3, 1.4), color='#FFD1A0', cd=20.0, radius=4.0)
    return k.merge(parts)


def _steam(size=512, seed=3):
    """Steamed glass: a milky film, a few straight clearer runs where drops slid down, condensation
    heavier at the bottom, a soft wiped patch at hand height."""
    rng = np.random.default_rng(seed)
    yy, xx = np.mgrid[0:size, 0:size].astype(np.float32) / size
    a = 0.8 + 0.12 * (1 - yy)                                   # yy = 0 at the top of the image
    for _ in range(14):
        x = rng.uniform(0.05, 0.95)
        y0 = rng.uniform(0.05, 0.5)
        L = rng.uniform(0.15, 0.5)
        w = rng.uniform(0.0025, 0.004)
        run = np.exp(-((xx - x) / w) ** 2) * (yy > y0) * (yy < y0 + L)
        a -= run * 0.2
    wipe = np.exp(-(((xx - 0.32) / 0.14) ** 2 + ((yy - 0.55) / 0.1) ** 2))
    a -= wipe * 0.18
    a = np.clip(a, 0.4, 1.0)
    img = np.zeros((size, size, 3), np.float32)
    img[:] = surface.hexc('#D9D1BE')
    return img * a[..., None]


def _holed(x0, x1, z0, z1, holes):
    if not holes:
        return [(x0, x1, z0, z1)]
    hx0, hx1, hz0, hz1 = holes[0]
    return [(x0, x1, z0, hz0), (x0, x1, hz1, z1), (x0, hx0, hz0, hz1), (hx1, x1, hz0, hz1)]


# ---------------------------------------------------------------------------------------------
# the street lamp, the cypress, the fig framer, the chairs
# ---------------------------------------------------------------------------------------------

@asset('sat_street_lamp', category='prop_small', layer='play', origin='custom', tags=['light', 'electric', 'enamel', 'kf1'],
       profile='cinematic', notes='origin = the bulb; the arm reaches 0.30 m back to the wall; a moth at the bulb.')
def street_lamp(k):
    at = surface.MapAtlas(k.id + '_atlas', px=512)
    e = at.region('enamel', (0, 0.5, 0.5, 1.0), 0, 0, 0.5, 0.5, seed=901)
    n = e.noise(0.03, 3, salt=1)
    e.col = surface.lerp(surface.hexc('#3E4A44'), surface.hexc('#4A564E'), surface.smooth(n, -0.5, 0.5))
    chips = surface.smooth(e.noise(0.015, 3, salt=2), 0.55, 0.7)
    surface.mark(e, chips, '#2E2D2C', 0.9, rough=0.7)
    e.rough[:] = 0.35 + chips * 0.4
    w = at.region('white', (0.5, 0.5, 1.0, 1.0), 0, 0, 0.5, 0.5, seed=902)
    w.col[:] = surface.hexc('#D3CDC0')
    w.rough[:] = 0.3
    i = at.region('iron', (0.0, 0.0, 0.5, 0.5), 0, 0, 0.5, 0.5, seed=903)
    surface.metal(i, 'iron', tarnish=0.6)
    surface.rust(i, surface.smooth(i.noise(0.03, 3, salt=1), 0.2, 0.7) * 0.7)
    b = at.region('bulb', (0.5, 0.0, 0.75, 0.25), 0, 0, 0.1, 0.1, seed=904)
    b.col[:] = surface.hexc('#FFE8C8')
    mo = at.region('moth', (0.75, 0.0, 1.0, 0.25), 0, 0, 0.1, 0.1, seed=905)
    mo.col[:] = surface.hexc('#8C8371')
    f = at.files()
    k.material('opaque', f['base'], normal=f['normal'], orm=f['orm'])
    k.material('emit_bulb', f['base'], emit=40.0)
    parts = []
    shade = geo.lathe('shade', [(0.03, 0.08), (0.05, 0.075), (0.12, 0.03), (0.17, -0.02), (0.172, -0.03),
                                (0.165, -0.028), (0.115, 0.022), (0.045, 0.066), (0.028, 0.07)], segs=20,
                      region=at.rect('enamel'), close_top=False, close_bottom=False)
    parts.append(shade)
    cap = geo.cyl('cap', 0.03, 0.025, 0.05, loc=(0, 0, 0.1), segs=10)
    uv_project(cap, at, 'iron')
    parts.append(cap)
    bulb = geo.sphere('bulb', 0.03, loc=(0, 0, 0.0), scale=(1, 1, 1.3), segs=12, rings=8, slot='emit_bulb')
    geo.uv_fill(bulb, at.rect('bulb'))
    parts.append(bulb)
    arm = geo.tube('arm', [(0, 0, 0.12), (0, 0.0, 0.25), (0, 0.15, 0.3), (0, 0.3, 0.3)], [0.012] * 4, sides=8)
    uv_project(arm, at, 'iron')
    parts.append(arm)
    plate = geo.box('plate', (0.08, 0.01, 0.16), loc=(0, 0.3, 0.3), bevel=0.003, segs=1)
    uv_project(plate, at, 'iron')
    parts.append(plate)
    wire = geo.tube('wire', [(0, 0.3, 0.38), (0.15, 0.3, 0.6), (0.3, 0.3, 0.9)], [0.004] * 3, sides=5)
    uv_project(wire, at, 'iron')
    parts.append(wire)
    # the moth, a little off the bulb, wings half open
    for s in (-1, 1):
        wing = geo.obj_from_pydata('wing', [(0.09, -0.05, -0.04), (0.09 + s * 0.022, -0.05, -0.03), (0.09 + s * 0.018, -0.052, -0.055)],
                                   [(0, 1, 2) if s > 0 else (0, 2, 1)], smooth=False)
        geo.uv_fill(wing, at.rect('moth'))
        parts.append(wing)
    return k.merge(parts)


@asset('sat_cypress', category='tree', layer='mid', sway='canopy', tags=['tree', 'cypress', 'kf1'], profile='cinematic')
def cypress(k):
    at = k.atlas('sprays', px=1024, masked=True)
    for r in range(2):
        for c in range(2):
            at.add_array('s%d%d' % (r, c), (c / 2, r / 2, (c + 1) / 2, (r + 1) / 2), _flora.spray, 'sprayv2',
                         seed=950 + r * 2 + c, cols=('#3E4A40', '#4A5648', '#34403A'))
    k.material('foliage', at, rough=0.8)
    lobes = []
    for i in range(14):
        z = 0.8 + i * 0.75
        r = 0.85 * math.sin(math.pi * min(1.0, (z + 0.6) / 12.0)) ** 0.8 + 0.12
        lobes.append(((0.03 * math.sin(i * 1.7), 0.0, z), r))
    crown = foliage_cards('crown', lobes, 900, 0.75, seed=7, grid=2)
    k.material('opaque', None, color=(0.12, 0.1, 0.08), rough=0.9)
    trunk = geo.cyl('trunk', 0.18, 0.1, 1.2, loc=(0, 0, 0.6), segs=8)
    geo.uv_fill(trunk, (0, 0, 1, 1))
    return k.merge([crown, trunk])


@asset('sat_fig_branch', category='shrub', layer='fore', sway='canopy', origin='custom', tags=['fig', 'framer', 'kf1'],
       profile='cinematic', notes="Frame A's soft foreground framer (top-left, 7 m from the lens); origin = branch base.")
def fig_branch(k):
    at = k.atlas('leaves', px=1024, masked=True)
    for c in range(4):
        at.add_array('f%d' % c, (c / 4, 0, (c + 1) / 4, 1), _flora.leaves, 'figv1', seed=970 + c, n=4, shape='fig',
                     length=(0.45, 0.6), width=0.95, cols=('#3A4234', '#444C3C', '#30362C'), spread=1.4)
    k.material('foliage', at, rough=0.7)
    rng = k.rng('fig')
    cards = []
    pts = [(-1.6, 0.0, 0.9), (-1.0, 0.0, 0.45), (-0.4, 0.0, 0.1), (0.2, 0.0, -0.1)]
    for i in range(26):
        t = rng.random()
        j = min(int(t * 3), 2)
        a, b = pts[j], pts[j + 1]
        f = t * 3 - j
        p = [a[q] + (b[q] - a[q]) * f for q in range(3)]
        cards.append(dict(pos=(p[0] + rng.gauss(0, 0.15), p[1] + rng.gauss(0, 0.2), p[2] - 0.15 + rng.gauss(0, 0.12)),
                          w=rng.uniform(0.35, 0.5), h=rng.uniform(0.35, 0.5), yaw=rng.uniform(-0.8, 0.8),
                          lean=rng.uniform(-0.6, 0.6), bend=0.1, region=at.uv('f%d' % rng.randrange(4), inset=0.01), segs=2))
    leaves = tuft_cards('fig', cards)
    k.material('opaque', None, color=(0.14, 0.13, 0.12), rough=0.85)
    br = geo.tube('branch', pts, [0.05, 0.04, 0.03, 0.018], sides=7)
    geo.uv_fill(br, (0, 0, 1, 1))
    return k.merge([leaves, br])


@asset('sat_condolence_chairs', category='prop_medium', layer='play', tags=['chair', 'timber', 'funeral', 'kf1'],
       profile='cinematic', notes='six folding chairs stacked after the condolence visits; a stencilled number on each back.')
def condolence_chairs(k):
    at = surface.MapAtlas(k.id + '_atlas', px=1024)
    m = at.region('wood', (0, 0.5, 1, 1), 0, 0, 1.0, 0.5, seed=990)
    surface.timber(m, plank_w=0.06, vertical=False, colors=('#7B766C', '#6E695F', '#4E4A44'), paint='#5D7A8A',
                   paint_left=0.0, salt=1)
    st = at.region('back', (0, 0, 0.5, 0.5), 0, 0, 0.44, 0.22, seed=991)
    surface.timber(st, plank_w=0.07, vertical=False, colors=('#7B766C', '#6E695F', '#4E4A44'), paint='#5D7A8A',
                   paint_left=0.0, salt=2)
    digits = sum(surface.rect_mask(st, 0.16 + 0.05 * i, 0.19 + 0.05 * i, 0.07, 0.15, 0.002) -
                 surface.rect_mask(st, 0.168 + 0.05 * i, 0.182 + 0.05 * i, 0.085, 0.105 + 0.02 * (i % 2), 0.001)
                 for i in range(3))
    surface.mark(st, np.clip(digits, 0, 1) * surface.smooth(st.noise(0.01, 2, salt=3), -0.6, 0.2), '#D3CDC0', 0.7)
    ir = at.region('iron', (0.5, 0, 1, 0.5), 0, 0, 0.3, 0.3, seed=992)
    surface.metal(ir, 'iron', tarnish=0.7)
    f = at.files()
    k.material('opaque', f['base'], normal=f['normal'], orm=f['orm'])
    parts = []
    for c in range(6):
        dz = c * 0.135
        dy = -c * 0.02
        ch = []
        for x in (-0.2, 0.2):
            leg_f = geo.box('leg', (0.03, 0.03, 0.47), loc=(x, -0.18 + dy, 0.235 + dz), bevel=0.004, segs=1)
            geo.move(leg_f, rot=(math.radians(-8), 0, 0), pivot=(x, -0.18 + dy, 0.235 + dz))
            leg_b = geo.box('post', (0.03, 0.03, 0.85), loc=(x, 0.18 + dy, 0.425 + dz), bevel=0.004, segs=1)
            geo.move(leg_b, rot=(math.radians(8), 0, 0), pivot=(x, 0.18 + dy, 0.425 + dz))
            ch += [leg_f, leg_b]
        for s in range(5):
            sl = geo.box('slat', (0.44, 0.06, 0.018), loc=(0, -0.16 + s * 0.075 + dy, 0.46 + dz), bevel=0.003, segs=1)
            ch.append(sl)
        back = geo.box('back', (0.44, 0.02, 0.2), loc=(0, 0.2 + dy, 0.75 + dz), bevel=0.004, segs=1)
        ch.append(back)
        for o in ch:
            if o.name.startswith('back'):
                uv_project(o, at, 'back', origin=(-0.22, 0, 0.65 + dz), wrap=False)
            else:
                uv_project(o, at, 'wood', origin=(c * 0.11, 0, 0))
        parts += ch
    return k.merge(parts)


# ---------------------------------------------------------------------------------------------
# depth: a plane tree in the foreground, an unlit wire lamp over the street, the town behind
# ---------------------------------------------------------------------------------------------

def _plane_bark(m, salt=0):
    """Plane-tree bark: grey-olive outer bark shed in jigsaw patches showing cream and olive under it."""
    s = surface
    ids, f1, f2 = s.cells(m, 0.12, aspect=1.0, salt=salt, rows=False)
    r = s.per_cell(ids, m.seed + salt)
    pal = np.array([s.hexc(c) for c in ('#8C8A7C', '#A8A390', '#7A7D68', '#BDB6A0', '#6E6E60')])
    m.col = pal[(r * len(pal)).astype(int) % len(pal)][ids]
    edge = 1 - s.smooth(f2 - f1, 0.0, 0.01)
    s.mark(m, edge, '#4E4E44', 0.6, hgt=-0.002)
    m.hgt += s.smooth(f2 - f1, 0, 0.03) * 0.003
    s.mark(m, s.smooth(m.noise(0.1, 3, salt=salt + 2), 0.4, 0.8), '#5E6150', 0.4)
    m.rough[:] = 0.85


@asset('sat_plane_fore', category='tree', layer='fore', sway='canopy', tags=['tree', 'plane', 'framer', 'kf1'],
       profile='cinematic', notes='foreground framer at the right: an old plane trunk leaning in, one low branch reaching left.')
def plane_fore(k):
    at = surface.MapAtlas(k.id + '_bark', px=1024)
    m = at.region('bark', (0, 0, 1, 1), 0, 0, 2.2, 2.2, seed=1101)
    _plane_bark(m)
    f = at.files()
    la = k.atlas('leaves', px=1024, masked=True)
    for c in range(4):
        la.add_array('l%d' % c, (c / 4, 0, (c + 1) / 4, 1), _flora.leaves, 'planev1', seed=1110 + c, n=5, shape='fig',
                     length=(0.35, 0.5), width=1.0, cols=('#6A7458', '#748060', '#5E6650', '#7E7E60'), spread=1.6)
    k.material('opaque', f['base'], normal=f['normal'], orm=f['orm'])
    k.material('foliage', la, rough=0.75)
    parts = []
    trunk_pts = [(0.0, 0.0, -0.1), (-0.05, 0.02, 1.5), (-0.18, 0.0, 3.2), (-0.42, -0.05, 4.8), (-0.75, -0.1, 6.5),
                 (-1.0, -0.12, 8.5)]
    trunk = geo.tube('trunk', trunk_pts, [0.36, 0.3, 0.27, 0.24, 0.2, 0.16], sides=14, cap_start=True)
    uv_project(trunk, at, 'bark')
    parts.append(trunk)
    # a root flare and a low branch reaching left over the street
    for a in range(5):
        ang = a * 2 * math.pi / 5 + 0.3
        root = geo.tube('root', [(0, 0, 0.25), (0.35 * math.cos(ang), 0.35 * math.sin(ang), 0.02),
                                 (0.55 * math.cos(ang), 0.55 * math.sin(ang), -0.04)], [0.12, 0.08, 0.04], sides=8)
        uv_project(root, at, 'bark')
        parts.append(root)
    br = [(-0.3, 0.0, 4.2), (-1.4, -0.2, 4.9), (-2.8, -0.3, 5.2), (-4.2, -0.2, 5.1), (-5.4, -0.1, 4.8)]
    branch = geo.tube('branch', br, [0.13, 0.1, 0.07, 0.05, 0.03], sides=10)
    uv_project(branch, at, 'bark')
    parts.append(branch)
    rng = k.rng('plane')
    cards = []
    for i in range(90):
        t = rng.random()
        j = min(int(t * 4), 3)
        a, b = br[j], br[j + 1]
        f_ = t * 4 - j
        p = [a[q] + (b[q] - a[q]) * f_ for q in range(3)]
        cards.append(dict(pos=(p[0] + rng.gauss(0, 0.3), p[1] + rng.gauss(0, 0.4), p[2] - 0.3 + rng.gauss(0, 0.25)),
                          w=rng.uniform(0.3, 0.45), h=rng.uniform(0.3, 0.45), yaw=rng.uniform(-0.9, 0.9),
                          lean=rng.uniform(-0.5, 0.5), bend=0.1, region=la.uv('l%d' % rng.randrange(4), inset=0.01), segs=2))
    for i in range(70):
        p = trunk_pts[-1]
        cards.append(dict(pos=(p[0] + rng.gauss(0, 0.8), p[1] + rng.gauss(0, 0.5), p[2] - 1.0 + rng.gauss(0, 0.8)),
                          w=rng.uniform(0.3, 0.45), h=rng.uniform(0.3, 0.45), yaw=rng.uniform(-0.9, 0.9),
                          lean=rng.uniform(-0.5, 0.5), bend=0.1, region=la.uv('l%d' % rng.randrange(4), inset=0.01), segs=2))
    parts.append(tuft_cards('plane_leaves', cards))
    return k.merge(parts, sink=0.05)


@asset('sat_wire_lamp', category='prop_medium', layer='fore', origin='custom', tags=['wire', 'lamp', 'electric', 'framer', 'kf1'],
       profile='cinematic', notes='origin = the lamp (unlit); the wire spans 15 m across the street near the lens.')
def wire_lamp(k):
    at = surface.MapAtlas(k.id + '_atlas', px=256)
    e = at.region('enamel', (0, 0.5, 1, 1), 0, 0, 0.5, 0.25, seed=1201)
    e.col[:] = surface.hexc('#3E4A44')
    e.col *= (0.85 + 0.15 * e.noise(0.03, 3, salt=1))[..., None]
    e.rough[:] = 0.4
    i = at.region('wire', (0, 0, 1, 0.5), 0, 0, 0.5, 0.25, seed=1202)
    i.col[:] = surface.hexc('#26241F')
    i.rough[:] = 0.6
    f = at.files()
    k.material('opaque', f['base'], normal=f['normal'], orm=f['orm'])
    parts = []
    pts = []
    for t in np.linspace(0, 1, 33):
        x = -8.0 + 15.0 * t
        sag = 0.55 * (1 - (2 * t - 1) ** 2)
        pts.append((x, 0.0, 0.62 - sag + 0.3 * t))
    w = geo.tube('wire', pts, [0.008] * len(pts), sides=5)
    uv_project(w, at, 'wire')
    parts.append(w)
    drop = geo.tube('drop', [(0, 0, 0.1), (0, 0, 0.13)], [0.006, 0.006], sides=5)
    uv_project(drop, at, 'wire')
    shade = geo.lathe('shade', [(0.02, 0.1), (0.04, 0.095), (0.15, 0.03), (0.16, 0.0), (0.15, 0.002), (0.035, 0.085)],
                      segs=18, region=at.rect('enamel'), close_top=False, close_bottom=False)
    bulb = geo.sphere('bulb', 0.03, loc=(0, 0, 0.02), segs=10, rings=6)
    uv_project(bulb, at, 'wire')
    parts += [drop, shade, bulb]
    return k.merge(parts)


@asset('sat_town_layers', category='far_silhouette', layer='distant', origin='custom', tags=['town', 'far', 'kf1'],
       profile='cinematic', notes='origin = scene (105, 0, 0); three layers of the town stepping up the hill behind '
       '(z 26 / 60 / 150), a minaret, chimneys, a few early windows.')
def town_layers(k):
    at = surface.MapAtlas(k.id + '_atlas', px=512)
    w = at.region('wall', (0, 0.5, 0.5, 1), 0, 0, 4, 4, seed=1301)
    w.col = surface.lerp(surface.hexc('#9C968A'), surface.hexc('#8A8478'), surface.smooth(w.noise(0.6, 3, salt=1), -0.5, 0.5))
    w.rough[:] = 0.9
    r = at.region('roof', (0.5, 0.5, 1, 1), 0, 0, 4, 4, seed=1302)
    r.col = surface.lerp(surface.hexc('#6E584C'), surface.hexc('#5E4E44'), surface.smooth(r.noise(0.5, 3, salt=1), -0.5, 0.5))
    r.rough[:] = 0.9
    d = at.region('dark', (0, 0, 0.5, 0.5), 0, 0, 4, 4, seed=1303)
    d.col[:] = surface.hexc('#2A2C30')
    g = at.region('glow', (0.5, 0, 1, 0.5), 0, 0, 4, 4, seed=1304)
    g.col[:] = surface.hexc('#F2D2A6')
    f = at.files()
    k.material('opaque', f['base'], normal=f['normal'], orm=f['orm'])
    k.material('emit_window', f['base'], emit=4.0)
    rng = k.rng('town')
    parts = []
    # (z, base y, rise per metre to the right, x0, x1): houses 3-6 m wide, 2.6-4.5 m tall, set at
    # irregular depths, the roofs stepping up the hill to the right (east)
    layers = [(28.0, 2.5, 0.10, -18, 24), (62.0, 8.0, 0.13, -34, 44), (150.0, 20.0, 0.12, -70, 95)]
    for li, (z, base, rise, x0, x1) in enumerate(layers):
        sc_ = 1 + li * 0.5
        x = x0
        while x < x1:
            wdt = rng.uniform(3.0, 6.0) * sc_
            hgt = rng.uniform(2.6, 4.5) * sc_
            zz = z + rng.uniform(-4, 4) * sc_
            yb = base + max(0.0, x - x0) * rise + rng.uniform(-0.6, 0.6)
            body = slab('house', x, x + wdt, zz, zz + 5 * sc_, yb - 8, yb + hgt)
            uv_project(body, at, 'wall')
            pitch = rng.uniform(0.9, 1.5) * sc_
            roof = geo.obj_from_pydata('roof', [(x - 0.3, zz - 0.4, yb + hgt), (x + wdt + 0.3, zz - 0.4, yb + hgt),
                                               (x + wdt + 0.3, zz + 2.5 * sc_, yb + hgt + pitch),
                                               (x - 0.3, zz + 2.5 * sc_, yb + hgt + pitch)], [(0, 1, 2, 3)], smooth=False)
            uv_project(roof, at, 'roof')
            parts += [body, roof]
            for _ in range(rng.randint(0, 2)):
                wx = x + rng.uniform(0.5, max(0.6, wdt - 1.0))
                wz = yb + rng.uniform(0.6, max(0.7, hgt - 1.2))
                lit = rng.random() < 0.06
                win = slab('win', wx, wx + 0.6 * sc_, zz - 0.05, zz, wz, wz + 0.8 * sc_, slot='emit_window' if lit else 'opaque')
                uv_project(win, at, 'glow' if lit else 'dark')
                parts.append(win)
            if rng.random() < 0.35:
                ch = slab('chimney', x + wdt * 0.7, x + wdt * 0.7 + 0.5 * sc_, zz + 1.0, zz + 1.5, yb + hgt, yb + hgt + 1.6 * sc_)
                uv_project(ch, at, 'wall')
                parts.append(ch)
            x += wdt + rng.uniform(-0.8, 0.6)
    # a slender minaret on the second layer (left of the tower as seen from the street)
    mx, mz, mb = -24.0, 66.0, 7.0
    shaft = geo.cyl('minaret', 1.0, 0.85, 26.0, loc=(mx, mz, mb + 13.0), segs=12)
    bal = geo.cyl('serefe', 1.5, 1.5, 0.5, loc=(mx, mz, mb + 21.0), segs=12)
    cone = geo.cyl('cone', 0.95, 0.02, 5.0, loc=(mx, mz, mb + 28.5), segs=12)
    for o in (shaft, bal, cone):
        uv_project(o, at, 'wall' if o.name != 'cone' else 'roof')
        parts.append(o)
    return k.merge(parts)


@asset('sat_drain', category='prop_small', layer='play', tags=['iron', 'drain', 'kf1'], profile='cinematic',
       notes='a cast-iron grate in the gutter, its bars worn bright on top.')
def drain(k):
    at = surface.MapAtlas(k.id + '_atlas', px=256)
    m = at.region('iron', (0, 0, 1, 1), 0, 0, 0.4, 0.4, seed=1401)
    surface.metal(m, 'iron', tarnish=0.6, polish=surface.smooth(m.noise(0.05, 3, salt=1), 0.2, 0.6) * 0.5)
    surface.rust(m, surface.smooth(m.noise(0.02, 3, salt=2), 0.3, 0.8) * 0.7)
    f = at.files()
    k.material('opaque', f['base'], normal=f['normal'], orm=f['orm'])
    parts = [slab('frame', -0.2, 0.2, -0.15, 0.15, -0.02, 0.0, bevel=0.004)]
    hole = slab('hole', -0.17, 0.17, -0.12, 0.12, -0.08, -0.021)
    parts.append(hole)
    for i in range(7):
        x = -0.15 + i * 0.05
        parts.append(slab('bar', x - 0.008, x + 0.008, -0.12, 0.12, -0.03, 0.004, bevel=0.002))
    for p in parts:
        uv_project(p, at, 'iron')
    return k.merge(parts)
