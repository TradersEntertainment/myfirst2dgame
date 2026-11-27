"""Ingest an external GLB (Tripo, other generators, hand-made models) into a contract asset.

usage (from pipeline/):
  python -m cozykit.ingest <file.glb> --intent <intent.json> [--out <root>] [--preview] [--force]

Pipeline: decode (EXT_meshopt_compression / KHR_mesh_quantization via Node + gltf-transform, see
tools/gltf_decode.mjs) -> import into an empty Blender scene -> flatten every mesh into ONE object
(transforms applied, hierarchy removed) -> turn the front to -Y (intent yaw) -> optional
decimation to a triangle budget -> scale to the true size in metres -> origin on the ground at the footprint
centre -> materials rebuilt from the vocabulary with re-encoded textures (base colour, ORM, normal,
sized per profile) -> the normal export (export.py) -> sidecar -> validate -> optional preview.

Intent JSON (one object, or a list of them for several files in one call):
  {"id": "kap_fountain_a", "profile": "cinematic", "category": "prop_medium", "layer": "play",
   "sway": "none", "tags": ["stone", "water"],
   "size": {"axis": "height", "metres": 2.0},      axis: height | length (longest horizontal) |
                                                    width (x) | depth (y)
   "yaw": -90,                                      degrees about up, applied first: front -> -Y
   "budget": 30000,                                 decimate above this (default: category budget)
   "texture_px": 1024,                              cap (default: the profile's tex_max_px)
   "textures": {"normal": true, "orm": true, "occlusion": true},
   "slots": {"*": "opaque"},                        source material name (or '*') -> slot name
   "roughness": null, "metallic": null,             force factors (drops the ORM image)
   "sockets": {...S-space...}, "notes": "...", "size_reason": "..."}
Byte-stable like generated assets: the source hash covers the input file, the intent and the kit.
"""
import hashlib
import io
import json
import math
import os
import shutil
import subprocess
import sys
import time

from . import glb as glbmod
from . import paths, registry, vocab
from . import profile as profmod

DECODE_EXT = ('EXT_meshopt_compression', 'KHR_mesh_quantization')
UNSUPPORTED_EXT = ('KHR_draco_mesh_compression', 'KHR_texture_basisu')
TOOLS = os.environ.get('SUNTURN_TRIPO_TOOLS', '/tmp/sunturn-tripo-tools')
DECODER = os.path.join(paths.KIT_DIR, 'tools', 'gltf_decode.mjs')
INGEST_SOURCES = ('ingest.py', 'tools/gltf_decode.mjs', 'prep.py')


class IngestError(Exception):
    pass


def sha1_bytes(b):
    return hashlib.sha1(b).hexdigest()


def decode_if_needed(src):
    """Return a path Blender can import. Decoded copies are cached by input hash under /tmp."""
    with open(src, 'rb') as f:
        raw = f.read()
    g = glbmod.read_glb(raw)
    used = g.json.get('extensionsUsed', [])
    bad = [e for e in used if e in UNSUPPORTED_EXT]
    if bad:
        raise IngestError('%s uses %s, which the ingest cannot decode yet' % (src, bad))
    if not any(e in DECODE_EXT for e in used):
        return src, used, []
    out = os.path.join(paths.cache_dir('ingest/decoded'), sha1_bytes(raw)[:20] + '.glb')
    if not os.path.exists(out):
        if not shutil.which('node'):
            raise IngestError('node is needed to decode %s (extensions %s)' % (src, used))
        if not os.path.isdir(os.path.join(TOOLS, 'node_modules', '@gltf-transform')):
            raise IngestError('gltf-transform is not installed: npm install --prefix %s @gltf-transform/core '
                              '@gltf-transform/extensions @gltf-transform/functions meshoptimizer' % TOOLS)
        r = subprocess.run(['node', DECODER, src, out], capture_output=True, text=True, timeout=300)
        if r.returncode != 0 or not os.path.exists(out):
            raise IngestError('decode failed: %s' % (r.stderr or r.stdout)[-2000:])
    after = glbmod.read_glb(out).json.get('extensionsUsed', [])
    return out, used, after


# ---------------------------------------------------------------------------------------------
# Blender side
# ---------------------------------------------------------------------------------------------

def _flatten(name):
    """All mesh objects -> one mesh object, world transforms applied, everything else deleted."""
    import bpy
    from . import geo
    meshes = [o for o in bpy.context.scene.objects if o.type == 'MESH']
    if not meshes:
        raise IngestError('the file holds no mesh')
    for o in meshes:
        mw = o.matrix_world.copy()
        o.parent = None
        o.matrix_world = mw
    for o in list(bpy.context.scene.objects):
        if o.type != 'MESH':
            bpy.data.objects.remove(o, do_unlink=True)
    for o in meshes:
        if o.data.users > 1:
            o.data = o.data.copy()
        geo.apply(o)
        for m in list(o.modifiers):
            o.modifiers.remove(m)
    ctx = bpy.context
    for o in meshes:
        o.select_set(True)
    ctx.view_layer.objects.active = meshes[0]
    if len(meshes) > 1:
        with ctx.temp_override(active_object=meshes[0], selected_editable_objects=meshes, selected_objects=meshes):
            bpy.ops.object.join()
    ob = meshes[0]
    ob.name = name
    ob.data.name = name
    while len(ob.data.uv_layers) > 1:
        ob.data.uv_layers.remove(ob.data.uv_layers[-1])
    if not ob.data.uv_layers:
        ob.data.uv_layers.new(name='UVMap')
    ob.data.uv_layers[0].name = 'UVMap'
    for a in list(ob.data.color_attributes):
        ob.data.color_attributes.remove(a)
    return ob


def _measure(ob, axis):
    from . import geo
    lo, hi = geo.bounds(ob)
    ext = hi - lo
    return {'height': ext[2], 'length': max(ext[0], ext[1]), 'width': ext[0], 'depth': ext[1]}[axis]


def _decimate(ob, target):
    import bpy
    from . import geo
    tris = geo.tri_count(ob)
    if tris <= target:
        return tris, tris
    mod = ob.modifiers.new('decimate', 'DECIMATE')
    mod.decimate_type = 'COLLAPSE'
    mod.ratio = max(min(target / float(tris) * 0.98, 1.0), 0.01)
    mod.use_collapse_triangulate = True
    dg = bpy.context.evaluated_depsgraph_get()
    me = bpy.data.meshes.new_from_object(ob.evaluated_get(dg))
    old = ob.data
    ob.modifiers.remove(mod)
    ob.data = me
    keep = old.name
    bpy.data.meshes.remove(old)
    me.name = keep
    me.shade_smooth()
    me.set_sharp_from_angle(angle=math.radians(60))
    return tris, geo.tri_count(ob)


def _pivot(ob):
    """Origin on the ground (lowest point z = 0) at the footprint centre (same rule as V15)."""
    import numpy as np
    from . import geo
    co = np.array([v.co[:] for v in ob.data.vertices])
    z0 = co[:, 2].min()
    fp = co[co[:, 2] <= z0 + vocab.FOOTPRINT_SLAB_M]
    cx = (fp[:, 0].min() + fp[:, 0].max()) / 2
    cy = (fp[:, 1].min() + fp[:, 1].max()) / 2
    geo.move(ob, loc=(-cx, -cy, -z0))


def _source_textures(mat):
    """{kind: bpy Image} from an imported material: base, orm (via Separate Color), normal, emissive,
    plus 'alpha' when the base colour alpha is linked, and the constant factors."""
    out = {}
    nt = mat.node_tree
    bs = next((n for n in nt.nodes if n.bl_idname == 'ShaderNodeBsdfPrincipled'), None)
    if bs is None:
        return out

    def upstream_image(sock, depth=0):
        for l in sock.links:
            n = l.from_node
            if n.bl_idname == 'ShaderNodeTexImage':
                return n.image
            if depth < 4:
                for i in n.inputs:
                    im = upstream_image(i, depth + 1)
                    if im is not None:
                        return im
        return None
    out['base'] = upstream_image(bs.inputs['Base Color'])
    out['alpha'] = bs.inputs['Alpha'].is_linked
    r = upstream_image(bs.inputs['Roughness'])
    m = upstream_image(bs.inputs['Metallic'])
    out['orm'] = r or m
    out['normal'] = upstream_image(bs.inputs['Normal'])
    out['emissive'] = upstream_image(bs.inputs['Emission Color'])
    out['rough'] = bs.inputs['Roughness'].default_value
    out['metal'] = bs.inputs['Metallic'].default_value
    out['color'] = tuple(bs.inputs['Base Color'].default_value[:3])
    return out


def _image_bytes(im):
    if im.packed_file is not None:
        return bytes(im.packed_file.data)
    import bpy
    with open(bpy.path.abspath(im.filepath_raw), 'rb') as f:
        return f.read()


def encode_texture(raw, px, kind, alpha=False, quality=None):
    """Decode any PIL-readable image, fit into px, encode deterministically. Base colour with alpha
    -> PNG (binary alpha); base -> JPEG q88; ORM -> JPEG q90; normal -> JPEG q92 (see COZYKIT.md)."""
    from PIL import Image
    im = Image.open(io.BytesIO(raw))
    im.load()
    w, h = im.size
    s = min(1.0, float(px) / max(w, h))
    size = (max(1, int(round(w * s))), max(1, int(round(h * s))))
    buf = io.BytesIO()
    if kind == 'base' and alpha:
        im = im.convert('RGBA')
        if im.size != size:
            im = im.resize(size, Image.LANCZOS)
        import numpy as np
        a = np.asarray(im).copy()
        a[..., 3] = np.where(a[..., 3] > 127, 255, 0)
        Image.fromarray(a, 'RGBA').save(buf, 'PNG', optimize=True)
        return buf.getvalue(), 'png'
    im = im.convert('RGB')
    if im.size != size:
        im = im.resize(size, Image.LANCZOS)
    q = quality or {'base': 88, 'orm': 90, 'normal': 92, 'emissive': 88}[kind]
    im.save(buf, 'JPEG', quality=q, optimize=True, progressive=False, subsampling=0 if kind == 'normal' else 2)
    return buf.getvalue(), 'jpg'


def _rebuild_materials(ob, intent, P, cache):
    """Replace every imported material by a vocabulary slot material with re-encoded textures."""
    import bpy
    from . import materials
    tex_cfg = dict({'normal': True, 'orm': True, 'occlusion': True}, **intent.get('textures', {}))
    px = min(int(intent.get('texture_px', P.tex_max_px)), P.tex_max_px)
    slot_map = intent.get('slots', {})
    used_idx = sorted(set(p.material_index for p in ob.data.polygons))
    src_mats = [ob.data.materials[i] if i < len(ob.data.materials) else None for i in used_idx]
    names = []
    for i, m in enumerate(src_mats):
        nm = slot_map.get(m.name if m else '', slot_map.get('*', 'opaque'))
        if len(src_mats) > 1 and nm in names:
            nm = '%s_m%d' % (nm.split('_', 1)[0], i)
        names.append(nm)
    if len(names) > P.max_slots:
        raise IngestError('%d materials, profile %s allows %d (map several to one slot only if they share textures)'
                          % (len(names), P.name, P.max_slots))
    images = {}
    new = []
    for i, (m, slot) in enumerate(zip(src_mats, names)):
        if not vocab.slot_ok(slot):
            raise IngestError('slot name %r is not in the vocabulary' % slot)
        st = _source_textures(m) if m is not None else {}
        beh = vocab.slot_behaviour(slot)

        def make(kind, img, alpha=False):
            if img is None:
                return None
            data, ext = encode_texture(_image_bytes(img), px, kind, alpha=alpha)
            stem = '%s_%s_%s' % (intent['id'], slot, kind)
            path = os.path.join(cache, stem + '.' + ext)
            with open(path, 'wb') as f:
                f.write(data)
            images[stem] = path
            return materials.load_image(path, stem, 'sRGB' if kind in ('base', 'emissive') else 'Non-Color')
        base = make('base', st.get('base'), alpha=(beh == 'foliage'))
        orm = make('orm', st.get('orm')) if tex_cfg['orm'] and intent.get('roughness') is None else None
        nrm = make('normal', st.get('normal')) if tex_cfg['normal'] else None
        rough = intent.get('roughness', st.get('rough', 0.8))
        metal = intent.get('metallic', st.get('metal', 0.0))
        if m is not None:
            m.name = '__src_%d' % i
        new.append(materials.slot_material(slot, image=base, color=st.get('color', (0.8, 0.8, 0.8)), rough=rough,
                                           metal=metal, normal=nrm, orm=orm, occlusion=tex_cfg['occlusion'],
                                           emit=float(intent.get('emit', 0.0)) if beh == 'emit' else 0.0))
    remap = {old: k for k, old in enumerate(used_idx)}
    idx = [remap[p.material_index] for p in ob.data.polygons]
    ob.data.materials.clear()
    for mat in new:
        ob.data.materials.append(mat)
    for p, k in zip(ob.data.polygons, idx):
        p.material_index = k
    for m in list(bpy.data.materials):
        if m.name.startswith('__src_'):
            bpy.data.materials.remove(m)
    return images, names, px


def ingest_one(src, intent, intent_path, out_root=None, force=False):
    from . import export, geo
    from .registry import AssetSpec
    import bpy
    aid = intent['id']
    set_name = intent.get('set', aid.split('_', 1)[0])
    P = profmod.get(intent.get('profile', 'cinematic'))
    cat = intent['category']
    if cat not in P.budgets:
        raise IngestError('category %r unknown in profile %s' % (cat, P.name))
    spec = AssetSpec(aid, None, set_name, os.path.abspath(intent_path), cat, intent.get('layer', 'play'),
                     intent.get('sway', 'none'), intent.get('tags', []), P.budgets[cat], intent.get('origin', 'ground'),
                     intent.get('size_reason'), intent.get('notes'), P.name)
    with open(src, 'rb') as f:
        src_bytes = f.read()
    h = hashlib.sha1()
    h.update(src_bytes)
    h.update(json.dumps(intent, sort_keys=True).encode())
    h.update(registry.kit_hash().encode())
    for f in INGEST_SOURCES:
        with open(os.path.join(paths.KIT_DIR, f), 'rb') as fh:
            h.update(fh.read())
    shash = h.hexdigest()
    mdir = paths.mesh_dir(set_name, out_root)
    sc_old = export.read_sidecar(os.path.join(mdir, aid + '.asset.json'))
    if not force and sc_old and sc_old.get('source_hash') == shash and os.path.exists(os.path.join(mdir, aid + '.glb')):
        return {'skipped': True, 'spec': spec}
    t0 = time.time()
    plain, ext_before, ext_after = decode_if_needed(src)
    geo.reset_scene()
    bpy.ops.import_scene.gltf(filepath=plain)
    prep_log = []
    if intent.get('prep'):                  # cozykit/prep.py (added for KF1): pose / keep / cut / weld / grade
        from . import prep
        prep.before_flatten(intent['prep'], intent_path, prep_log)
    ob = _flatten(aid)
    tris_in = geo.tri_count(ob)
    yaw = math.radians(float(intent.get('yaw', 0.0)))
    if yaw:
        geo.move(ob, rot=(0, 0, yaw))
    if intent.get('prep'):
        prep.after_orient(ob, intent['prep'], prep_log)
    target = int(intent.get('budget', P.budgets[cat]))
    target = min(target, P.budgets[cat])
    before, after = _decimate(ob, target)
    size = intent.get('size')               # after decimation, which can shave the extremes
    scale = 1.0
    if size:
        cur = _measure(ob, size.get('axis', 'height'))
        if cur <= 0:
            raise IngestError('cannot measure %s' % size)
        scale = float(size['metres']) / cur
        geo.move(ob, scale=(scale, scale, scale))
    _pivot(ob)
    cache = paths.cache_dir('ingest/tex/' + shash[:20])
    images, slots, px = _rebuild_materials(ob, intent, P, cache)
    sockets = intent.get('sockets', {})
    res = export.export_asset(ob, spec, images, sockets, out_root, source_hash=shash,
                              generator=paths.rel_to_repo(intent_path))
    res.update({'skipped': False, 'spec': spec, 'tris_in': tris_in, 'tris_out': after, 'scale': scale,
                'ext_before': ext_before, 'ext_after': ext_after, 'slots': slots, 'texture_px': px,
                'seconds': time.time() - t0, 'src_bytes': len(src_bytes), 'prep': prep_log})
    return res


def main(argv=None):
    argv = list(sys.argv[1:] if argv is None else argv)

    def opt(name):
        if name in argv:
            i = argv.index(name)
            v = argv[i + 1]
            del argv[i:i + 2]
            return v
        return None
    intent_path = opt('--intent')
    out_root = opt('--out')
    flags = {a for a in argv if a.startswith('--')}
    files = [a for a in argv if not a.startswith('--')]
    if not files or not intent_path:
        print(__doc__)
        return 2
    with open(intent_path, encoding='utf-8') as f:
        intents = json.load(f)
    if isinstance(intents, dict):
        intents = [intents]
    if len(intents) != len(files):
        print('ingest: %d files but %d intents' % (len(files), len(intents)))
        return 2
    from .validate import check_file
    rc = 0
    for src, intent in zip(files, intents):
        try:
            r = ingest_one(src, intent, intent_path, out_root, force='--force' in flags)
        except IngestError as e:
            print('FAIL  %s: %s' % (intent.get('id'), e))
            rc = 1
            continue
        spec = r['spec']
        if r['skipped']:
            print('skip  %s (unchanged)' % spec.id)
        else:
            a = r['analysis']
            print('ingest %s: %s -> %s' % (spec.id, os.path.basename(src), paths.rel_to_repo(r['glb'])))
            print('       decoded %s -> %s; tris %d -> %d; scale %.4f; slots %s; textures %s; %.0f KB (source %.0f KB); %.1fs'
                  % (r['ext_before'] or '-', r['ext_after'] or '-', r['tris_in'], a['triangles'], r['scale'],
                     ','.join(r['slots']), ', '.join('%s %dx%d %.0fKB' % (t['name'], t['size'][0], t['size'][1],
                                                                          t['bytes'] / 1024.0) for t in a['textures']),
                     r['bytes'] / 1024.0, r['src_bytes'] / 1024.0, r['seconds']))
            for line in r.get('prep', []):
                print('       prep: %s' % line)
        rep = check_file(os.path.join(paths.mesh_dir(spec.set, out_root), spec.id + '.glb'))
        for c, m in rep.errors:
            print('      error %s %s' % (c, m))
        for c, m in rep.warnings:
            if not (c == 'V13' and 'preview' in m):
                print('      warn  %s %s' % (c, m))
        print('       validate [%s]: %s' % (rep.profile, 'OK' if rep.ok else 'FAIL'))
        rc |= 0 if rep.ok else 1
        if '--preview' in flags and rep.ok:
            from . import studio
            outs = studio.preview(spec, out_root)
            print('       preview %s' % ', '.join(paths.rel_to_repo(o) for o in outs))
    return rc


if __name__ == '__main__':
    sys.exit(main())
