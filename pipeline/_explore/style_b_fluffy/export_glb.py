"""Export the hero tree, the cottage and Lale's puppet parts to .glb per TECH_SPEC 6.1, plus a
rig JSON for Lale, then audit every file (materials, alpha mode, vertex colours, textures,
triangles, size) by parsing the GLB JSON chunk directly.

usage: python export_glb.py [out_dir]
"""
import json
import os
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bpy
import numpy as np
from PIL import Image

import sbk
import assets as A
import characters as C

OUT = sys.argv[1] if len(sys.argv) > 1 and not sys.argv[1].startswith('-') else '/tmp/sunturn-style-b_fluffy/glb'
EXPORT_TEX_MAX = 1024


def vocab_name(mat_name):
    """Scene material names are '<asset>.<role>' or '<asset>_foliage'; glTF wants the role."""
    n = mat_name.lower()
    if 'foliage' in n or n.endswith('_vine') or n.endswith('_leaves'):
        return 'foliage'
    if 'emit_window' in n:
        return 'emit_window'
    if 'emit_lamp' in n:
        return 'emit_lamp'
    if 'metal' in n:
        return 'opaque_metal'   # NOTE: proposed vocabulary addition (metallic factor 0.85)
    return 'opaque'


def export_texture(im, max_px):
    """Write an export copy of a texture: <= max_px, JPEG for opaque, palette-quantised PNG for
    alpha-masked (alpha is binary anyway). Returns a Blender image that points at that file."""
    src = bpy.path.abspath(im.filepath)
    pim = Image.open(src)
    has_alpha = pim.mode == 'RGBA'
    if pim.size[0] > max_px:
        pim = pim.resize((max_px, max_px), Image.LANCZOS)
    os.makedirs(os.path.join(OUT, 'tex'), exist_ok=True)
    base = os.path.splitext(os.path.basename(src))[0]
    if has_alpha:
        a = np.array(pim)
        a[..., 3] = np.where(a[..., 3] > 127, 255, 0)
        q = Image.fromarray(a, 'RGBA').quantize(colors=256, method=Image.Quantize.FASTOCTREE)
        dst = os.path.join(OUT, 'tex', f'{base}_{max_px}.png'); q.save(dst, optimize=True)
    else:
        dst = os.path.join(OUT, 'tex', f'{base}_{max_px}.jpg'); pim.convert('RGB').save(dst, quality=88)
    ni = bpy.data.images.load(dst, check_existing=True)
    return ni


def retarget_textures(ob, max_px):
    for slot in ob.material_slots:
        if slot.material is None:
            continue
        for n in slot.material.node_tree.nodes:
            if n.type == 'TEX_IMAGE' and n.image is not None and not n.image.name.endswith(f'_{max_px}.png') \
                    and not n.image.name.endswith(f'_{max_px}.jpg'):
                n.image = export_texture(n.image, max_px)


def export_one(ob, path, max_px=EXPORT_TEX_MAX):
    retarget_textures(ob, max_px)
    """One mesh per file; transforms applied; materials renamed to the vocabulary."""
    for o in bpy.context.scene.objects:
        o.select_set(False)
    ob.select_set(True)
    bpy.context.view_layer.objects.active = ob
    with bpy.context.temp_override(object=ob, active_object=ob):
        bpy.ops.object.material_slot_remove_unused()
    renamed = []
    for slot in ob.material_slots:
        m = slot.material
        renamed.append((m, m.name))
    # rename in two passes to avoid name collisions inside this file
    for m, old in renamed:
        m.name = 'tmp__' + old
    for m, old in renamed:
        m.name = vocab_name(old)
    bpy.ops.export_scene.gltf(filepath=path, export_format='GLB', use_selection=True, export_yup=True,
                              export_apply=True, export_vertex_color='NONE', export_normals=True,
                              export_texcoords=True, export_materials='EXPORT', export_cameras=False,
                              export_lights=False, export_animations=False, export_skins=False,
                              export_morph=False, export_draco_mesh_compression_enable=False,
                              export_image_format='AUTO', export_tangents=False)
    for m, old in renamed:
        m.name = old


def audit(path):
    with open(path, 'rb') as f:
        data = f.read()
    magic, ver, length = struct.unpack('<III', data[:12])
    clen, ctype = struct.unpack('<II', data[12:20])
    js = json.loads(data[20:20 + clen])
    tris = 0
    attrs = set()
    for mesh in js['meshes']:
        for p in mesh['primitives']:
            attrs |= set(p['attributes'].keys())
            acc = js['accessors'][p['indices']]
            tris += acc['count'] // 3
    mats = []
    for m in js.get('materials', []):
        pbr = m.get('pbrMetallicRoughness', {})
        mats.append(dict(name=m.get('name'), alphaMode=m.get('alphaMode', 'OPAQUE'), doubleSided=m.get('doubleSided', False),
                         baseColorTexture='baseColorTexture' in pbr, metallic=pbr.get('metallicFactor', 1.0),
                         roughness=pbr.get('roughnessFactor', 1.0), emissive=m.get('emissiveFactor'),
                         ext=list(m.get('extensions', {}).keys())))
    imgs = []
    bin_off = 20 + clen + 8
    for im in js.get('images', []):
        bv = js['bufferViews'][im['bufferView']]
        raw = data[bin_off + bv.get('byteOffset', 0): bin_off + bv.get('byteOffset', 0) + bv['byteLength']]
        import io
        pim = Image.open(io.BytesIO(raw))
        imgs.append(dict(mime=im.get('mimeType'), size=pim.size, kb=round(len(raw) / 1024, 1)))
    return dict(file=os.path.basename(path), kb=round(len(data) / 1024, 1), objects=len(js['nodes']), meshes=len(js['meshes']),
                triangles=tris, attributes=sorted(attrs), vertex_colours=any(a.startswith('COLOR') for a in attrs),
                materials=mats, images=imgs, extensionsUsed=js.get('extensionsUsed', []))


def shrink_images(max_px=EXPORT_TEX_MAX):
    for im in bpy.data.images:
        if im.size[0] > max_px:
            im.scale(max_px, max_px)


def main():
    os.makedirs(OUT, exist_ok=True)
    report = []
    # --- tree ---
    sbk.reset_scene()
    tree, lobes = A.build_tree()
    tree.name = tree.data.name = 'kap_tree_hero'
    p = os.path.join(OUT, 'kap_tree_hero.glb'); export_one(tree, p, 512); report.append(audit(p))
    # --- cottage ---
    sbk.reset_scene()
    cot = A.build_cottage()
    cot.name = cot.data.name = 'kap_cottage'
    p = os.path.join(OUT, 'kap_cottage.glb'); export_one(cot, p); report.append(audit(p))
    # --- Lale parts (rest pose) + rig json ---
    sbk.reset_scene()
    P = C.build_lale()
    rig = {'id': 'chr_lale', 'joints': []}
    for name, (ob, piv, parent) in P.parts.items():
        p = os.path.join(OUT, f'{ob.name}.glb'); export_one(ob, p, 512); report.append(audit(p))
        rig['joints'].append({'part': name, 'asset': ob.name, 'parent': parent, 'pivot_blender': [round(c, 5) for c in piv]})
    rig['pose_walk'] = {k: list(v) for k, v in C.LALE_WALK.items()}
    with open(os.path.join(OUT, 'chr_lale.rig.json'), 'w') as f:
        json.dump(rig, f, indent=1)
    with open(os.path.join(OUT, 'export_report.json'), 'w') as f:
        json.dump(report, f, indent=1)
    for r in report:
        print(f"{r['file']:32s} {r['kb']:8.1f} KB tris={r['triangles']:6d} vc={r['vertex_colours']} "
              f"mats={[(m['name'], m['alphaMode'], m['doubleSided']) for m in r['materials']]} imgs={[(i['size'], i['kb']) for i in r['images']]}")


if __name__ == '__main__':
    main()
