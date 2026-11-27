// st_expr.h - the rules expression language: parse once at load (with full identifier
// validation), evaluate many times without allocation. Owner: M1.
// Grammar and function list: docs/DATA_FORMATS.md "Rules reference". Keep them in sync.
//
//   expr    := or
//   or      := and (("||" | "or") and)*
//   and     := cmp (("&&" | "and") cmp)*
//   cmp     := sum (("<" | "<=" | ">" | ">=" | "==" | "!=") sum)?     (non-associative)
//   sum     := prod (("+" | "-") prod)*
//   prod    := unary (("*" | "/" | "%") unary)*
//   unary   := ("-" | "!" | "not") unary | primary
//   primary := number | "true" | "false" | name | name "(" args? ")" | "(" expr ")"
//   name    := [a-z_][a-z0-9_]* ("." [a-z0-9_]+)*
//
// Values are float. Comparisons and logic yield 0 or 1; any non-zero value is true.
// Division or modulo by zero yields 0. "a % b" is mod(a, b) (result has the sign of b).
// No short-circuit (expressions have no side effects). Keywords: and or not true false.
// Identifiers are case-sensitive and lowercase; "pi" is a constant. Constant sub-expressions
// are folded at compile time (pure numeric operators and functions only).
#pragma once

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "st_types.h"

namespace st {

// Built-in read-only values.
enum class Builtin : std::uint8_t {
    Hour,      // hour of day [0,24)
    T,         // continuous chapter time (hours)
    SunElev,   // sun elevation, degrees (negative below the horizon)
    SunX,      // sun direction projected on the play plane (x/y), unit 2D, toward the sun
    SunY,
    MoonElev,
    Pi,
    Count
};

// Built-in functions. Entity arguments are bare identifiers resolved at load.
enum class Func : std::uint8_t {
    // numeric
    Between,    // between(x, a, b): wrap-aware when a > b (see hour_between); plain otherwise
    HourIn,     // hour_in(a, b) == between(hour, a, b) on the 24 h circle
    Clamp,      // clamp(x, lo, hi)
    Min,        // min(a, b)
    Max,        // max(a, b)
    Abs, Floor, Ceil, Round, Frac, Sign,
    Mod,        // mod(a, b): result has the sign of b (positive for b > 0)
    Sin, Cos,   // radians
    Lerp,       // lerp(a, b, k)
    Smooth,     // smooth(e0, e1, x): smoothstep
    Step,       // step(edge, x): x >= edge ? 1 : 0
    If,         // if(c, a, b)
    Wave,       // wave(x, period): 0.5 - 0.5 cos(2 pi x / period), 0 at x = 0, 1 at half period
    // world queries (answered by WorldQuery)
    Holding,    // holding(item) / holding(): Lale holds that item / anything
    At,         // at(place [, who]): who (default lale) is at a node / spot / interactable / slot / prop / actor / zone
    InZone,     // in_zone(zone [, who])
    Weight,     // weight(zone): summed weight of player, companion, items and actors inside
    On,         // on(segment [, who])
    Dist,       // dist(a [, b]): metres between entities (b defaults to lale)
    PosX,       // pos_x(entity)
    PosY,       // pos_y(entity)
    State,      // state(entity, name): 1 if entity is in the named state (see docs)
    Done,       // done(entity): trigger fired / interactable used / script finished / ride completed
    Times,      // count(entity): how many times (trigger fired, interactable used)
    Holds,      // holds(slot [, item]): slot contains item / anything
    HasLens,    // has_lens(name): global progress (lens ids from game.json)
    Locked,     // locked(): player input is locked (a cutscene / lock_input is active)
    Count
};

std::string_view func_name(Func f);
std::string_view builtin_name(Builtin b);

enum class OpCode : std::uint8_t {
    Const,    // push k
    LoadVar,  // push vars[a]
    LoadBuiltin,  // push builtins[a]
    Neg, Not,
    Add, Sub, Mul, Div, Mod,
    Lt, Le, Gt, Ge, Eq, Ne,
    And, Or,
    Call      // pops argc numeric args, pushes the result of func (entity args are in r0/r1/name)
};

struct Op {
    OpCode code = OpCode::Const;
    Func func = Func::Count;
    std::uint8_t argc = 0;      // numeric arguments popped by Call
    std::int32_t a = 0;         // var id / builtin id
    float k = 0.0f;             // constant
    EntityRef r0;               // first entity argument of a world query
    EntityRef r1;               // second entity argument (who / other)
    StrId name = no_str;        // symbolic argument (state name, lens id)
};

struct Program {
    std::vector<Op> ops;
    std::uint32_t max_stack = 0;
    std::string source;          // original text (diagnostics)
    std::vector<VarId> reads;    // variables read (sorted, unique): dependency order, time-only analysis
    bool reads_hour = false;     // hour / t / sun / moon builtins or hour_in
    bool reads_world = false;    // any world query function
};

// Resolves names during compilation. Implemented by the chapter loader (M1).
class SymbolResolver {
public:
    virtual ~SymbolResolver() = default;
    virtual VarId find_var(std::string_view name) const = 0;
    virtual EntityRef find_entity(std::string_view id) const = 0;
    virtual StrId intern(std::string_view s) = 0;
    // Whether a lens id exists in game.json (for has_lens).
    virtual bool is_lens(std::string_view id) const = 0;
    // Whether name is a state the entity can be in (for state(entity, name)): schedule state
    // names / scripted / hidden for actors, pose names for props, item and companion/player
    // mode names. The default accepts everything.
    virtual bool is_state_name(EntityRef entity, std::string_view name) const {
        (void)entity;
        (void)name;
        return true;
    }
};

// The entity refs the loader registers for "lale" and "lokum".
constexpr EntityRef lale_ref() { return EntityRef{EntityKind::Player, 0}; }
constexpr EntityRef lokum_ref() { return EntityRef{EntityKind::Companion, 0}; }

// Hard limits of the language (compile errors beyond them).
constexpr std::int32_t expr_max_depth = 32;
constexpr std::int32_t expr_max_stack = 32;
constexpr std::int32_t expr_max_length = 4096;  // source bytes

struct CompileError {
    std::string message;
    std::int32_t offset = 0;  // byte offset into the source where the problem starts
};

// Parses and resolves. Every identifier must resolve (variable, builtin, entity in the right
// argument position, or a known state name for state()). Max nesting 32, max stack 32.
bool compile_expr(std::string_view source, SymbolResolver& symbols, Program& out, CompileError& err);

// Answers world-query functions. Implemented by the world (M3); a null pointer makes every
// query return 0.
class WorldQuery {
public:
    virtual ~WorldQuery() = default;
    // nums holds the numeric arguments (if any) in call order.
    virtual float query(Func f, EntityRef a, EntityRef b, StrId name, const float* nums, std::uint8_t argc) const = 0;
};

struct EvalContext {
    const float* vars = nullptr;        // indexed by VarId
    std::int32_t var_count = 0;
    const float* builtins = nullptr;    // indexed by Builtin, size Builtin::Count
    const WorldQuery* world = nullptr;
};

// Never allocates. Returns 0 for an empty program. NaN/inf results are replaced by 0.
// Malformed programs (not produced by compile_expr) evaluate to 0 instead of crashing.
float eval_expr(const Program& p, const EvalContext& ctx);

// Pure numeric function value (no world queries); used by the evaluator and constant
// folding. args has the function's numeric arguments in call order.
float eval_pure_func(Func f, const float* args, std::int32_t argc, const float* builtins);
// True for functions answered by WorldQuery (holding, at, ... locked).
bool func_is_world_query(Func f);
// Parses a name of a builtin; false if unknown.
bool builtin_from_name(std::string_view name, Builtin& out);
bool func_from_name(std::string_view name, Func& out);
inline bool truthy(float v) { return v != 0.0f; }

}  // namespace st
