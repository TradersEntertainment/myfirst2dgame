// test_sky.cpp - M2: the frozen sun/moon formula against literal numbers (DATA_FORMATS 3.4 and
// native/tools/puzzle_reference.py), wrap across midnight, the analytic puzzle helpers, the
// astrolabe time control, the sky model (pure queries vs the stateful Sky), wind and gusts,
// and continuity (no pops) of every SkyView field while time turns.
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include "st_catalog.h"
#include "st_chapter.h"
#include "st_frame.h"
#include "st_math.h"
#include "st_mood.h"
#include "st_sky.h"
#include "st_str.h"
#include "st_test.h"

using namespace st;

namespace {

// The sandbox chapter's paths (chapters/sandbox.json).
BodyPath sandbox_sun() { return BodyPath{5.5f, 19.5f, 62.0f, -70.0f, 70.0f, 30.0f}; }
BodyPath sandbox_moon() { return BodyPath{18.0f, 6.2f, 45.0f, 60.0f, -60.0f, 20.0f}; }

void expect_vec(Vec3 a, float x, float y, float z, float eps) {
    ST_EXPECT_NEAR(a.x, x, eps);
    ST_EXPECT_NEAR(a.y, y, eps);
    ST_EXPECT_NEAR(a.z, z, eps);
}

Mood builtin(const char* id) {
    Mood m;
    builtin_mood_preset(id, m);
    return m;
}

// A whole-day sky from the built-in presets, keys written across midnight on purpose.
SkyModel day_model() {
    SkyModel m;
    m.sun = sandbox_sun();
    m.moon = sandbox_moon();
    m.moon_phase = 0.45f;
    std::vector<MoodKeyframe> keys = {
        {4.75f, builtin("predawn")}, {5.5f, builtin("blue_hour")}, {6.1f, builtin("dawn")},
        {7.25f, builtin("morning")}, {13.0f, builtin("noon")},     {17.5f, builtin("golden")},
        {19.0f, builtin("sunset")},  {20.0f, builtin("dusk")},     {21.0f, builtin("night")},
        {25.5f, builtin("aurora_night")},  // = 01:30
    };
    std::vector<std::string> errors;
    ST_EXPECT(set_sky_keys(m, keys, "day", errors));
    ST_EXPECT(errors.empty());
    return m;
}

// Every SkyView field as a flat list (directions and colours by component).
void flatten(const SkyView& s, std::vector<float>& out) {
    out.clear();
    auto v3 = [&](Vec3 v) {
        out.push_back(v.x);
        out.push_back(v.y);
        out.push_back(v.z);
    };
    auto c3 = [&](Color c) {
        out.push_back(c.r);
        out.push_back(c.g);
        out.push_back(c.b);
    };
    v3(s.sun_dir);
    out.push_back(s.sun_elevation_deg);
    out.push_back(s.sun_lux);
    c3(s.sun_color);
    out.push_back(s.sun_disc_scale);
    v3(s.moon_dir);
    out.push_back(s.moon_elevation_deg);
    out.push_back(s.moon_lux);
    c3(s.moon_color);
    out.push_back(s.moon_phase);
    c3(s.zenith_color);
    c3(s.horizon_color);
    out.push_back(s.sky_light_intensity);
    c3(s.sky_light_tint);
    out.push_back(s.fog_density);
    out.push_back(s.fog_height_falloff);
    out.push_back(s.fog_base_height_m);
    out.push_back(s.fog_start_m);
    c3(s.fog_color);
    out.push_back(s.fog_volumetric);
    c3(s.fog_albedo);
    out.push_back(s.cloud_coverage);
    out.push_back(s.cloud_density);
    c3(s.cloud_color);
    out.push_back(s.cloud_speed);
    out.push_back(s.star_visibility);
    out.push_back(s.aurora);
    c3(s.aurora_color_a);
    c3(s.aurora_color_b);
    v3(s.wind);
    out.push_back(s.gust);
    out.push_back(s.exposure_bias_ev);
    out.push_back(s.grade_temperature_k);
    out.push_back(s.grade_tint);
    out.push_back(s.grade_saturation);
    out.push_back(s.grade_contrast);
    c3(s.grade_gain);
    c3(s.grade_shadow_tint);
    c3(s.grade_highlight_tint);
    out.push_back(s.bloom_intensity);
    out.push_back(s.bloom_threshold);
    out.push_back(s.vignette);
    out.push_back(s.grain);
}

bool same_view(const SkyView& a, const SkyView& b) {
    std::vector<float> fa;
    std::vector<float> fb;
    flatten(a, fa);
    flatten(b, fb);
    if (fa.size() != fb.size() || a.t != b.t || a.hour != b.hour) return false;
    for (std::size_t i = 0; i < fa.size(); ++i) {
        if (fa[i] != fb[i]) return false;  // bitwise identical, not approximately
    }
    return true;
}

// Max per-step change of every flattened field while t scans [t0, t1) in steps of dt.
std::vector<float> max_steps(const SkyModel& m, float t0, float t1, float dt) {
    std::vector<float> prev;
    std::vector<float> cur;
    std::vector<float> best;
    SkyView v;
    const GustSample g;
    const std::int32_t n = static_cast<std::int32_t>((t1 - t0) / dt);
    for (std::int32_t i = 0; i <= n; ++i) {
        // t from an integer step count (no accumulated rounding).
        const float t = t0 + dt * static_cast<float>(i);
        sample_sky_view(m, t, g, v);
        flatten(v, cur);
        if (best.empty()) best.assign(cur.size(), 0.0f);
        if (!prev.empty()) {
            for (std::size_t k = 0; k < cur.size(); ++k) best[k] = max_of(best[k], abs_of(cur[k] - prev[k]));
        }
        prev = cur;
    }
    return best;
}

}  // namespace

// ---------------------------------------------------------------- the frozen formula

ST_TEST(sky_body_formula_literals) {
    // Values from an independent double-precision implementation (puzzle_reference.py).
    const BodyPath sun = sandbox_sun();
    float e = 0.0f;
    expect_vec(body_direction(sun, 6.5f, &e), -0.841040f, 0.238471f, 0.485575f, 2e-5f);
    ST_EXPECT_NEAR(e, 13.796298f, 1e-3);
    expect_vec(body_direction(sun, 5.5f), -0.939693f, 0.0f, 0.342020f, 2e-5f);     // rise: e = 0, az = az_rise
    expect_vec(body_direction(sun, 12.5f), 0.0f, 0.882948f, 0.469472f, 2e-5f);     // noon of the path: peak
    expect_vec(body_direction(sun, 19.5f), 0.939693f, 0.0f, 0.342020f, 2e-5f);     // set
    expect_vec(body_direction(sun, 0.5f), 0.0f, -0.5f, 0.866025f, 2e-5f);          // night midpoint
    expect_vec(body_direction(sun, 23.0f), 0.320071f, -0.449790f, 0.833813f, 2e-5f);
    const BodyState s = body_state(sun, 12.5f);
    ST_EXPECT(s.day);
    ST_EXPECT_NEAR(s.phase, 0.5f, 1e-6);
    ST_EXPECT_NEAR(s.azimuth_deg, 0.0f, 1e-4);
    ST_EXPECT_NEAR(body_elevation_deg(sun, 12.5f), 62.0f, 1e-4);
    ST_EXPECT_NEAR(body_azimuth_deg(sun, 5.5f), -70.0f, 1e-4);
    const BodyState n = body_state(sun, 0.5f);
    ST_EXPECT(!n.day);
    ST_EXPECT_NEAR(n.phase, 0.5f, 1e-6);
    // Hand-computed: a 6..18 path with peak 90 at noon is straight up; az 0 at noon.
    const BodyPath simple{6.0f, 18.0f, 90.0f, -90.0f, 90.0f, 30.0f};
    expect_vec(body_direction(simple, 12.0f), 0.0f, 1.0f, 0.0f, 1e-5f);
    expect_vec(body_direction(simple, 9.0f), -0.313967f, 0.896019f, 0.313967f, 1e-5f);  // e = 90 sin(pi/4), az = -45
    // Always a unit vector.
    for (std::int32_t i = 0; i < 480; ++i) {
        const float h = static_cast<float>(i) * 0.05f;
        ST_EXPECT_NEAR(length(body_direction(sun, h)), 1.0f, 1e-5);
    }
    // Degenerate input never produces NaN.
    const Vec3 d = body_direction(sun, std::nanf(""));
    ST_EXPECT(is_finite(d.x) && is_finite(d.y) && is_finite(d.z));
    const BodyPath never{6.0f, 6.0f, 60.0f, -70.0f, 70.0f, 30.0f};  // rise == set: never rises
    ST_EXPECT(body_elevation_deg(never, 12.0f) <= 0.0f);
    ST_EXPECT(is_finite(body_direction(never, 6.0f).x));
}

ST_TEST(sky_body_wraps_midnight) {
    const BodyPath moon = sandbox_moon();  // rises 18:00, sets 06:12: its day crosses midnight
    expect_vec(body_direction(moon, 18.0f), 0.866025f, 0.0f, 0.5f, 2e-5f);
    expect_vec(body_direction(moon, 0.0f), 0.012142f, 0.706923f, 0.707187f, 2e-5f);
    expect_vec(body_direction(moon, 23.9f), 0.024299f, 0.706370f, 0.707426f, 2e-5f);
    expect_vec(body_direction(moon, 0.1f), 0.0f, 0.707107f, 0.707107f, 2e-5f);    // its peak
    expect_vec(body_direction(moon, 12.1f), 0.0f, -0.342020f, 0.939693f, 2e-5f);  // night midpoint
    // Continuous t: 25.0 == 01:00, -1 == 23:00, 48.5 == 00:30.
    expect_vec(body_direction(moon, 25.0f), -0.111078f, 0.692104f, 0.713200f, 2e-5f);
    const Vec3 a = body_direction(moon, 25.0f);
    const Vec3 b = body_direction(moon, 1.0f);
    ST_EXPECT(approx_eq(a, b, 1e-5f));
    ST_EXPECT(approx_eq(body_direction(moon, -1.0f), body_direction(moon, 23.0f), 1e-5f));
    ST_EXPECT(approx_eq(body_direction(moon, 48.5f), body_direction(moon, 0.5f), 1e-4f));
    // No jump across midnight, rise or set.
    for (float h : {0.0f, 6.2f, 18.0f, 5.5f, 19.5f}) {
        for (const BodyPath& p : {moon, sandbox_sun()}) {
            const Vec3 before = body_direction(p, h - 0.001f);
            const Vec3 after = body_direction(p, h + 0.001f);
            ST_EXPECT(distance(before, after) < 1e-3f);
        }
    }
}

// ---------------------------------------------------------------- analytic helpers

ST_TEST(sky_shadow_and_beam_helpers) {
    const BodyPath sun = sandbox_sun();
    Vec3 s;
    // DATA_FORMATS Appendix A: gnomon tip (16, 0.6, 0.8), ground plane, 06:30 -> (18.116, 0, -0.422).
    ST_EXPECT(shadow_point_on_plane(Vec3{16.0f, 0.6f, 0.8f}, body_direction(sun, 6.5f), Vec3{}, Vec3{0.0f, 1.0f, 0.0f}, s));
    expect_vec(s, 18.116085f, 0.0f, -0.421722f, 2e-4f);
    // Sundial on target (18.1, 0, -0.4) +- 0.3 from about 06:25 to 06:38 (reference: 6.41..6.64).
    const Vec3 target{18.1f, 0.0f, -0.4f};
    const float hours[] = {6.3f, 6.45f, 6.6f, 6.75f};
    const float dists[] = {0.653184f, 0.156522f, 0.208785f, 0.487322f};
    for (std::size_t i = 0; i < 4; ++i) {
        ST_EXPECT(shadow_point_on_plane(Vec3{16.0f, 0.6f, 0.8f}, body_direction(sun, hours[i]), Vec3{},
                                        Vec3{0.0f, 1.0f, 0.0f}, s));
        ST_EXPECT_NEAR(distance(s, target), dists[i], 1e-3);
    }
    // Light below the plane, or grazing: no shadow.
    ST_EXPECT(!shadow_point_on_plane(Vec3{0.0f, 1.0f, 0.0f}, body_direction(sun, 0.5f), Vec3{}, Vec3{0.0f, 1.0f, 0.0f}, s));
    ST_EXPECT(!shadow_point_on_plane(Vec3{0.0f, 1.0f, 0.0f}, Vec3{1.0f, 0.0f, 0.0f}, Vec3{}, Vec3{0.0f, 1.0f, 0.0f}, s));
    // A wall facing the camera (normal -Z), light from the front-left: hand computed.
    ST_EXPECT(shadow_point_on_plane(Vec3{0.0f, 1.0f, -1.0f}, normalized(Vec3{-1.0f, 0.0f, -1.0f}), Vec3{0.0f, 0.0f, 0.0f},
                                    Vec3{0.0f, 0.0f, -1.0f}, s));
    expect_vec(s, 1.0f, 1.0f, 0.0f, 1e-5f);
    // Sunlight travels at about -15.8 degrees in the play plane at 06:30 (beam "accept" window).
    ST_EXPECT_NEAR(sunbeam_angle_deg(body_direction(sun, 6.5f)), -15.830290f, 2e-3);
    Vec2 d;
    ST_EXPECT(sunbeam_direction_2d(body_direction(sun, 6.5f), d));
    ST_EXPECT_NEAR(length(d), 1.0f, 1e-5);
    ST_EXPECT(d.x > 0.0f && d.y < 0.0f);  // morning sun on the left: light travels right and down
    ST_EXPECT(!sunbeam_direction_2d(Vec3{0.0f, 0.0f, 1.0f}, d));
    ST_EXPECT_NEAR(d.y, -1.0f, 0);
    const Vec2 xy = body_xy(body_direction(sun, 6.5f));
    ST_EXPECT_NEAR(xy.x, -0.962074f, 1e-4);  // sun_x / sun_y builtins
    ST_EXPECT_NEAR(xy.y, 0.272789f, 1e-4);
    ST_EXPECT_NEAR(body_xy(Vec3{0.0f, 0.0f, 1.0f}).y, 1.0f, 0);
    // elevation_of / azimuth_of invert the formula.
    for (float h : {6.0f, 9.0f, 12.5f, 17.0f, 22.0f}) {
        const BodyState b = body_state(sun, h);
        ST_EXPECT_NEAR(elevation_of(b.dir), b.elevation_deg, 1e-3);
        ST_EXPECT_NEAR(azimuth_of(b.dir), b.azimuth_deg, 1e-3);
    }
    ST_EXPECT_NEAR(azimuth_of(Vec3{0.0f, 1.0f, 0.0f}), 0.0f, 0);
    ST_EXPECT_NEAR(elevation_of(Vec3{}), 0.0f, 0);
}

// ---------------------------------------------------------------- the astrolabe

ST_TEST(sky_time_fixed_and_repair) {
    TimeSpec fixed;
    fixed.mode = TimeMode::Fixed;
    fixed.start = 5.283f;
    float t = 9.0f;
    float v = 3.0f;
    ST_EXPECT(time_control_step(fixed, 1.0f, 0.1f, t, v) == TimeLimit::None);
    ST_EXPECT_NEAR(t, 5.283f, 0);
    ST_EXPECT_NEAR(v, 0.0f, 0);
    ST_EXPECT_NEAR(time_clamp(fixed, 20.0f), 5.283f, 0);
    TimeSpec arc;
    arc.arc_lo = 4.75f;
    arc.arc_hi = 7.25f;
    arc.start = 5.0f;
    t = std::nanf("");
    v = std::nanf("");
    time_control_step(arc, std::nanf(""), std::nanf(""), t, v);
    ST_EXPECT_NEAR(t, 5.0f, 0);
    ST_EXPECT_NEAR(v, 0.0f, 0);
}

ST_TEST(sky_time_arc_soft_stop) {
    TimeSpec arc;
    arc.mode = TimeMode::Arc;
    arc.arc_lo = 4.75f;
    arc.arc_hi = 7.25f;
    arc.start = 5.0f;
    arc.turn_rate = 0.6f;
    arc.inertia = 0.35f;
    float t = arc.start;
    float v = 0.0f;
    const float dt = 1.0f / 120.0f;
    float max_dv = 0.0f;
    bool hit_high = false;
    float prev_v = v;
    for (std::int32_t i = 0; i < 120 * 12; ++i) {  // push forward for 12 s
        const TimeLimit lim = time_control_step(arc, 1.0f, dt, t, v);
        ST_EXPECT(t >= arc.arc_lo && t <= arc.arc_hi);
        max_dv = max_of(max_dv, abs_of(v - prev_v));
        prev_v = v;
        if (lim == TimeLimit::High) hit_high = true;
    }
    ST_EXPECT(hit_high);
    ST_EXPECT_NEAR(t, 7.25f, 1e-4);
    ST_EXPECT_NEAR(v, 0.0f, 1e-3);
    // No velocity jumps: inertia limits the change per step to about rate * dt / inertia.
    ST_EXPECT(max_dv <= 0.6f * dt / 0.35f + 1e-4f);
    // The soft stop: inside the zone the speed toward the end shrinks with the distance left.
    t = 7.1f;  // 0.15 h from the end, inside the 0.25 h soft zone
    v = 0.6f;
    time_control_step(arc, 1.0f, dt, t, v);
    ST_EXPECT(v < 0.6f && v > 0.0f);
    // Reverse and coast: releasing the input lets the dial come to rest by inertia.
    t = 6.0f;
    v = 0.0f;
    for (std::int32_t i = 0; i < 60; ++i) time_control_step(arc, -1.0f, dt, t, v);
    ST_EXPECT(v < -0.05f && t < 6.0f);
    for (std::int32_t i = 0; i < 600; ++i) time_control_step(arc, 0.0f, dt, t, v);
    ST_EXPECT_NEAR(v, 0.0f, 1e-4);
    const float rest = t;
    time_control_step(arc, 0.0f, dt, t, v);
    ST_EXPECT_NEAR(t, rest, 1e-5);
    // Pushing into the low end reports Low.
    t = 4.75f;
    v = 0.0f;
    ST_EXPECT(time_control_step(arc, -1.0f, dt, t, v) == TimeLimit::Low);
    // Inertia 0: velocity follows the input at once.
    arc.inertia = 0.0f;
    t = 6.0f;
    v = 0.0f;
    time_control_step(arc, 0.5f, dt, t, v);
    ST_EXPECT_NEAR(v, 0.3f, 1e-6);
}

ST_TEST(sky_time_arc_across_midnight) {
    TimeSpec arc;  // Kuzey: 22:30 .. 01:30
    arc.mode = TimeMode::Arc;
    arc.arc_lo = 22.5f;
    arc.arc_hi = 25.5f;
    arc.start = 23.0f;
    arc.turn_rate = 1.0f;
    arc.inertia = 0.1f;
    float t = arc.start;
    float v = 0.0f;
    bool crossed = false;
    float prev_hour = hour_of(t);
    for (std::int32_t i = 0; i < 120 * 8; ++i) {
        time_control_step(arc, 1.0f, 1.0f / 120.0f, t, v);
        const float h = hour_of(t);
        if (h < prev_hour) crossed = true;  // the hour wrapped past midnight ...
        ST_EXPECT(abs_of(hour_delta(prev_hour, h)) < 0.02f);  // ... without a jump
        prev_hour = h;
    }
    ST_EXPECT(crossed);
    ST_EXPECT_NEAR(t, 25.5f, 1e-4);
    ST_EXPECT_NEAR(hour_of(t), 1.5f, 1e-4);
    // time_for_hour picks the continuous time inside the arc.
    ST_EXPECT_NEAR(time_for_hour(arc, 23.0f, 0.5f), 24.5f, 1e-4);
    ST_EXPECT_NEAR(time_for_hour(arc, 25.0f, 23.25f), 23.25f, 1e-4);
    ST_EXPECT_NEAR(time_for_hour(arc, 23.0f, 2.0f), 25.5f, 1e-4);   // outside: nearest end on the circle
    ST_EXPECT_NEAR(time_for_hour(arc, 23.0f, 21.0f), 22.5f, 1e-4);
    ST_EXPECT_NEAR(time_clamp(arc, 30.0f), 25.5f, 0);
    ST_EXPECT_NEAR(time_clamp(arc, 3.0f), 22.5f, 0);
}

ST_TEST(sky_time_loop) {
    TimeSpec loop;
    loop.mode = TimeMode::Loop;
    loop.arc_lo = 0.0f;
    loop.arc_hi = 24.0f;
    loop.start = 23.5f;
    loop.turn_rate = 2.0f;
    loop.inertia = 0.0f;
    float t = loop.start;
    float v = 0.0f;
    float prev = hour_of(t);
    for (std::int32_t i = 0; i < 120 * 3; ++i) {
        time_control_step(loop, 1.0f, 1.0f / 120.0f, t, v);
        ST_EXPECT(t >= 0.0f && t < 24.0f);
        ST_EXPECT(abs_of(hour_delta(prev, hour_of(t))) < 0.05f);
        prev = hour_of(t);
    }
    ST_EXPECT_NEAR(t, 5.5f, 1e-3);  // 23.5 + 6 h, wrapped
    ST_EXPECT_NEAR(time_for_hour(loop, 23.0f, 1.0f), 1.0f, 1e-4);
    ST_EXPECT_NEAR(time_clamp(loop, 26.0f), 2.0f, 1e-5);
}

// ---------------------------------------------------------------- the sky model

ST_TEST(sky_model_keys_and_errors) {
    SkyModel m;
    std::vector<std::string> errors;
    Mood a = default_mood();
    a.set(SkyField::SunLux, 2.0f);
    Mood b = default_mood();
    b.set(SkyField::SunLux, 8.0f);
    Mood c = default_mood();
    c.set(SkyField::SunLux, 5.0f);
    // Written across midnight: 22.5, 23.5, 24.5 (= 00:30), plus a duplicate and a NaN.
    ST_EXPECT(!set_sky_keys(m, {{23.5f, b}, {24.5f, c}, {22.5f, a}, {47.5f, a}, {std::nanf(""), a}}, "t: sky.keys", errors));
    ST_EXPECT_EQ(errors.size(), static_cast<std::size_t>(2));
    ST_EXPECT(contains(errors[0], "t: sky.keys[3]: two sky keys at hour 23.5"));
    ST_EXPECT(contains(errors[1], "t: sky.keys[4]: hour is not a finite number"));
    ST_EXPECT_EQ(m.key_hours.size(), static_cast<std::size_t>(3));
    ST_EXPECT_NEAR(m.key_hours[0], 0.5f, 1e-5);
    ST_EXPECT_NEAR(m.key_hours[2], 23.5f, 1e-5);
    ST_EXPECT_NEAR(sample_mood_field(m, 22.5f, SkyField::SunLux), 2.0f, 1e-5);
    ST_EXPECT_NEAR(sample_mood_field(m, 23.5f, SkyField::SunLux), 8.0f, 1e-5);
    ST_EXPECT_NEAR(sample_mood_field(m, 24.5f, SkyField::SunLux), 5.0f, 1e-5);
    ST_EXPECT_NEAR(sample_mood_field(m, 0.5f, SkyField::SunLux), 5.0f, 1e-5);
    // Monotone cubic: no overshoot between keys, and the long segment 00:30 -> 22:30 wraps too.
    for (std::int32_t i = 0; i < 2400; ++i) {
        const float h = static_cast<float>(i) * 0.01f;
        const float x = sample_mood_field(m, h, SkyField::SunLux);
        ST_EXPECT(x >= 2.0f - 1e-4f && x <= 8.0f + 1e-4f);
    }
    // No keys: the default mood all day.
    SkyModel empty;
    errors.clear();
    ST_EXPECT(set_sky_keys(empty, {}, "e", errors));
    ST_EXPECT_NEAR(sample_mood_field(empty, 3.0f, SkyField::SunLux), 10.0f, 0);
    // A default-constructed model (never built) still answers with defaults.
    const SkyModel raw;
    ST_EXPECT_NEAR(sample_mood(raw, 7.0f).get(SkyField::FogDensity), 0.02f, 0);
    // Non-finite values in a key are sanitised before they reach the tracks.
    Mood bad = default_mood();
    bad.set(SkyField::FogDensity, std::nanf(""));
    bad.set(SkyField::Stars, 9.0f);
    SkyModel s;
    ST_EXPECT(set_sky_keys(s, {{3.0f, bad}}, "b", errors));
    ST_EXPECT_NEAR(sample_mood_field(s, 9.0f, SkyField::FogDensity), 0.02f, 0);
    ST_EXPECT_NEAR(sample_mood_field(s, 9.0f, SkyField::Stars), 1.0f, 0);
}

ST_TEST(sky_model_from_chapter) {
    Chapter ch;
    ch.meta.id = "t";
    ch.strings = {"dawn_warm", "dawn", "no_such_mood"};
    ch.sky.sun = sandbox_sun();
    ch.sky.moon = sandbox_moon();
    ch.sky.moon_phase = 1.25f;  // wraps to 0.25
    ch.sky.gust_rate = 0.5f;
    MoodKey k0;
    k0.hour = 6.0f;
    k0.preset = 0;  // a data preset (catalog) ...
    MoodKey k1;
    k1.hour = 12.0f;
    k1.preset = 1;  // ... a built-in ...
    k1.overrides.emplace_back(SkyField::FogDensity, 0.07f);
    MoodKey k2;
    k2.hour = 20.0f;
    k2.preset = 2;  // ... and an unknown one
    ch.sky.keys = {k0, k1, k2};
    Catalog catalog;
    MoodPreset p;
    p.id = "dawn_warm";
    p.mood = default_mood();
    p.mood.set(SkyField::SunLux, 3.5f);
    catalog.add_preset(p);
    MoodPreset shadow;  // a data preset with the same id as a built-in wins
    shadow.id = "dawn";
    shadow.mood = default_mood();
    shadow.mood.set(SkyField::SunLux, 1.25f);
    catalog.add_preset(shadow);
    SkyModel m;
    std::vector<std::string> errors;
    ST_EXPECT(!build_sky_model(ch, &catalog, m, errors));
    ST_EXPECT_EQ(errors.size(), static_cast<std::size_t>(1));
    ST_EXPECT(contains(errors[0], "t: sky.keys[2]: unknown sky preset \"no_such_mood\""));
    ST_EXPECT_NEAR(sample_mood_field(m, 6.0f, SkyField::SunLux), 3.5f, 1e-5);
    ST_EXPECT_NEAR(sample_mood_field(m, 12.0f, SkyField::SunLux), 1.25f, 1e-5);
    ST_EXPECT_NEAR(sample_mood_field(m, 12.0f, SkyField::FogDensity), 0.07f, 1e-6);
    ST_EXPECT_NEAR(sample_mood_field(m, 20.0f, SkyField::SunLux), 10.0f, 1e-5);  // default mood
    ST_EXPECT_NEAR(m.moon_phase, 0.25f, 1e-6);
    ST_EXPECT_NEAR(m.gust_rate, 0.5f, 0);
    // Without a catalog the built-in "dawn" is used and "dawn_warm" is unknown.
    SkyModel m2;
    errors.clear();
    ST_EXPECT(!build_sky_model(ch, nullptr, m2, errors));
    ST_EXPECT_EQ(errors.size(), static_cast<std::size_t>(2));
    ST_EXPECT_NEAR(sample_mood_field(m2, 12.0f, SkyField::SunLux), builtin("dawn").get(SkyField::SunLux), 1e-5);
    // The Sky object reports the same through init.
    Sky sky;
    errors.clear();
    ST_EXPECT(!sky.init(ch, catalog, errors));
    ST_EXPECT_EQ(sky.key_count(), static_cast<std::size_t>(3));
    ST_EXPECT_NEAR(sky.mood_at(30.0f).get(SkyField::SunLux), 3.5f, 1e-5);  // t = 30 -> 06:00
}

ST_TEST(sky_pure_queries_match_the_stateful_sky) {
    const SkyModel model = day_model();
    Sky sky;
    sky.init(model);
    sky.set_seed(7);
    for (std::int32_t i = 0; i < 37; ++i) sky.update(1.0f / 30.0f);
    // The real sky stands at 20:00 ...
    SkyView before;
    sky.sample(20.0f, before);
    // ... while the game asks many times what 06:05 looks like (a pool lit at dawn).
    Mood pool;
    for (std::int32_t i = 0; i < 100; ++i) sample_mood(sky.model(), 6.0833f, pool);
    const Vec3 little_sun = body_direction(sky.model().sun, 6.0833f);
    ST_EXPECT(little_sun.y > 0.0f && little_sun.x < 0.0f);  // low morning sun on the left
    ST_EXPECT(pool.get(SkyField::SunLux) > 2.0f);           // dawn light, not night
    SkyView after;
    sky.sample(20.0f, after);
    ST_EXPECT(same_view(before, after));  // the query did not touch the sky
    // The stateful path is exactly the pure functions.
    for (std::int32_t i = 0; i < 200; ++i) {
        const float t = -3.0f + static_cast<float>(i) * 0.37f;  // includes t < 0 and t > 48
        Mood a;
        sky.mood_at(t, a);
        const Mood b = sample_mood(model, hour_of(t));
        bool same = true;
        for (std::size_t f = 0; f < sky_field_count; ++f) same = same && a.v[f] == b.v[f];
        ST_EXPECT(same);
        SkyView va;
        SkyView vb;
        sky.fill_view(t, a, va);
        fill_sky_view(model, t, b, sky.gust(), vb);
        ST_EXPECT(same_view(va, vb));
        sky.sample(t, va);
        sample_sky_view(model, t, sky.gust(), vb);
        ST_EXPECT(same_view(va, vb));
        ST_EXPECT(approx_eq(va.sun_dir, body_direction(model.sun, t), 0.0f));
    }
    // Purity: the same query twice gives bit-identical answers.
    SkyView x;
    SkyView y;
    sample_sky_view(model, 6.0833f, GustSample{0.3f, -0.2f}, x);
    sample_sky_view(model, 6.0833f, GustSample{0.3f, -0.2f}, y);
    ST_EXPECT(same_view(x, y));
}

ST_TEST(sky_view_lux_moon_sanitising) {
    const SkyModel model = day_model();
    SkyView v;
    sample_sky_view(model, 13.0f, GustSample{}, v);
    ST_EXPECT_NEAR(v.sun_lux, 10.0f, 1e-4);  // noon preset at its key, sun high
    ST_EXPECT_NEAR(v.hour, 13.0f, 0);
    sample_sky_view(model, 37.0f, GustSample{}, v);  // t = 37 -> 13:00, t kept continuous
    ST_EXPECT_NEAR(v.t, 37.0f, 0);
    ST_EXPECT_NEAR(v.hour, 13.0f, 1e-5);
    ST_EXPECT_NEAR(v.sun_lux, 10.0f, 1e-4);
    sample_sky_view(model, 2.0f, GustSample{}, v);  // sun below the horizon
    ST_EXPECT_NEAR(v.sun_lux, 0.0f, 0);
    ST_EXPECT(v.sun_elevation_deg < 0.0f);
    ST_EXPECT(v.moon_lux > 0.0f && v.moon_elevation_deg > 0.0f);
    ST_EXPECT(v.star_visibility > 0.5f);
    // Moon lux follows the phase: full moon 1, new moon 0.35 of the mood value.
    SkyModel full = model;
    full.moon_phase = 0.5f;
    SkyModel nw = model;
    nw.moon_phase = 0.0f;
    SkyView vf;
    SkyView vn;
    sample_sky_view(full, 1.0f, GustSample{}, vf);
    sample_sky_view(nw, 1.0f, GustSample{}, vn);
    ST_EXPECT_NEAR(vn.moon_lux / vf.moon_lux, 0.35f, 1e-4);
    // Sanitising: NaN and out-of-range mood values never reach the view.
    Mood m = default_mood();
    m.set(SkyField::SunLux, std::nanf(""));
    m.set(SkyField::FogDensity, -1.0f);
    m.set(SkyField::Vignette, 5.0f);
    m.set(SkyField::ZenithColorG, std::nanf(""));
    fill_sky_view(model, 12.5f, m, GustSample{std::nanf(""), std::nanf("")}, v);
    ST_EXPECT_NEAR(v.sun_lux, 10.0f, 1e-4);
    ST_EXPECT_NEAR(v.fog_density, 0.0f, 0);
    ST_EXPECT_NEAR(v.vignette, 1.0f, 0);
    ST_EXPECT_NEAR(v.zenith_color.g, 0.45f, 0);
    std::vector<float> flat;
    flatten(v, flat);
    for (float f : flat) ST_EXPECT(is_finite(f));
    // Lux fades in over elevation -2..3 degrees (no pop at sunrise): halfway at +0.5 degrees.
    SkyModel const_lux;
    const_lux.sun = model.sun;
    std::vector<std::string> errors;
    ST_EXPECT(set_sky_keys(const_lux, {{12.0f, default_mood()}}, "flat", errors));  // 10 lux all day
    const float h_half = 5.5f + 14.0f * std::asin(0.5f / 62.0f) / pi_f;          // e = +0.5 degrees
    sample_sky_view(const_lux, h_half, GustSample{}, v);
    ST_EXPECT_NEAR(v.sun_elevation_deg, 0.5f, 1e-3);
    ST_EXPECT_NEAR(v.sun_lux, 5.0f, 0.01);
    sample_sky_view(const_lux, 5.2f, GustSample{}, v);  // e = -2.8 degrees
    ST_EXPECT(v.sun_elevation_deg < -2.0f);
    ST_EXPECT_NEAR(v.sun_lux, 0.0f, 0);
}

ST_TEST(sky_wind_and_gusts) {
    Mood m = default_mood();
    m.set(SkyField::WindBase, 2.0f);
    m.set(SkyField::WindGust, 0.5f);
    float g = 0.0f;
    expect_vec(wind_vector(m, GustSample{0.3f, 0.0f}, &g), 2.0f, 0.0f, 0.0f, 1e-6f);
    ST_EXPECT_NEAR(g, 0.15f, 1e-6);
    expect_vec(wind_vector(m, GustSample{1.0f, 1.0f}, &g), 2.0f * (1.0f + 1.5f * 0.5f * 0.7f), 0.0f, 0.4f, 1e-5f);
    m.set(SkyField::WindBase, -1.0f);  // blowing left: gusts make it stronger to the left
    ST_EXPECT(wind_vector(m, GustSample{1.0f, 0.0f}, nullptr).x < -1.0f);
    // The gust clock: deterministic, seeded, smooth, in range.
    SkyModel model = day_model();
    model.gust_rate = 0.25f;
    Sky a;
    Sky b;
    Sky c;
    a.init(model);
    b.init(model);
    c.init(model);
    c.set_seed(99);
    float lo = 1.0f;
    float hi = 0.0f;
    float max_step = 0.0f;
    float prev = a.gust_noise();
    bool differs = false;
    for (std::int32_t i = 0; i < 60 * 120; ++i) {  // two minutes at 60 fps
        a.update(1.0f / 60.0f);
        b.update(1.0f / 60.0f);
        c.update(1.0f / 60.0f);
        ST_EXPECT(a.gust_noise() == b.gust_noise());
        if (a.gust_noise() != c.gust_noise()) differs = true;
        lo = min_of(lo, a.gust_noise());
        hi = max_of(hi, a.gust_noise());
        max_step = max_of(max_step, abs_of(a.gust_noise() - prev));
        prev = a.gust_noise();
    }
    ST_EXPECT(differs);
    ST_EXPECT(lo >= 0.0f && hi <= 1.0f);
    ST_EXPECT(hi - lo > 0.3f);       // calm and full gusts both happen
    ST_EXPECT(max_step < 0.02f);     // smooth: no gust pops between frames
    // Same total time in different slices lands on the same cell and fraction.
    Sky d;
    d.init(model);
    for (std::int32_t i = 0; i < 120 * 4; ++i) d.update(1.0f / 120.0f);
    Sky e;
    e.init(model);
    for (std::int32_t i = 0; i < 60 * 4; ++i) e.update(1.0f / 60.0f);
    ST_EXPECT_NEAR(d.gust_noise(), e.gust_noise(), 1e-4);
    // Garbage dt is ignored.
    const float before = d.gust_noise();
    d.update(std::nanf(""));
    d.update(-1.0f);
    ST_EXPECT_NEAR(d.gust_noise(), before, 0);
    // The hour track: wind base follows the mood keys (morning windier than night here).
    ST_EXPECT(sample_mood_field(model, 7.25f, SkyField::WindBase) > sample_mood_field(model, 23.0f, SkyField::WindBase));
}

ST_TEST(sky_continuity_no_pops) {
    // Scan two whole days (t 0..48, so midnight is crossed twice and every key segment, the
    // wrapping one included) and bound the change of every SkyView field per step.
    const SkyModel model = day_model();
    const float step = 1.0f / 240.0f;  // 15 s of game time
    const std::vector<float> coarse = max_steps(model, 0.0f, 48.0f, step);
    const std::vector<float> fine = max_steps(model, 0.0f, 48.0f, step * 0.5f);
    ST_EXPECT_EQ(coarse.size(), fine.size());
    for (std::size_t k = 0; k < coarse.size() && k < fine.size(); ++k) {
        // A pop would not shrink with the step; a continuous field halves its max change.
        if (coarse[k] > 1e-4f) ST_EXPECT(fine[k] <= 0.62f * coarse[k] + 1e-6f);
    }
    // Absolute bounds on the mood fields from the keys: a monotone cubic's slope is at most
    // 3x the steepest secant of its two neighbouring segments.
    for (std::size_t f = 0; f < sky_field_count; ++f) {
        const std::size_t n = model.key_hours.size();
        float steepest = 0.0f;
        for (std::size_t j = 0; j < n; ++j) {
            const float h0 = model.key_hours[j];
            const float h1 = j + 1 < n ? model.key_hours[j + 1] : model.key_hours[0] + 24.0f;
            const SkyField field = static_cast<SkyField>(static_cast<std::uint8_t>(f));
            const float y0 = sample_mood_field(model, h0, field);
            const float y1 = sample_mood_field(model, h1, field);
            steepest = max_of(steepest, abs_of(y1 - y0) / (h1 - h0));
        }
        float worst = 0.0f;
        Mood prev = sample_mood(model, 0.0f);
        for (std::int32_t i = 1; i <= 24 * 240; ++i) {
            const Mood cur = sample_mood(model, static_cast<float>(i) * step);
            worst = max_of(worst, abs_of(cur.v[f] - prev.v[f]));
            prev = cur;
        }
        ST_EXPECT(worst <= 3.0f * steepest * step * 1.01f + 1e-5f);
    }
    // Directions: the sun moves at most a few degrees per game minute.
    ST_EXPECT(coarse[0] < 2e-3f && coarse[1] < 2e-3f && coarse[2] < 2e-3f);
}
