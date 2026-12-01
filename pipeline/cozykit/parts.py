"""The parts splitter: a fitted creature GLB -> one GLB + sidecar per rigid moving part (REWORK_2026_12 §12, §16).

usage (from pipeline/, with the venv's python: numpy and pillow; no Blender):
  python -m cozykit.parts <creature.glb> <kind | spec.json> [--set foes] [--out R] [--param name=value ...]
                          [--no-preview] [--no-catalog]
    kind           a spec in cozykit/profiles/parts/<kind>.json (moth, beetle, crow, keeper1)
    --param        override one of the spec's params (the regions are fitted on the real model this way first)
    --set S        the set folder the parts go to (default: the spec's "set", else "foes")
    --out R        write under R instead of the repository (tests)

The foes and keepers are generated pieces (Tripo, on the owner's PC); the game poses them every frame from the portable
state as rigid parts (wings beat, claws snap, the cloak opens, the halberd swings), each about its pivot. This cuts
the fitted model into those parts:

  - every triangle goes, by its centroid, to the FIRST part (in the spec's order) whose region holds that centroid; the
    part whose region is "rest" (the body) takes every other one. Nothing is closed (the cut edges stay open: a part
    is posed against its neighbour, never seen alone), nothing is re-triangulated; UVs, normals, materials and their
    pictures are kept as they are (the pictures' bytes unchanged);
  - each part is written as pk_foe_<kind>_<part> (or the spec's own id pattern, e.g. pk_keeper1_<part>) with its pivot
    at the origin; its sidecar says where that pivot sits in the creature, the hinge axis, what a positive angle does,
    and the source it was cut from;
  - a preview of the parts pulled apart (exploded), each in its own colour, pivots and axes drawn:
    previews/assets/<set>/<id prefix>_parts.jpg.

Spec (format "cozykit-parts/1"):
  {"format": "cozykit-parts/1", "kind": "moth", "id": "pk_foe_moth_{part}", "set": "foes",
   "source": "...", "frame": "...", "units": "bounds" | "m", "category": "creature",
   "params": {"wing_root": 0.07, ...},
   "parts": [{"name": "wing_l", "region": [[prim, prim], [prim]], "pivot": [x, y, z], "axis": [x, y, z],
              "positive": "raises the wing", "about": "..."}, ...,
             {"name": "body", "region": "rest", "pivot": [...], "axis": [...], "positive": "..."}]}
  frame: the creature's own frame as fitted (cozykit.ingest): scene space S in metres, origin on the ground under its
         footprint; every spec here assumes the fit turned its head to +x (its left side toward +z, away from the
         camera). units "bounds": coordinates are fractions of the creature's bounding box on each axis (0 its min,
         1 its max), so a region fitted once survives a change of size; "m": metres in the frame.
  region: a list of alternatives (any one holds), each a list of primitives (all hold):
         {"slab": {"axis": "x"|"y"|"z", "min": v, "max": v}}            (either bound may be left out)
         {"box": {"min": [x, y, z], "max": [x, y, z]}}                  (an empty box holds nothing)
         {"half": {"point": [x, y, z], "normal": [x, y, z]}}            ((c - point) . normal >= 0, the normal in S)
  values: a number or a small expression of the params ("0.5 + wing_root", "-tilt", "2 * a - b").
  axis: a unit vector in S; a positive angle turns the part counter-clockwise as seen from the axis' tip looking back
        at the pivot ("positive" says what that does to this part).
Byte-stable for the same input (sorted, float32 output, no time stamps).
"""
import ast
import hashlib
import io
import json
import math
import os
import sys

import numpy as np

from . import KIT_VERSION
from . import glb as glbmod
from . import paths, sidecar, vocab
from . import profile as profmod

SPEC_DIR = os.path.join(paths.KIT_DIR, 'profiles', 'parts')
SPEC_FORMAT = 'cozykit-parts/1'
DEFAULT_SET = 'foes'
PALETTE = [(196, 168, 122), (120, 160, 196), (206, 120, 96), (132, 182, 128), (180, 132, 196), (214, 196, 104),
           (110, 190, 186), (200, 150, 170)]


class PartsError(Exception):
    pass


# ------------------------------------------------------------------------------------------------
# the spec
# ------------------------------------------------------------------------------------------------

_OPS = {ast.Add: lambda a, b: a + b, ast.Sub: lambda a, b: a - b, ast.Mult: lambda a, b: a * b,
        ast.Div: lambda a, b: a / b}


def value(v, params, where=''):
    """A number, or an expression of the params (numbers, names, + - * /, parentheses)."""
    if isinstance(v, bool):
        raise PartsError('%s: %r is not a number' % (where, v))
    if isinstance(v, (int, float)):
        return float(v)
    if not isinstance(v, str):
        raise PartsError('%s: %r is not a number or an expression' % (where, v))
    try:
        tree = ast.parse(v, mode='eval')
    except SyntaxError:
        raise PartsError('%s: cannot read %r' % (where, v))

    def ev(n):
        if isinstance(n, ast.Expression):
            return ev(n.body)
        if isinstance(n, ast.Constant) and isinstance(n.value, (int, float)) and not isinstance(n.value, bool):
            return float(n.value)
        if isinstance(n, ast.Name):
            if n.id not in params:
                raise PartsError('%s: %r names no param (params: %s)' % (where, n.id, ', '.join(sorted(params))))
            return float(params[n.id])
        if isinstance(n, ast.BinOp) and type(n.op) in _OPS:
            return _OPS[type(n.op)](ev(n.left), ev(n.right))
        if isinstance(n, ast.UnaryOp) and isinstance(n.op, (ast.USub, ast.UAdd)):
            x = ev(n.operand)
            return -x if isinstance(n.op, ast.USub) else x
        raise PartsError('%s: %r is not allowed in %r' % (where, type(n).__name__, v))
    return ev(tree)


def load_spec(kind_or_path):
    path = kind_or_path if kind_or_path.endswith('.json') else os.path.join(SPEC_DIR, kind_or_path + '.json')
    if not os.path.exists(path):
        known = sorted(f[:-5] for f in os.listdir(SPEC_DIR) if f.endswith('.json')) if os.path.isdir(SPEC_DIR) else []
        raise PartsError('no parts spec %s (known kinds: %s)' % (path, ', '.join(known)))
    with open(path, encoding='utf-8') as f:
        spec = json.load(f)
    spec['_path'] = path
    check_spec(spec)
    return spec


def check_spec(spec):
    if spec.get('format') != SPEC_FORMAT:
        raise PartsError('%s: format must be %r' % (spec.get('_path', 'spec'), SPEC_FORMAT))
    for key in ('kind', 'id', 'parts', 'params', 'units'):
        if key not in spec:
            raise PartsError('spec lacks %r' % key)
    if spec['units'] not in ('bounds', 'm'):
        raise PartsError('units must be "bounds" or "m"')
    if '{part}' not in spec['id']:
        raise PartsError('the id pattern %r has no {part}' % spec['id'])
    names = [p.get('name') for p in spec['parts']]
    if len(set(names)) != len(names) or not all(isinstance(n, str) and vocab.ID_RE.match(n) for n in names):
        raise PartsError('part names must be unique [a-z0-9_]: %r' % names)
    rest = [p['name'] for p in spec['parts'] if p.get('region') == 'rest']
    if len(rest) != 1:
        raise PartsError('exactly one part takes the "rest" (got %r)' % rest)
    for p in spec['parts']:
        for key in ('pivot', 'axis'):
            if not (isinstance(p.get(key), list) and len(p[key]) == 3):
                raise PartsError('part %s: %s must be [x, y, z]' % (p['name'], key))
        ax = [value(v, spec['params'], '%s.axis' % p['name']) for v in p['axis']]
        if math.sqrt(sum(a * a for a in ax)) < 1e-9:
            raise PartsError('part %s: a zero axis' % p['name'])
        if p['region'] != 'rest':
            if not (isinstance(p['region'], list) and p['region'] and all(isinstance(a, list) for a in p['region'])):
                raise PartsError('part %s: region is a list of alternatives, each a list of primitives' % p['name'])
            for alt in p['region']:
                for prim in alt:
                    if not (isinstance(prim, dict) and len(prim) == 1 and next(iter(prim)) in ('slab', 'box', 'half')):
                        raise PartsError('part %s: unknown primitive %r' % (p['name'], prim))


def part_id(spec, name):
    return spec['id'].format(part=name)


# ------------------------------------------------------------------------------------------------
# the creature
# ------------------------------------------------------------------------------------------------

def _node_matrix(node):
    if 'matrix' in node:
        return np.asarray(node['matrix'], np.float64).reshape(4, 4).T
    m = np.eye(4)
    t = node.get('translation', [0, 0, 0])
    q = node.get('rotation', [0, 0, 0, 1])
    s = node.get('scale', [1, 1, 1])
    x, y, z, w = q
    r = np.array([[1 - 2 * (y * y + z * z), 2 * (x * y - z * w), 2 * (x * z + y * w)],
                  [2 * (x * y + z * w), 1 - 2 * (x * x + z * z), 2 * (y * z - x * w)],
                  [2 * (x * z - y * w), 2 * (y * z + x * w), 1 - 2 * (x * x + y * y)]])
    m[:3, :3] = r * np.asarray(s, np.float64)[None, :]
    m[:3, 3] = t
    return m


def read_creature(g, log=print):
    """[(pos (n,3) G, nrm (n,3), uv (n,2) or None, idx (m,3), material index)] of every mesh node, node transforms
    applied (a fitted file has none). Other attributes (skins, colours, tangents) are dropped with a note."""
    js = g.json
    prims = []
    dropped = set()
    nodes = js.get('nodes', [])
    for ni, node in enumerate(nodes):
        if 'mesh' not in node:
            continue
        if 'skin' in node:
            dropped.add('skin (the parts are cut from the bind pose)')
        m = _node_matrix(node)
        # parents' transforms
        parent = {c: i for i, n in enumerate(nodes) for c in n.get('children', [])}
        k = ni
        while k in parent:
            k = parent[k]
            m = _node_matrix(nodes[k]) @ m
        mesh = js['meshes'][node['mesh']]
        for p in mesh['primitives']:
            if p.get('mode', 4) != 4:
                raise PartsError('a primitive is not triangles')
            a = p['attributes']
            for extra in sorted(a):
                if extra not in ('POSITION', 'NORMAL', 'TEXCOORD_0'):
                    dropped.add(extra)
            pos = np.asarray(g.accessor(a['POSITION'])[0], np.float64).reshape(-1, 3)
            nrm = np.asarray(g.accessor(a['NORMAL'])[0], np.float64).reshape(-1, 3) if 'NORMAL' in a else None
            uv = np.asarray(g.accessor(a['TEXCOORD_0'])[0], np.float64).reshape(-1, 2) if 'TEXCOORD_0' in a else None
            if 'indices' in p:
                idx = np.asarray(g.accessor(p['indices'])[0], np.int64).reshape(-1, 3)
            else:
                idx = np.arange(len(pos), dtype=np.int64).reshape(-1, 3)
            if not np.allclose(m, np.eye(4)):
                pos = pos @ m[:3, :3].T + m[:3, 3]
                if nrm is not None:
                    nm = np.linalg.inv(m[:3, :3]).T
                    nrm = nrm @ nm.T
                    nrm /= np.maximum(np.linalg.norm(nrm, axis=1, keepdims=True), 1e-12)
                if np.linalg.det(m[:3, :3]) < 0:
                    idx = idx[:, [0, 2, 1]]
            if nrm is None:
                nrm = _flat_normals(pos, idx)
                pos, idx, uv = _unweld(pos, idx, uv)
            prims.append([pos, nrm, uv, idx, p.get('material', 0)])
    if not prims:
        raise PartsError('no mesh in the file')
    for d in sorted(dropped):
        log('parts: dropped %s' % d)
    return prims


def _flat_normals(pos, idx):
    n = np.cross(pos[idx[:, 1]] - pos[idx[:, 0]], pos[idx[:, 2]] - pos[idx[:, 0]])
    n /= np.maximum(np.linalg.norm(n, axis=1, keepdims=True), 1e-12)
    return np.repeat(n, 3, 0)


def _unweld(pos, idx, uv):
    flat = idx.reshape(-1)
    return pos[flat], np.arange(len(flat)).reshape(-1, 3), (uv[flat] if uv is not None else None)


def to_s(p):
    """glTF -> scene space S (x, y, -z)."""
    return p * np.array([1.0, 1.0, -1.0])


# ------------------------------------------------------------------------------------------------
# regions
# ------------------------------------------------------------------------------------------------

class Frame:
    """The spec's units -> metres in S."""

    def __init__(self, units, lo, hi):
        self.units = units
        self.lo = np.asarray(lo, np.float64)
        self.hi = np.asarray(hi, np.float64)

    def point(self, p):
        p = np.asarray(p, np.float64)
        return self.lo + p * (self.hi - self.lo) if self.units == 'bounds' else p

    def coord(self, axis, v):
        return self.lo[axis] + v * (self.hi[axis] - self.lo[axis]) if self.units == 'bounds' else v


AXES = {'x': 0, 'y': 1, 'z': 2}


def holds(prim, c, frame, params, where):
    """Boolean mask: which centroids c (m,3 in S) the primitive holds."""
    kind, d = next(iter(prim.items()))
    if kind == 'slab':
        ax = AXES[d['axis']]
        m = np.ones(len(c), bool)
        if d.get('min') is not None:
            m &= c[:, ax] >= frame.coord(ax, value(d['min'], params, where))
        if d.get('max') is not None:
            m &= c[:, ax] <= frame.coord(ax, value(d['max'], params, where))
        return m
    if kind == 'box':
        lo = frame.point([value(v, params, where) for v in d['min']])
        hi = frame.point([value(v, params, where) for v in d['max']])
        return np.all((c >= lo) & (c <= hi), axis=1)
    if kind == 'half':
        p = frame.point([value(v, params, where) for v in d['point']])
        n = np.array([value(v, params, where) for v in d['normal']])
        return (c - p) @ n >= 0.0
    raise PartsError('%s: unknown primitive %s' % (where, kind))


def assign(spec, centroids, frame, params):
    """Part index per triangle (by centroid, first region that holds it; the rest to the 'rest' part)."""
    owner = np.full(len(centroids), -1, np.int64)
    rest = None
    for k, p in enumerate(spec['parts']):
        if p['region'] == 'rest':
            rest = k
            continue
        free = owner < 0
        hit = np.zeros(len(centroids), bool)
        for alt in p['region']:
            m = np.ones(len(centroids), bool)
            for prim in alt:
                m &= holds(prim, centroids, frame, params, 'part %s' % p['name'])
            hit |= m
        owner[free & hit] = k
    owner[owner < 0] = rest
    return owner


# ------------------------------------------------------------------------------------------------
# writing the parts
# ------------------------------------------------------------------------------------------------

def pack_part(pid, g, prims, pivot_g):
    """GLB bytes of one part: its triangles per source primitive, moved so its pivot is at the origin; the source's
    materials and pictures it uses (bytes unchanged)."""
    js = g.json
    used_mats = sorted(set(m for _, _, _, _, m in prims))
    mat_index = {m: i for i, m in enumerate(used_mats)}
    tex_used = []
    mats = []
    for m in used_mats:
        mat = json.loads(json.dumps(js['materials'][m])) if js.get('materials') else {'name': 'opaque'}

        def remap(d):
            t = d['index']
            if t not in tex_used:
                tex_used.append(t)
            d['index'] = tex_used.index(t)
        for key in ('normalTexture', 'occlusionTexture', 'emissiveTexture'):
            if key in mat:
                remap(mat[key])
        pbr = mat.get('pbrMetallicRoughness', {})
        for key in ('baseColorTexture', 'metallicRoughnessTexture'):
            if key in pbr:
                remap(pbr[key])
        mat.pop('extras', None)
        mats.append(mat)
    images = []
    for t in tex_used:
        src = js['textures'][t]['source']
        im = js['images'][src]
        images.append((im.get('name', '%s_%d' % (pid, len(images))), im['mimeType'], g.image_bytes(src)))
    plist = []
    for pos, nrm, uv, idx, m in prims:
        n = np.linalg.norm(nrm, axis=1, keepdims=True)
        nrm = nrm / np.where(n > 0, n, 1.0)
        e = {'pos': [float(v) for v in np.round((pos - pivot_g).astype(np.float32), 6).ravel()],
             'nrm': [float(v) for v in nrm.astype(np.float32).ravel()],
             'idx': [int(v) for v in idx.ravel()], 'material': mat_index[m]}
        if uv is not None:
            e['uv'] = [float(v) for v in uv.astype(np.float32).ravel()]
        plist.append(e)
    raw = glbmod.write_glb(pid, plist, mats, images=images, generator='cozykit parts (cut from a fitted creature)')
    used = sorted({x for mt in mats for x in mt.get('extensions', {})})
    if used:
        g2 = glbmod.read_glb(raw)
        g2.json['extensionsUsed'] = used
        raw = glbmod.pack_glb(g2.json, g2.bin)
    return raw


class _Spec:
    def __init__(self, pid, set_name, prof, category, notes, size_reason):
        self.id = pid
        self.set = set_name
        self.profile = prof
        self.category = category
        self.tags = [set_name, 'part', 'moving']
        self.layer = 'play'
        self.sway = 'none'
        self.origin = 'custom'
        self.budget = profmod.get(prof).budgets[category]
        self.notes = notes
        self.size_reason = size_reason


def _r(v):
    return sidecar._r(v)


def split(creature_glb, spec, set_name=None, out_root=None, overrides=None, preview=True, catalog=True, log=print):
    """Cut the creature into its parts. Returns (ids, errors)."""
    from .export import write_if_changed
    from .validate import check_file
    with open(creature_glb, 'rb') as f:
        src_bytes = f.read()
    g = glbmod.read_glb(src_bytes)
    packed = [e for e in g.json.get('extensionsUsed', []) if e in ('EXT_meshopt_compression', 'KHR_mesh_quantization',
                                                                  'KHR_draco_mesh_compression')]
    if packed:
        raise PartsError('%s is compressed (%s): fit it with cozykit.ingest first (it decodes, scales, turns and grounds '
                         'the model)' % (os.path.basename(creature_glb), ', '.join(packed)))
    prims = read_creature(g, log)
    params = dict(spec['params'])
    for k, v in sorted((overrides or {}).items()):
        if k not in params:
            raise PartsError('--param %s: the spec has no such param (params: %s)' % (k, ', '.join(sorted(params))))
        params[k] = float(v)
    src_sc = None
    sc_path = creature_glb[:-4] + '.asset.json'
    if os.path.exists(sc_path):
        with open(sc_path, encoding='utf-8') as f:
            src_sc = json.load(f)
    prof = (src_sc or {}).get('profile') or spec.get('profile') or 'cinematic'
    category = spec.get('category') or (src_sc or {}).get('category') or 'creature'
    if category not in profmod.get(prof).budgets:
        raise PartsError('category %r is not in profile %s' % (category, prof))
    set_name = set_name or spec.get('set') or DEFAULT_SET
    allpos = np.concatenate([to_s(p[0]) for p in prims])
    lo, hi = allpos.min(0), allpos.max(0)
    frame = Frame(spec['units'], lo, hi)
    # every triangle's centroid in S, in one array; then its owner
    cents = np.concatenate([to_s(p[0][p[3]].mean(1)) for p in prims])
    owner = assign(spec, cents, frame, params)
    counts = np.bincount(owner, minlength=len(spec['parts']))
    empty = [spec['parts'][k]['name'] for k in range(len(spec['parts'])) if counts[k] == 0]
    if empty:
        raise PartsError('no triangle falls in %s: fit the params on the model (%s)' %
                         (', '.join(empty), ', '.join('%s=%g' % kv for kv in sorted(params.items()))))
    mesh_dir = paths.mesh_dir(set_name, out_root)
    os.makedirs(mesh_dir, exist_ok=True)
    tool_hash = hashlib.sha1()
    for fname in ('parts.py', 'glb.py', 'sidecar.py'):
        with open(os.path.join(paths.KIT_DIR, fname), 'rb') as fh:
            tool_hash.update(fh.read())
    spec_bytes = json.dumps({k: v for k, v in spec.items() if not k.startswith('_')}, sort_keys=True).encode()
    ids, errors, written = [], [], []
    start = 0
    tri_owner = []
    for p in prims:
        n = len(p[3])
        tri_owner.append(owner[start:start + n])
        start += n
    for k, part in enumerate(spec['parts']):
        pid = part_id(spec, part['name'])
        sub = []
        for (pos, nrm, uv, idx, m), own in zip(prims, tri_owner):
            sel = idx[own == k]
            if not len(sel):
                continue
            used = np.unique(sel)
            remap = -np.ones(len(pos), np.int64)
            remap[used] = np.arange(len(used))
            sub.append([pos[used], nrm[used], None if uv is None else uv[used], remap[sel], m])
        pivot_s = frame.point([value(v, params, '%s.pivot' % part['name']) for v in part['pivot']])
        axis = np.array([value(v, params, '%s.axis' % part['name']) for v in part['axis']])
        axis /= np.linalg.norm(axis)
        pivot_g = pivot_s * np.array([1.0, 1.0, -1.0])
        raw = pack_part(pid, g, sub, pivot_g)
        P = profmod.get(prof)
        glb_path = os.path.join(mesh_dir, pid + '.glb')
        wrote = write_if_changed(glb_path, raw)
        an = sidecar.analyse(glbmod.read_glb(raw))
        notes = ('a moving part of %s (%s), cut from %s by cozykit/parts.py with %s: %s. Origin at its pivot (%s); '
                 'the shell turns it about "part.axis" (a positive angle %s).' %
                 (spec['kind'], spec.get('about', spec['kind']), os.path.basename(creature_glb),
                  paths.rel_to_repo(spec['_path']) if spec.get('_path') else 'a spec', part.get('about', part['name']),
                  part.get('pivot_about', 'the pivot'), part.get('positive', 'turns it about the axis')))
        spec_obj = _Spec(pid, set_name, prof, category, notes,
                         'the creature\'s own pictures, carried whole' if len(raw) > P.size_guide_bytes else None)
        h = hashlib.sha1(tool_hash.digest() + spec_bytes + json.dumps(sorted(params.items())).encode() + src_bytes)
        sc = sidecar.make_sidecar(spec_obj, glb_path, raw, an, paths.preview_rel(set_name, part_id(spec, 'parts')),
                                  'pipeline/cozykit/parts.py', h.hexdigest(), KIT_VERSION, {})
        sc['standin'] = bool(spec.get('standin', False))
        sc['part'] = {'of': spec['kind'], 'name': part['name'], 'pivot': [_r(v) for v in pivot_s],
                      'axis': [_r(v) for v in axis], 'positive': part.get('positive', ''),
                      'source': os.path.basename(creature_glb), 'source_sha1': hashlib.sha1(src_bytes).hexdigest(),
                      'spec': os.path.basename(spec.get('_path', '')) or spec['kind'], 'triangles': int(counts[k])}
        write_if_changed(os.path.join(mesh_dir, pid + '.asset.json'), sidecar.dumps(sc))
        rep = check_file(glb_path, expect_set='pk')
        for c, msg in rep.errors:
            errors.append('%s %s %s' % (pid, c, msg))
            log('      error %s %s' % (c, msg))
        log('%s %-26s %7d tris %d slots %8.1f KB  pivot %s' % ('wrote' if wrote else 'same ', pid, an['triangles'],
                                                               len(an['materials']), len(raw) / 1024.0,
                                                               [round(float(v), 3) for v in pivot_s]))
        ids.append(pid)
        written.append((part, sub, pivot_s, axis))
    if preview:
        out = exploded_preview(spec, written, frame, os.path.join(paths.preview_dir(set_name, out_root),
                                                                  part_id(spec, 'parts') + '.jpg'))
        log('preview %s' % paths.rel_to_repo(out) if out_root is None else 'preview %s' % out)
    if catalog and not errors:
        from .fxprops import merge_catalog
        merge_catalog((spec['id'].split('{part}')[0],), out_root, log)
    return ids, errors


# ------------------------------------------------------------------------------------------------
# the exploded preview (PIL: a diagnostic picture, flat-shaded, no Blender needed on the PC)
# ------------------------------------------------------------------------------------------------

def exploded_preview(spec, written, frame, out_path, size=(1024, 768), azimuth=28.0, elevation=32.0, pull=0.42):
    from PIL import Image, ImageDraw, ImageFont
    from .export import write_if_changed
    centre = (frame.lo + frame.hi) / 2
    extent = float(np.linalg.norm(frame.hi - frame.lo))
    rest_pivot = None
    for part, _, pivot, _ in written:
        if part['region'] == 'rest':
            rest_pivot = pivot
    ref = rest_pivot if rest_pivot is not None else centre
    az, el = math.radians(azimuth), math.radians(elevation)
    # an orthographic three-quarter view from the camera's side (-z in S), turned toward +x and raised
    right = np.array([math.cos(az), 0.0, math.sin(az)])
    up = np.array([-math.sin(az) * math.sin(el), math.cos(el), math.cos(az) * math.sin(el)])
    view = np.cross(right, up)                 # toward the viewer's back (into the picture)
    light = np.array([-0.45, 0.75, -0.50])
    light /= np.linalg.norm(light)
    tris, cols = [], []
    marks = []
    for k, (part, sub, pivot, axis) in enumerate(written):
        off = np.zeros(3)
        if part['region'] != 'rest':
            d = pivot - ref
            if np.linalg.norm(d) < 1e-6:
                d = np.array([0.0, 1.0, 0.0])
            off = d / np.linalg.norm(d) * pull * extent
        col = np.array(PALETTE[k % len(PALETTE)], np.float64)
        for pos, nrm, uv, idx, m in sub:
            t = to_s(pos)[idx] + off
            tris.append(t)
            n = np.cross(t[:, 1] - t[:, 0], t[:, 2] - t[:, 0])
            n /= np.maximum(np.linalg.norm(n, axis=1, keepdims=True), 1e-12)
            # S is left-handed: a glTF counter-clockwise face's outside normal is -(u x v) in S
            lam = np.abs(-(n @ light))
            shade = 0.35 + 0.65 * lam
            cols.append(np.clip(col[None, :] * shade[:, None], 0, 255))
        marks.append((part, pivot + off, axis, PALETTE[k % len(PALETTE)]))
    T = np.concatenate(tris)
    C = np.concatenate(cols)
    pts = np.stack([T @ right, T @ up], -1)
    depth = (T @ view).mean(1)
    allp = pts.reshape(-1, 2)
    lo2, hi2 = allp.min(0), allp.max(0)
    W, H = size
    head = 40
    scale = min((W - 80) / max(hi2[0] - lo2[0], 1e-6), (H - head - 80) / max(hi2[1] - lo2[1], 1e-6))

    def px(q):
        return (40 + (q[..., 0] - lo2[0]) * scale, H - 40 - (q[..., 1] - lo2[1]) * scale)
    im = Image.new('RGB', (W, H), (26, 24, 31))
    dr = ImageDraw.Draw(im)
    order = np.argsort(-depth, kind='stable')
    X, Y = px(pts)
    for i in order:
        dr.polygon([(float(X[i, 0]), float(Y[i, 0])), (float(X[i, 1]), float(Y[i, 1])), (float(X[i, 2]), float(Y[i, 2]))],
                   fill=tuple(int(c) for c in C[i]))
    try:
        font = ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf', 14)
        bold = ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf', 15)
    except OSError:
        font = bold = ImageFont.load_default()
    for part, pv, axis, col in marks:
        q = np.array([pv @ right, pv @ up])
        x, y = px(q)
        a2 = np.array([axis @ right, axis @ up]) * 0.12 * extent
        x2, y2 = px(q + a2)
        dr.line([(x, y), (x2, y2)], fill=(250, 244, 230), width=3)
        dr.ellipse([x - 6, y - 6, x + 6, y + 6], outline=(250, 244, 230), width=2, fill=tuple(col))
        dr.text((x + 9, y - 20), part['name'], fill=(250, 244, 230), font=bold)
    dr.rectangle([0, 0, W, head - 8], fill=(18, 17, 22))
    dr.text((10, 8), '%s: %d parts pulled apart (%s); dots: pivots, lines: hinge axes' %
            (part_id(spec, '*'), len(written), ', '.join('%s %d' % (p['name'], sum(len(s[3]) for s in sub))
                                                         for p, sub, _, _ in written)),
            fill=(236, 226, 208), font=font)
    buf = io.BytesIO()
    im.save(buf, 'JPEG', quality=88, optimize=True)
    os.makedirs(os.path.dirname(out_path), exist_ok=True)
    write_if_changed(out_path, buf.getvalue())
    return out_path


# ------------------------------------------------------------------------------------------------
# a synthetic creature (the splitter's proof): a body with two wings, built by code
# ------------------------------------------------------------------------------------------------

def synthetic_moth():
    """GLB bytes of a code-built moth-like creature in the frame the specs assume (head +x, wings toward +z and -z,
    origin on the ground under it): an ellipsoid body with a head, two flat wings, two slots (opaque_body: a factor;
    opaque_wing: a small painted picture, so the cut must carry UVs and pictures)."""
    from PIL import Image
    from . import solid as S
    body = S.sphere(0.09, rows=10, cols=16, smooth=80.0).scaled((2.2, 1.0, 1.0)).moved((0.0, 0.30, 0.0))
    head = S.sphere(0.055, rows=8, cols=12, smooth=80.0).moved((0.21, 0.31, 0.0))
    wings = []
    for side in (1, -1):
        # a wing in the x-z plane from the body's side (z 0.05) out to z 0.42, swept back, a little raised
        nu, nv = 9, 6
        s = np.linspace(0.0, 1.0, nu)[:, None]
        t = np.linspace(0.0, 1.0, nv)[None, :]
        z = 0.05 + 0.37 * s
        x = 0.10 - 0.22 * t - 0.10 * s * s + 0.03 * np.sin(np.pi * t)
        chord = 1.0 - 0.45 * s
        x = 0.10 + (x - 0.10) * chord
        y = 0.32 + 0.05 * s
        P = np.stack([x + 0 * t, y + 0 * t, side * z + 0 * t], -1)
        # (along the span) x (along the chord, toward the tail) points down on the +z wing, up on the -z one: the
        # upper sheet must look up, the lower one down
        top = S.grid(P + np.array([0, 0.004, 0]), np.linspace(0, 1, nu), np.linspace(0, 1, nv), smooth=40.0,
                     flip=(side > 0))
        bot = S.grid(P - np.array([0, 0.004, 0]), np.linspace(0, 1, nu), np.linspace(0, 1, nv), smooth=40.0,
                     flip=(side < 0))
        wings += [top, bot]
    wing = S.join(wings)
    a8 = np.zeros((64, 64, 3), np.uint8)
    a8[..., 0] = np.linspace(60, 200, 64)[None, :].astype(np.uint8)
    a8[..., 1] = 90
    a8[..., 2] = np.linspace(180, 70, 64)[:, None].astype(np.uint8)
    buf = io.BytesIO()
    Image.fromarray(a8, 'RGB').save(buf, 'PNG', optimize=True)
    mats = [{'name': 'opaque_body', 'pbrMetallicRoughness': {'baseColorFactor': [0.3, 0.25, 0.2, 1.0],
                                                              'metallicFactor': 0.0, 'roughnessFactor': 0.8}},
            {'name': 'opaque_wing', 'pbrMetallicRoughness': {'baseColorTexture': {'index': 0}, 'metallicFactor': 0.0,
                                                              'roughnessFactor': 0.9}}]
    return S.pack('synthetic_moth', [(S.join([body, head]), 0), (wing, 1)], mats,
                  images=[('synthetic_wing', 'image/png', buf.getvalue())], generator='cozykit parts (synthetic)')


def main(argv=None):
    argv = list(sys.argv[1:] if argv is None else argv)

    def opt(name, default=None):
        if name in argv:
            i = argv.index(name)
            v = argv[i + 1]
            del argv[i:i + 2]
            return v
        return default
    overrides = {}
    while '--param' in argv:
        i = argv.index('--param')
        k, _, v = argv[i + 1].partition('=')
        overrides[k] = float(v)
        del argv[i:i + 2]
    set_name = opt('--set')
    out_root = opt('--out')
    preview = '--no-preview' not in argv
    catalog = '--no-catalog' not in argv
    args = [a for a in argv if not a.startswith('--')]
    if len(args) != 2:
        print(__doc__)
        return 2
    try:
        spec = load_spec(args[1])
        ids, errors = split(args[0], spec, set_name, out_root, overrides, preview, catalog)
    except (PartsError, OSError, ValueError, KeyError, glbmod.GlbError) as e:
        print('parts: %s' % e)
        return 1
    print('parts: %d parts, %d errors' % (len(ids), len(errors)))
    return 1 if errors else 0


if __name__ == '__main__':
    sys.exit(main())
