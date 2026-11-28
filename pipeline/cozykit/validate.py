"""Contract validator for exported assets: parses the .glb itself (JSON + BIN chunks, stdlib only,
no bpy) plus its sidecar. Fast, and runs anywhere Python 3 runs.

usage (from pipeline/):
  python -m cozykit.validate <file.glb | set directory | meshes root> ...  [--profile P] [--json] [--quiet]
  python -m cozykit.validate --selftest
The limits come from a profile (cozykit/profiles/*.json): the sidecar's "profile", else
'storybook'; --profile forces one for every file.
Exit status: 0 when no file has an error, 1 otherwise. Warnings never fail the run.

Every rule has a code (V01..). docs/COZYKIT.md has the table.
"""
import json
import math
import os
import sys

from . import glb as glbmod
from . import profile as profmod
from . import vocab
from .sidecar import analyse

RULES = {
    'V01': 'file is a readable GLB 2.0 (header, JSON chunk, BIN chunk, views in range)',
    'V02': 'exactly one scene, one node, one mesh; node has the mesh; no children / hierarchy',
    'V03': 'node transform is identity (no matrix / translation / rotation / scale)',
    'V04': 'file name = node name = mesh name = asset id; id is [a-z0-9_]; set prefix matches folder',
    'V05': 'no cameras, lights, animations, skins, morph targets',
    'V06': 'no COLOR_n / JOINTS / WEIGHTS attributes; POSITION + NORMAL (+ TEXCOORD_0) present; triangles only',
    'V07': 'only allowed extensions; nothing in extensionsRequired',
    'V08': '1 to max_slots (profile) materials, names in the slot vocabulary, unique, every one used, every primitive has one',
    'V09': 'alphaMode MASK + doubleSided exactly on foliage slots; opaque / emit slots OPAQUE and single-sided '
           '(a backdrop card\'s emit slot may be MASK: a cut-out, never BLEND)',
    'V10': 'emit_* slots emit (emissive texture or factor), nothing else emits (except glow)',
    'V11': 'textures embedded, JPEG / PNG, <= tex_max_px; texture kinds allowed by the profile; foliage base colour is PNG with alpha',
    'V12': 'triangle count within the category budget of the profile',
    'V13': 'sidecar present, parses, agrees with the file (id, triangles, materials, size, textures)',
    'V14': 'sidecar bounds equal the geometry within 1 mm',
    'V15': 'origin on the ground under the footprint (unless the sidecar says origin "custom")',
    'V16': 'sockets: valid names, positions near the asset, light sockets carry color / cd / radius',
    'V17': 'file size: above size_guide_kb needs a sidecar size_reason (then a warning); above size_hard_kb is an error',
    'V18': 'front: sidecar front = [0,0,-1]; foliage cards are wound to face the camera',
    'V19': 'layer, sway, category and profile values are valid',
    'V20': 'positions and normals finite; normals unit length',
}


class Report:
    def __init__(self, path):
        self.path = path
        self.profile = None
        self.errors = []
        self.warnings = []

    def err(self, code, msg):
        self.errors.append((code, msg))

    def warn(self, code, msg):
        self.warnings.append((code, msg))

    @property
    def ok(self):
        return not self.errors

    def codes(self):
        return sorted(set(c for c, _ in self.errors))


def _is_identity(node):
    if 'matrix' in node:
        m = node['matrix']
        ident = [1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1]
        return all(abs(a - b) < 1e-9 for a, b in zip(m, ident))
    t = node.get('translation', [0, 0, 0])
    r = node.get('rotation', [0, 0, 0, 1])
    s = node.get('scale', [1, 1, 1])
    return (all(abs(v) < 1e-9 for v in t) and all(abs(a - b) < 1e-9 for a, b in zip(r, [0, 0, 0, 1]))
            and all(abs(v - 1) < 1e-9 for v in s))


def _png_has_alpha(raw):
    if raw[:8] != b'\x89PNG\r\n\x1a\n':
        return False
    ctype = raw[25]
    if ctype in (4, 6):
        return True
    i = 8
    import struct
    while i + 8 <= len(raw):
        n, typ = struct.unpack_from('>I4s', raw, i)
        if typ == b'tRNS':
            return True
        if typ == b'IDAT':
            return False
        i += 12 + n
    return False


def _tex_refs(mat):
    """[(role, texture index, textureInfo dict)] referenced by a material."""
    out = []
    pbr = mat.get('pbrMetallicRoughness', {})
    for role, holder in (('baseColorTexture', pbr), ('metallicRoughnessTexture', pbr), ('normalTexture', mat),
                         ('occlusionTexture', mat), ('emissiveTexture', mat)):
        if role in holder:
            out.append((role, holder[role].get('index'), holder[role]))
    return out


def _load_sidecar(path):
    try:
        with open(path, encoding='utf-8') as f:
            return json.load(f), None
    except OSError:
        return None, None
    except ValueError as e:
        return None, str(e)


def check_file(path, sidecar_path=None, expect_set=None, profile=None):
    """Validate one .glb and its sidecar against a profile (name, Profile, or None: the sidecar's
    "profile", else the default). Returns a Report (report.profile says which one was used)."""
    rep = Report(path)
    stem = os.path.basename(path)
    if stem.endswith('.glb'):
        stem = stem[:-4]
    sidecar_path = sidecar_path or os.path.join(os.path.dirname(path), stem + '.asset.json')
    sc0, _ = _load_sidecar(sidecar_path)
    pname = profile.name if isinstance(profile, profmod.Profile) else profile
    if pname is None:
        pname = (sc0 or {}).get('profile') or profmod.DEFAULT
    try:
        P = profmod.get(pname)
    except ValueError as e:
        rep.err('V19', str(e))
        P = profmod.get(profmod.DEFAULT)
    rep.profile = P.name
    try:
        g = glbmod.read_glb(path)
    except (OSError, glbmod.GlbError) as e:
        rep.err('V01', str(e))
        return rep
    js = g.json
    try:
        for i in range(len(js.get('bufferViews', []))):
            g.view_bytes(i)
    except (glbmod.GlbError, KeyError) as e:
        rep.err('V01', str(e))
        return rep

    # ---- V02 structure ------------------------------------------------------------------
    nodes = js.get('nodes', [])
    meshes = js.get('meshes', [])
    scenes = js.get('scenes', [])
    if len(scenes) != 1 or scenes[0].get('nodes') != [0]:
        rep.err('V02', 'expected one scene whose only root is node 0, got %r' % [s.get('nodes') for s in scenes])
    if len(nodes) != 1:
        rep.err('V02', 'expected exactly 1 node, found %d' % len(nodes))
    if len(meshes) != 1:
        rep.err('V02', 'expected exactly 1 mesh, found %d' % len(meshes))
    node = nodes[0] if nodes else {}
    if node.get('mesh') != 0:
        rep.err('V02', 'node 0 does not carry mesh 0')
    for n in nodes:
        if n.get('children'):
            rep.err('V02', 'node %r has children (no hierarchy allowed)' % n.get('name'))
        if 'camera' in n or 'skin' in n:
            rep.err('V05', 'node %r references a camera or skin' % n.get('name'))
    # ---- V03 transform ------------------------------------------------------------------
    for n in nodes:
        if not _is_identity(n):
            rep.err('V03', 'node %r has a non-identity transform (apply transforms before export)' % n.get('name'))
    # ---- V04 names ----------------------------------------------------------------------
    nname = node.get('name')
    mname = meshes[0].get('name') if meshes else None
    if not vocab.ID_RE.match(stem):
        rep.err('V04', 'file name %r is not a valid id [a-z0-9_]' % stem)
    if nname != stem:
        rep.err('V04', 'node name %r != file name %r' % (nname, stem))
    if mname != stem:
        rep.err('V04', 'mesh name %r != file name %r' % (mname, stem))
    folder = os.path.basename(os.path.dirname(os.path.abspath(path)))
    sset = expect_set or folder
    if '_' in stem and stem.split('_', 1)[0] != sset:
        rep.warn('V04', 'id prefix %r does not match the set folder %r' % (stem.split('_', 1)[0], sset))
    # ---- V05 forbidden content ---------------------------------------------------------
    for key in ('cameras', 'animations', 'skins'):
        if js.get(key):
            rep.err('V05', '%s present (%d)' % (key, len(js[key])))
    if 'KHR_lights_punctual' in json.dumps(js.get('extensions', {})) or \
            'KHR_lights_punctual' in js.get('extensionsUsed', []):
        rep.err('V05', 'lights present (KHR_lights_punctual)')
    # ---- V07 extensions ----------------------------------------------------------------
    for ext in js.get('extensionsUsed', []):
        if ext not in P.allowed_extensions:
            rep.err('V07', 'extension %s is not allowed (allowed: %s)' % (ext, ', '.join(P.allowed_extensions)))
    if js.get('extensionsRequired'):
        rep.err('V07', 'extensionsRequired must be empty, got %r' % js['extensionsRequired'])
    # ---- V06 attributes / primitives ---------------------------------------------------
    mats = js.get('materials', [])
    used = set()
    for mesh in meshes:
        if mesh.get('weights'):
            rep.err('V05', 'mesh has morph target weights')
        for k, prim in enumerate(mesh.get('primitives', [])):
            attrs = prim.get('attributes', {})
            for a in attrs:
                if a.startswith('COLOR_'):
                    rep.err('V06', 'primitive %d carries vertex colours (%s)' % (k, a))
                if a.startswith('JOINTS_') or a.startswith('WEIGHTS_'):
                    rep.err('V06', 'primitive %d carries skinning attribute %s' % (k, a))
            if 'POSITION' not in attrs:
                rep.err('V06', 'primitive %d has no POSITION' % k)
            if 'NORMAL' not in attrs:
                rep.err('V06', 'primitive %d has no NORMAL (normals must be exported)' % k)
            if 'TEXCOORD_0' not in attrs:
                rep.warn('V06', 'primitive %d has no TEXCOORD_0' % k)
            if prim.get('targets'):
                rep.err('V05', 'primitive %d has morph targets' % k)
            if prim.get('mode', 4) != 4:
                rep.err('V06', 'primitive %d mode %r is not TRIANGLES' % (k, prim.get('mode')))
            if 'material' not in prim:
                rep.err('V08', 'primitive %d has no material' % k)
            else:
                used.add(prim['material'])
            if 'extensions' in prim:
                rep.err('V07', 'primitive %d carries extensions %r' % (k, list(prim['extensions'])))
    # ---- V08 materials -----------------------------------------------------------------
    names = [m.get('name', '') for m in mats]
    if not (1 <= len(mats) <= P.max_slots):
        rep.err('V08', '%d materials; 1 to %d allowed (profile %s)' % (len(mats), P.max_slots, P.name))
    for n in names:
        if not vocab.slot_ok(n):
            rep.err('V08', 'material %r is not in the slot vocabulary' % n)
    if len(set(names)) != len(names):
        rep.err('V08', 'duplicate material names %r' % names)
    for i in range(len(mats)):
        if i not in used:
            rep.err('V08', 'material %r is not used by any primitive' % names[i])
    # ---- V09 / V10 / V11 per material ---------------------------------------------------
    images = js.get('images', [])
    textures = js.get('textures', [])
    for m in mats:
        name = m.get('name', '')
        beh = vocab.slot_behaviour(name)
        mode = m.get('alphaMode', 'OPAQUE')
        ds = bool(m.get('doubleSided', False))
        if beh == 'foliage':
            if mode != 'MASK':
                rep.err('V09', '%s: alphaMode %s, foliage needs MASK' % (name, mode))
            if not ds:
                rep.err('V09', '%s: foliage must be doubleSided' % name)
            if abs(m.get('alphaCutoff', 0.5) - 0.5) > 1e-6:
                rep.warn('V09', '%s: alphaCutoff %s (expected the default 0.5)' % (name, m.get('alphaCutoff')))
        elif beh == 'emit' and mode == 'MASK' and (sc0 or {}).get('category') == 'backdrop':
            # backdrop cards (cozykit/cards.py): the picture's alpha as a cut-out, single-sided
            if ds:
                rep.err('V09', '%s: doubleSided is reserved for foliage' % name)
        elif beh in ('opaque', 'emit'):
            if mode != 'OPAQUE':
                rep.err('V09', '%s: alphaMode %s, %s slots must be OPAQUE' % (name, mode, beh))
            if ds:
                rep.err('V09', '%s: doubleSided is reserved for foliage' % name)
        else:   # glass / water / glow: reserved behaviours, blend allowed
            if mode == 'MASK':
                rep.warn('V09', '%s: MASK on a %s slot' % (name, beh))
        emits = ('emissiveTexture' in m) or any(abs(v) > 1e-6 for v in m.get('emissiveFactor', [0, 0, 0]))
        if beh == 'emit' and not emits:
            rep.err('V10', '%s: emit slot has no emission' % name)
        if beh not in ('emit', 'glow') and emits:
            rep.err('V10', '%s: only emit_* (and glow) slots may emit' % name)
        if beh == 'emit' and emits:
            strength = m.get('extensions', {}).get('KHR_materials_emissive_strength', {}).get('emissiveStrength', 1.0)
            if strength < 1.0 or strength > 60:
                rep.warn('V10', '%s: emissive strength %.2f outside 1..60 nits' % (name, strength))
        for ext in m.get('extensions', {}):
            if ext not in P.allowed_extensions:
                rep.err('V07', '%s: material extension %s not allowed' % (name, ext))
        for role, ti, info in _tex_refs(m):
            if 'extensions' in info:
                rep.err('V07', '%s.%s carries texture extensions %r' % (name, role, list(info['extensions'])))
            if info.get('texCoord', 0) != 0:
                rep.err('V11', '%s.%s uses texCoord %r (only TEXCOORD_0)' % (name, role, info.get('texCoord')))
            if ti is None or ti >= len(textures) or textures[ti].get('source') is None or \
                    textures[ti]['source'] >= len(images):
                rep.err('V11', '%s.%s references a missing texture' % (name, role))
                continue
            src = textures[ti]['source']
            im = images[src]
            if 'uri' in im:
                rep.err('V11', '%s.%s image is external (uri); images must be embedded' % (name, role))
                continue
            try:
                raw = g.image_bytes(src)
            except glbmod.GlbError as e:
                rep.err('V11', str(e))
                continue
            fmt, w, h, _ = glbmod.image_info(raw)
            if fmt not in ('png', 'jpeg'):
                rep.err('V11', '%s.%s image is %s (JPEG or PNG only)' % (name, role, fmt))
            if max(w, h) > P.tex_max_px:
                rep.err('V11', '%s.%s image %dx%d exceeds %d px (profile %s)' % (name, role, w, h, P.tex_max_px, P.name))
            if w and h and (w & (w - 1) or h & (h - 1)):
                rep.warn('V11', '%s.%s image %dx%d is not a power of two' % (name, role, w, h))
            rule = P.texture_kinds.get(role, 'error')
            if rule == 'error':
                rep.err('V11', '%s uses %s, which profile %s does not allow' % (name, role, P.name))
            elif rule == 'warn':
                rep.warn('V11', '%s uses %s (profile %s prefers factors)' % (name, role, P.name))
            if role == 'baseColorTexture':
                if beh == 'foliage':
                    if fmt != 'png' or not _png_has_alpha(raw):
                        rep.err('V11', '%s: foliage base colour must be a PNG with alpha' % name)
                elif beh in ('opaque', 'emit') and fmt not in P.opaque_base_formats:
                    rep.warn('V11', '%s: opaque base colour is %s (profile %s wants %s)'
                             % (name, fmt, P.name, '/'.join(P.opaque_base_formats)))
            elif fmt not in P.data_formats:
                rep.err('V11', '%s.%s is %s (profile %s allows %s)' % (name, role, fmt, P.name, P.data_formats))
    # ---- geometry ------------------------------------------------------------------------
    try:
        a = analyse(g)
    except (glbmod.GlbError, KeyError, IndexError, TypeError) as e:
        rep.err('V01', 'geometry unreadable: %s' % e)
        return rep
    if a['bad_numbers']:
        rep.err('V20', 'non-finite vertex positions')
    for mesh in meshes:
        for prim in mesh.get('primitives', []):
            if 'NORMAL' in prim.get('attributes', {}):
                nrm, _ = g.accessor(prim['attributes']['NORMAL'])
                badn = 0
                for i in range(0, len(nrm) - 2, 3):
                    x, y, z = nrm[i], nrm[i + 1], nrm[i + 2]
                    if not (math.isfinite(x) and math.isfinite(y) and math.isfinite(z)) or \
                            abs(x * x + y * y + z * z - 1.0) > 0.02:
                        badn += 1
                if badn:
                    rep.err('V20', '%d normals are not finite unit vectors' % badn)

    # ---- sidecar -------------------------------------------------------------------------
    if not os.path.exists(sidecar_path):
        rep.err('V13', 'missing sidecar %s' % os.path.basename(sidecar_path))
        return rep
    sc, perr = _load_sidecar(sidecar_path)
    if sc is None:
        rep.err('V13', 'sidecar does not parse: %s' % perr)
        return rep
    sid = sc.get('assetId')
    if sid != stem:
        rep.err('V13', 'sidecar assetId %r != file name %r' % (sid, stem))
    legacy = sc.get('format') != vocab.SIDECAR_FORMAT
    if legacy:
        rep.warn('V13', 'sidecar has no "format": "%s" (legacy sidecar; not built by cozykit)' % vocab.SIDECAR_FORMAT)
    for key in ('category', 'bounds', 'triangles', 'materials'):
        if key not in sc:
            rep.err('V13', 'sidecar lacks %r' % key)
    if not legacy:
        for key in ('default_layer', 'sway', 'front', 'origin', 'source_hash', 'preview', 'fileBytes', 'profile'):
            if key not in sc:
                rep.err('V13', 'sidecar lacks %r' % key)
    # V19 enums
    cat = sc.get('category')
    if cat not in P.budgets:
        rep.err('V19', 'category %r unknown in profile %s (known: %s)' % (cat, P.name, ', '.join(P.categories)))
    layer = sc.get('default_layer', sc.get('layer'))
    if layer is not None and layer not in vocab.LAYERS:
        rep.err('V19', 'default_layer %r not one of %s' % (layer, vocab.LAYERS))
    if sc.get('sway', 'none') not in vocab.SWAY:
        rep.err('V19', 'sway %r not one of %s' % (sc.get('sway'), vocab.SWAY))
    # V12 budget
    if cat in P.budgets and a['triangles'] > P.budgets[cat]:
        rep.err('V12', '%d triangles over the %s budget of %d (profile %s)' % (a['triangles'], cat, P.budgets[cat], P.name))
    if 'budget' in sc and a['triangles'] > sc['budget']:
        rep.err('V12', '%d triangles over the asset budget of %d' % (a['triangles'], sc['budget']))
    # V13 agreement
    if 'triangles' in sc and sc['triangles'] != a['triangles']:
        rep.err('V13', 'sidecar triangles %r != file %d' % (sc['triangles'], a['triangles']))
    if 'materials' in sc and list(sc['materials']) != a['materials']:
        rep.err('V13', 'sidecar materials %r != file %r' % (sc['materials'], a['materials']))
    if 'fileBytes' in sc and sc['fileBytes'] != g.size:
        rep.err('V13', 'sidecar fileBytes %r != file %d' % (sc['fileBytes'], g.size))
    if 'textures' in sc:
        st = sorted((t.get('mime'), tuple(t.get('size', []))) for t in sc['textures'])
        ft = sorted((t['mime'], tuple(t['size'])) for t in a['textures'])
        if st != ft:
            rep.err('V13', 'sidecar textures %r != file %r' % (st, ft))
    # V14 bounds
    b = sc.get('bounds', {})
    try:
        smin, smax = b['min'], b['max']
        dev = max(max(abs(smin[i] - a['min'][i]), abs(smax[i] - a['max'][i])) for i in range(3))
        if dev > vocab.BOUNDS_TOL_M:
            rep.err('V14', 'sidecar bounds differ from the geometry by %.4f m (file min %s max %s)'
                    % (dev, [round(v, 4) for v in a['min']], [round(v, 4) for v in a['max']]))
    except (KeyError, TypeError, IndexError):
        rep.err('V14', 'sidecar bounds malformed: %r' % (b,))
    # V15 origin
    origin = sc.get('origin', 'ground')
    if origin == 'ground':
        y0 = a['min'][1]
        if not (vocab.GROUND_TOL_M[0] <= y0 <= vocab.GROUND_TOL_M[1]):
            rep.err('V15', 'lowest point y=%.3f m: the origin must be on the ground (y 0, allowed %.2f..%.3f)'
                    % (y0, vocab.GROUND_TOL_M[0], vocab.GROUND_TOL_M[1]))
        fp = a['footprint']
        if fp:
            x0, z0, x1, z1 = fp
            if not (x0 - 0.02 <= 0 <= x1 + 0.02 and z0 - 0.02 <= 0 <= z1 + 0.02):
                rep.err('V15', 'origin is not under the footprint (footprint x %.2f..%.2f, z %.2f..%.2f)'
                        % (x0, x1, z0, z1))
            else:
                cx, cz = (x0 + x1) / 2, (z0 + z1) / 2
                if abs(cx) > 0.25 * (x1 - x0) + 0.05 or abs(cz) > 0.25 * (z1 - z0) + 0.05:
                    rep.warn('V15', 'origin is %.2f / %.2f m off the footprint centre' % (cx, cz))
    elif origin != 'custom':
        rep.err('V15', 'origin %r must be "ground" or "custom"' % origin)
    # V16 sockets
    socks = sc.get('sockets') or {}
    if not isinstance(socks, dict):
        rep.err('V16', 'sockets must be an object')
        socks = {}
    for sname, s in socks.items():
        if not vocab.SOCKET_RE.match(sname):
            rep.err('V16', 'socket name %r (light|hang|sit|emit|interact[_tag])' % sname)
        pos = s.get('pos')
        if not (isinstance(pos, list) and len(pos) == 3 and all(isinstance(v, (int, float)) and math.isfinite(v) for v in pos)):
            rep.err('V16', 'socket %r: pos must be 3 finite numbers' % sname)
            continue
        for i in range(3):
            if not (a['min'][i] - 0.5 <= pos[i] <= a['max'][i] + 0.5):
                rep.err('V16', 'socket %r at %r is far outside the asset bounds' % (sname, pos))
                break
        for k in s:
            if k not in vocab.SOCKET_KEYS:
                rep.warn('V16', 'socket %r: key %r is not in assets.schema.json (the catalogue drops it)' % (sname, k))
        if sname.split('_', 1)[0] == 'light':
            col = s.get('color')
            ok_col = (isinstance(col, str) and len(col) in (7, 9) and col.startswith('#')) or \
                (isinstance(col, list) and len(col) in (3, 4))
            if not ok_col:
                rep.err('V16', 'light socket %r: color missing or malformed' % sname)
            cd = s.get('cd')
            if not isinstance(cd, (int, float)) or not (vocab.LIGHT_CD_RANGE[0] <= cd <= vocab.LIGHT_CD_RANGE[1]):
                rep.err('V16', 'light socket %r: cd %r outside %s' % (sname, cd, vocab.LIGHT_CD_RANGE))
            rad = s.get('radius')
            if not isinstance(rad, (int, float)) or not (vocab.LIGHT_RADIUS_RANGE[0] <= rad <= vocab.LIGHT_RADIUS_RANGE[1]):
                rep.err('V16', 'light socket %r: radius %r outside %s' % (sname, rad, vocab.LIGHT_RADIUS_RANGE))
    # V17 file size
    if g.size > P.size_hard_bytes:
        rep.err('V17', '%.0f KB exceeds the hard cap of %d KB (profile %s)' % (g.size / 1024, P.size_hard_kb, P.name))
    elif g.size > P.size_guide_bytes:
        if sc.get('size_reason'):
            rep.warn('V17', '%.0f KB > %d KB (reason: %s)' % (g.size / 1024, P.size_guide_kb, sc['size_reason']))
        else:
            rep.err('V17', '%.0f KB > %d KB and the sidecar gives no size_reason' % (g.size / 1024, P.size_guide_kb))
    # V18 front
    front = sc.get('front')
    if front is not None and list(front) != [0, 0, -1]:
        rep.err('V18', 'sidecar front %r; the front must face the camera, [0, 0, -1] in S' % (front,))
    if front is None and not legacy:
        rep.err('V18', 'sidecar has no front')
    for slot, (fr, bk) in a['slot_front'].items():
        if vocab.slot_behaviour(slot) != 'foliage' or fr + bk == 0:
            continue
        share = fr / float(fr + bk)
        if share < vocab.CARD_FRONT_SHARE:
            rep.err('V18', '%s: only %.0f%% of the cards face the camera (>= %.0f%% required; asset turned or '
                           'cards wound backwards?)' % (slot, 100 * share, 100 * vocab.CARD_FRONT_SHARE))
    # preview
    pv = sc.get('preview')
    if pv and not legacy:
        root = _repo_root_from(path)
        if root and not os.path.exists(os.path.join(root, pv)):
            rep.warn('V13', 'preview %s does not exist yet' % pv)
    return rep


def _repo_root_from(path):
    d = os.path.dirname(os.path.abspath(path))
    for _ in range(8):
        if os.path.isdir(os.path.join(d, 'pipeline')) and os.path.isdir(os.path.join(d, 'docs')):
            return d
        d = os.path.dirname(d)
    return None


def collect(paths):
    """Expand files / set directories / a meshes root into (glb files, orphan sidecars)."""
    glbs, orphans = [], []
    for p in paths:
        if os.path.isdir(p):
            entries = sorted(os.listdir(p))
            subdirs = [os.path.join(p, e) for e in entries if os.path.isdir(os.path.join(p, e))]
            files = [e for e in entries if e.endswith('.glb')]
            for e in files:
                glbs.append(os.path.join(p, e))
            for e in entries:
                if e.endswith('.asset.json') and e[:-len('.asset.json')] + '.glb' not in files:
                    orphans.append(os.path.join(p, e))
            if not files:
                for sd in subdirs:
                    g2, o2 = collect([sd])
                    glbs += g2
                    orphans += o2
        else:
            glbs.append(p)
    return glbs, orphans


def run(paths, as_json=False, quiet=False, out=sys.stdout, profile=None):
    glbs, orphans = collect(paths)
    reports = [check_file(p, profile=profile) for p in glbs]
    for o in orphans:
        r = Report(o)
        r.err('V13', 'sidecar without a .glb')
        reports.append(r)
    nerr = sum(1 for r in reports if r.errors)
    nwarn = sum(len(r.warnings) for r in reports)
    if as_json:
        json.dump([{'file': r.path, 'ok': r.ok, 'errors': r.errors, 'warnings': r.warnings} for r in reports],
                  out, indent=1)
        out.write('\n')
    else:
        for r in reports:
            tag = 'OK  ' if r.ok else 'FAIL'
            if quiet and r.ok and not r.warnings:
                continue
            out.write('%s %s [%s]%s\n' % (tag, os.path.relpath(r.path), getattr(r, 'profile', '?'),
                                            ('  (%d warnings)' % len(r.warnings)) if r.warnings else ''))
            for c, m in r.errors:
                out.write('     error %s %s\n' % (c, m))
            for c, m in r.warnings:
                out.write('     warn  %s %s\n' % (c, m))
        out.write('validate: %d files, %d failed, %d warnings\n' % (len(reports), nerr, nwarn))
    return 0 if nerr == 0 and reports else (1 if nerr else 2)


def main(argv=None):
    argv = list(sys.argv[1:] if argv is None else argv)
    if '--selftest' in argv:
        from .selftest import run_selftest
        return run_selftest(verbose='-v' in argv)
    if '--rules' in argv:
        for k, v in RULES.items():
            print(k, v)
        return 0
    prof = None
    if '--profile' in argv:
        i = argv.index('--profile')
        prof = argv[i + 1]
        del argv[i:i + 2]
        profmod.get(prof)
    as_json = '--json' in argv
    quiet = '--quiet' in argv
    paths = [a for a in argv if not a.startswith('--')]
    if not paths:
        print(__doc__)
        return 2
    return run(paths, as_json=as_json, quiet=quiet, profile=prof)


if __name__ == '__main__':
    sys.exit(main())
