#!/usr/bin/env python3
"""sketch.py - a sound sketch for a still frame: JSON timeline -> stereo mix (48 kHz / 24-bit) -> MP4 with a slow push.

    /opt/sunturn/venv/bin/python pipeline/audio/sketch.py previews/audio/kf1/kf1_b.json

The timeline names sources (catalogue ids from the manifest - only status keep/provisional - or a synth recipe
from SYNTH below), places events in time and in the side-on scene (pan -1..1 = screen left..right, z = metres
into the screen from the camera), and gives gain automation for whole-scene ducks. The mix is normalised to the
loudness target with ffmpeg's EBU R128 meter and true-peak limited; the final numbers are measured again on the
WAV and on the MP4's decoded audio and written to <out>.json beside a loudness strip PNG.

Rules (docs/AUDIO_DIRECTION.md): no retired id can be used (the manifest is checked); synth recipes are marked
`synth` in the report; the result is a preview for a human listener, never a verdict.
Reused for every scene sketch and motion strip (pass "image" a still or "video" a silent clip).
"""
from __future__ import annotations

import json
import math
import os
import re
import subprocess
import sys

import numpy as np
import soundfile as sf
from scipy.signal import butter, lfilter, resample_poly, sosfilt, fftconvolve

REPO = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
AUDIO = os.path.join(REPO, "Sunturn", "SourceAssets", "audio")
MANIFEST = os.path.join(AUDIO, "audio_manifest.json")
SR = 48000


# ============================================================================================ helpers
def rng(seed):
    return np.random.default_rng(seed)


def db(x):
    return 20 * np.log10(max(float(x), 1e-12))


def undb(d):
    return 10 ** (d / 20.0)


def bp(x, lo, hi, order=2):
    sos = butter(order, [lo / (SR / 2), min(hi / (SR / 2), 0.999)], btype="band", output="sos")
    return sosfilt(sos, x, axis=0)


def lp(x, f, order=2):
    sos = butter(order, min(f / (SR / 2), 0.999), btype="low", output="sos")
    return sosfilt(sos, x, axis=0)


def hp(x, f, order=2):
    sos = butter(order, f / (SR / 2), btype="high", output="sos")
    return sosfilt(sos, x, axis=0)


def smooth_noise(n, seed, rate_hz, lo=0.0, hi=1.0):
    """Slow random curve in [lo, hi] (sum of a few random low-frequency sines)."""
    r = rng(seed)
    t = np.arange(n) / SR
    y = np.zeros(n)
    for k in range(5):
        f = rate_hz * r.uniform(0.3, 1.6)
        y += r.uniform(0.4, 1.0) * np.sin(2 * np.pi * f * t + r.uniform(0, 2 * np.pi))
    y = (y - y.min()) / (np.ptp(y) + 1e-9)
    return lo + (hi - lo) * y


def env_ar(n, a, r):
    na, nr = max(1, int(a * SR)), max(1, int(r * SR))
    e = np.ones(n)
    e[:na] = np.linspace(0, 1, na) if na < n else np.linspace(0, 1, n)
    if nr < n:
        e[-nr:] *= np.linspace(1, 0, nr)
    return e


def load_any(path):
    x, sr = sf.read(path, always_2d=True)
    if sr != SR:
        g = math.gcd(SR, sr)
        x = resample_poly(x, SR // g, sr // g, axis=0)
    return x


def shuffle_bed(x, dur, seed, grain=(2.5, 4.5), xf=0.6):
    """Re-assemble a short loop into a longer non-repeating bed: random grains, equal-power crossfades.
    (A 27 s bed looped twice in 60 s repeats audibly; this avoids an exact repeat, it does not make it a 120 s bed.)"""
    r = rng(seed)
    n = int(dur * SR)
    out = np.zeros((n + SR * 6, x.shape[1]))
    pos, nxf = 0, int(xf * SR)
    w_in = np.sin(np.linspace(0, np.pi / 2, nxf)) ** 1
    while pos < n:
        g = int(r.uniform(*grain) * SR)
        s = r.integers(0, max(1, len(x) - g - nxf))
        seg = x[s:s + g + nxf].copy()
        seg[:nxf] *= w_in[:, None]
        seg[-nxf:] *= w_in[::-1][:, None]
        out[pos:pos + len(seg)] += seg
        pos += g
    return out[:n]


# ============================================================================================ synth recipes
# Each returns float (n, 2) or (n,) at 48 kHz. All are synthetic stand-ins, marked so in the report.
def syn_wind(dur, seed, gust_rate=0.07):
    n = int(dur * SR)
    g = smooth_noise(n, seed, gust_rate, 0.15, 1.0) ** 1.6
    out = []
    for c in range(2):
        w = rng(seed + 10 + c).standard_normal(n)
        w = bp(w, 120, 1400) * 0.6 + bp(w, 1400, 4000) * 0.15
        out.append(w * g)
    return np.stack(out, 1), g


def syn_leaves(dur, seed, gust=None):
    n = int(dur * SR)
    g = gust if gust is not None else smooth_noise(n, seed, 0.07, 0.2, 1.0)
    out = []
    for c in range(2):
        r = rng(seed + 20 + c)
        w = hp(r.standard_normal(n), 1800, 2) * 0.5
        # rustle: many tiny grains whose density follows the gust
        m = np.abs(lp(r.standard_normal(n), 35)) * 9
        dens = (r.random(n) < (g * 0.0009)).astype(float)
        grains = lp(dens, 300) * 40
        out.append(w * (0.25 + m) * (0.2 + g) * 0.5 + hp(grains * r.standard_normal(n), 2500) * 0.3)
    return np.stack(out, 1)


def syn_wires(dur, seed, gust=None):
    """Aeolian tone of a wire: a narrow band near f, f following wind speed (Strouhal); sings only above a speed."""
    n = int(dur * SR)
    g = gust if gust is not None else smooth_noise(n, seed, 0.07, 0.2, 1.0)
    f = 430 + 160 * g
    ph = 2 * np.pi * np.cumsum(f) / SR
    r = rng(seed + 30)
    am = np.clip((g - 0.45) / 0.55, 0, 1) ** 2 * (0.7 + 0.3 * lp(r.standard_normal(n), 4) * 6)
    tone = np.sin(ph) + 0.25 * np.sin(2 * ph + 0.3) + 0.08 * np.sin(3 * ph)
    band = bp(r.standard_normal(n), 380, 700, 4) * 0.4
    x = (tone * 0.5 + band) * am
    return np.stack([x, np.roll(x, 37)], 1) * 0.5


def syn_drips(dur, seed, rate=0.45):
    n = int(dur * SR)
    r = rng(seed)
    x = np.zeros(n)
    t = r.uniform(0.3, 1.5)
    while t < dur - 0.3:
        m = int(0.09 * SR)
        tt = np.arange(m) / SR
        f0 = r.uniform(1500, 2900)
        f = f0 * (1 + 0.9 * tt / 0.09)  # the rising 'plink' of a drop's air cavity
        s = np.sin(2 * np.pi * np.cumsum(f) / SR) * np.exp(-tt / r.uniform(0.012, 0.025))
        s[:24] += r.standard_normal(24) * 0.3 * np.linspace(1, 0, 24)
        i = int(t * SR)
        x[i:i + m] += s[: n - i] * r.uniform(0.3, 1.0)
        t += r.exponential(1 / rate) + 0.15
    return x


def syn_bakery(dur, seed, mixer_on=(0.0, 31.0), slaps=None, peel=None, door=None, peel_gain=1.0):
    """Behind steamed glass: a dough mixer's motor and bowl, hand slaps of dough on the trough, the peel on the
    oven floor, the oven door. The glass is a low-pass and a level drop applied by the timeline (depth/lowpass)."""
    n = int(dur * SR)
    r = rng(seed)
    t = np.arange(n) / SR
    x = np.zeros(n)
    on = ((t >= mixer_on[0]) & (t < mixer_on[1])).astype(float)
    on = lp(on, 1.5)
    f = 49.2 + 0.3 * smooth_noise(n, seed + 1, 0.2)
    ph = 2 * np.pi * np.cumsum(f) / SR
    motor = (np.sin(ph) + 0.6 * np.sin(2 * ph) + 0.3 * np.sin(3 * ph) + 0.15 * np.sin(5 * ph)) * 0.12
    churn = bp(r.standard_normal(n), 90, 600) * (0.5 + 0.5 * smooth_noise(n, seed + 2, 0.9)) * 0.25
    x += (motor + churn) * on
    for ts in (slaps or []):
        m = int(0.12 * SR)
        tt = np.arange(m) / SR
        s = (np.sin(2 * np.pi * 140 * tt) * 0.8 + bp(r.standard_normal(m), 200, 2500) * 0.6) * np.exp(-tt / 0.025)
        i = int(ts * SR)
        x[i:i + m] += s[: n - i] * r.uniform(0.6, 1.0)
    if peel is not None:
        m = int(1.1 * SR)
        tt = np.arange(m) / SR
        s = bp(r.standard_normal(m), 900, 3500) * np.sin(np.pi * tt / 1.1) ** 0.7 * 0.35 * peel_gain
        i = int(peel * SR)
        x[i:i + m] += s[: n - i]
    if door is not None:
        m = int(0.6 * SR)
        tt = np.arange(m) / SR
        s = sum(np.sin(2 * np.pi * fr * tt) * a * np.exp(-tt / d) for fr, a, d in
                ((310, 0.5, 0.18), (735, 0.3, 0.12), (1290, 0.2, 0.08)))
        s += bp(r.standard_normal(m), 400, 3000) * np.exp(-tt / 0.02)
        i = int(door * SR)
        x[i:i + m] += s[: n - i] * 0.7
    return x


def syn_bark(seed, f0=430, f1=300, dur=0.16):
    r = rng(seed)
    m = int(dur * SR)
    tt = np.arange(m) / SR
    f = f0 + (f1 - f0) * (tt / dur) ** 0.6
    ph = 2 * np.pi * np.cumsum(f * (1 + 0.01 * r.standard_normal(m))) / SR
    src = sum(np.sin(k * ph) / k ** 0.8 for k in range(1, 14))
    src += r.standard_normal(m) * 0.6
    env = np.minimum(1, tt / 0.008) * np.exp(-tt / (dur * 0.45))
    v = bp(src, 500, 900, 2) * 1.0 + bp(src, 1000, 1500, 2) * 0.7 + bp(src, 2200, 3000, 2) * 0.3
    return v * env


def syn_dog(dur, seed, barks):
    n = int(dur * SR)
    x = np.zeros(n)
    for k, (ts, a) in enumerate(barks):
        b = syn_bark(seed + k, 430 + 40 * (k % 2), 290 + 20 * (k % 3))
        i = int(ts * SR)
        x[i:i + len(b)] += b[: n - i] * a
    return x


def syn_crepe_steps(dur, seed, times, wet=True, level=1.0):
    """An adult woman's crêpe-rubber soles on wet cobble: soft heel, softer roll to the toe, a little wet."""
    n = int(dur * SR)
    r = rng(seed)
    x = np.zeros(n)
    for k, ts in enumerate(times):
        a = level * r.uniform(0.75, 1.0) * (0.75 if k == len(times) - 1 else 1.0)
        m = int(0.25 * SR)
        tt = np.arange(m) / SR
        heel = (lp(r.standard_normal(m), 420) * 1.8 + np.sin(2 * np.pi * r.uniform(85, 110) * tt)) * np.exp(-tt / 0.018)
        toe = np.zeros(m)
        d = int(r.uniform(0.075, 0.1) * SR)
        toe[d:] = lp(r.standard_normal(m - d), 1100) * np.exp(-tt[: m - d] / 0.012) * 0.55
        s = heel + toe
        if wet:
            w = np.zeros(m)
            d2 = int(r.uniform(0.01, 0.03) * SR)
            w[d2:] = hp(r.standard_normal(m - d2), 2600) * np.exp(-tt[: m - d2] / 0.009) * 0.22
            s += w
        i = int(ts * SR)
        x[i:i + m] += s[: n - i] * a
    return x


def syn_cloth(dur, seed, t0, length=0.7, level=1.0):
    n = int(dur * SR)
    r = rng(seed)
    x = np.zeros(n)
    m = int(length * SR)
    tt = np.arange(m) / SR
    s = bp(r.standard_normal(m), 400, 3500) * np.sin(np.pi * tt / length) ** 2 * (0.6 + 0.4 * lp(r.standard_normal(m), 12) * 8)
    i = int(t0 * SR)
    x[i:i + m] += s[: n - i] * 0.35 * level
    return x


def syn_bus_far(dur, seed, t0, rise=6.0):
    """A diesel bus climbing switchbacks far below: low firing harmonics, rough, very distant and wide."""
    n = int(dur * SR)
    r = rng(seed)
    t = np.arange(n) / SR
    f = 31 + 4 * smooth_noise(n, seed + 1, 0.15) + 3 * np.clip((t - t0) / rise, 0, 1)
    ph = 2 * np.pi * np.cumsum(f) / SR
    x = sum(np.sin(k * ph + r.uniform(0, 6)) * (1.0 / k ** 0.7) for k in range(1, 12))
    x *= 1 + 0.35 * lp(r.standard_normal(n), 25) * 5
    x += bp(r.standard_normal(n), 60, 300) * 0.6
    e = np.clip((t - t0) / rise, 0, 1) ** 1.5
    x = lp(x * e, 320, 4)
    return np.stack([x, np.roll(x, 211)], 1)


SYNTH = {
    "wind": lambda p, d: syn_wind(d, p.get("seed", 1), p.get("gust_rate", 0.07))[0],
    "leaves": lambda p, d: syn_leaves(d, p.get("seed", 2), syn_wind(d, p.get("gust_seed", 1), p.get("gust_rate", 0.07))[1]),
    "wires": lambda p, d: syn_wires(d, p.get("seed", 3), syn_wind(d, p.get("gust_seed", 1), p.get("gust_rate", 0.07))[1]),
    "drips": lambda p, d: syn_drips(d, p.get("seed", 4), p.get("rate", 0.45)),
    "bakery": lambda p, d: syn_bakery(d, p.get("seed", 5), tuple(p.get("mixer_on", (0, 31))), p.get("slaps"), p.get("peel"), p.get("door"), p.get("peel_gain", 1.0)),
    "dog": lambda p, d: syn_dog(d, p.get("seed", 6), p["barks"]),
    "crepe_steps": lambda p, d: syn_crepe_steps(d, p.get("seed", 7), p["times"], p.get("wet", True), p.get("level", 1.0)),
    "cloth": lambda p, d: syn_cloth(d, p.get("seed", 8), p["t0"], p.get("length", 0.7), p.get("level", 1.0)),
    "bus_far": lambda p, d: syn_bus_far(d, p.get("seed", 9), p["t0"], p.get("rise", 6.0)),
}


# ============================================================================================ space
def place(x, pan, z, ref_z=3.0, lowpass=None):
    """Side-on placement: equal-power pan; level falls 6 dB per doubling of distance beyond ref_z (to -36 dB);
    air absorption: low-pass falling with distance. Returns (dry stereo, reverb send gain)."""
    if x.ndim == 2:
        mono = x.mean(1)
        wide = x
    else:
        mono, wide = x, None
    dist_db = -min(36.0, 20 * math.log10(max(z, ref_z) / ref_z))
    cutoff = lowpass or max(1200.0, 16000.0 / (1 + z / 40.0))
    a = (max(-1, min(1, pan)) + 1) * math.pi / 4
    if wide is not None and z < 15:
        st = wide * np.array([math.cos(a) * 1.41, math.sin(a) * 1.41]) * 0.5 + np.stack([mono * math.cos(a), mono * math.sin(a)], 1) * 0.5
    else:
        st = np.stack([mono * math.cos(a), mono * math.sin(a)], 1)
    st = lp(st, cutoff, 2) * undb(dist_db)
    send = min(0.9, 0.12 + z / 120.0)
    return st, send


def room_ir(seed, rt60=1.6, predelay=0.012, damp=4000.0, length=None):
    r = rng(seed)
    n = int((length or rt60 * 1.2) * SR)
    t = np.arange(n) / SR
    out = []
    for c in range(2):
        nz = r.standard_normal(n) * np.exp(-6.9 * t / rt60)
        nz = lp(nz, damp, 1)
        nz[: int(predelay * SR)] = 0
        out.append(nz)
    ir = np.stack(out, 1)
    return ir / np.sqrt((ir ** 2).sum() / 2)


# ============================================================================================ loudness
def ffmpeg_r128(path):
    """Integrated LUFS, LRA and true peak (dBTP) from ffmpeg's ebur128 filter."""
    p = subprocess.run(["nice", "-n", "10", "ffmpeg", "-nostats", "-hide_banner", "-threads", "2", "-i", path,
                        "-filter_complex", "ebur128=peak=true", "-f", "null", "-"], capture_output=True, text=True)
    txt = p.stderr
    tail = txt[txt.rfind("Summary:"):]
    i = float(re.search(r"I:\s+(-?[\d.]+|-inf) LUFS", tail).group(1))
    lra = float(re.search(r"LRA:\s+(-?[\d.]+) LU", tail).group(1))
    tp = float(re.search(r"Peak:\s+(-?[\d.]+|-inf) dBFS", tail).group(1))
    return {"lufs_i": i, "lra_lu": lra, "true_peak_dbtp": tp}


def k_weight(x):
    b1, a1 = [1.53512485958697, -2.69169618940638, 1.19839281085285], [1.0, -1.69065929318241, 0.73248077421585]
    b2, a2 = [1.0, -2.0, 1.0], [1.0, -1.99004745483398, 0.99007225036621]
    return lfilter(b2, a2, lfilter(b1, a1, x, axis=0), axis=0)


def short_term_curve(x, hop=0.1, win=3.0):
    y = k_weight(x) ** 2
    ms = y.sum(1)
    c = np.concatenate([[0], np.cumsum(ms)])
    w, h = int(win * SR), int(hop * SR)
    ts, vals = [], []
    for e in range(w, len(ms) + 1, h):
        m = (c[e] - c[e - w]) / w
        ts.append(e / SR)
        vals.append(-0.691 + 10 * math.log10(max(m, 1e-12)))
    return np.array(ts), np.array(vals)


def tp_limit(x, ceiling_db, look_ms=5.0, release_ms=60.0):
    """Look-ahead true-peak limiter (4x oversampled detection, smooth gain)."""
    thr = undb(ceiling_db)
    up = np.abs(resample_poly(x, 4, 1, axis=0)).max(1)
    pk = up.reshape(-1, 4).max(1)[: len(x)]
    if len(pk) < len(x):
        pk = np.pad(pk, (0, len(x) - len(pk)))
    g = np.minimum(1.0, thr / np.maximum(pk, 1e-9))
    la = int(look_ms * 1e-3 * SR)
    from scipy.ndimage import minimum_filter1d
    g = minimum_filter1d(g, size=2 * la + 1)
    a = math.exp(-1.0 / (release_ms * 1e-3 * SR))
    out = np.empty_like(g)
    s = 1.0
    for i in range(len(g)):  # attack instantly, release slowly (forward)
        s = g[i] if g[i] < s else a * s + (1 - a) * g[i]
        out[i] = s
    return x * out[:, None]


# ============================================================================================ main
def manifest_status():
    d = json.load(open(MANIFEST, encoding="utf-8"))
    st = {s["id"]: (s.get("status", "provisional"), s) for s in d["sounds"]}
    for r in d.get("retired", []):
        st[r["id"]] = ("retired", r)
    return st


def band_frames_db(mix, lo=300.0, hi=6000.0, win=0.05, hop=0.01):
    """Level (dB) of the 300-6000 Hz band of the mono mix in 50 ms frames every 10 ms."""
    x = bp(mix.mean(1) if mix.ndim == 2 else mix, lo, hi, 4)
    w, h = int(win * SR), int(hop * SR)
    p = np.convolve(x ** 2, np.ones(w) / w, mode="valid")[::h]
    return 20 * np.log10(np.sqrt(p) + 1e-12), hop


def prominence(mix, named, dur, seed=5, need_db=6.0):
    """Each named event's peak band level (within -0.05..+win s of its time, win 0.35 s unless the event says) above the median band level of the
    six seconds around it, the event's own 0.9 s excluded. The same statistic at 400 random times gives the bed's
    own spread, so a pass means the event stands out of the bed and not merely of a quiet moment."""
    L, hop = band_frames_db(mix)
    def stat(t, win=0.35):
        i0, i1 = int(max(0, t - 0.05) / hop), int(min(dur, t + win) / hop) + 1
        a0, a1 = int(max(0, t - 3.0) / hop), int(min(dur, t + 3.0) / hop)
        ctx = np.r_[L[a0:max(a0, i0 - 25)], L[min(a1, i1 + 25):a1]]
        if len(ctx) < 10 or i1 <= i0:
            return None
        return float(L[i0:i1].max() - np.median(ctx))
    rows = []
    for ev in named:
        v = stat(float(ev["t"]), float(ev.get("win", 0.35)))  # win: a long event's own length (a 1.1 s peel slide)
        rows.append({"name": ev["name"], "t": ev["t"], "prominence_db": None if v is None else round(v, 1),
                     "pass": v is not None and v >= need_db})
    r = np.random.default_rng(seed)
    rnd = [v for v in (stat(t) for t in r.uniform(3.5, dur - 3.5, 400)) if v is not None]
    return {"band_hz": [300, 6000], "need_db": need_db, "events": rows,
            "random_times_median_db": round(float(np.median(rnd)), 1),
            "random_times_p90_db": round(float(np.percentile(rnd, 90)), 1),
            "all_pass": all(x["pass"] for x in rows)}


def low_share(mix, f=150.0):
    """Share of the mix's energy below f Hz (20 Hz up)."""
    m = mix.mean(1) if mix.ndim == 2 else mix
    S = np.abs(np.fft.rfft(m)) ** 2
    fr = np.fft.rfftfreq(len(m), 1 / SR)
    tot = S[fr >= 20].sum()
    return round(float(S[(fr >= 20) & (fr < f)].sum() / tot), 3)


def render(tl_path):
    tl = json.load(open(tl_path, encoding="utf-8"))
    dur = float(tl["duration"])
    n = int(dur * SR)
    status = manifest_status()
    used = []
    sources = {}
    for name, src in tl["sources"].items():
        if "id" in src:
            st, entry = status.get(src["id"], ("missing", None))
            if st not in ("keep", "provisional"):
                raise SystemExit(f"source {name}: catalogue id {src['id']} is '{st}' - only keep/provisional sounds may be used")
            x = load_any(os.path.join(AUDIO, entry["file"]))
            used.append({"name": name, "kind": "catalogue", "id": src["id"], "status": st})
        else:
            x = SYNTH[src["synth"]](src, dur)
            used.append({"name": name, "kind": "synth", "recipe": src["synth"],
                         "params": {k: v for k, v in src.items() if k != "synth"}})
        if x.ndim == 1:
            x = x[:, None]
        sources[name] = x
    dry = np.zeros((n, 2))
    send = np.zeros((n, 2))
    log = []
    for ev in tl["events"]:
        x = sources[ev["src"]]
        if ev.get("texture") == "shuffle":
            x = shuffle_bed(x, ev.get("dur", dur), ev.get("seed", 11))
        t0 = float(ev.get("t", 0.0))
        length = int(min(ev.get("dur", len(x) / SR), dur - t0) * SR)
        if ev.get("offset"):
            x = x[int(ev["offset"] * SR):]
        if ev.get("loop") and len(x) < length:
            x = np.tile(x, (length // len(x) + 1, 1))
        seg = x[:length].copy()
        if seg.shape[1] == 1:
            seg = seg[:, 0]
        e = env_ar(len(seg), ev.get("fade_in", 0.01), ev.get("fade_out", 0.05))
        seg = (seg.T * e).T * undb(ev.get("gain_db", 0.0))
        pan = ev.get("pan", 0.0)
        if isinstance(pan, list):  # moving source: [from, to]
            p = np.linspace(pan[0], pan[1], len(seg))
            mono = seg if seg.ndim == 1 else seg.mean(1)
            a = (np.clip(p, -1, 1) + 1) * np.pi / 4
            st = np.stack([mono * np.cos(a), mono * np.sin(a)], 1)
            z = ev.get("z", 3.0)
            st = lp(st, max(1200.0, 16000.0 / (1 + z / 40.0))) * undb(-min(36, 20 * math.log10(max(z, 3.0) / 3.0)))
            sg = min(0.9, 0.12 + z / 120.0)
        else:
            st, sg = place(seg, pan, ev.get("z", 3.0), lowpass=ev.get("lowpass"))
        if ev.get("highpass"):
            st = hp(st, ev["highpass"])
        if ev.get("low_shelf"):  # [corner Hz, gain dB]: the part of the signal below the corner scaled by gain
            st = st + (undb(ev["low_shelf"][1]) - 1.0) * lp(st, ev["low_shelf"][0], 2)
        i = int(t0 * SR)
        dry[i:i + len(st)] += st
        send[i:i + len(st)] += st * ev.get("reverb", sg)
        log.append({"src": ev["src"], "t": t0, "dur": round(len(st) / SR, 2), "pan": pan, "z": ev.get("z", 3.0),
                    "gain_db": ev.get("gain_db", 0.0), "note": ev.get("note", ""),
                    "rms_dbfs_pre_norm": round(db(np.sqrt(np.mean(st ** 2)) + 1e-12), 1)})
    ir = room_ir(tl.get("space_seed", 21), tl.get("rt60", 1.7), damp=tl.get("space_damp", 3800.0))
    wet = np.stack([fftconvolve(send[:, c], ir[:, c])[:n] for c in range(2)], 1) * undb(tl.get("reverb_db", -8.0))
    mix = dry + wet
    # whole-scene automation (ducks); gain points [t, dB] interpolated linearly
    pts = tl.get("automation", [[0, 0], [dur, 0]])
    tt = np.arange(n) / SR
    g = undb(np.interp(tt, [p[0] for p in pts], [p[1] for p in pts]))
    mix *= g[:, None]
    for ev in tl.get("after_automation", []):  # sources that must not be ducked (e.g. the one new sound)
        x = sources[ev["src"]]
        t0 = float(ev.get("t", 0.0))
        length = int(min(ev.get("dur", len(x) / SR), dur - t0) * SR)
        seg = x[:length]
        seg = seg[:, 0] if seg.shape[1] == 1 else seg
        seg = (seg.T * env_ar(len(seg), ev.get("fade_in", 0.01), ev.get("fade_out", 0.05))).T * undb(ev.get("gain_db", 0))
        st, sg = place(seg, ev.get("pan", 0.0), ev.get("z", 3.0), lowpass=ev.get("lowpass"))
        wet2 = np.stack([fftconvolve(st[:, c] * ev.get("reverb", sg), ir[:, c])[: len(st)] for c in range(2)], 1) * undb(tl.get("reverb_db", -8.0))
        i = int(t0 * SR)
        mix[i:i + len(st)] += st + wet2
        log.append({"src": ev["src"], "t": t0, "dur": round(len(st) / SR, 2), "pan": ev.get("pan", 0.0),
                    "z": ev.get("z", 3.0), "gain_db": ev.get("gain_db", 0.0), "note": ev.get("note", "") + " (not ducked)"})
    mix = hp(mix, 25, 2)
    mix *= env_ar(n, tl.get("master_fade_in", 1.5), tl.get("master_fade_out", 1.0))[:, None]
    out = os.path.join(REPO, tl["out"])
    rdir = os.path.join(REPO, tl.get("report_dir", os.path.dirname(tl["out"])))
    base = os.path.join(rdir, os.path.splitext(os.path.basename(out))[0])
    wav = base + ".wav"
    os.makedirs(os.path.dirname(wav), exist_ok=True)
    target, ceiling = float(tl.get("target_lufs", -24.0)), float(tl.get("ceiling_dbtp", -1.5))
    mix /= max(np.abs(mix).max(), 1e-9) * 4
    for _ in range(4):  # normalise with the real meter, limit, re-measure
        sf.write(wav, mix, SR, subtype="PCM_24")
        m = ffmpeg_r128(wav)
        mix *= undb(target - m["lufs_i"])
        mix = tp_limit(mix, ceiling)
        sf.write(wav, mix, SR, subtype="PCM_24")
        m = ffmpeg_r128(wav)
        if abs(m["lufs_i"] - target) < 0.3 and m["true_peak_dbtp"] <= ceiling + 0.3:
            break
    if AUDIO_ONLY:  # a trial mix: measure only, no video, the official report untouched
        rep = {"measured_wav": m, "energy_share_below_150hz": low_share(mix),
               "event_prominence": prominence(mix, tl.get("named_events", []), dur) if tl.get("named_events") else None}
        json.dump(rep, open(base + "_trial.json", "w"), indent=1, ensure_ascii=False)
        print(json.dumps(rep))
        return rep
    # video
    vid = tl.get("image")
    fps = 25
    frames = int(dur * fps)
    z0, z1 = tl.get("push", [1.0, 1.05])
    cx, cy = tl.get("push_centre", [0.5, 0.5])
    vf = (f"scale=3840:-2,zoompan=z='{z0}+({z1}-{z0})*on/{frames}':x='(iw-iw/zoom)*{cx}':y='(ih-ih/zoom)*{cy}'"
          f":d={frames}:s=1920x1080:fps={fps},fade=t=in:st=0:d=1.5,fade=t=out:st={dur - 1.0}:d=1.0,format=yuv420p")
    subprocess.run(["nice", "-n", "10", "ffmpeg", "-y", "-hide_banner", "-loglevel", "error", "-threads", "2",
                    "-loop", "1", "-i", os.path.join(REPO, vid), "-i", wav, "-vf", vf, "-t", str(dur),
                    "-c:v", "libx264", "-preset", "veryfast", "-crf", "22", "-threads", "2",
                    "-c:a", "aac", "-b:a", "256k", "-ar", str(SR), "-movflags", "+faststart", out], check=True)
    m_mp4 = ffmpeg_r128(out)
    # loudness strip
    ts, st_l = short_term_curve(mix)
    png = base + "_loudness.png"
    marks = {}
    for name, src in tl["sources"].items():
        mk = list(src.get("times", [])) + [b[0] for b in src.get("barks", [])] + list(src.get("slaps") or [])
        mk += [src[k] for k in ("peel", "door", "t0") if src.get(k) is not None]
        if "mixer_on" in src:
            mk += [float(src["mixer_on"][0]), float(src["mixer_on"][1])]
        if mk:
            marks[name] = mk
    strip(png, ts, st_l, log, dur, tl.get("title", os.path.basename(out)), target, marks)
    rep = {"timeline": os.path.relpath(tl_path, REPO), "out_mp4": tl["out"], "out_wav": os.path.relpath(wav, REPO),
           "measured_wav": m, "measured_mp4_audio": m_mp4, "target_lufs": target, "ceiling_dbtp": ceiling,
           "sources": used, "events": log, "loudness_png": os.path.relpath(png, REPO),
           "short_term_min_lufs": round(float(st_l.min()), 1), "short_term_max_lufs": round(float(st_l.max()), 1),
           "energy_share_below_150hz": low_share(mix),
           "event_prominence": prominence(mix, tl.get("named_events", []), dur) if tl.get("named_events") else None,
           "verdict": "none - measured only; for a human listener (docs/AUDIO_DIRECTION.md §11)"}
    json.dump(rep, open(base + ".json", "w"), indent=1, ensure_ascii=False)
    print(json.dumps({"wav": m, "mp4": m_mp4, "st_min": rep["short_term_min_lufs"], "st_max": rep["short_term_max_lufs"],
                      "low_share": rep["energy_share_below_150hz"], "prominence": rep["event_prominence"]}))
    return rep


def strip(png, ts, vals, log, dur, title, target, marks=None):
    from PIL import Image, ImageDraw
    from PIL import ImageFont

    def _font(size):
        try:
            return ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf', size)
        except OSError:
            return ImageFont.load_default()
    W, H = 1600, 560
    im = Image.new("RGB", (W, H), (18, 20, 26))
    d = ImageDraw.Draw(im)
    d.font = _font(15)
    L, R, T, B = 70, W - 20, 40, 300
    lo, hi = -60.0, -10.0
    X = lambda t: L + (R - L) * t / dur
    Y = lambda v: B - (B - T) * (min(max(v, lo), hi) - lo) / (hi - lo)
    for v in range(-60, -9, 10):
        d.line([(L, Y(v)), (R, Y(v))], fill=(45, 48, 58))
        d.text((8, Y(v) - 6), f"{v} LUFS", fill=(150, 150, 160))
    d.line([(L, Y(target)), (R, Y(target))], fill=(90, 120, 90))
    for t in range(0, int(dur) + 1, 5):
        d.line([(X(t), B), (X(t), B + 6)], fill=(150, 150, 160))
        d.text((X(t) - 6, B + 8), f"{t}", fill=(150, 150, 160))
    pts = [(X(t), Y(v)) for t, v in zip(ts - 1.5, vals)]  # centre the 3 s window
    d.line(pts, fill=(230, 190, 110), width=2)
    d.text((L, 10), title + "  —  short-term loudness (3 s, K-weighted), events below", fill=(220, 220, 225))
    rows = {}
    y0 = B + 30
    for e in log:
        r = rows.setdefault(e["src"], len(rows))
        y = y0 + r * 15
        x0, x1 = X(e["t"]), X(min(dur, e["t"] + e["dur"]))
        if marks and e["src"] in marks:
            d.rectangle([x0, y + 4, max(x0 + 2, x1), y + 5], fill=(70, 80, 100))
            for tm in marks[e["src"]]:
                d.rectangle([X(tm) - 1, y, X(tm) + 2, y + 9], fill=(230, 190, 110))
        else:
            d.rectangle([x0, y, max(x0 + 2, x1), y + 9], fill=(110, 140, 190))
        d.text((4, y - 2), e["src"][:9], fill=(170, 170, 180))
    im.save(png)


AUDIO_ONLY = "--audio-only" in sys.argv

if __name__ == "__main__":
    for p in sys.argv[1:]:
        if not p.startswith("--"):
            render(p)
