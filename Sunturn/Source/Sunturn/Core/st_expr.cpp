// st_expr.cpp - the rules expression language: tokenizer, recursive-descent parser emitting a
// postfix program (with constant folding), identifier resolution, and the allocation-free
// evaluator. Owner: M1. Grammar: st_expr.h and docs/DATA_FORMATS.md "Rules reference".
#include "st_expr.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "st_math.h"
#include "st_str.h"

namespace st {

namespace {

constexpr std::string_view func_names[] = {
    "between", "hour_in", "clamp", "min", "max", "abs", "floor", "ceil", "round", "frac", "sign", "mod",
    "sin", "cos", "lerp", "smooth", "step", "if", "wave", "holding", "at", "in_zone", "weight", "on",
    "dist", "pos_x", "pos_y", "state", "done", "count", "holds", "has_lens", "locked",
    "local_hour", "hour_at", "in_sky", "lit_by", "lit", "flame_hour", "kept", "band", "lens_hour"};
static_assert(sizeof(func_names) / sizeof(func_names[0]) == static_cast<std::size_t>(Func::Count),
              "function name table must match Func");
constexpr std::string_view builtin_names[] = {"hour", "t", "sun_elev", "sun_x", "sun_y", "moon_elev", "pi",
                                              "here", "kindle_hour"};
static_assert(sizeof(builtin_names) / sizeof(builtin_names[0]) == static_cast<std::size_t>(Builtin::Count),
              "builtin name table must match Builtin");

// ---------------------------------------------------------------- function signatures

// Argument kinds: numeric expression, entity id, symbolic name.
enum class ArgKind : std::uint8_t { Num, Ent, Sym };

constexpr std::uint32_t kind_bit(EntityKind k) { return 1u << static_cast<std::uint32_t>(k); }

constexpr std::uint32_t mask_positioned =
    kind_bit(EntityKind::Player) | kind_bit(EntityKind::Companion) | kind_bit(EntityKind::Node) |
    kind_bit(EntityKind::Portal) | kind_bit(EntityKind::Spot) | kind_bit(EntityKind::Prop) |
    kind_bit(EntityKind::Light) | kind_bit(EntityKind::Actor) | kind_bit(EntityKind::Item) |
    kind_bit(EntityKind::Slot) | kind_bit(EntityKind::Interactable) | kind_bit(EntityKind::Emitter) |
    kind_bit(EntityKind::Zone);
constexpr std::uint32_t mask_who =
    kind_bit(EntityKind::Player) | kind_bit(EntityKind::Companion) | kind_bit(EntityKind::Actor) | kind_bit(EntityKind::Item);
constexpr std::uint32_t mask_place =
    kind_bit(EntityKind::Node) | kind_bit(EntityKind::Spot) | kind_bit(EntityKind::Interactable) |
    kind_bit(EntityKind::Slot) | kind_bit(EntityKind::Prop) | kind_bit(EntityKind::Actor) | kind_bit(EntityKind::Zone) |
    kind_bit(EntityKind::Portal) | kind_bit(EntityKind::Item) | kind_bit(EntityKind::Player) |
    kind_bit(EntityKind::Companion);
constexpr std::uint32_t mask_stateful =
    kind_bit(EntityKind::Actor) | kind_bit(EntityKind::Prop) | kind_bit(EntityKind::Item) |
    kind_bit(EntityKind::Player) | kind_bit(EntityKind::Companion);
// Hour-light: objects that can be authored of_place, and flames (CORE_DELTA 1.3, 1.4).
constexpr std::uint32_t mask_of_place =
    kind_bit(EntityKind::Prop) | kind_bit(EntityKind::Light) | kind_bit(EntityKind::Actor) | kind_bit(EntityKind::Emitter);
constexpr std::uint32_t mask_flame =
    kind_bit(EntityKind::Prop) | kind_bit(EntityKind::Item) | kind_bit(EntityKind::Companion);
constexpr std::uint32_t mask_done =
    kind_bit(EntityKind::Trigger) | kind_bit(EntityKind::Interactable) | kind_bit(EntityKind::Script) |
    kind_bit(EntityKind::Ride);

struct FuncSig {
    std::uint8_t min_args;
    std::uint8_t max_args;
    ArgKind k0, k1, k2;
    std::uint32_t m0, m1;  // allowed entity kinds for entity arguments 0 / 1
};

constexpr ArgKind an = ArgKind::Num;
constexpr ArgKind ae = ArgKind::Ent;
constexpr ArgKind as = ArgKind::Sym;

constexpr FuncSig func_sigs[] = {
    {3, 3, an, an, an, 0, 0},                                                      // between
    {2, 2, an, an, an, 0, 0},                                                      // hour_in
    {3, 3, an, an, an, 0, 0},                                                      // clamp
    {2, 2, an, an, an, 0, 0},                                                      // min
    {2, 2, an, an, an, 0, 0},                                                      // max
    {1, 1, an, an, an, 0, 0},                                                      // abs
    {1, 1, an, an, an, 0, 0},                                                      // floor
    {1, 1, an, an, an, 0, 0},                                                      // ceil
    {1, 1, an, an, an, 0, 0},                                                      // round
    {1, 1, an, an, an, 0, 0},                                                      // frac
    {1, 1, an, an, an, 0, 0},                                                      // sign
    {2, 2, an, an, an, 0, 0},                                                      // mod
    {1, 1, an, an, an, 0, 0},                                                      // sin
    {1, 1, an, an, an, 0, 0},                                                      // cos
    {3, 3, an, an, an, 0, 0},                                                      // lerp
    {3, 3, an, an, an, 0, 0},                                                      // smooth
    {2, 2, an, an, an, 0, 0},                                                      // step
    {3, 3, an, an, an, 0, 0},                                                      // if
    {2, 2, an, an, an, 0, 0},                                                      // wave
    {0, 1, ae, an, an, kind_bit(EntityKind::Item), 0},                             // holding
    {1, 2, ae, ae, an, mask_place, mask_who},                                      // at
    {1, 2, ae, ae, an, kind_bit(EntityKind::Zone), mask_who},                      // in_zone
    {1, 1, ae, an, an, kind_bit(EntityKind::Zone), 0},                             // weight
    {1, 2, ae, ae, an, kind_bit(EntityKind::Segment), mask_who},                   // on
    {1, 2, ae, ae, an, mask_positioned, mask_positioned},                          // dist
    {1, 1, ae, an, an, mask_positioned, 0},                                        // pos_x
    {1, 1, ae, an, an, mask_positioned, 0},                                        // pos_y
    {2, 2, ae, as, an, mask_stateful, 0},                                          // state
    {1, 1, ae, an, an, mask_done, 0},                                              // done
    {1, 1, ae, an, an, mask_done, 0},                                              // count
    {1, 2, ae, ae, an, kind_bit(EntityKind::Slot), kind_bit(EntityKind::Item)},    // holds
    {1, 1, as, an, an, 0, 0},                                                      // has_lens
    {0, 0, an, an, an, 0, 0},                                                      // locked
    {1, 1, ae, an, an, mask_of_place, 0},                                          // local_hour
    {3, 3, ae, an, an, mask_of_place, 0},                                          // hour_at
    {1, 1, ae, an, an, mask_of_place, 0},                                          // in_sky
    {2, 2, ae, ae, an, mask_of_place, mask_flame | kind_bit(EntityKind::Puzzle)},  // lit_by
    {1, 1, ae, an, an, mask_flame, 0},                                             // lit
    {1, 1, ae, an, an, mask_flame, 0},                                             // flame_hour
    {1, 1, ae, an, an, mask_flame, 0},                                             // kept
    {1, 1, an, an, an, 0, 0},                                                      // band
    {1, 1, as, an, an, 0, 0},                                                      // lens_hour
};
static_assert(sizeof(func_sigs) / sizeof(func_sigs[0]) == static_cast<std::size_t>(Func::Count),
              "signature table must match Func");

constexpr std::string_view entity_kind_names[] = {
    "nothing", "lale", "lokum", "node", "segment", "portal", "ride", "zone", "spot", "prop", "light", "actor",
    "item", "slot", "interactable", "trigger", "script", "puzzle", "emitter", "shot", "variable", "notebook page"};
static_assert(sizeof(entity_kind_names) / sizeof(entity_kind_names[0]) == static_cast<std::size_t>(EntityKind::Count),
              "entity kind names must match EntityKind");

std::string_view kind_name(EntityKind k) {
    const std::size_t i = static_cast<std::size_t>(k);
    return i < static_cast<std::size_t>(EntityKind::Count) ? entity_kind_names[i] : std::string_view("?");
}

std::string mask_names(std::uint32_t mask) {
    std::string s;
    for (std::uint32_t i = 1; i < static_cast<std::uint32_t>(EntityKind::Count); ++i) {
        if ((mask & (1u << i)) == 0) continue;
        if (!s.empty()) s.append(", ");
        s.append(kind_name(static_cast<EntityKind>(i)));
    }
    return s;
}

// ---------------------------------------------------------------- tokenizer

enum class Tok : std::uint8_t {
    End, Number, Name, LParen, RParen, Comma,
    OrOp, AndOp, NotOp, Lt, Le, Gt, Ge, Eq, Ne, Plus, Minus, Star, Slash, Percent,
    Bad
};

struct Token {
    Tok kind = Tok::End;
    std::int32_t pos = 0;     // byte offset
    std::int32_t len = 0;
    float number = 0.0f;
};

bool name_start(char c) { return ascii_is_lower(c) || c == '_'; }
bool name_char(char c) { return ascii_is_lower(c) || ascii_is_digit(c) || c == '_'; }

class Lexer {
public:
    explicit Lexer(std::string_view src) : src_(src) {}

    // Reads the next token; on a lexical error returns Tok::Bad and sets message.
    Token next(std::string& message) {
        skip_space();
        Token t;
        t.pos = static_cast<std::int32_t>(pos_);
        if (pos_ >= src_.size()) {
            t.kind = Tok::End;
            return t;
        }
        const char c = src_[pos_];
        const char c1 = pos_ + 1 < src_.size() ? src_[pos_ + 1] : '\0';
        if (ascii_is_digit(c) || (c == '.' && ascii_is_digit(c1))) return number(t, message);
        if (name_start(c)) return name(t, message);
        std::size_t n = 1;
        switch (c) {
            case '(': t.kind = Tok::LParen; break;
            case ')': t.kind = Tok::RParen; break;
            case ',': t.kind = Tok::Comma; break;
            case '+': t.kind = Tok::Plus; break;
            case '-': t.kind = Tok::Minus; break;
            case '*': t.kind = Tok::Star; break;
            case '/': t.kind = Tok::Slash; break;
            case '%': t.kind = Tok::Percent; break;
            case '<':
                if (c1 == '=') { t.kind = Tok::Le; n = 2; } else { t.kind = Tok::Lt; }
                break;
            case '>':
                if (c1 == '=') { t.kind = Tok::Ge; n = 2; } else { t.kind = Tok::Gt; }
                break;
            case '=':
                if (c1 == '=') {
                    t.kind = Tok::Eq;
                    n = 2;
                } else {
                    t.kind = Tok::Bad;
                    message = "single '=' is not an operator; use '==' to compare";
                }
                break;
            case '!':
                if (c1 == '=') { t.kind = Tok::Ne; n = 2; } else { t.kind = Tok::NotOp; }
                break;
            case '&':
                if (c1 == '&') {
                    t.kind = Tok::AndOp;
                    n = 2;
                } else {
                    t.kind = Tok::Bad;
                    message = "single '&' is not an operator; use '&&' or 'and'";
                }
                break;
            case '|':
                if (c1 == '|') {
                    t.kind = Tok::OrOp;
                    n = 2;
                } else {
                    t.kind = Tok::Bad;
                    message = "single '|' is not an operator; use '||' or 'or'";
                }
                break;
            default:
                t.kind = Tok::Bad;
                if (ascii_is_upper(c)) {
                    message = "names are lowercase (ids are [a-z0-9_])";
                } else if (static_cast<unsigned char>(c) >= 0x80) {
                    message = "non-ASCII character in expression";
                } else {
                    message = std::string("unexpected character '") + c + "'";
                }
                break;
        }
        t.len = static_cast<std::int32_t>(n);
        pos_ += n;
        return t;
    }

    std::string_view text(const Token& t) const {
        return src_.substr(static_cast<std::size_t>(t.pos), static_cast<std::size_t>(t.len));
    }

private:
    void skip_space() {
        while (pos_ < src_.size() && ascii_is_space(src_[pos_])) ++pos_;
    }

    Token number(Token t, std::string& message) {
        const std::size_t start = pos_;
        while (pos_ < src_.size() && ascii_is_digit(src_[pos_])) ++pos_;
        if (pos_ < src_.size() && src_[pos_] == '.') {
            ++pos_;
            while (pos_ < src_.size() && ascii_is_digit(src_[pos_])) ++pos_;
        }
        if (pos_ < src_.size() && (src_[pos_] == 'e' || src_[pos_] == 'E')) {
            std::size_t p = pos_ + 1;
            if (p < src_.size() && (src_[p] == '+' || src_[p] == '-')) ++p;
            if (p < src_.size() && ascii_is_digit(src_[p])) {
                while (p < src_.size() && ascii_is_digit(src_[p])) ++p;
                pos_ = p;
            } else {
                t.kind = Tok::Bad;
                message = "malformed number exponent";
                t.len = static_cast<std::int32_t>(p - start);
                pos_ = p;
                return t;
            }
        }
        t.len = static_cast<std::int32_t>(pos_ - start);
        if (pos_ < src_.size() && (name_char(src_[pos_]) || ascii_is_upper(src_[pos_]) || src_[pos_] == '.')) {
            t.kind = Tok::Bad;
            message = "malformed number";
            return t;
        }
        float v = 0.0f;
        if (!parse_float(src_.substr(start, pos_ - start), v, true) || !is_finite(v)) {
            t.kind = Tok::Bad;
            message = "number out of range";
            return t;
        }
        t.kind = Tok::Number;
        t.number = v;
        return t;
    }

    Token name(Token t, std::string& message) {
        const std::size_t start = pos_;
        while (pos_ < src_.size() && name_char(src_[pos_])) ++pos_;
        // dotted parts: "." [a-z0-9_]+
        while (pos_ + 1 < src_.size() && src_[pos_] == '.' && name_char(src_[pos_ + 1])) {
            ++pos_;
            while (pos_ < src_.size() && name_char(src_[pos_])) ++pos_;
        }
        t.len = static_cast<std::int32_t>(pos_ - start);
        if (pos_ < src_.size() && (ascii_is_upper(src_[pos_]) || src_[pos_] == '.')) {
            t.kind = Tok::Bad;
            message = src_[pos_] == '.' ? "malformed dotted name" : "names are lowercase (ids are [a-z0-9_])";
            return t;
        }
        t.kind = Tok::Name;
        return t;
    }

    std::string_view src_;
    std::size_t pos_ = 0;
};

// ---------------------------------------------------------------- shared arithmetic

float mod_float(float a, float b) {
    if (b == 0.0f) return 0.0f;
    const float r = std::fmod(a, b);
    if (r != 0.0f && ((r < 0.0f) != (b < 0.0f))) return r + b;
    return r;
}

// between(x, a, b): DATA_FORMATS R.1. Plain inclusive test when a <= b; wraps (x >= a || x <= b)
// when a > b. A window written past midnight in continuous hours (a < 0 or b > 24, span <= 24)
// is also tested on the 24 h circle when x is an hour value in [0, 24), so
// between(hour, 22.5, 1.5) == between(hour, 22.5, 25.5).
float between_value(float x, float a, float b) {
    if (a > b) return (x >= a || x <= b) ? 1.0f : 0.0f;
    if (x >= a && x <= b) return 1.0f;
    if ((a < 0.0f || b > 24.0f) && b - a <= 24.0f && x >= 0.0f && x < 24.0f) return hour_between(x, a, b) ? 1.0f : 0.0f;
    return 0.0f;
}

float apply_binary(OpCode code, float a, float b) {
    switch (code) {
        case OpCode::Add: return a + b;
        case OpCode::Sub: return a - b;
        case OpCode::Mul: return a * b;
        case OpCode::Div: return b == 0.0f ? 0.0f : a / b;
        case OpCode::Mod: return mod_float(a, b);
        case OpCode::Lt: return a < b ? 1.0f : 0.0f;
        case OpCode::Le: return a <= b ? 1.0f : 0.0f;
        case OpCode::Gt: return a > b ? 1.0f : 0.0f;
        case OpCode::Ge: return a >= b ? 1.0f : 0.0f;
        case OpCode::Eq: return a == b ? 1.0f : 0.0f;
        case OpCode::Ne: return a != b ? 1.0f : 0.0f;
        case OpCode::And: return (a != 0.0f && b != 0.0f) ? 1.0f : 0.0f;
        case OpCode::Or: return (a != 0.0f || b != 0.0f) ? 1.0f : 0.0f;
        default: return 0.0f;
    }
}

float sanitize(float v) { return is_finite(v) ? v : 0.0f; }

bool is_binary(OpCode c) {
    switch (c) {
        case OpCode::Add: case OpCode::Sub: case OpCode::Mul: case OpCode::Div: case OpCode::Mod:
        case OpCode::Lt: case OpCode::Le: case OpCode::Gt: case OpCode::Ge: case OpCode::Eq: case OpCode::Ne:
        case OpCode::And: case OpCode::Or:
            return true;
        default:
            return false;
    }
}

// ---------------------------------------------------------------- parser

class Compiler {
public:
    Compiler(std::string_view src, SymbolResolver& symbols, Program& out, CompileError& err)
        : lex_(src), src_(src), sym_(symbols), out_(out), err_(err) {}

    bool run() {
        if (src_.size() > static_cast<std::size_t>(expr_max_length)) return fail(0, "expression too long");
        advance();
        if (failed_) return false;
        if (cur_.kind == Tok::End) return fail(0, "empty expression");
        parse_or(0);
        if (failed_) return false;
        if (cur_.kind != Tok::End) return fail(cur_.pos, unexpected_message("an operator or the end of the expression"));
        std::sort(out_.reads.begin(), out_.reads.end());
        out_.reads.erase(std::unique(out_.reads.begin(), out_.reads.end()), out_.reads.end());
        return true;
    }

private:
    bool fail(std::int32_t pos, std::string_view message) {
        if (!failed_) {
            failed_ = true;
            err_.offset = pos;
            err_.message.assign(message.data(), message.size());
        }
        return false;
    }

    std::string unexpected_message(std::string_view expected) const {
        std::string m = "expected ";
        m.append(expected);
        if (cur_.kind == Tok::End) {
            m.append(", found the end of the expression");
        } else {
            m.append(", found '");
            m.append(lex_.text(cur_));
            m.append("'");
        }
        return m;
    }

    void advance() {
        std::string message;
        cur_ = lex_.next(message);
        if (cur_.kind == Tok::Bad) fail(cur_.pos, message);
    }

    bool is_keyword(std::string_view kw) const { return cur_.kind == Tok::Name && lex_.text(cur_) == kw; }

    // ---- emission with stack tracking and constant folding ----
    void push_depth(std::int32_t delta) {
        depth_ += delta;
        if (depth_ > static_cast<std::int32_t>(out_.max_stack)) out_.max_stack = static_cast<std::uint32_t>(depth_);
        if (depth_ > expr_max_stack) fail(cur_.pos, "expression too complex (evaluation stack limit)");
    }

    void emit_const(float k) {
        Op op;
        op.code = OpCode::Const;
        op.k = k;
        out_.ops.push_back(op);
        push_depth(1);
    }

    bool tail_consts(std::size_t n) const {
        if (out_.ops.size() < n) return false;
        for (std::size_t i = out_.ops.size() - n; i < out_.ops.size(); ++i) {
            if (out_.ops[i].code != OpCode::Const) return false;
        }
        return true;
    }

    void emit_unary(OpCode code) {
        if (tail_consts(1)) {
            Op& last = out_.ops.back();
            last.k = sanitize(code == OpCode::Neg ? -last.k : (last.k == 0.0f ? 1.0f : 0.0f));
            return;
        }
        Op op;
        op.code = code;
        out_.ops.push_back(op);
    }

    void emit_binary(OpCode code) {
        if (tail_consts(2)) {
            const float b = out_.ops.back().k;
            out_.ops.pop_back();
            Op& a = out_.ops.back();
            a.k = sanitize(apply_binary(code, a.k, b));
            push_depth(-1);
            return;
        }
        Op op;
        op.code = code;
        out_.ops.push_back(op);
        push_depth(-1);
    }

    void emit_call(Func f, std::int32_t argc, EntityRef r0, EntityRef r1, StrId name) {
        const std::size_t n = static_cast<std::size_t>(argc);
        if (!func_is_world_query(f) && f != Func::HourIn && f != Func::Locked && tail_consts(n)) {
            float args[3] = {0.0f, 0.0f, 0.0f};
            for (std::size_t i = 0; i < n; ++i) args[i] = out_.ops[out_.ops.size() - n + i].k;
            const float v = sanitize(eval_pure_func(f, args, argc, nullptr));
            out_.ops.resize(out_.ops.size() - n);
            push_depth(-argc);
            emit_const(v);
            return;
        }
        Op op;
        op.code = OpCode::Call;
        op.func = f;
        op.argc = static_cast<std::uint8_t>(argc);
        op.r0 = r0;
        op.r1 = r1;
        op.name = name;
        out_.ops.push_back(op);
        push_depth(1 - argc);
    }

    // ---- grammar ----
    // level counts nesting (parentheses, call arguments, unary operators), not grammar rules.
    bool enter(std::int32_t level) {
        if (level > expr_max_depth) return fail(cur_.pos, "expression nested too deeply");
        return true;
    }

    void parse_or(std::int32_t level) {
        if (!enter(level)) return;
        parse_and(level);
        while (!failed_ && (cur_.kind == Tok::OrOp || is_keyword("or"))) {
            advance();
            parse_and(level);
            if (failed_) return;
            emit_binary(OpCode::Or);
        }
    }

    void parse_and(std::int32_t level) {
        if (!enter(level)) return;
        parse_cmp(level);
        while (!failed_ && (cur_.kind == Tok::AndOp || is_keyword("and"))) {
            advance();
            parse_cmp(level);
            if (failed_) return;
            emit_binary(OpCode::And);
        }
    }

    static bool cmp_op(Tok t, OpCode& out) {
        switch (t) {
            case Tok::Lt: out = OpCode::Lt; return true;
            case Tok::Le: out = OpCode::Le; return true;
            case Tok::Gt: out = OpCode::Gt; return true;
            case Tok::Ge: out = OpCode::Ge; return true;
            case Tok::Eq: out = OpCode::Eq; return true;
            case Tok::Ne: out = OpCode::Ne; return true;
            default: return false;
        }
    }

    void parse_cmp(std::int32_t level) {
        if (!enter(level)) return;
        parse_sum(level);
        OpCode code = OpCode::Lt;
        if (failed_ || !cmp_op(cur_.kind, code)) return;
        advance();
        parse_sum(level);
        if (failed_) return;
        emit_binary(code);
        OpCode again = OpCode::Lt;
        if (cmp_op(cur_.kind, again)) fail(cur_.pos, "comparisons cannot be chained; combine them with &&");
    }

    void parse_sum(std::int32_t level) {
        if (!enter(level)) return;
        parse_prod(level);
        while (!failed_ && (cur_.kind == Tok::Plus || cur_.kind == Tok::Minus)) {
            const OpCode code = cur_.kind == Tok::Plus ? OpCode::Add : OpCode::Sub;
            advance();
            parse_prod(level);
            if (failed_) return;
            emit_binary(code);
        }
    }

    void parse_prod(std::int32_t level) {
        if (!enter(level)) return;
        parse_unary(level);
        while (!failed_ && (cur_.kind == Tok::Star || cur_.kind == Tok::Slash || cur_.kind == Tok::Percent)) {
            const OpCode code = cur_.kind == Tok::Star ? OpCode::Mul : (cur_.kind == Tok::Slash ? OpCode::Div : OpCode::Mod);
            advance();
            parse_unary(level);
            if (failed_) return;
            emit_binary(code);
        }
    }

    void parse_unary(std::int32_t level) {
        if (!enter(level)) return;
        if (cur_.kind == Tok::Minus || cur_.kind == Tok::NotOp || is_keyword("not")) {
            const OpCode code = cur_.kind == Tok::Minus ? OpCode::Neg : OpCode::Not;
            advance();
            if (failed_) return;
            parse_unary(level + 1);
            if (failed_) return;
            emit_unary(code);
            return;
        }
        parse_primary(level);
    }

    void parse_primary(std::int32_t level) {
        if (!enter(level)) return;
        switch (cur_.kind) {
            case Tok::Number: {
                const float v = cur_.number;
                advance();
                emit_const(v);
                return;
            }
            case Tok::LParen: {
                advance();
                if (failed_) return;
                parse_or(level + 1);
                if (failed_) return;
                if (cur_.kind != Tok::RParen) {
                    fail(cur_.pos, unexpected_message("')'"));
                    return;
                }
                advance();
                return;
            }
            case Tok::Name:
                parse_name(level);
                return;
            default:
                fail(cur_.pos, unexpected_message("a number, a name or '('"));
                return;
        }
    }

    void parse_name(std::int32_t level) {
        const Token name_tok = cur_;
        const std::string_view name = lex_.text(name_tok);
        advance();
        if (failed_) return;
        if (cur_.kind == Tok::LParen) {
            Func f = Func::Count;
            if (!func_from_name(name, f)) {
                fail(name_tok.pos, std::string("unknown function '") + std::string(name) + "'");
                return;
            }
            parse_call(f, name_tok, level);
            return;
        }
        if (name == "true") return emit_const(1.0f);
        if (name == "false") return emit_const(0.0f);
        if (name == "pi") return emit_const(pi_f);
        if (name == "and" || name == "or" || name == "not") {
            fail(name_tok.pos, std::string("'") + std::string(name) + "' needs operands");
            return;
        }
        Builtin b = Builtin::Count;
        if (builtin_from_name(name, b)) {
            Op op;
            op.code = OpCode::LoadBuiltin;
            op.a = static_cast<std::int32_t>(b);
            out_.ops.push_back(op);
            push_depth(1);
            if (b == Builtin::Hour || b == Builtin::T || b == Builtin::SunElev || b == Builtin::SunX || b == Builtin::SunY ||
                b == Builtin::MoonElev) {
                out_.reads_hour = true;
            }
            if (b == Builtin::Here) {
                // M1: reject here outside a here-context (the resolver knows the context).
                out_.reads_here = true;
                out_.reads_local_hour = true;
                out_.reads_hour = true;
                out_.reads_world = true;
            }
            if (b == Builtin::KindleHour) out_.reads_kindle_hour = true;
            return;
        }
        const VarId v = sym_.find_var(name);
        if (v != no_var) {
            Op op;
            op.code = OpCode::LoadVar;
            op.a = v;
            out_.ops.push_back(op);
            out_.reads.push_back(v);
            push_depth(1);
            return;
        }
        Func f = Func::Count;
        if (func_from_name(name, f)) {
            fail(name_tok.pos, std::string("'") + std::string(name) + "' is a function: write " + std::string(name) + "(...)");
            return;
        }
        const EntityRef e = sym_.find_entity(name);
        if (!is_none(e)) {
            std::string m = "'";
            m.append(name);
            m.append("' is a ");
            m.append(kind_name(e.kind));
            m.append(", not a value (use it inside a function such as at(), state() or done())");
            fail(name_tok.pos, m);
            return;
        }
        fail(name_tok.pos, std::string("unknown name '") + std::string(name) + "'");
    }

    bool parse_entity_arg(std::uint32_t mask, std::string_view fname, EntityRef& out) {
        if (cur_.kind != Tok::Name) return fail(cur_.pos, unexpected_message(std::string("an id as argument of ") + std::string(fname) + "()"));
        const Token t = cur_;
        const std::string_view id = lex_.text(t);
        const EntityRef e = sym_.find_entity(id);
        if (is_none(e)) {
            return fail(t.pos, std::string("unknown id '") + std::string(id) + "' in " + std::string(fname) + "()");
        }
        if ((mask & kind_bit(e.kind)) == 0) {
            std::string m = "'";
            m.append(id);
            m.append("' is a ");
            m.append(kind_name(e.kind));
            m.append("; ");
            m.append(fname);
            m.append("() expects ");
            m.append(mask_names(mask));
            return fail(t.pos, m);
        }
        out = e;
        advance();
        return !failed_;
    }

    bool parse_symbol_arg(Token& tok) {
        if (cur_.kind != Tok::Name) return fail(cur_.pos, unexpected_message("a name"));
        tok = cur_;
        advance();
        return !failed_;
    }

    void parse_call(Func f, const Token& name_tok, std::int32_t level) {
        const FuncSig& sig = func_sigs[static_cast<std::size_t>(f)];
        const std::string_view fname = func_name(f);
        advance();  // '('
        if (failed_) return;
        std::int32_t argc = 0;      // total arguments
        std::int32_t numeric = 0;   // numeric arguments pushed
        EntityRef r0;
        EntityRef r1;
        StrId name = no_str;
        const ArgKind kinds[3] = {sig.k0, sig.k1, sig.k2};
        if (cur_.kind != Tok::RParen) {
            for (;;) {
                if (argc >= static_cast<std::int32_t>(sig.max_args)) {
                    fail(cur_.pos, std::string(fname) + "() takes at most " + fmt_int(sig.max_args) + " argument" +
                                       (sig.max_args == 1 ? "" : "s"));
                    return;
                }
                const ArgKind k = kinds[argc];
                if (k == ArgKind::Num) {
                    parse_or(level + 1);
                    if (failed_) return;
                    ++numeric;
                } else if (k == ArgKind::Ent) {
                    EntityRef& slot = argc == 0 ? r0 : r1;
                    if (!parse_entity_arg(argc == 0 ? sig.m0 : sig.m1, fname, slot)) return;
                } else {
                    Token sym;
                    if (!parse_symbol_arg(sym)) return;
                    const std::string_view text = lex_.text(sym);
                    if (f == Func::HasLens || f == Func::LensHour) {
                        if (!sym_.is_lens(text)) {
                            fail(sym.pos, std::string("unknown lens '") + std::string(text) + "' (lenses come from game.json)");
                            return;
                        }
                    } else if (f == Func::State) {
                        if (!sym_.is_state_name(r0, text)) {
                            fail(sym.pos, std::string("'") + std::string(text) + "' is not a state this " +
                                              std::string(kind_name(r0.kind)) + " can be in");
                            return;
                        }
                    }
                    name = sym_.intern(text);
                }
                ++argc;
                if (cur_.kind == Tok::Comma) {
                    advance();
                    if (failed_) return;
                    continue;
                }
                break;
            }
        }
        if (cur_.kind != Tok::RParen) {
            fail(cur_.pos, unexpected_message("',' or ')'"));
            return;
        }
        if (argc < static_cast<std::int32_t>(sig.min_args)) {
            fail(name_tok.pos, std::string(fname) + "() needs " + fmt_int(sig.min_args) + " argument" +
                                   (sig.min_args == 1 ? "" : "s"));
            return;
        }
        advance();
        if (failed_) return;
        // Defaults: "who" arguments default to lale.
        if ((f == Func::At || f == Func::InZone || f == Func::On || f == Func::Dist) && argc < 2) r1 = lale_ref();
        if (f == Func::HourIn) out_.reads_hour = true;
        if (f == Func::LocalHour || f == Func::HourAt || f == Func::InSky || f == Func::LitBy) {
            out_.reads_local_hour = true;
            out_.reads_hour = true;
        }
        if (func_is_world_query(f)) out_.reads_world = true;
        emit_call(f, numeric, r0, r1, name);
    }

    Lexer lex_;
    std::string_view src_;
    SymbolResolver& sym_;
    Program& out_;
    CompileError& err_;
    Token cur_;
    std::int32_t depth_ = 0;
    bool failed_ = false;
};

}  // namespace

std::string_view func_name(Func f) {
    const std::size_t i = static_cast<std::size_t>(f);
    return i < static_cast<std::size_t>(Func::Count) ? func_names[i] : std::string_view("?");
}

std::string_view builtin_name(Builtin b) {
    const std::size_t i = static_cast<std::size_t>(b);
    return i < static_cast<std::size_t>(Builtin::Count) ? builtin_names[i] : std::string_view("?");
}

bool builtin_from_name(std::string_view name, Builtin& out) {
    // "pi" is folded to a constant by the compiler, but stays a builtin for completeness.
    for (std::size_t i = 0; i < static_cast<std::size_t>(Builtin::Count); ++i) {
        if (builtin_names[i] == name) {
            out = static_cast<Builtin>(i);
            return true;
        }
    }
    return false;
}

bool func_from_name(std::string_view name, Func& out) {
    for (std::size_t i = 0; i < static_cast<std::size_t>(Func::Count); ++i) {
        if (func_names[i] == name) {
            out = static_cast<Func>(i);
            return true;
        }
    }
    return false;
}

bool func_is_world_query(Func f) {
    return static_cast<std::uint8_t>(f) >= static_cast<std::uint8_t>(Func::Holding) && f != Func::Count;
}

float eval_pure_func(Func f, const float* a, std::int32_t argc, const float* builtins) {
    auto arg = [&](std::int32_t i) { return i < argc ? a[i] : 0.0f; };
    switch (f) {
        case Func::Between: return between_value(arg(0), arg(1), arg(2));
        case Func::HourIn: {
            const float h = builtins != nullptr ? builtins[static_cast<std::size_t>(Builtin::Hour)] : 0.0f;
            return hour_between(h, arg(0), arg(1)) ? 1.0f : 0.0f;
        }
        case Func::Clamp: {
            const float lo = arg(1);
            const float hi = arg(2);
            return lo <= hi ? clamp_of(arg(0), lo, hi) : clamp_of(arg(0), hi, lo);
        }
        case Func::Min: return min_of(arg(0), arg(1));
        case Func::Max: return max_of(arg(0), arg(1));
        case Func::Abs: return std::fabs(arg(0));
        case Func::Floor: return std::floor(arg(0));
        case Func::Ceil: return std::ceil(arg(0));
        case Func::Round: return std::round(arg(0));
        case Func::Frac: return arg(0) - std::floor(arg(0));
        case Func::Sign: return sign_of(arg(0));
        case Func::Mod: return mod_float(arg(0), arg(1));
        case Func::Sin: return std::sin(arg(0));
        case Func::Cos: return std::cos(arg(0));
        case Func::Lerp: return arg(0) + (arg(1) - arg(0)) * arg(2);
        case Func::Smooth: return smoothstep(arg(0), arg(1), arg(2));
        case Func::Step: return arg(1) >= arg(0) ? 1.0f : 0.0f;
        case Func::If: return arg(0) != 0.0f ? arg(1) : arg(2);
        case Func::Wave: {
            const float period = arg(1);
            if (period == 0.0f) return 0.0f;
            return 0.5f - 0.5f * std::cos(two_pi_f * arg(0) / period);
        }
        default: return 0.0f;
    }
}

bool compile_expr(std::string_view source, SymbolResolver& symbols, Program& out, CompileError& err) {
    out = Program{};
    out.source.assign(source.data(), source.size());
    err = CompileError{};
    Compiler c(source, symbols, out, err);
    if (!c.run()) {
        std::string keep = out.source;
        out = Program{};
        out.source = keep;
        return false;
    }
    return true;
}

float eval_expr(const Program& p, const EvalContext& ctx) {
    if (p.ops.empty() || p.max_stack > static_cast<std::uint32_t>(expr_max_stack)) return 0.0f;
    float stack[expr_max_stack];
    std::int32_t sp = 0;
    for (const Op& op : p.ops) {
        switch (op.code) {
            case OpCode::Const:
                if (sp >= expr_max_stack) return 0.0f;
                stack[sp++] = op.k;
                break;
            case OpCode::LoadVar:
                if (sp >= expr_max_stack) return 0.0f;
                stack[sp++] = (ctx.vars != nullptr && op.a >= 0 && op.a < ctx.var_count) ? ctx.vars[op.a] : 0.0f;
                break;
            case OpCode::LoadBuiltin:
                if (sp >= expr_max_stack) return 0.0f;
                if (op.a == static_cast<std::int32_t>(Builtin::Pi)) {
                    stack[sp++] = pi_f;
                } else {
                    stack[sp++] = (ctx.builtins != nullptr && op.a >= 0 && op.a < static_cast<std::int32_t>(Builtin::Count))
                                      ? ctx.builtins[op.a]
                                      : 0.0f;
                }
                break;
            case OpCode::Neg:
                if (sp < 1) return 0.0f;
                stack[sp - 1] = -stack[sp - 1];
                break;
            case OpCode::Not:
                if (sp < 1) return 0.0f;
                stack[sp - 1] = stack[sp - 1] == 0.0f ? 1.0f : 0.0f;
                break;
            case OpCode::Call: {
                const std::int32_t argc = op.argc;
                if (argc > 3 || sp < argc) return 0.0f;
                float args[3] = {0.0f, 0.0f, 0.0f};
                for (std::int32_t i = 0; i < argc; ++i) args[i] = stack[sp - argc + i];
                sp -= argc;
                float v = 0.0f;
                if (func_is_world_query(op.func)) {
                    v = ctx.world != nullptr ? ctx.world->query(op.func, op.r0, op.r1, op.name, args, op.argc) : 0.0f;
                } else {
                    v = eval_pure_func(op.func, args, argc, ctx.builtins);
                }
                if (sp >= expr_max_stack) return 0.0f;
                stack[sp++] = sanitize(v);
                break;
            }
            default:
                if (!is_binary(op.code) || sp < 2) return 0.0f;
                stack[sp - 2] = apply_binary(op.code, stack[sp - 2], stack[sp - 1]);
                --sp;
                break;
        }
    }
    if (sp != 1) return 0.0f;
    return sanitize(stack[0]);
}

}  // namespace st
