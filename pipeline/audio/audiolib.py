"""Shared DSP / measurement helpers for the Sunturn audio pipeline (generate.py, analyze.py).

All audio is handled as float32 numpy arrays shaped (frames, channels) at 44.1 kHz.
Loudness is measured with ffmpeg's ebur128 filter so numbers match the rest of the toolchain.
"""
from __future__ import annotations

import os
import re
import subprocess
import tempfile

import numpy as np
import soundfile as sf
from scipy import signal
from scipy.ndimage import minimum_filter1d

SR = 44100


# ----------------------------------------------------------------------------- io
def _ffmpeg_decode(path: str, sr: int = SR) -> np.ndarray:
    """Decode any file ffmpeg understands to float32 (frames, ch) at sr."""
    with tempfile.TemporaryDirectory(prefix="st_dec_") as td:
        out = os.path.join(td, "d.wav")
        subprocess.run(["ffmpeg", "-v", "error", "-y", "-i", path, "-ar", str(sr), "-c:a", "pcm_f32le", out],
                       check=True)
        x, _ = sf.read(out, dtype="float32", always_2d=True)
    return x


def load(path: str, raw_pcm: dict | None = None) -> np.ndarray:
    """Load audio as float32 (frames, ch) at 44.1 kHz.

    raw_pcm: for headerless PCM downloads, {"sr": int, "channels": int} (16-bit LE)."""
    if raw_pcm:
        b = open(path, "rb").read()
        ch = int(raw_pcm["channels"])
        n = len(b) // (2 * ch)
        x = np.frombuffer(b[: n * 2 * ch], dtype="<i2").astype(np.float32).reshape(n, ch) / 32768.0
        return resample(x, int(raw_pcm["sr"]))
    try:
        x, sr = sf.read(path, dtype="float32", always_2d=True)
        return resample(x, sr)
    except Exception:  # mp3 etc.
        return _ffmpeg_decode(path)


def resample(x: np.ndarray, sr: int) -> np.ndarray:
    if sr == SR:
        return x.astype(np.float32)
    g = np.gcd(SR, sr)
    return signal.resample_poly(x, SR // g, sr // g, axis=0).astype(np.float32)


def to_channels(x: np.ndarray, ch: int) -> np.ndarray:
    if x.shape[1] == ch:
        return x
    if ch == 1:
        return x.mean(axis=1, keepdims=True)
    return np.repeat(x[:, :1], ch, axis=1) if x.shape[1] == 1 else x[:, :ch]


def write_wav16(path: str, x: np.ndarray) -> None:
    os.makedirs(os.path.dirname(path), exist_ok=True)
    rng = np.random.default_rng(1234)  # deterministic TPDF dither
    d = (rng.random(x.shape) - rng.random(x.shape)) / 32768.0
    y = np.clip(x + d, -1.0, 32767 / 32768)
    tmp = path + ".tmp.wav"
    sf.write(tmp, y, SR, subtype="PCM_16")
    os.replace(tmp, path)


def write_ogg(path: str, x: np.ndarray, quality: int = 6) -> None:
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with tempfile.TemporaryDirectory(prefix="st_enc_") as td:
        w = os.path.join(td, "in.wav")
        sf.write(w, x, SR, subtype="FLOAT")
        tmp = os.path.join(td, "out.ogg")
        subprocess.run(["ffmpeg", "-v", "error", "-y", "-i", w, "-c:a", "libvorbis", "-q:a", str(quality),
                        "-ar", str(SR), "-ac", str(x.shape[1]), tmp], check=True)
        t = path + ".tmp"
        with open(tmp, "rb") as fi, open(t, "wb") as fo:
            fo.write(fi.read())
        os.replace(t, path)


# ----------------------------------------------------------------------------- measurement
_I = re.compile(r"I:\s+(-?[\d.]+|-inf) LUFS")
_PK = re.compile(r"Peak:\s+(-?[\d.]+|-inf) dBFS")


def ebur128(x: np.ndarray) -> dict:
    """Integrated loudness (LUFS) and true peak (dBTP) via ffmpeg ebur128."""
    with tempfile.TemporaryDirectory(prefix="st_r128_") as td:
        w = os.path.join(td, "m.wav")
        sf.write(w, x, SR, subtype="FLOAT")
        r = subprocess.run(["ffmpeg", "-hide_banner", "-nostats", "-i", w, "-filter_complex",
                            "ebur128=peak=true", "-f", "null", "-"], capture_output=True, text=True)
    txt = r.stderr
    summ = txt[txt.rfind("Summary:"):]
    i = _I.search(summ)
    p = _PK.search(summ)
    f = lambda m: (float("-inf") if m.group(1) == "-inf" else float(m.group(1))) if m else float("nan")
    return {"lufs": f(i), "true_peak_db": f(p)}


def db(v: float) -> float:
    return 20.0 * np.log10(max(float(v), 1e-12))


def rms_db(x: np.ndarray) -> float:
    return db(np.sqrt(np.mean(np.square(x, dtype=np.float64))) if x.size else 0.0)


def peak_db(x: np.ndarray) -> float:
    return db(np.max(np.abs(x)) if x.size else 0.0)


def envelope_db(x: np.ndarray, win_s: float = 0.005) -> np.ndarray:
    """Per-sample-ish RMS envelope in dB (hop = win)."""
    m = x.mean(axis=1) if x.ndim == 2 else x
    w = max(1, int(win_s * SR))
    n = len(m) // w
    if n == 0:
        return np.array([rms_db(m)])
    e = np.sqrt(np.mean(np.square(m[: n * w].reshape(n, w), dtype=np.float64), axis=1))
    return 20 * np.log10(np.maximum(e, 1e-9))


def leading_silence_ms(x: np.ndarray, rel_db: float = -40.0) -> float:
    """Time until the signal first exceeds (peak + rel_db)."""
    a = np.abs(x).max(axis=1)
    thr = a.max() * 10 ** (rel_db / 20)
    idx = np.argmax(a > thr) if np.any(a > thr) else len(a)
    return 1000.0 * idx / SR


def band_spectrum(x: np.ndarray, n_bands: int = 24) -> np.ndarray:
    """Log-magnitude spectrum in log-spaced bands (40 Hz .. 18 kHz) of a short mono window."""
    m = x.mean(axis=1) if x.ndim == 2 else x
    m = m * np.hanning(len(m))
    sp = np.abs(np.fft.rfft(m)) ** 2
    f = np.fft.rfftfreq(len(m), 1 / SR)
    edges = np.geomspace(40, 18000, n_bands + 1)
    out = np.empty(n_bands)
    for i in range(n_bands):
        sel = (f >= edges[i]) & (f < edges[i + 1])
        out[i] = 10 * np.log10(sp[sel].sum() + 1e-12) if np.any(sel) else -120
    return out


def seam_metrics(x: np.ndarray, win_s: float = 0.05) -> dict:
    """Continuity of a loop across its wrap point, relative to the file's own internal variation.

    level_jump_db  |RMS(last 50 ms) - RMS(first 50 ms)|
    level_ratio    level jump / 95th percentile of jumps between adjacent 50 ms windows inside the file
    spec_dist_db   mean |band spectrum diff| between last and first 50 ms
    spec_ratio     spec distance / 95th percentile of adjacent-window distances inside the file
    click_ratio    largest sample-to-sample step within +-2 ms of the wrap / 99.9th pct of steps in the file
    score          max of the three ratios (<= 1.0 means the seam is no worse than an ordinary moment)
    """
    w = int(win_s * SR)
    n = len(x)
    head, tail = x[:w], x[-w:]
    lj = abs(rms_db(tail) - rms_db(head))
    sd = float(np.mean(np.abs(band_spectrum(tail) - band_spectrum(head))))
    # internal adjacent-window statistics
    k = n // w
    lv = [rms_db(x[i * w:(i + 1) * w]) for i in range(k)]
    sp = [band_spectrum(x[i * w:(i + 1) * w]) for i in range(k)]
    adj_l = np.abs(np.diff(lv))
    adj_s = np.array([np.mean(np.abs(sp[i + 1] - sp[i])) for i in range(k - 1)])
    l95 = float(np.percentile(adj_l, 95)) + 0.25
    s95 = float(np.percentile(adj_s, 95)) + 0.25
    m = x.mean(axis=1)
    d = np.abs(np.diff(m))
    ref = float(np.percentile(d, 99.9)) + 1e-9
    wrap = np.concatenate([m[-int(0.002 * SR):], m[: int(0.002 * SR)]])
    cr = float(np.max(np.abs(np.diff(wrap)))) / ref
    out = {"level_jump_db": round(lj, 2), "level_ratio": round(lj / l95, 2), "spec_dist_db": round(sd, 2),
           "spec_ratio": round(sd / s95, 2), "click_ratio": round(cr, 2)}
    out["score"] = round(max(out["level_ratio"], out["spec_ratio"], out["click_ratio"]), 2)
    return out


# ----------------------------------------------------------------------------- processing
def remove_dc(x: np.ndarray) -> np.ndarray:
    return (x - x.mean(axis=0, keepdims=True)).astype(np.float32)


def highpass(x: np.ndarray, hz: float = 30.0) -> np.ndarray:
    sos = signal.butter(2, hz, "highpass", fs=SR, output="sos")
    return signal.sosfiltfilt(sos, x, axis=0).astype(np.float32)


def fade(x: np.ndarray, fin_s: float, fout_s: float) -> np.ndarray:
    y = x.copy()
    a = min(int(fin_s * SR), len(y) // 2)
    b = min(int(fout_s * SR), len(y) // 2)
    if a > 0:
        y[:a] *= (np.sin(np.linspace(0, np.pi / 2, a)) ** 2)[:, None]
    if b > 0:
        y[-b:] *= (np.cos(np.linspace(0, np.pi / 2, b)) ** 2)[:, None]
    return y


def loop_xfade(x: np.ndarray, start: int, end: int, xf: int) -> np.ndarray:
    """Seamless loop of x[start:end]: the material right after `end` is equal-power cross-faded into the head,
    so sample end-1 is followed (on wrap) by audio that continues it. Requires end + xf <= len(x)."""
    assert end + xf <= len(x) and end - start > 2 * xf
    y = x[start:end].copy()
    t = np.linspace(0, 1, xf, endpoint=False)[:, None]
    y[:xf] = x[start:start + xf] * np.sin(t * np.pi / 2) + x[end:end + xf] * np.cos(t * np.pi / 2)
    return y


def onsets(x: np.ndarray, min_gap_s: float = 0.2, rel_db: float = -24.0, hop_s: float = 0.005) -> list[int]:
    """Simple energy onset detector: frames where the envelope rises through (peak + rel_db) after a quieter gap."""
    e = envelope_db(x, hop_s)
    thr = e.max() + rel_db
    hop = int(hop_s * SR)
    res, last = [], -10 ** 9
    for i in range(1, len(e)):
        if e[i] >= thr and e[i - 1] < thr and (i - last) * hop_s >= min_gap_s:
            res.append(i * hop)
            last = i
    return res


def gain_to_lufs(x: np.ndarray, target: float, tp_ceiling: float = -1.0) -> tuple[np.ndarray, dict]:
    # iterate: very quiet material sits under the -70 LUFS absolute gate before gain, so one pass undershoots
    y = x
    m = ebur128(y)
    for _ in range(4):
        if not np.isfinite(m["lufs"]):
            y = y * 10 ** (30 / 20)
        else:
            g = target - m["lufs"]
            if abs(g) < 0.15:
                break
            y = y * (10 ** (g / 20))
            if m["true_peak_db"] + g > tp_ceiling:  # soft limiting of the rare peaks only
                y = soft_limit(y, tp_ceiling - 0.3)
        m = ebur128(y)
    # intersample overs (crackle, clicks): pull sample peaks down until the true peak is under the ceiling
    for _ in range(4):
        if not m["true_peak_db"] > tp_ceiling - 0.5:
            break
        y = soft_limit(y, peak_db(y) - (m["true_peak_db"] - tp_ceiling) - 0.8)
        m = ebur128(y)
    return y.astype(np.float32), m


def soft_limit(x: np.ndarray, ceiling_db: float) -> np.ndarray:
    """Smooth gain-riding limiter (look-ahead envelope, 5 ms attack, 80 ms release), sample-exact length."""
    c = 10 ** (ceiling_db / 20)
    a = np.abs(x).max(axis=1)
    need = np.minimum(1.0, c / np.maximum(a, 1e-9))
    la = int(0.005 * SR)
    need = minimum_filter1d(need, 2 * la + 1)
    g = np.empty_like(need)
    rel = np.exp(-1 / (0.08 * SR))
    cur = 1.0
    for i in range(len(need)):
        cur = need[i] if need[i] < cur else need[i] + (cur - need[i]) * rel
        g[i] = cur
    return (x * g[:, None]).astype(np.float32)

