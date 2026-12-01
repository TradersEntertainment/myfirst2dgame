// test_lokum.cpp - st_lokum (owner: builder 4): Lokum, an active partner (REWORK 9 with ruling 15.13). The architecture
// pass wrote the first smoke tests (the design's numbers, placing him); builder 4 added the behaviour, played on the fight
// sandbox with her real body and the real fight: following and hurrying, the never-seen catch-up, the springboard and
// the pogo on his shell, Q's withdraw and slide (12.5 m/s, 12 m or a wall), beetles flipped and foes hit by the shell's
// level, ground lamps lit with his candle's hour, buttons, weight plates holding doors, gathering, the golden shell.
// (The brief's test_gear_lokum.cpp is split into test_gear.cpp and test_lokum.cpp so builders 3 and 4 never edit one
// file.) Run alone: make -C native combat-test FILTER=lokum
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

#include "../sandbox/combat_sandbox.h"
#include "st_body.h"
#include "st_combat.h"
#include "st_combat_types.h"
#include "st_feel.h"
#include "st_foes.h"
#include "st_gear.h"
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

std::string script_path(const std::string& name) { return data_root() + "/../../../../native/sandbox/scripts/" + name; }

std::string with(const std::string& text, const std::string& from, const std::string& to) {
    std::string t = text;
    const std::size_t at = t.find(from);
    ST_EXPECT(at != std::string::npos);
    if (at != std::string::npos) t.replace(at, from.size(), to);
    return t;
}

// One step's keys (combat_sandbox.h's letters); presses only on the first step.
stsandbox::SandboxKeys keys(const char* letters, bool first) {
    stsandbox::SandboxKeys k;
    for (const char* c = letters; *c != 0; ++c) {
        switch (*c) {
            case 'l': k.move -= 1.0f; break;
            case 'r': k.move += 1.0f; break;
            case 'D': k.down = true; break;
            case 'J':
                k.jump_pressed = first;
                k.jump_held = true;
                break;
            case 'X': k.strike_pressed = first; break;
            case 'Q': k.lokum_pressed = first; break;
            default: break;
        }
    }
    return k;
}

void run(stsandbox::CombatSandbox& sb, std::int32_t steps, const char* letters = "") {
    for (std::int32_t i = 0; i < steps; ++i) sb.step(keys(letters, i == 0));
}

bool has(const stsandbox::CombatSandbox& sb, LokumEventKind k) {
    const LokumOut& o = sb.lokum_out();
    for (std::int32_t i = 0; i < o.event_count; ++i) {
        if (o.events[static_cast<std::size_t>(i)].kind == k) return true;
    }
    return false;
}

bool has_combat(const stsandbox::CombatSandbox& sb, CombatEventKind k) {
    const CombatOut& o = sb.last_out();
    for (std::int32_t i = 0; i < o.events.count; ++i) {
        if (o.events.items[static_cast<std::size_t>(i)].kind == k) return true;
    }
    return false;
}

// Steps (no keys) until Lokum's event k; the steps taken, -1 when not within limit.
std::int32_t until(stsandbox::CombatSandbox& sb, LokumEventKind k, std::int32_t limit, const char* letters = "") {
    for (std::int32_t i = 1; i <= limit; ++i) {
        sb.step(keys(letters, false));
        if (has(sb, k)) return i;
    }
    return -1;
}

FoeSpawn beetle(float x, float health = 0.0f) {
    FoeSpawn s;
    s.kind = FoeKind::Beetle;
    s.home = Vec2{x, 0.0f};
    s.patrol_lo = x;
    s.patrol_hi = x;
    s.health = health;
    s.id = "beetle";
    return s;
}

// Her in the air at (x, y), still (a test's start).
void lift(stsandbox::CombatSandbox& sb, float x, float y) {
    BodyMotion& b = sb.body_mut();
    b.pos = Vec2{x, y};
    b.vel = Vec2{};
    b.phase = BodyPhase::Airborne;
    b.arc = ArcKind::Fixed;
    b.support = -1;
    b.recovery_left = 0;
}

}  // namespace lokum_test

// ---- the design's numbers and the data ----

ST_TEST(lokum_9_defaults_are_the_design) {
    const LokumTuning t = lokum_defaults();
    ST_EXPECT_NEAR(t.follow_near, 2.0f, 1e-6);
    ST_EXPECT_NEAR(t.follow_far, 6.0f, 1e-6);
    ST_EXPECT_NEAR(t.walk_speed, 1.1f, 1e-6);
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
    ST_EXPECT_NEAR(t.step_up, 0.2f, 1e-6);
    ST_EXPECT_EQ(t.candle_hour_min, 18 * 60 + 30);   // REWORK 15.13: grandfather's evening unless the chapter says
    const PoleFlame c = lokum_candle(t);
    ST_EXPECT(c.lit && c.hour_min == 1110 && c.kindled == 0u);
    ST_EXPECT_EQ(lokum_candle(t, 317).hour_min, 317);   // the chapter's lokum_hour
    ST_EXPECT_EQ(lokum_candle(t, 5000).hour_min, 1110); // nonsense: the tuning's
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

ST_TEST(lokum_defaults_equal_the_file) {
    std::string text;
    ST_EXPECT(lokum_test::read_file(lokum_test::data_root() + "/combat.json", text));
    LokumTuning t;
    CombatReport report;
    ST_EXPECT(parse_lokum(text, t, report));
    ST_EXPECT(report.warnings.empty());   // the section holds every key
    ST_EXPECT_STR(lokum_tuning_diff(lokum_defaults(), t), "");
    LokumTuning d = lokum_defaults();
    d.candle_hour_min = 317;
    d.shell_box.y1 = 0.6f;
    const std::string diff = lokum_tuning_diff(lokum_defaults(), d);
    ST_EXPECT(diff.find("lokum.candle_hour") != std::string::npos);
    ST_EXPECT(diff.find("lokum.shell_box[3]") != std::string::npos);
}

ST_TEST(lokum_parse_refuses_bad_data_and_applies_nothing) {
    std::string text;
    ST_EXPECT(lokum_test::read_file(lokum_test::data_root() + "/combat.json", text));
    const std::vector<std::pair<std::string, std::string>> bad = {
        {"\"candle_hour\": \"18:30\"", "\"candle_hour\": \"18.30\""},
        {"\"candle_hour\": \"18:30\"", "\"candle_hour\": 1110"},
        {"\"shell_speed\": 12.5", "\"shell_speed\": -12.5"},
        {"\"withdraw_steps\": 24", "\"withdraw_steps\": 24.5"},
        {"\"follow_far\": 6.0", "\"follow_far\": 10.0"},   // past hurry_from
        {"\"golden_flash_steps\": 30", "\"golden_flash_steps\": 30,\n    \"wings\": 2"},
        {"\"shell_box\": [-0.4, 0.4, 0.0, 0.5]", "\"shell_box\": [0.4, -0.4, 0.0, 0.5]"},
    };
    for (const std::pair<std::string, std::string>& b : bad) {
        LokumTuning t = lokum_defaults();
        t.hurry_speed = 99.0f;   // a marker: nothing applied on a refusal
        CombatReport r;
        ST_EXPECT(!parse_lokum(lokum_test::with(text, b.first, b.second), t, r));
        ST_EXPECT(!r.errors.empty());
        ST_EXPECT_NEAR(t.hurry_speed, 99.0f, 1e-6);
    }
    // a changed value is read; a missing key warns and keeps its default
    LokumTuning t;
    CombatReport r;
    ST_EXPECT(parse_lokum(lokum_test::with(lokum_test::with(text, "\"candle_hour\": \"18:30\"", "\"candle_hour\": \"05:17\""),
                                           "    \"walk_stride\": 0.36,\n", ""),
                          t, r));
    ST_EXPECT_EQ(t.candle_hour_min, 317);
    ST_EXPECT_NEAR(t.walk_stride, 0.36f, 1e-6);
    ST_EXPECT(!r.warnings.empty());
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

// ---- 9: following ----

ST_TEST(lokum_9_follows_2_to_6_m_behind_at_a_tortoise_walk) {
    stsandbox::CombatSandbox sb;
    sb.set_arena(0.0f, 60.0f);
    sb.set_start(20.0f);
    sb.add_lokum(12.5f, true, -1);   // 7.5 m behind her: beyond 6 m, not yet 9 m
    sb.begin();
    lokum_test::run(sb, 1);
    ST_EXPECT(sb.lokum().mode == LokumMode::Follow);
    const float x0 = sb.lokum().feet.x;
    lokum_test::run(sb, 120);   // one second at his walk
    ST_EXPECT_NEAR(sb.lokum().feet.x - x0, 1.1f, 0.01f);
    lokum_test::run(sb, 600);
    ST_EXPECT(sb.lokum().mode == LokumMode::Wait);   // 2 m behind her he waits
    ST_EXPECT_NEAR(sb.body().pos.x - sb.lokum().feet.x, 2.0f, 0.01f);
    ST_EXPECT_EQ(sb.lokum().facing, 1);              // facing her
    // she runs on 3 m: within 6 m of him he keeps waiting; beyond it he walks again
    const float wait_x = sb.lokum().feet.x;
    lokum_test::run(sb, 40, "r");
    lokum_test::run(sb, 30);
    const float gap = sb.body().pos.x - sb.lokum().feet.x;
    ST_EXPECT(gap > 2.5f && gap < 6.0f);
    ST_EXPECT(sb.lokum().mode == LokumMode::Wait);
    ST_EXPECT_NEAR(sb.lokum().feet.x, wait_x, 1e-6);
    lokum_test::run(sb, 60, "r");
    ST_EXPECT(sb.lokum().mode == LokumMode::Follow);
    // he keeps to his side of her: she comes back past him and he turns, never walking round her
    for (std::int32_t i = 0; i < 2000 && sb.lokum().mode != LokumMode::Wait; ++i) lokum_test::run(sb, 1);
    ST_EXPECT(sb.lokum().mode == LokumMode::Wait);
    lokum_test::run(sb, 200, "l");
    lokum_test::run(sb, 600);
    ST_EXPECT(sb.lokum().feet.x > sb.body().pos.x);   // now he is on her right, about 2 m away (she slid on a little
    const float right = sb.lokum().feet.x - sb.body().pos.x;   // after he stopped at 2 m: within 6 m he waits)
    ST_EXPECT(right >= 2.0f - 1e-4f && right < 2.5f);
    ST_EXPECT_EQ(sb.lokum().facing, -1);
}

ST_TEST(lokum_9_hurries_when_far) {
    stsandbox::CombatSandbox sb;
    sb.set_arena(0.0f, 60.0f);
    sb.set_start(30.0f);
    sb.add_lokum(15.0f, true, -1);   // 15 m behind (in view: no catch-up)
    sb.begin();
    lokum_test::run(sb, 1);
    ST_EXPECT(sb.lokum().mode == LokumMode::Hurry);
    const float x0 = sb.lokum().feet.x;
    lokum_test::run(sb, 24);
    ST_EXPECT_NEAR(sb.lokum().feet.x - x0, 1.0f, 0.01f);   // 5 m/s
    std::int32_t steps = 0;
    while (sb.lokum().mode == LokumMode::Hurry && steps < 600) {
        lokum_test::run(sb, 1);
        ++steps;
    }
    ST_EXPECT(sb.lokum().mode == LokumMode::Follow);       // within 6 m he walks again
    ST_EXPECT(sb.body().pos.x - sb.lokum().feet.x <= 6.0f + 1e-4f);
    ST_EXPECT(sb.body().pos.x - sb.lokum().feet.x > 5.9f);
}

ST_TEST(lokum_9_out_of_view_far_behind_he_is_there_at_her_next_stop_never_seen_teleporting) {
    stsandbox::CombatSandbox sb;
    sb.set_arena(0.0f, 160.0f);
    sb.set_start(10.0f);
    sb.add_lokum(8.0f, true, -1);
    sb.begin();
    const float half = sb.view_half();
    const LokumTuning& t = sb.lokum_tuning();
    bool was_hidden = false;
    bool caught_up = false;
    std::int32_t jumps = 0;
    for (std::int32_t i = 0; i < 1700; ++i) {
        const Vec2 before = sb.lokum().feet;
        const bool visible_before = sb.lokum().mode != LokumMode::Hidden;
        sb.step(lokum_test::keys(i < 1300 ? "r" : "", false));
        const LokumState& s = sb.lokum();
        was_hidden = was_hidden || s.mode == LokumMode::Hidden;
        caught_up = caught_up || lokum_test::has(sb, LokumEventKind::CaughtUp);
        const float moved = std::fabs(s.feet.x - before.x);
        if (moved > t.hurry_speed * body_step_dt + 1e-4f) {
            // a placement: he was not drawn before it, and where he appears is out of the camera's view
            ++jumps;
            ST_EXPECT(!visible_before);
            const float x0 = sb.body().pos.x - half;
            const float x1 = sb.body().pos.x + half;
            ST_EXPECT(s.feet.x + t.body.x1 <= x0 + 1e-4f || s.feet.x + t.body.x0 >= x1 - 1e-4f);
        }
        if (s.mode == LokumMode::Hidden) {
            // hidden only out of view and far behind
            ST_EXPECT(std::fabs(sb.body().pos.x - s.feet.x) > t.catch_up_behind || !visible_before);
        }
    }
    ST_EXPECT(was_hidden);
    ST_EXPECT(caught_up);
    ST_EXPECT_EQ(jumps, 1);
    // he walked in: 2 m behind her, waiting
    ST_EXPECT(sb.lokum().mode == LokumMode::Follow || sb.lokum().mode == LokumMode::Wait);
    const float gap = sb.body().pos.x - sb.lokum().feet.x;
    ST_EXPECT(gap >= 2.0f - 1e-3f && gap <= 6.0f);
}

ST_TEST(lokum_9_catch_up_without_a_way_in_is_3_m_behind_her) {
    // a wall stands between the out-of-view spot and her: he is placed catch_up_offset (3 m) behind her instead
    stsandbox::CombatSandbox sb;
    sb.set_arena(0.0f, 100.0f);
    sb.set_start(60.0f);
    sb.add_block(50.0f, 50.5f, 0.0f, 4.0f);   // 10 m behind her
    sb.add_lokum(20.0f, true, -1);           // far, out of view: hidden at once
    sb.begin();
    lokum_test::run(sb, 1);
    ST_EXPECT(sb.lokum().mode == LokumMode::Hidden);
    ST_EXPECT(lokum_test::until(sb, LokumEventKind::CaughtUp, 60) > 0);   // she stands: her next stop
    ST_EXPECT_NEAR(sb.lokum().feet.x, 57.0f, 1e-4f);
    ST_EXPECT(sb.lokum().mode == LokumMode::Wait);
    // "behind her" is the side she turns her back on: facing the arena's left wall, he comes in from her right
    stsandbox::CombatSandbox edge;
    edge.set_arena(0.0f, 100.0f);
    edge.set_start(1.0f);
    edge.add_lokum(60.0f, true, -1);
    edge.begin();
    bool caught = false;
    for (std::int32_t i = 0; i < 160 && !caught; ++i) {
        edge.step(lokum_test::keys(i < 40 ? "l" : "", false));
        caught = lokum_test::has(edge, LokumEventKind::CaughtUp);
    }
    ST_EXPECT(caught);
    ST_EXPECT(edge.lokum().feet.x > edge.body().pos.x + 11.0f);   // out of view on her right ...
    ST_EXPECT(edge.lokum().mode == LokumMode::Hurry);             // ... and he hurries in
}

// ---- 9: the springboard ----

ST_TEST(lokum_9_springboard_needs_2_m_s_and_bounces_2_6_m) {
    // a full jump straight up from his spot: she comes down onto his shell faster than 2 m/s and bounces 2.6 m
    stsandbox::CombatSandbox sb;
    sb.set_start(10.0f);
    sb.add_lokum(10.0f, true, -1);
    sb.begin();
    lokum_test::run(sb, 60, "J");
    std::int32_t k = -1;
    for (std::int32_t i = 1; i <= 120 && k < 0; ++i) {
        sb.step(lokum_test::keys("", false));
        if (lokum_test::has(sb, LokumEventKind::Springboard)) k = i;
    }
    ST_EXPECT(k > 0);
    ST_EXPECT(lokum_test::has_combat(sb, CombatEventKind::Bounced));
    ST_EXPECT(sb.last_out().requests.launch);
    ST_EXPECT_NEAR(sb.last_out().requests.launch_apex, 2.6f, 1e-6);
    ST_EXPECT_EQ(sb.body().air_jumps_left, 1);   // her double jump is back
    const float from = sb.body().pos.y;
    float top = from;
    for (std::int32_t i = 0; i < 60; ++i) {
        sb.step(lokum_test::keys("", false));
        top = std::fmax(top, sb.body().pos.y);
    }
    ST_EXPECT_NEAR(top - from, 2.6f, 0.03f);
    // crossing his top slower than 2 m/s: no bounce; faster: the springboard (the integration, 2026-12-01: phase 1's
    // fall - 107 m/s^2 - makes even a tap hop cross his top at 8 m/s, so her crossing is set by hand on his own step)
    for (std::int32_t pass = 0; pass < 2; ++pass) {
        const float vy = pass == 0 ? -1.5f : -2.5f;
        stsandbox::CombatSandbox hop;
        hop.set_start(10.0f);
        hop.add_lokum(10.0f, true, -1);
        hop.begin();
        lokum_test::run(hop, 2);
        LokumState lokum = hop.lokum();
        LokumWorld world = hop.lokum_world();
        const float shell_top = lokum_shell_top(lokum, hop.lokum_tuning()).hi.y;
        BodyMotion her = hop.body();
        her.phase = BodyPhase::Airborne;
        her.support = -1;
        bool bounced = false;
        for (std::int32_t i = 0; i < 2; ++i) {
            her.pos.y = i == 0 ? shell_top + 0.1f : shell_top - 0.01f;   // above his top, then through it
            her.vel.y = vy;
            LokumStepIn in;
            in.body = &her;
            in.body_tuning = &hop.tuning();
            in.terrain = terrain_of(hop.collision(), hop.tuning());
            LokumOut out;
            step_lokum(lokum, world, hop.lokum_tuning(), hop.shell(), in, out);
            bounced = bounced || out.springboard;
        }
        ST_EXPECT(bounced == (pass == 1));
    }
    // landing beside him is no springboard
    stsandbox::CombatSandbox side;
    side.set_start(12.0f);
    side.add_lokum(10.0f, true, -1);
    side.begin();
    lokum_test::run(side, 60, "J");
    bool side_bounce = false;
    for (std::int32_t i = 0; i < 100; ++i) {
        side.step(lokum_test::keys("", false));
        side_bounce = side_bounce || lokum_test::has(side, LokumEventKind::Springboard);
    }
    ST_EXPECT(!side_bounce);
}

ST_TEST(lokum_9_a_pogo_on_his_shell_bounces_as_the_springboard) {
    stsandbox::CombatSandbox sb;
    sb.set_start(14.0f);
    sb.add_lokum(10.0f, true, -1);
    sb.begin();
    lokum_test::run(sb, 1);
    lokum_test::lift(sb, 10.0f, 1.6f);
    sb.body_mut().air_jumps_left = 0;
    sb.step(lokum_test::keys("DX", true));
    bool bounced = false;
    for (std::int32_t i = 0; i < 40 && !bounced; ++i) {
        sb.step(lokum_test::keys("", false));
        bounced = lokum_test::has_combat(sb, CombatEventKind::Bounced);
    }
    ST_EXPECT(bounced);
    ST_EXPECT_NEAR(sb.last_out().requests.launch_apex, 2.6f, 1e-6);   // his shell: the springboard's 2.6 m, not 1.25
    ST_EXPECT_EQ(sb.body().air_jumps_left, 1);
}

// ---- 9: Q, the sent shell ----

ST_TEST(lokum_9_shell_withdraws_and_slides_12_5_m_s_up_to_12_m_or_a_wall) {
    stsandbox::CombatSandbox sb;
    sb.set_arena(0.0f, 60.0f);
    sb.set_start(8.0f);
    sb.add_lokum(6.0f, true, -1);
    sb.begin();
    sb.step(lokum_test::keys("Q", true));
    ST_EXPECT(sb.lokum().mode == LokumMode::Withdraw);
    ST_EXPECT(lokum_test::has(sb, LokumEventKind::Withdrew));
    ST_EXPECT_EQ(sb.lokum().shell_dir, 1);          // her facing
    ST_EXPECT_EQ(sb.lokum().cooldown_left, 336);    // 2.8 s at the shell's level 1
    ST_EXPECT_EQ(lokum_test::until(sb, LokumEventKind::Sent, 40), 24);   // he withdraws 0.2 s
    ST_EXPECT(sb.lokum().mode == LokumMode::Slide);
    ST_EXPECT_NEAR(sb.lokum().shell_travel, 12.5f / 120.0f, 1e-5);
    std::int32_t steps = 1;
    while (sb.lokum().mode == LokumMode::Slide && steps < 400) {
        lokum_test::run(sb, 1);
        ++steps;
    }
    ST_EXPECT(sb.lokum().mode == LokumMode::Stopped);
    ST_EXPECT_NEAR(sb.lokum().shell_travel, 12.0f, 1e-3);
    ST_EXPECT_NEAR(sb.lokum().feet.x, 18.0f, 1e-3);
    ST_EXPECT_EQ(steps, 116);   // 12 m at 12.5 m/s: 115.2 steps
    ST_EXPECT(lokum_test::until(sb, LokumEventKind::Returned, 40) == 24);   // he comes out, then follows
    // Q again inside the cooldown does nothing; Q beyond 12 m does nothing
    sb.step(lokum_test::keys("Q", true));
    ST_EXPECT(sb.lokum().mode != LokumMode::Withdraw);
    stsandbox::CombatSandbox far;
    far.set_arena(0.0f, 60.0f);
    far.set_start(30.0f);
    far.add_lokum(17.0f, true, -1);   // 13 m
    far.begin();
    far.step(lokum_test::keys("Q", true));
    ST_EXPECT(far.lokum().mode != LokumMode::Withdraw);
    // a wall stops it (its leading edge at the wall)
    stsandbox::CombatSandbox wall;
    wall.set_arena(0.0f, 60.0f);
    wall.set_start(8.0f);
    wall.add_block(12.0f, 12.5f, 0.0f, 3.0f);
    wall.add_lokum(6.0f, true, -1);
    wall.begin();
    wall.step(lokum_test::keys("Q", true));
    ST_EXPECT(lokum_test::until(wall, LokumEventKind::ShellStopped, 200) > 0);
    ST_EXPECT_NEAR(wall.lokum().feet.x + 0.4f, 12.0f, 1e-3);
    ST_EXPECT(wall.lokum().shell_blocked);
    // facing left she sends it left
    stsandbox::CombatSandbox left;
    left.set_arena(0.0f, 60.0f);
    left.set_start(30.0f);
    left.add_lokum(28.0f, true, -1);
    left.begin();
    lokum_test::run(left, 3, "l");
    left.step(lokum_test::keys("Q", true));
    ST_EXPECT_EQ(left.lokum().shell_dir, -1);
}

ST_TEST(lokum_9_shell_cooldown_and_hits_are_the_shells_level) {
    const GearTuning gt = gear_defaults();
    for (std::int32_t level = 1; level <= 4; ++level) {
        stsandbox::CombatSandbox sb;
        sb.set_arena(0.0f, 60.0f);
        sb.set_start(8.0f);
        sb.set_gear_levels(1, 1, level);
        sb.add_lokum(6.0f, true, -1);
        sb.add_foe(lokum_test::beetle(13.0f, 20.0f));
        sb.begin();
        sb.step(lokum_test::keys("Q", true));
        ST_EXPECT_EQ(sb.lokum().cooldown_left, gt.shell[static_cast<std::size_t>(level - 1)].cooldown_steps);
        bool hit = false;
        for (std::int32_t i = 0; i < 120 && !hit; ++i) {
            sb.step(lokum_test::keys("", false));
            hit = lokum_test::has_combat(sb, CombatEventKind::FoeFlipped);
        }
        ST_EXPECT(hit);
        ST_EXPECT(sb.world().foes[0].mode == FoeMode::Flipped);   // the shell flips beetles (armour off)
        ST_EXPECT_NEAR(sb.world().foes[0].health, 20.0f - (1.0f + static_cast<float>(level)), 1e-5);   // 2 / 3 / 4 / 5
        ST_EXPECT_NEAR(sb.her().energy, 10.0f, 1e-5);   // +10 energy a hit
        ST_EXPECT_EQ(sb.last_out().shell_hits, 1);
        // each foe once a slide
        lokum_test::run(sb, 30);
        ST_EXPECT_NEAR(sb.world().foes[0].health, 20.0f - (1.0f + static_cast<float>(level)), 1e-5);
    }
}

ST_TEST(lokum_9_shell_presses_buttons_and_stops_on_a_plate_holding_its_door_until_q) {
    stsandbox::CombatSandbox sb;
    sb.set_arena(0.0f, 40.0f);
    sb.set_start(8.0f);
    sb.add_lokum(6.0f, true, -1);
    sb.add_plate("p1", 15.0f, 16.0f);
    sb.add_door("p1", 20.0f, 3.0f);
    sb.add_button("b1", 11.0f, 11.5f);
    sb.begin();
    ST_EXPECT_EQ(sb.door_open(0), 0);
    sb.step(lokum_test::keys("Q", true));
    ST_EXPECT(lokum_test::until(sb, LokumEventKind::ButtonPressed, 120) > 0);
    ST_EXPECT(sb.lokum_world().buttons[0].pressed);
    ST_EXPECT(lokum_test::until(sb, LokumEventKind::PlateHeld, 120) > 0);
    ST_EXPECT(sb.lokum_out().plates_changed);
    ST_EXPECT(sb.lokum().mode == LokumMode::OnPlate);
    ST_EXPECT_NEAR(sb.lokum().feet.x, 15.5f, 1e-4);   // on its middle
    ST_EXPECT(lokum_holding_plate(sb.lokum(), sb.lokum_world(), "p1"));
    ST_EXPECT_EQ(sb.door_open(0), 1);
    // he stays however far she goes; she walks through the open door
    lokum_test::run(sb, 400, "r");
    ST_EXPECT(sb.body().pos.x > 21.0f);
    ST_EXPECT(sb.lokum().mode == LokumMode::OnPlate);
    // Q calls him back from anywhere: the door shuts
    sb.step(lokum_test::keys("Q", true));
    ST_EXPECT(lokum_test::has(sb, LokumEventKind::PlateLeft));
    ST_EXPECT(!sb.lokum_world().plates[0].held);
    ST_EXPECT_EQ(sb.door_open(0), 0);
    ST_EXPECT(sb.lokum().mode != LokumMode::OnPlate);
    // a bridge is there only while he holds its plate
    stsandbox::CombatSandbox br;
    br.set_arena(0.0f, 40.0f);
    br.set_start(8.0f);
    br.add_lokum(6.0f, true, -1);
    br.add_plate("p2", 12.0f, 13.0f);
    br.add_bridge("p2", 20.0f, 24.0f, 2.0f);
    br.begin();
    ST_EXPECT_EQ(br.door_open(0), 0);
    br.step(lokum_test::keys("Q", true));
    ST_EXPECT(lokum_test::until(br, LokumEventKind::PlateHeld, 120) > 0);
    ST_EXPECT_EQ(br.door_open(0), 1);
}

ST_TEST(lokum_15_13_ground_lamp_takes_his_candle_hour_and_saves_her_checkpoint) {
    stsandbox::CombatSandbox sb;
    sb.set_arena(0.0f, 40.0f);
    sb.set_start(8.0f);
    sb.add_lokum(6.0f, true, -1);                         // his candle: 18:30
    const std::int32_t a = sb.add_ground_lamp(12.0f, false, -1);
    const std::int32_t b = sb.add_ground_lamp(13.0f, false, -1, 300, 420);   // takes only 05:00 - 07:00
    const std::int32_t c = sb.add_ground_lamp(14.0f, true, 317);              // lit: keeps its hour
    const std::int32_t post = sb.add_lamp(15.0f, false, -1);                  // a lamp post's port at 2.2 m: not his
    sb.begin();
    sb.step(lokum_test::keys("Q", true));
    bool kindle_seen = false;
    for (std::int32_t i = 0; i < 160; ++i) {
        sb.step(lokum_test::keys("", false));
        if (lokum_test::has(sb, LokumEventKind::LampLit)) {
            kindle_seen = true;
            ST_EXPECT_EQ(sb.lokum_out().lamp_lit, a);
            ST_EXPECT(lokum_test::has_combat(sb, CombatEventKind::Checkpoint));   // the fight saved it (7, 15.15)
            ST_EXPECT(lokum_test::has_combat(sb, CombatEventKind::LampHealed) || sb.her().flames == sb.her().max_flames);
        }
    }
    ST_EXPECT(kindle_seen);
    const std::vector<StrikeLamp>& lamps = sb.strike_world().lamps;
    ST_EXPECT(lamps[static_cast<std::size_t>(a)].lit && lamps[static_cast<std::size_t>(a)].hour_min == 1110);
    ST_EXPECT(!lamps[static_cast<std::size_t>(b)].lit);                                     // refused the hour
    ST_EXPECT(lamps[static_cast<std::size_t>(c)].lit && lamps[static_cast<std::size_t>(c)].hour_min == 317);
    ST_EXPECT(!lamps[static_cast<std::size_t>(post)].lit);
    ST_EXPECT_EQ(sb.her().checkpoint_lamp, a);
    ST_EXPECT(sb.lokum().candle.lit && sb.lokum().candle.hour_min == 1110);   // his candle never changes
    // the chapter's hour when it gives one; an unlit candle lights nothing
    stsandbox::CombatSandbox own;
    own.set_start(8.0f);
    own.add_lokum(6.0f, true, 317);
    own.add_ground_lamp(12.0f, false, -1);
    own.begin();
    own.step(lokum_test::keys("Q", true));
    lokum_test::run(own, 120);
    ST_EXPECT_EQ(own.strike_world().lamps[0].hour_min, 317);
    stsandbox::CombatSandbox dark;
    dark.set_start(8.0f);
    dark.add_lokum(6.0f, false, -1);
    dark.add_ground_lamp(12.0f, false, -1);
    dark.begin();
    dark.step(lokum_test::keys("Q", true));
    lokum_test::run(dark, 120);
    ST_EXPECT(!dark.strike_world().lamps[0].lit);
}

// ---- 9: gathering ----

ST_TEST(lokum_9_gathers_sparks_within_6_m_only_without_a_foe_near_him) {
    // he waits 4 m from her; a settled spark lies 4.5 m beyond him (out of her 1.2 m): he draws it
    auto scene = [](bool magnet, float spark_x) {
        stsandbox::CombatSandbox sb;
        sb.set_arena(0.0f, 60.0f);
        sb.set_start(16.0f);
        sb.add_lokum(20.0f, true, -1);
        if (magnet) sb.wear_charm("spark_magnet");
        sb.begin();
        Spark s;
        s.live = true;
        s.pos = Vec2{spark_x, 0.05f};
        s.value = 3;
        s.age = 100;
        s.settled = true;
        sb.world_mut().sparks[0] = s;
        lokum_test::run(sb, 240);
        ST_EXPECT(sb.lokum().mode == LokumMode::Wait);
        return sb.lokum_sparks();
    };
    ST_EXPECT_EQ(scene(false, 24.5f), 3);    // 4.5 m from him
    ST_EXPECT_EQ(scene(false, 27.0f), 0);    // 7 m: beyond his 6 m
    ST_EXPECT_EQ(scene(true, 27.0f), 3);     // the magnet: 14 m
    ST_EXPECT_EQ(scene(true, 35.0f), 0);     // 15 m
    // no gathering while a foe is within 3 m of him (the rule itself, on his step)
    const LokumTuning t = lokum_defaults();
    BodyTuning bt = derive_body_tuning(feel_defaults().body);
    BodyMotion her;
    her.pos = Vec2{14.0f, 0.0f};
    her.phase = BodyPhase::Grounded;
    CombatWorld w;
    w.foe_count = 1;
    w.foes[0].used = true;
    w.foes[0].mode = FoeMode::Idle;
    w.foes[0].pos = Vec2{12.5f, 0.0f};   // 2.5 m from him
    LokumState s;
    init_lokum(s, Vec2{10.0f, 0.0f}, lokum_candle(t));
    LokumWorld lw;
    LokumStepIn in;
    in.body = &her;
    in.body_tuning = &bt;
    in.combat = &w;
    LokumOut out;
    ShellStats shell;
    step_lokum(s, lw, t, shell, in, out);
    ST_EXPECT(!out.gather);
    ST_EXPECT(!lokum_allies(s, t, shell, out).gather);
    w.foes[0].pos = Vec2{13.3f, 0.0f};   // 3.3 m
    step_lokum(s, lw, t, shell, in, out);
    ST_EXPECT(out.gather);
    w.foes[0].pos = Vec2{12.0f, 0.0f};
    w.foes[0].mode = FoeMode::Dead;      // a dead foe is no foe
    step_lokum(s, lw, t, shell, in, out);
    ST_EXPECT(out.gather);
    CombatAllies a = lokum_allies(s, t, shell, out);
    ST_EXPECT(a.present && a.gather);
    ST_EXPECT_NEAR(a.gather_radius, 6.0f, 1e-6);
    shell.gather_radius = 14.0f;
    a = lokum_allies(s, t, shell, out);
    ST_EXPECT_NEAR(a.gather_radius, 14.0f, 1e-6);
    // in his shell he gathers nothing
    s.mode = LokumMode::Slide;
    s.mode_steps = 0;
    s.shell_dir = 1;
    step_lokum(s, lw, t, shell, in, out);
    ST_EXPECT(!out.gather);
}

// ---- 9: the golden shell ----

ST_TEST(lokum_9_golden_shell_stops_the_blow_that_would_put_her_light_out_then_its_cooldown_by_level) {
    const GearTuning gt = gear_defaults();
    for (std::int32_t level = 1; level <= 4; level += 3) {
        stsandbox::CombatSandbox sb;
        sb.set_arena(0.0f, 40.0f);
        sb.set_start(4.0f);
        sb.set_gear_levels(1, 1, level);
        sb.add_lokum(2.0f, true, -1);
        HazardSpawn h;
        h.id = "spikes";
        h.box = make_box(8.0f, 0.0f, 30.0f, 0.3f);
        sb.add_hazard(h);
        sb.begin();
        sb.her_mut().flames = 1;
        bool golden = false;
        for (std::int32_t i = 0; i < 200 && !golden; ++i) {
            sb.step(lokum_test::keys("r", false));
            golden = lokum_test::has_combat(sb, CombatEventKind::GoldenShell);
        }
        ST_EXPECT(golden);
        ST_EXPECT_EQ(sb.her().flames, 1);                          // the blow was stopped
        ST_EXPECT(sb.her().act != HerAct::LightOut);
        const std::int32_t shield = gt.shell[static_cast<std::size_t>(level - 1)].shield_steps;   // 25 / 16 s
        ST_EXPECT_EQ(sb.lokum().golden_left, shield);
        ST_EXPECT(lokum_test::until(sb, LokumEventKind::GoldenUsed, 20) > 0);   // told after the gold flash's freeze
        // the next blow within the cooldown is not stopped: her light goes out
        bool out = false;
        for (std::int32_t i = 0; i < 400 && !out; ++i) {
            sb.step(lokum_test::keys("r", false));
            out = lokum_test::has_combat(sb, CombatEventKind::LightOut);
        }
        ST_EXPECT(out);
        // it is ready again after its cooldown
        const std::int32_t left = sb.lokum().golden_left;
        ST_EXPECT(left > 0);
        const std::int32_t ready = lokum_test::until(sb, LokumEventKind::GoldenReady, left + 60);
        ST_EXPECT(ready >= left && ready <= left + 60);   // world steps (a hit-stop step does not count)
        ST_EXPECT(sb.lokum().golden_left == 0);
    }
}

ST_TEST(lokum_15_13_never_a_living_target) {
    // the loop never makes him a living thing: her strike through him is a plain swing (no check-swing, no hit on him)
    stsandbox::CombatSandbox sb;
    sb.set_start(10.0f);
    sb.add_lokum(11.0f, true, -1);
    sb.begin();
    ST_EXPECT(sb.strike_world().living.empty());
    sb.step(lokum_test::keys("X", true));
    bool hit_him = false;
    for (std::int32_t i = 0; i < 30; ++i) {
        sb.step(lokum_test::keys("", false));
        const CombatOut& o = sb.last_out();
        for (std::int32_t e = 0; e < o.events.count; ++e) {
            const CombatEvent& ev = o.events.items[static_cast<std::size_t>(e)];
            hit_him = hit_him || ((ev.kind == CombatEventKind::Hit || ev.kind == CombatEventKind::Parried) &&
                                  (ev.target == TargetKind::Lokum || ev.target == TargetKind::Shell));
        }
    }
    ST_EXPECT(!hit_him);
    ST_EXPECT(sb.lokum().mode == LokumMode::Wait);
}

ST_TEST(lokum_view_says_what_to_draw) {
    LokumTuning t = lokum_defaults();
    LokumState s;
    init_lokum(s, Vec2{1.0f, 0.0f}, lokum_candle(t));
    LokumView v;
    lokum_view(s, t, v);
    ST_EXPECT(v.visible && v.candle_lit && v.candle_hour == 1110 && v.golden_ready && !v.trail);
    s.mode = LokumMode::Withdraw;
    s.mode_steps = 12;
    lokum_view(s, t, v);
    ST_EXPECT_NEAR(v.withdraw, 0.5f, 1e-6);
    s.mode = LokumMode::Slide;
    lokum_view(s, t, v);
    ST_EXPECT(v.trail && v.withdraw == 1.0f);
    s.mode = LokumMode::Hidden;
    lokum_view(s, t, v);
    ST_EXPECT(!v.visible);
    s.golden_left = 10;
    s.golden_flash = 15;
    s.mode = LokumMode::Wait;
    lokum_view(s, t, v);
    ST_EXPECT(!v.golden_ready);
    ST_EXPECT_NEAR(v.golden, 0.5f, 1e-6);
}

// ---- the sandbox: Lokum's scripts ----

ST_TEST(lokum_scripts_pass_and_repeat) {
    for (const char* name : {"lokum_shell.txt", "lokum_springboard.txt", "lokum_plate.txt", "lokum_follow.txt", "lokum_lamp.txt",
                             "lokum_golden.txt", "lokum_gather.txt"}) {
        std::string script;
        ST_EXPECT(lokum_test::read_file(lokum_test::script_path(name), script));
        stsandbox::SandboxOptions opt;
        stsandbox::SandboxResult a;
        stsandbox::SandboxResult b;
        ST_EXPECT(stsandbox::run_sandbox_script(script, opt, a));
        if (!a.ok) std::fprintf(stderr, "    %s: %s\n", name, a.error.c_str());
        ST_EXPECT(stsandbox::run_sandbox_script(script, opt, b));
        ST_EXPECT_EQ(a.digest, b.digest);
        ST_EXPECT_STR(a.text, b.text);
        opt.data_dir = lokum_test::data_root();
        stsandbox::SandboxResult c;
        ST_EXPECT(stsandbox::run_sandbox_script(script, opt, c));
        ST_EXPECT_EQ(c.digest, a.digest);
    }
}
