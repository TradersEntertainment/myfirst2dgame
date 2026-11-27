"""python -m judge strip (--images GLOB | --video FILE | --dump CORE_DUMP) --dt S [--n 12] --out PREFIX
   [--t0 S --t1 S] [--max-w 640] [--track name=x,y;x,y;... (pixel tracks for pictures)]"""
import argparse

import numpy as np

from . import frames as F
from . import strip as ST


def main(argv=None):
    ap = argparse.ArgumentParser(prog="judge strip")
    g = ap.add_mutually_exclusive_group(required=True)
    g.add_argument("--images")
    g.add_argument("--video")
    g.add_argument("--dump")
    ap.add_argument("--dt", type=float, required=True)
    ap.add_argument("--n", type=int, default=12)
    ap.add_argument("--t0", type=float, default=0.0)
    ap.add_argument("--t1", type=float, default=None)
    ap.add_argument("--max-w", type=int, default=640)
    ap.add_argument("--title", default="Strip")
    ap.add_argument("--out", required=True)
    a = ap.parse_args(argv)
    if a.images:
        clip = F.from_images(a.images, a.dt, a.max_w)
    elif a.video:
        clip = F.from_video(a.video, a.dt, a.max_w, a.t0, a.t1)
    else:
        clip = F.from_dump(a.dump, a.dt, a.t0, a.t1)
    sh = ST.strip_sheet(clip, a.title, n=a.n)
    jpg, _ = sh.write(a.out)
    print(jpg)
    return 0
