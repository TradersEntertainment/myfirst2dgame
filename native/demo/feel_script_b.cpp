// feel_script_b.cpp - the scripted play-through of the feel lab strip, phase B (see feel_script_b.h).
// Every section is a verb of ACTION 2.5 / A2 / A3 / A10.3 / the cap on zone 2 of the strip; the
// measures of the brief's "Records and measures" are printed at the end.
#include "feel_script_b.h"

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <string_view>
#include <vector>

#include "Core/st_body.h"
#include "Core/st_feel.h"
#include "Core/st_str.h"
#include "Core/st_strike.h"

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

PlaythroughB::PlaythroughB(bool quiet, stdemo::FeelRecorder* recorder, std::string_view feel_text, std::string* trace,
                           st::HitstopSetting hitstop)
    : quiet_(quiet), recorder_(recorder) {
    st::Feel feel = st::feel_defaults();
    st::FeelReport report;
    if (!st::parse_feel(feel_text, stdemo::lab_start_choices, feel, report)) {
        feel = st::feel_defaults();
    }
    stdemo::Strip strip = stdemo::default_strip();
    strip.start = strip.start_b;   // a phase B session begins at zone 2's west end
    lab_.set_strike_layer(true);
    lab_.set_hitstop(hitstop);
    lab_.init(strip, feel, feel_text);
    lab_.set_trace(trace);
    if (recorder_ != nullptr) {
        recorder_->begin(lab_, "script");
        lab_.set_recorder(recorder_, false);
    }
}

void PlaythroughB::detach() {
    quiet_ = true;
    recorder_ = nullptr;
    lab_.set_recorder(nullptr, false);
    lab_.set_trace(nullptr);
}

float PlaythroughB::stand_for(std::int32_t point, float dir) const {
    if (point < 0) {
        return x();
    }
    const st::Vec2 at = lab_.world().points[static_cast<std::size_t>(point)].at;
    const float floor_y = lab_.strip().start_b.y;
    float lo = 1.0e9f;
    float hi = -1.0e9f;
    for (std::int32_t k = -60; k <= 60; ++k) {
        const float fx = at.x + 0.05f * static_cast<float>(k);
        const st::SweepArc a = st::make_sweep_arc(st::Vec2{fx, floor_y}, dir < 0.0f ? -1 : 1, false, 0.0f, lab_.strike_numbers());
        if (st::point_in_arc(a, at)) {
            lo = st::min_of(lo, fx);
            hi = st::max_of(hi, fx);
        }
    }
    return lo <= hi ? 0.5f * (lo + hi) : x();
}

void PlaythroughB::wait_for_pigeon(float feet_x, float dir, std::int32_t max_frames) {
    const st::FeelStrike& sp = lab_.strike_numbers();
    const st::SweepArc a = st::make_sweep_arc(st::Vec2{feet_x, lab_.strip().start_b.y}, dir < 0.0f ? -1 : 1, false, 0.0f, sp);
    for (std::int32_t i = 0; i < max_frames; ++i) {
        bool clear = true;
        for (const st::StrikeLiving& l : lab_.world().living) {
            if (l.present && st::distance_to_arc(a, l.at) - l.radius <= sp.check_swing_margin + 0.05f) clear = false;
        }
        if (clear) {
            return;
        }
        frame(stdemo::LabInput());
    }
}

void PlaythroughB::due(std::uint32_t step, std::string_view name) {
    due_steps_.push_back(step);
    due_names_.push_back(std::string(name));
}

bool PlaythroughB::takeoff_reaches(std::int32_t point, std::int32_t hold_frames) {
    if (point < 0) {
        return false;
    }
    const st::Vec2 top = lab_.world().points[static_cast<std::size_t>(point)].at;
    const float reach = lab_.strike_numbers().plant_half_width;
    const float above = lab_.strike_numbers().plant_resolve_height;
    PlaythroughB c(*this);
    c.detach();
    stdemo::LabInput in = move_in(1.0f);
    in.jump_pressed = true;
    in.jump_held = true;
    c.frame(in);
    in.jump_pressed = false;
    for (std::int32_t i = 0; i < 70 && c.lab_.body().phase == st::BodyPhase::Airborne; ++i) {
        const st::BodyMotion& b = c.lab_.body();
        if (b.vel.y <= 0.0f && b.pos.y <= top.y + above && b.pos.y >= top.y - 0.10f) {
            return std::fabs(b.pos.x - top.x) <= reach - 0.1f;
        }
        in.jump_held = i < hold_frames - 1;   // the flow holds the jump this many frames
        c.frame(in);
    }
    return false;
}

bool PlaythroughB::plant_when(std::int32_t point, bool perfect, bool pad, float move, std::int32_t max_frames) {
    if (point < 0) {
        return false;
    }
    const st::StrikeContact want = perfect ? st::StrikeContact::PlantPerfect : st::StrikeContact::PlantOrdinary;
    for (std::int32_t k = 0; k < max_frames; ++k) {
        if (lab_.body().phase == st::BodyPhase::Airborne && lab_.strike().phase == st::StrikePhase::Idle) {
            PlaythroughB c(*this);
            c.detach();
            const std::size_t seen = c.sevents_.size();
            c.strike(move, true, pad);
            bool resolved = false;
            for (std::int32_t i = 0; i < 60 && !resolved && c.lab_.body().phase != st::BodyPhase::Grounded; ++i) {
                for (std::size_t e = seen; e < c.sevents_.size(); ++e) {
                    const st::StrikeEvent& ev = c.sevents_[e].e;
                    if (ev.kind == st::StrikeEventKind::PlantResolve) resolved = true;
                    if (ev.kind == st::StrikeEventKind::PlantResolve && ev.point == point && ev.contact == want) {
                        strike(move, true, pad);
                        for (std::int32_t j = 0; j < i; ++j) frame(move_in(move));   // the stick as in the trial, to the resolve
                        return true;
                    }
                }
                if (!resolved) c.frame(move_in(move));
            }
        }
        if (grounded() && k > 0) {
            return false;
        }
        frame(move_in(move));
    }
    return false;
}

bool PlaythroughB::plant_either_when(std::int32_t a, std::int32_t b, bool pad, float move, std::int32_t max_frames) {
    for (std::int32_t k = 0; k < max_frames; ++k) {
        if (lab_.body().phase == st::BodyPhase::Airborne && lab_.strike().phase == st::StrikePhase::Idle) {
            PlaythroughB c(*this);
            c.detach();
            const std::size_t seen = c.sevents_.size();
            c.strike(move, true, pad);
            bool resolved = false;
            for (std::int32_t i = 0; i < 60 && !resolved && c.lab_.body().phase != st::BodyPhase::Grounded; ++i) {
                for (std::size_t e = seen; e < c.sevents_.size(); ++e) {
                    const st::StrikeEvent& ev = c.sevents_[e].e;
                    if (ev.kind != st::StrikeEventKind::PlantResolve) continue;
                    resolved = true;
                    if (ev.point == a || ev.point == b) {
                        strike(move, true, pad);
                        for (std::int32_t j = 0; j < i; ++j) frame(move_in(move));
                        return true;
                    }
                }
                if (!resolved) c.frame(move_in(move));
            }
        }
        if (grounded() && k > 0) {
            return false;
        }
        frame(move_in(move));
    }
    return false;
}

bool PlaythroughB::sweep_when(std::int32_t point, float move, std::int32_t max_frames) {
    if (point < 0) {
        return false;
    }
    for (std::int32_t k = 0; k < max_frames; ++k) {
        if (lab_.strike().phase == st::StrikePhase::Idle) {
            PlaythroughB c(*this);
            c.detach();
            const std::size_t seen = c.sevents_.size();
            c.strike(move, false, false);
            for (std::int32_t i = 0; i < 20; ++i) {
                for (std::size_t e = seen; e < c.sevents_.size(); ++e) {
                    const st::StrikeEvent& ev = c.sevents_[e].e;
                    if (ev.kind == st::StrikeEventKind::Contact && ev.point == point) {
                        strike(move, false, false);
                        for (std::int32_t j = 0; j < i; ++j) frame(move_in(move));   // the stick as in the trial, to the contact
                        return true;
                    }
                }
                c.frame(move_in(move));
            }
        }
        if (grounded() && k > 0) {
            return false;
        }
        frame(move_in(move));
    }
    return false;
}

void PlaythroughB::line(std::string_view text) {
    out_ += std::string(text);
    out_ += "\n";
    if (!quiet_) {
        std::fwrite(text.data(), 1, text.size(), stdout);
        std::fputc('\n', stdout);
    }
}

void PlaythroughB::heading(std::string_view text, std::string_view mark) {
    ++section_;
    line("");
    line(std::string("== ") + std::string(text) + "   [mark " + std::string(mark) + "]");
    lab_.mark(mark);
    mark_names_.push_back(std::string(mark));
    mark_steps_.push_back(lab_.steps());
}

// The frame's events: landings and take-offs of the body, every strike event, the rumble pattern
// each one started (its two peaks), the flash, and the hit-stop it was granted.
void PlaythroughB::report() {
    for (std::int32_t i = 0; i < lab_.event_count(); ++i) {
        const stdemo::LabEvent& e = lab_.event_at(i);
        if (e.e.kind == st::BodyEventKind::Footstep || e.e.kind == st::BodyEventKind::TurnSkid) {
            continue;
        }
        line("  " + fixed(static_cast<double>(e.step) / 120.0, 3) + " s  " + stdemo::lab_event_text(e));
    }
    for (std::int32_t i = 0; i < lab_.event_count(); ++i) {
        const stdemo::LabEvent& e = lab_.event_at(i);
        if (watch_landing_ && e.e.kind == st::BodyEventKind::Landed) {
            watch_landing_ = false;
            due(e.step + 2u, "s3_landing_2");
            due(e.step + 10u, "s3_landing_10");
            due(e.step + 30u, "s3_landing_30");
        }
    }
    for (std::int32_t i = 0; i < lab_.strike_event_count(); ++i) {
        const stdemo::LabStrikeEvent& e = lab_.strike_event_at(i);
        if (watch_contact_ && e.e.kind == st::StrikeEventKind::Contact) {
            watch_contact_ = false;
            due(e.step + 2u, "s1_contact_2");
            due(e.step + 8u, "s1_contact_8");
            due(e.step + 16u, "s1_contact_16");
        }
        if (watch_vault_plant_ && e.e.kind == st::StrikeEventKind::VaultPlant) {
            watch_vault_plant_ = false;
            due(e.step + 20u, "s2_vault_bow");
        }
        if (watch_bollard_ && e.e.kind == st::StrikeEventKind::PlantResolve && e.e.point >= 0 &&
            lab_.world().points[static_cast<std::size_t>(e.e.point)].id.rfind("bollard_", 0) == 0) {
            watch_bollard_ = false;
            due(e.step + 2u, "s3_bollard_hit_2");
        }
        sevents_.push_back(e);
        line("  " + fixed(static_cast<double>(e.step) / 120.0, 3) + " s  " + stdemo::lab_strike_event_text(e, lab_.world()));
    }
    for (std::int32_t i = 0; i < lab_.cue_count(); ++i) {
        const st::FeedbackCue& c = lab_.cue_at(i);
        if (c.kind == st::FeedbackCueKind::Pattern || c.kind == st::FeedbackCueKind::Flash) {
            line("             " + stdemo::lab_cue_text(c, lab_.world()));
        }
    }
    // pass M: the breath's lines (the answers and the exhale stand for what stage M-2 will show)
    for (std::int32_t i = 0; i < lab_.breath_event_count(); ++i) {
        const stdemo::LabBreathEvent& e = lab_.breath_event_at(i);
        if (e.e.kind == st::BreathEventKind::Start) {
            breath_from_ = e.step;
            breath_top_ = 0.0f;
        }
        if (e.e.kind == st::BreathEventKind::End && e.e.links > 0) {
            BreathRow row;
            row.links = e.e.links;
            row.top_speed = breath_top_;
            row.from = breath_from_;
            row.to = e.step;
            breath_rows_.push_back(row);
        }
        const bool quiet_kind = e.e.kind == st::BreathEventKind::Link || e.e.kind == st::BreathEventKind::Kept;
        if (quiet_kind && !breath_verbose_) continue;
        const std::string text = stdemo::lab_breath_event_text(e, lab_.world());
        if (!text.empty()) line("  " + fixed(static_cast<double>(e.step) / 120.0, 3) + " s  " + text);
    }
    if (lab_.breath().alive) breath_top_ = st::max_of(breath_top_, std::fabs(lab_.body().vel.x));
    const stdemo::LabMeasures& m = lab_.measures();
    if (m.freezes != freezes_seen_) {
        line("             hit-stop granted (" + st::fmt_int(m.freezes - freezes_seen_) + "): the world holds, the flame moves on");
        freezes_seen_ = m.freezes;
    }
}

void PlaythroughB::frame(const stdemo::LabInput& in) {
    const stdemo::LabFrameKeys keys;
    const std::uint32_t before = lab_.steps();
    const std::int32_t frozen_before = lab_.measures().frozen_steps;
    lab_.update(frame_dt, in, keys);
    report();
    while (due_next_ < due_steps_.size() && lab_.steps() >= due_steps_[due_next_]) {
        still(due_names_[due_next_]);
        ++due_next_;
    }
    const std::int32_t frozen_now = lab_.measures().frozen_steps - frozen_before;
    if (frozen_now > 0) {
        if (frozen_seen_ == 0) {
            // the contact's own frame (it ran the contact step) counts toward the freeze's maximum
            freeze_low_ = st::max_of(freeze_low_, contact_low_);
            freeze_high_ = st::max_of(freeze_high_, contact_high_);
        }
        frozen_seen_ += frozen_now;
        freeze_low_ = st::max_of(freeze_low_, lab_.rumble().low);
        freeze_high_ = st::max_of(freeze_high_, lab_.rumble().high);
    } else if (frozen_seen_ > 0) {
        freeze_low_ = st::max_of(freeze_low_, lab_.rumble().low);
        freeze_high_ = st::max_of(freeze_high_, lab_.rumble().high);
        line("             frozen " + st::fmt_int(frozen_seen_) + " steps; the motors' highest frame from the contact to the end of the freeze: low " +
             fixed(static_cast<double>(freeze_low_), 2) + " high " + fixed(static_cast<double>(freeze_high_), 2));
        frozen_seen_ = 0;
        freeze_low_ = 0.0f;
        freeze_high_ = 0.0f;
    }
    contact_low_ = lab_.rumble().low;
    contact_high_ = lab_.rumble().high;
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

void PlaythroughB::idle(float seconds) {
    hold(stdemo::LabInput(), seconds);
}

void PlaythroughB::hold(const stdemo::LabInput& in, float seconds) {
    const std::int32_t frames = static_cast<std::int32_t>(std::lround(static_cast<double>(seconds) * 60.0));
    for (std::int32_t i = 0; i < frames; ++i) {
        frame(in);
    }
}

void PlaythroughB::wait_grounded(float max_seconds) {
    const std::int32_t frames = static_cast<std::int32_t>(std::lround(static_cast<double>(max_seconds) * 60.0));
    for (std::int32_t i = 0; i < frames && !grounded(); ++i) {
        frame(stdemo::LabInput());
    }
}

void PlaythroughB::stop_and_settle() {
    for (std::int32_t i = 0; i < 180 &&
                             (!grounded() || std::fabs(lab_.body().vel.x) > 0.001f || lab_.body().recovery_left > 0 ||
                              lab_.strike().phase != st::StrikePhase::Idle);
         ++i) {
        frame(stdemo::LabInput());
    }
    idle(0.1f);
}

bool PlaythroughB::go_to(float target, bool walk) {
    for (std::int32_t pass = 0; pass < 3; ++pass) {
        const float dir = target > x() ? 1.0f : -1.0f;
        std::int32_t guard = 0;
        while ((target - x()) * dir > 0.02f && guard < 900) {
            const float left = std::fabs(target - x());
            frame(move_in(dir, walk || left < 0.6f));
            ++guard;
        }
        stop_and_settle();
        if (std::fabs(target - x()) <= 0.12f) {
            return true;
        }
    }
    return false;
}

// Turns to face dir without moving away (one frame of a walking push, then a stop).
void PlaythroughB::face(float dir) {
    if ((dir > 0.0f) == (lab_.body().facing > 0)) {
        return;
    }
    frame(move_in(dir, true));
    stop_and_settle();
}

bool PlaythroughB::run_until(float target, float dir) {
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

void PlaythroughB::strike(float move, bool down, bool pad) {
    stdemo::LabInput in = move_in(move);
    in.down = down;
    in.strike_pressed = true;
    in.strike_held = true;
    in.pad = pad;
    if (pad) {
        // R5: a pad press carries the stick (the record keeps it): a plant 20 deg off straight down toward her
        // run (inside the 35 deg cone, 15 deg from its edge), a sweep with the stick along her run
        const float side = move < 0.0f ? -1.0f : 1.0f;
        in.stick_x = down ? side * 0.3420201f : move;
        in.stick_y = down ? -0.9396926f : 0.0f;
    }
    frame(in);
}

template <typename Pred>
bool PlaythroughB::until(float move, std::int32_t max_frames, Pred pred) {
    for (std::int32_t i = 0; i < max_frames; ++i) {
        if (pred()) {
            return true;
        }
        frame(move_in(move));
    }
    return pred();
}

void PlaythroughB::running_jump(float take_off, float hold_s) {
    run_until(take_off, 1.0f);
    stdemo::LabInput in = move_in(1.0f);
    in.jump_pressed = true;
    in.jump_held = true;
    frame(in);
    in.jump_pressed = false;
    const std::int32_t frames = static_cast<std::int32_t>(std::lround(static_cast<double>(hold_s) * 60.0)) - 1;
    for (std::int32_t i = 0; i < frames && !grounded(); ++i) {
        frame(in);
    }
}

bool PlaythroughB::wait_for_plant(std::int32_t point, std::int32_t lead_steps, float move) {
    if (point < 0) {
        return false;
    }
    const st::Vec2 top = lab_.world().points[static_cast<std::size_t>(point)].at;
    const float resolve = lab_.strike_numbers().plant_resolve_height;
    return until(move, 120, [&]() {
        const st::BodyMotion& b = lab_.body();
        if (b.phase != st::BodyPhase::Airborne || b.vel.y >= 0.0f) {
            return false;
        }
        // the steps until her feet fall to top + resolve at the present fall (gravity ignored: an
        // estimate, as a player's would be); the press goes in when that is lead_steps or fewer
        const float above = b.pos.y - (top.y + resolve);
        const float per_step = -b.vel.y * stdemo::lab_step_s;
        const float steps_left = per_step > 0.0f ? above / per_step : 1.0e6f;
        const float arrive_x = b.pos.x + b.vel.x * steps_left * stdemo::lab_step_s;
        return steps_left <= static_cast<float>(lead_steps) && std::fabs(arrive_x - top.x) < 0.45f;
    });
}

bool PlaythroughB::wait_for_apex(std::int32_t point, float move, float vy_below) {
    if (point < 0) {
        return false;
    }
    const st::Vec2 top = lab_.world().points[static_cast<std::size_t>(point)].at;
    return until(move, 120, [&]() {
        const st::BodyMotion& b = lab_.body();
        return b.phase == st::BodyPhase::Airborne && b.vel.y < vy_below && top.x - b.pos.x < 1.6f && top.x - b.pos.x > 0.2f;
    });
}

bool PlaythroughB::in_air_arc_ahead(std::int32_t point, std::int32_t steps) const {
    if (point < 0) {
        return false;
    }
    const st::BodyMotion& b = lab_.body();
    const float t = static_cast<float>(steps) * stdemo::lab_step_s;
    const float g = lab_.numbers().fall_gravity;
    const st::Vec2 at{b.pos.x + b.vel.x * t, b.pos.y + b.vel.y * t - 0.5f * g * t * t};
    const float vy = b.vel.y - g * t;
    const st::SweepArc a = st::make_sweep_arc(at, b.facing < 0 ? -1 : 1, true, vy, lab_.strike_numbers());
    return st::point_in_arc(a, lab_.world().points[static_cast<std::size_t>(point)].at);
}

bool PlaythroughB::in_air_arc(std::int32_t point) const {
    if (point < 0) {
        return false;
    }
    const st::BodyMotion& b = lab_.body();
    const st::SweepArc a = st::make_sweep_arc(b.pos, b.facing < 0 ? -1 : 1, b.phase == st::BodyPhase::Airborne, b.vel.y, lab_.strike_numbers());
    return st::point_in_arc(a, lab_.world().points[static_cast<std::size_t>(point)].at);
}

std::int32_t PlaythroughB::point_index(std::string_view id) const {
    for (std::size_t i = 0; i < lab_.world().points.size(); ++i) {
        if (lab_.world().points[i].id == id) {
            return static_cast<std::int32_t>(i);
        }
    }
    return -1;
}

std::int32_t PlaythroughB::count(st::StrikeEventKind k, st::StrikeContact c) const {
    std::int32_t n = 0;
    for (const stdemo::LabStrikeEvent& e : sevents_) {
        if (e.e.kind == k && (c == st::StrikeContact::None || e.e.contact == c)) {
            ++n;
        }
    }
    return n;
}

std::int32_t PlaythroughB::play() {
    // TEMPORARY (the rework's re-authoring): tries take-offs and holds on silent copies, prints the ones that work
    const bool planning = std::getenv("FEEL_PLAN") != nullptr;
    auto pick = [&](const char* name, float r, float t, float h, float* out) {   // TEMPORARY: FEEL_<NAME>=run,take_off,hold
        out[0] = r; out[1] = t; out[2] = h;
        const char* v = std::getenv(name);
        if (v != nullptr) std::sscanf(v, "%f,%f,%f", &out[0], &out[1], &out[2]);
    };
    auto plan = [&](const char* name, float run_x, auto sec) {
        if (!planning) return;
        const float holds[] = {0.30f, 0.25f, 0.20f, 0.16f, 0.12f, 0.09f};
        for (const float h : holds) {
            std::string hits;
            for (std::int32_t k = 0; k <= 64; ++k) {
                const float t = run_x + 0.2f + 0.05f * static_cast<float>(k);
                PlaythroughB c(*this);
                c.detach();
                if (sec(c, run_x, t, h)) hits += fixed(static_cast<double>(t), 2) + " ";
            }
            std::fprintf(stderr, "plan %s run %.2f hold %.2f: %s\n", name, static_cast<double>(run_x), static_cast<double>(h), hits.c_str());
        }
    };
    line("Sunturn - the feel lab strip (his laboratuvari), phase B: the scripted play-through of zone 2");
    line("driven only through stdemo::LabInput at 60 frames per second (2 steps a frame); times are lab time");
    line("(steps of 1/120 s, hit-stop steps included); positions are her feet or the strike point in metres.");
    line("Hit-stop setting: " + std::string(st::hitstop_setting_name(lab_.hitstop())) + ". The pole starts capped; post 1 burns 18:30,");
    line("post 4 07:10 (older); post 5 takes only 05:00-09:00.");

    // ---------------------------------------------------------------------------------------------
    heading("0. start: feet at x 53.30 on zone 2's floor (y -0.46), 0.7 m before post 1", "b0_start");
    idle(0.5f);

    // ---------------------------------------------------------------------------------------------
    heading("1. the first flame: a sweep at post 1 (capped pole, lit lamp: the pole takes, a copy)", "b1_copy");
    strike(0.0f, false, false);
    stop_and_settle();
    line("  the pole burns " + std::string(lab_.strike().pole.lit ? "yes" : "NO") + ", hour " + st::fmt_int(lab_.strike().pole.hour_min / 60) + ":" +
         (lab_.strike().pole.hour_min % 60 < 10 ? "0" : "") + st::fmt_int(lab_.strike().pole.hour_min % 60));

    // ---------------------------------------------------------------------------------------------
    heading("2. bollard 1: a running jump, a plant (ordinary), and post 2 lit from the air (the flame gives)", "b2_bounce_give");
    {
        auto sec = [](PlaythroughB& p, float run_x, float take_off, float hold_s) {
            const std::int32_t bollard = p.point_index("bollard_1.top");
            const std::int32_t port = p.point_index("post_2.port");
            p.go_to(run_x, true);   // a step back for a run-up (the start stands 0.7 m from post 1)
            p.face(1.0f);
            p.running_jump(take_off, hold_s);
            // an early press, well before the resolve (ordinary, A3.5): the first that lands the plant on the bollard
            p.plant_when(bollard, false, false, 1.0f, 60);
            p.until(1.0f, 60, [&]() { return p.count(st::StrikeEventKind::PlantResolve) >= 1; });
            p.line("  spring: feet " + fixed(static_cast<double>(p.y()), 2) + " rising (apex target: bollard top + 1.00 = " +
                   fixed(static_cast<double>(p.lab_.world().points[static_cast<std::size_t>(bollard)].at.y + 1.0f), 2) + ")");
            p.sweep_when(port, 1.0f, 60);
            p.wait_grounded(2.0f);
            p.stop_and_settle();
            p.line("  stands at x " + fixed(static_cast<double>(p.x()), 2) + "; post 2 lit: " +
                   (p.lab_.world().lamps[1].lit ? "yes, kindled at step " + st::fmt_int(static_cast<std::int64_t>(p.lab_.world().lamps[1].kindled))
                                                : std::string("NO")));
            return p.count(st::StrikeEventKind::PlantResolve, st::StrikeContact::PlantOrdinary) == 1 && p.lab_.world().lamps[1].lit;
        };
        plan("b2", 52.9f, sec);
        { float v[3]; pick("FEEL_B2", 52.9f, 53.75f, 0.16f, v); sec(*this, v[0], v[1], v[2]); }
    }

    // ---------------------------------------------------------------------------------------------
    heading("3. back toward post 2, walking at it: a lit pole meets a younger lit lamp (the lamp gives, A2.3)", "b3_take_younger");
    {
        go_to(58.7f, true);
        face(-1.0f);
        stdemo::LabInput in = move_in(-1.0f, true);
        until(-1.0f, 40, [&]() { return x() < 58.55f; });
        in.strike_pressed = true;
        in.strike_held = true;
        frame(in);
        stop_and_settle();
    }

    // ---------------------------------------------------------------------------------------------
    heading("4. bollard 2 from the ground: a sweep on iron (it rings)", "b4_iron");
    {
        go_to(58.15f, true);
        face(1.0f);
        strike(0.0f, false, false);
        stop_and_settle();
    }

    // ---------------------------------------------------------------------------------------------
    heading("5. the pigeon: an air sweep with it in the arc gathers the pole, no contact (A10.3)", "b5_check_swing");
    {
        go_to(60.25f, true);
        face(1.0f);
        stdemo::LabInput in;
        in.jump_pressed = true;
        in.jump_held = true;
        frame(in);
        in.jump_pressed = false;
        until(0.0f, 30, [&]() { return lab_.body().vel.y < 0.8f; });
        strike(0.0f, false, false);
        wait_grounded(2.0f);
        stop_and_settle();
    }

    // ---------------------------------------------------------------------------------------------
    heading("6. post 3 from the ground (the flame gives)", "b6_give");
    {
        go_to(59.4f, true);
        face(1.0f);
        // the rework: her shoulder at 1.076 m (ruling 3) brings the pigeon's walk into this arc; she waits for it to walk off
        wait_for_pigeon(x(), 1.0f, 600);
        strike(0.0f, false, false);
        stop_and_settle();
    }

    // ---------------------------------------------------------------------------------------------
    heading("7. the cold bell (it sings; the trauma shake of 6.3)", "b7_bell");
    {
        go_to(stand_for(point_index("bell.bell"), 1.0f), true);   // the rework: the lower shoulder's arc (61.30 - 62.00)
        face(1.0f);
        strike(0.0f, false, false);
        stop_and_settle();
    }

    // ---------------------------------------------------------------------------------------------
    heading("8. post 4, lit at 07:10 and older than the pole: the pole gives and overwrites it", "b8_overwrite");
    {
        go_to(62.8f, true);
        face(1.0f);
        strike(0.0f, false, false);
        stop_and_settle();
    }

    // ---------------------------------------------------------------------------------------------
    heading("9. bollard 3: a perfect plant (the press a few steps before the resolve; pad X); then post 5 refuses the pole's hour", "b9_perfect_refused");
    {
        auto sec = [](PlaythroughB& p, float run_x, float take_off, float hold_s) {
            const std::int32_t bollard = p.point_index("bollard_3.top");
            const std::int32_t before = p.count(st::StrikeEventKind::PlantResolve);
            p.go_to(run_x, true);
            p.face(1.0f);
            p.running_jump(take_off, hold_s);
            p.plant_when(bollard, true, true, 1.0f, 60);   // a few steps before the resolve: perfect
            p.until(1.0f, 40, [&]() { return p.count(st::StrikeEventKind::PlantResolve) > before; });
            float top = p.y();
            p.until(1.0f, 80, [&]() {
                top = st::max_of(top, p.y());
                return p.lab_.body().vel.y <= 0.0f;
            });
            p.line("  apex: feet " + fixed(static_cast<double>(top), 2) + " (perfect: bollard top + 1.35 = " +
                   fixed(static_cast<double>(p.lab_.world().points[static_cast<std::size_t>(bollard)].at.y + 1.35f), 2) + ")");
            p.wait_grounded(2.0f);
            p.stop_and_settle();
            return p.count(st::StrikeEventKind::PlantResolve, st::StrikeContact::PlantPerfect) == 1 &&
                   p.count(st::StrikeEventKind::PlantResolve) == before + 1;
        };
        plan("b9", 62.6f, sec);
        { float v[3]; pick("FEEL_B9", 62.6f, 63.65f, 0.16f, v); sec(*this, v[0], v[1], v[2]); }
        // post 5 takes only a morning hour; the pole carries 18:30 (A6's last row: the dry "no"). The rework: from the
        // lower shoulder her arc reaches the port from x 65.9 - 67.0 (the old stand at 65.8 is out of it)
        go_to(stand_for(point_index("post_5.port"), 1.0f), true);
        face(1.0f);
        strike(0.0f, false, false);
        stop_and_settle();
    }

    // ---------------------------------------------------------------------------------------------
    heading("10. the cap held 0.6 s standing at post 4: it puts the lamp out, no meeting first (2.2, R10)", "b10_put_out");
    {
        go_to(64.5f, true);
        face(-1.0f);
        stdemo::LabInput in;
        in.cap_pressed = true;
        in.cap_held = true;
        frame(in);
        in.cap_pressed = false;
        hold(in, 0.7f);
        frame(stdemo::LabInput());
        line("  post 4 lit: " + std::string(lab_.world().lamps[3].lit ? "YES" : "no (put out)") + "; the pole burns: " +
             (lab_.strike().pole.lit ? "yes" : "no"));
    }

    // ---------------------------------------------------------------------------------------------
    heading("11. a tap of the cap (K): the pole's hood closes", "b11_cap");
    {
        go_to(stand_for(point_index("post_5.port"), 1.0f), true);
        face(1.0f);
        stdemo::LabInput in;
        in.cap_pressed = true;
        in.cap_held = true;
        frame(in);
        frame(stdemo::LabInput());
        idle(0.2f);
        line("  the pole burns: " + std::string(lab_.strike().pole.lit ? "YES" : "no (capped)"));
    }

    // ---------------------------------------------------------------------------------------------
    heading("12. the capped pole at unlit post 5: a dry tock", "b12_dry_tock");
    {
        strike(0.0f, false, false);
        stop_and_settle();
    }

    // ---------------------------------------------------------------------------------------------
    heading("13. the high bell: bollard 3, then post 5's bar with a perfect press, and from that apex the bell no ordinary bounce reaches", "b13_high_bell");
    {
        auto sec = [](PlaythroughB& p, float run_x, float take_off, float hold_s) {
            const std::int32_t bollard = p.point_index("bollard_3.top");
            const std::int32_t bar = p.point_index("post_5.bar");
            const std::int32_t bell = p.point_index("high_bell.bell");
            p.go_to(run_x, true);
            p.face(1.0f);
            p.running_jump(take_off, hold_s);
            const std::int32_t before = p.count(st::StrikeEventKind::PlantResolve);
            const std::int32_t perfect_before = p.count(st::StrikeEventKind::PlantResolve, st::StrikeContact::PlantPerfect);
            const char* mv = std::getenv("FEEL_B13M");
            const float m1 = mv != nullptr ? static_cast<float>(std::atof(mv)) : 1.0f;
            p.plant_when(bollard, false, false, 1.0f, 60);   // ordinary: an early press
            p.until(1.0f, 60, [&]() { return p.count(st::StrikeEventKind::PlantResolve) > before; });
            p.plant_when(bar, true, true, m1, 60);         // the bar: a press a few steps before its resolve
            p.until(1.0f, 60, [&]() { return p.count(st::StrikeEventKind::PlantResolve) > before + 1; });
            const bool perfect_bar = p.count(st::StrikeEventKind::PlantResolve, st::StrikeContact::PlantPerfect) == perfect_before + 1;
            const float top_x = p.x();
            float top = p.y();
            const std::int32_t contacts_before = p.count(st::StrikeEventKind::Contact);
            // the bell passes through the air arc for a few steps of the rise, the stick held forward (zone2_layout)
            p.sweep_when(bell, 1.0f, 40);
            std::int32_t rang = 0;
            for (std::size_t e = 0; e < p.sevents_.size(); ++e) {
                rang += p.sevents_[e].e.kind == st::StrikeEventKind::Contact && p.sevents_[e].e.point == bell ? 1 : 0;
            }
            rang = p.count(st::StrikeEventKind::Contact) > contacts_before ? rang : 0;
            top = st::max_of(top, p.y());
            p.line("  off the bar (" + std::string(perfect_bar ? "perfect" : "NOT perfect") + ", from x " + fixed(static_cast<double>(top_x), 2) +
                   "): the bell struck with her feet at y " + fixed(static_cast<double>(top), 2) + " (bar top + 1.35 = " +
                   fixed(static_cast<double>(p.lab_.world().points[static_cast<std::size_t>(bar)].at.y + 1.35f), 2) + "); the high bell rang: " +
                   (rang > 0 ? "yes" : "NO"));
            p.wait_grounded(2.0f);
            p.stop_and_settle();
            return perfect_bar && rang > 0;
        };
        plan("b13", 62.6f, sec);
        { float v[3]; pick("FEEL_B13", 62.6f, 63.35f, 0.16f, v); sec(*this, v[0], v[1], v[2]); }
    }

    // ---------------------------------------------------------------------------------------------
    heading("14. bollard 4, then post 6's bar: a staircase of iron (ordinary, ordinary; ACTION 2.6)", "b14_staircase");
    {
        auto sec = [](PlaythroughB& p, float run_x, float take_off, float hold_s) {
            const std::int32_t bollard = p.point_index("bollard_4.top");
            const std::int32_t bar = p.point_index("post_6.bar");
            const std::int32_t before = p.count(st::StrikeEventKind::PlantResolve);
            const std::int32_t perfect_before = p.count(st::StrikeEventKind::PlantResolve, st::StrikeContact::PlantPerfect);
            p.go_to(run_x, true);
            p.face(1.0f);
            p.running_jump(take_off, hold_s);
            p.plant_when(bollard, false, false, 1.0f, 60);   // ordinary: an early press
            p.until(1.0f, 60, [&]() { return p.count(st::StrikeEventKind::PlantResolve) > before; });
            p.plant_when(bar, false, false, 1.0f, 60);       // ordinary again: pressed early in the bollard's rise
            p.until(1.0f, 60, [&]() { return p.count(st::StrikeEventKind::PlantResolve) > before + 1; });
            float top = p.y();
            bool bell_seen = false;
            const std::int32_t high_bell = p.point_index("high_bell.bell");
            p.until(1.0f, 80, [&]() {
                top = st::max_of(top, p.y());
                bell_seen = bell_seen || p.in_air_arc(high_bell);
                return p.lab_.body().vel.y <= 0.0f;
            });
            p.line(std::string("  the high bell in the air arc at any step of this ordinary rise: ") + (bell_seen ? "YES" : "no"));
            p.line("  off the bar: apex feet " + fixed(static_cast<double>(top), 2) + " (bar top + 1.00 = " +
                   fixed(static_cast<double>(p.lab_.world().points[static_cast<std::size_t>(bar)].at.y + 1.0f), 2) + ")");
            p.wait_grounded(2.0f);
            p.stop_and_settle();
            return p.count(st::StrikeEventKind::PlantResolve) == before + 2 &&
                   p.count(st::StrikeEventKind::PlantResolve, st::StrikeContact::PlantPerfect) == perfect_before && !bell_seen;
        };
        plan("b14", 66.0f, sec);
        { float v[3]; pick("FEEL_B14", 66.0f, 66.4f, 0.25f, v); sec(*this, v[0], v[1], v[2]); }
    }

    // ---------------------------------------------------------------------------------------------
    heading("15. the swinging sign from the ground (iron that swings away)", "b15_sign");
    {
        go_to(71.2f, true);
        face(1.0f);
        strike(0.0f, false, false);
        stop_and_settle();
    }

    // ---------------------------------------------------------------------------------------------
    heading("16. a plant with no iron under her: the seek ends, the strike is usable on the next step (A3.1)", "b16_seek");
    {
        go_to(74.4f, true);
        face(1.0f);
        stdemo::LabInput in;
        in.jump_pressed = true;
        in.jump_held = true;
        frame(in);
        in.jump_pressed = false;
        frame(in);
        strike(0.0f, true, false);
        const std::uint32_t pressed = lab_.steps();
        until(0.0f, 30, [&]() { return lab_.strike().phase != st::StrikePhase::Plant; });
        line("  the plant ended after " + st::fmt_int(static_cast<std::int64_t>(lab_.steps() - pressed)) +
             " steps without iron; a strike pressed at once is a sweep");
        strike(0.0f, false, false);
        line("  strike phase now: " + std::string(st::strike_phase_name(lab_.strike().phase)));
        wait_grounded(2.0f);
        stop_and_settle();
    }

    // ---------------------------------------------------------------------------------------------
    heading("17. a sweep at nothing: a whiff (no rumble, no freeze, A2.7)", "b17_whiff");
    {
        strike(0.0f, false, false);
        stop_and_settle();
    }

    // ---------------------------------------------------------------------------------------------
    heading("18. the end: she stands at the end of zone 2", "b18_end");
    idle(0.5f);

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
    auto contacts = [&r](st::StrikeContact c) { return r.contacts[static_cast<std::size_t>(c)]; };
    const bool all = contacts(st::StrikeContact::PoleTakesCopy) >= 1 && contacts(st::StrikeContact::FlameGives) >= 2 &&
                     contacts(st::StrikeContact::Iron) >= 1 && contacts(st::StrikeContact::Bell) >= 1 &&
                     contacts(st::StrikeContact::Sign) >= 1 && contacts(st::StrikeContact::DryTock) >= 1 &&
                     contacts(st::StrikeContact::Refused) >= 1 && r.lamp_overwrites >= 1 && r.plant_resolves >= 4 &&
                     r.plants_perfect >= 2 && r.plant_resolves - r.plants_perfect >= 4 && r.perfect_pad >= 1 && r.resolves_keys >= 3 &&
                     contacts(st::StrikeContact::Bell) >= 2 && r.check_swings >= 1 && r.caps >= 1 && r.put_outs >= 1 && r.plants_unlatched >= 1 && r.whiffs >= 1 &&
                     (lab_.hitstop() != st::HitstopSetting::On || r.freezes >= 8) && r.max_frozen_in_120 <= 16;
    line(std::string("every phase B verb seen: ") + (all ? "yes" : "NO"));
    line("lab digest at the end: " + stdemo::replay_hex(stdemo::lab_digest(lab_)) + " (exact " + stdemo::replay_hex(stdemo::lab_exact_digest(lab_)) +
         ")");
    return all ? 0 : 1;
}

std::int32_t PlaythroughB::play_goal() {
    auto hud = [&]() {
        std::vector<std::string> lines;
        lab_.goal_lines(lines);
        for (const std::string& l : lines) {
            line("  HUD: " + l);
        }
    };
    auto lamps = [&]() {
        std::string t = "  lamps:";
        for (std::size_t i = 0; i < lab_.world().lamps.size(); ++i) {
            const st::StrikeLamp& l = lab_.world().lamps[i];
            t += " " + l.id + (l.lit ? " " + st::fmt_int(l.hour_min / 60) + ":" + (l.hour_min % 60 < 10 ? "0" : "") + st::fmt_int(l.hour_min % 60)
                                     : std::string(" -"));
        }
        t += std::string("; pole ") + (lab_.strike().pole.lit ? st::fmt_int(lab_.strike().pole.hour_min / 60) + ":" +
                                                                   (lab_.strike().pole.hour_min % 60 < 10 ? "0" : "") +
                                                                   st::fmt_int(lab_.strike().pole.hour_min % 60)
                                                             : std::string("capped"));
        line(t);
    };
    auto sweep_at = [&](float stand_x) {
        go_to(stand_x, true);
        face(1.0f);
        strike(0.0f, false, false);
        stop_and_settle();
    };
    line("Sunturn - the feel lab strip, pass J-2 (J5): the goal \"light them all\" played as a first-time player could");
    line("(60 frames per second, 2 steps a frame; times are lab time). The lamps that count: every lamp that is not");
    line("fixed and not Lokum's candle = the six posts; two burn at the start (post 1 18:30, post 4 07:10, older);");
    line("post 5 takes only 05:00-09:00, so the morning flame has to be carried from post 4 by a capped pole.");

    heading("0. start: zone 2's west end, the clock waits for the first strike", "g0_start");
    idle(0.5f);
    hud();
    lamps();

    heading("1. post 1: the first strike starts the clock; the capped pole takes 18:30 (a copy)", "g1_copy");
    strike(0.0f, false, false);
    stop_and_settle();
    hud();

    heading("2. post 2 from the ground: the pole gives 18:30", "g2_post2");
    sweep_at(56.15f);
    hud();

    heading("3. post 3 from the ground (when the pigeon has walked out of her arc)", "g3_post3");
    {
        // the rework: her shoulder at 1.076 m (ruling 3) brings the pigeon's walk into this arc; she waits for it
        go_to(59.35f, true);   // the west end of post 3's arc (59.30 - 60.40): clear of the pigeon at its east end
        face(1.0f);
        wait_for_pigeon(x(), 1.0f, 900);
        strike(0.0f, false, false);
        stop_and_settle();
    }
    hud();

    heading("4. past post 4 (left alone: its morning flame is the only one) to post 6", "g4_post6");
    sweep_at(69.35f);
    hud();
    lamps();

    heading("5. the cap (K) away from the lamps, then post 4 with the capped pole: it takes 07:10 (a copy)", "g5_cap_copy");
    {
        go_to(66.6f, true);
        stdemo::LabInput in;
        in.cap_pressed = true;
        in.cap_held = true;
        frame(in);
        frame(stdemo::LabInput());
        idle(0.2f);
        sweep_at(62.8f);
        lamps();
    }

    heading("6. post 5 takes the morning hour: every lamp burns; the sky slides to dusk, the bells ring", "g6_all_lit");
    sweep_at(stand_for(point_index("post_5.port"), 1.0f));   // the rework: the lower shoulder's arc (x 65.9 - 67.0)
    const bool done = lab_.goal().stage == stdemo::GoalStage::Done;
    const stdemo::LabGoal end = lab_.goal();
    idle(3.2f);
    hud();
    lamps();
    line("  round: " + std::string(done ? "done" : "NOT DONE") + " in " + st::fmt_int(static_cast<std::int64_t>(end.clock_steps)) + " steps (" +
         stdemo::goal_clock_text(end.clock_steps) + "), the sky at " + fixed(static_cast<double>(lab_.goal_sky_hour(9.0f)), 2) +
         " h from a 9.00 h start");

    heading("7. E: the round starts again (the lamps as the strip lays them, the pole capped, back at the start)", "g7_again");
    {
        stdemo::LabInput e;
        e.hands_pressed = true;
        e.hands_held = true;
        frame(e);
        idle(0.5f);
        hud();
        lamps();
    }
    const stdemo::LabGoal& g = lab_.goal();
    const bool again = g.stage == stdemo::GoalStage::Waiting && g.lit == 2 && g.total == 6 && g.rounds_done == 1 && g.best_steps >= 0 &&
                       !lab_.strike().pole.lit;
    line(std::string("\ngoal: ") + (done && again ? "every lamp lit, the round recorded, E started it again" : "INCOMPLETE"));
    line("lab digest at the end: " + stdemo::replay_hex(stdemo::lab_digest(lab_)) + " (exact " + stdemo::replay_hex(stdemo::lab_exact_digest(lab_)) + ")");
    return done && again ? 0 : 1;
}


// =================================================================================================
// Pass M (stage M-1): the showpiece of the breath
// =================================================================================================

void PlaythroughB::still(std::string_view mark) {
    lab_.mark(mark);
    mark_names_.push_back(std::string(mark));
    mark_steps_.push_back(lab_.steps());
    line("  [still " + std::string(mark) + " at " + fixed(static_cast<double>(lab_.steps()) / 120.0, 3) + " s, x " +
         fixed(static_cast<double>(x()), 2) + " y " + fixed(static_cast<double>(y()), 2) + "]");
}

void PlaythroughB::flow(std::vector<Beat>& beats, float x_stop, std::int32_t max_frames) {
    for (std::int32_t f = 0; f < max_frames && x() < x_stop; ++f) {
        // a beat counts when the breath linked its point; a beat she has passed is let go
        std::size_t cur = beats.size();
        for (std::size_t i = 0; i < beats.size(); ++i) {
            if (beats[i].done) continue;
            const st::Vec2 at = lab_.world().points[static_cast<std::size_t>(beats[i].point)].at;
            if (lab_.breath().alive && st::breath_visited(lab_.breath(), beats[i].point)) {
                beats[i].done = true;
                continue;
            }
            if (at.x < x() - (beats[i].plant ? 0.5f : 1.0f)) {
                beats[i].done = true;
                line("  (let go: " + lab_.world().points[static_cast<std::size_t>(beats[i].point)].id + ")");
                continue;
            }
            cur = i;
            break;
        }
        stdemo::LabInput in = move_in(1.0f);
        const st::BodyMotion& b = lab_.body();
        const bool idle_pole = lab_.strike().phase == st::StrikePhase::Idle;
        if (b.phase == st::BodyPhase::Grounded && lab_.strike().phase != st::StrikePhase::Vault) {
            ++flow_ground_frames_;
            // the step (A7.4): off again within 24 steps; when the next beat is iron to plant on, she runs on until
            // a running jump would come down on it (the rework: seen by trying the jump on a silent copy), as far as
            // the step allows
            bool go = true;
            std::int32_t hold = 18;
            if (cur < beats.size() && beats[cur].plant) {
                // the rework's jump is 2.4 m high held: iron near her is reached with a shorter hold
                const std::int32_t holds[4] = {18, 10, 6, 3};
                go = false;
                for (std::int32_t h = 0; h < 4 && !go; ++h) {
                    if (takeoff_reaches(beats[cur].point, holds[h])) {
                        go = true;
                        hold = holds[h];
                    }
                }
                go = go || flow_ground_frames_ >= 10;
            }
            if (go) {
                in.jump_pressed = true;
                in.jump_held = true;
                flow_jump_frames_ = hold;
            }
        } else {
            flow_ground_frames_ = 0;
            if (flow_jump_frames_ > 0) {
                in.jump_held = true;
                --flow_jump_frames_;
            }
        }
        if (b.phase == st::BodyPhase::Airborne && idle_pole && cur < beats.size()) {
            // the rework: a fluent player's moment for the beat, found by trying the press on a silent copy (the flight
            // runs on as the flow runs it: the stick forward, the jump held as long as it is held)
            const Beat& bt = beats[cur];
            const st::Vec2 top = lab_.world().points[static_cast<std::size_t>(bt.point)].at;
            bool near = false;
            if (bt.plant) {
                near = std::fabs(top.x - x()) < 2.5f && y() > top.y - 0.1f;
            } else {
                for (std::int32_t k = 2; k <= 14 && !near; k += 2) near = in_air_arc_ahead(bt.point, k);
            }
            if (near) {
                PlaythroughB c(*this);
                c.detach();
                const std::size_t seen = c.sevents_.size();
                stdemo::LabInput t = in;
                t.down = bt.plant;
                t.strike_pressed = true;
                t.strike_held = true;
                c.frame(t);
                bool hit = false;
                for (std::int32_t i = 0; i < (bt.plant ? 60 : 20) && !hit && c.lab_.body().phase == st::BodyPhase::Airborne; ++i) {
                    for (std::size_t e = seen; e < c.sevents_.size(); ++e) {
                        const st::StrikeEvent& ev = c.sevents_[e].e;
                        const bool want = bt.plant ? ev.kind == st::StrikeEventKind::PlantResolve : ev.kind == st::StrikeEventKind::Contact;
                        hit = hit || (want && ev.point == bt.point);
                    }
                    stdemo::LabInput n = move_in(1.0f);
                    if (c.flow_jump_frames_ > 0) {
                        n.jump_held = true;
                        --c.flow_jump_frames_;
                    }
                    c.frame(n);
                }
                if (hit) {
                    in = t;
                }
            }
        }
        frame(in);
    }
}

std::int32_t PlaythroughB::play_breath() {
    breath_verbose_ = true;
    // pass O: the stills of the close strips' key pictures (steps of this play, which is deterministic; feel lab pass O)
    // (round 2: s2_vault_bow, the vault's pivot at the pole's deepest bow, vault step 20)
    // (the rework: their steps come from the play's events: watch_* below, PlaythroughB::report)
    due_steps_.clear();
    due_names_.clear();
    due_next_ = 0;
    auto pt = [&](std::string_view id) { return point_index(id); };
    line("Sunturn - the feel lab strip, pass M stage M-1: the showpiece of the breath (tek nefes), played as a fluent");
    line("player could (60 frames per second, 2 steps a frame; times are lab time). Every link is a line; the place's");
    line("answers (links 4, 8, 12, 16) and the exhale are log lines until stage M-2 draws them. Nothing here is shown");
    line("to the player as a number (A7.10).");

    heading("0. start: zone 2's west end (the phase B start; the friends' build begins here)", "s0_start");
    idle(0.5f);

    // ---------------------------------------------------------------------------------------------
    heading("1. a beginner's breath: one jump, post 1's port struck in the air, a landing (one link, and it ends)", "s1_beginner");
    bool beginner = false;
    {
        const std::int32_t port = pt("post_1.port");
        go_to(53.1f, true);
        face(1.0f);
        stdemo::LabInput in;
        in.jump_pressed = true;
        in.jump_held = true;
        frame(in);
        in.jump_pressed = false;
        until(0.0f, 30, [&]() { return lab_.body().vel.y < 2.5f; });
        still("s1_struck");
        watch_contact_ = true;
        strike(0.0f, false, false);
        until(0.0f, 20, [&]() { return st::breath_visited(lab_.breath(), port); });
        const std::size_t rows = breath_rows_.size();
        wait_grounded(2.0f);
        until(0.0f, 40, [&]() { return breath_rows_.size() > rows; });
        still("s1_exhale");
        beginner = breath_rows_.size() > rows && breath_rows_.back().links == 1;
        stop_and_settle();
    }

    // ---------------------------------------------------------------------------------------------
    heading("2. the vault over bollard 1 onto post 2's bar, then its bracket and its crown: the upper route", "s2_vault");
    bool vaulted = false;
    bool upper = false;
    {
        auto sec = [&pt](PlaythroughB& p, float plant_x, bool& vaulted_out, bool& upper_out) {
            const std::int32_t bar = pt("post_2.bar");
            const std::int32_t bracket = pt("post_2.bracket");
            const std::int32_t crown = pt("post_2.crown");
            p.go_to(52.9f, true);
            p.face(1.0f);
            p.run_until(plant_x, 1.0f);
            const std::int32_t vaults_before = p.lab_.measures().vaults;
            p.watch_vault_plant_ = true;
            p.strike(1.0f, true, true);
            p.still("s2_vault_plant");
            vaulted_out = p.lab_.measures().vaults > vaults_before;
            // an ordinary vault (no jump held): its flight comes down onto the bar
            p.until(1.0f, 40, [&]() { return p.lab_.body().phase == st::BodyPhase::Airborne; });
            p.still("s2_vault_release");
            const std::int32_t r0 = p.lab_.measures().plant_resolves;
            p.plant_when(bar, false, true, 1.0f, 60);
            p.until(1.0f, 40, [&]() { return p.lab_.measures().plant_resolves > r0; });
            p.still("s2_bar");
            // she lets the stick go in the air: she stops within the capsule's reach of the bracket's arm and of the crown
            // above the bar; the plant takes the highest iron it finds (A3.1), so off a perfect bar it is the crown, off an
            // ordinary one the bracket (the rework: v1.0's air control drags her to a stop when the stick is let go; the press comes when it lands
            // the plant on the crown or the bracket)
            p.plant_either_when(crown, bracket, true, 0.0f, 60);
            p.until(0.0f, 40, [&]() { return p.lab_.measures().plant_resolves > r0 + 1; });
            const bool on_crown = st::breath_visited(p.lab_.breath(), crown);
            const bool on_bracket = st::breath_visited(p.lab_.breath(), bracket);
            p.still(on_crown ? "s2_crown" : "s2_bracket");
            upper_out = st::breath_visited(p.lab_.breath(), bar) && (on_crown || on_bracket);
            const std::int32_t high = on_crown ? crown : bracket;
            float top = p.y();
            p.until(0.0f, 80, [&]() {
                top = st::max_of(top, p.y());
                return p.lab_.body().vel.y <= 0.0f;
            });
            p.still("s2_upper_apex");
            p.line("  the upper route: post 2's bar, then its " + std::string(on_crown ? "crown" : (on_bracket ? "bracket" : "NOTHING")) +
                   "; apex feet " + fixed(static_cast<double>(top), 2) + " (that iron's top + 1.00 / 1.35 = " +
                   fixed(static_cast<double>(p.lab_.world().points[static_cast<std::size_t>(high)].at.y + 1.0f), 2) + " / " +
                   fixed(static_cast<double>(p.lab_.world().points[static_cast<std::size_t>(high)].at.y + 1.35f), 2) + ")");
            p.wait_grounded(3.0f);
            p.stop_and_settle();
        };
        if (std::getenv("FEEL_PLAN") != nullptr) {   // TEMPORARY
            std::string hits;
            for (std::int32_t k = 0; k <= 50; ++k) {
                const float px = 53.0f + 0.05f * static_cast<float>(k);
                PlaythroughB c(*this);
                c.detach();
                bool v = false;
                bool u = false;
                sec(c, px, v, u);
                if (v && u) hits += fixed(static_cast<double>(px), 2) + " ";
            }
            std::fprintf(stderr, "plan s2: %s\n", hits.c_str());
        }
        // full speed, then down + X where the vault's flight comes down onto the bar (it passes over bollard 1). The
        // rework: at 6.0 m/s the plant and the pivot carry her 1.6 m (32 steps) and the flight is the rework's (apex
        // 2.08 m)
        const char* ev = std::getenv("FEEL_S2");
        sec(*this, ev != nullptr ? static_cast<float>(std::atof(ev)) : 53.6f, vaulted, upper);
    }

    // ---------------------------------------------------------------------------------------------
    heading("3. the long line through zone 2: every port, the bollards and the bars, the bell, the signs; one breath", "s3_long_line");
    std::int32_t long_links = 0;
    {
        go_to(52.6f, true);
        face(1.0f);
        std::vector<Beat> beats;
        auto add = [&](std::string_view id, bool plant) {
            Beat b;
            b.point = pt(id);
            b.plant = plant;
            b.lead = 30;
            if (b.point >= 0) beats.push_back(b);
        };
        // a post's port is swept on the rise toward it, then its bar is planted on (from the bar the port is behind
        // her); bollards and bars are planted ordinary (an early press: the bounce that reaches the next iron)
        add("post_1.port", false);
        add("bollard_1.top", true);
        add("post_2.port", false);
        add("post_2.bar", true);
        add("bollard_2.top", true);
        add("post_3.port", false);
        add("post_3.bar", true);
        add("bell.bell", false);
        add("post_4.port", false);
        add("bollard_3.top", true);
        add("post_5.port", false);
        add("post_5.bar", true);
        add("bollard_4.top", true);
        add("post_6.port", false);
        add("post_6.bar", true);
        add("sign_1.sign", false);
        add("sign_2.sign", false);
        add("bollard_5.top", true);
        add("sign_3.sign", false);
        add("bollard_6.top", true);
        add("lane_bell.bell", false);
        add("sign_4.sign", false);
        const std::size_t rows = breath_rows_.size();
        const std::int32_t answers_before = lab_.measures().answers;
        bool marked4 = false;
        bool marked8 = false;
        bool marked12 = false;
        bool marked16 = false;
        // run a few steps first (the line begins at a run)
        flow_jump_frames_ = 0;
        flow_ground_frames_ = 0;
        watch_bollard_ = true;
        for (std::int32_t i = 0; i < 10; ++i) frame(move_in(1.0f));
        for (std::int32_t chunk = 0; chunk < 80 && x() < 82.0f; ++chunk) {
            flow(beats, 82.0f, 10);
            if (!marked4 && lab_.measures().answers > answers_before) {
                still("s3_answer_4");
                marked4 = true;
            }
            if (!marked8 && lab_.measures().answers > answers_before + 1) {
                still("s3_answer_8");
                marked8 = true;
            }
            if (!marked12 && lab_.measures().answers > answers_before + 2) {
                still("s3_answer_12");
                marked12 = true;
            }
            if (!marked16 && lab_.measures().answers > answers_before + 3) {
                still("s3_answer_16");
                marked16 = true;
            }
        }
        // she stands still: the exhale (the stills of the landing that ends the line: + 2, + 10, + 30 steps)
        watch_landing_ = !grounded();
        wait_grounded(2.0f);
        until(0.0f, 60, [&]() { return breath_rows_.size() > rows; });
        still("s3_exhale");
        for (std::size_t i = rows; i < breath_rows_.size(); ++i) long_links = st::max_of(long_links, breath_rows_[i].links);
        stop_and_settle();
    }

    // ---------------------------------------------------------------------------------------------
    heading("4. the vault gap east of the signs: an ordinary vault over the 3.0 m gap, then a perfect one to the upper landing 3.6 m out", "s4_vault_gap");
    bool gap_ordinary = false;
    bool gap_perfect = false;
    {
        const stdemo::Strip& vs = lab_.strip();
        // onto the terrace from the west with a running jump, then down + X where the release comes at the lip
        // (offset: how far past the plant point 1.6 m before the lip she plants; jump: the held jump at the
        // pole's vertical, 9 frames after the plant frame)
        auto vault_from_terrace = [&](float offset, bool jump, std::string_view mark) {
            go_to(vs.vault_lip_x - 5.5f, true);
            face(1.0f);
            running_jump(vs.vault_lip_x - 4.9f, 0.3f);
            wait_grounded(2.0f);
            // the rework: at 6.0 m/s the plant and the pivot (32 steps) carry her 1.6 m (pass J's 1.28 m at 4.8 m/s)
            until(1.0f, 120, [&]() { return x() >= vs.vault_lip_x - 1.6f + offset; });
            strike(1.0f, true, true);
            still(mark);
            for (std::int32_t i = 0; i < 8; ++i) frame(move_in(1.0f));
            stdemo::LabInput in = move_in(1.0f);
            if (jump) {
                in.jump_pressed = true;
                in.jump_held = true;
            }
            frame(in);
            until(1.0f, 40, [&]() { return lab_.body().phase == st::BodyPhase::Airborne; });
            const float left_x = x();
            // the stick held forward through the flight (v1.0's air control drags her to a stop when it is let go)
            until(1.0f, 180, [&]() { return lab_.body().phase != st::BodyPhase::Airborne; });
            line("  left the ground at x " + fixed(static_cast<double>(left_x), 2) + " (the lip + " +
                 fixed(static_cast<double>(left_x - vs.vault_lip_x), 2) + "), came down at x " + fixed(static_cast<double>(x()), 2) + " y " +
                 fixed(static_cast<double>(y()), 2));
            stop_and_settle();
        };
        vault_from_terrace(0.0f, false, "s4_ordinary_plant");
        gap_ordinary = y() > vs.vault_low_y - 0.05f && y() < vs.vault_low_y + 0.05f;
        line(std::string("  the ordinary vault cleared the 3.0 m gap onto the lower landing: ") + (gap_ordinary ? "yes" : "NO"));
        // back west: the v1.0 strip has a chasm under the gap (pass M walked back along the street there), so from the
        // lower landing's east end she runs west and jumps from its lip back over the chasm onto the terrace
        go_to(vs.vault_upper_x - 0.25f, true);   // her box stops 0.18 m short of the upper landing's 0.35 m riser
        face(-1.0f);
        {
            const float target = vs.vault_far_x + 0.15f;
            std::int32_t guard = 0;
            while (x() > target && guard++ < 200) frame(move_in(-1.0f));
            stdemo::LabInput in = move_in(-1.0f);
            in.jump_pressed = true;
            in.jump_held = true;
            frame(in);
            in.jump_pressed = false;
            for (std::int32_t i = 0; i < 18 && !grounded(); ++i) frame(in);
            until(-1.0f, 120, [&]() { return grounded(); });
            stop_and_settle();
            line("  back over the chasm: feet x " + fixed(static_cast<double>(x()), 2) + " y " + fixed(static_cast<double>(y()), 2) +
                 " (the terrace is x 93.5 - 97.5 at y 0.14)");
        }
        vault_from_terrace(0.15f, true, "s4_perfect_plant");
        still("s4_upper_landing");
        gap_perfect = x() >= vs.vault_upper_x - 0.25f && y() > vs.vault_top_y - 0.05f;
        line(std::string("  the perfect vault reached the upper landing 3.6 m out: ") + (gap_perfect ? "yes" : "NO"));
    }

    heading("end", "s9_end");
    idle(0.5f);
    line("");
    line("breaths that ended with a link (links, top speed while it lived, lab seconds):");
    for (const BreathRow& r : breath_rows_) {
        line("  " + st::fmt_int(r.links) + (r.links == 1 ? " link " : " links ") + fixed(static_cast<double>(r.top_speed), 3) + " m/s  " +
             fixed(static_cast<double>(r.from) / 120.0, 3) + " - " + fixed(static_cast<double>(r.to) / 120.0, 3) + " s");
    }
    line(std::string("the beginner's breath (1 link): ") + (beginner ? "yes" : "NO"));
    line(std::string("the vault: ") + (vaulted ? "yes" : "NO") + "; the upper route (the bar, then the bracket or the crown): " + (upper ? "yes" : "NO"));
    line("the long line: " + st::fmt_int(long_links) + " links in one breath" + (long_links >= 16 ? " (sixteen reached)" : ""));
    line(std::string("the vault gap: ordinary onto the lower landing ") + (gap_ordinary ? "yes" : "NO") + ", perfect onto the upper landing " +
         (gap_perfect ? "yes" : "NO"));
    std::string m;
    stdemo::append_measures(m, lab_.measures());
    out_ += m;
    if (!quiet_) std::fwrite(m.data(), 1, m.size(), stdout);
    line("lab digest at the end: " + stdemo::replay_hex(stdemo::lab_digest(lab_)) + " (exact " + stdemo::replay_hex(stdemo::lab_exact_digest(lab_)) + ")");
    return beginner && vaulted && upper && long_links >= 8 && gap_ordinary && gap_perfect ? 0 : 1;
}

}  // namespace feel_script
