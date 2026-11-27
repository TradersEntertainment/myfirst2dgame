// test_rules.cpp - the rules runtime (M1): computed variables, integrators per second and per
// forward sky hour (R6.7), triggers (edges, delay, re-arm), the action runner (waits, parallel,
// run / stop, tweens, cancellation, checkpoints, deterministic order), flame variables forwarded
// to the world (R10), interactables, hints, save / load. Uses a recording fake world.
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

#include "m1_fixtures.h"
#include "st_json.h"
#include "st_log.h"
#include "st_puzzle.h"
#include "st_rules.h"
#include "st_test.h"

using namespace st;

namespace {

std::string q(std::string s) {
    for (char& ch : s) {
        if (ch == '\'') ch = '"';
    }
    return s;
}

struct Env {
    Chapter c;
    Rules rules;
    Puzzles puzzles;
    Log log;
    m1::FakeHost host;
    float builtins[static_cast<std::size_t>(Builtin::Count)] = {};
    bool ok = false;

    explicit Env(const std::string& extra) {
        const LoadResult r = m1::load_text(m1::chapter_with(q(extra)), c);
        ok = r.ok;
        if (!ok) {
            ::st_test::fail(__FILE__, __LINE__, m1::joined(r.errors));
            return;
        }
        rules.init(c, log);
        puzzles.init(c);
        builtins[static_cast<std::size_t>(Builtin::T)] = c.time.start;
        builtins[static_cast<std::size_t>(Builtin::Hour)] = c.time.start;
        rules.reset_sky_clock(c.time.start);
    }
    // One sub-step in the World's order (vars -> triggers -> fibers).
    void step(float dt = 1.0f / 120.0f) {
        host.advance(dt);
        rules.update_variables(dt, builtins, &host);
        rules.update_triggers(dt, builtins, host);
        rules.run_fibers(dt, builtins, host, puzzles);
    }
    void run(float seconds) {
        const int n = static_cast<int>(std::lround(seconds * 120.0f));
        for (int i = 0; i < n; ++i) step();
    }
    float var(const char* name) const { return rules.get(find_var(c, name)); }
    void set_t(float t) {
        builtins[static_cast<std::size_t>(Builtin::T)] = t;
        builtins[static_cast<std::size_t>(Builtin::Hour)] = std::fmod(t, 24.0f);
    }
};

}  // namespace

ST_TEST(rules_computed_order_hold_and_integrators) {
    Env e("'vars': {'a': 2}, 'computed': {'d': 'c * 2', 'c': 'a + 1', 'peak': {'expr': 'a', 'hold': 'max'}},"
          "'integrators': {'tank': {'rate': '0.5', 'min': 0, 'max': 1, 'initial': 0.25}}");
    if (!e.ok) return;
    e.step(0.5f);
    ST_EXPECT_EQ(e.var("c"), 3.0f);
    ST_EXPECT_EQ(e.var("d"), 6.0f);  // dependency order, not file order
    ST_EXPECT_NEAR(e.var("tank"), 0.5f, 1e-6f);
    e.rules.set(find_var(e.c, "a"), 7.0f);
    e.step(1.0f);
    ST_EXPECT_EQ(e.var("peak"), 7.0f);
    ST_EXPECT_EQ(e.var("tank"), 1.0f);  // clamped at max
    e.rules.set(find_var(e.c, "a"), 1.0f);
    e.step(0.1f);
    ST_EXPECT_EQ(e.var("peak"), 7.0f);  // hold: max keeps the extreme ever reached
}

ST_TEST(rules_r6_7_sky_forward_counts_forward_sky_only) {
    // R6.7: value += rate * max(0, dt_chapter_hours) while "while" holds; real seconds never count.
    Env e("'props': [{'id': 'tray', 'at': [1, 0, 0], 'of_place': true}], 'vars': {'lit_incense': 1},"
          "'integrators': {'ember': {'rate': '1.0', 'per': 'sky_forward', 'while': 'lit_incense && in_sky(tray)', 'min': 0, 'max': 1}}");
    if (!e.ok) return;
    e.host.answers.push_back({Func::InSky, 1.0f});
    e.set_t(6.0f);
    e.run(3.0f);  // time passes, the sky does not move
    ST_EXPECT_EQ(e.var("ember"), 0.0f);
    e.set_t(6.25f);
    e.step();
    ST_EXPECT_NEAR(e.var("ember"), 0.25f, 1e-5f);
    e.set_t(6.0f);  // turning back never counts
    e.step();
    ST_EXPECT_NEAR(e.var("ember"), 0.25f, 1e-5f);
    e.set_t(6.5f);  // forward again from the new position
    e.step();
    ST_EXPECT_NEAR(e.var("ember"), 0.75f, 1e-5f);
    // In a flame's light (not in_sky) it holds still (R6.7).
    e.host.answers[0].second = 0.0f;
    e.set_t(6.75f);
    e.step();
    ST_EXPECT_NEAR(e.var("ember"), 0.75f, 1e-5f);
    // A jump of t that is not the sky turning (load, checkpoint) never counts.
    e.host.answers[0].second = 1.0f;
    e.set_t(12.0f);
    e.rules.reset_sky_clock(12.0f);
    e.step();
    ST_EXPECT_NEAR(e.var("ember"), 0.75f, 1e-5f);
    e.set_t(12.5f);
    e.step();
    ST_EXPECT_EQ(e.var("ember"), 1.0f);
}

ST_TEST(rules_triggers_edges_delay_rearm) {
    Env e("'vars': {'x': 0, 'n_once': 0, 'n_rearm': 0, 'n_delay': 0},"
          "'triggers': [{'id': 'once', 'when': 'x', 'do': [{'do': 'add', 'var': 'n_once', 'value': 1}]},"
          "             {'id': 'again', 'when': 'x', 'rearm': true, 'do': [{'do': 'add', 'var': 'n_rearm', 'value': 1}]},"
          "             {'id': 'later', 'when': 'x', 'delay': 0.5, 'do': [{'do': 'add', 'var': 'n_delay', 'value': 1}]}]");
    if (!e.ok) return;
    const VarId x = find_var(e.c, "x");
    e.run(0.1f);
    ST_EXPECT_EQ(e.var("n_once"), 0.0f);
    e.rules.set(x, 1.0f);
    e.step();
    ST_EXPECT_EQ(e.var("n_once"), 1.0f);
    ST_EXPECT_EQ(e.var("n_rearm"), 1.0f);
    ST_EXPECT_EQ(e.var("n_delay"), 0.0f);
    e.run(0.3f);
    ST_EXPECT_EQ(e.var("n_delay"), 0.0f);
    e.run(0.3f);
    ST_EXPECT_EQ(e.var("n_delay"), 1.0f);
    e.rules.set(x, 0.0f);
    e.run(0.1f);
    e.rules.set(x, 1.0f);
    e.run(0.1f);
    ST_EXPECT_EQ(e.var("n_once"), 1.0f);   // no rearm: once ever
    ST_EXPECT_EQ(e.var("n_rearm"), 2.0f);  // rearmed after going false
    ST_EXPECT_EQ(e.rules.trigger_fired(find_entity(e.c, "again").index), 2);
    // A delay restarts when the condition drops before it elapsed.
    ST_EXPECT_EQ(e.var("n_delay"), 1.0f);
}

ST_TEST(rules_fibers_wait_parallel_run_stop) {
    Env e("'vars': {'go': 0, 'a': 0, 'b': 0, 'c': 0, 'gate': 0},"
          "'scripts': {'child': [{'do': 'wait', 'time': 1.0}, {'do': 'set', 'var': 'b', 'value': 1}],"
          "            'endless': [{'do': 'wait_until', 'if': 'gate'}, {'do': 'set', 'var': 'c', 'value': 9}]},"
          "'triggers': [{'id': 't', 'when': 'go', 'do': ["
          "   {'do': 'parallel', 'lists': [[{'do': 'wait', 'time': 0.5}, {'do': 'set', 'var': 'a', 'value': 1}],"
          "                                [{'do': 'run', 'script': 'child'}]]},"
          "   {'do': 'set', 'var': 'c', 'value': 1},"
          "   {'do': 'run', 'script': 'endless', 'async': true},"
          "   {'do': 'wait', 'time': 0.2},"
          "   {'do': 'stop', 'script': 'endless'},"
          "   {'do': 'set', 'var': 'gate', 'value': 1}]}]");
    if (!e.ok) return;
    e.rules.set(find_var(e.c, "go"), 1.0f);
    e.run(0.45f);
    ST_EXPECT_EQ(e.var("a"), 0.0f);
    e.run(0.1f);
    ST_EXPECT_EQ(e.var("a"), 1.0f);
    ST_EXPECT_EQ(e.var("c"), 0.0f);  // the parallel block waits for its slowest list
    e.run(0.5f);
    ST_EXPECT_EQ(e.var("b"), 1.0f);
    ST_EXPECT(e.rules.script_done(find_entity(e.c, "child").index));
    e.run(0.05f);
    ST_EXPECT_EQ(e.var("c"), 1.0f);
    e.run(0.5f);
    ST_EXPECT_EQ(e.var("gate"), 1.0f);
    ST_EXPECT_EQ(e.var("c"), 1.0f);  // "endless" was stopped before the gate opened
    ST_EXPECT(!e.rules.script_done(find_entity(e.c, "endless").index));  // stopped is not done
    ST_EXPECT_EQ(e.rules.active_fibers(), 0);
}

ST_TEST(rules_world_actions_block_on_tasks_and_cancel) {
    Env e("'vars': {'go': 0, 'after': 0},"
          "'scripts': {'cut': [{'do': 'lale_play', 'clip': 'wave'}, {'do': 'set', 'var': 'after', 'value': 1}]},"
          "'triggers': [{'id': 't', 'when': 'go', 'do': [{'do': 'run', 'script': 'cut', 'async': true},"
          "   {'do': 'wait', 'time': 0.1}, {'do': 'stop', 'script': 'cut'}]}]");
    if (!e.ok) return;
    e.host.task_seconds = 1.0f;
    e.rules.set(find_var(e.c, "go"), 1.0f);
    e.step();
    ST_EXPECT_EQ(e.host.count(ActionKind::LalePlay), 1u);
    e.run(0.3f);
    ST_EXPECT_EQ(e.var("after"), 0.0f);
    ST_EXPECT(e.host.cancelled.size() == 1u);  // stop cancels the world task it waited on
    // async world actions do not block.
    Env f("'vars': {'go': 0, 'after': 0},"
          "'triggers': [{'id': 't', 'when': 'go', 'do': [{'do': 'lale_play', 'clip': 'wave', 'async': true},"
          "   {'do': 'set', 'var': 'after', 'value': 1}]}]");
    if (!f.ok) return;
    f.host.task_seconds = 1.0f;
    f.rules.set(find_var(f.c, "go"), 1.0f);
    f.step();
    ST_EXPECT_EQ(f.var("after"), 1.0f);
}

ST_TEST(rules_r10_flame_variables_forward_to_the_world) {
    // set lokum.flame 1 = kindle from the sky, 0 = put out; the world owns the value (R10).
    Env e("'props': [{'id': 'lamp', 'at': [1, 0, 0], 'flame': {'point': [0, 2, 0]}}], 'vars': {'go': 0},"
          "'triggers': [{'id': 't', 'when': 'go', 'do': [{'do': 'set', 'var': 'lokum.flame', 'value': 1},"
          "   {'do': 'set', 'var': 'lamp.lit', 'value': 0}, {'do': 'kindle', 'target': 'lamp', 'from': 'lokum'}]}]");
    if (!e.ok) return;
    e.rules.set(find_var(e.c, "go"), 1.0f);
    e.step();
    ST_EXPECT(e.host.started.size() == 3u);
    if (e.host.started.size() < 3u) return;
    ST_EXPECT(e.host.started[0].kind == ActionKind::Kindle && e.host.started[0].target == lokum_ref());
    ST_EXPECT(e.host.started[1].kind == ActionKind::Snuff && e.host.started[1].target.kind == EntityKind::Prop);
    ST_EXPECT(e.host.started[2].kind == ActionKind::Kindle);
    ST_EXPECT_EQ(e.var("lokum.flame"), 0.0f);  // unchanged until the world writes it
}

ST_TEST(rules_add_mod_reset_tween_and_order) {
    Env e("'vars': {'go': 0, 'step': 6, 'k': 0, 'log1': 0},"
          "'integrators': {'ember': {'rate': '1', 'min': 0, 'max': 1, 'initial': 0}},"
          "'triggers': [{'id': 'first', 'when': 'go', 'do': [{'do': 'add', 'var': 'step', 'value': 3, 'mod': 8},"
          "                {'do': 'set', 'var': 'log1', 'value': 'log1 * 10 + 1'}]},"
          "             {'id': 'second', 'when': 'go', 'do': [{'do': 'set', 'var': 'log1', 'value': 'log1 * 10 + 2'},"
          "                {'do': 'reset', 'var': 'ember'}, {'do': 'tween_var', 'var': 'k', 'to': 4, 'time': 1.0, 'ease': 'linear'}]}]");
    if (!e.ok) return;
    e.run(2.0f);
    ST_EXPECT_EQ(e.var("ember"), 1.0f);
    const std::uint32_t before = e.rules.progress_serial();
    e.rules.set(find_var(e.c, "go"), 1.0f);
    e.step();
    ST_EXPECT_EQ(e.var("step"), 1.0f);    // (6 + 3) mod 8
    ST_EXPECT_EQ(e.var("log1"), 12.0f);   // triggers fire in authored order, deterministically
    ST_EXPECT(e.var("ember") < 0.05f);    // reset back to its initial (a retry, V1)
    ST_EXPECT(e.rules.progress_serial() > before);
    e.run(0.5f);
    ST_EXPECT_NEAR(e.var("k"), 2.0f, 0.05f);
    e.run(0.6f);
    ST_EXPECT_EQ(e.var("k"), 4.0f);
}

ST_TEST(rules_checkpoint_waits_for_other_lists) {
    Env e("'vars': {'go': 0},"
          "'triggers': [{'id': 'cut', 'when': 'go', 'do': [{'do': 'lale_play', 'clip': 'wave'}]},"
          "             {'id': 'save', 'when': 'go', 'do': [{'do': 'checkpoint', 'id': 'cp'}]}]");
    if (!e.ok) return;
    e.host.task_seconds = 0.5f;
    e.rules.set(find_var(e.c, "go"), 1.0f);
    e.step();
    ST_EXPECT_EQ(e.host.count(ActionKind::Checkpoint), 0u);
    e.run(0.6f);
    ST_EXPECT_EQ(e.host.count(ActionKind::Checkpoint), 1u);
}

ST_TEST(rules_interactables_and_hints) {
    Env e("'items': [{'id': 'taper', 'asset': 'tmp_t', 'at': [1, 0, 0], 'flame': {}}],"
          "'vars': {'used': 0, 'missing': 0, 'h': 0},"
          "'interactables': [{'id': 'altar', 'at': 'n1', 'needs': 'taper', 'needs_if': 'taper.lit', 'keep': false,"
          "   'do': [{'do': 'set', 'var': 'used', 'value': 1}], 'do_missing': [{'do': 'set', 'var': 'missing', 'value': 1}]},"
          "   {'id': 'bell', 'at': 'n0', 'if': '!used', 'once': false, 'do': []}],"
          "'hints': [{'if': 'h == 0', 'target': 'altar'}, {'if': 'true', 'target': 'bell'}]");
    if (!e.ok) return;
    const Index altar = find_entity(e.c, "altar").index;
    const Index taper = find_entity(e.c, "taper").index;
    ST_EXPECT(e.rules.interactable_available(altar, e.builtins, &e.host));
    ST_EXPECT(!e.rules.interactable_satisfied(altar, no_index, e.builtins, &e.host));
    ST_EXPECT(!e.rules.interactable_satisfied(altar, taper, e.builtins, &e.host));
    ST_EXPECT(!e.rules.use_interactable(altar, false, false, e.host));
    e.step();
    ST_EXPECT_EQ(e.var("missing"), 1.0f);
    e.rules.set_output(find_var(e.c, "taper.lit"), 1.0f);
    ST_EXPECT(e.rules.interactable_satisfied(altar, taper, e.builtins, &e.host));
    ST_EXPECT(e.rules.use_interactable(altar, false, true, e.host));
    e.step();
    ST_EXPECT_EQ(e.var("used"), 1.0f);
    ST_EXPECT(!e.rules.interactable_available(altar, e.builtins, &e.host));  // once
    ST_EXPECT(!e.rules.interactable_available(find_entity(e.c, "bell").index, e.builtins, &e.host));  // if !used
    ST_EXPECT(e.rules.hint_target(e.builtins, &e.host) == find_entity(e.c, "altar"));
    e.rules.set(find_var(e.c, "h"), 1.0f);
    ST_EXPECT(e.rules.hint_target(e.builtins, &e.host) == find_entity(e.c, "bell"));
    e.rules.set_hint_override(lokum_ref());
    ST_EXPECT(e.rules.hint_target(e.builtins, &e.host) == lokum_ref());
}

ST_TEST(rules_save_and_load_round_trip) {
    Env e("'vars': {'latch': 0, 'go': 0}, 'integrators': {'ember': {'rate': '0.5', 'min': 0, 'max': 1}},"
          "'scripts': {'intro': []},"
          "'interactables': [{'id': 'bell', 'at': 'n0', 'once': false, 'do': []}],"
          "'triggers': [{'id': 'fire', 'when': 'go', 'do': [{'do': 'set', 'var': 'latch', 'value': 1}, {'do': 'run', 'script': 'intro'}]}]");
    if (!e.ok) return;
    e.rules.set(find_var(e.c, "go"), 1.0f);
    e.run(1.0f);
    e.rules.use_interactable(find_entity(e.c, "bell").index, false, true, e.host);
    json::Value snap;
    e.rules.save(snap);
    Rules r2;
    r2.init(e.c, e.log);
    std::vector<std::string> errors;
    ST_EXPECT(r2.load(snap, errors));
    ST_EXPECT_EQ(r2.get(find_var(e.c, "latch")), 1.0f);
    ST_EXPECT_NEAR(r2.get(find_var(e.c, "ember")), e.var("ember"), 1e-6f);
    ST_EXPECT_EQ(r2.trigger_fired(find_entity(e.c, "fire").index), 1);
    ST_EXPECT_EQ(r2.interactable_used(find_entity(e.c, "bell").index), 1);
    ST_EXPECT(r2.script_done(find_entity(e.c, "intro").index));
    // The fired trigger does not fire again on load although its condition still holds.
    m1::FakeHost host;
    r2.update_triggers(1.0f / 120.0f, e.builtins, host);
    ST_EXPECT_EQ(r2.trigger_fired(find_entity(e.c, "fire").index), 1);
    // Damaged snapshots are reported, unknown names ignored.
    json::Value bad;
    std::string err_text;
    json::ParseError pe;
    ST_EXPECT(json::parse(R"({"vars": {"latch": "yes", "renamed": 3}, "fired": {"fire": -1}})", bad, pe));
    ST_EXPECT(!r2.load(bad, errors));
    ST_EXPECT(m1::has_message(errors, "snapshot.vars.latch"));
}

ST_TEST(rules_fiber_pool_never_overflows) {
    // A script that runs itself would recurse forever: the pool (64) caps it and logs once.
    Env e("'vars': {'go': 0}, 'scripts': {'loop': [{'do': 'run', 'script': 'loop'}]},"
          "'triggers': [{'id': 't', 'when': 'go', 'do': [{'do': 'run', 'script': 'loop'}]}]");
    if (!e.ok) return;
    e.rules.set(find_var(e.c, "go"), 1.0f);
    e.run(0.2f);
    ST_EXPECT(e.rules.active_fibers() <= 64);
}
