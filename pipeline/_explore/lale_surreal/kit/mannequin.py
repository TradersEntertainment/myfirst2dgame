"""The kit's proof figure: a plain mannequin (capsules on the joint table, an ellipsoid head, a cone coat
to 0.42 m above the ground, a red band at the throat, a braid loop at the nape) and the kit's pole.
It is NOT a design: it only proves the frames (scale, light, framing).

    cd pipeline/_explore/lale_surreal
    nice -n 10 /opt/sunturn/venv/bin/python -m kit.mannequin --out ../../../previews/character/surreal/_kit_check
"""
import argparse
import math
import sys
from pathlib import Path

import bpy
from mathutils import Vector

try:
    from . import frames, joints
except ImportError:
    import frames
    import joints

SEGS = [  # (a, b, radius a, radius b)
    ('thigh_l', 'calf_l', 0.065, 0.048), ('calf_l', 'foot_l', 0.046, 0.032), ('foot_l', 'toe_l', 0.034, 0.026),
    ('thigh_r', 'calf_r', 0.065, 0.048), ('calf_r', 'foot_r', 0.046, 0.032), ('foot_r', 'toe_r', 0.034, 0.026),
    ('upperarm_l', 'lowerarm_l', 0.042, 0.036), ('lowerarm_l', 'hand_l', 0.035, 0.026), ('hand_l', 'grip_l', 0.03, 0.03),
    ('upperarm_r', 'lowerarm_r', 0.042, 0.036), ('lowerarm_r', 'hand_r', 0.035, 0.026), ('hand_r', 'grip_r', 0.03, 0.03),
    ('neck_01', 'head', 0.045, 0.045),
]


def _capsule(name, a, b, ra, rb, mat):
    a, b = Vector(a), Vector(b)
    objs = []
    d = b - a
    if d.length > 1e-4:
        bpy.ops.mesh.primitive_cone_add(vertices=16, radius1=ra, radius2=rb, depth=d.length, location=(a + b) / 2)
        c = bpy.context.active_object
        c.rotation_mode = 'QUATERNION'
        c.rotation_quaternion = d.normalized().to_track_quat('Z', 'Y')
        objs.append(c)
    for p, r in ((a, ra), (b, rb)):
        bpy.ops.mesh.primitive_uv_sphere_add(radius=r, segments=16, ring_count=8, location=p)
        objs.append(bpy.context.active_object)
    for o in objs:
        o.name = name
        o.data.materials.append(mat)
        for poly in o.data.polygons:
            poly.use_smooth = True
    return objs


def build(pose):
    J = joints.pose_joints(pose)
    skin = frames.mat_flat('mq_skin', frames.hex_lin('#A89C8E'), rough=0.6)
    coat = frames.mat_flat('mq_coat', frames.hex_lin('#4A4642'), rough=0.85)
    hair = frames.mat_flat('mq_hair', frames.hex_lin('#2A211C'), rough=0.5)
    red = frames.mat_flat('mq_red', frames.hex_lin('#922B2F'), rough=0.7)
    boot = frames.mat_flat('mq_boot', frames.hex_lin('#2E2925'), rough=0.6)
    objs = []
    for a, b, ra, rb in SEGS:
        m = boot if a.startswith(('foot', 'calf')) else skin
        objs += _capsule('mq_' + a, J[a], J[b], ra, rb, m)
    # torso: a capsule pelvis -> spine_05, shoulders
    objs += _capsule('mq_torso', J['pelvis'], J['spine_05'], 0.12, 0.13, coat)
    objs += _capsule('mq_shoulders', J['upperarm_l'], J['upperarm_r'], 0.05, 0.05, coat)
    # head: an ellipsoid between the head joint and the crown, a little forward
    h, t = Vector(J['head']), Vector(J['head_top'])
    up = (t - h).normalized()
    c = h + up * 0.085
    bpy.ops.mesh.primitive_uv_sphere_add(radius=1.0, segments=24, ring_count=12, location=c)
    hd = bpy.context.active_object
    hd.name = 'mq_head'
    hd.scale = (0.095, 0.08, 0.115)
    hd.rotation_mode = 'QUATERNION'
    hd.rotation_quaternion = up.to_track_quat('Z', 'X')
    hd.data.materials.append(skin)
    for poly in hd.data.polygons:
        poly.use_smooth = True
    objs.append(hd)
    # coat: the torso capsule above, and a skirt cone from the pelvis hanging (not following the bow)
    # to 0.45 m below the pelvis (the hem 0.42 m above the ground), swung back by the pose's coat trail
    pel = Vector(J['pelvis'])
    trail = joints.POSES[pose]['coat_trail']
    a = math.radians(trail)
    axis = Vector((-math.sin(a), 0.0, -math.cos(a)))
    top = pel + Vector((0, 0, 0.12))
    hem = pel + axis * 0.45
    if hem.z < 0.02:
        hem.z = 0.02
    r1 = 0.30 if pose in ('jump', 'run', 'strike') else 0.25
    bpy.ops.mesh.primitive_cone_add(vertices=24, radius1=r1, radius2=0.15, depth=(top - hem).length, location=(top + hem) / 2,
                                    end_fill_type='NOTHING')
    co = bpy.context.active_object
    co.name = 'mq_coat'
    co.rotation_mode = 'QUATERNION'
    co.rotation_quaternion = (top - hem).normalized().to_track_quat('Z', 'Y')
    co.modifiers.new('solid', 'SOLIDIFY').thickness = 0.01
    co.data.materials.append(coat)
    for poly in co.data.polygons:
        poly.use_smooth = True
    objs.append(co)
    # the red band at the throat (never flies) and the braid loop at the nape
    n = Vector(J['neck_01']) * 0.55 + Vector(J['neck_02']) * 0.45
    bpy.ops.mesh.primitive_torus_add(major_radius=0.052, minor_radius=0.012, location=n)
    rb = bpy.context.active_object
    rb.name = 'mq_redband'
    rb.rotation_mode = 'QUATERNION'
    rb.rotation_quaternion = (Vector(J['head']) - Vector(J['neck_01'])).normalized().to_track_quat('Z', 'X')
    rb.data.materials.append(red)
    objs.append(rb)
    for a, b in (('braid_01', 'braid_02'), ('braid_02', 'braid_03'), ('braid_03', 'braid_04')):
        objs += _capsule('mq_braid', J[a], J[b], 0.022, 0.02, hair)
    objs += _capsule('mq_braid', J['braid_04'], J['braid_01'], 0.02, 0.022, hair)
    # the pole (the kit's prop) where the pose table puts it
    if 'pole_butt' in J:
        frames.pole_prop(J['pole_butt'], J['pole_tip'])
    return {}


def main(argv=None):
    ap = argparse.ArgumentParser()
    ap.add_argument('--out', required=True)
    ap.add_argument('--quality', default='draft')
    ap.add_argument('--only', default='')
    a = ap.parse_args(argv)
    rec = frames.render_all(build, {'id': 'mannequin', 'label': 'kit check — mankenin / the plain mannequin'},
                            a.out, quality=a.quality, only=[s for s in a.only.split(',') if s] or None)
    print('TOTAL', rec['total_s'], rec['render_s'])


if __name__ == '__main__':
    main(sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else None)
