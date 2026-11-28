"""RULE LOAD: every rule the player holds, the minute it is taught, and the active-rule curve (G-7, AD-10).

    /opt/sunturn/venv/bin/python pipeline/design/rule_load.py
    -> previews/design/rule_load.png, rule_load.csv, rule_load_check.txt

Türkçe: Oyuncunun aklında tuttuğu her kural, öğretildiği dakika ve (bir hane bütünleşince) emekliye ayrıldığı
dakika; 15 dakikalık dilimlerde etkin kural sayısı. Beşinci saatten (300. dakika) sonra yeni kural ancak
yönetmen imzasıyla olur. 'shown' (gösterilir, hiç istenmez) ve 'feel' (yalnız his) türleri yükten sayılmaz.
Zaman çizelgesi altı hanelik yapım sırasıdır [P]: dilimde ölçülen dakikalar gelince yeniden çizilir.
"""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import common as C  # noqa: E402
import plot  # noqa: E402

LOAD_KINDS = ('core', 'verb', 'mode', 'finale')
REASON_KINDS = ('core', 'verb', 'mode')   # what the player must reason with (not the hand's verbs, not the finale's one input)
CAP_MIN = 300
HELD_CAP = 20   # [P] reasoning rules held at once, counted as the player says them (merged families count once)


def reasoning_active(rules, t):
    fams = set()
    for r in active(rules, t, REASON_KINDS):
        if r.get('hand'):
            continue
        fams.add(r.get('family', r['id']))
    return fams


def active(rules, t, kinds):
    return [r for r in rules if r['kind'] in kinds and r['taught'] <= t and (r['retire'] is None or t < r['retire'])]


def main():
    data = C.load()
    rules = data['rules']
    tl = data['timeline_six']
    end = tl[-1]['end']
    rep = C.Report('RULE LOAD')
    # cap after hour five
    late = [r for r in rules if r['kind'] in LOAD_KINDS and r['taught'] >= CAP_MIN]
    for r in late:
        if r.get('signed_exception'):
            rep.ok('%s "%s" taught at %d min (after hour five): signed exception: %s' % (r['id'], r['name_en'], r['taught'], r['signed_exception']))
        else:
            rep.fail('%s "%s" taught at %d min, after hour five, without a signature' % (r['id'], r['name_en'], r['taught']))
    if not late:
        rep.ok('no rule taught after hour five')
    # never-required rules really are never required by a morning
    req = set()
    for m in data['mornings']:
        req |= set(m['rules'])
    for r in rules:
        if r.get('never_required') and r['id'] in req:
            rep.fail('%s is marked never-required but a morning lists it' % r['id'])
    # curve
    xs = list(range(0, end + 1, 15))
    rows = ['minute,core,verb,mode,finale,total,new_in_bin,reasoning_held']
    tot, core, verbs = [], [], []
    for t in xs:
        a = active(rules, t, LOAD_KINDS)
        n = {k: sum(1 for r in a if r['kind'] == k) for k in LOAD_KINDS}
        new = sum(1 for r in rules if r['kind'] in LOAD_KINDS and t - 15 < r['taught'] <= t)
        rows.append('%d,%d,%d,%d,%d,%d,%d' % (t, n['core'], n['verb'], n['mode'], n['finale'], len(a), new))
        tot.append((t, len(a)))
        core.append((t, n['core']))
        verbs.append((t, n['verb'] + n['mode']))
        rows[-1] += ',%d' % len(reasoning_active(rules, t))
    held = [(t, len(reasoning_active(rules, t))) for t in xs]
    hpeak = max(held, key=lambda p: p[1])
    over = [t for t, n in held if n > HELD_CAP]
    if over:
        rep.fail('reasoning rules held at once exceed the cap of %d at minutes %s (peak %d at %d)' % (
            HELD_CAP, ', '.join(str(t) for t in over), hpeak[1], hpeak[0]))
    else:
        rep.ok('reasoning rules held at once (hand verbs excluded, merged families once): peak %d at minute %d, cap %d' % (
            hpeak[1], hpeak[0], HELD_CAP))
    for fid, txt in sorted(data.get('families', {}).items()):
        rep.note('  family %s: %s' % (fid, txt))
    peak = max(tot, key=lambda p: p[1])
    rep.note('peak active rules: %d at minute %d; at the end: %d' % (peak[1], peak[0], tot[-1][1]))
    per_hour = {}
    for r in rules:
        if r['kind'] in LOAD_KINDS:
            per_hour.setdefault(r['taught'] // 60, []).append(r['id'])
    for h in sorted(per_hour):
        rep.note('hour %d: %d new (%s)' % (h + 1, len(per_hour[h]), ' '.join(per_hour[h])))
    # first hour is heavy by design: list it
    if len(per_hour.get(0, [])) > 14:
        rep.warn('hour 1 teaches %d rules: check D38 (one new idea per teaching space) in the slice playtest' % len(per_hour[0]))
    out = C.ensure_out()
    open(os.path.join(out, 'rule_load.csv'), 'w').write('\n'.join(rows) + '\n')
    bands = []
    shades = [(236, 232, 222), (226, 232, 238)]
    for i, seg in enumerate(tl):
        bands.append((seg['start'], seg['end'], seg['id'], shades[i % 2]))
    plot.chart(os.path.join(out, 'rule_load.png'),
               'Rules the player holds, by minute of a first play (six-household build, [P] minutes)',
               'minute of play (household segments shaded; red line = hour five, the cap on new rules; dashed = cap on rules held)', 'active rules',
               [{'name': 'all active', 'pts': tot, 'color': (40, 40, 40), 'step': True},
                {'name': 'core rules', 'pts': core, 'color': (58, 90, 140), 'step': True},
                {'name': "a household's verb or mode (retires when it is whole)", 'pts': verbs, 'color': (176, 96, 58), 'step': True},
                {'name': 'reasoning rules held at once (as the player says them)', 'pts': [(t, len(reasoning_active(rules, t))) for t in xs], 'color': (60, 140, 90), 'step': True, 'width': 4},
                {'name': 'cap on reasoning rules held (%d) [P]' % HELD_CAP, 'pts': [(0, HELD_CAP), (end, HELD_CAP)], 'color': (150, 196, 160), 'marker': False, 'width': 2, 'dash': True}],
               (0, end), (0, 36), xticks=[(m, '%d:%02d' % (m // 60, m % 60)) for m in range(0, end + 1, 30)],
               yticks=list(range(0, 37, 4)), bands=bands, vlines=[(CAP_MIN, 'hour five', (190, 40, 40))],
               size=(1300, 560))
    rep.note('wrote previews/design/rule_load.png and rule_load.csv')
    rep.write('rule_load_check.txt')
    print(rep.text())
    return 1 if rep.fails else 0


if __name__ == '__main__':
    sys.exit(main())
