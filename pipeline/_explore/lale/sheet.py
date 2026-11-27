"""Character sheet of one model: four full-body views, a face close-up and a detail, in a quiet studio."""
import math, sys, os
import bpy
from mathutils import Vector, Matrix

glb, outdir, height = sys.argv[-3], sys.argv[-2], float(sys.argv[-1])
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.gltf(filepath=glb)
ob = [o for o in bpy.data.objects if o.type == 'MESH'][0]
ob.data.transform(ob.matrix_world); ob.matrix_world = Matrix.Identity(4)
zs = [v.co.z for v in ob.data.vertices]; xs = [v.co.x for v in ob.data.vertices]; ys = [v.co.y for v in ob.data.vertices]
s = height / (max(zs) - min(zs))
cx, cy = (max(xs) + min(xs)) / 2, (max(ys) + min(ys)) / 2
ob.data.transform(Matrix.Scale(s, 4) @ Matrix.Translation((-cx, -cy, -min(zs)))); ob.data.update()
xs = [v.co.x for v in ob.data.vertices]; ys = [v.co.y for v in ob.data.vertices]
print('DIMS', round(max(xs) - min(xs), 3), round(max(ys) - min(ys), 3), height)
for p in ob.data.polygons: p.use_smooth = True
ob.rotation_mode = 'XYZ'

sc = bpy.context.scene
sc.render.engine = 'CYCLES'; sc.cycles.device = 'CPU'; sc.cycles.samples = 48
sc.cycles.use_denoising = True
sc.render.threads_mode = 'FIXED'; sc.render.threads = 2
sc.view_settings.view_transform = 'AgX'; sc.view_settings.look = 'AgX - Medium High Contrast'
sc.view_settings.exposure = 0.0
sc.render.image_settings.file_format = 'PNG'

# floor + backdrop (a quiet warm-grey sweep)
bpy.ops.mesh.primitive_plane_add(size=40, location=(0, 0, 0))
fl = bpy.context.active_object
m = bpy.data.materials.new('floor'); b = m.node_tree.nodes['Principled BSDF']
b.inputs['Base Color'].default_value = (0.022, 0.022, 0.024, 1); b.inputs['Roughness'].default_value = 0.92
fl.data.materials.append(m)
w = bpy.data.worlds.new('w'); sc.world = w
w.node_tree.nodes['Background'].inputs['Color'].default_value = (0.030, 0.034, 0.045, 1)
w.node_tree.nodes['Background'].inputs['Strength'].default_value = 1.0

def area(name, loc, size, color, power):
    ld = bpy.data.lights.new(name, 'AREA'); ld.energy = power; ld.color = color; ld.size = size
    o = bpy.data.objects.new(name, ld); o.location = loc
    o.rotation_euler = (Vector((0, 0, height * 0.6)) - Vector(loc)).to_track_quat('-Z', 'Y').to_euler()
    sc.collection.objects.link(o); return o
key = area('key', (-2.6, -3.2, 3.0), 2.2, (1.0, 0.86, 0.70), 620)     # warm, high, from the left
fill = area('fill', (3.4, -2.4, 1.4), 3.5, (0.55, 0.68, 1.0), 130)    # cool, low, from the right
rim = area('rim', (1.2, 3.6, 2.8), 1.6, (0.70, 0.80, 1.0), 520)       # cool rim from behind

cd = bpy.data.cameras.new('cam'); cam = bpy.data.objects.new('cam', cd); sc.collection.objects.link(cam); sc.camera = cam
cd.lens = 85; cd.sensor_width = 36; cd.dof.use_dof = False

def shoot(name, yaw_deg, target_z, dist, res, lens=85):
    ob.rotation_euler = (0, 0, math.radians(yaw_deg))
    cd.lens = lens
    cam.location = (0, -dist, target_z + 0.05)
    cam.rotation_euler = (Vector((0, 0, target_z)) - cam.location).to_track_quat('-Z', 'Y').to_euler()
    sc.render.resolution_x, sc.render.resolution_y = res
    sc.render.filepath = os.path.join(outdir, name + '.png')
    bpy.ops.render.render(write_still=True)
    print('rendered', name)

front = float(os.environ.get('FRONT_YAW', '0'))
shoot('body_front', front, height * 0.52, 7.4, (520, 900))
shoot('body_34', front + 35, height * 0.52, 7.4, (520, 900))
shoot('body_side', front + 90, height * 0.52, 7.4, (520, 900))
shoot('body_back', front + 180, height * 0.52, 7.4, (520, 900))
shoot('face', front + 20, height * 0.915, 1.55, (640, 640), lens=110)
shoot('detail_torso', front + 25, height * 0.70, 2.6, (640, 640), lens=100)
