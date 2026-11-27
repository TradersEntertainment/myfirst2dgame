// st_expr.cpp - Owner: M1. STUB (ARCH): name tables are final (data contract); the compiler
// and evaluator are placeholders that fail safely until M1 implements them.
#include "st_expr.h"

#include <cstddef>
#include <string_view>

namespace st {

namespace {
constexpr std::string_view func_names[] = {
    "between", "hour_in", "clamp", "min", "max", "abs", "floor", "ceil", "round", "frac", "sign", "mod",
    "sin", "cos", "lerp", "smooth", "step", "if", "wave", "holding", "at", "in_zone", "weight", "on",
    "dist", "pos_x", "pos_y", "state", "done", "count", "holds", "has_lens"};
static_assert(sizeof(func_names) / sizeof(func_names[0]) == static_cast<std::size_t>(Func::Count),
              "function name table must match Func");
constexpr std::string_view builtin_names[] = {"hour", "t", "sun_elev", "sun_x", "sun_y", "moon_elev", "pi"};
static_assert(sizeof(builtin_names) / sizeof(builtin_names[0]) == static_cast<std::size_t>(Builtin::Count),
              "builtin name table must match Builtin");
}  // namespace

std::string_view func_name(Func f) {
    const std::size_t i = static_cast<std::size_t>(f);
    return i < static_cast<std::size_t>(Func::Count) ? func_names[i] : std::string_view("?");
}

std::string_view builtin_name(Builtin b) {
    const std::size_t i = static_cast<std::size_t>(b);
    return i < static_cast<std::size_t>(Builtin::Count) ? builtin_names[i] : std::string_view("?");
}

bool compile_expr(std::string_view source, SymbolResolver&, Program& out, CompileError& err) {
    out = Program{};
    out.source.assign(source.data(), source.size());
    err.message = "expression compiler not implemented yet (M1 stub)";
    err.offset = 0;
    return false;
}

float eval_expr(const Program&, const EvalContext&) { return 0.0f; }

}  // namespace st
