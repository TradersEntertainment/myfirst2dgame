"""Builds the PROTOTYPE st_motion_dump_v2 (scratch only): the core's st_anim.cpp with step_springs replaced
by springs_v2_body.cpp.in (every feature off unless CHARMOTION_PROTO names a switch file).

    python proto_build.py <out_bin>
"""
import os
import re
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = "/home/user/myfirst2dgame"
CORE = os.path.join(REPO, "Sunturn", "Source", "Sunturn", "Core")


def main():
    out = sys.argv[1]
    src = open(os.path.join(CORE, "st_anim.cpp")).read()
    a = src.index("void Puppet::step_springs(float dt, Vec3 wind) {")
    b = src.index("void Puppet::solve_world()")
    body = open(os.path.join(HERE, "springs_v2_body.cpp.in")).read()
    patched = src[:a] + body + src[b:]
    patched = patched.replace('#include "st_anim.h"', '#include "st_anim.h"\n#include <cstdio>\n#include <cstdlib>', 1)
    pdir = os.path.join(os.path.dirname(out), "patched")
    os.makedirs(pdir, exist_ok=True)
    pf = os.path.join(pdir, "st_anim_v2.cpp")
    open(pf, "w").write(patched)
    flags = ["-std=c++20", "-O2", "-fno-exceptions", "-fno-rtti", "-Wall", "-I" + CORE]
    srcs = [os.path.join(CORE, f) for f in ("st_rig.cpp", "st_math.cpp", "st_json.cpp", "st_str.cpp", "st_log.cpp", "st_curve.cpp")]
    tool = os.environ.get("DUMP_TOOL_SRC", os.path.join(REPO, "native", "tools", "st_motion_dump.cpp"))
    subprocess.run(["nice", "-n", "10", "g++"] + flags + [tool, pf] + srcs + ["-o", out], check=True)
    print(out)


if __name__ == "__main__":
    main()
