"""Quick look at an exported .glb from several yaws (neutral light, 16 spp, 2 threads).
usage: python look_asset.py <file.glb> <out.jpg> [yaw ...]"""
import math
import sys

import bpy
from mathutils import Vector


def main():
    a = sys.argv[1:]
    glb, out = a[0], a[1]
    yaws = [float(x) for x in a[2:]] or [0, -130, 90]
    from PIL import Image
    tiles = []
    for i, yaw in enumerate(yaws):
        bpy.ops.wm.read_factory_settings(use_empty=True)
        sc = bpy.context.scene
        bpy.ops.import_scene.gltf(filepath=glb)
        ob = [o for o in sc.objects if o.type == 'MESH'][0]
        ob.rotation_mode = 'XYZ'
        ob.rotation_euler = (0, 0, math.radians(yaw))
        bpy.context.view_layer.update()
        bb = [ob.matrix_world @ Vector(c) for c in ob.bound_box]
        lo = Vector([min(v[k] for v in bb) for k in range(3)])
        hi = Vector([max(v[k] for v in bb) for k in range(3)])
        c = (lo + hi) / 2
        size = max(hi - lo)
        cam = bpy.data.cameras.new('c')
        co = bpy.data.objects.new('c', cam)
        sc.collection.objects.link(co)
        cam.lens = 85
        co.location = c + Vector((0, -size * 4.2, size * 0.6))
        co.rotation_euler = (c - co.location).to_track_quat('-Z', 'Y').to_euler()
        sc.camera = co
        sun = bpy.data.lights.new('s', 'SUN')
        sun.energy = 3.0
        so = bpy.data.objects.new('s', sun)
        sc.collection.objects.link(so)
        so.rotation_euler = (math.radians(50), 0, math.radians(-35))
        w = bpy.data.worlds.new('w')
        sc.world = w
        w.node_tree.nodes['Background'].inputs['Color'].default_value = (0.35, 0.36, 0.38, 1)
        sc.render.engine = 'CYCLES'
        sc.cycles.samples = 16
        sc.cycles.use_denoising = True
        sc.render.threads_mode = 'FIXED'
        sc.render.threads = 2
        sc.render.resolution_x = sc.render.resolution_y = 420
        sc.view_settings.view_transform = 'AgX'
        sc.render.filepath = '/tmp/sunturn-kf1/scratch/_look_%d.png' % i
        bpy.ops.render.render(write_still=True)
        tiles.append(Image.open(sc.render.filepath).convert('RGB'))
    s = Image.new('RGB', (420 * len(tiles), 420))
    for i, t in enumerate(tiles):
        s.paste(t, (420 * i, 0))
    s.save(out, quality=90)


main()
