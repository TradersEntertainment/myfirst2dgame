// test_hourlight.cpp - the hour-light resolver and helpers (Core/st_hourlight), rule by rule
// (docs/design/MECHANIC.md), plus the paper proofs of DATA_FORMATS appendix A replayed through
// the real resolver (P2 The Cat's Supper, I3 The Calm, the Hour Garden). Owner: ARCH.
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "st_frame.h"
#include "st_hourlight.h"
#include "st_math.h"
#include "st_test.h"

using namespace st;

namespace {

HourSource point_source(std::uint32_t id, Vec3 p, float reach, float hour) {
    HourSource s;
    s.id = id;
    s.kind = id == 1u ? HourSourceKind::Lantern : (id == 2u ? HourSourceKind::Hand : HourSourceKind::Prop);
    s.point = p;
    s.reach = reach;
    s.hour = hour;
    s.shade_exempt = id == 2u;
    return s;
}

HourAnchor anchor_at(Vec3 p) {
    HourAnchor a;
    a.pos = p;
    return a;
}

// Resolves one anchor against sources with persistent memory.
struct One {
    HourParams params = default_hour_params();
    std::vector<HourSource> sources;
    std::vector<HourBeamSegment> segments;
    HourAnchor anchor;
    HourAnchorState state;
    HourAnchorResult result;
    LaleShade lale;
    float sky = 12.0f;

    const HourAnchorResult& run() {
        HourResolveInput in;
        in.params = &params;
        in.sky_hour = sky;
        in.lale = lale;
        in.sources = sources.data();
        in.source_count = static_cast<std::int32_t>(sources.size());
        in.segments = segments.data();
        in.segment_count = static_cast<std::int32_t>(segments.size());
        in.anchors = &anchor;
        in.anchor_count = 1;
        resolve_hour_field(in, &state, &result, nullptr);
        return result;
    }
};

}  // namespace

// ---------------------------------------------------------------- bands (R7.1)

ST_TEST(hourlight_r7_1_bands_tile_the_circle) {
    const HourParams p = default_hour_params();
    std::string problem;
    ST_EXPECT(hour_bands_tile_circle(p, problem));
    ST_EXPECT(problem.empty());
    // Edges are half-open [from, to): the edge hour belongs to the band that starts there.
    ST_EXPECT_EQ(hour_band(p, 23.0f), 0);
    ST_EXPECT_EQ(hour_band(p, 3.99f), 0);
    ST_EXPECT_EQ(hour_band(p, 0.0f), 0);
    ST_EXPECT_EQ(hour_band(p, 4.0f), 1);
    ST_EXPECT_EQ(hour_band(p, 5.75f), 2);
    ST_EXPECT_EQ(hour_band(p, 5.7499f), 1);
    ST_EXPECT_EQ(hour_band(p, 8.5f), 3);
    ST_EXPECT_EQ(hour_band(p, 15.5f), 4);
    ST_EXPECT_EQ(hour_band(p, 18.783f), 4);  // Grandpa's lantern: sunset band
    ST_EXPECT_EQ(hour_band(p, 19.5f), 5);
    ST_EXPECT_EQ(hour_band(p, 21.0f), 6);
    ST_EXPECT_EQ(hour_band(p, 22.99f), 6);
    ST_EXPECT_EQ(hour_band(p, 24.5f), 0);    // continuous t wraps
    ST_EXPECT_EQ(hour_band(p, -1.0f), 0);    // 23:00
    ST_EXPECT_EQ(hour_band_index(p, "blue"), 5);
    ST_EXPECT_EQ(hour_band_index(p, "nope"), -1);
    // Every hour of the day sits in exactly one band.
    for (int i = 0; i < 24 * 60; ++i) {
        const float h = static_cast<float>(i) / 60.0f;
        int n = 0;
        for (int b = 0; b < hour_band_count; ++b) n += hour_in_window(h, p.bands[b].from, p.bands[b].to) ? 1 : 0;
        ST_EXPECT_EQ(n, 1);
    }
}

ST_TEST(hourlight_r7_1_bad_band_tables_are_reported) {
    HourParams p = default_hour_params();
    std::string problem;
    p.bands[3].to = 16.0f;  // overlaps sunset
    ST_EXPECT(!hour_bands_tile_circle(p, problem));
    ST_EXPECT(!problem.empty());
    p = default_hour_params();
    p.bands[3].to = 15.0f;  // gap 15.0 .. 15.5
    ST_EXPECT(!hour_bands_tile_circle(p, problem));
    p = default_hour_params();
    p.bands[2].to = p.bands[2].from;  // empty band
    ST_EXPECT(!hour_bands_tile_circle(p, problem));
}

ST_TEST(hourlight_r7_1_band_colours_match_the_lenses) {
    const HourParams p = default_hour_params();
    // Lens colours (CORE_DELTA 1.1) equal their band's: Dawn #ffa8b8, Noon #fff2b0,
    // Blue Hour #7ea2ff, Evening #ff5e3a, Midnight #8affc8.
    struct L { float hour; const char* hex; };
    const L lenses[] = {{6.083f, "#ffa8b8"}, {12.0f, "#fff2b0"}, {20.0f, "#7ea2ff"}, {22.0f, "#ff5e3a"}, {0.0f, "#8affc8"}};
    for (const L& l : lenses) {
        Color c;
        ST_EXPECT(parse_hex_color(l.hex, c));
        const Color lin = srgb_to_linear(c);
        const Color got = hour_band_color(p, hour_band(p, l.hour));
        ST_EXPECT_NEAR(got.r, lin.r, 1e-5);
        ST_EXPECT_NEAR(got.g, lin.g, 1e-5);
        ST_EXPECT_NEAR(got.b, lin.b, 1e-5);
    }
    const Color w = hour_band_color(p, 99);
    ST_EXPECT_NEAR(w.r + w.g + w.b, 3.0f, 0);
    // Pool light: 70 % band over candle warm (MECHANIC 4 layer 3).
    const Color pl = pool_light_color(p, 5);
    ST_EXPECT_NEAR(pl.b, lerp(p.light.candle_warm.b, p.bands[5].color.b, 0.7f), 1e-6);
    ST_EXPECT_NEAR(pool_light_radius(p, 2.0f), 3.0f, 1e-6);
}

ST_TEST(hourlight_hour_windows_wrap_midnight) {
    ST_EXPECT(hour_in_window(23.5f, 22.5f, 1.5f));
    ST_EXPECT(hour_in_window(0.5f, 22.5f, 1.5f));
    ST_EXPECT(!hour_in_window(1.5f, 22.5f, 1.5f));    // half-open
    ST_EXPECT(hour_in_window(22.5f, 22.5f, 1.5f));
    ST_EXPECT(hour_in_window(24.7f, 22.5f, 25.5f));   // continuous hours
    ST_EXPECT(!hour_in_window(12.0f, 22.5f, 25.5f));
    ST_EXPECT(hour_in_window(7.0f, 0.0f, 24.0f));     // whole day
    ST_EXPECT(!hour_in_window(7.0f, 5.0f, 5.0f));     // empty
    ST_EXPECT_NEAR(hour_distance(23.9f, 0.1f), 0.2f, 1e-5);
    ST_EXPECT_NEAR(hour_distance(6.0f, 18.0f), 12.0f, 1e-5);
}

// ---------------------------------------------------------------- the quiet rule (R5.2)

ST_TEST(hourlight_r5_2_quiet_across_midnight) {
    const HourParams p = default_hour_params();
    ST_EXPECT(hour_is_quiet(p, 23.9f, 0.1f));
    ST_EXPECT(hour_is_quiet(p, 0.1f, 23.9f));
    ST_EXPECT(hour_is_quiet(p, 5.283f, 5.283f));
    ST_EXPECT(hour_is_quiet(p, 12.25f, 12.0f));
    ST_EXPECT(!hour_is_quiet(p, 12.26f, 12.0f));
    ST_EXPECT(!hour_is_quiet(p, 18.783f, 5.283f));
}

// ---------------------------------------------------------------- reach and hysteresis

ST_TEST(hourlight_r5_1_no_pool_means_the_sky) {
    One o;
    o.sky = 13.5f;
    o.anchor = anchor_at({0.0f, 0.0f, 0.0f});
    const HourAnchorResult& r = o.run();
    ST_EXPECT_EQ(r.owner, 0u);
    ST_EXPECT_EQ(r.source, -1);
    ST_EXPECT_NEAR(r.hour, 13.5f, 1e-6);
    o.sky = 25.25f;  // continuous t
    ST_EXPECT_NEAR(o.run().hour, 1.25f, 1e-5);
}

ST_TEST(hourlight_r3_1_reach_is_a_sphere_around_the_flame_point) {
    One o;
    o.sky = 12.0f;
    o.sources.push_back(point_source(100, {0.0f, 1.0f, 0.0f}, 1.5f, 18.783f));
    o.anchor = anchor_at({0.0f, 1.0f, 1.5f});  // exactly at the reach: inside (<=)
    ST_EXPECT_EQ(o.run().owner, 100u);
    ST_EXPECT_NEAR(o.result.hour, 18.783f, 1e-5);
    One far;
    far.sources = o.sources;
    far.anchor = anchor_at({0.0f, 2.51f, 0.0f});
    ST_EXPECT_EQ(far.run().owner, 0u);
    // reach 0 = no pool (the carried pole, R3.1; Lokum on a hint walk, R3.3)
    One pole;
    pole.sources.push_back(point_source(2, {0.0f, 1.0f, 0.0f}, 0.0f, 20.0f));
    pole.anchor = anchor_at({0.0f, 1.0f, 0.0f});
    ST_EXPECT_EQ(pole.run().owner, 0u);
}

ST_TEST(hourlight_r3_5_enter_at_reach_leave_beyond_reach_plus_margin) {
    One o;
    o.sources.push_back(point_source(100, {0.0f, 0.0f, 0.0f}, 2.0f, 6.0f));
    o.anchor = anchor_at({2.2f, 0.0f, 0.0f});
    ST_EXPECT_EQ(o.run().owner, 0u);      // not yet inside: entry needs <= reach
    o.anchor.pos.x = 2.0f;
    ST_EXPECT_EQ(o.run().owner, 100u);    // entered
    o.anchor.pos.x = 2.29f;
    ST_EXPECT_EQ(o.run().owner, 100u);    // stays up to reach + 0.3
    o.anchor.pos.x = 2.3f;
    ST_EXPECT_EQ(o.run().owner, 100u);
    o.anchor.pos.x = 2.31f;
    ST_EXPECT_EQ(o.run().owner, 0u);      // left
    o.anchor.pos.x = 2.2f;
    ST_EXPECT_EQ(o.run().owner, 0u);      // re-entry needs <= reach again
    // The same holds when the reach animates (R3.2: what is seen is what counts).
    o.anchor.pos.x = 1.9f;
    ST_EXPECT_EQ(o.run().owner, 100u);
    o.sources[0].reach = 1.7f;
    ST_EXPECT_EQ(o.run().owner, 100u);    // 1.9 <= 1.7 + 0.3
    o.sources[0].reach = 1.5f;
    ST_EXPECT_EQ(o.run().owner, 0u);
}

ST_TEST(hourlight_k2_cleared_memory_resolves_with_entry_thresholds) {
    One o;
    o.sources.push_back(point_source(100, {0.0f, 0.0f, 0.0f}, 2.0f, 6.0f));
    o.anchor = anchor_at({1.0f, 0.0f, 0.0f});
    ST_EXPECT_EQ(o.run().owner, 100u);
    o.anchor.pos.x = 2.2f;
    ST_EXPECT_EQ(o.run().owner, 100u);  // held by the memory
    o.state = HourAnchorState{};        // load / checkpoint: memory cleared
    ST_EXPECT_EQ(o.run().owner, 0u);    // fresh resolve: entry threshold only
}

// ---------------------------------------------------------------- which hour wins (R5.2)

ST_TEST(hourlight_r5_2_non_quiet_beats_quiet_even_when_farther) {
    One o;
    o.sky = 5.283f;
    o.sources.push_back(point_source(1, {0.5f, 0.0f, 0.0f}, 3.0f, 5.283f));      // plain Lokum, quiet, near
    o.sources.push_back(point_source(100, {-1.2f, 0.0f, 0.0f}, 1.5f, 18.783f));  // Grandpa's lantern, far
    o.anchor = anchor_at({0.0f, 0.0f, 0.0f});
    const HourAnchorResult& r = o.run();
    ST_EXPECT_EQ(r.owner, 100u);
    ST_EXPECT(!r.quiet);
    ST_EXPECT_NEAR(r.hour, 18.783f, 1e-5);
}

ST_TEST(hourlight_r5_2_quiet_pool_still_owns_alone) {
    // A quiet pool owns the anchor (its hour is the local hour) but is quiet.
    One o;
    o.sky = 12.0f;
    o.sources.push_back(point_source(1, {0.0f, 0.0f, 0.0f}, 3.0f, 12.1f));
    o.anchor = anchor_at({1.0f, 0.0f, 0.0f});
    const HourAnchorResult& r = o.run();
    ST_EXPECT_EQ(r.owner, 1u);
    ST_EXPECT(r.quiet);
    ST_EXPECT_NEAR(r.hour, 12.1f, 1e-5);
}

ST_TEST(hourlight_r5_2_nearest_wins_with_switch_margin) {
    One o;
    o.sky = 12.0f;
    o.sources.push_back(point_source(100, {0.0f, 0.0f, 0.0f}, 3.0f, 6.0f));
    o.sources.push_back(point_source(101, {2.0f, 0.0f, 0.0f}, 3.0f, 20.0f));
    o.anchor = anchor_at({0.9f, 0.0f, 0.0f});        // 0.9 vs 1.1: 100 is nearer
    ST_EXPECT_EQ(o.run().owner, 100u);
    o.anchor.pos.x = 1.1f;                           // 1.1 vs 0.9: 101 only 0.2 nearer -> keep
    ST_EXPECT_EQ(o.run().owner, 100u);
    o.anchor.pos.x = 1.125f;                         // exactly 0.25 nearer -> still keep
    ST_EXPECT_EQ(o.run().owner, 100u);
    o.anchor.pos.x = 1.2f;                           // 0.4 nearer -> switch
    ST_EXPECT_EQ(o.run().owner, 101u);
    o.anchor.pos.x = 0.95f;                          // back: 100 only 0.1 nearer -> keep 101
    ST_EXPECT_EQ(o.run().owner, 101u);
    o.anchor.pos.x = 0.8f;
    ST_EXPECT_EQ(o.run().owner, 100u);
}

ST_TEST(hourlight_r5_2_exact_ties_go_to_authored_order) {
    One o;
    o.sky = 12.0f;
    o.sources.push_back(point_source(100, {-1.0f, 0.0f, 0.0f}, 3.0f, 6.0f));
    o.sources.push_back(point_source(101, {1.0f, 0.0f, 0.0f}, 3.0f, 20.0f));
    o.anchor = anchor_at({0.0f, 0.0f, 0.0f});
    ST_EXPECT_EQ(o.run().owner, 100u);
    One p;
    p.sources.push_back(o.sources[1]);
    p.sources.push_back(o.sources[0]);
    p.anchor = o.anchor;
    ST_EXPECT_EQ(p.run().owner, 101u);  // order of the array is the authored order
}

ST_TEST(hourlight_r5_2_owner_turning_quiet_loses_to_a_non_quiet_pool) {
    One o;
    o.sky = 12.0f;
    o.sources.push_back(point_source(100, {0.0f, 0.0f, 0.0f}, 3.0f, 6.0f));
    o.sources.push_back(point_source(101, {2.5f, 0.0f, 0.0f}, 3.0f, 20.0f));
    o.anchor = anchor_at({0.5f, 0.0f, 0.0f});
    ST_EXPECT_EQ(o.run().owner, 100u);
    o.sky = 6.1f;                        // the sky is turned to the owner's hour: it is quiet now
    ST_EXPECT_EQ(o.run().owner, 101u);   // the non-quiet pool takes it at once
}

// ---------------------------------------------------------------- rooms and Lale (R4)

ST_TEST(hourlight_r4_1_light_stays_in_its_room) {
    const HourRoom rooms[2] = {{{0.0f, 0.0f, 0.0f}, {4.0f, 3.0f, 4.0f}}, {{10.0f, 0.0f, 0.0f}, {14.0f, 3.0f, 4.0f}}};
    ST_EXPECT_EQ(hour_room_of(rooms, 2, {1.0f, 1.0f, 1.0f}), 1);
    ST_EXPECT_EQ(hour_room_of(rooms, 2, {12.0f, 1.0f, 1.0f}), 2);
    ST_EXPECT_EQ(hour_room_of(rooms, 2, {7.0f, 1.0f, 1.0f}), 0);  // outdoors
    One o;
    HourSource s = point_source(100, {3.9f, 1.0f, 1.0f}, 3.0f, 18.0f);
    s.room = 1;
    o.sources.push_back(s);
    o.anchor = anchor_at({4.5f, 1.0f, 1.0f});  // 0.6 m away, but outdoors
    o.anchor.room = 0;
    ST_EXPECT_EQ(o.run().owner, 0u);
    o.anchor.room = 1;
    ST_EXPECT_EQ(o.run().owner, 100u);
}

ST_TEST(hourlight_r4_2_lale_shades_only_shade_objects_never_her_own_flame) {
    One o;
    o.sky = 22.0f;
    o.sources.push_back(point_source(1, {0.0f, 0.5f, 0.0f}, 3.0f, 12.0f));  // Noon Lokum at x 0
    o.anchor = anchor_at({2.0f, 0.5f, 0.0f});                                // the snow cat at x 2
    o.lale = lale_shade_box({1.0f, 0.0f, 0.0f});                             // Lale stands between
    ST_EXPECT_EQ(o.run().owner, 1u);       // not lale_shade: her body does not block
    o.anchor.lale_shade = true;
    o.state = HourAnchorState{};
    ST_EXPECT_EQ(o.run().owner, 0u);       // shaded: the cat sleeps on in the sky's evening
    o.lale = lale_shade_box({3.0f, 0.0f, 0.0f});  // Lale steps aside
    ST_EXPECT_EQ(o.run().owner, 1u);
    // Her own hand flame is never blocked by her own body.
    One h;
    h.sky = 22.0f;
    h.sources.push_back(point_source(2, {1.25f, 1.0f, 0.0f}, 0.8f, 12.0f));
    h.anchor = anchor_at({0.8f, 0.9f, 0.0f});
    h.anchor.lale_shade = true;
    h.lale = lale_shade_box({1.0f, 0.0f, 0.0f});
    ST_EXPECT_EQ(h.run().owner, 2u);
    // Lale above the line (box is 1.25 m tall): the light passes over her.
    One over;
    over.sky = 22.0f;
    over.sources.push_back(point_source(100, {0.0f, 2.2f, 0.0f}, 3.0f, 12.0f));
    over.anchor = anchor_at({2.0f, 2.0f, 0.0f});
    over.anchor.lale_shade = true;
    over.lale = lale_shade_box({1.0f, 0.0f, 0.0f});
    ST_EXPECT_EQ(over.run().owner, 100u);
}

// ---------------------------------------------------------------- beams (R9)

ST_TEST(hourlight_r9_1_beam_band_in_the_xz_plane) {
    One o;
    o.sky = 0.0f;
    HourSource b;
    b.id = 900;
    b.kind = HourSourceKind::Beam;
    b.point = {196.0f, 18.0f, 2.0f};
    b.hour = 20.0f;
    b.beam_first = 0;
    b.beam_count = 1;
    b.beam_half_width = 0.5f;
    b.beam_spread = 0.035f;
    o.sources.push_back(b);
    HourBeamSegment seg;
    seg.a = {196.0f, 2.0f};
    seg.b = {236.0f, 95.0f};
    seg.d0 = 0.0f;
    o.segments.push_back(seg);
    // A point 80 m along the beam, 3 m to the side (band half width 0.5 + 0.035 * 80 = 3.3).
    const Vec2 dir = normalized(seg.b - seg.a);
    const Vec2 side = perp(dir);
    const Vec2 p = seg.a + dir * 80.0f + side * 3.0f;
    o.anchor = anchor_at({p.x, 0.0f, p.y});   // y is ignored: the boat is at sea level
    const HourAnchorResult& r = o.run();
    ST_EXPECT_EQ(r.owner, 900u);
    ST_EXPECT_NEAR(r.hour, 20.0f, 1e-5);
    ST_EXPECT_NEAR(r.distance, 3.0f, 1e-3);
    // 10 m along, 1 m to the side: outside (0.5 + 0.35 = 0.85).
    One n;
    n.sky = 0.0f;
    n.sources = o.sources;
    n.segments = o.segments;
    const Vec2 q = seg.a + dir * 10.0f + side * 1.0f;
    n.anchor = anchor_at({q.x, 50.0f, q.y});
    ST_EXPECT_EQ(n.run().owner, 0u);
    // Segment start offset d0 widens the band of later segments.
    n.segments[0].d0 = 20.0f;   // band at 10 m along this segment = 0.5 + 0.035 * 30 = 1.55
    n.state = HourAnchorState{};
    ST_EXPECT_EQ(n.run().owner, 900u);
}

ST_TEST(hourlight_r9_2_a_point_pool_beats_the_beam) {
    One o;
    o.sky = 0.0f;
    HourSource b;
    b.id = 900;
    b.kind = HourSourceKind::Beam;
    b.hour = 20.0f;
    b.beam_count = 1;
    b.beam_half_width = 2.0f;
    o.sources.push_back(point_source(1, {0.0f, 0.5f, 2.0f}, 3.0f, 12.0f));  // Lokum, Noon: non-quiet
    o.sources.push_back(b);
    HourBeamSegment seg;
    seg.a = {-10.0f, 0.0f};
    seg.b = {10.0f, 0.0f};
    o.segments.push_back(seg);
    o.anchor = anchor_at({0.0f, 0.5f, 0.0f});  // in the beam (0 m) and in Lokum's pool (2 m)
    ST_EXPECT_EQ(o.run().owner, 1u);
    // Within one quietness class only; a quiet point pool does not erase a kept beam hour
    // (R5.2 first: see DATA_FORMATS appendix B, departure 4).
    o.sources[0].hour = 0.1f;
    ST_EXPECT_EQ(o.run().owner, 900u);
}

// ---------------------------------------------------------------- determinism and budgets

ST_TEST(hourlight_resolver_is_deterministic_and_handles_the_budget) {
    const HourParams p = default_hour_params();
    HourField a;
    HourField b;
    std::vector<HourAnchor> anchors;
    for (int i = 0; i < 400; ++i) {
        HourAnchor x;
        x.pos = {static_cast<float>(i % 40) * 0.75f, static_cast<float>(i / 40) * 0.3f, static_cast<float>(i % 7) * 0.4f};
        x.room = i % 50 == 0 ? 1 : 0;
        x.lale_shade = i % 13 == 0;
        anchors.push_back(x);
    }
    a.reserve(400, 24, 8);
    b.reserve(400, 24, 8);
    a.set_anchors(anchors);
    b.set_anchors(anchors);
    for (HourField* f : {&a, &b}) {
        f->clear_sources();
        for (std::uint32_t k = 0; k < 24; ++k) {
            HourSource s = point_source(100u + k, {static_cast<float>(k) * 1.3f, 1.0f, 1.0f}, 1.5f + 0.1f * static_cast<float>(k % 5),
                                        static_cast<float>(k) * 0.97f);
            s.room = k == 3u ? 1 : 0;
            f->add_source(s);
        }
    }
    const LaleShade lale = lale_shade_box({5.0f, 0.0f, 0.0f});
    for (int step = 0; step < 10; ++step) {
        a.resolve(p, 3.0f + static_cast<float>(step), lale);
        b.resolve(p, 3.0f + static_cast<float>(step), lale);
    }
    ST_EXPECT_EQ(a.results().size(), 400u);
    int owned = 0;
    for (std::size_t i = 0; i < a.results().size(); ++i) {
        ST_EXPECT_EQ(a.results()[i].owner, b.results()[i].owner);
        ST_EXPECT(a.results()[i].hour == b.results()[i].hour);
        owned += a.results()[i].owner != 0u ? 1 : 0;
    }
    ST_EXPECT(owned > 0);
    int total_owned = 0;
    for (const HourSourceResult& r : a.source_results()) total_owned += r.owned;
    ST_EXPECT_EQ(total_owned, owned);
    a.clear_memory();
    for (const HourAnchorState& s : a.memory()) ST_EXPECT_EQ(s.owner, 0u);
}

// ---------------------------------------------------------------- flame points, reach, dwell

ST_TEST(hourlight_r3_1_flame_points_are_fixed_offsets) {
    const HourParams p = default_hour_params();
    const Vec3 l = lokum_flame_point(p, {4.0f, 0.0f, 0.9f}, 0.0f);
    ST_EXPECT_NEAR(l.y, 0.45f, 1e-6);
    ST_EXPECT_NEAR(lokum_flame_point(p, {4.0f, 0.0f, 0.9f}, 1.0f).y, 0.55f, 1e-6);
    const Vec3 h = hand_flame_point(p, {10.0f, 0.0f, 0.0f}, -1.0f);
    ST_EXPECT_NEAR(h.x, 9.75f, 1e-6);
    ST_EXPECT_NEAR(h.y, 1.0f, 1e-6);
    ST_EXPECT_NEAR(hand_flame_point(p, {10.0f, 0.0f, 0.0f}, 1.0f).x, 10.25f, 1e-6);
}

ST_TEST(hourlight_r3_2_settling_grows_and_rising_shrinks_lokums_reach) {
    const HourParams p = default_hour_params();
    ST_EXPECT_NEAR(lokum_reach_at(p, 1.2f, 3.0f, 0.0f), 1.2f, 1e-6);
    ST_EXPECT_NEAR(lokum_reach_at(p, 1.2f, 3.0f, 0.8f), 3.0f, 1e-6);
    ST_EXPECT_NEAR(lokum_reach_at(p, 1.2f, 3.0f, 5.0f), 3.0f, 1e-6);
    float peak = 0.0f;
    for (int i = 0; i <= 80; ++i) peak = max_of(peak, lokum_reach_at(p, 1.2f, 3.0f, static_cast<float>(i) * 0.01f));
    ST_EXPECT(peak > 3.0f);  // out_back overshoots: the flame stands up
    ST_EXPECT_NEAR(lokum_reach_at(p, 3.0f, 1.2f, 0.5f), 1.2f, 1e-6);
    const float mid = lokum_reach_at(p, 3.0f, 1.2f, 0.25f);
    ST_EXPECT(mid < 3.0f && mid > 1.2f);
    ST_EXPECT_NEAR(lokum_reach_at(p, 1.2f, 0.0f, 1.0f), 0.0f, 1e-6);  // hint walk bead
}

ST_TEST(hourlight_r6_5_actors_react_after_the_hour_held_half_a_second) {
    HourDwell d;
    hour_dwell_step(d, 5.283f, 0u, 1.0f / 120.0f, 0.5f);
    ST_EXPECT_EQ(d.shown_owner, 0u);
    // The sky turning is followed continuously.
    hour_dwell_step(d, 5.4f, 0u, 1.0f / 120.0f, 0.5f);
    ST_EXPECT_NEAR(d.shown_hour, 5.4f, 1e-6);
    // A pool flickers in for 0.3 s: ignored.
    for (int i = 0; i < 36; ++i) hour_dwell_step(d, 18.783f, 2u, 1.0f / 120.0f, 0.5f);
    ST_EXPECT_EQ(d.shown_owner, 0u);
    for (int i = 0; i < 36; ++i) hour_dwell_step(d, 5.4f, 0u, 1.0f / 120.0f, 0.5f);
    ST_EXPECT_EQ(d.shown_owner, 0u);
    // It holds 0.5 s: the actor reacts.
    for (int i = 0; i < 58; ++i) hour_dwell_step(d, 18.783f, 2u, 1.0f / 120.0f, 0.5f);
    ST_EXPECT_EQ(d.shown_owner, 0u);
    for (int i = 0; i < 3; ++i) hour_dwell_step(d, 18.783f, 2u, 1.0f / 120.0f, 0.5f);
    ST_EXPECT_EQ(d.shown_owner, 2u);
    ST_EXPECT_NEAR(d.shown_hour, 18.783f, 1e-5);
    // A rekindle of the same pool to another hour also dwells.
    hour_dwell_step(d, 6.083f, 2u, 0.25f, 0.5f);
    ST_EXPECT_NEAR(d.shown_hour, 18.783f, 1e-5);
    hour_dwell_step(d, 6.083f, 2u, 0.25f, 0.5f);
    ST_EXPECT_NEAR(d.shown_hour, 6.083f, 1e-5);
    hour_dwell_snap(d, 12.0f, 0u);
    ST_EXPECT_EQ(d.shown_owner, 0u);
    ST_EXPECT_NEAR(d.shown_hour, 12.0f, 0);
}

// ---------------------------------------------------------------- motes (R7.3)

ST_TEST(hourlight_r7_3_motes_scatter_inside_the_pool_deterministically) {
    const HourParams p = default_hour_params();
    ST_EXPECT_EQ(pool_mote_count(p, 1.2f), 8);
    ST_EXPECT_EQ(pool_mote_count(p, 2.8f), 18);
    ST_EXPECT_EQ(pool_mote_count(p, 4.0f), 24);
    ST_EXPECT_EQ(pool_mote_count(p, 0.0f), 0);
    ST_EXPECT_NEAR(mote_day_blend(p, 2.0f), 0.0f, 0);
    ST_EXPECT_NEAR(mote_day_blend(p, 10.0f), 1.0f, 0);
    HourSource s = point_source(1, {9.0f, 0.55f, 0.8f}, 3.0f, 6.083f);
    HourSourceResult r;
    r.band = hour_band(p, s.hour);
    r.inside = 5;
    HourPoolView pool;
    make_pool_view(p, s, r, 1.0f, nullptr, 0, pool);
    ST_EXPECT_EQ(pool.band, 2);
    ST_EXPECT_NEAR(pool.answer, 1.0f, 0);
    std::vector<MoteView> a;
    std::vector<MoteView> b;
    emit_pool_motes(p, pool, 42u, 3.25f, 10.0f, a);
    emit_pool_motes(p, pool, 42u, 3.25f, 10.0f, b);
    ST_EXPECT(!a.empty());
    ST_EXPECT(a.size() <= 24u);
    ST_EXPECT_EQ(a.size(), b.size());
    for (std::size_t i = 0; i < a.size() && i < b.size(); ++i) {
        ST_EXPECT(a[i].pos.x == b[i].pos.x && a[i].pos.y == b[i].pos.y && a[i].intensity == b[i].intensity);
        ST_EXPECT(distance(a[i].pos, pool.center) < pool.reach_m);  // never outside: no ring
        ST_EXPECT(a[i].scale > 0.07f);                                // by day they are big
        ST_EXPECT(a[i].pool == 1u);
    }
    // Quiet pools have no motes; nor do faded ones.
    pool.quiet = true;
    std::vector<MoteView> q;
    emit_pool_motes(p, pool, 42u, 3.25f, 10.0f, q);
    ST_EXPECT(q.empty());
    pool.quiet = false;
    pool.strength = 0.0f;
    emit_pool_motes(p, pool, 42u, 3.25f, 10.0f, q);
    ST_EXPECT(q.empty());
    // Faint where nothing answers.
    r.inside = 0;
    make_pool_view(p, s, r, 1.0f, nullptr, 0, pool);
    ST_EXPECT_NEAR(pool.answer, p.motes.faint, 0);
    // The total cap holds over many pools.
    std::vector<MoteView> many;
    HourPoolView big = pool;
    big.reach_m = 4.0f;
    for (std::uint32_t k = 0; k < 20; ++k) {
        big.id = 100u + k;
        emit_pool_motes(p, big, 7u, 1.0f, 0.2f, many);
    }
    ST_EXPECT(many.size() <= 256u);
}

// ---------------------------------------------------------------- the paper proofs, replayed
// DATA_FORMATS appendix A. Rail z = 0 in front of the doors; numbers from CHAPTERS_V2.

ST_TEST(hourlight_proof_p2_cats_supper) {
    const HourParams p = default_hour_params();
    const float sky = 5.283f;  // 05:17
    const HourSource lantern = point_source(100, {104.6f, 1.7f, 0.9f}, 1.5f, 18.783f);
    const Vec3 clock{105.2f, 2.5f, 1.0f}, pot_small{104.0f, 1.0f, 0.9f}, window{104.8f, 2.9f, 1.2f};
    const Vec3 cat{108.4f, 0.75f, 0.6f};
    auto owner_of = [&](const std::vector<HourSource>& src, Vec3 at, float* hour) {
        One o;
        o.sky = sky;
        o.sources = src;
        o.anchor = anchor_at(at);
        const HourAnchorResult& r = o.run();
        if (hour != nullptr) *hour = r.hour;
        return r.owner;
    };
    float h = 0.0f;
    // On arrival: the lantern's pool holds the clock, the small pot and the neighbour's window.
    ST_EXPECT_EQ(owner_of({lantern}, clock, &h), 100u);
    ST_EXPECT_NEAR(h, 18.783f, 1e-4);
    ST_EXPECT_EQ(owner_of({lantern}, pot_small, nullptr), 100u);
    ST_EXPECT_EQ(owner_of({lantern}, window, nullptr), 100u);
    ST_EXPECT_EQ(owner_of({lantern}, cat, nullptr), 0u);       // the cat sleeps at 05:17
    // Plain Lokum settled on the paw mark (110.2): his 3 m pool reaches the cat, quiet.
    const Vec3 paw_root{110.2f, 0.0f, 0.9f};
    HourSource plain = point_source(1, lokum_flame_point(p, paw_root, 1.0f), 3.0f, 5.283f);
    ST_EXPECT_EQ(owner_of({plain, lantern}, cat, &h), 1u);
    ST_EXPECT(hour_is_quiet(p, h, sky));                         // nothing happens
    ST_EXPECT_EQ(owner_of({plain, lantern}, clock, nullptr), 100u);  // and he never erases Grandpa's evening
    // The taper lit at the lantern, held by the cat: Lale at x 108.15 facing right.
    HourSource taper = point_source(2, hand_flame_point(p, {108.15f, 0.0f, 0.0f}, 1.0f), 0.8f, 18.783f);
    ST_EXPECT_EQ(owner_of({lantern, taper}, cat, &h), 2u);
    ST_EXPECT_EQ(hour_band(p, h), static_cast<std::int32_t>(HourBand::Sunset));
    // The solution: Lokum carries 18:47 to the paw mark.
    HourSource evening = plain;
    evening.hour = 18.783f;
    ST_EXPECT_EQ(owner_of({evening, lantern}, cat, &h), 1u);
    ST_EXPECT_EQ(hour_band(p, h), static_cast<std::int32_t>(HourBand::Sunset));
    // His pool does not cover the lantern's objects (they keep the lantern: same hour anyway).
    ST_EXPECT(distance(evening.point, clock) > 3.0f);
    // Second answer: Lokum following, standing at the pot (root on the rail at x 108.4).
    HourSource walking = point_source(1, lokum_flame_point(p, {108.4f, 0.0f, 0.0f}, 0.0f), 1.2f, 18.783f);
    ST_EXPECT_EQ(owner_of({walking, lantern}, cat, nullptr), 1u);
    // V18 margins (0.2 m inside the reach): the taper try is marginal at the authored anchor.
    ST_EXPECT(distance(taper.point, cat) > 0.8f - 0.2f);              // 0.65: flagged in appendix B
    ST_EXPECT(distance(taper.point, Vec3{108.4f, 0.85f, 0.45f}) <= 0.8f - 0.2f);  // the proposed anchor
    ST_EXPECT(distance(walking.point, cat) <= 1.2f - 0.2f);
    ST_EXPECT(distance(evening.point, cat) <= 3.0f - 0.2f);
    ST_EXPECT(distance(lantern.point, window) <= 1.5f - 0.2f);
    // Appendix A uses the proposed anchor (F1) and lift_pot at x 108.9 (F3): Lale at 108.9..109.7,
    // a following Lokum 1.2 m behind her.
    const Vec3 cat_proposed{108.4f, 0.85f, 0.45f};
    ST_EXPECT(distance(evening.point, cat_proposed) <= 3.0f - 0.2f);
    ST_EXPECT(distance(evening.point, clock) > 3.0f + p.exit_margin);
    for (float lale_x = 108.9f; lale_x <= 109.71f; lale_x += 0.1f) {
        const HourSource follow = point_source(1, lokum_flame_point(p, {lale_x - 1.2f, 0.0f, 0.0f}, 0.0f), 1.2f, 18.783f);
        ST_EXPECT(distance(follow.point, cat_proposed) <= 1.2f - 0.2f);
    }
}

ST_TEST(hourlight_proof_i3_the_calm) {
    const HourParams p = default_hour_params();
    const Vec3 pilot{161.0f, 1.0f, 0.6f};
    const Vec3 sock{173.0f, 0.6f, 0.6f};
    auto local = [&](const std::vector<HourSource>& src, Vec3 at, float sky) {
        One o;
        o.sky = sky;
        o.sources = src;
        o.anchor = anchor_at(at);
        return o.run().hour;
    };
    // light_at_pilot = hour_at(pilot, 5.75, 23.0); calm_at_sock = hour_at(windsock, 23.0, 5.75)
    auto solved = [&](const std::vector<HourSource>& src, float sky) {
        return hour_in_window(local(src, pilot, sky), 5.75f, 23.0f) && hour_in_window(local(src, sock, sky), 23.0f, 5.75f);
    };
    // The sky alone never solves it, anywhere on the arc 04:45..07:15 (5-minute samples).
    for (int i = 0; i <= 30; ++i) {
        const float sky = 4.75f + static_cast<float>(i) / 12.0f;
        ST_EXPECT(!solved({}, sky));
    }
    // Answer B: Lokum kindled before 05:45 (05:20), settled on paw_sock (172.4), sky in daylight.
    const HourSource at_sock = point_source(1, lokum_flame_point(p, {172.4f, 0.0f, 0.0f}, 1.0f), 3.0f, 5.333f);
    ST_EXPECT(solved({at_sock}, 6.3f));
    ST_EXPECT(!solved({at_sock}, 5.5f));     // before dawn the pilot dozes
    // Answer A: daylight-kindled Lokum (06:10) on paw_bench (161.6), sky turned back before dawn.
    const HourSource at_bench = point_source(1, lokum_flame_point(p, {161.6f, 0.0f, 0.0f}, 1.0f), 3.0f, 6.167f);
    ST_EXPECT(solved({at_bench}, 5.1f));
    ST_EXPECT(!solved({at_bench}, 6.3f));    // daylight everywhere: the sock flaps
    // The two paw marks' pools never touch (6 m apart, both 3 m; nothing of the place between).
    ST_EXPECT(distance(at_sock.point, pilot) > 3.0f + p.exit_margin);
    ST_EXPECT(distance(at_bench.point, sock) > 3.0f + p.exit_margin);
    // Wrong tries: lavender Lokum at the bench under a dark sky; rose Lokum at the sock in daylight.
    const HourSource lavender_bench = point_source(1, at_bench.point, 3.0f, 5.333f);
    ST_EXPECT(!solved({lavender_bench}, 5.1f));
    const HourSource rose_sock = point_source(1, at_sock.point, 3.0f, 6.167f);
    ST_EXPECT(!solved({rose_sock}, 6.3f));
    // Answer C: a taper at the pilot (Lale at 160.75 facing right) with daylight while the sky
    // is still: works with margin; at the sock (Lale at 172.75) it is marginal (appendix B).
    const HourSource taper_pilot = point_source(2, hand_flame_point(p, {160.75f, 0.0f, 0.0f}, 1.0f), 0.8f, 6.167f);
    ST_EXPECT(solved({taper_pilot}, 5.1f));
    const HourSource taper_sock = point_source(2, hand_flame_point(p, {172.75f, 0.0f, 0.0f}, 1.0f), 0.8f, 5.333f);
    ST_EXPECT(solved({taper_sock}, 6.3f));
    ST_EXPECT(distance(taper_sock.point, sock) > 0.8f - 0.2f);              // 0.72: V18 would flag it
    ST_EXPECT(distance(taper_sock.point, Vec3{173.0f, 0.9f, 0.4f}) <= 0.6f);  // the proposed anchor
    const Vec3 sock_proposed{173.0f, 0.9f, 0.4f};
    ST_EXPECT(distance(at_sock.point, sock_proposed) <= 3.0f - 0.2f);
    ST_EXPECT(distance(at_bench.point, sock_proposed) > 3.0f + p.exit_margin);
    // V15: the progress windows lie on band edges; the arc's bands are wholly in or out.
    ST_EXPECT_EQ(hour_band(p, 5.75f), static_cast<std::int32_t>(HourBand::Dawn));
    ST_EXPECT_EQ(hour_band(p, 5.7f), static_cast<std::int32_t>(HourBand::Predawn));
}

ST_TEST(hourlight_proof_hour_garden_pools_cover_their_own_cottage_only) {
    // CORE_DELTA 6.1 / SLICE_ASSETS.md: cottages at X = 3, 9, 15, 21; the kit's anchors relative
    // to X (chapters/sandbox_hour.json uses exactly these).
    const HourParams p = default_hour_params();
    const Vec3 kit[] = {{-0.8f, 1.5f, 3.0f},  {-0.8f, 1.0f, 2.85f}, {0.6f, 0.2f, 2.7f}, {0.5f, 0.4f, 2.6f},
                        {0.0f, 0.02f, 2.0f}, {1.5f, 1.0f, 2.6f},   {1.0f, 1.2f, 3.0f}, {0.4f, 2.3f, 2.9f}};
    const float xs[] = {3.0f, 9.0f, 15.0f, 21.0f};
    for (int c = 0; c < 4; ++c) {
        const float x = xs[c];
        const HourSource lokum = point_source(1, lokum_flame_point(p, {x, 0.0f, 0.8f}, 1.0f), 3.0f, 6.083f);
        const HourSource lamp = point_source(100, {x - 0.3f, 2.0f, 2.4f}, 2.8f, 12.0f);
        for (int other = 0; other < 4; ++other) {
            for (const Vec3& k : kit) {
                const Vec3 a{xs[other] + k.x, k.y, k.z};
                const bool own = other == c;
                const float dl = distance(lokum.point, a);
                const float dm = distance(lamp.point, a);
                // own cottage: inside both with the V18 margin; others: outside with the exit margin
                if (own) {
                    ST_EXPECT(dl <= 3.0f - 0.2f);
                    ST_EXPECT(dm <= 2.8f - 0.2f);
                } else {
                    ST_EXPECT(dl > 3.0f + p.exit_margin + 0.2f);
                    ST_EXPECT(dm > 2.8f + p.exit_margin + 0.2f);
                }
            }
        }
    }
    // The foil lamp in front of the path between cottages 2 and 3 reaches nothing of the place.
    const Vec3 foil{12.0f, 2.0f, -1.2f};
    for (const float x : xs) {
        for (const Vec3& k : kit) ST_EXPECT(distance(foil, Vec3{x + k.x, k.y, k.z}) > 2.8f + p.exit_margin);
    }
    // Lale at x 6 with Lokum walking behind her (x 4.8): his 1.2 m pool reaches no kit.
    const Vec3 walk = lokum_flame_point(p, {4.8f, 0.0f, 0.0f}, 0.0f);
    for (const float x : xs) {
        for (const Vec3& k : kit) ST_EXPECT(distance(walk, Vec3{x + k.x, k.y, k.z}) > 1.2f + p.exit_margin);
    }
}
