// test_feel_lab.cpp - native tests of the feel lab strip, phase A (Shell/Demo/st_feel_lab.h,
// docs/handoff/briefs/feel_lab.md): the strip's measures (0.6 m wall, 3 x 0.18 m steps, 1.2 m ledge,
// 2.4 m gap, 1.6 / 2.2 m drops, void and foothold) and its seamless collision; probe_feel.json equal to
// the compiled strip; the update loop (fixed 1/120 s steps from any frame rate, press edges latched to
// the first step, a tap inside one frame); take-off visible within one step and no pose touching the
// body; the rumble page as a mode; the camera (21 m / 15 m, never following the arc); presets and F5;
// E back to the start; the measures (falls into the gap); records (round trip with retunes and marks,
// byte-for-byte re-recording, a flipped input caught at the next mark, corrupt records refused with
// their line, CRLF and BOM, the committed play-through record); no allocation per step.
//
//   feel_tests [--data <Content/Sunturn/Data>] [filter]
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <string_view>
#include <vector>

#include "Core/st_body.h"
#include "Core/st_feel.h"
#include "Core/st_str.h"
#include "feel_script.h"
#include "st_feel_lab.h"

// ---- allocation counter (the "no allocation per step" test) ----
namespace {
std::int64_t g_allocations = 0;
}

void* operator new(std::size_t n) {
    ++g_allocations;
    void* p = std::malloc(n == 0 ? 1 : n);
    if (p == nullptr) {
        std::abort();
    }
    return p;
}
void* operator new[](std::size_t n) {
    ++g_allocations;
    void* p = std::malloc(n == 0 ? 1 : n);
    if (p == nullptr) {
        std::abort();
    }
    return p;
}
void operator delete(void* p) noexcept { std::free(p); }
void operator delete[](void* p) noexcept { std::free(p); }
void operator delete(void* p, std::size_t) noexcept { std::free(p); }
void operator delete[](void* p, std::size_t) noexcept { std::free(p); }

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

// A lab as Hisset.bat starts it: feel.json with the starting blind choices 1 + 4 (the compiled
// defaults when no --data is given).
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

LabInput mv(float m) {
    LabInput in;
    in.move = m;
    return in;
}

bool has_event(const FeelLab& lab, st::BodyEventKind k) {
    for (std::int32_t i = 0; i < lab.event_count(); ++i) {
        if (lab.event_at(i).e.kind == k) {
            return true;
        }
    }
    return false;
}

// The height of the highest floor under x (segments of the strip's collision).
float floor_at(const st::Collision& c, float x, float below) {
    float best = -100.0f;
    for (const st::CollisionSegment& s : c.segments) {
        if (s.a.y != s.b.y) {
            continue;
        }
        const float x0 = st::min_of(s.a.x, s.b.x);
        const float x1 = st::max_of(s.a.x, s.b.x);
        if (x >= x0 && x <= x1 && s.a.y <= below && s.a.y > best) {
            best = s.a.y;
        }
    }
    return best;
}

// ------------------------------------------------------------------------------------------------
void test_strip_measures(Suite& s) {
    const stdemo::Strip strip = stdemo::default_strip();
    const st::Collision& c = strip.collision;
    std::vector<std::string> bad;
    s.expect(st::check_collision(c, bad) == 0, "the strip's collision has no unusable entry");
    auto near = [](float a, float b) { return std::fabs(a - b) < 1.0e-4f; };
    s.expect(near(floor_at(c, 27.4f, 10.0f), 0.0f), "floor A at y 0 (the start)");
    s.expect(near(floor_at(c, 30.8f, 10.0f), 0.6f), "the 0.6 m wall");
    s.expect(near(floor_at(c, 32.3f, 10.0f), 0.18f) && near(floor_at(c, 32.6f, 10.0f), 0.36f) &&
                 near(floor_at(c, 32.8f, 10.0f), 0.54f),
             "garden steps 3 x 0.18 m");
    s.expect(near(floor_at(c, 34.5f, 10.0f) - floor_at(c, 33.5f, 10.0f), 1.2f), "the 1.2 m ledge (terrace 0.54 -> P 1.74)");
    // pass J-2 (ACTION 2.6): the running jump is 2.40 m long; the first gap is at most 80 % of it (1.92 m), the
    // reach 80-95 % (2.28 m; 2.3 m is the brief's number, 0.8 % over that edge: it stays a reach, see the windows)
    s.expect(near(strip.gap_x1 - strip.gap_x0, 1.9f), "the first gap is 1.9 m lip to lip");
    s.expect(near(strip.reach_x1 - strip.reach_x0, 2.3f), "the reach is 2.3 m lip to lip");
    s.expect(strip.reach_x0 > strip.gap_x1 + 1.0f, "F, between the gaps, is more than 1 m wide (a landing and a run-up)");
    s.expect(near(floor_at(c, 36.5f, 10.0f), -0.46f) && near(floor_at(c, 40.0f, 10.0f), -0.46f), "the lower path under both gaps");
    s.expect(near(floor_at(c, 38.0f, 10.0f) - floor_at(c, 38.0f, 1.0f), 2.2f), "F: 1.74 over the lower path -0.46");
    s.expect(near(floor_at(c, 41.5f, 10.0f) - floor_at(c, 41.5f, 1.0f), 2.2f), "the 2.2 m drop (R 1.74 over the lower path -0.46)");
    s.expect(near(floor_at(c, 47.5f, 10.0f) - floor_at(c, 48.5f, 10.0f), 1.6f), "the 1.6 m drop (H 1.14 -> -0.46)");
    s.expect(c.voids.size() == 1 && near(c.voids[0].lo.x, 51.4f) && near(c.voids[0].hi.x, 52.4f), "the void channel x 51.4 - 52.4");
    s.expect(floor_at(c, 51.9f, 10.0f) < -5.0f, "no floor across the void channel");
    bool foothold_safe = false;
    for (const st::CollisionSegment& g : c.segments) {
        if (g.a.y == g.b.y && near(g.a.y, -0.46f) && g.a.x <= 50.8f && g.b.x >= 50.8f) {
            foothold_safe = g.safe;
        }
    }
    s.expect(foothold_safe, "the foothold before the void is safe ground");
    // F is a slab: the lower path passes under it with room for the 1.70 m box
    s.expect(near(floor_at(c, 41.5f, 1.4f), -0.46f) && near(floor_at(c, 41.5f, 1.6f), 1.5f),
             "under F: the lower path at -0.46 and F's underside at 1.50 (1.96 m clear for the 1.70 m box)");
}

void test_strip_seamless(Suite& s) {
    // Run east along the lower path across every block joint of the same height: never airborne.
    FeelLab lab = make_lab(st::Vec2{49.0f, -0.46f});
    bool air = false;
    for (std::int32_t i = 0; i < 70; ++i) {
        lab.step(mv(1.0f));
        air = air || lab.body().phase != st::BodyPhase::Grounded;
        if (lab.body().pos.x > 51.2f) break;
    }
    s.expect(!air && lab.body().pos.x > 50.9f, "running across the floor / foothold joint stays on the ground (no seam)");
    // Walking up the garden steps at a run never leaves the ground and ends on the terrace.
    FeelLab up = make_lab(st::Vec2{31.4f, 0.0f});
    bool up_air = false;
    for (std::int32_t i = 0; i < 80; ++i) {
        up.step(mv(1.0f));
        up_air = up_air || up.body().phase != st::BodyPhase::Grounded;
    }
    s.expect(!up_air && std::fabs(up.body().pos.y - 0.54f) < 1.0e-4f, "the garden steps are run up without a jump (step-up 0.20)");
    // The 0.6 m wall blocks a walk.
    FeelLab w = make_lab(st::Vec2{29.8f, 0.0f});
    for (std::int32_t i = 0; i < 120; ++i) {
        w.step(mv(1.0f));
    }
    s.expect(w.body().pos.x < 30.6f && std::fabs(w.body().pos.y) < 1.0e-4f, "the 0.6 m wall stops a walk");
}

void test_probe_feel_json(Suite& s) {
    if (g_data_dir.empty()) {
        s.expect(false, "--data <Content/Sunturn/Data> is needed");
        return;
    }
    std::string text;
    s.expect(read_file(g_data_dir + "/probe_feel.json", text), "probe_feel.json is readable");
    stdemo::Strip strip;
    stdemo::LabCameraParams cam;
    std::vector<std::string> msgs;
    const bool ok = stdemo::read_probe_feel(text, strip, cam, msgs);
    s.expect(ok, "probe_feel.json reads without error");
    s.expect(msgs.empty(), "no messages (" + st::fmt_int(static_cast<std::int64_t>(msgs.size())) + ")" + (msgs.empty() ? "" : ": " + msgs[0]));
    std::string why;
    s.expect(stdemo::strip_equal(strip, stdemo::default_strip(), why), "probe_feel.json's collision and strip == default_strip() " + why);
    const stdemo::LabCameraParams d;
    s.expect(cam.distance == d.distance && cam.zone_distance == d.zone_distance && cam.fov_v == d.fov_v && cam.height == d.height &&
                 cam.target_height == d.target_height && cam.look_walk == d.look_walk && cam.look_run == d.look_run,
             "probe_feel.json's camera == the compiled defaults (21 m, 15 m, 24.7)");
    // a typo is an error and leaves the defaults
    std::string typo = text;
    const std::size_t at = typo.find("\"zone_distance\"");
    s.expect(at != std::string::npos, "probe_feel.json has zone_distance");
    if (at != std::string::npos) {
        typo.replace(at, 15, "\"zone_distanse\"");
        stdemo::Strip s2;
        stdemo::LabCameraParams c2;
        std::vector<std::string> m2;
        s.expect(!stdemo::read_probe_feel(typo, s2, c2, m2) && !m2.empty(), "an unknown key in lab.camera is refused with a message");
    }
    std::vector<std::string> m3;
    s.expect(!stdemo::read_probe_feel("{", strip, cam, m3) && !m3.empty(), "broken JSON is refused");
}

void test_update_loop(Suite& s) {
    FeelLab lab = make_lab(st::Vec2{27.4f, 0.0f});
    const LabFrameKeys keys;
    for (std::int32_t i = 0; i < 60; ++i) {
        lab.update(1.0f / 60.0f, LabInput(), keys);
    }
    s.expect(lab.steps() == 120u, "60 frames of 1/60 s run 120 steps (" + st::fmt_int(lab.steps()) + ")");
    FeelLab b = make_lab(st::Vec2{27.4f, 0.0f});
    for (std::int32_t i = 0; i < 144; ++i) {
        b.update(1.0f / 144.0f, LabInput(), keys);
    }
    s.expect(b.steps() == 119u || b.steps() == 120u, "144 frames of 1/144 s run 120 steps, +-1 (" + st::fmt_int(b.steps()) + ")");
    FeelLab c = make_lab(st::Vec2{27.4f, 0.0f});
    c.update(1.0f, LabInput(), keys);
    s.expect(c.steps() == static_cast<std::uint32_t>(stdemo::lab_max_steps_per_update), "a 1 s frame runs at most 30 steps");
    c.update(-1.0f, LabInput(), keys);
    c.update(std::nanf(""), LabInput(), keys);
    s.expect(c.steps() == static_cast<std::uint32_t>(stdemo::lab_max_steps_per_update), "negative and NaN frames run nothing");

    // A press in a frame that runs no step is delivered to the next frame's first step.
    FeelLab d = make_lab(st::Vec2{27.4f, 0.0f});
    LabInput press;
    press.jump_pressed = true;
    press.jump_held = true;
    d.update(0.004f, press, keys);
    s.expect(d.steps() == 0u, "a 4 ms frame runs no step");
    LabInput held;
    held.jump_held = true;
    d.update(0.005f, held, keys);
    s.expect(d.steps() == 1u && has_event(d, st::BodyEventKind::TookOff), "the latched press takes off on the next frame's first step");
    // Two steps in one frame: the press goes to the first only.
    FeelLab e = make_lab(st::Vec2{27.4f, 0.0f});
    e.update(1.0f / 60.0f, press, keys);
    std::int32_t took = 0;
    for (std::int32_t i = 0; i < e.event_count(); ++i) {
        took += e.event_at(i).e.kind == st::BodyEventKind::TookOff ? 1 : 0;
    }
    s.expect(took == 1 && e.event_at(0).step == 0u, "a frame of two steps: the jump leaves on its first step, once");

    // A tap pressed and released inside one frame: a minimum jump (A1.4).
    FeelLab t = make_lab(st::Vec2{27.4f, 0.0f});
    LabInput tap;
    tap.jump_pressed = true;
    t.update(1.0f / 60.0f, tap, keys);
    float top = 0.0f;
    for (std::int32_t i = 0; i < 120; ++i) {
        t.update(1.0f / 60.0f, LabInput(), keys);
        top = st::max_of(top, t.body().pos.y);
    }
    s.expect(std::fabs(top - 0.40f) <= 0.02f, "a tap inside one frame is a minimum jump (pass J: 0.40 m): apex " + f3(static_cast<double>(top)));
}

// ACTION 2.2 Move: the circular deadzone 0.30, the length clamp, the 3-step blowback filter.
void test_stick_shaper(Suite& s) {
    const float dt = 1.0f / 120.0f;
    stdemo::StickShaper a;
    s.expect(a.shape(0.25f, 0.1f, dt) == 0.0f, "inside the circular deadzone (length 0.27): 0");
    s.expect(a.shape(0.2f, 0.2f, dt) == 0.0f && a.shape(0.25f, 0.0f, dt) == 0.0f, "(0.2, 0.2) and x 0.25 are inside the circular 0.30 (no per-axis 0.2 cut)");
    s.expect(std::fabs(a.shape(0.35f, 0.0f, dt) - 0.35f) < 1.0e-6f, "0.35 passes unscaled (the 0.6 walk threshold stays physical)");
    s.expect(std::fabs(a.shape(0.9f, 0.9f, dt) - 0.70710678f) < 1.0e-5f, "a corner (0.9, 0.9) is clamped to length 1");
    a.reset();
    // A released stick springing back past the centre: held right, then 0.1, then -0.4 for a while.
    stdemo::StickShaper b;
    const float seq[7] = {0.9f, 0.1f, -0.4f, -0.4f, -0.4f, -0.4f, -0.4f};
    float got[7] = {};
    for (std::int32_t i = 0; i < 7; ++i) got[i] = b.shape(seq[i], 0.0f, dt);
    s.expect(got[0] == 0.9f && got[1] == 0.0f, "held 0.9; the fall to 0.1 is inside the deadzone");
    s.expect(got[2] == 0.0f && got[3] == 0.0f, "the opposite move within 3 steps of the release reads as 0 (blowback)");
    s.expect(got[4] == -0.4f && got[5] == -0.4f, "after 3 steps the opposite move passes");
    // At 60 fps (2 steps a frame) the frame after the release is still filtered.
    stdemo::StickShaper c;
    c.shape(1.0f, 0.0f, 1.0f / 60.0f);
    c.shape(0.0f, 0.0f, 1.0f / 60.0f);
    s.expect(c.shape(-0.5f, 0.0f, 1.0f / 60.0f) == 0.0f, "60 fps: the blowback frame is filtered");
    s.expect(c.shape(-0.5f, 0.0f, 1.0f / 60.0f) == -0.5f, "60 fps: the next frame (25 ms later) passes");
    // A snap straight past the centre in one frame (0.9 -> -0.5) is blowback too.
    stdemo::StickShaper d;
    d.shape(0.9f, 0.0f, dt);
    s.expect(d.shape(-0.5f, 0.0f, dt) == 0.0f, "a one-frame snap past the centre reads as 0");
    // A deliberate walk-back (from 0.5, never strongly held) is never filtered.
    stdemo::StickShaper e;
    e.shape(0.5f, 0.0f, dt);
    e.shape(0.1f, 0.0f, dt);
    s.expect(e.shape(-0.5f, 0.0f, dt) == -0.5f, "from a walk (0.5) the reverse is not filtered");
    // Keyboard moves never pass through the filter.
    s.expect(stdemo::lab_move(1.0f, 0.0f) == 1.0f && stdemo::lab_move(-1.0f, 0.5f) == -0.5f && stdemo::lab_move(1.0f, 0.9f) == 1.0f,
             "lab_move: keys plus the shaped stick, clamped to -1..1");
}

void test_takeoff_and_poses(Suite& s) {
    // The lab's body equals a bare st::step_body fed the same inputs, every step: no pose, coat or
    // camera ever touches the body.
    FeelLab lab = make_lab(st::Vec2{32.9f, 0.54f});
    st::BodyMotion bare;
    const st::BodyTuning t = st::derive_body_tuning(st::feel_defaults().body);
    st::place_body(bare, st::Vec2{32.9f, 0.54f}, t, lab.strip().collision);
    bool same = true;
    bool takeoff_seen = false;
    bool takeoff_pose_ok = true;
    std::int32_t steps_to_air = -1;
    for (std::int32_t i = 0; i < 400; ++i) {
        LabInput in = mv(i < 300 ? 1.0f : 0.0f);
        if (i == 30 || i == 200) {
            in.jump_pressed = true;
        }
        in.jump_held = (i >= 30 && i < 60) || (i >= 200 && i < 240);
        lab.step(in);
        st::BodyEvents ev;
        st::BodyInput bi;
        bi.move = in.move;
        bi.jump_pressed = in.jump_pressed;
        bi.jump_held = in.jump_held;
        st::step_body(bare, bi, t, lab.strip().collision, ev);
        same = same && st::body_digest(bare) == st::body_digest(lab.body());
        if (has_event(lab, st::BodyEventKind::TookOff)) {
            takeoff_seen = true;
            const stdemo::LabPose& p = lab.pose();
            const bool air_pose = p.kind == stdemo::PoseKind::Rise || p.kind == stdemo::PoseKind::Apex;
            takeoff_pose_ok = takeoff_pose_ok && air_pose && p.root.x == lab.body().pos.x && p.root.y == lab.body().pos.y;
            if (i == 30 || i == 200) {
                steps_to_air = st::max_of(steps_to_air, 0);
            }
        }
    }
    s.expect(same, "the lab's body is bit for bit the bare st::step_body's (no pose delays or moves her)");
    s.expect(takeoff_seen && takeoff_pose_ok, "on the take-off step the mannequin is already in the air pose, at her feet");
    s.expect(steps_to_air == 0, "the jump leaves on the press step itself (2.3: within 1 step)");
    // every pose kind of phase A is reached on the strip by the scripted play-through
    feel_script::Playthrough play(true, nullptr, feel_text());
    s.expect(play.play() == 0, "the play-through sees every phase A verb");
    const stdemo::LabPose& p = play.lab().pose();
    s.expect(p.count >= 18 && p.count <= stdemo::lab_max_parts, "the mannequin has its parts (" + st::fmt_int(p.count) + ")");
    bool finite = true;
    for (std::int32_t i = 0; i < p.count; ++i) {
        const stdemo::LabPart& part = p.parts[static_cast<std::size_t>(i)];
        finite = finite && std::isfinite(part.base.x) && std::isfinite(part.base.y) && std::isfinite(part.roll_deg) && part.size.y > 0.0f;
    }
    s.expect(finite, "every part is finite with a positive length");
}

void test_pose_kinds(Suite& s) {
    // Drive through each body verb and collect the pose kinds seen.
    bool seen[12] = {};
    auto note = [&seen](const FeelLab& l) { seen[static_cast<std::size_t>(l.pose().kind)] = true; };
    FeelLab a = make_lab(st::Vec2{27.4f, 0.0f});
    note(a);
    for (std::int32_t i = 0; i < 20; ++i) { a.step(mv(0.3f)); note(a); }
    for (std::int32_t i = 0; i < 40; ++i) { a.step(mv(1.0f)); note(a); }
    for (std::int32_t i = 0; i < 30; ++i) { a.step(mv(-1.0f)); note(a); }
    LabInput j = mv(0.0f);
    j.jump_pressed = true;
    j.jump_held = true;
    a.step(j);
    note(a);
    j.jump_pressed = false;
    for (std::int32_t i = 0; i < 120; ++i) { a.step(j); note(a); }
    FeelLab h = make_lab(st::Vec2{35.3f, 1.74f});   // walk off P: a hard landing
    for (std::int32_t i = 0; i < 200; ++i) { LabInput w = mv(1.0f); w.walk = true; h.step(w); note(h); }
    FeelLab r = make_lab(st::Vec2{41.3f, 1.74f});   // run off R: a roll
    for (std::int32_t i = 0; i < 200; ++i) { r.step(mv(1.0f)); note(r); }
    FeelLab m = make_lab(st::Vec2{32.9f, 0.54f});   // the ledge: a mantle
    for (std::int32_t i = 0; i < 200; ++i) {
        LabInput in = mv(1.0f);
        in.jump_pressed = i == 25;
        in.jump_held = i >= 25 && i < 80;
        m.step(in);
        note(m);
    }
    FeelLab v = make_lab(st::Vec2{50.9f, -0.46f});  // the void
    for (std::int32_t i = 0; i < 120; ++i) { LabInput w = mv(1.0f); w.walk = true; v.step(w); note(v); }
    const char* names[12] = {"idle", "walk", "run", "skid", "rise", "apex", "fall", "land_light", "land_hard", "roll", "mantle", "void_cut"};
    for (std::int32_t k = 0; k < 12; ++k) {
        s.expect(seen[k], std::string("pose kind reached: ") + names[k]);
    }
}

void test_coat_tail(Suite& s) {
    FeelLab a = make_lab(st::Vec2{31.0f, 0.0f});
    for (std::int32_t i = 0; i < 120; ++i) a.step(LabInput());
    const st::Vec2 rest_tip = a.coat().p[static_cast<std::size_t>(stdemo::lab_coat_links)];
    const st::Vec2 rest_anchor = a.coat().p[0];
    s.expect(rest_tip.y < rest_anchor.y - 0.4f, "at rest the coat tail hangs down");
    LabInput j;
    j.jump_pressed = true;
    j.jump_held = true;
    a.step(j);
    j.jump_pressed = false;
    float max_lag = 0.0f;
    for (std::int32_t i = 0; i < 6; ++i) {
        a.step(j);
        const st::Vec2 tip = a.coat().p[static_cast<std::size_t>(stdemo::lab_coat_links)];
        const st::Vec2 anc = a.coat().p[0];
        max_lag = st::max_of(max_lag, (anc.y - tip.y) - (rest_anchor.y - rest_tip.y));
    }
    s.expect(max_lag > 0.02f, "on take-off the hem lags behind the body (" + f3(static_cast<double>(max_lag)) + " m)");
    FeelLab b = make_lab(st::Vec2{31.0f, 0.0f});
    for (std::int32_t i = 0; i < 120; ++i) b.step(LabInput());
    b.step(LabInput());
    bool equal = true;
    FeelLab c = make_lab(st::Vec2{31.0f, 0.0f});
    for (std::int32_t i = 0; i < 121; ++i) c.step(LabInput());
    for (std::size_t i = 0; i < b.coat().p.size(); ++i) {
        equal = equal && b.coat().p[i].x == c.coat().p[i].x && b.coat().p[i].y == c.coat().p[i].y;
    }
    s.expect(equal, "the coat tail is deterministic");
}

void test_rumble_page_mode(Suite& s) {
    FeelLab lab = make_lab(st::Vec2{27.4f, 0.0f});
    LabFrameKeys open;
    open.page_toggle = true;
    lab.update(1.0f / 60.0f, mv(1.0f), open);
    s.expect(lab.page().is_open(), "T opens the rumble page");
    const float x0 = lab.body().pos.x;
    LabFrameKeys next;
    next.nav_right = true;   // item 1: the low motor at 0.20 (item 0, 0.10, is under the 0.12 floor: silent)
    lab.update(1.0f / 60.0f, LabInput(), next);
    LabInput press = mv(1.0f);
    press.jump_pressed = true;
    press.jump_held = true;
    lab.update(1.0f / 60.0f, press, LabFrameKeys());
    bool playing = lab.page().is_playing();
    bool changed = lab.page_item_changed();
    float peak = 0.0f;
    for (std::int32_t i = 0; i < 60; ++i) {
        lab.update(1.0f / 60.0f, mv(1.0f), LabFrameKeys());
        peak = st::max_of(peak, st::max_of(lab.rumble().low, lab.rumble().high));
    }
    s.expect(playing && changed, "on the page, jump plays the current item (and says so once)");
    s.expect(peak > 0.0f, "the page sends motor levels while it plays");
    s.expect(lab.body().pos.x == x0 && !has_event(lab, st::BodyEventKind::TookOff), "while the page is open the body gets no input");
    LabFrameKeys up;
    up.nav_up = true;
    lab.update(1.0f / 60.0f, LabInput(), up);
    s.expect(!lab.camera_switched(), "Up on the page is the page's 'play all', not the camera");
    lab.update(1.0f / 60.0f, LabInput(), open);
    s.expect(!lab.page().is_open() && lab.rumble().low == 0.0f && lab.rumble().high == 0.0f, "T closes it and the motors stop");
    for (std::int32_t i = 0; i < 30; ++i) {
        lab.update(1.0f / 60.0f, mv(1.0f), LabFrameKeys());
    }
    s.expect(lab.body().pos.x > x0 + 0.5f, "closed: she runs again");
}

void test_camera(Suite& s) {
    FeelLab lab = make_lab(st::Vec2{32.9f, 0.54f});
    s.expect(lab.camera().distance == 21.0f && lab.camera().fov_v == 24.7f, "the real game camera: 21 m, FOV 24.7");
    s.expect(std::fabs(lab.camera().pos.y - (0.54f + 2.6f)) < 1.0e-4f && std::fabs(lab.camera().target.y - (0.54f + 1.9f)) < 1.0e-4f,
             "2.6 m above the path, aimed 1.9 m above it (TECH_SPEC 8)");
    LabFrameKeys up;
    up.nav_up = true;
    lab.update(1.0f / 60.0f, LabInput(), up);
    s.expect(lab.camera_switched() && lab.camera().distance == 15.0f && lab.camera().zone, "Up: the 14-16 m action zone (15 m)");
    lab.update(1.0f / 60.0f, LabInput(), up);
    s.expect(lab.camera().distance == 21.0f, "Up again: back to 21 m");
    // never follow the arc: a jump on the terrace keeps the frame's height
    for (std::int32_t i = 0; i < 120; ++i) lab.step(LabInput());
    const float y0 = lab.camera().target.y;
    LabInput j;
    j.jump_pressed = true;
    j.jump_held = true;
    lab.step(j);
    j.jump_pressed = false;
    float drift = 0.0f;
    while (lab.body().phase == st::BodyPhase::Airborne) {
        lab.step(j);
        drift = st::max_of(drift, std::fabs(lab.camera().target.y - y0));
    }
    s.expect(drift < 1.0e-4f, "during a jump the frame does not follow the arc (" + f3(static_cast<double>(drift)) + ")");
    // re-centre on landing: after the mantle onto P the frame rises toward 1.74
    FeelLab m = make_lab(st::Vec2{32.9f, 0.54f});
    for (std::int32_t i = 0; i < 300; ++i) {
        LabInput in = mv(i < 120 ? 1.0f : 0.0f);
        in.jump_pressed = i == 25;
        in.jump_held = i >= 25 && i < 80;
        m.step(in);
    }
    s.expect(std::fabs(m.camera().target.y - (1.74f + 1.9f)) < 0.05f, "after landing higher the frame re-centres on her new ground");
    float sx = 0.0f;
    float sy = 0.0f;
    s.expect(m.project(st::Vec3{m.camera().target.x, m.camera().target.y, 0.0f}, sx, sy) && std::fabs(sx - 960.0f) < 0.5f &&
                 std::fabs(sy - 540.0f) < 0.5f,
             "the aim point projects to the centre of the 1920 x 1080 canvas");
    s.expect(!m.project(st::Vec3{0.0f, 0.0f, -40.0f}, sx, sy), "a point behind the camera does not project");
    // 117 px per metre at 21 m (TECH_SPEC 8): one metre across the play plane
    float ax = 0.0f;
    float bx = 0.0f;
    float ay = 0.0f;
    m.project(st::Vec3{m.camera().target.x, m.camera().target.y, 0.0f}, ax, ay);
    m.project(st::Vec3{m.camera().target.x + 1.0f, m.camera().target.y, 0.0f}, bx, ay);
    s.expect(std::fabs((bx - ax) - 117.0f) < 2.0f, "about 117 px per metre at 21 m (" + f3(static_cast<double>(bx - ax)) + ")");
}

// The director's decision 2 (2026-11-27): keys 1 / 2 switch the run-up only, keys 3 / 4 / 5 the
// jump length only; each key keeps the other choice; nothing on screen names them (only the F1
// overlay); every switch is a record retune with its step.
void test_presets_and_reload(Suite& s) {
    const std::string text = feel_text();
    if (text.empty()) {
        s.expect(false, "--data is needed (feel.json)");
        return;
    }
    FeelLab lab = make_lab(st::Vec2{27.4f, 0.0f});
    st::FeelReport rep;
    s.expect(lab.preset() == "1+4" && lab.runup_choice() == 1 && lab.length_choice() == 4, "the lab starts on 1 + 4");
    const st::FeelBody base = lab.numbers();
    // pass J: run-up 0.09 / 0.12 s; keys 3 / 4 / 5 = apex on step 29 / 33 / 38 (about 2.1 / 2.4 / 2.7 m)
    s.expect(lab.select_preset(2, rep), "key 2 selects the 0.12 s run-up");
    s.expect(lab.preset() == "2+4" && std::fabs(lab.numbers().run_accel_time - 0.12f) < 1.0e-6f, "key 2: run-up 0.12 s, length kept (" + lab.preset() + ")");
    {
        st::FeelBody back = lab.numbers();
        back.run_accel_time = base.run_accel_time;
        s.expect(st::feel_body_diff(back, base).empty(), "key 2 changes nothing but the run-up: " + st::feel_body_diff(back, base));
    }
    s.expect(lab.preset_flash(), "a short 'setting chosen' shows (without a number)");
    s.expect(lab.select_preset(3, rep) && lab.preset() == "2+3" && lab.numbers().jump_apex_steps == 29 &&
                 std::fabs(lab.numbers().run_accel_time - 0.12f) < 1.0e-6f,
             "key 3: length 2.1 m (apex at step 29), the run-up choice kept (" + lab.preset() + ")");
    s.expect(lab.select_preset(5, rep) && lab.preset() == "2+5" && lab.numbers().jump_apex_steps == 38, "key 5: length 2.7 m (apex at step 38)");
    s.expect(lab.select_preset(1, rep) && lab.preset() == "1+5" && std::fabs(lab.numbers().run_accel_time - 0.09f) < 1.0e-6f &&
                 lab.numbers().jump_apex_steps == 38,
             "key 1: run-up back to 0.09 s, length 5 kept");
    s.expect(!lab.select_preset(6, rep) && !lab.select_preset(0, rep) && lab.preset() == "1+5", "keys outside 1-5 do nothing");
    std::vector<std::string> state;
    std::vector<std::string> tun;
    lab.overlay_lines(state, tun);
    bool named = false;
    for (const std::string& l : state) {
        if (l.find("run-up 1 (0.09 s)") != std::string::npos && l.find("length 5 (2.7 m)") != std::string::npos) named = true;
    }
    s.expect(named, "the F1 overlay (and only it) names both choices");
    st::FeelReport bad;
    const std::int32_t before = lab.numbers().jump_apex_steps;
    s.expect(!lab.reload_feel("{\"version\": 1, \"body\": {\"run_speed\": \"fast\"}}", bad) && !bad.errors.empty(),
             "F5 with a broken feel.json is refused with a message");
    s.expect(lab.numbers().jump_apex_steps == before, "and changes nothing");
    st::FeelReport ok;
    s.expect(lab.reload_feel(text, ok), "F5 with the real feel.json reloads (keeping the choices)");
    s.expect(lab.numbers().jump_apex_steps == 38 && lab.preset() == "1+5", "the choices stay across F5");
    s.expect(lab.measures().retunes == 5, "every change of numbers is counted (" + st::fmt_int(lab.measures().retunes) + ")");
    FeelLab none;
    none.init(stdemo::default_strip(), st::feel_defaults(), "");
    s.expect(!none.select_preset(1, rep), "with no feel.json text the keys do nothing");
}

void test_return_to_start(Suite& s) {
    FeelLab lab = make_lab(st::Vec2{27.4f, 0.0f});
    for (std::int32_t i = 0; i < 60; ++i) lab.step(mv(1.0f));
    LabInput e;
    e.hands_pressed = true;
    LabInput j;
    j.jump_pressed = true;
    j.jump_held = true;
    lab.step(j);
    lab.step(e);
    s.expect(lab.body().pos.x != 27.4f, "E in the air does nothing");
    for (std::int32_t i = 0; i < 120; ++i) lab.step(LabInput());
    lab.step(e);
    s.expect(lab.body().pos.x == 27.4f && lab.body().pos.y == 0.0f && lab.measures().returns == 1, "E on the ground: back to the start");
}

void test_measures(Suite& s) {
    FeelLab fall = make_lab(st::Vec2{35.3f, 1.74f});
    for (std::int32_t i = 0; i < 240; ++i) {
        LabInput w = mv(1.0f);
        w.walk = true;
        fall.step(w);
    }
    s.expect(fall.measures().gap_falls == 1 && fall.measures().landings[1] == 1, "walking off P: one fall into the gap, a hard landing");
    s.expect(fall.measures().gap_falls_after_jump == 0, "a walk-off is not a missed jump");
    // a running tap from P's lip falls short: a fall after a jump (the gate's reading, kept apart)
    FeelLab miss = make_lab(st::Vec2{34.3f, 1.74f});
    for (std::int32_t i = 0; i < 300; ++i) {
        LabInput in = mv(1.0f);
        in.jump_pressed = miss.body().pos.x >= 35.4f && miss.body().phase == st::BodyPhase::Grounded && miss.measures().jumps == 0;
        in.jump_held = in.jump_pressed;
        miss.step(in);
        if (miss.measures().landings[0] + miss.measures().landings[1] + miss.measures().landings[2] > 0) break;
    }
    s.expect(miss.measures().gap_falls == 1 && miss.measures().gap_falls_after_jump == 1,
             "a short jump from P: one fall, counted as after a jump (" + st::fmt_int(miss.measures().gap_falls_after_jump) + ")");
    s.expect(miss.measures().first_input_step == 0, "the first input is step 0 here");
    FeelLab cross = make_lab(st::Vec2{34.3f, 1.74f});
    for (std::int32_t i = 0; i < 200; ++i) {
        LabInput in = mv(1.0f);
        in.jump_pressed = cross.body().pos.x >= 35.5f && cross.body().phase == st::BodyPhase::Grounded && cross.measures().jumps == 0;
        in.jump_held = cross.body().phase == st::BodyPhase::Airborne || in.jump_pressed;
        cross.step(in);
        if (cross.measures().landings[0] > 0) break;
    }
    s.expect(cross.measures().gap_crossings == 1 && cross.measures().gap_falls == 0, "a running jump from P: one crossing, no fall");
    s.expect(cross.measures().max_takeoff_latency == 0, "take-off latency 0 steps");
    std::vector<std::string> state;
    std::vector<std::string> tun;
    cross.overlay_lines(state, tun);
    bool landing_line = false;
    for (const std::string& l : state) {
        if (l.find("last landing: light 10.7") != std::string::npos) landing_line = true;  // pass J: P to F lands at 10.7 m/s
    }
    s.expect(landing_line, "the F1 overlay shows the last landing's class and speed");
    s.expect(tun.size() == st::feel_body_field_count() + 1u, "the F1 overlay lists every live tunable (" + st::fmt_int(static_cast<std::int64_t>(tun.size())) + ")");
}

// Pass J-2 (J3b): the take-off window of each gap, in steps. From a standstill 0.1 m inside the platform before
// the gap, she runs at full stick; the jump is pressed on step k (held for the whole air) for every k; each try
// ends at its first landing or mantle. A window step is a k whose jump lands on the far platform or mantles its
// lip; coyote steps are the window steps pressed after she left the ground. The rule (ACTION 2.6): a gap meant to
// be cleared (at most 80 % of the 2.40 m jump) gives a wide window; the reach (80-95 %) a narrow one the mantle
// and coyote time widen.
struct GapWindow {
    std::int32_t steps = 0;       // window steps (k)
    std::int32_t landed = 0;      // of those, landed on the far top
    std::int32_t mantled = 0;     // of those, mantled the far lip
    std::int32_t coyote = 0;      // of those, pressed while airborne (coyote time)
    std::int32_t first = -1;      // first and last window k (contiguous: checked)
    std::int32_t last = -1;
    bool contiguous = true;
    std::int32_t falls = 0;       // the matching fall measure summed over every try
    std::int32_t other_falls = 0; // the other gap's fall measure summed (never: the measures are kept apart)
};

GapWindow measure_gap_window(float start_x, bool reach) {
    GapWindow w;
    for (std::int32_t k = 0; k < 70; ++k) {
        FeelLab lab = make_lab(st::Vec2{start_x, 1.74f});
        bool pressed = false;
        bool pressed_airborne = false;
        for (std::int32_t i = 0; i < 260; ++i) {
            LabInput in = mv(1.0f);
            in.jump_pressed = i == k;
            in.jump_held = i >= k;
            if (in.jump_pressed) {
                pressed = true;
                pressed_airborne = lab.body().phase != st::BodyPhase::Grounded;
            }
            lab.step(in);
            const stdemo::LabMeasures& m = lab.measures();
            if (m.landings[0] + m.landings[1] + m.landings[2] + m.mantles > 0 && pressed) break;
            if (!pressed && lab.body().phase == st::BodyPhase::Grounded && lab.body().pos.y < 0.0f) break;   // walked off, landed
        }
        const stdemo::LabMeasures& m = lab.measures();
        const bool across = reach ? m.reach_crossings > 0 : m.gap_crossings > 0;
        w.falls += reach ? m.reach_falls : m.gap_falls;
        w.other_falls += reach ? m.gap_falls : m.reach_falls;
        if (across && m.jumps + m.coyote_jumps > 0) {
            if (w.last >= 0 && w.last != k - 1) w.contiguous = false;
            if (w.first < 0) w.first = k;
            w.last = k;
            ++w.steps;
            if (m.mantles > 0) ++w.mantled; else ++w.landed;
            if (pressed_airborne) ++w.coyote;
        }
    }
    return w;
}

void test_gap_windows(Suite& s) {
    const stdemo::Strip strip = stdemo::default_strip();
    const GapWindow first = measure_gap_window(strip.gap_x0 - 1.5f, false);
    const GapWindow reach = measure_gap_window(strip.reach_x0 - 1.3f, true);
    out("  take-off windows (full run, 1/120 s steps): first gap (1.9 m) " + st::fmt_int(first.steps) + " steps (" +
        st::fmt_int(first.landed) + " land on F, " + st::fmt_int(first.mantled) + " mantle, " + st::fmt_int(first.coyote) +
        " coyote; k " + st::fmt_int(first.first) + "-" + st::fmt_int(first.last) + "); the reach (2.3 m) " + st::fmt_int(reach.steps) +
        " steps (" + st::fmt_int(reach.landed) + " land on R, " + st::fmt_int(reach.mantled) + " mantle, " + st::fmt_int(reach.coyote) +
        " coyote; k " + st::fmt_int(reach.first) + "-" + st::fmt_int(reach.last) + ")\n");
    s.expect(first.contiguous && reach.contiguous, "each window is one run of steps");
    // the welcome: wider than the 20 steps the old 2.4 m gap gave the old jump (J-1's report: 11 with today's)
    s.expect(first.steps >= 24, "the first gap's window is at least 24 steps (0.2 s)");
    s.expect(reach.steps >= 8 && reach.steps < first.steps, "the reach's window is narrower, but at least 8 steps");
    s.expect(reach.mantled + reach.coyote > 0, "the mantle or coyote time saves some reach jumps (80-95 %: a reach)");
    s.expect(first.falls > 0 && reach.falls > 0, "a jump too early falls into each gap (the measure exists for both)");
    s.expect(first.other_falls == 0 && reach.other_falls == 0, "a fall into one gap is never counted for the other");
}

// ---- records ----
std::string record_session(stdemo::FeelRecorder& rec, FeelLab& lab) {
    rec.begin(lab, "2026.11.27-21.30.00");
    lab.set_recorder(&rec, true);
    lab.mark("session_start");
    const LabFrameKeys none;
    LabFrameKeys p3;
    p3.preset = 3;
    LabFrameKeys p2;
    p2.preset = 2;
    for (std::int32_t f = 0; f < 900; ++f) {
        LabInput in = mv(f < 400 ? 1.0f : (f < 600 ? -0.5f : 0.0f));
        in.jump_pressed = f % 70 == 20;
        in.jump_held = f % 70 >= 20 && f % 70 < 40;
        in.pad = f > 450;
        in.strike_pressed = f == 300;
        in.strike_held = f == 300;
        in.hands_pressed = f == 820;
        lab.update(f % 3 == 0 ? 1.0f / 144.0f : 1.0f / 60.0f, in, f == 250 ? p3 : (f == 350 ? p2 : none));
        if (f == 500) {
            st::FeelReport rep;
            lab.reload_feel(feel_text(), rep);
        }
    }
    lab.set_recorder(nullptr, false);
    return rec.text(stdemo::lab_digest(lab));
}

bool replay_text(const std::string& text, std::string& regenerated, std::int32_t& first_bad, std::string& why) {
    stdemo::FeelRecord r;
    stdemo::ReplayError err;
    if (!stdemo::parse_feel_record(text, r, err)) {
        why = "line " + st::fmt_int(err.line) + ": " + err.message;
        return false;
    }
    FeelLab lab;
    lab.init(stdemo::default_strip(), st::feel_defaults(), "");
    stdemo::FeelRecorder again;
    again.begin_like(r);
    lab.set_recorder(&again, false);
    stdemo::FeelReplay rp;
    if (!rp.begin(r, lab, 0.0f, why)) {
        return false;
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
    const bool ok = rp.finish(lab);
    first_bad = rp.first_bad_mark();
    lab.set_recorder(nullptr, false);
    regenerated = again.text(stdemo::lab_digest(lab));
    if (!ok) {
        why = "marks bad " + st::fmt_int(rp.marks_bad()) + ", event mismatches " + st::fmt_int(rp.event_mismatches()) +
              (rp.mismatch_lines() > 0 ? " (" + rp.mismatch_line(0) + ")" : std::string());
    }
    return ok;
}

void test_record_round_trip(Suite& s) {
    FeelLab lab = make_lab(st::Vec2{27.4f, 0.0f});
    stdemo::FeelRecorder rec;
    const std::string text = record_session(rec, lab);
    stdemo::FeelRecord r;
    stdemo::ReplayError err;
    s.expect(stdemo::parse_feel_record(text, r, err), "the session record parses (" + err.message + ")");
    s.expect(r.preset == "1+4", "the record names both choices at the start (" + r.preset + ")");
    s.expect(r.retunes.size() == 3u && r.retunes[0].preset == "1+3" && r.retunes[1].preset == "2+3" && r.retunes[2].preset == "2+3",
             "three retunes, each with its step and both choices: key 3, key 2, F5 (" +
                 st::fmt_int(static_cast<std::int64_t>(r.retunes.size())) + ")");
    s.expect(r.retunes.size() == 3u && r.retunes[0].at < r.retunes[1].at && r.retunes[1].at < r.retunes[2].at, "in step order");
    s.expect(r.marks.size() >= 2u && r.marks[0].name == "session_start", "the session marks itself (start and every 10 s)");
    std::string regenerated;
    std::int32_t first_bad = -1;
    std::string why;
    s.expect(replay_text(text, regenerated, first_bad, why), "it replays: every mark, event and the end digest (" + why + ")");
    s.expect(regenerated == text, "the replay writes the record again byte for byte");
    // CRLF and a byte-order mark
    std::string crlf = "\xEF\xBB\xBF";
    for (char ch : text) {
        if (ch == '\n') crlf += '\r';
        crlf += ch;
    }
    std::string regen2;
    s.expect(replay_text(crlf, regen2, first_bad, why) && regen2 == text, "a Windows copy (CRLF, BOM) replays the same");
    // one flipped input: caught at the first mark after it, every mark before it OK
    // one flipped input: the replay fails, and no mark before the flipped step is bad
    stdemo::FeelRecord flipped = r;
    std::size_t k = 0;
    for (std::size_t i = 1; i < flipped.runs.size(); ++i) {
        if (flipped.runs[i].in.move != 0.0f && flipped.runs[i].first > 200u) {
            if (k == 0) k = i;
            flipped.runs[i].in.move = -flipped.runs[i].in.move;   // every direction from here on reversed
        }
    }
    s.expect(k > 0, "the session record has runs to flip");
    FeelLab l2;
    l2.init(stdemo::default_strip(), st::feel_defaults(), "");
    stdemo::FeelReplay rp;
    std::string w2;
    rp.begin(flipped, l2, 0.0f, w2);
    while (!rp.finished()) rp.step(l2, nullptr);
    const bool ok2 = rp.finish(l2);
    const std::uint32_t changed_at = flipped.runs[k].first;
    s.expect(!ok2 && rp.event_mismatches() > 0, "a flipped input makes the replay fail (events differ)");
    s.expect(rp.first_bad_mark() < 0 || r.marks[static_cast<std::size_t>(rp.first_bad_mark())].at > changed_at,
             "no mark before the flipped step is bad");
    // a record made on another strip is refused
    stdemo::Strip other = stdemo::default_strip();
    other.collision.segments[3].b.x += 0.1f;
    FeelLab l3;
    l3.init(other, st::feel_defaults(), "");
    stdemo::FeelReplay rp3;
    std::string w3;
    s.expect(!rp3.begin(r, l3, 0.0f, w3) && !w3.empty(), "a lab on a changed strip refuses the record (" + w3 + ")");
}

void test_record_corrupt(Suite& s) {
    FeelLab lab = make_lab(st::Vec2{27.4f, 0.0f});
    stdemo::FeelRecorder rec;
    const std::string text = record_session(rec, lab);
    struct Case {
        const char* what;
        std::string from;
        std::string to;
    };
    auto line_of = [&text](const std::string& needle) {
        const std::size_t at = text.find(needle);
        std::int32_t n = 1;
        for (std::size_t i = 0; i < at && i < text.size(); ++i) n += text[i] == '\n' ? 1 : 0;
        return n;
    };
    stdemo::FeelRecord r;
    stdemo::ReplayError err;
    // truncated: no end line
    const std::string cut = text.substr(0, text.rfind("end "));
    s.expect(!stdemo::parse_feel_record(cut, r, err) && err.message.find("truncated") != std::string::npos, "a truncated record is refused");
    const std::string head = text.substr(0, text.find("\nsunturn_feel_replay") + 1);
    s.expect(!stdemo::parse_feel_record(head + "sunturn_demo_replay 1\n", r, err) && err.message.find("not a feel lab record") != std::string::npos,
             "a garden record is not a feel record");
    std::string bad_tune = text;
    const std::size_t tp = bad_tune.find("tune fall_gravity");
    if (tp != std::string::npos) {
        const std::size_t eol = bad_tune.find('\n', tp);
        bad_tune.replace(tp, eol - tp, "tune fall_gravity 1000");
        s.expect(!stdemo::parse_feel_record(bad_tune, r, err) && err.line == line_of("tune fall_gravity") &&
                     err.message.find("range") != std::string::npos,
                 "a tune out of range is refused on its line (" + st::fmt_int(err.line) + ")");
    } else {
        s.expect(false, "the session record has a fall_gravity tune");
    }
    std::string bad_key = text;
    const std::size_t kp = bad_key.find("tune fall_gravity");
    if (kp != std::string::npos) {
        bad_key.replace(kp, 17, "tune fall_gravyty");
        s.expect(!stdemo::parse_feel_record(bad_key, r, err) && err.message.find("tune") != std::string::npos, "an unknown tune key is refused");
    }
    std::string bad_buttons = text;
    const std::size_t bp = bad_buttons.find("\nin ");
    const std::size_t be = bad_buttons.find('\n', bp + 1);
    const std::size_t sp = bad_buttons.rfind(' ', be);
    bad_buttons.replace(sp + 1, be - sp - 1, "jJ");
    s.expect(!stdemo::parse_feel_record(bad_buttons, r, err) && err.message.find("'in'") != std::string::npos,
             "buttons out of order are refused");
    std::string bad_count = text;
    const std::size_t cp = bad_count.find("\ncounts ");
    const std::size_t ce = bad_count.find(' ', cp + 8);
    bad_count.replace(cp + 8, ce - cp - 8, "7");
    s.expect(!stdemo::parse_feel_record(bad_count, r, err), "a wrong step count is refused");
    s.expect(!stdemo::parse_feel_record("", r, err) && err.message == "empty record", "an empty file is refused");
    // A hand-edited counts line claiming 100 000 000 events is refused when the events run out, after
    // a bounded reserve (no 2.8 GB allocation up front; the asan configuration would report one).
    std::string huge = text;
    const std::size_t hp = huge.find("\ncounts ");
    const std::size_t he = huge.find('\n', hp + 1);
    std::string counts_line = huge.substr(hp + 1, he - hp - 1);
    std::size_t f1 = counts_line.find(' ', 7);
    std::size_t f2 = counts_line.find(' ', f1 + 1);
    std::size_t f3p = counts_line.find(' ', f2 + 1);
    counts_line.replace(f2 + 1, f3p - f2 - 1, "100000000");
    huge.replace(hp + 1, he - hp - 1, counts_line);
    s.expect(!stdemo::parse_feel_record(huge, r, err), "a counts line claiming 1e8 events is refused (" + err.message + ")");
}

// The director's decision 6 (2026-11-27): a ten-second session leaves a complete record. The shell
// writes FeelRecorder::text at every 10 s autosave and once more when the lab quits (Esc, window
// close, -SunturnShotQuit: ASunturnDirector::QuitThroughEngine and EndPlay call FlushFeelSession);
// what it writes at any moment is a whole record that replays.
void test_ten_second_session(Suite& s) {
    FeelLab lab = make_lab(st::Vec2{27.4f, 0.0f});
    stdemo::FeelRecorder rec;
    rec.begin(lab, "2026.11.27-22.00.00");
    lab.set_recorder(&rec, true);
    lab.mark("session_start");
    const LabFrameKeys none;
    for (std::int32_t f = 0; f < 600; ++f) {   // 10 s at 60 fps
        LabInput in = mv(f < 300 ? 1.0f : 0.0f);
        in.jump_pressed = f == 120;
        in.jump_held = f >= 120 && f < 150;
        lab.update(1.0f / 60.0f, in, none);
    }
    const std::string text = rec.text(stdemo::lab_digest(lab));
    stdemo::FeelRecord r;
    stdemo::ReplayError err;
    s.expect(stdemo::parse_feel_record(text, r, err), "the 10 s record parses (" + err.message + ")");
    s.expect(r.step_count == 1200u && r.marks.size() == 2u && r.marks[1].name == "t10s",
             "1200 steps, the start mark and the 10 s mark (" + st::fmt_int(static_cast<std::int64_t>(r.step_count)) + ")");
    std::string regenerated;
    std::int32_t first_bad = -1;
    std::string why;
    s.expect(replay_text(text, regenerated, first_bad, why), "it replays to its end digest (" + why + ")");
    // the record taken earlier (a quit at 4.5 s) is just as whole
    FeelLab lab2 = make_lab(st::Vec2{27.4f, 0.0f});
    stdemo::FeelRecorder rec2;
    rec2.begin(lab2, "2026.11.27-22.01.00");
    lab2.set_recorder(&rec2, true);
    lab2.mark("session_start");
    for (std::int32_t f = 0; f < 270; ++f) lab2.update(1.0f / 60.0f, mv(1.0f), none);
    const std::string short_text = rec2.text(stdemo::lab_digest(lab2));
    s.expect(replay_text(short_text, regenerated, first_bad, why), "a 4.5 s session's record replays too (" + why + ")");
}

// The director's decision 3 (2026-11-27): no teaching text before a gate. The owner-facing words of
// the lab (the HUD's texts in probe_feel.json, Hisset.bat's lines, the KURULUM section) say only that
// this is a test rig and not the game's picture, how to quit, and which keys exist; never what the
// body can do (the mantle, the roll, holding jump longer, the gap, the void).
void test_no_teaching_text(Suite& s) {
    if (g_data_dir.empty()) {
        s.expect(false, "--data is needed");
        return;
    }
    const char* const banned[] = {"basılı tut", "tutun", "yuvarlan", "çıkıntı", "kenarına", "boşluğ", "2,4 m", "kanal", "yüksel",
                                  "kısa kal", "S aşağı", "frenle", "mantle", "roll", "ledge", "the gap", "2.4 m", "hold for", "higher",
                                  "void", "S down", "S asagi", "quarter second",
                                  // later phases' verbs (B: striking; the pole, the iron, the bounce)
                                  "vuruş", "vurus", "vurma", "strik", "çakma", "cakma", "sıçra", "sicra", "bounce", "pole", " iron", "(iron", "demir",
                                  // phases C and later (2026-11-28, phase B): copy and paste, the breath and its combo,
                                  // the vault, sockets, the dark figures and the lift; phase B's own verbs are above
                                  "kopya", "yapıştır", "yapistir", "nefes", "kombo", "combo", "copy", "paste", "breath", "vault",
                                  "sırık", "sirik", "soket", "socket", "karaltı", "karalti", "lift", "kaldır", "kaldir", "fener", "lamp"};
    auto check = [&s, &banned](const std::string& where, const std::string& text) {
        for (const char* w : banned) {
            s.expect(text.find(w) == std::string::npos, where + " teaches nothing (found '" + std::string(w) + "')");
        }
    };
    std::string probe;
    s.expect(read_file(g_data_dir + "/probe_feel.json", probe), "probe_feel.json exists");
    const std::size_t t0 = probe.find("\"texts\"");
    const std::size_t t1 = probe.find("\"looks\"");
    s.expect(t0 != std::string::npos && t1 != std::string::npos && t0 < t1, "probe_feel.json has texts");
    if (t0 != std::string::npos && t1 != std::string::npos && t0 < t1) {
        const std::string texts = probe.substr(t0, t1 - t0);
        check("probe_feel.json texts", texts);
        s.expect(texts.find("Boşluk zıpla") != std::string::npos && texts.find("Esc çıkış") != std::string::npos &&
                     texts.find("oyunun görüntüsü değildir") != std::string::npos,
                 "the HUD names the keys, how to quit, and that it is not the game's picture");
    }
    std::string bat;
    s.expect(read_file(g_data_dir + "/../../../Hisset.bat", bat), "Hisset.bat exists");
    std::string echoes;
    std::size_t at = 0;
    while ((at = bat.find("\necho ", at)) != std::string::npos) {
        const std::size_t eol = bat.find('\n', at + 1);
        echoes += bat.substr(at + 1, eol == std::string::npos ? std::string::npos : eol - at - 1);
        echoes += "\n";
        at = eol == std::string::npos ? bat.size() : eol;
    }
    check("Hisset.bat's lines", echoes);
    s.expect(echoes.find("oyunun goruntusu degildir") != std::string::npos && echoes.find("Esc cikis") != std::string::npos,
             "Hisset.bat says it is a test rig and how to quit");
    std::string kurulum;
    s.expect(read_file(g_data_dir + "/../../../../docs/KURULUM.md", kurulum), "docs/KURULUM.md exists");
    const std::size_t k0 = kurulum.find("## 13. His laboratuvar");
    const std::size_t k1 = kurulum.find("## English summary", k0 == std::string::npos ? 0 : k0);
    s.expect(k0 != std::string::npos && k1 != std::string::npos, "KURULUM has the lab's section");
    if (k0 != std::string::npos && k1 != std::string::npos) {
        check("KURULUM section 13", kurulum.substr(k0, k1 - k0));
    }
}

// The brief's determinism check (`--trace feel`): the play-through twice gives byte-equal body traces.
void test_trace_determinism(Suite& s) {
    const std::string text = feel_text();
    std::string t1;
    std::string t2;
    feel_script::Playthrough a(true, nullptr, text, &t1);
    a.play();
    feel_script::Playthrough b(true, nullptr, text, &t2);
    b.play();
    s.expect(!t1.empty() && t1 == t2, "the same input stream twice: byte-equal traces (" + st::fmt_int(static_cast<std::int64_t>(t1.size())) + " bytes)");
    std::size_t lines = 0;
    for (const char ch : t1) lines += ch == '\n' ? 1u : 0u;
    s.expect(lines == static_cast<std::size_t>(a.lab().steps()), "one trace line per body step");
}

void test_committed_record(Suite& s) {
    if (g_data_dir.empty()) {
        s.expect(false, "--data is needed");
        return;
    }
    std::string text;
    s.expect(read_file(g_data_dir + "/feel_playthrough_A_replay.txt", text), "the committed play-through record exists");
    std::string regenerated;
    std::int32_t first_bad = -1;
    std::string why;
    s.expect(replay_text(text, regenerated, first_bad, why), "it replays (" + why + ")");
    s.expect(regenerated == text, "and is written again byte for byte");
    stdemo::FeelRecorder rec;
    feel_script::Playthrough play(true, &rec, feel_text());
    play.play();
    s.expect(rec.text(stdemo::lab_digest(play.lab())) == text, "it equals what the play-through records now");
    stdemo::FeelRecord r;
    stdemo::ReplayError err;
    stdemo::parse_feel_record(text, r, err);
    s.expect(r.marks.size() == 17u, "17 marks (one per section)");
    // a flipped input (the run of section 1 reversed) fails at the first mark after it, every mark
    // before it OK (as the garden's replay test)
    stdemo::FeelRecord flipped = r;
    std::size_t k = 0;
    for (std::size_t i = 0; i < flipped.runs.size(); ++i) {
        if (flipped.runs[i].in.move > 0.5f && flipped.runs[i].count >= 20) {
            k = i;
            break;
        }
    }
    flipped.runs[k].in.move = -flipped.runs[k].in.move;
    std::int32_t expected_first = -1;
    for (std::size_t i = 0; i < r.marks.size(); ++i) {
        if (r.marks[i].at > flipped.runs[k].first) {
            expected_first = static_cast<std::int32_t>(i);
            break;
        }
    }
    FeelLab l2;
    l2.init(stdemo::default_strip(), st::feel_defaults(), "");
    stdemo::FeelReplay rp;
    std::string w2;
    rp.begin(flipped, l2, 0.0f, w2);
    while (!rp.finished()) rp.step(l2, nullptr);
    s.expect(!rp.finish(l2) && rp.first_bad_mark() == expected_first && expected_first > 0,
             "a flipped input fails at the first mark after it, every mark before it OK (" + st::fmt_int(rp.first_bad_mark()) + " vs " +
                 st::fmt_int(expected_first) + ")");
}

void test_no_allocation_per_step(Suite& s) {
    FeelLab lab = make_lab(st::Vec2{32.9f, 0.54f});
    const LabFrameKeys none;
    lab.update(1.0f / 60.0f, mv(1.0f), none);
    const std::int64_t before = g_allocations;
    for (std::int32_t f = 0; f < 600; ++f) {
        LabInput in = mv(f < 300 ? 1.0f : -1.0f);
        in.jump_pressed = f % 50 == 10;
        in.jump_held = f % 50 >= 10 && f % 50 < 30;
        lab.update(1.0f / 60.0f, in, none);
    }
    const std::int64_t seen = g_allocations - before;
    s.expect(seen == 0, "no allocation per frame without a recorder (" + st::fmt_int(seen) + " seen)");
}

struct Test {
    const char* name;
    void (*fn)(Suite&);
};

}  // namespace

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
        {"strip_measures", test_strip_measures},
        {"strip_seamless", test_strip_seamless},
        {"probe_feel_json", test_probe_feel_json},
        {"update_loop", test_update_loop},
        {"stick_shaper", test_stick_shaper},
        {"takeoff_and_poses", test_takeoff_and_poses},
        {"pose_kinds", test_pose_kinds},
        {"coat_tail", test_coat_tail},
        {"rumble_page_mode", test_rumble_page_mode},
        {"camera", test_camera},
        {"presets_and_reload", test_presets_and_reload},
        {"return_to_start", test_return_to_start},
        {"measures", test_measures},
        {"gap_windows", test_gap_windows},
        {"record_round_trip", test_record_round_trip},
        {"record_corrupt", test_record_corrupt},
        {"ten_second_session", test_ten_second_session},
        {"no_teaching_text", test_no_teaching_text},
        {"committed_record", test_committed_record},
        {"trace_determinism", test_trace_determinism},
        {"no_allocation_per_step", test_no_allocation_per_step},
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
    out(std::string("feel lab ") + (s.fails == 0 ? "PASS" : "FAIL") + ": " + st::fmt_int(run) + " tests, " + st::fmt_int(s.checks) +
        " checks, " + st::fmt_int(s.fails) + " failures\n");
    return s.fails == 0 ? 0 : 1;
}
