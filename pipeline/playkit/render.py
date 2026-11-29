"""Step 3a: renders as the game camera sees them, in the dusk light (one Blender process per call, one thread).

    nice -n 19 /opt/sunturn/venv/bin/python -m playkit.render frame <x> [samples]    -> _cache/frames/iron_<x>.png
    nice -n 19 /opt/sunturn/venv/bin/python -m playkit.render pieces [samples]       -> previews/feel_lab/kit/pieces/<asset>.png
    nice -n 19 /opt/sunturn/venv/bin/python -m playkit.render ground <x> [samples]   -> _cache/frames/ground_<x>.png
(from pipeline/). 'frame' places the whole line (scene.placements) and renders the 1920 x 1080 view of the lab's
camera at x (her feet on the lane), transparent: the compositor lays it over the street. 'pieces' renders every
asset alone, standing where the game puts it (x 0, the play plane), seen from the game camera 21 m away, with
three times the frame's pixels (351 px per metre at the plane) cropped to the piece; a lit flame hangs in each
lantern so the iron near a flame shows its warm side.
"""
import json
import math
import os
import sys

from . import common as C
from . import scene as SC


def _base(bpy, samples):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    sc = bpy.context.scene
    C.setup_cycles(bpy, sc, samples)
    sc.cycles.max_bounces = 4
    SC.look(bpy, sc)
    SC.world(bpy, sc)
    return sc


def frame(x, samples=48, ground=False):
    import bpy
    table = C.load_json(C.TABLE_JSON)
    fit = C.load_json(C.FIT_JSON)
    sc = _base(bpy, samples)
    items, lamps = SC.placements(table, fit)
    names = sorted({a for a, _, _, _ in items})
    protos = SC.append_assets(bpy, names)
    obs = SC.place(bpy, protos, items)
    if ground:
        from . import ground as GR
        GR.place_ground(bpy, sc, x)
        for o in obs:
            o.hide_render = True          # the ground layer alone (the iron is its own layer)
    SC.flames(bpy, sc, lamps)
    SC.game_camera(bpy, sc, x, C.G)
    d = os.path.join(C.CACHE, 'frames')
    os.makedirs(d, exist_ok=True)
    out = os.path.join(d, '%s_%d.png' % ('ground' if ground else 'iron', int(round(x))))
    sc.render.filepath = out
    bpy.ops.render.render(write_still=True)
    with open(out + '.json', 'w') as f:
        json.dump(dict(x=x, feet_y=C.G, items=[[a, list(p), t, r] for a, p, t, r in items], lamps=lamps), f)
    print('wrote', out)


def pieces(samples=32, only=None):
    import bpy
    from bpy_extras.object_utils import world_to_camera_view
    from mathutils import Vector
    fit = C.load_json(C.FIT_JSON)['assets']
    table = C.load_json(C.TABLE_JSON)
    d = os.path.join(C.PREV, 'pieces')
    os.makedirs(d, exist_ok=True)
    for aid, a in fit.items():
        if only and aid not in only:
            continue
        sc = _base(bpy, samples)
        protos = SC.append_assets(bpy, [aid])
        ob = protos[aid]
        x0 = 0.0
        if a['moving']:
            y = C.G + (2.40 if a['kind'] == 'lantern' else 2.6 if a['kind'] == 'sign_board' else 2.5)
        else:
            y = C.G
        z = C.PLANE_Z if a['kind'] != 'door_lamp_post' else 1.66
        ob.location = C.s_to_b((x0, y, z))
        sc.collection.objects.link(ob)
        if a['kind'] in ('lamp_post', 'lamp_post_plain', 'lantern'):
            SC.flames(bpy, sc, [dict(id='p', at=(x0, C.G + 2.22, C.PLANE_Z - 0.13), rgb=SC.hour_colour(18 * 60 + 30))])
        cam = SC.game_camera(bpy, sc, x0, C.G, scale=3.0)
        bpy.context.view_layer.update()
        lo, hi = a['bbox']
        pts = []
        for cx in (lo[0], hi[0]):
            for cy in (lo[1], hi[1]):
                for cz in (lo[2], hi[2]):
                    p = world_to_camera_view(sc, cam, ob.location + Vector((cx, cy, cz)))
                    pts.append(p)
        u0 = max(0.0, min(p.x for p in pts) - 0.01)
        u1 = min(1.0, max(p.x for p in pts) + 0.01)
        v0 = max(0.0, min(p.y for p in pts) - 0.01)
        v1 = min(1.0, max(p.y for p in pts) + 0.01)
        sc.render.use_border = True
        sc.render.use_crop_to_border = True
        sc.render.border_min_x, sc.render.border_max_x = u0, u1
        sc.render.border_min_y, sc.render.border_max_y = v0, v1
        out = os.path.join(d, aid + '.png')
        sc.render.filepath = out
        bpy.ops.render.render(write_still=True)
        print('wrote', out, flush=True)


def main(argv):
    cmd = argv[0]
    if cmd == 'frame':
        frame(float(argv[1]), int(argv[2]) if len(argv) > 2 else 48)
    elif cmd == 'ground':
        frame(float(argv[1]), int(argv[2]) if len(argv) > 2 else 48, ground=True)
    elif cmd == 'pieces':
        pieces(int(argv[1]) if len(argv) > 1 and argv[1].isdigit() else 32,
               [a for a in argv[1:] if not a.isdigit()] or None)


if __name__ == '__main__':
    main(sys.argv[1:])
