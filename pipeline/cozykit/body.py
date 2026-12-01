"""Body stage 2: the heroine's rigged body as an asset of the project (the kit's road, for a skinned figure).

usage (from pipeline/, with the venv's python: bpy for the FBX):
  BODY_WORK=<the folder rig_extras.py used> python -m cozykit.body ship --tag r3_e [--out <root>] [--no-fbx]
  python -m cozykit.body check [<root>]

In (written by the stage-1 recipe, docs/handoff/reports/body__stage1_PROGRESS.md, "THE RECIPE"):
  pipeline/body/out/<tag>/<tag>_body.glb + manifest.json   the skinned body Blender exported (rig_extras.py)
  pipeline/body/rest_<tag>.json                            her rest file (the lab's measures, the solve's bones)
  <BODY_WORK>/<tag>_rig.blend                              the same rig in Blender (for the FBX)
Out, under the repository (or --out R):
  Sunturn/SourceAssets/bodies/body_<tag>.glb    the glTF exactly as rig_extras.py exported it (route "glb")
  Sunturn/SourceAssets/bodies/body_<tag>.fbx    an FBX of the same rig written by Blender with the settings of PC round 11
                                                (route "fbx": the one route the engine is known to make a skeletal mesh
                                                from: docs/ue_api_facts.json, unreal.AssetImportTask, rounds 7 and 11)
  Sunturn/SourceAssets/bodies/body_<tag>.asset.json   the sidecar (cozykit-body/1): both routes with bytes and SHA-1,
                                                every bone (rest order) with its parent, the textures, the rest file's SHA-1
  Sunturn/Content/Sunturn/Data/body/rest_<tag>.json   a byte copy of her rest file (the lab reads it in the game)
  Sunturn/Content/Sunturn/Data/body.json        which figure the game wears (st_lab_wear.h): tag, asset, rest; its
                                                "picture" (how the shell draws her: SunturnBody.cpp) is kept as it is
The editor setup (Content/Python/sunturn_setup) imports the routes in the order of config.BODY_ROUTES into
/Game/Sunturn/Gen/Body/<asset>/ (cooked: under Gen) and lists the skeletal mesh in gen_manifest.json "skeletal".

Axes (no rotation anywhere): scene S = (x, y, z) is Blender (x, z, y) (wear.py's swap); the FBX keeps Blender's axes
(axis_forward -Y, axis_up Z, as round 11's lale_draft_rigged.fbx) and Interchange reads Blender's (Xb, Yb, Zb) as
Unreal (Xb, -Yb, Zb) (round 11: "her front is UE +Y and her left UE +X" for a figure facing -Y; no import rotation);
the glTF's +Y-up axes reach Unreal as the kit's do (sidecar S = (xg, yg, -zg), Unreal = 100 (x, -z, y)). Both give
Unreal = 100 (x, -z, y) of S, the shell's mapping (SunturnSpace.h).
"""
import hashlib
import json
import os
import shutil
import sys

from . import glb as glbmod
from . import paths

FORMAT = 'cozykit-body/1'
DATA_FORMAT = 'sunturn-body/1'
SET = 'bodies'
ROUTES = ('fbx', 'glb')            # the setup's order (config.BODY_ROUTES): the verified route first
SIZE_HARD = 8 * 1024 * 1024       # the brief's limit for a file of the repository
BODY_DIR = os.path.join(paths.PIPELINE_DIR, 'body')
GENERATOR = 'pipeline/cozykit/body.py'
# The FBX of PC round 11 (pipeline/charmotion/build_rig.py export(): 112 bones, no import rotation, ~10 us a pose)
FBX_KW = dict(use_selection=True, object_types={'ARMATURE', 'MESH'}, add_leaf_bones=False, bake_anim=False,
              path_mode='COPY', embed_textures=True, apply_unit_scale=True, apply_scale_options='FBX_SCALE_NONE',
              axis_forward='-Y', axis_up='Z', primary_bone_axis='Y', secondary_bone_axis='X',
              use_armature_deform_only=False, mesh_smooth_type='FACE')


def asset_id(tag):
    return 'body_' + tag


def bodies_dir(root=None):
    return os.path.join(paths.out_root(root), 'Sunturn', 'SourceAssets', SET)


def data_dir(root=None):
    return os.path.join(paths.out_root(root), 'Sunturn', 'Content', 'Sunturn', 'Data')


def _sha1(data):
    return hashlib.sha1(data).hexdigest()


def _read(path):
    with open(path, 'rb') as f:
        return f.read()


def _write_if_changed(path, data):
    if isinstance(data, str):
        data = data.encode('utf-8')
    if os.path.exists(path) and _read(path) == data:
        return False
    os.makedirs(os.path.dirname(path), exist_ok=True)
    tmp = path + '.tmp%d' % os.getpid()
    with open(tmp, 'wb') as f:
        f.write(data)
    os.replace(tmp, path)
    return True


def glb_skin(raw):
    """(joint names in the skin's order, extensions used, triangles, textures) of a skinned GLB."""
    g = glbmod.read_glb(raw)
    js = g.json
    nodes = js.get('nodes', [])
    skins = js.get('skins', [])
    joints = [nodes[j].get('name', '') for j in skins[0].get('joints', [])] if skins else []
    tris = 0
    for mesh in js.get('meshes', []):
        for prim in mesh.get('primitives', []):
            if 'indices' in prim:
                tris += js['accessors'][prim['indices']]['count'] // 3
    tex = []
    for im in js.get('images', []):
        tex.append({'name': im.get('name', ''), 'mime': im.get('mime_type', '')})
    return joints, list(js.get('extensionsUsed', [])), tris, tex, [m.get('name', '') for m in js.get('materials', [])]


def work_dir():
    return os.environ.get('BODY_WORK', '/tmp/sunturn_body_work')


def write_fbx(tag, fbx_path, log=print):
    """The rig blend rig_extras.py saved -> one FBX with its textures embedded (Blender; round 11's settings)."""
    import bpy   # noqa: WPS433 (the venv's bpy; only this function needs Blender)
    blend = os.path.join(work_dir(), tag + '_rig.blend')
    if not os.path.exists(blend):
        raise SystemExit('cozykit.body: %s not found: run the recipe (rig_extras.py) with the same BODY_WORK first' % blend)
    bpy.ops.wm.open_mainfile(filepath=blend)
    scratch = os.path.join(work_dir(), 'fbx_tex_' + tag)
    os.makedirs(scratch, exist_ok=True)
    for im in bpy.data.images:
        if im.size[0] > 2048:
            im.scale(2048, 2048)
        if im.packed_file is not None:
            # unpacked to the work folder so that the FBX can embed it (build_rig.py's way)
            normal = 'Normal' in im.name
            im.filepath_raw = os.path.join(scratch, im.name + ('.png' if normal else '.jpg'))
            im.file_format = 'PNG' if normal else 'JPEG'
            im.save()
    arms = [o for o in bpy.data.objects if o.type == 'ARMATURE']
    if len(arms) != 1:
        raise SystemExit('cozykit.body: %s has %d armatures (expected 1)' % (blend, len(arms)))
    arm = arms[0]
    meshes = [o for o in bpy.data.objects if o.type == 'MESH' and (o.parent is arm or any(
        m.type == 'ARMATURE' and m.object is arm for m in o.modifiers))]
    for o in bpy.data.objects:
        o.select_set(o is arm or o in meshes)
    bpy.context.view_layer.objects.active = arm
    os.makedirs(os.path.dirname(fbx_path), exist_ok=True)
    bpy.ops.export_scene.fbx(filepath=fbx_path, **FBX_KW)
    log('[body] fbx written: %s (%d bytes; armature %s, %d bones, meshes %s)' % (
        fbx_path, os.path.getsize(fbx_path), arm.name, len(arm.data.bones), ', '.join(o.name for o in meshes)))
    return arm.name, len(arm.data.bones)


def ship(tag, out_root=None, fbx=True, log=print):
    """Her body into SourceAssets/bodies/ and the game's data. Returns the sidecar dict."""
    src_glb = os.path.join(BODY_DIR, 'out', tag, tag + '_body.glb')
    src_man = os.path.join(BODY_DIR, 'out', tag, 'manifest.json')
    src_rest = os.path.join(BODY_DIR, 'rest_%s.json' % tag)
    for p in (src_glb, src_man, src_rest):
        if not os.path.exists(p):
            raise SystemExit('cozykit.body: %s not found: run the recipe for tag %s first' % (p, tag))
    aid = asset_id(tag)
    out = bodies_dir(out_root)
    glb_raw = _read(src_glb)
    rest_raw = _read(src_rest)
    man = json.loads(_read(src_man).decode('utf-8'))
    rest = json.loads(rest_raw.decode('utf-8'))
    joints, ext, tris, tex, mats = glb_skin(glb_raw)
    names = [b['name'] for b in rest['bones']]
    problems = []
    if [b['name'] for b in man['bones']] != names:
        problems.append('manifest.json and the rest file list different bones')
    if sorted(joints) != sorted(names):
        problems.append('the GLB skin\'s joints are not the rest file\'s bones (%d / %d)' % (len(joints), len(names)))
    if any(e in ext for e in ('EXT_meshopt_compression', 'KHR_mesh_quantization', 'KHR_draco_mesh_compression')):
        problems.append('the GLB is compressed (%s): the engine imports nothing from such a skin (round 7)' % ', '.join(ext))
    if problems:
        raise SystemExit('cozykit.body: ' + '; '.join(problems))
    glb_path = os.path.join(out, aid + '.glb')
    fbx_path = os.path.join(out, aid + '.fbx')
    _write_if_changed(glb_path, glb_raw)
    armature = None
    if fbx:
        armature, _n = write_fbx(tag, fbx_path, log)
    routes = []
    for route in ROUTES:
        p = fbx_path if route == 'fbx' else glb_path
        if not os.path.exists(p):
            continue
        raw = _read(p)
        if len(raw) > SIZE_HARD:
            raise SystemExit('cozykit.body: %s is %d bytes, over the 8 MB limit' % (p, len(raw)))
        routes.append({'route': route, 'file': os.path.basename(p), 'bytes': len(raw), 'sha1': _sha1(raw)})
    bones = [{'name': b['name'], 'parent': names[b['parent']] if b['parent'] >= 0 else None} for b in rest['bones']]
    skirt = rest.get('skirt') or {}
    hair = rest.get('hair') or {}
    sc = {
        'format': FORMAT,
        'assetId': aid,
        'set': SET,
        'tag': tag,
        'routes': routes,
        'route_order': list(ROUTES),
        'armature_bone': armature or 'rig',
        'bone_count': len(names),
        'bones': bones,
        'chains': {'skirt': [c['bones'] for c in skirt.get('chains', [])], 'hair': list(hair.get('bones', []))},
        'height_m': rest.get('height'),
        'triangles': tris,
        'materials': mats,
        'textures': tex,
        'rest': 'pipeline/body/rest_%s.json' % tag,
        'rest_sha1': _sha1(rest_raw),
        'glb_source': paths.rel_to_repo(src_glb),
        'generator': GENERATOR,
        'source_hash': _sha1(_read(os.path.abspath(__file__)) + glb_raw + rest_raw),
        'notes': ('%s: the generated figure %s, rigged (80 UE-mannequin bones%s), %d triangles; routes tried by the setup '
                  'in this order: %s' % (aid, rest.get('source', '?').rsplit('/_explore/', 1)[-1], (
                      ' + %d of the coat and hair' % (len(names) - 80)) if len(names) > 80 else '', tris, ', '.join(ROUTES))),
    }
    _write_if_changed(os.path.join(out, aid + '.asset.json'), json.dumps(sc, indent=2, ensure_ascii=False) + '\n')
    # the game's data: the rest file as Blender wrote it (byte copy) and the one file naming the figure
    dd = data_dir(out_root)
    _write_if_changed(os.path.join(dd, 'body', 'rest_%s.json' % tag), rest_raw)
    wear = {'format': DATA_FORMAT, 'tag': tag, 'asset': aid, 'rest': 'body/rest_%s.json' % tag,
            'rest_source': 'pipeline/body/rest_%s.json' % tag}
    # her picture (the shell's scale, clip speeds, squash and the staff's carry: "picture") is the game's own tuning, not
    # the figure's: a new ship keeps it as it is
    old = os.path.join(dd, 'body.json')
    if os.path.exists(old):
        try:
            kept = json.loads(_read(old).decode('utf-8')).get('picture')
        except (ValueError, AttributeError):
            kept = None
        if kept is not None:
            wear['picture'] = kept
    _write_if_changed(os.path.join(dd, 'body.json'), json.dumps(wear, indent=1) + '\n')
    log('[body] %s: %s; %d bones, %d triangles, textures %s; data body.json + body/rest_%s.json' % (
        aid, ', '.join('%s %d bytes' % (r['route'], r['bytes']) for r in routes), len(names), tris,
        ', '.join(t['name'] for t in tex), tag))
    return sc


def check(root=None):
    """Every body in SourceAssets/bodies/ against its sidecar, its rest file and the game's data. Returns problems."""
    problems = []
    d = bodies_dir(root)
    if not os.path.isdir(d):
        return problems
    for name in sorted(os.listdir(d)):
        if not name.endswith('.asset.json'):
            continue
        sc = json.loads(_read(os.path.join(d, name)).decode('utf-8'))
        aid = sc.get('assetId')
        if sc.get('format') != FORMAT or name != '%s.asset.json' % aid:
            problems.append('%s: not a %s sidecar of its own id' % (name, FORMAT))
            continue
        for r in sc.get('routes', []):
            p = os.path.join(d, r['file'])
            if not os.path.exists(p):
                problems.append('%s: route %s: %s missing' % (aid, r['route'], r['file']))
                continue
            raw = _read(p)
            if len(raw) != r['bytes'] or _sha1(raw) != r['sha1']:
                problems.append('%s: route %s: %s differs from its sidecar' % (aid, r['route'], r['file']))
            if len(raw) > SIZE_HARD:
                problems.append('%s: %s over 8 MB' % (aid, r['file']))
            if r['route'] == 'glb':
                joints, ext, _t, _x, _m = glb_skin(raw)
                if sorted(joints) != sorted(b['name'] for b in sc['bones']):
                    problems.append('%s: the GLB skin does not have the sidecar\'s bones' % aid)
                if ext:
                    problems.append('%s: the GLB uses extensions %s' % (aid, ext))
        rest_path = os.path.join(paths.out_root(root), sc['rest'])
        if not os.path.exists(rest_path):
            problems.append('%s: %s missing' % (aid, sc['rest']))
        else:
            rest_raw = _read(rest_path)
            if _sha1(rest_raw) != sc['rest_sha1']:
                problems.append('%s: %s changed since the body was shipped (ship it again)' % (aid, sc['rest']))
            rest = json.loads(rest_raw.decode('utf-8'))
            if [b['name'] for b in rest['bones']] != [b['name'] for b in sc['bones']]:
                problems.append('%s: the sidecar\'s bones are not the rest file\'s' % aid)
            copy = os.path.join(data_dir(root), 'body', os.path.basename(sc['rest']))
            if os.path.exists(copy) and _read(copy) != rest_raw:
                problems.append('%s: Data/body/%s is not a byte copy of %s' % (aid, os.path.basename(copy), sc['rest']))
    return problems


def main(argv=None):
    argv = list(sys.argv[1:] if argv is None else argv)
    if not argv or argv[0] not in ('ship', 'check'):
        print(__doc__)
        return 2
    cmd = argv.pop(0)

    def opt(name, default=None):
        if name in argv:
            i = argv.index(name)
            return argv[i + 1]
        return default
    if cmd == 'ship':
        tag = opt('--tag')
        if not tag:
            print('cozykit.body ship: --tag <tag> is needed')
            return 2
        ship(tag, opt('--out'), fbx='--no-fbx' not in argv)
        probs = check(opt('--out'))
    else:
        probs = check(argv[0] if argv else None)
    for p in probs:
        print('cozykit.body: ' + p)
    print('cozykit.body: %s' % ('ok' if not probs else '%d problems' % len(probs)))
    return 0 if not probs else 1


if __name__ == '__main__':
    sys.exit(main())
