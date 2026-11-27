// test_puzzle.cpp - puzzle evaluators (M1): the sandbox sundial and mirror beam agree with the
// independent reference (native/tools/puzzle_reference.py: sundial on target 06:25-06:38, beam on
// the disc 06:20-06:39 with mirrors (3, 2)); the x/z beam carries its flame's hour with band
// segments extended to the far edge of the target (R9.1); robust ray tracing on degenerate
// geometry; sequences; gear trains including a jammed one.
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

#include "m1_fixtures.h"
#include "st_hourlight.h"
#include "st_log.h"
#include "st_puzzle.h"
#include "st_rules.h"
#include "st_sky.h"
#include "st_test.h"

using namespace st;

namespace {

Vec3 resolve(const void* ctx, const Anchor& a) {
    const Chapter& c = *static_cast<const Chapter*>(ctx);
    if (a.kind == AnchorKind::Entity && a.entity.kind == EntityKind::Prop) {
        const Prop& p = c.props[static_cast<std::size_t>(a.entity.index)];
        return p.poses[0].xform.pos + a.pos;
    }
    return a.pos;
}

struct Sandbox {
    Chapter c;
    Rules rules;
    Puzzles puzzles;
    Log log;
    m1::FakeHost host;
    float builtins[static_cast<std::size_t>(Builtin::Count)] = {};
    std::vector<Index> slot_items;
    bool ok = false;
    Sandbox() {
        ok = m1::load_sample("sandbox", c);
        if (!ok) {
            ::st_test::fail(__FILE__, __LINE__, "sandbox does not load");
            return;
        }
        rules.init(c, log);
        puzzles.init(c);
        slot_items.assign(c.slots.size(), no_index);
    }
    void at_hour(float h) {
        builtins[static_cast<std::size_t>(Builtin::Hour)] = h;
        builtins[static_cast<std::size_t>(Builtin::T)] = h;
        PuzzleInputs in;
        in.sun_dir = body_direction(c.sky.sun, h, &in.sun_elevation_deg);
        in.moon_dir = body_direction(c.sky.moon, h, &in.moon_elevation_deg);
        in.builtins = builtins;
        in.world = &host;
        in.resolve_anchor = &resolve;
        in.resolve_ctx = &c;
        in.slot_items = &slot_items;
        in.hour_params = &m1::catalog().game().hour_light;
        puzzles.update(1.0f / 120.0f, in, rules);
    }
    float var(const char* name) const { return rules.get(find_var(c, name)); }
    void set(const char* name, float v) { rules.set(find_var(c, name), v); }
};

// First and last hour (5-minute grid would be coarse: 0.01 h like the reference) where on(h).
template <typename F>
bool window(float lo, float hi, F on, float& first, float& last) {
    bool any = false;
    for (int i = 0; lo + 0.01f * static_cast<float>(i) <= hi + 1e-4f; ++i) {
        const float h = lo + 0.01f * static_cast<float>(i);
        if (!on(h)) continue;
        if (!any) first = h;
        last = h;
        any = true;
    }
    return any;
}

}  // namespace

ST_TEST(puzzle_sundial_agrees_with_the_reference) {
    Sandbox s;
    if (!s.ok) return;
    float first = 0.0f, last = 0.0f;
    const bool any = window(4.75f, 7.25f, [&](float h) {
        s.at_hour(h);
        return s.var("sundial.on") > 0.5f;
    }, first, last);
    ST_EXPECT(any);
    ST_EXPECT_NEAR(first, 6.41f, 0.015f);  // reference: 6.41..6.64 h (06:25..06:38)
    ST_EXPECT_NEAR(last, 6.64f, 0.015f);
    s.at_hour(6.5f);
    ST_EXPECT(s.var("sundial.dist") <= 0.3f);
    ST_EXPECT(s.var("sundial.y") < 1e-4f && s.var("sundial.y") > -1e-4f);  // on the ground plane
    s.at_hour(5.0f);  // sun below the horizon: no shadow
    ST_EXPECT_EQ(s.var("sundial.on"), 0.0f);
}

ST_TEST(puzzle_mirror_beam_agrees_with_the_reference) {
    Sandbox s;
    if (!s.ok) return;
    s.set("m1_step", 3.0f);
    s.set("m2_step", 2.0f);
    s.host.answers.push_back({Func::Weight, 1.0f});  // Lokum on the plate: the shutter is up
    float first = 0.0f, last = 0.0f;
    const bool any = window(4.75f, 7.25f, [&](float h) {
        s.at_hour(h);
        return s.var("relay.disc") > 0.5f;
    }, first, last);
    ST_EXPECT(any);
    ST_EXPECT_NEAR(first, 6.34f, 0.015f);  // reference: 6.34..6.65 h (06:20..06:39)
    ST_EXPECT_NEAR(last, 6.65f, 0.015f);
    s.at_hour(6.5f);
    ST_EXPECT_EQ(s.var("relay.bounces"), 2.0f);
    ST_EXPECT_EQ(s.var("relay.m1"), 1.0f);
    ST_EXPECT_EQ(s.var("relay.m2"), 1.0f);
    const BeamResult* b = s.puzzles.beam(find_entity(s.c, "relay").index);
    ST_EXPECT(b != nullptr && b->points.size() == 4u && b->target == 0);
    std::vector<BeamView> views;
    s.puzzles.emit_beams(views);
    ST_EXPECT(views.size() >= 3u);
    // Shutter closed (weight < 1) or wrong mirrors: no hit (as the reference says).
    s.host.answers[0].second = 0.0f;
    s.at_hour(6.3f);
    ST_EXPECT_EQ(s.var("relay.disc"), 0.0f);
    s.host.answers[0].second = 1.0f;
    s.set("m1_step", 0.0f);
    s.set("m2_step", 0.0f);
    s.at_hour(6.3f);
    ST_EXPECT_EQ(s.var("relay.disc"), 0.0f);
}

ST_TEST(puzzle_r9_1_xz_beam_carries_its_flames_hour) {
    Sandbox s;
    if (!s.ok) return;
    s.set("dawn_lamp_lit", 1.0f);  // the source's "if"
    s.host.answers.push_back({Func::Lit, 1.0f});
    s.host.answers.push_back({Func::FlameHour, 6.083f});
    s.at_hour(5.0f);
    const Index sweep = find_entity(s.c, "sweep").index;
    const BeamResult* b = s.puzzles.beam(sweep);
    ST_EXPECT(b != nullptr);
    if (b == nullptr) return;
    // sweep_step starts at 3: 45 + 3 * 15 = 90 degrees = +z, straight at the buoy (50, 30) r 2.
    ST_EXPECT_EQ(s.var("sweep.buoy"), 1.0f);
    ST_EXPECT(b->carries_hour && std::fabs(b->hour - 6.083f) < 1e-4f);
    ST_EXPECT(b->hour_segments.size() == 1u);
    if (!b->hour_segments.empty()) {
        // Extended to the FAR edge of the target it hits (R9.1): z 32, not 28.
        ST_EXPECT(approx_eq(b->hour_segments[0].b.x, 50.0f, 1e-3f) && approx_eq(b->hour_segments[0].b.y, 32.0f, 1e-3f));
    }
    ST_EXPECT(!b->points.empty() && approx_eq(b->points[0].y, 4.0f, 1e-6f));  // drawn at plane_y
    // The band colour of dawn ("color": "band").
    const HourParams& hp = m1::catalog().game().hour_light;
    const Color dawn = hour_band_color(hp, 2);
    ST_EXPECT(approx_eq(b->color.r, dawn.r, 1e-5f) && approx_eq(b->color.g, dawn.g, 1e-5f));
    // The hour field gets a Beam source 900 + puzzle index, and the resolver puts the buoy in it.
    HourField field;
    std::vector<HourRoom> rooms;
    s.puzzles.add_hour_sources(field, rooms);
    ST_EXPECT(field.sources().size() == 1u);
    if (!field.sources().empty()) {
        ST_EXPECT_EQ(field.sources()[0].id, 900u + static_cast<std::uint32_t>(sweep));
        ST_EXPECT(field.sources()[0].kind == HourSourceKind::Beam);
        std::vector<HourAnchor> anchors(1);
        anchors[0].pos = Vec3{50.0f, 0.0f, 30.0f};
        field.set_anchors(anchors);
        field.resolve(hp, 12.0f, LaleShade{});
        ST_EXPECT(field.results()[0].owner == 900u + static_cast<std::uint32_t>(sweep));
        ST_EXPECT_NEAR(field.results()[0].hour, 6.083f, 1e-4f);
    }
    // Out: no hour, no band; the target is still hit (the beam is light).
    s.host.answers[0].second = 0.0f;
    s.at_hour(5.0f);
    ST_EXPECT(!b->carries_hour && b->hour_segments.empty());
    HourField none;
    s.puzzles.add_hour_sources(none, rooms);
    ST_EXPECT(none.sources().empty());
    // Turned away: no hit.
    s.host.answers[0].second = 1.0f;
    s.set("sweep_step", 4.0f);
    s.at_hour(5.0f);
    ST_EXPECT_EQ(s.var("sweep.buoy"), 0.0f);
}

ST_TEST(puzzle_trace_beam_degenerate_geometry) {
    std::vector<Segment2> segs;
    std::vector<Vec2> tp;
    std::vector<float> tr;
    BeamHit hit;
    // Zero or non-finite direction: nothing, no crash.
    trace_beam(Vec2{0, 0}, Vec2{0, 0}, segs, tp, tr, 8, 10.0f, hit);
    ST_EXPECT(hit.points.empty() && hit.target < 0);
    trace_beam(Vec2{0, 0}, Vec2{std::nanf(""), 1.0f}, segs, tp, tr, 8, 10.0f, hit);
    ST_EXPECT(hit.points.empty());
    // Free ray: ends at max_length.
    trace_beam(Vec2{0, 0}, Vec2{1, 0}, segs, tp, tr, 8, 10.0f, hit);
    ST_EXPECT(hit.points.size() == 2u && approx_eq(hit.points[1].x, 10.0f, 1e-4f));
    // Parallel segment on the ray, a degenerate (zero-length) segment: ignored.
    segs.push_back(Segment2{Vec2{2, 0}, Vec2{4, 0}, true, true, 0});
    segs.push_back(Segment2{Vec2{5, 0}, Vec2{5, 0}, true, true, 1});
    trace_beam(Vec2{0, 0}, Vec2{1, 0}, segs, tp, tr, 8, 10.0f, hit);
    ST_EXPECT(hit.points.size() == 2u && hit.mirrors_lit.empty());
    // Starting inside a target: hit at once.
    segs.clear();
    tp.push_back(Vec2{0.1f, 0});
    tr.push_back(1.0f);
    trace_beam(Vec2{0, 0}, Vec2{1, 0}, segs, tp, tr, 8, 10.0f, hit);
    ST_EXPECT_EQ(hit.target, 0);
    // Two facing mirrors: bounces until the budget is spent, then stops (no endless loop).
    tp.clear();
    tr.clear();
    segs.push_back(Segment2{Vec2{3, -1}, Vec2{3, 1}, true, true, 0});
    segs.push_back(Segment2{Vec2{-3, -1}, Vec2{-3, 1}, true, true, 1});
    trace_beam(Vec2{0, 0}, Vec2{1, 0}, segs, tp, tr, 5, 1000.0f, hit);
    ST_EXPECT(hit.mirrors_lit.size() == 6u && hit.target < 0);
    trace_beam(Vec2{0, 0}, Vec2{1, 0}, segs, tp, tr, 0, 1000.0f, hit);  // max_bounces 0: the first mirror stops it
    ST_EXPECT(hit.points.size() == 2u);
    // Hitting a segment exactly at its end point still counts.
    segs.clear();
    segs.push_back(Segment2{Vec2{2, 0}, Vec2{2, 2}, false, true, 3});
    trace_beam(Vec2{0, 0}, Vec2{1, 0}, segs, tp, tr, 8, 10.0f, hit);
    ST_EXPECT_EQ(hit.blocker, 3);
    // A one-sided mirror reflects on its normal side, blocks from behind.
    segs.clear();
    segs.push_back(Segment2{Vec2{2, 1}, Vec2{2, -1}, true, false, 0});  // normal = perp((0,-2)) = (2,0)/2 -> +x
    trace_beam(Vec2{0, 0}, Vec2{1, 0}, segs, tp, tr, 8, 10.0f, hit);    // arrives from -x: behind
    ST_EXPECT_EQ(hit.blocker, 0);
    trace_beam(Vec2{4, 0}, Vec2{-1, 0}, segs, tp, tr, 8, 10.0f, hit);   // from the front: reflects back
    ST_EXPECT(hit.mirrors_lit.size() == 1u && hit.points.size() == 3u && hit.points[2].x > 3.9f);
    // A 45 degree mirror turns the beam up, numerically clean.
    segs.clear();
    segs.push_back(Segment2{Vec2{4, -1}, Vec2{6, 1}, true, true, 0});
    tp.push_back(Vec2{5, 5});
    tr.push_back(0.3f);
    trace_beam(Vec2{0, 0}, Vec2{1, 0}, segs, tp, tr, 8, 100.0f, hit);
    ST_EXPECT_EQ(hit.target, 0);
    ST_EXPECT(approx_eq(hit.points[1].x, 5.0f, 1e-4f) && approx_eq(hit.points[1].y, 0.0f, 1e-4f));
    ST_EXPECT(approx_eq(hit.target_far.y, 5.3f, 1e-3f));
}

ST_TEST(puzzle_sequence_and_latch) {
    Sandbox s;
    if (!s.ok) return;
    const Index code = find_entity(s.c, "code").index;
    auto push = [&](const char* t) { s.puzzles.seq_push(code, find_string(s.c, t), s.rules); };
    push("sun");
    push("moon");  // wrong: reset (and "moon" is not the first token)
    ST_EXPECT_EQ(s.var("code.progress"), 0.0f);
    ST_EXPECT_EQ(s.var("code.errors"), 1.0f);
    push("sun");
    push("sun");   // wrong, but it is the first token: progress 1
    ST_EXPECT_EQ(s.var("code.progress"), 1.0f);
    push("star");
    push("moon");
    ST_EXPECT_EQ(s.var("code.done"), 1.0f);
    s.puzzles.seq_reset(code, s.rules);
    push("moon");
    ST_EXPECT_EQ(s.var("code.done"), 1.0f);  // a solved code stays solved (K1)
    s.puzzles.seq_push(-3, 0, s.rules);      // bad indices are ignored
    s.puzzles.seq_push(find_entity(s.c, "relay").index, 0, s.rules);
}

ST_TEST(puzzle_gears_connect_jam_and_turn) {
    Sandbox s;
    if (!s.ok) return;
    const Index peg_a = find_entity(s.c, "peg_a").index;
    const Index peg_b = find_entity(s.c, "peg_b").index;
    const Index small = find_entity(s.c, "gear_small").index;
    const Index big = find_entity(s.c, "gear_big").index;
    s.at_hour(6.0f);
    ST_EXPECT_EQ(s.var("train.connected"), 0.0f);
    s.slot_items[static_cast<std::size_t>(peg_a)] = big;  // wrong way round: nothing meshes
    s.slot_items[static_cast<std::size_t>(peg_b)] = small;
    s.at_hour(6.0f);
    ST_EXPECT_EQ(s.var("train.connected"), 0.0f);
    s.slot_items[static_cast<std::size_t>(peg_a)] = small;
    s.slot_items[static_cast<std::size_t>(peg_b)] = big;
    s.at_hour(6.0f);
    ST_EXPECT_EQ(s.var("train.connected"), 1.0f);
    ST_EXPECT_NEAR(s.var("train.ratio"), -1.0f, 1e-5f);  // 12 -> 8 -> 16 -> 12
    ST_EXPECT_NEAR(s.var("train.speed"), -0.25f, 1e-5f);
    ST_EXPECT_EQ(s.var("train.pa.teeth"), 8.0f);
    const float drive0 = s.var("train.drive.angle");
    const float out0 = s.var("train.out.angle");
    for (int i = 0; i < 120; ++i) s.at_hour(6.0f);
    ST_EXPECT_NEAR(wrap(s.var("train.drive.angle") - drive0, 360.0f), 90.0f, 0.5f);  // 0.25 turns/s for 1 s
    ST_EXPECT_NEAR(wrap(s.var("train.out.angle") - out0, 360.0f), 270.0f, 0.5f);     // opposite way round
    std::vector<Puzzles::GearInstance> gears;
    s.puzzles.emit_gears(gears);
    ST_EXPECT(gears.size() == 2u);
    // Pure helper: a triangle of meshing gears jams.
    const std::vector<Vec2> pegs = {Vec2{0, 0}, Vec2{1, 0}, Vec2{0.5f, 0.8660254f}};
    const std::vector<std::int32_t> teeth = {20, 20, 20};
    ST_EXPECT_EQ(gear_ratio(pegs, teeth, 0.05f, 0.01f, 0, 1), 0.0f);
    const std::vector<std::int32_t> two = {20, 20, 0};
    ST_EXPECT_NEAR(gear_ratio(pegs, two, 0.05f, 0.01f, 0, 1), -1.0f, 1e-6f);
    ST_EXPECT_EQ(gear_ratio(pegs, two, 0.05f, 0.01f, 0, 7), 0.0f);
}

ST_TEST(puzzle_point_light_shadow) {
    Vec3 out;
    // Light at (0, 4, 0), tip at (1, 2, 0): the shadow falls at (2, 0, 0) on the ground.
    ST_EXPECT(shadow_on_plane_point_light(Vec3{1, 2, 0}, Vec3{0, 4, 0}, Vec3{0, 0, 0}, Vec3{0, 1, 0}, out));
    ST_EXPECT(approx_eq(out, Vec3{2, 0, 0}, 1e-5f));
    ST_EXPECT(!shadow_on_plane_point_light(Vec3{1, 5, 0}, Vec3{0, 4, 0}, Vec3{0, 0, 0}, Vec3{0, 1, 0}, out));   // tip above the light
    ST_EXPECT(!shadow_on_plane_point_light(Vec3{1, 2, 0}, Vec3{0, -4, 0}, Vec3{0, 0, 0}, Vec3{0, 1, 0}, out));  // light under the plane
}
