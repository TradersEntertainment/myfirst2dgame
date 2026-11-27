"""Neutral stage for the new direction (DIRECTION_V2 section 4): the HD models as re-imported
contract files (full maps: base colour, ORM with baked AO, normal), no toy assets, a muted ground,
quiet low-saturation dawn or a dark night with one warm practical. Game camera (TECH_SPEC 8) and
closer shots.

usage: python -I stage_eval.py <shot> <out.png> [WxH] [samples]
shots: game_dawn | game_night | close_small | close_large | close_chimney | texres
"""
import math
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.normpath(os.path.join(HERE, '..', 'style_b_fluffy')))
import bpy
from mathutils import Vector

import tcommon as T
import look

ING = '/tmp/sunturn-tripo-eval2/ingested'

# (file id, x, y, yaw)  -- B space: x right, y depth (camera at -16), z up
LINEUP = [
    ('tpc_donkey_t', -4.3, 0.6, 62),
    ('tpc_tortoise_t', -2.2, -0.2, 70),
    ('tpc_tortoise_i', -1.55, -0.2, 70),
    ('tpc_rooster_t', -0.7, -0.1, 60),
    ('tpc_cat_t', 0.15, -0.25, 20),
    ('tpc_fountain_t', 2.0, 0.9, 0),
    ('tpc_chimney_t', 5.6, 6.5, 0),
]


def imp(fid, x, y, yaw):
    ob = T.import_plain(os.path.join(ING, fid + '.glb'), fid)
    ob.rotation_euler = (0, 0, math.radians(yaw))
    ob.location = (x, y, 0.0)
    return ob


def ground():
    bpy.ops.mesh.primitive_plane_add(size=80, location=(0, 10, 0))
    g = bpy.context.active_object
    m = bpy.data.materials.new('ground'); bs = T.principled(m)
    # a quiet packed-earth ground with a little value noise (no texture file)
    nt = m.node_tree
    nz = nt.nodes.new('ShaderNodeTexNoise'); nz.inputs['Scale'].default_value = 1.2
    ramp = nt.nodes.new('ShaderNodeValToRGB')
    ramp.color_ramp.elements[0].color = (0.13, 0.115, 0.095, 1); ramp.color_ramp.elements[1].color = (0.2, 0.18, 0.15, 1)
    nt.links.new(nz.outputs['Fac'], ramp.inputs[0]); nt.links.new(ramp.outputs['Color'], bs.inputs['Base Color'])
    bs.inputs['Roughness'].default_value = 0.95
    g.data.materials.append(m)
    # a low back wall far behind, to stop the horizon
    bpy.ops.mesh.primitive_plane_add(size=1, location=(0, 26, 3))
    w = bpy.context.active_object; w.scale = (80, 6, 1); w.rotation_euler = (math.radians(90), 0, 0)
    mw = bpy.data.materials.new('wall'); T.principled(mw).inputs['Base Color'].default_value = (0.16, 0.15, 0.15, 1)
    T.principled(mw).inputs['Roughness'].default_value = 1.0
    w.data.materials.append(mw)


def world(col, strength):
    w = bpy.data.worlds.new('w'); bpy.context.scene.world = w
    bg = w.node_tree.nodes['Background']; bg.inputs['Color'].default_value = (*col, 1); bg.inputs['Strength'].default_value = strength


def sun(direction, color, energy, angle=3.0):
    ld = bpy.data.lights.new('sun', 'SUN'); ld.energy = energy; ld.color = color; ld.angle = math.radians(angle)
    o = bpy.data.objects.new('sun', ld); bpy.context.scene.collection.objects.link(o)
    o.rotation_euler = (-Vector(direction).normalized()).to_track_quat('-Z', 'Y').to_euler()


def main():
    argv = sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else sys.argv[1:]
    shot, out = argv[0], argv[1]
    res = tuple(int(v) for v in argv[2].split('x')) if len(argv) > 2 else (960, 540)
    spp = int(argv[3]) if len(argv) > 3 else 32
    bpy.ops.wm.read_factory_settings(use_empty=True)
    ground()
    if shot == 'texres':
        for fid, x in (('tpc_tortoise_t', -0.25), ('tpc_tortoise_t_1024', 0.25)):
            imp(fid, x, 0, 35)
        for fid, x in (('tpc_donkey_t', -1.4), ('tpc_donkey_t_1024', 1.4)):
            imp(fid, x, 1.6, 35)
    else:
        for e in LINEUP:
            imp(*e)
    night = 'night' in shot
    if night:
        world((0.025, 0.03, 0.05), 1.0)
        sun((-0.3, 0.6, 0.7), (0.55, 0.65, 1.0), 0.12, 1.0)
        for name, loc, pw in (('lamp_a', (-1.9, -0.75, 0.55), 18.0), ('lamp_b', (2.0, 0.2, 1.7), 40.0)):
            ld = bpy.data.lights.new(name, 'POINT'); ld.energy = pw; ld.color = (1.0, 0.62, 0.3); ld.shadow_soft_size = 0.04
            o = bpy.data.objects.new(name, ld); o.location = loc; bpy.context.scene.collection.objects.link(o)
        exposure = 1.3
    else:
        world((0.36, 0.38, 0.44), 0.55)
        sun((-0.95, -0.12, 0.25), (1.0, 0.8, 0.64), 3.2)
        exposure = 0.0
    look.setup_render(res, spp, exposure=exposure, look='None')
    if shot.startswith('game'):
        look.game_camera(0.0, 0.0, fstop=4.0)
    elif shot == 'close_small':
        look.game_camera(-1.1, 0.0, dist=4.2, height=0.75, look_h=0.22, fstop=5.6)
    elif shot == 'close_large':
        look.game_camera(-1.3, 0.3, dist=9.5, height=1.5, look_h=0.9, fstop=5.6)
    elif shot == 'close_chimney':
        look.game_camera(4.6, 6.5, dist=16.0, height=3.0, look_h=4.0, fstop=8.0, focus_y=6.5)
    elif shot == 'texres':
        look.game_camera(0.0, 0.0, dist=2.2, height=0.55, look_h=0.2, fstop=8.0)
    look.render(out)
    print('rendered', shot, out)


if __name__ == '__main__':
    main()
