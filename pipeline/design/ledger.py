"""MORNINGS: generate the puzzle ledger and check the morning book's rules (G-5, AD-05).

    /opt/sunturn/venv/bin/python pipeline/design/ledger.py
    -> previews/design/puzzle_ledger.json, puzzle_ledger.md, novelty_curve.png, ledger_check.txt

Türkçe: Bulmaca defteri tasarım verisinden üretilir (sahne verisi geldiğinde bölüm dosyalarındaki 'ledger'
bloklarından). Denetimler: hiçbir hile ikiden fazla bulmacanın çekirdeği olamaz; her hanenin sabahı ayrı bir
'aha'dır; ardışık iki hanenin merkez fiili aynı olamaz; her perde daha önce görülmemiş bir etkileşim ekler;
son üçte biri öğle/gece yarısı, sahur ya da saat değişimi etkileşimi taşır. Kural ailesi (ör. R5.2) üçten çok
bulmacanın çekirdeğiyse uyarı verir.

Scene data first: if any chapter JSON under Sunturn/Content/Sunturn/Data/chapters carries a top-level "ledger"
list (format in docs/design/requests.md RQ-8), those rows replace the design rows with the same id.
"""
import glob
import json
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import common as C  # noqa: E402

LAST_THIRD_TAGS = ('noon', 'midnight', 'sleep', 'sahur', 'clock_change')


def scene_rows():
    rows = {}
    for p in glob.glob(os.path.join(C.REPO, 'Sunturn', 'Content', 'Sunturn', 'Data', 'chapters', '*.json')):
        try:
            d = json.load(open(p, encoding='utf-8'))
        except Exception:
            continue
        for r in d.get('ledger', []) if isinstance(d, dict) else []:
            r = dict(r)
            r['_source'] = os.path.relpath(p, C.REPO)
            rows[r['id']] = r
    return rows


def act_key(a):
    return {'P': 0, 'I': 1, 'II': 2, 'III': 3}[a]


def check(rep, rows, count_set):
    seq = sorted([r for r in rows if C.in_count(r, count_set)], key=lambda r: r['date'])
    rep.note('-- %s: %s --' % (count_set, ' > '.join(r['id'] for r in seq)))
    tricks = {}
    fams = {}
    for r in seq:
        tricks.setdefault(r['core_trick'], []).append(r['id'])
        fams.setdefault(r['rule_family'], []).append(r['id'])
    for t, ids in sorted(tricks.items()):
        if len(ids) > 2:
            rep.fail('%s: trick %s is the core of %d puzzles (%s)' % (count_set, t, len(ids), ', '.join(ids)))
    rep.ok('%s: no trick is the core of more than two puzzles (%d distinct tricks in %d puzzles)' % (
        count_set, len(tricks), len(seq))) if all(len(v) <= 2 for v in tricks.values()) else None
    for f, ids in sorted(fams.items()):
        if len(ids) > 3:
            rep.warn('%s: rule family %s carries %d puzzles (%s): different tricks, same rule' % (count_set, f, len(ids), ', '.join(ids)))
        elif len(ids) == 3:
            rep.note('  rule family %s carries 3 puzzles (%s): at the edge' % (f, ', '.join(ids)))
    # distinct aha per household
    hh = [r for r in seq if r['household'] not in ('town', 'prologue')]
    if len(set(r['core_trick'] for r in hh)) == len(hh):
        rep.ok('%s: every household morning has a distinct aha' % count_set)
    else:
        rep.fail('%s: two household mornings share an aha' % count_set)
    # consecutive centre verbs
    bad = [(a, b) for a, b in zip(seq, seq[1:]) if a['centre_verb'] == b['centre_verb']]
    if bad:
        for a, b in bad:
            rep.fail('%s: %s and %s share the centre verb "%s"' % (count_set, a['id'], b['id'], a['centre_verb']))
    else:
        rep.ok('%s: no two consecutive mornings share a centre verb' % count_set)
    # each act adds a never-seen interaction
    seen = set()
    for act in sorted(set(r['act'] for r in seq), key=act_key):
        new = set(r['new_interaction'] for r in seq if r['act'] == act) - seen
        (rep.ok if new else rep.fail)('%s: act %s adds %s' % (count_set, act, ', '.join(sorted(new)) if new else 'NOTHING new'))
        seen |= set(r['new_interaction'] for r in seq if r['act'] == act)
    last = [r for r in seq if r['act'] == 'III']
    hit = [r['id'] for r in last if any(t in r['new_interaction'] for t in LAST_THIRD_TAGS)]
    (rep.ok if hit else rep.fail)('%s: the last third carries a noon/midnight/sahur/clock-change interaction: %s' % (
        count_set, ', '.join(hit) if hit else 'none'))
    return seq


def draw_curve(seq_six, seq_eight, path):
    import plot
    series = []
    for seq, light, lab in ((seq_eight, True, 'eight'), (seq_six, False, 'six')):
        xs = list(range(1, len(seq) + 1))
        series.append({'name': lab + ': novelty', 'pts': list(zip(xs, [r['novelty'] for r in seq])),
                       'color': (170, 185, 210) if light else (58, 90, 140), 'width': 2 if light else 3})
        series.append({'name': lab + ': difficulty', 'pts': list(zip(xs, [r['difficulty'] for r in seq])),
                       'color': (225, 190, 170) if light else (176, 96, 58), 'width': 2 if light else 3})
    ann = [(i + 1, r['novelty'], r['id'] + ' ' + r['title_en']) for i, r in enumerate(seq_six)]
    plot.chart(path, 'Morning book: novelty and difficulty in order of play (design estimate [P])',
               'mornings in order of play (six-household build dark; eight light)', 'step 1-10',
               series, (0.5, max(len(seq_eight), len(seq_six)) + 0.5), (0, 10),
               xticks=list(range(1, max(len(seq_eight), len(seq_six)) + 1)), yticks=[0, 2, 4, 6, 8, 10], annotations=ann)


def main():
    data = C.load()
    rows = [dict(r) for r in data['mornings']]
    sc = scene_rows()
    for r in rows:
        if r['id'] in sc:
            r.update(sc[r['id']])
    rep = C.Report('MORNINGS — puzzle ledger')
    rep.note('scene-data ledger rows found: %d (design rows used for the rest)' % len(sc))
    six = check(rep, rows, 'six')
    eight = check(rep, rows, 'eight')
    out = C.ensure_out()
    fields = ['id', 'household', 'count', 'act', 'date', 'title_tr', 'title_en', 'trick_en', 'trick_tr', 'core_trick',
              'rule_family', 'rules', 'routine', 'twists', 'novelty', 'difficulty', 'centre_verb', 'new_interaction',
              'proof', 'designer', 'slice', 'breaks_loop']
    ledger = [{k: r.get(k) for k in fields} for r in sorted(rows, key=lambda r: r['date'])]
    json.dump({'_about': 'Generated by pipeline/design/ledger.py from pipeline/design/data/books.json (and chapter "ledger" blocks when they exist). Do not edit by hand.',
               'puzzles': ledger}, open(os.path.join(out, 'puzzle_ledger.json'), 'w', encoding='utf-8'), ensure_ascii=False, indent=1)
    md = ['# Puzzle ledger (generated; do not edit)', '',
          'Source: `pipeline/design/data/books.json` via `pipeline/design/ledger.py`. Count: core = built first; stretch = 7th/8th.', '',
          '| id | household | count | act | date | trick (one sentence) | rules | twists | novelty / diff. | centre verb | proof |',
          '|---|---|---|---|---|---|---|---|---|---|---|']
    for r in ledger:
        md.append('| %s | %s | %s | %s | %s | %s | %s | %s | %s / %s | %s | %s |' % (
            r['id'], r['household'], r['count'], r['act'], r['date'], r['trick_en'], ' '.join(r['rules']),
            r['twists'], r['novelty'], r['difficulty'], r['centre_verb'], r['proof']))
    md += ['', '## How each breaks entry A\'s loop (set an hour, watch a routine, find what is missing, carry an hour into shade)', '']
    for r in ledger:
        md.append('- **%s %s**: %s' % (r['id'], r['title_en'], r['breaks_loop']))
    open(os.path.join(out, 'puzzle_ledger.md'), 'w', encoding='utf-8').write('\n'.join(md) + '\n')
    draw_curve(six, eight, os.path.join(out, 'novelty_curve.png'))
    rep.note('wrote previews/design/puzzle_ledger.json, puzzle_ledger.md, novelty_curve.png')
    rep.write('ledger_check.txt')
    print(rep.text())
    return 1 if rep.fails else 0


if __name__ == '__main__':
    sys.exit(main())
