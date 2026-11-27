// test_validate.cpp - the static validator (M1): every hour-light obligation V1..V18 has a
// positive and a negative fixture (native/tests/fixtures/validate/, written by
// native/tools/gen_validate_fixtures.py); the sample chapters validate clean; the structural
// checks; the catalogue checks; the stand set interface (UNDER REDESIGN with ACTION.md).
#include <cstdint>
#include <string>
#include <vector>

#include "m1_fixtures.h"
#include "st_catalog.h"
#include "st_chapter.h"
#include "st_test.h"
#include "st_validate.h"

using namespace st;

namespace {

std::string q(std::string s) {
    for (char& ch : s) {
        if (ch == '\'') ch = '"';
    }
    return s;
}

// The real catalogue plus one test mesh tagged open_flame (V16).
const Catalog& test_catalog() {
    static Catalog* c = nullptr;
    if (c == nullptr) {
        c = new Catalog(m1::catalog());
        AssetInfo fire;
        fire.id = "tst_open_flame";
        fire.bounds_hi = Vec3{0.3f, 0.6f, 0.3f};
        fire.tags.push_back("open_flame");
        c->add_asset(fire);
    }
    return *c;
}

bool load_fixture(const std::string& name, Chapter& out, std::string& why) {
    std::string text;
    if (!m1::read_file(m1::fixture_root() + "/validate/" + name, text)) {
        why = "cannot read fixture " + name;
        return false;
    }
    const LoadResult r = load_chapter_json(name, text, test_catalog(), out);
    if (!r.ok) why = name + " does not load:\n" + m1::joined(r.errors);
    return r.ok;
}

bool has_code(const ValidationReport& r, const std::string& code) {
    for (const std::string& e : r.errors) {
        if (e.compare(0, code.size() + 1, code + ":") == 0) return true;
    }
    return false;
}

ValidationReport validate_text(const std::string& extra, Chapter& c) {
    const LoadResult lr = m1::load_text(m1::chapter_with(q(extra)), c);
    if (!lr.ok) {
        ::st_test::fail(__FILE__, __LINE__, m1::joined(lr.errors));
        return ValidationReport{};
    }
    return validate_chapter(c, test_catalog());
}

}  // namespace

ST_TEST(validate_every_obligation_has_a_positive_and_a_negative_fixture) {
    for (int v = 1; v <= 18; ++v) {
        const std::string num = (v < 10 ? "0" : "") + std::to_string(v);
        const std::string code = "V" + std::to_string(v);
        Chapter pass, fail;
        std::string why;
        if (!load_fixture("v" + num + "_pass.json", pass, why)) {
            ::st_test::fail(__FILE__, __LINE__, why);
            continue;
        }
        if (!load_fixture("v" + num + "_fail.json", fail, why)) {
            ::st_test::fail(__FILE__, __LINE__, why);
            continue;
        }
        const ValidationReport rp = validate_chapter(pass, test_catalog());
        const ValidationReport rf = validate_chapter(fail, test_catalog());
        if (!rp.ok()) ::st_test::fail(__FILE__, __LINE__, "v" + num + "_pass has errors:\n" + m1::joined(rp.errors));
        if (!has_code(rf, code)) ::st_test::fail(__FILE__, __LINE__, "v" + num + "_fail has no " + code + " error:\n" + m1::joined(rf.errors));
    }
}

ST_TEST(validate_sample_chapters_are_clean) {
    for (const char* id : {"sandbox", "sandbox_hour", "calibration"}) {
        Chapter c;
        if (!m1::load_sample(id, c)) {
            ::st_test::fail(__FILE__, __LINE__, std::string(id) + " does not load");
            continue;
        }
        const ValidationReport r = validate_chapter(c, m1::catalog());
        if (!r.ok()) ::st_test::fail(__FILE__, __LINE__, std::string(id) + ":\n" + m1::joined(r.errors));
    }
    const ValidationReport rc = validate_catalog(m1::catalog());
    if (!rc.ok()) ::st_test::fail(__FILE__, __LINE__, m1::joined(rc.errors));
}

ST_TEST(validate_sandbox_hour_garden_windows_and_deliveries) {
    // The Hour Garden's street trigger reads four windows on band edges, each delivered by a lamp
    // or a paw mark: V6, V7, V15 pass; its abstract state space is too large for V14's 10^4 cap
    // and is reported as a warning, honestly.
    Chapter c;
    if (!m1::load_sample("sandbox_hour", c)) return;
    const ValidationReport r = validate_chapter(c, m1::catalog());
    ST_EXPECT(r.ok());
    ST_EXPECT(m1::has_message(r.warnings, "V14:"));
}

ST_TEST(validate_structure) {
    {
        Chapter c;
        const ValidationReport r = validate_text("'rail': {'nodes': [{'id': 'n0', 'pos': [0, 0, 0]}, {'id': 'n1', 'pos': [10, 0, 0]},"
                                                 "{'id': 'n2', 'pos': [50, 0, 0]}, {'id': 'n3', 'pos': [60, 0, 0]}],"
                                                 "'segments': [{'id': 's0', 'a': 'n0', 'b': 'n1'}, {'id': 's1', 'a': 'n2', 'b': 'n3'}]}",
                                                 c);
        ST_EXPECT(m1::has_message(r.errors, "node \"n2\" cannot be reached"));
        ST_EXPECT(m1::has_message(r.errors, "contains \"complete\""));
    }
    {
        Chapter c;
        const ValidationReport r = validate_text(
            "'items': [{'id': 'key', 'asset': 'tmp_key', 'at': 'hidden'}],"
            "'vars': {'open': 0}, 'triggers': [{'id': 'fin', 'when': 'open', 'do': [{'do': 'complete'}]}],"
            "'interactables': [{'id': 'door', 'at': 'n1', 'needs': 'key', 'do': [{'do': 'set', 'var': 'open', 'value': 1}],"
            "                   'do_missing': [{'do': 'lale_play', 'clip': 'shake_head'}]}]",
            c);
        ST_EXPECT(m1::has_message(r.errors, "item \"key\" is needed"));
    }
    {
        // A state gate that closes again is a possible strand; the gate classes.
        Chapter c;
        const ValidationReport r = validate_text(
            "'rail': {'nodes': [{'id': 'n0', 'pos': [0, 0, 0]}, {'id': 'n1', 'pos': [10, 0, 0]}, {'id': 'n2', 'pos': [20, 0, 0]},"
            "                   {'id': 'n3', 'pos': [30, 0, 0]}, {'id': 'n4', 'pos': [40, 0, 0]}],"
            "         'segments': [{'id': 's0', 'a': 'n0', 'b': 'n1'}, {'id': 's1', 'a': 'n1', 'b': 'n2', 'open_if': 'lever'},"
            "                      {'id': 's2', 'a': 'n2', 'b': 'n3', 'open_if': 'hour_in(5, 8)'},"
            "                      {'id': 's3', 'a': 'n3', 'b': 'n4', 'open_if': 'latch'}]},"
            "'vars': {'lever': 0, 'latch': 0},"
            "'interactables': [{'id': 'flip', 'at': 'n0', 'once': false, 'do': [{'do': 'add', 'var': 'lever', 'value': 1, 'mod': 2}]},"
            "                  {'id': 'open', 'at': 'n0', 'do': [{'do': 'set', 'var': 'latch', 'value': 1}]},"
            "                  {'id': 'end', 'at': 'n4', 'do': [{'do': 'complete'}]}]",
            c);
        ST_EXPECT(m1::has_message(r.warnings, "possible strand: segment \"s1\""));
        ST_EXPECT(gate_class(c, find_entity(c, "s0").index) == GateClass::Open);
        ST_EXPECT(gate_class(c, find_entity(c, "s1").index) == GateClass::Reclosable);
        ST_EXPECT(gate_class(c, find_entity(c, "s2").index) == GateClass::Time);
        ST_EXPECT(gate_class(c, find_entity(c, "s3").index) == GateClass::Latch);
        ST_EXPECT(expr_is_time_only(c, c.segments[2].open_if) && !expr_is_time_only(c, c.segments[3].open_if));
        // Reachability: with s1 closed nothing beyond n1.
        std::vector<bool> open(c.segments.size(), true);
        open[1] = false;
        const std::vector<bool> r1 = reachable_nodes(c, 0, Who::Player, &open);
        ST_EXPECT(r1[1] && !r1[2]);
        const std::vector<bool> r2 = reachable_nodes(c, 0, Who::Player, nullptr);
        ST_EXPECT(r2[4]);
        // The rail stand set: 0.25 m samples, region_kept cut at the re-closable gate.
        const StandSet s = rail_stand_set(c);
        ST_EXPECT(s.points.size() > 150u);
        bool cut = false;
        for (const StandPoint& p : s.points) {
            ST_EXPECT(p.region_open == s.start_region_open);
            if (p.segment == find_entity(c, "s1").index) cut = cut || p.region_kept < 0;
        }
        ST_EXPECT(cut);
    }
}

ST_TEST(validate_stand_set_is_an_input) {
    // V7's hand-flame delivery reads the stand set: the same chapter passes with the rail's stand
    // set and fails with a stand set where Lale can never come close (a future movement model).
    const std::string extra =
        "'items': [{'id': 'taper', 'asset': 'tmp_taper', 'at': [1, 0, 0], 'flame': {}}],"
        "'props': [{'id': 'bud', 'asset': 'tmp_flower', 'at': [5, 0, 0.3], 'of_place': true, 'hour_anchor': [5.25, 1.0, 0.3],"
        "           'binds': [{'param': 'y', 'by': 'here', 'keys': [[5.75, 0], [8.5, 1]]}]}],"
        "'vars': {'got': 0}, 'triggers': [{'id': 'b', 'when': 'hour_at(bud, 4.0, 5.75)', 'do': [{'do': 'set', 'var': 'got', 'value': 1}]},"
        "   {'id': 'fin', 'when': 'got', 'do': [{'do': 'complete'}]}],"
        "'time': {'mode': 'arc', 'arc': [6.0, 8.0], 'start': 6.5},"
        "'start': {'at': 'n0', 'lokum_flame': {'hour': 5.0}}";
    Chapter c;
    const ValidationReport rail = validate_text(extra, c);
    ST_EXPECT(!has_code(rail, "V7"));
    StandSet far;
    StandPoint p;
    p.pos = Vec3{40.0f, 0.0f, 0.0f};
    p.region_open = 0;
    p.region_kept = 0;
    far.points.push_back(p);
    far.start_region_open = 0;
    far.start_region_kept = 0;
    const ValidationReport moved = validate_chapter(c, test_catalog(), far);
    ST_EXPECT(has_code(moved, "V7"));
}

ST_TEST(validate_catalog_lens_colours_and_bands) {
    Catalog c = m1::catalog();
    GameInfo g = c.game();
    for (LensInfo& l : g.lenses) {
        if (l.id == "dawn") l.color = rgb(1.0f, 0.78f, 0.6f);  // the old Dawn colour (#ffc89a)
    }
    c.set_game(g);
    const ValidationReport r = validate_catalog(c);
    ST_EXPECT(m1::has_message(r.errors, "lens \"dawn\""));
    GameInfo g2 = m1::catalog().game();
    g2.hour_light.bands[3].to = 16.0f;  // overlaps sunset
    c.set_game(g2);
    ST_EXPECT(m1::has_message(validate_catalog(c).errors, "tile"));
}

ST_TEST(validate_v18_reproduces_finding_f1_of_the_p2_walkthrough) {
    // DATA_FORMATS appendix B F1: in P2 the taper held by the pot reaches the cat's AUTHORED anchor
    // (108.4, 0.75, 0.6) at best 0.65 m (reach 0.8): 0.15 m from the edge, V18 must say so; the
    // proposed anchor (108.4, 0.85, 0.45) is 0.47 m away and passes. Rail at z 0 (finding F4).
    const std::string tmpl =
        "'time': {'mode': 'fixed', 'start': 5.283, 'goal': 5.283, 'astrolabe': false},"
        "'rail': {'nodes': [{'id': 'n0', 'pos': [100, 0, 0]}, {'id': 'n1', 'pos': [112, 0, 0]}],"
        "         'segments': [{'id': 's0', 'a': 'n0', 'b': 'n1'}]},"
        "'start': {'at': 'n0', 'lokum': 'follow', 'lokum_flame': false},"
        "'props': [{'id': 'lantern', 'asset': 'tmp_lantern', 'at': [104.6, 0, 0.9],"
        "           'flame': {'point': [0, 1.7, 0], 'reach': 1.5, 'lit': true, 'hour': 18.783, 'fixed': true}}],"
        "'items': [{'id': 'taper', 'asset': 'tmp_taper', 'at': [104.2, 1.0, 0.9], 'flame': {'reach': 0.8}, 'consume': 'return_home'}],"
        "'actors': [{'id': 'cat', 'rig': 'stick', 'at': [108.4, 0.4, 0.6], 'of_place': true, 'clock': 'here', 'anchor': ANCHOR,"
        "            'schedule': [{'from': 15.5, 'to': 19.5, 'at': [99.5, 0, 2], 'state': 'supper'},"
        "                         {'from': 19.5, 'to': 15.5, 'state': 'on_pot'}]}],"
        "'vars': {'fed': 0}, 'triggers': [{'id': 'supper', 'when': 'hour_at(cat, 15.5, 19.5)', 'do': [{'do': 'set', 'var': 'fed', 'value': 1}]},"
        "   {'id': 'fin', 'when': 'fed', 'do': [{'do': 'complete'}]}]";
    auto run = [&](const char* anchor) {
        std::string t = tmpl;
        t.replace(t.find("ANCHOR"), 6, anchor);
        Chapter c;
        return validate_text(t, c);
    };
    const ValidationReport authored = run("[108.4, 0.75, 0.6]");
    ST_EXPECT(has_code(authored, "V18"));
    ST_EXPECT(m1::has_message(authored.errors, "the hand flame"));
    const ValidationReport proposed = run("[108.4, 0.85, 0.45]");
    ST_EXPECT(!has_code(proposed, "V18"));
}

// MECHANIC R6.2 / R6.9 as marked [action, 2026-11-27]: no hour changes collision. An hour gate on
// a way Lale walks is warned about (an error once M3b replaces the rail); Lokum-only ways and
// latch gates are not.
ST_TEST(validate_R6_2_action_mark_no_hour_gate_on_lale_ways) {
    Chapter c;
    const ValidationReport r = validate_text(
        "'rail': {'nodes': [{'id': 'n0', 'pos': [0, 0, 0]}, {'id': 'n1', 'pos': [5, 0, 0]}, {'id': 'n2', 'pos': [10, 0, 0]},"
        "                  {'id': 'n3', 'pos': [15, 0, 0]}],"
        "         'segments': [{'id': 's0', 'a': 'n0', 'b': 'n1', 'open_if': 'hour_in(5, 8)'},"
        "                      {'id': 's1', 'a': 'n1', 'b': 'n2', 'who': 'companion', 'open_if': 'hour_in(5, 8)'},"
        "                      {'id': 's2', 'a': 'n2', 'b': 'n3', 'open_if': '1'}]}",
        c);
    // binding since the marks: an error (was a warning); a constant open_if is not a gate
    std::int32_t on_s0 = 0;
    std::int32_t on_s1 = 0;
    std::int32_t on_s2 = 0;
    for (const std::string& w : r.errors) {
        if (w.find("segment \"s0\": Lale's way opens by an hour") != std::string::npos) ++on_s0;
        if (w.find("segment \"s1\": Lale's way opens by an hour") != std::string::npos) ++on_s1;
        if (w.find("segment \"s2\"") != std::string::npos) ++on_s2;
    }
    ST_EXPECT(on_s0 == 1);
    ST_EXPECT(on_s1 == 0);
    ST_EXPECT(on_s2 == 0);
}
