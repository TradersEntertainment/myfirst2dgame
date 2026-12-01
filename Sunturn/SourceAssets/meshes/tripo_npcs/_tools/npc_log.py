"""Records one paid call (or updates it) in ../manifest.json.

    python -I npc_log.py call <n> <npc_id> <task_id> <submitted_utc> <status> [<key=value> ...]
    python -I npc_log.py npc <npc_id> <key=value> ...        (values are JSON when they parse, else text)

Writes through a temporary file and a move.  Never pass a signed address or a key: the values are stored.
"""
import json
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
MANIFEST = os.path.join(os.path.dirname(HERE), "manifest.json")


def value(text):
    try:
        return json.loads(text)
    except ValueError:
        return text


def main():
    sys.stdout.reconfigure(encoding="utf-8", errors="replace")
    with open(MANIFEST, encoding="utf-8") as fh:
        man = json.load(fh)
    kind = sys.argv[1]
    if kind == "call":
        n, npc_id, task_id, submitted, status = sys.argv[2:7]
        extra = dict(kv.split("=", 1) for kv in sys.argv[7:])
        calls = man.setdefault("paid_calls", [])
        entry = next((c for c in calls if c.get("n") == int(n)), None)
        if entry is None:
            entry = {"n": int(n)}
            calls.append(entry)
        entry.update({"npc": npc_id, "tool": "Tripo Studio MCP tripo_text_to_model", "task_id": task_id,
                      "submitted_utc": submitted, "status": status})
        entry.update({k: value(v) for k, v in extra.items()})
    elif kind == "npc":
        npc_id = sys.argv[2]
        extra = dict(kv.split("=", 1) for kv in sys.argv[3:])
        man.setdefault("npcs", {}).setdefault(npc_id, {}).update({k: value(v) for k, v in extra.items()})
    else:
        raise SystemExit("usage: npc_log.py call|npc ...")
    tmp = MANIFEST + ".tmp"
    with open(tmp, "w", encoding="utf-8") as fh:
        json.dump(man, fh, indent=2, ensure_ascii=False)
        fh.write("\n")
    os.replace(tmp, MANIFEST)
    print("manifest:", len(man.get("paid_calls", [])), "paid calls;", sorted(man.get("npcs", {})))


if __name__ == "__main__":
    main()
