// st_feel.cpp - feel.json loader (see st_feel.h).
#include "st_feel.h"

#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "st_json.h"
#include "st_str.h"

namespace st {

// Named namespace (not anonymous): Unreal may compile core files in one unity blob.
namespace feel_detail {

struct FieldDesc {
    std::string_view key;
    FeelFieldKind kind;
    float lo;
    float hi;
    float FeelBody::*f;
    std::int32_t FeelBody::*i;
};

constexpr FieldDesc fd(std::string_view key, float lo, float hi, float FeelBody::*f) {
    return FieldDesc{key, FeelFieldKind::Float, lo, hi, f, nullptr};
}
constexpr FieldDesc id(std::string_view key, float lo, float hi, std::int32_t FeelBody::*i) {
    return FieldDesc{key, FeelFieldKind::Int, lo, hi, nullptr, i};
}

// Every FeelBody field, in the order of feel.json. Ranges are sanity bounds (a typo such as 36 for
// 3.6 is refused), not design limits.
constexpr FieldDesc body_fields[] = {
    fd("box_width", 0.05f, 2.0f, &FeelBody::box_width),
    fd("box_height", 0.2f, 4.0f, &FeelBody::box_height),
    fd("walk_speed", 0.0f, 20.0f, &FeelBody::walk_speed),
    fd("run_speed", 0.1f, 20.0f, &FeelBody::run_speed),
    fd("walk_stick_below", 0.0f, 1.0f, &FeelBody::walk_stick_below),
    fd("run_accel_time", 0.009f, 5.0f, &FeelBody::run_accel_time),
    id("stop_steps", 1.0f, 600.0f, &FeelBody::stop_steps),
    fd("stop_skid", 0.0f, 10.0f, &FeelBody::stop_skid),
    fd("turn_accel_bonus", 0.0f, 10.0f, &FeelBody::turn_accel_bonus),
    id("turn_skid_steps", 0.0f, 600.0f, &FeelBody::turn_skid_steps),
    fd("turn_skid_min_speed", 0.0f, 20.0f, &FeelBody::turn_skid_min_speed),
    fd("step_up", 0.0f, 1.0f, &FeelBody::step_up),
    fd("max_floor_slope_tan", 0.0f, 6.0f, &FeelBody::max_floor_slope_tan),
    fd("run_cap_link_bonus_early", 0.0f, 5.0f, &FeelBody::run_cap_link_bonus_early),
    fd("run_cap_link_bonus_late", 0.0f, 5.0f, &FeelBody::run_cap_link_bonus_late),
    fd("run_cap_bonus_max", 0.0f, 10.0f, &FeelBody::run_cap_bonus_max),
    fd("jump_apex_run", 0.05f, 5.0f, &FeelBody::jump_apex_run),
    id("jump_apex_steps", 6.0f, 600.0f, &FeelBody::jump_apex_steps),
    fd("jump_apex_stand", 0.05f, 5.0f, &FeelBody::jump_apex_stand),
    fd("standstill_assist_speed", 0.0f, 20.0f, &FeelBody::standstill_assist_speed),
    fd("standstill_stick_min", 0.0f, 1.0f, &FeelBody::standstill_stick_min),
    fd("fall_gravity", 0.5f, 200.0f, &FeelBody::fall_gravity),
    fd("terminal_speed", 0.5f, 100.0f, &FeelBody::terminal_speed),
    fd("min_jump_apex", 0.01f, 5.0f, &FeelBody::min_jump_apex),
    id("release_min_steps", 0.0f, 120.0f, &FeelBody::release_min_steps),
    fd("hang_gravity_mult", 0.05f, 2.0f, &FeelBody::hang_gravity_mult),
    fd("hang_speed", 0.0f, 10.0f, &FeelBody::hang_speed),
    fd("air_control", 0.0f, 2.0f, &FeelBody::air_control),
    fd("air_min_cap", 0.0f, 20.0f, &FeelBody::air_min_cap),
    id("max_air_jumps", 0.0f, 4.0f, &FeelBody::max_air_jumps),
    fd("double_jump_apex", 0.05f, 5.0f, &FeelBody::double_jump_apex),
    id("momentum_store_steps", 0.0f, 600.0f, &FeelBody::momentum_store_steps),
    fd("jump_near_ground", 0.0f, 2.0f, &FeelBody::jump_near_ground),
    id("coyote_steps", 0.0f, 600.0f, &FeelBody::coyote_steps),
    id("coyote_gravity_steps", 0.0f, 600.0f, &FeelBody::coyote_gravity_steps),
    fd("coyote_gravity_mult", 0.0f, 2.0f, &FeelBody::coyote_gravity_mult),
    id("jump_buffer_steps", 0.0f, 600.0f, &FeelBody::jump_buffer_steps),
    id("strike_buffer_steps", 0.0f, 600.0f, &FeelBody::strike_buffer_steps),
    fd("corner_correction", 0.0f, 1.0f, &FeelBody::corner_correction),
    id("ceiling_grace_steps", 0.0f, 600.0f, &FeelBody::ceiling_grace_steps),
    fd("ledge_pop", 0.0f, 0.5f, &FeelBody::ledge_pop),
    fd("mantle_reach_below", 0.0f, 2.0f, &FeelBody::mantle_reach_below),
    fd("mantle_reach_side", 0.0f, 1.0f, &FeelBody::mantle_reach_side),
    fd("mantle_stick_min", 0.0f, 1.0f, &FeelBody::mantle_stick_min),
    id("mantle_steps", 2.0f, 600.0f, &FeelBody::mantle_steps),
    id("mantle_cancel_steps", 1.0f, 600.0f, &FeelBody::mantle_cancel_steps),
    fd("hard_landing_speed", 0.0f, 100.0f, &FeelBody::hard_landing_speed),
    fd("hard_landing_drop", 0.0f, 100.0f, &FeelBody::hard_landing_drop),
    id("light_recovery_steps", 0.0f, 600.0f, &FeelBody::light_recovery_steps),
    id("hard_recovery_steps", 0.0f, 600.0f, &FeelBody::hard_recovery_steps),
    fd("roll_min_ground_speed", 0.0f, 20.0f, &FeelBody::roll_min_ground_speed),
    fd("roll_stick_min", 0.0f, 1.0f, &FeelBody::roll_stick_min),
    id("roll_steps", 1.0f, 600.0f, &FeelBody::roll_steps),
    id("roll_cancel_steps", 0.0f, 600.0f, &FeelBody::roll_cancel_steps),
    fd("roll_speed_keep", 0.0f, 2.0f, &FeelBody::roll_speed_keep),
    fd("pelvis_drop_min", 0.0f, 1.0f, &FeelBody::pelvis_drop_min),
    fd("pelvis_drop_max", 0.0f, 1.0f, &FeelBody::pelvis_drop_max),
    id("held_down_steps", 0.0f, 600.0f, &FeelBody::held_down_steps),
    id("void_cut_steps", 1.0f, 60.0f, &FeelBody::void_cut_steps),
    fd("void_drop_depth", 0.0f, 1000.0f, &FeelBody::void_drop_depth),
    id("safe_foothold_steps", 1.0f, 600.0f, &FeelBody::safe_foothold_steps),
    fd("foothold_setback", 0.0f, 10.0f, &FeelBody::foothold_setback),
    fd("footstep_walk_stride", 0.05f, 10.0f, &FeelBody::footstep_walk_stride),
    fd("footstep_run_stride", 0.05f, 10.0f, &FeelBody::footstep_run_stride),
    id("dash_steps", 1.0f, 120.0f, &FeelBody::dash_steps),
    fd("dash_speed", 0.0f, 60.0f, &FeelBody::dash_speed),
    id("dash_cooldown_steps", 0.0f, 600.0f, &FeelBody::dash_cooldown_steps),
    id("max_air_dashes", 0.0f, 4.0f, &FeelBody::max_air_dashes),
    id("dash_buffer_steps", 0.0f, 600.0f, &FeelBody::dash_buffer_steps),
};

constexpr std::size_t body_field_count = sizeof(body_fields) / sizeof(body_fields[0]);

std::int32_t find_field(std::string_view key) {
    for (std::size_t i = 0; i < body_field_count; ++i) {
        if (body_fields[i].key == key) return static_cast<std::int32_t>(i);
    }
    return -1;
}

// Applies the members of a "body" object onto b. Unknown keys, non-numbers and out-of-range values
// are errors. seen (optional) marks the fields that were present.
void apply_body(const json::Value& obj, FeelBody& b, json::Diag& diag, std::vector<std::uint8_t>* seen,
                std::string_view where) {
    if (!obj.is_object()) {
        diag.error(obj, cat({where, " must be an object"}));
        return;
    }
    for (std::size_t m = 0; m < obj.size(); ++m) {
        const json::Member& mem = obj.member(m);
        const std::int32_t fi = find_field(mem.key);
        if (fi < 0) {
            diag.error(mem.value, cat({where, ": unknown key '", mem.key, "'"}));
            continue;
        }
        if (!mem.value.is_number()) {
            diag.error(mem.value, cat({where, ".", mem.key, " must be a number"}));
            continue;
        }
        const double d = mem.value.as_double(0.0);
        const float v = static_cast<float>(d);
        if (!feel_body_set(b, static_cast<std::size_t>(fi), v)) {
            const FieldDesc& f = body_fields[static_cast<std::size_t>(fi)];
            std::string msg = cat({where, ".", mem.key, " = "});
            append_num(msg, d, 6);
            msg += " is outside ";
            append_num(msg, static_cast<double>(f.lo), 6);
            msg += " .. ";
            append_num(msg, static_cast<double>(f.hi), 6);
            if (f.kind == FeelFieldKind::Int) msg += " or not a whole number";
            diag.error(mem.value, msg);
            continue;
        }
        if (seen != nullptr) (*seen)[static_cast<std::size_t>(fi)] = 1;
    }
}

// Cross-field rules that a single range cannot express.
void check_body(const FeelBody& b, json::Diag& diag, const json::Value& at) {
    if (b.jump_apex_stand > b.jump_apex_run) diag.error(at, "body: jump_apex_stand must not exceed jump_apex_run");
    if (b.min_jump_apex >= b.jump_apex_stand) diag.error(at, "body: min_jump_apex must be below jump_apex_stand");
    if (b.walk_speed > b.run_speed) diag.error(at, "body: walk_speed must not exceed run_speed");
    if (b.coyote_gravity_steps > b.coyote_steps) diag.error(at, "body: coyote_gravity_steps must not exceed coyote_steps");
    if (b.mantle_cancel_steps > b.mantle_steps) diag.error(at, "body: mantle_cancel_steps must not exceed mantle_steps");
    if (b.roll_cancel_steps > b.roll_steps) diag.error(at, "body: roll_cancel_steps must not exceed roll_steps");
    if (b.pelvis_drop_min > b.pelvis_drop_max) diag.error(at, "body: pelvis_drop_min must not exceed pelvis_drop_max");
    if (b.release_min_steps >= b.jump_apex_steps) diag.error(at, "body: release_min_steps must be below jump_apex_steps");
}

// Applies preset `key` (one member of "presets") onto b. groups_used / set_by carry what earlier
// presets of the same combination did (one preset per group; no field set twice).
void apply_preset(const json::Value* presets, std::string_view key, FeelBody& b, std::vector<std::string>& groups_used,
                  std::vector<std::uint8_t>& set_by, json::Diag& diag, const json::Value& root) {
    const json::Value* p = (presets != nullptr && presets->is_object() && !key.empty()) ? presets->find(key) : nullptr;
    if (p == nullptr) {
        diag.error(root, cat({"unknown preset '", key, "'"}));
        return;
    }
    if (!p->is_object()) {
        diag.error(*p, "a preset must be an object");
        return;
    }
    for (std::size_t m = 0; m < p->size(); ++m) {
        const json::Member& mem = p->member(m);
        if (mem.key == "label" || mem.key == "about") continue;
        if (mem.key == "group") {
            if (!mem.value.is_string() || mem.value.as_string().empty()) {
                diag.error(mem.value, cat({"presets.", key, ".group must be a word"}));
                continue;
            }
            const std::string g(mem.value.as_string());
            for (const std::string& u : groups_used) {
                if (u == g) diag.error(mem.value, cat({"presets.", key, ": a second preset of group '", g, "' in one combination"}));
            }
            groups_used.push_back(g);
        } else if (mem.key == "body") {
            std::vector<std::uint8_t> seen(body_field_count, 0);
            apply_body(mem.value, b, diag, &seen, cat({"presets.", key, ".body"}));
            for (std::size_t i = 0; i < seen.size(); ++i) {
                if (seen[i] == 0) continue;
                if (set_by[i] != 0) {
                    diag.error(mem.value, cat({"presets.", key, ".body.", body_fields[i].key, " is also set by another preset of the combination"}));
                }
                set_by[i] = 1;
            }
        } else {
            diag.error(mem.value, cat({"presets.", key, ": unknown key '", mem.key, "'"}));
        }
    }
}

void copy_diag(const json::Diag& diag, FeelReport& report) {
    for (const std::string& e : diag.errors()) report.errors.push_back(e);
    for (const std::string& w : diag.warnings()) report.warnings.push_back(w);
}

}  // namespace feel_detail

// The "strike" section (FeelStrike; feel lab phase B, st_strike). Its own table so that it never
// touches the body's.
namespace feel_strike_detail {

struct StrikeFieldDesc {
    std::string_view key;
    FeelFieldKind kind;
    float lo;
    float hi;
    float FeelStrike::*f;
    std::int32_t FeelStrike::*i;
};

constexpr StrikeFieldDesc sf(std::string_view key, float lo, float hi, float FeelStrike::*f) {
    return StrikeFieldDesc{key, FeelFieldKind::Float, lo, hi, f, nullptr};
}
constexpr StrikeFieldDesc si(std::string_view key, float lo, float hi, std::int32_t FeelStrike::*i) {
    return StrikeFieldDesc{key, FeelFieldKind::Int, lo, hi, nullptr, i};
}

// In the order of feel.json. Ranges are sanity bounds, not design limits.
constexpr StrikeFieldDesc strike_fields[] = {
    si("sweep_startup_steps", 0.0f, 120.0f, &FeelStrike::sweep_startup_steps),
    si("sweep_active_steps", 1.0f, 120.0f, &FeelStrike::sweep_active_steps),
    si("sweep_recovery_steps", 0.0f, 240.0f, &FeelStrike::sweep_recovery_steps),
    si("sweep_rearm_steps", 0.0f, 240.0f, &FeelStrike::sweep_rearm_steps),
    sf("sweep_run_mult", 0.0f, 1.0f, &FeelStrike::sweep_run_mult),
    sf("shoulder_height", 0.0f, 3.0f, &FeelStrike::shoulder_height),
    sf("ground_radius", 0.1f, 5.0f, &FeelStrike::ground_radius),
    sf("ground_lo_deg", -90.0f, 90.0f, &FeelStrike::ground_lo_deg),
    sf("ground_hi_deg", -90.0f, 179.0f, &FeelStrike::ground_hi_deg),
    sf("air_radius", 0.1f, 5.0f, &FeelStrike::air_radius),
    sf("air_lo_deg", -179.0f, 90.0f, &FeelStrike::air_lo_deg),
    sf("air_hi_deg", -90.0f, 179.0f, &FeelStrike::air_hi_deg),
    sf("air_falling_centre_deg", -179.0f, 179.0f, &FeelStrike::air_falling_centre_deg),
    sf("ahead_bonus_deg", 0.0f, 90.0f, &FeelStrike::ahead_bonus_deg),
    sf("ahead_min_speed", 0.0f, 20.0f, &FeelStrike::ahead_min_speed),
    sf("overwrite_margin_deg", 0.0f, 90.0f, &FeelStrike::overwrite_margin_deg),
    sf("hitch_vy", 0.0f, 10.0f, &FeelStrike::hitch_vy),
    si("plant_startup_steps", 0.0f, 120.0f, &FeelStrike::plant_startup_steps),
    si("plant_seek_steps", 1.0f, 240.0f, &FeelStrike::plant_seek_steps),
    si("plant_latch_steps", 1.0f, 600.0f, &FeelStrike::plant_latch_steps),
    sf("plant_depth", 0.1f, 5.0f, &FeelStrike::plant_depth),
    sf("plant_half_width", 0.01f, 3.0f, &FeelStrike::plant_half_width),
    sf("plant_resolve_height", 0.01f, 1.0f, &FeelStrike::plant_resolve_height),
    sf("plant_apex_ordinary", 0.05f, 4.0f, &FeelStrike::plant_apex_ordinary),
    sf("plant_apex_perfect", 0.05f, 4.0f, &FeelStrike::plant_apex_perfect),
    sf("plant_vx_keep", 0.0f, 2.0f, &FeelStrike::plant_vx_keep),
    sf("plant_perfect_vx_add", 0.0f, 5.0f, &FeelStrike::plant_perfect_vx_add),
    sf("plant_perfect_vx_cap", 0.0f, 20.0f, &FeelStrike::plant_perfect_vx_cap),
    si("plant_perfect_steps", 0.0f, 120.0f, &FeelStrike::plant_perfect_steps),
    sf("spring_light_fall", 0.0f, 10.0f, &FeelStrike::spring_light_fall),
    sf("check_swing_margin", 0.0f, 3.0f, &FeelStrike::check_swing_margin),
    si("gather_steps", 0.0f, 240.0f, &FeelStrike::gather_steps),
    si("cap_steps", 0.0f, 120.0f, &FeelStrike::cap_steps),
    si("put_out_steps", 1.0f, 600.0f, &FeelStrike::put_out_steps),
    sf("put_out_range", 0.0f, 5.0f, &FeelStrike::put_out_range),
    sf("put_out_height", 0.0f, 10.0f, &FeelStrike::put_out_height),
    sf("standing_speed", 0.0f, 10.0f, &FeelStrike::standing_speed),
    sf("polish_min", 0.0f, 1.0f, &FeelStrike::polish_min),
    sf("window_clear", 0.0f, 10.0f, &FeelStrike::window_clear),
    si("glint_steps", 0.0f, 120.0f, &FeelStrike::glint_steps),
    sf("glint_lookahead", 0.0f, 5.0f, &FeelStrike::glint_lookahead),
    sf("swing_impulse", 0.0f, 20.0f, &FeelStrike::swing_impulse),
    sf("swing_frequency", 0.05f, 20.0f, &FeelStrike::swing_frequency),
    sf("swing_decay", 0.05f, 60.0f, &FeelStrike::swing_decay),
    sf("edge_strength", 0.0f, 1.0f, &FeelStrike::edge_strength),
    sf("plant_ordinary_strength", 0.0f, 1.0f, &FeelStrike::plant_ordinary_strength),
    sf("vault_min_speed", 0.0f, 20.0f, &FeelStrike::vault_min_speed),
    si("vault_plant_steps", 1.0f, 120.0f, &FeelStrike::vault_plant_steps),
    si("vault_pivot_steps", 1.0f, 240.0f, &FeelStrike::vault_pivot_steps),
    si("vault_vertical_step", 1.0f, 240.0f, &FeelStrike::vault_vertical_step),
    si("vault_perfect_steps", 0.0f, 120.0f, &FeelStrike::vault_perfect_steps),
    sf("vault_apex", 0.05f, 6.0f, &FeelStrike::vault_apex),
    sf("vault_apex_perfect", 0.05f, 6.0f, &FeelStrike::vault_apex_perfect),
    sf("vault_perfect_vx_add", 0.0f, 5.0f, &FeelStrike::vault_perfect_vx_add),
    sf("vault_headroom", 0.0f, 10.0f, &FeelStrike::vault_headroom),
    sf("vault_path_clear", 0.0f, 20.0f, &FeelStrike::vault_path_clear),
    sf("vault_living_clear", 0.0f, 10.0f, &FeelStrike::vault_living_clear),
    si("breath_step_steps", 0.0f, 600.0f, &FeelStrike::breath_step_steps),
    si("breath_roll_keep_steps", 0.0f, 600.0f, &FeelStrike::breath_roll_keep_steps),
    si("breath_answer_every", 1.0f, 64.0f, &FeelStrike::breath_answer_every),
    si("breath_return_steps", 0.0f, 600.0f, &FeelStrike::breath_return_steps),
    sf("ribbon_per_link", 0.0f, 5.0f, &FeelStrike::ribbon_per_link),
    sf("ribbon_max", 0.0f, 20.0f, &FeelStrike::ribbon_max),
};

constexpr std::size_t strike_field_count = sizeof(strike_fields) / sizeof(strike_fields[0]);

std::int32_t find_strike_field(std::string_view key) {
    for (std::size_t i = 0; i < strike_field_count; ++i) {
        if (strike_fields[i].key == key) return static_cast<std::int32_t>(i);
    }
    return -1;
}

// Applies the "strike" object onto s; warns for every missing key; checks the cross-field rules.
void apply_strike(const json::Value& obj, FeelStrike& s, json::Diag& diag) {
    if (!obj.is_object()) {
        diag.error(obj, "strike must be an object");
        return;
    }
    std::vector<std::uint8_t> seen(strike_field_count, 0);
    for (std::size_t m = 0; m < obj.size(); ++m) {
        const json::Member& mem = obj.member(m);
        if (mem.key == "about") continue;
        const std::int32_t fi = find_strike_field(mem.key);
        if (fi < 0) {
            diag.error(mem.value, cat({"strike: unknown key '", mem.key, "'"}));
            continue;
        }
        if (!mem.value.is_number()) {
            diag.error(mem.value, cat({"strike.", mem.key, " must be a number"}));
            continue;
        }
        const double d = mem.value.as_double(0.0);
        if (!feel_strike_set(s, static_cast<std::size_t>(fi), static_cast<float>(d))) {
            const StrikeFieldDesc& f = strike_fields[static_cast<std::size_t>(fi)];
            std::string msg = cat({"strike.", mem.key, " = "});
            append_num(msg, d, 6);
            msg += " is outside ";
            append_num(msg, static_cast<double>(f.lo), 6);
            msg += " .. ";
            append_num(msg, static_cast<double>(f.hi), 6);
            if (f.kind == FeelFieldKind::Int) msg += " or not a whole number";
            diag.error(mem.value, msg);
            continue;
        }
        seen[static_cast<std::size_t>(fi)] = 1;
    }
    for (std::size_t i = 0; i < strike_field_count; ++i) {
        if (seen[i] == 0) diag.warn(obj, cat({"strike.", strike_fields[i].key, " is missing (compiled default used)"}));
    }
    if (s.ground_lo_deg >= s.ground_hi_deg) diag.error(obj, "strike: ground_lo_deg must be below ground_hi_deg");
    if (s.air_lo_deg >= s.air_hi_deg) diag.error(obj, "strike: air_lo_deg must be below air_hi_deg");
    if (s.sweep_rearm_steps > s.sweep_recovery_steps) diag.error(obj, "strike: sweep_rearm_steps must not exceed sweep_recovery_steps");
    if (s.plant_apex_perfect < s.plant_apex_ordinary) diag.error(obj, "strike: plant_apex_perfect must not be below plant_apex_ordinary");
    if (s.vault_apex_perfect < s.vault_apex) diag.error(obj, "strike: vault_apex_perfect must not be below vault_apex");
    if (s.vault_vertical_step > s.vault_pivot_steps) diag.error(obj, "strike: vault_vertical_step must not exceed vault_pivot_steps");
}

}  // namespace feel_strike_detail

std::size_t feel_strike_field_count() { return feel_strike_detail::strike_field_count; }

FeelFieldInfo feel_strike_field(std::size_t i) {
    if (i >= feel_strike_detail::strike_field_count) return FeelFieldInfo{std::string_view(), FeelFieldKind::Float, 0.0f, 0.0f};
    const feel_strike_detail::StrikeFieldDesc& f = feel_strike_detail::strike_fields[i];
    return FeelFieldInfo{f.key, f.kind, f.lo, f.hi};
}

float feel_strike_get(const FeelStrike& s, std::size_t i) {
    if (i >= feel_strike_detail::strike_field_count) return 0.0f;
    const feel_strike_detail::StrikeFieldDesc& f = feel_strike_detail::strike_fields[i];
    if (f.kind == FeelFieldKind::Int) return static_cast<float>(s.*(f.i));
    return s.*(f.f);
}

bool feel_strike_set(FeelStrike& s, std::size_t i, float v) {
    if (i >= feel_strike_detail::strike_field_count) return false;
    const feel_strike_detail::StrikeFieldDesc& f = feel_strike_detail::strike_fields[i];
    if (!std::isfinite(v) || v < f.lo || v > f.hi) return false;
    if (f.kind == FeelFieldKind::Int) {
        const float r = std::floor(v);
        if (r != v) return false;
        s.*(f.i) = static_cast<std::int32_t>(r);
    } else {
        s.*(f.f) = v;
    }
    return true;
}

bool feel_strike_equal(const FeelStrike& a, const FeelStrike& b) {
    for (std::size_t i = 0; i < feel_strike_detail::strike_field_count; ++i) {
        if (feel_strike_get(a, i) != feel_strike_get(b, i)) return false;
    }
    return true;
}

std::string feel_strike_diff(const FeelStrike& a, const FeelStrike& b) {
    std::string out;
    for (std::size_t i = 0; i < feel_strike_detail::strike_field_count; ++i) {
        const float va = feel_strike_get(a, i);
        const float vb = feel_strike_get(b, i);
        if (va == vb) continue;
        if (!out.empty()) out += ", ";
        out += feel_strike_detail::strike_fields[i].key;
        out += '=';
        append_num(out, static_cast<double>(va), 6);
        out += " vs ";
        append_num(out, static_cast<double>(vb), 6);
    }
    return out;
}

void append_feel_strike_lines(std::string& out, const FeelStrike& s) {
    for (std::size_t i = 0; i < feel_strike_detail::strike_field_count; ++i) {
        out += feel_strike_detail::strike_fields[i].key;
        out += ' ';
        append_num(out, static_cast<double>(feel_strike_get(s, i)), 4);
        out += '\n';
    }
}

// The "feedback" section (FeelFeedback; feel lab phase B, st_feedback): its scalars in their own table
// and the patterns of ACTION 6.1. Its own namespace so that it never touches the body's or the strike's.
namespace feel_feedback_detail {

struct FbFieldDesc {
    std::string_view key;
    FeelFieldKind kind;
    float lo;
    float hi;
    float FeelFeedback::*f;
    std::int32_t FeelFeedback::*i;
};

constexpr FbFieldDesc ff(std::string_view key, float lo, float hi, float FeelFeedback::*f) {
    return FbFieldDesc{key, FeelFieldKind::Float, lo, hi, f, nullptr};
}
constexpr FbFieldDesc fi(std::string_view key, float lo, float hi, std::int32_t FeelFeedback::*i) {
    return FbFieldDesc{key, FeelFieldKind::Int, lo, hi, nullptr, i};
}

// Every FeelFeedback scalar, in the order of feel.json "feedback". Ranges are sanity bounds.
constexpr FbFieldDesc feedback_fields[] = {
    ff("level_floor", 0.0f, 0.9f, &FeelFeedback::level_floor),
    fi("pulse_floor_low_ms", 0.0f, 500.0f, &FeelFeedback::pulse_floor_low_ms),
    fi("pulse_floor_high_ms", 0.0f, 500.0f, &FeelFeedback::pulse_floor_high_ms),
    ff("duck_level", 0.0f, 1.0f, &FeelFeedback::duck_level),
    fi("duck_steps", 0.0f, 600.0f, &FeelFeedback::duck_steps),
    fi("silence_steps", 0.0f, 600.0f, &FeelFeedback::silence_steps),
    fi("link_bonus_from", 1.0f, 100.0f, &FeelFeedback::link_bonus_from),
    ff("link_bonus_high", 0.0f, 0.5f, &FeelFeedback::link_bonus_high),
    ff("link_bonus_low", 0.0f, 0.5f, &FeelFeedback::link_bonus_low),
    ff("link_bonus_high_cap", 0.0f, 0.5f, &FeelFeedback::link_bonus_high_cap),
    ff("link_bonus_low_cap", 0.0f, 0.5f, &FeelFeedback::link_bonus_low_cap),
    ff("strength_weight", 0.0f, 1.0f, &FeelFeedback::strength_weight),
    ff("landing_min_speed", 0.0f, 100.0f, &FeelFeedback::landing_min_speed),
    ff("landing_k_from", 0.0f, 100.0f, &FeelFeedback::landing_k_from),
    ff("landing_k_span", 0.01f, 100.0f, &FeelFeedback::landing_k_span),
    ff("landing_low_base", 0.0f, 1.0f, &FeelFeedback::landing_low_base),
    ff("landing_low_gain", 0.0f, 1.0f, &FeelFeedback::landing_low_gain),
    ff("landing_hold_base", 0.0f, 600.0f, &FeelFeedback::landing_hold_base),
    ff("landing_hold_gain", 0.0f, 600.0f, &FeelFeedback::landing_hold_gain),
    fi("landing_release", 0.0f, 600.0f, &FeelFeedback::landing_release),
    ff("landing_high", 0.0f, 1.0f, &FeelFeedback::landing_high),
    fi("landing_high_hold", 0.0f, 600.0f, &FeelFeedback::landing_high_hold),
    fi("takeoff_rumble", 0.0f, 1.0f, &FeelFeedback::takeoff_rumble),
    ff("spring_landing_factor", 0.0f, 0.99f, &FeelFeedback::spring_landing_factor),
    fi("hitstop_dry_tock", 0.0f, 120.0f, &FeelFeedback::hitstop_dry_tock),
    fi("hitstop_iron", 0.0f, 120.0f, &FeelFeedback::hitstop_iron),
    fi("hitstop_refused", 0.0f, 120.0f, &FeelFeedback::hitstop_refused),
    fi("hitstop_flame_gives", 0.0f, 120.0f, &FeelFeedback::hitstop_flame_gives),
    fi("hitstop_pole_takes", 0.0f, 120.0f, &FeelFeedback::hitstop_pole_takes),
    fi("hitstop_bell", 0.0f, 120.0f, &FeelFeedback::hitstop_bell),
    fi("hitstop_plant_ordinary", 0.0f, 120.0f, &FeelFeedback::hitstop_plant_ordinary),
    fi("hitstop_plant_perfect", 0.0f, 120.0f, &FeelFeedback::hitstop_plant_perfect),
    fi("hitstop_vault_plant", 0.0f, 120.0f, &FeelFeedback::hitstop_vault_plant),
    fi("hitstop_hook_catch", 0.0f, 120.0f, &FeelFeedback::hitstop_hook_catch),
    fi("hitstop_socket_release", 0.0f, 120.0f, &FeelFeedback::hitstop_socket_release),
    fi("hitstop_perfect_hold_release", 0.0f, 120.0f, &FeelFeedback::hitstop_perfect_hold_release),
    fi("hitstop_min", 2.0f, 120.0f, &FeelFeedback::hitstop_min),
    fi("hitstop_repeat_window", 0.0f, 600.0f, &FeelFeedback::hitstop_repeat_window),
    fi("hitstop_many_window", 0.0f, 600.0f, &FeelFeedback::hitstop_many_window),
    fi("hitstop_many_count", 2.0f, static_cast<float>(feel_hitstop_many_count_max), &FeelFeedback::hitstop_many_count),
    fi("hitstop_cap", 0.0f, 120.0f, &FeelFeedback::hitstop_cap),
    fi("hitstop_cap_window", 1.0f, 600.0f, &FeelFeedback::hitstop_cap_window),
    ff("shiver_amplitude", 0.0f, 0.1f, &FeelFeedback::shiver_amplitude),
    ff("kick_plant", 0.0f, 0.5f, &FeelFeedback::kick_plant),
    ff("kick_sweep", 0.0f, 0.5f, &FeelFeedback::kick_sweep),
    ff("kick_vault_release", 0.0f, 0.5f, &FeelFeedback::kick_vault_release),
    ff("kick_hard_landing", 0.0f, 0.5f, &FeelFeedback::kick_hard_landing),
    fi("kick_steps", 1.0f, 600.0f, &FeelFeedback::kick_steps),
    ff("kick_cap", 0.0f, 0.5f, &FeelFeedback::kick_cap),
    ff("trauma_bell", 0.0f, 1.0f, &FeelFeedback::trauma_bell),
    ff("trauma_peak", 0.0f, 1.0f, &FeelFeedback::trauma_peak),
    ff("trauma_decay", 0.0f, 100.0f, &FeelFeedback::trauma_decay),
    ff("shake_max_offset", 0.0f, 0.5f, &FeelFeedback::shake_max_offset),
    ff("shake_max_roll_deg", 0.0f, 10.0f, &FeelFeedback::shake_max_roll_deg),
    ff("shake_noise_hz", 0.1f, 120.0f, &FeelFeedback::shake_noise_hz),
    fi("sub_bass_min_ms", 0.0f, 2000.0f, &FeelFeedback::sub_bass_min_ms),
    fi("sub_bass_max_ms", 0.0f, 2000.0f, &FeelFeedback::sub_bass_max_ms),
    ff("sub_bass_hz_light", 1.0f, 1000.0f, &FeelFeedback::sub_bass_hz_light),
    ff("sub_bass_hz_heavy", 1.0f, 1000.0f, &FeelFeedback::sub_bass_hz_heavy),
    fi("flash_frames", 0.0f, 60.0f, &FeelFeedback::flash_frames),
};

constexpr std::size_t feedback_field_count = sizeof(feedback_fields) / sizeof(feedback_fields[0]);

// The JSON key of every RumblePatternId, in enum order.
constexpr std::string_view pattern_keys[rumble_pattern_count] = {
    "cap", "takeoff", "roll", "flame_gives", "pole_takes_copy", "pole_takes_from_younger", "dry_tock",
    "refused", "iron", "plant_ordinary", "plant_perfect", "vault_plant", "vault_tick", "vault_perfect_release",
    "bell", "karalti_wrong_hour", "karalti_lift", "karalti_reach", "karalti_closes", "socket_plant",
    "socket_hood_open", "perfect_hold_click", "socket_release", "action_peak", "exhale",
};

std::int32_t find_feedback_field(std::string_view key) {
    for (std::size_t i = 0; i < feedback_field_count; ++i) {
        if (feedback_fields[i].key == key) return static_cast<std::int32_t>(i);
    }
    return -1;
}

std::int32_t find_pattern(std::string_view key) {
    for (std::size_t i = 0; i < rumble_pattern_count; ++i) {
        if (pattern_keys[i] == key) return static_cast<std::int32_t>(i);
    }
    return -1;
}

RumblePiece piece(FeedbackMotor m, std::int32_t start, float peak, std::int32_t attack, std::int32_t hold,
                  std::int32_t release) {
    RumblePiece p;
    p.motor = m;
    p.start = start;
    p.peak = peak;
    p.attack = attack;
    p.hold = hold;
    p.release = release;
    return p;
}

// "H peak hold [release]" and "L ..." of ACTION 6.1 (no attack), and a low swell (an attack).
RumblePiece hi(std::int32_t start, float peak, std::int32_t hold, std::int32_t release = 0) {
    return piece(FeedbackMotor::High, start, peak, 0, hold, release);
}
RumblePiece lo(std::int32_t start, float peak, std::int32_t hold, std::int32_t release = 0) {
    return piece(FeedbackMotor::Low, start, peak, 0, hold, release);
}
RumblePiece lo_swell(std::int32_t start, float peak, std::int32_t attack, std::int32_t hold, std::int32_t release) {
    return piece(FeedbackMotor::Low, start, peak, attack, hold, release);
}

using PatternTable = std::array<RumblePattern, rumble_pattern_count>;

void set1(PatternTable& t, RumblePatternId id, std::int32_t cls, const RumblePiece& a) {
    RumblePattern& p = t[static_cast<std::size_t>(id)];
    p.rumble_class = cls;
    p.piece_count = 1;
    p.pieces[0] = a;
}

void set2(PatternTable& t, RumblePatternId id, std::int32_t cls, const RumblePiece& a, const RumblePiece& b) {
    RumblePattern& p = t[static_cast<std::size_t>(id)];
    p.rumble_class = cls;
    p.piece_count = 2;
    p.pieces[0] = a;
    p.pieces[1] = b;
}

// Validates and reads one piece: ["L" | "H", start, peak, attack, hold, release].
bool read_piece(const json::Value& v, RumblePiece& out, json::Diag& diag, std::string_view where) {
    if (!v.is_array() || v.size() != 6) {
        diag.error(v, cat({where, ": a piece is [\"L\" or \"H\", start, peak, attack, hold, release]"}));
        return false;
    }
    const json::Value& m = v.at(0);
    if (!m.is_string() || (m.as_string() != "L" && m.as_string() != "H")) {
        diag.error(m, cat({where, ": the motor must be \"L\" or \"H\""}));
        return false;
    }
    const float limits[6] = {0.0f, 600.0f, 1.0f, 600.0f, 600.0f, 600.0f};
    float vals[6] = {0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f};
    for (std::size_t k = 1; k < 6; ++k) {
        const json::Value& e = v.at(k);
        if (!e.is_number()) {
            diag.error(e, cat({where, ": piece values must be numbers"}));
            return false;
        }
        const float x = static_cast<float>(e.as_double(0.0));
        if (!std::isfinite(x) || x < 0.0f || x > limits[k] || (k != 2 && std::floor(x) != x)) {
            diag.error(e, cat({where, ": a piece value is outside its range (steps: whole, 0..600; peak 0..1)"}));
            return false;
        }
        vals[k] = x;
    }
    out.motor = m.as_string() == "L" ? FeedbackMotor::Low : FeedbackMotor::High;
    out.start = static_cast<std::int32_t>(vals[1]);
    out.peak = vals[2];
    out.attack = static_cast<std::int32_t>(vals[3]);
    out.hold = static_cast<std::int32_t>(vals[4]);
    out.release = static_cast<std::int32_t>(vals[5]);
    return true;
}

// One pattern: {"class": 0..3, "pieces": [...]} (and an optional "about").
void read_pattern(const json::Value& v, std::string_view key, PatternTable& table, json::Diag& diag) {
    const std::string where = cat({"feedback.patterns.", key});
    const std::int32_t pi = find_pattern(key);
    if (pi < 0) {
        diag.error(v, cat({"feedback.patterns: unknown pattern '", key, "'"}));
        return;
    }
    if (!v.is_object()) {
        diag.error(v, cat({where, " must be an object {\"class\", \"pieces\"}"}));
        return;
    }
    RumblePattern p;
    bool ok = true;
    bool have_class = false;
    bool have_pieces = false;
    for (std::size_t q = 0; q < v.size(); ++q) {
        const json::Member& pm = v.member(q);
        if (pm.key == "class") {
            const double c = pm.value.is_number() ? pm.value.as_double(-1.0) : -1.0;
            if (c == 0.0 || c == 1.0 || c == 2.0 || c == 3.0) {
                p.rumble_class = static_cast<std::int32_t>(c);
                have_class = true;
            } else {
                diag.error(pm.value, cat({where, ".class must be 0, 1, 2 or 3"}));
                ok = false;
            }
        } else if (pm.key == "pieces") {
            if (!pm.value.is_array() || pm.value.size() > static_cast<std::size_t>(rumble_max_pieces)) {
                diag.error(pm.value, cat({where, ".pieces must be an array of at most 8 pieces"}));
                ok = false;
                continue;
            }
            p.piece_count = 0;
            for (std::size_t k = 0; k < pm.value.size(); ++k) {
                RumblePiece rp;
                if (!read_piece(pm.value.at(k), rp, diag, where)) {
                    ok = false;
                    continue;
                }
                p.pieces[static_cast<std::size_t>(p.piece_count)] = rp;
                ++p.piece_count;
            }
            have_pieces = true;
        } else if (pm.key != "about") {
            diag.error(pm.value, cat({where, ": unknown key '", pm.key, "'"}));
            ok = false;
        }
    }
    if (!have_class || !have_pieces) {
        diag.error(v, cat({where, " needs \"class\" and \"pieces\""}));
        ok = false;
    }
    if (ok) table[static_cast<std::size_t>(pi)] = p;
}

void apply_patterns(const json::Value& obj, FeelFeedback& f, json::Diag& diag) {
    if (!obj.is_object()) {
        diag.error(obj, "feedback.patterns must be an object");
        return;
    }
    std::vector<std::uint8_t> seen(rumble_pattern_count, 0);
    for (std::size_t m = 0; m < obj.size(); ++m) {
        const json::Member& mem = obj.member(m);
        read_pattern(mem.value, mem.key, f.patterns, diag);
        const std::int32_t pi = find_pattern(mem.key);
        if (pi >= 0) seen[static_cast<std::size_t>(pi)] = 1;
    }
    for (std::size_t i = 0; i < rumble_pattern_count; ++i) {
        if (seen[i] == 0) diag.warn(obj, cat({"feedback.patterns.", pattern_keys[i], " is missing (compiled default used)"}));
    }
}

// The top-level "feedback" object: scalars by the table, "patterns", "about".
void apply_feedback(const json::Value& obj, FeelFeedback& f, json::Diag& diag) {
    if (!obj.is_object()) {
        diag.error(obj, "feedback must be an object");
        return;
    }
    std::vector<std::uint8_t> seen(feedback_field_count, 0);
    bool have_patterns = false;
    for (std::size_t m = 0; m < obj.size(); ++m) {
        const json::Member& mem = obj.member(m);
        if (mem.key == "about") continue;
        if (mem.key == "patterns") {
            apply_patterns(mem.value, f, diag);
            have_patterns = true;
            continue;
        }
        const std::int32_t k = find_feedback_field(mem.key);
        if (k < 0) {
            diag.error(mem.value, cat({"feedback: unknown key '", mem.key, "'"}));
            continue;
        }
        if (!mem.value.is_number()) {
            diag.error(mem.value, cat({"feedback.", mem.key, " must be a number"}));
            continue;
        }
        const double d = mem.value.as_double(0.0);
        if (!feel_feedback_set(f, static_cast<std::size_t>(k), static_cast<float>(d))) {
            const FbFieldDesc& desc = feedback_fields[static_cast<std::size_t>(k)];
            std::string msg = cat({"feedback.", mem.key, " = "});
            append_num(msg, d, 6);
            msg += " is outside ";
            append_num(msg, static_cast<double>(desc.lo), 6);
            msg += " .. ";
            append_num(msg, static_cast<double>(desc.hi), 6);
            if (desc.kind == FeelFieldKind::Int) msg += " or not a whole number";
            diag.error(mem.value, msg);
            continue;
        }
        seen[static_cast<std::size_t>(k)] = 1;
    }
    for (std::size_t i = 0; i < seen.size(); ++i) {
        if (seen[i] == 0) diag.warn(obj, cat({"feedback.", feedback_fields[i].key, " is missing (compiled default used)"}));
    }
    if (!have_patterns) diag.warn(obj, "feedback.patterns is missing (compiled defaults used)");
}

// Is field i one of the hit-stop durations of ACTION 6.2 (A8.4 applies to it)?
bool is_hitstop_duration(std::string_view key) {
    return key.substr(0, 8) == "hitstop_" && key != "hitstop_min" && key != "hitstop_repeat_window" &&
           key != "hitstop_many_window" && key != "hitstop_many_count" && key != "hitstop_cap" &&
           key != "hitstop_cap_window";
}

// Cross-field rules. A8.4: every hit-stop is an even number of steps, 0 or at least hitstop_min.
void check_feedback(const FeelFeedback& f, json::Diag& diag, const json::Value& at) {
    for (std::size_t i = 0; i < feedback_field_count; ++i) {
        if (!is_hitstop_duration(feedback_fields[i].key)) continue;
        const std::int32_t v = f.*(feedback_fields[i].i);
        if (v != 0 && (v % 2 != 0 || v < f.hitstop_min)) {
            diag.error(at, cat({"feedback.", feedback_fields[i].key,
                                ": a hit-stop is an even number of steps, 0 or at least hitstop_min (A8.4)"}));
        }
    }
    if (f.hitstop_min % 2 != 0) diag.error(at, "feedback.hitstop_min must be even (A8.4)");
    if (f.hitstop_cap != 0 && f.hitstop_cap < f.hitstop_min) diag.error(at, "feedback.hitstop_cap must be 0 or at least hitstop_min");
    if (f.hitstop_cap > f.hitstop_cap_window) diag.error(at, "feedback.hitstop_cap must not exceed hitstop_cap_window");
    if (f.sub_bass_min_ms > f.sub_bass_max_ms) diag.error(at, "feedback.sub_bass_min_ms must not exceed sub_bass_max_ms");
}

bool piece_equal(const RumblePiece& a, const RumblePiece& b) {
    return a.motor == b.motor && a.start == b.start && a.peak == b.peak && a.attack == b.attack && a.hold == b.hold &&
           a.release == b.release;
}

bool pattern_equal(const RumblePattern& a, const RumblePattern& b) {
    if (a.rumble_class != b.rumble_class || a.piece_count != b.piece_count) return false;
    for (std::int32_t k = 0; k < a.piece_count && k < rumble_max_pieces; ++k) {
        if (!piece_equal(a.pieces[static_cast<std::size_t>(k)], b.pieces[static_cast<std::size_t>(k)])) return false;
    }
    return true;
}

void append_pattern(std::string& out, const RumblePattern& p) {
    out += "class ";
    append_num(out, static_cast<double>(p.rumble_class), 0);
    for (std::int32_t k = 0; k < p.piece_count && k < rumble_max_pieces; ++k) {
        const RumblePiece& q = p.pieces[static_cast<std::size_t>(k)];
        out += q.motor == FeedbackMotor::Low ? " [L " : " [H ";
        append_num(out, static_cast<double>(q.start), 0);
        out += ' ';
        append_num(out, static_cast<double>(q.peak), 4);
        out += ' ';
        append_num(out, static_cast<double>(q.attack), 0);
        out += ' ';
        append_num(out, static_cast<double>(q.hold), 0);
        out += ' ';
        append_num(out, static_cast<double>(q.release), 0);
        out += ']';
    }
}

}  // namespace feel_feedback_detail

// ACTION 6.1, row by row ("strength, hold steps, release steps"; a swell has an attack). The same
// envelopes as the phase 0 rumble page's items (Shell/Demo/st_rumble_page.cpp build_items).
std::array<RumblePattern, rumble_pattern_count> rumble_pattern_defaults() {
    using feel_feedback_detail::hi;
    using feel_feedback_detail::lo;
    using feel_feedback_detail::lo_swell;
    using feel_feedback_detail::set1;
    using feel_feedback_detail::set2;
    feel_feedback_detail::PatternTable t = {};
    set1(t, RumblePatternId::Cap, 1, hi(0, 0.15f, 4));
    set1(t, RumblePatternId::Takeoff, 1, hi(0, 0.15f, 4));
    set1(t, RumblePatternId::Roll, 2, lo(0, 0.20f, 10, 10));
    set2(t, RumblePatternId::FlameGives, 2, hi(0, 0.30f, 4), lo_swell(4, 0.18f, 24, 0, 36));
    set2(t, RumblePatternId::PoleTakesCopy, 2, lo(0, 0.22f, 8), hi(8, 0.25f, 4));
    // "the give shape, softer": its release 36 is assumed from the give row (the page says so too)
    set2(t, RumblePatternId::PoleTakesFromYounger, 2, hi(0, 0.25f, 4), lo_swell(4, 0.15f, 24, 0, 36));
    set1(t, RumblePatternId::DryTock, 1, hi(0, 0.18f, 4));
    set2(t, RumblePatternId::Refused, 2, hi(0, 0.45f, 4), hi(8, 0.20f, 4));
    set2(t, RumblePatternId::Iron, 1, hi(0, 0.20f, 4), lo(0, 0.12f, 8));
    set2(t, RumblePatternId::PlantOrdinary, 2, hi(0, 0.28f, 4), lo(0, 0.30f, 8, 4));
    set2(t, RumblePatternId::PlantPerfect, 2, hi(0, 0.40f, 5), lo(0, 0.38f, 10, 6));
    set1(t, RumblePatternId::VaultPlant, 2, lo(0, 0.25f, 8));
    set1(t, RumblePatternId::VaultTick, 2, hi(0, 0.15f, 4));
    set1(t, RumblePatternId::VaultPerfectRelease, 2, hi(0, 0.30f, 4));
    set2(t, RumblePatternId::Bell, 2, lo_swell(0, 0.25f, 4, 10, 40), hi(0, 0.20f, 4));
    set1(t, RumblePatternId::KaraltiWrongHour, 1, hi(0, 0.16f, 6));
    set1(t, RumblePatternId::KaraltiLift, 2, lo_swell(0, 0.22f, 30, 0, 30));
    set1(t, RumblePatternId::KaraltiReach, 1, hi(0, 0.14f, 4));
    set1(t, RumblePatternId::KaraltiCloses, 3, lo(0, 0.45f, 10, 10));
    set1(t, RumblePatternId::SocketPlant, 2, lo(0, 0.30f, 8));
    set1(t, RumblePatternId::SocketHoodOpen, 2, hi(0, 0.15f, 4));
    set1(t, RumblePatternId::PerfectHoldClick, 2, hi(0, 0.35f, 4));
    set2(t, RumblePatternId::SocketRelease, 3, lo(0, 0.45f, 10, 10), hi(0, 0.30f, 4));
    set2(t, RumblePatternId::ActionPeak, 3, lo_swell(0, 0.75f, 1, 14, 12), hi(0, 0.55f, 6));
    set1(t, RumblePatternId::Exhale, 2, lo(0, 0.25f, 8, 24));
    return t;
}

std::string_view rumble_pattern_key(RumblePatternId id) {
    const std::size_t i = static_cast<std::size_t>(id);
    return i < rumble_pattern_count ? feel_feedback_detail::pattern_keys[i] : std::string_view();
}

std::size_t feel_feedback_field_count() { return feel_feedback_detail::feedback_field_count; }

FeelFieldInfo feel_feedback_field(std::size_t i) {
    if (i >= feel_feedback_detail::feedback_field_count) return FeelFieldInfo{std::string_view(), FeelFieldKind::Float, 0.0f, 0.0f};
    const feel_feedback_detail::FbFieldDesc& f = feel_feedback_detail::feedback_fields[i];
    return FeelFieldInfo{f.key, f.kind, f.lo, f.hi};
}

float feel_feedback_get(const FeelFeedback& fb, std::size_t i) {
    if (i >= feel_feedback_detail::feedback_field_count) return 0.0f;
    const feel_feedback_detail::FbFieldDesc& f = feel_feedback_detail::feedback_fields[i];
    if (f.kind == FeelFieldKind::Int) return static_cast<float>(fb.*(f.i));
    return fb.*(f.f);
}

bool feel_feedback_set(FeelFeedback& fb, std::size_t i, float v) {
    if (i >= feel_feedback_detail::feedback_field_count) return false;
    const feel_feedback_detail::FbFieldDesc& f = feel_feedback_detail::feedback_fields[i];
    if (!std::isfinite(v) || v < f.lo || v > f.hi) return false;
    if (f.kind == FeelFieldKind::Int) {
        const float r = std::floor(v);
        if (r != v) return false;
        fb.*(f.i) = static_cast<std::int32_t>(r);
    } else {
        fb.*(f.f) = v;
    }
    return true;
}

bool feel_feedback_equal(const FeelFeedback& a, const FeelFeedback& b) {
    for (std::size_t i = 0; i < feel_feedback_detail::feedback_field_count; ++i) {
        if (feel_feedback_get(a, i) != feel_feedback_get(b, i)) return false;
    }
    for (std::size_t i = 0; i < rumble_pattern_count; ++i) {
        if (!feel_feedback_detail::pattern_equal(a.patterns[i], b.patterns[i])) return false;
    }
    return true;
}

std::string feel_feedback_diff(const FeelFeedback& a, const FeelFeedback& b) {
    std::string out;
    for (std::size_t i = 0; i < feel_feedback_detail::feedback_field_count; ++i) {
        const float va = feel_feedback_get(a, i);
        const float vb = feel_feedback_get(b, i);
        if (va == vb) continue;
        if (!out.empty()) out += ", ";
        out += feel_feedback_detail::feedback_fields[i].key;
        out += '=';
        append_num(out, static_cast<double>(va), 6);
        out += " vs ";
        append_num(out, static_cast<double>(vb), 6);
    }
    for (std::size_t i = 0; i < rumble_pattern_count; ++i) {
        if (feel_feedback_detail::pattern_equal(a.patterns[i], b.patterns[i])) continue;
        if (!out.empty()) out += ", ";
        out += "patterns.";
        out += feel_feedback_detail::pattern_keys[i];
        out += '=';
        feel_feedback_detail::append_pattern(out, a.patterns[i]);
        out += " vs ";
        feel_feedback_detail::append_pattern(out, b.patterns[i]);
    }
    return out;
}

void append_feel_feedback_lines(std::string& out, const FeelFeedback& f) {
    for (std::size_t i = 0; i < feel_feedback_detail::feedback_field_count; ++i) {
        out += feel_feedback_detail::feedback_fields[i].key;
        out += ' ';
        append_num(out, static_cast<double>(feel_feedback_get(f, i)), 4);
        out += '\n';
    }
}

Feel feel_defaults() { return Feel{}; }

std::size_t feel_body_field_count() { return feel_detail::body_field_count; }

FeelFieldInfo feel_body_field(std::size_t i) {
    if (i >= feel_detail::body_field_count) return FeelFieldInfo{std::string_view(), FeelFieldKind::Float, 0.0f, 0.0f};
    const feel_detail::FieldDesc& f = feel_detail::body_fields[i];
    return FeelFieldInfo{f.key, f.kind, f.lo, f.hi};
}

float feel_body_get(const FeelBody& b, std::size_t i) {
    if (i >= feel_detail::body_field_count) return 0.0f;
    const feel_detail::FieldDesc& f = feel_detail::body_fields[i];
    if (f.kind == FeelFieldKind::Int) return static_cast<float>(b.*(f.i));
    return b.*(f.f);
}

bool feel_body_set(FeelBody& b, std::size_t i, float v) {
    if (i >= feel_detail::body_field_count) return false;
    const feel_detail::FieldDesc& f = feel_detail::body_fields[i];
    if (!std::isfinite(v) || v < f.lo || v > f.hi) return false;
    if (f.kind == FeelFieldKind::Int) {
        const float r = std::floor(v);
        if (r != v) return false;
        b.*(f.i) = static_cast<std::int32_t>(r);
    } else {
        b.*(f.f) = v;
    }
    return true;
}

bool feel_body_equal(const FeelBody& a, const FeelBody& b) {
    for (std::size_t i = 0; i < feel_detail::body_field_count; ++i) {
        if (feel_body_get(a, i) != feel_body_get(b, i)) return false;
    }
    return true;
}

std::string feel_body_diff(const FeelBody& a, const FeelBody& b) {
    std::string out;
    for (std::size_t i = 0; i < feel_detail::body_field_count; ++i) {
        const float va = feel_body_get(a, i);
        const float vb = feel_body_get(b, i);
        if (va == vb) continue;
        if (!out.empty()) out += ", ";
        out += feel_detail::body_fields[i].key;
        out += '=';
        append_num(out, static_cast<double>(va), 6);
        out += " vs ";
        append_num(out, static_cast<double>(vb), 6);
    }
    return out;
}

void append_feel_body_lines(std::string& out, const FeelBody& b) {
    for (std::size_t i = 0; i < feel_detail::body_field_count; ++i) {
        out += feel_detail::body_fields[i].key;
        out += ' ';
        append_num(out, static_cast<double>(feel_body_get(b, i)), 4);
        out += '\n';
    }
}

std::uint64_t feel_text_hash(std::string_view text) {
    std::uint64_t h = 14695981039346656037ull;
    for (char c : text) {
        if (c == '\r') continue;
        h ^= static_cast<std::uint64_t>(static_cast<std::uint8_t>(c));
        h *= 1099511628211ull;
    }
    return h;
}

bool parse_feel(std::string_view text, std::string_view preset, Feel& out, FeelReport& report,
                std::string_view file_name) {
    report.errors.clear();
    report.warnings.clear();
    json::Value root;
    json::ParseError perr;
    if (!json::parse(text, root, perr)) {
        report.errors.push_back(perr.format(file_name));
        return false;
    }
    json::Diag diag{std::string(file_name)};
    if (!root.is_object()) {
        diag.error(root, "the file must be a JSON object");
        feel_detail::copy_diag(diag, report);
        return false;
    }
    Feel next = feel_defaults();
    const json::Value* body = nullptr;
    const json::Value* presets = nullptr;
    for (std::size_t m = 0; m < root.size(); ++m) {
        const json::Member& mem = root.member(m);
        if (mem.key == "version") {
            if (!mem.value.is_number() || mem.value.as_double(0.0) != 1.0) diag.error(mem.value, "version must be 1");
        } else if (mem.key == "about") {
            // free text for people
        } else if (mem.key == "body") {
            body = &mem.value;
        } else if (mem.key == "presets") {
            presets = &mem.value;
        } else if (mem.key == "strike") {
            feel_strike_detail::apply_strike(mem.value, next.strike, diag);
        } else if (mem.key == "feedback") {
            feel_feedback_detail::apply_feedback(mem.value, next.feedback, diag);
            feel_feedback_detail::check_feedback(next.feedback, diag, mem.value);
        } else {
            diag.error(mem.value, cat({"unknown top-level key '", mem.key, "'"}));
        }
    }
    if (body == nullptr) {
        diag.error(root, "missing \"body\"");
    } else {
        std::vector<std::uint8_t> seen(feel_detail::body_field_count, 0);
        feel_detail::apply_body(*body, next.body, diag, &seen, "body");
        for (std::size_t i = 0; i < seen.size(); ++i) {
            if (seen[i] == 0) diag.warn(*body, cat({"body.", feel_detail::body_fields[i].key, " is missing (compiled default used)"}));
        }
    }
    if (presets != nullptr && !presets->is_object()) diag.error(*presets, "presets must be an object");
    if (!preset.empty()) {
        // "2+4": several presets in order; at most one per group, never two setting the same field.
        std::vector<std::string> groups_used;
        std::vector<std::uint8_t> set_by(feel_detail::body_field_count, 0);
        std::size_t from = 0;
        for (;;) {
            const std::size_t plus = preset.find('+', from);
            const std::string_view key = preset.substr(from, plus == std::string_view::npos ? std::string_view::npos : plus - from);
            feel_detail::apply_preset(presets, key, next.body, groups_used, set_by, diag, root);
            if (plus == std::string_view::npos) break;
            from = plus + 1;
        }
    }
    if (body != nullptr) feel_detail::check_body(next.body, diag, *body);
    feel_detail::copy_diag(diag, report);
    if (!report.ok()) return false;
    next.preset = std::string(preset);
    next.source_hash = feel_text_hash(text);
    out = next;
    return true;
}

bool list_feel_presets(std::string_view text, std::vector<FeelPresetInfo>& out, FeelReport& report) {
    report.errors.clear();
    report.warnings.clear();
    out.clear();
    json::Value root;
    json::ParseError perr;
    if (!json::parse(text, root, perr)) {
        report.errors.push_back(perr.format("feel.json"));
        return false;
    }
    const json::Value* presets = root.is_object() ? root.find("presets") : nullptr;
    if (presets == nullptr || !presets->is_object()) return true;
    for (std::size_t m = 0; m < presets->size(); ++m) {
        const json::Member& mem = presets->member(m);
        FeelPresetInfo info;
        info.key = mem.key;
        const json::Value* label = mem.value.is_object() ? mem.value.find("label") : nullptr;
        if (label != nullptr) info.label = std::string(label->as_string());
        const json::Value* group = mem.value.is_object() ? mem.value.find("group") : nullptr;
        if (group != nullptr) info.group = std::string(group->as_string());
        out.push_back(info);
    }
    return true;
}

}  // namespace st
