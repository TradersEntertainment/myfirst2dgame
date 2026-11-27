"""clay.export -- TECH_SPEC 6.1 export: low-poly copy, UVs, baked base-colour texture, plain glTF PBR.

For an authored (high-res, vertex-painted, procedural-shader) object:
  1. duplicate -> decimate to the triangle budget -> smart-UV unwrap
  2. Cycles 'EMIT' bake of the *base-colour graph* (paint attribute x brush/stone/wood patterns)
     from the high-res source onto the low-res target (selected-to-active) into one sRGB atlas
  3. replace materials with plain glTF-friendly Principled: baseColor texture, roughness/metallic
     factors, emissive factor + strength, double-sided + alpha MASK for 'foliage'
  4. strip every custom attribute, export one-mesh GLB (+Y up, no vertex colours, no Draco)
  5. read the GLB back and verify / measure (triangles, textures, size, forbidden features)
"""
import json
import os
import struct

import bpy
import numpy as np

from . import core as C


def _bake_source_materials(src):
    """Swap the source's materials for emission-of-base-colour twins (returns restore info)."""
    saved = [s.material for s in src.material_slots]
    for i, slot in enumerate(src.material_slots):
        m = slot.material
        if m is None:
            continue
        bm = bpy.data.materials.new(m.name + "__bake")
        nt, N, L = C._nodes(bm)
        out = N.new("ShaderNodeOutputMaterial")
        em = N.new("ShaderNodeEmission")
        if m.get("clay_kind") == "paint":
            L.new(C.paint_base_color_graph(nt, N, L), em.inputs["Color"])
        else:
            bsdf = [n for n in m.node_tree.nodes if n.type == "BSDF_PRINCIPLED"][0]
            em.inputs["Color"].default_value = bsdf.inputs["Base Color"].default_value
        L.new(em.outputs[0], out.inputs["Surface"])
        slot.material = bm
    return saved


def _restore(src, saved):
    for slot, m in zip(src.material_slots, saved):
        tmp = slot.material
        slot.material = m
        if tmp and tmp.name.endswith("__bake"):
            bpy.data.materials.remove(tmp)


def _target_material(src_mat, img, name):
    """Plain PBR material for export, named from the TECH_SPEC vocabulary."""
    m = bpy.data.materials.new(name)
    nt, N, L = C._nodes(m)
    out = N.new("ShaderNodeOutputMaterial")
    bs = N.new("ShaderNodeBsdfPrincipled")
    L.new(bs.outputs[0], out.inputs["Surface"])
    tex = N.new("ShaderNodeTexImage")
    tex.image = img
    tex.interpolation = "Linear"
    kind = src_mat.get("clay_kind", "paint") if src_mat else "paint"
    bs.inputs["Metallic"].default_value = 0.0
    bs.inputs["Specular IOR Level"].default_value = 0.5
    if kind == "emit":
        sb = [n for n in src_mat.node_tree.nodes if n.type == "BSDF_PRINCIPLED"][0]
        bs.inputs["Base Color"].default_value = sb.inputs["Base Color"].default_value
        bs.inputs["Emission Color"].default_value = sb.inputs["Emission Color"].default_value
        bs.inputs["Emission Strength"].default_value = sb.inputs["Emission Strength"].default_value
        bs.inputs["Roughness"].default_value = 0.4
    else:
        L.new(tex.outputs["Color"], bs.inputs["Base Color"])
        bs.inputs["Roughness"].default_value = float(src_mat.get("rough", 0.82)) if src_mat else 0.82
    if name == "foliage":
        m.use_backface_culling = False
        # glTF exporter writes alphaMode MASK for alpha routed through a Math 'Round' node
        # solid clay foliage has no holes: constant alpha 1 through 'Round' -> MASK without
        # forcing a second (PNG, alpha) copy of the atlas into the file
        one = N.new("ShaderNodeValue")
        one.outputs[0].default_value = 1.0
        rnd = N.new("ShaderNodeMath")
        rnd.operation = "ROUND"
        L.new(one.outputs[0], rnd.inputs[0])
        L.new(rnd.outputs[0], bs.inputs["Alpha"])
        try:
            m.surface_render_method = "DITHERED"
        except Exception:
            pass
    else:
        m.use_backface_culling = True
    N.active = tex
    return m


def make_export_mesh(src, asset_id, max_tris, tex_px=512, margin=4, out_dir=None, uv_margin=0.004):
    """Build the low-poly, texture-baked twin of src (src is left untouched)."""
    sc = bpy.context.scene
    sc.render.engine = "CYCLES"
    sc.cycles.samples = 4
    sc.cycles.use_denoising = False
    sc.render.threads_mode = "FIXED"
    sc.render.threads = 2
    lo = C.duplicate(src, asset_id)
    C.apply_transform(lo)
    C.decimate_to(lo, max_tris)
    # UV unwrap
    for o in bpy.context.view_layer.objects:
        o.select_set(False)
    lo.select_set(True)
    bpy.context.view_layer.objects.active = lo
    if True:
        bpy.ops.object.mode_set(mode="EDIT")
        bpy.ops.mesh.select_all(action="SELECT")
        bpy.ops.uv.smart_project(angle_limit=1.15, island_margin=uv_margin, area_weight=0.0, scale_to_bounds=True)
        bpy.ops.object.mode_set(mode="OBJECT")
    img = bpy.data.images.new(asset_id + "_bc", tex_px, tex_px, alpha=True)
    img.colorspace_settings.name = "sRGB"
    img.generated_color = (0.5, 0.5, 0.5, 1)
    src_mats = [s.material for s in lo.material_slots]
    # target materials, one per source slot (same atlas image)
    for i, slot in enumerate(lo.material_slots):
        sm = slot.material
        nm = sm.name if sm else "opaque"
        slot.material = _target_material(sm, img, nm.split(".")[0])
    # exact vocabulary names (rename any authoring material that holds the name)
    for slot in lo.material_slots:
        m = slot.material
        base = m.name.split(".")[0]
        other = bpy.data.materials.get(base)
        if other is not None and other != m:
            other.name = base + "__auth"
        m.name = base
    # bake (high-res source -> low-res target)
    saved = _bake_source_materials(src)
    for o in bpy.context.scene.objects:
        o.select_set(False)
    src.select_set(True)
    lo.select_set(True)
    bpy.context.view_layer.objects.active = lo
    bk = sc.render.bake
    bk.use_selected_to_active = True
    bk.use_cage = False
    bk.cage_extrusion = 0.03
    bk.max_ray_distance = 0.15
    bk.margin = margin
    bk.margin_type = "EXTEND"
    with C._ctx([src, lo], lo):
        bpy.ops.object.bake(type="EMIT", use_selected_to_active=True, cage_extrusion=0.03, max_ray_distance=0.15,
                            margin=margin)
    _restore(src, saved)
    # strip custom attributes (no vertex colours / extra data in the export)
    for a in [a.name for a in lo.data.attributes if not a.is_internal and a.name in ("paint", "stone", "woodv", "woodh", "brush")]:
        lo.data.attributes.remove(lo.data.attributes[a])
    for ca in list(lo.data.color_attributes):
        lo.data.color_attributes.remove(ca)
    if out_dir:
        img.filepath_raw = os.path.join(out_dir, asset_id + "_bc.png")
        img.file_format = "PNG"
        img.save()
    return lo, img


def export_glb(ob, path):
    for o in bpy.context.scene.objects:
        o.select_set(False)
    ob.select_set(True)
    bpy.context.view_layer.objects.active = ob
    with C._ctx([ob], ob):
        bpy.ops.export_scene.gltf(filepath=path, export_format="GLB", use_selection=True, export_yup=True,
                                  export_apply=True, export_vertex_color="NONE", export_normals=True,
                                  export_draco_mesh_compression_enable=False, export_image_format="JPEG",
                                  export_image_quality=85, export_materials="EXPORT", export_cameras=False,
                                  export_lights=False, export_animations=False, export_skins=False,
                                  export_morph=False, export_texcoords=True, export_tangents=False)
    # hand the vocabulary names back to the authoring materials
    for slot in ob.material_slots:
        m = slot.material
        if m is None:
            continue
        base = m.name
        m.name = base + "__exported"
        auth = bpy.data.materials.get(base + "__auth")
        if auth is not None:
            auth.name = base
    return path


def read_glb_json(path):
    with open(path, "rb") as f:
        data = f.read()
    magic, ver, length = struct.unpack_from("<III", data, 0)
    clen, ctype = struct.unpack_from("<II", data, 12)
    js = json.loads(data[20:20 + clen].decode())
    binoff = 20 + clen + 8
    return js, data, binoff


def verify_glb(path, budget):
    js, data, binoff = read_glb_json(path)
    rep = {"file": os.path.basename(path), "kb": round(os.path.getsize(path) / 1024, 1)}
    meshes = js.get("meshes", [])
    rep["meshes"] = len(meshes)
    rep["nodes"] = len(js.get("nodes", []))
    tris = 0
    attrs = set()
    for m in meshes:
        for p in m["primitives"]:
            attrs |= set(p["attributes"].keys())
            acc = js["accessors"][p["indices"]]
            tris += acc["count"] // 3
    rep["triangles"] = tris
    rep["attributes"] = sorted(attrs)
    rep["vertex_colours"] = any(a.startswith("COLOR") for a in attrs)
    mats = []
    for m in js.get("materials", []):
        pbr = m.get("pbrMetallicRoughness", {})
        mats.append({"name": m.get("name"), "baseColorTexture": "baseColorTexture" in pbr,
                     "roughness": pbr.get("roughnessFactor"), "metallic": pbr.get("metallicFactor"),
                     "alphaMode": m.get("alphaMode", "OPAQUE"), "doubleSided": m.get("doubleSided", False),
                     "emissive": m.get("emissiveFactor"),
                     "emissive_strength": m.get("extensions", {}).get("KHR_materials_emissive_strength", {}).get("emissiveStrength"),
                     "extensions": sorted(m.get("extensions", {}).keys())})
    rep["materials"] = mats
    sizes = []
    for im in js.get("images", []):
        bv = js["bufferViews"][im["bufferView"]]
        blob = data[binoff + bv.get("byteOffset", 0): binoff + bv.get("byteOffset", 0) + bv["byteLength"]]
        w = h = None
        if blob[:2] == b"\xff\xd8":
            i = 2
            while i < len(blob):
                if blob[i] != 0xFF:
                    i += 1
                    continue
                mk = blob[i + 1]
                if mk in (0xC0, 0xC1, 0xC2):
                    h, w = struct.unpack(">HH", blob[i + 5:i + 9])
                    break
                i += 2 + struct.unpack(">H", blob[i + 2:i + 4])[0]
        elif blob[:4] == b"\x89PNG":
            w, h = struct.unpack(">II", blob[16:24])
        sizes.append((im.get("mimeType"), w, h))
    rep["images"] = sizes
    rep["extensionsUsed"] = js.get("extensionsUsed", [])
    rep["ok"] = (rep["meshes"] == 1 and not rep["vertex_colours"] and tris <= budget and
                 "KHR_draco_mesh_compression" not in rep["extensionsUsed"] and
                 all((s[1] or 0) <= 1024 for s in sizes))
    return rep


def patch_foliage_mask(path, cutoff=0.5):
    """Blender's exporter only writes alphaMode MASK when alpha comes from a texture; our clay
    foliage is solid, so we set MASK + cutoff on 'foliage' materials directly in the GLB JSON
    (no second alpha image needed). Pure JSON edit, chunk re-padded."""
    js, data, binoff = read_glb_json(path)
    changed = False
    for m in js.get("materials", []):
        if m.get("name") == "foliage":
            m["alphaMode"] = "MASK"
            m["alphaCutoff"] = cutoff
            m["doubleSided"] = True
            changed = True
    if not changed:
        return False
    clen = struct.unpack_from("<I", data, 12)[0]
    rest = data[20 + clen:]
    txt = json.dumps(js, separators=(",", ":")).encode()
    txt += b" " * ((4 - len(txt) % 4) % 4)
    out = struct.pack("<III", 0x46546C67, 2, 12 + 8 + len(txt) + len(rest)) + struct.pack("<II", len(txt), 0x4E4F534A) + txt + rest
    with open(path, "wb") as f:
        f.write(out)
    return True
