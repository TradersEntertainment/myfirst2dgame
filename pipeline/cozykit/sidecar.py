"""Sidecar <assetId>.asset.json: analysis of an exported GLB, the sidecar document, its stable
serialisation and the assets.json catalogue entry derived from it. Pure Python (stdlib).

Sidecar fields (cozykit-sidecar/1), all positions and bounds in scene space S (metres):
  format, profile, assetId, set, category, tags, default_layer, sway, file, fileBytes, glb_sha1,
  bounds{min,max,space,units}, size, origin ('ground' | 'custom'), front ([0,0,-1]),
  triangles, budget, materials, textures[{name,mime,size,bytes}], sockets, preview,
  generator, source_hash, kit_version, [size_reason], [notes]
The calibration set's older sidecars (no 'format') are read with the same code.
"""
import hashlib
import json
import math

from . import glb as glbmod
from . import vocab


def _r(x, nd=4):
    v = round(float(x), nd)
    if v == 0:
        v = 0.0          # no '-0.0' in the files
    if v == int(v) and abs(v) < 1e9:
        return int(v)
    return v


def analyse(g):
    """Measure a parsed Glb: triangles, S-space bounds, per-slot data, textures, foliage fronts."""
    js = g.json
    mats = js.get('materials', [])
    tris = 0
    lo = [math.inf] * 3
    hi = [-math.inf] * 3
    slot_tris = {}
    slot_front = {}
    all_pos_s = []
    bad_numbers = False
    for mesh in js.get('meshes', []):
        for prim in mesh.get('primitives', []):
            if prim.get('mode', 4) != 4:
                continue
            pos, _ = g.accessor(prim['attributes']['POSITION'])
            if 'indices' in prim:
                idx, _ = g.accessor(prim['indices'])
            else:
                idx = list(range(len(pos) // 3))
            n_t = len(idx) // 3
            tris += n_t
            mname = mats[prim['material']].get('name', '') if 'material' in prim and prim['material'] < len(mats) else ''
            slot_tris[mname] = slot_tris.get(mname, 0) + n_t
            ps = []
            for i in range(0, len(pos) - 2, 3):
                x, y, z = pos[i], pos[i + 1], -pos[i + 2]
                if not (math.isfinite(x) and math.isfinite(y) and math.isfinite(z)):
                    bad_numbers = True
                    continue
                ps.append((x, y, z))
                if x < lo[0]: lo[0] = x
                if y < lo[1]: lo[1] = y
                if z < lo[2]: lo[2] = z
                if x > hi[0]: hi[0] = x
                if y > hi[1]: hi[1] = y
                if z > hi[2]: hi[2] = z
            all_pos_s.extend(ps)
            # front share of triangle normals (S): facing the camera means normal.z < 0
            front = back = 0
            if len(ps) == len(pos) // 3:
                for t in range(n_t):
                    a, b, c = idx[3 * t], idx[3 * t + 1], idx[3 * t + 2]
                    if max(a, b, c) >= len(ps):
                        continue
                    pa, pb, pc = ps[a], ps[b], ps[c]
                    ux, uy, uz = pb[0] - pa[0], pb[1] - pa[1], pb[2] - pa[2]
                    vx, vy, vz = pc[0] - pa[0], pc[1] - pa[1], pc[2] - pa[2]
                    # S is left-handed: the visible-side normal of a CCW (in G) triangle is -(u x v) in S
                    nx, ny, nz = uy * vz - uz * vy, uz * vx - ux * vz, ux * vy - uy * vx
                    ln = math.sqrt(nx * nx + ny * ny + nz * nz)
                    if ln < 1e-12:
                        continue
                    nz_s = -nz / ln
                    if abs(nz_s) < 0.15:
                        continue
                    if nz_s < 0:
                        front += 1
                    else:
                        back += 1
            f0, b0 = slot_front.get(mname, (0, 0))
            slot_front[mname] = (f0 + front, b0 + back)
    if tris == 0 or not all_pos_s:
        lo = [0.0] * 3
        hi = [0.0] * 3
    textures = []
    for i, im in enumerate(js.get('images', [])):
        try:
            raw = g.image_bytes(i)
            fmt, w, h, extra = glbmod.image_info(raw)
            nbytes = len(raw)
        except glbmod.GlbError:
            fmt, w, h, extra, nbytes = 'external', 0, 0, {}, 0
        textures.append({'name': im.get('name', ''), 'mime': im.get('mimeType', ''), 'size': [w, h],
                         'bytes': nbytes, 'format': fmt, 'extra': extra})
    # footprint: vertices within FOOTPRINT_SLAB_M of the lowest point
    fp = None
    if all_pos_s:
        y0 = lo[1]
        sel = [(p[0], p[2]) for p in all_pos_s if p[1] <= y0 + vocab.FOOTPRINT_SLAB_M]
        if sel:
            xs = [s[0] for s in sel]
            zs = [s[1] for s in sel]
            fp = (min(xs), min(zs), max(xs), max(zs))
    return {'triangles': tris, 'min': lo, 'max': hi, 'materials': [m.get('name', '') for m in mats],
            'slot_tris': slot_tris, 'slot_front': slot_front, 'textures': textures, 'footprint': fp,
            'bad_numbers': bad_numbers}


def make_sidecar(spec, glb_path, glb_bytes, analysis, preview_rel, generator_rel, source_hash, kit_version,
                 sockets_s):
    """spec: registry AssetSpec. sockets_s: {name: {...}} already in S."""
    a = analysis
    sc = {
        'format': vocab.SIDECAR_FORMAT,
        'profile': spec.profile,
        'assetId': spec.id,
        'set': spec.set,
        'category': spec.category,
        'tags': list(spec.tags),
        'default_layer': spec.layer,
        'sway': spec.sway,
        'file': spec.id + '.glb',
        'fileBytes': len(glb_bytes),
        'glb_sha1': hashlib.sha1(glb_bytes).hexdigest(),
        'bounds': {'min': [_r(v) for v in a['min']], 'max': [_r(v) for v in a['max']], 'space': 'S', 'units': 'm'},
        'size': [_r(a['max'][i] - a['min'][i]) for i in range(3)],
        'origin': spec.origin,
        'front': [0, 0, -1],
        'triangles': a['triangles'],
        'budget': spec.budget,
        'materials': a['materials'],
        'textures': [{'name': t['name'], 'mime': t['mime'], 'size': t['size'], 'bytes': t['bytes']}
                     for t in a['textures']],
        'sockets': sockets_s,
        'preview': preview_rel,
        'generator': generator_rel,
        'source_hash': source_hash,
        'kit_version': kit_version,
    }
    if spec.size_reason:
        sc['size_reason'] = spec.size_reason
    if spec.notes:
        sc['notes'] = spec.notes
    return sc


def dumps(sidecar):
    """Stable text: fixed key order (insertion), 2-space indent, LF, trailing newline."""
    return json.dumps(sidecar, indent=2, ensure_ascii=False) + '\n'


def socket_to_s(name, pos_b, **kw):
    """Socket authored in Blender space -> S-space sidecar dict (rounded to 0.1 mm)."""
    p = vocab.b_to_s(pos_b)
    d = {'pos': [_r(v) for v in p]}
    for k in ('yaw', 'rot', 'color', 'cd', 'radius'):
        if kw.get(k) is not None:
            v = kw[k]
            d[k] = [_r(x) for x in v] if isinstance(v, (list, tuple)) else (_r(v) if isinstance(v, float) else v)
    return d


def catalog_entry(sc):
    """assets.json entry (DATA_FORMATS 3.2) from a sidecar: only the keys the schema allows."""
    b = sc['bounds']
    e = {'bounds': [list(b['min']), list(b['max'])],
         'category': sc['category'],
         'layer': sc.get('default_layer', 'play'),
         'tris': sc['triangles'],
         'materials': list(sc['materials']),
         'sway': sc.get('sway', 'none')}
    socks = {}
    for name, s in (sc.get('sockets') or {}).items():
        socks[name] = {k: s[k] for k in vocab.SOCKET_KEYS if k in s}
    if socks:
        e['sockets'] = socks
    if sc.get('preview'):
        e['preview'] = sc['preview']
    return e
