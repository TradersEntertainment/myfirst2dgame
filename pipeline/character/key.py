"""The key image: Lale kneeling to light the tortoise's lantern (the cover image of her design).

A film still, not the game camera: night, three-quarter front at about 45 degrees to her facing, a
90 mm lens at chest height, she and the tortoise about 60 % of the frame height, shallow depth of
field, a strip of cobbles and the foot of a lime-washed wall out of focus behind. The flame in the
lantern is the only light that matters (honey, from below); a lit match in her right hand is the
second, smaller one; the night is a faint cool sky with the faintest rim on her back.
"""
import math

import bpy
import numpy as np
from mathutils import Vector

from . import common, pose as posemod, stage

KEY_POSE = 'p8_diz_cokme'


def render_key(F, pose, path, res=(1920, 1080), samples=160, log=None, side='left', fstop=1.6,
               lens=90.0, candle_w=5.0, match_w=4.0, moon=2.0, sky=1.2, exposure=1.1, yaw=-54.0, wall_back=3.0,
               flame_at=(0.64, 0.70), frame=1.9, rim_w=30.0,
               standins=('braid', 'lighter', 'pole')):
    log = log if log is not None else []
    r = posemod.apply(F, pose, log)
    made = posemod.build_props(F, pose, r, log, lit=True)
    # ROUND1_PROTOCOL 1: the stand-ins (plain shapes): the scarf band at the throat, the braid loop, the
    # dead plastic lighter on the cobbles by her knee, the 1.80 m pole lying along her line
    k = F.height / 1.66
    st = []
    if 'scarf' in standins:
        st += stage.standin_scarf_band(F)
    if 'braid' in standins:
        st += stage.standin_braid_loop(F)
    if 'lighter' in standins:
        st += stage.standin_lighter((-0.25 * k, -0.12 * k), yaw_deg=25)
    if 'pole' in standins:
        st += stage.standin_pole_on_ground((-0.36 * k, 0.62 * k, 0), (0.12, -1, 0), length=1.80)
    if st:
        posemod._keep_with(F, st)
        log.append('stand-ins: %s' % ', '.join(sorted(standins)))
    # her front -Y at yaw 0; turn her so the camera (on -Y, looking +Y) sees her three-quarter front
    yaw = yaw if yaw is not None else (45.0 if side == 'right' else -45.0)          # 'right': we see her right side, the tortoise beyond her knee
    stage.set_yaw(F, yaw)
    for l in made['lights']:
        if l.name.startswith('match_light'):
            l.data.energy = match_w
    for o in bpy.data.objects:
        if o.type == 'LIGHT' and o.name.startswith('candle'):
            o.data.energy = candle_w
    # set: cobbles, the foot of a lime-washed wall 1.6 m behind her
    stage.build_street(wall_y=stage.WALL_Y + wall_back, gutter=False)
    stage.world_gradient('#182033', '#2A2F44', strength=sky)
    stage.sun_light('moon_rim', (-0.55, 0.85, 0.55) if side == 'right' else (0.55, 0.85, 0.55),
                    common.hex_to_linear('#B7C3D9'), moon, angle_deg=2.0)
    # the faintest sky rim: a narrow cool area light behind her, above the shoulder (her back, the
    # back of the head, the coat's back edge); it lights nothing in front of her
    yr = math.radians(yaw)
    back = Vector((-math.sin(yr), math.cos(yr), 0))                    # her back direction in the world
    head0 = Vector(np.array(F.arm.matrix_world @ F.arm.pose.bones['head'].head))
    rl = stage.area_light('rim_sky', tuple(head0 + back * 1.1 + Vector((0, 0.4, 0.8))), tuple(head0 + Vector((0, 0, -0.35))),
                          0.25, common.hex_to_linear('#8FA3C8'), rim_w, size_y=1.6)
    bpy.context.view_layer.update()
    flame = Vector(posemod.marker_world(made['markers']['lantern']))
    head = Vector(np.array(F.arm.matrix_world @ F.arm.pose.bones['head'].head)) if F.arm else Vector((0, 0, 1.0))
    cam = stage.camera('keycam')
    cd = cam.data
    cd.type = 'PERSP'
    cd.lens = lens
    chest = 0.62 * (head.z) + 0.1
    mid = (flame + head) / 2
    fov = 2 * math.atan(cd.sensor_height / 2 / lens)
    frame_h = frame * F.height / 1.66
    d = (frame_h / 2) / math.tan(fov / 2)
    cam.location = (mid.x, mid.y - d, chest)
    cam.rotation_mode = 'XYZ'
    cam.rotation_euler = (math.radians(90), 0, 0)
    cd.shift_x = cd.shift_y = 0
    fx, fy = stage.solve_shift(cam, flame, (res[0] * flame_at[0], res[1] * flame_at[1]), res)
    hx, hy = stage.project(cam, head, res)
    log.append('key: flame at (%.0f, %.0f) px, head at (%.0f, %.0f) px of %dx%d' % (fx, fy, hx, hy, res[0], res[1]))
    cd.dof.use_dof = True
    cd.dof.focus_distance = (head - cam.location).length * 0.5 + (flame - cam.location).length * 0.5
    cd.dof.aperture_fstop = fstop
    cd.dof.aperture_blades = 7
    sc = bpy.context.scene
    sc.cycles.diffuse_bounces = 2
    sc.cycles.glossy_bounces = 1
    sc.view_settings.look = 'AgX - Base Contrast' if 'AgX - Base Contrast' in [i.identifier for i in sc.view_settings.bl_rna.properties['look'].enum_items] else sc.view_settings.look
    stage.render(path, res, samples, exposure=exposure)
    return {'flame_px': (fx, fy), 'head_px': (hx, hy), 'made': made}
