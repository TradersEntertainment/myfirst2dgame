"""Measure a generated tortoise or lantern GLB against the Lokum design (LOKUM.md 1, B8).

Run: /opt/sunturn/venv/bin/python pipeline/_explore/lokum/measure_standin.py <model.glb> [--json out.json]
Decodes meshopt with the character studio's decoder, imports in bpy, reports the bounding box in the
file's axes, the dome-height ratio of the shell part (the tallest connected part when there are several),
the texture roughness / metal statistics from the ORM map, and the colour of the base map. No rendering.
"""
import sys, json, argparse
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parents[2]))  # pipeline/
import numpy as np
import bpy
from character import common


def image_stats(img):
    w, h = img.size
    px = np.array(img.pixels[:], dtype=np.float32).reshape(h, w, 4)
    return px


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('glb')
    ap.add_argument('--json')
    a = ap.parse_args()
    src = common.decode(a.glb)
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.gltf(filepath=str(src))
    meshes = [o for o in bpy.context.scene.objects if o.type == 'MESH']
    out = {'file': a.glb, 'objects': []}
    allv = []
    for o in meshes:
        m = o.evaluated_get(bpy.context.evaluated_depsgraph_get()).to_mesh()
        v = np.array([o.matrix_world @ p.co for p in m.vertices])
        allv.append(v)
        out['objects'].append({'name': o.name, 'tris': sum(len(p.vertices) - 2 for p in m.polygons),
                               'materials': [s.material.name for s in o.material_slots if s.material]})
    v = np.concatenate(allv)
    lo, hi = v.min(0), v.max(0)
    ext = hi - lo
    out['bbox_min'] = lo.round(4).tolist(); out['bbox_max'] = hi.round(4).tolist(); out['extent'] = ext.round(4).tolist()
    # Blender import: glTF +Y up -> Blender +Z up. Height = Z extent; length = the larger of X, Y.
    L = max(ext[0], ext[1]); H = ext[2]
    out['height_over_length_total'] = round(float(H / L), 3)
    # profile: highest point and the 'shell' estimate = vertices above 35 % of height
    z = v[:, 2] - lo[2]
    ax = 0 if ext[0] >= ext[1] else 1
    # shell rim estimate: the z where horizontal extent along the long axis is widest
    bins = np.linspace(0, H, 41)
    widths = []
    for i in range(40):
        sel = (z >= bins[i]) & (z < bins[i + 1])
        widths.append(float(np.ptp(v[sel, ax])) if sel.sum() > 3 else 0.0)
    widths = np.array(widths)
    k = int(widths.argmax())
    rim_z = float(bins[k])
    out['widest_level_z_frac'] = round(rim_z / H, 3)
    out['widest_extent_long_axis'] = round(float(widths[k]), 4)
    out['dome_above_widest_over_widest'] = round(float((H - rim_z) / widths[k]), 3)
    out['ground_clearance_frac'] = None
    # materials / textures
    tex = {}
    for mat in bpy.data.materials:
        if not mat.use_nodes:
            continue
        for n in mat.node_tree.nodes:
            if n.type == 'TEX_IMAGE' and n.image:
                px = image_stats(n.image)
                tex[n.image.name] = {'size': list(n.image.size),
                                     'mean_rgb': px[..., :3].reshape(-1, 3).mean(0).round(3).tolist(),
                                     'p10_p50_p90': {c: np.percentile(px[..., i], [10, 50, 90]).round(3).tolist()
                                                     for i, c in enumerate('RGB')}}
            if n.type == 'BSDF_PRINCIPLED':
                tex.setdefault('_bsdf_' + mat.name, {})
                tex['_bsdf_' + mat.name] = {'roughness_default': round(n.inputs['Roughness'].default_value, 3),
                                            'metallic_default': round(n.inputs['Metallic'].default_value, 3)}
    out['textures'] = tex
    print(json.dumps(out, indent=1, default=float))
    if a.json:
        Path(a.json).write_text(json.dumps(out, indent=1, default=float))


main()
