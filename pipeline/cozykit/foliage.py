"""Card foliage: canopies, bushes, vines, moss caps (foliage_cards) and tufts (tuft_cards).

All cards are alpha-masked quads on a 'foliage' slot. Two rules make them work:
1. Normals: every card corner's custom normal is blended toward a soft VOLUME normal, which is
   part the card's own lobe ('clump reads as a ball') and part the gradient of a smooth-union
   field over all lobes ('the canopy reads as one mass'). Tufts bend their normals up so they
   shade like the ground they grow from (no dark back-lit blades).
2. Winding: every card's geometric front faces the camera (-Y in Blender). The camera never sees
   a back face, which keeps importers that flip back-face normals of two-sided materials honest.
   The validator checks it (V18).
Tint: a card picks an atlas ROW (0 = deep cool shadow .. last = warm lit) from its depth in the
volume and, more weakly, from how much it faces the painted 'sky' direction; the real light does
the rest (B report: a strong baked sky term fights low suns, so it is weaker here than in B).
"""
import math
import random

from mathutils import Vector

from . import geo

CAM = Vector((0, -1, 0))


def _field(p, lobes):
    s = 0.0
    for (c, r) in lobes:
        s += math.exp(-2.2 * (p - c).length_squared / (r * r))
    return s


def canopy_normal(p, lobes, eps=0.05):
    g = Vector((_field(p + Vector((eps, 0, 0)), lobes) - _field(p - Vector((eps, 0, 0)), lobes),
                _field(p + Vector((0, eps, 0)), lobes) - _field(p - Vector((0, eps, 0)), lobes),
                _field(p + Vector((0, 0, eps)), lobes) - _field(p - Vector((0, 0, eps)), lobes)))
    if g.length < 1e-8:
        return Vector((0, 0, 1))
    return (-g).normalized()


def cards_object(name, verts, faces, uvs, normals, slot='foliage'):
    ob = geo.obj_from_pydata(name, verts, faces, uvs, slot=slot, smooth=True)
    ob.data.normals_split_custom_set([tuple(n) for n in normals])
    ob.data.update()
    return ob


def foliage_cards(name, lobes, n_cards, card_size, seed=0, normal_blend=0.88, grid=4, shell=(0.55, 1.05),
                  face_camera=0.5, up_bias=0.25, tint_bias=0.0, size_jitter=(0.75, 1.3), region=(0, 0, 1, 1),
                  lobe_weight=0.55, sky_weight=0.45, depth_weight=0.45, min_facing=0.25, slot='foliage',
                  rows=None, cols=None):
    """Scatter alpha cards over a union of spherical lobes [(centre, radius)] in Blender space.

    region: UV rect of the leaf atlas (grid x grid cells; rows from the image TOP = shadow).
    rows / cols: restrict to these atlas rows / columns (e.g. rows=(1, 2, 3) for a sunnier bush).
    Returns one object (slot 'foliage' by default) with custom normals."""
    rng = random.Random(seed)
    lob = [(Vector(c), r) for c, r in lobes]
    wts = [r ** 3 for _, r in lob]
    verts, faces, uvs, nrm = [], [], [], []
    au0, av0, au1, av1 = region
    cw = (au1 - au0) / grid
    ch = (av1 - av0) / grid
    rows = list(rows) if rows is not None else list(range(grid))
    cols = list(cols) if cols is not None else list(range(grid))
    key = Vector((-0.25, -0.35, 1.0)).normalized()
    placed = tries = 0
    while placed < n_cards and tries < n_cards * 20:
        tries += 1
        c, r = rng.choices(lob, wts)[0]
        d = Vector((rng.gauss(0, 1), rng.gauss(0, 1), rng.gauss(0, 1))).normalized()
        d.z = d.z * 0.85 + up_bias * 0.3
        d.normalize()
        rr = r * (shell[0] + (shell[1] - shell[0]) * math.sqrt(rng.random()))
        p = c + d * rr
        if _field(p, lob) > 2.2 and rng.random() < 0.7:
            continue
        nf = canopy_normal(p, lob)
        cn = (nf * (1 - face_camera) + CAM * face_camera +
              Vector((rng.gauss(0, 0.35), rng.gauss(0, 0.35), rng.gauss(0, 0.35)))).normalized()
        if cn.dot(CAM) < min_facing:
            cn = (cn + CAM * (min_facing - cn.dot(CAM) + 0.1)).normalized()
        ref = Vector((0, 0, 1)) if abs(cn.z) < 0.95 else Vector((1, 0, 0))
        t1 = cn.cross(ref).normalized()
        t2 = cn.cross(t1).normalized()
        ang = rng.uniform(0, 2 * math.pi)
        a1 = t1 * math.cos(ang) + t2 * math.sin(ang)
        a2 = cn.cross(a1).normalized()
        s = card_size * rng.uniform(*size_jitter) * 0.5
        quad = [p - a1 * s - a2 * s, p + a1 * s - a2 * s, p + a1 * s + a2 * s, p - a1 * s + a2 * s]
        if (quad[1] - quad[0]).cross(quad[2] - quad[0]).dot(cn) < 0:
            quad = [quad[0], quad[3], quad[2], quad[1]]
            uvq = [(0, 0), (0, 1), (1, 1), (1, 0)]
        else:
            uvq = [(0, 0), (1, 0), (1, 1), (0, 1)]
        depth = min(max((p - c).length / r, 0), 1.1)
        nl = (p - c).normalized()
        up = (nl.dot(key) * 0.6 + nf.dot(key) * 0.4) * 0.5 + 0.5
        score = depth_weight * depth + sky_weight * up + 0.1 * rng.random() - 0.05 + tint_bias
        row = rows[min(max(int(score * len(rows)), 0), len(rows) - 1)]
        col = cols[rng.randrange(len(cols))]
        cu0 = au0 + col * cw
        cv1 = av1 - row * ch
        cv0 = cv1 - ch
        base = len(verts)
        verts.extend(quad)
        faces.append((base, base + 1, base + 2, base + 3))
        for (uu, vv) in uvq:
            uvs.append((cu0 + uu * cw, cv0 + vv * ch))
        for q in quad:
            n_s = ((q - c).normalized() * lobe_weight + canopy_normal(q, lob) * (1 - lobe_weight)).normalized()
            nrm.append((n_s * normal_blend + cn * (1 - normal_blend)).normalized())
        placed += 1
    return cards_object(name, verts, faces, uvs, nrm, slot)


def tuft_cards(name, cards, slot='foliage', normal_up=0.85):
    """Front-facing bent cards for grass / flower tufts.

    cards: list of dicts {pos (x, y, z base centre), w, h, yaw (radians, 0 = facing camera,
    clamp to +-1.1), lean (radians, top toward -Y > 0), region (u0, v0, u1, v1), segs (1 or 2),
    bend (forward curl of the top segment)}. Two vertical segments per card let the blade clump
    curl; 2 to 4 triangles per card."""
    verts, faces, uvs, nrm = [], [], [], []
    for cd in cards:
        x, y, z = cd['pos']
        w, h = cd['w'], cd['h']
        yaw = max(-1.1, min(1.1, cd.get('yaw', 0.0)))
        lean = cd.get('lean', 0.0)
        bend = cd.get('bend', 0.0)
        segs = cd.get('segs', 2)
        u0, v0, u1, v1 = cd['region']
        right = Vector((math.cos(yaw), math.sin(yaw), 0))
        fwd = Vector((math.sin(yaw), -math.cos(yaw), 0))        # card normal, toward the camera at yaw 0
        rows = []
        p = Vector((x, y, z))
        for k in range(segs + 1):
            t = k / segs
            ang = lean + bend * t
            up = Vector((0, 0, 1)) * math.cos(ang) + fwd * math.sin(ang)
            if k == 0:
                cen = p
            else:
                cen = rows[-1][2] + up * (h / segs)
            rows.append((cen - right * (w / 2), cen + right * (w / 2), cen, t))
        base = len(verts)
        for (l, r_, _, _) in rows:
            verts.extend([l, r_])
        for k in range(segs):
            a = base + 2 * k
            f = (a, a + 1, a + 3, a + 2)
            q0, q1, q3 = verts[f[0]], verts[f[1]], verts[f[3]]
            if (q1 - q0).cross(q3 - q0).dot(CAM) < 0:
                f = (f[0], f[3], f[2], f[1])
            faces.append(f)
            for vi in f:
                kk = (vi - base) // 2
                side = (vi - base) % 2
                uvs.append((u0 + (u1 - u0) * side, v0 + (v1 - v0) * rows[kk][3]))
                nn = (Vector((0, 0, 1)) * normal_up + fwd * (1 - normal_up) + Vector((0, -0.25, 0))).normalized()
                nrm.append(nn)
    return cards_object(name, verts, faces, uvs, nrm, slot)
