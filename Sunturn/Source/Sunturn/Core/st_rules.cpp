// st_rules.cpp - Owner: M1. STUB (ARCH): safe defaults only.
#include "st_rules.h"

#include <cstdint>
#include <cstddef>
#include <string>
#include <vector>

#include "st_puzzle.h"

namespace st {

void Rules::init(const Chapter& chapter, Log& log) {
    chapter_ = &chapter;
    log_ = &log;
    reset_to_initial();
}

void Rules::reset_to_initial() {
    values_.clear();
    if (chapter_ == nullptr) return;
    for (const VarSpec& v : chapter_->vars) values_.push_back(v.initial);
    triggers_.assign(chapter_->triggers.size(), TriggerState{});
    interactables_.assign(chapter_->interactables.size(), InteractableState{});
    scripts_done_.assign(chapter_->scripts.size(), 0);
    fibers_.assign(64, Fiber{});
}

void Rules::update_variables(float, const float*, const WorldQuery*) {}
void Rules::update_triggers(float, const float*, RuleHost&) {}
void Rules::run_fibers(float, const float*, RuleHost&, Puzzles&) {}
bool Rules::interactable_available(Index, const float*, const WorldQuery*) const { return false; }
bool Rules::interactable_satisfied(Index, Index, const float*, const WorldQuery*) const { return false; }
bool Rules::use_interactable(Index, bool, bool, RuleHost&) { return false; }
void Rules::start_list(ListId, EntityRef) {}
void Rules::stop_all(RuleHost&) {}
bool Rules::is_running(EntityRef) const { return false; }

float Rules::get(VarId v) const {
    if (v < 0 || static_cast<std::size_t>(v) >= values_.size()) return 0.0f;
    return values_[static_cast<std::size_t>(v)];
}
void Rules::set(VarId v, float value) {
    if (v < 0 || static_cast<std::size_t>(v) >= values_.size()) return;
    values_[static_cast<std::size_t>(v)] = value;
    ++progress_serial_;
}
void Rules::set_output(VarId v, float value) {
    if (v < 0 || static_cast<std::size_t>(v) >= values_.size()) return;
    values_[static_cast<std::size_t>(v)] = value;
}
std::int32_t Rules::trigger_fired(Index) const { return 0; }
std::int32_t Rules::interactable_used(Index) const { return 0; }
bool Rules::script_done(Index) const { return false; }
EntityRef Rules::hint_target(const float*, const WorldQuery*) const { return hint_override_; }
void Rules::set_hint_override(EntityRef target) { hint_override_ = target; }
void Rules::clear_hint_override() { hint_override_ = EntityRef{}; }
void Rules::reset_sky_clock(float t) {
    sky_clock_t_ = t;
    sky_clock_primed_ = true;
}
void Rules::save(json::Value& out) const { out = json::Value::object(); }
bool Rules::load(const json::Value&, std::vector<std::string>& errors) {
    errors.push_back("rules load not implemented yet (M1 stub)");
    return false;
}

}  // namespace st
