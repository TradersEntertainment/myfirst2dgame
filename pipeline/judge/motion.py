"""Motion meters on core motion dumps (anim P2; QUALITY_BAR M-1..M-5, M-6 twin test).

    python -m judge motion <dump.json> --out previews/judge/x [--settle-dump step.json --t-stop 1.67]
                           [--design braid=0.9]

The dump is st_motion_dump's "puppet_dump" (joints with world position + rotation per sample, clip name
per sample, events). Copied logic (never imported) from pipeline/charmotion/measure.py and proto.py.

1. Foot drift per contact (ball joint below 4.5 cm and slower than 0.25 m/s vertically for >= 0.05 s):
   horizontal drift in mm; a contact within 0.25 s of a clip change counts as a transition (15 mm), the
   rest as loop contacts (5 mm).                                                                  M-1
2. Pops at clip changes: for the body points (hands, feet, head, pelvis; root removed) and the chain tips,
   the frame step minus its local trend (mean of the two steps before and after), within 3 frames of each
   change; a step discontinuity of d mm reads d mm at any frame rate.                             M-2
3. Pelvis bob (peak-to-peak of pelvis height per stride, median) in walk and run clips, head lag (ms,
   cross-correlation of pelvis and head vertical velocity).                                       M-4
4. Left / right twin correlation: the two balls' heights at zero lag inside walk / run (they must
   alternate: a value near +1 is a twin).                                                         M-6
5. Springs (optional second dump of a root that walks and stops): per chain the tip angle in the side
   view, frequency from zero crossings, half swings to settle (< 10 % of the first), residual 1 s after
   the stop.                                                                                      M-5
6. Penetrations: chain bone tips inside the body capsules.                                        M-5
"""
import argparse
import json

import numpy as np

from . import frames as F
from . import sheet as S
from . import strip as ST

BODY = ("hand_l", "hand_r", "foot_l", "foot_r", "head", "pelvis")
CAPS_LEGS = [("thigh_l", "calf_l", 0.085), ("calf_l", "foot_l", 0.062), ("thigh_r", "calf_r", 0.085), ("calf_r", "foot_r", 0.062)]
CAPS_BACK = [("spine_03", "spine_05", 0.135), ("spine_05", "neck_01", 0.12), ("neck_01", "head", 0.075)]
CHAIN_PREFIX = ("coat_fl", "coat_fr", "coat_bl", "coat_br", "braid", "strand_l", "strand_r", "bag")


def qrot(a, v):
    u = a[:3]
    t = 2.0 * np.cross(u, v)
    return v + a[3] * t + np.cross(u, t)


def chains_of(names):
    out = {}
    for n in names:
        for pre in CHAIN_PREFIX:
            if n.startswith(pre + "_"):
                out.setdefault(pre, []).append(n)
    return {k: sorted(v) for k, v in out.items()}


class Dump:
    def __init__(self, js):
        self.js = js
        self.names = [j["name"] for j in js["joints"]]
        self.idx = {n: i for i, n in enumerate(self.names)}
        S_ = js["samples"]
        self.t = np.array([s["t"] for s in S_])
        self.J = np.array([s["j"] for s in S_], float)       # (N, J, >=7)
        self.P = self.J[..., :3]
        self.root = np.array([s["root"][:3] for s in S_], float)
        self.clip = [s.get("clip", "") for s in S_]
        self.frozen = [bool(s.get("frozen", False)) for s in S_]
        self.fps = float(js.get("fps") or round(1 / np.median(np.diff(self.t))))

    def p(self, name):
        return self.P[:, self.idx[name]]

    def changes(self):
        return [k for k in range(1, len(self.t)) if self.clip[k] != self.clip[k - 1]]


# ---------------------------------------------------------------- meters

def foot_contacts(D, trans_window=0.25):
    ch_t = [D.t[k] for k in D.changes()]
    out = []
    for side in ("l", "r"):
        P = D.p("ball_" + side)
        vy = np.abs(np.gradient(P[:, 1], D.t))
        low = (P[:, 1] < 0.045) & (vy < 0.25)
        i = 0
        n = len(D.t)
        while i < n:
            if low[i]:
                j = i
                while j < n and low[j]:
                    j += 1
                if D.t[j - 1] - D.t[i] >= 0.05 and not any(D.frozen[i:j]):
                    x = P[i:j, 0]
                    z = P[i:j, 2]
                    drift = 1000 * float(np.hypot(x.max() - x.min(), z.max() - z.min()))
                    near = any(D.t[i] - trans_window <= c <= D.t[j - 1] + trans_window for c in ch_t)
                    out.append({"foot": side, "t0": float(D.t[i]), "t1": float(D.t[j - 1]), "clip": D.clip[i],
                                "drift_mm": round(drift, 1), "transition": bool(near)})
                i = j
            else:
                i += 1
    return out


def clip_change_pops(D, pts=BODY, near=3):
    """At every clip change: per joint (root removed) the frame step minus its local trend (the mean of the
    two steps before and the two after), as vectors, in mm; the largest within `near` frames of the change.
    A step discontinuity of d mm reads as d mm at any frame rate; smooth fast motion reads near zero."""
    names = [n for n in pts if n in D.idx]
    tips = [v[-1] for v in chains_of(D.names).values()]
    out = []
    rel = D.P - D.root[:, None, :]
    step = np.diff(rel, axis=0)                                  # (N-1, J, 3)
    for k in D.changes():
        for group, members, key in (("body", names, "motion.pop_body_mm"), ("tips", tips, "motion.pop_tip_mm")):
            if not members:
                continue
            ids = [D.idx[n] for n in members]
            best = (0.0, members[0], k)
            for i in range(max(2, k - 1 - near), min(len(step) - 2, k - 1 + near + 1)):
                trend = (step[i - 2] + step[i - 1] + step[i + 1] + step[i + 2])[ids] / 4.0
                ex = np.linalg.norm(step[i][ids] - trend, axis=1) * 1000
                j = int(np.argmax(ex))
                if ex[j] > best[0]:
                    best = (float(ex[j]), members[j], i + 1)
            out.append({"t": float(D.t[k]), "to": D.clip[k], "group": group, "joint": best[1],
                        "excess_mm": round(best[0], 1), "key": key})
    return out


def segments(D, name_has):
    """Index ranges of samples whose clip name contains name_has."""
    m = np.array([name_has in c for c in D.clip])
    out = []
    i = 0
    while i < len(m):
        if m[i]:
            j = i
            while j < len(m) and m[j]:
                j += 1
            out.append((i, j))
            i = j
        else:
            i += 1
    return out


def pelvis_bob(D, clip_has):
    vals = []
    lags = []
    for i, j in segments(D, clip_has):
        if j - i < D.fps * 0.5:
            continue
        a = i + (j - i) // 5                            # skip the blend-in
        y = D.p("pelvis")[a:j, 1]
        h = D.p("head")[a:j, 1]
        # per stride: split at the pelvis's local minima
        mins = [k for k in range(1, len(y) - 1) if y[k] <= y[k - 1] and y[k] < y[k + 1]]
        for u, v in zip(mins[:-1], mins[1:]):
            vals.append(float(y[u:v + 1].max() - y[u:v + 1].min()))
        vp, vh = np.gradient(y), np.gradient(h)
        if len(vp) > 10 and vp.std() > 0 and vh.std() > 0:
            maxlag = int(0.15 * D.fps)
            cc = [np.corrcoef(vp[maxlag:-maxlag], vh[maxlag + L:len(vh) - maxlag + L])[0, 1] for L in range(-maxlag, maxlag + 1)]
            lags.append(1000.0 * (int(np.argmax(cc)) - maxlag) / D.fps)
    return (float(np.median(vals)) if vals else None), (float(np.median(lags)) if lags else None)


def twin_corr(D, clip_has):
    vals = []
    for i, j in segments(D, clip_has):
        if j - i < D.fps * 0.5:
            continue
        a = i + (j - i) // 5
        l, r = D.p("ball_l")[a:j, 1], D.p("ball_r")[a:j, 1]
        if l.std() > 1e-4 and r.std() > 1e-4:
            vals.append(float(np.corrcoef(l, r)[0, 1]))
    return float(np.mean(vals)) if vals else None


def seg_closest(p, a, b):
    ab = b - a
    t = np.clip(np.dot(p - a, ab) / max(np.dot(ab, ab), 1e-12), 0, 1)
    return a + t * ab


def penetrations(D, t0=0.0, t1=1e9):
    chains = {k: v for k, v in chains_of(D.names).items() if k.startswith(("coat", "braid"))}
    out = {k: 0 for k in chains}
    for s in range(len(D.t)):
        if not (t0 <= D.t[s] <= t1):
            continue
        J = D.J[s]
        for cname, js_ in chains.items():
            caps = CAPS_LEGS if cname.startswith("coat") else CAPS_BACK
            ids = [D.idx[n] for n in js_]
            for k, j in enumerate(ids):
                o = J[j, :3]
                tip = J[ids[k + 1], :3] if k + 1 < len(ids) else o + qrot(J[j, 3:7], np.array([0, -0.1, 0]))
                hit = False
                for a, b, r in caps:
                    if a in D.idx and b in D.idx:
                        c = seg_closest(tip, J[D.idx[a], :3], J[D.idx[b], :3])
                        if np.linalg.norm(tip - c) < r - 0.005:
                            hit = True
                            break
                if hit:
                    out[cname] += 1
    return out


def tip_angle_side(D, chain):
    """Side-view (XY) angle in degrees of the chain's tip relative to its first joint."""
    js_ = chains_of(D.names)[chain]
    a, b = D.p(js_[0]), D.p(js_[-1])
    v = b - a
    return np.degrees(np.arctan2(v[:, 0], -v[:, 1]))


def spring_stats(sig, t, t_stop, design_hz=None):
    m = t >= t_stop
    x = sig[m]
    tt = t[m]
    rest = x[-max(3, int(len(x) * 0.2)):].mean()
    x = x - rest
    zc = [tt[i - 1] + (tt[i] - tt[i - 1]) * x[i - 1] / (x[i - 1] - x[i]) for i in range(1, len(x)) if x[i - 1] * x[i] < 0]
    # period from the spacing of the first extrema (independent of the rest value, which is biased while a
    # weakly damped chain is still swinging); zero crossings as the fallback
    ext = [i for i in range(1, len(x) - 1) if (x[i] - x[i - 1]) * (x[i + 1] - x[i]) < 0 and abs(x[i]) > 0.05 * np.abs(x).max()]
    if len(ext) >= 3:
        period = 2 * float(np.mean(np.diff(tt[ext][:6])))
    else:
        period = 2 * float(np.mean(np.diff(zc[:6]))) if len(zc) >= 3 else float("nan")
    segs = np.split(np.arange(len(x)), [int(np.searchsorted(tt, z)) for z in zc])
    peaks = [float(np.max(np.abs(x[s]))) for s in segs if len(s)]
    first = peaks[0] if peaks else 0.0
    n = 0
    for k, pk in enumerate(peaks):
        if pk > 0.1 * first:
            n = k + 1
    after = (tt >= t_stop + 1.0) & (tt <= t_stop + 1.25)
    resid = float(np.max(np.abs(x[after]))) if after.any() else None
    f = 1 / period if period == period else None
    out = {"freq_hz": f, "first_swing_deg": first, "half_swings_to_settle": n, "residual_deg_after_1s": resid}
    if design_hz and f:
        out["freq_err"] = abs(f - design_hz) / design_hz
    return out


# ---------------------------------------------------------------- the report

def analyse(js, name="dump", settle=None, t_stop=None, design=None):
    D = Dump(js)
    sh = S.Sheet("Motion meters · " + name, "%s · %d samples at %.0f Hz · clips %s" %
                 (js.get("tool", "?"), len(D.t), D.fps, " > ".join(c["clip"] for c in js.get("segments", []))))
    # strip of the whole dump at 15 Hz (silhouettes + tracked points)
    clip = F.from_dump(js, dt=1 / 15.0, height_px=240, follow=True)
    c = clip.pick(12)
    sh.panel(ST.contact_sheet(c, cols=12, cell_w=120), "contact sheet, 12 frames", width=0)
    sh.panel(ST.silhouette_row(clip.pick(8), 194), "silhouettes at 194 px (game size), 8 frames", width=0)
    sh.panel(ST.silhouette_row(c, 40), "silhouettes at 40 px", width=0)
    world = F.from_dump(js, dt=1 / 30.0, height_px=240, follow=False)
    sh.panel(ST.spacing_chart(world, 1440, 220), "spacing chart, world view at 30 Hz (dots grow with time; bars = step per frame)", width=0)
    sh.panel(ST.timing_bar(clip, 1440), "timing bar: clip changes and events", width=0)
    # 1 feet
    cont = foot_contacts(D)
    loop = [x for x in cont if not x["transition"]]
    trans = [x for x in cont if x["transition"]]
    wl = max(loop, key=lambda x: x["drift_mm"]) if loop else None
    wt = max(trans, key=lambda x: x["drift_mm"]) if trans else None
    sh.check("motion.foot_drift_loop_mm", wl["drift_mm"] if wl else None, label="worst loop contact drift (mm)",
             note=("%s foot, %s at %.2f s; %d contacts" % (wl["foot"], wl["clip"], wl["t0"], len(loop))) if wl else "no loop contacts")
    sh.check("motion.foot_drift_trans_mm", wt["drift_mm"] if wt else None, label="worst transition contact (mm)",
             note=("%s foot, %s at %.2f s; %d contacts" % (wt["foot"], wt["clip"], wt["t0"], len(trans))) if wt else "no transition contacts")
    # 2 pops
    pp = clip_change_pops(D)
    for key, lab in (("motion.pop_body_mm", "body"), ("motion.pop_tip_mm", "tips")):
        g = [x for x in pp if x["key"] == key]
        if g:
            w = max(g, key=lambda x: x["excess_mm"])
            sh.check(key, w["excess_mm"], label="worst pop at a clip change, %s (mm)" % lab,
                     note="%s into %s at %.2f s (%d changes)" % (w["joint"], w["to"], w["t"], len(g)))
    # 3 weight
    for clip_has, key in (("walk", "motion.pelvis_bob_walk_m"), ("run", "motion.pelvis_bob_run_m")):
        bob, lag = pelvis_bob(D, clip_has)
        if bob is not None:
            sh.check(key, bob, label="pelvis bob in %s (m)" % clip_has, note="head lag %s ms" % (None if lag is None else round(lag)))
    # 4 twins
    for clip_has in ("walk", "run"):
        tc = twin_corr(D, clip_has)
        if tc is not None:
            sh.check("motion.twin_corr", tc, label="left/right ball height corr in %s" % clip_has)
    # 6 penetrations
    pen = penetrations(D)
    sh.check("motion.penetrations", int(sum(pen.values())), label="chain tips inside the body (frames x tips)",
             note=", ".join("%s %d" % kv for kv in pen.items() if kv[1]) or "none")
    # 5 springs
    springs = {}
    if settle is not None and t_stop is not None:
        D2 = Dump(settle)
        for ch in chains_of(D2.names):
            st = spring_stats(tip_angle_side(D2, ch), D2.t, t_stop, (design or {}).get(ch))
            springs[ch] = st
            if "freq_err" in st:
                sh.check("motion.spring_freq_err", st["freq_err"], label="%s frequency error" % ch,
                         note="%.3f Hz vs design %.3f" % (st["freq_hz"], design[ch]))
            sh.check("motion.settle_half_swings", st["half_swings_to_settle"], label="%s half swings to settle" % ch,
                     note="first swing %.1f deg" % st["first_swing_deg"])
            if st["residual_deg_after_1s"] is not None:
                sh.check("motion.residual_deg", st["residual_deg_after_1s"], label="%s residual 1 s after stop (deg)" % ch)
    sh.data.update({"contacts": cont, "pops": pp, "penetrations": pen, "springs": springs, "fps": D.fps})
    return sh


def main(argv=None):
    ap = argparse.ArgumentParser(prog="judge motion")
    ap.add_argument("dump")
    ap.add_argument("--out", required=True)
    ap.add_argument("--settle-dump", default="")
    ap.add_argument("--t-stop", type=float, default=None)
    ap.add_argument("--design", action="append", default=[], help="chain=Hz")
    a = ap.parse_args(argv)
    js = F.load_dump(a.dump)
    settle = F.load_dump(a.settle_dump) if a.settle_dump else None
    design = {k: float(v) for k, v in (d.split("=") for d in a.design)}
    sh = analyse(js, a.dump.split("/")[-1], settle, a.t_stop, design)
    jpg, _ = sh.write(a.out)
    for c in sh.checks:
        print("%-5s %-44s %s  %s" % ({True: "PASS", False: "FAIL", None: "n/a"}[c["pass"]], c["label"], S.fmt(c["value"]), c["note"]))
    print(jpg)
    return 0 if sh.passed else 1
