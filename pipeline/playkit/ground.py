"""The ground she steps on, from generated stone: the wall under the lane and the lane's top (coordinator's widening
of 2026-11-29). Nothing here is code-built geometry: every face is a piece's own, cut, turned, mirrored and tiled.

    nice -n 19 /opt/sunturn/venv/bin/python -m playkit.ground study     -> _cache/views/ground_<src>.png (sources, aligned)
    nice -n 19 /opt/sunturn/venv/bin/python -m playkit.ground build     -> _cache/ground.blend, _cache/ground.json
(render.py 'ground <x>' places the result for a frame; export.py writes its tiles.)

Sources (round 1, all on disk):
  env_garden_gate   a rubble garden wall about 7 m long, set diagonally in its file (turned square here by the
                    principal axis of its plan): its clean run of rubble, cut clear of the gate, its hood, the
                    bougainvillea and the bench, is the wall's face; its flat cope stones are the lane's front edge.
  env_house_cumba   the stone ground floor of his house: clear strips of rubble between door and window.
  env_house_plaster_stair  the rubble ground floor: a strip right of the door.
  env_step_street   one step (riser and tread) of the stone stair: the lane top's slabs, repeated in depth.
Tiling: the garden wall's clean face (6.9 x 1.66 m) at 1.41 as ONE course 2.34 m tall from the cope down to the
frame's lowest line (two courses at 0.70 were tried: their joint read as two walls stacked), each copy plain,
mirrored, turned upside down or both, never the same as its neighbour; joints overlap by 4 cm.
"""
import hashlib
import math
import os
import sys

import numpy as np

from . import bl
from . import common as C
from . import fit as F

SEED = 'sunturn-playkit-ground-1'
COURSES = 1                     # one course of the garden face, 2.34 m tall (two courses showed their joint)
WALL_FRONT_Z = -0.8             # the strip blocks' front face (scene z)
TOP_Y = C.G                     # the lane


def aligned_garden():
    """The garden wall turned so its run is along x, its face toward -y, foot at z 0, centred."""
    ob = F.load_true('env_garden_gate', 'w', 6.0, 'garden')
    co = bl.coords(ob)
    xy = co[:, :2] - co[:, :2].mean(0)
    w, v = np.linalg.eigh(np.cov(xy.T))
    d = v[:, np.argmax(w)]
    ang = math.degrees(math.atan2(d[1], d[0]))
    F.xform(ob, lambda c: F.rot_z(c, -ang))
    co = bl.coords(ob)
    lo, hi = co.min(0), co.max(0)
    F.xform(ob, lambda c: c - np.array([(lo[0] + hi[0]) / 2, (lo[1] + hi[1]) / 2, lo[2]], np.float32))
    # face toward -y: the side whose faces are rubble rather than the gate's hood; decided by the study picture
    return ob, ang


def study():
    import bpy
    out = []
    bl.reset()
    ob, ang = aligned_garden()
    co = bl.coords(ob)
    print('garden turned by %.1f deg; size %s' % (-ang, np.round(co.max(0) - co.min(0), 3).tolist()))
    _front_views(bpy, ob, 'garden')


def _front_views(bpy, ob, tag):
    from PIL import Image, ImageDraw
    co = bl.coords(ob)
    lo, hi = co.min(0), co.max(0)
    sc = bpy.context.scene
    C.setup_cycles(bpy, sc, 6)
    res = 700
    span = float(max(hi[0] - lo[0], hi[2] - lo[2])) * 1.08
    sc.render.resolution_x = sc.render.resolution_y = res
    sc.render.film_transparent = True
    w = bpy.data.worlds.new('w')
    sc.world = w
    w.color = (0.7, 0.7, 0.7)
    cam = bpy.data.cameras.new('c')
    cam.type = 'ORTHO'
    cam.ortho_scale = span
    c = bpy.data.objects.new('c', cam)
    sc.collection.objects.link(c)
    sc.camera = c
    cx, cz = (lo[0] + hi[0]) / 2, (lo[2] + hi[2]) / 2
    tiles = []
    for k, (dy, rz) in enumerate(((-1, 0), (1, 180))):
        c.location = (cx, dy * 30, cz)
        c.rotation_euler = (math.radians(90), 0, math.radians(rz))
        p = os.path.join(C.CACHE, 'views', 'ground_%s_%d.png' % (tag, k))
        sc.render.filepath = p
        bpy.ops.render.render(write_still=True)
        im = Image.open(p).convert('RGBA')
        bg = Image.new('RGBA', im.size, (30, 30, 34, 255))
        d = ImageDraw.Draw(bg)
        ppm = res / span
        for i in range(-60, 60):
            v = i * 0.5
            X = (v - cx) * ppm + res / 2 if k == 0 else res / 2 - (v - cx) * ppm
            Y = res / 2 - (v - cz) * ppm
            col = (90, 140, 90, 255) if i % 2 == 0 else (55, 65, 55, 255)
            d.line([(X, 0), (X, res)], fill=col)
            d.line([(0, Y), (res, Y)], fill=col)
        bg.alpha_composite(im)
        ImageDraw.Draw(bg).text((4, 4), '%s from %s; grid 0.5 m (green: whole m), x0 at the centre' % (tag, '-y' if k == 0 else '+y'),
                                fill=(255, 255, 255, 255))
        tiles.append(bg)
    o = Image.new('RGB', (res * 2, res))
    for k, t in enumerate(tiles):
        o.paste(t.convert('RGB'), (k * res, 0))
    p = os.path.join(C.CACHE, 'views', 'ground_%s.png' % tag)
    o.save(p)
    print('wrote', p)


# ------------------------------------------------------------------------------------------------
GARDEN_FACE = dict(x=(-3.45, 3.45), z=(0.04, 1.70), keep_depth=0.30)   # the clean back face (study picture)
STEPS = [0.28, 0.48, 0.72, 0.92]           # tread levels of env_step_street (the risers below them), x -1.3..1.4
STEP_X = (-1.30, 1.40)
TREAD = 0.37                                 # tread depth (m, piece)
RISER = 0.20
COPE = 0.20                                  # the riser stands as the wall's top course (scene metres)


def wall_tile(s_course):
    """The garden wall's clean face as one tile: origin at its centre (x, z) on its front plane (y 0)."""
    ob, ang = aligned_garden()
    ce, nr, ar = bl.face_arrays(ob)
    front = (nr[:, 1] < -0.5) & (ce[:, 2] > 0.2) & (ce[:, 2] < 1.5)
    y_front = float(np.percentile(ce[front, 1], 10))
    x0, x1 = GARDEN_FACE['x']
    z0, z1 = GARDEN_FACE['z']
    alb = bl.face_albedo(ob)
    flower = (alb.max(1) - alb.min(1) > 0.12) & ((alb[:, 0] > alb[:, 1] * 1.4) | (alb[:, 1] > alb[:, 0] * 1.3))
    keep = ~flower & (ce[:, 0] > x0) & (ce[:, 0] < x1) & (ce[:, 2] > z0) & (ce[:, 2] < z1) & (ce[:, 1] < y_front + GARDEN_FACE['keep_depth'])
    t = F.keep_faces(ob, keep, 'pk_wall_garden')
    cx, cz = (x0 + x1) / 2, (z0 + z1) / 2
    F.xform(t, lambda c: np.column_stack([(c[:, 0] - cx) * s_course, (c[:, 1] - y_front) * s_course, (c[:, 2] - cz) * s_course]))
    bpy = bl.bpy_()
    bpy.data.objects.remove(ob, do_unlink=True)
    return t, (x1 - x0) * s_course, (z1 - z0) * s_course, y_front


def step_tiles():
    """Four steps of the stair: each riser and tread as a tile whose origin is the riser's top front edge (x centre);
    and the same tread's top alone for the rows behind."""
    out = []
    for k, z in enumerate(STEPS):
        bl.reset() if False else None
        ob = F.load_true('env_step_street', 'w', 5.0, 'step_src_%d' % k)
        ce, nr, ar = bl.face_arrays(ob)
        inx = (ce[:, 0] > STEP_X[0]) & (ce[:, 0] < STEP_X[1])
        tread = inx & (nr[:, 2] > 0.6) & (np.abs(ce[:, 2] - z) < 0.06)
        y_nose = float(np.percentile(ce[tread, 1], 2))
        riser = inx & (nr[:, 1] < -0.5) & (ce[:, 2] > z - RISER - 0.02) & (ce[:, 2] < z + 0.02) & (np.abs(ce[:, 1] - y_nose) < 0.12)
        tr = tread & (ce[:, 1] < y_nose + TREAD)
        cx = (STEP_X[0] + STEP_X[1]) / 2
        f = lambda c: np.column_stack([c[:, 0] - cx, c[:, 1] - y_nose, c[:, 2] - z])
        a = F.keep_faces(ob, tr | riser, 'pk_top_step%d' % k)
        F.xform(a, f)
        b = F.keep_faces(ob, tr, 'pk_top_tread%d' % k)
        F.xform(b, f)
        bl.bpy_().data.objects.remove(ob, do_unlink=True)
        out.append((a, b))
    return out


def _pick(key, n, avoid):
    h = hashlib.sha256((SEED + ':' + key).encode()).digest()
    for i in sorted(range(n), key=lambda i: h[i]):
        if i not in avoid:
            return i
    return 0


def layout(x0, x1, L_wall, H_course, L_step):
    """Where the tiles go (scene frame). Wall: courses under the cope, staggered; variants (sx, sz) never repeated
    beside or above a neighbour. Top: rows of steps (row 0 riser + tread, rows behind treads only)."""
    VARS = [(1, 1), (-1, 1), (-1, -1), (1, -1)]       # plain, mirrored, turned (180 about the face normal), flipped
    items = []
    top_wall = TOP_Y - COPE
    above = {}
    for row in range(COURSES):
        yc = top_wall - H_course * (row + 0.5)
        x = x0 - (L_wall / 2 if row else 0.0)
        prev = None
        k = 0
        while x < x1:
            xc = x + L_wall / 2
            avoid = {prev, above.get(round(xc / L_wall * 2))}
            v = _pick('w%d_%d' % (row, k), 4, avoid)
            items.append(dict(asset='pk_wall_garden', at=[round(xc, 3), round(yc, 3), WALL_FRONT_Z], scale=list(VARS[v]) , part='wall', row=row))
            above[round(xc / L_wall * 2)] = v
            prev = v
            x += L_wall - 0.04
            k += 1
    for row in range(6):
        z = WALL_FRONT_Z + row * (TREAD - 0.03)
        if z > 1.2:
            break
        x = x0 - (0.0 if row % 2 == 0 else L_step / 2)
        prev = None
        k = 0
        while x < x1:
            j = _pick('t%d_%d' % (row, k), 8, {prev})
            prev = j
            step, mir = j // 2, (1 if j % 2 == 0 else -1)
            name = ('pk_top_step%d' if row == 0 else 'pk_top_tread%d') % step
            items.append(dict(asset=name, at=[round(x + L_step / 2, 3), TOP_Y, round(z, 3)], scale=[mir, 1, 1], part='top', row=row))
            x += L_step - 0.04
            k += 1
    return items


def build():
    bpy = bl.bpy_()
    bl.reset()
    s_course = 0.0
    H_course = (TOP_Y - COPE - (-3.0)) / COURSES        # down to the frame's lowest visible line (~ -3.0)
    t, L, Hc, yf = wall_tile(1.0)
    s_course = H_course / Hc
    F.xform(t, lambda c: c * s_course)
    L_wall = L * s_course
    steps = step_tiles()
    L_step = STEP_X[1] - STEP_X[0]
    coll = bpy.data.collections.new('ground')
    bpy.context.scene.collection.children.link(coll)
    assets = {}
    for o in [t] + [x for ab in steps for x in ab]:
        for c in list(o.users_collection):
            c.objects.unlink(o)
        coll.objects.link(o)
        co = bl.coords(o)
        kind = 'wall_tile' if o.name.startswith('pk_wall') else ('coping_tile' if 'step' in o.name else 'top_tile')
        src = 'env_garden_gate' if kind == 'wall_tile' else 'env_step_street'
        assets[o.name] = dict(asset=o.name, kind=kind, moving=False, sources=[src], pivot=[0.0, 0.0],
                              size=[round(float(v), 3) for v in co.max(0) - co.min(0)],
                              bbox=[[round(float(v), 3) for v in co.min(0)], [round(float(v), 3) for v in co.max(0)]],
                              rule={}, fitted={}, tris_full=bl.tris(o),
                              note=('the garden wall\'s clean back face (%.1f x %.2f m in the piece) at %.3f; origin at its centre on its front plane'
                                    % (L, Hc, s_course)) if kind == 'wall_tile' else
                                   ('one step of the stone stair (riser %s tread), origin at the nose\'s top edge' % ('and' if kind == 'coping_tile' else 'without its riser: only the')))
    items = layout(52.4, 93.0, L_wall, H_course, L_step)
    for img in bpy.data.images:
        if img.source == 'FILE' and not img.packed_file:
            img.pack()
    bpy.ops.wm.save_as_mainfile(filepath=os.path.join(C.CACHE, 'ground.blend'), compress=False)
    C.save_json(os.path.join(C.CACHE, 'ground.json'), dict(assets=assets, placements=items, course_h=H_course, wall_len=L_wall, s_course=s_course,
                                                           step_len=L_step))
    print('ground: wall tile %.2f x %.2f m (scale %.3f), %d placements' % (L_wall, H_course, s_course, len(items)))


def place_ground(bpy, sc, x=None):
    """Append the ground tiles and place them (render.py)."""
    g = C.load_json(os.path.join(C.CACHE, 'ground.json'))
    path = os.path.join(C.CACHE, 'ground.blend')
    with bpy.data.libraries.load(path, link=False) as (src, dst):
        dst.objects = list(g['assets'])
    protos = {o.name: o for o in dst.objects}
    for i, it in enumerate(g['placements']):
        if x is not None and abs(it['at'][0] - x) > 14:
            continue
        o = protos[it['asset']].copy()
        o.name = '%s#%d' % (it['asset'], i)
        o.location = C.s_to_b(it['at'])
        o.scale = (it['scale'][0], 1.0, it['scale'][1]) if it['part'] == 'wall' else (it['scale'][0], 1.0, 1.0)
        sc.collection.objects.link(o)


if __name__ == '__main__':
    {'study': study, 'build': build}[sys.argv[1]]()
