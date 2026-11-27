#!/usr/bin/env python3
"""validate_data.py - the one command that checks the game data (M1).

Runs, in order:
  1. the JSON schemas of pipeline/schemas/ over every data file (shape: keys, types, enums;
     native/tools/validate_schemas.py, needs the jsonschema module of /opt/sunturn/venv);
  2. the core's own loader and validator through native/build/st_validate_data (built with make if
     it is missing or older than its sources): strict loading with file:line:col messages, the
     structural softlock proof (reachability, items, gates, completion) and the hour-light
     obligations V1..V18 of docs/DATA_FORMATS.md 6.2.

The schemas are a quick first net; the native validator is the authority (it is the code the game
runs). D1..D5 (solve, soak, save/load) are st_sim's, not this script's.

    /opt/sunturn/venv/bin/python pipeline/validate_data.py                 # everything
    python3 pipeline/validate_data.py --chapter sandbox --chapter calibration
    python3 pipeline/validate_data.py --file native/tests/fixtures/validate/v07_fail.json --no-schemas
    python3 pipeline/validate_data.py --json                                 # machine-readable summary

Exit codes: 0 no errors, 1 errors, 2 usage / build / I/O problems.
"""
import argparse
import json
import os
import subprocess
import sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
NATIVE = os.path.join(ROOT, "native")
TOOL = os.path.join(NATIVE, "build", "st_validate_data")
DEFAULT_DATA = os.path.join(ROOT, "Sunturn", "Content", "Sunturn", "Data")
CORE = os.path.join(ROOT, "Sunturn", "Source", "Sunturn", "Core")


def newest_source_mtime():
    newest = 0.0
    for d in (CORE, os.path.join(NATIVE, "tools")):
        for name in os.listdir(d):
            if name.endswith((".cpp", ".h")):
                newest = max(newest, os.path.getmtime(os.path.join(d, name)))
    return newest


def build_tool(quiet):
    if os.path.exists(TOOL) and os.path.getmtime(TOOL) >= newest_source_mtime():
        return True
    if not quiet:
        print("validate_data: building native/build/st_validate_data ...", file=sys.stderr)
    r = subprocess.run(["make", "-C", NATIVE, "JOBS=2", "build/st_validate_data"], capture_output=True, text=True)
    if r.returncode != 0:
        print(r.stdout[-4000:] + r.stderr[-4000:], file=sys.stderr)
        print("validate_data: could not build the native validator", file=sys.stderr)
        return False
    return True


def run_schemas(data, quiet):
    script = os.path.join(NATIVE, "tools", "validate_schemas.py")
    r = subprocess.run([sys.executable, script, data], capture_output=True, text=True)
    if r.returncode == 2:
        return None, r.stdout.strip() or r.stderr.strip()
    lines = [l for l in r.stdout.splitlines() if l.strip()]
    problems = [l for l in lines if not l.startswith("ok  ")]
    if not quiet:
        for l in problems:
            print("SCHEMA " + l)
    return r.returncode == 0, "%d file(s), %d problem line(s)" % (sum(1 for l in lines if l.startswith(("ok  ", "FAIL"))), len(problems))


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--data", default=DEFAULT_DATA, help="the data root (Content/Sunturn/Data)")
    ap.add_argument("--chapter", action="append", default=[], help="validate only this chapter id (repeatable)")
    ap.add_argument("--file", action="append", default=[], help="validate a chapter file outside the data root")
    ap.add_argument("--no-schemas", action="store_true", help="skip the JSON schema pass")
    ap.add_argument("--no-build", action="store_true", help="never run make (fail if the tool is missing)")
    ap.add_argument("--json", action="store_true", help="print one JSON summary instead of text")
    ap.add_argument("--quiet", action="store_true", help="errors and the summary only (no warnings)")
    a = ap.parse_args()

    if not os.path.isdir(a.data):
        print("validate_data: no data directory " + a.data, file=sys.stderr)
        return 2
    summary = {"schemas": None, "native": None}
    ok = True
    if not a.no_schemas:
        res, text = run_schemas(a.data, a.quiet or a.json)
        summary["schemas"] = {"ok": res, "summary": text}
        if res is None:
            if not a.json:
                print("validate_data: schema pass skipped: " + text)
        elif not res:
            ok = False
    if a.no_build:
        if not os.path.exists(TOOL):
            print("validate_data: native/build/st_validate_data is missing (run make -C native)", file=sys.stderr)
            return 2
    elif not build_tool(a.quiet or a.json):
        return 2
    cmd = [TOOL, "--data", a.data, "--json"]
    for c in a.chapter:
        cmd += ["--chapter", c]
    for f in a.file:
        cmd += ["--file", f]
    if not a.chapter and not a.file:
        cmd.append("--all")
    r = subprocess.run(cmd, capture_output=True, text=True)
    if r.returncode == 2 and not r.stdout.strip():
        print(r.stderr, file=sys.stderr)
        return 2
    try:
        report = json.loads(r.stdout)
    except json.JSONDecodeError:
        print("validate_data: the native validator printed no JSON:\n" + r.stdout[-2000:] + r.stderr[-2000:], file=sys.stderr)
        return 2
    summary["native"] = report
    if report.get("errors", 0) > 0:
        ok = False
    if a.json:
        summary["ok"] = ok
        print(json.dumps(summary, indent=1))
    else:
        for f in report["files"]:
            for e in f["errors"]:
                print("ERROR " + e)
            if not a.quiet:
                for w in f["warnings"]:
                    print("WARN  " + w)
            print("%-40s %d error(s), %d warning(s)" % (f["file"], len(f["errors"]), len(f["warnings"])))
        sch = summary["schemas"]
        print("schemas: %s" % ("skipped" if sch is None or sch["ok"] is None else ("ok" if sch["ok"] else "FAILED") + " (" + sch["summary"] + ")"))
        print("native : %d file(s), %d error(s), %d warning(s)" % (len(report["files"]), report["errors"], report["warnings"]))
        print("RESULT: " + ("ok" if ok else "ERRORS"))
    return 0 if ok else (2 if r.returncode == 2 else 1)


if __name__ == "__main__":
    sys.exit(main())
