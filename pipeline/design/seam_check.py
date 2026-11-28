"""SEAMS check: the reunion table rule (G-6, AD-06) and a paper solve of every modelled seam.

    /opt/sunturn/venv/bin/python pipeline/design/seam_check.py        # writes previews/design/seam_check.txt

Türkçe: (1) Ardışık iki kavuşma aynı alev kaynağını VE aynı eşik türünü paylaşamaz (altı ve sekiz hanede,
Ramazan'ın her sırasında). (2) Her modellenmiş dikiş için SAATLI R12/R20 geometrisi (iki havuzun kesişimi,
açıortay düzleminden 0,25 m içindeki levha), eşiğin dikişe uzaklığı, karaltının göğüs yüksekliğinde dikişte
durabilmesi, ve kanon tarihinde pencere boyunca iki havuzun sessiz olmaması (V30a) ile bant karşıtlığı (V30b)
gerçek gökyüzüyle (pipeline/sky) hesaplanır. Bu bir tasarım çözümüdür, st_sim değildir.

Model limits (stated, not hidden): 2-D side plane (z ignored); pools are discs; the threshold anchor is tested
at chest height (ground + 1.2 m, MECHANIC R3.4 'for people') AND at the ground point, because the signed files
do not say which (requests.md RQ-6); turns are sampled every minute; R12.4(d') is assumed to cover every quiet
gap that falls inside the turn but outside the window.
"""
import itertools
import math
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import common as C  # noqa: E402
from story.canon_check import Sky  # noqa: E402

CHEST = 1.2
SLAB = 0.25


def seam_points(m, e, step=0.02):
    """All grid points in both discs within SLAB of the bisecting line."""
    mx, my, mr = m['x'], m['y'], m['r']
    ex, ey, er = e['x'], e['y'], e['r']
    dx, dy = ex - mx, ey - my
    d = math.hypot(dx, dy)
    if d > mr + er:
        return [], d
    nx, ny = dx / d, dy / d
    cx, cy = (mx + ex) / 2.0, (my + ey) / 2.0
    x0, x1 = min(mx - mr, ex - er), max(mx + mr, ex + er)
    y0, y1 = min(my - mr, ey - er), max(my + mr, ey + er)
    pts = []
    nxs = int((x1 - x0) / step) + 1
    nys = int((y1 - y0) / step) + 1
    for i in range(nxs):
        x = x0 + i * step
        for j in range(nys):
            y = y0 + j * step
            if abs((x - cx) * nx + (y - cy) * ny) > SLAB:
                continue
            if math.hypot(x - mx, y - my) <= mr and math.hypot(x - ex, y - ey) <= er:
                pts.append((x, y))
    return pts, d


def min_dist(p, pts):
    if not pts:
        return float('inf')
    return min(math.hypot(p[0] - q[0], p[1] - q[1]) for q in pts)


def window_for(sky, s):
    d = s['date']
    ev = sky.day(d)
    def h(t):
        return t.hour + t.minute / 60.0 + t.second / 3600.0
    sunset = h(ev['sunset'])
    if s['window'] == 'tan':
        tooth = sky.visible_sunrise(d)
        return h(ev['civil_dawn']), h(tooth) - 1 / 60.0, 'tan %s-%s (civil dawn to the tooth)' % (
            C.fmt(h(ev['civil_dawn'])), C.fmt(h(tooth) - 1 / 60.0))
    if s['window'] == 'gurup':
        return sunset - 0.5, sunset + 0.5, 'gurup %s-%s (sunset %s)' % (C.fmt(sunset - .5), C.fmt(sunset + .5), C.fmt(sunset))
    if s['window'] == 'gurup_second_half':
        return sunset, sunset + 0.5, 'gurup 2nd half %s-%s (sunset %s)' % (C.fmt(sunset), C.fmt(sunset + .5), C.fmt(sunset))
    return None


def sweep(a, b, step=1 / 60.0, backward=False):
    """Sky hours from a to b inclusive, forward (or backward) round the ring."""
    out = []
    if not backward:
        span = (b - a) % 24.0
    else:
        span = (a - b) % 24.0
    n = int(span / step) + 1
    for i in range(n + 1):
        t = a + (i * step if not backward else -i * step)
        out.append(t % 24.0)
    return out


def quiet_runs(flame_h, hours):
    runs, cur = [], None
    for t in hours:
        if C.quiet(flame_h, t):
            cur = [t, t] if cur is None else [cur[0], t]
        elif cur is not None:
            runs.append(cur)
            cur = None
    if cur is not None:
        runs.append(cur)
    return runs


PLACE_FAMILY = 'place'   # lay / give / put an object down: the "same four steps" of the launch reviewer


def play_orders(seams):
    """The six-household build order and every Ramazan order at six and at eight."""
    orders = []
    six = sorted([s for s in seams if s.get('order_six')], key=lambda s: s['order_six'])
    eight = sorted([s for s in seams if s.get('order_eight')], key=lambda s: s['order_eight'])
    orders.append(('six (build order of play)', six))
    for label, base, ram_ids in (('six', six, ['meliha', 'ismail']), ('eight', eight, ['hilmi', 'meliha', 'ismail'])):
        ram = [s for s in base if s['id'] in ram_ids]
        pos = [i for i, s in enumerate(base) if s['id'] in ram_ids]
        for perm in itertools.permutations(ram):
            seq = list(base)
            for p, s in zip(pos, perm):
                seq[p] = s
            orders.append(('%s, Ramazan order %s' % (label, '-'.join(s['id'] for s in perm)), seq))
    out, seen = [], set()
    for label, seq in orders:
        ids = tuple(s['id'] for s in seq)
        if ids not in seen:
            seen.add(ids)
            out.append((label, seq))
    return out


def check_table(rep, seams):
    def key(s):
        return (s['m'].get('source'), s['e'].get('source'))
    def attrs(s):
        return {'flame pair': key(s), 'threshold': s['threshold'].get('type'),
                'arrival': s.get('arrival'), 'window': s.get('window')}
    for label, seq in play_orders(seams):
        ids = tuple(s['id'] for s in seq)
        bad = []
        for a, b in zip(seq, seq[1:]):
            if key(a) == key(b) and a['threshold'].get('type') == b['threshold'].get('type'):
                bad.append('%s -> %s share flame source %s and threshold %s' % (a['id'], b['id'], key(a), a['threshold'].get('type')))
            aa, bb = attrs(a), attrs(b)
            shared = [k for k in aa if aa[k] == bb[k]]
            if len(shared) >= 2:
                rep.warn('%s: %s -> %s share %s' % (label, a['id'], b['id'], ', '.join(shared)))
        if bad:
            for x in bad:
                rep.fail('%s: %s' % (label, x))
        else:
            rep.ok('table rule (flame source + threshold type) holds for %s: %s' % (label, ' > '.join(ids)))


def check_acts(rep, seams):
    """What the hands do (blind round 1: 'A and C most alike' 5/5; 7 of 9 acts end by laying an object).
    FAIL: two consecutive reunions share an act verb class; fewer than three core acts outside the place family.
    WARN: two consecutive reunions are both in the place family; two reunions of one act share the morning
    flame source, the sky turn and the act kind (what the readers named)."""
    missing = [s['id'] for s in seams if not s.get('act_class')]
    if missing:
        rep.fail('act verb class missing for: %s' % ', '.join(missing))
        return
    for label, seq in play_orders(seams):
        bad = [(a, b) for a, b in zip(seq, seq[1:]) if a['act_class'] == b['act_class']]
        for a, b in bad:
            rep.fail('%s: %s -> %s share the act verb class "%s"' % (label, a['id'], b['id'], a['act_class']))
        for a, b in zip(seq, seq[1:]):
            if a['act_family'] == PLACE_FAMILY and b['act_family'] == PLACE_FAMILY:
                rep.warn('%s: %s -> %s both end by placing an object (%s, %s)' % (label, a['id'], b['id'], a['act_kind'], b['act_kind']))
        if not bad:
            rep.ok('act verb classes differ between consecutive reunions in %s: %s' % (
                label, ' > '.join('%s:%s' % (s['id'], s['act_class']) for s in seq)))
    core = [s for s in seams if s.get('count') == 'core']
    off = [s['id'] for s in core if s['act_family'] != PLACE_FAMILY]
    (rep.ok if len(off) >= 3 else rep.fail)('%d of %d core reunions are not "place an object" (need >= 3): %s' % (
        len(off), len(core), ', '.join('%s (%s)' % (i, [s for s in core if s['id'] == i][0]['act_class']) for i in off)))
    def act_of(s):
        return s.get('act', '?')
    played = [s for s in seams if s.get('order_six') or s.get('order_eight')]
    hit = False
    for a, b in itertools.combinations(played, 2):
        if act_of(a) == act_of(b) and a['m'].get('source') == b['m'].get('source') and \
                a.get('sky_turn', a.get('turn')) == b.get('sky_turn', b.get('turn')) and a['act_kind'] == b['act_kind']:
            hit = True
            rep.warn('act %s: %s and %s share morning source %s, sky turn %s and act kind %s' % (
                act_of(a), a['id'], b['id'], a['m'].get('source'), a.get('sky_turn'), a['act_kind']))
    if not hit:
        rep.ok('no two reunions of one act share morning source + sky turn + act kind')


def person_morning_band(seam):
    return C.band(C.hours(seam['m']['h']))


def solve_seam(rep, sky, s, date_override=None, expect_fail=False):
    sid = s['id'] + ('@' + date_override if date_override else '')
    m, e = s['m'], s['e']
    lines = []
    ok = True
    mh, eh = C.hours(m['h']), C.hours(e['h'])
    if not C.morning_side(mh):
        ok = False
        lines.append('morning flame %s is not morning-side' % m['h'])
    if C.morning_side(eh):
        ok = False
        lines.append('evening flame %s is not evening-side' % e['h'])
    pts, dist = seam_points(m, e)
    if not pts:
        ok = False
        lines.append('NO SEAM: pools do not overlap (flame distance %.2f m > reaches %.1f + %.1f = %.2f m)' % (
            dist, m['r'], e['r'], m['r'] + e['r']))
    else:
        tx, ty = s['threshold']['x'], s['threshold']['y']
        d_chest = min_dist((tx, ty + CHEST), pts)
        d_ground = min_dist((tx, ty), pts)
        lines.append('seam exists (%d samples); threshold to seam: %.2f m at chest, %.2f m at ground (R20.1b <= 1.0)' % (
            len(pts), d_chest, d_ground))
        if d_chest > 1.0 and d_ground > 1.0:
            ok = False
            lines.append('threshold is more than 1.0 m from the seam at both heights')
        elif d_chest > 1.0 or d_ground > 1.0:
            lines.append('AMBIGUOUS: passes only at %s height (RQ-6 must say which)' % ('ground' if d_chest > 1.0 else 'chest'))
            rep.warn('%s: threshold-to-seam passes only at %s height' % (sid, 'ground' if d_chest > 1.0 else 'chest'))
        if s.get('karalti', True) is True:
            fy = s.get('stand_floor_y', s.get('floor_y', 0.0)) + CHEST
            stand = [p for p in pts if abs(p[1] - fy) <= 0.011]
            if not stand:
                ok = False
                lines.append('a figure cannot stand on this seam: no seam point at chest height %.2f m' % fy)
            else:
                xs = sorted(p[0] for p in stand)
                dd = min(math.hypot(p[0] - tx, p[1] - (ty + CHEST)) for p in stand)
                lines.append('a figure can stand on it at chest y %.2f, x %.2f..%.2f; nearest to the threshold %.2f m (R20.1d <= 1.2)' % (
                    fy, xs[0], xs[-1], dd))
                if dd > 1.2:
                    ok = False
                    lines.append('the standing figure is more than 1.2 m from the threshold')
    # sky
    s2 = dict(s)
    if date_override:
        s2['date'] = date_override
    w = window_for(sky, s2)
    if w:
        a, b, wtxt = w
        win = sweep(a, b)
        lines.append('window on %s: %s' % (s2['date'], wtxt))
        for f, fh in (('morning flame', mh), ('evening flame', eh)):
            q = quiet_runs(fh, win)
            if q:
                ok = False
                lines.append('V30a: %s %s goes QUIET inside the window at %s' % (
                    f, C.fmt(fh), ', '.join('%s-%s' % (C.fmt(r[0]), C.fmt(r[1])) for r in q)))
        sky_bands = sorted(set(C.band(t) for t in win))
        if C.band(eh) in sky_bands:
            if s.get('shaded') in (True, 'interior'):
                lines.append('V30b: evening flame band %d = a sky band in the window; authored %s: allowed' % (C.band(eh), s.get('shaded')))
            else:
                ok = False
                lines.append('V30b: evening flame band %d is the sky\'s band in the window and the threshold is not shaded' % C.band(eh))
        else:
            lines.append('V30b: evening flame band %d against sky bands %s: contrast holds' % (C.band(eh), sky_bands))
        # the turn from the lead-in hour into the window
        li = s.get('lead_in')
        if li:
            lh = C.hours(li)
            backward = s.get('turn') == 'back_past_sunset'
            target = b if backward else a
            if s.get('turn') in ('forward_to_tooth', 'back_past_sunset'):
                path = sweep(lh, target, backward=backward)
                gaps = []
                for f, fh in (('M', mh), ('E', eh)):
                    for r in quiet_runs(fh, path):
                        r0, r1 = (r[1], r[0]) if backward else (r[0], r[1])
                        gaps.append('%s %s quiet %s-%s' % (f, C.fmt(fh), C.fmt(r0), C.fmt(r1)))
                lines.append('turn %s from %s %s to %s: %s' % (
                    'backward' if backward else 'forward', li, 'round past sunset' if backward else 'to the tooth',
                    C.fmt(target), ('quiet gaps covered by R12.4(d\'): ' + '; '.join(gaps)) if gaps else 'no quiet gap'))
                if not backward:
                    lines.append('forward turn stops at the tooth (R19): the window is entered by the catch')
    verdict = ok
    if expect_fail:
        if ok:
            rep.fail('%s: expected to FAIL (designed gate) but passes' % sid)
        else:
            rep.ok('%s: fails as designed (the hidden gate)' % sid)
    else:
        (rep.ok if ok else rep.fail)('%s: paper solve %s' % (sid, 'holds' if ok else 'BROKEN'))
    for ln in lines:
        rep.note('  ' + ln)
    return verdict


def main():
    data = C.load()
    rep = C.Report('SEAMS — reunion table and paper solves')
    seams = data['seams']
    rep.note('-- 1. the table rule (no two consecutive reunions share flame source AND threshold type) --')
    check_table(rep, seams)
    rep.note('-- 1b. what the hands do (act verb classes) --')
    check_acts(rep, seams)
    rep.note('-- 2. paper solves (geometry R12.1/R20.1 + real sky V30, canon dates) --')
    import json
    canon = json.load(open(os.path.join(C.REPO, 'docs', 'design', 'canon.json'), encoding='utf-8'))
    sky = Sky(canon['place'])
    for s in seams:
        if s.get('model') is False or 'x' not in s['m']:
            rep.note('%s: not modelled here (%s)' % (s['id'], 'finale/real sun' if s['id'] == 'lale' else 'stretch/dark: no coordinates in a signed file yet'))
            continue
        if s.get('coords') or s['m'].get('coords'):
            rep.note('%s: coordinates are this package\'s placement [P]: %s' % (s['id'], s.get('coords') or s['m'].get('coords')))
        solve_seam(rep, sky, s)
        for sub in s.get('also', []):
            f = dict(s)
            f['m'] = sub.get('m', s['m'])
            f['e'] = sub.get('e', s['e'])
            f['id'] = '%s (%s)' % (s['id'], sub['id'])
            solve_seam(rep, sky, f)
        if s.get('fix'):
            f = dict(s)
            f['m'] = s['fix'].get('m', s['m'])
            f['e'] = s['fix'].get('e', s['e'])
            if 'threshold' in s['fix']:
                f['threshold'] = s['fix']['threshold']
            if 'stand_floor_y' in s['fix']:
                f['stand_floor_y'] = s['fix']['stand_floor_y']
            f['id'] = s['id'] + ' (proposed fix)'
            rep.note('  proposed fix: ' + s['fix']['why'])
            solve_seam(rep, sky, f)
        if s['id'] == 'nebahat':
            solve_seam(rep, sky, s, date_override='2004-10-30', expect_fail=True)
    rep.write('seam_check.txt')
    print(rep.text())
    return 1 if rep.fails else 0


if __name__ == '__main__':
    sys.exit(main())
