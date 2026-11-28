"""Canon checker - one canon (docs/design/canon.json), every document measured against it.

    /opt/sunturn/venv/bin/python pipeline/story/canon_check.py            # report, exit 1 if any open error
    /opt/sunturn/venv/bin/python pipeline/story/canon_check.py --json out.json
    /opt/sunturn/venv/bin/python pipeline/story/canon_check.py --self-test  # planted errors must be caught

Türkçe özet: Bu araç tek kanon dosyasını (docs/design/canon.json) okur, içindeki her tarihi, haftanın
gününü, Ramazan ve Bayram'ı, 31 Ekim 2004 saat değişimini, Saatli'de (38,45° K) gün doğumu / batımı ve
Ay'ın evresini pipeline/sky ile yeniden hesaplar, her yaşı ve yıl aralığını sayar; sonra docs/design,
docs/chapters, previews/kf1/PASSES.md ve Sunturn/Content/Sunturn/Data içinde tarih, saat ve yaş geçen
satırları tarar ve kanonla çelişen her satırı, düzeltmenin sahibiyle birlikte listeler. Çıkış kodu:
0 = açık hata yok, 1 = açık hata var, 2 = aracın kendisi çalışamadı.

Severity: 'error' (contradicts canon; fails the run), 'warn' (outside a tolerance or implausible; listed,
does not fail), 'superseded' (in a document the signed design replaces; listed, does not fail).
Python 3, standard library + pipeline/sky (numpy). Runs in a few seconds.
"""
import argparse
import json
import os
import re
import shutil
import sys
import tempfile
import time
from datetime import date, datetime, timedelta

HERE = os.path.dirname(os.path.abspath(__file__))
PIPELINE = os.path.dirname(HERE)
REPO = os.path.dirname(PIPELINE)
if PIPELINE not in sys.path:
    sys.path.insert(0, PIPELINE)

from sky import ephem, events, timescale  # noqa: E402

SCAN_DIRS = ['docs/design', 'docs/chapters']
SCAN_FILES = ['previews/kf1/PASSES.md']
DATA_DIR = 'Sunturn/Content/Sunturn/Data'

WEEKDAYS = {
    'Monday': 0, 'Mon': 0, 'Pazartesi': 0,
    'Tuesday': 1, 'Tue': 1, 'Salı': 1,
    'Wednesday': 2, 'Wed': 2, 'Çarşamba': 2,
    'Thursday': 3, 'Thu': 3, 'Perşembe': 3,
    'Friday': 4, 'Fri': 4, 'Cuma': 4,
    'Saturday': 5, 'Sat': 5, 'Cumartesi': 5,
    'Sunday': 6, 'Sun': 6, 'Pazar': 6,
}
WD_NAMES = ['Monday', 'Tuesday', 'Wednesday', 'Thursday', 'Friday', 'Saturday', 'Sunday']
MONTHS = {
    'June': 6, 'Jun': 6, 'Haziran': 6, 'September': 9, 'Sep': 9, 'Eylül': 9,
    'October': 10, 'Oct': 10, 'Ekim': 10, 'November': 11, 'Nov': 11, 'Kasım': 11,
    'December': 12, 'Dec': 12, 'Aralık': 12,
}
WD_RE = '(' + '|'.join(sorted(WEEKDAYS, key=len, reverse=True)) + ')'
MON_RE = '(' + '|'.join(sorted(MONTHS, key=len, reverse=True)) + ')'
ORDINAL_DAYS = {'second': 2, 'third': 3, 'seventh': 7, 'fortieth': 40}

OWNERS = [
    ('docs/design/SAATLI.md', 'lead designer (Saatli synthesis)'),
    ('docs/design/saatli/STORY_V3.md', 'lead designer (Saatli synthesis)'),
    ('docs/design/saatli/HOUSEHOLDS.md', 'lead designer (Saatli synthesis)'),
    ('docs/design/saatli/SLICE_V3.md', 'lead designer (Saatli synthesis)'),
    ('docs/design/saatli/OZET_SAATLI_TR.md', 'lead designer (owner summary)'),
    ('docs/design/DIRECTION_V2.md', 'director'),
    ('docs/design/DIRECTOR_NOTES.md', 'director'),
    ('docs/design/NOTEBOOK.md', 'narrative (package nar-notebook-v3)'),
    ('docs/design/character/', 'character lead (LALE.md)'),
    ('docs/design/vistas/', 'vista round (workflow sunturn-vistas)'),
    ('docs/chapters/P_saatli.md', 'lead designer (chapter P; STORY_V3 supersedes where they differ)'),
    ('docs/chapters/F_saatli.md', 'lead designer (chapter F; STORY_V3 supersedes where they differ)'),
    ('previews/kf1/PASSES.md', 'KF1 artist (round 2, docs/handoff/briefs/kf1_round2.md)'),
    ('Sunturn/Content/', 'core / content data'),
    ('docs/design/', 'document owner'),
    ('docs/chapters/', 'lead designer'),
]


def owner_of(rel):
    for prefix, who in OWNERS:
        if rel.startswith(prefix):
            return who
    return 'document owner'


class Report(object):
    def __init__(self, superseded=()):
        self.items = []
        self.superseded = set(superseded)

    def add(self, sev, kind, msg, rel='canon.json', line=0, text='', expected='', fix=''):
        if rel in self.superseded and sev in ('error', 'warn'):
            sev = 'superseded'
        key = (sev, kind, rel, line, msg)
        for it in self.items:
            if (it['severity'], it['kind'], it['file'], it['line'], it['message']) == key:
                return
        self.items.append(dict(severity=sev, kind=kind, message=msg, file=rel, line=line,
                               text=text.strip()[:220], expected=expected, owner=owner_of(rel) if rel != 'canon.json' else 'story-spine (canon)',
                               fix=fix))

    def capped(self, cap=4):
        seen, out, extra = {}, [], {}
        for it in self.items:
            k = (it['file'], it['kind'], it['severity'])
            seen[k] = seen.get(k, 0) + 1
            if seen[k] <= cap:
                out.append(it)
            else:
                extra[k] = extra.get(k, 0) + 1
        for (f, kind, sev), n in extra.items():
            out.append(dict(severity=sev, kind=kind, message='... and %d more of the same kind in this file (see --json)' % n,
                            file=f, line=0, text='', expected='', owner=owner_of(f), fix=''))
        return out

    def count(self, sev):
        return sum(1 for it in self.items if it['severity'] == sev)


# ------------------------------------------------------------------------------------------------
# Sky helpers (pipeline/sky)
# ------------------------------------------------------------------------------------------------

class Sky(object):
    def __init__(self, place):
        self.obs = ephem.Observer(place['lat_deg'], place['lon_deg'])
        self.ridge = float(place.get('ridge_apparent_alt_deg', 0.0))
        self._ev = {}
        self._vis = {}

    def day(self, d):
        if d not in self._ev:
            self._ev[d] = events.day_events(d, self.obs)
        return self._ev[d]

    def visible_sunrise(self, d):
        """Upper limb clears the ridge (apparent altitude = ridge)."""
        if d in self._vis:
            return self._vis[d]
        h = self.ridge
        for _ in range(8):                       # true altitude whose apparent altitude is the ridge
            h = self.ridge - float(ephem.refraction(h))
        start = timescale.local_to_utc(timescale.parse_local(d, '04:00'))
        sd = 0.267
        res = None
        for t, kind in events.find_crossings('sun', self.obs, start, 6.0, threshold=h - sd):
            if kind == 'rise':
                res = timescale.utc_to_local(t)
                break
        self._vis[d] = res
        return res

    def sun_alt(self, d, hhmm):
        m = timescale.Moment.from_local(d, hhmm)
        return ephem.sun_state(m, self.obs)['alt']

    def moon(self, d, hhmm):
        return ephem.moon_state(timescale.Moment.from_local(d, hhmm), self.obs)

    @staticmethod
    def lunations(start, end):
        """Local dates of new and full moons between two naive UTC datetimes (hourly scan + bisection)."""
        out = []
        t = start
        prev = ephem.moon_phase(timescale.Moment(t))['age_deg']
        while t < end:
            t2 = t + timedelta(hours=6)
            a2 = ephem.moon_phase(timescale.Moment(t2))['age_deg']
            for target, name in ((0.0, 'new'), (180.0, 'full')):
                d1 = (prev - target + 180.0) % 360.0 - 180.0
                d2 = (a2 - target + 180.0) % 360.0 - 180.0
                if d1 < 0 <= d2 and abs(d2 - d1) < 90:
                    lo, hi = t, t2
                    for _ in range(20):
                        mid = lo + (hi - lo) / 2
                        dm = (ephem.moon_phase(timescale.Moment(mid))['age_deg'] - target + 180.0) % 360.0 - 180.0
                        if dm < 0:
                            lo = mid
                        else:
                            hi = mid
                    out.append((name, timescale.utc_to_local(lo)))
            t, prev = t2, a2
        return out


def hm(t):
    return '--:--' if t is None else t.strftime('%H:%M')


def minutes(s):
    h, m = s.replace('.', ':').split(':')
    return int(h) * 60 + int(m)


def tmin(t):
    return t.hour * 60 + t.minute + t.second / 60.0


def D(s):
    return date.fromisoformat(s)


# ------------------------------------------------------------------------------------------------
# Part 1: recompute the canon itself
# ------------------------------------------------------------------------------------------------

def mourning_date(canon, n):
    return D(canon['calendar']['death']['date']) + timedelta(days=int(n))


def mourning_day(canon, d):
    return (d - D(canon['calendar']['death']['date'])).days


def check_canon(canon, sky, rep):
    cal = canon['calendar']
    # weekdays everywhere in the canon
    def wd(where, ds, name):
        if ds and name:
            got = WD_NAMES[D(ds).weekday()]
            if got != name:
                rep.add('error', 'weekday', '%s: %s is a %s, canon says %s' % (where, ds, got, name), expected=got)
    wd('death', cal['death']['date'], cal['death'].get('weekday'))
    wd('burial', cal['burial']['date'], cal['burial'].get('weekday'))
    wd('ramadan start', cal['ramadan']['start'], cal['ramadan'].get('start_weekday'))
    wd('arife', cal['ramadan']['arife'], cal['ramadan'].get('arife_weekday'))
    wd('bayram', cal['ramadan']['bayram_day1'], cal['ramadan'].get('bayram_weekday'))
    wd('clock change', cal['clock_change']['date'], cal['clock_change'].get('weekday'))
    for b in canon.get('beats', []):
        if b.get('weekday') and len(b['date']) == 10:
            wd('beat ' + b['id'], b['date'], b['weekday'])
    tk = canon['tickets_and_buses']
    wd('1991 stub', tk['stub_1991']['date'], tk['stub_1991'].get('weekday'))
    wd('return ticket', tk['return_ticket']['date'], tk['return_ticket'].get('weekday'))
    if not tk['return_ticket']['text'].split('—')[-1].strip().startswith('Paz'):
        rep.add('error', 'ticket', 'return ticket text must name Pazar (Sunday)')

    # burial is the day after the death; count rule
    if D(cal['burial']['date']) - D(cal['death']['date']) != timedelta(days=1):
        rep.add('error', 'calendar', 'burial is not the day after the death')
    if mourning_day(canon, D(cal['burial']['date'])) != 1:
        rep.add('error', 'calendar', 'count rule: the burial day must be day 1')
    for key, o in cal['observances'].items():
        exp = mourning_date(canon, o['day']).isoformat()
        if o['date'] != exp:
            rep.add('error', 'observance', '%s (day %d) is %s by the count rule, canon says %s' % (key, o['day'], exp, o['date']),
                    expected=exp)
    if cal['observances']['kirki']['date'] != cal['ramadan']['bayram_day1']:
        rep.add('error', 'calendar', 'the fortieth is not Bayram morning (signed: 14 Nov 2004)')
    for b in canon.get('beats', []):
        if isinstance(b.get('day'), int) and len(b['date']) == 10:
            exp = mourning_date(canon, b['day']).isoformat()
            if exp != b['date']:
                rep.add('error', 'day-count', 'beat %s: day %d is %s, canon says %s' % (b['id'], b['day'], exp, b['date']), expected=exp)
    for a in canon.get('acts', []):
        days = a.get('days')
        if 'first' in a and days:
            for k, ds in (('first', a['first']), ('last', a['last'])):
                n = days[0] if k == 'first' else days[-1]
                if mourning_date(canon, n).isoformat() != ds:
                    rep.add('error', 'day-count', 'act %s %s: day %d is %s, canon says %s' % (a['id'], k, n, mourning_date(canon, n), ds))

    # Ramadan and Bayram against the astronomical new moons
    lun = Sky.lunations(datetime(2004, 9, 20), datetime(2004, 12, 5))
    news = [t for n, t in lun if n == 'new']
    fulls = [t for n, t in lun if n == 'full']
    start, bay = D(cal['ramadan']['start']), D(cal['ramadan']['bayram_day1'])
    ok_s = any(1 <= (start - t.date()).days <= 2 for t in news)
    ok_b = any(1 <= (bay - t.date()).days <= 2 for t in news)
    if not ok_s:
        rep.add('error', 'ramadan', 'Ramadan start %s is not 1-2 days after a new moon (%s)' % (start, [hm(t) + ' ' + t.date().isoformat() for t in news]))
    if not ok_b:
        rep.add('error', 'ramadan', 'Bayram %s is not 1-2 days after a new moon' % bay)
    if (bay - start).days not in (29, 30) or (bay - start).days != cal['ramadan']['length_days']:
        rep.add('error', 'ramadan', 'Ramadan length %d days disagrees with canon %d' % ((bay - start).days, cal['ramadan']['length_days']))
    if D(cal['ramadan']['arife']) != bay - timedelta(days=1):
        rep.add('error', 'ramadan', 'arife is not the day before Bayram')
    for mf in canon.get('moon_facts', []):
        if mf.get('event') == 'new_moon_local_date' and not any(t.date().isoformat() == mf['date'] for t in news):
            rep.add('error', 'moon', 'no new moon on %s (new moons: %s)' % (mf['date'], [t.strftime('%d %b %H:%M') for t in news]))
        if mf.get('event') == 'full_moon_local_date' and not any(t.date().isoformat() == mf['date'] for t in fulls):
            rep.add('error', 'moon', 'no full moon on %s' % mf['date'])

    # the clock change of 31 Oct 2004
    before = timescale.turkey_offset_hours_utc(datetime(2004, 10, 30, 22, 59))
    after = timescale.turkey_offset_hours_utc(datetime(2004, 10, 30, 23, 1))
    if not (before == 3.0 and after == 2.0):
        rep.add('error', 'clock-change', 'pipeline/sky does not put the change at 23:00 UTC on 30 Oct 2004')
    try:
        from zoneinfo import ZoneInfo
        from datetime import timezone
        z = ZoneInfo('Europe/Istanbul')
        a = datetime(2004, 10, 30, 22, 59, tzinfo=timezone.utc).astimezone(z)
        b = datetime(2004, 10, 30, 23, 0, tzinfo=timezone.utc).astimezone(z)
        if not (a.strftime('%H:%M') == '01:59' and b.strftime('%H:%M') == '01:00'):
            rep.add('error', 'clock-change', 'tzdata disagrees: %s -> %s' % (a, b))
    except Exception:
        pass
    if cal['clock_change']['from'] != '02:00 EEST' or cal['clock_change']['to'] != '01:00 EET':
        rep.add('error', 'clock-change', 'canon clock change must be 02:00 EEST -> 01:00 EET')

    # sun facts
    for f in canon.get('sun_facts', []):
        ev = f['event']
        if ev in ('sunset', 'sunrise', 'solar_noon', 'civil_dawn'):
            got = sky.day(f['date'])[ev]
            diff = abs(tmin(got) - minutes(f['value']))
            if diff > f.get('tol_min', 2):
                rep.add('error', 'sun', '%s %s: computed %s, canon %s' % (f['id'], ev, hm(got), f['value']), expected=hm(got))
        elif ev == 'visible_sunrise':
            got = sky.visible_sunrise(f['date'])
            if got is None or abs(tmin(got) - minutes(f['value'])) > f.get('tol_min', 1):
                rep.add('error', 'sun', '%s: visible sunrise over the ridge computed %s, canon %s' % (f['id'], hm(got), f['value']))
        elif ev == 'sun_alt':
            got = sky.sun_alt(f['date'], f['time'])
            if abs(got - f['value']) > f.get('tol_deg', 1.0):
                rep.add('error', 'sun', '%s: sun altitude %.1f, canon %.1f' % (f['id'], got, f['value']))
        elif ev == 'sun_alt_between':
            got = sky.sun_alt(f['date'], f['time'])
            lo, hi = f['value']
            if not (lo <= got <= hi):
                rep.add('error', 'sun', '%s: sun altitude %.1f is outside %s' % (f['id'], got, f['value']))

    # moon facts at moments
    for mf in canon.get('moon_facts', []):
        if 'time' not in mf:
            continue
        mo = sky.moon(mf['date'], mf['time'])
        if mf['id'] == 'p_moon':
            k = mo['illuminated'] * 100
            if not (40 <= k <= 48 and not mo['waxing'] and mo['alt'] >= mf['alt_min'] and mf['az_range'][0] <= mo['az'] <= mf['az_range'][1]):
                rep.add('error', 'moon', 'P moon: %.0f%% %s alt %.0f az %.0f' % (k, 'waxing' if mo['waxing'] else 'waning', mo['alt'], mo['az']))
        if mf['id'] == 'finale_dawn' and mo['alt'] > 0:
            rep.add('error', 'moon', 'finale dawn: the moon is up (alt %.0f)' % mo['alt'])

    # his lantern: 18:47 is the sunset of the day he died; the Akşamlar log follows the sunsets
    ss = sky.day(cal['death']['date'])['sunset']
    if abs(tmin(ss) - minutes(canon['lantern']['time'])) > 1:
        rep.add('error', 'lantern', 'the lantern hour %s is not the sunset of %s (%s)' % (canon['lantern']['time'], cal['death']['date'], hm(ss)))
    for ds, val in zip(canon['lantern']['aksamlar_dates'], canon['lantern']['aksamlar_last_five']):
        got = sky.day(ds)['sunset']
        d = abs(tmin(got) - minutes(val))
        if d > 2:
            rep.add('error', 'lantern', 'Akşamlar %s: %s vs sunset %s' % (ds, val, hm(got)))
        elif d > 1.0:
            rep.add('warn', 'lantern', 'Akşamlar %s: %s vs computed sunset %s (inside the sky tool\'s 2 min; his eye)' % (ds, val, hm(got)))

    # ages and spans
    for p in canon.get('people', []):
        b = p.get('born')
        for y, age in (p.get('ages') or {}).items():
            if b is None:
                continue
            diff = int(y) - b
            if age not in (diff, diff - 1):
                rep.add('error', 'age', '%s: born %d, canon says age %d in %s (must be %d or %d)' % (p['name'], b, age, y, diff - 1, diff))
    ppl = {p['id']: p for p in canon.get('people', [])}
    try:
        lale, feride, sabri = ppl['lale'], ppl['feride'], ppl['sabri']
        if not (sabri['events']['at_sea'][0] <= ppl['saniye']['events']['first_child'] <= sabri['events']['at_sea'][1]):
            rep.add('error', 'age', 'Saniye\'s first child (1951) must fall while he was at sea ("Ben gemideydim")')
        if feride['born'] <= sabri['events']['at_sea'][1]:
            rep.add('error', 'age', 'Feride born before he came home from sea')
        if feride['died'] - feride['born'] not in (feride['ages']['1980'], feride['ages']['1980'] + 1):
            rep.add('error', 'age', 'Feride\'s age at death')
        if lale['events']['raised_here_from'] != feride['died']:
            rep.add('error', 'age', 'Lale raised here from the year Feride died')
        if 1991 - lale['born'] != 18 or lale.get('born_before', '12-31') > '06-23':
            rep.add('error', 'age', 'Lale must be 18 on 23 June 1991')
        if ppl['meliha']['born'] != feride['born']:
            rep.add('warn', 'age', 'Meliha and Feride friends "since seven": same birth year expected')
        if ppl['hayri']['events']['bekci_from'] - ppl['hayri']['born'] < 16:
            rep.add('error', 'age', 'Hayri too young to be bekçi in 1952')
        if ppl['kevser']['events']['exchange'] - ppl['kevser']['born'] != ppl['kevser']['ages']['1924']:
            rep.add('error', 'age', 'Kevser\'s age at the 1924 exchange')
    except KeyError as e:
        rep.add('error', 'canon', 'missing person or field %s' % e)
    for s in canon.get('spans', []):
        if 'from' in s and isinstance(s['from'], int):
            n = s['to'] - s['from'] + (1 if s['id'] == 'nordic_cards' else 0)
            if n != s['count']:
                rep.add('error', 'span', '%s: %d..%d gives %d, text says %d' % (s['id'], s['from'], s['to'], n, s['count']))
        if s['id'] == 'sevim_months':
            a, b = (int(x) for x in s['from'].split('-')), (int(x) for x in s['to'].split('-'))
            a, b = list(a), list(b)
            if (b[0] - a[0]) * 12 + b[1] - a[1] != s['count']:
                rep.add('error', 'span', 'Sevim: months')
        if s['id'] == 'lantern_gap_end':
            gap = minutes(canon['lantern']['time']) - tmin(sky.day(cal['observances']['kirki']['date'])['sunset'])
            if abs(gap - s['minutes']) > 1:
                rep.add('error', 'span', 'lantern gap on the fortieth: computed %.0f min, canon %d' % (gap, s['minutes']))

    # households: numeral and hours are the dial's (numeral N -> morning N:00, evening N+12)
    seen_num = {}
    for h in canon.get('households', []):
        n = h.get('numeral')
        if n is None or h['id'] == 'lale':
            continue
        if n in seen_num:
            rep.add('error', 'household', 'numeral %d given to both %s and %s' % (n, seen_num[n], h['id']))
        seen_num[n] = h['id']
        m_exp = '%02d:00' % (n % 12 if n != 12 else 12)
        if n in (1, 2, 3):
            m_exp = '%02d:00' % (n + 12)          # the small hours belong to the evening side: morning band is the afternoon
        e_exp = '%02d:00' % ((int(m_exp[:2]) + 12) % 24)
        if h.get('M') != m_exp or h.get('E') != e_exp:
            rep.add('error', 'household', '%s: numeral %d expects %s / %s, canon %s / %s' % (h['id'], n, m_exp, e_exp, h.get('M'), h.get('E')))


# ------------------------------------------------------------------------------------------------
# Part 2: scan the documents
# ------------------------------------------------------------------------------------------------

def iter_files(root):
    for d in SCAN_DIRS:
        base = os.path.join(root, d)
        for dp, dn, fn in os.walk(base):
            dn.sort()
            for f in sorted(fn):
                if f.endswith('.md'):
                    yield os.path.join(dp, f)
    for f in SCAN_FILES:
        p = os.path.join(root, f)
        if os.path.exists(p):
            yield p
    base = os.path.join(root, DATA_DIR)
    for dp, dn, fn in os.walk(base):
        dn.sort()
        for f in sorted(fn):
            if f.endswith('.json') and os.path.getsize(os.path.join(dp, f)) < 3_000_000:
                yield os.path.join(dp, f)


OWN_FILES = ('docs/design/CANON.md', 'docs/design/saatli/STORY_REVIEW.md', 'docs/design/saatli/CONTENT_BUDGET.md',
             'docs/design/saatli/FINALE.md')


def year_near(text, start, end):
    m = re.search(r'\b(19[4-9]\d|20[0-3]\d)\b', text[max(0, start - 12):end + 12])
    return int(m.group(1)) if m else 2004


def scan_line(rel, ln, text, canon, sky, rep):
    base_year = 2004
    lname = os.path.basename(rel)
    # --- weekday + date (English and Turkish) ---
    pats = [
        (re.compile(r'(?<![–-])\b' + WD_RE + r'\.?,?\s+(\d{1,2})\s+' + MON_RE + r'\b(?!\s*[–-]\s*\d)'), (1, 2, 3)),
        (re.compile(r'\b(\d{1,2})\s+' + MON_RE + r'(?:\s+(?:19|20)\d\d)?,?\s+' + WD_RE + r'\b'), (3, 1, 2)),
    ]
    for rx, (gw, gd, gm) in pats:
        for m in rx.finditer(text):
            wdn, dd, mm = m.group(gw), int(m.group(gd)), MONTHS[m.group(gm)]
            y = year_near(text, m.start(), m.end())
            try:
                real = date(y, mm, dd)
            except ValueError:
                continue
            if real.weekday() != WEEKDAYS[wdn]:
                rep.add('error', 'weekday', '%s %d %s %d is a %s' % (wdn, dd, m.group(gm), y, WD_NAMES[real.weekday()]),
                        rel, ln, text, expected=WD_NAMES[real.weekday()])
    rng = re.compile(r'\b' + WD_RE + r'\s+(\d{1,2})(?:\s+' + MON_RE + r')?\s*[–-]\s*' + WD_RE + r'\s+(\d{1,2})\s+' + MON_RE)
    for m in rng.finditer(text):
        m2 = MONTHS[m.group(6)]
        m1 = MONTHS[m.group(3)] if m.group(3) else m2
        for wdn, dd, mm in ((m.group(1), int(m.group(2)), m1), (m.group(4), int(m.group(5)), m2)):
            real = date(base_year, mm, dd)
            if real.weekday() != WEEKDAYS[wdn]:
                rep.add('error', 'weekday', '%s %d/%d/2004 is a %s' % (wdn, dd, mm, WD_NAMES[real.weekday()]), rel, ln, text)

    # --- day of mourning paired with a date ---
    states = canon['calendar'].get('range_states', [])
    is_state = any(re.search(r'\b' + re.escape(st) + r'\b', text, re.I) for st in states)

    def pair(n, dd, mm, label):
        exp = mourning_date(canon, n)
        got = date(base_year, mm, dd)
        if exp != got:
            if is_state:
                fix = ('re-label only: %s is day %d. This row names a real calendar state (Ramazan, Taziye, Saatler Geri, ...): '
                       'its dates are the calendar\'s and never move (canon P-C1)' % (got.strftime('%d %b'), mourning_day(canon, got)))
            else:
                fix = ('either keep the date and say "day %d", or keep "day %d" and move it to %s (count from the burial, canon P-C1)'
                       % (mourning_day(canon, got), n, exp.isoformat()))
            rep.add('error', 'day-count', '%s: day %d of mourning is %s %s; text puts it on %s %s' % (
                label, n, WD_NAMES[exp.weekday()], exp.strftime('%d %b'), WD_NAMES[got.weekday()], got.strftime('%d %b')),
                rel, ln, text, expected='day %d = %s' % (n, exp.isoformat()), fix=fix)
    for m in re.finditer(r'\bDay (\d{1,2})\s*·\s*(?:[^(\n]{0,30}\()?' + WD_RE + r'\s+(\d{1,2})\s+' + MON_RE, text):
        pair(int(m.group(1)), int(m.group(3)), MONTHS[m.group(4)], 'heading')
    for m in re.finditer(r'(\d{1,2})\s+' + MON_RE + r'\w*(?:,\s*\d\d[:.]\d\d)?\s*[—–(-]\s*the (second|third|seventh|fortieth) day', text):
        pair(ORDINAL_DAYS[m.group(3)], int(m.group(1)), MONTHS[m.group(2)], 'ordinal')
    for m in re.finditer(r'(?<![–-]\s)(?<![–-])\b(\d{1,2})(?:[–-](\d{1,2}))?\s+' + MON_RE + r'\w*\s*\((\d{1,2})(?:[–-](\d{1,2}))?\)', text):
        if m.group(5) and not m.group(2):
            continue                      # '… – Thu 14 Oct (3–10)': a range of days on one date; the range rule pairs it
        pre = text[max(0, m.start() - 14):m.start()]
        if re.search(r'[–-]\s*' + WD_RE + r'?\s*$', pre):
            continue
        mm = MONTHS[m.group(3)]
        pair(int(m.group(4)), int(m.group(1)), mm, 'table')
    for m in re.finditer(r'\b' + WD_RE + r'\s+(\d{1,2})(?:\s+' + MON_RE + r')?\s*[–-]\s*' + WD_RE + r'\s+(\d{1,2})\s+' + MON_RE +
                         r'\s*\((\d{1,2})[–-](\d{1,2})\)', text):
        m2 = MONTHS[m.group(6)]
        m1 = MONTHS[m.group(3)] if m.group(3) else m2
        pair(int(m.group(7)), int(m.group(2)), m1, 'range start')
        pair(int(m.group(8)), int(m.group(5)), m2, 'range end')
    if re.search(r'\bP\b[^.\n]{0,25}\bthe third day|05:17 — the third day|05:17, the third day', text):
        rep.add('error', 'day-count', 'P is called "the third day"; with the signed dates (arrival 7 Oct, the morning after the funeral; kırkı 14 Nov) it is day 2',
                rel, ln, text, expected='"the morning after the funeral" (day 2)', fix='canon P-C1')

    # --- the SAATLI sun table ---
    m = re.match(r'^\|\s*(\d{1,2})(?:[–-]\d{1,2})?\s+(Oct|Nov)\s*\([\d–-]+\)\s*\|\s*(\d\d:\d\d)\s*\|\s*(\d\d:\d\d)[^|]*\|\s*(\d\d:\d\d)', text)
    if m and sky is not None:
        ds = '2004-%02d-%02d' % (MONTHS[m.group(2)], int(m.group(1)))
        e = sky.day(ds)
        vis = sky.visible_sunrise(ds)
        for label, val, got in (('civil dawn', m.group(3), e['civil_dawn']), ('sunrise (the tooth, over the ridge)', m.group(4), vis),
                                ('sunset', m.group(5), e['sunset'])):
            d = abs(tmin(got) - minutes(val))
            if d > 5:
                rep.add('error', 'sun', '%s %s: text %s, pipeline/sky %s (%.0f min)' % (ds, label, val, hm(got), d), rel, ln, text, expected=hm(got))
            elif d > 3:
                rep.add('warn', 'sun', '%s %s: text %s, pipeline/sky %s (%.0f min)' % (ds, label, val, hm(got), d), rel, ln, text, expected=hm(got))

    # --- tickets and buses ---
    want = canon['tickets_and_buses']['return_ticket']['time']
    for m in re.finditer(r'\bPaz(?:ar)?\.?\s+(\d{1,2})[.:](\d\d)\b', text):
        got = '%s.%s' % (m.group(1), m.group(2))
        if got != want:
            rep.add('error', 'ticket', 'return ticket "Paz %s" vs canon "Paz %s / 17"' % (got, want), rel, ln, text, expected='Paz ' + want,
                    fix='one ticket: İstanbul — Paz 23.45 / 17 (LALE.md v2 wins; canon P-C2)')
    for m in re.finditer(r'İzmir\s+0?(\d)[.:](\d\d)', text):
        if (m.group(1), m.group(2)) not in (('5', '30'),):
            rep.add('warn', 'ticket', 'an İzmir bus at %s:%s (canon: the 05.30)' % (m.group(1), m.group(2)), rel, ln, text)

    # --- the clock change ---
    if re.search(r'04:00\s*(?:→|->|to)\s*03:00|04:00 the clocks go back|clocks go back to 03:00|double 03:00|03:00 happens twice|03:00 twice', text):
        rep.add('error', 'clock-change', 'the 2004 change was 02:00 EEST -> 01:00 EET (01:00-02:00 happens twice), not 04:00 -> 03:00',
                rel, ln, text, expected='02:00 -> 01:00; "the double 01:00"', fix='canon calendar.clock_change')

    # --- the noon ezan ---
    if (re.search(r'(öğle ezan\w*|noon ezan|öğle ezanı)(?![^.\n]{0,12}true noon)[^.\n]{0,40}\b12[:.]58', text) or
            re.search(r'\bezan[^.\n]{0,6}(?:at )?12[:.]58', text)):
        rep.add('error', 'ezan', 'the öğle ezan is not at 12:58: 12:58 is true noon; the call follows it by the temkin (~13:04 before 31 Oct, ~12:00 after)',
                rel, ln, text, expected='true noon 12:58; öğle ezanı ~13:04', fix='say "true noon 12:58" or "the noon ezan, a few minutes after one"')

    # --- the date of the prologue / the calendar of the forty days ---
    if re.search(r'late[- ]October|end of October|Ekim sonu|Ekim\'in sonu', text) and \
            re.search(r'\bP\b|prologue|arriv|05[:.]1[57]|death|died|timekeeper|kırk|funeral|the task says', text):
        rep.add('error', 'calendar', '"late October" for the prologue / the death: canon is death 5 Oct, arrival 7 Oct 05:17',
                rel, ln, text, expected='early October (7 Oct 2004)')
    for m in re.finditer(r'\b(?:Death|death|died|dies)\s+(?:on\s+)?(?:\w+day\s+)?(\d{1,2})\s+' + MON_RE, text):
        if (int(m.group(1)), MONTHS[m.group(2)]) != (5, 10):
            rep.add('error', 'calendar', 'death on %s %s; canon 5 Oct 2004' % (m.group(1), m.group(2)), rel, ln, text, expected='5 Oct')
    for m in re.finditer(r'\barrival,?\s+(\d{1,2})\s+' + MON_RE + r'|\b(\d{1,2})\s+' + MON_RE + r'\w*\s*\(P\b', text):
        dd = int(m.group(1) or m.group(3))
        mm = MONTHS[m.group(2) or m.group(4)]
        if (dd, mm) != (7, 10):
            rep.add('error', 'calendar', 'arrival / P on %d/%d; canon 7 Oct 2004' % (dd, mm), rel, ln, text, expected='7 Oct')
    for m in re.finditer(r'\bkırk[ıi]\w*\s+(\d{1,2})\s+' + MON_RE, text):
        if (int(m.group(1)), MONTHS[m.group(2)]) != (14, 11):
            rep.add('error', 'calendar', 'kırkı on %s %s; canon Sun 14 Nov 2004 (Bayram morning)' % (m.group(1), m.group(2)), rel, ln, text)
    for m in re.finditer(r'\b(\d{4})-(\d\d)-(\d\d)[ T,]+(?:at\s+)?05[:.]17', text):
        ds = '%s-%s-%s' % m.groups()
        if ds not in ('2004-10-07', '2004-10-31', '2004-11-14'):
            rep.add('error', 'calendar', 'a 05:17 sky for %s; canon P is 2004-10-07 05:17 (belfry 2004-10-31, last morning 2004-11-14)' % ds,
                    rel, ln, text, expected='2004-10-07')
    for m in re.finditer(r'\b05[:.]17 on (\d{4})-(\d\d)-(\d\d)', text):
        ds = '%s-%s-%s' % m.groups()
        if ds != '2004-10-07':
            rep.add('error', 'calendar', 'the sky of 05:17 on %s; canon 2004-10-07' % ds, rel, ln, text, expected='2004-10-07')
    if lname == 'PASSES.md':
        for m in re.finditer(r'\b(20[1-3]\d)-(\d\d)-(\d\d)\b', text):
            if m.group(1) != '2004' and 'sky' in text.lower():
                rep.add('error', 'calendar', 'KF1 sky computed for %s; the game is 2004 (canon 2004-10-07 05:17)' % m.group(0), rel, ln, text,
                        expected='2004-10-07', fix='re-render the sky with pipeline/sky: moment_state("2004-10-07", "05:17")')
    if re.search(r'some decades ago|the year is never stated|oil lamps, gas lamps', text):
        rep.add('error', 'calendar', 'the story is set in autumn 2004 (signed); "some decades ago" / oil and gas lamps contradict it', rel, ln, text,
                expected='Saatli, autumn 2004 (never shown on screen); electricity; the lantern is his habit')
    if re.search(r'old moon low in the', text) and 'Consistency flag' not in text:
        rep.add('error', 'moon', 'at 05:17 on 7 Oct 2004 the moon is 44 % lit (last quarter 6 Oct), 57° high in the east; Venus is the bright thing low in the east',
                rel, ln, text, expected='a half moon high in the east; Venus low in the east')
    m = re.search(r'sun is about (\d+)° below', text)
    if m and sky is not None:
        got = sky.sun_alt('2004-10-07', '05:17')
        if abs(-int(m.group(1)) - got) > 1.0:
            rep.add('warn', 'sun', 'sun at 05:17 on 7 Oct is %.1f°, text "about %s° below"' % (got, m.group(1)), rel, ln, text, expected='%.0f°' % got)

    # --- Sadabad / İznik ---
    if re.search(r'Sadabad|Sâdâbâd', text) and 'research' not in lname:
        rep.add('error', 'fact', 'Sadabad: the candle-tortoise image is told as "derler ki", without Sadabad (editor item 24)', rel, ln, text,
                expected='"derler ki" (it is said), no place')
    if re.search(r'İznik', text) and 'research' not in lname:
        rep.add('error', 'fact', 'İznik tile on a provincial Aegean town: Kütahya (editor item 36)', rel, ln, text, expected='Kütahya')

    # --- the prologue's ending ---
    if re.search(r'getting on it|gets on the 05:30|boards the 05:30|she boards|ends boarding', text) and 'does not get on' not in text:
        rep.add('error', 'story', 'the prologue ends with her NOT getting on the 05:30 (SAATLI §4.7)', rel, ln, text,
                expected='she stands at its open door and does not get on; she pinches Lokum\'s candle at the cot')

    # --- day 40 is Bayram morning ---
    if re.search(r'the drum wakes her[^.\n]{0,60}last night of sahur', text):
        rep.add('error', 'calendar', 'no sahur on Bayram morning (14 Nov): the last drum is the night of 12/13 Nov; day 40 wakes to no drum',
                rel, ln, text, expected='04:20 no drum (the first morning in thirty without one)')
    if re.search(r'last iftar at 16:59 \(if arife\)', text):
        rep.add('warn', 'calendar', 'day 40 is Bayram, not arife: the last iftar is the dusk of day 39 (13 Nov, ~16:59), inside Nebahat\'s scene',
                rel, ln, text, expected='move to day 39')
    if re.search(r'That night, the first of Ramazan, the drum', text):
        rep.add('warn', 'calendar', 'with the canon count day 10 is Fri 15 Oct; the first sahur drum is the night of 14/15 Oct (day 9)', rel, ln, text,
                expected='the drum first heard far off on night 9; Hayri beside Cemil from night 10')
    if re.search(r'post-office clerk\'s widow', text):
        rep.add('warn', 'role', 'Nebahat: his Book says "Postacının dulu" (the postman\'s widow)', rel, ln, text, expected='the postman\'s widow')

    # --- event keywords near a date; honorifics; ages ---
    scan_events(rel, ln, text, canon, rep)
    scan_titles(rel, ln, text, canon, rep)
    scan_ages(rel, ln, text, canon, rep)


# ------------------------------------------------------------------------------------------------
# Dates near event keywords, honorifics, ages (added after the review of 2026-11-28: the checker must
# not depend on the exact strings it was first written for)
# ------------------------------------------------------------------------------------------------

LONG_MON = '(January|February|March|April|May|June|July|August|September|October|November|December|' \
           'Ocak|Şubat|Mart|Nisan|Mayıs|Haziran|Temmuz|Ağustos|Eylül|Ekim|Kasım|Aralık)'
ALL_MONTHS = dict(MONTHS)
ALL_MONTHS.update({'January': 1, 'Jan': 1, 'Ocak': 1, 'February': 2, 'Feb': 2, 'Şubat': 2, 'March': 3, 'Mar': 3,
                   'Mart': 3, 'April': 4, 'Apr': 4, 'Nisan': 4, 'May': 5, 'Mayıs': 5, 'July': 7, 'Jul': 7,
                   'Temmuz': 7, 'August': 8, 'Aug': 8, 'Ağustos': 8})
AMON_RE = '(' + '|'.join(sorted(ALL_MONTHS, key=len, reverse=True)) + ')'
_WDP = r'(?:' + WD_RE[1:-1] + r')\.?,?\s+'
RX_ISO = re.compile(r'\b(\d{4})-(\d\d)-(\d\d)\b')
RX_DOT = re.compile(r'\b(\d{1,2})\.(\d{1,2})\.(\d{4})\b')
RX_RANGE = re.compile(r'\b(?:' + _WDP + r')?(\d{1,2})(?:\s+' + AMON_RE + r'\w*)?\s*[–-]\s*(?:' + _WDP + r')?(\d{1,2})\s+' +
                      AMON_RE + r"(?:\w*|'\w+)(?:\s+(\d{4}))?")
RX_DM = re.compile(r'\b(\d{1,2})\s+' + AMON_RE + r"(?:\w*|'\w+)(?:\s+(\d{4}))?")
RX_MD = re.compile(r'\b' + LONG_MON + r'\s+(\d{1,2})(?:st|nd|rd|th)?\b(?![\d:.])')
CLAUSE_SPLIT = re.compile(r'[;|\n]|\.\s')


def find_dates(text):
    """[(start, end, date-or-None, explicit_year_or_None, is_range_end)] in text order."""
    out, used = [], []

    def free(a, b):
        return all(b <= u0 or a >= u1 for u0, u1 in used)

    def mk(y, m, d):
        try:
            return date(y, m, d)
        except ValueError:
            return None
    for m in RX_ISO.finditer(text):
        out.append((m.start(), m.end(), mk(int(m.group(1)), int(m.group(2)), int(m.group(3))), int(m.group(1)), False))
        used.append(m.span())
    for m in RX_DOT.finditer(text):
        if free(*m.span()):
            out.append((m.start(), m.end(), mk(int(m.group(3)), int(m.group(2)), int(m.group(1))), int(m.group(3)), False))
            used.append(m.span())
    for m in RX_RANGE.finditer(text):
        if not free(*m.span()):
            continue
        m2 = ALL_MONTHS[m.group(4)]
        m1 = ALL_MONTHS[m.group(2)] if m.group(2) else m2
        y = int(m.group(5)) if m.group(5) else None
        yy = y or year_near(text, m.start(), m.end())
        start_d, end_d = mk(yy, m1, int(m.group(1))), mk(yy, m2, int(m.group(3)))
        out.append((m.start(), m.start() + len(m.group(0).split('–')[0].split('-')[0]), start_d, y, end_d))
        out.append((m.end() - 1, m.end(), end_d, y, True))
        used.append(m.span())
    for rx, gd, gm, gy in ((RX_DM, 1, 2, 3), (RX_MD, 2, 1, None)):
        for m in rx.finditer(text):
            if not free(*m.span()):
                continue
            y = int(m.group(gy)) if gy and m.group(gy) else None
            yy = y or year_near(text, m.start(), m.end())
            out.append((m.start(), m.end(), mk(yy, ALL_MONTHS[m.group(gm)], int(m.group(gd))), y or (yy if yy != 2004 else None), False))
            used.append(m.span())
    out.sort(key=lambda t: t[0])
    return out


def clause_bounds(text, pos):
    a = 0
    for m in CLAUSE_SPLIT.finditer(text):
        if m.end() <= pos:
            a = m.end()
        elif m.start() >= pos:
            return a, m.start()
    return a, len(text)


BEFORE_GAP = re.compile(r'^[\s,(*—–-]*(?:day \d+,?\s*)?$')


def nearest_date(text, kstart, kend, dates, others, window=45):
    """The date a keyword speaks of: the first one after it in its clause (no other event keyword and no
    closing bracket between), else one directly before it (only punctuation or '(day N, ' between)."""
    a, b = clause_bounds(text, kstart)
    for d in dates:
        if d[0] >= kend and d[0] - kend <= window and d[1] <= b:
            gap = text[kend:d[0]]
            closes = gap.find(')') != -1 and (gap.find('(') == -1 or gap.find(')') < gap.find('('))
            if any(o[0] >= kend and o[1] <= d[0] for o in others) or closes:
                return None
            return d
        if d[0] >= kend:
            break
    before = [d for d in dates if d[1] <= kstart and kstart - d[1] <= window and d[0] >= a]
    if before and BEFORE_GAP.match(text[before[-1][1]:kstart]):
        return before[-1]
    return None


OTHER_DEAD = re.compile(r'Sevim|Feride|Lokum|Stavros|Signe|Halil|wife|mother|karısı|annesi|father|babası')


def event_rules(canon):
    cal = canon['calendar']
    r = cal['ramadan']
    d0 = D(r['start']) - timedelta(days=1)
    rng = (d0, D(r['bayram_day1']))
    return [
        ('death', re.compile(r'\b(?:died|dies|death|öldü|öldüğü|ölümü|vefat\w*)\b(?!\s+notice|\s+ilan)'), {D(cal['death']['date'])},
         'he died on Tue 5 Oct 2004 at 18:47'),
        ('ramadan start', re.compile(r'\b(?:Ramazan|Ramadan)\w*\s+(?:\w+\s+){0,2}?(?:began|begins|begin|started|starts|start|başladı|başlar|başlıyor|girdi)\b|'
                                     r'\bfirst day of (?:Ramazan|Ramadan)|\b1 Ramazan\b|Ramazan\'ın ilk günü|\bfirst fast\b|ilk oruç'),
         {D(r['start'])}, 'Ramadan 2004 began Fri 15 Oct (first sahur night 14/15 Oct)'),
        ('ramadan', re.compile(r'\b(?:Ramazan|Ramadan)\b(?!\s*(?:began|begins|starts|başladı))'), rng,
         'Ramadan 2004: 15 Oct - 13 Nov (first sahur night 14/15 Oct; Bayram 14 Nov)'),
        ('bayram', re.compile(r'(?<!Cumhuriyet )(?<!Kurban )(?<!Republic )\bBayram\w*'), {D(r['bayram_day1'])},
         'Ramazan Bayramı 2004 began Sun 14 Nov (= the kırkı)'),
        ('kırkı', re.compile(r'\bkırkı(?:n[ae]?|nı|ndan)?\b|\bfortieth\b|\b[Dd]ay 40\b|\bkırkıncı gün'), {D(cal['observances']['kirki']['date'])},
         'the kırkı is day 40 = Sun 14 Nov 2004, Bayram morning'),
        ('arife', re.compile(r'\b[Aa]rife\w*'), {D(r['arife'])}, 'arife = Sat 13 Nov 2004 (day 39)'),
        ('clock change', re.compile(r'\bclocks? (?:go|goes|went|going|gone|are put|were put|turn|turned) back|\bclocks back\b|\bClocks Back\b|'
                                    r'\bsaatler(?:in)? geri|\bSaatler Geri\b|\bclock[- ]change\b|\bsaat değişimi'),
         {D(cal['clock_change']['date']) - timedelta(days=1), D(cal['clock_change']['date'])},
         'the clocks went back in the night of 30/31 Oct 2004 (Sun 31 Oct, 02:00 EEST -> 01:00 EET)'),
    ]


HYPOTHETICAL = re.compile(r'\bif\b|\beğer\b|\bwould\b|\[\?|\bor Bayram\b|\bunder (?:the|a) (?:other|death) count')


def scan_events(rel, ln, text, canon, rep):
    rules = canon.setdefault('_event_rules', event_rules(canon))
    hits = []
    for name, rx, allowed, say in rules:
        for k in rx.finditer(text):
            hits.append((k.start(), k.end(), name, allowed, say))
    if not hits:
        return
    dates = find_dates(text)
    if not dates:
        return
    spans = [(h[0], h[1]) for h in hits]
    for ks, ke, name, allowed, say in hits:
        others = [sp for sp in spans if sp != (ks, ke)]
        nd = nearest_date(text, ks, ke, dates, others)
        if nd is None:
            continue
        _, _, dt, yr, end = nd
        if dt is None or end is True or (yr is not None and yr != 2004) or dt.year != 2004:
            continue
        a, b = clause_bounds(text, ks)
        clause = text[a:b]
        if name == 'death':
            if not (date(2004, 9, 1) <= dt <= date(2004, 12, 31)) or OTHER_DEAD.search(clause):
                continue
        if name == 'bayram' and re.search(r'second|third|ikinci|üçüncü|2nd|3rd|day 2|day 3', clause):
            continue
        lo, hi = dt, (end if isinstance(end, date) else dt)
        if isinstance(allowed, tuple):
            ok = allowed[0] <= lo <= allowed[1]
        else:
            ok = any(lo <= x <= hi for x in allowed)
        if not ok:
            sev = 'warn' if HYPOTHETICAL.search(clause) else 'error'
            rep.add(sev, 'event-date', '%s: the text puts it on %s %s%s' % (
                name, WD_NAMES[dt.weekday()], dt.isoformat(), ' (stated as a hypothesis)' if sev == 'warn' else ''),
                rel, ln, text, expected=say, fix='use the canon date (docs/design/canon.json calendar)')


HONORIFICS = r'(Usta|Bey|Efendi|Hanım|Amca|Ebe|Abla|Teyze|Dede|Dayı|Ağa)'


def scan_titles(rel, ln, text, canon, rep):
    for h in canon.get('households', []):
        title = h.get('title')
        if not title:
            continue
        name = h['name']
        suffix = title.split()[-1] if title.startswith(name + ' ') else None
        for m in re.finditer(r'\b' + name + r'\s+' + HONORIFICS + r'\b', text):
            if m.group(1) == suffix:
                continue
            wrong = m.group(0)
            if title in text and re.search('["“”]' + re.escape(wrong) + '["“”]', text):
                continue                         # a line that discusses the name ("the brief says \"Sabri Usta\"")
            rep.add('error', 'title', '"%s": canon form is "%s"' % (wrong, title), rel, ln, text, expected=title)


TR_TENS = {'on': 10, 'yirmi': 20, 'otuz': 30, 'kırk': 40, 'elli': 50, 'altmış': 60, 'yetmiş': 70, 'seksen': 80, 'doksan': 90}
TR_UNITS = {'bir': 1, 'iki': 2, 'üç': 3, 'dört': 4, 'beş': 5, 'altı': 6, 'yedi': 7, 'sekiz': 8, 'dokuz': 9}
TR_NUM = r'((?:' + '|'.join(TR_TENS) + r')(?:\s+(?:' + '|'.join(TR_UNITS) + r'))?|(?:' + '|'.join(TR_UNITS) + r'))'
AGE_NAMES = [('Sabri', 'sabri'), ('Rahmi', 'rahmi'), ('Cevdet', 'cevdet'), ('Hayri', 'hayri'), ('Hilmi', 'hilmi'), ('Meliha', 'meliha'),
             ('İsmail', 'ismail'), ('Saniye', 'saniye'), ('Nebahat', 'nebahat'), ('Kevser', 'kevser'), ('Elif', 'elif'),
             ('Lale', 'lale'), ('Feride', 'feride')]
NAME_TAIL = r"(?:\s+(?:" + HONORIFICS[1:-1] + r"))?\*{0,2}(?:'\w+)?"


def tr_num(s):
    parts = s.split()
    return sum(TR_TENS.get(p, 0) + TR_UNITS.get(p, 0) for p in parts)


def check_age(rel, ln, text, canon, rep, name, pid, age, at, numeral_guard=False, age_end=None):
    p = next((q for q in canon['people'] if q['id'] == pid), None)
    if not p or not p.get('born'):
        return
    a, b = clause_bounds(text, at)
    clause = text[a:b]
    if numeral_guard and (age <= 12 or re.search(r'numeral|dial|rakam|o\'clock|hour', clause)):
        return
    ae = age_end if age_end is not None else at
    ym = (re.match(r'^\s*(?:years old\s*)?(?:in|,? in|yaşında,?\s*)\s*(19[2-9]\d|200[0-4])\b', text[ae:ae + 24]) or
          re.search(r'\b(?:in|In)\s+(19[2-9]\d|200[0-4])\b[^.;|\n]{0,12}$', text[max(a, at - 30):at]) or
          re.search(r"\b(19[2-9]\d|200[0-4])(?:'\w+)?\s*$", text[max(a, at - 14):at]))
    if ym:
        y = int(ym.group(1))
        ok = {y - p['born'], y - p['born'] - 1}
        where = 'in %d' % y
    else:
        named = sorted(v for y, v in (p.get('ages') or {}).items() if y != '2004')
        ok = {2004 - p['born'], 2004 - p['born'] - 1} | set(named)
        where = 'in 2004 (or an age the canon names for another year: %s)' % named
    if p.get('died') and isinstance(p['died'], int) and not ym:
        ok |= {p['died'] - p['born'], p['died'] - p['born'] - 1}
    if age not in ok:
        rep.add('error', 'age', '%s is %d in the text; canon: born %d, so %s %s' % (name, age, p['born'], sorted(ok), where),
                rel, ln, text, expected=str(p.get('ages', {}).get('2004', '')))


def scan_ages(rel, ln, text, canon, rep):
    for name, pid in AGE_NAMES:
        nm = r'\*{0,2}\b' + name + NAME_TAIL
        for m in re.finditer(nm + r'\s*(,|\()\s*(\d{2})\b(?![:.]\d)(?!\s*(?:Oct|Nov|Ekim|Kasım|October|November|years|yıl|m\b|min|[–-]\d))', text):
            if m.group(1) == '(' and re.search(r'\bday|Oct|Nov|Ekim|Kasım|gün', text):
                continue                          # 'Nebahat (39)' in a calendar line is a day, not an age
            if int(m.group(2)) < 13:
                continue                          # '8 Cevdet, 12 Hayri': a numeral list, not an age
            check_age(rel, ln, text, canon, rep, name, pid, int(m.group(2)), m.start(), age_end=m.end())
        for m in re.finditer(nm + r'\s+(?:is|was|turns|turned|is now|was then)\s+(\d{1,2})\b(?![:.]\d)(?!\s*(?:Oct|Nov|October|November|years? (?:ago|later|before|after)|min|m\b|turns|times))', text):
            check_age(rel, ln, text, canon, rep, name, pid, int(m.group(1)), m.start(), numeral_guard=True, age_end=m.end())
        for m in re.finditer(nm + r"[^.;|\n]{0,30}?\b(\d{1,2})\s+yaşında", text):
            check_age(rel, ln, text, canon, rep, name, pid, int(m.group(1)), m.start(), age_end=m.end())
        for m in re.finditer(nm + r"[^.;|\n\d]{0,30}?\b" + TR_NUM + r"\s+yaşında", text):
            check_age(rel, ln, text, canon, rep, name, pid, tr_num(m.group(1)), m.start(), age_end=m.end())


HEAD_RE = re.compile(r'^#{2,4}\s+(\d{1,2})\s+·\s+(.*)$')


def scan_households(rel, lines, canon, rep):
    """'## 4 · Rahmi Usta — … · 04:00 / 16:00' headers, 'person rahmi: numeral 4, M 04:00, E 16:00' lines, and
    '**Who.** 58.' under a dossier header - all against canon households[] and people[]."""
    hh = canon.get('households', [])
    by_person = {h['id']: h for h in hh}
    by_person.update({h['person']: h for h in hh})
    cur = None
    for i, t in enumerate(lines, 1):
        h = HEAD_RE.match(t)
        if h:
            cur = None
            body = h.group(2)
            best = None
            for x in hh:
                k = body.find(x['name'])
                if k >= 0 and (best is None or k < best[0]):
                    best = (k, x)
            if best:
                x = best[1]
                cur = x['person']
                num = int(h.group(1))
                if x.get('numeral') is not None and num != x['numeral']:
                    rep.add('error', 'household', '%s: header numeral %d, canon %d' % (x['title'] or x['name'], num, x['numeral']),
                            rel, i, t, expected=str(x['numeral']))
                hm2 = re.search(r'(\d\d:\d\d)\s*/\s*(\d\d:\d\d)', body)
                if hm2 and x.get('M') and (hm2.group(1), hm2.group(2)) != (x['M'], x['E']):
                    rep.add('error', 'household', '%s: header hours %s / %s, canon %s / %s' % (
                        x['title'] or x['name'], hm2.group(1), hm2.group(2), x['M'], x['E']), rel, i, t, expected='%s / %s' % (x['M'], x['E']))
            continue
        m = re.match(r'^person\s+(\w+):\s*numeral\s+(\d+),\s*M\s+(\d\d:\d\d)(?:,\s*E\s+(\d\d:\d\d))?', t)
        if m and m.group(1) in by_person:
            x = by_person[m.group(1)]
            got = (int(m.group(2)), m.group(3), m.group(4) or x.get('E'))
            want = (x.get('numeral'), x.get('M'), x.get('E'))
            if got != want:
                rep.add('error', 'household', 'person %s: numeral %d, M %s, E %s; canon numeral %s, M %s, E %s' % ((m.group(1),) + got + want),
                        rel, i, t, expected='numeral %s, M %s, E %s' % want)
            continue
        m = re.match(r'^\*\*Who\.\*\*\s+(\d{2})\b', t)
        if m and cur:
            p = next((q for q in canon['people'] if q['id'] == cur), None)
            age = int(m.group(1))
            if p and p.get('born') and age not in (2004 - p['born'], 2004 - p['born'] - 1):
                rep.add('error', 'age', '%s: dossier age %d, canon %d (born %d)' % (p['name'], age, 2004 - p['born'], p['born']), rel, i, t,
                        expected=str(2004 - p['born']))


def scan_docs(root, canon, sky, rep):
    nfiles = 0
    for path in iter_files(root):
        rel = os.path.relpath(path, root).replace(os.sep, '/')
        if rel in OWN_FILES:
            continue
        try:
            with open(path, encoding='utf-8') as fh:
                lines = fh.read().split('\n')
        except (UnicodeDecodeError, OSError):
            continue
        nfiles += 1
        for i, t in enumerate(lines, 1):
            if len(t) > 6000:
                continue
            scan_line(rel, i, t, canon, sky, rep)
        scan_households(rel, lines, canon, rep)
    return nfiles


# ------------------------------------------------------------------------------------------------
# Output and self-test
# ------------------------------------------------------------------------------------------------

def run(root, canon_path, with_sky=True):
    with open(canon_path, encoding='utf-8') as fh:
        canon = json.load(fh)
    rep = Report(canon.get('superseded_documents', []))
    sky = Sky(canon['place']) if with_sky else None
    if with_sky:
        check_canon(canon, sky, rep)
    n = scan_docs(root, canon, sky, rep)
    return canon, rep, n


def print_report(rep, nfiles, secs, out=sys.stdout):
    order = {'error': 0, 'warn': 1, 'superseded': 2}
    items = sorted(rep.capped(), key=lambda it: (order[it['severity']], it['owner'], it['file'], it['line'] or 10**9))
    out.write('CANON CHECK - %d files scanned in %.1f s\n' % (nfiles, secs))
    out.write('errors %d  warnings %d  superseded %d\n\n' % (rep.count('error'), rep.count('warn'), rep.count('superseded')))
    cur = None
    for it in items:
        head = '%s / %s' % (it['severity'].upper(), it['owner'])
        if head != cur:
            out.write('== %s ==\n' % head)
            cur = head
        loc = '%s:%d' % (it['file'], it['line']) if it['line'] else it['file']
        out.write('- [%s] %s\n    at %s\n' % (it['kind'], it['message'], loc))
        if it['text']:
            out.write('    text: %s\n' % it['text'])
        if it['expected']:
            out.write('    canon: %s\n' % it['expected'])
        if it['fix']:
            out.write('    fix: %s\n' % it['fix'])
    out.write('\nRESULT: %s\n' % ('FAIL (%d open errors)' % rep.count('error') if rep.count('error') else 'OK'))


# The plants: every one must be caught on its own line, by the kind named. Ten come from the adversarial review of
# 2026-11-28 (only 2 of them were caught then); the rest are the original weekday and age plants.
PLANTS = [
    ('docs/design/PLANTED.md', 'She arrives on Tuesday 7 October at 05:17.', 'weekday'),
    ('docs/design/PLANTED.md', 'Ramazan began on Saturday 16 October 2004.', 'event-date'),
    ('docs/design/PLANTED.md', 'The kırkı falls on Monday 15 November, Bayram morning.', 'event-date'),
    ('docs/design/PLANTED.md', 'He died on Wednesday 6 October at 18:47.', 'event-date'),
    ('docs/design/PLANTED.md', 'The fortieth day is 13 November 2004.', 'event-date'),
    ('docs/design/PLANTED.md', 'Bayram: 2004-11-15.', 'event-date'),
    ('docs/design/PLANTED.md', 'The clocks went back on Sunday 24 October.', 'event-date'),
    ('docs/design/PLANTED.md', 'Lale is 29 when she comes home.', 'age'),
    ('docs/design/PLANTED.md', 'Sabri Efendi, 80, wound the clock.', 'age'),
    ('docs/design/PLANTED.md', 'Arife: Friday 12 November.', 'event-date'),
    ('docs/design/PLANTED.md', 'Rahmi 59 yaşında.', 'age'),
    ('docs/design/saatli/HOUSEHOLDS.md', '## 4 · Rahmi Usta — the baker · 05:00 / 17:00 · lavender', 'household'),
    ('docs/design/saatli/HOUSEHOLDS.md', '**Who.** 59. Bakes bread.', 'age'),
    ('docs/design/saatli/HOUSEHOLDS.md', 'person rahmi: numeral 4, M 05:00, E 17:00', 'household'),
    ('docs/design/saatli/HOUSEHOLDS.md', '## 9 · Meliha Hanım — the seamstress · 09:00 / 21:00', 'title'),
    ('docs/design/saatli/STORY_X.md', 'the oil can, the akşam ezan; *"Sabri Usta… çayın soğudu."* The oil can goes inside.', 'title'),
]
# Correct lines: none may produce an error or a warning.
CONTROLS = [
    'She arrives on Thursday 7 October at 05:17.',
    'Ramazan began Friday 15 October; the clocks went back on 31 October at 02:00.',
    'The kırkı falls on Sunday 14 November, Bayram morning.',
    'He died on Tuesday 5 October at 18:47, in his chair.',
    'Bayram: 2004-11-14. Arife: Saturday 13 November (day 39).',
    'arife Sat 13 Nov (day 39), kırkı Sun 14 Nov (day 40, Bayram).',
    '| **Ramazan** | Fri 15 – Sat 30 Oct (10–25) | the drum before sahur |',
    '| **Saatler Geri** | Sat 30 Oct – Sat 13 Nov (25–39) | the double 01:00 |',
    'the clock-change night (30/31 October), and the Republic Day flags on 29 October; Cumhuriyet Bayramı 29 Ekim.',
    'Lale is 31 and has worked nights for ten years; Lale, 18 in 1991, left on the 05:30.',
    'Sabri Efendi, 82, wound the clock; Rahmi Usta kneads; Bekçi Hayri whistles; Nebahat Hanım calls; Saniye Ebe stirs.',
    'Lale on sekiz yaşında, at the bus door. Hayri is 12 on the dial.',
    'Version 1 lights: 4 Rahmi, 8 Cevdet, 12 Hayri, 9 Meliha, 2 İsmail, 7 Nebahat; dark: 3 Kemal, 10 Kevser, 11 Selahattin.',
    '**Hilmi**, 78, clerk for thirty years at the station, closed in 1987.',
    'Sevim died in March 2004; Feride died in 1980.',
    'the death notice on 6 October, pinned to the plane tree.',
    '## 4 · Rahmi Usta — the baker · 04:00 / 16:00 · lavender',
    'person rahmi: numeral 4, M 04:00, E 16:00',
]


def self_test(canon_path, verbose=True):
    """Plant wrong weekdays, event dates, ages, hours and titles in documents, a wrong weekday and a wrong age in the
    canon; every plant must be caught, every control line must stay silent."""
    tmp = tempfile.mkdtemp(prefix='canon_selftest_')
    ok = True
    try:
        files = {}
        lines_of = []
        for rel, line, kind in PLANTS:
            files.setdefault(rel, []).append(line)
            lines_of.append((rel, len(files[rel]), kind, line))
        files['docs/design/CONTROL.md'] = CONTROLS
        for rel, lines in files.items():
            pth = os.path.join(tmp, rel)
            os.makedirs(os.path.dirname(pth), exist_ok=True)
            with open(pth, 'w', encoding='utf-8') as fh:
                fh.write('\n'.join(lines) + '\n')
        os.makedirs(os.path.join(tmp, 'docs/chapters'), exist_ok=True)
        with open(canon_path, encoding='utf-8') as fh:
            canon = json.load(fh)
        for p in canon['people']:
            if p['id'] == 'cevdet':
                p['ages']['2004'] = 66
        canon['calendar']['ramadan']['start_weekday'] = 'Saturday'
        cpath = os.path.join(tmp, 'canon.json')
        with open(cpath, 'w', encoding='utf-8') as fh:
            json.dump(canon, fh)
        _, rep, _ = run(tmp, cpath, with_sky=True)
        checks = []
        for rel, ln, kind, line in lines_of:
            hit = any(it['kind'] == kind and it['file'] == rel and it['line'] == ln and it['severity'] == 'error' for it in rep.items)
            checks.append(('plant caught [%s] %s' % (kind, line[:52]), hit))
        noise = [it for it in rep.items if it['file'] == 'docs/design/CONTROL.md']
        checks.append(('%d control lines silent' % len(CONTROLS), not noise))
        checks.append(('canon plant caught: Cevdet 66 in 2004',
                       any(it['kind'] == 'age' and it['file'] == 'canon.json' and 'Cevdet' in it['message'] for it in rep.items)))
        checks.append(('canon plant caught: Ramadan start "Saturday"',
                       any(it['kind'] == 'weekday' and it['file'] == 'canon.json' and 'ramadan' in it['message'] for it in rep.items)))
        checks.append(('the run fails (open errors)', rep.count('error') > 0))
        for label, cond in checks:
            if verbose:
                print('%-74s %s' % (label, 'yes' if cond else 'NO'))
            ok = ok and cond
        if noise and verbose:
            for it in noise:
                print('   noise:', it['kind'], it['line'], it['message'])
    finally:
        shutil.rmtree(tmp, ignore_errors=True)
    print('SELF-TEST %s (%d plants, %d controls)' % ('OK' if ok else 'FAILED', len(PLANTS) + 2, len(CONTROLS)))
    return ok


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    ap.add_argument('--root', default=REPO)
    ap.add_argument('--canon', default=os.path.join(REPO, 'docs/design/canon.json'))
    ap.add_argument('--json', help='also write the findings as JSON here')
    ap.add_argument('--self-test', action='store_true')
    a = ap.parse_args(argv)
    try:
        if a.self_test:
            return 0 if self_test(a.canon) else 1
        t0 = time.time()
        canon, rep, n = run(a.root, a.canon)
        print_report(rep, n, time.time() - t0)
        if a.json:
            with open(a.json, 'w', encoding='utf-8') as fh:
                json.dump(dict(errors=rep.count('error'), warnings=rep.count('warn'), superseded=rep.count('superseded'),
                               items=rep.items), fh, ensure_ascii=False, indent=1)
        return 1 if rep.count('error') else 0
    except Exception as e:  # the tool itself failed
        import traceback
        traceback.print_exc()
        print('CANON CHECK could not run: %s' % e)
        return 2


if __name__ == '__main__':
    sys.exit(main())
