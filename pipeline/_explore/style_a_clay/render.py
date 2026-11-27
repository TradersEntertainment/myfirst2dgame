"""Render entry point for the clay & gouache style prototype.

usage: /opt/sunturn/venv/bin/python render.py <mood|closeup> [--res 1600x900] [--samples N]
                                               [--painterly] [--out DIR] [--tag NAME]
moods: dawn, night, noon; 'closeup' = 5 m wide shot of Lale & Lokum in dawn light.
"""
import argparse
import os
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)

import bpy  # noqa: E402

from clay import scene as S  # noqa: E402

OUT = "/home/user/myfirst2dgame/previews/_explore/style_a_clay"


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("shot")
    ap.add_argument("--res", default="1600x900")
    ap.add_argument("--samples", type=int, default=0)
    ap.add_argument("--painterly", action="store_true")
    ap.add_argument("--out", default=OUT)
    ap.add_argument("--tag", default="")
    ap.add_argument("--save-blend", action="store_true")
    a = ap.parse_args(sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else sys.argv[1:])
    t0 = time.time()
    res = tuple(int(v) for v in a.res.split("x"))
    mood = "dawn" if a.shot == "closeup" else a.shot
    m = S.build_scene(mood)
    S.setup_render(res, a.samples or m["samples"])
    if a.shot == "closeup":
        # ~5 m wide at the characters' plane, same height logic, focus on them
        lx = (S.LAYOUT["lale"][0] + S.LAYOUT["lokum"][0]) / 2
        fov = 24.7
        S.game_camera(cx=lx, dist=6.45, height=1.25, aim_h=0.62, fov_y=fov, aperture=0.08, focus_y=-0.2)
    name = a.tag or a.shot
    os.makedirs(a.out, exist_ok=True)
    out = os.path.join(a.out, name + ".png")
    pnt = os.path.join(a.out, name + "_painterly.png") if a.painterly else None
    if a.save_blend:
        bpy.ops.wm.save_as_mainfile(filepath=os.path.join(S.SCRATCH, name + ".blend"))
    S.render_and_post(m, out, painterly=pnt, tag=name)
    print("[total] %.1fs" % (time.time() - t0))


if __name__ == "__main__":
    main()
