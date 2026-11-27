// st_feel_lab.h - the FEEL LAB strip, phase A (docs/handoff/briefs/feel_lab.md): the white test rig
// that puts the body (Core/st_body.h, ACTION 2.3 and A1) in the owner's hands. A test rig, never a
// demo of the game: its code only builds the strip, feeds input to st::step_body, and turns the
// body's state into what the shell already draws (white shapes, a camera, HUD lines, two motor levels).
//
// What is here:
// - Strip: zone 1 of the brief in full (a 0.6 m wall, garden steps 3 x 0.18 m, a 1.2 m ledge to mantle,
//   a 2.4 m gap with a lower path under it, a 1.6 m and a 2.2 m drop onto flat floor, a void channel
//   with a safe foothold before it) as solid blocks; their collision (CORE_DELTA 10.2, the outline of
//   the blocks with shared edges removed); zones 2 and 3 as white set dressing only (unfinished).
// - FeelLab: the update loop around st::step_body at 1/120 s steps (A1.2) with press edges latched to
//   the first step of a frame; keys 1-5 (the two blind choices of feel.json: run-up 1 / 2, jump
//   length 3 / 4 / 5), F5 (reload feel.json), E / pad B
//   (back to the start of zone 1, while grounded); the mannequin's Tier 0 blocked poses (ACTION 9.1)
//   with one spring-chain coat tail (2.3: "the coat is the squash and stretch"); the camera (TECH_SPEC 8,
//   ACTION 6.3: 21 m, FOV 24.7, re-centre on landing, never follow the arc, look-ahead 1.0 / 2.0 m) with
//   a switch to the 14-16 m action zone (15 m); the F1 overlay's lines; the rumble test page (phase 0,
//   st_rumble_page.h) as a mode in which the body gets no input.
// - Records ("sunturn_feel_replay 1"): the input of every fixed step, the body's events, retunes
//   (presets, F5), marks with digests, written and read with the number and line helpers of the
//   maquette's replay format (st_demo_replay.h). A record replays bit for bit natively and with
//   rounded digests in the engine (-SunturnDemoReplay=<file> with -SunturnProbeFile=probe_feel).
//
// Nothing here decides a rule of the body: every "if" is about the strip, drawing, measuring or
// recording. Portable C++17/20 (TECH_SPEC 4.1), like st_demo.h. Tests: native/demo/test_feel_lab.cpp.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "Core/st_body.h"  // lint-allow(header): the lab calls the core body itself (brief: the lab's code is the game's code)
#include "Core/st_feel.h"  // lint-allow(header): see above
#include "Core/st_math.h"  // lint-allow(header): see above
#include "st_demo_replay.h"
#include "st_rumble_page.h"

namespace stdemo {

constexpr float lab_step_s = st::body_step_dt;              // 1/120 s (A1.2)
constexpr std::int32_t lab_max_steps_per_update = 30;        // a frame longer than 0.25 s runs 0.25 s
constexpr std::int32_t lab_max_update_events = 32;           // body events kept per frame (for the log)
constexpr std::int64_t lab_ticks_per_step = 1000;            // the frame-time accumulator's integer unit
constexpr std::int64_t lab_ticks_per_second = 120 * lab_ticks_per_step;
constexpr std::int32_t feel_record_format = 1;
constexpr float lab_engine_tolerance = 0.002f;               // m and m/s: events compared in the engine
constexpr std::uint32_t lab_session_mark_steps = 1200;       // a session record marks every 10 s
constexpr std::int32_t lab_max_parts = 24;                   // mannequin parts per frame
constexpr std::int32_t lab_coat_links = 4;                   // the spring-chain coat tail
// The blind choice of the phase A gate (the director's decision 2, 2026-11-27): two independent
// choices, never named on screen unless F1 is open. Keys 1 / 2: the run-up (feel.json presets of
// group "runup", 0.11 / 0.14 s); keys 3 / 4 / 5: the running jump's length (group "length", 2.25 /
// 2.5 / 2.8 m). The active pair is the preset string "<runup>+<length>"; the lab starts on 1 + 4 (the
// base values). Every switch is a record retune with its step.
constexpr std::string_view lab_start_choices = "1+4";
constexpr std::int32_t lab_choice_keys = 5;

// =================================================================================================
// The strip
// =================================================================================================

enum class StripLook : std::uint8_t {
    Chalk,       // the strip's white forms (#ECE7DD)
    Stone,       // the pale stone ground behind the play plane
    Foothold,    // the safe foothold before the void (a paler stone slab)
    Void,        // the void channel (dark)
    Dressing,    // zones 2 and 3: white set dressing, unfinished
};

struct StripBlock {
    float x0 = 0.0f;
    float x1 = 0.0f;
    float y0 = 0.0f;
    float y1 = 0.0f;
    float z0 = -0.8f;            // depth (scene z; the play plane is z = 0)
    float z1 = 1.2f;
    StripLook look = StripLook::Chalk;
    bool solid = true;           // part of the collision (only blocks across the play plane)
    bool safe = true;            // its top is authored safe ground (A14.2)
    bool round = false;          // drawn as a cylinder (dressing posts)
};

struct Strip {
    std::vector<StripBlock> blocks;
    st::Collision collision;     // built from the solid blocks (build_strip_collision) or read from JSON
    st::Vec2 start;              // feet at the start (and where E returns her)
    float zone1_x0 = 0.0f;       // zone 1: the body
    float zone1_x1 = 0.0f;
    float zone2_x1 = 0.0f;       // zone 2: iron (set dressing only in phase A)
    float zone3_x1 = 0.0f;       // zone 3: evening (set dressing only in phase A)
    float gap_x0 = 0.0f;         // the 2.4 m gap, lip to lip
    float gap_x1 = 0.0f;
    float gap_top_y = 0.0f;      // its lips' height
    float gap_low_y = 0.0f;      // the lower path under it
    float camera_x_lo = 0.0f;    // the camera's centre stays in this range
    float camera_x_hi = 0.0f;
};

// The phase A strip (the numbers in the comment block of st_feel_lab.cpp).
Strip default_strip();
// The collision of the solid blocks: each block's outline, minus the parts of its edges that touch a
// neighbour's (so floors have no seams), plus the void box. Replaces s.collision.
void build_strip_collision(Strip& s);
// Field by field, bit for bit. why: the first difference.
bool collision_equal(const st::Collision& a, const st::Collision& b, std::string& why);
bool strip_equal(const Strip& a, const Strip& b, std::string& why);
// FNV-1a 64 over the collision's bit patterns (a record names the strip it was made on).
std::uint64_t collision_hash(const st::Collision& c);

// Presentation numbers (probe_feel.json "lab"; never part of a digest, F5 reloads them).
struct LabCameraParams {
    float distance = 21.0f;        // TECH_SPEC 8: the real game camera
    float zone_distance = 15.0f;   // ACTION 6.3 / A9.3: the 14-16 m action zone (the Up / d-pad up switch)
    float height = 2.6f;           // camera above the framed path
    float target_height = 1.9f;    // the point it looks at, above the framed path
    float fov_v = 24.7f;
    float look_walk = 1.0f;        // ACTION 6.3 look-ahead walking / running (m)
    float look_run = 2.0f;
    float smooth_s = 0.6f;         // critically damped follow (TECH_SPEC 8)
    float fstop = 1.4f;            // TECH_SPEC 8: a film camera, sensor 64 mm, f/1.4
    float sensor_mm = 64.0f;
};

// Reads probe_feel.json: "collision" (CORE_DELTA 10.2, st::parse_collision), "lab" {"strip": {...},
// "camera": {...}}. Starts from default_strip() / LabCameraParams(); messages: "file:line:col: ..."
// for every problem. False: an error (out values are the defaults then).
bool read_probe_feel(std::string_view text, Strip& strip, LabCameraParams& camera, std::vector<std::string>& messages);
// The same from an already parsed root (the shell's probe loader has it).
bool read_probe_feel_value(const st::json::Value& root, Strip& strip, LabCameraParams& camera, std::vector<std::string>& messages);

// =================================================================================================
// Input, poses, camera, measures
// =================================================================================================

// What the lab reads every frame and every fixed step (ACTION 2.2). Pressed = an edge; in a frame it
// is delivered to the first fixed step that frame runs (or the next frame's, if it runs none).
struct LabInput {
    float move = 0.0f;            // -1..1 (A / D, the stick after its deadzone)
    bool walk = false;            // Left Shift (the pad walks below 0.6 deflection, in the body)
    bool down = false;            // S, or the stick in the down cone
    bool jump_held = false;       // Space / pad A
    bool jump_pressed = false;
    bool strike_held = false;     // J / LMB / pad X (phase A: only A1.4's arc lock)
    bool strike_pressed = false;
    bool cap_held = false;        // K / RMB / F / pad LB (phase A: only A1.4's arc lock)
    bool cap_pressed = false;
    bool hands_held = false;      // E / pad B (phase A: back to the start, while grounded)
    bool hands_pressed = false;
    bool pad = false;             // the last action press came from the pad (measures)
};

// ACTION 2.2 Move: the stick's circular deadzone 0.30 (no rescale: the 0.6 walk threshold stays a
// physical deflection), the vector clamped to length 1, and the blowback filter: after the stick
// was held at >= 0.6 and falls back (under 0.3, or straight past the centre), a move of the
// opposite sign within 3 steps (3 x 1/120 s, counted in whole microseconds) reads as 0, so a
// released stick that springs past the centre never turns her. Runs once per frame in the shell
// before the frame's LabInput is built; its result is what a record stores. Keyboard moves never
// pass through it (lab_move adds them after).
constexpr float stick_deadzone = 0.30f;
constexpr float stick_strong = 0.6f;          // held at least this far arms the filter
constexpr float stick_released = 0.3f;        // under this the release has happened
constexpr std::int64_t stick_blowback_us = 3 * 8333;   // 3 steps of 1/120 s

class StickShaper {
public:
    // Raw stick (x right, y up) and the frame's dt in seconds; returns the stick's move x.
    float shape(float x, float y, float dt);
    void reset();

private:
    std::int32_t armed_sign_ = 0;      // the side the stick was strongly held to, 0 none
    bool holding_ = false;             // the release happened; the hold is counting down
    std::int64_t hold_left_us_ = 0;
};

// The move the lab reads: keyboard (-1, 0, +1) plus the shaped stick, clamped to -1..1.
float lab_move(float keys_x, float stick_x);

// The frame's shell keys (edges) that are never part of a record.
struct LabFrameKeys {
    std::int32_t preset = 0;      // 1 / 2: the run-up choice; 3 / 4 / 5: the jump-length choice
    bool page_toggle = false;     // T / pad View: the rumble test page
    bool nav_left = false;        // arrows / d-pad: the page's previous / next / play all / floor;
    bool nav_right = false;       //   up also switches the camera 21 m <-> 15 m while the page is closed
    bool nav_up = false;
    bool nav_down = false;
    bool confirm = false;         // Enter: the page plays the current item (so does jump)
};

enum class PoseKind : std::uint8_t {
    Idle, Walk, Run, Skid, Rise, Apex, Fall, LandLight, LandHard, Roll, Mantle, VoidCut
};

enum class LabShape : std::uint8_t { Box, Cylinder, Sphere };
enum class LabTint : std::uint8_t { Body, BodyFar, Coat, Pole, Brass };

// One engine shape of the mannequin: base = the bottom centre of the shape in its own frame (the
// shell lifts centred shapes along their up axis), size in metres, roll = rotation in the play plane
// (degrees, +X toward +Y: the shape's up axis points along (-sin roll, cos roll)).
struct LabPart {
    std::int32_t id = 0;
    LabShape shape = LabShape::Box;
    LabTint tint = LabTint::Body;
    st::Vec3 base;
    st::Vec3 size;
    float roll_deg = 0.0f;
};

struct LabPose {
    PoseKind kind = PoseKind::Idle;
    st::Vec2 root;                // always the body's feet (no pose moves or delays the body)
    float pelvis_drop = 0.0f;     // 2.3 landing pelvis drop shown now
    std::int32_t count = 0;
    std::array<LabPart, lab_max_parts> parts = {};
};

struct CoatTail {
    std::array<st::Vec2, lab_coat_links + 1> p = {};     // p[0] = the anchor at the back of the pelvis
    std::array<st::Vec2, lab_coat_links + 1> prev = {};
    bool ready = false;
};

struct LabCameraView {
    st::Vec3 pos;
    st::Vec3 target;
    float fov_v = 24.7f;
    float focus_m = 21.0f;
    float fstop = 1.4f;
    float sensor_mm = 64.0f;
    float distance = 21.0f;
    bool zone = false;            // the 14-16 m action-zone camera is on
};

// The measures of the brief's "Records and measures" that exist in phase A (all in steps of 1/120 s).
struct LabMeasures {
    std::uint32_t steps = 0;
    std::int32_t first_move_step = -1;
    std::int32_t first_jump_step = -1;        // time to first jump
    std::int32_t first_landing_step = -1;
    std::int32_t jumps = 0;                   // TookOff Jump
    std::int32_t coyote_jumps = 0;            // TookOff CoyoteJump
    std::int32_t walk_offs = 0;
    std::array<std::int32_t, 3> landings = {};   // Light, Hard, Roll
    float max_landing_speed = 0.0f;
    std::int32_t mantles = 0;
    std::int32_t mantle_cancels = 0;
    std::int32_t rolls = 0;
    std::int32_t roll_cancels = 0;
    std::int32_t head_bumps = 0;
    std::int32_t corner_corrections = 0;
    std::int32_t turn_skids = 0;
    std::int32_t void_cuts = 0;
    std::int32_t gap_falls = 0;               // the gate: no more than two (any landing on the lower path from the lips)
    std::int32_t gap_falls_after_jump = 0;    // of those, the ones whose stretch began with a jump (a missed jump)
    std::int32_t gap_crossings = 0;
    std::int32_t returns = 0;                 // E / pad B: back to the start
    std::int32_t retunes = 0;                 // presets and F5
    std::int32_t presses_pad = 0;             // jump / strike / cap / hands presses by device
    std::int32_t presses_keys = 0;
    std::int32_t max_takeoff_latency = -1;    // steps from a jump press to its take-off (2.3: <= 1)
    std::array<std::uint32_t, 6> steps_by_choice = {};   // [1] [2] run-up, [3] [4] [5] length; [0] none chosen
    std::int32_t first_input_step = -1;       // the first step with any move or press (the gate's "10 s" zero)
    std::int32_t steps_still = 0;             // grounded, |vx| < 0.05 and no input
};

// One body event with the lab step it happened on (0-based).
struct LabEvent {
    std::uint32_t step = 0;
    st::BodyEvent e;
};

class FeelRecorder;

// =================================================================================================
// The lab
// =================================================================================================

class FeelLab {
public:
    // The strip, the starting numbers (feel.json parsed with its preset) and the text they came from
    // (for keys 1-3; may be empty: then the presets do nothing). Places the body at the start.
    void init(const Strip& strip, const st::Feel& feel, std::string_view feel_text);
    void set_camera_params(const LabCameraParams& p) { cam_params_ = p; }
    // F5: new strip collision and camera numbers keep the body where it is.
    void set_strip(const Strip& strip);

    // F5: parse new feel.json text with the current choices. False: nothing changed (report says why).
    bool reload_feel(std::string_view text, st::FeelReport& report);
    // Keys 1-5: key 1 / 2 replaces the run-up choice, 3 / 4 / 5 the length choice, the other stays.
    // False: no text, or the preset is unknown / broken (nothing changed).
    bool select_preset(std::int32_t key, st::FeelReport& report);
    // The active choices (0 when none of that group is active, e.g. a record that began on "-").
    std::int32_t runup_choice() const { return runup_choice_; }
    std::int32_t length_choice() const { return length_choice_; }
    // Sets the body's numbers (presets, F5, a record's retune); the body state carries over (st_body.h).
    void set_body_numbers(const st::FeelBody& b, std::string_view preset);
    // Back to a fresh start with these numbers (records: FeelReplay::begin): the body placed at
    // `start`, every counter, buffer, measure and the presentation reset. Nothing is recorded.
    void restart(const st::FeelBody& b, std::string_view preset, st::Vec2 start);

    // Appends one st::append_body_trace line per fixed step from now on (null: none). The brief's
    // determinism check (`feel_tool play|replay --trace feel <file>`, twice, cmp).
    void set_trace(std::string* out) { trace_ = out; }

    // Records every step, retune and mark from now on (null: none). auto_marks: a mark every
    // lab_session_mark_steps steps (a live session; never during a replay).
    void set_recorder(FeelRecorder* recorder, bool auto_marks);
    // A named capture point now (the recorder writes it with the digest).
    void mark(std::string_view name);

    // One frame: the shell keys (page, camera, presets), then the fixed steps dt completes.
    void update(float dt, const LabInput& in, const LabFrameKeys& keys);
    // Exactly one fixed step with this input (records, tools). Clears the frame's event list first
    // unless keep_events.
    void step(const LabInput& in, bool keep_events = false);

    // ---- read ----
    const st::BodyMotion& body() const { return body_; }
    const st::BodyTuning& tuning() const { return tuning_; }
    const st::FeelBody& numbers() const { return tuning_.p; }
    const std::string& preset() const { return preset_; }
    std::uint64_t feel_hash() const { return feel_hash_; }
    const Strip& strip() const { return strip_; }
    const LabPose& pose() const { return pose_; }
    const CoatTail& coat() const { return coat_; }
    const LabCameraView& camera() const { return camera_; }
    const LabMeasures& measures() const { return measures_; }
    std::uint32_t steps() const { return steps_; }
    // Body events of the last update / step (at most lab_max_update_events; dropped counts the rest).
    std::int32_t event_count() const { return event_count_; }
    std::int32_t events_dropped() const { return events_dropped_; }
    const LabEvent& event_at(std::int32_t i) const { return events_[static_cast<std::size_t>(i)]; }
    const RumblePage& page() const { return page_; }
    const RumbleOutput& rumble() const { return rumble_; }      // what to send this frame
    bool page_item_changed() const { return page_item_changed_; }
    bool camera_switched() const { return camera_switched_; }  // in the last update
    bool preset_flash() const { return preset_flash_steps_ > 0; }   // "ayar secildi" shows now
    // Which zone the camera looks at (1, 2, 3).
    std::int32_t zone_in_view() const;

    // The F1 overlay: state lines (left) and the live tunables (right), Turkish first where it is words.
    void overlay_lines(std::vector<std::string>& state, std::vector<std::string>& tunables) const;
    // Projects a scene point onto the 1920 x 1080 canvas through the lab camera (16:9). False:
    // behind the camera.
    bool project(const st::Vec3& p, float& sx, float& sy) const;

private:
    void take_events(const st::BodyEvents& ev);
    void measure_step(const LabInput& in, const st::BodyEvents& ev, bool returned, bool was_grounded);
    void step_coat();
    void build_pose();
    void step_camera(bool snap);
    void reset_presentation();

    Strip strip_;
    st::BodyTuning tuning_;
    st::BodyMotion body_;
    std::string feel_text_;
    std::string preset_;
    std::uint64_t feel_hash_ = 0;
    LabCameraParams cam_params_;
    LabCameraView camera_;
    float cam_x_ = 0.0f;
    float cam_vx_ = 0.0f;
    float cam_y_ = 0.0f;            // the framed path height (re-centred on landing)
    float cam_vy_ = 0.0f;
    float look_ = 0.0f;
    float look_v_ = 0.0f;
    bool zone_cam_ = false;
    bool camera_switched_ = false;
    LabPose pose_;
    CoatTail coat_;
    float stride_phase_ = 0.0f;
    std::int32_t preset_flash_steps_ = 0;
    std::uint32_t steps_ = 0;
    std::int32_t runup_choice_ = 0;   // 1 / 2, 0 none
    std::int32_t length_choice_ = 0;  // 3 / 4 / 5, 0 none
    std::int64_t carry_ticks_ = 0;   // frame time not yet stepped (lab_ticks_per_step per step)
    bool pending_jump_ = false;
    bool pending_strike_ = false;
    bool pending_cap_ = false;
    bool pending_hands_ = false;
    std::int32_t pending_jump_age_ = -1;   // steps since an unanswered jump press (latency measure)
    float air_start_x_ = 0.0f;
    float air_start_y_ = 0.0f;
    bool air_start_jump_ = false;   // the current airborne stretch began with a jump (measures)
    LabMeasures measures_;
    std::array<LabEvent, lab_max_update_events> events_ = {};
    std::int32_t event_count_ = 0;
    std::int32_t events_dropped_ = 0;
    RumblePage page_;
    RumbleOutput rumble_;
    bool page_item_changed_ = false;
    std::int32_t page_last_item_ = -1;
    bool page_last_playing_ = false;
    FeelRecorder* recorder_ = nullptr;
    bool auto_marks_ = false;
    std::string* trace_ = nullptr;
};

// The digest of a lab state for records: integers only (positions in mm, speeds in mm/s, the
// numbers in 1/10000), so a compiler that rounds a float differently does not break an engine replay
// unless the body really went elsewhere. FNV-1a 64.
std::uint64_t lab_digest(const FeelLab& lab);
// The exact digest (st::body_digest of the body, bit for bit): native checks only.
std::uint64_t lab_exact_digest(const FeelLab& lab);

// Names (records, logs, diagrams).
std::string_view pose_kind_name(PoseKind k);
// "landed hard 8.42 m/s" etc. for the shell's log.
std::string lab_event_text(const LabEvent& e);
// The measures as text lines (feel_tool, the play-through, the overlay).
void append_measures(std::string& out, const LabMeasures& m);

// =================================================================================================
// Records ("sunturn_feel_replay 1"; the format is in the comment block FeelRecorder::text writes)
// =================================================================================================

struct FeelRun {
    std::uint32_t first = 0;
    std::uint32_t count = 0;
    LabInput in;
};

struct FeelTune {
    std::uint32_t field = 0;      // st::feel_body_field index
    float value = 0.0f;
};

struct FeelRetune {
    std::uint32_t at = 0;         // applied when `at` steps are done (after the marks at `at`)
    std::string preset;           // "-" for none
    std::vector<FeelTune> tunes;  // the whole body = feel_defaults() + these
};

struct FeelRecordEvent {
    std::uint32_t step = 0;
    st::BodyEventKind kind = st::BodyEventKind::TookOff;
    std::int32_t detail = 0;
    float speed = 0.0f;
    st::Vec2 at;
    std::int32_t segment = -1;
};

struct FeelRecord {
    std::string strip;            // "defaults": recorded on default_strip()
    std::string session;          // a plain word: "script", or the session's date
    std::uint64_t feel_hash = 0;  // feel_text_hash of feel.json at the start (information)
    std::string preset;           // the choices at the start ("1+4"; "-" none)
    std::vector<FeelTune> start_tunes;
    st::Vec2 start;
    std::vector<FeelRun> runs;
    std::vector<FeelRetune> retunes;   // in order of `at`
    std::vector<ReplayMark> marks;     // in order of `at` (several may share one)
    std::vector<FeelRecordEvent> events;
    std::uint32_t step_count = 0;
    std::uint64_t final_digest = 0;

    bool input_at(std::uint32_t k, LabInput& in) const;    // false when k >= step_count. No allocation.
    std::int32_t first_mark_at(std::uint32_t at) const;    // index or -1
    st::FeelBody start_body() const;
};

bool parse_feel_record(std::string_view text, FeelRecord& out, ReplayError& err);

// The body's numbers as tune lines (fields that differ from feel_defaults()), and back.
void tunes_from_body(const st::FeelBody& b, std::vector<FeelTune>& out);
st::FeelBody body_from_tunes(const std::vector<FeelTune>& tunes);

class FeelRecorder {
public:
    // The header: the lab's strip, numbers, preset and body position now. Clears everything else.
    void begin(const FeelLab& lab, std::string_view session);
    // The header of an existing record (a replay that writes the record again, byte for byte).
    void begin_like(const FeelRecord& record);
    void record_step(const LabInput& in, std::uint32_t step, const st::BodyEvents& ev);
    void retune(std::uint32_t at, std::string_view preset, const st::FeelBody& b);
    void mark(std::uint32_t at, std::string_view name, std::uint64_t digest);
    std::uint32_t step_count() const { return steps_; }
    std::size_t mark_count() const { return marks_.size(); }
    // The whole record; final_digest: lab_digest() of the state now.
    std::string text(std::uint64_t final_digest) const;

private:
    std::string strip_;
    std::string session_;
    std::uint64_t feel_hash_ = 0;
    std::string preset_;
    std::vector<FeelTune> start_tunes_;
    st::Vec2 start_;
    std::vector<FeelRun> runs_;
    std::vector<FeelRetune> retunes_;
    std::vector<ReplayMark> marks_;
    std::vector<FeelRecordEvent> events_;
    std::uint32_t steps_ = 0;
};

// Plays a record step by step (the engine, one step per rendered frame) or all at once (native).
class FeelReplay {
public:
    // Puts the lab at the record's start (strip kept; numbers = the record's start body; the body
    // placed at its start) and checks the marks at 0. False: the record was not made on this strip.
    bool begin(const FeelRecord& record, FeelLab& lab, float tolerance, std::string& why);
    bool finished() const;
    std::uint32_t done() const { return done_; }
    // The recorded input of the next step (false when none is left).
    bool next_input(LabInput& in) const;
    // One step: the retunes due, the recorded input (or *override when given), the events compared,
    // the marks after it checked.
    void step(FeelLab& lab, const LabInput* override_input);
    // Marks (indices into the record) checked by the last begin / step.
    std::int32_t marks_hit_count() const { return hit_count_; }
    std::int32_t mark_hit(std::int32_t i) const { return hits_[static_cast<std::size_t>(i)]; }
    bool mark_hit_ok(std::int32_t i) const { return hit_ok_[static_cast<std::size_t>(i)]; }
    std::uint64_t mark_hit_digest(std::int32_t i) const { return hit_digest_[static_cast<std::size_t>(i)]; }
    std::int32_t marks_ok() const { return marks_ok_; }
    std::int32_t marks_bad() const { return marks_bad_; }
    std::int32_t first_bad_mark() const { return first_bad_mark_; }
    std::int32_t events_matched() const { return events_matched_; }
    std::int32_t events_expected() const { return static_cast<std::int32_t>(record_ != nullptr ? record_->events.size() : 0u); }
    std::int32_t event_mismatches() const { return event_mismatches_; }
    // The first mismatching events (expected / got as text) for the log: at most replay_max_mismatches.
    std::int32_t mismatch_lines() const { return mismatch_count_; }
    const std::string& mismatch_line(std::int32_t i) const { return mismatches_[static_cast<std::size_t>(i)]; }
    // Counts the expected events never reached; compares the final digest.
    bool finish(const FeelLab& lab);
    bool final_ok() const { return final_ok_; }

private:
    void check_marks(const FeelLab& lab);
    void compare_events(const FeelLab& lab);
    void add_mismatch(const std::string& line);

    const FeelRecord* record_ = nullptr;
    float tolerance_ = 0.0f;
    std::uint32_t done_ = 0;
    std::size_t next_retune_ = 0;
    std::size_t next_event_ = 0;
    std::int32_t hit_count_ = 0;
    std::array<std::int32_t, 16> hits_ = {};
    std::array<bool, 16> hit_ok_ = {};
    std::array<std::uint64_t, 16> hit_digest_ = {};
    std::int32_t marks_ok_ = 0;
    std::int32_t marks_bad_ = 0;
    std::int32_t first_bad_mark_ = -1;
    std::int32_t events_matched_ = 0;
    std::int32_t event_mismatches_ = 0;
    std::int32_t mismatch_count_ = 0;
    std::array<std::string, replay_max_mismatches> mismatches_ = {};
    bool final_ok_ = false;
};

}  // namespace stdemo
