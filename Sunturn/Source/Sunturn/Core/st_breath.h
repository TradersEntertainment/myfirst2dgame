// st_breath.h - the breath (*tek nefes*): one unbroken run of touches, counted only to make her body and
// the place answer, never shown as a number.
// Owner: feel lab pass M, stage M-1 (docs/handoff/briefs/feel_lab_passM_breath.md). Design: docs/design/
// ACTION.md A7.1-A7.6, A7.10, A7.12 (and A2.6's "once per fixture per breath", A4.3). Tests: native/tests/
// test_breath.cpp (named by rule).
//
// How to use it (after the body and the strike, with that step's events, every 1/120 s that is not a
// hit-stop step; a hit-stop step does not call it, so every timer holds, A8.1):
//   BreathState breath; init_breath(breath);
//   step_body(...); step_strike(...);
//   step_breath(breath, body, body_events, strike_events, strike, body_tuning.p, feel.strike, breath_events);
//   feedback context links = breath.links (6.1's link bonus: this step's links counted)
//   her hands, a placement (E, a teleport): end_breath(..., BreathEnd::Hands / Placed, ...)
//
// Contract:
// - It reads the step's body events and phase (A7.1 the start, A7.4 the step and the roll, A7.5 the end) and
//   the step's strike events (A7.2 links: a contact on a port, iron, a bell, a sign, a right-hour lift, a plant
//   resolve; never a vault, a cap, a whiff or a wrong-hour pass).
// - It writes exactly two things outside its own state: BodyMotion::run_cap_bonus (A7.6, the body's present
//   cap + the growth, returned over breath_return_steps after the exhale) and, when a breath ends, the strike's
//   hitch memory (strike_end_breath: A2.6 "once per fixture per breath"). It writes no flame, no collision, no
//   trigger, no flag (A7.12, K7). Its link count is read by feedback (6.1's link bonus) and by drawing only.
// - The visited set is keyed by strike point (each point is its own thing: a post's port, bar, bracket and
//   crown are four), fixed capacity breath_max_visited (beyond it a new thing still links and is remembered as
//   long as there is room; the strip has far fewer points).
// - Deterministic; no allocation. Presentation fields (the ribbon, its hang) are in the state for drawing and are
//   not part of breath_digest.
//
// Portable C++17/20 (TECH_SPEC 4.1).
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>

#include "st_body.h"
#include "st_feel.h"
#include "st_math.h"
#include "st_strike.h"
#include "st_strike_events.h"

namespace st {

constexpr std::int32_t breath_max_visited = 64;
constexpr std::int32_t breath_max_events = 8;

enum class BreathEventKind : std::uint8_t {
    Start,    // her feet left standable ground with no breath alive (A7.1)
    Link,     // a different thing connected (A7.2); links = the count with it
    Repeat,   // the same thing again (A7.3): no link
    Answer,   // the place answers (A7.7): links is 4, 8, 12, 16 ... (each once)
    Kept,     // a landing (or a roll, or a mantle) was bridged: she left the ground again in time (A7.4)
    End,      // the exhale (A7.5); links = the breath's count; why = BreathEnd
};

enum class BreathEnd : std::uint8_t { None, Landed, Hands, Placed, VoidCut };

struct BreathEvent {
    BreathEventKind kind = BreathEventKind::Start;
    std::uint32_t step = 0;        // the body step it happened on
    std::int32_t links = 0;
    std::int32_t point = -1;       // Link / Repeat: the strike point
    BreathEnd why = BreathEnd::None;
    Vec2 at;                       // Link / Repeat: where; others: her feet
};

struct BreathEvents {
    std::array<BreathEvent, breath_max_events> items = {};
    std::int32_t count = 0;
    std::int32_t dropped = 0;
    void clear() { count = 0; dropped = 0; }
    void push(const BreathEvent& e) {
        if (count < breath_max_events) {
            items[static_cast<std::size_t>(count)] = e;
            ++count;
        } else {
            ++dropped;
        }
    }
};

struct BreathState {
    // --- the rule state (breath_digest) ---
    bool alive = false;
    std::int32_t links = 0;
    std::int32_t visited_count = 0;
    std::array<std::int32_t, breath_max_visited> visited = {};
    bool on_ground = true;          // her phase last step: standable (Grounded, Roll, Mantle) or not
    bool stretch_linked = false;    // the airborne stretch under way (or the one that just landed) added a link
    bool window = false;            // grounded after a linked stretch (or after a roll / mantle): A7.4's step counts
    std::uint32_t window_from = 0;  // the step the window counts from (the landing; the roll's or mantle's end)
    std::int32_t window_steps = 0;  // its length: breath_step_steps after a landing, breath_roll_keep_steps after a roll
    bool holding = false;           // in a roll or a mantle that keeps the breath (A7.4)
    bool vaulting = false;          // a vault began inside the window: the breath waits for its flight (A4.3)
    std::uint32_t started = 0;      // the step the breath began
    std::int32_t answered = 0;      // the last answered multiple (A7.7: each once)
    // A7.6 the run cap's growth and its return
    float cap_bonus = 0.0f;         // what BodyMotion::run_cap_bonus gets
    float return_from = 0.0f;
    std::int32_t return_left = 0;   // steps of the return still to run
    // --- presentation (drawing only; not in breath_digest) ---
    float ribbon = 0.0f;            // m: the ember ribbon's length (A7.6: per link, capped)
    std::int32_t ribbon_hang = 0;   // steps the exhaled ribbon still hangs (A7.6: 0.6 s)
    std::int32_t breaths = 0;       // breaths ended (with any links)
    std::int32_t last_links = 0;    // the last ended breath's count
};

void init_breath(BreathState& s);
bool breath_visited(const BreathState& s, std::int32_t point);
// A7.2: whether a strike event is a connect that can add a link (its thing: event.point).
bool breath_event_links(const StrikeEvent& e);
// A7.6 presentation: the ribbon's length for a count.
float breath_ribbon_length(const FeelStrike& p, std::int32_t links);

// One step (not a hit-stop step). Clears `out`.
void step_breath(BreathState& s, BodyMotion& body, const BodyEvents& body_events, const StrikeEvents& strike_events,
                 StrikeState& strike, const FeelBody& bp, const FeelStrike& p, BreathEvents& out);
// A7.5 her hands, a placement: ends a breath now (no-op when none is alive). Appends to `out` (does not clear).
void end_breath(BreathState& s, BodyMotion& body, StrikeState& strike, const FeelStrike& p, BreathEnd why,
                std::uint32_t step, BreathEvents& out);
// The rework (REWORK 15.11): a link from outside the strike - an airborne hit on a foe or a pogo bounce, which st_combat
// marks (CombatEvent::links_breath, breath_key). Called after step_breath on the same step. `key` is the thing's key
// (st::combat_breath_key: apart from strike points (>= 0) and karaltilar (-2 - index)), so A7.3 holds: the same thing
// again in one breath is a Repeat. It links only while a breath is alive and `airborne` (grounded combo hits are never
// links). Appends to `out` (does not clear); the run cap (A7.6), the answer (A7.7) and the ribbon follow as in
// step_breath. Never called in a chapter whose combat switch is off.
void breath_link_external(BreathState& s, BodyMotion& body, std::int32_t key, Vec2 at, bool airborne, const FeelBody& bp,
                          const FeelStrike& p, BreathEvents& out);

std::string_view breath_event_name(BreathEventKind k);
std::string_view breath_end_name(BreathEnd e);
// One line per step: <alive> <links> <window> <cap bits> [<event>:<links>:<point> ...]
void append_breath_trace(std::string& out, const BreathState& s, const BreathEvents& ev);
// FNV-1a 64 over the rule state (floats as bit patterns); presentation fields left out.
std::uint64_t breath_digest(const BreathState& s);

}  // namespace st
