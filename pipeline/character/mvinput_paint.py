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
        shade_c = (C >= 0.06) & (hdeg >= 15) & (hdeg <= 70) & (L >= 0.30) & (L < 0.42)      # skin in shadow
        z = np.where(skin_c & np.isin(z, (Z['shirt'], Z['coat'], Z['other'])), Z['skin'], z)
        z = np.where(shade_c & touch['skin'][f] & np.isin(z, (Z['shirt'], Z['other'])), Z['skin'], z)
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

    def regrade(self, zone_id, target_lab, gain_l=1.0, mask=None):
        """Move the zone's median colour to target_lab and keep the texture's own variation: every
        texel keeps its lightness difference from the median (times gain_l), its chroma is scaled by
        target chroma over median chroma and its hue is turned by the same angle as the median's. Grey
        stays grey that way (a plain shift in a, b would tint the pale parts of a face green)."""
        m = self.zone == zone_id
        if mask is not None:
            m &= mask
        if m.sum() < 20:
            return None
        lab = self.lab()[m]
        med = np.median(lab, axis=0)
        Lm, Cm, hm = lab_lch(med)
        Lt, Ct, ht = lab_lch(np.asarray(target_lab, dtype=float))
        new = np.empty_like(lab)
        new[:, 0] = np.clip(Lt + (lab[:, 0] - Lm) * gain_l, 0.02, 0.98)
        if Cm < 0.03 and Ct < 0.03:
            # nearly grey to nearly grey: hue means nothing there, a plain shift is the honest move
            ratio, how = 1.0, 'shift'
            new[:, 1] = lab[:, 1] + (target_lab[1] - med[1])
            new[:, 2] = lab[:, 2] + (target_lab[2] - med[2])
        else:
            how = 'chroma scaled, hue turned'
            C = np.hypot(lab[:, 1], lab[:, 2])
            h = np.arctan2(lab[:, 2], lab[:, 1])
            ratio = min(Ct / max(Cm, 1e-3), 3.0)
            C2 = C * ratio
            h2 = h + math.radians(ht - hm)
            new[:, 1] = C2 * np.cos(h2)
            new[:, 2] = C2 * np.sin(h2)
        self.set_colours(to_srgb(new).astype(np.float32), m)
        after = np.median(new, axis=0)
        return {'texels': int(m.sum()), 'before_LCh': [round(float(x), 3) for x in lab_lch(med)],
                'after_LCh': [round(float(x), 3) for x in lab_lch(after)],
                'before_hex': common.hexstr(to_srgb(med[None, :])[0] * 255), 'after_hex': common.hexstr(to_srgb(after[None, :])[0] * 255),
                'how': how, 'chroma_scaled_by': round(float(ratio), 3), 'hue_turned_deg': round(float(ht - hm), 1) if how != 'shift' else 0.0,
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

def find_irises(tex, pos, chin, crown_z, x_mid, face_front_y, iris_radius=0.0062):
    """The irises on a head's texture, found before any regrade. In the eye band of the face (40-58 %
    of the way from chin to crown, 1.6-5 cm from the midline, on the front) the eye's opening is the
    surface that has lost the skin's colour (whites, iris, pupil, lashes: chroma under half the
    skin's). Its middle is the iris; the iris is what lies within `iris_radius` of it and is not white.
    Returns ({side: {...}}, mask over the texels)."""
    Hh = crown_z - chin[2]
    k = Hh / 0.22
    lab = tex.lab()
    L = lab[:, 0]
    C = np.hypot(lab[:, 1], lab[:, 2])
    band = (pos[:, 2] > chin[2] + 0.40 * Hh) & (pos[:, 2] < chin[2] + 0.58 * Hh) & (pos[:, 1] < face_front_y + 0.06 * k)
    out = {}
    mask = np.zeros(len(pos), dtype=bool)
    for side, sx in (('l', 1.0), ('r', -1.0)):
        lat = sx * (pos[:, 0] - x_mid)
        reg = band & (lat > 0.016 * k) & (lat < 0.050 * k)
        if reg.sum() < 80:
            out[side] = {'found': False, 'why': 'no texels in the eye band'}
            continue
        skin_L = float(np.percentile(L[reg], 60))
        skin_C = float(np.percentile(C[reg], 60))
        eye = reg & (C < 0.5 * skin_C)
        if eye.sum() < 30:
            out[side] = {'found': False, 'why': 'nothing in the eye band has lost the skin\'s colour (%d texels)' % int(eye.sum())}
            continue
        p = pos[eye]
        # the opening: the densest cluster (drop strays such as a grey brow hair)
        c = np.median(p, axis=0)
        near = np.linalg.norm(p - c, axis=1) < 0.018 * k
        if near.sum() < 25:
            out[side] = {'found': False, 'why': 'the uncoloured texels do not form one eye'}
            continue
        p = p[near]
        cx = float((np.percentile(p[:, 0], 4) + np.percentile(p[:, 0], 96)) / 2)
        cz = float(np.median(p[:, 2]))
        width = float(np.percentile(p[:, 0], 96) - np.percentile(p[:, 0], 4))
        r = np.hypot(pos[:, 0] - cx, pos[:, 2] - cz)
        white = (C < 0.5 * skin_C) & (L > skin_L - 0.02)
        skin = (C >= 0.7 * skin_C) & (L > skin_L - 0.12)
        iris = reg & (r < iris_radius * k) & ~white & ~skin & (np.abs(pos[:, 1] - np.median(p[:, 1])) < 0.02 * k)
        if iris.sum() < 8:
            out[side] = {'found': False, 'why': 'no iris between the whites (%d texels)' % int(iris.sum()), 'opening_width_m': round(width, 4)}
            continue
        med = np.median(lab[iris], axis=0)
        out[side] = {'found': True, 'centre': [round(cx, 4), round(float(np.median(p[:, 1])), 4), round(cz, 4)],
                     'opening_width_m': round(width, 4), 'iris_texels': int(iris.sum()),
                     'before_hex': common.hexstr(to_srgb(med[None, :])[0] * 255),
                     'before_LCh': [round(float(x), 3) for x in lab_lch(med)]}
        mask |= iris
    return out, mask


def darken_irises(tex, mask, target_hex='#2B1D16'):
    """The iris texels found by find_irises go to the target colour, keeping half of their own light
    and dark (the pupil stays the darkest thing in the eye)."""
    if mask is None or not mask.any():
        return {'applied': False, 'texels': 0}
    old = tex.lab()[mask]
    med = np.median(old, axis=0)
    tgt = hex_lab(target_hex)
    new = np.empty_like(old)
    new[:, 0] = np.clip(tgt[0] + (old[:, 0] - med[0]) * 0.5, 0.05, tgt[0] + 0.10)
    new[:, 1] = tgt[1] + (old[:, 1] - med[1]) * 0.15
    new[:, 2] = tgt[2] + (old[:, 2] - med[2]) * 0.15
    tex.set_colours(to_srgb(new).astype(np.float32), mask)
    return {'applied': True, 'texels': int(mask.sum()), 'target_hex': target_hex,
            'after_hex': common.hexstr(to_srgb(np.median(new, axis=0)[None, :])[0] * 255)}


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


# ---------------------------------------------------------------------------------------------
# the body's painted parts
# ---------------------------------------------------------------------------------------------

def _arm_weight_at_texels(B, tex):
    names, W = mm.weights(B.ob)
    if not names:
        return np.zeros(len(tex.pix))
    return tex.vertex_values(mm.family_weight(names, W, mm.ARM_KEYS))


def throat_landmarks(B, tex, pos):
    """On the body's front: the base of the neck (where the throat's skin lies deepest between the cut
    and the chest, on the midline) and the middle of the bare V below it. Found from the skin texels."""
    J = B.joints
    k = B.height / 1.66
    n1 = np.asarray(J['neck_01'], dtype=float)
    skin = tex.zone == Z['skin']
    front = pos[:, 1] < n1[1] + 0.01 * k
    mid = skin & front & (np.abs(pos[:, 0] - n1[0]) < 0.012 * k) & (pos[:, 2] > n1[2] - 0.16 * k) & (pos[:, 2] < n1[2] + 0.04 * k)
    if mid.sum() < 30:
        return None
    z = pos[mid, 2]
    y = pos[mid, 1]
    # the profile's deepest point: highest y per 4 mm of height, then the height where that is largest
    bins = np.floor((z - z.min()) / 0.004).astype(int)
    prof_z, prof_y = [], []
    for b in np.unique(bins):
        m = bins == b
        prof_z.append(float(z[m].mean()))
        prof_y.append(float(np.percentile(y[m], 10)))          # the front surface in this slice
    prof_z, prof_y = np.array(prof_z), np.array(prof_y)
    i = int(np.argmax(prof_y))
    z_nb = float(prof_z[i])
    v = skin & front & (np.abs(pos[:, 2] - (z_nb - 0.02 * k)) < 0.012 * k) & (np.abs(pos[:, 0] - n1[0]) < 0.09 * k)
    x_v = float(np.median(pos[v, 0])) if v.sum() > 10 else float(n1[0])
    return {'neck_base_z': z_nb, 'neck_base_y': float(prof_y[i]), 'v_centre_x': x_v}


def paint_pullover(B, tex, knit_hex='#8A8784', band_m=0.015, collar_drop=0.035, hem_band_m=0.04, rib_m=0.0034):
    """The chest in the coat's opening becomes a thin grey knit: every shirt texel on the front of the
    torso below the collar points, and the bare V of skin below a crew neckline, down to where the
    shirt itself ends; a 1.5 cm ribbed band along the neckline, a ribbed hem. The collar above stays
    shirt (it is regraded to linen afterwards). Returns (record, knit mask over the texels)."""
    pos = tex.positions()
    T = throat_landmarks(B, tex, pos)
    if T is None:
        return {'applied': False, 'why': 'the throat was not found on the body\'s front'}, None
    k = B.height / 1.66
    J = B.joints
    n1 = np.asarray(J['neck_01'], dtype=float)
    armw = _arm_weight_at_texels(B, tex)
    front = (pos[:, 1] < n1[1] + 0.02 * k) & (armw < 0.3) & (np.abs(pos[:, 0] - n1[0]) < 0.22 * k)
    z_tip = T['neck_base_z'] - collar_drop * k
    z_nl0 = T['neck_base_z'] - 0.012 * k
    dxv = pos[:, 0] - T['v_centre_x']
    z_nl = z_nl0 + np.minimum(12.5 / k * dxv * dxv, 0.03 * k)
    hip = B.notes.get('hip_joint_z', 0.9 * k)
    shirt_knit = (tex.zone == Z['shirt']) & front & (pos[:, 2] < z_tip) & (pos[:, 2] > hip - 0.15 * k)
    skin_knit = (tex.zone == Z['skin']) & front & (pos[:, 2] < z_nl) & (np.abs(dxv) < 0.085 * k) & (pos[:, 2] > hip)
    knit = shirt_knit | skin_knit
    if knit.sum() < 200:
        return {'applied': False, 'why': 'no shirt or bare chest found in the coat\'s opening', 'throat': T}, None
    z_low = float(np.percentile(pos[knit, 2], 1))
    p = pos[knit]
    base = hex_lab(knit_hex)
    lab = np.tile(base, (len(p), 1))
    rib = np.sin(2 * math.pi * p[:, 0] / (rib_m * k))
    grain = value_noise(p, 900.0, 7) - 0.5
    cloud = value_noise(p, 28.0, 8) - 0.5
    lab[:, 0] += 0.013 * rib + 0.012 * grain + 0.018 * cloud
    # the neck band and the hem: coarser, deeper ribs, a shade darker, a seam line where they join the body
    znl = z_nl[knit]
    in_band = (p[:, 2] > znl - band_m * k) & skin_knit[knit]
    in_hem = p[:, 2] < z_low + hem_band_m * k
    for m, seam_z in ((in_band, znl - band_m * k), (in_hem, np.full(len(p), z_low + hem_band_m * k))):
        coarse = np.sin(2 * math.pi * p[:, 0] / (rib_m * 1.5 * k))
        lab[m, 0] = base[0] - 0.02 + 0.03 * coarse[m] + 0.008 * grain[m]
        seam = np.abs(p[:, 2] - seam_z) < 0.0012 * k
        lab[seam, 0] -= 0.07
    # a soft shadow where the knit goes under the collar and meets the throat
    top_edge = skin_knit[knit] & (p[:, 2] > znl - 0.002 * k)
    lab[top_edge, 0] -= 0.05
    tex.set_colours(to_srgb(lab).astype(np.float32), knit)
    tex.zone = np.where(knit, KNIT, tex.zone)
    rec = {'applied': True, 'knit_hex': knit_hex, 'texels': int(knit.sum()), 'of_which_bare_chest': int(skin_knit.sum()),
           'neck_base_z_m': round(T['neck_base_z'], 4), 'crew_neckline_z_m_at_centre': round(float(z_nl0), 4),
           'collar_stays_linen_above_z_m': round(float(z_tip), 4), 'knit_down_to_z_m': round(z_low, 4),
           'neck_band_m': band_m, 'neck_band_texels': int(in_band.sum()), 'hem_band_m': hem_band_m,
           'measured_LCh': [round(float(x), 3) for x in lab_lch(np.median(lab, axis=0))]}
    return rec, knit


def paint_cuffs(B, tex, grey_hex='#8B8780', cream_hex='#E4DCC9', stripe_m=0.004, reach_m=0.10):
    """The shirt cuff that shows at each wrist becomes the coat's turned-back sleeve lining: narrow grey
    and cream stripes running along the arm. Returns the record and the mask."""
    pos = tex.positions()
    armw = _arm_weight_at_texels(B, tex)
    J = B.joints
    k = B.height / 1.66
    allm = np.zeros(len(pos), dtype=bool)
    rec = {}
    g, c = hex_lab(grey_hex), hex_lab(cream_hex)
    old = tex.lab()
    for side in 'lr':
        w, e = np.asarray(J['hand_' + side], dtype=float), np.asarray(J['lowerarm_' + side], dtype=float)
        axis = geo.unit(w - e)
        d = pos - w
        along = d @ axis
        radial = d - np.outer(along, axis)
        rr = np.linalg.norm(radial, axis=1)
        m = (tex.zone == Z['shirt']) & (armw > 0.5) & (np.abs(along) < reach_m * k) & (rr < 0.08 * k)
        if m.sum() < 100:
            rec[side] = {'found': False, 'texels': int(m.sum())}
            continue
        u = geo.unit(np.cross(axis, [0.0, 1.0, 0.0]))
        v = np.cross(axis, u)
        phi = np.arctan2(radial[m] @ v, radial[m] @ u)
        r_med = float(np.median(rr[m]))
        n = max(8, 2 * int(round(math.pi * r_med / (stripe_m * k))))
        idx = np.floor((phi + math.pi) / (2 * math.pi) * n).astype(int) % n
        lab = np.where((idx % 2 == 0)[:, None], c[None, :], g[None, :]).astype(float)
        o = old[m]
        lab[:, 0] += 0.5 * (o[:, 0] - np.median(o[:, 0]))       # keep the cuff's own folds
        tex.set_colours(to_srgb(lab).astype(np.float32), m)
        allm |= m
        rec[side] = {'found': True, 'texels': int(m.sum()), 'stripes_round': n, 'stripe_width_mm': round(2 * math.pi * r_med / n * 1000, 1),
                     'cuff_radius_m': round(r_med, 4), 'cuff_length_m': round(float(np.ptp(along[m])), 4)}
    tex.zone = np.where(allm, STRIPE, tex.zone)
    rec['applied'] = bool(allm.any())
    rec['grey_hex'], rec['cream_hex'] = grey_hex, cream_hex
    return rec, allm


def set_flat(mat, lab=None, hexcol=None):
    """Give a flat material a colour (OKLab or hex)."""
    b = mat.node_tree.nodes['Principled BSDF']
    if lab is not None:
        rgb = common.oklab_to_linear(np.asarray(lab, dtype=float))
        b.inputs['Base Color'].default_value = (float(np.clip(rgb[0], 0, 1)), float(np.clip(rgb[1], 0, 1)), float(np.clip(rgb[2], 0, 1)), 1.0)
    else:
        b.inputs['Base Color'].default_value = (*common.hex_to_linear(hexcol), 1.0)
