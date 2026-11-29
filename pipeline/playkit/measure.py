"""Study a generated piece: true size, a height profile and a front view with a 10 cm grid.

    nice -n 19 /opt/sunturn/venv/bin/python -m playkit.measure <piece> <height or width rule: h=4.0|w=0.8> (from pipeline/)
writes _cache/views/<piece>.png and prints the profile (per 4 cm slice: x span, y span, vertex count, mean albedo).
"""
import math
import os
import sys

import numpy as np

from . import bl
from . import common as C


def main(argv):
    pid, rule = argv[0], argv[1]
    axis, metres = rule.split('=')
    bl.reset()
    bpy = bl.bpy_()
    from mathutils import Matrix
    ob = bl.import_piece(pid)
    co = bl.coords(ob)
    lo, hi = co.min(0), co.max(0)
    cur = (hi - lo)[2] if axis == 'h' else (hi - lo)[0]
    s = float(metres) / float(cur)
    bl.apply_matrix(ob, Matrix.Scale(s, 4))
    co = bl.coords(ob)
    lo, hi = co.min(0), co.max(0)
    bl.apply_matrix(ob, Matrix.Translation((-(lo[0] + hi[0]) / 2, -(lo[1] + hi[1]) / 2, -lo[2])))
    co = bl.coords(ob)
    lo, hi = co.min(0), co.max(0)
    print('piece', pid, 'scale', round(s, 4), 'size', np.round(hi - lo, 3).tolist(), 'tris', bl.tris(ob))
    ce, nr, ar = bl.face_arrays(ob)
    alb = bl.face_albedo(ob)
    step = float(sys.argv[-1]) if False else max(0.02, (hi[2] - lo[2]) / 60)
    z = lo[2]
    while z < hi[2]:
        m = (co[:, 2] >= z) & (co[:, 2] < z + step)
        fm = (ce[:, 2] >= z) & (ce[:, 2] < z + step)
        if m.sum():
            a = alb[fm].mean(0) if fm.sum() else np.zeros(3)
            print('  z %.3f-%.3f x [%.3f %.3f] y [%.3f %.3f] n %5d alb %.2f %.2f %.2f' % (
                z, z + step, co[m, 0].min(), co[m, 0].max(), co[m, 1].min(), co[m, 1].max(), m.sum(), a[0], a[1], a[2]))
        z += step
    lab, k = bl.weld_parts(ob)
    sizes = np.bincount(lab)
    order = np.argsort(-sizes)
    for i in order[:12]:
        m = lab == i
        if sizes[i] < 20:
            break
        print('  part %d verts %d lo %s hi %s' % (i, sizes[i], np.round(co[m].min(0), 3).tolist(), np.round(co[m].max(0), 3).tolist()))
    # front view, ortho, 10 cm grid drawn after
    sc = bpy.context.scene
    C.setup_cycles(bpy, sc, 8)
    span = float(max(hi[0] - lo[0], hi[2] - lo[2])) * 1.1
    res = 600
    sc.render.resolution_x = sc.render.resolution_y = res
    sc.render.film_transparent = True
    sc.view_settings.view_transform = 'Standard'
    w = bpy.data.worlds.new('w')
    sc.world = w
    w.use_nodes = True
    w.node_tree.nodes['Background'].inputs['Color'].default_value = (0.5, 0.5, 0.5, 1)
    w.node_tree.nodes['Background'].inputs['Strength'].default_value = 1.0
    cam = bpy.data.cameras.new('cam')
    cam.type = 'ORTHO'
    cam.ortho_scale = span
    co_ = bpy.data.objects.new('cam', cam)
    sc.collection.objects.link(co_)
    sc.camera = co_
    cx, cz = (lo[0] + hi[0]) / 2, (lo[2] + hi[2]) / 2
    co_.location = (cx, -20, cz)
    co_.rotation_euler = (math.radians(90), 0, 0)
    vd = os.path.join(C.CACHE, 'views')
    os.makedirs(vd, exist_ok=True)
    out = os.path.join(vd, pid + '.png')
    sc.render.filepath = out
    bpy.ops.render.render(write_still=True)
    from PIL import Image, ImageDraw
    im = Image.open(out).convert('RGBA')
    bg = Image.new('RGBA', im.size, (30, 30, 34, 255))
    bg.alpha_composite(im)
    d = ImageDraw.Draw(bg)
    ppm = res / span
    for k in range(-40, 80):
        v = k * 0.1
        X = (v - cx) * ppm + res / 2
        Y = res / 2 - (v - cz) * ppm
        col = (90, 140, 90, 255) if k % 10 == 0 else (60, 70, 60, 255)
        if 0 <= X < res:
            d.line([(X, 0), (X, res)], fill=col)
        if 0 <= Y < res:
            d.line([(0, Y), (res, Y)], fill=col)
    bg.alpha_composite(im)
    d.text((4, 4), '%s  grid 10 cm (green 1 m), x0 = %.2f' % (pid, 0.0), fill=(255, 255, 255, 255))
    bg.convert('RGB').save(out)
    print('wrote', out)


if __name__ == '__main__':
    main(sys.argv[1:])
