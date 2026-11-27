"""Sunturn sound designs.  Every function returns a float64 stereo array (n, 2), un-normalised.
Physical-ish modal models: each struck object is a set of decaying modes (some split into
close pairs so they beat slowly), excited through a mallet-contact force pulse, given a little
per-channel radiation difference for width, then placed in a short early-reflection space."""
from __future__ import annotations

import functools
import numpy as np

from dsp import (SR, TAU, mtof, rng, t_axis, modal, split_pair, strike, widen, pan, room_ir,
                 reverb, filt, fade, adsr, smooth_curve, colored_noise, band_noise_periodic,
                 tv_bandpass_fast, undb, mallet_pulse)
import scipy.signal as sps


# ============================================================================ shared helpers
@functools.lru_cache(maxsize=None)
def _ir(name: str):
    spaces = {
        # small warm wooden room: shop, workshop, UI
        "small": dict(seed=11, rt60=0.55, er_ms=(5, 38), n_er=12, damp_hz=7000, tail_gain=0.30),
        # medium room with soft walls (puzzle feedback, music box)
        "room": dict(seed=12, rt60=0.9, er_ms=(7, 55), n_er=14, damp_hz=6500, tail_gain=0.35),
        # temple valley / outdoor town: sparse late reflections, longer darker tail
        "valley": dict(seed=13, rt60=2.6, er_ms=(30, 180), n_er=10, damp_hz=3500, tail_gain=0.45,
                       predelay_ms=12),
        "town": dict(seed=14, rt60=1.8, er_ms=(25, 140), n_er=12, damp_hz=4500, tail_gain=0.40,
                     predelay_ms=10),
        # airy shimmer hall for signature moments and pads
        "hall": dict(seed=15, rt60=2.4, er_ms=(10, 80), n_er=18, damp_hz=8000, tail_gain=0.55),
        "clockroom": dict(seed=16, rt60=0.7, er_ms=(4, 30), n_er=14, damp_hz=5000, tail_gain=0.30),
    }
    return room_ir(**spaces[name])


def modal_stereo(modes, dur, seed, spread_db=2.0):
    """Two slightly different radiation patterns (per-mode gain differences) -> natural width."""
    r = rng(seed)
    out = []
    for ch in range(2):
        mm = []
        for m in modes:
            m2 = dict(m)
            m2["amp"] = m["amp"] * undb(r.uniform(-spread_db, spread_db))
            mm.append(m2)
        out.append(modal(mm, dur))
    return np.stack(out, axis=1)


def excite(ir_st, contact_ms, power=1.5):
    return np.stack([strike(ir_st[:, c], contact_ms, power) for c in range(2)], axis=1)


def click(n, seed, lo, hi, ms, level):
    """Short band-limited noise burst (contact / pin / pawl click), stereo."""
    m = int(ms * 1e-3 * SR)
    x = np.zeros((n, 2))
    if m < 4:
        m = 4
    r = rng(seed)
    for c in range(2):
        nz = r.standard_normal(m) * np.exp(-np.linspace(0, 6, m))
        nz = filt(filt(nz, "hp", lo, 0.7), "lp", hi, 0.7)
        x[:m, c] = nz * level
    return x


def place(dst, src, t, gain=1.0):
    i = int(round(t * SR))
    e = min(len(dst), i + len(src))
    dst[i:e] += gain * src[: e - i]
    return dst


def place_circ(dst, src, t, gain=1.0):
    """Add src into dst at time t, wrapping around (for seamless loops)."""
    n = len(dst)
    i = int(round(t * SR)) % n
    k = 0
    while k < len(src):
        e = min(n - i, len(src) - k)
        dst[i:i + e] += gain * src[k:k + e]
        k += e
        i = 0
    return dst


def clean(x, hp=28.0, lp=17500.0):
    return filt(filt(x, "hp", hp, 0.6), "lp", lp, 0.6)


def scaled(modes, f):
    return [dict(m, f=m["r"] * f) for m in modes]


# ============================================================================ bell_small
def bell_small(midi, seed=0):
    """Small bright brass hand/shop bell.  Tuned fundamental + tuned twelfth (3.0, handbell
    practice) and inharmonic upper modes; every mode split -> slow beating; hard brass clapper."""
    f = mtof(midi)
    r = rng(1000 + midi)
    T1 = 3.4 * (523.25 / f) ** 0.5
    spec = [  # ratio, amp, t60 factor
        (1.000, 1.00, 1.00), (2.420, 0.42, 0.55), (3.000, 0.50, 0.50), (4.170, 0.32, 0.36),
        (5.430, 0.24, 0.27), (6.830, 0.16, 0.20), (8.390, 0.10, 0.15), (10.08, 0.06, 0.11)]
    modes = []
    for k, (ratio, amp, tf) in enumerate(spec):
        beat = 0.45 if k == 0 else r.uniform(0.6, 2.8)
        bal = 0.62 if k == 0 else r.uniform(0.35, 0.65)  # partial-depth beating, no dead nulls
        modes += split_pair(f * ratio, amp, T1 * tf, beat, bal)
    dur = T1 * 1.25 + 0.2
    x = excite(modal_stereo(modes, dur, seed), 0.22, 1.2)
    x += click(len(x), seed + 7, 3000, 9000, 3.0, 0.02)
    x = reverb(x, _ir("small"), wet=0.22)
    return clean(x)


# ============================================================================ chime_glass
def chime_glass(midi, seed=0):
    """Soft glass rod chime: free-free bar modes (1, 2.756, 5.404, 8.933), felt mallet."""
    f = mtof(midi)
    r = rng(2000 + midi)
    T1 = 4.6 * (523.25 / f) ** 0.4
    spec = [(1.0, 1.0, 1.0), (2.756, 0.38, 0.42), (5.404, 0.16, 0.20), (8.933, 0.07, 0.11)]
    modes = []
    for k, (ratio, amp, tf) in enumerate(spec):
        modes += split_pair(f * ratio, amp, T1 * tf, 0.32 if k == 0 else r.uniform(0.7, 2.0),
                            0.5 if k == 0 else r.uniform(0.4, 0.6))
    dur = T1 * 1.2 + 0.2
    x = excite(modal_stereo(modes, dur, seed, 1.5), 1.1, 2.0)
    x += click(len(x), seed + 3, 5000, 12000, 1.5, 0.004)  # tiny glassy 'ting' of contact
    x = reverb(x, _ir("hall"), wet=0.28)
    return clean(x)


# ============================================================================ kalimba
def kalimba(midi, seed=0):
    """Thumb piano: clamped-free tine (1, 6.267, 17.55) + small 2nd harmonic from the bridge
    nonlinearity, thumb-flesh pluck, and a hollow wooden box with a Helmholtz-ish resonance."""
    f = mtof(midi)
    T1 = 2.6 * (261.63 / f) ** 0.35
    modes = split_pair(f, 1.0, T1, 0.25)
    modes += [dict(f=2 * f, amp=0.07, t60=T1 * 0.35), dict(f=6.267 * f, amp=0.30, t60=0.42),
              dict(f=17.55 * f, amp=0.05, t60=0.12)]
    body = [dict(f=185, amp=0.10, t60=0.22), dict(f=410, amp=0.07, t60=0.14),
            dict(f=930, amp=0.05, t60=0.08), dict(f=1700, amp=0.03, t60=0.05)]
    dur = T1 * 1.25 + 0.2
    x = excite(modal_stereo(modes, dur, seed, 1.5), 1.6, 1.8)
    x += excite(modal_stereo(body, dur, seed + 1, 2.0), 3.0, 1.5)
    x += click(len(x), seed + 5, 400, 3500, 9.0, 0.012)  # thumb/nail on metal
    x = reverb(x, _ir("room"), wet=0.18)
    return clean(x)


# ============================================================================ music box
def music_box(midi, seed=0):
    """Busker's music-box comb: steel tooth (two near-unison teeth per note -> gentle chorus),
    pin pluck with a tiny release click, small wooden case resonances."""
    f = mtof(midi)
    T1 = 2.2 * (523.25 / f) ** 0.45
    modes = split_pair(f, 1.0, T1, 1.3)
    modes += [dict(f=2 * f, amp=0.10, t60=T1 * 0.4), dict(f=3 * f, amp=0.035, t60=T1 * 0.25),
              dict(f=6.267 * f, amp=0.20, t60=0.25)]
    body = [dict(f=360, amp=0.05, t60=0.10), dict(f=820, amp=0.06, t60=0.08),
            dict(f=1550, amp=0.04, t60=0.06)]
    dur = T1 * 1.25 + 0.2
    x = excite(modal_stereo(modes, dur, seed, 1.0), 0.35, 1.2)
    x += excite(modal_stereo(body, dur, seed + 1), 0.6)
    x += click(len(x), seed + 9, 5000, 14000, 1.2, 0.012)
    x = reverb(x, _ir("room"), wet=0.2)
    return clean(x)


# ============================================================================ great bronze bell
BRONZE_SPEC = [  # ratio, amp, t60 (s), beat (Hz)
    (1.000, 1.00, 15.0, 0.31), (2.080, 0.62, 11.0, 0.52), (2.710, 0.45, 8.5, 0.83),
    (3.630, 0.36, 6.4, 1.15), (4.790, 0.27, 5.0, 0.70), (5.950, 0.19, 3.8, 1.60),
    (7.420, 0.13, 2.8, 2.10), (9.100, 0.08, 2.0, 2.60), (11.20, 0.05, 1.4, 3.10),
    (13.60, 0.03, 1.0, 3.60)]


def bronze_modes(f, strength):
    modes = []
    for k, (ratio, amp, t60, beat) in enumerate(BRONZE_SPEC):
        # harder strikes put relatively more energy into the upper modes
        a = amp * (1.0 + 0.35 * (strength - 1) * min(k, 5) / 5)
        rise = 0.35 if k == 0 else (0.12 if k == 1 else None)  # the hum blooms in
        for m in split_pair(f * ratio, a, t60, beat, 0.6):
            if rise:
                m["rise"] = rise
            modes.append(m)
    return modes


def log_thump(n, seed, level, contact_ms):
    """The swinging wooden log (shumoku) itself: a dull short woody body + air."""
    wood = [dict(f=95, amp=1.0, t60=0.16), dict(f=210, amp=0.6, t60=0.12),
            dict(f=430, amp=0.3, t60=0.07), dict(f=820, amp=0.12, t60=0.05)]
    x = excite(modal_stereo(wood, n / SR, seed), contact_ms * 1.5, 1.5)
    x += click(n, seed + 1, 150, 1200, 25, 0.25)
    return x * level


def bell_bronze_strike(strength: int, seed=0):
    """Great temple bell, C2 hum.  strength 1..3 (soft, medium, full)."""
    f = mtof(36)  # C2
    contact = {1: 14.0, 2: 10.0, 3: 7.0}[strength]
    amp = {1: 0.45, 2: 0.72, 3: 1.0}[strength]
    dur = 15.0
    x = excite(modal_stereo(bronze_modes(f, strength), dur, seed, 1.5), contact, 1.8) * amp
    x += log_thump(len(x), seed + 4, 0.02 * amp * (0.6 + 0.4 * strength), contact)
    x = reverb(x, _ir("valley"), wet=0.30)
    return clean(x, hp=24)


def bell_bronze_log_touch(seed=0):
    """The soft pre-strike: the monk lets the log just kiss the bell. A woody 'thup' and a
    faint, quickly settling hum."""
    f = mtof(36)
    dur = 5.0
    modes = [dict(m, amp=m["amp"] * (1.0 if m["f"] < 3 * f else 0.25),
                  t60=m["t60"] * 0.35) for m in bronze_modes(f, 1)]
    x = excite(modal_stereo(modes, dur, seed, 1.5), 28.0, 2.0) * 0.12
    x += log_thump(len(x), seed + 4, 0.03, 20.0)
    x = reverb(x, _ir("valley"), wet=0.25)
    return clean(x, hp=24)


# ============================================================================ town clock bell
CHURCH_SPEC = [  # ratio to prime, amp, t60 factor, beat
    (0.500, 0.45, 1.60, 0.20), (1.000, 0.60, 1.00, 0.35), (1.183, 0.42, 0.78, 0.9),
    (1.506, 0.20, 0.62, 1.2), (2.000, 1.00, 0.58, 0.6), (2.510, 0.30, 0.42, 1.5),
    (2.670, 0.18, 0.38, 1.8), (3.010, 0.22, 0.32, 2.2), (4.000, 0.14, 0.22, 2.6),
    (5.040, 0.07, 0.15, 3.2)]


def tower_bell(midi, seed=0, dur=None, gain=1.0):
    """Mid-size cast tower bell, church-bell partial series (hum, prime, tierce, quint,
    nominal ...).  The named note is the prime (= nominal / 2 = perceived strike pitch)."""
    f = mtof(midi)
    T = 7.0 * (196.0 / f) ** 0.6
    modes = []
    for ratio, amp, tf, beat in CHURCH_SPEC:
        modes += split_pair(f * ratio, amp, T * tf, beat, 0.55)
    dur = dur or T * 1.7
    x = excite(modal_stereo(modes, dur, seed, 2.0), 0.9, 1.4) * gain
    x += click(len(x), seed + 2, 1500, 7000, 4.0, 0.015 * gain)  # iron hammer on bronze
    return x


def bell_town_strike(seed=0):
    x = tower_bell(55, seed)  # G3
    return clean(reverb(x, _ir("town"), wet=0.32))


QUARTER_PHRASE = [(64, 0.00, 0.85), (62, 0.62, 0.80), (64, 1.24, 0.82), (60, 1.86, 0.78),
                  (62, 2.80, 0.80), (55, 3.55, 1.00)]  # E D E C . D G(hour bell) - original


def bell_town_quarter(seed=0):
    total = 3.55 + 9.0
    x = np.zeros((int(total * SR), 2))
    for i, (m, t, g) in enumerate(QUARTER_PHRASE):
        b = tower_bell(m, seed + 31 * i, gain=g)
        p = {64: -0.25, 62: 0.2, 60: 0.35, 55: 0.0}[m]  # the four bells hang apart
        place(x, b * np.array([1 - 0.5 * p, 1 + 0.5 * p]), t)
    return clean(reverb(x, _ir("town"), wet=0.32))


# ============================================================================ clock tick / tock
def _escapement(kind, seed, gain=1.0):
    n = int(0.35 * SR)
    r = rng(seed)
    j = lambda: r.uniform(0.97, 1.03)  # noqa: E731  (tiny variation between ticks)
    if kind == "tick":
        metal = [dict(f=2850 * j(), amp=0.5, t60=0.05), dict(f=4120 * j(), amp=0.45, t60=0.04),
                 dict(f=6300 * j(), amp=0.30, t60=0.03), dict(f=9150 * j(), amp=0.15, t60=0.02)]
        frame = [dict(f=520, amp=0.35, t60=0.12), dict(f=1150, amp=0.25, t60=0.09)]
        contact, cl = 0.12, (3000, 12000, 0.8, 0.10)
    else:  # tock: the other pallet - lower, rounder, woodier
        metal = [dict(f=1930 * j(), amp=0.45, t60=0.05), dict(f=3320 * j(), amp=0.35, t60=0.04),
                 dict(f=5080 * j(), amp=0.18, t60=0.03)]
        frame = [dict(f=310, amp=0.45, t60=0.14), dict(f=780, amp=0.28, t60=0.10)]
        contact, cl = 0.25, (1500, 7000, 1.2, 0.08)
    x = excite(modal_stereo(metal, 0.35, seed), contact, 1.2)
    x += excite(modal_stereo(frame, 0.35, seed + 1), contact * 3)
    x += click(len(x), seed + 2, *cl)
    return x * gain


def clock_tick(seed=0):
    return clean(reverb(_escapement("tick", seed), _ir("clockroom"), wet=0.25))


def clock_tock(seed=0):
    return clean(reverb(_escapement("tock", seed), _ir("clockroom"), wet=0.25))


def clock_tick_loop(seed=0, seconds=10):
    """10 s seamless: tick on even seconds, tock on odd; tiny timing/level life; circular room."""
    n = seconds * SR
    x = np.zeros((n, 2))
    r = rng(seed)
    for k in range(seconds):
        kind = "tick" if k % 2 == 0 else "tock"
        ev = _escapement(kind, seed + 17 * k, undb(r.uniform(-0.8, 0.8)))
        place_circ(x, ev, k + 0.05 + r.uniform(-0.003, 0.003))
    x = reverb(x, _ir("clockroom"), wet=0.25, circular=True)
    return circ_clean(x)


def circ_clean(x, hp=28.0, lp=17500.0):
    """Zero-phase-free circular filtering for loops: filter three copies, keep the middle."""
    y = clean(np.concatenate([x, x, x]), hp, lp)
    return y[len(x): 2 * len(x)]


# ============================================================================ Lokum's bell
def lokum_tinkle(variant, seed=0):
    """Tiny brass shell bell (A6) with a loose clapper: 2-4 quick hits, each a bit different."""
    f = mtof(93)
    r = rng(5000 + variant)
    spec = [(1.0, 1.0, 1.0), (2.32, 0.45, 0.5), (2.96, 0.30, 0.42), (4.18, 0.20, 0.3),
            (5.62, 0.10, 0.2)]
    T1 = 1.1
    nhits = [2, 3, 3, 4, 2, 3][variant]
    x = np.zeros((int(1.9 * SR), 2))
    t = 0.0
    for h in range(nhits):
        modes = []
        for k, (ratio, amp, tf) in enumerate(spec):
            a = amp * (r.uniform(0.6, 1.4) if k else 1.0)
            modes += split_pair(f * ratio, a, T1 * tf, 0.0 if k == 0 else r.uniform(1, 4), 0.5)
        hit = excite(modal_stereo(modes, 1.4, seed + 13 * h + variant), 0.18, 1.2)
        hit += click(len(hit), seed + 99 + h, 4000, 12000, 1.0, 0.03)
        g = (0.62 ** h) * r.uniform(0.85, 1.0)
        place(x, hit, t, g)
        t += r.uniform(0.055, 0.15)
    x = reverb(x, _ir("small"), wet=0.15)
    return clean(x)


# ============================================================================ incense chimes
def incense_chime(midi, seed=0):
    """A little weight drops onto a small rin-like bowl: the soft wooden release 'tk', the
    strike, and one tiny bounce. Bowl modes (1, 2.74, 5.07, 7.92) beat slowly."""
    f = mtof(midi)
    r = rng(6000 + midi)
    T1 = 5.5 * (784.0 / f) ** 0.5
    spec = [(1.0, 1.0, 1.0, 0.5), (2.74, 0.45, 0.5, 1.7), (5.07, 0.18, 0.28, 2.6),
            (7.92, 0.08, 0.16, 3.3)]
    modes = []
    for ratio, amp, tf, beat in spec:
        modes += split_pair(f * ratio, amp, T1 * tf, beat * r.uniform(0.85, 1.15), 0.5)
    dur = T1 * 1.2 + 0.4
    x = np.zeros((int(dur * SR) + SR // 2, 2))
    rel = click(int(0.1 * SR), seed + 1, 600, 4000, 6.0, 0.05)  # release latch
    place(x, rel, 0.0)
    ring = excite(modal_stereo(modes, dur, seed, 1.5), 0.5, 1.4)
    place(x, ring, 0.09)
    place(x, ring, 0.09 + 0.085, 0.18)  # bounce
    x = reverb(x, _ir("room"), wet=0.25)
    return clean(x)


# ============================================================================ glass harmonica voice
def glass_voice(f, n, env, seed, vib_cents=3.0):
    """Rubbed-glass tone: near-sine with a whisper of overtones, slow pitch wander and a
    faint rub noise band.  env: amplitude array length n."""
    r = rng(seed)
    t = np.arange(n) / SR
    wander = np.zeros(n)
    for k in range(3):
        wander += np.sin(TAU * r.uniform(0.15, 0.7) * t + r.uniform(0, TAU)) / (k + 1)
    ratio = 2 ** (vib_cents * wander / 1.8 / 1200)
    ph = TAU * np.cumsum(f * ratio) / SR
    y = np.sin(ph) + 0.06 * np.sin(2 * ph) + 0.025 * np.sin(3 * ph) + 0.015 * np.sin(2.71 * ph)
    rub = filt(r.standard_normal(n), "bp", f, 6.0) * 0.06
    am = 1 + 0.04 * np.sin(TAU * r.uniform(2.5, 4.5) * t)
    return (y * am + rub) * env


def bell_sparkle(midi, seed, dur=2.5):
    f = mtof(midi)
    r = rng(seed)
    spec = [(1.0, 1.0, 1.0), (2.42, 0.35, 0.5), (3.0, 0.35, 0.45), (4.17, 0.2, 0.3), (5.43, 0.1, 0.2)]
    modes = []
    for k, (ratio, amp, tf) in enumerate(spec):
        modes += split_pair(f * ratio, amp, 1.8 * tf, r.uniform(0.5, 2.5), 0.5)
    return excite(modal_stereo(modes, dur, seed, 2.5), 0.3, 1.2)


# ============================================================================ lens caught
def lens_caught(short=False, seed=0):
    """The light is caught: rubbed glasses swell (E5, G5, C6 entering), then open into a wide
    C major chord with bell sparkles, then a long tender decay."""
    total = 2.5 if short else 9.0
    open_t = 0.85 if short else 4.4
    n = int(total * SR)
    x = np.zeros((n, 2))
    r = rng(seed + 77)
    # swell voices: (midi, enter time, pan)
    swell = [(76, 0.0, -0.25), (79, 0.25 if short else 1.2, 0.3), (84, 0.5 if short else 2.3, 0.0)]
    end_rel = total - (0.25 if short else 0.6)
    for i, (m, t0, p) in enumerate(swell):
        env = smooth_curve([(t0, 0.0), (open_t, 0.55 + 0.1 * i), (open_t + 0.25, 0.42),
                            (end_rel, 0.0)], n)
        # slight exponential (convex) shape on the swell so it blooms rather than ramps
        env = env ** 1.4
        v = glass_voice(mtof(m), n, env, seed + i)
        x += pan(v, p)
    # the opening chord: wide voicing, glass voices with soft attack
    chord = [(48, -0.1, 0.35), (55, 0.15, 0.32), (60, -0.3, 0.42), (64, 0.35, 0.42),
             (67, -0.4, 0.36), (72, 0.4, 0.30), (76, 0.0, 0.22), (79, 0.2, 0.15)]
    for i, (m, p, g) in enumerate(chord):
        a = open_t + 0.02 * i
        env = smooth_curve([(a - 0.02, 0.0), (a + (0.12 if short else 0.35), g),
                            (a + (0.4 if short else 1.6), g * 0.75), (end_rel, 0.0)], n)
        x += pan(glass_voice(mtof(m), n, env, seed + 20 + i, 2.0), p)
    # bell sparkles (pentatonic C), denser at the opening, thinning out
    k = 0
    tt = open_t
    stop = total - (0.9 if short else 2.6)
    notes = [84, 86, 88, 91, 93, 96, 98, 100]
    while tt < stop:
        m = notes[int(r.integers(len(notes)))]
        g = 0.22 * np.exp(-(tt - open_t) / (0.6 if short else 1.8)) * r.uniform(0.6, 1.0)
        sp = bell_sparkle(m, seed + 300 + k, dur=min(2.2, total - tt))
        sp = sp * np.array([1 + 0.5 * r.uniform(-1, 1), 1 + 0.5 * r.uniform(-1, 1)])
        place(x, sp, tt, g)
        tt += r.uniform(0.05, 0.16) * (1 + (tt - open_t) * (1.5 if short else 0.45))
        k += 1
    # a soft low bloom underneath the opening
    env = smooth_curve([(open_t - 0.1, 0.0), (open_t + 0.6, 0.18), (end_rel, 0.0)], n)
    x += pan(glass_voice(mtof(36), n, env, seed + 50, 1.0), 0.0)
    x = reverb(x, _ir("hall"), wet=0.35)
    x = x[:n]
    x = fade(x, 0.0, 0.25 if short else 0.8)
    return clean(x)


# ============================================================================ astrolabe
def ratchet_tick(variant, seed=0, gain=1.0):
    """Brass pawl over a fine gear: crisp click, a small brass body knock and a whisper of a
    tuned ping (C-pentatonic, one per round-robin variant)."""
    r = rng(7000 + variant)
    j = lambda: r.uniform(0.95, 1.05)  # noqa: E731
    n = int(0.6 * SR)
    pawl = [dict(f=2350 * j(), amp=0.5, t60=0.06), dict(f=3720 * j(), amp=0.45, t60=0.05),
            dict(f=5610 * j(), amp=0.3, t60=0.035), dict(f=7900 * j(), amp=0.15, t60=0.025)]
    body = [dict(f=880 * j(), amp=0.3, t60=0.07), dict(f=1460 * j(), amp=0.22, t60=0.06)]
    x = excite(modal_stereo(pawl, n / SR, seed + variant), 0.15, 1.2)
    x += excite(modal_stereo(body, n / SR, seed + variant + 1), 0.5)
    x += click(n, seed + variant + 2, 2500, 11000, 0.7, 0.06)
    ping_m = [84, 86, 88, 91, 93][variant % 5]
    pf = mtof(ping_m)
    ping = split_pair(pf, 0.07, 0.45, 1.1) + [dict(f=2.756 * pf, amp=0.015, t60=0.15)]
    x += excite(modal_stereo(ping, n / SR, seed + variant + 3), 0.6, 1.5)
    return x * gain


def astrolabe_tick(variant, seed=0):
    return clean(reverb(ratchet_tick(variant, seed), _ir("small"), wet=0.18))


def astrolabe_raise(seed=0, lower=False):
    """Soft brass unfolding: rings sliding (moving friction band), three small detent clicks,
    and a rising (or falling, for lower) glassy shimmer arpeggio."""
    total = 0.8 if not lower else 0.7
    n = int((total + 0.05) * SR)
    x = np.zeros((n, 2))
    r = rng(seed + (50 if lower else 0))
    # sliding brass friction: band noise whose centre glides
    nz = colored_noise(n, seed + 1, -3.0)
    fc = np.linspace(1400, 3200, n) if not lower else np.linspace(3000, 1300, n)
    fr = tv_bandpass_fast(nz, fc, 1.6)
    env = smooth_curve([(0, 0), (0.12, 1.0), (total * 0.75, 0.6), (total, 0.0)], n)
    x += widen(fr * env * 0.05, 0.4)
    # detent clicks as the rings lock
    for k, t in enumerate([0.08, 0.30, 0.55] if not lower else [0.10, 0.32, 0.52]):
        place(x, ratchet_tick(k + (2 if lower else 0), seed + 5 * k, 0.55)[: int(0.3 * SR)], t)
    # shimmer: quick soft glass pings, rising (C E G C E) or falling
    seq = [72, 76, 79, 84, 88] if not lower else [84, 79, 76, 72]
    for k, m in enumerate(seq):
        t = 0.12 + k * (0.11 if not lower else 0.12)
        env = np.zeros(n)
        a = int(t * SR)
        L = n - a
        tt = np.arange(L) / SR
        env[a:] = (1 - np.exp(-tt / 0.03)) * np.exp(-tt / 0.32)
        x += pan(glass_voice(mtof(m), n, env * 0.16, seed + 40 + k, 1.5), (-0.4 + 0.2 * k) * (1 if not lower else -1))
    x = reverb(x, _ir("hall"), wet=0.25)
    x = x[: int(total * SR + 0.45 * SR)]
    return clean(fade(x, 0.0, 0.3))


def astrolabe_turn_loop(seed=0, seconds=4):
    """Seamless 4 s: 16 ratchet ticks (4/s) cycling the 5 RR variants with tiny life, a soft
    friction bed swelling between ticks and a beating glass shimmer.  Every periodic component
    is a multiple of 1/4 Hz and the reverb is circular -> exactly periodic over the file.
    Content is kept below ~9 kHz and above ~250 Hz so 0.7x..1.5x pitching stays pleasant."""
    n = seconds * SR
    x = np.zeros((n, 2))
    r = rng(seed + 123)
    rate = 4
    for k in range(seconds * rate):
        t = k / rate + r.uniform(-0.004, 0.004)
        place_circ(x, ratchet_tick(k % 5, seed + k, undb(r.uniform(-1.2, 0.6)) * 0.8), t)
    t = np.arange(n) / SR
    # friction bed (periodic band noise), gently pumped at the tick rate
    nz = band_noise_periodic(n, seed + 5, 2600, 2600)
    pump = 0.6 + 0.4 * np.sin(TAU * rate * t - 0.5) ** 2
    x += widen(nz * pump * 0.012, 0.3)
    # shimmer: G6, C7, E7 pairs, frequencies quantised to 0.25 Hz, slow periodic AM
    q = lambda f: round(f * seconds) / seconds  # noqa: E731
    for i, m in enumerate([91, 96, 100, 103]):
        f = q(mtof(m))
        am = 0.5 - 0.5 * np.cos(TAU * t / seconds * (1 + i % 2) + i)
        tone = np.sin(TAU * f * t) + np.sin(TAU * (f + 0.5 * (i + 1)) * t + i)
        x += pan(tone * am * 0.006 / (1 + i * 0.4), -0.5 + i / 3)
    x = reverb(x, _ir("hall"), wet=0.22, circular=True)
    return circ_clean(x, hp=180, lp=10000)


def astrolabe_arc_limit(seed=0):
    """End of the arc: a felt-padded brass stop, a tiny bounce and a small low 'mm' -
    soft, a little funny, never an error."""
    n = int(1.0 * SR)
    x = np.zeros((n, 2))
    knock = [dict(f=240, amp=1.0, t60=0.16), dict(f=530, amp=0.5, t60=0.11),
             dict(f=960, amp=0.25, t60=0.07), dict(f=1750, amp=0.1, t60=0.04)]
    k1 = excite(modal_stereo(knock, 0.6, seed), 4.0, 2.0)
    place(x, k1, 0.0)
    place(x, k1, 0.085, 0.28)
    place(x, ratchet_tick(4, seed, 0.25)[: int(0.3 * SR)], 0.006)
    # little glass sigh down a major second
    env = np.zeros(n)
    a = int(0.02 * SR)
    tt = np.arange(n - a) / SR
    env[a:] = (1 - np.exp(-tt / 0.02)) * np.exp(-tt / 0.18)
    x += pan(glass_voice(mtof(74), n, env * 0.05, seed + 3), 0.1)
    x = reverb(x, _ir("small"), wet=0.2)
    return clean(x)


def astrolabe_window_found(seed=0):
    """The hour is right: a held C(add9) chord of glass voices with a soft brass-bell accent."""
    total = 5.0
    n = int(total * SR)
    x = np.zeros((n, 2))
    voicing = [(48, 0.0, 0.25), (60, -0.3, 0.35), (64, 0.3, 0.33), (67, -0.15, 0.30),
               (74, 0.25, 0.22), (79, -0.35, 0.14)]
    for i, (m, p, g) in enumerate(voicing):
        a = 0.03 * i
        env = smooth_curve([(a, 0), (a + 0.4, g), (2.6, g * 0.85), (total - 0.3, 0)], n)
        x += pan(glass_voice(mtof(m), n, env, seed + i, 2.0), p)
    for i, m in enumerate([84, 91]):
        place(x, bell_sparkle(m, seed + 60 + i, 3.0), 0.02 + 0.09 * i, 0.12)
    x = reverb(x, _ir("hall"), wet=0.3)[:n]
    return clean(fade(x, 0, 0.3))


# ============================================================================ UI
def ui_menu_move(seed=0):
    n = int(0.25 * SR)
    modes = [dict(f=1568, amp=1.0, t60=0.09), dict(f=4320, amp=0.25, t60=0.04),
             dict(f=720, amp=0.3, t60=0.05)]
    x = excite(modal_stereo(modes, n / SR, seed), 0.6, 1.5)
    x += click(n, seed + 1, 2000, 9000, 0.8, 0.015)
    return clean(reverb(x, _ir("small"), wet=0.12))


def _pluck_note(midi, seed, decay=0.8):
    f = mtof(midi)
    modes = split_pair(f, 1.0, decay, 0.4) + [dict(f=6.267 * f, amp=0.18, t60=0.2),
                                                dict(f=2 * f, amp=0.06, t60=decay * 0.4)]
    return excite(modal_stereo(modes, decay * 1.3, seed), 1.2, 1.6)


def ui_select(seed=0):
    n = int(1.3 * SR)
    x = np.zeros((n, 2))
    place(x, _pluck_note(79, seed), 0.0, 0.8)
    place(x, _pluck_note(84, seed + 1), 0.075, 1.0)
    place(x, bell_sparkle(91, seed + 2, 1.0), 0.075, 0.06)
    return clean(reverb(x, _ir("room"), wet=0.15))


def ui_back(seed=0):
    n = int(0.9 * SR)
    x = np.zeros((n, 2))
    place(x, _pluck_note(79, seed, 0.45), 0.0, 0.8)
    place(x, _pluck_note(72, seed + 1, 0.45), 0.07, 0.7)
    return clean(reverb(x, _ir("room"), wet=0.12))


def ui_page_turn(seed=0):
    total = 0.9
    n = int(total * SR)
    nz = colored_noise(n, seed, -1.5)
    fc = smooth_curve([(0, 1200), (0.18, 3800), (0.42, 2400)], n)
    sw = tv_bandpass_fast(nz, fc, 0.9)
    t = np.arange(n) / SR
    flutter = 1 + 0.35 * np.sin(TAU * 23 * t) * np.exp(-t / 0.15)
    env = smooth_curve([(0, 0), (0.06, 1.0), (0.2, 0.7), (0.42, 0.0)], n)
    x = pan(sw * env * flutter * 0.25, 0.0) + widen(sw * env * 0.05, 0.6)
    x[:, 0] *= np.linspace(1.1, 0.8, n)  # page moves right to left... slight motion
    x[:, 1] *= np.linspace(0.8, 1.1, n)
    for k, m in enumerate([88, 91, 96]):
        e = np.zeros(n)
        a = int((0.16 + 0.06 * k) * SR)
        tt = np.arange(n - a) / SR
        e[a:] = (1 - np.exp(-tt / 0.02)) * np.exp(-tt / 0.22)
        x += pan(glass_voice(mtof(m), n, e * 0.035, seed + k), -0.3 + 0.3 * k)
    return clean(reverb(x, _ir("small"), wet=0.15))


def ui_title_whisper(seed=0):
    """Airy breath for the title card: noise through two slowly moving soft formants
    (an 'hhaah' with no voice), and a far glass chord fading in."""
    total = 3.2
    n = int(total * SR)
    nz = colored_noise(n, seed, -2.0)
    f1 = smooth_curve([(0, 650), (1.6, 520), (3.2, 480)], n)
    f2 = smooth_curve([(0, 1150), (1.6, 1700), (3.2, 1900)], n)
    y = tv_bandpass_fast(nz, f1, 2.2) + 0.7 * tv_bandpass_fast(nz, f2, 2.5)
    y += 0.25 * filt(nz, "hp", 4500, 0.7)
    env = smooth_curve([(0, 0), (0.9, 1.0), (1.6, 0.8), (total - 0.05, 0)], n)
    x = widen(y * env * 0.12, 0.6)
    for i, m in enumerate([72, 79, 88]):
        e = smooth_curve([(0.4 + 0.2 * i, 0), (1.5, 0.05), (total - 0.1, 0)], n)
        x += pan(glass_voice(mtof(m), n, e, seed + i), -0.4 + 0.4 * i)
    return clean(reverb(x, _ir("hall"), wet=0.3)[:n], hp=60)


def ui_not_yet(seed=0):
    """Gentle wooden 'tock ... tock' - a shrug, not an error."""
    n = int(0.7 * SR)
    x = np.zeros((n, 2))

    def tock(f, s):
        modes = [dict(f=f, amp=1.0, t60=0.09), dict(f=f * 2.41, amp=0.35, t60=0.05),
                 dict(f=f * 4.05, amp=0.12, t60=0.03)]
        y = excite(modal_stereo(modes, 0.4, s), 1.0, 1.5)
        return y + click(len(y), s + 1, 800, 5000, 2.0, 0.02)

    place(x, tock(620, seed), 0.0, 1.0)
    place(x, tock(560, seed + 4), 0.16, 0.55)
    return clean(reverb(x, _ir("small"), wet=0.15))


def ui_checkpoint(seed=0):
    n = int(2.4 * SR)
    x = np.zeros((n, 2))
    for i, m in enumerate([72, 76, 79]):
        place(x, _pluck_note(m, seed + i, 1.1), 0.11 * i, 0.8)
    env = smooth_curve([(0.3, 0), (0.6, 0.12), (2.2, 0)], n)
    x += pan(glass_voice(mtof(84), n, env, seed + 9), 0.15)
    place(x, bell_sparkle(91, seed + 10, 1.6), 0.33, 0.05)
    return clean(reverb(x, _ir("room"), wet=0.2)[:n])


# ============================================================================ pads / loops
def aurora_pad(seed=0, seconds=30):
    """Seamless 30 s arctic sky pad.  Voices C3 G3 D4 E4 A4 B4 each a trio of detuned partials
    with gentle FM drift; airy noise bands breathing; all periods divide 30 s; circular hall."""
    n = seconds * SR
    t = np.arange(n) / SR
    r = rng(seed + 900)
    q = lambda f: round(f * seconds) / seconds  # noqa: E731
    x = np.zeros((n, 2))
    voices = [(48, 0.30), (55, 0.26), (62, 0.20), (64, 0.17), (69, 0.12), (71, 0.07)]
    for vi, (m, g) in enumerate(voices):
        f0 = mtof(m)
        for ch in range(2):
            for d in (-1, 0, 1):
                f = q(f0 + d * (0.2 + 0.1 * vi) + (0.0333 if ch else 0.0))
                fm = r.integers(1, 4) / seconds  # 1-3 cycles per loop
                beta = r.uniform(0.6, 2.0) * f0 / 1000.0 / fm / 200  # a few cents of drift
                ph = TAU * f * t + beta * np.sin(TAU * fm * t + r.uniform(0, TAU)) + r.uniform(0, TAU)
                y = np.sin(ph) + 0.22 * np.sin(2 * ph) + 0.07 * np.sin(3 * ph)
                am = 0.65 + 0.35 * np.sin(TAU * r.integers(1, 4) / seconds * t + r.uniform(0, TAU))
                x[:, ch] += g * am * y / 3
    for k, fc in enumerate([900, 2200, 3600, 5600]):
        for ch in range(2):
            nz = band_noise_periodic(n, seed + 10 * k + ch, fc, fc * 0.5)
            am = 0.5 + 0.5 * np.sin(TAU * (k % 3 + 1) / seconds * t + k + ch * 0.7)
            x[:, ch] += nz * am ** 2 * 0.018 / (1 + 0.3 * k)
    x = reverb(x, room_ir(seed=17, rt60=4.0, er_ms=(15, 90), n_er=16, damp_hz=6000,
                          tail_gain=0.6), wet=0.5, circular=True)
    return circ_clean(x, hp=50, lp=14000)


def beam_hum(seed=0, seconds=6):
    """Warm hum of a beam of light: soft C3 harmonic stack with slow beating, a glassy
    shimmer above and a breath of air.  Periodic in 6 s."""
    n = seconds * SR
    t = np.arange(n) / SR
    q = lambda f: round(f * seconds) / seconds  # noqa: E731
    r = rng(seed + 400)
    x = np.zeros((n, 2))
    f0 = mtof(48)
    for h in range(1, 13):
        for ch in range(2):
            f = q(h * f0 + (0.5 if ch else 0.0) * (h == 1) + (1 / seconds) * (h % 3) * ch)
            amp = 0.25 / h ** 1.6
            x[:, ch] += amp * np.sin(TAU * f * t + r.uniform(0, TAU))
    for i, m in enumerate([84, 88, 91, 96]):
        for ch in range(2):
            f = q(mtof(m)) + ch / seconds * (i + 1)
            am = 0.5 - 0.5 * np.cos(TAU * t * (1 + i % 2) / seconds + i * 1.3)
            x[:, ch] += 0.012 * am * np.sin(TAU * f * t + r.uniform(0, TAU))
    for ch in range(2):
        nz = band_noise_periodic(n, seed + ch, 3000, 3500)
        x[:, ch] += nz * 0.006 * (0.7 + 0.3 * np.sin(TAU * t / seconds * 2 + ch))
    x = reverb(x, _ir("hall"), wet=0.2, circular=True)
    return circ_clean(x, hp=40, lp=14000)


def wind_gust(variant, seed=0):
    """Soft gust: pink/brown noise through two moving soft formants (low Q, never whistling),
    swelling and passing across the stereo field."""
    r = rng(8000 + variant)
    total = [3.4, 4.2, 4.8, 3.8][variant]
    n = int(total * SR)
    base = colored_noise(n, seed + variant, -4.5)
    peak_t = total * r.uniform(0.38, 0.5)
    f1 = smooth_curve([(0, 320), (peak_t, 620 * r.uniform(0.9, 1.15)), (total, 360)], n)
    f2 = smooth_curve([(0, 900), (peak_t * 1.1, 1500 * r.uniform(0.9, 1.1)), (total, 1000)], n)
    y = 0.8 * tv_bandpass_fast(base, f1, 1.3) + 0.45 * tv_bandpass_fast(base, f2, 1.8)
    y += 0.35 * filt(base, "lp", 250, 0.7)  # body
    tt = np.arange(n) / SR
    flutter = 1 + 0.12 * np.sin(TAU * 0.9 * tt + variant) + 0.06 * np.sin(TAU * 2.3 * tt)
    env = smooth_curve([(0, 0), (peak_t, 1.0), (total * 0.8, 0.35), (total, 0)], n) ** 1.3
    y = y * env * flutter
    pos = smooth_curve([(0, -0.55 * (1 if variant % 2 else -1)), (total, 0.55 * (1 if variant % 2 else -1))], n)
    a = (pos + 1) * np.pi / 4
    yd = widen(y, 0.6, variant)
    x = np.stack([yd[:, 0] * np.cos(a) * 1.41, yd[:, 1] * np.sin(a) * 1.41], axis=1)
    x = reverb(x, _ir("valley"), wet=0.15)[: n + SR // 2]
    return clean(fade(x, 0.02, 0.4), hp=40)
