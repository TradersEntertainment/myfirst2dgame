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
        if (e.e.kind == st::BodyEventKind::TookOff && e.e.detail == static_cast<std::uint8_t>(st::TakeoffKind::DoubleJump)) {
            ++double_jumps_;
        }
        if (e.e.kind == st::BodyEventKind::Dashed) {
            ++dashes_;
            air_dashes_ += e.e.detail == 1 ? 1 : 0;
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

void Playthrough::tap(float move) {
    stdemo::LabInput in = move_in(move);
    in.jump_pressed = true;   // the lab latches the press; the key is up again before the frame ends
    frame(in);
}

void Playthrough::land_on(float x0, float x1) {
    const float mid = 0.5f * (x0 + x1);
    for (std::int32_t i = 0; i < 120 && !grounded(); ++i) {
        const float vx = lab_.body().vel.x;
        float move = 0.0f;
        if (x() < x0 + 0.25f) {
            move = 1.0f;
        } else if (x() > x1 - 0.25f) {
            move = -1.0f;
        } else if ((x() - mid) * vx > 0.0f && std::fabs(vx) > 0.5f) {
            move = vx > 0.0f ? -1.0f : 1.0f;   // past the middle and still moving away from it: brake
        }
        frame(move_in(move));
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
    // The rework of 2026-12-01 (REWORK_2026_12.md section 4, rulings 1, 6, 8) re-authored this play for its numbers
    // on today's strip (default_strip(): the v1.0 chasms): a tap is 0.9 m and clears the 0.6 m blocks, so the mantles
    // are short hops at the 1.2 m ledge and at block H; a drop is hard only deeper than 2.5 m below the ground she left
    // (no drop on this strip is: the roll and the hard landing are shown in the chapters' storeys and by the tests'
    // own strips); the double jump and the dash have a section of their own.
    heading("0. start: feet at x 27.40 on floor A (y 0.00)", "sec0_start");
    idle(0.5f);

    // ---------------------------------------------------------------------------------------------
    heading("1. run, stop, turn, walk (the rework's section 4)", "sec1_run_stop_turn");
    {
        std::int32_t frames = 0;
        while (std::fabs(lab_.body().vel.x) < p0.run_speed - 0.001f && frames < 60) {
            frame(move_in(1.0f));
            ++frames;
        }
        line("  0 -> " + fixed(static_cast<double>(lab_.body().vel.x), 2) + " m/s in " + st::fmt_int(frames * 2) +
             " steps (section 4: 4-5 steps; counted here in whole frames of 2 steps)");
        hold(move_in(1.0f), 0.2f);
        const float x0 = x();
        const std::uint32_t s0 = lab_.steps();
        std::int32_t guard = 0;
        while (std::fabs(lab_.body().vel.x) > 0.0f && guard < 60) {
            frame(stdemo::LabInput());
            ++guard;
        }
        line("  stop from " + fixed(static_cast<double>(p0.run_speed), 2) + " m/s: " + st::fmt_int(static_cast<std::int64_t>(lab_.steps() - s0)) +
             " steps, skid " + fixed(static_cast<double>(x() - x0), 3) + " m (section 4: at most 4 steps and 0.05 m)");
        hold(move_in(-1.0f), 0.35f);
        // the turn at full speed: input against her velocity (the skid pose shows only at full speed)
        const std::uint32_t t0 = lab_.steps();
        std::int32_t turn_frames = 0;
        while (lab_.body().vel.x < p0.run_speed - 0.001f && turn_frames < 18) {
            frame(move_in(1.0f));
            ++turn_frames;
        }
        line("  the turn at full speed: -" + fixed(static_cast<double>(p0.run_speed), 2) + " -> +" + fixed(static_cast<double>(lab_.body().vel.x), 2) +
             " m/s in " + st::fmt_int(static_cast<std::int64_t>(lab_.steps() - t0)) + " steps (section 4: at most 6; whole frames of 2 steps)");
        hold(move_in(1.0f), 0.3f - static_cast<float>(turn_frames) / 60.0f);
        stop_and_settle();
        const float wx = x();
        hold(move_in(1.0f, true), 0.5f);
        line("  walk (the pad's right trigger; the keyboard's Shift is the dash now): " + fixed(static_cast<double>(lab_.body().vel.x), 2) +
             " m/s, " + fixed(static_cast<double>(x() - wx), 2) + " m in 0.5 s");
        stop_and_settle();
    }

    // ---------------------------------------------------------------------------------------------
    heading("2. jumps on the floor: a tap, a held jump, the standstill assist, held down (section 4, A1.6)", "sec2_jumps");
    {
        go_to(28.0f, true);
        track();
        tap(0.0f);
        wait_grounded(2.0f);
        line("  tap (pressed and released inside one frame): apex " + fixed(static_cast<double>(track_top_ - track_ground_), 3) +
             " m (section 4: a tap ~ 0.9 m)");
        stop_and_settle();
        track();
        jump(0.6f, 0.0f);
        wait_grounded(2.0f);
        line("  a held standing jump: apex " + fixed(static_cast<double>(track_top_ - track_ground_), 3) + " m (section 4: a full hold ~ 2.4 m)");
        stop_and_settle();
        go_to(27.6f, true);
        tap(1.0f);
        line("  standstill assist: a standing jump with the stick held leaves at " + fixed(static_cast<double>(lab_.body().takeoff_speed), 2) +
             " m/s (2.3: " + fixed(static_cast<double>(p0.standstill_assist_speed), 1) + "; the stick let go at once, she drifts down)");
        wait_grounded(2.0f);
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
    // the rework: a tap (0.9 m) clears the 0.6 m wall; the old 0.40 m tap mantled it
    heading("3. the 0.6 m wall (a tap toward it clears it) and the garden steps (3 x 0.18 m)", "sec3_wall_steps");
    {
        go_to(30.30f, true);
        tap(1.0f);
        for (std::int32_t i = 0; i < 90 && !grounded(); ++i) {
            frame(move_in(1.0f));
        }
        stop_and_settle();
        line("  over the wall: feet x " + fixed(static_cast<double>(x()), 2) + " y " + fixed(static_cast<double>(y()), 2));
        go_to(33.0f, true);
        line("  walked up the steps: feet x " + fixed(static_cast<double>(x()), 2) + " y " +
             fixed(static_cast<double>(y()), 2) + " (the terrace is 0.54)");
    }

    // ---------------------------------------------------------------------------------------------
    // the rework: a running jump (2.4 m) clears P; a hop (the press held one frame: about 1.0 m) peaks 0.2 m under its lip
    heading("4. the 1.2 m ledge: a hop from the terrace comes up short of it and mantles (2.3)", "sec4_ledge_mantle");
    {
        go_to(33.55f, true);
        jump(1.0f / 60.0f, 1.0f);
        float rose = y();
        for (std::int32_t i = 0; i < 60 && lab_.body().phase == st::BodyPhase::Airborne; ++i) {
            rose = st::max_of(rose, y());
            frame(move_in(1.0f));
        }
        rose = st::max_of(rose, y());
        const bool mantled = lab_.body().phase == st::BodyPhase::Mantle;
        for (std::int32_t i = 0; i < 90 && !grounded(); ++i) {
            frame(move_in(1.0f));
        }
        line("  the hop's feet rose to " + fixed(static_cast<double>(rose), 2) + " under P's lip at 1.74: " + (mantled ? "a mantle" : "NO mantle") +
             "; on platform P: feet y " + fixed(static_cast<double>(y()), 2));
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
        line("  on the lower path: feet x " + fixed(static_cast<double>(x()), 2) + " y " + fixed(static_cast<double>(y()), 2) + ", the landing " +
             std::string(st::landing_class_name(lab_.body().last_landing)) + " at " + fixed(static_cast<double>(lab_.body().last_landing_speed), 2) +
             " m/s (2.2 m: a drop is hard only deeper than " + fixed(static_cast<double>(p0.hard_landing_drop), 1) + " m)");
        stop_and_settle();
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
    heading("7. E: back to the start; the second pass runs it: a short jump over the wall, up the steps, a jump onto P", "sec7_second_pass");
    {
        stdemo::LabInput e;
        e.hands_pressed = true;
        e.hands_held = true;
        frame(e);
        idle(0.3f);
        line("  back at x " + fixed(static_cast<double>(x()), 2) + " y " + fixed(static_cast<double>(y()), 2));
        run_until(29.6f, 1.0f);
        jump(0.1f, 1.0f);   // a short jump at a run clears the wall and comes down on floor A before the steps
        for (std::int32_t i = 0; i < 90 && !grounded(); ++i) {
            frame(move_in(1.0f));
        }
        line("  over the wall: feet x " + fixed(static_cast<double>(x()), 2) + " y " + fixed(static_cast<double>(y()), 2));
        run_until(33.0f, 1.0f);   // up the steps at a run, onto the terrace
        jump(0.3f, 1.0f);
        land_on(34.0f, 35.6f);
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
        land_on(37.5f, 38.9f);
        line("  first gap: took off at x " + fixed(static_cast<double>(x0), 2) + ", stands at x " + fixed(static_cast<double>(x()), 2) +
             " y " + fixed(static_cast<double>(y()), 2) + " (F is x 37.5 - 38.9 at y 1.74)");
        stop_and_settle();
        go_to(37.7f, true);
        run_until(38.8f, 1.0f);
        x0 = x();
        jump(0.5f, 1.0f);
        land_on(41.2f, 42.2f);
        line("  the reach: took off at x " + fixed(static_cast<double>(x0), 2) + ", stands at x " + fixed(static_cast<double>(x()), 2) +
             " y " + fixed(static_cast<double>(y()), 2) + " (R is x 41.2 - 42.2 at y 1.74)");
        stop_and_settle();
    }

    // ---------------------------------------------------------------------------------------------
    // the rework: the speed alone no longer makes a landing hard (a fall reaches 15 m/s after 1.05 m); the depth below
    // the ground she left does (hard_landing_drop 2.5 m, deeper than her own 2.4 m jump), so this 2.2 m drop is light
    heading("9. off R's far edge at a run: the 2.2 m drop lands light (hard only deeper than 2.5 m below the ground she left)",
            "sec9_drop_light");
    {
        go_to(41.3f, true);
        for (std::int32_t i = 0; i < 240; ++i) {
            frame(move_in(1.0f));
            if (grounded() && y() < -0.4f) {
                break;
            }
        }
        line("  landed " + std::string(st::landing_class_name(lab_.body().last_landing)) + " at " +
             fixed(static_cast<double>(lab_.body().last_landing_speed), 2) + " m/s, feet x " + fixed(static_cast<double>(x()), 2) + " y " +
             fixed(static_cast<double>(y()), 2) + "; she runs on");
        hold(move_in(1.0f), 0.1f);
        stop_and_settle();
    }

    // ---------------------------------------------------------------------------------------------
    heading("10. the step block S, then block H: a tap from S toward H mantles 1.0 m; the mantle cancelled by a jump from step 8",
            "sec10_mantle_cancel");
    {
        go_to(45.40f, true);
        tap(1.0f);   // a tap clears the 0.6 m block S
        for (std::int32_t i = 0; i < 90 && !grounded(); ++i) {
            frame(move_in(1.0f));
        }
        stop_and_settle();
        line("  onto S with a tap: feet x " + fixed(static_cast<double>(x()), 2) + " y " + fixed(static_cast<double>(y()), 2));
        go_to(46.40f, true);
        // a tap (0.9 m) peaks 0.10 m under H's lip: deeper than the ledge pop (0.06 m), inside the mantle's 0.30 m
        tap(1.0f);
        for (std::int32_t i = 0; i < 30 && lab_.body().phase != st::BodyPhase::Mantle; ++i) {
            frame(move_in(1.0f));
        }
        while (lab_.body().phase == st::BodyPhase::Mantle && lab_.body().phase_steps < p0.mantle_cancel_steps) {
            frame(move_in(1.0f));
        }
        if (lab_.body().phase == st::BodyPhase::Mantle) {
            // from mantle step 8 a jump cancels it (the rework's mantle_cancel_steps); straight up, no stick
            jump(0.3f, 0.0f);
        }
        wait_grounded(2.0f);
        stop_and_settle();
        line("  after the cancel: stands at x " + fixed(static_cast<double>(x()), 2) + " y " + fixed(static_cast<double>(y()), 2));
    }

    // ---------------------------------------------------------------------------------------------
    heading("11. block H: a tap from S mantles 1.0 m; the 1.6 m drop at walking speed lands light", "sec11_mantle_drop");
    {
        go_to(46.40f, true);
        tap(1.0f);
        for (std::int32_t i = 0; i < 90 && !grounded(); ++i) {
            frame(move_in(1.0f));
        }
        stop_and_settle();
        line("  on H: feet x " + fixed(static_cast<double>(x()), 2) + " y " + fixed(static_cast<double>(y()), 2));
        for (std::int32_t i = 0; i < 240 && !(grounded() && y() < -0.4f); ++i) {
            frame(move_in(1.0f, true));
        }
        line("  off H: feet x " + fixed(static_cast<double>(x()), 2) + " y " + fixed(static_cast<double>(y()), 2) + ", the landing " +
             std::string(st::landing_class_name(lab_.body().last_landing)));
        stop_and_settle();
    }

    // ---------------------------------------------------------------------------------------------
    heading("12. the void: walking into the dark chasm (2.6 m) cuts back to the safe foothold (A14.2)", "sec12_void_cut");
    {
        go_to(49.2f, true);
        idle(0.2f);
        std::uint32_t cut_at = 0;
        std::uint32_t back_at = 0;
        bool cut = false;
        for (std::int32_t i = 0; i < 240; ++i) {
            frame(move_in(1.0f, true));
            for (std::int32_t k = 0; k < lab_.event_count(); ++k) {
                if (lab_.event_at(k).e.kind == st::BodyEventKind::VoidCut && !cut) {
                    cut_at = lab_.event_at(k).step;
                    cut = true;
                }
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
    heading("13. over the chasm with a coyote jump: running off the edge, jump 8 steps later (2.3; coyote time 13)", "sec13_coyote");
    {
        go_to(48.6f, true);
        for (std::int32_t i = 0; i < 120 && grounded(); ++i) {
            frame(move_in(1.0f));
        }
        hold(move_in(1.0f), 3.0f / 60.0f);   // 6 more steps in the air (coyote time is 13)
        jump(0.4f, 1.0f);
        wait_grounded(2.0f);
        stop_and_settle();
        line("  across: feet x " + fixed(static_cast<double>(x()), 2) + " y " + fixed(static_cast<double>(y()), 2) + " (the chasm is x 49.8 - 52.4)");
    }

    // ---------------------------------------------------------------------------------------------
    heading("14. the jump buffer: pressed again just before landing, the jump fires on landing (2.3; ruling 8)", "sec14_buffer");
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
        // ruling 8: her air jump unspent, a press this near the ground (under 0.35 m) is a buffered ground jump, not
        // the double jump; it fires on the landing step
        const float pressed_at = y() - ground;
        jump(0.4f, 1.0f);
        line("  pressed " + fixed(static_cast<double>(pressed_at), 2) + " m above the ground (ruling 8: under " +
             fixed(static_cast<double>(p0.jump_near_ground), 2) + " m, a ground jump in the buffer, not the double jump)");
        wait_grounded(2.0f);
        stop_and_settle();
        // A1.4 as decided (2026-11-27) and the rework: a RUNNING tap stays at the tap's height too.
        go_to(54.8f, true);
        run_until(56.0f, 1.0f);
        track();
        tap(1.0f);
        while (!grounded()) {
            frame(move_in(1.0f));
        }
        line("  running tap at " + fixed(static_cast<double>(lab_.body().vel.x), 2) + " m/s: apex " +
             fixed(static_cast<double>(track_top_ - track_ground_), 3) + " m (section 4: a tap ~ 0.9 m, running or standing)");
        stop_and_settle();
    }

    // ---------------------------------------------------------------------------------------------
    heading("15. the rework's new verbs: one double jump (1.6 m above its press) and the dash (15 steps at 18 m/s; one in the air)",
            "sec15_double_dash");
    {
        go_to(57.6f, true);
        run_until(58.2f, 1.0f);
        jump(0.4f, 1.0f);
        for (std::int32_t i = 0; i < 60 && lab_.body().vel.y > 0.0f; ++i) {
            frame(move_in(1.0f));
        }
        const float from = y();
        track();
        jump(0.3f, 1.0f);   // at her apex, far above the ground: the double jump
        for (std::int32_t i = 0; i < 60 && lab_.body().vel.y > 0.0f; ++i) {
            frame(move_in(1.0f));
        }
        line("  the double jump from feet " + fixed(static_cast<double>(from), 2) + ": " + fixed(static_cast<double>(track_top_ - from), 2) +
             " m more (section 4: ~ " + fixed(static_cast<double>(p0.double_jump_apex), 1) + " m)");
        wait_grounded(2.0f);
        stop_and_settle();
        // the dash along the floor, from a standstill: 15 steps at 18 m/s, it ends at her run speed
        stdemo::LabInput d = move_in(1.0f);
        d.dash_pressed = true;
        const float dx0 = x();
        const std::uint32_t ds0 = lab_.steps();
        frame(d);
        for (std::int32_t i = 0; i < 20 && lab_.body().phase == st::BodyPhase::Dash; ++i) {
            frame(move_in(1.0f));
        }
        line("  the dash on the floor: " + fixed(static_cast<double>(x() - dx0), 2) + " m in " + st::fmt_int(static_cast<std::int64_t>(lab_.steps() - ds0)) +
             " steps (2.25 m in 15 at 18 m/s, counted in frames), then " + fixed(static_cast<double>(lab_.body().vel.x), 2) + " m/s");
        stop_and_settle();
        // and in the air, at a jump's apex: flat, no gravity; one until she lands
        idle(0.5f);   // the cooldown (50 steps) is long over
        jump(0.4f, 1.0f);
        for (std::int32_t i = 0; i < 60 && lab_.body().vel.y > 0.0f; ++i) {
            frame(move_in(1.0f));
        }
        const float ay = y();
        frame(d);
        for (std::int32_t i = 0; i < 20 && lab_.body().phase == st::BodyPhase::Dash; ++i) {
            frame(move_in(1.0f));
        }
        line("  the dash in the air at the apex: flat (feet " + fixed(static_cast<double>(ay), 2) + " -> " + fixed(static_cast<double>(y()), 2) +
             "), one until she lands");
        wait_grounded(2.0f);
        stop_and_settle();
    }

    // ---------------------------------------------------------------------------------------------
    // ruling 18: the blind choices are retired from the game (keys 1-5 pick chapters there); the lab keeps them
    heading("16. the two blind choices (the lab's keys 1-2 run-up, 3-5 jump length; never named on screen)", "sec16_choices");
    {
        // key 2 then 1: the run-up alone changes; then 3, 5, 4: the length alone changes.
        const std::int32_t order[5] = {2, 1, 3, 5, 4};
        float start_x = 64.0f;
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
            // the rework: held 0.36 s (44 steps): through the slowest rise (key 5, apex on step 40) and released before
            // the quickest landing (key 3, about 52 steps of air), so the landing x is the jump's own
            jump(0.36f, 1.0f);
            while (!grounded()) {
                frame(move_in(1.0f));
            }
            const float land_x = lab_.body().pos.x;
            const float top = track_top_ - track_ground_;
            const std::uint32_t top_step = track_top_step_;
            line("  key " + st::fmt_int(order[k]) + " (choices now " + lab_.preset() + "): run-up to " +
                 fixed(static_cast<double>(pb.run_speed), 1) + " m/s in " + st::fmt_int(steps * 2) + " steps (accel time " +
                 fixed(static_cast<double>(pb.run_accel_time), 3) + " s); jump length " + fixed(static_cast<double>(land_x - x0), 2) +
                 " m, apex " + fixed(static_cast<double>(top), 2) + " m at step " + st::fmt_int(static_cast<std::int64_t>(top_step)) +
                 " (+-1: sampled every frame of 2 steps)");
            stop_and_settle();
            start_x += 4.2f;
        }
    }

    // ---------------------------------------------------------------------------------------------
    heading("17. the end: she walks on east (white set dressing only: phases B-D)", "sec17_end");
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
    line("the rework's verbs: double jumps " + st::fmt_int(double_jumps_) + ", dashes " + st::fmt_int(dashes_) + " (in the air " +
         st::fmt_int(air_dashes_) + "); hard landings and rolls " + st::fmt_int(r.landings[1] + r.landings[2]) +
         " (no drop on this strip is deeper than 2.5 m)");
    // the rework: the hard landing and the roll left this list (no drop on today's strip is deep enough); the double
    // jump and the dash on the ground and in the air joined it
    const bool all = r.jumps > 0 && r.coyote_jumps > 0 && r.landings[0] > 0 && r.mantles >= 3 && r.mantle_cancels > 0 &&
                     r.head_bumps > 0 && r.corner_corrections > 0 && r.turn_skids > 0 && r.void_cuts > 0 && r.gap_falls == 1 &&
                     r.gap_crossings >= 1 && r.returns == 1 && r.retunes == 5 && r.max_takeoff_latency >= 0 &&
                     r.max_takeoff_latency <= 1 && double_jumps_ >= 1 && dashes_ >= 2 && air_dashes_ >= 1;
    line(std::string("every phase A verb seen: ") + (all ? "yes" : "NO"));
    line("lab digest at the end: " + stdemo::replay_hex(stdemo::lab_digest(lab_)) + " (exact " +
         stdemo::replay_hex(stdemo::lab_exact_digest(lab_)) + ")");
    return all ? 0 : 1;
}

}  // namespace feel_script
