"""Plain numpy geometry for character.mvinput: plane sections, loops, falloffs, rotations, the
measurements the steps log. No bpy here, so the tests can call everything on arrays.

Figure space everywhere: metres, Z up, front -Y, her left +X, feet on z = 0.
"""
import math

import numpy as np


def unit(v):
    v = np.asarray(v, dtype=float)
    n = np.linalg.norm(v)
    return v / n if n > 1e-12 else v


def smoothstep(x):
    x = np.clip(x, 0.0, 1.0)
    return x * x * (3.0 - 2.0 * x)


def falloff(d, radius):
    """1 at distance 0, 0 at `radius`, smooth (C1) in between."""
    return smoothstep(1.0 - np.asarray(d, dtype=float) / float(radius))


def rotation_between(a, b):
    """The smallest rotation matrix that turns unit vector a onto unit vector b."""
    a, b = unit(a), unit(b)
    v = np.cross(a, b)
    c = float(np.dot(a, b))
    s = float(np.linalg.norm(v))
    if s < 1e-12:
        if c > 0:
            return np.eye(3)
        # opposite: turn half a circle about any axis perpendicular to a
        p = unit(np.cross(a, [1.0, 0, 0]) if abs(a[0]) < 0.9 else np.cross(a, [0, 1.0, 0]))
        return 2.0 * np.outer(p, p) - np.eye(3)
    K = np.array([[0, -v[2], v[1]], [v[2], 0, -v[0]], [-v[1], v[0], 0]])
    return np.eye(3) + K + K @ K * ((1.0 - c) / (s * s))


def axis_angle(axis, deg):
    a = unit(axis)
    t = math.radians(deg)
    K = np.array([[0, -a[2], a[1]], [a[2], 0, -a[0]], [-a[1], a[0], 0]])
    return np.eye(3) + math.sin(t) * K + (1.0 - math.cos(t)) * (K @ K)


def angle_deg(a, b):
    return math.degrees(math.acos(max(-1.0, min(1.0, float(np.dot(unit(a), unit(b)))))))


# ---------------------------------------------------------------------------------------------
# sections of a triangle mesh by a plane
# ---------------------------------------------------------------------------------------------

def plane_section(co, tri, p0, n, mask=None):
    """Where the triangles cross the plane through p0 with normal n.
    Returns (segments (S, 2, 3), triangle index of each segment (S,))."""
    n = unit(n)
    d = (co - np.asarray(p0, dtype=float)) @ n
    D = d[tri]
    pos = D >= 0.0
    hit = pos.any(1) & ~pos.all(1)
    if mask is not None:
        hit &= mask
    idx = np.nonzero(hit)[0]
    if not len(idx):
        return np.zeros((0, 2, 3)), idx
    T = tri[idx]
    Dh = D[idx]
    Ph = co[T]
    segs = np.zeros((len(idx), 2, 3))
    fill = np.zeros(len(idx), dtype=int)
    for a, b in ((0, 1), (1, 2), (2, 0)):
        cross = (Dh[:, a] >= 0.0) != (Dh[:, b] >= 0.0)
        den = Dh[:, a] - Dh[:, b]
        t = np.where(cross, Dh[:, a] / np.where(np.abs(den) < 1e-30, 1.0, den), 0.0)
        pt = Ph[:, a] + t[:, None] * (Ph[:, b] - Ph[:, a])
        rows = np.nonzero(cross)[0]
        segs[rows, fill[rows]] = pt[rows]
        fill[rows] += 1
    return segs, idx


def chain_segments(segs, tol=1e-6):
    """Join segments end to end. Returns a list of (points (N, 3), closed). Welded meshes give closed
    loops; meshes split along UV seams give the same loops as long as the split vertices coincide."""
    if not len(segs):
        return []
    key = np.round(segs.reshape(-1, 3) / tol).astype(np.int64)
    _, inv = np.unique(key, axis=0, return_inverse=True)
    inv = inv.reshape(-1, 2)
    pts = np.zeros((inv.max() + 1, 3))
    pts[inv.reshape(-1)] = segs.reshape(-1, 3)
    nbr = {}
    for a, b in inv:
        if a == b:
            continue
        nbr.setdefault(int(a), []).append(int(b))
        nbr.setdefault(int(b), []).append(int(a))
    seen = set()
    out = []
    # open chains first (start at their ends), then the closed loops
    order = sorted(nbr, key=lambda k: (len(nbr[k]) != 1, k))
    for s in order:
        if s in seen:
            continue
        path = [s]
        seen.add(s)
        cur = s
        closed = False
        while True:
            nxt = [q for q in nbr[cur] if q not in seen]
            if not nxt:
                closed = len(path) > 2 and s in nbr[cur]
                break
            cur = nxt[0]
            seen.add(cur)
            path.append(cur)
        out.append((pts[path], closed))
    return out


def loop_area(points, n):
    """The area a closed polyline encloses, measured in the plane with normal n."""
    n = unit(n)
    p = np.asarray(points)
    c = p.mean(0)
    q = p - c
    cr = np.cross(q, np.roll(q, -1, axis=0))
    return abs(float((cr @ n).sum()) / 2.0)


def loop_length(points, closed=True):
    p = np.asarray(points)
    d = np.linalg.norm(np.diff(p, axis=0), axis=1).sum()
    if closed and len(p) > 2:
        d += np.linalg.norm(p[0] - p[-1])
    return float(d)


def plane_basis(n):
    n = unit(n)
    u = unit(np.cross(n, [0.0, 0.0, 1.0]) if abs(n[2]) < 0.9 else np.cross(n, [1.0, 0.0, 0.0]))
    v = np.cross(n, u)
    return u, v


def point_in_loop(p, points, n):
    """Is p (projected on the loop's plane) inside the closed polyline?"""
    u, v = plane_basis(n)
    q = np.asarray(points)
    x, y = q @ u, q @ v
    px, py = float(np.dot(p, u)), float(np.dot(p, v))
    x2, y2 = np.roll(x, -1), np.roll(y, -1)
    cond = (y > py) != (y2 > py)
    xi = x + (py - y) * (x2 - x) / np.where(np.abs(y2 - y) < 1e-30, 1e-30, (y2 - y))
    return bool((cond & (xi > px)).sum() % 2)


def resample_loop(points, count, start_dir=None, centre=None, n=None):
    """A closed polyline resampled to `count` points evenly by arc length. With start_dir (and the
    loop's plane normal n) the loop is made to run counter-clockwise about n and to start at the
    point that lies furthest in start_dir from the centre, so two loops can be bridged row to row."""
    p = np.asarray(points, dtype=float)
    if n is not None:
        c = p.mean(0) if centre is None else np.asarray(centre, dtype=float)
        q = p - c
        cr = np.cross(q, np.roll(q, -1, axis=0)) @ unit(n)
        if cr.sum() < 0:
            p = p[::-1]
        if start_dir is not None:
            k = int(np.argmax((p - c) @ unit(start_dir)))
            p = np.roll(p, -k, axis=0)
    seg = np.linalg.norm(np.roll(p, -1, axis=0) - p, axis=1)
    cum = np.concatenate([[0.0], np.cumsum(seg)])
    total = cum[-1]
    t = np.arange(count) * total / count
    k = np.clip(np.searchsorted(cum, t, side='right') - 1, 0, len(p) - 1)
    f = (t - cum[k]) / np.where(seg[k] < 1e-12, 1.0, seg[k])
    nxt = (k + 1) % len(p)
    return p[k] + f[:, None] * (p[nxt] - p[k])


# ---------------------------------------------------------------------------------------------
# measurements (each returns plain floats; the steps put them in the log)
# ---------------------------------------------------------------------------------------------

def arm_measure(joints, side):
    """Shoulder joint to hand joint along the two bones, the straight distance, the elbow's bend and
    how far below horizontal the arm hangs in the frontal plane (figure space)."""
    s, e, h = (np.asarray(joints['%s_%s' % (n, side)], dtype=float) for n in ('upperarm', 'lowerarm', 'hand'))
    upper = float(np.linalg.norm(e - s))
    lower = float(np.linalg.norm(h - e))
    d = h - s
    return {
        'upper_m': round(upper, 4), 'lower_m': round(lower, 4), 'length_m': round(upper + lower, 4),
        'straight_m': round(float(np.linalg.norm(d)), 4),
        'elbow_bend_deg': round(angle_deg(e - s, h - e), 2),
        'below_horizontal_deg': round(math.degrees(math.atan2(-d[2], abs(d[0]))), 2),
        'out_of_frontal_plane_deg': round(math.degrees(math.atan2(d[1], math.hypot(d[0], d[2]))), 2),
    }


def hem_measure(co, coat_mask, axis_xy=(0.0, 0.0), sectors=24, below=0.9):
    """The coat's lower edge: the lowest coat vertex in each of `sectors` directions about the body
    axis. A direction in which the coat hangs open (its lowest point is far above the rest: the open
    front) is counted as open, not as hem. Returns the median, lowest and highest of the closed
    directions and their spread (how straight the hem is)."""
    p = co[coat_mask & (co[:, 2] < below)]
    if not len(p):
        return None
    ang = np.arctan2(p[:, 1] - axis_xy[1], p[:, 0] - axis_xy[0])
    k = np.floor((ang + math.pi) / (2 * math.pi) * sectors).astype(int) % sectors
    lows = np.array([p[k == i, 2].min() for i in range(sectors) if (k == i).any()])
    med = float(np.median(lows))
    closed = lows[lows < med + 0.08]
    return {'hem_m': round(float(np.median(closed)), 4), 'lowest_m': round(float(closed.min()), 4),
            'highest_m': round(float(closed.max()), 4), 'spread_m': round(float(closed.max() - closed.min()), 4),
            'directions_with_hem': int(len(closed)), 'directions_open': int(len(lows) - len(closed))}


def gap_measure(co, coat_mask, leg_mask, hem_z, band=0.05):
    """The air a side or back view shows between coat and trouser legs at the hem: how far the coat's
    edge stands beyond the legs' outline, left, right, back and front, in a band above the hem (coat)
    and across the hem (legs). Figure space: left +X, back +Y."""
    c = co[coat_mask & (co[:, 2] > hem_z - 0.005) & (co[:, 2] < hem_z + band)]
    g = co[leg_mask & (co[:, 2] > hem_z - band) & (co[:, 2] < hem_z + band)]
    if not len(c) or not len(g):
        return None
    out = {
        'left_m': float(c[:, 0].max() - g[:, 0].max()), 'right_m': float(g[:, 0].min() - c[:, 0].min()),
        'back_m': float(c[:, 1].max() - g[:, 1].max()), 'front_m': float(g[:, 1].min() - c[:, 1].min()),
    }
    out = {k: round(v, 4) for k, v in out.items()}
    out['smallest_side_or_back_m'] = round(min(out['left_m'], out['right_m'], out['back_m']), 4)
    return out


def nape_measure(collar_top_z, hair_edge_z, knot_bottom_z=None):
    """Bare neck seen from behind: from the top of the collar to the lower edge of the hair."""
    out = {'collar_top_m': round(float(collar_top_z), 4), 'hair_edge_m': round(float(hair_edge_z), 4),
           'bare_neck_m': round(float(hair_edge_z - collar_top_z), 4)}
    if knot_bottom_z is not None:
        out['knot_bottom_m'] = round(float(knot_bottom_z), 4)
        out['knot_clear_of_collar_m'] = round(float(knot_bottom_z - collar_top_z), 4)
    return out


# ---------------------------------------------------------------------------------------------
# hands
# ---------------------------------------------------------------------------------------------

FINGERS = ('index', 'middle', 'ring', 'pinky')


def hand_frame(J, side):
    """The hand's own axes from its joints: f0 along the fingers (wrist to the middle knuckle), k across
    the knuckles from the little finger to the forefinger, n out of the palm. All unit, figure space."""
    g = lambda n: np.asarray(J['%s_%s' % (n, side)], dtype=float)
    wrist = g('hand')
    f0 = unit(g('middle_01') - wrist)
    k = g('index_01') - g('pinky_01')
    k = unit(k - f0 * float(k @ f0))
    n = np.cross(f0, k)
    # the palm is the side the thumb curls towards
    if 'thumb_03_' + side in J and float((g('thumb_03') - g('thumb_01')) @ n) < 0 and \
            abs(float((g('thumb_03') - g('thumb_01')) @ n)) > 0.004:
        n = -n
    elif side == 'r' and ('thumb_03_' + side not in J):
        n = -n
    return {'wrist': wrist, 'f0': f0, 'k': k, 'n': unit(n),
            'knuckles': np.mean([g(f + '_01') for f in FINGERS], axis=0)}


def palm_turn_deg(J, side):
    """How the palm is turned about the forearm: 0 = the palm faces the thigh (inwards and down, in the
    frontal plane), +90 = it faces backwards, -90 = it faces forwards."""
    H = hand_frame(J, side)
    a = unit(np.asarray(J['hand_' + side], dtype=float) - np.asarray(J['lowerarm_' + side], dtype=float))
    n = H['n'] - a * float(H['n'] @ a)
    sx = 1.0 if side == 'l' else -1.0
    inward = np.array([-sx * abs(a[2]), 0.0, -abs(a[0])])       # perpendicular to the arm, towards the leg
    inward = unit(inward - a * float(inward @ a))
    back = unit(np.array([0.0, 1.0, 0.0]) - a * a[1])
    return math.degrees(math.atan2(float(n @ back), float(n @ inward)))


def _thickness_profile(loop2, u_samples):
    """For a closed 2D polyline (columns u, w): at each u the lowest and highest w where a vertical
    line crosses it (nan where it does not)."""
    u, w = loop2[:, 0], loop2[:, 1]
    u2, w2 = np.roll(u, -1), np.roll(w, -1)
    lo = np.full(len(u_samples), np.nan)
    hi = np.full(len(u_samples), np.nan)
    for i, us in enumerate(u_samples):
        cross = (u <= us) != (u2 <= us)
        if not cross.any():
            continue
        t = (us - u[cross]) / (u2[cross] - u[cross])
        ws = w[cross] + t * (w2[cross] - w[cross])
        lo[i], hi[i] = ws.min(), ws.max()
    return lo, hi


def finger_report(co, tri, J, side, tri_mask=None, level=0.5):
    """Cut the hand across its fingers (a plane across f0 at `level` of the way from the first to the
    last finger joint) and say which fingers share a loop of that section. Returns
    {'loops': [[fingers in one loop], ...], 'separate': n, 'gaps_of_3': n-1, 'fused_pairs': [...],
     'necks': {'index|middle': {'point': [...], 'thickness_mm': t}, ...}, 'min_gap_mm': g}"""
    H = hand_frame(J, side)
    g = lambda n: np.asarray(J['%s_%s' % (n, side)], dtype=float)
    f0, k, n = H['f0'], H['k'], H['n']
    pts = {}
    for f in FINGERS:
        a, b = g(f + '_01'), g(f + '_03')
        pts[f] = a + level * (b - a)
    p0 = np.mean(list(pts.values()), axis=0)
    near = np.linalg.norm(co[tri].mean(1) - p0, axis=1) < 0.09
    if tri_mask is not None:
        near &= tri_mask
    segs, _ = plane_section(co, tri, p0, f0, near)
    loops = [(p, c) for p, c in chain_segments(segs) if c and len(p) >= 4 and loop_area(p, f0) > 2e-5]
    # every finger's bone crosses the plane at q; which loop holds it?
    owner = {}
    for f in FINGERS:
        a, b = g(f + '_01'), g(f + '_03')
        d = float((b - a) @ f0)
        q = a + (b - a) * (float((p0 - a) @ f0) / d if abs(d) > 1e-9 else level)
        hit = [i for i, (p, _) in enumerate(loops) if point_in_loop(q, p, f0)]
        if not hit and loops:      # a bone can sit a hair outside a thin finger: take the nearest loop
            dist = [float(np.linalg.norm(p - q, axis=1).min()) for p, _ in loops]
            hit = [int(np.argmin(dist))] if min(dist) < 0.012 else []
        owner[f] = hit[0] if hit else None
        pts[f] = q
    groups = {}
    for f in FINGERS:
        groups.setdefault(owner[f] if owner[f] is not None else 'none_' + f, []).append(f)
    out_loops = [v for kx, v in groups.items()]
    fused, necks, gaps = [], {}, []
    for a, b in zip(FINGERS[:-1], FINGERS[1:]):
        ua, ub = float((pts[a] - p0) @ k), float((pts[b] - p0) @ k)
        us = np.linspace(ua + 0.2 * (ub - ua), ua + 0.8 * (ub - ua), 25)
        if owner[a] is not None and owner[a] == owner[b]:
            fused.append(a + '|' + b)
            lp = loops[owner[a]][0] - p0
            lo, hi = _thickness_profile(np.stack([lp @ k, lp @ n], 1), us)
            th = hi - lo
            if np.isfinite(th).any():
                i = int(np.nanargmin(th))
                necks[a + '|' + b] = {'point': (p0 + k * us[i] + n * (lo[i] + hi[i]) / 2).tolist(),
                                      'thickness_mm': round(float(th[i]) * 1000, 2)}
        elif owner[a] is not None and owner[b] is not None:
            pa, pb = loops[owner[a]][0], loops[owner[b]][0]
            dmin = float(np.sqrt(((pa[:, None, :] - pb[None, :, :]) ** 2).sum(-1)).min())
            gaps.append(dmin * 1000)
            la, lb = (pa - p0) @ k, (pb - p0) @ k
            mid = (la.min() + lb.max()) / 2 if la.mean() > lb.mean() else (la.max() + lb.min()) / 2
            necks[a + '|' + b] = {'point': (p0 + k * mid + n * float(((pa - p0) @ n).mean())).tolist(), 'thickness_mm': 0.0}
    separate = len([v for v in out_loops])
    return {'loops': out_loops, 'separate': separate, 'gaps_of_3': 3 - len(fused), 'fused_pairs': fused,
            'necks': necks, 'min_gap_mm': round(min(gaps), 2) if gaps else None,
            'level': level}


# ---------------------------------------------------------------------------------------------
# head landmarks (found on the mesh, never typed in)
# ---------------------------------------------------------------------------------------------

def midline_profile(co, tri, x_mid, z_lo, z_hi, tri_mask=None):
    """Points of the mesh's section with the plane x = x_mid between two heights: (N, 3)."""
    zc = co[tri][:, :, 2]
    m = (zc.max(1) > z_lo) & (zc.min(1) < z_hi)
    if tri_mask is not None:
        m &= tri_mask
    segs, _ = plane_section(co, tri, (x_mid, 0.0, 0.0), (1.0, 0.0, 0.0), m)
    return segs.reshape(-1, 3)


def chin_landmark(co, tri, head_joint, tri_mask=None, reach=0.085):
    """The chin on the midline: the profile point that reaches furthest forward-and-down (40 degrees
    below straight ahead) within `reach` below the head joint and in front of it, and under it the
    menton, the lowest point of the chin (within 12 mm behind that point).
    Returns {'pogonion': [...], 'menton': [...]} or None."""
    hj = np.asarray(head_joint, dtype=float)
    p = midline_profile(co, tri, hj[0], hj[2] - reach, hj[2] + 0.01, tri_mask)
    p = p[(p[:, 1] < hj[1] - 0.03)]
    if len(p) < 4:
        return None
    a = math.radians(40.0)
    score = -p[:, 1] * math.cos(a) - p[:, 2] * math.sin(a)
    q = p[int(np.argmax(score))]
    near = p[(p[:, 1] <= q[1] + 0.012) & (p[:, 2] <= q[2] + 1e-6)]
    m = near[int(np.argmin(near[:, 2]))] if len(near) else q
    return {'pogonion': q.tolist(), 'menton': m.tolist()}


def _outline_knee(w, z):
    """Index of the point of a polyline (w, z) that stands furthest outside the chord between its two
    ends: the corner of an outline."""
    p0, p1 = np.array([w[0], z[0]]), np.array([w[-1], z[-1]])
    ch = p1 - p0
    L = np.linalg.norm(ch)
    if L < 1e-9:
        return None
    nrm = np.array([ch[1], -ch[0]]) / L                 # to the right of the chord going up: outwards
    d = (np.stack([w, z], 1) - p0) @ nrm
    return int(np.argmax(d)), float(d.max())


def face_landmarks(co, skin_mask, chin, crown_z, x_mid, y_ear):
    """The jaw's corners (gonial angles), the cheekbones' widest points and the mid-cheeks, from the
    skin vertices of a head. `chin` is the menton, `y_ear` the head joint's y (the ears sit about there).
    The jaw's corner is read off the face's outline as the front sees it: on each side the half-width of
    the skin by height from the chin up to the cheek, and on that outline the corner, the point that
    stands furthest outside the straight line from chin to cheek. Returns the landmarks that were found,
    e.g. {'gonial_l': [...], 'gonial_r': [...], 'zygion_l': ..., 'midcheek_l': ...}."""
    chin = np.asarray(chin, dtype=float)
    Hh = float(crown_z - chin[2])
    k = Hh / 0.22
    p = co[skin_mask]
    out = {}
    face = p[(p[:, 1] < y_ear - 0.012 * k) & (p[:, 2] > chin[2] - 0.002) & (p[:, 2] < chin[2] + 0.13 * k)]   # in front of the ears
    zs = chin[2] + np.arange(0.006, 0.0781, 0.003) * k
    for side, sx in (('l', 1.0), ('r', -1.0)):
        lat = sx * (face[:, 0] - x_mid)
        ws, pts = [], []
        for zi in zs:
            m = (np.abs(face[:, 2] - zi) < 0.0025 * k) & (lat > 0.0)
            if not m.any():
                ws.append(np.nan)
                pts.append(None)
                continue
            j = int(np.argmax(lat[m]))
            ws.append(float(lat[m][j]))
            pts.append(face[m][j])
        ws = np.array(ws)
        ok = np.isfinite(ws)
        if ok.sum() >= 6:
            idx = np.nonzero(ok)[0]
            kn = _outline_knee(ws[idx], zs[idx])
            if kn is not None:
                out['gonial_' + side] = pts[idx[kn[0]]].tolist()
                out['jaw_corner_stands_out_mm_' + side] = round(kn[1] * 1000, 1)
        # the cheekbone: the widest skin point at the level under the eyes, in front of the ear
        latp = sx * (p[:, 0] - x_mid)
        zz = chin[2] + 0.100 * k
        m = (latp > 0.03 * k) & (np.abs(p[:, 2] - zz) < 0.006 * k) & (p[:, 1] < y_ear - 0.020 * k)
        if m.sum() >= 3:
            q = p[m]
            z = q[int(np.argmax(sx * (q[:, 0] - x_mid)))]
            out['zygion_' + side] = z.tolist()
            # 2 cm below it, on the skin: the nearest skin vertex to that point at about the same depth
            tgt = z + np.array([0.0, -0.004 * k, -0.020 * k])
            m2 = (latp > 0.02 * k) & (np.abs(p[:, 2] - tgt[2]) < 0.006 * k) & (p[:, 1] < y_ear - 0.015 * k)
            if m2.any():
                q2 = p[m2]
                out['midcheek_' + side] = q2[int(np.argmin(np.linalg.norm(q2[:, :2] - tgt[:2], axis=1)))].tolist()
    return out


def soft_push(co, centre, direction, amount, radius, mask=None):
    """Displacement of every vertex: `amount` metres along `direction` at `centre`, falling to nothing
    at `radius` along a raised cosine (the gentlest bend for a given push). Returns the (V, 3)
    displacement (zero outside the mask)."""
    d = np.linalg.norm(co - np.asarray(centre, dtype=float), axis=1)
    w = 0.5 * (1.0 + np.cos(np.pi * np.clip(d / float(radius), 0.0, 1.0)))
    if mask is not None:
        w = w * mask
    return w[:, None] * (unit(direction) * float(amount))[None, :]


def crease_measure(co0, co1, tri, moved, adj=None):
    """How much a displacement bends the surface, over the triangles that touch a moved vertex: how far
    a triangle's normal turns (a smooth push turns many a little), how many normals flip, the largest
    change of an edge's length, and - with the pairs of neighbouring triangles `adj` - how much the
    angle between two neighbours changes. That last number is the crease: a smooth push changes it by a
    few degrees, a fold by tens."""
    f = moved[tri].any(1)
    out = {'triangles': int(f.sum()), 'normal_turn_max_deg': 0.0, 'normal_turn_p99_deg': 0.0, 'flipped': 0,
           'edge_ratio_max': 1.0, 'fold_change_max_deg': 0.0, 'fold_change_p99_deg': 0.0}
    if not f.any():
        return out

    def nrm(c, T):
        n = np.cross(c[T[:, 1]] - c[T[:, 0]], c[T[:, 2]] - c[T[:, 0]])
        l = np.linalg.norm(n, axis=1)
        return n / np.where(l < 1e-20, 1.0, l)[:, None], l
    n0, a0 = nrm(co0, tri)
    n1, a1 = nrm(co1, tri)
    ok = (a0 > 1e-12) & (a1 > 1e-12)
    dots = np.clip((n0 * n1).sum(1), -1, 1)
    sel = f & ok
    ang = np.degrees(np.arccos(dots[sel]))
    T = tri[f]
    e0 = np.linalg.norm(co0[T[:, [1, 2, 0]]] - co0[T], axis=2)
    e1 = np.linalg.norm(co1[T[:, [1, 2, 0]]] - co1[T], axis=2)
    r = (e1 / np.where(e0 < 1e-9, 1.0, e0))[e0 > 1e-6]
    out.update({'normal_turn_max_deg': round(float(ang.max()), 2) if len(ang) else 0.0,
                'normal_turn_p99_deg': round(float(np.percentile(ang, 99)), 2) if len(ang) else 0.0,
                'flipped': int((dots[sel] < 0).sum()),
                'edge_ratio_max': round(float(max(r.max(), 1.0 / max(r.min(), 1e-9))), 3) if len(r) else 1.0})
    if adj is not None and len(adj):
        pair = adj[(f[adj[:, 0]] | f[adj[:, 1]]) & ok[adj[:, 0]] & ok[adj[:, 1]]]
        if len(pair):
            d0 = np.degrees(np.arccos(np.clip((n0[pair[:, 0]] * n0[pair[:, 1]]).sum(1), -1, 1)))
            d1 = np.degrees(np.arccos(np.clip((n1[pair[:, 0]] * n1[pair[:, 1]]).sum(1), -1, 1)))
            ch = np.abs(d1 - d0)
            out['fold_change_max_deg'] = round(float(ch.max()), 2)
            out['fold_change_p99_deg'] = round(float(np.percentile(ch, 99)), 2)
    return out


def radial_profile(points, centre, bins=48, axis_dir=(0.0, 0.0, 1.0), stat='median'):
    """Points round an axis -> the radius in each of `bins` directions (angle 0 = +Y, the back; +90 =
    +X, her left), empty directions filled from their neighbours. Returns (radius (bins,), filled mask)."""
    p = np.asarray(points, dtype=float) - np.asarray(centre, dtype=float)
    a = unit(axis_dir)
    p = p - np.outer(p @ a, a)
    ang = np.arctan2(p[:, 0], p[:, 1])
    r = np.linalg.norm(p, axis=1)
    k = np.floor((ang + math.pi) / (2 * math.pi) * bins).astype(int) % bins
    out = np.full(bins, np.nan)
    for i in range(bins):
        m = k == i
        if m.any():
            out[i] = np.median(r[m]) if stat == 'median' else (r[m].max() if stat == 'max' else r[m].min())
    have = np.isfinite(out)
    if have.any() and not have.all():
        idx = np.arange(bins)
        out[~have] = np.interp(idx[~have], idx[have], out[have], period=bins)
    return out, have


def radial_lookup(profile, angle):
    """Interpolate a radial_profile at angles (radians, 0 = +Y, +pi/2 = +X)."""
    bins = len(profile)
    t = (np.asarray(angle) + math.pi) / (2 * math.pi) * bins - 0.5
    i0 = np.floor(t).astype(int)
    f = t - i0
    return profile[i0 % bins] * (1 - f) + profile[(i0 + 1) % bins] * f
