"""Spring lab (lale-body part B). Writes a v2 rig (the draft's joints with a spring table), plays the tests on a
st_motion_dump build (core or the scratch PROTOTYPE st_motion_dump_v2 with a switch file) and reads every
number with the judge kit's own functions (pipeline/judge/motion.py), never a private meter.

    python springlab.py config.json [--tag NAME] [--tests step,steady,seq,parity] [--clips lale_draft|lale_v2]

config.json: {"springs": {chain: {stiffness, damping, gravity, wind, limit}}, "proto": "<switch text>" | null,
              "tool": "core" | "v2", "drag_hack": 0 or 1}
"""
import argparse
import gzip
import json
import os
import subprocess
import sys

import numpy as np

REPO = "/home/user/myfirst2dgame"
sys.path.insert(0, os.path.join(REPO, "pipeline"))
from judge import motion as JM  # noqa: E402

JM.CHAIN_PREFIX = tuple(JM.CHAIN_PREFIX) + ("astro", "watch")
JM.CHAIN_PARENT.setdefault("astro", "pelvis")
JM.CHAIN_PARENT.setdefault("watch", "spine_05")
_chains_of = JM.chains_of


def _chains_with_watch(names):
    out = _chains_of(names)
    if "watch" in names:
        out["watch"] = ["watch"]
    return out


JM.chains_of = _chains_with_watch

LB = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
DATA_SRC = os.path.join(REPO, "Sunturn", "Content", "Sunturn", "Data")
TOOLS = {"core": os.path.join(REPO, "native", "build", "st_motion_dump"), "v2": os.path.join(LB, "bin", "st_motion_dump_v2"), "v2x": os.path.join(LB, "bin", "st_motion_dump_v2x")}
DESIGN = {"braid": 0.9, "strand_l": 2.2, "strand_r": 2.2, "coat_fl": 1.2, "coat_fr": 1.2, "coat_bl": 1.4, "coat_br": 1.4,
          "astro": 1.6, "watch": 3.0, "bag": 1.0}
STEP = "idle 1.0 speed=0\nidle 0.6 speed=2 accel=30 sync=0\nidle 3.0 speed=0 accel=30 sync=0\n"
T_STOP = 1.67
STEADY = "idle 4.0 speed=1.4 accel=30 sync=0\n"


def write_data(cfg, tag, clips_src):
    d = os.path.join(LB, "data", tag)
    os.makedirs(os.path.join(d, "rigs"), exist_ok=True)
    os.makedirs(os.path.join(d, "clips"), exist_ok=True)
    rig = json.load(open(os.path.join(DATA_SRC, "rigs", "lale_draft.json")))
    rig["id"] = "lale_v2"
    rig["clips"] = "lale_v2"
    for s in rig["springs"]:
        c = cfg["springs"].get(s["name"])
        if c:
            for k in ("stiffness", "damping", "gravity", "wind", "limit"):
                if k in c:
                    s[k] = c[k]
    keep = cfg.get("chains")
    if keep is not None:
        rig["springs"] = [s for s in rig["springs"] if s["name"] in keep]
    json.dump(rig, open(os.path.join(d, "rigs", "lale_v2.json"), "w"), indent=1)
    src = clips_src or os.path.join(DATA_SRC, "clips", "lale_draft.json")
    txt = open(src).read()
    txt = txt.replace('"id": "lale_draft", "rig": "lale_draft"', '"id": "lale_v2", "rig": "lale_v2"', 1)
    open(os.path.join(d, "clips", "lale_v2.json"), "w").write(txt)
    return d


def dump(cfg, data, script, out, fps=120, wind="0,0,0", drag=None, gust=0.0):
    sp = out + ".txt"
    open(sp, "w").write(script)
    env = dict(os.environ)
    env.pop("CHARMOTION_PROTO", None)
    if cfg.get("proto"):
        pf = out + ".proto"
        open(pf, "w").write(cfg["proto"])
        env["CHARMOTION_PROTO"] = pf
    if drag is None:
        drag = cfg.get("drag_hack", 0)
    cmd = ["nice", "-n", "10", TOOLS[cfg.get("tool", "v2")], "--rig", "lale_v2", "--script", sp, "--fps", str(fps), "--yaw", "90",
           "--x0", "-6", "--drag", str(drag), "--wind", wind, "--data", data, "--out", out]
    if gust:
        cmd[-2:-2] = ["--gust", str(gust)]   # the scratch dump tool only (st_motion_dump_exact.cpp)
    r = subprocess.run(cmd, capture_output=True, text=True, env=env)
    if r.returncode == 2:
        raise SystemExit(r.stderr)
    return json.load(open(out))


def springs_report(js):
    D = JM.Dump(js)
    out = {}
    for ch in JM.chains_of(D.names):
        st = JM.spring_stats(JM.tip_angle_parent(D, ch, T_STOP), D.t, T_STOP, DESIGN.get(ch))
        out[ch] = {k: (round(v, 3) if isinstance(v, float) else v) for k, v in st.items()}
    return out


def steady_lean(js):
    D = JM.Dump(js)
    out = {}
    for ch in JM.chains_of(D.names):
        sig = JM.tip_angle_parent(D, ch, 0.0)
        out[ch] = round(float(sig[len(sig) // 2:].mean() - sig[0]), 2)
    return out


def bone_dirs(js, t):
    """Every chain bone's world direction (unit vector of its -Y axis) sampled at times t (linear, renormalised)."""
    D = JM.Dump(js)
    res = {}
    for ch, names in JM.chains_of(D.names).items():
        for n in names:
            i = D.idx[n]
            d = np.array([JM.qrot(D.J[s, i, 3:7], np.array([0, -1.0, 0.0])) for s in range(len(D.t))])
            v = np.stack([np.interp(t, D.t, d[:, k]) for k in range(3)], 1)
            res[n] = v / np.linalg.norm(v, axis=1, keepdims=True)
    return res


PARITY = "idle 0.5 speed=0\nidle 1.0 speed=2 accel=5 sync=0\nidle 2.0 speed=0 accel=5 sync=0\n"


def parity(cfg, data, script, wd, fps_list=(30, 60, 144), ref=240):
    """Same input at several frame rates: the worst angle between the same chain bone at the same time, against a
    240 fps reference (directions interpolated linearly between samples)."""
    jr = dump(cfg, data, script, os.path.join(wd, "par_%d.json" % ref), fps=ref, wind="-0.6,0,0")
    t_end = jr["samples"][-1]["t"]
    out = {}
    for f in fps_list:
        jf = dump(cfg, data, script, os.path.join(wd, "par_%d.json" % f), fps=f, wind="-0.6,0,0")
        tt = np.array([s["t"] for s in jf["samples"]])
        tt = tt[(tt > 0.1) & (tt < t_end - 0.05)]
        a = bone_dirs(jr, tt)
        b = bone_dirs(jf, tt)
        worst = (0.0, "", 0.0)
        for n in a:
            dd = np.degrees(np.arccos(np.clip(np.sum(a[n] * b[n], 1), -1, 1)))
            if dd.max() > worst[0]:
                worst = (float(dd.max()), n, float(tt[int(dd.argmax())]))
        out[str(f)] = {"worst_deg": round(worst[0], 2), "bone": worst[1], "t": round(worst[2], 3)}
    return out


def main(argv=None):
    ap = argparse.ArgumentParser()
    ap.add_argument("config")
    ap.add_argument("--tag", default="")
    ap.add_argument("--tests", default="step,steady")
    ap.add_argument("--clips", default="")
    ap.add_argument("--seq-script", default="")
    ap.add_argument("--out", default="")
    a = ap.parse_args(argv)
    cfg = json.load(open(a.config))
    tag = a.tag or os.path.splitext(os.path.basename(a.config))[0]
    wd = os.path.join(LB, "dumps", tag)
    os.makedirs(wd, exist_ok=True)
    data = write_data(cfg, tag, a.clips or None)
    rep = {"config": a.config, "tool": cfg.get("tool", "v2"), "proto": cfg.get("proto")}
    tests = a.tests.split(",")
    if "step" in tests:
        js = dump(cfg, data, STEP, os.path.join(wd, "step.json"))
        rep["step"] = springs_report(js)
    if "steady" in tests:
        js = dump(cfg, data, STEADY, os.path.join(wd, "steady.json"))
        rep["steady_lean_1p4"] = steady_lean(js)
    if "seq" in tests and a.seq_script:
        js = dump(cfg, data, open(a.seq_script).read(), os.path.join(wd, "seq.json"), wind="-0.6,0,0")
        D = JM.Dump(js)
        rep["seq_penetrations"] = JM.penetrations(D)
    if "parity" in tests:
        rep["parity_vs_240"] = parity(cfg, data, PARITY, wd)
    s = json.dumps(rep, indent=1)
    if a.out:
        open(a.out, "w").write(s)
    print(s)


if __name__ == "__main__":
    main()
