// st_feel.cpp - feel.json loader (see st_feel.h).
#include "st_feel.h"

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
    id("momentum_store_steps", 0.0f, 600.0f, &FeelBody::momentum_store_steps),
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
