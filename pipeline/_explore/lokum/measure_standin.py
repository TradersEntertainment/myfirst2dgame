"""Measure a generated tortoise or lantern GLB against the Lokum design (LOKUM.md 1, B8).

Run: /opt/sunturn/venv/bin/python pipeline/_explore/lokum/measure_standin.py <model.glb> [--json out.json]
Decodes meshopt with the character studio's decoder, imports in bpy, reports the bounding box in the
file's axes, the dome-height ratio of the shell part (the tallest connected part when there are several),
the texture roughness / metal statistics from the ORM map, the colour of the base map, and the B8.9 meter
(b8_9_chroma: OKLCh fraction of base-colour texels above C 0.065, median L / C). No rendering.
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


def oklch_from_srgb(rgb):
    """sRGB-encoded values in 0..1 (N x 3) -> OKLab L, chroma C (Ottosson 2020)."""
    c = np.where(rgb <= 0.04045, rgb / 12.92, ((rgb + 0.055) / 1.055) ** 2.4)
    m1 = np.array([[0.4122214708, 0.5363325363, 0.0514459929], [0.2119034982, 0.6806995451, 0.1073969566],
                   [0.0883024619, 0.2817188376, 0.6299787005]])
    m2 = np.array([[0.2104542553, 0.7936177850, -0.0040720468], [1.9779984951, -2.4285922050, 0.4505937099],
                   [0.0259040371, 0.7827717662, -0.8086757660]])
    lab = np.cbrt(c @ m1.T) @ m2.T
    return lab[:, 0], np.hypot(lab[:, 1], lab[:, 2])


def base_colour_images():
    """Images linked (directly) into a Principled BSDF's Base Color: the B8.9 meter's input."""
    out = []
    for mat in bpy.data.materials:
        if not mat.use_nodes:
            continue
        for n in mat.node_tree.nodes:
            if n.type == 'BSDF_PRINCIPLED':
                for l in n.inputs['Base Color'].links:
                    if l.from_node.type == 'TEX_IMAGE' and l.from_node.image:
                        out.append(l.from_node.image)
    return out


def chroma_pass(img, ceiling=0.065):
    """B8.9 / ART_DIRECTION 4.1: the fraction of base-colour texels above C 0.065 (OKLCh), median L and C.
    bpy's Image.pixels returns the stored (sRGB-encoded for 8-bit colour maps) values; texels with alpha < 0.5
    (outside the UV islands, when the map has alpha) are left out."""
    px = image_stats(img).reshape(-1, 4)
    if img.colorspace_settings.name not in ('sRGB',):
        return {'image': img.name, 'skipped': 'colour space %s, not sRGB' % img.colorspace_settings.name}
    px = px[px[:, 3] >= 0.5] if (px[:, 3] < 0.5).any() else px
    L, C = oklch_from_srgb(np.clip(px[:, :3].astype(np.float64), 0, 1))
    return {'image': img.name, 'texels': int(len(L)),
            'frac_above_C_%.3f' % ceiling: round(float((C > ceiling).mean()), 4),
            'pass_98pct_at_or_below': bool((C <= ceiling).mean() >= 0.98),
            'median_L': round(float(np.median(L)), 3), 'median_C': round(float(np.median(C)), 4),
            'p90_C': round(float(np.percentile(C, 90)), 4), 'p99_C': round(float(np.percentile(C, 99)), 4)}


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
    out['b8_9_chroma'] = [chroma_pass(img) for img in base_colour_images()]
    print(json.dumps(out, indent=1, default=float))
    if a.json:
        Path(a.json).write_text(json.dumps(out, indent=1, default=float))


main()
