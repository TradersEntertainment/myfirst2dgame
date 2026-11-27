// demo_tool.cpp - command-line companion of the light maquette's logic (native only).
//
//   demo_tool play             the scripted play-through: drives the game ONLY through stdemo::Input
//                              (walk, press, hold, turn) from "start" to all four guide items and
//                              prints a readable timeline (native/demo/playthrough.txt). Exit 1 if the
//                              guide is not complete at the end.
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
#include "st_demo.h"

namespace {

using stdemo::EventKind;
using stdemo::Frame;
using stdemo::Game;
using stdemo::Input;

void out(const std::string& s) {
    std::fwrite(s.data(), 1, s.size(), stdout);
}

std::string clock(float hour) {
    std::int32_t minutes = static_cast<std::int32_t>(std::lround(stdemo::wrap_hour(hour) * 60.0f)) % (24 * 60);
    std::string s;
    const std::int32_t hh = minutes / 60;
    const std::int32_t mm = minutes % 60;
    if (hh < 10) {
        s += "0";
    }
    st::append_int(s, hh);
    s += ":";
    if (mm < 10) {
        s += "0";
    }
    st::append_int(s, mm);
    return s;
}

std::string pad_left(std::string s, std::size_t width) {
    while (s.size() < width) {
        s.insert(s.begin(), ' ');
    }
    return s;
}

std::string cottage_label(std::int32_t c) {
    return st::cat({"cottage ", st::fmt_int(c + 1)});
}

std::string from_label(std::int32_t from) {
    return from < 0 ? std::string("the sky (struck fresh)") : std::string(stdemo::flame_name(from));
}

// ------------------------------------------------------------------------------------------------
// The play-through driver: everything goes through Input, 60 updates per second.
// ------------------------------------------------------------------------------------------------
class Driver {
public:
    explicit Driver(bool quiet) : quiet_(quiet) {
        game_.init(stdemo::default_config());
    }

    const Frame& f() const { return game_.frame(); }

    void line(std::string_view text) {
        if (quiet_) {
            return;
        }
        out(st::cat({pad_left(st::fmt_fixed(static_cast<double>(f().time_s), 2), 7), "  ", clock(f().sky_hour), "  ",
                     text, "\n"}));
    }

    void heading(std::string_view text) {
        if (!quiet_) {
            out(st::cat({"\n== ", text, "\n"}));
        }
    }

    void tick(const Input& in) {
        game_.update(1.0f / 60.0f, in);
        report_events();
    }

    void report_events() {
        const Frame& fr = f();
        for (std::int32_t i = 0; i < fr.event_count; ++i) {
            const stdemo::Event& e = fr.events[static_cast<std::size_t>(i)];
            switch (e.kind) {
                case EventKind::Kindled:
                    line(st::cat({std::string(stdemo::flame_name(e.flame)), e.flag != 0 ? " rekindled: " : " kindled: ",
                                  clock(e.hour), "  (from ", from_label(e.from), ")"}));
                    break;
                case EventKind::PutOut:
                    line(st::cat({std::string(stdemo::flame_name(e.flame)), " put out"}));
                    break;
                case EventKind::TaperTaken:
                    line("taper taken from the tin (unlit)");
                    break;
                case EventKind::TaperReturned:
                    line(e.flag != 0 ? "taper put back in the tin: it went out" : "taper put back in the tin");
                    break;
                case EventKind::LokumStays:
                    line("Lokum settles: his flame stands up, reach 1.2 -> 3.0 m in 0.8 s");
                    break;
                case EventKind::LokumComes:
                    line("Lokum gets up and follows: reach 3.0 -> 1.2 m in 0.5 s");
                    break;
                case EventKind::Bloom:
                    line(st::cat({std::string(stdemo::flame_name(e.flame)), " blooms: it is the giving flame (",
                                  clock(e.hour), ")"}));
                    break;
                case EventKind::GuideDone:
                    line(st::cat({"GUIDE ", st::fmt_int(e.index + 1), "/4 ticked: ", guide_text(e.index)}));
                    break;
                case EventKind::GuideComplete:
                    line("GUIDE complete: the closing line appears (\"Ates, yakildigi saati unutmaz.\")");
                    break;
                case EventKind::ThingChanged: {
                    if (e.from < 0) {
                        break;   // changes by the turning sky are summarised by the street lines
                    }
                    const stdemo::ThingView& t = fr.things[static_cast<std::size_t>(e.index)];
                    line(st::cat({"  ", cottage_label(t.cottage), " ", std::string(stdemo::kind_name(t.kind)), " -> ",
                                  std::string(stdemo::state_name(t.kind, e.flag)), "  (lives by ", clock(e.hour),
                                  " in ", std::string(stdemo::flame_name(e.from)), "'s light)"}));
                    break;
                }
            }
        }
    }

    static std::string guide_text(std::int32_t i) {
        switch (i) {
            case 0: return "kindle Lokum's lantern";
            case 1: return "turn the sky three hours away from his flame while it burns";
            case 2: return "carry the fire to a door lamp with the taper";
            default: return "three different hours alive on the street at once";
        }
    }

    void wait(float seconds) {
        const std::int32_t n = static_cast<std::int32_t>(std::lround(seconds * 60.0f));
        for (std::int32_t i = 0; i < n; ++i) {
            tick(Input{});
        }
    }

    void walk_to(float x) {
        line(st::cat({"walk to x ", st::fmt_fixed(static_cast<double>(x), 2), " (A / D)"}));
        for (std::int32_t i = 0; i < 60 * 30; ++i) {
            const float dx = x - f().lale_pos.x;
            if (st::abs_of(dx) < 0.02f) {
                break;
            }
            Input in;
            in.move_x = st::clamp_of(dx / 0.35f, -1.0f, 1.0f);
            if (st::abs_of(in.move_x) < 0.12f) {
                in.move_x = dx > 0.0f ? 0.12f : -0.12f;
            }
            tick(in);
        }
        // let her stop
        for (std::int32_t i = 0; i < 12; ++i) {
            tick(Input{});
        }
        line(st::cat({"Lale at x ", st::fmt_fixed(static_cast<double>(f().lale_pos.x), 2), ", Lokum at x ",
                      st::fmt_fixed(static_cast<double>(f().lokum_pos.x), 2),
                      f().lokum_staying ? " (staying)" : " (following)"}));
    }

    void wait_for_lokum() {
        float last = f().lokum_pos.x;
        std::int32_t still = 0;
        for (std::int32_t i = 0; i < 60 * 60 && still < 30; ++i) {
            tick(Input{});
            still = (f().lokum_pos.x == last) ? still + 1 : 0;
            last = f().lokum_pos.x;
        }
        line(st::cat({"Lokum has plodded to x ", st::fmt_fixed(static_cast<double>(f().lokum_pos.x), 2)}));
    }

    void press_e(float seconds, std::string_view what) {
        const std::string tap(stdemo::prompt_name(f().prompt_tap));
        const std::string hold(stdemo::prompt_name(f().prompt_hold));
        line(st::cat({what, "  [prompt: E = ", tap, ", hold E = ", hold, "]"}));
        Input in;
        in.interact = true;
        const std::int32_t n = st::max_of(std::int32_t{1}, static_cast<std::int32_t>(std::lround(seconds * 60.0f)));
        for (std::int32_t i = 0; i < n; ++i) {
            tick(in);
        }
        tick(Input{});
    }

    void tap_q(std::string_view what) {
        line(st::cat({what, "  [prompt: Q = ", std::string(stdemo::prompt_name(f().prompt_q)), "]"}));
        Input in;
        in.companion = true;
        tick(in);
        tick(in);
        tick(Input{});
    }

    void turn_sky_to(float hour) {
        line(st::cat({"raise the astrolabe (Tab) and turn the sky forward (D) toward ", clock(hour)}));
        Input in;
        in.astrolabe = true;
        in.move_x = 1.0f;
        in.turn_axis = 1.0f;   // the shell turns A / D into the turn axis while Tab is held
        for (std::int32_t i = 0; i < 60 * 15; ++i) {
            const float left = stdemo::wrap_hour(hour - f().sky_hour);   // forward distance
            if (left <= 0.004f || left > 23.9f) {
                break;
            }
            in.turn_axis = st::clamp_of(left / 0.25f, 0.15f, 1.0f);   // ease in toward the hour
            in.move_x = in.turn_axis;
            tick(in);
        }
        tick(Input{});
        line(st::cat({"astrolabe lowered; the sky stands at ", clock(f().sky_hour)}));
    }

    void street(std::string_view title) {
        if (quiet_) {
            return;
        }
        const Frame& fr = f();
        std::string s = st::cat({"street (", title, "):"});
        for (std::int32_t c = 0; c < stdemo::cottage_count; ++c) {
            const stdemo::ThingView& w = fr.things[static_cast<std::size_t>(c * stdemo::kinds_per_cottage)];
            const stdemo::ThingView& cat = fr.things[static_cast<std::size_t>(c * stdemo::kinds_per_cottage + 3)];
            const stdemo::ThingView& laundry = fr.things[static_cast<std::size_t>(c * stdemo::kinds_per_cottage + 5)];
            s += st::cat({"\n                 ", cottage_label(c), ": ", clock(w.local_hour), " by ",
                          w.owner < 0 ? std::string("the sky") : std::string(stdemo::flame_name(w.owner)), " | window ",
                          std::string(stdemo::state_name(w.kind, w.state)), ", cat ",
                          std::string(stdemo::state_name(cat.kind, cat.state)), ", laundry ",
                          std::string(stdemo::state_name(laundry.kind, laundry.state))});
        }
        s += st::cat({"\n                 hours alive on the street: ", st::fmt_int(fr.distinct_hours), "; motes: ",
                      st::fmt_int(fr.mote_count)});
        line(s);
    }

    std::int32_t play() {
        if (!quiet_) {
            out("Saat Bahcesi (the white light maquette) - scripted play-through\n");
            out("The game is driven only through stdemo::Input (60 updates per second, fixed 1/120 s steps).\n");
            out("Columns: time since start (s), sky hour, what happened. Rule numbers: docs/design/MECHANIC.md.\n");
        }
        heading("start: sky 18:45, everything unlit, Lale at x 6, Lokum behind her, the taper in its tin");
        street("start");

        heading("1. bring Lokum to cottage 1 and kindle him");
        walk_to(1.6f);
        walk_to(4.1f);
        wait_for_lokum();
        press_e(0.1f, "tap E at Lokum");
        wait(1.6f);
        tap_q("tap Q: Lokum, stay");
        wait(1.0f);
        street("Lokum settled at cottage 1, his flame at the sky's hour: a quiet pool");

        heading("2. turn the sky to the next morning; his light keeps its hour (R1.2)");
        turn_sky_to(7.0f);
        wait(1.5f);
        street("the sky at 07:00, cottage 1 still lives at 18:45");

        heading("3. carry the fire on a taper to cottage 3's door lamp (R2.2)");
        walk_to(7.4f);
        press_e(0.1f, "tap E at the tin");
        walk_to(4.1f);
        press_e(0.1f, "tap E: hold the taper to Lokum's lantern");
        wait(0.5f);
        walk_to(14.7f);
        press_e(0.1f, "tap E: hold the taper to cottage 3's lamp");
        wait(1.5f);
        street("cottage 3's lamp keeps 18:45 under a morning sky");

        heading("4. a third hour: put the taper back, rekindle Lokum under the morning sky, turn to noon");
        walk_to(7.4f);
        press_e(0.1f, "tap E at the tin");
        walk_to(4.1f);
        press_e(0.1f, "tap E at Lokum (empty hands: a fresh flame, R1.4 rekindling)");
        wait(1.6f);
        turn_sky_to(12.0f);
        wait(2.0f);
        street("the end: three hours alive at once");

        const Frame& fr = f();
        const bool done = fr.guide_complete;
        if (!quiet_) {
            out(st::cat({"\nresult: guide ", fr.guide[0] ? "1" : "-", fr.guide[1] ? "2" : "-", fr.guide[2] ? "3" : "-",
                         fr.guide[3] ? "4" : "-", done ? " complete" : " INCOMPLETE", "; ",
                         st::fmt_int(fr.step_index), " steps; frame digest ", digest_hex(game_.digest()), "\n"}));
        }
        return done ? 0 : 1;
    }

    static std::string digest_hex(std::uint64_t v) {
        const char* hex = "0123456789abcdef";
        std::string s(16, '0');
        for (std::int32_t i = 15; i >= 0; --i) {
            s[static_cast<std::size_t>(i)] = hex[v & 15u];
            v >>= 4;
        }
        return s;
    }

    Game& game() { return game_; }

private:
    Game game_;
    bool quiet_ = false;
};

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
    const std::string_view cmd = argc > 1 ? std::string_view(argv[1]) : std::string_view("play");
    if (cmd == "play") {
        Driver d(false);
        return d.play();
    }
    if (cmd == "states") {
        out(std::string(Game::state_list()) + "\n");
        return 0;
    }
    if (cmd == "dump" && argc > 2) {
        Game g;
        if (!g.set_state(argv[2])) {
            out(st::cat({"unknown state: ", argv[2], " (", Game::state_list(), ")\n"}));
            return 2;
        }
        out(dump(g, argv[2]));
        return 0;
    }
    if (cmd == "dump-play") {
        Driver d(true);
        const std::int32_t rc = d.play();
        out(dump(d.game(), "end_of_playthrough"));
        return rc;
    }
    out("usage: demo_tool play | states | dump <state> | dump-play\n");
    return 2;
}
