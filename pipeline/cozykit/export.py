"""One merged object -> <assetId>.glb (+ normaliser) -> <assetId>.asset.json.

Exporter settings are the contract of TECH_SPEC 6.1: GLB, +Y up, transforms applied, normals
(custom split normals kept), TEXCOORD_0, no vertex colours, no tangents, no Draco, no cameras /
lights / animations / skins / morphs / extras. Images go into the file as the exact bytes of the
cached atlas files (the exporter embeds the source file bytes of an unmodified JPEG / PNG image;
the normaliser checks that and swaps them in if an exporter version ever re-encodes).

Byte stability: same generator + same kit -> identical .glb and sidecar. The Blender exporter is
deterministic for identical scenes (checked by tests/test_cozykit.py in two separate processes),
the encoders are deterministic (baseline JPEG, optimised PNG), sidecars have a fixed key order
and no timestamps, and a file is only (re)written when its bytes change.
"""
import json
import os

import bpy

from . import glb as glbmod
from . import paths, sidecar, vocab
from . import profile as profmod
from . import KIT_VERSION

EXPORT_KW = dict(export_format='GLB', use_selection=True, export_yup=True, export_apply=True,
                 export_vertex_color='NONE', export_normals=True, export_texcoords=True, export_tangents=False,
                 export_materials='EXPORT', export_image_format='AUTO', export_cameras=False, export_lights=False,
                 export_animations=False, export_skins=False, export_morph=False, export_extras=False,
                 export_draco_mesh_compression_enable=False)


class ExportError(Exception):
    pass


def write_if_changed(path, data):
    """Write bytes only when they differ from what is on disk. Returns True when written."""
    if isinstance(data, str):
        data = data.encode('utf-8')
    if os.path.exists(path):
        with open(path, 'rb') as f:
            if f.read() == data:
                return False
    os.makedirs(os.path.dirname(path), exist_ok=True)
    tmp = path + '.tmp%d' % os.getpid()
    with open(tmp, 'wb') as f:
        f.write(data)
    os.replace(tmp, path)
    return True


def _check_object(ob, spec):
    if ob is None or ob.type != 'MESH':
        raise ExportError('%s: the build function must return one mesh object' % spec.id)
    if ob.name != spec.id or ob.data.name != spec.id:
        raise ExportError('%s: object / mesh named %r / %r' % (spec.id, ob.name, ob.data.name))
    if ob.parent is not None or ob.children:
        raise ExportError('%s: hierarchy is not allowed' % spec.id)
    names = [m.name if m else None for m in ob.data.materials]
    mx = profmod.get(spec.profile).max_slots
    if None in names or not (1 <= len(names) <= mx):
        raise ExportError('%s: material slots %r (1..%d, no empty slots)' % (spec.id, names, mx))
    for n in names:
        if not vocab.slot_ok(n):
            raise ExportError('%s: material %r not in the vocabulary' % (spec.id, n))
    if len(set(names)) != len(names):
        raise ExportError('%s: duplicate material names %r' % (spec.id, names))
    if len(ob.data.color_attributes):
        for a in list(ob.data.color_attributes):
            ob.data.color_attributes.remove(a)


def normalise(raw, images):
    """Make the exported bytes canonical. images: {image name: source file path}.
    - every embedded image must be byte-identical to its source file (swap it in otherwise)
    - drop any 'extras' the exporter wrote
    Returns (bytes, list of what changed)."""
    g = glbmod.read_glb(raw)
    js = g.json
    changed = []
    replace = {}
    for i, im in enumerate(js.get('images', [])):
        src = images.get(im.get('name'))
        if src is None:
            raise ExportError('image %r in the export has no known source file' % im.get('name'))
        with open(src, 'rb') as f:
            want = f.read()
        if g.image_bytes(i) != want:
            replace[im['bufferView']] = want
            changed.append('image %s re-embedded from source bytes' % im['name'])
    dirty = bool(replace)
    for key in ('nodes', 'meshes', 'materials', 'images', 'scenes', 'textures'):
        for item in js.get(key, []):
            if 'extras' in item:
                del item['extras']
                dirty = True
                changed.append('extras dropped from %s' % key)
    if 'extras' in js:
        del js['extras']
        dirty = True
    if not dirty:
        return raw, changed
    g.json = js
    js2, b2 = glbmod.rebuild_bin(g, replace)
    return glbmod.pack_glb(js2, b2), changed


def export_asset(ob, spec, images, sockets_s, out_root=None, source_hash=None, generator=None):
    """Export, normalise, write sidecar. images: {blender image name: file}; sockets_s: S-space.
    Returns dict(glb=path, sidecar=path, analysis=..., wrote_glb=bool, wrote_sidecar=bool, notes=[])."""
    from . import registry
    if source_hash is None:
        source_hash = registry.source_hash(spec)
    if generator is None:
        generator = paths.rel_to_repo(spec.module_path)
    _check_object(ob, spec)
    for o in bpy.context.scene.objects:
        o.select_set(o == ob)
    bpy.context.view_layer.objects.active = ob
    tmp = os.path.join(paths.cache_dir('export'), '%s_%d.glb' % (spec.id, os.getpid()))
    res = bpy.ops.export_scene.gltf(filepath=tmp, **EXPORT_KW)
    if res != {'FINISHED'}:
        raise ExportError('%s: exporter returned %r' % (spec.id, res))
    with open(tmp, 'rb') as f:
        raw = f.read()
    os.remove(tmp)
    raw, notes = normalise(raw, images)
    out_dir = paths.mesh_dir(spec.set, out_root)
    glb_path = os.path.join(out_dir, spec.id + '.glb')
    wrote_glb = write_if_changed(glb_path, raw)
    a = sidecar.analyse(glbmod.read_glb(raw))
    sc = sidecar.make_sidecar(spec, glb_path, raw, a, paths.preview_rel(spec.set, spec.id),
                              generator, source_hash, KIT_VERSION, sockets_s)
    sc_path = os.path.join(out_dir, spec.id + '.asset.json')
    wrote_sc = write_if_changed(sc_path, sidecar.dumps(sc))
    return {'glb': glb_path, 'sidecar': sc_path, 'analysis': a, 'wrote_glb': wrote_glb, 'wrote_sidecar': wrote_sc,
            'notes': notes, 'bytes': len(raw), 'sidecar_doc': sc}


def read_sidecar(path):
    try:
        with open(path, encoding='utf-8') as f:
            return json.load(f)
    except (OSError, ValueError):
        return None
