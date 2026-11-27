#!/usr/bin/env python3
"""Validates every data file against pipeline/schemas/*.schema.json (needs the jsonschema module;
use /opt/sunturn/venv/bin/python). Usage: validate_schemas.py [DATA_DIR]"""
import glob, json, os, sys
try:
    import jsonschema
except ImportError:
    print("validate_schemas: jsonschema not installed (use /opt/sunturn/venv/bin/python)"); sys.exit(2)
root = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
data = sys.argv[1] if len(sys.argv) > 1 else os.path.join(root, "Sunturn", "Content", "Sunturn", "Data")
schemas = os.path.join(root, "pipeline", "schemas")
def load(p):
    with open(p, encoding="utf-8") as f: return json.load(f)
pairs = [("game.json", "game"), ("assets.json", "assets"), ("audio.json", "audio"), ("sky_presets.json", "sky_presets")]
pairs += [(os.path.relpath(p, data), "loc") for p in glob.glob(os.path.join(data, "loc", "*.json"))]
pairs += [(os.path.relpath(p, data), "rig") for p in glob.glob(os.path.join(data, "rigs", "*.json"))]
pairs += [(os.path.relpath(p, data), "clips") for p in glob.glob(os.path.join(data, "clips", "*.json"))]
pairs += [(os.path.relpath(p, data), "chapter") for p in glob.glob(os.path.join(data, "chapters", "*.json"))]
bad = 0
for rel, kind in sorted(pairs):
    p = os.path.join(data, rel)
    if not os.path.exists(p): continue
    v = jsonschema.Draft202012Validator(load(os.path.join(schemas, kind + ".schema.json")))
    errs = sorted(v.iter_errors(load(p)), key=lambda e: list(e.path))
    for e in errs[:20]:
        print(f"{rel}: /{'/'.join(str(x) for x in e.path)}: {e.message[:200]}")
    bad += bool(errs)
    print(f"{'FAIL' if errs else 'ok  '} {rel} ({kind})")
sys.exit(1 if bad else 0)
