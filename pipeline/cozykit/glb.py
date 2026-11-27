"""Pure-Python GLB reader / writer (stdlib only: no bpy, no numpy).

Used by the validator (fast, runs anywhere), by the export normaliser and by the mutation
self-test, which manufactures broken files with `write_glb`.
"""
import array
import json
import struct
import sys

MAGIC = 0x46546C67      # b'glTF'
CHUNK_JSON = 0x4E4F534A
CHUNK_BIN = 0x004E4942

_COMP = {5120: ('b', 1), 5121: ('B', 1), 5122: ('h', 2), 5123: ('H', 2), 5125: ('I', 4), 5126: ('f', 4)}
_NCOMP = {'SCALAR': 1, 'VEC2': 2, 'VEC3': 3, 'VEC4': 4, 'MAT2': 4, 'MAT3': 9, 'MAT4': 16}


class GlbError(Exception):
    pass


class Glb:
    """A parsed GLB: .json (dict), .bin (bytes), .size (file bytes)."""

    def __init__(self, js, bin_chunk, size=0):
        self.json = js
        self.bin = bin_chunk or b''
        self.size = size

    # -- buffer access ----------------------------------------------------------------------
    def view_bytes(self, view_index):
        bv = self.json['bufferViews'][view_index]
        if bv.get('buffer', 0) != 0:
            raise GlbError('bufferView %d does not use the GLB BIN buffer' % view_index)
        off = bv.get('byteOffset', 0)
        n = bv['byteLength']
        if off < 0 or n < 0 or off + n > len(self.bin):
            raise GlbError('bufferView %d out of range of the BIN chunk' % view_index)
        return self.bin[off:off + n]

    def accessor(self, index):
        """Return the accessor's data as a flat list of numbers and its component count."""
        acc = self.json['accessors'][index]
        if 'sparse' in acc:
            raise GlbError('sparse accessors are not allowed')
        code, size = _COMP[acc['componentType']]
        ncomp = _NCOMP[acc['type']]
        count = acc['count']
        if 'bufferView' not in acc:
            return [0] * (count * ncomp), ncomp
        bv = self.json['bufferViews'][acc['bufferView']]
        raw = self.view_bytes(acc['bufferView'])
        start = acc.get('byteOffset', 0)
        stride = bv.get('byteStride') or size * ncomp
        if stride == size * ncomp:
            need = start + count * stride
            if need > len(raw):
                raise GlbError('accessor %d runs past its bufferView' % index)
            arr = array.array(code)
            arr.frombytes(raw[start:start + count * stride])
            if sys.byteorder == 'big':
                arr.byteswap()
            return arr.tolist(), ncomp
        out = []
        fmt = '<' + code * ncomp
        for i in range(count):
            o = start + i * stride
            out.extend(struct.unpack_from(fmt, raw, o))
        return out, ncomp

    def image_bytes(self, image_index):
        im = self.json['images'][image_index]
        if 'bufferView' not in im:
            raise GlbError('image %d is not embedded (uri images are not allowed)' % image_index)
        return self.view_bytes(im['bufferView'])


def read_glb(path_or_bytes):
    if isinstance(path_or_bytes, (bytes, bytearray)):
        data = path_or_bytes
    else:
        with open(path_or_bytes, 'rb') as f:
            data = f.read()
    if len(data) < 20:
        raise GlbError('file too short for a GLB header')
    magic, version, length = struct.unpack_from('<III', data, 0)
    if magic != MAGIC:
        raise GlbError('not a GLB file (bad magic)')
    if version != 2:
        raise GlbError('GLB version %d, expected 2' % version)
    if length != len(data):
        raise GlbError('header length %d != file size %d' % (length, len(data)))
    off = 12
    js = None
    bin_chunk = None
    idx = 0
    while off < len(data):
        if off + 8 > len(data):
            raise GlbError('truncated chunk header')
        clen, ctype = struct.unpack_from('<II', data, off)
        body = data[off + 8:off + 8 + clen]
        if len(body) != clen:
            raise GlbError('truncated chunk')
        if idx == 0:
            if ctype != CHUNK_JSON:
                raise GlbError('first chunk is not JSON')
            try:
                js = json.loads(body.decode('utf-8'))
            except ValueError as e:
                raise GlbError('JSON chunk does not parse: %s' % e)
        elif idx == 1 and ctype == CHUNK_BIN:
            bin_chunk = bytes(body)
        else:
            raise GlbError('unexpected extra chunk %d (type 0x%08x)' % (idx, ctype))
        off += 8 + clen
        idx += 1
    if js is None:
        raise GlbError('no JSON chunk')
    return Glb(js, bin_chunk, len(data))


def pack_glb(js, bin_chunk, compact=True):
    """Serialise JSON + BIN into GLB bytes (4-byte aligned chunks, JSON padded with spaces)."""
    if compact:
        jb = json.dumps(js, separators=(',', ':'), ensure_ascii=True).encode('utf-8')
    else:
        jb = json.dumps(js).encode('utf-8')
    jb += b' ' * ((4 - len(jb) % 4) % 4)
    out = [struct.pack('<II', len(jb), CHUNK_JSON), jb]
    if bin_chunk:
        bb = bytes(bin_chunk) + b'\x00' * ((4 - len(bin_chunk) % 4) % 4)
        out += [struct.pack('<II', len(bb), CHUNK_BIN), bb]
    body = b''.join(out)
    return struct.pack('<III', MAGIC, 2, 12 + len(body)) + body


def rebuild_bin(glb, replace_views=None):
    """Re-pack every bufferView into a fresh BIN (4-byte aligned), optionally replacing the bytes
    of some views ({view_index: bytes}). Returns (json, bin). Used to swap image bytes."""
    replace_views = replace_views or {}
    js = json.loads(json.dumps(glb.json))
    out = bytearray()
    for i, bv in enumerate(js.get('bufferViews', [])):
        raw = replace_views.get(i)
        if raw is None:
            raw = glb.view_bytes(i)
        out += b'\x00' * ((4 - len(out) % 4) % 4)
        bv['byteOffset'] = len(out)
        bv['byteLength'] = len(raw)
        out += raw
    if js.get('buffers'):
        js['buffers'][0]['byteLength'] = len(out)
    return js, bytes(out)


# ---------------------------------------------------------------------------------------------
# image headers
# ---------------------------------------------------------------------------------------------

def image_info(raw):
    """(format, width, height, extra) from PNG / JPEG bytes without decoding. extra: PNG colour type."""
    if raw[:8] == b'\x89PNG\r\n\x1a\n':
        w, h = struct.unpack_from('>II', raw, 16)
        return 'png', w, h, {'color_type': raw[25], 'bit_depth': raw[24]}
    if raw[:2] == b'\xff\xd8':
        i = 2
        n = len(raw)
        while i + 4 <= n:
            if raw[i] != 0xFF:
                i += 1
                continue
            marker = raw[i + 1]
            if marker in (0xD8, 0x01) or 0xD0 <= marker <= 0xD7:
                i += 2
                continue
            seg = struct.unpack_from('>H', raw, i + 2)[0]
            if marker in (0xC0, 0xC1, 0xC2, 0xC3, 0xC5, 0xC6, 0xC7, 0xC9, 0xCA, 0xCB, 0xCD, 0xCE, 0xCF):
                h, w = struct.unpack_from('>HH', raw, i + 5)
                return 'jpeg', w, h, {'progressive': marker == 0xC2}
            i += 2 + seg
        return 'jpeg', 0, 0, {}
    return 'unknown', 0, 0, {}


# ---------------------------------------------------------------------------------------------
# a tiny writer for synthetic files (self-test, unit tests)
# ---------------------------------------------------------------------------------------------

def _f32(values):
    a = array.array('f', values)
    if sys.byteorder == 'big':
        a.byteswap()
    return a.tobytes()


def _u32(values):
    a = array.array('I', values)
    if sys.byteorder == 'big':
        a.byteswap()
    return a.tobytes()


def write_glb(name, primitives, materials, images=(), generator='cozykit synthetic'):
    """Build a GLB from plain lists.

    primitives: [{'pos': [x,y,z,...], 'nrm': [...], 'uv': [...], 'idx': [...], 'material': i}]
                positions in glTF space (+Y up, -Z = S +Z).
    materials:  list of glTF material dicts (used verbatim).
    images:     list of (name, mime, bytes); textures are 1:1 with images, sampler 0.
    """
    views = []
    accessors = []
    blob = bytearray()

    def add_view(raw, target=None):
        blob.extend(b'\x00' * ((4 - len(blob) % 4) % 4))
        v = {'buffer': 0, 'byteOffset': len(blob), 'byteLength': len(raw)}
        if target:
            v['target'] = target
        views.append(v)
        blob.extend(raw)
        return len(views) - 1

    prims = []
    for p in primitives:
        attrs = {}
        pos = p['pos']
        n = len(pos) // 3
        mn = [min(pos[i::3]) for i in range(3)]
        mx = [max(pos[i::3]) for i in range(3)]
        accessors.append({'bufferView': add_view(_f32(pos), 34962), 'componentType': 5126, 'count': n,
                          'type': 'VEC3', 'min': mn, 'max': mx})
        attrs['POSITION'] = len(accessors) - 1
        if p.get('nrm') is not None:
            accessors.append({'bufferView': add_view(_f32(p['nrm']), 34962), 'componentType': 5126, 'count': n,
                              'type': 'VEC3'})
            attrs['NORMAL'] = len(accessors) - 1
        if p.get('uv') is not None:
            accessors.append({'bufferView': add_view(_f32(p['uv']), 34962), 'componentType': 5126, 'count': n,
                              'type': 'VEC2'})
            attrs['TEXCOORD_0'] = len(accessors) - 1
        for extra_name, extra in (p.get('extra_attrs') or {}).items():
            comps = 4 if extra_name.startswith('COLOR') else 3
            accessors.append({'bufferView': add_view(_f32(extra), 34962), 'componentType': 5126,
                              'count': n, 'type': 'VEC%d' % comps})
            attrs[extra_name] = len(accessors) - 1
        accessors.append({'bufferView': add_view(_u32(p['idx']), 34963), 'componentType': 5125,
                          'count': len(p['idx']), 'type': 'SCALAR'})
        prim = {'attributes': attrs, 'indices': len(accessors) - 1}
        if p.get('material') is not None:
            prim['material'] = p['material']
        if p.get('mode') is not None:
            prim['mode'] = p['mode']
        prims.append(prim)
    js = {'asset': {'generator': generator, 'version': '2.0'}, 'scene': 0,
          'scenes': [{'name': 'Scene', 'nodes': [0]}],
          'nodes': [{'mesh': 0, 'name': name}],
          'materials': materials,
          'meshes': [{'name': name, 'primitives': prims}]}
    if images:
        js['textures'] = []
        js['images'] = []
        js['samplers'] = [{'magFilter': 9729, 'minFilter': 9987}]
        for i, (iname, mime, raw) in enumerate(images):
            js['images'].append({'bufferView': add_view(bytes(raw)), 'mimeType': mime, 'name': iname})
            js['textures'].append({'sampler': 0, 'source': i})
    js['accessors'] = accessors
    js['bufferViews'] = views
    js['buffers'] = [{'byteLength': len(blob)}]
    return pack_glb(js, bytes(blob))
