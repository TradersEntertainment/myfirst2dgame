"""Minimal OpenEXR reader (scanline, single- or multi-part; NONE / ZIPS / ZIP; HALF / FLOAT / UINT).

Blender writes the per-layer passes as one multilayer (multi-part) EXR; the venv has no OpenEXR
binding, so this small reader returns {channel name: HxW float32}. It only parses bytes.
"""
import struct
import zlib

import numpy as np

_DT = {0: np.uint32, 1: np.float16, 2: np.float32}
_SZ = {0: 4, 1: 2, 2: 4}
_LINES = {0: 1, 2: 1, 3: 16}          # NONE, ZIPS, ZIP


def _cstr(b, i):
    j = b.index(b'\0', i)
    return b[i:j].decode('latin-1'), j + 1


def _header(b, i):
    hdr = {}
    while b[i] != 0:
        name, i = _cstr(b, i)
        typ, i = _cstr(b, i)
        size = struct.unpack_from('<i', b, i)[0]
        i += 4
        hdr[name] = (typ, b[i:i + size])
        i += size
    return hdr, i + 1


def _part_info(hdr):
    chans = []
    cb = hdr['channels'][1]
    k = 0
    while cb[k] != 0:
        nm, k = _cstr(cb, k)
        pt = struct.unpack_from('<i', cb, k)[0]
        k += 16
        chans.append((nm, pt))
    comp = hdr['compression'][1][0]
    if comp not in _LINES:
        raise ValueError('EXR compression %d not supported (use NONE, ZIPS or ZIP)' % comp)
    x0, y0, x1, y1 = struct.unpack('<iiii', hdr['dataWindow'][1])
    return dict(chans=chans, comp=comp, x0=x0, y0=y0, x1=x1, y1=y1, w=x1 - x0 + 1, h=y1 - y0 + 1)


def _unzip(data):
    raw = np.frombuffer(zlib.decompress(data), np.uint8)
    t = (np.cumsum(np.concatenate([[int(raw[0])], raw[1:].astype(np.int64) - 128])) % 256).astype(np.uint8)
    half = (len(t) + 1) // 2
    d = np.empty_like(t)
    d[0::2] = t[:half]
    d[1::2] = t[half:]
    return d.tobytes()


def read(path):
    b = open(path, 'rb').read()
    if struct.unpack_from('<I', b, 0)[0] != 20000630:
        raise ValueError('not an EXR: %s' % path)
    flags = struct.unpack_from('<I', b, 4)[0]
    if flags & 0x200:
        raise ValueError('tiled EXR not supported')
    multi = bool(flags & 0x1000)
    i = 8
    parts = []
    while True:
        hdr, i = _header(b, i)
        parts.append(_part_info(hdr))
        if not multi:
            break
        if b[i] == 0:
            i += 1
            break
    for p in parts:
        n = (p['h'] + _LINES[p['comp']] - 1) // _LINES[p['comp']]
        p['offs'] = struct.unpack_from('<%dQ' % n, b, i)
        i += 8 * n
    out = {}
    for pi, p in enumerate(parts):
        w = p['w']
        res = {nm: np.zeros((p['h'], w), np.float32) for nm, _ in p['chans']}
        lpb = _LINES[p['comp']]
        linebytes = sum(_SZ[pt] for _, pt in p['chans']) * w
        for off in p['offs']:
            if multi:
                off += 4
            y, size = struct.unpack_from('<ii', b, off)
            data = b[off + 8: off + 8 + size]
            nl = min(lpb, p['y1'] - y + 1)
            if p['comp'] in (2, 3) and size < linebytes * nl:
                data = _unzip(data)
            q = 0
            for r in range(nl):
                row = y + r - p['y0']
                for nm, pt in p['chans']:
                    res[nm][row] = np.frombuffer(data, _DT[pt], w, q).astype(np.float32)
                    q += _SZ[pt] * w
        out.update(res)
    return out
