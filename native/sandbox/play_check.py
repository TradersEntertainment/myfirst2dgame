#!/usr/bin/env python3
"""The balance pass's play check (2026-12-01): every keeper and memory guardian against the reactive players of
build/st_play_check (native/sandbox/st_play_check.cpp), several seeds each, at the gear the chapter expects (keeper or
guardian n: staff n, vessel min(n, 4), shell 1, no charms). Prints one table row per fight kind and player, the numbers
of docs/handoff/reports/gameplay__PROGRESS.md "Balance with the owner's numbers" and "Balance, second iteration"
(--seed-from n plays seeds n .. n + seeds - 1: the second iteration's robustness check used 9 .. 32).

  make -C native play-check && python3 native/sandbox/play_check.py [--seeds 8] [--seed-from 1] [--only <id>]
                                         [--players a,b] [--sigma 2.0] [--data <dir>] [--scripts <dir>]

--scripts <dir> also writes each fight as a sandbox script (<id>_<player>_<seed>.txt) and replays it with
build/st_combat_sandbox, checking the replay ends on the player's own digest. Standard library only.
"""
import os
import re
import statistics
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
NATIVE = os.path.dirname(HERE)
BOT = os.path.join(NATIVE, 'build', 'st_play_check')
SANDBOX = os.path.join(NATIVE, 'build', 'st_combat_sandbox')

FIGHTS = [  # id, chapter (staff level; vessel min(n, 4))
    ('golge_bekcisi', 1), ('kizil_ruzgar', 2), ('can_golgesi', 3), ('cark_ustasi', 4), ('gundondunun_golgesi', 5),
    ('muhafiz_saatli', 1), ('muhafiz_kapadokya', 2), ('muhafiz_kyoto', 3), ('muhafiz_prag', 4), ('muhafiz_kuzey', 5),
]

LINE = re.compile(r'^(\S+) (\S+) seed (\d+) staff (\d+) vessel (\d+): (WON|LOST|TIMEOUT) at ([\d.]+) s, keeper ([\d.]+)/([\d.]+), '
                  r'flames lost (\d+) \(hurt (\d+), lowest (\d+)\), parries (\d+)/(\d+), kneels (\d+), dmg strike ([\d.]+) '
                  r'wave ([\d.]+) reflect ([\d.]+) other ([\d.]+) \(kneel ([\d.]+)\), waves (\d+), heals (\d+), dashes (\d+), '
                  r'jumps (\d+), digest (\w+)')


def play(fid, player, seed, staff, vessel, sigma, data, script):
    cmd = [BOT, fid, player, str(seed), '--staff', str(staff), '--vessel', str(vessel), '--sigma', str(sigma)]
    if data:
        cmd += ['--data', data]
    if script:
        cmd += ['--out', script]
    out = subprocess.run(cmd, capture_output=True, text=True).stdout.strip().splitlines()
    m = LINE.match(out[-1]) if out else None
    if not m:
        raise SystemExit('unreadable: %s' % out)
    g = m.groups()
    r = dict(outcome=g[5], t=float(g[6]), left=float(g[7]), lost=int(g[9]), lowest=int(g[11]), parries=int(g[12]),
             tries=int(g[13]), kneels=int(g[14]), dmg=float(g[15]) + float(g[16]) + float(g[17]) + float(g[18]),
             kneel=float(g[19]), heals=int(g[21]), digest=g[24])
    if script:
        cmd = [SANDBOX, script] + (['--data', data] if data else [])
        rep = subprocess.run(cmd, capture_output=True, text=True)
        tail = rep.stdout.strip().splitlines()[-1] if rep.stdout.strip() else ''
        r['replay'] = rep.returncode == 0 and tail == 'digest ' + r['digest']
    return r


def row(fid, player, staff, vessel, rs):
    won = [r for r in rs if r['outcome'] == 'WON']
    ts = sorted(r['t'] for r in won)
    s = '%-21s %-9s st %d ve %d | won %2d/%-2d' % (fid, player, staff, vessel, len(won), len(rs))
    s += ' | %5.1f - %5.1f s (median %5.1f)' % (ts[0], ts[-1], statistics.median(ts)) if ts else ' | %-30s' % '-'
    others = sorted(r['t'] for r in rs if r['outcome'] != 'WON')
    s += ' | lost at %4.1f - %4.1f s' % (others[0], others[-1]) if others else ' | %-21s' % ''
    s += ' | flames lost %.1f (lowest %.1f)' % (statistics.mean(r['lost'] for r in rs), statistics.mean(r['lowest'] for r in rs))
    s += ' | parries %d/%d' % (sum(r['parries'] for r in rs), sum(r['tries'] for r in rs))
    s += ' | kneels %.1f' % statistics.mean(r['kneels'] for r in rs)
    dm = sum(r['dmg'] for r in rs)
    s += ' | in kneels %3.0f%%' % (100.0 * sum(r['kneel'] for r in rs) / dm if dm > 0 else 0.0)
    s += ' | heals %.1f' % statistics.mean(r['heals'] for r in rs)
    if any('replay' in r for r in rs):
        s += ' | replays %s' % ('ok' if all(r.get('replay') for r in rs) else 'FAILED')
    return s


def main():
    a = sys.argv[1:]
    seeds = 8
    seed_from = 1
    only = None
    players = ['competent', 'naive', 'masher']
    sigma = 2.0
    data = ''
    scripts = ''
    i = 0
    while i < len(a):
        if a[i] == '--seeds': seeds = int(a[i + 1]); i += 2
        elif a[i] == '--seed-from': seed_from = int(a[i + 1]); i += 2
        elif a[i] == '--only': only = a[i + 1]; i += 2
        elif a[i] == '--players': players = a[i + 1].split(','); i += 2
        elif a[i] == '--sigma': sigma = float(a[i + 1]); i += 2
        elif a[i] == '--data': data = a[i + 1]; i += 2
        elif a[i] == '--scripts': scripts = a[i + 1]; i += 2
        else: raise SystemExit('unknown option ' + a[i])
    if scripts:
        os.makedirs(scripts, exist_ok=True)
    for fid, n in FIGHTS:
        if only and fid != only:
            continue
        staff, vessel = n, min(n, 4)
        for p in players:
            rs = []
            for seed in range(seed_from, seed_from + seeds):
                path = os.path.join(scripts, '%s_%s_%d.txt' % (fid, p, seed)) if scripts else ''
                rs.append(play(fid, p, seed, staff, vessel, sigma, data, path))
            print(row(fid, p, staff, vessel, rs), flush=True)


if __name__ == '__main__':
    main()
