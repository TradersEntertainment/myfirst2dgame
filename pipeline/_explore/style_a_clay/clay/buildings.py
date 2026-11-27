"""clay.buildings -- the stone cottage (Cappadocia flavoured), built as chunky clay solids."""
import math

import bmesh
import bpy
import numpy as np
from mathutils import Vector

from . import core as C
from . import props as PR

W, D = 4.5, 3.2          # footprint
EAVE, RIDGE = 2.55, 3.7  # wall heights


def _prism(name, profile_yz, x0, x1):
    bm = bmesh.new()
    a = [bm.verts.new((x0, y, z)) for y, z in profile_yz]
    b = [bm.verts.new((x1, y, z)) for y, z in profile_yz]
    n = len(profile_yz)
    bm.faces.new(a[::-1])
    bm.faces.new(b)
    for i in range(n):
        bm.faces.new((a[i], a[(i + 1) % n], b[(i + 1) % n], b[i]))
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    me = bpy.data.meshes.new(name)
    bm.to_mesh(me)
    bm.free()
    return C.new_mesh_object(name, me)


def _boolean(ob, cutter, op="DIFFERENCE"):
    m = ob.modifiers.new("bool", "BOOLEAN")
    m.operation = op
    m.object = cutter
    m.solver = "EXACT"
    C.apply_modifiers(ob)
    bpy.data.objects.remove(cutter)
    return ob


DOOR = dict(x=-0.75, w=1.0, h=1.95)
WIN = dict(x=1.05, w=0.86, h=0.82, z=1.05)


def walls(seed=1):
    hw, hd = W / 2, D / 2
    ob = _prism("walls", [(-hd, 0), (hd, 0), (hd, EAVE), (0, RIDGE), (-hd, EAVE)], -hw, hw)
    # recesses for door and window
    _boolean(ob, C.rounded_box("cut", (DOOR["w"], 0.5, DOOR["h"] * 2), bevel=0.0, smooth_sub=0,
                               loc=(DOOR["x"], -hd, 0.0)))
    _boolean(ob, C.rounded_box("cut", (WIN["w"], 0.5, WIN["h"]), bevel=0.0, smooth_sub=0,
                               loc=(WIN["x"], -hd, WIN["z"] + WIN["h"] / 2)))
    # chunky additions that melt into the clay: plinth course, corner quoins
    rng = C.rng(seed)
    adds = []
    x = -hw - 0.05
    while x < hw:
        w = rng.uniform(0.38, 0.62)
        if not (DOOR["x"] - DOOR["w"] / 2 - 0.05 < x + w / 2 < DOOR["x"] + DOOR["w"] / 2 + 0.05):
            adds.append(C.rounded_box("pl", (w, 0.16, 0.3), bevel=0.07, loc=(x + w / 2, -hd - 0.04, 0.12)))
        x += w + 0.03
    for sx in (-1, 1):
        z = 0.25
        k = 0
        while z < EAVE - 0.15:
            h = rng.uniform(0.26, 0.34)
            wq = 0.5 if k % 2 == 0 else 0.34
            adds.append(C.rounded_box("q", (wq, 0.14, h - 0.04), bevel=0.06,
                                      loc=(sx * (hw - wq / 2 + 0.06), -hd - 0.03, z + h / 2)))
            adds.append(C.rounded_box("q", (0.14, wq, h - 0.04), bevel=0.06,
                                      loc=(sx * (hw + 0.03), -hd + wq / 2 - 0.06, z + h / 2)))
            z += h
            k += 1
    ob = C.join([ob] + adds, "walls")
    C.remesh(ob, 0.045)
    C.smooth(ob, 3, 0.5)
    C.wonk(ob, amp=0.035, scale=0.45, seed=seed, lean=(0.012, 0.0), sag=0.0)
    C.displace(ob, 0.012, 2.5, seed)
    return ob


def roof(seed=2):
    """Barrel-tile rows down both slopes + ridge, on a chunky slab with a fat eave."""
    rng = C.rng(seed)
    hw, hd = W / 2, D / 2
    ov_x, ov_y = 0.38, 0.42
    pitch_z = RIDGE - EAVE
    slope_len_y = hd + ov_y
    dz_dy = pitch_z / hd
    parts = []
    # slab (both slopes) as a thick prism
    t = 0.16
    prof = [(-hd - ov_y, EAVE - ov_y * dz_dy), (-hd - ov_y, EAVE - ov_y * dz_dy + t),
            (0, RIDGE + t + 0.02), (hd + ov_y, EAVE - ov_y * dz_dy + t), (hd + ov_y, EAVE - ov_y * dz_dy),
            (0, RIDGE + 0.02)]
    slab = _prism("slab", prof, -hw - ov_x, hw + ov_x)
    parts.append(slab)
    pitch = 0.255
    n = int((W + 2 * ov_x) / pitch)
    for side in (-1, 1):
        for i in range(n + 1):
            x = -hw - ov_x + i * pitch + rng.uniform(-0.015, 0.015)
            pts, rad = [], []
            steps = 9
            for j in range(steps + 1):
                f = j / steps
                y = side * (0.02 + f * (slope_len_y - 0.02))
                z = RIDGE + t + 0.06 - abs(y) * dz_dy
                pts.append((x + rng.uniform(-0.01, 0.01), y, z))
                bump = 1.0 + 0.16 * (0.5 + 0.5 * math.cos(f * steps * math.pi))
                rad.append(0.105 * bump)
            tb = C.tube("tile", pts, rad, verts=10)
            parts.append(tb)
    ridge = C.tube("ridge", [(-hw - ov_x - 0.05, 0, RIDGE + t + 0.12), (hw + ov_x + 0.05, 0, RIDGE + t + 0.12)],
                   [0.14, 0.14], verts=12)
    parts.append(ridge)
    ob = C.join(parts, "roof")
    C.remesh(ob, 0.03)
    C.smooth(ob, 2, 0.5)
    C.wonk(ob, amp=0.03, scale=0.5, seed=seed, sag=0.06)
    return ob


def chimney(seed=3):
    hw = W / 2
    x, y = 1.35, 0.55
    b = C.rounded_box("chim", (0.62, 0.56, 1.25), bevel=0.1, loc=(x, y, 3.3 + 0.62))
    cap = C.rounded_box("ccap", (0.78, 0.72, 0.14), bevel=0.06, loc=(x, y, 4.62))
    pot = C.cylinder("cpot", r=0.14, h=0.2, loc=(x, y, 4.66), r_top=0.12, verts=12, bevel=0.03)
    ob = C.join([b, cap, pot], "chimney")
    C.wonk(ob, amp=0.02, lean=(0.03, 0.0), seed=seed)
    return ob


def door_and_window(seed=4):
    hd = D / 2
    parts_wood, parts_iron, parts_frame = [], [], []
    dx, dw, dh = DOOR["x"], DOOR["w"], DOOR["h"]
    # door planks (recessed)
    n = 4
    for i in range(n):
        pw = dw / n
        p = C.rounded_box("dp", (pw - 0.015, 0.07, dh - 0.04), bevel=0.025,
                          loc=(dx - dw / 2 + pw * (i + 0.5), -hd + 0.06, dh / 2))
        C.wonk(p, amp=0.006, seed=seed + i)
        parts_wood.append(p)
    for z in (0.4, dh - 0.45):
        parts_wood.append(C.rounded_box("ledge", (dw - 0.1, 0.05, 0.13), bevel=0.02, loc=(dx, -hd + 0.0, z)))
    # stone frame: jambs + chunky lintel + step
    for sx in (-1, 1):
        parts_frame.append(C.rounded_box("jamb", (0.2, 0.26, dh + 0.1), bevel=0.07,
                                         loc=(dx + sx * (dw / 2 + 0.07), -hd - 0.04, (dh + 0.1) / 2)))
    parts_frame.append(C.rounded_box("lintel", (dw + 0.6, 0.3, 0.3), bevel=0.09, loc=(dx, -hd - 0.05, dh + 0.17)))
    parts_frame.append(C.rounded_box("step", (dw + 0.5, 0.5, 0.16), bevel=0.06, loc=(dx, -hd - 0.24, 0.06)))
    # iron: ring handle, hinges, studs
    ring = C.tube("ring", [(dx + 0.3 + 0.07 * math.cos(a), -hd - 0.0, 1.0 + 0.07 * math.sin(a))
                           for a in np.linspace(0, 2 * math.pi, 14)], 0.018, verts=6, cap=False)
    parts_iron.append(ring)
    parts_iron.append(C.sphere("knob", 0.045, loc=(dx + 0.3, -hd - 0.0, 1.08)))
    for z in (0.4, dh - 0.45):
        parts_iron.append(C.rounded_box("hinge", (0.45, 0.03, 0.06), bevel=0.012, loc=(dx - dw / 2 + 0.26, -hd - 0.02, z)))
    # window: frame, sill, muntins, shutters
    wx, ww, wh, wz = WIN["x"], WIN["w"], WIN["h"], WIN["z"]
    fr = []
    for sx in (-1, 1):
        fr.append(C.rounded_box("wf", (0.12, 0.16, wh + 0.12), bevel=0.04, loc=(wx + sx * (ww / 2 + 0.0), -hd - 0.02, wz + wh / 2)))
    fr.append(C.rounded_box("wf", (ww + 0.12, 0.16, 0.12), bevel=0.04, loc=(wx, -hd - 0.02, wz + wh)))
    fr.append(C.rounded_box("wf", (ww + 0.12, 0.16, 0.1), bevel=0.04, loc=(wx, -hd - 0.02, wz)))
    fr.append(C.rounded_box("mun", (0.05, 0.06, wh), bevel=0.015, loc=(wx, -hd + 0.07, wz + wh / 2), smooth_sub=0))
    fr.append(C.rounded_box("mun", (ww, 0.06, 0.05), bevel=0.015, loc=(wx, -hd + 0.07, wz + wh * 0.55), smooth_sub=0))
    sill = C.rounded_box("sill", (ww + 0.42, 0.34, 0.12), bevel=0.05, loc=(wx, -hd - 0.1, wz - 0.06))
    parts_frame.append(sill)
    shutters = []
    for sx in (-1, 1):
        sh = []
        for i in range(3):
            sh.append(C.rounded_box("sh", (ww / 2 / 3 - 0.01, 0.05, wh + 0.02), bevel=0.018,
                                    loc=(ww / 4 / 3 * (2 * i + 1) - ww / 4, 0, 0)))
        sh.append(C.rounded_box("shb", (ww / 2 - 0.02, 0.03, 0.08), bevel=0.012, loc=(0, -0.03, wh * 0.3)))
        sh.append(C.rounded_box("shb", (ww / 2 - 0.02, 0.03, 0.08), bevel=0.012, loc=(0, -0.03, -wh * 0.3)))
        s = C.join(sh, "shutter")
        # hinge at the outer frame edge, opened ~115 degrees toward the camera
        s.location = (-sx * ww / 4, 0, 0)
        C.apply_transform(s)
        s.rotation_euler = (0, 0, sx * math.radians(-62))
        C.apply_transform(s)
        s.location = (wx + sx * (ww / 2 + 0.06), -hd - 0.1, wz + wh / 2)
        C.apply_transform(s)
        shutters.append(s)
    glass = C.rounded_box("glass", (ww - 0.02, 0.04, wh - 0.02), bevel=0.01, loc=(wx, -hd + 0.12, wz + wh / 2), smooth_sub=0)
    return parts_wood, parts_iron, parts_frame, fr, shutters, glass


def vine(seed=5):
    rng = C.rng(seed)
    hd = D / 2
    base = np.array([-1.72, -hd - 0.07, 0.0])
    pts = [base]
    p = base.copy()
    for i in range(14):
        p = p + np.array([rng.uniform(-0.06, 0.12), 0, 0.19])
        p[1] = -hd - 0.07
        pts.append(p.copy())
    for i in range(7):
        p = p + np.array([0.18, 0, rng.uniform(-0.04, 0.04)])
        pts.append(p.copy())
    stem = C.tube("vstem", [tuple(q) for q in pts], [0.035] + [0.026] * (len(pts) - 2) + [0.012], verts=6)
    leaves = []
    for i, q in enumerate(pts[1:]):
        for k in range(rng.randint(3, 5)):
            off = np.array([rng.uniform(-0.22, 0.22), -rng.uniform(0.02, 0.1), rng.uniform(-0.15, 0.15)])
            from .nature import leaf_shape
            lf = leaf_shape("vl", rng.uniform(0.13, 0.19), rng.uniform(0.1, 0.13), 0.02)
            C.place(lf, tuple(q + off), (rng.uniform(1.1, 1.9), rng.uniform(-0.5, 0.5), rng.uniform(0, 6.28)))
            leaves.append(lf)
    # a few bunches of grapes-ish purple berries
    berries = []
    for q in (pts[8], pts[15], pts[19]):
        for k in range(7):
            berries.append(C.sphere("b", 0.03, loc=tuple(q + np.array([rng.uniform(-0.04, 0.04), -0.08, -0.05 - 0.035 * (k % 4)])), seg=8, rings=5))
    C.flat(stem, "#5b4434", 0.1)
    lv = C.join(leaves, "vleaves")
    C.gouache(lv, "#2c4f3a", "#9cc263", z_range=(0, 3), noise=0.15, ao=0.0, seed=seed, top_light=0.2)
    br = C.join(berries, "berries")
    C.gouache(br, "#3d2a52", "#8a5aa6", noise=0.1, ao=0.0, seed=seed, top_light=0.4)
    return C.join([stem, lv, br], "vine")


def cottage(name="cottage", loc=(0, 0, 0), seed=11):
    wl = walls(seed)
    C.gouache(wl, "#b88c80", "#f2d2ab", z_range=(0, RIDGE), grad_pow=0.7, noise=0.12, noise_scale=1.2, hue=0.06,
              ao=0.7, ao_rays=8, ao_dist=0.6, ao_tint="#6a5a8e", dirt=0.6, dirt_h=0.5, dirt_col="#8c6a5a",
              seed=seed, top_light=0.1)
    C.set_mask(wl, "stone", 1.0)
    rf = roof(seed + 1)
    C.gouache(rf, "#9c3f2a", "#e8875a", z_range=(EAVE - 0.4, RIDGE + 0.3), grad_pow=1.0, noise=0.16, noise_scale=2.0,
              hue=0.08, ao=0.85, ao_rays=8, ao_dist=0.3, ao_tint="#5a3050", seed=seed, top_light=0.25)
    co = C.get_co(rf)
    # row-by-row colour variation and paler lichen dabs
    row = np.floor((co[:, 0] + 3) / 0.255)
    rr = np.random.default_rng(seed).random(200)
    col = C.get_paint(rf) * (0.86 + 0.28 * rr[row.astype(int) % 200])[:, None]
    C.set_paint(rf, col)
    lich = np.clip(C.fbm(co * 2.2, 3, seed=seed + 7) * 2.2 - 0.6, 0, 1)
    C.tint_where(rf, lich, "#d9c59a", 0.5)
    ch = chimney(seed + 2)
    C.gouache(ch, "#a98276", "#ebc6a2", noise=0.12, ao=0.6, ao_rays=8, ao_dist=0.3, ao_tint="#6a5a8e", seed=seed + 2,
              top_light=0.2)
    C.set_mask(ch, "stone", 1.0)
    cco = C.get_co(ch)
    C.tint_where(ch, np.clip((cco[:, 2] - 4.45) * 6, 0, 1), "#4a3a3a", 0.55)   # soot at the top
    wood, iron, frame, wframe, shutters, glass = door_and_window(seed + 3)
    dw = C.join(wood, "doorw")
    C.gouache(dw, "#265c6b", "#4f9aa3", noise=0.12, ao=0.6, ao_rays=8, ao_dist=0.3, seed=seed + 3, top_light=0.1,
              dirt=0.4, dirt_h=0.35)
    C.set_mask(dw, "woodv", 1.0)
    ir = C.join(iron, "iron")
    C.gouache(ir, "#26242c", "#5a5560", noise=0.05, ao=0.0, seed=seed)
    fm = C.join(frame, "frame")
    C.gouache(fm, "#a7897e", "#f6dfbd", noise=0.12, ao=0.5, ao_rays=8, ao_dist=0.3, seed=seed + 4, top_light=0.3,
              dirt=0.4, dirt_h=0.25)
    wf = C.join(wframe, "wframe")
    C.gouache(wf, "#b9ab95", "#f7ecd6", noise=0.06, ao=0.5, ao_rays=8, ao_dist=0.2, seed=seed + 5, top_light=0.2)
    C.set_mask(wf, "woodv", 0.5)
    sh = C.join(shutters, "shutters")
    C.gouache(sh, "#265c6b", "#5aa5aa", noise=0.12, ao=0.5, ao_rays=8, ao_dist=0.25, seed=seed + 6, top_light=0.1)
    C.set_mask(sh, "woodv", 1.0)
    vn = vine(seed + 7)
    body = C.join([wl, rf, ch, dw, ir, fm, wf, sh, vn], name)
    C.finish(body)
    C.finish(glass, C.mat_emit("emit_window", "#ffb066", 4.0, base="#f3c98a"))
    body = C.join([body, glass], name)
    return C.place(body, loc)


def cottage_dressing(loc=(0, 0, 0), seed=12):
    """Bench, flowerpots with geraniums, a step pot cluster. Separate props (own assets)."""
    hd = D / 2
    x0, y0, z0 = loc
    out = []
    out.append(PR.bench("bench", loc=(x0 + WIN["x"], y0 - hd - 0.42, z0)))
    pots = [((DOOR["x"] - 0.95, -hd - 0.38), 0.42, 0.2, 0), ((DOOR["x"] - 1.3, -hd - 0.25), 0.3, 0.15, 2),
            ((DOOR["x"] + 0.78, -hd - 0.55), 0.34, 0.16, 0)]
    for i, ((px, py), h, r, kind) in enumerate(pots):
        p = PR.clay_pot("fpot%d" % i, h=h, r=r, kind=kind, colour=("#94452c", "#de8656"), seed=seed + i,
                        loc=(x0 + px, y0 + py, z0))
        out.append(p)
        # geranium: small leafy mound + red/pink flower heads
        from .nature import bush
        b = bush("ger%d" % i, loc=(x0 + px, y0 + py, z0 + h * 0.86), size=(r * 1.2, r, r * 0.9), seed=seed + 20 + i,
                 dark="#24443a", mid="#3f7a45", light="#94c062", flowers=(["#e0413a", "#f07aa0", "#f2c14a"][i % 3], 9),
                 loose=0)
        out.append(b)
    return out
