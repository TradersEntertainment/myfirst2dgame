// st_feel.h - the tunables of the action layer ("feel"), loaded from Content/Sunturn/Data/feel.json
// into one plain struct. Owner: feel lab (docs/handoff/briefs/feel_lab.md), shared with the core team.
//
// Design: docs/design/ACTION.md (revision 2). This file holds every number of ACTION section 2.3 and
// rule A1 (the body). Later lab phases add sections (strike, breath, feedback) to Feel; existing keys
// keep their meaning.
//
// - feel_defaults() is compiled in and equals feel.json (a native test fails when they differ).
// - parse_feel() is the hot reload (F5): it starts from the defaults, applies the file's "body"
//   section, then the named preset's overrides. On any error the output is left untouched, so a bad
//   edit on the PC never breaks a running session; the report says why, with file:line:col.
// - Timers are integer steps at 120 Hz (A1.2); lengths in metres, speeds in m/s, times in seconds.
// - Some values are design targets that the body turns into its integrator constants at load
//   (st_body.h derive_body_tuning): jump_apex_run / jump_apex_steps -> rise gravity and launch speed,
//   min_jump_apex -> the release-cut gravity, stop_steps / stop_skid -> the stop curve.
//
// Portable C++17/20 (TECH_SPEC 4.1). No allocation except in parse_feel / the text helpers.
#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace st {

// Every tunable of the body (ACTION 2.3, A1). Field comments: unit, rule, and where a value is not
// stated by ACTION (an engineering choice, marked [lab]).
struct FeelBody {
    // A1.1 the body box (feet at the bottom centre)
    float box_width = 0.45f;              // m
    float box_height = 1.70f;             // m

    // 2.3 ground movement
    float walk_speed = 1.4f;              // m/s
    float run_speed = 3.6f;               // m/s (before the breath's run-cap bonus)
    float walk_stick_below = 0.6f;        // 2.2: stick deflection below this walks
    float run_accel_time = 0.11f;         // s from 0 to run_speed (step 14: 13 +- 1); blind run-up choice 0.11 / 0.14
    std::int32_t stop_steps = 14;         // steps from run_speed to 0 with no input
    float stop_skid = 0.10f;              // m travelled during that stop
    float turn_accel_bonus = 0.75f;       // +75 % acceleration while input opposes velocity
    std::int32_t turn_skid_steps = 22;    // the turn-skid pose
    float turn_skid_min_speed = 1.5f;     // [lab] m/s: slower turns show no skid pose
    float step_up = 0.20f;                // [lab] m: risers up to this are walked up (garden steps 0.18)
    float max_floor_slope_tan = 1.0f;     // [lab] tangent of the steepest walkable floor (1.0 = 45 deg);
                                          // stored as the tangent so no std::tan decides a bit of a replay

    // 2.3 the run cap inside a breath (A7.6; read by st_breath through run_cap_bonus_for_links)
    float run_cap_link_bonus_early = 0.15f;  // m/s per link, links 1-4
    float run_cap_link_bonus_late = 0.075f;  // m/s per link, links 5-8
    float run_cap_bonus_max = 0.9f;          // m/s (run cap at most 4.5)

    // 2.3 the jump (A1.4, A1.5)
    float jump_apex_run = 0.95f;          // m, running jump apex (feet)
    std::int32_t jump_apex_steps = 47;    // steps from the press to the apex (0.39 s)
    float jump_apex_stand = 0.50f;        // m, standing jump; launch speed interpolated by |vx| / run_speed
    float standstill_assist_speed = 2.5f; // m/s: a standing jump with the stick held
    float standstill_stick_min = 0.3f;    // [lab] stick deflection that counts as "held"
    float fall_gravity = 22.5f;           // m/s^2 (ACTION: x1.8 of the nominal 12.49 rise gravity)
    float terminal_speed = 9.5f;          // m/s
    float min_jump_apex = 0.35f;          // m: a standing jump released at release_min_steps (A1.4)
    std::int32_t release_min_steps = 6;   // the release cut acts only after this many steps of rise
    float hang_gravity_mult = 0.65f;      // A1.5 apex hang on every arc
    float hang_speed = 0.8f;              // m/s: |vy| below this hangs
    float air_control = 0.40f;            // fraction of the ground acceleration
    float air_min_cap = 0.0f;             // [lab] m/s: the air speed cap is max(take-off speed, this)
    std::int32_t momentum_store_steps = 12;  // a moving support's velocity is added for this long after it stops

    // 2.3 forgiveness (integer step timers)
    std::int32_t coyote_steps = 14;
    std::int32_t coyote_gravity_steps = 10;
    float coyote_gravity_mult = 0.3f;
    std::int32_t jump_buffer_steps = 13;  // a press is honoured up to this many steps later
    std::int32_t strike_buffer_steps = 13;
    float corner_correction = 0.20f;      // m sideways for the head
    std::int32_t ceiling_grace_steps = 6;
    float ledge_pop = 0.06f;              // [lab] m: a floor this far above the falling feet still catches them
    float mantle_reach_below = 0.30f;     // m: feet this far below a lip (a narrowly missed ledge) mantle
    float mantle_reach_side = 0.15f;      // [lab] m: the body's leading side at most this far from the lip
    float mantle_stick_min = 0.3f;        // [lab] stick toward the lip
    std::int32_t mantle_steps = 43;
    std::int32_t mantle_cancel_steps = 24;  // a jump may cancel the mantle from this step

    // 2.3 landings
    float hard_landing_speed = 7.2f;      // m/s: below is light (falls up to 1.15 m)
    std::int32_t light_recovery_steps = 4;
    std::int32_t hard_recovery_steps = 12;
    float roll_min_ground_speed = 2.6f;   // m/s
    float roll_stick_min = 0.5f;          // [lab] stick held forward
    std::int32_t roll_steps = 38;
    std::int32_t roll_cancel_steps = 8;
    float roll_speed_keep = 0.90f;
    float pelvis_drop_min = 0.05f;        // m, presentation: drop ~ min(speed / terminal, 1)
    float pelvis_drop_max = 0.25f;

    // A1.6 held down
    std::int32_t held_down_steps = 16;

    // 2.3 / A14.2 the void cut
    std::int32_t void_cut_steps = 30;     // [lab] steps from entering a void to standing on the foothold (<= 60)
    float void_drop_depth = 4.0f;         // m below the last ground; 0 disables
    std::int32_t safe_foothold_steps = 6; // a landing on safe ground lasting this long is a foothold
    float foothold_setback = 0.30f;       // [lab] m: the foothold keeps box_width + this from every brink (A14.2)

    // presentation and sound
    float footstep_walk_stride = 0.70f;   // [lab] m between footsteps at walk speed
    float footstep_run_stride = 1.25f;    // [lab] m between footsteps at run speed
};

struct Feel {
    std::int32_t version = 1;
    FeelBody body;
    std::string preset;        // the presets applied ("" = the base values; "1+4" = presets 1 and 4)
    std::uint64_t source_hash = 0;  // feel_text_hash of the text it was parsed from (0 = defaults)
};

// The compiled-in defaults; equal to Content/Sunturn/Data/feel.json without a preset.
Feel feel_defaults();

struct FeelReport {
    std::vector<std::string> errors;    // "feel.json:12:5: ..."; any error means nothing was applied
    std::vector<std::string> warnings;  // e.g. a base key missing from the file (its default is used)
    bool ok() const { return errors.empty(); }
};

// Parses feel.json text. preset "" applies none; otherwise one preset key ("2") or several joined by
// '+' ("2+4"), applied in that order. An unknown preset is an error. A preset may name a "group"
// (the blind choices of the phase A gate: "runup" and "length"): two presets of one group cannot be
// combined, and two combined presets may never set the same field (each choice changes nothing but
// its own numbers). On success writes out (defaults <- body <- presets) and returns true. On failure
// out is untouched. file_name is used in messages only.
bool parse_feel(std::string_view text, std::string_view preset, Feel& out, FeelReport& report,
                std::string_view file_name = "feel.json");

// The preset keys of the file in file order with their "label" and "group" (empty strings if absent).
struct FeelPresetInfo {
    std::string key;
    std::string label;
    std::string group;
};
bool list_feel_presets(std::string_view text, std::vector<FeelPresetInfo>& out, FeelReport& report);

// FNV-1a 64 over the text with every '\r' skipped (a Windows checkout hashes the same). For records.
std::uint64_t feel_text_hash(std::string_view text);

// Field table (the loader, the equality test and the F1 overlay use it).
enum class FeelFieldKind : std::uint8_t { Float, Int };
struct FeelFieldInfo {
    std::string_view key;      // JSON key inside "body"
    FeelFieldKind kind = FeelFieldKind::Float;
    float lo = 0.0f;           // accepted range (inclusive); values outside are a load error
    float hi = 0.0f;
};
std::size_t feel_body_field_count();
FeelFieldInfo feel_body_field(std::size_t i);
// Reads / writes field i as a float (an Int field is converted). set returns false when the value
// is out of range, not finite, or not an integer for an Int field.
float feel_body_get(const FeelBody& b, std::size_t i);
bool feel_body_set(FeelBody& b, std::size_t i, float v);

bool feel_body_equal(const FeelBody& a, const FeelBody& b);
// "key=value" for every field that differs between a and b ("" when equal), for tests and logs.
std::string feel_body_diff(const FeelBody& a, const FeelBody& b);
// One "key value" line per field, for the F1 overlay ("run_speed 3.6").
void append_feel_body_lines(std::string& out, const FeelBody& b);

}  // namespace st
