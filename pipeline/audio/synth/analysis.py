"""Measurement + inspection tools: pitch, loudness (BS.1770), peaks, tails, loop seams,
spectrogram/waveform contact sheets (PIL).  We cannot listen, so we measure and look."""
from __future__ import annotations

import numpy as np
import scipy.signal as sps
import soundfile as sf
from PIL import Image, ImageDraw, ImageFont

from dsp import SR, cents, db


def load(path):
    x, sr = sf.read(path, always_2d=True, dtype="float64")
    assert sr == SR, (path, sr)
    return x


# ----------------------------------------------------------------------------- pitch
def peak_freq(x: np.ndarray, t0: float, t1: float, fmin: float, fmax: float):
    """Strongest spectral peak in [fmin, fmax] over the segment [t0, t1] s.
    Gaussian window + log-parabolic interpolation (exact for a Gaussian main lobe)."""
    m = x.mean(axis=1) if x.ndim == 2 else x
    seg = m[int(t0 * SR): int(t1 * SR)]
    n = len(seg)
    w = sps.windows.gaussian(n, std=n / 8)
    nfft = 1 << int(np.ceil(np.log2(n * 8)))
    S = np.abs(np.fft.rfft(seg * w, nfft)) + 1e-300
    f = np.fft.rfftfreq(nfft, 1 / SR)
    band = np.nonzero((f >= fmin) & (f <= fmax))[0]
    k = band[np.argmax(S[band])]
    a, b, c = np.log(S[k - 1]), np.log(S[k]), np.log(S[k + 1])
    p = 0.5 * (a - c) / (a - 2 * b + c)
    return (k + p) * SR / nfft, 20 * np.log10(S[k])


def dominant_partial(x, t0, t1, fmin=40.0, fmax=12000.0):
    """Frequency of the strongest peak overall (to show which partial dominates)."""
    return peak_freq(x, t0, t1, fmin, fmax)


def autocorr_pitch(x, t0, t1, fmin, fmax, band=True):
    """Normalised-autocorrelation pitch (cross-check), parabolic lag interpolation."""
    m = x.mean(axis=1) if x.ndim == 2 else x
    seg = m[int(t0 * SR): int(t1 * SR)]
    if band:  # isolate the fundamental region so inharmonic partials cannot bias the lag
        f0 = np.sqrt(fmin * fmax)
        sos = sps.butter(4, [f0 / 1.06, f0 * 1.06], "bandpass", fs=SR, output="sos")
        seg = sps.sosfiltfilt(sos, seg)
    seg = seg - seg.mean()
    n = len(seg)
    r = np.fft.irfft(np.abs(np.fft.rfft(seg, 2 * n)) ** 2)[:n]
    r /= r[0] + 1e-300
    lo, hi = int(SR / fmax), int(SR / fmin)
    k = lo + int(np.argmax(r[lo:hi]))
    a, b, c = r[k - 1], r[k], r[k + 1]
    p = 0.5 * (a - c) / (a - 2 * b + c)
    return SR / (k + p)


# ----------------------------------------------------------------------------- loudness
def _kweight(x):
    # BS.1770 K-weighting designed for any SR (same analog prototypes as pyloudnorm)
    def shelf():
        G, Q, fc = 3.99984385397, 0.7071752369554193, 1681.974450955533
        K = np.tan(np.pi * fc / SR); Vh = 10 ** (G / 20); Vb = Vh ** 0.499666774155
        a0 = 1 + K / Q + K * K
        b = [(Vh + Vb * K / Q + K * K) / a0, 2 * (K * K - Vh) / a0, (Vh - Vb * K / Q + K * K) / a0]
        a = [1, 2 * (K * K - 1) / a0, (1 - K / Q + K * K) / a0]
        return b, a

    def hp():
        Q, fc = 0.5003270373253953, 38.13547087613982
        K = np.tan(np.pi * fc / SR)
        a0 = 1 + K / Q + K * K
        return [1, -2, 1], [1, 2 * (K * K - 1) / a0, (1 - K / Q + K * K) / a0]

    b, a = shelf(); y = sps.lfilter(b, a, x, axis=0)
    b, a = hp(); return sps.lfilter(b, a, y, axis=0)


def lufs(x: np.ndarray) -> float:
    """Integrated loudness, BS.1770-4 gating.  Short files are zero-padded to one 400 ms block."""
    if x.ndim == 1:
        x = x[:, None]
    blk = int(0.4 * SR)
    if len(x) < blk:
        x = np.pad(x, ((0, blk - len(x)), (0, 0)))
    y = _kweight(x)
    hop = blk // 4
    starts = range(0, len(y) - blk + 1, hop)
    z = np.array([np.mean(y[s:s + blk] ** 2, axis=0).sum() for s in starts])
    L = -0.691 + 10 * np.log10(z + 1e-30)
    g = z[L > -70]
    if not len(g):
        return -99.0
    rel = -0.691 + 10 * np.log10(g.mean()) - 10
    g2 = z[(L > -70) & (L > rel)]
    return float(-0.691 + 10 * np.log10(g2.mean()))


def momentary_max(x: np.ndarray) -> float:
    """Maximum momentary loudness (400 ms K-weighted window, 10 ms hop), LUFS.
    Robust for decaying one-shots, unlike integrated loudness whose -70 LUFS absolute gate
    can flip on the quiet tail; used to loudness-match playable note sets."""
    if x.ndim == 1:
        x = x[:, None]
    blk = int(0.4 * SR)
    if len(x) < blk:
        x = np.pad(x, ((0, blk - len(x)), (0, 0)))
    y = (_kweight(x) ** 2).sum(axis=1)
    c = np.concatenate([[0.0], np.cumsum(y)])
    hop = int(0.01 * SR)
    s = np.arange(0, len(y) - blk + 1, hop)
    z = (c[s + blk] - c[s]) / blk
    return float(-0.691 + 10 * np.log10(z.max() + 1e-30))


def peak_db(x):
    return db(float(np.abs(x).max()))


def tail_db(x, ms=50.0):
    """RMS level (dBFS) of the final `ms` milliseconds."""
    n = int(ms * 1e-3 * SR)
    return db(float(np.sqrt(np.mean(x[-n:] ** 2))))


def clip_count(x):
    return int(np.sum(np.abs(x) >= 0.99997))


# ----------------------------------------------------------------------------- loops
def seam_score(x: np.ndarray):
    """Loop seam metrics on a file meant to repeat end->start.
    jump_ratio: |first-order step across the seam| / 99.9th pct of all steps (<1 is invisible).
    curv_ratio: same for the second difference (catches slope discontinuities).
    spec_ratio: max spectral flux at the seam / 95th pct of flux over the whole loop
                (<=1: the seam is no more of an event than the loop's own content)."""
    m = x.mean(axis=1) if x.ndim == 2 else x
    d = np.abs(np.diff(m))
    seam = abs(m[0] - m[-1])
    d2 = np.abs(np.diff(m, 2))
    seam2 = max(abs(m[1] - 2 * m[0] + m[-1]), abs(m[0] - 2 * m[-1] + m[-2]))
    # spectral flux with 2048 windows hop 512 on the looped signal
    xx = np.concatenate([m[-SR // 2:], m, m[: SR // 2]])
    f, t, Z = sps.stft(xx, SR, nperseg=2048, noverlap=1536)
    # floor 60 dB below the loudest bin so codec-emptied / near-silent bins cannot dominate
    mag = np.abs(Z)
    A = np.log(np.maximum(mag, mag.max() * 1e-3))
    flux = np.sqrt(np.mean(np.diff(A, axis=1) ** 2, axis=0))
    seam_t = (SR // 2) / SR
    tt = t[1:]
    seam_idx = np.argmin(np.abs(tt - seam_t))
    near = flux[max(seam_idx - 2, 0): seam_idx + 3].max()
    return dict(jump_ratio=float(seam / (np.percentile(d, 99.9) + 1e-12)),
                curv_ratio=float(seam2 / (np.percentile(d2, 99.9) + 1e-12)),
                spec_ratio=float(near / (np.percentile(flux, 95) + 1e-12)))


# ----------------------------------------------------------------------------- pictures
_CM = np.array([[0, 0, 4], [40, 11, 84], [101, 21, 110], [159, 42, 99], [212, 72, 66],
                [245, 125, 21], [250, 193, 39], [252, 255, 164]], float)


def _cmap(v):
    v = np.clip(v, 0, 1) * (len(_CM) - 1)
    i = np.minimum(v.astype(int), len(_CM) - 2)
    fr = (v - i)[..., None]
    return (_CM[i] * (1 - fr) + _CM[i + 1] * fr).astype(np.uint8)


def spectrogram_img(x, w=520, h=220, fmin=30.0, fmax=18000.0, rng_db=95.0, tmax=None):
    m = x.mean(axis=1) if x.ndim == 2 else x
    if tmax:
        m = np.pad(m, (0, max(0, int(tmax * SR) - len(m))))[: int(tmax * SR)]
    nper = 4096 if len(m) > SR * 3 else 2048
    f, t, Z = sps.stft(m, SR, nperseg=nper, noverlap=nper - max(len(m) // w, 64), window="hann")
    S = 20 * np.log10(np.abs(Z) + 1e-12)
    S -= S.max()
    # log-frequency resample
    fy = np.geomspace(fmin, fmax, h)[::-1]
    rows = np.array([np.interp(fy, f, S[:, j]) for j in range(S.shape[1])]).T
    cols = np.linspace(0, rows.shape[1] - 1, w)
    img = np.array([np.interp(cols, np.arange(rows.shape[1]), r) for r in rows])
    rgb = _cmap((img + rng_db) / rng_db)
    im = Image.fromarray(rgb, "RGB")
    d = ImageDraw.Draw(im)
    for fr in (100, 1000, 10000):
        y = int((np.log(fmax) - np.log(fr)) / (np.log(fmax) - np.log(fmin)) * (h - 1))
        d.line([(0, y), (6, y)], fill=(200, 200, 200))
        d.text((8, y - 6), {100: "100", 1000: "1k", 10000: "10k"}[fr], fill=(200, 200, 200))
    return im


def waveform_img(x, w=520, h=60, tmax=None):
    m = x if x.ndim == 2 else x[:, None]
    n = len(m) if not tmax else int(tmax * SR)
    im = Image.new("RGB", (w, h), (18, 18, 24))
    d = ImageDraw.Draw(im)
    # dB-scaled envelope (top half L, bottom half R) so tails are visible
    for ch in range(min(2, m.shape[1])):
        for px in range(w):
            a, b = int(px * n / w), int((px + 1) * n / w)
            seg = m[a:b, ch] if a < len(m) else np.zeros(1)
            v = np.abs(seg).max() if len(seg) else 0
            lv = np.clip((db(v) + 90) / 90, 0, 1)
            y0 = h // 2
            if ch == 0:
                d.line([(px, y0), (px, y0 - lv * (h // 2 - 1))], fill=(120, 200, 255))
            else:
                d.line([(px, y0), (px, y0 + lv * (h // 2 - 1))], fill=(255, 170, 120))
    return im


def contact_sheet(items, path, cols=3, w=520, h=220, title=""):
    """items: list of (label, x, tmax|None). Writes a PNG grid."""
    font = ImageFont.load_default()
    th = h + 60 + 18
    rows = (len(items) + cols - 1) // cols
    sheet = Image.new("RGB", (cols * (w + 10) + 10, rows * (th + 10) + 34), (10, 10, 14))
    d = ImageDraw.Draw(sheet)
    d.text((10, 10), title, fill=(255, 255, 255), font=font)
    for i, (label, x, tmax) in enumerate(items):
        cx, cy = 10 + (i % cols) * (w + 10), 30 + (i // cols) * (th + 10)
        d.text((cx, cy), label, fill=(230, 230, 230), font=font)
        sheet.paste(spectrogram_img(x, w, h, tmax=tmax), (cx, cy + 16))
        sheet.paste(waveform_img(x, w, 60, tmax=tmax), (cx, cy + 16 + h + 2))
    sheet.save(path)
    return path
