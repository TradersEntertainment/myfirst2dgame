"""The parts splitter: a fitted creature GLB -> one GLB + sidecar per rigid moving part (REWORK_2026_12 §12, §16).

usage (from pipeline/; numpy only, Pillow when it is there; no Blender scene is made):
  python -m cozykit.parts fit   <creature.glb> <kind | spec.json> [frame options] [--picture P]
  python -m cozykit.parts split <creature.glb> <kind | spec.json> [frame options] [--set foes] [--out R]
                                [--no-preview] [--no-catalog]
  python -m cozykit.parts synthetic <kind> <out.glb> [--front D --up D]
    kind            a spec in cozykit/profiles/parts/<kind>.json (moth, beetle, crow, keeper1)
    frame options   --front D --up D   where the creature's head (its face) and its back (the top of its head) point
                                       IN THE FILE, as scene directions +x -x +y -y +z -z (S: +x right, +y up,
                                       +z into the screen, away from the camera; -z toward the camera); the tool
                                       turns it so the head looks along +x and the back up +y (default: the spec's
                                       "input", else +x and +y: the file is already in the spec's frame)
                    --size A=M | keep  scale it uniformly so its extent along A (x | y | z of the turned creature,
                                       or length | height | span) is M metres (default: the spec's "size")
                    --param k=v        override one of the spec's params (repeat it; the regions are fitted this way)
    fit             writes only the fit picture (default <the file>_fit_<kind>.jpg beside it, or --picture P) and
                    prints the triangles each part would take: look, change --front / --up / --param, again
    split           writes the parts, their sidecars, the picture, and their assets.json entries
    synthetic       a creature of that kind built by code (the splitter's proof; tests), turned by --front / --up

On the owner's PC, with Blender 5.0's own Python (numpy, no Pillow; the picture is then written through bpy):
  "C:\\Program Files\\Blender Foundation\\Blender 5.0\\blender.exe" -b --factory-startup --python-exit-code 1
      --python pipeline\\cozykit\\tools\\blender_run.py -- cozykit.parts fit <creature.glb> moth --front -z --up +y

The foes and keepers are generated pieces (Tripo, on the owner's PC); the game poses them every frame from the portable
state as rigid parts (wings beat, claws snap, the cloak opens, the halberd swings), each about its pivot. This cuts
the fitted model into those parts:

  - the creature is turned into the spec's frame (--front / --up), scaled to its size in the game (--size), and set
    with its origin on the ground under the middle of its bounds; its normals turn with it;
  - every triangle goes, by its centroid, to the FIRST part (in the spec's order) whose region holds that centroid; the
    part whose region is "rest" (the body) takes every other one. Nothing is closed (the cut edges stay open: a part
    is posed against its neighbour, never seen alone), nothing is re-triangulated; UVs, normals and pictures are kept
    (the pictures' bytes unchanged); the materials are renamed into the slot vocabulary (opaque, emit_glow) and made
    OPAQUE and single-sided as the contract wants, the source's names kept in the sidecar;
  - each part is written as pk_foe_<kind>_<part> (or the spec's own id pattern, e.g. pk_keeper1_<part>) with its pivot
    at the origin; its sidecar says where that pivot sits in the creature, the hinge axis, what a positive angle does,
    the frame it was cut in and the source it was cut from;
  - one picture shows it: the creature from the camera, from above and from its head, every triangle in its part's
    colour, the regions' planes dashed with their params, the pivots and hinge axes; and the parts pulled apart:
    previews/assets/<set>/<id prefix>_parts.jpg

Spec (format "cozykit-parts/1"):
  {"format": "cozykit-parts/1", "kind": "moth", "id": "pk_foe_moth_{part}", "set": "foes", "profile": "foes",
   "category": "creature", "units": "bounds" | "m", "input": {"front": "+x", "up": "+y"},
   "size": {"axis": "z", "metres": 0.8}, "params": {"wing_root": 0.07, ...},
   "parts": [{"name": "wing_l", "region": [[prim, prim], [prim]], "pivot": [x, y, z], "axis": [x, y, z],
              "positive": "raises the wing", "about": "..."}, ...,
             {"name": "body", "region": "rest", "pivot": [...], "axis": [...], "positive": "..."}]}
  frame: the spec's frame is scene space S in metres: head (or face) along +x, back up +y, so the creature's left
         side is toward +z (away from the camera); origin on the ground under the middle of its bounds.
         units "bounds": coordinates are fractions of the creature's bounds on each axis (0 its min, 1 its max), so a
         region fitted once survives a change of size; "m": metres in the frame.
  region: a list of alternatives (any one holds), each a list of primitives (all hold):
         {"slab": {"axis": "x"|"y"|"z", "min": v, "max": v}}            (either bound may be left out)
         {"box": {"min": [x, y, z], "max": [x, y, z]}}                  (an empty box holds nothing)
         {"half": {"point": [x, y, z], "normal": [x, y, z]}}            ((c - point) . normal >= 0, the normal in S)
  values: a number or a small expression of the params ("0.5 + wing_root", "-tilt", "2 * a - b").
  axis: a unit vector in S. A positive angle turns the part the right-handed way about the axis in the glTF (and
        Blender) frame, i.e. counter-clockwise as seen from the axis' tip looking back at the pivot; in S, whose z is
        mirrored, that is p -> M R(M axis, angle) M p with M = diag(1, 1, -1) ("positive" says what it does).
Byte-stable for the same input (sorted, float32 output, no time stamps).
"""
import ast
import hashlib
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
DEFAULT_PROFILE = 'foes'
PALETTE = [(214, 170, 96), (96, 158, 214), (214, 104, 86), (124, 190, 112), (184, 128, 206), (226, 206, 92),
           (98, 198, 190), (210, 144, 172)]
DIRS = {'+x': (1.0, 0.0, 0.0), '-x': (-1.0, 0.0, 0.0), '+y': (0.0, 1.0, 0.0), '-y': (0.0, -1.0, 0.0),
        '+z': (0.0, 0.0, 1.0), '-z': (0.0, 0.0, -1.0)}
SIZE_AXES = {'x': 0, 'y': 1, 'z': 2, 'length': 0, 'height': 1, 'span': 2}
MIRROR = np.diag([1.0, 1.0, -1.0])          # glTF <-> S
KEEP_EXTENSIONS = ('KHR_materials_emissive_strength',)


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


def kinds():
    return sorted(f[:-5] for f in os.listdir(SPEC_DIR) if f.endswith('.json')) if os.path.isdir(SPEC_DIR) else []


def load_spec(kind_or_path):
    path = kind_or_path if kind_or_path.endswith('.json') else os.path.join(SPEC_DIR, kind_or_path + '.json')
    if not os.path.exists(path):
        raise PartsError('no parts spec %s (known kinds: %s)' % (path, ', '.join(kinds())))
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
    inp = spec.get('input') or {}
    turn_matrix(inp.get('front', '+x'), inp.get('up', '+y'))
    if spec.get('size') is not None:
        size_of(spec['size'])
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
# the frame: turn, size, ground
# ------------------------------------------------------------------------------------------------

def direction(s):
    t = str(s).strip().lower()
    if t in ('x', 'y', 'z'):
        t = '+' + t
    if t not in DIRS:
        raise PartsError('%r is not a direction (one of %s)' % (s, ' '.join(sorted(DIRS))))
    return t, np.array(DIRS[t])


def turn_matrix(front, up):
    """The rotation (in S) that takes the file's `front` to +x and its `up` to +y: rows f, u, f x u (a proper
    rotation, so nothing is mirrored)."""
    fn, f = direction(front)
    un, u = direction(up)
    if abs(float(f @ u)) > 1e-9:
        raise PartsError('front %s and up %s are not at right angles' % (fn, un))
    return np.stack([f, u, np.cross(f, u)])


def size_of(s):
    """'keep' | None -> None; {"axis": a, "metres": m} or 'a=m' -> (axis index, metres)."""
    if s is None or s == 'keep':
        return None
    if isinstance(s, str):
        a, _, m = s.partition('=')
        s = {'axis': a.strip(), 'metres': m}
    try:
        ax = SIZE_AXES[str(s['axis']).strip().lower()]
        m = float(s['metres'])
    except (KeyError, TypeError, ValueError):
        raise PartsError('size %r: give axis=metres (x, y, z, length, height or span), or keep' % (s,))
    if not m > 0:
        raise PartsError('size %r: the metres must be above 0' % (s,))
    return ax, m


class Placed:
    """The creature in the spec's frame: prims [(pos G, nrm G, uv, idx, material)] turned, scaled and grounded."""

    def __init__(self, prims, front, up, size, turn, scale, offset_s):
        self.prims = prims
        self.front = front
        self.up = up
        self.size = size
        self.turn = turn
        self.scale = scale
        self.offset_s = offset_s
        allp = np.concatenate([to_s(p[0]) for p in prims])
        self.lo, self.hi = allp.min(0), allp.max(0)

    def record(self):
        return {'front_in_file': self.front, 'up_in_file': self.up,
                'turn_s': [[_r(v) for v in row] for row in self.turn], 'scale': _r(self.scale, 6),
                'offset_s': [_r(v) for v in self.offset_s],
                'note': 'p_creature = turn_s . p_file * scale + offset_s (S, metres; the rows of turn_s are the '
                        'file\'s front, up and front x up)'}


def place(prims, front='+x', up='+y', size=None, log=print):
    fn, _ = direction(front)
    un, _ = direction(up)
    R_s = turn_matrix(fn, un)
    R_g = MIRROR @ R_s @ MIRROR
    turned = [[pos @ R_g.T, nrm @ R_g.T, uv, idx, m] for pos, nrm, uv, idx, m in prims]
    allp = np.concatenate([to_s(p[0]) for p in turned])
    lo, hi = allp.min(0), allp.max(0)
    sz = size_of(size)
    scale = 1.0
    if sz is not None:
        ax, metres = sz
        ext = float(hi[ax] - lo[ax])
        if ext <= 1e-9:
            raise PartsError('the creature has no extent along %s' % 'xyz'[ax])
        scale = metres / ext
    lo, hi = lo * scale, hi * scale
    offset_s = -np.array([(lo[0] + hi[0]) / 2.0, lo[1], (lo[2] + hi[2]) / 2.0])
    offset_g = offset_s * np.array([1.0, 1.0, -1.0])
    out = [[pos * scale + offset_g, nrm, uv, idx, m] for pos, nrm, uv, idx, m in turned]
    if fn != '+x' or un != '+y':
        log('parts: turned so the head looks along +x (in the file it looked along %s) and the back points +y '
            '(in the file %s)' % (fn, un))
    if sz is not None:
        log('parts: scaled x %.4f so its %s is %.3f m (now %.3f x %.3f x %.3f m)' %
            (scale, 'xyz'[sz[0]], sz[1], *(hi - lo)))
    return Placed(out, fn, un, None if sz is None else {'axis': 'xyz'[sz[0]], 'metres': _r(sz[1])}, R_s, scale,
                  offset_s)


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
    """[[pos (n,3) G, nrm (n,3), uv (n,2) or None, idx (m,3), material index]] of every mesh node with its node
    transforms (and its parents') applied. A skinned mesh is taken in its bind pose (glTF ignores the transform of the
    node that holds a skin). Other attributes (colours, tangents, joints, weights) are dropped with a note."""
    js = g.json
    prims = []
    dropped = set()
    nodes = js.get('nodes', [])
    parent = {c: i for i, n in enumerate(nodes) for c in n.get('children', [])}
    for ni, node in enumerate(nodes):
        if 'mesh' not in node:
            continue
        if 'skin' in node:
            dropped.add('the skin (the parts are cut from the bind pose)')
            m = np.eye(4)
        else:
            m = _node_matrix(node)
            k = ni
            while k in parent:
                k = parent[k]
                m = _node_matrix(nodes[k]) @ m
        mesh = js['meshes'][node['mesh']]
        for p in mesh['primitives']:
            if p.get('mode', 4) != 4:
                raise PartsError('a primitive is not triangles (mode %r)' % p.get('mode'))
            a = p['attributes']
            for extra in sorted(a):
                if extra not in ('POSITION', 'NORMAL', 'TEXCOORD_0'):
                    dropped.add(extra)
            if p.get('targets'):
                dropped.add('morph targets')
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
                    nrm = nrm @ np.linalg.inv(m[:3, :3])
                if np.linalg.det(m[:3, :3]) < 0:
                    idx = idx[:, [0, 2, 1]]
            if nrm is None:
                nrm = _flat_normals(pos, idx)
                pos, idx, uv = _unweld(pos, idx, uv)
            nrm = nrm / np.maximum(np.linalg.norm(nrm, axis=1, keepdims=True), 1e-12)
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


def planes(spec, frame, params):
    """[(axis index, coordinate in S, label)] of every slab bound of the spec's regions (for the fit picture)."""
    out = []
    for p in spec['parts']:
        if p['region'] == 'rest':
            continue
        for alt in p['region']:
            for prim in alt:
                kind, d = next(iter(prim.items()))
                if kind != 'slab':
                    continue
                ax = AXES[d['axis']]
                for key in ('min', 'max'):
                    if d.get(key) is None:
                        continue
                    label = d[key] if isinstance(d[key], str) else '%g' % d[key]
                    v = float(frame.coord(ax, value(d[key], params, p['name'])))
                    if not any(o[0] == ax and abs(o[1] - v) < 1e-9 for o in out):
                        out.append((ax, v, '%s %s' % (p['name'], label)))
    return out


# ------------------------------------------------------------------------------------------------
# materials into the slot vocabulary
# ------------------------------------------------------------------------------------------------

def _emits(mat):
    return 'emissiveTexture' in mat or any(abs(v) > 1e-6 for v in mat.get('emissiveFactor', [0, 0, 0]))


def slot_names(js):
    """{source material index: slot name} for every material of the file: a name already in the vocabulary (opaque*,
    emit*) whose behaviour matches the material is kept; otherwise 'opaque' (then opaque_m2, opaque_m3...) for a
    material that does not emit and 'emit_glow' (emit_glow2...) for one that does."""
    out = {}
    taken = set()
    mats = js.get('materials') or [{}]
    for i, mat in enumerate(mats):
        name = mat.get('name', '')
        emits = _emits(mat)
        beh = vocab.slot_behaviour(name) if vocab.slot_ok(name) else None
        if beh in ('opaque', 'emit') and (beh == 'emit') == emits and name not in taken:
            out[i] = name
        else:
            k = 1
            cand = 'emit_glow' if emits else 'opaque'
            while cand in taken:
                k += 1
                cand = ('emit_glow%d' % k) if emits else ('opaque_m%d' % k)
            out[i] = cand
        taken.add(out[i])
    return out


def contract_material(mat, slot, notes):
    """The source material, renamed to its slot, OPAQUE and single-sided, without extras or extensions the contract
    does not allow; what changed goes into notes."""
    m = json.loads(json.dumps(mat)) if mat else {'pbrMetallicRoughness': {'baseColorFactor': [0.5, 0.5, 0.5, 1.0]}}
    src = m.get('name', '')
    if src != slot:
        notes.append('material %r is slot %s' % (src or '(unnamed)', slot))
    m['name'] = slot
    if m.get('alphaMode', 'OPAQUE') != 'OPAQUE':
        notes.append('%s: alphaMode %s made OPAQUE' % (slot, m['alphaMode']))
    m.pop('alphaMode', None)
    m.pop('alphaCutoff', None)
    if m.pop('doubleSided', False):
        notes.append('%s: doubleSided dropped' % slot)
    m.pop('extras', None)
    ext = m.get('extensions') or {}
    for e in sorted(ext):
        if e not in KEEP_EXTENSIONS:
            notes.append('%s: extension %s dropped' % (slot, e))
            ext.pop(e)
    if ext:
        m['extensions'] = ext
    else:
        m.pop('extensions', None)
    return m


# ------------------------------------------------------------------------------------------------
# writing the parts
# ------------------------------------------------------------------------------------------------

ROLE_PREFIX = (('normalTexture', 'NormalGL'), ('occlusionTexture', 'ORM'), ('metallicRoughnessTexture', 'ORM'),
               ('emissiveTexture', 'Emissive'), ('baseColorTexture', 'BaseColor'))


def picture_names(js, stem):
    """{source image index: name} by the role the picture plays (the kit's convention, which the editor setup reads:
    NormalGL_* and ORM_* are data, their sRGB cleared at import), e.g. NormalGL_moth_2; one name per picture, shared by
    every part that carries it."""
    roles = {}
    for mat in js.get('materials') or []:
        pbr = mat.get('pbrMetallicRoughness', {})
        for key, prefix in ROLE_PREFIX:
            info = pbr.get(key) if key in ('metallicRoughnessTexture', 'baseColorTexture') else mat.get(key)
            if not info or info.get('index') is None:
                continue
            src = js['textures'][info['index']].get('source')
            if src is not None and src not in roles:
                roles[src] = prefix
    return {src: '%s_%s_%d' % (prefix, stem, src) for src, prefix in roles.items()}


def pack_part(pid, g, prims, pivot_g, slots, notes, names=None):
    """GLB bytes of one part: its triangles per source primitive, moved so its pivot is at the origin; the source's
    materials (as contract slots) and the pictures they use (bytes unchanged, named by their role)."""
    js = g.json
    names = names or {}
    used_mats = sorted(set(m for _, _, _, _, m in prims))
    mat_index = {m: i for i, m in enumerate(used_mats)}
    tex_used = []
    mats = []
    for m in used_mats:
        src = js['materials'][m] if js.get('materials') else None
        mat = contract_material(src, slots.get(m, 'opaque'), notes)

        def remap(d, m=m):
            if 'extensions' in d:
                raise PartsError('%s: a texture of material %d carries %s: fit the model with cozykit.ingest first'
                                 % (pid, m, ', '.join(sorted(d['extensions']))))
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
        mats.append(mat)
    images = []
    for t in tex_used:
        src = js['textures'][t].get('source')
        if src is None:
            raise PartsError('%s: texture %d has no source picture a contract asset can carry (WebP or KTX2?): '
                             'fit the model with cozykit.ingest first' % (pid, t))
        im = js['images'][src]
        images.append((names.get(src) or im.get('name') or '%s_%d' % (pid, len(images)), im['mimeType'],
                       g.image_bytes(src)))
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


def _r(v, nd=4):
    return sidecar._r(v, nd)


def _write_if_changed(path, data):
    if isinstance(data, str):
        data = data.encode('utf-8')
    if os.path.exists(path):
        with open(path, 'rb') as f:
            if f.read() == data:
                return False
    os.makedirs(os.path.dirname(os.path.abspath(path)), exist_ok=True)
    tmp = path + '.tmp%d' % os.getpid()
    with open(tmp, 'wb') as f:
        f.write(data)
    os.replace(tmp, path)
    return True


def _frame_args(spec, front, up, size):
    inp = spec.get('input') or {}
    front = front or inp.get('front', '+x')
    up = up or inp.get('up', '+y')
    size = spec.get('size') if size is None else size
    return front, up, size


def prepare(creature_glb, spec, overrides=None, front=None, up=None, size=None, log=print):
    """Read, turn, scale and ground the creature, then assign every triangle to a part.
    Returns (g, src_bytes, placed, params, frame, owner per prim, counts per part)."""
    with open(creature_glb, 'rb') as f:
        src_bytes = f.read()
    g = glbmod.read_glb(src_bytes)
    packed = [e for e in g.json.get('extensionsUsed', []) if e in ('EXT_meshopt_compression', 'KHR_mesh_quantization',
                                                                  'KHR_draco_mesh_compression')]
    if packed:
        raise PartsError('%s is compressed (%s): fit it with cozykit.ingest first (it decodes, scales, turns and grounds '
                         'the model)' % (os.path.basename(creature_glb), ', '.join(packed)))
    params = dict(spec['params'])
    for k, v in sorted((overrides or {}).items()):
        if k not in params:
            raise PartsError('--param %s: the spec has no such param (params: %s)' % (k, ', '.join(sorted(params))))
        params[k] = float(v)
    front, up, size = _frame_args(spec, front, up, size)
    placed = place(read_creature(g, log), front, up, size, log)
    frame = Frame(spec['units'], placed.lo, placed.hi)
    cents = np.concatenate([to_s(p[0][p[3]].mean(1)) for p in placed.prims])
    owner = assign(spec, cents, frame, params)
    counts = np.bincount(owner, minlength=len(spec['parts']))
    tri_owner = []
    start = 0
    for p in placed.prims:
        n = len(p[3])
        tri_owner.append(owner[start:start + n])
        start += n
    return g, src_bytes, placed, params, frame, tri_owner, counts


def pivots_axes(spec, frame, params):
    out = []
    for part in spec['parts']:
        pivot_s = frame.point([value(v, params, '%s.pivot' % part['name']) for v in part['pivot']])
        axis = np.array([value(v, params, '%s.axis' % part['name']) for v in part['axis']])
        out.append((pivot_s, axis / np.linalg.norm(axis)))
    return out


def _subset(prims, tri_owner, k):
    sub = []
    for (pos, nrm, uv, idx, m), own in zip(prims, tri_owner):
        sel = idx[own == k]
        if not len(sel):
            continue
        used = np.unique(sel)
        remap = -np.ones(len(pos), np.int64)
        remap[used] = np.arange(len(used))
        sub.append([pos[used], nrm[used], None if uv is None else uv[used], remap[sel], m])
    return sub


def fit(creature_glb, spec, overrides=None, front=None, up=None, size=None, picture=None, log=print):
    """The fit picture and the count of triangles each part would take; nothing else is written. Returns
    (picture path, {part: triangles})."""
    g, _src, placed, params, frame, tri_owner, counts = prepare(creature_glb, spec, overrides, front, up, size, log)
    pa = pivots_axes(spec, frame, params)
    written = [(part, _subset(placed.prims, tri_owner, k), pa[k][0], pa[k][1]) for k, part in enumerate(spec['parts'])]
    if picture is None:
        picture = os.path.splitext(creature_glb)[0] + '_fit_%s.jpg' % spec['kind']
    picture = fit_picture(spec, written, frame, params, placed, picture,
                          title='FIT %s: %s' % (spec['kind'], os.path.basename(creature_glb)))
    table = {p['name']: int(counts[k]) for k, p in enumerate(spec['parts'])}
    log('fit %s: %s; bounds %.3f x %.3f x %.3f m; params %s; picture %s' %
        (spec['kind'], ', '.join('%s %d' % kv for kv in table.items()), *(placed.hi - placed.lo),
         ', '.join('%s=%g' % kv for kv in sorted(params.items())), picture))
    empty = [n for n, c in table.items() if c == 0]
    if empty:
        log('fit %s: NO triangle falls in %s: change the params (or --front / --up)' % (spec['kind'], ', '.join(empty)))
    return picture, table


def split(creature_glb, spec, set_name=None, out_root=None, overrides=None, preview=True, catalog=True, log=print,
          front=None, up=None, size=None):
    """Cut the creature into its parts. Returns (ids, errors)."""
    from .validate import check_file
    g, src_bytes, placed, params, frame, tri_owner, counts = prepare(creature_glb, spec, overrides, front, up, size,
                                                                       log)
    empty = [spec['parts'][k]['name'] for k in range(len(spec['parts'])) if counts[k] == 0]
    if empty:
        raise PartsError('no triangle falls in %s: fit the params on the model (%s)' %
                         (', '.join(empty), ', '.join('%s=%g' % kv for kv in sorted(params.items()))))
    src_sc = None
    sc_path = creature_glb[:-4] + '.asset.json'
    if os.path.exists(sc_path):
        with open(sc_path, encoding='utf-8') as f:
            src_sc = json.load(f)
    prof = spec.get('profile') or DEFAULT_PROFILE
    category = spec.get('category') or 'creature'
    if category not in profmod.get(prof).budgets:
        raise PartsError('category %r is not in profile %s' % (category, prof))
    set_name = set_name or spec.get('set') or DEFAULT_SET
    mesh_dir = paths.mesh_dir(set_name, out_root)
    os.makedirs(mesh_dir, exist_ok=True)
    tool_hash = hashlib.sha1()
    for fname in ('parts.py', 'glb.py', 'sidecar.py'):
        with open(os.path.join(paths.KIT_DIR, fname), 'rb') as fh:
            tool_hash.update(fh.read())
    spec_bytes = json.dumps({k: v for k, v in spec.items() if not k.startswith('_')}, sort_keys=True).encode()
    frame_rec = placed.record()
    slots = slot_names(g.json)
    pic_names = picture_names(g.json, spec['kind'])
    pa = pivots_axes(spec, frame, params)
    P = profmod.get(prof)
    ids, errors, written = [], [], []
    for k, part in enumerate(spec['parts']):
        pid = part_id(spec, part['name'])
        sub = _subset(placed.prims, tri_owner, k)
        pivot_s, axis = pa[k]
        pivot_g = pivot_s * np.array([1.0, 1.0, -1.0])
        mat_notes = []
        raw = pack_part(pid, g, sub, pivot_g, slots, mat_notes, pic_names)
        glb_path = os.path.join(mesh_dir, pid + '.glb')
        wrote = _write_if_changed(glb_path, raw)
        an = sidecar.analyse(glbmod.read_glb(raw))
        notes = ('a moving part of %s (%s), cut from %s by cozykit/parts.py with %s: %s. Origin at its pivot (%s); '
                 'the shell turns it about "part.axis" (a positive angle %s).' %
                 (spec['kind'], spec.get('about', spec['kind']), os.path.basename(creature_glb),
                  paths.rel_to_repo(spec['_path']) if spec.get('_path') else 'a spec', part.get('about', part['name']),
                  part.get('pivot_about', 'the pivot'), part.get('positive', 'turns it about the axis')))
        spec_obj = _Spec(pid, set_name, prof, category, notes,
                         'the creature\'s own pictures, carried whole' if len(raw) > P.size_guide_bytes else None)
        h = hashlib.sha1(tool_hash.digest() + spec_bytes + json.dumps(sorted(params.items())).encode() +
                         json.dumps(frame_rec, sort_keys=True).encode() + src_bytes)
        sc = sidecar.make_sidecar(spec_obj, glb_path, raw, an, paths.preview_rel(set_name, part_id(spec, 'parts')),
                                  'pipeline/cozykit/parts.py', h.hexdigest(), KIT_VERSION, {})
        sc['standin'] = bool(spec.get('standin', False))
        sc['part'] = {'of': spec['kind'], 'name': part['name'], 'pivot': [_r(v) for v in pivot_s],
                      'axis': [_r(v) for v in axis], 'positive': part.get('positive', ''),
                      'source': os.path.basename(creature_glb), 'source_sha1': hashlib.sha1(src_bytes).hexdigest(),
                      'source_asset': (src_sc or {}).get('assetId', ''),
                      'spec': os.path.basename(spec.get('_path', '')) or spec['kind'],
                      'params': {kk: _r(vv, 6) for kk, vv in sorted(params.items())},
                      'frame': frame_rec, 'size': placed.size,
                      'creature_bounds': {'min': [_r(v) for v in placed.lo], 'max': [_r(v) for v in placed.hi]},
                      'triangles': int(counts[k]), 'materials_from_source': sorted(set(mat_notes))}
        _write_if_changed(os.path.join(mesh_dir, pid + '.asset.json'), sidecar.dumps(sc))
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
        out = fit_picture(spec, written, frame, params, placed,
                          os.path.join(paths.preview_dir(set_name, out_root), part_id(spec, 'parts') + '.jpg'),
                          title='%s: %s' % (part_id(spec, '*'), os.path.basename(creature_glb)))
        log('preview %s' % (paths.rel_to_repo(out) if out_root is None else out))
    if catalog and not errors:
        from .fxprops import merge_catalog
        merge_catalog((spec['id'].split('{part}')[0],), out_root, log)
    return ids, errors


# ------------------------------------------------------------------------------------------------
# the picture (cozykit/raster.py: numpy only; written through Pillow or bpy)
# ------------------------------------------------------------------------------------------------

LIGHT = np.array([-0.45, 0.75, -0.50]) / np.linalg.norm([-0.45, 0.75, -0.50])
INK = (236, 226, 208)
DIM = (160, 152, 142)


def _shade(tris_s, colour):
    n = np.cross(tris_s[:, 1] - tris_s[:, 0], tris_s[:, 2] - tris_s[:, 0])
    n /= np.maximum(np.linalg.norm(n, axis=1, keepdims=True), 1e-12)
    lam = np.abs(n @ LIGHT)                      # both sides lit: a cut part shows its inside
    return np.clip(np.asarray(colour, np.float64)[None, :] * (0.30 + 0.70 * lam)[:, None], 0, 255)


def fit_picture(spec, written, frame, params, placed, out_path, title='', size=(1600, 1200)):
    """Four panels: from the camera (looking along +z: the game's view), from above, from its head (looking along -x),
    and the parts pulled apart (three-quarter); every triangle in its part's colour, the regions' slab planes dashed
    with their params, pivots as dots, hinge axes as lines. Returns the path written."""
    from . import raster
    W, H = size
    head = 46
    c = raster.Canvas(W, H, (26, 24, 31))
    pw, ph = W // 2, (H - head) // 2
    lo, hi = frame.lo, frame.hi
    ext = float(np.linalg.norm(hi - lo))
    centre = (lo + hi) / 2.0
    rest_pivot = next((pv for part, _, pv, _ in written if part['region'] == 'rest'), centre)
    az, el = math.radians(32.0), math.radians(28.0)
    r34 = np.array([math.cos(az), 0.0, math.sin(az)])
    u34 = np.array([-math.sin(az) * math.sin(el), math.cos(el), math.cos(az) * math.sin(el)])
    views = [('FROM THE CAMERA', (1, 0, 0), (0, 1, 0), False, ('+X', '+Y')),
             ('FROM ABOVE', (1, 0, 0), (0, 0, 1), False, ('+X', '+Z')),
             ('FROM ITS HEAD', (0, 0, 1), (0, 1, 0), False, ('+Z', '+Y')),
             ('PULLED APART', r34, u34, True, None)]
    pl = planes(spec, frame, params)
    placed_boxes = []

    def put_text(x, y, s, colour, scale, x_min, x_max, steps=((0, 0), (0, 16), (0, -16), (0, 32), (0, -32), (0, 48))):
        """Text at the first of the offsets where it overlaps no earlier label, kept inside [x_min, x_max]."""
        tw, th = raster.text_size(s, scale)
        x = min(max(x, x_min), x_max - tw)
        for dx, dy in steps:
            box = (x + dx, y + dy, x + dx + tw, y + dy + th)
            if not any(box[0] < b[2] and b[0] < box[2] and box[1] < b[3] and b[1] < box[3] for b in placed_boxes):
                break
        placed_boxes.append(box)
        c.text(box[0], box[1], s, colour, scale)
    for vi, (label, right, up, exploded, axes) in enumerate(views):
        right = np.asarray(right, np.float64)
        up = np.asarray(up, np.float64)
        fwd = np.cross(right, up)                # into the picture in S: the larger, the farther
        x0 = (vi % 2) * pw
        y0 = head + (vi // 2) * ph
        tris, cols, marks = [], [], []
        for k, (part, sub, pivot, axis) in enumerate(written):
            off = np.zeros(3)
            if exploded and part['region'] != 'rest':
                d = pivot - rest_pivot
                if np.linalg.norm(d) < 1e-6:
                    d = np.array([0.0, 1.0, 0.0])
                off = d / np.linalg.norm(d) * 0.35 * ext
            col = PALETTE[k % len(PALETTE)]
            for pos, nrm, uv, idx, m in sub:
                t = to_s(pos)[idx] + off
                tris.append(t)
                cols.append(_shade(t, col))
            marks.append((part, pivot + off, axis, col))
        T = np.concatenate(tris) if tris else np.zeros((0, 3, 3))
        C = np.concatenate(cols) if cols else np.zeros((0, 3))
        P2 = np.stack([T @ right, T @ up], -1)
        if exploded and len(P2):
            allp = P2.reshape(-1, 2)
            blo, bhi = allp.min(0), allp.max(0)
        else:
            corners = np.array([[a, b, cc] for a in (lo[0], hi[0]) for b in (lo[1], hi[1]) for cc in (lo[2], hi[2])])
            q = np.stack([corners @ right, corners @ up], -1)
            blo, bhi = q.min(0), q.max(0)
        span = np.maximum(bhi - blo, 1e-6)
        sc = min((pw - 170) / span[0], (ph - 120) / span[1])
        ox = x0 + pw / 2.0 - (blo[0] + bhi[0]) / 2.0 * sc
        oy = y0 + 24 + (ph - 24) / 2.0 + (blo[1] + bhi[1]) / 2.0 * sc

        def px(q2):
            return np.stack([ox + q2[..., 0] * sc, oy - q2[..., 1] * sc], -1)
        c.rect(x0 + 2, y0 + 2, x0 + pw - 2, y0 + ph - 2, (34, 32, 40))
        c.clear_depth()
        c.triangles(px(P2), (T @ fwd).mean(1), C, clip=(x0 + 2, y0 + 2, x0 + pw - 2, y0 + ph - 2))
        if not exploded:
            bl, bh = px(blo), px(bhi)
            for a, b in (((bl[0], bl[1]), (bh[0], bl[1])), ((bh[0], bl[1]), (bh[0], bh[1])),
                         ((bh[0], bh[1]), (bl[0], bh[1])), ((bl[0], bh[1]), (bl[0], bl[1]))):
                c.line(a[0], a[1], b[0], b[1], (96, 92, 108), 1, dash=4)
            for ax, v, lab in pl:
                e = np.zeros(3)
                e[ax] = 1.0
                if abs(e @ right) > 0.9:
                    xs = float(px(np.array([v * (e @ right), 0.0]))[0])
                    c.line(xs, bh[1] - 6, xs, bl[1] + 6, (250, 244, 230), 1, dash=6)
                    put_text(xs + 3, bh[1] - 18, lab, (250, 236, 200), 1, x0 + 4, x0 + pw - 4,
                             steps=((0, 0), (0, -10), (0, -20), (0, -30), (0, -40), (0, 10)))
                elif abs(e @ up) > 0.9:
                    ys = float(px(np.array([0.0, v * (e @ up)]))[1])
                    c.line(bl[0] - 6, ys, bh[0] + 6, ys, (250, 244, 230), 1, dash=6)
                    put_text(bh[0] + 8, ys - 3, lab, (250, 236, 200), 1, x0 + 4, x0 + pw - 4,
                             steps=((0, 0), (0, -10), (0, 10), (0, -20), (0, 20)))
            ax0x, ax0y = x0 + 22, y0 + ph - 22
            c.line(ax0x, ax0y, ax0x + 44, ax0y, INK, 2)
            c.line(ax0x, ax0y, ax0x, ax0y - 44, INK, 2)
            c.text(ax0x + 50, ax0y - 6, axes[0], INK, 2)
            c.text(ax0x - 8, ax0y - 64, axes[1], INK, 2)
        for part, pv, axis, col in marks:
            q2 = px(np.array([pv @ right, pv @ up]))
            a2 = px(np.array([pv @ right, pv @ up]) + np.array([axis @ right, axis @ up]) * 0.12 * ext)
            c.line(q2[0], q2[1], a2[0], a2[1], (250, 244, 230), 3)
            c.dot(q2[0], q2[1], 7, col, ring=(250, 244, 230))
            put_text(q2[0] + 10, q2[1] - 20, part['name'], (250, 244, 230), 2, x0 + 4, x0 + pw - 4)
        c.text(x0 + 12, y0 + 12, label, DIM, 2)
    c.rect(0, 0, W, head - 6, (18, 17, 22))
    counts = ', '.join('%s %d' % (p['name'], sum(len(s[3]) for s in sub)) for p, sub, _, _ in written)
    c.text(10, 5, title, INK, 2)
    c.text(10, 22, '%s; %.2f x %.2f x %.2f m; in the file the head looked %s, the back %s' %
           (counts, *(hi - lo), placed.front, placed.up), DIM, 2)
    return c.save(out_path)


# ------------------------------------------------------------------------------------------------
# creatures built by code (the splitter's proof): each kind in the spec's frame, with its true parts
# ------------------------------------------------------------------------------------------------

def _wing_sheet(root_x, root_y, root_z, span, chord, side, sweep=0.10, lift=0.05, nu=9, nv=6, thick=0.004):
    """A thin wing (S) in the x-z plane from z = side * root_z out to side * (root_z + span), swept back and a little
    raised: an upper and a lower sheet, each facing out."""
    from . import solid as S
    s = np.linspace(0.0, 1.0, nu)[:, None]
    t = np.linspace(0.0, 1.0, nv)[None, :]
    z = side * (root_z + span * s)
    x = root_x + chord * (0.5 - t) * (1.0 - 0.45 * s) - sweep * s * s + 0.03 * np.sin(np.pi * t)
    y = root_y + lift * s
    P = np.stack([x + 0 * t, y + 0 * t, z + 0 * t], -1)
    # (along the span) x (along the chord, toward the tail) points down on the +z wing, up on the -z one
    top = S.grid(P + np.array([0, thick, 0]), np.linspace(0, 1, nu), np.linspace(0, 1, nv), smooth=40.0,
                 flip=(side > 0))
    bot = S.grid(P - np.array([0, thick, 0]), np.linspace(0, 1, nu), np.linspace(0, 1, nv), smooth=40.0,
                 flip=(side < 0))
    return S.join([top, bot])


def synthetic_parts(kind):
    """{part name: Soup (glTF space)} of a creature of that kind built by code in the spec's frame (head +x, back +y,
    left +z, metres; written in S below and mirrored into glTF), its parts apart, so a test knows where every triangle
    belongs."""
    from . import solid as S
    out = {}
    if kind == 'moth':
        out['body'] = S.join([S.sphere(0.09, rows=10, cols=16).scaled((2.2, 1.0, 1.0)).moved((0.0, 0.30, 0.0)),
                              S.sphere(0.055, rows=8, cols=12).moved((0.21, 0.31, 0.0))])
        out['wing_l'] = _wing_sheet(0.06, 0.32, 0.10, 0.32, 0.26, 1)
        out['wing_r'] = _wing_sheet(0.06, 0.32, 0.10, 0.32, 0.26, -1)
    elif kind == 'crow':
        out['body'] = S.join([S.sphere(0.11, rows=10, cols=16).scaled((2.3, 1.0, 1.0)).moved((0.0, 0.35, 0.0)),
                              S.box((0.30, 0.03, 0.16), centre=(-0.36, 0.36, 0.0))])
        out['head'] = S.join([S.sphere(0.07, rows=8, cols=12).moved((0.33, 0.40, 0.0)),
                              S.box((0.10, 0.03, 0.03), centre=(0.43, 0.39, 0.0))])
        out['wing_l'] = _wing_sheet(0.05, 0.38, 0.12, 0.46, 0.34, 1, sweep=0.15)
        out['wing_r'] = _wing_sheet(0.05, 0.38, 0.12, 0.46, 0.34, -1, sweep=0.15)
    elif kind == 'beetle':
        shell = S.sphere(0.22, rows=12, cols=20).scaled((1.6, 0.75, 1.0)).moved((-0.05, 0.30, 0.0))
        headp = S.sphere(0.09, rows=8, cols=12).scaled((1.0, 0.8, 1.2)).moved((0.33, 0.26, 0.0))
        out['body'] = S.join([shell, headp])
        for side, name in ((1, 'legs_l'), (-1, 'legs_r')):
            legs = []
            for lx in (-0.22, 0.0, 0.20):
                legs.append(S.tube([(lx, 0.20, side * 0.24), (lx + 0.03, 0.16, side * 0.34),
                                    (lx + 0.06, 0.02, side * 0.42)], 0.018, 6))
            out[name] = S.join(legs)
        for side, name in ((1, 'claw_l'), (-1, 'claw_r')):
            arm = S.tube([(0.44, 0.26, side * 0.10), (0.52, 0.27, side * 0.18), (0.60, 0.26, side * 0.17)], 0.03, 8)
            pincer = S.box((0.16, 0.05, 0.06), centre=(0.68, 0.26, side * 0.12))
            out[name] = S.join([arm, pincer])
    elif kind == 'keeper1':
        out['body'] = S.join([S.box((0.50, 0.95, 0.62), centre=(0.0, 1.98, 0.0), bevel=0.05),
                              S.box((0.20, 0.16, 0.20), centre=(0.0, 2.52, 0.0))])
        out['head'] = S.lathe([(0.0, 2.62), (0.24, 2.64), (0.26, 2.86), (0.24, 3.08), (0.0, 3.10)], 16)
        out['cloak'] = S.lathe([(0.0, 0.0), (0.62, 0.0), (0.52, 0.80), (0.36, 1.46), (0.0, 1.46)], 20)
        arm_r = S.tube([(0.0, 2.35, -0.42), (0.10, 1.95, -0.66), (0.30, 1.60, -0.74)], 0.08, 8)
        halberd = S.join([S.tube([(0.32, 0.10, -0.78), (0.32, 3.45, -0.78)], 0.035, 8),
                          S.box((0.30, 0.42, 0.04), centre=(0.47, 3.15, -0.78), bevel=0.01)])
        out['arm_r'] = S.join([arm_r, halberd])
        arm_l = S.tube([(0.0, 2.35, 0.42), (0.08, 1.95, 0.64), (0.18, 1.62, 0.72)], 0.08, 8)
        bell = S.lathe([(0.0, 1.30), (0.16, 1.30), (0.12, 1.42), (0.07, 1.56), (0.0, 1.58)], 14).moved((0.20, 0.0, 0.74))
        out['arm_l'] = S.join([arm_l, bell])
    else:
        raise PartsError('no synthetic creature of kind %r (moth, crow, beetle, keeper1)' % kind)
    return {k: v.apply(MIRROR) for k, v in sorted(out.items())}


def synthetic(kind, front='+x', up='+y', normal=False):
    """(GLB bytes, labels) of the code-built creature of `kind`, turned so that IN THE FILE its head looks along
    `front` and its back points `up` (the splitter must turn it back); labels: the true part of every triangle, in the
    file's order. One material with a Tripo-like name, double-sided, and a small picture (so the cut carries UVs and
    a picture and renames the material into the vocabulary); normal=True adds a flat normal map, as a generator's."""
    from . import solid as S
    from .raster import png_bytes
    soups = synthetic_parts(kind)
    names = sorted(soups)
    R_g = MIRROR @ turn_matrix(front, up).T @ MIRROR       # the inverse turn: the spec's frame -> the file's
    turned = []
    for n in names:
        s = soups[n].apply(R_g)
        area = np.linalg.norm(np.cross(s.tris[:, 1] - s.tris[:, 0], s.tris[:, 2] - s.tris[:, 0]), axis=1)
        turned.append(s.keep(area > 1e-10))          # no zero-area triangle (the spheres' poles)
    whole = S.join(turned)
    labels = []
    for n, s in zip(names, turned):
        labels += [n] * len(s)
    p = whole.tris.reshape(-1, 3)
    lo, hi = p.min(0), p.max(0)
    uv = (p[:, :2] - lo[:2]) / np.maximum(hi[:2] - lo[:2], 1e-9)
    nrm = np.repeat(np.cross(whole.tris[:, 1] - whole.tris[:, 0], whole.tris[:, 2] - whole.tris[:, 0]), 3, 0)
    nrm /= np.maximum(np.linalg.norm(nrm, axis=1, keepdims=True), 1e-12)
    a8 = np.zeros((32, 32, 3), np.uint8)
    a8[..., 0] = np.linspace(70, 190, 32)[None, :].astype(np.uint8)
    a8[..., 1] = 96
    a8[..., 2] = np.linspace(170, 80, 32)[:, None].astype(np.uint8)
    mats = [{'name': 'tripo_material_0', 'doubleSided': True,
             'pbrMetallicRoughness': {'baseColorTexture': {'index': 0}, 'metallicFactor': 0.0, 'roughnessFactor': 0.8}}]
    images = [('synthetic_picture', 'image/png', png_bytes(a8))]
    if normal:
        flat = np.zeros((16, 16, 3), np.uint8)
        flat[:] = (128, 128, 255)
        mats[0]['normalTexture'] = {'index': 1}
        images.append(('synthetic_normal', 'image/png', png_bytes(flat)))
    # one primitive, one vertex per corner, so the labels follow the file's triangle order exactly
    prim = {'pos': [float(v) for v in p.astype(np.float32).ravel()],
            'nrm': [float(v) for v in nrm.astype(np.float32).ravel()],
            'uv': [float(v) for v in uv.astype(np.float32).ravel()],
            'idx': list(range(len(p))), 'material': 0}
    raw = glbmod.write_glb('synthetic_%s' % kind, [prim], mats, images=images,
                           generator='cozykit parts (synthetic %s)' % kind)
    return raw, labels


def synthetic_moth():
    """GLB bytes of the code-built moth in the spec's frame (kept for the setup's test)."""
    return synthetic('moth')[0]


# ------------------------------------------------------------------------------------------------
# command line
# ------------------------------------------------------------------------------------------------

def main(argv=None):
    argv = list(sys.argv[1:] if argv is None else argv)

    def opt(name, default=None):
        if name in argv:
            i = argv.index(name)
            if i + 1 >= len(argv):
                raise PartsError('%s needs a value' % name)
            v = argv[i + 1]
            del argv[i:i + 2]
            return v
        return default
    try:
        overrides = {}
        while '--param' in argv:
            k, _, v = opt('--param').partition('=')
            try:
                overrides[k.strip()] = float(v)
            except ValueError:
                raise PartsError('--param %s=%s: not a number' % (k, v))
        set_name = opt('--set')
        out_root = opt('--out')
        front = opt('--front')
        up = opt('--up')
        size = opt('--size')
        picture = opt('--picture')
        preview = '--no-preview' not in argv
        catalog = '--no-catalog' not in argv
        args = [a for a in argv if not a.startswith('--')]
        cmd = 'split'
        if args and args[0] in ('fit', 'split', 'synthetic'):
            cmd = args.pop(0)
        if len(args) != 2:
            print(__doc__)
            return 2
        if cmd == 'synthetic':
            raw, _ = synthetic(args[0], front or '+x', up or '+y')
            _write_if_changed(args[1], raw)
            print('parts: synthetic %s -> %s (%d bytes)' % (args[0], args[1], len(raw)))
            return 0
        spec = load_spec(args[1])
        if cmd == 'fit':
            _, table = fit(args[0], spec, overrides, front, up, size, picture)
            return 1 if any(v == 0 for v in table.values()) else 0
        ids, errors = split(args[0], spec, set_name, out_root, overrides, preview, catalog, front=front, up=up,
                            size=size)
    except (PartsError, OSError, ValueError, KeyError, glbmod.GlbError) as e:
        print('parts: %s' % e)
        return 1
    print('parts: %d parts, %d errors' % (len(ids), len(errors)))
    return 1 if errors else 0


if __name__ == '__main__':
    sys.exit(main())
