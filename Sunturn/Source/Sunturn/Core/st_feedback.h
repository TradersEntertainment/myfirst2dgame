// st_feedback.h - the feedback of the action layer: hit-stop, the rumble mixer, camera kicks and shake,
// and the keyboard substitutes. Feel lab phase B (docs/handoff/briefs/feel_lab.md); design
// docs/design/ACTION.md A8 (hit-stop), 6.1 (rumble and the mixer), 6.2 (the hit-stop table), 6.3 (camera),
// 6.5 (keyboard and mouse players), 6.6 (options). Every number lives in feel.json "feedback"
// (st_feel.h FeelFeedback); tests: native/tests/test_feedback.cpp (rule numbers in their names).
//
// It consumes exactly the events of the strike (st_strike_events.h, owned by st_strike) and of the body
// (st_body.h BodyEvents: landings, rolls, take-off) and never changes them. It feeds no rule (A7.12, K7):
// the game reads from it only whether a step is frozen; everything else is presentation.
//
// The loop, one fixed step (1/120 s) at a time:
//
//     const bool frozen = feedback_begin_step(fb);           // A8.1: is this step a hit-stop step?
//     if (frozen) {
//         hold_body(body, input, tuning);                    // presses buffered, nothing moves
//     } else {
//         step_body(...); step the strike ...;                // the world step
//         feedback_strike_events(fb, feel.feedback, strike_events, ctx);
//         feedback_body_events(fb, feel.feedback, body_events, ctx);
//     }
//     feedback_end_step(fb, feel.feedback, options, step_in, out);   // every step, frozen or not
//
// - A freeze asked for by this step's contacts begins on the next step (the contact step itself has
//   moved: input beats animation). Contacts of one step are one freeze (the longest asked) and count
//   as one contact for A8.4's repeats.
// - [lab reading, accepted as such by the designer: DIRECTOR_NOTES 22.4] A8.4's windows (the repeat window
//   of 30, the many window of 60 and the rolling cap's 120) count PRESENTATION steps (FeedbackState::clock,
//   frozen steps included), not world steps. ACTION does not say which clock; this is the lab's reading.
// - The rumble envelopes, ducking, silences, kicks' decay windows and the presentation clock run on
//   every step, frozen or not (A8.1: "rumble envelopes and audio keep running"); the camera kick holds
//   its pose while frozen (the impact holds) and resumes after it. The flame keeps animating (A8.2):
//   FeedbackOut::presentation_step always advances, FeedbackOut::world_advanced says whether gameplay
//   time did.
// - Determinism: integer step clocks, float arithmetic in a fixed order, no std::pow / sin. The same
//   events on the same steps give byte-equal outputs (append_feedback_trace), on every configuration.
//   The hit-stop setting (On / Reduced / Off) changes only which steps are frozen (A8.5); no rule reads it.
//
// Portable C++17/20 (TECH_SPEC 4.1). No allocation in the step functions.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>

#include "st_body.h"
#include "st_feel.h"
#include "st_math.h"
#include "st_strike_events.h"

namespace st {

constexpr std::int32_t feedback_max_voices = 16;    // patterns sounding at once
constexpr std::int32_t feedback_max_cues = 8;       // presentation cues raised in one step
constexpr std::int32_t feedback_max_kicks = 4;
constexpr std::int32_t feedback_history_steps = 600;  // >= the largest hitstop_cap_window the loader accepts
constexpr std::int32_t feedback_contact_memory = 8;   // freeze contacts remembered for A8.4's repeats
static_assert(feedback_contact_memory + 1 >= feel_hitstop_many_count_max,
              "the loader must not accept a hitstop_many_count the contact memory cannot reach");

// 6.6 Vuruş donması: Açık / Azaltılmış / Kapalı. Recorded in the replay header (A8.5).
// [lab] Reduced halves each freeze and the rolling cap (both even, >= hitstop_min): at most 8 frozen steps in
// any 120, and on 32 random barrages it froze no more than On (test feedback_A8_5_reduced_never_freezes_more_than_on).
enum class HitstopSetting : std::uint8_t { On, Reduced, Off };
std::string_view hitstop_setting_name(HitstopSetting s);   // "on" / "reduced" / "off"

// 6.6 rumble categories: Darbe (strikes), Hareket (body), Dünya (fire, bells, sockets), Hikâye (story).
enum class RumbleCategory : std::uint8_t { Strike, Body, World, Story, Count };

// The player's options (6.6). Not in feel.json: the options menu owns them; defaults = everything on.
struct FeedbackOptions {
    bool rumble_on = true;                         // Titreşim
    float rumble_strength = 1.0f;                  // Titreşim gücü 0..1.5 (after the mix; the floor still applies)
    std::array<bool, static_cast<std::size_t>(RumbleCategory::Count)> categories = {true, true, true, true};
    HitstopSetting hitstop = HitstopSetting::On;   // Vuruş donması
    float camera_shake = 1.0f;                     // Kamera sarsıntısı 0..10 as 0..1 (kicks and trauma shake)
};

// Where this step's events happened (phase C's breath and hush volumes fill it; phase B: links 0).
struct FeedbackContext {
    std::int32_t links = 0;    // the breath's link count with this step's contacts counted (A7.2)
    bool hush = false;         // the contacts lie inside a hush volume (A7.11): no rumble, no hit-stop
    Vec2 origin;               // her shoulder: a sweep's kick points from here to the contact (6.3)
};

// Per-step state the mixer must obey (6.1: "zero at once on pause, focus loss and inside a hush volume").
struct FeedbackStepInput {
    bool paused = false;
    bool focus_lost = false;
    bool in_hush = false;      // she stands inside a hush volume
};

enum class KickKind : std::uint8_t { None, Plant, Sweep, VaultRelease, HardLanding };

// What one event asks for (ACTION 6.1 / 6.2 / 6.3 / 6.5). Pure; see feedback_row.
struct FeedbackRow {
    bool rumble = false;
    RumblePatternId pattern = RumblePatternId::Cap;
    RumbleCategory category = RumbleCategory::Strike;
    bool contact = false;          // a contact: the link bonus applies (6.1), a freeze may be asked
    std::int32_t hitstop = 0;      // steps (6.2), before A8.4's repeat rules and the cap
    KickKind kick = KickKind::None;
    float trauma = 0.0f;           // 6.3 trauma shake (bells)
    bool vertical_shiver = false;  // A8.3: a plant shivers up and down, a sweep sideways
};

// The row of a strike event (the mapping of st_strike_events.h onto ACTION 6.1 / 6.2):
//   Contact by StrikeContact: FlameGives, PoleTakesCopy, PoleTakesFromYounger, DryTock, Refused, Iron,
//     Bell, Sign (= iron), KaraltiLift / KaraltiWrongHour (0 freeze, no kick: no body contact, A11.6 / A11.8),
//     PlantOrdinary / PlantPerfect (as PlantResolve);
//   PlantResolve: plant ordinary / perfect by `perfect`; Refuse: the "no" shape;
//   Cap: the hood flick; PutOut: the hood flick again, no freeze [lab: 6.1 has no row];
//   PlantLatch, Kindle, Hitch, CheckSwing, Whiff: nothing (the contact that comes with them carries the
//   feedback; a whiff and a check-swing have none, A2.7 / A10.3).
FeedbackRow feedback_row(const StrikeEvent& e, const FeelFeedback& t);

// The landing pattern of 6.1 for an impact speed: L = base + gain k, hold base + gain k (rounded),
// release; H from a hard landing (hard = the body's landing class, so the line moves with the body's
// threshold); nothing below landing_min_speed (piece_count 0).
RumblePattern landing_pattern(const FeelFeedback& t, float speed, bool hard);
// R2 (the designer, 2026-11-28): the landing that follows a spring (BodyEvent::spring != 0: the body made it
// light): the light landing pattern at `speed` with each motor's peak set to spring_landing_factor x the
// smaller of its own peak and the spring's played peak on that motor (spring_low / spring_high), so it is at
// most 0.6 of an ordinary landing at that speed and strictly under the spring's own pulse.
RumblePattern spring_landing_pattern(const FeelFeedback& t, float speed, float spring_low, float spring_high);

// The raw level of one motor at step `step` of a pattern (the rumble page's arithmetic, bit for bit).
float rumble_pattern_level(const RumblePattern& p, FeedbackMotor m, std::int32_t step);
// Steps until the pattern's last piece ends.
std::int32_t rumble_pattern_length(const RumblePattern& p);
// The highest raw level of one motor over the whole pattern.
float rumble_pattern_peak(const RumblePattern& p, FeedbackMotor m);

// 6.1 link bonus on each motor for a link count (0 below link_bonus_from).
float link_bonus(const FeelFeedback& t, FeedbackMotor m, std::int32_t links);

// A8.4 even rounding: the largest even number <= v (v >= 0).
std::int32_t even_down(std::int32_t v);

// ---- presentation cues (6.5 keyboard substitutes, 6.1 log) ----
enum class FeedbackCueKind : std::uint8_t {
    Pattern,   // a rumble pattern started (pattern; low_peak / high_peak after bonus; for the log and measures)
    SubBass,   // 6.5: a low-motor pulse's sub-bass layer in the contact sound (strength, hz, duration_ms)
    Flash,     // 6.5: the emissive flash on the struck polished spot (point, at, frames, delay): one per
               // high-motor piece, so the refusal's two high pulses flash twice (the "no" by sight)
    Swell,     // 6.5: a swell's warm bloom on the flame and a faint vignette breath (attack / hold / release)
};

struct FeedbackCue {
    FeedbackCueKind kind = FeedbackCueKind::Pattern;
    RumblePatternId pattern = RumblePatternId::Cap;
    bool landing = false;          // Pattern / SubBass of a landing (not in the pattern table)
    std::uint8_t spring = 0;       // a landing's: 1 / 2 = after an ordinary / perfect spring (R2's thump)
    std::int32_t point = -1;       // strike point (-1 none)
    Vec2 at;
    float strength = 0.0f;         // SubBass, Swell: 0..1
    float low_peak = 0.0f;         // Pattern
    float high_peak = 0.0f;
    float hz = 0.0f;               // SubBass
    std::int32_t duration_ms = 0;  // SubBass
    std::int32_t frames = 0;       // Flash: rendered frames
    std::int32_t delay = 0;        // Flash: world steps after this one that the flash begins (its piece's start)
    std::int32_t attack = 0;       // Swell, steps
    std::int32_t hold = 0;
    std::int32_t release = 0;
};

// ---- the state ----
struct RumbleVoice {
    bool active = false;
    RumblePattern pattern;         // with the link bonus and the strength scale already applied
    std::int32_t rumble_class = 2;
    RumbleCategory category = RumbleCategory::Strike;
    std::int32_t age = 0;          // step of the pattern playing next
    std::int32_t length = 0;
    std::uint32_t started = 0;     // clock of its start (oldest is replaced first when full)
};

struct CameraKick {
    bool active = false;
    Vec2 offset;                   // full displacement at age 0 (m)
    std::int32_t age = 0;
};

struct FeedbackState {
    std::uint32_t clock = 0;       // every step, frozen or not (the presentation clock)
    std::uint32_t world_steps = 0; // steps the world advanced

    // hit-stop (A8)
    std::int32_t freeze_left = 0;  // frozen steps still to come (the current one included once begun)
    bool frozen_now = false;       // set by feedback_begin_step
    std::array<std::uint8_t, feedback_history_steps> frozen_history = {};   // by clock % size
    std::array<std::uint32_t, feedback_contact_memory> contact_clock = {};  // freeze contacts, newest first
    std::int32_t contact_count = 0;
    std::int32_t pending_hitstop = 0;  // the longest freeze asked by this step's contacts
    bool pending_vertical = false;
    std::int32_t pending_point = -1;
    Vec2 pending_at;
    std::int32_t shiver_total = 0;
    std::int32_t shiver_left = 0;
    bool shiver_vertical = false;
    std::int32_t shiver_point = -1;
    Vec2 shiver_at;

    // the mixer (6.1)
    std::array<RumbleVoice, feedback_max_voices> voices = {};
    std::int32_t duck_left = 0;     // class 3 ducks classes 0-1
    std::int32_t silence_left = 0;  // classes 0-1 silent (after a peak / an exhale)
    std::array<std::int32_t, 2> on_steps = {};     // per motor (low, high): steps the motor has been on
    std::array<float, 2> on_level = {};            // the last level sent while on
    // the started patterns of this step, for de-duplication (pattern + point)
    std::array<std::int32_t, feedback_max_cues> started_key = {};
    std::int32_t started_count = 0;
    // R2: the last spring's own pulse as it was played (each motor's peak after the link bonus; 0 when it did
    // not sound, e.g. in a hush): the landing that follows the spring stays under it
    float spring_low = 0.0f;
    float spring_high = 0.0f;

    // camera (6.3)
    std::array<CameraKick, feedback_max_kicks> kicks = {};
    float trauma = 0.0f;

    // the cues of this step
    std::array<FeedbackCue, feedback_max_cues> cues = {};
    std::int32_t cue_count = 0;
    std::int32_t cues_dropped = 0;

    // per rendered frame (feedback_take_frame)
    float frame_low = 0.0f;
    float frame_high = 0.0f;
    std::int32_t frame_steps = 0;
    float last_frame_low = 0.0f;
    float last_frame_high = 0.0f;
};

// What one step gives the shell.
struct FeedbackOut {
    std::uint32_t presentation_step = 0;  // = clock before this step (always advances; flames, particles)
    bool frozen = false;           // this step was a hit-stop step (the world did not advance)
    bool world_advanced = true;
    std::int32_t freeze_started = 0;  // > 0 on the step a freeze was granted: its length (next steps)
    float low = 0.0f;              // the two motor levels of this step (0, or floor..1)
    float high = 0.0f;
    Vec2 camera_offset;            // kicks + trauma shake, metres in the play plane, capped (6.3)
    float camera_roll_deg = 0.0f;  // trauma shake roll, capped
    Vec2 shiver;                   // A8.3 offset of the struck object this step (0 when not frozen)
    std::int32_t shiver_point = -1;
    std::array<FeedbackCue, feedback_max_cues> cues = {};
    std::int32_t cue_count = 0;
};

// Two levels for one rendered frame (the per-motor maximum over the steps the frame ran; a frame that
// ran no step repeats the previous frame's levels, so the motors never stop mid-pattern).
struct RumbleLevels {
    float low = 0.0f;
    float high = 0.0f;
    std::int32_t steps = 0;
};

void feedback_reset(FeedbackState& s);

// A8.1: is this step frozen? Call once at the start of every step.
bool feedback_begin_step(FeedbackState& s);

// The step's events (only on a step that was not frozen). Starts patterns, asks for a freeze, kicks.
void feedback_strike_events(FeedbackState& s, const FeelFeedback& t, const StrikeEvents& events,
                            const FeedbackContext& ctx);
// Landed (by impact speed; hard = LandingClass Hard or Roll), Rolled, TookOff (the lab variant only).
void feedback_body_events(FeedbackState& s, const FeelFeedback& t, const BodyEvents& events, const FeedbackContext& ctx);

// Starts one pattern by hand (phase C/D events that have no struct yet; tools; tests). contact: the
// link bonus applies. Returns false when it was dropped (silenced class, hush, a duplicate this step).
bool feedback_play(FeedbackState& s, const FeelFeedback& t, RumblePatternId id, RumbleCategory category,
                   bool contact, std::int32_t links, float strength, std::int32_t point, Vec2 at);

// Asks for a freeze by hand (as a contact of this step would).
void feedback_request_hitstop(FeedbackState& s, std::int32_t steps, bool vertical, std::int32_t point, Vec2 at);

// The end of every step: grants this step's freeze (A8.4), mixes the two motors (6.1), moves the camera
// (6.3) and fills `out`.
void feedback_end_step(FeedbackState& s, const FeelFeedback& t, const FeedbackOptions& options,
                       const FeedbackStepInput& in, FeedbackOut& out);

// The levels to send for this rendered frame; resets the frame's maximum.
RumbleLevels feedback_take_frame(FeedbackState& s);

// Frozen steps in the last `window` steps (the current step excluded), for tests and the F1 overlay.
std::int32_t feedback_frozen_in_window(const FeedbackState& s, std::int32_t window);

// One line per step: the clock, frozen, both motor levels and the camera offset as exact float bits
// (hex), and the cues. Byte-equal across compilers for the same events (the trace equality test).
void append_feedback_trace(std::string& out, const FeedbackOut& o);

// FNV-1a 64 over every field of the state (floats as bit patterns): the hit-stop clock, the contact
// memory and frozen history that decide the next freeze, the voices, the mixer's timers, the kicks, the
// trauma, the cues and the frame levels. Records fold it into their exact digest.
std::uint64_t feedback_digest(const FeedbackState& s);
// Integers only (for the lab's tolerant digest): freeze_left, the contact count and the ages of the
// remembered contacts, and the frozen bits of the last `window` steps (hitstop_cap_window).
std::uint64_t feedback_hitstop_digest(const FeedbackState& s, std::int32_t window);

}  // namespace st
