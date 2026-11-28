"""Front orthographic views of the normalised facades with a metre grid, to read window rectangles.

    python -m previz.street.fronts [id ...]     -> _cache/fronts/<id>.png (60 px per metre)
Local frame of a normalised piece: x right (0 = centre), z up (0 = ground), front plane at y = 0.
"""
import math
import os
import sys

from . import common as C

FACADES = ['env_house_cumba', 'env_house_stone', 'env_house_plaster_stair', 'env_bakery_front', 'env_grocer_front',
           'env_teahouse_front', 'v2_house_front', 'env_clock_tower', 'env_lamp_post', 'env_wall_lantern_arm']
PPM = 60


def main(ids):
    import bpy
    from PIL import Image, ImageDraw
    from .sheet import append_piece
    from .pieces import studio, coords
    d = os.path.join(C.CACHE, 'fronts')
    os.makedirs(d, exist_ok=True)
    for pid in ids:
        bpy.ops.wm.read_factory_settings(use_empty=True)
        ob = append_piece(bpy, pid)
        co = coords(ob)
        lo, hi = co.min(0), co.max(0)
        ppm = PPM if hi[2] < 9 else 30
        if hi[2] < 1.5:
            ppm = 400
        x0, x1 = math.floor(lo[0]) - 0.5, math.ceil(hi[0]) + 0.5
        z0, z1 = -0.5, math.ceil(hi[2]) + 0.5
        W, H = int((x1 - x0) * ppm), int((z1 - z0) * ppm)
        sc = studio(bpy, (W, H), 12)
        cam = bpy.data.cameras.new('cam')
        cam.type = 'ORTHO'
        cam.ortho_scale = max(x1 - x0, z1 - z0)
        co_ = bpy.data.objects.new('cam', cam)
        sc.collection.objects.link(co_)
        sc.camera = co_
        co_.location = ((x0 + x1) / 2, -100, (z0 + z1) / 2)
        co_.rotation_euler = (math.radians(90), 0, 0)
        p = os.path.join(d, pid + '.png')
        sc.render.filepath = p
        bpy.ops.render.render(write_still=True)
        im = Image.open(p).convert('RGB')
        dr = ImageDraw.Draw(im)
        step = 0.5 if ppm >= 60 else 1.0
        if ppm >= 400:
            step = 0.1
        k = 0
        x = math.ceil(x0 / step) * step
        while x <= x1:
            u = int((x - x0) * ppm)
            dr.line([(u, 0), (u, H)], fill=(255, 255, 0) if abs(x - round(x)) < 1e-6 else (120, 120, 0), width=1)
            dr.text((u + 2, 2), '%.1f' % x, fill=(255, 255, 0))
            x += step
        z = math.ceil(z0 / step) * step
        while z <= z1:
            v = int((z1 - z) * ppm)
            dr.line([(0, v), (W, v)], fill=(0, 255, 255) if abs(z - round(z)) < 1e-6 else (0, 110, 110), width=1)
            dr.text((2, v + 2), '%.1f' % z, fill=(0, 255, 255))
            z += step
        im.save(p)
        print('front', pid, W, H, flush=True)


if __name__ == '__main__':
    main(sys.argv[1:] or FACADES)
