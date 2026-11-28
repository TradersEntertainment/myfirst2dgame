"""Tests of the judge kit's motion, audio, ux and text plug-ins on planted faults.

    cd pipeline && /opt/sunturn/venv/bin/python -m unittest tests.test_judge_meters -v
"""
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile
import unittest

import numpy as np
import soundfile as sf
from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
PIPE = os.path.dirname(HERE)
REPO = os.path.dirname(PIPE)
sys.path.insert(0, PIPE)

from judge import audio, frames, motion, synth, text, ux  # noqa: E402

FIX = os.path.join(PIPE, "judge", "fixtures")
from judge.selftest import PLANTED_GLYPHS  # noqa: E402


def failed(sh):
    return {c["key"] for c in sh.checks if c["pass"] is False}


class TestMotion(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.clean = motion.analyse(synth.walk_dump(), "clean")

    def test_clean_walk_passes(self):
        self.assertEqual(failed(self.clean), set())

    def test_sliding_foot_fails(self):
        sh = motion.analyse(synth.walk_dump(slide_mm=20), "slide")
        self.assertIn("motion.foot_drift_loop_mm", failed(sh))
        self.assertAlmostEqual(max(c["drift_mm"] for c in sh.data["contacts"]), 20, delta=2)

    def test_100mm_pop_fails_and_reads_100mm(self):
        sh = motion.analyse(synth.walk_dump(pop_mm=100), "pop")
        self.assertIn("motion.pop_body_mm", failed(sh))
        w = max(sh.data["pops"], key=lambda p: p["excess_mm"])
        self.assertEqual(w["joint"], "hand_l")
        self.assertAlmostEqual(w["excess_mm"], 100, delta=5)

    def test_twin_fails(self):
        self.assertIn("motion.twin_corr", failed(motion.analyse(synth.walk_dump(twin=True), "twin")))

    def test_pelvis_bob_measured(self):
        bob, _ = motion.pelvis_bob(motion.Dump(synth.walk_dump()), "walk")
        self.assertAlmostEqual(bob, 0.04, delta=0.003)

    def test_jelly_braid_fails_settle_and_frequency(self):
        js = synth.walk_dump(seconds=4.0, stop_at=1.0, braid_zeta=0.04, braid_freq=0.6)
        sh = motion.analyse(js, "jelly", settle=js, t_stop=1.0, design={"braid": 0.9})
        f = failed(sh)
        self.assertIn("motion.settle_half_swings", f)
        self.assertIn("motion.spring_freq_err", f)

    def test_good_braid_frequency_within_15_percent(self):
        js = synth.walk_dump(seconds=4.0, stop_at=1.0, braid_zeta=0.35)
        st = motion.spring_stats(motion.tip_angle_side(motion.Dump(js), "braid"), motion.Dump(js).t, 1.0, 0.9)
        self.assertLess(st["freq_err"], 0.15)

    def test_core_step_braid_reads_049_hz(self):
        # review finding: the side-view world angle read this braid at 1.695 Hz; charmotion reads 0.492 Hz
        D = motion.Dump(frames.load_dump(os.path.join(FIX, "core_step_braid.json.gz")))
        st = motion.spring_stats(motion.tip_angle_parent(D, "braid", 1.67), D.t, 1.67, 0.9)
        self.assertAlmostEqual(st["freq_hz"], 0.49, delta=0.05)
        self.assertAlmostEqual(st["first_swing_deg"], 35.4, delta=1.0)
        self.assertEqual(st["half_swings_to_settle"], 2)
        sl = motion.spring_stats(motion.tip_angle_parent(D, "strand_l", 1.67), D.t, 1.67)
        self.assertAlmostEqual(sl["freq_hz"], 2.12, delta=0.15)              # charmotion: 2.122

    def test_settled_coat_has_no_frequency(self):
        # a coat that creeps back without crossing its rest has no swing; float noise must not invent one
        D = motion.Dump(frames.load_dump(os.path.join(FIX, "core_step_braid.json.gz")))
        st = motion.spring_stats(motion.tip_angle_parent(D, "coat_fl", 1.67), D.t, 1.67)
        self.assertIsNone(st["freq_hz"])

    def test_head_lag_known(self):
        for lag in (0.0, 0.05, 0.1):
            _, ms = motion.pelvis_bob(motion.Dump(synth.walk_dump(head_lag_s=lag)), "walk")
            self.assertAlmostEqual(ms, 1000 * lag, delta=17)                 # one frame at 60 Hz

    def test_agrees_with_charmotion_on_stored_dump(self):
        from charmotion import measure as CM
        js = frames.load_dump(os.path.join(FIX, "keyed_proto_body.json.gz"))
        D = motion.Dump(js)
        kit = {(c["foot"], round(c["t0"], 3)): c["drift_mm"] for c in motion.foot_contacts(D)}
        ref, _ = CM.foot_slide(js)
        for side in ("l", "r"):
            for t0, clip, mm in ref[side]:
                if clip in ("walk", "run_keyed") and mm > 5:
                    k = kit[(side, t0)]
                    self.assertGreaterEqual(k, mm - 0.1)                     # the kit adds sideways drift
                    self.assertLess(k, mm * 1.10 + 0.5)
        raw = [p for p in motion.clip_change_pops(D) if p["group"] == "body"]
        for p, q in zip(raw, CM.pops(js)):
            self.assertAlmostEqual(p["raw_max_jump_mm"], q["max_jump_mm"], delta=0.1 * q["max_jump_mm"] + 0.1)

    @unittest.skipUnless(os.path.exists("/tmp/sunturn-charmotion/d_fix_keyed_proto.json"), "core dump absent")
    def test_penetration_windows_match_charmotion(self):
        from charmotion import proto
        js = json.load(open("/tmp/sunturn-charmotion/d_fix_keyed_proto.json"))
        D = motion.Dump(js)
        for t0, t1 in ((2.3, 3.9), (3.9, 4.95)):
            self.assertEqual(sum(motion.penetrations(D, t0, t1).values()), sum(proto.count_penetrations(js, t0, t1)[1].values()))

    @unittest.skipUnless(os.path.exists("/tmp/sunturn-charmotion/d_fix_keyed_proto.json"), "core dump absent")
    def test_core_dump_walk_start_slide_found(self):
        js = json.load(open("/tmp/sunturn-charmotion/d_fix_keyed_proto.json"))
        cont = motion.foot_contacts(motion.Dump(js))
        self.assertGreater(max(c["drift_mm"] for c in cont), 200)      # D9: the walk start slides ~279 mm


class TestAudio(unittest.TestCase):
    def test_minus_23_tone_reads_minus_23(self):
        x, fs = synth.tone(-23.0)
        self.assertAlmostEqual(audio.integrated(x, fs), -23.0, delta=0.2)

    def test_k_weighting_matches_bs1770_at_48k(self):
        (b1, a1), (b2, a2) = audio._biquads(48000)
        np.testing.assert_allclose(b1, [1.53512485958697, -2.69169618940638, 1.19839281085285], atol=1e-6)
        np.testing.assert_allclose(a1, [1.0, -1.69065929318241, 0.73248077421585], atol=1e-6)
        np.testing.assert_allclose(a2, [1.0, -1.99004745483398, 0.99007225036621], atol=1e-6)

    def test_full_scale_997hz_is_minus_3_01(self):
        fs = 48000
        t = np.arange(fs * 5) / fs
        self.assertAlmostEqual(audio.integrated(np.sin(2 * np.pi * 997 * t), fs), -3.01, delta=0.05)

    @unittest.skipUnless(shutil.which("ffmpeg"), "no ffmpeg")
    def test_agrees_with_ffmpeg_ebur128(self):
        d = tempfile.mkdtemp()
        try:
            x, fs = synth.bed(20, None, fs=48000)
            p = os.path.join(d, "b.wav")
            sf.write(p, x, fs, subtype="FLOAT")
            r = subprocess.run(["ffmpeg", "-hide_banner", "-nostats", "-i", p, "-af", "ebur128", "-f", "null", "-"],
                               capture_output=True, text=True).stderr
            ff = float(re.search(r"I:\s+(-?[\d.]+) LUFS", r[r.rfind("Summary:"):]).group(1))
            self.assertAlmostEqual(audio.integrated(x, fs), ff, delta=0.15)
        finally:
            shutil.rmtree(d)

    def test_true_peak_of_full_scale_sine(self):
        fs = 48000
        t = np.arange(fs) / fs
        self.assertAlmostEqual(audio.true_peak_dbtp(np.sin(2 * np.pi * 1000 * t + 0.3), fs), 0.0, delta=0.1)

    def test_looped_30s_bed_flagged(self):
        x, fs = synth.bed(90, 30)
        lags, sim = audio.repeat_scan(x, fs)
        i = int(np.argmax(sim))
        self.assertGreater(sim[i], 0.6)
        self.assertAlmostEqual(lags[i], 30.0, delta=0.3)

    def test_fresh_bed_not_flagged(self):
        x, fs = synth.bed(90, None)
        self.assertLess(audio.repeat_scan(x, fs)[1].max(), 0.6)

    def test_bed_report_judges_loop_length_and_loudness(self):
        x, fs = synth.tone(-24.0, seconds=20.0)
        sh = audio.report(x, fs, kind="bed")
        keys = {c["key"]: c["pass"] for c in sh.checks}
        self.assertTrue(keys["audio.bed_lufs"])
        self.assertFalse(keys["audio.repeat_min_lag_s"])                      # a 20 s bed repeats

    def test_short_looped_file_fails_min_length(self):
        x, fs = synth.bed(30, None)
        self.assertIn("audio.repeat_min_lag_s", failed(audio.repeat_sheet(x, fs, "short", looped_file=True)))

    def test_phrase_verifier(self):
        d = tempfile.mkdtemp()
        try:
            score = audio.musicxml_midi(synth.musicxml(synth.PHRASE_MIDI, os.path.join(d, "p.musicxml")))
            self.assertEqual(score, synth.PHRASE_MIDI)
            x, fs = synth.phrase()
            self.assertLess(audio.verify_phrase(x, fs, score)["worst_cents"], 5)
            x, fs = synth.phrase(detune_cents={3: 20})
            r = audio.verify_phrase(x, fs, score)
            self.assertAlmostEqual(r["worst_cents"], 20, delta=3)
            self.assertEqual(int(np.argmax(np.abs(r["cents"]))), 3)
        finally:
            shutil.rmtree(d)

    def test_listen_page_offline_and_keyed(self):
        d = tempfile.mkdtemp()
        try:
            for n in ("a", "b"):
                sf.write(os.path.join(d, n + ".wav"), np.zeros((800, 1)), 8000)
            key = audio.listen_page(os.path.join(d, "a.wav"), os.path.join(d, "b.wav"), os.path.join(d, "l.html"), seed=3)
            h = open(os.path.join(d, "l.html"), encoding="utf-8").read()
            self.assertEqual(h.count("data:audio/wav;base64,"), 2)
            self.assertNotIn("a.wav", h)
            self.assertLess(h.index("Kulaklıkla"), h.index("Listen on headphones"))   # Turkish first
            self.assertEqual(sorted(os.path.basename(key[k]) for k in ("bir", "iki")), ["a.wav", "b.wav"])
        finally:
            shutil.rmtree(d)


class TestUx(unittest.TestCase):
    def test_20px_label_fails(self):
        sh, rows = ux.text_meter([("t", synth.ui_dump([("Kule saati", 20, (1, 1, 1), (10, 10))]))])
        self.assertIn("ux.text_body_px_1080", failed(sh))

    def test_48px_label_passes(self):
        sh, rows = ux.text_meter([("t", synth.ui_dump([("Kule saati", 48, (1, 1, 1), (10, 10))]))])
        self.assertNotIn("ux.text_body_px_1080", failed(sh))

    def test_3_to_1_label_fails(self):
        g = synth.grey_for_ratio(90 / 255, 3.0)
        sh, rows = ux.contrast_meter(synth.ui_dump([("Kule saati", 48, (g, g, g), (200, 200))]),
                                     Image.new("RGB", (1920, 1080), (90, 90, 90)))
        self.assertAlmostEqual(rows[0]["ratio_p10"], 3.0, delta=0.05)
        self.assertIn("ux.contrast", failed(sh))

    def test_halo_copies_are_grouped(self):
        d = synth.ui_dump([("Vur", 25, (0, 0, 0), (100, 100)), ("Vur", 25, (0, 0, 0), (102, 101)), ("Vur", 25, (1, 1, 1), (101, 100))])
        d["cmds"][0]["c"][3] = d["cmds"][1]["c"][3] = 0.1
        g = ux.group_runs(d)
        self.assertEqual(len(g), 1)
        self.assertEqual(g[0][0][1]["c"][:3], [1, 1, 1])

    def test_predawn_blue_pair_flagged(self):
        names, res, worst = ux.band_matrix()
        v, a, b = worst["normal"]
        self.assertEqual({a, b}, {"predawn", "blue"})
        self.assertLess(v, 15)

    def test_planted_x_x_and_j_j_conflicts_reported(self):
        r = ux.binding_lint(PLANTED_GLYPHS)
        got = {(c["device"], c["input"]) for c in r["conflicts"]}
        self.assertIn(("pad", "FaceButton:X"), got)
        self.assertIn(("kb", "Key:J"), got)

    def test_current_st_ui_has_no_x_or_j_double(self):
        src = open(ux.ST_UI, encoding="utf-8").read()
        r = ux.binding_lint(src)
        bad = {(c["device"], c["input"]) for c in r["conflicts"]}
        self.assertNotIn(("pad", "FaceButton:X"), bad)
        self.assertNotIn(("kb", "Key:J"), bad)
        self.assertGreaterEqual(len(r["table"]), 14)


class TestText(unittest.TestCase):
    def setUp(self):
        self.d = tempfile.mkdtemp()

    def tearDown(self):
        shutil.rmtree(self.d)

    def test_syllables(self):
        self.assertEqual(text.syllables_tr("Kule saati her sabah kurulur"), 11)

    def test_planted_typography_and_banned(self):
        p = os.path.join(self.d, "n.md")
        open(p, "w", encoding="utf-8").write(synth.NOTEBOOK_FAULTS)
        sh = text.notebook_sheet(p)
        kinds = {n for *_, n in sh.data["typography"]}
        for k in ("straight double quote", "exclamation mark", "three dots instead of …", "clock time with a colon (TR: 05.17)"):
            self.assertIn(k, kinds)
        self.assertIn("text.banned_hits", failed(sh))                  # 'harika'

    def test_clean_notebook_passes_and_counts_lines(self):
        p = os.path.join(self.d, "n.md")
        open(p, "w", encoding="utf-8").write(synth.NOTEBOOK_CLEAN)
        sh = text.notebook_sheet(p)
        self.assertEqual(failed(sh), set())
        self.assertEqual(sh.data["lines"], 3)                          # the English line is not voiced

    def test_missing_loc_key(self):
        synth.write_loc(self.d, {"a": "Evet", "b": "Hayır"}, {"a": "Yes"})
        sh = text.loc_sheet(self.d)
        self.assertEqual(sh.data["only_tr"], ["b"])
        self.assertIn("text.loc_missing", failed(sh))

    def test_names_held_for_later_towns_warn_only(self):
        p = os.path.join(self.d, "n.md")
        open(p, "w", encoding="utf-8").write("## I — Kapadokya · Hıdır\n> Hıdır'ın balonu sabah kalktı.\n")
        sh = text.notebook_sheet(p)
        self.assertNotIn("text.banned_hits", failed(sh))
        self.assertTrue({w for *_, w in sh.data["held"]} >= {"Kapadokya", "Hıdır"})
        open(p, "w", encoding="utf-8").write("## Saatli\n> Mercek elimde.\n")
        self.assertIn("text.banned_hits", failed(text.notebook_sheet(p)))

    def test_retired_strings_in_game_loc(self):
        sh = text.loc_sheet(os.path.join(REPO, "Sunturn/Content/Sunturn/Data/loc"))
        words = {w for *_, w in sh.data["hits"]}
        self.assertTrue(words & {"Mavi Saat", "Grandpa", "Test Garden"})


if __name__ == "__main__":
    unittest.main()
