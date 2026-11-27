"""Tests of the judge kit's core (sheet, thresholds, colour, strip, blind) and the frame and fx plug-ins.

    cd pipeline && /opt/sunturn/venv/bin/python -m unittest tests.test_judge tests.test_judge_meters -v
"""
import json
import os
import shutil
import sys
import tempfile
import unittest

import numpy as np
from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
PIPE = os.path.dirname(HERE)
REPO = os.path.dirname(PIPE)
sys.path.insert(0, PIPE)

from judge import blind, color, frame, frames, fx, sheet, strip, synth, thresholds  # noqa: E402

KF1 = os.path.join(REPO, "previews", "kf1")
REG = os.path.join(REPO, "previews", "judge", "kf1")


def load(p):
    return np.asarray(Image.open(p).convert("RGB"), np.float32) / 255.0


class TestCore(unittest.TestCase):
    def test_every_threshold_cites_a_bar_id(self):
        for k, v in thresholds.load().items():
            self.assertRegex(v["bar"], r"^[A-Z]{1,2}-\d+$", k)
            self.assertIn("P", v)
            self.assertTrue(v["lo"] is not None or v["hi"] is not None, k)

    def test_check_pass_is_a_python_bool(self):
        c = thresholds.check("frame.hue_band_share", np.float64(0.9))
        self.assertIs(c["pass"], False)
        self.assertIs(thresholds.check("frame.hue_band_share", 0.5)["pass"], True)
        self.assertIsNone(thresholds.check("frame.hue_band_share", None)["pass"])

    def test_sheet_writes_jpg_and_json(self):
        d = tempfile.mkdtemp()
        try:
            s = sheet.Sheet("t", "sub")
            s.panel(np.zeros((10, 20, 3)), "p")
            s.check("fx.flashes_per_s", 5)
            jpg, js = s.write(os.path.join(d, "x"))
            self.assertTrue(jpg.endswith("_report.jpg") and os.path.exists(jpg))
            data = json.load(open(js))
            self.assertFalse(data["pass"])
            self.assertEqual(data["checks"][0]["bar"], "FX-8")
        finally:
            shutil.rmtree(d)

    def test_oklab_white_and_black(self):
        lab = color.srgb_to_oklab(np.array([[1.0, 1.0, 1.0], [0.0, 0.0, 0.0]]))
        self.assertAlmostEqual(lab[0, 0], 1.0, places=3)
        self.assertAlmostEqual(lab[1, 0], 0.0, places=6)
        self.assertLess(abs(lab[0, 1]) + abs(lab[0, 2]), 1e-3)

    def test_ciede2000_sharma_pair(self):
        # Sharma, Wu, Dalal (2005) table 1, pair 1: dE00 = 2.0425
        d = color.ciede2000(np.array([50.0, 2.6772, -79.7751]), np.array([50.0, 0.0, -82.7485]))
        self.assertAlmostEqual(float(d), 2.0425, places=3)

    def test_wcag_black_white(self):
        self.assertAlmostEqual(float(color.contrast_ratio(np.ones(3), np.zeros(3))), 21.0, places=2)

    def test_cvd_keeps_greys(self):
        g = np.array([0.5, 0.5, 0.5])
        for k in ("protan", "deutan", "tritan"):
            self.assertLess(float(np.abs(color.simulate(g, k) - g).max()), 0.01)


class TestStrip(unittest.TestCase):
    def test_dump_clip_has_masks_points_events(self):
        c = frames.from_dump(synth.walk_dump(), dt=1 / 15.0, height_px=120)
        self.assertEqual(len(c), len(c.masks))
        self.assertIn("pelvis", c.points)
        self.assertTrue(any(lab == "walk_b" for _, lab in c.events))
        self.assertAlmostEqual(c.dt, 1 / 15.0)

    def test_strip_sheet_panels(self):
        c = frames.from_dump(synth.walk_dump(), dt=1 / 15.0, height_px=120)
        sh = strip.strip_sheet(c, "t")
        caps = " ".join(cap for _, cap in sh.panels)
        for word in ("contact sheet", "onion skin", "194 px", "40 px", "spacing chart", "timing bar"):
            self.assertIn(word, caps)

    def test_silhouette_row_height(self):
        c = frames.from_dump(synth.walk_dump(), dt=1 / 15.0, height_px=200)
        row = strip.silhouette_row(c.pick(4), 40)
        self.assertGreaterEqual(row.height, 40)
        self.assertLess(row.height, 60)

    def test_images_with_alpha_give_masks(self):
        d = tempfile.mkdtemp()
        try:
            for k in range(3):
                im = Image.new("RGBA", (40, 30), (0, 0, 0, 0))
                im.paste((200, 200, 200, 255), (10 + k, 5, 20 + k, 25))
                im.save(os.path.join(d, "%d.png" % k))
            c = frames.from_images(os.path.join(d, "*.png"), 0.1)
            self.assertIsNotNone(c.masks)
            self.assertEqual(int(c.masks[0].sum()), 200)
        finally:
            shutil.rmtree(d)


class TestFrame(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.clean = synth.clean_night()
        cls.sh_clean = frame.analyse(cls.clean, None, True, "clean")

    def failed(self, sh):
        return {c["key"] for c in sh.checks if c["pass"] is False}

    def test_clean_synthetic_reports_no_fault(self):
        self.assertEqual(self.failed(self.sh_clean), set())

    def test_planted_dead_band(self):
        sh = frame.analyse(synth.plant_dead_band(self.clean), None, True)
        self.assertIn("frame.dead_bands", self.failed(sh))

    def test_planted_single_hue(self):
        sh = frame.analyse(synth.plant_monochrome(self.clean), None, True)
        self.assertGreater(sh.data["hue_band_share"], 0.85)

    def test_planted_bright_sky(self):
        sh = frame.analyse(synth.plant_bright_sky(self.clean), None, True)
        self.assertIn("frame.sky_minus_wall_L", self.failed(sh))

    def test_letterbox_found(self):
        img = np.zeros((100, 160, 3), np.float32)
        img[20:80] = 0.4
        self.assertEqual(frame.letterbox(img), (20, 80))

    @unittest.skipUnless(os.path.exists(os.path.join(KF1, "pass_10_A.jpg")), "KF1 frames absent")
    def test_kf1_A_dead_lower_band(self):
        sh = frame.analyse(load(os.path.join(KF1, "pass_10_A.jpg")), json.load(open(os.path.join(REG, "regions_A.json"))), True)
        self.assertIn("frame.dead_bands", self.failed(sh))
        self.assertTrue(set(sh.data["dead_tenths"]) & {7, 8, 9})

    @unittest.skipUnless(os.path.exists(os.path.join(KF1, "pass_10_B.jpg")), "KF1 frames absent")
    def test_kf1_B_one_hue_and_bright_sky(self):
        sh = frame.analyse(load(os.path.join(KF1, "pass_10_B.jpg")), json.load(open(os.path.join(REG, "regions_B.json"))), True)
        f = self.failed(sh)
        self.assertGreater(sh.data["hue_band_share"], 0.85)
        self.assertIn("frame.sky_minus_wall_L", f)
        self.assertGreater(sh.data["sky_L"], sh.data["wall_L"])


class TestFx(unittest.TestCase):
    def test_2hz_sinusoid_reads_2hz(self):
        c = synth.flicker_clip(2.0, 0.05)
        f, _ = fx.peak_frequency(fx.region_series(c, synth.FLAME), c.dt)
        self.assertAlmostEqual(f, 2.0, delta=0.05)

    def test_light_and_wall_correlate(self):
        c = synth.flicker_clip(2.0, 0.05)
        r = fx.correlation(fx.region_series(c, synth.FLAME), fx.region_series(c, synth.WALL))
        self.assertGreater(r, 0.95)

    def test_5hz_strobe_fails_flash_meter(self):
        worst, _, _ = fx.flash_count(synth.strobe_clip(5.0).frames, 1 / 60)
        self.assertGreater(worst, 3)

    def test_2hz_strobe_passes_flash_meter(self):
        worst, _, _ = fx.flash_count(synth.strobe_clip(2.0).frames, 1 / 60)
        self.assertLessEqual(worst, 3)

    def test_planted_pop_found_at_its_frame(self):
        sh, pops = fx.pop_sheet(synth.pop_clip(pop_frame=50), {"flame": synth.FLAME})
        self.assertIn(50, pops["flame"])

    def test_sixpx_sheet_hides_names(self):
        d = tempfile.mkdtemp()
        try:
            sh, key = fx.sixpx_sheet(synth.clean_night(), {"lantern": (0.25, 0.5, 0.35, 0.7), "window": (0.7, 0.4, 0.8, 0.56)},
                                     key_path=os.path.join(d, "k.json"))
            caps = [cap for _, cap in sh.panels]
            self.assertEqual(sorted(caps), ["A", "B"])
            self.assertEqual(sorted(key.values()), ["lantern", "window"])
        finally:
            shutil.rmtree(d)


class TestBlind(unittest.TestCase):
    def test_prepare_is_neutral_and_shuffled(self):
        d = tempfile.mkdtemp()
        src = os.path.join(d, "sunturn_kf1_secret.png")
        Image.new("RGB", (32, 18), (40, 50, 60)).save(src)
        res = os.path.join(d, "res")
        folder = tempfile.mkdtemp(prefix="v", dir="/tmp")
        try:
            folder, key = blind.prepare([src, src], "frame", res, 5, seed=1, folder=folder)
            names = os.listdir(folder)
            self.assertEqual(sorted(names), ["1.jpg", "2.jpg"])
            for bad in ("sunturn", "gundondu", "judge", "kf1", "blind", "test"):
                self.assertNotIn(bad, folder.lower())
            prompt = open(os.path.join(res, "PROMPT.txt"), encoding="utf-8").read()
            self.assertIn("Bölüm 1", prompt)
            self.assertIn("Part 2", prompt)
            self.assertNotIn("sunturn", prompt.lower())
        finally:
            shutil.rmtree(d)
            shutil.rmtree(folder, ignore_errors=True)

    def test_scorer_finds_banned_and_intent(self):
        d = tempfile.mkdtemp()
        try:
            os.makedirs(os.path.join(d, "answers"))
            json.dump({"discipline": "karalti", "banned": blind.BANNED["karalti"],
                       "intent": {"person": ["person", "insan"], "man": ["man="]}}, open(os.path.join(d, "key.json"), "w"))
            open(os.path.join(d, "answers", "V1.txt"), "w").write("It looks like a ghost of a person.\nA woman in many layers.")
            open(os.path.join(d, "answers", "V2.txt"), "w").write("Bir insan, belki yaşlı bir kadın; canavarı değil.")
            out = blind.score(d)
            self.assertEqual(out["banned_viewers"], 2)          # 'ghost' and 'canavar' (a denial still counts)
            self.assertEqual(out["intent_counts"]["person"], 2)
            self.assertEqual(out["intent_counts"]["man"], 0)    # 'woman' and 'many' are not 'man'
        finally:
            shutil.rmtree(d)

    def test_questions_exist_in_both_languages(self):
        for disc, q in blind.QUESTIONS.items():
            for part in ("unprompted", "prompted"):
                for tr, en in q[part]:
                    self.assertTrue(tr and en, disc)
            self.assertIn(disc, blind.BANNED)


if __name__ == "__main__":
    unittest.main()
