"""EVENINGS check: the escalation map (G-4, AD-04) and the transit cap (G-8, AD-07) on paper.

    /opt/sunturn/venv/bin/python pipeline/design/evenings_check.py    # writes previews/design/evenings_check.txt

Türkçe: Akşam haritası için: ardışık iki akşam aynı merkez baskıyı paylaşamaz; her perde daha önce görülmemiş
en az bir birleşim ekler; her akşamın bir fiil testi vardır; set parçası 60-150 s, şerit 20-40 s (ACTION §7.5);
öğretilen ya da ilk karşılaşılan akşam olayı yerel gün batımından sonradır (V34, gerçek gökyüzü); refakat
yürüyüşü 1,6 m/s ile kesintisiz 30 s'yi geçmez, geçerse arada karar ya da yazılmış bakış anı vardır (G-8).
Altı hane (çekirdek + kasaba) ve sekiz hane (+ esneme) ayrı ayrı denetlenir.
"""
import json
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import common as C  # noqa: E402
from story.canon_check import Sky  # noqa: E402

ESCORT_SPEED = 1.6   # R17.1 / A11.9
TRANSIT_CAP = 30.0   # G-8
IRON_TARGET = 0.25   # EVENINGS 4: iron (set pieces + lanes + his round as the default upper-line lane) per evening [P]
IRON_FLOOR = 0.10    # below this an evening is an errand: FAIL unless it is an authored walk-and-look beat


def act_order(a):
    return {'P': 0, 'I': 1, 'II': 2, 'III': 3, 'IV': 4}[a]


def main():
    data = C.load()
    canon = json.load(open(os.path.join(C.REPO, 'docs', 'design', 'canon.json'), encoding='utf-8'))
    sky = Sky(canon['place'])
    rep = C.Report('EVENINGS — escalation map and transit')
    evs = data['evenings']
    for count_set in ('six', 'eight'):
        seq = sorted([e for e in evs if C.in_count(e, count_set)], key=lambda e: (e['date'], e['id']))
        rep.note('-- %s households: %s --' % (count_set, ' > '.join(e['id'] for e in seq)))
        # 1. consecutive centrepieces
        bad = [(a, b) for a, b in zip(seq, seq[1:]) if a['centrepiece'] == b['centrepiece']]
        if bad:
            for a, b in bad:
                rep.fail('%s: %s and %s share the centrepiece %s' % (count_set, a['id'], b['id'], a['centrepiece']))
        else:
            rep.ok('%s: no two consecutive evenings share a centrepiece (%d evenings)' % (count_set, len(seq)))
        # same household two evenings running is allowed but listed
        for a, b in zip(seq, seq[1:]):
            if a['household'] == b['household'] and a['household'] != 'town':
                rep.note('  same household two evenings running: %s -> %s (%s); centrepieces %s / %s' % (
                    a['id'], b['id'], a['household'], a['centrepiece'], b['centrepiece']))
        # 2. every act adds a never-seen combination
        seen = set()
        for act in sorted(set(e['act'] for e in seq), key=act_order):
            combos = set()
            for e in seq:
                if e['act'] == act:
                    combos |= set(e['combos'])
            new = combos - seen
            if new:
                rep.ok('%s: act %s adds %d never-seen combinations: %s' % (count_set, act, len(new), ', '.join(sorted(new))))
            else:
                rep.fail('%s: act %s adds no never-seen combination' % (count_set, act))
            seen |= combos
        # 3. last third has new play
        last = [e for e in seq if e['act'] == 'III']
        new_last = set()
        for e in last:
            new_last |= set(e['combos'])
        earlier = set()
        for e in seq:
            if e['act'] != 'III':
                earlier |= set(e['combos'])
        if new_last - earlier:
            rep.ok('%s: the last third has new play: %s' % (count_set, ', '.join(sorted(new_last - earlier))))
        else:
            rep.fail('%s: the last third has no new play' % count_set)
    rep.note('-- per evening (both counts) --')
    for e in sorted(evs, key=lambda e: e['date']):
        vt = e.get('verb_test', '')
        if not (vt.startswith('this evening I had to') or vt.startswith('this night I had to')):
            rep.fail('%s: no verb test line' % e['id'])
        for sp in e.get('set_pieces', []):
            if not (60 <= sp['s'] <= 150):
                rep.warn('%s: set piece "%s" %d s outside ACTION 7.5 (60-150 s)' % (e['id'], sp['name'], sp['s']))
        for ln in e.get('lanes', []):
            if not (20 <= ln['s'] <= 40):
                rep.warn('%s: lane "%s" %d s outside 20-40 s' % (e['id'], ln['name'], ln['s']))
        if e.get('count') == 'cut':
            rep.note('%s %s: CUT (%s)' % (e['id'], e['title_en'], e.get('status', '')))
            continue
        auth_s = sum(sp['s'] for sp in e.get('set_pieces', [])) + sum(ln['s'] for ln in e.get('lanes', []))
        lane_s = e.get('default_lane_s', 0)
        action_s = auth_s + lane_s
        mins = e.get('minutes', 0)
        dens = action_s / (mins * 60.0) if mins else 0
        line = '%s %s (%s, %s): %d min; iron %d s = authored %d + default lane %d (%d crossings) = %.0f %%; walkers: %s' % (
            e['id'], e['title_en'], e['date'], e['count'], mins, action_s, auth_s, lane_s,
            e.get('default_lane_crossings', 0), 100 * dens, '; '.join(e['walkers']))
        rep.note(line)
        # iron share (the reviewer's 'plays like an errand', in numbers)
        if e.get('authored_walk_and_look'):
            rep.note('  %s is an authored walk-and-look beat: iron share not required (QUALITY_BAR 0c)' % e['id'])
        elif dens < IRON_FLOOR:
            rep.fail('%s: iron %.0f %% of the evening, under the %.0f %% floor' % (e['id'], 100 * dens, 100 * IRON_FLOOR))
        elif dens < IRON_TARGET:
            rep.warn('%s: iron %.0f %% of the evening, under the %.0f %% target' % (e['id'], 100 * dens, 100 * IRON_TARGET))
        else:
            rep.ok('%s: iron %.0f %% (target %.0f %%)' % (e['id'], 100 * dens, 100 * IRON_TARGET))
        # V34
        t = e.get('taught_after_sunset')
        if t and ':' in t and '(night)' not in t:
            ev = sky.day(e['date'])
            ss = ev['sunset'].hour + ev['sunset'].minute / 60.0
            th = C.hours(t)
            if th < 12:   # after midnight: always after sunset
                rep.ok('%s: first meeting at %s is after sunset (V34)' % (e['id'], t))
            elif th >= ss:
                rep.ok('%s: first meeting at %s is after local sunset %s (V34)' % (e['id'], t, C.fmt(ss)))
            else:
                rep.fail('%s: first meeting at %s is BEFORE local sunset %s (V34)' % (e['id'], t, C.fmt(ss)))
        # G-8 transit
        m = e.get('escort_m', 0)
        if m:
            secs = m / ESCORT_SPEED
            evts = e.get('escort_events', [])
            seg = secs / (len(evts) + 1)
            if secs <= TRANSIT_CAP:
                rep.ok('%s: escort %d m = %.0f s, under the 30 s cap' % (e['id'], m, secs))
            elif seg <= TRANSIT_CAP:
                rep.ok('%s: escort %d m = %.0f s, broken by %d decisions/authored looks into stretches of ~%.0f s' % (
                    e['id'], m, secs, len(evts), seg))
            else:
                rep.fail('%s: escort %d m = %.0f s with stretches of ~%.0f s (> 30 s, G-8)' % (e['id'], m, secs, seg))
    rep.write('evenings_check.txt')
    print(rep.text())
    return 1 if rep.fails else 0


if __name__ == '__main__':
    sys.exit(main())
