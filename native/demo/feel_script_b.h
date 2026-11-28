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

    const stdemo::FeelLab& lab() const { return lab_; }
    const std::string& output() const { return out_; }
    const std::vector<RoutePoint>& route() const { return route_; }
    const std::vector<std::string>& mark_names() const { return mark_names_; }
    const std::vector<std::uint32_t>& mark_steps() const { return mark_steps_; }
    // Every strike event seen, in order (the tests read them).
    const std::vector<stdemo::LabStrikeEvent>& strike_events() const { return sevents_; }

private:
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
};

}  // namespace feel_script
