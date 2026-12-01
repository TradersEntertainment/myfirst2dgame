"""A small numpy rasteriser for diagnostic pictures that must also be drawn where Pillow is missing (Blender's own
Python on the owner's PC has numpy and bpy, not Pillow): flat-shaded triangles with a depth buffer, lines, dots, and
text in a 5 x 7 bitmap font drawn for this module. Deterministic (the same calls give the same pixels).

    c = Canvas(1024, 768, (26, 24, 31))
    c.triangles(xy (m, 3, 2) pixels, depth (m,) larger = farther, colours (m, 3) 0..255)
    c.line(x0, y0, x1, y1, (250, 244, 230), width=2, dash=0)
    c.dot(x, y, r, fill, ring=None)
    c.text(x, y, 'WING_L 1234', (236, 226, 208), scale=2)
    c.save('picture.jpg')      # JPEG through Pillow, else through bpy; PNG (stdlib zlib) when neither is there

Used by cozykit/parts.py (the fit picture and the exploded preview of a creature cut into its moving parts).
"""
import os
import struct
import zlib

import numpy as np

# 5 x 7 glyphs, rows top to bottom ('#' ink). Lower case is drawn as upper case; anything else as '?'.
_FONT_ROWS = {
    'A': ('.###.', '#...#', '#...#', '#####', '#...#', '#...#', '#...#'),
    'B': ('####.', '#...#', '#...#', '####.', '#...#', '#...#', '####.'),
    'C': ('.###.', '#...#', '#....', '#....', '#....', '#...#', '.###.'),
    'D': ('####.', '#...#', '#...#', '#...#', '#...#', '#...#', '####.'),
    'E': ('#####', '#....', '#....', '####.', '#....', '#....', '#####'),
    'F': ('#####', '#....', '#....', '####.', '#....', '#....', '#....'),
    'G': ('.###.', '#...#', '#....', '#.###', '#...#', '#...#', '.####'),
    'H': ('#...#', '#...#', '#...#', '#####', '#...#', '#...#', '#...#'),
    'I': ('.###.', '..#..', '..#..', '..#..', '..#..', '..#..', '.###.'),
    'J': ('..###', '...#.', '...#.', '...#.', '...#.', '#..#.', '.##..'),
    'K': ('#...#', '#..#.', '#.#..', '##...', '#.#..', '#..#.', '#...#'),
    'L': ('#....', '#....', '#....', '#....', '#....', '#....', '#####'),
    'M': ('#...#', '##.##', '#.#.#', '#.#.#', '#...#', '#...#', '#...#'),
    'N': ('#...#', '#...#', '##..#', '#.#.#', '#..##', '#...#', '#...#'),
    'O': ('.###.', '#...#', '#...#', '#...#', '#...#', '#...#', '.###.'),
    'P': ('####.', '#...#', '#...#', '####.', '#....', '#....', '#....'),
    'Q': ('.###.', '#...#', '#...#', '#...#', '#.#.#', '#..#.', '.##.#'),
    'R': ('####.', '#...#', '#...#', '####.', '#.#..', '#..#.', '#...#'),
    'S': ('.####', '#....', '#....', '.###.', '....#', '....#', '####.'),
    'T': ('#####', '..#..', '..#..', '..#..', '..#..', '..#..', '..#..'),
    'U': ('#...#', '#...#', '#...#', '#...#', '#...#', '#...#', '.###.'),
    'V': ('#...#', '#...#', '#...#', '#...#', '#...#', '.#.#.', '..#..'),
    'W': ('#...#', '#...#', '#...#', '#.#.#', '#.#.#', '#.#.#', '.#.#.'),
    'X': ('#...#', '#...#', '.#.#.', '..#..', '.#.#.', '#...#', '#...#'),
    'Y': ('#...#', '#...#', '.#.#.', '..#..', '..#..', '..#..', '..#..'),
    'Z': ('#####', '....#', '...#.', '..#..', '.#...', '#....', '#####'),
    '0': ('.###.', '#...#', '#..##', '#.#.#', '##..#', '#...#', '.###.'),
    '1': ('..#..', '.##..', '..#..', '..#..', '..#..', '..#..', '.###.'),
    '2': ('.###.', '#...#', '....#', '...#.', '..#..', '.#...', '#####'),
    '3': ('#####', '...#.', '..#..', '...#.', '....#', '#...#', '.###.'),
    '4': ('...#.', '..##.', '.#.#.', '#..#.', '#####', '...#.', '...#.'),
    '5': ('#####', '#....', '####.', '....#', '....#', '#...#', '.###.'),
    '6': ('..##.', '.#...', '#....', '####.', '#...#', '#...#', '.###.'),
    '7': ('#####', '....#', '...#.', '..#..', '.#...', '.#...', '.#...'),
    '8': ('.###.', '#...#', '#...#', '.###.', '#...#', '#...#', '.###.'),
    '9': ('.###.', '#...#', '#...#', '.####', '....#', '...#.', '.##..'),
    ' ': ('.....', '.....', '.....', '.....', '.....', '.....', '.....'),
    '.': ('.....', '.....', '.....', '.....', '.....', '.##..', '.##..'),
    ',': ('.....', '.....', '.....', '.....', '.##..', '..#..', '.#...'),
    ':': ('.....', '.##..', '.##..', '.....', '.##..', '.##..', '.....'),
    ';': ('.....', '.##..', '.##..', '.....', '.##..', '..#..', '.#...'),
    '-': ('.....', '.....', '.....', '#####', '.....', '.....', '.....'),
    '+': ('.....', '..#..', '..#..', '#####', '..#..', '..#..', '.....'),
    '_': ('.....', '.....', '.....', '.....', '.....', '.....', '#####'),
    '=': ('.....', '.....', '#####', '.....', '#####', '.....', '.....'),
    '/': ('.....', '....#', '...#.', '..#..', '.#...', '#....', '.....'),
    '(': ('...#.', '..#..', '.#...', '.#...', '.#...', '..#..', '...#.'),
    ')': ('.#...', '..#..', '...#.', '...#.', '...#.', '..#..', '.#...'),
    '[': ('.###.', '.#...', '.#...', '.#...', '.#...', '.#...', '.###.'),
    ']': ('.###.', '...#.', '...#.', '...#.', '...#.', '...#.', '.###.'),
    '%': ('##...', '##..#', '...#.', '..#..', '.#...', '#..##', '...##'),
    '#': ('.#.#.', '.#.#.', '#####', '.#.#.', '#####', '.#.#.', '.#.#.'),
    "'": ('..#..', '..#..', '.#...', '.....', '.....', '.....', '.....'),
    '"': ('.#.#.', '.#.#.', '.#.#.', '.....', '.....', '.....', '.....'),
    '<': ('...#.', '..#..', '.#...', '#....', '.#...', '..#..', '...#.'),
    '>': ('.#...', '..#..', '...#.', '....#', '...#.', '..#..', '.#...'),
    '*': ('.....', '..#..', '#.#.#', '.###.', '#.#.#', '..#..', '.....'),
    '?': ('.###.', '#...#', '....#', '...#.', '..#..', '.....', '..#..'),
    '!': ('..#..', '..#..', '..#..', '..#..', '..#..', '.....', '..#..'),
    '|': ('..#..', '..#..', '..#..', '..#..', '..#..', '..#..', '..#..'),
}
FONT = {k: np.array([[c == '#' for c in row] for row in rows], bool) for k, rows in _FONT_ROWS.items()}
GLYPH_W, GLYPH_H, ADVANCE = 5, 7, 6


def text_size(s, scale=2):
    return len(s) * ADVANCE * scale - scale, GLYPH_H * scale


class Canvas:
    def __init__(self, w, h, bg=(0, 0, 0)):
        self.w, self.h = int(w), int(h)
        self.px = np.empty((self.h, self.w, 3), np.float64)
        self.px[:] = np.asarray(bg, np.float64)
        self.z = np.full((self.h, self.w), np.inf)

    # -- solids ---------------------------------------------------------------------------------------------------
    def rect(self, x0, y0, x1, y1, fill):
        x0, x1 = max(0, int(round(x0))), min(self.w, int(round(x1)))
        y0, y1 = max(0, int(round(y0))), min(self.h, int(round(y1)))
        if x1 > x0 and y1 > y0:
            self.px[y0:y1, x0:x1] = np.asarray(fill, np.float64)

    def clear_depth(self):
        self.z[:] = np.inf

    def triangles(self, xy, depth, colours, clip=None):
        """Fill triangles (m, 3, 2) in pixel coordinates (x right, y down) with flat colours (m, 3), nearest first by
        `depth` (one value per triangle, larger = farther; a per-triangle depth buffer). clip: (x0, y0, x1, y1)."""
        xy = np.asarray(xy, np.float64)
        depth = np.asarray(depth, np.float64)
        colours = np.asarray(colours, np.float64)
        if not len(xy):
            return
        cx0, cy0, cx1, cy1 = clip if clip is not None else (0, 0, self.w, self.h)
        lo = np.floor(xy.min(1)).astype(np.int64)
        hi = np.ceil(xy.max(1)).astype(np.int64)
        small = ((hi - lo) <= 1).all(1)
        # sub-pixel triangles: one sample at the centroid each, the nearest wins
        if small.any():
            c = xy[small].mean(1)
            px = np.floor(c[:, 0]).astype(np.int64)
            py = np.floor(c[:, 1]).astype(np.int64)
            ok = (px >= cx0) & (px < cx1) & (py >= cy0) & (py < cy1)
            px, py, d, col = px[ok], py[ok], depth[small][ok], colours[small][ok]
            if len(px):
                key = py * self.w + px
                order = np.lexsort((d, key))           # by pixel, then nearest first
                key, d, col = key[order], d[order], col[order]
                first = np.r_[True, key[1:] != key[:-1]]
                key, d, col = key[first], d[first], col[first]
                zf = self.z.reshape(-1)
                pf = self.px.reshape(-1, 3)
                win = d < zf[key]
                zf[key[win]] = d[win]
                pf[key[win]] = col[win]
        for i in np.nonzero(~small)[0]:
            x0, y0 = max(lo[i, 0], cx0), max(lo[i, 1], cy0)
            x1, y1 = min(hi[i, 0] + 1, cx1), min(hi[i, 1] + 1, cy1)
            if x1 <= x0 or y1 <= y0:
                continue
            a, b, c = xy[i]
            area = (b[0] - a[0]) * (c[1] - a[1]) - (b[1] - a[1]) * (c[0] - a[0])
            if abs(area) < 1e-12:
                continue
            gx = np.arange(x0, x1) + 0.5
            gy = (np.arange(y0, y1) + 0.5)[:, None]
            w0 = (b[0] - gx) * (c[1] - gy) - (b[1] - gy) * (c[0] - gx)
            w1 = (c[0] - gx) * (a[1] - gy) - (c[1] - gy) * (a[0] - gx)
            w2 = (a[0] - gx) * (b[1] - gy) - (a[1] - gy) * (b[0] - gx)
            if area > 0:
                inside = (w0 >= 0) & (w1 >= 0) & (w2 >= 0)
            else:
                inside = (w0 <= 0) & (w1 <= 0) & (w2 <= 0)
            if not inside.any():
                continue
            zs = self.z[y0:y1, x0:x1]
            win = inside & (depth[i] < zs)
            zs[win] = depth[i]
            self.px[y0:y1, x0:x1][win] = colours[i]

    def polygon(self, pts, fill):
        """A convex polygon (a fan), drawn over everything (no depth test)."""
        pts = np.asarray(pts, np.float64)
        tris = np.stack([np.broadcast_to(pts[0], (len(pts) - 2, 2)), pts[1:-1], pts[2:]], 1)
        save = self.z
        self.z = np.full_like(save, np.inf)
        self.triangles(tris, np.zeros(len(tris)), np.broadcast_to(np.asarray(fill, np.float64), (len(tris), 3)))
        self.z = save

    def line(self, x0, y0, x1, y1, colour, width=2.0, dash=0.0):
        """A line `width` pixels wide over everything; dash > 0 draws dashes and gaps of that length."""
        p0 = np.array([x0, y0], np.float64)
        p1 = np.array([x1, y1], np.float64)
        d = p1 - p0
        n = float(np.hypot(*d))
        if n < 1e-9:
            return
        u = d / n
        segs = [(0.0, n)]
        if dash > 0:
            segs = [(s, min(s + dash, n)) for s in np.arange(0.0, n, 2 * dash)]
        nrm = np.array([-u[1], u[0]]) * (width / 2.0)
        for s0, s1 in segs:
            a, b = p0 + u * s0, p0 + u * s1
            self.polygon([a - nrm, b - nrm, b + nrm, a + nrm], colour)

    def dot(self, x, y, r, fill, ring=None, ring_w=2.0):
        x0, y0 = max(int(np.floor(x - r)), 0), max(int(np.floor(y - r)), 0)
        x1, y1 = min(int(np.ceil(x + r)) + 1, self.w), min(int(np.ceil(y + r)) + 1, self.h)
        if x1 <= x0 or y1 <= y0:
            return
        yy, xx = np.mgrid[y0:y1, x0:x1]
        d = np.hypot(xx + 0.5 - x, yy + 0.5 - y)
        sub = self.px[y0:y1, x0:x1]
        if ring is not None:
            sub[d <= r] = np.asarray(ring, np.float64)
            sub[d <= r - ring_w] = np.asarray(fill, np.float64)
        else:
            sub[d <= r] = np.asarray(fill, np.float64)

    def text(self, x, y, s, colour, scale=2, shadow=(12, 11, 15)):
        """Text with its top-left corner at (x, y), in the 5 x 7 font scaled by `scale`; a one-dot shadow."""
        for off, col in (((scale, scale), shadow), ((0, 0), colour)):
            if col is None:
                continue
            cx = int(round(x)) + off[0]
            cy = int(round(y)) + off[1]
            for ch in str(s):
                g = FONT.get(ch.upper(), FONT['?'])
                big = np.kron(g, np.ones((scale, scale), bool))
                h, w = big.shape
                x0, y0 = max(cx, 0), max(cy, 0)
                x1, y1 = min(cx + w, self.w), min(cy + h, self.h)
                if x1 > x0 and y1 > y0:
                    sub = big[y0 - cy:y1 - cy, x0 - cx:x1 - cx]
                    self.px[y0:y1, x0:x1][sub] = np.asarray(col, np.float64)
                cx += ADVANCE * scale

    # -- output ---------------------------------------------------------------------------------------------------
    def rgb8(self):
        return np.clip(np.round(self.px), 0, 255).astype(np.uint8)

    def save(self, path, quality=88):
        """Write the picture; returns the path written (a .png beside `path` when no JPEG encoder is at hand)."""
        a8 = self.rgb8()
        os.makedirs(os.path.dirname(os.path.abspath(path)), exist_ok=True)
        if path.lower().endswith(('.jpg', '.jpeg')):
            data = jpeg_bytes(a8, quality)
            if data is None:
                path = path.rsplit('.', 1)[0] + '.png'
            else:
                _write(path, data)
                return path
        _write(path, png_bytes(a8))
        return path


def _write(path, data):
    if os.path.exists(path):
        with open(path, 'rb') as f:
            if f.read() == data:
                return
    tmp = path + '.tmp%d' % os.getpid()
    with open(tmp, 'wb') as f:
        f.write(data)
    os.replace(tmp, path)


def png_bytes(a8):
    """An RGB uint8 array -> PNG bytes (stdlib zlib; filter 0)."""
    h, w = a8.shape[:2]
    raw = b''.join(b'\x00' + a8[y].tobytes() for y in range(h))

    def chunk(kind, body):
        c = struct.pack('>I', len(body)) + kind + body
        return c + struct.pack('>I', zlib.crc32(kind + body) & 0xffffffff)
    return (b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>IIBBBBB', w, h, 8, 2, 0, 0, 0))
            + chunk(b'IDAT', zlib.compress(raw, 9)) + chunk(b'IEND', b''))


def jpeg_bytes(a8, quality=88):
    """JPEG bytes through Pillow, else through Blender's image writer (bpy), else None."""
    try:
        from PIL import Image
    except ImportError:
        Image = None
    if Image is not None:
        import io
        buf = io.BytesIO()
        Image.fromarray(a8, 'RGB').save(buf, 'JPEG', quality=quality, optimize=True)
        return buf.getvalue()
    return _jpeg_bpy(a8, quality)


def _jpeg_bpy(a8, quality):
    try:
        import bpy
    except ImportError:
        return None
    import tempfile
    h, w = a8.shape[:2]
    img = bpy.data.images.new('cozykit_raster', w, h, alpha=False)
    try:
        # Blender's pixels run bottom-up, RGBA floats; the picture is already display-ready (sRGB bytes)
        img.colorspace_settings.name = 'sRGB'
        rgba = np.concatenate([a8[::-1].astype(np.float32) / 255.0, np.ones((h, w, 1), np.float32)], 2)
        img.pixels.foreach_set(rgba.ravel())
        fd, tmp = tempfile.mkstemp(suffix='.jpg')
        os.close(fd)
        sc = bpy.context.scene
        settings = sc.render.image_settings
        old = (settings.file_format, settings.color_mode, settings.quality)
        settings.file_format = 'JPEG'
        settings.color_mode = 'RGB'
        settings.quality = int(quality)
        try:
            # save_render applies the scene's view transform: 'Standard' keeps the bytes as drawn
            view = sc.view_settings.view_transform
            look = sc.view_settings.look
            sc.view_settings.view_transform = 'Standard'
            sc.view_settings.look = 'None'
            img.save_render(tmp, scene=sc)
            sc.view_settings.view_transform = view
            sc.view_settings.look = look
        finally:
            settings.file_format, settings.color_mode, settings.quality = old
        with open(tmp, 'rb') as f:
            data = f.read()
        os.remove(tmp)
        return data
    finally:
        bpy.data.images.remove(img)
