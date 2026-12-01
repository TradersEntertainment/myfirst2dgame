// test_lokum.cpp - st_lokum (owner: builder 4): Lokum, an active partner. The architecture pass wrote the smoke tests
// below (the design's numbers, placing him); builder 4 adds the behaviour tests, named by section 9 of
// docs/design/REWORK_2026_12.md (lokum_9_follows_2_to_6_m_behind, lokum_9_springboard_bounces_2_6_m,
// lokum_9_shell_slides_12_5_m_s_to_12_m_or_a_wall, lokum_9_plate_holds_until_q, lokum_9_golden_shell_25_s, ...).
// (The brief's test_gear_lokum.cpp is split into test_gear.cpp and test_lokum.cpp so builders 3 and 4 never edit one
// file.) Run alone: make -C native combat-test FILTER=lokum
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>

#include "st_combat_types.h"
#include "st_lokum.h"
#include "st_strike.h"
#include "st_test.h"

using namespace st;

namespace lokum_test {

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

}  // namespace lokum_test

ST_TEST(lokum_9_defaults_are_the_design) {
    const LokumTuning t = lokum_defaults();
    ST_EXPECT_NEAR(t.follow_near, 2.0f, 1e-6);
    ST_EXPECT_NEAR(t.follow_far, 6.0f, 1e-6);
    ST_EXPECT_NEAR(t.hurry_speed, 5.0f, 1e-6);
    ST_EXPECT_NEAR(t.catch_up_behind, 16.0f, 1e-6);
    ST_EXPECT_NEAR(t.springboard_min_fall, 2.0f, 1e-6);
    ST_EXPECT_NEAR(t.springboard_apex, 2.6f, 1e-6);
    ST_EXPECT_NEAR(t.send_range, 12.0f, 1e-6);
    ST_EXPECT_EQ(t.withdraw_steps, 24);
    ST_EXPECT_NEAR(t.shell_speed, 12.5f, 1e-6);
    ST_EXPECT_NEAR(t.shell_range, 12.0f, 1e-6);
    ST_EXPECT_NEAR(t.gather_radius, 6.0f, 1e-6);
    ST_EXPECT_NEAR(t.gather_foe_clear, 3.0f, 1e-6);
    ST_EXPECT_NEAR(t.scale, 0.8f, 1e-6);
    ST_EXPECT_EQ(t.candle_hour_min, 18 * 60 + 30);   // REWORK 15.13: grandfather's evening unless the chapter says
}

ST_TEST(lokum_place_and_his_shell_top) {
    const LokumTuning t = lokum_defaults();
    PoleFlame candle;
    candle.lit = true;
    candle.hour_min = 317;
    LokumState s;
    init_lokum(s, Vec2{3.0f, 0.0f}, candle);
    ST_EXPECT(s.mode == LokumMode::Follow);
    ST_EXPECT(s.candle.lit);
    const Box2 top = lokum_shell_top(s, t);
    ST_EXPECT(box_valid(top));
    ST_EXPECT_NEAR(top.hi.y, 0.55f, 1e-6);
    LokumWorld w;
    LokumPlate p;
    p.id = "plate_1";
    p.held = true;
    w.plates.push_back(p);
    place_lokum(s, w, Vec2{10.0f, 0.0f});
    ST_EXPECT_NEAR(s.feet.x, 10.0f, 1e-6);
    ST_EXPECT(!w.plates[0].held);
    ST_EXPECT(!lokum_holding_plate(s, w, "plate_1"));
}

ST_TEST(lokum_hold_keeps_a_q_press_for_the_next_step) {
    LokumState s;
    LokumInput in;
    in.send_pressed = true;
    hold_lokum(s, in);
    ST_EXPECT(s.send_pending);
    ST_EXPECT_STR(std::string(lokum_mode_name(LokumMode::OnPlate)), "on_plate");
}

ST_TEST(lokum_parse_reads_his_section_of_combat_json) {
    std::string text;
    ST_EXPECT(lokum_test::read_file(lokum_test::data_root() + "/combat.json", text));
    LokumTuning t;
    t.shell_speed = -1.0f;           // the loader must write every field
    CombatReport report;
    ST_EXPECT(parse_lokum(text, t, report));
    ST_EXPECT(report.ok());
    ST_EXPECT_NEAR(t.shell_speed, 12.5f, 1e-6);
    ST_EXPECT_NEAR(t.springboard_apex, 2.6f, 1e-6);
    LokumTuning kept = lokum_defaults();
    CombatReport bad;
    ST_EXPECT(!parse_lokum("[1, 2", kept, bad));
    ST_EXPECT(!bad.ok());
}
