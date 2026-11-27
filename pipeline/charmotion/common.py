"""Paths and spec loading for charmotion (run from pipeline/: python -m charmotion.<tool>)."""
import json
import os

PIPELINE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
REPO = os.path.dirname(PIPELINE)
PKG = os.path.dirname(os.path.abspath(__file__))
SCRATCH = os.environ.get("CHARMOTION_SCRATCH", "/tmp/sunturn-charmotion")
PREVIEWS = os.path.join(REPO, "previews", "character", "motion")
NATIVE = os.path.join(REPO, "native")
DATA = os.path.join(REPO, "Sunturn", "Content", "Sunturn", "Data")
TRIPO_TOOLS = os.environ.get("SUNTURN_TRIPO_TOOLS", "/tmp/sunturn-tripo-tools")


def repo_path(p):
    return p if os.path.isabs(p) else os.path.join(REPO, p)


def load_spec(spec_id="lale_draft"):
    with open(os.path.join(PKG, "specs", spec_id + ".json"), encoding="utf-8") as f:
        return json.load(f)


def scratch(*parts):
    os.makedirs(SCRATCH, exist_ok=True)
    p = os.path.join(SCRATCH, *parts)
    os.makedirs(os.path.dirname(p), exist_ok=True)
    return p


def write_json(path, obj, compact_numbers=True):
    """Strict JSON with short floats (5 significant decimals)."""
    def fix(o):
        if isinstance(o, float):
            r = round(o, 5)
            return 0.0 if r == 0 else r
        if isinstance(o, dict):
            return {k: fix(v) for k, v in o.items()}
        if isinstance(o, (list, tuple)):
            return [fix(v) for v in o]
        return o
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "w", encoding="utf-8") as f:
        json.dump(fix(obj), f, ensure_ascii=False, separators=(",", ":") if compact_numbers else None)
        f.write("\n")


def data_dir(spec, tag=""):
    """The game's Data folder for the draft; for a re-run on another figure (tag), a private mirror
    under the spec's out_dir (rigs/ and clips/ only), so nothing outside our paths is touched."""
    if not tag:
        return DATA
    d = os.path.join(repo_path(spec["out_dir"]), tag, "data")
    os.makedirs(os.path.join(d, "rigs"), exist_ok=True)
    os.makedirs(os.path.join(d, "clips"), exist_ok=True)
    return d


def work_dir(tag=""):
    d = os.path.join(SCRATCH, tag) if tag else SCRATCH
    os.makedirs(d, exist_ok=True)
    return d


def rig_path(spec, tag=""):
    return os.path.join(data_dir(spec, tag), "rigs", spec["id"] + ".json")


def clips_path(spec, tag=""):
    return os.path.join(data_dir(spec, tag), "clips", spec["id"] + ".json")
