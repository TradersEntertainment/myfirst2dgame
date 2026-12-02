#!/usr/bin/env python3
"""manifest_guard.py - after a run of the editor setup over named sets: did anything outside them change?

    python -I tools/manifest_guard.py --before <copy of gen_manifest.json taken before the run> --sets combatfx,props,foes,kit
        [--after <gen_manifest.json>]       default: Sunturn/Content/Sunturn/Data/gen_manifest.json
        [--source <SourceAssets/meshes>]    default: Sunturn/SourceAssets/meshes

Why (the PC's phase 1 round, 2026-12-02): a full run of the setup rewrote gen_manifest.json, dropped the townspeople's
entries and moved the hand-imported hero buildings, rooms, kits and creatures into Gen/Meshes, which is never cooked.
The setup now never does that (Content/Python/sunturn_setup/runner.py), and a PC round imports new pieces with a run of
named sets only: sunturn_setup.run_blocking(sets=[...]). This guard is the round's own proof, independent of the setup:
back up gen_manifest.json before the run, run this after it, and stop when it says DUR.

The named sets' ids are the names of the .glb files under <source>/<set>/ (a folder whose name starts with "_" or "."
is skipped, as the setup skips it). Every entry of "meshes", "audio", "skeletal" and "enhancements" whose id is not one
of them must be exactly the same before and after (present on both sides with equal values, or absent on both), and
"version" too. Entries of the named sets may be added, changed or removed (each is listed). "errors", "engine_version"
and "generated_at" may change (the errors' difference is listed).

Exit code: 0 = nothing outside the named sets changed; 2 = something did (each change is named; put the copy back);
1 = a file or the command line is wrong. Plain Python 3, no Unreal.
"""
import argparse
import json
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(HERE)
DEFAULT_AFTER = os.path.join(REPO, "Sunturn", "Content", "Sunturn", "Data", "gen_manifest.json")
DEFAULT_SOURCE = os.path.join(REPO, "Sunturn", "SourceAssets", "meshes")
SECTIONS = ("meshes", "audio", "skeletal", "enhancements")
SET_NAME = re.compile(r"^[a-z0-9][a-z0-9_]*$")       # the setup's own rule (config.SET_NAME_PATTERN)


class Problem(Exception):
    """A file or an argument that is wrong: exit code 1."""


class Arguments(argparse.ArgumentParser):
    """Exit code 1 for a wrong command line (2 means: something outside the named sets changed)."""

    def error(self, message):
        self.print_usage(sys.stderr)
        sys.stderr.write("manifest_guard: %s\n" % message)
        sys.exit(1)


def load(path):
    try:
        with open(path, "rb") as fh:
            data = json.loads(fh.read().decode("utf-8-sig"))
    except (OSError, ValueError) as exc:
        raise Problem("%s: %s" % (path, exc))
    if not isinstance(data, dict):
        raise Problem("%s: not a JSON object" % path)
    for section in SECTIONS:
        if not isinstance(data.get(section, {}), dict):
            raise Problem("%s: \"%s\" is not an object" % (path, section))
    return data


def set_names(text):
    names = sorted(set(n.strip() for n in text.split(",") if n.strip()))
    if not names:
        raise Problem("--sets is empty: name the sets of the run, e.g. --sets combatfx,props,foes,kit")
    bad = [n for n in names if not SET_NAME.match(n)]
    if bad:
        raise Problem("not a set folder name: %s" % ", ".join(bad))
    return names


def set_ids(source, names):
    """({asset id: set}, [notes]) from the .glb files under <source>/<set>/, "_" and "." folders skipped."""
    ids = {}
    notes = []
    for name in names:
        root = os.path.join(source, name)
        if not os.path.isdir(root):
            notes.append("set %s: no folder %s (none of its ids may change)" % (name, root))
            continue
        for folder, dirs, files in os.walk(root):
            dirs[:] = sorted(d for d in dirs if not d.startswith(("_", ".")))
            for f in sorted(files):
                if not f.startswith(".") and f.lower().endswith(".glb"):
                    ids.setdefault(f[:-4], name)
    return ids, notes


def _path_of(value):
    return value.get("path") if isinstance(value, dict) and isinstance(value.get("path"), str) else "-"


def compare(before, after, ids):
    """(inside, outside): the changed entries of the named sets, and every other change."""
    inside, outside = [], []
    if before.get("version") != after.get("version"):
        outside.append("version changed (%r -> %r)" % (before.get("version"), after.get("version")))
    for section in SECTIONS:
        b = before.get(section) or {}
        a = after.get(section) or {}
        for key in sorted(set(b) | set(a)):
            if (key in b) == (key in a) and b.get(key) == a.get(key):
                continue
            what = "added" if key not in b else "removed" if key not in a else "changed"
            line = "%s.%s %s (%s -> %s)" % (section, key, what, _path_of(b.get(key)), _path_of(a.get(key)))
            (inside if section == "meshes" and key in ids else outside).append(line)
    return inside, outside


def error_lines(before, after):
    b = [e for e in before.get("errors") or [] if isinstance(e, str)]
    a = [e for e in after.get("errors") or [] if isinstance(e, str)]
    return [e for e in b if e not in a], [e for e in a if e not in b]


def main(argv=None):
    ap = Arguments(description="After a run of the editor setup over named sets: did anything outside them change?")
    ap.add_argument("--before", required=True, help="the copy of gen_manifest.json taken before the run")
    ap.add_argument("--after", default=DEFAULT_AFTER, help="gen_manifest.json after the run (default: the project's)")
    ap.add_argument("--sets", required=True, help="the run's sets, separated by commas: combatfx,props,foes,kit")
    ap.add_argument("--source", default=DEFAULT_SOURCE, help="SourceAssets/meshes (default: the project's)")
    args = ap.parse_args(argv)
    try:
        names = set_names(args.sets)
        before = load(args.before)
        after = load(args.after)
    except Problem as exc:
        sys.stderr.write("manifest_guard: %s\n" % exc)
        return 1
    ids, notes = set_ids(args.source, names)
    inside, outside = compare(before, after, ids)
    gone, new = error_lines(before, after)
    print("sets %s: %d ids in %s" % (", ".join(names), len(ids), args.source))
    for note in notes:
        print(note)
    print("%d entries of the named sets changed%s" % (len(inside), ":" if inside else ""))
    for line in inside:
        print("  " + line)
    if gone or new:
        print("errors: %d line%s gone, %d new" % (len(gone), "" if len(gone) == 1 else "s", len(new)))
        for e in gone:
            print("  - " + e)
        for e in new:
            print("  + " + e)
    if outside:
        print("%d changes outside the named sets:" % len(outside))
        for line in outside:
            print("  " + line)
        print("DUR: adlandirilmis kumelerin disinda %d kayit degisti. Turu durdurun ve kopyayi geri koyun "
              "(%s -> %s). / STOP: %d entries outside the named sets changed; stop the round and put the copy back."
              % (len(outside), args.before, args.after, len(outside)))
        return 2
    print("TAMAM: adlandirilmis kumelerin disinda hicbir kayit degismedi. / OK: nothing outside the named sets changed.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
