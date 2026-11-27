// test_feel.cpp - st_feel: feel.json is the single source (A1.2), the compiled defaults equal it,
// a bad hot reload changes nothing, the blind presets of the phase A gate load and do what they say.
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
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

ST_TEST(feel_presets_1_2_3_blind_choices) {
    const std::string text = feel_test::feel_text();
    std::vector<FeelPresetInfo> presets;
    FeelReport rep;
    ST_EXPECT(list_feel_presets(text, presets, rep));
    ST_EXPECT(presets.size() == 3);
    const char* const keys[3] = {"1", "2", "3"};
    // One question per blind round: the three lengths share the 0.11 s run-up (the 0.11 / 0.14 s
    // run-up is its own A/B at the default length, through F5).
    const float accel[3] = {0.11f, 0.11f, 0.11f};
    const float length[3] = {2.5f, 2.25f, 2.8f};
    for (std::size_t i = 0; i < 3 && i < presets.size(); ++i) {
        ST_EXPECT_STR(presets[i].key, keys[i]);
        ST_EXPECT_STR(presets[i].label, keys[i]);  // unlabelled to the player
        Feel f;
        ST_EXPECT(parse_feel(text, keys[i], f, rep));
        ST_EXPECT_STR(f.preset, keys[i]);
        ST_EXPECT_NEAR(f.body.run_accel_time, accel[i], 1e-6);
        const BodyTuning t = derive_body_tuning(f.body);
        ST_EXPECT_NEAR(feel_test::jump_length(t), length[i], 0.1);
        // every preset keeps the same apex and keeps falls up to 1.15 m light, and 1.6 m hard (2.3)
        ST_EXPECT_NEAR(simulate_arc_rise(t, t.v0_run, -1, nullptr), 0.95f, 0.01);
        ST_EXPECT(feel_test::walk_off_class(t, 1.15f) == LandingClass::Light);
        ST_EXPECT(feel_test::walk_off_class(t, 1.6f) == LandingClass::Hard);
    }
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
    // out of range (36 for 3.6)
    bad = text;
    replace_all(bad, "\"run_speed\": 3.6", "\"run_speed\": 36");
    ST_EXPECT(!parse_feel(bad, "", f, rep));
    ST_EXPECT(feel_body_equal(f.body, before.body));
    // a fraction for a step count
    bad = text;
    replace_all(bad, "\"coyote_steps\": 14", "\"coyote_steps\": 14.5");
    ST_EXPECT(!parse_feel(bad, "", f, rep));
    // broken JSON
    ST_EXPECT(!parse_feel("{\"version\": 1, \"body\": {", "", f, rep));
    ST_EXPECT(rep.errors.size() == 1 && contains(rep.errors[0], "feel.json:"));
    // an unknown preset
    ST_EXPECT(!parse_feel(text, "9", f, rep));
    ST_EXPECT(feel_body_equal(f.body, before.body) && f.preset == "2");
    // a cross-field rule
    bad = text;
    replace_all(bad, "\"jump_apex_stand\": 0.5", "\"jump_apex_stand\": 1.5");
    ST_EXPECT(!parse_feel(bad, "", f, rep));
}

ST_TEST(feel_partial_file_warns_and_uses_defaults) {
    Feel f;
    FeelReport rep;
    ST_EXPECT(parse_feel("{\"version\": 1, \"body\": {\"run_speed\": 4.0}}", "", f, rep));
    ST_EXPECT(!rep.warnings.empty());
    ST_EXPECT_NEAR(f.body.run_speed, 4.0f, 1e-6);
    ST_EXPECT_NEAR(f.body.walk_speed, 1.4f, 1e-6);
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
    ST_EXPECT(contains(lines, "run_speed 3.6\n"));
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
