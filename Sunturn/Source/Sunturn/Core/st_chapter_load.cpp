// st_chapter_load.cpp - chapters/<id>.json -> st::Chapter. Owner: M1.
// Format: docs/DATA_FORMATS.md 5 and the Rules Reference. Strict: unknown keys are errors, every
// reference is resolved to an index, every expression compiled (with its context checked:
// "here" only on things of the place, "kindle_hour" only in catch_if), and every message is
// "file:line:col: json.path: what was expected". The loader keeps going after an error to report
// as many problems as possible in one run; any error makes the load fail.
//
// Passes: (1) collect every id of the one namespace (and what the expressions need to know
// early: pose and state names, which props / items are flames, which objects are of the place,
// puzzle output names); (2) declare variables (vars, computed, integrators, then the automatic
// ones); (3) parse every section; (4) build the flame and place tables, the dependency order of
// computed variables (cycles are errors) and the sorted lookup tables.
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <iterator>
#include <map>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "st_catalog.h"
#include "st_chapter.h"
#include "st_json.h"
#include "st_mood.h"
#include "st_sky.h"
#include "st_str.h"

namespace st {

namespace {

std::string fmt_f(float v, std::int32_t decimals = 6) { return fmt_num(static_cast<double>(v), decimals); }

constexpr std::string_view action_names[] = {
    "wait", "wait_until", "parallel", "run", "stop",
    "set", "add", "tween_var",
    "give", "take", "place_item",
    "seq_push", "seq_reset",
    "pose", "show", "hide",
    "actor_go", "actor_play", "actor_face", "actor_show", "actor_hide", "actor_resume", "bubble",
    "lokum_come", "lokum_stay", "lokum_go", "lokum_sleep", "lokum_wake", "lokum_play",
    "lale_play", "lale_face", "lale_go",
    "sound", "music", "shot", "shot_end", "lock_input", "unlock_input", "fade", "teleport", "ride",
    "title", "caption", "burst", "checkpoint", "hint", "hint_clear", "lens", "journal", "hour_to", "complete", "credits",
    "kindle", "snuff", "flame_reach", "time_unlock", "reset", "notebook"};
static_assert(sizeof(action_names) / sizeof(action_names[0]) == static_cast<std::size_t>(ActionKind::Count),
              "action name table must match ActionKind");

constexpr std::string_view prop_param_names[] = {"x", "y", "z", "yaw", "pitch", "roll", "scale", "scale_x", "scale_y",
                                                 "scale_z", "emissive", "visible", "opacity"};
static_assert(sizeof(prop_param_names) / sizeof(prop_param_names[0]) == static_cast<std::size_t>(PropParam::Count),
              "prop parameter names must match PropParam");
constexpr std::string_view light_param_names[] = {"intensity", "r", "g", "b", "radius", "x", "y", "z"};
static_assert(sizeof(light_param_names) / sizeof(light_param_names[0]) == static_cast<std::size_t>(LightParam::Count),
              "light parameter names must match LightParam");
constexpr std::string_view emitter_param_names[] = {"rate", "size", "opacity", "emissive", "speed_x", "speed_y"};
static_assert(sizeof(emitter_param_names) / sizeof(emitter_param_names[0]) == static_cast<std::size_t>(EmitterParam::Count),
              "emitter parameter names must match EmitterParam");
constexpr std::string_view actor_param_names[] = {"x", "y", "z", "yaw", "visible", "speed"};
static_assert(sizeof(actor_param_names) / sizeof(actor_param_names[0]) == static_cast<std::size_t>(ActorParam::Count),
              "actor parameter names must match ActorParam");
constexpr std::string_view ambience_param_names[] = {"gain"};
constexpr std::string_view sound_param_names[] = {"gain", "pitch"};
constexpr std::string_view cam_field_names[] = {"distance", "height", "look_height", "fov", "lookahead", "smooth", "offset_x",
                                                "aperture", "sensor", "focus_offset", "letterbox", "x_lo", "x_hi"};
static_assert(sizeof(cam_field_names) / sizeof(cam_field_names[0]) == static_cast<std::size_t>(CamField::Count),
              "camera field names must match CamField");

constexpr std::string_view item_states[] = {"hidden", "world", "held", "slot", "used"};
constexpr std::string_view lokum_states[] = {"follow", "pack", "sent", "at_goal", "stay", "asleep", "ride", "scripted", "hint_walk", "absent"};
constexpr std::string_view lale_states[] = {"walk", "astrolabe", "interact", "hold", "portal", "ride", "scripted", "kneel"};

template <std::size_t n>
bool in_list(const std::string_view (&list)[n], std::string_view s) {
    for (std::size_t i = 0; i < n; ++i) {
        if (list[i] == s) return true;
    }
    return false;
}

template <std::size_t n>
std::int32_t index_in(const std::string_view (&list)[n], std::string_view s) {
    for (std::size_t i = 0; i < n; ++i) {
        if (list[i] == s) return static_cast<std::int32_t>(i);
    }
    return -1;
}

std::string pk(std::string_view base, std::string_view key) { return cat({base, ".", key}); }
std::string pi(std::string_view base, std::size_t i) { return cat({base, "[", fmt_int(static_cast<std::int64_t>(i)), "]"}); }

bool finite_in(float v, float lo, float hi) { return is_finite(v) && v >= lo && v <= hi; }

enum class ExprCtx : std::uint8_t { Plain, Here, Catch };

using json::Value;

// What a binding owner is (selects the parameter names).
enum class BindOwner : std::uint8_t { Prop, Light, Actor, Emitter, Ambience, Sound, Sky };

// Per-entity facts collected in the first pass (indices follow the JSON arrays).
struct Early {
    std::vector<std::vector<std::string>> prop_poses;   // pose names (with "base")
    std::vector<std::vector<std::string>> actor_states; // schedule state names
    std::vector<std::uint8_t> prop_flame, item_flame;
    std::vector<std::uint8_t> prop_place, light_place, actor_place, emitter_place;
    std::vector<std::uint8_t> beam_hour;                // per puzzle: a beam with an hour payload
    std::vector<std::vector<std::string>> seq_tokens;   // per puzzle (sequence)
    std::vector<std::string> music_states;
};

class Loader final : public SymbolResolver {
public:
    Loader(std::string_view file, const Catalog& catalog, Chapter& out)
        : diag_(std::string(file)), cat_(catalog), c_(out), hp_(catalog.game().hour_light) {}

    bool run(std::string_view text, LoadResult& r);

    // ---- SymbolResolver ----
    VarId find_var(std::string_view name) const override {
        const auto it = vars_.find(std::string(name));
        return it == vars_.end() ? no_var : it->second;
    }
    EntityRef find_entity(std::string_view id) const override {
        const auto it = ids_.find(std::string(id));
        return it == ids_.end() ? EntityRef{} : it->second;
    }
    StrId intern(std::string_view s) override {
        const std::string key(s);
        const auto it = strings_.find(key);
        if (it != strings_.end()) return it->second;
        const StrId id = static_cast<StrId>(c_.strings.size());
        c_.strings.push_back(key);
        strings_.emplace(key, id);
        return id;
    }
    bool is_lens(std::string_view id) const override { return cat_.lens(id) != nullptr; }
    bool is_state_name(EntityRef e, std::string_view name) const override {
        const std::size_t i = static_cast<std::size_t>(e.index < 0 ? 0 : e.index);
        switch (e.kind) {
            case EntityKind::Actor:
                if (name == "scripted" || name == "hidden") return true;
                if (i < early_.actor_states.size()) {
                    for (const std::string& s : early_.actor_states[i]) {
                        if (s == name) return true;
                    }
                }
                return false;
            case EntityKind::Prop:
                if (i < early_.prop_poses.size()) {
                    for (const std::string& s : early_.prop_poses[i]) {
                        if (s == name) return true;
                    }
                }
                return false;
            case EntityKind::Item: return in_list(item_states, name);
            case EntityKind::Companion: return in_list(lokum_states, name);
            case EntityKind::Player: return in_list(lale_states, name);
            default: return false;
        }
    }

private:
    // ---------------------------------------------------------------- diagnostics
    void err(const Value& at, std::string_view path, std::string_view msg) { diag_.error(at, cat({path, ": ", msg})); }
    void warn(const Value& at, std::string_view path, std::string_view msg) { diag_.warn(at, cat({path, ": ", msg})); }

    // ---------------------------------------------------------------- scalar readers
    float num(json::Fields& f, std::string_view key, float fallback, float lo, float hi, std::string_view path) {
        const Value* v = f.opt(key);
        if (v == nullptr) return fallback;
        if (!v->is_number() || !finite_in(v->as_float(0.0f), lo, hi)) {
            err(*v, pk(path, key), cat({"expected a number in [", fmt_f(lo), ", ", fmt_f(hi), "]"}));
            return fallback;
        }
        return v->as_float(fallback);
    }
    float req_num(json::Fields& f, std::string_view key, float lo, float hi, std::string_view path) {
        if (!f.has(key)) {
            f.req(key);
            return lo;
        }
        return num(f, key, lo, lo, hi, path);
    }
    std::int32_t integer(json::Fields& f, std::string_view key, std::int32_t fallback, std::int32_t lo, std::int32_t hi,
                         std::string_view path) {
        const Value* v = f.opt(key);
        if (v == nullptr) return fallback;
        const double d = v->as_double(0.5);
        if (!v->is_number() || d != std::floor(d) || d < static_cast<double>(lo) || d > static_cast<double>(hi)) {
            err(*v, pk(path, key), cat({"expected an integer in [", fmt_int(lo), ", ", fmt_int(hi), "]"}));
            return fallback;
        }
        return static_cast<std::int32_t>(d);
    }
    bool flag(json::Fields& f, std::string_view key, bool fallback, std::string_view path) {
        const Value* v = f.opt(key);
        if (v == nullptr) return fallback;
        if (!v->is_bool()) {
            err(*v, pk(path, key), "expected true or false");
            return fallback;
        }
        return v->as_bool(fallback);
    }
    // An id-like string ([a-z0-9_]+); "" if absent (an error if required).
    std::string idstr(json::Fields& f, std::string_view key, bool required, std::string_view path) {
        const Value* v = required ? f.req(key) : f.opt(key);
        if (v == nullptr) return std::string();
        if (!v->is_string() || !is_valid_id(v->as_string())) {
            err(*v, pk(path, key), "expected an id (lowercase ASCII letters, digits and _)");
            return std::string();
        }
        return std::string(v->as_string());
    }
    std::string text(json::Fields& f, std::string_view key, std::string_view path) {
        const Value* v = f.opt(key);
        if (v == nullptr) return std::string();
        if (!v->is_string()) {
            err(*v, pk(path, key), "expected a string");
            return std::string();
        }
        return std::string(v->as_string());
    }
    template <std::size_t n>
    std::int32_t choice(json::Fields& f, std::string_view key, const std::string_view (&options)[n], std::int32_t fallback,
                        std::string_view path) {
        const Value* v = f.opt(key);
        if (v == nullptr) return fallback;
        if (v->is_string()) {
            const std::int32_t i = index_in(options, v->as_string());
            if (i >= 0) return i;
        }
        std::string list;
        for (std::size_t i = 0; i < n; ++i) {
            if (i > 0) list.append(", ");
            list.append(options[i]);
        }
        err(*v, pk(path, key), cat({"expected one of: ", list}));
        return fallback;
    }
    bool vec(const Value& v, std::string_view path, float* out, std::size_t n) {
        if (!v.is_array() || v.size() != n) {
            err(v, path, cat({"expected an array of ", fmt_int(static_cast<std::int64_t>(n)), " numbers"}));
            return false;
        }
        for (std::size_t i = 0; i < n; ++i) {
            if (!v.at(i).is_number() || !is_finite(v.at(i).as_float(0.0f))) {
                err(v.at(i), path, "expected finite numbers");
                return false;
            }
            out[i] = v.at(i).as_float(0.0f);
        }
        return true;
    }
    bool vec3(json::Fields& f, std::string_view key, std::string_view path, Vec3& out) {
        const Value* v = f.opt(key);
        if (v == nullptr) return false;
        float a[3] = {0.0f, 0.0f, 0.0f};
        if (!vec(*v, pk(path, key), a, 3)) return false;
        out = Vec3{a[0], a[1], a[2]};
        return true;
    }
    bool vec2(json::Fields& f, std::string_view key, std::string_view path, Vec2& out) {
        const Value* v = f.opt(key);
        if (v == nullptr) return false;
        float a[2] = {0.0f, 0.0f};
        if (!vec(*v, pk(path, key), a, 2)) return false;
        out = Vec2{a[0], a[1]};
        return true;
    }
    bool color(const Value& v, std::string_view path, Color& out) {
        if (v.is_string()) {
            Color c;
            if (!parse_hex_color(v.as_string(), c)) {
                err(v, path, "expected a colour \"#rrggbb\" or \"#rrggbbaa\" (sRGB) or [r, g, b] (linear)");
                return false;
            }
            out = srgb_to_linear(c);
            return true;
        }
        if (v.is_array() && (v.size() == 3 || v.size() == 4)) {
            float ch[4] = {1.0f, 1.0f, 1.0f, 1.0f};
            for (std::size_t i = 0; i < v.size(); ++i) {
                if (!v.at(i).is_number() || !finite_in(v.at(i).as_float(0.0f), 0.0f, 1.0e4f)) {
                    err(v.at(i), path, "colour channels must be finite numbers >= 0");
                    return false;
                }
                ch[i] = v.at(i).as_float(0.0f);
            }
            out = rgba(ch[0], ch[1], ch[2], ch[3]);
            return true;
        }
        err(v, path, "expected a colour \"#rrggbb\" or [r, g, b]");
        return false;
    }
    Xform placement(json::Fields& f, std::string_view path) {
        Xform x;
        const bool has_rot = f.has("rot");
        const float yaw = num(f, "yaw", 0.0f, -100000.0f, 100000.0f, path);
        const float pitch = num(f, "pitch", 0.0f, -100000.0f, 100000.0f, path);
        const float roll = num(f, "roll", 0.0f, -100000.0f, 100000.0f, path);
        if (has_rot) {
            float q[4] = {0.0f, 0.0f, 0.0f, 1.0f};
            const Value* rv = f.opt("rot");
            if (rv != nullptr && vec(*rv, pk(path, "rot"), q, 4)) {
                const Quat qq{q[0], q[1], q[2], q[3]};
                if (dot(qq, qq) < 1e-8f) {
                    err(*rv, pk(path, "rot"), "the quaternion must not be zero");
                } else {
                    x.rot = normalized(qq);
                }
                if (f.has("yaw") || f.has("pitch") || f.has("roll")) err(*rv, pk(path, "rot"), "give either rot or yaw/pitch/roll, not both");
            }
        } else {
            x.rot = quat_from_ypr_deg(yaw, pitch, roll);
        }
        if (const Value* s = f.opt("scale")) x.scale = scale_value(*s, pk(path, "scale"));
        return x;
    }
    Vec3 scale_value(const Value& s, std::string_view path) {
        if (s.is_number()) {
            const float k = s.as_float(1.0f);
            if (!finite_in(k, 1e-4f, 1e4f)) {
                err(s, path, "expected a scale in [0.0001, 10000]");
                return Vec3{1.0f, 1.0f, 1.0f};
            }
            return Vec3{k, k, k};
        }
        float a[3] = {1.0f, 1.0f, 1.0f};
        if (vec(s, path, a, 3)) {
            for (float k : a) {
                if (!finite_in(k, 1e-4f, 1e4f)) {
                    err(s, path, "expected scales in [0.0001, 10000]");
                    return Vec3{1.0f, 1.0f, 1.0f};
                }
            }
            return Vec3{a[0], a[1], a[2]};
        }
        return Vec3{1.0f, 1.0f, 1.0f};
    }

    // ---------------------------------------------------------------- references
    EntityRef ref(const Value& v, std::string_view path, std::uint32_t kinds, std::string_view expected) {
        if (!v.is_string() || !is_valid_id(v.as_string())) {
            err(v, path, cat({"expected the id of ", expected}));
            return EntityRef{};
        }
        const EntityRef e = find_entity(v.as_string());
        if (is_none(e)) {
            err(v, path, cat({"unknown id \"", v.as_string(), "\" (expected ", expected, ")"}));
            return EntityRef{};
        }
        if ((kinds & (1u << static_cast<std::uint32_t>(e.kind))) == 0) {
            err(v, path, cat({"\"", v.as_string(), "\" is not ", expected}));
            return EntityRef{};
        }
        return e;
    }
    EntityRef ref_field(json::Fields& f, std::string_view key, bool required, std::string_view path, std::uint32_t kinds,
                        std::string_view expected) {
        const Value* v = required ? f.req(key) : f.opt(key);
        if (v == nullptr) return EntityRef{};
        return ref(*v, pk(path, key), kinds, expected);
    }
    Index index_field(json::Fields& f, std::string_view key, bool required, std::string_view path, EntityKind kind,
                      std::string_view expected) {
        return ref_field(f, key, required, path, bit(kind), expected).index;
    }
    static std::uint32_t bit(EntityKind k) { return 1u << static_cast<std::uint32_t>(k); }

    StrId str_field(json::Fields& f, std::string_view key, bool required, std::string_view path) {
        const std::string s = idstr(f, key, required, path);
        return s.empty() ? no_str : intern(s);
    }
    StrId sound_field(json::Fields& f, std::string_view key, bool required, std::string_view path) {
        const Value* v = required ? f.req(key) : f.opt(key);
        if (v == nullptr) return no_str;
        return sound_ref(*v, pk(path, key));
    }
    StrId sound_ref(const Value& v, std::string_view path) {
        if (!v.is_string() || !is_valid_id(v.as_string())) {
            err(v, path, "expected a sound id");
            return no_str;
        }
        const std::string_view id = v.as_string();
        if (cat_.sound(id) == nullptr && !starts_with(id, "tmp_")) warn(v, path, cat({"unknown sound \"", id, "\" (not in audio.json)"}));
        const StrId s = intern(id);
        add_unique(c_.sound_ids, s);
        return s;
    }
    // A footstep set: a sound id, or the stem of a family of sounds ("<surface>_01", ...).
    StrId surface_field(json::Fields& f, std::string_view path) {
        const Value* v = f.opt("surface");
        if (v == nullptr) return no_str;
        if (!v->is_string() || !is_valid_id(v->as_string())) {
            err(*v, pk(path, "surface"), "expected a footstep sound set id");
            return no_str;
        }
        const std::string_view id = v->as_string();
        bool known = starts_with(id, "tmp_") || cat_.sound(id) != nullptr;
        for (const SoundInfo& snd : cat_.sounds()) known = known || (starts_with(snd.id, id) && snd.id.size() > id.size() && snd.id[id.size()] == '_');
        if (!known) {
            // "sfx_cmn_step_stone_01" names one take of the set "sfx_cmn_step_stone".
            const std::size_t us = id.rfind('_');
            if (us != std::string_view::npos) {
                const std::string_view stem = id.substr(0, us);
                for (const SoundInfo& snd : cat_.sounds()) known = known || starts_with(snd.id, stem);
            }
        }
        if (!known) warn(*v, pk(path, "surface"), cat({"no footstep sounds \"", id, "\" or \"", id, "_*\" in audio.json"}));
        const StrId s = intern(id);
        add_unique(c_.sound_ids, s);
        return s;
    }
    StrId loc_field(json::Fields& f, std::string_view key, bool required, std::string_view path) {
        const StrId s = str_field(f, key, required, path);
        if (s != no_str) add_unique(c_.loc_keys, s);
        return s;
    }
    static void add_unique(std::vector<StrId>& v, StrId s) {
        if (std::find(v.begin(), v.end(), s) == v.end()) v.push_back(s);
    }
    Index asset_ref(const Value& v, std::string_view path) {
        if (!v.is_string() || !is_valid_id(v.as_string())) {
            err(v, path, "expected an asset id");
            return no_index;
        }
        const std::string id(v.as_string());
        if (cat_.asset(id) == nullptr && !starts_with(id, "tmp_")) {
            warn(v, path, cat({"unknown asset \"", id, "\" (not in assets.json): drawn as a placeholder box"}));
        }
        const auto it = assets_.find(id);
        if (it != assets_.end()) return it->second;
        const Index i = static_cast<Index>(c_.assets.size());
        c_.assets.push_back(id);
        assets_.emplace(id, i);
        return i;
    }

    // ---------------------------------------------------------------- expressions
    ExprId expr(const Value& v, std::string_view path, ExprCtx ctx) {
        Program p;
        if (v.is_number() || v.is_bool()) {
            const float k = v.is_bool() ? (v.as_bool(false) ? 1.0f : 0.0f) : v.as_float(0.0f);
            if (!is_finite(k)) {
                err(v, path, "expected a finite number");
                return no_expr;
            }
            Op op;
            op.code = OpCode::Const;
            op.k = k;
            p.ops.push_back(op);
            p.max_stack = 1;
            p.source = v.is_bool() ? std::string(v.as_bool(false) ? "true" : "false") : fmt_num(static_cast<double>(k));
        } else if (v.is_string()) {
            CompileError ce;
            if (!compile_expr(v.as_string(), *this, p, ce)) {
                const std::uint32_t col = v.col + 1u + static_cast<std::uint32_t>(ce.offset < 0 ? 0 : ce.offset);
                diag_.error_at(v.line, col, cat({path, ": ", ce.message, " (in \"", v.as_string(), "\")"}));
                return no_expr;
            }
            if (p.reads_here && ctx != ExprCtx::Here) {
                err(v, path, "\"here\" (the owner's local hour) is only legal in binds and schedules of an object authored \"of_place\": true");
                return no_expr;
            }
            if (p.reads_kindle_hour && ctx != ExprCtx::Catch) {
                err(v, path, "\"kindle_hour\" is only legal inside a flame's catch_if");
                return no_expr;
            }
            if (!check_entities(p, v, path)) return no_expr;
        } else {
            err(v, path, "expected an expression (a string, a number or true/false)");
            return no_expr;
        }
        const ExprId id = static_cast<ExprId>(c_.exprs.size());
        c_.exprs.push_back(std::move(p));
        return id;
    }
    ExprId expr_field(json::Fields& f, std::string_view key, bool required, std::string_view path, ExprCtx ctx) {
        const Value* v = required ? f.req(key) : f.opt(key);
        if (v == nullptr) return no_expr;
        return expr(*v, pk(path, key), ctx);
    }
    // Hour-light functions need of_place objects and flames (the compiler checks kinds only).
    bool check_entities(const Program& p, const Value& v, std::string_view path) {
        bool ok = true;
        for (const Op& op : p.ops) {
            if (op.code != OpCode::Call) continue;
            switch (op.func) {
                case Func::LocalHour: case Func::HourAt: case Func::InSky: case Func::LitBy:
                    if (!is_of_place(op.r0)) {
                        err(v, path, cat({func_name(op.func), "(", entity_name(op.r0),
                                          "): the object is not authored \"of_place\": true, so it always lives by the sky"}));
                        ok = false;
                    }
                    if (op.func == Func::LitBy && !is_flame(op.r1) &&
                        !(op.r1.kind == EntityKind::Puzzle && op.r1.index >= 0 &&
                          static_cast<std::size_t>(op.r1.index) < early_.beam_hour.size() &&
                          early_.beam_hour[static_cast<std::size_t>(op.r1.index)] != 0)) {
                        err(v, path, cat({"lit_by(", entity_name(op.r0), ", ", entity_name(op.r1),
                                          "): the second argument must be a flame (lokum, a prop or item with a flame block) or a beam with an hour"}));
                        ok = false;
                    }
                    break;
                case Func::Lit: case Func::FlameHour: case Func::Kept:
                    if (!is_flame(op.r0)) {
                        err(v, path, cat({func_name(op.func), "(", entity_name(op.r0), "): not a flame (lokum, or a prop or item with a flame block)"}));
                        ok = false;
                    }
                    break;
                default: break;
            }
        }
        return ok;
    }
    bool is_flame(EntityRef e) const {
        const std::size_t i = static_cast<std::size_t>(e.index < 0 ? 0 : e.index);
        if (e.kind == EntityKind::Companion) return true;
        if (e.kind == EntityKind::Prop) return i < early_.prop_flame.size() && early_.prop_flame[i] != 0;
        if (e.kind == EntityKind::Item) return i < early_.item_flame.size() && early_.item_flame[i] != 0;
        return false;
    }
    bool is_of_place(EntityRef e) const {
        const std::size_t i = static_cast<std::size_t>(e.index < 0 ? 0 : e.index);
        switch (e.kind) {
            case EntityKind::Prop: return i < early_.prop_place.size() && early_.prop_place[i] != 0;
            case EntityKind::Light: return i < early_.light_place.size() && early_.light_place[i] != 0;
            case EntityKind::Actor: return i < early_.actor_place.size() && early_.actor_place[i] != 0;
            case EntityKind::Emitter: return i < early_.emitter_place.size() && early_.emitter_place[i] != 0;
            default: return false;
        }
    }
    std::string entity_name(EntityRef e) const {
        for (const auto& kv : ids_) {
            if (kv.second == e) return kv.first;
        }
        return "?";
    }

    // ---------------------------------------------------------------- variables
    VarId declare_var(const std::string& name, VarKind kind, float initial, const Value& at, std::string_view path) {
        if (!is_valid_dotted_name(name)) {
            err(at, path, cat({"\"", name, "\" is not a valid variable name ([a-z_][a-z0-9_]* with optional .parts)"}));
            return no_var;
        }
        if (vars_.find(name) != vars_.end()) {
            err(at, path, cat({"variable \"", name, "\" is declared twice (automatic variables such as <flame>.lit, <ride>.progress and puzzle outputs are declared by the loader)"}));
            return no_var;
        }
        VarSpec s;
        s.name = name;
        s.kind = kind;
        s.initial = initial;
        const VarId id = static_cast<VarId>(c_.vars.size());
        c_.vars.push_back(std::move(s));
        vars_.emplace(name, id);
        return id;
    }
    VarId var_ref(const Value& v, std::string_view path) {
        if (!v.is_string()) {
            err(v, path, "expected a variable name");
            return no_var;
        }
        const VarId id = find_var(v.as_string());
        if (id == no_var) err(v, path, cat({"unknown variable \"", v.as_string(), "\""}));
        return id;
    }

    // ---------------------------------------------------------------- the first pass
    void register_id(const std::string& id, EntityKind kind, Index index, const Value& at, std::string_view path);
    void collect(const Value& root);
    void collect_array(const Value& root, std::string_view key, EntityKind kind, std::string_view prefix = std::string_view());
    void declare_variables(const Value& root);

    // ---------------------------------------------------------------- sections
    void parse_meta(const Value& v);
    void parse_time(const Value& v);
    void parse_sky(const Value& v);
    void parse_rail(const Value& v);
    void parse_zones(const Value& v);
    void parse_portals(const Value& v);
    void parse_rides(const Value& v);
    void parse_static(const Value& v);
    void parse_props(const Value& v);
    void parse_lights(const Value& v);
    void parse_actors(const Value& v);
    void parse_items(const Value& v);
    void parse_slots(const Value& v);
    void parse_interactables(const Value& v);
    void parse_spots(const Value& v);
    void parse_rules(const Value* computed, const Value* integrators);
    void parse_triggers(const Value& v);
    void parse_scripts(const Value& v);
    void parse_hints(const Value& v);
    void parse_puzzles(const Value& v);
    void parse_camera(const Value& v);
    void parse_audio(const Value& v);
    void parse_particles(const Value& v);
    void parse_postcard(const Value& v);
    void parse_hour_light(const Value& v);
    void parse_notebook(const Value& v);
    void parse_start(const Value& v);
    void finish(const Value& root);

    // ---------------------------------------------------------------- shared pieces
    bool anchor(const Value& v, std::string_view path, Anchor& out, bool allow_entity);
    bool anchor_field(json::Fields& f, std::string_view key, bool required, std::string_view path, Anchor& out, bool allow_entity) {
        const Value* v = required ? f.req(key) : f.opt(key);
        if (v == nullptr) return false;
        return anchor(*v, pk(path, key), out, allow_entity);
    }
    bool rail_anchor_field(json::Fields& f, std::string_view key, bool required, std::string_view path, Anchor& out) {
        const Value* v = required ? f.req(key) : f.opt(key);
        if (v == nullptr) return false;
        if (!anchor(*v, pk(path, key), out, false)) return false;
        if (out.kind != AnchorKind::Rail) {
            err(*v, pk(path, key), "expected a place on the rail: a node id or {\"seg\": id, \"s\" | \"x\": number}");
            return false;
        }
        return true;
    }
    void binds(const Value& v, std::string_view path, BindOwner owner, bool of_place, std::vector<Binding>& out);
    void flame(const Value& v, std::string_view path, bool item, Index owner_index, FlameSpec& out);
    void place_keys(json::Fields& f, std::string_view path, PlaceSpec& out, bool actor);
    bool flame_init(const Value& v, std::string_view path, FlameInit& out, bool allow_flame_source);
    ListId action_list(const Value& v, std::string_view path);
    ListId list_field(json::Fields& f, std::string_view key, std::string_view path) {
        const Value* v = f.opt(key);
        if (v == nullptr) return no_list;
        return action_list(*v, pk(path, key));
    }
    bool action(const Value& v, std::string_view path, Action& a);
    Vec3 world_position(const Anchor& a, std::int32_t depth = 0) const;
    std::vector<StrId> clip_list(json::Fields& f, std::string_view key, std::string_view path);
    std::vector<std::pair<StrId, StrId>> outfit(json::Fields& f, std::string_view key, std::string_view path);
    void cam_params(const Value& v, std::string_view path, CameraParams& out, std::uint32_t& mask);
    float hour_value(json::Fields& f, std::string_view key, float fallback, std::string_view path) {
        return num(f, key, fallback, 0.0f, 24.0f, path);
    }

    json::Diag diag_;
    const Catalog& cat_;
    Chapter& c_;
    HourParams hp_;
    Early early_;
    std::map<std::string, StrId> strings_;
    std::map<std::string, EntityRef> ids_;
    std::map<std::string, std::string> id_where_;     // id -> path of its definition
    std::map<std::string, VarId> vars_;
    std::map<std::string, Index> assets_;
    std::vector<Index> item_slot_from_item_;          // per item: the slot named by its "at"
};

// ====================================================================== first pass

void Loader::register_id(const std::string& id, EntityKind kind, Index index, const Value& at, std::string_view path) {
    if (id.empty()) return;
    if (id == "lale" || id == "lokum") {
        err(at, path, cat({"\"", id, "\" is reserved (Lale and Lokum exist in every chapter)"}));
        return;
    }
    const auto it = id_where_.find(id);
    if (it != id_where_.end()) {
        err(at, path, cat({"id \"", id, "\" is already used by ", it->second, " (all ids of a chapter share one namespace)"}));
        return;
    }
    id_where_.emplace(id, std::string(path));
    if (kind != EntityKind::None) ids_.emplace(id, EntityRef{kind, index});
}

void Loader::collect_array(const Value& root, std::string_view key, EntityKind kind, std::string_view prefix) {
    const Value* arr = root.find(key);
    if (arr == nullptr || !arr->is_array()) return;
    for (std::size_t i = 0; i < arr->size(); ++i) {
        const Value& e = arr->at(i);
        if (!e.is_object()) continue;
        const Value* id = e.find("id");
        if (id == nullptr || !id->is_string() || !is_valid_id(id->as_string())) continue;  // reported by the section
        register_id(std::string(id->as_string()), kind, static_cast<Index>(i), *id, pi(cat({prefix, key}), i));
    }
}

void Loader::collect(const Value& root) {
    ids_.emplace("lale", lale_ref());
    ids_.emplace("lokum", lokum_ref());
    if (const Value* rail = root.find("rail")) {
        if (rail->is_object()) {
            collect_array(*rail, "nodes", EntityKind::Node, "rail.");
            collect_array(*rail, "segments", EntityKind::Segment, "rail.");
        }
    }
    collect_array(root, "portals", EntityKind::Portal);
    collect_array(root, "rides", EntityKind::Ride);
    collect_array(root, "zones", EntityKind::Zone);
    collect_array(root, "spots", EntityKind::Spot);
    collect_array(root, "props", EntityKind::Prop);
    collect_array(root, "lights", EntityKind::Light);
    collect_array(root, "actors", EntityKind::Actor);
    collect_array(root, "items", EntityKind::Item);
    collect_array(root, "slots", EntityKind::Slot);
    collect_array(root, "interactables", EntityKind::Interactable);
    collect_array(root, "triggers", EntityKind::Trigger);
    collect_array(root, "puzzles", EntityKind::Puzzle);
    collect_array(root, "particles", EntityKind::Emitter);
    if (const Value* cam = root.find("camera")) {
        if (cam->is_object()) collect_array(*cam, "shots", EntityKind::Shot, "camera.");
    }
    if (const Value* au = root.find("audio")) {
        if (au->is_object()) collect_array(*au, "emitters", EntityKind::None, "audio.");  // reserved ids (sound emitters)
    }
    if (const Value* nb = root.find("notebook")) {
        if (nb->is_object()) collect_array(*nb, "pages", EntityKind::Page, "notebook.");
    }
    if (const Value* sc = root.find("scripts")) {
        if (sc->is_object()) {
            for (std::size_t i = 0; i < sc->size(); ++i) {
                const json::Member& m = sc->member(i);
                if (!is_valid_id(m.key)) continue;  // reported later
                register_id(m.key, EntityKind::Script, static_cast<Index>(i), m.value, cat({"scripts.", m.key}));
            }
        }
    }
    // Facts expressions need before the sections are parsed.
    auto arr = [&](std::string_view key) -> const Value* {
        const Value* a = root.find(key);
        return (a != nullptr && a->is_array()) ? a : nullptr;
    };
    auto true_key = [](const Value& e, std::string_view key) {
        const Value* v = e.is_object() ? e.find(key) : nullptr;
        return v != nullptr && v->is_bool() && v->as_bool(false);
    };
    if (const Value* props = arr("props")) {
        for (std::size_t i = 0; i < props->size(); ++i) {
            const Value& p = props->at(i);
            std::vector<std::string> poses{"base"};
            if (const Value* ps = p.is_object() ? p.find("poses") : nullptr) {
                if (ps->is_object()) {
                    for (std::size_t k = 0; k < ps->size(); ++k) poses.push_back(ps->member(k).key);
                }
            }
            early_.prop_poses.push_back(std::move(poses));
            early_.prop_flame.push_back(p.is_object() && p.find("flame") != nullptr ? 1 : 0);
            early_.prop_place.push_back(true_key(p, "of_place") ? 1 : 0);
        }
    }
    if (const Value* items = arr("items")) {
        for (std::size_t i = 0; i < items->size(); ++i) {
            const Value& it = items->at(i);
            early_.item_flame.push_back((it.is_object() && it.find("flame") != nullptr) || true_key(it, "flammable") ? 1 : 0);
        }
    }
    if (const Value* lights = arr("lights")) {
        for (std::size_t i = 0; i < lights->size(); ++i) early_.light_place.push_back(true_key(lights->at(i), "of_place") ? 1 : 0);
    }
    if (const Value* parts = arr("particles")) {
        for (std::size_t i = 0; i < parts->size(); ++i) early_.emitter_place.push_back(true_key(parts->at(i), "of_place") ? 1 : 0);
    }
    if (const Value* actors = arr("actors")) {
        for (std::size_t i = 0; i < actors->size(); ++i) {
            const Value& a = actors->at(i);
            early_.actor_place.push_back(true_key(a, "of_place") ? 1 : 0);
            std::vector<std::string> states;
            if (const Value* sch = a.is_object() ? a.find("schedule") : nullptr) {
                if (sch->is_array()) {
                    for (std::size_t k = 0; k < sch->size(); ++k) {
                        const Value* st = sch->at(k).is_object() ? sch->at(k).find("state") : nullptr;
                        if (st != nullptr && st->is_string()) states.emplace_back(st->as_string());
                    }
                }
            }
            early_.actor_states.push_back(std::move(states));
        }
    }
    if (const Value* puzzles = arr("puzzles")) {
        for (std::size_t i = 0; i < puzzles->size(); ++i) {
            const Value& p = puzzles->at(i);
            const Value* kind = p.is_object() ? p.find("kind") : nullptr;
            const bool beam = kind != nullptr && kind->as_string() == "beam";
            early_.beam_hour.push_back(beam && p.find("hour") != nullptr ? 1 : 0);
            std::vector<std::string> tokens;
            if (kind != nullptr && kind->as_string() == "sequence") {
                if (const Value* t = p.find("tokens")) {
                    if (t->is_array()) {
                        for (std::size_t k = 0; k < t->size(); ++k) {
                            if (t->at(k).is_string()) tokens.emplace_back(t->at(k).as_string());
                        }
                    }
                }
            }
            early_.seq_tokens.push_back(std::move(tokens));
        }
    }
}

void Loader::declare_variables(const Value& root) {
    // Plain variables.
    if (const Value* vars = root.find("vars")) {
        if (!vars->is_object()) {
            err(*vars, "vars", "expected an object {name: number}");
        } else {
            for (std::size_t i = 0; i < vars->size(); ++i) {
                const json::Member& m = vars->member(i);
                const std::string path = cat({"vars.", m.key});
                float initial = 0.0f;
                if (m.value.is_number() && is_finite(m.value.as_float(0.0f))) {
                    initial = m.value.as_float(0.0f);
                } else if (m.value.is_bool()) {
                    initial = m.value.as_bool(false) ? 1.0f : 0.0f;
                } else {
                    err(m.value, path, "expected a number (booleans are 0 / 1)");
                }
                if (is_valid_id(m.key)) register_id(m.key, EntityKind::Var, static_cast<Index>(c_.vars.size()), m.value, path);
                declare_var(m.key, VarKind::Plain, initial, m.value, path);
            }
        }
    }
    for (const char* section : {"computed", "integrators"}) {
        const Value* obj = root.find(section);
        if (obj == nullptr) continue;
        if (!obj->is_object()) {
            err(*obj, section, "expected an object {name: ...}");
            continue;
        }
        const bool integ = std::string_view(section) == "integrators";
        for (std::size_t i = 0; i < obj->size(); ++i) {
            const json::Member& m = obj->member(i);
            const std::string path = cat({section, ".", m.key});
            if (is_valid_id(m.key)) register_id(m.key, EntityKind::Var, static_cast<Index>(c_.vars.size()), m.value, path);
            declare_var(m.key, integ ? VarKind::Integrator : VarKind::Computed, 0.0f, m.value, path);
        }
    }
    // Automatic variables (DATA_FORMATS R.1). Lokum's and Lale's first.
    const Value* start = root.find("start");
    const Value& here = start != nullptr ? *start : root;
    c_.flames.clear();
    FlameRef lokum;
    lokum.owner = FlameOwner::Lokum;
    lokum.lit_var = declare_var("lokum.flame", VarKind::FlameLit, 0.0f, here, "lokum.flame");
    lokum.hour_var = declare_var("lokum.flame_hour", VarKind::Output, -1.0f, here, "lokum.flame_hour");
    c_.flames.push_back(lokum);
    declare_var("lokum.settled", VarKind::Output, 0.0f, here, "lokum.settled");
    declare_var("lale.matches", VarKind::Plain, 1.0f, here, "lale.matches");
    auto flame_vars = [&](std::string_view key, const std::vector<std::uint8_t>& is_flame_v, FlameOwner owner) {
        const Value* a = root.find(key);
        if (a == nullptr || !a->is_array()) return;
        for (std::size_t i = 0; i < a->size() && i < is_flame_v.size(); ++i) {
            if (is_flame_v[i] == 0) continue;
            const Value* id = a->at(i).find("id");
            if (id == nullptr || !id->is_string() || !is_valid_id(id->as_string())) continue;
            const std::string name(id->as_string());
            FlameRef f;
            f.owner = owner;
            f.index = static_cast<Index>(i);
            f.lit_var = declare_var(name + ".lit", VarKind::FlameLit, 0.0f, *id, pi(key, i));
            f.hour_var = declare_var(name + ".hour", VarKind::Output, -1.0f, *id, pi(key, i));
            c_.flames.push_back(f);
        }
    };
    flame_vars("props", early_.prop_flame, FlameOwner::Prop);
    flame_vars("items", early_.item_flame, FlameOwner::Item);
    if (const Value* rides = root.find("rides")) {
        if (rides->is_array()) {
            for (std::size_t i = 0; i < rides->size(); ++i) {
                const Value* id = rides->at(i).is_object() ? rides->at(i).find("id") : nullptr;
                if (id == nullptr || !id->is_string() || !is_valid_id(id->as_string())) continue;
                declare_var(cat({id->as_string(), ".progress"}), VarKind::Output, 0.0f, *id, pi("rides", i));
                declare_var(cat({id->as_string(), ".active"}), VarKind::Output, 0.0f, *id, pi("rides", i));
            }
        }
    }
    if (const Value* puzzles = root.find("puzzles")) {
        if (puzzles->is_array()) {
            for (std::size_t i = 0; i < puzzles->size(); ++i) {
                const Value& p = puzzles->at(i);
                const Value* id = p.is_object() ? p.find("id") : nullptr;
                const Value* kind = p.is_object() ? p.find("kind") : nullptr;
                if (id == nullptr || !id->is_string() || !is_valid_id(id->as_string()) || kind == nullptr) continue;
                const std::string base(id->as_string());
                const std::string path = pi("puzzles", i);
                auto out = [&](std::string_view field) { declare_var(cat({base, ".", field}), VarKind::Output, 0.0f, *id, path); };
                auto named = [&](std::string_view key, std::string_view suffix) {
                    const Value* a = p.find(key);
                    if (a == nullptr || !a->is_array()) return;
                    for (std::size_t k = 0; k < a->size(); ++k) {
                        const Value* nid = a->at(k).is_object() ? a->at(k).find("id") : nullptr;
                        if (nid == nullptr || !nid->is_string() || !is_valid_id(nid->as_string())) continue;
                        if (suffix.empty()) {
                            out(nid->as_string());
                        } else {
                            out(cat({nid->as_string(), ".angle"}));
                            out(cat({nid->as_string(), ".teeth"}));
                        }
                    }
                };
                const std::string_view k = kind->as_string();
                if (k == "shadow") {
                    for (const char* fld : {"x", "y", "z", "dist", "on"}) out(fld);
                } else if (k == "beam") {
                    named("targets", "");
                    named("mirrors", "");
                    out("bounces");
                    out("lit");
                } else if (k == "sequence") {
                    for (const char* fld : {"progress", "done", "errors"}) out(fld);
                } else if (k == "gears") {
                    for (const char* fld : {"connected", "ratio", "speed"}) out(fld);
                    named("pegs", "peg");
                }
            }
        }
    }
}

// ====================================================================== anchors

bool Loader::anchor(const Value& v, std::string_view path, Anchor& out, bool allow_entity) {
    out = Anchor{};
    if (v.is_array()) {
        float a[3] = {0.0f, 0.0f, 0.0f};
        if (!vec(v, path, a, 3)) return false;
        out.kind = AnchorKind::World;
        out.pos = Vec3{a[0], a[1], a[2]};
        return true;
    }
    if (v.is_string()) {
        const EntityRef e = find_entity(v.as_string());
        if (e.kind != EntityKind::Node) {
            err(v, path, cat({"\"", v.as_string(), "\" is not a rail node (a place is [x, y, z], a node id, {\"seg\": ...} or {\"on\": ...})"}));
            return false;
        }
        const RailNode& n = c_.nodes[static_cast<std::size_t>(e.index)];
        if (n.segments.empty()) {
            err(v, path, cat({"node \"", n.id, "\" is not on any segment"}));
            return false;
        }
        const Index seg = n.segments.front();
        const RailSegment& s = c_.segments[static_cast<std::size_t>(seg)];
        out.kind = AnchorKind::Rail;
        out.rail.segment = seg;
        out.rail.s = s.a == e.index ? 0.0f : s.path.length();
        return true;
    }
    if (!v.is_object()) {
        err(v, path, "expected a place: [x, y, z], a node id, {\"seg\": id, \"s\" | \"x\": m} or {\"on\": id}");
        return false;
    }
    json::Fields f(v, diag_, path);
    if (f.has("seg")) {
        const Index seg = index_field(f, "seg", true, path, EntityKind::Segment, "a rail segment");
        const bool has_s = f.has("s");
        const bool has_x = f.has("x");
        if (has_s == has_x) err(v, path, "give exactly one of \"s\" (metres from the segment's start) or \"x\"");
        const float s = num(f, "s", 0.0f, -1.0e6f, 1.0e6f, path);
        const float x = num(f, "x", 0.0f, -1.0e6f, 1.0e6f, path);
        vec3(f, "offset", path, out.pos);
        f.finish();
        if (seg < 0) return false;
        const RailSegment& sg = c_.segments[static_cast<std::size_t>(seg)];
        out.kind = AnchorKind::Rail;
        out.rail.segment = seg;
        if (has_s) {
            if (s < 0.0f || s > sg.path.length() + 1e-3f) {
                err(v, path, cat({"s = ", fmt_f(s), " is outside segment \"", sg.id, "\" (length ", fmt_f(sg.path.length(), 3), ")"}));
                return false;
            }
            out.rail.s = clamp_of(s, 0.0f, sg.path.length());
        } else if (has_x) {
            const float sx = sg.path.s_at_x(x);
            if (sx < 0.0f) {
                err(v, path, cat({"x = ", fmt_f(x), " is not on segment \"", sg.id, "\""}));
                return false;
            }
            out.rail.s = sx;
        }
        return true;
    }
    if (f.has("on")) {
        if (!allow_entity) {
            f.opt("on");
            err(v, path, "this place cannot be attached to an entity (use [x, y, z] or a rail place)");
            return false;
        }
        out.kind = AnchorKind::Entity;
        out.entity = ref_field(f, "on", true, path,
                               bit(EntityKind::Prop) | bit(EntityKind::Actor) | bit(EntityKind::Item) |
                                   bit(EntityKind::Player) | bit(EntityKind::Companion),
                               "a prop, actor, item, lale or lokum");
        out.socket = str_field(f, "socket", false, path);
        vec3(f, "offset", path, out.pos);
        f.finish();
        return !is_none(out.entity);
    }
    f.finish();
    err(v, path, "expected {\"seg\": id, \"s\" | \"x\": m} or {\"on\": id, \"socket\": name, \"offset\": [x, y, z]}");
    return false;
}

Vec3 Loader::world_position(const Anchor& a, std::int32_t depth) const {
    switch (a.kind) {
        case AnchorKind::World: return a.pos;
        case AnchorKind::Rail: {
            if (a.rail.segment < 0 || static_cast<std::size_t>(a.rail.segment) >= c_.segments.size()) return a.pos;
            return c_.segments[static_cast<std::size_t>(a.rail.segment)].path.point_at(a.rail.s) + a.pos;
        }
        case AnchorKind::Entity: {
            if (depth > 8) return a.pos;
            const std::size_t i = static_cast<std::size_t>(a.entity.index < 0 ? 0 : a.entity.index);
            Xform parent;
            bool known = false;
            if (a.entity.kind == EntityKind::Prop && i < c_.props.size()) {
                const Prop& p = c_.props[i];
                parent = p.poses.empty() ? Xform{} : p.poses[0].xform;
                if (p.at.kind != AnchorKind::World) parent.pos = world_position(p.at, depth + 1) + parent.pos;
                known = true;
                if (a.socket != no_str && p.asset >= 0) {
                    if (const AssetInfo* info = cat_.asset(c_.assets[static_cast<std::size_t>(p.asset)])) {
                        if (const AssetSocket* s = find_socket(*info, c_.strings[static_cast<std::size_t>(a.socket)])) {
                            parent = compose(parent, s->xform);
                        }
                    }
                }
            } else if (a.entity.kind == EntityKind::Actor && i < c_.actors.size()) {
                parent.pos = world_position(c_.actors[i].at, depth + 1);
                known = true;
            } else if (a.entity.kind == EntityKind::Item && i < c_.items.size()) {
                parent.pos = world_position(c_.items[i].home, depth + 1);
                known = true;
            }
            if (!known) return a.pos;
            return parent.pos + rotate(parent.rot, mul(parent.scale, a.pos));
        }
    }
    return a.pos;
}

// ====================================================================== bindings, flames, places

void Loader::binds(const Value& v, std::string_view path, BindOwner owner, bool of_place, std::vector<Binding>& out) {
    if (!v.is_array()) {
        err(v, path, "expected an array of bindings");
        return;
    }
    for (std::size_t i = 0; i < v.size(); ++i) {
        const std::string w = pi(path, i);
        json::Fields f(v.at(i), diag_, w);
        if (!f.valid()) continue;
        Binding b;
        const Value* pv = f.req("param");
        if (pv != nullptr) {
            const std::string_view name = pv->as_string();
            std::int32_t idx = -1;
            switch (owner) {
                case BindOwner::Prop: idx = index_in(prop_param_names, name); break;
                case BindOwner::Light: idx = index_in(light_param_names, name); break;
                case BindOwner::Actor: idx = index_in(actor_param_names, name); break;
                case BindOwner::Emitter: idx = index_in(emitter_param_names, name); break;
                case BindOwner::Ambience: idx = index_in(ambience_param_names, name); break;
                case BindOwner::Sound: idx = index_in(sound_param_names, name); break;
                case BindOwner::Sky: {
                    SkyField sf = SkyField::SunLux;
                    bool is_color = false;
                    if (pv->is_string() && sky_field_from_json_name(name, sf, is_color)) {
                        if (is_color) {
                            err(*pv, pk(w, "param"), cat({"\"", name, "\" is a colour: bind its channels through sky keys instead"}));
                        } else {
                            idx = static_cast<std::int32_t>(sf);
                        }
                    }
                    if (idx < 0 && !is_color) err(*pv, pk(w, "param"), cat({"unknown sky field \"", name, "\""}));
                    break;
                }
            }
            if (owner != BindOwner::Sky && idx < 0) {
                std::string list;
                auto add_names = [&list](const std::string_view* names, std::size_t n) {
                    for (std::size_t k = 0; k < n; ++k) {
                        if (k > 0) list.append(" ");
                        list.append(names[k]);
                    }
                };
                switch (owner) {
                    case BindOwner::Prop: add_names(prop_param_names, sizeof(prop_param_names) / sizeof(prop_param_names[0])); break;
                    case BindOwner::Light: add_names(light_param_names, sizeof(light_param_names) / sizeof(light_param_names[0])); break;
                    case BindOwner::Actor: add_names(actor_param_names, sizeof(actor_param_names) / sizeof(actor_param_names[0])); break;
                    case BindOwner::Emitter: add_names(emitter_param_names, sizeof(emitter_param_names) / sizeof(emitter_param_names[0])); break;
                    case BindOwner::Ambience: add_names(ambience_param_names, sizeof(ambience_param_names) / sizeof(ambience_param_names[0])); break;
                    case BindOwner::Sound: add_names(sound_param_names, sizeof(sound_param_names) / sizeof(sound_param_names[0])); break;
                    case BindOwner::Sky: break;
                }
                err(*pv, pk(w, "param"), cat({"unknown parameter \"", name, "\" (expected one of: ", list, ")"}));
            }
            b.param = idx < 0 ? 0 : idx;
        }
        const Value* by = f.opt("by");
        if (by == nullptr || (by->is_string() && by->as_string() == "hour")) {
            b.input = BindInput::Hour;
        } else if (by->is_string() && by->as_string() == "here") {
            b.input = BindInput::Here;
            if (!of_place) err(*by, pk(w, "by"), "\"by\": \"here\" (the local hour) needs the owner authored \"of_place\": true");
        } else {
            b.input = BindInput::Expr;
            b.by = expr(*by, pk(w, "by"), of_place ? ExprCtx::Here : ExprCtx::Plain);
        }
        const bool hourly = b.input != BindInput::Expr;
        Interp interp = Interp::Cubic;
        if (const Value* iv = f.opt("interp")) {
            if (!iv->is_string() || !parse_interp(iv->as_string(), interp)) err(*iv, pk(w, "interp"), "expected step, linear or cubic");
        }
        const std::int32_t mode = choice(f, "mode", {"set", "mul", "add"}, 0, w);
        b.mode = static_cast<BindMode>(mode);
        const bool has_smooth = f.has("smooth");
        b.smooth = num(f, "smooth", 0.0f, 0.0f, 60.0f, w);
        if (b.input == BindInput::Here && !has_smooth) b.smooth = hp_.here_smooth_s;
        b.cycle = num(f, "cycle", hourly ? 24.0f : 0.0f, 0.0f, 1000.0f, w);
        if (hourly && b.cycle <= 0.0f) {
            err(*f.opt("cycle"), pk(w, "cycle"), "an hour binding needs a cycle > 0 (default 24)");
            b.cycle = 24.0f;
        }
        b.blink = num(f, "blink", 0.0f, 0.0f, 10.0f, w);
        if (b.blink > 0.0f && b.input != BindInput::Here) warn(*f.opt("blink"), pk(w, "blink"), "blink only acts on \"by\": \"here\" bindings");
        if (const Value* keys = f.opt("keys")) {
            std::vector<Key> ks;
            bool ok = keys->is_array() && keys->size() > 0;
            if (!ok) err(*keys, pk(w, "keys"), "expected [[input, value], ...] with at least one key");
            for (std::size_t k = 0; ok && k < keys->size(); ++k) {
                float kv[2] = {0.0f, 0.0f};
                if (!vec(keys->at(k), pk(w, "keys"), kv, 2)) {
                    ok = false;
                    break;
                }
                if (!ks.empty() && !(kv[0] > ks.back().x)) {
                    err(keys->at(k), pk(w, "keys"),
                        "inputs must increase strictly (hour keys: write them increasing within one 24 h span; the curve wraps from the last key to the first)");
                    ok = false;
                    break;
                }
                ks.push_back(Key{kv[0], kv[1]});
            }
            if (ok) {
                float period = 0.0f;
                if (b.cycle > 0.0f) {
                    const float span = ks.back().x - ks.front().x;
                    if (span > b.cycle + 1e-4f) {
                        err(*keys, pk(w, "keys"), cat({"the keys span ", fmt_f(span), " but the cycle is ", fmt_f(b.cycle)}));
                        ok = false;
                    } else if (span < b.cycle - 1e-4f) {
                        period = b.cycle;  // wraps from the last key to the first + cycle
                    }
                    // span == cycle: one full turn (a clock hand); the input is wrapped into the
                    // keys' span and the curve itself does not wrap.
                }
                if (ok && !b.curve.set(ks, interp, period)) {
                    err(*keys, pk(w, "keys"), "invalid keys (non-finite or not increasing)");
                }
            }
        } else if (f.has("interp")) {
            warn(*f.opt("interp"), pk(w, "interp"), "interp without keys has no effect");
        }
        f.finish();
        out.push_back(std::move(b));
    }
}

void Loader::place_keys(json::Fields& f, std::string_view path, PlaceSpec& out, bool actor) {
    out.of_place = flag(f, "of_place", false, path);
    const std::string_view anchor_key = actor ? "anchor" : "hour_anchor";
    if (f.has(anchor_key)) {
        out.has_anchor = vec3(f, anchor_key, path, out.anchor);
        if (!out.of_place) err(*f.opt(anchor_key), pk(path, anchor_key), "an hour anchor needs \"of_place\": true");
    }
    out.lale_shade = flag(f, "lale_shade", false, path);
    if (out.lale_shade && !out.of_place) err(*f.opt("lale_shade"), pk(path, "lale_shade"), "lale_shade needs \"of_place\": true");
}

bool Loader::flame_init(const Value& v, std::string_view path, FlameInit& out, bool allow_flame_source) {
    out = FlameInit{};
    if (v.is_bool()) {
        out.from = v.as_bool(false) ? KindleFrom::Sky : KindleFrom::Out;
        return true;
    }
    if (v.is_string()) {
        if (v.as_string() == "sky") {
            out.from = KindleFrom::Sky;
            return true;
        }
        if (allow_flame_source) {
            const EntityRef e = find_entity(v.as_string());
            if (!is_flame(e)) {
                err(v, path, cat({"\"", v.as_string(), "\" is not a flame (expected \"sky\", {\"lens\": id}, {\"hour\": h} or a flame id)"}));
                return false;
            }
            out.from = KindleFrom::Flame;
            out.flame = e;
            return true;
        }
        err(v, path, "expected \"sky\" or {\"lens\": id}");
        return false;
    }
    if (!v.is_object()) {
        err(v, path, "expected false, {\"from\": \"sky\"}, {\"from\": {\"lens\": id}} or {\"hour\": h}");
        return false;
    }
    json::Fields f(v, diag_, path);
    bool ok = true;
    if (f.has("lens")) {
        const std::string lens = idstr(f, "lens", true, path);
        if (cat_.lens(lens) == nullptr) {
            err(*f.opt("lens"), pk(path, "lens"), cat({"unknown lens \"", lens, "\" (lenses come from game.json)"}));
            ok = false;
        }
        out.from = KindleFrom::Lens;
        out.lens = intern(lens);
    } else if (f.has("hour")) {
        out.from = KindleFrom::Hour;
        out.hour = num(f, "hour", 0.0f, 0.0f, 24.0f, path);
        if (out.hour >= 24.0f) out.hour = 0.0f;
    } else if (f.has("from")) {
        ok = flame_init(*f.opt("from"), pk(path, "from"), out, allow_flame_source);
    } else {
        err(v, path, "expected {\"from\": \"sky\"}, {\"from\": {\"lens\": id}}, {\"lens\": id} or {\"hour\": h}");
        ok = false;
    }
    f.finish();
    return ok;
}

void Loader::flame(const Value& v, std::string_view path, bool item, Index owner_index, FlameSpec& out) {
    out = FlameSpec{};
    out.present = true;
    out.reach = item ? hp_.hand_reach : hp_.prop_reach;
    out.cd = item ? hp_.light.taper_cd : hp_.light.lamp_cd;
    out.light_by_lokum = true;
    json::Fields f(v, diag_, path);
    if (!f.valid()) return;
    if (f.has("point")) {
        out.has_point = vec3(f, "point", path, out.point);
        if (item) warn(*f.opt("point"), pk(path, "point"), "an item's flame point is always the hand flame point (hour_light.hand_flame_point)");
    }
    out.reach = num(f, "reach", out.reach, 0.0f, 50.0f, path);
    const bool has_lit = f.has("lit");
    const bool lit = flag(f, "lit", false, path);
    const bool has_hour = f.has("hour");
    const bool has_from = f.has("from");
    if (has_hour && has_from) err(v, path, "give either \"hour\" or \"from\", not both");
    if (has_hour) {
        out.init.from = KindleFrom::Hour;
        out.init.hour = num(f, "hour", 0.0f, 0.0f, 24.0f, path);
        if (out.init.hour >= 24.0f) out.init.hour = 0.0f;
    } else if (has_from) {
        flame_init(*f.opt("from"), pk(path, "from"), out.init, false);
    } else if (lit) {
        out.init.from = KindleFrom::Sky;
    }
    if (has_lit && !lit && (has_hour || has_from)) err(*f.opt("lit"), pk(path, "lit"), "\"lit\": false with an initial hour: remove the hour or set lit to true");
    if (item && out.init.from != KindleFrom::Out) {
        err(v, path, "an item's flame starts out (it burns only in Lale's hand, R1.5)");
        out.init = FlameInit{};
    }
    out.fixed = flag(f, "fixed", false, path);
    if (out.fixed && out.init.from == KindleFrom::Out) err(v, path, "a fixed flame must start lit (\"lit\": true with \"hour\")");
    out.snuff_if = expr_field(f, "snuff_if", false, path, ExprCtx::Plain);
    if (out.snuff_if != no_expr && !out.fixed) warn(*f.opt("snuff_if"), pk(path, "snuff_if"), "snuff_if only matters on a fixed flame");
    if (const Value* lb = f.opt("light_by")) {
        out.light_by_lokum = false;
        if (!lb->is_array()) {
            err(*lb, pk(path, "light_by"), "expected an array of flame item ids and \"lokum\"");
        } else {
            for (std::size_t i = 0; i < lb->size(); ++i) {
                const Value& e = lb->at(i);
                if (e.is_string() && e.as_string() == "lokum") {
                    out.light_by_lokum = true;
                    continue;
                }
                const EntityRef r = ref(e, pi(pk(path, "light_by"), i), bit(EntityKind::Item), "a flame item or \"lokum\"");
                if (is_none(r)) continue;
                if (!is_flame(r)) {
                    err(e, pi(pk(path, "light_by"), i), cat({"item \"", e.as_string(), "\" has no flame block"}));
                    continue;
                }
                if (item && r.index == owner_index) continue;
                out.light_by_items.push_back(r.index);
            }
        }
    } else {
        for (std::size_t i = 0; i < early_.item_flame.size(); ++i) {
            if (early_.item_flame[i] != 0 && !(item && static_cast<Index>(i) == owner_index)) out.light_by_items.push_back(static_cast<Index>(i));
        }
    }
    out.catch_if = expr_field(f, "catch_if", false, path, ExprCtx::Catch);
    out.snuff = static_cast<SnuffMode>(choice(f, "snuff", {"hold", "never"}, 0, path));
    out.glass = flag(f, "glass", true, path);
    out.cd = num(f, "cd", out.cd, 0.0f, 1.0e5f, path);
    out.radius = num(f, "radius", out.radius, 0.0f, 20.0f, path);
    out.on_lit = list_field(f, "do_lit", path);
    out.on_refused = list_field(f, "do_refused", path);
    out.on_snuffed = list_field(f, "do_snuffed", path);
    if (out.on_refused != no_list && out.catch_if == no_expr) warn(*f.opt("do_refused"), pk(path, "do_refused"), "do_refused never runs without a catch_if");
    f.finish();
}

std::vector<StrId> Loader::clip_list(json::Fields& f, std::string_view key, std::string_view path) {
    std::vector<StrId> out;
    const Value* v = f.opt(key);
    if (v == nullptr) return out;
    if (!v->is_array()) {
        err(*v, pk(path, key), "expected an array of clip names");
        return out;
    }
    for (std::size_t i = 0; i < v->size(); ++i) {
        const Value& e = v->at(i);
        if (!e.is_string() || !is_valid_id(e.as_string())) {
            err(e, pi(pk(path, key), i), "expected a clip name");
            continue;
        }
        out.push_back(intern(e.as_string()));
    }
    return out;
}

std::vector<std::pair<StrId, StrId>> Loader::outfit(json::Fields& f, std::string_view key, std::string_view path) {
    std::vector<std::pair<StrId, StrId>> out;
    const Value* v = f.opt(key);
    if (v == nullptr) return out;
    if (!v->is_object()) {
        err(*v, pk(path, key), "expected {part_set: variant}");
        return out;
    }
    for (std::size_t i = 0; i < v->size(); ++i) {
        const json::Member& m = v->member(i);
        if (!is_valid_id(m.key) || !m.value.is_string() || !is_valid_id(m.value.as_string())) {
            err(m.value, pk(path, key), "part sets and variants are ids ([a-z0-9_]+)");
            continue;
        }
        out.emplace_back(intern(m.key), intern(m.value.as_string()));
    }
    return out;
}

// ====================================================================== actions

ListId Loader::action_list(const Value& v, std::string_view path) {
    if (!v.is_array()) {
        err(v, path, "expected an action list: [{\"do\": verb, ...}, ...]");
        return no_list;
    }
    std::vector<Action> local;
    local.reserve(v.size());
    for (std::size_t i = 0; i < v.size(); ++i) {
        Action a;
        if (action(v.at(i), pi(path, i), a)) local.push_back(a);
    }
    ActionList l;
    l.first = static_cast<std::int32_t>(c_.actions.size());
    l.count = static_cast<std::int32_t>(local.size());
    for (const Action& a : local) c_.actions.push_back(a);
    const ListId id = static_cast<ListId>(c_.lists.size());
    c_.lists.push_back(l);
    return id;
}

bool Loader::action(const Value& v, std::string_view path, Action& a) {
    a = Action{};
    a.line = v.line;
    a.col = v.col;
    json::Fields f(v, diag_, path);
    if (!f.valid()) return false;
    const Value* dv = f.req("do");
    if (dv == nullptr) return false;
    const std::int32_t k = dv->is_string() ? index_in(action_names, dv->as_string()) : -1;
    if (k < 0) {
        err(*dv, pk(path, "do"), cat({"unknown action \"", dv->as_string(), "\" (see DATA_FORMATS R.2)"}));
        return false;
    }
    a.kind = static_cast<ActionKind>(k);
    a.async = flag(f, "async", false, path);
    a.f0 = 1.0f;
    a.f1 = 1.0f;
    auto ease_field = [&](Ease fallback) {
        Ease e = fallback;
        if (const Value* ev = f.opt("ease")) {
            if (!ev->is_string() || !parse_ease(ev->as_string(), e)) err(*ev, pk(path, "ease"), "unknown easing name");
        }
        return e;
    };
    auto time_field = [&](bool required, float fallback) {
        if (required && !f.has("time")) f.req("time");
        return num(f, "time", fallback, 0.0f, 36000.0f, path);
    };
    auto flame_target = [&](std::string_view key) {
        const Value* t = f.req(key);
        if (t == nullptr) return EntityRef{};
        const EntityRef e = ref(*t, pk(path, key), bit(EntityKind::Prop) | bit(EntityKind::Item) | bit(EntityKind::Companion),
                                "a flame (lokum or a prop / item with a flame block)");
        if (!is_none(e) && !is_flame(e)) {
            err(*t, pk(path, key), cat({"\"", t->as_string(), "\" has no flame block"}));
            return EntityRef{};
        }
        return e;
    };
    auto writable_var = [&](bool allow_flame, bool allow_integrator) {
        const Value* vv = f.req("var");
        if (vv == nullptr) return no_var;
        const VarId id = var_ref(*vv, pk(path, "var"));
        if (id == no_var) return no_var;
        const VarKind kind = c_.vars[static_cast<std::size_t>(id)].kind;
        const bool ok = kind == VarKind::Plain || (allow_flame && kind == VarKind::FlameLit) ||
                        (allow_integrator && kind == VarKind::Integrator);
        if (!ok) {
            err(*vv, pk(path, "var"),
                cat({"\"", vv->as_string(), "\" cannot be written by this action (computed, integrator and output variables belong to their evaluators",
                     allow_flame ? "; flame variables accept set / add" : "", allow_integrator ? "; reset also takes integrators" : "", ")"}));
            return no_var;
        }
        return id;
    };
    const std::uint32_t any_positioned = bit(EntityKind::Player) | bit(EntityKind::Companion) | bit(EntityKind::Node) |
                                         bit(EntityKind::Portal) | bit(EntityKind::Spot) | bit(EntityKind::Prop) |
                                         bit(EntityKind::Light) | bit(EntityKind::Actor) | bit(EntityKind::Item) |
                                         bit(EntityKind::Slot) | bit(EntityKind::Interactable) | bit(EntityKind::Emitter) |
                                         bit(EntityKind::Zone);
    switch (a.kind) {
        case ActionKind::Wait: a.time = time_field(true, 0.0f); break;
        case ActionKind::WaitUntil: a.value = expr_field(f, "if", true, path, ExprCtx::Plain); break;
        case ActionKind::Parallel: {
            const Value* lists = f.req("lists");
            if (lists == nullptr) break;
            if (!lists->is_array() || lists->size() == 0) {
                err(*lists, pk(path, "lists"), "expected [[...], [...]] (at least one list)");
                break;
            }
            std::vector<ListId> kids;
            for (std::size_t i = 0; i < lists->size(); ++i) kids.push_back(action_list(lists->at(i), pi(pk(path, "lists"), i)));
            a.list_first = static_cast<std::int32_t>(c_.child_lists.size());
            a.list_count = static_cast<std::int32_t>(kids.size());
            for (ListId id : kids) c_.child_lists.push_back(id);
            break;
        }
        case ActionKind::Run:
        case ActionKind::Stop: a.target = ref_field(f, "script", true, path, bit(EntityKind::Script), "a script"); break;
        case ActionKind::Set:
            a.var = writable_var(true, false);
            a.value = expr_field(f, "value", true, path, ExprCtx::Plain);
            break;
        case ActionKind::Add:
            a.var = writable_var(true, false);
            a.value = expr_field(f, "value", true, path, ExprCtx::Plain);
            a.f1 = num(f, "mod", 0.0f, 0.0f, 1.0e6f, path);
            break;
        case ActionKind::Reset:
            a.var = writable_var(false, true);
            a.value = expr_field(f, "value", false, path, ExprCtx::Plain);
            break;
        case ActionKind::TweenVar:
            a.var = writable_var(false, false);
            a.value = expr_field(f, "to", true, path, ExprCtx::Plain);
            a.time = time_field(true, 0.0f);
            a.ease = ease_field(Ease::InOutSine);
            break;
        case ActionKind::Give:
        case ActionKind::Take: a.target = ref_field(f, "item", true, path, bit(EntityKind::Item), "an item"); break;
        case ActionKind::PlaceItem: {
            a.target = ref_field(f, "item", true, path, bit(EntityKind::Item), "an item");
            const Value* at = f.req("at");
            if (at != nullptr) {
                if (at->is_object() && at->find("slot") != nullptr) {
                    json::Fields sf(*at, diag_, pk(path, "at"));
                    a.target2 = ref_field(sf, "slot", true, pk(path, "at"), bit(EntityKind::Slot), "a slot");
                    sf.finish();
                } else {
                    a.has_at = anchor(*at, pk(path, "at"), a.at, true);
                }
            }
            break;
        }
        case ActionKind::SeqPush:
        case ActionKind::SeqReset: {
            a.target = ref_field(f, "puzzle", true, path, bit(EntityKind::Puzzle), "a sequence puzzle");
            const bool is_seq = a.target.index >= 0 && static_cast<std::size_t>(a.target.index) < early_.seq_tokens.size() &&
                                !early_.seq_tokens[static_cast<std::size_t>(a.target.index)].empty();
            if (!is_none(a.target) && !is_seq) err(*f.opt("puzzle"), pk(path, "puzzle"), "not a sequence puzzle");
            if (a.kind == ActionKind::SeqPush) {
                const std::string token = idstr(f, "token", true, path);
                if (is_seq && !token.empty()) {
                    const std::vector<std::string>& toks = early_.seq_tokens[static_cast<std::size_t>(a.target.index)];
                    if (std::find(toks.begin(), toks.end(), token) == toks.end()) {
                        warn(*f.opt("token"), pk(path, "token"), cat({"\"", token, "\" is not one of the sequence's tokens (it always counts as wrong)"}));
                    }
                }
                if (!token.empty()) a.name = intern(token);
            }
            break;
        }
        case ActionKind::Pose: {
            a.target = ref_field(f, "prop", true, path, bit(EntityKind::Prop), "a prop");
            const std::string pose = idstr(f, "pose", true, path);
            if (!is_none(a.target) && !pose.empty() && !is_state_name(a.target, pose)) {
                err(*f.opt("pose"), pk(path, "pose"), cat({"prop has no pose \"", pose, "\""}));
            }
            if (!pose.empty()) a.name = intern(pose);
            a.time = time_field(false, 0.0f);
            a.ease = ease_field(Ease::InOutSine);
            break;
        }
        case ActionKind::Show:
        case ActionKind::Hide:
            a.target = ref_field(f, "target", true, path, bit(EntityKind::Prop) | bit(EntityKind::Light) | bit(EntityKind::Emitter),
                                 "a prop, light or particle emitter");
            break;
        case ActionKind::ActorGo:
            a.target = ref_field(f, "actor", true, path, bit(EntityKind::Actor), "an actor");
            a.has_at = anchor_field(f, "at", true, path, a.at, true);
            a.f0 = num(f, "speed", 0.0f, 0.0f, 100.0f, path);
            break;
        case ActionKind::ActorPlay:
            a.target = ref_field(f, "actor", true, path, bit(EntityKind::Actor), "an actor");
            a.name = str_field(f, "clip", true, path);
            a.loop = flag(f, "loop", false, path);
            break;
        case ActionKind::ActorFace:
            a.target = ref_field(f, "actor", true, path, bit(EntityKind::Actor), "an actor");
            if (f.has("target") == f.has("yaw")) err(v, path, "give exactly one of \"target\" (an entity) or \"yaw\" (degrees)");
            a.target2 = ref_field(f, "target", false, path, any_positioned, "something with a position");
            a.f0 = num(f, "yaw", 0.0f, -100000.0f, 100000.0f, path);
            break;
        case ActionKind::ActorShow:
        case ActionKind::ActorHide:
            a.target = ref_field(f, "actor", true, path, bit(EntityKind::Actor), "an actor");
            a.time = time_field(false, 0.0f);
            break;
        case ActionKind::ActorResume: a.target = ref_field(f, "actor", true, path, bit(EntityKind::Actor), "an actor"); break;
        case ActionKind::Bubble: {
            a.target = ref_field(f, "who", true, path, bit(EntityKind::Player) | bit(EntityKind::Companion) | bit(EntityKind::Actor),
                                 "lale, lokum or an actor");
            const Value* icons = f.req("icons");
            std::vector<StrId> ids;
            if (icons != nullptr) {
                if (!icons->is_array()) {
                    err(*icons, pk(path, "icons"), "expected an array of icon ids");
                } else {
                    for (std::size_t i = 0; i < icons->size(); ++i) {
                        if (!icons->at(i).is_string() || !is_valid_id(icons->at(i).as_string())) {
                            err(icons->at(i), pi(pk(path, "icons"), i), "expected an icon id");
                            continue;
                        }
                        ids.push_back(intern(icons->at(i).as_string()));
                    }
                }
            }
            a.list_first = static_cast<std::int32_t>(c_.str_pool.size());
            a.list_count = static_cast<std::int32_t>(ids.size());
            for (StrId s : ids) c_.str_pool.push_back(s);
            a.time = time_field(false, 2.0f);
            break;
        }
        case ActionKind::LokumCome:
        case ActionKind::LokumSleep:
        case ActionKind::LokumWake:
        case ActionKind::LockInput:
        case ActionKind::UnlockInput:
        case ActionKind::Title:
        case ActionKind::HintClear:
        case ActionKind::Complete:
        case ActionKind::Credits: break;
        case ActionKind::LokumStay: a.has_at = anchor_field(f, "at", false, path, a.at, false); break;
        case ActionKind::LokumGo:
        case ActionKind::LaleGo: a.has_at = rail_anchor_field(f, "at", true, path, a.at); break;
        case ActionKind::LokumPlay:
        case ActionKind::LalePlay: a.name = str_field(f, "clip", true, path); break;
        case ActionKind::LaleFace:
            if (f.has("target") == f.has("dir")) err(v, path, "give exactly one of \"dir\" (+1 right, -1 left) or \"target\"");
            a.target2 = ref_field(f, "target", false, path, any_positioned, "something with a position");
            a.f0 = num(f, "dir", 1.0f, -1.0f, 1.0f, path);
            if (f.has("dir") && a.f0 != 1.0f && a.f0 != -1.0f) err(*f.opt("dir"), pk(path, "dir"), "expected +1 (right) or -1 (left)");
            break;
        case ActionKind::Sound:
            a.name = sound_field(f, "sound", true, path);
            a.has_at = anchor_field(f, "at", false, path, a.at, true);
            a.f0 = num(f, "gain", 1.0f, 0.0f, 16.0f, path);
            a.f1 = num(f, "pitch", 1.0f, 0.05f, 8.0f, path);
            break;
        case ActionKind::Music: {
            const std::string state = idstr(f, "state", true, path);
            if (!state.empty() && std::find(early_.music_states.begin(), early_.music_states.end(), state) == early_.music_states.end()) {
                err(*f.opt("state"), pk(path, "state"), cat({"unknown music state \"", state, "\" (audio.music.states)"}));
            }
            if (!state.empty()) a.name = intern(state);
            break;
        }
        case ActionKind::Shot:
            a.target = ref_field(f, "shot", true, path, bit(EntityKind::Shot), "a camera shot");
            a.time = num(f, "time", -1.0f, 0.0f, 600.0f, path);
            break;
        case ActionKind::ShotEnd: a.time = time_field(false, 1.0f); break;
        case ActionKind::Fade:
            a.f0 = num(f, "to", 1.0f, 0.0f, 1.0f, path);
            if (!f.has("to")) f.req("to");
            a.time = time_field(false, 1.0f);
            if (const Value* cv = f.opt("color")) color(*cv, pk(path, "color"), a.color);
            break;
        case ActionKind::Teleport: {
            a.has_at = rail_anchor_field(f, "at", true, path, a.at);
            const std::int32_t w = choice(f, "who", {"lale", "lokum", "both"}, 0, path);
            a.who = w == 0 ? Who::Player : (w == 1 ? Who::Companion : Who::Both);
            break;
        }
        case ActionKind::StartRide: a.target = ref_field(f, "ride", true, path, bit(EntityKind::Ride), "a ride"); break;
        case ActionKind::Caption:
            a.name = loc_field(f, "text", true, path);
            a.time = time_field(false, 3.0f);
            break;
        case ActionKind::Burst:
            a.target = ref_field(f, "emitter", true, path, bit(EntityKind::Emitter), "a particle emitter");
            a.f0 = static_cast<float>(integer(f, "count", 10, 0, 10000, path));
            break;
        case ActionKind::Checkpoint: a.name = str_field(f, "id", true, path); break;
        case ActionKind::Hint: {
            const Value* t = f.req("target");
            if (t != nullptr) {
                a.target = find_entity(t->is_string() ? t->as_string() : std::string_view());
                if (is_none(a.target)) err(*t, pk(path, "target"), "expected an id the hint can point at");
            }
            break;
        }
        case ActionKind::Lens: {
            const std::string lens = idstr(f, "lens", true, path);
            if (!lens.empty() && cat_.lens(lens) == nullptr) err(*f.opt("lens"), pk(path, "lens"), cat({"unknown lens \"", lens, "\" (game.json lenses)"}));
            if (!lens.empty()) a.name = intern(lens);
            break;
        }
        case ActionKind::Journal: {
            const int n = (f.has("sketch") ? 1 : 0) + (f.has("postcard") ? 1 : 0) + (f.has("open") ? 1 : 0);
            if (n != 1) err(v, path, "give exactly one of \"sketch\": id, \"postcard\": true or \"open\": page");
            if (f.has("sketch")) {
                a.mode = 0;
                a.name = str_field(f, "sketch", true, path);
            } else if (f.has("postcard")) {
                a.mode = 1;
                if (!flag(f, "postcard", true, path)) err(*f.opt("postcard"), pk(path, "postcard"), "expected true");
            } else if (f.has("open")) {
                a.mode = 2;
                const std::int32_t page = choice(f, "open", {"map", "sketches", "postcards", "lenses"}, 0, path);
                constexpr std::string_view pages[] = {"map", "sketches", "postcards", "lenses"};
                a.name = intern(pages[page]);
            }
            break;
        }
        case ActionKind::HourTo:
            if (!f.has("to")) f.req("to");
            a.f0 = num(f, "to", 0.0f, -48.0f, 72.0f, path);
            a.time = time_field(false, 1.0f);
            a.ease = ease_field(Ease::InOutSine);
            break;
        case ActionKind::Kindle: {
            a.target = flame_target("target");
            const Value* from = f.req("from");
            if (from != nullptr) {
                FlameInit fi;
                if (flame_init(*from, pk(path, "from"), fi, true)) {
                    if (fi.from == KindleFrom::Out) err(*from, pk(path, "from"), "kindle needs a light: \"sky\", {\"lens\": id}, a flame id or {\"hour\": h}");
                    a.mode = static_cast<std::uint8_t>(fi.from);
                    a.name = fi.lens;
                    a.target2 = fi.flame;
                    a.f0 = fi.hour;
                    if (fi.from == KindleFrom::Flame && fi.flame == a.target) err(*from, pk(path, "from"), "a flame cannot kindle itself");
                }
            }
            break;
        }
        case ActionKind::Snuff: a.target = flame_target("target"); break;
        case ActionKind::FlameReach:
            a.target = flame_target("target");
            if (!f.has("to")) f.req("to");
            a.f0 = num(f, "to", 0.0f, 0.0f, 50.0f, path);
            a.time = time_field(false, 0.0f);
            a.ease = ease_field(Ease::InOutSine);
            break;
        case ActionKind::TimeUnlock: {
            const Value* m = f.req("mode");
            const std::int32_t mode = choice(f, "mode", {"arc", "loop"}, 1, path);
            a.mode = static_cast<std::uint8_t>(mode == 0 ? TimeMode::Arc : TimeMode::Loop);
            if (mode == 0) {
                const Value* arc = f.req("arc");
                float lohi[2] = {0.0f, 24.0f};
                if (arc != nullptr && vec(*arc, pk(path, "arc"), lohi, 2)) {
                    if (!(lohi[0] < lohi[1] && lohi[1] - lohi[0] <= 24.0f)) err(*arc, pk(path, "arc"), "expected [lo, hi] with lo < hi <= lo + 24");
                }
                a.f0 = lohi[0];
                a.f1 = lohi[1];
            } else if (f.has("arc")) {
                err(*f.opt("arc"), pk(path, "arc"), "only \"mode\": \"arc\" takes an arc");
            }
            (void)m;
            break;
        }
        case ActionKind::Notebook: a.target = ref_field(f, "page", true, path, bit(EntityKind::Page), "a notebook page"); break;
        case ActionKind::Count: break;
    }
    f.finish();
    return true;
}

// ====================================================================== sections

void Loader::parse_meta(const Value& v) {
    json::Fields f(v, diag_, "meta");
    if (!f.valid()) return;
    ChapterMeta& m = c_.meta;
    m.title = loc_field(f, "title", false, "meta");
    m.place = loc_field(f, "place", false, "meta");
    m.numeral = text(f, "numeral", "meta");
    m.hour_label = text(f, "hour_label", "meta");
    const std::string lens = text(f, "lens", "meta");
    if (!lens.empty()) {
        if (cat_.lens(lens) == nullptr) err(*f.opt("lens"), "meta.lens", cat({"unknown lens \"", lens, "\" (game.json lenses)"}));
        m.lens = intern(lens);
    }
    m.next = text(f, "next", "meta");
    m.outfit = outfit(f, "outfit", "meta");
    f.finish();
}

void Loader::parse_time(const Value& v) {
    json::Fields f(v, diag_, "time");
    if (!f.valid()) return;
    TimeSpec& t = c_.time;
    t.mode = static_cast<TimeMode>(choice(f, "mode", {"fixed", "arc", "loop"}, 1, "time"));
    if (!f.has("mode")) f.req("mode");
    if (!f.has("start")) f.req("start");
    t.start = num(f, "start", 12.0f, -48.0f, 72.0f, "time");
    t.goal = num(f, "goal", t.start, -48.0f, 72.0f, "time");
    t.turn_rate = num(f, "turn_rate", 0.6f, 0.0f, 48.0f, "time");
    t.inertia = num(f, "inertia", 0.35f, 0.0f, 10.0f, "time");
    t.astrolabe = flag(f, "astrolabe", true, "time");
    const Value* arc = f.opt("arc");
    float lohi[2] = {t.start, t.start};
    if (t.mode == TimeMode::Loop) {
        lohi[0] = 0.0f;
        lohi[1] = 24.0f;
    }
    if (arc != nullptr) vec(*arc, "time.arc", lohi, 2);
    t.arc_lo = lohi[0];
    t.arc_hi = lohi[1];
    const Value& at = arc != nullptr ? *arc : v;
    if (t.mode == TimeMode::Arc && arc == nullptr) err(v, "time", "\"mode\": \"arc\" needs \"arc\": [lo, hi]");
    if (!(t.arc_lo <= t.arc_hi) || t.arc_hi - t.arc_lo > 24.0f) err(at, "time.arc", "expected [lo, hi] with lo <= hi <= lo + 24");
    if (t.mode == TimeMode::Loop && t.arc_hi - t.arc_lo < 24.0f - 1e-3f) warn(at, "time.arc", "a loop turns through all 24 h; the arc is ignored");
    if (t.mode != TimeMode::Loop) {
        if (t.start < t.arc_lo - 1e-4f || t.start > t.arc_hi + 1e-4f) err(v, "time.start", "the start time must lie inside the arc");
        if (t.goal < t.arc_lo - 1e-4f || t.goal > t.arc_hi + 1e-4f) err(v, "time.goal", "the goal must lie inside the arc");
    }
    f.finish();
}

void Loader::parse_sky(const Value& v) {
    json::Fields f(v, diag_, "sky");
    if (!f.valid()) return;
    SkySpec& s = c_.sky;
    auto body = [&](std::string_view key, BodyPath& out) {
        const Value* b = f.opt(key);
        if (b == nullptr) return;
        const std::string w = pk("sky", key);
        json::Fields bf(*b, diag_, w);
        if (!bf.valid()) return;
        out.rise = hour_value(bf, "rise", out.rise, w);
        out.set = hour_value(bf, "set", out.set, w);
        out.peak_elev = num(bf, "peak_elev", out.peak_elev, 0.0f, 90.0f, w);
        out.az_rise = num(bf, "az_rise", out.az_rise, -180.0f, 180.0f, w);
        out.az_set = num(bf, "az_set", out.az_set, -180.0f, 180.0f, w);
        out.night_depth = num(bf, "night_depth", out.night_depth, 0.0f, 90.0f, w);
        bf.finish();
    };
    body("sun", s.sun);
    // A chapter without a moon gets a night path (M2's SkyModel default), not a copy of the sun.
    s.moon = BodyPath{};
    s.moon.rise = 18.0f;
    s.moon.set = 6.0f;
    s.moon.peak_elev = 45.0f;
    s.moon.az_rise = 60.0f;
    s.moon.az_set = -60.0f;
    s.moon.night_depth = 20.0f;
    body("moon", s.moon);
    s.moon_phase = num(f, "moon_phase", 0.5f, 0.0f, 1.0f, "sky");
    s.gust_rate = num(f, "gust_rate", 0.25f, 0.0f, 20.0f, "sky");
    if (const Value* keys = f.opt("keys")) {
        if (!keys->is_array()) {
            err(*keys, "sky.keys", "expected an array of mood keys");
        } else {
            float prev = -1.0f;
            for (std::size_t i = 0; i < keys->size(); ++i) {
                const std::string w = pi("sky.keys", i);
                json::Fields kf(keys->at(i), diag_, w);
                if (!kf.valid()) continue;
                MoodKey k;
                if (!kf.has("hour")) kf.req("hour");
                k.hour = num(kf, "hour", 0.0f, 0.0f, 24.0f, w);
                if (k.hour <= prev) err(keys->at(i), w, "key hours must increase strictly (cyclic over 24 h: write them within one day)");
                prev = k.hour;
                const std::string preset = idstr(kf, "preset", false, w);
                if (!preset.empty()) {
                    Mood m;
                    if (!resolve_mood_preset(&cat_, preset, m)) {
                        err(*kf.opt("preset"), pk(w, "preset"), cat({"unknown sky preset \"", preset, "\" (sky_presets.json or the built-ins)"}));
                    }
                    k.preset = intern(preset);
                }
                if (const Value* set = kf.opt("set")) parse_mood_fields(*set, diag_, pk(w, "set"), k.overrides);
                if (preset.empty() && !kf.has("set")) warn(keys->at(i), w, "a key without preset or set takes the default mood");
                kf.finish();
                s.keys.push_back(std::move(k));
            }
        }
    }
    if (const Value* b = f.opt("binds")) binds(*b, "sky.binds", BindOwner::Sky, false, s.binds);
    f.finish();
}

void Loader::parse_rail(const Value& v) {
    json::Fields f(v, diag_, "rail");
    if (!f.valid()) return;
    const Value* nodes = f.req("nodes");
    const Value* segs = f.req("segments");
    f.finish();
    if (nodes != nullptr && nodes->is_array()) {
        for (std::size_t i = 0; i < nodes->size(); ++i) {
            const std::string w = pi("rail.nodes", i);
            RailNode n;
            json::Fields nf(nodes->at(i), diag_, w);
            if (nf.valid()) {
                n.id = idstr(nf, "id", true, w);
                if (!nf.has("pos")) nf.req("pos");
                vec3(nf, "pos", w, n.pos);
                nf.finish();
            }
            c_.nodes.push_back(std::move(n));
        }
    } else if (nodes != nullptr) {
        err(*nodes, "rail.nodes", "expected an array");
    }
    if (segs != nullptr && segs->is_array()) {
        for (std::size_t i = 0; i < segs->size(); ++i) {
            const std::string w = pi("rail.segments", i);
            RailSegment s;
            json::Fields sf(segs->at(i), diag_, w);
            if (sf.valid()) {
                s.id = idstr(sf, "id", true, w);
                s.a = index_field(sf, "a", true, w, EntityKind::Node, "a rail node");
                s.b = index_field(sf, "b", true, w, EntityKind::Node, "a rail node");
                std::vector<Vec3> pts;
                if (s.a >= 0) pts.push_back(c_.nodes[static_cast<std::size_t>(s.a)].pos);
                if (const Value* via = sf.opt("via")) {
                    if (!via->is_array()) {
                        err(*via, pk(w, "via"), "expected an array of [x, y, z] points");
                    } else {
                        for (std::size_t k = 0; k < via->size(); ++k) {
                            float p[3] = {0.0f, 0.0f, 0.0f};
                            if (vec(via->at(k), pi(pk(w, "via"), k), p, 3)) pts.push_back(Vec3{p[0], p[1], p[2]});
                        }
                    }
                }
                if (s.b >= 0) pts.push_back(c_.nodes[static_cast<std::size_t>(s.b)].pos);
                if (s.a >= 0 && s.b >= 0) {
                    if (s.a == s.b) err(segs->at(i), w, "a segment must join two different nodes");
                    s.path.set(pts);
                    if (s.path.count() < 2 || s.path.length() < 1e-3f) err(segs->at(i), w, "a segment must have a length > 0");
                }
                const std::int32_t who = choice(sf, "who", {"both", "player", "companion"}, 0, w);
                s.who = who == 0 ? Who::Both : (who == 1 ? Who::Player : Who::Companion);
                s.kind = static_cast<SegKind>(choice(sf, "kind", {"walk", "stairs", "ladder", "ride", "hidden"}, 0, w));
                s.open_if = expr_field(sf, "open_if", false, w, ExprCtx::Plain);
                s.speed = num(sf, "speed", 1.0f, 0.05f, 10.0f, w);
                s.priority = integer(sf, "priority", 0, -1000, 1000, w);
                s.drop = flag(sf, "drop", true, w);
                s.surface = surface_field(sf, w);
                s.follow = flag(sf, "follow", true, w);
                sf.finish();
            }
            const Index si = static_cast<Index>(c_.segments.size());
            if (s.a >= 0) c_.nodes[static_cast<std::size_t>(s.a)].segments.push_back(si);
            if (s.b >= 0 && s.b != s.a) c_.nodes[static_cast<std::size_t>(s.b)].segments.push_back(si);
            c_.segments.push_back(std::move(s));
        }
    } else if (segs != nullptr) {
        err(*segs, "rail.segments", "expected an array");
    }
    for (std::size_t i = 0; i < c_.nodes.size(); ++i) {
        if (c_.nodes[i].segments.empty() && nodes != nullptr && i < nodes->size()) {
            err(nodes->at(i), pi("rail.nodes", i), cat({"node \"", c_.nodes[i].id, "\" is not on any segment"}));
        }
    }
}

void Loader::parse_zones(const Value& v) {
    if (!v.is_array()) {
        err(v, "zones", "expected an array");
        return;
    }
    for (std::size_t i = 0; i < v.size(); ++i) {
        const std::string w = pi("zones", i);
        ZoneSpec z;
        json::Fields f(v.at(i), diag_, w);
        if (f.valid()) {
            z.id = idstr(f, "id", true, w);
            const Value* box = f.req("box");
            float a[3] = {0.0f, 0.0f, 0.0f};
            float b[3] = {0.0f, 0.0f, 0.0f};
            if (box != nullptr) {
                if (box->is_array() && box->size() == 2 && vec(box->at(0), pk(w, "box"), a, 3) && vec(box->at(1), pk(w, "box"), b, 3)) {
                    z.lo = Vec3{min_of(a[0], b[0]), min_of(a[1], b[1]), min_of(a[2], b[2])};
                    z.hi = Vec3{max_of(a[0], b[0]), max_of(a[1], b[1]), max_of(a[2], b[2])};
                    if (a[0] > b[0] || a[1] > b[1] || a[2] > b[2]) warn(*box, pk(w, "box"), "corners were swapped (expected [lo, hi])");
                } else if (!(box->is_array() && box->size() == 2)) {
                    err(*box, pk(w, "box"), "expected [[x0, y0, z0], [x1, y1, z1]]");
                }
            }
            z.room = flag(f, "room", false, w);
            f.finish();
        }
        if (z.room) c_.rooms.push_back(static_cast<Index>(c_.zones.size()));
        c_.zones.push_back(std::move(z));
    }
}

void Loader::parse_portals(const Value& v) {
    if (!v.is_array()) {
        err(v, "portals", "expected an array");
        return;
    }
    std::vector<const Value*> where;
    for (std::size_t i = 0; i < v.size(); ++i) {
        const std::string w = pi("portals", i);
        Portal p;
        json::Fields f(v.at(i), diag_, w);
        if (f.valid()) {
            p.id = idstr(f, "id", true, w);
            p.node = index_field(f, "at", true, w, EntityKind::Node, "a rail node (portals stand on nodes)");
            p.to = index_field(f, "to", true, w, EntityKind::Portal, "the paired portal");
            p.open_if = expr_field(f, "open_if", false, w, ExprCtx::Plain);
            p.fade = num(f, "fade", 0.4f, 0.0f, 10.0f, w);
            p.key = static_cast<PromptKey>(choice(f, "key", {"interact", "up", "down", "companion"}, 1, w));
            p.icon = str_field(f, "icon", false, w);
            p.on_enter = list_field(f, "do", w);
            f.finish();
        }
        where.push_back(&v.at(i));
        c_.portals.push_back(std::move(p));
    }
    for (std::size_t i = 0; i < c_.portals.size(); ++i) {
        const Portal& p = c_.portals[i];
        if (p.to < 0) continue;
        if (static_cast<std::size_t>(p.to) == i) {
            err(*where[i], pi("portals", i), "a portal cannot lead to itself");
        } else if (c_.portals[static_cast<std::size_t>(p.to)].to != static_cast<Index>(i)) {
            err(*where[i], pi("portals", i), cat({"portals come in pairs: \"", c_.portals[static_cast<std::size_t>(p.to)].id,
                                                  "\" must lead back to \"", p.id, "\""}));
        }
    }
}

void Loader::parse_rides(const Value& v) {
    if (!v.is_array()) {
        err(v, "rides", "expected an array");
        return;
    }
    for (std::size_t i = 0; i < v.size(); ++i) {
        const std::string w = pi("rides", i);
        Ride r;
        json::Fields f(v.at(i), diag_, w);
        if (f.valid()) {
            r.id = idstr(f, "id", true, w);
            const Value* path = f.req("path");
            if (path != nullptr) {
                if (!path->is_array() || path->size() == 0) {
                    err(*path, pk(w, "path"), "expected an array of ride segment ids");
                } else {
                    for (std::size_t k = 0; k < path->size(); ++k) {
                        const EntityRef s = ref(path->at(k), pi(pk(w, "path"), k), bit(EntityKind::Segment), "a rail segment");
                        if (is_none(s)) continue;
                        const RailSegment& sg = c_.segments[static_cast<std::size_t>(s.index)];
                        if (sg.kind != SegKind::Ride) err(path->at(k), pi(pk(w, "path"), k), cat({"segment \"", sg.id, "\" is not \"kind\": \"ride\""}));
                        if (!r.path.empty()) {
                            const RailSegment& prev = c_.segments[static_cast<std::size_t>(r.path.back())];
                            if (prev.b != sg.a) err(path->at(k), pi(pk(w, "path"), k), "ride segments must be consecutive (each starts where the previous ends)");
                        }
                        r.path.push_back(s.index);
                    }
                }
            }
            const std::int32_t who = choice(f, "who", {"both", "player", "companion"}, 0, w);
            r.who = who == 0 ? Who::Both : (who == 1 ? Who::Player : Who::Companion);
            r.vehicle = index_field(f, "vehicle", false, w, EntityKind::Prop, "a prop");
            vec3(f, "seat", w, r.seat);
            vec3(f, "lokum_seat", w, r.lokum_seat);
            r.speed = num(f, "speed", 1.0f, 0.01f, 100.0f, w);
            if (const Value* e = f.opt("ease")) {
                if (!e->is_string() || !parse_ease(e->as_string(), r.ease)) err(*e, pk(w, "ease"), "unknown easing name");
            }
            r.lale_clip = str_field(f, "lale_clip", false, w);
            r.lokum_clip = str_field(f, "lokum_clip", false, w);
            r.shot = index_field(f, "shot", false, w, EntityKind::Shot, "a camera shot");
            r.on_end = list_field(f, "do_end", w);
            f.finish();
        }
        c_.rides.push_back(std::move(r));
    }
}

void Loader::parse_static(const Value& v) {
    if (!v.is_array()) {
        err(v, "static", "expected an array");
        return;
    }
    for (std::size_t i = 0; i < v.size(); ++i) {
        const std::string w = pi("static", i);
        json::Fields f(v.at(i), diag_, w);
        if (!f.valid()) continue;
        StaticItem base;
        if (const Value* a = f.req("asset")) base.asset = asset_ref(*a, pk(w, "asset"));
        base.xform = placement(f, w);
        const std::int32_t l = choice(f, "layer", {"fore", "play", "close", "mid", "distant"}, -1, w);
        base.cast_shadows = flag(f, "shadows", true, w);
        const bool has_at = f.has("at");
        const bool has_scatter = f.has("scatter");
        if (has_at == has_scatter) err(v.at(i), w, "give exactly one of \"at\" or \"scatter\"");
        auto layer_of = [&](Vec3 p) -> std::uint8_t {
            if (l >= 0) return static_cast<std::uint8_t>(l);
            if (p.z < -1.5f) return 0;
            if (p.z <= 1.5f) return 1;
            if (p.z <= 8.0f) return 2;
            if (p.z <= 60.0f) return 3;
            return 4;
        };
        if (has_at) {
            Anchor a;
            if (anchor_field(f, "at", true, w, a, false)) {
                StaticItem s = base;
                s.xform.pos = world_position(a);
                s.layer = layer_of(s.xform.pos);
                c_.statics.push_back(s);
            }
        }
        if (const Value* sc = f.opt("scatter")) {
            if (!sc->is_array()) {
                err(*sc, pk(w, "scatter"), "expected [[x, y, z, yaw, scale], ...]");
            } else {
                for (std::size_t k = 0; k < sc->size(); ++k) {
                    float e[5] = {0.0f, 0.0f, 0.0f, 0.0f, 1.0f};
                    if (!vec(sc->at(k), pi(pk(w, "scatter"), k), e, 5)) continue;
                    if (!finite_in(e[4], 1e-4f, 1e4f)) {
                        err(sc->at(k), pi(pk(w, "scatter"), k), "the scale (5th number) must be in [0.0001, 10000]");
                        continue;
                    }
                    StaticItem s = base;
                    s.xform.pos = Vec3{e[0], e[1], e[2]};
                    s.xform.rot = quat_from_yaw_deg(e[3]);
                    s.xform.scale = mul(base.xform.scale, Vec3{e[4], e[4], e[4]});
                    s.layer = layer_of(s.xform.pos);
                    c_.statics.push_back(s);
                }
            }
        }
        f.finish();
    }
}

void Loader::parse_props(const Value& v) {
    if (!v.is_array()) {
        err(v, "props", "expected an array");
        return;
    }
    // Two steps: base placements first (entity anchors and flame points read other props).
    std::vector<const Value*> poses_v(v.size(), nullptr);
    c_.props.resize(v.size());
    for (std::size_t i = 0; i < v.size(); ++i) {
        const std::string w = pi("props", i);
        Prop& p = c_.props[i];
        json::Fields f(v.at(i), diag_, w);
        if (!f.valid()) continue;
        p.id = idstr(f, "id", true, w);
        if (const Value* a = f.opt("asset")) p.asset = asset_ref(*a, pk(w, "asset"));
        anchor_field(f, "at", true, w, p.at, true);
        if (p.at.kind == AnchorKind::Entity && p.at.entity.kind == EntityKind::Prop && p.at.entity.index == static_cast<Index>(i)) {
            err(v.at(i), pk(w, "at"), "a prop cannot be attached to itself");
            p.at = Anchor{};
        }
        PropPose base;
        base.name = intern("base");
        base.xform = placement(f, w);
        base.xform.pos = p.at.kind == AnchorKind::World ? p.at.pos : Vec3{};
        base.emissive = num(f, "emissive", 1.0f, 0.0f, 1.0e4f, w);
        base.visible = flag(f, "visible", true, w);
        base.opacity = num(f, "opacity", 1.0f, 0.0f, 1.0f, w);
        p.cast_shadows = flag(f, "shadows", true, w);
        p.poses.push_back(base);
        place_keys(f, w, p.place, false);
        // The rest is read in the second step; mark the keys as used now.
        poses_v[i] = f.opt("poses");
        f.opt("pose");
        f.opt("binds");
        f.opt("flame");
        f.finish();
    }
    // Attachment cycles (a on b on a).
    for (std::size_t i = 0; i < c_.props.size(); ++i) {
        std::size_t cur = i;
        for (std::int32_t depth = 0; depth < 64; ++depth) {
            const Anchor& a = c_.props[cur].at;
            if (a.kind != AnchorKind::Entity || a.entity.kind != EntityKind::Prop || a.entity.index < 0) break;
            cur = static_cast<std::size_t>(a.entity.index);
            if (cur == i) {
                err(v.at(i), pk(pi("props", i), "at"), "props are attached in a cycle");
                c_.props[i].at = Anchor{};
                break;
            }
        }
    }
    for (std::size_t i = 0; i < v.size(); ++i) {
        const std::string w = pi("props", i);
        Prop& p = c_.props[i];
        if (!v.at(i).is_object()) continue;
        const Value& o = v.at(i);
        if (const Value* ps = poses_v[i]) {
            if (!ps->is_object()) {
                err(*ps, pk(w, "poses"), "expected {name: {pos, yaw, ...}}");
            } else {
                for (std::size_t k = 0; k < ps->size(); ++k) {
                    const json::Member& m = ps->member(k);
                    const std::string pw = cat({w, ".poses.", m.key});
                    if (!is_valid_id(m.key) || m.key == "base") {
                        err(m.value, pw, "pose names are ids and \"base\" is reserved (the authored placement)");
                        continue;
                    }
                    json::Fields pf(m.value, diag_, pw);
                    if (!pf.valid()) continue;
                    PropPose pose = p.poses[0];
                    pose.name = intern(m.key);
                    vec3(pf, "pos", pw, pose.xform.pos);
                    if (pf.has("rot") || pf.has("yaw") || pf.has("pitch") || pf.has("roll")) {
                        const Vec3 keep_scale = pose.xform.scale;
                        const Xform x = placement(pf, pw);
                        pose.xform.rot = x.rot;
                        pose.xform.scale = pf.has("scale") ? x.scale : keep_scale;
                    } else if (pf.has("scale")) {
                        pose.xform.scale = scale_value(*pf.opt("scale"), pk(pw, "scale"));
                    }
                    pose.emissive = num(pf, "emissive", pose.emissive, 0.0f, 1.0e4f, pw);
                    pose.visible = flag(pf, "visible", pose.visible, pw);
                    pose.opacity = num(pf, "opacity", pose.opacity, 0.0f, 1.0f, pw);
                    pf.finish();
                    p.poses.push_back(pose);
                }
            }
        }
        if (const Value* pv = o.find("pose")) {
            const std::string name = pv->is_string() ? std::string(pv->as_string()) : std::string();
            p.initial_pose = 0;
            bool found = false;
            for (std::size_t k = 0; k < p.poses.size(); ++k) {
                if (str_of(c_, p.poses[k].name) == name) {
                    p.initial_pose = static_cast<Index>(k);
                    found = true;
                }
            }
            if (!found) err(*pv, pk(w, "pose"), cat({"unknown pose \"", name, "\""}));
        }
        if (const Value* fl = o.find("flame")) flame(*fl, pk(w, "flame"), false, static_cast<Index>(i), p.flame);
        if (const Value* b = o.find("binds")) binds(*b, pk(w, "binds"), BindOwner::Prop, p.place.of_place, p.binds);
        // Flame point default: the asset's "flame" socket, else the top centre of its bounds.
        if (p.flame.present && !p.flame.has_point) {
            p.flame.has_point = true;
            p.flame.point = Vec3{0.0f, 1.0f, 0.0f};
            if (p.asset >= 0) {
                if (const AssetInfo* info = cat_.asset(c_.assets[static_cast<std::size_t>(p.asset)])) {
                    if (const AssetSocket* s = find_socket(*info, "flame")) {
                        p.flame.point = s->xform.pos;
                    } else {
                        p.flame.point = Vec3{0.5f * (info->bounds_lo.x + info->bounds_hi.x), info->bounds_hi.y,
                                             0.5f * (info->bounds_lo.z + info->bounds_hi.z)};
                    }
                } else {
                    warn(o, pk(w, "flame"), "no asset bounds to place the flame point: give \"point\" (using 1 m above the base)");
                }
            } else {
                warn(o, pk(w, "flame"), "a flame prop without an asset needs \"point\" (using 1 m above the base)");
            }
        }
    }
}

void Loader::parse_lights(const Value& v) {
    if (!v.is_array()) {
        err(v, "lights", "expected an array");
        return;
    }
    for (std::size_t i = 0; i < v.size(); ++i) {
        const std::string w = pi("lights", i);
        LightSpec l;
        json::Fields f(v.at(i), diag_, w);
        if (f.valid()) {
            l.id = idstr(f, "id", true, w);
            l.kind = static_cast<std::uint8_t>(choice(f, "kind", {"point", "spot"}, 0, w));
            anchor_field(f, "at", true, w, l.at, true);
            if (vec3(f, "dir", w, l.dir)) {
                if (length(l.dir) < 1e-5f) {
                    err(*f.opt("dir"), pk(w, "dir"), "the direction must not be zero");
                    l.dir = Vec3{0.0f, -1.0f, 0.0f};
                }
                l.dir = normalized(l.dir);
            }
            if (const Value* c = f.opt("color")) color(*c, pk(w, "color"), l.color);
            l.cd = num(f, "cd", 10.0f, 0.0f, 1.0e6f, w);
            l.radius = num(f, "radius", 8.0f, 0.0f, 1.0e4f, w);
            if (const Value* cone = f.opt("cone")) {
                float c2[2] = {20.0f, 35.0f};
                if (vec(*cone, pk(w, "cone"), c2, 2)) {
                    if (!(c2[0] >= 0.0f && c2[0] <= c2[1] && c2[1] <= 89.0f)) err(*cone, pk(w, "cone"), "expected [inner, outer] degrees with 0 <= inner <= outer <= 89");
                    l.cone_inner = c2[0];
                    l.cone_outer = c2[1];
                }
            }
            l.source_radius = num(f, "source_radius", 0.05f, 0.0f, 10.0f, w);
            l.shadows = flag(f, "shadows", false, w);
            l.flicker = num(f, "flicker", 0.0f, 0.0f, 1.0f, w);
            place_keys(f, w, l.place, false);
            if (const Value* b = f.opt("binds")) binds(*b, pk(w, "binds"), BindOwner::Light, l.place.of_place, l.binds);
            f.finish();
        }
        c_.lights.push_back(std::move(l));
    }
}

void Loader::parse_actors(const Value& v) {
    if (!v.is_array()) {
        err(v, "actors", "expected an array");
        return;
    }
    for (std::size_t i = 0; i < v.size(); ++i) {
        const std::string w = pi("actors", i);
        ActorSpec a;
        json::Fields f(v.at(i), diag_, w);
        if (f.valid()) {
            a.id = idstr(f, "id", true, w);
            a.rig = str_field(f, "rig", true, w);
            anchor_field(f, "at", true, w, a.at, false);
            a.yaw = num(f, "yaw", 0.0f, -100000.0f, 100000.0f, w);
            a.speed = num(f, "speed", 1.0f, 0.01f, 50.0f, w);
            a.outfit = outfit(f, "outfit", w);
            a.idle = clip_list(f, "idle", w);
            vec3(f, "bubble_offset", w, a.bubble_offset);
            a.weight = num(f, "weight", 0.0f, 0.0f, 1000.0f, w);
            a.visible = flag(f, "visible", true, w);
            place_keys(f, w, a.place, true);
            a.clock = static_cast<ScheduleClock>(choice(f, "clock", {"sky", "here"}, 0, w));
            if (a.clock == ScheduleClock::Here && !a.place.of_place) {
                err(*f.opt("clock"), pk(w, "clock"), "\"clock\": \"here\" needs \"of_place\": true (and an \"anchor\": the actor's home spot)");
            }
            if (const Value* sch = f.opt("schedule")) {
                if (!sch->is_array()) {
                    err(*sch, pk(w, "schedule"), "expected an array of schedule entries");
                } else {
                    for (std::size_t k = 0; k < sch->size(); ++k) {
                        const std::string sw = pi(pk(w, "schedule"), k);
                        json::Fields sf(sch->at(k), diag_, sw);
                        if (!sf.valid()) continue;
                        ScheduleEntry e;
                        e.from = hour_value(sf, "from", 0.0f, sw);
                        e.to = hour_value(sf, "to", 24.0f, sw);
                        e.when = expr_field(sf, "if", false, sw, a.place.of_place ? ExprCtx::Here : ExprCtx::Plain);
                        if (!anchor_field(sf, "at", false, sw, e.at, false)) e.at = a.at;
                        e.yaw = num(sf, "yaw", a.yaw, -100000.0f, 100000.0f, sw);
                        if (const Value* clip = sf.opt("clip")) {
                            if (!clip->is_string()) {
                                err(*clip, pk(sw, "clip"), "expected a clip name");
                            } else if (!clip->as_string().empty()) {
                                if (!is_valid_id(clip->as_string())) err(*clip, pk(sw, "clip"), "expected a clip name");
                                e.clip = intern(clip->as_string());
                            }
                        }
                        e.idle = clip_list(sf, "idle", sw);
                        e.transition = static_cast<Transition>(choice(sf, "transition", {"walk", "fade", "snap"}, 0, sw));
                        e.state = str_field(sf, "state", false, sw);
                        sf.finish();
                        a.schedule.push_back(std::move(e));
                    }
                }
            }
            if (const Value* re = f.opt("reactions")) {
                if (!re->is_array()) {
                    err(*re, pk(w, "reactions"), "expected an array");
                } else {
                    for (std::size_t k = 0; k < re->size(); ++k) {
                        const std::string rw = pi(pk(w, "reactions"), k);
                        json::Fields rf(re->at(k), diag_, rw);
                        if (!rf.valid()) continue;
                        Reaction r;
                        if (!rf.has("kind")) rf.req("kind");
                        r.kind = static_cast<ReactionKind>(choice(rf, "kind", {"look_at", "scatter", "hide"}, 0, rw));
                        r.radius = num(rf, "radius", 3.0f, 0.0f, 100.0f, rw);
                        vec3(rf, "offset", rw, r.offset);
                        r.time = num(rf, "time", 1.0f, 0.0f, 60.0f, rw);
                        r.return_after = num(rf, "return_after", 5.0f, 0.0f, 3600.0f, rw);
                        r.clip = str_field(rf, "clip", false, rw);
                        r.sound = sound_field(rf, "sound", false, rw);
                        rf.finish();
                        a.reactions.push_back(r);
                    }
                }
            }
            if (const Value* b = f.opt("binds")) binds(*b, pk(w, "binds"), BindOwner::Actor, a.place.of_place, a.binds);
            f.finish();
        }
        c_.actors.push_back(std::move(a));
    }
}

void Loader::parse_items(const Value& v) {
    if (!v.is_array()) {
        err(v, "items", "expected an array");
        return;
    }
    item_slot_from_item_.assign(v.size(), no_index);
    for (std::size_t i = 0; i < v.size(); ++i) {
        const std::string w = pi("items", i);
        ItemSpec it;
        json::Fields f(v.at(i), diag_, w);
        if (f.valid()) {
            it.id = idstr(f, "id", true, w);
            if (const Value* a = f.req("asset")) it.asset = asset_ref(*a, pk(w, "asset"));
            it.icon = str_field(f, "icon", false, w);
            const Value* at = f.req("at");
            if (at != nullptr) {
                if (at->is_string() && at->as_string() == "hidden") {
                    it.starts_hidden = true;
                } else if (at->is_object() && at->find("slot") != nullptr) {
                    json::Fields sf(*at, diag_, pk(w, "at"));
                    it.home_slot = index_field(sf, "slot", true, pk(w, "at"), EntityKind::Slot, "a slot");
                    sf.finish();
                    item_slot_from_item_[i] = it.home_slot;
                } else {
                    anchor(*at, pk(w, "at"), it.home, true);
                }
            }
            it.weight = num(f, "weight", 0.0f, 0.0f, 1000.0f, w);
            it.carry = static_cast<ItemCarry>(choice(f, "carry", {"hand", "both", "back"}, 0, w));
            const bool flammable = flag(f, "flammable", false, w);
            if (const Value* fl = f.opt("flame")) {
                if (flammable) err(*fl, pk(w, "flame"), "give either \"flame\" or the old \"flammable\": true, not both");
                flame(*fl, pk(w, "flame"), true, static_cast<Index>(i), it.flame);
            } else if (flammable) {
                Value empty = Value::object();
                empty.line = v.at(i).line;
                empty.col = v.at(i).col;
                flame(empty, pk(w, "flammable"), true, static_cast<Index>(i), it.flame);
            }
            it.consume = static_cast<ItemConsume>(choice(f, "consume", {"gone", "return_home"}, 0, w));
            it.home_on_swap = flag(f, "home_on_swap", false, w);
            f.finish();
        }
        c_.items.push_back(std::move(it));
    }
}

void Loader::parse_slots(const Value& v) {
    if (!v.is_array()) {
        err(v, "slots", "expected an array");
        return;
    }
    for (std::size_t i = 0; i < v.size(); ++i) {
        const std::string w = pi("slots", i);
        SlotSpec s;
        json::Fields f(v.at(i), diag_, w);
        if (f.valid()) {
            s.id = idstr(f, "id", true, w);
            anchor_field(f, "at", true, w, s.at, true);
            s.yaw = num(f, "yaw", 0.0f, -100000.0f, 100000.0f, w);
            if (const Value* acc = f.opt("accepts")) {
                if (!acc->is_array()) {
                    err(*acc, pk(w, "accepts"), "expected an array of item ids");
                } else {
                    for (std::size_t k = 0; k < acc->size(); ++k) {
                        const EntityRef r = ref(acc->at(k), pi(pk(w, "accepts"), k), bit(EntityKind::Item), "an item");
                        if (!is_none(r)) s.accepts.push_back(r.index);
                    }
                }
            }
            if (const Value* item = f.opt("item")) {
                if (!item->is_null()) {
                    const EntityRef r = ref(*item, pk(w, "item"), bit(EntityKind::Item), "an item or null");
                    if (!is_none(r)) {
                        const Index named = r.index < static_cast<Index>(item_slot_from_item_.size())
                                                ? item_slot_from_item_[static_cast<std::size_t>(r.index)]
                                                : no_index;
                        if (named != static_cast<Index>(i)) {
                            err(*item, pk(w, "item"), cat({"item \"", item->as_string(),
                                                           "\" is placed by its own \"at\"; an item starts in one place (write \"at\": {\"slot\": \"",
                                                           s.id, "\"} on the item)"}));
                        }
                    }
                }
            }
            s.radius = num(f, "radius", 0.8f, 0.0f, 20.0f, w);
            s.icon = str_field(f, "icon", false, w);
            s.avail_if = expr_field(f, "if", false, w, ExprCtx::Plain);
            s.lock_if = expr_field(f, "lock_if", false, w, ExprCtx::Plain);
            s.on_put = list_field(f, "do_put", w);
            s.on_take = list_field(f, "do_take", w);
            f.finish();
        }
        c_.slots.push_back(std::move(s));
    }
    // Items that start in a slot.
    for (std::size_t i = 0; i < item_slot_from_item_.size() && i < c_.items.size(); ++i) {
        const Index sl = item_slot_from_item_[i];
        if (sl < 0 || static_cast<std::size_t>(sl) >= c_.slots.size()) continue;
        SlotSpec& s = c_.slots[static_cast<std::size_t>(sl)];
        if (s.initial != no_index) {
            diag_.error_at(0, 0, cat({"items[", fmt_int(static_cast<std::int64_t>(i)), "].at: slot \"", s.id, "\" already holds \"",
                                      c_.items[static_cast<std::size_t>(s.initial)].id, "\""}));
            continue;
        }
        if (!s.accepts.empty() && std::find(s.accepts.begin(), s.accepts.end(), static_cast<Index>(i)) == s.accepts.end()) {
            diag_.error_at(0, 0, cat({"items[", fmt_int(static_cast<std::int64_t>(i)), "].at: slot \"", s.id, "\" does not accept \"",
                                      c_.items[i].id, "\""}));
        }
        s.initial = static_cast<Index>(i);
        c_.items[i].home = s.at;
    }
}

void Loader::parse_interactables(const Value& v) {
    if (!v.is_array()) {
        err(v, "interactables", "expected an array");
        return;
    }
    for (std::size_t i = 0; i < v.size(); ++i) {
        const std::string w = pi("interactables", i);
        InteractableSpec it;
        json::Fields f(v.at(i), diag_, w);
        if (f.valid()) {
            it.id = idstr(f, "id", true, w);
            anchor_field(f, "at", true, w, it.at, true);
            it.radius = num(f, "radius", 1.0f, 0.0f, 50.0f, w);
            it.icon = str_field(f, "icon", false, w);
            it.key = static_cast<PromptKey>(choice(f, "key", {"interact", "up", "down", "companion"}, 0, w));
            it.avail_if = expr_field(f, "if", false, w, ExprCtx::Plain);
            it.needs = index_field(f, "needs", false, w, EntityKind::Item, "an item");
            it.keep = flag(f, "keep", true, w);
            it.needs_if = expr_field(f, "needs_if", false, w, ExprCtx::Plain);
            if (it.needs_if != no_expr && it.needs == no_index) warn(*f.opt("needs_if"), pk(w, "needs_if"), "needs_if without needs has no effect");
            const std::int32_t who = choice(f, "who", {"player", "companion"}, 0, w);
            it.who = who == 0 ? Who::Player : Who::Companion;
            it.mode = static_cast<PressMode>(choice(f, "mode", {"press", "hold"}, 0, w));
            it.hold_time = num(f, "hold_time", 0.8f, 0.05f, 30.0f, w);
            it.on_use = list_field(f, "do", w);
            it.on_hold = list_field(f, "do_hold", w);
            it.on_missing = list_field(f, "do_missing", w);
            it.once = flag(f, "once", true, w);
            it.clip = str_field(f, "clip", false, w);
            if (it.clip == no_str) it.clip = intern("reach");
            if (it.needs != no_index && it.on_missing == no_list) warn(v.at(i), w, "\"needs\" without \"do_missing\": pressing with empty hands does nothing visible");
            if (it.who == Who::Companion && it.needs != no_index) err(v.at(i), w, "a companion interactable cannot need an item");
            f.finish();
        }
        c_.interactables.push_back(std::move(it));
    }
}

void Loader::parse_spots(const Value& v) {
    if (!v.is_array()) {
        err(v, "spots", "expected an array");
        return;
    }
    for (std::size_t i = 0; i < v.size(); ++i) {
        const std::string w = pi("spots", i);
        SpotSpec s;
        json::Fields f(v.at(i), diag_, w);
        if (f.valid()) {
            s.id = idstr(f, "id", true, w);
            if (!f.has("kind")) f.req("kind");
            s.kind = static_cast<SpotKind>(choice(f, "kind", {"send", "stay"}, 0, w));
            rail_anchor_field(f, "at", true, w, s.at);
            rail_anchor_field(f, "goal", true, w, s.goal);
            s.radius = num(f, "radius", 0.8f, 0.0f, 20.0f, w);
            s.avail_if = expr_field(f, "if", false, w, ExprCtx::Plain);
            s.icon = str_field(f, "icon", false, w);
            f.finish();
        }
        c_.spots.push_back(std::move(s));
    }
}

void Loader::parse_rules(const Value* computed, const Value* integrators) {
    if (computed != nullptr && computed->is_object()) {
        for (std::size_t i = 0; i < computed->size(); ++i) {
            const json::Member& m = computed->member(i);
            const std::string w = cat({"computed.", m.key});
            const VarId id = find_var(m.key);
            if (id == no_var || c_.vars[static_cast<std::size_t>(id)].kind != VarKind::Computed) continue;
            VarSpec& s = c_.vars[static_cast<std::size_t>(id)];
            if (m.value.is_object()) {
                json::Fields f(m.value, diag_, w);
                s.expr = expr_field(f, "expr", true, w, ExprCtx::Plain);
                const std::int32_t hold = choice(f, "hold", {"none", "max", "min"}, 0, w);
                s.hold = static_cast<std::int8_t>(hold == 1 ? 1 : (hold == 2 ? -1 : 0));
                f.finish();
            } else {
                s.expr = expr(m.value, w, ExprCtx::Plain);
            }
        }
    }
    if (integrators != nullptr && integrators->is_object()) {
        for (std::size_t i = 0; i < integrators->size(); ++i) {
            const json::Member& m = integrators->member(i);
            const std::string w = cat({"integrators.", m.key});
            const VarId id = find_var(m.key);
            if (id == no_var || c_.vars[static_cast<std::size_t>(id)].kind != VarKind::Integrator) continue;
            json::Fields f(m.value, diag_, w);
            if (!f.valid()) continue;
            VarSpec& s = c_.vars[static_cast<std::size_t>(id)];
            s.expr = expr_field(f, "rate", true, w, ExprCtx::Plain);
            s.lo = num(f, "min", -float_big, -float_big, float_big, w);
            s.hi = num(f, "max", float_big, -float_big, float_big, w);
            if (s.lo > s.hi) err(m.value, w, "min must not exceed max");
            s.initial = num(f, "initial", clamp_of(0.0f, s.lo, s.hi), -float_big, float_big, w);
            if (s.lo <= s.hi && (s.initial < s.lo || s.initial > s.hi)) err(m.value, w, "initial must lie within [min, max]");
            s.per = static_cast<IntegratorPer>(choice(f, "per", {"second", "sky_forward"}, 0, w));
            s.while_expr = expr_field(f, "while", false, w, ExprCtx::Plain);
            f.finish();
        }
    }
}

void Loader::parse_triggers(const Value& v) {
    if (!v.is_array()) {
        err(v, "triggers", "expected an array");
        return;
    }
    for (std::size_t i = 0; i < v.size(); ++i) {
        const std::string w = pi("triggers", i);
        TriggerSpec t;
        json::Fields f(v.at(i), diag_, w);
        if (f.valid()) {
            t.id = idstr(f, "id", true, w);
            t.when = expr_field(f, "when", true, w, ExprCtx::Plain);
            if (!f.has("do")) f.req("do");
            t.on_fire = list_field(f, "do", w);
            t.rearm = flag(f, "rearm", false, w);
            t.delay = num(f, "delay", 0.0f, 0.0f, 3600.0f, w);
            t.cosmetic = flag(f, "cosmetic", false, w);
            f.finish();
        }
        c_.triggers.push_back(std::move(t));
    }
}

void Loader::parse_scripts(const Value& v) {
    if (!v.is_object()) {
        err(v, "scripts", "expected an object {name: [actions]}");
        return;
    }
    c_.script_names.resize(v.size());
    c_.scripts.assign(v.size(), no_list);
    for (std::size_t i = 0; i < v.size(); ++i) {
        const json::Member& m = v.member(i);
        const std::string w = cat({"scripts.", m.key});
        if (!is_valid_id(m.key)) err(m.value, w, "script names are ids ([a-z0-9_]+)");
        c_.script_names[i] = m.key;
        c_.scripts[i] = action_list(m.value, w);
    }
}

void Loader::parse_hints(const Value& v) {
    if (!v.is_array()) {
        err(v, "hints", "expected an array");
        return;
    }
    for (std::size_t i = 0; i < v.size(); ++i) {
        const std::string w = pi("hints", i);
        HintSpec h;
        json::Fields f(v.at(i), diag_, w);
        if (f.valid()) {
            h.when = expr_field(f, "if", true, w, ExprCtx::Plain);
            const Value* t = f.req("target");
            if (t != nullptr) {
                h.target = find_entity(t->is_string() ? t->as_string() : std::string_view());
                if (is_none(h.target) || h.target.kind == EntityKind::Var || h.target.kind == EntityKind::Trigger ||
                    h.target.kind == EntityKind::Script || h.target.kind == EntityKind::Page) {
                    err(*t, pk(w, "target"), "expected the id of something Lokum can look at");
                    h.target = EntityRef{};
                }
            }
            h.spot = index_field(f, "spot", false, w, EntityKind::Spot, "a paw mark (spot)");
            if (f.has("hour") && f.has("lens")) err(v.at(i), w, "give either \"hour\" (a notch on the arc) or \"lens\" (a socket pulse), not both");
            h.hour = num(f, "hour", -1.0f, 0.0f, 24.0f, w);
            const std::string lens = idstr(f, "lens", false, w);
            if (!lens.empty()) {
                if (cat_.lens(lens) == nullptr) err(*f.opt("lens"), pk(w, "lens"), cat({"unknown lens \"", lens, "\""}));
                h.lens = intern(lens);
            }
            f.finish();
        }
        c_.hints.push_back(h);
    }
}

void Loader::parse_puzzles(const Value& v) {
    if (!v.is_array()) {
        err(v, "puzzles", "expected an array");
        return;
    }
    for (std::size_t i = 0; i < v.size(); ++i) {
        const std::string w = pi("puzzles", i);
        PuzzleSpec p;
        json::Fields f(v.at(i), diag_, w);
        if (f.valid()) {
            p.id = idstr(f, "id", true, w);
            if (!f.has("kind")) f.req("kind");
            p.kind = static_cast<PuzzleKind>(choice(f, "kind", {"shadow", "beam", "sequence", "gears"}, 0, w));
            switch (p.kind) {
                case PuzzleKind::Shadow: {
                    ShadowSpec& s = p.shadow;
                    anchor_field(f, "gnomon", true, w, s.gnomon, true);
                    if (const Value* pl = f.req("plane")) {
                        json::Fields pf(*pl, diag_, pk(w, "plane"));
                        if (!pf.has("point")) pf.req("point");
                        if (!pf.has("normal")) pf.req("normal");
                        vec3(pf, "point", pk(w, "plane"), s.plane_point);
                        if (vec3(pf, "normal", pk(w, "plane"), s.plane_normal)) {
                            if (length(s.plane_normal) < 1e-5f) {
                                err(*pl, pk(w, "plane.normal"), "the normal must not be zero");
                                s.plane_normal = Vec3{0.0f, 1.0f, 0.0f};
                            }
                            s.plane_normal = normalized(s.plane_normal);
                        }
                        pf.finish();
                    }
                    if (!f.has("target")) f.req("target");
                    vec3(f, "target", w, s.target);
                    s.tolerance = num(f, "tolerance", 0.25f, 0.0f, 100.0f, w);
                    if (const Value* l = f.opt("light")) {
                        if (l->is_string() && l->as_string() == "sun") {
                            s.light = EntityRef{};
                        } else if (l->is_string() && l->as_string() == "moon") {
                            s.use_moon = true;
                        } else {
                            s.light = ref(*l, pk(w, "light"), bit(EntityKind::Light), "\"sun\", \"moon\" or a light id");
                        }
                    }
                    break;
                }
                case PuzzleKind::Beam: {
                    BeamSpec& b = p.beam;
                    b.plane = static_cast<BeamPlane>(choice(f, "plane", {"xy", "xz"}, 0, w));
                    b.plane_z = num(f, "plane_z", 0.0f, -1.0e4f, 1.0e4f, w);
                    b.plane_y = num(f, "plane_y", 0.0f, -1.0e4f, 1.0e4f, w);
                    if (b.plane == BeamPlane::Ground && f.has("plane_z")) err(*f.opt("plane_z"), pk(w, "plane_z"), "an x/z beam takes plane_y");
                    if (b.plane == BeamPlane::Upright && f.has("plane_y")) err(*f.opt("plane_y"), pk(w, "plane_y"), "an x/y beam takes plane_z");
                    if (const Value* h = f.opt("hour")) {
                        const std::string hw = pk(w, "hour");
                        json::Fields hf(*h, diag_, hw);
                        b.hour.present = true;
                        const EntityRef src = ref_field(hf, "from", true, hw, bit(EntityKind::Prop), "a flame prop");
                        if (!is_none(src) && !is_flame(src)) err(*hf.opt("from"), pk(hw, "from"), "the prop has no flame block");
                        b.hour.from_prop = src.index;
                        b.hour.half_width = num(hf, "half_width", 0.5f, 0.0f, 100.0f, hw);
                        b.hour.spread = num(hf, "spread", 0.0f, 0.0f, 10.0f, hw);
                        hf.finish();
                        if (b.plane != BeamPlane::Ground) err(*h, hw, "an hour payload needs \"plane\": \"xz\" (the band is measured in the x/z plane, R9.1)");
                    }
                    if (const Value* src = f.req("source")) {
                        const std::string sw = pk(w, "source");
                        json::Fields sf(*src, diag_, sw);
                        BeamSource& s = b.source;
                        if (!sf.has("pos")) sf.req("pos");
                        vec2(sf, "pos", sw, s.pos);
                        const Value* dir = sf.req("dir");
                        if (dir != nullptr) {
                            if (dir->is_string() && dir->as_string() == "sun") {
                                s.from_sun = true;
                                if (b.plane == BeamPlane::Ground) err(*dir, pk(sw, "dir"), "sunlight beams live in the upright x/y plane");
                            } else if (dir->is_number() && is_finite(dir->as_float(0.0f))) {
                                s.dir_deg = dir->as_float(0.0f);
                            } else {
                                err(*dir, pk(sw, "dir"), "expected \"sun\" or an angle in degrees");
                            }
                        }
                        if (const Value* dv = sf.opt("dir_var")) s.dir_var = var_ref(*dv, pk(sw, "dir_var"));
                        s.step_deg = num(sf, "step", 0.0f, -360.0f, 360.0f, sw);
                        if (const Value* acc = sf.opt("accept")) {
                            float a2[2] = {-180.0f, 180.0f};
                            if (vec(*acc, pk(sw, "accept"), a2, 2)) {
                                if (!(a2[0] <= a2[1])) err(*acc, pk(sw, "accept"), "expected [lo, hi] degrees with lo <= hi");
                                s.accept_lo = a2[0];
                                s.accept_hi = a2[1];
                            }
                        }
                        s.when = expr_field(sf, "if", false, sw, ExprCtx::Plain);
                        sf.finish();
                    }
                    if (const Value* ms = f.opt("mirrors")) {
                        if (!ms->is_array()) {
                            err(*ms, pk(w, "mirrors"), "expected an array");
                        } else {
                            for (std::size_t k = 0; k < ms->size(); ++k) {
                                const std::string mw = pi(pk(w, "mirrors"), k);
                                json::Fields mf(ms->at(k), diag_, mw);
                                if (!mf.valid()) continue;
                                BeamMirror m;
                                m.id = idstr(mf, "id", true, mw);
                                if (!mf.has("pos")) mf.req("pos");
                                vec2(mf, "pos", mw, m.pos);
                                m.length = num(mf, "length", 0.8f, 0.01f, 100.0f, mw);
                                m.angle0 = num(mf, "angle0", 0.0f, -360.0f, 360.0f, mw);
                                m.step_deg = num(mf, "step", 22.5f, -360.0f, 360.0f, mw);
                                m.steps = integer(mf, "steps", 8, 1, 360, mw);
                                if (const Value* mv = mf.req("var")) m.var = var_ref(*mv, pk(mw, "var"));
                                m.two_sided = flag(mf, "two_sided", true, mw);
                                mf.finish();
                                b.mirrors.push_back(std::move(m));
                            }
                        }
                    }
                    if (const Value* bs = f.opt("blockers")) {
                        if (!bs->is_array()) {
                            err(*bs, pk(w, "blockers"), "expected an array");
                        } else {
                            for (std::size_t k = 0; k < bs->size(); ++k) {
                                const std::string bw = pi(pk(w, "blockers"), k);
                                json::Fields bf(bs->at(k), diag_, bw);
                                if (!bf.valid()) continue;
                                BeamBlocker bl;
                                if (!bf.has("a")) bf.req("a");
                                if (!bf.has("b")) bf.req("b");
                                vec2(bf, "a", bw, bl.a);
                                vec2(bf, "b", bw, bl.b);
                                bl.when = expr_field(bf, "if", false, bw, ExprCtx::Plain);
                                bf.finish();
                                b.blockers.push_back(bl);
                            }
                        }
                    }
                    if (const Value* ts = f.req("targets")) {
                        if (!ts->is_array() || ts->size() == 0) {
                            err(*ts, pk(w, "targets"), "expected an array with at least one target");
                        } else {
                            for (std::size_t k = 0; k < ts->size(); ++k) {
                                const std::string tw = pi(pk(w, "targets"), k);
                                json::Fields tf(ts->at(k), diag_, tw);
                                if (!tf.valid()) continue;
                                BeamTarget t;
                                t.id = idstr(tf, "id", true, tw);
                                if (!tf.has("pos")) tf.req("pos");
                                vec2(tf, "pos", tw, t.pos);
                                t.radius = num(tf, "radius", 0.25f, 0.001f, 1000.0f, tw);
                                tf.finish();
                                b.targets.push_back(std::move(t));
                            }
                        }
                    }
                    b.max_bounces = integer(f, "max_bounces", 8, 0, 8, w);
                    b.max_length = num(f, "max_length", 60.0f, 0.01f, 1.0e5f, w);
                    if (const Value* c = f.opt("color")) {
                        if (c->is_string() && c->as_string() == "band") {
                            b.color_band = true;
                            if (!b.hour.present) err(*c, pk(w, "color"), "\"band\" needs an \"hour\" payload");
                        } else {
                            color(*c, pk(w, "color"), b.color);
                        }
                    }
                    b.width = num(f, "width", 0.12f, 0.0f, 100.0f, w);
                    b.intensity = num(f, "intensity", 12.0f, 0.0f, 1.0e5f, w);
                    break;
                }
                case PuzzleKind::Sequence: {
                    const Value* tokens = f.req("tokens");
                    if (tokens != nullptr) {
                        if (!tokens->is_array() || tokens->size() == 0) {
                            err(*tokens, pk(w, "tokens"), "expected an array with at least one token id");
                        } else {
                            for (std::size_t k = 0; k < tokens->size(); ++k) {
                                if (!tokens->at(k).is_string() || !is_valid_id(tokens->at(k).as_string())) {
                                    err(tokens->at(k), pi(pk(w, "tokens"), k), "expected a token id");
                                    continue;
                                }
                                p.sequence.tokens.push_back(intern(tokens->at(k).as_string()));
                            }
                        }
                    }
                    p.sequence.reset_on_wrong = flag(f, "reset_on_wrong", true, w);
                    break;
                }
                case PuzzleKind::Gears: {
                    GearsSpec& g = p.gears;
                    g.plane_z = num(f, "plane_z", 0.0f, -1.0e4f, 1.0e4f, w);
                    g.module = num(f, "module", 0.05f, 0.001f, 10.0f, w);
                    g.tolerance = num(f, "tolerance", 0.04f, 0.0f, 10.0f, w);
                    g.speed = expr_field(f, "speed", false, w, ExprCtx::Plain);
                    std::vector<std::string> peg_ids;
                    if (const Value* pegs = f.req("pegs")) {
                        if (!pegs->is_array() || pegs->size() < 2) {
                            err(*pegs, pk(w, "pegs"), "expected an array of at least two pegs");
                        } else {
                            for (std::size_t k = 0; k < pegs->size(); ++k) {
                                const std::string pw = pi(pk(w, "pegs"), k);
                                json::Fields pf(pegs->at(k), diag_, pw);
                                if (!pf.valid()) continue;
                                GearPeg peg;
                                peg.id = idstr(pf, "id", true, pw);
                                peg.slot = index_field(pf, "slot", false, pw, EntityKind::Slot, "a slot");
                                if (!pf.has("pos")) pf.req("pos");
                                vec2(pf, "pos", pw, peg.pos);
                                peg.fixed_teeth = integer(pf, "teeth", 0, 0, 10000, pw);
                                if ((peg.slot >= 0) == (peg.fixed_teeth > 0)) err(pegs->at(k), pw, "a peg is either a slot or a fixed gear with \"teeth\"");
                                pf.finish();
                                if (std::find(peg_ids.begin(), peg_ids.end(), peg.id) != peg_ids.end()) err(pegs->at(k), pw, "duplicate peg id");
                                peg_ids.push_back(peg.id);
                                g.pegs.push_back(std::move(peg));
                            }
                        }
                    }
                    if (const Value* gears = f.req("gears")) {
                        if (!gears->is_object()) {
                            err(*gears, pk(w, "gears"), "expected {item_id: teeth}");
                        } else {
                            for (std::size_t k = 0; k < gears->size(); ++k) {
                                const json::Member& m = gears->member(k);
                                const EntityRef it = find_entity(m.key);
                                if (it.kind != EntityKind::Item) {
                                    err(m.value, cat({w, ".gears.", m.key}), "expected an item id");
                                    continue;
                                }
                                const double t = m.value.as_double(0.5);
                                if (!m.value.is_number() || t != std::floor(t) || t < 1.0 || t > 10000.0) {
                                    err(m.value, cat({w, ".gears.", m.key}), "expected a tooth count (integer >= 1)");
                                    continue;
                                }
                                g.gear_teeth.emplace_back(it.index, static_cast<std::int32_t>(t));
                            }
                        }
                    }
                    auto peg_index = [&](std::string_view key) -> std::int32_t {
                        const std::string id = idstr(f, key, true, w);
                        for (std::size_t k = 0; k < peg_ids.size(); ++k) {
                            if (peg_ids[k] == id) return static_cast<std::int32_t>(k);
                        }
                        if (!id.empty()) err(*f.opt(key), pk(w, key), cat({"unknown peg \"", id, "\""}));
                        return 0;
                    };
                    g.drive = peg_index("drive");
                    g.output = peg_index("output");
                    break;
                }
            }
            f.finish();
        }
        c_.puzzles.push_back(std::move(p));
    }
}

void Loader::cam_params(const Value& v, std::string_view path, CameraParams& out, std::uint32_t& mask) {
    json::Fields f(v, diag_, path);
    if (!f.valid()) return;
    float* fields[] = {&out.distance, &out.height, &out.look_height, &out.fov, &out.lookahead, &out.smooth, &out.offset_x,
                       &out.aperture, &out.sensor, &out.focus_offset, &out.letterbox, &out.x_lo, &out.x_hi};
    const float lo[] = {0.1f, -100.0f, -100.0f, 1.0f, -50.0f, 0.0f, -100.0f, 0.5f, 1.0f, -1000.0f, 0.0f, -1.0e6f, -1.0e6f};
    const float hi[] = {1000.0f, 1000.0f, 1000.0f, 170.0f, 50.0f, 60.0f, 100.0f, 64.0f, 100.0f, 1000.0f, 1.0f, 1.0e6f, 1.0e6f};
    for (std::size_t i = 0; i < static_cast<std::size_t>(CamField::Count); ++i) {
        if (!f.has(cam_field_names[i])) continue;
        *fields[i] = num(f, cam_field_names[i], *fields[i], lo[i], hi[i], path);
        mask |= 1u << static_cast<std::uint32_t>(i);
    }
    f.finish();
}

void Loader::parse_camera(const Value& v) {
    json::Fields f(v, diag_, "camera");
    if (!f.valid()) return;
    CameraSpec& cam = c_.camera;
    std::uint32_t mask = 0;
    if (const Value* d = f.opt("defaults")) cam_params(*d, "camera.defaults", cam.defaults, mask);
    if (cam.defaults.x_lo > cam.defaults.x_hi) err(v, "camera.defaults", "x_lo must not exceed x_hi");
    if (const Value* zones = f.opt("zones")) {
        if (!zones->is_array()) {
            err(*zones, "camera.zones", "expected an array");
        } else {
            for (std::size_t i = 0; i < zones->size(); ++i) {
                const std::string w = pi("camera.zones", i);
                json::Fields zf(zones->at(i), diag_, w);
                if (!zf.valid()) continue;
                CameraZone z;
                z.params = cam.defaults;
                if (zf.has("zone") == zf.has("box")) err(zones->at(i), w, "give exactly one of \"zone\" (a zone id) or \"box\"");
                if (zf.has("zone")) {
                    const Index zi = index_field(zf, "zone", true, w, EntityKind::Zone, "a zone");
                    if (zi >= 0) {
                        z.lo = c_.zones[static_cast<std::size_t>(zi)].lo;
                        z.hi = c_.zones[static_cast<std::size_t>(zi)].hi;
                    }
                }
                if (const Value* box = zf.opt("box")) {
                    float a[3] = {0.0f, 0.0f, 0.0f};
                    float b[3] = {0.0f, 0.0f, 0.0f};
                    if (box->is_array() && box->size() == 2 && vec(box->at(0), pk(w, "box"), a, 3) && vec(box->at(1), pk(w, "box"), b, 3)) {
                        z.lo = Vec3{min_of(a[0], b[0]), min_of(a[1], b[1]), min_of(a[2], b[2])};
                        z.hi = Vec3{max_of(a[0], b[0]), max_of(a[1], b[1]), max_of(a[2], b[2])};
                    } else if (!(box->is_array() && box->size() == 2)) {
                        err(*box, pk(w, "box"), "expected [[x0, y0, z0], [x1, y1, z1]]");
                    }
                }
                if (const Value* set = zf.req("set")) cam_params(*set, pk(w, "set"), z.params, z.set_mask);
                z.blend = num(zf, "blend", 1.0f, 0.0f, 60.0f, w);
                z.priority = integer(zf, "priority", 0, -1000, 1000, w);
                zf.finish();
                cam.zones.push_back(z);
            }
        }
    }
    if (const Value* shots = f.opt("shots")) {
        if (!shots->is_array()) {
            err(*shots, "camera.shots", "expected an array");
        } else {
            for (std::size_t i = 0; i < shots->size(); ++i) {
                const std::string w = pi("camera.shots", i);
                ShotSpec s;
                json::Fields sf(shots->at(i), diag_, w);
                if (sf.valid()) {
                    s.id = idstr(sf, "id", true, w);
                    if (!sf.has("pos")) sf.req("pos");
                    vec3(sf, "pos", w, s.pos);
                    const Value* look = sf.req("look");
                    if (look != nullptr) {
                        if (look->is_string() && find_entity(look->as_string()).kind != EntityKind::Node) {
                            // An entity id: look at it (it may move).
                            const EntityRef e = ref(*look, pk(w, "look"),
                                                    bit(EntityKind::Prop) | bit(EntityKind::Actor) | bit(EntityKind::Item) |
                                                        bit(EntityKind::Player) | bit(EntityKind::Companion),
                                                    "a place or something with a position");
                            s.look.kind = AnchorKind::Entity;
                            s.look.entity = e;
                        } else {
                            anchor(*look, pk(w, "look"), s.look, true);
                        }
                    }
                    s.follow = ref_field(sf, "follow", false, w,
                                         bit(EntityKind::Prop) | bit(EntityKind::Actor) | bit(EntityKind::Item) |
                                             bit(EntityKind::Player) | bit(EntityKind::Companion),
                                         "something that moves");
                    s.fov = num(sf, "fov", 24.7f, 1.0f, 170.0f, w);
                    s.aperture = num(sf, "aperture", 2.8f, 0.5f, 64.0f, w);
                    s.focus = num(sf, "focus", 0.0f, 0.0f, 10000.0f, w);
                    s.letterbox = num(sf, "letterbox", 0.0f, 0.0f, 1.0f, w);
                    s.blend = num(sf, "blend", 1.0f, 0.0f, 60.0f, w);
                    sf.finish();
                }
                cam.shots.push_back(std::move(s));
            }
        }
    }
    f.finish();
}

void Loader::parse_audio(const Value& v) {
    json::Fields f(v, diag_, "audio");
    if (!f.valid()) return;
    AudioSpec& a = c_.audio;
    if (const Value* music = f.opt("music")) {
        json::Fields mf(*music, diag_, "audio.music");
        if (mf.valid()) {
            if (const Value* states = mf.req("states")) {
                if (!states->is_object()) {
                    err(*states, "audio.music.states", "expected {name: {sound, gap, gain, fade}}");
                } else {
                    for (std::size_t i = 0; i < states->size(); ++i) {
                        const json::Member& m = states->member(i);
                        const std::string w = cat({"audio.music.states.", m.key});
                        if (!is_valid_id(m.key)) err(m.value, w, "music state names are ids");
                        json::Fields sf(m.value, diag_, w);
                        if (!sf.valid()) continue;
                        MusicState s;
                        s.name = intern(m.key);
                        s.sound = sound_field(sf, "sound", false, w);
                        float gap[2] = {20.0f, 60.0f};
                        if (const Value* g = sf.opt("gap")) {
                            if (vec(*g, pk(w, "gap"), gap, 2) && !(gap[0] >= 0.0f && gap[0] <= gap[1])) {
                                err(*g, pk(w, "gap"), "expected [lo, hi] seconds with 0 <= lo <= hi");
                            }
                        }
                        s.gap_lo = gap[0];
                        s.gap_hi = gap[1];
                        s.gain = num(sf, "gain", 1.0f, 0.0f, 16.0f, w);
                        s.fade = num(sf, "fade", 2.0f, 0.0f, 60.0f, w);
                        sf.finish();
                        a.music.push_back(s);
                    }
                }
            }
            const std::string def = idstr(mf, "default", false, "audio.music");
            if (!def.empty()) {
                if (std::find(early_.music_states.begin(), early_.music_states.end(), def) == early_.music_states.end()) {
                    err(*mf.opt("default"), "audio.music.default", cat({"unknown music state \"", def, "\""}));
                }
                a.music_default = intern(def);
            }
            mf.finish();
        }
    }
    if (const Value* amb = f.opt("ambience")) {
        if (!amb->is_array()) {
            err(*amb, "audio.ambience", "expected an array");
        } else {
            for (std::size_t i = 0; i < amb->size(); ++i) {
                const std::string w = pi("audio.ambience", i);
                json::Fields af(amb->at(i), diag_, w);
                if (!af.valid()) continue;
                AmbienceLayer l;
                l.sound = sound_field(af, "sound", true, w);
                l.gain = num(af, "gain", 1.0f, 0.0f, 16.0f, w);
                l.zone = index_field(af, "zone", false, w, EntityKind::Zone, "a zone");
                l.when = expr_field(af, "if", false, w, ExprCtx::Plain);
                l.smooth = num(af, "smooth", 2.0f, 0.0f, 60.0f, w);
                if (const Value* b = af.opt("binds")) binds(*b, pk(w, "binds"), BindOwner::Ambience, false, l.binds);
                af.finish();
                a.ambience.push_back(std::move(l));
            }
        }
    }
    if (const Value* em = f.opt("emitters")) {
        if (!em->is_array()) {
            err(*em, "audio.emitters", "expected an array");
        } else {
            for (std::size_t i = 0; i < em->size(); ++i) {
                const std::string w = pi("audio.emitters", i);
                json::Fields ef(em->at(i), diag_, w);
                if (!ef.valid()) continue;
                SoundEmitter s;
                s.id = idstr(ef, "id", true, w);
                s.sound = sound_field(ef, "sound", true, w);
                anchor_field(ef, "at", true, w, s.at, true);
                s.radius = num(ef, "radius", 12.0f, 0.0f, 1.0e4f, w);
                s.gain = num(ef, "gain", 1.0f, 0.0f, 16.0f, w);
                s.pitch = num(ef, "pitch", 1.0f, 0.05f, 8.0f, w);
                s.when = expr_field(ef, "if", false, w, ExprCtx::Plain);
                place_keys(ef, w, s.place, false);
                if (const Value* b = ef.opt("binds")) binds(*b, pk(w, "binds"), BindOwner::Sound, s.place.of_place, s.binds);
                ef.finish();
                a.emitters.push_back(std::move(s));
            }
        }
    }
    f.finish();
}

void Loader::parse_particles(const Value& v) {
    if (!v.is_array()) {
        err(v, "particles", "expected an array");
        return;
    }
    for (std::size_t i = 0; i < v.size(); ++i) {
        const std::string w = pi("particles", i);
        EmitterSpec e;
        json::Fields f(v.at(i), diag_, w);
        if (f.valid()) {
            e.id = idstr(f, "id", true, w);
            e.kind = str_field(f, "kind", true, w);
            anchor_field(f, "at", true, w, e.at, true);
            Vec3 box{2.0f, 2.0f, 2.0f};
            if (vec3(f, "box", w, box)) {
                if (box.x < 0.0f || box.y < 0.0f || box.z < 0.0f) err(*f.opt("box"), pk(w, "box"), "box sizes must be >= 0");
            }
            e.half_extent = box * 0.5f;
            e.rate = num(f, "rate", 10.0f, 0.0f, 10000.0f, w);
            e.lifetime = num(f, "life", 3.0f, 0.01f, 600.0f, w);
            e.size = num(f, "particle_size", 0.02f, 0.0f, 100.0f, w);
            if (const Value* c = f.opt("color")) color(*c, pk(w, "color"), e.color);
            e.emissive = num(f, "emissive", 0.0f, 0.0f, 1.0e4f, w);
            vec3(f, "velocity", w, e.velocity);
            e.wind = num(f, "wind", 1.0f, -100.0f, 100.0f, w);
            e.when = expr_field(f, "if", false, w, ExprCtx::Plain);
            place_keys(f, w, e.place, false);
            if (const Value* b = f.opt("binds")) binds(*b, pk(w, "binds"), BindOwner::Emitter, e.place.of_place, e.binds);
            f.finish();
        }
        c_.emitters.push_back(std::move(e));
    }
}

void Loader::parse_postcard(const Value& v) {
    json::Fields f(v, diag_, "postcard");
    if (!f.valid()) return;
    c_.postcard.shot = index_field(f, "shot", true, "postcard", EntityKind::Shot, "a camera shot");
    c_.postcard.hour = num(f, "hour", 12.0f, -48.0f, 72.0f, "postcard");
    c_.postcard.caption = loc_field(f, "caption", false, "postcard");
    f.finish();
}

void Loader::parse_hour_light(const Value& v) {
    json::Fields f(v, diag_, "hour_light");
    if (!f.valid()) return;
    if (const Value* voices = f.opt("voices")) {
        if (!voices->is_array()) {
            err(*voices, "hour_light.voices", "expected an array");
        } else {
            for (std::size_t i = 0; i < voices->size(); ++i) {
                const std::string w = pi("hour_light.voices", i);
                json::Fields vf(voices->at(i), diag_, w);
                if (!vf.valid()) continue;
                HourVoiceExtra x;
                const std::string band = idstr(vf, "band", true, w);
                x.band = band.empty() ? 0 : hour_band_index(hp_, band);
                if (x.band < 0) {
                    err(*vf.opt("band"), pk(w, "band"), "expected a band id: night, predawn, dawn, day, sunset, blue or evening");
                    x.band = 0;
                }
                x.sound = sound_field(vf, "sound", true, w);
                x.gain = num(vf, "gain", 1.0f, 0.0f, 16.0f, w);
                vf.finish();
                c_.hour_voices.push_back(x);
            }
        }
    }
    f.finish();
}

void Loader::parse_notebook(const Value& v) {
    json::Fields f(v, diag_, "notebook");
    if (!f.valid()) return;
    NotebookSpec& nb = c_.notebook;
    if (const Value* pages = f.req("pages")) {
        if (!pages->is_array()) {
            err(*pages, "notebook.pages", "expected an array");
        } else {
            for (std::size_t i = 0; i < pages->size(); ++i) {
                const std::string w = pi("notebook.pages", i);
                NotebookPage p;
                json::Fields pf(pages->at(i), diag_, w);
                if (pf.valid()) {
                    p.id = idstr(pf, "id", true, w);
                    p.hand = static_cast<NotebookHand>(choice(pf, "hand", {"grandpa", "lale"}, 0, w));
                    p.sketch = str_field(pf, "sketch", false, w);
                    if (const Value* lines = pf.req("lines")) {
                        if (!lines->is_array() || lines->size() == 0) {
                            err(*lines, pk(w, "lines"), "expected at least one line");
                        } else {
                            float prev = -1.0f;
                            for (std::size_t k = 0; k < lines->size(); ++k) {
                                const std::string lw = pi(pk(w, "lines"), k);
                                json::Fields lf(lines->at(k), diag_, lw);
                                if (!lf.valid()) continue;
                                NotebookLine l;
                                l.text = loc_field(lf, "text", true, lw);
                                l.voice = str_field(lf, "voice", false, lw);
                                if (!lf.has("at")) lf.req("at");
                                l.at = num(lf, "at", 0.0f, 0.0f, 600.0f, lw);
                                if (l.at <= prev) err(lines->at(k), pk(lw, "at"), "line times must increase strictly");
                                prev = l.at;
                                l.ink = num(lf, "ink", 1.6f, 0.0f, 60.0f, lw);
                                lf.finish();
                                p.lines.push_back(l);
                            }
                        }
                    }
                    p.hold = num(pf, "hold", 3.0f, 0.0f, 600.0f, w);
                    p.close = static_cast<NotebookClose>(choice(pf, "close", {"input", "auto"}, 0, w));
                    p.duck = num(pf, "duck", 0.5f, 0.0f, 1.0f, w);
                    pf.finish();
                }
                nb.pages.push_back(std::move(p));
            }
        }
    }
    nb.open = index_field(f, "open", false, "notebook", EntityKind::Page, "a notebook page");
    f.finish();
}

void Loader::parse_start(const Value& v) {
    json::Fields f(v, diag_, "start");
    if (!f.valid()) return;
    StartSpec& s = c_.start;
    rail_anchor_field(f, "at", true, "start", s.at);
    s.facing = num(f, "facing", 1.0f, -1.0f, 1.0f, "start");
    if (s.facing != 1.0f && s.facing != -1.0f) err(*f.opt("facing"), "start.facing", "expected +1 (right) or -1 (left)");
    s.lokum = static_cast<CompanionStart>(choice(f, "lokum", {"follow", "asleep", "absent"}, 0, "start"));
    s.has_lokum_at = rail_anchor_field(f, "lokum_at", false, "start", s.lokum_at);
    if (const Value* lf = f.opt("lokum_flame")) {
        if (flame_init(*lf, "start.lokum_flame", s.lokum_flame, false) && s.lokum == CompanionStart::Absent &&
            s.lokum_flame.from != KindleFrom::Out) {
            warn(*lf, "start.lokum_flame", "Lokum is absent: his candle has nowhere to burn");
        }
    }
    s.matches = flag(f, "matches", true, "start");
    c_.vars[static_cast<std::size_t>(find_var("lale.matches"))].initial = s.matches ? 1.0f : 0.0f;
    if (s.lokum_flame.from != KindleFrom::Out) c_.vars[static_cast<std::size_t>(find_var("lokum.flame"))].initial = 1.0f;
    s.holding = index_field(f, "holding", false, "start", EntityKind::Item, "an item");
    if (s.holding >= 0 && c_.items[static_cast<std::size_t>(s.holding)].home_slot >= 0) {
        warn(*f.opt("holding"), "start.holding", "the held item also starts in a slot: it is taken out at the start");
    }
    f.finish();
}

// ====================================================================== the whole file

void Loader::finish(const Value& root) {
    // Flame props / items: initial lit values.
    for (const FlameRef& fr : c_.flames) {
        if (fr.owner != FlameOwner::Prop || fr.index < 0) continue;
        const FlameSpec& fs = c_.props[static_cast<std::size_t>(fr.index)].flame;
        if (fr.lit_var >= 0) c_.vars[static_cast<std::size_t>(fr.lit_var)].initial = fs.init.from != KindleFrom::Out ? 1.0f : 0.0f;
        if (fr.hour_var >= 0 && fs.init.from == KindleFrom::Hour) c_.vars[static_cast<std::size_t>(fr.hour_var)].initial = fs.init.hour;
    }
    // Places (the hour field's anchors): props, lights, actors, particle emitters, sound emitters.
    auto add_place = [&](PlaceKind kind, Index index, const PlaceSpec& ps, const Anchor& base) {
        if (!ps.of_place) return;
        PlaceRef p;
        p.kind = kind;
        p.index = index;
        p.lale_shade = ps.lale_shade;
        if (ps.has_anchor) {
            p.anchor = ps.anchor;
            p.anchor_resolved = true;
        } else {
            p.anchor = world_position(base);
            p.anchor_resolved = true;
        }
        c_.places.push_back(p);
    };
    for (std::size_t i = 0; i < c_.props.size(); ++i) {
        Anchor a = c_.props[i].at;
        if (a.kind == AnchorKind::World && !c_.props[i].poses.empty()) a.pos = c_.props[i].poses[0].xform.pos;
        add_place(PlaceKind::Prop, static_cast<Index>(i), c_.props[i].place, a);
    }
    for (std::size_t i = 0; i < c_.lights.size(); ++i) add_place(PlaceKind::Light, static_cast<Index>(i), c_.lights[i].place, c_.lights[i].at);
    for (std::size_t i = 0; i < c_.actors.size(); ++i) add_place(PlaceKind::Actor, static_cast<Index>(i), c_.actors[i].place, c_.actors[i].at);
    for (std::size_t i = 0; i < c_.emitters.size(); ++i) add_place(PlaceKind::Emitter, static_cast<Index>(i), c_.emitters[i].place, c_.emitters[i].at);
    for (std::size_t i = 0; i < c_.audio.emitters.size(); ++i) {
        add_place(PlaceKind::Sound, static_cast<Index>(i), c_.audio.emitters[i].place, c_.audio.emitters[i].at);
    }
    // Computed variables: dependency order (Kahn, stable by declaration order); cycles are errors.
    {
        std::vector<VarId> comp;
        for (std::size_t i = 0; i < c_.vars.size(); ++i) {
            if (c_.vars[i].kind == VarKind::Computed) comp.push_back(static_cast<VarId>(i));
        }
        std::vector<std::uint8_t> done(c_.vars.size(), 0);
        c_.computed_order.clear();
        bool progress = true;
        while (progress && c_.computed_order.size() < comp.size()) {
            progress = false;
            for (VarId v : comp) {
                if (done[static_cast<std::size_t>(v)] != 0) continue;
                const VarSpec& s = c_.vars[static_cast<std::size_t>(v)];
                bool ready = true;
                if (s.expr >= 0) {
                    for (VarId r : c_.exprs[static_cast<std::size_t>(s.expr)].reads) {
                        if (r != v && c_.vars[static_cast<std::size_t>(r)].kind == VarKind::Computed && done[static_cast<std::size_t>(r)] == 0) ready = false;
                        if (r == v) ready = false;
                    }
                }
                if (ready) {
                    done[static_cast<std::size_t>(v)] = 1;
                    c_.computed_order.push_back(v);
                    progress = true;
                }
            }
        }
        if (c_.computed_order.size() < comp.size()) {
            std::string names;
            for (VarId v : comp) {
                if (done[static_cast<std::size_t>(v)] != 0) continue;
                if (!names.empty()) names.append(", ");
                names.append(c_.vars[static_cast<std::size_t>(v)].name);
            }
            const Value* where = root.find("computed");
            err(where != nullptr ? *where : root, "computed", cat({"computed variables depend on each other in a cycle: ", names}));
        }
    }
    // The sorted lookup tables.
    c_.ids.clear();
    for (const auto& kv : ids_) c_.ids.emplace_back(kv.first, kv.second);  // std::map iterates sorted
    c_.var_index.clear();
    for (const auto& kv : vars_) c_.var_index.emplace_back(kv.first, kv.second);
    // Budget (V13 limits that are also load-time facts).
    if (static_cast<std::int32_t>(c_.rooms.size()) > hp_.max_rooms) {
        err(root, "zones", cat({"V13: ", fmt_int(static_cast<std::int64_t>(c_.rooms.size())), " rooms (budget ", fmt_int(hp_.max_rooms), ")"}));
    }
}

bool Loader::run(std::string_view text, LoadResult& r) {
    Value root;
    json::ParseError pe;
    if (!json::parse(text, root, pe)) {
        r.errors.push_back(pe.format(diag_.file()));
        return false;
    }
    if (!root.is_object()) {
        diag_.error(root, "the chapter file must contain a JSON object");
        r.errors = diag_.errors();
        return false;
    }
    json::Fields top(root, diag_, "chapter");
    const Value* format = top.req("format");
    if (format != nullptr && (!format->is_number() || format->as_double(0.0) != 1.0)) err(*format, "format", "expected 1");
    c_.meta.id = idstr(top, "id", true, "chapter");
    for (const char* k : {"meta", "time", "sky", "rail", "start"}) top.req(k);
    // Mark every documented section as known; finish() then reports the unknown ones.
    for (const char* k : {"portals", "rides", "static", "props", "lights", "actors", "items", "slots", "interactables", "spots", "zones",
                          "vars", "computed", "integrators", "triggers", "scripts", "hints", "puzzles", "camera", "audio",
                          "particles", "postcard", "solution", "hour_light", "notebook"}) {
        top.opt(k);
    }
    top.finish();
    intern("base");
    if (const Value* au = root.find("audio")) {
        if (const Value* m = au->is_object() ? au->find("music") : nullptr) {
            if (const Value* st = m->is_object() ? m->find("states") : nullptr) {
                if (st->is_object()) {
                    for (std::size_t i = 0; i < st->size(); ++i) early_.music_states.push_back(st->member(i).key);
                }
            }
        }
    }
    collect(root);
    declare_variables(root);
    auto section = [&](std::string_view key) { return root.find(key); };
    if (const Value* v = section("meta")) parse_meta(*v);
    if (const Value* v = section("time")) parse_time(*v);
    if (const Value* v = section("sky")) parse_sky(*v);
    if (const Value* v = section("rail")) parse_rail(*v);
    if (const Value* v = section("zones")) parse_zones(*v);
    // Shots are referenced by rides; parse the camera before the rides (zones before the camera).
    if (const Value* v = section("camera")) parse_camera(*v);
    if (const Value* v = section("portals")) parse_portals(*v);
    if (const Value* v = section("rides")) parse_rides(*v);
    if (const Value* v = section("static")) parse_static(*v);
    if (const Value* v = section("props")) parse_props(*v);
    if (const Value* v = section("lights")) parse_lights(*v);
    if (const Value* v = section("actors")) parse_actors(*v);
    if (const Value* v = section("items")) parse_items(*v);
    if (const Value* v = section("slots")) parse_slots(*v);
    if (const Value* v = section("interactables")) parse_interactables(*v);
    if (const Value* v = section("spots")) parse_spots(*v);
    parse_rules(section("computed"), section("integrators"));
    if (const Value* v = section("triggers")) parse_triggers(*v);
    if (const Value* v = section("scripts")) parse_scripts(*v);
    if (const Value* v = section("hints")) parse_hints(*v);
    if (const Value* v = section("puzzles")) parse_puzzles(*v);
    if (const Value* v = section("audio")) parse_audio(*v);
    if (const Value* v = section("particles")) parse_particles(*v);
    if (const Value* v = section("postcard")) parse_postcard(*v);
    if (const Value* v = section("hour_light")) parse_hour_light(*v);
    if (const Value* v = section("notebook")) parse_notebook(*v);
    if (const Value* v = section("start")) parse_start(*v);
    if (const Value* v = section("solution")) {
        if (!v->is_string() || v->as_string().empty()) {
            err(*v, "solution", "expected the path of the solution script (\"solutions/<id>.sol\")");
        } else {
            c_.solution = std::string(v->as_string());
        }
    }
    finish(root);
    r.errors = diag_.errors();
    r.warnings = diag_.warnings();
    return diag_.ok();
}

// A read-only resolver over a loaded chapter (Game::eval, solution scripts, tools).
class ChapterSymbols final : public SymbolResolver {
public:
    ChapterSymbols(const Chapter& c, const Catalog* catalog) : c_(c), cat_(catalog) {}
    VarId find_var(std::string_view name) const override { return st::find_var(c_, name); }
    EntityRef find_entity(std::string_view id) const override { return st::find_entity(c_, id); }
    StrId intern(std::string_view s) override { return find_string(c_, s); }
    bool is_lens(std::string_view id) const override { return cat_ == nullptr || cat_->lens(id) != nullptr; }
    bool is_state_name(EntityRef e, std::string_view name) const override { return st::is_state_name(c_, e, name); }

private:
    const Chapter& c_;
    const Catalog* cat_;
};

}  // namespace

// ====================================================================== public helpers

std::string_view action_name(ActionKind k) {
    const std::size_t i = static_cast<std::size_t>(k);
    return i < static_cast<std::size_t>(ActionKind::Count) ? action_names[i] : std::string_view("?");
}

EntityRef find_entity(const Chapter& c, std::string_view id) {
    const auto it = std::lower_bound(c.ids.begin(), c.ids.end(), id,
                                     [](const std::pair<std::string, EntityRef>& e, std::string_view k) {
                                         return std::string_view(e.first) < k;
                                     });
    if (it != c.ids.end() && it->first == id) return it->second;
    return EntityRef{};
}

StrId find_string(const Chapter& c, std::string_view s) {
    for (std::size_t i = 0; i < c.strings.size(); ++i) {
        if (c.strings[i] == s) return static_cast<StrId>(i);
    }
    return no_str;
}

std::string_view str_of(const Chapter& c, StrId id) {
    if (id < 0 || static_cast<std::size_t>(id) >= c.strings.size()) return std::string_view();
    return c.strings[static_cast<std::size_t>(id)];
}

std::string_view entity_id(const Chapter& c, EntityRef r) {
    for (const auto& e : c.ids) {
        if (e.second == r) return e.first;
    }
    return std::string_view();
}

VarId find_var(const Chapter& c, std::string_view name) {
    const auto it = std::lower_bound(c.var_index.begin(), c.var_index.end(), name,
                                     [](const std::pair<std::string, VarId>& e, std::string_view k) {
                                         return std::string_view(e.first) < k;
                                     });
    if (it != c.var_index.end() && it->first == name) return it->second;
    return no_var;
}

std::string_view var_name(const Chapter& c, VarId v) {
    if (v < 0 || static_cast<std::size_t>(v) >= c.vars.size()) return std::string_view();
    return c.vars[static_cast<std::size_t>(v)].name;
}

bool is_state_name(const Chapter& c, EntityRef e, std::string_view name) {
    const std::size_t i = static_cast<std::size_t>(e.index < 0 ? 0 : e.index);
    switch (e.kind) {
        case EntityKind::Actor: {
            if (name == "scripted" || name == "hidden") return true;
            if (i >= c.actors.size()) return false;
            for (const ScheduleEntry& s : c.actors[i].schedule) {
                if (str_of(c, s.state) == name) return true;
            }
            return false;
        }
        case EntityKind::Prop: {
            if (i >= c.props.size()) return false;
            for (const PropPose& p : c.props[i].poses) {
                if (str_of(c, p.name) == name) return true;
            }
            return false;
        }
        case EntityKind::Item: return in_list(item_states, name);
        case EntityKind::Companion: return in_list(lokum_states, name);
        case EntityKind::Player: return in_list(lale_states, name);
        default: return false;
    }
}

Index find_pose(const Chapter& c, Index prop, StrId name) {
    if (prop < 0 || static_cast<std::size_t>(prop) >= c.props.size()) return no_index;
    const Prop& p = c.props[static_cast<std::size_t>(prop)];
    for (std::size_t i = 0; i < p.poses.size(); ++i) {
        if (p.poses[i].name == name) return static_cast<Index>(i);
    }
    return no_index;
}

std::int32_t find_flame(const Chapter& c, EntityRef e) {
    for (std::size_t i = 0; i < c.flames.size(); ++i) {
        const FlameRef& f = c.flames[i];
        const bool match = (f.owner == FlameOwner::Lokum && e.kind == EntityKind::Companion) ||
                           (f.owner == FlameOwner::Prop && e.kind == EntityKind::Prop && f.index == e.index) ||
                           (f.owner == FlameOwner::Item && e.kind == EntityKind::Item && f.index == e.index);
        if (match) return static_cast<std::int32_t>(i);
    }
    return -1;
}

std::int32_t find_place(const Chapter& c, PlaceKind kind, Index index) {
    for (std::size_t i = 0; i < c.places.size(); ++i) {
        if (c.places[i].kind == kind && c.places[i].index == index) return static_cast<std::int32_t>(i);
    }
    return -1;
}

std::uint32_t flame_pool_id(const FlameRef& f) {
    switch (f.owner) {
        case FlameOwner::Lokum: return 1u;
        case FlameOwner::Item: return 2u;
        case FlameOwner::Prop: return 100u + static_cast<std::uint32_t>(f.index < 0 ? 0 : f.index);
    }
    return 0u;
}

bool compile_chapter_expr(const Chapter& c, const Catalog* catalog, std::string_view source, Program& out, CompileError& err) {
    ChapterSymbols sym(c, catalog);
    if (!compile_expr(source, sym, out, err)) return false;
    if (out.reads_kindle_hour) {
        err.message = "\"kindle_hour\" is only legal inside a flame's catch_if";
        err.offset = 0;
        out = Program{};
        return false;
    }
    for (const Op& op : out.ops) {
        if (op.code == OpCode::Call && op.func == Func::State && op.name == no_str) {
            err.message = "state(): this state name never occurs in the chapter";
            err.offset = 0;
            out = Program{};
            return false;
        }
    }
    return true;
}

float eval_chapter_expr(const Chapter& c, ExprId e, const EvalContext& ctx, float fallback) {
    if (e < 0 || static_cast<std::size_t>(e) >= c.exprs.size()) return fallback;
    return eval_expr(c.exprs[static_cast<std::size_t>(e)], ctx);
}

LoadResult load_chapter_json(std::string_view file_name, std::string_view text, const Catalog& catalog, Chapter& out) {
    out = Chapter{};
    LoadResult r;
    Loader loader(file_name, catalog, out);
    r.ok = loader.run(text, r);
    if (!r.ok && r.errors.empty()) r.errors.push_back(std::string(file_name) + ": the chapter could not be loaded");
    if (r.ok) {
        // The engine's state words of items, Lokum and Lale exist in every chapter: intern them
        // here, so that tools (Game::eval, solution scripts) can ask state(lokum, follow) even
        // when the data never does, and the Chapter stays immutable after load (CORE_ARCHITECTURE 6).
        auto add_words = [&out](const std::string_view* words, std::size_t n) {
            for (std::size_t i = 0; i < n; ++i) {
                if (find_string(out, words[i]) == no_str) out.strings.emplace_back(words[i]);
            }
        };
        add_words(lokum_states, std::size(lokum_states));
        add_words(lale_states, std::size(lale_states));
        add_words(item_states, std::size(item_states));
    }
    return r;
}

}  // namespace st
