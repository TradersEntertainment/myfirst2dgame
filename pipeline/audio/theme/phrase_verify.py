#!/usr/bin/env python3
"""phrase_verify.py - does the audio play the score? (QUALITY_BAR S-2, S-5; audio.md M1, M2, F5)

    /opt/sunturn/venv/bin/python pipeline/audio/theme/phrase_verify.py            # the standard theme report
    phrase_verify.py --track some.wav                                            # pitch-track any render

Three checks, each from AUDIO (blind to which note is expected), against the MusicXML written by chime.py:
 1. bells: each dry bell render's partials (hum, prime, tierce, quint, nominal) measured by FFT against the
    table in bells.py -> cents error per partial; the strike note (prime) and the nominal must be within ±3 c.
 2. phrases: strokes found by spectral-flux onsets; for each stroke the strongest NEW spectral peak (post-onset
    minus pre-onset spectrum, 180-4000 Hz, parabolic interpolation) is its pitch. Pitches are compared as pitch
    classes (octave-folded: a bell's strongest partial is its nominal, an iron bar's is its fundamental).
    The tracked interval sequence must equal the score's within ±5 c per interval.
 3. M2: the longest run of consecutive intervals of the tracked IRON phrase found inside the tracked F CHIME
    (±10 c per interval). The bar asks for >= 6.
Writes pipeline/audio/theme/out/phrase_verify.json. The judge kit's phrase verifier replaces this when it lands.
"""
from __future__ import annotations

import json
import math
import os
import sys
import xml.etree.ElementTree as ET

import numpy as np
import soundfile as sf

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.abspath(os.path.join(HERE, "..", "..", ".."))
sys.path.insert(0, os.path.join(REPO, "pipeline", "audio", "synth"))
import bells as B  # noqa: E402

OUT = os.path.join(HERE, "out")
STEP_SEMI = {"C": 0, "D": 2, "E": 4, "F": 5, "G": 7, "A": 9, "B": 11}


def score_notes(path):
    """[(cents from A4)] for every pitched note of a MusicXML part, in order."""
    root = ET.parse(path).getroot()
    out = []
    for n in root.iter("note"):
        p = n.find("pitch")
        if p is None:
            continue
        step = p.findtext("step")
        octv = int(p.findtext("octave"))
        alt = float(p.findtext("alter") or 0.0)
        midi = 12 * (octv + 1) + STEP_SEMI[step] + alt
        out.append((midi - 69) * 100.0)
    return out


def fold(c):
    """Pitch-class difference in cents, folded to (-600, 600]."""
    c = (c + 600.0) % 1200.0 - 600.0
    return c if c != -600.0 else 600.0


def onsets(x, sr, min_gap=0.28):
    """Stroke onsets from the hammer's broadband click: high-passed energy, log envelope rise, peak picking.
    The signal is padded with silence first so that a stroke at t = 0 is found."""
    from scipy.signal import butter, sosfilt
    pad = int(0.3 * sr)
    xp = np.concatenate([np.zeros(pad), x])
    hpx = sosfilt(butter(4, 2500 / (sr / 2), btype="high", output="sos"), xp)
    hop = int(0.002 * sr)
    e = np.sqrt(np.convolve(hpx ** 2, np.ones(hop) / hop, mode="same")[::hop] + 1e-12)
    le = 20 * np.log10(e)
    rise = np.maximum(le[4:] - le[:-4], 0)
    thr = 12.0
    gate = le.max() - 28.0          # a hammer stroke reaches near the loudest click; beating partials do not
    peaks, last = [], -1e9
    for i in range(1, len(rise) - 1):
        lvl = le[i + 4: i + 8].max() if i + 8 < len(le) else le[i + 4]
        if rise[i] > thr and rise[i] >= rise[i - 1] and rise[i] >= rise[i + 1] and lvl > gate:
            t = (i + 2) * hop / sr - 0.3
            if t - last > min_gap:
                peaks.append(max(0.0, t - 0.004))
                last = t
    return peaks


def spectrum(x, sr, a, b, nfft=1 << 18):
    a, b = max(0, int(a * sr)), min(len(x), int(b * sr))
    seg = x[a:b]
    if len(seg) < 64:
        return None
    w = np.hanning(len(seg))
    return np.abs(np.fft.rfft(seg * w, nfft)) / (w.sum() / 2)


def peak_near(S, sr, nfft, f0, cents=60):
    lo, hi = f0 * 2 ** (-cents / 1200), f0 * 2 ** (cents / 1200)
    i0, i1 = int(lo * nfft / sr), int(hi * nfft / sr) + 1
    k = i0 + int(np.argmax(S[i0:i1]))
    a, b, c = np.log(S[k - 1] + 1e-12), np.log(S[k] + 1e-12), np.log(S[k + 1] + 1e-12)
    d = 0.5 * (a - c) / (a - 2 * b + c) if (a - 2 * b + c) != 0 else 0.0
    return (k + d) * sr / nfft, float(S[k])


def _audio(path):
    """WAV master if present, else the OGG beside it (the stereo chime renders are kept as OGG only)."""
    if not os.path.exists(path) and path.endswith(".wav") and os.path.exists(path[:-4] + ".ogg"):
        return path[:-4] + ".ogg"
    return path


def track(path, fmin=180.0, fmax=4000.0, pre=0.30, post=(0.04, 0.70), keep_db=24.0, merge_s=0.28):
    """Pitch of every stroke. Candidate onsets are dense (8 ms apart allowed); each gets the strongest NEW
    spectral peak between the previous and the next candidate; weak, non-tonal candidates (an escapement tick, a
    beat) are dropped by strength; candidates closer than merge_s keep the strongest."""
    x, sr = sf.read(_audio(path), always_2d=True)
    x = x.mean(1)
    nfft = 1 << 18
    cand = onsets(x, sr, min_gap=0.08)
    res = []
    for j, t in enumerate(cand):
        t_next = cand[j + 1] if j + 1 < len(cand) else t + post[1] + 1
        t_prev = cand[j - 1] if j > 0 else t - pre - 1
        S1 = spectrum(x, sr, t + post[0], min(t + post[1], t_next - 0.01), nfft)
        S0 = spectrum(x, sr, max(t - pre, t_prev + 0.02), t - 0.01, nfft)
        if S1 is None:
            continue
        D = np.maximum(S1 - (S0 if S0 is not None else 0) * 1.15, 0)
        i0, i1 = int(fmin * nfft / sr), int(fmax * nfft / sr)
        # octave support: a bell's hum, prime and nominal (and an iron bar's single fundamental) are octaves of
        # one pitch class; score the 10 strongest new peaks by the new energy at their octaves, keep the best
        seg = D[i0:i1]
        cand_k = i0 + np.argsort(seg)[-10:]

        def at(fq):
            j = int(round(fq * nfft / sr))
            w = max(2, int(j * 0.006))
            return D[max(0, j - w): j + w + 1].max() if 0 < j < len(D) - w - 1 else 0.0
        scores = [D[k] + 0.7 * at(k * sr / nfft / 2) + 0.5 * at(k * sr / nfft / 4) + 0.5 * at(2 * k * sr / nfft) for k in cand_k]
        k = int(cand_k[int(np.argmax(scores))])
        a, b, c = (np.log(max(S1[k + q], 1e-12)) for q in (-1, 0, 1))
        d = 0.5 * (a - c) / (a - 2 * b + c) if (a - 2 * b + c) != 0 else 0.0
        f = (k + d) * sr / nfft
        res.append({"t": round(t, 3), "hz": round(f, 3), "cents_a4": round(1200 * math.log2(f / 440.0), 2),
                    "strength_db": round(20 * math.log10(max(D[k], 1e-12)), 1)})
    if not res:
        return res
    top = max(r["strength_db"] for r in res)
    res = [r for r in res if r["strength_db"] > top - keep_db]
    merged = []
    for r in res:
        if merged and r["t"] - merged[-1]["t"] < merge_s:
            if r["strength_db"] > merged[-1]["strength_db"]:
                merged[-1] = r
        else:
            merged.append(r)
    return merged


def intervals(cents):
    return [fold(b - a) for a, b in zip(cents, cents[1:])]


def align(tc, score, gap=3.0):
    """Needleman-Wunsch on pitch classes: a missed or an extra stroke costs `gap`; a match costs |error|/10 c."""
    n, m = len(tc), len(score)
    D = np.zeros((n + 1, m + 1))
    D[:, 0] = np.arange(n + 1) * gap
    D[0, :] = np.arange(m + 1) * gap
    for i in range(1, n + 1):
        for j in range(1, m + 1):
            D[i, j] = min(D[i - 1, j - 1] + min(abs(fold(tc[i - 1] - score[j - 1])) / 10.0, 2 * gap),
                          D[i - 1, j] + gap, D[i, j - 1] + gap)
    i, j, pairs = n, m, []
    while i > 0 and j > 0:
        if D[i, j] == D[i - 1, j - 1] + min(abs(fold(tc[i - 1] - score[j - 1])) / 10.0, 2 * gap):
            pairs.append((i - 1, j - 1))
            i, j = i - 1, j - 1
        elif D[i, j] == D[i - 1, j] + gap:
            i -= 1
        else:
            j -= 1
    return pairs[::-1]


def compare_to_score(tracked, score):
    """Align tracked strokes to the score (pitch classes; a missed stroke is a gap) and report the errors."""
    tc = [r["cents_a4"] for r in tracked]
    pairs = align(tc, score)
    per_note = [round(fold(tc[i] - score[j]), 2) for i, j in pairs]
    per_int = []
    for (i0, j0), (i1, j1) in zip(pairs, pairs[1:]):
        if j1 == j0 + 1 and i1 == i0 + 1:
            per_int.append(round(fold(tc[i1] - tc[i0]) - fold(score[j1] - score[j0]), 2))
    return {"strokes_found": len(tc), "score_notes": len(score), "matched": len(pairs),
            "missed_score_notes": [j for j in range(len(score)) if j not in {q for _, q in pairs}],
            "pitch_class_error_cents": per_note, "interval_error_cents": per_int,
            "max_abs_interval_error_cents": round(max((abs(e) for e in per_int), default=0.0), 2),
            "max_abs_pitch_class_error_cents": round(max((abs(e) for e in per_note), default=0.0), 2)}


def longest_quote(inner, outer, tol=10.0):
    a, b = intervals(inner), intervals(outer)
    best, where = 0, None
    for i in range(len(a)):
        for j in range(len(b)):
            L = 0
            while i + L < len(a) and j + L < len(b) and abs(fold(a[i + L] - b[j + L])) <= tol:
                L += 1
            if L > best:
                best, where = L, (i, j)
    return best, where


def bell_tuning():
    rows = {}
    for b, *_ in B.BELLS:
        path = os.path.join(OUT, f"bell_kul_{b}_01_dry.wav")
        x, sr = sf.read(path)
        nfft = 1 << 20
        S = spectrum(x, sr, 0.05, 4.05, nfft)
        f0 = B.bell_prime_hz(b)
        r = {}
        for name, c, *_ in B.partial_table(b):
            if name not in ("hum", "prime", "tierce", "quint", "nominal"):
                continue
            want = f0 * 2 ** (c / 1200)
            got, _ = peak_near(S, sr, nfft, want, 40)
            r[name] = {"want_hz": round(want, 3), "got_hz": round(got, 3), "error_cents": round(1200 * math.log2(got / want), 2)}
        r["max_abs_error_prime_nominal_cents"] = max(abs(r["prime"]["error_cents"]), abs(r["nominal"]["error_cents"]))
        r["max_abs_error_all_cents"] = max(abs(v["error_cents"]) for k, v in r.items() if isinstance(v, dict))
        rows[b] = r
    return rows


def main():
    if len(sys.argv) > 2 and sys.argv[1] == "--track":
        print(json.dumps(track(sys.argv[2]), indent=1))
        return 0
    rep = {"tool": "pipeline/audio/theme/phrase_verify.py", "note": "measured, not heard"}
    rep["bells"] = bell_tuning()
    chime_score = score_notes(os.path.join(HERE, "chime.musicxml"))
    iron_score = score_notes(os.path.join(HERE, "iron_phrase.musicxml"))
    quarter_score = chime_score[:16]
    hour_dry = track(os.path.join(OUT, "chime_q4_dry.wav"))
    rep["chime_hour_dry_vs_score"] = compare_to_score(hour_dry, chime_score)
    tower = track(os.path.join(OUT, "chime_q4_tower.wav"))
    rep["chime_hour_tower_vs_score"] = compare_to_score(tower, chime_score)
    f_chime = track(os.path.join(OUT, "chime_f_kurulus_tower.wav"))
    # the F render starts with the escapement ticking: keep strokes whose new peak is a bell (>= 180 Hz handled),
    # and drop ticks by their weak tonal strength relative to the bells
    strong = f_chime
    rep["f_chime_strokes_tracked"] = len(strong)
    rep["f_chime_vs_score"] = compare_to_score(strong, chime_score)
    iron = track(os.path.join(OUT, "iron_phrase_street.wav"), fmin=400, fmax=6000)
    rep["iron_vs_score"] = compare_to_score(iron, iron_score)
    L, where = longest_quote([r["cents_a4"] for r in iron], [r["cents_a4"] for r in strong[:16]])
    rep["m2_iron_phrase_inside_f_chime"] = {"longest_run_consecutive_intervals": L, "at(iron_index, chime_index)": where,
                                            "required": 6, "pass": L >= 6}
    Lt, wt = longest_quote([r["cents_a4"] for r in iron], [r["cents_a4"] for r in tower[:16]])
    rep["m2_iron_phrase_inside_tower_chime_no_escapement"] = {"longest_run_consecutive_intervals": Lt, "at(iron_index, chime_index)": wt}
    f_err = rep["f_chime_vs_score"]["pitch_class_error_cents"]
    rep["f_chime_strokes_beyond_10c"] = [(i, e) for i, e in enumerate(f_err) if abs(e) > 10]
    rep["summary"] = {
        "tower_chime_max_interval_error_cents": rep["chime_hour_tower_vs_score"]["max_abs_interval_error_cents"],
        "m2_longest_run_tower_no_escapement": Lt,
        "f_chime_strokes_beyond_10c": rep["f_chime_strokes_beyond_10c"],
        "bells_within_3c_prime_nominal": all(v["max_abs_error_prime_nominal_cents"] <= 3 for v in rep["bells"].values()),
        "bells_max_abs_error_all_partials_cents": max(v["max_abs_error_all_cents"] for v in rep["bells"].values()),
        "chime_dry_max_interval_error_cents": rep["chime_hour_dry_vs_score"]["max_abs_interval_error_cents"],
        "f_chime_max_interval_error_cents": rep["f_chime_vs_score"]["max_abs_interval_error_cents"],
        "iron_max_interval_error_cents": rep["iron_vs_score"]["max_abs_interval_error_cents"],
        "m2_longest_run": L,
    }
    json.dump(rep, open(os.path.join(OUT, "phrase_verify.json"), "w"), indent=1, ensure_ascii=False)
    print(json.dumps(rep["summary"], indent=1))
    print("strokes: hour dry", rep["chime_hour_dry_vs_score"]["strokes_found"], "| F", len(strong), "| iron",
          rep["iron_vs_score"]["strokes_found"])
    return 0


if __name__ == "__main__":
    sys.exit(main())
