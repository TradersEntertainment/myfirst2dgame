"""The film: the test sequence from the game's camera at night (and the run loop as a gif).

    python -m charmotion.film [--dump d_fix_keyed_proto.json] [--res 960x540] [--samples 16] [--day]

Every frame is posed from the core's dump (render.Poser); nothing is animated in Blender. The caption
bar says what is core and what is prototype.
"""
import argparse
import os
import sys

import numpy as np
from PIL import Image

from . import common
from . import render as R

LABEL = "CORE: clips fades sync lean breath springs | PROTOTYPE: limit fix + push-out | cloth keyed+springs"


def captions_for(dump):
    def cap(t):
        i = dump.index(t)
        s = dump.samples[i]
        return "%5.2fs  %-16s %4.1f m/s%s   %s" % (t, s["clip"], s["speed"], "  HIT-STOP" if s.get("frozen") else "", LABEL)
    return cap


def main(argv=None):
    ap = argparse.ArgumentParser()
    ap.add_argument("--tag", default="")
    ap.add_argument("--dump", default="")
    ap.add_argument("--res", default="960x540")
    ap.add_argument("--samples", type=int, default=16)
    ap.add_argument("--day", action="store_true")
    ap.add_argument("--height", type=float, default=0.3)
    ap.add_argument("--max-frames", type=int, default=205)
    ap.add_argument("--gif-only", action="store_true")
    ap.add_argument("--no-gif", action="store_true")
    ap.add_argument("--t0", type=float, default=0.0)
    ap.add_argument("--t1", type=float, default=-1)
    args = ap.parse_args(argv)
    if args.tag:
        common.SCRATCH = common.work_dir(args.tag)
    dpath = args.dump or os.path.join(common.SCRATCH, "d_fix_keyed_proto.json")
    arm = R.open_build(args.tag)
    R.set_visibility()
    dump = R.Dump(dpath)
    poser = R.Poser(arm, dump.names)
    R.load_seq_times(common.SCRATCH)
    out_dir = os.path.join(common.PREVIEWS, args.tag) if args.tag else common.PREVIEWS
    os.makedirs(out_dir, exist_ok=True)
    res = tuple(int(x) for x in args.res.split("x"))
    name = "day" if args.day else "night"
    if not args.gif_only:
        t1 = args.t1 if args.t1 > 0 else float(dump.t[-1])
        fdir, n = R.film(dump, poser, out_dir, name, res=res, samples=args.samples, height_frac=args.height, t0=args.t0, t1=t1,
                         day=args.day, captions=captions_for(dump), max_frames=args.max_frames)
        mp4 = os.path.join(out_dir, "lale_motion_test_01%s.mp4" % ("_day" if args.day else ""))
        R.encode(fdir, mp4)
        print("[film]", mp4)
    if args.no_gif:
        return
    # run loop: one cycle of the steady run, small, looping gif
    a = R.SEQ_TIMES["run1"][0] + 0.7
    fdir, n = R.film(dump, poser, out_dir, "runloop_day" if args.day else "runloop", res=(480, 270), samples=12, height_frac=0.42, t0=a, t1=a + 0.7,
                     day=args.day, max_frames=17)
    frames = [Image.open(os.path.join(fdir, "f%04d.png" % k)).convert("P", palette=Image.ADAPTIVE, colors=128) for k in range(n)]
    gif = os.path.join(out_dir, "lale_run_loop%s.gif" % ("_day" if args.day else ""))
    frames[0].save(gif, save_all=True, append_images=frames[1:], duration=int(1000 / 24), loop=0, disposal=2)
    print("[film]", gif)


if __name__ == "__main__":
    main(sys.argv[1:])
