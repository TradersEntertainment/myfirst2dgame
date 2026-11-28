"""python -m judge selftest [--out /tmp/sunturn-judge/selftest]

Runs every plug-in on its clean case and its planted faults (judge.synth) and writes one sheet per case;
prints one line per case: expected, got. Exit code 1 if any planted fault is missed or any clean case fails.
"""
import argparse
import os
import tempfile

import numpy as np

from . import audio, blind, frame, fx, motion, synth, text, ux
from . import thresholds as T

REPO = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))


def failed_keys(sh):
    return {c["key"] for c in sh.checks if c["pass"] is False}


def cases(out):
    res = []

    def rec(name, sh, expect_fail, key=None, value=None):
        if sh is not None:
            sh.write(os.path.join(out, name))
        got = failed_keys(sh) if sh is not None else set()
        ok = (key in got) if expect_fail else (not got if key is None else key not in got)
        res.append((name, "FAIL expected" if expect_fail else "clean", key or "-", value, ok))

    img = synth.clean_night()
    rec("frame_clean", frame.analyse(img, None, True, "synthetic clean night"), False)
    sh = frame.analyse(synth.plant_dead_band(img), None, True, "planted: flat empty street")
    rec("frame_dead_band", sh, True, "frame.dead_bands", sh.data["dead_tenths"])
    sh = frame.analyse(synth.plant_monochrome(img), None, True, "planted: one blue")
    rec("frame_monochrome", sh, True, "frame.hue_band_share", round(sh.data["hue_band_share"], 3))
    sh = frame.analyse(synth.plant_bright_sky(img), None, True, "planted: sky brighter than the wall")
    rec("frame_bright_sky", sh, True, "frame.sky_minus_wall_L", round(sh.data["sky_L"] - sh.data["wall_L"], 3))
    kf1a = os.path.join(REPO, "previews", "kf1", "KF1_A.jpg")
    if os.path.exists(kf1a):            # a real frame, no regions file: the dead street must be found unaided
        from PIL import Image
        a = np.asarray(Image.open(kf1a).convert("RGB"), np.float32) / 255.0
        sh = frame.analyse(a, None, True, "real: KF1_A.jpg, no regions file")
        rec("frame_kf1A_noregions", sh, True, "frame.dead_bands", sh.data["dead_tenths"])
        if sh.data["dead_tenths"] != [8, 9]:
            res[-1] = res[-1][:4] + (False,)

    c = synth.flicker_clip(2.0, 0.05)
    sh, r = fx.flicker_sheet(c, {"flame": synth.FLAME, "wall": synth.WALL}, "planted: 2 Hz at 5 %")
    rec("fx_flicker_2hz", sh, True, "fx.idle_flicker_amp", round(r["flame"]["peak_hz"], 3))
    c = synth.flicker_clip(2.0, 0.02)
    sh, r = fx.flicker_sheet(c, {"flame": synth.FLAME, "wall": synth.WALL}, "clean: 2 Hz at 2 %")
    rec("fx_flicker_quiet", sh, False, "fx.idle_flicker_amp", round(r["flame"]["idle_amp"], 3))
    sh, worst = fx.flash_sheet(synth.strobe_clip(5.0), "planted: 5 Hz strobe")
    rec("fx_strobe_5hz", sh, True, "fx.flashes_per_s", worst)
    sh, worst = fx.flash_sheet(synth.strobe_clip(2.0), "clean: 2 Hz strobe")
    rec("fx_strobe_2hz", sh, False, "fx.flashes_per_s", worst)
    sh, pops = fx.pop_sheet(synth.pop_clip(), {"flame": synth.FLAME}, "planted: light snap at frame 50")
    rec("fx_pop", sh, True, "fx.pop_jump_ratio", pops["flame"])

    rec("motion_clean", motion.analyse(synth.walk_dump(), "synthetic clean walk"), False)
    sh = motion.analyse(synth.walk_dump(slide_mm=20), "planted: 20 mm sliding foot")
    rec("motion_slide", sh, True, "motion.foot_drift_loop_mm", max(x["drift_mm"] for x in sh.data["contacts"]))
    sh = motion.analyse(synth.walk_dump(pop_mm=100), "planted: 100 mm hand pop at the clip change")
    rec("motion_pop", sh, True, "motion.pop_body_mm", max(x["excess_mm"] for x in sh.data["pops"]))
    sh = motion.analyse(synth.walk_dump(twin=True), "planted: twin legs")
    rec("motion_twin", sh, True, "motion.twin_corr", None)
    good = synth.walk_dump(seconds=4.0, stop_at=1.0, braid_zeta=0.35)
    sh = motion.analyse(good, "clean braid", settle=good, t_stop=1.0, design={"braid": 0.9})
    rec("motion_braid_clean", sh, False, "motion.settle_half_swings", sh.data["springs"]["braid"]["half_swings_to_settle"])
    from . import frames as F
    core = F.load_dump(os.path.join(os.path.dirname(os.path.abspath(__file__)), "fixtures", "core_step_braid.json.gz"))
    sh = motion.analyse(synth.walk_dump(), "real: core step dump (braid, after charmotion)", settle=core, t_stop=1.67,
                        design={"braid": 0.9})
    rec("motion_core_braid", sh, True, "motion.spring_freq_err", round(sh.data["springs"]["braid"]["freq_hz"], 3))
    if abs(sh.data["springs"]["braid"]["freq_hz"] - 0.49) > 0.05:
        res[-1] = res[-1][:4] + (False,)
    jelly = synth.walk_dump(seconds=4.0, stop_at=1.0, braid_zeta=0.04, braid_freq=0.6)
    sh = motion.analyse(jelly, "planted: jelly braid", settle=jelly, t_stop=1.0, design={"braid": 0.9})
    rec("motion_braid_jelly", sh, True, "motion.settle_half_swings", sh.data["springs"]["braid"]["half_swings_to_settle"])

    x, fs = synth.tone(-23.0)
    sh = audio.report(x, fs, [], "voice", "-23 LUFS tone")
    rec("audio_tone_-23", sh, False, "audio.voice_lufs", round(sh.data["integrated_lufs"], 3))
    x, fs = synth.bed(90, 30)
    sh = audio.repeat_sheet(x, fs, "planted: 30 s loop inside a 90 s capture", looped_file=False)
    rec("audio_loop_30s", sh, True, "audio.repeat_corr", round(sh.data["peak_lag_s"], 2))
    x, fs = synth.bed(90, None)
    sh = audio.repeat_sheet(x, fs, "clean: 90 s fresh capture", looped_file=False)
    rec("audio_bed_clean", sh, False, "audio.repeat_corr", round(sh.data["peak_sim"], 3))
    tmp = tempfile.mkdtemp(prefix="score_", dir="/tmp")
    score = audio.musicxml_midi(synth.musicxml(synth.PHRASE_MIDI, os.path.join(tmp, "p.musicxml")))
    x, fs = synth.phrase()
    sh, r = audio.phrase_sheet(x, fs, score, "clean phrase")
    rec("audio_phrase_clean", sh, False, "audio.phrase_cents", r["worst_cents"])
    x, fs = synth.phrase(detune_cents={3: 20})
    sh, r = audio.phrase_sheet(x, fs, score, "planted: note 4 +20 cents")
    rec("audio_phrase_detuned", sh, True, "audio.phrase_cents", r["worst_cents"])

    sh, rows = ux.text_meter([("planted", synth.ui_dump([("Kule saati", 20, (1, 1, 1), (100, 100)), ("Fener", 48, (1, 1, 1), (100, 300))]))])
    rec("ux_text_20px", sh, True, "ux.text_body_px_1080", min(r_["body_1080"] for r_ in rows))
    from PIL import Image
    bg = Image.new("RGB", (1920, 1080), (90, 90, 90))
    g3 = synth.grey_for_ratio(90 / 255, 3.0)
    sh, rows = ux.contrast_meter(synth.ui_dump([("Kule saati", 48, (g3, g3, g3), (200, 200))]), bg, name="planted 3:1")
    rec("ux_contrast_3to1", sh, True, "ux.contrast", rows[0]["ratio_p10"])
    sh, rows = ux.contrast_meter(synth.ui_dump([("Kule saati", 48, (1, 1, 1), (200, 200))]), Image.new("RGB", (1920, 1080), (20, 22, 30)), name="clean")
    rec("ux_contrast_clean", sh, False, "ux.contrast", rows[0]["ratio_p10"])
    sh, worst = ux.bands_sheet()
    rec("ux_bands", sh, True, "ux.band_de00_cross", "%s/%s %.1f" % (worst["normal"][1], worst["normal"][2], worst["normal"][0]))
    old = os.path.join(tmp, "st_ui_old.cpp")
    sh, r = ux.bindings_sheet(old, src_text=PLANTED_GLYPHS)
    rec("ux_bindings_planted", sh, True, "ux.binding_conflicts", ["%s %s" % (c["device"], c["input"]) for c in r["conflicts"]])

    nb = os.path.join(tmp, "nb.md")
    open(nb, "w", encoding="utf-8").write(synth.NOTEBOOK_FAULTS)
    sh = text.notebook_sheet(nb)
    rec("text_notebook_faults", sh, True, "text.typography_hits", sh.data["typography"])
    open(nb, "w", encoding="utf-8").write(synth.NOTEBOOK_CLEAN)
    rec("text_notebook_clean", text.notebook_sheet(nb), False)
    synth.write_loc(os.path.join(tmp, "loc"), {"a": "Evet", "b": "Hayır"}, {"a": "Yes"})
    sh = text.loc_sheet(os.path.join(tmp, "loc"))
    rec("text_loc_missing", sh, True, "text.loc_missing", sh.data["only_tr"])
    res.extend(blind_cases(out, rec))
    return res


# the hand-count of the first real blind round (KF1 A, 2026-11-28), read by a human recorder and, in the second
# pass, by an independent verifier (night alone 4/5, evening alone 4/5; the merged mark 5/5)
KF1_HAND = {"names a woman (Lale)": 0, "names a man (the known misread)": 5, "adults, not small children": 5,
            "night or evening": 5, "says night": 4, "says evening": 4, "a lantern or the light by the door": 5, "the shop clock (seen as a clock)": 5,
            "the woman at the window": 5, "says dawn or morning (the intended hour is before dawn)": 0}


def blind_round(answers, key, folder):
    import json
    import shutil
    if os.path.exists(folder):
        shutil.rmtree(folder)
    os.makedirs(os.path.join(folder, "answers"))
    json.dump(key, open(os.path.join(folder, "key.json"), "w", encoding="utf-8"), ensure_ascii=False)
    for k, a in enumerate(answers, 1):
        open(os.path.join(folder, "answers", "V%d.txt" % k), "w", encoding="utf-8").write(a)
    return folder


def blind_cases(out, rec):
    """Blind cases: the real KF1 A round against its hand-count, a planted unsplittable answer, and four of the
    second-pass verifier's fooling answers (unknown numbering, a woman in a doorway, affirming negators, a short
    blob)."""
    fx_dir = os.path.join(os.path.dirname(os.path.abspath(__file__)), "fixtures", "blind_kf1")
    intent = os.path.join(os.path.dirname(os.path.abspath(__file__)), "intents", "kf1_a_frame.json")
    answers = [open(os.path.join(fx_dir, "V%d.txt" % k), encoding="utf-8").read() for k in range(1, 6)]
    key = {"discipline": "frame", "banned": blind.BANNED["frame"], "pictures": {"1": {"label": "KF1_A.jpg"}}}
    d = blind_round(answers, key, os.path.join(out, "blind_kf1_real"))
    sc, sh = blind.score_sheet(d, intent)
    rec("blind_kf1_real", sh, True, "blind.woman_part1", "woman %d/5, man %d/5" % (
        sc["intent_counts"]["names a woman (Lale)"], sc["intent_counts"]["names a man (the known misread)"]))
    agree = (sc["intent_counts"] == KF1_HAND and not sc["split_failures"]
             and sc["intent_parts"]["the shop clock (seen as a clock)"]["hedged"] == 4)
    blob = " ".join(a.replace("\n", " ") for a in answers[:1])            # planted: one paragraph, no markers
    d = blind_round([blob] + answers[1:], key, os.path.join(out, "blind_planted_blob"))
    sc2, sh2 = blind.score_sheet(d, intent)
    rec("blind_planted_blob", sh2, True, "blind.split_failures", sc2["split_failures"])
    # the second-pass verifier's fooling answers (fixtures/blind_adversarial/): each must fail its named check
    adv = os.path.join(os.path.dirname(os.path.abspath(__file__)), "fixtures", "blind_adversarial")
    for name, check in (("A1", "blind.split_failures"), ("B", "blind.woman_part1"), ("C", "blind.banned_viewers"),
                        ("D2", "blind.split_failures")):
        t = open(os.path.join(adv, name + ".txt"), encoding="utf-8").read()
        d = blind_round([t], key, os.path.join(out, "blind_verifier_" + name))
        sc3, sh3 = blind.score_sheet(d, intent)
        rec("blind_verifier_" + name, sh3, True, check, "woman %s, banned %d, split %s" % (
            sc3["intent_counts"]["names a woman (Lale)"], sc3["banned_viewers"], sc3["split_failures"]))
    return [("blind_kf1_hand_count", "agree", "-", {k[:12]: v for k, v in sc["intent_counts"].items()}, agree)]


# the glyph table of an earlier revision (git 36c3c55) where Interact (then the world's use verb) shared X
# with Strike, and the book sat on J where ACTION 2.2 puts the strike: the X/X and J/J of the UX audit
PLANTED_GLYPHS = """
GlyphSpec ui_glyph_spec(UiAction action, InputDevice device) {
    switch (action) {
        case UiAction::Move: return pad ? GlyphSpec{GlyphShape::Stick, "", "h"} : GlyphSpec{GlyphShape::KeyPair, "A", "D"};
        case UiAction::Jump: return pad ? GlyphSpec{GlyphShape::FaceButton, "A", ""} : GlyphSpec{GlyphShape::SpaceBar, "", ""};
        case UiAction::Strike: return pad ? GlyphSpec{GlyphShape::FaceButton, "X", ""} : GlyphSpec{GlyphShape::MouseLeft, "", ""};
        case UiAction::Interact: return pad ? GlyphSpec{GlyphShape::FaceButton, "X", ""} : GlyphSpec{GlyphShape::Key, "E", ""};
        case UiAction::Companion: return pad ? GlyphSpec{GlyphShape::FaceButton, "Y", ""} : GlyphSpec{GlyphShape::Key, "Q", ""};
        case UiAction::Journal: return pad ? GlyphSpec{GlyphShape::View, "", ""} : GlyphSpec{GlyphShape::Key, "J", ""};
        case UiAction::Pause: return pad ? GlyphSpec{GlyphShape::Menu, "", ""} : GlyphSpec{GlyphShape::WideKey, "Esc", ""};
    }
}

void draw_kindle_prompt(UiCtx& c, const UiKindlePrompt& k, float alpha) {
    const GlyphSpec g = ui_glyph_spec(UiAction::Interact, c.device);
}
"""


def main(argv=None):
    ap = argparse.ArgumentParser(prog="judge selftest")
    ap.add_argument("--out", default="/tmp/sunturn-judge/selftest")
    a = ap.parse_args(argv)
    res = cases(a.out)
    bad = 0
    for name, exp, key, val, ok in res:
        print("%-4s %-24s %-14s %-28s %s" % ("ok" if ok else "MISS", name, exp, key, val))
        bad += not ok
    print("%d cases, %d wrong" % (len(res), bad))
    return 1 if bad else 0
