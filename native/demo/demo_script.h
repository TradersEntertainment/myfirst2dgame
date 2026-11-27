// demo_script.h - the scripted play-through of the light maquette (native only), shared by
// demo_tool (prints it: native/demo/playthrough.txt; records it: --record) and the tests
// (record -> parse -> replay round trips).
//
// The game is driven ONLY through stdemo::Input, 60 updates per second. When a recorder is given,
// every Game::update is recorded with its exact dt and input, and a named mark is set at every
// section boundary and every "street (...)" summary (the engine's capture points).
#pragma once

#include <cstdint>
#include <string>
#include <string_view>

#include "st_demo.h"
#include "st_demo_replay.h"

namespace demo_script {

class Playthrough {
public:
    // quiet: no text output. recorder: may be null.
    Playthrough(bool quiet, stdemo::ReplayRecorder* recorder);

    // Plays from "start" to the end of section 4. Returns 0 when the guide is complete, else 1.
    std::int32_t play();

    const stdemo::Game& game() const { return game_; }
    const stdemo::Frame& f() const { return game_.frame(); }

    static std::string clock_text(float hour);
    static std::string digest_hex(std::uint64_t v);

private:
    void line(std::string_view text);
    void heading(std::string_view text, std::string_view mark);
    void mark(std::string_view name);
    void tick(const stdemo::Input& in);
    void report_events();
    void wait(float seconds);
    void walk_to(float x);
    void wait_for_lokum();
    void press_e(float seconds, std::string_view what);
    void tap_q(std::string_view what);
    void turn_sky_to(float hour);
    void street(std::string_view title, std::string_view mark);

    stdemo::Game game_;
    bool quiet_ = false;
    stdemo::ReplayRecorder* recorder_ = nullptr;
};

}  // namespace demo_script
