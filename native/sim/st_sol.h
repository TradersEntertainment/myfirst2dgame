// st_sol.h - solution scripts (DATA_FORMATS 8): parser and runner. Owner: M3 (parser by ARCH,
// moved here from st_sim.cpp so the unit tests can play chapters through the same code).
// Native only (never compiled inside Unreal): uses stdio. Header-only on purpose: st_sim.cpp and
// native/tests/test_game.cpp include it; the Makefile needs no new target.
//
// The runner drives st::Game ONLY through InputState (plus Game::navigate_input for goto and the
// fire acts' approach, Game::eval for expectations and Game::probe to know when an input took
// effect), one update of 1/60 s per frame, so a script that passes here passes with real input.
#pragma once

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <functional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "st_frame_dump.h"
#include "st_game.h"
#include "st_math.h"
#include "st_str.h"

namespace sol {

struct Command {
    std::string verb;
    std::vector<std::string> args;
    std::string expr;          // expression part (until/expect/wait_until)
    float number = 0.0f;
    float timeout = 0.0f;
    int line = 0;
};

inline const char* const* button_words() {
    static const char* const words[] = {"left", "right", "up", "down", "hurry", "hop", "interact", "companion", "astrolabe",
                                        "turn_back", "turn_forward", "journal", "pause", "back", "jump", "strike", "cap", "hands",
                                        nullptr};
    return words;
}

inline bool button_of(std::string_view w, st::Button& out) {
    using st::Button;
    static const Button map[] = {Button::Left, Button::Right, Button::Up, Button::Down, Button::Hurry, Button::Hop,
                                 Button::Interact, Button::Companion, Button::Astrolabe, Button::TurnBack, Button::TurnForward,
                                 Button::Journal, Button::Pause, Button::Back, Button::Jump, Button::Strike, Button::Cap,
                                 Button::Hands};
    const char* const* words = button_words();
    for (int i = 0; words[i] != nullptr; ++i) {
        if (w == words[i]) {
            out = map[i];
            return true;
        }
    }
    return false;
}

inline bool is_button(std::string_view w) {
    st::Button b;
    return button_of(w, b);
}

// Splits "expr timeout 12" into expr and timeout.
inline void split_timeout(std::string_view rest, std::string& expr, float& timeout, bool& ok, float default_timeout = 30.0f) {
    const std::size_t k = rest.rfind(" timeout ");
    timeout = default_timeout;
    if (k == std::string_view::npos) {
        expr = std::string(st::trim(rest));
        return;
    }
    expr = std::string(st::trim(rest.substr(0, k)));
    if (!st::parse_float(st::trim(rest.substr(k + 9)), timeout)) ok = false;
}

inline bool parse(const std::string& file, const std::string& text, std::vector<Command>& out, std::vector<std::string>& errors,
                  bool fragment = false) {
    std::vector<std::string_view> lines;
    st::split(text, '\n', lines);
    bool have_chapter = false;
    bool have_end = false;
    for (std::size_t i = 0; i < lines.size(); ++i) {
        std::string_view l = st::trim(lines[i]);
        const int ln = static_cast<int>(i) + 1;
        auto err = [&](const std::string& m) { errors.push_back(file + ":" + std::to_string(ln) + ": " + m); };
        if (l.empty() || l[0] == '#') continue;
        if (have_end) {
            err("commands after 'end'");
            continue;
        }
        const std::size_t sp = l.find(' ');
        Command c;
        c.line = ln;
        c.verb = std::string(l.substr(0, sp));
        const std::string_view rest = sp == std::string_view::npos ? std::string_view() : st::trim(l.substr(sp + 1));
        std::vector<std::string_view> words;
        if (!rest.empty()) st::split(rest, ' ', words);
        bool ok = true;
        c.timeout = 30.0f;
        if (c.verb == "chapter") {
            ok = words.size() == 1 && st::is_valid_id(words[0]);
            have_chapter = true;
        } else if (c.verb == "seed") {
            std::int64_t v = 0;
            ok = words.size() == 1 && st::parse_int(words[0], v);
            c.number = static_cast<float>(v);
        } else if (c.verb == "hour" || c.verb == "wait" || c.verb == "turn_to") {
            ok = !words.empty() && st::parse_float(words[0], c.number);
            if (c.verb == "turn_to" && words.size() == 3) ok = ok && words[1] == "timeout" && st::parse_float(words[2], c.timeout);
            else if (words.size() != 1) ok = false;
        } else if (c.verb == "walk") {
            ok = words.size() >= 3 && (words[0] == "left" || words[0] == "right");
            const std::size_t u = rest.find(" until ");
            ok = ok && u != std::string_view::npos;
            if (ok) split_timeout(rest.substr(u + 7), c.expr, c.timeout, ok);
            ok = ok && !c.expr.empty();
        } else if (c.verb == "goto" || c.verb == "teleport") {
            ok = !words.empty() && st::is_valid_id(words[0]);
            if (words.size() == 3) ok = ok && words[1] == "timeout" && st::parse_float(words[2], c.timeout);
            else if (words.size() != 1) ok = false;
        } else if (c.verb == "press") {
            ok = !words.empty();
            for (std::string_view w : words) ok = ok && is_button(w);
        } else if (c.verb == "hold") {
            ok = words.size() >= 3 && words[words.size() - 2] == "for" && st::parse_float(words.back(), c.number);
            for (std::size_t k = 0; ok && k + 2 < words.size(); ++k) ok = is_button(words[k]);
        } else if (c.verb == "wait_until" || c.verb == "expect") {
            split_timeout(rest, c.expr, c.timeout, ok);
            ok = ok && !c.expr.empty();
        } else if (c.verb == "select" || c.verb == "kindle" || c.verb == "meet" || c.verb == "put_out") {
            ok = !words.empty() && st::is_valid_id(words[0]);
            if (words.size() == 3) ok = ok && words[1] == "timeout" && st::parse_float(words[2], c.timeout);
            else if (words.size() != 1) ok = false;
        } else if (c.verb == "dump") {
            ok = words.size() == 1 && st::is_valid_id(words[0]);
        } else if (c.verb == "end") {
            ok = words.empty();
            have_end = true;
        } else {
            err("unknown command '" + c.verb + "'");
            continue;
        }
        if (!ok) {
            err("malformed '" + c.verb + "' command");
            continue;
        }
        for (std::string_view w : words) c.args.emplace_back(w);
        out.push_back(c);
    }
    if (!fragment) {
        if (!have_chapter) errors.push_back(file + ": missing 'chapter <id>' line");
        if (!have_end) errors.push_back(file + ": missing final 'end' line");
    }
    return errors.empty();
}

inline bool write_text_file(const std::string& path, const std::string& text) {
    std::FILE* f = std::fopen(path.c_str(), "wb");
    if (f == nullptr) return false;
    const std::size_t n = std::fwrite(text.data(), 1, text.size(), f);
    std::fclose(f);
    return n == text.size();
}

struct Options {
    std::string dump_dir;          // "" = dumps are skipped
    bool strict = false;           // teleport rejected
    bool layer1_variant = false;   // every dump also as <name>_l1.json (layer 1 only)
    bool echo = false;             // print the timeline as it runs
    float dt = 1.0f / 60.0f;       // one rendered frame
    // called after every frame (soak invariants, dump-every)
    std::function<bool(st::Game&, double sim_s, std::string& why)> per_frame;
};

class Runner {
public:
    Runner(st::Game& g, Options opt) : g_(g), opt_(std::move(opt)) {}

    double sim_seconds() const { return sim_s_; }
    const std::string& timeline() const { return timeline_; }
    const std::string& error() const { return error_; }
    std::int32_t frames() const { return frames_; }

    // Runs commands (chapter / seed / hour lines are ignored: the caller set them up).
    bool run(const std::vector<Command>& cmds) {
        for (const Command& c : cmds) {
            current_ = &c;
            const double t0 = sim_s_;
            if (!exec(c)) {
                note(c, t0, std::string("FAILED: ") + error_);
                error_ = std::string("line ") + std::to_string(c.line) + " (" + c.verb + "): " + error_;
                return false;
            }
            if (c.verb != "chapter" && c.verb != "seed" && c.verb != "hour") note(c, t0, "ok");
        }
        return true;
    }

    // One rendered frame with this input (the base input - a held astrolabe - is added).
    bool frame(st::InputState in) {
        if (astro_held_) in.down |= st::button_bit(st::Button::Astrolabe);
        g_.update(opt_.dt, in);
        ++frames_;
        sim_s_ += static_cast<double>(opt_.dt);
        if (opt_.per_frame) {
            std::string why;
            if (!opt_.per_frame(g_, sim_s_, why)) {
                error_ = why;
                return false;
            }
        }
        return true;
    }

    bool idle_frames(int n) {
        for (int i = 0; i < n; ++i) {
            if (!frame(st::InputState{})) return false;
        }
        return true;
    }

    bool eval_bool(const std::string& expr, bool& value) {
        bool ok = false;
        std::string err;
        const float v = g_.eval(expr, &ok, &err);
        if (!ok) {
            error_ = "expression '" + expr + "': " + err;
            return false;
        }
        value = v != 0.0f;
        return true;
    }

    bool dump(const std::string& name) {
        if (opt_.dump_dir.empty()) return true;
        st::DumpOptions dopt;
        std::string out;
        st::dump_frame_json(g_.frame(), dopt, out);
        out.push_back('\n');
        if (!write_text_file(opt_.dump_dir + "/" + name + ".json", out)) {
            error_ = "cannot write " + opt_.dump_dir + "/" + name + ".json";
            return false;
        }
        if (opt_.layer1_variant) {
            g_.set_safe_layers(true);
            std::string l1;
            st::dump_frame_json(g_.frame(), dopt, l1);
            l1.push_back('\n');
            g_.set_safe_layers(false);
            g_.frame();
            if (!write_text_file(opt_.dump_dir + "/" + name + "_l1.json", l1)) {
                error_ = "cannot write " + opt_.dump_dir + "/" + name + "_l1.json";
                return false;
            }
        }
        return true;
    }

private:
    void note(const Command& c, double t0, const std::string& what) {
        const st::GameProbe p = g_.probe();
        char buf[512];
        std::string line = c.verb;
        for (const std::string& a : c.args) line += " " + a;
        if (!c.expr.empty() && c.verb != "walk") line = c.verb + " " + c.expr;
        std::snprintf(buf, sizeof buf, "[%8.2f s %+7.2f] %4d  %-46.46s %s  (hour %05.2f, lale x %.2f, lokum %s%s)\n", sim_s_,
                      sim_s_ - t0, c.line, line.c_str(), what.c_str(), static_cast<double>(p.hour), static_cast<double>(p.lale.x),
                      p.lokum_mode.c_str(),
                      p.lokum_flame_hour >= 0.0f ? (std::string(" ") + st::fmt_fixed(static_cast<double>(p.lokum_flame_hour), 2)).c_str() : "");
        timeline_ += buf;
        if (opt_.echo) std::fputs(buf, stdout);
    }

    bool fail(const std::string& why) {
        error_ = why;
        return false;
    }

    bool settle(float max_s) {
        const int n = static_cast<int>(max_s / opt_.dt) + 1;
        for (int i = 0; i < n; ++i) {
            const st::GameProbe p = g_.probe();
            if (p.lale_speed < 0.05f && i >= 1) return true;
            if (!frame(st::InputState{})) return false;
        }
        return true;
    }

    bool press_bits(std::uint32_t bits, int release_frames) {
        st::InputState in;
        in.pressed = bits;
        in.down = bits;
        if (!frame(in)) return false;
        return idle_frames(release_frames);
    }

    bool walk_to(const std::string& target, float timeout, const std::function<bool()>& done) {
        astro_held_ = false;
        const int n = static_cast<int>(timeout / opt_.dt) + 1;
        for (int i = 0; i < n; ++i) {
            if (done && done()) return true;
            st::InputState in;
            bool arrived = false;
            if (!g_.navigate_input(target, in, &arrived)) return fail("unknown or unreachable target '" + target + "'");
            if (arrived && !done) return settle(1.0f);
            if (arrived && done) {
                // arrived but not yet in focus: let her settle once, then keep checking
                if (!settle(0.5f)) return false;
                if (done()) return true;
            }
            if (!frame(in)) return false;
        }
        const st::GameProbe q = g_.probe();
        return fail("timeout walking to '" + target + "' (in focus: '" + q.fire_focus + "', speed " +
                    st::fmt_num(static_cast<double>(q.lale_speed), 2) + ")");
    }

    bool raise_astrolabe(float timeout) {
        astro_held_ = true;
        const int n = static_cast<int>(timeout / opt_.dt) + 1;
        for (int i = 0; i < n; ++i) {
            if (g_.probe().astrolabe_raised) return true;
            if (!frame(st::InputState{})) return false;
        }
        return fail("the astrolabe did not rise (is it owned here? is she standing?)");
    }

    bool select(const std::string& name) {
        if (!raise_astrolabe(2.0f)) return false;
        for (int k = 0; k < 16; ++k) {
            if (g_.probe().rim_selection == name) return true;
            if (!press_bits(st::button_bit(st::Button::Up), 5)) return false;
        }
        return fail("cannot select '" + name + "' on the rim (not owned?)");
    }

    bool exec(const Command& c) {
        const std::string& v = c.verb;
        if (v == "chapter" || v == "seed" || v == "hour") return true;
        if (v == "wait") return idle_frames(static_cast<int>(c.number / opt_.dt + 0.5f));
        if (v == "wait_until" || v == "expect") {
            const bool once = v == "expect";
            const int n = once ? 1 : static_cast<int>(c.timeout / opt_.dt) + 1;
            for (int i = 0; i <= n; ++i) {
                bool b = false;
                if (!eval_bool(c.expr, b)) return false;
                if (b) return true;
                if (once) return fail("expected '" + c.expr + "'");
                if (!frame(st::InputState{})) return false;
            }
            return fail("timeout waiting for '" + c.expr + "'");
        }
        if (v == "walk") {
            astro_held_ = false;
            const float dir = c.args[0] == "right" ? 1.0f : -1.0f;
            const bool hurry = c.args.size() > 1 && c.args[1] == "hurry";
            const int n = static_cast<int>(c.timeout / opt_.dt) + 1;
            for (int i = 0; i < n; ++i) {
                bool b = false;
                if (!eval_bool(c.expr, b)) return false;
                if (b) return settle(1.0f);
                st::InputState in;
                in.move_x = dir;
                if (hurry) in.down |= st::button_bit(st::Button::Hurry);
                if (!frame(in)) return false;
            }
            return fail("timeout walking until '" + c.expr + "'");
        }
        if (v == "goto") return walk_to(c.args[0], c.timeout, nullptr);
        if (v == "teleport") {
            if (opt_.strict) return fail("teleport is debug only (--strict)");
            if (!g_.debug_teleport(c.args[0])) return fail("cannot teleport to '" + c.args[0] + "'");
            return idle_frames(1);
        }
        if (v == "press" || v == "hold") {
            std::uint32_t bits = 0;
            const std::size_t n_buttons = v == "hold" ? c.args.size() - 2 : c.args.size();
            for (std::size_t k = 0; k < n_buttons; ++k) {
                st::Button b;
                button_of(c.args[k], b);
                bits |= st::button_bit(b);
                if (b == st::Button::Astrolabe && v == "press") astro_held_ = false;
            }
            if (v == "press") {
                // a player waits for a door's fade or an interaction clip to end before pressing
                // (an open notebook page takes the press: that is how it closes)
                for (int i = 0; i < 180; ++i) {
                    const st::GameProbe q = g_.probe();
                    if (!q.notebook_page.empty()) break;
                    if (q.lale_mode == "walk" || q.lale_mode == "astrolabe") break;
                    if (!frame(st::InputState{})) return false;
                }
                if (!press_bits(bits, 2)) return false;
                // wait until an interaction clip's short lock is over (at most 1 s)
                for (int i = 0; i < 60; ++i) {
                    if (g_.probe().lale_mode != "interact") break;
                    if (!frame(st::InputState{})) return false;
                }
                return true;
            }
            const int n = static_cast<int>(c.number / opt_.dt + 0.5f);
            for (int i = 0; i < n; ++i) {
                st::InputState in;
                in.down = bits;
                if (i == 0) in.pressed = bits;
                if (!frame(in)) return false;
            }
            return idle_frames(1);
        }
        if (v == "turn_to") {
            if (!raise_astrolabe(2.0f)) return false;
            const int n = static_cast<int>(c.timeout / opt_.dt) + 1;
            for (int i = 0; i < n; ++i) {
                const st::GameProbe p = g_.probe();
                const float d = st::hour_delta(p.hour, st::hour_of(c.number));
                if (p.input_locked && !p.astrolabe_raised && std::fabs(d) < 0.15f) {
                    // a cutscene took over on the way (a trigger on the hour): the sky is the script's now
                    astro_held_ = false;
                    return true;
                }
                if (std::fabs(d) < 0.004f && std::fabs(p.time_velocity) < 0.01f) {
                    astro_held_ = false;
                    return idle_frames(2);
                }
                st::InputState in;
                float turn = st::clamp_of(d / 0.4f, -1.0f, 1.0f);
                if (std::fabs(turn) < 0.03f) turn = d > 0.0f ? 0.03f : -0.03f;
                if (std::fabs(d) < 0.004f) turn = 0.0f;  // there: let the dial's inertia settle
                in.turn = turn;
                if (!frame(in)) return false;
            }
            astro_held_ = false;
            const float d = st::hour_delta(g_.probe().hour, st::hour_of(c.number));
            if (std::fabs(d) < 0.03f) return idle_frames(2);
            return fail("timeout turning the sky to " + st::fmt_num(static_cast<double>(c.number), 3));
        }
        if (v == "select") return select(c.args[0]);
        if (v == "kindle") {
            const std::string& light = c.args[0];
            st::GameProbe p = g_.probe();
            const bool astro = light != "sky" || !p.held_flame.empty();
            if (!walk_to("lokum", c.timeout, [this]() {
                    const st::GameProbe q = g_.probe();
                    return q.fire_focus == "lokum" && q.lale_speed < 0.1f;
                })) {
                return false;
            }
            if (astro && !select(light)) return false;
            if (!astro) astro_held_ = false;
            if (!press_bits(st::button_bit(st::Button::Strike), 0)) return false;
            bool started = false;
            for (int i = 0; i < static_cast<int>(4.0f / opt_.dt); ++i) {
                p = g_.probe();
                if (p.kneeling) started = true;
                if (started && !p.kneeling && p.lale_mode != "kneel") break;
                if (!frame(st::InputState{})) return false;
            }
            astro_held_ = false;
            if (!started) return fail("the kindling beat did not start (matches? Lokum in range?)");
            return idle_frames(2);
        }
        if (v == "meet" || v == "put_out") {
            const std::string& target = c.args[0];
            const st::GameProbe p0 = g_.probe();
            const bool pinch = v == "put_out" && target == p0.held_item;
            if (!pinch) {
                // put out with the cap needs her within 1.2 m of the flame (R10, ACTION 2.2)
                const bool near = v == "put_out";
                if (!walk_to(target, c.timeout, [this, &target, near]() {
                        const st::GameProbe q = g_.probe();
                        return q.fire_focus == target && q.lale_speed < 0.1f && (!near || q.fire_focus_dist <= 1.1f);
                    })) {
                    return false;
                }
            }
            if (v == "meet") return press_bits(st::button_bit(st::Button::Strike), 3);
            // put out: the cap held 0.6 s (the strike never puts out, MECHANIC R10 [action])
            const int n = static_cast<int>(0.75f / opt_.dt);
            for (int i = 0; i < n; ++i) {
                st::InputState in;
                in.down = st::button_bit(st::Button::Cap);
                if (i == 0) in.pressed = in.down;
                if (!frame(in)) return false;
            }
            return idle_frames(2);
        }
        if (v == "dump") return dump(c.args[0]);
        if (v == "end") {
            const int n = static_cast<int>(180.0f / opt_.dt);
            for (int i = 0; i < n; ++i) {
                if (g_.probe().complete) return true;
                if (!frame(st::InputState{})) return false;
            }
            return fail("the chapter did not complete");
        }
        return fail("unknown command");
    }

    st::Game& g_;
    Options opt_;
    double sim_s_ = 0.0;
    std::int32_t frames_ = 0;
    bool astro_held_ = false;
    std::string timeline_;
    std::string error_;
    const Command* current_ = nullptr;
};

// Script header values (first lines).
struct Header {
    std::string chapter;
    std::uint64_t seed = 1;
    float hour = -1.0f;
};

inline Header header_of(const std::vector<Command>& cmds) {
    Header h;
    for (const Command& c : cmds) {
        if (c.verb == "chapter" && !c.args.empty()) h.chapter = c.args[0];
        else if (c.verb == "seed") h.seed = static_cast<std::uint64_t>(c.number);
        else if (c.verb == "hour") h.hour = c.number;
    }
    return h;
}

}  // namespace sol
