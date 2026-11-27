"""bells.py - the tower's six bells for the theme (docs/audio/THEME.md). New partial tables; 48 kHz.

The pitch material is the Uşşak / Hüseyni family on dügah (A), measured in Holdrian komas (1/53 octave,
22.64 cents), the unit of Turkish (Arel-Ezgi-Uzdilek) theory. Each bell's strike note is its PRIME (= nominal / 2).
Every partial is given in cents above the prime, so a bell founder (or the synthesiser) can tune it.

The koma-flat second (segâh) "where the partials allow": each bell's TIERCE is tuned so that it lands on a note of
the scale (a bell founder can move a tierce by tens of cents). Where no minor-ish third lands on the scale (the çargah
bell), the tierce stays a plain minor third and THEME.md records the clash.

Imports from the project's synthesiser what is sample-rate independent (`split_pair`, and the old CHURCH_SPEC as the
reference for amplitudes and decay factors); instruments.py itself is not edited. Synthesis here is self-contained at
48 kHz because dsp.SR is fixed at 44.1 kHz.
"""
from __future__ import annotations

import os
import sys

import numpy as np

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from dsp import split_pair  # noqa: E402  (pure maths; sample-rate independent)
from instruments import CHURCH_SPEC  # noqa: E402,F401  (reference: the old town bell's amplitudes/decays)

SR = 48000
KOMA = 1200.0 / 53.0          # 22.642 cents
A4 = 440.0
A3 = 220.0                    # dügah: the karar (tonic) of the chime, as a bell's strike note

# id, makam name, komas above dügah (A3), tierce in komas above the prime, role
BELLS = [
    ("yegah",   "Yegâh (D)",          -31, 13, "hour bell: strikes the hours; tierce on acem (F)"),
    ("dugah",   "Dügâh (A)",            0, 13, "karar of the chime; tierce on çargah (C)"),
    ("segah",   "Segâh (B koma-flat)",  8, 14, "the koma-flat second; tierce tuned +317 c to land on neva (D); its quint lands on eviç"),
    ("cargah",  "Çargâh (C)",          13, 13, "tierce a plain minor third (26 komas from A: off the scale - see THEME.md)"),
    ("neva",    "Nevâ (D)",            22, 13, "the güçlü of Uşşak; tierce on acem (F)"),
    ("huseyni", "Hüseynî (E)",         31, 13, "the güçlü of Hüseyni; tierce on gerdaniye (G)"),
]
BELL_INDEX = {b[0]: i for i, b in enumerate(BELLS)}


def komas_to_hz(k: float) -> float:
    return A3 * 2.0 ** (k * KOMA / 1200.0)


def cents_vs_et(hz: float) -> float:
    """Cents of a frequency against the nearest 12-TET note (A4 = 440)."""
    m = 69 + 12 * np.log2(hz / A4)
    return float((m - round(m)) * 100.0)


def partial_table(bell: str):
    """[(name, cents above prime, amp, t60 factor, beat Hz)] for one bell. Amplitudes/decays follow a mid-size
    minor-third bell (CHURCH_SPEC shape: the nominal strongest, the hum longest)."""
    _, _, _, tierce_k, _ = BELLS[BELL_INDEX[bell]]
    return [
        ("hum",          -1200.0,            0.45, 1.60, 0.20),
        ("prime",            0.0,            0.62, 1.00, 0.35),
        ("tierce",  tierce_k * KOMA,         0.42, 0.78, 0.90),
        ("quint",       31 * KOMA,           0.20, 0.62, 1.20),
        ("nominal",       1200.0,            1.00, 0.58, 0.60),
        ("deciem",        1200.0 + 386.3,    0.26, 0.42, 1.50),
        ("undeciem",      1200.0 + 551.3,    0.12, 0.38, 1.80),
        ("superquint",    1200.0 + 31 * KOMA, 0.20, 0.32, 2.20),
        ("octave_nominal", 2400.0,           0.13, 0.22, 2.60),
    ]


def bell_prime_hz(bell: str) -> float:
    return komas_to_hz(BELLS[BELL_INDEX[bell]][2])


def bell_partials_hz(bell: str):
    f = bell_prime_hz(bell)
    return [(n, f * 2.0 ** (c / 1200.0)) for n, c, *_ in partial_table(bell)]


def _modal(modes, dur, seed):
    n = int(dur * SR)
    t = np.arange(n) / SR
    out = np.zeros(n)
    for m in modes:
        if m["f"] >= SR * 0.45:
            continue
        tau = m["t60"] / 6.9078
        env = np.exp(-t / tau)
        if m.get("rise"):
            env = env * (1.0 - np.exp(-t / m["rise"]))
        out += m["amp"] * env * np.sin(2 * np.pi * m["f"] * t)
    nf = min(int(0.08 * n), SR)
    out[-nf:] *= 0.5 + 0.5 * np.cos(np.linspace(0, np.pi, nf))
    return out


def strike(bell: str, force: float = 1.0, seed: int = 0, dur: float | None = None, stereo: bool = False):
    """One hammer stroke on a bell. force 0.6..1.2: harder strokes put more energy in the upper partials.
    The strong member of every split pair sits exactly on the table's frequency (balance 0.75), so the pitch
    stays on the score while the partial beats slowly."""
    f = bell_prime_hz(bell)
    T = 7.0 * (196.0 / f) ** 0.6          # prime t60, as instruments.tower_bell
    r = np.random.default_rng(seed)
    dur = dur or T * 1.8
    chans = []
    for ch in range(2 if stereo else 1):
        modes = []
        for k, (name, c, amp, tf, beat) in enumerate(partial_table(bell)):
            a = amp * (1.0 + 0.5 * (force - 1.0) * min(k, 6) / 6) * 10 ** (r.uniform(-1.5, 1.5) / 20 if stereo else 0)
            for m in split_pair(f * 2.0 ** (c / 1200.0), a, T * tf, beat, 0.75):
                if name == "hum":
                    m["rise"] = 0.05
                modes.append(m)
        x = _modal(modes, dur, seed + ch)
        # the clock hammer: an iron hammer on bronze, ~0.8 ms contact
        nc = max(2, int(0.0008 * SR))
        pulse = np.sin(np.linspace(0, np.pi, nc)) ** 1.4
        x = np.convolve(x, pulse / pulse.sum())[: len(x)]
        clk = r.standard_normal(int(0.004 * SR)) * np.exp(-np.linspace(0, 7, int(0.004 * SR))) * 0.012 * force
        x[: len(clk)] += clk
        chans.append(x * force)
    out = np.stack(chans, 1) if stereo else chans[0]
    return out


def iron_strike(cents_from_a4: float, force: float = 1.0, seed: int = 0, dur: float = 1.6):
    """A struck cast-iron fixture (a bracket arm): an inharmonic bar (free-free beam ratios), short, the
    fundamental strongest so the written note is what is heard. Used to render the iron phrase (A7.8)."""
    f = A4 * 2.0 ** (cents_from_a4 / 1200.0)
    r = np.random.default_rng(seed)
    modes = []
    for ratio, amp, t60 in ((1.0, 1.0, 1.1), (2.756, 0.32, 0.45), (5.404, 0.12, 0.22), (8.933, 0.05, 0.12)):
        modes += split_pair(f * ratio, amp * force, t60, 0.8 * ratio, 0.8)
    x = _modal(modes, dur, seed)
    nc = max(2, int(0.0005 * SR))
    pulse = np.sin(np.linspace(0, np.pi, nc)) ** 1.5
    x = np.convolve(x, pulse / pulse.sum())[: len(x)]
    clk = r.standard_normal(int(0.003 * SR)) * np.exp(-np.linspace(0, 6, int(0.003 * SR))) * 0.05 * force
    x[: len(clk)] += clk
    return x
