"""Fits one generated townsperson (Tripo GLB) to the game: upright, facing the camera, feet on Z = 0, true height.

    python -I fit_npc.py --src <raw.glb> --out <fitted.glb> --id pk_npc_<cc> --height <m> [--yaw <deg>]
                         [--trim-below <fraction>] [--report <out.json>]

Blender coordinates: +X right, +Y away from the camera, +Z up; the figure's front faces -Y (toward the camera).
Only a rotation about Z, one uniform scale and a translation are applied, so the generator's mesh, UVs and its
three 2K pictures pass through unchanged; its vertex normals are written back turned by the same rotation and
read back to prove it.  The origin is between the feet on the ground.  --trim-below cuts away anything lower
than that fraction of the height above the lowest point (a stray plate under the feet), off by default.
"""
import argparse
import json
import math
import os
import sys

import bpy  # must come first: the bpy wheel exposes bmesh / mathutils only after it is imported
import bmesh
import numpy as np
from mathutils import Matrix, Vector


def parse():
    argv = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else sys.argv[1:]
    p = argparse.ArgumentParser()
    p.add_argument("--src", required=True)
    p.add_argument("--out", required=True)
    p.add_argument("--id", required=True)
    p.add_argument("--height", type=float, required=True)
    p.add_argument("--yaw", type=float, default=0.0, help="degrees about Z that turn the face toward -Y")
    p.add_argument("--trim-below", type=float, default=0.0)
    p.add_argument("--report", default=None)
    return p.parse_args(argv)


def corner_normals(mesh):
    n = np.empty(len(mesh.loops) * 3, dtype=np.float32)
    mesh.corner_normals.foreach_get("vector", n)
    return n.reshape(-1, 3).astype(np.float64)


def main():
    sys.stdout.reconfigure(encoding="utf-8", errors="replace")
    a = parse()
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.gltf(filepath=a.src)
    meshes = [o for o in bpy.data.objects if o.type == "MESH"]
    if not meshes:
        raise SystemExit("no mesh in " + a.src)
    for o in bpy.data.objects:
        o.select_set(o.type == "MESH")
    bpy.context.view_layer.objects.active = meshes[0]
    if len(meshes) > 1:
        bpy.ops.object.join()
    obj = bpy.context.view_layer.objects.active
    mesh = obj.data
    # the glTF Y-up node transform into the mesh, keeping the generator's normals (taken after the bake)
    world = obj.matrix_world.copy()
    before = corner_normals(mesh)
    mesh.transform(world)
    lin = np.array(world.to_3x3(), dtype=np.float64)
    nrm = before @ np.linalg.inv(lin)          # normals go with the inverse transpose
    nrm /= np.maximum(np.linalg.norm(nrm, axis=1, keepdims=True), 1e-12)
    obj.matrix_world = Matrix.Identity(4)
    for o in list(bpy.data.objects):
        if o is not obj:
            bpy.data.objects.remove(o, do_unlink=True)

    trimmed = 0
    if a.trim_below > 0.0:
        co = np.array([v.co[:] for v in mesh.vertices])
        z_cut = co[:, 2].min() + a.trim_below * (co[:, 2].max() - co[:, 2].min())
        bm = bmesh.new()
        bm.from_mesh(mesh)
        doomed = [v for v in bm.verts if v.co.z < z_cut]
        trimmed = len(doomed)
        bmesh.ops.delete(bm, geom=doomed, context="VERTS")
        bm.to_mesh(mesh)
        bm.free()
        nrm = None   # the corners changed: the computed normals stand (said in the report)

    co = np.array([v.co[:] for v in mesh.vertices])
    lo = co.min(axis=0)
    hi = co.max(axis=0)
    raw_h = float(hi[2] - lo[2])
    s = a.height / raw_h
    # the feet: the middle of what lies in the lowest 4 % of the height
    foot = co[co[:, 2] <= lo[2] + 0.04 * raw_h]
    cx, cy = float(foot[:, 0].mean()), float(foot[:, 1].mean())
    rot = Matrix.Rotation(math.radians(a.yaw), 4, "Z")
    m = Matrix.Translation(Vector((0.0, 0.0, 0.0))) @ Matrix.Diagonal(Vector((s, s, s, 1.0))) @ rot @ \
        Matrix.Translation(Vector((-cx, -cy, -float(lo[2]))))
    mesh.transform(m)
    mesh.update()
    normals_info = {"kept": False}
    if nrm is not None:
        r = np.array(rot.to_3x3(), dtype=np.float64)
        want = nrm @ r.T
        mesh.normals_split_custom_set(want.tolist())
        mesh.update()
        back = corner_normals(mesh)
        dots = np.clip(np.einsum("ij,ij->i", back, want), -1.0, 1.0)
        off = np.degrees(np.arccos(dots))
        normals_info = {"kept": True, "corners": int(len(off)), "read_back_max_deg": round(float(off.max()), 3),
                        "read_back_over_1deg": int((off > 1.0).sum())}
    for i, mat in enumerate(mesh.materials):
        if mat is not None:
            mat.name = f"M_{a.id}_tripo" if i == 0 else f"M_{a.id}_tripo{i + 1}"
    co = np.array([v.co[:] for v in mesh.vertices])
    lo2 = co.min(axis=0)
    hi2 = co.max(axis=0)

    os.makedirs(os.path.dirname(os.path.abspath(a.out)), exist_ok=True)
    for o in bpy.data.objects:
        o.select_set(o is obj)
    obj.name = a.id
    bpy.ops.export_scene.gltf(filepath=a.out, export_format="GLB", use_selection=True, export_yup=True,
                              export_apply=True, export_texcoords=True, export_normals=True, export_tangents=False,
                              export_materials="EXPORT", export_image_format="AUTO", export_image_quality=95,
                              export_cameras=False, export_lights=False, export_animations=False, export_extras=False)
    rep = {
        "id": a.id, "src": os.path.basename(a.src), "out": os.path.basename(a.out),
        "height_m": round(float(hi2[2] - lo2[2]), 3), "scale": round(s, 5), "yaw_deg": a.yaw,
        "bounds_min_m": [round(float(x), 3) for x in lo2], "bounds_max_m": [round(float(x), 3) for x in hi2],
        "triangles": int(sum(len(p.vertices) - 2 for p in mesh.polygons)),
        "materials": [m_.name for m_ in mesh.materials if m_ is not None],
        "trimmed_vertices": trimmed, "generator_normals": normals_info,
        "bytes": os.path.getsize(a.out),
    }
    print("[fit]", json.dumps(rep))
    if a.report:
        with open(a.report, "w", encoding="utf-8") as fh:
            json.dump(rep, fh, indent=2)


if __name__ == "__main__":
    main()
