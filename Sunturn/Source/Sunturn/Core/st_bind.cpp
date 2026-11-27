// st_bind.cpp - Owner: M1. STUB (ARCH).
#include "st_bind.h"

#include <cstdint>
#include <vector>

namespace st {

float eval_binding(const Binding&, const Chapter&, const EvalContext&) { return 0.0f; }

void apply_bindings(const std::vector<Binding>&, std::vector<BindState>&, const Chapter&, const EvalContext&, float, float*,
                    std::int32_t) {}

}  // namespace st
