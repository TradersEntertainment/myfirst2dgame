"""clay.characters -- Lale and Lokum as rigid-part puppets with visible ball joints (TECH_SPEC 6.2).

Every part is its own mesh object whose origin is its joint pivot; parts are parented into a
hierarchy only for posing in Blender. Rest pose: standing, facing -Y, feet on Z=0.
"""
import math

import bpy
import numpy as np
from mathutils import Euler, Matrix, Vector

from . import core as C
from . import props as PR
from .nature import leaf_shape

SKIN = ("#b97c55", "#e8b48c")
INDIGO = ("#1f2a5e", "#3d4f9a")
CREAM = "#f3e3c4"
TERRA = ("#8a4330", "#c56f4a")
BOOT = ("#3f2a22", "#80553a")
JOINT = ("#9a7350", "#e0b27e")   # pale wood ball joints
HAIR = ("#20150f", "#4a3020")
MARIGOLD = "#f0a22a"
BRASS = ("#8a6320", "#f0c25a")
COPPER = ("#7a3a22", "#e08a52")


class Puppet:
    def __init__(self, name):
        self.name = name
        self.parts = {}      # part -> object
        self.parent = {}
        self.coll = C.get_collection(name)

    def add(self, part, ob, pivot, parent=None):
        """ob is modelled in rest-pose world space; move its origin to the pivot."""
        full = "chr_%s_%s" % (self.name, part)
        ob.name = full
        ob.data.name = full
        ob.data.transform(Matrix.Translation(-Vector(pivot)))
        ob.location = pivot
        for c in list(ob.users_collection):
            c.objects.unlink(ob)
        self.coll.objects.link(ob)
        self.parts[part] = ob
        self.parent[part] = parent
        return ob

    def link_hierarchy(self):
        for part, par in self.parent.items():
            if par:
                ob, po = self.parts[part], self.parts[par]
                ob.parent = po
                ob.matrix_parent_inverse = po.matrix_world.inverted()

    def pose(self, rots):
        """rots: part -> (rx, ry, rz) degrees, about the part's pivot in rest-pose axes."""
        for part, r in rots.items():
            self.parts[part].rotation_euler = tuple(math.radians(v) for v in r)

    def place(self, loc, yaw_deg, root="pelvis"):
        r = self.parts[root]
        rest = Vector(r.location)
        r.location = Vector(loc) + Matrix.Rotation(math.radians(yaw_deg), 3, "Z") @ rest
        rr = r.rotation_euler.copy()
        r.rotation_euler = (rr.x, rr.y, rr.z + math.radians(yaw_deg))


def _capsule(name, a, b, r0, r1=None, res=0.008):
    r1 = r0 if r1 is None else r1
    a, b = np.array(a, float), np.array(b, float)
    el = []
    n = 6
    for i in range(n + 1):
        t = i / n
        el.append(dict(co=tuple(a + (b - a) * t), r=r0 + (r1 - r0) * t, k=2.0))
    ob = C.blobs(name, el, res=res)
    return ob


def _ball(name, c, r):
    return C.sphere(name, r, loc=c, seg=20, rings=12)


def _paint_joint(ob, centre, r, seed=0):
    co = C.world_co(ob)
    m = np.linalg.norm(co - np.array(centre), axis=1) < r * 1.05
    C.tint_where(ob, m, JOINT[1], 0.85)


# --------------------------------------------------------------------------------------------
# Lale
# --------------------------------------------------------------------------------------------

def build_lale():
    P = Puppet("lale")
    hip_z, knee_z, ankle_z = 0.55, 0.31, 0.1
    sh_z = 0.84
    # ---------------- head (with hair cap, ears, face) ----------------
    hc = np.array([0.0, 0.0, 1.06])
    head = C.sphere("head", 0.175, loc=tuple(hc), scale=(1.06, 1.0, 0.98), seg=64, rings=40)
    co = C.get_co(head)
    # soft chin / cheeks fuller at the bottom front
    rel = co - hc
    low = np.clip(-rel[:, 2] / 0.17, 0, 1)
    co[:, 0] *= 1 + 0.05 * low
    co[:, 1] -= 0.012 * low * (rel[:, 1] < 0)
    C.set_co(head, co)
    C.gouache(head, SKIN[0], SKIN[1], z_range=(0.88, 1.24), noise=0.04, hue=0.02, ao=0.0, seed=1, top_light=0.1)
    co = C.get_co(head)
    # blush
    for sx in (-1, 1):
        d = np.linalg.norm(co - (hc + np.array([sx * 0.095, -0.15, -0.045])), axis=1)
        C.tint_where(head, np.clip(1 - d / 0.045, 0, 1) ** 0.8, "#e06a5a", 0.55)
    # hair: a cap over top/back with a soft fringe, side tufts
    hair_el = [dict(t="ELLIPSOID", co=tuple(hc + np.array([0, 0.025, 0.035])), r=0.19, s=(0.195, 0.19, 0.175)),
               dict(t="ELLIPSOID", co=tuple(hc + np.array([0, -0.07, 0.115])), r=0.1, s=(0.15, 0.07, 0.06)),
               dict(t="ELLIPSOID", co=tuple(hc + np.array([-0.06, -0.12, 0.085])), r=0.06, s=(0.07, 0.045, 0.045), rot=(0, 0.5, 0)),
               dict(t="ELLIPSOID", co=tuple(hc + np.array([0.07, -0.12, 0.09])), r=0.06, s=(0.07, 0.045, 0.04), rot=(0, -0.4, 0)),
               dict(co=tuple(hc + np.array([-0.16, -0.02, -0.03])), r=0.055),
               dict(co=tuple(hc + np.array([0.16, -0.02, -0.03])), r=0.055),
               dict(t="ELLIPSOID", co=tuple(hc + np.array([0, -0.06, -0.06])), r=0.12, s=(0.12, 0.08, 0.12), neg=True, k=3.0)]
    hair = C.blobs("hair", hair_el, res=0.008)
    # cut the face open: remove hair verts in front-lower region
    hco = C.get_co(hair)
    rel = hco - hc
    C.gouache(hair, HAIR[0], HAIR[1], z_range=(0.95, 1.26), noise=0.1, ao=0.0, seed=2, top_light=0.3)
    # strand grooves painted
    ang = np.arctan2(rel[:, 0], rel[:, 1])
    C.tint_where(hair, (np.sin(ang * 26) > 0.6) & (rel[:, 2] > 0.02), "#120a08", 0.35)
    # eyes: dark dots with a tiny highlight, nose bump, smile
    feats = []
    for sx in (-1, 1):
        ec = hc + np.array([sx * 0.064, -0.168, 0.0])
        e = C.sphere("eye", 0.024, loc=tuple(ec), scale=(0.85, 0.5, 1.15), seg=16, rings=10)
        C.flat(e, "#1c1210", 0.0)
        hl = C.sphere("hl", 0.0075, loc=tuple(ec + np.array([sx * 0.006 + 0.004, -0.011, 0.011])), seg=8, rings=6)
        C.flat(hl, "#fff6ea", 0.0)
        brow = C.tube("brow", [tuple(ec + np.array([-0.022, -0.006, 0.042])), tuple(ec + np.array([0, -0.009, 0.05])),
                               tuple(ec + np.array([0.022, -0.006, 0.044]))], 0.0055, verts=6)
        C.flat(brow, "#2a1a12", 0.0)
        feats += [e, hl, brow]
    nose = C.sphere("nose", 0.022, loc=tuple(hc + np.array([0, -0.18, -0.035])), scale=(1.0, 0.8, 0.8), seg=12, rings=8)
    C.gouache(nose, SKIN[1], "#f0c09a", ao=0.0, noise=0.0)
    mouth = C.tube("mouth", [tuple(hc + np.array([x, -0.171 + abs(x) * 0.3, -0.088 + 22.0 * x * x])) for x in np.linspace(-0.025, 0.025, 6)],
                   0.0045, verts=6)
    C.flat(mouth, "#7a2e2e", 0.0)
    ears = []
    for sx in (-1, 1):
        ea = C.sphere("ear", 0.03, loc=tuple(hc + np.array([sx * 0.18, 0.0, -0.02])), scale=(0.6, 1.0, 1.2), seg=12, rings=8)
        C.gouache(ea, SKIN[0], SKIN[1], ao=0.0, noise=0.0)
        ears.append(ea)
    neck = _capsule("neck", (0, 0, 0.84), (0, 0, 0.93), 0.045)
    C.gouache(neck, SKIN[0], SKIN[1], ao=0.0, noise=0.0)
    headob = C.join([head, hair, nose, mouth, neck] + feats + ears, "head")
    C.finish(headob)
    P.add("head", headob, (0, 0, 0.88), "torso")
    # ---------------- hat ----------------
    hz = hc[2] + 0.115
    brim = C.sphere("brim", 0.3, loc=(0, 0, hz), scale=(1.0, 1.0, 0.07), seg=40, rings=12)
    co = C.get_co(brim)
    r = np.linalg.norm(co[:, :2], axis=1)
    co[:, 2] -= 0.03 * (r / 0.3) ** 2            # brim droops a little
    co[:, 2] += 0.012 * np.sin(np.arctan2(co[:, 1], co[:, 0]) * 3) * (r / 0.3) ** 2   # wavy edge
    C.set_co(brim, co)
    crown = C.blobs("crown", [dict(t="ELLIPSOID", co=(0, 0, hz + 0.05), r=0.13, s=(0.15, 0.145, 0.11))], res=0.008)
    ribbon = C.cylinder("ribbon", r=0.152, h=0.045, loc=(0, 0, hz + 0.008), verts=32, bevel=0.01, sub=1)
    bow = C.blobs("bow", [dict(t="ELLIPSOID", co=(0.1, 0.11, hz + 0.03), r=0.03, s=(0.045, 0.02, 0.03), rot=(0, 0.4, 0.7)),
                          dict(t="ELLIPSOID", co=(0.15, 0.06, hz + 0.03), r=0.03, s=(0.045, 0.02, 0.03), rot=(0, -0.4, 0.7)),
                          dict(t="ELLIPSOID", co=(0.15, 0.14, hz - 0.06), r=0.02, s=(0.02, 0.012, 0.07), rot=(0.3, 0, 0.7))], res=0.006)
    straw = C.join([brim, crown], "straw")
    C.gouache(straw, "#c79a4f", "#f6dc93", noise=0.1, ao=0.4, ao_rays=6, ao_dist=0.1, seed=3, top_light=0.3)
    co = C.get_co(straw)
    ang = np.arctan2(co[:, 1], co[:, 0])
    rr = np.linalg.norm(co[:, :2], axis=1)
    weave = (np.sin(ang * 60) * np.sin(rr * 160) > 0.25)
    C.tint_where(straw, weave, "#b8863e", 0.35)
    C.tint_where(straw, np.abs(rr - 0.29) < 0.012, "#a87a3a", 0.5)
    rb = C.join([ribbon, bow], "rib")
    C.gouache(rb, "#d9822a", MARIGOLD, ao=0.0, noise=0.05, seed=4, top_light=0.3)
    hat = C.join([straw, rb], "hat")
    C.finish(hat)
    hat.data.transform(Matrix.Translation((0, 0, -hz)))
    hat.data.transform(Matrix.Rotation(math.radians(-6), 4, "X") @ Matrix.Rotation(math.radians(4), 4, "Y"))
    hat.data.transform(Matrix.Translation((0, 0, hz)))
    P.add("hat", hat, (0, 0, hz), "head")
    # ---------------- braid ----------------
    bpts = [hc + np.array([0, 0.15, -0.05])]
    beads = []
    for i in range(7):
        p = hc + np.array([0.0 + 0.01 * math.sin(i), 0.17 + 0.012 * i, -0.08 - 0.055 * i])
        beads.append(dict(t="ELLIPSOID", co=tuple(p), r=0.04 - 0.003 * i, s=(0.05 - 0.004 * i, 0.04 - 0.003 * i, 0.04), rot=(0.0, 0.5 * (-1) ** i, 0)))
        bpts.append(p)
    braid = C.blobs("braid", beads, res=0.006)
    C.gouache(braid, HAIR[0], HAIR[1], noise=0.1, ao=0.5, ao_rays=6, ao_dist=0.05, seed=5, top_light=0.3)
    endp = bpts[-1] + np.array([0, 0.006, -0.04])
    tie = C.cylinder("tie", r=0.026, h=0.03, loc=tuple(endp), verts=14, bevel=0.008)
    C.flat(tie, "#c8322a", 0.05)
    tuft = C.blobs("tuft", [dict(t="ELLIPSOID", co=tuple(endp + np.array([0, 0.004, -0.04])), r=0.03, s=(0.035, 0.03, 0.045))], res=0.006)
    C.gouache(tuft, HAIR[0], HAIR[1], ao=0.0)
    braidob = C.join([braid, tie, tuft], "braid")
    C.finish(braidob)
    P.add("braid", braidob, tuple(hc + np.array([0, 0.15, -0.05])), "head")
    # ---------------- torso: indigo poncho with cream geometric border ----------------
    pon = C.blobs("poncho", [dict(t="ELLIPSOID", co=(0, 0.0, 0.77), r=0.16, s=(0.18, 0.13, 0.12)),
                             dict(t="ELLIPSOID", co=(0, 0.0, 0.66), r=0.2, s=(0.25, 0.16, 0.15)),
                             dict(t="ELLIPSOID", co=(0, 0.0, 0.56), r=0.2, s=(0.3, 0.19, 0.09))], res=0.008)
    co = C.get_co(pon)
    co[:, 2] = np.maximum(co[:, 2], 0.5 + 0.015 * np.sin(np.arctan2(co[:, 1], co[:, 0]) * 5))
    C.set_co(pon, co)
    C.smooth(pon, 2, 0.4)
    collar = C.cylinder("collar", r=0.075, h=0.04, loc=(0, 0, 0.84), verts=20, bevel=0.012)
    C.gouache(pon, INDIGO[0], INDIGO[1], z_range=(0.5, 0.88), noise=0.08, ao=0.4, ao_rays=6, ao_dist=0.1, seed=6,
              top_light=0.25, ao_tint="#2a1f4a")
    co = C.get_co(pon)
    ang = np.arctan2(co[:, 0], -co[:, 1])
    hz0 = co[:, 2] - 0.5 - 0.015 * np.sin(np.arctan2(co[:, 1], co[:, 0]) * 5)
    band = (hz0 > 0.012) & (hz0 < 0.072)
    # zig-zag / diamond pattern inside the band
    u = (ang * 0.26 / (2 * math.pi) * 40) % 1.0
    tri = np.abs(u - 0.5) * 2
    v = (hz0 - 0.012) / 0.06
    diamond = (np.abs(v - 0.5) * 2 + tri) < 1.0
    C.tint_where(pon, band, CREAM, 0.95)
    C.tint_where(pon, band & diamond, "#c8452e", 0.85)
    C.tint_where(pon, (hz0 > 0.0) & (hz0 < 0.012), "#e9a23b", 0.9)
    C.tint_where(pon, (hz0 > 0.074) & (hz0 < 0.084), CREAM, 0.9)
    C.gouache(collar, INDIGO[0], INDIGO[1], ao=0.0)
    # chest stripe pattern - a cream yoke line
    C.tint_where(pon, (co[:, 2] > 0.795) & (co[:, 2] < 0.808) & (co[:, 1] < 0), CREAM, 0.8)
    torso = C.join([pon, collar], "torso")
    C.finish(torso)
    P.add("torso", torso, (0, 0, hip_z + 0.04), "pelvis")
    # ---------------- pelvis (trousers top + belt) ----------------
    pel = C.blobs("pel", [dict(t="ELLIPSOID", co=(0, 0, hip_z + 0.02), r=0.12, s=(0.15, 0.11, 0.09))], res=0.008)
    C.gouache(pel, TERRA[0], TERRA[1], ao=0.0, seed=7)
    belt = C.cylinder("belt", r=0.15, h=0.03, loc=(0, 0, hip_z + 0.06), verts=24, bevel=0.008)
    C.gouache(belt, "#4a2f22", "#7a5236", ao=0.0)
    pelv = C.join([pel, belt], "pelvis")
    C.finish(pelv)
    P.add("pelvis", pelv, (0, 0, hip_z), None)
    # ---------------- legs ----------------
    for side, sx in (("l", 1), ("r", -1)):
        x = sx * 0.075
        th = _capsule("th", (x, 0, hip_z), (x, 0, knee_z + 0.03), 0.06, 0.05)
        C.gouache(th, TERRA[0], TERRA[1], ao=0.0, seed=8, noise=0.06)
        kb = _ball("knee", (x, 0, knee_z), 0.045)
        C.gouache(kb, JOINT[0], JOINT[1], ao=0.0, noise=0.03)
        thigh = C.join([th, kb], "thigh")
        C.finish(thigh)
        P.add("thigh_" + side, thigh, (x, 0, hip_z), "pelvis")
        sh = _capsule("sh", (x, 0, knee_z - 0.02), (x, 0, ankle_z + 0.05), 0.05, 0.055)
        co = C.get_co(sh)
        C.gouache(sh, TERRA[0], TERRA[1], ao=0.0, seed=9, noise=0.06)
        # rolled cuff
        cuff = C.cylinder("cuff", r=0.06, h=0.035, loc=(x, 0, ankle_z + 0.075), verts=16, bevel=0.012)
        C.gouache(cuff, "#b45a36", "#e3906a", ao=0.0)
        shin = C.join([sh, cuff], "shin")
        C.finish(shin)
        P.add("shin_" + side, shin, (x, 0, knee_z), "thigh_" + side)
        boot = C.blobs("boot", [dict(t="ELLIPSOID", co=(x, -0.03, 0.045), r=0.06, s=(0.065, 0.11, 0.05)),
                                dict(t="ELLIPSOID", co=(x, 0.0, 0.1), r=0.06, s=(0.06, 0.06, 0.07)),
                                dict(t="ELLIPSOID", co=(x, -0.09, 0.05), r=0.05, s=(0.06, 0.05, 0.045))], res=0.006)
        co = C.get_co(boot)
        co[:, 2] = np.maximum(co[:, 2], 0.0)
        C.set_co(boot, co)
        C.gouache(boot, BOOT[0], BOOT[1], ao=0.0, noise=0.08, seed=10, top_light=0.3)
        bco = C.get_co(boot)
        C.tint_where(boot, bco[:, 2] < 0.022, "#2a1a14", 0.8)     # sole
        C.tint_where(boot, np.abs(bco[:, 2] - 0.135) < 0.01, "#a06a42", 0.6)
        C.finish(boot)
        P.add("boot_" + side, boot, (x, 0, ankle_z), "shin_" + side)
    # ---------------- arms ----------------
    for side, sx in (("l", 1), ("r", -1)):
        sx0 = sx * 0.2
        ua = _capsule("ua", (sx0, 0, sh_z - 0.02), (sx0 + sx * 0.02, 0, sh_z - 0.18), 0.04, 0.036)
        C.gouache(ua, INDIGO[0], INDIGO[1], ao=0.0, seed=11, noise=0.06)
        sb = _ball("shb", (sx0, 0, sh_z - 0.02), 0.045)
        C.gouache(sb, JOINT[0], JOINT[1], ao=0.0, noise=0.03)
        eb = _ball("elb", (sx0 + sx * 0.02, 0, sh_z - 0.19), 0.033)
        C.gouache(eb, JOINT[0], JOINT[1], ao=0.0, noise=0.03)
        upper = C.join([ua, sb, eb], "upperarm")
        C.finish(upper)
        P.add("upperarm_" + side, upper, (sx0, 0, sh_z - 0.02), "torso")
        fa = _capsule("fa", (sx0 + sx * 0.02, 0, sh_z - 0.2), (sx0 + sx * 0.025, 0, sh_z - 0.32), 0.033, 0.03)
        C.gouache(fa, SKIN[0], SKIN[1], ao=0.0, seed=12, noise=0.04)
        cuff = C.cylinder("acuff", r=0.04, h=0.04, loc=(sx0 + sx * 0.02, 0, sh_z - 0.24), verts=14, bevel=0.012)
        C.gouache(cuff, INDIGO[0], INDIGO[1], ao=0.0)
        hand = C.blobs("hand", [dict(t="ELLIPSOID", co=(sx0 + sx * 0.025, 0, sh_z - 0.355), r=0.035, s=(0.03, 0.04, 0.045)),
                                dict(co=(sx0 + sx * 0.012, -0.03, sh_z - 0.34), r=0.016)], res=0.005)
        C.gouache(hand, SKIN[0], SKIN[1], ao=0.0, noise=0.0)
        fore = C.join([fa, cuff, hand], "forearm")
        C.finish(fore)
        P.add("forearm_" + side, fore, (sx0 + sx * 0.02, 0, sh_z - 0.19), "upperarm_" + side)
    # ---------------- pack: wooden frame, bedroll, copper kettle ----------------
    pk = []
    for sx in (-1, 1):
        pk.append(C.rounded_box("rail", (0.035, 0.035, 0.62), bevel=0.012, loc=(sx * 0.13, 0.2, 0.68)))
    for z in (0.46, 0.66, 0.86):
        pk.append(C.rounded_box("bar", (0.3, 0.03, 0.03), bevel=0.01, loc=(0, 0.21, z)))
    frame = C.join(pk, "frame")
    C.gouache(frame, "#6a4630", "#c18e5a", ao=0.0, noise=0.1, seed=13, top_light=0.2)
    C.set_mask(frame, "woodv", 1.0)
    roll = C.cylinder("roll", r=0.075, h=0.42, loc=(-0.21, 0.24, 1.0), rot=(0, math.pi / 2, 0), verts=24, bevel=0.03)
    co = C.get_co(roll)
    C.gouache(roll, "#b9a98e", CREAM, ao=0.0, noise=0.06, seed=14, top_light=0.25)
    C.tint_where(roll, (np.sin(co[:, 0] * 42) > 0.55), "#b8402e", 0.8)
    straps = [C.cylinder("st", r=0.08, h=0.025, loc=(sx, 0.24, 1.0), rot=(0, math.pi / 2, 0), verts=20, bevel=0.006) for sx in (-0.1, 0.1)]
    for s in straps:
        C.flat(s, "#4a2f22", 0.05)
    kettle = PR.lathe("kettle", [(0.0, 0.0), (0.05, 0.0), (0.075, 0.03), (0.08, 0.07), (0.06, 0.105), (0.03, 0.12), (0.035, 0.135), (0.0, 0.14)], 18)
    C.subsurf(kettle, 1)
    spout = C.tube("spout", [(0.06, 0, 0.04), (0.1, 0, 0.08), (0.12, 0, 0.11)], [0.016, 0.012, 0.01], verts=8)
    handle = C.tube("handle", [(-0.05, 0, 0.11), (0, 0, 0.17), (0.05, 0, 0.11)], 0.008, verts=6)
    k = C.join([kettle, spout, handle], "kettle")
    C.gouache(k, COPPER[0], COPPER[1], ao=0.0, noise=0.08, seed=15, top_light=0.5)
    C.place(k, (0.2, 0.25, 0.5), (0, 0, math.radians(90)))
    pack = C.join([frame, roll] + straps + [k], "pack")
    C.finish(pack)
    P.add("pack", pack, (0, 0.18, 0.8), "torso")
    # ---------------- astrolabe at the right hip ----------------
    ac = np.array([-0.17, -0.06, 0.53])
    disc = C.cylinder("disc", r=0.07, h=0.018, loc=(0, 0, 0), verts=32, bevel=0.006)
    ring = C.cylinder("aring", r=0.018, h=0.01, loc=(0, 0, 0), verts=12, bevel=0.003)
    C.place(ring, (0, 0, 0.0), (math.pi / 2, 0, 0))
    C.place(ring, (0, 0.0, 0.082))
    d = C.join([disc, ring], "astro")
    C.gouache(d, BRASS[0], BRASS[1], ao=0.0, noise=0.05, seed=16, top_light=0.4)
    co = C.get_co(d)
    rr = np.linalg.norm(co[:, :2], axis=1)
    ang = np.arctan2(co[:, 1], co[:, 0])
    marks = ((np.abs(rr - 0.055) < 0.005) | ((np.sin(ang * 12) > 0.93) & (rr > 0.05)) | (np.abs(rr - 0.025) < 0.004)) & (co[:, 2] > 0.005)
    C.tint_where(d, marks, "#5a3c12", 0.7)
    C.place(d, tuple(ac), (math.pi / 2, 0, math.radians(-10)))
    C.finish(d)
    P.add("astrolabe", d, tuple(ac + np.array([0, 0, 0.07])), "pelvis")
    P.link_hierarchy()
    return P


def pose_lale_walk(P):
    """Mid-stride: left leg forward, right leg back, arms counter-swinging, slight forward lean."""
    P.pose({
        "pelvis": (0, 0, 4),
        "torso": (-5, 0, -4),
        "head": (4, 0, 6),
        "hat": (-3, 0, 0),
        "braid": (14, 0, -6),
        "thigh_l": (-28, 0, 0), "shin_l": (8, 0, 0), "boot_l": (14, 0, 0),
        "thigh_r": (22, 0, 0), "shin_r": (38, 0, 0), "boot_r": (-12, 0, 0),
        "upperarm_l": (22, 0, -8), "forearm_l": (-12, 0, 0),
        "upperarm_r": (-28, 0, 8), "forearm_r": (-32, 0, 0),
        "pack": (3, 0, 0),
        "astrolabe": (-10, 0, 0),
    })
    # keep feet on the ground: pelvis dips a touch in mid stride
    pel = P.parts["pelvis"]
    pel.location.z -= 0.025


# --------------------------------------------------------------------------------------------
# Lokum the tortoise
# --------------------------------------------------------------------------------------------

def build_lokum():
    P = Puppet("lokum")
    L = 0.38
    # shell: dome + marginal rim, scute relief + honey/olive scute painting
    shell = C.blobs("shell", [dict(t="ELLIPSOID", co=(0, 0, 0.1), r=0.14, s=(0.17, 0.135, 0.13)),
                              dict(t="ELLIPSOID", co=(0, 0, 0.075), r=0.15, s=(0.185, 0.15, 0.045))], res=0.006)
    co = C.get_co(shell)
    co[:, 2] = np.maximum(co[:, 2], 0.055)
    C.set_co(shell, co)
    C.smooth(shell, 2, 0.4)
    co = C.get_co(shell)
    n = C.get_normals(shell)
    # scute centres: 5 vertebrals, 4 costals each side, marginals around the rim
    sc = [(x, 0, 0.0) for x in (-0.12, -0.06, 0.0, 0.06, 0.12)]
    sc += [(x, s * 0.085, 0.0) for s in (-1, 1) for x in (-0.09, -0.03, 0.03, 0.09)]
    sc += [(0.175 * math.cos(a), 0.14 * math.sin(a), 0.0) for a in np.linspace(0, 2 * math.pi, 23)[:-1]]
    sc = np.array(sc)
    dxy = np.linalg.norm(co[:, None, :2] - sc[None, :, :2], axis=2)
    srt = np.sort(dxy, axis=1)
    edge = srt[:, 1] - srt[:, 0]
    groove = np.clip(1 - edge / 0.012, 0, 1)
    co = co - n * (0.006 * groove)[:, None]
    # each scute slightly domed (growth rings)
    co = co + n * (0.006 * np.clip(1 - srt[:, 0] / 0.04, 0, 1))[:, None] * (co[:, 2] > 0.08)[:, None]
    C.set_co(shell, co)
    C.gouache(shell, "#6b6a2e", "#e0a64a", z_range=(0.05, 0.23), noise=0.1, noise_scale=8.0, hue=0.04,
              ao=0.45, ao_rays=6, ao_dist=0.05, seed=20, top_light=0.25)
    near = dxy.argmin(1)
    centre_d = srt[:, 0] / 0.05
    col = C.get_paint(shell)
    honey = C.hexc("#e7b04e")
    olive = C.hexc("#6d7031")
    cen = np.clip(1 - centre_d, 0, 1)[:, None]
    col = col * (1 - 0.5 * cen) + honey[None] * 0.5 * cen
    rings = (np.sin(srt[:, 0] * 260) > 0.6)
    col[rings] *= 0.9
    col = col * (1 - 0.6 * groove[:, None]) + olive[None] * 0.25 * groove[:, None]
    rim = co[:, 2] < 0.085
    col[rim] = col[rim] * 0.85 + C.hexc("#7b6a32") * 0.15
    C.set_paint(shell, col)
    # plastron (belly) peeking
    pl = C.blobs("plastron", [dict(t="ELLIPSOID", co=(0, 0, 0.06), r=0.12, s=(0.16, 0.12, 0.025))], res=0.006)
    C.gouache(pl, "#b49a5a", "#e6cf8c", ao=0.0, noise=0.05)
    # strap (leather belt) across the shell + buckle, lantern on top, bell at front
    strap_pts = [(0.03, 0.145 * math.cos(a), 0.06 + 0.17 * math.sin(a)) for a in np.linspace(0.05, math.pi - 0.05, 14)]
    strap = C.tube("strap", strap_pts, 0.012, verts=6)
    co = C.get_co(strap)
    co[:, 0] = 0.03 + (co[:, 0] - 0.03) * 2.0
    C.set_co(strap, co)
    C.gouache(strap, "#4a2c1e", "#8a5a3a", ao=0.0, noise=0.05)
    buckle = C.rounded_box("buckle", (0.03, 0.012, 0.028), bevel=0.004, loc=(0.03, -0.135, 0.13), rot=(0.6, 0, 0))
    C.gouache(buckle, BRASS[0], BRASS[1], ao=0.0)
    body = C.join([shell, pl, strap, buckle], "shell")
    C.finish(body)
    P.add("shell", body, (0, 0, 0.1), None)
    # lantern on top
    lz = 0.215
    lp = []
    lp.append(C.rounded_box("lb", (0.07, 0.07, 0.014), bevel=0.005, loc=(0.03, 0, lz)))
    for dx in (-0.028, 0.028):
        for dy in (-0.028, 0.028):
            lp.append(C.cylinder("lpost", r=0.0045, h=0.07, loc=(0.03 + dx, dy, lz), verts=6, bevel=0, sub=0))
    roof = C.blobs("lr", [dict(t="ELLIPSOID", co=(0.03, 0, lz + 0.078), r=0.04, s=(0.045, 0.045, 0.02)),
                          dict(co=(0.03, 0, lz + 0.098), r=0.014)], res=0.004)
    lp.append(roof)
    hook = C.tube("lring", [(0.03 + 0.012 * math.cos(a), 0, lz + 0.116 + 0.012 * math.sin(a)) for a in np.linspace(0, 6.28, 10)], 0.003, verts=5, cap=False)
    lp.append(hook)
    lant = C.join(lp, "lantern")
    C.gouache(lant, BRASS[0], BRASS[1], ao=0.0, noise=0.05, top_light=0.4)
    bell = PR.lathe("bell", [(0.0, 0.0), (0.022, 0.0), (0.02, 0.008), (0.015, 0.025), (0.008, 0.032), (0.0, 0.034)], 14)
    C.subsurf(bell, 1)
    C.gouache(bell, BRASS[0], "#ffd877", ao=0.0, noise=0.0, top_light=0.5)
    C.place(bell, (0.03, -0.155, 0.07))
    clap = C.sphere("clap", 0.007, loc=(0.03, -0.155, 0.068))
    C.flat(clap, "#5a3c12", 0)
    lantern = C.join([lant, bell, clap], "lantern")
    C.finish(lantern)
    P.add("lantern", lantern, (0.03, 0, lz), "shell")
    glass = C.rounded_box("lglass", (0.05, 0.05, 0.06), bevel=0.008, loc=(0.03, 0, lz + 0.038), smooth_sub=1)
    candle = C.cylinder("candle", r=0.012, h=0.035, loc=(0.03, 0, lz + 0.008), verts=10, bevel=0.003)
    flame = C.sphere("flame", 0.008, loc=(0.03, 0, lz + 0.052), scale=(1, 1, 1.8), seg=10, rings=6)
    fire = C.join([glass, flame], "fire")
    C.finish(fire, C.mat_emit("emit_fire", "#ffb24a", 10.0, base="#ffe2a8"))
    C.flat(candle, "#f6ead2", 0.02)
    C.finish(candle)
    P.add("candle", candle, (0.03, 0, lz), "lantern")
    P.add("flame", fire, (0.03, 0, lz + 0.04), "lantern")
    # head + wrinkly neck (crane slightly up toward Lale)
    neck_pts = [(0.13, 0, 0.08), (0.18, 0, 0.1), (0.22, 0, 0.13), (0.245, 0, 0.155)]
    neck = C.tube("lneck", neck_pts, [0.038, 0.034, 0.03, 0.028], verts=12)
    C.subsurf(neck, 1)
    co = C.get_co(neck)
    nrm = C.get_normals(neck)
    wr = np.sin(co[:, 0] * 160) * 0.004
    C.set_co(neck, co + nrm * wr[:, None])
    hc = np.array([0.28, 0, 0.175])
    head = C.blobs("lhead", [dict(t="ELLIPSOID", co=tuple(hc), r=0.045, s=(0.058, 0.044, 0.042)),
                             dict(t="ELLIPSOID", co=tuple(hc + np.array([0.035, 0, -0.008])), r=0.03, s=(0.034, 0.032, 0.028))], res=0.004)
    skin = C.join([neck, head], "lskin")
    C.gouache(skin, "#6f7440", "#bdb56c", noise=0.08, noise_scale=10, ao=0.4, ao_rays=6, ao_dist=0.03, seed=21, top_light=0.3)
    sco = C.get_co(skin)
    spots = C.fbm(sco * 40, 2, seed=3) > 0.3
    C.tint_where(skin, spots, "#55592f", 0.35)
    feats = []
    for sy in (-1, 1):
        ec = hc + np.array([0.022, sy * 0.036, 0.012])
        e = C.sphere("leye", 0.016, loc=tuple(ec), scale=(0.8, 0.7, 1.0), seg=14, rings=8)
        C.flat(e, "#1a120e", 0)
        hl = C.sphere("lhl", 0.005, loc=tuple(ec + np.array([0.006, sy * 0.008, 0.007])), seg=6, rings=4)
        C.flat(hl, "#fff6ea", 0)
        lid = C.sphere("lid", 0.019, loc=tuple(ec + np.array([-0.002, sy * 0.001, 0.008])), scale=(0.85, 0.75, 0.55), seg=14, rings=8)
        C.gouache(lid, "#7c7f45", "#a9a565", ao=0.0, noise=0.0)
        feats += [e, hl, lid]
    smile = C.tube("lsmile", [tuple(hc + np.array([0.05 + 0.005 * abs(t), t * 0.03, -0.022 + 0.3 * t * t * 0.1])) for t in np.linspace(-1, 1, 7)], 0.0025, verts=5)
    C.flat(smile, "#3a2a1a", 0)
    for sy in (-1, 1):
        ck = C.sphere("cheek", 0.008, loc=tuple(hc + np.array([0.045, sy * 0.03, -0.012])), seg=8, rings=5)
        C.flat(ck, "#d48a6a", 0)
        feats.append(ck)
    headob = C.join([skin, smile] + feats, "head")
    C.finish(headob)
    P.add("head", headob, (0.13, 0, 0.08), "shell")
    # legs: stubby, scaly, with toe nubs
    for name, (x, y) in {"leg_fl": (0.1, -0.085), "leg_fr": (0.1, 0.085), "leg_bl": (-0.1, -0.085), "leg_br": (-0.1, 0.085)}.items():
        leg = C.blobs("leg", [dict(t="ELLIPSOID", co=(x, y, 0.045), r=0.03, s=(0.034, 0.03, 0.05)),
                              dict(t="ELLIPSOID", co=(x + 0.01, y * 1.05, 0.012), r=0.03, s=(0.04, 0.034, 0.016))], res=0.004)
        co = C.get_co(leg)
        co[:, 2] = np.maximum(co[:, 2], 0.0)
        C.set_co(leg, co)
        toes = [C.sphere("toe", 0.008, loc=(x + 0.04, y + dy, 0.008), seg=8, rings=5) for dy in (-0.014, 0, 0.014)]
        lg = C.join([leg] + toes, name)
        C.gouache(lg, "#5f6436", "#a9a462", noise=0.1, noise_scale=12, ao=0.0, seed=22, top_light=0.3)
        C.finish(lg)
        P.add(name, lg, (x, y, 0.07), "shell")
    tail = C.blobs("tail", [dict(t="ELLIPSOID", co=(-0.185, 0, 0.05), r=0.015, s=(0.03, 0.014, 0.012), rot=(0, 0.4, 0))], res=0.004)
    C.gouache(tail, "#5f6436", "#a9a462", ao=0.0)
    C.finish(tail)
    P.add("tail", tail, (-0.17, 0, 0.06), "shell")
    P.link_hierarchy()
    return P


def pose_lokum_walk(P):
    P.pose({"head": (0, -16, 6), "leg_fl": (0, 0, 18), "leg_br": (0, 0, 14), "leg_fr": (0, 0, -12), "leg_bl": (0, 0, -10),
            "lantern": (0, 0, 0)})
