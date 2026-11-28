"""character.mvinput, the paint: everything that happens in a figure's base-colour texture. A small
rasteriser ties every texel to the point of the surface it colours, so a rule can be said in figure
space ("the chest in the coat's opening below the collar points", "the back of the head under 1.51 m")
and carried out in the atlas, whatever the atlas looks like.

Colours are worked in OKLab. A regrade moves a zone's median to the palette's colour and keeps the
texture's own variation around it.
"""
import math

import numpy as np

from . import common
from . import mvinput_geo as geo
from . import mvinput_mesh as mm

Z = mm.ZONE_ID
KNIT = 20            # texel zones beyond the mesh's: painted surfaces the regrade leaves alone
STRIPE = 21
PAINTED = 22


def to_lab(srgb):
    return common.linear_to_oklab(common.srgb_to_linear(np.clip(srgb, 0.0, 1.0)))


def to_srgb(lab):
    return np.clip(common.linear_to_srgb(common.oklab_to_linear(lab)), 0.0, 1.0)


def hex_lab(h):
    return to_lab(np.array(common.hex_to_rgb8(h), dtype=float)[None, :] / 255.0)[0]


def lch_lab(L, C, h_deg):
    a = math.radians(h_deg)
    return np.array([L, C * math.cos(a), C * math.sin(a)])


def lab_lch(lab):
    lab = np.asarray(lab, dtype=float)
    return np.array([lab[0], float(np.hypot(lab[1], lab[2])), float(np.degrees(np.arctan2(lab[2], lab[1])) % 360.0)])


def value_noise(p, scale, seed=0):
    """Smooth pseudo-random values in 0..1 at points p (N, 3): trilinear value noise, period-free
    enough for a paint job (hash of the lattice corners)."""
    q = np.asarray(p, dtype=np.float64) * scale
    i = np.floor(q).astype(np.int64)
    f = q - i
    f = f * f * (3 - 2 * f)
    out = np.zeros(len(q))
    for dx in (0, 1):
        for dy in (0, 1):
            for dz in (0, 1):
                h = (i[:, 0] + dx) * 73856093 ^ (i[:, 1] + dy) * 19349663 ^ (i[:, 2] + dz) * 83492791 ^ (seed * 2654435761)
                h = (h ^ (h >> 13)) * 1274126177
                r = ((h ^ (h >> 16)) & 0xFFFF) / 65535.0
                w = (f[:, 0] if dx else 1 - f[:, 0]) * (f[:, 1] if dy else 1 - f[:, 1]) * (f[:, 2] if dz else 1 - f[:, 2])
                out += r * w
    return out


class Tex:
    """One object's base-colour image with a texel -> surface map for the triangles in `face_mask`
    (all textured triangles by default; triangles of other material slots are never included)."""

    def __init__(self, ob, face_mask=None, image=None):
        self.ob = ob
        self.img = image or mm.base_image(ob)
        if self.img is None:
            raise ValueError('%s has no base-colour image' % ob.name)
        self.px = mm.image_pixels(self.img).astype(np.float32).copy()
        self.h, self.w = self.px.shape[:2]
        tv, tl = mm.triangles(ob)
        mi = np.empty(len(ob.data.polygons), dtype=np.int32)
        ob.data.polygons.foreach_get('material_index', mi)
        m = mi == 0
        if face_mask is not None:
            m &= face_mask
        self.tv = tv
        self.faces = np.nonzero(m)[0]
        uv = mm.loop_uvs(ob)[tl[self.faces]]                       # (F, 3, 2)
        self._raster(uv)
        self.zone = None

    def _raster(self, uv):
        w, h = self.w, self.h
        P = np.empty_like(uv)
        P[:, :, 0] = (uv[:, :, 0] % 1.0) * w if (uv[:, :, 0].min() >= 0 and uv[:, :, 0].max() <= 1) else uv[:, :, 0] * w
        P[:, :, 1] = (uv[:, :, 1] % 1.0) * h if (uv[:, :, 1].min() >= 0 and uv[:, :, 1].max() <= 1) else uv[:, :, 1] * h
        x0 = np.clip(np.floor(P[:, :, 0].min(1) - 0.5).astype(int), 0, w - 1)
        x1 = np.clip(np.ceil(P[:, :, 0].max(1) - 0.5).astype(int), 0, w - 1)
        y0 = np.clip(np.floor(P[:, :, 1].min(1) - 0.5).astype(int), 0, h - 1)
        y1 = np.clip(np.ceil(P[:, :, 1].max(1) - 0.5).astype(int), 0, h - 1)
        pix, face, bary = [], [], []
        for k in range(len(P)):
            a, b, c = P[k]
            den = (b[1] - c[1]) * (a[0] - c[0]) + (c[0] - b[0]) * (a[1] - c[1])
            if abs(den) < 1e-12:
                continue
            xs = np.arange(x0[k], x1[k] + 1) + 0.5
            ys = np.arange(y0[k], y1[k] + 1) + 0.5
            X, Y = np.meshgrid(xs, ys)
            l0 = ((b[1] - c[1]) * (X - c[0]) + (c[0] - b[0]) * (Y - c[1])) / den
            l1 = ((c[1] - a[1]) * (X - c[0]) + (a[0] - c[0]) * (Y - c[1])) / den
            l2 = 1.0 - l0 - l1
            inside = (l0 >= -0.02) & (l1 >= -0.02) & (l2 >= -0.02)
            if not inside.any():
                continue
            yy, xx = np.nonzero(inside)
            pix.append((yy + y0[k]) * w + (xx + x0[k]))
            face.append(np.full(len(yy), self.faces[k], dtype=np.int32))
            bary.append(np.stack([l0[inside], l1[inside], l2[inside]], 1).astype(np.float32))
        if not pix:
            self.pix = np.zeros(0, dtype=np.int64)
            self.face = np.zeros(0, dtype=np.int32)
            self.bary = np.zeros((0, 3), dtype=np.float32)
            return
        pix = np.concatenate(pix)
        face = np.concatenate(face)
        bary = np.concatenate(bary)
        # a texel on a shared edge is claimed twice: keep the claim that is most inside its triangle
        order = np.lexsort((-bary.min(1), pix))
        pix, face, bary = pix[order], face[order], bary[order]
        first = np.concatenate([[True], pix[1:] != pix[:-1]])
        self.pix, self.face, self.bary = pix[first], face[first], np.clip(bary[first], 0.0, 1.0)

    # --- the surface under the texels
    def positions(self, co=None):
        co = mm.coords(self.ob) if co is None else co
        return (co[self.tv[self.face]] * self.bary[:, :, None]).sum(1)

    def vertex_values(self, values):
        """A per-vertex quantity interpolated at every texel."""
        v = np.asarray(values, dtype=np.float64)[self.tv[self.face]]
        return (v * self.bary).sum(1) if v.ndim == 2 else (v * self.bary[:, :, None]).sum(1)

    def colours(self):
        return self.px.reshape(-1, 3)[self.pix]

    def lab(self):
        return to_lab(self.colours())

    def set_colours(self, srgb, mask=None):
        flat = self.px.reshape(-1, 3)
        if mask is None:
            flat[self.pix] = srgb
        else:
            flat[self.pix[mask]] = srgb
        self.px = flat.reshape(self.h, self.w, 3)

    # --- zones per texel
    def name_texels(self, face_zone):
        """Start from each triangle's zone and let a texel's own colour move it across a boundary: a
        skin-coloured texel on a triangle that touches skin is skin; a light or dark neutral texel on a
        skin triangle that touches shirt or coat is shirt or coat."""
        tv = self.tv
        zf = np.asarray(face_zone)
        nv = int(tv.max()) + 1
        touch = {}
        for name in ('skin', 'shirt', 'coat', 'hair'):
            vm = mm.vertex_any(tv, zf == Z[name], nv)
            touch[name] = vm[tv].any(1)
        z = zf[self.face].astype(np.int32)
        lab = self.lab()
        L = lab[:, 0]
        C = np.hypot(lab[:, 1], lab[:, 2])
        hdeg = (np.degrees(np.arctan2(lab[:, 2], lab[:, 1])) + 360.0) % 360.0
        skin_c = (C >= 0.05) & (hdeg >= 15) & (hdeg <= 78) & (L >= 0.42)
        light_c = (L >= 0.46) & (C < 0.03)
        dark_c = (L < 0.36) & (C < 0.03)
        f = self.face
        z = np.where(skin_c & touch['skin'][f] & np.isin(z, (Z['shirt'], Z['coat'], Z['other'])), Z['skin'], z)
        on_skin = zf[f] == Z['skin']
        z = np.where(on_skin & light_c & touch['shirt'][f], Z['shirt'], z)
        z = np.where(on_skin & dark_c & touch['coat'][f] & ~touch['hair'][f], Z['coat'], z)
        self.zone = z
        return z

    def zone_median(self, zone_id):
        m = self.zone == zone_id
        if m.sum() < 20:
            return None
        return np.median(self.lab()[m], axis=0)

    def regrade(self, zone_id, target_lab, gain_l=1.0, gain_c=None, mask=None):
        """Move the zone's median colour to target_lab; keep each texel's difference from that median
        (lightness times gain_l, chroma offsets times gain_c; gain_c defaults to the ratio of target to
        present chroma, never above 1, so a desaturated target is not speckled with the old colour)."""
        m = self.zone == zone_id
        if mask is not None:
            m &= mask
        if m.sum() < 20:
            return None
        lab = self.lab()[m]
        med = np.median(lab, axis=0)
        c0 = float(np.hypot(med[1], med[2]))
        c1 = float(np.hypot(target_lab[1], target_lab[2]))
        if gain_c is None:
            gain_c = min(1.0, c1 / c0) if c0 > 1e-4 else 1.0
        d = lab - med
        new = np.empty_like(lab)
        new[:, 0] = target_lab[0] + d[:, 0] * gain_l
        new[:, 1] = target_lab[1] + d[:, 1] * gain_c
        new[:, 2] = target_lab[2] + d[:, 2] * gain_c
        new[:, 0] = np.clip(new[:, 0], 0.02, 0.98)
        self.set_colours(to_srgb(new).astype(np.float32), m)
        after = np.median(new, axis=0)
        return {'texels': int(m.sum()), 'before_LCh': [round(float(x), 3) for x in lab_lch(med)],
                'after_LCh': [round(float(x), 3) for x in lab_lch(after)],
                'before_hex': common.hexstr(to_srgb(med[None, :])[0] * 255), 'after_hex': common.hexstr(to_srgb(after[None, :])[0] * 255),
                'lightness_spread_kept': round(float(np.percentile(new[:, 0], 90) - np.percentile(new[:, 0], 10)), 3)}

    # --- back to the image
    def write(self, gutter=12):
        """Fill the atlas's gutter round the islands from the nearest painted texel and put the pixels
        back into the Blender image (packed, so renders and the exporter use them)."""
        from scipy import ndimage
        cov = np.zeros(self.h * self.w, dtype=bool)
        cov[self.pix] = True
        cov = cov.reshape(self.h, self.w)
        if gutter and (~cov).any() and cov.any():
            dist, (iy, ix) = ndimage.distance_transform_edt(~cov, return_indices=True)
            m = (~cov) & (dist <= gutter)
            self.px[m] = self.px[iy[m], ix[m]]
        rgba = np.ones((self.h, self.w, 4), dtype=np.float32)
        rgba[:, :, :3] = self.px
        img = self.img
        if img.is_float:
            rgba[:, :, :3] = common.srgb_to_linear(self.px)
        img.pixels.foreach_set(rgba.reshape(-1))
        img.update()
        try:
            img.pack()
        except RuntimeError:
            pass


def flatten_normal_map(ob, tex, mask, strength=1.0):
    """Where the base colour was repainted as another material, the old relief (shirt buttons, hair
    strands) must go: blend the normal map towards flat on those texels. Returns texels changed."""
    nimg = None
    for m in ob.data.materials:
        if m is None or not m.use_nodes:
            continue
        for n in m.node_tree.nodes:
            if n.type == 'NORMAL_MAP' and n.inputs['Color'].is_linked:
                src = n.inputs['Color'].links[0].from_node
                if src.type == 'TEX_IMAGE' and src.image is not None:
                    nimg = src.image
        if nimg is not None:
            break
    if nimg is None:
        return 0
    w, h = nimg.size
    px = np.empty(w * h * 4, dtype=np.float32)
    nimg.pixels.foreach_get(px)
    px = px.reshape(h, w, 4)
    if (w, h) != (tex.w, tex.h):
        # another size than the base colour: map texel indices
        yy = (tex.pix[mask] // tex.w) * h // tex.h
        xx = (tex.pix[mask] % tex.w) * w // tex.w
    else:
        yy = tex.pix[mask] // tex.w
        xx = tex.pix[mask] % tex.w
    flat = np.array([0.5, 0.5, 1.0], dtype=np.float32)
    px[yy, xx, :3] = px[yy, xx, :3] * (1 - strength) + flat * strength
    nimg.pixels.foreach_set(px.reshape(-1))
    nimg.update()
    try:
        nimg.pack()
    except RuntimeError:
        pass
    return int(len(yy))


# ---------------------------------------------------------------------------------------------
# the eyes
# ---------------------------------------------------------------------------------------------

def find_eyes(tex, pos, chin, crown_z, x_mid, face_front_y):
    """The whites of the eyes on a head's texture: texels in the eye band of the face (40-62 % of the
    way from chin to crown, 1.2-5 cm from the midline, on the front) that are lighter and much greyer
    than the skin around them. Returns {'l': {...}, 'r': {...}} for the eyes found."""
    Hh = crown_z - chin[2]
    lab = tex.lab()
    L = lab[:, 0]
    C = np.hypot(lab[:, 1], lab[:, 2])
    band = (pos[:, 2] > chin[2] + 0.40 * Hh) & (pos[:, 2] < chin[2] + 0.62 * Hh) & (pos[:, 1] < face_front_y + 0.06 * Hh / 0.22)
    out = {}
    for side, sx in (('l', 1.0), ('r', -1.0)):
        lat = sx * (pos[:, 0] - x_mid)
        reg = band & (lat > 0.012 * Hh / 0.22) & (lat < 0.052 * Hh / 0.22)
        if reg.sum() < 50:
            continue
        skin_L = float(np.median(L[reg]))
        skin_C = float(np.median(C[reg]))
        white = reg & (C < 0.55 * skin_C) & (L > skin_L - 0.02)
        if white.sum() < 12:
            continue
        p = pos[white]
        c = np.median(p, axis=0)
        # keep the cluster round the median (drop strays such as a highlight on the brow)
        near = np.linalg.norm(p - c, axis=1) < 0.02 * Hh / 0.22
        if near.sum() < 10:
            continue
        p = p[near]
        out[side] = {'centre': p.mean(0), 'x_min': float(p[:, 0].min()), 'x_max': float(p[:, 0].max()),
                     'z_min': float(p[:, 2].min()), 'z_max': float(p[:, 2].max()), 'white_texels': int(near.sum()),
                     'skin_L': skin_L, 'skin_C': skin_C}
    return out


def darken_irises(tex, pos, eyes, target_hex='#2B1D16', head_height=0.22):
    """Inside each found eye: the texels that are neither white nor skin (the iris and pupil, between
    the two whites) go to the target colour, keeping a little of their own light and dark."""
    lab = tex.lab()
    L = lab[:, 0]
    C = np.hypot(lab[:, 1], lab[:, 2])
    hdeg = (np.degrees(np.arctan2(lab[:, 2], lab[:, 1])) + 360.0) % 360.0
    tgt = hex_lab(target_hex)
    k = head_height / 0.22
    rec = {}
    for side, e in eyes.items():
        cx = (e['x_min'] + e['x_max']) / 2
        cz = (e['z_min'] + e['z_max']) / 2
        hw = max((e['x_max'] - e['x_min']) / 2, 0.006 * k)
        hh = max((e['z_max'] - e['z_min']) / 2, 0.0035 * k)
        inside = (((pos[:, 0] - cx) / (hw * 0.62)) ** 2 + ((pos[:, 2] - cz) / (hh * 1.25 + 0.002 * k)) ** 2 < 1.0) \
            & (np.abs(pos[:, 1] - e['centre'][1]) < 0.02 * k)
        white = (C < 0.55 * e['skin_C']) & (L > e['skin_L'] - 0.02)
        skin = (C >= 0.75 * e['skin_C']) & (hdeg > 15) & (hdeg < 80) & (L > e['skin_L'] - 0.10)
        iris = inside & ~white & ~skin
        if iris.sum() < 6:
            rec[side] = {'found': False, 'iris_texels': int(iris.sum())}
            continue
        old = lab[iris]
        med = np.median(old, axis=0)
        new = np.empty_like(old)
        new[:, 0] = np.clip(tgt[0] + (old[:, 0] - med[0]) * 0.5, 0.05, tgt[0] + 0.10)
        new[:, 1] = tgt[1] + (old[:, 1] - med[1]) * 0.2
        new[:, 2] = tgt[2] + (old[:, 2] - med[2]) * 0.2
        tex.set_colours(to_srgb(new).astype(np.float32), iris)
        rec[side] = {'found': True, 'iris_texels': int(iris.sum()),
                     'before_hex': common.hexstr(to_srgb(med[None, :])[0] * 255),
                     'before_LCh': [round(float(x), 3) for x in lab_lch(med)],
                     'after_hex': common.hexstr(to_srgb(np.median(new, axis=0)[None, :])[0] * 255)}
    return rec


# ---------------------------------------------------------------------------------------------
# a patch of hair in the atlas (for the knot)
# ---------------------------------------------------------------------------------------------

def hair_patch(tex, hair_mask):
    """The roomiest place in the atlas that is all hair: its centre (u, v), its radius in UV units and
    the direction the strands run there (from the image's structure tensor). Used to texture the knot
    from the hair's own texels."""
    from scipy import ndimage
    cov = np.zeros(tex.h * tex.w, dtype=bool)
    cov[tex.pix[hair_mask]] = True
    cov = cov.reshape(tex.h, tex.w)
    if cov.sum() < 400:
        return None
    dist = ndimage.distance_transform_edt(cov)
    iy, ix = np.unravel_index(int(np.argmax(dist)), dist.shape)
    r = float(dist[iy, ix])
    if r < 6:
        return None
    rr = int(max(4, r * 0.7))
    y0, y1, x0, x1 = max(iy - rr, 0), min(iy + rr + 1, tex.h), max(ix - rr, 0), min(ix + rr + 1, tex.w)
    g = to_lab(tex.px[y0:y1, x0:x1].reshape(-1, 3))[:, 0].reshape(y1 - y0, x1 - x0)
    gy, gx = np.gradient(g)
    jxx, jyy, jxy = float((gx * gx).mean()), float((gy * gy).mean()), float((gx * gy).mean())
    # the strands run across the gradient
    ang = 0.5 * math.atan2(2 * jxy, jxx - jyy) + math.pi / 2
    return {'centre_uv': ((ix + 0.5) / tex.w, (iy + 0.5) / tex.h), 'radius_uv': (r * 0.7) / tex.w,
            'strand_dir': (math.cos(ang), math.sin(ang)), 'radius_px': round(r, 1),
            'anisotropy': round(float(math.hypot(jxx - jyy, 2 * jxy) / (jxx + jyy + 1e-12)), 3)}
