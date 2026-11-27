# -*- coding: utf-8 -*-
"""Content/Sunturn/Data/gen_manifest.json — the contract with the C++ shell.

Format (version 1, do not change without changing the shell):
{
  "version": 1,
  "engine_version": "5.x.y",
  "generated_at": "2026-01-01T12:00:00+00:00",
  "meshes": { "<assetId>": { "path": "/Game/Sunturn/Gen/Meshes/<assetId>/<Name>.<Name>",
                             "slots": ["opaque", "emit_window"],
                             "bounds_cm": [minx, miny, minz, maxx, maxy, maxz] } },
  "audio":  { "<id>": { "path": "/Game/Sunturn/Gen/Audio/<Name>.<Name>" } },
  "enhancements": { "<name>": { "ok": true, "path": "/Game/Sunturn/Gen/Materials/..." } },
  "errors": [ "..." ]
}
Enhancement entries that are not built carry "ok": false, "path": "" and an
extra human-readable "note" (extra keys are ignored by the shell).
The file is written atomically (temp file + rename).
"""
from __future__ import annotations

import datetime
import re

from . import config
from .fileio import read_json, write_json_atomic


def engine_version_string():
    """"5.5.1" from unreal.SystemLibrary.get_engine_version() (VERIFIED), or "unknown"."""
    try:
        import unreal
        raw = str(unreal.SystemLibrary.get_engine_version())
    except Exception:
        return "unknown"
    m = re.match(r"\s*(\d+)\.(\d+)(?:\.(\d+))?", raw)
    if not m:
        return "unknown"
    return "%s.%s.%s" % (m.group(1), m.group(2), m.group(3) or "0")


def load_previous(path, log):
    """Previous manifest as a dict (empty sections if missing/broken)."""
    data, err = read_json(path)
    if err:
        log.warn("previous manifest unreadable (%s); starting from an empty one" % err)
        data = None
    if not isinstance(data, dict):
        data = {}
    for key in ("meshes", "audio", "enhancements"):
        if not isinstance(data.get(key), dict):
            data[key] = {}
    return data


def build(meshes, audio, enhancements, errors, engine_version):
    def _sorted(d):
        return dict((k, d[k]) for k in sorted(d))
    return {
        "version": config.MANIFEST_VERSION,
        "engine_version": engine_version,
        "generated_at": datetime.datetime.now(datetime.timezone.utc).replace(microsecond=0).isoformat(),
        "meshes": _sorted(meshes),
        "audio": _sorted(audio),
        "enhancements": _sorted(enhancements),
        "errors": list(errors),
    }


def validate(manifest):
    """Return a list of problems (empty = matches the format). Used before writing."""
    problems = []
    if not isinstance(manifest, dict):
        return ["manifest is not an object"]
    for key, typ in (("version", int), ("engine_version", str), ("generated_at", str),
                     ("meshes", dict), ("audio", dict), ("enhancements", dict), ("errors", list)):
        if not isinstance(manifest.get(key), typ):
            problems.append("%s missing or not %s" % (key, typ.__name__))
    if problems:
        return problems
    for mid, e in manifest["meshes"].items():
        if not isinstance(e, dict):
            problems.append("meshes.%s not an object" % mid)
            continue
        p = e.get("path")
        if not isinstance(p, str) or not p.startswith(config.MESH_ROOT + "/" + mid + "/") or "." not in p:
            problems.append("meshes.%s.path bad: %r" % (mid, p))
        slots = e.get("slots")
        if not isinstance(slots, list) or not all(isinstance(s, str) for s in slots):
            problems.append("meshes.%s.slots bad" % mid)
        b = e.get("bounds_cm")
        if not (isinstance(b, list) and len(b) == 6 and all(isinstance(v, (int, float)) for v in b)):
            problems.append("meshes.%s.bounds_cm bad" % mid)
        elif any(b[i] > b[i + 3] for i in range(3)):
            problems.append("meshes.%s.bounds_cm min > max" % mid)
    for aid, e in manifest["audio"].items():
        p = e.get("path") if isinstance(e, dict) else None
        if not isinstance(p, str) or not p.startswith(config.AUDIO_ROOT + "/") or "." not in p:
            problems.append("audio.%s.path bad: %r" % (aid, p))
    for name, e in manifest["enhancements"].items():
        if not isinstance(e, dict) or not isinstance(e.get("ok"), bool) or not isinstance(e.get("path"), str):
            problems.append("enhancements.%s bad" % name)
        elif e["ok"] and not e["path"].startswith(config.MATERIALS_ROOT + "/"):
            problems.append("enhancements.%s ok but path %r" % (name, e["path"]))
    if not all(isinstance(x, str) for x in manifest["errors"]):
        problems.append("errors must be strings")
    return problems


def write(path, manifest, log):
    """Validate (log problems, still write) and write atomically. True on success."""
    for p in validate(manifest):
        log.warn("manifest self-check: %s" % p)
    err = write_json_atomic(path, manifest)
    if err:
        log.error("could not write manifest %s: %s" % (path, err))
        return False
    log.info("manifest written: %s (%d meshes, %d sounds, %d enhancements, %d errors)" % (
        path, len(manifest["meshes"]), len(manifest["audio"]),
        len(manifest["enhancements"]), len(manifest["errors"])))
    return True
