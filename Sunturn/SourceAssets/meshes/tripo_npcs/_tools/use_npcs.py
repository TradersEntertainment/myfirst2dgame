"""Keep the five townspeople (pk_npc_*) in the game's mesh manifest.

    python -I use_npcs.py --record     after an import: copy each imported entry from _work/ue_import_result.json
                                        into manifest.json (npcs.<id>.unreal), the round's durable record
    python -I use_npcs.py --check      only report: is every recorded townsperson in gen_manifest.json, pointing at
                                        its own mesh under /Game/Sunturn/Gen/TripoNpcs, and is that .uasset on disk?
    python -I use_npcs.py              put back any recorded entry that is missing or different (nothing else changes)

Exit code: 0 = all good (or written), 2 = --check found a problem, 1 = the command line or a file is wrong.

Why: a normal editor start (without SUNTURN_SETUP_DISABLE=1) rebuilds Content/Sunturn/Data/gen_manifest.json from the
files under SourceAssets/meshes, and the fitted townspeople are kept as dot-files that it does not import, so their
entries can vanish; the game then simply shows no townsperson. Run --check before every packaging (next to
tripo_diorama/_tools/use_hero_buildings.py --check). Plain Python, no Unreal.
"""
import argparse
import json
import os
import re
import sys

TOOLS = os.path.dirname(os.path.abspath(__file__))
ROUND = os.path.dirname(TOOLS)
PROJECT = os.path.abspath(os.path.join(ROUND, "..", "..", ".."))
ROUND_MANIFEST = os.path.join(ROUND, "manifest.json")
IMPORT_RESULT = os.path.join(ROUND, "_work", "ue_import_result.json")
GEN_MANIFEST = os.path.join(PROJECT, "Content", "Sunturn", "Data", "gen_manifest.json")
DEST_ROOT = "/Game/Sunturn/Gen/TripoNpcs/"
ID_RE = re.compile(r"^pk_npc_[a-z]{3}$")


def load_json(path):
    with open(path, "rb") as fh:
        raw = fh.read()
    return json.loads(raw.decode("utf-8-sig")), raw


def write_json_atomic(path, data, crlf, final_newline):
    text = json.dumps(data, ensure_ascii=False, indent=2)
    if final_newline:
        text += "\n"
    if crlf:
        text = text.replace("\n", "\r\n")
    tmp = path + ".tmp"
    with open(tmp, "w", encoding="utf-8", newline="") as fh:
        fh.write(text)
    os.replace(tmp, path)


def uasset_on_disk(object_path):
    """'/Game/A/B/Name.Name' -> does Content/A/B/Name.uasset exist?"""
    if not object_path.startswith("/Game/"):
        return False
    package = object_path.split(".", 1)[0][len("/Game/"):]
    return os.path.isfile(os.path.join(PROJECT, "Content", *package.split("/")) + ".uasset")


def recorded_entries(man):
    out = {}
    for npc_id, npc in sorted((man.get("npcs") or {}).items()):
        entry = npc.get("unreal")
        if ID_RE.match(npc_id) and isinstance(entry, dict) and isinstance(entry.get("path"), str):
            out[npc_id] = entry
    return out


def cmd_record():
    man, _ = load_json(ROUND_MANIFEST)
    res, _ = load_json(IMPORT_RESULT)
    if not res.get("ok"):
        print("the last import did not end ok: nothing recorded (%s)" % "; ".join(res.get("errors") or []))
        return 1
    count = 0
    for npc_id, item in sorted((res.get("imported") or {}).items()):
        entry = item.get("entry")
        if not ID_RE.match(npc_id) or npc_id not in (man.get("npcs") or {}) or not isinstance(entry, dict):
            print("skipped %s (not a recorded townsperson)" % npc_id)
            continue
        if not str(entry.get("path", "")).startswith(DEST_ROOT + npc_id + "/"):
            print("skipped %s: unexpected path %s" % (npc_id, entry.get("path")))
            continue
        man["npcs"][npc_id]["unreal"] = entry
        count += 1
        print("recorded %s -> %s" % (npc_id, entry["path"]))
    with open(ROUND_MANIFEST, "rb") as fh:
        raw = fh.read()
    write_json_atomic(ROUND_MANIFEST, man, crlf=b"\r\n" in raw, final_newline=raw.endswith(b"\n"))
    print("%d entr%s recorded in manifest.json" % (count, "y" if count == 1 else "ies"))
    return 0


def problems(gen, want):
    found = []
    meshes = gen.get("meshes") or {}
    for npc_id, entry in want.items():
        have = meshes.get(npc_id)
        if not isinstance(have, dict):
            found.append((npc_id, "missing from gen_manifest.json"))
        elif have.get("path") != entry["path"]:
            found.append((npc_id, "points at %s, not %s" % (have.get("path"), entry["path"])))
        if not uasset_on_disk(entry["path"]):
            found.append((npc_id, "the mesh asset is not on disk (%s): import again" % entry["path"]))
    return found


def main(argv):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--check", action="store_true", help="only report; write nothing")
    ap.add_argument("--record", action="store_true", help="copy the last import's entries into manifest.json")
    try:
        args = ap.parse_args(argv)
    except SystemExit as exc:
        return 1 if exc.code else 0
    if args.check and args.record:
        print("--check and --record do not go together")
        return 1
    try:
        if args.record:
            return cmd_record()
        man, _ = load_json(ROUND_MANIFEST)
        want = recorded_entries(man)
        if not want:
            print("no townsperson has an Unreal record yet (import, then run --record)")
            return 2 if args.check else 1
        gen, raw = load_json(GEN_MANIFEST)
    except (OSError, ValueError) as exc:
        print("cannot read: %s" % exc)
        return 1
    found = problems(gen, want)
    for npc_id, what in found:
        print("%s: %s" % (npc_id, what))
    if args.check:
        print("%d townspeople checked, %d problem%s" % (len(want), len(found), "" if len(found) == 1 else "s"))
        return 2 if found else 0
    fixable = [npc_id for npc_id, what in found if "not on disk" not in what]
    if not fixable:
        print("nothing to put back" if not found else "nothing written: the missing assets need a new import")
        return 0 if not found else 2
    for npc_id in sorted(set(fixable)):
        gen.setdefault("meshes", {})[npc_id] = want[npc_id]
        print("put back %s -> %s" % (npc_id, want[npc_id]["path"]))
    write_json_atomic(GEN_MANIFEST, gen, crlf=b"\r\n" in raw, final_newline=raw.endswith(b"\n"))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
