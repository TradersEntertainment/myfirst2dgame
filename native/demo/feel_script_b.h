// feel_script_b.h - the scripted play-through of the feel lab strip, phase B (native only): zone 2,
// the strike and the plant (ACTION 2.5, 2.6, A2, A3, A8, A9, A10.3, 6.1-6.5). Shared by feel_tool
// (prints native/demo/feel_playthrough_B.txt; --record writes its format-2 record) and the tests.
//
// Like phase A's script it drives the lab ONLY through stdemo::LabInput at 60 frames per second (two
// steps a frame), the way the shell does, and decides its next input from what it sees (feet, phase,
// the strike's arc and capsule, events), as a player would. It strikes every kind of point (a port
// copied from, given to, overwritten, refused, a dry tock; iron; the bell; a sign), plants ordinary and
// perfect (pad and keyboard presses), gathers the pole at the pigeon, caps, puts out, seeks with no
// iron, whiffs. When a recorder is given every step is recorded with a named mark per section.
#pragma once

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "feel_script.h"
#include "st_feel_lab.h"

namespace feel_script {

class PlaythroughB {
public:
    // feel_text: Content/Sunturn/Data/feel.json. recorder may be null; trace: body + strike + feedback
    // lines per step (feel_tool play-b --trace feel). hitstop: the 6.6 setting the run uses.
    PlaythroughB(bool quiet, stdemo::FeelRecorder* recorder, std::string_view feel_text, std::string* trace = nullptr,
                 st::HitstopSetting hitstop = st::HitstopSetting::On);

    // Plays zone 2. Returns 0 when every phase B verb was seen, else 1.
    std::int32_t play();
    // J5 (pass J-2): the goal "light them all" played as a first-time player could (on a fresh lab: call it
    // instead of play()): post 1 copied, 2, 3 and 6 given, the cap, post 4's morning flame copied, post 5;
    // then the end, and E starts again. Returns 0 when every lamp that counts burned, the round's result was
    // made and E laid the lamps out again; else 1.
    std::int32_t play_goal();
    // Pass M (stage M-1): the showpiece of the breath (feel_tool play-breath; feel_playthrough_breath.txt and
    // its record), on a fresh lab from the phase B start (zone 2's west end, where the friends' build begins):
    // a beginner's breath (one jump, a port struck in the air, a landing), the vault over a bollard onto post 2's
    // bar and up its bracket to the crown (the upper route), the long line through zone 2 (8 links or more, the
    // answers of the 4th and 8th, the exhale), and as many different things as the strip gives in one breath.
    // Marks for stills on every moment worth a still. Returns 0 when the beginner's breath, the vault, the upper
    // route and a breath of 8 links or more were all seen; else 1.
    std::int32_t play_breath();
    // Per breath that ended with a link (showpiece): its links, the top speed while it lived, its steps.
    struct BreathRow {
        std::int32_t links = 0;
        float top_speed = 0.0f;
        std::uint32_t from = 0;
        std::uint32_t to = 0;
    };
    const std::vector<BreathRow>& breath_rows() const { return breath_rows_; }

    const stdemo::FeelLab& lab() const { return lab_; }
    const std::string& output() const { return out_; }
    const std::vector<RoutePoint>& route() const { return route_; }
    const std::vector<std::string>& mark_names() const { return mark_names_; }
    const std::vector<std::uint32_t>& mark_steps() const { return mark_steps_; }
    // Every strike event seen, in order (the tests read them).
    const std::vector<stdemo::LabStrikeEvent>& strike_events() const { return sevents_; }

private:
    // A silent copy for a trial (no text, no record, no trace): the rework's re-authoring planned take-offs on such copies.
    void detach();
    // The middle of the stretch of floor (feet at the zone's floor) from where `point` is in her ground arc facing `dir`.
    float stand_for(std::int32_t point, float dir) const;
    // Frames until the pigeon is at least `clear` metres (beyond its radius and the check-swing margin) from the ground arc
    // she would sweep from feet x facing dir (A10.3: a sweep that has it in the arc gathers the pole instead).
    void wait_for_pigeon(float feet_x, float dir, std::int32_t max_frames);
    // The rework (2026-12-01): the moments its faster arcs made narrow are found as a fluent player finds them, by eye:
    // each frame the press is first tried on a silent copy of the play. plant_when presses down + strike (pad or keys)
    // on the first frame whose press resolves on `point` with the wanted grade; sweep_when presses strike on the first
    // frame whose sweep makes contact with `point`. Otherwise the frame runs with the stick at move. True: pressed.
    bool plant_when(std::int32_t point, bool perfect, bool pad, float move, std::int32_t max_frames);
    // The same for the first resolve on either point, of either grade (the upper route: the crown or the bracket).
    bool plant_either_when(std::int32_t a, std::int32_t b, bool pad, float move, std::int32_t max_frames);
    bool sweep_when(std::int32_t point, float move, std::int32_t max_frames);
    // A beat of a breath line: strike this point (a sweep, or a plant with down when plant is set).
    struct Beat {
        std::int32_t point = -1;
        bool plant = false;
        std::int32_t lead = 4;   // a plant: pressed this many steps before the resolve (over 10: ordinary)
        bool done = false;
    };
    // Runs east through the beats as a fluent player would: re-jumps the moment she lands, sweeps a beat's point
    // when it will be in the air arc, plants on a beat's iron a few steps before the resolve; a beat counts when
    // the breath links its point; a beat she has passed is let go. Ends past x_stop or after max_frames.
    void flow(std::vector<Beat>& beats, float x_stop, std::int32_t max_frames);
    // A still's mark without a heading (the lab's mark, listed with the headings').
    void still(std::string_view mark);
    void line(std::string_view text);
    void heading(std::string_view text, std::string_view mark);
    void frame(const stdemo::LabInput& in);
    void report();
    void idle(float seconds);
    void hold(const stdemo::LabInput& in, float seconds);
    bool go_to(float x, bool walk);
    void face(float dir);
    bool run_until(float x, float dir);
    void wait_grounded(float max_seconds);
    void stop_and_settle();
    // A strike press this frame (J or pad X), with the stick at move and down as given.
    void strike(float move, bool down, bool pad);
    // Frames with the stick at move until pred() or max_frames; returns whether pred() came true.
    template <typename Pred>
    bool until(float move, std::int32_t max_frames, Pred pred);
    // Runs from where she stands and jumps when her feet pass take_off (the jump held hold_s).
    void running_jump(float take_off, float hold_s);
    // In the air: the frames until a plant pressed now would be `lead` steps before its resolve on the
    // iron at `point` (the driver's own estimate from her fall; the strike decides the grade).
    bool wait_for_plant(std::int32_t point, std::int32_t lead_steps, float move);
    // In the air: the frames until she is near her apex (vy < vy_below, 0.3 by default) with the iron
    // 0.2 - 1.6 m ahead (an early press: ordinary). Pass J: under the faster arcs an apex press can come
    // within 10 steps of a resolve just below the apex (perfect), so a staircase step presses while still
    // rising (vy_below 2.0, about 7 steps before the apex).
    bool wait_for_apex(std::int32_t point, float move, float vy_below = 0.3f);
    bool in_air_arc(std::int32_t point) const;
    // Pass J: the point in the air arc `steps` steps from now, her motion extrapolated (velocity and the
    // fall gravity; a player presses ahead of the moment). A sweep checks its arc from step 4 after the
    // press, so a press on the first in-arc frame can miss a target that leaves the arc that fast.
    bool in_air_arc_ahead(std::int32_t point, std::int32_t steps) const;
    std::int32_t point_index(std::string_view id) const;
    std::int32_t count(st::StrikeEventKind k, st::StrikeContact c = st::StrikeContact::None) const;
    float x() const { return lab_.body().pos.x; }
    float y() const { return lab_.body().pos.y; }
    bool grounded() const { return lab_.body().phase == st::BodyPhase::Grounded; }

    stdemo::FeelLab lab_;
    bool quiet_ = false;
    stdemo::FeelRecorder* recorder_ = nullptr;
    std::string out_;
    std::vector<RoutePoint> route_;
    std::vector<std::string> mark_names_;
    std::vector<std::uint32_t> mark_steps_;
    std::vector<stdemo::LabStrikeEvent> sevents_;
    std::int32_t section_ = 0;
    std::int32_t freezes_seen_ = 0;
    float freeze_low_ = 0.0f;     // the motors' highest frame levels over the current freeze (finding 32)
    float freeze_high_ = 0.0f;
    float contact_low_ = 0.0f;    // the previous frame's levels (the frame that ran the contact step)
    float contact_high_ = 0.0f;
    std::int32_t frozen_seen_ = 0;
    bool breath_verbose_ = false;
    // pass O: stills at the steps of the close strips' key pictures (the first strike's contact + 2, + 8, + 16; a
    // bollard hit's contact + 2; the long line's landing + 2, + 10, + 30): marked when the play reaches them (a frame is
    // two steps: an odd step is marked on the step after it). The play is not changed by them.
    std::vector<std::uint32_t> due_steps_;
    std::vector<std::string> due_names_;
    std::size_t due_next_ = 0;
    // The rework: the stills' steps come from the play's own events (set when the event is seen; the old fixed steps
    // belonged to pass J's play): the first contact (+ 2, + 8, + 16), the vault's plant (+ 20: the pole's deepest bow),
    // a bollard's plant resolve in the long line (+ 2), the long line's last landing (+ 2, + 10, + 30).
    bool watch_contact_ = false;
    bool watch_vault_plant_ = false;
    bool watch_bollard_ = false;
    bool watch_landing_ = false;
    void due(std::uint32_t step, std::string_view name);
    // The take-off for a plant beat: a jump now (held as the flow holds it) comes down on the point's iron within the
    // latch's reach (tried on a silent copy).
    bool takeoff_reaches(std::int32_t point, std::int32_t hold_frames);
    std::int32_t flow_jump_frames_ = 0;    // flow: frames the jump is still held
    std::int32_t flow_ground_frames_ = 0;  // flow: frames on the ground since the last landing   // the showpiece prints every link and every kept landing
    std::vector<BreathRow> breath_rows_;
    float breath_top_ = 0.0f;
    std::uint32_t breath_from_ = 0;
};

}  // namespace feel_script
