"""Tests of the blind scorer (pipeline/judge/blind.py) after the first real round (KF1 A, 2026-11-28).

The five real answers (pipeline/judge/fixtures/blind_kf1/V1..V5.txt, verbatim copies of
previews/judge/blind_kf1/answers/) are the regression test; the expected numbers are the human recorder's
hand-count (docs/design/DIRECTOR_NOTES.md section 16) and the second verifier's: woman for the heroine 0/5, man 5/5,
adults 5/5, night OR evening 5/5 (night alone 4/5, evening alone 4/5), lantern 5/5, clock 5/5 (four hedged), the
neighbour at the window 5/5, nobody says dawn or morning. The verifier's fooling answers
(pipeline/judge/fixtures/blind_adversarial/) must each fail loudly or score right (TestVerifierAnswers).

    cd pipeline && /opt/sunturn/venv/bin/python -m unittest tests.test_judge_blind
"""
import json
import os
import shutil
import sys
import tempfile
import unittest

HERE = os.path.dirname(os.path.abspath(__file__))
PIPE = os.path.dirname(HERE)
sys.path.insert(0, PIPE)

from judge import blind, sheet  # noqa: E402

FIX = os.path.join(PIPE, "judge", "fixtures", "blind_kf1")
ADV = os.path.join(PIPE, "judge", "fixtures", "blind_adversarial")
INTENT = os.path.join(PIPE, "judge", "intents", "kf1_a_frame.json")
LEGACY = os.path.join(FIX, "intent_legacy.json")
WOMAN, MAN = "names a woman (Lale)", "names a man (the known misread)"
ADULT, NIGHT = "adults, not small children", "night or evening"
LANTERN, CLOCK = "a lantern or the light by the door", "the shop clock (seen as a clock)"
WINDOW, DAWN = "the woman at the window", "says dawn or morning (the intended hour is before dawn)"
NIGHT_ONLY, EVENING_ONLY = "says night", "says evening"
HAND = {WOMAN: 0, MAN: 5, ADULT: 5, NIGHT: 5, NIGHT_ONLY: 4, EVENING_ONLY: 4, LANTERN: 5, CLOCK: 5, WINDOW: 5, DAWN: 0}


def real_answers():
    return [open(os.path.join(FIX, "V%d.txt" % k), encoding="utf-8").read() for k in range(1, 6)]


def make_round(answers, intent=None, discipline="frame"):
    d = tempfile.mkdtemp()
    os.makedirs(os.path.join(d, "answers"))
    key = {"discipline": discipline, "banned": blind.BANNED[discipline], "pictures": {"1": {"label": "x.jpg"}}}
    if intent is not None:
        key["intent"] = intent
    json.dump(key, open(os.path.join(d, "key.json"), "w", encoding="utf-8"), ensure_ascii=False)
    for k, a in enumerate(answers, 1):
        open(os.path.join(d, "answers", "V%d.txt" % k), "w", encoding="utf-8").write(a)
    return d


def scoped(name):
    return json.load(open(INTENT, encoding="utf-8"))[name]


class TestRealRound(unittest.TestCase):
    """The real KF1 A round: the four faults the recorder found, reproduced and fixed."""

    @classmethod
    def setUpClass(cls):
        cls.dir = make_round(real_answers())
        cls.out, cls.sheet = blind.score_sheet(cls.dir, INTENT)
        cls.rep = json.load(open(os.path.join(cls.dir, "blind_report.json"), encoding="utf-8"))

    @classmethod
    def tearDownClass(cls):
        shutil.rmtree(cls.dir)

    def test_fixture_is_the_real_round(self):
        live = os.path.join(PIPE, "..", "previews", "judge", "blind_kf1", "answers")
        if os.path.isdir(live):
            for k in range(1, 6):
                self.assertEqual(open(os.path.join(live, "V%d.txt" % k), encoding="utf-8").read(), real_answers()[k - 1])

    def test_matches_the_hand_count(self):
        self.assertEqual(self.out["intent_counts"], HAND)
        self.assertEqual(self.out["intent_parts"][CLOCK]["hedged"], 4)     # "a round clock or sign"

    def test_fault_a_p_dot_q_numbering_is_split(self):
        # fault (a): '1.5' / '2.7' were read as question 1 / 2, every Part 2 tally was 0/5
        for k, t in enumerate(real_answers(), 1):
            segs, info = blind.split_answers(t, 4, 8)
            self.assertTrue(info["ok"], (k, info))
            self.assertEqual(info["found"], list(range(1, 9)), k)
            self.assertIn("p.q", info["forms"])
        self.assertEqual(self.out["split_failures"], [])
        self.assertEqual(self.out["intent_parts"][ADULT]["part2"], 5)      # "Teenagers and adults." (1.7)
        self.assertEqual(self.out["intent_parts"][NIGHT]["part2"], 5)
        adult = [c for c in self.rep["checks"] if c["key"] == "blind.adult_any"][0]
        self.assertTrue(adult["pass"])

    def test_fault_b_the_neighbour_is_not_the_heroine(self):
        # fault (b): 'woman' said of the neighbour at the window was credited to the heroine (false PASS 5/5)
        p = self.out["intent_parts"][WOMAN]
        self.assertEqual((p["part1"], p["part2"], p["any"]), (0, 0, 0))
        self.assertEqual(p["other"], 5)                                      # every viewer: about someone else
        woman = [c for c in self.rep["checks"] if c["key"] == "blind.woman_part1"][0]
        self.assertIs(woman["pass"], False)
        for r in self.out["rows"]:
            for h in r["intent"][WOMAN]["hits"]:
                self.assertNotEqual(h["status"], "counted", h["sentence"])
            st = {h["sentence"]: h["status"] for h in r["intent"][WOMAN]["hits"]}
            for s, v in st.items():
                if "leaning out" in s or "headscarf" in s:
                    self.assertEqual(v, "other", s)
        self.assertEqual(self.out["intent_parts"][MAN]["any"], 5)

    def test_fault_c_every_clause_on_the_sheet_in_full(self):
        # fault (c): only the banned clause was printed and long lines were cut at the right edge
        infos = "\n".join(self.rep["info"])
        self.assertIn("Tallies are aids", self.rep["subtitle"])
        for r in self.out["rows"]:
            for name in HAND:
                for h in r["intent"][name]["hits"]:
                    self.assertIn(h["sentence"], infos)                      # every sentence, uncut
        long_one = ("Nothing here is unsuitable for children, but the slow, dark, melancholic tone and the lack of "
                    "colour and playfulness are not aimed at small children.")
        self.assertIn(long_one, infos)
        self.assertIn("unclear", infos)

    def test_fault_d_masal_in_english_and_scoped_kids(self):
        # fault (d): no English for 'masal'; 'kids' fired on "older kids could enjoy it, but it is not aimed at small children"
        rows = {r["viewer"]: r for r in self.out["rows"]}
        self.assertEqual([w for w, _ in rows["V2"]["banned"]], ["fairy-tale"])
        self.assertEqual(rows["V1"]["banned"], [])
        self.assertEqual([w for w, _ in rows["V1"]["banned_flag"]], ["kids="])
        self.assertIn("cartoonish", [w for w, _ in rows["V1"]["banned_negated"]])  # "nothing childish, bright or cartoonish"
        self.assertEqual(self.out["banned_viewers"], 1)

    def test_identity_pass_shows_its_sentence(self):
        for r in self.out["rows"]:
            for h in r["intent"][MAN]["hits"]:
                if h["status"] == "counted":
                    self.assertTrue(h["sentence"].strip())
        man = [c for c in self.rep["checks"] if c["key"] == "blind.man_any"][0]
        self.assertIn("evidence quoted below", man["note"])

    def test_legacy_intent_is_marked_unscoped(self):
        d = make_round(real_answers())
        try:
            out, sh = blind.score_sheet(d, LEGACY)
            self.assertEqual(out["split_failures"], [])
            self.assertIn("NOT subject-scoped", "\n".join(sh.infos))
        finally:
            shutil.rmtree(d)

    def test_unscoped_identity_mark_is_refused(self):
        # second pass, verifier finding 4: the task's own command (no --intent, the round's unscoped intent.json)
        # printed woman 5/5 from sentences about the neighbour. Now: no tally, a failing check, exit 1.
        d = make_round(real_answers())
        try:
            shutil.copy(LEGACY, os.path.join(d, "intent.json"))
            out, sh = blind.score_sheet(d)
            self.assertEqual(sorted(out["unscoped_identity"]), sorted([WOMAN, MAN]))
            self.assertIsNone(out["intent_counts"][WOMAN])
            self.assertIsNone(out["intent_counts"][MAN])
            self.assertIn("blind.identity_unscoped", {c["key"] for c in sh.failed})
            checks = {c["key"]: c for c in sh.checks}
            self.assertIsNone(checks["blind.woman_part1"]["value"])
            self.assertIn("REFUSED", "\n".join(sh.infos))
            self.assertFalse(any(("5/5" in t and WOMAN in t) for t in sh.infos))
            self.assertEqual(blind.main(["score", "--results", d]), 1)
            self.assertEqual(out["intent_counts"][ADULT], 5)            # the other marks still score
        finally:
            shutil.rmtree(d)

    def test_night_alone_and_evening_alone(self):
        # verifier finding 5: 'night' was the merged night-or-evening mark; V3 never says night, V2 never evening
        rows = {r["viewer"]: r for r in self.out["rows"]}
        self.assertFalse(rows["V3"]["intent"][NIGHT_ONLY]["any"])
        self.assertFalse(rows["V2"]["intent"][EVENING_ONLY]["any"])
        self.assertIn("MERGED", "\n".join(self.sheet.infos))

    def test_command_exits_nonzero_on_a_failing_sheet(self):
        self.assertEqual(blind.main(["score", "--results", self.dir, "--intent", INTENT]), 1)


class TestSplitter(unittest.TestCase):
    def q(self, text, nu=4, nq=8, pics=1):
        segs, info = blind.split_answers(text, nu, nq, pics)
        return [(s["q"], s["picture"]) for s in segs if s["q"] is not None], info

    def test_plain_numbers_and_words(self):
        for marks in (["1.", "2.", "5.", "6."], ["1)", "2)", "5)", "6)"], ["Q1:", "Q2:", "Q5:", "Q6:"],
                      ["Soru 1:", "Soru 2:", "Soru 5:", "Soru 6:"], ["**1.**", "**2.**", "**5.**", "**6.**"],
                      ["1. soru:", "2. soru:", "5. soru:", "6. soru:"], ["### 1", "### 2", "### 5", "### 6"],
                      ["Question 1 -", "Question 2 -", "Question 5 -", "Question 6 -"]):
            t = "\n".join("%s answer %d" % (m, k) for k, m in enumerate(marks))
            got, info = self.q(t)
            self.assertTrue(info["ok"], (marks, info))
            self.assertEqual([g[0] for g in got], [1, 2, 5, 6], marks)

    def test_picture_dot_question(self):
        got, info = self.q("PICTURE 1\n1.1 a street\n1.2 the lamp\n1.5 night\n1.6 a man\n")
        self.assertEqual([g[0] for g in got], [1, 2, 5, 6])
        got, info = self.q("1.1 a\n1.2 b\n2.5 night\n2.6 a man\n")        # part.question (viewer 4)
        self.assertEqual([g[0] for g in got], [1, 2, 5, 6])
        got, info = self.q("1.1 a\n1.2 b\n1.5 c\n1.6 d\n2.1 e\n2.2 f\n2.5 g\n2.6 h\n", pics=2)   # two pictures
        self.assertEqual(got, [(1, 1), (2, 1), (5, 1), (6, 1), (1, 2), (2, 2), (5, 2), (6, 2)])
        self.assertTrue(info["ok"])
        got, info = self.q("1.1 a\n1.2 b\n1.5 c\n1.6 d\n2.1 e\n", pics=2)   # picture 2 barely answered
        self.assertFalse(info["ok"])
        self.assertIn("picture 2", info["reason"])

    def test_picture_comma_question(self):
        got, info = self.q("Picture 1, question 1: a street\nPicture 1, question 2: the lamp\n"
                           "Picture 1, question 6: a woman\nResim 1 / Soru 7: yetişkinler\n")
        self.assertEqual([g[0] for g in got], [1, 2, 6, 7])
        self.assertTrue(info["ok"])

    def test_letters(self):
        got, info = self.q("a) a street\nb) the lamp\nc) a game\ne) night\nf) a woman\n")
        self.assertEqual([g[0] for g in got], [1, 2, 3, 5, 6])
        self.assertIn("letter", info["forms"])

    def test_headings_and_restarted_count(self):
        t = ("Bölüm 1\n1. Bir sokak.\n2. Lamba.\n3. Oyun.\n4. Bitmiş.\nBölüm 2\n1. Gece.\n2. Bir kadın.\n"
             "3. Yetişkinler.\n4. 6.\n")
        got, info = self.q(t)
        self.assertEqual([g[0] for g in got], [1, 2, 3, 4, 5, 6, 7, 8])
        self.assertIn("restart", info["notes"])
        t = "Part 1\n1. A street.\n2. The lamp.\nPART 2\n5. Night.\n6. A woman.\n"
        self.assertEqual([g[0] for g in self.q(t)[0]], [1, 2, 5, 6])

    def test_scores_out_of_ten_are_not_markers(self):
        got, info = self.q("1. A street.\n2. The lamp.\n5. Night.\n8. Score:\n6/10, because the lamp is good.\n")
        self.assertEqual([g[0] for g in got], [1, 2, 5, 8])

    def test_blob_fails_loudly(self):
        blob = " ".join(real_answers()[0].split())
        segs, info = blind.split_answers(blob, 4, 8)
        self.assertFalse(info["ok"])
        d = make_round([blob] + real_answers()[1:])
        try:
            out, sh = blind.score_sheet(d, INTENT)
            self.assertEqual(out["split_failures"], ["V1"])
            self.assertIn("blind.split_failures", {c["key"] for c in sh.failed})
            self.assertTrue(any("COULD NOT SPLIT" in t for t in sh.infos))
            v1 = out["rows"][0]
            for name in HAND:                          # nothing of an unsplit answer is counted
                self.assertFalse(v1["intent"][name]["any"])
            self.assertTrue(v1["intent"][NIGHT]["unclear"])
            self.assertEqual(blind.main(["score", "--results", d, "--intent", INTENT]), 1)
        finally:
            shutil.rmtree(d)

    def test_the_old_misreading_fails_loudly(self):
        # what the old splitter produced from '1.5': question 1 starting again; any repeated start fails
        segs, info = blind.split_answers("1. a\n2. b\n1. c\n2. d\n", 4, 8)
        self.assertFalse(info["ok"])
        self.assertIn("more than once", info["reason"])

    def test_part2_heading_without_part2_questions_fails(self):
        segs, info = blind.split_answers("1. a\n2. b\nPart 2\nNight, and a man.\n", 4, 8)
        self.assertFalse(info["ok"])


class TestScoping(unittest.TestCase):
    def status(self, sentence, name=WOMAN):
        spec = scoped(name)
        hits = blind.scan(sentence, spec["words"])
        return [blind.classify_hit(h, spec)[0] for h in hits]

    def test_subject_cues(self):
        self.assertEqual(self.status("A woman in a long coat stands under the lantern."), ["counted"])
        self.assertEqual(self.status("A woman leans out of the window."), ["other"])
        self.assertEqual(self.status("She is leaning out."), ["other"])
        self.assertEqual(self.status("The woman is small and hard to read."), ["unclear"])
        self.assertEqual(self.status("He looks up at the woman."), ["unclear"])
        self.assertEqual(self.status("He stands at the door looking up, either at the woman or at the lantern."),
                         ["unclear"])
        self.assertEqual(self.status("Kapının önünde, fenerin altında şapkalı bir kadın duruyor."), ["counted"])
        self.assertEqual(self.status("Pencereden başörtülü bir kadın sarkıyor."), ["other"])

    def test_man_scoped_to_the_heroine(self):
        self.assertEqual(self.status("A man in a hat stands under the lantern.", MAN), ["counted"])
        self.assertEqual(self.status("The man and the woman are the focal point.", MAN), ["unclear"])

    def test_unclear_is_never_a_pass(self):
        d = make_round(["1. The woman is small.\n2. She is hard to read.\n3. A game.\n4. Yes.\n6. A woman.\n"] * 5,
                       intent={WOMAN: scoped(WOMAN)})
        try:
            out, sh = blind.score_sheet(d)
            self.assertEqual(out["intent_counts"][WOMAN], 0)
            self.assertEqual(out["intent_parts"][WOMAN]["unclear"], 5)
            self.assertIn("blind.woman_part1", {c["key"] for c in sh.failed})
        finally:
            shutil.rmtree(d)

    def test_a_true_pass_shows_its_sentence(self):
        s = "A young woman in a long coat stands under the lantern, looking up."
        d = make_round(["1. %s\n2. The lantern.\n3. A game.\n6. A woman.\n7. Adults.\n" % s] * 5,
                       intent={WOMAN: scoped(WOMAN)})
        try:
            out, sh = blind.score_sheet(d)
            self.assertEqual(out["intent_parts"][WOMAN]["part1"], 5)
            self.assertNotIn("blind.woman_part1", {c["key"] for c in sh.failed})
            self.assertEqual(sum(1 for t in sh.infos if s in t and "COUNTED" in t), 5)
        finally:
            shutil.rmtree(d)

    def test_legacy_unless_works_on_the_sentence(self):
        spec = {"words": ["woman", "she="], "unless_in_clause": ["window"]}
        h = blind.scan("An old woman, with a pale headscarf, at the window.", spec["words"])
        self.assertEqual([blind.classify_hit(x, spec)[0] for x in h], ["other"])


class TestNegationAndBanned(unittest.TestCase):
    def test_negation_scope(self):
        st = lambda t, w: [(h["negated"], h["qualified"]) for h in blind.scan(t, w)]
        self.assertEqual(st("It is not aimed at small children.", ["children"]), [(True, False)])
        # 'nothing' five words back: its scope is not parsed, so the hit is unclear (shown), not negated
        self.assertEqual([h["negation"] for h in blind.scan("Nothing in it is aimed at small children.", ["children"])],
                         ["unclear"])
        self.assertEqual(st("so older kids could enjoy it", ["kids="]), [(False, True)])
        self.assertEqual(st("with nothing childish, bright or cartoonish", ["cartoonish"]), [(True, False)])
        self.assertEqual(st("It is not frightening, and made for kids.", ["kids="]), [(False, False)])
        self.assertEqual(st("Çocuklar için değil.", ["çocuklar için"]), [(True, False)])

    def test_credit_if_negated(self):
        spec = scoped(ADULT)
        cls = lambda t: [blind.classify_hit(h, spec)[0] for h in blind.scan(t, spec["words"])]
        self.assertEqual(cls("It is not aimed at small children."), ["counted"])
        self.assertEqual(cls("It is made for small children."), ["negated"])      # never a credit

    def test_older_kids_is_a_flag_not_a_fail(self):
        d = make_round(["1. A street.\n2. The lamp.\n3. A game.\n5. Night.\n7. It is not frightening, so older kids could enjoy it, "
                        "but it is not aimed at small children.\n"])
        try:
            out, sh = blind.score_sheet(d)
            self.assertEqual(out["banned_viewers"], 0)
            self.assertEqual(out["banned_flagged_viewers"], 1)
        finally:
            shutil.rmtree(d)

    def test_every_banned_idea_in_both_languages(self):
        tr_letters = set("çğışöüÇĞİŞÖÜ")
        for disc, pairs in blind.BANNED_PAIRS.items():
            self.assertIn(disc, blind.QUESTIONS)
            for en, tr in pairs:
                self.assertTrue(en and tr, (disc, en, tr))
                for w in en:
                    self.assertFalse(set(w) & tr_letters, (disc, w))
        self.assertTrue(blind.scan("a slightly fairy-tale mood", blind.BANNED["frame"]))
        self.assertTrue(blind.scan("like a fairy tale", blind.BANNED["frame"]))
        self.assertTrue(blind.scan("a storybook village", blind.BANNED["frame"]))
        self.assertTrue(blind.scan("bir masal gibi", blind.BANNED["frame"]))
        self.assertTrue(blind.scan("çizgi film gibi", blind.BANNED["frame"]))

    def test_old_key_lists_are_extended(self):
        self.assertIn("fairy-tale", blind.banned_list("frame", ["masal"]))


def adv(name):
    return open(os.path.join(ADV, name + ".txt"), encoding="utf-8").read()


class TestVerifierAnswers(unittest.TestCase):
    """Second pass: the independent verifier's fooling answers (fixtures/blind_adversarial/, verbatim). Each
    passed silently before; each must now fail loudly or be scored right."""

    def score_one(self, text):
        d = make_round([text])
        try:
            out, sh = blind.score_sheet(d, INTENT)
            code = blind.main(["score", "--results", d, "--intent", INTENT])
            return out, sh, code
        finally:
            shutil.rmtree(d)

    def assert_loud(self, out, sh, code, reason_part):
        r = out["rows"][0]
        self.assertFalse(r["split"]["ok"])
        self.assertIn(reason_part, r["split"]["reason"])
        self.assertEqual(out["split_failures"], ["V1"])
        self.assertIn("blind.split_failures", {c["key"] for c in sh.failed})
        self.assertTrue(any("COULD NOT SPLIT" in t for t in sh.infos))
        self.assertEqual(code, 1)
        for name in HAND:
            self.assertFalse(r["intent"][name]["any"], name)          # nothing of it is counted

    def test_a1_unknown_numbering_short_answer(self):
        # 'A1:' .. 'A8:' (under 600 characters) with a '1.' / '2.' list inside A6: was split [1, 2], and
        # 'a young woman under the lantern' (an answer to question 6) passed as an unprompted Part 1 woman
        out, sh, code = self.score_one(adv("A1"))
        self.assert_loud(out, sh, code, "does not read")
        self.assertIn("A1:", out["rows"][0]["split"]["reason"])

    def test_a2_spelled_numbering_long_answer(self):
        out, sh, code = self.score_one(adv("A2"))
        self.assert_loud(out, sh, code, "does not read")

    def test_b_a_woman_in_a_doorway_is_not_the_heroine(self):
        # the heroine is 'a man in a long coat'; 'A woman stands in the doorway of the left house.' was COUNTED
        # for the heroine because 'stands' and 'doorway' were cues
        out, sh, code = self.score_one(adv("B"))
        r = out["rows"][0]
        self.assertTrue(r["split"]["ok"])
        self.assertFalse(r["intent"][WOMAN]["any"])
        st = [(h["status"], h["sentence"]) for h in r["intent"][WOMAN]["hits"]]
        self.assertIn(("unclear", "A woman stands in the doorway of the left house."), st)
        self.assertIn("blind.woman_part1", {c["key"] for c in sh.failed})
        self.assertTrue(r["intent"][MAN]["any"])
        self.assertEqual(code, 1)

    def test_b_with_a_strong_cue_is_still_unclear_when_the_viewer_says_man(self):
        # the same viewer calls the heroine a man: a 'woman in a long coat' elsewhere cannot count for her
        t = adv("B").replace("A woman stands in the doorway of the left house.",
                             "A woman in a long coat stands in the doorway of the left house.")
        out, sh, code = self.score_one(t)
        hits = out["rows"][0]["intent"][WOMAN]["hits"]
        self.assertFalse(out["rows"][0]["intent"][WOMAN]["any"])
        self.assertTrue(any("calls the same person 'man'" in h["note"] for h in hits), hits)

    def test_c_affirming_negators_do_not_clear_banned_words(self):
        # 'There is no doubt it is a storybook scene.' / 'Nobody would deny it looks like a toy village.' were
        # read as negated: blind.banned_viewers was a false PASS
        out, sh, code = self.score_one(adv("C"))
        r = out["rows"][0]
        self.assertEqual(sorted(w for w, _ in r["banned"]), ["storybook", "toy"])
        neg = sorted(w for w, _ in r["banned_negated"])
        self.assertEqual(neg, ["cute", "fairy-tale"])               # 'It is not a fairy tale, and nothing ... cute'
        self.assertEqual(out["banned_viewers"], 1)
        self.assertIn("blind.banned_viewers", {c["key"] for c in sh.failed})
        self.assertEqual(code, 1)

    def test_d1_long_blob(self):
        out, sh, code = self.score_one(adv("D1"))
        self.assert_loud(out, sh, code, "no question markers")

    def test_d2_short_blob_starting_with_1(self):
        # one line starting '1.' that answers every question: was split [1] and woman_part1 passed silently
        out, sh, code = self.score_one(adv("D2"))
        self.assert_loud(out, sh, code, "only questions [1]")


class TestSecondPassRules(unittest.TestCase):
    def neg(self, text, words):
        return [h["negation"] for h in blind.scan(text, words)]

    def test_affirming_phrases(self):
        F = blind.BANNED["frame"]
        self.assertEqual(self.neg("There is no doubt it is a storybook scene.", F), ["affirmed"])
        self.assertEqual(self.neg("Nobody would deny it looks like a toy village.", F), ["affirmed"])
        self.assertEqual(self.neg("Without a doubt a cute little town.", F), ["affirmed"])
        self.assertEqual(self.neg("Şüphesiz bir masal.", F), ["affirmed"])
        self.assertEqual(self.neg("It is not a fairy tale.", F), ["negated"])
        self.assertEqual(self.neg("Bir masal değil.", F), ["negated"])

    def test_far_and_double_negation_are_unclear(self):
        F = blind.BANNED["frame"]
        self.assertEqual(self.neg("It is not unlike a storybook.", F), ["unclear"])            # double
        self.assertEqual(self.neg("Nothing in the street looks like a toy.", F), ["unclear"])
        self.assertEqual(self.neg("Never would I call this cute.", F), ["unclear"])

    def test_negator_direction_and_special_words(self):
        self.assertEqual(self.neg("It is made for kids, not adults.", ["kids="]), ["none"])
        self.assertEqual(self.neg("It looks too cute.", ["cute"]), ["none"])                   # 'too' is not a denial
        self.assertEqual(self.neg("It is far too dark for kids.", ["kids="]), ["negated"])
        self.assertEqual(self.neg("It looks rather cute.", ["cute"]), ["none"])
        self.assertEqual(self.neg("Painterly rather than cartoonish.", ["cartoonish"]), ["negated"])

    def test_an_unclear_banned_negation_counts_against_the_check(self):
        base = "2. The lamp.\n3. A game.\n5. Night.\n"
        d = make_round(["1. It is not unlike a storybook.\n" + base])
        try:
            out, sh = blind.score_sheet(d, INTENT)
            self.assertEqual(out["banned_viewers"], 0)
            self.assertEqual(out["banned_unclear_viewers"], 1)
            self.assertIn("blind.banned_viewers", {c["key"] for c in sh.failed})
            self.assertTrue(any("BANNED?" in t for t in sh.infos))
        finally:
            shutil.rmtree(d)

    def test_splitter_needs_half_the_questions_at_any_length(self):
        segs, info = blind.split_answers("1. A woman under the lantern, at night, for adults.\n", 4, 8)
        self.assertFalse(info["ok"])
        segs, info = blind.split_answers("1. a\n2. b\n3. c\n5. d\n", 4, 8)
        self.assertTrue(info["ok"])

    def test_splitter_unknown_schemes(self):
        for marks in (["(1)", "(2)", "(3)", "(5)"], ["A1:", "A2:", "A3:", "A5:"], ["Cevap 1 -", "Cevap 2 -", "Cevap 3 -",
                                                                                "Cevap 5 -"],
                      ["Answer one:", "Answer two:", "Answer three:", "Answer five:"]):
            t = "\n".join("%s answer %d" % (m, k) for k, m in enumerate(marks))
            segs, info = blind.split_answers(t, 4, 8)
            self.assertFalse(info["ok"], marks)
        # one stray 'Step 1:' inside a well numbered answer is not a scheme
        t = "1. a\n2. b\nStep 1: the lamp\n3. c\n5. d\n"
        self.assertTrue(blind.split_answers(t, 4, 8)[1]["ok"])

    def test_splitter_order_and_preamble(self):
        segs, info = blind.split_answers("1. a\n2. b\n6. c\n3. d\n5. e\n", 4, 8)
        self.assertFalse(info["ok"])
        self.assertIn("comes after", info["reason"])
        pre = "A long preamble that answers everything at once. " * 12
        segs, info = blind.split_answers(pre + "\n1. a\n2. b\n3. c\n5. d\n", 4, 8)
        self.assertFalse(info["ok"])
        self.assertIn("before the first question marker", info["reason"])

    def test_upper_bound_mark_counts_unclear_against_it(self):
        # 'man' said only with a generic cue is unclear; for '<= 1/5 call her a man' that must not be a pass
        d = make_round(["1. A man stands by the door.\n2. The lamp.\n3. A game.\n5. Night.\n"] * 5,
                       intent={MAN: scoped(MAN)})
        try:
            out, sh = blind.score_sheet(d)
            self.assertEqual(out["intent_counts"][MAN], 0)
            self.assertEqual(out["intent_parts"][MAN]["unclear"], 5)
            self.assertIn("blind.man_any", {c["key"] for c in sh.failed})
        finally:
            shutil.rmtree(d)

    def test_generic_cue_alone_is_unclear(self):
        spec = scoped(WOMAN)
        st = lambda t: [blind.classify_hit(h, spec)[0] for h in blind.scan(t, spec["words"])]
        self.assertEqual(st("A woman stands in the doorway of the left house."), ["unclear"])
        self.assertEqual(st("A woman stands under the lantern."), ["counted"])
        self.assertEqual(st("A woman in a hat stands by the door."), ["counted"])


class TestSheetWrap(unittest.TestCase):
    def test_long_lines_wrap_never_cut(self):
        t = "  V1 COUNTED Q7 (P2) 'adult': \"" + "word " * 200 + "end.\""
        lines = sheet.wrap_line(t, 120, 6)
        self.assertTrue(all(len(x) <= 120 for x in lines))
        self.assertEqual(" ".join(x.strip() for x in lines).split(), t.split())

    def test_render_height_grows_with_wrapped_lines(self):
        s1, s2 = sheet.Sheet("t"), sheet.Sheet("t")
        s1.info("short")
        s2.info("long " * 300, "quote")
        self.assertGreater(s2.render().height, s1.render().height + 21 * 5)


if __name__ == "__main__":
    unittest.main()
