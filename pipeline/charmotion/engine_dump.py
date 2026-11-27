"""The compact engine-side form of a core dump, for the PC round (docs/handoff/briefs/lale_motion_pc_round.md).

    python -m charmotion.engine_dump --dump d60.json [--out pipeline/_explore/lale/motion/lale_motion_test_01.engine.json]

Conversion done HERE, with exactly st_coords.h's functions (re-stated in qmath.s_to_ue_*):
  to_ue_pos(s)  = 100 * (s.x, -s.z, s.y)      centimetres
  to_ue_quat(q) = (q.x, -q.z, q.y, q.w)
Per frame: the actor (= the core's puppet root) location and rotation in UE axes, and per bone the
PARENT-RELATIVE translation (cm) and rotation in UE axes, in the core's joint frames (whose rest
rotation is identity: at rest every joint frame is aligned with the component axes). The engine bone
frames of the imported FBX differ from these by a constant per-bone rotation; the brief gives the
one-line conjugation that maps them (local_engine = (Rp^-1 * q * Rb, Rp^-1 * p), Rb = the bone's
component-space reference rotation).
"""
import argparse
import json
import os

import numpy as np

from . import common
from . import qmath as Q


def main(argv=None):
    ap = argparse.ArgumentParser()
    ap.add_argument("--dump", required=True)
    ap.add_argument("--tag", default="")
    ap.add_argument("--out", default="")
    args = ap.parse_args(argv)
    spec = common.load_spec()
    out = args.out or os.path.join(common.repo_path(spec["out_dir"]), args.tag, "lale_motion_test_01.engine.json")
    js = json.load(open(args.dump))
    rig = json.load(open(common.rig_path(spec, args.tag)))
    names = [j["name"] for j in js["joints"]]
    parents = [j["parent"] for j in js["joints"]]
    yaw_q = Q.qyaw(float(js["yaw"]))
    frames = []
    for s in js["samples"]:
        loc = Q.s_to_ue_pos(np.array(s["root"]))
        L = np.array(s["l"])
        row = []
        for i in range(len(names)):
            p = Q.s_to_ue_pos(L[i, :3])
            q = Q.s_to_ue_quat(Q.qnorm(L[i, 3:7]))
            row += [round(float(x), 3) for x in p] + [round(float(x), 5) for x in q]
        frames.append({"t": round(s["t"], 4), "clip": s["clip"], "frozen": s.get("frozen", False),
                       "events": s["events"], "actor": [round(float(x), 2) for x in loc], "bones": row})
    # reference: rest local translation of every joint in UE cm (what the FBX's ref pose must match)
    rest = {j["name"]: Q.s_to_ue_pos(np.array(j["pos"])) for j in rig["joints"]}
    doc = {
        "format": "sunturn-engine-pose/1",
        "about": "Lale motion test 01, played by the Sunturn core (st_motion_dump) on rigs/lale_draft.json + clips/lale_draft.json. "
                 "Per frame: actor location (cm, UE axes) and per bone parent-relative [tx, ty, tz, qx, qy, qz, qw] in UE axes, in the "
                 "core's joint frames (identity rest rotation). See docs/handoff/briefs/lale_motion_pc_round.md.",
        "source_dump": os.path.basename(args.dump),
        "prototype": js.get("prototype", []),
        "fps": js["fps"],
        "frame_count": len(frames),
        "conversion": "ue_pos = 100 * (x, -z, y); ue_quat = (qx, -qz, qy, qw) (st_coords.h to_ue_pos / to_ue_quat)",
        "actor_rotation": [round(float(x), 6) for x in Q.s_to_ue_quat(yaw_q)],
        "actor_yaw_deg_ue": -float(js["yaw"]),
        "facing": "she runs toward screen right = scene +X = UE +X; camera looks along UE +Y (scene +Z)",
        "bones": names,
        "parents": parents,
        "rest_local_cm": [[round(float(x), 3) for x in rest[n]] for n in names],
        "frames": frames,
    }
    os.makedirs(os.path.dirname(out), exist_ok=True)
    with open(out, "w") as f:
        json.dump(doc, f, separators=(",", ":"))
    print("[engine_dump]", out, os.path.getsize(out) // 1024, "KiB,", len(frames), "frames,", len(names), "bones")


if __name__ == "__main__":
    main()
