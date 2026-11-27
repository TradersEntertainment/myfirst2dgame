"""One command for the whole chain, on the draft or on another rigged figure with the same 80 joints.

    cd pipeline && /opt/sunturn/venv/bin/python -m charmotion.build_all            # the draft (lale_draft)
    ... -m charmotion.build_all --source pipeline/_explore/lale_round1/<id>/rigged_export.glb --tag <id>
    ... -m charmotion.build_all --stages rig,bake,dumps,measure          # without pictures / film
    stages: tools rig bake dumps measure pictures film engine  (default: all but film)

tools    builds st_motion_dump (make target; if the core does not build at that moment because another
         agent is mid-edit, compiles the tool against the few core files it needs into the scratch
         folder) and the PROTOTYPE copy with the 1-line spring-limit fix (scratch only, never the core)
rig      build_rig.py: figure -> metres/facing, our joints, meshes, skirt weights, GLB/FBX, rigs/<id>.json
bake     bake.py: pose files + specs/<id>_clips.json -> clips/<id>.json
dumps    sequence.py + proto.py: the test sequence on the core (springs / keyed), on the prototype-fixed
         copy, and with the capsule push-out
measure  measure.py -> previews/character/motion/lale_motion_measurements.json
pictures render.py deliver: skeleton, weights, before/after, coat length, variants, strips, ghosts, slow-mo
film     render.py film (night, 960x540) + the run loop (gif) ; slow: about 20-40 min on this machine
engine   engine_dump.py: the compact engine-side dump for the PC round
"""
import argparse
import os
import shutil
import subprocess
import sys
import time

from . import common

PY = sys.executable


def sh(cmd, **kw):
    print("[build_all] $", " ".join(cmd), flush=True)
    t = time.time()
    subprocess.run(["nice", "-n", "10"] + cmd, check=True, cwd=common.PIPELINE, **kw)
    print("[build_all]   %.0f s" % (time.time() - t), flush=True)


def tools():
    native = common.NATIVE
    core = os.path.join(common.REPO, "Sunturn", "Source", "Sunturn", "Core")
    flags = ["-std=c++20", "-O2", "-fno-exceptions", "-fno-rtti", "-Wall", "-Wextra", "-Wpedantic", "-Wshadow", "-Wconversion",
             "-Wsign-conversion", "-Wfloat-conversion", "-Wdouble-promotion", "-Werror", "-I" + core]
    srcs = [os.path.join(core, f) for f in ("st_rig.cpp", "st_math.cpp", "st_json.cpp", "st_str.cpp", "st_log.cpp", "st_curve.cpp")]
    tool = os.path.join(native, "tools", "st_motion_dump.cpp")
    os.makedirs(os.path.join(common.SCRATCH, "bin"), exist_ok=True)
    r = subprocess.run(["nice", "-n", "10", "make", "-C", native, "JOBS=2", "build/st_motion_dump"], capture_output=True, text=True)
    if r.returncode != 0:
        print("[build_all] make failed (core mid-edit elsewhere?); building the tool alone into the scratch folder", flush=True)
        subprocess.run(["nice", "-n", "10", "g++"] + flags + [tool, os.path.join(core, "st_anim.cpp")] + srcs +
                       ["-o", os.path.join(common.SCRATCH, "bin", "st_motion_dump")], check=True)
    # PROTOTYPE: a copy of st_anim.cpp with the limit clamp damping velocity RELATIVE to the target
    src = open(os.path.join(core, "st_anim.cpp")).read()
    old = "                s.v *= 0.5f;"
    if old not in src:
        print("[build_all] the core's limit clamp changed: prototype copy not built", flush=True)
        return
    fixed = src.replace(old, "                s.v = target_vel + (s.v - target_vel) * 0.5f;  // charmotion PROTOTYPE FIX")
    pdir = os.path.join(common.SCRATCH, "patched")
    os.makedirs(pdir, exist_ok=True)
    pf = os.path.join(pdir, "st_anim_fix.cpp")
    with open(pf, "w") as f:
        f.write(fixed)
    subprocess.run(["nice", "-n", "10", "g++"] + flags + [tool, pf] + srcs + ["-o", os.path.join(common.SCRATCH, "bin", "st_motion_dump_fix")], check=True)


def main(argv=None):
    ap = argparse.ArgumentParser()
    ap.add_argument("--source", default="")
    ap.add_argument("--tag", default="")
    ap.add_argument("--stages", default="tools,rig,bake,dumps,measure,pictures,engine")
    args = ap.parse_args(argv)
    stages = args.stages.split(",")
    tag = ["--tag", args.tag] if args.tag else []
    W = common.work_dir(args.tag)  # dumps and the build scene; the tools stay in the base scratch bin/
    t0 = time.time()
    if "tools" in stages:
        tools()
    if "rig" in stages:
        sh([PY, "-m", "charmotion.build_rig"] + (["--source", args.source] if args.source else []) + tag)
    if "bake" in stages:
        sh([PY, "-m", "charmotion.bake"] + tag)
    if "dumps" in stages:
        fix = os.path.join(common.SCRATCH, "bin", "st_motion_dump_fix")
        for v in ("springs", "keyed"):
            sh([PY, "-m", "charmotion.sequence", "--variant", v, "--out", os.path.join(W, "d_core_%s.json" % v)] + tag)
            if os.path.exists(fix):
                sh([PY, "-m", "charmotion.sequence", "--variant", v, "--tool", fix, "--out", os.path.join(W, "d_fix_%s.json" % v)] + tag)
                sh([PY, "-m", "charmotion.proto", "--dump", os.path.join(W, "d_fix_%s.json" % v), "--out", os.path.join(W, "d_fix_%s_proto.json" % v)])
        if os.path.exists(fix):  # the engine round plays this one at 60 Hz
            sh([PY, "-m", "charmotion.sequence", "--variant", "keyed", "--fps", "60", "--tool", fix,
                "--out", os.path.join(W, "d60_fix_keyed.json")] + tag)
            sh([PY, "-m", "charmotion.proto", "--dump", os.path.join(W, "d60_fix_keyed.json"), "--out", os.path.join(W, "d60_fix_keyed_proto.json")])
    if "measure" in stages:
        sh([PY, "-m", "charmotion.measure"] + tag)
    if "pictures" in stages:
        sh([PY, "-m", "charmotion.render", "deliver", "--name", "pictures,beforeafter,hem,variants,clips,ghost,slowmo"] + tag)
    if "film" in stages:
        sh([PY, "-m", "charmotion.film"] + tag)
    if "engine" in stages:
        sh([PY, "-m", "charmotion.engine_dump", "--dump", os.path.join(W, "d60_fix_keyed_proto.json")] + tag)
    print("[build_all] done in %.0f s" % (time.time() - t0))


if __name__ == "__main__":
    main()
