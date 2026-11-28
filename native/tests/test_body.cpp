// test_body.cpp - st_body (ACTION.md 2.3 and rule A1): every number of the feel lab brief's phase A
// "Native tests" paragraph as a named test (rule numbers in the names), plus edge cases.
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "st_body.h"
#include "st_feel.h"
#include "st_math.h"
#include "st_rng.h"
#include "st_str.h"
#include "st_test.h"

using namespace st;

namespace body_test {

CollisionSegment seg(float ax, float ay, float bx, float by, bool safe = true) {
    CollisionSegment s;
    s.a = Vec2{ax, ay};
    s.b = Vec2{bx, by};
    s.safe = safe;
    return s;
}

CollisionSegment one_way(float ax, float ay, float bx, float by) {
    CollisionSegment s = seg(ax, ay, bx, by, true);
    s.kind = SegmentKind::OneWay;
    return s;
}

Collision flat() {
    Collision c;
    c.segments.push_back(seg(-200.0f, 0.0f, 400.0f, 0.0f));
    return c;
}

// A ledge of height h ending at x = 0 (ground from -200 to 0 at h), the floor at 0 beyond.
Collision ledge(float h) {
    Collision c;
    c.segments.push_back(seg(-200.0f, h, 0.0f, h));
    c.segments.push_back(seg(0.0f, 0.0f, 0.0f, h));
    c.segments.push_back(seg(0.0f, 0.0f, 400.0f, 0.0f));
    return c;
}

struct Rig {
    BodyTuning t;
    Collision c;
    BodyMotion s;
    BodyEvents ev;
    explicit Rig(const Collision& col) : t(derive_body_tuning(FeelBody{})), c(col) {}
    void place(float x, float y) { place_body(s, Vec2{x, y}, t, c); }
    void step(const BodyInput& in) { step_body(s, in, t, c, ev); }
    bool had(BodyEventKind k) const {
        for (std::int32_t i = 0; i < ev.count; ++i) {
            if (ev.items[static_cast<std::size_t>(i)].kind == k) return true;
        }
        return false;
    }
    const BodyEvent* find(BodyEventKind k) const {
        for (std::int32_t i = 0; i < ev.count; ++i) {
            if (ev.items[static_cast<std::size_t>(i)].kind == k) return &ev.items[static_cast<std::size_t>(i)];
        }
        return nullptr;
    }
    // run right at full stick until at run speed and some more
    void run_up(std::int32_t steps) {
        BodyInput in;
        in.move = 1.0f;
        for (std::int32_t i = 0; i < steps; ++i) step(in);
    }
};

BodyInput moving(float m) {
    BodyInput in;
    in.move = m;
    return in;
}

// Steps until a Landed event (at most `limit` steps); returns the steps taken, -1 when none.
std::int32_t until_landed(Rig& r, const BodyInput& in, std::int32_t limit) {
    for (std::int32_t k = 1; k <= limit; ++k) {
        r.step(in);
        if (r.had(BodyEventKind::Landed)) return k;
    }
    return -1;
}

}  // namespace body_test

using body_test::Rig;

// ---- 2.3 ground movement ----

ST_TEST(body_2_3_run_accel_11_steps) {
    Rig r(body_test::flat());
    r.place(0.0f, 0.0f);
    std::int32_t n = 0;
    while (r.s.vel.x < r.t.p.run_speed && n < 100) {
        r.step(body_test::moving(1.0f));
        ++n;
    }
    // pass J: 0 -> 4.8 m/s in 0.09 s = 10.8 steps, so on step 11 (11 +- 1)
    ST_EXPECT(n >= 10 && n <= 12);
    ST_EXPECT_NEAR(r.s.vel.x, 4.8f, 1e-5);
}

ST_TEST(body_2_3_stop_9_steps_skid_0_10) {
    Rig r(body_test::flat());
    r.place(0.0f, 0.0f);
    r.run_up(60);
    ST_EXPECT_NEAR(r.s.vel.x, 4.8f, 1e-5);  // pass J run speed
    const float x0 = r.s.pos.x;
    std::int32_t n = 0;
    while (r.s.vel.x > 0.0f && n < 100) {
        r.step(BodyInput{});
        ++n;
    }
    ST_EXPECT(n >= 8 && n <= 10);                  // pass J: stop in 9 +- 1
    ST_EXPECT_NEAR(r.s.pos.x - x0, 0.10f, 0.02);   // a 0.10 +- 0.02 m skid
    ST_EXPECT(r.s.vel.x == 0.0f);
}

ST_TEST(body_2_2_walk_below_0_6_and_walk_key) {
    Rig r(body_test::flat());
    r.place(0.0f, 0.0f);
    for (std::int32_t i = 0; i < 60; ++i) r.step(body_test::moving(0.5f));
    ST_EXPECT_NEAR(r.s.vel.x, 1.5f, 1e-5);  // pass J walk 1.5, run 4.8
    BodyInput in = body_test::moving(1.0f);
    in.walk = true;
    for (std::int32_t i = 0; i < 60; ++i) r.step(in);
    ST_EXPECT_NEAR(r.s.vel.x, 1.5f, 1e-5);
    for (std::int32_t i = 0; i < 60; ++i) r.step(body_test::moving(1.0f));
    ST_EXPECT_NEAR(r.s.vel.x, 4.8f, 1e-5);
}

ST_TEST(body_2_3_turn_bonus_and_skid_pose) {
    Rig r(body_test::flat());
    r.place(0.0f, 0.0f);
    r.run_up(60);
    r.step(body_test::moving(-1.0f));
    ST_EXPECT(r.had(BodyEventKind::TurnSkid));
    ST_EXPECT(r.s.turn_skid_left == 10);  // pass J: 10 steps (from run speed, above 2.5 m/s)
    const float dv = 4.8f - r.s.vel.x;
    ST_EXPECT_NEAR(dv, r.t.run_accel * 1.75f / 120.0f, 1e-4);  // +75 % while input opposes velocity
    ST_EXPECT(r.s.facing == -1);
}

ST_TEST(body_A7_6_run_cap_bonus_table) {
    const FeelBody p;
    ST_EXPECT_NEAR(run_cap_bonus_for_links(p, 0), 0.0f, 1e-6);
    ST_EXPECT_NEAR(run_cap_bonus_for_links(p, 4), 0.6f, 1e-5);
    ST_EXPECT_NEAR(run_cap_bonus_for_links(p, 8), 0.9f, 1e-5);
    ST_EXPECT_NEAR(run_cap_bonus_for_links(p, 20), 0.9f, 1e-5);
    Rig r(body_test::flat());
    r.place(0.0f, 0.0f);
    r.s.run_cap_bonus = run_cap_bonus_for_links(p, 8);
    r.run_up(80);
    ST_EXPECT_NEAR(r.s.vel.x, 5.7f, 1e-4);  // pass J: run 4.8 + the full bonus 0.9
}

// ---- 2.3 / A1.4 / A1.5 the jump ----

namespace body_test {

struct JumpResult {
    float apex = 0.0f;
    std::int32_t apex_step = 0;  // 1-based: the press step is step 1
    float length = 0.0f;
    std::int32_t landed_step = -1;
    float landing_speed = 0.0f;
};

// From a run (or standing), press jump on step 1. held(k) says whether jump is held on step k;
// extra(k, in) may add inputs.
template <typename HeldFn, typename ExtraFn>
JumpResult do_jump(Rig& r, float move, HeldFn held, ExtraFn extra) {
    JumpResult j;
    const float x0 = r.s.pos.x;
    const float y0 = r.s.pos.y;
    for (std::int32_t k = 1; k <= 400; ++k) {
        BodyInput in = moving(move);
        in.jump_pressed = k == 1;
        in.jump_held = held(k);
        extra(k, in);
        r.step(in);
        if (r.s.pos.y - y0 > j.apex) {
            j.apex = r.s.pos.y - y0;
            j.apex_step = k;
        }
        const BodyEvent* e = r.find(BodyEventKind::Landed);
        if (e != nullptr && k > 1) {
            j.landed_step = k;
            j.length = r.s.pos.x - x0;
            j.landing_speed = e->speed;
            break;
        }
    }
    return j;
}

void no_extra(std::int32_t, BodyInput&) {}

}  // namespace body_test

ST_TEST(body_2_3_running_jump_apex_1_10_step_33_length_2_4) {
    Rig r(body_test::flat());
    r.place(0.0f, 0.0f);
    r.run_up(60);
    const body_test::JumpResult j = body_test::do_jump(r, 1.0f, [](std::int32_t) { return true; }, body_test::no_extra);
    // pass J: apex 1.10 m on step 33; length = 4.8 m/s x (33 rise + 27 fall steps) / 120 = 2.40 m (the
    // ruling's "about 2.5 m": 4 % short, inside its 10 %); landing at about 10.7 m/s
    ST_EXPECT_NEAR(j.apex, 1.10f, 0.01);
    ST_EXPECT(j.apex_step >= 32 && j.apex_step <= 34);
    ST_EXPECT_NEAR(j.length, 2.4f, 0.1);
    ST_EXPECT(j.landing_speed < r.t.p.hard_landing_speed);  // every jump lands light
}

ST_TEST(body_2_3_takeoff_within_1_step) {
    Rig r(body_test::flat());
    r.place(0.0f, 0.0f);
    BodyInput in;
    in.jump_pressed = true;
    in.jump_held = true;
    r.step(in);
    ST_EXPECT(r.s.phase == BodyPhase::Airborne);
    ST_EXPECT(r.s.pos.y > 0.0f);
    const BodyEvent* e = r.find(BodyEventKind::TookOff);
    ST_EXPECT(e != nullptr && e->detail == static_cast<std::uint8_t>(TakeoffKind::Jump));
}

ST_TEST(body_2_3_standing_jump_apex_0_90) {
    Rig r(body_test::flat());
    r.place(0.0f, 0.0f);
    const body_test::JumpResult j = body_test::do_jump(r, 0.0f, [](std::int32_t) { return true; }, body_test::no_extra);
    ST_EXPECT_NEAR(j.apex, 0.90f, 0.01);  // pass J
    ST_EXPECT_NEAR(j.length, 0.0f, 1e-6);
}

ST_TEST(body_2_3_standstill_assist_3_3) {
    // a standing jump with the stick held leaves at 3.3 m/s (pass J: the old 2.5 / 3.6 of run speed x 4.8)
    // but keeps a standing jump's height
    Rig r(body_test::flat());
    r.place(0.0f, 0.0f);
    const body_test::JumpResult j = body_test::do_jump(r, 1.0f, [](std::int32_t) { return true; }, body_test::no_extra);
    ST_EXPECT_NEAR(j.apex, 0.90f, 0.01);
    ST_EXPECT(j.length > 3.3f * 0.45f);  // at least 3.3 m/s over the 0.45 s of a standing jump's air
    Rig r2(body_test::flat());
    r2.place(0.0f, 0.0f);
    BodyInput in = body_test::moving(1.0f);
    in.jump_pressed = true;
    in.jump_held = true;
    r2.step(in);
    ST_EXPECT_NEAR(r2.s.vel.x, 3.3f, 1e-5);
}

ST_TEST(body_A1_4_min_jump_0_40_released_at_step_4) {
    // pass J: release_min_steps 4 (the old 6 of 47 rise steps scaled to 33: 6 x 33 / 47 = 4.2), min 0.40 m
    Rig r(body_test::flat());
    r.place(0.0f, 0.0f);
    // held for the first 4 steps of rise, released from then on
    const body_test::JumpResult j = body_test::do_jump(r, 0.0f, [](std::int32_t k) { return k <= 4; }, body_test::no_extra);
    ST_EXPECT_NEAR(j.apex, 0.40f, 0.02);
    // released at once: the cut still waits for 4 steps of rise -> the same minimum
    Rig r2(body_test::flat());
    r2.place(0.0f, 0.0f);
    const body_test::JumpResult j2 = body_test::do_jump(r2, 0.0f, [](std::int32_t k) { return k <= 1; }, body_test::no_extra);
    ST_EXPECT_NEAR(j2.apex, j.apex, 1e-6);
}

ST_TEST(body_A1_4_running_tap_min_jump_0_40) {
    // The director's decision 1 (2026-11-27): the minimum jump is an outcome for every jump, not only
    // a standing one: a RUNNING jump released at release_min_steps also peaks at the minimum +- 0.02
    // (pass J: 0.40 m, released at step 4), and so does one released at once.
    for (std::int32_t release = 1; release <= 4; release += 3) {
        Rig r(body_test::flat());
        r.place(0.0f, 0.0f);
        r.run_up(60);
        ST_EXPECT_NEAR(r.s.vel.x, 4.8f, 1e-5);
        const body_test::JumpResult j =
            body_test::do_jump(r, 1.0f, [release](std::int32_t k) { return k <= release; }, body_test::no_extra);
        ST_EXPECT_NEAR(j.apex, 0.40f, 0.02);
    }
    // the cut gravity lies between the standing and the running one at a half-speed take-off
    const BodyTuning t = derive_body_tuning(FeelBody{});
    ST_EXPECT(t.g_cut_run > t.g_cut);
    ST_EXPECT_NEAR(jump_cut_gravity(t, 0.0f), t.g_cut, 1e-6);
    ST_EXPECT_NEAR(jump_cut_gravity(t, 4.8f), t.g_cut_run, 1e-6);
    ST_EXPECT_NEAR(jump_cut_gravity(t, 9.0f), t.g_cut_run, 1e-6);
    // held, the running jump still reaches 1.10
    Rig h(body_test::flat());
    h.place(0.0f, 0.0f);
    h.run_up(60);
    const body_test::JumpResult full = body_test::do_jump(h, 1.0f, [](std::int32_t) { return true; }, body_test::no_extra);
    ST_EXPECT_NEAR(full.apex, 1.10f, 0.01);
}

ST_TEST(body_A1_4_strike_at_10_release_at_12_apex_1_10) {
    // control: the release alone cuts the running jump
    Rig a(body_test::flat());
    a.place(0.0f, 0.0f);
    a.run_up(60);
    const body_test::JumpResult cut = body_test::do_jump(a, 1.0f, [](std::int32_t k) { return k < 12; }, body_test::no_extra);
    ST_EXPECT(cut.apex < 1.00f);  // pass J: released at 12 of 33 rise steps it peaks well under 1.10
    // the strike pressed at step 10 locks the arc at full height
    Rig b(body_test::flat());
    b.place(0.0f, 0.0f);
    b.run_up(60);
    const body_test::JumpResult full = body_test::do_jump(
        b, 1.0f, [](std::int32_t k) { return k < 12; },
        [](std::int32_t k, BodyInput& in) {
            in.strike_pressed = k == 10;
            in.strike_held = k >= 10 && k < 14;
        });
    ST_EXPECT_NEAR(full.apex, 1.10f, 0.01);
    // so does the cap
    Rig c(body_test::flat());
    c.place(0.0f, 0.0f);
    c.run_up(60);
    const body_test::JumpResult capped = body_test::do_jump(
        c, 1.0f, [](std::int32_t k) { return k < 12; }, [](std::int32_t k, BodyInput& in) { in.cap_pressed = k == 10; });
    ST_EXPECT_NEAR(capped.apex, 1.10f, 0.01);
}

ST_TEST(body_A1_5_fixed_arc_held_and_unheld_same_apex) {
    float apex[2] = {0.0f, 0.0f};
    for (std::int32_t held = 0; held < 2; ++held) {
        Rig r(body_test::flat());
        r.place(0.0f, 0.0f);
        r.ev.clear();
        launch_body(r.s, r.t, 1.0f, 0.0f, r.ev);
        ST_EXPECT(r.had(BodyEventKind::TookOff));
        for (std::int32_t k = 0; k < 200; ++k) {
            BodyInput in;
            in.jump_held = held == 1;
            r.step(in);
            apex[held] = max_of(apex[held], r.s.pos.y);
            if (r.had(BodyEventKind::Landed)) break;
        }
    }
    ST_EXPECT(apex[0] == apex[1]);
    ST_EXPECT_NEAR(apex[0], 1.0f, 0.01);
}

ST_TEST(body_A1_5_apex_hang_on_every_arc) {
    // with the hang, the same launch rises higher than without
    const BodyTuning t = derive_body_tuning(FeelBody{});
    FeelBody nh;
    nh.hang_gravity_mult = 1.0f;
    BodyTuning t2 = t;
    t2.p = nh;
    const float vy = 4.0f;
    ST_EXPECT(simulate_arc_rise(t, vy, -1, nullptr) > simulate_arc_rise(t2, vy, -1, nullptr) + 0.005f);
}

ST_TEST(body_A3_4_apex_table_targets_0_5_to_2_5) {
    const BodyTuning t = derive_body_tuning(FeelBody{});
    std::int32_t bad = 0;
    for (std::int32_t i = 0; i <= 40; ++i) {
        const float target = 0.5f + 0.05f * static_cast<float>(i);
        const float got = simulate_arc_rise(t, apex_launch_vy(t, target), -1, nullptr);
        if (std::fabs(got - target) > 0.01f) ++bad;
    }
    ST_EXPECT(bad == 0);
    // the body itself, launched from feet between 0 and 0.15 m above an "iron top" at 1.0 m
    for (std::int32_t i = 0; i <= 3; ++i) {
        const float above = 0.05f * static_cast<float>(i);
        for (float wanted : {1.00f, 1.35f}) {
            Rig r(body_test::flat());
            r.place(0.0f, 0.0f);
            r.s.pos.y = 1.0f + above;
            r.s.phase = BodyPhase::Airborne;
            r.ev.clear();
            launch_body(r.s, r.t, 1.0f + wanted - (1.0f + above), 0.5f, r.ev);
            float top = r.s.pos.y;
            for (std::int32_t k = 0; k < 200; ++k) {
                r.step(BodyInput{});
                top = max_of(top, r.s.pos.y);
                if (r.s.vel.y < 0.0f) break;
            }
            ST_EXPECT_NEAR(top, 1.0f + wanted, 0.01);  // iron top + 1.00 / + 1.35
        }
    }
}

// ---- 2.3 forgiveness ----

ST_TEST(body_2_3_coyote_14_steps_gravity_x0_3_for_10) {
    // walk off a 3 m ledge; the jump pressed on airborne step 14 is a coyote jump, on 15 it is not
    for (std::int32_t press_at = 14; press_at <= 15; ++press_at) {
        Rig r(body_test::ledge(3.0f));
        r.place(-0.5f, 3.0f);
        while (r.s.phase == BodyPhase::Grounded) r.step(body_test::moving(1.0f));
        ST_EXPECT(r.s.arc == ArcKind::WalkOff && r.s.air_steps == 0);
        bool coyote = false;
        float prev_vy = r.s.vel.y;
        for (std::int32_t k = 1; k <= press_at; ++k) {
            BodyInput in = body_test::moving(1.0f);
            in.jump_pressed = k == press_at;
            in.jump_held = k == press_at;
            r.step(in);
            const BodyEvent* e = r.find(BodyEventKind::TookOff);
            if (e != nullptr && e->detail == static_cast<std::uint8_t>(TakeoffKind::CoyoteJump)) coyote = true;
            if (press_at == 15 && k <= 11) {
                const float dv = prev_vy - r.s.vel.y;
                const float g = r.t.p.fall_gravity / 120.0f;
                if (k <= 10) ST_EXPECT_NEAR(dv, g * 0.3f, 1e-5);   // x0.3 for its first 10 steps
                // then full fall gravity (pass J): after 10 steps at x0.3, |vy| = 10 x 0.3 x 51.2 / 120 = 1.28 m/s,
                // already above the hang's 0.8 (at the old 22.5 it was 0.56, inside the hang: x0.65)
                if (k == 11) ST_EXPECT_NEAR(dv, g, 1e-5);
            }
            prev_vy = r.s.vel.y;
        }
        ST_EXPECT(coyote == (press_at == 14));
    }
}

ST_TEST(body_2_3_jump_buffer_13_steps_through_landing) {
    // a dry run finds the landing step of a running jump
    Rig dry(body_test::flat());
    dry.place(0.0f, 0.0f);
    dry.run_up(60);
    const body_test::JumpResult j = body_test::do_jump(dry, 1.0f, [](std::int32_t) { return true; }, body_test::no_extra);
    ST_EXPECT(j.landed_step > 20);
    const std::int32_t first_ground = j.landed_step + 1;
    for (std::int32_t age = 13; age <= 14; ++age) {
        Rig r(body_test::flat());
        r.place(0.0f, 0.0f);
        r.run_up(60);
        bool jumped_again = false;
        for (std::int32_t k = 1; k <= first_ground; ++k) {
            BodyInput in = body_test::moving(1.0f);
            in.jump_pressed = k == 1 || k == first_ground - age;
            in.jump_held = k < j.landed_step;
            r.step(in);
            const BodyEvent* e = r.find(BodyEventKind::TookOff);
            if (k == first_ground && e != nullptr) jumped_again = true;
        }
        ST_EXPECT(jumped_again == (age == 13));  // honoured up to 13 steps after the press
    }
}

ST_TEST(body_2_3_corner_correction_up_to_0_20) {
    // a ceiling whose end overlaps the head by 0.125 m: nudged aside, the jump continues
    Collision c = body_test::flat();
    c.segments.push_back(body_test::seg(-5.0f, 2.2f, 0.1f, 2.2f));
    Rig r(c);
    r.place(0.2f, 0.0f);
    bool corrected = false;
    float top = 0.0f;
    for (std::int32_t k = 1; k <= 80; ++k) {
        BodyInput in;
        in.jump_pressed = k == 1;
        in.jump_held = true;
        r.step(in);
        if (r.had(BodyEventKind::CornerCorrected)) corrected = true;
        ST_EXPECT(!r.had(BodyEventKind::HeadBump));
        top = max_of(top, r.s.pos.y);
    }
    ST_EXPECT(corrected);
    ST_EXPECT(top > 0.9f * 0.5f);
    ST_EXPECT(r.s.pos.x - 0.225f >= 0.1f);
    // overlapping by 0.30 m (> 0.20): a head bump instead
    Rig r2(c);
    r2.place(0.025f, 0.0f);
    bool bumped = false;
    for (std::int32_t k = 1; k <= 80; ++k) {
        BodyInput in;
        in.jump_pressed = k == 1;
        in.jump_held = true;
        r2.step(in);
        if (r2.had(BodyEventKind::HeadBump)) bumped = true;
        ST_EXPECT(!r2.had(BodyEventKind::CornerCorrected));
        ST_EXPECT(r2.s.pos.y + 1.7f <= 2.2f + 1e-4f);
    }
    ST_EXPECT(bumped);
}

ST_TEST(body_2_3_ceiling_grace_6_steps) {
    Collision c = body_test::flat();
    c.segments.push_back(body_test::seg(-5.0f, 2.0f, 5.0f, 2.0f));  // 0.30 m above her head
    Rig r(c);
    r.place(0.0f, 0.0f);
    std::int32_t bump_step = -1;
    float y_bump = 0.0f;
    float grace_vy = 0.0f;
    for (std::int32_t k = 1; k <= 40 && bump_step < 0; ++k) {
        BodyInput in;
        in.jump_pressed = k == 1;
        in.jump_held = true;
        r.step(in);
        if (r.had(BodyEventKind::HeadBump)) {
            bump_step = k;
            y_bump = r.s.pos.y;
            grace_vy = r.s.grace_vy;
        }
    }
    ST_EXPECT(bump_step > 0);
    ST_EXPECT_NEAR(y_bump, 0.3f, 1e-4);
    ST_EXPECT(r.s.ceiling_grace_left == 6);
    // held at the ceiling for the 6 grace steps, then she falls
    for (std::int32_t g = 1; g <= 6; ++g) {
        r.step(BodyInput{});
        ST_EXPECT_NEAR(r.s.pos.y, y_bump, 1e-6);
    }
    r.step(BodyInput{});
    ST_EXPECT(r.s.pos.y < y_bump);
    // the same, but the ceiling goes away during the grace: the rise is kept
    Rig r2(c);
    r2.place(0.0f, 0.0f);
    for (std::int32_t k = 1; k <= bump_step; ++k) {
        BodyInput in;
        in.jump_pressed = k == 1;
        in.jump_held = true;
        r2.step(in);
    }
    r2.step(BodyInput{});
    r2.c.segments.pop_back();
    BodyInput held;
    held.jump_held = true;
    r2.step(held);
    ST_EXPECT_NEAR(r2.s.vel.y, grace_vy, 1e-6);
    ST_EXPECT(r2.s.pos.y > y_bump);
}

namespace body_test {

// A 1.2 m ledge: ground to x = 10 at 0, a wall at x = 10, the ledge top from 10 to 30 at 1.2.
Collision mantle_wall() {
    Collision c;
    c.segments.push_back(seg(-100.0f, 0.0f, 10.0f, 0.0f));
    c.segments.push_back(seg(10.0f, 0.0f, 10.0f, 1.2f));
    c.segments.push_back(seg(10.0f, 1.2f, 30.0f, 1.2f));
    return c;
}

// Airborne at rest beside the wall with the feet `below` under the lip after one step of gravity.
void hang_beside_wall(Rig& r, float below_at_start) {
    r.place(10.0f - 0.225f - 0.01f, 1.2f - below_at_start);
    r.s.vel = Vec2{};
}

}  // namespace body_test

ST_TEST(body_2_3_mantle_0_30_below_lip_43_steps_cancel_from_24) {
    // one step of gravity from rest lowers her 51.2 x 0.65 (the hang) / 120^2 = 2.3 mm (pass J; it was ~1 mm):
    // start 0.297 -> 0.2993 below (mantles), 0.298 -> 0.3003 below (falls)
    {
        Rig r(body_test::mantle_wall());
        body_test::hang_beside_wall(r, 0.297f);
        ST_EXPECT(r.s.phase == BodyPhase::Airborne);
        r.step(body_test::moving(1.0f));
        ST_EXPECT(r.had(BodyEventKind::Mantled));
        ST_EXPECT(r.s.phase == BodyPhase::Mantle);
        std::int32_t steps = 0;
        bool ended = false;
        while (!ended && steps < 100) {
            r.step(body_test::moving(1.0f));
            ++steps;
            ended = r.had(BodyEventKind::MantleEnded);
        }
        ST_EXPECT(steps == 43);
        ST_EXPECT(r.s.phase == BodyPhase::Grounded);
        ST_EXPECT_NEAR(r.s.pos.y, 1.2f, 1e-5);
        ST_EXPECT(r.s.pos.x > 10.0f + 0.225f);
    }
    {
        Rig r(body_test::mantle_wall());
        body_test::hang_beside_wall(r, 0.298f);
        r.step(body_test::moving(1.0f));
        ST_EXPECT(!r.had(BodyEventKind::Mantled));
        ST_EXPECT(r.s.phase == BodyPhase::Airborne);
    }
    {
        // no stick toward the lip: no mantle
        Rig r(body_test::mantle_wall());
        body_test::hang_beside_wall(r, 0.2f);
        r.step(BodyInput{});
        ST_EXPECT(!r.had(BodyEventKind::Mantled));
    }
    // jump-cancel: pressed on mantle step 23 it waits in the buffer and fires on step 24
    {
        Rig r(body_test::mantle_wall());
        body_test::hang_beside_wall(r, 0.2f);
        r.step(body_test::moving(1.0f));
        ST_EXPECT(r.s.phase == BodyPhase::Mantle);
        std::int32_t took_off_at = -1;
        for (std::int32_t k = 1; k <= 43 && took_off_at < 0; ++k) {
            BodyInput in = body_test::moving(1.0f);
            in.jump_pressed = k == 23;
            in.jump_held = k >= 23;
            r.step(in);
            if (r.had(BodyEventKind::TookOff)) took_off_at = k;
        }
        ST_EXPECT(took_off_at == 24);
        ST_EXPECT(r.s.phase == BodyPhase::Airborne);
    }
    // pressed on step 10 the buffer runs out (13 steps) before step 24: the mantle completes
    {
        Rig r(body_test::mantle_wall());
        body_test::hang_beside_wall(r, 0.2f);
        r.step(body_test::moving(1.0f));
        bool took_off = false;
        bool ended = false;
        for (std::int32_t k = 1; k <= 43; ++k) {
            BodyInput in = body_test::moving(1.0f);
            in.jump_pressed = k == 10;
            r.step(in);
            took_off = took_off || r.had(BodyEventKind::TookOff);
            ended = ended || r.had(BodyEventKind::MantleEnded);
        }
        ST_EXPECT(!took_off && ended);
    }
}

ST_TEST(body_2_3_mantle_from_a_running_jump_at_the_1_2_ledge) {
    // the strip's 1.2 m ledge: a running jump (apex 0.95) misses by 0.25 m and mantles
    Rig r(body_test::mantle_wall());
    r.place(4.0f, 0.0f);
    bool mantled = false;
    bool jumped = false;
    for (std::int32_t k = 0; k < 400 && !mantled; ++k) {
        BodyInput in = body_test::moving(1.0f);
        if (!jumped && r.s.pos.x > 8.6f) {
            in.jump_pressed = true;
            jumped = true;
        }
        in.jump_held = jumped;
        r.step(in);
        mantled = r.had(BodyEventKind::Mantled);
    }
    ST_EXPECT(mantled);
    for (std::int32_t k = 0; k < 60; ++k) r.step(body_test::moving(1.0f));
    ST_EXPECT(body_grounded(r.s) && std::fabs(r.s.pos.y - 1.2f) < 1e-4f);
}

// ---- 2.3 landings ----

namespace body_test {

struct Landing {
    LandingClass cls = LandingClass::Light;
    float speed = 0.0f;
    bool landed = false;
};

// Walk (or run) off a ledge of height h with stick `move` (after a run-up at that stick).
Landing drop_from(Rig& r, float move, std::int32_t run_steps) {
    Landing l;
    for (std::int32_t i = 0; i < run_steps && r.s.phase == BodyPhase::Grounded; ++i) r.step(moving(move));
    for (std::int32_t k = 0; k < 600; ++k) {
        r.step(moving(move));
        const BodyEvent* e = r.find(BodyEventKind::Landed);
        if (e != nullptr) {
            l.cls = static_cast<LandingClass>(e->detail);
            l.speed = e->speed;
            l.landed = true;
            break;
        }
    }
    return l;
}

}  // namespace body_test

ST_TEST(body_2_3_landing_light_from_1_10_recovery_2) {
    // pass J: a fall of the running jump's own 1.10 m lands light, recovery 2 steps
    Rig r(body_test::ledge(1.10f));
    r.place(-0.3f, 1.10f);
    const body_test::Landing l = body_test::drop_from(r, 0.3f, 0);
    ST_EXPECT(l.landed && l.cls == LandingClass::Light);
    ST_EXPECT(l.speed < 12.7f);
    ST_EXPECT(r.s.recovery_left == 2);
    std::int32_t n = 0;
    while (r.s.recovery_left > 0 && n < 50) {
        r.step(BodyInput{});
        ++n;
    }
    ST_EXPECT(n == 2);
}

ST_TEST(body_2_3_light_up_to_1_55_hard_from_1_6_recovery_12) {
    {
        // pass J: hard_landing_speed 12.7 = a free fall of 1.575 m at 51.2 m/s^2
        Rig r(body_test::ledge(1.55f));
        r.place(-0.3f, 1.55f);
        const body_test::Landing l = body_test::drop_from(r, 0.3f, 0);
        ST_EXPECT(l.landed && l.cls == LandingClass::Light);  // "falls up to 1.55 m" stay light
    }
    Rig r(body_test::ledge(1.6f));
    r.place(-0.3f, 1.6f);
    const body_test::Landing l = body_test::drop_from(r, 0.3f, 0);
    ST_EXPECT(l.landed && l.cls == LandingClass::Hard);
    ST_EXPECT(l.speed >= 12.7f);
    ST_EXPECT(r.s.recovery_left == 12);
    std::int32_t n = 0;
    float prev_vx = r.s.vel.x;
    ST_EXPECT(prev_vx > 0.5f);
    while (r.s.recovery_left > 0 && n < 50) {
        r.step(body_test::moving(1.0f));  // input waits during a hard recovery: she only brakes
        ++n;
        ST_EXPECT(r.s.vel.x <= prev_vx);
        prev_vx = r.s.vel.x;
    }
    ST_EXPECT(n == 12);
    ST_EXPECT(prev_vx == 0.0f);
    r.step(body_test::moving(1.0f));
    ST_EXPECT(r.s.vel.x > 0.0f);  // then she runs again
}

ST_TEST(body_2_3_roll_from_1_6_forward_2_6_steps_38_cancel_8) {
    Rig r(body_test::ledge(1.6f));
    r.place(-3.0f, 1.6f);
    const body_test::Landing l = body_test::drop_from(r, 1.0f, 200);
    ST_EXPECT(l.landed && l.cls == LandingClass::Roll);
    ST_EXPECT(r.had(BodyEventKind::Rolled));
    ST_EXPECT(r.s.phase == BodyPhase::Roll);
    ST_EXPECT_NEAR(r.s.vel.x, 4.8f * 0.9f, 1e-4);  // 90 % of speed kept (pass J run 4.8)
    std::int32_t n = 0;
    bool ended = false;
    while (!ended && n < 100) {
        r.step(body_test::moving(1.0f));
        ++n;
        ended = r.had(BodyEventKind::RollEnded);
        if (!ended) ST_EXPECT_NEAR(r.s.vel.x, 4.8f * 0.9f, 1e-4);
    }
    ST_EXPECT(n == 38);
    // cancel: a jump pressed on roll step 7 is held and fires on step 8; on step 8 it fires at once
    for (std::int32_t press = 7; press <= 8; ++press) {
        Rig q(body_test::ledge(1.6f));
        q.place(-3.0f, 1.6f);
        const body_test::Landing lq = body_test::drop_from(q, 1.0f, 200);
        ST_EXPECT(lq.cls == LandingClass::Roll);
        std::int32_t took = -1;
        for (std::int32_t k = 1; k <= 38 && took < 0; ++k) {
            BodyInput in = body_test::moving(1.0f);
            in.jump_pressed = k == press;
            in.jump_held = k >= press;
            q.step(in);
            if (q.had(BodyEventKind::TookOff)) took = k;
        }
        ST_EXPECT(took == 8);
    }
}

ST_TEST(body_2_3_roll_needs_stick_forward_and_2_6) {
    // stick forward but at walk speed (stick 0.5 walks): hard, not a roll
    Rig r(body_test::ledge(1.6f));
    r.place(-1.0f, 1.6f);
    const body_test::Landing l = body_test::drop_from(r, 0.5f, 100);
    ST_EXPECT(l.landed && l.cls == LandingClass::Hard);
    // running but the stick released in the air: hard
    Rig r2(body_test::ledge(1.6f));
    r2.place(-3.0f, 1.6f);
    for (std::int32_t i = 0; i < 200 && r2.s.phase == BodyPhase::Grounded; ++i) r2.step(body_test::moving(1.0f));
    const body_test::Landing l2 = body_test::drop_from(r2, 0.0f, 0);
    ST_EXPECT(l2.landed && l2.cls == LandingClass::Hard);
}

ST_TEST(body_2_3_roll_boundary_2_6_m_s_ground_speed) {
    // 2.3: a roll needs ground speed >= 2.6 m/s; 2.59 is hard, 2.60 rolls (run off the 1.6 m ledge)
    const float speeds[2] = {2.59f, 2.60f};
    const LandingClass want[2] = {LandingClass::Hard, LandingClass::Roll};
    for (std::int32_t i = 0; i < 2; ++i) {
        Rig r(body_test::ledge(1.6f));
        FeelBody fb;
        fb.run_speed = speeds[i];
        r.t = derive_body_tuning(fb);
        r.place(-3.0f, 1.6f);
        const body_test::Landing l = body_test::drop_from(r, 1.0f, 0);
        ST_EXPECT(l.landed && l.cls == want[i]);
    }
}

ST_TEST(body_2_3_pelvis_drop_range) {
    const FeelBody p;
    ST_EXPECT_NEAR(landing_pelvis_drop(p, 0.0f), 0.05f, 1e-6);
    ST_EXPECT_NEAR(landing_pelvis_drop(p, 15.0f), 0.25f, 1e-6);  // full drop at terminal speed (pass J 15)
    ST_EXPECT_NEAR(landing_pelvis_drop(p, 50.0f), 0.25f, 1e-6);
}

// ---- A14.2 the void cut ----

namespace body_test {

// A: safe ground [-10, 0] at 0; B: safe ground [5, 6] at 0; a void [7, 12] x [-8, -0.5].
Collision void_strip() {
    Collision c;
    c.segments.push_back(seg(-10.0f, 0.0f, 0.0f, 0.0f, true));
    c.segments.push_back(seg(5.0f, 0.0f, 6.0f, 0.0f, true));
    CollisionBox v;
    v.lo = Vec2{7.0f, -8.0f};
    v.hi = Vec2{12.0f, -0.5f};
    c.voids.push_back(v);
    return c;
}

// Drops her from above onto B and lets her stand `stand` steps there.
void visit_b(Rig& r, std::int32_t stand) {
    r.s.pos = Vec2{5.5f, 0.5f};
    r.s.phase = BodyPhase::Airborne;
    r.ev.clear();
    launch_body(r.s, r.t, 0.05f, 0.0f, r.ev);
    std::int32_t k = 0;
    while (!r.had(BodyEventKind::Landed) && k < 200) {
        r.step(BodyInput{});
        ++k;
    }
    for (std::int32_t i = 0; i < stand; ++i) r.step(BodyInput{});
}

// From wherever she is, into the void; returns the steps from the VoidCut event to standing again.
std::int32_t fall_in_void(Rig& r, bool& cut, bool& respawned) {
    r.s.pos = Vec2{9.0f, 0.5f};
    r.s.phase = BodyPhase::Airborne;
    r.s.arc = ArcKind::None;
    r.s.vel = Vec2{};
    r.s.support = -1;
    cut = false;
    respawned = false;
    std::int32_t since = -1;
    for (std::int32_t k = 0; k < 400 && !respawned; ++k) {
        r.step(BodyInput{});
        if (r.had(BodyEventKind::VoidCut)) {
            cut = true;
            since = 0;
        } else if (since >= 0) {
            ++since;
        }
        if (r.had(BodyEventKind::Respawned)) respawned = true;
    }
    return since;
}

// Lands her (from 0.3 m up, almost still) at x on the ground of r, then lets her stand 6 steps.
float land_and_stand(Rig& r, float x, float start_x) {
    r.place(start_x, 0.0f);
    for (std::int32_t i = 0; i < 10; ++i) r.step(BodyInput{});
    r.s.pos = Vec2{x, 0.3f};
    r.s.phase = BodyPhase::Airborne;
    r.ev.clear();
    launch_body(r.s, r.t, 0.02f, 0.0f, r.ev);
    float landed_x = 99.0f;
    for (std::int32_t k = 0; k < 200 && landed_x > 50.0f; ++k) {
        r.step(BodyInput{});
        if (r.had(BodyEventKind::Landed)) landed_x = r.s.pos.x;
    }
    for (std::int32_t i = 0; i < 6; ++i) r.step(BodyInput{});
    return landed_x;
}

// Holds the stick at 0.5 toward the void for `steps`; counts the cuts and keeps the last respawn x.
std::int32_t hold_toward_void(Rig& r, std::int32_t steps, float& back_x) {
    std::int32_t cuts = 0;
    for (std::int32_t k = 0; k < steps; ++k) {
        r.step(moving(0.5f));
        if (r.had(BodyEventKind::VoidCut)) ++cuts;
        const BodyEvent* e = r.find(BodyEventKind::Respawned);
        if (e != nullptr) back_x = e->at.x;
    }
    return cuts;
}

}  // namespace body_test

ST_TEST(body_A14_2_void_cut_60_steps_to_last_6_step_safe_landing) {
    Rig r(body_test::void_strip());
    r.place(-5.0f, 0.0f);
    for (std::int32_t i = 0; i < 10; ++i) r.step(BodyInput{});
    ST_EXPECT_NEAR(r.s.foothold.x, -5.0f, 1e-6);
    body_test::visit_b(r, 5);  // only 5 steps on B: not a foothold
    ST_EXPECT_NEAR(r.s.foothold.x, -5.0f, 1e-6);
    bool cut = false;
    bool back = false;
    const std::int32_t steps = body_test::fall_in_void(r, cut, back);
    ST_EXPECT(cut && back);
    ST_EXPECT(steps > 0 && steps <= 60);
    ST_EXPECT_NEAR(r.s.pos.x, -5.0f, 1e-6);
    ST_EXPECT(r.s.phase == BodyPhase::Grounded);
    // 6 steps on B make it the foothold
    body_test::visit_b(r, 6);
    ST_EXPECT_NEAR(r.s.foothold.x, 5.5f, 1e-6);
    body_test::fall_in_void(r, cut, back);
    ST_EXPECT(cut && back);
    ST_EXPECT_NEAR(r.s.pos.x, 5.5f, 1e-6);
}

ST_TEST(body_A14_2_foothold_is_the_landing_not_the_brink) {
    // A14.2: the foothold is where the last >= 6-step safe stretch began, not where she last walked.
    // Floor to x 0, a 1.2 m void, floor beyond; walking right with the stick held from x -6 for 6 s
    // gives exactly one cut, and she comes back at x -6, not at the brink (the old defect: 12 cuts
    // in 15 s, each 106 steps after the last, because she stood again at x -0.226).
    Collision c;
    c.segments.push_back(body_test::seg(-10.0f, 0.0f, 0.0f, 0.0f, true));
    c.segments.push_back(body_test::seg(0.0f, -6.0f, 0.0f, 0.0f, true));
    c.segments.push_back(body_test::seg(1.2f, -6.0f, 1.2f, 0.0f, true));
    c.segments.push_back(body_test::seg(1.2f, 0.0f, 10.0f, 0.0f, true));
    CollisionBox v;
    v.lo = Vec2{0.0f, -6.0f};
    v.hi = Vec2{1.2f, -0.6f};
    c.voids.push_back(v);
    Rig r(c);
    r.place(-6.0f, 0.0f);
    std::int32_t cuts = 0;
    float back_x = 99.0f;
    for (std::int32_t k = 0; k < 720; ++k) {
        r.step(body_test::moving(0.5f));
        if (r.had(BodyEventKind::VoidCut)) ++cuts;
        const BodyEvent* e = r.find(BodyEventKind::Respawned);
        if (e != nullptr) back_x = e->at.x;
    }
    ST_EXPECT(cuts == 1);
    ST_EXPECT_NEAR(back_x, -6.0f, 0.01);  // where she stood on her first step
    // A landing that lasted: jump onto the floor at about x -3, stand 6 steps, walk into the void.
    Rig q(c);
    q.place(-8.0f, 0.0f);
    for (std::int32_t i = 0; i < 10; ++i) q.step(BodyInput{});
    q.s.pos = Vec2{-3.0f, 0.5f};
    q.s.phase = BodyPhase::Airborne;
    q.ev.clear();
    launch_body(q.s, q.t, 0.05f, 0.0f, q.ev);
    float landed_x = 99.0f;
    for (std::int32_t k = 0; k < 200 && landed_x > 50.0f; ++k) {
        q.step(BodyInput{});
        if (q.had(BodyEventKind::Landed)) landed_x = q.s.pos.x;
    }
    for (std::int32_t i = 0; i < 6; ++i) q.step(BodyInput{});
    ST_EXPECT_NEAR(q.s.foothold.x, landed_x, 1e-6);
    for (std::int32_t k = 0; k < 600 && !q.had(BodyEventKind::Respawned); ++k) q.step(body_test::moving(0.5f));
    ST_EXPECT(q.had(BodyEventKind::Respawned));
    ST_EXPECT_NEAR(q.s.pos.x, landed_x, 1e-6);
}

ST_TEST(body_A14_2_foothold_set_back_from_the_brink) {
    // The director's decision 5 (2026-11-27): a safe landing right at the brink of a void is not where
    // the cut returns her: the foothold is box_width + foothold_setback (0.45 + 0.30 m) inside the
    // ends of its ground, so she does not stand at the edge she fell from. The ground is two segments
    // side by side (a 1.2 m foothold slab beside the floor, as on the lab's strip): the set-back is
    // measured from the end of the ground, not of the short slab.
    Collision c;
    c.segments.push_back(body_test::seg(-10.0f, 0.0f, -1.2f, 0.0f, true));
    c.segments.push_back(body_test::seg(-1.2f, 0.0f, 0.0f, 0.0f, true));
    c.segments.push_back(body_test::seg(0.0f, -6.0f, 0.0f, 0.0f, true));
    c.segments.push_back(body_test::seg(1.2f, -6.0f, 1.2f, 0.0f, true));
    c.segments.push_back(body_test::seg(1.2f, 0.0f, 10.0f, 0.0f, true));
    CollisionBox v;
    v.lo = Vec2{0.0f, -6.0f};
    v.hi = Vec2{1.2f, -0.6f};
    c.voids.push_back(v);
    Rig q(c);
    q.place(-8.0f, 0.0f);
    for (std::int32_t i = 0; i < 10; ++i) q.step(BodyInput{});
    // land with the box just inside the brink (its right side 2 cm from x 0)
    q.s.pos = Vec2{-0.245f, 0.3f};
    q.s.phase = BodyPhase::Airborne;
    q.ev.clear();
    launch_body(q.s, q.t, 0.02f, 0.0f, q.ev);
    float landed_x = 99.0f;
    for (std::int32_t k = 0; k < 200 && landed_x > 50.0f; ++k) {
        q.step(BodyInput{});
        if (q.had(BodyEventKind::Landed)) landed_x = q.s.pos.x;
    }
    ST_EXPECT(landed_x > -0.3f && landed_x < -0.2f);
    for (std::int32_t i = 0; i < 6; ++i) q.step(BodyInput{});
    const float margin = q.t.p.box_width + q.t.p.foothold_setback;
    ST_EXPECT_NEAR(q.s.foothold.x, -margin, 1e-5);
    ST_EXPECT_NEAR(q.s.foothold.y, 0.0f, 1e-6);
    // walk in: she comes back 0.75 m from the brink, standing, on safe ground
    for (std::int32_t k = 0; k < 600 && !q.had(BodyEventKind::Respawned); ++k) q.step(body_test::moving(0.5f));
    ST_EXPECT(q.had(BodyEventKind::Respawned));
    ST_EXPECT_NEAR(q.s.pos.x, -margin, 1e-5);
    ST_EXPECT(q.s.phase == BodyPhase::Grounded && q.s.support_safe);
    // a landing far from both ends is kept as it is
    Rig r(c);
    r.place(-5.0f, 0.0f);
    for (std::int32_t i = 0; i < 10; ++i) r.step(BodyInput{});
    ST_EXPECT_NEAR(r.s.foothold.x, -5.0f, 1e-6);
    // a segment shorter than two margins gives its middle (the 1.2 m ledge top of a narrow block)
    Collision n;
    n.segments.push_back(body_test::seg(2.0f, 1.0f, 3.0f, 1.0f, true));
    n.segments.push_back(body_test::seg(-10.0f, 0.0f, 10.0f, 0.0f, true));
    Rig m(n);
    m.place(2.3f, 1.0f);
    for (std::int32_t i = 0; i < 6; ++i) m.step(BodyInput{});
    ST_EXPECT_NEAR(m.s.foothold.x, 2.5f, 1e-5);
}

ST_TEST(body_A14_2_foothold_set_back_from_every_brink) {
    // The director's decision 5, the cases the verifier found open (2026-11-28): the foothold keeps
    // box_width + foothold_setback from every brink, whatever makes the brink, and it does not creep.
    const float margin = FeelBody{}.box_width + FeelBody{}.foothold_setback;
    const float hw = 0.5f * FeelBody{}.box_width;
    // (a) A void box over continuous floor: the void's edge is the brink, not the end of the floor.
    {
        Collision c;
        c.segments.push_back(body_test::seg(-10.0f, 0.0f, 10.0f, 0.0f, true));
        CollisionBox v;
        v.lo = Vec2{0.0f, -1.0f};
        v.hi = Vec2{1.2f, 1.0f};
        c.voids.push_back(v);
        Rig r(c);
        const float landed = body_test::land_and_stand(r, -0.3f, -8.0f);
        ST_EXPECT(landed > -0.31f && landed < -0.29f);
        ST_EXPECT_NEAR(r.s.foothold.x, -margin, 1e-5);
        // 15 s with the stick held toward the void: one cut; the held stick does not walk her back in
        float back_x = 99.0f;
        ST_EXPECT(body_test::hold_toward_void(r, 1800, back_x) == 1);
        ST_EXPECT_NEAR(back_x, -margin, 1e-5);
        ST_EXPECT(r.s.phase == BodyPhase::Grounded && r.s.pos.x == back_x);
        // released and pushed again, five times: she walks in each time and the foothold does not creep
        const float first = r.s.foothold.x;
        for (std::int32_t round = 0; round < 5; ++round) {
            r.step(BodyInput{});
            ST_EXPECT(body_test::hold_toward_void(r, 300, back_x) == 1);
            ST_EXPECT(back_x == first);
            ST_EXPECT(r.s.foothold.x == first);
        }
    }
    // (b) The brink is the end of the ground (h5): the foothold where she started stays exact.
    {
        Collision c;
        c.segments.push_back(body_test::seg(-10.0f, 0.0f, 0.0f, 0.0f, true));
        c.segments.push_back(body_test::seg(0.0f, -6.0f, 0.0f, 0.0f, true));
        c.segments.push_back(body_test::seg(1.2f, -6.0f, 1.2f, 0.0f, true));
        c.segments.push_back(body_test::seg(1.2f, 0.0f, 10.0f, 0.0f, true));
        CollisionBox v;
        v.lo = Vec2{0.0f, -6.0f};
        v.hi = Vec2{1.2f, -0.6f};
        c.voids.push_back(v);
        Rig r(c);
        r.place(-6.0f, 0.0f);
        float back_x = 99.0f;
        ST_EXPECT(body_test::hold_toward_void(r, 1800, back_x) == 1);
        ST_EXPECT(back_x == -6.0f);
        for (std::int32_t round = 0; round < 5; ++round) {
            r.step(BodyInput{});
            ST_EXPECT(body_test::hold_toward_void(r, 900, back_x) == 1);
            ST_EXPECT(back_x == -6.0f);
            ST_EXPECT(r.s.foothold.x == -6.0f);
        }
    }
    // (c) A 1.2 m safe slab beside unsafe ground: the unsafe side is ground she can stand on, not a
    // brink, so the foothold keeps the margin from the void side and the box stays on the slab.
    {
        Collision c;
        c.segments.push_back(body_test::seg(-10.0f, 0.0f, -1.2f, 0.0f, false));
        c.segments.push_back(body_test::seg(-1.2f, 0.0f, 0.0f, 0.0f, true));
        c.segments.push_back(body_test::seg(0.0f, -6.0f, 0.0f, 0.0f, true));
        c.segments.push_back(body_test::seg(1.2f, -6.0f, 1.2f, 0.0f, true));
        c.segments.push_back(body_test::seg(1.2f, 0.0f, 10.0f, 0.0f, true));
        CollisionBox v;
        v.lo = Vec2{0.0f, -6.0f};
        v.hi = Vec2{1.2f, -0.6f};
        c.voids.push_back(v);
        Rig r(c);
        body_test::land_and_stand(r, -0.6f, -8.0f);
        ST_EXPECT_NEAR(r.s.foothold.x, -margin, 1e-5);
        ST_EXPECT(r.s.foothold.x - hw >= -1.2f);
        float back_x = 99.0f;
        ST_EXPECT(body_test::hold_toward_void(r, 1800, back_x) == 1);
        ST_EXPECT_NEAR(back_x, -margin, 1e-5);
        ST_EXPECT(r.s.support_safe);
        // a slab so short that the margin does not fit: as far from the void as the slab allows
        Collision n = c;
        n.segments[0] = body_test::seg(-10.0f, 0.0f, -0.6f, 0.0f, false);
        n.segments[1] = body_test::seg(-0.6f, 0.0f, 0.0f, 0.0f, true);
        Rig m(n);
        body_test::land_and_stand(m, -0.3f, -8.0f);
        ST_EXPECT_NEAR(m.s.foothold.x, -0.6f + hw, 1e-5);
    }
    // (d) A slab between a wall and the void: the wall is not a brink.
    {
        Collision c;
        c.segments.push_back(body_test::seg(-1.2f, 0.0f, -1.2f, 3.0f, false));
        c.segments.push_back(body_test::seg(-1.2f, 0.0f, 0.0f, 0.0f, true));
        c.segments.push_back(body_test::seg(0.0f, -6.0f, 0.0f, 0.0f, true));
        c.segments.push_back(body_test::seg(1.2f, -6.0f, 1.2f, 0.0f, true));
        c.segments.push_back(body_test::seg(1.2f, 0.0f, 10.0f, 0.0f, true));
        CollisionBox v;
        v.lo = Vec2{0.0f, -6.0f};
        v.hi = Vec2{1.2f, -0.6f};
        c.voids.push_back(v);
        Rig r(c);
        body_test::land_and_stand(r, -0.6f, -0.6f);
        ST_EXPECT_NEAR(r.s.foothold.x, -margin, 1e-5);
    }
}

ST_TEST(body_A14_2_drop_deeper_than_4_m_cuts_back) {
    Collision c;
    c.segments.push_back(body_test::seg(-10.0f, 10.0f, 0.0f, 10.0f, true));
    c.segments.push_back(body_test::seg(0.0f, 0.0f, 50.0f, 0.0f, true));  // 10 m below
    Rig r(c);
    r.place(-2.0f, 10.0f);
    for (std::int32_t i = 0; i < 10; ++i) r.step(BodyInput{});
    bool cut = false;
    bool back = false;
    for (std::int32_t k = 0; k < 600 && !back; ++k) {
        r.step(body_test::moving(1.0f));
        cut = cut || r.had(BodyEventKind::VoidCut);
        back = back || r.had(BodyEventKind::Respawned);
        ST_EXPECT(!r.had(BodyEventKind::Landed));
    }
    ST_EXPECT(cut && back);
    ST_EXPECT_NEAR(r.s.pos.y, 10.0f, 1e-5);
    // a 3.9 m drop is only a hard landing (no fall hurts her, A1.7)
    Collision c2;
    c2.segments.push_back(body_test::seg(-10.0f, 3.9f, 0.0f, 3.9f, true));
    c2.segments.push_back(body_test::seg(0.0f, 0.0f, 50.0f, 0.0f, true));
    Rig r2(c2);
    r2.place(-0.5f, 3.9f);
    const body_test::Landing l = body_test::drop_from(r2, 0.3f, 0);
    ST_EXPECT(l.landed && l.cls == LandingClass::Hard);
}

// ---- A1.6 held down ----

ST_TEST(body_A1_6_held_down_keeps_velocity_16_steps) {
    Rig r(body_test::flat());
    r.place(0.0f, 0.0f);
    r.run_up(60);
    BodyInput down;
    down.down = true;  // the stick straight down: no x
    for (std::int32_t k = 1; k <= 16; ++k) {
        r.step(down);
        ST_EXPECT_NEAR(r.s.vel.x, 4.8f, 1e-6);  // pass J run speed
    }
    r.step(down);
    ST_EXPECT(r.s.vel.x < 4.8f);
    ST_EXPECT(stick_in_down_cone(0.0f, -1.0f));
    ST_EXPECT(stick_in_down_cone(0.35f, -0.5f));
    ST_EXPECT(!stick_in_down_cone(0.71f, -0.71f));  // a 45 degree diagonal is not down (2.2)
    ST_EXPECT(!stick_in_down_cone(0.0f, -0.49f));
}

// ---- 2.3 momentum storage ----

ST_TEST(body_2_3_momentum_storage_12_steps) {
    // the jump on the 12th still step after the cart stops gets its velocity, on the 13th not
    for (std::int32_t still = 12; still <= 13; ++still) {
        Collision c;
        CollisionSegment cart = body_test::seg(-2.0f, 0.5f, 2.0f, 0.5f, false);
        cart.velocity = Vec2{2.0f, 0.0f};
        c.segments.push_back(cart);
        c.segments.push_back(body_test::seg(-100.0f, 0.0f, 400.0f, 0.0f));
        Rig r(c);
        r.place(0.0f, 0.5f);
        ST_EXPECT(r.s.support == 0);
        auto move_cart = [&r]() {
            CollisionSegment& s = r.c.segments[0];
            s.a.x += s.velocity.x / 120.0f;
            s.b.x += s.velocity.x / 120.0f;
        };
        for (std::int32_t i = 0; i < 30; ++i) {
            r.step(BodyInput{});
            move_cart();
        }
        ST_EXPECT_NEAR(r.s.pos.x, 0.5f, 1e-3);  // carried 30 steps at 2 m/s
        r.c.segments[0].velocity = Vec2{};      // the cart stops
        for (std::int32_t i = 1; i < still; ++i) r.step(BodyInput{});
        BodyInput in;
        in.jump_pressed = true;
        in.jump_held = true;
        r.step(in);
        ST_EXPECT(r.had(BodyEventKind::TookOff));
        if (still == 12) {
            ST_EXPECT_NEAR(r.s.vel.x, 2.0f, 1e-5);  // its velocity added 0.10 s after it stopped
        } else {
            ST_EXPECT_NEAR(r.s.vel.x, 0.0f, 1e-6);
        }
    }
}

// ---- edge cases the brief does not list ----

ST_TEST(body_edge_jump_buffered_during_roll_fires_on_step_8) {
    Rig r(body_test::ledge(1.6f));
    r.place(-3.0f, 1.6f);
    const body_test::Landing l = body_test::drop_from(r, 1.0f, 200);
    ST_EXPECT(l.cls == LandingClass::Roll);
    std::int32_t took = -1;
    for (std::int32_t k = 1; k <= 38 && took < 0; ++k) {
        BodyInput in = body_test::moving(1.0f);
        in.jump_pressed = k == 2;  // pressed early in the roll
        in.jump_held = true;
        r.step(in);
        if (r.had(BodyEventKind::TookOff)) took = k;
    }
    ST_EXPECT(took == 8);
    ST_EXPECT(r.had(BodyEventKind::RollEnded));
}

ST_TEST(body_edge_coyote_off_a_moving_support) {
    Collision c;
    CollisionSegment cart = body_test::seg(-2.0f, 1.0f, 0.0f, 1.0f, false);
    cart.velocity = Vec2{2.0f, 0.0f};
    c.segments.push_back(cart);
    c.segments.push_back(body_test::seg(-100.0f, 0.0f, 400.0f, 0.0f));
    Rig r(c);
    r.place(-1.0f, 1.0f);
    std::int32_t k = 0;
    while (r.s.phase == BodyPhase::Grounded && k < 300) {
        r.step(body_test::moving(1.0f));
        CollisionSegment& s = r.c.segments[0];
        s.a.x += 2.0f / 120.0f;
        s.b.x += 2.0f / 120.0f;
        ++k;
    }
    ST_EXPECT(r.s.arc == ArcKind::WalkOff);
    const float world_vx = r.s.vel.x;
    ST_EXPECT(world_vx > 4.8f + 1.9f);  // her run (pass J 4.8) plus the cart's speed
    for (std::int32_t i = 0; i < 10; ++i) r.step(body_test::moving(1.0f));
    BodyInput in = body_test::moving(1.0f);
    in.jump_pressed = true;
    in.jump_held = true;
    r.step(in);
    const BodyEvent* e = r.find(BodyEventKind::TookOff);
    ST_EXPECT(e != nullptr && e->detail == static_cast<std::uint8_t>(TakeoffKind::CoyoteJump));
    ST_EXPECT_NEAR(r.s.vel.x, world_vx, 1e-5);  // the cart's speed is not added twice
    ST_EXPECT(r.s.vel.y > 4.0f);
}

ST_TEST(body_edge_ceiling_directly_above) {
    Collision c = body_test::flat();
    c.segments.push_back(body_test::seg(-5.0f, 1.7f, 5.0f, 1.7f));  // exactly at her head
    Rig r(c);
    r.place(0.0f, 0.0f);
    bool bumped = false;
    bool landed = false;
    for (std::int32_t k = 1; k <= 60; ++k) {
        BodyInput in;
        in.jump_pressed = k == 1;
        in.jump_held = true;
        r.step(in);
        bumped = bumped || r.had(BodyEventKind::HeadBump);
        landed = landed || r.had(BodyEventKind::Landed);
        ST_EXPECT(r.s.pos.y <= 1e-4f && r.s.pos.y >= -1e-4f);
    }
    ST_EXPECT(bumped && landed);
    ST_EXPECT(r.s.phase == BodyPhase::Grounded);
    // walking under it is fine
    for (std::int32_t k = 0; k < 60; ++k) r.step(body_test::moving(1.0f));
    ST_EXPECT(r.s.pos.x > 1.0f);
}

ST_TEST(body_edge_step_up_needs_headroom) {
    // 2.3 step_up: garden steps under a 1.80 m ceiling. The 0.18 m step would put her head at 1.88,
    // so the step blocks her like a wall; walking, then jumping, the head never passes 1.80.
    Collision c;
    c.segments.push_back(body_test::seg(-5.0f, 0.0f, 1.0f, 0.0f));
    c.segments.push_back(body_test::seg(1.0f, 0.0f, 1.0f, 0.18f));
    c.segments.push_back(body_test::seg(1.0f, 0.18f, 9.0f, 0.18f));
    c.segments.push_back(body_test::seg(0.5f, 1.80f, 9.0f, 1.80f));
    Rig r(c);
    r.place(0.0f, 0.0f);
    float head = 0.0f;
    for (std::int32_t k = 0; k < 240; ++k) {
        r.step(body_test::moving(1.0f));
        head = max_of(head, r.s.pos.y + r.t.p.box_height);
    }
    ST_EXPECT(head <= 1.80f + 1e-4f);
    ST_EXPECT(r.s.pos.y == 0.0f && r.s.pos.x < 1.0f - 0.2f);
    BodyInput j = body_test::moving(1.0f);
    j.jump_pressed = true;
    j.jump_held = true;
    for (std::int32_t k = 0; k < 120; ++k) {
        r.step(j);
        j.jump_pressed = false;
        head = max_of(head, r.s.pos.y + r.t.p.box_height);
    }
    ST_EXPECT(head <= 1.80f + 1e-4f);
    // with headroom (the same steps, no ceiling) she walks up them
    Collision open = c;
    open.segments.pop_back();
    Rig q(open);
    q.place(0.0f, 0.0f);
    // 160 steps: at 4.8 m/s (pass J) 240 steps would carry her past the steps' end at x 9 (~6.3 m in 160)
    for (std::int32_t k = 0; k < 160; ++k) q.step(body_test::moving(1.0f));
    ST_EXPECT_NEAR(q.s.pos.y, 0.18f, 1e-5);
}

ST_TEST(body_edge_overlapping_ceiling_stops_the_rise) {
    // A ceiling the box top already overlaps (placed with the head 1 cm into a 1.69 m ceiling) is a
    // hit at t = 0: a jump bumps on its first step and the head never rises through it.
    Collision c;
    c.segments.push_back(body_test::seg(-500.0f, 0.0f, 500.0f, 0.0f));
    c.segments.push_back(body_test::seg(-5.0f, 1.69f, 5.0f, 1.69f));
    Rig r(c);
    r.place(0.0f, 0.0f);
    BodyInput j;
    j.jump_pressed = true;
    j.jump_held = true;
    bool bumped = false;
    float head = 0.0f;
    for (std::int32_t k = 0; k < 120; ++k) {
        r.step(j);
        j.jump_pressed = false;
        bumped = bumped || r.had(BodyEventKind::HeadBump);
        head = max_of(head, r.s.pos.y + r.t.p.box_height);
    }
    ST_EXPECT(bumped);
    ST_EXPECT(head <= 1.70f + 1e-4f);
    ST_EXPECT(r.s.phase == BodyPhase::Grounded);
}

ST_TEST(body_edge_landing_exactly_on_a_one_way_lip) {
    Collision c = body_test::flat();
    c.segments.push_back(body_test::one_way(0.0f, 1.0f, 2.0f, 1.0f));
    // 1 cm of the box over the lip: she lands on the ledge
    {
        Rig r(c);
        r.place(-0.215f, 2.0f);
        const std::int32_t n = body_test::until_landed(r, BodyInput{}, 200);
        ST_EXPECT(n > 0);
        ST_EXPECT(r.s.support == 1);
        ST_EXPECT_NEAR(r.s.pos.y, 1.0f, 1e-6);
        for (std::int32_t k = 0; k < 30; ++k) r.step(BodyInput{});
        ST_EXPECT(r.s.phase == BodyPhase::Grounded && r.s.support == 1);
    }
    // the box edge exactly at the lip (no overlap): she passes it and lands on the floor
    {
        Rig r(c);
        r.place(-0.225f, 2.0f);
        body_test::until_landed(r, BodyInput{}, 400);
        ST_EXPECT(r.s.support == 0);
        ST_EXPECT_NEAR(r.s.pos.y, 0.0f, 1e-6);
    }
    // from below she jumps through the one-way ledge and lands on it
    {
        Collision c2 = body_test::flat();
        c2.segments.push_back(body_test::one_way(-2.0f, 0.4f, 2.0f, 0.4f));
        Rig r(c2);
        r.place(0.0f, 0.0f);
        BodyInput in;
        in.jump_pressed = true;
        in.jump_held = true;
        r.step(in);
        in.jump_pressed = false;
        const std::int32_t n = body_test::until_landed(r, in, 200);
        ST_EXPECT(n > 0 && r.s.support == 1);
        ST_EXPECT_NEAR(r.s.pos.y, 0.4f, 1e-6);
    }
}

ST_TEST(body_edge_bad_collision_data_is_reported_and_ignored) {
    Collision c = body_test::flat();
    const float nan = std::nanf("");
    const float inf = float_big * 10.0f;
    c.segments.push_back(body_test::seg(1.0f, 0.5f, 1.0f, 0.5f));      // zero length
    c.segments.push_back(body_test::seg(nan, 0.5f, 3.0f, 0.5f));       // NaN
    c.segments.push_back(body_test::seg(2.0f, 0.3f, 2.0f, inf));       // infinite
    CollisionSegment v = body_test::seg(4.0f, 0.6f, 6.0f, 0.6f);
    v.velocity = Vec2{nan, 0.0f};                                       // NaN velocity: treated as still
    c.segments.push_back(v);
    CollisionBox bad;
    bad.lo = Vec2{5.0f, 5.0f};
    bad.hi = Vec2{4.0f, 4.0f};                                          // inverted
    c.voids.push_back(bad);
    CollisionBox nanbox;
    nanbox.lo = Vec2{nan, -1.0f};
    nanbox.hi = Vec2{8.0f, 1.0f};
    c.voids.push_back(nanbox);
    std::vector<std::string> msgs;
    ST_EXPECT(check_collision(c, msgs) == 6);
    ST_EXPECT(msgs.size() == 6);
    Rig r(c);
    r.place(0.0f, 0.0f);
    ST_EXPECT(r.s.phase == BodyPhase::Grounded);
    Rng rng(7u, 3u);
    for (std::int32_t k = 0; k < 1200; ++k) {
        BodyInput in;
        in.move = rng.range(-1.0f, 1.0f);
        in.jump_pressed = rng.below(20u) == 0u;
        in.jump_held = rng.below(2u) == 0u;
        r.step(in);
        ST_EXPECT(std::isfinite(r.s.pos.x) && std::isfinite(r.s.pos.y));
        ST_EXPECT(r.s.phase != BodyPhase::VoidCut);
    }
    // a NaN stick is read as no stick
    BodyInput nan_in;
    nan_in.move = nan;
    r.step(nan_in);
    ST_EXPECT(std::isfinite(r.s.vel.x));
}

ST_TEST(body_edge_step_up_garden_steps) {
    // three 0.18 m steps are walked up without a jump
    Collision c;
    c.segments.push_back(body_test::seg(-100.0f, 0.0f, 0.0f, 0.0f));
    for (std::int32_t i = 0; i < 3; ++i) {
        const float x = 0.4f * static_cast<float>(i);
        const float y0 = 0.18f * static_cast<float>(i);
        c.segments.push_back(body_test::seg(x, y0, x, y0 + 0.18f));
        c.segments.push_back(body_test::seg(x, y0 + 0.18f, x + 0.4f, y0 + 0.18f));
    }
    c.segments.push_back(body_test::seg(1.2f, 0.54f, 100.0f, 0.54f));
    Rig r(c);
    r.place(-3.0f, 0.0f);
    for (std::int32_t k = 0; k < 200; ++k) {
        r.step(body_test::moving(1.0f));
        ST_EXPECT(r.s.phase == BodyPhase::Grounded);
    }
    ST_EXPECT(r.s.pos.x > 2.0f);
    ST_EXPECT_NEAR(r.s.pos.y, 0.54f, 1e-5);
    // a 0.6 m wall is not a step
    Collision w = body_test::flat();
    w.segments.push_back(body_test::seg(1.0f, 0.0f, 1.0f, 0.6f));
    w.segments.push_back(body_test::seg(1.0f, 0.6f, 1.5f, 0.6f));
    w.segments.push_back(body_test::seg(1.5f, 0.6f, 1.5f, 0.0f));
    Rig r2(w);
    r2.place(-1.0f, 0.0f);
    for (std::int32_t k = 0; k < 120; ++k) r2.step(body_test::moving(1.0f));
    ST_EXPECT_NEAR(r2.s.pos.x, 1.0f - 0.225f, 1e-4);
    ST_EXPECT(r2.s.vel.x == 0.0f);
}

ST_TEST(body_edge_lokum_only_barrier_and_no_vault) {
    Collision c = body_test::flat();
    CollisionSegment gate = body_test::seg(2.0f, 0.0f, 2.0f, 1.0f);
    gate.kind = SegmentKind::Barrier;
    gate.lokum_only = true;  // a dog gate: Lale steps through
    c.segments.push_back(gate);
    CollisionBox nv;
    nv.lo = Vec2{4.0f, -0.1f};
    nv.hi = Vec2{6.0f, 3.0f};
    c.no_vault.push_back(nv);
    Rig r(c);
    r.place(0.0f, 0.0f);
    bool in_nv = false;
    for (std::int32_t k = 0; k < 240; ++k) {
        r.step(body_test::moving(1.0f));
        if (r.s.pos.x > 4.1f && r.s.pos.x < 5.9f) in_nv = in_nv || r.s.in_no_vault;
    }
    ST_EXPECT(r.s.pos.x > 3.0f);
    ST_EXPECT(in_nv);
}

ST_TEST(body_edge_hold_body_buffers_presses_through_hit_stop) {
    Rig r(body_test::flat());
    r.place(0.0f, 0.0f);
    BodyInput in;
    in.jump_pressed = true;
    in.strike_pressed = true;
    const BodyMotion before = r.s;
    for (std::int32_t k = 0; k < 30; ++k) {
        hold_body(r.s, in, r.t);
        in.jump_pressed = false;
        in.strike_pressed = false;
    }
    ST_EXPECT(r.s.pos.x == before.pos.x && r.s.pos.y == before.pos.y);
    ST_EXPECT(r.s.step == before.step);
    ST_EXPECT(jump_buffered(r.s, r.t) && strike_buffered(r.s, r.t));  // 30 frozen steps later
    r.step(BodyInput{});
    ST_EXPECT(r.had(BodyEventKind::TookOff));
    consume_strike_buffer(r.s);
    ST_EXPECT(!strike_buffered(r.s, r.t));
}

ST_TEST(body_edge_footsteps_alternate) {
    Rig r(body_test::flat());
    r.place(0.0f, 0.0f);
    std::int32_t steps = 0;
    std::int32_t last_foot = -1;
    bool alternate = true;
    for (std::int32_t k = 0; k < 240; ++k) {
        r.step(body_test::moving(1.0f));
        const BodyEvent* e = r.find(BodyEventKind::Footstep);
        if (e != nullptr) {
            ++steps;
            if (last_foot >= 0 && static_cast<std::int32_t>(e->detail) == last_foot) alternate = false;
            last_foot = e->detail;
        }
    }
    ST_EXPECT(alternate);
    // about 2 s at up to 3.6 m/s with a 1.25 m stride
    ST_EXPECT(steps >= 4 && steps <= 7);
}

// ---- determinism ----

namespace body_test {

Collision strip() {
    Collision c;
    c.segments.push_back(seg(-20.0f, 0.0f, 10.0f, 0.0f));
    c.segments.push_back(seg(10.0f, 0.0f, 10.0f, 1.2f));
    c.segments.push_back(seg(10.0f, 1.2f, 14.0f, 1.2f));
    c.segments.push_back(seg(14.0f, 1.2f, 14.0f, -1.0f));
    c.segments.push_back(seg(16.4f, -1.0f, 16.4f, 0.0f));
    c.segments.push_back(seg(14.0f, -1.0f, 16.4f, -1.0f));
    c.segments.push_back(seg(16.4f, 0.0f, 30.0f, 0.0f));
    c.segments.push_back(one_way(18.0f, 1.6f, 19.2f, 1.6f));
    c.segments.push_back(seg(22.0f, 2.5f, 26.0f, 2.5f));
    c.segments.push_back(seg(30.0f, 0.0f, 30.0f, 5.0f));
    c.segments.push_back(seg(-20.0f, 0.0f, -20.0f, 5.0f));
    return c;
}

std::string run_trace(std::uint32_t seed, std::int32_t flip_at) {
    Rig r(strip());
    r.place(0.0f, 0.0f);
    Rng rng(seed, 11u);
    std::string trace;
    float move = 0.0f;
    bool held = false;
    for (std::int32_t k = 0; k < 3000; ++k) {
        if (rng.below(30u) == 0u) move = static_cast<float>(static_cast<std::int32_t>(rng.below(3u)) - 1);
        BodyInput in;
        in.move = move;
        in.jump_pressed = rng.below(25u) == 0u;
        if (in.jump_pressed) held = true;
        if (rng.below(12u) == 0u) held = false;
        in.jump_held = held;
        in.down = rng.below(40u) == 0u;
        in.strike_pressed = rng.below(90u) == 0u;
        if (k == flip_at) in.jump_pressed = !in.jump_pressed;
        r.step(in);
        append_body_trace(trace, r.s, in, r.ev);
    }
    append_int(trace, static_cast<std::int64_t>(body_digest(r.s) & 0x7fffffffffffffffull));
    return trace;
}

}  // namespace body_test

ST_TEST(body_determinism_same_input_byte_equal_trace) {
    const std::string a = body_test::run_trace(42u, -1);
    const std::string b = body_test::run_trace(42u, -1);
    ST_EXPECT(a.size() > 100000);
    ST_EXPECT(a == b);
    const std::string c = body_test::run_trace(42u, 1500);
    ST_EXPECT(a != c);
    ST_EXPECT(a.compare(0, 1000, c, 0, 1000) == 0);  // identical before the flip
}

ST_TEST(body_place_on_ground_and_in_air) {
    Rig r(body_test::flat());
    r.place(3.0f, 0.3f);
    ST_EXPECT(r.s.phase == BodyPhase::Grounded);
    ST_EXPECT_NEAR(r.s.pos.y, 0.0f, 1e-6);
    ST_EXPECT_NEAR(r.s.foothold.x, 3.0f, 1e-6);
    r.place(3.0f, 2.0f);
    ST_EXPECT(r.s.phase == BodyPhase::Airborne);
    const std::int32_t n = body_test::until_landed(r, BodyInput{}, 200);
    ST_EXPECT(n > 0 && r.s.phase == BodyPhase::Grounded);
}
