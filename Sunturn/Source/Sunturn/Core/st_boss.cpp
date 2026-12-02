// st_boss.cpp - the keepers and the memory guardians (see st_boss.h): the compiled data (equal to combat.json's
// "keeper_framework", "keepers" and "guardians": native/tests/test_boss.cpp proves it), the loaders, the fight (the
// framework of REWORK 5.7 and the ideas of the five keepers) and the view.
#include "st_boss.h"

#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "st_body.h"
#include "st_combat_types.h"
#include "st_foes.h"
#include "st_json.h"
#include "st_math.h"
#include "st_rng.h"
#include "st_str.h"

namespace st {

// Named namespace (not anonymous): Unreal may compile core files in one unity blob.
namespace boss_detail {

std::size_t ix(std::int32_t i) { return static_cast<std::size_t>(i); }
std::int32_t count_of(std::size_t n) { return static_cast<std::int32_t>(n); }

// =============================================================================================
// The compiled data's builders (keeper_defaults reads like the file)
// =============================================================================================

FacingBox box4(float x0, float x1, float y0, float y1) { return make_facing_box(x0, x1, y0, y1); }

PhaseDef phase(float below, float tell_mult) {
    PhaseDef p;
    p.below = below;
    p.tell_mult = tell_mult;
    return p;
}

struct SpawnBuild {
    BeatSpawn s;
    SpawnBuild(ProjectileKind kind, std::int32_t count) {
        s.kind = kind;
        s.count = count;
    }
    SpawnBuild& speed(float v) { s.speed = v; return *this; }
    SpawnBuild& fan(float v) { s.fan_deg = v; return *this; }
    SpawnBuild& offset(float x, float y) { s.offset = Vec2{x, y}; return *this; }
    SpawnBuild& both_ways(bool v) { s.both_ways = v; return *this; }
    SpawnBuild& at_her(bool v) { s.at_her = v; return *this; }
    SpawnBuild& spacing(float v) { s.spacing = v; return *this; }
    SpawnBuild& from_walls(bool v) { s.from_walls = v; return *this; }
    SpawnBuild& aimed(bool v) { s.aimed = v; return *this; }
};

struct BeatBuild {
    AttackBeat b;
    BeatBuild(BeatKind kind, std::int32_t steps, std::string_view pose) {
        b.kind = kind;
        b.steps = steps;
        b.pose = std::string(pose);
    }
    BeatBuild& box(float x0, float x1, float y0, float y1) {
        b.has_box = true;
        b.box = make_facing_box(x0, x1, y0, y1);
        b.box_to = b.box;
        return *this;
    }
    BeatBuild& to(float x0, float x1, float y0, float y1) { b.box_to = make_facing_box(x0, x1, y0, y1); return *this; }
    BeatBuild& damage(float v) { b.damage = v; return *this; }
    BeatBuild& heavy(bool v) { b.heavy = v; return *this; }
    BeatBuild& parryable(bool v) { b.parryable = v; return *this; }
    BeatBuild& parry_poise(float v) { b.parry_poise = v; return *this; }
    BeatBuild& fills(bool v) { b.parry_fills_poise = v; return *this; }
    BeatBuild& lunge(bool v) { b.lunge = v; return *this; }
    BeatBuild& move(BeatMove m) { b.move = m; return *this; }
    BeatBuild& speed(float v) { b.speed = v; return *this; }
    BeatBuild& distance(float v) { b.distance = v; return *this; }
    BeatBuild& height(float v) { b.height = v; return *this; }
    BeatBuild& spawn(const BeatSpawn& sp) { b.spawn = sp; return *this; }
    BeatBuild& shimmer(bool v) { b.shimmer = v; return *this; }
    BeatBuild& chime(bool v) { b.chime = v; return *this; }
    BeatBuild& toll(bool v) { b.toll = v; return *this; }
};

AttackDef attack(std::string_view id, std::int32_t weight, std::int32_t phase_from, std::int32_t phase_to, float range_lo,
                 float range_hi, std::int32_t cooldown_steps, const std::vector<AttackBeat>& beats) {
    AttackDef a;
    a.id = std::string(id);
    a.weight = weight;
    a.phase_from = phase_from;
    a.phase_to = phase_to;
    a.range_lo = range_lo;
    a.range_hi = range_hi;
    a.cooldown_steps = cooldown_steps;
    a.beats = beats;
    return a;
}

KeeperDef identity(std::string_view id, KeeperKind kind, KeeperIdea idea, std::int32_t chapter, std::string_view tr,
                   std::string_view en, float health, float poise, float height) {
    KeeperDef d;
    d.id = std::string(id);
    d.kind = kind;
    d.idea = idea;
    d.chapter = chapter;
    d.name_tr = std::string(tr);
    d.name_en = std::string(en);
    d.health = health;
    d.poise = poise;
    d.height = height;
    d.reward_cores = kind == KeeperKind::Keeper ? 1 : 0;   // a guardian's dungeon gives its core by the Memory Bell
    d.reward_sparks = kind == KeeperKind::Keeper ? 40 : 25;
    return d;
}

constexpr std::string_view beat_kind_keys[] = {"tell", "active", "pause", "recovery", "move"};
constexpr std::string_view beat_move_keys[] = {"none", "approach", "leap", "lunge", "rise", "sink", "teleport", "float", "dive"};
constexpr std::string_view idea_keys[] = {"halberd", "columns", "copies", "saws", "composite"};

// =============================================================================================
// The loaders
// =============================================================================================

enum class FieldKind : std::uint8_t { Real, Whole };

struct FrameworkField {
    std::string_view key;
    FieldKind kind;
    float lo;
    float hi;
    float KeeperFramework::*real;
    std::int32_t KeeperFramework::*whole;
};

constexpr FrameworkField fr(std::string_view key, float lo, float hi, float KeeperFramework::*f) {
    return FrameworkField{key, FieldKind::Real, lo, hi, f, nullptr};
}
constexpr FrameworkField fw_whole(std::string_view key, float lo, float hi, std::int32_t KeeperFramework::*i) {
    return FrameworkField{key, FieldKind::Whole, lo, hi, nullptr, i};
}

// In the order of combat.json. Ranges are sanity bounds, not design limits.
constexpr FrameworkField framework_fields[] = {
    fr("poise_per_hit", 0.0f, 100.0f, &KeeperFramework::poise_per_hit),
    fr("poise_per_finisher", 0.0f, 100.0f, &KeeperFramework::poise_per_finisher),
    fr("poise_per_wave", 0.0f, 100.0f, &KeeperFramework::poise_per_wave),
    fr("poise_per_parry", 0.0f, 100.0f, &KeeperFramework::poise_per_parry),
    fr("poise_per_parry_lunge", 0.0f, 100.0f, &KeeperFramework::poise_per_parry_lunge),
    fw_whole("poise_drain_delay_steps", 0.0f, 12000.0f, &KeeperFramework::poise_drain_delay_steps),
    fr("poise_drain_per_s", 0.0f, 100.0f, &KeeperFramework::poise_drain_per_s),
    fw_whole("kneel_steps", 1.0f, 12000.0f, &KeeperFramework::kneel_steps),
    fr("kneel_damage_mult", 0.0f, 10.0f, &KeeperFramework::kneel_damage_mult),
    fw_whole("phase_change_steps", 0.0f, 12000.0f, &KeeperFramework::phase_change_steps),
    fr("phase_tell_mult", 0.1f, 4.0f, &KeeperFramework::phase_tell_mult),
    fw_whole("gate_rise_steps", 1.0f, 1200.0f, &KeeperFramework::gate_rise_steps),
    fw_whole("gate_sink_steps", 1.0f, 1200.0f, &KeeperFramework::gate_sink_steps),
    fr("gate_height", 0.1f, 50.0f, &KeeperFramework::gate_height),
    fr("gate_width", 0.0f, 5.0f, &KeeperFramework::gate_width),
    fw_whole("intro_steps", 0.0f, 1200.0f, &KeeperFramework::intro_steps),
    fw_whole("idle_lo_steps", 1.0f, 1200.0f, &KeeperFramework::idle_lo_steps),
    fw_whole("idle_hi_steps", 1.0f, 1200.0f, &KeeperFramework::idle_hi_steps),
    fw_whole("defeat_steps", 1.0f, 1200.0f, &KeeperFramework::defeat_steps),
    fw_whole("turn_steps", 0.0f, 600.0f, &KeeperFramework::turn_steps),
    fr("approach_distance", 0.0f, 50.0f, &KeeperFramework::approach_distance),
    fr("float_rise_speed", 0.0f, 50.0f, &KeeperFramework::float_rise_speed),
    fr("fall_speed", 0.1f, 100.0f, &KeeperFramework::fall_speed),
    fw_whole("flash_steps", 0.0f, 120.0f, &KeeperFramework::flash_steps),
};
constexpr std::size_t framework_field_count = sizeof(framework_fields) / sizeof(framework_fields[0]);

std::string range_message(std::string_view where, double v, double lo, double hi) {
    std::string msg = cat({where, " = "});
    append_num(msg, v, 6);
    msg += " is outside ";
    append_num(msg, lo, 6);
    msg += " .. ";
    append_num(msg, hi, 6);
    return msg;
}

bool read_number(const json::Value& v, std::string_view where, double lo, double hi, double& out, json::Diag& diag) {
    if (!v.is_number()) {
        diag.error(v, cat({where, " must be a number"}));
        return false;
    }
    const double x = v.as_double(0.0);
    if (!std::isfinite(x) || x < lo || x > hi) {
        diag.error(v, range_message(where, x, lo, hi));
        return false;
    }
    out = x;
    return true;
}

bool read_real(const json::Value& v, std::string_view where, float lo, float hi, float& out, json::Diag& diag) {
    double x = 0.0;
    if (!read_number(v, where, static_cast<double>(lo), static_cast<double>(hi), x, diag)) return false;
    out = static_cast<float>(x);
    return true;
}

bool read_whole(const json::Value& v, std::string_view where, std::int32_t lo, std::int32_t hi, std::int32_t& out,
                json::Diag& diag) {
    double x = 0.0;
    if (!read_number(v, where, static_cast<double>(lo), static_cast<double>(hi), x, diag)) return false;
    if (std::floor(x) != x) {
        diag.error(v, cat({where, " must be a whole number"}));
        return false;
    }
    out = static_cast<std::int32_t>(x);
    return true;
}

bool read_flag(const json::Value& v, std::string_view where, bool& out, json::Diag& diag) {
    if (!v.is_bool()) {
        diag.error(v, cat({where, " must be true or false"}));
        return false;
    }
    out = v.as_bool(false);
    return true;
}

bool read_text(const json::Value& v, std::string_view where, std::string& out, json::Diag& diag) {
    if (!v.is_string()) {
        diag.error(v, cat({where, " must be a string"}));
        return false;
    }
    out = std::string(v.as_string());
    return true;
}

bool read_box(const json::Value& v, std::string_view where, FacingBox& out, json::Diag& diag) {
    if (!v.is_array() || v.size() != 4u) {
        diag.error(v, cat({where, " must be [x0, x1, y0, y1]"}));
        return false;
    }
    float n[4] = {0.0f, 0.0f, 0.0f, 0.0f};
    for (std::size_t i = 0; i < 4u; ++i) {
        if (!read_real(v.at(i), where, -100.0f, 100.0f, n[i], diag)) return false;
    }
    if (n[0] > n[1] || n[2] > n[3]) {
        diag.error(v, cat({where, " must have x0 <= x1 and y0 <= y1"}));
        return false;
    }
    out = make_facing_box(n[0], n[1], n[2], n[3]);
    return true;
}

bool read_pair(const json::Value& v, std::string_view where, float lo, float hi, float& a, float& b, json::Diag& diag) {
    if (!v.is_array() || v.size() != 2u) {
        diag.error(v, cat({where, " must be a pair of numbers"}));
        return false;
    }
    return read_real(v.at(0), where, lo, hi, a, diag) && read_real(v.at(1), where, lo, hi, b, diag);
}

void unknown_key(const json::Member& mem, std::string_view where, json::Diag& diag) {
    diag.error(mem.value, cat({where, ": unknown key '", mem.key, "'"}));
}

bool parse_spawn(const json::Value& v, std::string_view where, BeatSpawn& s, json::Diag& diag) {
    s = BeatSpawn{};
    if (!v.is_object()) {
        diag.error(v, cat({where, " must be an object"}));
        return false;
    }
    bool ok = true;
    bool has_kind = false;
    for (std::size_t m = 0; m < v.size(); ++m) {
        const json::Member& mem = v.member(m);
        const std::string w = cat({where, ".", mem.key});
        if (mem.key == "kind") {
            std::string key;
            if (!read_text(mem.value, w, key, diag)) {
                ok = false;
            } else if (!projectile_kind_from_key(key, s.kind)) {
                diag.error(mem.value, cat({w, ": unknown projectile kind '", key, "'"}));
                ok = false;
            } else {
                has_kind = true;
            }
        } else if (mem.key == "count") {
            ok = read_whole(mem.value, w, 0, combat_max_spawns, s.count, diag) && ok;
        } else if (mem.key == "speed") {
            ok = read_real(mem.value, w, -1.0f, 100.0f, s.speed, diag) && ok;
        } else if (mem.key == "fan_deg") {
            ok = read_real(mem.value, w, 0.0f, 360.0f, s.fan_deg, diag) && ok;
        } else if (mem.key == "offset") {
            ok = read_pair(mem.value, w, -50.0f, 50.0f, s.offset.x, s.offset.y, diag) && ok;
        } else if (mem.key == "both_ways") {
            ok = read_flag(mem.value, w, s.both_ways, diag) && ok;
        } else if (mem.key == "at_her") {
            ok = read_flag(mem.value, w, s.at_her, diag) && ok;
        } else if (mem.key == "spacing") {
            ok = read_real(mem.value, w, 0.0f, 50.0f, s.spacing, diag) && ok;
        } else if (mem.key == "from_walls") {
            ok = read_flag(mem.value, w, s.from_walls, diag) && ok;
        } else if (mem.key == "aimed") {
            ok = read_flag(mem.value, w, s.aimed, diag) && ok;
        } else {
            unknown_key(mem, where, diag);
            ok = false;
        }
    }
    if (s.count > 0 && !has_kind) {
        diag.error(v, cat({where, ".kind is required"}));
        ok = false;
    }
    const std::int32_t placements = (s.both_ways ? 1 : 0) + (s.at_her ? 1 : 0) + (s.from_walls ? 1 : 0);
    if (placements > 1) {
        diag.error(v, cat({where, ": both_ways, at_her and from_walls exclude each other"}));
        ok = false;
    }
    const std::int32_t per = (s.both_ways || s.from_walls) ? 2 : 1;
    if (s.count * per > combat_max_spawns) {
        diag.error(v, cat({where, ": more than ", fmt_int(combat_max_spawns), " projectiles in one volley"}));
        ok = false;
    }
    return ok;
}

bool parse_beat(const json::Value& v, std::string_view where, AttackBeat& b, json::Diag& diag) {
    b = AttackBeat{};
    if (!v.is_object()) {
        diag.error(v, cat({where, " must be an object"}));
        return false;
    }
    bool ok = true;
    bool has_kind = false;
    bool has_steps = false;
    bool has_box_to = false;
    FacingBox box_to;
    for (std::size_t m = 0; m < v.size(); ++m) {
        const json::Member& mem = v.member(m);
        const std::string w = cat({where, ".", mem.key});
        if (mem.key == "kind") {
            std::string key;
            if (!read_text(mem.value, w, key, diag)) {
                ok = false;
            } else if (!beat_kind_from_key(key, b.kind)) {
                diag.error(mem.value, cat({w, ": unknown beat kind '", key, "'"}));
                ok = false;
            } else {
                has_kind = true;
            }
        } else if (mem.key == "steps") {
            has_steps = read_whole(mem.value, w, 1, 12000, b.steps, diag);
            ok = has_steps && ok;
        } else if (mem.key == "box") {
            b.has_box = read_box(mem.value, w, b.box, diag);
            ok = b.has_box && ok;
        } else if (mem.key == "box_to") {
            has_box_to = read_box(mem.value, w, box_to, diag);
            ok = has_box_to && ok;
        } else if (mem.key == "damage") {
            ok = read_real(mem.value, w, 0.0f, 20.0f, b.damage, diag) && ok;
        } else if (mem.key == "heavy") {
            ok = read_flag(mem.value, w, b.heavy, diag) && ok;
        } else if (mem.key == "parryable") {
            ok = read_flag(mem.value, w, b.parryable, diag) && ok;
        } else if (mem.key == "parry_poise") {
            ok = read_real(mem.value, w, -1.0f, 1000.0f, b.parry_poise, diag) && ok;
        } else if (mem.key == "parry_fills_poise") {
            ok = read_flag(mem.value, w, b.parry_fills_poise, diag) && ok;
        } else if (mem.key == "lunge") {
            ok = read_flag(mem.value, w, b.lunge, diag) && ok;
        } else if (mem.key == "move") {
            std::string key;
            if (!read_text(mem.value, w, key, diag)) {
                ok = false;
            } else if (!beat_move_from_key(key, b.move)) {
                diag.error(mem.value, cat({w, ": unknown move '", key, "'"}));
                ok = false;
            }
        } else if (mem.key == "speed") {
            ok = read_real(mem.value, w, 0.0f, 100.0f, b.speed, diag) && ok;
        } else if (mem.key == "distance") {
            ok = read_real(mem.value, w, 0.0f, 100.0f, b.distance, diag) && ok;
        } else if (mem.key == "height") {
            ok = read_real(mem.value, w, 0.0f, 50.0f, b.height, diag) && ok;
        } else if (mem.key == "spawn") {
            ok = parse_spawn(mem.value, w, b.spawn, diag) && ok;
        } else if (mem.key == "pose") {
            ok = read_text(mem.value, w, b.pose, diag) && ok;
        } else if (mem.key == "shimmer") {
            ok = read_flag(mem.value, w, b.shimmer, diag) && ok;
        } else if (mem.key == "chime") {
            ok = read_flag(mem.value, w, b.chime, diag) && ok;
        } else if (mem.key == "toll") {
            ok = read_flag(mem.value, w, b.toll, diag) && ok;
        } else {
            unknown_key(mem, where, diag);
            ok = false;
        }
    }
    if (!has_kind) {
        diag.error(v, cat({where, ".kind is required"}));
        ok = false;
    }
    if (!has_steps) {
        diag.error(v, cat({where, ".steps is required"}));
        ok = false;
    }
    if (has_box_to) {
        if (!b.has_box) {
            diag.error(v, cat({where, ".box_to needs a box"}));
            ok = false;
        }
        b.box_to = box_to;
    } else {
        b.box_to = b.box;
    }
    return ok;
}

bool parse_attack(const json::Value& v, std::string_view where, AttackDef& a, json::Diag& diag) {
    a = AttackDef{};
    if (!v.is_object()) {
        diag.error(v, cat({where, " must be an object"}));
        return false;
    }
    bool ok = true;
    bool has_id = false;
    bool has_beats = false;
    for (std::size_t m = 0; m < v.size(); ++m) {
        const json::Member& mem = v.member(m);
        const std::string w = cat({where, ".", mem.key});
        if (mem.key == "id") {
            if (read_text(mem.value, w, a.id, diag) && is_valid_id(a.id)) {
                has_id = true;
            } else {
                diag.error(mem.value, cat({w, " must be an id ([a-z0-9_]+)"}));
                ok = false;
            }
        } else if (mem.key == "weight") {
            ok = read_whole(mem.value, w, 0, 1000, a.weight, diag) && ok;
        } else if (mem.key == "phase_from") {
            ok = read_whole(mem.value, w, 0, 99, a.phase_from, diag) && ok;
        } else if (mem.key == "phase_to") {
            ok = read_whole(mem.value, w, 0, 99, a.phase_to, diag) && ok;
        } else if (mem.key == "range") {
            ok = read_pair(mem.value, w, 0.0f, 1000.0f, a.range_lo, a.range_hi, diag) && ok;
        } else if (mem.key == "cooldown_steps") {
            ok = read_whole(mem.value, w, 0, 120000, a.cooldown_steps, diag) && ok;
        } else if (mem.key == "beats") {
            if (!mem.value.is_array() || mem.value.size() == 0u || mem.value.size() > ix(keeper_max_beats)) {
                diag.error(mem.value, cat({w, " must be an array of 1 .. ", fmt_int(keeper_max_beats), " beats"}));
                ok = false;
                continue;
            }
            has_beats = true;
            for (std::size_t i = 0; i < mem.value.size(); ++i) {
                AttackBeat b;
                ok = parse_beat(mem.value.at(i), cat({w, "[", fmt_int(static_cast<std::int64_t>(i)), "]"}), b, diag) && ok;
                a.beats.push_back(b);
            }
        } else {
            unknown_key(mem, where, diag);
            ok = false;
        }
    }
    if (!has_id) {
        diag.error(v, cat({where, ".id is required"}));
        ok = false;
    }
    if (!has_beats) {
        diag.error(v, cat({where, ".beats is required"}));
        ok = false;
    }
    if (a.phase_from > a.phase_to) {
        diag.error(v, cat({where, ": phase_from must not exceed phase_to"}));
        ok = false;
    }
    if (a.range_lo > a.range_hi) {
        diag.error(v, cat({where, ": range must be [lo, hi] with lo <= hi"}));
        ok = false;
    }
    return ok;
}

constexpr std::string_view keeper_keys[] = {
    "idea", "chapter", "name", "health", "poise", "height", "walk_speed", "hurt", "phases", "attacks", "float_height",
    "copy_delay_steps", "copy_behind", "toll_every_steps", "toll_quicken_milli", "toll_max_milli", "toll_phase",
    "reward_cores", "reward_sparks",
};
constexpr std::size_t keeper_key_count = sizeof(keeper_keys) / sizeof(keeper_keys[0]);

bool parse_phases(const json::Value& v, std::string_view where, std::vector<PhaseDef>& out, json::Diag& diag) {
    if (!v.is_array() || v.size() == 0u || v.size() > ix(keeper_max_phases)) {
        diag.error(v, cat({where, " must be an array of 1 .. ", fmt_int(keeper_max_phases), " phases"}));
        return false;
    }
    bool ok = true;
    std::vector<PhaseDef> phases;
    for (std::size_t i = 0; i < v.size(); ++i) {
        const json::Value& p = v.at(i);
        const std::string w = cat({where, "[", fmt_int(static_cast<std::int64_t>(i)), "]"});
        PhaseDef ph;
        bool has_below = false;
        if (!p.is_object()) {
            diag.error(p, cat({w, " must be an object {\"below\", \"tell_mult\"}"}));
            ok = false;
            continue;
        }
        for (std::size_t m = 0; m < p.size(); ++m) {
            const json::Member& mem = p.member(m);
            if (mem.key == "below") {
                has_below = read_real(mem.value, cat({w, ".below"}), 0.001f, 1.0f, ph.below, diag);
                ok = has_below && ok;
            } else if (mem.key == "tell_mult") {
                ok = read_real(mem.value, cat({w, ".tell_mult"}), 0.1f, 4.0f, ph.tell_mult, diag) && ok;
            } else {
                unknown_key(mem, w, diag);
                ok = false;
            }
        }
        if (!has_below) {
            diag.error(p, cat({w, ".below is required"}));
            ok = false;
        }
        phases.push_back(ph);
    }
    if (ok) {
        if (phases[0].below != 1.0f) {
            diag.error(v, cat({where, "[0].below must be 1 (the first phase begins with the fight)"}));
            ok = false;
        }
        for (std::size_t i = 1; i < phases.size(); ++i) {
            if (!(phases[i].below < phases[i - 1].below)) {
                diag.error(v, cat({where, ": each phase's below must be lower than the one before"}));
                ok = false;
                break;
            }
        }
    }
    if (ok) out = phases;
    return ok;
}

bool parse_keeper(const json::Value& v, std::string_view where, KeeperDef& d, json::Diag& diag) {
    bool ok = true;
    std::array<std::uint8_t, keeper_key_count> seen = {};
    for (std::size_t m = 0; m < v.size(); ++m) {
        const json::Member& mem = v.member(m);
        const std::string w = cat({where, ".", mem.key});
        for (std::size_t k = 0; k < keeper_key_count; ++k) {
            if (keeper_keys[k] == mem.key) seen[k] = 1;
        }
        if (mem.key == "id") {
            // read by parse_keeper_defs
        } else if (mem.key == "idea") {
            std::string key;
            if (!read_text(mem.value, w, key, diag)) {
                ok = false;
            } else if (!keeper_idea_from_key(key, d.idea)) {
                diag.error(mem.value, cat({w, ": unknown idea '", key, "'"}));
                ok = false;
            }
        } else if (mem.key == "chapter") {
            ok = read_whole(mem.value, w, 1, combat_chapters, d.chapter, diag) && ok;
        } else if (mem.key == "name") {
            const json::Value& n = mem.value;
            if (!n.is_array() || n.size() != 2u || !n.at(0).is_string() || !n.at(1).is_string() ||
                n.at(0).as_string().empty() || n.at(1).as_string().empty()) {
                diag.error(n, cat({w, " must be [\"Turkish\", \"English\"]"}));
                ok = false;
            } else {
                d.name_tr = std::string(n.at(0).as_string());
                d.name_en = std::string(n.at(1).as_string());
            }
        } else if (mem.key == "health") {
            ok = read_real(mem.value, w, 0.1f, 10000.0f, d.health, diag) && ok;
        } else if (mem.key == "poise") {
            ok = read_real(mem.value, w, 0.1f, 10000.0f, d.poise, diag) && ok;
        } else if (mem.key == "height") {
            ok = read_real(mem.value, w, 0.1f, 50.0f, d.height, diag) && ok;
        } else if (mem.key == "walk_speed") {
            ok = read_real(mem.value, w, 0.0f, 30.0f, d.walk_speed, diag) && ok;
        } else if (mem.key == "hurt") {
            const json::Value& h = mem.value;
            if (!h.is_array() || h.size() == 0u || h.size() > ix(combat_max_hurt_boxes)) {
                diag.error(h, cat({w, " must be an array of 1 .. ", fmt_int(combat_max_hurt_boxes), " boxes"}));
                ok = false;
                continue;
            }
            std::vector<FacingBox> boxes;
            for (std::size_t i = 0; i < h.size(); ++i) {
                FacingBox b;
                ok = read_box(h.at(i), cat({w, "[", fmt_int(static_cast<std::int64_t>(i)), "]"}), b, diag) && ok;
                boxes.push_back(b);
            }
            d.hurt = boxes;
        } else if (mem.key == "phases") {
            ok = parse_phases(mem.value, w, d.phases, diag) && ok;
        } else if (mem.key == "attacks") {
            const json::Value& arr = mem.value;
            if (!arr.is_array() || arr.size() == 0u || arr.size() > ix(keeper_max_attacks)) {
                diag.error(arr, cat({w, " must be an array of 1 .. ", fmt_int(keeper_max_attacks), " attacks"}));
                ok = false;
                continue;
            }
            std::vector<AttackDef> attacks;
            for (std::size_t i = 0; i < arr.size(); ++i) {
                AttackDef a;
                ok = parse_attack(arr.at(i), cat({w, "[", fmt_int(static_cast<std::int64_t>(i)), "]"}), a, diag) && ok;
                for (const AttackDef& other : attacks) {
                    if (!a.id.empty() && other.id == a.id) {
                        diag.error(arr.at(i), cat({w, ": a second attack '", a.id, "'"}));
                        ok = false;
                    }
                }
                attacks.push_back(a);
            }
            d.attacks = attacks;
        } else if (mem.key == "float_height") {
            ok = read_real(mem.value, w, 0.0f, 50.0f, d.float_height, diag) && ok;
        } else if (mem.key == "copy_delay_steps") {
            ok = read_whole(mem.value, w, 0, 12000, d.copy_delay_steps, diag) && ok;
        } else if (mem.key == "copy_behind") {
            ok = read_real(mem.value, w, 0.0f, 20.0f, d.copy_behind, diag) && ok;
        } else if (mem.key == "toll_every_steps") {
            ok = read_whole(mem.value, w, 1, 120000, d.toll_every_steps, diag) && ok;
        } else if (mem.key == "toll_quicken_milli") {
            ok = read_whole(mem.value, w, 1000, 10000, d.toll_quicken_milli, diag) && ok;
        } else if (mem.key == "toll_max_milli") {
            ok = read_whole(mem.value, w, 1000, 10000, d.toll_max_milli, diag) && ok;
        } else if (mem.key == "toll_phase") {
            ok = read_whole(mem.value, w, -1, keeper_max_phases - 1, d.toll_phase, diag) && ok;
        } else if (mem.key == "reward_cores") {
            ok = read_whole(mem.value, w, 0, 100, d.reward_cores, diag) && ok;
        } else if (mem.key == "reward_sparks") {
            ok = read_whole(mem.value, w, 0, 100000, d.reward_sparks, diag) && ok;
        } else {
            unknown_key(mem, where, diag);
            ok = false;
        }
    }
    for (std::size_t k = 0; k < keeper_key_count; ++k) {
        if (seen[k] == 0) diag.warn(v, cat({where, ".", keeper_keys[k], " is missing (compiled default used)"}));
    }
    if (!ok) return false;
    // what a keeper needs to fight at all
    if (d.hurt.empty() || d.phases.empty() || d.attacks.empty() || d.name_tr.empty()) {
        diag.error(v, cat({where, " needs a name, hurt boxes, phases and attacks"}));
        return false;
    }
    if (d.toll_phase >= count_of(d.phases.size())) {
        diag.error(v, cat({where, ".toll_phase must be -1 or one of its phases"}));
        ok = false;
    }
    for (const AttackDef& a : d.attacks) {
        if (a.phase_from >= count_of(d.phases.size())) {
            diag.error(v, cat({where, ".attacks.", a.id, ": phase_from names a phase it does not have"}));
            ok = false;
        }
    }
    return ok;
}

// =============================================================================================
// The diffs (tests)
// =============================================================================================

struct Differ {
    std::string out;
    std::int32_t count = 0;
    void add(std::string_view where, std::string_view a, std::string_view b) {
        ++count;
        if (count > 12) return;
        if (!out.empty()) out += "; ";
        out += where;
        out += ' ';
        out += a;
        out += " vs ";
        out += b;
    }
    void real(std::string_view where, float a, float b) {
        if (a != b) add(where, fmt_num(static_cast<double>(a), 6), fmt_num(static_cast<double>(b), 6));
    }
    void whole(std::string_view where, std::int64_t a, std::int64_t b) {
        if (a != b) add(where, fmt_int(a), fmt_int(b));
    }
    void flag(std::string_view where, bool a, bool b) {
        if (a != b) add(where, a ? "true" : "false", b ? "true" : "false");
    }
    void text(std::string_view where, std::string_view a, std::string_view b) {
        if (a != b) add(where, cat({"'", a, "'"}), cat({"'", b, "'"}));
    }
    void box(std::string_view where, const FacingBox& a, const FacingBox& b) {
        real(cat({where, ".x0"}), a.x0, b.x0);
        real(cat({where, ".x1"}), a.x1, b.x1);
        real(cat({where, ".y0"}), a.y0, b.y0);
        real(cat({where, ".y1"}), a.y1, b.y1);
    }
};

void diff_beat(Differ& df, const std::string& w, const AttackBeat& a, const AttackBeat& b) {
    df.whole(cat({w, ".kind"}), static_cast<std::int64_t>(a.kind), static_cast<std::int64_t>(b.kind));
    df.whole(cat({w, ".steps"}), a.steps, b.steps);
    df.flag(cat({w, ".has_box"}), a.has_box, b.has_box);
    df.box(cat({w, ".box"}), a.box, b.box);
    df.box(cat({w, ".box_to"}), a.box_to, b.box_to);
    df.real(cat({w, ".damage"}), a.damage, b.damage);
    df.flag(cat({w, ".heavy"}), a.heavy, b.heavy);
    df.flag(cat({w, ".parryable"}), a.parryable, b.parryable);
    df.real(cat({w, ".parry_poise"}), a.parry_poise, b.parry_poise);
    df.flag(cat({w, ".parry_fills_poise"}), a.parry_fills_poise, b.parry_fills_poise);
    df.flag(cat({w, ".lunge"}), a.lunge, b.lunge);
    df.whole(cat({w, ".move"}), static_cast<std::int64_t>(a.move), static_cast<std::int64_t>(b.move));
    df.real(cat({w, ".speed"}), a.speed, b.speed);
    df.real(cat({w, ".distance"}), a.distance, b.distance);
    df.real(cat({w, ".height"}), a.height, b.height);
    const BeatSpawn& sa = a.spawn;
    const BeatSpawn& sb = b.spawn;
    df.whole(cat({w, ".spawn.kind"}), static_cast<std::int64_t>(sa.kind), static_cast<std::int64_t>(sb.kind));
    df.whole(cat({w, ".spawn.count"}), sa.count, sb.count);
    df.real(cat({w, ".spawn.speed"}), sa.speed, sb.speed);
    df.real(cat({w, ".spawn.fan_deg"}), sa.fan_deg, sb.fan_deg);
    df.real(cat({w, ".spawn.offset.x"}), sa.offset.x, sb.offset.x);
    df.real(cat({w, ".spawn.offset.y"}), sa.offset.y, sb.offset.y);
    df.flag(cat({w, ".spawn.both_ways"}), sa.both_ways, sb.both_ways);
    df.flag(cat({w, ".spawn.at_her"}), sa.at_her, sb.at_her);
    df.real(cat({w, ".spawn.spacing"}), sa.spacing, sb.spacing);
    df.flag(cat({w, ".spawn.from_walls"}), sa.from_walls, sb.from_walls);
    df.flag(cat({w, ".spawn.aimed"}), sa.aimed, sb.aimed);
    df.text(cat({w, ".pose"}), a.pose, b.pose);
    df.flag(cat({w, ".shimmer"}), a.shimmer, b.shimmer);
    df.flag(cat({w, ".chime"}), a.chime, b.chime);
    df.flag(cat({w, ".toll"}), a.toll, b.toll);
}

// =============================================================================================
// The fight
// =============================================================================================

constexpr float dt = body_step_dt;

float half_width(const KeeperDef& d) {
    float hw = 0.0f;
    for (const FacingBox& b : d.hurt) hw = max_of(hw, max_of(abs_of(b.x0), abs_of(b.x1)));
    return hw > 0.0f ? hw : 0.5f;
}

// The x its feet keep between: the gates' inner faces less its half width.
float bound_lo(const KeeperState& k, const KeeperDef& d) {
    return min_of(k.wall_x0 + half_width(d), 0.5f * (k.wall_x0 + k.wall_x1));
}
float bound_hi(const KeeperState& k, const KeeperDef& d) {
    return max_of(k.wall_x1 - half_width(d), 0.5f * (k.wall_x0 + k.wall_x1));
}
float clamp_x(const KeeperState& k, const KeeperDef& d, float x) { return clamp_of(x, bound_lo(k, d), bound_hi(k, d)); }

std::int32_t toward(float from_x, float to_x, std::int32_t keep) {
    if (to_x > from_x + 1.0e-3f) return 1;
    if (to_x < from_x - 1.0e-3f) return -1;
    return keep >= 0 ? 1 : -1;
}

// steps x mult x 1000 / tempo, rounded (or up, for a cap that must not cut a movement short), at least 1 (integer
// thousandths: no float drift decides a step)
std::int32_t scaled_steps(std::int32_t steps, float mult, std::int32_t tempo_milli, bool up = false) {
    const double tempo = static_cast<double>(tempo_milli > 0 ? tempo_milli : 1000);
    const double v = static_cast<double>(steps) * static_cast<double>(mult) * 1000.0 / tempo;
    const std::int32_t r = static_cast<std::int32_t>(up ? std::ceil(v - 1.0e-9) : std::floor(v + 0.5));
    return r < 1 ? 1 : r;
}

float tempo_of(const KeeperState& k) { return static_cast<float>(k.tempo_milli) * 0.001f; }

float tell_mult_of(const KeeperDef& d, const KeeperFramework& fw, std::int32_t phase_index) {
    if (phase_index < 0 || phase_index >= count_of(d.phases.size())) return 1.0f;
    const float m = d.phases[ix(phase_index)].tell_mult;
    if (m >= 0.0f) return m;
    return phase_index == 0 ? 1.0f : fw.phase_tell_mult;
}

// The deepest phase whose `below` the health fraction has reached (phases are ordered by below, highest first).
std::int32_t phase_for(const KeeperDef& d, float health) {
    const float frac = d.health > 0.0f ? health / d.health : 0.0f;
    std::int32_t p = 0;
    for (std::size_t i = 1; i < d.phases.size(); ++i) {
        if (frac <= d.phases[i].below) p = count_of(i);
    }
    return p;
}

const AttackDef* attack_of(const KeeperDef& d, std::int32_t a) {
    if (a < 0 || a >= count_of(d.attacks.size())) return nullptr;
    return &d.attacks[ix(a)];
}

const AttackBeat* beat_of(const KeeperDef& d, std::int32_t a, std::int32_t b) {
    const AttackDef* atk = attack_of(d, a);
    if (atk == nullptr || b < 0 || b >= count_of(atk->beats.size())) return nullptr;
    return &atk->beats[ix(b)];
}

Vec2 centre_of(const KeeperState& k, const KeeperDef& d) { return Vec2{k.feet.x, k.feet.y + 0.5f * d.height}; }

void push_event(CombatEvents& events, CombatEventKind kind, std::uint32_t step, Vec2 at, std::int32_t value) {
    CombatEvent e;
    e.kind = kind;
    e.step = step;
    e.at = at;
    e.target = TargetKind::Keeper;
    e.subject = 0;
    e.value = value;
    events.push(e);
}

std::int32_t roll_idle(KeeperState& k, const KeeperFramework& fw) {
    const std::int32_t lo = min_of(fw.idle_lo_steps, fw.idle_hi_steps);
    const std::int32_t hi = max_of(fw.idle_lo_steps, fw.idle_hi_steps);
    return scaled_steps(k.rng.range_int(lo, hi), 1.0f, k.tempo_milli);
}

void enter_idle(KeeperState& k, const KeeperFramework& fw) {
    k.stage = KeeperStage::Idle;
    k.stage_steps = 0;
    k.attack = -1;
    k.beat = 0;
    k.beat_steps = 0;
    k.beat_length = 0;
    k.beat_done = false;
    k.shimmer = false;
    k.turn_wait = 0;
    k.idle_left = roll_idle(k, fw);
}

void put_attack_away(KeeperState& k) {
    k.attack = -1;
    k.beat = 0;
    k.beat_steps = 0;
    k.beat_length = 0;
    k.beat_done = false;
    k.shimmer = false;
}

void dispel_copy(KeeperState& k) { k.copy = KeeperCopy{}; }

void begin_beat(KeeperState& k, const KeeperDef& d, const KeeperFramework& fw, std::int32_t b) {
    k.beat = b;
    k.beat_steps = 0;
    k.beat_done = false;
    k.beat_from = k.feet;
    k.beat_dir = Vec2{static_cast<float>(k.facing), 0.0f};
    k.beat_travel = 0.0f;
    k.beat_length = keeper_beat_length(k, d, fw, k.attack, b);
}

void kneel(KeeperState& k, std::uint32_t step, Vec2 at, CombatEvents& events) {
    k.stage = KeeperStage::Kneeling;
    k.stage_steps = 0;
    k.poise = 0.0f;
    k.poise_idle = 0;
    put_attack_away(k);
    dispel_copy(k);
    k.falling = k.lift > 0.0f;
    push_event(events, CombatEventKind::KeeperKneel, step, at, 0);
}

void begin_phase_change(KeeperState& k, const KeeperDef& d, std::int32_t to, std::uint32_t step, CombatEvents& events) {
    k.stage = KeeperStage::PhaseChange;
    k.stage_steps = 0;
    k.phase = to;
    k.phase_pending = to;
    k.toll_left = 0;
    put_attack_away(k);
    dispel_copy(k);
    k.falling = d.idea != KeeperIdea::Columns && k.lift > 0.0f;
    push_event(events, CombatEventKind::KeeperPhase, step, centre_of(k, d), to);
}

void fall(KeeperState& k, const KeeperFramework& fw) {
    k.lift = max_of(0.0f, k.lift - fw.fall_speed * dt);
    if (k.lift <= 0.0f) k.falling = false;
}

// The gates' mesh: it rises over gate_rise_steps and sinks over gate_sink_steps from where it was.
void step_gates(KeeperState& k, const KeeperFramework& fw) {
    if (k.gates == GateStage::Rising) {
        ++k.gate_steps;
        const std::int32_t n = max_of(1, fw.gate_rise_steps);
        k.gate_shown = clamp01(static_cast<float>(k.gate_steps) / static_cast<float>(n));
        if (k.gate_steps >= n) {
            k.gates = GateStage::Up;
            k.gate_steps = 0;
            k.gate_shown = 1.0f;
        }
    } else if (k.gates == GateStage::Sinking) {
        ++k.gate_steps;
        const std::int32_t n = max_of(1, fw.gate_sink_steps);
        k.gate_shown = k.gate_from * clamp01(1.0f - static_cast<float>(k.gate_steps) / static_cast<float>(n));
        if (k.gate_steps >= n) {
            k.gates = GateStage::Down;
            k.gate_steps = 0;
            k.gate_shown = 0.0f;
        }
    }
}

// The fight is over or starts over: the wall goes at once, the mesh sinks.
void sink_gates(KeeperState& k, std::uint32_t step, CombatEvents& events) {
    if (k.gates != GateStage::Rising && k.gates != GateStage::Up) return;
    k.gates = GateStage::Sinking;
    k.gate_steps = 0;
    k.gate_from = k.gate_shown;
    k.gates_dirty = true;
    push_event(events, CombatEventKind::GatesSinking, step, Vec2{0.5f * (k.wall_x0 + k.wall_x1), k.floor_y}, 0);
}

// Her distance from it along the floor and whether an attack may be chosen now.
bool attack_available(const KeeperState& k, const AttackDef& a, std::size_t index, float her_dist) {
    if (a.weight <= 0 || k.phase < a.phase_from || k.phase > a.phase_to) return false;
    if (index < k.cooldown.size() && k.cooldown[index] > 0) return false;
    return her_dist >= a.range_lo && her_dist <= a.range_hi;
}

// Idle: the distance from her it keeps. approach_distance when one of its attacks of this phase can be used from
// there, else the nearest distance one can (a keeper with only far attacks keeps its distance; none at all: walk in).
float keep_distance(const KeeperState& k, const KeeperDef& d, const KeeperFramework& fw) {
    const float want = fw.approach_distance;
    float best = want;
    float best_gap = float_big;
    const std::size_t n = min_of(d.attacks.size(), ix(keeper_max_attacks));
    for (std::size_t i = 0; i < n; ++i) {
        const AttackDef& a = d.attacks[i];
        if (a.weight <= 0 || k.phase < a.phase_from || k.phase > a.phase_to) continue;
        const float at = clamp_of(want, a.range_lo, a.range_hi);
        const float gap = abs_of(at - want);
        if (gap < best_gap) {
            best_gap = gap;
            best = at;
        }
    }
    return best;
}

bool any_attack_from(const KeeperState& k, const KeeperDef& d, float her_dist) {
    const std::size_t n = min_of(d.attacks.size(), ix(keeper_max_attacks));
    for (std::size_t i = 0; i < n; ++i) {
        const AttackDef& a = d.attacks[i];
        if (a.weight > 0 && k.phase >= a.phase_from && k.phase <= a.phase_to && her_dist >= a.range_lo &&
            her_dist <= a.range_hi) {
            return true;
        }
    }
    return false;
}

std::int32_t choose_attack(KeeperState& k, const KeeperDef& d, float her_dist) {
    std::int32_t total = 0;
    const std::size_t n = min_of(d.attacks.size(), ix(keeper_max_attacks));
    for (std::size_t i = 0; i < n; ++i) {
        if (attack_available(k, d.attacks[i], i, her_dist)) total += d.attacks[i].weight;
    }
    if (total <= 0) return -1;
    std::int32_t r = static_cast<std::int32_t>(k.rng.below(static_cast<std::uint32_t>(total)));
    for (std::size_t i = 0; i < n; ++i) {
        if (!attack_available(k, d.attacks[i], i, her_dist)) continue;
        if (r < d.attacks[i].weight) return count_of(i);
        r -= d.attacks[i].weight;
    }
    return -1;
}

void start_attack(KeeperState& k, const KeeperDef& d, const KeeperFramework& fw, std::int32_t a, const KeeperStepIn& in) {
    k.stage = KeeperStage::Attacking;
    k.stage_steps = 0;
    k.attack = a;
    k.target = in.her_feet;
    k.turn_wait = 0;
    if (ix(a) < k.cooldown.size()) k.cooldown[ix(a)] = d.attacks[ix(a)].cooldown_steps;
    begin_beat(k, d, fw, 0);
}

// III: where it arrives: `distance` behind her (in front of her when that is beyond a gate), inside its bounds.
float arrival_x(const KeeperState& k, const KeeperDef& d, const KeeperStepIn& in, float distance) {
    const float dist = distance > 0.0f ? distance : d.copy_behind;
    const float facing = in.her_facing < 0 ? -1.0f : 1.0f;
    float x = in.her_feet.x - facing * dist;
    if (x < bound_lo(k, d) || x > bound_hi(k, d)) x = in.her_feet.x + facing * dist;
    return clamp_x(k, d, x);
}

float teleport_distance(const AttackDef& atk, std::int32_t from_beat, float fallback) {
    for (std::size_t i = ix(max_of(0, from_beat)); i < atk.beats.size(); ++i) {
        if (atk.beats[i].move == BeatMove::Teleport) return atk.beats[i].distance > 0.0f ? atk.beats[i].distance : fallback;
    }
    return fallback;
}

void leave_copy(KeeperState& k, const KeeperDef& d, const AttackDef& atk, const KeeperStepIn& in) {
    k.copy = KeeperCopy{};
    k.copy.active = true;
    k.copy.feet = k.feet;
    k.copy.facing = toward(k.feet.x, in.her_feet.x, k.facing);
    k.copy.attack = k.attack;
    k.copy.beat = -1;
    for (std::size_t i = 0; i < atk.beats.size(); ++i) {
        if (atk.beats[i].kind == BeatKind::Active && atk.beats[i].has_box) {
            k.copy.beat = count_of(i);
            break;
        }
    }
    k.copy.beat_steps = 0;
    k.copy.beat_length = k.copy.beat >= 0 ? scaled_steps(atk.beats[ix(k.copy.beat)].steps, 1.0f, k.tempo_milli) : 0;
    k.copy.delay_left = scaled_steps(max_of(1, d.copy_delay_steps), 1.0f, k.tempo_milli);
}

// The copy's step: it waits its delay (its tell), strikes once over its beat, and is gone.
void step_copy(KeeperState& k) {
    KeeperCopy& c = k.copy;
    if (!c.active) return;
    if (c.delay_left > 0) {
        --c.delay_left;
        if (c.delay_left > 0) return;
        if (c.beat < 0) {
            c = KeeperCopy{};   // a copy without a blow only stands its delay
            return;
        }
    }
    ++c.beat_steps;
    if (c.beat_steps > c.beat_length) c = KeeperCopy{};
}

void spawn_volley(const KeeperState& k, const BeatSpawn& sp, const KeeperStepIn& in, KeeperStepOut& out) {
    if (sp.count <= 0) return;
    const std::size_t kind = static_cast<std::size_t>(sp.kind);
    if (kind >= projectile_kind_count) return;
    const ProjectileTuning kt = in.projectiles != nullptr ? in.projectiles->kinds[kind] : projectile_defaults().kinds[kind];
    const float speed = sp.speed >= 0.0f ? sp.speed : kt.speed;   // the world's projectiles keep their own pace
    const bool ground = kt.floor_bound || sp.kind == ProjectileKind::FireColumn;
    const float ground_y = k.floor_y + kt.half.y;
    const Vec2 her_centre{in.her_feet.x, in.her_feet.y + 0.5f * in.her_height};
    const float face = static_cast<float>(k.facing);
    const Vec2 origin{k.feet.x + face * sp.offset.x, ground ? ground_y : k.feet.y + sp.offset.y};
    auto place = [&](Vec2 pos, Vec2 vel) {
        if (out.spawn_count >= combat_max_spawns) return;
        ProjectileSpawn s;
        s.kind = sp.kind;
        s.faction = Faction::Foe;
        s.pos = pos;
        s.vel = vel;
        s.aim = her_centre;
        s.source_kind = TargetKind::Keeper;
        s.source = 0;
        out.spawns[ix(out.spawn_count)] = s;
        ++out.spawn_count;
    };
    if (sp.from_walls) {
        // IV: from both gates toward the middle, `spacing` apart behind the first
        const float lo = k.wall_x0 + kt.half.x;
        const float hi = k.wall_x1 - kt.half.x;
        for (std::int32_t i = 0; i < sp.count; ++i) {
            const float gap = static_cast<float>(i) * sp.spacing;
            place(Vec2{min_of(lo + gap, hi), ground ? ground_y : origin.y}, Vec2{speed, 0.0f});
            place(Vec2{max_of(hi - gap, lo), ground ? ground_y : origin.y}, Vec2{-speed, 0.0f});
        }
        return;
    }
    if (sp.at_her) {
        // II: on the floor under her, `spacing` apart, centred on her x
        const float lo = k.wall_x0 + kt.half.x;
        const float hi = max_of(lo, k.wall_x1 - kt.half.x);
        for (std::int32_t i = 0; i < sp.count; ++i) {
            const float off = (static_cast<float>(i) - 0.5f * static_cast<float>(sp.count - 1)) * sp.spacing;
            const float x = clamp_of(in.her_feet.x + off, lo, hi);
            place(Vec2{x, ground ? ground_y : in.her_feet.y + sp.offset.y}, Vec2{0.0f, 0.0f});
        }
        return;
    }
    if (sp.both_ways) {
        // I: the landing's shock waves, one (or `count`) each way along the floor
        for (std::int32_t i = 0; i < sp.count; ++i) {
            const float back = static_cast<float>(i) * sp.spacing;
            place(Vec2{origin.x + back, origin.y}, Vec2{-speed, 0.0f});
            place(Vec2{origin.x - back, origin.y}, Vec2{speed, 0.0f});
        }
        return;
    }
    Vec2 aim = Vec2{face, 0.0f};
    if (sp.aimed) {
        const Vec2 to_her = her_centre - origin;
        if (length_sq(to_her) > 1.0e-6f) aim = normalized(to_her);
    }
    for (std::int32_t i = 0; i < sp.count; ++i) {
        const float frac = sp.count > 1 ? static_cast<float>(i) / static_cast<float>(sp.count - 1) - 0.5f : 0.0f;
        const Vec2 dir = rotate_deg(aim, sp.fan_deg * frac);
        place(origin, dir * speed);
    }
}

// The first steps of a beat: its turn, its tell's light, its events, its volley, its movement's start.
void beat_starts(KeeperState& k, const KeeperDef& d, const AttackDef& atk, const AttackBeat& b, const KeeperStepIn& in,
                 KeeperStepOut& out, CombatEvents& events) {
    if (b.kind == BeatKind::Tell) {
        k.facing = toward(k.feet.x, in.her_feet.x, k.facing);
        k.turn_wait = 0;
    }
    if (b.chime) leave_copy(k, d, atk, in);
    if (b.shimmer) {
        k.shimmer = true;
        k.shimmer_at = Vec2{arrival_x(k, d, in, teleport_distance(atk, k.beat, d.copy_behind)), k.floor_y};
    }
    if (b.kind == BeatKind::Tell) {
        push_event(events, CombatEventKind::KeeperTell, in.step, b.shimmer ? k.shimmer_at : k.feet, k.attack);
    } else if (b.kind == BeatKind::Active) {
        push_event(events, CombatEventKind::KeeperActive, in.step, k.feet, k.attack);
    }
    if (b.toll) {
        CombatEvent e;
        e.kind = CombatEventKind::KeeperToll;
        e.step = in.step;
        e.at = centre_of(k, d);
        e.target = TargetKind::Keeper;
        e.subject = 0;
        e.value = k.tempo_milli;
        e.flag = false;   // a beat's toll (the bell in its hand): presentation, no quickening
        events.push(e);
    }
    spawn_volley(k, b.spawn, in, out);
    switch (b.move) {
        case BeatMove::Lunge:
            k.beat_dir = Vec2{static_cast<float>(k.facing), 0.0f};
            break;
        case BeatMove::Dive: {
            const Vec2 to = Vec2{clamp_x(k, d, k.target.x), max_of(k.floor_y, k.target.y)} - k.feet;
            k.beat_dir = length_sq(to) > 1.0e-6f ? normalized(to) : Vec2{0.0f, -1.0f};
            break;
        }
        case BeatMove::Teleport:
            if (!k.shimmer) k.shimmer_at = Vec2{arrival_x(k, d, in, b.distance), k.floor_y};
            break;
        default:
            break;
    }
}

// One step of the beat's movement. Leaps and rises follow the beat's progress; lunges and dives move at their speed
// (x the tempo) and end the beat early at a gate, at their distance or at the floor.
void beat_moves(KeeperState& k, const KeeperDef& d, const KeeperFramework& fw, const AttackBeat& b, const KeeperStepIn& in,
                CombatEvents& events) {
    const float t = clamp01(static_cast<float>(k.beat_steps) / static_cast<float>(max_of(1, k.beat_length)));
    const float spd = tempo_of(k);
    const float from_lift = k.beat_from.y - k.floor_y;
    switch (b.move) {
        case BeatMove::None:
            // II is always on the warm air: it climbs back to its float height through its tells and blows (a recovery
            // holds it where it is: after its dive that is the grounded window)
            if (d.idea == KeeperIdea::Columns && !k.falling && b.kind != BeatKind::Recovery) {
                k.lift = move_toward(k.lift, d.float_height, fw.float_rise_speed * spd * dt);
            }
            break;
        case BeatMove::Approach: {
            const float dx = in.her_feet.x - k.feet.x;
            if (abs_of(dx) > b.distance) {
                const float goal = in.her_feet.x - sign_of(dx) * b.distance;
                k.feet.x = clamp_x(k, d, move_toward(k.feet.x, goal, d.walk_speed * spd * dt));
            }
            break;
        }
        case BeatMove::Leap: {
            const float to_x = clamp_x(k, d, k.target.x);
            k.feet.x = lerp(k.beat_from.x, to_x, t);
            k.lift = max_of(0.0f, lerp(from_lift, 0.0f, t) + 4.0f * b.height * t * (1.0f - t));
            break;
        }
        case BeatMove::Lunge: {
            const float remaining = max_of(0.0f, b.distance - k.beat_travel);
            const float want = min_of(b.speed * spd * dt, remaining);
            const float to_x = clamp_x(k, d, k.feet.x + k.beat_dir.x * want);
            const float moved = abs_of(to_x - k.feet.x);
            k.feet.x = to_x;
            k.beat_travel += moved;
            const bool at_gate = k.beat_dir.x < 0.0f ? to_x <= bound_lo(k, d) + 1.0e-5f : to_x >= bound_hi(k, d) - 1.0e-5f;
            if (at_gate || moved + 1.0e-5f < want || k.beat_travel >= b.distance - 1.0e-4f) k.beat_done = true;
            break;
        }
        case BeatMove::Rise:
            k.lift = from_lift + b.height * t;
            break;
        case BeatMove::Sink:
            k.lift = from_lift * (1.0f - t);
            break;
        case BeatMove::Teleport:
            if (k.beat_steps >= k.beat_length) {
                k.feet.x = k.shimmer_at.x;
                k.lift = 0.0f;
                k.falling = false;
                k.facing = toward(k.feet.x, in.her_feet.x, k.facing);
                k.shimmer = false;
                push_event(events, CombatEventKind::KeeperTeleport, in.step, Vec2{k.feet.x, k.floor_y}, k.attack);
            }
            break;
        case BeatMove::Float: {
            const float goal = b.height > 0.0f ? b.height : d.float_height;
            k.lift = move_toward(k.lift, goal, fw.float_rise_speed * spd * dt);
            const float speed = b.speed > 0.0f ? b.speed : d.walk_speed;
            k.feet.x = clamp_x(k, d, move_toward(k.feet.x, in.her_feet.x, speed * spd * dt));
            break;
        }
        case BeatMove::Dive: {
            const Vec2 next = k.feet + k.beat_dir * (b.speed * spd * dt);
            k.feet.x = clamp_x(k, d, next.x);
            k.lift = next.y - k.floor_y;
            if (k.lift <= 0.0f) {
                k.lift = 0.0f;
                k.beat_done = true;
            } else if (k.beat_steps >= k.beat_length) {
                k.falling = true;   // the dive's time ran out above the floor: it drops the rest
            }
            break;
        }
    }
    if (k.falling) fall(k, fw);
}

void step_attack(KeeperState& k, const KeeperDef& d, const KeeperFramework& fw, const KeeperStepIn& in, KeeperStepOut& out,
                 CombatEvents& events) {
    const AttackDef* atk = attack_of(d, k.attack);
    if (atk == nullptr || atk->beats.empty()) {
        enter_idle(k, fw);
        return;
    }
    // the beat that ended on the last step gives way to the next (the state of a step is that step's beat)
    if (k.beat_steps >= k.beat_length || k.beat_done) {
        if (k.beat + 1 >= count_of(atk->beats.size())) {
            enter_idle(k, fw);
            return;
        }
        begin_beat(k, d, fw, k.beat + 1);
    }
    ++k.stage_steps;
    const AttackBeat& b = atk->beats[ix(k.beat)];
    ++k.beat_steps;
    if (k.beat_steps == 1) beat_starts(k, d, *atk, b, in, out, events);
    beat_moves(k, d, fw, b, in, events);
}

void step_idle(KeeperState& k, const KeeperDef& d, const KeeperFramework& fw, const KeeperStepIn& in) {
    ++k.stage_steps;
    const float spd = tempo_of(k);
    const float dx = in.her_feet.x - k.feet.x;
    const std::int32_t want = toward(k.feet.x, in.her_feet.x, k.facing);
    if (want != k.facing) {
        ++k.turn_wait;
        if (k.turn_wait >= fw.turn_steps) {
            k.facing = want;
            k.turn_wait = 0;
        }
    } else {
        k.turn_wait = 0;
    }
    if (k.falling) {
        fall(k, fw);
    } else if (d.idea == KeeperIdea::Columns) {
        // II: it floats over her on the warm air
        k.lift = move_toward(k.lift, d.float_height, fw.float_rise_speed * spd * dt);
        k.feet.x = clamp_x(k, d, move_toward(k.feet.x, in.her_feet.x, d.walk_speed * spd * dt));
    } else {
        k.lift = move_toward(k.lift, 0.0f, fw.fall_speed * dt);
        // it closes in to the distance it keeps; it steps back only when no attack of its can be used from here
        const float keep = keep_distance(k, d, fw);
        const float dist = abs_of(dx);
        const bool closer = dist > keep + 0.05f;
        const bool back = dist < keep - 0.05f && !any_attack_from(k, d, dist);
        if (k.facing == want && (closer || back)) {
            const float side = dx != 0.0f ? sign_of(dx) : static_cast<float>(k.facing);
            k.feet.x = clamp_x(k, d, move_toward(k.feet.x, in.her_feet.x - side * keep, d.walk_speed * spd * dt));
        }
    }
    if (k.idle_left > 0) --k.idle_left;
    if (k.idle_left > 0 || in.her_light_out || k.facing != want) return;
    const std::int32_t a = choose_attack(k, d, abs_of(in.her_feet.x - k.feet.x));
    if (a >= 0) start_attack(k, d, fw, a, in);
}

void step_toll(KeeperState& k, const KeeperDef& d, std::uint32_t step, CombatEvents& events) {
    if (d.toll_phase < 0 || k.phase != d.toll_phase) return;
    if (k.stage != KeeperStage::Idle && k.stage != KeeperStage::Attacking && k.stage != KeeperStage::Kneeling) return;
    if (k.toll_left <= 0) k.toll_left = max_of(1, d.toll_every_steps);
    --k.toll_left;
    if (k.toll_left > 0) return;
    const std::int64_t quick = static_cast<std::int64_t>(k.tempo_milli) * d.toll_quicken_milli / 1000;
    k.tempo_milli = static_cast<std::int32_t>(min_of(quick, static_cast<std::int64_t>(d.toll_max_milli)));
    k.toll_left = max_of(1, d.toll_every_steps);
    CombatEvent e;
    e.kind = CombatEventKind::KeeperToll;
    e.step = step;
    e.at = centre_of(k, d);
    e.target = TargetKind::Keeper;
    e.subject = 0;
    e.value = k.tempo_milli;
    e.flag = true;   // the tower bell: it quickens
    events.push(e);
}

AttackBox attack_box(const AttackBeat& b, float progress, Vec2 origin, std::int32_t facing, Vec2 her_feet) {
    AttackBox ab;
    ab.box = facing_box_world(facing_box_lerp(b.box, b.box_to, progress), origin, facing);
    ab.hit.source = HitSource::FoeAttack;
    ab.hit.from = Faction::Foe;
    ab.hit.damage = b.damage;
    ab.hit.heavy = b.heavy;
    ab.hit.parryable = b.parryable;
    ab.hit.at = box_centre(ab.box);
    ab.hit.dir = Vec2{her_feet.x >= origin.x ? 1.0f : -1.0f, 0.0f};   // from its body toward her
    ab.hit.attacker_facing = facing;
    return ab;
}

// Poise by the framework for her hit's source (HitInfo::poise > 0 has already overridden it).
float source_poise(const KeeperFramework& fw, const HitInfo& hit) {
    switch (hit.source) {
        case HitSource::Strike: return hit.finisher ? fw.poise_per_finisher : fw.poise_per_hit;
        case HitSource::Wave: return fw.poise_per_wave;
        case HitSource::Echo:
        case HitSource::Slam:
        case HitSource::DashBurn:
        case HitSource::Shell:
        case HitSource::Reflected: return fw.poise_per_hit;
        case HitSource::LampRing:
        case HitSource::FoeAttack:
        case HitSource::FoeProjectile:
        case HitSource::Hazard: return 0.0f;
    }
    return 0.0f;
}

void add_poise(KeeperState& k, float amount, HitResult& r) {
    if (amount <= 0.0f) return;
    k.poise += amount;
    k.poise_idle = 0;
    r.poise += amount;
}

}  // namespace boss_detail

// =============================================================================================
// The compiled data (equal to combat.json: native/tests/test_boss.cpp boss_defaults_equal_combat_json)
// =============================================================================================

KeeperFramework keeper_framework_defaults() { return KeeperFramework{}; }

std::vector<KeeperDef> keeper_defaults() {
    using boss_detail::attack;
    using boss_detail::BeatBuild;
    using boss_detail::box4;
    using boss_detail::identity;
    using boss_detail::phase;
    using boss_detail::SpawnBuild;
    std::vector<KeeperDef> v;
    // 5.7 the five keepers (2.5 - 3 x her height): I is the design's own; II - V are [arch] around each one's idea.
    // 10 the five memory guardians: two or three attacks each, 25 sparks.
    // Health and the guardians' bars: the second balance iteration (2026-12-01, PROGRESS "Balance, second
    // iteration") scaled the owner's healths (keepers 20 / 26 / 32 / 38 / 50, guardians 12 - 20, bars 6 - 10) for a
    // competent player at the chapter's gear to need 50 - 150 s for a keeper, 30 - 50 s for a guardian.
    // The balance designer's chapter check (2026-12-02, docs/handoff/reports/balance__chapters.md) measured them in their
    // own chapters' arenas and answered the risk-free wins it found in the data: melee blows chosen only within their
    // reach, close blows over the body and the head, a 12-step re-aim tell, four guardian blows not parryable, IV's press
    // heavy; healths I 118, II 140, III 600, IV 500, V 1200, guardians 110 / 100 / 150 / 200 / 410.
    // Generated from combat.json's "keepers" and "guardians" (keep the two equal: the native test says where they
    // differ).
    {
        KeeperDef d = identity("golge_bekcisi", KeeperKind::Keeper, KeeperIdea::Halberd, 1,
                               "05:17 G\xC3\xB6lge Bek\xC3\xA7isi", "05:17 Shadow Keeper",
                               118.0f, 10.0f, 3.7f);
        d.walk_speed = 1.6f;
        d.hurt = {box4(-0.7f, 0.7f, 0.0f, 3.2f), box4(-0.45f, 0.45f, 3.2f, 3.8f)};
        d.phases = {phase(1.0f, 1.0f), phase(0.5f, 0.85f)};
        d.attacks.push_back(attack("double_halberd", 2, 0, 99, 0.0f, 3.68f, 0, {
                BeatBuild(BeatKind::Tell, 66, "crouch_raise").b,
                BeatBuild(BeatKind::Active, 14, "slash_low").damage(1.0f).parryable(true).box(-0.6f, 2.2f, 1.0f, 2.2f)
                        .to(1.8f, 3.6f, 0.0f, 1.2f).b,
                BeatBuild(BeatKind::Pause, 30, "").b,
                BeatBuild(BeatKind::Tell, 30, "raise_rising").b,
                BeatBuild(BeatKind::Active, 14, "slash_rising").damage(1.0f).parryable(true)
                        .box(1.2f, 3.4f, 0.5f, 1.7f).to(-0.6f, 2.0f, 2.3f, 6.2f).b,
                BeatBuild(BeatKind::Recovery, 24, "recover").b
        }));
        d.attacks.push_back(attack("leap_crack", 4, 0, 99, 0.0f, 30.0f, 0, {
                BeatBuild(BeatKind::Tell, 54, "crouch_cloak_open").b,
                BeatBuild(BeatKind::Move, 120, "leap").move(BeatMove::Leap).height(5.5f).b,
                BeatBuild(BeatKind::Active, 6, "land").damage(2.0f).parryable(false).box(-1.6f, 1.6f, 0.0f, 2.2f)
                        .heavy(true).spawn(SpawnBuild(ProjectileKind::ShockWave, 1).speed(7.0f).both_ways(true)
                        .offset(0.0f, 0.0f).aimed(false).s).b,
                BeatBuild(BeatKind::Recovery, 24, "recover_low").b
        }));
        d.attacks.push_back(attack("lunge", 2, 0, 99, 4.0f, 30.0f, 0, {
                BeatBuild(BeatKind::Tell, 84, "clock_spin").b,
                BeatBuild(BeatKind::Active, 80, "lunge").damage(1.0f).parryable(true).box(0.0f, 1.8f, 0.2f, 2.6f)
                        .move(BeatMove::Lunge).speed(15.0f).distance(10.0f).lunge(true).fills(false).b,
                BeatBuild(BeatKind::Recovery, 30, "recover").b
        }));
        d.attacks.push_back(attack("shadow_orbs", 2, 1, 99, 0.0f, 100.0f, 0, {
                BeatBuild(BeatKind::Tell, 72, "rise_bell").move(BeatMove::Rise).height(2.0f).toll(true).b,
                BeatBuild(BeatKind::Active, 1, "orbs").damage(1.0f).parryable(true)
                        .spawn(SpawnBuild(ProjectileKind::Orb, 3).speed(5.0f).fan(40.0f).offset(0.8f, 3.0f)
                        .aimed(true).s).b,
                BeatBuild(BeatKind::Recovery, 24, "sink").move(BeatMove::Sink).b
        }));
        d.float_height = 3.5f;
        d.copy_delay_steps = 36;
        d.copy_behind = 1.6f;
        d.toll_every_steps = 720;
        d.toll_quicken_milli = 1080;
        d.toll_max_milli = 1400;
        d.toll_phase = -1;
        d.reward_cores = 1;
        d.reward_sparks = 40;
        v.push_back(d);
    }
    {
        KeeperDef d = identity("kizil_ruzgar", KeeperKind::Keeper, KeeperIdea::Columns, 2,
                               "K\xC4\xB1z\xC4\xB1l R\xC3\xBCzg\xC3\xA2r", "The Red Wind",
                               140.0f, 12.0f, 3.4f);
        d.walk_speed = 1.6f;
        d.hurt = {box4(-0.8f, 0.8f, 0.0f, 2.6f)};
        d.phases = {phase(1.0f, 1.0f), phase(0.5f, 0.85f)};
        d.attacks.push_back(attack("fire_columns", 3, 0, 99, 0.0f, 100.0f, 0, {
                BeatBuild(BeatKind::Tell, 60, "arms_down_glow").move(BeatMove::Float).speed(4.5f).b,
                BeatBuild(BeatKind::Active, 1, "columns").damage(1.0f).parryable(true)
                        .spawn(SpawnBuild(ProjectileKind::FireColumn, 3).at_her(true).spacing(2.5f).s).b,
                BeatBuild(BeatKind::Recovery, 90, "recover").b
        }));
        d.attacks.push_back(attack("ember_rain", 2, 0, 99, 0.0f, 100.0f, 0, {
                BeatBuild(BeatKind::Tell, 57, "wings_open").move(BeatMove::Float).speed(4.5f).b,
                BeatBuild(BeatKind::Active, 1, "embers").damage(1.0f).parryable(true)
                        .spawn(SpawnBuild(ProjectileKind::KeeperEmber, 5).speed(4.0f).fan(100.0f).offset(0.0f, 0.5f)
                        .aimed(true).s).b,
                BeatBuild(BeatKind::Recovery, 72, "recover").b
        }));
        d.attacks.push_back(attack("gust_dive", 2, 1, 99, 0.0f, 8.0f, 0, {
                BeatBuild(BeatKind::Tell, 54, "tuck").b,
                BeatBuild(BeatKind::Active, 108, "dive").damage(1.0f).parryable(true).box(-0.8f, 0.8f, 0.0f, 2.0f)
                        .move(BeatMove::Dive).speed(10.0f).b,
                BeatBuild(BeatKind::Recovery, 120, "grounded").b
        }));
        d.float_height = 3.5f;
        d.copy_delay_steps = 36;
        d.copy_behind = 1.6f;
        d.toll_every_steps = 720;
        d.toll_quicken_milli = 1080;
        d.toll_max_milli = 1400;
        d.toll_phase = -1;
        d.reward_cores = 1;
        d.reward_sparks = 40;
        v.push_back(d);
    }
    {
        KeeperDef d = identity("can_golgesi", KeeperKind::Keeper, KeeperIdea::Copies, 3,
                               "\xC3\x87" "an G\xC3\xB6lgesi", "The Bell's Shadow",
                               600.0f, 14.0f, 3.6f);
        d.walk_speed = 1.6f;
        d.hurt = {box4(-0.7f, 0.7f, 0.0f, 3.0f), box4(-0.5f, 0.5f, 3.0f, 3.6f)};
        d.phases = {phase(1.0f, 1.0f), phase(0.5f, 0.85f)};
        d.attacks.push_back(attack("chime_arrival", 3, 0, 99, 0.0f, 100.0f, 0, {
                BeatBuild(BeatKind::Tell, 48, "bell_raise").chime(true).b,
                BeatBuild(BeatKind::Tell, 30, "fade").shimmer(true).b,
                BeatBuild(BeatKind::Move, 1, "arrive").move(BeatMove::Teleport).distance(1.6f).b,
                BeatBuild(BeatKind::Active, 10, "slash").damage(1.0f).parryable(true).box(0.3f, 1.8f, 0.8f, 2.0f)
                        .to(1.0f, 2.6f, 0.0f, 1.2f).b,
                BeatBuild(BeatKind::Recovery, 42, "recover").b
        }));
        d.attacks.push_back(attack("bell_slam", 2, 0, 99, 0.0f, 2.88f, 0, {
                BeatBuild(BeatKind::Tell, 48, "bell_lift").b,
                BeatBuild(BeatKind::Tell, 12, "bell_lift").b,
                BeatBuild(BeatKind::Active, 10, "slam").damage(1.0f).parryable(true).box(-0.7f, 2.8f, 1.2f, 6.0f)
                        .to(0.0f, 2.8f, 0.0f, 1.2f).b,
                BeatBuild(BeatKind::Recovery, 42, "recover").b
        }));
        d.attacks.push_back(attack("ring_wave", 2, 1, 99, 0.0f, 100.0f, 0, {
                BeatBuild(BeatKind::Tell, 54, "bell_ring").toll(true).b,
                BeatBuild(BeatKind::Active, 1, "ring").damage(1.0f).parryable(true)
                        .spawn(SpawnBuild(ProjectileKind::ShockWave, 1).speed(6.0f).both_ways(true).aimed(false).s).b,
                BeatBuild(BeatKind::Recovery, 42, "recover").b
        }));
        d.float_height = 3.5f;
        d.copy_delay_steps = 36;
        d.copy_behind = 1.6f;
        d.toll_every_steps = 720;
        d.toll_quicken_milli = 1080;
        d.toll_max_milli = 1400;
        d.toll_phase = -1;
        d.reward_cores = 1;
        d.reward_sparks = 40;
        v.push_back(d);
    }
    {
        KeeperDef d = identity("cark_ustasi", KeeperKind::Keeper, KeeperIdea::Saws, 4,
                               "\xC3\x87" "ark Ustas\xC4\xB1", "The Gear Master",
                               500.0f, 16.0f, 3.5f);
        d.walk_speed = 1.6f;
        d.hurt = {box4(-0.8f, 0.8f, 0.0f, 3.0f)};
        d.phases = {phase(1.0f, 1.0f), phase(0.5f, 0.85f)};
        d.attacks.push_back(attack("saw_wheels", 3, 0, 0, 0.0f, 100.0f, 240, {
                BeatBuild(BeatKind::Tell, 48, "lever_pull").b,
                BeatBuild(BeatKind::Active, 1, "saws").damage(1.0f).parryable(true)
                        .spawn(SpawnBuild(ProjectileKind::Saw, 1).speed(6.0f).from_walls(true).aimed(false).s).b,
                BeatBuild(BeatKind::Recovery, 36, "recover").b
        }));
        d.attacks.push_back(attack("spanner_throw", 2, 0, 99, 2.0f, 30.0f, 0, {
                BeatBuild(BeatKind::Tell, 57, "wind_up").b,
                BeatBuild(BeatKind::Active, 1, "throw").damage(1.0f).parryable(true)
                        .spawn(SpawnBuild(ProjectileKind::Spanner, 2).speed(8.0f).fan(12.0f).offset(0.6f, 2.4f)
                        .aimed(true).s).b,
                BeatBuild(BeatKind::Recovery, 36, "recover").b
        }));
        d.attacks.push_back(attack("gear_press", 2, 0, 99, 0.0f, 3.08f, 0, {
                BeatBuild(BeatKind::Tell, 54, "press_raise").b,
                BeatBuild(BeatKind::Tell, 12, "press_raise").b,
                BeatBuild(BeatKind::Active, 12, "press").damage(1.0f).heavy(true).parryable(true).box(-0.7f, 1.6f, 0.4f, 5.4f)
                        .to(0.8f, 3.0f, 0.0f, 1.0f).b,
                BeatBuild(BeatKind::Recovery, 48, "recover").b
        }));
        d.attacks.push_back(attack("saw_pairs", 3, 1, 99, 0.0f, 100.0f, 240, {
                BeatBuild(BeatKind::Tell, 48, "lever_pull").b,
                BeatBuild(BeatKind::Active, 1, "saws").damage(1.0f).parryable(true)
                        .spawn(SpawnBuild(ProjectileKind::Saw, 2).speed(6.5f).from_walls(true).spacing(2.0f)
                        .aimed(false).s).b,
                BeatBuild(BeatKind::Recovery, 36, "recover").b
        }));
        d.float_height = 3.5f;
        d.copy_delay_steps = 36;
        d.copy_behind = 1.6f;
        d.toll_every_steps = 720;
        d.toll_quicken_milli = 1080;
        d.toll_max_milli = 1400;
        d.toll_phase = -1;
        d.reward_cores = 1;
        d.reward_sparks = 40;
        v.push_back(d);
    }
    {
        KeeperDef d = identity("gundondunun_golgesi", KeeperKind::Keeper, KeeperIdea::Composite, 5,
                               "G\xC3\xBCnd\xC3\xB6nd\xC3\xBC'n\xC3\xBCn G\xC3\xB6lgesi", "The Shadow of the Sunturn",
                               1200.0f, 18.0f, 3.9f);
        d.walk_speed = 1.6f;
        d.hurt = {box4(-0.8f, 0.8f, 0.0f, 3.3f), box4(-0.5f, 0.5f, 3.3f, 3.9f)};
        d.phases = {phase(1.0f, 1.0f), phase(0.66f, 0.85f), phase(0.33f, 0.85f)};
        d.attacks.push_back(attack("double_halberd", 3, 0, 99, 0.0f, 3.68f, 0, {
                BeatBuild(BeatKind::Tell, 66, "crouch_raise").b,
                BeatBuild(BeatKind::Active, 14, "slash_low").damage(1.0f).parryable(true).box(-0.6f, 2.2f, 1.0f, 2.2f)
                        .to(1.8f, 3.6f, 0.0f, 1.2f).b,
                BeatBuild(BeatKind::Pause, 48, "").b,
                BeatBuild(BeatKind::Tell, 30, "raise_rising").b,
                BeatBuild(BeatKind::Active, 14, "slash_rising").damage(1.0f).parryable(true)
                        .box(1.2f, 3.4f, 0.5f, 1.7f).to(-0.6f, 2.0f, 2.3f, 6.4f).b,
                BeatBuild(BeatKind::Recovery, 36, "recover").b
        }));
        d.attacks.push_back(attack("lunge", 2, 0, 99, 4.0f, 30.0f, 0, {
                BeatBuild(BeatKind::Tell, 84, "clock_spin").b,
                BeatBuild(BeatKind::Active, 80, "lunge").damage(1.0f).parryable(true).box(0.0f, 1.8f, 0.2f, 2.6f)
                        .move(BeatMove::Lunge).speed(15.0f).distance(10.0f).lunge(true).fills(false).b,
                BeatBuild(BeatKind::Recovery, 42, "recover").b
        }));
        d.attacks.push_back(attack("fire_columns", 2, 1, 99, 0.0f, 100.0f, 0, {
                BeatBuild(BeatKind::Tell, 60, "arms_down_glow").b,
                BeatBuild(BeatKind::Active, 1, "columns").damage(1.0f).parryable(true)
                        .spawn(SpawnBuild(ProjectileKind::FireColumn, 3).at_her(true).spacing(2.5f).s).b,
                BeatBuild(BeatKind::Recovery, 42, "recover").b
        }));
        d.attacks.push_back(attack("chime_arrival", 2, 1, 99, 0.0f, 100.0f, 0, {
                BeatBuild(BeatKind::Tell, 48, "bell_raise").chime(true).b,
                BeatBuild(BeatKind::Tell, 30, "fade").shimmer(true).b,
                BeatBuild(BeatKind::Move, 1, "arrive").move(BeatMove::Teleport).distance(1.6f).b,
                BeatBuild(BeatKind::Active, 10, "slash").damage(1.0f).parryable(true).box(0.3f, 1.8f, 0.8f, 2.0f)
                        .to(1.0f, 2.6f, 0.0f, 1.2f).b,
                BeatBuild(BeatKind::Recovery, 42, "recover").b
        }));
        d.attacks.push_back(attack("shadow_orbs", 2, 2, 99, 0.0f, 100.0f, 0, {
                BeatBuild(BeatKind::Tell, 72, "rise_bell").move(BeatMove::Rise).height(2.0f).toll(true).b,
                BeatBuild(BeatKind::Active, 1, "orbs").damage(1.0f).parryable(true)
                        .spawn(SpawnBuild(ProjectileKind::Orb, 3).speed(5.0f).fan(40.0f).offset(0.8f, 3.0f)
                        .aimed(true).s).b,
                BeatBuild(BeatKind::Recovery, 36, "sink").move(BeatMove::Sink).b
        }));
        d.float_height = 3.5f;
        d.copy_delay_steps = 36;
        d.copy_behind = 1.6f;
        d.toll_every_steps = 720;
        d.toll_quicken_milli = 1080;
        d.toll_max_milli = 1400;
        d.toll_phase = 2;
        d.reward_cores = 1;
        d.reward_sparks = 40;
        v.push_back(d);
    }
    {
        KeeperDef d = identity("muhafiz_saatli", KeeperKind::Guardian, KeeperIdea::Halberd, 1,
                               "Saatli'nin An\xC4\xB1 Muhaf\xC4\xB1z\xC4\xB1", "The Memory Guardian of Saatli",
                               110.0f, 10.0f, 2.6f);
        d.walk_speed = 1.6f;
        d.hurt = {box4(-0.5f, 0.5f, 0.0f, 2.4f)};
        d.phases = {phase(1.0f, 1.0f)};
        d.attacks.push_back(attack("swipe", 3, 0, 99, 0.0f, 2.28f, 0, {
                BeatBuild(BeatKind::Tell, 36, "swipe_raise").b,
                BeatBuild(BeatKind::Tell, 12, "swipe_raise").b,
                BeatBuild(BeatKind::Active, 10, "swipe").damage(1.0f).parryable(true).box(-0.6f, 1.6f, 0.6f, 4.8f)
                        .to(0.8f, 2.2f, 0.0f, 1.2f).b,
                BeatBuild(BeatKind::Recovery, 36, "recover").b
        }));
        d.attacks.push_back(attack("hop_slam", 2, 0, 99, 0.0f, 20.0f, 0, {
                BeatBuild(BeatKind::Tell, 48, "crouch").b,
                BeatBuild(BeatKind::Active, 60, "leap").damage(1.0f).parryable(false).box(-0.7f, 0.7f, 2.0f, 4.4f)
                        .move(BeatMove::Leap).height(2.0f).b,
                BeatBuild(BeatKind::Active, 6, "land").damage(1.0f).parryable(false).box(-1.2f, 1.2f, 0.0f, 2.0f).b,
                BeatBuild(BeatKind::Recovery, 42, "recover").b
        }));
        d.float_height = 3.5f;
        d.copy_delay_steps = 36;
        d.copy_behind = 1.6f;
        d.toll_every_steps = 720;
        d.toll_quicken_milli = 1080;
        d.toll_max_milli = 1400;
        d.toll_phase = -1;
        d.reward_cores = 0;   // the director (2026-12-01): the dungeon's core is the Memory Bell's
        d.reward_sparks = 25;
        v.push_back(d);
    }
    {
        KeeperDef d = identity("muhafiz_kapadokya", KeeperKind::Guardian, KeeperIdea::Columns, 2,
                               "Kapadokya'n\xC4\xB1n An\xC4\xB1 Muhaf\xC4\xB1z\xC4\xB1", "The Memory Guardian of Cappadocia",
                               100.0f, 11.0f, 2.6f);
        d.walk_speed = 1.6f;
        d.hurt = {box4(-0.55f, 0.55f, 0.0f, 2.2f)};
        d.phases = {phase(1.0f, 1.0f)};
        d.attacks.push_back(attack("ember_toss", 2, 0, 99, 0.0f, 100.0f, 0, {
                BeatBuild(BeatKind::Tell, 48, "wings_open").move(BeatMove::Float).speed(4.5f).b,
                BeatBuild(BeatKind::Active, 1, "embers").damage(1.0f).parryable(true)
                        .spawn(SpawnBuild(ProjectileKind::KeeperEmber, 3).speed(4.5f).fan(40.0f).offset(0.4f, 1.6f)
                        .aimed(true).s).b,
                BeatBuild(BeatKind::Recovery, 36, "recover").b
        }));
        d.attacks.push_back(attack("fire_columns", 2, 0, 99, 0.0f, 100.0f, 0, {
                BeatBuild(BeatKind::Tell, 60, "arms_down_glow").move(BeatMove::Float).speed(4.5f).b,
                BeatBuild(BeatKind::Active, 1, "columns").damage(1.0f).parryable(true)
                        .spawn(SpawnBuild(ProjectileKind::FireColumn, 1).at_her(true).spacing(0.0f).s).b,
                BeatBuild(BeatKind::Recovery, 42, "recover").b
        }));
        d.attacks.push_back(attack("swipe", 2, 0, 99, 0.0f, 2.28f, 0, {
                BeatBuild(BeatKind::Tell, 36, "swipe_raise").move(BeatMove::Sink).b,
                BeatBuild(BeatKind::Tell, 12, "swipe_raise").move(BeatMove::Sink).b,
                BeatBuild(BeatKind::Active, 10, "swipe").damage(1.0f).parryable(false).box(-0.6f, 1.6f, 0.6f, 4.8f)
                        .to(0.8f, 2.2f, 0.0f, 1.2f).b,
                BeatBuild(BeatKind::Recovery, 36, "recover").b
        }));
        d.float_height = 2.5f;
        d.copy_delay_steps = 36;
        d.copy_behind = 1.6f;
        d.toll_every_steps = 720;
        d.toll_quicken_milli = 1080;
        d.toll_max_milli = 1400;
        d.toll_phase = -1;
        d.reward_cores = 0;   // the director (2026-12-01): the dungeon's core is the Memory Bell's
        d.reward_sparks = 25;
        v.push_back(d);
    }
    {
        KeeperDef d = identity("muhafiz_kyoto", KeeperKind::Guardian, KeeperIdea::Copies, 3,
                               "Kyoto'nun An\xC4\xB1 Muhaf\xC4\xB1z\xC4\xB1", "The Memory Guardian of Kyoto",
                               150.0f, 16.0f, 2.6f);
        d.walk_speed = 1.6f;
        d.hurt = {box4(-0.5f, 0.5f, 0.0f, 2.4f)};
        d.phases = {phase(1.0f, 1.0f)};
        d.attacks.push_back(attack("chime_arrival", 2, 0, 99, 0.0f, 100.0f, 0, {
                BeatBuild(BeatKind::Tell, 48, "bell_raise").chime(true).b,
                BeatBuild(BeatKind::Tell, 30, "fade").shimmer(true).b,
                BeatBuild(BeatKind::Move, 1, "arrive").move(BeatMove::Teleport).distance(1.6f).b,
                BeatBuild(BeatKind::Active, 10, "slash").damage(1.0f).parryable(true).box(0.3f, 1.6f, 0.6f, 1.8f)
                        .to(0.8f, 2.2f, 0.0f, 1.2f).b,
                BeatBuild(BeatKind::Recovery, 42, "recover").b
        }));
        d.attacks.push_back(attack("swipe", 2, 0, 99, 0.0f, 2.28f, 0, {
                BeatBuild(BeatKind::Tell, 36, "swipe_raise").b,
                BeatBuild(BeatKind::Tell, 12, "swipe_raise").b,
                BeatBuild(BeatKind::Active, 10, "swipe").damage(1.0f).parryable(false).box(-0.6f, 1.6f, 0.6f, 4.8f)
                        .to(0.8f, 2.2f, 0.0f, 1.2f).b,
                BeatBuild(BeatKind::Recovery, 36, "recover").b
        }));
        d.attacks.push_back(attack("ring_wave", 2, 0, 99, 0.0f, 100.0f, 0, {
                BeatBuild(BeatKind::Tell, 54, "bell_ring").toll(true).b,
                BeatBuild(BeatKind::Active, 1, "ring").damage(1.0f).parryable(true)
                        .spawn(SpawnBuild(ProjectileKind::ShockWave, 1).speed(5.5f).both_ways(true).aimed(false).s).b,
                BeatBuild(BeatKind::Recovery, 42, "recover").b
        }));
        d.float_height = 3.5f;
        d.copy_delay_steps = 42;
        d.copy_behind = 1.4f;
        d.toll_every_steps = 720;
        d.toll_quicken_milli = 1080;
        d.toll_max_milli = 1400;
        d.toll_phase = -1;
        d.reward_cores = 0;   // the director (2026-12-01): the dungeon's core is the Memory Bell's
        d.reward_sparks = 25;
        v.push_back(d);
    }
    {
        KeeperDef d = identity("muhafiz_prag", KeeperKind::Guardian, KeeperIdea::Saws, 4,
                               "Prag'\xC4\xB1n An\xC4\xB1 Muhaf\xC4\xB1z\xC4\xB1", "The Memory Guardian of Prague",
                               200.0f, 13.0f, 2.6f);
        d.walk_speed = 1.6f;
        d.hurt = {box4(-0.55f, 0.55f, 0.0f, 2.3f)};
        d.phases = {phase(1.0f, 1.0f)};
        d.attacks.push_back(attack("saw_wheels", 2, 0, 99, 0.0f, 100.0f, 240, {
                BeatBuild(BeatKind::Tell, 48, "lever_pull").b,
                BeatBuild(BeatKind::Active, 1, "saws").damage(1.0f).parryable(true)
                        .spawn(SpawnBuild(ProjectileKind::Saw, 1).speed(5.5f).from_walls(true).aimed(false).s).b,
                BeatBuild(BeatKind::Recovery, 36, "recover").b
        }));
        d.attacks.push_back(attack("spanner_throw", 2, 0, 99, 2.0f, 30.0f, 0, {
                BeatBuild(BeatKind::Tell, 48, "wind_up").b,
                BeatBuild(BeatKind::Active, 1, "throw").damage(1.0f).parryable(true)
                        .spawn(SpawnBuild(ProjectileKind::Spanner, 1).speed(7.5f).offset(0.5f, 1.8f).aimed(true).s).b,
                BeatBuild(BeatKind::Recovery, 36, "recover").b
        }));
        d.attacks.push_back(attack("gear_press", 2, 0, 99, 0.0f, 2.48f, 0, {
                BeatBuild(BeatKind::Tell, 48, "press_raise").b,
                BeatBuild(BeatKind::Tell, 12, "press_raise").b,
                BeatBuild(BeatKind::Active, 12, "press").damage(1.0f).heavy(true).parryable(false).box(-0.6f, 1.3f, 0.3f, 4.6f)
                        .to(0.6f, 2.4f, 0.0f, 0.9f).b,
                BeatBuild(BeatKind::Recovery, 42, "recover").b
        }));
        d.float_height = 3.5f;
        d.copy_delay_steps = 36;
        d.copy_behind = 1.6f;
        d.toll_every_steps = 720;
        d.toll_quicken_milli = 1080;
        d.toll_max_milli = 1400;
        d.toll_phase = -1;
        d.reward_cores = 0;   // the director (2026-12-01): the dungeon's core is the Memory Bell's
        d.reward_sparks = 25;
        v.push_back(d);
    }
    {
        KeeperDef d = identity("muhafiz_kuzey", KeeperKind::Guardian, KeeperIdea::Halberd, 5,
                               "Kuzey'in An\xC4\xB1 Muhaf\xC4\xB1z\xC4\xB1", "The Memory Guardian of the North",
                               410.0f, 14.0f, 2.8f);
        d.walk_speed = 1.6f;
        d.hurt = {box4(-0.55f, 0.55f, 0.0f, 2.6f)};
        d.phases = {phase(1.0f, 1.0f), phase(0.5f, 0.85f)};
        d.attacks.push_back(attack("single_slash", 3, 0, 99, 0.0f, 2.88f, 0, {
                BeatBuild(BeatKind::Tell, 45, "crouch_raise").b,
                BeatBuild(BeatKind::Tell, 12, "crouch_raise").b,
                BeatBuild(BeatKind::Active, 12, "slash_low").damage(1.0f).heavy(true).parryable(false).box(-0.6f, 1.9f, 0.8f, 5.0f)
                        .to(1.4f, 2.8f, 0.0f, 1.2f).b,
                BeatBuild(BeatKind::Recovery, 36, "recover").b
        }));
        d.attacks.push_back(attack("lunge", 2, 0, 99, 4.0f, 30.0f, 0, {
                BeatBuild(BeatKind::Tell, 72, "clock_spin").b,
                BeatBuild(BeatKind::Active, 80, "lunge").damage(1.0f).parryable(true).box(0.0f, 1.8f, 0.2f, 2.6f)
                        .move(BeatMove::Lunge).speed(12.0f).distance(8.0f).lunge(true).fills(false).b,
                BeatBuild(BeatKind::Recovery, 42, "recover").b
        }));
        d.attacks.push_back(attack("shadow_orbs", 2, 1, 99, 0.0f, 100.0f, 0, {
                BeatBuild(BeatKind::Tell, 72, "rise_bell").move(BeatMove::Rise).height(2.0f).toll(true).b,
                BeatBuild(BeatKind::Active, 1, "orbs").damage(1.0f).parryable(true)
                        .spawn(SpawnBuild(ProjectileKind::Orb, 2).speed(5.0f).fan(30.0f).offset(0.8f, 3.0f)
                        .aimed(true).s).b,
                BeatBuild(BeatKind::Recovery, 36, "sink").move(BeatMove::Sink).b
        }));
        d.float_height = 3.5f;
        d.copy_delay_steps = 36;
        d.copy_behind = 1.6f;
        d.toll_every_steps = 720;
        d.toll_quicken_milli = 1080;
        d.toll_max_milli = 1400;
        d.toll_phase = -1;
        d.reward_cores = 0;   // the director (2026-12-01): the dungeon's core is the Memory Bell's
        d.reward_sparks = 25;
        v.push_back(d);
    }
    return v;
}

// =============================================================================================
// The loaders
// =============================================================================================

bool parse_keeper_framework(const json::Value& v, KeeperFramework& out, json::Diag& diag) {
    using boss_detail::framework_field_count;
    using boss_detail::framework_fields;
    if (!v.is_object()) {
        diag.error(v, "keeper_framework must be an object");
        return false;
    }
    bool ok = true;
    std::array<std::uint8_t, framework_field_count> seen = {};
    KeeperFramework next = out;
    for (std::size_t m = 0; m < v.size(); ++m) {
        const json::Member& mem = v.member(m);
        if (mem.key == "about") continue;
        std::size_t fi = framework_field_count;
        for (std::size_t i = 0; i < framework_field_count; ++i) {
            if (framework_fields[i].key == mem.key) fi = i;
        }
        if (fi == framework_field_count) {
            boss_detail::unknown_key(mem, "keeper_framework", diag);
            ok = false;
            continue;
        }
        const boss_detail::FrameworkField& f = framework_fields[fi];
        const std::string where = cat({"keeper_framework.", mem.key});
        if (f.kind == boss_detail::FieldKind::Whole) {
            std::int32_t value = 0;
            if (boss_detail::read_whole(mem.value, where, static_cast<std::int32_t>(f.lo), static_cast<std::int32_t>(f.hi),
                                        value, diag)) {
                next.*(f.whole) = value;
                seen[fi] = 1;
            } else {
                ok = false;
            }
        } else {
            float value = 0.0f;
            if (boss_detail::read_real(mem.value, where, f.lo, f.hi, value, diag)) {
                next.*(f.real) = value;
                seen[fi] = 1;
            } else {
                ok = false;
            }
        }
    }
    for (std::size_t i = 0; i < framework_field_count; ++i) {
        if (seen[i] == 0) diag.warn(v, cat({"keeper_framework.", framework_fields[i].key, " is missing (compiled default used)"}));
    }
    if (next.idle_lo_steps > next.idle_hi_steps) {
        diag.error(v, "keeper_framework: idle_lo_steps must not exceed idle_hi_steps");
        ok = false;
    }
    if (ok) out = next;
    return ok;
}

bool parse_keeper_defs(const json::Value& v, KeeperKind kind, std::vector<KeeperDef>& out, json::Diag& diag) {
    const std::string_view section = kind == KeeperKind::Keeper ? "keepers" : "guardians";
    if (!v.is_array()) {
        diag.error(v, cat({section, " must be an array of keepers"}));
        return false;
    }
    const std::vector<KeeperDef> compiled = keeper_defaults();
    bool ok = true;
    const std::size_t first = out.size();
    for (std::size_t i = 0; i < v.size(); ++i) {
        const json::Value& o = v.at(i);
        const std::string where = cat({section, "[", fmt_int(static_cast<std::int64_t>(i)), "]"});
        if (!o.is_object()) {
            diag.error(o, cat({where, " must be an object"}));
            ok = false;
            continue;
        }
        const json::Value* idv = o.find("id");
        if (idv == nullptr || !idv->is_string() || !is_valid_id(idv->as_string())) {
            diag.error(o, cat({where, ".id is required ([a-z0-9_]+)"}));
            ok = false;
            continue;
        }
        const std::string id(idv->as_string());
        for (std::size_t j = first; j < out.size(); ++j) {
            if (out[j].id == id) {
                diag.error(o, cat({where, ": a second keeper '", id, "'"}));
                ok = false;
            }
        }
        KeeperDef d;
        bool based = false;
        for (const KeeperDef& c : compiled) {
            if (c.id == id && c.kind == kind) {
                d = c;
                based = true;
                break;
            }
        }
        if (!based) {
            d = KeeperDef{};
            d.id = id;
        }
        d.kind = kind;
        ok = boss_detail::parse_keeper(o, cat({section, ".", id}), d, diag) && ok;
        out.push_back(d);
    }
    return ok;
}

std::string keeper_def_diff(const KeeperDef& a, const KeeperDef& b) {
    boss_detail::Differ df;
    const std::string w = a.id == b.id ? a.id : cat({a.id, "/", b.id});
    df.text(cat({w, ".id"}), a.id, b.id);
    df.whole(cat({w, ".kind"}), static_cast<std::int64_t>(a.kind), static_cast<std::int64_t>(b.kind));
    df.whole(cat({w, ".idea"}), static_cast<std::int64_t>(a.idea), static_cast<std::int64_t>(b.idea));
    df.whole(cat({w, ".chapter"}), a.chapter, b.chapter);
    df.text(cat({w, ".name_tr"}), a.name_tr, b.name_tr);
    df.text(cat({w, ".name_en"}), a.name_en, b.name_en);
    df.real(cat({w, ".health"}), a.health, b.health);
    df.real(cat({w, ".poise"}), a.poise, b.poise);
    df.real(cat({w, ".height"}), a.height, b.height);
    df.real(cat({w, ".walk_speed"}), a.walk_speed, b.walk_speed);
    df.whole(cat({w, ".hurt.size"}), static_cast<std::int64_t>(a.hurt.size()), static_cast<std::int64_t>(b.hurt.size()));
    for (std::size_t i = 0; i < a.hurt.size() && i < b.hurt.size(); ++i) {
        df.box(cat({w, ".hurt[", fmt_int(static_cast<std::int64_t>(i)), "]"}), a.hurt[i], b.hurt[i]);
    }
    df.whole(cat({w, ".phases.size"}), static_cast<std::int64_t>(a.phases.size()), static_cast<std::int64_t>(b.phases.size()));
    for (std::size_t i = 0; i < a.phases.size() && i < b.phases.size(); ++i) {
        const std::string p = cat({w, ".phases[", fmt_int(static_cast<std::int64_t>(i)), "]"});
        df.real(cat({p, ".below"}), a.phases[i].below, b.phases[i].below);
        df.real(cat({p, ".tell_mult"}), a.phases[i].tell_mult, b.phases[i].tell_mult);
    }
    df.whole(cat({w, ".attacks.size"}), static_cast<std::int64_t>(a.attacks.size()), static_cast<std::int64_t>(b.attacks.size()));
    for (std::size_t i = 0; i < a.attacks.size() && i < b.attacks.size(); ++i) {
        const AttackDef& x = a.attacks[i];
        const AttackDef& y = b.attacks[i];
        const std::string p = cat({w, ".attacks[", fmt_int(static_cast<std::int64_t>(i)), "]"});
        df.text(cat({p, ".id"}), x.id, y.id);
        df.whole(cat({p, ".weight"}), x.weight, y.weight);
        df.whole(cat({p, ".phase_from"}), x.phase_from, y.phase_from);
        df.whole(cat({p, ".phase_to"}), x.phase_to, y.phase_to);
        df.real(cat({p, ".range_lo"}), x.range_lo, y.range_lo);
        df.real(cat({p, ".range_hi"}), x.range_hi, y.range_hi);
        df.whole(cat({p, ".cooldown_steps"}), x.cooldown_steps, y.cooldown_steps);
        df.whole(cat({p, ".beats.size"}), static_cast<std::int64_t>(x.beats.size()), static_cast<std::int64_t>(y.beats.size()));
        for (std::size_t j = 0; j < x.beats.size() && j < y.beats.size(); ++j) {
            boss_detail::diff_beat(df, cat({p, ".beats[", fmt_int(static_cast<std::int64_t>(j)), "]"}), x.beats[j], y.beats[j]);
        }
    }
    df.real(cat({w, ".float_height"}), a.float_height, b.float_height);
    df.whole(cat({w, ".copy_delay_steps"}), a.copy_delay_steps, b.copy_delay_steps);
    df.real(cat({w, ".copy_behind"}), a.copy_behind, b.copy_behind);
    df.whole(cat({w, ".toll_every_steps"}), a.toll_every_steps, b.toll_every_steps);
    df.whole(cat({w, ".toll_quicken_milli"}), a.toll_quicken_milli, b.toll_quicken_milli);
    df.whole(cat({w, ".toll_max_milli"}), a.toll_max_milli, b.toll_max_milli);
    df.whole(cat({w, ".toll_phase"}), a.toll_phase, b.toll_phase);
    df.whole(cat({w, ".reward_cores"}), a.reward_cores, b.reward_cores);
    df.whole(cat({w, ".reward_sparks"}), a.reward_sparks, b.reward_sparks);
    return df.out;
}

std::string keeper_framework_diff(const KeeperFramework& a, const KeeperFramework& b) {
    boss_detail::Differ df;
    for (std::size_t i = 0; i < boss_detail::framework_field_count; ++i) {
        const boss_detail::FrameworkField& f = boss_detail::framework_fields[i];
        if (f.kind == boss_detail::FieldKind::Whole) {
            df.whole(f.key, a.*(f.whole), b.*(f.whole));
        } else {
            df.real(f.key, a.*(f.real), b.*(f.real));
        }
    }
    return df.out;
}

// =============================================================================================
// The fight
// =============================================================================================

std::int32_t keeper_beat_length(const KeeperState& k, const KeeperDef& d, const KeeperFramework& fw, std::int32_t attack,
                                std::int32_t beat) {
    const AttackBeat* b = boss_detail::beat_of(d, attack, beat);
    if (b == nullptr) return 1;
    // a later phase quickens the tells of the attacks it had before; an attack's tells are as written in the phase it
    // joins the fight (05:17's orbs: 0.6 s in phase 2, its halberd 0.55 s x 0.85 there)
    float mult = 1.0f;
    if (b->kind == BeatKind::Tell) {
        const AttackDef& a = d.attacks[boss_detail::ix(attack)];
        const std::int32_t first = clamp_of(a.phase_from, 0, max_of(0, boss_detail::count_of(d.phases.size()) - 1));
        const float now = boss_detail::tell_mult_of(d, fw, k.phase);
        const float then = boss_detail::tell_mult_of(d, fw, min_of(first, k.phase));
        mult = then > 0.0f ? now / then : now;
    }
    // a lunge's or a dive's steps only cap it (it ends at its distance, a gate, the floor): never cut short by rounding
    const bool cap = b->move == BeatMove::Lunge || b->move == BeatMove::Dive;
    return boss_detail::scaled_steps(b->steps, mult, k.tempo_milli, cap);
}

void arena_entry_band(const ArenaDef& a, float& y0, float& y1) {
    y0 = a.has_enter_y ? a.enter_y0 : a.floor_y - arena_enter_reach_y;
    y1 = a.has_enter_y ? a.enter_y1 : a.floor_y + arena_enter_reach_y;
}

bool arena_entered(const ArenaDef& a, Vec2 feet) {
    float y0 = 0.0f;
    float y1 = 0.0f;
    arena_entry_band(a, y0, y1);
    if (feet.y < y0 || feet.y > y1) return false;   // a storey above or below its floor
    if (a.enter_x - a.x0 <= a.x1 - a.enter_x) return feet.x >= a.enter_x && feet.x <= a.x1;
    return feet.x <= a.enter_x && feet.x >= a.x0;
}

void keeper_begin(KeeperState& k, std::int32_t def_index, const KeeperDef& d, const KeeperFramework& fw,
                  const ArenaDef& a, std::uint64_t seed, std::uint32_t step, CombatEvents& events) {
    k = KeeperState{};
    k.def = def_index;
    k.stage = KeeperStage::Intro;
    k.rng.seed(seed, 0x6b656570ull);   // "keep"
    const float g = 0.5f * fw.gate_width;
    const float x0 = min_of(a.x0, a.x1);
    const float x1 = max_of(a.x0, a.x1);
    k.wall_x0 = x0 + g;
    k.wall_x1 = max_of(k.wall_x0, x1 - g);
    k.floor_y = a.floor_y;
    k.home = a.keeper_home;
    k.feet = Vec2{boss_detail::clamp_x(k, d, a.keeper_home.x), a.floor_y};
    k.lift = 0.0f;
    k.facing = a.keeper_home.x > 0.5f * (x0 + x1) ? -1 : 1;   // toward the side she comes in from
    k.health = d.health;
    k.tempo_milli = 1000;
    k.gates = GateStage::Rising;
    k.gate_steps = 0;
    k.gates_dirty = true;
    k.began_step = step;
    boss_detail::push_event(events, CombatEventKind::KeeperBegan, step, k.feet, def_index);
    boss_detail::push_event(events, CombatEventKind::GatesRising, step, Vec2{0.5f * (x0 + x1), a.floor_y}, 0);
}

void step_keeper(KeeperState& k, const KeeperDef& d, const KeeperFramework& fw, const KeeperStepIn& in, KeeperStepOut& out,
                 CombatEvents& events) {
    using boss_detail::dt;
    out.clear();
    ++k.anim;
    // the gates' mesh (their solidity changes only at the rise's and the sink's beginning)
    boss_detail::step_gates(k, fw);
    if (k.stage == KeeperStage::Waiting || k.stage == KeeperStage::Done) {
        k.vel = Vec2{};
        if (k.gates_dirty) {
            out.gates_changed = true;
            k.gates_dirty = false;
        }
        return;
    }
    const Vec2 before = k.feet;
    if (k.flash_left > 0) --k.flash_left;
    for (std::int32_t& c : k.cooldown) {
        if (c > 0) --c;
    }
    if (in.her_light_out) {
        // her light is out: it waits (the fight starts over when she wakes)
        boss_detail::dispel_copy(k);
        if (k.stage == KeeperStage::Attacking) boss_detail::enter_idle(k, fw);
    }
    boss_detail::step_copy(k);
    switch (k.stage) {
        case KeeperStage::Intro:
            ++k.stage_steps;
            k.facing = boss_detail::toward(k.feet.x, in.her_feet.x, k.facing);
            if (k.stage_steps >= fw.gate_rise_steps + fw.intro_steps) boss_detail::enter_idle(k, fw);
            break;
        case KeeperStage::Idle:
            boss_detail::step_idle(k, d, fw, in);
            break;
        case KeeperStage::Attacking:
            boss_detail::step_attack(k, d, fw, in, out, events);
            if (k.stage == KeeperStage::Idle) boss_detail::step_idle(k, d, fw, in);
            break;
        case KeeperStage::Kneeling:
            ++k.stage_steps;
            boss_detail::fall(k, fw);
            if (k.stage_steps >= fw.kneel_steps) {
                boss_detail::push_event(events, CombatEventKind::KeeperRose, in.step, boss_detail::centre_of(k, d), 0);
                if (k.phase_pending > k.phase) {
                    boss_detail::begin_phase_change(k, d, k.phase_pending, in.step, events);
                } else {
                    boss_detail::enter_idle(k, fw);
                }
            }
            break;
        case KeeperStage::PhaseChange:
            ++k.stage_steps;
            if (k.falling || d.idea != KeeperIdea::Columns) boss_detail::fall(k, fw);
            if (k.stage_steps >= fw.phase_change_steps) {
                boss_detail::enter_idle(k, fw);
                if (d.toll_phase >= 0 && k.phase == d.toll_phase) k.toll_left = max_of(1, d.toll_every_steps);
            }
            break;
        case KeeperStage::Defeated:
            ++k.stage_steps;
            boss_detail::fall(k, fw);
            if (k.stage_steps >= fw.defeat_steps) {
                k.stage = KeeperStage::Done;
                k.stage_steps = 0;
                boss_detail::sink_gates(k, in.step, events);
            }
            break;
        case KeeperStage::Waiting:
        case KeeperStage::Done:
            break;
    }
    // the gold bar drains after poise_drain_delay_steps without poise damage
    if (keeper_fight_on(k) && k.stage != KeeperStage::Intro) {
        if (k.poise_idle < 1000000) ++k.poise_idle;
        if (k.stage != KeeperStage::Kneeling && k.poise > 0.0f && k.poise_idle > fw.poise_drain_delay_steps) {
            k.poise = max_of(0.0f, k.poise - fw.poise_drain_per_s * dt);
        }
    }
    boss_detail::step_toll(k, d, in.step, events);
    k.feet.y = k.floor_y + k.lift;
    k.vel = (k.feet - before) * static_cast<float>(body_steps_per_second);
    if (!in.her_light_out) out.box_count = keeper_attack_boxes(k, d, in.her_feet, out.boxes);
    if (k.gates_dirty) {
        out.gates_changed = true;
        k.gates_dirty = false;
    }
}

HitResult keeper_take_hit(KeeperState& k, const KeeperDef& d, const KeeperFramework& fw, const HitInfo& hit,
                          CombatEvents& events, std::uint32_t step) {
    HitResult r;
    if (hit.source == HitSource::LampRing) return r;   // the lamp's ring throws foes back; a keeper stands
    switch (k.stage) {
        case KeeperStage::Intro:
        case KeeperStage::PhaseChange:
            r.outcome = HitOutcome::Immune;
            return r;
        case KeeperStage::Idle:
        case KeeperStage::Attacking:
        case KeeperStage::Kneeling:
            break;
        case KeeperStage::Waiting:
        case KeeperStage::Defeated:
        case KeeperStage::Done:
            return r;
    }
    const bool kneeling = k.stage == KeeperStage::Kneeling;
    float dmg = max_of(0.0f, hit.damage);
    if (kneeling) dmg *= fw.kneel_damage_mult;
    const float before = k.health;
    k.health = max_of(0.0f, k.health - dmg);
    r.damage = before - k.health;
    r.outcome = HitOutcome::Hit;
    k.flash_left = fw.flash_steps;
    const Vec2 at = boss_detail::centre_of(k, d);
    if (k.health <= 0.0f) {
        // it breaks into light; the gates sink after defeat_steps
        k.stage = KeeperStage::Defeated;
        k.stage_steps = 0;
        boss_detail::put_attack_away(k);
        boss_detail::dispel_copy(k);
        k.falling = k.lift > 0.0f;
        r.outcome = HitOutcome::Killed;
        boss_detail::push_event(events, CombatEventKind::KeeperDefeated, step, at, k.def);
        return r;
    }
    if (!kneeling) {
        const float base = hit.poise > 0.0f ? hit.poise : boss_detail::source_poise(fw, hit);
        boss_detail::add_poise(k, base * max_of(0.0f, hit.poise_mult), r);
    }
    const std::int32_t reached = boss_detail::phase_for(d, k.health);
    if (!kneeling && k.poise >= d.poise) {
        boss_detail::kneel(k, step, at, events);
        r.staggered = true;
        if (reached > k.phase) k.phase_pending = max_of(k.phase_pending, reached);
        return r;
    }
    if (reached > k.phase) {
        if (kneeling) {
            k.phase_pending = max_of(k.phase_pending, reached);   // the phase change waits for the kneel to end
        } else {
            boss_detail::begin_phase_change(k, d, reached, step, events);
        }
    }
    return r;
}

HitResult keeper_parried(KeeperState& k, const KeeperDef& d, const KeeperFramework& fw, const AttackBox& box,
                         const HitInfo& her_strike, CombatEvents& events, std::uint32_t step) {
    HitResult r;
    const Vec2 at = boss_detail::centre_of(k, d);
    const float mult = max_of(0.0f, her_strike.poise_mult);
    if (box.owner_kind == TargetKind::KeeperCopy) {
        // III: a parry of the copy's blow dispels it
        const KeeperCopy& c = k.copy;
        if (!c.active || c.delay_left > 0 || c.beat_steps < 1 || box.attack != c.attack || box.beat != c.beat) return r;
        boss_detail::dispel_copy(k);
        r.outcome = HitOutcome::Parried;
        if (k.stage == KeeperStage::Idle || k.stage == KeeperStage::Attacking) {
            boss_detail::add_poise(k, fw.poise_per_parry * mult, r);
            if (k.poise >= d.poise) {
                boss_detail::kneel(k, step, at, events);
                r.staggered = true;
            }
        }
        return r;
    }
    if (k.stage != KeeperStage::Attacking || box.attack != k.attack || box.beat != k.beat || k.beat_steps < 1) return r;
    const AttackDef* atk = boss_detail::attack_of(d, k.attack);
    const AttackBeat* b = boss_detail::beat_of(d, k.attack, k.beat);
    if (atk == nullptr || b == nullptr || b->kind != BeatKind::Active || !b->has_box || !b->parryable) return r;
    r.outcome = HitOutcome::Parried;
    if (b->parry_fills_poise) {
        boss_detail::add_poise(k, max_of(0.0f, d.poise - k.poise), r);   // 05:17's lunge: the bar fills at once
    } else {
        const float base = b->parry_poise >= 0.0f ? b->parry_poise : (b->lunge ? fw.poise_per_parry_lunge : fw.poise_per_parry);
        boss_detail::add_poise(k, base * mult, r);
    }
    if (k.lift > 0.0f) k.falling = true;   // met in the air, it falls
    if (k.poise >= d.poise) {
        boss_detail::kneel(k, step, at, events);
        r.staggered = true;
        return r;
    }
    // the attack ends in its recovery
    std::int32_t recovery = -1;
    for (std::size_t i = boss_detail::ix(k.beat) + 1; i < atk->beats.size(); ++i) {
        if (atk->beats[i].kind == BeatKind::Recovery) {
            recovery = boss_detail::count_of(i);
            break;
        }
    }
    if (recovery >= 0) {
        boss_detail::begin_beat(k, d, fw, recovery);
    } else {
        boss_detail::enter_idle(k, fw);
    }
    return r;
}

std::int32_t keeper_hurt_boxes(const KeeperState& k, const KeeperDef& d, std::array<Box2, combat_max_hurt_boxes>& out) {
    switch (k.stage) {
        case KeeperStage::Idle:
        case KeeperStage::Attacking:
        case KeeperStage::Kneeling:
        case KeeperStage::PhaseChange:
            break;
        case KeeperStage::Waiting:
        case KeeperStage::Intro:
        case KeeperStage::Defeated:
        case KeeperStage::Done:
            return 0;
    }
    std::int32_t n = 0;
    for (const FacingBox& b : d.hurt) {
        if (n >= combat_max_hurt_boxes) break;
        out[boss_detail::ix(n)] = facing_box_world(b, k.feet, k.facing);
        ++n;
    }
    return n;
}

std::int32_t keeper_attack_boxes(const KeeperState& k, const KeeperDef& d, Vec2 her_feet,
                                 std::array<AttackBox, combat_max_attack_boxes>& out) {
    std::int32_t n = 0;
    if (k.stage == KeeperStage::Attacking && k.beat_steps >= 1) {
        const AttackBeat* b = boss_detail::beat_of(d, k.attack, k.beat);
        if (b != nullptr && b->kind == BeatKind::Active && b->has_box) {
            const float progress = k.beat_length > 1 ? clamp01(static_cast<float>(k.beat_steps - 1) /
                                                               static_cast<float>(k.beat_length - 1))
                                                     : 0.0f;
            AttackBox ab = boss_detail::attack_box(*b, progress, k.feet, k.facing, her_feet);
            ab.owner_kind = TargetKind::Keeper;
            ab.owner = 0;
            ab.attack = k.attack;
            ab.beat = k.beat;
            out[boss_detail::ix(n)] = ab;
            ++n;
        }
    }
    const KeeperCopy& c = k.copy;
    if (c.active && c.delay_left == 0 && c.beat_steps >= 1 && c.beat_steps <= c.beat_length && n < combat_max_attack_boxes) {
        const AttackBeat* b = boss_detail::beat_of(d, c.attack, c.beat);
        if (b != nullptr && b->has_box) {
            const float progress = c.beat_length > 1 ? clamp01(static_cast<float>(c.beat_steps - 1) /
                                                               static_cast<float>(c.beat_length - 1))
                                                     : 0.0f;
            AttackBox ab = boss_detail::attack_box(*b, progress, c.feet, c.facing, her_feet);
            ab.owner_kind = TargetKind::KeeperCopy;
            ab.owner = 0;
            ab.attack = c.attack;
            ab.beat = c.beat;
            out[boss_detail::ix(n)] = ab;
            ++n;
        }
    }
    return n;
}

void keeper_reset(KeeperState& k, const KeeperDef& d, CombatEvents& events, std::uint32_t step) {
    if (keeper_defeated(k) || k.def < 0) return;
    KeeperState next;
    next.def = k.def;
    next.stage = KeeperStage::Waiting;
    next.rng = k.rng;
    next.wall_x0 = k.wall_x0;
    next.wall_x1 = k.wall_x1;
    next.floor_y = k.floor_y;
    next.home = k.home;
    next.feet = Vec2{boss_detail::clamp_x(k, d, k.home.x), k.floor_y};
    next.facing = k.facing;
    next.health = d.health;
    next.tempo_milli = 1000;
    next.gates = k.gates;
    next.gate_steps = k.gate_steps;
    next.gate_shown = k.gate_shown;
    next.gate_from = k.gate_from;
    next.gates_dirty = k.gates_dirty;
    next.anim = k.anim;
    next.began_step = k.began_step;
    k = next;
    boss_detail::sink_gates(k, step, events);
}

bool keeper_fight_on(const KeeperState& k) {
    return k.stage == KeeperStage::Intro || k.stage == KeeperStage::Idle || k.stage == KeeperStage::Attacking ||
           k.stage == KeeperStage::Kneeling || k.stage == KeeperStage::PhaseChange;
}

bool keeper_defeated(const KeeperState& k) { return k.stage == KeeperStage::Defeated || k.stage == KeeperStage::Done; }

void keeper_gates(const KeeperState& k, const KeeperFramework& fw, const ArenaDef& a, std::array<GateView, 2>& out) {
    const float shown = k.gate_shown;
    const bool solid = k.gates == GateStage::Rising || k.gates == GateStage::Up;
    for (std::size_t i = 0; i < 2u; ++i) {
        out[i] = GateView{};
        out[i].x = i == 0u ? min_of(a.x0, a.x1) : max_of(a.x0, a.x1);
        out[i].bottom = a.floor_y;
        out[i].height = fw.gate_height;
        out[i].solid = solid;
        out[i].shown = shown;
    }
}

// =============================================================================================
// The view
// =============================================================================================

void keeper_view(const KeeperState& k, const KeeperDef& d, const KeeperFramework& fw, KeeperView& out) {
    out = KeeperView{};
    out.shown = k.stage != KeeperStage::Waiting && k.stage != KeeperStage::Done;
    out.def = k.def;
    out.stage = k.stage;
    out.feet = k.feet;
    out.facing = k.facing;
    out.lift = k.lift;
    out.health = d.health > 0.0f ? clamp01(k.health / d.health) : 0.0f;
    out.poise = d.poise > 0.0f ? clamp01(k.poise / d.poise) : 0.0f;
    out.kneeling = k.stage == KeeperStage::Kneeling;
    out.kneel = out.kneeling ? clamp01(static_cast<float>(k.stage_steps) / static_cast<float>(max_of(1, fw.kneel_steps))) : 0.0f;
    out.phase = k.phase;
    out.phase_change = k.stage == KeeperStage::PhaseChange
                           ? clamp01(static_cast<float>(k.stage_steps) / static_cast<float>(max_of(1, fw.phase_change_steps)))
                           : 0.0f;
    const std::int32_t intro = max_of(1, fw.gate_rise_steps + fw.intro_steps);
    out.appear = k.stage == KeeperStage::Waiting ? 0.0f
                 : k.stage == KeeperStage::Intro  ? clamp01(static_cast<float>(k.stage_steps) / static_cast<float>(intro))
                                                  : 1.0f;
    out.dying = k.stage == KeeperStage::Done ? 1.0f
                : k.stage == KeeperStage::Defeated
                    ? clamp01(static_cast<float>(k.stage_steps) / static_cast<float>(max_of(1, fw.defeat_steps)))
                    : 0.0f;
    out.flash = fw.flash_steps > 0 ? clamp01(static_cast<float>(k.flash_left) / static_cast<float>(fw.flash_steps)) : 0.0f;
    out.gates = k.gate_shown;
    out.tempo = static_cast<float>(k.tempo_milli) * 0.001f;
    out.name_tr = d.name_tr;
    out.name_en = d.name_en;
    switch (k.stage) {
        case KeeperStage::Waiting:
        case KeeperStage::Intro: out.pose = "intro"; break;
        case KeeperStage::Kneeling: out.pose = "kneel"; break;
        case KeeperStage::PhaseChange: out.pose = "phase_change"; break;
        case KeeperStage::Defeated:
        case KeeperStage::Done: out.pose = "break"; break;
        case KeeperStage::Idle:
            if (k.turn_wait > 0) {
                out.pose = "turn";
            } else if (d.idea == KeeperIdea::Columns && !k.falling) {
                out.pose = "float";
            } else {
                out.pose = abs_of(k.vel.x) > 0.01f ? "walk" : "idle";
            }
            break;
        case KeeperStage::Attacking: {
            const AttackDef* atk = boss_detail::attack_of(d, k.attack);
            const AttackBeat* b = boss_detail::beat_of(d, k.attack, k.beat);
            if (atk != nullptr) out.attack_id = atk->id;
            if (b != nullptr) {
                out.pose = b->pose;
                out.beat_kind = b->kind;
                out.beat_progress =
                    clamp01(static_cast<float>(k.beat_steps) / static_cast<float>(max_of(1, k.beat_length)));
                if (b->kind == BeatKind::Tell) out.tell = out.beat_progress;
            }
            break;
        }
    }
    const KeeperCopy& c = k.copy;
    if (c.active) {
        out.copy_shown = true;
        out.copy_feet = c.feet;
        out.copy_facing = c.facing;
        const AttackDef* atk = boss_detail::attack_of(d, c.attack);
        const AttackBeat* b = boss_detail::beat_of(d, c.attack, c.beat);
        if (c.delay_left == 0 && c.beat_steps >= 1 && b != nullptr) {
            out.copy_strike = clamp01(static_cast<float>(c.beat_steps) / static_cast<float>(max_of(1, c.beat_length)));
            out.copy_pose = b->pose;
        } else if (atk != nullptr) {
            for (const AttackBeat& x : atk->beats) {
                if (x.chime) {
                    out.copy_pose = x.pose;
                    break;
                }
            }
        }
    }
    out.shimmer = k.shimmer;
    out.shimmer_at = k.shimmer_at;
}

// =============================================================================================
// Names, trace, digest
// =============================================================================================

std::string_view keeper_stage_name(KeeperStage s) {
    switch (s) {
        case KeeperStage::Waiting: return "waiting";
        case KeeperStage::Intro: return "intro";
        case KeeperStage::Idle: return "idle";
        case KeeperStage::Attacking: return "attacking";
        case KeeperStage::Kneeling: return "kneeling";
        case KeeperStage::PhaseChange: return "phase_change";
        case KeeperStage::Defeated: return "defeated";
        case KeeperStage::Done: return "done";
    }
    return "?";
}

std::string_view beat_kind_key(BeatKind k) {
    const std::size_t i = static_cast<std::size_t>(k);
    return i < 5 ? boss_detail::beat_kind_keys[i] : std::string_view("?");
}

bool beat_kind_from_key(std::string_view key, BeatKind& out) {
    for (std::size_t i = 0; i < 5; ++i) {
        if (boss_detail::beat_kind_keys[i] == key) {
            out = static_cast<BeatKind>(i);
            return true;
        }
    }
    return false;
}

std::string_view beat_move_key(BeatMove m) {
    const std::size_t i = static_cast<std::size_t>(m);
    return i < 9 ? boss_detail::beat_move_keys[i] : std::string_view("?");
}

bool beat_move_from_key(std::string_view key, BeatMove& out) {
    for (std::size_t i = 0; i < 9; ++i) {
        if (boss_detail::beat_move_keys[i] == key) {
            out = static_cast<BeatMove>(i);
            return true;
        }
    }
    return false;
}

std::string_view keeper_idea_key(KeeperIdea i) {
    const std::size_t k = static_cast<std::size_t>(i);
    return k < 5 ? boss_detail::idea_keys[k] : std::string_view("?");
}

bool keeper_idea_from_key(std::string_view key, KeeperIdea& out) {
    for (std::size_t i = 0; i < 5; ++i) {
        if (boss_detail::idea_keys[i] == key) {
            out = static_cast<KeeperIdea>(i);
            return true;
        }
    }
    return false;
}

void append_keeper_trace(std::string& out, const KeeperState& k) {
    out += keeper_stage_name(k.stage);
    out += ' ';
    append_int(out, k.attack);
    out += ':';
    append_int(out, k.beat);
    out += ':';
    append_int(out, k.beat_steps);
    out += ' ';
    append_num(out, static_cast<double>(k.health), 3);
    out += ' ';
    append_num(out, static_cast<double>(k.poise), 3);
    out += ' ';
    append_int(out, k.phase);
    out += ' ';
    append_int(out, k.tempo_milli);
    out += " @";
    append_num(out, static_cast<double>(k.feet.x), 3);
    out += ',';
    append_num(out, static_cast<double>(k.lift), 3);
    if (k.copy.active) out += " copy";
}

std::uint64_t keeper_digest(const KeeperState& k) {
    CombatHash h;
    h.i32(k.def);
    h.byte(static_cast<std::uint8_t>(k.stage));
    h.i32(k.stage_steps);
    h.u64(k.rng.state());
    h.u64(k.rng.increment());
    h.f32(k.wall_x0);
    h.f32(k.wall_x1);
    h.f32(k.floor_y);
    h.v2(k.home);
    h.v2(k.feet);
    h.v2(k.vel);
    h.i32(k.facing);
    h.i32(k.turn_wait);
    h.f32(k.lift);
    h.flag(k.falling);
    h.f32(k.health);
    h.f32(k.poise);
    h.i32(k.poise_idle);
    h.i32(k.phase);
    h.i32(k.phase_pending);
    h.i32(k.attack);
    h.i32(k.beat);
    h.i32(k.beat_steps);
    h.i32(k.beat_length);
    h.flag(k.beat_done);
    h.v2(k.target);
    h.v2(k.beat_from);
    h.v2(k.beat_dir);
    h.f32(k.beat_travel);
    h.i32(k.idle_left);
    for (std::int32_t c : k.cooldown) h.i32(c);
    h.i32(k.tempo_milli);
    h.i32(k.toll_left);
    h.flag(k.copy.active);
    h.v2(k.copy.feet);
    h.i32(k.copy.facing);
    h.i32(k.copy.attack);
    h.i32(k.copy.beat);
    h.i32(k.copy.beat_steps);
    h.i32(k.copy.beat_length);
    h.i32(k.copy.delay_left);
    h.flag(k.shimmer);
    h.v2(k.shimmer_at);
    h.byte(static_cast<std::uint8_t>(k.gates));
    h.i32(k.gate_steps);
    h.f32(k.gate_shown);
    h.f32(k.gate_from);
    h.flag(k.gates_dirty);
    h.i32(k.flash_left);
    h.i32(k.anim);
    h.u32(k.began_step);
    return h.h;
}

}  // namespace st
