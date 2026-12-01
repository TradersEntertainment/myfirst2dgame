// test_feel.cpp - st_feel: feel.json is the single source (A1.2), the compiled defaults equal it,
// a bad hot reload changes nothing, the blind presets of the phase A gate load and do what they say.
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "st_body.h"
#include "st_feel.h"
#include "st_json.h"
#include "st_str.h"
#include "st_test.h"

using namespace st;

namespace feel_test {

std::string data_root() {
    const char* env = std::getenv("ST_DATA_DIR");
    if (env != nullptr && env[0] != 0) return env;
    return "../Sunturn/Content/Sunturn/Data";
}

bool read_file(const std::string& path, std::string& out) {
    std::FILE* f = std::fopen(path.c_str(), "rb");
    if (f == nullptr) return false;
    char buf[65536];
    out.clear();
    for (;;) {
        const std::size_t n = std::fread(buf, 1, sizeof buf, f);
        out.append(buf, n);
        if (n < sizeof buf) break;
    }
    std::fclose(f);
    return true;
}

std::string feel_text() {
    std::string text;
    if (!read_file(data_root() + "/feel.json", text)) ::st_test::fail(__FILE__, __LINE__, "cannot read feel.json");
    return text;
}

// Running jump length with a tuning (flat ground, run-up 80 steps, jump held).
float jump_length(const BodyTuning& t) {
    Collision c;
    CollisionSegment g;
    g.a = Vec2{-100.0f, 0.0f};
    g.b = Vec2{400.0f, 0.0f};
    c.segments.push_back(g);
    BodyMotion s;
    place_body(s, Vec2{0.0f, 0.0f}, t, c);
    BodyEvents ev;
    BodyInput in;
    in.move = 1.0f;
    for (std::int32_t i = 0; i < 80; ++i) step_body(s, in, t, c, ev);
    const float x0 = s.pos.x;
    for (std::int32_t k = 0; k < 400; ++k) {
        in.jump_pressed = k == 0;
        in.jump_held = true;
        step_body(s, in, t, c, ev);
        for (std::int32_t e = 0; e < ev.count; ++e) {
            if (ev.items[static_cast<std::size_t>(e)].kind == BodyEventKind::Landed) return s.pos.x - x0;
        }
    }
    return -1.0f;
}

// The landing class of a slow walk off a ledge of height h (stick 0.3, from 0.3 m before the lip).
LandingClass walk_off_class(const BodyTuning& t, float h) {
    Collision c;
    CollisionSegment top;
    top.a = Vec2{-100.0f, h};
    top.b = Vec2{0.0f, h};
    CollisionSegment wall;
    wall.a = Vec2{0.0f, 0.0f};
    wall.b = Vec2{0.0f, h};
    CollisionSegment ground;
    ground.a = Vec2{0.0f, 0.0f};
    ground.b = Vec2{400.0f, 0.0f};
    c.segments.push_back(top);
    c.segments.push_back(wall);
    c.segments.push_back(ground);
    BodyMotion s;
    place_body(s, Vec2{-0.3f, h}, t, c);
    BodyEvents ev;
    BodyInput in;
    in.move = 0.3f;
    for (std::int32_t k = 0; k < 600; ++k) {
        step_body(s, in, t, c, ev);
        for (std::int32_t e = 0; e < ev.count; ++e) {
            const BodyEvent& b = ev.items[static_cast<std::size_t>(e)];
            if (b.kind == BodyEventKind::Landed) return static_cast<LandingClass>(b.detail);
        }
    }
    return LandingClass::Roll;  // never landed: fails both expectations
}

}  // namespace feel_test

ST_TEST(feel_A1_2_defaults_equal_file) {
    const std::string text = feel_test::feel_text();
    Feel f;
    FeelReport rep;
    ST_EXPECT(parse_feel(text, "", f, rep));
    for (const std::string& e : rep.errors) ::st_test::fail(__FILE__, __LINE__, e);
    for (const std::string& w : rep.warnings) ::st_test::fail(__FILE__, __LINE__, w);  // every key present
    const Feel d = feel_defaults();
    ST_EXPECT_STR(feel_body_diff(f.body, d.body), "");
    ST_EXPECT(feel_body_equal(f.body, d.body));
    ST_EXPECT(f.source_hash == feel_text_hash(text));
    ST_EXPECT(f.preset.empty());
}

// Steps from rest to run_speed at full stick (flat ground).
namespace feel_test {
std::int32_t runup_steps(const BodyTuning& t) {
    Collision c;
    CollisionSegment g;
    g.a = Vec2{-100.0f, 0.0f};
    g.b = Vec2{400.0f, 0.0f};
    c.segments.push_back(g);
    BodyMotion s;
    place_body(s, Vec2{0.0f, 0.0f}, t, c);
    BodyEvents ev;
    BodyInput in;
    in.move = 1.0f;
    std::int32_t n = 0;
    while (s.vel.x < t.p.run_speed && n < 200) {
        step_body(s, in, t, c, ev);
        ++n;
    }
    return n;
}
}  // namespace feel_test

// The director's decision 2 (2026-11-27): the blind choice is two independent choices. Keys 1 / 2
// switch the run-up and change nothing else; keys 3 / 4 / 5 switch the running jump's timing and change
// nothing else (the same apex, the fall rule, landing classes scaled so the same falls stay light and hard).
// The rework (2026-12-01; ruling 18 retires them from the game, the data stays for the lab's tools) re-centred them:
// run-up 0.04 / 0.065 s (5 / 8 steps); the same 2.4 m apex for apex steps 32 / 36 / 40 with fall gravity 1.86 x its
// own rise gravity, so at 6 m/s the running jump is 6 x (58 / 63 / 70 air steps) / 120 = 2.90 / 3.15 / 3.50 m long.
ST_TEST(feel_blind_choices_runup_and_length) {
    const std::string text = feel_test::feel_text();
    std::vector<FeelPresetInfo> presets;
    FeelReport rep;
    ST_EXPECT(list_feel_presets(text, presets, rep));
    ST_EXPECT(presets.size() == 5);
    const char* const keys[5] = {"1", "2", "3", "4", "5"};
    const char* const groups[5] = {"runup", "runup", "length", "length", "length"};
    for (std::size_t i = 0; i < 5 && i < presets.size(); ++i) {
        ST_EXPECT_STR(presets[i].key, keys[i]);
        ST_EXPECT_STR(presets[i].label, keys[i]);  // unlabelled to the player
        ST_EXPECT_STR(presets[i].group, groups[i]);
    }
    Feel base;
    ST_EXPECT(parse_feel(text, "", base, rep));
    // the start of the lab: 1 + 4 is the base values exactly
    Feel start;
    ST_EXPECT(parse_feel(text, "1+4", start, rep));
    ST_EXPECT_STR(start.preset, "1+4");
    ST_EXPECT_STR(feel_body_diff(start.body, base.body), "");
    // run-up: only run_accel_time differs, in every length
    const char* const lengths[3] = {"3", "4", "5"};
    const float want_length[3] = {2.9f, 3.15f, 3.5f};
    for (std::size_t l = 0; l < 3; ++l) {
        Feel a;
        Feel b;
        ST_EXPECT(parse_feel(text, std::string("1+") + lengths[l], a, rep));
        ST_EXPECT(parse_feel(text, std::string("2+") + lengths[l], b, rep));
        ST_EXPECT_NEAR(a.body.run_accel_time, 0.04f, 1e-6);
        ST_EXPECT_NEAR(b.body.run_accel_time, 0.065f, 1e-6);
        FeelBody b_back = b.body;
        b_back.run_accel_time = a.body.run_accel_time;
        ST_EXPECT_STR(feel_body_diff(a.body, b_back), "");
        const BodyTuning ta = derive_body_tuning(a.body);
        const BodyTuning tb = derive_body_tuning(b.body);
        const std::int32_t na = feel_test::runup_steps(ta);
        const std::int32_t nb = feel_test::runup_steps(tb);
        ST_EXPECT(na >= 4 && na <= 5);  // the rework: 4-5 steps (0.04 s = 4.8 steps)
        ST_EXPECT(nb >= 7 && nb <= 9);  // 8 +- 1 (0.065 s = 7.8 steps, v1.0's)
        // length: the same for both run-ups (the run-up changes nothing else)
        const float la = feel_test::jump_length(ta);
        const float lb = feel_test::jump_length(tb);
        ST_EXPECT_NEAR(la, want_length[l], 0.1);
        ST_EXPECT_NEAR(la, lb, 1e-4);
        // every length keeps the apex, the fall rule, and the same falls light / hard (2.3)
        ST_EXPECT_NEAR(simulate_arc_rise(ta, ta.v0_run, -1, nullptr), 2.4f, 0.01);
        ST_EXPECT_NEAR(a.body.fall_gravity / ta.g_up, base.body.fall_gravity / derive_body_tuning(base.body).g_up, 0.005);
        // the drop rule: a walk-off as deep as her full jump (2.4 m) lands light in every timing, one of 2.6 m hard
        ST_EXPECT(feel_test::walk_off_class(ta, 2.4f) == LandingClass::Light);
        ST_EXPECT(feel_test::walk_off_class(ta, 2.6f) == LandingClass::Hard);
        // a length choice touches only the length fields
        FeelBody only_len = a.body;
        only_len.jump_apex_steps = base.body.jump_apex_steps;
        only_len.fall_gravity = base.body.fall_gravity;
        only_len.terminal_speed = base.body.terminal_speed;
        only_len.hard_landing_speed = base.body.hard_landing_speed;
        ST_EXPECT_STR(feel_body_diff(only_len, base.body), "");
    }
    // combinations: two of one group, a field set twice, an unknown key: refused, nothing applied
    Feel f = start;
    ST_EXPECT(!parse_feel(text, "1+2", f, rep));
    ST_EXPECT(!rep.errors.empty() && contains(rep.errors[0], "runup"));
    ST_EXPECT(!parse_feel(text, "3+5", f, rep));
    ST_EXPECT(!parse_feel(text, "1+9", f, rep));
    ST_EXPECT(!parse_feel(text, "1+", f, rep));
    ST_EXPECT_STR(f.preset, "1+4");
    std::string twice = text;
    replace_all(twice, "\"run_accel_time\": 0.065", "\"run_accel_time\": 0.065, \"fall_gravity\": 20");
    ST_EXPECT(!parse_feel(twice, "2+3", f, rep));
    ST_EXPECT(!rep.errors.empty() && contains(rep.errors[0], "also set by another preset"));
    ST_EXPECT(parse_feel(twice, "2+4", f, rep));  // alone it is a legal (if mixed) preset
}

// The director's decision 9 (2026-11-27): the body's derived constants come from no std::pow or
// std::tan (their last bits differ between C libraries; a session recorded on the owner's PC after an
// F5 retune must replay here). derive_body_tuning's outputs pinned as bit patterns for the default
// tuning and for each blind choice. If a deliberate change of the derivation moves them, print the
// new patterns (the failure message shows them) and update this table in the same change.
namespace feel_test {

std::uint32_t bits(float v) {
    std::uint32_t u = 0;
    std::memcpy(&u, &v, sizeof u);
    return u;
}

std::string hex_digits(std::uint64_t v, std::int32_t n) {
    const char* const d = "0123456789abcdef";
    std::string out(static_cast<std::size_t>(n), '0');
    for (std::int32_t i = n - 1; i >= 0; --i) {
        out[static_cast<std::size_t>(i)] = d[v & 0xFu];
        v >>= 4;
    }
    return out;
}
std::string hex32(std::uint32_t v) { return hex_digits(v, 8); }
std::string hex64(std::uint64_t v) { return hex_digits(v, 16); }

std::uint64_t table_hash(const BodyTuning& t) {
    std::uint64_t h = 14695981039346656037ull;
    for (float v : t.apex_rise) {
        const std::uint32_t u = bits(v);
        for (std::int32_t k = 0; k < 4; ++k) {
            h ^= static_cast<std::uint64_t>((u >> (8 * k)) & 0xFFu);
            h *= 1099511628211ull;
        }
    }
    return h;
}

std::string tuning_bits(const BodyTuning& t) {
    const float v[10] = {t.run_accel, t.g_up, t.g_cut, t.g_cut_run, t.v0_run, t.v0_stand,
                         t.stop_mult, t.stop_sub, t.floor_slope_tan, t.apex_table_max_vy};
    std::string out;
    for (float x : v) {
        if (!out.empty()) out += ' ';
        out += hex32(bits(x));
    }
    out += ' ';
    out += hex64(table_hash(t));
    return out;
}

}  // namespace feel_test

ST_TEST(feel_derived_constants_pinned_as_bits) {
    const std::string text = feel_test::feel_text();
    const char* const combos[4] = {"1+4", "2+4", "1+3", "1+5"};
    // run_accel g_up g_cut g_cut_run v0_run v0_stand stop_mult stop_sub floor_slope_tan apex_table_max_vy
    // and an FNV-1a 64 of the apex table's 256 floats
    const char* const want[4] = {
        // the rework (2026-12-01): the new defaults and presets moved every row (run_accel 0x43160000 = 150 = 6.0 / 0.04;
        // g_up 0x426640d2 = 57.563; 2+4: 6.0 / 0.065 = 92.31; the standing and running jumps are equal, so are their
        // launch speeds and cut gravities)
        "43160000 426640d2 4321676e 4321676e 4186dc57 4186dc57 3f18ee6c 3eb486d2 3f800000 41be16d3 849cde4fbeaef470",
        "42b89d8a 426640d2 4321676e 4321676e 4186dc57 4186dc57 3f18ee6c 3eb486d2 3f800000 41be16d3 849cde4fbeaef470",
        "43160000 42909153 434be6c8 434be6c8 419754df 419754df 3f18ee6c 3eb486d2 3f800000 41d40c3a 6073928cd616f768",
        "43160000 423bf2de 43030886 43030886 41734177 41734177 3f18ee6c 3eb486d2 3f800000 41ac8365 51f36dbbcec458a5",
    };
    for (std::size_t i = 0; i < 4; ++i) {
        Feel f;
        FeelReport rep;
        ST_EXPECT(parse_feel(text, combos[i], f, rep));
        const std::string got = feel_test::tuning_bits(derive_body_tuning(f.body));
        if (got != want[i]) ::st_test::fail(__FILE__, __LINE__, std::string(combos[i]) + ": " + got);
    }
    // the compiled defaults are the 1+4 row too
    const std::string d = feel_test::tuning_bits(derive_body_tuning(FeelBody{}));
    if (d != want[0]) ::st_test::fail(__FILE__, __LINE__, std::string("defaults: ") + d);
}

ST_TEST(feel_bad_reload_changes_nothing) {
    const std::string text = feel_test::feel_text();
    Feel f;
    FeelReport rep;
    ST_EXPECT(parse_feel(text, "2", f, rep));
    const Feel before = f;
    // a typo in a key
    std::string bad = text;
    replace_all(bad, "\"run_speed\"", "\"run_sped\"");
    ST_EXPECT(!parse_feel(bad, "", f, rep));
    ST_EXPECT(!rep.errors.empty() && contains(rep.errors[0], "run_sped"));
    ST_EXPECT(feel_body_equal(f.body, before.body) && f.preset == "2");
    // out of range (60 for 6.0)
    bad = text;
    replace_all(bad, "\"run_speed\": 6.0", "\"run_speed\": 60");
    ST_EXPECT(!parse_feel(bad, "", f, rep));
    ST_EXPECT(feel_body_equal(f.body, before.body));
    // a fraction for a step count
    bad = text;
    replace_all(bad, "\"coyote_steps\": 13", "\"coyote_steps\": 13.5");
    ST_EXPECT(!parse_feel(bad, "", f, rep));
    // the rework's new keys are checked as the others: a fraction for the dash's steps
    bad = text;
    replace_all(bad, "\"dash_steps\": 15", "\"dash_steps\": 15.5");
    ST_EXPECT(!parse_feel(bad, "", f, rep));
    // broken JSON
    ST_EXPECT(!parse_feel("{\"version\": 1, \"body\": {", "", f, rep));
    ST_EXPECT(rep.errors.size() == 1 && contains(rep.errors[0], "feel.json:"));
    // an unknown preset
    ST_EXPECT(!parse_feel(text, "9", f, rep));
    ST_EXPECT(feel_body_equal(f.body, before.body) && f.preset == "2");
    // a cross-field rule (the standing jump above the running one)
    bad = text;
    replace_all(bad, "\"jump_apex_stand\": 2.4", "\"jump_apex_stand\": 2.6");
    ST_EXPECT(!parse_feel(bad, "", f, rep));
}

ST_TEST(feel_partial_file_warns_and_uses_defaults) {
    Feel f;
    FeelReport rep;
    ST_EXPECT(parse_feel("{\"version\": 1, \"body\": {\"run_speed\": 4.0}}", "", f, rep));
    ST_EXPECT(!rep.warnings.empty());
    ST_EXPECT_NEAR(f.body.run_speed, 4.0f, 1e-6);
    ST_EXPECT_NEAR(f.body.walk_speed, 1.8f, 1e-6);  // the compiled default (v1.0, kept by the rework)
}

ST_TEST(feel_text_hash_ignores_crlf) {
    ST_EXPECT(feel_text_hash("{\n\"a\": 1\n}\n") == feel_text_hash("{\r\n\"a\": 1\r\n}\r\n"));
    ST_EXPECT(feel_text_hash("{\"a\": 1}") != feel_text_hash("{\"a\": 2}"));
}

ST_TEST(feel_field_table_round_trip) {
    FeelBody b;
    ST_EXPECT(feel_body_field_count() > 50);
    for (std::size_t i = 0; i < feel_body_field_count(); ++i) {
        const FeelFieldInfo info = feel_body_field(i);
        ST_EXPECT(!info.key.empty());
        const float v = feel_body_get(b, i);
        ST_EXPECT(v >= info.lo && v <= info.hi);  // every default inside its own range
        ST_EXPECT(feel_body_set(b, i, v));
    }
    ST_EXPECT(!feel_body_set(b, 0, -1.0f));
    std::string lines;
    append_feel_body_lines(lines, b);
    ST_EXPECT(contains(lines, "run_speed 6\n"));
    ST_EXPECT(contains(lines, "dash_speed 18\n"));
}

ST_TEST(feel_collision_json_core_delta_10_2) {
    const char* text =
        "{\"plane_z\": 0.0,"
        " \"segments\": [{\"a\": [70.0, 0.0], \"b\": [92.0, 0.0], \"kind\": \"ground\", \"safe\": true},"
        "                {\"a\": [80.0, 0.0], \"b\": [80.0, 0.0]}],"
        " \"one_way\":  [{\"a\": [74.0, 1.6], \"b\": [75.2, 1.6]}],"
        " \"voids\":    [{\"min\": [40.0, -6.0], \"max\": [42.4, -0.2]}],"
        " \"no_vault\": [{\"min\": [100.0, 0.0], \"max\": [112.0, 3.0]}],"
        " \"barriers\": [{\"id\": \"stair_gate\", \"a\": [118.0, 0.0], \"b\": [118.0, 3.2], \"lokum_only\": true}]}";
    json::Value v;
    json::ParseError pe;
    ST_EXPECT(json::parse(text, v, pe));
    Collision c;
    json::Diag diag("test");
    ST_EXPECT(parse_collision(v, c, diag));
    ST_EXPECT(c.segments.size() == 3);  // the zero-length one is skipped with a warning
    ST_EXPECT(diag.warnings().size() == 1);
    ST_EXPECT(c.segments[0].safe && c.segments[0].kind == SegmentKind::Ground);
    ST_EXPECT(c.segments[1].kind == SegmentKind::OneWay);
    ST_EXPECT(c.segments[2].kind == SegmentKind::Barrier && c.segments[2].lokum_only);
    ST_EXPECT(c.voids.size() == 1 && c.no_vault.size() == 1);
    ST_EXPECT_NEAR(c.voids[0].hi.x, 42.4f, 1e-5);
    json::Value bad;
    ST_EXPECT(json::parse("{\"segmants\": []}", bad, pe));
    Collision c2;
    json::Diag d2("test");
    ST_EXPECT(!parse_collision(bad, c2, d2));
}
