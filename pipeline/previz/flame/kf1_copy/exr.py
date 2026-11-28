"""Minimal reader for the uncompressed (compression NONE), scanline, multi-part-free OpenEXR files
that build_kf1.py writes (Blender OPEN_EXR_MULTILAYER, 32-bit float or 16-bit half, no compression).
No OpenEXR module exists in the venv; this is all measure.py / post.py need.

    chans = read_exr(path)      -> {channel name: float32 array (h, w)}
"""
import struct

import numpy as np


def _attr(buf, o):
    def cstr(o):
        e = buf.index(b'\0', o)
        return buf[o:e].decode('latin-1'), e + 1
    name, o = cstr(o)
    if not name:
        return None, None, None, o
    typ, o = cstr(o)
    size = struct.unpack_from('<i', buf, o)[0]
    o += 4
    return name, typ, buf[o:o + size], o + size


def _channels(chl):
    chans = []
    p = 0
    while chl[p] != 0:
        e = chl.index(b'\0', p)
        nm = chl[p:e].decode('latin-1')
        ptype = struct.unpack_from('<i', chl, e + 1)[0]
        chans.append((nm, ptype))
        p = e + 1 + 16
    return chans


def _headers(buf, multi):
    o = 8
    parts = []
    while True:
        hdr = {}
        while True:
            name, typ, val, o = _attr(buf, o)
            if name is None:
                break
            hdr[name] = (typ, val)
        if not hdr:
            break
        parts.append(hdr)
        if not multi:
            break
    return parts, o


def read_exr(path):
    """{channel: (h, w) float32}. Multi-part files (Blender 5 multilayer) are flattened with the
    part name as prefix: 'ViewLayer.Combined.R', 'ViewLayer.Depth.Z', ..."""
    with open(path, 'rb') as f:
        buf = f.read()
    magic, ver = struct.unpack_from('<iI', buf, 0)
    if magic != 20000630:
        raise ValueError('%s: not an EXR' % path)
    if ver & 0x200:
        raise ValueError('%s: tiled EXR not supported' % path)
    multi = bool(ver & 0x1000)
    parts, o = _headers(buf, multi)
    nbytes = {0: 4, 1: 2, 2: 4}
    dtypes = {0: np.uint32, 1: np.float16, 2: np.float32}
    out = {}
    infos = []
    for hdr in parts:
        if hdr['compression'][1][0] != 0:
            raise ValueError('%s: compressed EXR (write compression NONE)' % path)
        x0, y0, x1, y1 = struct.unpack('<iiii', hdr['dataWindow'][1])
        w, h = x1 - x0 + 1, y1 - y0 + 1
        n = struct.unpack('<i', hdr['chunkCount'][1])[0] if 'chunkCount' in hdr else h
        pname = hdr['name'][1].rstrip(b'\0').decode('latin-1') if 'name' in hdr else ''
        chans = _channels(hdr['channels'][1])
        infos.append((pname, chans, w, h, y0, n))
    tables = []
    for (pname, chans, w, h, y0, n) in infos:
        tables.append(struct.unpack_from('<%dQ' % n, buf, o))
        o += 8 * n
    for pi, (pname, chans, w, h, y0, n) in enumerate(infos):
        arrs = {nm: np.zeros((h, w), np.float32) for nm, _ in chans}
        for q in tables[pi]:
            if multi:
                q += 4
            yy, size = struct.unpack_from('<ii', buf, q)
            q += 8
            row = yy - y0
            lines = max(1, size // max(1, sum(nbytes[pt] * w for _, pt in chans)))
            for li in range(lines):
                for nm, pt in chans:
                    k = nbytes[pt] * w
                    if row + li < h:
                        arrs[nm][row + li] = np.frombuffer(buf, dtypes[pt], w, q).astype(np.float32)
                    q += k
        for nm, a in arrs.items():
            out[(pname + '.' + nm) if pname else nm] = a
    return out
