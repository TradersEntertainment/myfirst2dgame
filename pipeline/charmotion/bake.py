"""Bake key poses + timing into the core's clip format (DATA_FORMATS 4.2).

    cd pipeline && /opt/sunturn/venv/bin/python -m charmotion.bake [--spec lale_draft] [--only run]

Inputs: specs/<id>_clips.json (clips: frames, keys with times and curves, gait parameters) and pose
files poses/<name>.json (format "charmotion-pose/1"). Every frame is SOLVED, not just interpolated:
the pose parameters (FK angles, IK targets, pole angles) are interpolated between keys, then the
legs, arms and pole are solved by two-bone IK in model space, stance feet are planted on the ground
(they move backward at exactly the clip's root_speed, so the core's walk sync leaves no sliding), and
the resulting local rotations are written as tracks. Spring-chain joints (braid, coat, bag, ...) are
never keyed: the core moves them.
"""
import argparse
import copy
import json
import math
import os
import sys

import numpy as np

from . import common
from . import qmath as Q
from .skeleton import Skeleton, aim_rotation, two_bone_ik

FINGERS = ("index", "middle", "ring", "pinky")
REACH = {}  # clip -> worst distance (m) between an IK foot target and the solved ankle


# ------------------------------------------------------------------------------------- poses
def load_pose(name, cache={}):
    if name in cache:
        return copy.deepcopy(cache[name])
    with open(os.path.join(common.PKG, "poses", name + ".json"), encoding="utf-8") as f:
        p = json.load(f)
    base = p.get("base")
    if base:
        b = load_pose(base)
        p = merge(b, p)
    cache[name] = p
    return copy.deepcopy(p)


def merge(a, b):
    out = copy.deepcopy(a)
    for k, v in b.items():
        if k in ("format", "name", "base", "about"):
            continue
        if isinstance(v, dict) and isinstance(out.get(k), dict):
            out[k] = merge(out[k], v)
        else:
            out[k] = copy.deepcopy(v)
    return out


def swap_lr(name):
    for a, b in (("_fl_", "_fr_"), ("_bl_", "_br_"), ("strand_l_", "strand_r_")):
        if a in name:
            return name.replace(a, b)
        if b in name:
            return name.replace(b, a)
    if name.endswith("_l"):
        return name[:-2] + "_r"
    if name.endswith("_r"):
        return name[:-2] + "_l"
    return name


def flatten(pose, mirror=False):
    """Pose dict -> {param: np.array}. Mirror swaps sides (x -> -x, ry -> -ry, rz -> -rz)."""
    out = {}

    def eul(v):
        v = np.array(v, float)
        return np.array([v[0], -v[1], -v[2]]) if mirror else v

    def pos(v):
        v = np.array(v, float)
        return np.array([-v[0], v[1], v[2]]) if mirror else v

    side = (lambda s: {"l": "r", "r": "l"}[s]) if mirror else (lambda s: s)
    pel = pose.get("pelvis", {})
    if "pos" in pel:
        out["pelvis.pos"] = pos(pel["pos"])
    if "rot" in pel:
        out["pelvis.rot"] = eul(pel["rot"])
    for j, v in pose.get("fk", {}).items():
        out["fk." + (swap_lr(j) if mirror else j)] = eul(v)
    for s, leg in pose.get("legs", {}).items():
        s2 = side(s)
        for k, v in leg.items():
            if k in ("ankle",):
                out["leg.%s.%s" % (s2, k)] = pos(v)
            else:
                out["leg.%s.%s" % (s2, k)] = np.array(v if isinstance(v, list) else [v], float)
    for s, arm in pose.get("arms", {}).items():
        s2 = side(s)
        for k, v in arm.items():
            if k in ("wrist", "elbow"):
                out["arm.%s.%s" % (s2, k)] = pos(v)
            elif k in ("upperarm", "lowerarm", "hand", "clavicle"):
                out["arm.%s.%s" % (s2, k)] = eul(v)
            else:
                out["arm.%s.%s" % (s2, k)] = np.array(v if isinstance(v, list) else [v], float)
    for s, h in pose.get("hands", {}).items():
        out["hand.%s.fist" % side(s)] = np.array([h.get("fist", 0.0)])
    pl = pose.get("pole", {})
    for k, v in pl.items():
        if k in ("grip", "butt"):
            out["pole." + k] = pos(v)
        else:
            out["pole." + k] = np.array(v if isinstance(v, list) else [v], float)
    for k in ("head_level",):
        if k in pose:
            out[k] = np.array([pose[k]], float)
    return out


# ------------------------------------------------------------------------------------- curves
def ease(t, kind):
    t = min(1.0, max(0.0, t))
    if kind == "linear":
        return t
    if kind == "hold":
        return 0.0
    if kind == "ease_in":
        return t * t
    if kind == "ease_out":
        return 1 - (1 - t) * (1 - t)
    if kind == "snap":  # fast start, long settle
        return 1 - (1 - t) ** 3
    return t * t * (3 - 2 * t)  # ease


def interp_keys(keys, t, duration, loop):
    """keys: list of (time, params, curve). Returns params at t. 'spline' = Catmull-Rom (loop aware)."""
    times = [k[0] for k in keys]
    n = len(keys)
    if loop:
        t = t % duration
    if not loop and t <= times[0]:
        return keys[0][1]
    if not loop and t >= times[-1]:
        return keys[-1][1]
    # find segment i -> i+1
    i = n - 1
    for k in range(n):
        if times[k] <= t:
            i = k
    if loop:
        j = (i + 1) % n
        t0 = times[i]
        t1 = times[j] if j > i else times[j] + duration
        if t < t0:
            t += duration
    else:
        j = i + 1
        t0, t1 = times[i], times[j]
    u = (t - t0) / max(t1 - t0, 1e-9)
    curve = keys[i][2]
    a, b = keys[i][1], keys[j][1]
    names = set(a) | set(b)
    out = {}
    if curve == "spline":
        h = (i - 1) % n if loop else max(i - 1, 0)
        k2 = (j + 1) % n if loop else min(j + 1, n - 1)
        p0, p3 = keys[h][1], keys[k2][1]
        for nm in names:
            v1 = a.get(nm, b.get(nm))
            v2 = b.get(nm, v1)
            v0 = p0.get(nm, v1)
            v3 = p3.get(nm, v2)
            out[nm] = 0.5 * ((2 * v1) + (-v0 + v2) * u + (2 * v0 - 5 * v1 + 4 * v2 - v3) * u * u + (-v0 + 3 * v1 - 3 * v2 + v3) * u ** 3)
        return out
    w = ease(u, curve)
    for nm in names:
        v1 = a.get(nm, b.get(nm))
        v2 = b.get(nm, v1)
        out[nm] = v1 + (v2 - v1) * w
    return out


def hermite(p0, p1, m0, m1, u):
    h00 = 2 * u ** 3 - 3 * u ** 2 + 1
    h10 = u ** 3 - 2 * u ** 2 + u
    h01 = -2 * u ** 3 + 3 * u ** 2
    h11 = u ** 3 - u ** 2
    return h00 * p0 + h10 * m0 + h01 * p1 + h11 * m1


# ------------------------------------------------------------------------------------- solver
class Solver:
    def __init__(self, sk):
        self.sk = sk
        I = sk.i
        R = sk.rest_model_pos
        self.R = R
        self.leg = {}
        for s in ("l", "r"):
            hip, knee, ank, ball = R[I("thigh_" + s)], R[I("calf_" + s)], R[I("foot_" + s)], R[I("ball_" + s)]
            self.leg[s] = dict(hip=hip, knee=knee, ank=ank, ball=ball,
                               l1=np.linalg.norm(knee - hip), l2=np.linalg.norm(ank - knee),
                               heel=np.array([ank[0], 0.0, ank[2] + 0.045]))
        self.arm = {}
        for s in ("l", "r"):
            sh, el, wr = R[I("upperarm_" + s)], R[I("lowerarm_" + s)], R[I("hand_" + s)]
            mid = R[I("middle_01_" + s)]
            idx, pnk = R[I("index_01_" + s)], R[I("pinky_01_" + s)]
            finger = (mid - wr) / np.linalg.norm(mid - wr)
            across = idx - pnk
            across -= finger * np.dot(across, finger)
            across /= np.linalg.norm(across)
            palm = np.cross(finger, across)
            if palm[1] > 0:
                palm = -palm
            self.arm[s] = dict(sh=sh, el=el, wr=wr, l1=np.linalg.norm(el - sh), l2=np.linalg.norm(wr - el),
                               finger=finger, across=across, palm=palm,
                               palm_off=0.5 * (mid - wr) + palm * 0.012)
        self.pole_len = None

    def solve(self, P, foot_override=None, pole_len=1.8):
        """P: param dict. Returns (local_rot list, local_pos array)."""
        sk = self.sk
        I = sk.i
        n = sk.n
        rot = [Q.qid() for _ in range(n)]
        pos = sk.rest_pos.copy()
        g = lambda k, d: P.get(k, d)
        if "pelvis.pos" in P:
            pos[I("pelvis")] = sk.rest_pos[I("pelvis")] + P["pelvis.pos"]
        if "pelvis.rot" in P:
            rot[I("pelvis")] = Q.qeuler(*P["pelvis.rot"])
        for k, v in P.items():
            if k.startswith("fk."):
                rot[I(k[3:])] = Q.qeuler(*v)
        for s in ("l", "r"):
            if "arm.%s.clavicle" % s in P:
                rot[I("clavicle_" + s)] = Q.qeuler(*P["arm.%s.clavicle" % s])
        mp, mr = sk.fk(rot, pos)
        # ---- head levelling (keeps the eyes level through the body's bob and lean)
        if "head_level" in P and P["head_level"][0] > 0:
            hl = float(P["head_level"][0])
            h = I("head")
            pitch = P.get("fk.head", np.zeros(3))
            yaw_q = Q.qyaw(0.0)
            want = Q.qmul(yaw_q, Q.qeuler(*pitch))
            cur = mr[h]
            new = Q.qslerp(cur, want, hl)
            rot[h] = Q.qmul(Q.qconj(mr[sk.parent[h]]), new)
            mp, mr = sk.fk(rot, pos)
        # ---- legs
        pel_yaw = mr[I("pelvis")]
        for s in ("l", "r"):
            L = self.leg[s]
            ank = P.get("leg.%s.ankle" % s)
            pitch = float(P.get("leg.%s.pitch" % s, [0.0])[0])
            twist = float(P.get("leg.%s.knee" % s, [0.0])[0])
            toe_o = None
            if foot_override and s in foot_override:
                ank, pitch, toe_o = foot_override[s]
            if ank is None:
                continue
            hip = mp[I("thigh_" + s)]
            fwd = Q.qrot(Q.qaxis((0, 1, 0), twist * (1 if s == "l" else -1)), np.array([0, 0, -1.0]))
            knee, end = two_bone_ik(hip, None, None, np.asarray(ank, float), fwd, L["l1"], L["l2"])
            rest_dir1 = L["knee"] - L["hip"]
            rest_dir2 = L["ank"] - L["knee"]
            side_rest = np.cross(rest_dir1 / np.linalg.norm(rest_dir1), np.array([0, 0, -1.0]))
            d1 = knee - hip
            d2 = end - knee
            side = np.cross(d1 / np.linalg.norm(d1), fwd)
            if np.linalg.norm(side) < 1e-4:
                side = np.array([1.0, 0, 0])
            thigh_w = aim_rotation(rest_dir1, side_rest, d1, side)
            calf_w = aim_rotation(rest_dir2, side_rest, d2, side)
            foot_w = Q.qmul(Q.qaxis((0, 1, 0), twist * 0.5 * (1 if s == "l" else -1)), Q.qaxis((1, 0, 0), -pitch))
            parent_w = mr[sk.parent[I("thigh_" + s)]]
            rot[I("thigh_" + s)] = Q.qmul(Q.qconj(parent_w), thigh_w)
            rot[I("calf_" + s)] = Q.qmul(Q.qconj(thigh_w), calf_w)
            rot[I("foot_" + s)] = Q.qmul(Q.qconj(calf_w), foot_w)
            toe = float(P.get("leg.%s.toe" % s, [0.0])[0]) if toe_o is None else toe_o
            if toe:
                rot[I("ball_" + s)] = Q.qaxis((1, 0, 0), toe)
        mp, mr = sk.fk(rot, pos)
        # ---- pole (computed before the arms: the hands go where the pole is)
        pole = None
        if "pole.angle" in P:
            ang = float(P["pole.angle"][0])
            lat = float(P.get("pole.side", [0.0])[0])
            # angle in the sagittal plane from forward (-Z) through up (+Y) to back (+Z)
            a = math.radians(ang)
            d = np.array([0.0, math.sin(a), -math.cos(a)])
            d = Q.qrot(Q.qaxis((0, 0, 1), -lat), d)
            d /= np.linalg.norm(d)
            slide = float(P.get("pole.slide", [1.0])[0])
            if "pole.butt" in P:
                butt = np.asarray(P["pole.butt"], float)
                grip = butt + d * slide
            else:
                grip = np.asarray(P.get("pole.grip"), float)
                butt = grip - d * slide
            pole = dict(dir=d, butt=butt, grip=grip, roll=float(P.get("pole.roll", [0.0])[0]))
        # ---- arms
        for s in ("l", "r"):
            A = self.arm[s]
            wrist = P.get("arm.%s.wrist" % s)
            on_pole = P.get("arm.%s.on_pole" % s)
            hand_target_rot = None
            if s == "r" and pole is not None and "arm.r.fk" not in P:
                grip = pole["grip"]
                hand_target_rot = "pole"
            elif on_pole is not None and pole is not None:
                grip = pole["butt"] + pole["dir"] * float(on_pole[0])
                hand_target_rot = "pole"
            if hand_target_rot is None and wrist is None:
                # FK arm
                for part in ("upperarm", "lowerarm", "hand"):
                    k = "arm.%s.%s" % (s, part)
                    if k in P:
                        rot[I("%s_%s" % (part, s))] = Q.qeuler(*P[k])
                continue
            sh = mp[I("upperarm_" + s)]
            elbow_dir = np.asarray(P.get("arm.%s.elbow" % s, [0.25 if s == "l" else -0.25, -0.3, 1.0]), float)
            elbow_dir = Q.qrot(mr[I("spine_05")], elbow_dir)
            flip = float(P.get("arm.%s.flip" % s, [1.0])[0])
            hand_w = None
            for it in range(3):
                if hand_target_rot == "pole":
                    # wrist so that the palm centre is on the shaft; knuckle line along the pole
                    fdir = (grip - sh)
                    if hand_w is not None:
                        fdir = Q.qrot(hand_w, A["finger"])
                    fdir = fdir - pole["dir"] * np.dot(fdir, pole["dir"])
                    fdir /= max(np.linalg.norm(fdir), 1e-6)
                    hand_w = aim_rotation(A["finger"], A["across"], fdir, pole["dir"] * flip)
                    wr = grip - Q.qrot(hand_w, A["palm_off"])
                else:
                    wr = np.asarray(wrist, float)
                el, end = two_bone_ik(sh, None, None, wr, elbow_dir, A["l1"], A["l2"])
                rd1 = A["el"] - A["sh"]
                rd2 = A["wr"] - A["el"]
                rside = np.cross(rd1 / np.linalg.norm(rd1), np.array([0, -0.3, 1.0]) / np.linalg.norm([0, -0.3, 1.0]))
                d1 = el - sh
                d2 = end - el
                side = np.cross(d1 / np.linalg.norm(d1), elbow_dir / np.linalg.norm(elbow_dir))
                ua_w = aim_rotation(rd1, rside, d1, side)
                la_w = aim_rotation(rd2, rside, d2, side)
                if hand_target_rot == "pole":
                    pass
                elif hand_w is None:
                    hand_w = la_w
                if hand_target_rot != "pole":
                    hk = "arm.%s.hand" % s
                    hand_w = Q.qmul(la_w, Q.qeuler(*P[hk])) if hk in P else la_w
                    break
            parent_w = mr[I("clavicle_" + s)]
            rot[I("upperarm_" + s)] = Q.qmul(Q.qconj(parent_w), ua_w)
            rot[I("lowerarm_" + s)] = Q.qmul(Q.qconj(ua_w), la_w)
            rot[I("hand_" + s)] = Q.qmul(Q.qconj(la_w), hand_w)
        # ---- fingers
        for s in ("l", "r"):
            fist = float(P.get("hand.%s.fist" % s, [0.0])[0])
            if fist <= 0:
                continue
            A = self.arm[s]
            axis = np.cross(A["finger"], A["palm"])
            for f in FINGERS:
                for k, deg in (("01", 75), ("02", 85), ("03", 55)):
                    rot[I("%s_%s_%s" % (f, k, s))] = Q.qaxis(axis, deg * fist)
            rot[I("thumb_02_" + s)] = Q.qaxis(axis, 25 * fist)
            rot[I("thumb_03_" + s)] = Q.qaxis(axis, 35 * fist)
        mp, mr = sk.fk(rot, pos)
        # ---- pole joint (child of hand_r): local pos/rot so that its origin is the butt
        if pole is not None and "pole" in sk.index:
            hj = I("hand_r")
            pj = I("pole")
            rest_side = np.array([1.0, 0, 0])
            side = np.cross(pole["dir"], np.array([0, 0, -1.0]))
            if np.linalg.norm(side) < 1e-3:
                side = np.array([1.0, 0, 0])
            pw = aim_rotation(np.array([0, 1.0, 0]), rest_side, pole["dir"], side)
            if pole["roll"]:
                pw = Q.qmul(Q.qaxis(pole["dir"], pole["roll"]), pw)
            hw = mr[hj]
            rot[pj] = Q.qmul(Q.qconj(hw), pw)
            pos[pj] = Q.qrot(Q.qconj(hw), pole["butt"] - mp[hj])
            mp, mr = sk.fk(rot, pos)
        return rot, pos, mp, mr, pole


# ------------------------------------------------------------------------------------- gait
class Gait:
    """Feet (and optionally the pole's butt) planted on the ground during stance; swing by keys."""

    def __init__(self, solver, g, speed_fn, duration, loop):
        self.s = solver
        self.g = g
        self.speed = speed_fn
        self.T = duration
        self.loop = loop

    def ground_shift(self, t0, t1):
        """Distance the ground moves backward (+Z in model space) from t0 to t1 (t1 may wrap)."""
        if t1 < t0:
            t1 += self.T
        n = max(2, int((t1 - t0) * 480) + 1)
        ts = np.linspace(t0, t1, n)
        v = np.array([self.speed(x % self.T if self.loop else x) for x in ts])
        return float(np.trapezoid(v, ts)) if hasattr(np, "trapezoid") else float(np.trapz(v, ts))

    def foot(self, s, t):
        g = self.g[s]
        L = self.s.leg[s]
        tc, to = g["stance"]
        T = self.T
        x = L["ank"][0] + g.get("x", 0.0)
        contact_z = g["contact_z"]
        cp = g.get("contact_pitch", -12.0)
        op = g.get("off_pitch", 35.0)

        def stance_at(tt):
            if self.loop:
                u = ((tt - tc) % T) / (((to - tc) % T) or T)
            else:
                u = min(1.0, max(0.0, (tt - tc) / max(to - tc, 1e-6)))
            z_shift = self.ground_shift(tc, tt % T if self.loop else tt)
            # pitch profile: heel strike -> flat by flat_in, flat until heel_off, then toe-off
            fi = g.get("flat_in", 0.15)
            ho = g.get("heel_off", 0.55)
            if u < fi:
                pitch = cp * (1 - Q.smooth(u / fi))
            elif u < ho:
                pitch = 0.0
            else:
                pitch = op * ((u - ho) / (1 - ho)) ** 1.5
            A0 = np.array([x, L["ank"][1], contact_z])
            ball0 = A0 + (L["ball"] - L["ank"])
            heel0 = A0 + (L["heel"] - L["ank"])
            shift = np.array([0, 0, z_shift])
            tp = g.get("toe_pivot", 28.0)
            toe = 0.0
            if pitch > tp:
                # past tp the foot rolls over the toe tip; the toes stay flat on the ground
                tip0 = ball0 + np.array([0, -ball0[1], -0.055])
                Rb = Q.qaxis((1, 0, 0), -tp)
                ball_r = tip0 + Q.qrot(Q.qaxis((1, 0, 0), -(pitch - tp)), ball0 - tip0)
                ank = ball_r + Q.qrot(Q.qaxis((1, 0, 0), -pitch), A0 - ball0) + shift
                toe = pitch - tp
            elif pitch >= 0:
                piv = ball0 + shift
                ank = piv + Q.qrot(Q.qaxis((1, 0, 0), -pitch), A0 - ball0)
            else:
                piv = heel0 + shift
                ank = piv + Q.qrot(Q.qaxis((1, 0, 0), -pitch), A0 - heel0)
            return ank, pitch, toe

        in_stance = ((t - tc) % T) <= ((to - tc) % T) if self.loop else (tc <= t <= to)
        if in_stance:
            return stance_at(t)
        if not self.loop:
            return None
        # swing from liftoff (to) to next contact (tc + T)
        a_off, p_off, toe_off = stance_at(to - 1e-6)
        a_on, p_on, _ = stance_at(tc + 1e-6)
        dur = ((tc - to) % T) or T
        u = ((t - to) % T) / dur
        keys = g.get("swing", [[0.0, 0.0, 0.0, p_off], [1.0, 1.0, 0.0, p_on]])
        ks = sorted(keys, key=lambda k: k[0])
        if ks[0][0] > 0:
            ks = [[0.0, 0.0, 0.0, p_off]] + ks
        if ks[-1][0] < 1:
            ks = ks + [[1.0, 1.0, 0.0, p_on]]
        us = [k[0] for k in ks]
        fz = np.interp(u, us, [k[1] for k in ks])
        fy = np.interp(u, us, [k[2] for k in ks])
        fp = np.interp(u, us, [k[3] for k in ks])
        # smooth the piecewise-linear keys with a light Catmull-Rom
        def cr(vals):
            i = max(0, min(len(us) - 2, int(np.searchsorted(us, u) - 1)))
            uu = (u - us[i]) / max(us[i + 1] - us[i], 1e-9)
            v0 = vals[max(i - 1, 0)]
            v1, v2 = vals[i], vals[i + 1]
            v3 = vals[min(i + 2, len(vals) - 1)]
            return 0.5 * ((2 * v1) + (-v0 + v2) * uu + (2 * v0 - 5 * v1 + 4 * v2 - v3) * uu * uu + (-v0 + 3 * v1 - 3 * v2 + v3) * uu ** 3)
        fz = cr([k[1] for k in ks])
        fy = cr([k[2] for k in ks])
        fp = cr([k[3] for k in ks])
        ank = a_off + (a_on - a_off) * fz
        ank[1] = a_off[1] + (a_on[1] - a_off[1]) * fz + fy
        ank[0] = x
        return ank, fp, toe_off * max(0.0, 1.0 - u / 0.25)


# ------------------------------------------------------------------------------------- clip bake
def build_keys(clip, spec_clips):
    keys = []
    for k in clip["keys"]:
        pose = load_pose(k["pose"])
        if "arms" in k:
            arms = load_pose(k["arms"])
            for part in ("arms", "hands", "pole"):
                if part in arms:
                    pose[part] = arms[part]
            for j, v in arms.get("fk", {}).items():
                pose.setdefault("fk", {})[j] = v
        params = flatten(pose, mirror=k.get("mirror", False))
        if k.get("mirror") and "arms" in k:
            # arms are authored for the real side: re-flatten them unmirrored
            arms_p = flatten({p: pose[p] for p in ("arms", "hands", "pole") if p in pose})
            for nm in list(params):
                if nm.startswith(("arm.", "hand.", "pole.")):
                    del params[nm]
            params.update(arms_p)
            # spine twist etc stay mirrored; arm-side FK joints that the arm pose sets win
            arm_fk = load_pose(k["arms"]).get("fk", {})
            for j, v in arm_fk.items():
                params["fk." + j] = np.array(v, float)
        if "cloth" in k:
            cl = load_pose(k["cloth"])
            for j, v in cl.get("fk", {}).items():
                jj = swap_lr(j) if k.get("mirror") else j
                v = np.array(v, float)
                params["fk." + jj] = np.array([v[0], -v[1], -v[2]]) if k.get("mirror") else v
        for nm, v in k.get("set", {}).items():
            params[nm] = np.array(v if isinstance(v, list) else [v], float)
        keys.append((float(k["t"]), params, k.get("curve", clip.get("curve", "spline"))))
    keys.sort(key=lambda x: x[0])
    return keys


def fill_missing(keys, duration, loop):
    """A key that does not set a parameter takes it from the keys that do (linear in time)."""
    names = set()
    for k in keys:
        names |= set(k[1])
    for nm in names:
        have = [(k[0], k[1][nm]) for k in keys if nm in k[1]]
        if len(have) == len(keys):
            continue
        ts = [h[0] for h in have]
        for k in keys:
            if nm in k[1]:
                continue
            t = k[0]
            if len(have) == 1:
                k[1][nm] = have[0][1].copy()
                continue
            # previous and next key having the parameter
            prev = [h for h in have if h[0] <= t]
            nxt = [h for h in have if h[0] > t]
            if loop:
                p = prev[-1] if prev else (have[-1][0] - duration, have[-1][1])
                q = nxt[0] if nxt else (have[0][0] + duration, have[0][1])
            else:
                p = prev[-1] if prev else have[0]
                q = nxt[0] if nxt else have[-1]
            u = 0.0 if q[0] == p[0] else (t - p[0]) / (q[0] - p[0])
            k[1][nm] = p[1] + (q[1] - p[1]) * u
    return keys


def bake_clip(sk, solver, clip, spec_clips, fps):
    frames = int(clip["frames"])
    loop = clip.get("loop", True)
    duration = frames / fps if loop else (frames - 1) / fps
    keys = fill_missing(build_keys(clip, spec_clips), duration, loop)
    speed_profile = clip.get("speed_profile")
    root_speed = float(clip.get("root_speed", 0.0))

    def speed(t):
        if speed_profile:
            ts = [p[0] for p in speed_profile]
            vs = [p[1] for p in speed_profile]
            return float(np.interp(t, ts, vs))
        return root_speed

    gait = None
    if "gait" in clip:
        gait = Gait(solver, clip["gait"], speed, duration, loop)
    poles = []
    out_rot, out_pos, mps = [], [], []
    for f in range(frames):
        t = f / fps
        P = interp_keys(keys, t, duration, loop)
        fo = {}
        if gait is not None:
            for s in ("l", "r"):
                if s in clip["gait"]:
                    res = gait.foot(s, t)
                    if res is not None:
                        fo[s] = res
                    elif not loop:
                        # one-shot: keyed ankle outside the stance, blended into the planted one
                        tc, to = clip["gait"][s]["stance"]
                        edge = tc if t < tc else to
                        dd = abs(t - edge)
                        bw = clip["gait"].get("blend", 0.05)
                        if dd < bw and "leg.%s.ankle" % s in P:
                            w = Q.smooth(1 - dd / bw)
                            a2, p2, t2 = gait.foot(s, edge)
                            ka = np.asarray(P["leg.%s.ankle" % s])
                            kp = float(P.get("leg.%s.pitch" % s, [0.0])[0])
                            fo[s] = (ka + (a2 - ka) * w, kp + (p2 - kp) * w, t2 * w)
        if gait is not None and "pole_butt" in clip["gait"]:
            pb = clip["gait"]["pole_butt"]
            P["pole.butt"] = pole_butt(pb, t, duration, gait)
        rot, pos, mp, mr, pole = solver.solve(P, fo)
        for s_, (ank, _p, _t) in fo.items():
            err = np.linalg.norm(mp[sk.i("foot_" + s_)] - ank)
            REACH[clip["name"]] = max(REACH.get(clip["name"], 0.0), float(err))
        out_rot.append(rot)
        out_pos.append(pos)
        mps.append((mp, mr))
        poles.append(pole)
    return out_rot, out_pos, mps, poles, duration


def pole_butt(pb, t, T, gait):
    """The pole's iron butt as a third foot: planted for [tc, to], carried forward between."""
    tc, to = pb["stance"]
    x = pb["x"]
    z0 = pb["contact_z"]
    inst = ((t - tc) % T) <= ((to - tc) % T)
    if inst:
        return np.array([x, 0.0, z0 + gait.ground_shift(tc, t % T)])
    a = np.array([x, 0.0, z0 + gait.ground_shift(tc, to)])
    b = np.array([x, 0.0, z0])
    dur = ((tc - to) % T) or T
    u = ((t - to) % T) / dur
    p = a + (b - a) * Q.smooth(u)
    p[1] = pb.get("lift", 0.06) * math.sin(math.pi * u)
    return p


def track_list(sk, all_rot, all_pos, clipnames, keyed_cloth=False):
    """Joints that ever differ from rest (rotation) or carry a pos change: tracked in every clip."""
    rot_j, pos_j = set(), set()
    for rots, poss in zip(all_rot, all_pos):
        for fr_rot, fr_pos in zip(rots, poss):
            for j in range(sk.n):
                if sk.names[j] in sk.spring_joints and not keyed_cloth:
                    continue
                if Q.qangle(fr_rot[j], Q.qid()) > 0.01:
                    rot_j.add(j)
                if np.linalg.norm(fr_pos[j] - sk.rest_pos[j]) > 1e-5:
                    pos_j.add(j)
    return sorted(rot_j), sorted(pos_j)


def main(argv=None):
    ap = argparse.ArgumentParser()
    ap.add_argument("--spec", default="lale_draft")
    ap.add_argument("--only", default="")
    ap.add_argument("--tag", default="")
    ap.add_argument("--preview", default="", help="write the solved model-space joints as a pseudo dump (JSON)")
    args = ap.parse_args(argv)
    spec = common.load_spec(args.spec)
    with open(os.path.join(common.PKG, "specs", args.spec + "_clips.json"), encoding="utf-8") as f:
        cs = json.load(f)
    fps = cs["fps"]
    sk = Skeleton(common.rig_path(spec, args.tag))
    solver = Solver(sk)
    names = [c["name"] for c in cs["clips"] if not args.only or c["name"] in args.only.split(",")]
    baked = {}
    for c in cs["clips"]:
        if c["name"] not in names:
            continue
        baked[c["name"]] = bake_clip(sk, solver, c, cs, fps)
        print("[bake]", c["name"], c["frames"], "frames; worst foot reach error %.1f mm" % (1000 * REACH.get(c["name"], 0.0)), flush=True)
    if args.preview:
        prev = {}
        for nm, (rots, poss, mps, poles, dur) in baked.items():
            prev[nm] = {"fps": fps, "frames": [[[*mp[j], *mr[j]] for j in range(sk.n)] for mp, mr in mps]}
        with open(args.preview, "w") as f:
            json.dump({"joints": sk.names, "parents": sk.parent, "clips": prev}, f)
        return
    clips_out = []
    for c in cs["clips"]:
        if c["name"] not in baked:
            continue
        rots, poss, mps, poles, dur = baked[c["name"]]
        rot_j, pos_j = track_list(sk, [rots], [poss], [c["name"]], keyed_cloth=c.get("keyed_cloth", False))
        tracks = []
        for j in sorted(set(rot_j) | set(pos_j)):
            tr = {"joint": sk.names[j]}
            if j in rot_j:
                flat = []
                prev = None
                for fr in rots:
                    qq = Q.qnorm(fr[j])
                    if prev is not None and np.dot(prev, qq) < 0:
                        qq = -qq
                    prev = qq
                    flat += [round(float(x), 5) for x in qq]
                tr["rot"] = flat
            if j in pos_j:
                flat = []
                for fr in poss:
                    flat += [round(float(x), 5) for x in fr[j]]
                tr["pos"] = flat
            tracks.append(tr)
        co = {"name": c["name"], "frames": c["frames"], "loop": c.get("loop", True),
              "root_speed": c.get("root_speed", 0.0), "tracks": tracks, "events": c.get("events", [])}
        clips_out.append(co)
    out = {"format": 1, "id": spec["id"], "rig": spec["id"], "fps": fps, "clips": clips_out}
    path = common.clips_path(spec, args.tag)
    with open(path, "w", encoding="utf-8") as f:
        f.write('{"format": 1, "id": "%s", "rig": "%s", "fps": %s,\n "clips": [\n' % (spec["id"], spec["id"], json.dumps(fps)))
        for i, co in enumerate(clips_out):
            f.write("  " + json.dumps(co, separators=(",", ":")) + (",\n" if i + 1 < len(clips_out) else "\n"))
        f.write(" ]}\n")
    print("[bake] wrote", path, os.path.getsize(path) // 1024, "KiB")


if __name__ == "__main__":
    main(sys.argv[1:])
