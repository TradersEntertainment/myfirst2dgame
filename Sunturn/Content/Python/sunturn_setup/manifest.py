# -*- coding: utf-8 -*-
"""Content/Sunturn/Data/gen_manifest.json — the contract with the C++ shell.

Format (version 1, do not change without changing the shell):
{
  "version": 1,
  "engine_version": "5.x.y",
  "generated_at": "2026-01-01T12:00:00+00:00",
  "meshes": { "<assetId>": { "path": "/Game/Sunturn/Gen/Meshes/<assetId>/<Name>.<Name>",   (or a set's own root:
                                                     Backdrops, Kit, CombatFx, Props, Foes, Env, Mem:
                                                     config.SET_ROOTS;
                                                     or, for an entry another tool made, its own cooked folder
                                                     under Gen, which the setup keeps: runner.py)
                             "slots": ["opaque", "emit_window"],
                             "bounds_cm": [minx, miny, minz, maxx, maxy, maxz] } },
  "audio":  { "<id>": { "path": "/Game/Sunturn/Gen/Audio/<Name>.<Name>" } },
  "enhancements": { "<name>": { "ok": true, "path": "/Game/Sunturn/Gen/Materials/..." } },
  "skeletal": { "<assetId>": { "path": "/Game/Sunturn/Gen/Body/<assetId>/.../<Name>.<Name>",
                               "route": "fbx", "bones": 81, "skeleton": "..." } },
  "errors": [ "..." ]
}
"skeletal" (body stage 2: the heroine's skinned body, SourceAssets/bodies/) is written only when a body was imported
(a manifest without one keeps the exact keys of before); "bones" is -1 when the editor's Python could not count them.
Enhancement entries that are not built carry "ok": false, "path": "" and an
extra human-readable "note" (extra keys are ignored by the shell).
The file is written atomically (temp file + rename) and as strict JSON: never
NaN / Infinity (the shell's reader is RFC 8259 strict and would reject the file).
"""
from __future__ import annotations

import datetime
import math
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
    for key in ("meshes", "audio", "enhancements", "skeletal"):
        if not isinstance(data.get(key), dict):
            data[key] = {}
    # Python's json reader accepts NaN / Infinity, the shell's does not. An entry
    # with such bounds (written by an older version of this script) is dropped
    # here, so the runner describes that mesh again from the asset instead of
    # copying the bad numbers into the next manifest (which would then fail to write).
    for mid in sorted(data["meshes"]):
        e = data["meshes"][mid]
        b = e.get("bounds_cm") if isinstance(e, dict) else None
        if isinstance(b, list) and not _all_finite(b):
            log.warn("previous manifest: mesh %s has non-finite bounds_cm; describing it again" % mid)
            del data["meshes"][mid]
    return data


def _all_finite(values):
    """True when every value is an int/float that is not NaN or infinite."""
    for v in values:
        if isinstance(v, bool) or not isinstance(v, (int, float)):
            return False
        if not math.isfinite(v):
            return False
    return True


def build(meshes, audio, enhancements, errors, engine_version, skeletal=None):
    def _sorted(d):
        return dict((k, d[k]) for k in sorted(d))
    out = {
        "version": config.MANIFEST_VERSION,
        "engine_version": engine_version,
        "generated_at": datetime.datetime.now(datetime.timezone.utc).replace(microsecond=0).isoformat(),
        "meshes": _sorted(meshes),
        "audio": _sorted(audio),
        "enhancements": _sorted(enhancements),
        "errors": list(errors),
    }
    if skeletal:
        out["skeletal"] = _sorted(skeletal)     # body stage 2 (only with a body)
    return out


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
        roots = config.mesh_roots()
        # the setup's own folder for the id, or a cooked home another tool made (kept by the setup)
        if not isinstance(p, str) or "." not in p or not (
                any(p.startswith(r + "/" + mid + "/") for r in roots) or config.is_cooked_path(p)):
            problems.append("meshes.%s.path bad: %r" % (mid, p))
        slots = e.get("slots")
        if not isinstance(slots, list) or not all(isinstance(s, str) for s in slots):
            problems.append("meshes.%s.slots bad" % mid)
        b = e.get("bounds_cm")
        if not (isinstance(b, list) and len(b) == 6 and all(isinstance(v, (int, float)) for v in b)):
            problems.append("meshes.%s.bounds_cm bad" % mid)
        elif not _all_finite(b):
            problems.append("meshes.%s.bounds_cm not finite" % mid)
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
    skeletal = manifest.get("skeletal", {})
    if not isinstance(skeletal, dict):
        problems.append("skeletal not an object")
        skeletal = {}
    for bid, e in skeletal.items():
        p = e.get("path") if isinstance(e, dict) else None
        if not isinstance(p, str) or not p.startswith(config.BODY_ROOT + "/" + bid + "/") or "." not in p:
            problems.append("skeletal.%s.path bad: %r" % (bid, p))
        elif not isinstance(e.get("route"), str) or isinstance(e.get("bones"), bool) or not isinstance(e.get("bones"), int):
            problems.append("skeletal.%s route / bones bad" % bid)
    if not all(isinstance(x, str) for x in manifest["errors"]):
        problems.append("errors must be strings")
    return problems


def write(path, manifest, log, note=""):
    """Validate (log problems, still write) and write atomically. True on success.

    A value JSON cannot hold (NaN / Infinity) makes the write fail with a normal
    logged error; the previous file on disk is left untouched.
    note: optional text put in brackets after "manifest written" (e.g. that this is
    an intermediate manifest), so one log line says everything.
    """
    for p in validate(manifest):
        log.warn("manifest self-check: %s" % p)
    err = write_json_atomic(path, manifest)
    if err:
        log.error("could not write manifest %s: %s (the previous file, if any, is unchanged)" % (path, err))
        return False
    enh = manifest["enhancements"]
    built = sum(1 for e in enh.values() if isinstance(e, dict) and e.get("ok") is True)
    log.info("manifest written%s: %s (%d meshes, %d sounds, %d of %d enhancements built, %d errors%s)" % (
        (" (%s)" % note) if note else "", path, len(manifest["meshes"]), len(manifest["audio"]),
        built, len(enh), len(manifest["errors"]),
        (", skeletal %s" % ", ".join(sorted(manifest["skeletal"]))) if manifest.get("skeletal") else ""))
    return True
