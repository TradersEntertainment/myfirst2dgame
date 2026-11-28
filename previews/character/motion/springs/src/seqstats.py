"""Per chain: frames with any tip inside the body capsules (the judge kit's penetration test, per frame), by clip;
and the coat panels' worst angle from hanging (world, degrees) inside a time window (the jump)."""
import json, os, sys
import numpy as np
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import springlab as L
JM = L.JM

def per_frame_pen(D):
    ch = JM.chains_of(D.names)
    out = {}
    for s in range(len(D.t)):
        J = D.J[s]
        for c, names in ch.items():
            if not (c.startswith("coat") or c == "braid"): continue
            caps = JM.CAPS_LEGS if c.startswith("coat") else JM.CAPS_BACK
            ids = [D.idx[n] for n in names]
            hit = False
            for k, j in enumerate(ids):
                o = J[j, :3]
                tip = J[ids[k+1], :3] if k + 1 < len(ids) else o + JM.qrot(J[j, 3:7], np.array([0, -0.1, 0.0]))
                for a, b, r in caps:
                    cc = JM.seg_closest(tip, J[D.idx[a], :3], J[D.idx[b], :3])
                    if np.linalg.norm(tip - cc) < r - 0.005: hit = True; break
                if hit: break
            if hit:
                out.setdefault(c, {}).setdefault(D.clip[s], 0)
                out[c][D.clip[s]] += 1
    return out

def panel_angles(D, t0, t1):
    res = {}
    m = (D.t >= t0) & (D.t <= t1)
    for c, names in JM.chains_of(D.names).items():
        if not c.startswith("coat"): continue
        worst = (0, 0)
        for s in np.nonzero(m)[0]:
            # the hem: from the chain root to the last bone's tip, angle from straight down in world
            o = D.J[s, D.idx[names[0]], :3]
            l = D.J[s, D.idx[names[-1]]]
            tip = l[:3] + JM.qrot(l[3:7], np.array([0, -0.1, 0.0]))
            d = tip - o
            ang = np.degrees(np.arccos(-d[1] / np.linalg.norm(d)))
            if ang > worst[0]: worst = (round(float(ang), 1), round(float(D.t[s]), 3))
        res[c] = worst
    return res

for p in sys.argv[1:]:
    D = JM.Dump(json.load(open(p)))
    n = len(D.t)
    pf = per_frame_pen(D)
    print(p.split("/")[-2], "frames", n)
    for c, d in pf.items():
        tot = sum(d.values())
        print("   %-8s %4d frames (%.1f %%)  %s" % (c, tot, 100.0 * tot / n, d))
    print("   jump hem angle from hanging (deg, t):", panel_angles(D, 3.9, 4.95))


def free_hem(D, t0, t1, clear=0.05):
    """Worst hem angle from hanging among frames where the hem tip is NOT held up by a leg (farther than r + clear
    from every leg capsule): a hem standing out in the air with nothing under it = wings."""
    res = {}
    m = (D.t >= t0) & (D.t <= t1)
    for c, names in JM.chains_of(D.names).items():
        if not c.startswith("coat"): continue
        worst = (0.0, 0.0)
        for s in np.nonzero(m)[0]:
            J = D.J[s]
            o = J[D.idx[names[0]], :3]
            l = J[D.idx[names[-1]]]
            tip = l[:3] + JM.qrot(l[3:7], np.array([0, -0.1, 0.0]))
            free = all(np.linalg.norm(tip - JM.seg_closest(tip, J[D.idx[a], :3], J[D.idx[b], :3])) > r + clear for a, b, r in JM.CAPS_LEGS)
            if not free: continue
            d = tip - o
            ang = float(np.degrees(np.arccos(-d[1] / np.linalg.norm(d))))
            if ang > worst[0]: worst = (round(ang, 1), round(float(D.t[s]), 3))
        res[c] = worst
    return res


if __name__ == "__main__" and len(sys.argv) > 1:
    for p in sys.argv[1:]:
        D = JM.Dump(json.load(open(p)))
        print("   jump: worst FREE hem angle (not resting on a leg):", free_hem(D, 3.9, 4.95), " at 60 Hz frame 270 (t 4.5):", free_hem(D, 4.49, 4.51))
