// st_rules.cpp - the rules runtime: variables (plain, computed in dependency order, integrators
// per second or per forward sky hour), triggers with edge detection, delay and re-arm,
// interactable bookkeeping, hints, and the action runner: resumable action lists ("fibers") with
// waits, parallel blocks, run / stop, tweens and cancellation, in a deterministic order.
// Owner: M1. Reference: docs/DATA_FORMATS.md 5.7 and R.2, CORE_ARCHITECTURE 7.1.
#include "st_rules.h"

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "st_curve.h"
#include "st_math.h"
#include "st_puzzle.h"
#include "st_str.h"

namespace st {

namespace {

constexpr std::int32_t fiber_pool = 64;
constexpr float checkpoint_patience_s = 10.0f;  // a checkpoint waits at most this long for other lists

float mod_positive(float a, float b) {
    if (b == 0.0f) return a;
    float r = std::fmod(a, b);
    if (r < 0.0f) r += b;
    return r;
}

}  // namespace

// ====================================================================== setup

void Rules::init(const Chapter& chapter, Log& log) {
    chapter_ = &chapter;
    log_ = &log;
    reset_to_initial();
}

void Rules::reset_to_initial() {
    values_.clear();
    order_.clear();
    hint_override_ = EntityRef{};
    progress_serial_ = 0;
    sky_clock_primed_ = false;
    sky_clock_t_ = 0.0f;
    pool_full_logged_ = false;
    fibers_.assign(static_cast<std::size_t>(fiber_pool), Fiber{});
    order_.reserve(static_cast<std::size_t>(fiber_pool));
    if (chapter_ == nullptr) return;
    const Chapter& c = *chapter_;
    values_.reserve(c.vars.size());
    for (const VarSpec& v : c.vars) {
        float x = is_finite(v.initial) ? v.initial : 0.0f;
        if (v.kind == VarKind::Integrator) x = clamp_of(x, v.lo, v.hi);
        values_.push_back(x);
    }
    computed_primed_.assign(c.vars.size(), 0);
    flame_of_var_.assign(c.vars.size(), EntityRef{});
    for (const FlameRef& f : c.flames) {
        if (f.lit_var < 0 || static_cast<std::size_t>(f.lit_var) >= flame_of_var_.size()) continue;
        EntityRef e;
        switch (f.owner) {
            case FlameOwner::Lokum: e = lokum_ref(); break;
            case FlameOwner::Prop: e = EntityRef{EntityKind::Prop, f.index}; break;
            case FlameOwner::Item: e = EntityRef{EntityKind::Item, f.index}; break;
        }
        flame_of_var_[static_cast<std::size_t>(f.lit_var)] = e;
    }
    triggers_.assign(c.triggers.size(), TriggerState{});
    interactables_.assign(c.interactables.size(), InteractableState{});
    scripts_done_.assign(c.scripts.size(), 0);
}

float Rules::eval(ExprId e, const float* builtins, const WorldQuery* world) const {
    if (chapter_ == nullptr || e < 0 || static_cast<std::size_t>(e) >= chapter_->exprs.size()) return 0.0f;
    EvalContext ctx;
    ctx.vars = values_.data();
    ctx.var_count = static_cast<std::int32_t>(values_.size());
    ctx.builtins = builtins;
    ctx.world = world;
    return eval_expr(chapter_->exprs[static_cast<std::size_t>(e)], ctx);
}

void Rules::write_raw(VarId v, float value) {
    if (v < 0 || static_cast<std::size_t>(v) >= values_.size()) return;
    values_[static_cast<std::size_t>(v)] = is_finite(value) ? value : 0.0f;
}

// ====================================================================== variables

void Rules::update_variables(float dt, const float* builtins, const WorldQuery* world) {
    if (chapter_ == nullptr) return;
    const Chapter& c = *chapter_;
    // 1. computed variables in dependency order (cycles were rejected at load).
    for (VarId v : c.computed_order) {
        const std::size_t i = static_cast<std::size_t>(v);
        if (i >= values_.size()) continue;
        const VarSpec& s = c.vars[i];
        const float x = eval(s.expr, builtins, world);
        if (s.hold == 0 || computed_primed_[i] == 0) {
            values_[i] = x;
        } else if (s.hold > 0) {
            values_[i] = max_of(values_[i], x);
        } else {
            values_[i] = min_of(values_[i], x);
        }
        computed_primed_[i] = 1;
    }
    // 2. integrators: per real second, or per forward HOUR of the chapter time t (R6.7).
    const float t = builtins != nullptr ? builtins[static_cast<std::size_t>(Builtin::T)] : 0.0f;
    float forward_h = 0.0f;
    if (sky_clock_primed_ && is_finite(t) && is_finite(sky_clock_t_)) forward_h = max_of(0.0f, t - sky_clock_t_);
    const float step = is_finite(dt) && dt > 0.0f ? dt : 0.0f;
    for (std::size_t i = 0; i < c.vars.size() && i < values_.size(); ++i) {
        const VarSpec& s = c.vars[i];
        if (s.kind != VarKind::Integrator) continue;
        if (s.while_expr != no_expr && !truthy(eval(s.while_expr, builtins, world))) continue;
        const float rate = eval(s.expr, builtins, world);
        const float amount = s.per == IntegratorPer::SkyForward ? forward_h : step;
        values_[i] = clamp_of(values_[i] + rate * amount, s.lo, s.hi);
    }
    if (is_finite(t)) {
        sky_clock_t_ = t;
        sky_clock_primed_ = true;
    }
}

void Rules::reset_sky_clock(float t) {
    sky_clock_t_ = is_finite(t) ? t : 0.0f;
    sky_clock_primed_ = true;
}

float Rules::get(VarId v) const {
    if (v < 0 || static_cast<std::size_t>(v) >= values_.size()) return 0.0f;
    return values_[static_cast<std::size_t>(v)];
}

void Rules::set(VarId v, float value) {
    if (v < 0 || static_cast<std::size_t>(v) >= values_.size()) return;
    write_raw(v, value);
    ++progress_serial_;
}

void Rules::set_output(VarId v, float value) { write_raw(v, value); }

// ====================================================================== triggers

void Rules::update_triggers(float dt, const float* builtins, RuleHost& host) {
    if (chapter_ == nullptr) return;
    const Chapter& c = *chapter_;
    const float step = is_finite(dt) && dt > 0.0f ? dt : 0.0f;
    for (std::size_t i = 0; i < c.triggers.size() && i < triggers_.size(); ++i) {
        const TriggerSpec& spec = c.triggers[i];
        TriggerState& st = triggers_[i];
        const bool now = truthy(eval(spec.when, builtins, &host));
        if (!now) {
            st.true_for = 0.0f;
            st.was_true = false;
            if (spec.rearm) st.armed = true;
            continue;
        }
        st.true_for = st.was_true ? st.true_for + step : 0.0f;
        st.was_true = true;
        if (!st.armed || st.true_for + 1e-6f < spec.delay) continue;
        st.armed = false;
        ++st.fired;
        ++progress_serial_;
        start_list(spec.on_fire, EntityRef{EntityKind::Trigger, static_cast<Index>(i)});
    }
}

// ====================================================================== interactables and hints

bool Rules::interactable_available(Index i, const float* builtins, const WorldQuery* world) const {
    if (chapter_ == nullptr || i < 0 || static_cast<std::size_t>(i) >= chapter_->interactables.size()) return false;
    const InteractableSpec& s = chapter_->interactables[static_cast<std::size_t>(i)];
    if (s.once && interactables_[static_cast<std::size_t>(i)].used > 0) return false;
    return s.avail_if == no_expr || truthy(eval(s.avail_if, builtins, world));
}

bool Rules::interactable_satisfied(Index i, Index held_item, const float* builtins, const WorldQuery* world) const {
    if (chapter_ == nullptr || i < 0 || static_cast<std::size_t>(i) >= chapter_->interactables.size()) return false;
    const InteractableSpec& s = chapter_->interactables[static_cast<std::size_t>(i)];
    if (s.needs == no_index) return true;
    if (held_item != s.needs) return false;
    return s.needs_if == no_expr || truthy(eval(s.needs_if, builtins, world));
}

bool Rules::use_interactable(Index i, bool hold, bool satisfied, RuleHost& host) {
    (void)host;
    if (chapter_ == nullptr || i < 0 || static_cast<std::size_t>(i) >= chapter_->interactables.size()) return false;
    const InteractableSpec& s = chapter_->interactables[static_cast<std::size_t>(i)];
    const EntityRef origin{EntityKind::Interactable, i};
    if (!satisfied) {
        if (s.on_missing != no_list) start_list(s.on_missing, origin);
        return false;
    }
    if (s.once && interactables_[static_cast<std::size_t>(i)].used > 0) return false;
    ++interactables_[static_cast<std::size_t>(i)].used;
    ++progress_serial_;
    const ListId list = (hold && s.on_hold != no_list) ? s.on_hold : s.on_use;
    if (list != no_list) start_list(list, origin);
    return true;
}

EntityRef Rules::hint_target(const float* builtins, const WorldQuery* world) const {
    if (!is_none(hint_override_)) return hint_override_;
    if (chapter_ == nullptr) return EntityRef{};
    for (const HintSpec& h : chapter_->hints) {
        if (h.when == no_expr || truthy(eval(h.when, builtins, world))) return h.target;
    }
    return EntityRef{};
}

void Rules::set_hint_override(EntityRef target) { hint_override_ = target; }
void Rules::clear_hint_override() { hint_override_ = EntityRef{}; }

std::int32_t Rules::trigger_fired(Index trigger) const {
    if (trigger < 0 || static_cast<std::size_t>(trigger) >= triggers_.size()) return 0;
    return triggers_[static_cast<std::size_t>(trigger)].fired;
}

std::int32_t Rules::interactable_used(Index i) const {
    if (i < 0 || static_cast<std::size_t>(i) >= interactables_.size()) return 0;
    return interactables_[static_cast<std::size_t>(i)].used;
}

bool Rules::script_done(Index script) const {
    if (script < 0 || static_cast<std::size_t>(script) >= scripts_done_.size()) return false;
    return scripts_done_[static_cast<std::size_t>(script)] != 0;
}

// ====================================================================== fibers

std::int32_t Rules::new_fiber(ListId list, EntityRef origin, std::int32_t parent) {
    for (std::int32_t i = 0; i < static_cast<std::int32_t>(fibers_.size()); ++i) {
        Fiber& f = fibers_[static_cast<std::size_t>(i)];
        if (f.active) continue;
        f = Fiber{};
        f.active = true;
        f.list = list;
        f.parent = parent;
        f.origin = origin;
        order_.push_back(i);
        return i;
    }
    if (!pool_full_logged_ && log_ != nullptr) {
        log_->warn("rules: more than 64 action lists at once (a script that runs itself?); further lists are dropped");
    }
    pool_full_logged_ = true;
    return -1;
}

bool Rules::start_list(ListId list, EntityRef origin) {
    if (chapter_ == nullptr || list < 0 || static_cast<std::size_t>(list) >= chapter_->lists.size()) return false;
    return new_fiber(list, origin, -1) >= 0;
}

bool Rules::run_script(Index script) {
    if (chapter_ == nullptr || script < 0 || static_cast<std::size_t>(script) >= chapter_->scripts.size()) return false;
    const std::int32_t f = new_fiber(chapter_->scripts[static_cast<std::size_t>(script)], EntityRef{EntityKind::Script, script}, -1);
    if (f < 0) return false;
    fibers_[static_cast<std::size_t>(f)].script_root = true;
    return true;
}

bool Rules::is_running(EntityRef origin) const {
    for (std::int32_t i : order_) {
        const Fiber& f = fibers_[static_cast<std::size_t>(i)];
        if (f.active && f.origin == origin) return true;
    }
    return false;
}

void Rules::finish_fiber(std::int32_t fi) {
    Fiber& f = fibers_[static_cast<std::size_t>(fi)];
    if (!f.active) return;
    if (f.script_root && f.origin.kind == EntityKind::Script && f.origin.index >= 0 &&
        static_cast<std::size_t>(f.origin.index) < scripts_done_.size()) {
        scripts_done_[static_cast<std::size_t>(f.origin.index)] = 1;
    }
    const std::int32_t parent = f.parent;
    f.active = false;
    if (parent >= 0) {
        Fiber& p = fibers_[static_cast<std::size_t>(parent)];
        if (p.active && p.pending_children > 0) --p.pending_children;
    }
}

void Rules::cancel_fiber(std::int32_t fi, RuleHost& host) {
    Fiber& f = fibers_[static_cast<std::size_t>(fi)];
    if (!f.active) return;
    for (std::int32_t k : order_) {
        if (fibers_[static_cast<std::size_t>(k)].active && fibers_[static_cast<std::size_t>(k)].parent == fi) cancel_fiber(k, host);
    }
    if (f.block == FiberBlock::Task && f.task != 0) host.cancel_task(f.task);
    const std::int32_t parent = f.parent;
    f.active = false;  // a stopped script is not "done"
    if (parent >= 0) {
        Fiber& p = fibers_[static_cast<std::size_t>(parent)];
        if (p.active && p.pending_children > 0) --p.pending_children;
    }
}

void Rules::stop_all(RuleHost& host) {
    for (std::int32_t k : order_) {
        if (fibers_[static_cast<std::size_t>(k)].active && fibers_[static_cast<std::size_t>(k)].parent < 0) cancel_fiber(k, host);
    }
    for (std::int32_t k : order_) fibers_[static_cast<std::size_t>(k)].active = false;
    order_.clear();
}

void Rules::run_fibers(float dt, const float* builtins, RuleHost& host, Puzzles& puzzles) {
    if (chapter_ == nullptr) return;
    // Fibers created while this loop runs are appended and run in the same pass.
    for (std::size_t k = 0; k < order_.size(); ++k) {
        const std::int32_t fi = order_[k];
        if (fibers_[static_cast<std::size_t>(fi)].active) run_fiber(fi, dt, builtins, host, puzzles);
    }
    std::size_t w = 0;
    for (std::size_t k = 0; k < order_.size(); ++k) {
        if (fibers_[static_cast<std::size_t>(order_[k])].active) order_[w++] = order_[k];
    }
    order_.resize(w);
}

void Rules::run_fiber(std::int32_t fi, float dt, const float* builtins, RuleHost& host, Puzzles& puzzles) {
    const Chapter& c = *chapter_;
    const float step = is_finite(dt) && dt > 0.0f ? dt : 0.0f;
    // 1. Resolve what it is blocked on.
    {
        Fiber& f = fibers_[static_cast<std::size_t>(fi)];
        switch (f.block) {
            case FiberBlock::None: break;
            case FiberBlock::Wait:
                f.wait -= step;
                if (f.wait > 0.0f) return;
                break;
            case FiberBlock::Task:
                if (host.task_running(f.task)) return;
                f.task = 0;
                break;
            case FiberBlock::Children:
                if (f.pending_children > 0) return;
                break;
            case FiberBlock::Until:
                if (!truthy(eval(f.until, builtins, &host))) return;
                break;
            case FiberBlock::Tween: {
                f.tween_elapsed += step;
                const float k = f.tween_time > 0.0f ? clamp01(f.tween_elapsed / f.tween_time) : 1.0f;
                write_raw(f.tween_var, lerp(f.tween_from, f.tween_to, ease(f.tween_ease, k)));
                if (k < 1.0f) return;
                break;
            }
            case FiberBlock::Checkpoint: {
                // "waits for other lists, then saves": every other list must be idle (not in a
                // world task, a tween or a parallel block). Ancestors waiting on this one count as
                // idle. Gives up waiting after checkpoint_patience_s (logged).
                f.checkpoint_wait += step;
                bool others_busy = false;
                for (std::int32_t k : order_) {
                    if (k == fi) continue;
                    const Fiber& o = fibers_[static_cast<std::size_t>(k)];
                    if (!o.active) continue;
                    bool ancestor = false;
                    for (std::int32_t p = f.parent; p >= 0; p = fibers_[static_cast<std::size_t>(p)].parent) {
                        if (p == k) ancestor = true;
                    }
                    if (ancestor) continue;
                    if (o.block == FiberBlock::Task || o.block == FiberBlock::Tween || o.block == FiberBlock::Children) others_busy = true;
                }
                if (others_busy && f.checkpoint_wait < checkpoint_patience_s) return;
                if (others_busy && log_ != nullptr) log_->warn("rules: a checkpoint stopped waiting for other action lists");
                if (f.action >= 0) {
                    const std::uint32_t task = host.start_action(c.actions[static_cast<std::size_t>(f.action)]);
                    if (task != 0) {
                        f.block = FiberBlock::Task;
                        f.task = task;
                        return;
                    }
                }
                break;
            }
        }
        f.block = FiberBlock::None;
    }
    // 2. Run actions until one blocks or the list ends.
    for (;;) {
        Fiber& f = fibers_[static_cast<std::size_t>(fi)];
        if (!f.active) return;
        if (f.list < 0) {  // a detached async tween: it ends with its tween
            finish_fiber(fi);
            return;
        }
        const ActionList& l = c.lists[static_cast<std::size_t>(f.list)];
        if (f.pc >= l.count) {
            finish_fiber(fi);
            return;
        }
        const std::int32_t ai = l.first + f.pc;
        ++f.pc;
        if (!exec(fi, c.actions[static_cast<std::size_t>(ai)], ai, builtins, host, puzzles)) return;  // blocked
    }
}

// Executes one action; returns false when the fiber must wait (its block is set).
bool Rules::exec(std::int32_t fi, const Action& a, std::int32_t action_index, const float* builtins, RuleHost& host,
                 Puzzles& puzzles) {
    const Chapter& c = *chapter_;
    auto fiber = [&]() -> Fiber& { return fibers_[static_cast<std::size_t>(fi)]; };
    switch (a.kind) {
        case ActionKind::Wait:
            if (a.time <= 0.0f) return true;
            fiber().wait = a.time;
            fiber().block = FiberBlock::Wait;
            return false;
        case ActionKind::WaitUntil:
            if (a.value == no_expr || truthy(eval(a.value, builtins, &host))) return true;
            fiber().until = a.value;
            fiber().block = FiberBlock::Until;
            return false;
        case ActionKind::Parallel: {
            std::int32_t started = 0;
            for (std::int32_t i = 0; i < a.list_count; ++i) {
                const std::size_t ci = static_cast<std::size_t>(a.list_first + i);
                if (ci >= c.child_lists.size()) continue;
                const std::int32_t child = new_fiber(c.child_lists[ci], fiber().origin, fi);
                if (child >= 0) ++started;
            }
            if (started == 0) return true;
            fiber().pending_children += started;
            fiber().block = FiberBlock::Children;
            return false;
        }
        case ActionKind::Run: {
            const Index s = a.target.index;
            if (s < 0 || static_cast<std::size_t>(s) >= c.scripts.size()) return true;
            const std::int32_t child = new_fiber(c.scripts[static_cast<std::size_t>(s)], a.target, a.async ? -1 : fi);
            if (child < 0) return true;
            fibers_[static_cast<std::size_t>(child)].script_root = true;
            if (a.async) return true;
            fiber().pending_children += 1;
            fiber().block = FiberBlock::Children;
            return false;
        }
        case ActionKind::Stop: {
            for (std::size_t k = 0; k < order_.size(); ++k) {
                const std::int32_t o = order_[k];
                const Fiber& of = fibers_[static_cast<std::size_t>(o)];
                if (o != fi && of.active && of.script_root && of.origin == a.target) cancel_fiber(o, host);
            }
            return true;
        }
        case ActionKind::Set:
        case ActionKind::Add: {
            if (a.var < 0 || static_cast<std::size_t>(a.var) >= values_.size()) return true;
            const VarSpec& spec = c.vars[static_cast<std::size_t>(a.var)];
            float v = eval(a.value, builtins, &host);
            if (a.kind == ActionKind::Add) {
                v += values_[static_cast<std::size_t>(a.var)];
                if (a.f1 > 0.0f) v = mod_positive(v, a.f1);
            }
            if (spec.kind == VarKind::FlameLit) {
                // R10 semantics: 1 = kindle from the sky, 0 = put out. The world owns the value.
                Action w;
                w.kind = truthy(v) ? ActionKind::Kindle : ActionKind::Snuff;
                w.target = flame_of_var_[static_cast<std::size_t>(a.var)];
                w.mode = static_cast<std::uint8_t>(KindleFrom::Sky);
                w.line = a.line;
                w.col = a.col;
                host.start_action(w);
                return true;
            }
            set(a.var, v);
            return true;
        }
        case ActionKind::Reset: {
            if (a.var < 0 || static_cast<std::size_t>(a.var) >= values_.size()) return true;
            const VarSpec& spec = c.vars[static_cast<std::size_t>(a.var)];
            float v = a.value == no_expr ? spec.initial : eval(a.value, builtins, &host);
            if (spec.kind == VarKind::Integrator) v = clamp_of(v, spec.lo, spec.hi);
            write_raw(a.var, v);  // a retry is not progress
            return true;
        }
        case ActionKind::TweenVar: {
            if (a.var < 0 || static_cast<std::size_t>(a.var) >= values_.size()) return true;
            const float to = eval(a.value, builtins, &host);
            ++progress_serial_;
            if (a.time <= 0.0f) {
                write_raw(a.var, to);
                return true;
            }
            std::int32_t tf = fi;
            if (a.async) {
                tf = new_fiber(no_list, fiber().origin, -1);
                if (tf < 0) {
                    write_raw(a.var, to);
                    return true;
                }
            }
            Fiber& t = fibers_[static_cast<std::size_t>(tf)];
            t.tween_var = a.var;
            t.tween_from = values_[static_cast<std::size_t>(a.var)];
            t.tween_to = to;
            t.tween_time = a.time;
            t.tween_elapsed = 0.0f;
            t.tween_ease = a.ease;
            t.block = FiberBlock::Tween;
            return a.async;
        }
        case ActionKind::SeqPush:
            puzzles.seq_push(a.target.index, a.name, *this);
            ++progress_serial_;
            return true;
        case ActionKind::SeqReset:
            puzzles.seq_reset(a.target.index, *this);
            return true;
        case ActionKind::Hint:
            set_hint_override(a.target);
            return true;
        case ActionKind::HintClear:
            clear_hint_override();
            return true;
        case ActionKind::Checkpoint:
            fiber().block = FiberBlock::Checkpoint;
            fiber().checkpoint_wait = 0.0f;
            fiber().action = action_index;
            return false;
        default: {
            const std::uint32_t task = host.start_action(a);
            if (task == 0 || a.async) return true;
            fiber().task = task;
            fiber().block = FiberBlock::Task;
            return false;
        }
    }
}

// ====================================================================== save / load

void Rules::save(json::Value& out) const {
    out = json::Value::object();
    if (chapter_ == nullptr) return;
    const Chapter& c = *chapter_;
    json::Value vars = json::Value::object();
    for (std::size_t i = 0; i < c.vars.size() && i < values_.size(); ++i) {
        const VarSpec& s = c.vars[i];
        const bool keep = s.kind == VarKind::Plain || s.kind == VarKind::Integrator || (s.kind == VarKind::Computed && s.hold != 0);
        if (keep) vars.set(s.name, json::Value::number(static_cast<double>(values_[i])));
    }
    out.set("vars", vars);
    json::Value fired = json::Value::object();
    for (std::size_t i = 0; i < c.triggers.size() && i < triggers_.size(); ++i) {
        if (triggers_[i].fired > 0) fired.set(c.triggers[i].id, json::Value::number(static_cast<double>(triggers_[i].fired)));
    }
    out.set("fired", fired);
    json::Value used = json::Value::object();
    for (std::size_t i = 0; i < c.interactables.size() && i < interactables_.size(); ++i) {
        if (interactables_[i].used > 0) used.set(c.interactables[i].id, json::Value::number(static_cast<double>(interactables_[i].used)));
    }
    out.set("used", used);
    json::Value done = json::Value::array();
    for (std::size_t i = 0; i < c.script_names.size() && i < scripts_done_.size(); ++i) {
        if (scripts_done_[i] != 0) done.push(json::Value::string(c.script_names[i]));
    }
    out.set("scripts_done", done);
}

bool Rules::load(const json::Value& in, std::vector<std::string>& errors) {
    if (chapter_ == nullptr) {
        errors.push_back("rules: no chapter");
        return false;
    }
    const Chapter& c = *chapter_;
    if (!in.is_object()) {
        errors.push_back("snapshot: expected an object");
        return false;
    }
    reset_to_initial();
    bool ok = true;
    auto counts = [&](std::string_view key, auto&& apply) {
        const json::Value* obj = in.find(key);
        if (obj == nullptr) return;
        if (!obj->is_object()) {
            errors.push_back(cat({"snapshot.", key, ": expected an object"}));
            ok = false;
            return;
        }
        for (std::size_t i = 0; i < obj->size(); ++i) {
            const json::Member& m = obj->member(i);
            const double d = m.value.as_double(-1.0);
            if (!m.value.is_number() || !(d >= 0.0) || d > 1.0e9) {
                errors.push_back(cat({"snapshot.", key, ".", m.key, ": expected a count >= 0"}));
                ok = false;
                continue;
            }
            apply(m.key, static_cast<std::int32_t>(d));  // unknown ids are ignored (renamed data)
        }
    };
    if (const json::Value* vars = in.find("vars")) {
        if (!vars->is_object()) {
            errors.push_back("snapshot.vars: expected an object");
            ok = false;
        } else {
            for (std::size_t i = 0; i < vars->size(); ++i) {
                const json::Member& m = vars->member(i);
                const VarId v = find_var(c, m.key);
                if (v == no_var) continue;
                const VarSpec& s = c.vars[static_cast<std::size_t>(v)];
                if (!m.value.is_number() || !is_finite(m.value.as_float(0.0f))) {
                    errors.push_back(cat({"snapshot.vars.", m.key, ": expected a number"}));
                    ok = false;
                    continue;
                }
                float x = m.value.as_float(0.0f);
                if (s.kind == VarKind::Integrator) x = clamp_of(x, s.lo, s.hi);
                if (s.kind == VarKind::Plain || s.kind == VarKind::Integrator) {
                    values_[static_cast<std::size_t>(v)] = x;
                } else if (s.kind == VarKind::Computed && s.hold != 0) {
                    values_[static_cast<std::size_t>(v)] = x;
                    computed_primed_[static_cast<std::size_t>(v)] = 1;
                }
            }
        }
    }
    counts("fired", [&](std::string_view id, std::int32_t n) {
        const EntityRef e = find_entity(c, id);
        if (e.kind != EntityKind::Trigger) return;
        TriggerState& t = triggers_[static_cast<std::size_t>(e.index)];
        t.fired = n;
        // A fired trigger waits for its condition to go false before it can fire again (rearm),
        // or never fires again; a condition that is true right after the load is not an edge.
        t.armed = n == 0;
        t.was_true = n > 0;
    });
    counts("used", [&](std::string_view id, std::int32_t n) {
        const EntityRef e = find_entity(c, id);
        if (e.kind == EntityKind::Interactable) interactables_[static_cast<std::size_t>(e.index)].used = n;
    });
    if (const json::Value* done = in.find("scripts_done")) {
        if (!done->is_array()) {
            errors.push_back("snapshot.scripts_done: expected an array of script names");
            ok = false;
        } else {
            for (std::size_t i = 0; i < done->size(); ++i) {
                const EntityRef e = find_entity(c, done->at(i).as_string());
                if (e.kind == EntityKind::Script) scripts_done_[static_cast<std::size_t>(e.index)] = 1;
            }
        }
    }
    return ok;
}

}  // namespace st
