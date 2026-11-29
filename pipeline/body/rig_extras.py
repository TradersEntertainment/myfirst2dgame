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
3b. A COAT THAT DOES NOT CLOSE BETWEEN THE LEGS (open in front, a vent behind: it hangs as tails at her sides and behind
   each leg; r3_e) fails 3 and is found by the TAILS rule: in the band from the hem's height up (above the ankles + 8 cm:
   never the boots' toes) the outer cluster below the crotch (15 to 35 cm under it) stands round her over an arc of at
   least 180 degrees (six 30-degree bins of at least 15 vertices each), at least 4 cm further from the legs than the
   trousers (the medians of the two clusters), and is large (more than 1000 vertices). Here the band takes every vertex
   weighted to the pelvis, the legs AND the fingers (a generator weights a coat's tails to the hands that hung beside
   them in its A-pose: r3_e's tails are up to 40 % thumb and little finger), but none within 10 cm of a hand; and the
   generator's share that is mixed back into a skirt vertex is its leg and pelvis weights only (no finger weight is left
   on the coat). The hem is the 1st percentile of the cluster's height (a stray vertex is not the hem). Chains only
   where there is cloth: a 45-degree chain is made only if its sector holds cloth in the lower half of the coat; a
   vertex is weighted to the two present chains round it, or wholly to the nearer one across an opening (the front).
   Trousers, a short jacket, a waistcoat: no arc, no skirt (checked on r3_e with her coat cut off: `--cut-coat`).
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
    ap.add_argument('--cut-coat', action='store_true', help='a check of the rule: her coat below the belt deleted first (no skirt must be found)')
    ap.add_argument('--rule-only', action='store_true', help='print the rule\'s finding and stop (nothing written)')
    args = ap.parse_args(sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else sys.argv[1:])
    tag = args.tag
    with open(os.path.join(figure.WORK, tag + '_rest.json')) as f:
        rest = json.load(f)
    bpy.ops.wm.open_mainfile(filepath=os.path.join(figure.WORK, tag + '.blend'))
    arm = bpy.data.objects['rig']
    body = bpy.data.objects['body']
    me = body.data
    if args.cut_coat:
        cut_coat(body, rest)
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
    tails = False
    if not has_skirt:
        # 3b. the tails rule (a coat open in front with a vent behind)
        fing = [i for i, n in enumerate(names) if n.split('_')[0] in ('hand', 'thumb', 'index', 'middle', 'ring', 'pinky')]
        fing_share = W[:, fing].sum(axis=1) / np.maximum(W.sum(axis=1), 1e-9)
        hand_d = np.minimum.reduce([np.linalg.norm(co - hb['hand_' + s], axis=1) for s in 'lr'] +
                                   [seg_dist(co, hb['hand_' + s], hb['middle_01_' + s] + 2.0 * (hb['middle_01_' + s] - hb['hand_' + s]))
                                    for s in 'lr' if 'middle_01_' + s in hb])
        band2 = (co[:, 1] < y_top) & (co[:, 1] > rest['ankle_h'] + 0.08) & (leg_share + fing_share > 0.9) & (leg_share > 0.3) & (hand_d > 0.10)
        thr2 = otsu(d[band2]) if band2.sum() > 100 else 1e9
        outer2 = band2 & (d > thr2)
        for _ in range(3):
            votes = np.zeros(nv)
            count = np.zeros(nv)
            np.add.at(votes, edges[:, 0], outer2[edges[:, 1]])
            np.add.at(votes, edges[:, 1], outer2[edges[:, 0]])
            np.add.at(count, edges[:, 0], 1)
            np.add.at(count, edges[:, 1], 1)
            outer2 = band2 & np.where(count > 0, votes / np.maximum(count, 1) > 0.5, outer2)
        ang_all = np.degrees(np.arctan2(co[:, 2] - hip_mid[2], co[:, 0] - hip_mid[0])) % 360.0
        low = outer2 & (co[:, 1] < crotch - 0.15) & (co[:, 1] > crotch - 0.35)
        bins = np.histogram(ang_all[low], bins=12, range=(0.0, 360.0))[0]
        arc = int((bins >= 15).sum()) * 30
        gap = float(np.median(d[outer2]) - np.median(d[band2 & ~outer2])) if outer2.sum() > 20 and (band2 & ~outer2).sum() > 20 else 0.0
        tails = arc >= 180 and gap >= 0.04 and int(outer2.sum()) > 1000
        report['skirt_rule'].update({'tails_rule': {'otsu_threshold_m': round(thr2, 4), 'outer_vertices': int(outer2.sum()),
                                                    'arc_deg_below_crotch': arc, 'outer_minus_trousers_m': round(gap, 4),
                                                    'band_vertices': int(band2.sum()), 'found': bool(tails)}})
        if tails:
            has_skirt = True
            band, outer, thr = band2, outer2, thr2
            # the generator's mesh comes in patches (its UV charts): a patch of the band that is mostly coat (the outer
            # cluster, or weighted to a finger far from the hands: the generator's own sign of a tail) is coat all
            # through, so a panel that hugs a thigh is not split between coat and trousers
            parent = np.arange(nv)

            def root(x):
                while parent[x] != x:
                    parent[x] = parent[parent[x]]
                    x = parent[x]
                return x
            for a0, b0 in edges:
                ra, rb = root(int(a0)), root(int(b0))
                if ra != rb:
                    parent[ra] = rb
            comp = np.array([root(i) for i in range(nv)])
            sign = band & (outer | ((fing_share > 0.05) & (hand_d > 0.15)))
            tot = np.bincount(comp, weights=band.astype(float), minlength=nv)
            hit = np.bincount(comp, weights=sign.astype(float), minlength=nv)
            patch_coat = band & (hit[comp] > 0.5 * np.maximum(tot[comp], 1.0))
            report['skirt_rule']['tails_rule']['patches_wholly_coat'] = int(len(set(comp[patch_coat].tolist())))
    if args.rule_only:
        print('[rig_extras] rule:', json.dumps(report['skirt_rule']), flush=True)
        return
    extra = []            # (name, parent name, head scene, tail scene)
    skirt_block = None
    skirt_w = {}          # vertex -> {group: weight}
    if has_skirt:
        S_idx = np.where(outer)[0]
        y_hem = float(np.percentile(co[S_idx, 1], 1.0)) if tails else float(co[S_idx, 1].min())
        rel = co[S_idx] - hip_mid
        ang = np.degrees(np.arctan2(rel[:, 2], rel[:, 0])) % 360.0          # 0 forward (+x), 90 her left (+z)
        rad = np.hypot(rel[:, 0], rel[:, 2])
        ys = [y_top - j * (y_top - y_hem) / N_BONES for j in range(N_BONES + 1)]
        chains = []
        present = []
        for c in range(N_CHAINS):
            a = c * 45.0
            da = np.abs((ang - a + 180.0) % 360.0 - 180.0)
            if tails and int(((da < 22.5) & (co[S_idx, 1] < 0.5 * (y_top + y_hem))).sum()) < 30:
                continue                    # (chains only where there is cloth: the open front has none)
            present.append(c)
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
        if tails:
            soft = np.maximum(soft, (band & patch_coat).astype(float))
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
            if len(present) < N_CHAINS:
                # the present chains round this vertex; across an opening (two neighbours more than 45 degrees apart)
                # wholly to the nearer one
                lo = max([p for p in present if p * 45.0 <= angr[k]], default=present[-1])
                hi = min([p for p in present if p * 45.0 > angr[k]], default=present[0])
                span = (hi - lo) % N_CHAINS * 45.0 or 360.0
                off = (angr[k] - lo * 45.0) % 360.0
                c0, c1 = lo, hi
                fa = off / span
                if span > 45.0:
                    fa = 0.0 if off < span - off else 1.0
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
            if tails:                                           # (the generator's leg and pelvis weights only)
                gen = np.where(np.isin(np.arange(len(names)), leg_cols), gen, 0.0)
                gt = float(gen.sum())
                if gt <= 0.0:
                    sv = 1.0
            if sv < 1.0 and gt > 0.0:
                for gi in np.nonzero(gen)[0]:
                    mix[names[gi]] = mix.get(names[gi], 0.0) + (1.0 - sv) * float(gen[gi]) / gt
            skirt_w[int(vi)] = mix
        skirt_block = {'chains': chains, 'thigh_radius': round(float(np.percentile(d[band & ~outer & (co[:, 1] > crotch - 0.25)], 90)), 4)
                       if (band & ~outer).sum() > 20 else 0.09,
                       'rule': ('otsu on the distance from the leg axes; the outer cluster stands round her below the crotch '
                                '(tails: open in front, a vent behind); chains only where there is cloth') if tails else
                       'otsu on the distance from the leg axes; the outer cluster passes between the legs (front or back)'}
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
    else:
        # a short tied ponytail (r3_e): hair weighted to the head that stands behind the skull (13 cm behind the head
        # joint) and hangs at least 10 cm below the head joint, more than 300 vertices: a chain of two bones from its
        # top (the tie) to its lowest point, weighted by height, blended into the head over its top quarter. A bun
        # (h1) sits higher and passes untouched.
        tail = (head_share > 0.6) & (co[:, 0] < hb['head'][0] - 0.13) & (co[:, 1] < hb['head'][1] + 0.06) & (co[:, 1] > sh_y - 0.08)
        if tail.sum() > 300 and float(co[tail, 1].min()) < hb['head'][1] - 0.10:
            report['hair_rule']['ponytail_vertices'] = int(tail.sum())      # (only when found: a bun's report is as before)
            H = np.where(tail)[0]
            low = co[H][np.argmin(co[H, 1])]
            y_top = float(np.percentile(co[H, 1], 97.0))
            topv = co[H][co[H, 1] > y_top - 0.02]
            top = np.array([float(np.median(topv[:, 0])), y_top, float(np.median(co[H, 2]))])
            low = np.array([float(np.median(co[H][co[H, 1] < low[1] + 0.03][:, 0])), float(low[1]), top[2]])
            pts = [list(map(float, top + (low - top) * (k / 2.0))) for k in range(3)]
            names_h = ['braid_01', 'braid_02']
            for k in range(2):
                extra.append((names_h[k], 'head' if k == 0 else names_h[k - 1], pts[k], pts[k + 1]))
            span = max(top[1] - low[1], 1e-6)
            for vi in H:
                u = (top[1] - co[vi, 1]) / span                 # 0 at the tie .. 1 at the end
                ws = {}
                hd = min(max(1.0 - u / 0.25, 0.0), 1.0)         # the head over the top quarter
                t = min(max(u * 2.0 - 0.5, 0.0), 1.0)
                ws['braid_01'] = (1.0 - hd) * (1.0 - t)
                ws['braid_02'] = (1.0 - hd) * t
                if hd > 0.0:
                    ws['head'] = hd
                hair_w[int(vi)] = ws
            hair_block = {'bones': names_h, 'kind': 'ponytail'}
            report['hair'] = {'vertices_reweighted': len(hair_w), 'kind': 'ponytail', 'top': [round(v, 4) for v in top],
                              'end': [round(v, 4) for v in low]}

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


def cut_coat(body, rest):
    """A check of the rule: delete what stands off her legs below the belt (her coat), leaving the trousers, boots and
    guards: the figure must then pass through untouched."""
    import bmesh
    me = body.data
    hb = {b['name']: np.array(b['head']) for b in rest['bones']}
    co = np.array([S(body.matrix_world @ v.co) for v in me.vertices])
    d = np.minimum.reduce([seg_dist(co, hb['thigh_' + s], hb['calf_' + s]) for s in 'lr'] +
                          [seg_dist(co, hb['calf_' + s], hb['foot_' + s]) for s in 'lr'])
    hand_d = np.minimum.reduce([np.linalg.norm(co - hb['hand_' + s], axis=1) for s in 'lr'])
    kill = (co[:, 1] < rest['hip_h'] + 0.02) & (co[:, 1] > rest['ankle_h'] + 0.08) & (d > 0.105) & (hand_d > 0.15)
    bm = bmesh.new()
    bm.from_mesh(me)
    bm.verts.ensure_lookup_table()
    bmesh.ops.delete(bm, geom=[bm.verts[i] for i in np.where(kill)[0]], context='VERTS')
    bm.to_mesh(me)
    bm.free()
    print('[rig_extras] --cut-coat: deleted', int(kill.sum()), 'vertices', flush=True)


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
