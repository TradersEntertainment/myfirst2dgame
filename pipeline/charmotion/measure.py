"""Numbers measured on the core's dumps (nothing here judges by eye).

    python -m charmotion.measure [--tool st_motion_dump] [--out report.json]

1. Swing period and settling of every chain: the root walks at 2 m/s for 0.6 s and stops in 0.07 s
   (no wind, no drag, the idle clip); the tip direction of each chain's last bone is measured in the
   frame of the chain's parent joint; period from the zero crossings after the stop, "swings to
   settle" = half-periods until the amplitude stays under 10 % of the first one (LALE: <= 1.5 swings).
2. Steady lean while moving at constant speed (the limit-clamp finding): mean tip angle at 1.4 m/s.
3. Foot sliding: for each foot, every contact (ball joint below 4.5 cm for at least 0.05 s): horizontal
   drift of the ball during the contact, in mm; and the lowest foot point (ground penetration).
4. Pops: the largest frame-to-frame jump of the hands, feet and head at clip changes, against the
   median jump in the same window.
5. Cloth inside the body: bone tips inside the body capsules (proto.count_penetrations) per variant.
"""
import argparse
import json
import os
import subprocess

import numpy as np

from . import common, proto
from . import qmath as Q

CHAIN_PARENT = {"braid": "head", "strand_l": "head", "strand_r": "head", "coat_fl": "pelvis", "coat_fr": "pelvis",
                "coat_bl": "pelvis", "coat_br": "pelvis", "astro": "pelvis", "watch": "spine_05", "bag": "spine_02"}


def dump(tool, script_text, out, data, fps=120, drag=0.0, wind="0,0,0"):
    sp = out + ".txt"
    with open(sp, "w") as f:
        f.write(script_text)
    subprocess.run(["nice", "-n", "10", tool, "--rig", "lale_draft", "--script", sp, "--fps", str(fps), "--yaw", "90",
                    "--drag", str(drag), "--wind", wind, "--data", data, "--out", out], check=False, capture_output=True)
    with open(out) as f:
        return json.load(f)


def tip_angle(js, chain_last, parent):
    names = [j["name"] for j in js["joints"]]
    a, p = names.index(chain_last), names.index(parent)
    out = []
    for s in js["samples"]:
        J = np.array(s["j"])
        d = Q.qrot(J[a, 3:7], np.array([0, -0.1, 0]))
        d = Q.qrot(Q.qconj(J[p, 3:7]), d)  # in the parent's frame (rest frames are identity)
        out.append(np.degrees(np.arctan2(d[2], -d[1])))  # + = swung toward +Z of the parent (her back)
    return np.array(out)


def swing_stats(sig, t, t_stop):
    m = t >= t_stop
    x = sig[m]
    tt = t[m]
    x = x - x[-int(len(x) * 0.2):].mean()
    zc = [tt[i] for i in range(1, len(x)) if x[i - 1] * x[i] < 0]
    period = 2 * float(np.mean(np.diff(zc))) if len(zc) >= 3 else float("nan")
    peaks = []
    seg = np.split(np.arange(len(x)), [np.searchsorted(tt, z) for z in zc])
    for s in seg:
        if len(s):
            peaks.append(float(np.max(np.abs(x[s]))))
    first = peaks[0] if peaks else 0.0
    n = 0
    for k, pk in enumerate(peaks):
        if pk > 0.1 * first:
            n = k + 1
    return {"period_s": round(period, 3), "freq_hz": round(1 / period, 3) if period == period else None,
            "first_swing_deg": round(first, 1), "half_swings_to_settle": n}


def foot_slide(js, t0=0.0, t1=1e9):
    names = [j["name"] for j in js["joints"]]
    S = js["samples"]
    t = np.array([s["t"] for s in S])
    out = {}
    worst_low = 9.0
    for side in ("l", "r"):
        b = names.index("ball_" + side)
        f = names.index("foot_" + side)
        P = np.array([s["j"][b][:3] for s in S])
        F = np.array([s["j"][f][:3] for s in S])
        vy = np.abs(np.gradient(P[:, 1], t))
        low = (P[:, 1] < 0.05) & (vy < 0.25) & (t >= t0) & (t <= t1)
        worst_low = min(worst_low, float(P[low, 1].min() if low.any() else 9))
        drifts = []
        i = 0
        while i < len(t):
            if low[i]:
                j = i
                while j < len(t) and low[j]:
                    j += 1
                if t[j - 1] - t[i] >= 0.05 and not any(S[k]["frozen"] for k in range(i, j)):
                    x = P[i:j, 0]
                    drifts.append((round(float(t[i]), 3), S[i]["clip"], round(1000 * float(x.max() - x.min()), 1)))
                i = j
            else:
                i += 1
        out[side] = drifts
    return out, worst_low


def pops(js):
    names = [j["name"] for j in js["joints"]]
    S = js["samples"]
    ids = [names.index(n) for n in ("hand_l", "hand_r", "foot_l", "foot_r", "head")]
    P = np.array([[s["j"][i][:3] for i in ids] for s in S])
    R = np.array([s["root"] for s in S])
    P = P - R[:, None, :]
    jump = np.linalg.norm(np.diff(P, axis=0), axis=2).max(1)
    out = []
    for k in range(1, len(S)):
        if S[k]["clip"] != S[k - 1]["clip"]:
            w = jump[max(0, k - 15):k + 15]
            out.append({"t": round(S[k]["t"], 3), "to": S[k]["clip"], "max_jump_mm": round(1000 * float(w.max()), 1),
                        "median_mm": round(1000 * float(np.median(w)), 1)})
    return out


def main(argv=None):
    ap = argparse.ArgumentParser()
    ap.add_argument("--tag", default="")
    ap.add_argument("--fix-tool", default=os.path.join(common.SCRATCH, "bin", "st_motion_dump_fix"))
    ap.add_argument("--out", default=os.path.join(common.PREVIEWS, "lale_motion_measurements.json"))
    args = ap.parse_args(argv)
    from .sequence import find_tool
    spec = common.load_spec()
    tool_core = find_tool()
    if args.tag:
        common.SCRATCH = common.work_dir(args.tag)
    data = common.data_dir(spec, args.tag)
    rep = {"tools": {}}
    tools = {"core": tool_core}
    if os.path.exists(args.fix_tool):
        tools["core+limit_fix (PROTOTYPE)"] = args.fix_tool
    rig = json.load(open(common.rig_path(spec, args.tag)))
    chains = {s["name"]: s for s in rig["springs"]}
    step = "idle 1.0 speed=0\nidle 0.6 speed=2 accel=30 sync=0\nidle 3.0 speed=0 accel=30 sync=0\n"
    steady = "idle 4.0 speed=1.4 accel=30 sync=0\n"
    for label, tool in tools.items():
        r = {}
        js = dump(tool, step, os.path.join(common.SCRATCH, "m_step.json"), data)
        t = np.array([s["t"] for s in js["samples"]])
        js2 = dump(tool, steady, os.path.join(common.SCRATCH, "m_steady.json"), data)
        for name, c in chains.items():
            last = c["joints"][-1]
            sig = tip_angle(js, last, CHAIN_PARENT.get(name, "pelvis"))
            st = swing_stats(sig, t, 1.6 + 0.07)
            st["design_f_hz"] = round(float(np.sqrt(c["stiffness"]) / (2 * np.pi)), 3)
            sig2 = tip_angle(js2, last, CHAIN_PARENT.get(name, "pelvis"))
            st["steady_1.4mps_lean_deg"] = round(float(sig2[len(sig2) // 2:].mean() - sig2[0]), 1)
            st["limit_deg_per_bone"] = c["limit"]
            st["bones"] = len(c["joints"])
            r[name] = st
        rep["tools"][label] = r
    # sequence dumps already made by the pipeline
    seq = {}
    for v in ("core_springs", "core_keyed", "fix_springs", "fix_keyed", "fix_springs_proto", "fix_keyed_proto"):
        p = os.path.join(common.SCRATCH, "d_%s.json" % v)
        if not os.path.exists(p):
            continue
        js = json.load(open(p))
        e = {"run_penetrations": proto.count_penetrations(js, 2.3, 3.9), "jump_penetrations": proto.count_penetrations(js, 3.9, 4.95)}
        if v == "fix_keyed_proto":
            slides, low = foot_slide(js)
            e["foot_contacts"] = slides
            e["lowest_ball_y_m"] = round(low, 4)
            e["clip_change_jumps"] = pops(js)
        seq[v] = e
    rep["sequence"] = seq
    with open(args.out, "w") as f:
        json.dump(rep, f, indent=1)
    print(json.dumps(rep["tools"], indent=0)[:3000])


if __name__ == "__main__":
    main()
