"""Set 2 (new direction) on the neutral stage: the raw Tripo models (full maps as generated),
true size, a lime-washed wall for the wall pieces, quiet pre-dawn light or night with the lantern lit.
usage: python -I stage2_eval.py <game|close_people|close_wall|night> <out.png> [WxH] [samples]"""
import math, os, sys
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.normpath(os.path.join(HERE, '..', 'style_b_fluffy')))
import bpy
import tcommon as T
import look
import stage_eval as SE

# (asset, x, y, z, yaw)   B space, camera at y = -16
PLACE = [('v2_house_front', -5.2, 5.0, 0, 0), ('v2_flower_pots', -2.3, 1.6, 0, 0), ('v2_street_cat', -1.3, 0.4, 0, 30),
         ('v2_woman', -0.3, 0.0, 0, 60), ('v2_tortoise', 0.55, -0.3, 0, 70), ('v2_astrolabe', 1.0, -0.55, 0, 15),
         ('v2_workshop_door', 2.2, 2.55, 0, 0), ('v2_wall_lantern', 3.65, 2.45, 2.05, 0), ('v2_fountain', 5.0, 2.45, 0, 0),
         ('v2_plane_tree', 8.6, 5.5, 0, 0)]


def wall():
    bpy.ops.mesh.primitive_cube_add(size=1, location=(3.5, 2.85, 2.0))
    w = bpy.context.active_object; w.scale = (6.0, 0.5, 4.0)
    m = bpy.data.materials.new('limewash'); bs = T.principled(m)
    nt = m.node_tree; nz = nt.nodes.new('ShaderNodeTexNoise'); nz.inputs['Scale'].default_value = 3.0
    r = nt.nodes.new('ShaderNodeValToRGB'); r.color_ramp.elements[0].color = (0.42, 0.40, 0.36, 1); r.color_ramp.elements[1].color = (0.62, 0.6, 0.55, 1)
    nt.links.new(nz.outputs['Fac'], r.inputs[0]); nt.links.new(r.outputs['Color'], bs.inputs['Base Color'])
    bs.inputs['Roughness'].default_value = 0.95
    w.data.materials.append(m)


def main():
    argv = sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else sys.argv[1:]
    shot, out = argv[0], argv[1]
    res = tuple(int(v) for v in argv[2].split('x')) if len(argv) > 2 else (960, 540)
    spp = int(argv[3]) if len(argv) > 3 else 32
    bpy.ops.wm.read_factory_settings(use_empty=True)
    SE.ground(); wall()
    for a, x, y, z, yaw in PLACE:
        ob = T.load_asset(a, 'model', name=a)
        ob.rotation_euler = (0, 0, math.radians(yaw)); ob.location = (x, y, z)
    if shot == 'night':
        SE.world((0.02, 0.025, 0.045), 1.0)
        SE.sun((-0.3, 0.6, 0.7), (0.55, 0.65, 1.0), 0.12, 1.0)
        ld = bpy.data.lights.new('lantern', 'POINT'); ld.energy = 45.0; ld.color = (1.0, 0.6, 0.28); ld.shadow_soft_size = 0.05
        o = bpy.data.objects.new('lantern', ld); o.location = (3.65 + 0.45, 2.3, 1.55); bpy.context.scene.collection.objects.link(o)
        exposure = 1.4
    else:   # quiet pre-dawn: cool sky light, a low warm sun just up on the left
        SE.world((0.30, 0.34, 0.44), 0.7)
        SE.sun((-0.95, -0.2, 0.12), (1.0, 0.72, 0.52), 2.2)
        exposure = 0.0
    look.setup_render(res, spp, exposure=exposure, look='None')
    if shot in ('game', 'night'):
        look.game_camera(0.0, 0.0, fstop=4.0)
    elif shot == 'close_people':
        look.game_camera(-0.3, 0.0, dist=5.2, height=1.1, look_h=0.7, fstop=5.6)
    elif shot == 'close_wall':
        look.game_camera(3.6, 2.4, dist=7.0, height=1.6, look_h=1.4, fstop=5.6, focus_y=2.4)
    look.render(out)
    print('rendered', shot)


if __name__ == '__main__':
    main()
