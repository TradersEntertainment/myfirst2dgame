"""Tests of the flame reference model (FLAME_BOOK §3-§4). Run:
    cd pipeline && /opt/sunturn/venv/bin/python previz/flame/test_flame_model.py
"""
import json
import os
import sys
import unittest

import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.normpath(os.path.join(HERE, '..', '..')))
import flame_model as fm  # noqa: E402
from judge import fx  # noqa: E402


class TestFlame(unittest.TestCase):
    def test_deterministic(self):
        a = fm.run_script('lantern', [(0.5, 'gutter', 1.0), (1.0, 'state', fm.BLOWOUT)], 3.0, seed=4)
        b = fm.run_script('lantern', [(0.5, 'gutter', 1.0), (1.0, 'state', fm.BLOWOUT)], 3.0, seed=4)
        self.assertEqual(json.dumps(a, default=str), json.dumps(b, default=str))

    def test_hash_bits(self):
        # the integer hash is the contract with C++ / HLSL: pin three values
        self.assertEqual([int(x) for x in fm.hash_u32([0, 1, 12345])], [0, 1753845952, 2435775735])

    def test_idle_band(self):
        for ft in ('lokum', 'taper', 'pole', 'lantern', 'oil_lamp'):
            for seed in (3, 8, 21):
                I = np.array([v['intensity'] for v in fm.run_script(ft, [], 20.0, fps=30, seed=seed)])
                self.assertLessEqual(fx.band_amplitude(I[:240], 1 / 30), 0.08, ft)
                self.assertTrue(0.5 <= fx.peak_frequency(I[:240], 1 / 30)[0] <= 3.0, (ft, seed))
                self.assertTrue(0.90 < I.min() and I.max() < 1.10, (ft, seed, I.min(), I.max()))

    def test_lean(self):
        v = fm.run_script('lokum', [], 3.0, fps=120, carrier=lambda t: 1.0 if t >= 0.5 else 0.0)
        L = np.array([x['lean'] for x in v])[60:]
        tgt = -fm.LEAN_PER_MS
        half = np.argmax(L < tgt * 0.5) / 120
        self.assertLess(half, 0.1)
        over = L.min() / tgt - 1
        self.assertTrue(0.05 < over < 0.35)
        settle = [k for k in range(len(L)) if np.all(np.abs(L[k:] - tgt) < 0.05 * abs(tgt))][0] / 120
        self.assertTrue(0.4 <= settle <= 0.8, settle)

    def test_gutter_floor_and_recovery(self):
        v = fm.run_script('lantern', [(0.5, 'gutter', 1.0)], 2.0, fps=120)
        I = np.array([x['intensity'] for x in v])
        self.assertGreaterEqual(I.min(), 0.58)
        self.assertGreater(I[int(1.3 * 120)], 0.92)

    def test_bloom_curve(self):
        self.assertAlmostEqual(fm.bloom_curve(0.12), 0.3, places=2)
        self.assertAlmostEqual(fm.bloom_curve(0.40), 1.25, places=2)
        self.assertAlmostEqual(fm.bloom_curve(0.80), 1.0, places=2)

    def test_no_cut(self):
        # FX-3 "none is a cut": no state change moves intensity by more than 0.25 between two 60 fps frames
        # (the pinch and the cap included, since the close-out of 2026-11-28), and at the game's 30 fps no
        # single frame step makes more than 40 % of the whole change
        for st in (fm.KINDLE, fm.BLOOM, fm.SNUFF, fm.BLOWOUT, fm.CAP, fm.PINCH):
            start = fm.OUT if st == fm.KINDLE else fm.BURN
            I = np.array([v['intensity'] for v in fm.run_script('taper', [(0.5, 'state', st)], 2.0, fps=60, state=start)])
            self.assertLessEqual(np.abs(np.diff(I)).max(), 0.25, fm.STATE_NAMES[st])
            I30 = np.array([v['intensity'] for v in fm.run_script('taper', [(0.5, 'state', st)], 2.0, fps=30, state=start)])
            share = np.abs(np.diff(I30)).max() / (I30.max() - I30.min())
            self.assertLess(share, 0.40, (fm.STATE_NAMES[st], share))

    def test_card_zones(self):
        p = dict(lean=0.0, height=1.0, intensity=1.0, state=fm.BURN, state_t=1.0)
        rgb, a = fm.shade_card(p, 'lantern', (96, 108))
        lum = rgb @ np.array([0.2126, 0.7152, 0.0722])
        r, c = np.unravel_index(np.argmax(lum), lum.shape)
        # brightest point on the axis, in the lower-middle of the flame (not at the base, not a disc)
        self.assertLess(abs(c - 47.5), 6)
        ys = np.where(a.max(1) > 0.5)[0]
        xs = np.where(a.max(0) > 0.5)[0]
        self.assertGreater(len(ys) / len(xs), 1.0 * (2.0 / 2.25) * 1.5)   # taller than wide (card units)
        # blue at the base
        base_rows = rgb[ys.max() - 3:ys.max() + 1]
        self.assertGreater(base_rows[..., 2].sum(), base_rows[..., 0].sum() * 0.3)


if __name__ == '__main__':
    unittest.main()
