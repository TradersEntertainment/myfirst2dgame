// test_expr.cpp - the rules expression language (M1): tokenizer, parser, resolution, folding,
// evaluation, wrap-aware hour functions, world queries, error positions and a fuzz test.
#include <cmath>
#include <cstdint>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "st_expr.h"
#include "st_math.h"
#include "st_rng.h"
#include "st_test.h"

using namespace st;

namespace {

// A small symbol table: variables a, b, c, relay.disc, train.drive.angle; entities of several kinds.
class FakeSymbols final : public SymbolResolver {
public:
    std::vector<std::string> vars = {"a", "b", "c", "relay.disc", "train.drive.angle", "taper.lit"};
    std::vector<std::pair<std::string, EntityRef>> ents = {
        {"lale", lale_ref()},
        {"lokum", lokum_ref()},
        {"corn", {EntityKind::Item, 0}},
        {"perch", {EntityKind::Prop, 0}},
        {"rooster", {EntityKind::Actor, 0}},
        {"plate_zone", {EntityKind::Zone, 0}},
        {"s0", {EntityKind::Segment, 0}},
        {"n0", {EntityKind::Node, 0}},
        {"peg_a", {EntityKind::Slot, 0}},
        {"crow", {EntityKind::Trigger, 0}},
        {"finale", {EntityKind::Script, 0}},
    };
    std::vector<std::string> strings;

    VarId find_var(std::string_view name) const override {
        for (std::size_t i = 0; i < vars.size(); ++i) {
            if (vars[i] == name) return static_cast<VarId>(i);
        }
        return no_var;
    }
    EntityRef find_entity(std::string_view id) const override {
        for (const auto& e : ents) {
            if (e.first == id) return e.second;
        }
        return EntityRef{};
    }
    StrId intern(std::string_view s) override {
        for (std::size_t i = 0; i < strings.size(); ++i) {
            if (strings[i] == s) return static_cast<StrId>(i);
        }
        strings.emplace_back(s);
        return static_cast<StrId>(strings.size() - 1);
    }
    bool is_lens(std::string_view id) const override { return id == "dawn"; }
    bool is_state_name(EntityRef e, std::string_view name) const override {
        if (e.kind == EntityKind::Actor) return name == "perched" || name == "pecking" || name == "scripted" || name == "hidden";
        return true;
    }
};

struct QueryCall {
    Func f;
    EntityRef a;
    EntityRef b;
    StrId name;
};

class FakeWorld final : public WorldQuery {
public:
    mutable std::vector<QueryCall> calls;
    float answer = 1.0f;
    float query(Func f, EntityRef a, EntityRef b, StrId name, const float*, std::uint8_t) const override {
        calls.push_back({f, a, b, name});
        return answer;
    }
};

struct Env {
    FakeSymbols sym;
    float vars[6] = {0, 0, 0, 0, 0, 0};
    float builtins[static_cast<std::size_t>(Builtin::Count)] = {};
    FakeWorld world;

    EvalContext ctx() {
        EvalContext c;
        c.vars = vars;
        c.var_count = 6;
        c.builtins = builtins;
        c.world = &world;
        return c;
    }
    bool compile(std::string_view src, Program& p, CompileError& e) { return compile_expr(src, sym, p, e); }
    float eval(std::string_view src) {
        Program p;
        CompileError e;
        if (!compile(src, p, e)) {
            ::st_test::fail(__FILE__, __LINE__, std::string("compile failed: ") + std::string(src) + ": " + e.message);
            return -12345.0f;
        }
        return eval_expr(p, ctx());
    }
    // Returns the error offset (or -1 when it compiled).
    std::int32_t error_at(std::string_view src, std::string* msg = nullptr) {
        Program p;
        CompileError e;
        if (compile(src, p, e)) return -1;
        if (msg != nullptr) *msg = e.message;
        return e.offset;
    }
};

}  // namespace

ST_TEST(expr_numbers_and_arithmetic) {
    Env env;
    ST_EXPECT_NEAR(env.eval("1 + 2 * 3"), 7.0f, 1e-6);
    ST_EXPECT_NEAR(env.eval("(1 + 2) * 3"), 9.0f, 1e-6);
    ST_EXPECT_NEAR(env.eval(".5 + 0.25"), 0.75f, 1e-6);
    ST_EXPECT_NEAR(env.eval("1e-3 * 1000"), 1.0f, 1e-6);
    ST_EXPECT_NEAR(env.eval("2.5E+1"), 25.0f, 1e-6);
    ST_EXPECT_NEAR(env.eval("10 - 4 - 3"), 3.0f, 1e-6);  // left associative
    ST_EXPECT_NEAR(env.eval("8 / 4 / 2"), 1.0f, 1e-6);
    ST_EXPECT_NEAR(env.eval("-2 * -3"), 6.0f, 1e-6);
    ST_EXPECT_NEAR(env.eval("--2"), 2.0f, 1e-6);
    ST_EXPECT_NEAR(env.eval("5 / 0"), 0.0f, 1e-6);
    ST_EXPECT_NEAR(env.eval("5 % 0"), 0.0f, 1e-6);
    ST_EXPECT_NEAR(env.eval("-1 % 8"), 7.0f, 1e-6);  // % is mod(): sign of b
    ST_EXPECT_NEAR(env.eval("7 % -3"), -2.0f, 1e-6);
    ST_EXPECT_NEAR(env.eval("pi"), pi_f, 1e-6);
    ST_EXPECT_NEAR(env.eval("true + true"), 2.0f, 1e-6);
    ST_EXPECT_NEAR(env.eval("false"), 0.0f, 1e-6);
}

ST_TEST(expr_logic_and_comparisons) {
    Env env;
    ST_EXPECT_EQ(env.eval("1 < 2"), 1.0f);
    ST_EXPECT_EQ(env.eval("2 <= 2"), 1.0f);
    ST_EXPECT_EQ(env.eval("3 > 4"), 0.0f);
    ST_EXPECT_EQ(env.eval("3 >= 4"), 0.0f);
    ST_EXPECT_EQ(env.eval("3 == 3"), 1.0f);
    ST_EXPECT_EQ(env.eval("3 != 3"), 0.0f);
    ST_EXPECT_EQ(env.eval("1 && 0"), 0.0f);
    ST_EXPECT_EQ(env.eval("1 and 2"), 1.0f);
    ST_EXPECT_EQ(env.eval("0 || 0.5"), 1.0f);
    ST_EXPECT_EQ(env.eval("0 or 0"), 0.0f);
    ST_EXPECT_EQ(env.eval("!0"), 1.0f);
    ST_EXPECT_EQ(env.eval("not 3"), 0.0f);
    ST_EXPECT_EQ(env.eval("!!7"), 1.0f);
    // precedence: or < and < cmp < sum < prod < unary
    ST_EXPECT_EQ(env.eval("1 || 0 && 0"), 1.0f);
    ST_EXPECT_EQ(env.eval("1 + 1 == 2 && 2 * 2 == 4"), 1.0f);
    ST_EXPECT_EQ(env.eval("-1 < 0"), 1.0f);
    ST_EXPECT_EQ(env.eval("!1 == 0"), 1.0f);  // (!1) == 0
}

ST_TEST(expr_variables_and_reads) {
    Env env;
    env.vars[0] = 2.0f;
    env.vars[1] = 3.0f;
    env.vars[3] = 1.0f;
    env.vars[4] = 90.0f;
    ST_EXPECT_NEAR(env.eval("a * b + a"), 8.0f, 1e-6);
    ST_EXPECT_EQ(env.eval("relay.disc"), 1.0f);
    ST_EXPECT_NEAR(env.eval("train.drive.angle * 0.25"), 22.5f, 1e-6);
    Program p;
    CompileError e;
    ST_EXPECT(env.compile("b + a + b + hour", p, e));
    ST_EXPECT_EQ(p.reads.size(), static_cast<std::size_t>(2));
    ST_EXPECT_EQ(p.reads[0], 0);
    ST_EXPECT_EQ(p.reads[1], 1);
    ST_EXPECT(p.reads_hour);
    ST_EXPECT(!p.reads_world);
    ST_EXPECT(env.compile("at(n0) && a", p, e));
    ST_EXPECT(p.reads_world);
    ST_EXPECT(!p.reads_hour);
    ST_EXPECT(env.compile("hour_in(5, 6)", p, e));
    ST_EXPECT(p.reads_hour);
}

ST_TEST(expr_builtins) {
    Env env;
    env.builtins[static_cast<std::size_t>(Builtin::Hour)] = 6.5f;
    env.builtins[static_cast<std::size_t>(Builtin::T)] = 30.5f;
    env.builtins[static_cast<std::size_t>(Builtin::SunElev)] = 13.8f;
    env.builtins[static_cast<std::size_t>(Builtin::SunX)] = -0.96f;
    env.builtins[static_cast<std::size_t>(Builtin::SunY)] = 0.27f;
    env.builtins[static_cast<std::size_t>(Builtin::MoonElev)] = -5.0f;
    ST_EXPECT_NEAR(env.eval("hour"), 6.5f, 1e-6);
    ST_EXPECT_NEAR(env.eval("t"), 30.5f, 1e-6);
    ST_EXPECT_NEAR(env.eval("sun_elev"), 13.8f, 1e-5);
    ST_EXPECT_NEAR(env.eval("sun_x + sun_y"), -0.69f, 1e-5);
    ST_EXPECT_NEAR(env.eval("moon_elev"), -5.0f, 1e-6);
}

ST_TEST(expr_pure_functions) {
    Env env;
    env.vars[0] = 0.3f;
    ST_EXPECT_EQ(env.eval("clamp(5, 0, 1)"), 1.0f);
    ST_EXPECT_EQ(env.eval("clamp(-5, 1, 0)"), 0.0f);  // reversed bounds tolerated
    ST_EXPECT_EQ(env.eval("min(2, 3)"), 2.0f);
    ST_EXPECT_EQ(env.eval("max(2, 3)"), 3.0f);
    ST_EXPECT_EQ(env.eval("abs(-2)"), 2.0f);
    ST_EXPECT_EQ(env.eval("floor(-1.5)"), -2.0f);
    ST_EXPECT_EQ(env.eval("ceil(1.2)"), 2.0f);
    ST_EXPECT_EQ(env.eval("round(2.5)"), 3.0f);
    ST_EXPECT_EQ(env.eval("round(-2.5)"), -3.0f);
    ST_EXPECT_NEAR(env.eval("frac(-1.25)"), 0.75f, 1e-6);
    ST_EXPECT_EQ(env.eval("sign(-3)"), -1.0f);
    ST_EXPECT_EQ(env.eval("sign(0)"), 0.0f);
    ST_EXPECT_EQ(env.eval("mod(-1, 24)"), 23.0f);
    ST_EXPECT_EQ(env.eval("mod(25, 24)"), 1.0f);
    ST_EXPECT_EQ(env.eval("mod(3, 0)"), 0.0f);
    ST_EXPECT_NEAR(env.eval("sin(pi / 2)"), 1.0f, 1e-6);
    ST_EXPECT_NEAR(env.eval("cos(0)"), 1.0f, 1e-6);
    ST_EXPECT_NEAR(env.eval("lerp(10, 20, 0.25)"), 12.5f, 1e-5);
    ST_EXPECT_NEAR(env.eval("smooth(0, 1, 0.5)"), 0.5f, 1e-6);
    ST_EXPECT_EQ(env.eval("smooth(0, 1, 2)"), 1.0f);
    ST_EXPECT_EQ(env.eval("step(0.5, 0.5)"), 1.0f);
    ST_EXPECT_EQ(env.eval("step(0.5, 0.4)"), 0.0f);
    ST_EXPECT_EQ(env.eval("if(a > 0.2, 7, 9)"), 7.0f);
    ST_EXPECT_EQ(env.eval("if(0, 7, 9)"), 9.0f);
    ST_EXPECT_NEAR(env.eval("wave(0, 12.42)"), 0.0f, 1e-6);
    ST_EXPECT_NEAR(env.eval("wave(6.21, 12.42)"), 1.0f, 1e-6);
    ST_EXPECT_NEAR(env.eval("wave(3.105, 12.42)"), 0.5f, 1e-5);
    ST_EXPECT_EQ(env.eval("wave(3, 0)"), 0.0f);
    // the Nil integrator expression from the appendix shape (world queries return 1 here)
    env.world.answer = 0.0f;
    ST_EXPECT_NEAR(env.eval("min(a, 0.3) - if(weight(plate_zone) >= 1, 0, 0.12)"), 0.18f, 1e-6);
}

ST_TEST(expr_between_and_hour_windows_wrap) {
    Env env;
    auto at_hour = [&](float h, std::string_view src) {
        env.builtins[static_cast<std::size_t>(Builtin::Hour)] = h;
        return env.eval(src);
    };
    // plain
    ST_EXPECT_EQ(at_hour(6.0f, "between(hour, 5.9, 6.6)"), 1.0f);
    ST_EXPECT_EQ(at_hour(6.7f, "between(hour, 5.9, 6.6)"), 0.0f);
    ST_EXPECT_EQ(at_hour(5.9f, "between(hour, 5.9, 6.6)"), 1.0f);  // inclusive
    // crossing midnight: a > b
    ST_EXPECT_EQ(at_hour(23.0f, "between(hour, 22.5, 1.5)"), 1.0f);
    ST_EXPECT_EQ(at_hour(0.5f, "between(hour, 22.5, 1.5)"), 1.0f);
    ST_EXPECT_EQ(at_hour(12.0f, "between(hour, 22.5, 1.5)"), 0.0f);
    // the same window written in continuous hours
    ST_EXPECT_EQ(at_hour(0.5f, "between(hour, 22.5, 25.5)"), 1.0f);
    ST_EXPECT_EQ(at_hour(23.0f, "between(hour, 22.5, 25.5)"), 1.0f);
    ST_EXPECT_EQ(at_hour(2.0f, "between(hour, 22.5, 25.5)"), 0.0f);
    ST_EXPECT_EQ(at_hour(12.0f, "between(hour, 22.5, 25.5)"), 0.0f);
    // hour_in is always on the circle
    ST_EXPECT_EQ(at_hour(23.95f, "hour_in(23.9, 0.1)"), 1.0f);
    ST_EXPECT_EQ(at_hour(0.05f, "hour_in(23.9, 0.1)"), 1.0f);
    ST_EXPECT_EQ(at_hour(0.2f, "hour_in(23.9, 0.1)"), 0.0f);
    ST_EXPECT_EQ(at_hour(0.05f, "hour_in(23.9, 24.1)"), 1.0f);
    ST_EXPECT_EQ(at_hour(13.0f, "hour_in(0, 24)"), 1.0f);  // whole day
    // generic (non-hour) values are plain intervals
    env.vars[0] = 0.5f;
    ST_EXPECT_EQ(env.eval("between(a, 0, 1)"), 1.0f);
    ST_EXPECT_EQ(env.eval("between(a, 0.6, 100)"), 0.0f);
    // continuous t past midnight (Kuzey)
    env.builtins[static_cast<std::size_t>(Builtin::T)] = 24.5f;
    ST_EXPECT_EQ(env.eval("between(t, 22.5, 25.5)"), 1.0f);
}

ST_TEST(expr_world_queries_and_entity_args) {
    Env env;
    env.world.answer = 1.0f;
    ST_EXPECT_EQ(env.eval("holding(corn)"), 1.0f);
    ST_EXPECT_EQ(env.world.calls.back().f, Func::Holding);
    ST_EXPECT(env.world.calls.back().a == (EntityRef{EntityKind::Item, 0}));
    ST_EXPECT_EQ(env.eval("holding()"), 1.0f);
    ST_EXPECT(is_none(env.world.calls.back().a));
    env.eval("at(n0)");
    ST_EXPECT(env.world.calls.back().b == lale_ref());  // who defaults to lale
    env.eval("at(plate_zone, lokum)");
    ST_EXPECT(env.world.calls.back().b == lokum_ref());
    env.eval("dist(rooster)");
    ST_EXPECT(env.world.calls.back().a == (EntityRef{EntityKind::Actor, 0}));
    ST_EXPECT(env.world.calls.back().b == lale_ref());
    env.eval("state(rooster, perched)");
    ST_EXPECT_EQ(env.world.calls.back().f, Func::State);
    ST_EXPECT(env.world.calls.back().name >= 0);
    ST_EXPECT_STR(env.sym.strings[static_cast<std::size_t>(env.world.calls.back().name)], "perched");
    env.eval("holds(peg_a)");
    ST_EXPECT(is_none(env.world.calls.back().b));
    env.eval("holds(peg_a, corn)");
    ST_EXPECT(env.world.calls.back().b == (EntityRef{EntityKind::Item, 0}));
    env.eval("done(crow) + count(finale) + weight(plate_zone) + on(s0) + in_zone(plate_zone) + pos_x(perch) + pos_y(lale)");
    env.eval("has_lens(dawn) + locked()");
    ST_EXPECT_EQ(env.world.calls.back().f, Func::Locked);
    // no world: every query is 0
    Program p;
    CompileError e;
    ST_EXPECT(env.compile("holding(corn) + 2", p, e));
    EvalContext c = env.ctx();
    c.world = nullptr;
    ST_EXPECT_EQ(eval_expr(p, c), 2.0f);
}

ST_TEST(expr_constant_folding) {
    Env env;
    Program p;
    CompileError e;
    ST_EXPECT(env.compile("-99.9 + 3 * 22.5", p, e));
    ST_EXPECT_EQ(p.ops.size(), static_cast<std::size_t>(1));
    ST_EXPECT_NEAR(p.ops[0].k, -32.4f, 1e-4);
    ST_EXPECT(env.compile("a * (2 + 3)", p, e));
    ST_EXPECT_EQ(p.ops.size(), static_cast<std::size_t>(3));
    ST_EXPECT(env.compile("clamp(5, 0, 1) + min(2, 3)", p, e));
    ST_EXPECT_EQ(p.ops.size(), static_cast<std::size_t>(1));
    ST_EXPECT_NEAR(p.ops[0].k, 3.0f, 1e-6);
    // hour_in and world queries are never folded
    ST_EXPECT(env.compile("hour_in(1, 2)", p, e));
    ST_EXPECT_EQ(p.ops.back().code, OpCode::Call);
    ST_EXPECT(env.compile("locked()", p, e));
    ST_EXPECT_EQ(p.ops.back().code, OpCode::Call);
    ST_EXPECT(env.compile("1 / 0 + 1", p, e));
    ST_EXPECT_EQ(p.ops.size(), static_cast<std::size_t>(1));
    ST_EXPECT_EQ(p.ops[0].k, 1.0f);
}

ST_TEST(expr_errors_point_at_the_offending_character) {
    Env env;
    std::string m;
    ST_EXPECT_EQ(env.error_at("", &m), 0);
    ST_EXPECT_EQ(env.error_at("   "), 0);
    ST_EXPECT_EQ(env.error_at("a + zz", &m), 4);
    ST_EXPECT(m.find("unknown name 'zz'") != std::string::npos);
    ST_EXPECT_EQ(env.error_at("a = 1", &m), 2);
    ST_EXPECT(m.find("==") != std::string::npos);
    ST_EXPECT_EQ(env.error_at("a & b"), 2);
    ST_EXPECT_EQ(env.error_at("a | b"), 2);
    ST_EXPECT_EQ(env.error_at("1 < 2 < 3", &m), 6);
    ST_EXPECT(m.find("chained") != std::string::npos);
    ST_EXPECT_EQ(env.error_at("(1 + 2", &m), 6);
    ST_EXPECT_EQ(env.error_at("1 + 2)"), 5);
    ST_EXPECT_EQ(env.error_at("foo(1)", &m), 0);
    ST_EXPECT(m.find("unknown function") != std::string::npos);
    ST_EXPECT_EQ(env.error_at("min(1)", &m), 0);
    ST_EXPECT(m.find("needs 2") != std::string::npos);
    ST_EXPECT_EQ(env.error_at("abs(1, 2)", &m), 7);
    ST_EXPECT_EQ(env.error_at("holding(perch)", &m), 8);
    ST_EXPECT(m.find("is a prop") != std::string::npos);
    ST_EXPECT_EQ(env.error_at("at(nowhere)", &m), 3);
    ST_EXPECT_EQ(env.error_at("perch + 1", &m), 0);
    ST_EXPECT(m.find("not a value") != std::string::npos);
    ST_EXPECT_EQ(env.error_at("state(rooster, flying)", &m), 15);
    ST_EXPECT_EQ(env.error_at("has_lens(dusk)", &m), 9);
    ST_EXPECT_EQ(env.error_at("Hour", &m), 0);
    ST_EXPECT(m.find("lowercase") != std::string::npos);
    ST_EXPECT_EQ(env.error_at("1.2.3"), 0);
    ST_EXPECT_EQ(env.error_at("3abc"), 0);
    ST_EXPECT_EQ(env.error_at("1e+"), 0);
    ST_EXPECT_EQ(env.error_at("a."), 0);
    ST_EXPECT_EQ(env.error_at("min"), 0);
    ST_EXPECT_EQ(env.error_at("1 +"), 3);
    ST_EXPECT_EQ(env.error_at("a b"), 2);
    ST_EXPECT_EQ(env.error_at("caf\xc3\xa9"), 3);
    ST_EXPECT_EQ(env.error_at("1e40"), 0);  // overflows float
    ST_EXPECT_EQ(env.error_at("hour(1)"), 0);
    ST_EXPECT_EQ(env.error_at("and"), 0);
}

ST_TEST(expr_limits_depth_and_stack) {
    Env env;
    std::string deep(40, '(');
    deep += "1";
    deep += std::string(40, ')');
    std::string m;
    ST_EXPECT(env.error_at(deep, &m) >= 0);
    ST_EXPECT(m.find("deep") != std::string::npos);
    std::string ok(6, '(');
    ok += "1";
    ok += std::string(6, ')');
    ST_EXPECT_EQ(env.error_at(ok), -1);
    // right-nested sums grow the evaluation stack
    std::string wide = "a";
    for (int i = 0; i < 40; ++i) wide = "a + (" + wide + ")";
    ST_EXPECT(env.error_at(wide) >= 0);
    std::string long_src(5000, '1');
    ST_EXPECT(env.error_at(long_src) >= 0);
    // many terms in a flat sum are fine (stack stays at 2)
    std::string flat = "a";
    for (int i = 0; i < 200; ++i) flat += " + a";
    ST_EXPECT_EQ(env.error_at(flat), -1);
}

ST_TEST(expr_eval_is_safe_on_malformed_programs) {
    Env env;
    Program empty;
    ST_EXPECT_EQ(eval_expr(empty, env.ctx()), 0.0f);
    Program bad;
    Op add;
    add.code = OpCode::Add;
    bad.ops.push_back(add);  // stack underflow
    bad.max_stack = 1;
    ST_EXPECT_EQ(eval_expr(bad, env.ctx()), 0.0f);
    Program var_oob;
    Op load;
    load.code = OpCode::LoadVar;
    load.a = 999;
    var_oob.ops.push_back(load);
    var_oob.max_stack = 1;
    ST_EXPECT_EQ(eval_expr(var_oob, env.ctx()), 0.0f);
    Program huge;
    huge.max_stack = 1000;
    huge.ops.push_back(load);
    ST_EXPECT_EQ(eval_expr(huge, env.ctx()), 0.0f);
    // NaN-producing inputs are cleaned
    env.vars[0] = std::nanf("");
    ST_EXPECT_EQ(env.eval("a + 1"), 0.0f);
    env.vars[0] = 3.0e38f;
    ST_EXPECT_EQ(env.eval("a * 10"), 0.0f);  // inf -> 0
}

ST_TEST(expr_fuzz_never_crashes) {
    // Random token soup and random bytes: compile must terminate with a result, never crash;
    // every program that compiles evaluates to a finite number.
    Env env;
    const char* pieces[] = {"a", "b", "relay.disc", "hour", "t", "pi", "1", "0.5", ".5", "1e3", "(", ")", ",", "+",
                            "-", "*", "/", "%", "<", "<=", ">", ">=", "==", "!=", "&&", "||", "!", "and", "or",
                            "not", "true", "false", "between(", "hour_in(", "clamp(", "min(", "if(", "wave(",
                            "holding(", "at(", "state(", "corn", "rooster", "perched", "lale", "lokum", "done(",
                            "has_lens(", "dawn", "locked()", " ", "=", "&", "|", "@", "A", ".", "1.", "e"};
    const std::size_t piece_count = sizeof(pieces) / sizeof(pieces[0]);
    Rng rng(12345, 7);
    std::int32_t compiled = 0;
    for (int iter = 0; iter < 20000; ++iter) {
        std::string src;
        const std::uint32_t n = 1 + rng.next_u32() % 14;
        for (std::uint32_t i = 0; i < n; ++i) {
            if (rng.next_u32() % 16 == 0) {
                src.push_back(static_cast<char>(rng.next_u32() & 0xff));
            } else {
                src += pieces[rng.next_u32() % piece_count];
            }
        }
        Program p;
        CompileError e;
        if (env.compile(src, p, e)) {
            ++compiled;
            ST_EXPECT(p.max_stack <= static_cast<std::uint32_t>(expr_max_stack));
            const float v = eval_expr(p, env.ctx());
            if (!std::isfinite(v)) ::st_test::fail(__FILE__, __LINE__, "non-finite result for " + src);
        } else {
            if (e.offset < 0 || static_cast<std::size_t>(e.offset) > src.size()) {
                ::st_test::fail(__FILE__, __LINE__, "error offset out of range for " + src);
            }
            if (e.message.empty()) ::st_test::fail(__FILE__, __LINE__, "empty error message for " + src);
        }
    }
    ST_EXPECT(compiled > 100);  // the generator also produces valid programs
}

ST_TEST(expr_name_tables) {
    ST_EXPECT_STR(std::string(func_name(Func::HourIn)), "hour_in");
    ST_EXPECT_STR(std::string(func_name(Func::Times)), "count");
    ST_EXPECT_STR(std::string(builtin_name(Builtin::SunElev)), "sun_elev");
    Func f = Func::Count;
    ST_EXPECT(func_from_name("has_lens", f) && f == Func::HasLens);
    ST_EXPECT(!func_from_name("nope", f));
    Builtin b = Builtin::Count;
    ST_EXPECT(builtin_from_name("moon_elev", b) && b == Builtin::MoonElev);
    ST_EXPECT(func_is_world_query(Func::Holding));
    ST_EXPECT(func_is_world_query(Func::Locked));
    ST_EXPECT(!func_is_world_query(Func::Wave));
}

ST_TEST(expr_hour_light_functions_and_context_flags) {
    // CORE_DELTA 1.7: local_hour, hour_at, in_sky, lit_by, lit, flame_hour, kept, band, lens_hour
    // are world queries; here and kindle_hour are context builtins the compiler flags for the
    // loader's checks (R6.3: here only on things of the place; kindle_hour only in catch_if).
    Env env;
    env.sym.ents.push_back({"lamp", {EntityKind::Prop, 1}});
    env.sym.ents.push_back({"sweep", {EntityKind::Puzzle, 0}});
    env.sym.ents.push_back({"taper", {EntityKind::Item, 1}});
    Program p;
    CompileError e;
    ST_EXPECT(env.compile("hour_at(perch, 5.75, 8.5) && in_sky(rooster)", p, e));
    ST_EXPECT(p.reads_local_hour && p.reads_world && !p.reads_here && !p.reads_kindle_hour);
    ST_EXPECT(env.compile("lit_by(perch, lokum) || lit_by(perch, sweep) || lit_by(perch, lamp)", p, e));
    ST_EXPECT(p.reads_local_hour);
    ST_EXPECT(env.compile("lit(taper) + flame_hour(lamp) + kept(lokum) + band(14) + lens_hour(dawn)", p, e));
    ST_EXPECT(!p.reads_local_hour && p.reads_world);
    std::int32_t calls = 0;
    for (const Op& op : p.ops) calls += op.code == OpCode::Call ? 1 : 0;
    ST_EXPECT_EQ(calls, 5);  // band() and lens_hour() are not folded: they read game.json (appendix B 16)
    ST_EXPECT(env.compile("here * 30", p, e));
    ST_EXPECT(p.reads_here && p.reads_local_hour);
    ST_EXPECT(env.compile("between(kindle_hour, 19.5, 4)", p, e));
    ST_EXPECT(p.reads_kindle_hour && !p.reads_here);
    // Evaluation: here and kindle_hour come from the builtins the caller sets per owner / per meet.
    env.builtins[static_cast<std::size_t>(Builtin::Here)] = 6.5f;
    env.builtins[static_cast<std::size_t>(Builtin::KindleHour)] = 22.0f;
    ST_EXPECT_NEAR(env.eval("here * 2"), 13.0f, 1e-6f);
    ST_EXPECT_EQ(env.eval("between(kindle_hour, 19.5, 4)"), 1.0f);  // wraps midnight
    env.builtins[static_cast<std::size_t>(Builtin::KindleHour)] = 18.783f;
    ST_EXPECT_EQ(env.eval("between(kindle_hour, 19.5, 4)"), 0.0f);
    // Argument kinds: the first argument of local_hour is an object, lit takes a flame kind.
    std::string msg;
    ST_EXPECT(env.error_at("local_hour(crow)", &msg) >= 0);
    ST_EXPECT(msg.find("local_hour() expects") != std::string::npos);
    ST_EXPECT(env.error_at("lit(plate_zone)") >= 0);
    ST_EXPECT(env.error_at("lit_by(perch, crow)") >= 0);
    ST_EXPECT(env.error_at("lens_hour(sunrise)", &msg) >= 0);
    // World queries reach the WorldQuery with their entity arguments.
    env.world.calls.clear();
    env.world.answer = 12.0f;
    ST_EXPECT_EQ(env.eval("local_hour(rooster)"), 12.0f);
    ST_EXPECT(env.world.calls.size() == 1u && env.world.calls[0].f == Func::LocalHour && env.world.calls[0].a.kind == EntityKind::Actor);
}
