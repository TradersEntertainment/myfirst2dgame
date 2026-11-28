"""lale-body close-out: braid rest re-pose (R13 hang) and gravity 1.0; tune k for 0.9 Hz. Prints the judge kit's
spring stats for the braid and the hang meter (tie -> tip angle from vertical, tip below the tie)."""
import json, os, sys, copy
import numpy as np
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import springlab as L
JM = L.JM

def hang_meter(js, t):
    D = JM.Dump(js)
    s = int(np.argmin(abs(D.t - t)))
    J = D.J[s]
    a = J[D.idx["braid_01"], :3]
    j4 = D.idx["braid_04"]
    tip = J[j4, :3] + JM.qrot(J[j4, 3:7], np.array([0, -0.065, 0.0]))
    d = tip - a
    P = [J[D.idx["braid_0%d" % k], :3] for k in range(1, 5)] + [tip]
    segs = [float(np.degrees(np.arccos(-(P[k + 1] - P[k])[1] / np.linalg.norm(P[k + 1] - P[k])))) for k in range(4)]
    return round(float(np.degrees(np.arccos(-d[1] / np.linalg.norm(d)))), 1), round(float(d[1]), 3), [round(x) for x in segs]

def run(cfg, tag):
    data = L.write_data(cfg, tag, None)
    wd = os.path.join(L.LB, "dumps", tag); os.makedirs(wd, exist_ok=True)
    free = copy.deepcopy(cfg); free["proto"] = free["proto"].replace("set collide 1", "set collide 0").replace("set ground 1", "set ground 0")
    jf = L.dump(free, data, L.STEP, os.path.join(wd, "stepf.json"))
    st = L.springs_report(jf)["braid"]
    js = L.dump(cfg, data, L.STEP, os.path.join(wd, "step.json"))
    js2 = L.dump(cfg, data, L.STEADY, os.path.join(wd, "steady.json"))
    return st, hang_meter(js, 0.9), hang_meter(js2, 3.5)

if __name__ == "__main__":
    base = json.load(open(sys.argv[1]))
    for spec in sys.argv[2:]:
        f = [float(x) for x in spec.split(",")]
        k, g, h, z = f[:4]
        lim = f[4] if len(f) > 4 else 25
        kt = f[5] if len(f) > 5 else 12
        lt = f[6] if len(f) > 6 else 0.4
        dt_ = f[7] if len(f) > 7 else 2.6
        cfg = copy.deepcopy(base)
        cfg["springs"]["braid"].update(stiffness=k, gravity=g, damping=z, limit=lim)
        cfg["proto"] = cfg["proto"].replace("chain braid k_taper 12", "chain braid k_taper %g" % kt).replace("chain braid lim_taper 0.4", "chain braid lim_taper %g" % lt).replace("chain braid damp_taper 2.6", "chain braid damp_taper %g" % dt_)
        cfg["proto"] += "chain braid hang %g\nchain braid hang_frame 1\n" % h
        st, hs, hw = run(cfg, "bt")
        print(spec, {x: st.get(x) for x in ("freq_hz", "half_swings_to_settle", "residual_deg_after_1s", "first_swing_deg")}, "stand", hs, "walk", hw, flush=True)
