// st_rules.h - runtime rules: variable table, computed variables, integrators, triggers,
// interactable bookkeeping, hints and the action runner (which is also the cutscene system).
// Owner: M1.
//
// Division of labour (see CORE_ARCHITECTURE.md "Rules and the world"):
//  - Rules executes flow and variable actions itself: wait, wait_until, parallel, run, stop,
//    set, add, tween_var, seq_push, seq_reset (forwarded to Puzzles).
//  - Every other action is forwarded to the RuleHost (the world, M3), which starts it and
//    returns a task handle; the runner blocks on the handle unless the action is async.
//    Hour-light: kindle, snuff, flame_reach, time_unlock and notebook go to the host; reset is a
//    variable action (rules); set / add on a FlameLit variable (lokum.flame, <flame>.lit) is
//    forwarded to the host as a kindle-from-sky (value != 0) or snuff (value 0) Action.
//  - Expressions query the world through the same host (WorldQuery).
#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "st_chapter.h"
#include "st_expr.h"
#include "st_json.h"
#include "st_log.h"
#include "st_types.h"

namespace st {

class Puzzles;

// Implemented by the world (M3).
class RuleHost : public WorldQuery {
public:
    // Starts a world action. Returns 0 when it completed immediately, otherwise a non-zero
    // task handle that stays "running" until the action finishes.
    virtual std::uint32_t start_action(const Action& a) = 0;
    virtual bool task_running(std::uint32_t task) const = 0;
    // Called when a script is stopped while it waits on a task (stop action, chapter unload).
    virtual void cancel_task(std::uint32_t task) = 0;
};

struct TriggerState {
    bool armed = true;          // can fire on the next rising edge
    bool was_true = false;
    float true_for = 0.0f;      // seconds the condition has been continuously true
    std::int32_t fired = 0;
};

struct InteractableState {
    std::int32_t used = 0;
};

// Why a fiber is not running its next action (Fiber::block).
enum class FiberBlock : std::uint8_t { None, Wait, Task, Children, Until, Tween, Checkpoint };

// One running action list ("fiber"). Fibers form a tree through parallel and run actions.
// Fibers run in creation order (deterministic); a fiber started during run_fibers runs its
// first actions in the same sub-step.
struct Fiber {
    ListId list = no_list;
    std::int32_t pc = 0;            // next action index within the list
    float wait = 0.0f;              // remaining wait time (s)
    std::uint32_t task = 0;         // host task being waited on (0 = none)
    std::int32_t parent = -1;       // fiber that waits for this one (parallel), -1 = root
    std::int32_t pending_children = 0;
    std::int32_t tween_var = no_var;  // active tween_var target
    float tween_from = 0.0f;
    float tween_to = 0.0f;
    float tween_time = 0.0f;
    float tween_elapsed = 0.0f;
    Ease tween_ease = Ease::Linear;
    EntityRef origin;               // trigger / interactable / script that started it (done())
    bool active = false;
    FiberBlock block = FiberBlock::None;
    ExprId until = no_expr;         // wait_until condition while block == Until
    bool script_root = false;       // the fiber of a run script: its end marks the script done
    float checkpoint_wait = 0.0f;   // seconds a checkpoint has waited for other lists
    std::int32_t action = -1;       // index into Chapter::actions of the blocking action (checkpoint)
};

class Rules {
public:
    // Builds the variable table from the chapter (declared, automatic and output variables).
    // The builtins arrays passed to the per-step calls hold Builtin::Count floats owned by the
    // World and refreshed at the start of each step.
    void init(const Chapter& chapter, Log& log);
    void reset_to_initial();

    // ---- per sub-step, in this order (Game calls them) ----
    // 1. computed variables (topological order) and integrators (rate * dt, clamped)
    void update_variables(float dt, const float* builtins, const WorldQuery* world);
    // 2. triggers: rising edges start their action lists
    void update_triggers(float dt, const float* builtins, RuleHost& host);
    // 3. advance all fibers
    void run_fibers(float dt, const float* builtins, RuleHost& host, Puzzles& puzzles);

    // ---- interactables (focus selection happens in the world; rules decide and execute) ----
    // Available = once-not-yet-used AND avail_if true. Holding conditions are separate so the
    // prompt can show the needed item.
    bool interactable_available(Index i, const float* builtins, const WorldQuery* world) const;
    // Whether the current held item satisfies needs / needs_if.
    bool interactable_satisfied(Index i, Index held_item, const float* builtins, const WorldQuery* world) const;
    // Executes "do" (or "do_hold" when hold is true and the interactable has one, or
    // "do_missing" when unsatisfied). Returns true when the interactable was USED (satisfied:
    // counted, "do"/"do_hold" started, progress marked); false when unsatisfied ("do_missing"
    // runs if there is one) or unavailable. Consuming the item is the world's job: check
    // InteractableSpec::keep after this returns true.
    bool use_interactable(Index i, bool hold, bool satisfied, RuleHost& host);

    // Starts a named or anonymous list (scripts, ride ends, portal "do", slot do_put, flame
    // do_lit / do_refused / do_snuffed ...). Returns false when the list is empty / invalid or
    // the fiber pool (64) is full (logged once).
    bool start_list(ListId list, EntityRef origin);
    // Starts a script by index (the run action with async: true does the same).
    bool run_script(Index script);
    void stop_all(RuleHost& host);
    bool is_running(EntityRef origin) const;

    // ---- variables ----
    float get(VarId v) const;
    void set(VarId v, float value);        // plain variables only; marks progress
    const std::vector<float>& values() const { return values_; }
    std::int32_t var_count() const { return static_cast<std::int32_t>(values_.size()); }
    // Writes evaluator outputs (Puzzles) without marking progress.
    void set_output(VarId v, float value);

    // ---- queries used by WorldQuery::Done / Times ----
    std::int32_t trigger_fired(Index trigger) const;
    std::int32_t active_fibers() const { return static_cast<std::int32_t>(order_.size()); }
    std::int32_t interactable_used(Index i) const;
    bool script_done(Index script) const;

    // ---- hints ----
    // Entity the current hint points at (hint action override first, then the hints list).
    EntityRef hint_target(const float* builtins, const WorldQuery* world) const;
    void set_hint_override(EntityRef target);
    void clear_hint_override();
    // Increments whenever the player made progress (var set by an action, trigger fired,
    // interactable used). The companion's 45 s hint timer resets on change.
    std::uint32_t progress_serial() const { return progress_serial_; }

    // ---- sky-forward integrators (R6.7, CORE_DELTA 1.8) ----
    // Integrators "per": "sky_forward" advance by rate * max(0, t - t_prev) (hours) while their
    // "while" holds; update_variables reads t from builtins[Builtin::T]. The world calls this
    // after any jump of t that is not the sky being turned (chapter start, checkpoint restore),
    // so that the jump never counts. hour_to cutscenes and the astrolabe DO count.
    void reset_sky_clock(float t);

    // ---- save / checkpoint ----
    void save(json::Value& out) const;
    bool load(const json::Value& in, std::vector<std::string>& errors);

private:
    const Chapter* chapter_ = nullptr;
    Log* log_ = nullptr;
    std::vector<float> values_;
    std::vector<TriggerState> triggers_;
    std::vector<InteractableState> interactables_;
    std::vector<std::uint8_t> scripts_done_;
    std::vector<Fiber> fibers_;           // fixed capacity (64); no growth in steady state
    EntityRef hint_override_;
    std::uint32_t progress_serial_ = 0;
    float sky_clock_t_ = 0.0f;            // t at the previous update_variables (sky_forward)
    bool sky_clock_primed_ = false;
    std::vector<std::int32_t> order_;     // active fiber slots in creation order
    std::vector<std::uint8_t> computed_primed_;  // per var: a hold computed has a value
    std::vector<EntityRef> flame_of_var_; // per var: the flame a FlameLit variable belongs to
    bool pool_full_logged_ = false;

    std::int32_t new_fiber(ListId list, EntityRef origin, std::int32_t parent);
    void finish_fiber(std::int32_t f);
    void cancel_fiber(std::int32_t f, RuleHost& host);
    void run_fiber(std::int32_t f, float dt, const float* builtins, RuleHost& host, Puzzles& puzzles);
    bool exec(std::int32_t f, const Action& a, std::int32_t action_index, const float* builtins, RuleHost& host,
              Puzzles& puzzles);
    float eval(ExprId e, const float* builtins, const WorldQuery* world) const;
    void write_raw(VarId v, float value);
};

}  // namespace st
