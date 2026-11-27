// demo_script.cpp - the scripted play-through (see demo_script.h).
#include "demo_script.h"

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <string>
#include <string_view>

#include "Core/st_math.h"
#include "Core/st_str.h"
#include "st_demo.h"
#include "st_demo_replay.h"

namespace demo_script {

namespace {

using stdemo::EventKind;
using stdemo::Frame;
using stdemo::Input;

constexpr float update_dt = 1.0f / 60.0f;

void out(const std::string& s) {
    std::fwrite(s.data(), 1, s.size(), stdout);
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

std::string guide_text(std::int32_t i) {
    switch (i) {
        case 0: return "kindle Lokum's lantern";
        case 1: return "turn the sky three hours away from his flame while it burns";
        case 2: return "carry the fire to a door lamp with the taper";
        default: return "three different hours alive on the street at once";
    }
}

}  // namespace

std::string Playthrough::clock_text(float hour) {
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

std::string Playthrough::digest_hex(std::uint64_t v) {
    return stdemo::replay_hex(v);
}

Playthrough::Playthrough(bool quiet, stdemo::ReplayRecorder* recorder) : quiet_(quiet), recorder_(recorder) {
    game_.init(stdemo::default_config());
}

void Playthrough::line(std::string_view text) {
    if (quiet_) {
        return;
    }
    out(st::cat({pad_left(st::fmt_fixed(static_cast<double>(f().time_s), 2), 7), "  ", clock_text(f().sky_hour), "  ",
                 text, "\n"}));
}

void Playthrough::mark(std::string_view name) {
    if (recorder_ != nullptr) {
        recorder_->mark(name, game_);
    }
}

void Playthrough::heading(std::string_view text, std::string_view mark_name) {
    mark(mark_name);
    if (!quiet_) {
        out(st::cat({"\n== ", text, "   [mark ", mark_name, "]\n"}));
    }
}

void Playthrough::tick(const Input& in) {
    game_.update(update_dt, in);
    if (recorder_ != nullptr) {
        recorder_->record(update_dt, in, game_.frame());
    }
    report_events();
}

void Playthrough::report_events() {
    const Frame& fr = f();
    for (std::int32_t i = 0; i < fr.event_count; ++i) {
        const stdemo::Event& e = fr.events[static_cast<std::size_t>(i)];
        switch (e.kind) {
            case EventKind::Kindled:
                line(st::cat({std::string(stdemo::flame_name(e.flame)), e.flag != 0 ? " rekindled: " : " kindled: ",
                              clock_text(e.hour), "  (from ", from_label(e.from), ")"}));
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
                              clock_text(e.hour), ")"}));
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
                              std::string(stdemo::state_name(t.kind, e.flag)), "  (lives by ", clock_text(e.hour),
                              " in ", std::string(stdemo::flame_name(e.from)), "'s light)"}));
                break;
            }
        }
    }
}

void Playthrough::wait(float seconds) {
    const std::int32_t n = static_cast<std::int32_t>(std::lround(seconds * 60.0f));
    for (std::int32_t i = 0; i < n; ++i) {
        tick(Input{});
    }
}

void Playthrough::walk_to(float x) {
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

void Playthrough::wait_for_lokum() {
    float last = f().lokum_pos.x;
    std::int32_t still = 0;
    for (std::int32_t i = 0; i < 60 * 60 && still < 30; ++i) {
        tick(Input{});
        still = (f().lokum_pos.x == last) ? still + 1 : 0;
        last = f().lokum_pos.x;
    }
    line(st::cat({"Lokum has plodded to x ", st::fmt_fixed(static_cast<double>(f().lokum_pos.x), 2)}));
}

void Playthrough::press_e(float seconds, std::string_view what) {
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

void Playthrough::tap_q(std::string_view what) {
    line(st::cat({what, "  [prompt: Q = ", std::string(stdemo::prompt_name(f().prompt_q)), "]"}));
    Input in;
    in.companion = true;
    tick(in);
    tick(in);
    tick(Input{});
}

void Playthrough::turn_sky_to(float hour) {
    line(st::cat({"raise the astrolabe (Tab) and turn the sky forward (D) toward ", clock_text(hour)}));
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
    line(st::cat({"astrolabe lowered; the sky stands at ", clock_text(f().sky_hour)}));
}

void Playthrough::street(std::string_view title, std::string_view mark_name) {
    mark(mark_name);
    if (quiet_) {
        return;
    }
    const Frame& fr = f();
    std::string s = st::cat({"street (", title, ")   [mark ", mark_name, "]:"});
    for (std::int32_t c = 0; c < stdemo::cottage_count; ++c) {
        const stdemo::ThingView& w = fr.things[static_cast<std::size_t>(c * stdemo::kinds_per_cottage)];
        const stdemo::ThingView& cat = fr.things[static_cast<std::size_t>(c * stdemo::kinds_per_cottage + 3)];
        const stdemo::ThingView& laundry = fr.things[static_cast<std::size_t>(c * stdemo::kinds_per_cottage + 5)];
        s += st::cat({"\n                 ", cottage_label(c), ": ", clock_text(w.local_hour), " by ",
                      w.owner < 0 ? std::string("the sky") : std::string(stdemo::flame_name(w.owner)), " | window ",
                      std::string(stdemo::state_name(w.kind, w.state)), ", cat ",
                      std::string(stdemo::state_name(cat.kind, cat.state)), ", laundry ",
                      std::string(stdemo::state_name(laundry.kind, laundry.state))});
    }
    s += st::cat({"\n                 hours alive on the street: ", st::fmt_int(fr.distinct_hours), "; motes: ",
                  st::fmt_int(fr.mote_count)});
    line(s);
}

std::int32_t Playthrough::play() {
    if (!quiet_) {
        out("Saat Bahcesi (the white light maquette) - scripted play-through\n");
        out("The game is driven only through stdemo::Input (60 updates per second, fixed 1/120 s steps).\n");
        out("Columns: time since start (s), sky hour, what happened. Rule numbers: docs/design/MECHANIC.md.\n");
        out("[mark ...]: the capture points of the replay record (Content/Sunturn/Data/probe_demo_replay.txt).\n");
    }
    heading("start: sky 18:45, everything unlit, Lale at x 6, Lokum behind her, the taper in its tin", "sec0_start");
    street("start", "street0_start");

    heading("1. bring Lokum to cottage 1 and kindle him", "sec1_kindle_lokum");
    walk_to(1.6f);
    walk_to(4.1f);
    wait_for_lokum();
    press_e(0.1f, "tap E at Lokum");
    wait(1.6f);
    tap_q("tap Q: Lokum, stay");
    wait(1.0f);
    street("Lokum settled at cottage 1, his flame at the sky's hour: a quiet pool", "street1_lokum_settled");

    heading("2. turn the sky to the next morning; his light keeps its hour (R1.2)", "sec2_turn_the_sky");
    turn_sky_to(7.0f);
    wait(1.5f);
    street("the sky at 07:00, cottage 1 still lives at 18:45", "street2_sky_at_0700");

    heading("3. carry the fire on a taper to cottage 3's door lamp (R2.2)", "sec3_carry_the_fire");
    walk_to(7.4f);
    press_e(0.1f, "tap E at the tin");
    walk_to(4.1f);
    press_e(0.1f, "tap E: hold the taper to Lokum's lantern");
    wait(0.5f);
    walk_to(14.7f);
    press_e(0.1f, "tap E: hold the taper to cottage 3's lamp");
    wait(1.5f);
    street("cottage 3's lamp keeps 18:45 under a morning sky", "street3_lamp3_keeps_1845");

    heading("4. a third hour: put the taper back, rekindle Lokum under the morning sky, turn to noon",
            "sec4_a_third_hour");
    walk_to(7.4f);
    press_e(0.1f, "tap E at the tin");
    walk_to(4.1f);
    press_e(0.1f, "tap E at Lokum (empty hands, he burns 18:45: a fresh flame replaces it, R1.4 rekindling)");
    wait(1.6f);
    turn_sky_to(12.0f);
    wait(2.0f);
    street("the end: three hours alive at once", "street4_three_hours");

    const Frame& fr = f();
    const bool done = fr.guide_complete;
    if (!quiet_) {
        out(st::cat({"\nresult: guide ", fr.guide[0] ? "1" : "-", fr.guide[1] ? "2" : "-", fr.guide[2] ? "3" : "-",
                     fr.guide[3] ? "4" : "-", done ? " complete" : " INCOMPLETE", "; ", st::fmt_int(fr.step_index),
                     " steps; frame digest ", digest_hex(game_.digest()), "; replay digest ",
                     digest_hex(stdemo::replay_digest(game_)), "\n"}));
    }
    return done ? 0 : 1;
}

}  // namespace demo_script
