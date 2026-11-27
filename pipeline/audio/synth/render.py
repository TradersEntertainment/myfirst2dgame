"""Render every synthesised Sunturn sound, verify it, draw inspection sheets, merge the manifest.

    /opt/sunturn/venv/bin/python pipeline/audio/synth/render.py [--only PREFIX] [--no-manifest]

Deterministic: same code -> bit-identical WAVs (all noise and dither are seeded).
Normalisation (TECH_SPEC 6.3: SFX peak -3 dBFS, ambience -24 LUFS):
  matched : a playable set - every member loudness-matched (LUFS), then ONE common gain so
            the loudest peak in the set is -3 dBFS (no single loud note in a scale)
  joint   : a set with intended dynamics (strike strengths, tick/tock) - one common gain
  peak    : single one-shot, peak -3 dBFS
  ambience: loops/pads at -24 LUFS integrated (peak checked)
"""
from __future__ import annotations

import argparse
import fcntl
import json
import os
import sys
import time

import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)

import instruments as I  # noqa: E402
import analysis as A  # noqa: E402
from dsp import (SR, diatonic, note_name, mtof, cents, write_wav, write_ogg, undb, db,  # noqa: E402
                 C_PENTA, trim_tail)

ROOT = os.path.abspath(os.path.join(HERE, "..", "..", ".."))
AUDIO = os.path.join(ROOT, "Sunturn", "SourceAssets", "audio")
MANIFEST = os.path.join(AUDIO, "audio_manifest.json")
INSPECT = "/tmp/sunturn-synth/inspect"
PEAK_TARGET = -3.0
AMBI_LUFS = -24.0


def S(id, fn, cat="tuned", group=None, norm="peak", midi=None, loop=False, fmt="wav",
      gain=0.8, note="", pitch_var=0.0):
    sheet = "astrolabe" if id.startswith("tun_astrolabe") else ("lens" if id.startswith("tun_lens") else (group or id))
    if cat == "ui":
        sheet = "ui"
    return dict(id=id, fn=fn, category=cat, group=group or id, sheet=sheet, norm=norm, midi=midi, loop=loop,
                fmt=fmt, gain=gain, note=note, pitch_var=pitch_var)


def catalogue():
    L = []
    for m in diatonic(72, 96):
        pent = (m % 12) in C_PENTA
        L.append(S(f"tun_bell_small_{note_name(m)}", lambda m=m: I.bell_small(m, m), group="bell_small",
                   norm="matched", midi=m, gain=0.7,
                   note=f"small brass hand/shop bell {note_name(m).upper()}"
                        f"{' (pentatonic)' if pent else ''}; tuned fundamental + tuned twelfth"))
    for m in diatonic(72, 96):
        L.append(S(f"tun_chime_glass_{note_name(m)}", lambda m=m: I.chime_glass(m, m), group="chime_glass",
                   norm="matched", midi=m, gain=0.6, note="soft glass chime (astrolabe/UI), felt mallet"))
    for m in diatonic(60, 84):
        L.append(S(f"tun_kalimba_{note_name(m)}", lambda m=m: I.kalimba(m, m), group="kalimba",
                   norm="matched", midi=m, gain=0.7, note="warm thumb piano, puzzle feedback"))
    for m in diatonic(72, 96):
        L.append(S(f"tun_music_box_{note_name(m)}", lambda m=m: I.music_box(m, m), group="music_box",
                   norm="matched", midi=m, gain=0.6, note="busker's music-box comb (Prague)"))
    for s in (1, 2, 3):
        L.append(S(f"tun_bell_bronze_strike_{s}", lambda s=s: I.bell_bronze_strike(s, 40 + s),
                   group="bell_bronze", norm="joint", midi=36, gain=1.0,
                   note=f"great temple bell, C2 hum, strike strength {s}/3 (relative level kept); 15 s bloom with slow beating"))
    L.append(S("tun_bell_bronze_log_touch", lambda: I.bell_bronze_log_touch(44), group="bell_bronze",
               norm="joint", midi=36, gain=1.0, note="soft pre-strike: the log just touches the bell"))
    L.append(S("tun_bell_town_strike", lambda: I.bell_town_strike(50), group="bell_town", norm="joint",
               midi=55, gain=1.0, note="home-town clock bell G3 (prime; nominal G4 strongest), single strike"))
    L.append(S("tun_bell_town_quarter", lambda: I.bell_town_quarter(51), group="bell_town", norm="joint",
               midi=55, gain=1.0, note="quarter chime, original phrase E4 D4 E4 C4 . D4 G3"))
    L.append(S("tun_clock_tick", lambda: I.clock_tick(52), group="clock", norm="joint", gain=0.6,
               pitch_var=0.02, note="tower clock escapement: tick (bright pallet)"))
    L.append(S("tun_clock_tock", lambda: I.clock_tock(53), group="clock", norm="joint", gain=0.6,
               pitch_var=0.02, note="tower clock escapement: tock (rounder pallet)"))
    L.append(S("tun_clock_tick_loop", lambda: I.clock_tick_loop(54), group="clock", norm="joint",
               loop=True, gain=0.6, note="10 s seamless tick-tock loop, 1 beat/s (finale; absent in prologue)"))
    for v in range(6):
        L.append(S(f"tun_bell_lokum_{v + 1}", lambda v=v: I.lokum_tinkle(v, 60), group="bell_lokum",
                   norm="matched", midi=93, gain=0.45, pitch_var=0.0,
                   note=f"Lokum's tiny shell bell (A6), tinkle variant {v + 1}/6"))
    for m in (79, 81, 84, 86, 88):
        L.append(S(f"tun_incense_chime_{note_name(m)}", lambda m=m: I.incense_chime(m, m),
                   group="incense_chime", norm="matched", midi=m, gain=0.6,
                   note="incense-clock weight-drop chime (rin bowl), C-pentatonic G5..E6"))
    L.append(S("tun_astrolabe_raise", lambda: I.astrolabe_raise(70), group=None, norm="peak",
               gain=0.6, note="raise: soft brass unfolding + rising shimmer, ~0.8 s"))
    L.append(S("tun_astrolabe_lower", lambda: I.astrolabe_raise(71, lower=True), group=None,
               norm="peak", gain=0.7, note="lower: brass folding + falling shimmer"))
    for v in range(5):
        L.append(S(f"tun_astrolabe_tick_{v + 1}", lambda v=v: I.astrolabe_tick(v, 72), group="astrolabe_tick",
                   norm="matched", gain=0.5, pitch_var=0.03, note=f"ratchet tick round-robin {v + 1}/5"))
    L.append(S("tun_astrolabe_turn_loop", lambda: I.astrolabe_turn_loop(73), group=None,
               norm="peak", loop=True, gain=0.35,
               note="4 s seamless turning loop (4 ticks/s + shimmer); designed for pitch 0.7x-1.5x"))
    L.append(S("tun_astrolabe_arc_limit", lambda: I.astrolabe_arc_limit(74), group=None,
               norm="peak", gain=0.7, note="end of the time arc: soft padded stop (not an error)"))
    L.append(S("tun_astrolabe_window_found", lambda: I.astrolabe_window_found(75), group=None,
               norm="peak", midi=60, gain=0.7, note="the hour is right: held C(add9) glass chord"))
    L.append(S("tun_lens_caught", lambda: I.lens_caught(False, 80), group="lens", norm="peak",
               midi=60, gain=0.9, note="signature: 9 s glass-harmonica swell opening to C major + sparkles"))
    L.append(S("tun_lens_caught_short", lambda: I.lens_caught(True, 81), group="lens_short", norm="peak",
               midi=60, gain=0.85, note="2.5 s version of the light-caught swell"))
    L.append(S("tun_aurora_pad", lambda: I.aurora_pad(90), group="aurora_pad", norm="ambience",
               loop=True, fmt="ogg", gain=1.0, note="30 s seamless airy pad for the arctic sky (-24 LUFS)"))
    L.append(S("tun_beam_hum", lambda: I.beam_hum(91), group="beam_hum", norm="ambience",
               loop=True, fmt="ogg", gain=1.0, note="6 s seamless warm hum/shimmer (sunbeams, lighthouse beam)"))
    for v in range(4):
        L.append(S(f"tun_wind_gust_{v + 1}", lambda v=v: I.wind_gust(v, 95), group="wind_gust",
                   norm="matched", gain=0.5, note=f"soft wind gust swell {v + 1}/4"))
    ui = [("ui_menu_move", I.ui_menu_move, 0.5, "menu cursor move: tiny soft wooden-glass tik"),
          ("ui_select", I.ui_select, 0.6, "select: two plucks G5->C6"),
          ("ui_back", I.ui_back, 0.55, "back: two muted plucks G5->C5"),
          ("ui_page_turn", I.ui_page_turn, 0.6, "journal page turn with shimmer"),
          ("ui_title_whisper", I.ui_title_whisper, 0.6, "title-card air whisper + far glass"),
          ("ui_not_yet", I.ui_not_yet, 0.6, "'not yet': gentle wooden tock-tock (no fail sounds)"),
          ("ui_checkpoint", I.ui_checkpoint, 0.6, "checkpoint: warm C-E-G pluck arpeggio + glass")]
    for i, (id_, fn, g, note) in enumerate(ui):
        L.append(S(id_, lambda fn=fn, i=i: fn(100 + i), cat="ui", group=id_, norm="peak", gain=g, note=note))
    return L


# ----------------------------------------------------------------------------- normalise
def normalise(entries, signals):
    groups = {}
    for e in entries:
        groups.setdefault(e["group"], []).append(e["id"])
    out = {}
    for g, ids in groups.items():
        mode = next(e["norm"] for e in entries if e["id"] == ids[0])
        xs = {i: signals[i] for i in ids}
        if mode == "matched":
            L = {i: A.momentary_max(x) for i, x in xs.items()}
            ref = np.median(list(L.values()))
            xs = {i: x * undb(ref - L[i]) for i, x in xs.items()}
        if mode == "ambience":
            xs = {i: x * undb(AMBI_LUFS - A.lufs(x)) for i, x in xs.items()}
            for i in xs:
                pk = A.peak_db(xs[i])
                if pk > PEAK_TARGET:
                    xs[i] *= undb(PEAK_TARGET - pk)
        elif mode == "peak":
            xs = {i: x * undb(PEAK_TARGET - A.peak_db(x)) for i, x in xs.items()}
        else:  # matched / joint: one common gain
            pk = max(A.peak_db(x) for x in xs.values())
            xs = {i: x * undb(PEAK_TARGET - pk) for i, x in xs.items()}
        out.update(xs)
    return out


# ----------------------------------------------------------------------------- verify
def verify(e, x):
    """Measure the file as written (16-bit, read back)."""
    v = dict(duration_s=round(len(x) / SR, 4), lufs=round(A.lufs(x), 2),
             lufs_m_max=round(A.momentary_max(x), 2), peak_db=round(A.peak_db(x), 2),
             clipped=A.clip_count(x))
    if not e["loop"]:
        v["tail_db"] = round(A.tail_db(x), 1)
    else:
        v["seam"] = {k: round(val, 3) for k, val in A.seam_score(x).items()}
    if e["midi"] is not None and e["group"] not in ("astrolabe", "lens", "lens_short"):
        f0 = mtof(e["midi"])
        dur = len(x) / SR
        # Beating pairs are designed with the stronger component exactly on pitch (see
        # dsp.split_pair), so a long window that resolves the pair measures the pitch the ear
        # follows.  0.25..1.75 s for small notes; 0.8..8.8 s for the C2 bell.
        t0 = 0.25 if e["midi"] >= 50 else 0.8
        t1 = min(dur * 0.8, t0 + (8.0 if e["midi"] < 50 else 1.5))
        if e["id"] == "tun_bell_town_quarter":
            t0, t1 = 3.8, 9.0  # the final G3 hour bell
        if e["id"] == "tun_bell_bronze_log_touch":
            t0, t1 = 0.3, 2.5
        f, _ = A.peak_freq(x, t0, t1, f0 * 2 ** (-0.5 / 12), f0 * 2 ** (0.5 / 12))
        fd, _ = A.dominant_partial(x, t0, t1, 30, 12000)
        v["pitch_hz"] = round(f, 3)
        v["pitch_cents"] = round(cents(f, f0), 2)
        v["dominant_hz"] = round(fd, 1)
        v["dominant_ratio"] = round(fd / f0, 3)
        if True:
            fa = A.autocorr_pitch(x, t0, t1, f0 / 1.5, f0 * 1.5)
            v["acf_cents"] = round(cents(fa, f0), 2)
    return v


# ----------------------------------------------------------------------------- manifest
def merge_manifest(rows):
    os.makedirs(AUDIO, exist_ok=True)
    lockp = "/tmp/sunturn-synth/audio_manifest.lock"  # cooperative lock; never litter the asset dir
    with open(lockp, "w") as lk:
        fcntl.flock(lk, fcntl.LOCK_EX)
        data = {"entries": []}
        if os.path.exists(MANIFEST):
            with open(MANIFEST, encoding="utf-8") as fh:
                txt = fh.read().strip()
            if txt:
                data = json.loads(txt)
        if isinstance(data, list):
            entries, wrap = data, None
        else:
            key = "entries" if "entries" in data else ("sounds" if "sounds" in data else "entries")
            entries, wrap = data.setdefault(key, []), key
        mine = {r["id"] for r in rows}
        kept = [e for e in entries if e.get("id") not in mine]
        new = kept + rows
        if wrap is None:
            data = new
        else:
            data[wrap] = new
        tmp = MANIFEST + ".tmp"
        with open(tmp, "w", encoding="utf-8") as fh:
            json.dump(data, fh, indent=2, ensure_ascii=False)
            fh.write("\n")
        os.replace(tmp, MANIFEST)
        fcntl.flock(lk, fcntl.LOCK_UN)
    return len(kept), len(rows)


# ----------------------------------------------------------------------------- main
def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--only", default="")
    ap.add_argument("--no-manifest", action="store_true")
    a = ap.parse_args()
    os.makedirs(INSPECT, exist_ok=True)
    entries = [e for e in catalogue() if e["id"].startswith(a.only) or (a.only and e["group"].startswith(a.only))]
    if a.only:
        # pull in whole groups so normalisation stays consistent
        gs = {e["group"] for e in entries}
        entries = [e for e in catalogue() if e["group"] in gs]
    sig = {}
    t0 = time.time()
    for e in entries:
        x = e["fn"]()
        if not e["loop"]:
            x = trim_tail(x, floor_db=-80.0)
        sig[e["id"]] = x
    sig = normalise(entries, sig)
    rows, report = [], {}
    for k, e in enumerate(entries):
        sub = "ui" if e["category"] == "ui" else "tuned"
        rel = f"{sub}/{e['id']}.{e['fmt']}"
        path = os.path.join(AUDIO, rel)
        seed = 1 + sum(map(ord, e["id"]))
        if e["fmt"] == "ogg":
            write_ogg(path, sig[e["id"]], seed)
        else:
            write_wav(path, sig[e["id"]], seed)
        x = A.load(path)
        v = verify(e, x)
        report[e["id"]] = v
        row = dict(id=e["id"], file=rel, category=e["category"], loop=e["loop"],
                   duration_s=v["duration_s"], lufs=v["lufs"], peak_db=v["peak_db"],
                   lufs_momentary_max=v["lufs_m_max"], midi_note=e["midi"],
                   base_gain=e["gain"], suggested_base_gain_db=round(db(e["gain"]), 1),
                   pitch_variance=e["pitch_var"], channels=2, sample_rate=SR, source="synth",
                   owner="audio_synth", note=e["note"])
        if "pitch_cents" in v:
            row["pitch_hz"] = v["pitch_hz"]
            row["pitch_error_cents"] = v["pitch_cents"]
        if "seam" in v:
            row["seam"] = v["seam"]
        rows.append(row)
    with open("/tmp/sunturn-synth/report.json", "w") as fh:
        json.dump(report, fh, indent=1)
    # inspection sheets per group
    groups = {}
    for e in entries:
        groups.setdefault(e["sheet"], []).append(e)
    for g, es in groups.items():
        items = [(f"{e['id']}  {report[e['id']]['duration_s']}s  {report[e['id']]['lufs']} LUFS",
                  A.load(os.path.join(AUDIO, ('ui' if e['category'] == 'ui' else 'tuned'), f"{e['id']}.{e['fmt']}")),
                  max(len(sig[x['id']]) for x in es) / SR) for e in es]
        A.contact_sheet(items, os.path.join(INSPECT, f"{g}.png"), cols=3 if len(items) > 2 else len(items),
                        title=g)
    if not a.no_manifest:
        kept, mine = merge_manifest(rows)
        print(f"manifest: kept {kept} others, wrote {mine} synth entries")
    print(f"rendered {len(entries)} sounds in {time.time() - t0:.1f}s")


if __name__ == "__main__":
    main()
