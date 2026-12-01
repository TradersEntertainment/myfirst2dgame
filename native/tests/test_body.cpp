// test_body.cpp - st_body (ACTION.md 2.3 and rule A1): every number of the feel lab brief's phase A
// "Native tests" paragraph as a named test (rule numbers in the names), plus edge cases.
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include "st_body.h"
#include "st_feel.h"
#include "st_json.h"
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

ST_TEST(body_2_3_run_accel_5_steps) {
    // the rework, section 4: 0 -> run speed in 4-5 steps (run_accel_time 0.04 s = 4.8 steps: on step 5)
    Rig r(body_test::flat());
    r.place(0.0f, 0.0f);
    std::int32_t n = 0;
    while (r.s.vel.x < r.t.p.run_speed && n < 100) {
        r.step(body_test::moving(1.0f));
        ++n;
    }
    ST_EXPECT(n >= 4 && n <= 5);
    ST_EXPECT(n == static_cast<std::int32_t>(std::ceil(r.t.p.run_accel_time * 120.0f - 1e-4f)));
    ST_EXPECT_NEAR(r.s.vel.x, 6.0f, 1e-5);  // the run speed (v1.0's, kept by the rework)
}

ST_TEST(body_2_3_stop_4_steps_skid_under_0_05) {
    // the rework, section 4: a stop on release in <= 4 steps over <= 0.05 m
    Rig r(body_test::flat());
    r.place(0.0f, 0.0f);
    r.run_up(60);
    ST_EXPECT_NEAR(r.s.vel.x, r.t.p.run_speed, 1e-5);
    const float x0 = r.s.pos.x;
    std::int32_t n = 0;
    while (r.s.vel.x > 0.0f && n < 100) {
        r.step(BodyInput{});
        ++n;
    }
    ST_EXPECT(n == r.t.p.stop_steps && n <= 4);
    ST_EXPECT_NEAR(r.s.pos.x - x0, r.t.p.stop_skid, 0.002);
    ST_EXPECT(r.s.pos.x - x0 <= 0.05f);
    ST_EXPECT(r.s.vel.x == 0.0f);
    ST_EXPECT(!r.had(BodyEventKind::TurnSkid) && r.s.turn_skid_left == 0);   // a stop is no turn
}

ST_TEST(body_2_2_walk_below_0_6_and_walk_key) {
    Rig r(body_test::flat());
    r.place(0.0f, 0.0f);
    for (std::int32_t i = 0; i < 60; ++i) r.step(body_test::moving(0.5f));
    ST_EXPECT_NEAR(r.s.vel.x, r.t.p.walk_speed, 1e-5);
    BodyInput in = body_test::moving(1.0f);
    in.walk = true;
    for (std::int32_t i = 0; i < 60; ++i) r.step(in);
    ST_EXPECT_NEAR(r.s.vel.x, r.t.p.walk_speed, 1e-5);
    for (std::int32_t i = 0; i < 60; ++i) r.step(body_test::moving(1.0f));
    ST_EXPECT_NEAR(r.s.vel.x, r.t.p.run_speed, 1e-5);
}

ST_TEST(body_2_3_turn_reverse_in_6_steps_bonus_after_the_flip) {
    // the rework, section 4: a full reverse (run speed one way to run speed the other) in <= 6 steps; the bonus acts
    // while input opposes velocity AND after the sign flip until she runs at the new target
    Rig r(body_test::flat());
    r.place(0.0f, 0.0f);
    r.run_up(60);
    const float dv = r.t.run_accel / 120.0f;
    std::int32_t n = 0;
    bool flipped = false;
    while (r.s.vel.x > -r.t.p.run_speed && n < 40) {
        const float before = r.s.vel.x;
        r.step(body_test::moving(-1.0f));
        ++n;
        // every step of the reverse, before and after the flip, moves at the bonus rate (the last one reaches it)
        if (r.s.vel.x > -r.t.p.run_speed) ST_EXPECT_NEAR(before - r.s.vel.x, dv * (1.0f + r.t.p.turn_accel_bonus), 1e-4);
        if (before < 0.0f) flipped = true;
    }
    ST_EXPECT(flipped);
    ST_EXPECT(n <= 6);
    ST_EXPECT(n == static_cast<std::int32_t>(std::ceil(2.0f * r.t.p.run_speed / (dv * (1.0f + r.t.p.turn_accel_bonus)))));
    ST_EXPECT(r.s.turn_dir == 0);   // the reverse is complete
    ST_EXPECT(r.s.facing == -1);
    // a breath-grown run (the most links give +0.9) still reverses in <= 6
    Rig b(body_test::flat());
    b.place(0.0f, 0.0f);
    b.s.run_cap_bonus = run_cap_bonus_for_links(b.t.p, 8);
    b.run_up(60);
    std::int32_t m = 0;
    while (b.s.vel.x > -(b.t.p.run_speed + b.s.run_cap_bonus) && m < 40) {
        b.step(body_test::moving(-1.0f));
        ++m;
    }
    ST_EXPECT(m <= 6);
}

ST_TEST(body_2_3_skid_pose_only_from_full_speed) {
    // the rework, section 4: "no skid pose below full speed" (a turn that begins at run speed may show it, as long as
    // the reverse itself)
    Rig r(body_test::flat());
    r.place(0.0f, 0.0f);
    r.run_up(60);
    r.step(body_test::moving(-1.0f));
    ST_EXPECT(r.had(BodyEventKind::TurnSkid));
    ST_EXPECT(r.s.turn_skid_left == r.t.p.turn_skid_steps && r.t.p.turn_skid_steps <= 6);
    ST_EXPECT(r.s.facing == -1);
    // the same turn begun just under full speed: no skid pose
    Rig q(body_test::flat());
    q.place(0.0f, 0.0f);
    std::int32_t k = 0;
    while (q.s.vel.x < q.t.p.run_speed - 1.3f && k < 20) {
        q.step(body_test::moving(1.0f));
        ++k;
    }
    ST_EXPECT(q.s.vel.x > 4.0f && q.s.vel.x < q.t.p.turn_skid_min_speed);
    bool skid = false;
    for (std::int32_t i = 0; i < 10; ++i) {
        q.step(body_test::moving(-1.0f));
        skid = skid || q.had(BodyEventKind::TurnSkid) || q.s.turn_skid_left > 0;
    }
    ST_EXPECT(!skid);
    // a walk's turn: none either
    Rig w(body_test::flat());
    w.place(0.0f, 0.0f);
    for (std::int32_t i = 0; i < 30; ++i) w.step(body_test::moving(0.5f));
    w.step(body_test::moving(-0.5f));
    ST_EXPECT(!w.had(BodyEventKind::TurnSkid));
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
    ST_EXPECT_NEAR(r.s.vel.x, p.run_speed + 0.9f, 1e-4);  // the run plus the full bonus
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

ST_TEST(body_2_3_running_jump_apex_2_4_hang_5_fall_1_8) {
    Rig r(body_test::flat());
    r.place(0.0f, 0.0f);
    r.run_up(60);
    std::int32_t hang = 0;
    float max_fall = 0.0f;
    const body_test::JumpResult j = body_test::do_jump(
        r, 1.0f, [](std::int32_t) { return true; },
        [&r, &hang, &max_fall](std::int32_t k, BodyInput&) {
            // the steps that run at the hang's gravity (|vy| < hang_speed as the step begins), the take-off excluded
            if (k > 1 && std::fabs(r.s.vel.y) < r.t.p.hang_speed) ++hang;
            max_fall = max_of(max_fall, -r.s.vel.y);
        });
    // the rework, section 4: a full hold ~ 2.4 m; the apex hang <= 5 steps (|vy| < 1.0 m/s at 0.6 x gravity); the
    // fall's gravity >= 1.8 x the rise's; terminal 18 m/s. The apex comes about on jump_apex_steps (the closed form)
    ST_EXPECT_NEAR(j.apex, 2.4f, 0.01);
    ST_EXPECT(std::abs(j.apex_step - r.t.p.jump_apex_steps) <= 1);
    ST_EXPECT(hang >= 1 && hang <= 5);
    ST_EXPECT(r.t.p.hang_speed == 1.0f && r.t.p.hang_gravity_mult == 0.6f);
    ST_EXPECT(r.t.p.fall_gravity >= 1.8f * r.t.g_up);
    ST_EXPECT_NEAR(max_fall, 18.0f, 1e-4);   // it reaches the terminal speed and never passes it
    ST_EXPECT_NEAR(j.landing_speed, r.t.p.terminal_speed, 1e-4);
    // its own ground again: a light landing (the drop rule: hard only deeper than hard_landing_drop below the take-off)
    ST_EXPECT(r.find(BodyEventKind::Landed) != nullptr && r.find(BodyEventKind::Landed)->detail ==
                                                              static_cast<std::uint8_t>(LandingClass::Light));
    ST_EXPECT_NEAR(j.length, r.t.p.run_speed * static_cast<float>(j.landed_step) / 120.0f, 0.02);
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

ST_TEST(body_2_3_standing_jump_apex_2_4) {
    // the rework: "a full hold ~ 2.4 m" standing as running (jump_apex_stand = jump_apex_run)
    Rig r(body_test::flat());
    r.place(0.0f, 0.0f);
    const body_test::JumpResult j = body_test::do_jump(r, 0.0f, [](std::int32_t) { return true; }, body_test::no_extra);
    ST_EXPECT_NEAR(j.apex, 2.4f, 0.01);
    ST_EXPECT_NEAR(j.apex, r.t.p.jump_apex_stand, 0.01);
    ST_EXPECT_NEAR(j.length, 0.0f, 1e-6);
}

ST_TEST(body_2_3_standstill_assist_4_2) {
    // a standing jump with the stick held leaves at standstill_assist_speed (4.2 m/s) and keeps a standing jump's
    // height; v1.0's air control then steers her on toward the run speed
    Rig r(body_test::flat());
    r.place(0.0f, 0.0f);
    const body_test::JumpResult j = body_test::do_jump(r, 1.0f, [](std::int32_t) { return true; }, body_test::no_extra);
    ST_EXPECT_NEAR(j.apex, r.t.p.jump_apex_stand, 0.01);
    ST_EXPECT(j.length > r.t.p.standstill_assist_speed * static_cast<float>(j.landed_step) / 120.0f);
    Rig r2(body_test::flat());
    r2.place(0.0f, 0.0f);
    BodyInput in = body_test::moving(1.0f);
    in.jump_pressed = true;
    in.jump_held = true;
    r2.step(in);
    ST_EXPECT_NEAR(r2.s.takeoff_speed, r2.t.p.standstill_assist_speed, 1e-5);
    ST_EXPECT_NEAR(r2.s.vel.x, r2.t.p.standstill_assist_speed + r2.t.run_accel / 120.0f, 1e-4);
}

ST_TEST(body_A1_4_tap_0_9_released_at_once) {
    // the rework, section 4: a tap (released at once) ~ 0.9 m and the release cut immediate (release_min_steps 1: the
    // first step after the press may cut). Held only on the press step, or not even then: the same 0.9 m.
    for (std::int32_t held = 0; held <= 1; ++held) {
        Rig r(body_test::flat());
        r.place(0.0f, 0.0f);
        const body_test::JumpResult j =
            body_test::do_jump(r, 0.0f, [held](std::int32_t k) { return k <= held; }, body_test::no_extra);
        ST_EXPECT_NEAR(j.apex, 0.9f, 0.01);
        ST_EXPECT_NEAR(j.apex, r.t.p.min_jump_apex, 0.01);
    }
    // held longer, higher; the cut acts on the very step of the release (no minimum hold past the press step)
    float last = 0.0f;
    for (std::int32_t release : {2, 6, 12, 20}) {
        Rig r(body_test::flat());
        r.place(0.0f, 0.0f);
        float apex = 0.0f;
        for (std::int32_t k = 1; k <= 200; ++k) {
            BodyInput in;
            in.jump_pressed = k == 1;
            in.jump_held = k < release;
            r.step(in);
            if (k == release) ST_EXPECT(r.s.cut_active);    // released on step k: cut on step k
            if (k == release - 1) ST_EXPECT(!r.s.cut_active);
            apex = max_of(apex, r.s.pos.y);
            if (r.had(BodyEventKind::Landed)) break;
        }
        ST_EXPECT(apex > last);
        last = apex;
    }
    ST_EXPECT(last < 2.4f);
}

ST_TEST(body_A1_4_running_tap_min_jump_0_9) {
    // The director's decision 1 (2026-11-27): the minimum jump is an outcome for every jump, not only a standing one:
    // a RUNNING jump released at once also peaks at the minimum +- 0.01.
    for (std::int32_t release = 0; release <= 1; ++release) {
        Rig r(body_test::flat());
        r.place(0.0f, 0.0f);
        r.run_up(60);
        ST_EXPECT_NEAR(r.s.vel.x, r.t.p.run_speed, 1e-5);
        const body_test::JumpResult j =
            body_test::do_jump(r, 1.0f, [release](std::int32_t k) { return k <= release; }, body_test::no_extra);
        ST_EXPECT_NEAR(j.apex, r.t.p.min_jump_apex, 0.01);
    }
    // the cut gravity is lerped by the take-off speed as the launch speed is (equal standing and running now: the
    // two apexes are equal, 2.4 m)
    const BodyTuning t = derive_body_tuning(FeelBody{});
    ST_EXPECT(t.g_cut_run >= t.g_cut && t.g_cut > t.g_up);
    ST_EXPECT_NEAR(jump_cut_gravity(t, 0.0f), t.g_cut, 1e-6);
    ST_EXPECT_NEAR(jump_cut_gravity(t, t.p.run_speed), t.g_cut_run, 1e-6);
    ST_EXPECT_NEAR(jump_cut_gravity(t, 9.0f), t.g_cut_run, 1e-6);
    // held, the running jump still reaches 2.4
    Rig h(body_test::flat());
    h.place(0.0f, 0.0f);
    h.run_up(60);
    const body_test::JumpResult full = body_test::do_jump(h, 1.0f, [](std::int32_t) { return true; }, body_test::no_extra);
    ST_EXPECT_NEAR(full.apex, h.t.p.jump_apex_run, 0.01);
}

ST_TEST(body_A1_4_strike_at_10_release_at_12_apex_2_4) {
    // control: the release alone cuts the running jump
    Rig a(body_test::flat());
    a.place(0.0f, 0.0f);
    a.run_up(60);
    const body_test::JumpResult cut = body_test::do_jump(a, 1.0f, [](std::int32_t k) { return k < 12; }, body_test::no_extra);
    ST_EXPECT(cut.apex < 2.0f);  // released at 12 of 35 rise steps it peaks well under 2.4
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
    ST_EXPECT_NEAR(full.apex, 2.4f, 0.01);
    // so does the cap
    Rig c(body_test::flat());
    c.place(0.0f, 0.0f);
    c.run_up(60);
    const body_test::JumpResult capped = body_test::do_jump(
        c, 1.0f, [](std::int32_t k) { return k < 12; }, [](std::int32_t k, BodyInput& in) { in.cap_pressed = k == 10; });
    ST_EXPECT_NEAR(capped.apex, 2.4f, 0.01);
}

ST_TEST(body_ruling_7_combat_only_a_down_strike_locks_the_arc) {
    // Ruling 7: in a combat chapter (BodyMotion::combat, the lab's switch) the arc lock of A1.4 comes only from a down
    // strike in the air (the plant, the pogo); an air slash, an up-slash and the cap keep her variable jump.
    const auto run = [](bool combat, bool down, bool cap) {
        Rig r(body_test::flat());
        r.s.combat = combat;
        r.place(0.0f, 0.0f);
        ST_EXPECT(r.s.combat == combat);   // place_body keeps the caller's switch
        r.run_up(60);
        return body_test::do_jump(r, 1.0f, [](std::int32_t k) { return k < 12; }, [down, cap](std::int32_t k, BodyInput& in) {
            if (cap) {
                in.cap_pressed = k == 10;
            } else {
                in.strike_pressed = k == 10;
                in.down = down && k == 10;
            }
        });
    };
    const float cut = run(true, false, false).apex;      // an air slash in combat: cut as if nothing were pressed
    ST_EXPECT(cut < 2.0f);
    ST_EXPECT(run(true, false, true).apex < 2.0f);       // the cap in combat: cut
    ST_EXPECT_NEAR(run(true, true, false).apex, 2.4f, 0.01);   // a down strike (the pogo / the plant): locked
    ST_EXPECT_NEAR(run(false, false, false).apex, 2.4f, 0.01); // outside combat every strike locks (A1.4 as before)
    ST_EXPECT_NEAR(run(false, false, true).apex, 2.4f, 0.01);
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
    // with the hang, the same launch rises higher than without (the rework's band: x 0.6 below 1.0 m/s; the gain is
    // small by design: no floating)
    const BodyTuning t = derive_body_tuning(FeelBody{});
    FeelBody nh;
    nh.hang_gravity_mult = 1.0f;
    BodyTuning t2 = t;
    t2.p = nh;
    const float vy = 4.0f;
    ST_EXPECT(simulate_arc_rise(t, vy, -1, nullptr) > simulate_arc_rise(t2, vy, -1, nullptr) + 0.002f);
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

ST_TEST(body_2_3_coyote_13_steps_gravity_x0_85_for_2) {
    // the rework, section 4: coyote 13 steps (0.11 s): walk off a 3 m ledge; the jump pressed on airborne step 13 is a
    // coyote jump (a ground jump), on 14 it is not (it is the double jump: far above the ground, the air jump unspent)
    for (std::int32_t press_at = 13; press_at <= 14; ++press_at) {
        Rig r(body_test::ledge(3.0f));
        r.place(-0.5f, 3.0f);
        while (r.s.phase == BodyPhase::Grounded) r.step(body_test::moving(1.0f));
        ST_EXPECT(r.s.arc == ArcKind::WalkOff && r.s.air_steps == 0);
        bool coyote = false;
        bool doubled = false;
        float prev_vy = r.s.vel.y;
        for (std::int32_t k = 1; k <= press_at; ++k) {
            BodyInput in = body_test::moving(1.0f);
            in.jump_pressed = k == press_at;
            in.jump_held = k == press_at;
            r.step(in);
            const BodyEvent* e = r.find(BodyEventKind::TookOff);
            if (e != nullptr && e->detail == static_cast<std::uint8_t>(TakeoffKind::CoyoteJump)) coyote = true;
            if (e != nullptr && e->detail == static_cast<std::uint8_t>(TakeoffKind::DoubleJump)) doubled = true;
            if (press_at == 14 && k < press_at) {
                const float dv = prev_vy - r.s.vel.y;
                const float g = r.t.p.fall_gravity / 120.0f;
                if (k <= r.t.p.coyote_gravity_steps) {
                    ST_EXPECT_NEAR(dv, g * r.t.p.coyote_gravity_mult, 1e-4);   // x0.85 for its first 2 steps
                } else if (std::fabs(prev_vy) < r.t.p.hang_speed) {
                    ST_EXPECT_NEAR(dv, g * r.t.p.hang_gravity_mult, 1e-4);     // then the hang band (x0.6 below 1 m/s)
                } else if (-r.s.vel.y < r.t.p.terminal_speed) {
                    ST_EXPECT_NEAR(dv, g, 1e-4);                               // then the whole fall gravity
                }
            }
            prev_vy = r.s.vel.y;
        }
        ST_EXPECT(r.t.p.coyote_steps == 13);
        ST_EXPECT(coyote == (press_at == 13));
        ST_EXPECT(doubled == (press_at == 14));
    }
}

ST_TEST(body_2_3_jump_buffer_14_steps_through_landing) {
    // the rework, section 4: the jump buffer 14 steps (0.12 s). With the air jump spent (the double jump), a press up to
    // 14 steps before the first ground step is honoured there; 15 is not.
    const auto run = [](std::int32_t age, std::int32_t first_ground_guess) {
        Rig r(body_test::flat());
        r.place(0.0f, 0.0f);
        std::int32_t landed = -1;
        bool jumped_again = false;
        for (std::int32_t k = 1; k <= 400 && !jumped_again; ++k) {
            BodyInput in;
            in.jump_pressed = k == 1 || k == 30 || (first_ground_guess > 0 && k == first_ground_guess - age);
            in.jump_held = k < 60;
            r.step(in);
            if (r.had(BodyEventKind::Landed)) landed = k;
            const BodyEvent* e = r.find(BodyEventKind::TookOff);
            if (landed > 0 && k == landed + 1 && e != nullptr && e->detail == static_cast<std::uint8_t>(TakeoffKind::Jump)) {
                jumped_again = true;
            }
            if (landed > 0 && k > landed + 1) break;
        }
        return std::pair<std::int32_t, bool>(landed, jumped_again);
    };
    const std::int32_t landed = run(0, -1).first;   // a dry run: jump, the double jump on step 30, the landing
    ST_EXPECT(landed > 60);
    for (std::int32_t age = 14; age <= 15; ++age) {
        const auto got = run(age, landed + 1);
        ST_EXPECT(got.first == landed);
        ST_EXPECT(got.second == (age == 14));   // honoured up to 14 steps after the press
    }
}

ST_TEST(body_ruling_8_a_press_near_the_ground_is_a_ground_jump) {
    // Ruling 8: while her air jump is unspent, a press made falling with her feet less than jump_near_ground (0.35 m)
    // above the ground she will land on becomes a buffered ground jump, not the double jump. A walk off a 2 m ledge.
    const auto press_above = [](float above, bool& doubled, bool& ground_jump) {
        Rig r(body_test::ledge(2.0f));
        r.place(-0.5f, 2.0f);
        while (r.s.phase == BodyPhase::Grounded) r.step(body_test::moving(1.0f));
        doubled = false;
        ground_jump = false;
        bool pressed = false;
        bool landed = false;
        for (std::int32_t k = 0; k < 200; ++k) {
            BodyInput in = body_test::moving(0.0f);
            // press on the first step whose start finds her feet within `above` of the floor (falling, past coyote time)
            if (!pressed && r.s.air_steps > r.t.p.coyote_steps && r.s.vel.y < 0.0f && r.s.pos.y <= above) {
                in.jump_pressed = true;
                pressed = true;
            }
            in.jump_held = pressed;
            r.step(in);
            const BodyEvent* e = r.find(BodyEventKind::TookOff);
            if (e != nullptr && e->detail == static_cast<std::uint8_t>(TakeoffKind::DoubleJump)) doubled = true;
            if (landed && e != nullptr && e->detail == static_cast<std::uint8_t>(TakeoffKind::Jump)) ground_jump = true;
            landed = landed || r.had(BodyEventKind::Landed);
            if (ground_jump || doubled) break;
        }
        return pressed;
    };
    bool doubled = false;
    bool ground = false;
    ST_EXPECT(press_above(0.30f, doubled, ground));
    ST_EXPECT(!doubled && ground);   // 0.30 m above: it waits, and she jumps from the ground on landing
    ST_EXPECT(press_above(0.60f, doubled, ground));
    ST_EXPECT(doubled && !ground);   // 0.60 m above: the double jump at once
    // with the rule off (0), the near press is the double jump too
    Rig r(body_test::ledge(2.0f));
    FeelBody off;
    off.jump_near_ground = 0.0f;
    r.t = derive_body_tuning(off);
    r.place(-0.5f, 2.0f);
    while (r.s.phase == BodyPhase::Grounded) r.step(body_test::moving(1.0f));
    bool d2 = false;
    for (std::int32_t k = 0; k < 200 && !d2; ++k) {
        BodyInput in;
        in.jump_pressed = r.s.air_steps > r.t.p.coyote_steps && r.s.vel.y < 0.0f && r.s.pos.y <= 0.30f && !r.s.jump_buffer_ground;
        r.step(in);
        const BodyEvent* e = r.find(BodyEventKind::TookOff);
        d2 = e != nullptr && e->detail == static_cast<std::uint8_t>(TakeoffKind::DoubleJump);
        if (r.had(BodyEventKind::Landed)) break;
    }
    ST_EXPECT(d2);
    // rising (not falling) near the ground it is the double jump (a jump's first steps: past air step 3)
    Rig q(body_test::flat());
    q.place(0.0f, 0.0f);
    bool d3 = false;
    for (std::int32_t k = 1; k <= 8; ++k) {
        BodyInput in;
        in.jump_pressed = k == 1 || k == 5;
        in.jump_held = true;
        q.step(in);
        const BodyEvent* e = q.find(BodyEventKind::TookOff);
        if (k == 5) d3 = e != nullptr && e->detail == static_cast<std::uint8_t>(TakeoffKind::DoubleJump);
    }
    ST_EXPECT(d3);
}

ST_TEST(body_2_3_corner_correction_up_to_0_20) {
    // a ceiling whose end overlaps the head by 0.125 m: nudged aside, the jump continues
    const float hw = 0.5f * FeelBody{}.box_width;
    Collision c = body_test::flat();
    c.segments.push_back(body_test::seg(-5.0f, 2.2f, 0.1f, 2.2f));
    Rig r(c);
    r.place(0.1f - 0.125f + hw, 0.0f);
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
    ST_EXPECT(top > 2.0f);   // the full jump goes on past the ceiling's end
    ST_EXPECT(r.s.pos.x - hw >= 0.1f);
    // overlapping by 0.30 m (> 0.20): a head bump instead
    Rig r2(c);
    r2.place(0.1f - 0.30f + hw, 0.0f);
    bool bumped = false;
    for (std::int32_t k = 1; k <= 80; ++k) {
        BodyInput in;
        in.jump_pressed = k == 1;
        in.jump_held = true;
        r2.step(in);
        if (r2.had(BodyEventKind::HeadBump)) bumped = true;
        ST_EXPECT(!r2.had(BodyEventKind::CornerCorrected));
        ST_EXPECT(r2.s.pos.y + r2.t.p.box_height <= 2.2f + 1e-4f);
    }
    ST_EXPECT(bumped);
}

ST_TEST(body_2_3_ceiling_grace_6_steps) {
    Collision c = body_test::flat();
    const float ceiling = FeelBody{}.box_height + 0.3f;
    c.segments.push_back(body_test::seg(-5.0f, ceiling, 5.0f, ceiling));  // 0.30 m above her head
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

// A ledge of height h (1.2 m by default): ground to x = 10 at 0, a wall at x = 10, the ledge top from 10 to 30 at h.
Collision mantle_wall(float h = 1.2f) {
    Collision c;
    c.segments.push_back(seg(-100.0f, 0.0f, 10.0f, 0.0f));
    c.segments.push_back(seg(10.0f, 0.0f, 10.0f, h));
    c.segments.push_back(seg(10.0f, h, 30.0f, h));
    return c;
}

// Airborne at rest beside the wall with the feet `below` under the lip after one step of gravity.
void hang_beside_wall(Rig& r, float below_at_start) {
    r.place(10.0f - 0.5f * r.t.p.box_width - 0.01f, 1.2f - below_at_start);
    r.s.vel = Vec2{};
}

}  // namespace body_test

ST_TEST(body_2_3_mantle_0_30_below_lip_18_steps_cancel_from_8) {
    // one step of gravity from rest lowers her fall_gravity x hang_gravity_mult / 120^2 (107 x 0.6: 4.5 mm): a start
    // 0.5 mm inside the reach after that step mantles, 0.5 mm outside it falls
    const FeelBody p;
    const float step_drop = p.fall_gravity * p.hang_gravity_mult / (120.0f * 120.0f);
    {
        Rig r(body_test::mantle_wall());
        body_test::hang_beside_wall(r, p.mantle_reach_below - step_drop - 0.0005f);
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
        ST_EXPECT(steps == p.mantle_steps);
        ST_EXPECT(r.s.phase == BodyPhase::Grounded);
        ST_EXPECT_NEAR(r.s.pos.y, 1.2f, 1e-5);
        ST_EXPECT(r.s.pos.x > 10.0f + 0.5f * p.box_width);
    }
    {
        Rig r(body_test::mantle_wall());
        body_test::hang_beside_wall(r, p.mantle_reach_below - step_drop + 0.0005f);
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
    // jump-cancel: pressed on mantle step 7 it waits in the buffer and fires on step 8; pressed on step 1 too (the
    // buffer, 14 steps, outlasts the wait)
    for (std::int32_t press = 1; press <= p.mantle_cancel_steps - 1; press += p.mantle_cancel_steps - 2) {
        Rig r(body_test::mantle_wall());
        body_test::hang_beside_wall(r, 0.2f);
        r.step(body_test::moving(1.0f));
        ST_EXPECT(r.s.phase == BodyPhase::Mantle);
        std::int32_t took_off_at = -1;
        for (std::int32_t k = 1; k <= p.mantle_steps && took_off_at < 0; ++k) {
            BodyInput in = body_test::moving(1.0f);
            in.jump_pressed = k == press;
            in.jump_held = k >= press;
            r.step(in);
            if (r.had(BodyEventKind::TookOff)) took_off_at = k;
        }
        ST_EXPECT(took_off_at == p.mantle_cancel_steps);
        ST_EXPECT(r.s.phase == BodyPhase::Airborne);
    }
    // pressed after the cancel step it fires on its own step
    {
        Rig r(body_test::mantle_wall());
        body_test::hang_beside_wall(r, 0.2f);
        r.step(body_test::moving(1.0f));
        std::int32_t took_off_at = -1;
        for (std::int32_t k = 1; k <= p.mantle_steps && took_off_at < 0; ++k) {
            BodyInput in = body_test::moving(1.0f);
            in.jump_pressed = k == 12;
            in.jump_held = k >= 12;
            r.step(in);
            if (r.had(BodyEventKind::TookOff)) took_off_at = k;
        }
        ST_EXPECT(took_off_at == 12);
    }
}

ST_TEST(body_2_3_mantle_from_a_running_jump_at_a_2_6_ledge) {
    // a ledge just above the full jump: a running jump (apex 2.4) misses its 2.6 m lip by 0.2 m and mantles
    Rig r(body_test::mantle_wall(2.6f));
    r.place(4.0f, 0.0f);
    bool mantled = false;
    bool jumped = false;
    for (std::int32_t k = 0; k < 400 && !mantled; ++k) {
        BodyInput in = body_test::moving(1.0f);
        if (!jumped && r.s.pos.x > 10.0f - 0.5f * r.t.p.box_width - 1.6f) {
            in.jump_pressed = true;
            jumped = true;
        }
        in.jump_held = jumped;
        r.step(in);
        mantled = r.had(BodyEventKind::Mantled);
    }
    ST_EXPECT(mantled);
    for (std::int32_t k = 0; k < 60; ++k) r.step(body_test::moving(1.0f));
    ST_EXPECT(body_grounded(r.s) && std::fabs(r.s.pos.y - 2.6f) < 1e-4f);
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

ST_TEST(body_2_3_landing_light_from_her_own_jump_height) {
    // the rework: a walk off a ledge as high as her full jump (2.4 m) lands at the terminal 18 m/s and still light (the
    // drop rule: hard only deeper than hard_landing_drop 2.5 m below the ground she left); light recovery is 0 steps
    Rig r(body_test::ledge(2.4f));
    r.place(-0.3f, 2.4f);
    const body_test::Landing l = body_test::drop_from(r, 0.3f, 0);
    ST_EXPECT(l.landed && l.cls == LandingClass::Light);
    ST_EXPECT_NEAR(l.speed, r.t.p.terminal_speed, 1e-4);
    ST_EXPECT(l.speed >= r.t.p.hard_landing_speed);   // fast enough: only the depth makes it light
    ST_EXPECT(r.s.recovery_left == r.t.p.light_recovery_steps && r.s.recovery_left == 0);
    // a full jump and a full double jump back onto their own ground: light (v1.0 landed the double jump hard)
    for (std::int32_t dbl = 0; dbl <= 1; ++dbl) {
        Rig q(body_test::flat());
        q.place(0.0f, 0.0f);
        LandingClass cls = LandingClass::Roll;
        float top = 0.0f;
        for (std::int32_t k = 1; k < 400; ++k) {
            BodyInput in;
            in.jump_pressed = k == 1 || (dbl == 1 && k == 34);
            in.jump_held = true;
            q.step(in);
            top = max_of(top, q.s.pos.y);
            const BodyEvent* e = q.find(BodyEventKind::Landed);
            if (e != nullptr) {
                cls = static_cast<LandingClass>(e->detail);
                break;
            }
        }
        ST_EXPECT(cls == LandingClass::Light);
        ST_EXPECT(top > (dbl == 1 ? 3.9f : 2.39f));
    }
}

ST_TEST(body_2_3_light_up_to_2_4_hard_from_2_6_recovery_5) {
    {
        Rig r(body_test::ledge(2.45f));
        r.place(-0.3f, 2.45f);
        const body_test::Landing l = body_test::drop_from(r, 0.3f, 0);
        ST_EXPECT(l.landed && l.cls == LandingClass::Light);  // under hard_landing_drop: light
    }
    Rig r(body_test::ledge(2.6f));
    r.place(-0.3f, 2.6f);
    const body_test::Landing l = body_test::drop_from(r, 0.3f, 0);
    ST_EXPECT(l.landed && l.cls == LandingClass::Hard);
    ST_EXPECT(l.speed >= r.t.p.hard_landing_speed);
    ST_EXPECT(r.s.recovery_left == r.t.p.hard_recovery_steps && r.s.recovery_left == 5);
    std::int32_t n = 0;
    float prev_vx = r.s.vel.x;
    ST_EXPECT(prev_vx > 0.5f);
    while (r.s.recovery_left > 0 && n < 50) {
        r.step(body_test::moving(1.0f));  // input waits during a hard recovery: she only brakes
        ++n;
        ST_EXPECT(r.s.vel.x <= prev_vx);
        prev_vx = r.s.vel.x;
    }
    ST_EXPECT(n == 5);
    r.step(body_test::moving(1.0f));
    ST_EXPECT(r.s.vel.x > 0.0f);  // then she runs again
    // hard_landing_drop 0: the speed rule alone (pass J, v1.0): the 2.45 m walk-off is hard too
    Rig s(body_test::ledge(2.45f));
    FeelBody old;
    old.hard_landing_drop = 0.0f;
    s.t = derive_body_tuning(old);
    s.place(-0.3f, 2.45f);
    ST_EXPECT(body_test::drop_from(s, 0.3f, 0).cls == LandingClass::Hard);
}

ST_TEST(body_2_3_roll_from_2_6_forward_2_6_steps_24_cancel_from_1) {
    Rig r(body_test::ledge(2.6f));
    r.place(-3.0f, 2.6f);
    const body_test::Landing l = body_test::drop_from(r, 1.0f, 200);
    ST_EXPECT(l.landed && l.cls == LandingClass::Roll);
    ST_EXPECT(r.had(BodyEventKind::Rolled));
    ST_EXPECT(r.s.phase == BodyPhase::Roll);
    const float keep = r.t.p.run_speed * r.t.p.roll_speed_keep;
    ST_EXPECT_NEAR(r.s.vel.x, keep, 1e-4);  // 95 % of the run speed kept
    std::int32_t n = 0;
    bool ended = false;
    while (!ended && n < 100) {
        r.step(body_test::moving(1.0f));
        ++n;
        ended = r.had(BodyEventKind::RollEnded);
        if (!ended) ST_EXPECT_NEAR(r.s.vel.x, keep, 1e-4);
    }
    ST_EXPECT(n == r.t.p.roll_steps && n == 24);
    // the rework: a jump cancels the roll from its first step (roll_cancel_steps 1)
    for (std::int32_t press = 1; press <= 2; ++press) {
        Rig q(body_test::ledge(2.6f));
        q.place(-3.0f, 2.6f);
        const body_test::Landing lq = body_test::drop_from(q, 1.0f, 200);
        ST_EXPECT(lq.cls == LandingClass::Roll);
        std::int32_t took = -1;
        for (std::int32_t k = 1; k <= 24 && took < 0; ++k) {
            BodyInput in = body_test::moving(1.0f);
            in.jump_pressed = k == press;
            in.jump_held = k >= press;
            q.step(in);
            if (q.had(BodyEventKind::TookOff)) took = k;
        }
        ST_EXPECT(took == press);
        ST_EXPECT(q.had(BodyEventKind::RollEnded));
    }
}

ST_TEST(body_2_3_roll_needs_stick_forward_and_2_6) {
    // stick forward but at walk speed (the walk key): hard, not a roll. v1.0's air control would steer a walk-off up to
    // the run speed in the air, so the take-off speed is kept here (air_control 0): the roll reads the landing's speed
    Rig r(body_test::ledge(2.6f));
    FeelBody still_air;
    still_air.air_control = 0.0f;
    r.t = derive_body_tuning(still_air);
    r.place(-1.0f, 2.6f);
    body_test::Landing l;
    for (std::int32_t k = 0; k < 600 && !l.landed; ++k) {
        BodyInput in = body_test::moving(1.0f);
        in.walk = true;
        r.step(in);
        const BodyEvent* e = r.find(BodyEventKind::Landed);
        if (e != nullptr) {
            l.landed = true;
            l.cls = static_cast<LandingClass>(e->detail);
        }
    }
    ST_EXPECT(l.landed && l.cls == LandingClass::Hard);
    // running but the stick released in the air: hard
    Rig r2(body_test::ledge(2.6f));
    r2.place(-3.0f, 2.6f);
    for (std::int32_t i = 0; i < 200 && r2.s.phase == BodyPhase::Grounded; ++i) r2.step(body_test::moving(1.0f));
    const body_test::Landing l2 = body_test::drop_from(r2, 0.0f, 0);
    ST_EXPECT(l2.landed && l2.cls == LandingClass::Hard);
}

ST_TEST(body_2_3_roll_boundary_2_6_m_s_ground_speed) {
    // 2.3: a roll needs ground speed >= 2.6 m/s; 2.59 is hard, 2.60 rolls (run off the 2.6 m ledge; air control off so
    // the run speed is the landing's: v1.0's air_min_cap would carry either to 5.6 m/s in the air)
    const float speeds[2] = {2.59f, 2.60f};
    const LandingClass want[2] = {LandingClass::Hard, LandingClass::Roll};
    for (std::int32_t i = 0; i < 2; ++i) {
        Rig r(body_test::ledge(2.6f));
        FeelBody fb;
        fb.run_speed = speeds[i];
        fb.air_control = 0.0f;
        r.t = derive_body_tuning(fb);
        r.place(-3.0f, 2.6f);
        const body_test::Landing l = body_test::drop_from(r, 1.0f, 0);
        ST_EXPECT(l.landed && l.cls == want[i]);
    }
}

ST_TEST(body_2_3_pelvis_drop_range) {
    // ruling 3: the pelvis drop is her body's, 0.78 x pass J's 0.05 .. 0.25 m
    const FeelBody p;
    ST_EXPECT_NEAR(landing_pelvis_drop(p, 0.0f), 0.039f, 1e-6);
    ST_EXPECT_NEAR(landing_pelvis_drop(p, p.terminal_speed), 0.195f, 1e-6);  // full drop at terminal speed
    ST_EXPECT_NEAR(landing_pelvis_drop(p, 50.0f), 0.195f, 1e-6);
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
        ST_EXPECT_NEAR(r.s.vel.x, r.t.p.run_speed, 1e-6);
    }
    r.step(down);
    ST_EXPECT(r.s.vel.x < r.t.p.run_speed);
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
            ST_EXPECT_NEAR(r.s.takeoff_speed, 2.0f, 1e-5);  // its velocity added 0.10 s after it stopped
        } else {
            ST_EXPECT_NEAR(r.s.takeoff_speed, 0.0f, 1e-6);
        }
    }
}

// ---- edge cases the brief does not list ----

ST_TEST(body_edge_jump_pressed_before_the_landing_cancels_the_roll_at_once) {
    // the rework: a jump buffered into a roll's landing fires on the roll's first step
    Rig r(body_test::ledge(2.6f));
    r.place(-3.0f, 2.6f);
    for (std::int32_t i = 0; i < 200 && r.s.phase == BodyPhase::Grounded; ++i) r.step(body_test::moving(1.0f));
    std::int32_t landed = -1;
    std::int32_t took = -1;
    bool late = false;
    for (std::int32_t k = 1; k <= 300 && took < 0; ++k) {
        BodyInput in = body_test::moving(1.0f);
        in.jump_held = true;
        // the double jump past coyote time, high above the floor (the drop stays 2.6 m below the ledge she left)
        in.jump_pressed = k == r.t.p.coyote_steps + 1;
        if (!late && r.s.air_jumps_left == 0 && r.s.vel.y < 0.0f && r.s.pos.y < 1.0f) {
            in.jump_pressed = true;   // a late press while falling: the air jump spent, it waits for the ground
            late = true;
        }
        r.step(in);
        if (r.had(BodyEventKind::Landed)) {
            landed = k;
            ST_EXPECT(r.s.phase == BodyPhase::Roll);
        }
        if (landed > 0 && k > landed && r.had(BodyEventKind::TookOff)) took = k;
    }
    ST_EXPECT(late && landed > 0 && took == landed + 1);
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
    ST_EXPECT(world_vx > r.t.p.run_speed + 1.9f);  // her run plus the cart's speed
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
    const float head = FeelBody{}.box_height;
    c.segments.push_back(body_test::seg(-5.0f, head, 5.0f, head));  // exactly at her head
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
    // 2.3 step_up: garden steps under a ceiling 0.10 m above her head. The 0.18 m step would put her head 0.08 m
    // into it, so the step blocks her like a wall; walking, then jumping, the head never passes the ceiling.
    const FeelBody p;
    const float ceiling = p.box_height + 0.10f;
    Collision c;
    c.segments.push_back(body_test::seg(-5.0f, 0.0f, 1.0f, 0.0f));
    c.segments.push_back(body_test::seg(1.0f, 0.0f, 1.0f, 0.18f));
    c.segments.push_back(body_test::seg(1.0f, 0.18f, 9.0f, 0.18f));
    c.segments.push_back(body_test::seg(0.5f, ceiling, 9.0f, ceiling));
    Rig r(c);
    r.place(0.0f, 0.0f);
    float head = 0.0f;
    for (std::int32_t k = 0; k < 240; ++k) {
        r.step(body_test::moving(1.0f));
        head = max_of(head, r.s.pos.y + r.t.p.box_height);
    }
    ST_EXPECT(head <= ceiling + 1e-4f);
    ST_EXPECT(r.s.pos.y == 0.0f && r.s.pos.x < 1.0f - 0.5f * p.box_width + 1e-3f);
    BodyInput j = body_test::moving(1.0f);
    j.jump_pressed = true;
    j.jump_held = true;
    for (std::int32_t k = 0; k < 120; ++k) {
        r.step(j);
        j.jump_pressed = false;
        head = max_of(head, r.s.pos.y + r.t.p.box_height);
    }
    ST_EXPECT(head <= ceiling + 1e-4f);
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
    // A ceiling the box top already overlaps (placed with the head 1 cm into a ceiling 1 cm under her head) is a
    // hit at t = 0: a jump bumps on its first step and the head never rises through it.
    const float low = FeelBody{}.box_height - 0.01f;
    Collision c;
    c.segments.push_back(body_test::seg(-500.0f, 0.0f, 500.0f, 0.0f));
    c.segments.push_back(body_test::seg(-5.0f, low, 5.0f, low));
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
    ST_EXPECT(head <= FeelBody{}.box_height + 1e-4f);
    ST_EXPECT(r.s.phase == BodyPhase::Grounded);
}

ST_TEST(body_edge_landing_exactly_on_a_one_way_lip) {
    Collision c = body_test::flat();
    c.segments.push_back(body_test::one_way(0.0f, 1.0f, 2.0f, 1.0f));
    const float hw = 0.5f * FeelBody{}.box_width;
    // 1 cm of the box over the lip: she lands on the ledge
    {
        Rig r(c);
        r.place(-hw + 0.01f, 2.0f);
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
        r.place(-hw, 2.0f);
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
    ST_EXPECT_NEAR(r2.s.pos.x, 1.0f - 0.5f * r2.t.p.box_width, 1e-4);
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
    // 2 s at the run speed (6 m/s after 5 steps) with her 0.975 m run stride (ruling 3: 0.78 x 1.25): about 12
    const float run = 2.0f * r.t.p.run_speed / r.t.p.footstep_run_stride;
    ST_EXPECT(static_cast<float>(steps) >= run - 2.0f && static_cast<float>(steps) <= run + 1.0f);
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

// ---- the rework of 2026-12-01: the dash (ruling 6) and the combat seam ----

namespace body_test {

BodyInput dash(float move = 0.0f) {
    BodyInput in;
    in.move = move;
    in.dash_pressed = true;
    return in;
}

// A jump to its apex region (held), then idle: returns the steps run.
std::int32_t jump_to(Rig& r, std::int32_t steps) {
    for (std::int32_t k = 1; k <= steps; ++k) {
        BodyInput in;
        in.jump_pressed = k == 1;
        in.jump_held = true;
        r.step(in);
    }
    return steps;
}

}  // namespace body_test

ST_TEST(body_ruling_6_dash_15_steps_at_18_ends_at_run_speed) {
    Rig r(body_test::flat());
    r.place(0.0f, 0.0f);
    const FeelBody& p = r.t.p;
    ST_EXPECT(p.dash_steps == 15 && p.dash_speed == 18.0f && p.dash_cooldown_steps == 50 && p.max_air_dashes == 1);
    r.step(body_test::dash());   // the press step is the dash's step 1: it moves on it (as a jump)
    ST_EXPECT(r.had(BodyEventKind::Dashed) && r.find(BodyEventKind::Dashed)->detail == 0);
    ST_EXPECT(r.s.phase == BodyPhase::Dash && body_dashing(r.s) && body_grounded(r.s));
    ST_EXPECT_NEAR(r.s.vel.x, p.dash_speed, 1e-6);
    ST_EXPECT(r.s.dash_cooldown_left == p.dash_cooldown_steps);
    std::int32_t steps = 1;
    while (r.s.phase == BodyPhase::Dash && steps < 100) {
        r.step(BodyInput{});
        ++steps;
        ST_EXPECT(r.s.pos.y == 0.0f);
    }
    ST_EXPECT(steps == p.dash_steps);
    ST_EXPECT(r.had(BodyEventKind::DashEnded) && r.find(BodyEventKind::DashEnded)->detail == 0);
    ST_EXPECT_NEAR(r.s.pos.x, p.dash_speed * static_cast<float>(p.dash_steps) / 120.0f, 1e-4);   // 2.25 m
    ST_EXPECT(r.s.phase == BodyPhase::Grounded);
    ST_EXPECT_NEAR(r.s.vel.x, p.run_speed, 1e-6);   // "ends at run speed"
    // toward the stick when it is held (her facing otherwise)
    Rig q(body_test::flat());
    q.place(0.0f, 0.0f);
    q.step(body_test::dash(-1.0f));
    ST_EXPECT(q.s.dash_dir == -1 && q.s.facing == -1 && q.s.vel.x == -p.dash_speed);
}

ST_TEST(body_ruling_6_air_dash_no_gravity_one_until_a_landing_or_a_bounce) {
    FeelBody quick;
    quick.dash_cooldown_steps = 0;   // the air count alone (the cooldown has its own test)
    Rig r(body_test::flat());
    r.t = derive_body_tuning(quick);
    r.place(0.0f, 0.0f);
    body_test::jump_to(r, 20);
    const float y0 = r.s.pos.y;
    r.step(body_test::dash(1.0f));
    ST_EXPECT(r.had(BodyEventKind::Dashed) && r.find(BodyEventKind::Dashed)->detail == 1);
    ST_EXPECT(r.s.air_dashes_used == 1 && !body_grounded(r.s));
    for (std::int32_t k = 1; k < r.t.p.dash_steps; ++k) {
        r.step(BodyInput{});
        ST_EXPECT(r.s.vel.y == 0.0f);
        ST_EXPECT_NEAR(r.s.pos.y, y0, 1e-6);   // no gravity during it
    }
    ST_EXPECT(r.s.phase == BodyPhase::Airborne && r.s.arc == ArcKind::Fixed);
    ST_EXPECT_NEAR(r.s.vel.x, r.t.p.run_speed, 1e-6);
    // a second press in the same stretch: refused (one in the air)
    r.step(body_test::dash(1.0f));
    ST_EXPECT(!r.had(BodyEventKind::Dashed) && r.s.phase == BodyPhase::Airborne);
    ST_EXPECT(!body_can_dash(r.s, r.t));
    // a bounce gives it back (launch_body: the pogo, Lokum's shell)
    r.ev.clear();
    launch_body(r.s, r.t, 1.25f, 0.0f, r.ev);
    ST_EXPECT(r.s.air_dashes_used == 0 && body_can_dash(r.s, r.t));
    r.step(body_test::dash(1.0f));
    ST_EXPECT(r.had(BodyEventKind::Dashed));
    // and so does a landing
    for (std::int32_t k = 0; k < 400 && !body_grounded(r.s); ++k) r.step(BodyInput{});
    ST_EXPECT(body_grounded(r.s) && r.s.air_dashes_used == 0);
}

ST_TEST(body_ruling_6_dash_cooldown_50_steps_from_its_start) {
    Rig r(body_test::flat());
    r.place(0.0f, 0.0f);
    std::int32_t first = -1;
    std::int32_t second = -1;
    for (std::int32_t k = 1; k <= 120 && second < 0; ++k) {
        r.step(body_test::dash(1.0f));   // pressed on every step
        if (r.had(BodyEventKind::Dashed)) {
            if (first < 0) {
                first = k;
            } else {
                second = k;
            }
        }
    }
    ST_EXPECT(first == 1);
    ST_EXPECT(second - first == r.t.p.dash_cooldown_steps);
    // a press a few steps before the cooldown ends waits in the dash buffer and fires the step it ends
    Rig q(body_test::flat());
    q.place(0.0f, 0.0f);
    q.step(body_test::dash(1.0f));
    std::int32_t fired = -1;
    for (std::int32_t k = 2; k <= 80 && fired < 0; ++k) {
        BodyInput in;
        in.dash_pressed = k == 1 + q.t.p.dash_cooldown_steps - 5;
        q.step(in);
        if (q.had(BodyEventKind::Dashed)) fired = k;
    }
    ST_EXPECT(fired == 1 + q.t.p.dash_cooldown_steps);
}

ST_TEST(body_ruling_6_dash_cancels_a_landing_recovery_and_a_roll_from_their_first_step) {
    // a hard landing (2.6 m below the ledge she left): the first recovery step dashes
    Rig r(body_test::ledge(2.6f));
    r.place(-0.3f, 2.6f);
    const body_test::Landing l = body_test::drop_from(r, 0.3f, 0);
    ST_EXPECT(l.cls == LandingClass::Hard && r.s.recovery_left == r.t.p.hard_recovery_steps);
    r.step(body_test::dash(1.0f));
    ST_EXPECT(r.had(BodyEventKind::Dashed) && r.s.recovery_left == 0 && r.s.phase == BodyPhase::Dash);
    // a roll: dashed out of on its first step
    Rig q(body_test::ledge(2.6f));
    q.place(-3.0f, 2.6f);
    ST_EXPECT(body_test::drop_from(q, 1.0f, 200).cls == LandingClass::Roll);
    q.step(body_test::dash(1.0f));
    ST_EXPECT(q.had(BodyEventKind::Dashed) && q.had(BodyEventKind::RollEnded) && q.s.phase == BodyPhase::Dash);
    // a jump cancels the hard recovery from its first step as well
    Rig j(body_test::ledge(2.6f));
    j.place(-0.3f, 2.6f);
    body_test::drop_from(j, 0.3f, 0);
    BodyInput in;
    in.jump_pressed = true;
    in.jump_held = true;
    j.step(in);
    ST_EXPECT(j.had(BodyEventKind::TookOff) && j.s.phase == BodyPhase::Airborne);
}

ST_TEST(body_ruling_6_dash_a_wall_ends_it_an_edge_does_not) {
    Collision c = body_test::flat();
    c.segments.push_back(body_test::seg(1.0f, 0.0f, 1.0f, 3.0f));
    Rig r(c);
    r.place(0.0f, 0.0f);
    r.step(body_test::dash(1.0f));
    bool ended_by_wall = false;
    for (std::int32_t k = 0; k < 20 && r.s.phase == BodyPhase::Dash; ++k) {
        r.step(BodyInput{});
        const BodyEvent* e = r.find(BodyEventKind::DashEnded);
        ended_by_wall = ended_by_wall || (e != nullptr && e->detail == 1);
    }
    const BodyEvent* e0 = r.find(BodyEventKind::DashEnded);
    ended_by_wall = ended_by_wall || (e0 != nullptr && e0->detail == 1);
    ST_EXPECT(ended_by_wall);
    ST_EXPECT_NEAR(r.s.pos.x, 1.0f - 0.5f * r.t.p.box_width, 1e-4);
    ST_EXPECT(r.s.vel.x == 0.0f && r.s.phase == BodyPhase::Grounded);
    // off a ledge she goes on straight at its height until the dash ends, then falls (coyote time from the edge)
    Rig q(body_test::ledge(2.0f));
    q.place(-0.5f, 2.0f);
    q.step(body_test::dash(1.0f));
    bool walked_off = false;
    while (q.s.phase == BodyPhase::Dash) {
        q.step(BodyInput{});
        ST_EXPECT_NEAR(q.s.pos.y, 2.0f, 1e-6);
        const BodyEvent* e = q.find(BodyEventKind::TookOff);
        walked_off = walked_off || (e != nullptr && e->detail == static_cast<std::uint8_t>(TakeoffKind::WalkOff));
    }
    ST_EXPECT(walked_off && q.s.phase == BodyPhase::Airborne && q.s.arc == ArcKind::WalkOff);
    q.step(BodyInput{});
    ST_EXPECT(q.s.pos.y < 2.0f);
}

ST_TEST(body_combat_lock_control_holds_the_stick_and_the_presses) {
    Rig r(body_test::flat());
    r.place(0.0f, 0.0f);
    r.run_up(60);
    lock_body_control(r.s, 30);
    ST_EXPECT(body_control_locked(r.s));
    std::int32_t took = -1;
    for (std::int32_t k = 1; k <= 40 && took < 0; ++k) {
        BodyInput in = body_test::moving(1.0f);
        in.jump_pressed = k == 20;    // pressed 10 steps before the lock ends: it waits and fires when it ends
        in.jump_held = true;
        in.dash_pressed = k == 15;    // refused while locked; its buffer (8 steps) runs out before the lock ends
        r.step(in);
        if (k <= 30) {
            ST_EXPECT(r.s.control_locked);
            ST_EXPECT(!r.had(BodyEventKind::Dashed));
            ST_EXPECT(!strike_buffered(r.s, r.t));
        }
        if (k == 10) ST_EXPECT(r.s.vel.x == 0.0f);   // the stick is ignored: the stop curve brought her to rest
        if (r.had(BodyEventKind::TookOff)) took = k;
    }
    ST_EXPECT(took == 31);
    ST_EXPECT(!r.s.control_locked && !body_control_locked(r.s));
    // a strike press waits in the strike buffer through the lock too
    Rig s(body_test::flat());
    s.place(0.0f, 0.0f);
    lock_body_control(s.s, 5);
    BodyInput st;
    st.strike_pressed = true;
    s.step(st);
    ST_EXPECT(!strike_buffered(s.s, s.t));
    for (std::int32_t k = 0; k < 4; ++k) s.step(BodyInput{});
    ST_EXPECT(!strike_buffered(s.s, s.t));
    s.step(BodyInput{});
    ST_EXPECT(strike_buffered(s.s, s.t));
}

ST_TEST(body_combat_impulse_knockback_recoil_and_carry) {
    // a knockback: dv (-4.5, 4.0) lifts her off the ground on a fixed arc; the carry keeps vx against her steering
    Rig r(body_test::flat());
    r.place(0.0f, 0.0f);
    r.ev.clear();
    impulse_body(r.s, r.t, Vec2{-4.5f, 4.0f}, 30, r.ev);
    ST_EXPECT(r.had(BodyEventKind::TookOff) && r.find(BodyEventKind::TookOff)->detail == static_cast<std::uint8_t>(TakeoffKind::Push));
    ST_EXPECT(r.s.phase == BodyPhase::Airborne && r.s.arc == ArcKind::Fixed);
    ST_EXPECT(r.s.vel.x == -4.5f && r.s.vel.y == 4.0f);
    ST_EXPECT(r.s.air_jumps_left == r.t.p.max_air_jumps);   // not given back, not spent
    for (std::int32_t k = 0; k < 10; ++k) {
        r.step(body_test::moving(1.0f));                   // the stick toward the other side changes nothing
        ST_EXPECT(r.s.vel.x == -4.5f || body_grounded(r.s));
    }
    // a recoil on the ground: 6 m/s back for 5 steps = 0.25 m, then her steering again
    Rig q(body_test::flat());
    q.place(0.0f, 0.0f);
    q.ev.clear();
    impulse_body(q.s, q.t, Vec2{-6.0f, 0.0f}, 5, q.ev);
    ST_EXPECT(q.s.phase == BodyPhase::Grounded && q.s.vel.y == 0.0f);
    const float x0 = q.s.pos.x;
    for (std::int32_t k = 0; k < 5; ++k) q.step(body_test::moving(1.0f));
    ST_EXPECT_NEAR(q.s.pos.x - x0, -0.25f, 1e-4);
    q.step(body_test::moving(1.0f));
    ST_EXPECT(q.s.vel.x > -6.0f);
    // a shove ends a dash under way
    Rig d(body_test::flat());
    d.place(0.0f, 0.0f);
    d.step(body_test::dash(1.0f));
    d.ev.clear();
    impulse_body(d.s, d.t, Vec2{-3.0f, 0.0f}, 0, d.ev);
    ST_EXPECT(d.had(BodyEventKind::DashEnded) && d.s.phase == BodyPhase::Grounded && !body_dashing(d.s));
}

ST_TEST(body_combat_bounce_restores_the_double_jump_and_the_air_dash) {
    // the pogo's bounce (a 1.25 m jump) and Lokum's shell (2.6 m): launch_body gives both air charges back
    Rig r(body_test::flat());
    r.place(0.0f, 0.0f);
    body_test::jump_to(r, 6);
    BodyInput dj;
    dj.jump_pressed = true;
    dj.jump_held = true;
    r.step(dj);
    ST_EXPECT(r.s.air_jumps_left == 0);
    FeelBody quick = r.t.p;
    quick.dash_cooldown_steps = 0;
    r.t = derive_body_tuning(quick);
    r.step(body_test::dash(1.0f));
    while (r.s.phase == BodyPhase::Dash) r.step(BodyInput{});
    ST_EXPECT(r.s.air_dashes_used == 1);
    for (float apex : {1.25f, 2.6f}) {
        r.ev.clear();
        const float y0 = r.s.pos.y;
        launch_body(r.s, r.t, apex, 0.0f, r.ev);
        ST_EXPECT(r.s.air_jumps_left == r.t.p.max_air_jumps && r.s.air_dashes_used == 0);
        float top = y0;
        for (std::int32_t k = 0; k < 200 && r.s.vel.y >= 0.0f; ++k) {
            r.step(BodyInput{});
            top = max_of(top, r.s.pos.y);
        }
        ST_EXPECT_NEAR(top - y0, apex, 0.01);
    }
}

ST_TEST(body_digest_folds_the_reworks_state_only_when_not_at_rest) {
    Rig a(body_test::flat());
    a.place(0.0f, 0.0f);
    const std::uint64_t rest = body_digest(a.s);
    BodyMotion b = a.s;
    b.combat = true;
    ST_EXPECT(body_digest(b) != rest);
    b = a.s;
    b.dash_cooldown_left = 3;
    ST_EXPECT(body_digest(b) != rest);
    b = a.s;
    b.control_lock_left = 2;
    ST_EXPECT(body_digest(b) != rest);
    // at rest: the same bits as a body that never heard of them
    b = a.s;
    b.turn_dir = 0;
    b.jump_buffer_ground = false;
    b.dash_buffer_age = -1;
    ST_EXPECT(body_digest(b) == rest);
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

// The integration (REWORK 15.15, R1.4): in a combat chapter the body's step is the strike's monotonic kindle clock, so a
// placement (her wake at a lamp, a door) keeps it; with the switch off a placement restarts it at 0 as it always did.
ST_TEST(body_15_15_a_placement_keeps_the_kindle_clock_in_a_combat_chapter) {
    const BodyTuning t = derive_body_tuning(feel_defaults().body);
    const Collision c = body_test::flat();
    BodyEvents ev;
    BodyMotion fight;
    fight.combat = true;
    place_body(fight, Vec2{0.0f, 0.0f}, t, c);
    BodyMotion plain;
    place_body(plain, Vec2{0.0f, 0.0f}, t, c);
    for (std::int32_t i = 0; i < 37; ++i) {
        step_body(fight, BodyInput{}, t, c, ev);
        step_body(plain, BodyInput{}, t, c, ev);
    }
    ST_EXPECT_EQ(fight.step, 37u);
    place_body(fight, Vec2{5.0f, 0.0f}, t, c);
    place_body(plain, Vec2{5.0f, 0.0f}, t, c);
    ST_EXPECT_EQ(fight.step, 37u);
    ST_EXPECT(fight.combat && fight.pos.x == 5.0f && fight.phase == BodyPhase::Grounded);
    ST_EXPECT_EQ(plain.step, 0u);
    step_body(fight, BodyInput{}, t, c, ev);
    ST_EXPECT_EQ(fight.step, 38u);
}

// The integration (REWORK 15.25): a segment's id survives the collision parser (Collision::names), so the changing
// geometry finds a barrier (or any named segment) by its id; an id used twice is an error.
ST_TEST(body_15_25_segment_ids_survive_the_parser) {
    const char* text =
        "{\"segments\": [{\"a\": [0, 0], \"b\": [10, 0], \"safe\": true, \"id\": \"floor\"}, {\"a\": [10, 0], \"b\": [20, 0]}],"
        " \"one_way\": [{\"a\": [2, 2], \"b\": [4, 2], \"id\": \"ledge\"}],"
        " \"barriers\": [{\"id\": \"stair_gate\", \"a\": [6, 0], \"b\": [6, 3], \"lokum_only\": true}, {\"a\": [8, 0], \"b\": [8, 1]}]}";
    json::Value v;
    json::ParseError pe;
    ST_EXPECT(json::parse(text, v, pe));
    Collision c;
    json::Diag diag("test");
    ST_EXPECT(parse_collision(v, c, diag) && diag.ok());
    ST_EXPECT_EQ(c.segments.size(), static_cast<std::size_t>(5));
    ST_EXPECT_EQ(c.names.size(), static_cast<std::size_t>(3));
    ST_EXPECT_EQ(collision_named(c, "floor"), 0);
    ST_EXPECT_EQ(collision_named(c, "ledge"), 2);
    ST_EXPECT_EQ(collision_named(c, "stair_gate"), 3);
    ST_EXPECT(c.segments[3].kind == SegmentKind::Barrier && c.segments[3].lokum_only);
    ST_EXPECT_EQ(collision_named(c, "none"), -1);
    const char* twice = "{\"segments\": [{\"a\": [0, 0], \"b\": [1, 0], \"id\": \"x\"}, {\"a\": [1, 0], \"b\": [2, 0], \"id\": \"x\"}]}";
    ST_EXPECT(json::parse(twice, v, pe));
    Collision d;
    json::Diag diag2("test");
    parse_collision(v, d, diag2);
    ST_EXPECT(!diag2.ok());
}
