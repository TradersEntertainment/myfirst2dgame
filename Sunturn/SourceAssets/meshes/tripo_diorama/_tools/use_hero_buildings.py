"""Point the slots pk_dio_<cc>_L / _R at the generated hero buildings again (the counterpart of restore_standins.py).

    python -I use_hero_buildings.py [pk_dio_kap pk_dio_prg ...]      (no ids = all five)
    python -I use_hero_buildings.py --check [pk_dio_kap ...]         (only report where the slots point now)

Exit code: 0 = every slot asked for is on its hero building, 2 = --check found at least one that is not,
1 = a problem. A wrong command line is a problem too: an option this tool does not know is refused before
anything is read, so a mistyped --check never writes.

Plain Python, no Unreal: it only rewrites meshes.<slot>_L / _R in Content/Sunturn/Data/gen_manifest.json
from ..\\manifest.json (buildings.<id>.ue, written by collect_ue.py after the import), and takes the lines
"mesh id 'pk_dio_<cc>_L' appears twice (...); second one ignored" of those slots out of "errors" (the editor
setup leaves them there, and the game then reports import errors at every start). Everything else in the file
keeps its bytes: key order, two-space layout, line ends and the end of the last line are written as found.
The two halves of a building are switched together or not at all, and a slot that is already on its hero
building is left as it is.

When it is needed: the project's own editor setup (Content/Python/sunturn_setup, started by every normal editor
start unless SUNTURN_SETUP_DISABLE=1 is set) rebuilds gen_manifest.json from the files under SourceAssets/meshes.
It takes an id from the first file with that name, and kit_scenery/pk_dio_<cc>_L.glb (the procedural stand-in)
comes before this folder, so after such a run the slots show the stand-ins again. The generated meshes themselves
stay in /Game/Sunturn/Gen/TripoDiorama; this script only points the slots back. Close Unreal first: the game
reads the manifest at start, and a running editor setup may write the file again.

The same editor start also moves the other hand-imported scenery (the rooms pk_dio_<cc>_in, the light bridge,
the kits) from /Game/Sunturn/Gen/Kit to plain imports. This tool does not undo that: after its report it compares
the file with the newest _work/gen_manifest_full_backup_*.json and only lists those ids.
"""
import argparse
import glob
import json
import math
import os
import re
import sys
import textwrap
import time

HERE = os.path.dirname(os.path.abspath(__file__))
ROUND = os.path.dirname(HERE)
MANIFEST = os.path.join(ROUND, "manifest.json")
PROJECT = os.path.normpath(os.path.join(ROUND, "..", "..", ".."))
GEN_MANIFEST = os.path.join(PROJECT, "Content", "Sunturn", "Data", "gen_manifest.json")
FULL_BACKUPS = os.path.join(glob.escape(os.path.join(ROUND, "_work")), "gen_manifest_full_backup_*.json")
# Another helper's Unreal import scripts, kept beside the repository; this tool only names them in a message.
SCENERY_IMPORT = os.path.join(os.path.dirname(PROJECT), ".render-scratch", "import_scenery_plus.py")
KIT_ROOT = "/Game/Sunturn/Gen/Kit/"
# The line the editor setup (sunturn_setup/scan.py) puts into "errors" for an id it finds in two folders.
TWICE = re.compile(r"^mesh id '([^']+)' appears twice \(.*\); second one ignored$")
BOM = b"\xef\xbb\xbf"


class Problem(Exception):
    """Something that ends the run with exit code 1 before anything is written."""


class Arguments(argparse.ArgumentParser):
    """Exit code 1 for a wrong command line: 2 is taken (--check: a slot is not on its hero building)."""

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


def finite(value):
    return isinstance(value, (int, float)) and not isinstance(value, bool) and math.isfinite(value)


def record_of(building, side):
    """(entry, problem) for one half: the gen_manifest.json entry made from manifest.json's Unreal record, and
    why it must not be used (None when it is fine). entry is None when there is no record at all."""
    ue_block = building.get("ue") if isinstance(building, dict) else None
    ue = ue_block.get(side) if isinstance(ue_block, dict) else None
    path = ue.get("path") if isinstance(ue, dict) else None
    if not isinstance(path, str) or not path.startswith("/Game/") or "." not in path:
        return None, "manifest.json has no Unreal entry (run the import first, then collect_ue.py)"
    entry = {"path": path, "slots": ue.get("slots"), "bounds_cm": ue.get("bounds_cm")}
    if not os.path.isfile(asset_file(path)):
        return entry, f"the imported mesh is missing: {path} (run the import again)"
    if not isinstance(entry["slots"], list) or not all(isinstance(s, str) for s in entry["slots"]):
        return entry, "manifest.json's material slots for it are not a list of names (run collect_ue.py)"
    bounds = entry["bounds_cm"]
    if not isinstance(bounds, list) or len(bounds) != 6 or not all(finite(v) for v in bounds):
        return entry, "manifest.json's bounds_cm for it are not six finite numbers (run collect_ue.py)"
    return entry, None


def twice_id(line):
    """The mesh id of an "appears twice" line of the editor setup, else None."""
    m = TWICE.match(line) if isinstance(line, str) else None
    return m.group(1) if m else None


def report_other_scenery(meshes, slot_keys):
    """Print (never change) the other mesh ids that have left /Game/Sunturn/Gen/Kit/ since the newest full backup."""
    backups = sorted(glob.glob(FULL_BACKUPS), key=os.path.basename)     # the name carries the date and time
    if not backups:
        print("other scenery: not compared (no _work/gen_manifest_full_backup_*.json)")
        return
    name = "_work/" + os.path.basename(backups[-1])
    try:
        with open(backups[-1], "r", encoding="utf-8-sig") as fh:
            old = json.load(fh)["meshes"]
        kit = sorted(k for k, v in old.items()
                     if k not in slot_keys and isinstance(v, dict) and str(v.get("path", "")).startswith(KIT_ROOT))
    except (OSError, ValueError, KeyError, TypeError, AttributeError) as exc:
        print(f"other scenery: not compared ({name} cannot be used: {type(exc).__name__}: {exc})")
        return
    moved = {}
    for key in kit:
        now = meshes.get(key)
        path = str(now.get("path", "")) if isinstance(now, dict) else ""
        if not path.startswith(KIT_ROOT):
            where = "no entry now" if now is None else "now under " + "/".join(path.split("/")[:5]) + "/"
            moved.setdefault(where, []).append(key)
    if not moved:
        print(f"other scenery: all {len(kit)} other mesh ids that were under {KIT_ROOT} in {name} are still there")
        return
    print(f"other scenery (only reported, never changed by this tool): {sum(len(v) for v in moved.values())} of the "
          f"{len(kit)} other mesh ids that were under {KIT_ROOT} in {name} are somewhere else now:")
    for where in sorted(moved):
        print(f"  {where} ({len(moved[where])}):")
        print(textwrap.fill(", ".join(moved[where]), width=116, initial_indent="    ", subsequent_indent="    ",
                            break_long_words=False, break_on_hyphens=False))
    print(f"  they come back only with the other helper's import scripts, run in the editor: {SCENERY_IMPORT} and its siblings")


def run(ids, check_only):
    try:
        with open(MANIFEST, "r", encoding="utf-8-sig") as fh:
            buildings = json.load(fh)["buildings"]
        if not isinstance(buildings, dict):
            raise TypeError('"buildings" is not an object')
    except (OSError, ValueError, KeyError, TypeError) as exc:
        raise Problem(f"cannot read the buildings from {MANIFEST} ({type(exc).__name__}: {exc})")
    try:
        gen, layout, raw = read_keeping_layout(GEN_MANIFEST)
        meshes = gen["meshes"]
        if not isinstance(meshes, dict):
            raise TypeError('"meshes" is not an object')
        same_layout = as_bytes(gen, layout) == raw
    except (OSError, ValueError, KeyError, TypeError) as exc:
        raise Problem(f"cannot use {GEN_MANIFEST} ({type(exc).__name__}: {exc})")
    wanted = list(dict.fromkeys(ids)) or sorted(buildings)
    unknown = [w for w in wanted if w not in buildings]
    if unknown:
        raise Problem("not a building of this round: " + ", ".join(unknown) + " (the round has: " + ", ".join(sorted(buildings)) + ")")
    if not same_layout:
        print("NOTE: gen_manifest.json is not in the plain two-space layout this tool writes; a write lays the whole "
              "file out again (same content)")

    changed, notes, problems = [], [], []
    hero_keys = set()               # the slots that are on their hero building once this run is done
    for bid in wanted:
        b = buildings[bid]
        slot = b.get("slot", bid) if isinstance(b, dict) else bid
        plan, blocked = {}, False
        for side in ("L", "R"):
            key = f"{slot}_{side}"
            entry, why = record_of(b, side)
            now = meshes.get(key)
            now_path = now.get("path", "") if isinstance(now, dict) else now
            on_hero = entry is not None and isinstance(now, dict) and now_path == entry["path"]
            print(f"{key}: now -> " + ("hero building" if on_hero else "missing" if now is None else f"other: {now_path}"))
            if why:
                problems.append(f"{key}: {why}")
                blocked = True
            elif on_hero:
                hero_keys.add(key)
                if now != entry:
                    notes.append(f"{key}: is on its hero building, but the rest of its entry (slots, bounds_cm) differs from "
                                 "manifest.json's record; left as it is (collect_ue.py after an import brings the record up to date)")
            else:
                plan[key] = entry
        if blocked:
            if plan:
                problems.append(f"{slot}: not switched (the two halves are switched together or not at all)")
            continue
        for key, entry in plan.items():
            meshes[key] = entry
            changed.append(key)
            hero_keys.add(key)

    # The editor setup's "appears twice" lines of those slots say "second one ignored", which is no longer so.
    errors = gen.get("errors")
    stale = 0
    if isinstance(errors, list):
        gen["errors"] = [line for line in errors if twice_id(line) not in hero_keys]
        stale = len(errors) - len(gen["errors"])

    for note in notes:
        print("NOTE:", note)
    for problem in problems:
        print("PROBLEM:", problem)
    if check_only:
        if changed:
            print("check only:", ", ".join(changed), "would be pointed at the hero buildings")
        elif problems:
            print("check only: no slot would be changed")
        elif stale:
            print(f"check only: no slot to change (all {len(hero_keys)} slots asked for are on their hero buildings)")
        else:
            print(f"check only: nothing to change (all {len(hero_keys)} slots asked for are on their hero buildings)")
        if isinstance(errors, list):
            print(f"errors: {stale} 'appears twice' line(s) of these slots" +
                  (" would be removed by a run without --check (the game reports each as an import error)" if stale else "") +
                  f"; {len(errors) - stale} other line(s)")
        code = 1 if problems else 2 if changed else 0
    else:
        if changed or stale:
            try:
                replace_file(GEN_MANIFEST, as_bytes(gen, layout))
            except (OSError, ValueError) as exc:
                raise Problem(f"could not write {GEN_MANIFEST} ({type(exc).__name__}: {exc}); the file is as it was")
        print("pointed at the hero buildings:", ", ".join(changed) or ("nothing" if problems else "nothing (already there)"))
        if isinstance(errors, list):
            print(f"errors: removed {stale} 'appears twice' line(s) of these slots; {len(errors) - stale} line(s) left")
        code = 1 if problems else 0
    report_other_scenery(meshes, {f"{b.get('slot', bid) if isinstance(b, dict) else bid}_{side}"
                                  for bid, b in buildings.items() for side in ("L", "R")})
    return code


def main():
    ap = Arguments(description="Point the slots pk_dio_<cc>_L / _R at the generated hero buildings again.", allow_abbrev=False)
    ap.add_argument("ids", nargs="*", metavar="pk_dio_<cc>", help="the buildings to handle (default: all of the round)")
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
