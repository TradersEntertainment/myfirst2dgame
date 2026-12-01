// test_strike.cpp - st_strike (ACTION.md 2.5, 2.6, A2, A3, A6, A9, A10.3; MECHANIC R1.4, R2, R10): every
// number of the feel lab brief's phase B "Native tests" paragraph that belongs to the strike and the plant,
// as a named test (rule numbers in the names), plus edge cases. The feedback's tests (hit-stop, the mixer)
// are st_feedback's (test_feedback.cpp).
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <initializer_list>
#include <string>
#include <vector>

#include "st_body.h"
#include "st_feel.h"
#include "st_json.h"
#include "st_math.h"
#include "st_str.h"
#include "st_strike.h"
#include "st_strike_events.h"
#include "st_test.h"

using namespace st;

namespace strike_test {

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

Collision flat() {
    Collision c;
    CollisionSegment g;
    g.a = Vec2{-200.0f, 0.0f};
    g.b = Vec2{400.0f, 0.0f};
    g.safe = true;
    c.segments.push_back(g);
    return c;
}

StrikeLamp lamp(bool lit, std::int32_t hour, std::uint32_t kindled) {
    StrikeLamp l;
    l.lit = lit;
    l.hour_min = lit ? hour : -1;
    l.kindled = kindled;
    return l;
}

PoleFlame pole(bool lit, std::int32_t hour, std::uint32_t kindled) {
    PoleFlame p;
    p.lit = lit;
    p.hour_min = lit ? hour : -1;
    p.kindled = kindled;
    return p;
}

BodyInput none() { return BodyInput{}; }

BodyInput strike_press(bool down = false) {
    BodyInput in;
    in.strike_pressed = true;
    in.strike_held = true;
    in.down = down;
    return in;
}

struct Rig {
    FeelStrike p;
    BodyTuning bt;
    Collision c;
    BodyMotion b;
    StrikeWorld w;
    StrikeState s;
    BodyEvents bev;
    StrikeEvents sev;
    std::vector<StrikeEvent> log;
    Rig() : bt(derive_body_tuning(FeelBody{})), c(flat()) {}
    void place(float x, float y) {
        place_body(b, Vec2{x, y}, bt, c);
        init_strike(s, w);
    }
    void step(const BodyInput& in) {
        step_body(b, in, bt, c, bev);
        step_strike(s, b, in, bt, p, w, bev, sev);
        for (std::int32_t i = 0; i < sev.count; ++i) log.push_back(sev.items[static_cast<std::size_t>(i)]);
    }
    const StrikeEvent* find(StrikeEventKind k) const {
        for (std::int32_t i = 0; i < sev.count; ++i) {
            if (sev.items[static_cast<std::size_t>(i)].kind == k) return &sev.items[static_cast<std::size_t>(i)];
        }
        return nullptr;
    }
    // The event, or a default one (kind Whiff, point -1) when there is none: a failed expectation, never a crash.
    const StrikeEvent& get(StrikeEventKind k) const {
        const StrikeEvent* e = find(k);
        return e != nullptr ? *e : missing;
    }
    StrikeEvent missing;
    bool had(StrikeEventKind k) const { return find(k) != nullptr; }
    std::int32_t logged(StrikeEventKind k) const {
        std::int32_t n = 0;
        for (const StrikeEvent& e : log) n += e.kind == k ? 1 : 0;
        return n;
    }
    // Steps with `in` until event k (at most limit); returns the step count, -1 if none.
    std::int32_t until(StrikeEventKind k, const BodyInput& in, std::int32_t limit) {
        for (std::int32_t n = 1; n <= limit; ++n) {
            step(in);
            if (had(k)) return n;
        }
        return -1;
    }
    // After a launch: steps until vy <= 0 and returns the highest feet y reached.
    float apex_after() {
        float top = b.pos.y;
        for (std::int32_t n = 0; n < 600; ++n) {
            step(none());
            top = max_of(top, b.pos.y);
            if (b.vel.y <= 0.0f && n > 2) break;
        }
        return top;
    }
};

// Her motion: standing facing +x / -x (motion_of gives (facing, 0) below 0.5 m/s).
constexpr Vec2 fwd{1.0f, 0.0f};
constexpr Vec2 back{-1.0f, 0.0f};

// A point at `radius` from the shoulder of feet (0, 0) at angle `deg` (facing +1).
Vec2 at_angle(const FeelStrike& p, float deg, float radius) {
    const Vec2 d = dir_from_deg(deg);
    return Vec2{d.x * radius, p.shoulder_height + d.y * radius};
}

std::int32_t add_port(StrikeWorld& w, Vec2 at, const StrikeLamp& l) {
    StrikePoint pt;
    pt.id = cat({"port_", fmt_int(static_cast<std::int64_t>(w.points.size()))});
    pt.kind = StrikeKind::Port;
    pt.at = at;
    pt.sweep = true;
    pt.lamp = static_cast<std::int32_t>(w.lamps.size());
    StrikeLamp ll = l;
    ll.flame = at;
    w.lamps.push_back(ll);
    w.points.push_back(pt);
    return static_cast<std::int32_t>(w.points.size()) - 1;
}

std::int32_t add_iron(StrikeWorld& w, Vec2 at, bool sweep, bool plant) {
    StrikePoint pt;
    pt.id = "iron";
    pt.kind = StrikeKind::Iron;
    pt.at = at;
    pt.sweep = sweep;
    pt.plant = plant;
    w.points.push_back(pt);
    return static_cast<std::int32_t>(w.points.size()) - 1;
}

}  // namespace strike_test

using strike_test::Rig;

// ---- feel.json: the strike's tunables (A1.2: every number lives in feel.json) ----

ST_TEST(strike_A1_2_defaults_equal_file) {
    std::string text;
    ST_EXPECT(strike_test::read_file(strike_test::data_root() + "/feel.json", text));
    Feel f;
    FeelReport rep;
    ST_EXPECT(parse_feel(text, "", f, rep));
    ST_EXPECT(feel_strike_equal(f.strike, FeelStrike{}));
    const std::string diff = feel_strike_diff(f.strike, FeelStrike{});
    if (!diff.empty()) ::st_test::fail(__FILE__, __LINE__, diff);
    for (const std::string& wmsg : rep.warnings) ST_EXPECT(!contains(wmsg, "strike."));
    // the ACTION 2.5 numbers, spelled out
    const FeelStrike p;
    ST_EXPECT(p.sweep_startup_steps == 3 && p.sweep_active_steps == 8 && p.sweep_recovery_steps == 14);
    ST_EXPECT(p.ground_radius == 1.75f && p.ground_lo_deg == -35.0f && p.ground_hi_deg == 80.0f);
    ST_EXPECT(p.air_radius == 1.90f && p.air_lo_deg == -75.0f && p.air_hi_deg == 40.0f);
    ST_EXPECT(p.plant_seek_steps == 30 && p.plant_depth == 1.10f && p.plant_half_width == 0.45f);
    ST_EXPECT(p.plant_apex_ordinary == 1.00f && p.plant_apex_perfect == 1.35f && p.plant_perfect_steps == 10);
    ST_EXPECT(p.put_out_steps == 72 && p.put_out_range == 1.2f);
}

ST_TEST(strike_feel_bad_value_changes_nothing) {
    std::string text;
    ST_EXPECT(strike_test::read_file(strike_test::data_root() + "/feel.json", text));
    Feel f;
    FeelReport rep;
    ST_EXPECT(parse_feel(text, "", f, rep));
    std::string bad = text;
    replace_all(bad, "\"ground_radius\": 1.75", "\"ground_radius\": 50");
    ST_EXPECT(bad != text);
    Feel g = f;
    ST_EXPECT(!parse_feel(bad, "", g, rep));
    ST_EXPECT(!rep.errors.empty() && contains(rep.errors[0], "strike.ground_radius"));
    ST_EXPECT(feel_strike_equal(g.strike, f.strike));
    std::string unknown = text;
    replace_all(unknown, "\"hitch_vy\": 3.8", "\"hitch_vy\": 3.8, \"hitch_vx\": 1");
    ST_EXPECT(!parse_feel(unknown, "", g, rep));
    std::string field_table_ok;
    append_feel_strike_lines(field_table_ok, FeelStrike{});
    ST_EXPECT(contains(field_table_ok, "plant_apex_perfect 1.35"));
    for (std::size_t i = 0; i < feel_strike_field_count(); ++i) {
        FeelStrike s;
        ST_EXPECT(feel_strike_set(s, i, feel_strike_get(FeelStrike{}, i)));
        ST_EXPECT(!feel_strike_set(s, i, feel_strike_field(i).hi + 1.0f));
    }
}

// ---- A2.2 / 2.6 the sweep chooses by category, then by angle ----

ST_TEST(strike_A2_2_port_chosen_over_bar_crown_bracket_from_1_2_m_at_rest) {
    Rig r;
    const std::int32_t li = add_lamp_post(r.w, "post", 1.2f, 0.0f, strike_test::lamp(false, -1, 0));
    r.place(0.0f, 0.0f);
    ST_EXPECT(r.w.points.size() == 4);
    const std::int32_t contact_step = r.until(StrikeEventKind::Contact, strike_test::strike_press(), 1);
    ST_EXPECT(contact_step < 0);   // startup: nothing on the press step
    const std::int32_t n = r.until(StrikeEventKind::Contact, strike_test::none(), 20);
    ST_EXPECT(n == 3);             // contact on the first active step (press + 3)
    const StrikeEvent* e = r.find(StrikeEventKind::Contact);
    ST_EXPECT(e != nullptr && e->target == StrikeTargetKind::Port && e->point == 1);
    ST_EXPECT(r.w.points[1].kind == StrikeKind::Port && r.w.points[1].lamp == li);
    ST_EXPECT(e != nullptr && e->contact == StrikeContact::DryTock);   // capped pole, unlit lamp
    // the bar is in the arc (ruling 3: from her lower shoulder, 1.076 m, the crown at 2.6 m is 1.94 m away and the
    // bracket's end farther: both outside), and no plant-only point is ever a candidate, even brought inside the arc
    const SweepArc a = make_sweep_arc(Vec2{0.0f, 0.0f}, 1, false, 0.0f, r.p);
    ST_EXPECT(point_in_arc(a, r.w.points[0].at) && !point_in_arc(a, r.w.points[2].at));
    StrikeWorld only_iron = r.w;
    only_iron.points[1].present = false;
    only_iron.points[3].at.x = 1.3f;
    ST_EXPECT(point_in_arc(a, only_iron.points[3].at));
    const SweepChoice c = choose_sweep_target(a, only_iron, r.s.pole, strike_test::fwd, r.p);
    ST_EXPECT(c.kind == StrikeTargetKind::None);
}

ST_TEST(strike_A2_2_karalti_in_the_arc_is_chosen_over_the_port) {
    Rig r;
    add_lamp_post(r.w, "post", 1.2f, 0.0f, strike_test::lamp(true, 600, 0));
    StrikeKaralti k;
    k.id = "k";
    k.head = Vec2{0.9f, 1.6f};
    r.w.karaltilar.push_back(k);
    r.place(0.0f, 0.0f);
    r.step(strike_test::strike_press());
    ST_EXPECT(r.until(StrikeEventKind::Contact, strike_test::none(), 20) > 0);
    const StrikeEvent* e = r.find(StrikeEventKind::Contact);
    ST_EXPECT(e != nullptr && e->target == StrikeTargetKind::Karalti);
    ST_EXPECT(e != nullptr && e->contact == StrikeContact::KaraltiWrongHour);   // capped pole: no right hour
    ST_EXPECT(r.w.lamps[0].lit && r.w.lamps[0].hour_min == 600);                // the lamp untouched
    {
        // A10.3 over A2.2: a living thing in the arc always wins, even over a karaltı (review finding 3)
        StrikeWorld wl = r.w;
        StrikeLiving cat_in_arc;
        cat_in_arc.id = "cat";
        cat_in_arc.at = Vec2{1.0f, 0.8f};
        wl.living.push_back(cat_in_arc);
        const SweepArc al = make_sweep_arc(Vec2{0.0f, 0.0f}, 1, false, 0.0f, r.p);
        ST_EXPECT(point_in_arc(al, wl.karaltilar[0].head) && point_in_arc(al, cat_in_arc.at));
        const SweepChoice cl = choose_sweep_target(al, wl, r.s.pole, strike_test::fwd, r.p);
        ST_EXPECT(cl.kind == StrikeTargetKind::Living && cl.living == 0);
    }
    // a calmed karaltı is never chosen (A11.9): the port is
    r.w.karaltilar[0].calmed = true;
    const SweepArc a = make_sweep_arc(Vec2{0.0f, 0.0f}, 1, false, 0.0f, r.p);
    ST_EXPECT(choose_sweep_target(a, r.w, r.s.pole, strike_test::fwd, r.p).kind == StrikeTargetKind::Port);
    // the right hour (its band) is reported as the lift
    r.w.karaltilar[0].calmed = false;
    r.w.karaltilar[0].right_from_min = 300;
    r.w.karaltilar[0].right_to_min = 420;
    r.s.pole = strike_test::pole(true, 330, 1);
    r.s.phase = StrikePhase::Idle;
    for (std::int32_t i = 0; i < 30; ++i) r.step(strike_test::none());
    r.step(strike_test::strike_press());
    ST_EXPECT(r.until(StrikeEventKind::Contact, strike_test::none(), 20) > 0);
    e = r.find(StrikeEventKind::Contact);
    ST_EXPECT(e != nullptr && e->contact == StrikeContact::KaraltiLift);
    ST_EXPECT(!r.had(StrikeEventKind::Hitch));
}

ST_TEST(strike_A2_2_category_then_angle_with_ahead_bonus) {
    const FeelStrike p;
    StrikeWorld w;
    const std::int32_t iron = strike_test::add_iron(w, strike_test::at_angle(p, 22.5f, 1.2f), true, false);
    const std::int32_t bell = add_bell(w, "bell", strike_test::at_angle(p, 60.0f, 1.5f));
    const SweepArc a = make_sweep_arc(Vec2{0.0f, 0.0f}, 1, false, 0.0f, p);
    SweepChoice c = choose_sweep_target(a, w, PoleFlame{}, strike_test::fwd, p);
    ST_EXPECT(c.point == bell);              // bell > iron, whatever the angle
    w.points[static_cast<std::size_t>(bell)].present = false;
    c = choose_sweep_target(a, w, PoleFlame{}, strike_test::fwd, p);
    ST_EXPECT(c.point == iron);
    // two irons: the nearer the centre wins
    const SweepArc a2 = make_sweep_arc(Vec2{0.0f, 0.0f}, 1, false, 0.0f, p);
    ST_EXPECT(!point_in_arc(a2, Vec2{-0.05f, p.shoulder_height - 0.3f}));   // behind her is outside the arc
    StrikeWorld w3;
    const std::int32_t j0 = strike_test::add_iron(w3, strike_test::at_angle(p, 30.0f, 1.2f), true, false);   // 7.5 off
    strike_test::add_iron(w3, strike_test::at_angle(p, 14.0f, 1.2f), true, false);                         // 8.5 off
    ST_EXPECT(choose_sweep_target(a2, w3, PoleFlame{}, strike_test::fwd, p).point == j0);
    // the ahead bonus (10 deg) decides: in the air arc (centre -17.5), iron A at +2 deg (19.5 off, above
    // the shoulder) and iron B at -40 deg (22.5 off, below). Rising: A is ahead of her motion and wins;
    // falling: B is ahead (12.5 against 19.5) and wins. Without the bonus A would always win.
    // (Straight up / down: with a forward component as large as 1 m/s, A, 0.05 m above the shoulder
    // and 1.5 m ahead, also counts as ahead.)
    const SweepArc air = make_sweep_arc(Vec2{0.0f, 0.0f}, 1, true, 1.0f, p);
    StrikeWorld w4;
    const std::int32_t ia = strike_test::add_iron(w4, strike_test::at_angle(p, 2.0f, 1.5f), true, false);
    const std::int32_t ib = strike_test::add_iron(w4, strike_test::at_angle(p, -40.0f, 1.5f), true, false);
    ST_EXPECT(choose_sweep_target(air, w4, PoleFlame{}, Vec2{0.0f, 3.0f}, p).point == ia);
    ST_EXPECT(choose_sweep_target(air, w4, PoleFlame{}, Vec2{0.0f, -3.0f}, p).point == ib);
    const SweepChoice cb = choose_sweep_target(air, w4, PoleFlame{}, Vec2{0.0f, -3.0f}, p);
    ST_EXPECT_NEAR(cb.score_deg, 12.5f, 1e-3);
    // running level (both ahead): the nearer the centre, A
    ST_EXPECT(choose_sweep_target(air, w4, PoleFlame{}, Vec2{3.6f, 0.0f}, p).point == ia);
}

// ---- A2.3 no accidental overwrite ----

ST_TEST(strike_A2_3_margin_measured_only_against_other_ports) {
    const FeelStrike p;
    const PoleFlame lit_pole = strike_test::pole(true, 1200, 50);   // younger than every lamp below
    const SweepArc a = make_sweep_arc(Vec2{0.0f, 0.0f}, 1, false, 0.0f, p);
    // A: a lit, older port with another hour (the pole would change it) at 20 deg (2.5 off centre)
    StrikeWorld w;
    const std::int32_t pa = strike_test::add_port(w, strike_test::at_angle(p, 20.0f, 1.5f), strike_test::lamp(true, 600, 1));
    ST_EXPECT(meeting_overwrites_lamp(lit_pole, w.lamps[0]));
    // iron and a bell nearer the centre do not count against it
    strike_test::add_iron(w, strike_test::at_angle(p, 22.5f, 1.0f), true, false);
    add_bell(w, "bell", strike_test::at_angle(p, 23.0f, 1.3f));
    ST_EXPECT(choose_sweep_target(a, w, lit_pole, strike_test::fwd, p).point == pa);
    // another port 2 deg worse: A is passed over, the other port is chosen
    StrikeWorld w2 = w;
    const std::int32_t pb = strike_test::add_port(w2, strike_test::at_angle(p, 27.0f, 1.5f), strike_test::lamp(false, -1, 0));
    SweepChoice c = choose_sweep_target(a, w2, lit_pole, strike_test::fwd, p);
    ST_EXPECT(c.point == pb && c.guarded_skipped == 1);
    // the other port 15 deg worse: A beats it by the margin and is chosen
    StrikeWorld w3 = w;
    strike_test::add_port(w3, strike_test::at_angle(p, 40.0f, 1.5f), strike_test::lamp(false, -1, 0));
    ST_EXPECT(choose_sweep_target(a, w3, lit_pole, strike_test::fwd, p).point == pa);
    // A beats the other port by 7.5 deg: not chosen; by exactly 10 deg: chosen (the margin is inclusive)
    StrikeWorld w4 = w;
    strike_test::add_port(w4, strike_test::at_angle(p, 32.5f, 1.5f), strike_test::lamp(false, -1, 0));   // 10 off, A 2.5 off
    ST_EXPECT(choose_sweep_target(a, w4, lit_pole, strike_test::fwd, p).point != pa);   // 10 - 2.5 = 7.5 < 10
    StrikeWorld w5 = w;
    strike_test::add_port(w5, strike_test::at_angle(p, 36.0f, 1.5f), strike_test::lamp(false, -1, 0));   // 13.5 off: 11 better
    ST_EXPECT(choose_sweep_target(a, w5, lit_pole, strike_test::fwd, p).point == pa);
    // exactly 10 better (the margin is inclusive), built from angles every implementation gives exactly:
    // the overwrite port at 45 deg, the other at 0 deg, and an arc centred on 27.5 deg (17.5 vs 27.5 off)
    {
        FeelStrike q = p;
        q.ground_lo_deg = -25.0f;
        q.shoulder_height = 1.25f;   // dyadic, so shoulder + 1 - shoulder is exactly 1
        const SweepArc ae = make_sweep_arc(Vec2{0.0f, 0.0f}, 1, false, 0.0f, q);
        ST_EXPECT(ae.centre_deg == 27.5f);
        StrikeWorld we;
        const Vec2 sh{0.0f, q.shoulder_height};
        const std::int32_t pe = strike_test::add_port(we, sh + Vec2{1.0f, 1.0f}, strike_test::lamp(true, 600, 1));
        strike_test::add_port(we, sh + Vec2{1.4f, 0.0f}, strike_test::lamp(false, -1, 0));
        ST_EXPECT(arc_angle_deg(ae, we.points[0].at) == 45.0f && arc_angle_deg(ae, we.points[1].at) == 0.0f);
        ST_EXPECT(choose_sweep_target(ae, we, lit_pole, strike_test::fwd, q).point == pe);       // 10.0: chosen
        q.ground_lo_deg = -25.2f;                                                                // centre 27.4: 9.8
        const SweepArc an = make_sweep_arc(Vec2{0.0f, 0.0f}, 1, false, 0.0f, q);
        ST_EXPECT(choose_sweep_target(an, we, lit_pole, strike_test::fwd, q).point != pe);
    }
    // a lit lamp with the SAME hour is no overwrite: no margin
    StrikeWorld w6 = w2;
    w6.lamps[0].hour_min = 1200;
    ST_EXPECT(choose_sweep_target(a, w6, lit_pole, strike_test::fwd, p).point == pa);
    // a capped pole is a deliberate copy and has no margin
    ST_EXPECT(choose_sweep_target(a, w2, PoleFlame{}, strike_test::fwd, p).point == pa);
    // when the only port is passed over, the bell and the iron remain (category order)
    StrikeWorld w7;
    strike_test::add_port(w7, strike_test::at_angle(p, 20.0f, 1.5f), strike_test::lamp(true, 600, 1));
    strike_test::add_port(w7, strike_test::at_angle(p, 21.0f, 1.6f), strike_test::lamp(true, 700, 2));
    const std::int32_t bell7 = add_bell(w7, "bell", strike_test::at_angle(p, 50.0f, 1.0f));
    c = choose_sweep_target(a, w7, lit_pole, strike_test::fwd, p);
    ST_EXPECT(c.point == bell7 && c.guarded_skipped == 2);
}

ST_TEST(strike_A2_3_lit_pole_at_younger_lamp_only_with_margin_and_ahead) {
    const FeelStrike p;
    const PoleFlame lit_pole = strike_test::pole(true, 600, 5);
    const SweepArc a = make_sweep_arc(Vec2{0.0f, 0.0f}, 1, false, 0.0f, p);
    StrikeWorld w;
    const std::int32_t young = strike_test::add_port(w, strike_test::at_angle(p, 22.0f, 1.5f), strike_test::lamp(true, 1200, 9));
    ST_EXPECT(meeting_overwrites_pole(lit_pole, w.lamps[0]));
    ST_EXPECT(choose_sweep_target(a, w, lit_pole, strike_test::fwd, p).point == young);    // alone, ahead of her motion
    ST_EXPECT(choose_sweep_target(a, w, lit_pole, strike_test::back, p).kind == StrikeTargetKind::None);   // behind her motion
    StrikeWorld w2 = w;
    strike_test::add_port(w2, strike_test::at_angle(p, 28.0f, 1.5f), strike_test::lamp(false, -1, 0));    // 6 deg worse
    ST_EXPECT(choose_sweep_target(a, w2, lit_pole, strike_test::fwd, p).point != young);
    StrikeWorld w3 = w;
    strike_test::add_port(w3, strike_test::at_angle(p, 45.0f, 1.5f), strike_test::lamp(false, -1, 0));    // 23 deg worse
    ST_EXPECT(choose_sweep_target(a, w3, lit_pole, strike_test::fwd, p).point == young);
    // the same hour: no overwrite, no condition
    StrikeWorld w4 = w;
    w4.lamps[0].hour_min = 600;
    ST_EXPECT(choose_sweep_target(a, w4, lit_pole, strike_test::back, p).point == young);
    // motion_of: her velocity when at least 0.5 m/s long, else (facing, 0)
    BodyMotion b;
    b.facing = 1;
    b.vel = Vec2{-0.4f, 0.0f};
    ST_EXPECT(motion_of(b, p).x == 1.0f && motion_of(b, p).y == 0.0f);
    b.vel = Vec2{-0.6f, 0.0f};
    ST_EXPECT(motion_of(b, p).x == -0.6f);
    b.vel = Vec2{0.1f, -2.0f};   // falling almost straight down
    ST_EXPECT(motion_of(b, p).y == -2.0f);
    // falling past a younger lit lamp that is above her shoulder: it is behind her motion, never taken
    const Vec2 falling{0.2f, -3.0f};
    ST_EXPECT(choose_sweep_target(a, w, lit_pole, falling, p).kind == StrikeTargetKind::None);
}

// ---- 2.5 the air arc (T3: the old failure) ----

ST_TEST(strike_2_5_air_arc_holds_a_1_7_m_head_after_a_bollard_bounce_at_1_2_m) {
    Rig r;
    add_bollard(r.w, "bollard", 0.0f, 0.0f);
    r.place(0.0f, 1.6f);   // in the air, 1.0 m above the bollard's top
    ST_EXPECT(r.b.phase == BodyPhase::Airborne);
    r.step(strike_test::strike_press(true));
    ST_EXPECT(r.had(StrikeEventKind::PlantLatch));
    ST_EXPECT(r.until(StrikeEventKind::PlantResolve, strike_test::none(), 120) > 0);
    ST_EXPECT(r.get(StrikeEventKind::PlantResolve).contact == StrikeContact::PlantOrdinary);
    // rise to the apex of the ordinary bounce (0.6 + 1.0 = 1.6 m)
    for (std::int32_t n = 0; n < 200 && r.b.vel.y > 0.0f; ++n) r.step(strike_test::none());
    ST_EXPECT_NEAR(r.b.pos.y, 1.6f, 0.02);
    const Vec2 head_top{1.2f, 1.70f};
    const Vec2 head_mid{1.2f, 1.55f};
    std::int32_t checked = 0;
    for (std::int32_t n = 0; n < 200 && r.b.pos.y >= 0.9f; ++n) {
        const SweepArc a = make_sweep_arc(r.b.pos, 1, true, r.b.vel.y, r.p);
        ST_EXPECT(point_in_arc(a, head_top));
        ST_EXPECT(point_in_arc(a, head_mid));
        ++checked;
        r.step(strike_test::none());
    }
    ST_EXPECT(checked > 10);
    // and a sweep at the apex chooses a karaltı standing there
    Rig k;
    add_bollard(k.w, "bollard", 0.0f, 0.0f);
    StrikeKaralti kk;
    kk.head = head_top;
    k.w.karaltilar.push_back(kk);
    k.place(0.0f, 1.6f);
    k.step(strike_test::strike_press(true));
    ST_EXPECT(k.until(StrikeEventKind::PlantResolve, strike_test::none(), 120) > 0);
    for (std::int32_t n = 0; n < 200 && k.b.vel.y > 0.0f; ++n) k.step(strike_test::none());
    k.step(strike_test::strike_press());
    ST_EXPECT(k.until(StrikeEventKind::Contact, strike_test::none(), 20) > 0);
    ST_EXPECT(k.get(StrikeEventKind::Contact).target == StrikeTargetKind::Karalti);
    // the arc's shape: radius 1.9, -75..+40, centre -30 while falling, -17.5 otherwise
    const SweepArc up = make_sweep_arc(Vec2{0.0f, 0.0f}, 1, true, 1.0f, r.p);
    const SweepArc dn = make_sweep_arc(Vec2{0.0f, 0.0f}, 1, true, -1.0f, r.p);
    ST_EXPECT(up.centre_deg == -17.5f && dn.centre_deg == -30.0f && up.radius == 1.9f);
}

// ---- A3 the plant ----

ST_TEST(strike_A3_4_iron_1_0_m_below_resolves_within_0_15_and_reaches_top_plus_1_00) {
    Rig r;
    const std::int32_t iron = strike_test::add_iron(r.w, Vec2{0.0f, 1.0f}, false, true);
    r.place(0.0f, 2.0f);
    r.step(strike_test::strike_press(true));
    const StrikeEvent* latch = r.find(StrikeEventKind::PlantLatch);
    ST_EXPECT(latch != nullptr && latch->point == iron);
    float dy_at_resolve = -1.0f;
    for (std::int32_t n = 0; n < 200; ++n) {
        const float y_before = r.b.pos.y;
        r.step(strike_test::none());
        if (r.had(StrikeEventKind::PlantResolve)) {
            dy_at_resolve = r.b.pos.y - 1.0f;   // launch_body leaves her where she is this step
            (void)y_before;
            break;
        }
    }
    ST_EXPECT(dy_at_resolve >= 0.0f && dy_at_resolve <= 0.15f);
    ST_EXPECT(r.get(StrikeEventKind::PlantResolve).contact == StrikeContact::PlantOrdinary);
    ST_EXPECT_NEAR(r.apex_after(), 2.00f, 0.01);   // top + 1.00 +- 0.01
    // A1.5: a fixed arc; holding jump through it changes nothing
    Rig h;
    strike_test::add_iron(h.w, Vec2{0.0f, 1.0f}, false, true);
    h.place(0.0f, 2.0f);
    h.step(strike_test::strike_press(true));
    BodyInput held;
    held.jump_held = true;
    h.until(StrikeEventKind::PlantResolve, held, 200);
    float top = h.b.pos.y;
    for (std::int32_t n = 0; n < 200; ++n) {
        h.step(held);
        top = max_of(top, h.b.pos.y);
        if (h.b.vel.y <= 0.0f && n > 2) break;
    }
    ST_EXPECT_NEAR(top, 2.00f, 0.01);
}

namespace strike_test {
// Rising to 0.80 m above top + 1.0, then falling onto iron at top 1.0: press the plant on step `press`
// (pass J: 0.30 m left about 47 steps to the resolve; under the rework's fall (107 m/s^2, terminal 18) 0.30 m leaves
// about 30, and 0.80 m about 42)
// (with down); returns the step of the resolve (or -1) and its grade and the apex reached after it.
struct PlantRun {
    std::int32_t resolve = -1;
    bool perfect = false;
    float apex = 0.0f;
};
PlantRun plant_run(std::int32_t press) {
    Rig r;
    add_iron(r.w, Vec2{0.0f, 1.0f}, false, true);
    r.place(0.0f, 2.0f);
    launch_body(r.b, r.bt, 0.80f, 0.0f, r.bev);
    PlantRun out;
    for (std::int32_t n = 1; n <= 300; ++n) {
        r.step(n == press ? strike_press(true) : none());
        if (r.had(StrikeEventKind::PlantResolve)) {
            out.resolve = n;
            out.perfect = r.get(StrikeEventKind::PlantResolve).perfect;
            out.apex = r.apex_after();
            return out;
        }
    }
    return out;
}
}  // namespace strike_test

ST_TEST(strike_A3_5_press_0_10_11_30_steps_before_resolve_perfect_perfect_ordinary_ordinary) {
    // the rework's fast fall brings the iron into the capsule (1.10 m deep) only a few steps before the resolve, so the
    // earliest press that still latches comes about 30 steps before it (the seek lasts 30): 11..30 is ordinary
    const strike_test::PlantRun probe = strike_test::plant_run(1);
    ST_EXPECT(probe.resolve >= 31);   // room for a press 30 steps before
    const std::int32_t rs = probe.resolve;
    const strike_test::PlantRun r0 = strike_test::plant_run(rs);
    const strike_test::PlantRun r10 = strike_test::plant_run(rs - 10);
    const strike_test::PlantRun r11 = strike_test::plant_run(rs - 11);
    const strike_test::PlantRun r30 = strike_test::plant_run(rs - 30);
    ST_EXPECT(r0.resolve == rs && r10.resolve == rs && r11.resolve == rs && r30.resolve == rs);
    ST_EXPECT(r0.perfect);
    ST_EXPECT(r10.perfect);
    ST_EXPECT(!r11.perfect);
    ST_EXPECT(!r30.perfect);
    // A3.4: perfect reaches top + 1.35, ordinary top + 1.00 (+- 0.01)
    ST_EXPECT_NEAR(r0.apex, 2.35f, 0.01);
    ST_EXPECT_NEAR(r10.apex, 2.35f, 0.01);
    ST_EXPECT_NEAR(r11.apex, 2.00f, 0.01);
    ST_EXPECT_NEAR(r30.apex, 2.00f, 0.01);
}

ST_TEST(strike_A3_5_perfect_spring_keeps_vx_and_adds_0_4_capped) {
    Rig r;
    FeelBody still_air;
    still_air.air_control = 0.0f;   // no air drag (v1.0's 25 %): the vx she brings is the vx the spring keeps
    r.bt = derive_body_tuning(still_air);
    strike_test::add_iron(r.w, Vec2{0.0f, 1.0f}, false, true);
    r.place(0.0f, 1.6f);
    r.b.vel.x = 2.0f;
    r.b.takeoff_speed = 2.0f;
    r.b.takeoff_dir = 1;
    BodyInput in = strike_test::none();
    std::int32_t n = 0;
    // press on the resolve step: step until the feet are in the window, pressing each step only then
    for (n = 0; n < 200; ++n) {
        const bool window = r.b.vel.y <= 0.0f && r.b.pos.y - 1.0f <= 0.15f + 0.08f && r.b.pos.y - 1.0f > 0.15f;
        r.step(window ? strike_test::strike_press(true) : in);
        if (r.had(StrikeEventKind::PlantResolve)) break;
    }
    const StrikeEvent* e = r.find(StrikeEventKind::PlantResolve);
    ST_EXPECT(e != nullptr && e->perfect);
    ST_EXPECT_NEAR(r.b.vel.x, 2.4f, 1e-4);   // kept + 0.4 (below the 4.4 cap)
    ST_EXPECT(r.bev.count > 0 && r.bev.items[static_cast<std::size_t>(r.bev.count - 1)].kind == BodyEventKind::TookOff);
}

ST_TEST(strike_A3_1_seeking_30_steps_with_no_iron_then_usable_on_step_31) {
    Rig r;
    r.place(0.0f, 60.0f);
    r.step(strike_test::strike_press(true));   // phase step 1 (startup 1)
    ST_EXPECT(r.s.phase == StrikePhase::Plant);
    r.step(strike_test::none());               // startup 2
    // seeking steps 1..30: still planting; a press on seek step 29 is not eaten by the fruitless seek ...
    for (std::int32_t seek = 1; seek <= 30; ++seek) {
        const bool press = seek == 29;
        r.step(press ? strike_test::strike_press() : strike_test::none());
        if (seek < 30) ST_EXPECT(r.s.phase == StrikePhase::Plant);
    }
    ST_EXPECT(r.s.phase == StrikePhase::Idle);  // ended on seek step 30 ...
    ST_EXPECT(r.logged(StrikeEventKind::PlantLatch) == 0);
    r.step(strike_test::none());                // ... and fires on step 31 (an air sweep: no down held)
    ST_EXPECT(r.s.phase == StrikePhase::Sweep && r.s.phase_steps == 1 && r.s.sweep_air);
    // ... a press on that step is honoured on the next (seek step 31), not before
    Rig q;
    q.place(0.0f, 60.0f);
    q.step(strike_test::strike_press(true));
    q.step(strike_test::none());
    for (std::int32_t seek = 1; seek <= 30; ++seek) q.step(seek == 30 ? strike_test::strike_press() : strike_test::none());
    ST_EXPECT(q.s.phase == StrikePhase::Idle);
    q.step(strike_test::none());                // step 31
    ST_EXPECT(q.s.phase == StrikePhase::Sweep && q.s.phase_steps == 1);
}

ST_TEST(strike_2_2_diagonal_stick_at_45_does_not_plant) {
    ST_EXPECT(!stick_in_down_cone(0.7071f, -0.7071f));
    ST_EXPECT(stick_in_down_cone(0.3f, -0.9f));
    Rig r;
    strike_test::add_iron(r.w, Vec2{0.0f, 1.0f}, false, true);
    r.place(0.0f, 1.8f);
    r.step(strike_test::strike_press(stick_in_down_cone(0.7071f, -0.7071f)));
    ST_EXPECT(r.s.phase == StrikePhase::Sweep && !r.had(StrikeEventKind::PlantLatch));
    Rig q;
    strike_test::add_iron(q.w, Vec2{0.0f, 1.0f}, false, true);
    q.place(0.0f, 1.8f);
    q.step(strike_test::strike_press(stick_in_down_cone(0.3f, -0.9f)));
    ST_EXPECT(q.s.phase == StrikePhase::Plant && q.had(StrikeEventKind::PlantLatch));
}

ST_TEST(strike_2_6_bollard_to_bar_ordinary_bar_to_crown_only_perfect) {
    // one column of iron at x 0: a bollard 0.6, the lamp post's bar 1.4 and crown 2.6
    const FeelStrike p;
    StrikeWorld w;
    add_bollard(w, "bollard", 0.0f, 0.0f);
    add_lamp_post(w, "post", 0.0f, 0.0f, strike_test::lamp(true, 600, 0));
    // bollard -> bar: an ordinary bounce off the bollard puts her feet at 1.6, above the bar
    ST_EXPECT(0.6f + p.plant_apex_ordinary > 1.4f);
    // bar -> crown: ordinary reaches 2.4 (the crown never enters the capsule); perfect 2.75 (0.15 above)
    ST_EXPECT(1.4f + p.plant_apex_ordinary < 2.6f);
    ST_EXPECT_NEAR(1.4f + p.plant_apex_perfect - 2.6f, 0.15f, 1e-5);
    // played: ordinary off the bollard, then plant on the way down
    Rig r;
    r.w = w;
    r.place(0.0f, 1.3f);
    r.step(strike_test::strike_press(true));
    ST_EXPECT(r.find(StrikeEventKind::PlantLatch) != nullptr && r.get(StrikeEventKind::PlantLatch).point == 0);   // the bollard (the bar is above her feet)
    ST_EXPECT(r.until(StrikeEventKind::PlantResolve, strike_test::none(), 200) > 0);
    ST_EXPECT(r.find(StrikeEventKind::PlantResolve) != nullptr && !r.get(StrikeEventKind::PlantResolve).perfect);
    // an early press latches the bar (the highest iron in the capsule) on the way up: ordinary
    // (pressed near the apex it would be perfect: the resolve comes within 10 steps)
    float a1 = r.b.pos.y;
    for (std::int32_t n = 0; n < 200 && !(r.b.vel.y > 0.0f && r.b.pos.y > 1.45f); ++n) {
        r.step(strike_test::none());
        a1 = max_of(a1, r.b.pos.y);
    }
    r.step(strike_test::strike_press(true));
    ST_EXPECT(r.find(StrikeEventKind::PlantLatch) != nullptr && r.w.points[static_cast<std::size_t>(r.get(StrikeEventKind::PlantLatch).point)].id == "post.bar");
    for (std::int32_t n = 0; n < 200 && !r.had(StrikeEventKind::PlantResolve); ++n) {
        r.step(strike_test::none());
        a1 = max_of(a1, r.b.pos.y);
    }
    ST_EXPECT_NEAR(a1, 1.6f, 0.01);   // the bollard's ordinary bounce: 0.6 + 1.0
    ST_EXPECT(r.find(StrikeEventKind::PlantResolve) != nullptr && !r.get(StrikeEventKind::PlantResolve).perfect);
    float top = r.b.pos.y;
    bool crown_seen = false;
    for (std::int32_t n = 0; n < 300 && !(r.b.vel.y <= 0.0f && r.b.pos.y < 1.5f); ++n) {
        r.step(strike_test::none());
        top = max_of(top, r.b.pos.y);
        const std::int32_t found = find_plant_iron(r.w, r.b.pos, r.p);
        if (found >= 0 && r.w.points[static_cast<std::size_t>(found)].id == "post.crown") crown_seen = true;
    }
    ST_EXPECT_NEAR(top, 2.4f, 0.01);
    ST_EXPECT(!crown_seen);                       // ordinary: the crown is out of reach
    // perfect off the bar: 2.75, and the crown latches and resolves on the way down
    Rig q;
    q.w = w;
    q.place(0.0f, 2.0f);
    std::int32_t n = 0;
    for (n = 0; n < 200; ++n) {
        const float dy = q.b.pos.y - 1.4f;
        q.step(dy <= 0.15f + 0.08f && dy > 0.15f ? strike_test::strike_press(true) : strike_test::none());
        if (q.had(StrikeEventKind::PlantResolve)) break;
    }
    ST_EXPECT(q.find(StrikeEventKind::PlantResolve) != nullptr && q.get(StrikeEventKind::PlantResolve).perfect);
    ST_EXPECT_NEAR(q.apex_after(), 2.75f, 0.01);
    q.step(strike_test::strike_press(true));
    const StrikeEvent* latch = q.find(StrikeEventKind::PlantLatch);
    ST_EXPECT(latch != nullptr && q.w.points[static_cast<std::size_t>(latch->point)].id == "post.crown");
    ST_EXPECT(q.had(StrikeEventKind::PlantResolve) || q.until(StrikeEventKind::PlantResolve, strike_test::none(), 200) > 0);
    ST_EXPECT(q.w.lamps[0].lit && q.w.lamps[0].hour_min == 600);   // A3.6: a plant never meets fire
}

ST_TEST(strike_A3_2_latch_ends_when_she_drifts_off_or_lands) {
    Rig r;
    strike_test::add_iron(r.w, Vec2{0.0f, 1.0f}, false, true);
    r.place(0.0f, 2.05f);
    r.step(strike_test::strike_press(true));
    ST_EXPECT(r.had(StrikeEventKind::PlantLatch));
    r.b.pos.x = 0.6f;   // beyond 0.45 + the iron's half width
    r.step(strike_test::none());
    ST_EXPECT(r.s.phase == StrikePhase::Idle);
    for (std::int32_t n = 0; n < 200; ++n) r.step(strike_test::none());
    ST_EXPECT(r.logged(StrikeEventKind::PlantResolve) == 0);
    // landing while seeking ends the plant with nothing
    Rig g;
    g.place(5.0f, 0.8f);
    g.b.vel.y = -4.0f;
    g.step(strike_test::strike_press(true));
    ST_EXPECT(g.s.phase == StrikePhase::Plant);
    for (std::int32_t n = 0; n < 60 && g.s.phase == StrikePhase::Plant; ++n) g.step(strike_test::none());
    ST_EXPECT(g.s.phase == StrikePhase::Idle && body_grounded(g.b));
}

// ---- A10.3 the check-swing ----

ST_TEST(strike_A10_3_pigeon_in_the_arc_plus_0_25_gathers_no_contact) {
    Rig r;
    add_lamp_post(r.w, "post", 1.2f, 0.0f, strike_test::lamp(false, -1, 0));
    r.s.pole = strike_test::pole(true, 600, 3);
    StrikeLiving pigeon;
    pigeon.id = "pigeon";
    pigeon.radius = 0.12f;
    pigeon.at = Vec2{1.7f, 0.12f};    // on the ground beside the post, just past the arc's edge (her lower shoulder)
    r.w.living.push_back(pigeon);
    r.place(0.0f, 0.0f);
    r.s.pole = strike_test::pole(true, 600, 3);
    const SweepArc a = make_sweep_arc(r.b.pos, 1, false, 0.0f, r.p);
    const float d = distance_to_arc(a, pigeon.at) - pigeon.radius;
    ST_EXPECT(d > 0.0f && d <= 0.25f);   // outside the arc, inside the margin
    r.step(strike_test::strike_press());
    ST_EXPECT(r.until(StrikeEventKind::CheckSwing, strike_test::none(), 20) == 3);
    ST_EXPECT(r.s.phase == StrikePhase::Gather);
    for (std::int32_t n = 0; n < 40; ++n) r.step(strike_test::none());
    ST_EXPECT(r.logged(StrikeEventKind::Contact) == 0 && r.logged(StrikeEventKind::Kindle) == 0);
    ST_EXPECT(!r.w.lamps[0].lit);   // nothing passed
    ST_EXPECT(r.s.phase == StrikePhase::Idle);
    // the pigeon walks 0.3 m farther: the sweep meets the port
    r.w.living[0].at.x = 1.9f;
    r.log.clear();
    r.step(strike_test::strike_press());
    ST_EXPECT(r.until(StrikeEventKind::Contact, strike_test::none(), 20) > 0);
    ST_EXPECT(r.get(StrikeEventKind::Contact).contact == StrikeContact::FlameGives && r.w.lamps[0].lit);
    // the plant: a living thing inside the capsule + 0.25 gathers too
    Rig q;
    strike_test::add_iron(q.w, Vec2{0.0f, 1.0f}, false, true);
    StrikeLiving cat_on_post;
    cat_on_post.at = Vec2{0.3f, 1.2f};
    q.w.living.push_back(cat_on_post);
    q.place(0.0f, 2.0f);
    q.step(strike_test::strike_press(true));
    ST_EXPECT(q.had(StrikeEventKind::CheckSwing) && !q.had(StrikeEventKind::PlantLatch));
    // the capsule's margin (review finding 4): a living thing (radius 0.15) 0.15 m outside the capsule's
    // side gathers; 0.35 m outside it does not, and the iron latches
    const float side = q.p.plant_half_width;
    for (std::int32_t k = 0; k < 2; ++k) {
        Rig m;
        strike_test::add_iron(m.w, Vec2{0.0f, 1.0f}, false, true);
        StrikeLiving beside;
        beside.radius = 0.15f;
        beside.at = Vec2{side + (k == 0 ? 0.15f : 0.35f) + beside.radius, 1.5f};
        m.w.living.push_back(beside);
        m.place(0.0f, 2.0f);
        ST_EXPECT_NEAR(distance_to_capsule(m.b.pos, beside.at, m.p) - beside.radius, k == 0 ? 0.15f : 0.35f, 1e-4);
        m.step(strike_test::strike_press(true));
        if (k == 0) {
            ST_EXPECT(m.had(StrikeEventKind::CheckSwing) && !m.had(StrikeEventKind::PlantLatch));
        } else {
            ST_EXPECT(!m.had(StrikeEventKind::CheckSwing) && m.had(StrikeEventKind::PlantLatch));
        }
    }
}

ST_TEST(strike_A10_7_bird_on_a_crown_and_A9_5_absent_fixture_are_not_targets) {
    Rig r;
    const std::int32_t iron = strike_test::add_iron(r.w, Vec2{0.0f, 1.0f}, false, true);
    r.w.points[static_cast<std::size_t>(iron)].bird = true;
    ST_EXPECT(find_plant_iron(r.w, Vec2{0.0f, 2.0f}, r.p) < 0);
    r.w.points[static_cast<std::size_t>(iron)].bird = false;
    ST_EXPECT(find_plant_iron(r.w, Vec2{0.0f, 2.0f}, r.p) == iron);
    r.w.points[static_cast<std::size_t>(iron)].present = false;   // an awning arm rolled in
    ST_EXPECT(find_plant_iron(r.w, Vec2{0.0f, 2.0f}, r.p) < 0);
}

// ---- R2 (the designer, 2026-11-28; DIRECTOR_NOTES 22): a bounce never ends in a punishment ----
// A landing that follows a spring (a plant resolved in the same airborne stretch) is light up to a fall of
// FeelStrike::spring_light_fall (1.6 m) below the stretch's apex, a perfect spring's extra height not
// counted; beyond it the ordinary hard-landing rule applies.

namespace strike_test {
struct SpringLanding {
    std::int32_t resolve = -1;          // the step of the resolve (1-based)
    bool perfect = false;
    bool landed = false;
    BodyEvent landing;                  // the Landed event
    std::int32_t recovery = -1;         // recovery_left on the landing step
    float apex = -100.0f;               // the highest feet after the spring
    std::int32_t launches = 0;          // TookOff(Launch) events (one per spring)
};
// A 0.6 m bollard at x 0 standing on y 0; the floor under it at floor_y (0, or -2.0: "a further drop").
// She falls from rest at feet 1.6 (1.0 m above the bollard's top) and presses the plant on step `press`.
// hitch: an air sweep is pressed 23 steps after the resolve, near the apex, at a bell beside her (a hitch after
// the spring lifts her higher in the same stretch). Pass J: an ordinary spring's 1.0 m rise now takes 31 steps
// (was 48), so the old 36 of 48 (three quarters of the rise) is 23 of 31.
SpringLanding spring_landing(std::int32_t press, float floor_y, bool hitch = false) {
    Rig r;
    r.c.segments[0].a.y = floor_y;
    r.c.segments[0].b.y = floor_y;
    add_bollard(r.w, "bollard", 0.0f, 0.0f);
    if (hitch) add_bell(r.w, "bell", Vec2{1.2f, 2.6f});
    r.place(0.0f, 1.6f);
    SpringLanding out;
    for (std::int32_t n = 1; n <= 900; ++n) {
        BodyInput in = none();
        if (n == press) in = strike_press(true);
        if (hitch && out.resolve > 0 && n == out.resolve + 23) in = strike_press(false);
        r.step(in);
        for (std::int32_t i = 0; i < r.bev.count; ++i) {
            const BodyEvent& e = r.bev.items[static_cast<std::size_t>(i)];
            if (e.kind == BodyEventKind::TookOff && e.detail == static_cast<std::uint8_t>(TakeoffKind::Launch)) ++out.launches;
            if (e.kind == BodyEventKind::Landed && !out.landed) {
                out.landed = true;
                out.landing = e;
                out.recovery = r.b.recovery_left;
            }
        }
        if (r.had(StrikeEventKind::PlantResolve)) {
            out.resolve = n;
            out.perfect = r.get(StrikeEventKind::PlantResolve).perfect;
        }
        if (out.resolve > 0 && !out.landed) out.apex = max_of(out.apex, r.b.pos.y);
        if (out.landed) break;
    }
    return out;
}
}  // namespace strike_test

ST_TEST(spring_R2_ordinary_spring_off_a_0_6_m_bollard_lands_light) {
    const FeelStrike p;
    ST_EXPECT(p.spring_light_fall == 1.6f);
    const strike_test::SpringLanding s = strike_test::spring_landing(1, 0.0f);
    ST_EXPECT(s.resolve > 11 && !s.perfect && s.launches == 1 && s.landed);
    ST_EXPECT_NEAR(s.apex, 1.6f, 0.01);                      // the bollard's top + 1.00: a 1.6 m fall to the floor
    ST_EXPECT(s.landing.speed >= FeelBody{}.hard_landing_speed);  // by speed alone this landing would be hard (pass J: 12.7) ...
    ST_EXPECT(s.landing.detail == static_cast<std::uint8_t>(LandingClass::Light));   // ... after a spring it is light
    ST_EXPECT(s.landing.spring == 1);                       // marked: after an ordinary spring
    ST_EXPECT_EQ(s.recovery, FeelBody{}.light_recovery_steps);
    // a hitch after the spring keeps it a spring landing (the same airborne stretch); its extra rise counts
    const strike_test::SpringLanding h = strike_test::spring_landing(1, 0.0f, true);
    ST_EXPECT(h.resolve > 0 && h.landed && h.apex > s.apex + 0.05f);   // the hitch lifted her
    if (h.apex - 0.0f <= p.spring_light_fall + spring_fall_tolerance) {
        ST_EXPECT(h.landing.detail == static_cast<std::uint8_t>(LandingClass::Light) && h.landing.spring == 1);
    } else {
        ST_EXPECT(h.landing.spring == 0);
    }
}

ST_TEST(spring_R2_perfect_spring_off_a_0_6_m_bollard_lands_light) {
    const strike_test::SpringLanding probe = strike_test::spring_landing(1, 0.0f);
    ST_EXPECT(probe.resolve > 11);
    for (std::int32_t before = 0; before <= 10; before += 5) {
        const strike_test::SpringLanding s = strike_test::spring_landing(probe.resolve - before, 0.0f);
        ST_EXPECT(s.resolve == probe.resolve && s.perfect && s.landed);
        ST_EXPECT_NEAR(s.apex, 1.95f, 0.01);                 // top + 1.35: 1.95 m above the floor
        ST_EXPECT(s.landing.speed >= probe.landing.speed);   // a fall at least as hard as the ordinary one (both reach the
                                                             // terminal 18 m/s under the rework's fall) ...
        ST_EXPECT(s.landing.detail == static_cast<std::uint8_t>(LandingClass::Light));   // ... still light
        ST_EXPECT(s.landing.spring == 2);
        ST_EXPECT_EQ(s.recovery, FeelBody{}.light_recovery_steps);
    }
}

ST_TEST(spring_R2_spring_then_a_2_0_m_further_drop_lands_hard) {
    const strike_test::SpringLanding probe = strike_test::spring_landing(1, -2.0f);
    ST_EXPECT(probe.resolve > 11 && !probe.perfect && probe.landed);
    ST_EXPECT(probe.landing.detail == static_cast<std::uint8_t>(LandingClass::Hard));   // vx 0: hard, not a roll
    ST_EXPECT(probe.landing.spring == 0);                    // the ordinary rule: no spring mark
    ST_EXPECT_EQ(probe.recovery, FeelBody{}.hard_recovery_steps);
    const strike_test::SpringLanding perfect = strike_test::spring_landing(probe.resolve, -2.0f);
    ST_EXPECT(perfect.perfect && perfect.landed);
    ST_EXPECT(perfect.landing.detail == static_cast<std::uint8_t>(LandingClass::Hard) && perfect.landing.spring == 0);
}

ST_TEST(spring_R2_a_jump_or_fixed_arc_with_no_spring_is_unchanged) {
    // A deep fall with no spring: a walk-off and a fixed arc (a vault flight or a hitch: launch_body with no plant) land
    // by the ordinary rule; only a plant's spring marks the stretch. The rework's ordinary rule makes a landing hard only
    // deeper than hard_landing_drop (2.5 m) below where she left the ground, so the fall here is 2.6 m.
    for (std::int32_t kind = 0; kind < 2; ++kind) {
        strike_test::Rig r;
        if (kind == 0) {
            // a 1.6 m ledge ending at x 0, the floor at 0 beyond; she walks off it
            r.c.segments.clear();
            CollisionSegment top;
            top.a = Vec2{-50.0f, 2.6f};
            top.b = Vec2{0.0f, 2.6f};
            top.safe = true;
            CollisionSegment wall = top;
            wall.a = Vec2{0.0f, 0.0f};
            CollisionSegment floor = top;
            floor.a = Vec2{0.0f, 0.0f};
            floor.b = Vec2{50.0f, 0.0f};
            r.c.segments.push_back(top);
            r.c.segments.push_back(wall);
            r.c.segments.push_back(floor);
            r.place(-0.4f, 2.6f);
        } else {
            r.place(0.0f, 2.6f);   // airborne 2.6 m above the floor, then a fixed arc with no rise
            launch_body(r.b, r.bt, 0.0f, 0.0f, r.bev);
        }
        BodyInput in = strike_test::none();
        in.move = kind == 0 ? 0.3f : 0.0f;   // a slow walk off the edge: no roll
        BodyEvent landing;
        bool landed = false;
        for (std::int32_t n = 0; n < 600 && !landed; ++n) {
            r.step(landed ? strike_test::none() : in);
            for (std::int32_t i = 0; i < r.bev.count; ++i) {
                if (r.bev.items[static_cast<std::size_t>(i)].kind == BodyEventKind::Landed) {
                    landing = r.bev.items[static_cast<std::size_t>(i)];
                    landed = true;
                }
            }
        }
        ST_EXPECT(landed && landing.speed >= FeelBody{}.hard_landing_speed);  // the rework: 15 (pass J 12.7)
        ST_EXPECT(landing.detail == static_cast<std::uint8_t>(LandingClass::Hard) && landing.spring == 0);
        ST_EXPECT(r.b.spring == 0);
    }
}

// ---- R10 the cap and the put-out ----

ST_TEST(strike_R10_cap_held_72_steps_at_a_lamp_puts_it_out_with_no_meeting) {
    Rig r;
    add_lamp_post(r.w, "post", 1.0f, 0.0f, strike_test::lamp(true, 1200, 1));
    r.place(0.0f, 0.0f);
    r.s.pole = strike_test::pole(true, 600, 7);
    BodyInput hold;
    hold.cap_held = true;
    BodyInput press = hold;
    press.cap_pressed = true;
    std::int32_t put_out_at = -1;
    for (std::int32_t n = 1; n <= 80; ++n) {
        r.step(n == 1 ? press : hold);
        if (r.had(StrikeEventKind::PutOut)) {
            put_out_at = n;
            break;
        }
    }
    ST_EXPECT(put_out_at == 72);
    ST_EXPECT(!r.w.lamps[0].lit);
    ST_EXPECT(r.logged(StrikeEventKind::Contact) == 0 && r.logged(StrikeEventKind::Kindle) == 0);
    ST_EXPECT(r.logged(StrikeEventKind::Cap) == 0);
    ST_EXPECT(r.s.pole.lit && r.s.pole.hour_min == 600 && r.s.pole.kindled == 7);   // no meeting first
    // releasing after the put-out does nothing more
    r.step(strike_test::none());
    ST_EXPECT(r.logged(StrikeEventKind::Cap) == 0);
}

ST_TEST(strike_R10_a_tap_caps) {
    Rig r;
    add_lamp_post(r.w, "post", 1.0f, 0.0f, strike_test::lamp(true, 1200, 1));
    r.place(0.0f, 0.0f);
    r.s.pole = strike_test::pole(true, 600, 7);
    BodyInput press;
    press.cap_pressed = true;
    press.cap_held = true;
    r.step(press);
    ST_EXPECT(!r.had(StrikeEventKind::Cap));   // at a lamp: tap or hold is told by the hold
    r.step(strike_test::none());
    ST_EXPECT(r.had(StrikeEventKind::Cap) && !r.s.pole.lit);
    ST_EXPECT(r.w.lamps[0].lit);
    // away from lamps (or in the air) the cap acts on the press step
    Rig q;
    q.place(10.0f, 3.0f);
    q.s.pole = strike_test::pole(true, 600, 7);
    q.step(press);
    ST_EXPECT(q.had(StrikeEventKind::Cap) && !q.s.pole.lit);
    // held 71 steps and released: a cap, the lamp still burns
    Rig h;
    add_lamp_post(h.w, "post", 1.0f, 0.0f, strike_test::lamp(true, 1200, 1));
    h.place(0.0f, 0.0f);
    h.s.pole = strike_test::pole(true, 600, 7);
    BodyInput held;
    held.cap_held = true;
    for (std::int32_t n = 1; n <= 71; ++n) h.step(n == 1 ? press : held);
    h.step(strike_test::none());
    ST_EXPECT(h.had(StrikeEventKind::Cap) && h.w.lamps[0].lit && h.logged(StrikeEventKind::PutOut) == 0);
    // more than 1.2 m away the press caps at once
    Rig f;
    add_lamp_post(f.w, "post", 1.3f, 0.0f, strike_test::lamp(true, 1200, 1));
    f.place(0.0f, 0.0f);
    f.step(press);
    ST_EXPECT(f.had(StrikeEventKind::Cap));
}

ST_TEST(strike_R10_cap_held_then_a_strike_at_a_lit_lamp_is_a_tap_then_a_copy) {
    // review finding 0: K pressed at a lit lamp in put-out range waits to be told tap from hold; J pressed
    // 3 steps later with K still held must cap first and then copy, never overwrite the lamp.
    Rig r;
    add_lamp_post(r.w, "post", 1.2f, 0.0f, strike_test::lamp(true, 600, 1));   // older lamp, 10:00
    r.place(0.0f, 0.0f);
    r.s.pole = strike_test::pole(true, 1200, 50);                               // lit pole, 20:00
    BodyInput k_press;
    k_press.cap_pressed = true;
    k_press.cap_held = true;
    BodyInput k_held;
    k_held.cap_held = true;
    r.step(k_press);
    ST_EXPECT(r.s.cap_holding && !r.had(StrikeEventKind::Cap));
    r.step(k_held);
    r.step(k_held);
    BodyInput j_with_k = strike_test::strike_press();
    j_with_k.cap_held = true;
    r.step(j_with_k);
    ST_EXPECT(r.had(StrikeEventKind::Cap) && !r.s.pole.lit && !r.s.cap_holding);   // the hood closed on the press
    ST_EXPECT(r.until(StrikeEventKind::Contact, k_held, 20) > 0);
    const StrikeEvent& c = r.get(StrikeEventKind::Contact);
    ST_EXPECT(c.contact == StrikeContact::PoleTakesCopy && c.hour_min == 600);
    ST_EXPECT(r.w.lamps[0].lit && r.w.lamps[0].hour_min == 600 && r.w.lamps[0].kindled == 1);   // unchanged
    ST_EXPECT(r.s.pole.lit && r.s.pole.hour_min == 600);
    // K still held after the copy: no put-out, no second cap
    for (std::int32_t n = 0; n < 100; ++n) r.step(k_held);
    ST_EXPECT(r.logged(StrikeEventKind::PutOut) == 0 && r.logged(StrikeEventKind::Cap) == 1);
    // the same in the air (a plant started while the hold waits is impossible: she must stand to hold)
}

// R3 (the designer, 2026-11-28; DIRECTOR_NOTES 22): a rolled chord never eats the pole's hour. With a LIT
// pole, a cap pressed AFTER the strike (on its press step or later) and up to its contact step acts after
// the meeting: the flame gives, then the hood closes. (This replaces round 2's
// strike_R10_strike_then_cap_inside_the_startup_is_a_tap_then_a_copy, which capped first.)
namespace strike_test {
struct ChordRun {
    std::vector<StrikeEvent> log;
    StrikeLamp lamp;
    PoleFlame pole;
    bool pole_lit_until_contact = true;   // the pole kept 05:00 on every step before the contact
    std::int32_t contact_at = -1;         // index of the first Contact in log
    std::int32_t cap_at = -1;             // index of the first Cap in log
};
// J on step 1; K tapped `lag` steps after it (lag 0: J and K on the same step; lag < 0: K -lag steps before J).
ChordRun chord(float lamp_x, std::int32_t lag, bool pole_lit) {
    Rig r;
    add_lamp_post(r.w, "post", lamp_x, 0.0f, lamp(true, 600, 1));   // lit 10:00, older than the pole
    r.place(0.0f, 0.0f);
    r.s.pole = pole_lit ? pole(true, 300, 50) : pole(false, -1, 0);  // lit pole 05:00 (or capped)
    ChordRun out;
    const std::int32_t j_step = lag < 0 ? 1 - lag : 1;
    const std::int32_t k_step = lag < 0 ? 1 : 1 + lag;
    for (std::int32_t n = 1; n <= 140; ++n) {
        BodyInput in = none();
        if (n == j_step) in = strike_press();
        if (n == k_step) {
            in.cap_pressed = true;
            in.cap_held = true;
        }
        const bool before_contact = out.contact_at < 0;
        r.step(in);
        for (std::int32_t i = 0; i < r.sev.count; ++i) {
            const StrikeEvent& e = r.sev.items[static_cast<std::size_t>(i)];
            if (e.kind == StrikeEventKind::Contact && out.contact_at < 0) out.contact_at = static_cast<std::int32_t>(out.log.size());
            if (e.kind == StrikeEventKind::Cap && out.cap_at < 0) out.cap_at = static_cast<std::int32_t>(out.log.size());
            out.log.push_back(e);
        }
        if (before_contact && out.contact_at < 0 && pole_lit && !(r.s.pole.lit && r.s.pole.hour_min == 300)) {
            out.pole_lit_until_contact = false;
        }
    }
    out.lamp = r.w.lamps[0];
    out.pole = r.s.pole;
    return out;
}
std::int32_t count_of(const std::vector<StrikeEvent>& log, StrikeEventKind k) {
    std::int32_t n = 0;
    for (const StrikeEvent& e : log) n += e.kind == k ? 1 : 0;
    return n;
}
}  // namespace strike_test

ST_TEST(strike_R3_lit_pole_cap_0_to_3_steps_after_the_strike_gives_then_caps) {
    // a lamp in put-out range (1.2 m: the press would wait to be told tap from hold) and one beyond it (1.3 m:
    // the press would cap at once; ruling 3's lower shoulder reaches a 2.2 m port up to 1.34 m away); the sweep's
    // contact is on the strike's 4th step (startup 3), so lag 3 presses the cap on the contact step itself
    for (float lamp_x : {1.2f, 1.3f}) {
        for (std::int32_t lag = 0; lag <= 3; ++lag) {
            const strike_test::ChordRun c = strike_test::chord(lamp_x, lag, true);
            ST_EXPECT(c.contact_at >= 0 && c.cap_at >= 0);
            ST_EXPECT(c.contact_at < c.cap_at);                       // the meeting first, then the hood
            ST_EXPECT(c.pole_lit_until_contact);                       // the pole's 05:00 waited for the meeting
            const StrikeEvent& m = c.log[static_cast<std::size_t>(c.contact_at < 0 ? 0 : c.contact_at)];
            ST_EXPECT(m.contact == StrikeContact::FlameGives && m.hour_min == 300);   // the pole gave 05:00
            ST_EXPECT(c.lamp.lit && c.lamp.hour_min == 300);           // the lamp burns the pole's hour
            ST_EXPECT(!c.pole.lit && c.pole.hour_min == -1);           // then capped; it never took 10:00
            for (const StrikeEvent& e : c.log) {
                ST_EXPECT(e.contact != StrikeContact::PoleTakesCopy && e.contact != StrikeContact::PoleTakesFromYounger);
            }
            ST_EXPECT_EQ(strike_test::count_of(c.log, StrikeEventKind::Cap), 1);
            ST_EXPECT_EQ(strike_test::count_of(c.log, StrikeEventKind::PutOut), 0);
        }
    }
}

ST_TEST(strike_R3_cap_pressed_1_step_before_the_strike_caps_at_once_no_give) {
    for (float lamp_x : {1.2f, 1.3f}) {
        const strike_test::ChordRun c = strike_test::chord(lamp_x, -1, true);
        ST_EXPECT(c.cap_at >= 0 && c.contact_at >= 0 && c.cap_at < c.contact_at);   // the cap wins: capped first
        for (const StrikeEvent& e : c.log) ST_EXPECT(e.contact != StrikeContact::FlameGives);   // 05:00 never given
        const StrikeEvent& m = c.log[static_cast<std::size_t>(c.contact_at < 0 ? 0 : c.contact_at)];
        ST_EXPECT(m.contact == StrikeContact::PoleTakesCopy && m.hour_min == 600);   // the capped pole copies
        ST_EXPECT(c.lamp.lit && c.lamp.hour_min == 600 && c.lamp.kindled == 1);     // the lamp unchanged
        ST_EXPECT_EQ(strike_test::count_of(c.log, StrikeEventKind::Cap), 1);
    }
}

ST_TEST(strike_R3_capped_pole_cap_after_the_strike_changes_nothing) {
    // a capped pole: the cap pressed after the strike acts as before (the pole is capped anyway; the sweep
    // copies the lamp)
    for (float lamp_x : {1.2f, 1.3f}) {
        for (std::int32_t lag = 0; lag <= 3; ++lag) {
            const strike_test::ChordRun c = strike_test::chord(lamp_x, lag, false);
            ST_EXPECT(c.contact_at >= 0);
            const StrikeEvent& m = c.log[static_cast<std::size_t>(c.contact_at < 0 ? 0 : c.contact_at)];
            ST_EXPECT(m.contact == StrikeContact::PoleTakesCopy && m.hour_min == 600);
            ST_EXPECT(c.lamp.lit && c.lamp.hour_min == 600 && c.lamp.kindled == 1);
        }
    }
}

// ---- R1.4 / A6 the meeting ----

ST_TEST(strike_R1_4_the_taker_is_kindled_on_the_contact_step) {
    Rig r;
    const std::int32_t pa = strike_test::add_port(r.w, Vec2{1.0f, 2.0f}, strike_test::lamp(true, 300, 1));
    const std::int32_t pb = strike_test::add_port(r.w, Vec2{1.0f, 2.1f}, strike_test::lamp(true, 900, 2));
    r.w.points[static_cast<std::size_t>(pb)].present = false;
    r.place(0.0f, 0.0f);
    // copy: a capped pole sweeps lamp A
    r.step(strike_test::strike_press());
    ST_EXPECT(r.until(StrikeEventKind::Contact, strike_test::none(), 20) > 0);
    const StrikeEvent* c = r.find(StrikeEventKind::Contact);
    ST_EXPECT(c != nullptr && c->point == pa && c->contact == StrikeContact::PoleTakesCopy && c->hour_min == 300);
    const StrikeEvent* k = r.find(StrikeEventKind::Kindle);
    ST_EXPECT(k != nullptr && k->target == StrikeTargetKind::Pole && k->step == c->step);
    ST_EXPECT(r.s.pole.lit && r.s.pole.hour_min == 300 && r.s.pole.kindled == r.b.step);
    // the pole is now the youngest flame in play
    for (const StrikeLamp& l : r.w.lamps) ST_EXPECT(r.s.pole.kindled > l.kindled);
    // paste: lamp B (older than the pole) takes the pole's hour, kindled on that step
    r.w.points[static_cast<std::size_t>(pa)].present = false;
    r.w.points[static_cast<std::size_t>(pb)].present = true;
    for (std::int32_t n = 0; n < 30; ++n) r.step(strike_test::none());
    r.step(strike_test::strike_press());
    ST_EXPECT(r.until(StrikeEventKind::Contact, strike_test::none(), 20) > 0);
    c = r.find(StrikeEventKind::Contact);
    ST_EXPECT(c != nullptr && c->point == pb && c->contact == StrikeContact::FlameGives);
    k = r.find(StrikeEventKind::Kindle);
    ST_EXPECT(k != nullptr && k->target == StrikeTargetKind::Port && k->point == pb && k->step == r.b.step);
    ST_EXPECT(r.w.lamps[1].hour_min == 300 && r.w.lamps[1].kindled == r.b.step);
    ST_EXPECT(r.w.lamps[1].kindled > r.s.pole.kindled);   // the taker is the youngest
}

ST_TEST(strike_A6_meeting_grammar_rows) {
    using strike_test::lamp;
    using strike_test::pole;
    ST_EXPECT(preview_meeting(pole(true, 600, 5), lamp(false, -1, 0)) == MeetingKind::PoleGives);            // takes (fwump)
    ST_EXPECT(preview_meeting(pole(false, -1, 0), lamp(true, 600, 5)) == MeetingKind::PoleTakes);            // a copy (fwip)
    ST_EXPECT(preview_meeting(pole(true, 600, 9), lamp(true, 700, 5)) == MeetingKind::PoleGives);            // older lamp
    ST_EXPECT(preview_meeting(pole(true, 600, 5), lamp(true, 700, 9)) == MeetingKind::PoleTakesFromYounger); // younger lamp
    ST_EXPECT(preview_meeting(pole(false, -1, 0), lamp(false, -1, 0)) == MeetingKind::Nothing);              // dry tock
    StrikeLamp fixed = lamp(true, 1127, 0);   // grandfather's lantern, 18:47
    fixed.fixed = true;
    ST_EXPECT(preview_meeting(pole(false, -1, 0), fixed) == MeetingKind::PoleTakes);   // the pole takes 18:47
    ST_EXPECT(preview_meeting(pole(true, 600, 9), fixed) == MeetingKind::Nothing);     // it takes from no one
    StrikeLamp picky = lamp(false, -1, 0);   // takes only 20:00..22:00
    picky.takes_from_min = 1200;
    picky.takes_to_min = 1320;
    ST_EXPECT(preview_meeting(pole(true, 600, 9), picky) == MeetingKind::Refused);
    ST_EXPECT(preview_meeting(pole(true, 1250, 9), picky) == MeetingKind::PoleGives);
    StrikeLamp night = lamp(false, -1, 0);   // a window over midnight: 23:00..01:00
    night.takes_from_min = 1380;
    night.takes_to_min = 60;
    ST_EXPECT(preview_meeting(pole(true, 30, 9), night) == MeetingKind::PoleGives);
    ST_EXPECT(preview_meeting(pole(true, 120, 9), night) == MeetingKind::Refused);
    // applied: a refusal changes nothing and is reported as the "no"
    PoleFlame pl = pole(true, 600, 9);
    MeetingResult m = apply_meeting(pl, picky, 77);
    ST_EXPECT(m.contact == StrikeContact::Refused && !picky.lit && !m.lamp_kindled && pl.kindled == 9);
    StrikeLamp young = lamp(true, 700, 20);
    m = apply_meeting(pl, young, 78);
    ST_EXPECT(m.contact == StrikeContact::PoleTakesFromYounger && pl.hour_min == 700 && pl.kindled == 78 && m.pole_kindled);
    // the refusal played through a sweep emits Refuse with the "no" contact
    Rig r;
    strike_test::add_port(r.w, Vec2{1.0f, 2.0f}, picky);
    r.place(0.0f, 0.0f);
    r.s.pole = pole(true, 600, 3);
    r.step(strike_test::strike_press());
    ST_EXPECT(r.until(StrikeEventKind::Refuse, strike_test::none(), 20) > 0);
    ST_EXPECT(r.get(StrikeEventKind::Refuse).contact == StrikeContact::Refused && r.logged(StrikeEventKind::Kindle) == 0);
}

// ---- A2.5 bells and swinging signs ----

ST_TEST(strike_A2_5_bell_sings_and_sign_swings) {
    Rig r;
    const std::int32_t bell = add_bell(r.w, "bell", Vec2{1.0f, 2.2f});
    r.place(0.0f, 0.0f);
    r.step(strike_test::strike_press());
    ST_EXPECT(r.until(StrikeEventKind::Contact, strike_test::none(), 20) > 0);
    const StrikeEvent* e = r.find(StrikeEventKind::Contact);
    ST_EXPECT(e != nullptr && e->target == StrikeTargetKind::Bell && e->contact == StrikeContact::Bell && e->point == bell);
    ST_EXPECT(e != nullptr && e->strength > 0.0f && e->strength <= 1.0f);
    // A8.3: it swings on its bracket, 2-3 s
    float peak = 0.0f;
    for (std::int32_t n = 0; n < 240; ++n) {
        r.step(strike_test::none());
        peak = max_of(peak, std::fabs(r.s.swing_angle[static_cast<std::size_t>(bell)]));
    }
    ST_EXPECT(peak > 0.05f);
    for (std::int32_t n = 0; n < 120; ++n) r.step(strike_test::none());
    ST_EXPECT(std::fabs(r.s.swing_angle[static_cast<std::size_t>(bell)]) < 0.05f * peak + 1e-4f);
    Rig s;
    const std::int32_t sign = add_sign(s.w, "sign", Vec2{1.0f, 2.0f});
    s.place(0.0f, 0.0f);
    s.step(strike_test::strike_press());
    ST_EXPECT(s.until(StrikeEventKind::Contact, strike_test::none(), 20) > 0);
    e = s.find(StrikeEventKind::Contact);
    ST_EXPECT(e != nullptr && e->target == StrikeTargetKind::Sign && e->contact == StrikeContact::Sign && e->point == sign);
    s.step(strike_test::none());
    ST_EXPECT(s.s.swing_vel[static_cast<std::size_t>(sign)] != 0.0f);
}

// ---- 2.5 timing ----

ST_TEST(strike_2_5_sweep_startup_3_active_8_recovery_14_rearm_6) {
    Rig r;   // nothing to strike: the whiff ends the active window
    r.place(0.0f, 0.0f);
    r.step(strike_test::strike_press());              // step 1
    ST_EXPECT(r.s.phase == StrikePhase::Sweep && r.s.phase_steps == 1);
    r.step(strike_test::strike_press());              // step 2: a press in the startup ...
    std::int32_t whiff = -1;
    for (std::int32_t n = 3; n <= 15; ++n) {
        r.step(strike_test::none());
        if (r.had(StrikeEventKind::Whiff)) whiff = n;
    }
    ST_EXPECT(whiff == 11);                           // 3 + 8
    ST_EXPECT(r.s.phase == StrikePhase::Sweep);       // ... has expired by now (13 steps)
    r.step(strike_test::strike_press());              // step 16 = recovery step 5: buffered
    ST_EXPECT(r.s.phase_steps == 16);
    r.step(strike_test::none());                      // step 17 = recovery step 6: the next strike starts
    ST_EXPECT(r.s.phase == StrikePhase::Sweep && r.s.phase_steps == 1);
    // with no new press, the recovery ends on its step 14 (step 25)
    Rig q;
    q.place(0.0f, 0.0f);
    q.step(strike_test::strike_press());
    std::int32_t idle_at = -1;
    for (std::int32_t n = 2; n <= 40 && idle_at < 0; ++n) {
        q.step(strike_test::none());
        if (q.s.phase == StrikePhase::Idle) idle_at = n;
    }
    ST_EXPECT(idle_at == 25);
    // a jump cancels the recovery
    Rig j;
    j.place(0.0f, 0.0f);
    j.step(strike_test::strike_press());
    for (std::int32_t n = 2; n <= 12; ++n) j.step(strike_test::none());
    BodyInput jump;
    jump.jump_pressed = true;
    jump.jump_held = true;
    j.step(jump);
    ST_EXPECT(j.s.phase == StrikePhase::Idle && j.b.phase == BodyPhase::Airborne);
}

ST_TEST(strike_2_5_grounded_sweep_keeps_her_running_at_85_percent) {
    Rig r;
    r.place(0.0f, 0.0f);
    BodyInput run;
    run.move = 1.0f;
    for (std::int32_t n = 0; n < 40; ++n) r.step(run);
    const float v = r.bt.p.run_speed;
    ST_EXPECT_NEAR(r.b.vel.x, v, 1e-4);
    BodyInput sw = run;
    sw.strike_pressed = true;
    r.step(sw);
    for (std::int32_t n = 0; n < 20; ++n) {
        ST_EXPECT(r.b.vel.x <= r.p.sweep_run_mult * v + 1e-4f);
        ST_EXPECT(r.b.vel.x >= r.p.sweep_run_mult * v - 1e-4f);
        r.step(run);
    }
    for (std::int32_t n = 0; n < 40; ++n) r.step(run);
    ST_EXPECT_NEAR(r.b.vel.x, v, 1e-4);
}

ST_TEST(strike_A2_6_hitch_once_per_fixture_per_breath) {
    Rig r;
    const std::int32_t bell = add_bell(r.w, "bell", Vec2{0.9f, 4.0f});
    r.place(0.0f, 4.0f);   // in the air beside the bell
    r.step(strike_test::strike_press());
    ST_EXPECT(r.until(StrikeEventKind::Hitch, strike_test::none(), 12) > 0);
    ST_EXPECT(r.get(StrikeEventKind::Hitch).point == bell);
    ST_EXPECT_NEAR(r.b.vel.y, r.p.hitch_vy, 1e-5);  // the rework: hitch_vy 3.8 (the old 0.115 m lift under its rise)
    ST_EXPECT(r.b.arc == ArcKind::Fixed);
    // the same bell again in the same airborne stretch: it sings, no second hitch
    for (std::int32_t n = 0; n < 20; ++n) r.step(strike_test::none());
    ST_EXPECT(r.b.phase == BodyPhase::Airborne);
    r.b.pos.y = 4.0f;
    r.step(strike_test::strike_press());
    ST_EXPECT(r.until(StrikeEventKind::Contact, strike_test::none(), 12) > 0);
    ST_EXPECT(!r.had(StrikeEventKind::Hitch));
    ST_EXPECT(r.logged(StrikeEventKind::Hitch) == 1);
    // grounded: a new breath; the next airborne connect hitches again
    for (std::int32_t n = 0; n < 400 && !body_grounded(r.b); ++n) r.step(strike_test::none());
    r.step(strike_test::none());
    r.place(0.0f, 4.0f);
    for (std::int32_t n = 0; n < 30; ++n) r.step(strike_test::none());
    r.b.pos.y = 4.0f;
    r.b.vel.y = -0.5f;
    r.step(strike_test::strike_press());
    ST_EXPECT(r.until(StrikeEventKind::Hitch, strike_test::none(), 12) > 0);
}

// ---- A9 strike points per asset ----

ST_TEST(strike_A9_2_check_world_patch_window_and_data) {
    const FeelStrike p;
    StrikeWorld w;
    add_lamp_post(w, "post", 10.0f, 0.0f, strike_test::lamp(true, 600, 0));
    std::vector<std::string> msgs;
    ST_EXPECT(check_strike_world(w, p, msgs) == 0);
    w.points[0].patch = 0.10f;
    StrikeWindow win;
    win.id = "seamstress";
    win.anchor = Vec2{10.0f, 3.0f};   // 0.4 m above the crown
    w.windows.push_back(win);
    msgs.clear();
    const std::int32_t n = check_strike_world(w, p, msgs);
    ST_EXPECT(n >= 2);
    bool patch = false;
    bool window = false;
    for (const std::string& m : msgs) {
        patch = patch || contains(m, "below 0.12");
        window = window || contains(m, "seamstress");
    }
    ST_EXPECT(patch && window);
    w.windows[0].occupied = false;
    w.points[0].patch = 0.12f;
    msgs.clear();
    ST_EXPECT(check_strike_world(w, p, msgs) == 0);
    w.points[1].lamp = 5;
    msgs.clear();
    ST_EXPECT(check_strike_world(w, p, msgs) == 1);
    // 2.6: the post's layout
    StrikeWorld w2;
    add_lamp_post(w2, "p", 0.0f, 0.0f, strike_test::lamp(false, -1, 0));
    ST_EXPECT(w2.points[0].id == "p.bar" && !w2.points[0].sweep && w2.points[0].plant && w2.points[0].at.y == 1.4f);
    ST_EXPECT(w2.points[1].id == "p.port" && w2.points[1].sweep && !w2.points[1].plant && w2.points[1].at.y == 2.2f);
    ST_EXPECT(w2.points[2].id == "p.crown" && !w2.points[2].sweep && w2.points[2].plant && w2.points[2].at.y == 2.6f);
    ST_EXPECT(w2.points[3].id == "p.bracket" && !w2.points[3].sweep && w2.points[3].plant && w2.points[3].at.y == 2.1f);
    for (const StrikePoint& pt : w2.points) ST_EXPECT(pt.polish && pt.patch >= 0.12f && pt.asset == 0);
}

ST_TEST(strike_A9_1_parse_strike_point) {
    const char* text =
        "{\"id\": \"awning_arm\", \"kind\": \"iron\", \"at\": [1.5, 2.4], \"sweep\": false, \"plant\": true,"
        " \"polish\": true, \"patch\": 0.14, \"note\": \"re\", \"material\": \"iron\"}";
    json::Value v;
    json::ParseError err;
    ST_EXPECT(json::parse(text, v, err));
    json::Diag diag{"t.json"};
    StrikePoint pt;
    ST_EXPECT(parse_strike_point(v, Vec2{40.0f, 0.0f}, pt, diag));
    ST_EXPECT(pt.id == "awning_arm" && pt.kind == StrikeKind::Iron && !pt.sweep && pt.plant);
    ST_EXPECT_NEAR(pt.at.x, 41.5f, 1e-5);
    ST_EXPECT_NEAR(pt.at.y, 2.4f, 1e-5);
    ST_EXPECT_NEAR(pt.patch, 0.14f, 1e-6);
    ST_EXPECT(pt.note == "re" && pt.material == "iron");
    json::Value bad;
    ST_EXPECT(json::parse("{\"kind\": \"spoon\", \"at\": [0, 0], \"radious\": 1}", bad, err));
    json::Diag d2{"t.json"};
    StrikePoint keep;
    keep.id = "untouched";
    ST_EXPECT(!parse_strike_point(bad, Vec2{}, keep, d2));
    ST_EXPECT(keep.id == "untouched" && d2.errors().size() >= 2);
}

ST_TEST(strike_A9_3_glint_on_entering_reach_and_soft_glint_ahead) {
    Rig r;
    const std::int32_t bell = add_bell(r.w, "bell", Vec2{3.0f, 2.2f});
    const std::int32_t iron = strike_test::add_iron(r.w, Vec2{2.0f, 0.6f}, false, true);
    r.place(0.0f, 0.0f);
    BodyInput walk;
    walk.move = 1.0f;
    walk.walk = true;
    std::int32_t glint_step = -1;
    for (std::int32_t n = 1; n <= 200 && glint_step < 0; ++n) {
        r.step(walk);
        if (r.s.glint_left[static_cast<std::size_t>(bell)] == r.p.glint_steps) glint_step = n;
    }
    ST_EXPECT(glint_step > 0);
    const SweepArc a = make_sweep_arc(r.b.pos, 1, false, 0.0f, r.p);
    ST_EXPECT(point_in_arc(a, r.w.points[static_cast<std::size_t>(bell)].at));
    for (std::int32_t n = 0; n < 4; ++n) r.step(walk);
    ST_EXPECT(r.s.glint_left[static_cast<std::size_t>(bell)] == 0);   // 2 frames, once
    // soft glint: falling toward the iron within 0.4 s
    Rig f;
    const std::int32_t i2 = strike_test::add_iron(f.w, Vec2{0.0f, 0.6f}, false, true);
    f.place(0.0f, 3.0f);
    bool soft = false;
    for (std::int32_t n = 0; n < 80 && !soft; ++n) {
        f.step(strike_test::none());
        soft = f.s.soft_glint[static_cast<std::size_t>(i2)] != 0;
        if (soft) ST_EXPECT(f.b.pos.y - 0.6f > f.p.plant_depth);   // seen before the capsule reaches it
    }
    ST_EXPECT(soft);
    (void)iron;
}

// ---- A8.1 hit-stop: a cap pressed during the freeze is kept; the body buffers the strike ----

ST_TEST(strike_A8_1_hold_keeps_presses_and_moves_nothing) {
    Rig r;
    add_bell(r.w, "bell", Vec2{1.0f, 2.2f});
    r.place(0.0f, 0.0f);
    r.s.pole = strike_test::pole(true, 600, 1);
    const std::uint64_t before = strike_digest(r.s, r.w);
    BodyInput in;
    in.strike_pressed = true;
    in.cap_pressed = true;
    hold_body(r.b, in, r.bt);
    hold_strike(r.s, in);
    ST_EXPECT(r.s.cap_pending);
    for (std::int32_t n = 0; n < 6; ++n) {
        hold_body(r.b, BodyInput{}, r.bt);
        hold_strike(r.s, BodyInput{});
    }
    ST_EXPECT(r.s.phase == StrikePhase::Idle && r.s.pole.lit);
    (void)before;
    r.step(strike_test::none());
    ST_EXPECT(r.s.phase == StrikePhase::Sweep);   // the buffered strike fires after the freeze
    // the kept cap acts too: pressed on the strike's own step with a lit pole, it waits for the sweep's
    // meeting (R3, the designer 2026-11-28: a rolled chord never eats the pole's hour), then closes the hood
    ST_EXPECT(r.until(StrikeEventKind::Cap, strike_test::none(), 12) > 0);
    ST_EXPECT(r.logged(StrikeEventKind::Contact) == 1 && r.logged(StrikeEventKind::Cap) == 1 && !r.s.pole.lit);
    ST_EXPECT(r.log.size() >= 2 && r.log[0].kind == StrikeEventKind::Contact);   // the bell's meeting came first
}

ST_TEST(strike_R10_put_out_at_lokum_held_72_and_never_a_fixed_flame) {
    // Lokum settled 0.8 m away, his candle lit (flame point root + 0.55 m, MECHANIC R3.1): no port, so a
    // sweep never meets it; the cap held 72 steps puts it out (2.2, R10)
    Rig r;
    StrikeLamp candle = strike_test::lamp(true, 330, 0);
    candle.id = "lokum";
    candle.lokum = true;
    candle.flame = Vec2{0.8f, 0.55f};
    r.w.lamps.push_back(candle);
    r.place(0.0f, 0.0f);
    r.s.pole = strike_test::pole(true, 600, 4);
    BodyInput hold;
    hold.cap_held = true;
    BodyInput press = hold;
    press.cap_pressed = true;
    std::int32_t at = -1;
    for (std::int32_t n = 1; n <= 80 && at < 0; ++n) {
        r.step(n == 1 ? press : hold);
        if (r.had(StrikeEventKind::PutOut)) at = n;
    }
    ST_EXPECT(at == 72);
    ST_EXPECT(!r.w.lamps[0].lit && r.get(StrikeEventKind::PutOut).hour_min == 330);
    ST_EXPECT(r.get(StrikeEventKind::PutOut).point == -1);   // no strike point: Lokum's candle
    ST_EXPECT(r.s.pole.lit && r.logged(StrikeEventKind::Cap) == 0);
    // a fixed flame (R1.6: grandfather's lantern) is never put out: the press caps the pole at once
    Rig f;
    StrikeLamp lantern = strike_test::lamp(true, 1127, 0);
    lantern.fixed = true;
    add_lamp_post(f.w, "lantern", 0.8f, 0.0f, lantern);
    f.place(0.0f, 0.0f);
    f.s.pole = strike_test::pole(true, 600, 4);
    f.step(press);
    ST_EXPECT(f.had(StrikeEventKind::Cap) && !f.s.pole.lit);
    for (std::int32_t n = 0; n < 80; ++n) f.step(hold);
    ST_EXPECT(f.w.lamps[0].lit && f.logged(StrikeEventKind::PutOut) == 0);
    // running past a lamp (A13.1: standing acts need < 0.5 m/s) the press caps at once
    Rig m;
    add_lamp_post(m.w, "post", 3.0f, 0.0f, strike_test::lamp(true, 1200, 1));
    m.place(0.0f, 0.0f);
    m.s.pole = strike_test::pole(true, 600, 4);
    BodyInput run;
    run.move = 1.0f;
    for (std::int32_t n = 0; n < 40; ++n) m.step(run);
    BodyInput run_cap = run;
    run_cap.cap_pressed = true;
    run_cap.cap_held = true;
    m.step(run_cap);
    ST_EXPECT(m.had(StrikeEventKind::Cap) && m.w.lamps[0].lit);
}

ST_TEST(strike_A10_3_living_thing_reaching_the_latched_iron_gathers_no_resolve) {
    Rig r;
    strike_test::add_iron(r.w, Vec2{0.0f, 1.0f}, false, true);
    r.place(0.0f, 2.05f);
    r.step(strike_test::strike_press(true));
    ST_EXPECT(r.had(StrikeEventKind::PlantLatch));
    StrikeLiving pigeon;
    pigeon.id = "pigeon";
    pigeon.radius = 0.1f;
    pigeon.at = Vec2{0.05f, 1.1f};   // lands on the latched iron
    r.w.living.push_back(pigeon);
    r.step(strike_test::none());
    ST_EXPECT(r.had(StrikeEventKind::CheckSwing) && r.s.phase == StrikePhase::Gather);
    for (std::int32_t n = 0; n < 200 && !body_grounded(r.b); ++n) r.step(strike_test::none());
    ST_EXPECT(r.logged(StrikeEventKind::PlantResolve) == 0);
}

ST_TEST(strike_2_5_jump_cancels_recovery_and_a_strike_chains_on_that_step) {
    Rig r;
    r.place(0.0f, 0.0f);
    r.step(strike_test::strike_press());                 // step 1
    for (std::int32_t n = 2; n <= 12; ++n) r.step(strike_test::none());   // whiff at 11; recovery step 1 at 12
    ST_EXPECT(r.s.phase == StrikePhase::Sweep);
    BodyInput both;
    both.jump_pressed = true;
    both.jump_held = true;
    both.strike_pressed = true;
    both.strike_held = true;
    r.step(both);                                         // step 13: the jump cancels, the new strike starts
    ST_EXPECT(r.b.phase == BodyPhase::Airborne);
    ST_EXPECT(r.s.phase == StrikePhase::Sweep && r.s.phase_steps == 1 && r.s.sweep_air);
}

ST_TEST(strike_rework_a_double_jump_or_a_dash_cancels_recovery_from_its_first_step) {
    // the rework, section 4: "the recovery of any strike ... can be cancelled by a jump or a dash from their first step"
    // - an air sweep's recovery by the double jump, a grounded sweep's by the dash
    Rig a;
    a.place(0.0f, 0.0f);
    BodyInput jump;
    jump.jump_pressed = true;
    jump.jump_held = true;
    a.step(jump);                                          // a jump ...
    BodyInput held;
    held.jump_held = true;
    BodyInput swing = held;
    swing.strike_pressed = true;
    a.step(swing);                                         // ... an air sweep on its step 2 (press = sweep step 1)
    for (std::int32_t n = 2; n <= 11; ++n) a.step(held);   // whiff on step 11: the recovery's step 1 comes next
    ST_EXPECT(a.s.phase == StrikePhase::Sweep && a.b.air_jumps_left == 1);
    a.step(jump);                                          // recovery step 1: the double jump ends it
    ST_EXPECT(a.b.air_jumps_left == 0 && a.s.phase == StrikePhase::Idle);
    Rig g;
    g.place(0.0f, 0.0f);
    g.step(strike_test::strike_press());
    for (std::int32_t n = 2; n <= 11; ++n) g.step(strike_test::none());
    ST_EXPECT(g.s.phase == StrikePhase::Sweep);
    BodyInput dash;
    dash.dash_pressed = true;
    g.step(dash);                                          // recovery step 1: the dash ends it
    ST_EXPECT(g.b.phase == BodyPhase::Dash && g.s.phase == StrikePhase::Idle);
}

// ---- deterministic angles (review finding 10) ----

namespace strike_test {
std::uint32_t bits_of(float v) {
    std::uint32_t u = 0;
    std::memcpy(&u, &v, sizeof u);
    return u;
}
std::string hex64(std::uint64_t v) {
    const char* digits = "0123456789abcdef";
    std::string out = "0x";
    for (std::int32_t k = 15; k >= 0; --k) out += digits[(v >> (4 * k)) & 0xFull];
    return out;
}
std::uint64_t fnv_text(const std::string& t) {
    std::uint64_t h = 14695981039346656037ull;
    for (const char c : t) {
        h ^= static_cast<std::uint64_t>(static_cast<unsigned char>(c));
        h *= 1099511628211ull;
    }
    return h;
}
}  // namespace strike_test

ST_TEST(strike_det_trig_accuracy_and_bits_pinned) {
    using strike_test::bits_of;
    // accuracy against the C library over the whole circle (the library is the reference here only)
    float worst_a = 0.0f;
    float worst_d = 0.0f;
    for (std::int32_t i = -3600; i <= 3600; ++i) {
        const float deg = static_cast<float>(i) * 0.05f;
        const Vec2 d = det_dir_from_deg(deg);
        const double rad = static_cast<double>(deg) * 3.14159265358979323846 / 180.0;
        worst_d = max_of(worst_d, static_cast<float>(std::fabs(static_cast<double>(d.x) - std::cos(rad))));
        worst_d = max_of(worst_d, static_cast<float>(std::fabs(static_cast<double>(d.y) - std::sin(rad))));
        const float back = det_atan2_deg(d.y, d.x);
        double want = std::atan2(static_cast<double>(d.y), static_cast<double>(d.x)) * 180.0 / 3.14159265358979323846;
        if (want <= -180.0) want += 360.0;
        double err = std::fabs(static_cast<double>(back) - want);
        if (err > 180.0) err = 360.0 - err;
        worst_a = max_of(worst_a, static_cast<float>(err));
    }
    ST_EXPECT(worst_d < 1e-6f);
    ST_EXPECT(worst_a < 2e-5f);
    // quadrants and edges
    ST_EXPECT(det_atan2_deg(0.0f, 1.0f) == 0.0f && det_atan2_deg(1.0f, 0.0f) == 90.0f);
    ST_EXPECT(det_atan2_deg(0.0f, -1.0f) == 180.0f && det_atan2_deg(-1.0f, 0.0f) == -90.0f);
    ST_EXPECT(det_atan2_deg(1.0f, 1.0f) == 45.0f && det_atan2_deg(-1.0f, -1.0f) == -135.0f);
    ST_EXPECT(det_atan2_deg(0.0f, 0.0f) == 0.0f);
    ST_EXPECT(det_dir_from_deg(0.0f).x == 1.0f && det_dir_from_deg(0.0f).y == 0.0f);
    ST_EXPECT(det_dir_from_deg(90.0f).x == 0.0f && det_dir_from_deg(90.0f).y == 1.0f);
    ST_EXPECT(det_dir_from_deg(-90.0f).y == -1.0f && det_dir_from_deg(180.0f).x == -1.0f);
    // the exact bits of the arc edges and a few angles the rules meet (same on every compiler)
    const float edges[6] = {-35.0f, 80.0f, -75.0f, 40.0f, -30.0f, -17.5f};
    std::string got;
    for (const float e : edges) {
        const Vec2 d = det_dir_from_deg(e);
        append_int(got, static_cast<std::int64_t>(bits_of(d.x)));
        got += ',';
        append_int(got, static_cast<std::int64_t>(bits_of(d.y)));
        got += ' ';
    }
    const float ys[4] = {0.82f, -0.13f, 1.37f, -1.9f};
    const float xs[4] = {1.1f, 1.15f, -0.4f, 0.05f};
    for (std::int32_t i = 0; i < 4; ++i) {
        append_int(got, static_cast<std::int64_t>(bits_of(det_atan2_deg(ys[static_cast<std::size_t>(i)], xs[static_cast<std::size_t>(i)]))));
        got += ' ';
    }
    const std::uint64_t h = strike_test::fnv_text(got);
    if (h != 0xa9c5f16b26c55163ull) ::st_test::fail(__FILE__, __LINE__, cat({"det trig bits changed: ", got, " hash ", strike_test::hex64(h)}));
}

// ---- determinism ----

ST_TEST(strike_determinism_same_inputs_same_trace_and_digest) {
    std::string traces[2];
    std::uint64_t digests[2] = {0, 0};
    for (std::int32_t run = 0; run < 2; ++run) {
        Rig r;
        add_bollard(r.w, "b0", 2.0f, 0.0f);
        add_lamp_post(r.w, "p0", 4.0f, 0.0f, strike_test::lamp(false, -1, 0));
        add_lamp_post(r.w, "p1", 6.0f, 0.0f, strike_test::lamp(true, 1200, 0));
        add_bell(r.w, "bell", Vec2{8.0f, 2.4f});
        r.place(0.0f, 0.0f);
        r.s.pole = strike_test::pole(true, 600, 0);
        for (std::int32_t n = 0; n < 600; ++n) {
            BodyInput in;
            in.move = (n / 120) % 3 == 2 ? 0.0f : 1.0f;
            in.jump_pressed = n % 70 == 5;
            in.jump_held = n % 70 < 30;
            in.strike_pressed = n % 23 == 11;
            in.down = n % 46 == 34;
            in.cap_pressed = n == 300;
            in.cap_held = n >= 300 && n < 310;
            r.step(in);
            append_strike_trace(traces[run], r.s, r.sev);
        }
        digests[run] = strike_digest(r.s, r.w) ^ body_digest(r.b);
    }
    ST_EXPECT(traces[0] == traces[1]);
    ST_EXPECT(digests[0] == digests[1]);
    ST_EXPECT(contains(traces[0], "contact:"));
    // pinned across configurations (review finding 13): the strike's float geometry and the body's
    const std::uint64_t th = strike_test::fnv_text(traces[0]);
    // pass J (2026-11-28): the new body numbers and hitch_vy 2.8 moved both (were d3c37c8aefa2cc6a / ae7d7d0b7438bfab)
    // pass M (2026-11-29): the trace is unchanged; the digest moved (was 142f1c49e0443290) because the hitch memory now
    // ends with the breath (st_breath calls strike_end_breath; this rig has none, so it is no longer cleared on every
    // grounded step: A2.6 "once per fixture per breath", A7.4)
    // the rework (2026-12-01): its body numbers, the lower shoulder (1.076), hitch_vy 3.8 and body_digest folding v1.0's
    // double-jump fields moved both (were 787a163b726e3e46 / abd6738023d1ccff)
    if (th != 0x84e20740d6228df1ull || digests[0] != 0x821ffbe571ab4a88ull) {
        ::st_test::fail(__FILE__, __LINE__, cat({"strike trace hash ", strike_test::hex64(th), " digest ", strike_test::hex64(digests[0])}));
    }
}
