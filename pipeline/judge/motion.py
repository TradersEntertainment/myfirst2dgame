"""Motion meters on core motion dumps (anim P2; QUALITY_BAR M-1..M-5, M-6 twin test).

    python -m judge motion <dump.json> --out previews/judge/x [--settle-dump step.json --t-stop 1.67]
                           [--design braid=0.9]

The dump is st_motion_dump's "puppet_dump" (joints with world position + rotation per sample, clip name
per sample, events). Copied logic (never imported) from pipeline/charmotion/measure.py and proto.py.

1. Foot drift per contact (ball joint below 5 cm, as charmotion.measure's code, and slower than 0.25 m/s vertically for >= 0.05 s):
   horizontal drift in mm; a contact within 0.25 s of a clip change counts as a transition (15 mm), the
   rest as loop contacts (5 mm).                                                                  M-1
2. Pops at clip changes: for the body points (hands, feet, head, pelvis; root removed) and the chain tips,
   the frame step minus its local trend (mean of the two steps before and after), within 3 frames of each
   change; a step discontinuity of d mm reads d mm at any frame rate.                             M-2
   Beside it, charmotion's own number: the largest raw step of hands, feet and head (root removed, own
   motion included) within +-15 frames (raw_max_jump_mm). The two differ by design: on the keyed core
   sequence the strike reads 405 mm excess (kit) against 436 mm raw (charmotion), the walk start 1 mm
   against 218 mm (a fast but smooth move is not a pop).
3. Pelvis bob (peak-to-peak of pelvis height per stride, median) in walk and run clips, head lag (ms,
   cross-correlation of pelvis and head vertical velocity).                                       M-4
4. Left / right twin correlation: the two balls' heights at zero lag inside walk / run (they must
   alternate: a value near +1 is a twin).                                                         M-6
5. Springs (optional second dump of a root that walks and stops): per chain the tip angle in the frame of
   the chain's parent joint (head / pelvis, as charmotion.measure), frequency from interpolated zero
   crossings (extrema >= 20 % of the first swing as a cross-check), half swings to settle (< 10 % of
   the first), residual 1 s after the stop.                                                                                      M-5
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

CONTACT_Y = 0.05   # ball below 5 cm: the threshold charmotion.measure.foot_slide uses in code (its docstring says 4.5)
RAW_POP_JOINTS = ("hand_l", "hand_r", "foot_l", "foot_r", "head")   # charmotion.measure.pops


def foot_contacts(D, trans_window=0.25):
    """Contacts as charmotion.measure.foot_slide (ball y < 5 cm, |vy| < 0.25 m/s, >= 0.05 s, not frozen);
    drift = the horizontal extent in X and Z together (charmotion measures X only, so the kit reads the same
    or more: a foot sliding sideways is a slide too)."""
    ch_t = [D.t[k] for k in D.changes()]
    out = []
    for side in ("l", "r"):
        P = D.p("ball_" + side)
        vy = np.abs(np.gradient(P[:, 1], D.t))
        low = (P[:, 1] < CONTACT_Y) & (vy < 0.25)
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
            e = {"t": float(D.t[k]), "to": D.clip[k], "group": group, "joint": best[1],
                 "excess_mm": round(best[0], 1), "key": key}
            if group == "body":
                # charmotion's number for the same change, kept beside the kit's: the largest raw frame step
                # (root removed, own motion included) of hands, feet and head within +-15 frames
                rid = [D.idx[n] for n in RAW_POP_JOINTS if n in D.idx]
                w = np.linalg.norm(step[max(0, k - 15):k + 15][:, rid], axis=2).max(1)
                e["raw_max_jump_mm"] = round(1000 * float(w.max()), 1)
                e["raw_median_mm"] = round(1000 * float(np.median(w)), 1)
            out.append(e)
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


CHAIN_PARENT = {"braid": "head", "strand_l": "head", "strand_r": "head", "coat_fl": "pelvis", "coat_fr": "pelvis",
                "coat_bl": "pelvis", "coat_br": "pelvis", "astro": "pelvis", "watch": "spine_05", "bag": "spine_02"}
# (copied from pipeline/charmotion/measure.py, never imported)


def qconj(a):
    return np.array([-a[0], -a[1], -a[2], a[3]])


def tip_angle_parent(D, chain, t_stop=None):
    """The chain's tip direction in the frame of the chain's PARENT joint (head for the braid and strands,
    pelvis for the coat, as charmotion.measure.tip_angle), in degrees from hanging straight down.
    Direction = the last bone's own axis (its rotation applied to -Y, 0.1 m) when the dump carries
    rotations, else the last bone from positions (the previous joint to the last). Of the two swing angles
    in the parent frame (toward +X and toward +Z), the one that varies more after t_stop is returned, so
    the head's or pelvis's own motion never mixes into the swing."""
    js_ = chains_of(D.names)[chain]
    last = D.idx[js_[-1]]
    par = D.idx.get(CHAIN_PARENT.get(chain, "pelvis"), D.idx.get("pelvis"))
    Q = D.J[:, :, 3:7]
    has_rot = bool(np.abs(Q[:, [D.idx[n] for n in js_], :3]).max() > 1e-6)
    ang_x, ang_z = [], []
    for s in range(len(D.t)):
        if has_rot:
            d = qrot(Q[s, last], np.array([0.0, -0.1, 0.0]))
        else:
            prev = D.idx[js_[-2]] if len(js_) > 1 else par
            d = D.P[s, last] - D.P[s, prev]
        if par is not None:
            d = qrot(qconj(Q[s, par]), d)
        ang_x.append(np.degrees(np.arctan2(d[0], -d[1])))
        ang_z.append(np.degrees(np.arctan2(d[2], -d[1])))
    ang_x, ang_z = np.array(ang_x), np.array(ang_z)
    m = D.t >= (t_stop if t_stop is not None else D.t[0])
    return ang_z if ang_z[m].std() >= ang_x[m].std() else ang_x


def tip_angle_side(D, chain):
    """Kept for old callers: the parent-frame tip angle (the world side-view angle it once returned mixed the
    head's motion into the braid and misread a 0.49 Hz braid as 1.7 Hz)."""
    return tip_angle_parent(D, chain)


def spring_stats(sig, t, t_stop, design_hz=None):
    """Period from the zero crossings about the rest value (the mean of the last 20 %), interpolated;
    cross-check from the spacing of extrema, where extrema smaller than 20 % of the first swing are
    rejected (wiggles riding on a slow swing are not half periods). Settle = half swings until the
    amplitude stays under 10 % of the first; residual = largest excursion 1.0-1.25 s after the stop."""
    m = t >= t_stop
    x = sig[m]
    tt = t[m]
    rest = x[-max(3, int(len(x) * 0.2)):].mean()
    x = x - rest
    # crossings with hysteresis: a crossing counts only once the signal has gone past +-h on the far side
    # (h = 1 % of the largest excursion), so float noise around a settled rest (a dump rounded to 4 decimals
    # read a settled coat at 2.1 Hz without it) is not read as swings; a slow creep through the rest that
    # goes past h still counts, as in charmotion.measure (on the core braid that third crossing is what
    # makes 0.49 Hz; the first two alone would say 0.85 Hz: see half_periods_s); the time is the last sign
    # change before that, interpolated
    h = 0.01 * float(np.abs(x).max()) if len(x) else 0.0
    zc = []
    state = 0
    last_sc = None
    for i in range(1, len(x)):
        if x[i - 1] * x[i] < 0:
            last_sc = tt[i - 1] + (tt[i] - tt[i - 1]) * x[i - 1] / (x[i - 1] - x[i])
        sgn = 1 if x[i] > h else (-1 if x[i] < -h else 0)
        if sgn and sgn != state:
            if state and last_sc is not None:
                zc.append(last_sc)
            state = sgn
    # same-direction crossings (k to k+2) are one full period each and unbiased by an offset in the rest
    # value; with three crossings this equals charmotion's 2 x mean spacing
    if len(zc) >= 3:
        period = float(np.mean(np.array(zc[2:]) - np.array(zc[:-2])))
    elif len(zc) == 2:
        period = 2 * float(zc[1] - zc[0])
    else:
        period = float("nan")
    segs = np.split(np.arange(len(x)), [int(np.searchsorted(tt, z)) for z in zc])
    peaks = [float(np.max(np.abs(x[s]))) for s in segs if len(s)]
    first = peaks[0] if peaks else 0.0
    n = 0
    for k, pk in enumerate(peaks):
        if pk > 0.1 * first:
            n = k + 1
    ext = [i for i in range(1, len(x) - 1) if (x[i] - x[i - 1]) * (x[i + 1] - x[i]) < 0 and abs(x[i]) >= 0.2 * first]
    # keep one extremum per lobe (the largest between zero crossings)
    lobes = {}
    for i in ext:
        k = int(np.searchsorted(zc, tt[i]))
        if k not in lobes or abs(x[i]) > abs(x[lobes[k]]):
            lobes[k] = i
    ext = sorted(lobes.values())
    period_ext = 2 * float(np.mean(np.diff(tt[ext]))) if len(ext) >= 2 else float("nan")
    if period != period:                     # fewer than two crossings: the extrema are all there is
        period = period_ext
    after = (tt >= t_stop + 1.0) & (tt <= t_stop + 1.25)
    resid = float(np.max(np.abs(x[after]))) if after.any() else None
    f = 1 / period if period == period else None
    out = {"freq_hz": f, "freq_hz_extrema": (1 / period_ext if period_ext == period_ext else None),
           "zero_crossings": len(zc), "half_periods_s": [round(float(b - a), 3) for a, b in zip(zc[:-1], zc[1:])],
           "first_swing_deg": first, "half_swings_to_settle": n,
           "residual_deg_after_1s": resid}
    if design_hz and f:
        out["freq_err"] = abs(f - design_hz) / design_hz
    return out


# ---------------------------------------------------------------- the report

def analyse(js, name="dump", settle=None, t_stop=None, design=None, windows=None):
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
                     note="%s into %s at %.2f s (%d changes)%s" % (w["joint"], w["to"], w["t"], len(g),
                                                                    "; raw max step %.1f mm" % w["raw_max_jump_mm"] if "raw_max_jump_mm" in w else ""))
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
             note="whole dump; " + (", ".join("%s %d" % kv for kv in pen.items() if kv[1]) or "none"))
    pen_w = {}
    for (w0, w1) in (windows or []):
        pw = penetrations(D, w0, w1)
        pen_w["%.2f-%.2f" % (w0, w1)] = pw
        sh.check("motion.penetrations", int(sum(pw.values())), label="  of which in %.2f-%.2f s" % (w0, w1),
                 note=", ".join("%s %d" % kv for kv in pw.items() if kv[1]) or "none")
    # 5 springs
    springs = {}
    if settle is not None and t_stop is not None:
        D2 = Dump(settle)
        for ch in chains_of(D2.names):
            st = spring_stats(tip_angle_parent(D2, ch, t_stop), D2.t, t_stop, (design or {}).get(ch))
            springs[ch] = st
            if (design or {}).get(ch) and st["freq_hz"] is None:
                sh.check("motion.spring_freq_err", None, label="%s frequency error" % ch,
                         note="no swing through rest after the stop (fewer than two crossings): over-damped or creeping")
            if "freq_err" in st:
                sh.check("motion.spring_freq_err", st["freq_err"], label="%s frequency error" % ch,
                         note="%.3f Hz vs design %.3f (zero crossings, half periods %s s; extrema say %s)" % (
                             st["freq_hz"], design[ch], st["half_periods_s"],
                             "-" if st["freq_hz_extrema"] is None else "%.3f" % st["freq_hz_extrema"]))
            sh.check("motion.settle_half_swings", st["half_swings_to_settle"], label="%s half swings to settle" % ch,
                     note="first swing %.1f deg" % st["first_swing_deg"])
            if st["residual_deg_after_1s"] is not None:
                sh.check("motion.residual_deg", st["residual_deg_after_1s"], label="%s residual 1 s after stop (deg)" % ch)
    sh.data.update({"contacts": cont, "pops": pp, "penetrations": pen, "penetrations_windows": pen_w,
                    "springs": springs, "fps": D.fps})
    return sh


def main(argv=None):
    ap = argparse.ArgumentParser(prog="judge motion")
    ap.add_argument("dump")
    ap.add_argument("--out", required=True)
    ap.add_argument("--settle-dump", default="")
    ap.add_argument("--t-stop", type=float, default=None)
    ap.add_argument("--design", action="append", default=[], help="chain=Hz")
    ap.add_argument("--window", action="append", default=[], help="t0,t1: also count penetrations in this window "
                    "(charmotion counts run 2.3,3.9 and jump 3.9,4.95 on the keyed sequence)")
    a = ap.parse_args(argv)
    js = F.load_dump(a.dump)
    settle = F.load_dump(a.settle_dump) if a.settle_dump else None
    design = {k: float(v) for k, v in (d.split("=") for d in a.design)}
    windows = [tuple(float(v) for v in w.split(",")) for w in a.window]
    sh = analyse(js, a.dump.split("/")[-1], settle, a.t_stop, design, windows)
    jpg, _ = sh.write(a.out)
    for c in sh.checks:
        print("%-5s %-44s %s  %s" % ({True: "PASS", False: "FAIL", None: "n/a"}[c["pass"]], c["label"], S.fmt(c["value"]), c["note"]))
    print(jpg)
    return 0 if sh.passed else 1
