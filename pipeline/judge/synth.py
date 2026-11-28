"""Synthetic inputs with known answers: the clean cases and the planted faults every plug-in must catch.
Deterministic (seeded); small sizes so the whole test run stays well under two minutes."""
import json
import os

import numpy as np

from . import color, frames as F

RNG = lambda s=1: np.random.default_rng(s)


# ---------------------------------------------------------------- frames

def _oklab_to_rgb(L, a, b):
    from .frame import oklab_to_srgb
    return oklab_to_srgb(np.stack([L, a, b], -1))


def clean_night(W=960, H=540, seed=3):
    """A designed night frame: dark cool sky (rest), a moonlit low-chroma façade with openings, a warm lit
    window and a lantern pool (second light hue), a stepped street with kerb, steps and pots (no dead band)."""
    r = RNG(seed)
    y, x = np.mgrid[0:H, 0:W].astype(float)
    L = np.zeros((H, W))
    a = np.zeros((H, W))
    b = np.zeros((H, W))
    sky = y < 0.30 * H
    L[sky] = 0.13 + 0.03 * (y[sky] / (0.30 * H))
    a[sky] = -0.012
    b[sky] = np.where(y[sky] > 0.15 * H, -0.040, -0.018)              # cool blue near the horizon, greyer above
    wall = (y >= 0.30 * H) & (y < 0.72 * H)
    L[wall] = 0.29 + 0.01 * np.sin(x[wall] / 37.0)
    a[wall], b[wall] = -0.004, -0.012                                 # near neutral moonlit plaster
    for k in range(6):                                                # openings: dark windows and a door
        x0 = int((0.06 + 0.16 * k) * W)
        m = (x >= x0) & (x < x0 + 0.07 * W) & (y >= 0.40 * H) & (y < 0.55 * H)
        L[m] = 0.10
    door = (x >= 0.47 * W) & (x < 0.55 * W) & (y >= 0.52 * H) & (y < 0.72 * H)
    L[door] = 0.12
    win = (x >= 0.70 * W) & (x < 0.80 * W) & (y >= 0.40 * H) & (y < 0.56 * H)
    L[win], a[win], b[win] = 0.82, 0.03, 0.11                         # warm lit window
    cx, cy = 0.30 * W, 0.60 * H                                       # lantern pool on the wall and street
    d = np.hypot((x - cx) / (0.12 * W), (y - cy) / (0.16 * H))
    pool = d < 1.0
    w_ = np.clip(1 - d, 0, 1) ** 1.5
    L = L + 0.30 * w_
    a = np.where(pool, a * (1 - w_) + 0.035 * w_, a)
    b = np.where(pool, b * (1 - w_) + 0.10 * w_, b)
    street = y >= 0.72 * H
    t = (y[street] - 0.72 * H) / (0.28 * H)
    L[street] = 0.15 + 0.10 * t                                       # the street lightens toward the camera
    a[street], b[street] = -0.003, -0.010
    for k in range(9):                                                # kerb, steps, pots, a cart: life at hand scale
        x0 = int((0.03 + 0.11 * k) * W)
        y0 = int((0.75 + 0.07 * (k % 3)) * H)
        m = (x >= x0) & (x < x0 + 0.05 * W) & (y >= y0) & (y < y0 + 0.05 * H)
        L[m] = L[m] - 0.08
        L[(y >= y0 + 0.05 * H) & (y < y0 + 0.055 * H) & (x >= x0) & (x < x0 + 0.05 * W)] += 0.12
    kerb = (y >= 0.72 * H) & (y < 0.735 * H)
    L[kerb] += 0.07
    for k in range(40):                                               # stars
        sx, sy = r.integers(0, W), r.integers(0, int(0.25 * H))
        L[sy, sx] = 0.5
    L = L + r.normal(0, 0.004, L.shape)                               # grain
    return np.clip(_oklab_to_rgb(L, a, b), 0, 1).astype(np.float32)


def plant_dead_band(img):
    out = img.copy()
    H = img.shape[0]
    out[int(0.70 * H):] = out[int(0.70 * H):].mean(axis=(0, 1))       # a flat empty street
    return out


def plant_monochrome(img):
    lab = color.srgb_to_oklab(img)
    lab[..., 1], lab[..., 2] = -0.012, -0.045                           # everything one blue
    from .frame import oklab_to_srgb
    return np.clip(oklab_to_srgb(lab), 0, 1).astype(np.float32)


def plant_bright_sky(img):
    out = color.srgb_to_oklab(img)
    H = img.shape[0]
    out[: int(0.30 * H), :, 0] = 0.36
    from .frame import oklab_to_srgb
    return np.clip(oklab_to_srgb(out), 0, 1).astype(np.float32)


# ---------------------------------------------------------------- effects clips

def flicker_clip(freq=2.0, amp=0.05, seconds=4.0, fps=60, size=(64, 36), base=0.5, noise=0.0, seed=1):
    r = RNG(seed)
    n = int(seconds * fps)
    t = np.arange(n) / fps
    frames = []
    for k in range(n):
        v = base * (1 + amp * np.sin(2 * np.pi * freq * t[k])) + (r.normal(0, noise) if noise else 0)
        f = np.full((size[1], size[0], 3), 0.15, np.float32)
        f[10:26, 24:40] = np.clip(v, 0, 1)                            # the flame region
        f[28:34, 4:60] = np.clip(0.6 * v, 0, 1)                       # the wall it lights
        frames.append(f)
    return F.Clip(frames, 1.0 / fps, source="synthetic flicker %.1f Hz" % freq)


FLAME = (24 / 64, 10 / 36, 40 / 64, 26 / 36)
WALL = (4 / 64, 28 / 36, 60 / 64, 34 / 36)


def strobe_clip(freq=5.0, seconds=2.0, fps=60, size=(64, 36)):
    n = int(seconds * fps)
    frames = []
    for k in range(n):
        on = (k / fps * freq) % 1.0 < 0.5
        frames.append(np.full((size[1], size[0], 3), 0.9 if on else 0.05, np.float32))
    return F.Clip(frames, 1.0 / fps, source="synthetic strobe %.1f Hz" % freq)


def pop_clip(pop_frame=50, jump=0.25, seconds=2.0, fps=60, size=(64, 36)):
    clip = flicker_clip(2.0, 0.02, seconds, fps, size)
    for k in range(pop_frame, len(clip.frames)):
        clip.frames[k] = clip.frames[k].copy()
        clip.frames[k][10:26, 24:40] = np.clip(clip.frames[k][10:26, 24:40] + jump, 0, 1)
    return clip


# ---------------------------------------------------------------- motion dumps

JOINTS = [("root", -1), ("pelvis", 0), ("spine_03", 1), ("spine_05", 2), ("neck_01", 3), ("head", 4),
          ("braid_01", 5), ("braid_02", 6), ("braid_03", 7), ("braid_04", 8),
          ("thigh_l", 1), ("calf_l", 10), ("foot_l", 11), ("ball_l", 12),
          ("thigh_r", 1), ("calf_r", 14), ("foot_r", 15), ("ball_r", 16),
          ("upperarm_l", 3), ("hand_l", 18), ("upperarm_r", 3), ("hand_r", 20)]


def walk_dump(seconds=3.0, fps=60, speed=1.4, stride=1.4, slide_mm=0.0, pop_mm=0.0, twin=False,
              braid_freq=0.9, braid_zeta=0.25, stop_at=None, head_lag_s=0.0):
    """A greybox walker with world-planted feet. Faults: slide_mm (stance foot drifts that much per contact),
    pop_mm (hand jumps at the clip change at the middle), twin (both legs in phase). With stop_at, the root
    stops there and the braid swings as a damped spring (braid_freq, braid_zeta) from that moment. head_lag_s:
    the head's bob follows the pelvis's that much later (a known lag for the head-lag meter)."""
    n = int(seconds * fps)
    names = [j for j, _ in JOINTS]
    t = np.arange(n) / fps
    T = stride / speed                                     # one stride (two steps) in seconds
    samples = []
    t_mid = t[n // 2]
    for k in range(n):
        tk = t[k]
        moving = stop_at is None or tk < stop_at
        rx = speed * (tk if moving else stop_at)
        P = {}
        phase = (tk / T) % 1.0 if moving else 0.0
        P["root"] = (rx, 0.0, 0.0)
        bob = 0.02 * np.cos(4 * np.pi * phase) if moving else 0.0     # two bobs per stride, 4 cm p-p
        P["pelvis"] = (rx, 0.95 + bob, 0.0)
        P["spine_03"] = (rx, 1.15 + bob, 0.0)
        P["spine_05"] = (rx, 1.35 + bob, 0.0)
        P["neck_01"] = (rx, 1.50 + bob, 0.0)
        hbob = (0.02 * np.cos(4 * np.pi * (((tk - head_lag_s) / T) % 1.0)) if moving else 0.0) if head_lag_s else bob
        P["head"] = (rx, 1.62 + hbob, 0.0)
        for side, off in (("l", 0.0), ("r", 0.0 if twin else 0.5)):
            ph = (phase + off) % 1.0
            cyc = np.floor(tk / T + off) if moving else np.floor(stop_at / T + off)
            # stance for ph < 0.6: the ball is planted at its contact x; swing: an arc to the next contact
            plant_x = cyc * stride + 0.3
            if not moving:
                fx, fy = rx + (0.15 if side == "r" else -0.15), 0.02
            elif ph < 0.6:
                fx = plant_x + slide_mm / 1000.0 * (ph / 0.6)
                fy = 0.02
            else:
                u = (ph - 0.6) / 0.4
                fx = plant_x + stride * (u * u * (3 - 2 * u))        # eased: no velocity jump at lift-off
                fy = 0.02 + 0.12 * np.sin(np.pi * u)
            z = 0.1 if side == "r" else -0.1
            P["ball_" + side] = (fx, fy, z)
            P["foot_" + side] = (fx - 0.12, fy + 0.06, z)
            P["calf_" + side] = ((fx + rx) / 2, 0.50 + bob / 2, z)
            P["thigh_" + side] = (rx, 0.92 + bob, z)
        for side, s in (("l", 1), ("r", -1)):
            sw = 0.25 * np.sin(2 * np.pi * phase) * s if moving else 0.0
            P["upperarm_" + side] = (rx, 1.42 + bob, 0.18 * s)
            hx = rx + sw
            if pop_mm and side == "l" and tk >= t_mid:
                hx += pop_mm / 1000.0
            P["hand_" + side] = (hx, 0.85 + bob, 0.22 * s)
        # braid hangs behind the head (+Z) and swings in the side view after the stop
        ang = 0.0
        if stop_at is not None and tk >= stop_at:
            tt = tk - stop_at
            wd = 2 * np.pi * braid_freq * np.sqrt(1 - braid_zeta ** 2)
            ang = 30.0 * np.exp(-braid_zeta * 2 * np.pi * braid_freq * tt) * np.cos(wd * tt)
        for i in range(4):
            r_ = 0.08 * (i + 1)
            P["braid_0%d" % (i + 1)] = (rx + r_ * np.sin(np.radians(ang)), 1.62 + bob - r_ * np.cos(np.radians(ang)), 0.30)
        j = [list(P[nm]) + [0.0, 0.0, 0.0, 1.0] for nm in names]
        clip = ("walk" if tk < t_mid else "walk_b") if moving else "idle"
        samples.append({"t": round(float(tk), 5), "clip": clip, "speed": speed if moving else 0, "frozen": False,
                        "events": [], "root": list(P["root"]), "j": j})
    return {"format": 1, "kind": "puppet_dump", "tool": "judge.synth", "fps": fps,
            "segments": [{"clip": "walk", "seconds": float(t_mid)}, {"clip": "walk_b", "seconds": float(seconds - t_mid)}],
            "joints": [{"name": nm, "parent": p} for nm, p in JOINTS], "samples": samples}


# ---------------------------------------------------------------- audio

def tone(lufs=-23.0, seconds=10.0, fs=48000, freq=997.0, channels=2):
    from . import audio as A
    t = np.arange(int(seconds * fs)) / fs
    x = np.sin(2 * np.pi * freq * t)
    x = np.stack([x] * channels, 1)
    g = 10 ** ((lufs - A.integrated(x, fs)) / 20)
    return x * g, fs


def bed(seconds=90.0, loop_s=None, fs=16000, seed=4):
    """Filtered noise with slow random swells and random clicks (a stand-in ambience). loop_s: the first
    loop_s seconds repeated (the planted fault)."""
    from scipy.signal import butter, sosfilt
    r = RNG(seed)
    n_total = int(seconds * fs)
    n = int((loop_s or seconds) * fs)
    x = r.normal(0, 1, n)
    sos = butter(2, [200, 3000], "bandpass", fs=fs, output="sos")
    x = sosfilt(sos, x)
    env = np.interp(np.arange(n), np.linspace(0, n, max(2, int(n / fs * 2))), r.uniform(0.2, 1.0, max(2, int(n / fs * 2))))
    x = x * env
    for _ in range(int(n / fs * 1.5)):                                   # events: clicks / knocks
        p = r.integers(0, n - 800)
        x[p:p + 800] += r.uniform(0.5, 2.0) * np.exp(-np.arange(800) / 120.0) * np.sin(np.arange(800) * r.uniform(0.1, 0.6))
    if loop_s:
        reps = int(np.ceil(n_total / n))
        x = np.tile(x, reps)[:n_total]
    return (0.1 * x / np.max(np.abs(x)))[:, None], fs


PHRASE_MIDI = [67, 70, 72, 74, 72, 70, 67]


def musicxml(midis, path):
    names = ["C", "C", "D", "D", "E", "F", "F", "G", "G", "A", "A", "B"]
    alters = [0, 1, 0, 1, 0, 0, 1, 0, 1, 0, 1, 0]
    notes = ""
    for m in midis:
        o, pc = divmod(int(m), 12)
        notes += ("<note><pitch><step>%s</step>%s<octave>%d</octave></pitch><duration>1</duration><type>quarter</type></note>"
                  % (names[pc], "<alter>1</alter>" if alters[pc] else "", o - 1))
    xml = ('<?xml version="1.0" encoding="UTF-8"?><score-partwise version="3.1"><part-list><score-part id="P1">'
           '<part-name>bell</part-name></score-part></part-list><part id="P1"><measure number="1">%s</measure></part>'
           '</score-partwise>' % notes)
    with open(path, "w") as f:
        f.write(xml)
    return path


def phrase(midis=PHRASE_MIDI, detune_cents=None, fs=22050, note_s=0.5):
    """Struck tones (fundamental + two partials, exponential decay) at the given MIDI pitches.
    detune_cents: {index: cents} to plant an out-of-tune note."""
    x = []
    for i, m in enumerate(midis):
        c = (detune_cents or {}).get(i, 0.0)
        f0 = 440.0 * 2 ** ((m + c / 100.0 - 69) / 12)
        t = np.arange(int(note_s * fs)) / fs
        env = np.exp(-t / 0.25)
        s = env * (np.sin(2 * np.pi * f0 * t) + 0.3 * np.sin(2 * np.pi * 2 * f0 * t) + 0.15 * np.sin(2 * np.pi * 3 * f0 * t))
        x.append(s)
    x = np.concatenate([np.zeros(int(0.2 * fs))] + x)
    return 0.3 * x / np.max(np.abs(x)), fs


# ---------------------------------------------------------------- ui dumps

def ui_dump(labels):
    """labels: [(text, size, rgb, (x, y))] drawn as text runs on a 1920x1080 canvas, font 'ui'."""
    cmds = [{"k": "text", "s": s, "x": p[0], "y": p[1], "size": size, "font": "ui", "align": "left", "c": list(c) + [1.0]}
            for s, size, c, p in labels]
    return {"format": 1, "canvas": [1920, 1080], "cmds": cmds}


def grey_for_ratio(bg_grey, ratio):
    """A grey text value with the given WCAG ratio above a grey background."""
    from scipy.optimize import brentq
    bgc = np.array([bg_grey] * 3)
    f = lambda v: float(color.contrast_ratio(np.array([v] * 3), bgc)) - ratio
    return brentq(f, bg_grey, 1.0)


# ---------------------------------------------------------------- text

NOTEBOOK_CLEAN = """## P — A page

> Kule saati her sabah kurulur, gün ağarırken.
> Kırk iki tur. Son turu zorlama, elin anlar.

> *The tower clock is wound every morning.*

> **Fenerini söndüremedim.**
"""

NOTEBOOK_FAULTS = """## P — A page

> Kule saati her sabah "kurulur", gün ağarırken.
> Bu ne harika bir gün!
> Saat 05:17 oldu...

> **Fenerini söndüremedim.**
"""


def write_loc(dirpath, tr, en):
    os.makedirs(dirpath, exist_ok=True)
    for lang, d in (("tr", tr), ("en", en)):
        with open(os.path.join(dirpath, lang + ".json"), "w", encoding="utf-8") as f:
            json.dump({"format": 1, "lang": lang, "strings": d}, f, ensure_ascii=False)
