// st_strike.cpp - the strike and the plant (see st_strike.h). Rule numbers are ACTION.md's.
#include "st_strike.h"

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>
#include <string_view>
#include <vector>

#include "st_json.h"
#include "st_str.h"

namespace st {

// Named namespace (not anonymous): Unreal may compile core files in one unity blob.
namespace strike_detail {

constexpr float two_pi = 6.28318530718f;
constexpr float ln_twenty = 2.99573227355f;   // the swing decays to 5 % (1/20) in swing_decay seconds
constexpr float resolve_under = 0.10f;         // [lab] m: feet this far below the iron's top still resolve
                                               // (more than a step's fall at terminal speed, 0.079 m)
constexpr std::int32_t soft_glint_samples = 4;

std::size_t idx(std::int32_t i) { return static_cast<std::size_t>(i); }

bool hour_in_window(std::int32_t hour, std::int32_t from, std::int32_t to) {
    if (from < 0 || to < 0) return true;
    if (hour < 0) return false;
    if (from <= to) return hour >= from && hour < to;
    return hour >= from || hour < to;   // wraps at midnight
}

bool lamp_accepts(const StrikeLamp& lamp, std::int32_t hour) {
    return hour_in_window(hour, lamp.takes_from_min, lamp.takes_to_min);
}

// A2.2 the category order: karaltı > port > bell > iron (a sign is iron).
std::int32_t category_rank(StrikeKind k) {
    switch (k) {
        case StrikeKind::Port: return 1;
        case StrikeKind::Bell: return 2;
        case StrikeKind::Iron:
        case StrikeKind::Sign: return 3;
        case StrikeKind::Hook:
        case StrikeKind::Socket: return -1;   // never sweep targets
    }
    return -1;
}

StrikeTargetKind target_of(StrikeKind k) {
    switch (k) {
        case StrikeKind::Port: return StrikeTargetKind::Port;
        case StrikeKind::Bell: return StrikeTargetKind::Bell;
        case StrikeKind::Sign: return StrikeTargetKind::Sign;
        case StrikeKind::Iron:
        case StrikeKind::Hook:
        case StrikeKind::Socket: return StrikeTargetKind::Iron;
    }
    return StrikeTargetKind::Iron;
}

bool sweep_candidate(const StrikeWorld& w, std::int32_t i) {
    const StrikePoint& pt = w.points[idx(i)];
    if (!pt.sweep || !pt.present || pt.bird) return false;
    if (category_rank(pt.kind) < 0) return false;
    if (pt.kind == StrikeKind::Port && (pt.lamp < 0 || idx(pt.lamp) >= w.lamps.size())) return false;
    if (!std::isfinite(pt.at.x) || !std::isfinite(pt.at.y)) return false;
    return true;
}

bool plant_candidate(const StrikePoint& pt) {
    return pt.plant && pt.present && !pt.bird && std::isfinite(pt.at.x) && std::isfinite(pt.at.y);
}

Vec2 local_of(const SweepArc& a, Vec2 p) {
    return Vec2{(p.x - a.shoulder.x) * static_cast<float>(a.facing), p.y - a.shoulder.y};
}

float seg_distance(Vec2 p, Vec2 a, Vec2 b) {
    const Vec2 ab = b - a;
    const float l2 = length_sq(ab);
    float t = l2 > 0.0f ? dot(p - a, ab) / l2 : 0.0f;
    t = clamp01(t);
    return length(p - (a + ab * t));
}

void emit(StrikeEvents& out, StrikeEventKind kind, StrikeTargetKind target, StrikeContact contact, std::uint32_t step,
          Vec2 at, float strength, std::int32_t point, bool airborne, std::int32_t hour, bool perfect = false) {
    StrikeEvent e;
    e.kind = kind;
    e.target = target;
    e.contact = contact;
    e.step = step;
    e.at = at;
    e.strength = clamp01(strength);
    e.point = point;
    e.airborne = airborne;
    e.hour_min = hour;
    e.perfect = perfect;   // set before the push: a full list drops the event whole, never moves its flag
    out.push(e);
}

struct Fnv {
    std::uint64_t h = 14695981039346656037ull;
    void byte(std::uint8_t c) {
        h ^= static_cast<std::uint64_t>(c);
        h *= 1099511628211ull;
    }
    void u32(std::uint32_t v) {
        for (std::int32_t k = 0; k < 4; ++k) byte(static_cast<std::uint8_t>((v >> (8 * k)) & 0xFFu));
    }
    void i32(std::int32_t v) { u32(static_cast<std::uint32_t>(v)); }
    void f(float v) {
        std::uint32_t bits = 0;
        std::memcpy(&bits, &v, sizeof bits);
        u32(bits);
    }
    void b(bool v) { byte(v ? 1u : 0u); }
    void v2(Vec2 v) {
        f(v.x);
        f(v.y);
    }
};

void put_bits(std::string& out, float v) {
    std::uint32_t bits = 0;
    std::memcpy(&bits, &v, sizeof bits);
    const char* hex = "0123456789abcdef";
    for (std::int32_t k = 7; k >= 0; --k) out += hex[(bits >> (4 * k)) & 0xFu];
}

// Resizes the per-point arrays when the world's point count changed (allocates only then).
void fit(StrikeState& s, const StrikeWorld& w) {
    const std::size_t n = w.points.size();
    if (s.hitched.size() == n && s.in_reach.size() == n && s.glint_left.size() == n && s.soft_glint.size() == n &&
        s.swing_angle.size() == n && s.swing_vel.size() == n) {
        return;
    }
    s.hitched.assign(n, 0);
    s.in_reach.assign(n, 0);
    s.glint_left.assign(n, 0);
    s.soft_glint.assign(n, 0);
    s.swing_angle.assign(n, 0.0f);
    s.swing_vel.assign(n, 0.0f);
}

bool swings(StrikeKind k) { return k == StrikeKind::Port || k == StrikeKind::Bell || k == StrikeKind::Sign; }

void step_swings(StrikeState& s, const FeelStrike& p) {
    const float w0 = two_pi * p.swing_frequency;
    const float zw = p.swing_decay > 0.0f ? ln_twenty / p.swing_decay : 0.0f;
    for (std::size_t i = 0; i < s.swing_angle.size(); ++i) {
        float th = s.swing_angle[i];
        float v = s.swing_vel[i];
        if (th == 0.0f && v == 0.0f) continue;
        v += (-w0 * w0 * th - 2.0f * zw * v) * body_step_dt;
        th += v * body_step_dt;
        if (std::fabs(th) < 1e-5f && std::fabs(v) < 1e-4f) {
            th = 0.0f;
            v = 0.0f;
        }
        s.swing_angle[i] = th;
        s.swing_vel[i] = v;
    }
}

// Standing at a lit lamp the cap held can put out (2.2, R10, A13.1).
bool put_out_eligible(const BodyMotion& b, const StrikeLamp& lamp, const FeelStrike& p) {
    if (!lamp.lit || lamp.fixed) return false;
    if (b.phase != BodyPhase::Grounded) return false;
    if (std::fabs(b.vel.x) >= p.standing_speed) return false;
    if (std::fabs(lamp.flame.x - b.pos.x) > p.put_out_range) return false;
    const float dy = lamp.flame.y - b.pos.y;
    return dy <= p.put_out_height && dy >= -p.put_out_range;
}

std::int32_t nearest_put_out_lamp(const BodyMotion& b, const StrikeWorld& w, const FeelStrike& p) {
    std::int32_t best = -1;
    float best_d = 0.0f;
    for (std::size_t i = 0; i < w.lamps.size(); ++i) {
        if (!put_out_eligible(b, w.lamps[i], p)) continue;
        const float d = std::fabs(w.lamps[i].flame.x - b.pos.x);
        if (best < 0 || d < best_d) {
            best = static_cast<std::int32_t>(i);
            best_d = d;
        }
    }
    return best;
}

std::int32_t port_of_lamp(const StrikeWorld& w, std::int32_t lamp) {
    for (std::size_t i = 0; i < w.points.size(); ++i) {
        if (w.points[i].kind == StrikeKind::Port && w.points[i].lamp == lamp) return static_cast<std::int32_t>(i);
    }
    return -1;
}

Vec2 shoulder_of(const BodyMotion& b, const FeelStrike& p) { return Vec2{b.pos.x, b.pos.y + p.shoulder_height}; }

void do_cap(StrikeState& s, const BodyMotion& b, const FeelStrike& p, StrikeEvents& out) {
    s.pole.lit = false;
    s.pole.hour_min = -1;
    s.cap_anim_left = p.cap_steps;
    emit(out, StrikeEventKind::Cap, StrikeTargetKind::Pole, StrikeContact::None, b.step, shoulder_of(b, p), 1.0f, -1,
         !body_grounded(b), -1);
}

// 2.2 / A6.1: a cap press still waiting to be told tap from hold is a tap once the pole is about to meet
// anything: the hood closes first, then the pole meets the lamp capped (a copy, never an overwrite).
// Called when a strike starts and on every sweep step that may make the contact (finding 0).
void resolve_waiting_cap_as_tap(StrikeState& s, const BodyMotion& b, const FeelStrike& p, StrikeEvents& out) {
    if (!s.cap_holding) return;
    s.cap_holding = false;
    s.cap_hold_steps = 0;
    s.cap_lamp = -1;
    do_cap(s, b, p, out);
}

// R3: the cap that waited for a sweep's meeting (cap_after_meeting) closes the hood now: after the contact,
// a whiff or a check-swing. A tap: a chord's cap is never a put-out.
void release_cap_after_meeting(StrikeState& s, const BodyMotion& b, const FeelStrike& p, StrikeEvents& out) {
    if (!s.cap_after_meeting) return;
    s.cap_after_meeting = false;
    do_cap(s, b, p, out);
}

// R3: a sweep is in flight from its press until its contact (or its whiff at the end of the active steps).
bool sweep_in_flight(const StrikeState& s, const FeelStrike& p) {
    return s.phase == StrikePhase::Sweep && !s.connected && s.phase_steps <= p.sweep_startup_steps + p.sweep_active_steps;
}

// 2.2 a fresh cap press (no hold waiting): in the air or away from lamps it caps at once; standing at a lit
// lamp it waits to be told tap from hold.
void cap_press(StrikeState& s, const BodyMotion& b, const FeelStrike& p, StrikeWorld& w, StrikeEvents& out) {
    const std::int32_t lamp = nearest_put_out_lamp(b, w, p);
    if (lamp < 0) {
        do_cap(s, b, p, out);
        return;
    }
    s.cap_holding = true;
    s.cap_hold_steps = 1;
    s.cap_lamp = lamp;
    if (s.cap_hold_steps >= p.put_out_steps) {
        StrikeLamp& l = w.lamps[idx(s.cap_lamp)];
        const std::int32_t hour = l.hour_min;
        l.lit = false;
        l.hour_min = -1;
        emit(out, StrikeEventKind::PutOut, StrikeTargetKind::Port, StrikeContact::None, b.step, l.flame, 1.0f,
             port_of_lamp(w, s.cap_lamp), false, hour);
        s.cap_holding = false;
        s.cap_hold_steps = 0;
        s.cap_lamp = -1;
    }
}

// 2.2 the cap: a tap caps the pole (in the air at once); standing at a lit lamp the press waits to be
// told: held put_out_steps it puts the lamp out (no meeting first), released sooner it caps.
// R3: with a lit pole a fresh press is not acted on here: step_strike decides it after this step's strike
// (press_later), so a cap on a sweep's press step counts as pressed after it.
void step_cap(StrikeState& s, const BodyMotion& b, const BodyInput& in, const FeelStrike& p, StrikeWorld& w,
              StrikeEvents& out, bool& press_later) {
    press_later = false;
    if (s.cap_anim_left > 0) --s.cap_anim_left;
    const bool pressed = in.cap_pressed || s.cap_pending;
    s.cap_pending = false;
    if (!s.cap_holding && pressed && s.pole.lit) {
        press_later = true;
        return;
    }
    if (s.cap_holding) {
        const bool lamp_ok = s.cap_lamp >= 0 && idx(s.cap_lamp) < w.lamps.size();
        if (!in.cap_held || !lamp_ok || !put_out_eligible(b, w.lamps[idx(s.cap_lamp)], p)) {
            // released before the hold (a tap), or she left the lamp: the hood closes on her own wick
            s.cap_holding = false;
            s.cap_hold_steps = 0;
            s.cap_lamp = -1;
            do_cap(s, b, p, out);
            return;
        }
        ++s.cap_hold_steps;
    } else if (pressed) {
        const std::int32_t lamp = nearest_put_out_lamp(b, w, p);
        if (lamp < 0) {
            do_cap(s, b, p, out);
            return;
        }
        s.cap_holding = true;
        s.cap_hold_steps = 1;
        s.cap_lamp = lamp;
    } else {
        return;
    }
    if (s.cap_hold_steps >= p.put_out_steps) {
        StrikeLamp& lamp = w.lamps[idx(s.cap_lamp)];
        const std::int32_t hour = lamp.hour_min;
        lamp.lit = false;
        lamp.hour_min = -1;
        emit(out, StrikeEventKind::PutOut, StrikeTargetKind::Port, StrikeContact::None, b.step, lamp.flame, 1.0f,
             port_of_lamp(w, s.cap_lamp), false, hour);
        s.cap_holding = false;
        s.cap_hold_steps = 0;
        s.cap_lamp = -1;
    }
}

// 2.5 / the rework, section 4: "the recovery of any strike ... can be cancelled by a jump or a dash from their first
// step": a ground, coyote or double jump, or a dash, on this step.
bool jumped_this_step(const BodyEvents& ev) {
    for (std::int32_t i = 0; i < ev.count; ++i) {
        const BodyEvent& e = ev.items[idx(i)];
        if (e.kind == BodyEventKind::Dashed) return true;
        if (e.kind != BodyEventKind::TookOff) continue;
        if (e.detail == static_cast<std::uint8_t>(TakeoffKind::Jump) ||
            e.detail == static_cast<std::uint8_t>(TakeoffKind::CoyoteJump) ||
            e.detail == static_cast<std::uint8_t>(TakeoffKind::DoubleJump)) {
            return true;
        }
    }
    return false;
}

float contact_strength(const SweepArc& a, float angle, const FeelStrike& p) {
    const float half = max_of(a.centre_deg - a.lo_deg, a.hi_deg - a.centre_deg);
    const float k = half > 0.0f ? clamp01(std::fabs(angle - a.centre_deg) / half) : 0.0f;
    return lerp(1.0f, p.edge_strength, k);
}

// A2.4 - A2.6, A6: the contact of a sweep with its chosen target, on the contact step.
void resolve_contact(StrikeState& s, BodyMotion& body, const SweepArc& arc, const SweepChoice& c, const FeelStrike& p,
                     StrikeWorld& w, StrikeEvents& out) {
    const bool air = !body_grounded(body);
    const float strength = contact_strength(arc, c.angle_deg, p);
    s.last_choice = c;
    if (c.kind == StrikeTargetKind::Karalti) {
        const StrikeKaralti& k = w.karaltilar[idx(c.karalti)];
        const bool right = s.pole.lit && k.right_from_min >= 0 && hour_in_window(s.pole.hour_min, k.right_from_min, k.right_to_min);
        // A11.6 / A11.8: no hit-stop, no hitch here; phase D answers it.
        emit(out, StrikeEventKind::Contact, StrikeTargetKind::Karalti,
             right ? StrikeContact::KaraltiLift : StrikeContact::KaraltiWrongHour, body.step, k.head, strength, -1, air,
             s.pole.lit ? s.pole.hour_min : -1);
        return;
    }
    const std::int32_t i = c.point;
    const StrikePoint& pt = w.points[idx(i)];
    switch (pt.kind) {
        case StrikeKind::Port: {
            StrikeLamp& lamp = w.lamps[idx(pt.lamp)];
            const MeetingResult r = apply_meeting(s.pole, lamp, body.step);
            if (r.contact == StrikeContact::Refused) {
                emit(out, StrikeEventKind::Refuse, StrikeTargetKind::Port, StrikeContact::Refused, body.step, pt.at, strength, i,
                     air, -1);
            } else {
                emit(out, StrikeEventKind::Contact, StrikeTargetKind::Port, r.contact, body.step, pt.at, strength, i, air,
                     r.hour_min);
            }
            // R1.4 as changed: the taker is kindled on this step (the youngest flame in play).
            if (r.lamp_kindled) {
                emit(out, StrikeEventKind::Kindle, StrikeTargetKind::Port, StrikeContact::None, body.step, lamp.flame, 1.0f, i,
                     air, r.hour_min);
            }
            if (r.pole_kindled) {
                emit(out, StrikeEventKind::Kindle, StrikeTargetKind::Pole, StrikeContact::None, body.step, pt.at, 1.0f, -1, air,
                     r.hour_min);
            }
            break;
        }
        case StrikeKind::Bell:
            emit(out, StrikeEventKind::Contact, StrikeTargetKind::Bell, StrikeContact::Bell, body.step, pt.at, strength, i, air, -1);
            break;
        case StrikeKind::Sign:
            emit(out, StrikeEventKind::Contact, StrikeTargetKind::Sign, StrikeContact::Sign, body.step, pt.at, strength, i, air, -1);
            break;
        case StrikeKind::Iron:
        case StrikeKind::Hook:
        case StrikeKind::Socket:
            emit(out, StrikeEventKind::Contact, StrikeTargetKind::Iron, StrikeContact::Iron, body.step, pt.at, strength, i, air, -1);
            break;
    }
    if (swings(pt.kind)) s.swing_vel[idx(i)] += p.swing_impulse * static_cast<float>(s.sweep_facing);
    // A2.6 the hitch: airborne, a connect with a fixture lifts her, once per fixture per breath.
    if (air && body.phase == BodyPhase::Airborne && s.hitched[idx(i)] == 0) {
        s.hitched[idx(i)] = 1;
        if (body.vel.y < p.hitch_vy) {
            body.vel.y = p.hitch_vy;
            body.arc = ArcKind::Fixed;   // A1.5: a hitch sets its arc and is never cut
        }
        emit(out, StrikeEventKind::Hitch, target_of(pt.kind), StrikeContact::None, body.step, pt.at, 1.0f, i, true, -1);
    }
}

void begin_gather(StrikeState& s, const BodyMotion& body, const StrikeWorld& w, std::int32_t living, StrikeEvents& out) {
    const StrikeLiving& l = w.living[idx(living)];
    emit(out, StrikeEventKind::CheckSwing, StrikeTargetKind::Living, StrikeContact::None, body.step, l.at, 1.0f, -1,
         !body_grounded(body), -1);
    s.phase = StrikePhase::Gather;
    s.phase_steps = 0;
    s.latched = -1;
    s.latch_steps = 0;
}

// Returns true when the sweep ended on this step.
bool advance_sweep(StrikeState& s, BodyMotion& body, bool jumped, const FeelStrike& p, StrikeWorld& w, StrikeEvents& out) {
    ++s.phase_steps;
    const std::int32_t k = s.phase_steps;
    const std::int32_t act_end = p.sweep_startup_steps + p.sweep_active_steps;
    if (k <= p.sweep_startup_steps) return false;
    if (k <= act_end) {
        const SweepArc arc = make_sweep_arc(body.pos, s.sweep_facing, s.sweep_air, body.vel.y, p);
        if (!s.connected) {
            resolve_waiting_cap_as_tap(s, body, p, out);   // a cap pressed during the startup (finding 0)
            const SweepChoice c = choose_sweep_target(arc, w, s.pole, motion_of(body, p), p);
            if (c.kind == StrikeTargetKind::Living) {
                begin_gather(s, body, w, c.living, out);
                release_cap_after_meeting(s, body, p, out);   // R3: no meeting comes
                return false;
            }
            if (c.kind != StrikeTargetKind::None) {
                resolve_contact(s, body, arc, c, p, w, out);
                s.connected = true;
                release_cap_after_meeting(s, body, p, out);   // R3: the meeting first, then the hood
            }
        }
        if (k == act_end && !s.connected) {
            // A2.7 a whiff: cloth and air only
            const Vec2 d = det_dir_from_deg(arc.centre_deg);
            const Vec2 at{arc.shoulder.x + d.x * arc.radius * static_cast<float>(arc.facing), arc.shoulder.y + d.y * arc.radius};
            emit(out, StrikeEventKind::Whiff, StrikeTargetKind::None, StrikeContact::None, body.step, at, 0.0f, -1,
                 !body_grounded(body), -1);
            release_cap_after_meeting(s, body, p, out);   // R3: no meeting came
        }
        return false;
    }
    const std::int32_t r = k - act_end;
    if (jumped || r >= p.sweep_recovery_steps) {   // 2.5: a jump cancels the recovery
        s.phase = StrikePhase::Idle;
        s.phase_steps = 0;
        return true;
    }
    return false;
}

void end_plant(StrikeState& s) {
    s.phase = StrikePhase::Idle;
    s.phase_steps = 0;
    s.latched = -1;
    s.latch_steps = 0;
}

// A3. Returns true when the plant ended on this step (the strike is usable again on the next one).
bool advance_plant(StrikeState& s, BodyMotion& body, const BodyTuning& bt, const FeelStrike& p, StrikeWorld& w,
                   BodyEvents& body_events, StrikeEvents& out) {
    ++s.phase_steps;
    if (body.phase != BodyPhase::Airborne) {   // she landed (elsewhere), or a mantle / a void cut took her
        end_plant(s);
        return true;
    }
    // A10.3 (plant): a living thing inside the capsule + margin, seeking or latched: she gathers the
    // pole and makes no contact.
    for (std::size_t li = 0; li < w.living.size(); ++li) {
        const StrikeLiving& l = w.living[li];
        if (!l.present) continue;
        if (distance_to_capsule(body.pos, l.at, p) - l.radius <= p.check_swing_margin) {
            begin_gather(s, body, w, static_cast<std::int32_t>(li), out);
            return false;
        }
    }
    if (s.latched < 0) {
        const std::int32_t iron = find_plant_iron(w, body.pos, p);
        if (iron >= 0) {
            s.latched = iron;
            s.latch_steps = 0;
            emit(out, StrikeEventKind::PlantLatch, StrikeTargetKind::Iron, StrikeContact::None, body.step, w.points[idx(iron)].at,
                 1.0f, iron, true, -1);
        } else if (s.phase_steps >= p.plant_startup_steps + p.plant_seek_steps) {
            end_plant(s);   // A3.1: none found; she simply falls
            return true;
        } else {
            // Still seeking. A new press is NOT eaten here: if this seek finds nothing, the press
            // (still inside the body's strike buffer) fires on the step after it ends. A press made
            // once iron is latched is consumed below (no mashing for the grade).
            return false;
        }
    }
    ++s.latch_steps;
    const StrikePoint& iron = w.points[idx(s.latched)];
    // A3.2 the latch holds while she stays over it; A9.8 a routine fixture is read on the resolve step.
    if (!plant_candidate(iron) || std::fabs(body.pos.x - iron.at.x) > p.plant_half_width + iron.half_width ||
        s.latch_steps > p.plant_latch_steps) {
        end_plant(s);
        return true;
    }
    const float dy = body.pos.y - iron.at.y;
    if (body.vel.y <= 0.0f && dy <= p.plant_resolve_height && dy >= -resolve_under) {
        // A3.3 resolve; A3.4 the absolute apex; A3.5 perfect when the press came 0..10 steps before.
        const std::uint32_t before = body.step - s.press_step;
        const bool perfect = before <= static_cast<std::uint32_t>(p.plant_perfect_steps);
        const float apex = iron.at.y + (perfect ? p.plant_apex_perfect : p.plant_apex_ordinary);
        float vx = body.vel.x;
        if (perfect) {
            const float dir = vx != 0.0f ? sign_of(vx) : static_cast<float>(body.facing);
            const float cap = max_of(p.plant_perfect_vx_cap, bt.p.run_speed + max_of(0.0f, body.run_cap_bonus));
            const float mag = max_of(std::fabs(vx), min_of(std::fabs(vx) + p.plant_perfect_vx_add, cap));
            vx = dir * mag;
        } else {
            vx *= p.plant_vx_keep;
        }
        const std::int32_t point = s.latched;
        const Vec2 at = iron.at;
        launch_body(body, bt, apex - body.pos.y, vx, body_events);
        // R2: the landing that ends this stretch is light up to spring_light_fall below its apex (a perfect
        // spring's extra height not counted)
        mark_body_spring(body, perfect, p.spring_light_fall,
                         perfect ? max_of(0.0f, p.plant_apex_perfect - p.plant_apex_ordinary) : 0.0f);
        emit(out, StrikeEventKind::PlantResolve, StrikeTargetKind::Iron,
             perfect ? StrikeContact::PlantPerfect : StrikeContact::PlantOrdinary, body.step, at,
             perfect ? 1.0f : p.plant_ordinary_strength, point, true, -1, perfect);
        end_plant(s);
        return true;
    }
    consume_strike_buffer(body);   // presses during a plant are not kept: no mashing for the grade
    return false;
}

void update_glints(StrikeState& s, const BodyMotion& body, const BodyTuning& bt, const FeelStrike& p, const StrikeWorld& w) {
    const bool grounded = body_grounded(body);
    const SweepArc arc = make_sweep_arc(body.pos, body.facing, !grounded, body.vel.y, p);
    for (std::size_t i = 0; i < w.points.size(); ++i) {
        if (s.glint_left[i] > 0) --s.glint_left[i];
        const bool now = sweep_candidate(w, static_cast<std::int32_t>(i)) && point_in_arc(arc, w.points[i].at);
        if (now && s.in_reach[i] == 0) s.glint_left[i] = p.glint_steps;
        s.in_reach[i] = now ? 1 : 0;
        std::uint8_t soft = 0;
        if (!grounded && plant_candidate(w.points[i])) {
            for (std::int32_t k = 1; k <= soft_glint_samples && soft == 0; ++k) {
                const float t = p.glint_lookahead * static_cast<float>(k) / static_cast<float>(soft_glint_samples);
                const Vec2 f{body.pos.x + body.vel.x * t, body.pos.y + body.vel.y * t - 0.5f * bt.p.fall_gravity * t * t};
                const StrikePoint& pt = w.points[i];
                if (std::fabs(pt.at.x - f.x) <= p.plant_half_width + pt.half_width && pt.at.y <= f.y &&
                    pt.at.y >= f.y - p.plant_depth) {
                    soft = 1;
                }
            }
        }
        s.soft_glint[i] = soft;
    }
}

StrikePoint make_point(std::string_view asset_id, std::string_view name, StrikeKind kind, Vec2 at, bool sweep, bool plant,
                       std::int32_t asset) {
    StrikePoint pt;
    pt.id = cat({asset_id, ".", name});
    pt.kind = kind;
    pt.at = at;
    pt.sweep = sweep;
    pt.plant = plant;
    pt.polish = true;
    pt.patch = 0.12f;
    pt.material = kind == StrikeKind::Port ? "glass" : (kind == StrikeKind::Bell ? "bronze" : "iron");
    pt.asset = asset;
    return pt;
}

std::int32_t next_asset(const StrikeWorld& w) {
    std::int32_t a = -1;
    for (const StrikePoint& pt : w.points) a = max_of(a, pt.asset);
    return a + 1;
}

}  // namespace strike_detail

// ---------------------------------------------------------------------------------------------
// Assets and data
// ---------------------------------------------------------------------------------------------

std::int32_t add_lamp_post(StrikeWorld& w, std::string_view id, float x, float ground_y, const StrikeLamp& lamp,
                           const LampPostShape& shape) {
    using strike_detail::make_point;
    const std::int32_t asset = strike_detail::next_asset(w);
    const std::int32_t li = static_cast<std::int32_t>(w.lamps.size());
    StrikeLamp l = lamp;
    if (l.id.empty()) l.id = std::string(id);
    l.flame = Vec2{x, ground_y + shape.port};
    w.lamps.push_back(l);
    // 2.6: the bar, the crown and the bracket are plant-only; only the port answers a sweep.
    w.points.push_back(make_point(id, "bar", StrikeKind::Iron, Vec2{x, ground_y + shape.bar}, false, true, asset));
    StrikePoint port = make_point(id, "port", StrikeKind::Port, Vec2{x, ground_y + shape.port}, true, false, asset);
    port.lamp = li;
    w.points.push_back(port);
    if (shape.has_crown) {
        w.points.push_back(make_point(id, "crown", StrikeKind::Iron, Vec2{x, ground_y + shape.crown}, false, true, asset));
    }
    if (shape.has_bracket) {
        w.points.push_back(
            make_point(id, "bracket", StrikeKind::Iron, Vec2{x + shape.bracket_dx, ground_y + shape.bracket}, false, true, asset));
    }
    return li;
}

LampPostShape plain_lamp_post() {
    LampPostShape s;
    s.has_crown = false;
    s.has_bracket = false;
    return s;
}

std::int32_t add_bollard(StrikeWorld& w, std::string_view id, float x, float ground_y, float height) {
    const std::int32_t asset = strike_detail::next_asset(w);
    StrikePoint pt = strike_detail::make_point(id, "top", StrikeKind::Iron, Vec2{x, ground_y + height}, true, true, asset);
    pt.half_width = 0.10f;   // [lab] a 0.2 m cap
    w.points.push_back(pt);
    return static_cast<std::int32_t>(w.points.size()) - 1;
}

std::int32_t add_bell(StrikeWorld& w, std::string_view id, Vec2 at) {
    const std::int32_t asset = strike_detail::next_asset(w);
    w.points.push_back(strike_detail::make_point(id, "bell", StrikeKind::Bell, at, true, false, asset));
    return static_cast<std::int32_t>(w.points.size()) - 1;
}

std::int32_t add_sign(StrikeWorld& w, std::string_view id, Vec2 at) {
    const std::int32_t asset = strike_detail::next_asset(w);
    w.points.push_back(strike_detail::make_point(id, "sign", StrikeKind::Sign, at, true, false, asset));
    return static_cast<std::int32_t>(w.points.size()) - 1;
}

bool parse_strike_point(const json::Value& v, Vec2 offset, StrikePoint& out, json::Diag& diag) {
    const std::size_t errors_before = diag.errors().size();
    json::Fields f(v, diag, "strike point");
    if (!f.valid()) return false;
    StrikePoint pt;
    pt.id = f.str("id", "");
    const std::int32_t kind = f.choice("kind", {"port", "iron", "bell", "hook", "socket", "sign"}, -1);
    if (kind < 0) {
        if (!f.has("kind")) diag.error(v, "strike point: missing \"kind\"");
    } else {
        pt.kind = static_cast<StrikeKind>(kind);
    }
    float at[2] = {0.0f, 0.0f};
    if (f.floats("at", at, 2, true)) pt.at = Vec2{at[0] + offset.x, at[1] + offset.y};
    pt.sweep = f.flag("sweep", pt.sweep);
    pt.plant = f.flag("plant", pt.plant);
    pt.polish = f.flag("polish", pt.polish);
    pt.patch = f.num("patch", pt.patch);
    pt.half_width = f.num("half_width", pt.half_width);
    pt.note = f.str("note", "");
    pt.material = f.str("material", "");
    pt.lamp = f.int32("lamp", -1);
    f.finish();
    if (!(pt.half_width >= 0.0f) || !(pt.patch >= 0.0f)) diag.error(v, "strike point: patch and half_width must be >= 0");
    if (pt.kind != StrikeKind::Port && pt.lamp >= 0) diag.error(v, "strike point: only a port names a lamp");
    if (diag.errors().size() != errors_before) return false;
    out = pt;
    return true;
}

std::int32_t check_strike_world(const StrikeWorld& w, const FeelStrike& p, std::vector<std::string>& messages) {
    std::int32_t n = 0;
    for (std::size_t i = 0; i < w.points.size(); ++i) {
        const StrikePoint& pt = w.points[i];
        const std::string who = cat({"strike point ", fmt_int(static_cast<std::int64_t>(i)), " (", pt.id, ")"});
        if (!pt.polish) {
            messages.push_back(cat({who, ": no polished patch (A9.2)"}));
            ++n;
        } else if (pt.patch < p.polish_min) {
            messages.push_back(cat({who, ": polished patch ", fmt_num(static_cast<double>(pt.patch), 3), " m is below ",
                                    fmt_num(static_cast<double>(p.polish_min), 3), " m (A9.2)"}));
            ++n;
        }
        if (pt.kind == StrikeKind::Port && (pt.lamp < 0 || static_cast<std::size_t>(pt.lamp) >= w.lamps.size())) {
            messages.push_back(cat({who, ": a port without a lamp"}));
            ++n;
        }
        if (pt.kind != StrikeKind::Port && pt.lamp >= 0) {
            messages.push_back(cat({who, ": only a port names a lamp"}));
            ++n;
        }
        if (!pt.sweep && !pt.plant) {
            messages.push_back(cat({who, ": neither sweep nor plant (nothing can strike it)"}));
            ++n;
        }
        for (const StrikeWindow& win : w.windows) {
            if (!win.occupied) continue;
            if (length(pt.at - win.anchor) < p.window_clear) {
                messages.push_back(cat({who, ": within ", fmt_num(static_cast<double>(p.window_clear), 2),
                                        " m of the occupied window ", win.id, " (A10.6)"}));
                ++n;
            }
        }
    }
    return n;
}

// ---------------------------------------------------------------------------------------------
// Deterministic angles (see st_strike.h): only +, -, *, / and std::floor, in a fixed order
// ---------------------------------------------------------------------------------------------

namespace strike_detail {

constexpr float rad_per_deg = 0.0174532925199432958f;
constexpr float deg_per_rad = 57.295779513082320877f;
constexpr float tan_pi_16 = 0.19891236737965800691f;     // the reduction's interval edges ...
constexpr float tan_3pi_16 = 0.66817863791929891999f;
constexpr float tan_pi_8 = 0.41421356237309504880f;      // ... and its middle centre
constexpr float deg_pi_8 = 22.5f;

// atan(u) in radians for |u| <= tan(pi/16): the odd series to u^11 (next term below 1.8e-9 rad).
constexpr float at3 = -1.0f / 3.0f;
constexpr float at5 = 1.0f / 5.0f;
constexpr float at7 = -1.0f / 7.0f;
constexpr float at9 = 1.0f / 9.0f;
constexpr float at11 = -1.0f / 11.0f;
float atan_small(float u) {
    const float u2 = u * u;
    float s = at11;
    s = s * u2 + at9;
    s = s * u2 + at7;
    s = s * u2 + at5;
    s = s * u2 + at3;
    s = s * u2 + 1.0f;
    return s * u;
}

// atan(t) in degrees for 0 <= t <= 1, centred on 0, 22.5 or 45 degrees.
float atan_unit_deg(float t) {
    if (t <= tan_pi_16) return atan_small(t) * deg_per_rad;
    if (t <= tan_3pi_16) return deg_pi_8 + atan_small((t - tan_pi_8) / (1.0f + t * tan_pi_8)) * deg_per_rad;
    return 45.0f + atan_small((t - 1.0f) / (1.0f + t)) * deg_per_rad;
}

// sin and cos of |x| <= pi/4 radians: the series to x^13 and x^14 (next terms below 3e-14).
constexpr float sn3 = -1.0f / 6.0f;
constexpr float sn5 = 1.0f / 120.0f;
constexpr float sn7 = -1.0f / 5040.0f;
constexpr float sn9 = 1.0f / 362880.0f;
constexpr float sn11 = -1.0f / 39916800.0f;
constexpr float sn13 = 1.0f / 6227020800.0f;
constexpr float cs2 = -1.0f / 2.0f;
constexpr float cs4 = 1.0f / 24.0f;
constexpr float cs6 = -1.0f / 720.0f;
constexpr float cs8 = 1.0f / 40320.0f;
constexpr float cs10 = -1.0f / 3628800.0f;
constexpr float cs12 = 1.0f / 479001600.0f;
constexpr float cs14 = -1.0f / 87178291200.0f;
void sincos_small(float x, float& s, float& c) {
    const float x2 = x * x;
    float ps = sn13;
    ps = ps * x2 + sn11;
    ps = ps * x2 + sn9;
    ps = ps * x2 + sn7;
    ps = ps * x2 + sn5;
    ps = ps * x2 + sn3;
    ps = ps * x2 + 1.0f;
    s = ps * x;
    float pc = cs14;
    pc = pc * x2 + cs12;
    pc = pc * x2 + cs10;
    pc = pc * x2 + cs8;
    pc = pc * x2 + cs6;
    pc = pc * x2 + cs4;
    pc = pc * x2 + cs2;
    c = pc * x2 + 1.0f;
}

}  // namespace strike_detail

float det_atan2_deg(float y, float x) {
    if (!(x == x) || !(y == y)) return 0.0f;   // NaN in: a defined answer (callers reject non-finite points)
    if (x == 0.0f && y == 0.0f) return 0.0f;
    const float ax = x < 0.0f ? -x : x;
    const float ay = y < 0.0f ? -y : y;
    float a = 0.0f;
    if (ay > ax) {
        a = 90.0f - strike_detail::atan_unit_deg(ax / ay);
    } else {
        a = strike_detail::atan_unit_deg(ay / ax);
    }
    if (x < 0.0f) a = 180.0f - a;
    if (y < 0.0f) a = -a;
    return a;
}

Vec2 det_dir_from_deg(float deg) {
    if (!(deg == deg) || deg > 1.0e6f || deg < -1.0e6f) return Vec2{1.0f, 0.0f};
    const float k = std::floor(deg / 90.0f + 0.5f);   // the nearest quarter turn
    const float r = deg - 90.0f * k;                  // -45 .. 45 degrees
    float s = 0.0f;
    float c = 1.0f;
    strike_detail::sincos_small(r * strike_detail::rad_per_deg, s, c);
    std::int32_t q = static_cast<std::int32_t>(k) % 4;
    if (q < 0) q += 4;
    switch (q) {
        case 1: return Vec2{-s, c};
        case 2: return Vec2{-c, -s};
        case 3: return Vec2{s, -c};
        default: return Vec2{c, s};
    }
}

// ---------------------------------------------------------------------------------------------
// Geometry and the choice
// ---------------------------------------------------------------------------------------------

SweepArc make_sweep_arc(Vec2 feet, std::int32_t facing, bool air, float vy, const FeelStrike& p) {
    SweepArc a;
    a.shoulder = Vec2{feet.x, feet.y + p.shoulder_height};
    a.facing = facing < 0 ? -1 : 1;
    a.air = air;
    if (air) {
        a.radius = p.air_radius;
        a.lo_deg = p.air_lo_deg;
        a.hi_deg = p.air_hi_deg;
        a.centre_deg = vy < 0.0f ? p.air_falling_centre_deg : 0.5f * (p.air_lo_deg + p.air_hi_deg);
    } else {
        a.radius = p.ground_radius;
        a.lo_deg = p.ground_lo_deg;
        a.hi_deg = p.ground_hi_deg;
        a.centre_deg = 0.5f * (p.ground_lo_deg + p.ground_hi_deg);
    }
    return a;
}

float arc_angle_deg(const SweepArc& a, Vec2 p) {
    const Vec2 q = strike_detail::local_of(a, p);
    if (q.x == 0.0f && q.y == 0.0f) return 0.0f;
    return det_atan2_deg(q.y, q.x);
}

bool point_in_arc(const SweepArc& a, Vec2 p) {
    const Vec2 q = strike_detail::local_of(a, p);
    if (length(q) > a.radius) return false;
    const float ang = arc_angle_deg(a, p);
    return ang >= a.lo_deg && ang <= a.hi_deg;
}

float distance_to_arc(const SweepArc& a, Vec2 p) {
    const Vec2 q = strike_detail::local_of(a, p);
    const float d = length(q);
    const float ang = arc_angle_deg(a, p);
    if (ang >= a.lo_deg && ang <= a.hi_deg) return max_of(0.0f, d - a.radius);
    const Vec2 o{0.0f, 0.0f};
    const float d_lo = strike_detail::seg_distance(q, o, det_dir_from_deg(a.lo_deg) * a.radius);
    const float d_hi = strike_detail::seg_distance(q, o, det_dir_from_deg(a.hi_deg) * a.radius);
    return min_of(d_lo, d_hi);
}

std::int32_t find_plant_iron(const StrikeWorld& w, Vec2 feet, const FeelStrike& p) {
    std::int32_t best = -1;
    for (std::size_t i = 0; i < w.points.size(); ++i) {
        const StrikePoint& pt = w.points[i];
        if (!strike_detail::plant_candidate(pt)) continue;
        const float dx = std::fabs(pt.at.x - feet.x);
        if (dx > p.plant_half_width + pt.half_width) continue;
        if (pt.at.y > feet.y || pt.at.y < feet.y - p.plant_depth) continue;
        if (best >= 0) {
            const StrikePoint& b = w.points[static_cast<std::size_t>(best)];
            // the highest top first (she meets it first); then the nearest
            if (pt.at.y < b.at.y) continue;
            if (pt.at.y == b.at.y && dx >= std::fabs(b.at.x - feet.x)) continue;
        }
        best = static_cast<std::int32_t>(i);
    }
    return best;
}

float distance_to_capsule(Vec2 feet, Vec2 pt, const FeelStrike& p) {
    const float lo_x = feet.x - p.plant_half_width;
    const float hi_x = feet.x + p.plant_half_width;
    const float lo_y = feet.y - p.plant_depth;
    const float hi_y = feet.y;
    const float dx = pt.x < lo_x ? lo_x - pt.x : (pt.x > hi_x ? pt.x - hi_x : 0.0f);
    const float dy = pt.y < lo_y ? lo_y - pt.y : (pt.y > hi_y ? pt.y - hi_y : 0.0f);
    return std::sqrt(dx * dx + dy * dy);
}

MeetingKind preview_meeting(const PoleFlame& pole, const StrikeLamp& lamp) {
    if (!pole.lit && !lamp.lit) return MeetingKind::Nothing;
    if (!pole.lit) return MeetingKind::PoleTakes;                    // a copy (A6 row 2)
    if (lamp.fixed) return MeetingKind::Nothing;                     // it takes from no one (A6, R1.6)
    if (lamp.lit && lamp.kindled > pole.kindled) return MeetingKind::PoleTakesFromYounger;  // the younger gives
    if (!strike_detail::lamp_accepts(lamp, pole.hour_min)) return MeetingKind::Refused;
    return MeetingKind::PoleGives;
}

bool meeting_overwrites_lamp(const PoleFlame& pole, const StrikeLamp& lamp) {
    return lamp.lit && preview_meeting(pole, lamp) == MeetingKind::PoleGives && lamp.hour_min != pole.hour_min;
}

bool meeting_overwrites_pole(const PoleFlame& pole, const StrikeLamp& lamp) {
    return pole.lit && preview_meeting(pole, lamp) == MeetingKind::PoleTakesFromYounger && lamp.hour_min != pole.hour_min;
}

MeetingResult apply_meeting(PoleFlame& pole, StrikeLamp& lamp, std::uint32_t step) {
    MeetingResult r;
    switch (preview_meeting(pole, lamp)) {
        case MeetingKind::PoleGives:
            lamp.lit = true;
            lamp.hour_min = pole.hour_min;
            lamp.kindled = step;
            r.contact = StrikeContact::FlameGives;
            r.lamp_kindled = true;
            r.hour_min = pole.hour_min;
            break;
        case MeetingKind::PoleTakes:
            pole.lit = true;
            pole.hour_min = lamp.hour_min;
            pole.kindled = step;
            r.contact = StrikeContact::PoleTakesCopy;
            r.pole_kindled = true;
            r.hour_min = lamp.hour_min;
            break;
        case MeetingKind::PoleTakesFromYounger:
            pole.hour_min = lamp.hour_min;
            pole.kindled = step;
            r.contact = StrikeContact::PoleTakesFromYounger;
            r.pole_kindled = true;
            r.hour_min = lamp.hour_min;
            break;
        case MeetingKind::Nothing:
            r.contact = StrikeContact::DryTock;
            break;
        case MeetingKind::Refused:
            r.contact = StrikeContact::Refused;
            break;
    }
    return r;
}

Vec2 motion_of(const BodyMotion& b, const FeelStrike& p) {
    const bool finite = std::isfinite(b.vel.x) && std::isfinite(b.vel.y);
    if (finite && length(b.vel) >= p.ahead_min_speed) return b.vel;
    return Vec2{b.facing < 0 ? -1.0f : 1.0f, 0.0f};
}

SweepChoice choose_sweep_target(const SweepArc& a, const StrikeWorld& w, const PoleFlame& pole, Vec2 motion,
                                const FeelStrike& p) {
    using strike_detail::idx;
    SweepChoice none;
    // A10.3: a living thing inside the arc + margin: she gathers the pole; nothing is struck.
    {
        std::int32_t best = -1;
        float best_d = 0.0f;
        for (std::size_t i = 0; i < w.living.size(); ++i) {
            const StrikeLiving& l = w.living[i];
            if (!l.present) continue;
            const float d = distance_to_arc(a, l.at) - l.radius;
            if (d <= p.check_swing_margin && (best < 0 || d < best_d)) {
                best = static_cast<std::int32_t>(i);
                best_d = d;
            }
        }
        if (best >= 0) {
            SweepChoice c;
            c.kind = StrikeTargetKind::Living;
            c.living = best;
            return c;
        }
    }
    const auto is_ahead = [&](Vec2 at) { return dot(at - a.shoulder, motion) > 0.0f; };
    const auto score_of = [&](Vec2 at, float& angle) {
        angle = arc_angle_deg(a, at);
        return std::fabs(angle - a.centre_deg) - (is_ahead(at) ? p.ahead_bonus_deg : 0.0f);
    };
    // Category 0: a karaltı whose head is in the arc (A2.2, A11.6); never a calmed one (A11.9).
    {
        SweepChoice c;
        for (std::size_t i = 0; i < w.karaltilar.size(); ++i) {
            const StrikeKaralti& k = w.karaltilar[i];
            if (!k.present || k.calmed || !point_in_arc(a, k.head)) continue;
            float ang = 0.0f;
            const float sc = score_of(k.head, ang);
            if (c.kind == StrikeTargetKind::None || sc < c.score_deg) {
                c.kind = StrikeTargetKind::Karalti;
                c.karalti = static_cast<std::int32_t>(i);
                c.angle_deg = ang;
                c.score_deg = sc;
            }
        }
        if (c.kind != StrikeTargetKind::None) return c;
    }
    std::int32_t skipped = 0;
    for (std::int32_t rank = 1; rank <= 3; ++rank) {
        SweepChoice c;
        for (std::size_t i = 0; i < w.points.size(); ++i) {
            const std::int32_t ii = static_cast<std::int32_t>(i);
            if (!strike_detail::sweep_candidate(w, ii)) continue;
            const StrikePoint& pt = w.points[i];
            if (strike_detail::category_rank(pt.kind) != rank) continue;
            if (!point_in_arc(a, pt.at)) continue;
            float ang = 0.0f;
            const float sc = score_of(pt.at, ang);
            if (pt.kind == StrikeKind::Port) {
                const StrikeLamp& lamp = w.lamps[idx(pt.lamp)];
                const bool lamp_ow = meeting_overwrites_lamp(pole, lamp);
                const bool pole_ow = meeting_overwrites_pole(pole, lamp);
                if (lamp_ow || pole_ow) {
                    // A2.3: chosen only if it beats every OTHER PORT in the arc by the margin (iron and
                    // bells do not count against it); a pole overwrite also only ahead of her motion.
                    bool ok = true;
                    if (pole_ow && !is_ahead(pt.at)) ok = false;
                    for (std::size_t j = 0; j < w.points.size() && ok; ++j) {
                        if (j == i) continue;
                        const std::int32_t jj = static_cast<std::int32_t>(j);
                        if (w.points[j].kind != StrikeKind::Port || !strike_detail::sweep_candidate(w, jj)) continue;
                        if (!point_in_arc(a, w.points[j].at)) continue;
                        float aj = 0.0f;
                        const float sj = score_of(w.points[j].at, aj);
                        if (sc > sj - p.overwrite_margin_deg) ok = false;
                    }
                    if (!ok) {
                        ++skipped;
                        continue;
                    }
                }
            }
            if (c.kind == StrikeTargetKind::None || sc < c.score_deg) {
                c.kind = strike_detail::target_of(pt.kind);
                c.point = ii;
                c.angle_deg = ang;
                c.score_deg = sc;
            }
        }
        if (c.kind != StrikeTargetKind::None) {
            c.guarded_skipped = skipped;
            return c;
        }
    }
    none.guarded_skipped = skipped;
    return none;
}

// ---------------------------------------------------------------------------------------------
// The step
// ---------------------------------------------------------------------------------------------

// ---------------------------------------------------------------------------------------------
// The vault (A4, 2.5; pass M)
// ---------------------------------------------------------------------------------------------

namespace strike_detail {

// The vault's path (A4.5, 2.5's headroom): from her feet along her facing over the ground she covers during
// the plant and the pivot (at the speed she has) plus vault_path_clear beyond the take-off.
void vault_path(Vec2 feet, std::int32_t facing, float speed, const FeelStrike& p, float& x0, float& x1) {
    const float ground = std::fabs(speed) * static_cast<float>(p.vault_plant_steps + p.vault_pivot_steps) * body_step_dt;
    const float end_x = feet.x + static_cast<float>(facing < 0 ? -1 : 1) * (ground + p.vault_path_clear);
    x0 = min_of(feet.x, end_x);
    x1 = max_of(feet.x, end_x);
}

void end_vault(StrikeState& s) {
    s.phase = StrikePhase::Idle;
    s.phase_steps = 0;
    s.vault_vx = 0.0f;
    s.vault_ground_y = 0.0f;
    s.vault_jump = -1;
}

// A4.1: the vault begins (the press step is vault step 1).
void begin_vault(StrikeState& s, BodyMotion& body, StrikeEvents& out) {
    s.phase = StrikePhase::Vault;
    s.phase_steps = 1;
    s.vault_vx = body.vel.x;
    s.vault_ground_y = body.pos.y;
    s.vault_jump = -1;
    const float dir = body.vel.x != 0.0f ? sign_of(body.vel.x) : static_cast<float>(body.facing);
    emit(out, StrikeEventKind::VaultPlant, StrikeTargetKind::None, StrikeContact::None, body.step,
         Vec2{body.pos.x + dir * 0.9f, body.pos.y}, 1.0f, -1, false, -1);
}

// One step of a vault under way (vault steps 2 .. plant + pivot; sooner if she runs off a lip). Returns true when
// it ended on this step.
bool advance_vault(StrikeState& s, BodyMotion& body, const BodyTuning& bt, const FeelStrike& p, BodyEvents& body_events,
                   StrikeEvents& out) {
    ++s.phase_steps;
    if (body.phase != BodyPhase::Grounded && body.phase != BodyPhase::Airborne) {
        end_vault(s);   // a roll, a mantle or a void cut took her: the vault is put away with nothing
        return true;
    }
    // 2.5 "forward speed kept": on the ground through the plant and the pivot she keeps the plant's speed
    if (body.phase == BodyPhase::Grounded) body.vel.x = s.vault_vx;
    const std::int32_t vertical = p.vault_plant_steps + p.vault_vertical_step;
    if (s.phase_steps == vertical) {
        emit(out, StrikeEventKind::VaultTick, StrikeTargetKind::None, StrikeContact::None, body.step, body.pos, 1.0f, -1,
             !body_grounded(body), -1);
    }
    // she leaves the ground on step plant + pivot, or sooner when the ground ends under her (she ran off a lip
    // during the plant or the pivot: the pole carries her from there; she never drops into the gap first)
    if (s.phase_steps < p.vault_plant_steps + p.vault_pivot_steps && body.phase == BodyPhase::Grounded) return false;
    // A4.2: the held jump is judged at the vertical: perfect within +- vault_perfect_steps of it
    const bool perfect = s.vault_jump >= 0 && std::abs(s.vault_jump - vertical) <= p.vault_perfect_steps;
    const float apex = s.vault_ground_y + (perfect ? p.vault_apex_perfect : p.vault_apex);
    const float dir = s.vault_vx != 0.0f ? sign_of(s.vault_vx) : static_cast<float>(body.facing);
    const float vx = s.vault_vx + (perfect ? dir * p.vault_perfect_vx_add : 0.0f);
    launch_body(body, bt, max_of(0.0f, apex - body.pos.y), vx, body_events);
    // at: ahead of her along the vault (the release kick points back from it, 6.3)
    emit(out, StrikeEventKind::VaultRelease, StrikeTargetKind::None, StrikeContact::None, body.step,
         Vec2{body.pos.x + dir * 0.9f, body.pos.y},
         perfect ? 1.0f : p.plant_ordinary_strength, -1, false, -1, perfect);
    end_vault(s);
    return true;
}

}  // namespace strike_detail

bool vault_headroom_clear(const Collision& c, const BodyTuning& bt, Vec2 feet, std::int32_t facing, float speed,
                          const FeelStrike& p) {
    float x0 = 0.0f;
    float x1 = 0.0f;
    strike_detail::vault_path(feet, facing, speed, p, x0, x1);
    // what hangs over the path: segments wholly above her head and below the headroom's top
    const float head = feet.y + bt.p.box_height;
    const float top = feet.y + p.vault_headroom;
    for (const CollisionSegment& g : c.segments) {
        const float lo = min_of(g.a.y, g.b.y);
        const float sx0 = min_of(g.a.x, g.b.x);
        const float sx1 = max_of(g.a.x, g.b.x);
        if (lo > head && lo < top && sx1 > x0 && sx0 < x1) return false;
    }
    return true;
}

bool vault_path_has_living(const StrikeWorld& w, Vec2 feet, std::int32_t facing, float speed, const FeelStrike& p) {
    float x0 = 0.0f;
    float x1 = 0.0f;
    strike_detail::vault_path(feet, facing, speed, p, x0, x1);
    const float y0 = feet.y;
    const float y1 = feet.y + p.vault_apex_perfect;
    for (const StrikeLiving& l : w.living) {
        if (!l.present) continue;
        const float dx = l.at.x < x0 ? x0 - l.at.x : (l.at.x > x1 ? l.at.x - x1 : 0.0f);
        const float dy = l.at.y < y0 ? y0 - l.at.y : (l.at.y > y1 ? l.at.y - y1 : 0.0f);
        if (std::sqrt(dx * dx + dy * dy) - l.radius <= p.vault_living_clear) return true;
    }
    return false;
}

void strike_filter_input(StrikeState& s, BodyInput& in) {
    if (s.phase != StrikePhase::Vault) return;
    if (in.jump_pressed && s.vault_jump < 0) s.vault_jump = s.phase_steps + 1;   // the step this input will run
    in.jump_pressed = false;
}

void init_strike(StrikeState& s, const StrikeWorld& w) {
    const PoleFlame pole = s.pole;
    s = StrikeState{};
    s.pole = pole;
    strike_detail::fit(s, w);
}

void strike_end_breath(StrikeState& s) {
    for (std::uint8_t& h : s.hitched) h = 0;
}

void hold_strike(StrikeState& s, const BodyInput& in) {
    if (in.cap_pressed) s.cap_pending = true;
}

void step_strike(StrikeState& s, BodyMotion& body, const BodyInput& in, const BodyTuning& bt, const FeelStrike& p,
                 StrikeWorld& w, BodyEvents& body_events, StrikeEvents& out) {
    step_strike(s, body, in, bt, p, w, body_events, out, nullptr);
}

void step_strike(StrikeState& s, BodyMotion& body, const BodyInput& in, const BodyTuning& bt, const FeelStrike& p,
                 StrikeWorld& w, BodyEvents& body_events, StrikeEvents& out, const Collision* collision) {
    out.clear();
    strike_detail::fit(s, w);
    s.step = body.step;
    // pass M: the hitch memory ends with the breath (st_breath calls strike_end_breath), not on every grounded step
    strike_detail::step_swings(s, p);
    bool cap_press_later = false;   // R3: a lit pole's fresh cap press, decided after this step's strike
    strike_detail::step_cap(s, body, in, p, w, out, cap_press_later);
    const bool jumped = strike_detail::jumped_this_step(body_events);

    // ended: a plant or a gather ended on this step (A3.1: the strike is usable again on the NEXT
    // step). A sweep whose recovery ended (or a jump cancelled) does not block: it may chain at once.
    bool ended = false;
    switch (s.phase) {
        case StrikePhase::Idle:
            break;
        case StrikePhase::Sweep:
            (void)strike_detail::advance_sweep(s, body, jumped, p, w, out);
            break;
        case StrikePhase::Gather:
            ++s.phase_steps;
            if (s.phase_steps >= p.gather_steps) {
                s.phase = StrikePhase::Idle;
                s.phase_steps = 0;
                ended = true;
            }
            break;
        case StrikePhase::Plant:
            ended = strike_detail::advance_plant(s, body, bt, p, w, body_events, out);
            break;
        case StrikePhase::Vault:
            ended = strike_detail::advance_vault(s, body, bt, p, body_events, out);
            break;
    }

    // A new strike: from idle (not on the step a plant / gather ended: usable on the next, A3.1), or
    // sweep_rearm_steps into a sweep's recovery. The body must be free (not in landing recovery, a
    // roll, a mantle or a void cut: the buffer carries the press through them).
    const bool body_free = (body.phase == BodyPhase::Grounded && body.recovery_left == 0) || body.phase == BodyPhase::Airborne;
    bool ready = false;
    if (s.phase == StrikePhase::Idle) {
        ready = !ended;
    } else if (s.phase == StrikePhase::Sweep) {
        ready = s.phase_steps - p.sweep_startup_steps - p.sweep_active_steps >= p.sweep_rearm_steps;
    }
    if (ready && body_free && strike_buffered(body, bt)) {
        const std::uint32_t age = static_cast<std::uint32_t>(max_of(0, body.strike_buffer_age));
        consume_strike_buffer(body);
        strike_detail::resolve_waiting_cap_as_tap(s, body, p, out);   // 2.2 / A6.1, finding 0
        if (body.phase == BodyPhase::Airborne && in.down) {
            // A3.1 the plant (X with down, airborne)
            s.phase = StrikePhase::Plant;
            s.phase_steps = 0;
            s.press_step = body.step - age;
            s.latched = -1;
            s.latch_steps = 0;
            strike_detail::advance_plant(s, body, bt, p, w, body_events, out);
        } else if (body.phase == BodyPhase::Grounded && in.down && std::fabs(body.vel.x) >= p.vault_min_speed &&
                   !body.in_no_vault &&
                   (collision == nullptr ||
                    vault_headroom_clear(*collision, bt, body.pos, body.facing, body.vel.x, p))) {
            if (vault_path_has_living(w, body.pos, body.facing, body.vel.x, p)) {
                // A4.5: a living thing near the path: a plain jump (the running jump's apex, her speed kept)
                launch_body(body, bt, bt.p.jump_apex_run, body.vel.x, body_events);
                strike_detail::emit(out, StrikeEventKind::VaultPlainJump, StrikeTargetKind::None, StrikeContact::None,
                                    body.step, body.pos, 1.0f, -1, false, -1);
            } else {
                strike_detail::begin_vault(s, body, out);   // A4.1
            }
        } else {
            // A2.1 the sweep (also down + X grounded and slower than vault_min_speed: A4.4 an ordinary sweep)
            s.phase = StrikePhase::Sweep;
            s.phase_steps = 0;
            s.sweep_air = body.phase == BodyPhase::Airborne;
            s.sweep_facing = body.facing < 0 ? -1 : 1;
            s.connected = false;
            strike_detail::advance_sweep(s, body, false, p, w, out);
        }
    }
    // R3: a lit pole's cap pressed with or after a sweep's press waits for its meeting; otherwise it acts now.
    if (cap_press_later) {
        if (strike_detail::sweep_in_flight(s, p)) {
            s.cap_after_meeting = true;
        } else {
            strike_detail::cap_press(s, body, p, w, out);
        }
    }
    // 2.5: grounded, she keeps running at 85 % while the sweep plays (an upper-body layer).
    if (s.phase == StrikePhase::Sweep && body.phase == BodyPhase::Grounded) {
        const float cap = p.sweep_run_mult * (bt.p.run_speed + max_of(0.0f, body.run_cap_bonus));
        if (std::fabs(body.vel.x) > cap) body.vel.x = body.vel.x < 0.0f ? -cap : cap;
    }
    strike_detail::update_glints(s, body, bt, p, w);
}

// ---------------------------------------------------------------------------------------------
// Names, traces
// ---------------------------------------------------------------------------------------------

std::string_view strike_kind_name(StrikeKind k) {
    switch (k) {
        case StrikeKind::Port: return "port";
        case StrikeKind::Iron: return "iron";
        case StrikeKind::Bell: return "bell";
        case StrikeKind::Hook: return "hook";
        case StrikeKind::Socket: return "socket";
        case StrikeKind::Sign: return "sign";
    }
    return "?";
}

std::string_view strike_phase_name(StrikePhase p) {
    switch (p) {
        case StrikePhase::Idle: return "idle";
        case StrikePhase::Sweep: return "sweep";
        case StrikePhase::Gather: return "gather";
        case StrikePhase::Plant: return "plant";
        case StrikePhase::Vault: return "vault";
    }
    return "?";
}

std::string_view strike_event_name(StrikeEventKind k) {
    switch (k) {
        case StrikeEventKind::Contact: return "contact";
        case StrikeEventKind::PlantLatch: return "plant_latch";
        case StrikeEventKind::PlantResolve: return "plant_resolve";
        case StrikeEventKind::Refuse: return "refuse";
        case StrikeEventKind::Cap: return "cap";
        case StrikeEventKind::PutOut: return "put_out";
        case StrikeEventKind::Kindle: return "kindle";
        case StrikeEventKind::CheckSwing: return "check_swing";
        case StrikeEventKind::Whiff: return "whiff";
        case StrikeEventKind::Hitch: return "hitch";
        case StrikeEventKind::VaultPlant: return "vault_plant";
        case StrikeEventKind::VaultTick: return "vault_tick";
        case StrikeEventKind::VaultRelease: return "vault_release";
        case StrikeEventKind::VaultPlainJump: return "vault_plain_jump";
    }
    return "?";
}

std::string_view strike_target_name(StrikeTargetKind k) {
    switch (k) {
        case StrikeTargetKind::None: return "none";
        case StrikeTargetKind::Karalti: return "karalti";
        case StrikeTargetKind::Port: return "port";
        case StrikeTargetKind::Bell: return "bell";
        case StrikeTargetKind::Iron: return "iron";
        case StrikeTargetKind::Sign: return "sign";
        case StrikeTargetKind::Pole: return "pole";
        case StrikeTargetKind::Living: return "living";
    }
    return "?";
}

std::string_view strike_contact_name(StrikeContact c) {
    switch (c) {
        case StrikeContact::None: return "none";
        case StrikeContact::FlameGives: return "flame_gives";
        case StrikeContact::PoleTakesCopy: return "pole_takes_copy";
        case StrikeContact::PoleTakesFromYounger: return "pole_takes_from_younger";
        case StrikeContact::DryTock: return "dry_tock";
        case StrikeContact::Refused: return "refused";
        case StrikeContact::Iron: return "iron";
        case StrikeContact::Bell: return "bell";
        case StrikeContact::Sign: return "sign";
        case StrikeContact::KaraltiLift: return "karalti_lift";
        case StrikeContact::KaraltiWrongHour: return "karalti_wrong_hour";
        case StrikeContact::PlantOrdinary: return "plant_ordinary";
        case StrikeContact::PlantPerfect: return "plant_perfect";
    }
    return "?";
}

std::string_view meeting_kind_name(MeetingKind k) {
    switch (k) {
        case MeetingKind::PoleGives: return "pole_gives";
        case MeetingKind::PoleTakes: return "pole_takes";
        case MeetingKind::PoleTakesFromYounger: return "pole_takes_from_younger";
        case MeetingKind::Nothing: return "nothing";
        case MeetingKind::Refused: return "refused";
    }
    return "?";
}

void append_strike_trace(std::string& out, const StrikeState& s, const StrikeEvents& ev) {
    append_int(out, static_cast<std::int64_t>(s.step));
    out += ' ';
    out += strike_phase_name(s.phase);
    out += ' ';
    append_int(out, s.phase_steps);
    out += ' ';
    append_int(out, s.latched);
    out += ' ';
    out += s.pole.lit ? "lit:" : "capped:";
    append_int(out, s.pole.hour_min);
    out += ':';
    append_int(out, static_cast<std::int64_t>(s.pole.kindled));
    for (std::int32_t i = 0; i < ev.count; ++i) {
        const StrikeEvent& e = ev.items[static_cast<std::size_t>(i)];
        out += ' ';
        out += strike_event_name(e.kind);
        out += ':';
        out += strike_target_name(e.target);
        out += ':';
        out += strike_contact_name(e.contact);
        out += ':';
        append_int(out, e.point);
        out += ':';
        strike_detail::put_bits(out, e.strength);
    }
    out += '\n';
}

std::uint64_t strike_digest(const StrikeState& s, const StrikeWorld& w) {
    strike_detail::Fnv h;
    h.i32(static_cast<std::int32_t>(s.phase));
    h.i32(s.phase_steps);
    h.b(s.pole.lit);
    h.i32(s.pole.hour_min);
    h.u32(s.pole.kindled);
    h.b(s.sweep_air);
    h.i32(s.sweep_facing);
    h.b(s.connected);
    h.u32(s.press_step);
    h.i32(s.latched);
    h.i32(s.latch_steps);
    h.b(s.cap_holding);
    h.i32(s.cap_hold_steps);
    h.i32(s.cap_lamp);
    h.i32(s.cap_anim_left);
    h.b(s.cap_pending);
    if (s.cap_after_meeting) h.b(true);   // R3 (a state with no waiting chord hashes as before)
    if (s.vault_vx != 0.0f || s.vault_ground_y != 0.0f || s.vault_jump != -1) {   // pass M (at rest: as before)
        h.f(s.vault_vx);
        h.f(s.vault_ground_y);
        h.i32(s.vault_jump);
    }
    for (std::size_t i = 0; i < s.hitched.size(); ++i) {
        h.byte(s.hitched[i]);
        h.byte(s.in_reach[i]);
        h.i32(s.glint_left[i]);
        h.byte(s.soft_glint[i]);
        h.f(s.swing_angle[i]);
        h.f(s.swing_vel[i]);
    }
    h.u32(s.step);
    for (const StrikeLamp& l : w.lamps) {
        h.b(l.lit);
        h.i32(l.hour_min);
        h.u32(l.kindled);
    }
    return h.h;
}

}  // namespace st
