// st_foes.cpp - the foes, projectiles, sparks, breakables and the terrain view (see st_foes.h).
// The terrain view, the defaults, moth_may_put_out, the names and the hashes are the architecture pass's; builder 1
// wrote the behaviour (the moth, the beetle, the crow and their elders; projectiles; sparks; breakables), the parsers
// and the views (2026-12-01).
#include "st_foes.h"

#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>

#include "st_body.h"
#include "st_combat_types.h"
#include "st_json.h"
#include "st_math.h"
#include "st_rng.h"
#include "st_str.h"
#include "st_strike.h"

namespace st {

// Named namespace (not anonymous): Unreal may compile core files in one unity blob.
namespace foes_detail {

constexpr float contact_tol = 1.0e-4f;
constexpr float dt = body_step_dt;
constexpr float steps_per_s = static_cast<float>(body_steps_per_second);
constexpr float two_pi = 6.28318530717958647692f;

bool solid_for(const CollisionSegment& s, TerrainUser who) {
    if (s.kind == SegmentKind::Barrier && s.lokum_only) return who == TerrainUser::Lokum || who == TerrainUser::Shell;
    return true;
}

bool is_floor(const CollisionSegment& s, float slope_tan) {
    const float dx = std::fabs(s.b.x - s.a.x);
    const float dy = std::fabs(s.b.y - s.a.y);
    return dx > 1.0e-6f && dy <= dx * slope_tan;
}

float floor_y_at(const CollisionSegment& s, float x) {
    const float dx = s.b.x - s.a.x;
    const float k = clamp_of((x - s.a.x) / dx, 0.0f, 1.0f);
    return s.a.y + (s.b.y - s.a.y) * k;
}

// The x range of the part of s inside lo <= y <= hi (st_body's clip_band).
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

// Liang-Barsky: does s pass through the open box?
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

// A lamp's takes-window [from, to) in minutes, wrapping at midnight; -1 takes any hour (st_strike's rule).
bool lamp_takes(const StrikeLamp& l, std::int32_t hour) {
    if (l.takes_from_min < 0 || l.takes_to_min < 0) return true;
    if (hour < 0) return false;
    if (l.takes_from_min <= l.takes_to_min) return hour >= l.takes_from_min && hour < l.takes_to_min;
    return hour >= l.takes_from_min || hour < l.takes_to_min;
}

ProjectileTuning projectile(float speed, std::int32_t life, Vec2 half, float damage) {
    ProjectileTuning t;
    t.speed = speed;
    t.life_steps = life;
    t.half = half;
    t.damage = damage;
    return t;
}

// ---- small pieces of behaviour ----

std::size_t idx(std::int32_t i) { return static_cast<std::size_t>(i); }

std::int32_t sign_i(float v) { return v < 0.0f ? -1 : 1; }

std::int32_t rounded(float v) { return static_cast<std::int32_t>(std::floor(v + 0.5f)); }

// An elder's tell is 15 % shorter (5.6); at least one step.
std::int32_t tell_of(const Foe& f, const FoeTunings& t, std::int32_t steps) {
    if (!f.elder) return steps;
    return max_of(1, rounded(static_cast<float>(steps) * t.common.elder_tell_mult));
}

const FacingBox& hurt_of(FoeKind k, const FoeTunings& t) {
    switch (k) {
        case FoeKind::Beetle: return t.beetle.hurt;
        case FoeKind::Crow: return t.crow.hurt;
        case FoeKind::Moth:
        case FoeKind::Count: break;
    }
    return t.moth.hurt;
}

bool flyer(const Foe& f) { return f.kind != FoeKind::Beetle; }

// A flyer's bottom below its centre (its hurt box's lower edge); 0 for the beetle (pos is its feet).
float bottom_of(const Foe& f, const FoeTunings& t) { return flyer(f) ? hurt_of(f.kind, t).y0 : 0.0f; }

Vec2 steer(Vec2 pos, Vec2 target, float speed) {
    const Vec2 d = target - pos;
    const float len = length(d);
    const float most = max_of(0.0f, speed) * dt;
    if (len <= most || len <= 0.0f) return target;
    return pos + d * (most / len);
}

// A periodic offset: amplitude x sin(2 pi hz t) at the foe's free-running counter (deterministic trig, st_strike).
float wave_of(std::int32_t anim, float hz, float amplitude) {
    const float cycles = static_cast<float>(anim) * hz / steps_per_s;
    const float frac = cycles - std::floor(cycles);
    return amplitude * det_dir_from_deg(360.0f * frac).y;
}

void push_event(CombatEvents& ev, CombatEventKind kind, std::uint32_t step, Vec2 at, std::int32_t subject, std::int32_t value) {
    CombatEvent e;
    e.kind = kind;
    e.step = step;
    e.at = at;
    e.target = TargetKind::Foe;
    e.subject = subject;
    e.value = value;
    ev.push(e);
}

void spawn_at_her(FoeStepOut& out, ProjectileKind kind, const Foe& f, Vec2 from, Vec2 aim) {
    if (out.spawn_count >= combat_max_spawns) return;
    ProjectileSpawn s;
    s.kind = kind;
    s.faction = Faction::Foe;
    s.pos = from;
    s.aim = aim;
    s.source_kind = TargetKind::Foe;
    s.source = f.layout_index;
    out.spawns[idx(out.spawn_count)] = s;
    ++out.spawn_count;
}

// Keeps a flyer's bottom above the floor under it (knocked or steered into the ground).
void keep_above_floor(Foe& f, const FoeTunings& t, const TerrainView& terrain) {
    const float bottom = bottom_of(f, t);
    float floor_y = 0.0f;
    if (terrain_floor_below(terrain, TerrainUser::Foe, f.pos.x, f.pos.y, -bottom, 50.0f, floor_y) && f.pos.y + bottom < floor_y) {
        f.pos.y = floor_y - bottom;
    }
}

// Gravity on a foe off the ground (a crashed crow, a fallen moth, a beetle off an edge) until it lands.
void fall(Foe& f, const FoeTunings& t, const TerrainView& terrain) {
    if (f.grounded) {
        f.vel = Vec2{};
        return;
    }
    f.vel.x = 0.0f;
    f.vel.y -= t.common.gravity * dt;
    const float bottom = bottom_of(f, t);
    const float drop = max_of(0.0f, -f.vel.y * dt);
    float floor_y = 0.0f;
    if (f.vel.y <= 0.0f &&
        terrain_floor_below(terrain, TerrainUser::Foe, f.pos.x, f.pos.y + bottom, contact_tol, drop + contact_tol, floor_y)) {
        f.pos.y = floor_y - bottom;
        f.grounded = true;
        f.vel = Vec2{};
        return;
    }
    f.pos.y += f.vel.y * dt;
}

// The beetle walks dx along its floor: walls stop it, it follows steps of step_up, off an edge it falls.
void walk(Foe& f, const FoeTunings& t, const TerrainView& terrain, float dx) {
    const FacingBox& h = t.beetle.hurt;
    const float hw = 0.5f * (h.x1 - h.x0);
    if (dx != 0.0f) {
        bool hit = false;
        f.pos.x += terrain_sweep_x(terrain, TerrainUser::Foe, f.pos, hw, h.y1, t.common.step_up, dx, hit);
    }
    if (terrain.collision == nullptr) {
        f.grounded = true;
        return;
    }
    if (f.grounded) {
        float floor_y = 0.0f;
        if (terrain_floor_below(terrain, TerrainUser::Foe, f.pos.x, f.pos.y, t.common.step_up, t.common.step_up, floor_y)) {
            f.pos.y = floor_y;
            return;
        }
        f.grounded = false;
        f.vel.y = 0.0f;
    }
    fall(f, t, terrain);
}

// Knocked back: thrown along knock_vel for knock_left steps (a walker along its floor only).
void knock_step(Foe& f, const FoeTunings& t, const TerrainView& terrain) {
    if (f.knock_left <= 0) return;
    --f.knock_left;
    if (f.kind == FoeKind::Beetle) {
        walk(f, t, terrain, f.knock_vel.x * dt);
        return;
    }
    if (f.grounded) return;   // a fallen flyer lies where it lies
    f.pos = f.pos + f.knock_vel * dt;
    keep_above_floor(f, t, terrain);
}

void set_mode(Foe& f, FoeMode m) {
    f.mode = m;
    f.mode_steps = 0;
}

void end_attack(Foe& f) {
    f.attack = FoeAttackId::None;
    f.attack_steps = 0;
}

FoeMode aware_mode(const Foe& f) {
    if (!f.aware) return f.kind == FoeKind::Beetle ? FoeMode::Patrol : FoeMode::Idle;
    return FoeMode::Approach;
}

void begin_tell(Foe& f, FoeAttackId a, Vec2 aim, const FoeStepIn& in, CombatEvents& events) {
    set_mode(f, FoeMode::Tell);
    f.attack = a;
    f.attack_steps = 0;
    f.aim = aim;
    push_event(events, CombatEventKind::FoeTell, in.step, f.pos, f.layout_index, static_cast<std::int32_t>(a));
}

void begin_active(Foe& f, const FoeStepIn& in, CombatEvents& events) {
    set_mode(f, FoeMode::Attack);
    f.attack_steps = 0;
    push_event(events, CombatEventKind::FoeAttack, in.step, f.pos, f.layout_index, static_cast<std::int32_t>(f.attack));
}

void notice(Foe& f, const FoeStepIn& in, CombatEvents& events) {
    f.aware = true;
    push_event(events, CombatEventKind::FoeNoticed, in.step, f.pos, f.layout_index, 0);
}

// ---- the moth (5.6) ----

// The lit lamp this moth may hunt now (-1 none): within lamp_hunt_range of its home, her more than lamp_her_clear from
// it, and REWORK 15.14's guards (moth_may_put_out); the nearest to the moth.
std::int32_t huntable_lamp(const Foe& f, const MothTuning& m, const FoeStepIn& in) {
    if (in.lamps == nullptr || in.pole == nullptr) return -1;
    std::int32_t best = -1;
    float best_d = 0.0f;
    for (std::size_t i = 0; i < in.lamps->lamps.size(); ++i) {
        const StrikeLamp& l = in.lamps->lamps[i];
        if (!l.lit || l.fixed || l.lokum) continue;
        if (length(l.flame - f.home) > m.lamp_hunt_range) continue;
        if (length(l.flame - in.her_centre) <= m.lamp_her_clear) continue;
        const std::int32_t li = static_cast<std::int32_t>(i);
        if (!moth_may_put_out(*in.lamps, *in.pole, li, in.checkpoint_lamp)) continue;
        const float d = length(l.flame - f.pos);
        if (best < 0 || d < best_d) {
            best = li;
            best_d = d;
        }
    }
    return best;
}

bool lamp_still_lit(const FoeStepIn& in, std::int32_t lamp) {
    return in.lamps != nullptr && lamp >= 0 && idx(lamp) < in.lamps->lamps.size() && in.lamps->lamps[idx(lamp)].lit;
}

void step_moth(Foe& f, const FoeTunings& t, const FoeStepIn& in, FoeStepOut& out, CombatEvents& events) {
    const MothTuning& m = t.moth;
    const Vec2 her = in.her_centre;
    const float dist = length(her - f.pos);
    const Foe* partner = in.partner != nullptr && foe_alive(*in.partner) && in.partner->aware ? in.partner : nullptr;
    const float hover = wave_of(f.anim, m.hover_hz, m.hover_amplitude);
    switch (f.mode) {
        case FoeMode::Stunned:
            fall(f, t, in.terrain);
            if (--f.stun_left <= 0) {
                f.stun_left = 0;
                f.grounded = false;
                set_mode(f, aware_mode(f));
            }
            return;
        case FoeMode::HitReact:
            if (--f.react_left <= 0) {
                f.react_left = 0;
                set_mode(f, aware_mode(f));
            }
            return;
        case FoeMode::Idle: {
            f.pos = steer(f.pos, Vec2{f.home.x, f.home.y + hover}, m.fly_speed);
            if (!in.her_light_out && dist <= m.notice_range) {
                notice(f, in, events);
                set_mode(f, FoeMode::Approach);
                f.attack_timer = m.dive_every_steps + (f.pair_role == 1 ? m.pair_delay_steps : 0);
                f.ember_timer = m.ember_every_steps;
                return;
            }
            const std::int32_t lamp = huntable_lamp(f, m, in);
            if (lamp >= 0) {
                f.lamp = lamp;
                set_mode(f, FoeMode::SeekLamp);
            }
            return;
        }
        case FoeMode::Approach:
        case FoeMode::BackOff: {
            if (dist > t.common.notice_forget) {
                f.aware = false;
                set_mode(f, FoeMode::Idle);
                return;
            }
            if (!in.her_light_out) {
                const std::int32_t lamp = huntable_lamp(f, m, in);
                if (lamp >= 0) {
                    f.lamp = lamp;
                    set_mode(f, FoeMode::SeekLamp);
                    return;
                }
            }
            // in pairs the second keeps the other side of her (5.6)
            std::int32_t side = sign_i(f.pos.x - her.x);
            if (partner != nullptr && f.pair_role == 1) side = -sign_i(partner->pos.x - her.x);
            const Vec2 anchor{her.x + static_cast<float>(side) * m.keep_distance, f.home.y + hover};
            if (dist < m.back_off_range) {
                if (f.mode != FoeMode::BackOff) set_mode(f, FoeMode::BackOff);
                const Vec2 away = dist > 0.0f ? (f.pos - her) * (1.0f / dist) : Vec2{static_cast<float>(side), 0.0f};
                f.pos = f.pos + away * (m.back_off_speed * dt);
                keep_above_floor(f, t, in.terrain);
            } else {
                if (f.mode != FoeMode::Approach) set_mode(f, FoeMode::Approach);
                f.pos = steer(f.pos, anchor, m.fly_speed);
            }
            f.facing = sign_i(her.x - f.pos.x);
            // the second of a pair dives pair_delay after the first began its tell
            if (partner != nullptr && f.pair_role == 1 && partner->mode == FoeMode::Tell && partner->attack == FoeAttackId::Dive &&
                partner->attack_steps == 1) {
                f.attack_timer = m.pair_delay_steps;
            }
            if (f.attack_timer > 0) --f.attack_timer;
            if (f.ember_timer > 0) --f.ember_timer;
            if (in.her_light_out) return;
            if (f.attack_timer <= 0) {
                f.dives_left = f.elder ? 2 : 1;
                begin_tell(f, FoeAttackId::Dive, her, in, events);
            } else if (f.ember_timer <= 0 && dist >= m.ember_range_lo && dist <= m.ember_range_hi) {
                begin_tell(f, FoeAttackId::Ember, her, in, events);
            }
            return;
        }
        case FoeMode::Tell:
            ++f.attack_steps;   // it hangs where it is: the wings fold, its glow brightens
            if (f.attack == FoeAttackId::Dive && f.attack_steps >= tell_of(f, t, m.dive_tell_steps)) {
                const Vec2 d = f.aim - f.pos;
                f.dive_dir = length(d) > 0.0f ? normalized(d) : Vec2{0.0f, -1.0f};
                f.dive_travel = 0.0f;
                begin_active(f, in, events);
            } else if (f.attack == FoeAttackId::Ember && f.attack_steps >= tell_of(f, t, m.ember_tell_steps)) {
                spawn_at_her(out, ProjectileKind::Ember, f, f.pos, her);
                f.ember_timer = m.ember_every_steps;
                end_attack(f);
                set_mode(f, FoeMode::Approach);
            }
            return;
        case FoeMode::Attack: {
            ++f.attack_steps;
            const Vec2 move = f.dive_dir * (m.dive_speed * dt);
            const Vec2 bottom{0.0f, bottom_of(f, t)};
            float frac = 1.0f;
            std::int32_t seg = -1;
            bool ended = false;
            if (terrain_ray(in.terrain, TerrainUser::Foe, f.pos + bottom, f.pos + bottom + move, true, frac, seg)) {
                f.pos = f.pos + move * frac;
                ended = true;
            } else {
                f.pos = f.pos + move;
            }
            f.dive_travel += length(move) * (ended ? frac : 1.0f);
            if (dot(f.aim - f.pos, f.dive_dir) <= 0.0f || f.attack_steps >= m.dive_max_steps) ended = true;
            if (ended) {
                if (f.dives_left > 1) {
                    --f.dives_left;
                    begin_tell(f, FoeAttackId::Dive, her, in, events);   // an elder's second dive (5.6)
                } else {
                    f.dives_left = 0;
                    set_mode(f, FoeMode::Recover);
                    f.attack_steps = 0;
                }
            }
            return;
        }
        case FoeMode::Recover: {
            ++f.attack_steps;
            std::int32_t side = sign_i(f.pos.x - her.x);
            if (partner != nullptr && f.pair_role == 1) side = -sign_i(partner->pos.x - her.x);
            f.pos = steer(f.pos, Vec2{her.x + static_cast<float>(side) * m.keep_distance, f.home.y}, m.recovery_speed);
            if (f.attack_steps >= m.dive_recovery_steps) {
                end_attack(f);
                f.attack_timer = m.dive_every_steps;
                set_mode(f, FoeMode::Approach);
            }
            return;
        }
        case FoeMode::SeekLamp: {
            if (!lamp_still_lit(in, f.lamp) || in.pole == nullptr ||
                !moth_may_put_out(*in.lamps, *in.pole, f.lamp, in.checkpoint_lamp)) {
                f.lamp = -1;
                set_mode(f, aware_mode(f));
                return;
            }
            const Vec2 perch = in.lamps->lamps[idx(f.lamp)].flame + m.lamp_perch;
            f.pos = steer(f.pos, perch, m.fly_speed);
            f.facing = sign_i(perch.x - f.pos.x);
            if (f.pos.x == perch.x && f.pos.y == perch.y) {
                set_mode(f, FoeMode::Settled);
                f.settle_left = m.lamp_settle_steps;
                push_event(events, CombatEventKind::FoeSettled, in.step, f.pos, f.layout_index, f.lamp);
            }
            return;
        }
        case FoeMode::Settled:
            if (!lamp_still_lit(in, f.lamp)) {
                f.lamp = -1;
                set_mode(f, aware_mode(f));
                return;
            }
            if (--f.settle_left <= 0) {
                f.settle_left = 0;
                if (in.pole != nullptr && moth_may_put_out(*in.lamps, *in.pole, f.lamp, in.checkpoint_lamp)) {
                    out.lamp_out = f.lamp;
                    push_event(events, CombatEventKind::FoeLampOut, in.step, f.pos, f.layout_index, f.lamp);
                }
                f.lamp = -1;
                set_mode(f, aware_mode(f));
            }
            return;
        case FoeMode::Patrol:
        case FoeMode::Turn:
        case FoeMode::Flipped:
        case FoeMode::Climb:
            set_mode(f, aware_mode(f));
            return;
        case FoeMode::Dying:
        case FoeMode::Dead:
            return;
    }
}

// ---- the beetle (5.6) ----

void beetle_turn(Foe& f, const BeetleTuning& b) {
    set_mode(f, FoeMode::Turn);
    f.turn_left = b.turn_steps;
}

void step_beetle(Foe& f, const FoeTunings& t, const FoeStepIn& in, FoeStepOut& out, CombatEvents& events) {
    (void)out;
    const BeetleTuning& b = t.beetle;
    const Vec2 centre = foe_centre(f, t);
    const float dist = length(in.her_centre - centre);
    const float dx = in.her_feet.x - f.pos.x;
    f.hop_phase = b.hop_every_steps > 0 ? f.anim % b.hop_every_steps : 0;
    if (f.block_window_left > 0 && --f.block_window_left == 0) f.blocks = 0;
    switch (f.mode) {
        case FoeMode::Flipped:
        case FoeMode::Stunned:
            walk(f, t, in.terrain, 0.0f);
            if (--f.stun_left <= 0) {
                f.stun_left = 0;
                end_attack(f);
                set_mode(f, aware_mode(f));
            }
            return;
        case FoeMode::HitReact:
            walk(f, t, in.terrain, 0.0f);
            if (--f.react_left <= 0) {
                f.react_left = 0;
                set_mode(f, aware_mode(f));
            }
            return;
        case FoeMode::Idle:
        case FoeMode::Patrol: {
            if (!in.her_light_out && dist <= b.notice_range) {
                notice(f, in, events);
                f.attack_timer = 0;
                if (dx * static_cast<float>(f.facing) < 0.0f) {
                    beetle_turn(f, b);
                } else {
                    set_mode(f, FoeMode::Approach);
                }
                return;
            }
            if (f.mode == FoeMode::Idle) set_mode(f, FoeMode::Patrol);
            float lo = f.patrol_lo;
            float hi = f.patrol_hi;
            if (!(lo < hi)) {
                lo = f.home.x - b.patrol_range;
                hi = f.home.x + b.patrol_range;
            }
            const bool at_end = (f.facing > 0 && f.pos.x >= hi) || (f.facing < 0 && f.pos.x <= lo);
            if (at_end) {
                beetle_turn(f, b);
                return;
            }
            const float before = f.pos.x;
            walk(f, t, in.terrain, static_cast<float>(f.facing) * b.patrol_speed * dt);
            if (f.pos.x == before && f.mode == FoeMode::Patrol) beetle_turn(f, b);   // a wall
            return;
        }
        case FoeMode::Turn:
            walk(f, t, in.terrain, 0.0f);
            if (--f.turn_left <= 0) {
                f.turn_left = 0;
                f.facing = -f.facing;
                set_mode(f, aware_mode(f));
            }
            return;
        case FoeMode::Approach: {
            if (dist > t.common.notice_forget) {
                f.aware = false;
                set_mode(f, FoeMode::Patrol);
                return;
            }
            if (in.her_light_out) {
                walk(f, t, in.terrain, 0.0f);
                return;
            }
            if (dx * static_cast<float>(f.facing) < 0.0f && std::fabs(dx) > contact_tol) {
                beetle_turn(f, b);   // she is behind it: it turns slowly (0.5 s)
                return;
            }
            walk(f, t, in.terrain, std::fabs(dx) > b.stop_range ? static_cast<float>(f.facing) * b.advance_speed * dt : 0.0f);
            if (f.attack_timer > 0) --f.attack_timer;
            // within claw range, her feet not over its claw box's top, her centre not under its bottom
            const bool in_reach = std::fabs(dx) <= b.claw_range && in.her_feet.y <= f.pos.y + b.claw_box.y1 &&
                                  in.her_centre.y >= f.pos.y + b.claw_box.y0;
            if (f.attack_timer <= 0 && in_reach) begin_tell(f, FoeAttackId::ClawSnap, in.her_centre, in, events);
            return;
        }
        case FoeMode::Tell: {
            walk(f, t, in.terrain, 0.0f);
            ++f.attack_steps;
            const std::int32_t tell =
                f.attack == FoeAttackId::CounterSlam ? tell_of(f, t, b.counter_tell_steps) : tell_of(f, t, b.claw_tell_steps);
            if (f.attack_steps >= tell) begin_active(f, in, events);
            return;
        }
        case FoeMode::Attack: {
            walk(f, t, in.terrain, 0.0f);
            ++f.attack_steps;
            const std::int32_t active = f.attack == FoeAttackId::CounterSlam ? b.counter_active_steps : b.claw_active_steps;
            if (f.attack_steps >= active) {
                if (f.elder && f.attack == FoeAttackId::ClawSnap) {
                    begin_tell(f, FoeAttackId::CounterSlam, in.her_centre, in, events);   // an elder: straight into the counter
                } else {
                    set_mode(f, FoeMode::Recover);
                    f.attack_steps = 0;
                }
            }
            return;
        }
        case FoeMode::Recover: {
            walk(f, t, in.terrain, 0.0f);
            ++f.attack_steps;
            const std::int32_t rec = f.attack == FoeAttackId::CounterSlam ? b.counter_recovery_steps : b.claw_recovery_steps;
            if (f.attack_steps >= rec) {
                end_attack(f);
                f.attack_timer = 0;
                set_mode(f, aware_mode(f));
            }
            return;
        }
        case FoeMode::BackOff:
        case FoeMode::SeekLamp:
        case FoeMode::Settled:
        case FoeMode::Climb:
            set_mode(f, aware_mode(f));
            return;
        case FoeMode::Dying:
        case FoeMode::Dead:
            return;
    }
}

// ---- the crow (5.6) ----

// The middle of the glide band over the floor under x (her floor while it circles over her).
float glide_mid(const CrowTuning& c, const TerrainView& terrain, float x, float from_y) {
    float floor_y = from_y;
    float found = 0.0f;
    if (terrain_floor_below(terrain, TerrainUser::Foe, x, from_y + 0.1f, 0.0f, 50.0f, found)) floor_y = found;
    return floor_y + 0.5f * (c.glide_lo + c.glide_hi);
}

Vec2 circle_point(const Foe& f, const CrowTuning& c, float x, float mid) {
    const float r = max_of(0.1f, c.circle_radius);
    const float hz = c.circle_speed / (two_pi * r);
    const float cycles = static_cast<float>(f.anim) * hz / steps_per_s;
    const Vec2 d = det_dir_from_deg(360.0f * (cycles - std::floor(cycles)));
    return Vec2{x + r * d.x, mid + 0.5f * (c.glide_hi - c.glide_lo) * d.y};
}

void step_crow(Foe& f, const FoeTunings& t, const FoeStepIn& in, FoeStepOut& out, CombatEvents& events) {
    const CrowTuning& c = t.crow;
    const Vec2 her = in.her_centre;
    const float dist = length(her - f.pos);
    switch (f.mode) {
        case FoeMode::Stunned:
            fall(f, t, in.terrain);
            if (--f.stun_left <= 0) {
                f.stun_left = 0;
                f.grounded = false;
                end_attack(f);
                set_mode(f, FoeMode::Climb);
            }
            return;
        case FoeMode::HitReact:
            if (--f.react_left <= 0) {
                f.react_left = 0;
                set_mode(f, f.aware ? FoeMode::Climb : FoeMode::Idle);
            }
            return;
        case FoeMode::Idle: {
            const Vec2 target = circle_point(f, c, f.home.x, f.home.y);
            f.pos = steer(f.pos, target, c.glide_speed);
            if (!in.her_light_out && dist <= c.notice_range) {
                notice(f, in, events);
                f.attack_timer = c.cycle_rest_steps;
                f.dives_left = 0;
                set_mode(f, FoeMode::Approach);
            }
            return;
        }
        case FoeMode::Approach: {
            if (dist > t.common.notice_forget) {
                f.aware = false;
                set_mode(f, FoeMode::Idle);
                return;
            }
            const float mid = glide_mid(c, in.terrain, her.x, in.her_feet.y);
            f.pos = steer(f.pos, circle_point(f, c, her.x, mid), c.glide_speed);
            f.facing = sign_i(her.x - f.pos.x);
            if (f.attack_timer > 0) --f.attack_timer;
            if (f.attack_timer > 0 || in.her_light_out) return;
            if (f.dives_left > 0) {
                begin_tell(f, FoeAttackId::CrowDive, her, in, events);
            } else {
                begin_tell(f, FoeAttackId::Feathers, her, in, events);
            }
            return;
        }
        case FoeMode::Tell:
            ++f.attack_steps;
            f.facing = sign_i(her.x - f.pos.x);
            if (f.attack == FoeAttackId::Feathers && f.attack_steps >= tell_of(f, t, c.feather_tell_steps)) {
                begin_active(f, in, events);
                f.volley_left = f.elder ? c.elder_feathers : c.feathers;
                if (f.volley_left > 0) {
                    spawn_at_her(out, ProjectileKind::Feather, f, f.pos, her);
                    --f.volley_left;
                }
            } else if (f.attack == FoeAttackId::CrowDive && f.attack_steps >= tell_of(f, t, c.dive_tell_steps)) {
                const Vec2 d = f.aim - f.pos;
                f.dive_dir = length(d) > 0.0f ? normalized(d) : Vec2{0.0f, -1.0f};
                f.dive_travel = 0.0f;
                begin_active(f, in, events);
            }
            if (f.mode == FoeMode::Attack && f.attack == FoeAttackId::Feathers && f.volley_left <= 0) {
                end_attack(f);   // a volley of one
                f.attack_timer = c.dive_after_steps;
                f.dives_left = f.elder ? c.elder_dives : 1;
                set_mode(f, FoeMode::Approach);
            }
            return;
        case FoeMode::Attack:
            ++f.attack_steps;
            if (f.attack == FoeAttackId::Feathers) {
                if (c.feather_gap_steps > 0 && f.attack_steps % c.feather_gap_steps == 0 && f.volley_left > 0) {
                    spawn_at_her(out, ProjectileKind::Feather, f, f.pos, her);
                    --f.volley_left;
                }
                if (f.volley_left <= 0) {
                    end_attack(f);
                    f.attack_timer = c.dive_after_steps;   // 0.8 s later the dive
                    f.dives_left = f.elder ? c.elder_dives : 1;
                    set_mode(f, FoeMode::Approach);
                }
                return;
            }
            {
                // the dive: diagonal at where she was, until the ground or dive_max_distance
                const Vec2 move = f.dive_dir * (c.dive_speed * dt);
                const Vec2 bottom{0.0f, bottom_of(f, t)};
                float frac = 1.0f;
                std::int32_t seg = -1;
                bool ended = false;
                if (terrain_ray(in.terrain, TerrainUser::Foe, f.pos + bottom, f.pos + bottom + move, true, frac, seg)) {
                    f.pos = f.pos + move * frac;
                    f.grounded = true;
                    ended = true;
                } else {
                    f.pos = f.pos + move;
                }
                f.dive_travel += length(move) * (ended ? frac : 1.0f);
                if (f.dive_travel >= c.dive_max_distance) ended = true;
                if (ended) {
                    --f.dives_left;
                    if (f.dives_left > 0) {
                        f.grounded = false;
                        begin_tell(f, FoeAttackId::CrowDive, her, in, events);   // an elder's second dive
                    } else {
                        f.dives_left = 0;
                        set_mode(f, FoeMode::Recover);
                        f.attack_steps = 0;
                    }
                }
            }
            return;
        case FoeMode::Recover:
            ++f.attack_steps;
            if (!f.grounded) fall(f, t, in.terrain);
            if (f.attack_steps >= c.dive_recovery_steps) {
                end_attack(f);
                f.grounded = false;
                set_mode(f, FoeMode::Climb);
            }
            return;
        case FoeMode::Climb: {
            // straight up at climb_speed to the middle of its glide band (over her floor; home when it forgot her)
            const float target_y = f.aware ? glide_mid(c, in.terrain, her.x, in.her_feet.y) : f.home.y;
            f.pos = steer(f.pos, Vec2{f.pos.x, target_y}, c.climb_speed);
            if (f.pos.y == target_y) {
                end_attack(f);
                f.attack_timer = c.cycle_rest_steps;   // the cycle again after 1.2 s
                set_mode(f, f.aware ? FoeMode::Approach : FoeMode::Idle);
            }
            return;
        }
        case FoeMode::Patrol:
        case FoeMode::Turn:
        case FoeMode::BackOff:
        case FoeMode::Flipped:
        case FoeMode::SeekLamp:
        case FoeMode::Settled:
            set_mode(f, aware_mode(f));
            return;
        case FoeMode::Dying:
        case FoeMode::Dead:
            return;
    }
}

// ---- sparks ----

// The value of spark i of n when `value` is split (the first value % n get one more).
std::int32_t spark_share(std::int32_t value, std::int32_t n, std::int32_t i) {
    const std::int32_t base = value / n;
    return base + (i < value % n ? 1 : 0);
}

}  // namespace foes_detail

// =============================================================================================
// The terrain (implemented in the architecture pass)
// =============================================================================================

TerrainView terrain_of(const Collision& c, const BodyTuning& bt) {
    TerrainView v;
    v.collision = &c;
    v.floor_slope_tan = bt.floor_slope_tan;
    return v;
}

bool terrain_floor_below(const TerrainView& t, TerrainUser who, float x, float from_y, float step_up, float max_drop,
                         float& floor_y) {
    if (t.collision == nullptr) return false;
    bool found = false;
    float best = 0.0f;
    for (const CollisionSegment& s : t.collision->segments) {
        if (!collision_segment_usable(s) || !foes_detail::solid_for(s, who)) continue;
        if (!foes_detail::is_floor(s, t.floor_slope_tan)) continue;
        if (x < min_of(s.a.x, s.b.x) || x > max_of(s.a.x, s.b.x)) continue;
        const float y = foes_detail::floor_y_at(s, x);
        if (y > from_y + step_up || y < from_y - max_drop) continue;
        if (!found || y > best) {
            found = true;
            best = y;
        }
    }
    if (found) floor_y = best;
    return found;
}

float terrain_sweep_x(const TerrainView& t, TerrainUser who, Vec2 feet, float hw, float h, float step_up, float dx,
                      bool& hit) {
    hit = false;
    if (dx == 0.0f || t.collision == nullptr) return dx;
    const float lo = feet.y + step_up;
    const float hi = feet.y + h - 1.0e-3f;
    float best = std::fabs(dx);
    for (const CollisionSegment& s : t.collision->segments) {
        if (s.kind == SegmentKind::OneWay || !collision_segment_usable(s) || !foes_detail::solid_for(s, who)) continue;
        float x0 = 0.0f;
        float x1 = 0.0f;
        if (!foes_detail::clip_band(s, lo, hi, x0, x1)) continue;
        float d = -1.0f;
        if (dx > 0.0f) {
            const float lead = feet.x + hw;
            if (x0 >= lead - foes_detail::contact_tol) d = max_of(0.0f, x0 - lead);
        } else {
            const float lead = feet.x - hw;
            if (x1 <= lead + foes_detail::contact_tol) d = max_of(0.0f, lead - x1);
        }
        if (d >= 0.0f && d < best) {
            best = d;
            hit = true;
        }
    }
    return dx > 0.0f ? best : -best;
}

bool terrain_box_blocked(const TerrainView& t, TerrainUser who, const Box2& b) {
    if (t.collision == nullptr || !box_valid(b)) return false;
    for (const CollisionSegment& s : t.collision->segments) {
        if (s.kind == SegmentKind::OneWay || !collision_segment_usable(s) || !foes_detail::solid_for(s, who)) continue;
        if (foes_detail::segment_hits_box(s, b.lo.x, b.lo.y, b.hi.x, b.hi.y)) return true;
    }
    return false;
}

bool terrain_ray(const TerrainView& t, TerrainUser who, Vec2 a, Vec2 b, bool floors_from_above, float& frac,
                 std::int32_t& segment) {
    if (t.collision == nullptr) return false;
    const Vec2 r = b - a;
    bool found = false;
    float best = 2.0f;
    std::int32_t best_seg = -1;
    const std::size_t n = t.collision->segments.size();
    for (std::size_t i = 0; i < n; ++i) {
        const CollisionSegment& s = t.collision->segments[i];
        if (!collision_segment_usable(s) || !foes_detail::solid_for(s, who)) continue;
        const bool one_way = s.kind == SegmentKind::OneWay;
        if (one_way && (!floors_from_above || r.y >= 0.0f)) continue;
        const Vec2 sv = s.b - s.a;
        const float denom = cross(r, sv);
        if (std::fabs(denom) < 1.0e-12f) continue;   // parallel: a graze never stops anything
        const Vec2 qp = s.a - a;
        const float tt = cross(qp, sv) / denom;
        const float uu = cross(qp, r) / denom;
        if (tt < 0.0f || tt > 1.0f || uu < 0.0f || uu > 1.0f) continue;
        if (one_way) {
            // a ledge stops a falling point only when the point starts on or above it
            const float y_at = foes_detail::floor_y_at(s, a.x + r.x * tt);
            if (a.y < y_at - foes_detail::contact_tol) continue;
        }
        if (!found || tt < best) {
            found = true;
            best = tt;
            best_seg = static_cast<std::int32_t>(i);
        }
    }
    if (found) {
        frac = best;
        segment = best_seg;
    }
    return found;
}

// =============================================================================================
// Defaults (the design's numbers)
// =============================================================================================

FoeTunings foe_defaults() { return FoeTunings{}; }

ProjectileTunings projectile_defaults() {
    using foes_detail::projectile;
    ProjectileTunings p;
    auto at = [&p](ProjectileKind k) -> ProjectileTuning& { return p.kinds[static_cast<std::size_t>(k)]; };
    // 5.6 the moth's ember: 5 m/s, 2 s, 1 damage, reflectable
    at(ProjectileKind::Ember) = projectile(5.0f, 240, Vec2{0.15f, 0.15f}, 1.0f);
    at(ProjectileKind::Ember).reflectable = true;
    at(ProjectileKind::Ember).reflected_damage = 1.0f;          // [arch]
    // 5.6 the crow's feather: 7 m/s, 2.5 s, 1 damage, reflectable; sent back it hits the crow for 2
    at(ProjectileKind::Feather) = projectile(7.0f, 300, Vec2{0.25f, 0.08f}, 1.0f);
    at(ProjectileKind::Feather).reflectable = true;
    at(ProjectileKind::Feather).reflected_damage = 2.0f;
    // 5.7 the shadow orb: 5 m/s, turning toward her 40 deg/s for 1.5 s, 4 s life, 1 damage; struck back 3 and 2 poise
    at(ProjectileKind::Orb) = projectile(5.0f, 480, Vec2{0.3f, 0.3f}, 1.0f);
    at(ProjectileKind::Orb).reflectable = true;
    at(ProjectileKind::Orb).turn_deg_s = 40.0f;
    at(ProjectileKind::Orb).turn_steps = 180;
    at(ProjectileKind::Orb).reflected_damage = 3.0f;
    at(ProjectileKind::Orb).reflected_poise = 2.0f;
    // 5.7 the shock wave: along the floor 7 m/s for 1.6 s, 0.7 m high, 1 damage, not parryable
    at(ProjectileKind::ShockWave) = projectile(7.0f, 192, Vec2{0.35f, 0.35f}, 1.0f);
    at(ProjectileKind::ShockWave).floor_bound = true;
    // 5.7 IV the spanner to send back [arch numbers]; sent back 3 damage and 2 poise (the orb's; 3 before the second
    // balance iteration: reflected spanners knelt Cark Ustasi, 41 % of the damage in kneels)
    at(ProjectileKind::Spanner) = projectile(8.0f, 240, Vec2{0.25f, 0.25f}, 1.0f);
    at(ProjectileKind::Spanner).reflectable = true;
    at(ProjectileKind::Spanner).reflected_damage = 3.0f;
    at(ProjectileKind::Spanner).reflected_poise = 2.0f;
    // 5.7 IV the brass saw wheel rolled along the floor: pogo it [arch numbers]
    at(ProjectileKind::Saw) = projectile(6.0f, 600, Vec2{0.45f, 0.45f}, 1.0f);
    at(ProjectileKind::Saw).floor_bound = true;
    at(ProjectileKind::Saw).pogoable = true;
    // 5.7 II the column of fire from the ground: a glow, then the column [arch numbers]
    at(ProjectileKind::FireColumn) = projectile(0.0f, 36, Vec2{0.45f, 2.5f}, 1.0f);
    at(ProjectileKind::FireColumn).tell_steps = 48;
    at(ProjectileKind::FireColumn).walls_stop = false;
    // 5.7 II its embers: pogo them [arch numbers]
    at(ProjectileKind::KeeperEmber) = projectile(4.0f, 300, Vec2{0.2f, 0.2f}, 1.0f);
    at(ProjectileKind::KeeperEmber).pogoable = true;
    // 5.1 her sun-crescent wave: 16 m/s for 0.9 s, 1.2 m tall, 2.5 x the staff (set at its spawn), pierces foes and armour
    at(ProjectileKind::SunWave) = projectile(16.0f, 108, Vec2{0.25f, 0.6f}, 2.5f);
    at(ProjectileKind::SunWave).pierces = true;
    at(ProjectileKind::SunWave).pierces_armour = true;
    // 10 III the echo: 1.5 damage, 8 m at 14 m/s
    at(ProjectileKind::Echo) = projectile(14.0f, 69, Vec2{0.2f, 0.6f}, 1.5f);
    at(ProjectileKind::Echo).pierces = true;
    return p;
}

LootTuning loot_defaults() { return LootTuning{}; }
SparkTuning spark_defaults() { return SparkTuning{}; }

BreakableTunings breakable_defaults() {
    BreakableTunings b;
    BreakableTuning& crate = b.kinds[static_cast<std::size_t>(BreakableKind::Crate)];
    crate.health = 2.0f;                       // [arch]
    crate.size = Vec2{0.8f, 0.8f};
    crate.pogoable = true;
    BreakableTuning& niche = b.kinds[static_cast<std::size_t>(BreakableKind::Niche)];
    niche.health = 3.0f;                       // [arch]
    niche.size = Vec2{1.0f, 1.2f};
    niche.pogoable = false;
    BreakableTuning& floor = b.kinds[static_cast<std::size_t>(BreakableKind::CrackedFloor)];
    floor.health = 1.0f;
    floor.size = Vec2{2.0f, 0.3f};             // [arch]
    floor.pogoable = false;
    floor.slam_only = true;                    // 10 II: Gunes Cakilmasi breaks cracked floors
    return b;
}

// =============================================================================================
// Parsers (combat.json "foes", "projectiles", "loot", "sparks", "breakables")
// =============================================================================================

namespace foes_detail {

constexpr float box_lim = 20.0f;   // sanity bound of a box edge (m)

// One list of fields per tuning: R is TuningReader (the loader) or TuningFields (the diff).
template <typename R>
void fields_common(R& r, FoeCommonTuning& o) {
    r.num("scale", o.scale, 0.05f, 10.0f);
    r.steps("hurt_react_steps", o.hurt_react_steps, 0, 600);
    r.num("knockback_speed", o.knockback_speed, 0.0f, 50.0f);
    r.steps("knockback_steps", o.knockback_steps, 0, 600);
    r.steps("death_steps", o.death_steps, 1, 600);
    r.steps("flash_steps", o.flash_steps, 0, 120);
    r.num("elder_tell_mult", o.elder_tell_mult, 0.1f, 2.0f);
    r.num("notice_forget", o.notice_forget, 0.0f, 500.0f);
    r.num("gravity", o.gravity, 0.0f, 200.0f);
    r.num("step_up", o.step_up, 0.0f, 2.0f);
}

template <typename R>
void fields_moth(R& r, MothTuning& o) {
    r.num("health", o.health, 0.01f, 1000.0f);
    r.num("elder_health", o.elder_health, 0.01f, 1000.0f);
    r.box("hurt", o.hurt, -box_lim, box_lim);
    r.num("wing_hz", o.wing_hz, 0.0f, 60.0f);
    r.num("hover_amplitude", o.hover_amplitude, 0.0f, 5.0f);
    r.num("hover_hz", o.hover_hz, 0.0f, 20.0f);
    r.num("fly_speed", o.fly_speed, 0.0f, 50.0f);
    r.num("notice_range", o.notice_range, 0.0f, 200.0f);
    r.num("keep_distance", o.keep_distance, 0.0f, 50.0f);
    r.num("back_off_range", o.back_off_range, 0.0f, 50.0f);
    r.num("back_off_speed", o.back_off_speed, 0.0f, 50.0f);
    r.steps("dive_every_steps", o.dive_every_steps, 1, 12000);
    r.steps("dive_tell_steps", o.dive_tell_steps, 1, 600);
    r.num("dive_speed", o.dive_speed, 0.0f, 100.0f);
    r.steps("dive_max_steps", o.dive_max_steps, 1, 600);
    r.box("dive_box", o.dive_box, -box_lim, box_lim);
    r.num("dive_damage", o.dive_damage, 0.0f, 100.0f);
    r.steps("dive_stun_steps", o.dive_stun_steps, 0, 12000);
    r.steps("dive_recovery_steps", o.dive_recovery_steps, 0, 600);
    r.num("recovery_speed", o.recovery_speed, 0.0f, 50.0f);
    r.steps("pair_delay_steps", o.pair_delay_steps, 0, 600);
    r.steps("ember_every_steps", o.ember_every_steps, 1, 12000);
    r.num("ember_range_lo", o.ember_range_lo, 0.0f, 100.0f);
    r.num("ember_range_hi", o.ember_range_hi, 0.0f, 100.0f);
    r.steps("ember_tell_steps", o.ember_tell_steps, 1, 600);
    r.num("lamp_hunt_range", o.lamp_hunt_range, 0.0f, 100.0f);
    r.num("lamp_her_clear", o.lamp_her_clear, 0.0f, 100.0f);
    r.steps("lamp_settle_steps", o.lamp_settle_steps, 1, 12000);
    r.num("settled_damage_mult", o.settled_damage_mult, 0.0f, 10.0f);
    r.steps("settled_fall_stun_steps", o.settled_fall_stun_steps, 0, 12000);
    r.vec2("lamp_perch", o.lamp_perch, -box_lim, box_lim);
}

template <typename R>
void fields_beetle(R& r, BeetleTuning& o) {
    r.num("health", o.health, 0.01f, 1000.0f);
    r.num("elder_health", o.elder_health, 0.01f, 1000.0f);
    r.box("hurt", o.hurt, -box_lim, box_lim);
    r.steps("hop_every_steps", o.hop_every_steps, 1, 600);
    r.num("hop_height", o.hop_height, 0.0f, 2.0f);
    r.num("patrol_speed", o.patrol_speed, 0.0f, 20.0f);
    r.num("patrol_range", o.patrol_range, 0.0f, 200.0f);
    r.num("notice_range", o.notice_range, 0.0f, 200.0f);
    r.steps("turn_steps", o.turn_steps, 0, 600);
    r.num("advance_speed", o.advance_speed, 0.0f, 20.0f);
    r.num("stop_range", o.stop_range, 0.0f, 20.0f);
    r.num("claw_range", o.claw_range, 0.0f, 20.0f);
    r.steps("claw_tell_steps", o.claw_tell_steps, 1, 600);
    r.steps("claw_active_steps", o.claw_active_steps, 1, 600);
    r.box("claw_box", o.claw_box, -box_lim, box_lim);
    r.num("claw_damage", o.claw_damage, 0.0f, 100.0f);
    r.steps("claw_recovery_steps", o.claw_recovery_steps, 0, 600);
    r.steps("armour_break_stun_steps", o.armour_break_stun_steps, 0, 12000);
    r.num("block_push_back", o.block_push_back, 0.0f, 10.0f);
    r.steps("blocks_to_counter", o.blocks_to_counter, 1, 20);
    r.steps("block_window_steps", o.block_window_steps, 1, 12000);
    r.steps("counter_tell_steps", o.counter_tell_steps, 1, 600);
    r.steps("counter_active_steps", o.counter_active_steps, 1, 600);
    r.box("counter_box", o.counter_box, -box_lim, box_lim);
    r.num("counter_damage", o.counter_damage, 0.0f, 100.0f);
    r.steps("counter_recovery_steps", o.counter_recovery_steps, 0, 600);
    r.steps("flip_steps", o.flip_steps, 0, 12000);
    r.num("flipped_damage_mult", o.flipped_damage_mult, 0.0f, 10.0f);
}

template <typename R>
void fields_crow(R& r, CrowTuning& o) {
    r.num("health", o.health, 0.01f, 1000.0f);
    r.num("elder_health", o.elder_health, 0.01f, 1000.0f);
    r.box("hurt", o.hurt, -box_lim, box_lim);
    r.num("glide_lo", o.glide_lo, 0.0f, 50.0f);
    r.num("glide_hi", o.glide_hi, 0.0f, 50.0f);
    r.num("circle_speed", o.circle_speed, 0.0f, 50.0f);
    r.num("circle_radius", o.circle_radius, 0.1f, 50.0f);
    r.num("glide_speed", o.glide_speed, 0.0f, 50.0f);
    r.num("notice_range", o.notice_range, 0.0f, 200.0f);
    r.steps("feather_tell_steps", o.feather_tell_steps, 1, 600);
    r.steps("feathers", o.feathers, 0, combat_max_spawns);
    r.steps("elder_feathers", o.elder_feathers, 0, combat_max_spawns);
    r.steps("feather_gap_steps", o.feather_gap_steps, 1, 600);
    r.steps("dive_after_steps", o.dive_after_steps, 0, 12000);
    r.steps("dive_tell_steps", o.dive_tell_steps, 1, 600);
    r.num("dive_speed", o.dive_speed, 0.0f, 100.0f);
    r.num("dive_max_distance", o.dive_max_distance, 0.0f, 100.0f);
    r.box("dive_box", o.dive_box, -box_lim, box_lim);
    r.num("dive_damage", o.dive_damage, 0.0f, 100.0f);
    r.steps("dive_stun_steps", o.dive_stun_steps, 0, 12000);
    r.num("stunned_damage_mult", o.stunned_damage_mult, 0.0f, 10.0f);
    r.steps("dive_recovery_steps", o.dive_recovery_steps, 0, 600);
    r.num("climb_speed", o.climb_speed, 0.0f, 50.0f);
    r.steps("cycle_rest_steps", o.cycle_rest_steps, 0, 12000);
    r.steps("elder_dives", o.elder_dives, 1, 8);
}

template <typename R>
void fields_projectile(R& r, ProjectileTuning& o) {
    r.num("speed", o.speed, 0.0f, 100.0f);
    r.steps("life_steps", o.life_steps, 1, 12000);
    r.vec2("half", o.half, 0.0f, box_lim);
    r.num("damage", o.damage, 0.0f, 100.0f);
    r.num("poise", o.poise, 0.0f, 100.0f);
    r.flag("reflectable", o.reflectable);
    r.flag("pogoable", o.pogoable);
    r.flag("floor_bound", o.floor_bound);
    r.flag("walls_stop", o.walls_stop);
    r.flag("pierces", o.pierces);
    r.flag("pierces_armour", o.pierces_armour);
    r.num("turn_deg_s", o.turn_deg_s, 0.0f, 3600.0f);
    r.steps("turn_steps", o.turn_steps, 0, 12000);
    r.num("gravity", o.gravity, -200.0f, 200.0f);
    r.steps("tell_steps", o.tell_steps, 0, 12000);
    r.num("reflected_damage", o.reflected_damage, 0.0f, 100.0f);
    r.num("reflected_poise", o.reflected_poise, 0.0f, 100.0f);
}

template <typename R>
void fields_loot(R& r, LootTuning& o) {
    r.steps("moth", o.moth, 0, 10000);
    r.steps("crow", o.crow, 0, 10000);
    r.steps("beetle", o.beetle, 0, 10000);
    r.steps("elder", o.elder, 0, 10000);
    r.steps("guardian", o.guardian, 0, 10000);
    r.steps("keeper", o.keeper, 0, 10000);
    r.steps("crate_lo", o.crate_lo, 0, 10000);
    r.steps("crate_hi", o.crate_hi, 0, 10000);
    r.steps("niche_lo", o.niche_lo, 0, 10000);
    r.steps("niche_hi", o.niche_hi, 0, 10000);
    r.steps("pogo_spring", o.pogo_spring, 0, 10000);
    r.steps("guardian_cores", o.guardian_cores, 0, 100);
    r.steps("keeper_cores", o.keeper_cores, 0, 100);
    r.steps("elder_fragments", o.elder_fragments, 0, 100);
}

template <typename R>
void fields_sparks(R& r, SparkTuning& o) {
    r.steps("life_steps", o.life_steps, 1, 120000);
    r.num("touch_radius", o.touch_radius, 0.0f, 10.0f);
    r.num("draw_radius", o.draw_radius, 0.0f, 100.0f);
    r.num("lokum_radius", o.lokum_radius, 0.0f, 100.0f);
    r.num("draw_speed", o.draw_speed, 0.0f, 100.0f);
    r.num("gravity", o.gravity, 0.0f, 200.0f);
    r.num("launch_lo", o.launch_lo, 0.0f, 50.0f);
    r.num("launch_hi", o.launch_hi, 0.0f, 50.0f);
    r.num("spread_deg", o.spread_deg, 0.0f, 360.0f);
    r.num("restitution", o.restitution, 0.0f, 1.0f);
    r.num("friction", o.friction, 0.0f, 1.0f);
    r.num("settle_speed", o.settle_speed, 0.0f, 20.0f);
    r.steps("max_per_drop", o.max_per_drop, 1, combat_max_sparks);
    r.steps("draw_after_steps", o.draw_after_steps, 0, 12000);
}

template <typename R>
void fields_breakable(R& r, BreakableTuning& o) {
    r.num("health", o.health, 0.01f, 1000.0f);
    r.vec2("size", o.size, 0.01f, 50.0f);
    r.flag("pogoable", o.pogoable);
    r.flag("slam_only", o.slam_only);
}

template <typename T, typename F>
void read_object(const json::Value* v, T& o, json::Diag& diag, std::string_view where, F fields) {
    if (v == nullptr) return;
    TuningReader r(*v, diag, where);
    if (!r.valid()) return;
    fields(r, o);
    r.finish();
}

template <typename T, typename F>
void diff_object(std::string& out, const T& a, const T& b, std::string_view where, F fields) {
    TuningFields fa(where);
    TuningFields fb(where);
    T ca = a;
    T cb = b;
    fields(fa, ca);
    fields(fb, cb);
    out += tuning_fields_diff(fa, fb);
}

}  // namespace foes_detail

bool parse_foe_tunings(const json::Value& v, FoeTunings& out, json::Diag& diag) {
    using namespace foes_detail;
    const std::size_t before = diag.errors().size();
    TuningReader r(v, diag, "foes");
    if (!r.valid()) return false;
    read_object(r.member("common"), out.common, diag, "foes.common", [](auto& x, FoeCommonTuning& o) { fields_common(x, o); });
    read_object(r.member("moth"), out.moth, diag, "foes.moth", [](auto& x, MothTuning& o) { fields_moth(x, o); });
    read_object(r.member("beetle"), out.beetle, diag, "foes.beetle", [](auto& x, BeetleTuning& o) { fields_beetle(x, o); });
    read_object(r.member("crow"), out.crow, diag, "foes.crow", [](auto& x, CrowTuning& o) { fields_crow(x, o); });
    r.finish();
    if (out.moth.ember_range_lo > out.moth.ember_range_hi) diag.error(v, "foes.moth: ember_range_lo must not exceed ember_range_hi");
    if (out.crow.glide_lo > out.crow.glide_hi) diag.error(v, "foes.crow: glide_lo must not exceed glide_hi");
    return diag.errors().size() == before;
}

bool parse_projectile_tunings(const json::Value& v, ProjectileTunings& out, json::Diag& diag) {
    using namespace foes_detail;
    const std::size_t before = diag.errors().size();
    TuningReader r(v, diag, "projectiles");
    if (!r.valid()) return false;
    for (std::size_t k = 0; k < projectile_kind_count; ++k) {
        const std::string_view key = projectile_kind_key(static_cast<ProjectileKind>(k));
        read_object(r.member(key), out.kinds[k], diag, cat({"projectiles.", key}),
                    [](auto& x, ProjectileTuning& o) { fields_projectile(x, o); });
    }
    r.finish();
    return diag.errors().size() == before;
}

bool parse_loot_tuning(const json::Value& v, LootTuning& out, json::Diag& diag) {
    const std::size_t before = diag.errors().size();
    TuningReader r(v, diag, "loot");
    if (!r.valid()) return false;
    foes_detail::fields_loot(r, out);
    r.finish();
    if (out.crate_lo > out.crate_hi) diag.error(v, "loot: crate_lo must not exceed crate_hi");
    if (out.niche_lo > out.niche_hi) diag.error(v, "loot: niche_lo must not exceed niche_hi");
    return diag.errors().size() == before;
}

bool parse_spark_tuning(const json::Value& v, SparkTuning& out, json::Diag& diag) {
    const std::size_t before = diag.errors().size();
    TuningReader r(v, diag, "sparks");
    if (!r.valid()) return false;
    foes_detail::fields_sparks(r, out);
    r.finish();
    if (out.launch_lo > out.launch_hi) diag.error(v, "sparks: launch_lo must not exceed launch_hi");
    return diag.errors().size() == before;
}

bool parse_breakable_tunings(const json::Value& v, BreakableTunings& out, json::Diag& diag) {
    using namespace foes_detail;
    const std::size_t before = diag.errors().size();
    TuningReader r(v, diag, "breakables");
    if (!r.valid()) return false;
    for (std::size_t k = 0; k < breakable_kind_count; ++k) {
        const std::string_view key = breakable_kind_key(static_cast<BreakableKind>(k));
        read_object(r.member(key), out.kinds[k], diag, cat({"breakables.", key}),
                    [](auto& x, BreakableTuning& o) { fields_breakable(x, o); });
    }
    r.steps("bulb_swing_steps", out.bulb_swing_steps, 0, 12000);
    r.finish();
    return diag.errors().size() == before;
}

std::string foe_data_diff(const FoeTunings& fa, const FoeTunings& fb, const ProjectileTunings& pa, const ProjectileTunings& pb,
                          const LootTuning& la, const LootTuning& lb, const SparkTuning& sa, const SparkTuning& sb,
                          const BreakableTunings& ba, const BreakableTunings& bb) {
    using namespace foes_detail;
    std::string out;
    diff_object(out, fa.common, fb.common, "foes.common", [](auto& x, FoeCommonTuning& o) { fields_common(x, o); });
    diff_object(out, fa.moth, fb.moth, "foes.moth", [](auto& x, MothTuning& o) { fields_moth(x, o); });
    diff_object(out, fa.beetle, fb.beetle, "foes.beetle", [](auto& x, BeetleTuning& o) { fields_beetle(x, o); });
    diff_object(out, fa.crow, fb.crow, "foes.crow", [](auto& x, CrowTuning& o) { fields_crow(x, o); });
    for (std::size_t k = 0; k < projectile_kind_count; ++k) {
        diff_object(out, pa.kinds[k], pb.kinds[k], cat({"projectiles.", projectile_kind_key(static_cast<ProjectileKind>(k))}),
                    [](auto& x, ProjectileTuning& o) { fields_projectile(x, o); });
    }
    diff_object(out, la, lb, "loot", [](auto& x, LootTuning& o) { fields_loot(x, o); });
    diff_object(out, sa, sb, "sparks", [](auto& x, SparkTuning& o) { fields_sparks(x, o); });
    for (std::size_t k = 0; k < breakable_kind_count; ++k) {
        diff_object(out, ba.kinds[k], bb.kinds[k], cat({"breakables.", breakable_kind_key(static_cast<BreakableKind>(k))}),
                    [](auto& x, BreakableTuning& o) { fields_breakable(x, o); });
    }
    if (ba.bulb_swing_steps != bb.bulb_swing_steps) out += "breakables.bulb_swing_steps differs; ";
    return out;
}

// =============================================================================================
// Foes
// =============================================================================================

float foe_max_health(FoeKind k, bool elder, const FoeTunings& t) {
    switch (k) {
        case FoeKind::Moth: return elder ? t.moth.elder_health : t.moth.health;
        case FoeKind::Beetle: return elder ? t.beetle.elder_health : t.beetle.health;
        case FoeKind::Crow: return elder ? t.crow.elder_health : t.crow.health;
        case FoeKind::Count: break;
    }
    return 1.0f;
}

void foe_init(Foe& f, const FoeSpawn& s, std::int32_t layout_index, const FoeTunings& t) {
    f = Foe{};
    f.used = true;
    f.layout_index = layout_index;
    f.kind = s.kind;
    f.elder = s.elder;
    f.hour_min = s.hour_min;
    f.fragment = s.fragment;
    f.home = s.home;
    f.patrol_lo = s.patrol_lo;
    f.patrol_hi = s.patrol_hi;
    f.pos = s.home;
    f.max_health = s.health > 0.0f ? s.health : foe_max_health(s.kind, s.elder, t);
    f.health = f.max_health;
    f.armour = s.kind == FoeKind::Beetle;
    f.grounded = s.kind == FoeKind::Beetle;
    f.mode = s.kind == FoeKind::Beetle ? FoeMode::Patrol : FoeMode::Idle;
}

void step_foe(Foe& f, const FoeTunings& t, const FoeStepIn& in, FoeStepOut& out, CombatEvents& events) {
    out.clear();
    if (!f.used || f.mode == FoeMode::Dead) return;
    ++f.anim;
    ++f.mode_steps;
    if (f.flash_left > 0) --f.flash_left;
    if (f.mode == FoeMode::Dying) {
        if (--f.death_left <= 0) {
            f.death_left = 0;
            f.mode = FoeMode::Dead;
        }
        return;
    }
    foes_detail::knock_step(f, t, in.terrain);
    switch (f.kind) {
        case FoeKind::Moth: foes_detail::step_moth(f, t, in, out, events); break;
        case FoeKind::Beetle: foes_detail::step_beetle(f, t, in, out, events); break;
        case FoeKind::Crow: foes_detail::step_crow(f, t, in, out, events); break;
        case FoeKind::Count: break;
    }
    out.box_count = foe_attack_boxes(f, t, out.boxes);
}

HitResult foe_take_hit(Foe& f, const FoeTunings& t, const HitInfo& hit, CombatEvents& events, std::uint32_t step) {
    using foes_detail::set_mode;
    HitResult r;
    if (!foe_alive(f)) return r;
    f.aware = true;   // a hit wakes it
    if (hit.source == HitSource::LampRing) {
        // the ring of light of a lamp she lit (7): thrown back, no damage
        const float sx = hit.dir.x < 0.0f ? -1.0f : 1.0f;
        f.knock_vel = f.kind == FoeKind::Beetle ? Vec2{sx * hit.knockback, 0.0f} : hit.dir * hit.knockback;
        f.knock_left = hit.knockback_steps;
        r.knocked_back = true;
        r.outcome = HitOutcome::Hit;
        if (f.mode != FoeMode::Flipped && f.mode != FoeMode::Stunned && f.mode != FoeMode::Attack) {
            foes_detail::end_attack(f);
            set_mode(f, FoeMode::HitReact);
            f.react_left = max_of(t.common.hurt_react_steps, hit.knockback_steps);
            f.lamp = -1;
        }
        return r;
    }
    // 5.6 the beetle's front armour: a strike from the side it faces (not from above, not piercing) is blocked
    if (f.kind == FoeKind::Beetle && f.armour && f.mode != FoeMode::Flipped && !hit.flips && !hit.from_above &&
        !hit.pierces_armour && hit.dir.x * static_cast<float>(f.facing) < 0.0f) {
        r.outcome = HitOutcome::Blocked;
        if (f.block_window_left <= 0) {
            f.blocks = 0;
            f.block_window_left = t.beetle.block_window_steps;
        }
        ++f.blocks;
        if (f.blocks >= t.beetle.blocks_to_counter && f.mode != FoeMode::Stunned) {
            // two blocked strikes within 1.5 s: it counter-slams
            f.blocks = 0;
            f.block_window_left = 0;
            set_mode(f, FoeMode::Tell);
            f.attack = FoeAttackId::CounterSlam;
            f.attack_steps = 0;
            foes_detail::push_event(events, CombatEventKind::FoeTell, step, f.pos, f.layout_index,
                                    static_cast<std::int32_t>(FoeAttackId::CounterSlam));
        }
        return r;
    }
    float damage = max_of(0.0f, hit.damage);
    const bool settled = f.kind == FoeKind::Moth && f.mode == FoeMode::Settled;
    if (settled) damage *= t.moth.settled_damage_mult;
    if (f.kind == FoeKind::Crow && f.mode == FoeMode::Stunned) damage *= t.crow.stunned_damage_mult;
    if (f.kind == FoeKind::Beetle && f.mode == FoeMode::Flipped) damage *= t.beetle.flipped_damage_mult;
    f.health -= damage;
    f.flash_left = t.common.flash_steps;
    r.damage = damage;
    if (f.health <= 0.0f) {
        f.health = 0.0f;
        foes_detail::end_attack(f);
        set_mode(f, FoeMode::Dying);
        f.death_left = t.common.death_steps;
        f.knock_left = 0;
        f.lamp = -1;
        r.outcome = HitOutcome::Killed;
        foes_detail::push_event(events, CombatEventKind::FoeDied, step, foe_centre(f, t), f.layout_index, 0);
        return r;
    }
    r.outcome = HitOutcome::Hit;
    if (hit.flips && f.kind == FoeKind::Beetle) {
        // Lokum's shell turns it over: on its back 3.0 s, no armour, x1.5 damage
        foes_detail::end_attack(f);
        set_mode(f, FoeMode::Flipped);
        f.stun_left = t.beetle.flip_steps;
        f.blocks = 0;
        f.block_window_left = 0;
        r.flipped = true;
        foes_detail::push_event(events, CombatEventKind::FoeFlipped, step, f.pos, f.layout_index, t.beetle.flip_steps);
        return r;
    }
    if (settled) {
        // struck on the lamp's head: it falls (and took double damage)
        foes_detail::end_attack(f);
        set_mode(f, FoeMode::Stunned);
        f.stun_left = t.moth.settled_fall_stun_steps;
        f.grounded = false;
        f.vel = Vec2{};
        f.lamp = -1;
        r.stunned = true;
        foes_detail::push_event(events, CombatEventKind::FoeStunned, step, f.pos, f.layout_index, f.stun_left);
        return r;
    }
    if (hit.stun_steps > 0 && f.mode != FoeMode::Flipped) {
        // the dash's burn (8.3, 10): stunned 0.4 s
        foes_detail::end_attack(f);
        if (f.mode != FoeMode::Stunned || f.stun_left < hit.stun_steps) {
            set_mode(f, FoeMode::Stunned);
            f.stun_left = hit.stun_steps;
            f.grounded = f.kind == FoeKind::Beetle;
        }
        r.stunned = true;
        foes_detail::push_event(events, CombatEventKind::FoeStunned, step, f.pos, f.layout_index, hit.stun_steps);
    }
    // 5.6: thrown back, 10 steps without attacking; elders take no knockback from a normal hit
    const bool shoved = !f.elder || hit.finisher;
    if (shoved) {
        const float speed = hit.knockback > 0.0f ? hit.knockback : t.common.knockback_speed;
        const std::int32_t steps = hit.knockback_steps > 0 ? hit.knockback_steps : t.common.knockback_steps;
        Vec2 d = hit.dir;
        if (f.kind == FoeKind::Beetle || length(d) <= 0.0f) d = Vec2{hit.dir.x < 0.0f ? -1.0f : 1.0f, 0.0f};
        if (speed > 0.0f && steps > 0 && hit.knockback >= 0.0f) {
            f.knock_vel = d * speed;
            f.knock_left = steps;
            r.knocked_back = true;
        }
        const bool busy = f.mode == FoeMode::Attack || f.mode == FoeMode::Stunned || f.mode == FoeMode::Flipped;
        if (!busy) {
            foes_detail::end_attack(f);
            f.lamp = -1;
            set_mode(f, FoeMode::HitReact);
            f.react_left = t.common.hurt_react_steps;
        }
    }
    return r;
}

HitResult foe_parried(Foe& f, const FoeTunings& t, const HitInfo& her_strike, CombatEvents& events, std::uint32_t step) {
    (void)her_strike;
    HitResult r;
    if (!foe_alive(f)) return r;
    f.aware = true;
    std::int32_t stun = 0;
    switch (f.kind) {
        case FoeKind::Moth: stun = t.moth.dive_stun_steps; break;           // it falls and lies stunned 1.5 s
        case FoeKind::Crow: stun = t.crow.dive_stun_steps; break;           // it crashes, stunned 2.0 s, x1.5 damage
        case FoeKind::Beetle:                                               // the armour breaks for good, stunned 1.2 s
            stun = t.beetle.armour_break_stun_steps;
            if (f.armour) {
                f.armour = false;
                r.armour_broken = true;
                foes_detail::push_event(events, CombatEventKind::FoeArmourBroken, step, foe_centre(f, t), f.layout_index, 0);
            }
            break;
        case FoeKind::Count: break;
    }
    foes_detail::end_attack(f);
    foes_detail::set_mode(f, FoeMode::Stunned);
    f.stun_left = stun;
    f.dives_left = 0;
    f.volley_left = 0;
    f.knock_left = 0;
    f.grounded = f.kind == FoeKind::Beetle;
    f.vel = Vec2{};
    r.outcome = HitOutcome::Parried;
    r.stunned = true;
    foes_detail::push_event(events, CombatEventKind::FoeStunned, step, foe_centre(f, t), f.layout_index, stun);
    return r;
}

bool moth_may_put_out(const StrikeWorld& w, const PoleFlame& pole, std::int32_t lamp, std::int32_t checkpoint_lamp) {
    if (lamp < 0 || static_cast<std::size_t>(lamp) >= w.lamps.size() || lamp == checkpoint_lamp) return false;
    const StrikeLamp& target = w.lamps[static_cast<std::size_t>(lamp)];
    if (!target.lit || target.fixed || target.lokum) return false;
    for (std::size_t u = 0; u < w.lamps.size(); ++u) {
        const StrikeLamp& unlit = w.lamps[u];
        if (unlit.lit || unlit.fixed || unlit.lokum) continue;                      // an unlit counted lamp ...
        if (!foes_detail::lamp_takes(unlit, target.hour_min)) continue;             // ... that takes the target's hour
        bool other = pole.lit && foes_detail::lamp_takes(unlit, pole.hour_min);    // another burning source of an hour it takes?
        for (std::size_t s = 0; s < w.lamps.size() && !other; ++s) {
            if (static_cast<std::int32_t>(s) == lamp || s == u) continue;
            const StrikeLamp& source = w.lamps[s];
            if (source.lit && foes_detail::lamp_takes(unlit, source.hour_min)) other = true;
        }
        if (!other) return false;
    }
    return true;
}

bool foe_alive(const Foe& f) { return f.used && f.mode != FoeMode::Dying && f.mode != FoeMode::Dead; }

bool foe_engaged(const Foe& f) { return foe_alive(f) && f.aware; }

Box2 foe_hurt_box(const Foe& f, const FoeTunings& t) {
    if (!foe_alive(f)) return Box2{Vec2{1.0f, 1.0f}, Vec2{0.0f, 0.0f}};   // invalid (lo > hi)
    return facing_box_world(foes_detail::hurt_of(f.kind, t), f.pos, f.facing);
}

Vec2 foe_centre(const Foe& f, const FoeTunings& t) {
    return box_centre(facing_box_world(foes_detail::hurt_of(f.kind, t), f.pos, f.facing));
}

std::int32_t foe_attack_boxes(const Foe& f, const FoeTunings& t, std::array<AttackBox, combat_max_attack_boxes>& out) {
    if (!foe_alive(f) || f.mode != FoeMode::Attack) return 0;
    AttackBox a;
    a.owner_kind = TargetKind::Foe;
    a.owner = f.layout_index;
    a.attack = static_cast<std::int32_t>(f.attack);
    a.hit.source = HitSource::FoeAttack;
    a.hit.from = Faction::Foe;
    a.hit.parryable = true;
    a.hit.attacker_facing = f.facing;
    switch (f.attack) {
        case FoeAttackId::Dive:
            a.box = facing_box_world(t.moth.dive_box, f.pos, f.facing);
            a.hit.damage = t.moth.dive_damage;
            a.hit.dir = f.dive_dir;
            break;
        case FoeAttackId::CrowDive:
            a.box = facing_box_world(t.crow.dive_box, f.pos, f.facing);
            a.hit.damage = t.crow.dive_damage;
            a.hit.dir = f.dive_dir;
            break;
        case FoeAttackId::ClawSnap:
            a.box = facing_box_world(t.beetle.claw_box, f.pos, f.facing);
            a.hit.damage = t.beetle.claw_damage;
            a.hit.dir = Vec2{static_cast<float>(f.facing), 0.0f};
            break;
        case FoeAttackId::CounterSlam:
            a.box = facing_box_world(t.beetle.counter_box, f.pos, f.facing);
            a.hit.damage = t.beetle.counter_damage;
            a.hit.dir = Vec2{static_cast<float>(f.facing), 0.0f};
            break;
        case FoeAttackId::None:
        case FoeAttackId::Ember:
        case FoeAttackId::Feathers:
            return 0;
    }
    a.hit.at = box_centre(a.box);
    out[0] = a;
    return 1;
}

// =============================================================================================
// Projectiles
// =============================================================================================

void projectile_init(Projectile& p, const ProjectileSpawn& s, const ProjectileTunings& t) {
    const ProjectileTuning& k = t.kinds[static_cast<std::size_t>(s.kind)];
    p = Projectile{};
    p.live = true;
    p.kind = s.kind;
    p.faction = s.faction;
    p.pos = s.pos;
    p.vel = s.vel;
    if (p.vel.x == 0.0f && p.vel.y == 0.0f && k.speed > 0.0f) {
        // the kind's speed toward `aim` (straight along +x when the aim is the spawn point)
        const Vec2 d = s.aim - s.pos;
        p.vel = (length(d) > 0.0f ? normalized(d) : Vec2{1.0f, 0.0f}) * k.speed;
    }
    p.half = k.half;
    p.life = s.life_steps >= 0 ? s.life_steps : k.life_steps;
    p.delay = s.delay_steps > 0 ? s.delay_steps : k.tell_steps;
    p.source_kind = s.source_kind;
    p.source = s.source;
    p.damage = s.damage >= 0.0f ? s.damage : k.damage;
    p.poise = s.poise >= 0.0f ? s.poise : k.poise;
}

void step_projectile(Projectile& p, const ProjectileTunings& t, const TerrainView& terrain, Vec2 her_centre) {
    using foes_detail::dt;
    if (!p.live) return;
    ++p.age;
    if (p.age <= p.delay) return;   // a fire column glowing on the ground: not moving, not hurting
    if (p.age > p.delay + p.life) {  // its life: ages delay + 1 .. delay + life
        p.live = false;
        return;
    }
    const ProjectileTuning& k = t.kinds[static_cast<std::size_t>(p.kind)];
    const std::int32_t flight = p.age - p.delay;
    // the orb turns toward her (40 deg/s for 1.5 s); a reflected one flies straight
    if (k.turn_deg_s > 0.0f && flight <= k.turn_steps && !p.reflected) {
        const Vec2 to = her_centre - p.pos;
        const float speed = length(p.vel);
        if (speed > 0.0f && length(to) > 0.0f) {
            const float cur = det_atan2_deg(p.vel.y, p.vel.x);
            float diff = det_atan2_deg(to.y, to.x) - cur;
            while (diff > 180.0f) diff -= 360.0f;
            while (diff <= -180.0f) diff += 360.0f;
            const float most = k.turn_deg_s * dt;
            diff = clamp_of(diff, -most, most);
            p.vel = det_dir_from_deg(cur + diff) * speed;
        }
    }
    if (k.gravity != 0.0f && !k.floor_bound) p.vel.y -= k.gravity * dt;
    Vec2 next = p.pos + p.vel * dt;
    if (k.floor_bound) {
        // it rides the floor: its centre half its height above the floor under it; walls stop it
        float frac = 1.0f;
        std::int32_t seg = -1;
        if (k.walls_stop && terrain_ray(terrain, TerrainUser::Projectile, p.pos, Vec2{next.x, p.pos.y}, false, frac, seg)) {
            p.live = false;
            return;
        }
        float floor_y = 0.0f;
        if (terrain_floor_below(terrain, TerrainUser::Projectile, next.x, p.pos.y - p.half.y, 0.25f, 0.25f, floor_y)) {
            next.y = floor_y + p.half.y;
        }
        p.pos = next;
        return;
    }
    if (k.walls_stop) {
        float frac = 1.0f;
        std::int32_t seg = -1;
        if (terrain_ray(terrain, TerrainUser::Projectile, p.pos, next, true, frac, seg)) {
            p.pos = p.pos + (next - p.pos) * frac;
            p.live = false;
            return;
        }
    }
    p.pos = next;
}

Box2 projectile_box(const Projectile& p) { return box_around(p.pos, p.half); }

bool projectile_active(const Projectile& p) { return p.live && p.age > p.delay; }

void projectile_reflect(Projectile& p, Vec2 toward, float speed_mult, const ProjectileTunings& t, std::uint32_t swing) {
    if (!p.live) return;
    const ProjectileTuning& k = t.kinds[static_cast<std::size_t>(p.kind)];
    float speed = length(p.vel);
    if (speed <= 0.0f) speed = k.speed;
    speed *= speed_mult;
    const Vec2 d = toward - p.pos;
    const Vec2 dir = length(d) > 0.0f ? normalized(d) : (length(p.vel) > 0.0f ? normalized(p.vel) * -1.0f : Vec2{1.0f, 0.0f});
    p.vel = dir * speed;
    p.faction = Faction::Lale;
    p.reflected = true;
    p.reflect_swing = swing;
    if (k.reflected_damage > 0.0f) p.damage = k.reflected_damage;
    p.poise = k.reflected_poise;
    p.age = p.delay;   // a fresh flight back
    p.hit_foes = 0;
    p.hit_keeper = false;
    p.hit_breakables = 0;
}

// =============================================================================================
// Sparks
// =============================================================================================

std::int32_t sparks_drop(std::array<Spark, combat_max_sparks>& sparks, std::int32_t value, Vec2 at, Vec2 dir,
                         const SparkTuning& t, Rng& rng) {
    if (value <= 0) return 0;
    const std::int32_t n = clamp_of(min_of(value, t.max_per_drop), 1, combat_max_sparks);
    // fanned about the break's direction, tilted up (they fly out, then bounce and settle)
    const Vec2 base = normalized(Vec2{dir.x * 0.5f, dir.y * 0.5f + 1.0f});
    const float base_deg = det_atan2_deg(base.y, base.x);
    std::int32_t placed = 0;
    for (std::int32_t i = 0; i < n; ++i) {
        const std::int32_t share = foes_detail::spark_share(value, n, i);
        std::int32_t slot = -1;
        for (std::size_t s = 0; s < sparks.size(); ++s) {
            if (!sparks[s].live) {
                slot = static_cast<std::int32_t>(s);
                break;
            }
        }
        std::int32_t carried = 0;
        if (slot < 0) {
            // full: the oldest settled spark gives its place (and its value) to the new one
            std::int32_t oldest = -1;
            for (std::size_t s = 0; s < sparks.size(); ++s) {
                if (!sparks[s].settled) continue;
                if (oldest < 0 || sparks[s].age > sparks[foes_detail::idx(oldest)].age) oldest = static_cast<std::int32_t>(s);
            }
            if (oldest < 0) break;
            slot = oldest;
            carried = sparks[foes_detail::idx(oldest)].value;
        }
        const float angle = base_deg + t.spread_deg * rng.range(-0.5f, 0.5f);
        const float speed = rng.range(t.launch_lo, max_of(t.launch_lo, t.launch_hi));
        Spark& s = sparks[foes_detail::idx(slot)];
        s = Spark{};
        s.live = true;
        s.pos = at;
        s.vel = det_dir_from_deg(angle) * speed;
        s.value = share + carried;
        ++placed;
    }
    return placed;
}

void step_spark(Spark& s, const SparkTuning& t, const TerrainView& terrain, const Box2& her_box, float draw_radius,
                bool lokum_gathers, Vec2 lokum_feet, float lokum_radius, std::int32_t& gathered_her,
                std::int32_t& gathered_lokum) {
    using foes_detail::dt;
    if (!s.live) return;
    ++s.age;
    if (s.age > t.life_steps) {   // a spark lies 20 s
        s.live = false;
        return;
    }
    // gathered by touch at once
    if (box_valid(her_box) && box_distance(her_box, s.pos) <= t.touch_radius) {
        gathered_her += s.value;
        s.live = false;
        return;
    }
    const Vec2 her_centre = box_centre(her_box);
    const Vec2 lokum_centre{lokum_feet.x, lokum_feet.y + t.touch_radius};
    if (s.drawn == 0 && s.age >= t.draw_after_steps) {
        if (box_valid(her_box) && length(s.pos - her_centre) <= draw_radius) {
            s.drawn = 1;
        } else if (lokum_gathers && length(s.pos - lokum_centre) <= lokum_radius) {
            s.drawn = 2;
        }
    }
    if (s.drawn == 2 && !lokum_gathers) s.drawn = 0;
    if (s.drawn != 0) {
        const Vec2 target = s.drawn == 1 ? her_centre : lokum_centre;
        const Vec2 d = target - s.pos;
        const float len = length(d);
        const float most = t.draw_speed * dt;
        s.settled = false;
        s.vel = len > 0.0f ? d * (t.draw_speed / len) : Vec2{};
        if (len <= most + t.touch_radius) {
            if (s.drawn == 1) {
                gathered_her += s.value;
            } else {
                gathered_lokum += s.value;
            }
            s.live = false;
            return;
        }
        s.pos = s.pos + d * (most / len);
        return;
    }
    if (s.settled) return;
    s.vel.y -= t.gravity * dt;
    const Vec2 next = s.pos + s.vel * dt;
    float frac = 1.0f;
    std::int32_t seg = -1;
    if (terrain_ray(terrain, TerrainUser::Spark, s.pos, next, true, frac, seg)) {
        const CollisionSegment& g = terrain.collision->segments[foes_detail::idx(seg)];
        s.pos = s.pos + (next - s.pos) * (frac * 0.999f);
        const bool floor = foes_detail::is_floor(g, terrain.floor_slope_tan);
        if (floor) {
            s.vel.y = -s.vel.y * t.restitution;
            s.vel.x *= t.friction;
            if (std::fabs(s.vel.y) < t.settle_speed + t.gravity * dt) {
                s.vel = Vec2{};
                s.settled = true;
            }
        } else {
            s.vel.x = -s.vel.x * t.restitution;   // off a wall
        }
        return;
    }
    s.pos = next;
}

// =============================================================================================
// Breakables
// =============================================================================================

void breakable_init(Breakable& b, const BreakableSpawn& s, std::int32_t layout_index, const BreakableTunings& t,
                    const LootTuning& loot, Rng& rng) {
    const BreakableTuning& k = t.kinds[static_cast<std::size_t>(s.kind)];
    const Vec2 size = (s.size.x > 0.0f && s.size.y > 0.0f) ? s.size : k.size;
    b = Breakable{};
    b.used = true;
    b.layout_index = layout_index;
    b.kind = s.kind;
    b.box = make_box(s.at.x - 0.5f * size.x, s.at.y, s.at.x + 0.5f * size.x, s.at.y + size.y);
    b.health = k.health;
    if (s.loot >= 0) {
        b.loot = s.loot;
    } else if (s.kind == BreakableKind::Crate) {
        b.loot = rng.range_int(loot.crate_lo, loot.crate_hi);       // 8.1: a crate 2 - 6
    } else if (s.kind == BreakableKind::Niche) {
        b.loot = rng.range_int(loot.niche_lo, loot.niche_hi);       // a hidden niche 15 - 30
    } else {
        b.loot = 0;
    }
}

HitResult breakable_take_hit(Breakable& b, const BreakableTunings& t, const HitInfo& hit) {
    HitResult r;
    if (!b.used || b.broken) return r;
    const BreakableTuning& k = t.kinds[static_cast<std::size_t>(b.kind)];
    if (k.slam_only && hit.source != HitSource::Slam) {
        r.outcome = HitOutcome::Immune;   // a cracked floor breaks only to Gunes Cakilmasi
        return r;
    }
    const float damage = max_of(0.0f, hit.damage);
    b.health -= damage;
    b.flash_left = 3;
    r.damage = damage;
    if (b.health <= 0.0f) {
        b.health = 0.0f;
        b.broken = true;
        r.outcome = HitOutcome::Killed;
    } else {
        r.outcome = HitOutcome::Hit;
    }
    return r;
}

// =============================================================================================
// Views (presentation only)
// =============================================================================================

FoeView foe_view(const Foe& f, const FoeTunings& t) {
    FoeView v;
    v.kind = f.kind;
    v.elder = f.elder;
    v.mode = f.mode;
    v.attack = f.attack;
    v.pos = f.pos;
    v.facing = f.facing;
    v.armour = f.armour;
    v.flipped = f.mode == FoeMode::Flipped;
    v.stunned = f.mode == FoeMode::Stunned;
    if (f.kind != FoeKind::Beetle && !f.grounded && f.mode != FoeMode::Settled) {
        const float cycles = static_cast<float>(f.anim) * t.moth.wing_hz / foes_detail::steps_per_s;
        v.wing = cycles - std::floor(cycles);
    }
    if (f.mode == FoeMode::Tell) {
        std::int32_t len = 1;
        switch (f.attack) {
            case FoeAttackId::Dive: len = foes_detail::tell_of(f, t, t.moth.dive_tell_steps); break;
            case FoeAttackId::Ember: len = foes_detail::tell_of(f, t, t.moth.ember_tell_steps); break;
            case FoeAttackId::ClawSnap: len = foes_detail::tell_of(f, t, t.beetle.claw_tell_steps); break;
            case FoeAttackId::CounterSlam: len = foes_detail::tell_of(f, t, t.beetle.counter_tell_steps); break;
            case FoeAttackId::Feathers: len = foes_detail::tell_of(f, t, t.crow.feather_tell_steps); break;
            case FoeAttackId::CrowDive: len = foes_detail::tell_of(f, t, t.crow.dive_tell_steps); break;
            case FoeAttackId::None: break;
        }
        v.tell = clamp01(static_cast<float>(f.attack_steps) / static_cast<float>(max_of(1, len)));
        if (f.kind == FoeKind::Beetle) v.claw = v.tell;
    } else if (f.mode == FoeMode::Attack && f.kind == FoeKind::Beetle) {
        v.claw = 1.0f;
    }
    if (t.common.flash_steps > 0) v.flash = clamp01(static_cast<float>(f.flash_left) / static_cast<float>(t.common.flash_steps));
    if (f.mode == FoeMode::Dying && t.common.death_steps > 0) {
        v.dying = 1.0f - clamp01(static_cast<float>(f.death_left) / static_cast<float>(t.common.death_steps));
    } else if (f.mode == FoeMode::Dead) {
        v.dying = 1.0f;
    }
    return v;
}

ProjectileView projectile_view(const Projectile& p, const ProjectileTunings& t) {
    const ProjectileTuning& k = t.kinds[static_cast<std::size_t>(p.kind)];
    ProjectileView v;
    v.kind = p.kind;
    v.faction = p.faction;
    v.pos = p.pos;
    v.reflected = p.reflected;
    v.angle_deg = (p.vel.x != 0.0f || p.vel.y != 0.0f) ? det_atan2_deg(p.vel.y, p.vel.x) : 0.0f;
    const std::int32_t flight = max_of(0, p.age - p.delay);
    v.life = p.life > 0 ? 1.0f - clamp01(static_cast<float>(flight) / static_cast<float>(p.life)) : 0.0f;
    v.rise = p.delay > 0 ? clamp01(static_cast<float>(p.age) / static_cast<float>(p.delay)) : 1.0f;
    if (k.tell_steps > 0 && p.age <= p.delay) v.rise = 0.0f;
    return v;
}

SparkView spark_view(const Spark& s, const SparkTuning& t) {
    SparkView v;
    v.pos = s.pos;
    v.value = s.value;
    v.settled = s.settled;
    const std::int32_t left = t.life_steps - s.age;
    v.fade = clamp01(static_cast<float>(left) / foes_detail::steps_per_s);   // 1 .. 0 over its last second
    return v;
}

BreakableView breakable_view(const Breakable& b, const BreakableTunings& t) {
    const BreakableTuning& k = t.kinds[static_cast<std::size_t>(b.kind)];
    BreakableView v;
    v.kind = b.kind;
    v.box = b.box;
    v.broken = b.broken;
    v.health = k.health > 0.0f ? clamp01(b.health / k.health) : 0.0f;
    v.flash = clamp01(static_cast<float>(b.flash_left) / 3.0f);
    return v;
}

// =============================================================================================
// Names and hashes
// =============================================================================================

std::string_view foe_kind_key(FoeKind k) {
    switch (k) {
        case FoeKind::Moth: return "moth";
        case FoeKind::Beetle: return "beetle";
        case FoeKind::Crow: return "crow";
        case FoeKind::Count: break;
    }
    return "?";
}

bool foe_kind_from_key(std::string_view key, FoeKind& out) {
    for (std::size_t i = 0; i < foe_kind_count; ++i) {
        if (foe_kind_key(static_cast<FoeKind>(i)) == key) {
            out = static_cast<FoeKind>(i);
            return true;
        }
    }
    return false;
}

std::string_view foe_mode_name(FoeMode m) {
    switch (m) {
        case FoeMode::Idle: return "idle";
        case FoeMode::Patrol: return "patrol";
        case FoeMode::Approach: return "approach";
        case FoeMode::Turn: return "turn";
        case FoeMode::BackOff: return "back_off";
        case FoeMode::Tell: return "tell";
        case FoeMode::Attack: return "attack";
        case FoeMode::Recover: return "recover";
        case FoeMode::HitReact: return "hit_react";
        case FoeMode::Stunned: return "stunned";
        case FoeMode::Flipped: return "flipped";
        case FoeMode::SeekLamp: return "seek_lamp";
        case FoeMode::Settled: return "settled";
        case FoeMode::Climb: return "climb";
        case FoeMode::Dying: return "dying";
        case FoeMode::Dead: return "dead";
    }
    return "?";
}

std::string_view foe_attack_name(FoeAttackId a) {
    switch (a) {
        case FoeAttackId::None: return "none";
        case FoeAttackId::Dive: return "dive";
        case FoeAttackId::Ember: return "ember";
        case FoeAttackId::ClawSnap: return "claw_snap";
        case FoeAttackId::CounterSlam: return "counter_slam";
        case FoeAttackId::Feathers: return "feathers";
        case FoeAttackId::CrowDive: return "crow_dive";
    }
    return "?";
}

std::string_view breakable_kind_key(BreakableKind k) {
    switch (k) {
        case BreakableKind::Crate: return "crate";
        case BreakableKind::Niche: return "niche";
        case BreakableKind::CrackedFloor: return "cracked_floor";
        case BreakableKind::Count: break;
    }
    return "?";
}

bool breakable_kind_from_key(std::string_view key, BreakableKind& out) {
    for (std::size_t i = 0; i < breakable_kind_count; ++i) {
        if (breakable_kind_key(static_cast<BreakableKind>(i)) == key) {
            out = static_cast<BreakableKind>(i);
            return true;
        }
    }
    return false;
}

void hash_foe(CombatHash& h, const Foe& f) {
    h.flag(f.used);
    h.i32(f.layout_index);
    h.byte(static_cast<std::uint8_t>(f.kind));
    h.flag(f.elder);
    h.i32(f.hour_min);
    h.flag(f.fragment);
    h.i32(f.partner);
    h.i32(f.pair_role);
    h.v2(f.home);
    h.f32(f.patrol_lo);
    h.f32(f.patrol_hi);
    h.v2(f.pos);
    h.v2(f.vel);
    h.i32(f.facing);
    h.flag(f.grounded);
    h.f32(f.health);
    h.f32(f.max_health);
    h.flag(f.armour);
    h.byte(static_cast<std::uint8_t>(f.mode));
    h.i32(f.mode_steps);
    h.flag(f.aware);
    h.byte(static_cast<std::uint8_t>(f.attack));
    h.i32(f.attack_steps);
    h.v2(f.aim);
    h.v2(f.dive_dir);
    h.f32(f.dive_travel);
    h.i32(f.attack_timer);
    h.i32(f.ember_timer);
    h.i32(f.volley_left);
    h.i32(f.dives_left);
    h.i32(f.blocks);
    h.i32(f.block_window_left);
    h.i32(f.turn_left);
    h.i32(f.hop_phase);
    h.i32(f.stun_left);
    h.i32(f.react_left);
    h.v2(f.knock_vel);
    h.i32(f.knock_left);
    h.i32(f.lamp);
    h.i32(f.settle_left);
    h.i32(f.flash_left);
    h.i32(f.death_left);
    h.i32(f.anim);
}

void hash_projectile(CombatHash& h, const Projectile& p) {
    h.flag(p.live);
    if (!p.live) return;
    h.byte(static_cast<std::uint8_t>(p.kind));
    h.byte(static_cast<std::uint8_t>(p.faction));
    h.v2(p.pos);
    h.v2(p.vel);
    h.v2(p.half);
    h.i32(p.age);
    h.i32(p.life);
    h.i32(p.delay);
    h.byte(static_cast<std::uint8_t>(p.source_kind));
    h.i32(p.source);
    h.f32(p.damage);
    h.f32(p.poise);
    h.flag(p.reflected);
    h.u32(p.reflect_swing);
    h.u64(p.hit_foes);
    h.flag(p.hit_keeper);
    h.u64(p.hit_breakables);
}

void hash_spark(CombatHash& h, const Spark& s) {
    h.flag(s.live);
    if (!s.live) return;
    h.v2(s.pos);
    h.v2(s.vel);
    h.i32(s.value);
    h.i32(s.age);
    h.flag(s.settled);
    h.byte(s.drawn);
}

void hash_breakable(CombatHash& h, const Breakable& b) {
    h.flag(b.used);
    if (!b.used) return;
    h.i32(b.layout_index);
    h.byte(static_cast<std::uint8_t>(b.kind));
    h.box(b.box);
    h.f32(b.health);
    h.i32(b.loot);
    h.flag(b.broken);
    h.i32(b.flash_left);
}

}  // namespace st
