#!/usr/bin/env python3
"""chime.py - the tower's chime, the game's theme (docs/audio/THEME.md).

    /opt/sunturn/venv/bin/python pipeline/audio/theme/chime.py            # notation + checks + renders + pictures
    /opt/sunturn/venv/bin/python pipeline/audio/theme/chime.py --notation # notation and checks only (no audio)

Writes: pipeline/audio/theme/chime.musicxml, chime.mid, iron_phrase.musicxml, theme.json (the pitch set in komas and
cents), out/*.wav (48 kHz / 24-bit masters) and out/*.ogg (long bells), previews/audio/theme/*.png.
The score is the source of truth: every render is made from SCORE below, and phrase_verify.py checks the renders
against the MusicXML written here.
"""
from __future__ import annotations

import json
import math
import os
import subprocess
import sys

import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.abspath(os.path.join(HERE, "..", "..", ".."))
sys.path.insert(0, os.path.join(REPO, "pipeline", "audio", "synth"))
sys.path.insert(0, os.path.join(REPO, "pipeline", "audio"))
import bells as B  # noqa: E402

OUT = os.path.join(HERE, "out")
PREV = os.path.join(REPO, "previews", "audio", "theme")

# ------------------------------------------------------------------------------------------------ the score
# Degrees of the Hüseyni pentachord on dügah: 1 dügah A, 2 segâh B(koma-flat), 3 çargâh C, 4 nevâ D, 5 hüseynî E.
DEG = {1: "dugah", 2: "segah", 3: "cargah", 4: "neva", 5: "huseyni"}
PHRASES = {          # four quarter phrases, four strokes each
    "A": [3, 2, 4, 1],   # çargâh segâh nevâ dügâh       - the first quarter: settles on the karar at once
    "B": [2, 5, 4, 3],   # segâh hüseynî nevâ çargâh      - leaps to the upper güçlü, walks down to çargâh
    "C": [4, 3, 5, 2],   # nevâ çargâh hüseynî segâh      - the widest gesture, ends on the koma-flat second
    "D": [3, 4, 2, 1],   # çargâh nevâ segâh dügâh        - the Uşşak close: nevâ -> segâh -> dügâh
}
QUARTERS = {"q1": ["A"], "q2": ["A", "B"], "q3": ["A", "B", "C"], "q4": ["A", "B", "C", "D"]}
IRON_ORDER = ["C", "D", "A", "B"]   # the evening's iron phrase: the hour's second half first, then the first half
TEMPO_BPM = 66.0
BEAT = 60.0 / TEMPO_BPM
HOUR_STROKES = 7                    # F strikes seven (SAATLI.md, day 40: "the chime of seven"); renders use the same count


def note_komas(bell: str) -> int:
    return B.BELLS[B.BELL_INDEX[bell]][2]


def cents_from_a4(bell: str) -> float:
    return 1200 * math.log2(B.bell_prime_hz(bell) / B.A4)


def hour_sequence():
    return [DEG[d] for p in QUARTERS["q4"] for d in PHRASES[p]]


def iron_sequence():
    return [DEG[d] for p in IRON_ORDER for d in PHRASES[p]]


IRON_RECYCLE_FROM = 8               # 0-based: after link 16 the phrase continues with notes 9-16 (A B), repeated


def iron_link_note(n: int) -> str:
    """The note of the n-th link struck in an EVENING (1-based; the count runs across breaths, A7.8 "each link
    plays the next note", and resets only at the next dusk change). Links 1-16 play C D A B; from link 17 on, the
    second half (A B, notes 9-16) repeats, so B is never followed by C D and the hour chime A B C D can never be
    heard in order before F, however long a breath (ACTION 7.4-7.5 set no cap) and however breaths are split.
    A restart at link 1 on every new breath is NOT allowed: a 16-link breath followed by a new one would play
    A B | C D (the check below proves that rule fails)."""
    seq = iron_sequence()
    i = n - 1
    if i < len(seq):
        return seq[i]
    return seq[IRON_RECYCLE_FROM + (i - len(seq)) % (len(seq) - IRON_RECYCLE_FROM)]


def iron_evening(breath_lengths, restart_each_breath=False):
    """The notes an evening of breaths plays (the rule above); restart_each_breath=True is the refused rule."""
    out, n = [], 0
    for L in breath_lengths:
        if restart_each_breath:
            n = 0
        for _ in range(L):
            n += 1
            out.append(iron_link_note(n))
    return out


def intervals_k(seq):
    return [note_komas(b) - note_komas(a) for a, b in zip(seq, seq[1:])]


# ------------------------------------------------------------------------------------------------ checks
WESTMINSTER = [[68, 66, 64, 59], [64, 68, 66, 59], [64, 66, 68, 64], [68, 64, 66, 59], [59, 66, 68, 64]]


def checks():
    out = {}
    hs = hour_sequence()
    ik = intervals_k(hs)
    semis = [round(k * B.KOMA / 100.0) for k in ik]
    west = {tuple(b - a for a, b in zip(c, c[1:])) for c in WESTMINSTER}
    triples = [tuple(semis[i:i + 3]) for i in range(len(semis) - 2)]
    # also every 4-note window inside each phrase and across phrase joins, and both directions (retrograde)
    hits = [t for t in triples if t in west or tuple(-x for x in reversed(t)) in west]
    out["westminster_triples_found"] = [list(t) for t in hits]
    # Whittington / descending-scale chimes: 4+ notes stepwise in one direction (steps = 1-2 semitones)
    run, worst = 1, 1
    for a, b in zip(semis, semis[1:]):
        same = (a < 0 and b < 0 and abs(a) <= 2 and abs(b) <= 2) or (a > 0 and b > 0 and a <= 2 and b <= 2)
        run = run + 1 if same else 1
        worst = max(worst, run)
    out["longest_stepwise_run_intervals"] = worst
    # the iron phrase walks: no three rising intervals in a row (never climbs as a scale), no leap > 23 komas
    iron = iron_sequence()
    ii = intervals_k(iron)
    rises = max((len(s) for s in "".join("u" if k > 0 else "d" for k in ii).split("d")), default=0)
    out["iron_longest_rising_run"] = rises
    out["iron_largest_leap_komas"] = max(abs(k) for k in ii)
    # M2 by construction: the longest run of the iron phrase's consecutive intervals inside the hour chime
    best = 0
    for i in range(len(ii)):
        for j in range(len(ik)):
            L = 0
            while i + L < len(ii) and j + L < len(ik) and ii[i + L] == ik[j + L]:
                L += 1
            best = max(best, L)
    out["iron_in_hour_chime_longest_interval_run"] = best
    out["hour_semitone_intervals"] = semis
    # S-2 / A7.8: the theme is never heard whole before F. Play the iron as the action layer will, for a very long
    # breath, and also every possible join of two breaths (breath 1 of any length, then a restart at link 1):
    # no run of 15 consecutive iron intervals may equal the hour chime's 15 (transposition-invariant).
    play = [iron_link_note(n) for n in range(1, 513)]
    pk = intervals_k(play)
    hour_runs_in_play = [i for i in range(len(pk) - len(ik) + 1) if pk[i:i + len(ik)] == ik]
    def has_hour(notes):
        k = intervals_k(notes)
        return any(k[i:i + len(ik)] == ik for i in range(len(k) - len(ik) + 1))
    splits = [(a, b) for a in range(1, 41) for b in range(1, 41)] + \
             [(a, b, c) for a in range(1, 26) for b in range(1, 26) for c in range(1, 26)]
    joins = sum(1 for sp in splits if has_hour(iron_evening(sp)))
    joins_if_restart = sum(1 for sp in splits if has_hour(iron_evening(sp, restart_each_breath=True)))
    out["iron_breath_splits_tested"] = len(splits)
    out["iron_breath_splits_hour_chime_found_if_restart_each_breath_refused_rule"] = joins_if_restart
    longest_play = 0
    for i in range(len(pk)):
        for j in range(len(ik)):
            L = 0
            while i + L < len(pk) and j + L < len(ik) and pk[i + L] == ik[j + L]:
                L += 1
            longest_play = max(longest_play, L)
    out["iron_play_512_links_hour_chime_found"] = len(hour_runs_in_play)
    out["iron_breath_joins_hour_chime_found"] = joins
    out["iron_play_longest_run_of_hour_intervals"] = longest_play
    out["pass"] = ((not hits) and worst < 3 and rises < 3 and best >= 6 and not hour_runs_in_play and joins == 0
                   and longest_play < len(ik))
    return out


# ------------------------------------------------------------------------------------------------ notation
STEP = {"dugah": ("A", 3), "segah": ("B", 3), "cargah": ("C", 4), "neva": ("D", 4), "huseyni": ("E", 4), "yegah": ("D", 3)}
ET_MIDI = {"dugah": 57, "segah": 59, "cargah": 60, "neva": 62, "huseyni": 64, "yegah": 50}


def alter_of(bell):
    """MusicXML <alter> in semitones: the deviation from the written natural note (segâh: B lowered by ~19 c)."""
    c = cents_from_a4(bell) - (ET_MIDI[bell] - 69) * 100
    return round(c / 100.0, 3)


def events(parts, hour=True, transpose_octaves=0):
    """[(time s, bell, duration beats, force)] for a list of phrase names, then the hour."""
    ev, t = [], 0.0
    for pi, p in enumerate(parts):
        for k, d in enumerate(PHRASES[p]):
            last = k == 3
            ev.append((t + k * BEAT, DEG[d], 3.0 if last else 1.0, 1.0 if not last else 1.05))
        t += 6 * BEAT
    if hour:
        t += 6 * BEAT
        for h in range(HOUR_STROKES):
            ev.append((t + h * 3 * BEAT, "yegah", 3.0, 1.1))
    return ev


def write_musicxml(path, title, parts, hour=True, transpose_octaves=0, instrument="Kule çanları / tower bells"):
    divisions = 2
    measures = []
    for p in parts:
        notes = []
        for k, d in enumerate(PHRASES[p]):
            b = DEG[d]
            dur = 6 if k == 3 else 2  # dotted half for the phrase's last stroke
            notes.append((b, dur, "half" if k == 3 else "quarter", k == 3))
        measures.append((p, notes))
    xml = ['<?xml version="1.0" encoding="UTF-8"?>',
           '<!DOCTYPE score-partwise PUBLIC "-//Recordare//DTD MusicXML 3.1 Partwise//EN" "http://www.musicxml.org/dtds/partwise.dtd">',
           '<score-partwise version="3.1">',
           f'  <work><work-title>{title}</work-title></work>',
           '  <identification><creator type="composer">GÜNDÖNDÜ audio direction (draft for a Turkish musician\'s reading)</creator>'
           '<encoding><software>pipeline/audio/theme/chime.py</software></encoding></identification>',
           f'  <part-list><score-part id="P1"><part-name>{instrument}</part-name></score-part></part-list>',
           '  <part id="P1">']
    mno = 0

    def pitch_xml(b):
        step, octv = STEP[b]
        octv += transpose_octaves
        al = alter_of(b)
        s = f'<pitch><step>{step}</step>' + (f'<alter>{al}</alter>' if abs(al) > 0.001 else '') + f'<octave>{octv}</octave></pitch>'
        return s

    def acc_xml(b):
        if b == "segah":
            return '<accidental>slash-flat</accidental>'
        return ''

    for i, (p, notes) in enumerate(measures):
        mno += 1
        head = ''
        if mno == 1:
            head = ('<attributes><divisions>2</divisions><key><fifths>0</fifths></key><time><beats>6</beats><beat-type>4</beat-type></time>'
                    + ('<clef><sign>G</sign><line>2</line><clef-octave-change>-1</clef-octave-change></clef>' if transpose_octaves == 0 else
                       '<clef><sign>G</sign><line>2</line></clef>')
                    + '</attributes>'
                    f'<direction placement="above"><direction-type><metronome><beat-unit>quarter</beat-unit><per-minute>{int(TEMPO_BPM)}</per-minute></metronome></direction-type><sound tempo="{TEMPO_BPM}"/></direction>')
        body = [f'    <measure number="{mno}">{head}',
                f'      <direction placement="above"><direction-type><words>{"Çeyrek" if not hour else "Saat başı"} — {p}</words></direction-type></direction>']
        for b, dur, typ, dotted in notes:
            cents = round(cents_from_a4(b) - (ET_MIDI[b] - 69) * 100, 1)
            body.append(f'      <note>{pitch_xml(b)}<duration>{dur}</duration><type>{typ}</type>' + ('<dot/>' if dotted else '')
                        + acc_xml(b) + f'<lyric><text>{B.BELLS[B.BELL_INDEX[b]][1].split(" (")[0]} {cents:+.1f}c</text></lyric></note>')
        body.append('    </measure>')
        xml += body
    if hour:
        mno += 1
        xml.append(f'    <measure number="{mno}"><note><rest measure="yes"/><duration>12</duration></note></measure>')
        for h in range(0, HOUR_STROKES, 2):
            mno += 1
            xml.append(f'    <measure number="{mno}">' + ('<direction placement="above"><direction-type><words>Saat (yegâh çanı)</words></direction-type></direction>' if h == 0 else ''))
            n_here = min(2, HOUR_STROKES - h)   # an odd hour: the last bar holds one stroke and a rest
            for _ in range(n_here):
                cents = round(cents_from_a4("yegah") - (ET_MIDI["yegah"] - 69) * 100, 1)
                xml.append(f'      <note>{pitch_xml("yegah")}<duration>6</duration><type>half</type><dot/><lyric><text>Yegâh {cents:+.1f}c</text></lyric></note>')
            if n_here == 1:
                xml.append('      <note><rest/><duration>6</duration><type>half</type><dot/></note>')
            xml.append('    </measure>')
    xml[-1] = xml[-1].replace('</measure>', '<barline location="right"><bar-style>light-heavy</bar-style></barline></measure>')
    xml += ['  </part>', '</score-partwise>']
    open(path, "w", encoding="utf-8").write("\n".join(xml) + "\n")


def write_midi(path, ev):
    """Type-0 MIDI, one channel per bell, pitch bend (range ±2 semitones) carrying the koma tuning."""
    tpq = 480
    per_sec = tpq * TEMPO_BPM / 60.0
    def vlq(n):
        b = [n & 0x7F]
        n >>= 7
        while n:
            b.insert(0, (n & 0x7F) | 0x80)
            n >>= 7
        return bytes(b)
    msgs = []
    bells_used = sorted({b for _, b, _, _ in ev}, key=lambda x: B.BELL_INDEX[x])
    ch_of = {b: i for i, b in enumerate(bells_used)}
    us = int(60e6 / TEMPO_BPM)
    msgs.append((0, b"\xff\x51\x03" + us.to_bytes(3, "big")))
    for b, ch in ch_of.items():
        msgs.append((0, bytes([0xC0 | ch, 14])))  # GM tubular bells
        msgs.append((0, bytes([0xB0 | ch, 101, 0, ]) ))
        msgs.append((0, bytes([0xB0 | ch, 100, 0])))
        msgs.append((0, bytes([0xB0 | ch, 6, 2])))   # bend range 2 semitones
        cents = cents_from_a4(b) - (ET_MIDI[b] - 69) * 100
        bend = int(round(8192 + cents / 200.0 * 8192))
        msgs.append((0, bytes([0xE0 | ch, bend & 0x7F, (bend >> 7) & 0x7F])))
    for t, b, durb, force in ev:
        tick = int(round(t * per_sec))
        ch = ch_of[b]
        vel = int(min(127, 90 * force))
        msgs.append((tick, bytes([0x90 | ch, ET_MIDI[b], vel])))
        msgs.append((tick + int(durb * tpq), bytes([0x80 | ch, ET_MIDI[b], 0])))
    msgs.sort(key=lambda m: m[0])
    track, last = b"", 0
    for tick, data in msgs:
        track += vlq(tick - last) + data
        last = tick
    track += vlq(0) + b"\xff\x2f\x00"
    with open(path, "wb") as fh:
        fh.write(b"MThd" + (6).to_bytes(4, "big") + (0).to_bytes(2, "big") + (1).to_bytes(2, "big") + tpq.to_bytes(2, "big"))
        fh.write(b"MTrk" + len(track).to_bytes(4, "big") + track)


# ------------------------------------------------------------------------------------------------ renders
def tower_space(x, seed=7, rt60=2.1, wet_db=-6.0, distance_lp=6500.0):
    """The belfry heard from the square: open louvres, stone houses around a square, a far valley tail."""
    from scipy.signal import fftconvolve, butter, sosfilt
    r = np.random.default_rng(seed)
    n = int(rt60 * 1.3 * B.SR)
    t = np.arange(n) / B.SR
    irs = []
    for c in range(2):
        ir = r.standard_normal(n) * np.exp(-6.9 * t / rt60)
        ir[: int(0.025 * B.SR)] = 0
        for d, g in ((0.031, 0.5), (0.047, 0.35), (0.083, 0.3), (0.121, 0.22), (0.19, 0.15)):  # house fronts
            ir[int((d + 0.002 * c) * B.SR)] += g * (1 if r.random() > 0.5 else -1) * 30
        sos = butter(1, 3500 / (B.SR / 2), output="sos")
        irs.append(sosfilt(sos, ir))
    irs = [i / np.sqrt((i ** 2).sum()) for i in irs]
    if x.ndim == 1:
        x = np.stack([x, x], 1)
    wet = np.stack([fftconvolve(x[:, c], irs[c]) for c in range(2)], 1)
    dry = np.pad(x, ((0, n), (0, 0)))
    wet = np.pad(wet, ((0, max(0, len(dry) - len(wet))), (0, 0)))[: len(dry)]
    sos = butter(2, distance_lp / (B.SR / 2), output="sos")
    return sosfilt(sos, dry * 0.8 + wet * 10 ** (wet_db / 20) * 3.0, axis=0)


def pan_bell(bell):
    # the six bells hang apart in the belfry: a small spread, the hour bell in the middle
    return {"yegah": 0.0, "dugah": -0.25, "segah": 0.2, "cargah": -0.1, "neva": 0.3, "huseyni": -0.35}[bell]


def render_sequence(ev, seed=1, tail=15.0, stereo=True):
    end = ev[-1][0] + tail
    out = np.zeros((int(end * B.SR), 2))
    r = np.random.default_rng(seed)
    for i, (t, b, durb, force) in enumerate(ev):
        f = force * r.uniform(0.94, 1.0)
        x = B.strike(b, f, seed=seed * 1000 + i)
        p = pan_bell(b)
        a = (p + 1) * math.pi / 4
        st = np.stack([x * math.cos(a), x * math.sin(a)], 1)
        k = int(t * B.SR)
        e = min(len(out), k + len(st))
        out[k:e] += st[: e - k]
    return out


def write_audio(name, x, ogg=False, keep_wav=True):
    import soundfile as sf
    os.makedirs(OUT, exist_ok=True)
    x = x / max(np.abs(x).max(), 1e-9) * 10 ** (-3 / 20)   # -3 dBFS sample peak (source-file convention)
    nf = int(0.25 * B.SR)
    x[-nf:] *= np.linspace(1, 0, nf)[:, None] if x.ndim == 2 else np.linspace(1, 0, nf)
    wav = os.path.join(OUT, name + ".wav")
    sf.write(wav, x, B.SR, subtype="PCM_24")
    if ogg:
        subprocess.run(["nice", "-n", "10", "ffmpeg", "-y", "-hide_banner", "-loglevel", "error", "-i", wav,
                        "-c:a", "libvorbis", "-q:a", "6", os.path.join(OUT, name + ".ogg")], check=True)
        if not keep_wav:  # stereo renders are reproducible from the score: keep the OGG only (repository size)
            os.remove(wav)
            return os.path.join(OUT, name + ".ogg")
    return wav


def render_all():
    import soundfile as sf
    # 1. each bell, dry, mono (a point source), one full-force stroke
    for b, *_ in B.BELLS:
        write_audio(f"bell_kul_{b}_01_dry", B.strike(b, 1.0, seed=11), ogg=True)
    # 2. the chime by quarters (dry and in the tower), the whole hour
    for q, parts in QUARTERS.items():
        ev = events(parts, hour=(q == "q4"))
        x = render_sequence(ev, seed=3)
        write_audio(f"chime_{q}_dry", x, ogg=True, keep_wav=False)
        write_audio(f"chime_{q}_tower", tower_space(x), ogg=True, keep_wav=False)
    # 3. F: the wound clock - the escapement starts (keep: tun_clock_tick_loop), then the whole chime and the hour
    ev = events(QUARTERS["q4"], hour=True)
    ev = [(t + 6.0, b, d, f) for t, b, d, f in ev]
    ev[0] = (ev[0][0], ev[0][1], ev[0][2], 1.2)  # the first stroke after fifty days: the heaviest
    x = render_sequence(ev, seed=5)
    tick_path = os.path.join(REPO, "Sunturn", "SourceAssets", "audio", "tuned", "tun_clock_tick_loop.wav")
    tk, sr = sf.read(tick_path, always_2d=True)
    from scipy.signal import resample_poly
    tk = resample_poly(tk, 160, 147, axis=0)
    reps = int(np.ceil(len(x) / len(tk)))
    tick = np.tile(tk, (reps, 1))[: len(x)] * 0.18
    tick *= np.clip(np.arange(len(x)) / (0.6 * B.SR), 0, 1)[:, None]
    tw = tower_space(x)
    write_audio("chime_f_kurulus_tower", tw + np.pad(tick, ((0, len(tw) - len(tick)), (0, 0))) * 0.5, ogg=True, keep_wav=False)
    # 4. the iron phrase as she plays it on the street's iron (two octaves up), uneven link timing
    r = np.random.default_rng(9)
    seq = iron_sequence()
    t, ev_i = 0.4, []
    for i, b in enumerate(seq):
        ev_i.append((t, b))
        t += r.uniform(0.38, 0.62)
    xi = np.zeros(int((t + 2.0) * B.SR))
    for i, (tt, b) in enumerate(ev_i):
        s = B.iron_strike(cents_from_a4(b) + 2400, 1.0, seed=100 + i)
        k = int(tt * B.SR)
        xi[k:k + len(s)] += s[: len(xi) - k]
    write_audio("iron_phrase_street", xi)
    render_iron_steady()
    return ev_i


def render_iron_steady(bpm=100.0, times=2, gap_beats=4):
    """The memorability test (THEME.md 4b): the iron phrase twice at a steady tempo, the same cast-iron strike."""
    beat = 60.0 / bpm
    seq = iron_sequence()
    times_s = [0.4 + rep * (len(seq) + gap_beats) * beat + i * beat for rep in range(times) for i in range(len(seq))]
    bells = seq * times
    xi = np.zeros(int((times_s[-1] + 2.5) * B.SR))
    for i, (tt, b) in enumerate(zip(times_s, bells)):
        s = B.iron_strike(cents_from_a4(b) + 2400, 1.0, seed=100 + i % len(seq))
        k = int(tt * B.SR)
        xi[k:k + len(s)] += s[: len(xi) - k]
    return write_audio("iron_phrase_steady_x2", xi)


# ------------------------------------------------------------------------------------------------ pictures
def colormap(v):
    stops = np.array([[0, 0, 4], [40, 11, 84], [101, 21, 110], [159, 42, 99], [212, 72, 66], [245, 125, 21], [250, 193, 39], [252, 255, 164]]) / 255.0
    v = np.clip(v, 0, 1) * (len(stops) - 1)
    i = np.floor(v).astype(int).clip(0, len(stops) - 2)
    f = (v - i)[..., None]
    return ((stops[i] * (1 - f) + stops[i + 1] * f) * 255).astype(np.uint8)


def spectrogram_png(wav, png, title, fmin=60, fmax=4000, marks=None):
    import soundfile as sf
    from PIL import Image, ImageDraw
    from PIL import ImageFont

    def _font(size):
        try:
            return ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf', size)
        except OSError:
            return ImageFont.load_default()
    from scipy.signal import stft
    x, sr = sf.read(wav, always_2d=True)
    m = x.mean(1)
    f, t, Z = stft(m, sr, nperseg=8192, noverlap=8192 - 512)
    S = 20 * np.log10(np.abs(Z) + 1e-9)
    S -= S.max()
    W, H = 1600, 640
    L, Bm, T = 70, 40, 40
    fr = np.geomspace(fmin, fmax, H - T - Bm)
    rows = np.array([np.interp(fr, f, S[:, j]) for j in range(S.shape[1])]).T[::-1]
    cols = np.linspace(0, S.shape[1] - 1, W - L - 10).astype(int)
    img = colormap((rows[:, cols] + 80) / 80)
    im = Image.new("RGB", (W, H), (12, 12, 16))
    im.paste(Image.fromarray(img), (L, T))
    d = ImageDraw.Draw(im)
    d.font = _font(15)
    d.text((L, 10), title, fill=(230, 230, 235))
    for fv in (73.4, 110, 146.8, 220, 293.7, 440, 587, 880, 1760, 3520):
        if fmin <= fv <= fmax:
            y = T + (H - T - Bm) - int((math.log(fv / fmin) / math.log(fmax / fmin)) * (H - T - Bm))
            d.line([(L - 6, y), (L, y)], fill=(200, 200, 200))
            d.text((4, y - 6), f"{fv:.0f} Hz", fill=(190, 190, 190))
    dur = len(m) / sr
    for s in range(0, int(dur) + 1, 5):
        xp = L + int((W - L - 10) * s / dur)
        d.line([(xp, H - Bm), (xp, H - Bm + 6)], fill=(200, 200, 200))
        d.text((xp - 6, H - Bm + 8), f"{s}s", fill=(190, 190, 190))
    for (tm, label) in (marks or []):
        xp = L + int((W - L - 10) * tm / dur)
        d.text((xp, T + 4), label, fill=(255, 255, 255))
    im.save(png)


def score_png(png):
    """A readable picture of the score for the owner (the MusicXML is the real score)."""
    from PIL import Image, ImageDraw
    from PIL import ImageFont

    def _font(size):
        try:
            return ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf', size)
        except OSError:
            return ImageFont.load_default()
    W, H = 1800, 760
    im = Image.new("RGB", (W, H), (250, 248, 242))
    d = ImageDraw.Draw(im)
    d.font = _font(15)
    ink = (25, 25, 30)
    d.text((40, 20), "Kulenin çan ezgisi (tema) — dört çeyrek, altı çan; Uşşak/Hüseyni, dügâh (La) kararlı. "
                     "Ses perdeleri koma (1/53 oktav) ve sent olarak.", fill=ink)
    d.text((40, 40), "The tower's chime (the theme): four quarter phrases on six bells. Written pitch = strike note (prime). "
                     "Treble clef sounding an octave lower.", fill=(90, 90, 95))
    # diatonic staff positions (treble clef, written an octave higher than sounding)
    pos = {"yegah": -1, "dugah": 3, "segah": 4, "cargah": 5, "neva": 6, "huseyni": 7}  # steps above E4 line (written)
    def staff(y0):
        for i in range(5):
            d.line([(60, y0 + i * 14), (W - 40, y0 + i * 14)], fill=ink, width=1)
        d.text((64, y0 + 14), "G\n8", fill=ink)
    rows = [("A", "B"), ("C", "D")]
    y = 120
    for row in rows:
        staff(y)
        x = 120
        for p in row:
            d.text((x, y - 40), f"Çeyrek {p}  ({'1.' if p == 'A' else ''}{'2.' if p == 'B' else ''}{'3.' if p == 'C' else ''}{'4.' if p == 'D' else ''} çeyrek ezgisi)", fill=(120, 60, 30))
            for k, dg in enumerate(PHRASES[p]):
                b = DEG[dg]
                st = pos[b]
                yy = y + 56 - st * 7
                if st < 0:
                    d.line([(x - 10, y + 70), (x + 22, y + 70)], fill=ink)
                filled = k != 3
                d.ellipse([x, yy - 6, x + 15, yy + 6], fill=ink if filled else None, outline=ink, width=2)
                d.line([(x + 15, yy), (x + 15, yy - 42)], fill=ink, width=2)
                if k == 3:
                    d.ellipse([x + 20, yy - 2, x + 24, yy + 2], fill=ink)
                if b == "segah":
                    d.text((x - 16, yy - 9), "b/", fill=(160, 20, 20))
                cents = cents_from_a4(b) - (ET_MIDI[b] - 69) * 100
                nm = B.BELLS[B.BELL_INDEX[b]][1].split(" (")[0]
                d.text((x - 8, y + 92), nm, fill=ink)
                d.text((x - 8, y + 106), f"{note_komas(b):+d} k", fill=(90, 90, 95))
                d.text((x - 8, y + 120), f"{cents:+.1f}c", fill=(90, 90, 95))
                x += 95 if k < 3 else 150
            d.line([(x - 40, y), (x - 40, y + 56)], fill=ink)
            x += 40
        y += 230
    seq = iron_sequence()
    d.text((40, y - 20), "Demir ezgisi (akşam, oyuncunun vuruşları): saatin ikinci yarısı önce (C D), sonra ilk yarısı (A B):  "
           + "  ".join(B.BELLS[B.BELL_INDEX[b]][1].split(" (")[0] for b in seq), fill=ink)
    d.text((40, y + 4), "Iron phrase (the evening, her links): the hour's halves swapped. In F the tower rings A B C D: both halves "
           "of the iron phrase sound inside it, each 7 consecutive intervals long.", fill=(90, 90, 95))
    d.text((40, y + 28), "Saat başı: 4 çeyrek (16 vuruş) + yegâh çanı saatin sayısı kadar. Bir saatte toplam çeyrek vuruşu: 4+8+12+16 = 40.",
           fill=ink)
    im.save(png)


def main():
    notation_only = "--notation" in sys.argv
    os.makedirs(OUT, exist_ok=True)
    os.makedirs(PREV, exist_ok=True)
    c = checks()
    pitch = {b: {"name": nm, "komas_from_dugah": k, "prime_hz": round(B.bell_prime_hz(b), 3),
                 "cents_from_a4": round(cents_from_a4(b), 2),
                 "cents_vs_12tet": round(cents_from_a4(b) - (ET_MIDI[b] - 69) * 100, 2),
                 "partials_hz": {n: round(f, 3) for n, f in B.bell_partials_hz(b)},
                 "role": role}
             for b, nm, k, tk, role in B.BELLS}
    write_musicxml(os.path.join(HERE, "chime.musicxml"), "Kule Saati — çeyrekler ve saat başı (tema)", QUARTERS["q4"], hour=True)
    write_musicxml(os.path.join(HERE, "iron_phrase.musicxml"), "Demir ezgisi — akşam (A7.8)", IRON_ORDER, hour=False,
                   transpose_octaves=2, instrument="Sokağın demiri / the street's iron")
    write_midi(os.path.join(HERE, "chime.mid"), events(QUARTERS["q4"], hour=True))
    theme = {"tempo_bpm": TEMPO_BPM, "koma_cents": round(B.KOMA, 4), "bells": pitch,
             "phrases": {p: [DEG[d] for d in v] for p, v in PHRASES.items()}, "quarters": QUARTERS,
             "hour_sequence": hour_sequence(), "iron_order": IRON_ORDER, "iron_sequence": iron_sequence(),
             "iron_play_rule": "the link count runs for the whole evening across breaths (resets at the dusk change); links 1-16 = iron_sequence; from link 17 notes 9-16 (A B) repeat",
             "iron_first_40_links": [iron_link_note(n) for n in range(1, 41)], "hour_strokes": HOUR_STROKES,
             "hour_intervals_komas": intervals_k(hour_sequence()), "iron_intervals_komas": intervals_k(iron_sequence()),
             "checks": c}
    json.dump(theme, open(os.path.join(HERE, "theme.json"), "w"), indent=1, ensure_ascii=False)
    print(json.dumps(c))
    score_png(os.path.join(PREV, "score.png"))
    if notation_only:
        return
    render_all()
    spectrogram_png(os.path.join(OUT, "chime_q4_dry.ogg"), os.path.join(PREV, "spectrogram_chime_hour_dry.png"),
                    f"Chime, the hour (A B C D + {HOUR_STROKES} strokes of the yegâh bell), dry - log frequency",
                    marks=[(i * 6 * BEAT, p) for i, p in enumerate("ABCD")])
    spectrogram_png(os.path.join(OUT, "chime_f_kurulus_tower.ogg"), os.path.join(PREV, "spectrogram_chime_F_tower.png"),
                    f"F: the wound clock (escapement), then the whole chime and {HOUR_STROKES} hour strokes, in the tower's space",
                    marks=[(6 + i * 6 * BEAT, p) for i, p in enumerate("ABCD")])
    spectrogram_png(os.path.join(OUT, "iron_phrase_street.wav"), os.path.join(PREV, "spectrogram_iron_phrase.png"),
                    "The iron phrase (C D A B, two octaves up) on cast iron, uneven link timing", fmin=200, fmax=8000)
    spectrogram_png(os.path.join(OUT, "bell_kul_segah_01_dry.wav"), os.path.join(PREV, "spectrogram_bell_segah.png"),
                    "One bell: segâh (B koma-flat), dry - hum, prime, tierce (on nevâ), quint (on eviç), nominal ...", fmin=60, fmax=3000)


if __name__ == "__main__":
    main()
