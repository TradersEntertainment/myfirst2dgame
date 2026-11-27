#!/usr/bin/env python3
"""tree_complete.py - is every file the Unreal build needs in the COMMIT?

The owner's PC builds the commit, not this working tree. Round 8 broke three times on files that were
on disk here but not in git (a C2660 against a stale Core, st_world_hour.cpp missing at link time,
LNK2001 ASunturnPlayerController::EndPlay). This check lists the files the shell build and the
packaged game need, and fails if any of them is not in the chosen git revision (default HEAD).

What counts as "needed" (all relative to the repository root):
  1. every .cpp / .h / .cs under Sunturn/Source/  (UBT compiles every .cpp below the module folder)
  2. every quoted #include in those files that resolves to a project file (relative to the including
     file, then to the module folder Sunturn/Source/Sunturn/); a quoted include that starts with
     "Core/", "Shell/" or "st_" and resolves to nothing is a MISSING file (engine headers such as
     "CoreMinimal.h" resolve to nothing here and are ignored; "*.generated.h" is UHT output)
  3. Sunturn/Sunturn.uproject, Sunturn/Config/*.ini, Sunturn/*.bat
  4. Sunturn/Content/Python/** (the editor setup that imports the assets)
  5. Sunturn/Content/Sunturn/Data/** (staged loose next to the pak), except the generated files
     gen_manifest.json* (git-ignored) and version.json (written by tools/version.py before a cook)
  6. every Data file a .bat names: -SunturnProbeFile=<x> -> Data/<x>.json, -SunturnDemoReplay=<f> -> Data/<f>

    python3 tools/ci/tree_complete.py                 # working tree vs HEAD
    python3 tools/ci/tree_complete.py --rev HEAD~1    # vs another revision
    python3 tools/ci/tree_complete.py --root DIR --repo REPO
        # check the files in DIR (e.g. a git-archive extract, possibly with a planted file) against
        # REPO's revision: used by tools/ci/gate.sh --head [--plant]
    python3 tools/ci/tree_complete.py --selftest      # plants a virtual untracked file + include, must FAIL

Exit 0 when every needed file is in the revision, 1 when one is not (or an include is missing),
2 on usage / git errors. Files that are in the revision but modified on disk are listed as a
warning (make -C native snapshot-check refuses them before a PC round; this script does not).
Read-only: runs only `git ls-tree`, `git rev-parse` and `git diff --name-only`.
"""
import argparse
import os
import re
import subprocess
import sys

SOURCE_DIR = 'Sunturn/Source'
MODULE_DIR = 'Sunturn/Source/Sunturn'
DATA_DIR = 'Sunturn/Content/Sunturn/Data'
INCLUDE_RE = re.compile(r'^\s*#\s*include\s+"([^"]+)"', re.M)
PROJECT_PREFIXES = ('Core/', 'Shell/', 'st_')
BAT_PROBE_RE = re.compile(r'-SunturnProbeFile=([a-z0-9_]+)')
BAT_REPLAY_RE = re.compile(r'-SunturnDemoReplay=([A-Za-z0-9_.\-]+)')


def git(repo, *args):
    r = subprocess.run(['git', '-C', repo] + list(args), capture_output=True, text=True)
    if r.returncode != 0:
        raise RuntimeError('git %s: %s' % (' '.join(args), r.stderr.strip()))
    return r.stdout


def walk(root, rel_dir, exts=None):
    out = []
    base = os.path.join(root, rel_dir)
    if not os.path.isdir(base):
        return out
    for d, dirs, files in os.walk(base):
        dirs[:] = [x for x in dirs if x not in ('__pycache__',)]
        for f in files:
            if exts and not f.endswith(exts):
                continue
            if f.endswith('.pyc'):
                continue
            out.append(os.path.relpath(os.path.join(d, f), root).replace(os.sep, '/'))
    return out


def needed_files(root, virtual=None):
    """Returns (needed: dict path -> reason, missing_includes: list of (file, include))."""
    virtual = virtual or {}
    needed = {}
    missing = []

    def exists(rel):
        return rel in virtual or os.path.isfile(os.path.join(root, rel))

    def read(rel):
        if rel in virtual:
            return virtual[rel]
        with open(os.path.join(root, rel), encoding='utf-8', errors='replace') as fh:
            return fh.read()

    sources = walk(root, SOURCE_DIR, ('.cpp', '.h', '.cs', '.inl'))
    sources += [v for v in virtual if v.startswith(SOURCE_DIR + '/') and v not in sources]
    for s in sources:
        needed[s] = 'source (UBT compiles everything under the module)'
    for s in sources:
        if not s.endswith(('.cpp', '.h', '.inl')):
            continue
        for inc in INCLUDE_RE.findall(read(s)):
            if inc.endswith('.generated.h'):
                continue
            cands = [os.path.normpath(os.path.join(os.path.dirname(s), inc)).replace(os.sep, '/'),
                     os.path.normpath(os.path.join(MODULE_DIR, inc)).replace(os.sep, '/')]
            hit = next((c for c in cands if exists(c)), None)
            if hit:
                needed.setdefault(hit, 'included by %s' % s)
            elif inc.startswith(PROJECT_PREFIXES) or os.path.basename(inc).startswith('st_'):
                missing.append((s, inc))
    for rel in ['Sunturn/Sunturn.uproject']:
        if exists(rel):
            needed[rel] = 'project file'
        else:
            missing.append(('(project)', rel))
    for rel in walk(root, 'Sunturn/Config', ('.ini',)):
        needed[rel] = 'engine / game config'
    bats = [b for b in os.listdir(os.path.join(root, 'Sunturn')) if b.endswith('.bat')] \
        if os.path.isdir(os.path.join(root, 'Sunturn')) else []
    for b in bats:
        rel = 'Sunturn/' + b
        needed[rel] = 'owner\'s double-click helper'
        text = read(rel)
        for p in BAT_PROBE_RE.findall(text):
            dep = '%s/%s.json' % (DATA_DIR, p)
            if exists(dep):
                needed.setdefault(dep, 'named by %s' % rel)
            else:
                missing.append((rel, dep))
        for p in BAT_REPLAY_RE.findall(text):
            dep = '%s/%s' % (DATA_DIR, p)
            if exists(dep):
                needed.setdefault(dep, 'named by %s' % rel)
            else:
                missing.append((rel, dep))
    for rel in walk(root, 'Sunturn/Content/Python'):
        needed.setdefault(rel, 'editor setup (imports the assets)')
    for rel in walk(root, DATA_DIR):
        if os.path.basename(rel).startswith('gen_manifest.json') or os.path.basename(rel) == 'version.json':
            continue   # generated on the PC (setup / tools/version.py), never committed
        needed.setdefault(rel, 'game data (staged loose next to the pak)')
    return needed, missing


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    here = os.path.dirname(os.path.abspath(__file__))
    default_repo = os.path.normpath(os.path.join(here, '..', '..'))
    ap.add_argument('--repo', default=default_repo, help='git repository (default: this checkout)')
    ap.add_argument('--root', default=None, help='directory whose files are checked (default: --repo)')
    ap.add_argument('--rev', default='HEAD', help='revision the PC will build (default HEAD)')
    ap.add_argument('--selftest', action='store_true', help='plant a virtual untracked file; must fail')
    ap.add_argument('--quiet', action='store_true')
    a = ap.parse_args(argv)
    root = a.root or a.repo
    try:
        rev_short = git(a.repo, 'rev-parse', '--short', a.rev).strip()
        in_rev = set(git(a.repo, 'ls-tree', '-r', '--name-only', a.rev).split('\n'))
        modified = set()
        if os.path.realpath(root) == os.path.realpath(a.repo):
            modified = set(git(a.repo, 'diff', '--name-only', a.rev, '--').split('\n')) - {''}
    except RuntimeError as e:
        print('tree_complete: %s' % e)
        return 2

    virtual = {}
    if a.selftest:
        virtual = {
            MODULE_DIR + '/Shell/SunturnPlantedTest.h': '#pragma once\nint sunturn_planted();\n',
            MODULE_DIR + '/Shell/SunturnPlantedTest.cpp': '#include "Shell/SunturnPlantedTest.h"\n'
                                                          '#include "Core/st_planted_missing.h"\n'
                                                          'int sunturn_planted() { return 1; }\n',
        }
    needed, missing = needed_files(root, virtual)
    absent = sorted(p for p in needed if p not in in_rev)
    changed = sorted(p for p in needed if p in modified)

    if not a.quiet or absent or missing:
        print('tree_complete: %d files needed by the shell build and the packaged game; revision %s (%s)'
              % (len(needed), a.rev, rev_short))
    for p in absent:
        print('  NOT IN %s: %s   (%s)' % (a.rev, p, needed[p]))
    for f, inc in missing:
        print('  MISSING: %s names "%s", which exists nowhere in the tree' % (f, inc))
    if changed:
        print('  warning: %d needed file(s) are modified on disk since %s (the PC builds %s, not your edits):'
              % (len(changed), a.rev, a.rev))
        for p in changed[:20]:
            print('    modified: %s' % p)
        if len(changed) > 20:
            print('    ... and %d more' % (len(changed) - 20))
    ok = not absent and not missing
    if a.selftest:
        expect = {MODULE_DIR + '/Shell/SunturnPlantedTest.h', MODULE_DIR + '/Shell/SunturnPlantedTest.cpp'}
        caught = expect.issubset(set(absent)) and any(inc == 'Core/st_planted_missing.h' for _, inc in missing)
        print('tree_complete selftest: planted untracked .h/.cpp and a dangling include -> %s'
              % ('caught (check FAILED as it must)' if caught else 'NOT CAUGHT'))
        return 0 if caught else 1
    print('tree_complete: %s' % ('OK - every needed file is in %s' % a.rev if ok else
                                  'FAILED - commit the files above (or remove the reference) before a PC round'))
    return 0 if ok else 1


if __name__ == '__main__':
    sys.exit(main())
