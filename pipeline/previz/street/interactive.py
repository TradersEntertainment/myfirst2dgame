"""The street's interactive pieces as data, MEASURED on the normalised meshes (brief section 4):

    python -m previz.street.interactive        (from pipeline/; needs the piece cache: pieces decode + norm)

writes pipeline/previz/street/interactive.json. For each interactive piece of the kit (group 'interactive' in
docs/design/env/street_kit_round1.json), after scaling to its real size (pieces.json):
  - bbox_m: the bounding box (piece frame: x across, y depth (front = -y, the wall side = +y), z up; metres);
  - parts: its loose parts (connected vertex sets) with vertex counts and boxes, largest first;
  - points: the strike points and pivots/axes for animation, each with 'how' it was measured;
  - placed: where this frame puts it (object name in the Blender scene, S position, yaw, scale), copied from
    render.py / layout.py (keep in step when those change).
Measuring rules are simple and stated; a point marked approximate is a rule's best guess, not a hand pick.
"""
import json
import os
import sys

import numpy as np

from . import common as C

OUT = os.path.join(C.HERE, 'interactive.json')
KIT_JSON = os.path.join(C.REPO, 'docs', 'design', 'env', 'street_kit_round1.json')

FZ = 2.5
# object name in the scene, S position (x right, y up, z into the screen), yaw deg, scale -- as render.py / layout.py
PLACED = {
    'env_lamp_post': [dict(object='lamp', pos=[0.55, 0.0, 1.15], yaw=0, scale=1.0,
                           note='its head glass is split off as lamp_panes (emitter), the flame is lamp_light')],
    'env_wall_lantern_arm': [dict(object='lantern', pos=[-3.55, 2.45, FZ - 0.18], yaw=0, scale=1.0,
                                  note='panes split off as lantern_panes, flame lantern_light')],
    'env_shop_sign': [dict(object='sign', pos=[4.95, 3.25, FZ - 0.35], yaw=0, scale=1.0)],
    'env_bell_bracket': [dict(object='bell', pos=[-6.35, 2.75, FZ - 0.15], yaw=0, scale=1.0)],
    'env_shutters_pair': [dict(object='shutters_open_l', pos=[-5.1, 4.4, FZ - 0.06], yaw=0, scale=[0.5, 1.0, 0.86]),
                          dict(object='shutters_open_r', pos=[-3.5, 4.4, FZ - 0.06], yaw=0, scale=[0.5, 1.0, 0.86],
                               note='"open" is the pair squashed to half width beside the window (the kit has no single leaf)')],
    'env_awning_arm': [dict(object='awning', pos=[8.15, 1.75, FZ - 0.05], yaw=0, scale=[1.1, 1.0, 1.05],
                            note='faces below 2.3 m (scene) deleted; then rotated -14 deg about the local x axis '
                                 'through (0, y max, z max): see points.wall_joint')],
    'env_bollard_chain': [dict(object='bollard', pos=[3.75, 0.12, 2.05], yaw=0, scale=1.0)],
}


def loose_parts(co, edges):
    """Connected parts after welding vertices that share a position (to 1 mm): the glTF import splits the
    mesh at every UV seam, so raw connectivity gives UV islands, not parts."""
    from scipy.sparse import coo_matrix
    from scipy.sparse.csgraph import connected_components
    n = len(co)
    _, weld = np.unique(np.round(co / 0.001).astype(np.int64), axis=0, return_inverse=True)
    weld = weld.ravel()
    m = int(weld.max()) + 1
    ew = weld[edges]
    g = coo_matrix((np.ones(len(ew)), (ew[:, 0], ew[:, 1])), shape=(m, m))
    k, labw = connected_components(g, directed=False)
    lab = labw[weld]
    parts = []
    for i in range(k):
        m = lab == i
        if m.sum() < 8:
            continue
        lo, hi = co[m].min(0), co[m].max(0)
        parts.append(dict(verts=int(m.sum()), lo=lo, hi=hi, mask=m))
    parts.sort(key=lambda p: -float(np.prod(np.maximum(p['hi'] - p['lo'], 1e-3))))
    return parts


def r3(v):
    return [round(float(x), 3) for x in v]


def pt(v, how, approx=False):
    d = dict(at=r3(v), how=how)
    if approx:
        d['approximate'] = True
    return d


def measure(pid, ob, B):
    me = ob.data
    co = np.empty(len(me.vertices) * 3, np.float32)
    me.vertices.foreach_get('co', co)
    co = co.reshape(-1, 3)
    ed = np.empty(len(me.edges) * 2, np.int64)
    me.edges.foreach_get('vertices', ed)
    ed = ed.reshape(-1, 2)
    lo, hi = co.min(0), co.max(0)
    parts = loose_parts(co, ed)
    P = {}
    nr, ce = B._face_arrays(me)
    if pid == 'env_lamp_post':
        col = B.face_colours(ob)
        mx = col.max(1)
        sat = (mx - col.min(1)) / np.maximum(mx, 1e-4)
        pane = (np.abs(ce[:, 0]) < 0.3) & (np.abs(ce[:, 1]) < 0.3) & (ce[:, 2] > 3.3) & (ce[:, 2] < 3.95) & (mx > 0.42) & (sat < 0.35)
        if pane.any():
            P['port'] = pt(ce[pane].mean(0), 'centre of the pale painted pane faces of the head (the glass render.py lights)')
            P['head_pivot'] = pt([0.0, 0.0, float(ce[pane, 2].min()) - 0.05],
                                 'under the panes on the post axis: the head sways about the x axis here (4 deg)', True)
        top = co[co[:, 2].argmax()]
        P['crown'] = pt(top, 'the highest vertex (the finial)')
        band = (co[:, 2] > 2.4) & (co[:, 2] < 3.35)
        if band.any():
            zs = np.round(co[band, 2] / 0.05) * 0.05
            best, bz = 0.0, None
            for z in np.unique(zs):
                s = co[band][zs == z]
                w = s[:, 0].max() - s[:, 0].min()
                if w > best:
                    best, bz = w, z
            s = co[band][zs == bz]
            P['bar'] = pt([0.0, float(s[:, 1].mean()), float(bz)],
                          'the widest 5 cm height slice between 2.4 and 3.35 m (the cross bar); half span %.2f m' % (best / 2))
            P['bracket_ends'] = [r3([s[:, 0].min(), s[:, 1].mean(), bz]), r3([s[:, 0].max(), s[:, 1].mean(), bz])]
        P['sway_axis'] = dict(axis=[1, 0, 0], through=[0, 0, 0], how='the post rocks about its foot (struck: 4 deg, settles)')
    elif pid == 'env_wall_lantern_arm':
        wall = co[co[:, 0] < lo[0] + 0.02]
        P['bracket'] = pt(wall.mean(0), 'mean of the vertices within 2 cm of the wall plate (x min: the plate is on the LEFT '
                          'after yaw, pieces.json); mounted against the facade, the plate faces +x in the piece frame')
        col = B.face_colours(ob)
        mx = col.max(1)
        sat = (mx - col.min(1)) / np.maximum(mx, 1e-4)
        pane = (ce[:, 0] > 0.0) & (ce[:, 0] < 0.6) & (np.abs(ce[:, 1]) < 0.3) & (ce[:, 2] > -0.6) & (ce[:, 2] < 0.2) & (mx > 0.42) & (sat < 0.35)
        if pane.any():
            c = ce[pane].mean(0)
            P['port'] = pt(c, 'centre of the pale painted pane faces (the glass render.py lights)')
            near = co[(np.hypot(co[:, 0] - c[0], co[:, 1] - c[1]) < 0.05) & (co[:, 2] > c[2])]
            if len(near):
                P['hook'] = pt(near[near[:, 2].argmax()], 'the highest vertex within 5 cm (horizontally) above the panes '
                               'centre: where the lantern hangs from the arm; it swings about the x axis here', True)
    elif pid == 'env_shop_sign':
        board = max(parts[:6], key=lambda p: (p['hi'][0] - p['lo'][0]) * (p['hi'][2] - p['lo'][2]) * (p['hi'][1] - p['lo'][1] < 0.1))
        P['board'] = pt((board['lo'] + board['hi']) / 2, 'centre of the loose part with the largest x-z area that is under 10 cm '
                        'thick (the board); box %s..%s' % (r3(board['lo']), r3(board['hi'])))
        tz = float(board['hi'][2])
        above = co[(co[:, 2] > tz + 0.02)]
        arm_z = None
        if len(above):
            # the arm: the lowest height above the board where the vertices span most of the board's width
            for z in np.arange(tz + 0.03, hi[2] + 0.01, 0.01):
                s = above[np.abs(above[:, 2] - z) < 0.01]
                if len(s) and (s[:, 0].max() - s[:, 0].min()) > 0.7 * (board['hi'][0] - board['lo'][0]):
                    arm_z = float(z)
                    break
        if arm_z is None:
            arm_z = float(hi[2])
        for side, x in (('left', board['lo'][0] + 0.06), ('right', board['hi'][0] - 0.06)):
            P['chain_pivot_' + side] = pt([float(x), float((board['lo'][1] + board['hi'][1]) / 2), arm_z],
                                          'over the board\'s %s corner (6 cm in), at the first height above the board where '
                                          'the vertices span 70 %% of its width (the arm): the board swings about x here' % side, True)
        P['swing'] = dict(period_s=1.0, how='a pendulum of length (arm - board centre) = %.2f m has T = %.2f s; the kit asks ~1 s'
                          % (arm_z - float((board['lo'][2] + board['hi'][2]) / 2),
                             2 * np.pi * np.sqrt(max(arm_z - float((board['lo'][2] + board['hi'][2]) / 2), 0.01) / 9.81)))
    elif pid == 'env_bell_bracket':
        cand = [p for p in parts if (p['hi'][2] - p['lo'][2]) > 0.08]
        bell = max(cand, key=lambda p: (p['hi'][0] - p['lo'][0]) * (p['hi'][1] - p['lo'][1])) if cand else parts[0]
        c = (bell['lo'] + bell['hi']) / 2
        P['bell'] = pt(c, 'centre of the loose part with the largest footprint among those over 8 cm tall (the bell); box %s..%s'
                       % (r3(bell['lo']), r3(bell['hi'])), True)
        P['bell_pivot'] = pt([c[0], c[1], bell['hi'][2]], 'top centre of that part: the bell swings about x here', True)
        P['bracket'] = pt(co[co[:, 0] > hi[0] - 0.02].mean(0), 'mean of the vertices within 2 cm of the wall plate '
                          '(x max: on the RIGHT after yaw, pieces.json)')
    elif pid == 'env_shutters_pair':
        leaves = sorted(parts[:2], key=lambda p: p['lo'][0])
        for name, p, edge in (('left', leaves[0], 'lo'), ('right', leaves[-1], 'hi')):
            x = float(p[edge][0])
            P['hinge_' + name] = dict(axis=[0, 0, 1], through=r3([x, (p['lo'][1] + p['hi'][1]) / 2, p['lo'][2]]),
                                      z_range=r3([p['lo'][2], p['hi'][2]]),
                                      how='the outer vertical edge of the %s of the two largest loose parts (a leaf)' % name)
        if len(parts) < 2 or leaves[0] is leaves[-1]:
            P['note'] = 'the two leaves are not separate loose parts: hinges are the outer edges of the whole piece'
    elif pid == 'env_awning_arm':
        P['wall_joint'] = pt([0.0, hi[1], hi[2]], 'x centre, y max (the wall side), z max: the canvas roll; render.py '
                             'tilts the awning about the x axis through this point')
        thin = [p for p in parts if (p['hi'][0] - p['lo'][0]) < 0.12 and (p['hi'][1] - p['lo'][1]) > 0.3]
        for i, p in enumerate(thin[:2]):
            tip = co[p['mask']][co[p['mask']][:, 1].argmin()]
            P['arm_tip_%d' % i] = pt(tip, 'the most forward (min y) vertex of a thin loose part (an arm) reaching out over 30 cm', True)
        big = parts[0]
        front = co[big['mask']]
        P['canvas_front'] = pt(front[front[:, 1].argmin()], 'the most forward vertex of the largest loose part (the canvas)', True)
    elif pid == 'env_bollard_chain':
        P['top'] = pt(co[co[:, 2].argmax()], 'the highest vertex')
        small = [p for p in parts[1:] if (p['hi'] - p['lo']).max() < 0.2]
        if small:
            ring = min(small, key=lambda p: p['lo'][1])
            P['ring'] = pt((ring['lo'] + ring['hi']) / 2, 'centre of the most forward loose part under 20 cm (the ring)', True)
        else:
            front = co[co[:, 1] < lo[1] + 0.03]
            P['ring'] = pt(front.mean(0), 'mean of the vertices within 3 cm of the front (no separate ring part)', True)
    return dict(bbox_m=dict(lo=r3(lo), hi=r3(hi), size=r3(hi - lo)),
                parts=[dict(verts=p['verts'], lo=r3(p['lo']), hi=r3(p['hi'])) for p in parts[:8]],
                points=P)


def main():
    import bpy  # noqa: F401
    from . import build as B
    with open(KIT_JSON, encoding='utf-8') as f:
        kit = json.load(f)
    pieces = C.load_pieces()
    out = {'_about': __doc__.strip().splitlines()[0] + ' Frame: piece frame after pieces.py norm (front -y, up z, metres; '
           'origin per pieces.json "origin"). Scene placement in "placed" (S: x right, y up, z into the screen).'}
    for a in kit['assets']:
        if a.get('group') != 'interactive':
            continue
        pid = a['id']
        ob = B.piece(pid, pid + '_m', (0, 0, 0))
        e = measure(pid, ob, B)
        e['kit'] = dict(real_size_m=a.get('real_size_m'), interactive=a.get('interactive'))
        e['norm'] = dict(size_axis=pieces[pid]['size_axis'], size_m=pieces[pid]['size_m'], origin=pieces[pid].get('origin', 'ground'))
        e['placed'] = PLACED.get(pid, [])
        out[pid] = e
        print(pid, e['bbox_m']['size'], list(e['points']), flush=True)
    with open(OUT, 'w', encoding='utf-8', newline='\n') as f:
        json.dump(out, f, indent=1, ensure_ascii=False)
    print('wrote', OUT)


if __name__ == '__main__':
    main()
