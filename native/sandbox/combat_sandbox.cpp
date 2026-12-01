// combat_sandbox.cpp - the deterministic fight sandbox (see combat_sandbox.h). Native only.
#include "combat_sandbox.h"

#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <string>
#include <string_view>
#include <vector>

#include "st_body.h"
#include "st_breath.h"
#include "st_combat.h"
#include "st_combat_types.h"
#include "st_feedback.h"
#include "st_feel.h"
#include "st_foes.h"
#include "st_gear.h"
#include "st_lokum.h"
#include "st_math.h"
#include "st_str.h"
#include "st_strike.h"
#include "st_strike_events.h"

namespace stsandbox {

namespace sandbox_detail {

bool read_file(const std::string& path, std::string& out) {
    std::FILE* f = std::fopen(path.c_str(), "rb");
    if (f == nullptr) return false;
    char buf[65536];
    out.clear();
    for (;;) {
        const std::size_t n = std::fread(buf, 1, sizeof buf, f);
        out.append(buf, n);
        if (n < sizeof buf) break;
    }
    std::fclose(f);
    return true;
}

st::CollisionSegment segment(st::Vec2 a, st::Vec2 b, st::SegmentKind kind, bool safe) {
    st::CollisionSegment s;
    s.a = a;
    s.b = b;
    s.kind = kind;
    s.safe = safe;
    return s;
}

void words_of(std::string_view line, std::vector<std::string_view>& out) {
    out.clear();
    std::size_t i = 0;
    while (i < line.size()) {
        while (i < line.size() && (line[i] == ' ' || line[i] == '\t')) ++i;
        const std::size_t from = i;
        while (i < line.size() && line[i] != ' ' && line[i] != '\t') ++i;
        if (i > from) out.push_back(line.substr(from, i - from));
    }
}

bool num(std::string_view w, float& out) { return st::parse_float(w, out); }

bool int32(std::string_view w, std::int32_t& out) { return st::parse_int32(w, out); }

std::uint64_t mix(std::uint64_t h, std::uint64_t v) {
    for (std::uint32_t k = 0; k < 8u; ++k) {
        h ^= (v >> (8u * k)) & 0xFFull;
        h *= 1099511628211ull;
    }
    return h;
}

bool compare_num(double a, std::string_view op, double b) {
    if (op == "==") return std::fabs(a - b) <= 1.0e-4;
    if (op == "!=") return std::fabs(a - b) > 1.0e-4;
    if (op == "<") return a < b;
    if (op == "<=") return a <= b + 1.0e-6;
    if (op == ">") return a > b;
    if (op == ">=") return a >= b - 1.0e-6;
    return false;
}

}  // namespace sandbox_detail

std::string digest_hex(std::uint64_t d) {
    const char* const digits = "0123456789abcdef";
    std::string s(16, '0');
    for (std::int32_t i = 15; i >= 0; --i) {
        s[static_cast<std::size_t>(i)] = digits[d & 0xFu];
        d >>= 4u;
    }
    return s;
}

// =============================================================================================
// CombatSandbox
// =============================================================================================

CombatSandbox::CombatSandbox() {
    feel_ = st::feel_defaults();
    bt_ = st::derive_body_tuning(feel_.body);
    data_ = st::combat_defaults();
    gear_t_ = st::gear_defaults();
    lokum_t_ = st::lokum_defaults();
    mods_ = st::combat_base_mods(data_);
}

bool CombatSandbox::load_data(const std::string& dir, std::string& why) {
    bool ok = true;
    std::string text;
    if (sandbox_detail::read_file(dir + "/feel.json", text)) {
        st::FeelReport r;
        st::Feel f;
        if (st::parse_feel(text, "", f, r)) {
            feel_ = f;
            bt_ = st::derive_body_tuning(feel_.body);
        } else {
            ok = false;
            why += "feel.json refused; ";
        }
    } else {
        ok = false;
        why += "feel.json missing; ";
    }
    if (sandbox_detail::read_file(dir + "/combat.json", text)) {
        st::CombatReport r;
        st::CombatData d;
        if (st::parse_combat(text, d, r)) {
            data_ = d;
        } else {
            ok = false;
            why += "combat.json refused: " + (r.errors.empty() ? std::string("?") : r.errors[0]) + "; ";
        }
        st::LokumTuning lt;
        st::CombatReport lr;
        if (st::parse_lokum(text, lt, lr)) lokum_t_ = lt;
    } else {
        ok = false;
        why += "combat.json missing; ";
    }
    if (sandbox_detail::read_file(dir + "/gear.json", text)) {
        st::CombatReport r;
        st::GearTuning g;
        if (st::parse_gear(text, g, r)) {
            gear_t_ = g;
        } else {
            ok = false;
            why += "gear.json refused; ";
        }
    } else {
        ok = false;
        why += "gear.json missing; ";
    }
    return ok;
}

void CombatSandbox::set_arena(float x0, float x1) {
    arena_x0_ = st::min_of(x0, x1);
    arena_x1_ = st::max_of(x0, x1);
}

void CombatSandbox::add_ledge(float x0, float x1, float y) {
    extra_.push_back(sandbox_detail::segment(st::Vec2{x0, y}, st::Vec2{x1, y}, st::SegmentKind::OneWay, true));
}

void CombatSandbox::add_block(float x0, float x1, float y0, float y1) {
    using sandbox_detail::segment;
    extra_.push_back(segment(st::Vec2{x0, y1}, st::Vec2{x1, y1}, st::SegmentKind::Ground, true));    // top
    extra_.push_back(segment(st::Vec2{x0, y0}, st::Vec2{x0, y1}, st::SegmentKind::Ground, false));   // left wall
    extra_.push_back(segment(st::Vec2{x1, y0}, st::Vec2{x1, y1}, st::SegmentKind::Ground, false));   // right wall
    extra_.push_back(segment(st::Vec2{x0, y0}, st::Vec2{x1, y0}, st::SegmentKind::Ground, false));   // underside
}

std::int32_t CombatSandbox::add_lamp(float x, bool lit, std::int32_t hour_min) {
    st::StrikeLamp lamp;
    lamp.id = st::cat({"lamp_", st::fmt_int(static_cast<std::int64_t>(sw_.lamps.size()))});
    lamp.lit = lit;
    lamp.hour_min = lit ? hour_min : -1;
    lamp.kindled = lit ? static_cast<std::uint32_t>(sw_.lamps.size()) : 0u;
    return st::add_lamp_post(sw_, st::cat({"post_", st::fmt_int(static_cast<std::int64_t>(sw_.lamps.size()))}), x, 0.0f, lamp);
}

void CombatSandbox::add_bollard(float x) {
    st::add_bollard(sw_, st::cat({"bollard_", st::fmt_int(static_cast<std::int64_t>(sw_.points.size()))}), x, 0.0f);
}

void CombatSandbox::set_pole(bool lit, std::int32_t hour_min) {
    pole_.lit = lit;
    pole_.hour_min = lit ? hour_min : -1;
    pole_.kindled = 0;
}

bool CombatSandbox::set_keeper(std::string_view id, float x0, float x1, float home_x) {
    layout_.has_arena = true;
    layout_.arena = st::ArenaDef{};
    layout_.arena.keeper = std::string(id);
    layout_.arena.x0 = st::min_of(x0, x1);
    layout_.arena.x1 = st::max_of(x0, x1);
    layout_.arena.floor_y = 0.0f;
    layout_.arena.enter_x = layout_.arena.x0 + 1.0f;
    layout_.arena.keeper_home = st::Vec2{home_x, 0.0f};
    return st::find_keeper(data_, id) >= 0;
}

void CombatSandbox::add_lokum(float x, bool candle_lit, std::int32_t candle_hour) {
    lokum_on_ = true;
    lokum_x_ = x;
    candle_.lit = candle_lit;
    candle_.hour_min = candle_lit ? candle_hour : -1;
    candle_.kindled = 0;
}

void CombatSandbox::add_plate(std::string_view id, float x0, float x1) {
    st::LokumPlate p;
    p.id = std::string(id);
    p.box = st::make_box(x0, 0.0f, x1, 0.1f);
    lokum_world_.plates.push_back(p);
}

void CombatSandbox::set_gear_levels(std::int32_t staff, std::int32_t vessel, std::int32_t shell) {
    gear_.levels[0] = st::clamp_of(staff, 1, st::staff_levels);
    gear_.levels[1] = st::clamp_of(vessel, 1, st::vessel_levels);
    gear_.levels[2] = st::clamp_of(shell, 1, st::shell_levels);
    if (begun_) refresh_mods();
}

bool CombatSandbox::wear_charm(std::string_view key) {
    st::CharmId c = st::CharmId::QuickMainspring;
    if (!st::charm_from_key(key, c)) return false;
    gear_.charms_owned |= st::charm_bit(c);
    for (std::int32_t& w : gear_.worn) {
        if (w == static_cast<std::int32_t>(c)) return true;
    }
    for (std::int32_t& w : gear_.worn) {
        if (w < 0) {
            w = static_cast<std::int32_t>(c);
            if (begun_) refresh_mods();
            return true;
        }
    }
    return false;   // three worn already
}

bool CombatSandbox::grant_ability(std::string_view key) {
    st::AbilityId a = st::AbilityId::EmberDash;
    if (!st::ability_from_key(key, a)) return false;
    gear_.abilities |= st::ability_bit(a);
    if (begun_) refresh_mods();
    return true;
}

void CombatSandbox::set_energy(float e) {
    if (begun_) {
        her_.energy = e;
    } else {
        pending_energy_ = e;
    }
}

void CombatSandbox::set_flames(std::int32_t f) {
    if (begun_) {
        her_.flames = f;
    } else {
        pending_flames_ = f;
    }
}

void CombatSandbox::refresh_mods() {
    if (!mods_fixed_) mods_ = st::gear_mods(gear_, gear_t_);
    shell_ = st::gear_shell(gear_, gear_t_);
}

void CombatSandbox::rebuild_collision() {
    using sandbox_detail::segment;
    base_col_ = st::Collision{};
    base_col_.segments.push_back(segment(st::Vec2{arena_x0_, 0.0f}, st::Vec2{arena_x1_, 0.0f}, st::SegmentKind::Ground, true));
    base_col_.segments.push_back(segment(st::Vec2{arena_x0_, 0.0f}, st::Vec2{arena_x0_, 10.0f}, st::SegmentKind::Ground, false));
    base_col_.segments.push_back(segment(st::Vec2{arena_x1_, 0.0f}, st::Vec2{arena_x1_, 10.0f}, st::SegmentKind::Ground, false));
    for (const st::CollisionSegment& s : extra_) base_col_.segments.push_back(s);
    col_ = base_col_;
    // the keeper's iron gates: real geometry while solid (st_boss GateView)
    for (const st::GateView& g : gates_) {
        if (!g.solid || g.height <= 0.0f) continue;
        col_.segments.push_back(segment(st::Vec2{g.x, g.bottom}, st::Vec2{g.x, g.bottom + g.height}, st::SegmentKind::Ground, false));
    }
}

void CombatSandbox::begin() {
    if (begun_) return;
    begun_ = true;
    rebuild_collision();
    refresh_mods();
    st::place_body(body_, st::Vec2{start_x_, 0.0f}, bt_, col_);
    strike_.pole = pole_;
    st::init_strike(strike_, sw_);
    st::init_breath(breath_);
    st::feedback_reset(fb_);
    st::combat_build(world_, data_, layout_, seed_);
    st::init_lale_combat(her_, data_, mods_, body_.pos);
    if (pending_energy_ >= 0.0f) her_.energy = pending_energy_;
    if (pending_flames_ >= 0) her_.flames = pending_flames_;
    if (lokum_on_) st::init_lokum(lokum_, st::Vec2{lokum_x_, 0.0f}, candle_);
}

void CombatSandbox::step(const SandboxKeys& k) {
    if (!begun_) begin();
    // the keys of this step, as the loop would latch them
    st::BodyInput bin;
    bin.move = st::clamp_of(k.move, -1.0f, 1.0f);
    bin.down = k.down;
    bin.jump_pressed = k.jump_pressed;
    bin.jump_held = k.jump_held || k.jump_pressed;
    bin.strike_pressed = k.strike_pressed;
    bin.strike_held = k.strike_pressed;
    bin.cap_pressed = k.cap_pressed;
    bin.cap_held = k.cap_held || k.cap_pressed;
    st::CombatInput ci;
    ci.move = bin.move;
    ci.up = k.up;
    ci.down = k.down;
    ci.jump_pressed = k.jump_pressed;
    ci.strike_pressed = k.strike_pressed;
    ci.dash_pressed = k.dash_pressed;
    ci.focus_held = k.focus_held;
    ci.wave_pressed = k.wave_pressed;
    st::LokumInput li;
    li.send_pressed = k.lokum_pressed;

    // THE SEAM (Core/st_combat.h): the feedback's freeze clock around the body, the strike, Lokum and the fight
    frozen_ = st::feedback_begin_step(fb_);
    out_.clear();
    lokum_out_.clear();
    if (frozen_) {
        st::hold_combat(her_, ci, bin);
        st::strike_filter_input(strike_, bin);
        st::hold_body(body_, bin, bt_);
        st::hold_strike(strike_, bin);
        if (lokum_on_) st::hold_lokum(lokum_, li);
    } else {
        st::BodyEvents bev;
        st::StrikeEvents sev;
        st::BreathEvents brev;
        st::combat_before_body(her_, data_, mods_, ci, bin, body_, bt_, strike_);
        // the dash is st_body's (REWORK 15.6, the movement pass): its press reaches the body only while
        // combat_dash_allowed(her_). Until st_body has it, the stand-in (SandboxDash) moves her here.
        const bool dash_press = k.dash_pressed && st::combat_dash_allowed(her_);
        st::strike_filter_input(strike_, bin);
        st::DashView dash{};
        if (dash_cooldown_left_ > 0) --dash_cooldown_left_;
        const bool air = body_.phase == st::BodyPhase::Airborne;
        const bool body_free = body_.phase == st::BodyPhase::Grounded || body_.phase == st::BodyPhase::Roll || air;
        if (dash_press && dash_left_ == 0 && dash_cooldown_left_ == 0 && body_free && (!air || air_dashes_ < dash_t_.max_air)) {
            dash_left_ = dash_t_.steps;
            dash_dir_ = k.move < 0.0f ? -1 : (k.move > 0.0f ? 1 : (body_.facing < 0 ? -1 : 1));
            const float cd = static_cast<float>(dash_t_.cooldown_steps) * mods_.dash_cooldown_mult;
            dash_cooldown_left_ = static_cast<std::int32_t>(std::floor(cd + 0.5f));
            if (air) ++air_dashes_;
            dash.began = true;
        }
        const bool dashing = dash_left_ > 0;
        const st::Vec2 before = body_.pos;
        if (dashing) {
            bin.move = 0.0f;
            bin.jump_pressed = false;
            bin.down = false;
        }
        st::step_body(body_, bin, bt_, col_, bev);
        if (dashing) {
            // no gravity, dash_speed along her dash; a wall ends it; it ends at run speed
            const float want = static_cast<float>(dash_dir_) * dash_t_.speed * st::body_step_dt;
            body_.pos.x = before.x;
            if (body_.phase == st::BodyPhase::Airborne) body_.pos.y = before.y;
            const float moved = st::nudge_body_x(body_, bt_, col_, want);
            body_.facing = dash_dir_;
            body_.vel = st::Vec2{static_cast<float>(dash_dir_) * dash_t_.speed, 0.0f};
            --dash_left_;
            dash.active = true;
            if (dash_left_ == 0 || std::fabs(moved) + 1.0e-5f < std::fabs(want)) {
                dash_left_ = 0;
                dash.ended = true;
                body_.vel.x = static_cast<float>(dash_dir_) * bt_.p.run_speed;
            }
        }
        dash.dir = dash_dir_;
        dash_view_ = dash;
        st::combat_after_body(her_, data_, body_, bt_, bev, strike_, dash);
        const st::FeelStrike sp = st::combat_strike_feel(her_, data_, mods_, feel_.strike);
        st::step_strike(strike_, body_, bin, bt_, sp, sw_, bev, sev, &col_);
        if (lokum_on_) {
            st::LokumStepIn lin;
            lin.body = &body_;
            lin.body_tuning = &bt_;
            lin.terrain = st::terrain_of(col_, bt_);
            lin.combat = &world_;
            lin.lamps = &sw_;
            lin.strike_events = &sev;
            lin.view_x0 = body_.pos.x - 11.0f;   // the sandbox's "camera": 22 m wide about her
            lin.view_x1 = body_.pos.x + 11.0f;
            lin.input = li;
            st::step_lokum(lokum_, lokum_world_, lokum_t_, shell_, lin, lokum_out_);
        }
        st::CombatStepIo io;
        io.body = &body_;
        io.body_tuning = &bt_;
        io.collision = &col_;
        io.strike = &strike_;
        io.strike_world = &sw_;
        io.strike_numbers = &sp;
        io.body_events = &bev;
        io.strike_events = &sev;
        io.input = ci;
        io.dash = dash;
        if (lokum_on_) io.allies = st::lokum_allies(lokum_, lokum_t_, shell_, lokum_out_);
        if (allies_forced_) io.allies = allies_;
        st::step_combat(world_, her_, data_, mods_, io, out_);
        if (lokum_on_) st::lokum_after_combat(lokum_, shell_, out_);
        st::step_breath(breath_, body_, bev, sev, strike_, bt_.p, feel_.strike, brev);
        st::FeedbackContext ctx;
        ctx.origin = st::Vec2{body_.pos.x, body_.pos.y + feel_.strike.shoulder_height};
        ctx.links = breath_.links;
        st::feedback_strike_events(fb_, feel_.feedback, sev, ctx);
        st::feedback_body_events(fb_, feel_.feedback, bev, ctx);
        if (out_.hitstop > 0) st::feedback_request_hitstop(fb_, out_.hitstop, out_.hitstop_vertical, -1, out_.hitstop_at);
        // the loop's side of the fight's outputs
        st::gear_add_loot(gear_, gear_t_, out_.sparks + out_.sparks_by_lokum, out_.cores, out_.fragments);
        if (out_.checkpoint_lamp >= 0 && static_cast<std::size_t>(out_.checkpoint_lamp) < sw_.lamps.size()) {
            st::gear_set_checkpoint(gear_, 1, sw_.lamps[static_cast<std::size_t>(out_.checkpoint_lamp)].id);
        }
        if (out_.keeper_defeated >= 0 && static_cast<std::size_t>(out_.keeper_defeated) < data_.keepers.size()) {
            if (data_.keepers[static_cast<std::size_t>(out_.keeper_defeated)].kind == st::KeeperKind::Keeper) {
                st::gear_mark_keeper(gear_, 1);
            } else {
                st::gear_mark_guardian(gear_, 1);
            }
        }
        if (out_.gates_changed) {
            gates_ = out_.gates;
            rebuild_collision();
        }
        if (out_.respawn) {
            // she wakes at the last lamp: placed (the body's step kept: the strike's kindle order and the fight's
            // step stamps read it), the breath ended, the strike put away, Lokum beside her
            const std::uint32_t keep_step = body_.step;
            st::BreathEvents ended;
            st::end_breath(breath_, body_, strike_, feel_.strike, st::BreathEnd::Placed, body_.step, ended);
            st::place_body(body_, out_.respawn_feet, bt_, col_);
            body_.step = keep_step;
            st::combat_interrupt_strike(strike_);
            if (lokum_on_) st::place_lokum(lokum_, lokum_world_, st::Vec2{out_.respawn_feet.x - 2.0f, out_.respawn_feet.y});
        }
        engaged_ = out_.engaged;
        // the stand-in's air dash comes back on a landing or a bounce
        if (st::body_grounded(body_)) air_dashes_ = 0;
        for (std::int32_t i = 0; i < bev.count; ++i) {
            const st::BodyEvent& e = bev.items[static_cast<std::size_t>(i)];
            if (e.kind == st::BodyEventKind::Landed ||
                (e.kind == st::BodyEventKind::TookOff && e.detail == static_cast<std::uint8_t>(st::TakeoffKind::Launch))) {
                air_dashes_ = 0;
            }
        }
    }
    st::FeedbackOut fo;
    st::FeedbackStepInput fin;
    st::feedback_end_step(fb_, st::combat_feedback_numbers(feel_.feedback, data_, engaged_), fb_options_, fin, fo);
    ++steps_;
}

void CombatSandbox::append_trace_line(std::string& out) const {
    st::append_int(out, static_cast<std::int64_t>(steps_));
    out += frozen_ ? " F " : " . ";
    out += st::body_phase_name(body_.phase);
    out += " x ";
    st::append_num(out, static_cast<double>(body_.pos.x), 4);
    out += " y ";
    st::append_num(out, static_cast<double>(body_.pos.y), 4);
    out += " v ";
    st::append_num(out, static_cast<double>(body_.vel.x), 3);
    out += ',';
    st::append_num(out, static_cast<double>(body_.vel.y), 3);
    out += " | strike ";
    out += st::strike_phase_name(strike_.phase);
    out += ':';
    st::append_int(out, strike_.phase_steps);
    out += " | ";
    st::append_combat_trace(out, world_, her_, out_);
    if (lokum_on_) {
        out += " | lokum ";
        st::append_lokum_trace(out, lokum_, lokum_out_);
    }
    out += '\n';
}

std::uint64_t CombatSandbox::digest() const {
    std::uint64_t h = 14695981039346656037ull;
    h = sandbox_detail::mix(h, st::body_digest(body_));
    h = sandbox_detail::mix(h, st::strike_digest(strike_, sw_));
    h = sandbox_detail::mix(h, st::breath_digest(breath_));
    h = sandbox_detail::mix(h, st::feedback_digest(fb_));
    h = sandbox_detail::mix(h, st::combat_digest(world_, her_));
    h = sandbox_detail::mix(h, lokum_on_ ? st::lokum_digest(lokum_) : 0u);
    h = sandbox_detail::mix(h, st::gear_digest(gear_));
    h = sandbox_detail::mix(h, static_cast<std::uint64_t>(steps_));
    h = sandbox_detail::mix(h, static_cast<std::uint64_t>(static_cast<std::uint32_t>(dash_left_)) |
                                   (static_cast<std::uint64_t>(static_cast<std::uint32_t>(dash_cooldown_left_)) << 16u) |
                                   (static_cast<std::uint64_t>(static_cast<std::uint32_t>(air_dashes_)) << 32u) |
                                   (static_cast<std::uint64_t>(dash_dir_ < 0 ? 1u : 0u) << 48u));
    return h;
}

// =============================================================================================
// Scripts
// =============================================================================================

namespace sandbox_detail {

bool keys_of(std::string_view w, SandboxKeys& k, bool& jump, bool& strike, bool& dash, bool& wave, bool& lokum, bool& cap) {
    k = SandboxKeys{};
    jump = strike = dash = wave = lokum = cap = false;
    if (w == "-") return true;
    for (const char c : w) {
        switch (c) {
            case 'l': k.move -= 1.0f; break;
            case 'r': k.move += 1.0f; break;
            case 'U': k.up = true; break;
            case 'D': k.down = true; break;
            case 'J': jump = true; break;
            case 'j': k.jump_held = true; break;
            case 'X': strike = true; break;
            case 'S': dash = true; break;
            case 'F': k.focus_held = true; break;
            case 'R': wave = true; break;
            case 'Q': lokum = true; break;
            case 'C': cap = true; break;
            default: return false;
        }
    }
    return true;
}

// The value of an expect's subject: a number (is_num) or a name.
bool subject_value(const CombatSandbox& sb, std::string_view what, double& value, std::string& name, bool& is_num) {
    is_num = true;
    const st::LaleCombat& her = sb.her();
    const st::CombatWorld& w = sb.world();
    std::int32_t index = -1;
    std::string_view base = what;
    const std::size_t colon = what.find(':');
    if (colon != std::string_view::npos) {
        base = what.substr(0, colon);
        if (!st::parse_int32(what.substr(colon + 1), index)) return false;
    }
    if (base == "flames") { value = her.flames; return true; }
    if (base == "energy") { value = static_cast<double>(her.energy); return true; }
    if (base == "sparks") { value = sb.gear().wallet.sparks; return true; }
    if (base == "cores") { value = sb.gear().wallet.cores; return true; }
    if (base == "x") { value = static_cast<double>(sb.body().pos.x); return true; }
    if (base == "y") { value = static_cast<double>(sb.body().pos.y); return true; }
    if (base == "vx") { value = static_cast<double>(sb.body().vel.x); return true; }
    if (base == "vy") { value = static_cast<double>(sb.body().vel.y); return true; }
    if (base == "act") { is_num = false; name = std::string(st::her_act_name(her.act)); return true; }
    if (base == "move") { is_num = false; name = std::string(st::strike_move_name(her.move)); return true; }
    if (base == "foes_alive") {
        std::int32_t n = 0;
        for (std::int32_t i = 0; i < w.foe_count; ++i) {
            if (st::foe_alive(w.foes[static_cast<std::size_t>(i)])) ++n;
        }
        value = n;
        return true;
    }
    if (base == "foe_health" || base == "foe_mode") {
        if (index < 0 || index >= w.foe_count) return false;
        const st::Foe& f = w.foes[static_cast<std::size_t>(index)];
        if (base == "foe_health") {
            value = static_cast<double>(f.health);
        } else {
            is_num = false;
            name = std::string(st::foe_mode_name(f.mode));
        }
        return true;
    }
    if (base == "keeper_health") { value = static_cast<double>(w.keeper.health); return true; }
    if (base == "keeper_stage") { is_num = false; name = std::string(st::keeper_stage_name(w.keeper.stage)); return true; }
    if (base == "lokum_x") { value = static_cast<double>(sb.lokum().feet.x); return true; }
    if (base == "lokum_mode") { is_num = false; name = std::string(st::lokum_mode_name(sb.lokum().mode)); return true; }
    if (base == "max_flames") { value = sb.mods().max_flames; return true; }
    if (base == "staff_damage") { value = static_cast<double>(sb.mods().staff_damage); return true; }
    if (base == "strike_speed") { value = static_cast<double>(sb.mods().strike_speed); return true; }
    if (base == "invulnerable") { value = sb.her().invulnerable_left > 0 ? 1.0 : 0.0; return true; }
    if (base == "frozen") { value = sb.last_frozen() ? 1.0 : 0.0; return true; }
    if (base == "foe_x" || base == "foe_y" || base == "foe_armour") {
        if (index < 0 || index >= w.foe_count) return false;
        const st::Foe& f = w.foes[static_cast<std::size_t>(index)];
        value = base == "foe_x" ? static_cast<double>(f.pos.x) : (base == "foe_y" ? static_cast<double>(f.pos.y) : (f.armour ? 1.0 : 0.0));
        return true;
    }
    if (base == "projectiles") {
        std::int32_t n = 0;
        for (const st::Projectile& p : w.projectiles) {
            if (p.live) ++n;
        }
        value = n;
        return true;
    }
    if (base == "sparks_live") {
        std::int32_t n = 0;
        for (const st::Spark& s : w.sparks) {
            if (s.live) ++n;
        }
        value = n;
        return true;
    }
    if (base == "combo") { value = her.combo; return true; }
    if (base == "checkpoint") { value = her.checkpoint_lamp; return true; }
    if (base == "pole_lit") { value = sb.strike().pole.lit ? 1.0 : 0.0; return true; }
    if (base == "pole_hour") { value = sb.strike().pole.hour_min; return true; }
    if (base == "dashing") { value = sb.dashing() ? 1.0 : 0.0; return true; }
    if (base == "slow") { value = w.slow_left; return true; }
    if (base == "air_jumps") { value = sb.body().air_jumps_left; return true; }
    if (base == "lamp_lit") {
        if (index < 0 || static_cast<std::size_t>(index) >= sb.strike_world().lamps.size()) return false;
        value = sb.strike_world().lamps[static_cast<std::size_t>(index)].lit ? 1.0 : 0.0;
        return true;
    }
    return false;
}

}  // namespace sandbox_detail

bool run_sandbox_script(std::string_view script, const SandboxOptions& options, SandboxResult& out) {
    out = SandboxResult{};
    CombatSandbox sb;
    if (!options.data_dir.empty()) {
        std::string why;
        if (!sb.load_data(options.data_dir, why)) out.text += "data: " + why + "(compiled defaults kept for those)\n";
    }
    std::vector<std::string_view> lines;
    st::split(script, '\n', lines);
    std::vector<std::string_view> w;
    auto fail = [&out](std::size_t line, std::string_view why) {
        if (out.ok) out.error = st::cat({"line ", st::fmt_int(static_cast<std::int64_t>(line + 1)), ": ", why});
        out.ok = false;
    };
    for (std::size_t li = 0; li < lines.size() && out.ok; ++li) {
        std::string_view line = lines[li];
        const std::size_t hash = line.find('#');
        if (hash != std::string_view::npos) line = line.substr(0, hash);
        sandbox_detail::words_of(line, w);
        if (w.empty()) continue;
        const std::string_view cmd = w[0];
        const bool setup = cmd != "run" && cmd != "mark" && cmd != "expect" && cmd != "energy" && cmd != "flames";
        if (setup && sb.begun()) {
            fail(li, "setup after the first run");
            break;
        }
        float a = 0.0f;
        float b = 0.0f;
        float c = 0.0f;
        float d = 0.0f;
        std::int32_t n = 0;
        std::int32_t hour = -1;
        if (cmd == "seed" && w.size() == 2 && sandbox_detail::int32(w[1], n)) {
            sb.set_seed(static_cast<std::uint64_t>(n));
        } else if (cmd == "arena" && w.size() == 3 && sandbox_detail::num(w[1], a) && sandbox_detail::num(w[2], b)) {
            sb.set_arena(a, b);
        } else if (cmd == "ledge" && w.size() == 4 && sandbox_detail::num(w[1], a) && sandbox_detail::num(w[2], b) &&
                   sandbox_detail::num(w[3], c)) {
            sb.add_ledge(a, b, c);
        } else if (cmd == "block" && w.size() == 5 && sandbox_detail::num(w[1], a) && sandbox_detail::num(w[2], b) &&
                   sandbox_detail::num(w[3], c) && sandbox_detail::num(w[4], d)) {
            sb.add_block(a, b, c, d);
        } else if (cmd == "start" && w.size() == 2 && sandbox_detail::num(w[1], a)) {
            sb.set_start(a);
        } else if (cmd == "lamp" && (w.size() == 2 || (w.size() == 4 && w[2] == "lit")) && sandbox_detail::num(w[1], a)) {
            const bool lit = w.size() == 4;
            if (lit && !st::parse_hour_min(w[3], hour)) {
                fail(li, "lamp: bad hour (HH:MM)");
                break;
            }
            sb.add_lamp(a, lit, hour);
        } else if (cmd == "bollard" && w.size() == 2 && sandbox_detail::num(w[1], a)) {
            sb.add_bollard(a);
        } else if (cmd == "pole" && w.size() >= 2) {
            if (w[1] == "capped" && w.size() == 2) {
                sb.set_pole(false, -1);
            } else if (w[1] == "lit" && w.size() == 3 && st::parse_hour_min(w[2], hour)) {
                sb.set_pole(true, hour);
            } else {
                fail(li, "pole lit <HH:MM> | pole capped");
                break;
            }
        } else if (cmd == "foe" && w.size() >= 4 && sandbox_detail::num(w[2], a) && sandbox_detail::num(w[3], b)) {
            st::FoeSpawn s;
            if (!st::foe_kind_from_key(w[1], s.kind)) {
                fail(li, "foe: moth, beetle or crow");
                break;
            }
            s.id = st::cat({std::string(w[1]), "_", st::fmt_int(static_cast<std::int64_t>(li + 1))});
            s.home = st::Vec2{a, b};
            for (std::size_t k = 4; k < w.size() && out.ok; ++k) {
                if (w[k] == "elder") {
                    s.elder = true;
                } else if (w[k] == "fragment") {
                    s.fragment = true;
                } else if (w[k] == "hour" && k + 1 < w.size() && st::parse_hour_min(w[k + 1], s.hour_min)) {
                    ++k;
                } else if (w[k] == "pair" && k + 1 < w.size() && sandbox_detail::int32(w[k + 1], s.pair)) {
                    ++k;
                } else if (w[k] == "health" && k + 1 < w.size() && sandbox_detail::num(w[k + 1], s.health)) {
                    ++k;
                } else {
                    fail(li, st::cat({"foe: unknown option '", w[k], "'"}));
                }
            }
            sb.add_foe(s);
        } else if ((cmd == "crate" || cmd == "niche" || cmd == "cracked") && w.size() == 2 && sandbox_detail::num(w[1], a)) {
            st::BreakableSpawn s;
            s.kind = cmd == "crate" ? st::BreakableKind::Crate : (cmd == "niche" ? st::BreakableKind::Niche : st::BreakableKind::CrackedFloor);
            s.id = st::cat({std::string(cmd), "_", st::fmt_int(static_cast<std::int64_t>(li + 1))});
            s.at = st::Vec2{a, 0.0f};
            sb.add_breakable(s);
        } else if (cmd == "hazard" && w.size() == 4 && sandbox_detail::num(w[1], a) && sandbox_detail::num(w[2], b) &&
                   sandbox_detail::num(w[3], c)) {
            st::HazardSpawn s;
            s.id = st::cat({"hazard_", st::fmt_int(static_cast<std::int64_t>(li + 1))});
            s.box = st::make_box(a, 0.0f, b, c);
            sb.add_hazard(s);
        } else if (cmd == "bulb" && w.size() == 3 && sandbox_detail::num(w[1], a) && sandbox_detail::num(w[2], b)) {
            st::BulbSpawn s;
            s.id = st::cat({"bulb_", st::fmt_int(static_cast<std::int64_t>(li + 1))});
            s.at = st::Vec2{a, b};
            sb.add_bulb(s);
        } else if (cmd == "keeper" && w.size() == 5 && sandbox_detail::num(w[2], a) && sandbox_detail::num(w[3], b) &&
                   sandbox_detail::num(w[4], c)) {
            if (!sb.set_keeper(w[1], a, b, c)) {
                fail(li, st::cat({"keeper: no keeper or guardian '", w[1], "' in the data"}));
                break;
            }
        } else if (cmd == "lokum" && (w.size() == 2 || (w.size() == 4 && w[2] == "candle")) && sandbox_detail::num(w[1], a)) {
            const bool lit = w.size() == 4;
            if (lit && !st::parse_hour_min(w[3], hour)) {
                fail(li, "lokum: bad candle hour");
                break;
            }
            sb.add_lokum(a, lit, hour);
        } else if (cmd == "plate" && w.size() == 4 && sandbox_detail::num(w[2], a) && sandbox_detail::num(w[3], b)) {
            sb.add_plate(w[1], a, b);
        } else if (cmd == "gear" && w.size() == 7 && w[1] == "staff" && w[3] == "vessel" && w[5] == "shell") {
            std::int32_t s1 = 1;
            std::int32_t s2 = 1;
            std::int32_t s3 = 1;
            if (!sandbox_detail::int32(w[2], s1) || !sandbox_detail::int32(w[4], s2) || !sandbox_detail::int32(w[6], s3)) {
                fail(li, "gear staff <n> vessel <n> shell <n>");
                break;
            }
            sb.set_gear_levels(s1, s2, s3);
        } else if (cmd == "charm" && w.size() >= 2) {
            for (std::size_t k = 1; k < w.size(); ++k) {
                if (!sb.wear_charm(w[k])) fail(li, st::cat({"charm: unknown key or slots full: '", w[k], "'"}));
            }
        } else if (cmd == "ability" && w.size() >= 2) {
            for (std::size_t k = 1; k < w.size(); ++k) {
                if (!sb.grant_ability(w[k])) fail(li, st::cat({"ability: unknown key '", w[k], "'"}));
            }
        } else if (cmd == "energy" && w.size() == 2 && sandbox_detail::num(w[1], a)) {
            sb.set_energy(a);
        } else if (cmd == "flames" && w.size() == 2 && sandbox_detail::int32(w[1], n)) {
            sb.set_flames(n);
        } else if (cmd == "run" && w.size() == 3 && sandbox_detail::int32(w[1], n) && n >= 0) {
            SandboxKeys k;
            bool jump = false;
            bool strike = false;
            bool dash = false;
            bool wave = false;
            bool lokum = false;
            bool cap = false;
            if (!sandbox_detail::keys_of(w[2], k, jump, strike, dash, wave, lokum, cap)) {
                fail(li, "run: unknown key letter");
                break;
            }
            for (std::int32_t i = 0; i < n; ++i) {
                SandboxKeys s = k;
                s.jump_pressed = jump && i == 0;
                s.jump_held = k.jump_held || jump;
                s.strike_pressed = strike && i == 0;
                s.dash_pressed = dash && i == 0;
                s.wave_pressed = wave && i == 0;
                s.lokum_pressed = lokum && i == 0;
                s.cap_pressed = cap && i == 0;
                s.cap_held = cap;
                sb.step(s);
                if (options.trace) sb.append_trace_line(out.text);
            }
        } else if (cmd == "mark" && w.size() == 2) {
            if (!sb.begun()) sb.begin();
            out.text += st::cat({"mark ", w[1], " ", digest_hex(sb.digest()), "\n"});
        } else if (cmd == "expect" && w.size() == 4) {
            if (!sb.begun()) sb.begin();
            double value = 0.0;
            std::string name;
            bool is_num = true;
            if (!sandbox_detail::subject_value(sb, w[1], value, name, is_num)) {
                fail(li, st::cat({"expect: unknown subject '", w[1], "'"}));
                break;
            }
            bool held = false;
            std::string got;
            if (is_num) {
                double want = 0.0;
                if (!st::parse_double(w[3], want)) {
                    fail(li, "expect: the value must be a number");
                    break;
                }
                held = sandbox_detail::compare_num(value, w[2], want);
                got = st::fmt_num(value, 4);
            } else {
                held = (w[2] == "==" && name == w[3]) || (w[2] == "!=" && name != w[3]);
                got = name;
            }
            ++out.expects;
            if (!held) ++out.expects_failed;
            out.text += st::cat({"expect ", held ? "ok " : "FAILED ", w[1], " ", w[2], " ", w[3], " (got ", got, ")\n"});
            if (!held && out.error.empty()) out.error = st::cat({"line ", st::fmt_int(static_cast<std::int64_t>(li + 1)), ": expect failed"});
        } else {
            fail(li, st::cat({"cannot read '", line, "'"}));
        }
    }
    if (!sb.begun()) sb.begin();
    out.digest = sb.digest();
    out.steps = sb.steps();
    if (out.expects_failed > 0) out.ok = false;
    out.text += st::cat({"steps ", st::fmt_int(static_cast<std::int64_t>(out.steps)), "\n"});
    out.text += st::cat({"digest ", digest_hex(out.digest), "\n"});
    return out.ok;
}

}  // namespace stsandbox
