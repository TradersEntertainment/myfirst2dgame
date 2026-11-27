"""Pass marks: thresholds.json, one entry per measured statement, each citing its QUALITY_BAR id."""
import json
import os

PATH = os.path.join(os.path.dirname(os.path.abspath(__file__)), "thresholds.json")
_cache = None


def load():
    global _cache
    if _cache is None:
        with open(PATH, encoding="utf-8") as f:
            _cache = {k: v for k, v in json.load(f).items() if not k.startswith("_")}
    return _cache


def get(key):
    t = load()
    if key not in t:
        raise KeyError("no threshold %r in thresholds.json" % key)
    return t[key]


def check(key, value, lo=None, hi=None):
    """Returns a check dict. lo / hi override the file (used for per-context ranges)."""
    t = get(key)
    lo = t["lo"] if lo is None else lo
    hi = t["hi"] if hi is None else hi
    if value is None:
        ok = None
    else:
        ok = bool((lo is None or value >= lo) and (hi is None or value <= hi))
    return {"key": key, "value": value, "lo": lo, "hi": hi, "bar": t["bar"], "P": bool(t.get("P")),
            "pass": ok}
