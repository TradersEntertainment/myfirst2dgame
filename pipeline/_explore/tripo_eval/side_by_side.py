"""Render the Tripo sample next to our own style-B Lokum and Lale (closeup, dawn light)."""
import math, os, sys
SB = '/home/user/myfirst2dgame/pipeline/_explore/style_b_fluffy'
sys.path.insert(0, SB)
import bpy
from mathutils import Matrix, Vector
import look, scene as S, environment as E

glb, out, yaw_deg = sys.argv[-3], sys.argv[-2], float(sys.argv[-1])
S.build_scene('dawn')

def bring(x, y, length, yaw, matte):
    before = set(bpy.data.objects)
    bpy.ops.import_scene.gltf(filepath=glb)
    ob = [o for o in bpy.data.objects if o not in before and o.type == 'MESH'][0]
    ob.data.transform(ob.matrix_world); ob.matrix_world = Matrix.Identity(4)
    xs = [v.co.x for v in ob.data.vertices]; ys = [v.co.y for v in ob.data.vertices]; zs = [v.co.z for v in ob.data.vertices]
    size = max(max(xs) - min(xs), max(ys) - min(ys))
    s = length / size
    cx, cy = (max(xs) + min(xs)) / 2, (max(ys) + min(ys)) / 2
    M = Matrix.Translation((x, y, E.ground_height(x, y))) @ Matrix.Rotation(math.radians(yaw), 4, 'Z') @ Matrix.Scale(s, 4) @ Matrix.Translation((-cx, -cy, -min(zs)))
    ob.data.transform(M); ob.data.update()
    if matte:
        m = ob.data.materials[0].copy(); ob.data.materials[0] = m
        nt = m.node_tree; bs = next(n for n in nt.nodes if n.type == 'BSDF_PRINCIPLED')
        for name in ('Roughness', 'Metallic', 'Normal'):
            for l in list(bs.inputs[name].links): nt.links.remove(l)
        bs.inputs['Roughness'].default_value = 0.85; bs.inputs['Metallic'].default_value = 0.0
    return ob

bring(-2.15, -0.30, 0.38, yaw_deg, False)
bring(-2.95, -0.30, 0.38, yaw_deg, True)
m = look.MOODS['dawn']
look.setup_render((1280, 720), 40, exposure=m['exposure'], look=m['look'])
lx, ly = S.LAYOUT['lale']
look.game_camera(target_x=-2.1, path_y=-0.28, dist=3.4, height=0.85, look_h=0.24, fstop=4.0)
look.render(out)
print('rendered', out)
