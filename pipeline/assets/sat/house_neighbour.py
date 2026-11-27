"""sat_house_neighbour: the neighbour's house, grandfather's workshop on its ground floor (KF1).

Origin (custom) = the façade face at the door's centre line, on the street (scene (106.0, 0, 1.10)).
Façade x -3.4..3.6 (scene 102.6..109.6), face at y = 0 (scene z 1.10), front toward -Y.
Ground floor: lime-washed rubble stone 0.6 m thick, a dressed-stone door surround and corner quoins,
the workshop door opening x -0.45..0.75 (1.20 m, scene 105.55..106.75: widened to the right from the brief's 0.90 for the set-3 double door) up to 2.05 with a 0.45 m reveal and a 0.25 m stone
lintel, a hollowed threshold, one worn step (0.16 m; scene z 0.25..0.55). A timber floor band at
2.32..2.44 (upper floor at 2.35). Upper storey: lime-plastered timber frame with two sedir window
openings 0.80 x 1.00 m, sills 2.75 (stone, 0.06 proud): x -1.95..-1.15 (the pool window) and
1.2..2.0 (the shuttered one). Eaves at 4.4 projecting 0.6 with rafter ends; over-and-under clay
tiles with lime-pointed ends; ridge 5.8 at 2.9 behind the face (scene z 4).

Wear with causes, in façade metres: wash flaking at the corners, at hand height beside the door and
round the taper tin; rising damp to 0.4; the soot tongue above the lantern (x -1.4, 1.95..2.9,
widening up); rust bled from the bracket plate and the clock straps; dirt under the sills; a
cement repair; a fallen patch of plaster showing the lath; the ghost of a painted shop sign; a
small İznik-blue house tile; and, on the door surround at 1.05 m, a faint pencil line and an "L"
under the grime (secret 1: a child's height, long ago).
Slots: opaque (ground floor + stone trims), opaque_upper (plaster), opaque_roof (tiles, timber, iron).
"""
import math

from mathutils import Vector, noise

from cozykit import geo, surface
from cozykit.registry import asset

from _sat import displace, grid, slab, uv_front, uv_project

X0, X1 = -3.4, 3.6
DOOR = (-0.45, 0.75, 0.0, 2.05)      # 1.20 m (brief 0.90) for the set-3 double door; left edge kept at the brief's x 105.55
W1 = (-1.95, -1.15, 2.75, 3.75)
W2 = (1.2, 2.0, 2.75, 3.75)
LAMP_X = -1.4
GF_TOP, BAND_TOP, EAVE = 2.32, 2.44, 4.4
RIDGE_Y, RIDGE_Z = 2.9, 5.8
PPM_GF = 1024 / 2.35
PPM_UP = 512.0


def wall_wobble(co):
    """Old walls: low-frequency bulge (<= 8 mm) and a 0.4 degree outward lean at the top."""
    p = Vector((co.x * 0.7, 0.0, co.z * 0.7))
    return (0.0, noise.noise(p) * 0.008 - co.z * 0.007, 0.0)


# ---------------------------------------------------------------------------------------------
# painting
# ---------------------------------------------------------------------------------------------

def paint_ground(cv):
    s = surface
    s.rubble(cv, size_m=0.21, mortar_m=0.014, relief=0.006, aspect=1.7, salt=1)
    # dressed stone: door surround and corner quoins (alternating blocks), less washed
    dressed = 0
    z = 0.0
    i = 0
    while z < GF_TOP:
        hgt = 0.30 if i % 2 == 0 else 0.26
        w = 0.24 if i % 2 == 0 else 0.17
        for x0, x1 in ((DOOR[0] - w, DOOR[0]), (DOOR[1], DOOR[1] + w), (X0, X0 + w + 0.08), (X1 - w - 0.08, X1)):
            if z >= DOOR[3] - 0.01 and x1 > DOOR[0] - 0.3 and x0 < DOOR[1] + 0.3:
                continue
            blk = s.rect_mask(cv, x0 + 0.008, x1 - 0.008, z + 0.008, z + hgt - 0.008, soft=0.003)
            dressed = dressed + blk
        z += hgt
        i += 1
    dressed = (dressed > 0.5).astype('float32') * 1.0
    dressed = s.blur(dressed, 1.0)
    tool = cv.noise(0.01, 2, salt=7)
    stone = s.lerp(s.hexc('#8E8576'), s.hexc('#9C9486'), s.smooth(cv.noise(0.2, 3, salt=8), -0.5, 0.6))
    cv.col = s.lerp(cv.col, stone * (1 + 0.04 * tool[..., None]), dressed)
    cv.hgt = cv.hgt * (1 - dressed) + dressed * (0.006 + tool * 0.0008)
    # flaking: corners, hand height beside the door, the taper tin, the foot of the wall
    corner = s.smooth(0.5 - (cv.X - X0), 0.0, 0.4) + s.smooth(0.5 - (X1 - cv.X), 0.0, 0.4)
    hands = s.smooth(0.35 - abs(cv.Y - 1.05), 0.0, 0.2) * (s.smooth(1.15 - abs(cv.X - 0.15), 0.0, 0.5)) * (abs(cv.X - 0.15) > 0.55)
    tin = s.smooth(0.3 - ((cv.X + 1.8) ** 2 + ((cv.Y - 1.0) * 0.8) ** 2) ** 0.5, 0.0, 0.2)
    foot = s.smooth(0.25 - cv.Y, 0.0, 0.25)
    flake = corner * 0.7 + hands * 0.55 + tin * 0.5 + foot * 0.45
    # plaster over the rubble, fallen at the foot, at the corners and at two old wounds
    foot = s.smooth(0.32 + cv.noise(0.3, 3, salt=21) * 0.16 - cv.Y, 0.0, 0.06)
    wounds = foot + corner * 0.6 * s.smooth(cv.noise(0.25, 3, salt=22), 0.2, 0.5) \
        + s.smooth(0.16 - ((cv.X - 2.95) ** 2 + ((cv.Y - 1.25) * 1.4) ** 2) ** 0.5 + cv.noise(0.08, 3, salt=23) * 0.06, 0, 0.03) \
        + s.smooth(0.2 - ((cv.X + 2.55) ** 2 + ((cv.Y - 0.85) * 1.2) ** 2) ** 0.5 + cv.noise(0.08, 3, salt=24) * 0.08, 0, 0.04)
    hard = s.plaster_over(cv, wounds * (1 - dressed), salt=25)
    # the patch where a sign used to hang: newer, whiter plaster with four plug holes
    sp = s.rect_mask(cv, -3.0, -2.35, 1.42, 1.82, soft=0.01)
    s.mark(cv, sp, '#D3CEC2', 0.9, hgt=0.001)
    for (hx, hz) in ((-2.95, 1.47), (-2.4, 1.47), (-2.95, 1.77), (-2.4, 1.77)):
        s.mark(cv, s.disc_mask(cv, hx, hz, 0.006, 0.002), '#3A3634', 0.9, hgt=-0.003)
    keep = s.lime_wash(cv, cover=0.95, flake=flake * 0.6, salt=2, stone_show=0.0)
    # rain from the clock: a grey streak under it down to the lintel
    s.stain(cv, -0.9, -0.7, 2.3, 0.7, color='#8C887E', strength=0.45, salt=26)
    # the surround keeps less wash: the stone frame reads
    cv.col = s.lerp(cv.col, stone * 0.97, dressed * (1 - s.smooth(cv.noise(0.15, 3, salt=9), -0.2, 0.5)) * 0.55)
    s.damp(cv, height=0.4, salt=3)
    # hand grime beside the door (right, the latch side) and round the tin
    grime = s.smooth(0.25 - abs(cv.Y - 1.05), 0.0, 0.22) * s.smooth(0.42 - abs(cv.X - 0.95), 0.0, 0.25)
    s.mark(cv, grime * (0.6 + 0.4 * cv.noise(0.03, 3, salt=10)), '#8A8274', 0.45, rough=0.7)
    s.mark(cv, tin * 0.7, '#9A9080', 0.35)
    # the soot tongue over the lantern (continues on the upper storey)
    s.soot(cv, LAMP_X, 1.95, 2.9, w0=0.1, w1=0.5, strength=0.82, salt=4)
    # rust bled from the bracket plate (plate 1.98..2.24 at x -1.4)
    s.stain(cv, LAMP_X - 0.02, LAMP_X + 0.02, 1.98, 0.55, color='#7A5240', strength=0.55, salt=5)
    # nail holes and old fixings with rust halos; a cement repair (greyer, smoother)
    rng = k_rng(cv, 3)
    for (x, z) in ((-2.6, 1.7), (-2.9, 0.9), (1.4, 1.95), (2.7, 1.4), (-0.9, 1.75), (3.1, 0.7), (-1.83, 1.13)):
        d = s.disc_mask(cv, x, z, 0.006, 0.002)
        h = s.disc_mask(cv, x, z + -0.02, 0.03, 0.03) * 0.5
        s.mark(cv, h, '#7A5240', 0.35)
        s.mark(cv, d, '#2A2624', 0.9, hgt=-0.003)
    rep = s.rect_mask(cv, 2.2, 2.75, 0.35, 0.72, soft=0.03) * s.smooth(cv.noise(0.08, 3, salt=11), -0.6, 0.2)
    s.mark(cv, rep, '#A9A79F', 0.85, rough=0.8, hgt=0.002)
    # the house tile (aged İznik cobalt-turquoise on cream, crazed), right of the door at 1.85
    tx, tz = 1.3, 1.86
    t = s.rect_mask(cv, tx - 0.07, tx + 0.07, tz - 0.07, tz + 0.07, soft=0.002)
    s.mark(cv, t, '#D3CBBB', 1.0, rough=0.25, hgt=0.006)
    ring = s.disc_mask(cv, tx, tz, 0.055, 0.003) - s.disc_mask(cv, tx, tz, 0.045, 0.003)
    petals = sum(s.disc_mask(cv, tx + 0.028 * math.cos(a), tz + 0.028 * math.sin(a), 0.013, 0.003)
                 for a in [i * math.pi / 3 for i in range(6)])
    corner_t = sum(s.disc_mask(cv, tx + sx * 0.062, tz + sz * 0.062, 0.02, 0.003) for sx in (-1, 1) for sz in (-1, 1))
    s.mark(cv, (ring + petals * 0.9 + corner_t) * t, '#3D6680', 0.9)
    s.mark(cv, s.disc_mask(cv, tx, tz, 0.012, 0.002), '#5E7A6E', 0.8)
    craze = s.smooth(abs(cv.noise(0.012, 2, salt=12)), 0.0, 0.05)
    s.mark(cv, (1 - craze) * t * 0.5, '#6F6A60', 0.4)
    chip = s.disc_mask(cv, tx + 0.06, tz - 0.06, 0.018, 0.004)
    s.mark(cv, chip, '#9C9486', 1.0, rough=0.85)
    # secret 1: a pencil line and an "L" on the door surround at 1.05 m, under the grime
    px = DOOR[1] + 0.03
    pen = s.line_mask(cv, [(px, 1.05), (px + 0.11, 1.052)], 0.0022)
    pen = pen + s.line_mask(cv, [(px + 0.125, 1.075), (px + 0.125, 1.045), (px + 0.142, 1.045)], 0.0018)
    s.mark(cv, pen, '#56524C', 0.42)
    return keep


def k_rng(cv, salt):
    import random
    return random.Random(cv.seed * 31 + salt)


def paint_upper(cv):
    s = surface
    n = cv.noise(0.5, 4, salt=1)
    cv.col[:] = s.hexc('#B9B3A6')
    cv.hgt += n * 0.0015 + cv.noise(0.04, 3, salt=2) * 0.0005
    # the timber frame under the plaster: posts, a mid rail, braces -> hairline cracks and a ridge
    frame = 0
    for x in (-3.35, -2.4, -1.55, -0.55, 0.45, 1.05, 2.15, 2.95, 3.55):
        frame = frame + s.line_mask(cv, [(x, 2.44), (x + 0.004, 4.4)], 0.1, soft=0.2)
    frame = frame + s.line_mask(cv, [(-3.4, 3.2), (3.6, 3.21)], 0.08, soft=0.2)
    for (a, b) in (((-3.35, 2.5), (-2.4, 3.2)), ((2.15, 3.2), (2.95, 4.35)), ((-0.55, 2.5), (0.45, 3.2))):
        frame = frame + s.line_mask(cv, [a, b], 0.08, soft=0.2)
    frame = surface.smooth(frame, 0.0, 1.0)
    cv.hgt += frame * 0.0006
    crack = s.smooth(frame, 0.5, 0.95) * s.smooth(cv.noise(0.06, 3, salt=3), 0.1, 0.4)
    corner = s.smooth(0.6 - (cv.X - X0), 0.0, 0.5) + s.smooth(0.6 - (X1 - cv.X), 0.0, 0.5)
    eave = s.smooth(cv.Y - 4.05, 0.0, 0.3)
    s.lime_wash(cv, colors=('#D6D0C3', '#CFC8B8', '#C9CCC8'), cover=0.95, flake=corner * 0.6 + eave * 0.35 + crack * 0.5,
                salt=4, stone_show=0.1)
    s.mark(cv, crack, '#8E8576', 0.25, hgt=-0.0005)
    # a fallen patch: lath and the old plaster edge (outside the pool, upper right)
    patch = s.rect_mask(cv, 2.55, 3.05, 3.85, 4.2, soft=0.04) * s.smooth(cv.noise(0.08, 3, salt=5), -0.4, 0.3)
    lath = (abs(((cv.Y - 3.85) / 0.035) % 1.0 - 0.5) < 0.32).astype('float32')
    s.mark(cv, patch, '#5E5850', 1.0, hgt=-0.006)
    s.mark(cv, patch * lath, '#7B766C', 0.9, hgt=0.003)
    # window surrounds: an old painted border, sage, worn to the plaster
    for (x0, x1, z0, z1) in (W1, W2):
        outer = s.rect_mask(cv, x0 - 0.07, x1 + 0.07, z0 - 0.03, z1 + 0.07, soft=0.004)
        inner = s.rect_mask(cv, x0, x1, z0, z1, soft=0.002)
        border = outer * (1 - inner) * s.smooth(cv.noise(0.05, 3, salt=6), -0.55, 0.2)
        s.mark(cv, border, '#6C7563', 0.6, rough=0.8, hgt=0.0005)
        # dirt washed down from the sill
        s.stain(cv, x0 - 0.05, x1 + 0.05, z0 - 0.06, 0.25, color='#8A8578', strength=0.35, salt=int(x0 * 10) + 20)
    # soot (continuing from the ground floor) and rust under the clock straps
    s.soot(cv, LAMP_X, 1.95, 2.9, w0=0.1, w1=0.5, strength=0.82, salt=4)
    for x in (-0.95, -0.65):
        s.stain(cv, x - 0.01, x + 0.01, 2.72, 0.3, color='#7A5240', strength=0.5, salt=int(x * 100))
    # rain-dark band under the eaves with streaks; streaks under the cable insulators
    s.mark(cv, s.smooth(cv.Y - 4.15, 0.0, 0.25) * (0.6 + 0.4 * cv.noise(0.05, 3, salt=7)), '#8C887E', 0.45)
    for x in (-2.9, -0.2, 2.5):
        s.stain(cv, x - 0.01, x + 0.01, 4.12, 0.5, color='#7A5240', strength=0.3, salt=int(x * 10) + 40)
    # the ghost of a painted shop sign over the workshop (illegible, faded to almost nothing)
    rng = k_rng(cv, 9)
    gx = -0.3
    ghost = 0
    while gx < 1.0:
        w = rng.uniform(0.06, 0.11)
        sh = rng.choice(['bar', 'arc', 'two'])
        if sh == 'bar':
            ghost = ghost + s.rect_mask(cv, gx, gx + 0.022, 2.5, 2.68, soft=0.004)
            ghost = ghost + s.rect_mask(cv, gx, gx + w, 2.66 if rng.random() < 0.5 else 2.5, 2.68 if rng.random() < 0.5 else 2.52, soft=0.004)
        elif sh == 'arc':
            ghost = ghost + s.disc_mask(cv, gx + w / 2, 2.59, w / 2, 0.01) - s.disc_mask(cv, gx + w / 2, 2.59, w / 2 - 0.02, 0.01)
        else:
            ghost = ghost + s.rect_mask(cv, gx, gx + 0.02, 2.5, 2.68, soft=0.004) + s.rect_mask(cv, gx + w - 0.02, gx + w, 2.5, 2.68, soft=0.004)
        gx += w + rng.uniform(0.03, 0.06)
    ghost = surface.smooth(ghost, 0.2, 0.8) * s.smooth(cv.noise(0.04, 3, salt=10), -0.5, 0.4)
    s.mark(cv, ghost, '#4A5560', 0.22)


def paint_trims(cv):
    """Stone trims canvas (2.0 x 2.35 m): lintel, sills, threshold, step, jamb, soffit."""
    s = surface
    n = cv.noise(0.3, 4, salt=1)
    cv.col = s.lerp(s.hexc('#8E8576'), s.hexc('#A39B8C'), s.smooth(n, -0.6, 0.7))
    tool = cv.noise(0.008, 2, salt=2)
    cv.hgt += tool * 0.0007 + n * 0.002
    cv.col *= (1 + 0.04 * tool)[..., None]
    lich = s.smooth(cv.noise(0.05, 4, salt=3), 0.45, 0.8)
    s.mark(cv, lich, '#8C8C78', 0.4)
    cv.rough[:] = 0.84 + 0.04 * tool
    # the step's tread region (x 0..1.4, y 0..0.85): polished and dished by feet in the middle
    step = s.rect_mask(cv, 0.0, 1.4, 0.0, 0.85, soft=0.01)
    walk = step * s.smooth(0.5 - abs(cv.X - 0.75), 0.0, 0.45) * s.smooth(0.45 - abs(cv.Y - 0.42), 0.0, 0.4)
    s.mark(cv, walk, '#7C766B', 0.45, rough=0.5)
    cv.ao *= 1 - step * 0.0
    # rust ring of the old door stop on the threshold
    s.mark(cv, s.disc_mask(cv, 1.62, 0.6, 0.012, 0.003), '#7A5240', 0.7)


def paint_reveal(cv):
    s = surface
    s.rubble(cv, size_m=0.2, mortar_m=0.016, relief=0.01, aspect=1.4, salt=21)
    s.lime_wash(cv, cover=0.8, flake=s.smooth(0.3 - cv.X, 0, 0.3) * 0.4 + s.smooth(0.25 - abs(cv.Y - 1.0), 0, 0.2) * 0.5,
                salt=22)
    s.damp(cv, 0.35, salt=23)
    s.soot(cv, 0.2, 1.9, 2.05, w0=0.2, w1=0.3, strength=0.2, salt=24)


def paint_roof(cv):
    """Over-and-under clay tiles: pans and covers every 0.2 m, courses every 0.38 m (s up the slope)."""
    s = surface
    col_i = (cv.X / 0.2).astype(int)
    row_i = (cv.Y / 0.38).astype(int)
    key = col_i * 131 + row_i * 7
    rng = surface.np.random.default_rng(cv.seed)
    r = rng.random(4096).astype('float32')
    rr = r[key % 4096]
    rr2 = r[(key * 7 + 3) % 4096]
    base = s.lerp(s.hexc('#94705F'), s.hexc('#8A6254'), rr)
    base = s.lerp(base, s.hexc('#7E726A'), (rr2 > 0.8) * 0.6)        # a few old grey replacements
    fu = (cv.X / 0.2) % 1.0
    fv = (cv.Y / 0.38) % 1.0
    cover = (col_i % 2 == 1)
    edge = s.smooth(fv, 0.0, 0.08)                                     # the lower lip of each tile
    shade = 0.75 + 0.25 * s.smooth(fv, 0.0, 0.5)
    n = cv.noise(0.05, 3, salt=2)
    cv.col = base * (shade * (0.95 + 0.08 * n))[..., None]
    cv.col = s.lerp(cv.col, s.hexc('#2E2A28'), (1 - edge) * 0.7)
    lich = s.smooth(cv.noise(0.12, 4, salt=3), 0.35, 0.75) * (0.5 + 0.5 * cover)
    s.mark(cv, lich, '#8E8C7A', 0.55)
    dark = s.smooth(cv.noise(0.4, 3, salt=4), 0.2, 0.8)
    s.mark(cv, dark, '#4E4642', 0.35)
    cv.hgt += n * 0.001 + edge * 0.003
    cv.rough[:] = 0.86


def paint_timber(cv):
    s = surface
    s.timber(cv, plank_w=0.11, vertical=False, colors=('#7B766C', '#6E695F', '#4E4A44'), paint='#5D7A8A',
             paint_left=0.15, salt=1)
    s.mark(cv, s.smooth(cv.noise(0.2, 3, salt=2), 0.3, 0.8), '#3E3A36', 0.35)


def paint_iron(cv):
    s = surface
    s.metal(cv, 'iron', tarnish=0.6)
    s.rust(cv, s.smooth(cv.noise(0.02, 3, salt=1), 0.2, 0.8) * 0.7)
    # porcelain (insulators) at the right half
    por = s.smooth(cv.X - 0.5, 0, 0.01)
    s.mark(cv, por, '#C9C4B8', 1.0, rough=0.3)
    cv.metal *= 1 - por
    # cable (black rubber, cracked) at the top
    cab = s.smooth(cv.Y - 0.8, 0, 0.01) * (1 - por)
    s.mark(cv, cab, '#24221F', 1.0, rough=0.7)
    cv.metal *= 1 - cab


# ---------------------------------------------------------------------------------------------
# geometry
# ---------------------------------------------------------------------------------------------

def panel(name, x0, x1, z0, z1, at, region, slot, y=0.0, dens=6.0):
    nx = max(1, int(round((x1 - x0) * dens)))
    nz = max(1, int(round((z1 - z0) * dens)))
    g = grid(name, x0, x1, z0, z1, y=y, nx=nx, nz=nz, slot=slot)
    uv_front(g, at, region)
    displace(g, wall_wobble)
    return g


def holed(name, x0, x1, z0, z1, hole, at, region, slot):
    hx0, hx1, hz0, hz1 = hole
    out = []
    if hz0 > z0:
        out.append(panel(name + '_b', x0, x1, z0, hz0, at, region, slot))
    if z1 > hz1:
        out.append(panel(name + '_t', x0, x1, hz1, z1, at, region, slot))
    if hx0 > x0:
        out.append(panel(name + '_l', x0, hx0, hz0, hz1, at, region, slot))
    if x1 > hx1:
        out.append(panel(name + '_r', hx1, x1, hz0, hz1, at, region, slot))
    return out


def reveal(name, x, z0, z1, depth, facing, at, region, slot, y0=0.0):
    """Inner side of an opening at x (facing +1 = faces +x), from the face y0 to y0 + depth."""
    v = [(x, y0, z0), (x, y0 + depth, z0), (x, y0 + depth, z1), (x, y0, z1)]
    f = [(0, 1, 2, 3)] if facing > 0 else [(3, 2, 1, 0)]
    ob = geo.obj_from_pydata(name, v, f, slot=slot, smooth=False)
    uv = ob.data.uv_layers[0].data
    for li, vi in enumerate(ob.data.polygons[0].vertices):
        c = ob.data.vertices[vi].co
        uv[ob.data.polygons[0].loop_indices[li]].uv = at.uv(region, min(c.y, at.frames[region][2] - 1e-3), c.z if 'ceil' not in name else c.x)
    return ob


def horiz(name, x0, x1, y0, y1, z, up, at, region, slot):
    v = [(x0, y0, z), (x1, y0, z), (x1, y1, z), (x0, y1, z)]
    f = [(0, 1, 2, 3)] if up else [(3, 2, 1, 0)]
    ob = geo.obj_from_pydata(name, v, f, slot=slot, smooth=False)
    uv_project(ob, at, region)
    return ob


def stone_block(name, x0, x1, y0, y1, z0, z1, dish, at, region, slot='opaque', nx=10, ny=6):
    """A block whose top is dished by wear (feet), sides plain; UVs by metric projection."""
    parts = []
    top = grid(name + '_top', x0, x1, y0, y1, y=0.0, nx=nx, ny=0, slot=slot) if False else None
    verts, faces = [], []
    xs = [x0 + (x1 - x0) * i / nx for i in range(nx + 1)]
    ys = [y0 + (y1 - y0) * j / ny for j in range(ny + 1)]
    for y in ys:
        for x in xs:
            u = (x - (x0 + x1) / 2) / ((x1 - x0) / 2)
            w = (y - (y0 + y1) / 2) / ((y1 - y0) / 2)
            d = dish * max(0.0, 1 - u * u) * max(0.0, 1 - w * w)
            verts.append((x, y, z1 - d))
    for j in range(ny):
        for i in range(nx):
            a = j * (nx + 1) + i
            faces.append((a, a + 1, a + nx + 2, a + nx + 1))
    t = geo.obj_from_pydata(name + '_top', verts, faces, slot=slot, smooth=True)
    uv_project(t, at, region)
    parts.append(t)
    body = slab(name + '_body', x0, x1, y0, y1, z0, z1 - 0.002, slot=slot, bevel=0.008)
    uv_project(body, at, region)
    # remove the body's top face is not needed: the dished top sits on it (min 2 mm below edge)
    parts.append(body)
    return parts


def roof(at, slot):
    """Front slope (eave y -0.6, z 4.4 -> ridge y 2.9, z 5.8) and back slope, corrugated tiles."""
    parts = []
    ey, ez = -0.6, EAVE
    L = math.hypot(RIDGE_Y - ey, RIDGE_Z - ez)
    dy, dz = (RIDGE_Y - ey) / L, (RIDGE_Z - ez) / L
    nx, ns = 144, 40
    xa, xb = X0 - 0.15, X1 + 0.15
    for side in (0, 1):
        verts, faces, uvs = [], [], []
        for j in range(ns + 1):
            s = L * j / ns
            for i in range(nx + 1):
                x = xa + (xb - xa) * i / nx
                ph = ((x - xa) / 0.2) % 2.0
                cover = ph >= 1.0
                prof = math.sin(math.pi * (ph % 1.0))
                h = (0.045 * prof ** 0.7) if cover else (-0.018 * prof)
                lip = 0.012 * ((s / 0.38) % 1.0)
                hh = h + lip
                if side == 0:
                    p = (x, ey + dy * s - dz * hh * 0.0, ez + dz * s + hh)
                else:
                    p = (x, RIDGE_Y + (RIDGE_Y - ey) * 0.0 + dy * s * 1.0 + 0.0, RIDGE_Z - dz * s + hh)
                verts.append(p)
                uvs.append(None)
        for j in range(ns):
            for i in range(nx):
                a = j * (nx + 1) + i
                f = (a, a + 1, a + nx + 2, a + nx + 1)
                faces.append(f if side == 0 else tuple(reversed(f)))
        ob = geo.obj_from_pydata('roof%d' % side, verts, faces, slot=slot, smooth=True)
        uvl = ob.data.uv_layers[0].data
        for p in ob.data.polygons:
            for li in p.loop_indices:
                vi = ob.data.loops[li].vertex_index
                j, i = divmod(vi, nx + 1)
                x = xa + (xb - xa) * i / nx
                s = L * j / ns
                fr = at.frames['tiles']
                uvl[li].uv = at.uv('tiles', fr[0] + (x - fr[0]) % fr[2], fr[1] + s % fr[3])
        parts.append(ob)
    # lime-pointed tile ends along the eave: a half-disc of mortar in every cover
    x = xa + 0.2
    rng = __import__('random').Random(5)
    while x < xb - 0.1:
        if rng.random() < 0.85:
            dz = rng.uniform(-0.015, 0.03)
            r_ = rng.uniform(0.05, 0.07)
            cap = geo.half_disc('tile_end', r_, 0.02, (x + 0.1 + rng.uniform(-0.02, 0.02), ey - 0.005 - rng.uniform(0, 0.05),
                                                     ez + dz), slot=slot, segs=8)
            geo.move(cap, rot=(0, rng.uniform(-0.12, 0.12), 0), pivot=(x + 0.1, ey, ez))
            uv_project(cap, at, 'tiles', origin=(0, 0, 0))
            parts.append(cap)
        x += 0.4
    # ridge: a row of cover tiles
    rid = geo.cyl('ridge', 0.09, 0.09, xb - xa, loc=((xa + xb) / 2, RIDGE_Y, RIDGE_Z + 0.02), segs=10,
                  rot=(0, math.pi / 2, 0))
    uv_project(rid, at, 'tiles')
    parts.append(rid)
    return parts


@asset('sat_house_neighbour', category='building', layer='play', origin='custom', profile='cinematic',
       tags=['lime', 'stone', 'timber', 'tile', 'house', 'kf1'],
       size_reason='three 2048 atlases (ground floor ~436 px/m, upper ~512 px/m, roof and timber): the hero wall of KF1',
       notes='origin = façade face at the door centre line, ground. Openings on the KF1 anchors.')
def house_neighbour(k):
    import numpy as np  # noqa: F401
    # --- atlas A: ground floor + trims -------------------------------------------------------
    A = surface.MapAtlas(k.id + '_gf', px=2048, normal_strength=0.6)
    cv = A.canvas(X0, 0.0, X1 - X0, 2.35, PPM_GF, seed=101)
    paint_ground(cv)
    A.blit('p1', 0.0, 0.5, cv, X0, 0.0, -1.6 - X0, 2.35)
    A.blit('p4', 0.384, 0.5, cv, 1.9, 0.0, X1 - 1.9, 2.35)
    A.blit('p2', 0.0, 0.0, cv, -1.6, 0.0, DOOR[0] + 1.6, 2.35)
    A.blit('p3', 0.215, 0.0, cv, DOOR[1], 0.0, 1.9 - DOOR[1], 2.35)
    tr = A.canvas(0.0, 0.0, 2.0, 2.35, PPM_GF, seed=102)
    paint_trims(tr)
    A.blit('trim', 0.56, 0.0, tr, 0.0, 0.0, 2.0, 2.35)
    rv = A.canvas(0.0, 0.0, 0.6, 2.35, PPM_GF, seed=103)
    paint_reveal(rv)
    A.blit('reveal', 0.75, 0.5, rv, 0.0, 0.0, 0.6, 2.35)
    fa = A.files()
    # --- atlas B: upper storey ---------------------------------------------------------------
    B = surface.MapAtlas(k.id + '_up', px=2048)
    cu = B.canvas(X0, BAND_TOP, X1 - X0, EAVE - BAND_TOP, PPM_UP, seed=201)
    paint_upper(cu)
    B.blit('u1', 0.0, 0.5, cu, X0, BAND_TOP, 3.5, EAVE - BAND_TOP)
    B.blit('u2', 0.0, 0.0, cu, X0 + 3.5, BAND_TOP, 3.5, EAVE - BAND_TOP)
    cr = B.canvas(0.0, 0.0, 0.4, 1.0, PPM_UP, seed=202)
    paint_upper(cr) if False else None
    surface.lime_wash(cr, cover=0.9, salt=7, stone_show=0.0)
    surface.mark(cr, surface.smooth(cr.noise(0.1, 3, salt=8), 0.3, 0.8), '#9C968A', 0.3)
    B.blit('ureveal', 0.88, 0.5, cr, 0.0, 0.0, 0.4, 1.0)
    fb = B.files()
    # --- atlas C: roof tiles, timber, iron ---------------------------------------------------
    C = surface.MapAtlas(k.id + '_roof', px=2048)
    ct = C.canvas(0.0, 0.0, 7.4, 3.8, 270.0, seed=301)
    paint_roof(ct)
    C.blit('tiles', 0.0, 0.49, ct, 0.0, 0.0, 7.4, 3.8)
    cw = C.canvas(0.0, 0.0, 4.0, 0.95, 512.0, seed=302)
    paint_timber(cw)
    C.blit('timber', 0.0, 0.0, cw, 0.0, 0.0, 4.0, 0.95)
    ci = C.canvas(0.0, 0.0, 1.0, 1.0, 256.0, seed=303)
    paint_iron(ci)
    C.blit('iron', 0.0, 0.25, ci, 0.0, 0.0, 1.0, 0.9)
    fc = C.files()
    k.material('opaque', fa['base'], normal=fa['normal'], orm=fa['orm'])
    k.material('opaque_upper', fb['base'], normal=fb['normal'], orm=fb['orm'])
    k.material('opaque_roof', fc['base'], normal=fc['normal'], orm=fc['orm'])
    G, U, R = 'opaque', 'opaque_upper', 'opaque_roof'
    parts = []
    # ground floor face
    parts.append(panel('p1', X0, -1.6, 0.0, GF_TOP, A, 'p1', G))
    parts.append(panel('p2', -1.6, DOOR[0], 0.0, GF_TOP, A, 'p2', G))
    parts.append(panel('p3', DOOR[1], 1.9, 0.0, GF_TOP, A, 'p3', G))
    parts.append(panel('p4', 1.9, X1, 0.0, GF_TOP, A, 'p4', G))
    # door reveal (0.45 deep), soffit, lintel, threshold, step
    parts.append(reveal('jamb_r', DOOR[1], 0.0, DOOR[3], 0.45, -1, A, 'reveal', G))
    parts.append(reveal('jamb_l', DOOR[0], 0.0, DOOR[3], 0.45, +1, A, 'reveal', G))
    parts.append(horiz('soffit', DOOR[0], DOOR[1], 0.0, 0.45, DOOR[3], False, A, 'reveal', G))
    lin = slab('lintel', DOOR[0] - 0.12, DOOR[1] + 0.12, -0.02, 0.45, DOOR[3], DOOR[3] + 0.25, slot=G, bevel=0.012)
    geo.wonk(lin, 0.003, 4.0, seed=3, sag=0.006)
    uv_project(lin, A, 'trim', origin=(-1.0, 0, -1.2))
    parts.append(lin)
    parts += stone_block('threshold', DOOR[0] - 0.02, DOOR[1] + 0.02, 0.0, 0.45, -0.02, 0.035, 0.012, A, 'trim', G)
    parts += stone_block('step', -0.55, 0.85, -0.85, -0.02, -0.02, 0.16, 0.018, A, 'trim', G, nx=14, ny=8)
    # floor band (timber beam face) and the side returns
    band = slab('band', X0 - 0.02, X1 + 0.02, -0.035, 0.1, GF_TOP, BAND_TOP, slot=R, bevel=0.01)
    geo.wonk(band, 0.004, 1.0, seed=4, sag=0.01)
    uv_project(band, C, 'timber')
    parts.append(band)
    for x, f in ((X0, -1), (X1, 1)):
        side = geo.obj_from_pydata('return', [(x, 0, 0), (x, 0.6, 0), (x, 0.6, EAVE), (x, 0, EAVE)],
                                   [(0, 1, 2, 3)] if f < 0 else [(3, 2, 1, 0)], slot=G, smooth=False)
        uv_project(side, A, 'reveal')
        parts.append(side)
    # upper storey with the two openings
    parts += holed('u1', X0, X0 + 3.5, BAND_TOP, EAVE, W1, B, 'u1', U)
    parts += holed('u2', X0 + 3.5, X1, BAND_TOP, EAVE, W2, B, 'u2', U)
    for (x0, x1, z0, z1) in (W1, W2):
        parts.append(reveal('wj_l', x0, z0, z1, 0.2, +1, B, 'ureveal', U))
        parts.append(reveal('wj_r', x1, z0, z1, 0.2, -1, B, 'ureveal', U))
        parts.append(horiz('w_head', x0, x1, 0.0, 0.2, z1, False, B, 'ureveal', U))
        sill = slab('sill', x0 - 0.1, x1 + 0.1, -0.06, 0.2, z0 - 0.06, z0, slot=G, bevel=0.008)
        geo.wonk(sill, 0.002, 5.0, seed=int(x0 * 10))
        uv_project(sill, A, 'trim', origin=(-0.5, 0, -1.5))
        parts.append(sill)
        lt = slab('w_lintel', x0 - 0.12, x1 + 0.12, -0.012, 0.2, z1, z1 + 0.11, slot=R, bevel=0.008)
        geo.wonk(lt, 0.003, 3.0, seed=int(x1 * 10), sag=0.008)
        uv_project(lt, C, 'timber', origin=(-1.5, 0, 0))
        parts.append(lt)
    # eaves: soffit board, rafter ends, fascia-less tile edge
    board = slab('eave_board', X0 - 0.15, X1 + 0.15, -0.6, 0.0, EAVE - 0.03, EAVE, slot=R)
    fascia = slab('fascia', X0 - 0.15, X1 + 0.15, -0.64, -0.58, EAVE - 0.12, EAVE + 0.02, slot=R, bevel=0.01)
    geo.wonk(fascia, 0.008, 1.2, seed=9, sag=0.02)
    uv_project(fascia, C, 'timber')
    parts.append(fascia)
    uv_project(board, C, 'timber')
    parts.append(board)
    x = X0 + 0.1
    i = 0
    while x < X1:
        raf = slab('rafter', x - 0.035, x + 0.035, -0.58, 0.0, EAVE - 0.13, EAVE - 0.03, slot=R, bevel=0.006)
        geo.wonk(raf, 0.004, 3.0, seed=i, sag=0.004)
        uv_project(raf, C, 'timber', origin=(-0.37 * i, 0, 0))
        parts.append(raf)
        x += 0.55
        i += 1
    parts += roof(C, R)
    # electric cable on porcelain insulators along the upper storey (to the street lamp, right)
    pts = []
    for i in range(41):
        t = i / 40.0
        xx = X0 + 0.3 + (X1 - X0 - 0.3) * t
        sag = 0.035 * math.sin(math.pi * ((xx - (X0 + 0.3)) % 2.7) / 2.7)
        pts.append((xx, -0.06, 4.18 - sag))
    cab = geo.tube('cable', pts, [0.006] * len(pts), sides=6)
    uv_project(cab, C, 'iron', origin=(0, 0, 3.4))
    parts.append(cab)
    for xx in (X0 + 0.3, X0 + 3.0, X0 + 5.7):
        ins = geo.lathe('insulator', [(0.0, 0.0), (0.02, 0.0), (0.024, 0.02), (0.016, 0.04), (0.0, 0.045)], segs=10,
                        loc=(xx, -0.07, 4.16), region=C.rect('iron', 0.0))
        ins_arm = geo.cyl('ins_arm', 0.004, 0.004, 0.07, loc=(xx, -0.035, 4.17), segs=6, rot=(math.pi / 2, 0, 0))
        uv_project(ins_arm, C, 'iron')
        uv_project(ins, C, 'iron', origin=(-0.6, 0, 0))
        parts += [ins, ins_arm]
    # an old tethering ring right of the door, and a stub of a forgotten bracket at the right
    ring = geo.torus('ring', 0.035, 0.006, loc=(1.6, -0.03, 1.15), rot=(0, 0, 0), seg=16, rseg=6)
    geo.move(ring, rot=(math.radians(80), 0, 0), pivot=(1.6, -0.03, 1.15))
    staple = geo.box('staple', (0.025, 0.03, 0.025), loc=(1.6, -0.012, 1.19), bevel=0.004, segs=1)
    stub = geo.box('stub', (0.03, 0.08, 0.03), loc=(3.0, -0.04, 2.0), bevel=0.004, segs=1)
    for o in (ring, staple, stub):
        uv_project(o, C, 'iron')
        parts.append(o)
    # the house tile stands 6 mm proud
    tile = slab('tile', 1.23, 1.37, -0.006, 0.0, 1.79, 1.93, slot=G, bevel=0.002)
    uv_front(tile, A, 'p3')
    parts.append(tile)
    # the electricity meter in its painted steel box right of the door, its cable up to the eaves line
    mb = slab('meter', 1.75, 2.02, -0.13, -0.01, 1.55, 1.92, slot=R, bevel=0.008)
    uv_project(mb, C, 'iron')
    parts.append(mb)
    mw = slab('meter_window', 1.82, 1.95, -0.135, -0.13, 1.72, 1.82, slot=G)
    uv_project(mw, A, 'trim')
    parts.append(mw)
    mc = geo.tube('meter_cable', [(1.9, -0.05, 1.92), (1.92, -0.04, 2.3), (1.95, -0.04, 3.2), (1.98, -0.05, 4.1),
                                  (2.0, -0.06, 4.17)], [0.007] * 5, sides=6)
    uv_project(mc, C, 'iron', origin=(0, 0, 3.4))
    parts.append(mc)
    for zz in (2.6, 3.4):
        clip = geo.box('clip', (0.03, 0.02, 0.015), loc=(1.94, -0.03, zz), bevel=0.003, segs=1)
        uv_project(clip, C, 'iron')
        parts.append(clip)
    # a vine's bare stems climbing from the foot of the wall at the right, tied to two nails
    vr = k.rng('vine')
    for v in range(4):
        pts = []
        x, z = 2.7 + v * 0.06, 0.0
        while z < 2.2 + v * 0.25:
            pts.append((x, -0.03 - 0.01 * math.sin(z * 3 + v), z))
            x += vr.uniform(-0.12, 0.14)
            z += vr.uniform(0.18, 0.32)
        st = geo.tube('vine', pts, [0.012 - 0.008 * i / len(pts) for i in range(len(pts))], sides=5)
        uv_project(st, C, 'timber')
        parts.append(st)
    k.socket('interact_door', (0.0, 0.3, 1.0))
    return k.merge(parts)
