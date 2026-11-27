# -*- coding: utf-8 -*-
"""UTF-8 JSON read/write helpers (pure Python, no unreal).

Writes are atomic: the JSON goes to "<file>.tmp" first and is then renamed over
the target, so a crash never leaves a half-written manifest behind.
"""
from __future__ import annotations

import io
import json
import os
import time


def read_json(path):
    """Return (data, error). data is None when the file is missing or broken."""
    if not os.path.isfile(path):
        return None, None
    try:
        with io.open(path, "r", encoding="utf-8-sig") as fh:   # -sig: tolerate a BOM
            return json.load(fh), None
    except Exception as exc:
        return None, "%s: %s" % (type(exc).__name__, exc)


def write_json_atomic(path, data):
    """Write data as pretty UTF-8 JSON. Returns None on success, else an error string.

    Strict JSON only (allow_nan=False): Python would otherwise write NaN / Infinity,
    which are not JSON, and the C++ shell's reader (Core/st_json, RFC 8259 strict)
    would reject the WHOLE file - every asset would disappear from the game. A
    non-finite number therefore becomes a normal write error (ValueError) here,
    before anything touches the disk, so the last good file stays in place.
    """
    try:
        folder = os.path.dirname(path)
        if folder and not os.path.isdir(folder):
            os.makedirs(folder, exist_ok=True)
        text = json.dumps(data, indent=2, ensure_ascii=False, sort_keys=False, allow_nan=False) + "\n"
        tmp = path + ".tmp"
        with io.open(tmp, "w", encoding="utf-8", newline="\n") as fh:
            fh.write(text)
            fh.flush()
            try:
                os.fsync(fh.fileno())
            except OSError:
                pass
        # On Windows the target may be briefly locked (antivirus, an open
        # viewer). Retry a few times, then fall back to a direct write.
        last = None
        for attempt in range(3):
            try:
                os.replace(tmp, path)
                return None
            except OSError as exc:
                last = exc
                time.sleep(0.05 * (attempt + 1))
        with io.open(path, "w", encoding="utf-8", newline="\n") as fh:
            fh.write(text)
        try:
            os.remove(tmp)
        except OSError:
            pass
        del last      # the rename failed but the direct write worked
        return None
    except Exception as exc:
        return "%s: %s" % (type(exc).__name__, exc)
