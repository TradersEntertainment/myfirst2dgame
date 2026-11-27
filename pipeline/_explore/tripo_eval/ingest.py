"""Tripo -> contract asset: research prototype of the ingest, with measurements.

The production ingest is `pipeline/cozykit/ingest.py` (written in parallel by the kit team). This
prototype exists to measure what each step costs and to try the steps the kit does not have yet
(EVALUATION.md section 5 lists them as proposals for the kit):
  - weld seam-split vertices before decimating (Tripo splits every UV seam),
  - size by shoulder height for four-legged animals,
  - roughness / metallic factors from the ORM map's means (not the importer's default value),
  - split metal faces (ORM blue > 0.5) into an `opaque_metal` slot when the ORM map is dropped,
  - bake ambient occlusion (Tripo's ORM red channel is empty, ~1.0 everywhere) either into the base
    colour (factor-only "storybook" files) or into ORM red (full-map "cinematic" files),
  - report what decimation does: silhouette IoU from three views, surface deviation, UV islands.

Only parses the Tripo files (Node + gltf-transform decode, Blender's glTF importer); nothing from
them is executed. Reuses the kit's pure modules read-only (glb, sidecar, validate, profile) and
`materials.slot_material`; the kit is not modified.

usage: python -I ingest.py <jobs.json> [id ...]
jobs.json: a list of jobs:
 {"id": "tpo_tortoise_a", "src": "test_tortoise/image.glb", "asset": "tortoise", "variant": "image",
  "profile": "storybook" | "cinematic", "category": "creature", "layer": "play", "tags": [...],
  "budget": 4000, "texture_px": 512  (or a list [2048, 1024]: one file per size, suffix _<px> after the first),
  "maps": "factors" | "full", "ao": "bake" | "none", "ao_strength": 0.6, "metal_split": true,
  "weld": true, "out": "repo" | "scratch"}
Facing (yaw) and true size come from intent.json via asset / variant unless "yaw" / "size" are given.
"""
import hashlib
import io
import json
import math
import os
import subprocess
import sys
import time
import types

HERE = os.path.dirname(os.path.abspath(__file__))
PIPE = os.path.normpath(os.path.join(HERE, '..', '..'))
REPO = os.path.normpath(os.path.join(PIPE, '..'))
sys.path.insert(0, HERE)
sys.path.insert(0, PIPE)
import bpy
import bmesh
import numpy as np
from mathutils import Matrix
from mathutils.bvhtree import BVHTree
from PIL import Image, ImageDraw

import tcommon as T
from cozykit import glb as glbmod, sidecar as scmod, validate as valmod, vocab
from cozykit import materials as kitmat
from cozykit.export import EXPORT_KW, normalise

SCRATCH = '/tmp/sunturn-tripo-eval2'
OUT_REPO = os.path.join(HERE, 'ingested')
OUT_SCRATCH = os.path.join(SCRATCH, 'ingested')
TEST = T.TEST


# ------------------------------------------------------------------------------------------------
# decode + import
# ------------------------------------------------------------------------------------------------
def decode(src):
    raw = open(src, 'rb').read()
    h = hashlib.sha1(raw).hexdigest()[:16]
    dst = os.path.join(SCRATCH, 'dec_cache', h + '.glb')
    if not os.path.exists(dst):
        os.makedirs(os.path.dirname(dst), exist_ok=True)
        subprocess.run(['node', os.path.join(HERE, 'unpack_meshopt.mjs'), src, dst], check=True, cwd=SCRATCH,
                       stdout=subprocess.DEVNULL)
    return dst, len(raw)


def load(job):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    plain, src_bytes = decode(os.path.join(TEST, job['src']))
    ob = T.import_plain(plain, job['id'])
    ob.data.name = job['id']
    while len(ob.data.uv_layers) > 1:
        ob.data.uv_layers.remove(ob.data.uv_layers[-1])
    for a in list(ob.data.color_attributes):
        ob.data.color_attributes.remove(a)
    return ob, src_bytes


def tris(ob):
    return sum(len(p.vertices) - 2 for p in ob.data.polygons)


def weld(ob):
    lo, hi = T.bounds(ob)
    bm = bmesh.new(); bm.from_mesh(ob.data)
    n0 = len(bm.verts)
    bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=1e-5 * float(max(hi - lo)))
    n1 = len(bm.verts)
    bm.to_mesh(ob.data); bm.free()
    return n0, n1


def decimate(ob, target):
    n = tris(ob)
    if n <= target:
        return n
    ratio = target / n * 0.98
    for _ in range(4):
        mod = ob.modifiers.new('dec', 'DECIMATE')
        mod.decimate_type = 'COLLAPSE'; mod.ratio = ratio; mod.use_collapse_triangulate = True
        dg = bpy.context.evaluated_depsgraph_get()
        me = bpy.data.meshes.new_from_object(ob.evaluated_get(dg))
        ob.modifiers.remove(mod)
        if sum(len(p.vertices) - 2 for p in me.polygons) <= target:
            old = ob.data; name = old.name
            ob.data = me; bpy.data.meshes.remove(old); me.name = name
            break
        bpy.data.meshes.remove(me)
        ratio *= 0.95
    ob.data.shade_smooth()
    ob.data.set_sharp_from_angle(angle=math.radians(60))
    return tris(ob)


def scale_and_pivot(ob, size):
    lo, hi = T.bounds(ob)
    axis, metres = size['axis'], size['metres']
    if axis == 'shoulder':
        cur = T.shoulder_height(ob, lo, hi)
    elif axis == 'height':
        cur = hi[2] - lo[2]
    else:
        cur = max(hi[0] - lo[0], hi[1] - lo[1])
    s = metres / cur
    ob.data.transform(Matrix.Scale(s, 4))
    co = np.empty(len(ob.data.vertices) * 3, np.float32); ob.data.vertices.foreach_get('co', co); co = co.reshape(-1, 3)
    z0 = co[:, 2].min()
    fp = co[co[:, 2] <= z0 + vocab.FOOTPRINT_SLAB_M]
    cx, cy = (fp[:, 0].min() + fp[:, 0].max()) / 2, (fp[:, 1].min() + fp[:, 1].max()) / 2
    ob.data.transform(Matrix.Translation((-cx, -cy, -z0)))
    ob.data.update()
    return s


# ------------------------------------------------------------------------------------------------
# measurements of what decimation does
# ------------------------------------------------------------------------------------------------
def tri_arrays(me):
    me.calc_loop_triangles()
    n = len(me.loop_triangles)
    co = np.empty(len(me.vertices) * 3, np.float32); me.vertices.foreach_get('co', co); co = co.reshape(-1, 3)
    tv = np.empty(n * 3, np.int32); me.loop_triangles.foreach_get('vertices', tv)
    tl = np.empty(n * 3, np.int32); me.loop_triangles.foreach_get('loops', tl)
    uv = np.empty(len(me.loops) * 2, np.float32); me.uv_layers[0].data.foreach_get('uv', uv)
    return co, tv.reshape(-1, 3), tl.reshape(-1, 3), uv.reshape(-1, 2)


def silhouettes(me, lo, hi, R=384):
    co, tv, _, _ = tri_arrays(me)
    out = []
    for a, b in ((0, 2), (1, 2), (0, 1)):          # front (x,z), side (y,z), top (x,y)
        span = max(hi[a] - lo[a], hi[b] - lo[b]) * 1.02
        img = Image.new('1', (R, R), 0); d = ImageDraw.Draw(img)
        P = co[tv]
        u = (P[..., a] - lo[a]) / span * R; v = R - (P[..., b] - lo[b]) / span * R
        for k in range(len(tv)):
            d.polygon([(u[k, 0], v[k, 0]), (u[k, 1], v[k, 1]), (u[k, 2], v[k, 2])], fill=1)
        out.append(np.asarray(img, bool))
    return out


def uv_islands(me):
    bm = bmesh.new(); bm.from_mesh(me)
    uvl = bm.loops.layers.uv.active
    seen = set(); n = 0
    for f in bm.faces:
        if f.index in seen:
            continue
        n += 1
        stack = [f]; seen.add(f.index)
        while stack:
            g = stack.pop()
            for l in g.loops:
                e = l.edge
                for l2 in e.link_loops:
                    h = l2.face
                    if h.index in seen:
                        continue
                    # same UVs at both ends of the shared edge?
                    a1, b1 = l[uvl].uv, l.link_loop_next[uvl].uv
                    a2, b2 = l2.link_loop_next[uvl].uv, l2[uvl].uv
                    if (a1 - a2).length < 1e-5 and (b1 - b2).length < 1e-5:
                        seen.add(h.index); stack.append(h)
    bm.free()
    return n


def uv_stretch(me):
    """Area-weighted spread of texel density (uv area / 3D area): p90/p10. 1 = perfectly even."""
    co, tv, tl, uv = tri_arrays(me)
    P = co[tv]; U = uv[tl]
    a3 = 0.5 * np.linalg.norm(np.cross(P[:, 1] - P[:, 0], P[:, 2] - P[:, 0]), axis=1)
    a2 = 0.5 * np.abs((U[:, 1, 0] - U[:, 0, 0]) * (U[:, 2, 1] - U[:, 0, 1]) - (U[:, 2, 0] - U[:, 0, 0]) * (U[:, 1, 1] - U[:, 0, 1]))
    ok = a3 > 1e-12
    d = np.sqrt(a2[ok] / a3[ok]); w = a3[ok] / a3[ok].sum(); o = np.argsort(d); cw = np.cumsum(w[o])
    p = lambda q: d[o][min(np.searchsorted(cw, q), len(d) - 1)]
    return round(float(p(0.9) / max(p(0.1), 1e-9)), 3), int((a2 < 1e-12).sum())


def deviation(orig_me, ob):
    """Distance from every original vertex to the decimated surface (mm, at true size)."""
    bvh = BVHTree.FromObject(ob, bpy.context.evaluated_depsgraph_get())
    co = np.empty(len(orig_me.vertices) * 3, np.float32); orig_me.vertices.foreach_get('co', co); co = co.reshape(-1, 3)
    d = np.array([bvh.find_nearest(v)[3] for v in co[::max(1, len(co) // 20000)]])
    return round(float(np.mean(d) * 1000), 2), round(float(np.percentile(d, 99) * 1000), 2), round(float(d.max() * 1000), 2)


# ------------------------------------------------------------------------------------------------
# textures
# ------------------------------------------------------------------------------------------------
def img_np(im):
    w, h = im.size
    a = np.empty(w * h * 4, np.float32); im.pixels.foreach_get(a)
    return a.reshape(h, w, 4)            # row 0 = bottom (Blender order)


def face_samples(me, arr, ch):
    """Mean of channel ch of arr at each polygon (corners + centre), and polygon areas."""
    h, w = arr.shape[:2]
    uv = np.empty(len(me.loops) * 2, np.float32); me.uv_layers[0].data.foreach_get('uv', uv); uv = uv.reshape(-1, 2)
    vals = np.zeros(len(me.polygons)); areas = np.zeros(len(me.polygons))
    for i, p in enumerate(me.polygons):
        u = uv[p.loop_start:p.loop_start + p.loop_total]
        pts = np.vstack([u, u.mean(0, keepdims=True)])
        x = np.clip((pts[:, 0] % 1) * w, 0, w - 1).astype(int); y = np.clip((pts[:, 1] % 1) * h, 0, h - 1).astype(int)
        vals[i] = arr[y, x, ch].mean(); areas[i] = p.area
    return vals, areas


def bake_ao(ob, px, distance, samples=24):
    sc = bpy.context.scene
    sc.render.engine = 'CYCLES'; sc.cycles.device = 'CPU'; sc.cycles.samples = samples
    sc.render.threads_mode = 'FIXED'; sc.render.threads = 2
    if sc.world is None:
        sc.world = bpy.data.worlds.new('w')
    sc.world.light_settings.distance = distance
    img = bpy.data.images.new('ao_bake', px, px, float_buffer=False)
    img.colorspace_settings.name = 'Non-Color'
    tmp = bpy.data.materials.new('ao_tmp')
    nt = tmp.node_tree
    n = nt.nodes.new('ShaderNodeTexImage'); n.image = img; nt.nodes.active = n
    saved = [m for m in ob.data.materials]
    ob.data.materials.clear(); ob.data.materials.append(tmp)
    for o in sc.objects:
        o.select_set(o == ob)
    bpy.context.view_layer.objects.active = ob
    bpy.ops.object.bake(type='AO', margin=8, use_clear=True)
    ob.data.materials.clear()
    for m in saved:
        ob.data.materials.append(m)
    bpy.data.materials.remove(tmp)
    a = img_np(img)[..., 0].copy()
    bpy.data.images.remove(img)
    return a[::-1]                        # top row first (PIL order)


def save_jpeg(arr_top_first, path, q, sub=2):
    Image.fromarray(np.clip(arr_top_first * 255 + 0.5, 0, 255).astype(np.uint8)).save(
        path, 'JPEG', quality=q, optimize=True, progressive=False, subsampling=sub)
    return path


# ------------------------------------------------------------------------------------------------
# one job
# ------------------------------------------------------------------------------------------------
def run_job(job):
    t0 = time.time()
    rep = dict(id=job['id'], src=job['src'], profile=job['profile'], maps=job['maps'], ao=job.get('ao', 'none'))
    it = T.INTENT[job['asset']]
    yaw = job.get('yaw', it['yaw'].get(job['variant'], it['yaw'].get('default', 0)))
    size = job.get('size', {'axis': it['axis'], 'metres': it['metres']})
    ob, src_bytes = load(job)
    rep['src_bytes'] = src_bytes
    rep['tris_in'] = tris(ob)
    src_mat = ob.data.materials[0]
    base_img = T.base_image(src_mat)
    orm_img = None; nrm_img = None
    bs = T.principled(src_mat)
    for sock, key in (('Roughness', 'orm'), ('Normal', 'nrm')):
        stack = [l.from_node for l in bs.inputs[sock].links]
        while stack:
            nd = stack.pop()
            if nd.type == 'TEX_IMAGE':
                if key == 'orm':
                    orm_img = nd.image
                else:
                    nrm_img = nd.image
                break
            for i in nd.inputs:
                stack.extend(l.from_node for l in i.links)
    ob.data.transform(Matrix.Rotation(math.radians(yaw), 4, 'Z'))
    if job.get('weld', True):
        rep['verts_before_weld'], rep['verts_after_weld'] = weld(ob)
    # true size first (decimation measured at true size)
    rep['scale'] = round(scale_and_pivot(ob, size), 5)
    orig = ob.data.copy()
    lo, hi = T.bounds(ob)
    rep['uv_islands_in'] = uv_islands(orig)
    rep['uv_stretch_in'], _ = uv_stretch(orig)
    budget = min(job['budget'], int(json.load(open(os.path.join(PIPE, 'cozykit', 'profiles', job['profile'] + '.json')))['budgets'][job['category']]))
    rep['budget'] = budget
    rep['tris_out'] = decimate(ob, budget)
    scale_and_pivot(ob, {'axis': 'height', 'metres': float(T.bounds(ob)[1][2] - T.bounds(ob)[0][2])})  # re-pivot only
    if rep['tris_out'] < rep['tris_in']:
        s0 = silhouettes(orig, lo, hi); s1 = silhouettes(ob.data, lo, hi)
        rep['silhouette_iou_front_side_top'] = [round(float((a & b).sum() / max((a | b).sum(), 1)), 4) for a, b in zip(s0, s1)]
        rep['deviation_mm_mean_p99_max'] = deviation(orig, ob)
        rep['uv_islands_out'] = uv_islands(ob.data)
        rep['uv_stretch_out'], rep['uv_degenerate_tris_out'] = uv_stretch(ob.data)
    bpy.data.meshes.remove(orig)
    # ---- textures -------------------------------------------------------------------------
    base = img_np(base_img)[..., :3][::-1].copy()         # sRGB-encoded floats, top row first
    orm = img_np(orm_img)[..., :3][::-1].copy() if orm_img is not None else None
    nrm = img_np(nrm_img)[..., :3][::-1].copy() if nrm_img is not None else None
    sizes = job['texture_px'] if isinstance(job['texture_px'], list) else [job['texture_px']]
    ao = None
    if job.get('ao') == 'bake':
        ta = time.time()
        ao = bake_ao(ob, max(sizes), distance=0.12 * float(max(hi - lo)))
        rep['ao_seconds'] = round(time.time() - ta, 1)
        rep['ao_mean'] = round(float(ao.mean()), 3)
    # factors from the ORM map (area-weighted over faces), metal split
    slots = ['opaque']
    fac = {}
    if orm is not None:
        orm_bot = orm[::-1]
        r, ar = face_samples(ob.data, orm_bot, 1)
        m, _ = face_samples(ob.data, orm_bot, 2)
        metal_faces = m > 0.5
        share = float(ar[metal_faces].sum() / ar.sum())
        rep['metal_area_share'] = round(share, 4)
        if job['maps'] == 'factors' and job.get('metal_split', True) and share > 0.002:
            slots = ['opaque', 'opaque_metal']
            for i, p in enumerate(ob.data.polygons):
                p.material_index = 1 if metal_faces[i] else 0
            fac['opaque_metal'] = dict(rough=round(float(np.average(r[metal_faces], weights=ar[metal_faces])), 3), metal=1.0)
        nm_ = ~metal_faces if len(slots) == 2 else np.ones_like(metal_faces)
        fac['opaque'] = dict(rough=round(float(np.average(r[nm_], weights=ar[nm_])), 3),
                             metal=0.0 if len(slots) == 2 or share < 0.15 else round(float(np.average(m, weights=ar)), 3))
    else:
        fac['opaque'] = dict(rough=0.8, metal=0.0)
    rep['factors'] = fac
    results = []
    for k, px in enumerate(sizes):
        aid = job['id'] if k == 0 else f"{job['id']}_{px}"
        tdir = os.path.join(SCRATCH, 'ingest_tex', aid); os.makedirs(tdir, exist_ok=True)
        rs = lambda a: np.asarray(Image.fromarray(np.clip(a * 255 + 0.5, 0, 255).astype(np.uint8)).resize((px, px), Image.LANCZOS), np.float32) / 255
        b = rs(base)
        o = None
        if ao is not None:
            aopx = np.asarray(Image.fromarray(np.clip(ao * 255, 0, 255).astype(np.uint8)).resize((px, px), Image.LANCZOS), np.float32) / 255
            if job['maps'] == 'factors':
                st = job.get('ao_strength', 0.6)
                b = b * (1 - st + st * aopx)[..., None]
        files = {}
        files[f'{aid}_base'] = save_jpeg(b, os.path.join(tdir, f'{aid}_base.jpg'), 88)
        if job['maps'] == 'full':
            if orm is not None:
                o = rs(orm)
                if ao is not None:
                    o[..., 0] = aopx
                files[f'{aid}_orm'] = save_jpeg(o, os.path.join(tdir, f'{aid}_orm.jpg'), 90)
            if nrm is not None:
                files[f'{aid}_normal'] = save_jpeg(rs(nrm), os.path.join(tdir, f'{aid}_normal.jpg'), 92, sub=0)
        results.append(export_one(ob, aid, job, slots, fac, files, rep, px, t0))
    return results


def export_one(ob, aid, job, slots, fac, files, rep, px, t0):
    # fresh materials for this size
    for m in list(bpy.data.materials):
        bpy.data.materials.remove(m)
    for im in list(bpy.data.images):
        bpy.data.images.remove(im)
    imgs = {k: kitmat.load_image(p, k, 'sRGB' if k.endswith('_base') else 'Non-Color') for k, p in files.items()}
    ob.data.materials.clear()
    for s in slots:
        f = fac[s]
        full = job['maps'] == 'full'
        ob.data.materials.append(kitmat.slot_material(
            s, image=imgs[f'{aid}_base'], rough=f['rough'], metal=f['metal'],
            normal=imgs.get(f'{aid}_normal') if full else None, orm=imgs.get(f'{aid}_orm') if full else None,
            occlusion=bool(full and job.get('ao') == 'bake')))
    ob.name = aid; ob.data.name = aid
    for o in bpy.context.scene.objects:
        o.select_set(o == ob)
    bpy.context.view_layer.objects.active = ob
    tmp = os.path.join(SCRATCH, 'work', aid + '_export.glb')
    bpy.ops.export_scene.gltf(filepath=tmp, **EXPORT_KW)
    raw = open(tmp, 'rb').read()
    raw, _ = normalise(raw, files)
    out_dir = OUT_REPO if job.get('out') == 'repo' else OUT_SCRATCH
    os.makedirs(out_dir, exist_ok=True)
    path = os.path.join(out_dir, aid + '.glb')
    open(path, 'wb').write(raw)
    a = scmod.analyse(glbmod.read_glb(raw))
    spec = types.SimpleNamespace(profile=job['profile'], id=aid, set=aid.split('_')[0], category=job['category'],
                                 tags=job.get('tags', []), layer=job.get('layer', 'play'), sway='none', budget=rep['budget'],
                                 origin='ground', size_reason=job.get('size_reason'),
                                 notes=f"Tripo {job['src']} ingested by pipeline/_explore/tripo_eval/ingest.py (research prototype)")
    sc = scmod.make_sidecar(spec, path, raw, a, 'previews/_explore/tripo_eval/ingested_overview.jpg',
                            'pipeline/_explore/tripo_eval/ingest_jobs.json',
                            hashlib.sha1(raw).hexdigest(), 'tripo_eval-proto', {})
    open(os.path.join(out_dir, aid + '.asset.json'), 'w').write(scmod.dumps(sc))
    v = valmod.check_file(path)
    r = dict(rep, id=aid, texture_px=px, slots=slots, glb_bytes=len(raw), glb_kb=round(len(raw) / 1024, 1),
             textures={k: os.path.getsize(p) for k, p in files.items()}, path=os.path.relpath(path, REPO) if path.startswith(REPO) else path,
             validate=dict(profile=v.profile, ok=v.ok, errors=v.errors, warnings=v.warnings), seconds=round(time.time() - t0, 1))
    print(json.dumps({k: r[k] for k in ('id', 'tris_in', 'tris_out', 'glb_kb', 'slots', 'seconds')}), 'valid' if v.ok else v.errors)
    return r


def main():
    argv = sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else sys.argv[1:]
    jobs = json.load(open(argv[0]))
    only = set(argv[1:])
    rep_path = os.path.join(SCRATCH, 'ingest_report.json')
    allr = json.load(open(rep_path)) if os.path.exists(rep_path) else {}
    for job in jobs:
        if only and job['id'] not in only:
            continue
        for r in run_job(job):
            allr[r['id']] = r
            json.dump(allr, open(rep_path, 'w'), indent=1, default=float)
    print('report', rep_path)


if __name__ == '__main__':
    main()
