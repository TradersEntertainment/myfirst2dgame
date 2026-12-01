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
      every pinned key is present in the report and matches, or when no report exists at all (prints
      "not reported yet"); exit 1 on any mismatch or any pinned key ABSENT from a report; 2 on a missing /
      unreadable pin block.
  python tools/version.py stage-texts --out <archive folder> [--repo R] [--edition maquette|friends]
      writes the player-facing OKU_BENI.txt (UTF-8 with BOM, CRLF, correct Turkish letters) and copies
      THIRD_PARTY.txt with the build's version stamped into its second line (Paketle.bat calls this:
      a .bat file is ASCII and cannot carry Turkish letters).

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
import struct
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
    # Untracked files count: a new uncommitted Shell .cpp or Data file goes into the cook (round 8's hazard).
    # Git-ignored files (gen_manifest.json, _big/) are not listed by status, so they add no false dirt.
    rc, st = git(repo, 'status', '--porcelain', '--untracked-files=all', '--', *DIRTY_PATHS)
    # version.json itself is generated: a stale copy (tracked or not) must not make the tree "dirty"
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
              '(docs/handoff/briefs/m0a_archive_pc_round.md section 1). Nothing to compare: pass.')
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
            print('  %-24s pinned %-22s reported (absent)          MISMATCH (key missing from the report)' % (k, want))
            bad += 1
            continue
        got = str(rep[k])
        ok = got == want or (want.endswith('*') and got.startswith(want[:-1]))
        print('  %-24s pinned %-22s reported %-22s %s' % (k, want, got, 'ok' if ok else 'MISMATCH'))
        bad += 0 if ok else 1
    print('toolchain-check: %s (report %s)' % ('OK' if bad == 0 else '%d MISMATCH' % bad, os.path.relpath(rep_path, a.repo)))
    return 0 if bad == 0 else 1


# The SmartScreen title on Turkish Windows 11 as quoted in m0_pc_round.md; the M0 round screenshots the real
# dialog (m0_smartscreen.jpg) and the director corrects this line if the wording differs.
SMARTSCREEN_TR = 'Windows bilgisayarınızı korudu'
SMARTSCREEN_EN = 'Windows protected your PC'
# The other dialog, the one PC round M0-F really saw on a file marked as downloaded ("Dosya Aç - Güvenlik Uyarısı").
PUBLISHER_TR = 'Yayımcı doğrulanamadı'
PUBLISHER_EN = 'The publisher could not be verified'
README_LINES = [
    'Gündöndü — deneme sürümü {ver}',
    '(Işık maketi: mekaniğin deneme düzeneği; oyunun görüntüsü değildir.)',
    '',
    'Başlatmak için: Sunturn.exe dosyasına çift tıklayın. Kapatmak için: Esc ya da Alt+F4.',
    'Windows «' + SMARTSCREEN_TR + '» derse: «Ek bilgi»ye, sonra «Yine de çalıştır»a tıklayın.',
    'Lütfen bu dosyayı kimseyle paylaşmayın.',
    '',
    'Gündöndü — test build {ver}',
    '(Light maquette: a test rig of the mechanic, not the look of the game.)',
    '',
    'To start: double-click Sunturn.exe. To quit: Esc or Alt+F4.',
    'If Windows says "' + SMARTSCREEN_EN + '": click "More info", then "Run anyway".',
    'Please do not share this file.',
    '',
    'Sürüm / version: {ver}',
]
THIRD_PARTY_POINTER = '<set when packaged>'

# The friends' edition (Paketle.bat MAQUETTE=2: the zip starts the feel lab). The owner sends this zip to
# friends himself, so it does not say "share with nobody". Three lines are [unv] until the packaging round
# has looked: the prerequisites installer's path, the keys as the packaged build has them, and where a
# session record lands in a Shipping build (the helper corrects them here if they differ).
# Checked in PC round M0-F (2026-11-28, UE 5.8.4): -prereqs stages vc_redist.x64.exe, not UEPrereqSetup_x64.exe
# (WinPlatform.Automation.cs:209 has that line commented out); J, K, E, Space and Esc answered in the packaged
# build (A / D, S and Shift were not driven by the test); session records land in
# %LOCALAPPDATA%\Sunturn\Saved\SunturnFeel_<date>.txt.
# The default keys (docs/handoff/briefs/keys_defaults.md, 2026-11-29): the keyboard lines show the one layout
# (W A S D and round it, the mouse); R held, Left Ctrl, W and the middle mouse button are [unv] until the keys PC round.
README_FRIENDS_LINES = [
    'Gündöndü — arkadaş denemesi {ver}',
    '(Hareket denemesi: koşma, zıplama, sırıkla vurma. Çok erken bir sürümdür; oyunun görüntüsü değildir.)',
    '',
    'Başlatmak için: zip dosyasını bir klasöre çıkarın, Sunturn.exe dosyasına çift tıklayın.',
    'Kapatmak için: Esc ya da Alt+F4.',
    'Windows «' + PUBLISHER_TR + '» derse «Çalıştır»a; «' + SMARTSCREEN_TR + '» derse «Ek bilgi»ye, sonra',
    '«Yine de çalıştır»a tıklayın (dosya imzasız olduğu için sorar). «Gerekli bileşenler kurulsun mu?» diye sorarsa «Evet» deyin.',
    'Hiç açılmazsa: Engine\\Extras\\Redist\\en-us klasöründeki vc_redist.x64.exe dosyasını bir kez çalıştırın.',
    'Gereken: Windows 10 ya da 11 (64 bit) ve DirectX 12 destekli bir ekran kartı.',
    '',
    'Klavye: A / D koş · Boşluk zıpla · sol tık vur · sağ tık kapa · koşarken S + sol tık (ya da Ctrl) sırıkla atla · Shift yürü · R\'ye uzun bas: başa dön',
    'Oyun kolu (oyunu açmadan önce takın): sol çubuk koş · A zıpla · X vur · LB başlık · çubuk aşağı · B başa dön',
    'Havadayken S + sol tık (ya da Ctrl): sırığı demire çakıp sıçrarsınız.',
    '',
    'Oynadıktan sonra bir cümle yazarsanız çok seviniriz: en çok ne hoşunuza gitti, nerede takıldınız?',
    'Lütfen bu dosyayı başkasına göndermeyin.',
    '',
    'Gündöndü — friends\' test {ver}',
    '(A movement test: running, jumping, striking with the pole. Very early; not the look of the game.)',
    '',
    'To start: extract the zip into a folder and double-click Sunturn.exe. To quit: Esc or Alt+F4.',
    'If Windows says "' + PUBLISHER_EN + '": click "Run". If it says "' + SMARTSCREEN_EN + '": click "More info",',
    'then "Run anyway" (it asks because the file is unsigned). If it asks to install required components, say Yes.',
    'If it does not start at all: run vc_redist.x64.exe once (folder Engine\\Extras\\Redist\\en-us).',
    'Needs: Windows 10 or 11 (64-bit) and a graphics card that supports DirectX 12.',
    '',
    'Keyboard: A / D run · Space jump · left click strike · right click cap · running, S + left click (or Ctrl) vault · Shift walk · hold R restart',
    'Gamepad (connect it before you start): left stick run · A jump · X strike · LB cap · stick down · B restart',
    'In the air, S + left click (or Ctrl): plant the pole on iron and spring off it.',
    '',
    'One sentence after you play would mean a lot: what did you like most, where did you get stuck?',
    'Please do not pass this file on.',
    '',
    'Sürüm / version: {ver}',
]
README_EDITIONS = {'maquette': README_LINES, 'friends': README_FRIENDS_LINES}


def cmd_stage_texts(a):
    ver = info(a.repo)['string']
    if not os.path.isdir(a.out):
        print('stage-texts: archive folder not found: %s' % a.out)
        return 2
    readme = os.path.join(a.out, 'OKU_BENI.txt')
    with open(readme, 'w', encoding='utf-8-sig', newline='\r\n') as fh:
        fh.write('\n'.join(ln.format(ver=ver) for ln in README_EDITIONS[a.edition]) + '\n')
    src = os.path.join(a.repo, 'THIRD_PARTY.txt')
    if os.path.isfile(src):
        text = open(src, encoding='utf-8').read()
        # our own to-do markers ([DOĞRULANACAK: ...] / [TO VERIFY: ...]) stay in the repository's file, not in a zip
        text = re.sub(r'(?m)^[ \t]*\[(?:DOĞRULANACAK|TO VERIFY|TO BE VERIFIED)[^\n]*\]?[ \t]*\n', '', text)
        if THIRD_PARTY_POINTER in text:
            text = text.replace(THIRD_PARTY_POINTER, ver, 1)
        else:
            text = text.rstrip('\n') + '\n\nsürüm / version: %s\n' % ver
        with open(os.path.join(a.out, 'THIRD_PARTY.txt'), 'w', encoding='utf-8-sig', newline='\r\n') as fh:
            fh.write(text)
    print('stage-texts: OKU_BENI.txt%s written to %s (version %s)'
          % (' and THIRD_PARTY.txt' if os.path.isfile(src) else ' (no THIRD_PARTY.txt in the repo)', a.out, ver))
    return 0


SHELL_PATH_RE = re.compile(r'TEXT\("(/(?:Game|Engine)/[^"%]+)"\)')


def cook_targets(repo, manifest_path):
    """Every object path the shell loads by string: gen_manifest.json entries + literal paths in Shell/*.cpp."""
    targets = {}
    try:
        man = json.load(open(manifest_path, encoding='utf-8'))
    except (OSError, ValueError) as e:
        return None, 'cannot read %s: %s' % (manifest_path, e)
    for key in ('meshes', 'audio', 'enhancements', 'skeletal'):   # skeletal: body stage 2 (the heroine's body)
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


# ---- what a UE 5.8 cook really holds (B-026) ----
# The 5.8 cook writes its packages to the local Zen store (Saved/Cooked/Windows/ue.projectstore is only a
# pointer), so no loose .uasset exists to test.  Two stdlib sources name the cooked packages instead: the
# staged container's directory index (<game>/Sunturn/Content/Paks/Sunturn-Windows.utoc, what actually ships),
# and the cook's own list Saved/Cooked/Windows/<project>/Metadata/ReferencedSet.txt.
UTOC_MAGIC = b'-==--==--==--==-'
UTOC_INVALID = 0xFFFFFFFF


def _read_fstring(buf, off):
    (n,) = struct.unpack_from('<i', buf, off)
    off += 4
    if n == 0:
        return '', off
    if n > 0:                                   # ANSI; the length counts the terminating null
        return buf[off:off + n - 1].decode('latin-1'), off + n
    n = -n                                      # UTF-16LE; the length counts the terminating null
    return buf[off:off + 2 * (n - 1)].decode('utf-16-le'), off + 2 * n


def _utoc_directory_index(idx):
    mount, o = _read_fstring(idx, 0)
    (nd,) = struct.unpack_from('<i', idx, o)
    o += 4
    dirs = [struct.unpack_from('<4I', idx, o + 16 * i) for i in range(nd)]   # name, first child, next sibling, first file
    o += 16 * nd
    (nf,) = struct.unpack_from('<i', idx, o)
    o += 4
    files = [struct.unpack_from('<3I', idx, o + 12 * i) for i in range(nf)]  # name, next file, toc entry
    o += 12 * nf
    (ns,) = struct.unpack_from('<i', idx, o)
    o += 4
    strings = []
    for _ in range(ns):
        s, o = _read_fstring(idx, o)
        strings.append(s)
    names = []
    stack = [(0, '')]
    while stack:
        d, prefix = stack.pop()
        name_i, first_child, _sibling, first_file = dirs[d]
        here = prefix + (strings[name_i] + '/' if name_i != UTOC_INVALID else '')
        f = first_file
        while f != UTOC_INVALID:
            fname, nxt, _entry = files[f]
            names.append(mount + here + strings[fname])
            f = nxt
        c = first_child
        while c != UTOC_INVALID:
            stack.append((c, here))
            c = dirs[c][2]
    return names


def utoc_packages(path, project):
    """Lower-case package paths (/game/..., /engine/...) of every .uasset / .umap in an IoStore .utoc."""
    buf = open(path, 'rb').read()
    if buf[:16] != UTOC_MAGIC:
        raise ValueError('not an IoStore table of contents')
    version = buf[16]
    (hdr, entries, blocks, block_size, methods, method_len, _bs, dir_size, _parts) = struct.unpack_from('<9I', buf, 20)
    flags = buf[80]
    (seeds,) = struct.unpack_from('<I', buf, 84)
    (no_hash,) = struct.unpack_from('<I', buf, 96)
    if not flags & 0x08:
        raise ValueError('the container has no directory index')
    if flags & 0x02:
        raise ValueError('the directory index is encrypted')
    off = hdr + entries * 12 + entries * 10
    if version >= 4:
        off += seeds * 4
    if version >= 5:
        off += no_hash * 4
    off += blocks * block_size + methods * method_len
    if flags & 0x04:                            # signed: the hashes sit before the index
        (hs,) = struct.unpack_from('<i', buf, off)
        off += 4 + 2 * hs + blocks * 20
    out = set()
    for name in _utoc_directory_index(buf[off:off + dir_size]):
        p = name.replace('\\', '/')
        while p.startswith('../'):
            p = p[3:]
        if not (p.endswith('.uasset') or p.endswith('.umap')):
            continue
        stem = p.rsplit('.', 1)[0]
        if stem.startswith(project + '/Content/'):
            out.add(('/Game/' + stem[len(project) + 9:]).lower())
        elif stem.startswith('Engine/Content/'):
            out.add(('/Engine/' + stem[len('Engine/Content/'):]).lower())
        else:
            m = re.match(r'(?:Engine|%s)/Plugins/(?:.*/)?([^/]+)/Content/(.*)$' % re.escape(project), stem)
            if m:
                out.add(('/%s/%s' % (m.group(1), m.group(2))).lower())
    return out


def referenced_set_packages(cooked, project):
    path = os.path.join(cooked, project, 'Metadata', 'ReferencedSet.txt')
    out = set()
    with open(path, encoding='utf-8') as fh:
        for line in fh:
            line = line.strip()
            if line and not line.startswith('#'):
                out.add(line.lower())
    return path, out


def never_cooked_folders(repo):
    """The DirectoriesToNeverCook paths of Config/DefaultGame.ini: what is left out of a cook on purpose."""
    ini = os.path.join(repo, 'Sunturn', 'Config', 'DefaultGame.ini')
    try:
        text = open(ini, encoding='utf-8', errors='replace').read()
    except OSError:
        return []
    return [p.rstrip('/') + '/' for p in re.findall(r'^\+DirectoriesToNeverCook=\(Path="([^"]+)"\)', text, re.M)]


def cmd_cook_check(a):
    targets, err = cook_targets(a.repo, a.manifest)
    if targets is None:
        print('cook-check: %s' % err)
        return 2
    cooked = None
    source = None
    if a.utoc and os.path.isfile(a.utoc):
        try:
            cooked = utoc_packages(a.utoc, a.project)
            source = 'the shipped container %s' % a.utoc
        except (OSError, ValueError, struct.error, IndexError) as e:
            print('cook-check: cannot read %s (%s); trying the cook\'s own list' % (a.utoc, e))
    if cooked is None and os.path.isdir(a.cooked):
        try:
            path, cooked = referenced_set_packages(a.cooked, a.project)
            source = 'the cook\'s list %s' % path
        except OSError:
            cooked = None
    if cooked is None:
        if not os.path.isdir(a.cooked):
            print('cook-check: cooked folder not found: %s (did the cook run? UE5 names it Saved/Cooked/Windows)' % a.cooked)
            return 2
        # an older engine's loose cook: one .uasset per package
        missing = [(p, why) for p, why in sorted(targets.items()) if not os.path.isfile(cooked_file(a.cooked, a.project, p))]
        source = 'loose files under %s' % a.cooked
    else:
        missing = [(p, why) for p, why in sorted(targets.items()) if p.split('.', 1)[0].lower() not in cooked]
    left_out = never_cooked_folders(a.repo)
    by_design = [(p, why) for p, why in missing if any(p.startswith(f) for f in left_out)]
    missing = [(p, why) for p, why in missing if not any(p.startswith(f) for f in left_out)]
    print('cook-check: %d string-loaded paths (gen_manifest.json + Shell literals), %d missing, read from %s'
          % (len(targets), len(missing), source))
    if by_design:
        print('cook-check: %d more are in a folder Config/DefaultGame.ini never cooks (%s): not used by the game, by design'
              % (len(by_design), ', '.join(left_out)))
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
    c.add_argument('--utoc', default=None,
                   help='the staged container, <game>/Sunturn/Content/Paks/Sunturn-Windows.utoc (UE 5.8 cooks to Zen)')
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
    st = sub.add_parser('stage-texts')
    st.add_argument('--repo', default=repo_default())
    st.add_argument('--out', required=True, help='the archive folder that becomes the zip')
    st.add_argument('--edition', default='maquette', choices=sorted(README_EDITIONS),
                    help='which read-me: the light maquette (default) or the friends\' feel lab zip')
    a = ap.parse_args(argv)
    if a.cmd == 'write':
        return cmd_write(a)
    if a.cmd == 'print':
        return cmd_print(a)
    if a.cmd == 'toolchain-check':
        return cmd_toolchain(a)
    if a.cmd == 'stage-texts':
        return cmd_stage_texts(a)
    if a.cmd == 'cook-check':
        return cmd_cook_check(a)
    ap.print_help()
    return 2


if __name__ == '__main__':
    sys.exit(main())
