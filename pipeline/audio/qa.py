#!/opt/sunturn/venv/bin/python
"""Independent audio QA for Sunturn (does not reuse audiolib / synth.analysis on purpose).

    /opt/sunturn/venv/bin/python pipeline/audio/qa.py                 measure everything, cross-check manifest
    /opt/sunturn/venv/bin/python pipeline/audio/qa.py --only ID ...   restrict (prefix match)
    /opt/sunturn/venv/bin/python pipeline/audio/qa.py --sheets        also draw spectrogram contact sheets

Writes /tmp/sunturn-audioqa/qa_report.json and qa_report.txt (one line per file, PASS/WARN/FAIL + reasons).
Contact sheets go to previews/audio/<category>[_N].jpg.

Measurements per file
  ffprobe: container, codec, sample rate, channels, bit depth          (TECH_SPEC 6.3 contract)
  ffmpeg ebur128 (peak=true): integrated LUFS, true peak dBTP
  own numpy: duration, leading silence (first 5 ms window within 40 dB of the loudest), tail level
  (last 50 ms RMS relative to the loudest 50 ms), DC offset, clipped samples (|x| >= 0.999),
  spectral centroid + bandwidth (power-weighted, whole file), crest factor (sample peak / RMS)
  loops: seam on x||x (see seam()), tuned: pitch error (cents), one-shots: onset count (spectral flux).
"""
from __future__ import annotations

import argparse
import json
import os
import re
import subprocess
import sys
from concurrent.futures import ProcessPoolExecutor

import numpy as np
import soundfile as sf
from scipy.signal import butter, sosfiltfilt, find_peaks, stft

REPO = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
AUDIO = os.path.join(REPO, "Sunturn", "SourceAssets", "audio")
MANIFEST = os.path.join(AUDIO, "audio_manifest.json")
OUT = "/tmp/sunturn-audioqa"
PREV = os.path.join(REPO, "previews", "audio")
ID_RE = re.compile(r"^[a-z0-9_]+$")
NOTE = {"c": 0, "d": 2, "e": 4, "f": 5, "g": 7, "a": 9, "b": 11}


# ------------------------------------------------------------------ probing
def probe(p: str) -> dict:
    j = json.loads(subprocess.run(["ffprobe", "-v", "error", "-show_streams", "-show_format", "-of", "json", p],
                                  capture_output=True, text=True).stdout or "{}")
    st = (j.get("streams") or [{}])[0]
    fmt = j.get("format", {})
    bits = int(st.get("bits_per_raw_sample") or st.get("bits_per_sample") or 0)
    return {"container": fmt.get("format_name"), "codec": st.get("codec_name"), "sr": int(st.get("sample_rate", 0)),
            "ch": int(st.get("channels", 0)), "bits": bits, "bytes": int(fmt.get("size", 0))}


def ebur128(p: str) -> tuple[float, float]:
    r = subprocess.run(["ffmpeg", "-hide_banner", "-nostats", "-i", p, "-af", "ebur128=peak=true", "-f", "null", "-"],
                       capture_output=True, text=True).stderr
    summ = r[r.rfind("Summary:"):]
    i = re.search(r"I:\s+(-?[\d.]+|-inf) LUFS", summ)
    tp = re.search(r"Peak:\s+(-?[\d.]+|-inf) dBFS", summ)
    f = lambda m: float("-inf") if (m is None or m.group(1) == "-inf") else float(m.group(1))
    return f(i), f(tp)


# ------------------------------------------------------------------ helpers
def db(x):
    return 20 * np.log10(np.maximum(np.abs(x), 1e-12))


def win_rms_db(m: np.ndarray, sr: int, w_s: float) -> np.ndarray:
    w = max(1, int(w_s * sr))
    n = len(m) // w
    if n == 0:
        return np.array([db(np.sqrt(np.mean(m ** 2)) + 1e-12)])
    return 10 * np.log10(np.mean(m[: n * w].reshape(n, w) ** 2, axis=1) + 1e-20)


def spectrum_stats(m: np.ndarray, sr: int) -> tuple[float, float]:
    f, _, Z = stft(m, sr, nperseg=2048, noverlap=1024)
    P = np.mean(np.abs(Z) ** 2, axis=1)
    if P.sum() <= 0:
        return 0.0, 0.0
    c = float((f * P).sum() / P.sum())
    bw = float(np.sqrt(((f - c) ** 2 * P).sum() / P.sum()))
    return c, bw


def onsets(m: np.ndarray, sr: int) -> list[float]:
    """Spectral-flux onsets (log-magnitude, 512/128), peaks at least 120 ms apart that stand clearly
    above a moving median AND land on a frame whose level is within 30 dB of the file maximum."""
    if len(m) < 1024:
        return [0.0]
    f, t, Z = stft(m, sr, nperseg=512, noverlap=384, boundary=None)
    L = np.log1p(1000 * np.abs(Z))
    flux = np.maximum(np.diff(L, axis=1), 0).sum(axis=0)
    flux = np.concatenate([[flux[0]], flux])
    lvl = 10 * np.log10(np.mean(np.abs(Z) ** 2, axis=0) + 1e-20)
    k = 25
    pad = np.pad(flux, k, mode="edge")
    med = np.array([np.median(pad[i:i + 2 * k + 1]) for i in range(len(flux))])
    thr = med + 0.35 * flux.max()
    hop = 128 / sr
    pk, _ = find_peaks(flux, height=thr, distance=max(1, int(0.12 / hop)))
    # level of the frames that follow the onset (a quiet ripple in a decaying tail is not a new event)
    out = []
    for p in pk:
        after = lvl[p:p + int(0.03 / hop) + 1].max()
        if after > lvl.max() - 30:
            out.append(float(t[p]))
    return out or [0.0]


def seam(x: np.ndarray, sr: int) -> dict:
    """Measure the wrap of a loop on y = x||x at index N (the point where playback wraps).
    Four statistics are computed at the seam AND at ~150 random interior cut points of the same file, so the
    seam is judged against the file's own natural variation (wind gusts, cricket pulses, ticks):
      click_db : >3 kHz energy in a 6 ms window centred on the cut / mean >3 kHz energy of the 200 ms around it
      step     : |y[c] - y[c-1]| / 99.9th percentile of |diff| over the file
      level_db : |RMS dB of the 100 ms before - RMS dB of the 100 ms after|
      spec_db  : RMS log-spectral distance (29 log bands) between the 200 ms before and after
    For each, `*_pct` = share of interior cuts with a smaller value (100 = seam is more extreme than every
    interior cut).  `worst_pct` = max of the four."""
    m = x.mean(axis=1) if x.ndim > 1 else x
    N = len(m)
    y = np.concatenate([m, m, m[: int(0.3 * sr)]])
    h = sosfiltfilt(butter(4, 3000, "hp", fs=sr, output="sos"), y)
    h2 = h ** 2
    cs = np.concatenate([[0.0], np.cumsum(h2)])
    def mean_h(a, b):
        return (cs[b] - cs[a]) / max(1, b - a)
    w = int(0.006 * sr)
    W2 = int(0.1 * sr)
    p999 = np.percentile(np.abs(np.diff(m)), 99.9) + 1e-12
    edges = np.geomspace(60, sr / 2.2, 30)
    Ls = int(0.2 * sr)
    fs_ = np.fft.rfftfreq(Ls, 1 / sr)
    idx = np.digitize(fs_, edges)
    han = np.hanning(Ls)
    def bands(seg):
        A = np.abs(np.fft.rfft(seg * han)) ** 2
        return np.array([A[idx == i].mean() + 1e-12 if np.any(idx == i) else 1e-12 for i in range(1, len(edges))])
    Lr = int(0.1 * sr)
    def stats(c):
        loc = (mean_h(c - W2, c - w) + mean_h(c + w, c + W2)) / 2 + 1e-20
        click = 10 * np.log10(mean_h(c - w // 2, c + w // 2) / loc + 1e-12)
        step = abs(y[c] - y[c - 1]) / p999
        lv = abs(10 * np.log10((np.mean(y[c - Lr:c] ** 2) + 1e-20) / (np.mean(y[c:c + Lr] ** 2) + 1e-20)))
        sp = float(np.sqrt(np.mean((10 * np.log10(bands(y[c - Ls:c]) / bands(y[c:c + Ls]))) ** 2)))
        return np.array([click, step, lv, sp])
    rng = np.random.default_rng(1)
    lo, hi = Ls + W2 + 1, N - Ls - W2 - 1
    cuts = rng.integers(lo, hi, 150) if hi > lo + 10 else np.array([N // 2])
    ref = np.array([stats(int(c)) for c in cuts])
    s = stats(N)
    pct = [(ref[:, k] < s[k]).mean() * 100 for k in range(4)]
    names = ["click_db", "step", "level_db", "spec_db"]
    out = {n: round(float(v), 2) for n, v in zip(names, s)}
    out.update({n + "_pct": round(float(q), 1) for n, q in zip(names, pct)})
    out.update({n + "_p95": round(float(np.percentile(ref[:, k], 95)), 2) for k, n in enumerate(names)})
    out["worst_pct"] = round(float(max(pct)), 1)
    return out


def expected_midi(sid: str, entry: dict) -> int | None:
    if entry.get("midi_note") is not None:
        return int(entry["midi_note"])
    mm = re.search(r"_([a-g])(\d)$", sid)
    if mm:
        return 12 * (int(mm.group(2)) + 1) + NOTE[mm.group(1)]
    return None


def pitch_error(m: np.ndarray, sr: int, midi: int) -> dict:
    """Strongest spectral peak within +-150 cents of the expected fundamental in a 0.5 s window starting
    60 ms after the attack (long FFT, zero-padded, parabolic interpolation). Also reports whether that peak is
    at least -30 dB of the strongest peak of the spectrum (so a missing fundamental is caught)."""
    f0 = 440 * 2 ** ((midi - 69) / 12)
    a = int(np.argmax(np.abs(m))) + int(0.06 * sr)
    seg = m[a:a + int(0.5 * sr)]
    if len(seg) < 2048:
        seg = m[-int(0.5 * sr):]
    n = 1 << 19
    S = np.abs(np.fft.rfft(seg * np.hanning(len(seg)), n))
    f = np.fft.rfftfreq(n, 1 / sr)
    lo, hi = f0 * 2 ** (-1.5 / 12), f0 * 2 ** (1.5 / 12)
    band = np.nonzero((f >= lo) & (f <= hi))[0]
    i = band[np.argmax(S[band])]
    if 0 < i < len(S) - 1:
        a1, b1, c1 = np.log(S[i - 1] + 1e-20), np.log(S[i] + 1e-20), np.log(S[i + 1] + 1e-20)
        off = 0.5 * (a1 - c1) / (a1 - 2 * b1 + c1 + 1e-20)
    else:
        off = 0
    fe = (i + off) * sr / n
    rel = 20 * np.log10(S[i] / S.max())
    return {"expected_hz": round(f0, 2), "measured_hz": round(float(fe), 2),
            "cents": round(float(1200 * np.log2(fe / f0)), 1), "fund_rel_db": round(float(rel), 1)}


# ------------------------------------------------------------------ per-file
def load(p: str) -> tuple[np.ndarray, int]:
    try:
        x, sr = sf.read(p, dtype="float64", always_2d=True)
    except Exception:
        tmp = os.path.join(OUT, "dec_" + os.path.basename(p) + ".wav")
        subprocess.run(["ffmpeg", "-y", "-v", "error", "-i", p, "-c:a", "pcm_f32le", tmp], check=True)
        x, sr = sf.read(tmp, dtype="float64", always_2d=True)
        os.remove(tmp)
    return x, sr


def measure(args) -> dict:
    rel, entry = args
    p = os.path.join(AUDIO, rel)
    sid = os.path.splitext(os.path.basename(rel))[0]
    r = {"file": rel, "id": entry.get("id", sid) if entry else sid, "category": rel.split("/")[0]}
    r.update(probe(p))
    x, sr = load(p)
    m = x.mean(axis=1)
    r["duration_s"] = round(len(m) / sr, 3)
    r["lufs"], r["true_peak_db"] = ebur128(p)
    pk = float(np.abs(x).max())
    rms = float(np.sqrt(np.mean(x ** 2)))
    r["sample_peak_db"] = round(float(db(pk)), 2)
    r["crest_db"] = round(float(db(pk) - db(rms)), 1)
    env5 = win_rms_db(m, sr, 0.005)
    r["lead_silence_s"] = round(float(np.argmax(env5 > env5.max() - 40)) * 0.005, 3)
    env50 = win_rms_db(m, sr, 0.05)
    r["tail_rel_db"] = round(float(env50[-1] - env50.max()), 1)
    r["head_rel_db"] = round(float(env50[0] - env50.max()), 1)
    r["first_sample_db"] = round(float(db(np.abs(x[0]).max())), 1)
    r["last_sample_db"] = round(float(db(np.abs(x[-1]).max())), 1)
    r["dc"] = round(float(np.abs(x.mean(axis=0)).max()), 5)
    r["clipped"] = int(np.sum(np.abs(x) >= 0.999))
    c, bw = spectrum_stats(m, sr)
    r["centroid_hz"], r["bandwidth_hz"] = round(c), round(bw)
    # low-frequency rumble share (< 40 Hz)
    F = np.abs(np.fft.rfft(m[: min(len(m), sr * 30)])) ** 2
    ff = np.fft.rfftfreq(min(len(m), sr * 30), 1 / sr)
    r["sub40_share_db"] = round(float(10 * np.log10(F[ff < 40].sum() / (F.sum() + 1e-20) + 1e-12)), 1)
    is_loop = bool(entry.get("loop")) if entry else False
    r["loop"] = is_loop
    if is_loop:
        r["seam"] = seam(x, sr)
    if r["category"] in ("sfx", "ui", "tuned") and not is_loop:
        o = onsets(m, sr)
        r["onsets"] = len(o)
        r["onset_times"] = [round(t, 2) for t in o[:12]]
    if r["category"] == "tuned" and entry:
        mi = expected_midi(r["id"], entry)
        if mi is not None and re.search(r"_[a-g]\d$", r["id"]):
            r["pitch"] = pitch_error(m, sr, mi)
    return r


# ------------------------------------------------------------------ judgement
def judge(r: dict, e: dict | None) -> tuple[str, list[str]]:
    fail, warn = [], []
    cat = r["category"]
    long_ = cat in ("music", "ambience", "loops") or r["file"].endswith(".ogg")
    if long_:
        if r["codec"] != "vorbis" or r["sr"] != 44100 or r["ch"] != 2:
            fail.append(f"format {r['codec']}/{r['sr']}/{r['ch']}ch (want vorbis 44.1k stereo)")
    else:
        if r["codec"] != "pcm_s16le" or r["sr"] != 44100:
            fail.append(f"format {r['codec']}/{r['sr']} (want pcm_s16le 44.1k)")
    if r["clipped"] > 0:
        fail.append(f"{r['clipped']} clipped samples")
    if r["true_peak_db"] > -0.5:
        fail.append(f"true peak {r['true_peak_db']} dBTP")
    if r["dc"] > 0.005:
        warn.append(f"DC {r['dc']}")
    if r["sub40_share_db"] > -12:
        warn.append(f"sub-40 Hz energy share {r['sub40_share_db']} dB")
    if cat == "music":
        if abs(r["lufs"] + 18) > 1.0:
            fail.append(f"music LUFS {r['lufs']} (want -18)")
        if r["lead_silence_s"] > 1.5:
            warn.append(f"leading silence {r['lead_silence_s']} s")
        if r["tail_rel_db"] > -30:
            fail.append(f"ends abruptly (last 50 ms at {r['tail_rel_db']} dB re max)")
    elif r["loop"]:
        target = -24.0
        if abs(r["lufs"] - target) > 2.5:
            warn.append(f"loop LUFS {r['lufs']} (ambience target -24)")
        s = r["seam"]
        bad = []
        if s["click_db_pct"] >= 99.5 and s["click_db"] > 6:
            bad.append(f"click +{s['click_db']} dB HF (p95 elsewhere {s['click_db_p95']})")
        if s["step_pct"] >= 99.5 and s["step"] > 1.0:
            bad.append(f"step {s['step']}x p99.9")
        if s["level_db_pct"] >= 99.5 and s["level_db"] > 3:
            bad.append(f"level jump {s['level_db']} dB (p95 elsewhere {s['level_db_p95']})")
        if s["spec_db_pct"] >= 99.5 and s["spec_db"] > 1.5 * s["spec_db_p95"]:
            bad.append(f"spectral jump {s['spec_db']} dB (p95 elsewhere {s['spec_db_p95']})")
        if bad:
            fail.append("seam " + ", ".join(bad))
        elif s["worst_pct"] >= 99:
            warn.append(f"seam statistic at {s['worst_pct']} pct of interior cuts")
    else:  # one-shots
        if r["lufs"] == float("-inf") or r["lufs"] < -60:
            if r["duration_s"] >= 0.4:
                fail.append(f"near silent (LUFS {r['lufs']})")
        if r["sample_peak_db"] > -2.6:
            fail.append(f"peak {r['sample_peak_db']} dBFS (want -3)")
        elif r["sample_peak_db"] < -3.6 and cat != "tuned":
            # tuned sets are loudness-matched / jointly normalised on purpose (loudest member -3 dBFS)
            warn.append(f"peak {r['sample_peak_db']} dBFS (want -3)")
        if r["lead_silence_s"] > 0.05:
            warn.append(f"leading silence {r['lead_silence_s']} s")
        if r["tail_rel_db"] > -25:
            fail.append(f"tail cut (last 50 ms at {r['tail_rel_db']} dB re max)")
        if "pitch" in r:
            pe = r["pitch"]
            if abs(pe["cents"]) > 5:
                fail.append(f"pitch {pe['cents']:+} cents")
            if pe["fund_rel_db"] < -30:
                warn.append(f"fundamental weak ({pe['fund_rel_db']} dB re strongest partial)")
        if "step_" in r["file"]:
            # one footstep = one event: a heel-toe pair / snow crunch within 0.25 s of the first onset counts as
            # one; any onset later than that is a second step (or the next step bleeding in)
            t = r.get("onset_times", [0.0])
            late = [u for u in t if u > t[0] + 0.25]
            if late:
                fail.append(f"footstep with a second event at {late} s (onsets {t})")
    if r["first_sample_db"] > -30 and not r["loop"]:
        warn.append(f"starts at {r['first_sample_db']} dBFS (possible click)")
    if r["last_sample_db"] > -40 and not r["loop"]:
        fail.append(f"last sample {r['last_sample_db']} dBFS (click at end)")
    if r["bytes"] > 4_000_000:
        warn.append(f"large file {r['bytes'] / 1e6:.1f} MB")
    status = "FAIL" if fail else ("WARN" if warn else "PASS")
    return status, fail + warn


def manifest_check(doc: dict, files_on_disk: set[str], meas: dict) -> list[str]:
    probs = []
    sounds = doc.get("sounds", [])
    ids = [s.get("id") for s in sounds]
    for i in set(ids):
        if ids.count(i) > 1:
            probs.append(f"duplicate id {i}")
    listed = set()
    for s in sounds:
        sid = s.get("id", "")
        if not ID_RE.match(sid or ""):
            probs.append(f"bad id {sid!r}")
        fl = s.get("variants") or [s.get("file")]
        for f in fl:
            listed.add(f)
            if not os.path.exists(os.path.join(AUDIO, f or "")):
                probs.append(f"{sid}: listed file missing {f}")
        f0 = s.get("file")
        if f0 and f0.split("/")[0] != s.get("category"):
            probs.append(f"{sid}: category {s.get('category')} but file in {f0.split('/')[0]}/")
        if f0 and os.path.splitext(os.path.basename(f0))[0] != sid and not s.get("variants"):
            probs.append(f"{sid}: file name {f0} does not match id")
        r = meas.get(f0)
        if r and not s.get("variants"):
            if abs((s.get("duration_s") or 0) - r["duration_s"]) > 0.05:
                probs.append(f"{sid}: duration {s.get('duration_s')} vs measured {r['duration_s']}")
            if s.get("lufs") is not None and np.isfinite(r["lufs"]) and r["lufs"] > -60 and abs(s["lufs"] - r["lufs"]) > 0.6:
                probs.append(f"{sid}: lufs {s['lufs']} vs measured {r['lufs']}")
            if s.get("channels") and s["channels"] != r["ch"]:
                probs.append(f"{sid}: channels {s['channels']} vs {r['ch']}")
            if bool(s.get("loop")) != (r["category"] in ("ambience", "loops") or bool(s.get("loop"))):
                probs.append(f"{sid}: loop flag {s.get('loop')} in category {r['category']}")
        for k in ("category", "loop", "file"):
            if k not in s:
                probs.append(f"{sid}: missing field {k}")
        if s.get("category") in ("ambience", "loops") and not s.get("loop"):
            probs.append(f"{sid}: ambience/loop not flagged loop")
    for f in sorted(files_on_disk - listed):
        probs.append(f"unlisted file on disk: {f}")
    return probs


# ------------------------------------------------------------------ contact sheets
def sheets(results: list[dict]):
    from PIL import Image, ImageDraw
    os.makedirs(PREV, exist_ok=True)
    by = {}
    for r in results:
        by.setdefault(r["category"], []).append(r)
    W, H, LAB = 300, 120, 14
    COLS = 4
    for cat, rs in by.items():
        rs.sort(key=lambda r: r["id"])
        per = 24
        for k in range(0, len(rs), per):
            chunk = rs[k:k + per]
            rows = (len(chunk) + COLS - 1) // COLS
            img = Image.new("RGB", (COLS * W, rows * (H + 40 + LAB)), (18, 18, 22))
            dr = ImageDraw.Draw(img)
            for j, r in enumerate(chunk):
                x0, y0 = (j % COLS) * W, (j // COLS) * (H + 40 + LAB)
                x, sr = load(os.path.join(AUDIO, r["file"]))
                m = x.mean(axis=1)
                if r.get("loop"):  # show the wrap in the middle: last 1.5 s + first 1.5 s
                    L = min(len(m) // 2, int(1.5 * sr))
                    m = np.concatenate([m[-L:], m[:L]])
                nper = 1024 if len(m) > sr * 3 else 512
                f, t, Z = stft(m, sr, nperseg=nper, noverlap=nper // 2)
                S = 20 * np.log10(np.abs(Z) + 1e-9)
                S = S - S.max()
                # log-frequency rows 30 Hz .. 20 kHz
                fr = np.geomspace(30, 20000, H)
                rowi = np.clip(np.searchsorted(f, fr), 0, len(f) - 1)
                S = S[rowi][::-1]
                coli = np.linspace(0, S.shape[1] - 1, W).astype(int)
                S = S[:, coli]
                v = np.clip((S + 90) / 90, 0, 1)
                rgb = np.stack([v ** 0.7 * 255, v ** 1.6 * 230, (0.35 + 0.65 * v) * v * 160 + 20 * (1 - v)], -1).astype(np.uint8)
                img.paste(Image.fromarray(rgb), (x0, y0 + LAB))
                # waveform strip (peak per column, dB-ish)
                n = len(m)
                cols = np.array_split(np.abs(m), W)
                pk = np.array([c.max() if len(c) else 0 for c in cols])
                yy = y0 + LAB + H + 20
                for c in range(W):
                    a = pk[c] / (np.abs(m).max() + 1e-12)
                    dr.line([(x0 + c, yy - a * 18), (x0 + c, yy + a * 18)], fill=(120, 190, 140))
                if r.get("loop"):
                    dr.line([(x0 + W // 2, y0 + LAB), (x0 + W // 2, yy + 19)], fill=(255, 60, 60))
                for hz in (100, 1000, 10000):
                    yh = y0 + LAB + int((1 - np.log(hz / 30) / np.log(20000 / 30)) * H)
                    dr.line([(x0, yh), (x0 + 4, yh)], fill=(200, 200, 200))
                col = {"PASS": (150, 220, 150), "WARN": (240, 200, 90), "FAIL": (255, 110, 110)}[r["status"]]
                dr.text((x0 + 2, y0 + 1), f"{r['id'][:34]} {r['duration_s']}s", fill=col)
            suffix = "" if len(rs) <= per else f"_{k // per + 1}"
            img.save(os.path.join(PREV, f"{cat}{suffix}.jpg"), quality=78)


def zoom(rel: str, out: str, span_s: float = 4.0, fmax: float = 20000, W: int = 900, H: int = 260):
    """Detail view of one file: log-frequency spectrogram (30 Hz..fmax) + 20 ms RMS envelope (dB, -60..0 re max).
    Loops: the last span_s seconds followed by the first span_s seconds (seam = red line).
    Others: the whole file (or the first 2*span_s seconds)."""
    from PIL import Image, ImageDraw
    x, sr = load(os.path.join(AUDIO, rel))
    m = x.mean(axis=1)
    is_loop = rel.startswith(("ambience/", "loops/")) or rel.endswith("_loop.wav") or "pad" in rel or "beam_hum" in rel
    if is_loop:
        L = min(len(m) // 2, int(span_s * sr))
        m = np.concatenate([m[-L:], m[:L]])
    else:
        m = m[: int(2 * span_s * sr)] if len(m) > 2 * span_s * sr else m
    nper = 2048 if len(m) > 2 * sr else 512
    f, t, Z = stft(m, sr, nperseg=nper, noverlap=nper - max(64, len(m) // (W * 2)))
    S = 20 * np.log10(np.abs(Z) + 1e-9)
    S -= S.max()
    fr = np.geomspace(30, fmax, H)
    S = S[np.clip(np.searchsorted(f, fr), 0, len(f) - 1)][::-1]
    S = S[:, np.linspace(0, S.shape[1] - 1, W).astype(int)]
    v = np.clip((S + 90) / 90, 0, 1)
    rgb = np.stack([v ** 0.7 * 255, v ** 1.6 * 230, v * 160], -1).astype(np.uint8)
    img = Image.new("RGB", (W, H + 140), (18, 18, 22))
    img.paste(Image.fromarray(rgb), (0, 18))
    dr = ImageDraw.Draw(img)
    env = win_rms_db(m, sr, 0.02)
    env -= env.max()
    xs = np.linspace(0, W - 1, len(env))
    y0 = H + 30
    for db_ in (0, -20, -40, -60):
        dr.line([(0, y0 - db_ * 1.7), (W, y0 - db_ * 1.7)], fill=(60, 60, 70))
        dr.text((2, y0 - db_ * 1.7 - 11), f"{db_}", fill=(150, 150, 150))
    pts = [(float(a), y0 - max(e, -60) * 1.7) for a, e in zip(xs, env)]
    dr.line(pts, fill=(120, 200, 140), width=1)
    for hz in (50, 100, 200, 500, 1000, 2000, 5000, 10000):
        if hz < fmax:
            yh = 18 + int((1 - np.log(hz / 30) / np.log(fmax / 30)) * H)
            dr.line([(0, yh), (6, yh)], fill=(220, 220, 220))
            dr.text((8, yh - 6), f"{hz if hz < 1000 else str(hz // 1000) + 'k'}", fill=(200, 200, 200))
    if is_loop:
        dr.line([(W // 2, 18), (W // 2, H + 138)], fill=(255, 60, 60))
    dr.text((40, 2), f"{rel}  {len(m) / sr:.2f}s shown  {'(loop: end | start)' if is_loop else ''}", fill=(230, 230, 230))
    img.save(out, quality=82)


# ------------------------------------------------------------------ main
def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--only", nargs="+")
    ap.add_argument("--sheets", action="store_true")
    ap.add_argument("--workers", type=int, default=3)
    ap.add_argument("--zoom", nargs="+", help="relative file paths: write detail views to /tmp/sunturn-audioqa/zoom/")
    ap.add_argument("--span", type=float, default=4.0)
    ap.add_argument("--fmax", type=float, default=20000)
    a = ap.parse_args()
    os.makedirs(OUT, exist_ok=True)
    if a.zoom:
        os.makedirs(os.path.join(OUT, "zoom"), exist_ok=True)
        for rel in a.zoom:
            zoom(rel, os.path.join(OUT, "zoom", os.path.basename(rel).rsplit(".", 1)[0] + ".jpg"), a.span, a.fmax)
        return
    doc = json.load(open(MANIFEST, encoding="utf-8"))
    by_file = {}
    for s in doc["sounds"]:
        for f in (s.get("variants") or [s.get("file")]):
            by_file[f] = s
    disk = set()
    for root, _, fs in os.walk(AUDIO):
        for f in fs:
            if f.endswith((".wav", ".ogg")):
                disk.add(os.path.relpath(os.path.join(root, f), AUDIO))
    todo = sorted(disk)
    if a.only:
        todo = [f for f in todo if any(os.path.basename(f).startswith(o) for o in a.only)]
    with ProcessPoolExecutor(a.workers) as ex:
        res = list(ex.map(measure, [(f, by_file.get(f)) for f in todo], chunksize=2))
    for r in res:
        r["status"], r["reasons"] = judge(r, by_file.get(r["file"]))
    meas = {r["file"]: r for r in res}
    mprob = manifest_check(doc, disk, meas) if not a.only else []
    total = sum(os.path.getsize(os.path.join(AUDIO, f)) for f in disk) + os.path.getsize(MANIFEST)
    json.dump({"files": res, "manifest_problems": mprob, "total_bytes": total}, open(os.path.join(OUT, "qa_report.json"), "w"),
              indent=1, default=float)
    lines = []
    for r in res:
        extra = ""
        if "seam" in r:
            extra = f" seam(click={r['seam']['click_db']}@{r['seam']['click_db_pct']}% lvl={r['seam']['level_db']}@{r['seam']['level_db_pct']}% spec={r['seam']['spec_db']}@{r['seam']['spec_db_pct']}% step={r['seam']['step']})"
        if "pitch" in r:
            extra += f" pitch={r['pitch']['cents']:+}c"
        if "onsets" in r:
            extra += f" onsets={r['onsets']}"
        lines.append(f"{r['status']:4} {r['file']:52} {r['duration_s']:7.2f}s I={r['lufs']:6.1f} TP={r['true_peak_db']:5.1f} "
                     f"crest={r['crest_db']:4.1f} cen={r['centroid_hz']:5d} tail={r['tail_rel_db']:6.1f}{extra}  "
                     + "; ".join(r["reasons"]))
    lines.append("")
    lines += ["MANIFEST: " + p for p in mprob] or ["MANIFEST: consistent"]
    cnt = {k: sum(r["status"] == k for r in res) for k in ("PASS", "WARN", "FAIL")}
    lines.append(f"TOTAL {len(res)} files {cnt}  size {total / 1e6:.1f} MB")
    open(os.path.join(OUT, "qa_report.txt"), "w").write("\n".join(lines) + "\n")
    print("\n".join(l for l in lines if not l.startswith("PASS")))
    if a.sheets:
        sheets(res)


if __name__ == "__main__":
    main()
