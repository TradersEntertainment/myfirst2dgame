"""Deep-merge a JSON patch into ..\\manifest.json (the round's log).

    python -I manifest_merge.py <patch.json> [<patch2.json> ...]

Objects are merged key by key; any other value replaces the old one.  A key that ends in "+" appends
its list to the list stored under the key without the plus (used for the call log: "paid_calls+").
"""
import json
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
MANIFEST = os.path.join(os.path.dirname(HERE), "manifest.json")


def merge(dst, src):
    for key, value in src.items():
        if key.endswith("+"):
            base = key[:-1]
            dst.setdefault(base, [])
            dst[base].extend(value)
        elif isinstance(value, dict) and isinstance(dst.get(key), dict):
            merge(dst[key], value)
        else:
            dst[key] = value


def main():
    with open(MANIFEST, "r", encoding="utf-8") as fh:
        man = json.load(fh)
    for path in sys.argv[1:]:
        with open(path, "r", encoding="utf-8-sig") as fh:
            merge(man, json.load(fh))
    tmp = MANIFEST + ".tmp"
    with open(tmp, "w", encoding="utf-8") as fh:
        json.dump(man, fh, indent=2, ensure_ascii=False)
        fh.write("\n")
    os.replace(tmp, MANIFEST)
    print("manifest updated:", MANIFEST, "paid_calls:", len(man.get("paid_calls", [])),
          "buildings:", {k: v.get("status") for k, v in man.get("buildings", {}).items()})


if __name__ == "__main__":
    main()
