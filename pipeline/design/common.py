"""Shared helpers for the play-content-book checkers (package play-content-books, 2026-11-28).

Türkçe: Bu modül tasarım verisini (pipeline/design/data/books.json) okur ve saat kurallarının
(MECHANIC R5.2 sessiz havuz, R7 bantlar, R7.5 iki yan) küçük bir kopyasını verir. Bu bir tasarım
modelidir, çekirdek değildir: st_sim Saatli'yi ifade edebildiğinde (docs/design/requests.md) onun
yerini çekirdeğin çözümleri alır.

Run any checker from the repository root with /opt/sunturn/venv/bin/python pipeline/design/<name>.py
"""
import json
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
PIPELINE = os.path.dirname(HERE)
REPO = os.path.dirname(PIPELINE)
DATA = os.path.join(HERE, 'data', 'books.json')
OUT = os.path.join(REPO, 'previews', 'design')

if PIPELINE not in sys.path:
    sys.path.insert(0, PIPELINE)

# MECHANIC R7.1 bands: (start hour, band) in order; band 0 wraps over midnight.
BAND_EDGES = [(0.0, 0), (4.0, 1), (5.75, 2), (8.5, 3), (15.5, 4), (19.5, 5), (21.0, 6), (23.0, 0)]
BAND_NAMES = {0: 'night/green', 1: 'before dawn/lavender', 2: 'dawn/rose', 3: 'day/white-gold',
              4: 'sunset/honey', 5: 'blue hour/blue', 6: 'evening/vermilion'}
QUIET_H = 0.25  # R5.2


def load():
    with open(DATA, encoding='utf-8') as f:
        return json.load(f)


def hours(hhmm):
    h, m = hhmm.split(':')
    return (int(h) + int(m) / 60.0) % 24.0


def fmt(h):
    h = h % 24.0
    hh = int(h)
    mm = int(round((h - hh) * 60))
    if mm == 60:
        hh, mm = (hh + 1) % 24, 0
    return '%02d:%02d' % (hh, mm)


def band(h):
    h = h % 24.0
    b = 0
    for start, bb in BAND_EDGES:
        if h >= start:
            b = bb
    return b


def morning_side(h):
    return band(h) in (1, 2, 3)


def circ_diff(a, b):
    d = abs((a - b) % 24.0)
    return min(d, 24.0 - d)


def quiet(flame_h, sky_h):
    return circ_diff(flame_h, sky_h) <= QUIET_H + 1e-9


def ensure_out():
    os.makedirs(OUT, exist_ok=True)
    return OUT


def in_count(row, count_set):
    """count_set 'six' = core + town; 'eight' = + stretch; 'all' = + dark."""
    c = row.get('count', 'core')
    if count_set == 'six':
        return c in ('core', 'town')
    if count_set == 'eight':
        return c in ('core', 'town', 'stretch')
    return True


class Report(object):
    """Collects PASS / FAIL / WARN lines; exit code 1 on any FAIL."""

    def __init__(self, name):
        self.name = name
        self.lines = []
        self.fails = 0
        self.warns = 0

    def ok(self, msg):
        self.lines.append('PASS  ' + msg)

    def fail(self, msg):
        self.fails += 1
        self.lines.append('FAIL  ' + msg)

    def warn(self, msg):
        self.warns += 1
        self.lines.append('WARN  ' + msg)

    def note(self, msg):
        self.lines.append('      ' + msg)

    def text(self):
        head = '== %s: %d FAIL, %d WARN ==' % (self.name, self.fails, self.warns)
        return '\n'.join([head] + self.lines)

    def write(self, fname):
        ensure_out()
        with open(os.path.join(OUT, fname), 'w', encoding='utf-8') as f:
            f.write(self.text() + '\n')
