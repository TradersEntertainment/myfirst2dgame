// st_bind.cpp - declarative bindings: a numeric parameter as a curve over the sky hour, over the
// owner's local hour ("here", MECHANIC R6.3) or over an expression, with output smoothing and
// the clock tick-blink (R6.6). Owner: M1. Format: docs/DATA_FORMATS.md 1.3.
#include "st_bind.h"

#include <cstddef>
#include <cstdint>
#include <vector>

#include "st_curve.h"
#include "st_hourlight.h"
#include "st_math.h"

namespace st {

namespace {

float input_of(const Binding& b, const Chapter& chapter, const EvalContext& ctx) {
    switch (b.input) {
        case BindInput::Hour:
            return ctx.builtins != nullptr ? ctx.builtins[static_cast<std::size_t>(Builtin::Hour)] : 0.0f;
        case BindInput::Here:
            return ctx.builtins != nullptr ? ctx.builtins[static_cast<std::size_t>(Builtin::Here)] : 0.0f;
        case BindInput::Expr:
            return eval_chapter_expr(chapter, b.by, ctx, 0.0f);
    }
    return 0.0f;
}

}  // namespace

float eval_binding(const Binding& b, const Chapter& chapter, const EvalContext& ctx) {
    float x = input_of(b, chapter, ctx);
    if (!is_finite(x)) x = 0.0f;
    if (b.curve.empty()) return x;
    if (b.cycle > 0.0f) {
        // Wrap into [first key, first key + cycle): an hour curve repeats every cycle hours; a
        // clock hand whose keys span exactly one cycle turns once per cycle.
        const float x0 = b.curve.keys().front().x;
        x = x0 + wrap(x - x0, b.cycle);
    }
    const float v = b.curve.eval(x);
    return is_finite(v) ? v : 0.0f;
}

void reset_bind_states(std::vector<BindState>& state) {
    for (BindState& s : state) s = BindState{};
}

void apply_bindings(const std::vector<Binding>& binds, std::vector<BindState>& state, const Chapter& chapter,
                    const EvalContext& ctx, float dt, float* params, std::int32_t param_count) {
    apply_bindings(binds, state, chapter, ctx, dt, params, param_count, nullptr);
}

void apply_bindings(const std::vector<Binding>& binds, std::vector<BindState>& state, const Chapter& chapter,
                    const EvalContext& ctx, float dt, float* params, std::int32_t param_count, bool* hidden) {
    if (hidden != nullptr) *hidden = false;
    if (state.size() != binds.size()) state.resize(binds.size());  // a caller bug; never per frame
    const float step = is_finite(dt) && dt > 0.0f ? dt : 0.0f;
    for (std::size_t i = 0; i < binds.size(); ++i) {
        const Binding& b = binds[i];
        BindState& s = state[i];
        const float raw = eval_binding(b, chapter, ctx);
        // R6.6 tick-blink: a clock hand hides for "blink" seconds when its local hour jumps.
        if (b.input == BindInput::Here && b.blink > 0.0f && ctx.builtins != nullptr) {
            const float h = ctx.builtins[static_cast<std::size_t>(Builtin::Here)];
            if (s.input_primed && step > 0.0f) {
                const float limit = max_of(1.0f / 60.0f, 3.0f * step);
                if (hour_distance(h, s.last_input) > limit) s.blink_left = b.blink;
            }
            s.last_input = h;
            s.input_primed = true;
            if (s.blink_left > 0.0f) {
                if (hidden != nullptr) *hidden = true;
                s.blink_left -= step;
            }
        }
        // Output smoothing (R6.6: the curve is evaluated at the new input; only the value eases).
        if (b.smooth > 0.0f && step > 0.0f && s.primed) {
            s.value = smooth_damp(s.value, raw, s.velocity, b.smooth, step);
            // settle exactly once the ease is imperceptible: no denormal tails (a rate of 1e-29
            // spawning nothing forever) and stable dumps
            if (abs_of(s.value - raw) <= 1.0e-6f * max_of(1.0f, abs_of(raw)) && abs_of(s.velocity) <= 1.0e-5f) {
                s.value = raw;
                s.velocity = 0.0f;
            }
        } else {
            s.value = raw;
            s.velocity = 0.0f;
        }
        if (!is_finite(s.value)) {
            s.value = raw;
            s.velocity = 0.0f;
        }
        s.primed = true;
        if (params == nullptr || b.param < 0 || b.param >= param_count) continue;
        float& p = params[b.param];
        switch (b.mode) {
            case BindMode::Set: p = s.value; break;
            case BindMode::Mul: p *= s.value; break;
            case BindMode::Add: p += s.value; break;
        }
    }
}

}  // namespace st
