// feel_tool_feel.cpp - feel_tool feel-targets: every target of the rework's section 4 (docs/design/REWORK_2026_12.md,
// rulings 6 - 8) measured through the feel lab itself (stdemo::FeelLab::step with LabInput: the record's own path into
// st::step_body), on small strips of its own (a flat floor, a ledge), from feel.json's base values. One line per
// target: what was measured, the target, ok / OFF. Exit 0 only when every target is met.
//
//   feel_tool feel-targets [--data <dir>]
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

#include "Core/st_body.h"
#include "Core/st_feel.h"
#include "Core/st_str.h"
#include "st_feel_lab.h"

int cmd_feel_targets(int argc, char** argv, const std::string& data);

namespace feel_targets {

std::string read_feel(const std::string& data) {
    std::string text;
    std::FILE* f = std::fopen((data + "/feel.json").c_str(), "rb");
    if (f == nullptr) return text;
    char buf[65536];
    std::size_t n = 0;
    while ((n = std::fread(buf, 1, sizeof buf, f)) > 0) text.append(buf, n);
    std::fclose(f);
    return text;
}

st::CollisionSegment seg(float ax, float ay, float bx, float by) {
    st::CollisionSegment s;
    s.a = st::Vec2{ax, ay};
    s.b = st::Vec2{bx, by};
    s.safe = true;
    return s;
}

// A strip of the lab with its own collision: the floor at 0 (and, with h > 0, a ledge of height h ending at x 0).
stdemo::Strip strip(float h) {
    stdemo::Strip s = stdemo::default_strip();
    s.blocks.clear();
    s.collision = st::Collision();
    if (h > 0.0f) {
        s.collision.segments.push_back(seg(-200.0f, h, 0.0f, h));
        s.collision.segments.push_back(seg(0.0f, 0.0f, 0.0f, h));
        s.collision.segments.push_back(seg(0.0f, 0.0f, 600.0f, 0.0f));
        s.start = st::Vec2{-3.0f, h};
    } else {
        s.collision.segments.push_back(seg(-200.0f, 0.0f, 600.0f, 0.0f));
        s.start = st::Vec2{0.0f, 0.0f};
    }
    s.world = st::StrikeWorld();
    s.camera_x_lo = -200.0f;
    s.camera_x_hi = 600.0f;
    return s;
}

struct Lab {
    stdemo::FeelLab lab;
    Lab(const st::Feel& feel, float h, bool strike, bool combat = false) {
        lab.set_strike_layer(strike);
        stdemo::Strip s = strip(h);
        s.combat = combat;
        lab.init(s, feel, "");
    }
    void step(const stdemo::LabInput& in) { lab.step(in); }
    const st::BodyMotion& b() const { return lab.body(); }
    const st::BodyEvent* find(st::BodyEventKind k) const {
        for (std::int32_t i = 0; i < lab.event_count(); ++i) {
            if (lab.event_at(i).e.kind == k) return &lab.event_at(i).e;
        }
        return nullptr;
    }
    bool took_off(st::TakeoffKind k) const {
        const st::BodyEvent* e = find(st::BodyEventKind::TookOff);
        return e != nullptr && e->detail == static_cast<std::uint8_t>(k);
    }
};

stdemo::LabInput move(float m) {
    stdemo::LabInput in;
    in.move = m;
    return in;
}

struct Report {
    std::string text;
    std::int32_t off = 0;
    // one target: what, the measure, the target, ok / OFF (columns padded, always two spaces apart)
    void line(const std::string& what, const std::string& got, const std::string& target, bool ok) {
        pad("  " + what, 48);
        pad(got, 34);
        pad("target " + target, 32);
        text += ok ? "ok\n" : "OFF\n";
        if (!ok) ++off;
    }
    void pad(const std::string& s, std::size_t width) {
        text += s;
        for (std::size_t i = s.size(); i < width; ++i) text += ' ';
        if (s.size() + 2 > width) text += "  ";
    }
    void head(const std::string& h) { text += h + "\n"; }
};

std::string f2(float v) { return st::fmt_num(static_cast<double>(v), 3); }
std::string i2(std::int64_t v) { return st::fmt_int(v); }

// A jump from a run (or standing) held for `hold` steps (the press step is step 1); out: apex, its step, the hang
// steps (steps begun with |vy| below hang_speed), the landing step and speed, the largest fall speed.
struct Jump {
    float apex = 0.0f;
    std::int32_t apex_step = 0;
    std::int32_t hang = 0;
    std::int32_t landed = -1;
    float land_speed = 0.0f;
    float max_fall = 0.0f;
    float length = 0.0f;
};
Jump jump(const st::Feel& feel, bool running, std::int32_t hold) {
    Lab l(feel, 0.0f, false);
    if (running) {
        for (std::int32_t i = 0; i < 60; ++i) l.step(move(1.0f));
    }
    const float x0 = l.b().pos.x;
    Jump j;
    for (std::int32_t k = 1; k < 600; ++k) {
        stdemo::LabInput in = move(running ? 1.0f : 0.0f);
        in.jump_pressed = k == 1;
        in.jump_held = k <= hold;
        const float vy = l.b().vel.y;
        if (k > 1 && std::fabs(vy) < feel.body.hang_speed) ++j.hang;
        l.step(in);
        j.max_fall = st::max_of(j.max_fall, -l.b().vel.y);
        if (l.b().pos.y > j.apex) {
            j.apex = l.b().pos.y;
            j.apex_step = k;
        }
        const st::BodyEvent* e = l.find(st::BodyEventKind::Landed);
        if (e != nullptr && k > 1) {
            j.landed = k;
            j.land_speed = e->speed;
            j.length = l.b().pos.x - x0;
            break;
        }
    }
    return j;
}

// A walk off a ledge of height h (stick 0.3): the landing's speed and class.
void walk_off(const st::Feel& feel, float h, float& speed, st::LandingClass& cls) {
    Lab l(feel, h, false);
    speed = 0.0f;
    cls = st::LandingClass::Roll;
    for (std::int32_t k = 0; k < 2000; ++k) {
        l.step(move(0.3f));
        const st::BodyEvent* e = l.find(st::BodyEventKind::Landed);
        if (e != nullptr) {
            speed = e->speed;
            cls = static_cast<st::LandingClass>(e->detail);
            return;
        }
    }
}

}  // namespace feel_targets

int cmd_feel_targets(int argc, char** argv, const std::string& data) {
    (void)argc;
    (void)argv;
    using feel_targets::Lab;
    using feel_targets::f2;
    using feel_targets::i2;
    using feel_targets::move;
    const std::string text = feel_targets::read_feel(data);
    st::Feel feel = st::feel_defaults();
    st::FeelReport rep;
    if (!st::parse_feel(text, "", feel, rep)) {
        std::fprintf(stderr, "feel_tool feel-targets: feel.json does not load (%s)\n", rep.errors.empty() ? "?" : rep.errors[0].c_str());
        return 2;
    }
    const st::FeelBody& p = feel.body;
    const st::BodyTuning t = st::derive_body_tuning(p);
    feel_targets::Report r;
    r.head("The rework's section 4, measured through the feel lab (FeelLab::step, LabInput), feel.json base values");

    // ---- the ground ----
    {
        Lab l(feel, 0.0f, false);
        std::int32_t n = 0;
        while (l.b().vel.x < p.run_speed && n < 100) {
            l.step(move(1.0f));
            ++n;
        }
        r.line("ground acceleration 0 -> run speed", i2(n) + " steps", "4-5 steps", n >= 4 && n <= 5);
        for (std::int32_t i = 0; i < 60; ++i) l.step(move(1.0f));
        r.line("run speed", f2(l.b().vel.x) + " m/s", "6.0 m/s", std::fabs(l.b().vel.x - 6.0f) < 1e-4f);
        // the stop on release
        const float x0 = l.b().pos.x;
        std::int32_t s = 0;
        while (l.b().vel.x > 0.0f && s < 100) {
            l.step(move(0.0f));
            ++s;
        }
        r.line("stop on release", i2(s) + " steps, " + f2(l.b().pos.x - x0) + " m", "<= 4 steps, <= 0.05 m",
               s <= 4 && l.b().pos.x - x0 <= 0.05f);
        // the full reverse from run speed, with its skid pose
        for (std::int32_t i = 0; i < 60; ++i) l.step(move(1.0f));
        std::int32_t rv = 0;
        bool skid = false;
        while (l.b().vel.x > -p.run_speed && rv < 100) {
            l.step(move(-1.0f));
            skid = skid || l.find(st::BodyEventKind::TurnSkid) != nullptr;
            ++rv;
        }
        r.line("full reverse (+6 -> -6 m/s)", i2(rv) + " steps", "<= 6 steps", rv <= 6);
        r.line("skid pose turning at full speed", skid ? ("yes, " + i2(p.turn_skid_steps) + " steps") : std::string("no"),
               "allowed", true);
        // a turn begun below full speed: no skid pose
        Lab q(feel, 0.0f, false);
        for (std::int32_t i = 0; i < 4; ++i) q.step(move(1.0f));
        const float v0 = q.b().vel.x;
        bool skid2 = false;
        for (std::int32_t i = 0; i < 12; ++i) {
            q.step(move(-1.0f));
            skid2 = skid2 || q.find(st::BodyEventKind::TurnSkid) != nullptr || q.b().turn_skid_left > 0;
        }
        r.line("skid pose turning at " + f2(v0) + " m/s", skid2 ? "yes" : "none", "none below full speed", !skid2);
    }

    // ---- the jump ----
    const feel_targets::Jump full = feel_targets::jump(feel, true, 1000);
    const feel_targets::Jump stand = feel_targets::jump(feel, false, 1000);
    const feel_targets::Jump tap = feel_targets::jump(feel, true, 1);
    const feel_targets::Jump tap0 = feel_targets::jump(feel, false, 0);
    r.line("full hold, running", f2(full.apex) + " m on step " + i2(full.apex_step), "~2.4 m", std::fabs(full.apex - 2.4f) < 0.05f);
    r.line("full hold, standing", f2(stand.apex) + " m on step " + i2(stand.apex_step), "~2.4 m", std::fabs(stand.apex - 2.4f) < 0.05f);
    r.line("tap (released at once), running", f2(tap.apex) + " m", "~0.9 m", std::fabs(tap.apex - 0.9f) < 0.05f);
    r.line("tap (never held), standing", f2(tap0.apex) + " m", "~0.9 m", std::fabs(tap0.apex - 0.9f) < 0.05f);
    r.line("apex hang (|vy| < " + f2(p.hang_speed) + " at x" + f2(p.hang_gravity_mult) + ")", i2(full.hang) + " steps",
           "<= 5 steps", full.hang <= 5 && p.hang_speed <= 1.0f && p.hang_gravity_mult <= 0.6f + 1e-6f);
    {
        // the release cut: released on step k, the cut acts on step k
        bool immediate = true;
        for (std::int32_t release : {2, 4, 8, 16}) {
            Lab l(feel, 0.0f, false);
            for (std::int32_t k = 1; k <= release; ++k) {
                stdemo::LabInput in;
                in.jump_pressed = k == 1;
                in.jump_held = k < release;
                l.step(in);
            }
            immediate = immediate && l.b().cut_active;
        }
        r.line("release cut", immediate ? "on the release step" : "late", "immediate", immediate);
    }
    r.line("fall gravity / rise gravity", f2(p.fall_gravity) + " / " + f2(t.g_up) + " = " + f2(p.fall_gravity / t.g_up),
           ">= 1.8", p.fall_gravity >= 1.8f * t.g_up);
    r.line("terminal speed (full jump's fall)", f2(full.max_fall) + " m/s", "18 m/s", std::fabs(full.max_fall - 18.0f) < 1e-3f);
    r.line("full running jump: air time, length", i2(full.landed) + " steps, " + f2(full.length) + " m", "(measure)", true);
    {
        // the double jump pressed at the apex: its rise from the press point; a new jump after the landing has it again
        Lab l(feel, 0.0f, false);
        float press_y = 0.0f;
        float top = 0.0f;
        bool second = false;
        bool landed = false;
        for (std::int32_t k = 1; k < 400; ++k) {
            stdemo::LabInput in;
            in.jump_held = true;
            in.jump_pressed = k == 1 || k == full.apex_step || (landed && !second);
            if (k == full.apex_step) press_y = l.b().pos.y;
            l.step(in);
            if (k > full.apex_step && !landed) top = st::max_of(top, l.b().pos.y);
            if (l.find(st::BodyEventKind::Landed) != nullptr) landed = true;
            if (landed && l.took_off(st::TakeoffKind::Jump)) second = true;
            if (second) break;
        }
        r.line("double jump (pressed at the apex)", "+" + f2(top - press_y) + " m", "~1.6 m", std::fabs(top - press_y - 1.6f) < 0.05f);
        r.line("double jump back after a landing", l.b().air_jumps_left == p.max_air_jumps ? "yes" : "no", "reset by ground",
               l.b().air_jumps_left == p.max_air_jumps);
    }

    // ---- forgiveness ----
    {
        std::int32_t last_coyote = 0;
        for (std::int32_t press = 1; press <= 20; ++press) {
            Lab l(feel, 3.0f, false);
            while (l.b().phase == st::BodyPhase::Grounded) l.step(move(1.0f));
            bool coyote = false;
            for (std::int32_t k = 1; k <= press; ++k) {
                stdemo::LabInput in = move(1.0f);
                in.jump_pressed = k == press;
                in.jump_held = k == press;
                l.step(in);
                coyote = coyote || l.took_off(st::TakeoffKind::CoyoteJump);
            }
            if (coyote) last_coyote = press;
        }
        r.line("coyote time (last air step a ground jump)", i2(last_coyote) + " steps", "13 steps", last_coyote == 13);
    }
    {
        // the buffer: the air jump spent, the longest press-before-the-first-ground-step still honoured there
        std::int32_t landed_at = -1;
        {
            Lab l(feel, 0.0f, false);
            for (std::int32_t k = 1; k < 400 && landed_at < 0; ++k) {
                stdemo::LabInput in;
                in.jump_pressed = k == 1 || k == 20;
                in.jump_held = k < 40;
                l.step(in);
                if (l.find(st::BodyEventKind::Landed) != nullptr) landed_at = k;
            }
        }
        std::int32_t longest = -1;
        for (std::int32_t age = 1; age <= 20; ++age) {
            Lab l(feel, 0.0f, false);
            bool again = false;
            for (std::int32_t k = 1; k <= landed_at + 1; ++k) {
                stdemo::LabInput in;
                in.jump_pressed = k == 1 || k == 20 || k == landed_at + 1 - age;
                in.jump_held = k < 40;
                l.step(in);
                if (k == landed_at + 1 && l.took_off(st::TakeoffKind::Jump)) again = true;
            }
            if (again) longest = age;
        }
        r.line("jump buffer (a press before the ground)", i2(longest) + " steps", "14 steps", longest == 14);
    }
    {
        // ruling 8: falling, the air jump unspent: the highest press (the feet's height above the floor at the press
        // step's start) that is still a ground jump, the lowest that is the double jump. Walks off ledges of 6.00 - 6.14 m
        // (the void cut off: a drop deeper than void_drop_depth would end the fall): past coyote time she falls at the
        // terminal speed (0.15 m a step), so the presses on successive steps sample every 0.15 m and the 15 ledge
        // heights fill that in to 0.01 m.
        st::Feel nv = feel;
        nv.body.void_drop_depth = 0.0f;
        float highest_ground = -1.0f;
        float lowest_double = 99.0f;
        for (std::int32_t hi = 0; hi < 15; ++hi) {
            for (std::int32_t at = 1; at <= 40; ++at) {
                Lab l(nv, 6.0f + 0.01f * static_cast<float>(hi), false);
                while (l.b().phase == st::BodyPhase::Grounded) l.step(move(1.0f));
                for (std::int32_t k = 0; k < 2 * p.coyote_steps; ++k) l.step(move(0.0f));
                float press_h = -1.0f;
                bool ground = false;
                bool dbl = false;
                std::int32_t landed_k = -1;
                for (std::int32_t k = 1; k < 200; ++k) {
                    stdemo::LabInput in = move(0.0f);
                    if (k == at && l.b().phase == st::BodyPhase::Airborne) {
                        in.jump_pressed = true;
                        press_h = l.b().pos.y;
                    }
                    in.jump_held = press_h >= 0.0f;
                    l.step(in);
                    dbl = dbl || l.took_off(st::TakeoffKind::DoubleJump);
                    ground = ground || l.took_off(st::TakeoffKind::Jump);   // only the buffered ground jump can be one here
                    if (landed_k < 0 && l.find(st::BodyEventKind::Landed) != nullptr) landed_k = k;
                    if (ground || dbl || (landed_k > 0 && k > landed_k + 2)) break;
                }
                if (press_h < 0.0f) continue;
                if (ground) highest_ground = st::max_of(highest_ground, press_h);
                if (dbl) lowest_double = st::min_of(lowest_double, press_h);
            }
        }
        r.line("near-ground press (ruling 8)", "ground jump up to " + f2(highest_ground) + " m, double from " + f2(lowest_double) + " m",
               "the line at 0.35 m", highest_ground > 0.0f && highest_ground <= p.jump_near_ground + 1e-4f &&
               lowest_double > p.jump_near_ground - 1e-4f && lowest_double - highest_ground < 0.02f);
    }

    // ---- landings ----
    {
        float s1 = 0.0f;
        float s2 = 0.0f;
        st::LandingClass c1 = st::LandingClass::Light;
        st::LandingClass c2 = st::LandingClass::Light;
        feel_targets::walk_off(feel, 2.4f, s1, c1);
        feel_targets::walk_off(feel, 2.6f, s2, c2);
        r.line("landing from her own jump height (2.4 m)", std::string(st::landing_class_name(c1)) + " at " + f2(s1), "light",
               c1 == st::LandingClass::Light);
        r.line("landing from 2.6 m below the take-off", std::string(st::landing_class_name(c2)) + " at " + f2(s2), "hard",
               c2 == st::LandingClass::Hard);
        float m1 = 0.0f;
        float m2 = 0.0f;
        st::LandingClass x = st::LandingClass::Light;
        feel_targets::walk_off(feel, 0.355f, m1, x);
        feel_targets::walk_off(feel, 0.80f, m2, x);
        r.line("rumble: a 0.355 m / 0.80 m fall lands at", f2(m1) + " / " + f2(m2) + " m/s",
               f2(feel.feedback.landing_min_speed) + " / " + f2(feel.feedback.landing_k_from),
               std::fabs(m1 - feel.feedback.landing_min_speed) < 0.1f && std::fabs(m2 - feel.feedback.landing_k_from) < 0.1f);
        r.line("hitch: hitch_vy " + f2(feel.strike.hitch_vy) + " rises", f2(st::simulate_arc_rise(t, feel.strike.hitch_vy, -1, nullptr)) + " m",
               "0.115 m", std::fabs(st::simulate_arc_rise(t, feel.strike.hitch_vy, -1, nullptr) - 0.115f) < 0.005f);
    }

    // ---- cancels (the rework: from their first step, by a jump or a dash) ----
    {
        bool hard_jump = false;
        bool hard_dash = false;
        bool roll_jump = false;
        bool roll_dash = false;
        for (std::int32_t mode = 0; mode < 4; ++mode) {
            Lab l(feel, 2.6f, false);
            const float stick = mode < 2 ? 0.3f : 1.0f;
            while (l.find(st::BodyEventKind::Landed) == nullptr) l.step(move(stick));
            stdemo::LabInput in = move(stick);
            if (mode % 2 == 0) {
                in.jump_pressed = true;
                in.jump_held = true;
            } else {
                in.dash_pressed = true;
            }
            l.step(in);
            const bool ok = mode % 2 == 0 ? l.b().phase == st::BodyPhase::Airborne : l.b().phase == st::BodyPhase::Dash;
            if (mode == 0) hard_jump = ok;
            if (mode == 1) hard_dash = ok;
            if (mode == 2) roll_jump = ok;
            if (mode == 3) roll_dash = ok;
        }
        r.line("hard landing recovery: jump / dash on step 1", std::string(hard_jump ? "yes" : "no") + " / " + (hard_dash ? "yes" : "no"),
               "both", hard_jump && hard_dash);
        r.line("roll: jump / dash on its step 1", std::string(roll_jump ? "yes" : "no") + " / " + (roll_dash ? "yes" : "no"), "both",
               roll_jump && roll_dash);
        // a sweep's recovery (the strike layer on): a jump, a double jump and a dash on its first step
        bool sw[3] = {false, false, false};
        for (std::int32_t mode = 0; mode < 3; ++mode) {
            Lab l(feel, 0.0f, true);
            if (mode == 1) {
                stdemo::LabInput j;
                j.jump_pressed = true;
                j.jump_held = true;
                l.step(j);
            }
            stdemo::LabInput s;
            s.strike_pressed = true;
            s.jump_held = mode == 1;
            l.step(s);
            const std::int32_t act_end = feel.strike.sweep_startup_steps + feel.strike.sweep_active_steps;
            for (std::int32_t k = 2; k <= act_end; ++k) {
                stdemo::LabInput none;
                none.jump_held = mode == 1;
                l.step(none);
            }
            stdemo::LabInput c;
            if (mode == 2) {
                c.dash_pressed = true;
            } else {
                c.jump_pressed = true;
                c.jump_held = true;
            }
            l.step(c);
            sw[mode] = l.lab.strike().phase == st::StrikePhase::Idle;
        }
        r.line("sweep recovery: jump / double jump / dash", std::string(sw[0] ? "yes" : "no") + " / " + (sw[1] ? "yes" : "no") + " / " +
               (sw[2] ? "yes" : "no"), "all on step 1", sw[0] && sw[1] && sw[2]);
    }

    // ---- the dash (ruling 6) ----
    {
        Lab l(feel, 0.0f, false);
        stdemo::LabInput d;
        d.dash_pressed = true;
        const float x0 = l.b().pos.x;
        l.step(d);
        std::int32_t n = 1;
        while (l.b().phase == st::BodyPhase::Dash && n < 100) {
            l.step(move(0.0f));
            ++n;
        }
        r.line("dash: steps, distance, end speed", i2(n) + ", " + f2(l.b().pos.x - x0) + " m, " + f2(l.b().vel.x) + " m/s",
               "15, 2.25 m, 6.0 m/s", n == 15 && std::fabs(l.b().pos.x - x0 - 2.25f) < 0.01f && std::fabs(l.b().vel.x - 6.0f) < 1e-4f);
        // pressed every step: the steps between two dashes' starts
        Lab c(feel, 0.0f, false);
        std::int32_t first = -1;
        std::int32_t second = -1;
        for (std::int32_t k = 1; k < 200 && second < 0; ++k) {
            c.step(d);
            if (c.find(st::BodyEventKind::Dashed) != nullptr) {
                if (first < 0) {
                    first = k;
                } else {
                    second = k;
                }
            }
        }
        r.line("dash cooldown (start to start)", i2(second - first) + " steps", "50 steps", second - first == 50);
        // in the air (a walk off a 20 m ledge with the void cut off, falling at the terminal speed): no gravity during
        // it; one per stretch (the cooldown long over, still in the air: no second); back on the landing
        st::Feel nv = feel;
        nv.body.void_drop_depth = 0.0f;
        Lab a(nv, 20.0f, false);
        while (a.b().phase == st::BodyPhase::Grounded) a.step(move(1.0f));
        for (std::int32_t k = 0; k < 20; ++k) a.step(move(0.0f));
        const float y0 = a.b().pos.y;
        const float vy0 = a.b().vel.y;
        a.step(d);
        float drift = std::fabs(a.b().pos.y - y0);
        std::int32_t air_n = 1;
        while (a.b().phase == st::BodyPhase::Dash && air_n < 100) {
            a.step(move(0.0f));
            drift = st::max_of(drift, std::fabs(a.b().pos.y - y0));
            ++air_n;
        }
        r.line("air dash (falling at " + f2(-vy0) + " m/s)", i2(air_n) + " steps, height change " + f2(drift) + " m",
               "15 steps, 0 (no gravity)", air_n == p.dash_steps && drift < 1e-6f);
        for (std::int32_t k = 0; k < p.dash_cooldown_steps; ++k) a.step(move(0.0f));
        const bool airborne = a.b().phase == st::BodyPhase::Airborne;
        a.step(d);
        const bool second_air = a.find(st::BodyEventKind::Dashed) != nullptr;
        r.line("a second air dash, cooldown over", std::string(airborne ? "airborne, " : "landed (bad set-up), ") + (second_air ? "dashed" : "none"),
               "none (1 per stretch)", airborne && !second_air && p.max_air_dashes == 1);
        for (std::int32_t k = 0; k < 400 && !st::body_grounded(a.b()); ++k) a.step(move(0.0f));
        a.step(move(0.0f));
        a.step(d);
        const bool after_landing = a.find(st::BodyEventKind::Dashed) != nullptr;
        r.line("a dash after the landing", after_landing ? "dashed" : "none", "dashed", after_landing);
    }

    // ---- ruling 7: the arc lock in a combat chapter ----
    {
        float apex[3] = {0.0f, 0.0f, 0.0f};
        for (std::int32_t mode = 0; mode < 3; ++mode) {
            Lab l(feel, 0.0f, false, mode != 2);
            for (std::int32_t i = 0; i < 60; ++i) l.step(move(1.0f));
            for (std::int32_t k = 1; k < 300; ++k) {
                stdemo::LabInput in = move(1.0f);
                in.jump_pressed = k == 1;
                in.jump_held = k < 12;
                in.strike_pressed = k == 10;
                in.down = mode == 1 && k == 10;
                l.step(in);
                apex[mode] = st::max_of(apex[mode], l.b().pos.y);
                if (l.find(st::BodyEventKind::Landed) != nullptr) break;
            }
        }
        r.line("ruling 7: air slash in combat, released", f2(apex[0]) + " m", "variable (< 2.4)", apex[0] < 2.3f);
        r.line("ruling 7: down strike in combat", f2(apex[1]) + " m", "locked (2.4)", std::fabs(apex[1] - 2.4f) < 0.02f);
        r.line("A1.4 outside combat: any strike", f2(apex[2]) + " m", "locked (2.4)", std::fabs(apex[2] - 2.4f) < 0.02f);
    }
    r.text += r.off == 0 ? "every target met\n" : (st::fmt_int(r.off) + " target(s) OFF\n");
    std::fwrite(r.text.data(), 1, r.text.size(), stdout);
    return r.off == 0 ? 0 : 1;
}
