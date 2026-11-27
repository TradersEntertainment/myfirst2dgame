#!/opt/sunturn/venv/bin/python
"""Sunturn recorded-style audio: generate with ElevenLabs, master, write files + audio_manifest.json.

Reads pipeline/audio/sounds.json (single source of truth). Idempotent: a sound whose final file(s)
exist is skipped; a raw download that already exists in /tmp/sunturn-audio/raw/ is re-mastered
without calling the service again.

  generate.py --list                      list sounds and their state
  generate.py --dry-run                   print what would be generated and the estimated credits
  generate.py                             generate everything missing
  generate.py --only ID [ID ...]          restrict to these ids (or prefixes ending in '*')
  generate.py --category music            restrict to a category
  generate.py --regen ID [ID ...]         delete raw + final files of these ids and generate again (costs credits)
  generate.py --remaster ID [ID ...]      re-master from the existing raw download (free)
  generate.py --budget 45000              max credits this run may consume (measured on the account)

The service key is injected by the network proxy; any dummy value is sent in xi-api-key.
Only the sound descriptions from sounds.json are sent to the service.
"""
from __future__ import annotations

import argparse
import fcntl
import json
import os
import sys
import threading
import time
import urllib.error
import urllib.request
from concurrent.futures import ThreadPoolExecutor, as_completed

import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import audiolib as al  # noqa: E402

REPO = os.path.abspath(os.path.join(HERE, "..", ".."))
SOUNDS_JSON = os.path.join(HERE, "sounds.json")
OUT_ROOT = os.path.join(REPO, "Sunturn", "SourceAssets", "audio")
MANIFEST = os.path.join(OUT_ROOT, "audio_manifest.json")
WORK = os.environ.get("SUNTURN_AUDIO_WORK", "/tmp/sunturn-audio")
RAW = os.path.join(WORK, "raw")
# raw downloads of an earlier run in another work dir are read (never written or deleted) when the current work
# dir has none; --regen ignores them for the ids it regenerates
LEGACY_RAW = [d for d in os.environ.get("SUNTURN_AUDIO_LEGACY_RAW", "/tmp/sunturn-audio/raw").split(":") if d and d != RAW]
IGNORE_LEGACY: set[str] = set()
STATE = os.path.join(WORK, "budget_state.json")
API = "https://api.elevenlabs.io"
HEADERS = {"xi-api-key": "proxy-injected", "Content-Type": "application/json", "Accept": "*/*"}

_print_lock = threading.Lock()


def log(*a):
    with _print_lock:
        print(time.strftime("%H:%M:%S"), *a, flush=True)


# ============================================================================ sounds
def load_sounds() -> dict:
    return json.load(open(SOUNDS_JSON, encoding="utf-8"))


def final_files(s: dict) -> list[str]:
    ext = "ogg" if s["master"]["format"] == "ogg" else "wav"
    d = os.path.join(OUT_ROOT, s["category"])
    if s.get("variants", 1) > 1:
        return [os.path.join(d, f"{s['id']}_{i + 1:02d}.{ext}") for i in range(s["variants"])]
    return [os.path.join(d, f"{s['id']}.{ext}")]


def est_credits(s: dict, svc: dict) -> int:
    rate = svc["credits_per_second"]["music" if s["category"] == "music" else "sfx"]
    return int(round(rate * float(s["duration_s"])))


# ============================================================================ budget
class Budget:
    """Tracks credits consumed by this run: max(observed account delta, local estimate of requests sent)."""

    def __init__(self, limit: int, reset: bool):
        self.limit = limit
        self.lock = threading.Lock()
        st = json.load(open(STATE)) if os.path.exists(STATE) and not reset else {}
        if "baseline" not in st:
            st = {"baseline": self.read_count(), "local_spent": 0, "requests": 0, "observed": 0,
                  "started": time.strftime("%Y-%m-%d %H:%M:%S")}
        self.st = st
        self.since_check = 0
        self.save()
        log(f"budget: baseline character_count={st['baseline']} spent so far (est/observed)="
            f"{st['local_spent']}/{st['observed']} limit={limit}")

    @staticmethod
    def read_count() -> int:
        req = urllib.request.Request(API + "/v1/user/subscription", headers=HEADERS)
        for i in range(4):
            try:
                return int(json.load(urllib.request.urlopen(req, timeout=60))["character_count"])
            except Exception as e:  # noqa: BLE001
                log("subscription read failed:", e)
                time.sleep(5 * (i + 1))
        raise SystemExit("cannot read subscription; refusing to spend credits blind")

    def save(self):
        os.makedirs(WORK, exist_ok=True)
        json.dump(self.st, open(STATE, "w"), indent=1)

    def spent(self) -> int:
        return max(self.st["local_spent"], self.st["observed"])

    def reserve(self, cost: int) -> bool:
        with self.lock:
            if self.spent() + cost > self.limit:
                return False
            self.st["local_spent"] += cost
            self.st["requests"] += 1
            self.since_check += 1
            self.save()
            return True

    def refund(self, cost: int):
        """A request the service refused (HTTP 4xx incl. 429) is not charged."""
        with self.lock:
            self.st["local_spent"] -= cost
            self.st["refunded"] = self.st.get("refunded", 0) + cost
            self.save()

    def maybe_check(self, force: bool = False):
        with self.lock:
            if not force and self.since_check < 10:
                return
            self.since_check = 0
        c = self.read_count()
        with self.lock:
            self.st["observed"] = c - self.st["baseline"]
            self.st["last_count"] = c
            self.save()
            log(f"budget check: account count={c}, observed run spend={self.st['observed']}, "
                f"local estimate={self.st['local_spent']}, limit={self.limit}")


# ============================================================================ service
class ServiceError(Exception):
    def __init__(self, code, body):
        super().__init__(f"HTTP {code}: {body[:300]}")
        self.code, self.body = code, body


def post(path: str, body: dict, query: str, timeout: int) -> tuple[bytes, dict]:
    req = urllib.request.Request(f"{API}{path}?{query}", data=json.dumps(body).encode(), headers=HEADERS,
                                 method="POST")
    try:
        r = urllib.request.urlopen(req, timeout=timeout)
        return r.read(), dict(r.headers)
    except urllib.error.HTTPError as e:
        raise ServiceError(e.code, e.read().decode("utf-8", "replace")) from None


def call_service(s: dict, svc: dict, budget: Budget) -> tuple[bytes, dict]:
    """Returns (audio bytes, meta). Tries formats/models in order; retries transient errors with backoff."""
    music = s["category"] == "music"
    models = svc["music_model"] if music else svc["sfx_model"]
    formats = svc["music_formats"] if music else svc["sfx_formats"]
    cost = est_credits(s, svc)
    last = None
    for model in models:
        for fmt in formats:
            for attempt in range(4):
                if not budget.reserve(cost):
                    raise SystemExit(f"BUDGET: next request ({s['id']}, ~{cost} cr) would exceed the run limit")
                if music:
                    body = {"prompt": s["prompt"], "music_length_ms": int(s["duration_s"] * 1000),
                            "model_id": model, "force_instrumental": True}
                    path, timeout = "/v1/music", 900
                else:
                    body = {"text": s["prompt"], "duration_seconds": float(s["duration_s"]),
                            "prompt_influence": float(s.get("prompt_influence", 0.5)), "model_id": model}
                    if s.get("loop"):
                        body["loop"] = True
                    path, timeout = "/v1/sound-generation", 300
                try:
                    t0 = time.time()
                    data, hdr = post(path, body, f"output_format={fmt}", timeout)
                    budget.maybe_check()
                    log(f"  {s['id']}: {model} {fmt} -> {len(data)} bytes in {time.time() - t0:.0f}s")
                    return data, {"model": model, "format": fmt, "song_id": hdr.get("song-id"),
                                  "request": {k: v for k, v in body.items() if k != "prompt" and k != "text"},
                                  "time": time.strftime("%Y-%m-%d %H:%M:%S")}
                except ServiceError as e:
                    last = e
                    if 400 <= e.code < 500:
                        budget.refund(cost)
                    budget.maybe_check()
                    if e.code in (429, 500, 502, 503, 504):
                        wait = (15 if e.code == 429 else 10 * 3 ** attempt)
                        log(f"  {s['id']}: transient {e}; retry in {wait}s")
                        time.sleep(wait)
                        continue
                    log(f"  {s['id']}: {model}/{fmt} refused: {e}")
                    break  # try next format / model
                except (urllib.error.URLError, TimeoutError, ConnectionError, OSError) as e:
                    last = e
                    wait = 10 * 3 ** attempt
                    log(f"  {s['id']}: network {e}; retry in {wait}s")
                    time.sleep(wait)
    raise RuntimeError(f"{s['id']}: all attempts failed: {last}")


def raw_path(s: dict, fmt: str) -> str:
    ext = "wav" if fmt.startswith("wav") else ("pcm" if fmt.startswith("pcm") else fmt.split("_")[0])
    return os.path.join(RAW, f"{s['id']}.{ext}")


def find_raw(s: dict) -> tuple[str, dict] | None:
    dirs = [RAW] + ([] if s["id"] in IGNORE_LEGACY else LEGACY_RAW)
    for d in dirs:
        meta = os.path.join(d, f"{s['id']}.json")
        if not os.path.exists(meta):
            continue
        m = json.load(open(meta))
        p = os.path.join(d, os.path.basename(raw_path(s, m["format"])))
        if os.path.exists(p):
            return p, m
    return None


def fetch(s: dict, svc: dict, budget: Budget) -> tuple[str, dict]:
    os.makedirs(RAW, exist_ok=True)
    data, meta = call_service(s, svc, budget)
    p = raw_path(s, meta["format"])
    if meta["format"].startswith("pcm"):
        sr = int(meta["format"].split("_")[1])
        ratio = len(data) / (2 * sr * float(s["duration_s"]))
        meta["pcm_channels"] = 2 if ratio > 1.55 else 1
        meta["pcm_sr"] = sr
        log(f"  {s['id']}: pcm bytes/expected-mono={ratio:.2f} -> {meta['pcm_channels']} ch")
    open(p, "wb").write(data)
    json.dump(meta, open(os.path.join(RAW, f"{s['id']}.json"), "w"), indent=1)
    return p, meta


def load_raw(p: str, meta: dict) -> np.ndarray:
    if meta["format"].startswith("pcm"):
        return al.load(p, {"sr": meta["pcm_sr"], "channels": meta["pcm_channels"]})
    return al.load(p)


# ============================================================================ mastering
def _prep(x: np.ndarray, ch: int, hp: float = 30.0) -> np.ndarray:
    x = al.to_channels(x, ch)
    return al.highpass(al.remove_dc(x), hp)


def master_music(x: np.ndarray, s: dict) -> tuple[np.ndarray, dict]:
    m = s["master"]
    x = _prep(x, m.get("channels", 2))
    env = al.envelope_db(x, 0.01)
    pk = env.max()
    on = np.nonzero(env > pk - 50)[0]
    start = max(0, on[0] * int(0.01 * al.SR) - int(0.05 * al.SR))
    end = min(len(x), (np.nonzero(env > pk - 60)[0][-1] + 1) * int(0.01 * al.SR) + int(0.3 * al.SR))
    x = x[start:end]
    # was the generation cut off mid-phrase? compare last second with the loudest second
    sec = [al.rms_db(x[i:i + al.SR]) for i in range(0, max(1, len(x) - al.SR), al.SR // 2)]
    tail = al.rms_db(x[-al.SR:])
    cut = tail > max(sec) - 12
    fo = m.get("fade_out_s", 3.0) * (2.0 if cut else 1.0)
    fo = min(fo, len(x) / al.SR * 0.3)
    x = al.fade(x, m.get("fade_in_s", 0.5), fo)
    y, meas = al.gain_to_lufs(x, m["lufs"], -1.0)
    return y, {"tail_was_cut": bool(cut), "fade_out_s": round(fo, 2), **meas}


def _active_bounds(x: np.ndarray, guard_s: float, max_skip_s: float) -> tuple[int, int]:
    """Skip faded / silent edges of a long take: first and last points where the 100 ms level is within
    6 dB of the median level."""
    env = al.envelope_db(x, 0.1)
    med = np.median(env)
    ok = np.nonzero(env > med - 6)[0]
    hop = int(0.1 * al.SR)
    s = min(ok[0] * hop + int(guard_s * al.SR), int(max_skip_s * al.SR))
    e = max((ok[-1] + 1) * hop - int(guard_s * al.SR), len(x) - int(max_skip_s * al.SR))
    return s, e


def master_loop(x: np.ndarray, s: dict) -> tuple[np.ndarray, dict]:
    m = s["master"]
    x = _prep(x, m.get("channels", 2), m.get("highpass_hz", 30.0))  # audio QA: rumble-heavy beds use 50-60 Hz
    info = {}
    if m.get("rhythmic"):
        on = al.onsets(x, min_gap_s=0.25, rel_db=-18)
        if len(on) >= 5:
            per = int(np.median(np.diff(on)))
            pre = max(int(0.02 * al.SR), per // 4)
            xf = int(0.015 * al.SR)
            cands = [o for o in on if o - pre > int(0.3 * al.SR)]
            i0 = cands[0]
            last_ok = [o for o in cands if o - pre + xf <= len(x) - int(0.05 * al.SR)]
            j = last_ok[-1]
            y = al.loop_xfade(x, i0 - pre, j - pre, xf)
            info = {"method": "onset_cut", "period_s": round(per / al.SR, 3), "beats": len([o for o in cands if i0 <= o < j])}
        else:
            m = dict(m, rhythmic=False)
    if not m.get("rhythmic"):
        xf = int(m.get("xfade_s", 2.0) * al.SR)
        a, b = _active_bounds(x, 0.05, 1.5)
        e = b - xf
        y = al.loop_xfade(x, a, e, xf)
        info = {"method": "equal_power_xfade", "xfade_s": m.get("xfade_s", 2.0), "skipped_head_s": round(a / al.SR, 2),
                "skipped_tail_s": round((len(x) - b) / al.SR, 2)}
    y, meas = al.gain_to_lufs(y, m["lufs"], -1.0)
    return y, {**info, **meas}


def _trim_start(x: np.ndarray) -> np.ndarray:
    """Start 3 ms before the first 2 ms window whose RMS is within 36 dB of the loudest window
    (single stray samples / filter edge transients do not count as the start)."""
    env = al.envelope_db(x, 0.002)
    first = int(np.argmax(env > env.max() - 36))
    return x[max(0, first * int(0.002 * al.SR) - int(0.003 * al.SR)):]


def master_oneshot(x: np.ndarray, s: dict, max_s: float | None = None) -> np.ndarray:
    m = s["master"]
    if x.shape[1] != m.get("channels", 1):
        x = al.to_channels(x, m.get("channels", 1))
    x = al.highpass(al.remove_dc(x), m.get("highpass_hz", 30.0))
    if m.get("window_s"):  # audio QA: keep only [loudest 5 ms - pre, + post] (one clean hit out of several)
        pre, post = m["window_s"]
        e5 = al.envelope_db(x, 0.005)
        c = int(np.argmax(e5)) * int(0.005 * al.SR)
        x = x[max(0, c - int(pre * al.SR)):c + int(post * al.SR)].copy()
        nf = int(0.3 * len(x))
        x[-nf:] *= (0.5 + 0.5 * np.cos(np.linspace(0, np.pi, nf)))[:, None]
    x = _trim_start(x)
    if m.get("reverb_s"):  # synthetic distance tail: decorrelated decaying-noise IR, wet mix
        rng = np.random.default_rng(7)
        n = int(m["reverb_s"] * al.SR)
        decay = np.exp(-6.9 * np.arange(n) / n)[:, None]  # -60 dB over reverb_s
        ir = rng.standard_normal((n, x.shape[1])) * decay
        ir = al.highpass(ir.astype(np.float32), 200.0)
        from scipy.signal import fftconvolve
        wet = np.stack([fftconvolve(x[:, c], ir[:, c]) for c in range(x.shape[1])], 1)
        wet *= np.sqrt(np.mean(x ** 2)) / max(np.sqrt(np.mean(wet[: len(x)] ** 2)), 1e-9)
        dry = np.concatenate([x, np.zeros((n - 1, x.shape[1]), np.float32)])
        x = (dry + m.get("reverb_wet", 0.35) * wet).astype(np.float32)
    env = al.envelope_db(x, 0.005)
    alive = np.nonzero(env > env.max() - 50)[0]
    end = min(len(x), (alive[-1] + 1) * int(0.005 * al.SR) + int(0.05 * al.SR))
    lim = int((max_s or m.get("max_s", 4.0)) * al.SR)
    capped = end > lim
    x = x[:min(end, lim)]
    x = al.remove_dc(_trim_start(x))  # the cap can remove the loudest part, which moves the relative threshold
    n = len(x) / al.SR
    fo = max(0.12, 0.25 * n) if capped else min(0.08, max(0.04, 0.3 * n))
    if m.get("fade_out_s"):  # audio QA: takes that end while still sounding (purr, ratchet) need a real fade
        fo = max(fo, m["fade_out_s"])
    x = al.fade(x, 0.001, min(fo, 0.5 * n))
    x = x * (10 ** (m.get("peak_db", -3.0) / 20) / max(np.abs(x).max(), 1e-9))
    return x.astype(np.float32)


def slice_steps(x: np.ndarray, s: dict) -> list[np.ndarray]:
    """Cut a walking take into single steps (rewritten by audio QA: the first version ran each step up to
    ~40 ms before the next envelope PEAK, so slices often contained the next step's onset, and steps on a
    noisy bed (grass, sand) were cut while still loud).
    A step = the main transient (smoothed-envelope peak >= 0.4 s from its neighbours, >= 10 dB over the floor)
    plus anything within `group_s` after it (heel-toe, snow crunch).  It ends at the earlier of: decay to
    30 dB under its peak (or 3 dB over the floor), max_s, or `guard` before the NEXT step's rise.  Steps that
    have not decayed by 15 dB at their end are rejected when enough clean ones exist.  A raised-cosine fade
    over the last `fade_frac` of the step makes the end click-free."""
    from scipy.signal import find_peaks
    m = s["master"]
    x = al.highpass(al.remove_dc(al.to_channels(x, 1)), m.get("highpass_hz", 60.0))
    hs = 0.005
    hop = int(hs * al.SR)
    env = al.envelope_db(x, hs)
    sm = np.convolve(env, np.ones(3) / 3, mode="same")  # 15 ms smoothing
    floor = np.percentile(sm, 20)
    pk, _ = find_peaks(sm, distance=int(0.4 / hs), prominence=10, height=floor + 10)
    # rise point of each step: walk back from the peak while within 18 dB of it (max 80 ms)
    rise = []
    for p in pk:
        a = p
        while a > 0 and sm[a - 1] > sm[p] - 18 and (p - a) * hs < 0.08:
            a -= 1
        rise.append(max(0, a - 1))
    group = int(m.get("group_s", 0.25) / hs)
    guard = int(0.03 / hs)
    max_n = int(m.get("max_s", 0.5) / hs)
    cands = []
    for k, p in enumerate(pk):
        a = rise[k]
        lim = min(len(sm) - 1, a + max_n, (rise[k + 1] - guard) if k + 1 < len(pk) else len(sm) - 1)
        if lim - a < int(0.12 / hs) or a <= 1:
            continue
        b = min(p + group, lim)
        while b < lim and sm[b] > max(sm[p] - 30, floor + 3):
            b += 1
        decay = sm[p] - np.max(sm[max(b - 4, a):b + 1])
        cands.append((a * hop, (b + 1) * hop, float(sm[p]), float(decay)))
    if not cands:
        return []
    clean = [c for c in cands if c[3] >= 15]
    pool = clean if len(clean) >= s.get("variants", 4) else sorted(cands, key=lambda c: -c[3])[: max(s.get("variants", 4), len(clean))]
    lv = np.array([c[2] for c in pool])
    order = np.argsort(np.abs(lv - np.median(lv)))
    chosen = sorted(order[: s.get("variants", 4)])
    out = []
    for i in chosen:
        a, b = pool[i][0], pool[i][1]
        seg = x[a:b].copy()
        n = len(seg)
        nf = max(int(0.04 * al.SR), int(m.get("fade_frac", 0.35) * n))
        seg[-nf:] *= (0.5 + 0.5 * np.cos(np.linspace(0, np.pi, nf)))[:, None]
        out.append(master_oneshot(seg, s, m.get("max_s", 0.5)))
    return out


# ============================================================================ manifest
def manifest_update(entries: list[dict]) -> None:
    os.makedirs(OUT_ROOT, exist_ok=True)
    os.makedirs(WORK, exist_ok=True)
    with open(os.path.join(WORK, "audio_manifest.lock"), "w") as lk:
        fcntl.flock(lk, fcntl.LOCK_EX)
        doc = None
        if os.path.exists(MANIFEST):
            try:
                doc = json.load(open(MANIFEST, encoding="utf-8"))
            except json.JSONDecodeError:
                raise SystemExit(f"{MANIFEST} is not valid JSON (concurrent writer?); not touching it")
        # accept the shapes a colleague might use: {"sounds": [...]}, [...], or {id: {...}}
        if doc is None:
            doc = {"version": 1, "sounds": []}
        if isinstance(doc, list):
            lst, shape = doc, "list"
        elif isinstance(doc, dict) and isinstance(doc.get("sounds"), list):
            lst, shape = doc["sounds"], "sounds"
        elif isinstance(doc, dict) and isinstance(doc.get("sounds"), dict):
            lst, shape = [dict(v, id=k) for k, v in doc["sounds"].items()], "sounds_map"
        elif isinstance(doc, dict) and all(isinstance(v, dict) for v in doc.values()):
            lst, shape = [dict(v, id=k) for k, v in doc.items()], "map"
        else:
            raise SystemExit("unknown manifest shape; not touching it")
        by = {e.get("id"): i for i, e in enumerate(lst)}
        for e in entries:
            if e["id"] in by:
                lst[by[e["id"]]].update(e)
            else:
                lst.append(e)
                by[e["id"]] = len(lst) - 1
        lst.sort(key=lambda e: (e.get("category", ""), e.get("id", "")))
        if shape == "list":
            out = lst
        elif shape == "sounds":
            doc["sounds"] = lst
            out = doc
        elif shape == "sounds_map":
            doc["sounds"] = {e["id"]: {k: v for k, v in e.items() if k != "id"} for e in lst}
            out = doc
        else:
            out = {e["id"]: {k: v for k, v in e.items() if k != "id"} for e in lst}
        tmp = MANIFEST + ".tmp"
        json.dump(out, open(tmp, "w", encoding="utf-8"), indent=1, ensure_ascii=False)
        os.replace(tmp, MANIFEST)


def measure_file(p: str) -> dict:
    x = al.load(p)
    r = al.ebur128(x)
    return {"duration_s": round(len(x) / al.SR, 3), "lufs": None if not np.isfinite(r["lufs"]) else round(r["lufs"], 1),
            "peak_db": round(r["true_peak_db"], 1), "sample_peak_db": round(al.peak_db(x), 2), "x": x}


def manifest_entry(s: dict, files: list[str], extra: dict) -> dict:
    ms = [measure_file(f) for f in files]
    rel = [os.path.relpath(f, OUT_ROOT) for f in files]
    e = {"id": s["id"], "file": rel[0], "category": s["category"], "loop": bool(s.get("loop")),
         "duration_s": ms[0]["duration_s"], "lufs": ms[0]["lufs"], "peak_db": ms[0]["peak_db"],
         "suggested_base_gain_db": s.get("gain_db", 0.0), "chapter": s["chapter"], "note": s.get("note", ""),
         "channels": int(ms[0]["x"].shape[1]), "source": "elevenlabs", "owner": "audio_recorded"}
    if len(rel) > 1:
        e["variants"] = rel
        e["duration_s"] = round(float(np.mean([m["duration_s"] for m in ms])), 3)
    if s.get("loop"):
        e["seam"] = al.seam_metrics(ms[0]["x"])
        e["seam"] = {k: float(v) for k, v in e["seam"].items()}
    if s.get("hours"):
        e["hours"] = s["hours"]
    if s.get("spatial"):
        e["spatial"] = s["spatial"]
    if s.get("pitch_variance"):
        e["pitch_variance"] = s["pitch_variance"]
    for k in ("tail_was_cut", "method"):
        if k in extra:
            e[k] = extra[k]
    return e


# ============================================================================ main
def process(s: dict, svc: dict, budget: Budget | None, remaster_only: bool) -> dict | None:
    files = final_files(s)
    raw = find_raw(s)
    if raw is None:
        if remaster_only:
            log(f"{s['id']}: no raw download to remaster")
            return None
        log(f"{s['id']}: generating ({s['category']}, {s['duration_s']} s, ~{est_credits(s, svc)} cr)")
        raw = fetch(s, svc, budget)
    p, meta = raw
    x = load_raw(p, meta)
    extra = {}
    if s["kind"] == "music":
        y, extra = master_music(x, s)
        al.write_ogg(files[0], y)
    elif s["kind"] in ("ambience", "loop"):
        y, extra = master_loop(x, s)
        al.write_ogg(files[0], y)
    elif s["kind"] == "footsteps":
        outs = slice_steps(x, s)
        if len(outs) < len(files):
            log(f"{s['id']}: only {len(outs)} clean steps found (wanted {len(files)})")
        for f in files:
            if os.path.exists(f):
                os.remove(f)
        files = files[: len(outs)]
        for f, y in zip(files, outs):
            al.write_wav16(f, y)
        if not files:
            return None
    else:
        al.write_wav16(files[0], master_oneshot(x, s))
    e = manifest_entry(s, files, extra)
    e["generator"] = {"model": meta.get("model"), "format": meta.get("format")}
    log(f"{s['id']}: done {e['duration_s']} s lufs={e['lufs']} tp={e['peak_db']}"
        + (f" seam={e['seam']['score']}" if "seam" in e else "") + (" (tail cut, long fade)" if extra.get("tail_was_cut") else ""))
    return e


def select(sounds: list[dict], args) -> list[dict]:
    sel = sounds
    if args.category:
        sel = [s for s in sel if s["category"] == args.category]
    pats = (args.only or []) + (args.regen or []) + (args.remaster or [])
    if pats:
        def hit(i):
            return any(i == p or (p.endswith("*") and i.startswith(p[:-1])) for p in pats)
        sel = [s for s in sel if hit(s["id"])]
    return sel


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--list", action="store_true")
    ap.add_argument("--dry-run", action="store_true")
    ap.add_argument("--only", nargs="+")
    ap.add_argument("--regen", nargs="+")
    ap.add_argument("--remaster", nargs="+")
    ap.add_argument("--category", choices=["music", "ambience", "loops", "sfx"])
    ap.add_argument("--budget", type=int, default=45000)
    ap.add_argument("--reset-budget", action="store_true", help="start a new run baseline")
    ap.add_argument("--workers", type=int, default=2, help="the pro tier allows 2 concurrent requests")
    args = ap.parse_args()

    doc = load_sounds()
    svc = doc["service"]
    sel = select(doc["sounds"], args)

    if args.list or args.dry_run:
        tot = 0
        for s in sel:
            done = all(os.path.exists(f) for f in final_files(s))
            hasraw = find_raw(s) is not None
            need = not done and not hasraw
            c = est_credits(s, svc) if need else 0
            tot += c
            st = "done" if done else ("raw-only" if hasraw else "missing")
            print(f"{s['id']:34s} {s['category']:9s} {s['duration_s']:>6} s  {st:8s} {c:>6} cr  {s.get('note', '')[:60]}")
        print(f"\n{len(sel)} sounds; estimated credits to generate the missing ones: {tot}")
        return

    if args.regen:
        for s in sel:
            for f in final_files(s):
                if os.path.exists(f):
                    os.remove(f)
            IGNORE_LEGACY.add(s["id"])
            r = find_raw(s)
            if r and os.path.dirname(r[0]) == RAW:
                os.remove(r[0])
                os.remove(os.path.join(RAW, f"{s['id']}.json"))
    if args.remaster:
        for s in sel:
            for f in final_files(s):
                if os.path.exists(f):
                    os.remove(f)

    todo = [s for s in sel if not all(os.path.exists(f) for f in final_files(s))]
    needs_api = [s for s in todo if find_raw(s) is None]
    budget = Budget(args.budget, args.reset_budget) if needs_api and not args.remaster else None
    log(f"{len(todo)} to process ({len(needs_api)} need the service)")
    failures = []
    entries = []

    def run(s):
        return process(s, svc, budget, bool(args.remaster))

    # music first (longest requests), then the rest
    todo.sort(key=lambda s: (s["category"] != "music", -float(s["duration_s"])))
    with ThreadPoolExecutor(max_workers=max(1, args.workers)) as ex:
        futs = {ex.submit(run, s): s for s in todo}
        for f in as_completed(futs):
            s = futs[f]
            try:
                e = f.result()
                if e:
                    entries.append(e)
                    manifest_update([e])
                else:
                    failures.append((s["id"], "no output"))
            except SystemExit as e:
                failures.append((s["id"], str(e)))
                log(str(e))
            except Exception as e:  # noqa: BLE001
                failures.append((s["id"], repr(e)))
                log(f"{s['id']}: FAILED {e!r}")
    if budget:
        budget.maybe_check(force=True)
        log(f"run spend: observed={budget.st['observed']} local-estimate={budget.st['local_spent']}")
    log(f"done: {len(entries)} written, {len(failures)} failed")
    for i, r in failures:
        log(f"  FAILED {i}: {r}")


if __name__ == "__main__":
    main()
