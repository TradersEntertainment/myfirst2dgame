// test_feel_b.cpp - native tests of the feel lab strip, phase B (Shell/Demo/st_feel_lab.h with
// Core/st_strike.h and Core/st_feedback.h; docs/handoff/briefs/feel_lab.md "Phase B"): zone 2's layout
// (ACTION 2.6, A9.2, A10.6) and its statics with a polished patch on every strike point; the lab's loop
// around the strike and the feedback (A8.1: a frozen step moves nothing and buffers presses; the flame's
// presentation clock runs on; two motor levels per frame to the pad, the rumble page owning the motors
// while open); the camera kick; the keyboard substitutes (the 2-frame flash, the sub-bass cue); the
// measures (strike / plant confusions, perfect rates by device); the phase B play-through (every verb,
// twice byte-equal, its format-2 record replaying byte for byte, the committed record, A8.5's identical
// contacts across hit-stop settings); a phase A input stream gives the same body trace with the strike
// layer on (it never moves the body unasked); format-2 records refused when broken.
//
//   feel_b_tests [--data <Content/Sunturn/Data>] [filter]
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <string_view>
#include <vector>

#include "Core/st_body.h"
#include "Core/st_feedback.h"
#include "Core/st_feel.h"
#include "Core/st_json.h"
#include "Core/st_str.h"
#include "Core/st_strike.h"
#include "feel_script.h"
#include "feel_script_b.h"
#include "st_feel_lab.h"

namespace {

using stdemo::FeelLab;
using stdemo::LabFrameKeys;
using stdemo::LabInput;

std::string g_data_dir;

void out(const std::string& s) {
    std::fwrite(s.data(), 1, s.size(), stdout);
}

struct Suite {
    std::int32_t checks = 0;
    std::int32_t fails = 0;
    std::string test;
    void expect(bool ok, const std::string& what) {
        ++checks;
        if (!ok) {
            ++fails;
            out("  FAIL [" + test + "] " + what + "\n");
        }
    }
};

std::string f3(double v) {
    return st::fmt_fixed(v, 3);
}

bool read_file(const std::string& path, std::string& text) {
    std::FILE* f = std::fopen(path.c_str(), "rb");
    if (f == nullptr) {
        return false;
    }
    text.clear();
    char buf[65536];
    std::size_t n = 0;
    while ((n = std::fread(buf, 1, sizeof buf, f)) > 0) {
        text.append(buf, n);
    }
    std::fclose(f);
    return true;
}

std::string feel_text() {
    std::string t;
    if (!g_data_dir.empty()) {
        read_file(g_data_dir + "/feel.json", t);
    }
    return t;
}

// A phase B lab as Hisset.bat starts it (feel.json, choices 1 + 4), standing at `start`.
FeelLab make_lab(st::Vec2 start) {
    stdemo::Strip strip = stdemo::default_strip();
    strip.start = start;
    const std::string text = feel_text();
    st::Feel feel = st::feel_defaults();
    st::FeelReport rep;
    if (!text.empty() && !st::parse_feel(text, stdemo::lab_start_choices, feel, rep)) {
        feel = st::feel_defaults();
    }
    FeelLab lab;
    lab.init(strip, feel, text);
    return lab;
}

std::int32_t point_index(const st::StrikeWorld& w, std::string_view id) {
    for (std::size_t i = 0; i < w.points.size(); ++i) {
        if (w.points[i].id == id) {
            return static_cast<std::int32_t>(i);
        }
    }
    return -1;
}

LabInput press_strike() {
    LabInput in;
    in.strike_pressed = true;
    in.strike_held = true;
    return in;
}

bool has_strike_event(const FeelLab& lab, st::StrikeEventKind k, st::StrikeContact c = st::StrikeContact::None) {
    for (std::int32_t i = 0; i < lab.strike_event_count(); ++i) {
        const st::StrikeEvent& e = lab.strike_event_at(i).e;
        if (e.kind == k && (c == st::StrikeContact::None || e.contact == c)) {
            return true;
        }
    }
    return false;
}

// ------------------------------------------------------------------------------------------------
void test_zone2_layout(Suite& s) {
    const stdemo::Strip strip = stdemo::default_strip();
    const st::StrikeWorld& w = strip.world;
    const float g = -0.46f;
    auto near = [](float a, float b) { return std::fabs(a - b) < 1.0e-4f; };
    std::int32_t posts = 0;
    for (std::int32_t k = 1; k <= 6; ++k) {
        const std::string id = "post_" + st::fmt_int(k);
        const std::int32_t bar = point_index(w, id + ".bar");
        const std::int32_t port = point_index(w, id + ".port");
        const std::int32_t crown = point_index(w, id + ".crown");
        const std::int32_t bracket = point_index(w, id + ".bracket");
        if (bar < 0 || port < 0) {
            continue;
        }
        const st::StrikePoint& b = w.points[static_cast<std::size_t>(bar)];
        const st::StrikePoint& p = w.points[static_cast<std::size_t>(port)];
        // posts 5 and 6 (under the high bell) are plain posts: bar and port only (round 2 of finding 25)
        const bool plain = k >= 5;
        s.expect(plain ? (crown < 0 && bracket < 0) : (crown >= 0 && bracket >= 0),
                 id + (plain ? ": a plain post (no crown, no sign arm)" : ": a full post (crown and sign arm)"));
        bool heights = near(b.at.y - g, 1.4f) && near(p.at.y - g, 2.2f);
        bool flags = !b.sweep && b.plant && p.sweep && !p.plant;
        if (crown >= 0 && bracket >= 0) {
            const st::StrikePoint& c = w.points[static_cast<std::size_t>(crown)];
            const st::StrikePoint& r = w.points[static_cast<std::size_t>(bracket)];
            heights = heights && near(c.at.y - g, 2.6f) && near(r.at.y - g, 2.1f);
            flags = flags && !c.sweep && c.plant && !r.sweep && r.plant;
        }
        s.expect(heights, id + ": bar 1.4, port 2.2 (crown 2.6, bracket 2.1) above the ground (ACTION 2.6)");
        s.expect(flags, id + ": bar, crown and bracket are plant-only; only the port answers a sweep (2.6)");
        s.expect(p.lamp >= 0 && static_cast<std::size_t>(p.lamp) < w.lamps.size(), id + ": the port serves a lamp");
        ++posts;
    }
    s.expect(posts == 6, "six lamp posts (" + st::fmt_int(posts) + ")");
    std::int32_t bollards = 0;
    std::int32_t bells = 0;
    std::int32_t signs = 0;
    // pass M: iron beyond the posts (x 76.8 - 80.8, east of zone 2: two bollards, a bell, two signs) so that one
    // breath can reach sixteen different things; zone 2 itself is as it was
    std::int32_t m_bollards = 0;
    std::int32_t m_bells = 0;
    std::int32_t m_signs = 0;
    for (const st::StrikePoint& p : w.points) {
        const bool beyond = p.at.x > strip.zone2_x1;
        if (p.id.find("bollard_") == 0) {
            ++(beyond ? m_bollards : bollards);
            s.expect(near(p.at.y - g, 0.6f) && p.sweep && p.plant, p.id + ": a 0.6 m bollard, swept and planted");
        }
        (beyond ? m_bells : bells) += p.kind == st::StrikeKind::Bell ? 1 : 0;
        (beyond ? m_signs : signs) += p.kind == st::StrikeKind::Sign ? 1 : 0;
    }
    s.expect(bollards == 4 && bells == 2 && signs == 2, "zone 2: four bollards, the cold bell and the high bell, two swinging signs");
    s.expect(m_bollards == 2 && m_bells == 1 && m_signs == 2, "beyond zone 2 (pass M): two bollards, a bell, two signs");
    // the high bell (finding 25, round 2): no ordinary arc on the strip reaches it, a perfect one off post 5's
    // bar does. An ordinary chain is any run of ordinary plants (ACTION 2.6: bollard -> bar -> bracket ->
    // crown); each spring sets an absolute apex (A3.4), so the chain's last spring decides how high she goes.
    // So: from EVERY plantable point on the strip, spring her ordinary (top + 1.00) with every exit speed
    // (|vx| up to run_speed x plant_vx_keep), with nine air inputs (held either way, none, or turning at 15,
    // 30 or 45 steps) and with no sweep or a sweep pressed every step from ten start phases (real sweeps:
    // real hitches off whatever fixture they meet). The bell must never be inside the air arc for either
    // facing. Without sweeps, one ideal hitch (hitch_vy^2 / 2g at hang gravity, added at every step of the
    // trajectory) must not bring it in reach either. Then a perfect spring off post 5's bar must ring it.
    {
        const st::FeelStrike sp;
        const st::BodyTuning bt = st::derive_body_tuning(st::FeelBody{});
        const std::int32_t hb = point_index(w, "high_bell.bell");
        s.expect(hb >= 0 && w.points[static_cast<std::size_t>(hb)].sweep, "the high bell exists and answers a sweep");
        const st::Vec2 at = hb >= 0 ? w.points[static_cast<std::size_t>(hb)].at : st::Vec2{};
        const float hitch_rise = sp.hitch_vy * sp.hitch_vy / (2.0f * bt.g_up * bt.p.hang_gravity_mult);
        struct Reach {
            bool rung = false;
            bool in_arc = false;
            bool ideal_hitch = false;
        };
        auto spring = [&](const st::StrikePoint& p, bool perfect, float vx, std::int32_t pattern, std::int32_t sweep_from) {
            Reach out;
            st::StrikeWorld ww = w;
            st::BodyMotion b;
            st::BodyEvents be;
            st::StrikeEvents se;
            st::StrikeState ss;
            st::place_body(b, st::Vec2{p.at.x, p.at.y + 0.01f}, bt, strip.collision);
            b.facing = vx >= 0.0f ? 1 : -1;
            st::init_strike(ss, ww);
            const float apex = p.at.y + (perfect ? sp.plant_apex_perfect : sp.plant_apex_ordinary);
            st::launch_body(b, bt, apex - b.pos.y, vx, be);
            for (std::int32_t i = 1; i <= 400; ++i) {
                st::BodyInput in;
                if (pattern < 3) {
                    in.move = pattern == 0 ? 1.0f : (pattern == 1 ? -1.0f : 0.0f);
                } else {
                    const std::int32_t turn = 15 * (1 + (pattern - 3) % 3);
                    const float first = pattern < 6 ? 1.0f : -1.0f;
                    in.move = i < turn ? first : -first;
                }
                if (sweep_from > 0 && i >= sweep_from) {
                    in.strike_pressed = true;
                    in.strike_held = true;
                }
                st::step_body(b, in, bt, strip.collision, be);
                st::step_strike(ss, b, in, bt, sp, ww, be, se);
                for (std::int32_t k = 0; k < se.count; ++k) {
                    const st::StrikeEvent& e = se.items[static_cast<std::size_t>(k)];
                    out.rung = out.rung || (e.kind == st::StrikeEventKind::Contact && e.point == hb);
                }
                if (st::body_grounded(b)) {
                    break;
                }
                for (std::int32_t f = -1; f <= 1; f += 2) {
                    out.in_arc = out.in_arc || st::point_in_arc(st::make_sweep_arc(b.pos, f, true, b.vel.y, sp), at);
                    if (sweep_from < 0) {
                        const st::Vec2 lifted{b.pos.x, b.pos.y + hitch_rise};
                        out.ideal_hitch = out.ideal_hitch || st::point_in_arc(st::make_sweep_arc(lifted, f, true, 0.0f, sp), at);
                    }
                }
            }
            return out;
        };
        std::int32_t springs = 0;
        std::int32_t plant_points = 0;
        std::int32_t ordinary_rung = 0;
        std::int32_t ordinary_in_arc = 0;
        std::int32_t ordinary_ideal = 0;
        std::string first_bad;
        const float vmax = bt.p.run_speed * sp.plant_vx_keep;
        for (const st::StrikePoint& p : w.points) {
            if (!p.plant) {
                continue;
            }
            ++plant_points;
            for (std::int32_t v = -9; v <= 9; ++v) {
                const float vx = vmax * static_cast<float>(v) / 9.0f;
                for (std::int32_t pattern = 0; pattern < 9; ++pattern) {
                    for (std::int32_t sweep_from = -1; sweep_from <= 19; sweep_from += 2) {
                        const Reach r = spring(p, false, vx, pattern, sweep_from);
                        ++springs;
                        ordinary_rung += r.rung ? 1 : 0;
                        ordinary_in_arc += r.in_arc ? 1 : 0;
                        ordinary_ideal += r.ideal_hitch ? 1 : 0;
                        if ((r.rung || r.in_arc || r.ideal_hitch) && first_bad.empty()) {
                            first_bad = " (first: " + p.id + " vx " + f3(static_cast<double>(vx)) + ")";
                        }
                    }
                }
            }
        }
        s.expect(plant_points == 18 + 2, "every plantable point is sprung from, pass M's two bollards with them (" + st::fmt_int(plant_points) + ")");
        s.expect(ordinary_rung == 0 && ordinary_in_arc == 0,
                 "no ordinary spring off any plantable point brings the high bell into the air arc, with real sweeps and hitches (" +
                     st::fmt_int(ordinary_in_arc) + " of " + st::fmt_int(springs) + ")" + first_bad);
        s.expect(ordinary_ideal == 0, "nor with one ideal hitch at any step (" + st::fmt_int(ordinary_ideal) + ")");
        std::int32_t perfect_rung = 0;
        const std::int32_t bar5 = point_index(w, "post_5.bar");
        if (bar5 >= 0) {
            for (std::int32_t v = 5; v <= 9; ++v) {
                const float vx = st::min_of(sp.plant_perfect_vx_cap, bt.p.run_speed * static_cast<float>(v) / 9.0f + sp.plant_perfect_vx_add);
                for (std::int32_t sweep_from = 1; sweep_from <= 19; sweep_from += 2) {
                    perfect_rung += spring(w.points[static_cast<std::size_t>(bar5)], true, vx, 0, sweep_from).rung ? 1 : 0;
                }
            }
        }
        s.expect(perfect_rung > 0, "a perfect spring off post 5's bar at a run, sweeping, rings it (" + st::fmt_int(perfect_rung) + " of 50)");
    }
    // every bollard stands 1.15 m before the next post: an ordinary bounce at a run comes down on its bar
    for (std::int32_t k = 1; k <= 4; ++k) {
        const std::int32_t b = point_index(w, "bollard_" + st::fmt_int(k) + ".top");
        s.expect(b >= 0, "bollard " + st::fmt_int(k) + " exists");
    }
    s.expect(w.living.size() == 1 && w.living[0].id == "pigeon" && strip.pigeon_x0 < strip.pigeon_x1,
             "a pigeon walks near post 3 (A10.3's check-swing)");
    // lamps: post 1 lit (the first flame), post 4 lit and older, post 5 refuses an evening hour
    s.expect(w.lamps.size() == 6 && w.lamps[0].lit && w.lamps[3].lit && w.lamps[3].kindled < w.lamps[0].kindled && !w.lamps[1].lit &&
                 w.lamps[4].takes_from_min == 300 && w.lamps[4].takes_to_min == 540,
             "lamps: post 1 lit 18:30, post 4 lit and older, post 5 takes only 05:00-09:00");
    std::vector<std::string> messages;
    const std::int32_t bad = st::check_strike_world(w, st::feel_defaults().strike, messages);
    s.expect(bad == 0, "A9.2 / A10.6 / the data: no finding (" + st::fmt_int(bad) + (messages.empty() ? "" : ": " + messages[0]) + ")");
    // A9.4: strike points are never collision: the collision equals phase A's (the committed phase A record
    // replays: test committed_record of feel_tests), and no segment passes through a strike point's height
    // at its x other than the floor.
    std::int32_t collide = 0;
    for (const st::StrikePoint& p : w.points) {
        for (const st::CollisionSegment& c : strip.collision.segments) {
            if (c.a.y == c.b.y && near(c.a.y, p.at.y) && p.at.x >= st::min_of(c.a.x, c.b.x) && p.at.x <= st::max_of(c.a.x, c.b.x)) {
                ++collide;
            }
        }
    }
    s.expect(collide == 0, "no strike point stands on collision (A9.4, never standable)");
    // the phase B start: on safe floor, 0.7 m before post 1, its port in the ground arc, and at least 0.8 m
    // clear of the void's channel (x 51.4 - 52.4: a first push west must not cut her into it; finding 28)
    s.expect(near(strip.start_b.x, 53.3f) && near(strip.start_b.y, g), "a phase B session starts at x 53.30 on zone 2's floor");
    s.expect(strip.start_b.x - 0.225f - 52.4f >= 0.65f, "the start's body box stands at least 0.65 m clear of the void");
    {
        const st::FeelStrike sp;
        const st::SweepArc a = st::make_sweep_arc(strip.start_b, 1, false, 0.0f, sp);
        const std::int32_t port = point_index(w, "post_1.port");
        s.expect(port >= 0 && st::point_in_arc(a, w.points[static_cast<std::size_t>(port)].at), "post 1's port is in reach from the start");
    }
}

void test_zone2_statics(Suite& s) {
    const stdemo::Strip strip = stdemo::default_strip();
    std::vector<stdemo::LabPart> parts;
    stdemo::zone2_statics(strip, parts);
    s.expect(parts.size() > 40, "zone 2's still iron as engine shapes (" + st::fmt_int(static_cast<std::int64_t>(parts.size())) + ")");
    // every strike point that does not swing has a polished patch of at least 0.12 m within 0.2 m of it
    std::int32_t missing = 0;
    for (const st::StrikePoint& p : strip.world.points) {
        if (p.kind == st::StrikeKind::Port || p.kind == st::StrikeKind::Bell || p.kind == st::StrikeKind::Sign) {
            continue;   // on the swinging lantern / bell / sign (world_view, tested below)
        }
        bool found = false;
        for (const stdemo::LabPart& q : parts) {
            const float size = st::max_of(q.size.x, st::max_of(q.size.y, q.size.z));
            if (q.tint == stdemo::LabTint::Polish && size >= 0.12f - 1.0e-6f && std::fabs(q.base.x - p.at.x) < 0.2f &&
                std::fabs(q.base.y - p.at.y) < 0.2f) {
                found = true;
            }
        }
        missing += found ? 0 : 1;
    }
    s.expect(missing == 0, "a polished patch >= 0.12 m on every still strike point (A9.2): missing " + st::fmt_int(missing));
    // the only colour is light: every still part is chalk, brass or polish
    bool palette = true;
    for (const stdemo::LabPart& q : parts) {
        palette = palette && (q.tint == stdemo::LabTint::Chalk || q.tint == stdemo::LabTint::Brass || q.tint == stdemo::LabTint::Polish);
    }
    s.expect(palette, "zone 2's statics are chalk, brass and polish only (the only colour is light)");
    // the moving parts: a lantern with brass and polish per port, the bell, the signs, the pigeon (the whole strip at
    // once: the integration's camera culling off, as a tool would)
    FeelLab lab = make_lab(stdemo::default_strip().start_b);
    lab.set_view_cull(false);
    stdemo::LabWorldView v;
    lab.world_view(v);
    std::int32_t polish = 0;
    std::int32_t glass = 0;
    for (std::int32_t i = 0; i < v.part_count; ++i) {
        polish += v.parts[static_cast<std::size_t>(i)].tint == stdemo::LabTint::Polish ? 1 : 0;
        glass += v.parts[static_cast<std::size_t>(i)].tint == stdemo::LabTint::Glass ? 1 : 0;
    }
    s.expect(glass == 6 && polish == 6 + 3 + 4, "six lanterns; a polished patch on every port, every bell and every sign (pass M: three, four) (" +
                                                    st::fmt_int(glass) + " lanterns, " + st::fmt_int(polish) + " patches)");
    std::int32_t flames = 0;
    for (std::int32_t i = 0; i < v.glow_count; ++i) {
        flames += v.glows[static_cast<std::size_t>(i)].kind == stdemo::LabGlowKind::Flame ? 1 : 0;
    }
    // ruling 1 (the v1.0 sprint is the baseline): the world view also lights the chasm in view from below (its uplight),
    // so the lamps' lights are the ones at a lamp's flame
    std::int32_t lamp_lights = 0;
    for (std::int32_t i = 0; i < v.light_count; ++i) {
        const stdemo::LabLight& L = v.lights[static_cast<std::size_t>(i)];
        for (const st::StrikeLamp& l : lab.world().lamps) {
            if (std::fabs(L.pos.x - l.flame.x) < 0.6f && std::fabs(L.pos.y - l.flame.y) < 0.6f) {
                ++lamp_lights;
                break;
            }
        }
    }
    // (the v1.0 sprint draws a lit lamp's flame as three glows, its aura, its body and its core, and lights the unlit
    // post 5, which takes only morning hours, with its hour's colour: one more light at a lamp)
    s.expect(flames == 6 && lamp_lights == 3, "the two lamps lit at the start burn (an aura, a flame and a core each, one light each; post 5 "
                                                  "glows its hour: " + st::fmt_int(flames) + " flames, " + st::fmt_int(lamp_lights) +
                                                  " lamp lights of " + st::fmt_int(v.light_count) + ")");
}

// The lab's loop: a copy at post 1, the hit-stop that follows, the presentation clock, the motors.
void test_strike_loop_and_hitstop(Suite& s) {
    FeelLab lab = make_lab(stdemo::default_strip().start_b);
    const LabFrameKeys none;
    s.expect(lab.strike_layer() && lab.measures().phase_b, "a live lab runs the strike layer");
    s.expect(!lab.strike().pole.lit, "the pole starts capped");
    lab.update(1.0f / 60.0f, press_strike(), none);
    bool contact = false;
    std::int32_t frames = 0;
    for (; frames < 30 && !contact; ++frames) {
        contact = has_strike_event(lab, st::StrikeEventKind::Contact, st::StrikeContact::PoleTakesCopy);
        if (!contact) lab.update(1.0f / 60.0f, LabInput(), none);
    }
    s.expect(contact, "a strike 1.1 m from post 1 at rest takes the lamp's hour (the port, ACTION 2.6; a copy)");
    s.expect(lab.strike().pole.lit && lab.strike().pole.hour_min == 18 * 60 + 30, "the pole burns 18:30 (R1.4: kindled on that step)");
    // the freeze: 6 steps (6.2 pole takes), begun on the next step; the body holds, the clock runs on
    const st::Vec2 at = lab.body().pos;
    std::int32_t frozen = 0;
    std::uint32_t pres0 = lab.feedback_out().presentation_step;
    bool moved_while_frozen = false;
    for (std::int32_t i = 0; i < 12; ++i) {
        LabInput run;
        run.move = 1.0f;
        lab.step(run);
        if (lab.frozen()) {
            ++frozen;
            moved_while_frozen = moved_while_frozen || lab.body().pos.x != at.x;
        }
    }
    s.expect(frozen == 6, "a copy freezes 6 steps (6.2), counted " + st::fmt_int(frozen));
    s.expect(!moved_while_frozen, "nothing moves while frozen, the stick held or not (A8.1)");
    s.expect(lab.feedback_out().presentation_step > pres0 + 11u, "the presentation clock ran through the freeze (A8.2: the flame never freezes)");
    s.expect(lab.body().pos.x > at.x, "after the freeze the world steps again");
    // a strike pressed during a freeze is buffered and fires after it
    FeelLab l2 = make_lab(stdemo::default_strip().start_b);
    l2.step(press_strike());
    std::int32_t guard = 0;
    while (!l2.frozen() && guard < 30) {
        l2.step(LabInput());
        ++guard;
    }
    s.expect(l2.frozen(), "the copy's freeze is reached");
    l2.step(press_strike());   // pressed inside the freeze
    s.expect(l2.frozen() && l2.strike().phase == st::StrikePhase::Sweep, "pressed during the freeze: nothing happens yet");
    bool second = false;
    for (std::int32_t i = 0; i < 40 && !second; ++i) {
        l2.step(LabInput());
        second = l2.measures().sweeps >= 2;
    }
    s.expect(second, "the buffered press starts a sweep after the freeze (A8.1: input sampled and buffered through it)");
}

void test_two_levels_per_frame(Suite& s) {
    FeelLab lab = make_lab(stdemo::default_strip().start_b);
    const LabFrameKeys none;
    lab.update(1.0f / 60.0f, press_strike(), none);
    float low = 0.0f;
    float high = 0.0f;
    for (std::int32_t f = 0; f < 20; ++f) {
        lab.update(1.0f / 60.0f, LabInput(), none);
        low = st::max_of(low, lab.rumble().low);
        high = st::max_of(high, lab.rumble().high);
    }
    s.expect(std::fabs(low - 0.22f) < 1.0e-4f && std::fabs(high - 0.25f) < 1.0e-4f,
             "the copy plays L 0.22 then H 0.25 on the pad (6.1 'weight then click'): " + f3(static_cast<double>(low)) + " / " + f3(static_cast<double>(high)));
    for (std::int32_t f = 0; f < 120; ++f) {
        lab.update(1.0f / 60.0f, LabInput(), none);
    }
    s.expect(lab.rumble().low == 0.0f && lab.rumble().high == 0.0f, "then silence (nothing below the 0.12 floor is sent)");
    // a frame at 144 Hz that ran no step repeats the last levels (st::feedback_take_frame)
    lab.update(1.0f / 60.0f, press_strike(), none);
    // the rumble page owns the motors while open
    LabFrameKeys toggle;
    toggle.page_toggle = true;
    lab.update(1.0f / 60.0f, LabInput(), toggle);
    s.expect(lab.page().is_open(), "T opens the rumble page");
    lab.update(1.0f / 60.0f, LabInput(), none);
    s.expect(lab.rumble().low == 0.0f && lab.rumble().high == 0.0f, "with the page open (and nothing playing) the strike's rumble is not sent");
}

void test_camera_kick_and_substitutes(Suite& s) {
    FeelLab lab = make_lab(stdemo::default_strip().start_b);
    const LabFrameKeys none;
    const float y0 = lab.camera().pos.y;
    const float x0 = lab.camera().pos.x;
    lab.update(1.0f / 60.0f, press_strike(), none);
    bool flash = false;
    bool sub_bass = false;
    float kick = 0.0f;
    std::int32_t flash_frames = 0;
    for (std::int32_t f = 0; f < 40; ++f) {
        for (std::int32_t i = 0; i < lab.cue_count(); ++i) {
            sub_bass = sub_bass || lab.cue_at(i).kind == st::FeedbackCueKind::SubBass;
        }
        stdemo::LabWorldView v;
        lab.world_view(v);
        bool this_frame = false;
        for (std::int32_t i = 0; i < v.glow_count; ++i) {
            this_frame = this_frame || v.glows[static_cast<std::size_t>(i)].kind == stdemo::LabGlowKind::Flash;
        }
        flash = flash || this_frame;
        flash_frames += this_frame ? 1 : 0;
        kick = st::max_of(kick, std::fabs(lab.camera().pos.x - x0) + std::fabs(lab.camera().pos.y - y0));
        lab.update(1.0f / 60.0f, LabInput(), none);
    }
    s.expect(flash && flash_frames == 2, "the 2-frame emissive flash on the struck polished spot (6.5): " + st::fmt_int(flash_frames) + " frames");
    s.expect(sub_bass, "a sub-bass cue for the low-motor pulse (6.5, keyboard substitutes stay on for the pad too)");
    s.expect(kick > 0.001f && kick <= 0.0401f, "the sweep's camera kick moves the camera, capped 4 cm (6.3): " + f3(static_cast<double>(kick)) + " m");
}

// A8.2: in a hit-stop everything holds but the fire. Running east at a sweep's contact, the follow camera
// must not keep scrolling under the frozen world (finding 19), and the coat tail must not swing (finding 31).
void test_freeze_holds_camera_and_coat(Suite& s) {
    // (pass O: with the breath's style ON the freeze is held but not dead, the director's brief: she shakes and her
    // coat and scarf go on moving: test_figure_strike_move in test_feel_lab.cpp. This is the lab without the style.)
    FeelLab lab = make_lab(st::Vec2{54.4f, -0.46f});
    lab.set_breath_style(stdemo::LabBreathStyle::Off);
    LabInput run;
    run.move = 1.0f;
    for (std::int32_t i = 0; i < 60; ++i) lab.step(run);   // at full run
    LabInput hit = run;
    hit.strike_pressed = true;
    hit.strike_held = true;
    lab.step(hit);
    std::int32_t frozen = 0;
    float worst_cam = 0.0f;
    float worst_coat = 0.0f;
    float prev_x = lab.camera().pos.x;
    st::Vec2 prev_tip = lab.coat().p[stdemo::lab_coat_links];
    bool was_frozen = false;
    for (std::int32_t i = 0; i < 40; ++i) {
        lab.step(run);
        if (lab.frozen()) {
            ++frozen;
            if (was_frozen) {
                // between two frozen steps only the kick's hold and the shake may move the camera
                worst_cam = st::max_of(worst_cam, std::fabs(lab.camera().pos.x - prev_x));
                const st::Vec2 tip = lab.coat().p[stdemo::lab_coat_links];
                worst_coat = st::max_of(worst_coat, std::fabs(tip.x - prev_tip.x) + std::fabs(tip.y - prev_tip.y));
            }
        }
        was_frozen = lab.frozen();
        prev_x = lab.camera().pos.x;
        prev_tip = lab.coat().p[stdemo::lab_coat_links];
    }
    s.expect(frozen >= 4, "a running sweep met something and froze (" + st::fmt_int(frozen) + " frozen steps)");
    s.expect(worst_cam <= 0.0005f, "the camera's follow holds through the freeze (largest move between frozen steps " +
                                       f3(static_cast<double>(worst_cam)) + " m; the kick is held, A8.2)");
    s.expect(worst_coat == 0.0f, "the coat tail holds through the freeze (A8.2: everything but the fire)");
}

// 6.5 / finding 22: the refusal's "no" (two high pulses) flashes twice on the lamp, 8 steps apart; a dry
// tock once. A strip whose post 2 refuses an evening hour: copy at post 1, walk to post 2, strike.
void test_refusal_flashes_twice(Suite& s) {
    stdemo::Strip strip = stdemo::default_strip();
    strip.world.lamps[1].takes_from_min = 300;
    strip.world.lamps[1].takes_to_min = 540;
    strip.start = strip.start_b;
    FeelLab lab;
    lab.init(strip, st::feel_defaults(), "");
    const LabFrameKeys none;
    const float dt = 1.0f / 120.0f;   // one step a frame: every step's flash is seen
    lab.update(dt, press_strike(), none);
    for (std::int32_t i = 0; i < 60; ++i) lab.update(dt, LabInput(), none);
    s.expect(lab.strike().pole.lit, "the copy at post 1 lit the pole");
    LabInput walk;
    walk.move = 1.0f;
    walk.walk = true;
    for (std::int32_t i = 0; i < 600 && lab.body().pos.x < 56.0f; ++i) lab.update(dt, walk, none);
    for (std::int32_t i = 0; i < 120; ++i) lab.update(dt, LabInput(), none);
    const std::int32_t port = point_index(lab.world(), "post_2.port");
    lab.update(dt, press_strike(), none);
    std::vector<std::int32_t> onsets;
    bool was = false;
    std::int32_t clicks = 0;
    bool refused = false;
    for (std::int32_t f = 0; f < 80; ++f) {
        refused = refused || has_strike_event(lab, st::StrikeEventKind::Refuse);
        clicks += lab.contact_clicks();
        stdemo::LabWorldView v;
        lab.world_view(v);
        bool on = false;
        const st::Vec2 at = lab.world().points[static_cast<std::size_t>(port)].at;
        for (std::int32_t i = 0; i < v.glow_count; ++i) {
            const stdemo::LabGlow& g = v.glows[static_cast<std::size_t>(i)];
            on = on || (g.kind == stdemo::LabGlowKind::Flash && std::fabs(g.pos.x - at.x) < 0.05f && std::fabs(g.pos.y - at.y) < 0.05f);
        }
        if (on && !was) onsets.push_back(f);
        was = on;
        lab.update(dt, LabInput(), none);
    }
    s.expect(refused, "post 2 refuses the evening pole");
    s.expect(onsets.size() == 2 && onsets[1] - onsets[0] == 8, "the refusal flashes twice, 8 steps apart (" +
                                                                   st::fmt_int(static_cast<std::int64_t>(onsets.size())) + " flashes)");
    s.expect(clicks == 2, "and the stand-in contact sound clicks twice (" + st::fmt_int(clicks) + ")");
}

// Findings 23 and 28: post 5 wears a steady mark in the colour of the hours it takes (and no other post
// does); the glint the start's reach would have spent at load fires again on the first input.
void test_marks_and_first_glint(Suite& s) {
    FeelLab lab = make_lab(stdemo::default_strip().start_b);
    stdemo::LabWorldView v;
    lab.world_view(v);
    // ruling 1 (the v1.0 sprint is the baseline): the world view marks the chasms' lips too (its kerb lanterns), so the
    // lamps' marks are the ones at a lamp post
    std::vector<float> marks;
    for (std::int32_t i = 0; i < v.glow_count; ++i) {
        const stdemo::LabGlow& g = v.glows[static_cast<std::size_t>(i)];
        if (g.kind != stdemo::LabGlowKind::Mark) continue;
        for (const st::StrikeLamp& l : lab.world().lamps) {
            if (std::fabs(g.pos.x - l.flame.x) < 0.3f) {
                marks.push_back(g.pos.x);
                break;
            }
        }
    }
    bool all_on_post5 = !marks.empty();
    for (const float x : marks) all_on_post5 = all_on_post5 && std::fabs(x - 67.2f) < 0.25f;
    // (the v1.0 sprint marks the hour-locked lantern twice: its glass and a glow above the port)
    s.expect(all_on_post5 && marks.size() == 2, "the steady marks at the lamps are post 5's (it takes only morning hours): " +
                                                     st::fmt_int(static_cast<std::int64_t>(marks.size())));
    const std::int32_t port = point_index(lab.world(), "post_1.port");
    for (std::int32_t i = 0; i < 30; ++i) lab.step(LabInput());   // the game loading: no input
    s.expect(lab.strike().glint_left[static_cast<std::size_t>(port)] == 0, "the load-time glint has run out");
    LabInput nudge;
    nudge.move = 0.4f;
    lab.step(nudge);
    s.expect(lab.strike().glint_left[static_cast<std::size_t>(port)] > 0, "the first input re-arms it: post 1's port glints again");
}

void test_pigeon_and_pole_flame(Suite& s) {
    // A10.3: the pigeon is never struck; with it in the air arc she gathers the pole
    feel_script::PlaythroughB play(true, nullptr, feel_text());
    s.expect(play.play() == 0, "the phase B play-through sees every verb");
    std::int32_t gathers = 0;
    std::int32_t living_contacts = 0;
    for (const stdemo::LabStrikeEvent& e : play.strike_events()) {
        gathers += e.e.kind == st::StrikeEventKind::CheckSwing ? 1 : 0;
        living_contacts += (e.e.kind == st::StrikeEventKind::Contact && e.e.target == st::StrikeTargetKind::Living) ? 1 : 0;
    }
    s.expect(gathers >= 1 && living_contacts == 0, "the pigeon makes her gather the pole; it is never struck");
    FeelLab lab = make_lab(stdemo::default_strip().start_b);
    lab.update(1.0f / 60.0f, press_strike(), LabFrameKeys());
    for (std::int32_t f = 0; f < 40; ++f) lab.update(1.0f / 60.0f, LabInput(), LabFrameKeys());
    stdemo::LabWorldView v;
    lab.world_view(v);
    bool pole_flame = false;
    for (std::int32_t i = 0; i < v.glow_count; ++i) {
        pole_flame = pole_flame || v.glows[static_cast<std::size_t>(i)].kind == stdemo::LabGlowKind::PoleFlame;
    }
    s.expect(pole_flame, "a lit pole shows its flame at the tip");
}

// Records and measures (the brief): seconds to the first strike and bounce, confusions, perfect rates.
void test_measures(Suite& s) {
    feel_script::PlaythroughB play(true, nullptr, feel_text());
    play.play();
    const stdemo::LabMeasures& m = play.lab().measures();
    s.expect(m.first_lamp_step >= 0 && m.first_bounce_step > m.first_lamp_step, "time to the first lamp struck and to the first bounce are measured");
    s.expect(m.resolves_pad >= 1 && m.resolves_keys >= 1 && m.perfect_pad + m.perfect_keys == m.plants_perfect,
             "perfect plants are counted by the device of the press (pad / keyboard)");
    s.expect(m.max_frozen_in_120 <= 16, "never more than 16 frozen steps in 120 (A8.4): " + st::fmt_int(m.max_frozen_in_120));
    std::string text;
    stdemo::append_measures(text, m);
    s.expect(text.find("time to first lamp struck") != std::string::npos && text.find("per 10 minutes") != std::string::npos &&
                 text.find("perfect plants: pad") != std::string::npos && text.find("motor levels of the events (6.1") != std::string::npos,
             "the measures print the gate's numbers");
    // a confusion: a plant pressed in the air with a port in the arc and no iron under her
    FeelLab lab = make_lab(stdemo::default_strip().start_b);
    LabInput jump;
    jump.jump_pressed = true;
    jump.jump_held = true;
    lab.step(jump);
    jump.jump_pressed = false;
    for (std::int32_t i = 0; i < 20; ++i) lab.step(jump);
    LabInput plant = press_strike();
    plant.down = true;
    plant.jump_held = true;
    lab.step(plant);
    for (std::int32_t i = 0; i < 120; ++i) lab.step(LabInput());
    s.expect(lab.measures().plants_unlatched == 1 && lab.measures().confusions_plant_for_sweep == 1,
             "a plant over bare floor with post 1's port in the arc is one strike / plant confusion");
}

// The phase B play-through twice: the same text, the same traces; its record replays byte for byte;
// the committed record replays; A8.5: the same contacts, plants and flame hours with hit-stop off.
std::string replay_record(const std::string& text, bool& ok, std::string& why, std::string* trace) {
    stdemo::FeelRecord r;
    stdemo::ReplayError err;
    ok = false;
    if (!stdemo::parse_feel_record(text, r, err)) {
        why = "line " + st::fmt_int(err.line) + ": " + err.message;
        return std::string();
    }
    FeelLab lab;
    lab.init(stdemo::default_strip(), st::feel_defaults(), "");
    lab.set_trace(trace);
    stdemo::FeelRecorder again;
    again.begin_like(r);
    lab.set_recorder(&again, false);
    stdemo::FeelReplay rp;
    if (!rp.begin(r, lab, 0.0f, why)) {
        return std::string();
    }
    for (std::int32_t i = 0; i < rp.marks_hit_count(); ++i) {
        again.mark(0, r.marks[static_cast<std::size_t>(rp.mark_hit(i))].name, rp.mark_hit_digest(i));
    }
    while (!rp.finished()) {
        rp.step(lab, nullptr);
        for (std::int32_t i = 0; i < rp.marks_hit_count(); ++i) {
            const stdemo::ReplayMark& m = r.marks[static_cast<std::size_t>(rp.mark_hit(i))];
            again.mark(m.at, m.name, rp.mark_hit_digest(i));
        }
    }
    ok = rp.finish(lab);
    if (!ok) {
        why = "marks bad " + st::fmt_int(rp.marks_bad()) + ", event mismatches " + st::fmt_int(rp.event_mismatches()) +
              (rp.mismatch_lines() > 0 ? " (" + rp.mismatch_line(0) + ")" : std::string());
    }
    lab.set_recorder(nullptr, false);
    lab.set_trace(nullptr);
    return again.text(stdemo::lab_digest(lab));
}

void test_playthrough_b_records(Suite& s) {
    const std::string text = feel_text();
    stdemo::FeelRecorder r1;
    std::string t1;
    feel_script::PlaythroughB a(true, &r1, text, &t1);
    const std::int32_t ra = a.play();
    std::string t2;
    feel_script::PlaythroughB b(true, nullptr, text, &t2);
    b.play();
    s.expect(ra == 0, "every phase B verb seen");
    s.expect(a.output() == b.output(), "the play-through twice: the same text");
    s.expect(!t1.empty() && t1 == t2, "the play-through twice: byte-equal body + strike + feedback traces (" +
                                          st::fmt_int(static_cast<std::int64_t>(t1.size())) + " bytes)");
    const std::string rec = r1.text(stdemo::lab_digest(a.lab()));
    s.expect(rec.find("\nsunturn_feel_replay " + st::fmt_int(stdemo::feel_record_format) + "\n") != std::string::npos &&
                 rec.find("\nhitstop on\n") != std::string::npos && rec.find("\nsev ") != std::string::npos &&
                 rec.find("\nstick ") != std::string::npos,
             "a record of the current format (" + st::fmt_int(stdemo::feel_record_format) +
                 "): the hit-stop setting, the strike events and the stick at the presses (R5)");
    bool ok = false;
    std::string why;
    std::string tr;
    const std::string regenerated = replay_record(rec, ok, why, &tr);
    s.expect(ok, "the record replays: every mark, body and strike event, the end digest (" + why + ")");
    s.expect(regenerated == rec, "the replay writes the record again byte for byte");
    s.expect(tr == t1, "the replay's traces equal the play-through's");
    if (!g_data_dir.empty()) {
        std::string committed;
        s.expect(read_file(g_data_dir + "/feel_playthrough_B_replay.txt", committed), "the committed phase B record exists");
        s.expect(committed == rec, "it equals what the play-through records now");
        bool ok2 = false;
        std::string why2;
        replay_record(committed, ok2, why2, nullptr);
        s.expect(ok2, "the committed phase B record replays (" + why2 + ")");
    }
    // A8.5: the hit-stop setting changes only which steps freeze; the same play-through decides its input
    // from what it sees, so with hit-stop off it plays the same verbs to the same outcomes.
    feel_script::PlaythroughB off(true, nullptr, text, nullptr, st::HitstopSetting::Off);
    off.play();
    const stdemo::LabMeasures& mo = off.lab().measures();
    const stdemo::LabMeasures& ma = a.lab().measures();
    s.expect(mo.frozen_steps == 0 && mo.contacts == ma.contacts && mo.plant_resolves == ma.plant_resolves &&
                 mo.plants_perfect == ma.plants_perfect,
             "hit-stop off: no frozen step, the same contacts and plants (A8.5)");
    bool same_flames = off.lab().world().lamps.size() == a.lab().world().lamps.size();
    for (std::size_t i = 0; same_flames && i < a.lab().world().lamps.size(); ++i) {
        same_flames = off.lab().world().lamps[i].lit == a.lab().world().lamps[i].lit &&
                      off.lab().world().lamps[i].hour_min == a.lab().world().lamps[i].hour_min;
    }
    s.expect(same_flames, "hit-stop off: the same flames and hours at the end (A8.5)");
}

// J5 (pass J-2): the goal "light them all": the count, the clock, the end, the restart, the hint and the record.
namespace goal_test {

void walk_to(FeelLab& lab, float x) {
    for (std::int32_t i = 0; i < 2000 && std::fabs(lab.body().pos.x - x) > 0.04f; ++i) {
        LabInput in;
        in.move = x > lab.body().pos.x ? 1.0f : -1.0f;
        in.walk = true;
        lab.step(in);
    }
    for (std::int32_t i = 0; i < 60; ++i) lab.step(LabInput());
}

void face_right(FeelLab& lab) {
    if (lab.body().facing < 0) {
        LabInput in;
        in.move = 1.0f;
        in.walk = true;
        lab.step(in);
        for (std::int32_t i = 0; i < 30; ++i) lab.step(LabInput());
    }
}

void sweep(FeelLab& lab) {
    LabInput in;
    in.strike_pressed = true;
    in.strike_held = true;
    lab.step(in);
    for (std::int32_t i = 0; i < 90; ++i) lab.step(LabInput());
}

void press_e(FeelLab& lab) {
    LabInput in;
    in.hands_pressed = true;
    in.hands_held = true;
    lab.step(in);
    for (std::int32_t i = 0; i < 30; ++i) lab.step(LabInput());
}

}  // namespace goal_test

void test_goal_light_them_all(Suite& s) {
    using goal_test::face_right;
    using goal_test::press_e;
    using goal_test::sweep;
    using goal_test::walk_to;
    // the count: the six posts count, two burn at the start; nothing runs before the first strike
    FeelLab lab = make_lab(stdemo::default_strip().start_b);
    std::vector<std::string> lines;
    lab.goal_lines(lines);
    s.expect(lab.goal().total == 6 && lab.goal().lit == 2, "the lamps that count: the six posts, two burning");
    s.expect(lines.size() == 1 && lines[0] == "Lambalar 2 / 6 \xC2\xB7 Lamps 2 / 6", "the HUD line, Turkish first: " + (lines.empty() ? std::string() : lines[0]));
    for (std::int32_t i = 0; i < 240; ++i) lab.step(LabInput());
    s.expect(lab.goal().stage == stdemo::GoalStage::Waiting && lab.goal().clock_steps == 0, "the clock waits for the first strike");
    // the first strike starts the clock (post 1: the capped pole takes a copy, the count stays 2)
    sweep(lab);
    s.expect(lab.goal().stage == stdemo::GoalStage::Running && lab.goal().clock_steps == 91u, "the clock runs from the strike's step (91 steps later: " +
                                                                                         st::fmt_int(static_cast<std::int64_t>(lab.goal().clock_steps)) + ")");
    lab.goal_lines(lines);
    s.expect(!lines.empty() && lines[0] == "Lambalar 2 / 6 \xC2\xB7 Lamps 2 / 6 \xC2\xB7 0:00", "the clock shows beside the count: " + (lines.empty() ? std::string() : lines[0]));
    // the hint: standing near post 5 (it takes only 05:00-09:00) with an evening pole. Ruling 1 (the v1.0 sprint is the
    // baseline): it comes after 3 s near the lamp (360 steps; pass J waited 60 s), 1.5 s at a dead end
    walk_to(lab, 66.4f);
    // (she came near it on the way: count from the steps already spent there)
    const std::int32_t wait = 360 - lab.goal().near_steps;
    for (std::int32_t i = 0; i < wait - 2; ++i) lab.step(LabInput());
    std::string hint;
    st::Vec3 at;
    s.expect(wait > 4 && !lab.goal_hint(hint, at), "no hint before 3 s at the lamp");
    for (std::int32_t i = 0; i < 4; ++i) lab.step(LabInput());
    s.expect(lab.goal_hint(hint, at) && hint.find("05:00-09:00") != std::string::npos && std::fabs(at.x - 67.2f) < 0.01f,
             "after 3 s at post 5 with an evening pole: one line beside it (" + hint + ")");
    walk_to(lab, 64.6f);
    s.expect(!lab.goal_hint(hint, at), "it goes when she moves on");
    // a dead end: the evening pole overwrites post 4's morning flame; post 5's hour is gone; E starts again
    walk_to(lab, 62.8f);
    face_right(lab);
    sweep(lab);
    s.expect(lab.world().lamps[3].lit && lab.world().lamps[3].hour_min == 18 * 60 + 30 && lab.goal().dead_end,
             "post 4 overwritten with 18:30: no morning flame is left (a dead end)");
    walk_to(lab, 66.4f);
    for (std::int32_t i = 0; i < stdemo::lab_goal_hint_steps; ++i) lab.step(LabInput());
    s.expect(lab.goal_hint(hint, at) && hint.find("R (bas\xC4\xB1l\xC4\xB1 tut): ba\xC5\x9Ftan") != std::string::npos, "the dead end's line says holding R starts again (" + hint + ")");
    press_e(lab);
    s.expect(lab.goal().stage == stdemo::GoalStage::Waiting && lab.goal().lit == 2 && lab.goal().rounds_left == 1 &&
                 lab.world().lamps[3].hour_min == 7 * 60 + 10 && !lab.strike().pole.lit,
             "E at a dead end: the lamps as laid (post 4 07:10 again), the pole capped, the clock waiting");
    // the end: the scripted run lights all six; the round's event; E starts again; the best time stays
    stdemo::FeelRecorder rec;
    feel_script::PlaythroughB run(true, &rec, feel_text());
    s.expect(run.play_goal() == 0, "the scripted run lights every lamp, ends the round and E starts it again");
    const stdemo::LabGoal& g = run.lab().goal();
    s.expect(g.rounds_done == 1 && g.best_steps > 0 && g.best_steps < 60 * 120, "one round done, its time is the best (" +
                                                                                     stdemo::goal_clock_text(static_cast<std::uint32_t>(g.best_steps)) + ")");
    const std::string& out = run.output();
    s.expect(out.find("HUD: Hepsi yand\xC4\xB1 \xC2\xB7 ") != std::string::npos && out.find("HUD: En iyi \xC2\xB7 Best ") != std::string::npos,
             "the end's lines: \"Hepsi yand\xC4\xB1 \xC2\xB7 m:ss\" with the best under it");
    s.expect(out.find("the sky at 19.25 h") != std::string::npos, "3 s after the end the sky has slid to dusk (19.25 h)");
    // the record: the round's result is a line in it; it replays, the round compared exactly
    const std::string text = rec.text(stdemo::lab_digest(run.lab()));
    const std::size_t rpos = text.find("\nround ");
    s.expect(rpos != std::string::npos && text.find(" done ", rpos) != std::string::npos, "the session record has the round's result");
    bool ok = false;
    std::string why;
    const std::string again = replay_record(text, ok, why, nullptr);
    s.expect(ok && again == text, "the goal record replays (the round matched) and is written again byte for byte (" + why + ")");
    std::string bad = text;
    // the round's result must be there to be broken: without it this check fails as a check, never as a crash
    // (a replace at npos threw std::out_of_range and aborted the whole binary before its summary)
    const std::size_t d = rpos == std::string::npos ? std::string::npos : bad.find(" done ", rpos);
    bool ok2 = true;
    std::string why2 = "the record has no round's result to break";
    if (d != std::string::npos) {
        bad.replace(d, 6, " left ");
        why2.clear();
        replay_record(bad, ok2, why2, nullptr);
    }
    s.expect(d != std::string::npos && !ok2 && why2.find("round") != std::string::npos,
             "a record whose round differs fails its replay (" + why2 + ")");
    if (!g_data_dir.empty()) {
        std::string committed;
        s.expect(read_file(g_data_dir + "/feel_playthrough_goal_replay.txt", committed) && committed == text,
                 "the committed goal record equals what the scripted run records now");
    }
}

// The strike layer never moves the body unasked: phase A's play-through input, replayed with the layer
// on (no strike or cap is pressed in it), gives the same body trace as the phase A replay.
void test_layer_leaves_the_body_alone(Suite& s) {
    if (g_data_dir.empty()) {
        s.expect(false, "--data is needed");
        return;
    }
    std::string text;
    s.expect(read_file(g_data_dir + "/feel_playthrough_A_replay.txt", text), "the phase A record exists");
    stdemo::FeelRecord r;
    stdemo::ReplayError err;
    s.expect(stdemo::parse_feel_record(text, r, err) && r.format == 1, "it is a format-1 record");
    std::string ta;
    FeelLab a;
    a.init(stdemo::default_strip(), st::feel_defaults(), "");
    a.set_trace(&ta);
    stdemo::FeelReplay rp;
    std::string why;
    rp.begin(r, a, 0.0f, why);
    s.expect(!a.strike_layer(), "a format-1 record replays with the strike layer off");
    while (!rp.finished()) rp.step(a, nullptr);
    s.expect(rp.finish(a), "and replays OK");
    // the same input stream into a lab with the layer on
    std::string tb;
    FeelLab b;
    stdemo::Strip strip = stdemo::default_strip();
    strip.start = r.start;
    b.init(strip, st::feel_defaults(), "");
    b.restart(r.start_body(), r.preset, r.start);
    std::size_t next = 0;
    std::string body_b;
    for (std::uint32_t k = 0; k < r.step_count; ++k) {
        while (next < r.retunes.size() && r.retunes[next].at == k) {
            b.set_body_numbers(stdemo::body_from_tunes(r.retunes[next].tunes), r.retunes[next].preset);
            ++next;
        }
        LabInput in;
        r.input_at(k, in);
        b.step(in);
        st::BodyEvents none;
        st::append_body_trace(body_b, b.body(), st::BodyInput(), none);
    }
    // compare the bodies step by step (the trace lines of the layer-on lab also carry strike lines)
    std::string body_a;
    FeelLab a2;
    a2.init(stdemo::default_strip(), st::feel_defaults(), "");
    stdemo::FeelReplay rp2;
    rp2.begin(r, a2, 0.0f, why);
    while (!rp2.finished()) {
        rp2.step(a2, nullptr);
        st::BodyEvents none;
        st::append_body_trace(body_a, a2.body(), st::BodyInput(), none);
    }
    s.expect(b.strike_layer() && !body_a.empty() && body_a == body_b,
             "phase A's input with the strike layer on: the same body, step for step (" + st::fmt_int(static_cast<std::int64_t>(r.step_count)) +
                 " steps)");
}

void test_record_b_corrupt(Suite& s) {
    stdemo::FeelRecorder rec;
    FeelLab lab = make_lab(stdemo::default_strip().start_b);
    rec.begin(lab, "2026.11.28-10.00.00");
    lab.set_recorder(&rec, true);
    const LabFrameKeys none;
    for (std::int32_t f = 0; f < 200; ++f) {
        LabInput in;
        in.move = f > 60 ? 1.0f : 0.0f;
        in.strike_pressed = f == 10 || f == 150;
        in.strike_held = in.strike_pressed;
        in.pad = f > 100;
        lab.update(1.0f / 60.0f, in, none);
    }
    lab.set_recorder(nullptr, false);
    const std::string text = rec.text(stdemo::lab_digest(lab));
    stdemo::FeelRecord r;
    stdemo::ReplayError err;
    s.expect(stdemo::parse_feel_record(text, r, err) && r.format == stdemo::feel_record_format && !r.strike_events.empty(),
             "a session record is of the current format (" + st::fmt_int(stdemo::feel_record_format) + ") with strike events");
    s.expect(r.start.x == stdemo::default_strip().start_b.x, "it starts where the session began (" + f3(static_cast<double>(r.start.x)) + ")");
    std::string no_hs = text;
    const std::size_t h = no_hs.find("\nhitstop on\n");
    no_hs.erase(h + 1, 11);
    s.expect(!stdemo::parse_feel_record(no_hs, r, err) && err.message.find("hitstop") != std::string::npos, "a session record without 'hitstop' is refused");
    std::string bad_sev = text;
    const std::size_t sp = bad_sev.find("\nsev ");
    const std::size_t se = bad_sev.find(' ', bad_sev.find(' ', sp + 5) + 1);
    bad_sev.replace(sp + 5, se - sp - 5, "0 swat");
    s.expect(!stdemo::parse_feel_record(bad_sev, r, err) && err.message.find("sev") != std::string::npos, "an unknown strike event is refused");
    std::string with_tune = text;
    const std::size_t tn = with_tune.find("\ntunes ");
    const std::size_t te = with_tune.find('\n', tn + 1);
    with_tune.replace(tn + 1, te - tn - 1, "tunes 1\ntune strike.ground_radius 99");
    s.expect(!stdemo::parse_feel_record(with_tune, r, err) && err.message.find("range") != std::string::npos,
             "a strike tune out of its range is refused");
    // a world changed under the record is refused
    stdemo::Strip other = stdemo::default_strip();
    other.world.points[1].at.x += 0.1f;
    FeelLab l2;
    l2.init(other, st::feel_defaults(), "");
    stdemo::FeelReplay rp;
    std::string why;
    stdemo::FeelRecord good;
    stdemo::parse_feel_record(text, good, err);
    s.expect(!rp.begin(good, l2, 0.0f, why) && why.find("zone 2") != std::string::npos, "a lab whose zone 2 was moved refuses the record");
}

// R5 (the designer, 2026-11-28; DIRECTOR_NOTES 22): the record keeps the stick. A session record (format 3)
// stores the pad stick (x, y, its angle and magnitude) at every strike and plant press; it replays and is
// written again byte for byte; a format-2 record still replays; the confusion measure counts the presses
// within 10 degrees of the plant cone's edge (35 degrees from straight down).
void test_record_keeps_the_stick(Suite& s) {
    // the measure itself
    const float edge = stdemo::lab_plant_cone_edge_deg();
    s.expect(edge > 34.9f && edge < 35.0f, "the cone's edge is atan(0.7) from straight down: " + f3(static_cast<double>(edge)));
    auto at_deg = [](float from_down, float mag, float& x, float& y) {
        const st::Vec2 d = st::det_dir_from_deg(-90.0f + from_down);
        x = d.x * mag;
        y = d.y * mag;
    };
    float x = 0.0f;
    float y = 0.0f;
    at_deg(0.0f, 1.0f, x, y);
    s.expect(!stdemo::lab_stick_near_cone_edge(x, y) && st::stick_in_down_cone(x, y), "straight down: a plant, not near the edge");
    at_deg(30.0f, 1.0f, x, y);
    s.expect(stdemo::lab_stick_near_cone_edge(x, y) && st::stick_in_down_cone(x, y), "30 deg: inside the cone, near its edge");
    at_deg(42.0f, 1.0f, x, y);
    s.expect(stdemo::lab_stick_near_cone_edge(x, y) && !st::stick_in_down_cone(x, y), "42 deg: outside the cone, near its edge");
    at_deg(-42.0f, 1.0f, x, y);
    s.expect(stdemo::lab_stick_near_cone_edge(x, y), "42 deg to the other side: near the edge too");
    at_deg(60.0f, 1.0f, x, y);
    s.expect(!stdemo::lab_stick_near_cone_edge(x, y), "60 deg: not near the edge");
    at_deg(35.0f, 0.2f, x, y);
    s.expect(!stdemo::lab_stick_near_cone_edge(x, y), "a stick inside its deadzone has no angle that counts");
    s.expect(!stdemo::lab_stick_near_cone_edge(0.0f, 0.0f), "a keyboard press (stick 0, 0) is not counted");

    // a session: pad presses at chosen stick angles, in the air over bollard 1 and on the ground
    stdemo::FeelRecorder rec;
    FeelLab lab = make_lab(stdemo::default_strip().start_b);
    rec.begin(lab, "2026.11.28-12.00.00");
    lab.set_recorder(&rec, true);
    const LabFrameKeys none;
    const float angles[] = {0.0f, 30.0f, 42.0f, 60.0f, 33.0f};
    std::int32_t k = 0;
    std::int32_t pressed = 0;
    for (std::int32_t f = 0; f < 420; ++f) {
        LabInput in;
        in.move = f > 30 ? 1.0f : 0.0f;
        in.stick_x = in.move;
        if (f % 80 == 40 && k < 5) {
            at_deg(angles[k], 1.0f, in.stick_x, in.stick_y);
            in.down = st::stick_in_down_cone(in.stick_x, in.stick_y);
            in.strike_pressed = true;
            in.strike_held = true;
            in.pad = true;
            ++k;
            ++pressed;
        }
        if (f % 80 == 20) {
            in.jump_pressed = true;
        }
        in.jump_held = f % 80 >= 20 && f % 80 < 50;
        lab.update(1.0f / 60.0f, in, none);
    }
    LabInput kb = press_strike();   // one keyboard press: stick 0, 0
    lab.update(1.0f / 60.0f, kb, none);
    ++pressed;
    for (std::int32_t f = 0; f < 60; ++f) lab.update(1.0f / 60.0f, LabInput(), none);
    lab.set_recorder(nullptr, false);
    const std::string text = rec.text(stdemo::lab_digest(lab));
    const std::string head = "\nsunturn_feel_replay " + st::fmt_int(stdemo::feel_record_format) + "\n";
    s.expect(stdemo::feel_record_format >= 3 && text.find(head) != std::string::npos,
             "a session record is of the current format (" + st::fmt_int(stdemo::feel_record_format) + ", format 3 or later)");
    stdemo::FeelRecord r;
    stdemo::ReplayError err;
    s.expect(stdemo::parse_feel_record(text, r, err) && r.format == stdemo::feel_record_format, "it parses as that format (" + err.message + ")");
    s.expect(static_cast<std::int32_t>(r.sticks.size()) == pressed, "one 'stick' line per strike press: " +
                                                                          st::fmt_int(static_cast<std::int64_t>(r.sticks.size())) + " of " + st::fmt_int(pressed));
    bool exact = r.sticks.size() == 6u;
    for (std::size_t i = 0; exact && i < 5u; ++i) {
        float ex = 0.0f;
        float ey = 0.0f;
        at_deg(angles[i], 1.0f, ex, ey);
        const stdemo::FeelStickPress& p = r.sticks[i];
        exact = p.x == ex && p.y == ey && p.angle_deg == stdemo::lab_stick_angle_deg(ex, ey) &&
                p.magnitude == stdemo::lab_stick_magnitude(ex, ey);
    }
    s.expect(exact && r.sticks.size() == 6u && r.sticks[5].magnitude == 0.0f, "each keeps the stick's x, y, angle and magnitude, bit for bit");
    const stdemo::StickEdgeCount c = stdemo::count_stick_edge(r.sticks);
    s.expect(c.presses == 6 && c.deflected == 5 && c.near_edge == 3 && c.near_inside == 2 && c.near_outside == 1,
             "the confusion measure: 3 presses near the cone's edge (2 inside it, 1 outside) of 5 with the stick deflected");
    const stdemo::LabMeasures& m = lab.measures();
    s.expect(m.stick_presses == c.presses && m.stick_deflected == c.deflected && m.stick_near_edge == c.near_edge &&
                 m.stick_near_inside == c.near_inside && m.stick_near_outside == c.near_outside,
             "the live lab's measures count the same");
    std::string mt;
    stdemo::append_measures(mt, m);
    s.expect(mt.find("near the plant cone's edge") != std::string::npos, "the measures print it");
    bool ok = false;
    std::string why;
    const std::string again = replay_record(text, ok, why, nullptr);
    s.expect(ok, "the session record replays (" + why + ")");
    s.expect(again == text, "and is written again byte for byte, its stick lines included");
    // the same record as format 2 (no stick lines, five counts): it still replays
    std::string f2 = text;
    const std::size_t hp = f2.find(head);
    f2.replace(hp, head.size(), "\nsunturn_feel_replay 2\n");
    std::string lines;
    std::size_t pos = 0;
    while (pos < f2.size()) {
        std::size_t e = f2.find('\n', pos);
        if (e == std::string::npos) e = f2.size();
        std::string line = f2.substr(pos, e - pos);
        pos = e + 1;
        if (line.rfind("stick ", 0) == 0) continue;
        if (line.rfind("counts ", 0) == 0) line = line.substr(0, line.rfind(' '));
        lines += line + "\n";
    }
    stdemo::FeelRecord r2;
    s.expect(stdemo::parse_feel_record(lines, r2, err) && r2.format == 2 && r2.sticks.empty(), "the format-2 copy parses (" + err.message + ")");
    bool ok2 = false;
    std::string why2;
    replay_record(lines, ok2, why2, nullptr);
    s.expect(ok2, "a format-2 record still replays (" + why2 + ")");
    // a broken stick line is refused
    std::string bad = text;
    const std::size_t sp = bad.find("\nstick ");
    bad.insert(sp + 7, "x ");
    s.expect(!stdemo::parse_feel_record(bad, r, err) && err.message.find("stick") != std::string::npos, "a bad 'stick' line is refused");
}

// R2 in the lab: every bounce of the play-through that comes down within 1.6 m of its apex (+ a perfect's
// extra 0.35 m) lands light, and its thump never reaches the spring's own pulse on either motor.
void test_spring_landings_light_and_under_the_spring(Suite& s) {
    feel_script::PlaythroughB play(true, nullptr, feel_text());
    play.play();
    const stdemo::LabMeasures& m = play.lab().measures();
    // the bollard bounces (falls of 1.6 m ordinary, 1.95 m perfect) land light; the two bar bounces (falls of
    // 2.75 and 2.4 m, beyond 1.6 m + the perfect's 0.35) keep the ordinary rule
    s.expect(m.spring_landings_light == 2 && m.spring_landings_ordinary == 2,
             "the bollard bounces land light, the bar bounces by the ordinary rule: " + st::fmt_int(m.spring_landings_light) + " light, " +
                 st::fmt_int(m.spring_landings_ordinary) + " by the ordinary rule");
    s.expect(m.spring_landings_over == 0, "no spring landing's thump reaches its spring's pulse (" + st::fmt_int(m.spring_landings_over) + ")");
    s.expect(m.spring_landing_low_max < m.pattern_low[static_cast<std::size_t>(st::RumblePatternId::PlantOrdinary)],
             "the strongest spring landing (low " + f3(static_cast<double>(m.spring_landing_low_max)) + ") is under an ordinary plant's low");
}

struct Test {
    const char* name;
    void (*fn)(Suite&);
};

}  // namespace

// Pass K: the street's picture tiles as cards behind the strip. The artist's backdrop.json becomes cards with
// cozykit/cards.py's ids; probe_feel.json carries them (the committed file: read, far to near, one static per
// card at its place); a broken entry is left out, a missing asset skipped with one line; the goal's end hour
// moves only the sky (no digest changes, the strip's collision and zone 2 untouched).
void test_backdrop_cards(Suite& s) {
    const std::string art =
        "{\"tiles\": [{\"file\": \"a.png\", \"layer\": \"front\", \"rect\": [16, 37.5, -3.5, 12], \"z\": 2.5},"
        " {\"file\": \"b.png\", \"layer\": \"front\", \"rect\": [37.5, 69.75, -3.5, 12], \"z\": 2.5},"
        " {\"file\": \"c.jpg\", \"layer\": \"far\", \"rect\": [-58.2, 162.8, -52.35, 102.35], \"z\": 200}]}";
    std::vector<stdemo::LabCard> cards;
    std::vector<std::string> messages;
    s.expect(stdemo::cards_from_backdrop_json(art, "gurup", cards, messages) && cards.size() == 3, "backdrop.json: three tiles, three cards");
    s.expect(cards.size() == 3 && cards[0].asset == "bkd_gurup_far_0" && cards[1].asset == "bkd_gurup_front_0" && cards[2].asset == "bkd_gurup_front_1",
             "the ids cozykit/cards.py gives, far to near");
    s.expect(cards.size() == 3 && std::fabs(cards[1].x - 26.75f) < 1e-4f && std::fabs(cards[1].y + 3.5f) < 1e-4f && std::fabs(cards[1].z - 2.5f) < 1e-4f &&
                 std::fabs(cards[1].width - 21.5f) < 1e-4f && std::fabs(cards[1].height - 15.5f) < 1e-4f,
             "a card stands at the middle of its tile's lower edge, the tile's size");
    messages.clear();
    s.expect(!stdemo::cards_from_backdrop_json("{\"tiles\": [{\"layer\": \"side\", \"rect\": [0, 1, 0, 1]}]}", "gurup", cards, messages) &&
                 cards.empty() && !messages.empty(), "an unknown layer is an error, with a message");

    // the lab's own probe (probe_lab.json, feel_tool probe-json's whole file since the v1.0 sprint made probe_feel.json
    // chapter I's own data): its "backdrop" list, far to near, and the frame's statics
    if (!g_data_dir.empty()) {
        std::string text;
        st::json::Value root;
        st::json::ParseError pe;
        s.expect(read_file(g_data_dir + "/probe_lab.json", text) && st::json::parse(text, root, pe), "probe_lab.json parses");
        float end_hour = 0.0f;
        messages.clear();
        s.expect(stdemo::read_probe_feel_backdrop(root, cards, end_hour, messages) && messages.empty(), "its backdrop list reads cleanly");
        s.expect(cards.size() >= 2, "probe_lab.json carries the cards (" + st::fmt_int(static_cast<std::int64_t>(cards.size())) + ")");
        bool ordered = true;
        for (std::size_t i = 1; i < cards.size(); ++i) {
            ordered = ordered && cards[i - 1].z >= cards[i].z;
        }
        s.expect(ordered && !cards.empty() && cards.front().asset.find("_far_") != std::string::npos, "far to near: the far card first");
        s.expect(end_hour > stdemo::lab_backdrop_hour + 1.5f, "the goal's end slides from dusk to night (" + st::fmt_int(static_cast<std::int64_t>(end_hour * 100.0f)) + ")");
        const st::json::Value* hour = root.find("start_hour");
        s.expect(hour != nullptr && std::fabs(hour->as_float(0.0f) - stdemo::lab_backdrop_hour) < 1e-4f, "the lab starts at the backdrop's hour (dusk)");
        std::vector<stdemo::LabStatic> statics;
        std::vector<std::string> skipped;
        stdemo::backdrop_frame_statics(cards, nullptr, statics, skipped);
        bool placed = statics.size() == cards.size() && skipped.empty();
        for (std::size_t i = 0; placed && i < statics.size(); ++i) {
            placed = statics[i].asset == cards[i].asset && statics[i].pos.x == cards[i].x && statics[i].pos.y == cards[i].y &&
                     statics[i].pos.z == cards[i].z && statics[i].slot == "emit_card" && statics[i].nits == cards[i].nits && !statics[i].shadows &&
                     statics[i].scale.x == 1.0f && statics[i].scale.y == 1.0f && statics[i].scale.z == 1.0f;
        }
        s.expect(placed, "one static per card in the frame, at its place, far to near, its slot and nits, no shadows");
        // the strip under the cards is the compiled one (collision and zone 2 untouched)
        stdemo::Strip strip;
        stdemo::LabCameraParams cam;
        messages.clear();
        std::string why;
        s.expect(stdemo::read_probe_feel_value(root, strip, cam, messages) && messages.empty() &&
                     stdemo::collision_equal(strip.collision, stdemo::default_strip().collision, why) &&
                     stdemo::strike_world_hash(strip.world) == stdemo::strike_world_hash(stdemo::default_strip().world),
                 "probe_lab.json with the backdrop still reads cleanly, its collision and strike world the compiled ones " + why);
    }
    // a missing asset is skipped with one line; a broken entry is left out and named
    {
        std::vector<stdemo::LabCard> two(2);
        two[0].asset = "bkd_gurup_front_0";
        two[0].z = 2.5f;
        two[1].asset = "bkd_gurup_far_0";
        two[1].z = 200.0f;
        const std::vector<bool> present = {true, false};
        std::vector<stdemo::LabStatic> statics;
        std::vector<std::string> skipped;
        stdemo::backdrop_frame_statics(two, &present, statics, skipped);
        s.expect(statics.size() == 1 && statics[0].asset == "bkd_gurup_front_0" && skipped.size() == 1 &&
                     skipped[0] == "backdrop card bkd_gurup_far_0 not imported: skipped",
                 "a card whose asset is missing is skipped with one line");
        st::json::Value root;
        st::json::ParseError pe;
        s.expect(st::json::parse("{\"backdrop\": [{\"asset\": \"bkd_a\", \"x\": 1, \"y\": 0, \"z\": 2.5, \"width\": 2, \"height\": 3},"
                                 " {\"asset\": \"bkd_b\", \"x\": 1, \"y\": 0, \"z\": 9, \"width\": 0, \"height\": 3}]}", root, pe),
                 "a small backdrop list parses");
        std::vector<stdemo::LabCard> cards2;
        float end_hour = 0.0f;
        std::vector<std::string> msgs;
        s.expect(stdemo::read_probe_feel_backdrop(root, cards2, end_hour, msgs) && cards2.size() == 1 && cards2[0].asset == "bkd_a" &&
                     msgs.size() == 1 && end_hour == stdemo::lab_goal_dusk_hour && cards2[0].nits == 0.5f,
                 "a broken card is left out with one message; no goal_end_hour: the old dusk hour");
        // pass S2a round 2: a card may lie flat (a top) or stand side-on (a flank); anything else is left out
        s.expect(st::json::parse("{\"backdrop\": [{\"asset\": \"bkd_t\", \"x\": 1, \"y\": 0, \"z\": -0.8, \"width\": 2, \"height\": 2, \"facing\": \"up\"},"
                                 " {\"asset\": \"bkd_w\", \"x\": 3, \"y\": 0, \"z\": -0.8, \"width\": 2, \"height\": 1, \"facing\": \"west\"},"
                                 " {\"asset\": \"bkd_f\", \"x\": 1, \"y\": 0, \"z\": -0.8, \"width\": 2, \"height\": 1},"
                                 " {\"asset\": \"bkd_x\", \"x\": 1, \"y\": 0, \"z\": -0.8, \"width\": 2, \"height\": 1, \"facing\": \"down\"}]}", root, pe),
                 "a backdrop list with lying cards parses");
        msgs.clear();
        s.expect(stdemo::read_probe_feel_backdrop(root, cards2, end_hour, msgs) && cards2.size() == 3 && msgs.size() == 1,
                 "up and west are read, an unknown facing is left out with one message");
        bool facings = cards2.size() == 3;
        for (const stdemo::LabCard& c : cards2) {
            facings = facings && c.facing == (c.asset == "bkd_t" ? "up" : (c.asset == "bkd_w" ? "west" : "front"));
        }
        s.expect(facings, "each card keeps its facing; absent means front");
        // the rework (ruling 4): a card's scale about its origin and an offset of that origin; the static carries both on
        // the card's own width / height axes; out of range it is left out with one message
        s.expect(st::json::parse("{\"backdrop\": [{\"asset\": \"bkd_s\", \"x\": 10, \"y\": -2, \"z\": 17.8, \"width\": 4, \"height\": 3, "
                                 "\"scale\": [1.5, 1.25], \"offset\": [-2, -1.5]},"
                                 " {\"asset\": \"bkd_u\", \"x\": 1, \"y\": 0, \"z\": -0.8, \"width\": 2, \"height\": 2, \"facing\": \"up\", \"scale\": [2, 3]},"
                                 " {\"asset\": \"bkd_v\", \"x\": 1, \"y\": 0, \"z\": -0.8, \"width\": 2, \"height\": 2, \"scale\": [9, 1]},"
                                 " {\"asset\": \"bkd_w\", \"x\": 1, \"y\": 0, \"z\": -0.8, \"width\": 2, \"height\": 2, \"offset\": [1]}]}", root, pe),
                 "a backdrop list with scaled and moved cards parses");
        msgs.clear();
        s.expect(stdemo::read_probe_feel_backdrop(root, cards2, end_hour, msgs) && cards2.size() == 2 && msgs.size() == 2,
                 "scale and offset are read; a scale out of 0.25 - 4 and an offset that is not two numbers leave their cards out");
        std::vector<stdemo::LabStatic> st2;
        std::vector<std::string> sk2;
        stdemo::backdrop_frame_statics(cards2, nullptr, st2, sk2);
        bool scaled = st2.size() == 2;
        for (const stdemo::LabStatic& t : st2) {
            if (t.asset == "bkd_s") {
                scaled = scaled && t.pos.x == 8.0f && t.pos.y == -3.5f && t.pos.z == 17.8f && t.scale.x == 1.5f && t.scale.y == 1.25f && t.scale.z == 1.0f;
            } else {
                scaled = scaled && t.asset == "bkd_u" && t.scale.x == 2.0f && t.scale.y == 1.0f && t.scale.z == 3.0f;
            }
        }
        s.expect(scaled, "a front card's static is moved by its offset and scaled along x / y; a top's along x / z");
    }
    // the end hour is presentation: two labs, the same steps, the same digest
    {
        FeelLab a = make_lab(stdemo::default_strip().start_b);
        FeelLab b = make_lab(stdemo::default_strip().start_b);
        b.set_goal_end_hour(stdemo::lab_backdrop_end_hour);
        LabInput run;
        run.move = 1.0f;
        for (std::int32_t i = 0; i < 600; ++i) {
            a.step(run);
            b.step(run);
        }
        s.expect(stdemo::lab_digest(a) == stdemo::lab_digest(b), "the goal's end hour changes no digest");
        s.expect(std::fabs(b.goal_sky_hour(stdemo::lab_backdrop_hour) - stdemo::lab_backdrop_hour) < 1e-6f, "before the end the sky keeps the start hour");
    }
}

// The rework (REWORK_2026_12.md 3.5, ruling 4): at the widest camera no edge of a chapter's backdrop cards shows. Each of the
// five chapter files is read as the shell reads it (the cards with their scale and offset; the camera and the strip's x
// clamp); each row of cards at one depth must tile into one span, and its frustum must stay inside it for the distances
// 19, 21 and 22 m (the 21 m arena with the breath's 4 % dolly), at 16:9 and at 21:9, the camera anywhere on its x clamp
// and the framed height anywhere from the void's floor (-2.0 m) to a double jump off a perfect crown spring (2.8 m).
// The card meshes live on the PC only: their size is taken to be the probe's width and height (the PC checks it).
void test_backdrop_cards_cover(Suite& s) {
    if (g_data_dir.empty()) {
        s.expect(false, "--data is needed");
        return;
    }
    const char* const files[5] = {"probe_feel.json", "probe_chapter2.json", "probe_chapter3.json", "probe_chapter4.json", "probe_chapter5.json"};
    const float frame_lo = -2.0f;
    const float frame_hi = 2.8f;
    float worst = 1.0e9f;
    std::string worst_where;
    for (const char* f : files) {
        std::string text;
        st::json::Value root;
        st::json::ParseError pe;
        if (!read_file(g_data_dir + "/" + f, text) || !st::json::parse(text, root, pe)) {
            s.expect(false, std::string(f) + " parses");
            continue;
        }
        std::vector<stdemo::LabCard> cards;
        std::vector<std::string> messages;
        float end_hour = 0.0f;
        stdemo::Strip strip;
        stdemo::LabCameraParams cam;
        std::vector<std::string> m2;
        s.expect(stdemo::read_probe_feel_backdrop(root, cards, end_hour, messages) && messages.empty() && !cards.empty() &&
                     stdemo::read_probe_feel_value(root, strip, cam, m2) && m2.empty(),
                 std::string(f) + ": its cards, camera and strip read cleanly" + (messages.empty() ? std::string() : ": " + messages[0]));
        std::vector<stdemo::LabStatic> statics;
        std::vector<std::string> skipped;
        stdemo::backdrop_frame_statics(cards, nullptr, statics, skipped);
        // rows: the cards at one depth (front-facing; the chapters have no other)
        std::vector<float> depths;
        for (const stdemo::LabCard& c : cards) {
            bool have = false;
            for (const float z : depths) have = have || z == c.z;
            if (!have) depths.push_back(c.z);
        }
        for (const float z : depths) {
            std::vector<std::array<float, 4>> spans;   // x0, x1, y0, y1 of each card of the row, drawn
            for (std::size_t i = 0; i < cards.size(); ++i) {
                const stdemo::LabCard& c = cards[i];
                if (c.z != z) continue;
                s.expect(c.facing == "front", std::string(f) + ": " + c.asset + " faces the camera");
                for (const stdemo::LabStatic& t : statics) {
                    if (t.asset != c.asset) continue;
                    spans.push_back({t.pos.x - 0.5f * c.width * t.scale.x, t.pos.x + 0.5f * c.width * t.scale.x, t.pos.y, t.pos.y + c.height * t.scale.y});
                }
            }
            std::sort(spans.begin(), spans.end(), [](const std::array<float, 4>& a, const std::array<float, 4>& b) { return a[0] < b[0]; });
            bool tiled = !spans.empty();
            float x0 = spans.empty() ? 0.0f : spans.front()[0];
            float x1 = x0;
            float y0 = 1.0e9f;
            float y1 = -1.0e9f;
            for (const std::array<float, 4>& sp : spans) {
                tiled = tiled && sp[0] <= x1 + 0.01f;
                x1 = st::max_of(x1, sp[1]);
                y0 = st::min_of(y0, sp[2]);
                y1 = st::max_of(y1, sp[3]);
            }
            for (const std::array<float, 4>& sp : spans) {
                tiled = tiled && std::fabs(sp[2] - y0) < 0.01f && std::fabs(sp[3] - y1) < 0.01f;
            }
            s.expect(tiled, std::string(f) + ": the row at depth " + f3(static_cast<double>(z)) + " tiles into one span (no gap, one height)");
            const float t = std::tan(0.5f * cam.fov_v * 3.14159265f / 180.0f);
            const float dists[3] = {19.0f, 21.0f, 22.0f};
            const float aspects[2] = {16.0f / 9.0f, 21.0f / 9.0f};
            for (const float d : dists) {
                for (const float aspect : aspects) {
                    const float hh = (d + z) * t;
                    const float hw = hh * aspect;
                    const float off = cam.height + (cam.target_height - cam.height) * (d + z) / d;
                    const float m[4] = {(strip.camera_x_lo - hw) - x0, x1 - (strip.camera_x_hi + hw), (frame_lo + off - hh) - y0,
                                        y1 - (frame_hi + off + hh)};
                    for (const float v : m) {
                        if (v < worst) {
                            worst = v;
                            worst_where = std::string(f) + " depth " + f3(static_cast<double>(z)) + " at " + f3(static_cast<double>(d)) + " m, " +
                                          (aspect > 2.0f ? "21:9" : "16:9");
                        }
                    }
                }
            }
        }
    }
    s.expect(worst > 0.0f, "no card edge in view at 19, 21 and 22 m, 16:9 and 21:9, on every chapter's clamp and framed height (the "
                           "least margin " + f3(static_cast<double>(worst)) + " m: " + worst_where + ")");
}

// Pass K2: probe_feel.json "look" (read, clamp, absent = unchanged), the key from the camera's side, the ink's rule.
bool rgb_is(const stdemo::LabLookRgb& c, float r, float g, float b) {
    return c.r == r && c.g == g && c.b == b;
}

stdemo::LabSkyFields dusk_like_sky() {
    stdemo::LabSkyFields k;
    k.fog_density = 0.03f;
    k.fog_color = {0.40f, 0.25f, 0.25f};
    k.sky_light_intensity = 1.2f;
    k.sky_light_tint = {0.95f, 0.80f, 0.85f};
    k.exposure_bias_ev = 0.2f;
    k.grade_temperature_k = 7000.0f;
    k.grade_tint = 0.0f;
    k.grade_saturation = 1.10f;
    k.grade_contrast = 1.02f;
    k.grade_gain = {1.0f, 1.0f, 1.0f};
    k.grade_shadow_tint = {0.012f, 0.0f, 0.025f};
    k.grade_highlight_tint = {0.02f, 0.01f, 0.0f};
    k.moon_lux = 0.03f;
    k.moon_color = {0.62f, 0.72f, 1.0f};
    k.moon_elevation_deg = 3.7f;
    k.moon_dir = st::Vec3{-0.92f, 0.06f, 0.39f};   // the hour's moon: low, BEHIND the scene (+z)
    return k;
}

bool sky_equal(const stdemo::LabSkyFields& a, const stdemo::LabSkyFields& b) {
    auto same = [](const stdemo::LabLookRgb& x, const stdemo::LabLookRgb& y) { return x.r == y.r && x.g == y.g && x.b == y.b; };
    return a.fog_density == b.fog_density && same(a.fog_color, b.fog_color) && a.sky_light_intensity == b.sky_light_intensity &&
           same(a.sky_light_tint, b.sky_light_tint) && a.exposure_bias_ev == b.exposure_bias_ev && a.grade_temperature_k == b.grade_temperature_k &&
           a.grade_tint == b.grade_tint && a.grade_saturation == b.grade_saturation && a.grade_contrast == b.grade_contrast &&
           same(a.grade_gain, b.grade_gain) && same(a.grade_shadow_tint, b.grade_shadow_tint) && same(a.grade_highlight_tint, b.grade_highlight_tint) &&
           a.moon_lux == b.moon_lux && same(a.moon_color, b.moon_color) && a.moon_elevation_deg == b.moon_elevation_deg &&
           a.moon_dir.x == b.moon_dir.x && a.moon_dir.y == b.moon_dir.y && a.moon_dir.z == b.moon_dir.z;
}

void test_street_look(Suite& s) {
    st::json::Value root;
    st::json::ParseError pe;
    std::vector<std::string> msgs;
    stdemo::LabLook look;

    // absent: nothing read, nothing changed
    s.expect(st::json::parse("{\"backdrop\": []}", root, pe), "a file without a look parses");
    s.expect(!stdemo::read_probe_feel_look(root, true, look, msgs) && msgs.empty() && !look.any(), "no look: an empty look, no message");
    {
        stdemo::LabSkyFields sky = dusk_like_sky();
        stdemo::apply_lab_look(look, sky);
        s.expect(sky_equal(sky, dusk_like_sky()), "an empty look leaves every field of the hour's sky alone");
    }

    // a partial look: only its fields change
    s.expect(st::json::parse("{\"look\": {\"about\": \"x\", \"fog_density_scale\": 0.5, \"grade_shadow_tint\": [0, 0, 0]}}", root, pe),
             "a partial look parses");
    msgs.clear();
    s.expect(stdemo::read_probe_feel_look(root, true, look, msgs) && msgs.empty() && look.has_fog_density_scale && look.has_grade_shadow_tint &&
                 !look.has_fog_color && !look.has_key_lux && !look.has_grade_temperature_k,
             "a partial look reads cleanly (\"about\" allowed), only its two fields present");
    {
        stdemo::LabSkyFields sky = dusk_like_sky();
        stdemo::apply_lab_look(look, sky);
        stdemo::LabSkyFields want = dusk_like_sky();
        want.fog_density = 0.03f * 0.5f;
        want.grade_shadow_tint = {0.0f, 0.0f, 0.0f};
        s.expect(sky_equal(sky, want), "the fog's density is scaled, the shadow tint replaced, everything else the hour's");
    }

    // out of range: clamped, all named in ONE line; a wrong type and an unknown field: one line each
    s.expect(st::json::parse("{\"look\": {\"key_lux\": 25, \"grade_contrast\": 0.1, \"fog_color\": [-1, 0.5, 9], \"grade_tint\": \"warm\","
                             " \"sky_light_tint\": [1, 1], \"kye_lux\": 2}}",
                             root, pe),
             "a look with bad values parses");
    msgs.clear();
    s.expect(stdemo::read_probe_feel_look(root, true, look, msgs), "a look with bad values is still read");
    std::int32_t clamp_lines = 0;
    std::string clamp_line;
    for (const std::string& m : msgs) {
        if (m.find("look: clamped") == 0) {
            ++clamp_lines;
            clamp_line = m;
        }
    }
    s.expect(clamp_lines == 1 && clamp_line.find("key_lux 25 -> 20") != std::string::npos && clamp_line.find("grade_contrast 0.1 -> 0.5") != std::string::npos &&
                 clamp_line.find("fog_color[0] -1 -> 0") != std::string::npos && clamp_line.find("fog_color[2] 9 -> 4") != std::string::npos,
             "every clamped value named in one line: " + clamp_line);
    s.expect(look.key_lux == 20.0f && look.grade_contrast == 0.5f && rgb_is(look.fog_color, 0.0f, 0.5f, 4.0f), "the clamped values are used");
    s.expect(!look.has_grade_tint && !look.has_sky_light_tint && msgs.size() == 4, "a wrong type is left out; an unknown field named (4 lines)");

    // read only with a backdrop; not an object
    s.expect(st::json::parse("{\"look\": {\"key_lux\": 1}}", root, pe), "a small look parses");
    msgs.clear();
    s.expect(!stdemo::read_probe_feel_look(root, false, look, msgs) && !look.any() && msgs.size() == 1, "no backdrop: the look is ignored, one line");
    s.expect(st::json::parse("{\"look\": [1]}", root, pe), "a look list parses");
    msgs.clear();
    s.expect(!stdemo::read_probe_feel_look(root, true, look, msgs) && !look.any() && msgs.size() == 1, "a look that is not an object: ignored, one line");

    // the key: elevation and azimuth rebuild the moon's direction; azimuth 0 = from the camera (-z)
    {
        stdemo::LabLook k;
        k.has_key_lux = true;
        k.key_lux = 1.5f;
        k.has_key_elevation_deg = true;
        k.key_elevation_deg = 30.0f;
        k.has_key_azimuth_deg = true;
        k.key_azimuth_deg = -20.0f;
        stdemo::LabSkyFields sky = dusk_like_sky();
        stdemo::apply_lab_look(k, sky);
        const st::Vec3 d = sky.moon_dir;
        const float len = std::sqrt(d.x * d.x + d.y * d.y + d.z * d.z);
        s.expect(std::fabs(len - 1.0f) < 1e-5f && std::fabs(d.y - 0.5f) < 1e-5f && d.z < -0.8f && d.x < 0.0f && sky.moon_elevation_deg == 30.0f &&
                     sky.moon_lux == 1.5f && rgb_is(sky.moon_color, 0.62f, 0.72f, 1.0f),
                 "the key: unit, 30 degrees up, on the camera's side (z < 0), a little from screen left; lux replaced, colour kept");
        stdemo::LabLook only_el;
        only_el.has_key_elevation_deg = true;
        only_el.key_elevation_deg = 45.0f;
        stdemo::LabSkyFields sky2 = dusk_like_sky();
        stdemo::apply_lab_look(only_el, sky2);
        const float az_before = std::atan2(-0.92f, -0.39f);
        const float az_after = std::atan2(sky2.moon_dir.x, -sky2.moon_dir.z);
        s.expect(std::fabs(az_before - az_after) < 1e-4f && std::fabs(sky2.moon_dir.y - std::sin(45.0f * 3.14159265f / 180.0f)) < 1e-5f &&
                     sky2.moon_lux == 0.03f,
                 "an elevation alone keeps the hour's azimuth and lux");
    }

    // the lab's own probe (probe_lab.json): a look, read cleanly, neutral, near-fogless, keyed from the camera's side
    if (!g_data_dir.empty()) {
        std::string text;
        s.expect(read_file(g_data_dir + "/probe_lab.json", text) && st::json::parse(text, root, pe), "probe_lab.json parses");
        msgs.clear();
        s.expect(stdemo::read_probe_feel_look(root, true, look, msgs) && msgs.empty(), "its look reads cleanly, nothing clamped");
        stdemo::LabSkyFields sky = dusk_like_sky();
        stdemo::apply_lab_look(look, sky);
        const float spread_fog = std::fabs(sky.fog_color.r - sky.fog_color.b);
        s.expect(look.has_fog_density_scale && look.fog_density_scale <= 0.2f && spread_fog < 0.05f, "fog near nothing and not purple");
        s.expect(sky.grade_temperature_k == 6500.0f && sky.grade_tint == 0.0f && sky.grade_saturation == 1.0f && rgb_is(sky.grade_shadow_tint, 0.0f, 0.0f, 0.0f) &&
                     rgb_is(sky.grade_gain, 1.0f, 1.0f, 1.0f),
                 "a neutral grade (6500 K, no tint, saturation 1, no shadow offset, gain 1)");
        s.expect(sky.moon_lux > 0.5f && sky.moon_dir.z < 0.0f && sky.moon_elevation_deg > 10.0f && sky.moon_color.b >= sky.moon_color.r,
                 "a cool-neutral key from the camera's side");
    }

    // the ink: cream whenever the sky is dark
    s.expect(stdemo::lab_words_cream(true, false, 10.5f), "a picture behind the strip: cream");
    s.expect(stdemo::lab_words_cream(false, true, 10.5f), "the goal's end: cream");
    s.expect(stdemo::lab_words_cream(false, false, 19.25f) && stdemo::lab_words_cream(false, false, 2.0f) &&
                 stdemo::lab_words_cream(false, false, 18.0f),
             "a dark hour (from 18:00 to 06:00): cream, with no backdrop");
    s.expect(!stdemo::lab_words_cream(false, false, 10.5f) && !stdemo::lab_words_cream(false, false, 6.0f) &&
                 !stdemo::lab_words_cream(false, false, 17.9f),
             "the day without a picture: the dark ink");
}

// ------------------------------------------------------------------------------------------------
// Stage 2 of the play line from generated pieces (docs/handoff/briefs/play_line_kit_engine.md): the kit.
std::string repo_dir() {
    return g_data_dir + "/../../../..";   // Data -> Sunturn -> Content -> Sunturn -> the repository
}

bool read_committed_kit(Suite& s, stdemo::LabKit& kit) {
    std::string text;
    st::json::Value root;
    st::json::ParseError pe;
    if (!read_file(g_data_dir + "/probe_lab.json", text) || !st::json::parse(text, root, pe)) {
        s.expect(false, "probe_lab.json parses");
        return false;
    }
    std::vector<std::string> messages;
    const bool ok = stdemo::read_probe_feel_kit(root, stdemo::default_strip().world, kit, messages);
    s.expect(ok && messages.empty(), "probe_lab.json's \"kit\" reads cleanly" + (messages.empty() ? std::string() : ": " + messages[0]));
    return ok;
}

// Every asset the lab names is in the kit's set with its sidecar (Sunturn/SourceAssets/meshes/kit/).
void test_kit_assets(Suite& s) {
    stdemo::LabKit kit;
    if (!read_committed_kit(s, kit)) return;
    s.expect(kit.pieces.size() >= 30, "the kit names its pieces (" + st::fmt_int(static_cast<std::int64_t>(kit.pieces.size())) + ")");
    std::int32_t missing = 0;
    std::int32_t bad_sidecar = 0;
    std::string first;
    for (const stdemo::LabKitPiece& p : kit.pieces) {
        const std::string base = repo_dir() + "/Sunturn/SourceAssets/meshes/kit/" + p.asset;
        std::string glb;
        std::string side;
        const bool have = read_file(base + ".glb", glb) && read_file(base + ".asset.json", side);
        if (!have) {
            ++missing;
            if (first.empty()) first = p.asset;
            continue;
        }
        st::json::Value sc;
        st::json::ParseError pe;
        const bool sc_ok = st::json::parse(side, sc, pe) && sc.find("assetId") != nullptr && sc.find("assetId")->is_string() &&
                           sc.find("assetId")->as_string() == p.asset && sc.find("set") != nullptr && sc.find("set")->is_string() &&
                           sc.find("set")->as_string() == "kit" && sc.find("profile") != nullptr && sc.find("profile")->is_string() &&
                           sc.find("profile")->as_string() == "kit" && glb.size() < 8u * 1024u * 1024u;
        if (!sc_ok) {
            ++bad_sidecar;
            if (first.empty()) first = p.asset;
        }
    }
    s.expect(missing == 0, "every named asset has its .glb and sidecar in the kit's set (missing " + st::fmt_int(missing) + (first.empty() ? "" : ", first " + first) + ")");
    s.expect(bad_sidecar == 0, "every sidecar names its asset, the set kit and the profile kit, every file under 8 MB (" + st::fmt_int(bad_sidecar) + " bad)");
    // every moving piece found its strike point; every static piece has its origin on the lane or the ground's planes
    std::int32_t moving = 0;
    std::int32_t moving_ok = 0;
    for (const stdemo::LabKitPiece& p : kit.pieces) {
        if (!stdemo::kit_role_moving(p.role)) continue;
        ++moving;
        moving_ok += p.point >= 0 ? 1 : 0;
    }
    s.expect(moving == 25 && moving_ok == moving, "25 moving pieces (6 posts, 6 lanterns, 6 bollards, 3 bells, 4 boards), each on its strike point (" +
                                                      st::fmt_int(moving_ok) + " of " + st::fmt_int(moving) + ")");
}

// No rule point moved: stage 1's table (pipeline/playkit/out/play_line_table.json) against the lab's own points.
void test_kit_rule_points(Suite& s) {
    std::string text;
    st::json::Value root;
    st::json::ParseError pe;
    s.expect(read_file(repo_dir() + "/pipeline/playkit/out/play_line_table.json", text) && st::json::parse(text, root, pe),
             "stage 1's table of the play line parses");
    const st::json::Value* things = root.find("things");
    if (things == nullptr || !things->is_array()) {
        s.expect(false, "the table lists its things");
        return;
    }
    const stdemo::Strip strip = stdemo::default_strip();
    const float lane = root.find("lane_y") != nullptr ? root.find("lane_y")->as_float(-0.46f) : -0.46f;
    std::int32_t matched = 0;
    float worst = 0.0f;
    std::string worst_id;
    for (std::size_t i = 0; i < things->size(); ++i) {
        const st::json::Value& t = things->at(i);
        const std::string id(t.find("id")->as_string());
        float fx = 0.0f;
        float fy = lane;
        const st::json::Value* foot = t.find("foot");
        if (foot != nullptr && foot->is_array() && foot->size() == 2) {
            fx = foot->at(0).as_float(0.0f);
            fy = foot->at(1).as_float(lane);
        } else if (const st::json::Value* ax = t.find("at_x")) {
            fx = ax->as_float(0.0f);
        }
        const st::json::Value* rule = t.find("rule");
        for (std::size_t k = 0; rule != nullptr && k < rule->size(); ++k) {
            const st::json::Member& m = rule->member(k);
            std::string name(m.key);
            if (name == "cap") name = "top";
            if (name == "board") name = "sign";
            const std::int32_t pi = point_index(strip.world, id + "." + name);
            if (pi < 0) {
                s.expect(false, "the lab has the table's point " + id + "." + name);
                continue;
            }
            const st::Vec2 at = strip.world.points[static_cast<std::size_t>(pi)].at;
            const float d = st::max_of(std::fabs(at.x - (fx + m.value.at(0).as_float(0.0f))), std::fabs(at.y - (fy + m.value.at(1).as_float(0.0f))));
            if (d > worst) {
                worst = d;
                worst_id = id + "." + name;
            }
            ++matched;
        }
    }
    s.expect(matched == static_cast<std::int32_t>(strip.world.points.size()), "the table names every strike point of the lab (" + st::fmt_int(matched) + " of " +
                                                                              st::fmt_int(static_cast<std::int64_t>(strip.world.points.size())) + ")");
    s.expect(worst < 0.0005f, "no rule point moved: the largest difference " + f3(static_cast<double>(worst)) + " m" + (worst_id.empty() ? "" : " (" + worst_id + ")"));
}

// The fallback: a missing mesh draws the pale shapes (never nothing); a present one draws the piece instead of them.
void test_kit_fallback(Suite& s) {
    stdemo::LabKit kit;
    if (!read_committed_kit(s, kit)) return;
    // nothing imported: every stand-in, no mesh, the cards stay
    std::vector<stdemo::LabStatic> none;
    std::vector<std::string> lines;
    bool ground = true;
    stdemo::kit_frame_statics(kit, nullptr, none, ground, lines);
    std::size_t stand_ins = kit.ground_stand_in.size();
    for (const stdemo::LabKitPiece& p : kit.pieces) stand_ins += p.stand_in.size();
    bool any_mesh = false;
    for (const stdemo::LabStatic& t : none) any_mesh = any_mesh || t.asset.rfind("pk_", 0) == 0;
    s.expect(none.size() == stand_ins && !any_mesh && !ground, "nothing imported: the " + st::fmt_int(static_cast<std::int64_t>(stand_ins)) +
                                                                   " pale shapes and the strip's blocks, no piece, the ground's cards stay");
    // ground fix: the blocks under the ground are named in the kit (its stand-in), none left among the strip's statics
    s.expect(kit.ground_stand_in.size() == 2 && kit.ground_bed.size() == 1,
             "the ground names the strip's block it covers and its lane skin (" + st::fmt_int(static_cast<std::int64_t>(kit.ground_stand_in.size())) +
                 ") and one bed (" + st::fmt_int(static_cast<std::int64_t>(kit.ground_bed.size())) + ")");
    // every still thing has a stand-in: 6 posts, 6 bollards, 3 gallows, 3 sign posts, 2 door lamps
    std::int32_t with = 0;
    std::int32_t things = 0;
    for (const stdemo::LabKitPiece& p : kit.pieces) {
        if (p.role == stdemo::LabKitRole::Post || p.role == stdemo::LabKitRole::Bollard || p.role == stdemo::LabKitRole::Gallows ||
            p.role == stdemo::LabKitRole::SignPost || p.role == stdemo::LabKitRole::DoorLamp) {
            ++things;
            with += p.stand_in.empty() ? 0 : 1;
        }
    }
    s.expect(things == 20 && with == things, "every post, bollard, gallows, sign post and door lamp has its pale stand-in (" + st::fmt_int(with) + " of " +
                                                 st::fmt_int(things) + ")");
    // the 8.9 m sign gallows is gone: no still shape is wider than 2 m above the lane
    std::vector<stdemo::LabPart> parts;
    stdemo::zone2_statics(stdemo::default_strip(), parts);
    bool long_arm = false;
    for (const stdemo::LabPart& q : parts) long_arm = long_arm || q.size.x > 2.0f;
    s.expect(!long_arm, "the 8.9 m sign gallows is no longer drawn");
    // everything imported: one mesh per static piece, no stand-in, the ground complete and its cards hidden
    std::vector<bool> all(kit.pieces.size(), true);
    std::vector<stdemo::LabStatic> full;
    lines.clear();
    stdemo::kit_frame_statics(kit, &all, full, ground, lines);
    std::size_t statics = 0;
    std::size_t marks = 0;
    for (const stdemo::LabKitPiece& p : kit.pieces) {
        statics += stdemo::kit_role_moving(p.role) ? 0u : 1u;
        marks += (p.role == stdemo::LabKitRole::Post || p.role == stdemo::LabKitRole::Bollard) ? p.marks.size() : 0u;
    }
    bool only_meshes = true;
    std::size_t mark_n = 0;
    std::size_t bed_n = 0;
    for (const stdemo::LabStatic& t : full) {
        const bool mark = t.asset == "shape_sphere" && t.tint == stdemo::lab_polish_tint && t.scale.x <= 0.06f && t.scale.y <= 0.06f;
        bool bed = false;
        for (const stdemo::LabStatic& b : kit.ground_bed) bed = bed || (t.asset == b.asset && t.pos.x == b.pos.x && t.pos.z == b.pos.z);
        mark_n += mark ? 1u : 0u;
        bed_n += bed ? 1u : 0u;
        only_meshes = only_meshes && (mark || bed || (t.asset.rfind("pk_", 0) == 0 && t.scale.x == 1.0f && t.tint.empty()));
    }
    s.expect(full.size() == statics + marks + kit.ground_bed.size() && only_meshes && ground && mark_n == marks && bed_n == kit.ground_bed.size(),
             "all imported: " + st::fmt_int(static_cast<std::int64_t>(statics)) + " static pieces at scale 1 with no tint, " +
                 st::fmt_int(static_cast<std::int64_t>(marks)) + " strike marks of the posts and bollards, the ground complete and its bed, no strip block");
    std::vector<stdemo::LabCard> cards;
    for (const std::string& c : kit.covers) {
        stdemo::LabCard card;
        card.asset = c;
        cards.push_back(card);
    }
    stdemo::LabCard other;
    other.asset = "bkd_serit_17";
    cards.push_back(other);
    s.expect(!kit.covers.empty() && stdemo::cards_not_covered(cards, kit, true).size() == 1 &&
                 stdemo::cards_not_covered(cards, kit, false).size() == cards.size(),
             "the ground's cards hidden only when the ground is complete (" + st::fmt_int(static_cast<std::int64_t>(kit.covers.size())) + " covered)");
    // one ground piece missing: the ground incomplete, the cards stay
    std::vector<bool> one_off = all;
    for (std::size_t i = 0; i < kit.pieces.size(); ++i) {
        if (kit.pieces[i].role == stdemo::LabKitRole::Wall) {
            one_off[i] = false;
            break;
        }
    }
    lines.clear();
    stdemo::kit_frame_statics(kit, &one_off, full, ground, lines);
    bool ground_mesh = false;
    for (const stdemo::LabStatic& t : full) ground_mesh = ground_mesh || t.asset.rfind("pk_wall_", 0) == 0 || t.asset.rfind("pk_top_", 0) == 0;
    s.expect(!ground && !ground_mesh, "a wall tile missing: the ground is not complete, none of its tiles drawn (the cards alone, no double image)");
    std::size_t blocks_back = 0;
    bool bed_drawn = false;
    for (const stdemo::LabStatic& t : full) {
        for (const stdemo::LabStatic& b : kit.ground_stand_in) blocks_back += (t.asset == b.asset && t.pos.y == b.pos.y && t.scale.y == b.scale.y) ? 1u : 0u;
        for (const stdemo::LabStatic& b : kit.ground_bed) bed_drawn = bed_drawn || (t.pos.z == b.pos.z && t.scale.z == b.scale.z);
    }
    s.expect(blocks_back == kit.ground_stand_in.size() && !bed_drawn, "a wall tile missing: the strip's blocks come back with the cards, no bed");
    // the missing list names each asset once, by its whole name (pk_top_step3 is not hidden by pk_top_step3_mx)
    std::vector<bool> two_off = all;
    std::vector<std::string> want;
    for (std::size_t i = 0; i < kit.pieces.size() && want.size() < 2; ++i) {
        const std::string& a = kit.pieces[i].asset;
        const bool first = want.empty() && a.size() > 3 && a.compare(a.size() - 3, 3, "_mx") == 0;
        const bool second = want.size() == 1 && a + "_mx" == want[0];
        if (first || second) want.push_back(a);
    }
    for (std::size_t i = 0; i < kit.pieces.size(); ++i) {
        for (const std::string& a : want) {
            if (kit.pieces[i].asset == a) two_off[i] = false;
        }
    }
    lines.clear();
    stdemo::kit_frame_statics(kit, &two_off, full, ground, lines);
    const std::string named = lines.size() > 1 ? lines[1] : std::string();
    s.expect(want.size() == 2 && named == "kit: not imported, drawn as the pale shapes: " + want[0] + ", " + want[1],
             "the missing pieces named once each, by the whole name (" + named + ")");
    // the moving parts: with every mesh the lab draws 25 pieces and no lantern glass; without, the shapes of before (the
    // whole strip at once: the integration's camera culling off)
    FeelLab lab = make_lab(stdemo::default_strip().start_b);
    lab.set_view_cull(false);
    stdemo::LabWorldView before;
    lab.world_view(before);
    lab.set_kit(kit, all);
    stdemo::LabWorldView v;
    lab.world_view(v);
    std::int32_t meshes = 0;
    std::int32_t glass = 0;
    std::int32_t polish = 0;
    bool unit = true;
    bool rest = true;
    for (std::int32_t i = 0; i < v.part_count; ++i) {
        const stdemo::LabPart& q = v.parts[static_cast<std::size_t>(i)];
        if (q.kit >= 0) {
            ++meshes;
            const stdemo::LabKitPiece& p = kit.pieces[static_cast<std::size_t>(q.kit)];
            unit = unit && q.size.x == 1.0f && q.size.y == 1.0f && q.size.z == 1.0f;
            // at rest (nothing struck, nothing swinging at the start) each piece stands at its manifest origin
            rest = rest && std::fabs(q.base.x - p.pos.x) < 0.002f && std::fabs(q.base.y - p.pos.y) < 0.002f &&
                   std::fabs(q.base.z - p.pos.z) < 0.002f;
        }
        glass += q.tint == stdemo::LabTint::Glass ? 1 : 0;
        polish += q.tint == stdemo::LabTint::Polish ? 1 : 0;
    }
    s.expect(meshes == 25 && lab.kit_parts_drawn() == 25, "every mesh present: 25 pieces drawn as meshes (" + st::fmt_int(meshes) + ")");
    s.expect(glass == 0 && polish == 13, "no lantern glass box; every port, bell and sign carries its strike mark (" + st::fmt_int(polish) + ")");
    s.expect(unit && rest, "a piece is drawn at unit scale, at rest at the origin its manifest names (its pivot)");
    s.expect(v.part_count <= stdemo::lab_max_world_parts && v.part_count <= before.part_count + 12,
             "within lab_max_world_parts (" + st::fmt_int(v.part_count) + " parts, " + st::fmt_int(before.part_count) + " before)");
    // the meshes missing again: the shapes of before, part for part
    lab.set_kit(kit, std::vector<bool>(kit.pieces.size(), false));
    lab.world_view(v);
    bool same = v.part_count == before.part_count;
    for (std::int32_t i = 0; same && i < v.part_count; ++i) {
        const stdemo::LabPart& a = v.parts[static_cast<std::size_t>(i)];
        const stdemo::LabPart& b = before.parts[static_cast<std::size_t>(i)];
        same = a.kit < 0 && a.tint == b.tint && a.base.x == b.base.x && a.base.y == b.base.y && a.size.x == b.size.x;
    }
    s.expect(same, "every mesh missing: world_view draws the shapes of before, part for part");
}

// Ground fix (after PC round Kit): a kit GLB's triangles in scene space (x, y, -glTF z), 9 floats each. A small reader
// for cozykit's own files (one mesh; float POSITION; u8 / u16 / u32 indices; tightly packed views).
bool read_kit_triangles(const std::string& path, std::vector<float>& tris) {
    tris.clear();
    std::string bytes;
    if (!read_file(path, bytes) || bytes.size() < 20 || bytes.compare(0, 4, "glTF") != 0) return false;
    auto u32 = [&bytes](std::size_t at) {
        std::uint32_t v = 0;
        for (int k = 3; k >= 0; --k) v = (v << 8) | static_cast<unsigned char>(bytes[at + static_cast<std::size_t>(k)]);
        return v;
    };
    const std::size_t json_len = u32(12);
    if (20 + json_len + 8 > bytes.size()) return false;
    st::json::Value g;
    st::json::ParseError pe;
    if (!st::json::parse(bytes.substr(20, json_len), g, pe)) return false;
    const std::size_t bin = 20 + json_len + 8;
    const st::json::Value* meshes = g.find("meshes");
    const st::json::Value* accessors = g.find("accessors");
    const st::json::Value* views = g.find("bufferViews");
    if (meshes == nullptr || accessors == nullptr || views == nullptr || meshes->size() == 0) return false;
    auto view_of = [&](std::size_t acc, std::size_t& at, std::size_t& count, std::int32_t& comp) {
        const st::json::Value& a = accessors->at(acc);
        const st::json::Value& v = views->at(static_cast<std::size_t>(a.find("bufferView")->as_double(0.0)));
        at = bin + static_cast<std::size_t>((v.find("byteOffset") != nullptr ? v.find("byteOffset")->as_double(0.0) : 0.0) +
                                            (a.find("byteOffset") != nullptr ? a.find("byteOffset")->as_double(0.0) : 0.0));
        count = static_cast<std::size_t>(a.find("count")->as_double(0.0));
        comp = static_cast<std::int32_t>(a.find("componentType")->as_double(0.0));
    };
    const st::json::Value* prims = meshes->at(0).find("primitives");
    for (std::size_t p = 0; prims != nullptr && p < prims->size(); ++p) {
        const st::json::Value& pr = prims->at(p);
        std::size_t pat = 0, pn = 0, iat = 0, in = 0;
        std::int32_t pc = 0, ic = 0;
        view_of(static_cast<std::size_t>(pr.find("attributes")->find("POSITION")->as_double(0.0)), pat, pn, pc);
        view_of(static_cast<std::size_t>(pr.find("indices")->as_double(0.0)), iat, in, ic);
        if (pc != 5126 || pat + pn * 12 > bytes.size()) return false;
        const std::size_t isz = ic == 5125 ? 4u : (ic == 5123 ? 2u : 1u);
        if (iat + in * isz > bytes.size()) return false;
        for (std::size_t t = 0; t + 2 < in; t += 3) {
            for (std::size_t c = 0; c < 3; ++c) {
                std::size_t at = iat + (t + c) * isz;
                std::uint32_t idx = isz == 4 ? u32(at) : (isz == 2 ? (static_cast<std::uint32_t>(static_cast<unsigned char>(bytes[at])) |
                                                                     (static_cast<std::uint32_t>(static_cast<unsigned char>(bytes[at + 1])) << 8))
                                                               : static_cast<unsigned char>(bytes[at]));
                if (idx >= pn) return false;
                for (std::size_t k = 0; k < 3; ++k) {
                    const std::uint32_t bits = u32(pat + idx * 12 + k * 4);
                    float f = 0.0f;
                    std::memcpy(&f, &bits, sizeof f);
                    tris.push_back(k == 2 ? -f : f);
                }
            }
        }
    }
    return !tris.empty();
}

// Points on a triangle about every 1 cm (its corners, its edges and its inside), handed to `fn(x, y, z)`.
template <typename Fn>
void sample_triangle(const float* t, float ox, float oy, float oz, Fn fn) {
    float edge = 0.0f;
    for (int a = 0; a < 3; ++a) {
        const int b = (a + 1) % 3;
        const float dx = t[a * 3] - t[b * 3];
        const float dy = t[a * 3 + 1] - t[b * 3 + 1];
        const float dz = t[a * 3 + 2] - t[b * 3 + 2];
        edge = st::max_of(edge, std::sqrt(dx * dx + dy * dy + dz * dz));
    }
    const int n = st::min_of(64, st::max_of(1, static_cast<int>(std::ceil(edge / 0.01f))));
    for (int i = 0; i <= n; ++i) {
        for (int j = 0; j <= n - i; ++j) {
            const float u = static_cast<float>(i) / static_cast<float>(n);
            const float v = static_cast<float>(j) / static_cast<float>(n);
            const float w = 1.0f - u - v;
            fn(ox + u * t[0] + v * t[3] + w * t[6], oy + u * t[1] + v * t[4] + w * t[7], oz + u * t[2] + v * t[5] + w * t[8]);
        }
    }
}

// What the engine shows of the kit's ground (PC round Kit: the strip's block, drawn in front of the wall tiles, hid 82 %
// of their rubble; the top tiles stood 1.8 cm above the rule's lane on average). With every piece imported:
//  - no wall tile's seen surface (its nearest point to the camera in each 2 cm cell) lies behind a drawn static's face;
//  - the top tiles' walking surface (the highest point in each 2 cm cell) is the rule's lane top within 1 cm on average,
//    over the whole lane and on her own band (|z| < 0.3), and no more than 1 % of it stands 3 cm above it;
//  - the wall is whole: at most 3 % of its face open to the bed behind it, and its top reaches behind the slabs' nose in
//    at least 94 % of the columns (no ledge, no gap).
void test_kit_ground_seen(Suite& s) {
    stdemo::LabKit kit;
    if (!read_committed_kit(s, kit)) return;
    std::string text;
    st::json::Value root;
    st::json::ParseError pe;
    if (!read_file(g_data_dir + "/probe_lab.json", text) || !st::json::parse(text, root, pe)) return;
    // what is drawn when the ground is complete: the strip's statics and the kit's own (its bed, the marks); boxes
    std::vector<stdemo::LabStatic> drawn;
    if (const st::json::Value* list = root.find("statics")) {
        for (std::size_t i = 0; i < list->size(); ++i) {
            const st::json::Value& e = list->at(i);
            const std::string asset(e.find("asset")->as_string());
            if (asset != "shape_cube" && asset != "shape_cylinder") continue;
            stdemo::LabStatic t;
            t.asset = asset;
            t.pos = st::Vec3{e.find("pos")->at(0).as_float(0.0f), e.find("pos")->at(1).as_float(0.0f), e.find("pos")->at(2).as_float(0.0f)};
            t.scale = st::Vec3{e.find("scale")->at(0).as_float(1.0f), e.find("scale")->at(1).as_float(1.0f), e.find("scale")->at(2).as_float(1.0f)};
            drawn.push_back(t);
        }
    }
    std::vector<bool> all(kit.pieces.size(), true);
    std::vector<stdemo::LabStatic> kit_statics;
    std::vector<std::string> lines;
    bool complete = false;
    stdemo::kit_frame_statics(kit, &all, kit_statics, complete, lines);
    for (const stdemo::LabStatic& t : kit_statics) {
        if (t.asset.rfind("shape_", 0) == 0) drawn.push_back(t);
    }
    // the ground's limits and the rule's lane top: the strip's block it covers
    float gx0 = 0.0f;
    float gx1 = 0.0f;
    float lane = 0.0f;
    bool have_block = false;
    for (const stdemo::LabStatic& b : kit.ground_stand_in) {
        if (b.scale.y > 0.05f) {
            gx0 = b.pos.x - 0.5f * b.scale.x;
            gx1 = b.pos.x + 0.5f * b.scale.x;
            lane = b.pos.y + b.scale.y;
            have_block = true;
        }
    }
    s.expect(complete && have_block, "the ground complete with every piece, and it names the strip's block it covers");
    if (!have_block) return;
    for (const stdemo::StripBlock& b : stdemo::default_strip().blocks) {
        if (b.solid && b.x0 <= gx0 + 0.01f && b.x1 >= gx1 - 0.01f) lane = b.y1;   // the rule's own top
    }
    const float cell = 0.02f;
    const std::int32_t nx = static_cast<std::int32_t>((gx1 - gx0) / cell) + 1;
    auto col = [&](float x) { return static_cast<std::int32_t>(std::floor((x - gx0) / cell)); };
    // the wall: nearest z per (x, y) cell, y from -4 to 0
    const std::int32_t ny = 200;
    std::vector<float> seen(static_cast<std::size_t>(nx * ny), 1.0e9f);
    // the top: highest y per (x, z) cell, z from -1 to 1.4
    const std::int32_t nz = 120;
    std::vector<float> walk(static_cast<std::size_t>(nx * nz), -1.0e9f);
    // the front row's nose: lowest y per x column seen from the camera
    std::vector<float> nose(static_cast<std::size_t>(nx), 1.0e9f);
    float front_row = 1.0e9f;
    for (const stdemo::LabKitPiece& p : kit.pieces) {
        if (p.role == stdemo::LabKitRole::Top) front_row = st::min_of(front_row, p.pos.z);
    }
    std::vector<std::string> names;
    std::vector<std::vector<float>> meshes;
    std::int32_t unread = 0;
    for (const stdemo::LabKitPiece& p : kit.pieces) {
        if (p.role != stdemo::LabKitRole::Wall && p.role != stdemo::LabKitRole::Top) continue;
        std::size_t m = names.size();
        for (std::size_t k = 0; k < names.size(); ++k) {
            if (names[k] == p.asset) m = k;
        }
        if (m == names.size()) {
            names.push_back(p.asset);
            meshes.emplace_back();
            if (!read_kit_triangles(repo_dir() + "/Sunturn/SourceAssets/meshes/kit/" + p.asset + ".glb", meshes.back())) ++unread;
        }
        const std::vector<float>& tri = meshes[m];
        const bool wall = p.role == stdemo::LabKitRole::Wall;
        const bool front = !wall && p.pos.z < front_row + 0.01f;
        for (std::size_t t = 0; t + 8 < tri.size(); t += 9) {
            sample_triangle(&tri[t], p.pos.x, p.pos.y, p.pos.z, [&](float x, float y, float z) {
                if (x < gx0 || x >= gx1) return;
                const std::int32_t ix = col(x);
                if (ix < 0 || ix >= nx) return;
                if (wall) {
                    const std::int32_t iy = static_cast<std::int32_t>(std::floor((y + 4.0f) / cell));
                    if (iy >= 0 && iy < ny) {
                        float& c = seen[static_cast<std::size_t>(iy * nx + ix)];
                        c = st::min_of(c, z);
                    }
                } else {
                    const std::int32_t iz = static_cast<std::int32_t>(std::floor((z + 1.0f) / cell));
                    if (iz >= 0 && iz < nz) {
                        float& c = walk[static_cast<std::size_t>(iz * nx + ix)];
                        c = st::max_of(c, y);
                    }
                    if (front) nose[static_cast<std::size_t>(ix)] = st::min_of(nose[static_cast<std::size_t>(ix)], y);
                }
            });
        }
    }
    s.expect(unread == 0, "every ground GLB reads (" + st::fmt_int(unread) + " unread)");
    // 1. the wall's seen surface against every drawn static's front face
    std::int32_t cells = 0;
    std::int32_t hidden = 0;
    std::vector<float> wall_top(static_cast<std::size_t>(nx), -1.0e9f);
    for (std::int32_t iy = 0; iy < ny; ++iy) {
        for (std::int32_t ix = 0; ix < nx; ++ix) {
            const float z = seen[static_cast<std::size_t>(iy * nx + ix)];
            if (z > 1.0e8f) continue;
            ++cells;
            const float x = gx0 + (static_cast<float>(ix) + 0.5f) * cell;
            const float y = -4.0f + (static_cast<float>(iy) + 0.5f) * cell;
            wall_top[static_cast<std::size_t>(ix)] = st::max_of(wall_top[static_cast<std::size_t>(ix)], y + 0.5f * cell);
            for (const stdemo::LabStatic& b : drawn) {
                const bool over = x >= b.pos.x - 0.5f * b.scale.x && x <= b.pos.x + 0.5f * b.scale.x && y >= b.pos.y && y <= b.pos.y + b.scale.y;
                if (over && b.pos.z - 0.5f * b.scale.z < z - 0.001f) {
                    ++hidden;
                    break;
                }
            }
        }
    }
    const double hidden_share = cells > 0 ? static_cast<double>(hidden) / static_cast<double>(cells) : 1.0;
    s.expect(cells > 1000 && hidden_share <= 0.005,
             "no wall tile's seen surface behind a drawn static's face: " + f3(100.0 * hidden_share) + " % of " + st::fmt_int(cells) +
                 " cells hidden (PC round Kit: 82 %, the strip's block at z -0.80)");
    // 2. the walking surface against the rule's lane top
    double sum = 0.0;
    double band = 0.0;
    std::int32_t n = 0;
    std::int32_t nb = 0;
    std::int32_t high = 0;
    float top = -1.0e9f;
    for (std::int32_t iz = 0; iz < nz; ++iz) {
        const float z = -1.0f + (static_cast<float>(iz) + 0.5f) * cell;
        if (z < -0.8f || z > 1.2f) continue;   // the rule's lane: the block's depth
        for (std::int32_t ix = 0; ix < nx; ++ix) {
            const float y = walk[static_cast<std::size_t>(iz * nx + ix)];
            if (y < -1.0e8f) continue;
            const float d = y - lane;
            sum += static_cast<double>(d);
            ++n;
            high += d > 0.03f ? 1 : 0;
            top = st::max_of(top, d);
            if (std::fabs(z) < 0.3f) {
                band += static_cast<double>(d);
                ++nb;
            }
        }
    }
    const double mean = n > 0 ? sum / n : 1.0;
    const double mean_band = nb > 0 ? band / nb : 1.0;
    s.expect(n > 1000 && std::fabs(mean) <= 0.01 && std::fabs(mean_band) <= 0.01,
             "the top tiles' walking surface on the rule's lane top: " + f3(100.0 * mean) + " cm on average, " + f3(100.0 * mean_band) +
                 " cm on her band (allowance 1 cm; PC round Kit: +1.8 cm)");
    s.expect(n > 0 && high <= n / 100, "a stone's own relief: " + f3(100.0 * high / st::max_of(n, 1)) + " % of the lane more than 3 cm above it (at most 1 %), the highest " +
                                           f3(100.0 * static_cast<double>(top)) + " cm");
    // 3. the wall whole and meeting the slabs
    std::int32_t open = 0;
    std::int32_t face = 0;
    std::int32_t cols = 0;
    std::int32_t gaps = 0;
    for (std::int32_t ix = 0; ix < nx; ++ix) {
        if (nose[static_cast<std::size_t>(ix)] < 1.0e8f && wall_top[static_cast<std::size_t>(ix)] > -1.0e8f) {
            ++cols;
            gaps += nose[static_cast<std::size_t>(ix)] > wall_top[static_cast<std::size_t>(ix)] ? 1 : 0;
        }
        for (std::int32_t iy = static_cast<std::int32_t>((4.0f - 2.9f) / cell); iy < static_cast<std::int32_t>((4.0f - 0.7f) / cell); ++iy) {
            ++face;
            open += seen[static_cast<std::size_t>(iy * nx + ix)] > 1.0e8f ? 1 : 0;
        }
    }
    s.expect(face > 0 && open * 100 <= face * 3, "the wall whole: " + f3(100.0 * open / st::max_of(face, 1)) + " % of its face open to the bed (at most 3 %)");
    s.expect(cols > 0 && gaps * 100 <= cols * 6, "the wall's top behind the slabs' nose in " + f3(100.0 - 100.0 * gaps / st::max_of(cols, 1)) +
                                                    " % of the columns (at least 94 %)");
}

// Ground fix, item 5: every strike point of a kit piece carries a strike mark, small (at most 6 cm), worn brass, on the
// piece's own surface near the rule's point (within 8 cm of it, its feature), drawn with the piece and not without it.
void test_kit_strike_marks(Suite& s) {
    stdemo::LabKit kit;
    if (!read_committed_kit(s, kit)) return;
    const stdemo::Strip strip = stdemo::default_strip();
    std::vector<std::int32_t> marked(strip.world.points.size(), 0);
    float worst = 0.0f;
    for (const stdemo::LabKitPiece& p : kit.pieces) {
        for (const stdemo::LabKitMark& m : p.marks) {
            if (m.point < 0 || static_cast<std::size_t>(m.point) >= marked.size()) continue;
            ++marked[static_cast<std::size_t>(m.point)];
            const st::Vec2 at = strip.world.points[static_cast<std::size_t>(m.point)].at;
            worst = st::max_of(worst, std::hypot(p.pos.x + m.at.x - at.x, p.pos.y + m.at.y - at.y));
        }
    }
    std::int32_t once = 0;
    for (const std::int32_t c : marked) once += c == 1 ? 1 : 0;
    s.expect(once == static_cast<std::int32_t>(marked.size()), "every strike point carries one strike mark (" + st::fmt_int(once) + " of " +
                                                                   st::fmt_int(static_cast<std::int64_t>(marked.size())) + ")");
    s.expect(worst <= 0.08f, "each mark within 8 cm of its rule point (the farthest " + f3(static_cast<double>(worst)) + " m)");
    s.expect(stdemo::lab_kit_mark_m <= 0.06f && std::string(stdemo::lab_polish_tint) != "#F6E7BE",
             "a mark is at most 6 cm across and worn brass, not the pale patch of before");
    // with the meshes: the posts' and bollards' marks are statics, no pale patch among them; without: the patches come back
    std::vector<bool> all(kit.pieces.size(), true);
    std::vector<stdemo::LabStatic> full;
    std::vector<std::string> lines;
    bool ground = false;
    stdemo::kit_frame_statics(kit, &all, full, ground, lines);
    std::int32_t discs = 0;
    std::int32_t pale = 0;
    for (const stdemo::LabStatic& t : full) {
        discs += (t.asset == "shape_sphere" && t.scale.x <= 0.06f && t.scale.z <= 0.01f) ? 1 : 0;
        pale += (t.asset == "shape_cube" && t.scale.x >= 0.11f && t.scale.x <= 0.13f && (t.scale.y <= 0.011f || t.scale.z <= 0.011f)) ? 1 : 0;
    }
    std::vector<stdemo::LabStatic> none;
    stdemo::kit_frame_statics(kit, nullptr, none, ground, lines);
    std::int32_t patches = 0;
    for (const stdemo::LabStatic& t : none) {
        patches += (t.asset == "shape_cube" && t.scale.x >= 0.11f && t.scale.x <= 0.13f && (t.scale.y <= 0.011f || t.scale.z <= 0.011f)) ? 1 : 0;
    }
    s.expect(discs == 20 && pale == 0, "every mesh: the 20 marks of the posts and bollards as small discs, no pale patch (" + st::fmt_int(discs) + ", " +
                                           st::fmt_int(pale) + ")");
    s.expect(patches == 20, "no mesh: the 20 polished patches come back with the pale shapes (" + st::fmt_int(patches) + ")");
    // a hung piece's mark swings with it: struck, the lantern's mark keeps its place on the lantern (the whole strip at
    // once: the integration's camera culling off)
    FeelLab lab = make_lab(strip.start_b);
    lab.set_view_cull(false);
    lab.set_kit(kit, all);
    stdemo::LabWorldView v;
    lab.world_view(v);
    std::int32_t hung = 0;
    for (std::int32_t i = 0; i < v.part_count; ++i) {
        const stdemo::LabPart& q = v.parts[static_cast<std::size_t>(i)];
        hung += (q.tint == stdemo::LabTint::Polish && q.shape == stdemo::LabShape::Sphere && q.size.x <= 0.06f) ? 1 : 0;
    }
    s.expect(hung == 13, "the 13 hung pieces (6 lanterns, 3 bells, 4 boards) carry their marks (" + st::fmt_int(hung) + ")");
}

// A glow with an angle: one long thin quad (a spark's streak); the square default stays.
void test_glow_angle(Suite& s) {
    stdemo::LabGlow g;
    s.expect(g.angle_deg == 0.0f && g.height == 0.0f, "a glow is square by default");
    // run the showpiece record far enough that sparks fly, and look for streaks
    std::string text;
    if (!read_file(g_data_dir + "/feel_playthrough_breath_replay.txt", text)) {
        s.expect(false, "the showpiece record exists");
        return;
    }
    stdemo::FeelRecord rec;
    stdemo::ReplayError err;
    if (!stdemo::parse_feel_record(text, rec, err)) {
        s.expect(false, "the showpiece record reads");
        return;
    }
    FeelLab lab;
    lab.init(stdemo::default_strip(), st::feel_defaults(), "");
    // stage 2: every piece's mesh present, so the struck posts ring and the struck bollards jolt as pieces
    stdemo::LabKit kit;
    const bool have_kit = read_committed_kit(s, kit);
    if (have_kit) lab.set_kit(kit, std::vector<bool>(kit.pieces.size(), true));
    stdemo::FeelReplay rp;
    std::string why;
    if (!rp.begin(rec, lab, 0.0f, why)) {
        s.expect(false, "the showpiece record replays: " + why);
        return;
    }
    std::int32_t streaks = 0;
    bool thin = true;
    std::int32_t post_rings = 0;
    std::int32_t bollard_jolts = 0;
    std::int32_t last_iron = -1;          // the last sampled step with a post or bollard turned
    stdemo::LabWorldView last;
    for (std::int32_t step = 0; !rp.finished() && step < 40000; ++step) {
        rp.step(lab, nullptr);
        if (step % 4 != 0) continue;
        stdemo::LabWorldView v;
        lab.world_view(v);
        for (std::int32_t i = 0; i < v.glow_count; ++i) {
            const stdemo::LabGlow& q = v.glows[static_cast<std::size_t>(i)];
            if (q.angle_deg == 0.0f) continue;
            ++streaks;
            thin = thin && q.height > 0.0f && q.height < q.size;
        }
        for (std::int32_t i = 0; have_kit && i < v.part_count; ++i) {
            const stdemo::LabPart& q = v.parts[static_cast<std::size_t>(i)];
            if (q.kit < 0 || q.roll_deg == 0.0f) continue;
            const stdemo::LabKitRole r = kit.pieces[static_cast<std::size_t>(q.kit)].role;
            post_rings += r == stdemo::LabKitRole::Post ? 1 : 0;
            bollard_jolts += r == stdemo::LabKitRole::Bollard ? 1 : 0;
            if (r == stdemo::LabKitRole::Post || r == stdemo::LabKitRole::Bollard) last_iron = step;
        }
        last = v;
    }
    s.expect(streaks > 20 && thin, "sparks in flight draw as streaks along their velocity, longer than thick (" + st::fmt_int(streaks) + ")");
    // a struck post rings and a struck bollard jolts (brief item 3), and each comes to rest after its answer
    bool settled = true;
    for (std::int32_t i = 0; have_kit && i < last.part_count; ++i) {
        const stdemo::LabPart& q = last.parts[static_cast<std::size_t>(i)];
        if (q.kit < 0) continue;
        const stdemo::LabKitRole r = kit.pieces[static_cast<std::size_t>(q.kit)].role;
        if (r == stdemo::LabKitRole::Post || r == stdemo::LabKitRole::Bollard) settled = settled && q.roll_deg == 0.0f;
    }
    s.expect(have_kit && post_rings > 0 && bollard_jolts > 0 && settled,
             "struck posts ring and struck bollards jolt (" + st::fmt_int(post_rings) + " / " + st::fmt_int(bollard_jolts) +
                 " sampled frames), all at rest again at the end (last turned at step " + st::fmt_int(last_iron) + ")");
}

int main(int argc, char** argv) {
    std::string filter;
    for (int i = 1; i < argc; ++i) {
        const std::string_view a(argv[i]);
        if (a == "--data" && i + 1 < argc) {
            g_data_dir = argv[++i];
        } else {
            filter = std::string(a);
        }
    }
    const Test tests[] = {
        {"zone2_layout", test_zone2_layout},
        {"zone2_statics", test_zone2_statics},
        {"strike_loop_and_hitstop", test_strike_loop_and_hitstop},
        {"two_levels_per_frame", test_two_levels_per_frame},
        {"camera_kick_and_substitutes", test_camera_kick_and_substitutes},
        {"freeze_holds_camera_and_coat", test_freeze_holds_camera_and_coat},
        {"refusal_flashes_twice", test_refusal_flashes_twice},
        {"marks_and_first_glint", test_marks_and_first_glint},
        {"pigeon_and_pole_flame", test_pigeon_and_pole_flame},
        {"measures", test_measures},
        {"playthrough_b_records", test_playthrough_b_records},
        {"layer_leaves_the_body_alone", test_layer_leaves_the_body_alone},
        {"record_b_corrupt", test_record_b_corrupt},
        {"record_keeps_the_stick", test_record_keeps_the_stick},
        {"spring_landings_light_and_under_the_spring", test_spring_landings_light_and_under_the_spring},
        {"goal_light_them_all", test_goal_light_them_all},
        {"backdrop_cards", test_backdrop_cards},
        {"backdrop_cards_cover", test_backdrop_cards_cover},
        {"street_look", test_street_look},
        {"kit_assets", test_kit_assets},
        {"kit_rule_points", test_kit_rule_points},
        {"kit_fallback", test_kit_fallback},
        {"kit_ground_seen", test_kit_ground_seen},
        {"kit_strike_marks", test_kit_strike_marks},
        {"glow_angle", test_glow_angle},
    };
    Suite s;
    std::int32_t run = 0;
    for (const Test& t : tests) {
        if (!filter.empty() && std::string_view(t.name).find(filter) == std::string_view::npos) {
            continue;
        }
        s.test = t.name;
        const std::int32_t before = s.fails;
        t.fn(s);
        out(std::string(s.fails == before ? "  ok   " : "  FAIL ") + t.name + "\n");
        ++run;
    }
    out(std::string("feel lab phase B ") + (s.fails == 0 ? "PASS" : "FAIL") + ": " + st::fmt_int(run) + " tests, " + st::fmt_int(s.checks) +
        " checks, " + st::fmt_int(s.fails) + " failures\n");
    return s.fails == 0 ? 0 : 1;
}
