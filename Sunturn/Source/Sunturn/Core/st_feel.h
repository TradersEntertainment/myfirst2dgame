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

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace st {

// Every tunable of the body (ACTION 2.3, A1). Field comments: unit, rule, and where a value is not
// stated by ACTION (an engineering choice, marked [lab]).
//
// The rework of 2026-12-01 (docs/design/REWORK_2026_12.md section 4, rulings 3 and 6-8; the movement pass): the v1.0
// values were the starting point. Her body is 0.78 x (ruling 3: the box, the footstep strides, the pelvis drop); speeds,
// jumps, gravities, the step-up and the mantle's reaches are world numbers and are not scaled. Every target of section 4
// is a value here: 0 -> run speed in 5 steps, a full reverse in 5, a stop in 4 over 0.045 m, a tap 0.9 m and a full
// hold 2.4 m (standing or running), an apex hang of at most 5 steps at 0.6 x gravity with |vy| < 1.0 m/s, a fall at
// 1.86 x the rise gravity to a terminal 18 m/s, a 1.6 m double jump, coyote 13 steps, a buffer 14, the dash.
struct FeelBody {
    // A1.1 the body box (feet at the bottom centre); ruling 3: 0.78 x the v1.0 box (0.45 x 1.70 m)
    float box_width = 0.351f;             // m
    float box_height = 1.326f;            // m

    // 2.3 ground movement
    float walk_speed = 1.8f;              // m/s
    float run_speed = 6.0f;               // m/s (snappy responsive platforming pace)
    float walk_stick_below = 0.6f;        // 2.2: stick deflection below this walks
    float run_accel_time = 0.04f;         // s from 0 to run_speed (4.8 steps: at run speed on step 5)
    std::int32_t stop_steps = 4;          // steps from run_speed to 0 with no input
    float stop_skid = 0.045f;             // m travelled during that stop (the rework: at most 0.05)
    float turn_accel_bonus = 1.25f;       // +125 % acceleration while input opposes velocity, and after the sign
                                          // flip until she runs at the new target (a full reverse in 5 steps)
    std::int32_t turn_skid_steps = 6;     // the turn-skid pose (as long as the reverse itself)
    float turn_skid_min_speed = 6.0f;     // m/s: a turn that begins slower than this shows no skid pose (the rework:
                                          // no skid below full speed); compared with her speed as the turn begins
    float step_up = 0.20f;                // [lab] m: risers up to this are walked up (garden steps 0.18; ruling 3: a
                                          // world number, not scaled)
    float max_floor_slope_tan = 1.0f;     // [lab] tangent of the steepest walkable floor (1.0 = 45 deg);
                                          // stored as the tangent so no std::tan decides a bit of a replay

    // 2.3 the run cap inside a breath (A7.6; read by st_breath through run_cap_bonus_for_links)
    float run_cap_link_bonus_early = 0.15f;  // m/s per link, links 1-4
    float run_cap_link_bonus_late = 0.075f;  // m/s per link, links 5-8
    float run_cap_bonus_max = 1.2f;          // m/s

    // 2.3 the jump (A1.4, A1.5) + double jump
    float jump_apex_run = 2.40f;          // m: a full hold peaks here (feet) ...
    std::int32_t jump_apex_steps = 36;    // ... about on this step (the closed form's target: the integrator peaks on
                                          // step 35, 0.29 s; the rise gravity follows: 57.6 m/s^2; the hang is 4 steps)
    float jump_apex_stand = 2.40f;        // m: the rework's "a full hold ~ 2.4 m" holds standing too
    float standstill_assist_speed = 4.2f; // m/s: a standing jump with the stick held
    float standstill_stick_min = 0.3f;    // [lab] stick deflection that counts as "held"
    float fall_gravity = 107.0f;          // m/s^2: 1.86 x the rise gravity (the rework: at least 1.8 x; no floating)
    float terminal_speed = 18.0f;         // m/s
    float min_jump_apex = 0.90f;          // m: a tap (released at once) peaks here, standing or running
    std::int32_t release_min_steps = 1;   // the release cut acts from the first step after the press (immediate)
    float hang_gravity_mult = 0.6f;       // the apex hang: gravity x 0.6 ...
    float hang_speed = 1.0f;              // ... while |vy| is below this (m/s): at most 5 steps on a full jump
    float air_control = 1.0f;             // full responsive air steering
    float air_min_cap = 5.6f;             // [lab] m/s: full air control even from a standstill jump
    std::int32_t max_air_jumps = 1;       // double jump count (reset on ground / mantle / plant / vault / a bounce)
    float double_jump_apex = 1.60f;       // m, the mid-air double jump's apex (a fixed launch height, cut on release)
    std::int32_t momentum_store_steps = 12;  // a moving support's velocity is added for this long after it stops
    // ruling 8: while her air jump is unspent, a press made while falling with her feet less than this above the
    // ground she will land on is a buffered ground jump, not the double jump (0 = every airborne press is one)
    float jump_near_ground = 0.35f;       // m

    // 2.3 forgiveness (integer step timers)
    std::int32_t coyote_steps = 13;       // 0.11 s: a jump is still a ground jump this long after walking off a ledge
    std::int32_t coyote_gravity_steps = 2;   // short enough that stepping into a chasm actually drops you cleanly
    float coyote_gravity_mult = 0.85f;
    std::int32_t jump_buffer_steps = 14;  // a press is honoured up to this many steps later (0.12 s)
    std::int32_t strike_buffer_steps = 13;
    float corner_correction = 0.20f;      // m sideways for the head
    std::int32_t ceiling_grace_steps = 6;
    float ledge_pop = 0.06f;              // [lab] m: a floor this far above the falling feet still catches them
    float mantle_reach_below = 0.30f;     // m: feet this far below a lip (a narrowly missed ledge) mantle
    float mantle_reach_side = 0.15f;      // [lab] m: the body's leading side at most this far from the lip
    float mantle_stick_min = 0.3f;        // [lab] stick toward the lip
    std::int32_t mantle_steps = 18;
    std::int32_t mantle_cancel_steps = 8; // a jump may cancel the mantle from this step

    // 2.3 landings. Under the rework's fall every landing from 1.4 m and more comes at the terminal 18 m/s, so speed
    // alone no longer tells a big drop from her own jump: a landing is hard when it is fast AND deeper than
    // hard_landing_drop below the ground she last left (a jump back to its own ground, a double jump included, is
    // never hard; a drop off a roof is). hard_landing_drop 0 = the speed rule alone (pass J, v1.0).
    float hard_landing_speed = 15.0f;     // m/s: slower is always light (a fall of about 1.0 m from rest)
    float hard_landing_drop = 2.5f;       // m below the ground she left: deeper than her own full jump (2.4)
    std::int32_t light_recovery_steps = 0;
    std::int32_t hard_recovery_steps = 5; // a jump or a dash cancels it from its first step
    float roll_min_ground_speed = 2.6f;   // m/s
    float roll_stick_min = 0.5f;          // [lab] stick held forward
    std::int32_t roll_steps = 24;
    std::int32_t roll_cancel_steps = 1;   // the rework: any landing recovery is cancelled by a jump or a dash from its
                                          // first step (the roll's first step is phase step 1)
    float roll_speed_keep = 0.95f;
    float pelvis_drop_min = 0.039f;       // m, presentation: drop ~ min(speed / terminal, 1) (ruling 3: 0.78 x)
    float pelvis_drop_max = 0.195f;

    // A1.6 held down
    std::int32_t held_down_steps = 16;

    // 2.3 / A14.2 the void cut
    std::int32_t void_cut_steps = 22;     // [lab] steps from entering a void to standing on the foothold (<= 60)
    float void_drop_depth = 4.0f;         // m below the last ground; 0 disables
    std::int32_t safe_foothold_steps = 6; // a landing on safe ground lasting this long is a foothold
    float foothold_setback = 0.30f;       // [lab] m: the foothold keeps box_width + this from every brink (A14.2)

    // presentation and sound (ruling 3: 0.78 x the v1.0 strides)
    float footstep_walk_stride = 0.546f;  // [lab] m between footsteps at walk speed
    float footstep_run_stride = 0.975f;   // [lab] m between footsteps at run speed

    // the rework 5.4 / ruling 6: the dash (a body phase; Left Shift sends it in combat chapters). It runs at dash_speed
    // for dash_steps with no gravity and ends at run speed; one in the air until she lands or bounces; a dash may begin
    // dash_cooldown_steps after the last one began. It cancels a landing recovery and a roll from their first step.
    std::int32_t dash_steps = 15;         // 0.125 s ...
    float dash_speed = 18.0f;             // ... at 18 m/s: 2.25 m
    std::int32_t dash_cooldown_steps = 50;   // from its start
    std::int32_t max_air_dashes = 1;      // dashes in one airborne stretch (back on a landing, a bounce, a mantle)
    std::int32_t dash_buffer_steps = 8;   // [lab] a dash press waits this long for the body to be free (a hit-stop,
                                          // the cooldown's last steps)
};

// ---- the feedback (feel lab phase B; ACTION 6.1 rumble, 6.2 / A8 hit-stop, 6.3 camera, 6.5 keyboard) ----
// Read by Core/st_feedback (the mixer, the hit-stop clock, the kicks, the keyboard substitutes).

enum class FeedbackMotor : std::uint8_t { Low, High };   // low = large / heavy ("L"), high = small / thin ("H")

// One envelope piece on one motor, in steps from the start of the pattern: attack (linear from 0 up to
// peak; 0 = start at peak), hold at peak, release (linear toward 0). The shape and its arithmetic are
// those of the phase 0 rumble page (Shell/Demo/st_rumble_page RumbleSegment), so a pattern plays bit for
// bit as the owner felt it there.
struct RumblePiece {
    FeedbackMotor motor = FeedbackMotor::High;
    std::int32_t start = 0;
    float peak = 0.0f;
    std::int32_t attack = 0;
    std::int32_t hold = 0;
    std::int32_t release = 0;
};

constexpr std::int32_t rumble_max_pieces = 8;

// A pattern of ACTION 6.1 with its mixer class (0..3; 6.1's "Class" column).
struct RumblePattern {
    std::int32_t rumble_class = 2;
    std::int32_t piece_count = 0;
    std::array<RumblePiece, rumble_max_pieces> pieces = {};
};

// The fixed-shape rows of ACTION 6.1 (the landing is parametric: FeelFeedback landing_*). JSON keys:
// rumble_pattern_key. Rows authored per person (calmed, a reunion) and the story rows (the reserved peak,
// F's clock) are not here: their phases add them.
enum class RumblePatternId : std::uint8_t {
    Cap,
    Takeoff,               // the lab variant only (takeoff_rumble 1); ACTION: none
    Roll,
    FlameGives,
    PoleTakesCopy,
    PoleTakesFromYounger,
    DryTock,
    Refused,
    Iron,                  // a sweep on iron or a sign (ring + hitch)
    PlantOrdinary,
    PlantPerfect,
    VaultPlant,
    VaultTick,
    VaultPerfectRelease,
    Bell,
    KaraltiWrongHour,
    KaraltiLift,
    KaraltiReach,
    KaraltiCloses,
    SocketPlant,
    SocketHoodOpen,
    PerfectHoldClick,
    SocketRelease,
    ActionPeak,
    Exhale,
    Count
};
constexpr std::size_t rumble_pattern_count = static_cast<std::size_t>(RumblePatternId::Count);

// The ACTION 6.1 values (the compiled defaults; equal to feel.json "feedback.patterns").
std::array<RumblePattern, rumble_pattern_count> rumble_pattern_defaults();
std::string_view rumble_pattern_key(RumblePatternId id);   // "plant_perfect"

// Every scalar tunable of the feedback. [lab] = not stated by ACTION (an engineering choice).
// The largest hitstop_many_count the loader accepts: st_feedback remembers feedback_contact_memory (8)
// freeze contacts, so a count above 8 + 1 could never take effect (st_feedback.h checks this).
constexpr std::int32_t feel_hitstop_many_count_max = 9;

struct FeelFeedback {
    // 6.1 the mixer
    float level_floor = 0.12f;               // below it a motor sends 0 (re-measured in PC round 0)
    std::int32_t pulse_floor_low_ms = 67;    // a low-motor pulse lasts at least this (delivered ms; 8 steps)
    std::int32_t pulse_floor_high_ms = 33;   // a high-motor pulse lasts at least this (4 steps)
    float duck_level = 0.30f;                // a class-3 pattern ducks classes 0-1 to this ...
    std::int32_t duck_steps = 18;            // ... for this many steps from its start
    std::int32_t silence_steps = 36;         // after a peak / an exhale: classes 0-1 silent this long
    std::int32_t link_bonus_from = 2;        // the link bonus starts at this link
    float link_bonus_high = 0.02f;           // + per link on the high motor ...
    float link_bonus_low = 0.016f;           // ... and on the low motor
    float link_bonus_high_cap = 0.10f;
    float link_bonus_low_cap = 0.08f;
    float strength_weight = 0.0f;            // [lab] how much StrikeEvent::strength scales a pattern:
                                             // scale = 1 - weight (1 - strength). 0 = every pattern plays as
                                             // ACTION 6.1 and the phase 0 page wrote it (the grade is already
                                             // the pattern: plant ordinary / perfect); 1 = scaled by strength
    // 6.1 the landing: L = low_base + low_gain k, hold hold_base + hold_gain k, release; H from a hard landing;
    // k = clamp((v - k_from) / k_span, 0, 1); nothing below min_speed
    // the rework (2026-12-01): the same fall heights as pass J's under the fall of 107 m/s^2 with a terminal 18 m/s
    // (the body's own integrator, a walk-off from rest): nothing below a 0.355 m fall (8.65 m/s), k from a 0.80 m fall
    // (13.11 m/s), full at the terminal speed (a fall of 1.5 m and more; pass J's "full at 2.0 m" is past it)
    float landing_min_speed = 8.6f;
    float landing_k_from = 13.1f;
    float landing_k_span = 4.9f;
    float landing_low_base = 0.15f;
    float landing_low_gain = 0.55f;
    float landing_hold_base = 8.0f;
    float landing_hold_gain = 8.0f;
    std::int32_t landing_release = 6;
    float landing_high = 0.20f;
    std::int32_t landing_high_hold = 4;
    std::int32_t takeoff_rumble = 0;         // 1 = the lab variant (take-off H 0.15 hold 4); ACTION: none
    // R2 (the designer, 2026-11-28): a landing that the body made light because it follows a spring thumps at
    // most this times an ordinary landing at the same speed and this times the spring's own pulse, per motor
    // (so always strictly under it). Below 1: the loader refuses 1 and more.
    float spring_landing_factor = 0.6f;

    // 6.2 / A8 hit-stop: steps, even, 0 or >= hitstop_min (a load error otherwise)
    std::int32_t hitstop_dry_tock = 4;
    std::int32_t hitstop_iron = 4;           // also a swinging sign [lab: a sign is iron]
    std::int32_t hitstop_refused = 4;
    std::int32_t hitstop_flame_gives = 6;
    std::int32_t hitstop_pole_takes = 6;
    std::int32_t hitstop_bell = 8;
    std::int32_t hitstop_plant_ordinary = 6;
    std::int32_t hitstop_plant_perfect = 8;
    std::int32_t hitstop_vault_plant = 4;
    std::int32_t hitstop_hook_catch = 4;
    std::int32_t hitstop_socket_release = 12;
    std::int32_t hitstop_perfect_hold_release = 16;
    std::int32_t hitstop_min = 4;            // A8.4: 4 or more, or 0
    std::int32_t hitstop_repeat_window = 30; // a second contact within this gets max(min, half, even)
    std::int32_t hitstop_many_window = 60;   // hitstop_many_count contacts within this get min each
    std::int32_t hitstop_many_count = 3;     // at most feel_hitstop_many_count_max (st_feedback remembers 8)
    std::int32_t hitstop_cap = 16;           // at most this many frozen steps ...
    std::int32_t hitstop_cap_window = 120;   // ... in any rolling window of this many steps
    float shiver_amplitude = 0.006f;         // A8.3 m, decaying to 0 over the freeze

    // 6.3 camera kicks (one cycle: out on the contact step, back over kick_steps) and trauma shake
    float kick_plant = 0.025f;               // m down
    float kick_sweep = 0.010f;               // m along the strike
    float kick_vault_release = 0.020f;       // m back
    float kick_hard_landing = 0.030f;        // m down (>= the body's hard landing speed)
    std::int32_t kick_steps = 10;
    float kick_cap = 0.040f;                 // m, the summed kicks never exceed it
    float trauma_bell = 0.15f;
    float trauma_peak = 0.30f;
    float trauma_decay = 0.3f;               // [lab] trauma lost per second (a bell's 0.15 settles in 0.5 s)
    float shake_max_offset = 0.040f;         // [lab] m at trauma 1 (offset = trauma x this), within the cap
    float shake_max_roll_deg = 0.30f;        // deg at trauma 1 (6.3 cap 0.3 deg)
    float shake_noise_hz = 12.0f;            // [lab] value-noise rate

    // 6.5 keyboard substitutes (stay on for pad players too)
    std::int32_t sub_bass_min_ms = 60;       // the sub-bass layer under a low-motor pulse lasts 60..150 ms
    std::int32_t sub_bass_max_ms = 150;
    float sub_bass_hz_light = 80.0f;         // at a weak pulse ...
    float sub_bass_hz_heavy = 40.0f;         // ... at a full one (40-80 Hz)
    std::int32_t flash_frames = 2;           // the emissive flash on the struck polished spot (rendered frames)

    std::array<RumblePattern, rumble_pattern_count> patterns = rumble_pattern_defaults();
};

// ---- the strike and the plant (feel lab phase B; ACTION 2.5, A2, A3, A9, A10.3, the cap, the put-out) ----
// Read by Core/st_strike. Angles in degrees of the facing horizontal (+ up); timers in steps at 120 Hz.
struct FeelStrike {
    // 2.5 the sweep, grounded and airborne (A2.1)
    std::int32_t sweep_startup_steps = 3;
    std::int32_t sweep_active_steps = 8;
    std::int32_t sweep_recovery_steps = 14;
    std::int32_t sweep_rearm_steps = 6;   // the next strike may start this many steps into recovery
    float sweep_run_mult = 0.85f;         // grounded: she keeps running at 85 % (an upper-body layer)
    float shoulder_height = 1.076f;       // m above the feet: the arc's centre (ruling 3: 0.78 x 1.38 with her body;
                                          // the radii and angles below are world numbers and stay)
    float ground_radius = 1.75f;          // m
    float ground_lo_deg = -35.0f;
    float ground_hi_deg = 80.0f;
    float air_radius = 1.90f;             // m
    float air_lo_deg = -75.0f;
    float air_hi_deg = 40.0f;
    float air_falling_centre_deg = -30.0f;  // the centre used for choosing while vy < 0 (else the arc's middle)
    // A2.2 / A2.3 choosing
    float ahead_bonus_deg = 10.0f;        // a target ahead of her motion
    float ahead_min_speed = 0.5f;         // [lab] m/s: when slower, "her motion" is her facing
    float overwrite_margin_deg = 10.0f;   // A2.3
    // A2.6 the hitch
    float hitch_vy = 3.8f;                // m/s: vy = max(vy, this), once per fixture per breath (the rework: rises the
                                          // old 0.115 m under the rise gravity 57.6 and the hang band 1.0 m/s x 0.6;
                                          // pass J's 2.8 was for 32.0, the first 1.8 for 14.3)
    // 2.5 / A3 the plant
    std::int32_t plant_startup_steps = 2; // the pose's lead-in; the capsule looks from the press step, so a
                                          // press on the resolve step is perfect (A3.5's "0 steps before")
    std::int32_t plant_seek_steps = 30;
    std::int32_t plant_latch_steps = 60;  // A3.2
    float plant_depth = 1.10f;            // m: the capsule straight down from her feet
    float plant_half_width = 0.45f;       // m sideways (also the latch's hold, A3.2)
    float plant_resolve_height = 0.15f;   // m: feet within this above the iron's top resolve (A3.3)
    float plant_apex_ordinary = 1.00f;    // m above the iron's top (A3.4)
    float plant_apex_perfect = 1.35f;
    float plant_vx_keep = 0.9f;           // ordinary: vx x 0.9
    float plant_perfect_vx_add = 0.4f;    // perfect: keeps vx and adds this ...
    float plant_perfect_vx_cap = 4.4f;    // ... capped at max(this, the breath's run cap)
    std::int32_t plant_perfect_steps = 10;  // A3.5: the press 0..this many steps before the resolve step
    // R2 (the designer, 2026-11-28; DIRECTOR_NOTES 22): a landing that follows a spring (a plant resolved in the
    // same airborne stretch) is light up to this fall in metres below the stretch's apex, a perfect spring's
    // extra height (plant_apex_perfect - plant_apex_ordinary) not counted; beyond it the ordinary rule applies
    float spring_light_fall = 1.6f;
    // A10.3 the check-swing
    float check_swing_margin = 0.25f;     // m around the arc / the capsule
    std::int32_t gather_steps = 30;       // 0.25 s, no contact
    // 2.2 / 2.5 the cap and the put-out (R10)
    std::int32_t cap_steps = 8;           // the thumb flick (presentation)
    std::int32_t put_out_steps = 72;      // the cap held 0.6 s
    float put_out_range = 1.2f;           // m, horizontal, to a lamp's flame or Lokum's
    float put_out_height = 3.2f;          // [lab] m: the flame at most this far above her feet (the pole reaches it)
    float standing_speed = 0.5f;          // A13.1: standing fire acts need her slower than this
    // A9.2 / A9.3 / A10.6 the read
    float polish_min = 0.12f;             // m: every strike point's polished patch (check_strike_world)
    float window_clear = 1.5f;            // m: no strike point this near an occupied window
    std::int32_t glint_steps = 4;         // the 2-frame (60 Hz) glint on entering strike reach
    float glint_lookahead = 0.4f;         // s: the soft glint on plant points the capsule will meet
    // presentation of the struck (A8.3: lamps, bells and signs swing on their brackets 2-3 s)
    float swing_impulse = 0.9f;           // [lab] rad/s given by a contact, along the strike
    float swing_frequency = 0.9f;         // [lab] Hz
    float swing_decay = 2.5f;             // [lab] s to fall below 5 %
    // StrikeEvent::strength (st_strike_events.h)
    float edge_strength = 0.7f;           // [lab] a sweep contact at the arc's edge (1.0 at its centre)
    float plant_ordinary_strength = 0.75f;  // [lab] (perfect 1.0)
    // 2.5 / A4 the vault (pass M; on the ground: running, down + X)
    float vault_min_speed = 2.6f;         // m/s: slower, down + X is an ordinary sweep (A4.4)
    std::int32_t vault_plant_steps = 8;   // the plant ...
    std::int32_t vault_pivot_steps = 24;  // ... and the pivot; she leaves the ground on step plant + pivot (32)
    std::int32_t vault_vertical_step = 12;  // the pole's vertical: this pivot step (the tick and the creak)
    std::int32_t vault_perfect_steps = 5; // A4.2: the held jump within +- this many steps of the vertical
    // m above the ground she planted on (feet). The rework (2026-12-01): re-derived for its fall (107 m/s^2, terminal 18)
    // and the 6.0 m/s run so the vault still clears what pass M measured it for (ACTION 2.5): an ordinary vault 3.0 m
    // lip to lip (it clears up to 3.34 m), the 3.6 m landing only a perfect one (up to 3.70 m). Pass M: 1.60 / 1.85.
    float vault_apex = 2.08f;
    float vault_apex_perfect = 2.40f;
    float vault_perfect_vx_add = 0.3f;    // m/s added to the kept forward speed by a perfect vault
    float vault_headroom = 2.4f;          // m of free height over the vault's path
    float vault_path_clear = 3.3f;        // [lab] m: the path beyond the take-off (the ordinary clear) for the
                                          // headroom and A4.5's living check
    float vault_living_clear = 1.0f;      // A4.5: a living thing this near the path makes it a plain jump
    // A7 the breath (pass M; read by Core/st_breath)
    std::int32_t breath_step_steps = 24;  // A7.4: a landing survives a take-off within this many steps
    std::int32_t breath_roll_keep_steps = 24;  // A7.4: a roll keeps the breath its whole length plus this
    std::int32_t breath_answer_every = 4;      // A7.7: the place answers at every 4th link
    std::int32_t breath_return_steps = 72;     // A7.6: the run cap (and the ribbon) return over 0.6 s
    float ribbon_per_link = 0.35f;        // A7.6 presentation: the ember ribbon's length per link (m) ...
    float ribbon_max = 2.5f;              // ... and its cap
};

struct Feel {
    std::int32_t version = 1;
    FeelBody body;
    FeelStrike strike;         // phase B (ACTION 2.5, A2, A3); the file's "strike" section
    FeelFeedback feedback;     // phase B (ACTION 6); the file's "feedback" section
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

// The same for "strike" (FeelStrike, keys in file order). parse_feel reads the optional top-level
// "strike" object: a missing key warns and keeps its compiled default; an unknown key, a non-number or
// a value out of range is an error (nothing applied).
std::size_t feel_strike_field_count();
FeelFieldInfo feel_strike_field(std::size_t i);
float feel_strike_get(const FeelStrike& s, std::size_t i);
bool feel_strike_set(FeelStrike& s, std::size_t i, float v);
bool feel_strike_equal(const FeelStrike& a, const FeelStrike& b);
std::string feel_strike_diff(const FeelStrike& a, const FeelStrike& b);
void append_feel_strike_lines(std::string& out, const FeelStrike& s);

// The same for the scalar feedback fields (keys inside "feedback", file order).
std::size_t feel_feedback_field_count();
FeelFieldInfo feel_feedback_field(std::size_t i);
float feel_feedback_get(const FeelFeedback& f, std::size_t i);
bool feel_feedback_set(FeelFeedback& f, std::size_t i, float v);
// Scalars and every pattern piece.
bool feel_feedback_equal(const FeelFeedback& a, const FeelFeedback& b);
std::string feel_feedback_diff(const FeelFeedback& a, const FeelFeedback& b);
void append_feel_feedback_lines(std::string& out, const FeelFeedback& f);

}  // namespace st
