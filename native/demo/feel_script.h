// feel_script.h - the scripted play-through of the feel lab strip, phase A (native only), shared by
// feel_tool (prints it: native/demo/feel_playthrough_A.txt; records it: --record) and the tests.
//
// The lab is driven ONLY through stdemo::LabInput / LabFrameKeys at 60 frames per second (two body
// steps a frame), the way the shell drives it. The driver decides its next input from what it sees
// (feet, phase, events), like a player would. When a recorder is given, every body step is recorded
// and a named mark is set at every section (the engine's capture points).
#pragma once

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "st_feel_lab.h"

namespace feel_script {

// One body step of the route (for the diagrams).
struct RoutePoint {
    std::uint32_t step = 0;
    float x = 0.0f;
    float y = 0.0f;
    std::int32_t phase = 0;
    std::int32_t section = 0;
};

class Playthrough {
public:
    // feel_text: Content/Sunturn/Data/feel.json (the presets come from it). quiet: no text output.
    // recorder: may be null. trace: when given, one st::append_body_trace line per body step is
    // appended to it (feel_tool play --trace feel).
    Playthrough(bool quiet, stdemo::FeelRecorder* recorder, std::string_view feel_text, std::string* trace = nullptr);

    // Plays zone 1 and the presets. Returns 0 when every phase A verb was seen, else 1.
    std::int32_t play();

    const stdemo::FeelLab& lab() const { return lab_; }
    const std::string& output() const { return out_; }
    const std::vector<RoutePoint>& route() const { return route_; }
    // Marks set (name, step), in order.
    const std::vector<std::string>& mark_names() const { return mark_names_; }
    const std::vector<std::uint32_t>& mark_steps() const { return mark_steps_; }

private:
    void line(std::string_view text);
    void heading(std::string_view text, std::string_view mark);
    void frame(const stdemo::LabInput& in, std::int32_t preset = 0);
    void report_events();
    void idle(float seconds);
    void hold(const stdemo::LabInput& in, float seconds);
    bool go_to(float x, bool walk);
    bool run_until(float x, float dir);
    void wait_grounded(float max_seconds);
    void jump(float hold_seconds, float move);
    // The rework's tap (section 4: "a tap (released at once) ~ 0.9 m"): pressed and released inside one frame.
    void tap(float move);
    // In the air: steers onto the top x0 .. x1 (forward until near it, then braking) until she lands.
    void land_on(float x0, float x1);
    void stop_and_settle();
    float x() const { return lab_.body().pos.x; }
    float y() const { return lab_.body().pos.y; }
    bool grounded() const { return lab_.body().phase == st::BodyPhase::Grounded; }
    std::string now() const;

    stdemo::FeelLab lab_;
    bool quiet_ = false;
    stdemo::FeelRecorder* recorder_ = nullptr;
    std::string out_;
    std::vector<RoutePoint> route_;
    std::vector<std::string> mark_names_;
    std::vector<std::uint32_t> mark_steps_;
    std::int32_t section_ = 0;
    // the rework's verbs (section 4, ruling 6), counted from the body's events (no measure of phase A counts them)
    std::int32_t double_jumps_ = 0;
    std::int32_t dashes_ = 0;
    std::int32_t air_dashes_ = 0;
    // apex tracking (the highest feet since track())
    void track();
    bool tracking_ = false;
    float track_ground_ = 0.0f;
    float track_top_ = 0.0f;
    std::uint32_t track_s0_ = 0;
    std::uint32_t track_top_step_ = 0;
};

// Text helpers shared by the tool and the tests.
std::string fixed(double v, std::int32_t decimals);

}  // namespace feel_script
