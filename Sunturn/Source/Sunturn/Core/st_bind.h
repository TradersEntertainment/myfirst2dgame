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
};

// Evaluates one binding's raw value: curve(eval(by)) or eval(by); by = hour when absent.
float eval_binding(const Binding& b, const Chapter& chapter, const EvalContext& ctx);

// Applies all bindings of an object to its parameter array (params[param] for each binding,
// combined by mode: set / multiply / add, in list order). state must have binds.size()
// entries (resize once at load). dt drives smoothing; dt = 0 snaps (first frame, teleport).
void apply_bindings(const std::vector<Binding>& binds, std::vector<BindState>& state, const Chapter& chapter,
                    const EvalContext& ctx, float dt, float* params, std::int32_t param_count);

}  // namespace st
