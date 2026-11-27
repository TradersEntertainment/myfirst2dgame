"""PROOF OF EXPORT: in a fresh, empty Blender scene import the exported .glb files (nothing from
the generator code touches the assets), pose Lale from her rig JSON, light with the dawn mood
and render through the game camera. What this shows is what Unreal's glTF importer receives.

usage: python from_glb.py [glb_dir] [out.png] [WxH] [samples]
"""
import glob
import json
import math
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bpy
from mathutils import Matrix, Euler, Vector

import look

argv = sys.argv[1:]
GLB = argv[0] if argv else '/tmp/sunturn-style-b_fluffy/glb'
OUT = argv[1] if len(argv) > 1 else '/home/user/myfirst2dgame/previews/_explore/style_b_fluffy/from_glb.png'
RES = tuple(int(v) for v in argv[2].split('x')) if len(argv) > 2 else (1600, 900)
SAMPLES = int(argv[3]) if len(argv) > 3 else 64


def import_glb(path):
    before = set(bpy.data.objects)
    bpy.ops.import_scene.gltf(filepath=path)
    new = [o for o in bpy.data.objects if o not in before and o.type == 'MESH']
    assert len(new) == 1, (path, [o.name for o in new])
    ob = new[0]
    # bake the importer's object transform into the mesh (should be identity after Y-up -> Z-up)
    ob.data.transform(ob.matrix_world)
    ob.matrix_world = Matrix.Identity(4)
    return ob


def place(ob, x, y, yaw=0.0):
    ob.data.transform(Matrix.Translation((x, y, 0)) @ Matrix.Rotation(math.radians(yaw), 4, 'Z'))
    ob.data.update()


def describe(ob):
    me = ob.data
    mats = []
    for m in me.materials:
        nodes = [n.type for n in m.node_tree.nodes]
        mats.append(f"{m.name}:{'/'.join(sorted(set(nodes)))}")
    return f'{ob.name}: tris={sum(len(p.vertices) - 2 for p in me.polygons)} custom_normals={me.has_custom_normals} ' \
           f'color_attrs={len(me.color_attributes)} mats={mats}'


def main():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    tree = import_glb(os.path.join(GLB, 'kap_tree_hero.glb'))
    cot = import_glb(os.path.join(GLB, 'kap_cottage.glb'))
    place(tree, 3.4, 2.4)
    place(cot, -3.6, 2.6)
    print(describe(tree)); print(describe(cot))
    rig = json.load(open(os.path.join(GLB, 'chr_lale.rig.json')))
    parts = {}
    for j in rig['joints']:
        parts[j['part']] = (import_glb(os.path.join(GLB, j['asset'] + '.glb')), Vector(j['pivot_blender']), j['parent'])
    # forward kinematics from the rig JSON (same maths the core will run)
    root = Matrix.Translation((0.2, 0.0, 0.0)) @ Matrix.Rotation(math.radians(58), 4, 'Z')
    mats = {}

    def world(n):
        if n in mats:
            return mats[n]
        ob, piv, parent = parts[n]
        pm = world(parent) if parent else root
        R = Euler(rig['pose_walk'].get(n, (0, 0, 0)), 'XYZ').to_matrix().to_4x4()
        mats[n] = pm @ Matrix.Translation(piv) @ R @ Matrix.Translation(-piv)
        return mats[n]
    for n in parts:
        world(n)
    for n, (ob, piv, parent) in parts.items():
        ob.data.transform(mats[n])
    lo = min(v.co.z for ob, _, _ in parts.values() for v in ob.data.vertices)
    for ob, _, _ in parts.values():
        ob.data.transform(Matrix.Translation((0, 0, -lo)))
    print(describe(parts['head'][0]))
    # plain ground (not part of the proof) + dawn lighting
    bpy.ops.mesh.primitive_plane_add(size=80, location=(0, 10, 0))
    g = bpy.context.active_object
    gm = bpy.data.materials.new('ground_flat')
    gm.node_tree.nodes['Principled BSDF'].inputs['Base Color'].default_value = (0.42, 0.45, 0.25, 1)
    gm.node_tree.nodes['Principled BSDF'].inputs['Roughness'].default_value = 1.0
    g.data.materials.append(gm)
    # window glow as the game would drive emit_window
    for m in bpy.data.materials:
        if m.name.startswith('emit_window'):
            bs = m.node_tree.nodes.get('Principled BSDF')
            if bs:
                bs.inputs['Emission Strength'].default_value = 1.6
    look.setup_render(RES, SAMPLES, exposure=look.MOODS['dawn']['exposure'], look=look.MOODS['dawn']['look'])
    look.world_sky('dawn'); look.add_sun('dawn')
    look.game_camera(0.0, 0.0)
    look.render(OUT)


if __name__ == '__main__':
    main()
