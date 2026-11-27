"""Parallax test: the layers as plates on their own relief (each pixel keeps its W position, as the
engine's plate-on-relief mesh would), re-projected for a camera moved along the street.  Pixels the
moved camera needs but no plate holds are tears; they are counted and painted magenta."""
import math

import numpy as np
from scipy import ndimage

from .build import Cam


def warp_layer(rgba, pos, cam_src, cam_dst):
    h, w = cam_dst.h, cam_dst.w0
    out = np.zeros((h, w, 4))
    zb = np.full((h, w), np.inf)
    a = rgba[..., 3]
    m = a > 0.02
    if not m.any():
        return out
    P = pos[m]
    px, py, z, d = cam_dst.project(P)
    ix = np.round(px).astype(int)
    iy = np.round(py).astype(int)
    ok = (z > 0) & (ix >= 0) & (ix < w) & (iy >= 0) & (iy < h)
    vals = rgba[m][ok]
    ix, iy, d = ix[ok], iy[ok], d[ok]
    order = np.argsort(-d)                      # far first, near overwrite
    out[iy[order], ix[order]] = vals[order]
    return out


def warp_all(res, deltas, along=None):
    cam = res['cam']
    r = cam.r if along is None else np.asarray(along, float)
    frames, holes = [], []
    for dlt in deltas:
        spec = dict(pos_W=list(cam.pos + r * dlt), yaw=cam.yaw, pitch=cam.pitch, vfov=cam.vfov, aspect=cam.aspect)
        cd = Cam(spec, cam.w0)
        acc = np.zeros((cd.h, cd.w0, 3))
        cover = np.zeros((cd.h, cd.w0))
        raw_cover = np.zeros((cd.h, cd.w0))
        for lid, rgba in res['layers']:
            if lid == 'sky':
                acc = rgba[:, :cd.w0, :3].copy()
                continue
            pos = res['pos'].get(lid)
            if pos is None:
                continue
            wl = warp_layer(rgba, pos, cam, cd)
            # one-pixel splats leave pinholes where the moved view magnifies: close them, and call
            # 'tear' only what a 2-px closing cannot explain (real disocclusion or missing plate)
            aa = wl[..., 3]
            filled = ndimage.grey_closing(aa, size=(2, 2))
            grow = (filled > 0.5) & (aa <= 0.02)
            if grow.any():
                for k in range(4):
                    ch = ndimage.grey_closing(wl[..., k], size=(2, 2))
                    wl[..., k] = np.where(grow, ch, wl[..., k])
            a = wl[..., 3:4]
            acc = acc * (1 - a) + wl[..., :3]
            cover = cover * (1 - a[..., 0]) + a[..., 0]
        land = cover > 0.5
        closed = ndimage.binary_closing(land, structure=np.ones((5, 5)))
        tear = closed & ~land
        # missing plate at the frame edge: columns where land stops above where it was at delta 0
        frames.append(acc)
        holes.append(tear.astype(float))
    return frames, holes
