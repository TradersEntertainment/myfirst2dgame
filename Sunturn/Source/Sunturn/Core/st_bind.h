// st_bind.h - evaluation of declarative bindings ("hour tracks" and expression bindings).
// Owner: M1. Used by props, lights, actors, emitters, ambience, emitters and sky (M2/M3).
#pragma once

#include <cstdint>
#include <vector>

#include "st_chapter.h"
#include "st_expr.h"

namespace st {

// Per-binding runtime state (smoothing).
struct BindState {
    float value = 0.0f;
    float velocity = 0.0f;
    bool primed = false;
    float last_input = 0.0f;   // here bindings: the local hour last frame (blink detection)
    bool input_primed = false;
    float blink_left = 0.0f;   // seconds the owner stays hidden (R6.6 clock tick-blink)
};

// Snaps all smoothing and forgets the blink memory (load, checkpoint restore: K2).
void reset_bind_states(std::vector<BindState>& state);

// Evaluates one binding's raw value: curve(input) or the input itself. The input is the sky
// hour (builtins[Hour]), the owner's local hour (builtins[Here]: the caller sets it per owner,
// DATA_FORMATS 1.3) or the "by" expression. Hour and here inputs (and any binding with a cycle)
// are wrapped into the curve's cycle; other inputs clamp at the ends of the keys.
float eval_binding(const Binding& b, const Chapter& chapter, const EvalContext& ctx);

// Applies all bindings of an object to its parameter array (params[param] for each binding,
// combined by mode: set / multiply / add, in list order). state must have binds.size()
// entries (resize once at load). dt drives smoothing; dt = 0 snaps (first frame, teleport).
void apply_bindings(const std::vector<Binding>& binds, std::vector<BindState>& state, const Chapter& chapter,
                    const EvalContext& ctx, float dt, float* params, std::int32_t param_count);
// Same, and reports in *hidden whether a here binding with "blink" hides its owner right now
// (the local hour jumped: a pool arrived or left; R6.6). The owner's own visibility is the
// caller's: hide it while *hidden is true. A jump is a change of the local hour of more than
// max(1 minute, 3 h/s x dt) in one call, so turning the sky never blinks a clock.
void apply_bindings(const std::vector<Binding>& binds, std::vector<BindState>& state, const Chapter& chapter,
                    const EvalContext& ctx, float dt, float* params, std::int32_t param_count, bool* hidden);

}  // namespace st
