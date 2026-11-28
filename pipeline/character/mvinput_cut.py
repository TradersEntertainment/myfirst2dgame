"""character.mvinput, the surgery on the frozen figure: the head graft and the band of skin over its
seam, the bone step (soft displacements at landmarks found on the mesh), the nape and the knot, and the
coat's hem, back vent, flare and hint of waist. Runs inside bpy; every function returns the numbers it
measured, before and after.

Figure space: metres, Z up, front -Y, her left +X.
"""
import math

import bmesh
import bpy
import numpy as np

from . import mvinput_geo as geo
from . import mvinput_mesh as mm

Z = mm.ZONE_ID


def _zone_layer(bm):
    lay = bm.faces.layers.int.get('zone')
    if lay is None:
        lay = bm.faces.layers.int.new('zone')
    return lay


def _flood(start_faces, ok):
    """Faces reachable from start_faces across edges through faces for which ok(face) holds."""
    seen = set(f for f in start_faces if ok(f))
    todo = list(seen)
    while todo:
        f = todo.pop()
        for e in f.edges:
            for g in e.link_faces:
                if g not in seen and ok(g):
                    seen.add(g)
                    todo.append(g)
    return seen


def _fill_chains(bm, edges, normal, mat_index=None, smooth=False):
    """Close every open chain among `edges` with one new edge between its two ends, then fill the
    loops with triangles. Returns the new faces."""
    if len(edges) < 2:
        return []
    deg = {}
    for e in edges:
        for v in e.verts:
            deg.setdefault(v, []).append(e)
    ends = [v for v, es in deg.items() if len(es) == 1]
    extra = []
    # pair the two ends of each chain: walk from an end to the other end
    used = set()
    for v0 in ends:
        if v0 in used:
            continue
        cur, prev = v0, None
        while True:
            nxt = [e for e in deg[cur] if e is not prev]
            if not nxt:
                break
            prev = nxt[0]
            cur = prev.other_vert(cur)
            if len(deg[cur]) != 2:
                break
        used.add(v0)
        used.add(cur)
        if cur is not v0 and len(deg[cur]) == 1:
            extra.append(bm.edges.get((v0, cur)) or bm.edges.new((v0, cur)))
    res = bmesh.ops.triangle_fill(bm, use_beauty=True, use_dissolve=False, edges=list(edges) + extra,
                                  normal=tuple(float(x) for x in normal))
    faces = [x for x in res['geom'] if isinstance(x, bmesh.types.BMFace)]
    for f in faces:
        f.smooth = smooth
        if mat_index is not None:
            f.material_index = mat_index
    return faces


def material_slot(ob, mat):
    """Index of `mat` among the object's materials (added if it is not there)."""
    for i, m in enumerate(ob.data.materials):
        if m is mat:
            return i
    ob.data.materials.append(mat)
    return len(ob.data.materials) - 1


# ---------------------------------------------------------------------------------------------
# landmarks
# ---------------------------------------------------------------------------------------------

def head_landmarks(F, ob=None, head_joint=None):
    """Crown, chin (pogonion and menton), the head's midline and, when the surfaces are named, the
    jaw corners and cheek points, all found on the mesh."""
    ob = ob or F.ob
    co = mm.coords(ob)
    tv, _ = mm.triangles(ob)
    hj = np.asarray(head_joint if head_joint is not None else F.joints['head'], dtype=float)
    zone = mm.get_face_int(ob, 'zone')
    near = np.linalg.norm(co[:, :2] - hj[:2], axis=1) < 0.20
    crown = float(co[near & (co[:, 2] > hj[2] - 0.05), 2].max())
    skin_f = (zone == Z['skin']) | (zone == Z['other']) if zone is not None else None
    # the face's own midline: the middle of its width at cheek level, in front of the ears (the rig's
    # head joint can sit several millimetres off it)
    x_mid = float(hj[0])
    if zone is not None:
        sv = mm.vertex_any(tv, zone == Z['skin'], len(co))
        k0 = F.height / 1.66
        m = sv & (co[:, 2] > hj[2] + 0.03 * k0) & (co[:, 2] < hj[2] + 0.07 * k0) & (co[:, 1] < hj[1] - 0.02 * k0) \
            & (np.abs(co[:, 0] - hj[0]) < 0.12 * k0)
        if m.sum() > 20:
            x_mid = float((np.percentile(co[m, 0], 1) + np.percentile(co[m, 0], 99)) / 2.0)
    chin = geo.chin_landmark(co, tv, np.array([x_mid, hj[1], hj[2]]), skin_f)
    out = {'crown_z': crown, 'head_joint': hj.tolist(), 'x_mid': x_mid, 'face_midline_off_the_joint_m': round(x_mid - float(hj[0]), 4)}
    if chin is None:
        return out
    out.update(chin)
    out['crown_to_chin_m'] = round(crown - chin['menton'][2], 4)
    if zone is not None:
        skin_v = mm.vertex_any(tv, zone == Z['skin'], len(co))
        out.update(geo.face_landmarks(co, skin_v, chin['menton'], crown, x_mid, float(hj[1])))
    return out


def collar_at_the_back(B):
    """On the body: the top of the shirt collar and of the coat collar behind the neck (the point, not
    only its height), and where the bare nape is."""
    ob = B.ob
    co = mm.coords(ob)
    tv, _ = mm.triangles(ob)
    zone = mm.get_face_int(ob, 'zone')
    n2, hd = np.asarray(B.joints['neck_02']), np.asarray(B.joints['head'])
    c = co[tv].mean(1)
    k = B.height / 1.66
    back = (np.abs(c[:, 0] - n2[0]) < 0.045 * k) & (c[:, 1] > n2[1] + 0.02 * k) & (c[:, 1] < n2[1] + 0.15 * k) \
        & (c[:, 2] > n2[2] - 0.10 * k) & (c[:, 2] < hd[2] + 0.02 * k)
    out = {}
    for name in ('shirt', 'coat'):
        m = back & (zone == Z[name])
        if m.any():
            p = co[tv[m]].reshape(-1, 3)
            i = int(np.argmax(p[:, 2]))
            out[name + '_top_z'] = round(float(p[i, 2]), 4)
            out[name + '_top_y'] = round(float(p[i, 1]), 4)
        else:
            out[name + '_top_z'] = None
    m = back & (zone == Z['skin']) & (np.abs(c[:, 0] - n2[0]) < 0.02 * k)
    if m.any():
        p = co[tv[m]].reshape(-1, 3)
        out['nape_y'] = round(float(np.median(p[:, 1])), 4)
        out['nape_skin_top_z'] = round(float(p[:, 2].max()), 4)
    else:
        out['nape_y'] = round(float(n2[1] + 0.045 * k), 4)
    return out


# ---------------------------------------------------------------------------------------------
# the head graft
# ---------------------------------------------------------------------------------------------

def graft_head(B, D, crown_to_chin=0.22, above_collar=0.015, below_neck02=0.006, jaw_clear=0.010):
    """Put the donor's head on the body. The donor (a frozen figure in its own figure space) is scaled
    about its neck_02 joint so that crown to chin is `crown_to_chin` and moved so that joint lies on the
    body's. One plane cuts both: it passes `above_collar` over the top of the body's shirt collar behind
    the neck and `below_neck02` under the neck_02 joint, so it runs along the collar line, high at the
    back and low at the throat. The body loses what is above it. The donor is kept whole (hidden) and the
    head that is shown is cut from it by derive_head(), so later steps can still reshape the whole head
    and cut again. Returns the record."""
    rec = {}
    LD = head_landmarks(D)
    if 'menton' not in LD:
        return {'applied': False, 'why': 'no chin found on the head donor'}
    s = crown_to_chin / LD['crown_to_chin_m']
    nd, nb = np.asarray(D.joints['neck_02']), np.asarray(B.joints['neck_02'])
    hd_d, hd_b = np.asarray(D.joints['head']), np.asarray(B.joints['head'])
    rec['donor'] = {'crown_to_chin_before_m': LD['crown_to_chin_m'], 'scale': round(float(s), 4),
                    'crown_to_chin_after_m': round(LD['crown_to_chin_m'] * s, 4)}
    rec['neck_line_differs_deg'] = round(geo.angle_deg(hd_d - nd, hd_b - nb), 1)
    rec['orientation'] = ('kept as the donor stands (both figures were turned to the same front by the rig cue); '
                          'the neck lines differ by %.1f deg, which the band over the seam takes up; the face stays level' % rec['neck_line_differs_deg'])

    def T(p):
        return nb + s * (np.asarray(p, dtype=float) - nd)
    mm.set_coords(D.ob, T(mm.coords(D.ob)))
    D.joints = {k: T(v) for k, v in D.joints.items()}
    LD = head_landmarks(D)
    # the plane
    col = collar_at_the_back(B)
    rec['body_collar'] = col
    which = 'shirt' if col['shirt_top_z'] is not None else ('coat' if col['coat_top_z'] is not None else None)
    if which is None:
        return dict(rec, applied=False, why='no collar found behind the body\'s neck')
    A = np.array([nb[0], col[which + '_top_y'], col[which + '_top_z'] + above_collar])
    Bp = nb - np.array([0.0, 0.0, below_neck02])
    slope = (A[2] - Bp[2]) / max(A[1] - Bp[1], 1e-4)
    slope = min(max(slope, 0.0), 1.3)
    men = np.asarray(LD['menton'])

    def clear(sl):
        n = geo.unit([0.0, -sl, 1.0])
        return float((men - A) @ n)
    first = slope
    while clear(slope) < jaw_clear and slope < 1.6:
        slope += 0.02
    n = geo.unit([0.0, -slope, 1.0])
    rec['plane'] = {'anchored_on': 'the top of the %s collar behind the neck' % which,
                    'point': [round(float(x), 4) for x in A], 'normal': [round(float(x), 4) for x in n],
                    'tilt_deg': round(math.degrees(math.atan(slope)), 1),
                    'above_the_collar_top_m': round(float(above_collar), 4),
                    'z_at_the_nape_skin': round(float(A[2] - slope * (A[1] - col['nape_y'])), 4),
                    'z_under_neck_02': round(float(A[2] - slope * (A[1] - nb[1])), 4), 'neck_02_z': round(float(nb[2]), 4),
                    'coat_collar_top_z': col.get('coat_top_z'),
                    'under_the_chin_m': round(clear(slope), 4),
                    'steepened_for_the_jaw': bool(slope > first + 1e-9)}
    # centre the donor's neck on the body's neck where the plane cuts them (joints of two auto-rigs do
    # not sit at the same place inside two necks)
    def neck_centroid(ob, zone_ok):
        co_ = mm.coords(ob)
        tv_, _ = mm.triangles(ob)
        zn = mm.get_face_int(ob, 'zone')
        cen = co_[tv_].mean(1)
        near = (np.hypot(cen[:, 0] - nb[0], cen[:, 1] - nb[1]) < 0.085) & (np.abs((cen - A) @ n) < 0.03) & np.isin(zn, zone_ok)
        segs, _ = geo.plane_section(co_, tv_, A, n, near)
        loops = [(p_, c_) for p_, c_ in geo.chain_segments(segs) if len(p_) >= 8]
        if not loops:
            return None
        p_ = max(loops, key=lambda lc: geo.loop_length(lc[0], lc[1]))[0]
        q = geo.resample_loop(p_, 64)
        return q.mean(0)
    cb = neck_centroid(B.ob, (Z['skin'], Z['other'], Z['hair']))
    cd = neck_centroid(D.ob, (Z['skin'], Z['other'], Z['hair']))
    if cb is not None and cd is not None:
        shift = np.array([cb[0] - cd[0], cb[1] - cd[1], 0.0])
        if np.linalg.norm(shift) < 0.03:
            mm.set_coords(D.ob, mm.coords(D.ob) + shift)
            D.joints = {k_: v_ + shift for k_, v_ in D.joints.items()}
            men = men + shift
            rec['neck_centred_on_neck_m'] = [round(float(x), 4) for x in shift[:2]]
        else:
            rec['neck_centred_on_neck_m'] = 'not done: the two neck sections are %.3f m apart, which is not a neck' % float(np.linalg.norm(shift))
    else:
        rec['neck_centred_on_neck_m'] = 'not done: a neck section was not found'
    # two necks of two figures do not have the same girth: widen (or narrow) the donor's neck to the
    # body's outline where the plane cuts them, fading out 3 cm above the cut, so they meet without a step
    def neck_profile(ob, zone_ok, centre):
        co_ = mm.coords(ob)
        tv_, _ = mm.triangles(ob)
        zn = mm.get_face_int(ob, 'zone')
        cen = co_[tv_].mean(1)
        near = (np.hypot(cen[:, 0] - centre[0], cen[:, 1] - centre[1]) < 0.085) & (np.abs((cen - A) @ n) < 0.03) & np.isin(zn, zone_ok)
        segs, _ = geo.plane_section(co_, tv_, A, n, near)
        if len(segs) < 6:
            return None, 0
        prof, have = geo.radial_profile(segs.reshape(-1, 3), centre, bins=72, axis_dir=n)
        return prof, int(have.sum())
    nd2, hd2 = np.asarray(D.joints['neck_02']), np.asarray(D.joints['head'])
    ad = geo.unit(hd2 - nd2)
    cpl = nd2 + ad * (float((A - nd2) @ n) / float(ad @ n))          # where the neck's axis meets the plane
    pb, seen_b = neck_profile(B.ob, (Z['skin'], Z['other'], Z['hair']), cpl)
    pd_, seen_d = neck_profile(D.ob, (Z['skin'], Z['other'], Z['hair']), cpl)
    if pb is not None and pd_ is not None and seen_b >= 24 and seen_d >= 36:
        ratio = np.clip(pb / np.maximum(pd_, 1e-6), 0.88, 1.25)
        for _ in range(3):
            ratio = (np.roll(ratio, 1) + 2 * ratio + np.roll(ratio, -1)) / 4.0
        co_d = mm.coords(D.ob).copy()
        tvd, _ = mm.triangles(D.ob)
        zd = mm.get_face_int(D.ob, 'zone')
        soft_v = mm.vertex_any(tvd, np.isin(zd, (Z['skin'], Z['other'], Z['hair'])), len(co_d))
        hard_v = mm.vertex_any(tvd, np.isin(zd, (Z['coat'], Z['shirt'])), len(co_d))
        dd = (co_d - A) @ n
        q = co_d - cpl - np.outer((co_d - cpl) @ n, n)
        rq = np.linalg.norm(q, axis=1)
        angq = np.arctan2(q[:, 0], q[:, 1])
        wq = np.where(dd >= 0, geo.smoothstep(1.0 - dd / 0.03), 1.0)
        mq = soft_v & ~hard_v & (rq < 0.085) & (dd > -0.03) & (dd < 0.03)
        f = 1.0 + (geo.radial_lookup(ratio, angq[mq]) - 1.0) * wq[mq]
        co_d[mq] = cpl + q[mq] * f[:, None] + np.outer(dd[mq], n)
        mm.set_coords(D.ob, co_d)
        rec['neck_matched_to_body'] = {'girth_ratio_median': round(float(np.median(ratio)), 3), 'ratio_range': [round(float(ratio.min()), 3), round(float(ratio.max()), 3)],
                                       'vertices_moved': int(mq.sum()), 'largest_move_mm': round(float((rq[mq] * np.abs(f - 1.0)).max()) * 1000, 1) if mq.any() else 0.0,
                                       'directions_seen_body': seen_b, 'directions_seen_head': seen_d, 'fades_out_above_cut_m': 0.03}
    else:
        rec['neck_matched_to_body'] = 'not done: too little of a neck outline was found (body %s, head %s directions of 72)' % (seen_b, seen_d)
    # the body: cut the neck, drop the head
    LB = head_landmarks(B)
    chin_b = LB['menton'][2] if 'menton' in LB else hd_b[2] - 0.05
    ob = B.ob
    bm = bmesh.new()
    bm.from_mesh(ob.data)
    zl = _zone_layer(bm)
    soft = (Z['skin'], Z['hair'], Z['other'])

    def near_neck(f, r=0.14):
        c = f.calc_center_median()
        return math.hypot(c.x - nb[0], c.y - nb[1]) < r and c.z > nb[2] - 0.13

    faces = [f for f in bm.faces if f[zl] in soft and near_neck(f)]
    geom = faces + list({e for f in faces for e in f.edges}) + list({v for f in faces for v in f.verts})
    bmesh.ops.bisect_plane(bm, geom=geom, dist=1e-6, plane_co=A.tolist(), plane_no=n.tolist(),
                           clear_inner=False, clear_outer=False)

    def above(f, eps=0.0004):
        c = np.array(f.calc_center_median())
        return float((c - A) @ n) > eps

    def body_head(f):
        return near_neck(f, 0.22) and above(f) and (f[zl] in soft or f.calc_center_median().z > chin_b - 0.005)
    top_face = max((f for f in bm.faces if near_neck(f, 0.2)), key=lambda f: f.calc_center_median().z)
    dead = _flood([top_face], body_head)
    rec['body_faces_removed'] = len(dead)
    bmesh.ops.delete(bm, geom=list(dead), context='FACES')
    bmesh.ops.triangulate(bm, faces=[f for f in bm.faces if len(f.verts) > 3])
    bm.to_mesh(ob.data)
    bm.free()
    ob.data.update()
    D.ob.name = 'donor_whole'
    D.ob.hide_render = True
    B.notes['donor'] = D.ob
    B.notes['cut'] = {'point': A, 'normal': n}
    B.notes['donor_joints'] = {k: D.joints[k] for k in ('neck_01', 'neck_02', 'head') if k in D.joints}
    B.notes['donor_chin_z'] = float(men[2])
    B.notes['collar'] = col
    rec['head_piece'] = derive_head(B)
    rec['applied'] = True
    return rec


def derive_head(B):
    """(Re)make the head that is shown: a copy of the whole donor, cut by the graft's plane, keeping
    what lies above it and hangs together with the crown through skin and hair (a collar that touches
    the neck above the plane is left behind)."""
    if B.head is not None:
        old = B.head
        B.head = None
        me = old.data
        bpy.data.objects.remove(old, do_unlink=True)
        if me.users == 0:
            bpy.data.meshes.remove(me)
    src = B.notes['donor']
    A, n = B.notes['cut']['point'], B.notes['cut']['normal']
    chin_z = B.notes.get('donor_chin_z', A[2])
    ob = src.copy()
    ob.data = src.data.copy()
    ob.name = 'head'
    ob.hide_render = False
    bpy.context.scene.collection.objects.link(ob)
    bm = bmesh.new()
    bm.from_mesh(ob.data)
    zl = _zone_layer(bm)
    soft = (Z['skin'], Z['hair'], Z['other'])
    faces = [f for f in bm.faces if abs(float((np.array(f.calc_center_median()) - A) @ n)) < 0.06]
    geom = faces + list({e for f in faces for e in f.edges}) + list({v for f in faces for v in f.verts})
    bmesh.ops.bisect_plane(bm, geom=geom, dist=1e-6, plane_co=A.tolist(), plane_no=n.tolist(),
                           clear_inner=False, clear_outer=False)

    def keepable(f):
        c = np.array(f.calc_center_median())
        return float((c - A) @ n) > 0.0004 and (f[zl] in soft or c[2] > chin_z - 0.005)
    top_face = max(bm.faces, key=lambda f: f.calc_center_median().z)
    keep = _flood([top_face], keepable)
    dead = [f for f in bm.faces if f not in keep]
    bmesh.ops.delete(bm, geom=dead, context='FACES')
    bmesh.ops.triangulate(bm, faces=[f for f in bm.faces if len(f.verts) > 3])
    bm.to_mesh(ob.data)
    bm.free()
    ob.data.update()
    B.head = ob
    co = mm.coords(ob)
    return {'triangles': int(len(ob.data.polygons)), 'lowest_z': round(float(co[:, 2].min()), 4),
            'crown_z': round(float(co[:, 2].max()), 4)}


def neck_centre(B, z):
    """The neck's centre line at height z (through the grafted head's neck_02 and head joints)."""
    J = B.notes.get('donor_joints') or B.joints
    a, b = np.asarray(J['neck_02'], dtype=float), np.asarray(J['head'], dtype=float)
    t = (np.asarray(z, dtype=float) - a[2]) / (b[2] - a[2])
    return a[0] + t * (b[0] - a[0]), a[1] + t * (b[1] - a[1])


def _neck_loop(B, ob, p0, n, mask, count, centre):
    """The neck's outline in the plane (p0, n) as `count` points, one in each direction about the neck's
    centre (so two outlines always correspond point to point), counter-clockwise about n from the back.
    Each point is where a ray from the centre, in the plane, first meets the surface: exact, and it
    finds a neck that a collar hides from outside. A direction with no surface within 9 cm takes its
    radius from its neighbours. Returns (points (count, 3), how it was found)."""
    from mathutils.bvhtree import BVHTree
    co = mm.coords(ob)
    tv, _ = mm.triangles(ob)
    cen = co[tv].mean(1)
    near = np.linalg.norm(cen - centre, axis=1) < 0.13
    if mask is not None:
        near &= mask
    if near.sum() < 8:
        return None, 'no surface'
    used = np.unique(tv[near])
    remap = -np.ones(len(co), dtype=np.int64)
    remap[used] = np.arange(len(used))
    tree = BVHTree.FromPolygons(co[used].tolist(), remap[tv[near]].tolist())
    ang = (np.arange(count) + 0.5) / count * 2 * math.pi - math.pi
    dirs = np.stack([np.sin(ang), np.cos(ang), -(n[0] * np.sin(ang) + n[1] * np.cos(ang)) / n[2]], 1)
    dirs /= np.linalg.norm(dirs, axis=1)[:, None]
    rad = np.full(count, np.nan)
    for i in range(count):
        hit = tree.ray_cast(centre.tolist(), dirs[i].tolist(), 0.09)
        if hit is not None and hit[0] is not None:
            rad[i] = hit[3]
    have = np.isfinite(rad) & (rad > 0.02)
    if have.sum() < count // 4:
        return None, 'only %d of %d directions meet the surface' % (int(have.sum()), count)
    if not have.all():
        idx = np.arange(count)
        rad[~have] = np.interp(idx[~have], idx[have], rad[have], period=count)
    return centre[None, :] + dirs * rad[:, None], '%d of %d directions meet the surface' % (int(have.sum()), count)


def build_bridge(B, mat, band=0.02, count=96, rows=7, lift=0.0008, colour_from=None):
    """The seam's band: a ring of skin from the body's neck half a band below the cut to the head's
    neck half a band above it, lofted between the two outlines and standing a hair proud of both.
    Rebuilt whenever either neck changes. Returns its measurements."""
    old = B.extras.pop('bridge', None)
    if old is not None:
        bpy.data.objects.remove(old, do_unlink=True)
    if B.head is None or 'cut' not in B.notes:
        return {'applied': False, 'why': 'no graft'}
    A, n = B.notes['cut']['point'], B.notes['cut']['normal']
    J = B.notes['donor_joints']
    ax0, ax1 = np.asarray(J['neck_02']), np.asarray(J['head'])
    ad = geo.unit(ax1 - ax0)

    def centre_on(p0):
        t = float((p0 - ax0) @ n) / float(ad @ n)
        return ax0 + ad * t
    zone_b = mm.get_face_int(B.ob, 'zone')
    rings, how, cents = [], [], []
    for ob, off, mask in ((B.ob, -band / 2, (zone_b == Z['skin']) | (zone_b == Z['other'])), (B.head, band / 2, None)):
        p0 = A + n * off
        c = centre_on(p0)
        ring, h = _neck_loop(B, ob, p0, n, mask, count, c)
        rings.append(ring)
        how.append(h)
        cents.append(c)
    if rings[1] is None:
        return {'applied': False, 'why': 'the head has no neck at the cut'}
    if rings[0] is None:
        rings[0] = rings[1] - n * band
        how[0] = 'none found on the body: the head\'s outline carried down'
    verts = []
    # each point of the band climbs evenly from the body's outline to the head's; only its distance
    # from the neck's centre is blended. Where the body's neck is the wider one the band keeps that
    # width up to the cut and comes in above it (and the other way round), so it never dips under
    # the surface it covers
    rb_ = np.linalg.norm(rings[0] - cents[0], axis=1)
    rh_ = np.linalg.norm(rings[1] - cents[1], axis=1)
    sw = geo.smoothstep((rb_ - rh_) / 0.004 + 0.5)              # 1 where the body is clearly wider
    for r in range(rows):
        t = r / (rows - 1)
        h_late = float(geo.smoothstep((t - 0.5) / 0.5))
        h_early = float(geo.smoothstep(t / 0.5))
        h = h_early * (1.0 - sw) + h_late * sw
        c = cents[0] + (cents[1] - cents[0]) * t
        mid = rings[0] * (1.0 - t) + rings[1] * t
        out = mid - c[None, :]
        out /= np.linalg.norm(out, axis=1)[:, None]
        rad = rb_ * (1.0 - h) + rh_ * h + lift * (0.35 + 0.65 * math.sin(math.pi * t))
        verts.append(c[None, :] + out * rad[:, None])
    verts = np.concatenate(verts)
    faces = []
    for r in range(rows - 1):
        for i in range(count):
            a, b_ = r * count + i, r * count + (i + 1) % count
            faces.append((a, b_, b_ + count, a + count))
    me = bpy.data.meshes.new('bridge')
    me.from_pydata(verts.tolist(), [], faces)
    for p in me.polygons:
        p.use_smooth = True
    me.materials.append(mat)
    coloured = False
    if colour_from is not None:
        # each end of the band takes the colour of the skin it lands on (the texels nearest to it on
        # the body's and on the head's texture), and blends from one to the other in between
        from scipy.spatial import cKDTree
        from . import mvinput_paint as paint
        ends = []
        for tex_, ring in zip(colour_from, rings):
            if tex_ is None:
                ends.append(None)
                continue
            pos = tex_.positions()
            near = np.linalg.norm(pos - cents[0], axis=1) < 0.14
            if tex_.zone is not None:
                near &= tex_.zone == Z['skin']
            if near.sum() < 50:
                ends.append(None)
                continue
            tree = cKDTree(pos[near])
            _, idx = tree.query(ring, k=min(24, int(near.sum())))
            lab = tex_.lab()[near][idx].mean(1)
            lab = (np.roll(lab, 2, 0) + np.roll(lab, 1, 0) + lab + np.roll(lab, -1, 0) + np.roll(lab, -2, 0)) / 5.0
            ends.append(lab)
        if ends[0] is None and ends[1] is not None:
            ends[0] = ends[1]
        if ends[1] is None and ends[0] is not None:
            ends[1] = ends[0]
        if ends[0] is not None:
            cols = []
            for r in range(rows):
                h = float(geo.smoothstep(r / (rows - 1)))
                lab = ends[0] * (1 - h) + ends[1] * h
                lin = np.clip(common_lin(lab), 0.0, 1.0)
                cols.append(np.concatenate([lin, np.ones((count, 1))], 1))
            cols = np.concatenate(cols)
            ca = me.color_attributes.new('Col', 'FLOAT_COLOR', 'POINT')
            ca.data.foreach_set('color', cols.reshape(-1))
            me.color_attributes.active_color = ca
            try:
                me.color_attributes.render_color_index = 0
            except Exception:
                pass
            coloured = True
    me.update()
    ob = bpy.data.objects.new('bridge', me)
    bpy.context.scene.collection.objects.link(ob)
    B.extras['bridge'] = ob
    step = np.linalg.norm((rings[0] - cents[0]) - (rings[1] - cents[1]), axis=1)
    return {'applied': True, 'band_m': band, 'rows': rows, 'points_round': count,
            'outline_body': how[0], 'outline_head': how[1],
            'neck_girth_body_m': round(geo.loop_length(rings[0]), 4), 'neck_girth_head_m': round(geo.loop_length(rings[1]), 4),
            'largest_step_between_necks_m': round(float(step.max()), 4), 'median_step_m': round(float(np.median(step)), 4),
            'coloured_from_both_skins': coloured}


def common_lin(lab):
    from . import common
    return common.oklab_to_linear(np.asarray(lab, dtype=float))


# ---------------------------------------------------------------------------------------------
# the bone step
# ---------------------------------------------------------------------------------------------

def bone_step(B, pushes, max_fold_deg=30.0, apply=True):
    """Soft displacements on the grafted head at landmarks found on the mesh.
    pushes: [{'at': 'gonial' | 'midcheek' | 'chin', 'direction': 'inward' | 'outward' | 'down', 'mm': 6, 'radius_mm': 30}]
    Returns (record, displaced coordinates or None). With apply=False nothing is changed (the caller
    renders before and after and may still refuse)."""
    head = B.notes['donor']
    co0 = mm.coords(head).copy()
    tv, _ = mm.triangles(head)
    hj = B.notes['donor_joints']['head']
    L = head_landmarks(B, head, hj)
    rec = {'landmarks': {k: ([round(float(x), 4) for x in v] if isinstance(v, (list, tuple)) else v) for k, v in L.items()},
           'pushes': []}
    if 'menton' not in L:
        rec.update({'applied': False, 'why': 'the chin was not found on the grafted head'})
        return rec, None
    # vertex normals for 'outward'
    nrm = np.zeros_like(co0)
    fn = np.cross(co0[tv[:, 1]] - co0[tv[:, 0]], co0[tv[:, 2]] - co0[tv[:, 0]])
    for k in range(3):
        np.add.at(nrm, tv[:, k], fn)
    disp = np.zeros_like(co0)
    missing = []
    for p in pushes:
        amt, rad = float(p['mm']) / 1000.0, float(p['radius_mm']) / 1000.0
        sides = (('l', 1.0), ('r', -1.0)) if p['at'] in ('gonial', 'midcheek') else (('', 0.0),)
        for side, sx in sides:
            key = p['at'] + ('_' + side if side else '')
            if p['at'] == 'chin':
                centre = np.asarray(L['menton'])
            elif key in L:
                centre = np.asarray(L[key])
            else:
                missing.append(key)
                continue
            if p['direction'] == 'inward':
                d = np.array([-sx, 0.0, 0.0])
            elif p['direction'] == 'down':
                d = np.array([0.0, 0.0, -1.0])
            else:
                near = np.linalg.norm(co0 - centre, axis=1) < 0.012
                d = geo.unit(nrm[near].sum(0)) if near.any() else np.array([sx, -0.5, 0.0])
            disp += geo.soft_push(co0, centre, d, amt, rad)
            rec['pushes'].append({'at': key, 'centre': [round(float(x), 4) for x in centre], 'direction': [round(float(x), 3) for x in geo.unit(d)],
                                  'mm': p['mm'], 'radius_mm': p['radius_mm']})
    if missing:
        rec.update({'applied': False, 'why': 'landmarks not found on the mesh: %s' % ', '.join(missing)})
        return rec, None
    co1 = co0 + disp
    moved = np.linalg.norm(disp, axis=1) > 1e-5
    cr = geo.crease_measure(co0, co1, tv, moved, mm.face_adjacency(tv))
    rec['surface'] = cr
    rec['largest_move_mm'] = round(float(np.linalg.norm(disp, axis=1).max()) * 1000, 2)
    rec['vertices_moved'] = int(moved.sum())
    # what a tape would say: the jaw's width at its corners, the face's length
    if 'gonial_l' in L and 'gonial_r' in L:
        gl = np.linalg.norm(co0 - np.asarray(L['gonial_l']), axis=1).argmin()
        gr = np.linalg.norm(co0 - np.asarray(L['gonial_r']), axis=1).argmin()
        rec['jaw_width_mm'] = {'before': round(float(abs(co0[gl, 0] - co0[gr, 0])) * 1000, 1),
                               'after': round(float(abs(co1[gl, 0] - co1[gr, 0])) * 1000, 1)}
    cm = np.linalg.norm(co0 - np.asarray(L['menton']), axis=1).argmin()
    rec['crown_to_chin_mm'] = {'before': round(float(L['crown_z'] - co0[cm, 2]) * 1000, 1),
                               'after': round(float(L['crown_z'] - co1[cm, 2]) * 1000, 1)}
    creases = cr['flipped'] > 0 or cr['fold_change_max_deg'] > max_fold_deg
    rec['creases'] = bool(creases)
    rec['crease_limit_deg'] = max_fold_deg
    if creases:
        rec.update({'applied': False, 'why': 'the surface creases: the angle between two neighbouring triangles changes by %.1f deg (limit %.0f), %d flipped' % (
            cr['fold_change_max_deg'], max_fold_deg, cr['flipped'])})
        return rec, None
    if apply:
        mm.set_coords(head, co1)
        B.notes['bone_disp'] = disp
        derive_head(B)
        rec['applied'] = True
    return rec, co1


# ---------------------------------------------------------------------------------------------
# the nape and the knot
# ---------------------------------------------------------------------------------------------

def _back_angle(x, y, cx, cy):
    """Angle about the neck's centre: 0 = straight back (+Y), +pi/2 = her left."""
    return np.arctan2(x - cx, y - cy)


def hair_edge_measure(B, ob=None, half_angle_deg=40.0):
    """The lower edge of the hair behind the neck: the lowest hair-zone point in the back sector of the
    head (figure metres), or None when the head has no hair zone there."""
    ob = ob or B.notes['donor']
    co = mm.coords(ob)
    tv, _ = mm.triangles(ob)
    zone = mm.get_face_int(ob, 'zone')
    hj = np.asarray(B.notes['donor_joints']['head'])
    hair_v = mm.vertex_any(tv, zone == Z['hair'], len(co))
    cx, cy = neck_centre(B, co[:, 2])
    ang = _back_angle(co[:, 0], co[:, 1], cx, cy)
    m = hair_v & (np.abs(ang) < math.radians(half_angle_deg)) & (co[:, 2] > hj[2] - 0.06) & (np.hypot(co[:, 0] - cx, co[:, 1] - cy) < 0.16)
    if m.sum() < 5:
        return None
    return float(np.percentile(co[m, 2], 2))


def reshape_nape(B, edge_z, blend_up=0.045, full_until_deg=58.0, none_at_deg=78.0, fill_mat=None):
    """Pull the hair shell's lower back in to the neck: below `edge_z` the back of the head takes the
    radius the neck's own skin has just under the old hair line; above it the pull fades out over
    `blend_up` metres so the skull rounds into the neck instead of ending in a ledge. Heights do not
    change. The hair-zone triangles that end up under the edge become skin. Works on the whole donor;
    the shown head is cut again. Returns the record."""
    src = B.notes['donor']
    co = mm.coords(src).copy()
    tv, _ = mm.triangles(src)
    zone = mm.get_face_int(src, 'zone')
    old_edge = hair_edge_measure(B, src)
    if old_edge is None:
        return {'applied': False, 'why': 'no hair found at the back of the grafted head'}
    rec = {'hair_edge_before_m': round(old_edge, 4), 'hair_edge_target_m': round(float(edge_z), 4)}
    # the neck's radius by direction, from its skin a little under the old hair line
    z_ref = old_edge - 0.006
    skin_f = zone == Z['skin']
    cen = co[tv].mean(1)
    cxr, cyr = neck_centre(B, z_ref)
    near = skin_f & (np.hypot(cen[:, 0] - cxr, cen[:, 1] - cyr) < 0.085) & (np.abs(cen[:, 2] - z_ref) < 0.02)
    segs, _ = geo.plane_section(co, tv, (0.0, 0.0, z_ref), (0.0, 0.0, 1.0), near)
    pts = segs.reshape(-1, 3)
    back = pts[pts[:, 1] > cyr - 0.01] if len(pts) else pts
    if len(back) < 6:
        return dict(rec, applied=False, why='no bare neck found under the old hair line to take the radius from')
    prof, have = geo.radial_profile(back, (cxr, cyr, z_ref), bins=48)
    prof = (np.roll(prof, 1) + 2 * prof + np.roll(prof, -1)) / 4.0
    rec['neck_radius_at_the_back_m'] = round(float(geo.radial_lookup(prof, np.array([0.0]))[0]), 4)
    cx, cy = neck_centre(B, co[:, 2])
    dx, dy = co[:, 0] - cx, co[:, 1] - cy
    r = np.hypot(dx, dy)
    ang = np.arctan2(dx, dy)
    r_ref = geo.radial_lookup(prof, ang)
    a = np.abs(np.degrees(ang))
    w_ang = 1.0 - geo.smoothstep((a - full_until_deg) / (none_at_deg - full_until_deg))
    zz = co[:, 2]
    w_z = np.where(zz <= edge_z, 1.0, 0.5 * (1.0 + np.cos(np.pi * np.clip((zz - edge_z) / blend_up, 0.0, 1.0))))
    soft_v = mm.vertex_any(tv, (zone == Z['hair']) | (zone == Z['skin']) | (zone == Z['other']), len(co))
    hard_v = mm.vertex_any(tv, (zone == Z['coat']) | (zone == Z['shirt']), len(co))
    hair_v = mm.vertex_any(tv, zone == Z['hair'], len(co))
    m = soft_v & ~hard_v & (zz > z_ref - 0.06) & (zz < edge_z + blend_up) & (r > r_ref) & (r < 0.16) & (w_ang > 0)
    w = (w_ang * w_z)[m]
    # what was hair lands a third of a millimetre outside the neck's own skin, never in the same place
    r_new = r_ref[m] + (r[m] - r_ref[m]) * (1.0 - w) + 0.0003 * hair_v[m] * w
    k = r_new / np.maximum(r[m], 1e-9)
    co1 = co.copy()
    co1[m, 0] = cx[m] + dx[m] * k
    co1[m, 1] = cy[m] + dy[m] * k
    rec['vertices_pulled_in'] = int(m.sum())
    rec['largest_pull_mm'] = round(float((r[m] - r_new).max()) * 1000, 1) if m.any() else 0.0
    mm.set_coords(src, co1)
    # the underside of the hair's old rim is now folded flat against the neck (its triangles squashed
    # or turned inside out): take those out and close the gap they leave with plain skin
    def tri_normals(c):
        nn = np.cross(c[tv[:, 1]] - c[tv[:, 0]], c[tv[:, 2]] - c[tv[:, 0]])
        ar = np.linalg.norm(nn, axis=1)
        return nn / np.maximum(ar, 1e-20)[:, None], ar / 2.0
    n0, a0 = tri_normals(co)
    n1, a1 = tri_normals(co1)
    cen = co1[tv].mean(1)
    fcx, fcy = neck_centre(B, cen[:, 2])
    rad = np.stack([cen[:, 0] - fcx, cen[:, 1] - fcy, np.zeros(len(cen))], 1)
    fr = np.linalg.norm(rad, axis=1)
    rad /= np.maximum(fr, 1e-9)[:, None]
    fang = np.arctan2(cen[:, 0] - fcx, cen[:, 1] - fcy)
    moved_f = m[tv].any(1)
    soft_f = (zone == Z['hair']) | (zone == Z['skin']) | (zone == Z['other'])
    folded = moved_f & soft_f & (cen[:, 2] < edge_z + 0.004) & (fr < geo.radial_lookup(prof, fang) + 0.006) \
        & (((n1 * rad).sum(1) < 0.15) | (a1 < 0.10 * a0))
    rec['folded_triangles_removed'] = int(folded.sum())
    if folded.any():
        mi = material_slot(src, fill_mat) if fill_mat is not None else None
        bm = bmesh.new()
        bm.from_mesh(src.data)
        zl = _zone_layer(bm)
        bm.faces.ensure_lookup_table()
        bmesh.ops.delete(bm, geom=[bm.faces[i] for i in np.nonzero(folded)[0]], context='FACES')
        edges = [e for e in bm.edges if e.is_boundary]
        res = bmesh.ops.holes_fill(bm, edges=edges, sides=0)
        new_faces = list(res.get('faces', []))
        for f in new_faces:
            f.smooth = True
            f[zl] = Z['skin']
            if mi is not None:
                f.material_index = mi
        tri_in = [f for f in bm.faces if len(f.verts) > 3]
        if tri_in:
            res2 = bmesh.ops.triangulate(bm, faces=tri_in)
            for f in res2.get('faces', []):
                if mi is not None and f.material_index != mi and f in new_faces:
                    f.material_index = mi
        rec['gap_closed_with_faces'] = len(new_faces)
        rec['open_edges_left'] = len([e for e in bm.edges if e.is_boundary])
        bm.to_mesh(src.data)
        bm.free()
        src.data.update()
        old_co = co1
        co1 = mm.coords(src).copy()
        tv, _ = mm.triangles(src)
        zone = mm.get_face_int(src, 'zone')
        # a displacement kept per vertex (the bone step's) follows its vertices through the change
        if len(co1) != len(old_co):
            from scipy.spatial import cKDTree
            _, nearest = cKDTree(old_co).query(co1)
            for key in ('bone_disp', 'bone_disp_unapplied'):
                if B.notes.get(key) is not None and len(B.notes[key]) == len(old_co):
                    B.notes[key] = B.notes[key][nearest]
    # hair under the edge at the back is bare neck now
    cen = co1[tv].mean(1)
    ccx, ccy = neck_centre(B, cen[:, 2])
    fang = np.abs(np.degrees(np.arctan2(cen[:, 0] - ccx, cen[:, 1] - ccy)))
    under = (zone == Z['hair']) & (cen[:, 2] < edge_z) & (fang < 100.0) & (cen[:, 2] > z_ref - 0.08)
    zone2 = zone.copy()
    zone2[under] = Z['skin']
    mm.set_face_int(src, 'zone', zone2)
    rec['triangles_turned_to_skin'] = int(under.sum())
    B.notes['hair_edge_z'] = float(edge_z)
    B.notes['nape_z_ref'] = float(z_ref)
    derive_head(B)
    rec['hair_edge_after_m'] = round(float(hair_edge_measure(B, src) or edge_z), 4)
    rec['applied'] = True
    return rec


def paint_nape(B, tex, edge_z, back_deg=100.0, skin_lab=None, seed=4):
    """In the head's texture: everything on the back of the head under `edge_z` that is hair-coloured
    becomes skin (the neck's own median colour with a little grain), so the hair ends in one straight
    line. Returns texels painted and the line's height as painted."""
    from . import mvinput_paint as paint
    pos = tex.positions()
    cx, cy = neck_centre(B, pos[:, 2])
    ang = np.abs(np.degrees(np.arctan2(pos[:, 0] - cx, pos[:, 1] - cy)))
    lab = tex.lab()
    L = lab[:, 0]
    C = np.hypot(lab[:, 1], lab[:, 2])
    hdeg = (np.degrees(np.arctan2(lab[:, 2], lab[:, 1])) + 360.0) % 360.0
    skin_c = (C >= 0.05) & (hdeg >= 15) & (hdeg <= 78) & (L >= 0.42)
    z_ref = B.notes.get('nape_z_ref', edge_z - 0.05)
    region = (pos[:, 2] < edge_z) & (pos[:, 2] > z_ref - 0.08) & (ang < back_deg) & (np.hypot(pos[:, 0] - cx, pos[:, 1] - cy) < 0.16)
    m = region & ~skin_c
    if skin_lab is None:
        ref = (np.abs(pos[:, 2] - z_ref) < 0.03) & skin_c & (ang < 150)
        skin_lab = np.median(lab[ref], axis=0) if ref.sum() > 30 else np.median(lab[skin_c], axis=0)
    n = paint.value_noise(pos[m], 220.0, seed) - 0.5
    n2 = paint.value_noise(pos[m], 45.0, seed + 1) - 0.5
    new = np.tile(np.asarray(skin_lab, dtype=float), (int(m.sum()), 1))
    new[:, 0] += 0.018 * n + 0.02 * n2
    tex.set_colours(paint.to_srgb(new).astype(np.float32), m)
    if tex.zone is not None:
        tex.zone = np.where(region, Z['skin'], tex.zone)
    return {'texels_painted': int(m.sum()), 'skin_LCh_used': [round(float(x), 3) for x in paint.lab_lch(skin_lab)]}, m


def add_knot(B, size=(0.07, 0.05, 0.04), above_edge=0.02, turns=1.6, uv_patch=None):
    """A small low knot at the nape: a rope of hair coiled into an oval, `size` metres wide, tall and
    deep, its centre `above_edge` over the hair's edge on the back of the head, sunk a little into the
    hair so it grows out of it. It carries the head's own material; with uv_patch (from
    mvinput_paint.hair_patch) its strands are the hair's own texels. Returns its measurements."""
    old = B.extras.pop('knot', None)
    if old is not None:
        bpy.data.objects.remove(old, do_unlink=True)
    head = B.head
    co = mm.coords(head)
    edge_z = B.notes.get('hair_edge_z')
    if edge_z is None:
        return {'applied': False, 'why': 'the hair edge is not set'}
    wx, wz, wy = size
    zc = edge_z + above_edge
    cx, cy = neck_centre(B, zc)
    # the head's surface straight behind the neck's centre at that height, and its slope there
    def back_y(z):
        m = (np.abs(co[:, 2] - z) < 0.006) & (np.abs(co[:, 0] - cx) < 0.012)
        return float(co[m, 1].max()) if m.any() else None
    y0 = back_y(zc)
    if y0 is None:
        return {'applied': False, 'why': 'no surface found behind the neck at %.3f m' % zc}
    ya, yb = back_y(zc + wz * 0.4) or y0, back_y(zc - wz * 0.4) or y0
    lean = math.atan2(ya - yb, wz * 0.8)                      # the back of the head leans out going up
    out_dir = geo.unit([0.0, math.cos(lean), -math.sin(lean)])
    up_dir = geo.unit([0.0, math.sin(lean), math.cos(lean)])
    side_dir = np.array([1.0, 0.0, 0.0])
    centre = np.array([cx, y0, zc]) + out_dir * (wy * 0.5 - 0.012)   # sunk 12 mm into the hair
    verts, faces, uvs = [], [], []
    # a low cushion under the coil
    seg_u, seg_v = 20, 8
    for j in range(seg_v + 1):
        phi = math.pi * j / seg_v
        for i in range(seg_u):
            th = 2 * math.pi * i / seg_u
            p = centre + side_dir * (0.46 * wx * math.sin(phi) * math.cos(th)) + up_dir * (0.46 * wz * math.sin(phi) * math.sin(th)) \
                + out_dir * (0.30 * wy * math.cos(phi))
            verts.append(p)
            uvs.append((i / seg_u, j / seg_v))
    for j in range(seg_v):
        for i in range(seg_u):
            a = j * seg_u + i
            b = j * seg_u + (i + 1) % seg_u
            faces.append((a, b, b + seg_u, a + seg_u))
    # the coil: a rope that winds inwards and rises towards the middle
    steps, ring = 72, 10
    base = len(verts)
    rope = 0.20 * min(wx, wz) * 1.25
    for s in range(steps + 1):
        t = s / steps
        a = 2 * math.pi * turns * t + 0.6
        rad = 1.0 - 0.80 * t
        cen = centre + side_dir * ((wx / 2 - rope) * rad * math.cos(a)) + up_dir * ((wz / 2 - rope) * rad * math.sin(a)) \
            + out_dir * (wy * 0.5 - rope - 0.004 + 0.006 * math.sin(math.pi * t))
        tan = geo.unit(side_dir * (-(wx / 2 - rope) * math.sin(a)) + up_dir * ((wz / 2 - rope) * math.cos(a)))
        nrm = out_dir
        bin_ = np.cross(tan, nrm)
        rr = rope * (1.0 - 0.30 * t)
        for q in range(ring):
            ph = 2 * math.pi * q / ring + 3.0 * t                 # the strands twist along the rope
            verts.append(cen + nrm * (rr * math.cos(ph)) + bin_ * (rr * math.sin(ph)))
            uvs.append((t, q / ring))
    for s in range(steps):
        for q in range(ring):
            a = base + s * ring + q
            b = base + s * ring + (q + 1) % ring
            faces.append((a, b, b + ring, a + ring))
    me = bpy.data.meshes.new('knot')
    me.from_pydata([tuple(float(x) for x in v) for v in verts], [], faces)
    for p in me.polygons:
        p.use_smooth = True
    uvl = me.uv_layers.new(name='UVMap')
    if uv_patch is not None:
        (u0, v0), ru = uv_patch['centre_uv'], uv_patch['radius_uv']
        sd = np.array(uv_patch['strand_dir'])
        pd = np.array([-sd[1], sd[0]])
        for li, l in enumerate(me.loops):
            t, q = uvs[l.vertex_index]
            # along the rope = along the strands of the patch; round the rope = across them
            uv = np.array([u0, v0]) + sd * ((t * 2.0 % 1.0) * 2 - 1) * ru * 0.85 + pd * (abs((q * 2.0) % 2.0 - 1.0) * 2 - 1) * ru * 0.5
            uvl.data[li].uv = (float(uv[0]), float(uv[1]))
    me.update()
    ob = bpy.data.objects.new('knot', me)
    bpy.context.scene.collection.objects.link(ob)
    if head.data.materials:
        me.materials.append(head.data.materials[0])
    B.extras['knot'] = ob
    kco = np.array([list(v) for v in verts])
    collar = B.notes.get('collar', {})
    top = collar.get('coat_top_z') or collar.get('shirt_top_z')
    rec = {'applied': True, 'size_m': [round(float(np.ptp(kco[:, 0])), 4), round(float(np.ptp(kco @ up_dir)), 4), round(float(np.ptp(kco @ out_dir)), 4)],
           'centre': [round(float(x), 4) for x in centre], 'centre_above_hair_edge_m': round(float(zc - edge_z), 4),
           'bottom_z': round(float(kco[:, 2].min()), 4), 'top_z': round(float(kco[:, 2].max()), 4),
           'stands_out_of_the_hair_m': round(float(((kco - np.array([cx, y0, zc])) @ out_dir).max()), 4),
           'triangles': len(faces) * 2, 'textured_from_hair_texels': uv_patch is not None}
    if top is not None:
        rec['clear_of_collar_m'] = round(float(kco[:, 2].min() - top), 4)
    return rec


def rescale_all(B, height=None):
    """After the graft the crown is the donor's: scale everything about the ground so the figure is
    `height` tall again, the hidden whole donor, the joints and every stored point included.
    Returns the scale that was applied."""
    height = height or B.height
    objs = [o for o in B.objects()]
    z1 = max(float(mm.coords(o)[:, 2].max()) for o in objs)
    z0 = min(float(mm.coords(o)[:, 2].min()) for o in objs)
    s = height / (z1 - z0)
    extra = [B.notes['donor']] if B.notes.get('donor') is not None else []
    for o in objs + extra:
        c = mm.coords(o).copy()
        c[:, 2] -= z0
        mm.set_coords(o, c * s)

    def conv(k, v):
        if k == 'normal' or isinstance(v, (str, bool)) or v is None:
            return v
        if isinstance(v, dict):
            return {kk: conv(kk, vv) for kk, vv in v.items()}
        if isinstance(v, (int, float)):
            return float(v) * s
        if isinstance(v, np.ndarray) and v.dtype.kind == 'f' and v.shape == (3,):
            return v * s
        return v
    for k in ('cut', 'donor_joints', 'donor_chin_z', 'collar', 'hip_joint_z', 'hair_edge_z', 'nape_z_ref', 'hip_line_z', 'body_axis'):
        if k in B.notes:
            B.notes[k] = conv(k, B.notes[k])
    B.joints = {k: np.asarray(v, dtype=float) * s for k, v in B.joints.items()}
    return {'ground_shift_m': round(-z0, 5), 'scale': round(float(s), 5)}


# ---------------------------------------------------------------------------------------------
# the coat
# ---------------------------------------------------------------------------------------------

def _seg_dist(p, a, b):
    """Distance from points p (N, 3) to the segment a-b."""
    ab = b - a
    t = np.clip(((p - a) @ ab) / max(float(ab @ ab), 1e-12), 0.0, 1.0)
    return np.linalg.norm(p - (a + t[:, None] * ab), axis=1)


def leg_distance(B, p):
    """Distance from points to the nearest leg bone (thigh or calf segment, either side)."""
    J = B.joints
    d = np.full(len(p), 1e9)
    for s in 'lr':
        for a, b in (('thigh_', 'calf_'), ('calf_', 'foot_'), ('foot_', 'ball_')):
            if a + s in J and b + s in J:
                d = np.minimum(d, _seg_dist(p, np.asarray(J[a + s], dtype=float), np.asarray(J[b + s], dtype=float)))
    return d


def body_axis(B):
    """The vertical axis the coat hangs round: the middle of the hip joints in x, the middle of the
    coat's depth at the hip in y."""
    if 'body_axis' in B.notes:
        return B.notes['body_axis']
    J = B.joints
    x0 = float(J['thigh_l'][0] + J['thigh_r'][0]) / 2.0
    co = mm.coords(B.ob)
    hip = float(J['thigh_l'][2] + J['thigh_r'][2]) / 2.0
    m = (np.abs(co[:, 2] - hip) < 0.03) & (np.abs(co[:, 0] - x0) < 0.3)
    y0 = float((co[m, 1].min() + co[m, 1].max()) / 2.0) if m.any() else 0.0
    B.notes['body_axis'] = {'x': x0, 'y': y0}
    return B.notes['body_axis']


def arm_distance(B, p):
    """Distance from points to the nearest arm bone (upper arm, forearm, hand to the knuckles)."""
    J = B.joints
    d = np.full(len(p), 1e9)
    for s in 'lr':
        for a, b in (('upperarm_', 'lowerarm_'), ('lowerarm_', 'hand_'), ('hand_', 'middle_01_')):
            if a + s in J and b + s in J:
                d = np.minimum(d, _seg_dist(p, np.asarray(J[a + s], dtype=float), np.asarray(J[b + s], dtype=float)))
    return d


def skirt_vertices(B, top_z, hem_z=None):
    """The coat's skirt as vertices: everything below top_z that is neither an arm nor a leg. A leg is
    what the leg bones still own (the skirt was taken off them before the pose) or trouser- and
    boot-coloured surface close to a leg bone; in the band round the hem, where the coat stands well
    clear of the legs, the distance to the bones alone decides, whatever texture or weights say.
    Returns (skirt mask, leg mask)."""
    ob = B.ob
    co = mm.coords(ob)
    tv, _ = mm.triangles(ob)
    zone = mm.get_face_int(ob, 'zone')
    legz = mm.vertex_any(tv, (zone == Z['trousers']) | (zone == Z['boots']), len(co))
    notleg = mm.vertex_any(tv, (zone != Z['trousers']) & (zone != Z['boots']), len(co))
    names, W = mm.weights(ob)
    arm = mm.family_weight(names, W, mm.ARM_KEYS) >= 0.5 if names else np.zeros(len(co), dtype=bool)
    legw = mm.family_weight(names, W, mm.LEG_KEYS) if names else np.zeros(len(co))
    d = leg_distance(B, co)
    k = B.height / 1.66
    leg = (legz & (legw >= 0.5)) | (legz & ~notleg & (d < 0.115 * k)) | (legz & (d < 0.085 * k))
    if hem_z is not None:
        band = co[:, 2] < hem_z + 0.08 * k
        leg = np.where(band, d < 0.095 * k, leg)
    below = co[:, 2] < top_z
    return below & ~arm & ~leg, below & leg


def coat_measure(B, hip_z, hem_z_hint=None):
    ax = body_axis(B)
    co = mm.coords(B.ob)
    skirt, leg = skirt_vertices(B, hip_z, hem_z_hint)
    hem = geo.hem_measure(co, skirt, (ax['x'], ax['y']), below=hip_z)
    out = {'hem': hem}
    if hem is not None:
        out['air_at_the_hem'] = geo.gap_measure(co, skirt, leg, hem['hem_m'])
    return out


def coat_hem(B, hem_z, mat, hip_z):
    """Cut the coat's skirt off level at hem_z and close the cut between its outer and inner wall (the
    turned-in hem). Legs are not touched. Returns before and after."""
    ob = B.ob
    before = coat_measure(B, hip_z)
    if before['hem'] is None:
        return {'applied': False, 'why': 'no skirt found below the hip line'}
    rec = {'before': before['hem'], 'target_m': round(float(hem_z), 4)}
    if before['hem']['highest_m'] > hem_z + 0.02:
        rec['note'] = 'the skirt is already shorter than the target in places (highest edge %.3f m): the cut cannot lengthen it' % before['hem']['highest_m']
    skirt, _ = skirt_vertices(B, hip_z, before['hem']['hem_m'])
    mi = material_slot(ob, mat)
    bm = bmesh.new()
    bm.from_mesh(ob.data)
    zl = _zone_layer(bm)
    bm.verts.ensure_lookup_table()
    faces = [f for f in bm.faces if all(skirt[v.index] for v in f.verts) and min(v.co.z for v in f.verts) < hem_z + 0.01]
    if not faces:
        bm.free()
        rec.update({'applied': False, 'why': 'nothing of the skirt reaches below the target: it ends at %.3f m' % before['hem']['hem_m']})
        return rec
    geom = faces + list({e for f in faces for e in f.edges}) + list({v for f in faces for v in f.verts})
    res = bmesh.ops.bisect_plane(bm, geom=geom, dist=1e-6, plane_co=(0.0, 0.0, float(hem_z)), plane_no=(0.0, 0.0, 1.0),
                                 clear_inner=True, clear_outer=False)
    cut_edges = [g for g in res['geom_cut'] if isinstance(g, bmesh.types.BMEdge) and g.is_valid]
    cut_len = sum(e.calc_length() for e in cut_edges)
    caps = _fill_chains(bm, cut_edges, (0.0, 0.0, -1.0), mat_index=mi)
    for f in caps:
        f[zl] = Z['coat']
    cap_area = sum(f.calc_area() for f in caps)
    # anything of the skirt still hanging below (loose bits the plane did not own)
    bmesh.ops.triangulate(bm, faces=[f for f in bm.faces if len(f.verts) > 3])
    bm.to_mesh(ob.data)
    bm.free()
    ob.data.update()
    after = coat_measure(B, hip_z, hem_z)
    rec['after'] = after['hem']
    rec['cut_length_m'] = round(float(cut_len), 3)
    rec['hem_faces'] = len(caps)
    rec['turned_in_width_m'] = round(float(cap_area / (cut_len / 2.0)), 4) if cut_len > 0 else None
    rec['applied'] = bool(after['hem'] is not None and abs(after['hem']['hem_m'] - hem_z) < 0.006)
    if not rec['applied']:
        rec['why'] = 'the hem measures %.3f m after the cut' % (after['hem']['hem_m'] if after['hem'] else float('nan'))
    return rec


def vent_measure(B, hem_z, hip_z, half_width=0.05):
    """The back vent as it is in the mesh: the open slit at the centre of the back. Looks for skirt
    surface missing on the body's axis behind the legs: at each height the gap in x between the nearest
    skirt points left and right of the axis on the back wall. Returns top height and width at the hem."""
    ax = body_axis(B)
    co = mm.coords(B.ob)
    tv, _ = mm.triangles(B.ob)
    skirt, _ = skirt_vertices(B, hip_z + 0.05, hem_z)
    fm = skirt[tv].all(1)
    P = co[tv[fm]]
    if not len(P):
        return {'vent_top_m': None, 'open_at_hem_m': 0.0}
    yb = float(np.percentile(P[:, :, 1], 98))
    back = P[:, :, 1].min(1) > ax['y'] + 0.45 * (yb - ax['y'])
    P = P[back]
    top, width_hem = None, 0.0
    for z in np.arange(hem_z + 0.004, hip_z + 0.04, 0.004):
        # where does the back wall cross height z, near the axis?
        zc = P[:, :, 2]
        hit = (zc.min(1) <= z) & (zc.max(1) >= z)
        if not hit.any():
            continue
        segs, _ = geo.plane_section(P[hit].reshape(-1, 3), np.arange(hit.sum() * 3).reshape(-1, 3), (0, 0, z), (0, 0, 1.0))
        xs = segs.reshape(-1, 3)[:, 0] - ax['x']
        if not len(xs):
            continue
        sx = segs[:, :, 0] - ax['x']
        if ((sx[:, 0] > 0) != (sx[:, 1] > 0)).any():       # a piece of wall lies across the axis: no slit here
            continue
        left = xs[xs > 0]
        right = xs[xs < 0]
        if not len(left) or not len(right):
            continue
        gap = float(left.min() - right.max())
        # no piece of wall crosses the axis at this height and both edges are close by: the slit
        if gap > 0.0003 and left.min() < half_width and -right.max() < half_width:
            top = float(z)
            if z < hem_z + 0.012:
                width_hem = max(width_hem, gap)
    return {'vent_top_m': round(top, 3) if top is not None else None, 'open_at_hem_m': round(width_hem, 4)}


def coat_vent(B, hem_z, top_z, open_m, mat, hip_z, wall_mat=None):
    """A centre-back vent: a wedge cut out of the skirt's back wall on the body's axis, `open_m` wide at
    the hem and closing to nothing at top_z, its two cut edges closed with walls, and a dark lining
    plane hung just inside so the slit shows cloth, not the inside of the figure."""
    ob = B.ob
    ax = body_axis(B)
    x0 = ax['x']
    before = vent_measure(B, hem_z, hip_z)
    rec = {'before': before, 'target': {'top_m': round(float(top_z), 4), 'open_at_hem_m': round(float(open_m), 4)}}
    skirt, _ = skirt_vertices(B, top_z + 0.06, hem_z)
    co = mm.coords(ob)
    sk = co[skirt]
    if not len(sk):
        return dict(rec, applied=False, why='no skirt to cut')
    yb = float(np.percentile(sk[:, 1], 99))
    y_min = ax['y'] + 0.45 * (yb - ax['y'])
    apex = np.array([x0, 0.0, top_z])
    hgt = float(top_z - hem_z)
    nL = geo.unit([hgt, 0.0, open_m / 2.0])            # outward normal of the wedge's left face (her left, +X)
    nR = geo.unit([-hgt, 0.0, open_m / 2.0])
    mi = material_slot(ob, wall_mat or mat)
    bm = bmesh.new()
    bm.from_mesh(ob.data)
    zl = _zone_layer(bm)
    bm.verts.ensure_lookup_table()
    n_before = len(bm.verts)

    def region(f):
        c = f.calc_center_median()
        return c.y > y_min and abs(c.x - x0) < open_m + 0.03 and c.z < top_z + 0.02 and \
            all(v.index < n_before and skirt[v.index] for v in f.verts)
    faces = [f for f in bm.faces if region(f)]
    if not faces:
        bm.free()
        return dict(rec, applied=False, why='no back wall found on the axis')
    region_faces = set(faces)
    for nrm in (nL, nR):
        live = [f for f in region_faces if f.is_valid]
        geom = live + list({e for f in live for e in f.edges}) + list({v for f in live for v in f.verts})
        res = bmesh.ops.bisect_plane(bm, geom=geom, dist=1e-6, plane_co=apex.tolist(), plane_no=nrm.tolist(),
                                     clear_inner=False, clear_outer=False)
        region_faces = set(g for g in res['geom'] if isinstance(g, bmesh.types.BMFace))
    eps = 2e-6
    dead = []
    for f in region_faces:
        if not f.is_valid:
            continue
        ds = [(float((np.array(v.co) - apex) @ nL), float((np.array(v.co) - apex) @ nR)) for v in f.verts]
        if all(a <= eps and b <= eps for a, b in ds) and f.calc_center_median().z < top_z:
            dead.append(f)
    if not dead:
        bm.free()
        return dict(rec, applied=False, why='the wedge met no faces')
    bmesh.ops.delete(bm, geom=dead, context='FACES')
    walls = 0
    for nrm in (nL, nR):
        edges = [e for e in bm.edges if e.is_boundary and all(abs(float((np.array(v.co) - apex) @ nrm)) < 5e-6 for v in e.verts)
                 and all(v.co.y > y_min - 0.02 and v.co.z < top_z + 0.004 for v in e.verts)]
        caps = _fill_chains(bm, edges, -nrm, mat_index=mi)
        for f in caps:
            f[zl] = Z['coat']
        walls += len(caps)
    bmesh.ops.triangulate(bm, faces=[f for f in bm.faces if len(f.verts) > 3])
    bm.to_mesh(ob.data)
    bm.free()
    ob.data.update()
    # the lining plane behind the slit
    old = B.extras.pop('vent_lining', None)
    if old is not None:
        bpy.data.objects.remove(old, do_unlink=True)
    co = mm.coords(ob)
    skirt, _ = skirt_vertices(B, top_z + 0.06, hem_z)
    rows = []
    for z in np.linspace(hem_z + 0.003, top_z + 0.02, 9):
        m = skirt & (np.abs(co[:, 2] - z) < 0.025) & (np.abs(co[:, 0] - x0) < 0.06) & (co[:, 1] > y_min)
        y_out = float(co[m, 1].max()) if m.any() else yb
        t = float(np.clip((top_z - z) / hgt, 0.0, 1.0))
        half = open_m / 2.0 * t + 0.016
        rows.append((z, y_out - 0.014, half))
    verts, faces = [], []
    for z, y, half in rows:
        verts += [(x0 - half, y, z), (x0 + half, y, z)]
    for i in range(len(rows) - 1):
        faces.append((2 * i, 2 * i + 1, 2 * i + 3, 2 * i + 2))
    me = bpy.data.meshes.new('vent_lining')
    me.from_pydata(verts, [], faces)
    me.materials.append(mat)
    me.update()
    lo = bpy.data.objects.new('vent_lining', me)
    bpy.context.scene.collection.objects.link(lo)
    B.extras['vent_lining'] = lo
    after = vent_measure(B, hem_z, hip_z)
    rec.update({'after': after, 'faces_removed': len(dead), 'wall_faces': walls, 'lining_rows': len(rows)})
    rec['applied'] = bool(after['vent_top_m'] is not None and abs(after['vent_top_m'] - top_z) < 0.02 and after['open_at_hem_m'] > 0.5 * open_m)
    if not rec['applied']:
        rec['why'] = 'the slit measures top %s m, %.3f m open at the hem' % (after['vent_top_m'], after['open_at_hem_m'])
    return rec


def coat_flare(B, hip_z, factor, blend, hem_z):
    """Scale the skirt outwards about the body's axis below the hip line, blended in over `blend`
    metres, so the hem stands clear of the trouser legs. Returns the air before and after."""
    ob = B.ob
    ax = body_axis(B)
    before = coat_measure(B, hip_z, hem_z)
    co = mm.coords(ob).copy()
    skirt, _ = skirt_vertices(B, hip_z, hem_z)
    f = 1.0 + (factor - 1.0) * geo.smoothstep((hip_z - co[:, 2]) / blend)
    f = np.where(skirt, f, 1.0)
    co[:, 0] = ax['x'] + (co[:, 0] - ax['x']) * f
    co[:, 1] = ax['y'] + (co[:, 1] - ax['y']) * f
    mm.set_coords(ob, co)
    lo = B.extras.get('vent_lining')
    if lo is not None:
        c = mm.coords(lo).copy()
        fl = 1.0 + (factor - 1.0) * geo.smoothstep((hip_z - c[:, 2]) / blend)
        c[:, 0] = ax['x'] + (c[:, 0] - ax['x']) * fl
        c[:, 1] = ax['y'] + (c[:, 1] - ax['y']) * fl
        mm.set_coords(lo, c)
    after = coat_measure(B, hip_z, hem_z)
    return {'applied': True, 'factor': factor, 'hip_line_m': round(float(hip_z), 4), 'blend_m': blend,
            'vertices_moved': int((skirt & (co[:, 2] < hip_z)).sum()),
            'air_before': before.get('air_at_the_hem'), 'air_after': after.get('air_at_the_hem')}


def torso_width(B, z, slab=0.012):
    """Left-right width of the torso and coat at height z (arms left out) and its depth."""
    ob = B.ob
    co = mm.coords(ob)
    names, W = mm.weights(ob)
    arm = mm.family_weight(names, W, mm.ARM_KEYS) if names else np.zeros(len(co))
    m = (np.abs(co[:, 2] - z) < slab) & (arm_distance(B, co) > 0.09 * B.height / 1.66)
    if m.sum() < 4:
        return None
    return {'width_m': round(float(np.ptp(co[m, 0])), 4), 'depth_m': round(float(np.ptp(co[m, 1])), 4),
            'back_y_m': round(float(co[m, 1].max()), 4)}


def coat_waist(B, waist_z, side_m, back_m, half_height):
    """A hint of waist: the coat (and what is inside it) is taken in at the side seams by side_m on each
    side at waist_z, fading out over half_height above and below; the back seam comes in by back_m.
    Arms are left alone. Returns the widths at chest, waist and hip, before and after."""
    ob = B.ob
    ax = body_axis(B)
    co = mm.coords(ob).copy()
    names, W = mm.weights(ob)
    arm = mm.family_weight(names, W, mm.ARM_KEYS) if names else np.zeros(len(co))
    levels = {'chest': waist_z + half_height * 1.15, 'waist': waist_z, 'hip': waist_z - half_height * 0.95}
    before = {k: torso_width(B, z) for k, z in levels.items()}
    if before['waist'] is None:
        return {'applied': False, 'why': 'no torso found at the waist height'}
    half_w = before['waist']['width_m'] / 2.0
    g = np.cos(np.clip((co[:, 2] - waist_z) / half_height, -1.0, 1.0) * math.pi / 2.0) ** 2
    # arms are left alone: by how near the arm's bones a vertex is (the coat's side seam under the
    # armpit carries a little arm weight from the auto-rig, so weights would spare it too)
    k = B.height / 1.66
    g = g * geo.smoothstep((arm_distance(B, co) - 0.07 * k) / (0.04 * k))
    a = side_m / max(half_w, 1e-6)
    co1 = co.copy()
    co1[:, 0] = ax['x'] + (co[:, 0] - ax['x']) * (1.0 - a * g)
    yb = before['waist']['back_y_m']
    wb = geo.smoothstep((co[:, 1] - ax['y']) / max(yb - ax['y'], 1e-6))
    co1[:, 1] = co[:, 1] - back_m * g * wb
    mm.set_coords(ob, co1)
    after = {k: torso_width(B, z) for k, z in levels.items()}
    return {'applied': True, 'waist_z_m': round(float(waist_z), 4), 'side_seams_in_m_each': side_m, 'back_seam_in_m': back_m,
            'fades_over_m': half_height, 'vertices_moved': int((g > 0.01).sum()),
            'heights_m': {k: round(float(z), 3) for k, z in levels.items()}, 'before': before, 'after': after}


def coat_buttons(B, mat, count=4, top_z=1.13, bottom_z=0.80, radius=0.0105, inset=0.03, side='r'):
    """One row of buttons down the front edge of one coat front (a man's coat buttons on the wearer's
    right), so that the single row cannot be missed: plain discs set on the cloth, `inset` metres in
    from the edge, evenly spaced from top_z to bottom_z. Returns where they went."""
    old = B.extras.pop('buttons', None)
    if old is not None:
        bpy.data.objects.remove(old, do_unlink=True)
    ob = B.ob
    ax = body_axis(B)
    co = mm.coords(ob)
    tv, _ = mm.triangles(ob)
    zone = mm.get_face_int(ob, 'zone')
    k = B.height / 1.66
    sx = 1.0 if side == 'l' else -1.0
    coat_v = mm.vertex_any(tv, zone == Z['coat'], len(co))
    front = coat_v & (co[:, 1] < ax['y'] - 0.03 * k) & (sx * (co[:, 0] - ax['x']) > 0.005) & (arm_distance(B, co) > 0.09 * k)
    fn = np.cross(co[tv[:, 1]] - co[tv[:, 0]], co[tv[:, 2]] - co[tv[:, 0]])
    vn = np.zeros_like(co)
    for i in range(3):
        np.add.at(vn, tv[:, i], fn)
    faces_out = front & (vn[:, 1] < 0)                     # the outside of the front, not its lining side
    verts, faces, placed = [], [], []
    seg = 14
    for zi in np.linspace(top_z, bottom_z, count):
        slab = faces_out & (np.abs(co[:, 2] - zi) < 0.012 * k)
        if slab.sum() < 3:
            continue
        lat = sx * (co[slab, 0] - ax['x'])
        edge = float(np.percentile(lat, 2))                 # the edge nearest the opening
        xc = ax['x'] + sx * (edge + inset * k)
        near = faces_out & (np.hypot(co[:, 0] - xc, co[:, 2] - zi) < 0.014 * k)
        if near.sum() < 2:
            continue
        p = np.array([xc, float(co[near, 1].min()), float(zi)])
        n = geo.unit(vn[near].sum(0))
        if n[1] > -0.2:
            n = np.array([0.0, -1.0, 0.0])
        u, v = geo.plane_basis(n)
        base = len(verts)
        c0 = p + n * 0.0005
        for t, r in ((0.0, radius * k), (0.0035 * k, radius * k), (0.0045 * k, radius * 0.7 * k)):
            for i in range(seg):
                a = 2 * math.pi * i / seg
                verts.append(c0 + n * t + (u * math.cos(a) + v * math.sin(a)) * r)
        verts.append(c0 + n * 0.0045 * k)
        for ring in range(2):
            for i in range(seg):
                a0 = base + ring * seg + i
                a1 = base + ring * seg + (i + 1) % seg
                faces.append((a0, a1, a1 + seg, a0 + seg))
        top = base + 3 * seg
        for i in range(seg):
            faces.append((base + 2 * seg + i, base + 2 * seg + (i + 1) % seg, top))
        placed.append([round(float(x), 4) for x in p])
    if not placed:
        return {'applied': False, 'why': 'no coat front found to set buttons on'}
    me = bpy.data.meshes.new('buttons')
    me.from_pydata([tuple(float(x) for x in v) for v in verts], [], faces)
    for poly in me.polygons:
        poly.use_smooth = True
    me.materials.append(mat)
    me.update()
    bo = bpy.data.objects.new('buttons', me)
    bpy.context.scene.collection.objects.link(bo)
    B.extras['buttons'] = bo
    return {'applied': len(placed) == count, 'buttons': len(placed), 'on_her': 'right front' if side == 'r' else 'left front',
            'diameter_m': round(2 * radius * k, 4), 'in_from_the_edge_m': inset, 'at': placed}
