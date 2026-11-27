"""PROTOTYPE - not the core. Collision the core's spring chains lack (LALE v2 5.0), applied AFTER the
core's output, frame by frame, on the dump (switchable: the input dump is never changed; the result is
a second dump with "prototype": [...] in its header).

Algorithm (per frame, per chain, root to tip): the bone's tip (the next joint, or the core's default
tip 0.1 m along the joint's local -Y for the last bone) is tested against capsules on the body; if it is
inside a capsule of radius r it is moved to the capsule's surface along the shortest way out and the
bone (and every joint below it) is rotated about the bone's origin by the smallest rotation that carries
the old tip to the new one (length kept). A ground half-space (y >= 0.01) is applied the same way.
It has no memory: what it pushes out is not fed back into the spring's velocity (the core's version
must be: project the simulated tip, drop the inward velocity - see the report). Cost here: per frame
and per bone, one point-segment distance per capsule (4 coat chains x 4 bones x 4 capsules + braid
4 x 3) = ~76 tests, i.e. ~76 x ~20 flops: nothing.

    python -m charmotion.proto --dump in.json --out out.json [--report report.json]
"""
import argparse
import json

import numpy as np

from . import qmath as Q

CAPS_LEGS = [("thigh_l", "calf_l", 0.085), ("calf_l", "foot_l", 0.062), ("thigh_r", "calf_r", 0.085), ("calf_r", "foot_r", 0.062)]
CAPS_BACK = [("spine_03", "spine_05", 0.135), ("spine_05", "neck_01", 0.12), ("neck_01", "head", 0.075)]


def seg_closest(p, a, b):
    ab = b - a
    t = np.clip(np.dot(p - a, ab) / max(np.dot(ab, ab), 1e-12), 0, 1)
    return a + t * ab


def chains_of(names):
    out = {}
    for n in names:
        for pre in ("coat_fl", "coat_fr", "coat_bl", "coat_br", "braid"):
            if n.startswith(pre + "_"):
                out.setdefault(pre, []).append(n)
    return {k: sorted(v) for k, v in out.items()}


def process(js, legs=True, back=True, ground=True, report=None):
    names = [j["name"] for j in js["joints"]]
    parents = [j["parent"] for j in js["joints"]]
    idx = {n: i for i, n in enumerate(names)}
    chains = chains_of(names)
    stats = {"tested": 0, "inside_before": 0, "pushed": 0, "by_chain": {}}
    for s in js["samples"]:
        J = np.array(s["j"], float)
        caps = []
        if legs:
            caps += [(J[idx[a], :3], J[idx[b], :3], r, "legs") for a, b, r in CAPS_LEGS]
        if back:
            caps += [(J[idx[a], :3], J[idx[b], :3], r, "back") for a, b, r in CAPS_BACK]
        for cname, js_ in chains.items():
            use = [c for c in caps if (c[3] == "legs") == cname.startswith("coat")]
            ids = [idx[n] for n in js_]
            for k, j in enumerate(ids):
                o = J[j, :3]
                if k + 1 < len(ids):
                    tip = J[ids[k + 1], :3].copy()
                else:
                    tip = o + Q.qrot(J[j, 3:7], np.array([0, -0.1, 0]))
                L = np.linalg.norm(tip - o)
                new = tip.copy()
                inside = False
                for _ in range(2):
                    for a, b, r, _kind in use:
                        c = seg_closest(new, a, b)
                        d = np.linalg.norm(new - c)
                        stats["tested"] += 1
                        if d < r:
                            inside = True
                            dirv = (new - c) / d if d > 1e-6 else np.array([0, 0, 1.0])
                            new = c + dirv * r
                            new = o + (new - o) / np.linalg.norm(new - o) * L
                    if ground and new[1] < 0.01:
                        inside = True
                        new[1] = 0.01
                        hz = np.linalg.norm(new - o)
                        new = o + (new - o) / hz * L
                if inside:
                    stats["inside_before"] += 1
                    stats["by_chain"][cname] = stats["by_chain"].get(cname, 0) + 1
                    q = Q.qfromto(tip - o, new - o)
                    if Q.qangle(q, Q.qid()) > 0.05:
                        stats["pushed"] += 1
                        for m in ids[k:]:
                            J[m, 3:7] = Q.qnorm(Q.qmul(q, J[m, 3:7]))
                            if m != j:
                                J[m, :3] = o + Q.qrot(q, J[m, :3] - o)
        # parent-relative transforms of the changed joints
        if "l" in s:
            Lr = np.array(s["l"], float)
            for cname, js_ in chains.items():
                for n in js_:
                    j = idx[n]
                    p = parents[j]
                    pq = J[p, 3:7]
                    inv = Q.qconj(pq)
                    Lr[j, :3] = Q.qrot(inv, J[j, :3] - J[p, :3])
                    Lr[j, 3:7] = Q.qnorm(Q.qmul(inv, J[j, 3:7]))
            s["l"] = np.round(Lr, 5).tolist()
        s["j"] = np.round(J, 5).tolist()
    js["prototype"] = ["capsule push-out after the core (legs: coat; back/neck: braid)", "ground half-space y >= 0.01"]
    if report is not None:
        report.update(stats)
    return js


def count_penetrations(js, t0=0.0, t1=1e9):
    """Bone tips inside the body capsules (same capsules as the prototype), per chain, in [t0, t1]."""
    names = [j["name"] for j in js["joints"]]
    idx = {n: i for i, n in enumerate(names)}
    chains = chains_of(names)
    out = {k: 0 for k in chains}
    frames = 0
    for s in js["samples"]:
        if not (t0 <= s["t"] <= t1):
            continue
        frames += 1
        J = np.array(s["j"], float)
        for cname, js_ in chains.items():
            caps = CAPS_LEGS if cname.startswith("coat") else CAPS_BACK
            ids = [idx[n] for n in js_]
            for k, j in enumerate(ids):
                o = J[j, :3]
                tip = J[ids[k + 1], :3] if k + 1 < len(ids) else o + Q.qrot(J[j, 3:7], np.array([0, -0.1, 0]))
                for a, b, r in caps:
                    c = seg_closest(tip, J[idx[a], :3], J[idx[b], :3])
                    if np.linalg.norm(tip - c) < r - 0.005:
                        out[cname] += 1
                        break
    return frames, out


def main(argv=None):
    ap = argparse.ArgumentParser()
    ap.add_argument("--dump", required=True)
    ap.add_argument("--out", required=True)
    ap.add_argument("--report", default="")
    args = ap.parse_args(argv)
    with open(args.dump) as f:
        js = json.load(f)
    rep = {}
    js = process(js, report=rep)
    with open(args.out, "w") as f:
        json.dump(js, f, separators=(",", ":"))
    if args.report:
        with open(args.report, "w") as f:
            json.dump(rep, f, indent=1)
    print("[proto]", rep)


if __name__ == "__main__":
    main()
