// test_bind.cpp - bindings (M1): hour curves that wrap midnight, the owner's local hour ("here",
// R6.3), output smoothing that never sweeps through the hours between (R6.6), the clock hand that
// jumps with a tick-blink (R6.6), expression inputs, modes.
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

#include "m1_fixtures.h"
#include "st_bind.h"
#include "st_test.h"

using namespace st;

namespace {

std::string q(std::string s) {
    for (char& ch : s) {
        if (ch == '\'') ch = '"';
    }
    return s;
}

struct BindEnv {
    Chapter c;
    float builtins[static_cast<std::size_t>(Builtin::Count)] = {};
    std::vector<float> vars;
    bool ok = false;
    explicit BindEnv(const std::string& props) {
        const LoadResult r = m1::load_text(m1::chapter_with(q("'vars': {'k': 0}, 'props': [" + props + "]")), c);
        ok = r.ok;
        if (!ok) ::st_test::fail(__FILE__, __LINE__, m1::joined(r.errors));
        vars.assign(c.vars.size(), 0.0f);
    }
    EvalContext ctx() const {
        EvalContext x;
        x.vars = vars.data();
        x.var_count = static_cast<std::int32_t>(vars.size());
        x.builtins = builtins;
        return x;
    }
    const Binding& b(std::size_t prop, std::size_t i = 0) const { return c.props[prop].binds[i]; }
    void hour(float h) { builtins[static_cast<std::size_t>(Builtin::Hour)] = h; }
    void here(float h) { builtins[static_cast<std::size_t>(Builtin::Here)] = h; }
};

}  // namespace

ST_TEST(bind_hour_curve_wraps_midnight) {
    // Keys increasing within one day; the curve wraps from the last key to the first + 24 h.
    BindEnv e("{'id': 'win', 'at': [0, 0, 0], 'binds': [{'param': 'emissive', 'keys': [[0.5, 1], [6, 0], [20, 0], [22, 1]], 'interp': 'linear'}]}");
    if (!e.ok) return;
    e.hour(23.0f);
    ST_EXPECT_NEAR(eval_binding(e.b(0), e.c, e.ctx()), 1.0f, 1e-5f);
    e.hour(0.25f);
    ST_EXPECT_NEAR(eval_binding(e.b(0), e.c, e.ctx()), 1.0f, 1e-5f);
    e.hour(21.0f);
    ST_EXPECT_NEAR(eval_binding(e.b(0), e.c, e.ctx()), 0.5f, 1e-5f);
    e.hour(24.0f + 21.0f);  // hours past 24 wrap
    ST_EXPECT_NEAR(eval_binding(e.b(0), e.c, e.ctx()), 0.5f, 1e-5f);
}

ST_TEST(bind_r6_6_clock_hands_turn_once_per_cycle) {
    // DATA_FORMATS appendix B 5: a minute hand, keys [[0,0],[1,-360]], cycle 1 (span == cycle).
    BindEnv e("{'id': 'm', 'at': [0, 0, 0], 'of_place': true, 'binds': [{'param': 'roll', 'by': 'here', 'keys': [[0, 0], [1, -360]], 'cycle': 1, 'interp': 'linear', 'smooth': 0, 'blink': 0.15}]},"
              "{'id': 'h', 'at': [0, 0, 0], 'of_place': true, 'binds': [{'param': 'roll', 'by': 'here', 'keys': [[0, 0], [12, -360]], 'cycle': 12, 'interp': 'linear', 'smooth': 0}]}");
    if (!e.ok) return;
    e.here(18.75f);  // 18:45
    ST_EXPECT_NEAR(eval_binding(e.b(0), e.c, e.ctx()), -270.0f, 1e-3f);
    ST_EXPECT_NEAR(eval_binding(e.b(1), e.c, e.ctx()), -6.75f * 30.0f, 1e-3f);
    e.here(5.25f);
    ST_EXPECT_NEAR(eval_binding(e.b(0), e.c, e.ctx()), -90.0f, 1e-3f);
    ST_EXPECT_NEAR(eval_binding(e.b(1), e.c, e.ctx()), -5.25f * 30.0f, 1e-3f);
}

ST_TEST(bind_r6_6_here_smoothing_never_sweeps_the_hours_between) {
    // A pool arrives: the local hour jumps from 5.2 (predawn: closed, 0.2) to 12 (day: open, 1.0).
    // The curve is evaluated at the new hour only; the OUTPUT eases monotonically from 0.2 to 1.0
    // and never visits a value the curve takes only at hours between (here: none above 1).
    BindEnv e("{'id': 'f', 'at': [0, 0, 0], 'of_place': true, 'binds': [{'param': 'scale_y', 'by': 'here', 'keys': [[5.5, 0.2], [5.75, 1.0], [11.5, 1.0], [11.75, 0.2]], 'interp': 'linear'}]}");
    if (!e.ok) return;
    std::vector<BindState> st(1);
    float params[static_cast<std::size_t>(PropParam::Count)] = {};
    const std::int32_t sy = static_cast<std::int32_t>(PropParam::ScaleY);
    e.here(5.2f);
    apply_bindings(e.c.props[0].binds, st, e.c, e.ctx(), 0.0f, params, static_cast<std::int32_t>(PropParam::Count));
    ST_EXPECT_NEAR(params[sy], 0.2f, 1e-5f);
    e.here(9.0f);
    float prev = params[sy];
    bool monotone = true;
    for (int i = 0; i < 120; ++i) {
        apply_bindings(e.c.props[0].binds, st, e.c, e.ctx(), 1.0f / 60.0f, params, static_cast<std::int32_t>(PropParam::Count));
        if (params[sy] < prev - 1e-6f || params[sy] > 1.0f + 1e-5f) monotone = false;
        prev = params[sy];
    }
    ST_EXPECT(monotone);
    ST_EXPECT_NEAR(params[sy], 1.0f, 0.02f);  // default here_smooth_s 0.6 s: settled within 2 s
    // dt = 0 snaps (load, teleport).
    e.here(5.2f);
    apply_bindings(e.c.props[0].binds, st, e.c, e.ctx(), 0.0f, params, static_cast<std::int32_t>(PropParam::Count));
    ST_EXPECT_NEAR(params[sy], 0.2f, 1e-5f);
}

ST_TEST(bind_r6_6_clock_blinks_on_a_jump_not_on_turning) {
    BindEnv e("{'id': 'm', 'at': [0, 0, 0], 'of_place': true, 'binds': [{'param': 'roll', 'by': 'here', 'keys': [[0, 0], [1, -360]], 'cycle': 1, 'interp': 'linear', 'smooth': 0, 'blink': 0.15}]}");
    if (!e.ok) return;
    std::vector<BindState> st(1);
    float params[static_cast<std::size_t>(PropParam::Count)] = {};
    bool hidden = false;
    const float dt = 1.0f / 60.0f;
    e.here(5.0f);
    apply_bindings(e.c.props[0].binds, st, e.c, e.ctx(), dt, params, static_cast<std::int32_t>(PropParam::Count), &hidden);
    // The sky turning at 2 h/s (the fastest astrolabe) moves the hand without a blink.
    bool any = false;
    for (int i = 0; i < 60; ++i) {
        e.here(5.0f + 2.0f * dt * static_cast<float>(i + 1));
        apply_bindings(e.c.props[0].binds, st, e.c, e.ctx(), dt, params, static_cast<std::int32_t>(PropParam::Count), &hidden);
        any = any || hidden;
    }
    ST_EXPECT(!any);
    // Grandpa's lantern arrives: the hour jumps to 18.783 -> hidden for 0.15 s, then at the new value.
    e.here(18.783f);
    apply_bindings(e.c.props[0].binds, st, e.c, e.ctx(), dt, params, static_cast<std::int32_t>(PropParam::Count), &hidden);
    ST_EXPECT(hidden);
    ST_EXPECT_NEAR(params[static_cast<std::int32_t>(PropParam::Roll)], -0.783f * 360.0f, 0.01f);
    int frames = 1;
    while (hidden && frames < 100) {
        apply_bindings(e.c.props[0].binds, st, e.c, e.ctx(), dt, params, static_cast<std::int32_t>(PropParam::Count), &hidden);
        ++frames;
    }
    ST_EXPECT(frames >= 9 && frames <= 11);  // 0.15 s at 60 fps
}

ST_TEST(bind_expressions_modes_and_clamping) {
    BindEnv e("{'id': 'p', 'at': [0, 0, 0], 'emissive': 2, 'binds': ["
              "  {'param': 'y', 'by': 'k', 'keys': [[0, 3.2], [1, 4.4]], 'interp': 'linear'},"
              "  {'param': 'emissive', 'by': 'k + 1', 'mode': 'mul'},"
              "  {'param': 'x', 'by': '2', 'mode': 'add'}]}");
    if (!e.ok) return;
    std::vector<BindState> st;
    float params[static_cast<std::size_t>(PropParam::Count)] = {};
    params[static_cast<std::size_t>(PropParam::Emissive)] = 2.0f;
    params[static_cast<std::size_t>(PropParam::X)] = 10.0f;
    e.vars[static_cast<std::size_t>(find_var(e.c, "k"))] = 5.0f;  // beyond the keys: clamps
    apply_bindings(e.c.props[0].binds, st, e.c, e.ctx(), 0.0f, params, static_cast<std::int32_t>(PropParam::Count));
    ST_EXPECT(st.size() == 3u);
    ST_EXPECT_NEAR(params[static_cast<std::size_t>(PropParam::Y)], 4.4f, 1e-5f);
    ST_EXPECT_NEAR(params[static_cast<std::size_t>(PropParam::Emissive)], 12.0f, 1e-5f);
    ST_EXPECT_NEAR(params[static_cast<std::size_t>(PropParam::X)], 12.0f, 1e-5f);
    // A NaN input never reaches a parameter.
    e.vars[static_cast<std::size_t>(find_var(e.c, "k"))] = std::nanf("");
    apply_bindings(e.c.props[0].binds, st, e.c, e.ctx(), 0.0f, params, static_cast<std::int32_t>(PropParam::Count));
    ST_EXPECT(std::isfinite(params[static_cast<std::size_t>(PropParam::Y)]));
    // Out-of-range params are ignored, not written.
    float small[2] = {7.0f, 7.0f};
    apply_bindings(e.c.props[0].binds, st, e.c, e.ctx(), 0.0f, small, 2);
    ST_EXPECT_NEAR(small[0], 9.0f, 1e-5f);  // x: 7 + 2
    ST_EXPECT_NEAR(small[1], 3.2f, 1e-5f);  // y: NaN input reads as 0
    reset_bind_states(st);
    ST_EXPECT(!st[0].primed);
}
