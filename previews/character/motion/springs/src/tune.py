"""Search the spring table (all chains at once: they are independent) on the PROTOTYPE with the limit fix:
for each (zeta, k_taper) pair, rescale stiffness three times toward the designed frequency, then keep per chain
the pair that passes M-5 with the lowest frequency error and the least bend (pendulum, not whip).

    python tune.py out.json
"""
import itertools
import json
import os
import sys

import numpy as np

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import springlab as L  # noqa: E402

JM = L.JM
TARGET = {"braid": 0.9, "strand_l": 2.2, "strand_r": 2.2, "coat_fl": 1.1, "coat_fr": 1.2, "coat_bl": 1.4, "coat_br": 1.4,
          "astro": 1.6, "watch": 3.0, "bag": 1.0}
BASE = {"braid": dict(stiffness=32, gravity=1.2, wind=0.05, limit=15),
        "strand_l": dict(stiffness=191, gravity=0.3, wind=0.25, limit=25),
        "strand_r": dict(stiffness=191, gravity=0.3, wind=0.25, limit=25),
        "coat_fl": dict(stiffness=48, gravity=1.3, wind=0.12, limit=13),
        "coat_fr": dict(stiffness=57, gravity=1.0, wind=0.14, limit=13),
        "coat_bl": dict(stiffness=77, gravity=1.0, wind=0.16, limit=13),
        "coat_br": dict(stiffness=77, gravity=1.0, wind=0.16, limit=13),
        "astro": dict(stiffness=101, gravity=1.0, wind=0.02, limit=20),
        "watch": dict(stiffness=355, gravity=1.0, wind=0.0, limit=15),
        "bag": dict(stiffness=39, gravity=2.0, wind=0.03, limit=15)}


def bend(js, chain):
    """Bend ratio after the stop: the largest angle between the first and the last bone of the chain divided by
    the largest swing of the first bone relative to the chain's parent (0 = swings as one rigid pendulum)."""
    D = JM.Dump(js)
    names = JM.chains_of(D.names)[chain]
    if len(names) < 2:
        return 0.0
    m = D.t >= L.T_STOP
    par = D.idx[JM.CHAIN_PARENT.get(chain, "pelvis")]
    def side(i, s):
        d = JM.qrot(D.J[s, i, 3:7], np.array([0, -0.1, 0.0]))
        d = JM.qrot(JM.qconj(D.J[s, par, 3:7]), d)
        return np.degrees(np.arctan2(d[2], -d[1]))
    i0, i1 = D.idx[names[0]], D.idx[names[-1]]
    a0 = np.array([side(i0, s) for s in np.nonzero(m)[0]])
    a1 = np.array([side(i1, s) for s in np.nonzero(m)[0]])
    a0r = a0 - a0[-30:].mean()
    a1r = a1 - a1[-30:].mean()
    sw = float(np.abs(a0r).max())
    return round(float(np.abs(a1r - a0r).max()) / max(sw, 1e-3), 2)


def evaluate(springs, taper, tag, extra=""):
    proto = "set limit_fix 1\n" + "".join("chain %s k_taper %g\n" % (c, t) for c, t in taper.items()) + extra
    cfg = {"springs": springs, "proto": proto, "tool": "v2"}
    data = L.write_data(cfg, tag, None)
    wd = os.path.join(L.LB, "dumps", tag)
    os.makedirs(wd, exist_ok=True)
    js = L.dump(cfg, data, L.STEP, os.path.join(wd, "step.json"))
    rep = L.springs_report(js)
    for c in rep:
        rep[c]["bend"] = bend(js, c)
    js2 = L.dump(cfg, data, L.STEADY, os.path.join(wd, "steady.json"))
    D1, D2 = JM.Dump(js), JM.Dump(js2)
    for c in rep:
        a1 = JM.tip_angle_parent(D1, c, L.T_STOP)
        a2 = JM.tip_angle_parent(D2, c, 0.0)
        # moving at 1.4 m/s (second half) against the settled standing pose (last 20 % of the step test)
        rep[c]["lean"] = round(float(a2[len(a2) // 2:].mean() - a1[-max(3, len(a1) // 5):].mean()), 2)
    return rep


def score(r, target):
    f = r["freq_hz"]
    if f is None:
        return 1e9
    err = abs(f - target) / target
    s = err * 10
    s += max(0, r["half_swings_to_settle"] - 3) * 3
    s += max(0, (r["residual_deg_after_1s"] or 0) - 2.0) * 1.0
    s += max(0, abs(r["lean"] or 0) - 5.0) * 0.5
    s += r.get("bend", 0) * 0.5
    return s


def main():
    out = sys.argv[1]
    results = []
    zetas = [0.3, 0.45, 0.6, 0.75]
    tapers = [1.0, 2.0, 4.0]
    for z, tp in itertools.product(zetas, tapers):
        springs = {c: dict(BASE[c], damping=z) for c in BASE}
        taper = {c: tp for c in BASE}
        for rnd in range(3):
            rep = evaluate(springs, taper, "tune")
            for c, r in rep.items():
                if r["freq_hz"]:
                    springs[c]["stiffness"] = round(springs[c]["stiffness"] * (TARGET[c] / r["freq_hz"]) ** 2, 2)
        rep = evaluate(springs, taper, "tune")
        for c, r in rep.items():
            results.append({"chain": c, "zeta": z, "k_taper": tp, "stiffness": springs[c]["stiffness"], "r": r,
                            "score": round(score(r, TARGET[c]), 3)})
        print("zeta %.2f taper %.1f:" % (z, tp), " ".join("%s %.2fHz/%d/%.1f/b%.2f" % (c, r["freq_hz"] or 0, r["half_swings_to_settle"],
                                                                                    r["residual_deg_after_1s"] or 0, r["bend"]) for c, r in rep.items()), flush=True)
    json.dump(results, open(out, "w"), indent=1)
    best = {}
    for x in results:
        if x["chain"] not in best or x["score"] < best[x["chain"]]["score"]:
            best[x["chain"]] = x
    for c, x in best.items():
        r = x["r"]
        print("BEST %-9s zeta %.2f taper %.1f k %.1f  f %.3f half %d resid %.2f lean %.1f bend %.2f score %.2f" % (
            c, x["zeta"], x["k_taper"], x["stiffness"], r["freq_hz"] or 0, r["half_swings_to_settle"], r["residual_deg_after_1s"] or 0,
            r["lean"] or 0, r["bend"], x["score"]))


if __name__ == "__main__":
    main()
