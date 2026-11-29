// st_strike.h - the strike and the plant: the lamplighter's pole swept at lamps, bells and iron,
// planted on iron to spring, capped, and held capped to put a lamp out.
// Owner: feel lab phase B, core engineer 1 (docs/handoff/briefs/feel_lab.md "Phase B"), shared with the
// core team. Design: docs/design/ACTION.md 2.2, 2.5, 2.6, A2, A3, A6, A9, A10.3; MECHANIC R1.4, R2, R10.
// Tests: native/tests/test_strike.cpp (named by rule). Events: st_strike_events.h (st_feedback reads them).
//
// How to use it (after the body, with the same input, every 1/120 s):
//   StrikeWorld world;  add_lamp_post(world, ...), add_bollard(...), ... or parse_strike_point per asset
//   StrikeState strike; init_strike(strike, world);
//   step_body(body, in, body_tuning, collision, body_events);
//   step_strike(strike, body, in, body_tuning, feel.strike, world, body_events, strike_events);
//   a hit-stop step (A8): hold_body(body, in, t); hold_strike(strike, in);   (nothing advances)
//
// Contract:
// - The strike reads the body's strike buffer (pressed within strike_buffer_steps; A1.4's arc lock and
//   the buffer through landing recovery and hit-stop are the body's) and the input's down / cap.
// - It writes to the body only through launch_body (the plant's spring, A3.4; the vault's flight, A4), the
//   hitch (vy, A2.6), the 85 % run cap of a grounded sweep and, during a vault's plant and pivot, her kept
//   forward speed (pass M). strike_filter_input holds a jump pressed during a vault (A4.2). It writes the lamps' flames (R2, R1.4) and the pole's.
// - It never touches collision: strike points never collide with Lale (A1.3, A9.4). It never reads a
//   grade, a link or a breath into a rule and feeds no trigger (A7.12, A9.9).
// - Deterministic; no allocation in step_strike / hold_strike once init_strike sized the state for the
//   world (a world whose point count changed is re-sized on the next step, which allocates once).
// - Scene space S: metres, +X right, +Y up, one play plane. Angles: degrees of the facing horizontal,
//   + up, measured at the shoulder (FeelStrike::shoulder_height above the feet).
//
// Portable C++17/20 (TECH_SPEC 4.1).
#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "st_body.h"
#include "st_feel.h"
#include "st_math.h"
#include "st_strike_events.h"

namespace st {

namespace json {
class Value;
class Diag;
}  // namespace json

// ---------------------------------------------------------------------------------------------
// A9 strike points: authored per asset
// ---------------------------------------------------------------------------------------------

// A9.1 kinds. Sign: a swinging sign's iron (chosen in the iron category, A2.2; it swings when struck).
// Hook and Socket are never sweep targets (A5, A12: later phases).
enum class StrikeKind : std::uint8_t { Port, Iron, Bell, Hook, Socket, Sign };

// A9.1: strike: {kind, sweep, plant, note, material, polish} plus where it is.
struct StrikePoint {
    std::string id;                 // "post_1.port" (for logs and records)
    StrikeKind kind = StrikeKind::Iron;
    Vec2 at;                        // the point; for plantable iron its top centre
    float half_width = 0.05f;       // m: the iron's half extent sideways (the plant capsule finds it within
                                    // plant_half_width + this)
    bool sweep = true;              // a sweep may choose it (A2.2: false = plant-only, never a candidate)
    bool plant = false;             // a plant may latch it (A3); never standable (2.6)
    bool polish = true;             // A9.2: carries a polished patch ...
    float patch = 0.12f;            // ... of this size (m), at least FeelStrike::polish_min
    std::string note;               // the iron phrase note it plays (A7.8; phase C)
    std::string material;           // "iron", "brass", "glass" (sound)
    std::int32_t lamp = -1;         // Port: index into StrikeWorld::lamps
    std::int32_t asset = -1;        // the placed asset it belongs to (a lamp post knows its four points)
    bool present = true;            // A9.5 routine fixtures: whether the state its local hour gives has it
                                    // (written by the caller from settled sources, A9.6)
    bool bird = false;              // A10.7: a bird sits on it; not a target until the bird has gone
};

// A lamp's flame (R1, R2 subset). kindled: the step it was kindled (larger = younger, R2.2); lamps lit
// before play carry the order they were lit in (0, 1, 2 ...), all below any step of play.
struct StrikeLamp {
    std::string id;
    Vec2 flame;                     // the flame point (put-out distance; the port point is the strike target)
    bool lit = false;
    std::int32_t hour_min = -1;     // its hour in minutes 0..1439 while lit
    std::uint32_t kindled = 0;
    bool fixed = false;             // R1.6: never takes another hour (grandfather's lantern before lamps_ok)
    bool lokum = false;             // Lokum's candle: put out by the held cap (2.2), never a sweep target
    std::int32_t takes_from_min = -1;  // A6 "refused" (catch_if / light_by): it takes only hours in
    std::int32_t takes_to_min = -1;    // [from, to) minutes, wrapping at midnight; -1 = any hour
};

// The pole's flame (2.4, A6). Capped = unlit. kindled as for lamps.
struct PoleFlame {
    bool lit = false;
    std::int32_t hour_min = -1;
    std::uint32_t kindled = 0;
};

// A10 the living (a pigeon, a cat, a person, Lokum): never struck; inside the arc / capsule + margin
// she gathers the pole (A10.3).
struct StrikeLiving {
    std::string id;
    Vec2 at;                        // its centre
    float radius = 0.15f;           // m
    bool present = true;
};

// A11 a karaltı, as far as the strike sees it: chosen first (A2.2) when its head is in the arc; never
// once calmed (A11.9). Its answer (the lift, the wrong hour) is phase D's; the strike reports which.
struct StrikeKaralti {
    std::string id;
    Vec2 head;
    bool present = true;
    bool calmed = false;
    std::int32_t right_from_min = -1;  // its right hour band [from, to) in minutes (A11.1); -1 = none
    std::int32_t right_to_min = -1;
};

// A10.6: no strike point within window_clear of an occupied window's anchor (checked, not enforced).
struct StrikeWindow {
    std::string id;
    Vec2 anchor;
    bool occupied = true;
};

struct StrikeWorld {
    std::vector<StrikePoint> points;
    std::vector<StrikeLamp> lamps;
    std::vector<StrikeLiving> living;
    std::vector<StrikeKaralti> karaltilar;
    std::vector<StrikeWindow> windows;
};

// 2.6 the lamp post as the unit of level design, at x on ground y: bar 1.4 (plant only), port 2.2,
// crown 2.6 (plant only), sign bracket 2.1 at x + bracket_dx (plant only); every point polished.
// Appends the lamp (its flame at the port) and four points (two on a plain post); returns the lamp's index.
struct LampPostShape {
    float bar = 1.4f;
    float port = 2.2f;
    float crown = 2.6f;
    float bracket = 2.1f;
    float bracket_dx = 0.45f;       // [lab] the bracket's arm, toward +x
    // [lab] a plain post (no brass crown, no sign arm: bar and port only). Level design uses it to keep a
    // perfect-only reward out of the ordinary bar -> bracket -> crown staircase (feel lab finding 25).
    bool has_crown = true;
    bool has_bracket = true;
};
LampPostShape plain_lamp_post();
std::int32_t add_lamp_post(StrikeWorld& w, std::string_view id, float x, float ground_y, const StrikeLamp& lamp,
                           const LampPostShape& shape = LampPostShape{});
// A bollard (2.6: 0.6 m; iron, sweepable and plantable). Returns the point index.
std::int32_t add_bollard(StrikeWorld& w, std::string_view id, float x, float ground_y, float height = 0.6f);
// A hanging bell (sweep only) and a swinging sign's iron (sweep only). Return the point index.
std::int32_t add_bell(StrikeWorld& w, std::string_view id, Vec2 at);
std::int32_t add_sign(StrikeWorld& w, std::string_view id, Vec2 at);

// Reads one A9.1 point: {"id": "..", "kind": "port"|"iron"|"bell"|"hook"|"socket"|"sign", "at": [x, y],
// "sweep": bool, "plant": bool, "polish": bool, "patch": m, "half_width": m, "note": "..",
// "material": "..", "lamp": index}. kind and at are required; the others default as StrikePoint.
// Unknown keys are errors. `offset` is added to "at" (an asset placed in the world).
bool parse_strike_point(const json::Value& v, Vec2 offset, StrikePoint& out, json::Diag& diag);

// Lists what breaks A9.2 / A10.6 / the data: a polished patch below polish_min, an unpolished point, a
// point within window_clear of an occupied window, a port without a lamp, a lamp index out of range,
// a plant-only bar standing in for a port. Returns the count; appends one message each.
std::int32_t check_strike_world(const StrikeWorld& w, const FeelStrike& p, std::vector<std::string>& messages);

// ---------------------------------------------------------------------------------------------
// The geometry and the choice (A2), as pure functions (the step uses them; tests and tools too)
// ---------------------------------------------------------------------------------------------

struct SweepArc {
    Vec2 shoulder;                  // the arc's centre (feet + shoulder_height)
    float radius = 0.0f;
    float lo_deg = 0.0f;            // of the facing horizontal, + up
    float hi_deg = 0.0f;
    float centre_deg = 0.0f;        // the centre used for choosing (A2.2; 2.5's falling centre in the air)
    std::int32_t facing = 1;
    bool air = false;
};

// Deterministic angles for the rules. The arc tests, the choice's score, the check-swing distance and the
// whiff point decide gameplay and are written into the records as exact bits, so they must not depend on a
// C library's last-bit rounding (glibc here, MSVC's CRT on the owner's PC). These use only +, -, *, / and
// std::floor in a fixed order (no std::atan2 / std::sin / std::cos; the same reason st_body has no std::pow).
// Absolute error below 2e-5 degrees for det_atan2_deg and below 1e-6 for each component of det_dir_from_deg;
// their bits are pinned in test_strike.cpp (strike_det_trig_bits_pinned).
// det_atan2_deg: the angle of (x, y) in degrees, (-180, 180]; 0 for (0, 0).
float det_atan2_deg(float y, float x);
// det_dir_from_deg: (cos, sin) of an angle in degrees.
Vec2 det_dir_from_deg(float deg);

// The ground or air arc (2.5) for feet at `feet`, facing +1 / -1, airborne or not, with vertical speed vy.
SweepArc make_sweep_arc(Vec2 feet, std::int32_t facing, bool air, float vy, const FeelStrike& p);
// The angle of p seen from the shoulder in the arc's facing frame (degrees, + up, (-180, 180]).
float arc_angle_deg(const SweepArc& a, Vec2 p);
bool point_in_arc(const SweepArc& a, Vec2 p);
// Distance from p to the swept sector (0 inside it).
float distance_to_arc(const SweepArc& a, Vec2 p);

// The plant capsule (A3.1): straight down from the feet to plant_depth below them, plant_half_width
// sideways. The index of the plantable iron it finds (the highest top; then the nearest), or -1.
std::int32_t find_plant_iron(const StrikeWorld& w, Vec2 feet, const FeelStrike& p);
// Distance from p to the capsule (0 inside it).
float distance_to_capsule(Vec2 feet, Vec2 pt, const FeelStrike& p);

// A6 the meeting grammar (R2): what a pole meeting a lamp would do, without doing it.
enum class MeetingKind : std::uint8_t {
    PoleGives,          // lit pole, unlit or older lit lamp: the lamp takes the pole's hour
    PoleTakes,          // capped pole, lit lamp: the pole takes (a copy)
    PoleTakesFromYounger,  // lit pole, younger lit lamp: the lamp gives, the pole takes
    Nothing,            // unlit and unlit (a dry tock), or a lit pole at a fixed flame (it takes from no one)
    Refused,            // the lamp would take an hour it does not take (catch_if / light_by)
};
MeetingKind preview_meeting(const PoleFlame& pole, const StrikeLamp& lamp);
// Whether that meeting would change a lit flame's hour (A2.3's "overwrite"): a lit lamp whose hour the
// pole replaces (lamp_overwrite) or a lit pole whose hour a younger lamp replaces (pole_overwrite).
bool meeting_overwrites_lamp(const PoleFlame& pole, const StrikeLamp& lamp);
bool meeting_overwrites_pole(const PoleFlame& pole, const StrikeLamp& lamp);

// The result of one meeting (applied): the contact class and, when something took an hour, which
// (the taker is kindled on `step`, R1.4 as changed: it becomes the youngest flame in play).
struct MeetingResult {
    StrikeContact contact = StrikeContact::None;
    bool lamp_kindled = false;
    bool pole_kindled = false;
    std::int32_t hour_min = -1;     // the hour that passed (-1 none)
};
MeetingResult apply_meeting(PoleFlame& pole, StrikeLamp& lamp, std::uint32_t step);

// One target chosen for a sweep (A2.2, A2.3), or a check-swing (A10.3), or nothing.
struct SweepChoice {
    StrikeTargetKind kind = StrikeTargetKind::None;
    std::int32_t point = -1;        // StrikeWorld::points index (Port, Bell, Iron, Sign)
    std::int32_t karalti = -1;      // StrikeWorld::karaltilar index
    std::int32_t living = -1;       // StrikeWorld::living index of a check-swing (then kind = Living)
    float angle_deg = 0.0f;         // the target's angle in the arc
    float score_deg = 0.0f;         // |angle - centre| - the ahead bonus (smaller wins)
    std::int32_t guarded_skipped = 0;  // lit flames passed over by the A2.3 margin
};
// motion: her motion as a vector (any length; see motion_of). A target is "ahead of her motion" (A2.2's
// 10 deg bonus, A2.3's pole-overwrite condition) when dot(target - shoulder, motion) > 0. Read as a vector,
// not as the sign of vx: the arc always opens toward her facing, so with the sign alone every candidate
// would be "ahead" and the bonus could never decide anything. Running, it is the same thing; in the air it
// prefers what she is rising toward or falling onto.
SweepChoice choose_sweep_target(const SweepArc& a, const StrikeWorld& w, const PoleFlame& pole, Vec2 motion,
                                const FeelStrike& p);
// Her motion (A2.2): her velocity when its length is at least ahead_min_speed, else (facing, 0).
Vec2 motion_of(const BodyMotion& b, const FeelStrike& p);

// ---------------------------------------------------------------------------------------------
// The state and the step
// ---------------------------------------------------------------------------------------------

enum class StrikePhase : std::uint8_t {
    Idle,
    Sweep,      // startup, active (contact), recovery (2.5)
    Gather,     // the check-swing: the pole to her chest, no contact (A10.3)
    Plant,      // startup + seeking, then latched until resolve (A3)
    Vault,      // pass M (A4): plant 8, pivot 24, she leaves the ground on step 32
};

struct StrikeState {
    StrikePhase phase = StrikePhase::Idle;
    std::int32_t phase_steps = 0;   // 1-based step inside the phase (the press step is 1)
    PoleFlame pole;                 // the pole's flame (capped = unlit)

    // --- the sweep ---
    bool sweep_air = false;         // the air arc (fired airborne)
    std::int32_t sweep_facing = 1;  // facing at the press
    bool connected = false;         // this sweep has met its target
    SweepChoice last_choice;        // the last contact's choice (overlay, records)

    // --- the plant ---
    std::uint32_t press_step = 0;   // body step of the plant's press (A3.5)
    std::int32_t latched = -1;      // point index of the latched iron
    std::int32_t latch_steps = 0;

    // --- the cap (2.2): a tap caps; held put_out_steps standing at a lit lamp puts it out ---
    // A strike (sweep or plant) that starts while a hold is still undecided resolves it as a tap first:
    // the hood closes, then the pole sweeps capped (so "cap, sweep the lamp" copies even with the keys
    // overlapping; review finding 0).
    bool cap_holding = false;       // a press at a lit lamp in range: tap or hold is told by the hold
    std::int32_t cap_hold_steps = 0;
    std::int32_t cap_lamp = -1;
    std::int32_t cap_anim_left = 0; // presentation: the thumb flick
    bool cap_pending = false;       // pressed during a hit-stop (hold_strike), acted on the next step
    // R3 (the designer, 2026-11-28; DIRECTOR_NOTES 22): a rolled chord never eats the pole's hour. With a LIT
    // pole, a cap pressed after a sweep's press (on its press step or later) and before its contact acts after
    // the meeting: the flame gives, then the hood closes. The cap wins (acts at once) only when it was pressed
    // first, when no sweep is in flight, or when the pole is capped. Set while such a cap waits; acted on the
    // contact step after the meeting, or when the sweep whiffs or turns into a check-swing.
    bool cap_after_meeting = false;

    // --- the vault (A4; pass M). At rest every field is its default (a state that never vaulted hashes as before) ---
    float vault_vx = 0.0f;          // the forward speed at the plant (kept through the pivot, A4 / 2.5)
    float vault_ground_y = 0.0f;    // the ground she planted on: the apex is measured from it
    std::int32_t vault_jump = -1;   // A4.2: the vault step of the first jump press during it (held, judged at
                                    // the vertical), -1 none

    // --- per point, sized by init_strike to the world ---
    std::vector<std::uint8_t> hitched;     // A2.6 once per fixture per breath
    std::vector<std::uint8_t> in_reach;    // A9.3 inside the current arc last step
    std::vector<std::int32_t> glint_left;  // A9.3 the 2-frame glint, steps left
    std::vector<std::uint8_t> soft_glint;  // A9.3 a plant point the capsule will meet within glint_lookahead
    std::vector<float> swing_angle;        // A8.3 presentation: radians, + along +x
    std::vector<float> swing_vel;          // rad/s

    std::uint32_t step = 0;         // the body step of the last step_strike
};

// Sizes the per-point arrays for w and clears them (keeps the pole).
void init_strike(StrikeState& s, const StrikeWorld& w);

// One step, right after step_body with the same input and that step's body events (launches are
// appended to them). Clears `out` and appends this step's strike events.
void step_strike(StrikeState& s, BodyMotion& body, const BodyInput& in, const BodyTuning& bt, const FeelStrike& p,
                 StrikeWorld& w, BodyEvents& body_events, StrikeEvents& out);
// The same with the collision, which the vault's headroom (2.5: 2.4 m over its path) reads. Without it (the
// overload above) the headroom is taken as clear.
void step_strike(StrikeState& s, BodyMotion& body, const BodyInput& in, const BodyTuning& bt, const FeelStrike& p,
                 StrikeWorld& w, BodyEvents& body_events, StrikeEvents& out, const Collision* collision);

// Pass M, A4.2: called with the step's input BEFORE step_body (and before hold_body in a hit-stop). While a vault
// is under way a jump press never reaches the body (it never cancels the vault): the first one is held in the
// state and judged at the pole's vertical. Outside a vault it changes nothing.
void strike_filter_input(StrikeState& s, BodyInput& in);

// Pass M, A4: whether down + X now would vault (running at vault_min_speed or more, grounded and free, outside
// a no-vault box, with the headroom), and whether A4.5 would turn it into a plain jump (a living thing within
// vault_living_clear of the path). collision may be null (headroom clear).
bool vault_headroom_clear(const Collision& c, const BodyTuning& bt, Vec2 feet, std::int32_t facing, float speed,
                          const FeelStrike& p);
bool vault_path_has_living(const StrikeWorld& w, Vec2 feet, std::int32_t facing, float speed, const FeelStrike& p);

// A hit-stop step (A8.1): a cap press is kept for the next step; nothing advances or moves.
void hold_strike(StrikeState& s, const BodyInput& in);

// Ends the breath for the hitch memory (A2.6 "once per fixture per breath"). Pass M: st_breath owns the breath
// and calls this when a breath ends (A7.4, A7.5); step_strike no longer calls it on grounded steps, so a landing
// kept by the step and a re-jump give no second hitch on the same fixture (test breath_A2_6_hitch_memory_ends_with
// _the_breath). init_strike clears it too.
void strike_end_breath(StrikeState& s);

// ---------------------------------------------------------------------------------------------
// Names, traces
// ---------------------------------------------------------------------------------------------

std::string_view strike_kind_name(StrikeKind k);
std::string_view strike_phase_name(StrikePhase p);
std::string_view strike_event_name(StrikeEventKind k);
std::string_view strike_target_name(StrikeTargetKind k);
std::string_view strike_contact_name(StrikeContact c);
std::string_view meeting_kind_name(MeetingKind k);

// One line per step: <step> <phase> <phase_steps> <latched> <pole lit:hour:kindled> [<event>:<target>:
// <contact>:<point>:<strength bits> ...]
void append_strike_trace(std::string& out, const StrikeState& s, const StrikeEvents& ev);
// FNV-1a 64 over the state (floats as bit patterns) and every lamp's flame.
std::uint64_t strike_digest(const StrikeState& s, const StrikeWorld& w);

}  // namespace st
