// feel_script.cpp - the scripted play-through of the feel lab strip, phase A (see feel_script.h).
// Every section is a verb of ACTION 2.3 / A1 on zone 1 of the strip; the measures of the brief's
// "Records and measures" that exist in phase A are printed at the end.
#include "feel_script.h"

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <string>
#include <string_view>
#include <vector>

#include "Core/st_body.h"
#include "Core/st_feel.h"
#include "Core/st_str.h"

namespace feel_script {

namespace {

const float frame_dt = 1.0f / 60.0f;

stdemo::LabInput move_in(float move, bool walk = false) {
    stdemo::LabInput in;
    in.move = move;
    in.walk = walk;
    return in;
}

}  // namespace

std::string fixed(double v, std::int32_t decimals) {
    return st::fmt_fixed(v, decimals);
}

Playthrough::Playthrough(bool quiet, stdemo::FeelRecorder* recorder, std::string_view feel_text, std::string* trace)
    : quiet_(quiet), recorder_(recorder) {
    st::Feel feel = st::feel_defaults();
    st::FeelReport report;
    if (!st::parse_feel(feel_text, stdemo::lab_start_choices, feel, report)) {
        feel = st::feel_defaults();
    }
    lab_.set_strike_layer(false);   // phase A's play-through: the body alone (a format-1 record)
    lab_.init(stdemo::default_strip(), feel, feel_text);
    lab_.set_trace(trace);
    if (recorder_ != nullptr) {
        recorder_->begin(lab_, "script");
        lab_.set_recorder(recorder_, false);
    }
}

std::string Playthrough::now() const {
    return fixed(static_cast<double>(lab_.steps()) / 120.0, 2) + " s";
}

void Playthrough::line(std::string_view text) {
    out_ += std::string(text);
    out_ += "\n";
    if (!quiet_) {
        std::fwrite(text.data(), 1, text.size(), stdout);
        std::fputc('\n', stdout);
    }
}

void Playthrough::heading(std::string_view text, std::string_view mark) {
    ++section_;
    line("");
    line(std::string("== ") + std::string(text) + "   [mark " + std::string(mark) + "]");
    lab_.mark(mark);
    mark_names_.push_back(std::string(mark));
    mark_steps_.push_back(lab_.steps());
}

void Playthrough::report_events() {
    for (std::int32_t i = 0; i < lab_.event_count(); ++i) {
        const stdemo::LabEvent& e = lab_.event_at(i);
        if (e.e.kind == st::BodyEventKind::Footstep) {
            continue;
        }
        line("  " + fixed(static_cast<double>(e.step) / 120.0, 3) + " s  " + stdemo::lab_event_text(e));
    }
}

void Playthrough::frame(const stdemo::LabInput& in, std::int32_t preset) {
    stdemo::LabFrameKeys keys;
    keys.preset = preset;
    const std::uint32_t before = lab_.steps();
    lab_.update(frame_dt, in, keys);
    report_events();
    if (tracking_ && y() > track_top_) {
        track_top_ = y();
        track_top_step_ = lab_.steps() - track_s0_;
    }
    // the route (one point per body step is not visible from here: one per frame, with its last step)
    if (lab_.steps() != before) {
        RoutePoint p;
        p.step = lab_.steps();
        p.x = x();
        p.y = y();
        p.phase = static_cast<std::int32_t>(lab_.body().phase);
        p.section = section_;
        route_.push_back(p);
    }
}

void Playthrough::track() {
    tracking_ = true;
    track_ground_ = y();
    track_top_ = y();
    track_s0_ = lab_.steps();
    track_top_step_ = 0;
}

void Playthrough::idle(float seconds) {
    hold(stdemo::LabInput(), seconds);
}

void Playthrough::hold(const stdemo::LabInput& in, float seconds) {
    const std::int32_t frames = static_cast<std::int32_t>(std::lround(static_cast<double>(seconds) * 60.0));
    for (std::int32_t i = 0; i < frames; ++i) {
        frame(in);
    }
}

void Playthrough::wait_grounded(float max_seconds) {
    const std::int32_t frames = static_cast<std::int32_t>(std::lround(static_cast<double>(max_seconds) * 60.0));
    for (std::int32_t i = 0; i < frames && !grounded(); ++i) {
        frame(stdemo::LabInput());
    }
}

void Playthrough::stop_and_settle() {
    for (std::int32_t i = 0; i < 120 && (!grounded() || std::fabs(lab_.body().vel.x) > 0.001f || lab_.body().recovery_left > 0); ++i) {
        frame(stdemo::LabInput());
    }
    idle(0.1f);   // 12 steps on the ground: a safe foothold (A14.2) where the ground is safe
}

// Walks or runs to x (feet) and stops there (a run overshoots by its stop skid; it walks back).
bool Playthrough::go_to(float target, bool walk) {
    for (std::int32_t pass = 0; pass < 3; ++pass) {
        const float dir = target > x() ? 1.0f : -1.0f;
        std::int32_t guard = 0;
        while ((target - x()) * dir > 0.02f && guard < 900) {
            const float left = std::fabs(target - x());
            const bool slow = walk || left < 0.6f;
            frame(move_in(dir, slow));
            ++guard;
        }
        stop_and_settle();
        if (std::fabs(target - x()) <= 0.12f) {
            return true;
        }
    }
    return false;
}

// Runs (keeps running) until the feet pass x; returns false if she stopped or left the ground.
bool Playthrough::run_until(float target, float dir) {
    std::int32_t guard = 0;
    while ((target - x()) * dir > 0.0f && guard < 900) {
        frame(move_in(dir));
        ++guard;
        if (!grounded()) {
            return false;
        }
    }
    return guard < 900;
}

// Presses jump this frame and holds it for hold_seconds (the stick at `move`), then lets go.
void Playthrough::jump(float hold_seconds, float move) {
    stdemo::LabInput in = move_in(move);
    in.jump_pressed = true;
    in.jump_held = true;
    frame(in);
    in.jump_pressed = false;
    const std::int32_t frames = static_cast<std::int32_t>(std::lround(static_cast<double>(hold_seconds) * 60.0)) - 1;
    for (std::int32_t i = 0; i < frames; ++i) {
        frame(in);
    }
}

std::int32_t Playthrough::play() {
    const st::FeelBody& p0 = lab_.numbers();
    line("Sunturn - the feel lab strip (his laboratuvari), phase A: the scripted play-through of zone 1");
    line("driven only through stdemo::LabInput at 60 frames per second (2 body steps a frame); times are");
    line("lab time (steps of 1/120 s); positions are her feet in metres (scene x, y). Numbers: the lab's");
    line("starting blind choices " + lab_.preset() + " = feel.json's base values (run " + fixed(static_cast<double>(p0.run_speed), 2) + " m/s, running jump apex " +
         fixed(static_cast<double>(p0.jump_apex_run), 2) + " m at step " + st::fmt_int(p0.jump_apex_steps) + ").");

    // ---------------------------------------------------------------------------------------------
    heading("0. start: feet at x 27.40 on floor A (y 0.00)", "sec0_start");
    idle(0.5f);

    // ---------------------------------------------------------------------------------------------
    heading("1. run, stop, turn, walk (2.3)", "sec1_run_stop_turn");
    {
        std::int32_t frames = 0;
        while (std::fabs(lab_.body().vel.x) < p0.run_speed - 0.001f && frames < 60) {
            frame(move_in(1.0f));
            ++frames;
        }
        line("  0 -> " + fixed(static_cast<double>(lab_.body().vel.x), 2) + " m/s in " + st::fmt_int(frames * 2) +
             " steps (2.3: 11 +- 1; counted in whole frames of 2 steps)");
        hold(move_in(1.0f), 0.2f);
        const float x0 = x();
        const std::uint32_t s0 = lab_.steps();
        std::int32_t guard = 0;
        while (std::fabs(lab_.body().vel.x) > 0.0f && guard < 60) {
            frame(stdemo::LabInput());
            ++guard;
        }
        line("  stop from " + fixed(static_cast<double>(p0.run_speed), 2) + " m/s: " + st::fmt_int(static_cast<std::int64_t>(lab_.steps() - s0)) +
             " steps, skid " + fixed(static_cast<double>(x() - x0), 3) + " m (2.3: 9 +- 1, 0.10 +- 0.02)");
        hold(move_in(-1.0f), 0.35f);
        hold(move_in(1.0f), 0.3f);   // the turn: input against her velocity (the turn skid pose)
        stop_and_settle();
        const float wx = x();
        hold(move_in(1.0f, true), 0.5f);
        line("  walk (Left Shift): " + fixed(static_cast<double>(lab_.body().vel.x), 2) + " m/s, " +
             fixed(static_cast<double>(x() - wx), 2) + " m in 0.5 s");
        stop_and_settle();
    }

    // ---------------------------------------------------------------------------------------------
    heading("2. jumps on the floor: a tap, a standing jump, the standstill assist, held down (A1.4, A1.6)", "sec2_jumps");
    {
        go_to(28.0f, true);
        track();
        jump(1.0f / 60.0f, 0.0f);   // a tap: released after 2 steps; the cut acts from step 4 (A1.4, pass J)
        wait_grounded(2.0f);
        line("  tap: apex " + fixed(static_cast<double>(track_top_ - track_ground_), 3) + " m (A1.4: minimum 0.40 +- 0.02)");
        stop_and_settle();
        track();
        jump(0.6f, 0.0f);
        wait_grounded(2.0f);
        line("  standing jump held: apex " + fixed(static_cast<double>(track_top_ - track_ground_), 3) + " m (2.3: 0.90 +- 0.01)");
        stop_and_settle();
        go_to(27.6f, true);
        stdemo::LabInput in = move_in(1.0f);
        in.jump_pressed = true;
        in.jump_held = true;
        frame(in);
        line("  standstill assist: a standing jump with the stick held leaves at vx " +
             fixed(static_cast<double>(lab_.body().vel.x), 2) + " m/s (2.3: 3.3)");
        in.jump_pressed = false;
        while (!grounded()) {
            frame(in);
        }
        stop_and_settle();
        // A1.6: held down on the ground never brakes: her velocity is kept 16 steps after down is taken.
        go_to(27.2f, true);
        hold(move_in(1.0f), 0.3f);
        stdemo::LabInput down;
        down.down = true;
        std::int32_t kept = 0;
        const float v0 = lab_.body().vel.x;
        for (std::int32_t i = 0; i < 20; ++i) {
            frame(down);
            if (std::fabs(lab_.body().vel.x - v0) < 1.0e-4f) {
                kept = (i + 1) * 2;
            }
        }
        line("  held down (S, no direction) at " + fixed(static_cast<double>(v0), 2) + " m/s: speed kept for " + st::fmt_int(kept) +
             " steps (A1.6: 16; counted in frames of 2 steps)");
        stop_and_settle();
    }

    // ---------------------------------------------------------------------------------------------
    // pass J: a held standing jump (0.90 m) now clears the 0.6 m wall; a tap (0.40 m, 0.20 m under the lip)
    // is what mantles it, so the mark still proves "onto the wall by a mantle"
    heading("3. the 0.6 m wall (a tap toward it mantles it; a held standing jump clears it) and the garden steps (3 x 0.18 m)",
            "sec3_wall_steps");
    {
        go_to(30.30f, true);
        stdemo::LabInput in = move_in(1.0f);
        in.jump_pressed = true;
        in.jump_held = true;
        frame(in);
        in.jump_pressed = false;
        in.jump_held = false;
        for (std::int32_t i = 0; i < 90 && !grounded(); ++i) {
            frame(in);
        }
        line("  on the wall top: feet y " + fixed(static_cast<double>(y()), 2));
        stop_and_settle();
        go_to(33.0f, true);
        line("  walked down onto floor A and up the steps: feet x " + fixed(static_cast<double>(x()), 2) + " y " +
             fixed(static_cast<double>(y()), 2) + " (the terrace is 0.54)");
    }

    // ---------------------------------------------------------------------------------------------
    heading("4. the 1.2 m ledge: a running jump from the terrace misses it by 0.10 m and mantles (2.3)", "sec4_ledge_mantle");
    {
        go_to(32.8f, true);
        run_until(33.25f, 1.0f);
        jump(0.5f, 1.0f);
        for (std::int32_t i = 0; i < 90 && !grounded(); ++i) {
            frame(move_in(1.0f));
        }
        line("  on platform P: feet y " + fixed(static_cast<double>(y()), 2));
        stop_and_settle();
    }

    // ---------------------------------------------------------------------------------------------
    heading("5. walking off P into the first gap (1.9 m): a 2.2 m drop at walking speed (a fall into the gap)", "sec5_gap_fall");
    {
        go_to(35.3f, true);
        for (std::int32_t i = 0; i < 180 && (grounded() ? x() < 36.2f : true); ++i) {
            frame(move_in(1.0f, true));
            if (grounded() && y() < -0.4f) {
                break;
            }
        }
        stop_and_settle();
        line("  on the lower path: feet x " + fixed(static_cast<double>(x()), 2) + " y " + fixed(static_cast<double>(y()), 2));
    }

    // ---------------------------------------------------------------------------------------------
    heading("6. under platform R: a head bump (ceiling grace) and a corner correction (2.3)", "sec6_ceiling");
    {
        go_to(41.6f, true);
        jump(0.4f, 0.0f);
        wait_grounded(1.5f);
        stop_and_settle();
        go_to(42.33f, true);
        jump(0.5f, 0.0f);
        wait_grounded(1.5f);
        stop_and_settle();
    }

    // ---------------------------------------------------------------------------------------------
    heading("7. E: back to the start; the second pass runs it: over the wall, up the steps, the ledge", "sec7_second_pass");
    {
        stdemo::LabInput e;
        e.hands_pressed = true;
        e.hands_held = true;
        frame(e);
        idle(0.3f);
        line("  back at x " + fixed(static_cast<double>(x()), 2) + " y " + fixed(static_cast<double>(y()), 2));
        run_until(29.6f, 1.0f);
        jump(0.45f, 1.0f);
        for (std::int32_t i = 0; i < 90 && !grounded(); ++i) {
            frame(move_in(1.0f));
        }
        run_until(33.3f, 1.0f);   // up the steps at a run, onto the terrace
        jump(0.5f, 1.0f);
        for (std::int32_t i = 0; i < 90 && !grounded(); ++i) {
            frame(move_in(1.0f));
        }
        stop_and_settle();
        line("  on platform P again: feet x " + fixed(static_cast<double>(x()), 2) + " y " + fixed(static_cast<double>(y()), 2));
    }

    // ---------------------------------------------------------------------------------------------
    heading("8. the two gaps: a running jump from P over the first (1.9 m) lands on F; a run-up on F and a jump at its lip "
            "over the reach (2.3 m) lands on R", "sec8_gap_jump");
    {
        go_to(34.3f, true);
        run_until(35.5f, 1.0f);
        float x0 = x();
        jump(0.5f, 1.0f);
        for (std::int32_t i = 0; i < 120 && !grounded(); ++i) {
            frame(move_in(1.0f));
        }
        line("  first gap: took off at x " + fixed(static_cast<double>(x0), 2) + ", stands at x " + fixed(static_cast<double>(x()), 2) +
             " y " + fixed(static_cast<double>(y()), 2) + " (F is x 37.5 - 38.9 at y 1.74)");
        stop_and_settle();
        go_to(37.7f, true);
        run_until(38.8f, 1.0f);
        x0 = x();
        jump(0.5f, 1.0f);
        for (std::int32_t i = 0; i < 120 && !grounded(); ++i) {
            frame(move_in(1.0f));
        }
        line("  the reach: took off at x " + fixed(static_cast<double>(x0), 2) + ", stands at x " + fixed(static_cast<double>(x()), 2) +
             " y " + fixed(static_cast<double>(y()), 2) + " (R is x 41.2 - 42.2 at y 1.74)");
        stop_and_settle();
    }

    // ---------------------------------------------------------------------------------------------
    heading("9. off R's far edge at a run, the stick held forward: the 2.2 m drop becomes a roll", "sec9_drop_roll");
    {
        go_to(41.3f, true);
        for (std::int32_t i = 0; i < 240; ++i) {
            frame(move_in(1.0f));
            if (lab_.body().phase == st::BodyPhase::Roll || (grounded() && y() < -0.4f && lab_.body().recovery_left == 0)) {
                break;
            }
        }
        for (std::int32_t i = 0; i < 40 && lab_.body().phase == st::BodyPhase::Roll; ++i) {
            frame(move_in(1.0f));
        }
        stop_and_settle();
        line("  after the roll: feet x " + fixed(static_cast<double>(x()), 2) + " y " + fixed(static_cast<double>(y()), 2));
    }

    // ---------------------------------------------------------------------------------------------
    // pass J: a held standing jump (0.90 m) now clears the 0.6 m block; a tap toward it mantles it
    heading("10. the step block S: a tap toward it mantles 0.6 m; the mantle cancelled by a jump from step 24", "sec10_mantle_cancel");
    {
        go_to(45.50f, true);
        stdemo::LabInput in = move_in(1.0f);
        in.jump_pressed = true;
        in.jump_held = true;
        frame(in);
        in.jump_pressed = false;
        in.jump_held = false;
        for (std::int32_t i = 0; i < 30 && lab_.body().phase != st::BodyPhase::Mantle; ++i) {
            frame(in);
        }
        while (lab_.body().phase == st::BodyPhase::Mantle && lab_.body().phase_steps < 24) {
            frame(move_in(1.0f));
        }
        if (lab_.body().phase == st::BodyPhase::Mantle) {
            // from mantle step 24 a jump cancels it (2.3); pass J: straight up (no stick), since a 0.90 m jump
            // with the stick held now carries her on to block H's wall
            jump(0.3f, 0.0f);
        }
        wait_grounded(2.0f);
        stop_and_settle();
        line("  stands at x " + fixed(static_cast<double>(x()), 2) + " y " + fixed(static_cast<double>(y()), 2) + " (S is x 45.8 - 47.0 at y 0.14)");
    }

    // ---------------------------------------------------------------------------------------------
    // pass J: a running jump (1.10 m) now clears the 1.0 m block; a standing jump (0.90 m, 0.10 m under the lip,
    // the standstill assist carrying her to the wall) mantles it
    heading("11. block H: a standing jump from S mantles 1.0 m; the 1.6 m drop at walking speed is hard (no roll)", "sec11_drop_hard");
    {
        go_to(46.40f, true);
        jump(0.4f, 1.0f);
        for (std::int32_t i = 0; i < 90 && !grounded(); ++i) {
            frame(move_in(1.0f));
        }
        stop_and_settle();
        line("  on H: feet x " + fixed(static_cast<double>(x()), 2) + " y " + fixed(static_cast<double>(y()), 2));
        for (std::int32_t i = 0; i < 240 && !(grounded() && y() < -0.4f); ++i) {
            frame(move_in(1.0f, true));
        }
        stop_and_settle();
        line("  feet x " + fixed(static_cast<double>(x()), 2) + " y " + fixed(static_cast<double>(y()), 2));
    }

    // ---------------------------------------------------------------------------------------------
    heading("12. the void: walking into the dark channel cuts back to the safe foothold (A14.2)", "sec12_void_cut");
    {
        go_to(50.8f, true);
        idle(0.2f);
        std::uint32_t cut_at = 0;
        std::uint32_t back_at = 0;
        for (std::int32_t i = 0; i < 240; ++i) {
            frame(move_in(1.0f, true));
            for (std::int32_t k = 0; k < lab_.event_count(); ++k) {
                if (lab_.event_at(k).e.kind == st::BodyEventKind::VoidCut && cut_at == 0) cut_at = lab_.event_at(k).step;
                if (lab_.event_at(k).e.kind == st::BodyEventKind::Respawned) back_at = lab_.event_at(k).step;
            }
            if (back_at != 0) break;
        }
        stop_and_settle();
        line("  cut back in " + st::fmt_int(static_cast<std::int64_t>(back_at - cut_at)) +
             " steps (A14.2: <= 60) to the last safe foothold: stands at x " + fixed(static_cast<double>(x()), 2) + " y " +
             fixed(static_cast<double>(y()), 2));
    }

    // ---------------------------------------------------------------------------------------------
    heading("13. over the void with a coyote jump: running off the edge, jump 8 steps later (2.3)", "sec13_coyote");
    {
        go_to(50.5f, true);
        for (std::int32_t i = 0; i < 120 && grounded(); ++i) {
            frame(move_in(1.0f));
        }
        hold(move_in(1.0f), 3.0f / 60.0f);   // 4 more steps in the air (coyote time is 14)
        jump(0.4f, 1.0f);
        wait_grounded(2.0f);
        stop_and_settle();
        line("  across: feet x " + fixed(static_cast<double>(x()), 2) + " y " + fixed(static_cast<double>(y()), 2));
    }

    // ---------------------------------------------------------------------------------------------
    heading("14. the jump buffer: pressed again just before landing, the jump fires on landing (2.3)", "sec14_buffer");
    {
        go_to(53.6f, true);
        run_until(54.6f, 1.0f);
        jump(0.4f, 1.0f);
        const float ground = -0.46f;
        for (std::int32_t i = 0; i < 120; ++i) {
            if (!grounded() && lab_.body().vel.y < 0.0f && y() < ground + 0.30f) {
                break;
            }
            frame(move_in(1.0f));
        }
        jump(0.4f, 1.0f);   // in the air: buffered (13 steps), fires on the landing step
        wait_grounded(2.0f);
        stop_and_settle();
        // A1.4 as decided (2026-11-27): a RUNNING tap also stays at the minimum jump.
        go_to(54.8f, true);
        run_until(56.0f, 1.0f);
        track();
        jump(1.0f / 60.0f, 1.0f);   // released after 2 steps; the cut acts from step 4 (pass J)
        while (!grounded()) {
            frame(move_in(1.0f));
        }
        line("  running tap at " + fixed(static_cast<double>(lab_.body().vel.x), 2) + " m/s: apex " +
             fixed(static_cast<double>(track_top_ - track_ground_), 3) + " m (A1.4: minimum 0.40 +- 0.02)");
        stop_and_settle();
    }

    // ---------------------------------------------------------------------------------------------
    heading("15. the two blind choices (keys 1-2 run-up, 3-5 jump length; never named on screen)", "sec15_choices");
    {
        // key 2 then 1: the run-up alone changes; then 3, 5, 4: the length alone changes.
        const std::int32_t order[5] = {2, 1, 3, 5, 4};
        float start_x = 57.6f;
        for (std::int32_t k = 0; k < 5; ++k) {
            go_to(start_x, true);
            frame(stdemo::LabInput(), order[k]);
            const st::FeelBody& pb = lab_.numbers();
            std::int32_t steps = 0;
            while (std::fabs(lab_.body().vel.x) < pb.run_speed - 0.001f && steps < 60) {
                frame(move_in(1.0f));
                ++steps;
            }
            hold(move_in(1.0f), 0.2f);
            const float x0 = x();
            track();
            // pass J: held 0.34 s (40 steps): through the slowest rise (key 5, apex on step 38) and released before
            // the quickest landing (key 3, 52 steps of air), so the landing x is the jump's own (0.6 s ran on)
            jump(0.34f, 1.0f);
            while (!grounded()) {
                frame(move_in(1.0f));
            }
            const float land_x = lab_.body().pos.x;
            const float top = track_top_ - track_ground_;
            const std::uint32_t top_step = track_top_step_;
            line("  key " + st::fmt_int(order[k]) + " (choices now " + lab_.preset() + "): run-up to " +
                 fixed(static_cast<double>(pb.run_speed), 1) + " m/s in " + st::fmt_int(steps * 2) + " steps (accel time " +
                 fixed(static_cast<double>(pb.run_accel_time), 2) + " s); jump length " + fixed(static_cast<double>(land_x - x0), 2) +
                 " m, apex " + fixed(static_cast<double>(top), 2) + " m at step " + st::fmt_int(static_cast<std::int64_t>(top_step)) +
                 " (+-1: sampled every frame of 2 steps)");
            stop_and_settle();
            start_x += 4.2f;
        }
    }

    // ---------------------------------------------------------------------------------------------
    heading("16. the end: she walks on into zone 2 (white set dressing only: phases B-D)", "sec16_end");
    hold(move_in(1.0f, true), 1.0f);
    stop_and_settle();

    line("");
    std::string m;
    stdemo::append_measures(m, lab_.measures());
    std::vector<std::string_view> lines;
    st::split(m, '\n', lines);
    for (std::string_view l : lines) {
        if (!l.empty()) {
            line(l);
        }
    }
    const stdemo::LabMeasures& r = lab_.measures();
    const bool all = r.jumps > 0 && r.coyote_jumps > 0 && r.landings[0] > 0 && r.landings[1] > 0 && r.landings[2] > 0 &&
                     r.mantles >= 3 && r.mantle_cancels > 0 && r.rolls > 0 && r.head_bumps > 0 && r.corner_corrections > 0 &&
                     r.turn_skids > 0 && r.void_cuts > 0 && r.gap_falls == 1 && r.gap_crossings >= 1 && r.returns == 1 &&
                     r.retunes == 5 && r.max_takeoff_latency >= 0 && r.max_takeoff_latency <= 1;
    line(std::string("every phase A verb seen: ") + (all ? "yes" : "NO"));
    line("lab digest at the end: " + stdemo::replay_hex(stdemo::lab_digest(lab_)) + " (exact " +
         stdemo::replay_hex(stdemo::lab_exact_digest(lab_)) + ")");
    return all ? 0 : 1;
}

}  // namespace feel_script
