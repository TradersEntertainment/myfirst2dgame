"""Loudness-matched copies of the theme renders for the owner's listening page.

    /opt/sunturn/venv/bin/python pipeline/audio/theme/listen_clips.py

The renders in out/ stay as they are (source convention: -3 dBFS sample peak). The listening page calibrates the
owner's volume on a -24 LUFS clip and tells him never to touch it again, so every clip it plays must sit at
-24 LUFS +-2 (AUDIO_DIRECTION 8.1) with a true peak of -1 dBTP or lower. This writes OGG copies to
previews/audio/listen/clips/, measures each copy (ffmpeg ebur128, true peak) after encoding, and refuses to finish
if any copy misses the window. Report: previews/audio/listen/clips/clips.json.
"""
import json
import os
import re
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.abspath(os.path.join(HERE, "..", "..", ".."))
OUT = os.path.join(HERE, "out")
DEST = os.path.join(REPO, "previews", "audio", "listen", "clips")
TARGET, TOL, CEIL = -24.0, 2.0, -1.0

CLIPS = ["bell_kul_yegah_01_dry", "bell_kul_dugah_01_dry", "bell_kul_segah_01_dry", "bell_kul_cargah_01_dry",
         "bell_kul_neva_01_dry", "bell_kul_huseyni_01_dry", "chime_q1_tower", "chime_q4_tower",
         "chime_f_kurulus_tower", "iron_phrase_street", "iron_phrase_steady_x2"]


def src_of(name):
    for ext in (".wav", ".ogg"):
        p = os.path.join(OUT, name + ext)
        if os.path.exists(p):
            return p
    raise SystemExit(f"missing render: {name}")


def r128(path, gain_db=0.0):
    r = subprocess.run(["nice", "-n", "10", "ffmpeg", "-hide_banner", "-nostats", "-i", path, "-af",
                        f"volume={gain_db}dB,ebur128=peak=true", "-f", "null", "-"],
                       capture_output=True, text=True)
    tail = r.stderr[r.stderr.rfind("Summary:"):]
    lufs = float(re.search(r"I:\s+(-?[\d.]+) LUFS", tail).group(1))
    tp = float(re.search(r"Peak:\s+(-?[\d.]+|-inf) dBFS", tail).group(1))
    return lufs, tp


def main():
    os.makedirs(DEST, exist_ok=True)
    rows, ok = {}, True
    for name in CLIPS:
        src = src_of(name)
        l0, p0 = r128(src)
        gain = TARGET - l0
        if p0 + gain > CEIL - 0.5:   # a transient-heavy clip: keep the peak, accept a quieter level (still >= -26)
            gain = CEIL - 0.5 - p0
        dst = os.path.join(DEST, name + ".ogg")
        subprocess.run(["nice", "-n", "10", "ffmpeg", "-y", "-hide_banner", "-loglevel", "error", "-i", src, "-af",
                        f"volume={gain:.2f}dB", "-ar", "48000", "-c:a", "libvorbis", "-q:a", "6", dst], check=True)
        l1, p1 = r128(dst)
        good = abs(l1 - TARGET) <= TOL and p1 <= CEIL
        ok &= good
        rows[name] = {"source": os.path.relpath(src, REPO), "source_lufs": l0, "source_true_peak_dbtp": p0,
                      "gain_db": round(gain, 2), "copy": os.path.relpath(dst, REPO), "copy_lufs": l1,
                      "copy_true_peak_dbtp": p1, "pass": good}
        print(f"{name:26s} {l0:6.1f} -> {l1:6.1f} LUFS   TP {p1:5.1f} dBTP   {'ok' if good else 'FAIL'}")
    json.dump({"target_lufs": TARGET, "tolerance_lu": TOL, "ceiling_dbtp": CEIL, "clips": rows, "all_pass": ok},
              open(os.path.join(DEST, "clips.json"), "w"), indent=1)
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
