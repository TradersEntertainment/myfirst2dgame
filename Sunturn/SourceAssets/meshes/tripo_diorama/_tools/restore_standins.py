"""Put the procedural stand-ins back into the slots pk_dio_<cc>_L / _R (undo of import_tripo_diorama.py).

    python -I restore_standins.py [pk_dio_kap pk_dio_prg ...]      (no ids = all five)
    python -I restore_standins.py --check [pk_dio_kap ...]         (only report where the slots point now)

Exit code: 0 = every slot asked for is on its stand-in, 2 = --check found at least one that is not,
1 = a problem. A wrong command line is a problem too: an option this tool does not know is refused before
anything is read, so nothing is written by a mistyped one.

Plain Python, no Unreal: it only rewrites meshes.<slot>_L / _R in Content/Sunturn/Data/gen_manifest.json
from _work/gen_manifest_before_tripo_diorama.json (the entries the import replaced). Everything else in the
file keeps its bytes: key order, two-space layout, line ends and the end of the last line are written as found.
The two halves of a building are switched together or not at all, and a slot that is already on its stand-in
is left as it is. The generated meshes stay in /Game/Sunturn/Gen/TripoDiorama and the halves stay in this
folder; use_hero_buildings.py (or running the import again) points the slots back at them. Close Unreal first:
the game reads the manifest at start.
"""
import argparse
import json
import os
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
ROUND = os.path.dirname(HERE)
BACKUP = os.path.join(ROUND, "_work", "gen_manifest_before_tripo_diorama.json")
PROJECT = os.path.normpath(os.path.join(ROUND, "..", "..", ".."))
GEN_MANIFEST = os.path.join(PROJECT, "Content", "Sunturn", "Data", "gen_manifest.json")
HERO_ROOT = "/Game/Sunturn/Gen/TripoDiorama/"
BOM = b"\xef\xbb\xbf"


class Problem(Exception):
    """Something that ends the run with exit code 1 before anything is written."""


class Arguments(argparse.ArgumentParser):
    """Exit code 1 for a wrong command line: 2 is taken (--check: a slot is not on its stand-in)."""

    def error(self, message):
        self.print_usage(sys.stderr)
        self.exit(1, f"{self.prog}: error: {message}\n")


def asset_file(object_path):
    """The .uasset behind /Game/<package path>.<object name>."""
    package = object_path.split(".", 1)[0]
    return os.path.join(PROJECT, "Content", *package[len("/Game/"):].split("/")) + ".uasset"


def read_keeping_layout(path):
    """(data, layout, bytes) of a JSON file. layout is what a rewrite has to repeat so that only the changed
    values differ: a UTF-8 BOM, the line ends, and whether the last line ends with one."""
    with open(path, "rb") as fh:
        raw = fh.read()
    bom = raw.startswith(BOM)
    text = raw[len(BOM):].decode("utf-8") if bom else raw.decode("utf-8")
    layout = {"bom": bom, "newline": "\r\n" if "\r\n" in text else "\n", "last_newline": text.endswith("\n")}
    return json.loads(text), layout, raw


def as_bytes(data, layout):
    """data as two-space JSON (what every writer of this file produces) in the given layout. Strict JSON:
    NaN / Infinity raise ValueError, because the game's reader rejects the whole file for one of them."""
    text = json.dumps(data, indent=2, ensure_ascii=False, allow_nan=False)
    if layout["last_newline"]:
        text += "\n"
    return (BOM if layout["bom"] else b"") + text.replace("\n", layout["newline"]).encode("utf-8")


def replace_file(path, raw):
    """Write raw to a temporary file beside path, then put it in path's place in one step. Windows may hold the
    old file for a moment (a virus scanner, a viewer), so that last step is tried three times."""
    tmp = path + ".tmp"
    try:
        with open(tmp, "wb") as fh:
            fh.write(raw)
            fh.flush()
            os.fsync(fh.fileno())
        for attempt in (1, 2, 3):
            try:
                os.replace(tmp, path)
                break
            except PermissionError:
                if attempt == 3:
                    raise
                time.sleep(0.2)
    except OSError:
        try:
            os.remove(tmp)
        except OSError:
            pass
        raise


def run(ids, check_only):
    try:
        with open(BACKUP, "r", encoding="utf-8-sig") as fh:
            old = json.load(fh)["meshes"]
        if not isinstance(old, dict):
            raise TypeError('"meshes" is not an object')
    except (OSError, ValueError, KeyError, TypeError) as exc:
        raise Problem(f"cannot read the backed-up entries from {BACKUP} ({type(exc).__name__}: {exc})")
    try:
        gen, layout, raw = read_keeping_layout(GEN_MANIFEST)
        meshes = gen["meshes"]
        if not isinstance(meshes, dict):
            raise TypeError('"meshes" is not an object')
        same_layout = as_bytes(gen, layout) == raw
    except (OSError, ValueError, KeyError, TypeError) as exc:
        raise Problem(f"cannot use {GEN_MANIFEST} ({type(exc).__name__}: {exc})")
    slots = sorted({k[:-2] for k in old if k.endswith(("_L", "_R"))})
    wanted = list(dict.fromkeys(ids)) or slots
    unknown = [w for w in wanted if w not in slots]
    if unknown:
        raise Problem("no backed-up entry for: " + ", ".join(unknown) + " (the backup has: " + ", ".join(slots) + ")")
    if not same_layout:
        print("NOTE: gen_manifest.json is not in the plain two-space layout this tool writes; a write lays the whole "
              "file out again (same content)")

    changed, standin_keys, problems = [], [], []
    for slot in wanted:
        plan, blocked = {}, False
        for side in ("L", "R"):
            key = f"{slot}_{side}"
            entry = old.get(key)
            path = entry.get("path") if isinstance(entry, dict) else None
            now = meshes.get(key)
            now_path = now.get("path", "") if isinstance(now, dict) else now
            on_standin = isinstance(path, str) and isinstance(now, dict) and now_path == path
            print(f"{key}: now -> " + ("stand-in" if on_standin else "missing" if now is None else
                                       "hero building" if str(now_path).startswith(HERO_ROOT) else f"other: {now_path}"))
            if not isinstance(path, str) or not path.startswith("/Game/") or "." not in path or path.startswith(HERO_ROOT):
                problems.append(f"{key}: the backup has no stand-in entry for it")
                blocked = True
            elif not os.path.isfile(asset_file(path)):
                problems.append(f"{key}: the stand-in mesh is missing: {path} (import the stand-ins in the editor first)")
                blocked = True
            elif on_standin:
                standin_keys.append(key)
            else:
                plan[key] = entry
        if blocked:
            if plan:
                problems.append(f"{slot}: not switched (the two halves are switched together or not at all)")
            continue
        for key, entry in plan.items():
            meshes[key] = entry
            changed.append(key)

    for problem in problems:
        print("PROBLEM:", problem)
    if check_only:
        if changed:
            print("check only:", ", ".join(changed), "would be pointed at the stand-ins")
        elif problems:
            print("check only: no slot would be changed")
        else:
            print(f"check only: nothing to change (all {len(standin_keys)} slots asked for are on their stand-ins)")
        return 1 if problems else 2 if changed else 0
    if changed:
        try:
            replace_file(GEN_MANIFEST, as_bytes(gen, layout))
        except (OSError, ValueError) as exc:
            raise Problem(f"could not write {GEN_MANIFEST} ({type(exc).__name__}: {exc}); the file is as it was")
    print("stand-ins restored for:", ", ".join(changed) or ("nothing" if problems else "nothing (already there)"))
    return 1 if problems else 0


def main():
    ap = Arguments(description="Put the procedural stand-ins back into the slots pk_dio_<cc>_L / _R.", allow_abbrev=False)
    ap.add_argument("ids", nargs="*", metavar="pk_dio_<cc>", help="the buildings to handle (default: all in the backup)")
    ap.add_argument("--check", action="store_true", help="only report where the slots point now; write nothing")
    a = ap.parse_intermixed_args()
    for stream in (sys.stdout, sys.stderr):
        if hasattr(stream, "reconfigure"):
            stream.reconfigure(errors="backslashreplace")      # a name this console cannot show must not stop the tool
    try:
        code = run(a.ids, a.check)
    except Problem as exc:
        print("PROBLEM:", exc, file=sys.stderr)
        code = 1
    sys.exit(code)


if __name__ == "__main__":
    main()
