"""Audio meters (audio P3; QUALITY_BAR S-1..S-4, S-9) and the owner's blind A/B listening page.

    python -m judge audio report  capture.wav [--events events.json] [--kind mix|voice|bed] --out previews/judge/x
    python -m judge audio repeat  bed.wav --out ...
    python -m judge audio phrase  take.wav --score theme.musicxml [--key-transpose 0] --out ...
    python -m judge audio listen  --a one.wav --b other.wav --out previews/judge/listen/listen.html [--title "..."]

Loudness is measured here, natively, after ITU-R BS.1770-4 / EBU R128 (K-weighting by the fitted
filter constants valid at any sample rate; 400 ms blocks, 75 % overlap, absolute gate -70 LUFS, relative
gate -10 LU) and EBU Tech 3342 (LRA: 3 s short-term at 10 Hz, gates -70 LUFS and -20 LU, p95 - p10). True
peak: 4x polyphase oversampling. ffmpeg's ebur128 (what pipeline/audio/qa.py uses) is the cross-check in
the tests. Events: JSON [[t, "label"], ...] or {"events": [{"t": .., "name": ..}]} (the core's event log
once it is defined).
Repeat detector: 32 log band energies per 0.25 s frame; mean cosine similarity of the mean-removed
frames at each lag 5..120 s; a peak > 0.6 below 120 s means the bed audibly loops.
Phrase verifier: onsets (spectral flux), one pitch per note (FFT peak, parabolic, 4x zero padding),
the interval sequence against the MusicXML's (transposition-free), error in cents per note. Bells are
inharmonic: the strongest partial is not always the heard strike note (a limit, written in JUDGE_KIT.md).
"""
import argparse
import base64
import json
import os
import random
import re
import xml.etree.ElementTree as ET

import numpy as np
import soundfile as sf
from PIL import Image, ImageDraw
from scipy.signal import lfilter, resample_poly

from . import sheet as S


# ---------------------------------------------------------------- loudness (BS.1770-4)

def _biquads(fs):
    """K-weighting as two biquads for any sample rate (the parametrisation of libebur128 after B. de Man;
    at 48 kHz it reproduces the coefficients printed in BS.1770-4)."""
    f0, G, Q = 1681.974450955533, 3.999843853973347, 0.7071752369554196
    K = np.tan(np.pi * f0 / fs)
    Vh = 10 ** (G / 20.0)
    Vb = Vh ** 0.4996667741545416
    a0 = 1 + K / Q + K * K
    b1 = np.array([(Vh + Vb * K / Q + K * K), 2 * (K * K - Vh), (Vh - Vb * K / Q + K * K)]) / a0
    a1 = np.array([1.0, 2 * (K * K - 1) / a0, (1 - K / Q + K * K) / a0])
    f0, Q = 38.13547087602444, 0.5003270373238773
    K = np.tan(np.pi * f0 / fs)
    d = 1 + K / Q + K * K
    a2 = np.array([1.0, 2 * (K * K - 1) / d, (1 - K / Q + K * K) / d])
    b2 = np.array([1.0, -2.0, 1.0])
    return (b1, a1), (b2, a2)


def k_weight(x, fs):
    (b1, a1), (b2, a2) = _biquads(fs)
    return lfilter(b2, a2, lfilter(b1, a1, x, axis=0), axis=0)


def _as2d(x):
    x = np.asarray(x, np.float64)
    return x[:, None] if x.ndim == 1 else x


def block_loudness(x, fs, win=0.4, hop=0.1):
    """Loudness (LUFS) of windows of `win` s every `hop` s (channel weights 1: L, R, C)."""
    y = k_weight(_as2d(x), fs) ** 2
    n, h = int(round(win * fs)), int(round(hop * fs))
    if len(y) < n:
        return np.array([]), np.array([])
    cs = np.concatenate([np.zeros((1, y.shape[1])), np.cumsum(y, 0)])
    starts = np.arange(0, len(y) - n + 1, h)
    ms = (cs[starts + n] - cs[starts]) / n
    z = ms.sum(1)
    with np.errstate(divide="ignore"):
        L = -0.691 + 10 * np.log10(z)
    return (starts + n) / fs, L


def integrated(x, fs):
    t, Lb = block_loudness(x, fs, 0.4, 0.1)
    if len(Lb) == 0:
        return float("-inf")
    g = Lb > -70
    if not g.any():
        return float("-inf")
    pw = 10 ** ((Lb[g] + 0.691) / 10)
    rel = -0.691 + 10 * np.log10(pw.mean()) - 10
    g2 = g & (Lb > rel)
    return float(-0.691 + 10 * np.log10((10 ** ((Lb[g2] + 0.691) / 10)).mean()))


def lra(x, fs):
    t, Ls = block_loudness(x, fs, 3.0, 0.1)
    g = Ls > -70
    if g.sum() < 2:
        return 0.0
    pw = 10 ** ((Ls[g] + 0.691) / 10)
    rel = -0.691 + 10 * np.log10(pw.mean()) - 20
    v = Ls[g & (Ls > rel)]
    if len(v) < 2:
        return 0.0
    return float(np.percentile(v, 95) - np.percentile(v, 10))


def true_peak_dbtp(x, fs):
    y = resample_poly(_as2d(x), 4, 1, axis=0)
    p = float(np.max(np.abs(y)))
    return 20 * np.log10(p) if p > 0 else float("-inf")


def load(path):
    x, fs = sf.read(path, always_2d=True, dtype="float64")
    return x, fs


# ---------------------------------------------------------------- repeat detector

def band_frames(x, fs, hop=0.25, bands=32):
    m = _as2d(x).mean(1)
    n = int(hop * fs)
    nf = len(m) // n
    if nf < 2:
        return np.zeros((0, bands))
    fr = m[: nf * n].reshape(nf, n) * np.hanning(n)
    sp = np.abs(np.fft.rfft(fr, axis=1)) ** 2
    f = np.fft.rfftfreq(n, 1 / fs)
    edges = np.geomspace(40, min(16000, fs / 2 - 1), bands + 1)
    E = np.stack([sp[:, (f >= a) & (f < b)].sum(1) for a, b in zip(edges[:-1], edges[1:])], 1)
    return np.log10(E + 1e-12)


def repeat_scan(x, fs, hop=0.25, lag_min=5.0, lag_max=120.0):
    F = band_frames(x, fs, hop)
    F = F - F.mean(0)
    nrm = np.linalg.norm(F, axis=1, keepdims=True)
    F = F / np.maximum(nrm, 1e-9)
    lags = np.arange(int(lag_min / hop), min(int(lag_max / hop), len(F) - int(4 / hop)) + 1)
    sim = np.array([float((F[:-L] * F[L:]).sum(1).mean()) for L in lags]) if len(lags) else np.array([])
    return lags * hop, sim


# ---------------------------------------------------------------- phrase verifier

STEP = {"C": 0, "D": 2, "E": 4, "F": 5, "G": 7, "A": 9, "B": 11}


def musicxml_midi(path):
    """Pitched notes of the first part in order (chords: the top note; rests skipped)."""
    root = ET.parse(path).getroot()
    ns = re.match(r"\{.*\}", root.tag)
    ns = ns.group(0) if ns else ""
    part = root.find(ns + "part")
    out = []
    for note in part.iter(ns + "note"):
        p = note.find(ns + "pitch")
        if p is None:
            continue
        midi = 12 * (int(p.findtext(ns + "octave")) + 1) + STEP[p.findtext(ns + "step")] + float(p.findtext(ns + "alter") or 0)
        if note.find(ns + "chord") is not None and out:
            out[-1] = max(out[-1], midi)
        else:
            out.append(midi)
    return out


def onsets(m, fs, hop=0.01, thr=0.3, min_gap=0.08):
    n = int(0.04 * fs)
    h = int(hop * fs)
    frames = np.lib.stride_tricks.sliding_window_view(m, n)[::h] * np.hanning(n)
    sp = np.abs(np.fft.rfft(frames, axis=1))
    flux = np.maximum(np.diff(sp, axis=0), 0).sum(1)
    flux = flux / (flux.max() + 1e-12)
    out = []
    for i in range(1, len(flux) - 1):
        if flux[i] > thr and flux[i] >= flux[i - 1] and flux[i] >= flux[i + 1]:
            t = (i + 1) * hop
            if not out or t - out[-1] >= min_gap:
                out.append(t)
    return out


def note_pitch(seg, fs, fmin=60.0, fmax=4000.0):
    n = len(seg)
    w = seg * np.hanning(n)
    N = 4 * int(2 ** np.ceil(np.log2(n)))
    sp = np.abs(np.fft.rfft(w, N))
    f = np.fft.rfftfreq(N, 1 / fs)
    m = (f >= fmin) & (f <= fmax)
    i = int(np.argmax(np.where(m, sp, 0)))
    if 0 < i < len(sp) - 1:
        a, b, c = np.log(sp[i - 1] + 1e-12), np.log(sp[i] + 1e-12), np.log(sp[i + 1] + 1e-12)
        d = 0.5 * (a - c) / (a - 2 * b + c) if (a - 2 * b + c) != 0 else 0
        return float((i + d) * fs / N)
    return float(f[i])


def hz_to_midi(f):
    return 69 + 12 * np.log2(f / 440.0)


def verify_phrase(x, fs, score_midi, note_len=0.25):
    m = _as2d(x).mean(1)
    ons = onsets(m, fs)
    heard = []
    for t in ons:
        a = int((t + 0.02) * fs)
        b = min(len(m), a + int(note_len * fs))
        if b - a > 256:
            heard.append(hz_to_midi(note_pitch(m[a:b], fs)))
    n = min(len(heard), len(score_midi))
    res = {"onsets": ons, "heard_midi": heard, "score_midi": list(score_midi), "n_heard": len(heard), "n_score": len(score_midi)}
    if n < 2:
        res["cents"] = []
        res["worst_cents"] = None
        return res
    h = np.array(heard[:n])
    s = np.array(score_midi[:n], float)
    # transposition-free: align the mean offset, then per-note error in cents
    off = np.median(h - s)
    cents = 100 * (h - s - off)
    res["cents"] = [round(float(c), 1) for c in cents]
    res["worst_cents"] = float(np.max(np.abs(cents)))
    res["transpose_semitones"] = float(off)
    res["count_ok"] = len(heard) == len(score_midi)
    return res


# ---------------------------------------------------------------- plots and sheets

def load_events(path):
    if not path:
        return []
    js = json.load(open(path))
    if isinstance(js, dict):
        js = [[e.get("t"), e.get("name", e.get("label", ""))] for e in js.get("events", [])]
    return [(float(t), str(l)) for t, l in js]


def plot_loudness(curves, events, dur, w=1400, h=220, lo=-60, hi=0):
    im = Image.new("RGB", (w, h), (16, 16, 18))
    d = ImageDraw.Draw(im)
    f = S.font(10)
    X = lambda t: 40 + (w - 50) * t / max(dur, 1e-6)
    Y = lambda L: h - 16 - (h - 26) * (np.clip(L, lo, hi) - lo) / (hi - lo)
    for L in range(lo, hi + 1, 10):
        d.line([(40, Y(L)), (w - 10, Y(L))], fill=(40, 40, 44))
        d.text((2, Y(L) - 6), "%d" % L, font=f, fill=(120, 120, 120))
    cols = {"momentary": (110, 150, 200), "short-term": (240, 200, 80)}
    for name, (t, L) in curves.items():
        pts = [(X(a), Y(b)) for a, b in zip(t, L) if np.isfinite(b)]
        if len(pts) > 1:
            d.line(pts, fill=cols.get(name, (200, 200, 200)))
    for k, (t, lab) in enumerate(events):
        d.line([(X(t), 0), (X(t), h - 16)], fill=(235, 110, 80))
        d.text((X(t) + 2, 2 + 11 * (k % 3)), lab[:16], font=f, fill=(235, 110, 80))
    d.text((40, h - 13), "0 s", font=f, fill=(120, 120, 120))
    d.text((w - 60, h - 13), "%.1f s" % dur, font=f, fill=(120, 120, 120))
    return im


def plot_xy(x, y, w=900, h=180, hline=None, label=""):
    im = Image.new("RGB", (w, h), (16, 16, 18))
    d = ImageDraw.Draw(im)
    if len(x) > 1:
        lo, hi = min(float(np.min(y)), 0.0), max(float(np.max(y)), hline or 0, 1e-6)
        X = lambda v: 30 + (w - 40) * (v - x[0]) / (x[-1] - x[0] + 1e-9)
        Y = lambda v: h - 16 - (h - 26) * (v - lo) / (hi - lo + 1e-9)
        if hline is not None:
            d.line([(30, Y(hline)), (w - 10, Y(hline))], fill=(235, 80, 70))
        d.line([(X(a), Y(b)) for a, b in zip(x, y)], fill=(240, 200, 80))
        d.text((30, h - 13), "%.0f" % x[0], font=S.font(10), fill=(120, 120, 120))
        d.text((w - 50, h - 13), "%.0f" % x[-1], font=S.font(10), fill=(120, 120, 120))
    d.text((34, 2), label, font=S.font(11), fill=(160, 160, 160))
    return im


def report(x, fs, events=(), kind="mix", name="capture"):
    dur = len(x) / fs
    I = integrated(x, fs)
    tp = true_peak_dbtp(x, fs)
    R = lra(x, fs)
    tm, Lm = block_loudness(x, fs, 0.4, 0.1)
    ts, Ls = block_loudness(x, fs, 3.0, 0.1)
    sh = S.Sheet("Capture report · " + name, "%.1f s, %d Hz, %d ch · kind: %s" % (dur, fs, _as2d(x).shape[1], kind), panel_w=1400)
    sh.panel(plot_loudness({"momentary": (tm, Lm), "short-term": (ts, Ls)}, list(events), dur),
             "loudness: blue momentary (400 ms), yellow short-term (3 s); red = events")
    key = {"mix": "audio.mix_lufs", "voice": "audio.voice_lufs", "bed": "audio.bed_lufs"}.get(kind)
    if key:
        sh.check(key, I, label="integrated loudness (LUFS)")
    else:
        sh.info("integrated loudness %.2f LUFS (no target for kind %s)" % (I, kind))
    sh.check("audio.true_peak_dbtp", tp, label="true peak (dBTP)")
    if kind == "bed":
        # a bed file is played as a loop, so it repeats at its own length (audio T3 / S-4: no bed < 120 s)
        sh.check("audio.repeat_min_lag_s", round(dur, 2), label="loop length of the bed file (s)",
                 note="a looped bed repeats at its own length; run 'audio repeat' for repeats inside it")
    if kind == "mix" and dur >= 20:
        sh.check("audio.lra_default_lu", R, label="loudness range (LU)")
    else:
        sh.info("LRA %.1f LU" % R)
    sh.data.update({"integrated_lufs": I, "true_peak_dbtp": tp, "lra_lu": R, "events": list(events)})
    return sh


def repeat_sheet(x, fs, name="bed", looped_file=True):
    """looped_file: the file is played as a loop in the game, so it also repeats at its own length."""
    lags, sim = repeat_scan(x, fs)
    sh = S.Sheet("Repeat detector · " + name, "%.1f s; similarity of 0.25 s spectral frames at lags 5-120 s" % (len(x) / fs), panel_w=900)
    if looped_file:
        sh.check("audio.repeat_min_lag_s", round(len(x) / fs, 2), label="loop length of the file itself (s)",
                 note="a looped bed shorter than 120 s repeats at its own length")
    sh.panel(plot_xy(lags, sim, hline=0.6, label="mean cosine similarity vs lag (s); red = 0.6"), "")
    if len(sim):
        i = int(np.argmax(sim))
        sh.check("audio.repeat_corr", float(sim[i]), label="strongest repeat below 120 s", note="at lag %.2f s" % lags[i])
        sh.data.update({"peak_lag_s": float(lags[i]), "peak_sim": float(sim[i])})
    else:
        sh.info("too short to scan (need > 9 s)")
    return sh


def phrase_sheet(x, fs, score, name="phrase"):
    r = verify_phrase(x, fs, score)
    sh = S.Sheet("Phrase verifier · " + name, "%d notes in the score, %d heard" % (r["n_score"], r["n_heard"]), panel_w=900)
    w, h = 900, 200
    im = Image.new("RGB", (w, h), (16, 16, 18))
    d = ImageDraw.Draw(im)
    allm = r["score_midi"] + r["heard_midi"]
    if allm:
        lo, hi = min(allm) - 1, max(allm) + 1
        n = max(len(r["score_midi"]), len(r["heard_midi"]), 1)
        off = r.get("transpose_semitones", 0) or 0
        for k, v in enumerate(r["score_midi"]):
            y = h - 10 - (h - 20) * (v + off - lo) / (hi - lo)
            d.rectangle([20 + k * (w - 40) / n, y - 2, 20 + (k + 0.8) * (w - 40) / n, y + 2], fill=(110, 150, 200))
        for k, v in enumerate(r["heard_midi"]):
            y = h - 10 - (h - 20) * (v - lo) / (hi - lo)
            x0 = 20 + (k + 0.4) * (w - 40) / n
            d.ellipse([x0 - 4, y - 4, x0 + 4, y + 4], fill=(240, 200, 80))
    sh.panel(im, "blue = score (transposed to the take), yellow = heard; cents per note: %s" % r["cents"])
    sh.check("audio.phrase_cents", r["worst_cents"], label="worst interval error (cents)",
             note="%d of %d notes found" % (r["n_heard"], r["n_score"]))
    sh.data.update(r)
    return sh, r


# ---------------------------------------------------------------- the owner's A/B page

LISTEN_HTML = """<!doctype html>
<html lang="tr"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1">
<title>Dinleme · Listening</title>
<style>
:root{--bg:#f4f1ea;--fg:#1d1b18;--dim:#6b665d;--line:#cfc8ba;--acc:#7a5a2a}
@media (prefers-color-scheme: dark){:root{--bg:#171614;--fg:#e9e4da;--dim:#9a9488;--line:#3a3631;--acc:#d6b27a}}
body{background:var(--bg);color:var(--fg);font:17px/1.5 Georgia,serif;margin:0;padding:24px 16px}
main{max-width:720px;margin:0 auto}
h1{font-size:24px;margin:0 0 4px}.en{color:var(--dim);font-size:15px}
section{border-top:1px solid var(--line);padding:16px 0}
audio{width:100%;margin:6px 0 2px}
label{display:block;margin:10px 0 4px}
textarea{width:100%;box-sizing:border-box;min-height:64px;font:inherit;background:transparent;color:var(--fg);border:1px solid var(--line);padding:6px}
.choice label{display:inline-block;margin-right:18px}
button{font:inherit;padding:8px 16px;border:1px solid var(--acc);background:transparent;color:var(--acc);cursor:pointer}
</style></head><body><main>
<h1>__TITLE__</h1>
<p>Kulaklıkla ya da bilgisayarın hoparlörüyle dinleyin. Sesi bir kez ayarlayın, sonra değiştirmeyin. İki parçayı istediğiniz kadar dinleyin; kendi sözcüklerinizle yazın, doğru cevap yok.<br>
<span class="en">Listen on headphones or on the computer's speakers. Set the volume once and leave it. Play both as often as you like; write in your own words, there is no right answer.</span></p>
<section><b>Bir · One</b><audio controls preload="auto" src="__A__"></audio>
<b>İki · Two</b><audio controls preload="auto" src="__B__"></audio></section>
<section>
<label>1. Her birinde ne duyuyorsunuz, nerede, günün hangi saatinde? <span class="en">What do you hear in each, where, at what time of day?</span></label>
<textarea id="q1"></textarea>
<label>2. Hangisi bir oyunun değil, gerçek bir yerin sesi gibi; neden? <span class="en">Which one sounds like a real place rather than a game, and why?</span></label>
<div class="choice"><label><input type="radio" name="q2" value="bir"> Bir · One</label><label><input type="radio" name="q2" value="iki"> İki · Two</label><label><input type="radio" name="q2" value="ayni"> Aynı · Same</label></div>
<textarea id="q2why"></textarea>
<label>3. Rahatsız eden, yapay duran ya da tekrar ettiğini fark ettiğiniz bir şey var mı? <span class="en">Anything that bothers you, sounds artificial, or that you noticed repeating?</span></label>
<textarea id="q3"></textarea>
</section>
<section><button id="save">Cevapları kaydet · Save answers</button> <span id="ok" class="en"></span>
<p class="en">Kaydedilen dosyayı (<code>__ID___cevap.json</code>) yönetmene gönderin. · Send the saved file to the director.</p></section>
</main>
<script>
document.getElementById('save').onclick=function(){
  var q2=document.querySelector('input[name=q2]:checked');
  var data={id:'__ID__',saved:new Date().toISOString(),q1:document.getElementById('q1').value,
    q2:q2?q2.value:null,q2_why:document.getElementById('q2why').value,q3:document.getElementById('q3').value};
  var blob=new Blob([JSON.stringify(data,null,1)],{type:'application/json'});
  var a=document.createElement('a');a.href=URL.createObjectURL(blob);a.download='__ID___cevap.json';
  document.body.appendChild(a);a.click();a.remove();
  document.getElementById('ok').textContent='Kaydedildi · Saved';
};
</script></body></html>
"""


def listen_page(a_path, b_path, out_html, title="Dinleme · Listening", seed=None, page_id=None):
    """Writes a self-contained offline page (the clips embedded) with the two clips in a random order,
    and the key (which file is 'bir' / 'iki') next to it as <out>_KEY_not_for_listener.json."""
    rnd = random.Random(seed)
    pair = [("A", a_path), ("B", b_path)]
    rnd.shuffle(pair)
    def uri(p):
        ext = os.path.splitext(p)[1].lower().lstrip(".")
        mime = {"wav": "audio/wav", "ogg": "audio/ogg", "mp3": "audio/mpeg", "flac": "audio/flac"}.get(ext, "audio/wav")
        return "data:%s;base64,%s" % (mime, base64.b64encode(open(p, "rb").read()).decode("ascii"))
    pid = page_id or "dinleme_%04d" % rnd.randrange(10000)
    html = (LISTEN_HTML.replace("__TITLE__", title).replace("__A__", uri(pair[0][1])).replace("__B__", uri(pair[1][1]))
            .replace("__ID__", pid))
    os.makedirs(os.path.dirname(os.path.abspath(out_html)), exist_ok=True)
    with open(out_html, "w", encoding="utf-8") as f:
        f.write(html)
    key = {"id": pid, "bir": pair[0][1], "iki": pair[1][1]}
    with open(os.path.splitext(out_html)[0] + "_KEY_not_for_listener.json", "w") as f:
        json.dump(key, f, indent=1)
    return key


# ---------------------------------------------------------------- CLI

def main(argv=None):
    ap = argparse.ArgumentParser(prog="judge audio")
    ap.add_argument("tool", choices=["report", "repeat", "phrase", "listen"])
    ap.add_argument("wav", nargs="?")
    ap.add_argument("--events", default="")
    ap.add_argument("--kind", default="mix", choices=["mix", "voice", "bed", "cue"])
    ap.add_argument("--score", default="")
    ap.add_argument("--a", default="")
    ap.add_argument("--b", default="")
    ap.add_argument("--title", default="Dinleme · Listening")
    ap.add_argument("--capture", action="store_true", help="repeat: the file is a capture, not a looped bed")
    ap.add_argument("--out", required=True)
    a = ap.parse_args(argv)
    if a.tool == "listen":
        key = listen_page(a.a, a.b, a.out, a.title)
        print(a.out, key["id"])
        return 0
    x, fs = load(a.wav)
    name = os.path.basename(a.wav)
    if a.tool == "report":
        sh = report(x, fs, load_events(a.events), a.kind, name)
    elif a.tool == "repeat":
        sh = repeat_sheet(x, fs, name, looped_file=not a.capture)
    else:
        sh, _ = phrase_sheet(x, fs, musicxml_midi(a.score), name)
    jpg, _ = sh.write(a.out)
    for c in sh.checks:
        print("%-5s %-36s %s  %s" % ({True: "PASS", False: "FAIL", None: "n/a"}[c["pass"]], c["label"], S.fmt(c["value"]), c["note"]))
    for t in sh.infos:
        print("      " + t)
    print(jpg)
    return 0 if sh.passed else 1
