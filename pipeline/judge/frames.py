"""Loading frames at a fixed dt from (a) an image sequence, (b) a video, (c) a core motion dump.

Every loader returns a Clip: frames (list of HxWx3 float arrays in 0..1, sRGB), dt (s), t (s per frame),
and optional masks (list of HxW bool: the figure), points ({name: (N, 2) pixel coords}) and events
([(t, label)]). Scratch files go under /tmp/sunturn-judge/.
"""
import glob
import json
import os
import shutil
import subprocess
import tempfile

import numpy as np
from PIL import Image, ImageDraw

SCRATCH = os.environ.get("SUNTURN_JUDGE_SCRATCH", "/tmp/sunturn-judge")


class Clip:
    def __init__(self, frames, dt, t=None, masks=None, points=None, events=None, source=""):
        self.frames = frames
        self.dt = float(dt)
        self.t = np.arange(len(frames)) * self.dt if t is None else np.asarray(t, float)
        self.masks = masks
        self.points = points or {}
        self.events = events or []
        self.source = source

    def __len__(self):
        return len(self.frames)

    def pick(self, n):
        """n frames evenly spaced (by index) -> new Clip with the same dt semantics per pick."""
        n = min(n, len(self))
        idx = np.round(np.linspace(0, len(self) - 1, n)).astype(int)
        return self.subset(idx)

    def subset(self, idx):
        idx = list(idx)
        return Clip([self.frames[i] for i in idx], self.dt * (idx[1] - idx[0] if len(idx) > 1 else 1),
                    t=self.t[idx], masks=None if self.masks is None else [self.masks[i] for i in idx],
                    points={k: v[idx] for k, v in self.points.items()}, events=self.events, source=self.source)


def load_image(p, max_w=None):
    im = Image.open(p).convert("RGB")
    if max_w and im.width > max_w:
        im = im.resize((max_w, int(round(im.height * max_w / im.width))), Image.LANCZOS)
    return np.asarray(im, np.float32) / 255.0


def from_images(pattern_or_list, dt, max_w=None):
    """RGBA frames (a render with film transparency) give exact figure masks from their alpha."""
    files = sorted(glob.glob(pattern_or_list)) if isinstance(pattern_or_list, str) else list(pattern_or_list)
    if not files:
        raise FileNotFoundError("no frames match %r" % (pattern_or_list,))
    frames, masks = [], []
    for f in files:
        im = Image.open(f)
        if max_w and im.width > max_w:
            im = im.resize((max_w, int(round(im.height * max_w / im.width))), Image.LANCZOS)
        if im.mode == "RGBA":
            masks.append(np.asarray(im)[..., 3] > 127)
        frames.append(np.asarray(im.convert("RGB"), np.float32) / 255.0)
    return Clip(frames, dt, masks=masks if len(masks) == len(frames) else None, source=str(pattern_or_list))


def from_video(path, dt, max_w=640, t0=0.0, t1=None):
    """Samples the video at 1/dt frames per second with ffmpeg (nice, two threads)."""
    os.makedirs(SCRATCH, exist_ok=True)
    tmp = tempfile.mkdtemp(prefix="vid_", dir=SCRATCH)
    try:
        cmd = ["nice", "-n", "10", "ffmpeg", "-v", "error", "-threads", "2", "-ss", str(t0)]
        if t1 is not None:
            cmd += ["-t", str(t1 - t0)]
        cmd += ["-i", path, "-vf", "fps=%.6f,scale=%d:-2" % (1.0 / dt, max_w), os.path.join(tmp, "%05d.png")]
        subprocess.run(cmd, check=True)
        c = from_images(os.path.join(tmp, "*.png"), dt)
        c.t = t0 + c.t
        c.source = path
        return c
    finally:
        shutil.rmtree(tmp, ignore_errors=True)


# ---------------------------------------------------------------- core motion dumps (st_motion_dump)

# body widths (m) of the drawn silhouette per bone family; anything not listed draws at 0.05 m
BONE_W = {"pelvis": 0.30, "spine": 0.30, "neck": 0.10, "head": 0.10, "clavicle": 0.10, "upperarm": 0.09,
          "lowerarm": 0.07, "hand": 0.06, "thigh": 0.15, "calf": 0.10, "foot": 0.08, "ball": 0.06,
          "coat": 0.10, "braid": 0.04, "strand": 0.02, "bag": 0.10, "pole": 0.03}
SKIP = ("index", "middle", "ring", "pinky", "thumb", "twist", "root", "ik_")


def _family(name):
    for k in BONE_W:
        if name.startswith(k):
            return k
    return None


def load_dump(path_or_obj):
    if isinstance(path_or_obj, dict):
        return path_or_obj
    if str(path_or_obj).endswith(".gz"):
        import gzip
        with gzip.open(path_or_obj, "rt") as f:
            return json.load(f)
    with open(path_or_obj) as f:
        return json.load(f)


def joint_positions(js):
    """(N, J, 3) world positions and the joint names."""
    names = [j["name"] for j in js["joints"]]
    P = np.array([[jj[:3] for jj in s["j"]] for s in js["samples"]], float)
    return P, names


def draw_pose(P, names, parents, size, px_per_m, origin, fill=(255, 255, 255), bg=(0, 0, 0)):
    """Side view (+X right, +Y up) silhouette of one pose -> uint8 RGB array."""
    W, H = size
    im = Image.new("RGB", (W, H), bg)
    d = ImageDraw.Draw(im)
    ox, oy = origin
    for j, p in enumerate(parents):
        if p < 0:
            continue
        n = names[j]
        if n.startswith(SKIP) or names[p] == "root":
            continue
        fam = _family(n) or _family(names[p])
        w = BONE_W.get(fam, 0.05)
        a, b = P[p], P[j]
        xa, ya = ox + a[0] * px_per_m, oy - a[1] * px_per_m
        xb, yb = ox + b[0] * px_per_m, oy - b[1] * px_per_m
        r = max(1, w * px_per_m / 2)
        d.line([(xa, ya), (xb, yb)], fill=fill, width=max(1, int(round(2 * r))))
        d.ellipse([xb - r, yb - r, xb + r, yb + r], fill=fill)
    if "head" in names:
        h = P[names.index("head")]
        r = 0.11 * px_per_m
        cx, cy = ox + h[0] * px_per_m, oy - (h[1] + 0.09) * px_per_m
        d.ellipse([cx - r, cy - r, cx + r, cy + r], fill=fill)
    return np.asarray(im)


def from_dump(path_or_obj, dt=None, t0=0.0, t1=None, height_px=330, follow=True,
              track=("pelvis", "head", "hand_r", "ball_r", "braid_04")):
    """Core motion dump -> Clip of silhouettes (white figure on black), masks and tracked points.
    follow: keep the root centred (the camera follows), else world-fixed."""
    js = load_dump(path_or_obj)
    P, names = joint_positions(js)
    parents = [j["parent"] for j in js["joints"]]
    ts = np.array([s["t"] for s in js["samples"]])
    sel = np.where((ts >= t0) & ((ts <= t1) if t1 is not None else True))[0]
    if dt:
        want = np.arange(ts[sel[0]], ts[sel[-1]] + 1e-9, dt)
        sel = np.array([sel[np.argmin(np.abs(ts[sel] - w))] for w in want])
    else:
        dt = float(np.median(np.diff(ts)))
    px_per_m = height_px / 2.3
    W = int(height_px * 0.75)
    root = np.array([js["samples"][i]["root"][:3] for i in sel])
    xmin = P[sel][..., 0].min()
    frames, masks, pts = [], [], {k: [] for k in track if k in names}
    for k, i in enumerate(sel):
        cx = root[k][0] if follow else xmin + 0.9
        origin = (W / 2 - cx * px_per_m, height_px - 12)
        img = draw_pose(P[i], names, parents, (W, height_px), px_per_m, origin)
        frames.append(img.astype(np.float32) / 255.0)
        masks.append(img[..., 0] > 127)
        for name in pts:
            q = P[i][names.index(name)]
            pts[name].append((origin[0] + q[0] * px_per_m, origin[1] - q[1] * px_per_m))
    events = []
    prev = None
    for i in sel:
        s = js["samples"][i]
        if s.get("clip") != prev:
            events.append((s["t"], s.get("clip", "")))
            prev = s.get("clip")
        for e in s.get("events", []) or []:
            events.append((s["t"], e if isinstance(e, str) else e.get("name", str(e))))
    return Clip(frames, dt, t=ts[sel], masks=masks, points={k: np.array(v) for k, v in pts.items()},
                events=events, source=str(path_or_obj) if not isinstance(path_or_obj, dict) else "dump")
