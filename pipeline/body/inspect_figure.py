"""inspect_figure.py - print the stand-in figure's rig and mesh facts (bpy, no render).

usage: nice -n 19 /opt/sunturn/venv/bin/python pipeline/body/inspect_figure.py [<decoded rigged.glb>]
"""
import json
import sys

import bpy
import numpy as np

sys.path.insert(0, __file__.rsplit('/', 1)[0])
import figure  # noqa: E402


def main():
    path = sys.argv[1] if len(sys.argv) > 1 else figure.decoded_source()
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.gltf(filepath=path)
    arms = [o for o in bpy.data.objects if o.type == 'ARMATURE']
    meshes = [o for o in bpy.data.objects if o.type == 'MESH']
    for o in bpy.data.objects:
        print(o.name, o.type, tuple(round(v, 3) for v in o.matrix_world.translation), o.parent.name if o.parent else None)
    body = max(meshes, key=lambda o: len(o.data.vertices))
    co = np.array([body.matrix_world @ v.co for v in body.data.vertices])
    print('verts', len(co), 'min', co.min(0).round(3), 'max', co.max(0).round(3))
    arm = arms[0]
    print('armature world', [list(r) for r in arm.matrix_world])
    out = {}
    for b in arm.data.bones:
        h = arm.matrix_world @ b.head_local
        t = arm.matrix_world @ b.tail_local
        out[b.name] = [list(np.round(h, 4)), list(np.round(t, 4)), b.parent.name if b.parent else None]
    for k, v in out.items():
        print(k, v)
    print('groups', len(body.vertex_groups))


if __name__ == '__main__':
    main()
