#!/usr/bin/env python3
"""version.py - the build's version string, and the toolchain pin check.

QUALITY_BAR §10 T-4 ("version string everywhere"), technology-production B25, AD-59.

  python tools/version.py write [--repo R] [--out FILE] [--channel test]
      writes Sunturn/Content/Sunturn/Data/version.json before a cook (Paketle.bat calls this):
        {"version": "0.1.0", "hash": "4fe3a85", "dirty": false, "date": "2026-11-27",
         "string": "0.1.0+4fe3a85", "channel": "test", "label_tr": "...", "label_en": "..."}
      "version" is read from the VERSION line below (0.MINOR.PATCH until version 1). "dirty" is true when
      Sunturn/Source, Config or Content/Sunturn/Data differ from HEAD (then "string" ends in ".dirty":
      such a build must never leave the owner's PC). The date is the commit date of HEAD (UTC), not the
      clock, so the same commit always gives the same file.
  python tools/version.py print [--repo R]          prints the string only (for zip names)
  python tools/version.py toolchain-check [--repo R] [--report FILE]
      compares the pins in docs/TOOLCHAIN.md (the fenced block "toolchain-pins") with the newest
      docs/handoff/pc_runs/**/toolchain_reported.json (written by the PC helper each round). Exit 0 when
      every reported value matches its pin, or when nothing has been reported yet (prints "not reported
      yet"); exit 1 on any mismatch; 2 on a missing / unreadable pin block.

  python tools/version.py cook-check --manifest <Data/gen_manifest.json> --cooked <Saved/Cooked/Windows>
      after a cook (Paketle.bat runs it): every object path the shell loads by string - the entries of
      gen_manifest.json and the literal "/Game/..." / "/Engine/..." paths in Shell/*.cpp - must exist as a
      cooked .uasset. A string-loaded asset that nothing references is silently left out by the cooker
      (Epic: "assets that appear in the Content Browser, but not in the game level, won't be cooked").
      Exit 0 all cooked, 1 some missing, 2 usage.

Python 3.8+, standard library only. Read-only on git (rev-parse, log, status).
"""
import argparse
import glob
import json
import os
import re
import subprocess
import sys

VERSION = '0.1.0'          # bump MINOR at each milestone build the owner receives, PATCH for fixes
REL_OUT = 'Sunturn/Content/Sunturn/Data/version.json'
DIRTY_PATHS = ['Sunturn/Source', 'Sunturn/Config', 'Sunturn/Content/Sunturn/Data', 'Sunturn/Sunturn.uproject']


def repo_default():
    return os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))


def git(repo, *args):
    r = subprocess.run(['git', '-C', repo] + list(args), capture_output=True, text=True)
    return r.returncode, r.stdout.strip()


def info(repo):
    rc, h = git(repo, 'rev-parse', '--short=7', 'HEAD')
    if rc != 0:
        h = 'nogit'
    rc, d = git(repo, 'log', '-1', '--format=%cd', '--date=format-local:%Y-%m-%d', 'HEAD')
    if rc != 0 or not d:
        d = '0000-00-00'
    rc, st = git(repo, 'status', '--porcelain', '--untracked-files=no', '--', *DIRTY_PATHS)
    # version.json itself is generated: a stale copy must not make the tree "dirty"
    lines = [ln for ln in st.split('\n') if ln.strip() and not ln.rstrip().endswith('version.json')]
    dirty = bool(lines)
    s = '%s+%s%s' % (VERSION, h, '.dirty' if dirty else '')
    return {'version': VERSION, 'hash': h, 'dirty': dirty, 'date': d, 'string': s}


def cmd_write(a):
    v = info(a.repo)
    v['channel'] = a.channel
    v['label_tr'] = 'Gündöndü %s · deneme sürümü' % v['string'] if a.channel == 'test' else 'Gündöndü %s' % v['string']
    v['label_en'] = 'Gündöndü %s · test build' % v['string'] if a.channel == 'test' else 'Gündöndü %s' % v['string']
    out = a.out or os.path.join(a.repo, REL_OUT)
    tmp = out + '.tmp'
    with open(tmp, 'w', encoding='utf-8', newline='\n') as fh:
        json.dump(v, fh, ensure_ascii=False, indent=1, sort_keys=True)
        fh.write('\n')
    os.replace(tmp, out)
    print('version.py: %s -> %s' % (v['string'], out))
    if v['dirty']:
        print('version.py: WARNING the tree differs from HEAD: this build is ".dirty" and is for this PC only')
    return 0


def cmd_print(a):
    print(info(a.repo)['string'])
    return 0


PIN_BLOCK = re.compile(r'```toolchain-pins\s*\n(.*?)```', re.S)


def read_pins(repo):
    path = os.path.join(repo, 'docs', 'TOOLCHAIN.md')
    try:
        text = open(path, encoding='utf-8').read()
    except OSError:
        return None, 'docs/TOOLCHAIN.md not found'
    m = PIN_BLOCK.search(text)
    if not m:
        return None, 'no ```toolchain-pins block in docs/TOOLCHAIN.md'
    pins = {}
    for ln in m.group(1).split('\n'):
        ln = ln.split('#', 1)[0].strip()
        if not ln:
            continue
        if '=' not in ln:
            return None, 'bad pin line: %r' % ln
        k, v = ln.split('=', 1)
        pins[k.strip()] = v.strip()
    return pins, None


def cmd_toolchain(a):
    pins, err = read_pins(a.repo)
    if pins is None:
        print('toolchain-check: %s' % err)
        return 2
    reports = [a.report] if a.report else sorted(
        glob.glob(os.path.join(a.repo, 'docs', 'handoff', 'pc_runs', '**', 'toolchain_reported.json'), recursive=True),
        key=lambda p: os.path.getmtime(p))
    print('toolchain-check: %d pins (%s)' % (len(pins), ', '.join('%s=%s' % kv for kv in sorted(pins.items()))))
    if not reports:
        print('toolchain-check: not reported yet - the PC helper writes toolchain_reported.json in its next round '
              '(docs/handoff/briefs/m0_pc_round.md section 1). Nothing to compare: pass.')
        return 0
    rep_path = reports[-1]
    try:
        rep = json.load(open(rep_path, encoding='utf-8'))
    except (OSError, ValueError) as e:
        print('toolchain-check: cannot read %s: %s' % (rep_path, e))
        return 1
    bad = 0
    for k, want in sorted(pins.items()):
        if k not in rep:
            print('  %-24s pinned %-22s reported (absent)' % (k, want))
            continue
        got = str(rep[k])
        ok = got == want or (want.endswith('*') and got.startswith(want[:-1]))
        print('  %-24s pinned %-22s reported %-22s %s' % (k, want, got, 'ok' if ok else 'MISMATCH'))
        bad += 0 if ok else 1
    print('toolchain-check: %s (report %s)' % ('OK' if bad == 0 else '%d MISMATCH' % bad, os.path.relpath(rep_path, a.repo)))
    return 0 if bad == 0 else 1


SHELL_PATH_RE = re.compile(r'TEXT\("(/(?:Game|Engine)/[^"%]+)"\)')


def cook_targets(repo, manifest_path):
    """Every object path the shell loads by string: gen_manifest.json entries + literal paths in Shell/*.cpp."""
    targets = {}
    try:
        man = json.load(open(manifest_path, encoding='utf-8'))
    except (OSError, ValueError) as e:
        return None, 'cannot read %s: %s' % (manifest_path, e)
    for key in ('meshes', 'audio', 'enhancements'):
        for k, e in sorted((man.get(key) or {}).items()):
            if isinstance(e, dict) and e.get('path') and e.get('ok', True):
                targets[e['path']] = '%s %s' % (key, k)
    shell = os.path.join(repo, 'Sunturn', 'Source', 'Sunturn', 'Shell')
    for d, _, files in os.walk(shell):
        for f in files:
            if f.endswith('.cpp') and 'SkelTest' not in f:   # SunturnSkelTest is an experiment, not shipped behaviour
                for p in SHELL_PATH_RE.findall(open(os.path.join(d, f), encoding='utf-8', errors='replace').read()):
                    if '.' in p.rsplit('/', 1)[-1]:
                        targets.setdefault(p, 'literal in Shell/%s' % f)
    return targets, None


def cooked_file(cooked, project, obj_path):
    pkg = obj_path.split('.', 1)[0]                  # /Game/A/B.B -> /Game/A/B
    root, rest = pkg.lstrip('/').split('/', 1)
    base = os.path.join(cooked, project, 'Content') if root == 'Game' else os.path.join(cooked, 'Engine', 'Content')
    return os.path.join(base, *rest.split('/')) + '.uasset'


def cmd_cook_check(a):
    targets, err = cook_targets(a.repo, a.manifest)
    if targets is None:
        print('cook-check: %s' % err)
        return 2
    if not os.path.isdir(a.cooked):
        print('cook-check: cooked folder not found: %s (did the cook run? UE5 names it Saved/Cooked/Windows)' % a.cooked)
        return 2
    missing = [(p, why) for p, why in sorted(targets.items()) if not os.path.isfile(cooked_file(a.cooked, a.project, p))]
    print('cook-check: %d string-loaded paths (gen_manifest.json + Shell literals), %d missing from %s'
          % (len(targets), len(missing), a.cooked))
    for p, why in missing:
        print('  NOT COOKED: %s   (%s) -> add its folder to DirectoriesToAlwaysCook in Config/DefaultGame.ini' % (p, why))
    return 0 if not missing else 1


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest='cmd')
    c = sub.add_parser('cook-check')
    c.add_argument('--repo', default=repo_default())
    c.add_argument('--manifest', required=True, help='Content/Sunturn/Data/gen_manifest.json on the PC')
    c.add_argument('--cooked', required=True, help='Saved/Cooked/Windows')
    c.add_argument('--project', default='Sunturn')
    w = sub.add_parser('write')
    w.add_argument('--repo', default=repo_default())
    w.add_argument('--out', default=None)
    w.add_argument('--channel', default='test', choices=['test', 'release'])
    p = sub.add_parser('print')
    p.add_argument('--repo', default=repo_default())
    t = sub.add_parser('toolchain-check')
    t.add_argument('--repo', default=repo_default())
    t.add_argument('--report', default=None)
    a = ap.parse_args(argv)
    if a.cmd == 'write':
        return cmd_write(a)
    if a.cmd == 'print':
        return cmd_print(a)
    if a.cmd == 'toolchain-check':
        return cmd_toolchain(a)
    if a.cmd == 'cook-check':
        return cmd_cook_check(a)
    ap.print_help()
    return 2


if __name__ == '__main__':
    sys.exit(main())
