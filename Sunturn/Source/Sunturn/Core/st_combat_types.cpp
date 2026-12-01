// st_combat_types.cpp - the shared vocabulary of the fight (see st_combat_types.h). Implemented in the architecture
// pass so that the four builders share one geometry, one hour text and one hash from their first line.
#include "st_combat_types.h"

#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>
#include <string_view>

#include "st_json.h"
#include "st_math.h"
#include "st_str.h"

namespace st {

// Named namespace (not anonymous): Unreal may compile core files in one unity blob.
namespace combat_types_detail {

bool finite_box(const Box2& b) {
    return std::isfinite(b.lo.x) && std::isfinite(b.lo.y) && std::isfinite(b.hi.x) && std::isfinite(b.hi.y);
}

constexpr std::string_view projectile_keys[] = {
    "ember", "feather", "orb", "shock_wave", "spanner", "saw", "fire_column", "keeper_ember", "sun_wave", "echo",
};
constexpr std::string_view charm_keys[] = {
    "quick_mainspring", "mirror_gear", "ember_cloak", "heavy_hammer", "spark_magnet", "last_breath_bell",
};
constexpr std::string_view ability_keys[] = {
    "ember_dash", "sun_slam", "echo_cut", "slow_parry", "seal",
};
constexpr std::string_view event_names[] = {
    "move_began", "hit", "blocked", "parried", "reflected", "bounced", "dash_began", "dash_ended", "dash_burned",
    "focus_began", "focus_healed", "focus_broken", "wave_cast", "slam_began", "slam_landed", "echo_sent", "slow_began",
    "slow_ended", "hurt", "golden_shell", "light_out", "fade_out", "respawned", "checkpoint", "lamp_healed", "lamp_ring",
    "pole_kindled", "foe_noticed", "foe_tell", "foe_attack", "foe_stunned", "foe_armour_broken", "foe_flipped",
    "foe_settled", "foe_lamp_out", "foe_died", "keeper_began", "keeper_tell", "keeper_active", "keeper_phase",
    "keeper_kneel", "keeper_rose", "keeper_toll", "keeper_teleport", "keeper_defeated", "gates_rising", "gates_sinking",
    "sparks_dropped", "spark_gathered", "core_gained", "fragment_gained", "breakable_broken",
};
static_assert(sizeof(projectile_keys) / sizeof(projectile_keys[0]) == projectile_kind_count, "one key per projectile kind");
static_assert(sizeof(charm_keys) / sizeof(charm_keys[0]) == charm_count, "one key per charm");
static_assert(sizeof(ability_keys) / sizeof(ability_keys[0]) == ability_count, "one key per ability");
static_assert(sizeof(event_names) / sizeof(event_names[0]) == static_cast<std::size_t>(CombatEventKind::Count),
              "one name per combat event");

std::int32_t two_digits(std::string_view s, std::size_t at) {
    const char a = s[at];
    const char b = s[at + 1];
    if (a < '0' || a > '9' || b < '0' || b > '9') return -1;
    return static_cast<std::int32_t>(a - '0') * 10 + static_cast<std::int32_t>(b - '0');
}

}  // namespace combat_types_detail

// ---------------------------------------------------------------------------------------------
// Geometry
// ---------------------------------------------------------------------------------------------

Box2 make_box(float x0, float y0, float x1, float y1) {
    Box2 b;
    b.lo = Vec2{min_of(x0, x1), min_of(y0, y1)};
    b.hi = Vec2{max_of(x0, x1), max_of(y0, y1)};
    return b;
}

Box2 box_around(Vec2 centre, Vec2 half) {
    const float hx = std::fabs(half.x);
    const float hy = std::fabs(half.y);
    Box2 b;
    b.lo = Vec2{centre.x - hx, centre.y - hy};
    b.hi = Vec2{centre.x + hx, centre.y + hy};
    return b;
}

bool box_valid(const Box2& b) {
    return combat_types_detail::finite_box(b) && b.lo.x <= b.hi.x && b.lo.y <= b.hi.y;
}

bool boxes_overlap(const Box2& a, const Box2& b) {
    if (!box_valid(a) || !box_valid(b)) return false;
    return a.lo.x <= b.hi.x && b.lo.x <= a.hi.x && a.lo.y <= b.hi.y && b.lo.y <= a.hi.y;
}

bool box_contains(const Box2& b, Vec2 p) {
    if (!box_valid(b)) return false;
    return p.x >= b.lo.x && p.x <= b.hi.x && p.y >= b.lo.y && p.y <= b.hi.y;
}

Vec2 box_centre(const Box2& b) { return Vec2{0.5f * (b.lo.x + b.hi.x), 0.5f * (b.lo.y + b.hi.y)}; }

float box_distance(const Box2& b, Vec2 p) {
    if (!box_valid(b)) return float_big;
    const float dx = p.x < b.lo.x ? b.lo.x - p.x : (p.x > b.hi.x ? p.x - b.hi.x : 0.0f);
    const float dy = p.y < b.lo.y ? b.lo.y - p.y : (p.y > b.hi.y ? p.y - b.hi.y : 0.0f);
    return std::sqrt(dx * dx + dy * dy);
}

FacingBox make_facing_box(float x0, float x1, float y0, float y1) {
    FacingBox b;
    b.x0 = x0;
    b.x1 = x1;
    b.y0 = y0;
    b.y1 = y1;
    return b;
}

Box2 facing_box_world(const FacingBox& b, Vec2 origin, std::int32_t facing) {
    if (facing < 0) return make_box(origin.x - b.x1, origin.y + b.y0, origin.x - b.x0, origin.y + b.y1);
    return make_box(origin.x + b.x0, origin.y + b.y0, origin.x + b.x1, origin.y + b.y1);
}

FacingBox facing_box_reach(const FacingBox& b, ReachAxis axis, float add) {
    FacingBox r = b;
    switch (axis) {
        case ReachAxis::Forward:
            r.x1 += add;
            break;
        case ReachAxis::Up:
            r.y1 += add;
            break;
        case ReachAxis::Down:
            r.y0 -= add;
            break;
    }
    return r;
}

FacingBox facing_box_lerp(const FacingBox& a, const FacingBox& b, float k) {
    const float t = clamp01(k);
    FacingBox r;
    r.x0 = lerp(a.x0, b.x0, t);
    r.x1 = lerp(a.x1, b.x1, t);
    r.y0 = lerp(a.y0, b.y0, t);
    r.y1 = lerp(a.y1, b.y1, t);
    return r;
}

FacingBox facing_box_scaled(const FacingBox& b, float scale) {
    FacingBox r;
    r.x0 = b.x0 * scale;
    r.x1 = b.x1 * scale;
    r.y0 = b.y0 * scale;
    r.y1 = b.y1 * scale;
    return r;
}

// ---------------------------------------------------------------------------------------------
// Mods
// ---------------------------------------------------------------------------------------------

std::int32_t combat_breath_key(TargetKind kind, std::int32_t slot) {
    const std::int32_t s = clamp_of(slot, 0, 999);
    return -1000 - 1000 * static_cast<std::int32_t>(kind) - s;
}

std::uint32_t charm_bit(CharmId c) { return 1u << static_cast<std::uint32_t>(c); }
std::uint32_t ability_bit(AbilityId a) { return 1u << static_cast<std::uint32_t>(a); }
bool mods_have(const CombatMods& m, AbilityId a) { return (m.abilities & ability_bit(a)) != 0u; }
bool mods_wear(const CombatMods& m, CharmId c) { return (m.charms & charm_bit(c)) != 0u; }

// ---------------------------------------------------------------------------------------------
// Hours, names
// ---------------------------------------------------------------------------------------------

bool parse_hour_min(std::string_view text, std::int32_t& out) {
    if (text.size() != 5 || text[2] != ':') return false;
    const std::int32_t h = combat_types_detail::two_digits(text, 0);
    const std::int32_t m = combat_types_detail::two_digits(text, 3);
    if (h < 0 || h > 23 || m < 0 || m > 59) return false;
    out = h * 60 + m;
    return true;
}

std::string hour_min_text(std::int32_t minutes) {
    if (minutes < 0 || minutes > 1439) return "--:--";
    const std::int32_t h = minutes / 60;
    const std::int32_t m = minutes % 60;
    std::string s(5, ':');
    s[0] = static_cast<char>('0' + h / 10);
    s[1] = static_cast<char>('0' + h % 10);
    s[3] = static_cast<char>('0' + m / 10);
    s[4] = static_cast<char>('0' + m % 10);
    return s;
}

std::string_view faction_name(Faction f) {
    switch (f) {
        case Faction::Lale: return "lale";
        case Faction::Foe: return "foe";
        case Faction::Lokum: return "lokum";
        case Faction::World: return "world";
    }
    return "?";
}

std::string_view hit_source_name(HitSource s) {
    switch (s) {
        case HitSource::Strike: return "strike";
        case HitSource::Wave: return "wave";
        case HitSource::Echo: return "echo";
        case HitSource::Slam: return "slam";
        case HitSource::DashBurn: return "dash_burn";
        case HitSource::Shell: return "shell";
        case HitSource::Reflected: return "reflected";
        case HitSource::LampRing: return "lamp_ring";
        case HitSource::FoeAttack: return "foe_attack";
        case HitSource::FoeProjectile: return "foe_projectile";
        case HitSource::Hazard: return "hazard";
    }
    return "?";
}

std::string_view strike_move_name(StrikeMove m) {
    switch (m) {
        case StrikeMove::None: return "none";
        case StrikeMove::Combo1: return "combo1";
        case StrikeMove::Combo2: return "combo2";
        case StrikeMove::Combo3: return "combo3";
        case StrikeMove::AirSlash: return "air";
        case StrikeMove::UpSlash: return "up";
        case StrikeMove::Pogo: return "pogo";
        case StrikeMove::Count: break;
    }
    return "?";
}

std::string_view target_kind_name(TargetKind k) {
    switch (k) {
        case TargetKind::None: return "none";
        case TargetKind::Her: return "her";
        case TargetKind::Foe: return "foe";
        case TargetKind::Keeper: return "keeper";
        case TargetKind::KeeperCopy: return "keeper_copy";
        case TargetKind::Projectile: return "projectile";
        case TargetKind::Breakable: return "breakable";
        case TargetKind::Hazard: return "hazard";
        case TargetKind::Lamp: return "lamp";
        case TargetKind::Bulb: return "bulb";
        case TargetKind::Shell: return "shell";
        case TargetKind::Lokum: return "lokum";
    }
    return "?";
}

std::string_view hit_outcome_name(HitOutcome o) {
    switch (o) {
        case HitOutcome::None: return "none";
        case HitOutcome::Hit: return "hit";
        case HitOutcome::Killed: return "killed";
        case HitOutcome::Blocked: return "blocked";
        case HitOutcome::Immune: return "immune";
        case HitOutcome::Parried: return "parried";
        case HitOutcome::Absorbed: return "absorbed";
    }
    return "?";
}

std::string_view projectile_kind_key(ProjectileKind k) {
    const std::size_t i = static_cast<std::size_t>(k);
    return i < projectile_kind_count ? combat_types_detail::projectile_keys[i] : std::string_view("?");
}

bool projectile_kind_from_key(std::string_view key, ProjectileKind& out) {
    for (std::size_t i = 0; i < projectile_kind_count; ++i) {
        if (combat_types_detail::projectile_keys[i] == key) {
            out = static_cast<ProjectileKind>(i);
            return true;
        }
    }
    return false;
}

std::string_view combat_event_name(CombatEventKind k) {
    const std::size_t i = static_cast<std::size_t>(k);
    return i < static_cast<std::size_t>(CombatEventKind::Count) ? combat_types_detail::event_names[i] : std::string_view("?");
}

std::string_view charm_key(CharmId c) {
    const std::size_t i = static_cast<std::size_t>(c);
    return i < charm_count ? combat_types_detail::charm_keys[i] : std::string_view("?");
}

bool charm_from_key(std::string_view key, CharmId& out) {
    for (std::size_t i = 0; i < charm_count; ++i) {
        if (combat_types_detail::charm_keys[i] == key) {
            out = static_cast<CharmId>(i);
            return true;
        }
    }
    return false;
}

std::string_view ability_key(AbilityId a) {
    const std::size_t i = static_cast<std::size_t>(a);
    return i < ability_count ? combat_types_detail::ability_keys[i] : std::string_view("?");
}

bool ability_from_key(std::string_view key, AbilityId& out) {
    for (std::size_t i = 0; i < ability_count; ++i) {
        if (combat_types_detail::ability_keys[i] == key) {
            out = static_cast<AbilityId>(i);
            return true;
        }
    }
    return false;
}

// ---------------------------------------------------------------------------------------------
// TuningReader (a section loader)
// ---------------------------------------------------------------------------------------------

TuningReader::TuningReader(const json::Value& obj, json::Diag& diag, std::string_view where) : diag_(&diag), where_(where) {
    if (!obj.is_object()) {
        diag.error(obj, cat({where, " must be an object"}));
        return;
    }
    obj_ = &obj;
    used_.assign(obj.size(), 0u);
}

const json::Value* TuningReader::find_used(std::string_view key, bool warn_missing) {
    if (obj_ == nullptr) return nullptr;
    for (std::size_t i = 0; i < obj_->size(); ++i) {
        if (obj_->member(i).key == key) {
            used_[i] = 1u;
            return &obj_->member(i).value;
        }
    }
    if (warn_missing) diag_->warn(*obj_, cat({where_, ".", key, " is missing (compiled default used)"}));
    return nullptr;
}

void TuningReader::num(std::string_view key, float& v, float lo, float hi) {
    const json::Value* x = find_used(key, true);
    if (x == nullptr) return;
    if (!x->is_number()) {
        diag_->error(*x, cat({where_, ".", key, " must be a number"}));
        return;
    }
    const double d = x->as_double(0.0);
    if (!(d >= static_cast<double>(lo) && d <= static_cast<double>(hi))) {
        std::string msg = cat({where_, ".", key, " = "});
        append_num(msg, d, 6);
        msg += " is outside [";
        append_num(msg, static_cast<double>(lo), 6);
        msg += ", ";
        append_num(msg, static_cast<double>(hi), 6);
        msg += "]";
        diag_->error(*x, msg);
        return;
    }
    v = static_cast<float>(d);
}

void TuningReader::steps(std::string_view key, std::int32_t& v, std::int32_t lo, std::int32_t hi) {
    const json::Value* x = find_used(key, true);
    if (x == nullptr) return;
    const double d = x->is_number() ? x->as_double(0.0) : 0.5;
    if (!x->is_number() || std::floor(d) != d) {
        diag_->error(*x, cat({where_, ".", key, " must be a whole number"}));
        return;
    }
    if (d < static_cast<double>(lo) || d > static_cast<double>(hi)) {
        diag_->error(*x, cat({where_, ".", key, " = ", fmt_num(d, 0), " is outside [", fmt_int(lo), ", ", fmt_int(hi), "]"}));
        return;
    }
    v = static_cast<std::int32_t>(d);
}

void TuningReader::flag(std::string_view key, bool& v) {
    const json::Value* x = find_used(key, true);
    if (x == nullptr) return;
    if (!x->is_bool()) {
        diag_->error(*x, cat({where_, ".", key, " must be true or false"}));
        return;
    }
    v = x->as_bool(v);
}

void TuningReader::box(std::string_view key, FacingBox& v, float lo, float hi) {
    const json::Value* x = find_used(key, true);
    if (x == nullptr) return;
    float f[4] = {0.0f, 0.0f, 0.0f, 0.0f};
    bool ok = x->is_array() && x->size() == 4;
    for (std::size_t i = 0; ok && i < 4; ++i) {
        const json::Value& e = x->at(i);
        const double d = e.as_double(0.0);
        ok = e.is_number() && d >= static_cast<double>(lo) && d <= static_cast<double>(hi);
        f[i] = static_cast<float>(d);
    }
    if (!ok || f[0] > f[1] || f[2] > f[3]) {
        diag_->error(*x, cat({where_, ".", key, " must be [x0, x1, y0, y1] with x0 <= x1, y0 <= y1, each in [",
                              fmt_num(static_cast<double>(lo), 3), ", ", fmt_num(static_cast<double>(hi), 3), "]"}));
        return;
    }
    v = make_facing_box(f[0], f[1], f[2], f[3]);
}

void TuningReader::vec2(std::string_view key, Vec2& v, float lo, float hi) {
    const json::Value* x = find_used(key, true);
    if (x == nullptr) return;
    float f[2] = {0.0f, 0.0f};
    bool ok = x->is_array() && x->size() == 2;
    for (std::size_t i = 0; ok && i < 2; ++i) {
        const json::Value& e = x->at(i);
        const double d = e.as_double(0.0);
        ok = e.is_number() && d >= static_cast<double>(lo) && d <= static_cast<double>(hi);
        f[i] = static_cast<float>(d);
    }
    if (!ok) {
        diag_->error(*x, cat({where_, ".", key, " must be [x, y], each in [", fmt_num(static_cast<double>(lo), 3), ", ",
                              fmt_num(static_cast<double>(hi), 3), "]"}));
        return;
    }
    v = Vec2{f[0], f[1]};
}

void TuningReader::choice(std::string_view key, const std::string_view* options, std::size_t count, std::int32_t& index) {
    const json::Value* x = find_used(key, true);
    if (x == nullptr) return;
    if (x->is_string()) {
        for (std::size_t i = 0; i < count; ++i) {
            if (options[i] == x->as_string()) {
                index = static_cast<std::int32_t>(i);
                return;
            }
        }
    }
    std::string msg = cat({where_, ".", key, " must be one of"});
    for (std::size_t i = 0; i < count; ++i) msg += cat({i == 0 ? " \"" : ", \"", options[i], "\""});
    diag_->error(*x, msg);
}

const json::Value* TuningReader::member(std::string_view key, bool required_warn) { return find_used(key, required_warn); }

void TuningReader::finish() {
    if (obj_ == nullptr) return;
    for (std::size_t i = 0; i < obj_->size(); ++i) {
        const json::Member& m = obj_->member(i);
        if (used_[i] != 0u || m.key == "about") continue;
        diag_->error(m.value, cat({where_, ": unknown key '", m.key, "'"}));
    }
}

void TuningFields::add(std::string_view key, std::string_view suffix, double v) {
    names.push_back(cat({where_, ".", key, suffix}));
    values.push_back(v);
}

void TuningFields::num(std::string_view key, float& v, float lo, float hi) {
    (void)lo;
    (void)hi;
    add(key, "", static_cast<double>(v));
}

void TuningFields::steps(std::string_view key, std::int32_t& v, std::int32_t lo, std::int32_t hi) {
    (void)lo;
    (void)hi;
    add(key, "", static_cast<double>(v));
}

void TuningFields::flag(std::string_view key, bool& v) { add(key, "", v ? 1.0 : 0.0); }

void TuningFields::box(std::string_view key, FacingBox& v, float lo, float hi) {
    (void)lo;
    (void)hi;
    add(key, "[0]", static_cast<double>(v.x0));
    add(key, "[1]", static_cast<double>(v.x1));
    add(key, "[2]", static_cast<double>(v.y0));
    add(key, "[3]", static_cast<double>(v.y1));
}

void TuningFields::vec2(std::string_view key, Vec2& v, float lo, float hi) {
    (void)lo;
    (void)hi;
    add(key, "[0]", static_cast<double>(v.x));
    add(key, "[1]", static_cast<double>(v.y));
}

void TuningFields::choice(std::string_view key, const std::string_view* options, std::size_t count, std::int32_t& index) {
    (void)options;
    (void)count;
    add(key, "", static_cast<double>(index));
}

std::string tuning_fields_diff(const TuningFields& a, const TuningFields& b) {
    std::string out;
    if (a.names.size() != b.names.size()) out += "the field lists differ; ";
    const std::size_t n = min_of(a.names.size(), b.names.size());
    for (std::size_t i = 0; i < n; ++i) {
        if (a.names[i] != b.names[i]) {
            out += cat({a.names[i], " vs ", b.names[i], "; "});
            continue;
        }
        if (a.values[i] == b.values[i]) continue;
        out += a.names[i];
        out += ' ';
        append_num(out, a.values[i], 6);
        out += " != ";
        append_num(out, b.values[i], 6);
        out += "; ";
    }
    return out;
}

// ---------------------------------------------------------------------------------------------
// Hash
// ---------------------------------------------------------------------------------------------

void CombatHash::byte(std::uint8_t c) {
    h ^= static_cast<std::uint64_t>(c);
    h *= 1099511628211ull;
}

void CombatHash::u32(std::uint32_t v) {
    for (std::uint32_t k = 0; k < 4u; ++k) byte(static_cast<std::uint8_t>((v >> (8u * k)) & 0xFFu));
}

void CombatHash::u64(std::uint64_t v) {
    for (std::uint32_t k = 0; k < 8u; ++k) byte(static_cast<std::uint8_t>((v >> (8u * k)) & 0xFFu));
}

void CombatHash::i32(std::int32_t v) { u32(static_cast<std::uint32_t>(v)); }

void CombatHash::f32(float v) {
    std::uint32_t bits = 0;
    std::memcpy(&bits, &v, sizeof bits);
    u32(bits);
}

void CombatHash::flag(bool v) { byte(v ? 1u : 0u); }

void CombatHash::v2(Vec2 v) {
    f32(v.x);
    f32(v.y);
}

void CombatHash::box(const Box2& b) {
    v2(b.lo);
    v2(b.hi);
}

}  // namespace st
