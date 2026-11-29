"""rig_extras.py - body stage 1, item 4: the coat skirt's bones (and a free braid's chain), by rule, on any rigged figure.

    nice -n 10 /opt/sunturn/venv/bin/python pipeline/body/rig_extras.py [--tag h1] [--no-export] [--no-picture]

In:  <WORK>/<tag>.blend and <WORK>/<tag>_rest.json (wear.py rest: the generator's figure in metres, its 80 bones).
Out: pipeline/body/rest_<tag>.json   the rest file (the 80 bones unchanged and first, the extras appended; "skirt" and
                                     "hair" blocks when she has them): what the lab's measures, the C++ solve and the
                                     skirt's springs read;
     <WORK>/<tag>_rig.blend          the figure with the extra bones and the skirt re-weighted (wear.py render uses it);
     pipeline/body/out/<tag>/        <tag>_body.glb (textures 2048 px, under 8 MB) and manifest.json (every bone's name,
                                     parent, rest head and rest rotation, scene and Unreal axes) for the engine's stage;
     previews/character/body/stage1_weights_<tag>.png   the weights, front / side / back.

THE SKIRT, BY RULE (a fused mesh: the generator gives one shell, coat and trousers joined):
1. Every vertex below the belt (the hip joints + 6 cm) whose generator weights belong to the pelvis and legs (not the
   arms, not the spine above spine_01) is measured by its distance d from the nearer leg's axis (hip -> knee -> ankle).
2. Trouser and skirt are the two clusters of d (Otsu's threshold on its histogram): the trousers hug the leg axes
   (d ~ 0.06-0.10 m on h1), the skirt stands off them (d > 0.13).
3. It IS a skirt only if the outer cluster passes BETWEEN the legs (within 4 cm of the middle, side to side), in front
   of or behind them (a coat open in front: behind only), at least 12 cm below the crotch: trousers never have
   geometry there. A figure without
   (a short jacket, a waistcoat) fails this and passes through untouched: no skirt bones, no "skirt" block.
4. The outer cluster is cleaned by its edges (a vertex takes the majority of its neighbours, three passes: the coat's
   front edges folded inward stay coat). The hem is its lowest vertex. How MUCH of a vertex is skirt is soft: the
   distance within 2 cm of the threshold, and everything of the band from the crotch up (the coat over the hips: no
   seam where it hugs a hip), smoothed over the edges; its weights are that share of the skirt's and the rest of the
   generator's own.
5. Eight chains at 45 degrees round her hip midpoint (0 her forward, 90 her left), three bones each from the belt to
   the hem, laid 1 cm inside the shell (the 75th percentile of the radius of the skirt's vertices at that angle and height), parented
   to the pelvis, never to the thighs. Each skirt vertex: the two nearest chains by angle, the two nearest bones along
   the chain by height; blended into the pelvis over the top 6 cm. The legs keep the generator's weights.
THE BRAID, BY RULE: vertices weighted to the head or the neck that hang behind the neck and lower than 8 cm under the
shoulders are free hair (a braid, a ponytail). If there are more than 150 of them, a chain of four bones from the nape
to their lowest point is made (parented to the head) and they are weighted along it by height; a bun (h1) has none.
"""
import argparse
import json
import math
import os
import sys

import bpy
import numpy as np
from mathutils import Matrix, Vector

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import figure  # noqa: E402
from wear import S, m3_scene  # noqa: E402

PICTURES = os.path.join(figure.REPO, 'previews', 'character', 'body')
LEG_GROUPS = ('pelvis', 'spine_01', 'thigh_l', 'thigh_r', 'calf_l', 'calf_r', 'thigh_twist_01_l', 'thigh_twist_02_l',
              'thigh_twist_01_r', 'thigh_twist_02_r', 'calf_twist_01_l', 'calf_twist_02_l', 'calf_twist_01_r', 'calf_twist_02_r',
              'root')
N_CHAINS = 8
N_BONES = 3


def otsu(values, bins=128):
    h, edges = np.histogram(values, bins=bins)
    mids = 0.5 * (edges[1:] + edges[:-1])
    w0 = np.cumsum(h)
    w1 = w0[-1] - w0
    m0 = np.cumsum(h * mids)
    mu0 = m0 / np.maximum(w0, 1)
    mu1 = (m0[-1] - m0) / np.maximum(w1, 1)
    between = w0 * w1 * (mu0 - mu1) ** 2
    return float(mids[int(np.argmax(between))])


def seg_dist(p, a, b):
    """distance of points p (n, 3) from the segment a-b"""
    ab = b - a
    t = np.clip(((p - a) @ ab) / max(float(ab @ ab), 1e-12), 0.0, 1.0)
    q = a[None, :] + t[:, None] * ab[None, :]
    return np.linalg.norm(p - q, axis=1)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--tag', default=figure.TAG)
    ap.add_argument('--no-export', action='store_true')
    ap.add_argument('--no-picture', action='store_true')
    args = ap.parse_args(sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else sys.argv[1:])
    tag = args.tag
    with open(os.path.join(figure.WORK, tag + '_rest.json')) as f:
        rest = json.load(f)
    bpy.ops.wm.open_mainfile(filepath=os.path.join(figure.WORK, tag + '.blend'))
    arm = bpy.data.objects['rig']
    body = bpy.data.objects['body']
    me = body.data
    hb = {b['name']: np.array(b['head']) for b in rest['bones']}          # scene space
    hip_h = rest['hip_h']
    hip_mid = 0.5 * (hb['thigh_l'] + hb['thigh_r'])
    co = np.array([S(body.matrix_world @ v.co) for v in me.vertices])     # scene space
    nv = len(co)
    names = [g.name for g in body.vertex_groups]
    W = np.zeros((nv, len(names)), np.float32)
    for v in me.vertices:
        for g in v.groups:
            W[v.index, g.group] = g.weight
    leg_cols = [i for i, n in enumerate(names) if n in LEG_GROUPS]
    leg_share = W[:, leg_cols].sum(axis=1) / np.maximum(W.sum(axis=1), 1e-9)
    edges = np.array([e.vertices[:] for e in me.edges])
    report = {'tag': tag, 'vertices': nv}

    # ---------------------------------------------------------------- the skirt
    y_top = hip_h + 0.06
    band = (co[:, 1] < y_top) & (co[:, 1] > 0.05) & (leg_share > 0.9)
    d = np.minimum.reduce([seg_dist(co, hb['thigh_' + s], hb['calf_' + s]) for s in 'lr'] +
                          [seg_dist(co, hb['calf_' + s], hb['foot_' + s]) for s in 'lr'])
    thr = otsu(d[band]) if band.sum() > 100 else 1e9
    outer = band & (d > thr)
    # clean by the edges: the majority of a vertex's neighbours (three passes), only inside the band
    for _ in range(3):
        votes = np.zeros(nv)
        count = np.zeros(nv)
        np.add.at(votes, edges[:, 0], outer[edges[:, 1]])
        np.add.at(votes, edges[:, 1], outer[edges[:, 0]])
        np.add.at(count, edges[:, 0], 1)
        np.add.at(count, edges[:, 1], 1)
        outer = band & np.where(count > 0, votes / np.maximum(count, 1) > 0.5, outer)
    crotch = hip_h - 0.12
    lat = co[:, 2] - hip_mid[2]
    between = outer & (np.abs(lat) < 0.04) & (co[:, 1] < crotch - 0.12)
    front = int((between & (co[:, 0] > hip_mid[0])).sum())
    back = int((between & (co[:, 0] < hip_mid[0])).sum())
    has_skirt = front >= 5 or back >= 5         # (a coat open in front has its skirt between the legs behind only)
    report['skirt_rule'] = {'otsu_threshold_m': round(thr, 4), 'outer_vertices': int(outer.sum()), 'between_legs_front': front,
                            'between_legs_back': back, 'crotch_y': round(crotch, 4), 'band_vertices': int(band.sum())}
    extra = []            # (name, parent name, head scene, tail scene)
    skirt_block = None
    skirt_w = {}          # vertex -> {group: weight}
    if has_skirt:
        S_idx = np.where(outer)[0]
        y_hem = float(co[S_idx, 1].min())
        rel = co[S_idx] - hip_mid
        ang = np.degrees(np.arctan2(rel[:, 2], rel[:, 0])) % 360.0          # 0 forward (+x), 90 her left (+z)
        rad = np.hypot(rel[:, 0], rel[:, 2])
        ys = [y_top - j * (y_top - y_hem) / N_BONES for j in range(N_BONES + 1)]
        chains = []
        for c in range(N_CHAINS):
            a = c * 45.0
            da = np.abs((ang - a + 180.0) % 360.0 - 180.0)
            pts = []
            for j, y in enumerate(ys):
                sel = (da < 22.5) & (np.abs(co[S_idx, 1] - y) < 0.04)
                if sel.sum() < 3:
                    sel = (da < 45.0) & (np.abs(co[S_idx, 1] - y) < 0.08)
                if sel.sum() < 3:          # (at the belt the shell may be the torso's: its radius from all of it)
                    sel = np.abs(co[S_idx, 1] - y) < 0.08
                r = float(np.percentile(rad[sel], 75)) - 0.01 if sel.sum() else 0.15   # (the outer shell, not a fold inside it)
                pts.append([float(hip_mid[0] + math.cos(math.radians(a)) * r), float(y), float(hip_mid[2] + math.sin(math.radians(a)) * r)])
            chains.append({'angle_deg': a, 'bones': ['skirt_%d_%d' % (c, j + 1) for j in range(N_BONES)], 'points': pts})
            for j in range(N_BONES):
                extra.append(('skirt_%d_%d' % (c, j + 1), 'pelvis' if j == 0 else 'skirt_%d_%d' % (c, j), pts[j], pts[j + 1]))
        # how much of each vertex is skirt: soft at the border (the distance within 2 cm of the threshold), and all of
        # the band from the crotch up (there the coat covers the hips; no seam between generator- and skirt-weighted
        # vertices where the coat hugs the hip), smoothed over the edges (three passes)
        def smooth(a0, a1, x):
            t = np.clip((x - a0) / (a1 - a0), 0.0, 1.0)
            return t * t * (3.0 - 2.0 * t)
        band = band & (co[:, 1] >= y_hem - 0.005)          # (never below the hem: the calves are trousers)
        soft = band * np.maximum(smooth(thr - 0.02, thr + 0.02, d), smooth(crotch - 0.10, crotch + 0.02, co[:, 1]))
        for _ in range(3):
            acc = soft.copy()
            cnt = np.ones(nv)
            np.add.at(acc, edges[:, 0], soft[edges[:, 1]])
            np.add.at(acc, edges[:, 1], soft[edges[:, 0]])
            np.add.at(cnt, edges[:, 0], 1)
            np.add.at(cnt, edges[:, 1], 1)
            soft = band * (acc / cnt)
        R_idx = np.where(soft > 0.01)[0]
        relr = co[R_idx] - hip_mid
        angr = np.degrees(np.arctan2(relr[:, 2], relr[:, 0])) % 360.0
        # weights: two nearest chains by angle, two nearest bones by height, the pelvis over the top 6 cm; mixed with
        # the generator's own by how much of the vertex is skirt
        for k, vi in enumerate(R_idx):
            a = angr[k] / 45.0
            c0 = int(math.floor(a)) % N_CHAINS
            c1 = (c0 + 1) % N_CHAINS
            fa = a - math.floor(a)
            t = (y_top - co[vi, 1]) / max(y_top - y_hem, 1e-6) * N_BONES - 0.5      # bone centres at 0, 1, 2
            t = min(max(t, 0.0), N_BONES - 1.0)
            j0 = int(math.floor(t))
            j1 = min(j0 + 1, N_BONES - 1)
            fj = t - j0
            top = min(max((y_top - co[vi, 1]) / 0.06, 0.0), 1.0)                     # 0 at the belt .. 1 6 cm under it
            ws = {}
            for cc, wa in ((c0, 1.0 - fa), (c1, fa)):
                for jj, wj in ((j0, 1.0 - fj), (j1, fj)):
                    key = 'skirt_%d_%d' % (cc, jj + 1)
                    ws[key] = ws.get(key, 0.0) + wa * wj * top
            if top < 1.0:
                ws['pelvis'] = ws.get('pelvis', 0.0) + (1.0 - top)
            sv = float(soft[vi])
            mix = {g: w * sv for g, w in ws.items()}
            gen = W[vi]
            gt = float(gen.sum())
            if sv < 1.0 and gt > 0.0:
                for gi in np.nonzero(gen)[0]:
                    mix[names[gi]] = mix.get(names[gi], 0.0) + (1.0 - sv) * float(gen[gi]) / gt
            skirt_w[int(vi)] = mix
        skirt_block = {'chains': chains, 'thigh_radius': round(float(np.percentile(d[band & ~outer & (co[:, 1] > crotch - 0.25)], 90)), 4)
                       if (band & ~outer).sum() > 20 else 0.09,
                       'rule': 'otsu on the distance from the leg axes; the outer cluster passes between the legs (front or back)'}
        report['skirt'] = {'vertices_reweighted': len(skirt_w), 'vertices_all_skirt': int((soft > 0.99).sum()), 'hem_y': round(y_hem, 4), 'belt_y': round(y_top, 4),
                           'thigh_radius': skirt_block['thigh_radius']}

    # ---------------------------------------------------------------- free hair
    head_cols = [i for i, n in enumerate(names) if n in ('head', 'neck_01', 'neck_02')]
    head_share = W[:, head_cols].sum(axis=1) / np.maximum(W.sum(axis=1), 1e-9)
    sh_y = 0.5 * (hb['upperarm_l'][1] + hb['upperarm_r'][1])
    hair = (head_share > 0.6) & (co[:, 1] < sh_y - 0.08) & (co[:, 0] < hb['neck_01'][0] - 0.03)
    report['hair_rule'] = {'free_hair_vertices': int(hair.sum())}
    hair_block = None
    hair_w = {}
    if hair.sum() > 150:
        H = np.where(hair)[0]
        top = hb['neck_02'] + np.array([-0.06, 0.0, 0.0])
        low = co[H][np.argmin(co[H, 1])]
        pts = [list(map(float, top + (low - top) * (k / 4.0))) for k in range(5)]
        names_h = ['braid_%02d' % (k + 1) for k in range(4)]
        for k in range(4):
            extra.append((names_h[k], 'head' if k == 0 else names_h[k - 1], pts[k], pts[k + 1]))
        for vi in H:
            t = (top[1] - co[vi, 1]) / max(top[1] - low[1], 1e-6) * 4.0 - 0.5
            t = min(max(t, 0.0), 3.0)
            j0 = int(math.floor(t))
            j1 = min(j0 + 1, 3)
            f = t - j0
            hair_w[int(vi)] = {names_h[j0]: 1.0 - f, names_h[j1]: hair_w.get(int(vi), {}).get(names_h[j1], 0.0) + f}
        hair_block = {'bones': names_h}
        report['hair'] = {'vertices_reweighted': len(hair_w)}

    # ---------------------------------------------------------------- the bones in Blender
    bpy.context.view_layer.objects.active = arm
    bpy.ops.object.mode_set(mode='EDIT')
    for name, parent, h, t in extra:
        eb = arm.data.edit_bones.new(name)
        eb.head = Vector(S(h))
        eb.tail = Vector(S(t))
        eb.parent = arm.data.edit_bones[parent]
        eb.use_connect = False
        if name.startswith('skirt'):
            out = Vector(S((t[0] - hip_mid[0], 0.0, t[2] - hip_mid[2])))
            eb.align_roll(out)                 # its Z outward from her
        else:
            eb.align_roll(Vector((-1.0, 0.0, 0.0)))
    bpy.ops.object.mode_set(mode='OBJECT')
    for vi, ws in list(skirt_w.items()) + list(hair_w.items()):
        for g in list(me.vertices[vi].groups):
            body.vertex_groups[g.group].remove([vi])
        tot = sum(ws.values())
        for gname, w in ws.items():
            if w <= 1e-4:
                continue
            vg = body.vertex_groups.get(gname) or body.vertex_groups.new(name=gname)
            vg.add([vi], w / tot, 'REPLACE')
    bpy.ops.wm.save_as_mainfile(filepath=os.path.join(figure.WORK, tag + '_rig.blend'))

    # ---------------------------------------------------------------- the rest file (80 first, extras after)
    out = dict(rest)
    out['bones'] = list(rest['bones'])
    index = {b['name']: i for i, b in enumerate(out['bones'])}
    for name, parent, h, t in extra:
        b = arm.data.bones[name]
        index[name] = len(out['bones'])
        out['bones'].append({'name': name, 'parent': index[parent], 'head': [round(c, 6) for c in S(b.head_local)],
                             'rot': [round(c, 7) for c in m3_scene(b.matrix_local.to_3x3())]})
    if skirt_block:
        for ch in skirt_block['chains']:
            ch['points'] = [[round(c, 6) for c in p] for p in ch['points']]
        out['skirt'] = skirt_block
    if hair_block:
        out['hair'] = hair_block
    out['extras'] = report
    rest_out = figure.rest_path(tag)
    with open(rest_out, 'w') as f:
        json.dump(out, f, indent=1)
    print('[rig_extras] rest written:', rest_out, json.dumps(report), flush=True)

    # ---------------------------------------------------------------- the engine's body and its manifest
    if not args.no_export:
        od = os.path.join(figure.OUT, tag)
        os.makedirs(od, exist_ok=True)
        for im in bpy.data.images:
            if im.size[0] > 2048:
                im.scale(2048, 2048)
        for o in bpy.data.objects:
            o.select_set(o in (arm, body))
        glb = os.path.join(od, tag + '_body.glb')
        bpy.ops.export_scene.gltf(filepath=glb, use_selection=True, export_format='GLB', export_image_format='JPEG',
                                  export_jpeg_quality=85, export_skins=True, export_animations=False, export_yup=True)
        M = ((1, 0, 0), (0, 0, -1), (0, 1, 0))

        def unreal(p):
            return [round(100.0 * sum(M[i][k] * p[k] for k in range(3)), 4) for i in range(3)]
        man = {'tag': tag, 'glb': os.path.basename(glb), 'bytes': os.path.getsize(glb), 'source': rest.get('source'),
               'height_m': rest.get('height'), 'scene_axes': 'metres, +X right (her forward at rest), +Y up, +Z into the screen (her left)',
               'unreal_axes': 'Unreal = 100 (x, -z, y) cm; a rotation r becomes M r M^T',
               'glb_axes': 'glTF: +Y up, metres (the exporter\'s +Y up from Blender\'s +Z up)',
               'bones': [{'name': b['name'], 'parent': out['bones'][b['parent']]['name'] if b['parent'] >= 0 else None, 'head': b['head'],
                          'rot': b['rot'], 'head_unreal_cm': unreal(b['head'])} for b in out['bones']],
               'skirt': bool(skirt_block), 'hair': bool(hair_block), 'extras': report}
        with open(os.path.join(od, 'manifest.json'), 'w') as f:
            json.dump(man, f, indent=1)
        print('[rig_extras] exported', glb, os.path.getsize(glb), 'bytes', flush=True)

    # ---------------------------------------------------------------- the weights picture
    if not args.no_picture:
        picture(body, arm, tag, skirt_w, hair_w, outer, report)


def picture(body, arm, tag, skirt_w, hair_w, outer, report):
    """Front, side and back of the rest figure: each skirt vertex in its chain's hue, darker down the chain; free hair
    in yellow; the trousers kept on the generator's leg weights in grey-blue; the rest of her pale grey."""
    me = body.data
    col = me.color_attributes.new('wt', 'FLOAT_COLOR', 'POINT')
    rgb = np.tile(np.array([0.55, 0.55, 0.55, 1.0]), (len(me.vertices), 1))
    rgb[np.where(~outer)[0]] = [0.55, 0.55, 0.55, 1.0]
    import colorsys
    for vi, ws in skirt_w.items():
        c = np.zeros(3)
        tot = 0.0
        for g, w in ws.items():
            if g.startswith('skirt_'):
                _, ci, ji = g.split('_')
                hue = int(ci) / 8.0
                c += w * np.array(colorsys.hsv_to_rgb(hue, 0.85, 1.0 - 0.25 * (int(ji) - 1)))
            else:
                c += w * np.array([0.9, 0.9, 0.9])
            tot += w
        rgb[vi, :3] = c / max(tot, 1e-6)
    for vi in hair_w:
        rgb[vi, :3] = [1.0, 0.85, 0.1]
    col.data.foreach_set('color', rgb.astype(np.float32).ravel())
    mat = bpy.data.materials.new('wt')
    mat.use_nodes = True
    nt = mat.node_tree
    for n in list(nt.nodes):
        nt.nodes.remove(n)
    a = nt.nodes.new('ShaderNodeVertexColor')
    a.layer_name = 'wt'
    e = nt.nodes.new('ShaderNodeEmission')
    o = nt.nodes.new('ShaderNodeOutputMaterial')
    nt.links.new(a.outputs['Color'], e.inputs['Color'])
    nt.links.new(e.outputs['Emission'], o.inputs['Surface'])
    me.materials.clear()
    me.materials.append(mat)
    sc = bpy.context.scene
    sc.render.engine = 'CYCLES'
    sc.cycles.samples = 4
    sc.cycles.use_denoising = False
    sc.render.threads_mode = 'FIXED'
    sc.render.threads = 2
    sc.view_settings.view_transform = 'Standard'
    sc.render.resolution_x, sc.render.resolution_y = 420, 760
    world = bpy.data.worlds.new('w')
    world.use_nodes = True
    world.node_tree.nodes['Background'].inputs[0].default_value = (0.04, 0.04, 0.05, 1)
    sc.world = world
    cam = bpy.data.objects.new('cam', bpy.data.cameras.new('cam'))
    sc.collection.objects.link(cam)
    sc.camera = cam
    cam.data.type = 'ORTHO'
    cam.data.ortho_scale = 1.9
    from PIL import Image, ImageDraw
    tiles = []
    for name, loc, rot in (('front', (3.0, 0.0, 0.85), (math.radians(90), 0, math.radians(90))),
                           ('side', (0.0, -3.0, 0.85), (math.radians(90), 0, 0)),
                           ('back', (-3.0, 0.0, 0.85), (math.radians(90), 0, math.radians(-90)))):
        cam.location = loc
        cam.rotation_euler = rot
        path = os.path.join(figure.WORK, 'weights_%s_%s.png' % (tag, name))
        sc.render.filepath = path
        bpy.ops.render.render(write_still=True)
        tiles.append((name, Image.open(path).convert('RGB')))
    W_, H_ = tiles[0][1].size
    sheet = Image.new('RGB', (3 * W_ + 40, H_ + 70), (16, 16, 18))
    dr = ImageDraw.Draw(sheet)
    try:
        from PIL import ImageFont
        ft = ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf', 13)
    except OSError:
        ft = None
    for k, (name, im) in enumerate(tiles):
        sheet.paste(im, (10 + k * (W_ + 10), 60))
        dr.text((14 + k * (W_ + 10), 44), name, fill=(220, 220, 220))
    sk = report.get('skirt', {})
    dr.text((10, 6), 'etek ağırlıkları / skirt weights  %s: %d vertices re-weighted to 8 chains x 3 bones (hue = chain, darker = lower bone)'
            % (tag, sk.get('vertices_reweighted', 0)), fill=(230, 226, 216), font=ft)
    dr.text((10, 24), 'rule: %s' % json.dumps(report.get('skirt_rule')), fill=(170, 170, 170), font=ft)
    os.makedirs(PICTURES, exist_ok=True)
    out = os.path.join(PICTURES, 'stage1_weights_%s.png' % tag)
    sheet.save(out)
    print('[rig_extras] picture', out, flush=True)


if __name__ == '__main__':
    main()
