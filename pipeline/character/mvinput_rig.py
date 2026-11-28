"""character.mvinput, the steps that work on the generated rig before the pose is frozen: the arms to
45 degrees, the arm's length, the stance, the fingers (their fan and, where they are fused, the cut
that parts them), and taking the coat's skirt off the leg bones so the legs can move under it.

Every function returns a dict of what it measured before and after; nothing here renders.
"""
import math

import bmesh
import bpy
import numpy as np

from . import mvinput_geo as geo
from . import mvinput_mesh as mm

FINGERS = geo.FINGERS


def _side_sign(side):
    return 1.0 if side == 'l' else -1.0


# ---------------------------------------------------------------------------------------------
# the coat's skirt off the legs
# ---------------------------------------------------------------------------------------------

def free_skirt(F, hip_z, blend=0.04):
    """The auto-rig binds the coat below the hip to the thighs (76-93 % of it at full weight). Move that
    weight to the pelvis for every vertex below the hip line that is not trousers or boots, blended
    over `blend` metres at the hip, so the legs can be set apart without the coat following them.
    Returns the share of skirt vertices bound to the legs before and after."""
    ob = F.ob
    zone, vm = mm.zone_masks(ob)
    co = mm.coords(ob)
    names, W = mm.weights(ob)
    leg_cols = [i for i, n in enumerate(names) if any(k in n for k in mm.LEG_KEYS)]
    arm_w = mm.family_weight(names, W, mm.ARM_KEYS)
    if 'pelvis' not in names or not leg_cols:
        return {'applied': False, 'why': 'the rig has no pelvis or leg groups'}
    skirt = ~(vm['trousers'] | vm['boots']) & (co[:, 2] < hip_z) & (arm_w < 0.5)
    legw = W[:, leg_cols].sum(1)
    before = {'vertices': int(skirt.sum()),
              'share_over_0.9': round(float((legw[skirt] > 0.9).mean()), 3) if skirt.any() else None,
              'share_over_0.3': round(float((legw[skirt] > 0.3).mean()), 3) if skirt.any() else None}
    f = geo.smoothstep((hip_z - co[:, 2]) / blend)
    pel = names.index('pelvis')
    bm = bmesh.new()
    bm.from_mesh(ob.data)
    dl = bm.verts.layers.deform.verify()
    legset = set(leg_cols)
    for v in bm.verts:
        if not skirt[v.index]:
            continue
        dv = v[dl]
        k = float(f[v.index])
        moved = 0.0
        for gi in list(dv.keys()):
            if gi in legset:
                w = dv[gi]
                moved += w * k
                if w * (1.0 - k) > 1e-5:
                    dv[gi] = w * (1.0 - k)
                else:
                    del dv[gi]
        if moved > 0:
            dv[pel] = (dv[pel] if pel in dv else 0.0) + moved
    bm.to_mesh(ob.data)
    bm.free()
    names, W = mm.weights(ob)
    legw = W[:, leg_cols].sum(1)
    after = {'share_over_0.9': round(float((legw[skirt] > 0.9).mean()), 3) if skirt.any() else None,
             'share_over_0.3': round(float((legw[skirt] > 0.3).mean()), 3) if skirt.any() else None}
    return {'applied': True, 'hip_line_m': round(float(hip_z), 4), 'before': before, 'after': after}


# ---------------------------------------------------------------------------------------------
# arms and stance
# ---------------------------------------------------------------------------------------------

def pose_arms(F, below_horizontal=45.0, palm_turn=None):
    """Elbows straight, each arm 45 degrees below horizontal in the frontal plane. With palm_turn (a
    number of degrees: 0 = palm to the thigh, +90 = palm backwards) the hand is turned about the forearm
    to that angle, the turn shared out along the forearm's twist joints."""
    out = {}
    a = math.radians(below_horizontal)
    for side in 'lr':
        J = mm.joints_now(F)
        rec = {'before': geo.arm_measure(J, side), 'palm_turn_before_deg': round(geo.palm_turn_deg(J, side), 1)}
        s, e = 'upperarm_' + side, 'lowerarm_' + side
        # elbow straight
        mm.point_bone(F, e, 'hand_' + side, mm.joint(F, e) - mm.joint(F, s))
        # the whole arm to the target line
        d = np.array([_side_sign(side) * math.cos(a), 0.0, -math.sin(a)])
        mm.point_bone(F, s, 'hand_' + side, d)
        if palm_turn is not None:
            J = mm.joints_now(F)
            cur = geo.palm_turn_deg(J, side)
            axis = geo.unit(J['hand_' + side] - J[e])
            # a positive palm turn carries the palm's normal from 'inward' towards 'back'
            sx = _side_sign(side)
            inward = geo.unit(np.array([-sx * abs(axis[2]), 0.0, -abs(axis[0])]))
            back = np.array([0.0, 1.0, 0.0])
            sgn = 1.0 if float(np.cross(inward, back) @ axis) > 0 else -1.0
            delta = (palm_turn - cur) * sgn
            L = float(np.linalg.norm(J['hand_' + side] - J[e]))
            for tw in ('lowerarm_twist_02_' + side, 'lowerarm_twist_01_' + side):
                if tw in F.arm.pose.bones:
                    t = float(np.linalg.norm(J[tw] - J[e])) / L
                    mm.turn_bone(F, tw, geo.axis_angle(axis, delta * t))
            mm.turn_bone(F, 'hand_' + side, geo.axis_angle(axis, delta))
            rec['palm_turned_by_deg'] = round(float(delta * sgn), 1)
        J = mm.joints_now(F)
        rec['after'] = geo.arm_measure(J, side)
        rec['palm_turn_after_deg'] = round(geo.palm_turn_deg(J, side), 1)
        cl, sh = J['clavicle_' + side], J['upperarm_' + side]
        rec['shoulder_slope_deg'] = round(math.degrees(math.atan2(cl[2] - sh[2], abs(sh[0] - cl[0]))), 1)
        out[side] = rec
    return out


def arm_length(F, target=0.50, upper_factor=1.03, lower_factor=None, tol=0.01):
    """Lengthen the upper arm by upper_factor and the forearm by what is left to reach `target` from
    the shoulder joint to the hand joint (the JSON's 1.10 when the arm is 0.47 m). The hand moves with
    the forearm's end and keeps its size."""
    out = {}
    for side in 'lr':
        J = mm.joints_now(F)
        before = geo.arm_measure(J, side)
        up, lo = before['upper_m'], before['lower_m']
        kl = (target - up * upper_factor) / lo if lower_factor is None else lower_factor
        rec = {'before': before, 'upper_factor': round(upper_factor, 4), 'lower_factor': round(float(kl), 4)}
        if not (0.9 <= kl <= 1.25):
            rec.update({'applied': False, 'why': 'the forearm factor %.3f is outside 0.90-1.25: the arm is not what the step expects' % kl})
            out[side] = rec
            continue
        mm.scale_bone_along(F, 'upperarm_' + side, upper_factor, free_children=('lowerarm_' + side,))
        mm.scale_bone_along(F, 'lowerarm_' + side, kl, free_children=('hand_' + side,))
        after = geo.arm_measure(mm.joints_now(F), side)
        rec['after'] = after
        rec['applied'] = abs(after['length_m'] - target) <= tol
        if not rec['applied']:
            rec['why'] = 'shoulder to hand is %.3f m after scaling, outside %.2f +/- %.2f' % (after['length_m'], target, tol)
        out[side] = rec
    return out


def stance(F, apart=0.25):
    """Set the ankle joints `apart` metres from each other, evenly about the hips' middle, by turning
    each thigh about the front-back axis; the feet are turned back so the soles stay flat."""
    J = mm.joints_now(F)
    before = float(abs(J['foot_l'][0] - J['foot_r'][0]))
    x0 = float(J['thigh_l'][0] + J['thigh_r'][0]) / 2.0
    rec = {'before_m': round(before, 4), 'hips_middle_x_m': round(x0, 4), 'thigh_turn_deg': {}}
    for side in 'lr':
        hip, ank = J['thigh_' + side], J['foot_' + side]
        v = ank - hip
        r = math.hypot(v[0], v[2])
        want_x = x0 + _side_sign(side) * apart / 2.0 - hip[0]
        if abs(want_x) >= r:
            rec['applied'] = False
            rec['why'] = 'the legs are too short for that stance'
            return rec
        a0 = math.atan2(v[0], -v[2])
        a1 = math.asin(want_x / r)
        th = -(a1 - a0)                              # about +Y: a positive turn swings a hanging leg to -X
        R = geo.axis_angle([0, 1, 0], math.degrees(th))
        mm.turn_bone(F, 'thigh_' + side, R)
        mm.turn_bone(F, 'foot_' + side, R.T)
        rec['thigh_turn_deg'][side] = round(math.degrees(a1 - a0), 2)
    J = mm.joints_now(F)
    rec['after_m'] = round(float(abs(J['foot_l'][0] - J['foot_r'][0])), 4)
    rec['applied'] = abs(rec['after_m'] - apart) < 0.005
    return rec


# ---------------------------------------------------------------------------------------------
# fingers
# ---------------------------------------------------------------------------------------------

def _fingertips(F, side):
    """Where each finger really ends: the far end of the vertices its last joint owns (rest pose)."""
    ob = F.ob
    names, W = mm.weights(ob)
    co = mm.coords(ob)
    J = F.rest_joints
    tips = {}
    for f in FINGERS + ('thumb',):
        n3 = '%s_03_%s' % (f, side)
        if n3 not in names:
            continue
        w = W[:, names.index(n3)]
        j2, j3 = J['%s_02_%s' % (f, side)], J[n3]
        d = geo.unit(j3 - j2)
        m = w > 0.5
        if m.sum() < 3:
            tips[f] = j3 + d * 0.022
            continue
        along = (co[m] - j3) @ d
        tips[f] = j3 + d * float(np.percentile(along, 98))
    return tips


def finger_state(F, side, co=None, joints=None):
    """The section report of geo.finger_report at three levels along the fingers: at the web (35 % of
    the way from the first to the last joint, where real fingers are still joined), in the middle (55 %)
    and near the tips (85 %). A pair counts as fused when it shares a loop in the middle or near the
    tips; the web's own loops are reported, not judged."""
    ob = F.ob
    co = mm.coords(ob) if co is None else co
    tv, _ = mm.triangles(ob)
    J = joints or (mm.joints_now(F) if F.arm is not None else F.joints)
    w = geo.finger_report(co, tv, J, side, level=0.35)
    a = geo.finger_report(co, tv, J, side, level=0.55)
    b = geo.finger_report(co, tv, J, side, level=0.85)
    fused = sorted(set(a['fused_pairs']) | set(b['fused_pairs']))
    necks_low = dict(w['necks'])
    necks_low.update({k: v for k, v in a['necks'].items() if k not in necks_low or necks_low[k]['thickness_mm'] == 0.0})
    return {'at_the_web': {k: w[k] for k in ('loops', 'fused_pairs')},
            'in_the_middle': {k: a[k] for k in ('loops', 'fused_pairs', 'min_gap_mm')},
            'near_the_tips': {k: b[k] for k in ('loops', 'fused_pairs', 'min_gap_mm')},
            'fused_pairs': fused, 'joined_at_the_web': sorted(w['fused_pairs']),
            'gaps_between_the_four_fingers': 3 - len(fused), '_necks': (necks_low, b['necks']),
            '_cut_pairs': sorted(set(w['fused_pairs']) | set(fused))}


def separate_fingers(F, side, slot=0.0018, mat_index=None):
    """Part fused fingers: for every neighbouring pair that shares a loop in the hand's cross-section,
    cut a slot of `slot` metres along the plane through the two necks of that shared loop (near the
    knuckles and near the tips) that holds the palm's normal, from where real fingers part (0.45 of the
    first joint's length past the knuckle) to the tips; close each finger's cut side with a flat wall;
    then give every finger's vertices to its own bones only. Works on the rest mesh, before posing.
    Returns what was cut."""
    ob = F.ob
    J = F.rest_joints
    H = geo.hand_frame(J, side)
    f0, n = H['f0'], H['n']
    g = lambda nm: np.asarray(J['%s_%s' % (nm, side)], dtype=float)
    st = finger_state(F, side, joints=J)
    necks_a, necks_b = st.pop('_necks')
    rec = {'before': {k: v for k, v in st.items() if not k.startswith('_')}, 'cuts': {}}
    names = [vg.name for vg in ob.vertex_groups]
    planes = {}
    for a, b in zip(FINGERS[:-1], FINGERS[1:]):
        key = a + '|' + b
        if key not in st['_cut_pairs']:
            continue
        pa = np.array(necks_a[key]['point']) if key in necks_a else (g(a + '_01') + g(b + '_01') + g(a + '_02') + g(b + '_02')) / 4
        pb = np.array(necks_b[key]['point']) if key in necks_b else (g(a + '_03') + g(b + '_03')) / 2
        along = geo.unit(pb - pa)
        along = geo.unit(along - n * float(along @ n))
        normal = geo.unit(np.cross(along, n))
        if float(normal @ (g(a + '_02') - g(b + '_02'))) < 0:
            normal = -normal                                   # the normal points to finger a
        k1 = (g(a + '_01') + g(b + '_01')) / 2
        seg = (np.linalg.norm(g(a + '_02') - g(a + '_01')) + np.linalg.norm(g(b + '_02') - g(b + '_01'))) / 2
        web = k1 + f0 * (0.45 * seg)
        planes[key] = {'p': pa, 'normal': normal, 'web': web, 'a': a, 'b': b}
    if not planes:
        rec['applied'] = False
        rec['why'] = 'no fused pair found in the sections: nothing to cut'
        return rec
    bm = bmesh.new()
    bm.from_mesh(ob.data)
    dl = bm.verts.layers.deform.verify()
    gi_of = {nm: i for i, nm in enumerate(names)}

    def fam(v, fingers):
        dv = v[dl]
        return sum(dv[gi] for gi in dv.keys() if any(names[gi].startswith(f + '_0') and names[gi].endswith('_' + side) for f in fingers))
    capped = 0
    for key, P in planes.items():
        p, nrm, web = P['p'], P['normal'], P['web']

        def in_region(f):
            c = np.array(f.calc_center_median())
            if float((c - web) @ f0) < 0.0:
                return False
            if abs(float((c - p) @ nrm)) > 0.02 or abs(float((c - p) @ n)) > 0.03:
                return False
            return all(fam(v, (P['a'], P['b'])) > 0.5 for v in f.verts)
        cut_sides = []
        for sgn in (1.0, -1.0):
            faces = [f for f in bm.faces if in_region(f)]
            if not faces:
                break
            geom = faces + list({e for f in faces for e in f.edges}) + list({v for f in faces for v in f.verts})
            bmesh.ops.bisect_plane(bm, geom=geom, dist=1e-7, plane_co=(p + nrm * (sgn * slot / 2)).tolist(),
                                   plane_no=nrm.tolist(), clear_inner=False, clear_outer=False)
        # the slab between the two cuts goes
        dead = []
        for f in bm.faces:
            if not in_region(f):
                continue
            ds = [float((np.array(v.co) - p) @ nrm) for v in f.verts]
            if max(abs(d) for d in ds) <= slot / 2 + 2e-6:
                dead.append(f)
        if not dead:
            rec['cuts'][key] = {'applied': False, 'why': 'the plane met no faces'}
            continue
        bmesh.ops.delete(bm, geom=dead, context='FACES')
        # close each side: the boundary edges that lie on that side's plane
        walls = 0
        for sgn in (1.0, -1.0):
            edges = []
            for e in bm.edges:
                if not e.is_boundary:
                    continue
                ds = [float((np.array(v.co) - p) @ nrm) - sgn * slot / 2 for v in e.verts]
                if max(abs(d) for d in ds) < 3e-6 and all(float((np.array(v.co) - web) @ f0) > -0.004 for v in e.verts) \
                        and all(abs(float((np.array(v.co) - p) @ n)) < 0.035 for v in e.verts):
                    edges.append(e)
            if len(edges) < 3:
                continue
            # close open chains with one edge between their two ends
            deg = {}
            for e in edges:
                for v in e.verts:
                    deg[v] = deg.get(v, 0) + 1
            ends = [v for v, d in deg.items() if d == 1]
            extra = []
            if len(ends) == 2:
                e_new = bm.edges.get(ends) or bm.edges.new(ends)
                extra.append(e_new)
            elif len(ends) > 2:
                # several pieces: pair the ends that are nearest to each other
                rest = list(ends)
                while len(rest) >= 2:
                    v0 = rest.pop(0)
                    j = min(range(len(rest)), key=lambda i: (rest[i].co - v0.co).length)
                    v1 = rest.pop(j)
                    extra.append(bm.edges.get((v0, v1)) or bm.edges.new((v0, v1)))
            res = bmesh.ops.triangle_fill(bm, use_beauty=True, use_dissolve=False, edges=edges + extra,
                                          normal=(nrm * -sgn).tolist())
            new_faces = [x for x in res['geom'] if isinstance(x, bmesh.types.BMFace)]
            for f in new_faces:
                f.smooth = False
                if mat_index is not None:
                    f.material_index = mat_index
            walls += len(new_faces)
        capped += walls
        rec['cuts'][key] = {'applied': walls > 0, 'removed_faces': len(dead), 'wall_faces': walls,
                            'plane_point': [round(float(x), 4) for x in p], 'plane_normal': [round(float(x), 3) for x in nrm]}
    # the far end of every slot (the new web between two fingers) and any other edge the cuts left open
    kn0 = H['knuckles']
    open_edges = [e for e in bm.edges if e.is_boundary and all((np.array(v.co) - kn0).__abs__().max() < 0.12 for v in e.verts)
                  and all(fam(v, FINGERS) > 0.3 for v in e.verts)]
    web_faces = 0
    if open_edges:
        res = bmesh.ops.holes_fill(bm, edges=open_edges, sides=0)
        for f in res.get('faces', []):
            f.smooth = False
            if mat_index is not None:
                f.material_index = mat_index
            web_faces += 1
    rec['web_faces'] = web_faces
    rec['open_edges_left'] = len([e for e in bm.edges if e.is_boundary and all((np.array(v.co) - kn0).__abs__().max() < 0.12 for v in e.verts)])
    # each finger's vertices to its own bones: territory by the planes between the bones
    order = list(FINGERS)
    mids = {}
    for a, b in zip(order[:-1], order[1:]):
        key = a + '|' + b
        if key in planes:
            mids[key] = (planes[key]['p'], planes[key]['normal'])
        else:
            pa = (g(a + '_01') + g(b + '_01')) / 2
            pb = (g(a + '_03') + g(b + '_03')) / 2
            along = geo.unit(pb - pa)
            nm = geo.unit(np.cross(along - n * float(along @ n), n))
            if float(nm @ (g(a + '_02') - g(b + '_02'))) < 0:
                nm = -nm
            mids[key] = (pa, nm)
    kn = H['knuckles']
    moved = 0
    for v in bm.verts:
        if fam(v, FINGERS) < 0.5:
            continue
        c = np.array(v.co)
        if float((c - kn) @ f0) < 0.004:
            continue
        own = order[-1]
        for a, b in zip(order[:-1], order[1:]):
            p, nm = mids[a + '|' + b]
            if float((c - p) @ nm) > 0:
                own = a
                break
        dv = v[dl]
        for gi in list(dv.keys()):
            nm_ = names[gi]
            if not nm_.endswith('_' + side):
                continue
            for f in FINGERS:
                if f != own and nm_.startswith(f + '_0'):
                    tgt = gi_of.get(own + nm_[len(f):])
                    if tgt is not None:
                        dv[tgt] = (dv[tgt] if tgt in dv else 0.0) + dv[gi]
                        del dv[gi]
                        moved += 1
                    break
    bmesh.ops.triangulate(bm, faces=[f for f in bm.faces if len(f.verts) > 3])
    bm.normal_update()
    bm.to_mesh(ob.data)
    bm.free()
    ob.data.update()
    rec['reweighted_influences'] = moved
    rec['applied'] = capped > 0
    rec['after'] = {k: v for k, v in finger_state(F, side, joints=J).items() if not k.startswith('_')}
    return rec


def spread_fingers(F, fan=(-12.0, -4.0, 4.0, 12.0), thumb=25.0, straighten=True):
    """Fan the four fingers about the palm's normal at their first joints by the JSON's angles (the
    forefinger and the middle finger towards the thumb side, the ring and little finger away from it),
    lay them in the palm's plane with every joint straight, and take the thumb `thumb` degrees away from
    the forefinger."""
    out = {}
    for side in 'lr':
        tips = _fingertips(F, side)
        J = mm.joints_now(F)
        H = geo.hand_frame(J, side)
        n, k = H['n'], H['k']
        rec = {'fan_deg': {}}
        for f, ang in zip(FINGERS, fan):
            j1, j2, j3 = (f + '_0%d_%s' % (i, side) for i in (1, 2, 3))
            d1 = geo.unit(J[j2] - J[j1])
            if straighten:
                flat = geo.unit(d1 - n * float(d1 @ n))        # the first joint: no curl out of the palm's plane
                mm.turn_bone(F, j1, geo.rotation_between(d1, flat))
                d1 = flat
            # the sign that moves the tip towards the forefinger side for negative JSON angles
            toward_index = 1.0 if float(np.cross(n, d1) @ k) > 0 else -1.0
            mm.turn_bone(F, j1, geo.axis_angle(n, -ang * toward_index))
            rec['fan_deg'][f] = ang
            if straighten:
                Jn = mm.joints_now(F)
                d1 = geo.unit(Jn[j2] - Jn[j1])
                mm.point_bone(F, j2, j3, d1)
                # the last joint: its tip (from the mesh, rest pose) carried through the pose so far
                pb = F.arm.pose.bones[j3]
                rest_tip = tips.get(f)
                if rest_tip is not None:
                    M = np.array(pb.matrix) @ np.linalg.inv(np.array(pb.bone.matrix_local))
                    tip_now = (M @ np.append(rest_tip, 1.0))[:3]
                    cur = tip_now - np.array(pb.head)
                    if np.linalg.norm(cur) > 1e-4:
                        mm.turn_bone(F, j3, geo.rotation_between(cur, d1))
        # thumb: away from the forefinger, in the palm's plane
        t1, t2 = 'thumb_01_' + side, 'thumb_02_' + side
        if t1 in F.arm.pose.bones and thumb:
            Jn = mm.joints_now(F)
            dt = geo.unit(Jn[t2] - Jn[t1])
            di = geo.unit(Jn['index_02_' + side] - Jn['index_01_' + side])
            before = geo.angle_deg(dt, di)
            for sgn in (1.0, -1.0):
                Rt = geo.axis_angle(n, thumb * sgn)
                if geo.angle_deg(Rt @ dt, di) > before:
                    mm.turn_bone(F, t1, Rt)
                    break
            Jn = mm.joints_now(F)
            rec['thumb_to_forefinger_deg'] = {'before': round(before, 1),
                                              'after': round(geo.angle_deg(Jn[t2] - Jn[t1], Jn['index_02_' + side] - Jn['index_01_' + side]), 1)}
        out[side] = rec
    return out
