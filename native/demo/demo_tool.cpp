// demo_tool.cpp - command-line companion of the light maquette's logic (native only).
//
//   demo_tool play [--record <file>]
//                              the scripted play-through (native/demo/demo_script.cpp): drives the game
//                              ONLY through stdemo::Input (walk, press, hold, turn) from "start" to all
//                              four guide items and prints a readable timeline (native/demo/playthrough.txt).
//                              --record also writes the replay record (every update's dt and input, marks,
//                              expected events, digests: Content/Sunturn/Data/probe_demo_replay.txt).
//                              Exit 1 if the guide is not complete at the end (2: the file was not written).
//   demo_tool dump <state>     the frame of an authored state as JSON (for draw_state.py)
//   demo_tool dump-play        the frame at the end of the play-through as JSON
//   demo_tool states           the authored state names
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <string>
#include <string_view>

#include "Core/st_json.h"
#include "Core/st_math.h"
#include "Core/st_str.h"
#include "demo_script.h"
#include "st_demo.h"
#include "st_demo_replay.h"

namespace {

using stdemo::Frame;
using stdemo::Game;

void out(const std::string& s) {
    std::fwrite(s.data(), 1, s.size(), stdout);
}

std::string clock(float hour) {
    return demo_script::Playthrough::clock_text(hour);
}

bool write_file(const std::string& path, const std::string& text) {
    std::FILE* fp = std::fopen(path.c_str(), "wb");
    if (fp == nullptr) {
        return false;
    }
    const bool ok = std::fwrite(text.data(), 1, text.size(), fp) == text.size();
    return std::fclose(fp) == 0 && ok;
}

// ------------------------------------------------------------------------------------------------
// JSON dump of a frame (draw_state.py)
// ------------------------------------------------------------------------------------------------
std::string hex_srgb(st::Color linear) {
    const st::Color s = st::linear_to_srgb(linear);
    const char* hex = "0123456789abcdef";
    std::string r = "#";
    const float ch[3] = {s.r, s.g, s.b};
    for (float c : ch) {
        const std::int32_t v = st::clamp_of(static_cast<std::int32_t>(std::lround(st::clamp01(c) * 255.0f)), 0, 255);
        r += hex[v >> 4];
        r += hex[v & 15];
    }
    return r;
}

void vec(st::json::Writer& w, std::string_view key, st::Vec3 v) {
    const float a[3] = {v.x, v.y, v.z};
    w.kv_floats(key, a, 3);
}

std::string dump(const Game& game, std::string_view state) {
    const Frame& f = game.frame();
    const stdemo::Config& cfg = game.config();
    std::string s;
    st::json::Writer w(s, 4);
    w.begin_object();
    w.kv_str("state", state);
    w.kv("sky_hour", static_cast<double>(f.sky_hour));
    w.kv_str("sky_clock", clock(f.sky_hour));
    w.kv_int("sky_band", f.sky_band);
    w.kv("day", static_cast<double>(f.day));
    w.kv_floats("cottage_x", cfg.cottage_x.data(), cfg.cottage_x.size());
    w.kv("front_z", static_cast<double>(cfg.front_z));
    w.kv("path_x0", static_cast<double>(cfg.path_x0));
    w.kv("path_x1", static_cast<double>(cfg.path_x1));
    vec(w, "lale", f.lale_pos);
    w.kv("lale_facing", static_cast<double>(f.lale_facing));
    vec(w, "lokum", f.lokum_pos);
    w.kv_bool("lokum_staying", f.lokum_staying);
    w.kv_int("taper", static_cast<std::int64_t>(f.taper));
    vec(w, "tin", f.tin_pos);
    w.key("things");
    w.begin_array();
    for (const stdemo::ThingView& t : f.things) {
        w.begin_object();
        w.kv_str("kind", stdemo::kind_name(t.kind));
        w.kv_int("cottage", t.cottage);
        vec(w, "anchor", t.anchor);
        w.kv("local_hour", static_cast<double>(t.local_hour));
        w.kv_str("clock", clock(t.local_hour));
        w.kv_int("owner", t.owner);
        w.kv_int("state", t.state);
        w.kv_str("state_name", stdemo::state_name(t.kind, t.state));
        w.kv_floats("weight", t.weight.data(), t.weight.size());
        w.kv("emissive", static_cast<double>(t.emissive));
        w.kv_bool("forced", t.forced);
        w.end_object();
    }
    w.end_array();
    w.key("flames");
    w.begin_array();
    for (std::int32_t i = 0; i < stdemo::flame_count; ++i) {
        const stdemo::FlameView& fl = f.flames[static_cast<std::size_t>(i)];
        w.begin_object();
        w.kv_str("name", stdemo::flame_name(i));
        vec(w, "point", fl.point);
        w.kv_bool("exists", fl.exists);
        w.kv_bool("lit", fl.lit);
        w.kv("hour", static_cast<double>(fl.hour));
        w.kv_str("clock", clock(fl.hour));
        w.kv_int("band", fl.band);
        w.kv_str("color", hex_srgb(fl.band_color));
        w.kv_str("light_color", hex_srgb(fl.light_color));
        w.kv("reach", static_cast<double>(fl.reach));
        w.kv_bool("quiet", fl.quiet);
        w.kv("pool_strength", static_cast<double>(fl.pool_strength));
        w.kv("answer", static_cast<double>(fl.answer));
        w.kv("candela", static_cast<double>(fl.candela));
        w.kv_bool("shadows", fl.shadows);
        w.end_object();
    }
    w.end_array();
    w.key("motes");
    w.begin_array();
    for (std::int32_t i = 0; i < f.mote_count; ++i) {
        const stdemo::MoteView& m = f.motes[static_cast<std::size_t>(i)];
        w.begin_object();
        vec(w, "pos", m.pos);
        w.kv("scale", static_cast<double>(m.scale));
        w.kv("intensity", static_cast<double>(m.intensity));
        w.kv_str("color", hex_srgb(m.color));
        w.end_object();
    }
    w.end_array();
    w.key("guide");
    w.begin_array();
    for (bool g : f.guide) {
        w.value_bool(g);
    }
    w.end_array();
    w.kv_int("guide_shown", f.guide_shown);
    w.kv_bool("guide_complete", f.guide_complete);
    w.kv_int("distinct_hours", f.distinct_hours);
    w.kv_str("prompt_tap", stdemo::prompt_name(f.prompt_tap));
    w.kv_str("prompt_hold", stdemo::prompt_name(f.prompt_hold));
    w.kv_str("prompt_q", stdemo::prompt_name(f.prompt_q));
    vec(w, "camera_pos", f.camera.pos);
    vec(w, "camera_target", f.camera.target);
    w.end_object();
    s += "\n";
    return s;
}

}  // namespace

int main(int argc, char** argv) {
    std::string_view cmd = "play";
    std::string record_path;
    std::string_view arg2;
    for (int i = 1; i < argc; ++i) {
        const std::string_view a(argv[i]);
        if (a == "--record" && i + 1 < argc) {
            record_path = argv[++i];
        } else if (i == 1) {
            cmd = a;
        } else if (arg2.empty()) {
            arg2 = a;
        }
    }
    if (cmd == "--record") {
        cmd = "play";
    }
    if (cmd == "play") {
        stdemo::ReplayRecorder recorder;
        recorder.set_about("recorded by native/demo/demo_tool --record from its scripted play-through (native/demo/demo_script.cpp)");
        demo_script::Playthrough d(false, record_path.empty() ? nullptr : &recorder);
        const std::int32_t rc = d.play();
        if (!record_path.empty() && !write_file(record_path, recorder.text(d.game()))) {
            out(st::cat({"could not write ", record_path, "\n"}));
            return 2;
        }
        return rc;
    }
    if (cmd == "states") {
        out(std::string(Game::state_list()) + "\n");
        return 0;
    }
    if (cmd == "dump" && !arg2.empty()) {
        Game g;
        if (!g.set_state(arg2)) {
            out(st::cat({"unknown state: ", arg2, " (", Game::state_list(), ")\n"}));
            return 2;
        }
        out(dump(g, arg2));
        return 0;
    }
    if (cmd == "dump-play") {
        demo_script::Playthrough d(true, nullptr);
        const std::int32_t rc = d.play();
        out(dump(d.game(), "end_of_playthrough"));
        return rc;
    }
    out("usage: demo_tool play [--record <file>] | states | dump <state> | dump-play\n");
    return 2;
}
