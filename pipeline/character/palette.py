"""The palette of a figure, measured on its base-colour texture (not on a render).

Samples points uniformly over the surface (area-weighted, so a colour's share is its share of the
figure's skin, not of the texture atlas), reads the base-colour texel under each, clusters the
colours in OKLab, and reports each cluster's share, sRGB hex and OKLCh, and whether it sits under
the chroma ceiling of ART_DIRECTION 4.1 (world surfaces C <= 0.065; accents C <= 0.11; the scarf,
#922B2F, C 0.14, is the one dielectric allowed above 0.11). The most chromatic cluster is named.
"""
import numpy as np

from . import common

CEILING = 0.065
ACCENT = 0.11
SCARF = '#922B2F'

HUES = [(0, 'kırmızı / red'), (40, 'turuncu-kırmızı / madder-orange'), (70, 'kahve-turuncu / ochre'),
        (100, 'sarı / yellow'), (135, 'zeytin / olive'), (180, 'yeşil / green'), (230, 'mavi-yeşil / teal'),
        (265, 'mavi / blue'), (310, 'mor / violet'), (350, 'kırmızı / red')]


def hue_name(h):
    best = min(HUES, key=lambda t: min(abs(h - t[0]), 360 - abs(h - t[0])))
    return best[1]


def _base_image(mat):
    nt = mat.node_tree
    b = next((n for n in nt.nodes if n.type == 'BSDF_PRINCIPLED'), None)
    if b is None or not b.inputs['Base Color'].is_linked:
        return None
    n = b.inputs['Base Color'].links[0].from_node
    seen = 0
    while n is not None and n.type != 'TEX_IMAGE' and seen < 6:
        ins = [i for i in n.inputs if i.is_linked]
        n = ins[0].links[0].from_node if ins else None
        seen += 1
    return n.image if n is not None and n.type == 'TEX_IMAGE' else None


def sample(F, n=80000, seed=3):
    import bpy
    rng = np.random.default_rng(seed)
    cols = []
    weights = []
    dg = bpy.context.evaluated_depsgraph_get()
    for ob in F.meshes:
        img = None
        for m in ob.data.materials:
            img = img or (_base_image(m) if m else None)
        if img is None:
            continue
        w, h = img.size
        px = np.empty(w * h * 4, dtype=np.float32)
        img.pixels.foreach_get(px)
        px = px.reshape(h, w, 4)[:, :, :3]
        # Blender keeps byte images' pixels as stored (sRGB-encoded) in .pixels; a float image
        # would be linear. Tripo base colours are JPEG bytes.
        srgb = px if not img.is_float else common.linear_to_srgb(px)
        me = ob.data
        me.calc_loop_triangles()
        nt = len(me.loop_triangles)
        tri_loops = np.empty(nt * 3, dtype=np.int32)
        me.loop_triangles.foreach_get('loops', tri_loops)
        tri_verts = np.empty(nt * 3, dtype=np.int32)
        me.loop_triangles.foreach_get('vertices', tri_verts)
        co = np.empty(len(me.vertices) * 3)
        me.vertices.foreach_get('co', co)
        co = co.reshape(-1, 3)
        uv = np.empty(len(me.loops) * 2)
        me.uv_layers.active.data.foreach_get('uv', uv)
        uv = uv.reshape(-1, 2)
        P = co[tri_verts].reshape(-1, 3, 3)
        area = 0.5 * np.linalg.norm(np.cross(P[:, 1] - P[:, 0], P[:, 2] - P[:, 0]), axis=1)
        if area.sum() <= 0:
            continue
        k = rng.choice(nt, size=n, p=area / area.sum())
        r1, r2 = rng.random(n), rng.random(n)
        s = np.sqrt(r1)
        bary = np.stack([1 - s, s * (1 - r2), s * r2], 1)
        U = uv[tri_loops].reshape(-1, 3, 2)[k]
        st = (U * bary[:, :, None]).sum(1)
        x = np.clip((st[:, 0] % 1.0) * w, 0, w - 1).astype(int)
        y = np.clip((st[:, 1] % 1.0) * h, 0, h - 1).astype(int)     # .pixels rows start at the bottom
        cols.append(srgb[y, x])
        weights.append(np.full(n, area.sum() / n))
    if not cols:
        return None
    return np.concatenate(cols), np.concatenate(weights)


def measure(F, k=9):
    from scipy.cluster.vq import kmeans2
    got = sample(F)
    if got is None:
        return {'error': 'no base-colour texture found'}
    srgb, w = got
    lab = common.linear_to_oklab(common.srgb_to_linear(np.clip(srgb, 0, 1)))
    C = np.hypot(lab[:, 1], lab[:, 2])
    feat = lab * np.array([1.0, 2.0, 2.0])                     # chroma differences count double
    rng = np.random.default_rng(11)
    cent, lbl = kmeans2(feat, k, seed=rng, minit='++')
    out = []
    for i in range(k):
        m = lbl == i
        if m.sum() == 0:
            continue
        share = float(w[m].sum() / w.sum())
        # the cluster's representative colour: the median in OKLab (robust), back to sRGB
        L, a, b = np.median(lab[m], axis=0)
        rgb = common.linear_to_srgb(common.oklab_to_linear(np.array([L, a, b])))
        rgb8 = np.clip(np.round(rgb * 255), 0, 255)
        lch = common.srgb8_to_oklch(rgb8)
        c_hi = float(np.percentile(C[m], 90))
        out.append({'hex': common.hexstr(rgb8), 'share': round(share, 4), 'L': round(float(lch[0]), 3),
                    'C': round(float(lch[1]), 3), 'h': round(float(lch[2]), 1), 'C_p90': round(c_hi, 3)})
    out.sort(key=lambda d: -d['share'])
    for d in out:
        d['under_ceiling'] = d['C'] <= CEILING
        d['verdict'] = ('tavanın altında' if d['C'] <= CEILING else
                        ('vurgu sınırında (≤ 0,11)' if d['C'] <= ACCENT else 'tavanın üstünde'))
    sat = max(out, key=lambda d: d['C'])
    sl = common.srgb8_to_oklch(common.hex_to_rgb8(SCARF))
    scarf_lab = common.linear_to_oklab(common.srgb_to_linear(np.array(common.hex_to_rgb8(SCARF)) / 255.0))
    sat_lab = common.linear_to_oklab(common.srgb_to_linear(np.array(common.hex_to_rgb8(sat['hex'])) / 255.0))
    dE = float(np.linalg.norm(scarf_lab - sat_lab))
    frac_over = float(w[C > CEILING].sum() / w.sum())
    frac_accent = float(w[C > ACCENT].sum() / w.sum())
    return {
        'swatches': out,
        'saturated': {'hex': sat['hex'], 'C': sat['C'], 'h': sat['h'], 'hue': hue_name(sat['h']), 'share': sat['share'],
                      'dE_to_scarf_922B2F': round(dE, 3), 'scarf_LCh': [round(float(v), 3) for v in sl]},
        'surface_over_ceiling': round(frac_over, 4),
        'surface_over_accent': round(frac_accent, 4),
        'samples': int(len(C)),
        'method': 'area-weighted surface samples of the base-colour texture, k-means (k=%d) in OKLab with chroma weighted x2; swatch = cluster median' % k,
    }
