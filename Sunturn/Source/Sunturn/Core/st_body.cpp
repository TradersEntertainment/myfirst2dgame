// st_body.cpp - Lale's body (see st_body.h). Rules cited as in docs/design/ACTION.md.
#include "st_body.h"

#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>
#include <string_view>
#include <vector>

#include "st_json.h"
#include "st_math.h"
#include "st_str.h"

namespace st {

// Named namespace (not anonymous): Unreal may compile core files in one unity blob.
namespace body_detail {

constexpr float contact_tol = 1.0e-4f;   // m: a contact this close counts as touching
constexpr float overlap_min = 1.0e-5f;   // m: a footprint must overlap a floor by more than this
constexpr float min_segment_length = 1.0e-4f;
constexpr float mantle_stand_in = 0.10f; // m past the box half width where a mantle ends
constexpr float place_up = 0.05f;        // place_body / respawn ground search window
constexpr float place_down = 0.5f;
constexpr std::int32_t counter_cap = 1000000;

bool finite2(Vec2 v) { return std::isfinite(v.x) && std::isfinite(v.y); }

float sgn(float v) { return v > 0.0f ? 1.0f : (v < 0.0f ? -1.0f : 0.0f); }

std::int32_t isgn(float v) { return v > 0.0f ? 1 : (v < 0.0f ? -1 : 0); }

float seg_min_x(const CollisionSegment& s) { return min_of(s.a.x, s.b.x); }
float seg_max_x(const CollisionSegment& s) { return max_of(s.a.x, s.b.x); }

Vec2 seg_velocity(const CollisionSegment& s) {
    if (!finite2(s.velocity)) return Vec2{};
    return s.velocity;
}

bool is_floor(const CollisionSegment& s, float slope_tan) {
    const float dx = std::fabs(s.b.x - s.a.x);
    const float dy = std::fabs(s.b.y - s.a.y);
    return dx > 1.0e-6f && dy <= dx * slope_tan;
}

// Solid for the body (OneWay is handled separately where it matters).
bool blocks_body(const CollisionSegment& s) { return !(s.kind == SegmentKind::Barrier && s.lokum_only); }

float floor_y_at(const CollisionSegment& s, float x) {
    const float dx = s.b.x - s.a.x;
    const float k = clamp_of((x - s.a.x) / dx, 0.0f, 1.0f);
    return s.a.y + (s.b.y - s.a.y) * k;
}

// The x range of the part of s inside the horizontal band lo <= y <= hi.
bool clip_band(const CollisionSegment& s, float lo, float hi, float& x0, float& x1) {
    const float dy = s.b.y - s.a.y;
    float t0 = 0.0f;
    float t1 = 1.0f;
    if (std::fabs(dy) < 1.0e-9f) {
        if (s.a.y < lo || s.a.y > hi) return false;
    } else {
        const float ta = (lo - s.a.y) / dy;
        const float tb = (hi - s.a.y) / dy;
        t0 = max_of(0.0f, min_of(ta, tb));
        t1 = min_of(1.0f, max_of(ta, tb));
        if (t0 > t1) return false;
    }
    const float xa = s.a.x + (s.b.x - s.a.x) * t0;
    const float xb = s.a.x + (s.b.x - s.a.x) * t1;
    x0 = min_of(xa, xb);
    x1 = max_of(xa, xb);
    return true;
}

// Liang-Barsky: does s pass through the open box (x0, y0) .. (x1, y1)?
bool segment_hits_box(const CollisionSegment& s, float x0, float y0, float x1, float y1) {
    float t0 = 0.0f;
    float t1 = 1.0f;
    const float dx = s.b.x - s.a.x;
    const float dy = s.b.y - s.a.y;
    const float p[4] = {-dx, dx, -dy, dy};
    const float q[4] = {s.a.x - x0, x1 - s.a.x, s.a.y - y0, y1 - s.a.y};
    for (std::int32_t i = 0; i < 4; ++i) {
        if (std::fabs(p[i]) < 1.0e-12f) {
            if (q[i] < 0.0f) return false;
            continue;
        }
        const float r = q[i] / p[i];
        if (p[i] < 0.0f) {
            if (r > t1) return false;
            if (r > t0) t0 = r;
        } else {
            if (r < t0) return false;
            if (r < t1) t1 = r;
        }
    }
    return t0 <= t1;
}

struct Hit {
    bool found = false;
    float y = 0.0f;
    std::int32_t seg = -1;
    float overlap = 0.0f;
};

// Horizontal sweep of the box by dx. Parts of segments below pos.y + band_lo are ignored (steps
// and the ground itself; the vertical pass handles them). Returns the allowed signed move.
float sweep_x(const Collision& c, const BodyTuning& t, Vec2 pos, float dx, float band_lo, std::int32_t& hit) {
    hit = -1;
    if (dx == 0.0f) return 0.0f;
    const float hw = t.p.box_width * 0.5f;
    const float lo = pos.y + band_lo;
    const float hi = pos.y + t.p.box_height - 1.0e-3f;
    float best = std::fabs(dx);
    for (std::size_t i = 0; i < c.segments.size(); ++i) {
        const CollisionSegment& s = c.segments[i];
        if (s.kind == SegmentKind::OneWay || !blocks_body(s) || !collision_segment_usable(s)) continue;
        float x0 = 0.0f;
        float x1 = 0.0f;
        if (!clip_band(s, lo, hi, x0, x1)) continue;
        float d = -1.0f;
        if (dx > 0.0f) {
            const float lead = pos.x + hw;
            if (x0 >= lead - contact_tol) d = max_of(0.0f, x0 - lead);
        } else {
            const float lead = pos.x - hw;
            if (x1 <= lead + contact_tol) d = max_of(0.0f, lead - x1);
        }
        if (d >= 0.0f && d < best) {
            best = d;
            hit = static_cast<std::int32_t>(i);
        }
    }
    return dx > 0.0f ? best : -best;
}

// The highest ground under the footprint with its surface in [pos.y - down, pos.y + up]: floors
// (solid or one-way) by the highest point under the footprint, and the top end of a wall inside it.
Hit find_support(const Collision& c, const BodyTuning& t, Vec2 pos, float up, float down) {
    Hit h;
    const float hw = t.p.box_width * 0.5f;
    const float xl = pos.x - hw;
    const float xr = pos.x + hw;
    for (std::size_t i = 0; i < c.segments.size(); ++i) {
        const CollisionSegment& s = c.segments[i];
        if (!blocks_body(s) || !collision_segment_usable(s)) continue;
        float sy = 0.0f;
        float ov = 0.0f;
        if (is_floor(s, t.floor_slope_tan)) {
            const float ox0 = max_of(xl, seg_min_x(s));
            const float ox1 = min_of(xr, seg_max_x(s));
            ov = ox1 - ox0;
            if (ov <= overlap_min) continue;
            sy = max_of(floor_y_at(s, ox0), floor_y_at(s, ox1));
        } else if (s.kind != SegmentKind::OneWay) {
            const Vec2 top = s.a.y > s.b.y ? s.a : s.b;
            if (!(top.x > xl && top.x < xr)) continue;
            sy = top.y;
        } else {
            continue;  // a steep one-way segment is not a ledge (check_collision reports it)
        }
        if (sy > pos.y + up || sy < pos.y - down) continue;
        if (!h.found || sy > h.y || (sy == h.y && ov > h.overlap)) {
            h.found = true;
            h.y = sy;
            h.seg = static_cast<std::int32_t>(i);
            h.overlap = ov;
        }
    }
    return h;
}

// The lowest ceiling over the footprint between the head and head + dy (dy >= 0): the underside
// of solid floors and the bottom end of a wall inside the footprint. One-way ledges never are.
// A ceiling the box top already overlaps (anywhere in its upper half, for example after a
// place_body under a low ceiling) is found too, with y below the head: the rise stops at once.
Hit find_ceiling(const Collision& c, const BodyTuning& t, Vec2 pos, float dy) {
    Hit h;
    const float hw = t.p.box_width * 0.5f;
    const float xl = pos.x - hw;
    const float xr = pos.x + hw;
    const float head = pos.y + t.p.box_height;
    for (std::size_t i = 0; i < c.segments.size(); ++i) {
        const CollisionSegment& s = c.segments[i];
        if (s.kind == SegmentKind::OneWay || !blocks_body(s) || !collision_segment_usable(s)) continue;
        float u = 0.0f;
        if (is_floor(s, t.floor_slope_tan)) {
            const float ox0 = max_of(xl, seg_min_x(s));
            const float ox1 = min_of(xr, seg_max_x(s));
            if (ox1 - ox0 <= overlap_min) continue;
            u = min_of(floor_y_at(s, ox0), floor_y_at(s, ox1));
        } else {
            const Vec2 bottom = s.a.y < s.b.y ? s.a : s.b;
            if (!(bottom.x > xl && bottom.x < xr)) continue;
            u = bottom.y;
        }
        if (u < pos.y + 0.5f * t.p.box_height || u > head + dy) continue;
        if (!h.found || u < h.y) {
            h.found = true;
            h.y = u;
            h.seg = static_cast<std::int32_t>(i);
        }
    }
    return h;
}

// Headroom for a step up (2.3 step_up): is the box with its feet at `feet` free of solid segments
// above the feet? Shrunk by 1 mm, so the tread she stands on and a riser she touches never count.
bool headroom_clear(const Collision& c, const BodyTuning& t, Vec2 feet) {
    const float hw = t.p.box_width * 0.5f;
    const float x0 = feet.x - hw + 1.0e-3f;
    const float x1 = feet.x + hw - 1.0e-3f;
    const float y0 = feet.y + 1.0e-3f;
    const float y1 = feet.y + t.p.box_height - 1.0e-3f;
    for (const CollisionSegment& s : c.segments) {
        if (s.kind == SegmentKind::OneWay || !blocks_body(s) || !collision_segment_usable(s)) continue;
        if (segment_hits_box(s, x0, y0, x1, y1)) return false;
    }
    return true;
}

// Is the box at pos free of solid segments (shrunk by 1 cm on every side)?
bool box_free(const Collision& c, const BodyTuning& t, Vec2 pos) {
    const float hw = t.p.box_width * 0.5f;
    const float x0 = pos.x - hw + 0.01f;
    const float x1 = pos.x + hw - 0.01f;
    const float y0 = pos.y + 0.01f;
    const float y1 = pos.y + t.p.box_height - 0.01f;
    for (const CollisionSegment& s : c.segments) {
        if (s.kind == SegmentKind::OneWay || !blocks_body(s) || !collision_segment_usable(s)) continue;
        if (segment_hits_box(s, x0, y0, x1, y1)) return false;
    }
    return true;
}

// 2.3 head corner correction: the smallest sideways shift (<= corner_correction) that clears every
// ceiling in [head, head + dy], preferring pref_dir on a tie. The shift itself must be free.
bool try_corner(const Collision& c, const BodyTuning& t, Vec2& pos, float dy, std::int32_t pref_dir, float& shift_out) {
    const float hw = t.p.box_width * 0.5f;
    const float limit = t.p.corner_correction;
    if (limit <= 0.0f) return false;
    float best_shift = float_big;
    std::int32_t best_dir = 0;
    for (std::int32_t k = 0; k < 2; ++k) {
        const std::int32_t dir = k == 0 ? pref_dir : -pref_dir;
        float shift = 0.0f;
        bool clear = false;
        for (std::int32_t iter = 0; iter < 6; ++iter) {
            const Vec2 q{pos.x + static_cast<float>(dir) * shift, pos.y};
            const Hit ce = find_ceiling(c, t, q, dy);
            if (!ce.found) {
                clear = true;
                break;
            }
            const CollisionSegment& s = c.segments[static_cast<std::size_t>(ce.seg)];
            float need = dir > 0 ? seg_max_x(s) - (pos.x - hw) + 1.0e-3f : (pos.x + hw) - seg_min_x(s) + 1.0e-3f;
            if (need <= shift) need = shift + 1.0e-3f;
            shift = need;
            if (shift > limit) break;
        }
        if (!clear || shift <= 0.0f || shift > limit || shift >= best_shift) continue;
        std::int32_t hit = -1;
        const float moved = sweep_x(c, t, pos, static_cast<float>(dir) * shift, t.p.ledge_pop, hit);
        if (std::fabs(moved) + 1.0e-6f < shift) continue;
        best_shift = shift;
        best_dir = dir;
    }
    if (best_dir == 0) return false;
    pos.x += static_cast<float>(best_dir) * best_shift;
    shift_out = static_cast<float>(best_dir) * best_shift;
    return true;
}

// One step of gravity, shared by the body and the apex table so both integrate the same bits.
float gravity_step(float vy, float g, float mult, float terminal) {
    float v = vy - g * mult * body_step_dt;
    if (v < -terminal) v = -terminal;
    return v;
}

// The stop curve (2.3): speed' = speed * mult - sub, which brings run_speed to 0 in exactly
// stop_steps steps while travelling stop_skid metres (a constant deceleration cannot do both:
// 30 m/s^2 from 3.6 m/s travels 0.20 m).
void derive_stop(float v0, std::int32_t n, float skid, float& mult, float& sub) {
    const float dt = body_step_dt;
    const float nf = static_cast<float>(n);
    // linear (mult 1): the longest skid this model can give
    const float lin_sub = v0 / nf;
    const float lin_dist = dt * (nf * v0 - lin_sub * nf * (nf + 1.0f) * 0.5f);
    if (skid >= lin_dist || v0 <= 0.0f) {
        mult = 1.0f;
        sub = lin_sub * 1.0001f;
        return;
    }
    float lo = 0.05f;
    float hi = 1.0f;
    float r = 0.5f;
    float c = 0.0f;
    for (std::int32_t it = 0; it < 60; ++it) {
        r = 0.5f * (lo + hi);
        float rn = 1.0f;  // r^n by repeated products: no std::pow (its last bits differ between C libraries)
        for (std::int32_t k = 0; k < n; ++k) rn *= r;
        c = v0 * rn * (1.0f - r) / (1.0f - rn);
        float v = v0;
        float dist = 0.0f;
        for (std::int32_t k = 0; k < n; ++k) {
            v = v * r - c;
            if (v > 0.0f) dist += v * dt;
        }
        if (dist > skid) {
            hi = r;
        } else {
            lo = r;
        }
    }
    mult = r;
    sub = c * 1.0001f;  // the last step lands just below zero and is clamped: exactly n steps
}

// ---- events ----

void emit(BodyEvents& out, BodyEventKind kind, std::uint8_t detail, float speed, Vec2 at, std::int32_t seg) {
    BodyEvent e;
    e.kind = kind;
    e.detail = detail;
    e.speed = speed;
    e.at = at;
    e.segment = seg;
    out.push(e);
}

// ---- pieces of a step ----

void clear_stretch(BodyMotion& s) {
    s.arc = ArcKind::None;
    s.air_steps = 0;
    s.double_jump_steps = 0;
    s.stretch_locked = false;
    s.cut_active = false;
    s.ceiling_grace_left = 0;
    s.grace_vy = 0.0f;
    s.spring = 0;
    s.spring_apex_y = 0.0f;
    s.spring_light_fall = 0.0f;
}

Vec2 support_velocity(const BodyMotion& s, const Collision& c) {
    if (s.support < 0 || static_cast<std::size_t>(s.support) >= c.segments.size()) return Vec2{};
    return seg_velocity(c.segments[static_cast<std::size_t>(s.support)]);
}

// Ground velocity (2.3): accelerate to the target, the turn bonus while input opposes velocity and, once the sign
// has flipped, on until she runs at the new target (the rework, section 4: "a full reverse in <= 6 steps"; the bonus
// that stopped at the flip left the second half of a reverse at the plain run-up), the stop curve when slowing or
// stopping. Returns true on a step where input opposes velocity (a turn: its first step may show the skid pose).
bool ground_velocity(BodyMotion& s, const BodyInput& in, const BodyTuning& t) {
    const FeelBody& p = t.p;
    float target_speed = 0.0f;
    if (in.move != 0.0f) {
        const bool walking = in.walk || std::fabs(in.move) < p.walk_stick_below;
        target_speed = walking ? p.walk_speed : p.run_speed + max_of(0.0f, s.run_cap_bonus);
    }
    const float target = sgn(in.move) * target_speed;
    const float vx = s.vel.x;
    const float dv = t.run_accel * body_step_dt;
    if (vx != 0.0f && target != 0.0f && sgn(target) != sgn(vx)) {
        s.turn_dir = isgn(target);
        s.vel.x = move_toward(vx, target, dv * (1.0f + p.turn_accel_bonus));
        return true;
    }
    if (s.turn_dir != 0 && (target == 0.0f || isgn(target) != s.turn_dir)) s.turn_dir = 0;   // let go, or turned back
    if (std::fabs(target) > std::fabs(vx)) {
        const float k = s.turn_dir != 0 ? 1.0f + p.turn_accel_bonus : 1.0f;
        s.vel.x = move_toward(vx, target, dv * k);
        if (s.vel.x == target) s.turn_dir = 0;   // the reverse is complete
        return false;
    }
    s.turn_dir = 0;
    const float floor_speed = std::fabs(target);
    float mag = std::fabs(vx) * t.stop_mult - t.stop_sub;
    if (mag < floor_speed) mag = floor_speed;
    s.vel.x = sgn(vx) * mag;
    return false;
}

float stop_curve(float vx, const BodyTuning& t) {
    float mag = std::fabs(vx) * t.stop_mult - t.stop_sub;
    if (mag < 0.0f) mag = 0.0f;
    return sgn(vx) * mag;
}

// Responsive air control: full mid-air steering and direction reversal (like modern 2.5D action platformers),
// with gentle air braking when input is released. An impulse's carry (impulse_body) keeps her velocity as it is.
void air_control(BodyMotion& s, const BodyInput& in, const BodyTuning& t) {
    if (s.push_carry_left > 0) return;
    const float a = t.run_accel * t.p.air_control * body_step_dt;
    if (in.move == 0.0f) {
        // Gentle air drag so letting go of direction feels controlled rather than icy
        s.vel.x = move_toward(s.vel.x, 0.0f, a * 0.25f);
        return;
    }
    const float d = sgn(in.move);
    const float target_cap = max_of(s.takeoff_speed, max_of(t.p.air_min_cap, t.p.run_speed + max_of(0.0f, s.run_cap_bonus)));
    const float desired = d * target_cap * clamp_of(std::fabs(in.move), 0.35f, 1.0f);
    const float accel = (s.vel.x * d < 0.0f) ? (a * 1.45f) : a;
    s.vel.x = move_toward(s.vel.x, desired, accel);
    s.facing = isgn(in.move);
}

void start_void_cut(BodyMotion& s, BodyEvents& out) {
    s.phase = BodyPhase::VoidCut;
    s.phase_steps = 0;
    s.void_entry = s.pos;
    s.vel = Vec2{s.vel.x * 0.25f, min_of(s.vel.y, -4.0f)};
    s.support = -1;
    s.support_safe = false;
    s.air_jumps_left = 0;
    s.recovery_left = 0;
    s.dash_dir = 0;
    s.turn_dir = 0;
    s.push_carry_left = 0;
    clear_stretch(s);
    emit(out, BodyEventKind::VoidCut, 0, 0.0f, s.pos, -1);
}

// A14.2: a void volume, or a drop deeper than void_drop_depth below the last ground.
void check_void(BodyMotion& s, const BodyTuning& t, const Collision& c, BodyEvents& out) {
    if (s.phase == BodyPhase::VoidCut || s.phase == BodyPhase::Mantle) return;
    bool hit = false;
    for (const CollisionBox& b : c.voids) {
        if (!collision_box_usable(b)) continue;
        if (s.pos.x >= b.lo.x && s.pos.x <= b.hi.x && s.pos.y >= b.lo.y && s.pos.y <= b.hi.y) {
            hit = true;
            break;
        }
    }
    if (!hit && t.p.void_drop_depth > 0.0f && s.phase == BodyPhase::Airborne &&
        s.ground_ref_y - s.pos.y > t.p.void_drop_depth) {
        hit = true;
    }
    if (hit) start_void_cut(s, out);
}

void land(BodyMotion& s, const BodyInput& in, const BodyTuning& t, const Collision& c, const Hit& su, BodyEvents& out) {
    const FeelBody& p = t.p;
    const float impact = max_of(0.0f, -s.vel.y);
    const CollisionSegment& seg = c.segments[static_cast<std::size_t>(su.seg)];
    // R2: a landing after a spring in this stretch is light up to the spring's fall (read before the stretch
    // is cleared below)
    const std::uint8_t spring = s.spring;
    const bool spring_light = spring != 0 && s.spring_apex_y - su.y <= s.spring_light_fall + spring_fall_tolerance;
    // 2.3 as the rework needs it: under a fall that reaches its terminal speed after 1.4 m, the speed alone cannot tell
    // a drop off a roof from her own jump; the depth below the ground she last left can (hard_landing_drop 0: speed)
    const float drop = s.ground_ref_y - su.y;
    const bool deep = p.hard_landing_drop <= 0.0f || drop >= p.hard_landing_drop;
    s.pos.y = su.y;
    s.vel.y = 0.0f;
    s.vel.x -= seg_velocity(seg).x;  // relative to the new support
    s.support = su.seg;
    s.support_safe = seg.safe;
    s.air_jumps_left = p.max_air_jumps;
    s.air_dashes_used = 0;
    s.jump_buffer_ground = false;    // ruling 8: the press waits in the buffer as an ordinary ground press now
    clear_stretch(s);
    s.safe_steps = 0;
    s.stored_left = 0;
    s.down_steps = 0;
    s.stride_acc = 0.5f * p.footstep_run_stride;
    LandingClass cls = LandingClass::Light;
    if (!spring_light && impact >= p.hard_landing_speed && deep) {
        const bool forward = s.vel.x != 0.0f && in.move * sgn(s.vel.x) >= p.roll_stick_min;
        cls = (forward && std::fabs(s.vel.x) >= p.roll_min_ground_speed) ? LandingClass::Roll : LandingClass::Hard;
    }
    s.last_landing = cls;
    s.last_landing_speed = impact;
    s.last_landing_spring = spring_light ? spring : 0;
    if (cls == LandingClass::Roll) {
        s.phase = BodyPhase::Roll;
        s.phase_steps = 0;
        s.vel.x *= p.roll_speed_keep;
        s.facing = isgn(s.vel.x);
        s.recovery_left = 0;
    } else {
        s.phase = BodyPhase::Grounded;
        s.recovery_left = cls == LandingClass::Hard ? p.hard_recovery_steps : p.light_recovery_steps;
        s.recovery_class = cls;
    }
    emit(out, BodyEventKind::Landed, static_cast<std::uint8_t>(cls), impact, s.pos, su.seg);
    if (spring_light && out.count > 0) out.items[static_cast<std::size_t>(out.count - 1)].spring = spring;
    if (cls == LandingClass::Roll) emit(out, BodyEventKind::Rolled, 0, std::fabs(s.vel.x), s.pos, su.seg);
}

// A1.4: does this step's input lock the arc of the stretch (no release cut from now on)? Any strike or cap press; in a
// combat chapter (ruling 7) only a down strike in the air (the plant, the pogo; the vault's flight is a fixed arc).
bool locks_arc(const BodyMotion& s, const BodyInput& in) {
    if (s.combat) return in.strike_pressed && in.down;
    return in.strike_pressed || in.cap_pressed;
}

// 2.3 the jump: launch speed by run-up, the standstill assist, momentum storage. Leaves her
// airborne on airborne step 1; the caller integrates this step (take-off within 1 step).
void do_jump(BodyMotion& s, const BodyInput& in, const BodyTuning& t, Vec2 support_vel, TakeoffKind kind,
             BodyEvents& out) {
    const FeelBody& p = t.p;
    const float speed = std::fabs(s.vel.x);
    const float k = clamp01(speed / p.run_speed);
    const float v0 = lerp(t.v0_stand, t.v0_run, k);
    if (std::fabs(in.move) >= p.standstill_stick_min && speed < p.standstill_assist_speed) {
        s.vel.x = sgn(in.move) * p.standstill_assist_speed;
    }
    Vec2 add = support_vel;
    if (add.x == 0.0f && add.y == 0.0f && s.stored_left > 0) add = s.stored_vel;
    s.vel.x += add.x;
    s.vel.y = v0 + max_of(0.0f, add.y);
    s.cut_gravity = lerp(t.g_cut, t.g_cut_run, k);  // A1.4: a tap peaks at min_jump_apex standing or running
    if (s.phase == BodyPhase::Roll) emit(out, BodyEventKind::RollEnded, 1, 0.0f, s.pos, s.support);
    if (kind != TakeoffKind::CoyoteJump) s.ground_ref_y = s.pos.y;
    s.phase = BodyPhase::Airborne;
    s.arc = ArcKind::Jump;
    s.air_steps = 1;
    s.takeoff_speed = std::fabs(s.vel.x);
    s.takeoff_dir = isgn(s.vel.x);
    s.stretch_locked = locks_arc(s, in);
    s.cut_active = false;
    s.ceiling_grace_left = 0;
    s.support = -1;
    s.support_safe = false;
    s.jump_buffer_age = -1;
    s.jump_buffer_ground = false;
    s.recovery_left = 0;
    s.stored_left = 0;
    s.stored_vel = Vec2{};
    s.phase_steps = 0;
    s.down_steps = 0;
    s.safe_steps = 0;
    s.turn_dir = 0;
    s.air_jumps_left = p.max_air_jumps;
    s.air_dashes_used = 0;
    emit(out, BodyEventKind::TookOff, static_cast<std::uint8_t>(kind), s.vel.y, s.pos, -1);
}

// Mid-air double jump: snappy vertical boost, instant directional responsiveness, resets fall velocity.
void do_double_jump(BodyMotion& s, const BodyInput& in, const BodyTuning& t, BodyEvents& out) {
    const FeelBody& p = t.p;
    if (s.air_jumps_left > 0) --s.air_jumps_left;
    const float vy = apex_launch_vy(t, p.double_jump_apex);
    if (std::fabs(in.move) >= 0.2f) {
        const float d = sgn(in.move);
        const float boost = max_of(std::fabs(s.vel.x), p.run_speed * 0.92f);
        s.vel.x = d * boost;
        s.facing = isgn(in.move);
    }
    s.vel.y = vy;
    s.arc = ArcKind::Jump;
    s.air_steps = 1;
    s.double_jump_steps = 28;
    s.takeoff_speed = max_of(std::fabs(s.vel.x), p.run_speed);
    s.takeoff_dir = isgn(s.vel.x);
    s.cut_gravity = t.g_cut_run;
    s.stretch_locked = false;
    s.cut_active = false;
    s.ceiling_grace_left = 0;
    s.jump_buffer_age = -1;
    s.jump_buffer_ground = false;
    emit(out, BodyEventKind::TookOff, static_cast<std::uint8_t>(TakeoffKind::DoubleJump), s.vel.y, s.pos, -1);
}

bool surface_continues(const Collision& c, const BodyTuning& t, Vec2 lip, std::int32_t dir, std::size_t skip) {
    const float x = lip.x - static_cast<float>(dir) * 0.02f;
    for (std::size_t j = 0; j < c.segments.size(); ++j) {
        if (j == skip) continue;
        const CollisionSegment& s = c.segments[j];
        if (!blocks_body(s) || !collision_segment_usable(s) || !is_floor(s, t.floor_slope_tan)) continue;
        if (x < seg_min_x(s) || x > seg_max_x(s)) continue;
        if (std::fabs(floor_y_at(s, x) - lip.y) <= 0.05f) return true;
    }
    return false;
}

// 2.3 ledge mantle: airborne, the stick toward a lip, the feet within mantle_reach_below under it
// (a narrowly missed ledge), the leading side at the lip, and she would not clear it on her own.
void check_mantle(BodyMotion& s, const BodyInput& in, const BodyTuning& t, const Collision& c, BodyEvents& out) {
    if (s.phase != BodyPhase::Airborne) return;
    const FeelBody& p = t.p;
    const std::int32_t dir = in.move >= p.mantle_stick_min ? 1 : (in.move <= -p.mantle_stick_min ? -1 : 0);
    if (dir == 0) return;
    const float hw = p.box_width * 0.5f;
    const float apex_y = s.vel.y > 0.0f ? s.pos.y + s.vel.y * s.vel.y / (2.0f * t.g_up) : s.pos.y;
    std::int32_t best = -1;
    float best_dist = float_big;
    Vec2 best_lip;
    for (std::size_t i = 0; i < c.segments.size(); ++i) {
        const CollisionSegment& seg = c.segments[i];
        if (!blocks_body(seg) || !collision_segment_usable(seg) || !is_floor(seg, t.floor_slope_tan)) continue;
        const Vec2 lip = dir > 0 ? (seg.a.x < seg.b.x ? seg.a : seg.b) : (seg.a.x > seg.b.x ? seg.a : seg.b);
        const float below = lip.y - s.pos.y;
        if (below <= 0.0f || below > p.mantle_reach_below) continue;
        if (s.vel.y > 0.0f && apex_y >= lip.y) continue;  // she clears it herself
        const float lead = s.pos.x + static_cast<float>(dir) * hw;
        const float dist = static_cast<float>(dir) * (lip.x - lead);
        if (dist < -0.02f || dist > p.mantle_reach_side) continue;
        if (surface_continues(c, t, lip, dir, i)) continue;
        const Vec2 mid{lip.x, lip.y};
        const Vec2 end{lip.x + static_cast<float>(dir) * (hw + mantle_stand_in), lip.y};
        if (!box_free(c, t, mid) || !box_free(c, t, end)) continue;
        if (std::fabs(dist) < best_dist) {
            best_dist = std::fabs(dist);
            best = static_cast<std::int32_t>(i);
            best_lip = lip;
        }
    }
    if (best < 0) return;
    s.phase = BodyPhase::Mantle;
    s.phase_steps = 0;
    s.mantle_from = s.pos;
    s.mantle_lip = best_lip;
    s.mantle_dir = dir;
    s.facing = dir;
    s.vel = Vec2{};
    clear_stretch(s);
    emit(out, BodyEventKind::Mantled, 0, 0.0f, best_lip, best);
}

// Gravity, the moves and the collisions of one airborne step (the stretch counters are already set).
void air_move(BodyMotion& s, const BodyInput& in, const BodyTuning& t, const Collision& c, BodyEvents& out) {
    const FeelBody& p = t.p;
    air_control(s, in, t);
    s.cut_active = false;
    if (s.ceiling_grace_left <= 0) {
        float g = p.fall_gravity;
        if (s.vel.y > 0.0f) {
            g = t.g_up;
            // A1.4 the release cut: only a jump, only while jump is the stretch's only input,
            // only after release_min_steps of rise. Fixed arcs (A1.5) are never cut.
            if (s.arc == ArcKind::Jump && !s.stretch_locked && !in.jump_held && s.air_steps > p.release_min_steps) {
                g = s.cut_gravity;
                s.cut_active = true;
            }
        }
        float mult = 1.0f;
        if (s.arc == ArcKind::WalkOff && s.air_steps <= p.coyote_gravity_steps) {
            mult = p.coyote_gravity_mult;  // 2.3 coyote: x0.3 for its first steps
        } else if (std::fabs(s.vel.y) < p.hang_speed) {
            mult = p.hang_gravity_mult;    // A1.5 apex hang on every arc
        }
        s.vel.y = gravity_step(s.vel.y, g, mult, p.terminal_speed);
    }
    // horizontal
    const float dx = s.vel.x * body_step_dt;
    std::int32_t hit = -1;
    const float mx = sweep_x(c, t, s.pos, dx, p.ledge_pop, hit);
    s.pos.x += mx;
    if (hit >= 0 && std::fabs(mx) < std::fabs(dx)) s.vel.x = 0.0f;
    // vertical
    if (s.ceiling_grace_left > 0) {
        // 2.3 ceiling grace: the rise is kept; if the head is free again it continues.
        const Hit ce = find_ceiling(c, t, s.pos, s.grace_vy * body_step_dt);
        if (!ce.found) {
            s.vel.y = s.grace_vy;
            s.ceiling_grace_left = 0;
            s.pos.y += s.vel.y * body_step_dt;
        } else {
            --s.ceiling_grace_left;
            s.vel.y = 0.0f;
        }
    } else if (s.vel.y > 0.0f) {
        const float dy = s.vel.y * body_step_dt;
        const Hit ce = find_ceiling(c, t, s.pos, dy);
        if (!ce.found) {
            s.pos.y += dy;
        } else {
            float shift = 0.0f;
            const std::int32_t pref = s.vel.x != 0.0f ? isgn(s.vel.x) : s.facing;
            if (try_corner(c, t, s.pos, dy, pref == 0 ? 1 : pref, shift)) {
                s.pos.y += dy;
                emit(out, BodyEventKind::CornerCorrected, 0, shift, s.pos, ce.seg);
            } else {
                const bool overlapping = ce.y < s.pos.y + p.box_height - contact_tol;
                if (!overlapping) s.pos.y = ce.y - p.box_height;  // an overlap stops where it is (t = 0)
                emit(out, BodyEventKind::HeadBump, 0, s.vel.y, s.pos, ce.seg);
                if (p.ceiling_grace_steps > 0 && !overlapping) {
                    s.grace_vy = s.vel.y;
                    s.ceiling_grace_left = p.ceiling_grace_steps;
                }
                s.vel.y = 0.0f;
            }
        }
    } else {
        const float dy = s.vel.y * body_step_dt;
        // Only pop onto a tiny lip when barely descending; never pull her back up out of a chasm fall.
        const float pop_up = (s.vel.y > -2.5f) ? p.ledge_pop : 0.0f;
        const Hit su = find_support(c, t, s.pos, pop_up, -dy);
        if (su.found) {
            land(s, in, t, c, su, out);
        } else {
            s.pos.y += dy;
        }
    }
    if (s.phase == BodyPhase::Airborne) check_mantle(s, in, t, c, out);
}

// Ruling 8: falling, with the ground she will land on less than jump_near_ground below her feet (the floor under
// her footprint now: at the fall's speed she lands within two or three steps, before she can move off it).
bool near_ground(const BodyMotion& s, const BodyTuning& t, const Collision& c) {
    if (t.p.jump_near_ground <= 0.0f || s.vel.y >= 0.0f) return false;
    return find_support(c, t, s.pos, 0.0f, t.p.jump_near_ground).found;
}

void step_air(BodyMotion& s, const BodyInput& in, const BodyTuning& t, const Collision& c, BodyEvents& out) {
    if (s.air_steps < counter_cap) ++s.air_steps;
    if (s.double_jump_steps > 0) --s.double_jump_steps;
    // 2.3 coyote time: a jump within coyote_steps of stepping off an edge.
    if (s.arc == ArcKind::WalkOff && s.air_steps <= t.p.coyote_steps && jump_buffered(s, t)) {
        do_jump(s, in, t, Vec2{}, TakeoffKind::CoyoteJump, out);
    } else if (s.air_jumps_left > 0 && s.air_steps > 3 && jump_buffered(s, t) && !s.jump_buffer_ground) {
        // Double jump in mid-air (only after 3 steps so one press never fires jump + double jump together) -
        // unless the press came falling just above the ground (ruling 8): then it waits for the landing.
        if (near_ground(s, t, c)) {
            s.jump_buffer_ground = true;
        } else {
            do_double_jump(s, in, t, out);
        }
    }
    air_move(s, in, t, c, out);
}

void footsteps(BodyMotion& s, const BodyTuning& t, float moved, BodyEvents& out) {
    const FeelBody& p = t.p;
    if (moved <= 0.0f) return;
    s.stride_acc += moved;
    const float k = clamp01(inverse_lerp(p.walk_speed, p.run_speed, std::fabs(s.vel.x)));
    const float stride = lerp(p.footstep_walk_stride, p.footstep_run_stride, k);
    if (s.stride_acc >= stride) {
        s.stride_acc -= stride;
        if (s.stride_acc >= stride) s.stride_acc = 0.0f;
        emit(out, BodyEventKind::Footstep, static_cast<std::uint8_t>(s.next_foot), std::fabs(s.vel.x), s.pos, s.support);
        s.next_foot = 1 - s.next_foot;
    }
}

// A14.2 the foothold set back from every brink (the director's decision 5, 2026-11-27/28).
// The safe ground around the landing is the flat safe floor at its height, extended over the flat
// safe segments that continue it seamlessly and cut where a void volume stands on it. Each end of
// that span is a BRINK unless ground she can stand on continues it (unsafe ground counts: she can
// stand there, it only is no foothold) or a wall rises there. The foothold keeps box_width +
// foothold_setback from each brink and half the box from any other end (the box stays on safe
// ground); where that does not fit it goes as far from the brink as the span allows (the middle
// between two brinks). A sloped segment keeps the feet on it, with the same rule over its own ends.

// Extends [xl, xr] over the flat usable floors at height y that continue it seamlessly.
void extend_flat(const Collision& c, float y, bool safe_only, float& xl, float& xr) {
    for (std::size_t pass = 0; pass < c.segments.size(); ++pass) {
        bool grew = false;
        for (const CollisionSegment& o : c.segments) {
            if (o.a.y != o.b.y || o.a.y != y || !blocks_body(o) || !collision_segment_usable(o)) continue;
            if (o.kind == SegmentKind::OneWay || (safe_only && !o.safe)) continue;
            if (o.a.x == o.b.x) continue;
            const float ol = seg_min_x(o);
            const float orr = seg_max_x(o);
            if (ol < xl && orr >= xl) {
                xl = ol;
                grew = true;
            }
            if (orr > xr && ol <= xr) {
                xr = orr;
                grew = true;
            }
        }
        if (!grew) break;
    }
}

// Cuts [xl, xr] (which holds x) where a void volume covers feet standing at height y; marks the cut
// ends as brinks.
void cut_by_voids(const Collision& c, float x, float y, float& xl, float& xr, bool& brink_l, bool& brink_r) {
    for (const CollisionBox& b : c.voids) {
        if (!collision_box_usable(b)) continue;
        if (y < b.lo.y || y > b.hi.y || b.hi.x < xl || b.lo.x > xr) continue;
        if (b.hi.x <= x && b.hi.x >= xl) {
            xl = b.hi.x;
            brink_l = true;
        } else if (b.lo.x >= x && b.lo.x <= xr) {
            xr = b.lo.x;
            brink_r = true;
        }
    }
}

// A wall rising at x from the floor at height y, taller than a step.
bool wall_rises_at(const Collision& c, float x, float y, float rise) {
    for (const CollisionSegment& o : c.segments) {
        if (o.a.x != o.b.x || !blocks_body(o) || !collision_segment_usable(o) || o.kind == SegmentKind::OneWay) continue;
        if (std::fabs(o.a.x - x) > 1.0e-4f) continue;
        const float lo = min_of(o.a.y, o.b.y);
        const float hi = max_of(o.a.y, o.b.y);
        if (lo <= y + 1.0e-4f && hi >= y + rise) return true;
    }
    return false;
}

Vec2 set_back_foothold(const Collision& c, const BodyTuning& t, Vec2 at, std::int32_t seg_index) {
    if (seg_index < 0 || static_cast<std::size_t>(seg_index) >= c.segments.size()) return at;
    const CollisionSegment& seg = c.segments[static_cast<std::size_t>(seg_index)];
    const float margin = t.p.box_width + t.p.foothold_setback;
    const float hw = 0.5f * t.p.box_width;
    const bool flat = seg.a.y == seg.b.y;
    // the safe span and the span she can stand on (safe or not), both cut by voids
    float sl = seg_min_x(seg);
    float sr = seg_max_x(seg);
    float wl = sl;
    float wr = sr;
    if (flat) {
        extend_flat(c, seg.a.y, true, sl, sr);
        extend_flat(c, seg.a.y, false, wl, wr);
    }
    bool void_l = false;
    bool void_r = false;
    cut_by_voids(c, at.x, at.y, sl, sr, void_l, void_r);
    bool wvoid_l = false;
    bool wvoid_r = false;
    cut_by_voids(c, at.x, at.y, wl, wr, wvoid_l, wvoid_r);
    const float rise = t.p.step_up;
    const bool brink_l = void_l || (!(wl < sl - 1.0e-4f) && !(flat && wall_rises_at(c, sl, seg.a.y, rise)));
    const bool brink_r = void_r || (!(wr > sr + 1.0e-4f) && !(flat && wall_rises_at(c, sr, seg.a.y, rise)));
    const float lo = sl + (brink_l ? margin : hw);
    const float hi = sr - (brink_r ? margin : hw);
    const float mid = 0.5f * (sl + sr);
    float x = at.x;
    if (lo <= hi) {
        x = clamp_of(x, lo, hi);
    } else if (brink_r && !brink_l) {
        x = min_of(sl + hw, mid);
    } else if (brink_l && !brink_r) {
        x = max_of(sr - hw, mid);
    } else {
        x = mid;
    }
    if (x == at.x) return at;
    if (x < seg_min_x(seg) || x > seg_max_x(seg)) {
        // on a neighbouring safe segment of the same flat floor
        return Vec2{x, seg.a.y};
    }
    return Vec2{x, floor_y_at(seg, x)};
}

void step_ground(BodyMotion& s, const BodyInput& in, const BodyTuning& t, const Collision& c, BodyEvents& out) {
    const FeelBody& p = t.p;
    const bool rolling = s.phase == BodyPhase::Roll;
    if (rolling && s.phase_steps < counter_cap) ++s.phase_steps;
    const Vec2 sv = support_velocity(s, c);

    // Jumps: any buffered jump cancels light and hard recovery, and the roll from its step
    // roll_cancel_steps (2.3).
    const bool can_jump = !rolling || s.phase_steps >= p.roll_cancel_steps;
    if (can_jump && jump_buffered(s, t)) {
        do_jump(s, in, t, sv, TakeoffKind::Jump, out);
        air_move(s, in, t, c, out);
        return;
    }

    bool turning = false;
    if (rolling) {
        // the roll keeps its speed (roll_speed_keep applied at the landing)
        s.turn_dir = 0;
    } else if (s.push_carry_left > 0) {
        s.turn_dir = 0;                    // an impulse carries her (impulse_body): her own steering waits
    } else if (s.recovery_left > 0 && s.recovery_class == LandingClass::Hard) {
        s.vel.x = stop_curve(s.vel.x, t);  // a hard landing brakes; input waits
        s.turn_dir = 0;
    } else if (in.down && s.down_steps <= p.held_down_steps) {
        // A1.6 held down never brakes: velocity kept for held_down_steps
        s.turn_dir = 0;
    } else {
        // the rework: no skid pose below full speed - her speed as the turn begins decides it
        const float speed_before = std::fabs(s.vel.x);
        turning = ground_velocity(s, in, t);
        if (in.move != 0.0f) s.facing = isgn(in.move);
        if (turning && speed_before >= p.turn_skid_min_speed && s.turn_skid_left == 0 && p.turn_skid_steps > 0) {
            s.turn_skid_left = p.turn_skid_steps;
            emit(out, BodyEventKind::TurnSkid, 0, speed_before, s.pos, s.support);
        }
    }

    const float dx = (s.vel.x + sv.x) * body_step_dt;
    std::int32_t hit = -1;
    const float mx = sweep_x(c, t, s.pos, dx, p.step_up, hit);
    s.pos.x += mx;
    if (hit >= 0 && std::fabs(mx) < std::fabs(dx)) s.vel.x = 0.0f;
    s.pos.y += sv.y * body_step_dt;

    Hit su = find_support(c, t, s.pos, p.step_up, p.step_up);
    if (su.found && su.y > s.pos.y + contact_tol && !headroom_clear(c, t, Vec2{s.pos.x, su.y})) {
        // 2.3 step up only where the raised box fits: under a low ceiling the step blocks her as a
        // wall does (she never stands with her head inside a ceiling).
        s.pos.x -= mx;
        s.vel.x = 0.0f;
        su = find_support(c, t, s.pos, p.step_up, p.step_up);
    }
    if (!su.found) {
        // stepped (or rolled) off an edge: coyote time starts
        if (rolling) emit(out, BodyEventKind::RollEnded, 2, 0.0f, s.pos, s.support);
        s.vel.x += sv.x;
        s.vel.y = sv.y;
        s.phase = BodyPhase::Airborne;
        clear_stretch(s);
        s.arc = ArcKind::WalkOff;
        s.takeoff_speed = std::fabs(s.vel.x);
        s.takeoff_dir = isgn(s.vel.x);
        s.ground_ref_y = s.pos.y;
        s.support = -1;
        s.support_safe = false;
        s.air_jumps_left = p.max_air_jumps;
        s.air_dashes_used = 0;
        s.recovery_left = 0;
        s.phase_steps = 0;
        s.stored_left = 0;
        s.stored_vel = Vec2{};
        s.safe_steps = 0;
        s.down_steps = 0;
        s.turn_dir = 0;
        emit(out, BodyEventKind::TookOff, static_cast<std::uint8_t>(TakeoffKind::WalkOff), 0.0f, s.pos, -1);
        return;
    }
    s.pos.y = su.y;
    s.support = su.seg;
    const CollisionSegment& seg = c.segments[static_cast<std::size_t>(su.seg)];
    s.support_safe = seg.safe;
    s.ground_ref_y = s.pos.y;

    // 2.3 momentum storage: a moving support's velocity, kept momentum_store_steps after it stops.
    const Vec2 nv = seg_velocity(seg);
    const bool moving = nv.x != 0.0f || nv.y != 0.0f;
    if (moving) {
        s.stored_vel = nv;
        s.stored_left = p.momentum_store_steps;
    } else if (s.stored_left > 0) {
        --s.stored_left;
    }

    // A14.2 the safe foothold: "a landing that lasted >= 6 steps on authored safe ground". The
    // foothold is where the stretch began (the landing spot, or where she first stood fully on safe
    // ground), committed once the stretch has lasted safe_foothold_steps; it does not follow her
    // along the stretch, or a cut would return her to the brink she walked off.
    // The foothold is also set back from the ends of the segment the stretch began on, by the box
    // width + foothold_setback (A14.2 as decided 2026-11-27): a landing at the brink never returns
    // her to the brink, from where the held stick would walk her straight back in.
    if (seg.safe && !moving && su.overlap >= p.box_width - 1.0e-3f) {
        if (s.safe_steps == 0) {
            s.safe_start = s.pos;
            s.safe_start_seg = su.seg;
        }
        if (s.safe_steps < counter_cap) ++s.safe_steps;
        if (s.safe_steps == p.safe_foothold_steps) s.foothold = set_back_foothold(c, t, s.safe_start, s.safe_start_seg);
    } else {
        s.safe_steps = 0;
    }

    const bool hard_recovery = s.recovery_left > 0 && s.recovery_class == LandingClass::Hard;
    if (!rolling && !hard_recovery) footsteps(s, t, std::fabs(s.vel.x) * body_step_dt, out);

    if (rolling && s.phase_steps >= p.roll_steps) {
        s.phase = BodyPhase::Grounded;
        s.phase_steps = 0;
        emit(out, BodyEventKind::RollEnded, 0, std::fabs(s.vel.x), s.pos, s.support);
    }
    if (!rolling && s.recovery_left > 0) --s.recovery_left;
}

void mantle_path(const BodyMotion& s, const BodyTuning& t, std::int32_t k, Vec2& pos) {
    const FeelBody& p = t.p;
    const float hw = p.box_width * 0.5f;
    const std::int32_t split = p.mantle_cancel_steps;
    const Vec2 a = s.mantle_from;
    const Vec2 lip = s.mantle_lip;
    if (k <= split) {
        const float u = static_cast<float>(k) / static_cast<float>(split);
        const float rise = 1.0f - (1.0f - u) * (1.0f - u);
        pos.y = a.y + (lip.y - a.y) * rise;
        pos.x = a.x + (lip.x - a.x) * (u * u * u);
    } else {
        const std::int32_t rest = p.mantle_steps - split;
        const float u = rest > 0 ? static_cast<float>(k - split) / static_cast<float>(rest) : 1.0f;
        const float xe = lip.x + static_cast<float>(s.mantle_dir) * (hw + mantle_stand_in);
        pos.x = lip.x + (xe - lip.x) * smoothstep(0.0f, 1.0f, u);
        pos.y = lip.y;
    }
}

void stand_after(BodyMotion& s, const BodyTuning& t, const Collision& c) {
    const Hit su = find_support(c, t, s.pos, place_up, place_up);
    s.vel = Vec2{};
    s.phase_steps = 0;
    s.recovery_left = 0;
    s.dash_dir = 0;
    s.turn_dir = 0;
    clear_stretch(s);
    if (su.found) {
        s.phase = BodyPhase::Grounded;
        s.pos.y = su.y;
        s.support = su.seg;
        s.support_safe = c.segments[static_cast<std::size_t>(su.seg)].safe;
        s.ground_ref_y = s.pos.y;
        s.air_jumps_left = t.p.max_air_jumps;
        s.air_dashes_used = 0;
    } else {
        s.phase = BodyPhase::Airborne;
        s.support = -1;
        s.support_safe = false;
        s.ground_ref_y = s.pos.y;
    }
}

void step_mantle(BodyMotion& s, const BodyInput& in, const BodyTuning& t, const Collision& c, BodyEvents& out) {
    const FeelBody& p = t.p;
    if (s.phase_steps < counter_cap) ++s.phase_steps;
    const std::int32_t k = s.phase_steps;
    if (k >= p.mantle_cancel_steps && jump_buffered(s, t)) {
        // jump-cancel: she is up at the lip; a standing jump from there (standstill assist applies)
        mantle_path(s, t, p.mantle_cancel_steps <= k ? k : p.mantle_cancel_steps, s.pos);
        stand_after(s, t, c);
        emit(out, BodyEventKind::MantleEnded, 1, 0.0f, s.pos, s.support);
        if (s.phase == BodyPhase::Grounded) {
            do_jump(s, in, t, Vec2{}, TakeoffKind::Jump, out);
            air_move(s, in, t, c, out);
        }
        return;
    }
    const Vec2 prev = s.pos;
    mantle_path(s, t, min_of(k, p.mantle_steps), s.pos);
    s.vel = Vec2{(s.pos.x - prev.x) / body_step_dt, (s.pos.y - prev.y) / body_step_dt};
    if (k >= p.mantle_steps) {
        stand_after(s, t, c);
        emit(out, BodyEventKind::MantleEnded, 0, 0.0f, s.pos, s.support);
    }
}

// Where she is put down (place_body, the respawn) begins a safe stretch on that very spot: the
// stretch would otherwise begin where her first step took her, and each placement would move the
// foothold one step's walk on (toward the brink, when the stick is held toward it).
void seed_stretch(BodyMotion& s, const Collision& c) {
    s.safe_steps = 0;
    if (s.phase != BodyPhase::Grounded || s.support < 0 || static_cast<std::size_t>(s.support) >= c.segments.size()) return;
    const CollisionSegment& seg = c.segments[static_cast<std::size_t>(s.support)];
    const Vec2 v = seg_velocity(seg);
    if (!seg.safe || v.x != 0.0f || v.y != 0.0f) return;
    s.safe_steps = 1;
    s.safe_start = s.pos;
    s.safe_start_seg = s.support;
}

void step_void(BodyMotion& s, const BodyTuning& t, const Collision& c, BodyEvents& out) {
    if (s.phase_steps < counter_cap) ++s.phase_steps;
    // Keep falling visually into the chasm during the short respawn cut instead of freezing in mid-air
    if (s.phase_steps < t.p.void_cut_steps) {
        s.vel.y = gravity_step(s.vel.y, t.p.fall_gravity, 0.5f, t.p.terminal_speed);
        s.pos.y += s.vel.y * body_step_dt;
        return;
    }
    s.pos = s.foothold;
    stand_after(s, t, c);
    s.jump_buffer_age = -1;
    s.strike_buffer_age = -1;
    s.safe_steps = 0;
    s.stored_left = 0;
    s.down_steps = 0;
    // The respawn step begins the next safe stretch at the foothold itself: the stretch would
    // otherwise begin where the first step after the respawn took her, and each cut would bring the
    // foothold a step's walk nearer the brink (the creep the verifier measured, 2 mm per cut).
    seed_stretch(s, c);
    // The stick held through the cut moves her no more until it is let go: she does not walk
    // straight back into the void she fell in (decision 5).
    s.move_latched = true;
    emit(out, BodyEventKind::Respawned, 0, 0.0f, s.pos, s.support);
}

// ---- the rework 5.4 / ruling 6: the dash ----

// The dash ends: at run speed toward its side ("ends at run speed"; 0 when a wall stopped it), on the ground when it
// ran along the ground to its end, else in the air (falling from vy 0). why: DashEnded's detail.
void end_dash(BodyMotion& s, const BodyTuning& t, std::uint8_t why, BodyEvents& out) {
    const FeelBody& p = t.p;
    const float run = p.run_speed + max_of(0.0f, s.run_cap_bonus);
    const float dir = static_cast<float>(s.dash_dir);
    s.vel = Vec2{why == 1 ? 0.0f : dir * min_of(p.dash_speed, run), 0.0f};
    s.phase_steps = 0;
    s.dash_dir = 0;
    if (s.support >= 0) {
        s.phase = BodyPhase::Grounded;
        s.recovery_left = 0;
        s.arc = ArcKind::None;
    } else {
        s.phase = BodyPhase::Airborne;
        s.takeoff_speed = std::fabs(s.vel.x);
        s.takeoff_dir = isgn(s.vel.x);
    }
    emit(out, BodyEventKind::DashEnded, why, std::fabs(s.vel.x), s.pos, s.support);
}

// One step of a dash: dash_speed toward its side, no gravity. Along the ground it steps up and down risers as a run
// does; off an edge it goes straight on (coyote time counts from the edge: 2.3); a floor met at her feet in the air
// takes her on along it; a wall ends it at once.
void step_dash(BodyMotion& s, const BodyTuning& t, const Collision& c, BodyEvents& out) {
    const FeelBody& p = t.p;
    if (s.phase_steps < counter_cap) ++s.phase_steps;
    s.vel = Vec2{static_cast<float>(s.dash_dir) * p.dash_speed, 0.0f};
    bool blocked = false;
    if (s.support >= 0) {
        const Vec2 sv = support_velocity(s, c);
        const float dx = (s.vel.x + sv.x) * body_step_dt;
        std::int32_t hit = -1;
        const float mx = sweep_x(c, t, s.pos, dx, p.step_up, hit);
        s.pos.x += mx;
        blocked = hit >= 0 && std::fabs(mx) < std::fabs(dx);
        s.pos.y += sv.y * body_step_dt;
        Hit su = find_support(c, t, s.pos, p.step_up, p.step_up);
        if (su.found && su.y > s.pos.y + contact_tol && !headroom_clear(c, t, Vec2{s.pos.x, su.y})) {
            s.pos.x -= mx;   // a step under a low ceiling stops her as a wall does (2.3)
            blocked = true;
            su = find_support(c, t, s.pos, p.step_up, p.step_up);
        }
        if (su.found) {
            s.pos.y = su.y;
            s.support = su.seg;
            s.support_safe = c.segments[static_cast<std::size_t>(su.seg)].safe;
            s.ground_ref_y = s.pos.y;
        } else {
            s.support = -1;
            s.support_safe = false;
            clear_stretch(s);
            s.arc = ArcKind::WalkOff;
            s.ground_ref_y = s.pos.y;
            s.takeoff_speed = p.run_speed;
            s.takeoff_dir = s.dash_dir;
            emit(out, BodyEventKind::TookOff, static_cast<std::uint8_t>(TakeoffKind::WalkOff), 0.0f, s.pos, -1);
        }
    } else {
        if (s.air_steps < counter_cap) ++s.air_steps;
        const float dx = s.vel.x * body_step_dt;
        std::int32_t hit = -1;
        const float mx = sweep_x(c, t, s.pos, dx, p.ledge_pop, hit);
        s.pos.x += mx;
        blocked = hit >= 0 && std::fabs(mx) < std::fabs(dx);
        const Hit su = find_support(c, t, s.pos, p.ledge_pop, 0.0f);
        if (su.found) {
            s.pos.y = su.y;
            s.support = su.seg;
            s.support_safe = c.segments[static_cast<std::size_t>(su.seg)].safe;
            s.ground_ref_y = s.pos.y;
            s.air_jumps_left = p.max_air_jumps;
            s.air_dashes_used = 0;
            clear_stretch(s);
            emit(out, BodyEventKind::Landed, static_cast<std::uint8_t>(LandingClass::Light), 0.0f, s.pos, su.seg);
        }
    }
    s.safe_steps = 0;
    if (blocked) {
        end_dash(s, t, 1, out);
    } else if (s.phase_steps >= p.dash_steps) {
        end_dash(s, t, 0, out);
    }
}

void age_buffers(BodyMotion& s, const BodyTuning& t) {
    if (s.jump_buffer_age >= 0) {
        ++s.jump_buffer_age;
        if (s.jump_buffer_age > t.p.jump_buffer_steps) {
            s.jump_buffer_age = -1;
            s.jump_buffer_ground = false;
        }
    }
    if (s.strike_buffer_age >= 0) {
        ++s.strike_buffer_age;
        if (s.strike_buffer_age > t.p.strike_buffer_steps) s.strike_buffer_age = -1;
    }
    if (s.dash_buffer_age >= 0) {
        ++s.dash_buffer_age;
        if (s.dash_buffer_age > t.p.dash_buffer_steps) s.dash_buffer_age = -1;
    }
}

void register_presses(BodyMotion& s, const BodyInput& in) {
    if (in.jump_pressed) {
        s.jump_buffer_age = 0;
        s.jump_buffer_ground = false;   // a new press is decided anew (ruling 8)
    }
    if (in.strike_pressed) s.strike_buffer_age = 0;
    if (in.dash_pressed) s.dash_buffer_age = 0;
    // A1.4: once the strike or the cap is pressed in an airborne stretch, its arc is locked (ruling 7: in a combat
    // chapter only by a down strike).
    if (s.phase == BodyPhase::Airborne && locks_arc(s, in)) s.stretch_locked = true;
}

BodyInput sanitize(const BodyInput& raw) {
    BodyInput in = raw;
    if (!std::isfinite(in.move)) in.move = 0.0f;
    in.move = clamp_of(in.move, -1.0f, 1.0f);
    return in;
}

// ---- trace and digest ----

const char* const hex_digits = "0123456789abcdef";

std::uint32_t float_bits(float v) {
    std::uint32_t u = 0;
    std::memcpy(&u, &v, sizeof u);
    return u;
}

void put_hex32(std::string& out, std::uint32_t u) {
    for (std::int32_t shift = 28; shift >= 0; shift -= 4) {
        out += hex_digits[(u >> static_cast<std::uint32_t>(shift)) & 15u];
    }
}

void put_float(std::string& out, float v) { put_hex32(out, float_bits(v)); }

struct Fnv {
    std::uint64_t h = 14695981039346656037ull;
    void byte(std::uint8_t b) {
        h ^= static_cast<std::uint64_t>(b);
        h *= 1099511628211ull;
    }
    void u32(std::uint32_t v) {
        for (std::int32_t i = 0; i < 4; ++i) byte(static_cast<std::uint8_t>((v >> (8 * i)) & 255u));
    }
    void i32(std::int32_t v) { u32(static_cast<std::uint32_t>(v)); }
    void f(float v) { u32(float_bits(v)); }
    void v2(Vec2 v) {
        f(v.x);
        f(v.y);
    }
    void b(bool v) { byte(v ? 1u : 0u); }
};

bool read_xy(json::Fields& f, std::string_view key, Vec2& out, bool required) {
    float xy[2] = {0.0f, 0.0f};
    if (!f.floats(key, xy, 2, required)) return false;
    out = Vec2{xy[0], xy[1]};
    return true;
}

void read_segments(const json::Value& arr, SegmentKind kind, std::string_view what, Collision& out, json::Diag& diag) {
    if (!arr.is_array()) {
        diag.error(arr, cat({"collision.", what, " must be an array"}));
        return;
    }
    for (std::size_t i = 0; i < arr.size(); ++i) {
        const json::Value& item = arr.at(i);
        json::Fields f(item, diag, cat({"collision.", what}));
        if (!f.valid()) continue;
        CollisionSegment s;
        s.kind = kind;
        const bool ok_a = read_xy(f, "a", s.a, true);
        const bool ok_b = read_xy(f, "b", s.b, true);
        if (kind == SegmentKind::Ground) {
            const std::vector<std::string_view> kinds = {"ground", "wall", "ceiling"};
            f.choice("kind", kinds, 0);  // authoring names only; the slope decides floor or wall
        }
        if (kind != SegmentKind::Barrier) s.safe = f.flag("safe", false);
        // the rework 15.25: a segment's id survives the parser (the changing geometry finds it by name)
        const std::string id = f.str("id", "");
        if (kind == SegmentKind::Barrier) s.lokum_only = f.flag("lokum_only", false);
        if (kind != SegmentKind::Barrier) read_xy(f, "velocity", s.velocity, false);
        f.finish();
        if (!ok_a || !ok_b) continue;
        if (!collision_segment_usable(s)) {
            diag.warn(item, cat({"collision.", what, ": a zero-length or non-finite segment is ignored"}));
            continue;
        }
        if (!id.empty()) {
            if (collision_named(out, id) >= 0) {
                diag.error(item, cat({"collision.", what, ": the id '", id, "' names another segment already"}));
            }
            CollisionName n;
            n.segment = static_cast<std::int32_t>(out.segments.size());
            n.id = id;
            out.names.push_back(n);
        }
        out.segments.push_back(s);
    }
}

void read_boxes(const json::Value& arr, std::string_view what, std::vector<CollisionBox>& out, json::Diag& diag) {
    if (!arr.is_array()) {
        diag.error(arr, cat({"collision.", what, " must be an array"}));
        return;
    }
    for (std::size_t i = 0; i < arr.size(); ++i) {
        const json::Value& item = arr.at(i);
        json::Fields f(item, diag, cat({"collision.", what}));
        if (!f.valid()) continue;
        CollisionBox b;
        const bool ok_min = read_xy(f, "min", b.lo, true);
        const bool ok_max = read_xy(f, "max", b.hi, true);
        f.str("id", "");
        f.finish();
        if (!ok_min || !ok_max) continue;
        if (!collision_box_usable(b)) {
            diag.warn(item, cat({"collision.", what, ": an inverted or non-finite box is ignored"}));
            continue;
        }
        out.push_back(b);
    }
}

// The cut gravity with which a jump launched at v0 and released after release_min_steps of rise
// peaks at min_jump_apex (bisection against the step integrator itself).
float solve_cut_gravity(const BodyTuning& t, float v0) {
    const FeelBody& p = t.p;
    float lo = t.g_up;
    float hi = 4000.0f;
    BodyTuning probe = t;
    probe.g_cut = lo;
    if (simulate_arc_rise(probe, v0, p.release_min_steps, nullptr) <= p.min_jump_apex) return lo;
    for (std::int32_t it = 0; it < 60; ++it) {
        probe.g_cut = 0.5f * (lo + hi);
        if (simulate_arc_rise(probe, v0, p.release_min_steps, nullptr) > p.min_jump_apex) {
            lo = probe.g_cut;
        } else {
            hi = probe.g_cut;
        }
    }
    return 0.5f * (lo + hi);
}

}  // namespace body_detail

// ---------------------------------------------------------------------------------------------

void BodyEvents::push(const BodyEvent& e) {
    if (count >= body_max_events) {
        ++dropped;
        return;
    }
    items[static_cast<std::size_t>(count)] = e;
    ++count;
}

bool collision_segment_usable(const CollisionSegment& s) {
    if (!body_detail::finite2(s.a) || !body_detail::finite2(s.b)) return false;
    const float dx = s.b.x - s.a.x;
    const float dy = s.b.y - s.a.y;
    return dx * dx + dy * dy > body_detail::min_segment_length * body_detail::min_segment_length;
}

bool collision_box_usable(const CollisionBox& b) {
    return body_detail::finite2(b.lo) && body_detail::finite2(b.hi) && b.lo.x <= b.hi.x && b.lo.y <= b.hi.y;
}

std::int32_t collision_named(const Collision& c, std::string_view id) {
    for (const CollisionName& n : c.names) {
        if (n.id == id) return n.segment;
    }
    return -1;
}

std::int32_t check_collision(const Collision& c, std::vector<std::string>& messages) {
    std::int32_t n = 0;
    for (std::size_t i = 0; i < c.segments.size(); ++i) {
        const CollisionSegment& s = c.segments[i];
        if (!body_detail::finite2(s.a) || !body_detail::finite2(s.b)) {
            messages.push_back(cat({"segment ", fmt_int(static_cast<std::int64_t>(i)), ": non-finite end, ignored"}));
            ++n;
        } else if (!collision_segment_usable(s)) {
            messages.push_back(cat({"segment ", fmt_int(static_cast<std::int64_t>(i)), ": zero length, ignored"}));
            ++n;
        } else if (!body_detail::finite2(s.velocity)) {
            messages.push_back(cat({"segment ", fmt_int(static_cast<std::int64_t>(i)), ": non-finite velocity, treated as still"}));
            ++n;
        } else if (s.kind == SegmentKind::OneWay) {
            const float dx = std::fabs(s.b.x - s.a.x);
            const float dy = std::fabs(s.b.y - s.a.y);
            if (!(dx > 1.0e-6f) || dy > dx) {
                messages.push_back(cat({"segment ", fmt_int(static_cast<std::int64_t>(i)), ": a one-way ledge steeper than 45 degrees, ignored"}));
                ++n;
            }
        }
    }
    for (std::size_t i = 0; i < c.voids.size(); ++i) {
        if (!collision_box_usable(c.voids[i])) {
            messages.push_back(cat({"void ", fmt_int(static_cast<std::int64_t>(i)), ": inverted or non-finite, ignored"}));
            ++n;
        }
    }
    for (std::size_t i = 0; i < c.no_vault.size(); ++i) {
        if (!collision_box_usable(c.no_vault[i])) {
            messages.push_back(cat({"no_vault ", fmt_int(static_cast<std::int64_t>(i)), ": inverted or non-finite, ignored"}));
            ++n;
        }
    }
    return n;
}

bool parse_collision(const json::Value& v, Collision& out, json::Diag& diag) {
    const std::size_t before = diag.errors().size();
    if (!v.is_object()) {
        diag.error(v, "collision must be an object");
        return false;
    }
    json::Fields f(v, diag, "collision");
    out.plane_z = f.num("plane_z", out.plane_z);
    if (const json::Value* a = f.opt("segments")) body_detail::read_segments(*a, SegmentKind::Ground, "segments", out, diag);
    if (const json::Value* a = f.opt("one_way")) body_detail::read_segments(*a, SegmentKind::OneWay, "one_way", out, diag);
    if (const json::Value* a = f.opt("barriers")) body_detail::read_segments(*a, SegmentKind::Barrier, "barriers", out, diag);
    if (const json::Value* a = f.opt("voids")) body_detail::read_boxes(*a, "voids", out.voids, diag);
    if (const json::Value* a = f.opt("no_vault")) body_detail::read_boxes(*a, "no_vault", out.no_vault, diag);
    f.finish();
    return diag.errors().size() == before;
}

// ---------------------------------------------------------------------------------------------

float simulate_arc_rise(const BodyTuning& t, float vy0, std::int32_t cut_after, std::int32_t* apex_step) {
    const FeelBody& p = t.p;
    float y = 0.0f;
    float vy = vy0;
    float best = 0.0f;
    std::int32_t best_n = 0;
    for (std::int32_t n = 1; n <= 2400; ++n) {
        float g = p.fall_gravity;
        if (vy > 0.0f) g = (cut_after >= 0 && n > cut_after) ? t.g_cut : t.g_up;
        const float mult = std::fabs(vy) < p.hang_speed ? p.hang_gravity_mult : 1.0f;
        vy = body_detail::gravity_step(vy, g, mult, p.terminal_speed);
        y += vy * body_step_dt;
        if (y > best) {
            best = y;
            best_n = n;
        }
        if (vy <= 0.0f && y < best) break;
    }
    if (apex_step != nullptr) *apex_step = best_n;
    return best;
}

float apex_launch_vy(const BodyTuning& t, float rise) {
    if (!std::isfinite(rise) || rise <= 0.0f) return 0.0f;
    const std::size_t n = body_apex_table_size;
    const float step_vy = t.apex_table_max_vy / static_cast<float>(n - 1);
    if (rise >= t.apex_rise[n - 1]) return t.apex_table_max_vy;
    std::size_t i = 1;
    while (i < n && t.apex_rise[i] < rise) ++i;
    float lo = step_vy * static_cast<float>(i - 1);
    float hi = step_vy * static_cast<float>(i);
    // refine against the integrator itself (the table is only the bracket)
    for (std::int32_t it = 0; it < 24; ++it) {
        const float mid = 0.5f * (lo + hi);
        if (simulate_arc_rise(t, mid, -1, nullptr) < rise) {
            lo = mid;
        } else {
            hi = mid;
        }
    }
    const float a = simulate_arc_rise(t, lo, -1, nullptr);
    const float b = simulate_arc_rise(t, hi, -1, nullptr);
    return std::fabs(a - rise) <= std::fabs(b - rise) ? lo : hi;
}

BodyTuning derive_body_tuning(const FeelBody& p) {
    BodyTuning t;
    t.p = p;
    t.run_accel = p.run_speed / p.run_accel_time;
    t.floor_slope_tan = clamp_of(p.max_floor_slope_tan, 0.0f, 6.0f);  // data, never std::tan (replays)
    body_detail::derive_stop(p.run_speed, p.stop_steps, p.stop_skid, t.stop_mult, t.stop_sub);

    // Rise gravity and launch speed so that, WITH the apex hang (A1.5), the running jump peaks at
    // jump_apex_run after jump_apex_steps: closed form over the two gravity bands, then the launch
    // speed is re-solved against the step integrator through the apex table.
    const float h = p.jump_apex_run;
    const float tt = static_cast<float>(p.jump_apex_steps) * body_step_dt;
    const float hv = p.hang_speed;
    const float extra = 1.0f / p.hang_gravity_mult - 1.0f;
    const float a = hv * extra;
    const float b = hv * hv * extra;
    const float q = h / tt;
    const float disc = q * q - b + 2.0f * h * a / tt;
    float v0 = disc > 0.0f ? q + std::sqrt(disc) : 2.0f * q;
    if (v0 <= hv) v0 = 2.0f * q;
    t.g_up = v0 > hv ? (v0 + a) / tt : 2.0f * h / (tt * tt);
    t.g_cut = t.g_up;
    t.apex_table_max_vy = std::sqrt(2.0f * t.g_up * 4.5f) + 1.0f;
    for (std::size_t i = 0; i < body_apex_table_size; ++i) {
        const float vy = t.apex_table_max_vy * static_cast<float>(i) / static_cast<float>(body_apex_table_size - 1);
        t.apex_rise[i] = simulate_arc_rise(t, vy, -1, nullptr);
    }
    t.v0_run = apex_launch_vy(t, p.jump_apex_run);
    t.v0_stand = apex_launch_vy(t, p.jump_apex_stand);

    // A1.4 the release cut gravity: a jump released after release_min_steps of rise peaks at
    // min_jump_apex, standing (g_cut) and running (g_cut_run).
    t.g_cut = body_detail::solve_cut_gravity(t, t.v0_stand);
    t.g_cut_run = max_of(t.g_cut, body_detail::solve_cut_gravity(t, t.v0_run));
    return t;
}

float jump_cut_gravity(const BodyTuning& t, float speed) {
    const float k = t.p.run_speed > 0.0f ? clamp01(std::fabs(speed) / t.p.run_speed) : 0.0f;
    return lerp(t.g_cut, t.g_cut_run, k);
}

float run_cap_bonus_for_links(const FeelBody& p, std::int32_t links) {
    if (links <= 0) return 0.0f;
    const std::int32_t early = min_of(links, 4);
    const std::int32_t late = clamp_of(links - 4, 0, 4);
    const float bonus = static_cast<float>(early) * p.run_cap_link_bonus_early + static_cast<float>(late) * p.run_cap_link_bonus_late;
    return min_of(bonus, p.run_cap_bonus_max);
}

float landing_pelvis_drop(const FeelBody& p, float speed) {
    const float k = p.terminal_speed > 0.0f ? clamp01(speed / p.terminal_speed) : 0.0f;
    return lerp(p.pelvis_drop_min, p.pelvis_drop_max, k);
}

bool stick_in_down_cone(float x, float y) {
    if (!std::isfinite(x) || !std::isfinite(y)) return false;
    return y <= -0.5f && std::fabs(x) <= 0.7f * std::fabs(y);
}

// ---------------------------------------------------------------------------------------------

void place_body(BodyMotion& s, Vec2 feet, const BodyTuning& t, const Collision& c) {
    const float bonus = s.run_cap_bonus;
    const bool combat = s.combat;
    const std::uint32_t clock = s.step;
    s = BodyMotion{};
    s.run_cap_bonus = bonus;
    s.combat = combat;   // the caller's (ruling 2): the chapter's switch outlives a placement
    // ruling 15: in a combat chapter the step is the monotonic kindle clock (R1.4: a flame lit after a respawn is younger
    // than every flame lit before it), so a placement keeps it; elsewhere it restarts at 0 as it always did
    if (combat) s.step = clock;
    s.pos = body_detail::finite2(feet) ? feet : Vec2{};
    s.foothold = s.pos;
    s.ground_ref_y = s.pos.y;
    s.air_jumps_left = t.p.max_air_jumps;
    const body_detail::Hit su = body_detail::find_support(c, t, s.pos, body_detail::place_up, body_detail::place_down);
    if (su.found) {
        s.pos.y = su.y;
        s.phase = BodyPhase::Grounded;
        s.support = su.seg;
        s.support_safe = c.segments[static_cast<std::size_t>(su.seg)].safe;
        s.foothold = s.pos;
        s.ground_ref_y = s.pos.y;
        body_detail::seed_stretch(s, c);
    } else {
        s.phase = BodyPhase::Airborne;
        s.arc = ArcKind::None;
    }
}

void step_body(BodyMotion& s, const BodyInput& raw, const BodyTuning& t, const Collision& c, BodyEvents& out) {
    out.clear();
    BodyInput in = body_detail::sanitize(raw);
    if (s.move_latched) {
        // after a void cut, the held stick waits for a release (step_void)
        if (in.move == 0.0f) {
            s.move_latched = false;
        } else {
            in.move = 0.0f;
        }
    }
    ++s.step;
    body_detail::age_buffers(s, t);
    body_detail::register_presses(s, in);
    // combat (the rework 5.1): a control lock holds this step's stick, walk and down; its presses wait in the buffers
    s.control_locked = s.control_lock_left > 0;
    if (s.control_locked) {
        --s.control_lock_left;
        in.move = 0.0f;
        in.walk = false;
        in.down = false;
    }
    if (s.turn_skid_left > 0) --s.turn_skid_left;
    if (s.dash_cooldown_left > 0) --s.dash_cooldown_left;
    if (s.phase != BodyPhase::Grounded) s.turn_dir = 0;
    if (in.down && body_grounded(s)) {
        if (s.down_steps < body_detail::counter_cap) ++s.down_steps;
    } else {
        s.down_steps = 0;
    }
    // ruling 6: a dash press begins the dash as soon as the body may dash (a landing recovery and a roll are dashed
    // out of), toward the stick or else her facing; it moves on this very step
    if (dash_buffered(s, t) && body_can_dash(s, t)) {
        dash_body(s, t, in.move != 0.0f ? body_detail::isgn(in.move) : s.facing, out);
    }
    switch (s.phase) {
        case BodyPhase::VoidCut:
            body_detail::step_void(s, t, c, out);
            break;
        case BodyPhase::Mantle:
            body_detail::step_mantle(s, in, t, c, out);
            break;
        case BodyPhase::Grounded:
        case BodyPhase::Roll:
            body_detail::step_ground(s, in, t, c, out);
            break;
        case BodyPhase::Airborne:
            body_detail::step_air(s, in, t, c, out);
            break;
        case BodyPhase::Dash:
            body_detail::step_dash(s, t, c, out);
            break;
    }
    // R2: the highest feet since a spring in this stretch (the landing compares its fall with it)
    if (s.spring != 0 && s.phase == BodyPhase::Airborne && s.pos.y > s.spring_apex_y) s.spring_apex_y = s.pos.y;
    body_detail::check_void(s, t, c, out);
    s.in_no_vault = false;
    for (const CollisionBox& b : c.no_vault) {
        if (!collision_box_usable(b)) continue;
        if (s.pos.x >= b.lo.x && s.pos.x <= b.hi.x && s.pos.y >= b.lo.y && s.pos.y <= b.hi.y) {
            s.in_no_vault = true;
            break;
        }
    }
    if (!body_detail::finite2(s.pos) || !body_detail::finite2(s.vel)) {
        // never reached with usable data; a last guard so a bad caller value cannot spread
        s.pos = s.foothold;
        body_detail::stand_after(s, t, c);
    }
    if (s.push_carry_left > 0) --s.push_carry_left;
}

void hold_body(BodyMotion& s, const BodyInput& raw, const BodyTuning& t) {
    (void)t;
    const BodyInput in = body_detail::sanitize(raw);
    body_detail::register_presses(s, in);
}

void launch_body(BodyMotion& s, const BodyTuning& t, float apex_rise, float vx, BodyEvents& out) {
    const float vy = apex_launch_vy(t, apex_rise);
    if (s.phase == BodyPhase::Dash) {
        body_detail::emit(out, BodyEventKind::DashEnded, 2, std::fabs(s.vel.x), s.pos, s.support);   // a bounce ends it
    }
    s.vel = Vec2{std::isfinite(vx) ? vx : 0.0f, vy};
    s.phase = BodyPhase::Airborne;
    body_detail::clear_stretch(s);
    s.arc = ArcKind::Fixed;
    s.takeoff_speed = std::fabs(s.vel.x);
    s.takeoff_dir = body_detail::isgn(s.vel.x);
    s.ground_ref_y = s.pos.y;
    s.support = -1;
    s.support_safe = false;
    s.air_jumps_left = t.p.max_air_jumps;
    s.air_dashes_used = 0;      // the rework: a bounce gives the air dash back as well
    s.dash_dir = 0;
    s.push_carry_left = 0;
    s.turn_dir = 0;
    s.jump_buffer_ground = false;
    s.recovery_left = 0;
    s.phase_steps = 0;
    s.safe_steps = 0;
    s.down_steps = 0;
    body_detail::emit(out, BodyEventKind::TookOff, static_cast<std::uint8_t>(TakeoffKind::Launch), vy, s.pos, -1);
}

bool body_control_locked(const BodyMotion& s) { return s.control_locked || s.control_lock_left > 0; }

void lock_body_control(BodyMotion& s, std::int32_t steps) {
    if (steps > s.control_lock_left) s.control_lock_left = steps;
}

bool body_dashing(const BodyMotion& s) { return s.phase == BodyPhase::Dash; }

bool dash_buffered(const BodyMotion& s, const BodyTuning& t) {
    return s.dash_buffer_age >= 0 && s.dash_buffer_age <= t.p.dash_buffer_steps && !body_control_locked(s);
}

bool body_can_dash(const BodyMotion& s, const BodyTuning& t) {
    if (body_control_locked(s) || s.dash_cooldown_left > 0 || t.p.dash_steps <= 0) return false;
    switch (s.phase) {
        case BodyPhase::Grounded:
        case BodyPhase::Roll:
            return true;
        case BodyPhase::Airborne:
            return s.air_dashes_used < t.p.max_air_dashes;
        case BodyPhase::Mantle:
        case BodyPhase::VoidCut:
        case BodyPhase::Dash:
            return false;
    }
    return false;
}

bool dash_body(BodyMotion& s, const BodyTuning& t, std::int32_t dir, BodyEvents& out) {
    if (!body_can_dash(s, t)) return false;
    const std::int32_t d = dir > 0 ? 1 : (dir < 0 ? -1 : (s.facing < 0 ? -1 : 1));
    const bool air = s.phase == BodyPhase::Airborne;
    if (s.phase == BodyPhase::Roll) {
        body_detail::emit(out, BodyEventKind::RollEnded, 3, std::fabs(s.vel.x), s.pos, s.support);   // dashed out of
    }
    if (air) {
        ++s.air_dashes_used;
        s.arc = ArcKind::Fixed;   // after an air dash: no release cut (she falls from vy 0) and no coyote jump
        s.ceiling_grace_left = 0;
        s.grace_vy = 0.0f;
    }
    s.phase = BodyPhase::Dash;
    s.phase_steps = 0;
    s.dash_dir = d;
    s.facing = d;
    s.dash_cooldown_left = t.p.dash_cooldown_steps;
    s.dash_buffer_age = -1;
    s.vel = Vec2{static_cast<float>(d) * t.p.dash_speed, 0.0f};
    s.recovery_left = 0;   // the rework: a dash cancels a landing recovery from its first step
    s.turn_dir = 0;
    s.turn_skid_left = 0;
    s.down_steps = 0;
    s.stored_left = 0;
    s.stored_vel = Vec2{};
    s.push_carry_left = 0;
    body_detail::emit(out, BodyEventKind::Dashed, air ? 1 : 0, t.p.dash_speed, s.pos, s.support);
    return true;
}

void impulse_body(BodyMotion& s, const BodyTuning& t, Vec2 dv, std::int32_t carry_steps, BodyEvents& out) {
    (void)t;
    if (!body_detail::finite2(dv) || s.phase == BodyPhase::VoidCut) return;
    if (s.phase == BodyPhase::Dash) {
        // a shove ends a dash under way where it is
        s.dash_dir = 0;
        s.phase_steps = 0;
        s.phase = s.support >= 0 ? BodyPhase::Grounded : BodyPhase::Airborne;
        s.recovery_left = 0;
        body_detail::emit(out, BodyEventKind::DashEnded, 2, std::fabs(s.vel.x), s.pos, s.support);
    } else if (s.phase == BodyPhase::Mantle) {
        // a shove takes her off the lip
        s.phase = BodyPhase::Airborne;
        s.phase_steps = 0;
        body_detail::clear_stretch(s);
        s.arc = ArcKind::Fixed;
        s.support = -1;
        s.support_safe = false;
        body_detail::emit(out, BodyEventKind::MantleEnded, 3, 0.0f, s.pos, -1);
    }
    s.vel.x += dv.x;
    if (carry_steps > s.push_carry_left) s.push_carry_left = carry_steps;
    s.turn_dir = 0;
    if (s.phase == BodyPhase::Grounded || s.phase == BodyPhase::Roll) {
        if (dv.y > 0.0f) {
            if (s.phase == BodyPhase::Roll) body_detail::emit(out, BodyEventKind::RollEnded, 3, 0.0f, s.pos, s.support);
            s.vel.y = dv.y;
            s.phase = BodyPhase::Airborne;
            body_detail::clear_stretch(s);
            s.arc = ArcKind::Fixed;   // A1.5: a shove's rise is never cut
            s.takeoff_speed = std::fabs(s.vel.x);
            s.takeoff_dir = body_detail::isgn(s.vel.x);
            s.ground_ref_y = s.pos.y;
            s.support = -1;
            s.support_safe = false;
            s.recovery_left = 0;
            s.phase_steps = 0;
            s.safe_steps = 0;
            s.down_steps = 0;
            s.stored_left = 0;
            s.stored_vel = Vec2{};
            body_detail::emit(out, BodyEventKind::TookOff, static_cast<std::uint8_t>(TakeoffKind::Push), s.vel.y, s.pos, -1);
        }
    } else {
        s.vel.y += dv.y;
        if (dv.y > 0.0f) {
            s.arc = ArcKind::Fixed;
            s.ceiling_grace_left = 0;
            s.grace_vy = 0.0f;
        }
    }
}

void mark_body_spring(BodyMotion& s, bool perfect, float light_fall, float extra) {
    if (s.phase != BodyPhase::Airborne) return;
    s.spring = perfect ? 2 : 1;
    s.spring_apex_y = s.pos.y;
    const float fall = std::isfinite(light_fall) ? max_of(0.0f, light_fall) : 0.0f;
    const float more = std::isfinite(extra) ? max_of(0.0f, extra) : 0.0f;
    s.spring_light_fall = fall + more;
}

bool body_grounded(const BodyMotion& s) {
    return s.phase == BodyPhase::Grounded || s.phase == BodyPhase::Roll || (s.phase == BodyPhase::Dash && s.support >= 0);
}

bool body_recovering(const BodyMotion& s) {
    return s.phase == BodyPhase::Roll || (s.phase == BodyPhase::Grounded && s.recovery_left > 0);
}

bool jump_buffered(const BodyMotion& s, const BodyTuning& t) {
    return s.jump_buffer_age >= 0 && s.jump_buffer_age <= t.p.jump_buffer_steps && !body_control_locked(s);
}

bool strike_buffered(const BodyMotion& s, const BodyTuning& t) {
    return s.strike_buffer_age >= 0 && s.strike_buffer_age <= t.p.strike_buffer_steps && !body_control_locked(s);
}

void consume_strike_buffer(BodyMotion& s) { s.strike_buffer_age = -1; }

void body_box(const BodyMotion& s, const BodyTuning& t, Vec2& lo, Vec2& hi) {
    const float hw = t.p.box_width * 0.5f;
    lo = Vec2{s.pos.x - hw, s.pos.y};
    hi = Vec2{s.pos.x + hw, s.pos.y + t.p.box_height};
}

// ---------------------------------------------------------------------------------------------

std::string_view body_phase_name(BodyPhase p) {
    switch (p) {
        case BodyPhase::Grounded: return "grounded";
        case BodyPhase::Airborne: return "airborne";
        case BodyPhase::Mantle: return "mantle";
        case BodyPhase::Roll: return "roll";
        case BodyPhase::VoidCut: return "void_cut";
        case BodyPhase::Dash: return "dash";
    }
    return "?";
}

std::string_view body_event_name(BodyEventKind k) {
    switch (k) {
        case BodyEventKind::TookOff: return "took_off";
        case BodyEventKind::Landed: return "landed";
        case BodyEventKind::Rolled: return "rolled";
        case BodyEventKind::RollEnded: return "roll_ended";
        case BodyEventKind::Mantled: return "mantled";
        case BodyEventKind::MantleEnded: return "mantle_ended";
        case BodyEventKind::HeadBump: return "head_bump";
        case BodyEventKind::CornerCorrected: return "corner_corrected";
        case BodyEventKind::TurnSkid: return "turn_skid";
        case BodyEventKind::Footstep: return "footstep";
        case BodyEventKind::VoidCut: return "void_cut";
        case BodyEventKind::Respawned: return "respawned";
        case BodyEventKind::Dashed: return "dashed";
        case BodyEventKind::DashEnded: return "dash_ended";
    }
    return "?";
}

std::string_view landing_class_name(LandingClass c) {
    switch (c) {
        case LandingClass::Light: return "light";
        case LandingClass::Hard: return "hard";
        case LandingClass::Roll: return "roll";
    }
    return "?";
}

std::string_view takeoff_kind_name(TakeoffKind k) {
    switch (k) {
        case TakeoffKind::Jump: return "jump";
        case TakeoffKind::CoyoteJump: return "coyote_jump";
        case TakeoffKind::WalkOff: return "walk_off";
        case TakeoffKind::Launch: return "launch";
        case TakeoffKind::DoubleJump: return "double_jump";
        case TakeoffKind::Push: return "push";
    }
    return "?";
}

void append_body_trace(std::string& out, const BodyMotion& s, const BodyInput& in, const BodyEvents& ev) {
    using body_detail::put_float;
    append_int(out, static_cast<std::int64_t>(s.step));
    out += ' ';
    put_float(out, in.move);
    out += ' ';
    const std::size_t mark = out.size();
    if (in.walk) out += 'w';
    if (in.down) out += 'd';
    if (in.jump_pressed) out += 'J';
    if (in.jump_held) out += 'j';
    if (in.strike_pressed) out += 'S';
    if (in.strike_held) out += 's';
    if (in.cap_pressed) out += 'C';
    if (in.cap_held) out += 'c';
    if (in.dash_pressed) out += 'A';
    if (out.size() == mark) out += '-';
    out += ' ';
    out += body_phase_name(s.phase);
    out += ' ';
    put_float(out, s.pos.x);
    out += ' ';
    put_float(out, s.pos.y);
    out += ' ';
    put_float(out, s.vel.x);
    out += ' ';
    put_float(out, s.vel.y);
    out += ' ';
    append_int(out, s.support);
    out += ' ';
    append_int(out, static_cast<std::int64_t>(s.arc));
    out += ' ';
    append_int(out, s.air_steps);
    out += ' ';
    append_int(out, s.jump_buffer_age);
    out += ' ';
    append_int(out, s.recovery_left);
    out += ' ';
    append_int(out, s.phase_steps);
    for (std::int32_t i = 0; i < ev.count; ++i) {
        const BodyEvent& e = ev.items[static_cast<std::size_t>(i)];
        out += ' ';
        out += body_event_name(e.kind);
        out += ':';
        append_int(out, e.detail);
        out += ':';
        put_float(out, e.speed);
    }
    out += '\n';
}

std::uint64_t body_digest(const BodyMotion& s) {
    body_detail::Fnv h;
    h.v2(s.pos);
    h.v2(s.vel);
    h.i32(static_cast<std::int32_t>(s.phase));
    h.i32(s.facing);
    h.i32(s.support);
    h.b(s.support_safe);
    h.b(s.in_no_vault);
    h.u32(s.step);
    h.f(s.run_cap_bonus);
    h.i32(static_cast<std::int32_t>(s.arc));
    h.i32(s.air_steps);
    h.f(s.takeoff_speed);
    h.i32(s.takeoff_dir);
    h.b(s.stretch_locked);
    h.b(s.cut_active);
    h.f(s.cut_gravity);
    h.f(s.ground_ref_y);
    h.i32(s.jump_buffer_age);
    h.i32(s.strike_buffer_age);
    h.i32(s.recovery_left);
    h.i32(static_cast<std::int32_t>(s.recovery_class));
    h.i32(s.phase_steps);
    h.i32(s.ceiling_grace_left);
    h.f(s.grace_vy);
    h.i32(s.down_steps);
    h.v2(s.stored_vel);
    h.i32(s.stored_left);
    h.i32(s.turn_skid_left);
    h.v2(s.mantle_from);
    h.v2(s.mantle_lip);
    h.i32(s.mantle_dir);
    h.v2(s.foothold);
    h.i32(s.safe_steps);
    h.v2(s.safe_start);
    h.i32(s.safe_start_seg);
    h.b(s.move_latched);
    h.v2(s.void_entry);
    h.i32(static_cast<std::int32_t>(s.last_landing));
    h.f(s.last_landing_speed);
    h.f(s.stride_acc);
    h.i32(s.next_foot);
    // R2's fields, folded only once a spring has marked a stretch (a body that never sprang hashes as before)
    if (s.spring != 0 || s.last_landing_spring != 0) {
        h.byte(s.spring);
        h.f(s.spring_apex_y);
        h.f(s.spring_light_fall);
        h.byte(s.last_landing_spring);
    }
    // v1.0's double jump (a7e4c95 left them out of "every field above")
    h.i32(s.air_jumps_left);
    h.i32(s.double_jump_steps);
    // the rework of 2026-12-01, folded only when not at rest (a body that never turned, dashed, was locked or shoved,
    // pressed near the ground or played a combat chapter hashes as before)
    if (s.combat || s.turn_dir != 0 || s.jump_buffer_ground || s.dash_dir != 0 || s.dash_cooldown_left != 0 ||
        s.air_dashes_used != 0 || s.dash_buffer_age >= 0 || s.control_lock_left != 0 || s.control_locked ||
        s.push_carry_left != 0) {
        h.b(s.combat);
        h.i32(s.turn_dir);
        h.b(s.jump_buffer_ground);
        h.i32(s.dash_dir);
        h.i32(s.dash_cooldown_left);
        h.i32(s.air_dashes_used);
        h.i32(s.dash_buffer_age);
        h.i32(s.control_lock_left);
        h.b(s.control_locked);
        h.i32(s.push_carry_left);
    }
    return h.h;
}

}  // namespace st
