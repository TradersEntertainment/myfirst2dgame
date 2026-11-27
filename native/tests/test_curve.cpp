// test_curve.cpp - easing, tracks (incl. cyclic through midnight), gradients, polylines, smoothing.
#include <cmath>
#include <vector>

#include "st_curve.h"
#include "st_test.h"

using namespace st;

ST_TEST(curve_easing) {
    for (int i = 0; i < static_cast<int>(Ease::Count); ++i) {
        const Ease e = static_cast<Ease>(i);
        ST_EXPECT_NEAR(ease(e, 0.0f), 0.0f, 1e-5);
        ST_EXPECT_NEAR(ease(e, 1.0f), 1.0f, 1e-5);
        Ease back = Ease::Linear;
        ST_EXPECT(parse_ease(ease_name(e), back) && back == e);
    }
    ST_EXPECT_NEAR(ease(Ease::InOutCubic, 0.5f), 0.5f, 1e-5);
    ST_EXPECT(ease(Ease::OutBack, 0.7f) > 1.0f);  // overshoot is the point of back easing
    Ease x = Ease::Linear;
    ST_EXPECT(!parse_ease("in_out_wobble", x));
    Interp ip = Interp::Linear;
    ST_EXPECT(parse_interp("cubic", ip) && ip == Interp::Cubic);
}

ST_TEST(curve_track_linear_step) {
    Track t;
    ST_EXPECT(t.set({{0.0f, 0.0f}, {1.0f, 10.0f}, {3.0f, 30.0f}}, Interp::Linear, 0.0f));
    ST_EXPECT_NEAR(t.eval(-5.0f), 0.0f, 0);
    ST_EXPECT_NEAR(t.eval(0.5f), 5.0f, 1e-5);
    ST_EXPECT_NEAR(t.eval(2.0f), 20.0f, 1e-5);
    ST_EXPECT_NEAR(t.eval(9.0f), 30.0f, 0);
    Track s;
    ST_EXPECT(s.set({{0.0f, 1.0f}, {1.0f, 2.0f}}, Interp::Step, 0.0f));
    ST_EXPECT_NEAR(s.eval(0.99f), 1.0f, 0);
    ST_EXPECT_NEAR(s.eval(1.0f), 2.0f, 0);
    Track bad;
    ST_EXPECT(!bad.set({{1.0f, 0.0f}, {1.0f, 1.0f}}, Interp::Linear, 0.0f));
    ST_EXPECT(!bad.set({}, Interp::Linear, 0.0f));
    ST_EXPECT(!bad.set({{0.0f, 0.0f}, {24.0f, 1.0f}}, Interp::Linear, 24.0f));
    ST_EXPECT(bad.empty());
}

ST_TEST(curve_track_monotone_cubic) {
    // Keys with a plateau: monotone cubic must not overshoot between keys.
    Track t;
    ST_EXPECT(t.set({{0.0f, 0.0f}, {1.0f, 1.0f}, {2.0f, 1.0f}, {3.0f, 5.0f}, {4.0f, 5.2f}}, Interp::Cubic, 0.0f));
    for (int i = 0; i <= 400; ++i) {
        const float x = static_cast<float>(i) * 0.01f;
        const float y = t.eval(x);
        if (x >= 1.0f && x <= 2.0f) ST_EXPECT_NEAR(y, 1.0f, 1e-5);
        ST_EXPECT(y >= -1e-5f && y <= 5.2f + 1e-5f);
    }
    for (float x : {0.0f, 1.0f, 2.0f, 3.0f, 4.0f}) ST_EXPECT_NEAR(t.eval(x), t.keys()[static_cast<std::size_t>(x)].y, 1e-5);
    // Monotone data -> monotone curve.
    float prev = t.eval(0.0f);
    for (int i = 1; i <= 400; ++i) {
        const float y = t.eval(static_cast<float>(i) * 0.01f);
        ST_EXPECT(y >= prev - 1e-5f);
        prev = y;
    }
}

ST_TEST(curve_track_cyclic_midnight) {
    // An hour track for a lamp: on at night, keys wrap past midnight (22 -> 23.5 -> 0.5 -> 6).
    Track t;
    ST_EXPECT(t.set({{0.5f, 1.0f}, {6.0f, 0.0f}, {20.0f, 0.0f}, {22.0f, 1.0f}}, Interp::Linear, 24.0f));
    ST_EXPECT_NEAR(t.eval(23.0f), 1.0f, 1e-5);       // between 22 and 24.5 both 1
    ST_EXPECT_NEAR(t.eval(0.0f), 1.0f, 1e-5);
    ST_EXPECT_NEAR(t.eval(24.25f), 1.0f, 1e-5);      // continuous t beyond 24 works too
    ST_EXPECT_NEAR(t.eval(3.25f), 0.5f, 1e-5);
    ST_EXPECT_NEAR(t.eval(21.0f), 0.5f, 1e-5);
    ST_EXPECT_NEAR(t.eval(21.0f + 48.0f), 0.5f, 1e-4);
    ST_EXPECT_NEAR(t.eval(-3.0f), 0.5f, 1e-5);  // -3 h is 21:00 of the previous day
    // Cubic cyclic is continuous across the wrap point.
    Track c;
    ST_EXPECT(c.set({{2.0f, 0.2f}, {8.0f, 1.0f}, {14.0f, 0.4f}, {20.0f, 0.9f}}, Interp::Cubic, 24.0f));
    ST_EXPECT_NEAR(c.eval(1.999f), c.eval(2.001f), 2e-3);
    ST_EXPECT_NEAR(c.eval(25.9999f), c.eval(1.9999f), 1e-4);
    float lo = 10.0f;
    float hi = -10.0f;
    for (int i = 0; i < 2400; ++i) {
        const float y = c.eval(static_cast<float>(i) * 0.01f);
        lo = y < lo ? y : lo;
        hi = y > hi ? y : hi;
    }
    ST_EXPECT(lo >= 0.2f - 1e-4f && hi <= 1.0f + 1e-4f);
}

ST_TEST(curve_color_track) {
    ColorTrack g;
    ST_EXPECT(g.set({{0.0f, {0.0f, 0.0f, 0.0f, 1.0f}}, {10.0f, {1.0f, 0.5f, 0.0f, 1.0f}}}, Interp::Linear, 0.0f));
    const Color c = g.eval(5.0f);
    ST_EXPECT_NEAR(c.r, 0.5f, 1e-5);
    ST_EXPECT_NEAR(c.g, 0.25f, 1e-5);
}

ST_TEST(curve_polyline) {
    Polyline p;
    p.set({{0.0f, 0.0f, 0.0f}, {3.0f, 0.0f, 0.0f}, {3.0f, 4.0f, 0.0f}, {3.0f, 4.0f, 0.0f}});
    ST_EXPECT_EQ(p.count(), 3u);  // duplicate removed
    ST_EXPECT_NEAR(p.length(), 7.0f, 1e-5);
    ST_EXPECT(approx_eq(p.point_at(5.0f), Vec3{3.0f, 2.0f, 0.0f}, 1e-5f));
    ST_EXPECT(approx_eq(p.point_at(-1.0f), Vec3{0.0f, 0.0f, 0.0f}, 1e-5f));
    ST_EXPECT(approx_eq(p.point_at(99.0f), Vec3{3.0f, 4.0f, 0.0f}, 1e-5f));
    ST_EXPECT(approx_eq(p.tangent_at(1.0f), Vec3{1.0f, 0.0f, 0.0f}, 1e-5f));
    ST_EXPECT(approx_eq(p.tangent_at(4.0f), Vec3{0.0f, 1.0f, 0.0f}, 1e-5f));
    float d2 = 0.0f;
    ST_EXPECT_NEAR(p.project({1.0f, 1.0f, 0.0f}, &d2), 1.0f, 1e-5);
    ST_EXPECT_NEAR(d2, 1.0f, 1e-5);
    ST_EXPECT_NEAR(p.project({5.0f, 3.0f, 0.0f}, nullptr), 6.0f, 1e-5);
    ST_EXPECT_NEAR(p.s_at_x(1.5f), 1.5f, 1e-5);
    ST_EXPECT_NEAR(p.s_at_x(-1.0f), -1.0f, 0);
}

ST_TEST(curve_smoothing) {
    float v = 0.0f;
    float x = 0.0f;
    bool overshoot = false;
    for (int i = 0; i < 600; ++i) {
        x = smooth_damp(x, 10.0f, v, 0.5f, 1.0f / 120.0f);
        if (x > 10.0f + 1e-4f) overshoot = true;
    }
    ST_EXPECT(!overshoot);
    ST_EXPECT_NEAR(x, 10.0f, 1e-2);
    // Frame-rate independence (approximately): 60 Hz vs 240 Hz reach similar values.
    float a = 0.0f, va = 0.0f, b = 0.0f, vb = 0.0f;
    for (int i = 0; i < 30; ++i) a = smooth_damp(a, 1.0f, va, 0.4f, 1.0f / 60.0f);
    for (int i = 0; i < 120; ++i) b = smooth_damp(b, 1.0f, vb, 0.4f, 1.0f / 240.0f);
    ST_EXPECT_NEAR(a, b, 0.02);
    // Angles take the short way.
    float ang = 170.0f, av = 0.0f;
    for (int i = 0; i < 240; ++i) ang = smooth_damp_deg(ang, -170.0f, av, 0.2f, 1.0f / 120.0f);
    ST_EXPECT_NEAR(wrap_deg(ang), -170.0f, 0.5);
    ST_EXPECT_NEAR(exp_approach(0.0f, 1.0f, 1000.0f, 1.0f), 1.0f, 1e-4);
    Spring1 s;
    for (int i = 0; i < 1200; ++i) s.step(1.0f, 12.0f, 1.0f, 1.0f / 120.0f);
    ST_EXPECT_NEAR(s.x, 1.0f, 1e-3);
}
