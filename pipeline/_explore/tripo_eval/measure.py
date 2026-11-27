"""Measure decoded Tripo GLBs (plain glTF, decoded by unpack_meshopt.mjs).

Only parses the files (Blender's glTF importer + numpy); nothing from them is executed.

usage: python -I measure.py <out_dir> <name=decoded.glb> [...]
writes <out_dir>/<name>.json, <name>_uv.jpg (UV wireframe over the base colour),
<name>_maps.jpg (base colour | roughness | metallic | AO | normal) and prints a summary line.

Numbers:
- triangles / vertices as stored (vertices are split at UV and normal seams).
- welded vertices: positions merged at 1e-5 of the model size; topology is measured on that.
- components: connected face sets on the welded mesh (separate shells: is the lantern fused?).
- boundary edges / boundary loops (holes), non-manifold edges (more than two faces).
- UV islands: faces joined across an edge only where both faces store the same UVs.
- UV coverage: fraction of the 0-1 square covered (raster at 1024), UV overlap ratio
  (sum of UV triangle areas / covered area; 1.0 means no overlap).
- texel density at true size: px per metre for the 2048 map and for 512 / 1024 after downsizing
  (median over area, and the 10-90 % spread, which says how evenly the texture is spent).
- base colour: mean luminance of upward-facing vs downward-facing faces (a top-light gradient,
  which our style wants painted in), and the share of near-white / near-black texels.
- ORM: mean and spread of roughness and metallic (what the factor replacement must pick).
"""
import json
import math
import os
import sys

import bpy
import numpy as np
from PIL import Image, ImageDraw

TRUE_SIZE = {   # set 2 (new direction)
    'v2_woman': ('height', 1.68), 'v2_tortoise': ('length', 0.30), 'v2_house_front': ('height', 7.0),
    'v2_wall_lantern': ('height', 0.9), 'v2_workshop_door': ('height', 2.6), 'v2_street_cat': ('height', 0.32),
    'v2_astrolabe': ('height', 0.22), 'v2_plane_tree': ('height', 9.0), 'v2_flower_pots': ('height', 0.7),
    'v2_fountain': ('height', 2.0),   # metres along the named axis of the *true* object (see EVALUATION.md)
    'tortoise': ('length', 0.38), 'rooster': ('height', 0.45), 'cat_loaf': ('length', 0.45),
    'donkey': ('height', 1.55), 'chimney_house': ('height', 9.0), 'fountain': ('height', 2.0),
}


def import_glb(path):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.gltf(filepath=path)
    meshes = [o for o in bpy.data.objects if o.type == 'MESH']
    return meshes


def node_image(mat, socket_name):
    nt = mat.node_tree
    bs = next(n for n in nt.nodes if n.type == 'BSDF_PRINCIPLED')
    sock = bs.inputs[socket_name]
    seen = set()
    stack = [l.from_node for l in sock.links]
    while stack:
        n = stack.pop()
        if n in seen:
            continue
        seen.add(n)
        if n.type == 'TEX_IMAGE':
            return n.image
        for i in n.inputs:
            stack.extend(l.from_node for l in i.links)
    return None


def img_array(im):
    w, h = im.size
    a = np.empty(w * h * 4, np.float32)
    im.pixels.foreach_get(a)
    return a.reshape(h, w, 4)[::-1]  # top row first


def srgb_to_lin(c):
    return np.where(c <= 0.04045, c / 12.92, ((c + 0.055) / 1.055) ** 2.4)


def measure(name, path, out_dir):
    meshes = import_glb(path)
    res = dict(name=name, file=path, mesh_objects=len(meshes))
    ob = meshes[0]
    me = ob.data
    M = np.array(ob.matrix_world)
    n_v = len(me.vertices)
    co = np.empty(n_v * 3, np.float32); me.vertices.foreach_get('co', co); co = co.reshape(-1, 3)
    co = co @ M[:3, :3].T + M[:3, 3]
    me.calc_loop_triangles()
    nt = len(me.loop_triangles)
    tri_v = np.empty(nt * 3, np.int32); me.loop_triangles.foreach_get('vertices', tri_v); tri_v = tri_v.reshape(-1, 3)
    tri_l = np.empty(nt * 3, np.int32); me.loop_triangles.foreach_get('loops', tri_l); tri_l = tri_l.reshape(-1, 3)
    uv = np.empty(len(me.loops) * 2, np.float32); me.uv_layers[0].data.foreach_get('uv', uv); uv = uv.reshape(-1, 2)
    res.update(triangles=nt, vertices=n_v, materials=[m.name for m in me.materials],
               uv_layers=len(me.uv_layers), color_attributes=len(me.color_attributes))
    lo, hi = co.min(0), co.max(0)
    size = hi - lo
    res['bbox_blender'] = dict(min=lo.round(4).tolist(), max=hi.round(4).tolist(), size=size.round(4).tolist())
    # weld positions
    eps = 1e-5 * float(size.max())
    q = np.round(co / eps).astype(np.int64)
    _, weld = np.unique(q, axis=0, return_inverse=True)
    weld = weld.ravel()
    res['welded_vertices'] = int(weld.max() + 1)
    tw = weld[tri_v]
    # edges
    e = np.concatenate([tw[:, [0, 1]], tw[:, [1, 2]], tw[:, [2, 0]]])
    ef = np.concatenate([np.arange(nt)] * 3)
    el = np.concatenate([tri_l[:, [0, 1]], tri_l[:, [1, 2]], tri_l[:, [2, 0]]])
    es = np.sort(e, axis=1)
    key = es[:, 0].astype(np.int64) * (weld.max() + 1) + es[:, 1]
    order = np.argsort(key, kind='stable')
    ks = key[order]
    uniq, start, counts = np.unique(ks, return_index=True, return_counts=True)
    res['edges'] = int(len(uniq))
    res['boundary_edges'] = int((counts == 1).sum())
    res['nonmanifold_edges'] = int((counts > 2).sum())
    degenerate = int(((tw[:, 0] == tw[:, 1]) | (tw[:, 1] == tw[:, 2]) | (tw[:, 0] == tw[:, 2])).sum())
    res['degenerate_tris'] = degenerate
    # union-find helpers
    from scipy.sparse import coo_matrix
    from scipy.sparse.csgraph import connected_components

    def components(pairs, n):
        if len(pairs) == 0:
            return n, np.arange(n)
        g = coo_matrix((np.ones(len(pairs)), (pairs[:, 0], pairs[:, 1])), shape=(n, n))
        return connected_components(g, directed=False)
    # geometry components: faces sharing a welded edge
    pairs = []
    uvpairs = []
    for s, c in zip(start[counts >= 2], counts[counts >= 2]):
        idx = order[s:s + c]
        f0 = ef[idx[0]]
        for j in idx[1:]:
            pairs.append((f0, ef[j]))
    pairs = np.array(pairs, np.int64)
    ncomp, lab = components(pairs, nt)
    res['components'] = int(ncomp)
    cs = np.bincount(lab)
    res['component_tris_top'] = [int(c) for c in np.sort(cs)[::-1][:8]]
    res['components_under_50_tris'] = int((cs < 50).sum())
    # holes: connected loops of boundary edges
    be = uniq[counts == 1]
    nW = weld.max() + 1
    if len(be):
        bp = np.stack([be // nW, be % nW], 1)
        vids, bpi = np.unique(bp, return_inverse=True)
        nl, _ = components(bpi.reshape(-1, 2), len(vids))
        res['boundary_loops'] = int(nl)
    else:
        res['boundary_loops'] = 0
    # UV islands: join faces across an edge only if UVs match at both welded endpoints
    loops_v = np.empty(len(me.loops), np.int32); me.loops.foreach_get('vertex_index', loops_v)
    lw = weld[loops_v]
    uvq = np.round(uv * 1e5).astype(np.int64)
    # for each half edge: (welded a, welded b) sorted, uv at a, uv at b in sorted order
    la, lb = el[:, 0], el[:, 1]
    wa, wb = lw[la], lw[lb]
    swap = wa > wb
    first = np.where(swap, lb, la); second = np.where(swap, la, lb)
    k2 = np.stack([np.minimum(wa, wb), np.maximum(wa, wb), uvq[first, 0], uvq[first, 1], uvq[second, 0], uvq[second, 1]], 1)
    _, inv2, c2 = np.unique(k2, axis=0, return_inverse=True, return_counts=True)
    inv2 = inv2.ravel()
    o2 = np.argsort(inv2, kind='stable')
    s2 = np.concatenate([[0], np.cumsum(c2)[:-1]])
    up = []
    for s, c in zip(s2[c2 >= 2], c2[c2 >= 2]):
        idx = o2[s:s + c]
        for j in idx[1:]:
            up.append((ef[idx[0]], ef[j]))
    up = np.array(up, np.int64)
    nisl, ilab = components(up, nt)
    res['uv_islands'] = int(nisl)
    isz = np.bincount(ilab)
    res['uv_islands_under_4_tris'] = int((isz < 4).sum())
    # UV seam length ratio: edges that are geometric-interior but uv-split
    # areas
    P = co[tri_v]
    a3 = 0.5 * np.linalg.norm(np.cross(P[:, 1] - P[:, 0], P[:, 2] - P[:, 0]), axis=1)
    U = uv[tri_l]
    a2 = 0.5 * np.abs((U[:, 1, 0] - U[:, 0, 0]) * (U[:, 2, 1] - U[:, 0, 1]) - (U[:, 2, 0] - U[:, 0, 0]) * (U[:, 1, 1] - U[:, 0, 1]))
    # coverage raster
    R = 1024
    mask = Image.new('L', (R, R), 0)
    d = ImageDraw.Draw(mask)
    for t in U:
        d.polygon([(float(x) * R, (1 - float(y)) * R) for x, y in t], fill=255)
    cov = (np.asarray(mask) > 0).mean()
    res['uv_coverage'] = round(float(cov), 3)
    res['uv_area_sum'] = round(float(a2.sum()), 3)
    res['uv_overlap_ratio'] = round(float(a2.sum() / max(cov, 1e-6)), 3)
    # true-size scale
    key_asset = name.split('__')[0]
    axis, metres = TRUE_SIZE.get(key_asset, ('height', 1.0))
    if axis == 'height':
        s = metres / float(size[2])
    else:
        s = metres / float(max(size[0], size[1]))
    res['true_scale'] = round(s, 4)
    res['true_size_m'] = (size * s).round(3).tolist()
    surf = a3.sum() * s * s
    res['surface_m2_true'] = round(float(surf), 4)
    ok = a3 > 0
    dens = np.sqrt(a2[ok] / (a3[ok] * s * s))  # uv units per metre
    w = a3[ok] / a3[ok].sum()
    o = np.argsort(dens); cw = np.cumsum(w[o])
    def pct(p):
        return float(dens[o][np.searchsorted(cw, p)])
    for T in (2048, 1024, 512):
        res[f'texel_px_per_m_{T}'] = dict(p10=round(pct(0.1) * T), median=round(pct(0.5) * T), p90=round(pct(0.9) * T))
    # textures
    mat = me.materials[0]
    tex = {}
    imgs = {}
    for sock in ('Base Color', 'Roughness', 'Metallic', 'Normal'):
        im = node_image(mat, sock)
        if im is not None:
            tex[sock] = dict(name=im.name, size=list(im.size), colorspace=im.colorspace_settings.name,
                             file_format=im.file_format)
            imgs[sock] = im
    res['textures'] = tex
    # occlusion: the importer keeps it in a group node, find any other image
    others = [i for i in bpy.data.images if i not in imgs.values()]
    res['other_images'] = [i.name for i in others]
    bc = img_array(imgs['Base Color'])[..., :3]
    H, W = bc.shape[:2]
    lum = 0.2126 * bc[..., 0] + 0.7152 * bc[..., 1] + 0.0722 * bc[..., 2]   # sRGB-encoded
    res['basecolor'] = dict(mean_rgb=bc.reshape(-1, 3)[np.asarray(mask.resize((W, H))).reshape(-1) > 0].mean(0).round(3).tolist(),
                            near_white=round(float((lum > 0.92).mean()), 4),
                            near_black=round(float((lum < 0.06).mean()), 4))
    # luminance by facing: sample base colour at triangle centroids
    cuv = U.mean(1)
    px = np.clip((cuv[:, 0] % 1) * W, 0, W - 1).astype(int); py = np.clip((1 - cuv[:, 1] % 1) * H, 0, H - 1).astype(int)
    fl = lum[py, px]
    fn = np.cross(P[:, 1] - P[:, 0], P[:, 2] - P[:, 0]); fn /= np.linalg.norm(fn, axis=1, keepdims=True) + 1e-12
    up_m = fn[:, 2] > 0.5; dn_m = fn[:, 2] < -0.5; sd_m = np.abs(fn[:, 2]) < 0.3
    def wmean(m):
        return round(float((fl[m] * a3[m]).sum() / max(a3[m].sum(), 1e-12)), 3) if m.any() else None
    zc = P[:, :, 2].mean(1); zr = (zc - lo[2]) / max(size[2], 1e-9)
    res['lum_by_facing'] = dict(up=wmean(up_m), side=wmean(sd_m), down=wmean(dn_m),
                                side_top_third=wmean(sd_m & (zr > 0.66)), side_bottom_third=wmean(sd_m & (zr < 0.33)))
    # roughness / metallic channels
    orm = None
    if 'Roughness' in imgs:
        orm = img_array(imgs['Roughness'])
        cm = np.asarray(mask.resize((orm.shape[1], orm.shape[0]))) > 0
        r = orm[..., 1][cm]; m = orm[..., 2][cm]; ao = orm[..., 0][cm]
        res['orm'] = dict(rough_mean=round(float(r.mean()), 3), rough_p10=round(float(np.percentile(r, 10)), 3),
                          rough_p90=round(float(np.percentile(r, 90)), 3), metal_mean=round(float(m.mean()), 3),
                          metal_share_over_0_5=round(float((m > 0.5).mean()), 4), ao_mean=round(float(ao.mean()), 3),
                          ao_p10=round(float(np.percentile(ao, 10)), 3))
    # pictures: UV wireframe over base colour, maps strip
    base = Image.fromarray((np.clip(bc, 0, 1) * 255).astype(np.uint8)).resize((1024, 1024))
    dd = ImageDraw.Draw(base)
    step = max(1, nt // 30000)
    for t in U[::step]:
        dd.polygon([(float(x) * 1024, (1 - float(y)) * 1024) for x, y in t], outline=(255, 0, 255))
    base.save(os.path.join(out_dir, f'{name}_uv.jpg'), quality=85)
    strip = [Image.fromarray((np.clip(bc, 0, 1) * 255).astype(np.uint8)).resize((400, 400))]
    if orm is not None:
        for ch in (1, 2, 0):
            strip.append(Image.fromarray((np.clip(orm[..., ch], 0, 1) * 255).astype(np.uint8)).convert('RGB').resize((400, 400)))
    if 'Normal' in imgs:
        nm = img_array(imgs['Normal'])[..., :3]
        strip.append(Image.fromarray((np.clip(nm, 0, 1) * 255).astype(np.uint8)).resize((400, 400)))
    sheet = Image.new('RGB', (400 * len(strip), 400))
    for i, im in enumerate(strip):
        sheet.paste(im, (400 * i, 0))
    sheet.save(os.path.join(out_dir, f'{name}_maps.jpg'), quality=85)
    with open(os.path.join(out_dir, f'{name}.json'), 'w') as f:
        json.dump(res, f, indent=1)
    return res


def main():
    argv = sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else sys.argv[1:]
    out_dir = argv[0]
    os.makedirs(out_dir, exist_ok=True)
    for a in argv[1:]:
        name, path = a.split('=', 1)
        r = measure(name, path, out_dir)
        print(name, 'tris', r['triangles'], 'v', r['vertices'], 'weld', r['welded_vertices'], 'comp', r['components'],
              'bnd', r['boundary_edges'], 'nm', r['nonmanifold_edges'], 'isl', r['uv_islands'], 'cov', r['uv_coverage'],
              'ovl', r['uv_overlap_ratio'], 'px/m512', r['texel_px_per_m_512'], 'true', r['true_size_m'])


if __name__ == '__main__':
    main()
