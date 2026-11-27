"""Mutation self-test for the validator: manufacture one valid asset, then one file per violation,
and check that the validator flags each with the expected rule. Stdlib only.

    python -m cozykit.validate --selftest      ->  "selftest: N / N violations caught"
It runs once per shipped profile (storybook, cinematic): mutations that depend on a limit (slot
count, texture size, budget, file size, texture kinds) are generated from that profile's numbers.
"""
import base64
import copy
import json
import os
import shutil
import struct
import sys
import tempfile
import zlib

from . import glb as glbmod
from . import profile as profmod
from . import vocab
from .validate import check_file

TINY_JPEG = base64.b64decode(
    '/9j/4AAQSkZJRgABAQAAAQABAAD/2wBDAAoHBwgHBgoICAgLCgoLDhgQDg0NDh0VFhEYIx8lJCIfIiEmKzcvJik0KSEiMEExNDk7Pj4+JS5ESUM8SDc9Pjv/'
    '2wBDAQoLCw4NDhwQEBw7KCIoOzs7Ozs7Ozs7Ozs7Ozs7Ozs7Ozs7Ozs7Ozs7Ozs7Ozs7Ozs7Ozs7Ozs7Ozs7Ozs7Ozv/wAARCAAQABADASIAAhEBAxEB/8QAHwAA'
    'AQUBAQEBAQEAAAAAAAAAAAECAwQFBgcICQoL/8QAtRAAAgEDAwIEAwUFBAQAAAF9AQIDAAQRBRIhMUEGE1FhByJxFDKBkaEII0KxwRVS0fAkM2JyggkKFhcYGRol'
    'JicoKSo0NTY3ODk6Q0RFRkdISUpTVFVWV1hZWmNkZWZnaGlqc3R1dnd4eXqDhIWGh4iJipKTlJWWl5iZmqKjpKWmp6ipqrKztLW2t7i5usLDxMXGx8jJytLT1NXW'
    '19jZ2uHi4+Tl5ufo6erx8vP09fb3+Pn6/8QAHwEAAwEBAQEBAQEBAQAAAAAAAAECAwQFBgcICQoL/8QAtREAAgECBAQDBAcFBAQAAQJ3AAECAxEEBSExBhJBUQdh'
    'cRMiMoEIFEKRobHBCSMzUvAVYnLRChYkNOEl8RcYGRomJygpKjU2Nzg5OkNERUZHSElKU1RVVldYWVpjZGVmZ2hpanN0dXZ3eHl6goOEhYaHiImKkpOUlZaXmJma'
    'oqOkpaanqKmqsrO0tba3uLm6wsPExcbHyMnK0tPU1dbX2Nna4uPk5ebn6Onq8vP09fb3+Pn6/9oADAMBAAIRAxEAPwDaoooryT1j/9k=')


def make_png(w, h, alpha=True):
    ch = 4 if alpha else 3
    row = b'\x00' + bytes([90, 140, 60, 255][:ch]) * w
    raw = row * h
    ihdr = struct.pack('>IIBBBBB', w, h, 8, 6 if alpha else 2, 0, 0, 0)

    def chunk(t, d):
        return struct.pack('>I', len(d)) + t + d + struct.pack('>I', zlib.crc32(t + d) & 0xffffffff)
    return b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', ihdr) + chunk(b'IDAT', zlib.compress(raw, 9)) + chunk(b'IEND', b'')


def _box(lo, hi):
    """24-vertex box in glTF space, outward CCW faces, per-face normals and 0..1 UVs."""
    pos, nrm, uv, idx = [], [], [], []
    for axis in range(3):
        for sign in (-1, 1):
            u_ax, v_ax = [a for a in range(3) if a != axis]
            corners = []
            for (cu, cv) in ((0, 0), (1, 0), (1, 1), (0, 1)):
                p = [0.0, 0.0, 0.0]
                p[axis] = hi[axis] if sign > 0 else lo[axis]
                p[u_ax] = hi[u_ax] if cu else lo[u_ax]
                p[v_ax] = hi[v_ax] if cv else lo[v_ax]
                corners.append((p, (cu, cv)))
            a, b, c = corners[0][0], corners[1][0], corners[2][0]
            cr = [(b[1] - a[1]) * (c[2] - a[2]) - (b[2] - a[2]) * (c[1] - a[1]),
                  (b[2] - a[2]) * (c[0] - a[0]) - (b[0] - a[0]) * (c[2] - a[2]),
                  (b[0] - a[0]) * (c[1] - a[1]) - (b[1] - a[1]) * (c[0] - a[0])]
            if cr[axis] * sign < 0:
                corners = [corners[0], corners[3], corners[2], corners[1]]
            base = len(pos) // 3
            n = [0.0, 0.0, 0.0]
            n[axis] = float(sign)
            for p, t in corners:
                pos += p
                nrm += n
                uv += [float(t[0]), float(t[1])]
            idx += [base, base + 1, base + 2, base, base + 2, base + 3]
    return pos, nrm, uv, idx


def _card(z_front, size=0.4, y0=0.2, x0=0.0, facing=True):
    """A vertical quad in front of the box. facing: CCW seen from the camera (glTF +Z side)."""
    s = size / 2
    pos = [x0 - s, y0, z_front, x0 + s, y0, z_front, x0 + s, y0 + size, z_front, x0 - s, y0 + size, z_front]
    nrm = [0.0, 0.0, 1.0] * 4
    uv = [0.0, 0.0, 1.0, 0.0, 1.0, 1.0, 0.0, 1.0]
    idx = [0, 1, 2, 0, 2, 3] if facing else [0, 2, 1, 0, 3, 2]
    return pos, nrm, uv, idx


class Probe:
    """Parameters of the synthetic asset; every mutation changes some of them."""

    def __init__(self, prof):
        self.prof = prof
        self.asset_id = 'tst_probe'
        self.extra_mats = 0
        self.normal_map = False
        self.y_offset = 0.0
        self.card_facing = True
        self.extra_tris = 0
        self.color_attr = False
        self.tex_px = 16
        self.foliage_jpeg = False
        self.mat_names = ['opaque', 'foliage']
        self.foliage_mode = 'MASK'
        self.opaque_mode = None
        self.opaque_double = False
        self.emit_slot = None           # name of an extra emit slot
        self.emit_on_opaque = False
        self.emit_without_emission = False
        self.extra_mat = None
        self.nan = False
        self.no_normals = False
        self.category = 'prop_small'

    def primitives(self):
        y = self.y_offset
        bpos, bnrm, buv, bidx = _box((-0.5, 0.0 + y, -0.5), (0.5, 1.0 + y, 0.5))
        if self.extra_tris:
            # extra tiny triangles inside the box (budget violation)
            for k in range(self.extra_tris):
                base = len(bpos) // 3
                bpos += [0.0, 0.1 + y, 0.0, 0.01, 0.1 + y, 0.0, 0.0, 0.11 + y, 0.0]
                bnrm += [0.0, 0.0, 1.0] * 3
                buv += [0.0, 0.0] * 3
                bidx += [base, base + 1, base + 2]
        if self.nan:
            bpos[0] = float('nan')
        cpos, cnrm, cuv, cidx = _card(0.6, y0=0.2 + y, facing=self.card_facing)
        prims = [{'pos': bpos, 'nrm': None if self.no_normals else bnrm, 'uv': buv, 'idx': bidx, 'material': 0},
                 {'pos': cpos, 'nrm': cnrm, 'uv': cuv, 'idx': cidx, 'material': 1}]
        if self.color_attr:
            prims[0]['extra_attrs'] = {'COLOR_0': [1.0, 1.0, 1.0, 1.0] * (len(bpos) // 3)}
        nxt = 2
        if self.emit_slot:
            epos, enrm, euv, eidx = _card(0.55, size=0.1, y0=0.7 + y, x0=0.3)
            prims.append({'pos': epos, 'nrm': enrm, 'uv': euv, 'idx': eidx, 'material': nxt})
            nxt += 1
        if self.extra_mat:
            nxt += 1
        for i in range(self.extra_mats):
            epos, enrm, euv, eidx = _card(0.55, size=0.05, y0=0.2 + 0.06 * i + y, x0=-0.3)
            prims.append({'pos': epos, 'nrm': enrm, 'uv': euv, 'idx': eidx, 'material': nxt})
            nxt += 1
        return prims

    def materials(self):
        op = {'name': self.mat_names[0], 'pbrMetallicRoughness': {'baseColorTexture': {'index': 0},
                                                                   'metallicFactor': 0, 'roughnessFactor': 0.8}}
        if self.opaque_mode:
            op['alphaMode'] = self.opaque_mode
        if self.opaque_double:
            op['doubleSided'] = True
        if self.emit_on_opaque:
            op['emissiveFactor'] = [1, 0.8, 0.5]
        fo = {'name': self.mat_names[1], 'alphaMode': self.foliage_mode, 'doubleSided': True,
              'pbrMetallicRoughness': {'baseColorTexture': {'index': 1}, 'metallicFactor': 0, 'roughnessFactor': 0.7}}
        if self.foliage_mode == 'OPAQUE':
            del fo['alphaMode']
        mats = [op, fo]
        if self.emit_slot:
            em = {'name': self.emit_slot, 'pbrMetallicRoughness': {'baseColorFactor': [1, 0.8, 0.5, 1],
                                                                    'metallicFactor': 0, 'roughnessFactor': 0.3}}
            if not self.emit_without_emission:
                em['emissiveFactor'] = [1, 0.8, 0.5]
                em['extensions'] = {'KHR_materials_emissive_strength': {'emissiveStrength': 6}}
            mats.append(em)
        if self.extra_mat:
            mats.append({'name': self.extra_mat, 'pbrMetallicRoughness': {'metallicFactor': 0}})
        for i in range(self.extra_mats):
            mats.append({'name': 'opaque_x%d' % i, 'pbrMetallicRoughness': {'metallicFactor': 0}})
        if self.normal_map:
            op['normalTexture'] = {'index': 0}
        return mats

    def images(self):
        op = ('probe_atlas', 'image/jpeg', TINY_JPEG)
        if self.tex_px != 16:  # a PNG with the requested size (header is what the validator reads)
            op = ('probe_atlas', 'image/png', make_png(self.tex_px, self.tex_px, alpha=False))
        leaf = ('probe_leaf', 'image/png', make_png(16, 16, alpha=True))
        if self.foliage_jpeg:
            leaf = ('probe_leaf', 'image/jpeg', TINY_JPEG)
        return [op, leaf]

    def build(self):
        data = glbmod.write_glb(self.asset_id, self.primitives(), self.materials(), self.images())
        g = glbmod.read_glb(data)
        js = g.json
        if self.emit_slot and not self.emit_without_emission:
            js.setdefault('extensionsUsed', []).append('KHR_materials_emissive_strength')
            data = glbmod.pack_glb(js, g.bin)
        return data


def sidecar_for(data, probe, set_name='tst'):
    from .sidecar import analyse
    g = glbmod.read_glb(data)
    a = analyse(g)
    return {'format': vocab.SIDECAR_FORMAT, 'profile': probe.prof.name, 'assetId': probe.asset_id, 'set': set_name,
            'category': probe.category,
            'tags': ['selftest'], 'default_layer': 'play', 'sway': 'none', 'file': probe.asset_id + '.glb',
            'fileBytes': len(data),
            'bounds': {'min': [round(v, 4) for v in a['min']], 'max': [round(v, 4) for v in a['max']],
                       'space': 'S', 'units': 'm'},
            'origin': 'ground', 'front': [0, 0, -1], 'triangles': a['triangles'], 'budget': probe.prof.budgets[probe.category],
            'materials': a['materials'],
            'textures': [{'name': t['name'], 'mime': t['mime'], 'size': t['size'], 'bytes': t['bytes']} for t in a['textures']],
            'sockets': {'light': {'pos': [0.3, 0.75, -0.55], 'color': '#ffc070', 'cd': 20, 'radius': 8}},
            'preview': '', 'generator': 'selftest', 'source_hash': '0' * 40, 'kit_version': 'selftest'}


def _json_edit(data, fn):
    g = glbmod.read_glb(data)
    js = copy.deepcopy(g.json)
    fn(js)
    return glbmod.pack_glb(js, g.bin)


# --- the mutations: (label, expected rule, how) -----------------------------------------------
# 'how' takes a fresh Probe and returns (probe, glb_edit or None, sidecar_edit or None, options)

def _p(**kw):
    def how(p):
        for k, v in kw.items():
            setattr(p, k, v)
        return None, None, {}
    return how


def _edit(fn, after_sidecar=True):
    def how(p):
        return fn, None, {'after_sidecar': after_sidecar}
    return how


def _sc(fn):
    def how(p):
        return None, fn, {}
    return how


def _extra_node(js):
    js['nodes'].append({'name': 'extra', 'mesh': 0})


def _child(js):
    js['nodes'].append({'name': 'kid'})
    js['nodes'][0]['children'] = [1]


def _translate(js):
    js['nodes'][0]['translation'] = [0.0, 0.5, 0.0]


def _scale(js):
    js['nodes'][0]['scale'] = [2.0, 2.0, 2.0]


def _anim(js):
    js['animations'] = [{'name': 'wiggle', 'channels': [], 'samplers': []}]


def _camera(js):
    js['cameras'] = [{'type': 'perspective', 'perspective': {'yfov': 0.5, 'znear': 0.1}}]


def _skin(js):
    js['skins'] = [{'joints': [0]}]


def _light(js):
    js.setdefault('extensionsUsed', []).append('KHR_lights_punctual')
    js['extensions'] = {'KHR_lights_punctual': {'lights': [{'type': 'point'}]}}


def _draco(js):
    js.setdefault('extensionsUsed', []).append('KHR_draco_mesh_compression')


def _required(js):
    js['extensionsRequired'] = ['KHR_materials_emissive_strength']
    js.setdefault('extensionsUsed', []).append('KHR_materials_emissive_strength')


def _specular(js):
    js.setdefault('extensionsUsed', []).append('KHR_materials_specular')
    js['materials'][0]['extensions'] = {'KHR_materials_specular': {'specularFactor': 0.3}}


def _node_name(js):
    js['nodes'][0]['name'] = 'tst_other'


def _mesh_name(js):
    js['meshes'][0]['name'] = 'Cube.001'


def _uri_image(js):
    im = js['images'][0]
    del im['bufferView']
    im['uri'] = 'atlas.jpg'


def _no_material(js):
    del js['meshes'][0]['primitives'][1]['material']


def _points(js):
    js['meshes'][0]['primitives'][0]['mode'] = 0


def _mr_texture_only_warn(js):
    js['materials'][0]['pbrMetallicRoughness']['metallicRoughnessTexture'] = {'index': 0}


def _sc_bounds(sc):
    sc['bounds']['max'][1] += 0.005


def _sc_tris(sc):
    sc['triangles'] += 2


def _sc_mats(sc):
    sc['materials'] = ['opaque']


def _sc_light(sc):
    del sc['sockets']['light']['cd']


def _sc_socket_far(sc):
    sc['sockets']['light']['pos'] = [9.0, 0.5, 0.0]


def _sc_socket_name(sc):
    sc['sockets']['lamp'] = {'pos': [0, 1, 0]}


def _sc_front(sc):
    sc['front'] = [0, 0, 1]


def _sc_category(sc):
    sc['category'] = 'gizmo'


def _sc_layer(sc):
    sc['default_layer'] = 'near'


def _sc_sway(sc):
    sc['sway'] = 'wobble'


def _sc_id(sc):
    sc['assetId'] = 'tst_other'


def _sc_bytes(sc):
    sc['fileBytes'] += 1


def _sc_tiny_budget(sc):
    sc['budget'] = 10


MUTATIONS = [
    ('extra node', 'V02', _edit(_extra_node)),
    ('child hierarchy', 'V02', _edit(_child)),
    ('non-identity translation', 'V03', _edit(_translate)),
    ('non-identity scale', 'V03', _edit(_scale)),
    ('vertex colours', 'V06', _p(color_attr=True)),
    ('missing normals', 'V06', _p(no_normals=True)),
    ('point primitive', 'V06', _edit(_points)),
    ('wrong material name', 'V08', _p(mat_names=['stone', 'foliage'])),
    ('duplicate material name', 'V08', _p(mat_names=['opaque', 'opaque'], foliage_mode='OPAQUE')),
    ('one material too many', 'V08', lambda p: _p(extra_mats=p.prof.max_slots - 1)(p)),
    ('primitive without material', 'V08', _edit(_no_material)),
    ('foliage not MASK', 'V09', _p(foliage_mode='OPAQUE')),
    ('foliage BLEND', 'V09', _p(foliage_mode='BLEND')),
    ('opaque with MASK', 'V09', _p(opaque_mode='MASK')),
    ('opaque double-sided', 'V09', _p(opaque_double=True)),
    ('emit slot without emission', 'V10', _p(emit_slot='emit_lamp', emit_without_emission=True)),
    ('emission on an opaque slot', 'V10', _p(emit_on_opaque=True)),
    ('oversize texture (2 x max)', 'V11', lambda p: _p(tex_px=2 * p.prof.tex_max_px)(p)),
    ('JPEG on foliage', 'V11', _p(foliage_jpeg=True)),
    ('external image uri', 'V11', _edit(_uri_image)),
    ('animation present', 'V05', _edit(_anim)),
    ('camera present', 'V05', _edit(_camera)),
    ('skin present', 'V05', _edit(_skin)),
    ('light present', 'V05', _edit(_light)),
    ('Draco extension', 'V07', _edit(_draco)),
    ('extensionsRequired', 'V07', _edit(_required)),
    ('KHR_materials_specular', 'V07', _edit(_specular)),
    ('node name mismatch', 'V04', _edit(_node_name)),
    ('mesh name mismatch', 'V04', _edit(_mesh_name)),
    ('file name not an id', 'V04', lambda p: (None, None, {'file_id': 'Tst-Probe'})),
    ('missing sidecar', 'V13', lambda p: (None, None, {'no_sidecar': True})),
    ('sidecar assetId mismatch', 'V13', _sc(_sc_id)),
    ('sidecar triangle count wrong', 'V13', _sc(_sc_tris)),
    ('sidecar materials wrong', 'V13', _sc(_sc_mats)),
    ('sidecar fileBytes wrong', 'V13', _sc(_sc_bytes)),
    ('wrong bounds (5 mm)', 'V14', _sc(_sc_bounds)),
    ('over category budget', 'V12', lambda p: _p(category='tuft', extra_tris=p.prof.budgets['tuft'] + 10)(p)),
    ('over asset budget', 'V12', _sc(_sc_tiny_budget)),
    ('floating above ground', 'V15', _p(y_offset=0.3)),
    ('sunk below ground', 'V15', _p(y_offset=-0.4)),
    ('light socket without cd', 'V16', _sc(_sc_light)),
    ('socket far away', 'V16', _sc(_sc_socket_far)),
    ('bad socket name', 'V16', _sc(_sc_socket_name)),
    ('too big without reason', 'V17', lambda p: (None, None, {'pad_bytes': p.prof.size_guide_bytes + 20 * 1024})),
    ('over the hard size cap', 'V17', lambda p: (None, None, {'pad_bytes': p.prof.size_hard_bytes + 20 * 1024,
                                                             'size_reason': 'selftest'})),
    ('texture kind the profile forbids', 'V11', lambda p: _p(normal_map=True)(p), ('storybook',)),
    ('unknown profile name', 'V19', _sc(lambda sc: sc.update(profile='glossy'))),
    ('front declared backwards', 'V18', _sc(_sc_front)),
    ('cards wound away from camera', 'V18', _p(card_facing=False)),
    ('unknown category', 'V19', _sc(_sc_category)),
    ('bad layer name', 'V19', _sc(_sc_layer)),
    ('bad sway', 'V19', _sc(_sc_sway)),
    ('NaN position', 'V20', _p(nan=True)),
]


def _materialise(tmp, label, how, prof):
    p = Probe(prof)
    glb_edit, sc_edit, opts = how(p)
    data = p.build()
    if glb_edit is not None:
        data = _json_edit(data, glb_edit)
    if opts.get('pad_bytes'):
        g = glbmod.read_glb(data)
        js, b = glbmod.rebuild_bin(g)
        b += b'\x00' * opts['pad_bytes']
        js['buffers'][0]['byteLength'] = len(b)
        data = glbmod.pack_glb(js, b)
    file_id = opts.get('file_id', p.asset_id)
    d = os.path.join(tmp, label.replace(' ', '_').replace('(', '').replace(')', ''), 'tst')
    os.makedirs(d, exist_ok=True)
    path = os.path.join(d, file_id + '.glb')
    with open(path, 'wb') as f:
        f.write(data)
    if not opts.get('no_sidecar'):
        sc = sidecar_for(data, p)
        if opts.get('size_reason'):
            sc['size_reason'] = opts['size_reason']
        if sc_edit is not None:
            sc_edit(sc)
        with open(os.path.join(d, file_id + '.asset.json'), 'w') as f:
            json.dump(sc, f, indent=2)
    return path


def run_selftest(verbose=False, out=sys.stdout, profiles=None):
    total = caught_all = 0
    clean = True
    for pname in (profiles or profmod.names()):
        prof = profmod.get(pname)
        tmp = tempfile.mkdtemp(prefix='cozykit-selftest-')
        try:
            base = _materialise(tmp, 'base', lambda p: (None, None, {}), prof)
            rb = check_file(base)
            base_ok = rb.ok and not rb.warnings and rb.profile == pname
            clean &= base_ok
            out.write('selftest [%s]: base asset %s (%d errors, %d warnings)\n'
                      % (pname, 'clean' if base_ok else 'NOT CLEAN', len(rb.errors), len(rb.warnings)))
            if not base_ok:
                for c, m in rb.errors + rb.warnings:
                    out.write('   %s %s\n' % (c, m))
            n = caught = 0
            for entry in MUTATIONS:
                label, code, how = entry[:3]
                if len(entry) > 3 and pname not in entry[3]:
                    continue
                n += 1
                path = _materialise(tmp, label, how, prof)
                r = check_file(path)
                hit = code in r.codes()
                caught += hit
                if verbose or not hit:
                    out.write('  %-34s expect %s  %s  %s\n' % (label, code, 'caught' if hit else 'MISSED', r.codes()))
            out.write('selftest [%s]: %d / %d violations caught\n' % (pname, caught, n))
            total += n
            caught_all += caught
        finally:
            shutil.rmtree(tmp, ignore_errors=True)
    out.write('selftest: %d / %d violations caught\n' % (caught_all, total))
    return 0 if (caught_all == total and clean) else 1


if __name__ == '__main__':
    sys.exit(run_selftest('-v' in sys.argv))
