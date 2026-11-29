#!/usr/bin/env python3
"""draw_captured.py - step 0 of captured motion (DIRECTOR_NOTES 47): captured human clips (CMU ASF/AMC, see
data/LICENCE_AND_SOURCE.md) turned into the feel lab's sheet JSON, so that native/demo/draw_motion.py draws them
with the same plain shapes, tints, scale and cells as the lab's own figure.

    draw_captured.py --out <sheets.json>
    then: draw_motion.py strips --dump <sheets.json> --out <dir> --prefix cap_

What is done to the captured data (and nothing else):
- forward kinematics of the ASF/AMC skeleton; the clips are 60 frames a second (checked by the jumps' flight
  time against gravity), so one mocap frame is two lab steps (1/120 s) and a cell (1/30 s) is every 2nd frame;
- each segment is turned about the vertical so that she travels along +X (her right side towards the camera,
  as in the lab: a mirror of the capture), scaled so the skeleton stands 1.70 m, and set on the floor (y = 0)
  from the clip's own lowest boot soles; a frame whose boot would sink below the floor is lifted out;
- the feet are NOT cleaned of the capture's small slides;
- braid, scarf end and coat panels are spring chains simulated here; the pole is carried in her right hand,
  along her forearm (its angle follows the forearm on a short spring, at a third of its tilt, never beyond 25 deg off upright).
"""
import argparse
import json
import math
import os
import sys

import numpy as np

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import amc  # noqa: E402

HERE = os.path.dirname(os.path.abspath(__file__))
DATA = os.path.join(HERE, "data")
FPS = 60.0
HEIGHT = 1.70

# strips: (name, [segments]); a segment: (name, clip, first frame, last frame, every n cells, heading, height)
# heading: ("travel", f0, f1) = the root's travel between those frames is +X; ("face", f0, f1) = the pelvis'
# mean facing over those frames is +X.
STRIPS = [
    ("walk, run, stop", [
        ("walk", "143_32", 100, 180, 1, ("travel", 100, 180), 2.45),
        ("run", "143_01", 10, 98, 1, ("travel", 10, 98), 2.45),
        ("run to a sudden stop", "143_02", 46, 150, 1, ("travel", 0, 90), 2.45),
    ]),
    ("a turn, a start from standing", [
        ("walk and turn around", "143_29", 226, 330, 1, ("travel", 150, 235), 2.45),
        ("start from standing", "143_03", 112, 210, 1, ("travel", 140, 230), 2.45),
    ]),
    ("standing jump, forward jump with landing", [
        ("standing jump", "143_06", 226, 302, 1, ("face", 226, 240), 3.85),
        ("forward jump from a short run, and its landing", "143_05", 150, 276, 1, ("travel", 150, 260), 3.85),
    ]),
    ("waiting", [
        ("ten seconds of waiting, every 1/5 s", "141_20", 0, 600, 6, ("face", 0, 600), 2.85),
    ]),
]

# part sizes: the lab figure's own (build/sheets_new.json)
TRUNK = [(0.298, 0.246), (0.242, 0.270), (0.299, 0.341)]
THIGH_W, SHIN_W, BOOT_W, BOOT_L = 0.155, 0.118, 0.084, 0.268
UPPER_W, FORE_W, HAND_W, HAND_L = 0.100, 0.082, 0.074, 0.094
HEAD_D = 0.216


def unit(v):
    n = np.linalg.norm(v)
    return v / n if n > 1e-9 else v * 0.0


def roll_of(d):
    """draw_motion's roll (degrees) whose up axis (-sin r, cos r) points along d (x, y)."""
    return math.degrees(math.atan2(-d[0], d[1]))


def part(shape, tint, base, z, w, h, roll):
    return [shape, tint, round(float(base[0]), 4), round(float(base[1]), 4), round(float(z), 4),
            round(float(w), 4), round(float(h), 4), round(float(roll), 4)]


class Chain:
    """A hanging chain of point masses in the play plane (verlet), pinned at its first node."""

    def __init__(self, n, seg, pull, drag, behind=False):
        self.n, self.seg, self.pull, self.drag, self.behind = n, seg, pull, drag, behind
        self.p = None
        self.q = None

    def step(self, anchor, targets, back, dt):
        if self.p is None:
            self.p = np.array([anchor] + list(targets), float)
            self.q = self.p.copy()
        g = np.array([0.0, -9.8])
        v = (self.p - self.q) * (1.0 - self.drag)
        self.q = self.p.copy()
        self.p = self.p + v + g * dt * dt
        self.p[1:] += (np.array(targets) - self.p[1:]) * self.pull
        self.p[0] = anchor
        for _ in range(6):
            for i in range(self.n):
                a, b = self.p[i], self.p[i + 1]
                d = b - a
                ln = max(np.linalg.norm(d), 1e-9)
                corr = d * (ln - self.seg) / ln
                if i == 0:
                    self.p[i + 1] -= corr
                else:
                    self.p[i] += corr * 0.5
                    self.p[i + 1] -= corr * 0.5
            if self.behind:      # hangs behind the body: never ahead of its pin
                for i in range(1, self.n + 1):
                    if (self.p[i][0] - anchor[0]) * back > 0.02:     # back: the way she faces (+1 / -1)
                        self.p[i][0] = anchor[0] + back * 0.02
                        self.q[i] = self.p[i]        # (pushed, not flung: a turn must not throw it)
            if self.p[1:, 1].min() < 0.0:
                self.p[1:, 1] = np.maximum(self.p[1:, 1], 0.0)
        self.p[0] = anchor
        return self.p


def spring_angle(state, target, dt, omega=22.0):
    a, v = state
    d = math.atan2(math.sin(target - a), math.cos(target - a))
    acc = omega * omega * d - 2.0 * omega * v
    v += acc * dt
    a += v * dt
    return [a, v]


def load_clip(subj, clip):
    bones, order = amc.read_asf(os.path.join(DATA, subj + ".asf"))
    frames = amc.read_amc(os.path.join(DATA, clip + ".amc"))
    rest = {"root": [0, 0, 0, 0, 0, 0]}
    rp, _ = amc.pose(bones, order, rest)
    tall = rp["head"][1][1] - min(rp["ltoes"][1][1], rp["rtoes"][1][1], rp["lfoot"][1][1], rp["rfoot"][1][1])
    k = HEIGHT / tall
    poses = []
    for f in frames:
        pos, rot = amc.pose(bones, order, f)
        poses.append(({n: (s * k, e * k) for n, (s, e) in pos.items()}, rot))
    return poses


def heading(poses, spec):
    kind, f0, f1 = spec
    if kind == "travel":
        d = poses[f1][0]["root"][0] - poses[f0][0]["root"][0]
    else:
        d = sum(p[1]["root"] @ np.array([0.0, 0.0, 1.0]) for p in poses[f0:f1 + 1])
    d = unit(np.array([d[0], 0.0, d[2]]))
    return d


def build_segment(name, clip, f0, f1, every, head_spec, height):
    subj = clip.split("_")[0]
    poses = load_clip(subj, clip)
    fwd = heading(poses, head_spec)
    left = np.array([fwd[2], 0.0, -fwd[0]])     # up x forward

    def S(p):
        return np.array([p @ fwd, p[1], p @ left])

    dt = 1.0 / FPS
    chains = {
        "braid": Chain(5, 0.143, 0.02, 0.04, behind=True),
        "scarf": Chain(3, 0.125, 0.02, 0.05, behind=True),
        "tail": Chain(4, 0.151, 0.10, 0.06, behind=True),
        "flap_a": Chain(2, 0.200, 0.45, 0.10),
        "flap_b": Chain(2, 0.200, 0.45, 0.10),
    }
    pole_ang = None
    out = []
    lo = max(0, f0 - 90)                  # the chains settle before the shown window
    for fi in range(lo, f1 + 1):
        pos, rot = poses[fi]
        J = {n: (S(s), S(e)) for n, (s, e) in pos.items()}
        H = J["root"][0]
        z0 = H[2]
        fwb3 = S(rot["root"] @ np.array([0.0, 0.0, 1.0]))
        back = 1.0 if fwb3[0] >= 0 else -1.0       # which way she faces on screen
        fwb = np.array([back, 0.0])
        parts = []
        # trunk
        lb_e, ub_e, N = J["lowerback"][1], J["upperback"][1], J["thorax"][1]
        ax1 = unit((ub_e - H)[:2])
        ax2 = unit((N - lb_e)[:2])
        parts.append(part(2, 2, H[:2] - 0.097 * ax1, (H[2] - z0) - 0.001, *TRUNK[0], roll_of(ax1)))
        parts.append(part(2, 2, H[:2] + 0.0 * ax1, (H[2] - z0) + 0.008, *TRUNK[1], roll_of(ax1)))
        parts.append(part(2, 2, N[:2] - 0.26 * ax2, (N[2] - z0) - 0.002, *TRUNK[2], roll_of(ax2)))
        # head
        hs, he = J["upperneck"][1], J["head"][1]
        hdir3 = unit(he - hs)
        c3 = he - 0.10 * hdir3
        hup = unit(hdir3[:2])
        fw3 = S(rot["head"] @ np.array([0.0, 0.0, 1.0]))
        fw3 = unit(fw3 - hdir3 * (fw3 @ hdir3))
        nose_base = c3 + 0.075 * fw3 - 0.02 * hdir3
        nf = fw3[:2] - 0.2 * hup * np.linalg.norm(fw3[:2])
        nlen = np.linalg.norm(fw3[:2])
        parts.append(part(1, 0, nose_base[:2], -0.1125, 0.044, 0.0496 * max(0.25, nlen), roll_of(unit(nf)) if nlen > 0.05 else roll_of(hup)))
        parts.append(part(2, 0, c3[:2] - HEAD_D * 0.5 * hup, -0.026, HEAD_D, HEAD_D, roll_of(hup)))
        cap = c3 - 0.088 * fw3 - 0.064 * hdir3
        parts.append(part(2, 10, cap[:2], -0.0375, 0.084, 0.19, roll_of(hup)))
        # legs (the nearer one in the lab's near tint)
        legs = []
        for s in "lr":
            hip, knee, ank = J[s + "femur"][0], J[s + "femur"][1], J[s + "tibia"][1]
            toe = J[s + "toes"][1]
            legs.append((hip, knee, ank, toe))
        near_leg = 0 if legs[0][0][2] < legs[1][0][2] else 1
        for li in (1 - near_leg, near_leg):
            hip, knee, ank, toe = legs[li]
            tint = 0 if li == near_leg else 1
            zt = (hip[2] + knee[2]) * 0.5 - z0
            d = (knee - hip)[:2]
            parts.append(part(2, tint, hip[:2], zt, THIGH_W, np.linalg.norm(d), roll_of(unit(d))))
            d = (ank - knee)[:2]
            parts.append(part(2, tint, knee[:2], (knee[2] + ank[2]) * 0.5 - z0, SHIN_W, np.linalg.norm(d), roll_of(unit(d))))
            fd3 = toe - ank
            frac = max(0.35, np.linalg.norm(fd3[:2]) / max(np.linalg.norm(fd3), 1e-6))
            fd = unit(fd3[:2]) if np.linalg.norm(fd3[:2]) > 1e-4 else fwb
            down = np.array([fd[1], -fd[0]]) if fd[0] * back >= 0 else np.array([-fd[1], fd[0]])
            if down[1] > 0:
                down = -down
            base = ank[:2] - 0.065 * frac * fd + 0.035 * down
            parts.append(part(0, 10, base, ank[2] - z0, BOOT_W, BOOT_L * frac, roll_of(fd)))
        # arms
        arms = []
        for s in "lr":
            sh, el, wr = J[s + "humerus"][0], J[s + "humerus"][1], J[s + "radius"][1]
            hd = J[s + "hand"][1]
            arms.append((sh, el, wr, hd))
        near_arm = 0 if arms[0][0][2] < arms[1][0][2] else 1
        for ai in (1 - near_arm, near_arm):
            sh, el, wr, hd = arms[ai]
            tint = 0 if ai == near_arm else 1
            d = (el - sh)[:2]
            parts.append(part(2, tint, sh[:2], (sh[2] + el[2]) * 0.5 - z0, UPPER_W, np.linalg.norm(d), roll_of(unit(d))))
            d = (wr - el)[:2]
            parts.append(part(2, tint, el[:2], (el[2] + wr[2]) * 0.5 - z0, FORE_W, np.linalg.norm(d), roll_of(unit(d))))
            d = (hd - wr)[:2]
            parts.append(part(2, tint, wr[:2], wr[2] - z0, HAND_W, HAND_L, roll_of(unit(d)) if np.linalg.norm(d) > 1e-4 else roll_of(unit((wr - el)[:2]))))
        # chains: braid (+ its tie), scarf wrap and end, coat tail and front panels
        braid_pin = (c3 - 0.078 * fw3 + 0.016 * hdir3)[:2]
        tail_pin = H[:2] - 0.12 * fwb + np.array([0.0, 0.01])
        scarf_pin = N[:2] - 0.087 * fwb + np.array([0.0, 0.04])
        thighs = {}
        for li in (0, 1):
            hip, knee = legs[li][0], legs[li][1]
            thighs[li] = unit((knee - hip)[:2])
        far_leg = 1 - near_leg
        flap_a_pin = H[:2] + 0.13 * fwb + np.array([0.0, 0.02])
        flap_b_pin = H[:2] + np.array([0.0, 0.07])
        hang = np.array([-0.18 * back, -1.0])
        hang = hang / np.linalg.norm(hang)
        spec = [
            ("braid", braid_pin, [braid_pin + hang * 0.143 * (i + 1) for i in range(5)]),
            ("scarf", scarf_pin, [scarf_pin + hang * 0.125 * (i + 1) for i in range(3)]),
            ("tail", tail_pin, [tail_pin + np.array([-0.08 * back, -1.0]) / 1.0032 * 0.151 * (i + 1) for i in range(4)]),
            ("flap_a", flap_a_pin, [flap_a_pin + thighs[far_leg] * 0.2 * (i + 1) for i in range(2)]),
            ("flap_b", flap_b_pin, [flap_b_pin + thighs[near_leg] * 0.2 * (i + 1) for i in range(2)]),
        ]
        cp = {}
        for key, pin, tg in spec:
            ch = chains[key]
            prev_pin = ch.p[0].copy() if ch.p is not None else pin
            reps = 60 if fi == lo else 1
            for r in range(reps):
                for sub in range(2):         # two half-steps a frame: the lab's 1/120 s
                    t = (sub + 1) / 2.0
                    ch.step(prev_pin + (pin - prev_pin) * t if r == reps - 1 else pin, tg, back, dt * 0.5)
            cp[key] = ch.p.copy()

        def chain_parts(pts, shape, tint, z, widths):
            for i, w in enumerate(widths):
                d = pts[i + 1] - pts[i]
                parts.append(part(shape, tint, pts[i], z, w, np.linalg.norm(d), roll_of(unit(d))))
        chain_parts(cp["braid"], 2, 10, -0.0007, [0.078, 0.072, 0.064, 0.055, 0.046])
        parts.append(part(2, 11, cp["braid"][-1] + np.array([0.0, -0.03]), -0.0017, 0.052, 0.055, 0.0))
        parts.append(part(2, 11, N[:2] - 0.035 * ax2 - 0.04 * ax2, -0.0245, 0.2231, 0.1562, roll_of(ax2)))
        chain_parts(cp["scarf"], 0, 11, -0.0142, [0.055, 0.05, 0.042])
        chain_parts(cp["tail"], 0, 2, -0.1, [0.125, 0.118, 0.106, 0.09])
        chain_parts(cp["flap_a"], 0, 2, -0.0659, [0.105, 0.09])
        chain_parts(cp["flap_b"], 0, 2, -0.2133, [0.105, 0.09])
        # the pole: through her right hand, along the forearm
        sh, el, wr, hd = arms[1]
        fa = (wr - el)[:2]
        if fa[1] < 0:
            fa = -fa
        target = 0.35 * math.atan2(fa[0], fa[1])        # a staff carried upright that follows the forearm's swing
        target = max(-math.radians(25), min(math.radians(25), target))
        if pole_ang is None:
            pole_ang = [target, 0.0]
        for _ in range(2):
            pole_ang = spring_angle(pole_ang, target, dt * 0.5)
        pd = np.array([math.sin(pole_ang[0]), math.cos(pole_ang[0])])
        grip = wr[:2] + 0.04 * unit((hd - wr)[:2])
        butt = grip - 0.76 * pd
        zp = wr[2] - z0 - 0.01
        parts.append(part(1, 3, butt, zp, 0.036, 1.8, roll_of(pd)))
        parts.append(part(1, 4, butt + 1.78 * pd, zp - 0.003, 0.074, 0.13, roll_of(pd)))
        parts.append(part(1, 4, butt + 0.57 * pd, zp - 0.003, 0.05, 0.06, roll_of(pd)))
        parts.append(part(1, 4, butt + 1.17 * pd, zp - 0.003, 0.05, 0.06, roll_of(pd)))
        if fi >= f0:
            out.append({"step": 2 * (fi - f0) + 0, "frame": fi, "root": [round(float(H[0]), 4), 0.0], "facing": back, "parts": parts})
    # the floor: the clip's own lowest boot soles (10th percentile of each moment's lowest), then nothing sinks
    soles = []
    for fr in out:
        m = 9.0
        for q in fr["parts"]:
            if q[0] == 0 and q[1] == 10:
                m = min(m, min(p[1] for p in poly(q)))
        fr["_sole"] = m
        soles.append(m)
    floor = float(np.percentile(soles, 10))
    lifted = 0
    for fr in out:
        dy = -floor
        if fr["_sole"] + dy < 0.0:
            dy += -(fr["_sole"] + dy)
            lifted += 1
        for q in fr["parts"]:
            q[3] = round(q[3] + dy, 4)
        del fr["_sole"]
    print("  %-48s %s frames %d-%d: %d cells, %d frames lifted out of the floor" % (name, clip, f0, f1, len(range(0, 2 * (f1 - f0) + 1, 4 * every)), lifted))
    last = 2 * (f1 - f0)
    return {"name": name, "clip": clip, "first_frame": f0, "show": [0, last - last % (4 * every), 4 * every],
            "base_y": 0.0, "height": height, "frames": out}


def poly(q):
    shape, _t, bx, by, _z, w, h, roll = q[:8]
    r = math.radians(roll)
    ux, uy = -math.sin(r), math.cos(r)
    px, py = math.cos(r), math.sin(r)
    hw = w * 0.5
    return [(bx - px * hw, by - py * hw), (bx + px * hw, by + py * hw),
            (bx + px * hw + ux * h, by + py * hw + uy * h), (bx - px * hw + ux * h, by - py * hw + uy * h)]


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--out", required=True)
    a = ap.parse_args()
    strips = []
    for sname, segs in STRIPS:
        print(sname)
        strips.append({"name": sname, "segments": [build_segment(*s) for s in segs]})
    data = {"figure": "captured", "collision": [[-500.0, 0.0, 500.0, 0.0]], "statics": [], "strips": strips}
    os.makedirs(os.path.dirname(os.path.abspath(a.out)), exist_ok=True)
    json.dump(data, open(a.out, "w"), separators=(",", ":"))
    print("wrote", a.out)


if __name__ == "__main__":
    main()
