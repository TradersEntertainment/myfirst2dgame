"""Sunturn synth DSP library: oscillators, modal model, envelopes, filters, reverb, dither, I/O.

Everything is float64 internally (well above 24-bit precision) and fully deterministic:
every random source takes an explicit seed.  Stereo signals are arrays of shape (n, 2).
"""
from __future__ import annotations

import os
import subprocess
import numpy as np
import scipy.signal as sps
import soundfile as sf

SR = 44100
TAU = 2.0 * np.pi
A4 = 440.0
NOTE_NAMES = ["c", "cs", "d", "ds", "e", "f", "fs", "g", "gs", "a", "as", "b"]
C_MAJOR = [0, 2, 4, 5, 7, 9, 11]
C_PENTA = [0, 2, 4, 7, 9]


# ----------------------------------------------------------------------------- pitch helpers
def mtof(m: float) -> float:
    return A4 * 2.0 ** ((m - 69.0) / 12.0)


def note_name(m: int) -> str:
    return f"{NOTE_NAMES[m % 12]}{m // 12 - 1}"


def diatonic(lo: int, hi: int, scale=C_MAJOR):
    return [m for m in range(lo, hi + 1) if (m % 12) in scale]


def cents(f: float, ref: float) -> float:
    return 1200.0 * np.log2(f / ref)


def rng(seed: int) -> np.random.Generator:
    return np.random.default_rng(seed)


def t_axis(dur: float) -> np.ndarray:
    return np.arange(int(round(dur * SR))) / SR


def db(x: float) -> float:
    return 20.0 * np.log10(max(x, 1e-12))


def undb(d: float) -> float:
    return 10.0 ** (d / 20.0)


# ----------------------------------------------------------------------------- envelopes
def adsr(n: int, a: float, d: float, s: float, r: float, hold: float | None = None) -> np.ndarray:
    """Smooth (raised-cosine) ADSR; times in seconds; total length n samples."""
    env = np.zeros(n)
    na, nd, nr = int(a * SR), int(d * SR), int(r * SR)
    nh = n - na - nd - nr if hold is None else int(hold * SR)
    nh = max(nh, 0)
    i = 0
    if na:
        env[:na] = 0.5 - 0.5 * np.cos(np.linspace(0, np.pi, na))
    i = na
    if nd:
        env[i:i + nd] = s + (1 - s) * (0.5 + 0.5 * np.cos(np.linspace(0, np.pi, nd)))
    i += nd
    env[i:i + nh] = s
    i += nh
    seg = env[i:i + nr]
    if len(seg):
        env[i:i + len(seg)] = s * (0.5 + 0.5 * np.cos(np.linspace(0, np.pi, len(seg))))
    return env


def smooth_curve(points, n: int) -> np.ndarray:
    """Piecewise-cosine curve through (time_s, value) points, length n samples."""
    t = np.arange(n) / SR
    pts = sorted(points)
    out = np.full(n, pts[-1][1], dtype=float)
    out[t < pts[0][0]] = pts[0][1]
    for (t0, v0), (t1, v1) in zip(pts[:-1], pts[1:]):
        m = (t >= t0) & (t < t1)
        u = (t[m] - t0) / max(t1 - t0, 1e-9)
        out[m] = v0 + (v1 - v0) * (0.5 - 0.5 * np.cos(np.pi * u))
    return out


def fade(x: np.ndarray, fin: float = 0.0, fout: float = 0.0) -> np.ndarray:
    x = x.copy()
    ni, no = int(fin * SR), int(fout * SR)
    if ni:
        w = 0.5 - 0.5 * np.cos(np.linspace(0, np.pi, ni))
        x[:ni] *= w[:, None] if x.ndim == 2 else w
    if no:
        w = 0.5 + 0.5 * np.cos(np.linspace(0, np.pi, no))
        x[-no:] *= w[:, None] if x.ndim == 2 else w
    return x


# ----------------------------------------------------------------------------- oscillators / noise
def sine(f, t, phase=0.0):
    return np.sin(TAU * f * t + phase)


def white(n: int, seed: int) -> np.ndarray:
    return rng(seed).standard_normal(n)


def colored_noise(n: int, seed: int, slope_db_oct: float = -3.0, periodic: bool = True) -> np.ndarray:
    """Noise with a spectral tilt, built in the frequency domain (exactly periodic over n)."""
    r = rng(seed)
    spec = r.standard_normal(n // 2 + 1) + 1j * r.standard_normal(n // 2 + 1)
    f = np.fft.rfftfreq(n, 1 / SR)
    f[0] = f[1]
    spec *= (f / 1000.0) ** (slope_db_oct / 6.0206)
    spec[0] = 0
    x = np.fft.irfft(spec, n)
    return x / (np.std(x) + 1e-12)


def band_noise_periodic(n: int, seed: int, fc: float, bw: float) -> np.ndarray:
    """Gaussian-band noise centred on fc (Hz) with bandwidth bw, periodic over n samples."""
    r = rng(seed)
    f = np.fft.rfftfreq(n, 1 / SR)
    mag = np.exp(-0.5 * ((f - fc) / (bw / 2.355)) ** 2)
    spec = (r.standard_normal(len(f)) + 1j * r.standard_normal(len(f))) * mag
    spec[0] = 0
    x = np.fft.irfft(spec, n)
    return x / (np.std(x) + 1e-12)


# ----------------------------------------------------------------------------- filters
def biquad(kind: str, f0: float, q: float = 0.707, gain_db: float = 0.0):
    """RBJ cookbook biquad -> (b, a)."""
    w = TAU * f0 / SR
    cw, sw = np.cos(w), np.sin(w)
    al = sw / (2 * q)
    A = 10 ** (gain_db / 40)
    if kind == "lp":
        b = [(1 - cw) / 2, 1 - cw, (1 - cw) / 2]; a = [1 + al, -2 * cw, 1 - al]
    elif kind == "hp":
        b = [(1 + cw) / 2, -(1 + cw), (1 + cw) / 2]; a = [1 + al, -2 * cw, 1 - al]
    elif kind == "bp":
        b = [al, 0, -al]; a = [1 + al, -2 * cw, 1 - al]
    elif kind == "peak":
        b = [1 + al * A, -2 * cw, 1 - al * A]; a = [1 + al / A, -2 * cw, 1 - al / A]
    elif kind == "lowshelf":
        sq = 2 * np.sqrt(A) * al
        b = [A * ((A + 1) - (A - 1) * cw + sq), 2 * A * ((A - 1) - (A + 1) * cw), A * ((A + 1) - (A - 1) * cw - sq)]
        a = [(A + 1) + (A - 1) * cw + sq, -2 * ((A - 1) + (A + 1) * cw), (A + 1) + (A - 1) * cw - sq]
    elif kind == "highshelf":
        sq = 2 * np.sqrt(A) * al
        b = [A * ((A + 1) + (A - 1) * cw + sq), -2 * A * ((A - 1) + (A + 1) * cw), A * ((A + 1) + (A - 1) * cw - sq)]
        a = [(A + 1) - (A - 1) * cw + sq, 2 * ((A - 1) - (A + 1) * cw), (A + 1) - (A - 1) * cw - sq]
    else:
        raise ValueError(kind)
    b, a = np.array(b), np.array(a)
    return b / a[0], a / a[0]


def filt(x, kind, f0, q=0.707, gain_db=0.0):
    b, a = biquad(kind, f0, q, gain_db)
    return sps.lfilter(b, a, x, axis=0)


def tv_bandpass_fast(x: np.ndarray, fc: np.ndarray, q: float, block: int = 64, order: int = 2) -> np.ndarray:
    """Block-wise time-varying biquad band-pass (coefficients updated every `block` samples,
    filter state carried across) - fast enough for long signals."""
    out = np.zeros_like(x)
    zis = [np.zeros(2) for _ in range(order // 2)]
    for s in range(0, len(x), block):
        e = min(s + block, len(x))
        b, a = biquad("bp", float(np.clip(fc[s], 30, SR * 0.45)), q)
        y = x[s:e]
        for k in range(len(zis)):  # cascaded sections -> steeper skirts
            y, zis[k] = sps.lfilter(b, a, y, zi=zis[k])
        out[s:e] = y
    return out


# ----------------------------------------------------------------------------- modal synthesis
def modal(modes, dur: float, seed: int = 0, onset_ms: float = 0.0) -> np.ndarray:
    """Sum of exponentially decaying sinusoids.

    modes: iterable of dicts {f, amp, t60, phase?, rise?}.  `rise` (s) gives a slow
    energy-transfer bloom: amplitude follows (1-exp(-t/rise)) * exp(-t/tau).
    Returns mono float64.
    """
    t = t_axis(dur)
    r = rng(seed)
    out = np.zeros_like(t)
    for m in modes:
        f = m["f"]
        if f >= SR * 0.47:
            continue
        tau = m["t60"] / 6.9078
        ph = m.get("phase", 0.0)  # impulsive excitation: every mode starts at zero displacement
        env = np.exp(-t / tau)
        if m.get("rise"):
            env = env * (1.0 - np.exp(-t / m["rise"]))
        out += m["amp"] * env * np.sin(TAU * f * t + ph)
    # never stop a ringing mode dead: a short raised-cosine fade over the last 8 % (max 1 s)
    nf = min(int(0.08 * len(t)), SR)
    if nf > 1:
        out[-nf:] *= 0.5 + 0.5 * np.cos(np.linspace(0, np.pi, nf))
    return out


def split_pair(f: float, amp: float, t60: float, beat_hz: float, balance: float = 0.5):
    """A degenerate mode split into two close modes -> slow beating at beat_hz.

    balance == 0.5: equal pair placed symmetrically around f (full-depth beating).
    otherwise: the STRONGER component sits exactly on f and the weaker partner beat_hz above.
    With unequal partners the ear (and the phase-average frequency) follows the stronger
    component, so this keeps the perceived pitch exactly on f while the beating stays partial.
    """
    if balance == 0.5 or beat_hz == 0:
        return [dict(f=f - beat_hz / 2, amp=amp * 0.5, t60=t60),
                dict(f=f + beat_hz / 2, amp=amp * 0.5, t60=t60)]
    strong = max(balance, 1 - balance)
    return [dict(f=f, amp=amp * strong, t60=t60),
            dict(f=f + beat_hz, amp=amp * (1 - strong), t60=t60)]


def mallet_pulse(contact_ms: float, power: float = 1.5) -> np.ndarray:
    """Force pulse of a mallet contact (half-sine^power).  Longer contact = softer mallet."""
    n = max(int(contact_ms * 1e-3 * SR), 2)
    p = np.sin(np.linspace(0, np.pi, n)) ** power
    return p / p.sum()


def strike(ir: np.ndarray, contact_ms: float, power: float = 1.5) -> np.ndarray:
    """Excite a modal impulse response with a mallet contact force (convolution)."""
    return sps.fftconvolve(ir, mallet_pulse(contact_ms, power))[: len(ir)]


# ----------------------------------------------------------------------------- stereo / space
def pan(x: np.ndarray, p: float = 0.0) -> np.ndarray:
    """Equal-power pan, p in [-1, 1]."""
    a = (p + 1) * np.pi / 4
    return np.stack([x * np.cos(a), x * np.sin(a)], axis=1)


def widen(x: np.ndarray, ms: float = 0.35, seed: int = 0) -> np.ndarray:
    """Mono -> stereo with tiny inter-channel delay and complementary all-pass colour."""
    d = int(ms * 1e-3 * SR)
    l = x
    r = np.concatenate([np.zeros(d), x[:-d]]) if d else x
    b1, a1 = biquad("peak", 1800 + 600 * (seed % 3), 1.2, 1.2)
    b2, a2 = biquad("peak", 1800 + 600 * (seed % 3), 1.2, -1.2)
    return np.stack([sps.lfilter(b1, a1, l), sps.lfilter(b2, a2, r)], axis=1)


def room_ir(seed: int, rt60: float = 0.9, er_ms=(7, 60), n_er: int = 14, size: float = 1.0,
            damp_hz: float = 6000.0, tail_gain: float = 0.35, predelay_ms: float = 4.0) -> np.ndarray:
    """Stereo impulse response: discrete early reflections + decorrelated, darkening noise tail.
    The direct path is NOT included (wet only)."""
    r = rng(seed)
    n = int((predelay_ms * 1e-3 + rt60 * 1.3) * SR) + 1
    ir = np.zeros((n, 2))
    pd = int(predelay_ms * 1e-3 * SR)
    for ch in range(2):
        times = np.sort(r.uniform(er_ms[0], er_ms[1] * size, n_er)) * 1e-3
        for k, tt in enumerate(times):
            i = pd + int(tt * SR)
            if i < n:
                ir[i, ch] += r.choice([-1, 1]) * 0.55 * (1 - tt / (er_ms[1] * 1e-3 * size * 1.4)) ** 1.5
        nz = r.standard_normal(n)
        tt = np.arange(n) / SR
        env = np.exp(-tt * 6.9078 / rt60) * (1 - np.exp(-tt / 0.012))
        tail = nz * env
        # frequency-dependent decay: progressively low-passed tail
        lp_early = filt(tail, "lp", damp_hz, 0.6)
        lp_late = filt(tail, "lp", damp_hz * 0.35, 0.6)
        w = np.clip(tt / rt60, 0, 1)
        tail = lp_early * (1 - w) + lp_late * w
        ir[pd:, ch] += tail_gain * tail[: n - pd] * 0.06
    return ir


def reverb(x: np.ndarray, ir: np.ndarray, wet: float = 0.2, circular: bool = False) -> np.ndarray:
    """Convolve (mono or stereo) x with a stereo IR, mix wet with dry. Output stereo, length
    len(x) + len(ir) (or len(x) when circular, for loops)."""
    if x.ndim == 1:
        x = np.stack([x, x], axis=1)
    n = len(x)
    if circular:
        out = np.zeros((n, 2))
        for ch in range(2):
            h = ir[:, ch]
            if len(h) > n:  # fold longer IRs onto the loop length
                h = np.pad(h, (0, (-len(h)) % n)).reshape(-1, n).sum(0)
            X = np.fft.rfft(x[:, ch])
            H = np.fft.rfft(h, n)
            out[:, ch] = np.fft.irfft(X * H, n)
        return x + wet * out
    m = n + len(ir) - 1
    out = np.zeros((m, 2))
    out[:n] += x
    for ch in range(2):
        out[:, ch] += wet * sps.fftconvolve(x[:, ch], ir[:, ch])[:m]
    return out


# ----------------------------------------------------------------------------- finishing
def trim_tail(x: np.ndarray, floor_db: float = -84.0, pad_s: float = 0.06) -> np.ndarray:
    """Cut after the last sample above floor_db (relative to full scale), keep pad_s, fade it."""
    a = np.abs(x).max(axis=1) if x.ndim == 2 else np.abs(x)
    idx = np.nonzero(a > undb(floor_db))[0]
    end = (idx[-1] if len(idx) else 0) + int(pad_s * SR)
    end = min(end, len(x))
    y = x[:end]
    return fade(y, 0, min(pad_s, len(y) / SR / 2))


def tpdf_dither_16(x: np.ndarray, seed: int) -> np.ndarray:
    """Float [-1,1] -> int16 with triangular-PDF dither (+-1 LSB)."""
    r = rng(seed)
    lsb = 1.0 / 32768.0
    d = (r.uniform(-0.5, 0.5, x.shape) + r.uniform(-0.5, 0.5, x.shape)) * lsb
    y = np.round((x + d) * 32767.0)
    return np.clip(y, -32768, 32767).astype(np.int16)


def write_wav(path: str, x: np.ndarray, seed: int) -> None:
    os.makedirs(os.path.dirname(path), exist_ok=True)
    sf.write(path, tpdf_dither_16(x, seed), SR, subtype="PCM_16")


def write_ogg(path: str, x: np.ndarray, seed: int, quality: int = 6) -> None:
    """OGG Vorbis q6 via ffmpeg/libvorbis from a dithered 16-bit intermediate."""
    os.makedirs(os.path.dirname(path), exist_ok=True)
    tmp = path + ".tmp.wav"
    sf.write(tmp, tpdf_dither_16(x, seed), SR, subtype="PCM_16")
    subprocess.run(["ffmpeg", "-y", "-loglevel", "error", "-i", tmp, "-c:a", "libvorbis",
                    "-q:a", str(quality), "-map_metadata", "-1", "-fflags", "+bitexact",
                    "-flags:a", "+bitexact", path], check=True)
    os.remove(tmp)
