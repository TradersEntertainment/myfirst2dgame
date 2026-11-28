"""Tests of the canon checker (pipeline/story/canon_check.py). Plain unittest, no network, < 30 s.

    cd pipeline && /opt/sunturn/venv/bin/python -m unittest tests.test_canon -v
"""
import json
import os
import shutil
import sys
import tempfile
import time
import unittest

HERE = os.path.dirname(os.path.abspath(__file__))
PIPELINE = os.path.dirname(HERE)
REPO = os.path.dirname(PIPELINE)
sys.path.insert(0, PIPELINE)

from story import canon_check as cc  # noqa: E402

CANON = os.path.join(REPO, 'docs', 'design', 'canon.json')

# One line per fix the brief says the checker must surface (copied from tonight's documents), plus clean lines.
KNOWN_BAD = {
    'previews/kf1/PASSES.md': '| 11 B | the REAL sky of 05:17 on 2026-10-05 at 38.45 N from the Hipparcos stars |',
    'docs/design/NOTEBOOK.md': '- **The back pocket.** In P Lale puts her return ticket in it (*İstanbul — Pazar 22.00*).',
    'docs/chapters/P_saatli.md': '  through the bakery window. She walks to the 05:30 bus; getting on it, she looks back.',
    'docs/design/DIRECTION_V2.md': 'the gardens of Sadabad were lit in the Tulip Era. İznik-blue tile and hand-painted signs. '
                                   'Saatli, some decades ago: oil lamps, gas lamps, wind-up clocks.',
    'docs/design/saatli/X_ezan.md': 'tractors to the olives, the öğle ezan at 12:58 [S], the school bell.',
    'docs/design/DIRECTOR_NOTES.md': 'the real stars of a late-October 05:15 at 38.5° N, and an old moon low in the east.',
    'docs/design/saatli/X_story.md': '### P · Thursday 7 October, 05:17 — the third day\n### Day 39 · Friday 12 November\n'
                                     '27.1 At 04:00 the clocks go back to 03:00: 03:00 happens twice.\n'
                                     '40.1 04:20: the drum wakes her: Cemil and Hayri on the last night of sahur.',
}
KNOWN_KINDS = {
    'previews/kf1/PASSES.md': {'calendar'},
    'docs/design/NOTEBOOK.md': {'ticket'},
    'docs/chapters/P_saatli.md': {'story'},
    'docs/design/DIRECTION_V2.md': {'fact', 'calendar'},
    'docs/design/saatli/X_ezan.md': {'ezan'},
    'docs/design/DIRECTOR_NOTES.md': {'calendar', 'moon'},
    'docs/design/saatli/X_story.md': {'day-count', 'clock-change', 'calendar'},
}
CLEAN = ('He died on Tuesday 5 October at 18:47. Ramazan began Friday 15 October; Bayram fell on Sunday 14 November.\n'
         'The ink on her hand: Paz 23.45 / 17. True noon 12:58; the öğle ezanı a few minutes after one.\n'
         '### Day 40 · the fortieth (Sunday 14 November)\n| Mon–Sat 29 Nov–4 Dec (34–39) | short days |\n'
         'Nebahat (39) in the calendar line of day 39.\n')


def make_tree(files):
    tmp = tempfile.mkdtemp(prefix='canon_test_')
    for rel, text in files.items():
        p = os.path.join(tmp, rel)
        os.makedirs(os.path.dirname(p), exist_ok=True)
        with open(p, 'w', encoding='utf-8') as fh:
            fh.write(text + '\n')
    return tmp


class TestCanon(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        with open(CANON, encoding='utf-8') as fh:
            cls.canon = json.load(fh)

    def test_canon_recomputes_clean(self):
        rep = cc.Report()
        cc.check_canon(self.canon, cc.Sky(self.canon['place']), rep)
        errs = [it for it in rep.items if it['severity'] == 'error']
        self.assertEqual(errs, [], errs)

    def test_count_rule(self):
        self.assertEqual(cc.mourning_date(self.canon, 1).isoformat(), '2004-10-06')
        self.assertEqual(cc.mourning_date(self.canon, 2).isoformat(), '2004-10-07')
        self.assertEqual(cc.mourning_date(self.canon, 40).isoformat(), '2004-11-14')

    def test_self_test(self):
        self.assertTrue(cc.self_test(CANON))

    def test_planted_errors_fail_the_run(self):
        tmp = make_tree({'docs/design/A.md': 'She came on Tuesday 7 October.',
                         'docs/design/saatli/HOUSEHOLDS.md': '## 8 · Cevdet Bey — the grocer\n**Who.** 66; widower.'})
        try:
            _, rep, _ = cc.run(tmp, CANON, with_sky=False)
            kinds = {(it['kind'], it['file']) for it in rep.items if it['severity'] == 'error'}
            self.assertIn(('weekday', 'docs/design/A.md'), kinds)
            self.assertIn(('age', 'docs/design/saatli/HOUSEHOLDS.md'), kinds)
        finally:
            shutil.rmtree(tmp)

    def test_known_fixes_surface(self):
        tmp = make_tree(KNOWN_BAD)
        try:
            _, rep, _ = cc.run(tmp, CANON, with_sky=False)
            for rel, kinds in KNOWN_KINDS.items():
                got = {it['kind'] for it in rep.items if it['file'] == rel and it['severity'] == 'error'}
                self.assertTrue(kinds <= got, '%s: expected %s, got %s' % (rel, kinds, got))
        finally:
            shutil.rmtree(tmp)

    def test_clean_lines_pass(self):
        tmp = make_tree({'docs/design/CLEAN.md': CLEAN})
        try:
            _, rep, _ = cc.run(tmp, CANON, with_sky=False)
            self.assertEqual([it for it in rep.items if it['severity'] == 'error'], [])
        finally:
            shutil.rmtree(tmp)

    def test_superseded_does_not_fail(self):
        tmp = make_tree({'docs/design/saatli/entry_A-dial.md': 'the öğle ezan at 12:58 [S]'})
        try:
            _, rep, _ = cc.run(tmp, CANON, with_sky=False)
            self.assertEqual(rep.count('error'), 0)
            self.assertGreaterEqual(rep.count('superseded'), 1)
        finally:
            shutil.rmtree(tmp)

    def test_review_plants_each_caught(self):
        """The ten contradictions of the 2026-11-28 review, each on its own, each caught by the kind named."""
        for rel, line, kind in cc.PLANTS:
            if line.startswith('**Who.**'):           # a dossier age needs its header
                line = '## 4 · Rahmi Usta — the baker · 04:00 / 16:00\n' + line
            tmp = make_tree({rel: line})
            try:
                _, rep, _ = cc.run(tmp, CANON, with_sky=False)
                got = {it['kind'] for it in rep.items if it['severity'] == 'error' and it['file'] == rel}
                self.assertIn(kind, got, '%r: got %s' % (line, got))
            finally:
                shutil.rmtree(tmp)

    def test_controls_silent(self):
        tmp = make_tree({'docs/design/CONTROL.md': '\n'.join(cc.CONTROLS)})
        try:
            _, rep, _ = cc.run(tmp, CANON, with_sky=False)
            self.assertEqual([(it['line'], it['message']) for it in rep.items], [])
        finally:
            shutil.rmtree(tmp)

    def test_calendar_state_rows_are_relabelled_never_moved(self):
        tmp = make_tree({'docs/design/S.md': '| **Ramazan** | Fri 15 – Sat 30 Oct (11–26) | the drum |'})
        try:
            _, rep, _ = cc.run(tmp, CANON, with_sky=False)
            fixes = [it['fix'] for it in rep.items if it['kind'] == 'day-count']
            self.assertTrue(fixes)
            for f in fixes:
                self.assertIn('re-label only', f)
                self.assertNotIn('move it to', f)
        finally:
            shutil.rmtree(tmp)

    def test_canon_acts_follow_the_calendar(self):
        acts = {a['id']: a for a in self.canon['acts']}
        self.assertEqual(acts['II']['first'], self.canon['calendar']['ramadan']['start'])
        self.assertEqual(cc.D(acts['I']['last']) + cc.timedelta(days=1), cc.D(acts['II']['first']))
        self.assertEqual(acts['III']['name_tr'], 'Saatler Geri')

    def test_households_in_canon(self):
        nums = [h['numeral'] for h in self.canon['households'] if h.get('numeral')]
        self.assertEqual(sorted(nums), list(range(1, 13)))
        titles = {h['id']: h['title'] for h in self.canon['households']}
        self.assertEqual(titles['sabri'], 'Sabri Efendi')
        self.assertEqual(titles['rahmi'], 'Rahmi Usta')

    def test_name_discussion_is_not_a_title_error(self):
        tmp = make_tree({'docs/design/N.md': '- **The name:** the task brief says "Sabri Usta"; the bible insists on **Sabri Efendi**.'})
        try:
            _, rep, _ = cc.run(tmp, CANON, with_sky=False)
            self.assertEqual([it for it in rep.items if it['kind'] == 'title'], [])
        finally:
            shutil.rmtree(tmp)

    def test_full_run_under_30_s(self):
        t0 = time.time()
        _, rep, n = cc.run(REPO, CANON)
        self.assertLess(time.time() - t0, 30.0)
        self.assertGreater(n, 20)


if __name__ == '__main__':
    unittest.main()
