"""Export proof, step 2: a FRESH empty Blender scene that only imports the exported GLB files
(hero tree, cottage, Lale's parts re-assembled from rig_lale.json) and renders them with the
dawn lighting through the game camera. This is what Unreal receives.

usage: /opt/sunturn/venv/bin/python from_glb.py [--res 1600x900] [--samples 64]
"""
import argparse
import json
import math
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)

import bpy  # noqa: E402
import bmesh  # noqa: E402

from clay import characters as CH  # noqa: E402
from clay import core as C  # noqa: E402
from clay import scene as S  # noqa: E402

GLB = "/tmp/sunturn-style-a_clay/glb"
OUT = "/home/user/myfirst2dgame/previews/_explore/style_a_clay"


def import_glb(path):
    before = set(bpy.data.objects)
    bpy.ops.import_scene.gltf(filepath=path)
    new = [o for o in bpy.data.objects if o not in before]
    meshes = [o for o in new if o.type == "MESH"]
    assert len(meshes) == 1, (path, new)
    return meshes[0]


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--res", default="1600x900")
    ap.add_argument("--samples", type=int, default=64)
    ap.add_argument("--tag", default="from_glb")
    a = ap.parse_args(sys.argv[1:])
    C.reset_scene()
    m = S.MOODS["dawn"]
    # ground: a plain glTF-style material (no vertex colours, no procedural nodes)
    bm = bmesh.new()
    bmesh.ops.create_grid(bm, x_segments=1, y_segments=1, size=60)
    me = bpy.data.meshes.new("ground")
    bm.to_mesh(me)
    bm.free()
    g = C.new_mesh_object("ground", me)
    gm = bpy.data.materials.new("ground")
    bs = gm.node_tree.nodes.get("Principled BSDF")
    bs.inputs["Base Color"].default_value = tuple(C.hexc("#b89a78")) + (1,)
    bs.inputs["Roughness"].default_value = 0.9
    g.data.materials.append(gm)
    tree = import_glb(os.path.join(GLB, "kap_tree_hero.glb"))
    tree.location = (3.6, 2.2, 0)
    cot = import_glb(os.path.join(GLB, "kap_cottage.glb"))
    cot.location = (-3.9, 2.6, 0)
    rig = json.load(open(os.path.join(GLB, "rig_lale.json")))
    P = CH.Puppet.__new__(CH.Puppet)
    P.name, P.parts, P.parent = "lale", {}, {}
    for j in rig["joints"]:
        ob = import_glb(os.path.join(GLB, j["asset"] + ".glb"))
        ob.rotation_mode = "XYZ"
        ob.rotation_euler = (0, 0, 0)
        ob.location = j["pivot"]
        P.parts[j["part"]] = ob
        P.parent[j["part"]] = j["parent"]
    bpy.context.view_layer.update()
    P.link_hierarchy()
    CH.pose_lale_walk(P)
    P.place((0.6, -0.1, 0.0), 42)
    win = (-3.9 + 1.05, 2.6 - 1.6 - 0.08, 1.05 + 0.41)
    mm = dict(m)
    mm["lamp_w"] = 0.0
    mm["candle_w"] = 0.0
    S.build_lights(mm, (0, 0, 0), win, (0, 0, 0))
    S.build_world(m)
    S.game_camera(cx=0.0)
    S.setup_render(tuple(int(v) for v in a.res.split("x")), a.samples)
    print("[from_glb] objects:", len(bpy.data.objects), "materials:", sorted({mt.name for mt in bpy.data.materials}))
    S.render_and_post(m, os.path.join(OUT, a.tag + ".png"), tag=a.tag)


if __name__ == "__main__":
    main()
