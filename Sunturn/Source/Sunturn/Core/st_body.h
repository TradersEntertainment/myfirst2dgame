// st_body.h - Lale's body: a kinematic box in one play plane against authored 2D collision.
// Owner: feel lab (docs/handoff/briefs/feel_lab.md, phase A), shared with the core team (M3 plugs it
// behind the player's body). Design: docs/design/ACTION.md 2.3 and rule A1; data shapes:
// docs/design/CORE_DELTA.md 10.1-10.2. Tests: native/tests/test_body.cpp (named by rule).
//
// How to use it:
//   Feel feel = feel_defaults();                         // or parse_feel(text, preset, feel, report)
//   BodyTuning tuning = derive_body_tuning(feel.body);  // again after every reload (F5)
//   Collision col;  ... fill col.segments / voids / no_vault (or parse_collision) ...
//   BodyMotion body; place_body(body, {x, y}, tuning, col);
//   BodyEvents ev;
//   every 1/120 s: step_body(body, input, tuning, col, ev);  then read body and ev.items[0 .. ev.count)
//   a hit-stop step (A8): hold_body(body, input, tuning) instead (presses are buffered, nothing moves).
//
// Contract:
// - Fixed step body_step_dt = 1/120 s. Every timer is an integer step count (A1.2). No allocation in
//   step_body / hold_body / launch_body / place_body. Deterministic: the same inputs give bit-equal
//   states (append_body_trace / body_digest prove it).
// - Plain structs, value semantics, no globals. Nothing here knows about the world, strike points,
//   hours or flames: strike points are never collision (A1.3, A9.4) and no hour changes collision.
// - Scene space S (TECH_SPEC 3): metres, +X right, +Y up; the play plane is z = Collision::plane_z.
//   pos is the bottom centre of the box (the feet).
//
// Portable C++17/20 (TECH_SPEC 4.1).
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "st_feel.h"
#include "st_math.h"

namespace st {

namespace json {
class Value;
class Diag;
}  // namespace json

constexpr float body_step_dt = 1.0f / 120.0f;
constexpr std::int32_t body_steps_per_second = 120;

// ---------------------------------------------------------------------------------------------
// Authored collision (CORE_DELTA 10.2). The same data for a chapter and for the lab strip; the
// caller owns it and may change it between steps (moving supports).
// ---------------------------------------------------------------------------------------------

enum class SegmentKind : std::uint8_t {
    Ground,   // solid: by its slope a floor (walkable, and a ceiling from below) or a wall
    OneWay,   // a ledge standable from above only; never blocks sideways or from below
    Barrier,  // solid like Ground unless lokum_only (then the body ignores it: only Lokum is stopped)
};

struct CollisionSegment {
    Vec2 a;
    Vec2 b;
    SegmentKind kind = SegmentKind::Ground;
    bool safe = false;         // authored safe ground: a footing for the void cut (A14.2)
    bool lokum_only = false;   // Barrier only
    Vec2 velocity;             // m/s of a moving support (cart, lift). The caller moves a/b itself each
                               // step; the body rides it and stores it for momentum (2.3).
};

struct CollisionBox {
    Vec2 lo;    // min corner ("min" in JSON)
    Vec2 hi;    // max corner ("max" in JSON)
};

struct Collision {
    float plane_z = 0.0f;
    std::vector<CollisionSegment> segments;   // ground (floors, walls, ceilings), one-way ledges, barriers
    std::vector<CollisionBox> voids;          // water, chasms: entering one cuts back (A14.2)
    std::vector<CollisionBox> no_vault;       // read by the vault (A4.1): BodyMotion::in_no_vault
};

// A segment is used only if its ends are finite and its length > 1e-4 m; a box only if finite and
// min <= max. Anything else is ignored by step_body (never a crash). check_collision lists them.
bool collision_segment_usable(const CollisionSegment& s);
bool collision_box_usable(const CollisionBox& b);
// Appends one message per unusable entry ("segment 3: zero length, ignored"); returns their count.
std::int32_t check_collision(const Collision& c, std::vector<std::string>& messages);

// Reads the "collision" object of CORE_DELTA 10.2:
//   {"plane_z": 0,
//    "segments": [{"a": [x, y], "b": [x, y], "kind": "ground"|"wall"|"ceiling", "safe": bool,
//                  "velocity": [vx, vy]}],            kind, safe, velocity optional
//    "one_way":  [{"a": [..], "b": [..], "safe": bool}],
//    "voids":    [{"min": [x, y], "max": [x, y]}],
//    "no_vault": [{"min": [..], "max": [..]}],
//    "barriers": [{"id": "stair_gate", "a": [..], "b": [..], "lokum_only": bool}]}
// Every key is optional; unknown keys are errors. Zero-length segments and inverted boxes are
// warnings and are skipped. Appends to out (segments in the order segments, one_way, barriers).
bool parse_collision(const json::Value& v, Collision& out, json::Diag& diag);

// ---------------------------------------------------------------------------------------------
// Tuning: the feel numbers turned into integrator constants (computed at load and on every reload).
// ---------------------------------------------------------------------------------------------

constexpr std::size_t body_apex_table_size = 256;

struct BodyTuning {
    FeelBody p;                 // the source numbers
    float run_accel = 0.0f;     // m/s^2 = run_speed / run_accel_time
    float g_up = 0.0f;          // rise gravity (derived so the running jump peaks at jump_apex_run on
                                // step jump_apex_steps with the apex hang included)
    float g_cut = 0.0f;         // release-cut gravity of a standing jump (derived from min_jump_apex, A1.4)
    float g_cut_run = 0.0f;     // release-cut gravity of a running jump: a running tap released after
                                // release_min_steps also peaks at min_jump_apex (the director's reading
                                // of A1.4, 2026-11-27); a jump's cut is lerped by |vx| / run_speed as v0 is
    float v0_run = 0.0f;        // launch speed of the running jump (from the apex table)
    float v0_stand = 0.0f;      // launch speed of the standing jump
    float stop_mult = 1.0f;     // stop curve per step: speed' = speed * stop_mult - stop_sub
    float stop_sub = 0.0f;
    float floor_slope_tan = 1.0f;  // = p.max_floor_slope_tan (data: no std::tan in the derivation)
    float apex_table_max_vy = 0.0f;
    std::array<float, body_apex_table_size> apex_rise = {};  // rise reached by vy = i * max / (N - 1)
};

BodyTuning derive_body_tuning(const FeelBody& p);

// A3.4 / A1.5 the absolute-apex table: the launch vy whose integrated fixed arc (rise gravity, apex
// hang, never cut) rises exactly `rise` metres above the launch point (to ~1e-4 m; rise clamped to
// 0 .. the table's range, about 4.5 m).
float apex_launch_vy(const BodyTuning& t, float rise);
// The integrator alone: the apex of an arc launched at vy0. cut_after >= 0: the release cut (gravity
// t.g_cut) acts from airborne step cut_after + 1 (as a jump released then). apex_step: 1-based
// airborne step of the highest point (the launch step is step 1). For tests and tools.
float simulate_arc_rise(const BodyTuning& t, float vy0, std::int32_t cut_after, std::int32_t* apex_step);
// The release-cut gravity of a jump that leaves at `speed` m/s (A1.4): g_cut standing, g_cut_run at
// run_speed and above, lerped between (as the launch speed is).
float jump_cut_gravity(const BodyTuning& t, float speed);

// A7.6 run-cap growth for a breath of `links` links (st_breath writes it to BodyMotion::run_cap_bonus).
float run_cap_bonus_for_links(const FeelBody& p, std::int32_t links);
// 2.3 presentation: the pelvis drop of a landing at `speed` m/s.
float landing_pelvis_drop(const FeelBody& p, float speed);
// 2.2 the down cone of a stick (x, y in -1..1): y <= -0.5 and |x| <= 0.7 |y|.
bool stick_in_down_cone(float x, float y);

// ---------------------------------------------------------------------------------------------
// Input, state, events
// ---------------------------------------------------------------------------------------------

// One step of player input (2.2). The shell / input layer applies the stick deadzone and the down
// cone; the body never reads devices.
struct BodyInput {
    float move = 0.0f;           // -1..1 horizontal (stick after the deadzone, or keys: -1 / 0 / +1)
    bool walk = false;           // keyboard walk modifier (Left Shift); the pad walks below 0.6
    bool down = false;           // the stick in the down cone, or S (A1.6; plant / vault read it later)
    bool jump_pressed = false;   // pressed on this step (an edge)
    bool jump_held = false;      // held on this step (A1.4 release cut)
    bool strike_pressed = false; // carried for st_strike; a press locks the arc at full height (A1.4)
    bool strike_held = false;
    bool cap_pressed = false;    // the cap also locks the arc (A1.4)
    bool cap_held = false;
};

enum class BodyPhase : std::uint8_t {
    Grounded,  // standing, walking, running, landing recovery
    Airborne,
    Mantle,    // scripted climb onto a lip (2.3), steps 1 .. mantle_steps
    Roll,      // roll landing (2.3), steps 1 .. roll_steps
    VoidCut,   // cut back to the last safe foothold (A14.2), steps 1 .. void_cut_steps
};

enum class ArcKind : std::uint8_t {
    None,      // grounded
    Jump,      // a jump (the release cut may apply, A1.4)
    WalkOff,   // stepped or rolled off an edge (coyote time applies)
    Fixed,     // launch_body: bounces, vault flights, hitches (never cut, A1.5)
};

enum class LandingClass : std::uint8_t { Light, Hard, Roll };

struct BodyMotion {
    // --- read by everyone ---
    Vec2 pos;                          // feet (bottom centre of the box), play-plane metres
    Vec2 vel;                          // m/s; while grounded vel.x is relative to the support
    BodyPhase phase = BodyPhase::Airborne;
    std::int32_t facing = 1;           // +1 right, -1 left
    std::int32_t support = -1;         // index into Collision::segments while grounded, else -1
    bool support_safe = false;
    bool in_no_vault = false;          // feet inside a no-vault box (A4.1)
    std::uint32_t step = 0;            // step_body calls since place_body

    // --- written by the caller ---
    float run_cap_bonus = 0.0f;        // m/s added to run_speed (st_breath, A7.6)

    // --- the airborne stretch ---
    ArcKind arc = ArcKind::None;
    std::int32_t air_steps = 0;        // airborne steps of this stretch (the take-off step is 1)
    std::int32_t air_jumps_left = 0;   // double jump charges left in this airborne stretch
    std::int32_t double_jump_steps = 0; // countdown for double-jump presentation
    float takeoff_speed = 0.0f;        // |vx| at take-off: the air speed cap (2.3)
    std::int32_t takeoff_dir = 0;      // sign of vx at take-off: air control never reverses it
    bool stretch_locked = false;       // strike or cap pressed in this stretch: no release cut (A1.4)
    bool cut_active = false;           // the release cut acted on this step
    float cut_gravity = 0.0f;          // this jump's release-cut gravity (jump_cut_gravity at take-off)
    float ground_ref_y = 0.0f;         // feet height when she last left the ground (void drop depth)
    // R2 (the designer, 2026-11-28): a spring in this stretch (mark_body_spring after a plant's launch_body).
    // Cleared with the stretch (a landing, a walk-off, a mantle, a void cut, another launch).
    std::uint8_t spring = 0;           // 0 none, 1 an ordinary spring, 2 a perfect one
    float spring_apex_y = 0.0f;        // the highest feet since the spring (hitches after it included)
    float spring_light_fall = 0.0f;    // the fall below spring_apex_y that still lands light (+ the perfect's extra)

    // --- timers (integer steps) ---
    std::int32_t jump_buffer_age = -1;   // steps since an unconsumed jump press, -1 none
    std::int32_t strike_buffer_age = -1; // steps since an unconsumed strike press, -1 none
    std::int32_t recovery_left = 0;      // landing recovery steps still to come (Grounded)
    LandingClass recovery_class = LandingClass::Light;
    std::int32_t phase_steps = 0;        // step index inside Mantle / Roll / VoidCut
    std::int32_t ceiling_grace_left = 0; // after a head bump: rise kept this many more steps
    float grace_vy = 0.0f;
    std::int32_t down_steps = 0;         // consecutive grounded steps with down held (A1.6)
    Vec2 stored_vel;                     // a moving support's velocity (momentum storage)
    std::int32_t stored_left = 0;
    std::int32_t turn_skid_left = 0;     // the turn-skid pose (2.3)

    // --- mantle ---
    Vec2 mantle_from;
    Vec2 mantle_lip;
    std::int32_t mantle_dir = 0;

    // --- the void cut ---
    Vec2 foothold;                       // the last safe foothold: where the last safe stretch began
    std::int32_t safe_steps = 0;         // consecutive steps fully on still, safe ground
    Vec2 safe_start;                     // where the current safe stretch began (the landing spot)
    std::int32_t safe_start_seg = -1;    // the segment it began on (the foothold is set back from its ends)
    bool move_latched = false;           // after a void cut: the held move is ignored until released
    Vec2 void_entry;                     // where the cut began

    // --- the last landing (overlay, animation) ---
    LandingClass last_landing = LandingClass::Light;
    float last_landing_speed = 0.0f;
    std::uint8_t last_landing_spring = 0;  // R2: 1 / 2 = it was made light by the spring rule (ordinary / perfect)

    // --- footsteps ---
    float stride_acc = 0.0f;
    std::int32_t next_foot = 0;          // 0 left, 1 right
};

enum class BodyEventKind : std::uint8_t {
    TookOff,          // detail: TakeoffKind; speed = launch vy; at = feet
    Landed,           // detail: LandingClass; speed = impact speed (m/s, >= 0); segment
    Rolled,           // a roll began (follows Landed with LandingClass::Roll)
    RollEnded,
    Mantled,          // a mantle began; at = the lip
    MantleEnded,
    HeadBump,         // speed = vy at the bump
    CornerCorrected,  // speed = the sideways shift (m, signed)
    TurnSkid,
    Footstep,         // detail: 0 left / 1 right; speed = |vx|; segment = the ground under her
    VoidCut,          // at = where she entered; the cut-back follows after void_cut_steps
    Respawned,        // at = the foothold she stands on again
};

enum class TakeoffKind : std::uint8_t { Jump, CoyoteJump, WalkOff, Launch, DoubleJump };

struct BodyEvent {
    BodyEventKind kind = BodyEventKind::TookOff;
    std::uint8_t detail = 0;
    float speed = 0.0f;
    Vec2 at;
    std::int32_t segment = -1;
    std::uint8_t spring = 0;   // Landed: 1 / 2 = light by R2's spring rule, after an ordinary / perfect spring
};

constexpr std::int32_t body_max_events = 8;

// The events of one step, in order. Fixed capacity; extra events are counted in dropped.
struct BodyEvents {
    std::array<BodyEvent, body_max_events> items = {};
    std::int32_t count = 0;
    std::int32_t dropped = 0;
    void clear() { count = 0; dropped = 0; }
    void push(const BodyEvent& e);
};

// ---------------------------------------------------------------------------------------------
// Stepping
// ---------------------------------------------------------------------------------------------

// Puts the body at feet position `feet` (a teleport, a respawn, M3's `goto <stand point>`): clears
// every timer, velocity and buffer; if ground lies within 0.5 m below (or 0.05 m above) she stands
// on it, else she is airborne. The foothold becomes this position. step restarts at 0.
void place_body(BodyMotion& s, Vec2 feet, const BodyTuning& t, const Collision& c);

// One fixed step (1/120 s). Clears `out` and appends this step's events.
void step_body(BodyMotion& s, const BodyInput& in, const BodyTuning& t, const Collision& c, BodyEvents& out);

// A hit-stop step (A8): presses go into the buffers (jump, strike; the strike / cap arc lock) and
// nothing else changes: no timer advances, nothing moves.
void hold_body(BodyMotion& s, const BodyInput& in, const BodyTuning& t);

// A fixed arc (A1.5, A3.4): she leaves at vx with the vy whose integrated apex is `apex_rise` metres
// above her feet now; never cut. Used by plants, vaults and hitches (st_strike). Emits TookOff(Launch).
void launch_body(BodyMotion& s, const BodyTuning& t, float apex_rise, float vx, BodyEvents& out);

// R2 (the designer, 2026-11-28; DIRECTOR_NOTES 22): "a bounce never ends in a punishment". Called by the
// plant right after its launch_body: the landing that ends this airborne stretch is LIGHT when it comes at
// most `light_fall` (FeelStrike::spring_light_fall, 1.6 m) + `extra` below the stretch's apex, where extra is
// a perfect spring's extra height (perfect - ordinary apex; 0 for an ordinary spring), so a perfect spring is
// never punished where an ordinary one is not [reading: with the extra not counted, the designer's own test
// "a perfect spring off a 0.6 m bollard lands light" holds; its apex is 1.95 m above the floor]. The apex is the
// highest feet after the spring (a later hitch's rise counts). Beyond it the ordinary hard-landing rule applies.
// The comparison allows spring_fall_tolerance (A3.4's +- 0.01 m on a fixed arc's apex). Airborne only.
constexpr float spring_fall_tolerance = 0.01f;
void mark_body_spring(BodyMotion& s, bool perfect, float light_fall, float extra);

bool body_grounded(const BodyMotion& s);              // Grounded or Roll
bool body_recovering(const BodyMotion& s);            // in landing recovery (Grounded) or rolling
bool jump_buffered(const BodyMotion& s, const BodyTuning& t);
bool strike_buffered(const BodyMotion& s, const BodyTuning& t);  // pressed within strike_buffer_steps
void consume_strike_buffer(BodyMotion& s);
// The body box (min corner, max corner) at the current position.
void body_box(const BodyMotion& s, const BodyTuning& t, Vec2& lo, Vec2& hi);

// ---------------------------------------------------------------------------------------------
// Traces (determinism, `--trace feel`)
// ---------------------------------------------------------------------------------------------

std::string_view body_phase_name(BodyPhase p);
std::string_view body_event_name(BodyEventKind k);
std::string_view landing_class_name(LandingClass c);
std::string_view takeoff_kind_name(TakeoffKind k);

// One line per step, floats as IEEE-754 bit patterns (byte-equal means bit-equal):
//   <step> <move> <buttons> <phase> <x> <y> <vx> <vy> <support> <arc> <air_steps> <jump_buf>
//   <recovery> <phase_steps> [<event>:<detail>:<speed> ...]
// buttons: w walk, d down, J/j jump pressed/held, S/s strike, C/c cap, '-' none.
void append_body_trace(std::string& out, const BodyMotion& s, const BodyInput& in, const BodyEvents& ev);
// FNV-1a 64 over the bit patterns of the whole state (every field above).
std::uint64_t body_digest(const BodyMotion& s);

}  // namespace st
