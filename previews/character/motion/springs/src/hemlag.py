"""Landing hem lag: the back tails' world angle from hanging (root -> tip, deg) at contact+f frames (60 Hz), from the
judge kit's Dump and qrot. Contact = first sample after 4.4 s with the root on the ground."""
import json, sys, numpy as np, springlab as L
JM = L.JM
F = (-6, -3, 0, 1, 2, 3, 4, 5, 6, 9, 12)
def lag(p):
    js = json.load(open(p)); D = JM.Dump(js); ch = JM.chains_of(D.names)
    ry = np.array([s["root"][1] for s in js["samples"]]); tc = float(D.t[(D.t > 4.4) & (ry <= 1e-3)][0])
    out = {}
    for c in ("coat_bl", "coat_br"):
        ids = [D.idx[n] for n in ch[c]]; v = []
        for f in F:
            s = int(np.argmin(abs(D.t - (tc + f / 60)))); J = D.J[s]
            d = J[ids[-1], :3] + JM.qrot(J[ids[-1], 3:7], np.array([0, -0.1, 0.])) - J[ids[0], :3]
            v.append(round(float(np.degrees(np.arccos(-d[1] / np.linalg.norm(d))))))
        out[c] = v
    # frames (60 Hz) until the tails are within 15 deg of hanging
    a = np.maximum(out["coat_bl"], out["coat_br"])
    after = [F[i] for i in range(len(F)) if F[i] >= 0 and a[i] <= 15]
    return {"contact_s": round(tc, 3), "frames_60hz": F, "angles": out, "down_within_15deg_at_frame": after[0] if after else None}
if __name__ == "__main__":
    for p in sys.argv[1:]:
        print(p.split("/")[-2], json.dumps(lag(p)))
