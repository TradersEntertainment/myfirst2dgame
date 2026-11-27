// st_rumble_page.h - the rumble test page of the feel lab, phase 0 (docs/handoff/briefs/feel_lab.md,
// "Phase 0 - rumble", point 2): pure logic. Given the frame time and the page's key presses it gives
// the two motor levels to send this frame (low = the heavy motor, high = the thin motor), the page's
// text lines (Turkish first, English second) and the name of what is playing.
//
// What the page plays, one item at a time (the owner or the PC helper steps through them):
//   - each motor alone at 0.10, 0.20 ... 0.90 (one second each);
//   - pulses of 33 / 45 / 67 / 90 ms on each motor (three pulses half a second apart; at 1/120 s
//     steps these are 4 / 5 / 8 / 11 steps = 33.3 / 41.7 / 66.7 / 91.7 ms);
//   - every pattern of docs/design/ACTION.md section 6.1, one by one, with its name (rows whose pattern
//     is "none" / "nothing" are listed as silent items, so the table is complete).
// Nothing below the floor is ever sent: a level under the page's floor becomes 0 (the mixer's rule of
// ACTION 6.1, default floor 0.12). The floor can be cycled 0.12 -> 0.08 -> 0.05 so the helper can play
// the 0.10 rung, which the default floor silences on purpose. Motors are combined by max, never by sum.
//
// Time runs in fixed steps of 1/120 s (step_s), accumulated from the frame dt in integer ticks, so
// the page is deterministic: the same dt sequence and the same keys give the same levels bit for bit.
// The levels reported for a frame are the per-motor maximum over the steps that frame ran, so a 4-step
// pulse is never lost, even at 30 frames per second. A frame that runs no step (above 120 fps) sends
// the level of the step about to run while an item plays, so the motors never stop and restart
// mid-pattern.
// What the pad really receives is whole frames: the page measures every delivered pulse (frames and
// their summed dt) so the floor the owner names is the duration delivered, not the label.
//
// No pattern of ACTION 6.1 is named on the page (the director's decision 3, 2026-11-27: no teaching
// text before a gate): the page shows each as a number with its motor levels and duration ("Desen 31
// - agir en cok 0,25 - ince en cok 0,20 - 0,45 s") and the ACTION 6.1 shape line; the real names of
// every pattern, those of later phases' verbs included, go to the log only (playing_name). The
// ladder and the pulses keep their names: they say only which motor, how strong, how long.
//
// Portable C++17/20 (TECH_SPEC 4.1): standard library only, no exceptions / RTTI / locale functions /
// macros. The shell owns the keys and the motors (Shell/SunturnPlayerController: SetMotorLevels,
// StopMotors); this file owns nothing engine-side. Tests: native/demo/test_rumble_page.cpp.
#pragma once

#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace stdemo {

constexpr float rumble_step_s = 1.0f / 120.0f;
constexpr float rumble_default_floor = 0.12f;      // ACTION 6.1 "mixer floor 0.12"
constexpr std::int32_t rumble_floor_count = 3;      // 0.12, 0.08, 0.05 (cycled with RumblePageKeys::floor)
constexpr std::int32_t rumble_max_segments = 8;     // envelope pieces per item
constexpr std::int32_t rumble_gap_steps = 72;       // silence between items in "play all" (0.6 s)
constexpr std::int32_t rumble_max_steps_per_update = 240;   // a frame longer than 2 s is cut to 2 s
constexpr std::int64_t rumble_ticks_per_step = 1000;        // the frame-time accumulator's integer unit
constexpr std::int64_t rumble_ticks_per_second = 120 * rumble_ticks_per_step;

enum class RumbleMotor : std::uint8_t { Low, High };   // low = large / heavy, high = small / thin

// Which lab phase an item belongs to (for the log and the report; the page names none of the patterns).
enum class RumblePhase : std::uint8_t { Zero, A, B, C, D, Game };

enum class RumbleItemKind : std::uint8_t {
    Level,     // one motor alone at a constant level
    Pulse,     // short pulses on one motor
    Pattern,   // an ACTION 6.1 pattern
    Silent     // an ACTION 6.1 row whose pattern is "none" / "nothing"
};

// One envelope piece on one motor, in steps from the start of the item:
// attack (linear from `from` to `peak`), hold at `peak`, release (linear to 0).
// An attack of 0 starts at `peak` at once.
struct RumbleSegment {
    RumbleMotor motor = RumbleMotor::Low;
    std::int32_t start = 0;
    float from = 0.0f;
    float peak = 0.0f;
    std::int32_t attack = 0;
    std::int32_t hold = 0;
    std::int32_t release = 0;
};

struct RumbleItem {
    RumbleItemKind kind = RumbleItemKind::Pattern;
    RumblePhase phase = RumblePhase::Zero;
    std::string name_tr;        // UTF-8
    std::string name_en;
    std::string shape;          // the ACTION 6.1 notation, e.g. "H 0.45 hold 4, gap 4, H 0.20 hold 4"
    std::int32_t length = 0;    // steps the item plays (after its last segment ends, the item is over)
    std::int32_t segment_count = 0;
    std::array<RumbleSegment, rumble_max_segments> segments = {};
};

// The page's items in their fixed order (built once; the same on every call).
const std::vector<RumbleItem>& rumble_items();
// The raw (unfloored) level of one motor at step `step` of an item (0 outside the item).
float rumble_item_level(const RumbleItem& item, RumbleMotor motor, std::int32_t step);
// The floor values the page cycles through.
float rumble_floor_value(std::int32_t index);
// Is the item's real name shown on the page (the ladder and the pulses only)?
bool rumble_item_named_on_page(const RumbleItem& item);
// What the page shows for item `index`: the ladder's / pulses' names, or "Desen N" with levels and length.
std::string rumble_item_label_tr(std::int32_t index);
std::string rumble_item_label_en(std::int32_t index);

// Edges (true for one frame when the key went down). The shell maps the pad and the keyboard onto
// these; see the key lines of the page (and the report of feel lab phase 0) for the map.
struct RumblePageKeys {
    bool toggle = false;   // open / close the page (closing stops the motors)
    bool next = false;     // next item (wraps)
    bool prev = false;     // previous item (wraps)
    bool play = false;     // play the current item from its start; while playing: stop
    bool play_all = false; // play every item in order from the current one; again: stop
    bool floor = false;    // cycle the floor 0.12 -> 0.08 -> 0.05
};

struct RumbleOutput {
    float low = 0.0f;              // 0, or floor..1: what to send this frame
    float high = 0.0f;
    std::int32_t steps = 0;        // fixed steps this frame ran
    bool playing = false;
    std::int32_t item = 0;         // index into rumble_items()
    bool held = false;             // a frame that ran no step: the previous frame's levels repeated
};

// A pulse as the pad received it: consecutive frames with a level above 0 on one motor.
struct RumbleDelivered {
    std::int32_t frames = 0;       // frames the motor was sent a level
    std::int64_t us = 0;           // their summed frame time (microseconds)
};

class RumblePage {
public:
    RumblePage();

    // One frame: apply the key edges, then run the fixed steps that `dt` (seconds) completes.
    // Returns the motor levels to send this frame (0 / 0 while closed or idle).
    RumbleOutput update(float dt, const RumblePageKeys& keys);

    bool is_open() const { return open_; }
    bool is_playing() const { return playing_; }
    bool is_playing_all() const { return play_all_; }
    std::int32_t current_item() const { return item_; }
    std::int32_t item_step() const { return step_; }
    float current_floor() const { return rumble_floor_value(floor_index_); }
    const RumbleOutput& last_output() const { return out_; }
    // A pulse ended on this frame on that motor (the log writes what was delivered).
    bool pulse_ended(RumbleMotor motor) const { return ended_[motor == RumbleMotor::Low ? 0u : 1u]; }
    // The last pulse delivered on that motor (frames and time).
    const RumbleDelivered& last_delivered(RumbleMotor motor) const { return delivered_[motor == RumbleMotor::Low ? 0u : 1u]; }

    // "<name_tr> / <name_en>" of the item playing, empty when nothing plays (for the log).
    std::string playing_name() const;
    // The page's text, Turkish line first and its English line right after it, top to bottom.
    void text_lines(std::vector<std::string>& out) const;

    // Puts the page back to its start (closed, item 0, floor 0.12, nothing playing).
    void reset();

private:
    void step_once(float& max_low, float& max_high);
    void note_delivered(float low, float high, std::int64_t frame_us);
    void start_item(std::int32_t index);

    bool open_ = false;
    bool playing_ = false;
    bool play_all_ = false;
    std::int32_t item_ = 0;
    std::int32_t step_ = 0;          // step within the current item
    std::int32_t gap_left_ = 0;      // play all: silent steps left before the next item
    std::int32_t floor_index_ = 0;
    std::int64_t carry_ticks_ = 0;   // time not yet turned into steps (rumble_ticks_per_step per step)
    RumbleOutput out_;
    std::array<RumbleDelivered, 2> on_ = {};         // the pulse running now, per motor (low, high)
    std::array<RumbleDelivered, 2> delivered_ = {};  // the last finished pulse, per motor
    std::array<bool, 2> ended_ = {};
};

}  // namespace stdemo
