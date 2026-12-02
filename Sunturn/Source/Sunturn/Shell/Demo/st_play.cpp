// st_play.cpp - see st_play.h. The playable loop of a combat chapter: the probe's play data, the seam's order around
// the feel lab's body, strike, breath and feedback, checkpoints and her wake, the changing geometry.
#include "st_play.h"

#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>
#include <string_view>
#include <vector>

#include "Core/st_json.h"  // lint-allow(header): the probe's play data
#include "Core/st_str.h"  // lint-allow(header): locale-free number text for traces and messages

namespace stdemo {

// Helpers live in a named namespace (not an anonymous one): Unreal may compile this file in one unity blob with the
// other demo files, whose helpers would clash.
namespace play_detail {

using st::json::Diag;
using st::json::Fields;
using st::json::Value;

std::size_t idx(std::int32_t i) { return static_cast<std::size_t>(i); }

// FNV-1a 64 over 8-byte words (the lab's own digest helper, st_feel_lab.cpp lab_detail::Fnv, folds the same way).
struct Fnv {
    std::uint64_t h = 1469598103934665603ull;
    void put(std::int64_t v) {
        std::uint64_t u = static_cast<std::uint64_t>(v);
        for (std::int32_t i = 0; i < 8; ++i) {
            h ^= (u & 0xFFu);
            h *= 1099511628211ull;
            u >>= 8u;
        }
    }
    void u64(std::uint64_t v) { put(static_cast<std::int64_t>(v)); }
    // std::round (a double, half away from zero) cast to int64: 64 bits on every platform
    void milli(float v) { put(static_cast<std::int64_t>(std::round(static_cast<double>(v) * 1000.0))); }
    void bits(float v) {
        std::uint32_t u = 0;
        std::memcpy(&u, &v, sizeof u);
        put(static_cast<std::int64_t>(u));
    }
    void text(std::string_view s) {
        put(static_cast<std::int64_t>(s.size()));
        for (const char c : s) put(static_cast<std::int64_t>(static_cast<unsigned char>(c)));
    }
    void v2(st::Vec2 v) {
        bits(v.x);
        bits(v.y);
    }
};

// ---- reading ----

// ["tr", "en"]
bool read_pair_value(const Value& v, st::Bilingual& out, Diag& diag, std::string_view what) {
    if (!v.is_array() || v.size() != 2 || !v.at(0).is_string() || !v.at(1).is_string()) {
        diag.error(v, st::cat({what, " must be [\"Turkish\", \"English\"]"}));
        return false;
    }
    out.tr = std::string(v.at(0).as_string());
    out.en = std::string(v.at(1).as_string());
    if (out.tr.empty() || out.en.empty()) {
        diag.error(v, st::cat({what, ": both languages are needed"}));
        return false;
    }
    return true;
}

bool read_pair(Fields& f, std::string_view key, st::Bilingual& out, bool required, std::string_view what) {
    const Value* v = required ? f.req(key) : f.opt(key);
    if (v == nullptr) return false;
    return read_pair_value(*v, out, f.diag(), st::cat({what, ".", key}));
}

bool read_hour(Fields& f, std::string_view key, std::int32_t& out, std::string_view what) {
    const Value* v = f.opt(key);
    if (v == nullptr) return false;
    if (!v->is_string() || !st::parse_hour_min(v->as_string(), out)) {
        f.diag().error(*v, st::cat({what, ".", key, " must be \"HH:MM\""}));
        return false;
    }
    return true;
}

bool read_vec(Fields& f, std::string_view key, st::Vec2& out, bool required) {
    float xy[2] = {out.x, out.y};
    if (!f.floats(key, xy, 2, required)) return false;
    out = st::Vec2{xy[0], xy[1]};
    return true;
}

bool finite_vec(st::Vec2 v) { return std::isfinite(v.x) && std::isfinite(v.y); }

void read_updrafts(const Value& arr, std::vector<st::ArenaUpdraft>& out, Diag& diag) {
    if (!arr.is_array()) {
        diag.error(arr, "updrafts must be an array");
        return;
    }
    for (std::size_t i = 0; i < arr.size(); ++i) {
        Fields f(arr.at(i), diag, "updrafts[]");
        if (!f.valid()) continue;
        st::ArenaUpdraft u;
        u.x0 = f.req_num("x0");
        u.x1 = f.req_num("x1");
        u.top_y = f.req_num("top_y");
        u.up_speed = f.req_num("up_speed");
        u.accel = f.req_num("accel");
        f.opt("about");
        f.finish();
        if (!(u.x1 > u.x0) || !(u.accel > 0.0f) || !std::isfinite(u.top_y) || !std::isfinite(u.up_speed)) {
            diag.error(arr.at(i), "updrafts[]: x1 must exceed x0 and accel must be positive");
            continue;
        }
        out.push_back(u);
    }
}

void read_seams(const Value& arr, std::vector<PlaySeam>& out, Diag& diag) {
    if (!arr.is_array()) {
        diag.error(arr, "seams must be an array");
        return;
    }
    for (std::size_t i = 0; i < arr.size(); ++i) {
        Fields f(arr.at(i), diag, "seams[]");
        if (!f.valid()) continue;
        PlaySeam s;
        s.id = f.id("id", true);
        read_vec(f, "at", s.at, true);
        s.z = f.num("z", s.z);
        s.depth_offset = f.num("depth_offset", s.depth_offset);
        float br[3] = {0.0f, 0.0f, 0.0f};
        if (f.floats("bridge", br, 3, false)) {
            s.bridge_x0 = br[0];
            s.bridge_x1 = br[1];
            s.bridge_y = br[2];
        }
        s.asset = f.str("asset", "");
        read_pair(f, "title", s.title, true, "seams[]");
        read_pair(f, "hour_tag", s.hour_tag, true, "seams[]");
        read_pair(f, "memory_title", s.memory_title, true, "seams[]");
        read_pair(f, "secret", s.secret, true, "seams[]");
        s.dungeon = f.id("dungeon", false);
        s.reach = f.num("reach", s.reach);
        s.reach_up = f.num("reach_up", s.reach_up);
        f.opt("about");
        f.finish();
        if (!(s.reach > 0.0f) || !(s.reach_up > 0.0f)) diag.error(arr.at(i), "seams[].reach and reach_up must be positive");
        out.push_back(s);
    }
}

void read_townsperson(const Value& v, PlayTownsperson& out, Diag& diag) {
    Fields f(v, diag, "townsperson");
    if (!f.valid()) return;
    out.present = true;
    out.asset = f.req_str("asset");
    out.x = f.req_num("x");
    out.z = f.num("z", out.z);
    read_pair(f, "name", out.name, true, "townsperson");
    for (std::int32_t pass = 0; pass < 2; ++pass) {
        const std::string_view key = pass == 0 ? "before" : "after";
        std::vector<st::Bilingual>& lines = pass == 0 ? out.before : out.after;
        if (const Value* arr = f.req(key)) {
            if (!arr->is_array() || arr->size() == 0) {
                diag.error(*arr, st::cat({"townsperson.", key, " must be a non-empty array of [\"tr\", \"en\"] lines"}));
            } else {
                for (std::size_t i = 0; i < arr->size(); ++i) {
                    st::Bilingual b;
                    if (read_pair_value(arr->at(i), b, diag, st::cat({"townsperson.", key, "[]"}))) lines.push_back(b);
                }
            }
        }
    }
    out.talk_range = f.num("talk_range", out.talk_range);
    f.opt("about");
    f.finish();
    if (!(out.talk_range > 0.0f)) diag.error(v, "townsperson.talk_range must be positive");
}

// A region's Memory Bell (engineer B): {"point", "ability", "cores", "bridge", "reach", "reach_up"}.
void read_bell(const Value& v, const st::StrikeWorld& world, PlayBell& b, Diag& diag) {
    Fields f(v, diag, "regions[].bell");
    if (!f.valid()) return;
    b.present = true;
    b.point = f.id("point", true);
    const std::string ability = f.req_str("ability");
    if (!ability.empty() && !st::ability_from_key(ability, b.ability)) {
        diag.error(v, st::cat({"regions[].bell.ability '", ability, "' is none of ember_dash, sun_slam, echo_cut, slow_parry, seal"}));
    }
    b.cores = f.int32("cores", b.cores);
    b.bridge = f.id("bridge", false);
    b.reach = f.num("reach", b.reach);
    b.reach_up = f.num("reach_up", b.reach_up);
    f.opt("about");
    f.finish();
    if (b.cores < 0) diag.error(v, "regions[].bell.cores must not be negative");
    if (!(b.reach > 0.0f) || !(b.reach_up > 0.0f)) diag.error(v, "regions[].bell.reach and reach_up must be positive");
    for (std::size_t i = 0; i < world.points.size(); ++i) {
        if (world.points[i].id != b.point) continue;
        if (world.points[i].kind != st::StrikeKind::Bell) {
            diag.error(v, st::cat({"regions[].bell.point '", b.point, "' is not a strike point of kind bell"}));
        }
        b.point_index = static_cast<std::int32_t>(i);
        b.at = world.points[i].at;
    }
    if (b.point_index < 0 && !b.point.empty()) diag.error(v, st::cat({"regions[].bell.point '", b.point, "' names no strike point"}));
}

void read_regions(const Value& arr, const st::StrikeWorld& world, std::vector<PlayRegion>& out, Diag& diag) {
    if (!arr.is_array()) {
        diag.error(arr, "regions must be an array");
        return;
    }
    for (std::size_t i = 0; i < arr.size(); ++i) {
        Fields f(arr.at(i), diag, "regions[]");
        if (!f.valid()) continue;
        PlayRegion r;
        r.id = f.id("id", true);
        float x[2] = {0.0f, 0.0f};
        if (f.floats("x", x, 2, true)) {
            r.x0 = st::min_of(x[0], x[1]);
            r.x1 = st::max_of(x[0], x[1]);
        }
        float cam[2] = {r.x0, r.x1};
        if (f.floats("camera_x", cam, 2, true)) {
            r.camera_x_lo = st::min_of(cam[0], cam[1]);
            r.camera_x_hi = st::max_of(cam[0], cam[1]);
        }
        r.look = f.str("look", "street");
        read_vec(f, "entry", r.entry, true);
        r.has_door = read_vec(f, "door", r.door, false);
        r.door_reach = f.num("door_reach", r.door_reach);
        r.door_reach_up = f.num("door_reach_up", r.door_reach_up);
        r.seam = f.id("seam", false);
        r.entry_checkpoint = f.flag("entry_checkpoint", !r.seam.empty());
        if (const Value* bv = f.opt("bell")) read_bell(*bv, world, r.bell, diag);
        f.opt("about");
        f.finish();
        if (r.bell.present && r.bell.point_index >= 0 && (r.bell.at.x < r.x0 || r.bell.at.x > r.x1)) {
            diag.error(arr.at(i), "regions[].bell: its point lies outside the region");
        }
        if (!(r.x1 > r.x0)) diag.error(arr.at(i), "regions[].x must be [x0, x1] with x1 > x0");
        if (r.entry.x < r.x0 || r.entry.x > r.x1) diag.error(arr.at(i), "regions[].entry must lie inside the region's x range");
        if (r.has_door && (r.door.x < r.x0 || r.door.x > r.x1)) diag.error(arr.at(i), "regions[].door must lie inside the region");
        if (!(r.door_reach > 0.0f) || !(r.door_reach_up > 0.0f)) diag.error(arr.at(i), "regions[].door_reach and door_reach_up must be positive");
        out.push_back(r);
    }
}

// A lamp's takes window ["HH:MM", "HH:MM"].
bool read_takes(Fields& f, std::int32_t& from, std::int32_t& to, std::string_view what) {
    const Value* v = f.opt("takes");
    if (v == nullptr) return false;
    if (!v->is_array() || v->size() != 2 || !v->at(0).is_string() || !v->at(1).is_string() ||
        !st::parse_hour_min(v->at(0).as_string(), from) || !st::parse_hour_min(v->at(1).as_string(), to)) {
        f.diag().error(*v, st::cat({what, ".takes must be [\"HH:MM\", \"HH:MM\"]"}));
        return false;
    }
    return true;
}

void read_ground_lamps(const Value& arr, st::StrikeWorld& world, std::vector<std::string>& ids, Diag& diag) {
    if (!arr.is_array()) {
        diag.error(arr, "combat.ground_lamps must be an array");
        return;
    }
    for (std::size_t i = 0; i < arr.size(); ++i) {
        Fields f(arr.at(i), diag, "combat.ground_lamps[]");
        if (!f.valid()) continue;
        const std::string id = f.id("id", true);
        const float x = f.req_num("x");
        const float ground_y = f.req_num("y");
        st::StrikeLamp lamp;
        lamp.id = id;
        lamp.lit = f.flag("lit", false);
        lamp.hour_min = -1;
        read_hour(f, "hour", lamp.hour_min, "combat.ground_lamps[]");
        lamp.kindled = static_cast<std::uint32_t>(st::max_of(0, f.int32("kindled", 0)));
        read_takes(f, lamp.takes_from_min, lamp.takes_to_min, "combat.ground_lamps[]");
        const float port = f.num("port", 0.45f);
        f.opt("about");
        f.finish();
        if (lamp.lit && lamp.hour_min < 0) diag.error(arr.at(i), "combat.ground_lamps[]: a lit lamp needs its \"hour\"");
        if (!lamp.lit) lamp.hour_min = -1;
        for (const st::StrikeLamp& l : world.lamps) {
            if (l.id == id) diag.error(arr.at(i), st::cat({"combat.ground_lamps[]: the lamp id '", id, "' is taken"}));
        }
        st::add_ground_lamp(world, id, x, ground_y, lamp, port);
        ids.push_back(id);
    }
}

// combat "teach": [{"verb": "dash", "x": [x0, x1]}]: where the chapter teaches a verb (the help strip; engineer B)
void read_teach(const Value& arr, std::vector<PlayTeach>& out, Diag& diag) {
    if (!arr.is_array()) {
        diag.error(arr, "combat.teach must be an array");
        return;
    }
    for (std::size_t i = 0; i < arr.size(); ++i) {
        Fields f(arr.at(i), diag, "combat.teach[]");
        if (!f.valid()) continue;
        PlayTeach t;
        const std::string verb = f.req_str("verb");
        if (!play_verb_from_key(verb, t.verb) && f.has("verb")) {
            diag.error(arr.at(i), st::cat({"combat.teach[].verb must be move, jump, strike, dash, parry, focus, wave, lokum, talk, forge, slam, "
                                           "echo, slow or seal (got '",
                                           verb, "')"}));
        }
        float x[2] = {0.0f, 0.0f};
        if (f.floats("x", x, 2, true)) {
            t.x0 = st::min_of(x[0], x[1]);
            t.x1 = st::max_of(x[0], x[1]);
            if (!(t.x1 > t.x0)) diag.error(arr.at(i), "combat.teach[].x must span some metres");
        }
        f.opt("about");
        f.finish();
        out.push_back(t);
    }
}

// echo: a button may say "echo": true (the content pass's request: Kyoto's gong, pressed by her echo); null: no such key
void read_boxes(const Value& arr, std::string_view what, std::vector<std::string>& ids, std::vector<st::Box2>& boxes, Diag& diag,
                std::vector<bool>* echo) {
    if (!arr.is_array()) {
        diag.error(arr, st::cat({what, " must be an array"}));
        return;
    }
    for (std::size_t i = 0; i < arr.size(); ++i) {
        Fields f(arr.at(i), diag, what);
        if (!f.valid()) continue;
        const std::string id = f.id("id", true);
        st::Vec2 lo;
        st::Vec2 hi;
        const bool a = read_vec(f, "min", lo, true);
        const bool b = read_vec(f, "max", hi, true);
        const bool by_echo = echo != nullptr && f.flag("echo", false);
        f.opt("about");
        f.finish();
        if (!a || !b) continue;
        ids.push_back(id);
        boxes.push_back(st::make_box(lo.x, lo.y, hi.x, hi.y));
        if (echo != nullptr) echo->push_back(by_echo);
    }
}

st::CollisionSegment segment_of(st::Vec2 a, st::Vec2 b, bool one_way, bool safe) {
    st::CollisionSegment s;
    s.a = a;
    s.b = b;
    s.kind = one_way ? st::SegmentKind::OneWay : st::SegmentKind::Ground;
    s.safe = safe;
    return s;
}

void read_geometry(const Value& arr, bool platforms, const st::Collision& collision, std::vector<PlayGeometryDef>& out, Diag& diag) {
    const std::string_view what = platforms ? "combat.platforms[]" : "combat.geometry[]";
    if (!arr.is_array()) {
        diag.error(arr, st::cat({what, " must be an array"}));
        return;
    }
    for (std::size_t i = 0; i < arr.size(); ++i) {
        Fields f(arr.at(i), diag, what);
        if (!f.valid()) continue;
        PlayGeometryDef d;
        d.id = f.id("id", true);
        if (platforms) {
            d.kind = PlayGeometryKind::Platform;
        } else {
            const std::int32_t k = f.choice("kind", {"door", "bridge", "wall"}, -1);
            if (k < 0) diag.error(arr.at(i), st::cat({what, ".kind must be door, bridge or wall"}));
            d.kind = k == 1 ? PlayGeometryKind::Bridge : (k == 2 ? PlayGeometryKind::Wall : PlayGeometryKind::Door);
        }
        st::Vec2 a;
        st::Vec2 b;
        const bool has_a = read_vec(f, "a", a, false);
        const bool has_b = read_vec(f, "b", b, false);
        const bool one_way = f.flag("one_way", platforms);
        const bool safe = f.flag("safe", false);
        if (has_a && has_b) {
            d.shape = segment_of(a, b, one_way, safe);
        } else if (!has_a && !has_b && !platforms) {
            // REWORK 15.25: a segment of the collision named by this id (a barrier's id survives the parser)
            const std::int32_t named = st::collision_named(collision, d.id);
            if (named < 0) {
                diag.error(arr.at(i), st::cat({what, " '", d.id, "' has no \"a\" and \"b\" and names no segment of the collision"}));
            } else {
                d.named = true;
                d.shape = collision.segments[idx(named)];
            }
        } else {
            diag.error(arr.at(i), st::cat({what, " needs both \"a\" and \"b\""}));
        }
        if (platforms) {
            const std::int32_t path = f.choice("path", {"line", "circle", "arc"}, 0);
            if (path < 0) diag.error(arr.at(i), st::cat({what, ".path must be line, circle or arc"}));
            d.path = path == 1 ? PlayPath::Circle : (path == 2 ? PlayPath::Arc : PlayPath::Line);
            if (d.path == PlayPath::Line) {
                read_vec(f, "travel", d.travel, true);
            } else {
                read_vec(f, "centre", d.centre, true);
                if (d.path == PlayPath::Arc) {
                    d.sweep_deg = f.req_num("sweep_deg");
                    if (!(std::fabs(d.sweep_deg) > 0.0f) || std::fabs(d.sweep_deg) > 360.0f) {
                        diag.error(arr.at(i), st::cat({what, ".sweep_deg must be non-zero and at most 360"}));
                    }
                } else {
                    d.clockwise = f.flag("clockwise", false);
                }
                const st::Vec2 mid = (d.shape.a + d.shape.b) * 0.5f;
                if (has_a && has_b && st::length(mid - d.centre) < 0.05f) {
                    diag.error(arr.at(i), st::cat({what, ": its middle must lie away from its centre (the path's radius)"}));
                }
            }
            d.period_steps = f.int32("period_steps", 0);
            d.phase_steps = f.int32("phase_steps", 0);
            if (d.period_steps < 2) diag.error(arr.at(i), st::cat({what, ".period_steps must be 2 or more"}));
            if (d.phase_steps < 0) diag.error(arr.at(i), st::cat({what, ".phase_steps must not be negative"}));
        } else {
            d.plate = f.id("plate", false);
            d.button = f.id("button", false);
            const std::string ability = f.str("ability", "");
            if (!ability.empty()) {
                st::AbilityId owned = st::AbilityId::EmberDash;
                if (st::ability_from_key(ability, owned)) {
                    d.ability = static_cast<std::int32_t>(owned);
                } else {
                    diag.error(arr.at(i), st::cat({what, ".ability '", ability, "' is none of ember_dash, sun_slam, echo_cut, slow_parry, seal"}));
                }
            }
            // (a door or a bridge names its plate, button or ability, or a Memory Bell names it: check_play)
        }
        f.opt("about");
        f.finish();
        if (has_a && has_b && !st::collision_segment_usable(d.shape)) diag.error(arr.at(i), st::cat({what, ": a zero-length segment"}));
        out.push_back(d);
    }
}

// The region holding x (-1 none).
std::int32_t region_of(const std::vector<PlayRegion>& regions, float x) {
    for (std::size_t i = 0; i < regions.size(); ++i) {
        if (x >= regions[i].x0 && x <= regions[i].x1) return static_cast<std::int32_t>(i);
    }
    return -1;
}

void check_play(const Value& root, PlayChapter& c, const st::StrikeWorld& world, Diag& diag) {
    // regions: unique ids, no overlap; every placed thing inside one
    for (std::size_t i = 0; i < c.regions.size(); ++i) {
        for (std::size_t j = i + 1; j < c.regions.size(); ++j) {
            if (c.regions[i].id == c.regions[j].id) diag.error(root, st::cat({"regions: the id '", c.regions[i].id, "' is used twice"}));
            if (c.regions[i].x0 <= c.regions[j].x1 && c.regions[j].x0 <= c.regions[i].x1) {
                diag.error(root, st::cat({"regions: '", c.regions[i].id, "' and '", c.regions[j].id, "' overlap"}));
            }
        }
        if (!c.regions[i].seam.empty()) {
            bool found = false;
            for (const PlaySeam& s : c.seams) found = found || s.id == c.regions[i].seam;
            if (!found) diag.error(root, st::cat({"regions: '", c.regions[i].id, "' names the seam '", c.regions[i].seam, "', which does not exist"}));
        }
    }
    for (const PlaySeam& s : c.seams) {
        if (s.dungeon.empty()) continue;
        const std::int32_t r = [&]() {
            for (std::size_t i = 0; i < c.regions.size(); ++i) {
                if (c.regions[i].id == s.dungeon) return static_cast<std::int32_t>(i);
            }
            return -1;
        }();
        if (r < 0) {
            diag.error(root, st::cat({"seams: '", s.id, "' opens the region '", s.dungeon, "', which does not exist"}));
        } else if (c.regions[idx(r)].seam != s.id) {
            diag.error(root, st::cat({"seams: '", s.id, "' opens '", s.dungeon, "', but that region's \"seam\" is not it"}));
        }
    }
    if (!c.regions.empty()) {
        auto inside = [&](float x, std::string_view what, std::string_view id) {
            if (region_of(c.regions, x) < 0) diag.error(root, st::cat({what, " '", id, "' lies in no region"}));
        };
        for (const st::FoeSpawn& s : c.layout.foes) inside(s.home.x, "combat.foes", s.id);
        for (const st::BreakableSpawn& s : c.layout.breakables) inside(s.at.x, "combat.breakables", s.id);
        for (const st::HazardSpawn& s : c.layout.hazards) inside(0.5f * (s.box.lo.x + s.box.hi.x), "combat.hazards", s.id);
        for (const st::BulbSpawn& s : c.layout.bulbs) inside(s.at.x, "combat.bulbs", s.id);
        std::vector<std::int32_t> arena_regions;
        for (const st::ArenaDef& a : c.arenas) {
            const std::int32_t r = region_of(c.regions, 0.5f * (a.x0 + a.x1));
            if (r < 0) {
                diag.error(root, st::cat({"combat: the arena of '", a.keeper, "' lies in no region"}));
                continue;
            }
            for (const std::int32_t o : arena_regions) {
                if (o == r) diag.error(root, st::cat({"combat: two arenas in the region '", c.regions[idx(r)].id, "' (one each)"}));
            }
            arena_regions.push_back(r);
        }
    } else if (c.arenas.size() > 1) {
        diag.error(root, "combat: a keeper's and a guardian's arena need two regions (\"regions\")");
    }
    // ids unique per kind (records and the view name things by them)
    auto unique = [&](const std::vector<std::string>& ids, std::string_view what) {
        for (std::size_t i = 0; i < ids.size(); ++i) {
            for (std::size_t j = i + 1; j < ids.size(); ++j) {
                if (ids[i] == ids[j]) diag.error(root, st::cat({what, ": the id '", ids[i], "' is used twice"}));
            }
        }
    };
    std::vector<std::string> ids;
    for (const st::FoeSpawn& s : c.layout.foes) ids.push_back(s.id);
    unique(ids, "combat.foes");
    ids.clear();
    for (const st::BreakableSpawn& s : c.layout.breakables) ids.push_back(s.id);
    unique(ids, "combat.breakables");
    ids.clear();
    for (const PlayGeometryDef& g : c.geometry) ids.push_back(g.id);
    unique(ids, "combat.geometry and platforms");
    ids.clear();
    for (const st::LokumPlate& p : c.plates) ids.push_back(p.id);
    for (const st::LokumButton& b : c.buttons) ids.push_back(b.id);
    for (const st::LokumButton& b : c.echo_buttons) ids.push_back(b.id);
    unique(ids, "combat.plates and buttons");
    ids.clear();
    for (const PlaySeam& s : c.seams) ids.push_back(s.id);
    unique(ids, "seams");
    // a Memory Bell's bridge: a bridge row, there while she owns the bell's ability (engineer B)
    for (const PlayRegion& r : c.regions) {
        if (!r.bell.present || r.bell.bridge.empty()) continue;
        bool found = false;
        for (PlayGeometryDef& g : c.geometry) {
            if (g.id != r.bell.bridge) continue;
            found = true;
            if (g.kind != PlayGeometryKind::Bridge) {
                diag.error(root, st::cat({"regions '", r.id, "': the bell's bridge '", g.id, "' is not a bridge"}));
            } else if (g.ability >= 0 && g.ability != static_cast<std::int32_t>(r.bell.ability)) {
                diag.error(root, st::cat({"regions '", r.id, "': the bell's bridge '", g.id, "' names another ability"}));
            } else {
                g.ability = static_cast<std::int32_t>(r.bell.ability);
            }
        }
        if (!found) diag.error(root, st::cat({"regions '", r.id, "': the bell's bridge '", r.bell.bridge, "' is no combat.geometry row"}));
    }
    for (const PlayGeometryDef& g : c.geometry) {
        if ((g.kind == PlayGeometryKind::Door || g.kind == PlayGeometryKind::Bridge) && g.plate.empty() && g.button.empty() && g.ability < 0) {
            diag.error(root, st::cat({"combat.geometry '", g.id, "': a door or a bridge names its \"plate\", \"button\" or \"ability\" (or a bell names it)"}));
        }
    }
    // what a door or a bridge names
    for (const PlayGeometryDef& g : c.geometry) {
        if (!g.plate.empty()) {
            bool found = false;
            for (const st::LokumPlate& p : c.plates) found = found || p.id == g.plate;
            if (!found) diag.error(root, st::cat({"combat.geometry '", g.id, "' names the plate '", g.plate, "', which does not exist"}));
        }
        if (!g.button.empty()) {
            bool found = false;
            for (const st::LokumButton& b : c.buttons) found = found || b.id == g.button;
            for (const st::LokumButton& b : c.echo_buttons) found = found || b.id == g.button;
            if (!found) diag.error(root, st::cat({"combat.geometry '", g.id, "' names the button '", g.button, "', which does not exist"}));
        }
    }
    // the keepers named exist (the compiled defaults equal combat.json: a native test proves it)
    const st::CombatData d = st::combat_defaults();
    for (const st::ArenaDef& a : c.arenas) {
        if (st::find_keeper(d, a.keeper) < 0) diag.error(root, st::cat({"combat: no keeper or guardian is called '", a.keeper, "'"}));
    }
    if (!c.tower_lamp.empty()) {
        bool found = false;
        for (const st::StrikeLamp& l : world.lamps) found = found || l.id == c.tower_lamp;
        if (!found) diag.error(root, st::cat({"combat.tower_lamp '", c.tower_lamp, "' names no lamp"}));
    }
}

// A segment present or collapsed to zero length (REWORK 15.25: disabled, never erased).
st::CollisionSegment collapsed(const st::CollisionSegment& s) {
    st::CollisionSegment c = s;
    c.b = c.a;
    c.velocity = st::Vec2{};
    return c;
}

// The index of the segment named `id`, appended (with its name) when the collision does not hold it yet.
std::int32_t ensure_segment(st::Collision& c, const std::string& id, const st::CollisionSegment& shape) {
    const std::int32_t at = st::collision_named(c, id);
    if (at >= 0 && idx(at) < c.segments.size()) return at;
    st::CollisionName n;
    n.segment = static_cast<std::int32_t>(c.segments.size());
    n.id = id;
    c.names.push_back(n);
    c.segments.push_back(shape);
    return n.segment;
}

// A platform's place along its path at the platforms' clock t: 0 at its start, 1 at the far end, there and back.
float platform_k(const PlayGeometryDef& d, std::uint32_t t) {
    const std::int64_t period = st::max_of<std::int64_t>(2, d.period_steps);
    const std::int64_t u = (static_cast<std::int64_t>(t) + st::max_of<std::int64_t>(0, d.phase_steps)) % period;
    const std::int64_t half = period / 2;
    if (u <= half) return static_cast<float>(u) / static_cast<float>(half);
    return static_cast<float>(period - u) / static_cast<float>(period - half);
}

// A circle's turn at t: 0 .. 1 of a whole turn (one a period).
float platform_turn(const PlayGeometryDef& d, std::uint32_t t) {
    const std::int64_t period = st::max_of<std::int64_t>(2, d.period_steps);
    const std::int64_t u = (static_cast<std::int64_t>(t) + st::max_of<std::int64_t>(0, d.phase_steps)) % period;
    return static_cast<float>(u) / static_cast<float>(period);
}

// Whether a door is open or a bridge there by what holds it: a plate Lokum sits on, a pressed button (his shell's or one her
// echo struck), an ability she owns.
bool geometry_held(const PlayGeometryDef& d, const st::LokumWorld& lw, const std::vector<st::LokumButton>& echo_buttons, const st::Gear& gear) {
    bool held = false;
    for (const st::LokumPlate& p : lw.plates) held = held || (p.held && !d.plate.empty() && p.id == d.plate);
    for (const st::LokumButton& b : lw.buttons) held = held || (b.pressed && !d.button.empty() && b.id == d.button);
    for (const st::LokumButton& b : echo_buttons) held = held || (b.pressed && !d.button.empty() && b.id == d.button);
    if (d.ability >= 0 && d.ability < static_cast<std::int32_t>(st::ability_count)) {
        held = held || st::gear_has_ability(gear, static_cast<st::AbilityId>(d.ability));
    }
    return held;
}

void calm_her(st::LaleCombat& her) {
    // a placement (a door, the last lamp) ends whatever fight act she was in (never her light: it comes only awake)
    if (her.act == st::HerAct::LightOut) return;
    her.act = st::HerAct::Free;
    her.act_steps = 0;
    her.move = st::StrikeMove::None;
    her.down_steps = 0;
    her.nudge_left = 0;
    her.nudge_per_step = 0.0f;
    her.focus_drained = 0.0f;
    her.parry_extra_left = 0;
    her.held_strike_age = -1;
    her.held_jump_age = -1;
    her.wave_press_age = -1;
    her.lock_left = 0;
}

}  // namespace play_detail

// =================================================================================================
// The chapter's data
// =================================================================================================

void read_probe_play(const st::json::Value& root, st::Collision& collision, st::StrikeWorld& world, PlayChapter& out,
                     st::json::Diag& diag) {
    using play_detail::Value;
    out = PlayChapter{};
    if (const Value* ch = root.find("chapter")) {
        if (ch->is_number()) {
            const double v = ch->as_double(0.0);
            if (v >= 1.0 && v <= 5.0 && v == std::floor(v)) out.chapter = static_cast<std::int32_t>(v);
        }
    }
    if (const Value* u = root.find("updrafts")) play_detail::read_updrafts(*u, out.updrafts, diag);
    if (const Value* s = root.find("seams")) play_detail::read_seams(*s, out.seams, diag);
    if (const Value* t = root.find("townsperson")) play_detail::read_townsperson(*t, out.townsperson, diag);
    if (const Value* r = root.find("regions")) play_detail::read_regions(*r, world, out.regions, diag);
    if (const Value* cb = root.find("combat")) {
        play_detail::Fields f(*cb, diag, "combat");
        if (f.valid()) {
            out.present = true;
            const std::int32_t seed = f.int32("seed", 1);
            if (seed < 0) diag.error(*cb, "combat.seed must not be negative");
            out.seed = static_cast<std::uint64_t>(st::max_of(0, seed));
            out.view_half = f.num("view_half", out.view_half);
            if (!(out.view_half > 0.0f)) diag.error(*cb, "combat.view_half must be positive");
            if (const Value* lv = f.opt("lokum")) {
                play_detail::Fields lf(*lv, diag, "combat.lokum");
                if (lf.valid()) {
                    out.has_lokum = play_detail::read_vec(lf, "at", out.lokum_at, true);
                    play_detail::read_hour(lf, "lokum_hour", out.lokum_hour, "combat.lokum");
                    lf.opt("about");
                    lf.finish();
                }
            }
            // the layout's own sections, read by the core's parser (st_combat parse_combat_layout)
            Value lay = Value::object();
            for (const std::string_view key : {std::string_view("foes"), std::string_view("breakables"), std::string_view("hazards"),
                                               std::string_view("bulbs"), std::string_view("arena")}) {
                if (const Value* v = f.opt(key)) lay.set(key, *v);
            }
            if (st::parse_combat_layout(lay, out.layout, diag) && out.layout.has_arena) out.arenas.push_back(out.layout.arena);
            if (const Value* g = f.opt("guardian")) {
                Value one = Value::object();
                one.set("arena", *g);
                st::CombatLayout tmp;
                if (st::parse_combat_layout(one, tmp, diag) && tmp.has_arena) out.arenas.push_back(tmp.arena);
            }
            if (const Value* v = f.opt("ground_lamps")) play_detail::read_ground_lamps(*v, world, out.ground_lamps, diag);
            if (const Value* v = f.opt("plates")) {
                std::vector<std::string> ids;
                std::vector<st::Box2> boxes;
                play_detail::read_boxes(*v, "combat.plates[]", ids, boxes, diag, nullptr);
                for (std::size_t i = 0; i < ids.size(); ++i) {
                    st::LokumPlate p;
                    p.id = ids[i];
                    p.box = boxes[i];
                    out.plates.push_back(p);
                }
            }
            if (const Value* v = f.opt("buttons")) {
                std::vector<std::string> ids;
                std::vector<st::Box2> boxes;
                std::vector<bool> echo;
                play_detail::read_boxes(*v, "combat.buttons[]", ids, boxes, diag, &echo);
                for (std::size_t i = 0; i < ids.size(); ++i) {
                    st::LokumButton b;
                    b.id = ids[i];
                    b.box = boxes[i];
                    // "echo": true: pressed by her echo (Yanki Kesmesi), never by Lokum's shell (not his world's)
                    (i < echo.size() && echo[i] ? out.echo_buttons : out.buttons).push_back(b);
                }
            }
            if (const Value* v = f.opt("geometry")) play_detail::read_geometry(*v, false, collision, out.geometry, diag);
            if (const Value* v = f.opt("platforms")) play_detail::read_geometry(*v, true, collision, out.geometry, diag);
            if (const Value* v = f.opt("teach")) play_detail::read_teach(*v, out.teach, diag);
            out.tower_lamp = f.id("tower_lamp", false);
            f.opt("about");
            f.finish();
        }
    }
    play_detail::check_play(root, out, world, diag);
}

std::uint64_t play_chapter_hash(const PlayChapter& c) {
    play_detail::Fnv d;
    d.put(c.present ? 1 : 0);
    d.put(c.chapter);
    d.u64(c.seed);
    d.put(c.has_lokum ? 1 : 0);
    d.v2(c.lokum_at);
    d.put(c.lokum_hour);
    d.bits(c.view_half);
    d.put(static_cast<std::int64_t>(c.layout.foes.size()));
    for (const st::FoeSpawn& s : c.layout.foes) {
        d.text(s.id);
        d.put(static_cast<std::int64_t>(s.kind));
        d.put(s.elder ? 1 : 0);
        d.v2(s.home);
        d.bits(s.patrol_lo);
        d.bits(s.patrol_hi);
        d.put(s.hour_min);
        d.put(s.fragment ? 1 : 0);
        d.put(s.pair);
        d.bits(s.health);
    }
    d.put(static_cast<std::int64_t>(c.layout.breakables.size()));
    for (const st::BreakableSpawn& s : c.layout.breakables) {
        d.text(s.id);
        d.put(static_cast<std::int64_t>(s.kind));
        d.v2(s.at);
        d.v2(s.size);
        d.put(s.loot);
        if (s.charm >= 0) {   // folded only where used (engineer B): a probe without it keeps its hash
            d.put(1005);
            d.put(s.charm);
        }
    }
    d.put(static_cast<std::int64_t>(c.layout.hazards.size()));
    for (const st::HazardSpawn& s : c.layout.hazards) {
        d.text(s.id);
        d.v2(s.box.lo);
        d.v2(s.box.hi);
        d.bits(s.damage);
        d.put(s.pogoable ? 1 : 0);
    }
    d.put(static_cast<std::int64_t>(c.layout.bulbs.size()));
    for (const st::BulbSpawn& s : c.layout.bulbs) {
        d.text(s.id);
        d.v2(s.at);
        d.bits(s.radius);
    }
    d.put(static_cast<std::int64_t>(c.arenas.size()));
    for (const st::ArenaDef& a : c.arenas) {
        d.text(a.keeper);
        d.bits(a.x0);
        d.bits(a.x1);
        d.bits(a.floor_y);
        d.bits(a.enter_x);
        d.v2(a.keeper_home);
        d.put(a.requires_ability);
        if (a.has_enter_y) {   // folded only where used (engineer B): a probe without it keeps its hash
            d.put(1004);
            d.bits(a.enter_y0);
            d.bits(a.enter_y1);
        }
        d.put(static_cast<std::int64_t>(a.updrafts.size()));
        for (const st::ArenaUpdraft& u : a.updrafts) {
            d.bits(u.x0);
            d.bits(u.x1);
            d.bits(u.top_y);
            d.bits(u.up_speed);
            d.bits(u.accel);
        }
    }
    d.put(static_cast<std::int64_t>(c.plates.size()));
    for (const st::LokumPlate& p : c.plates) {
        d.text(p.id);
        d.v2(p.box.lo);
        d.v2(p.box.hi);
    }
    d.put(static_cast<std::int64_t>(c.buttons.size()));
    for (const st::LokumButton& b : c.buttons) {
        d.text(b.id);
        d.v2(b.box.lo);
        d.v2(b.box.hi);
    }
    if (!c.echo_buttons.empty()) {   // folded only where used (the repair after the review): a probe without them keeps its hash
        d.put(1006);
        d.put(static_cast<std::int64_t>(c.echo_buttons.size()));
        for (const st::LokumButton& b : c.echo_buttons) {
            d.text(b.id);
            d.v2(b.box.lo);
            d.v2(b.box.hi);
        }
    }
    d.put(static_cast<std::int64_t>(c.geometry.size()));
    for (const PlayGeometryDef& g : c.geometry) {
        d.text(g.id);
        d.put(static_cast<std::int64_t>(g.kind));
        d.v2(g.shape.a);
        d.v2(g.shape.b);
        d.put(static_cast<std::int64_t>(g.shape.kind));
        d.put(g.named ? 1 : 0);
        d.text(g.plate);
        d.text(g.button);
        d.v2(g.travel);
        d.put(g.period_steps);
        d.put(g.phase_steps);
        // engineer B's additions are folded only where used: a probe without them keeps its hash (records name it)
        if (g.ability >= 0) {
            d.put(1001);
            d.put(g.ability);
        }
        if (g.path != PlayPath::Line) {
            d.put(1002);
            d.put(static_cast<std::int64_t>(g.path));
            d.v2(g.centre);
            d.bits(g.sweep_deg);
            d.put(g.clockwise ? 1 : 0);
        }
    }
    d.put(static_cast<std::int64_t>(c.regions.size()));
    for (const PlayRegion& r : c.regions) {
        d.text(r.id);
        d.bits(r.x0);
        d.bits(r.x1);
        d.v2(r.entry);
        d.put(r.has_door ? 1 : 0);
        d.v2(r.door);
        d.bits(r.door_reach);
        d.bits(r.door_reach_up);
        d.text(r.seam);
        d.put(r.entry_checkpoint ? 1 : 0);
        if (r.bell.present) {
            d.put(1003);
            d.text(r.bell.point);
            d.put(r.bell.point_index);
            d.v2(r.bell.at);
            d.put(static_cast<std::int64_t>(r.bell.ability));
            d.put(r.bell.cores);
            d.text(r.bell.bridge);
            d.bits(r.bell.reach);
            d.bits(r.bell.reach_up);
        }
    }
    d.put(static_cast<std::int64_t>(c.seams.size()));
    for (const PlaySeam& s : c.seams) {
        d.text(s.id);
        d.v2(s.at);
        d.text(s.dungeon);
        d.bits(s.reach);
        d.bits(s.reach_up);
    }
    d.put(c.townsperson.present ? 1 : 0);
    d.bits(c.townsperson.x);
    d.bits(c.townsperson.talk_range);
    d.put(static_cast<std::int64_t>(c.updrafts.size()));
    for (const st::ArenaUpdraft& u : c.updrafts) {
        d.bits(u.x0);
        d.bits(u.x1);
        d.bits(u.top_y);
        d.bits(u.up_speed);
        d.bits(u.accel);
    }
    d.text(c.tower_lamp);
    return d.h;
}

bool play_gate_point(const PlayChapter& c, const st::Collision& collision, st::Vec2& out) {
    if (c.has_gate) {
        out = c.gate;
        return true;
    }
    // as the lab and the shell searched before (the rightmost low safe floor, less 0.85 m), inside the street region
    // when the chapter has regions (a dungeon lies apart), with no x limit (the old x < 160 m went: 150 - 180 m chapters)
    float lo = -1.0e9f;
    float hi = 1.0e9f;
    for (const PlayRegion& r : c.regions) {
        if (r.seam.empty()) {
            lo = r.x0;
            hi = r.x1;
            break;
        }
    }
    float gate_x = -1.0e9f;
    float gate_y = 0.0f;
    for (const st::CollisionSegment& seg : collision.segments) {
        if (seg.kind == st::SegmentKind::Ground && seg.safe && seg.a.y < 3.5f && std::fabs(seg.a.y - seg.b.y) < 0.08f &&
            st::collision_segment_usable(seg)) {
            const float mx = st::max_of(seg.a.x, seg.b.x);
            if (mx > gate_x && mx >= lo && mx <= hi) {
                gate_x = mx;
                gate_y = seg.a.y;
            }
        }
    }
    if (gate_x < -1.0e8f) return false;
    out = st::Vec2{gate_x - 0.85f, gate_y};
    return true;
}

void apply_play_updraft(st::BodyMotion& body, const st::ArenaUpdraft& u) {
    if (body.phase != st::BodyPhase::Airborne) return;
    if (body.pos.x < u.x0 || body.pos.x > u.x1 || body.pos.y > u.top_y) return;
    if (body.vel.y < u.up_speed) body.vel.y = st::min_of(u.up_speed, body.vel.y + u.accel * st::body_step_dt);
}

// =================================================================================================
// The loop
// =================================================================================================

LabPlay::LabPlay() {
    data_ = st::combat_defaults();
    lokum_t_ = st::lokum_defaults();
    gear_t_ = st::gear_defaults();
    refresh_mods();
}

void LabPlay::set_data(const st::CombatData& data, const st::LokumTuning& lokum, const st::GearTuning& gear) {
    data_ = data;
    lokum_t_ = lokum;
    gear_t_ = gear;
    refresh_mods();
}

bool LabPlay::set_data_texts(std::string_view combat_json, std::string_view gear_json, std::vector<std::string>& messages) {
    bool ok = true;
    st::CombatData d = data_;
    st::LokumTuning lt = lokum_t_;
    st::GearTuning gt = gear_t_;
    st::CombatReport r;
    if (!combat_json.empty()) {
        if (!st::parse_combat(combat_json, d, r)) ok = false;
        if (!st::parse_lokum(combat_json, lt, r)) ok = false;
    }
    if (!gear_json.empty() && !st::parse_gear(gear_json, gt, r)) ok = false;
    for (const std::string& e : r.errors) messages.push_back(e);
    for (const std::string& w : r.warnings) messages.push_back(w);
    if (ok) set_data(d, lt, gt);
    return ok;
}

void LabPlay::set_gear(const st::Gear& g) {
    gear_ = g;
    refresh_mods();
    geometry_dirty_ = true;   // a door opened or a bridge woken by an ability follows at the next step
    sparks_seen_ = g.wallet.sparks;   // (presentation: a gear set from outside is no change to show)
}

std::uint64_t LabPlay::seed() const { return seed_override_ != 0 ? seed_override_ : chapter_.seed; }

void LabPlay::refresh_mods() {
    mods_ = st::gear_mods(gear_, gear_t_);
    shell_ = st::gear_shell(gear_, gear_t_);
}

std::int32_t LabPlay::region_at(float x) const {
    for (std::size_t i = 0; i < region_defs_.size(); ++i) {
        if (x >= region_defs_[i].x0 && x <= region_defs_[i].x1) return static_cast<std::int32_t>(i);
    }
    return -1;
}

const PlayRegion& LabPlay::region_def(std::int32_t i) const {
    const std::size_t k = i >= 0 && static_cast<std::size_t>(i) < region_defs_.size() ? static_cast<std::size_t>(i) : 0u;
    return region_defs_[k];
}

const PlayRegionState& LabPlay::region_state(std::int32_t i) const {
    const std::size_t k = i >= 0 && static_cast<std::size_t>(i) < regions_.size() ? static_cast<std::size_t>(i) : 0u;
    return regions_[k];
}

const st::CombatWorld& LabPlay::world() const { return region_state(region_).world; }

std::int32_t LabPlay::geometry_index(std::string_view id) const {
    for (std::size_t i = 0; i < geometry_.size(); ++i) {
        if (geometry_[i].id == id) return static_cast<std::int32_t>(i);
    }
    return -1;
}

float LabPlay::camera_x_lo(float strip_lo) const {
    if (!begun_ || chapter_.regions.empty()) return strip_lo;
    return region_def(region_).camera_x_lo;
}

float LabPlay::camera_x_hi(float strip_hi) const {
    if (!begun_ || chapter_.regions.empty()) return strip_hi;
    return region_def(region_).camera_x_hi;
}

void LabPlay::begin(const PlayChapter& chapter, st::Collision& collision, st::Vec2 start) {
    chapter_ = chapter;
    region_defs_ = chapter.regions;
    if (region_defs_.empty()) {
        PlayRegion all;   // one region over the whole strip (its camera clamp: the strip's)
        all.x0 = -1.0e9f;
        all.x1 = 1.0e9f;
        all.entry = start;
        region_defs_.push_back(all);
    }
    regions_.assign(region_defs_.size(), PlayRegionState{});
    for (std::size_t r = 0; r < region_defs_.size(); ++r) {
        const bool all = chapter.regions.empty();
        const std::vector<PlayRegion>& defs = region_defs_;
        auto mine = [&](float x) { return all || play_detail::region_of(defs, x) == static_cast<std::int32_t>(r); };
        st::CombatLayout lay;
        for (const st::FoeSpawn& s : chapter.layout.foes) {
            if (mine(s.home.x)) lay.foes.push_back(s);
        }
        for (const st::BreakableSpawn& s : chapter.layout.breakables) {
            if (mine(s.at.x)) lay.breakables.push_back(s);
        }
        for (const st::HazardSpawn& s : chapter.layout.hazards) {
            if (mine(0.5f * (s.box.lo.x + s.box.hi.x))) lay.hazards.push_back(s);
        }
        for (const st::BulbSpawn& s : chapter.layout.bulbs) {
            if (mine(s.at.x)) lay.bulbs.push_back(s);
        }
        for (std::size_t a = 0; a < chapter.arenas.size(); ++a) {
            if (!lay.has_arena && mine(0.5f * (chapter.arenas[a].x0 + chapter.arenas[a].x1))) {
                lay.has_arena = true;
                lay.arena = chapter.arenas[a];
                regions_[r].arena = static_cast<std::int32_t>(a);
            }
        }
        // each region its own stream (ruling 27: seeded from the chapter or the record)
        const std::uint64_t region_seed = seed() + 0x9E3779B97F4A7C15ull * static_cast<std::uint64_t>(r);
        st::combat_build(regions_[r].world, data_, lay, region_seed);
    }
    build_geometry(collision);
    refresh_mods();
    st::init_lale_combat(her_, data_, mods_, start);
    lokum_world_ = st::LokumWorld{};
    lokum_world_.plates = chapter.plates;
    lokum_world_.buttons = chapter.buttons;
    for (st::LokumPlate& p : lokum_world_.plates) p.held = false;
    for (st::LokumButton& b : lokum_world_.buttons) b.pressed = false;
    echo_buttons_ = chapter.echo_buttons;
    for (st::LokumButton& b : echo_buttons_) b.pressed = false;
    lokum_on_ = chapter.has_lokum;
    lokum_ = st::LokumState{};
    if (lokum_on_) st::init_lokum(lokum_, chapter.lokum_at, st::lokum_candle(lokum_t_, chapter.lokum_hour));
    forge_ = st::ForgePage{};
    out_.clear();
    lokum_out_.clear();
    world_steps_ = 0;
    dash_ = st::DashView{};
    dash_dir_ = 1;
    held_dash_age_ = -1;
    down_before_ = false;
    carry_interact_ = false;
    carry_back_ = false;
    carry_forge_ = false;
    engaged_ = false;
    forge_lamp_ = -1;
    report_ = PlayStepReport{};
    fx_ = {};
    fx_next_ = 0;
    sparks_seen_ = gear_.wallet.sparks;
    sparks_changed_at_ = 0;
    chapter_steps_ = 0;
    verb_uses_ = {};
    verb_learned_at_ = {};
    walk_steps_ = 0;
    begun_ = true;
    const std::int32_t r = region_at(start.x);
    region_ = r >= 0 ? r : 0;
    apply_geometry(collision);
}

void LabPlay::build_geometry(st::Collision& c) {
    geometry_.clear();
    for (std::size_t i = 0; i < chapter_.geometry.size(); ++i) {
        const PlayGeometryDef& d = chapter_.geometry[i];
        PlayGeometry g;
        g.id = d.id;
        g.kind = d.kind;
        g.shape = d.shape;
        g.def = static_cast<std::int32_t>(i);
        g.there = d.kind != PlayGeometryKind::Bridge;
        if (d.kind == PlayGeometryKind::Platform) {
            const st::Vec2 off = play_platform_offset(d, 0u);
            g.shape.a = d.shape.a + off;
            g.shape.b = d.shape.b + off;
            g.shape.velocity = st::Vec2{};
        }
        g.segment = d.named ? st::collision_named(c, d.id) : play_detail::ensure_segment(c, d.id, g.shape);
        geometry_.push_back(g);
    }
    for (std::size_t r = 0; r < regions_.size(); ++r) {
        PlayRegionState& R = regions_[r];
        if (R.arena >= 0) {
            const st::ArenaDef& a = chapter_.arenas[static_cast<std::size_t>(R.arena)];
            for (std::int32_t s = 0; s < 2; ++s) {
                PlayGeometry g;
                g.id = st::cat({"gate.", st::fmt_int(static_cast<std::int64_t>(r)), s == 0 ? ".0" : ".1"});
                g.kind = PlayGeometryKind::Gate;
                const float x = s == 0 ? a.x0 : a.x1;
                g.shape = play_detail::segment_of(st::Vec2{x, a.floor_y}, st::Vec2{x, a.floor_y + data_.keeper_framework.gate_height}, false, false);
                g.there = false;   // down until the fight begins
                g.region = static_cast<std::int32_t>(r);
                g.slot = s;
                g.segment = play_detail::ensure_segment(c, g.id, g.shape);
                R.gate_geometry[static_cast<std::size_t>(s)] = static_cast<std::int32_t>(geometry_.size());
                geometry_.push_back(g);
            }
        }
        for (std::int32_t k = 0; k < R.world.breakable_count; ++k) {
            const st::Breakable& b = R.world.breakables[play_detail::idx(k)];
            if (!b.used || b.kind != st::BreakableKind::CrackedFloor) continue;
            const std::string& bid = R.world.layout.breakables[play_detail::idx(b.layout_index)].id;
            PlayGeometry g;
            g.id = st::cat({"floor.", bid});
            g.kind = PlayGeometryKind::CrackedFloor;
            g.shape = play_detail::segment_of(st::Vec2{b.box.lo.x, b.box.hi.y}, st::Vec2{b.box.hi.x, b.box.hi.y}, false, false);
            g.there = !b.broken;
            g.region = static_cast<std::int32_t>(r);
            g.slot = k;
            g.segment = play_detail::ensure_segment(c, g.id, g.shape);
            geometry_.push_back(g);
        }
    }
}

void LabPlay::adopt_collision(st::Collision& collision) {
    if (!begun_) return;
    for (PlayGeometry& g : geometry_) {
        const bool named = g.def >= 0 && chapter_.geometry[static_cast<std::size_t>(g.def)].named;
        g.segment = named ? st::collision_named(collision, g.id) : play_detail::ensure_segment(collision, g.id, g.shape);
    }
    apply_geometry(collision);
}

void LabPlay::apply_geometry(st::Collision& c) {
    for (PlayGeometry& g : geometry_) {
        if (g.def >= 0) {
            const PlayGeometryDef& d = chapter_.geometry[static_cast<std::size_t>(g.def)];
            const bool held = play_detail::geometry_held(d, lokum_world_, echo_buttons_, gear_);
            if (d.kind == PlayGeometryKind::Door) g.there = !held;
            if (d.kind == PlayGeometryKind::Bridge) g.there = held;
            if (d.kind == PlayGeometryKind::Wall || d.kind == PlayGeometryKind::Platform) g.there = true;
        } else if (g.kind == PlayGeometryKind::CrackedFloor && g.region >= 0) {
            const st::CombatWorld& w = regions_[static_cast<std::size_t>(g.region)].world;
            g.there = !(g.slot >= 0 && g.slot < w.breakable_count && w.breakables[play_detail::idx(g.slot)].broken);
        }
        if (g.segment < 0 || static_cast<std::size_t>(g.segment) >= c.segments.size()) continue;
        c.segments[static_cast<std::size_t>(g.segment)] = g.there ? g.shape : play_detail::collapsed(g.shape);
    }
}

void LabPlay::move_platforms(st::Collision& c) {
    for (PlayGeometry& g : geometry_) {
        if (g.kind != PlayGeometryKind::Platform || g.def < 0) continue;
        const PlayGeometryDef& d = chapter_.geometry[static_cast<std::size_t>(g.def)];
        const st::Vec2 o0 = play_platform_offset(d, world_steps_ - 1u);
        const st::Vec2 o1 = play_platform_offset(d, world_steps_);
        g.shape.a = d.shape.a + o1;
        g.shape.b = d.shape.b + o1;
        // the body rides a support by its velocity (st_body: the caller moves the ends itself each step); a line's as
        // integration A wrote it (its bits are in the records' digests), a turning one's from the step's chord
        if (d.path == PlayPath::Line) {
            const float k0 = play_detail::platform_k(d, world_steps_ - 1u);
            const float k1 = play_detail::platform_k(d, world_steps_);
            g.shape.velocity = d.travel * ((k1 - k0) / st::body_step_dt);
        } else {
            g.shape.velocity = (o1 - o0) * (1.0f / st::body_step_dt);
        }
        if (g.segment >= 0 && static_cast<std::size_t>(g.segment) < c.segments.size()) c.segments[static_cast<std::size_t>(g.segment)] = g.shape;
    }
}

bool LabPlay::holds(const PlayKeys& keys) const {
    if (!begun_ || her_.act == st::HerAct::LightOut) return false;   // her wake must come (the death fade is the fight's own)
    return keys.screen || forge_.open;
}

void LabPlay::remember_fx(PlayFxKind kind, st::Vec2 at, st::Vec2 dir, float size) {
    PlayFx& f = fx_[static_cast<std::size_t>(fx_next_)];
    f.kind = kind;
    f.at = at;
    f.dir = dir;
    f.size = size;
    f.step = world_steps_;
    fx_next_ = (fx_next_ + 1) % play_fx_max;
}

void LabPlay::used(PlayVerb v) {
    const std::size_t i = static_cast<std::size_t>(v);
    if (i >= play_verb_count) return;
    ++verb_uses_[i];
    if (verb_uses_[i] == play_verb_learn_uses[i]) verb_learned_at_[i] = st::max_of(1u, chapter_steps_);
}

void LabPlay::hold(PlayStepIo& io) {
    report_ = PlayStepReport{};
    report_.held = true;
    ++chapter_steps_;
    const bool down_edge = io.body_in.down && !down_before_;
    down_before_ = io.body_in.down;
    if (!forge_.open) return;
    // the forge's page (8.2): W / S choose, Enter or a left click buys or wears, Esc or a right click closes
    st::ForgeKey key = st::ForgeKey::None;
    if (io.keys.up_pressed) {
        key = st::ForgeKey::Up;
    } else if (down_edge) {
        key = st::ForgeKey::Down;
    } else if (io.body_in.strike_pressed || io.body_in.jump_pressed) {
        key = st::ForgeKey::Confirm;
    } else if (io.body_in.cap_pressed || io.keys.forge || io.keys.interact || io.keys.back) {
        key = st::ForgeKey::Close;
    }
    if (key == st::ForgeKey::None) return;
    const st::Gear before = gear_;
    report_.forge_action = st::forge_key(forge_, gear_, gear_t_, key);
    if (!st::gear_equal(before, gear_)) {
        refresh_mods();
        report_.gear_changed = true;
    }
}

PlayInteract LabPlay::interact_now(const st::BodyMotion& body, std::int32_t* subject) const {
    PlayInteract best = PlayInteract::None;
    std::int32_t best_subject = -1;
    float best_d = 1.0e9f;
    const float x = body.pos.x;
    auto consider = [&](PlayInteract what, float d, std::int32_t s) {
        if (d < best_d) {
            best = what;
            best_d = d;
            best_subject = s;
        }
    };
    if (begun_) {
        const PlayTownsperson& t = chapter_.townsperson;
        if (t.present && std::fabs(t.x - x) <= t.talk_range && region_def(region_).seam.empty()) consider(PlayInteract::Talk, std::fabs(t.x - x), -1);
        for (std::size_t i = 0; i < chapter_.seams.size(); ++i) {
            const PlaySeam& s = chapter_.seams[i];
            const float d = std::fabs(s.at.x - x);
            if (d > s.reach || std::fabs(s.at.y - body.pos.y) > s.reach_up || region_at(s.at.x) != region_at(x)) continue;
            consider(s.dungeon.empty() ? PlayInteract::Room : PlayInteract::Enter, d, static_cast<std::int32_t>(i));
        }
        const PlayRegion& r = region_def(region_);
        if (r.has_door && std::fabs(r.door.x - x) <= r.door_reach && std::fabs(r.door.y - body.pos.y) <= r.door_reach_up) {
            consider(PlayInteract::Leave, std::fabs(r.door.x - x), region_);
        }
        // a dungeon's Memory Bell (engineer B): hung above her, within reach
        const PlayBell& b = r.bell;
        const float up = b.at.y - body.pos.y;
        if (b.present && b.point_index >= 0 && std::fabs(b.at.x - x) <= b.reach && up >= -0.5f && up <= b.reach_up) {
            consider(PlayInteract::Ring, std::fabs(b.at.x - x), region_);
        }
    }
    if (subject != nullptr) *subject = best_subject;
    return best;
}

bool LabPlay::chapter_end(const st::StrikeWorld& lamps) const {
    if (!begun_ || chapter_.tower_lamp.empty()) return false;
    bool lit = false;
    for (const st::StrikeLamp& l : lamps.lamps) lit = lit || (l.id == chapter_.tower_lamp && l.lit);
    if (!lit) return false;
    for (const PlayRegionState& R : regions_) {
        if (R.world.keeper.def < 0 || static_cast<std::size_t>(R.world.keeper.def) >= data_.keepers.size()) continue;
        if (data_.keepers[static_cast<std::size_t>(R.world.keeper.def)].kind != st::KeeperKind::Keeper) continue;
        if (!R.keeper_beaten) return false;
    }
    return true;
}

bool LabPlay::bell_ready(std::int32_t region) const {
    if (!begun_ || region < 0 || static_cast<std::size_t>(region) >= regions_.size()) return false;
    const PlayRegionState& R = regions_[static_cast<std::size_t>(region)];
    if (R.arena < 0) return true;   // no guardian to wait for
    if (R.keeper_beaten) return true;
    // beaten in an earlier sitting (the gear's chapter progress) and the bell not rung then
    const std::int32_t ch = chapter_.chapter;
    if (ch < 1 || ch > st::combat_chapters) return false;
    const st::ChapterGear& cg = gear_.chapters[static_cast<std::size_t>(ch - 1)];
    const std::int32_t def = st::find_keeper(data_, chapter_.arenas[static_cast<std::size_t>(R.arena)].keeper);
    if (def < 0) return false;
    return data_.keepers[static_cast<std::size_t>(def)].kind == st::KeeperKind::Keeper ? cg.keeper_beaten : cg.guardian_beaten;
}

void LabPlay::ring_bell(PlayStepIo& io, std::int32_t region) {
    if (region < 0 || static_cast<std::size_t>(region) >= region_defs_.size()) return;
    const PlayBell& b = region_defs_[static_cast<std::size_t>(region)].bell;
    if (!b.present) return;
    if (!bell_ready(region)) {
        report_.bell_waits = region;   // it sings; nothing is given before its guardian falls
        return;
    }
    if (st::gear_has_ability(gear_, b.ability)) return;   // rung before: it sings, nothing more
    st::gear_add_loot(gear_, gear_t_, 0, b.cores, 0);
    st::gear_grant_ability(gear_, b.ability);
    refresh_mods();
    report_.bell_rung = region;
    report_.gear_changed = true;
    apply_geometry(*io.collision);   // the Time Bridge outside wakes (a bridge row of the bell's ability)
}

void LabPlay::place_her(PlayStepIo& io, st::Vec2 feet) {
    st::BodyMotion& body = *io.body;
    const std::int32_t from = region_;
    st::end_breath(*io.breath, body, *io.strike, *io.strike_numbers, st::BreathEnd::Placed, body.step, *io.breath_events);
    st::place_body(body, feet, *io.tuning, *io.collision);   // a combat chapter keeps the step (the kindle clock)
    st::combat_interrupt_strike(*io.strike);
    play_detail::calm_her(her_);
    held_dash_age_ = -1;
    const std::int32_t r = region_at(body.pos.x);
    if (r >= 0) region_ = r;
    if (lokum_on_) {
        // beside her, behind her facing (he is never seen arriving: a placement is a cut)
        st::place_lokum(lokum_, lokum_world_, st::Vec2{body.pos.x - static_cast<float>(body.facing) * lokum_t_.follow_near, body.pos.y});
    }
    apply_geometry(*io.collision);
    if (region_ != from) {
        report_.region_from = from;
        report_.region_to = region_;
    }
    io.placed = true;
}

st::FeelFeedback LabPlay::feedback_numbers(const st::FeelFeedback& base) const {
    return st::combat_feedback_numbers(base, data_, engaged_);
}

void LabPlay::step(PlayStepIo& io, bool frozen) {
    report_ = PlayStepReport{};
    report_.frozen = frozen;
    ++chapter_steps_;
    st::BodyMotion& body = *io.body;
    const st::BodyTuning& bt = *io.tuning;
    st::Collision& collision = *io.collision;
    st::StrikeState& strike = *io.strike;
    st::BodyEvents& bev = *io.body_events;
    st::StrikeEvents& sev = *io.strike_events;
    st::BodyInput bin = io.body_in;
    down_before_ = io.body_in.down;
    st::CombatInput ci;
    ci.move = bin.move;
    ci.up = io.keys.up;
    ci.down = bin.down;
    ci.jump_pressed = bin.jump_pressed;
    ci.strike_pressed = bin.strike_pressed;
    ci.dash_pressed = bin.dash_pressed;
    ci.focus_held = io.keys.focus;
    ci.wave_pressed = io.keys.wave;
    st::LokumInput li;
    li.send_pressed = io.keys.lokum;
    // REWORK 15.6: the body's dash is the only dash. Its press reaches the body only while the fight allows a dash (a
    // strike's startup and active, focus, the wave, the slam, a hurt and her light out do not); a press made then waits
    // (as a buffered press would) and reaches the body on the first step that allows one, within the dash's buffer.
    auto gate_dash = [&](bool world_step) {
        if (world_step && held_dash_age_ >= 0 && ++held_dash_age_ > bt.p.dash_buffer_steps) held_dash_age_ = -1;
        if (!st::combat_dash_allowed(her_)) {
            if (bin.dash_pressed) held_dash_age_ = 0;
            if (body.dash_buffer_age >= 0) {
                held_dash_age_ = held_dash_age_ >= 0 ? st::min_of(held_dash_age_, body.dash_buffer_age) : body.dash_buffer_age;
                body.dash_buffer_age = -1;
            }
            bin.dash_pressed = false;
        } else if (held_dash_age_ >= 0 && world_step) {
            bin.dash_pressed = true;
            held_dash_age_ = -1;
        }
    };
    if (frozen) {
        // A8.1: nothing advances; presses go to the buffers (the fight's withheld ones too)
        st::hold_combat(her_, ci, bin);
        gate_dash(false);
        st::strike_filter_input(strike, bin);
        st::hold_body(body, bin, bt);
        st::hold_strike(strike, bin);
        if (lokum_on_) st::hold_lokum(lokum_, li);
        carry_interact_ = carry_interact_ || io.keys.interact;
        carry_back_ = carry_back_ || io.keys.back;
        carry_forge_ = carry_forge_ || io.keys.forge;
        return;
    }
    const bool interact = io.keys.interact || carry_interact_;
    const bool back = io.keys.back || carry_back_;
    const bool forge = io.keys.forge || carry_forge_;
    carry_interact_ = false;
    carry_back_ = false;
    carry_forge_ = false;
    const bool awake = her_.act != st::HerAct::LightOut;
    // E: the nearest thing, one meaning (the brief, item 4): talk, enter a seam house's dungeon, leave it
    if (interact && awake && st::body_grounded(body)) {
        std::int32_t subject = -1;
        const PlayInteract what = interact_now(body, &subject);
        report_.interact = what;
        report_.interact_subject = subject;
        if (what != PlayInteract::None) used(PlayVerb::Talk);
        if (what == PlayInteract::Talk) {
            report_.talk = true;   // the shell opens the talk (a screen: the fight holds)
        } else if (what == PlayInteract::Room) {
            report_.room = true;   // the shell opens the house's small memory room (a screen)
            report_.room_seam = subject;
        } else if (what == PlayInteract::Enter && subject >= 0) {
            const PlaySeam& s = chapter_.seams[static_cast<std::size_t>(subject)];
            for (std::size_t r = 0; r < region_defs_.size(); ++r) {
                if (region_defs_[r].id != s.dungeon) continue;
                place_her(io, region_defs_[r].entry);
                if (region_defs_[r].entry_checkpoint) {
                    // 10: dying in a dungeon wakes her at its entry
                    her_.checkpoint_lamp = -1;
                    her_.checkpoint_feet = body.pos;
                }
                return;
            }
        } else if (what == PlayInteract::Leave) {
            const PlayRegion& r = region_def(region_);
            for (const PlaySeam& s : chapter_.seams) {
                if (s.id != r.seam) continue;
                place_her(io, s.at);
                return;
            }
        } else if (what == PlayInteract::Ring) {
            ring_bell(io, subject);   // the world steps on: she stands at the bell
        }
    }
    // "Son fenere don" (the pause screen): back to the last lamp she lit, the world as it is (not a death)
    if (back && awake) {
        place_her(io, her_.checkpoint_feet);
        report_.back = true;
        return;
    }
    // U: the forge's page at a lit lamp within reach or at the townsperson (8.2); the fight holds while it is open
    if (forge && awake && !forge_.open) {
        const PlayTownsperson& t = chapter_.townsperson;
        const bool at_person = t.present && std::fabs(t.x - body.pos.x) <= t.talk_range;
        if (at_person || forge_lamp_ >= 0) {
            st::forge_open(forge_, gear_, gear_t_, at_person ? st::ForgePlace::Townsperson : st::ForgePlace::Lamp,
                           language_ == 1 ? st::ForgeLanguage::English : st::ForgeLanguage::TurkishFirst);
            report_.forge_opened = true;
            used(PlayVerb::Forge);
            return;
        }
    }

    // ---- one world step: the seam's order (Core/st_combat.h "THE SEAM") ----
    ++world_steps_;
    report_.world_step = true;
    out_.clear();
    lokum_out_.clear();
    if (geometry_dirty_) {
        apply_geometry(collision);   // set_gear: a door or a bridge held by an ability
        geometry_dirty_ = false;
    }
    move_platforms(collision);
    st::combat_before_body(her_, data_, mods_, ci, bin, body, bt, strike);
    gate_dash(true);
    st::strike_filter_input(strike, bin);
    st::step_body(body, bin, bt, collision, bev);
    // the warm columns (ruling 28): the chapter's (data, recorded), the arena's while its fight is on; the shell's
    // live one only where the chapter has none
    for (const st::ArenaUpdraft& u : chapter_.updrafts) apply_play_updraft(body, u);
    if (chapter_.updrafts.empty() && io.live_updraft != nullptr) apply_play_updraft(body, *io.live_updraft);
    PlayRegionState& R = regions_[static_cast<std::size_t>(region_)];
    if (R.arena >= 0 && st::keeper_fight_on(R.world.keeper)) {
        for (const st::ArenaUpdraft& u : chapter_.arenas[static_cast<std::size_t>(R.arena)].updrafts) apply_play_updraft(body, u);
    }
    // the body's dash as the fight sees it (REWORK 15.6)
    st::DashView dash;
    for (std::int32_t i = 0; i < bev.count && i < st::body_max_events; ++i) {
        const st::BodyEvent& e = bev.items[static_cast<std::size_t>(i)];
        if (e.kind == st::BodyEventKind::Dashed) dash.began = true;
        if (e.kind == st::BodyEventKind::DashEnded) dash.ended = true;
    }
    dash.active = body.phase == st::BodyPhase::Dash;
    if (dash.active || dash.began) dash_dir_ = body.dash_dir != 0 ? body.dash_dir : (body.facing < 0 ? -1 : 1);
    dash.dir = dash_dir_;
    if (dash.began && mods_.dash_cooldown_mult != 1.0f) {
        // Kor Pelerini: the dash's cooldown x0.7 (counted from the dash's start, as the body counts it)
        const float cd = static_cast<float>(bt.p.dash_cooldown_steps) * mods_.dash_cooldown_mult;
        body.dash_cooldown_left = st::max_of(1, static_cast<std::int32_t>(std::floor(cd + 0.5f)));
    }
    dash_ = dash;
    st::combat_after_body(her_, data_, body, bt, bev, strike, dash);
    const st::FeelStrike sp = st::combat_strike_feel(her_, data_, mods_, *io.strike_numbers);
    st::step_strike(strike, body, bin, bt, sp, *io.strike_world, bev, sev, &collision);
    if (lokum_on_) {
        st::LokumStepIn lin;
        lin.body = &body;
        lin.body_tuning = &bt;
        lin.terrain = st::terrain_of(collision, bt);
        lin.combat = &R.world;
        lin.lamps = io.strike_world;
        lin.strike_events = &sev;
        lin.view_x0 = body.pos.x - chapter_.view_half;   // a data number: records never depend on the camera
        lin.view_x1 = body.pos.x + chapter_.view_half;
        lin.input = li;
        st::step_lokum(lokum_, lokum_world_, lokum_t_, shell_, lin, lokum_out_);
        if (lokum_out_.plates_changed) apply_geometry(collision);   // doors and bridges (REWORK 15.25)
    }
    st::CombatStepIo cio;
    cio.body = &body;
    cio.body_tuning = &bt;
    cio.collision = &collision;
    cio.strike = &strike;
    cio.strike_world = io.strike_world;
    cio.strike_numbers = &sp;
    cio.body_events = &bev;
    cio.strike_events = &sev;
    cio.input = ci;
    cio.dash = dash;
    if (lokum_on_) cio.allies = st::lokum_allies(lokum_, lokum_t_, shell_, lokum_out_);
    st::step_combat(R.world, her_, data_, mods_, cio, out_);
    if (lokum_on_) st::lokum_after_combat(lokum_, shell_, out_);
    // an echo button (the content pass's request: Kyoto's gong): her echo (Yanki Kesmesi) overlapping its box presses it
    // for good; Lokum's shell never does (it is not his world's button)
    bool echo_struck = false;
    for (std::size_t b = 0; b < echo_buttons_.size(); ++b) {
        st::LokumButton& eb = echo_buttons_[b];
        for (std::size_t p = 0; p < R.world.projectiles.size() && !eb.pressed; ++p) {
            const st::Projectile& pr = R.world.projectiles[p];
            if (!pr.live || pr.kind != st::ProjectileKind::Echo || pr.faction != st::Faction::Lale) continue;
            if (!st::boxes_overlap(st::projectile_box(pr), eb.box)) continue;
            eb.pressed = true;
            report_.echo_struck = static_cast<std::int32_t>(b);
            echo_struck = true;
        }
    }
    if (echo_struck) apply_geometry(collision);
    // her strike meeting her region's Memory Bell rings it (engineer B; E rings it too, above)
    if (region_def(region_).bell.present && region_def(region_).bell.point_index >= 0) {
        for (std::int32_t i = 0; i < sev.count && i < st::strike_max_events; ++i) {
            const st::StrikeEvent& e = sev.items[static_cast<std::size_t>(i)];
            if (e.kind == st::StrikeEventKind::Contact && e.target == st::StrikeTargetKind::Bell &&
                e.point == region_def(region_).bell.point_index) {
                ring_bell(io, region_);
                break;
            }
        }
    }
    st::step_breath(*io.breath, body, bev, sev, strike, bt.p, *io.strike_numbers, *io.breath_events);
    // REWORK 15.11: an airborne hit on a foe and a pogo bounce are links of the breath (the fight marks them)
    for (std::int32_t i = 0; i < out_.events.count; ++i) {
        const st::CombatEvent& e = out_.events.items[static_cast<std::size_t>(i)];
        if (e.links_breath) st::breath_link_external(*io.breath, body, e.breath_key, e.at, e.airborne, bt.p, *io.strike_numbers, *io.breath_events);
    }
    if (io.held_cap_bonus > 0.0f) body.run_cap_bonus = st::max_of(io.held_cap_bonus, body.run_cap_bonus);
    st::FeedbackContext ctx;
    ctx.origin = st::Vec2{body.pos.x, body.pos.y + io.strike_numbers->shoulder_height};
    ctx.links = io.breath->links;
    st::feedback_strike_events(*io.fb, *io.feedback_numbers, sev, ctx);
    st::feedback_body_events(*io.fb, *io.feedback_numbers, bev, ctx);
    for (std::int32_t i = 0; i < io.breath_events->count; ++i) {
        const st::BreathEvent& be = io.breath_events->items[static_cast<std::size_t>(i)];
        if (be.kind == st::BreathEventKind::End && be.links >= 3) {
            st::feedback_play(*io.fb, *io.feedback_numbers, st::RumblePatternId::Exhale, st::RumbleCategory::Body, false, be.links, 1.0f, -1,
                              body.pos);
        }
    }
    // REWORK 15.12: the fight's hit-stop on the same step as the strike's contacts: one freeze, the longest
    if (out_.hitstop > 0) st::feedback_request_hitstop(*io.fb, out_.hitstop, out_.hitstop_vertical, -1, out_.hitstop_at);

    // presentation memory (the world view; no rule reads it)
    // the help strip's: her verbs used this step (a second's walk, a jump, Q; the strike, the dash, a parry, focus and
    // the wave from the fight's events below)
    if (st::body_grounded(body) && std::fabs(bin.move) > 0.3f && ++walk_steps_ % 120 == 0) used(PlayVerb::Move);
    for (std::int32_t i = 0; i < bev.count && i < st::body_max_events; ++i) {
        const st::BodyEvent& e = bev.items[static_cast<std::size_t>(i)];
        if (e.kind != st::BodyEventKind::TookOff) continue;
        const st::TakeoffKind k = static_cast<st::TakeoffKind>(e.detail);
        if (k == st::TakeoffKind::Jump || k == st::TakeoffKind::CoyoteJump || k == st::TakeoffKind::DoubleJump) used(PlayVerb::Jump);
    }
    if (li.send_pressed && lokum_on_) used(PlayVerb::Lokum);
    for (std::int32_t i = 0; i < out_.events.count; ++i) {
        const st::CombatEvent& e = out_.events.items[static_cast<std::size_t>(i)];
        switch (e.kind) {
            case st::CombatEventKind::MoveBegan: used(PlayVerb::Strike); break;
            case st::CombatEventKind::DashBegan: used(PlayVerb::Dash); break;
            case st::CombatEventKind::FocusBegan: used(PlayVerb::Focus); break;
            case st::CombatEventKind::WaveCast: used(PlayVerb::Wave); break;
            case st::CombatEventKind::SlamBegan: used(PlayVerb::Slam); break;   // the content pass's request: II's act 3
            case st::CombatEventKind::EchoSent: used(PlayVerb::Echo); break;    // ... and III's
            case st::CombatEventKind::SlowBegan: used(PlayVerb::Slow); break;   // IV's hour gate (stage 2b's request)
            case st::CombatEventKind::KeeperBegan: {
                // V: the seal has no key; its gate let her in once the fight behind it began (the arena that requires it)
                const PlayRegionState& here = region_state(region_);
                if (here.arena >= 0 &&
                    chapter_.arenas[static_cast<std::size_t>(here.arena)].requires_ability == static_cast<std::int32_t>(st::AbilityId::Seal)) {
                    used(PlayVerb::Seal);
                }
                break;
            }
            default: break;
        }
        switch (e.kind) {
            case st::CombatEventKind::LampRing: remember_fx(PlayFxKind::LampRing, e.at, e.dir, data_.her.lamp_ring_radius); break;
            case st::CombatEventKind::Parried:
                remember_fx(PlayFxKind::Parry, e.at, e.dir, 0.9f);
                used(PlayVerb::Parry);
                break;
            case st::CombatEventKind::Reflected: remember_fx(PlayFxKind::Reflect, e.at, e.dir, 0.7f); break;
            case st::CombatEventKind::SlamLanded: remember_fx(PlayFxKind::Slam, e.at, e.dir, data_.abilities.slam_radius); break;
            case st::CombatEventKind::FoeDied: remember_fx(PlayFxKind::FoeDied, e.at, e.dir, 0.0f); break;
            case st::CombatEventKind::Hit:
                if (e.target != st::TargetKind::Her) remember_fx(e.flag ? PlayFxKind::Kill : PlayFxKind::Hit, e.at, e.dir, 0.0f);
                break;
            default: break;
        }
    }

    // ---- the loop's side of what the fight hands back ----
    const st::Gear before = gear_;
    st::gear_add_loot(gear_, gear_t_, out_.sparks + out_.sparks_by_lokum, out_.cores, out_.fragments);
    // a charm found in a breakable (8.3: a hidden niche; engineer B): the gear owns it from now on. Broken again in a
    // later sitting (the world is laid out anew) it gives nothing more: gear_find_charm refuses an owned charm
    for (std::int32_t i = 0; i < out_.events.count; ++i) {
        const st::CombatEvent& e = out_.events.items[static_cast<std::size_t>(i)];
        if (e.kind != st::CombatEventKind::BreakableBroken || e.subject < 0 || e.subject >= R.world.breakable_count) continue;
        const st::Breakable& b = R.world.breakables[static_cast<std::size_t>(e.subject)];
        if (b.layout_index < 0 || static_cast<std::size_t>(b.layout_index) >= R.world.layout.breakables.size()) continue;
        const std::int32_t charm = R.world.layout.breakables[static_cast<std::size_t>(b.layout_index)].charm;
        if (charm >= 0 && charm < static_cast<std::int32_t>(st::charm_count) && st::gear_find_charm(gear_, static_cast<st::CharmId>(charm))) {
            report_.charm_found = charm;
        }
    }
    const std::int32_t chapter_no = chapter_.chapter;
    if (out_.checkpoint_lamp >= 0 && static_cast<std::size_t>(out_.checkpoint_lamp) < io.strike_world->lamps.size()) {
        st::gear_set_checkpoint(gear_, chapter_no, io.strike_world->lamps[static_cast<std::size_t>(out_.checkpoint_lamp)].id);
    }
    if (out_.keeper_defeated >= 0 && static_cast<std::size_t>(out_.keeper_defeated) < data_.keepers.size()) {
        R.keeper_beaten = true;
        if (data_.keepers[static_cast<std::size_t>(out_.keeper_defeated)].kind == st::KeeperKind::Keeper) {
            st::gear_mark_keeper(gear_, chapter_no);
        } else {
            st::gear_mark_guardian(gear_, chapter_no);
        }
    }
    if (!st::gear_equal(before, gear_)) {
        report_.gear_changed = true;
        refresh_mods();
    }
    if (gear_.wallet.sparks != sparks_seen_) {
        sparks_seen_ = gear_.wallet.sparks;   // the HUD shows the count for 3 s after it changes
        sparks_changed_at_ = world_steps_;
    }
    if (out_.gates_changed) {
        for (std::size_t s = 0; s < 2; ++s) {
            const std::int32_t gi = R.gate_geometry[s];
            if (gi < 0) continue;
            PlayGeometry& g = geometry_[static_cast<std::size_t>(gi)];
            const st::GateView& gv = out_.gates[s];
            g.shape.a = st::Vec2{gv.x, gv.bottom};
            g.shape.b = st::Vec2{gv.x, gv.bottom + gv.height};
            g.there = gv.solid && gv.height > 0.0f;
        }
    }
    apply_geometry(collision);   // the gates, a broken floor (REWORK 15.25)
    forge_lamp_ = out_.forge_lamp;
    engaged_ = out_.engaged;
    if (out_.respawn) {
        // 5.1, ruling 15: she wakes at the checkpoint lamp's foot; the world is not laid out again (the foes of every
        // region are back where they started, nothing she owns is lost); the fight already reset her region's world
        for (std::size_t r = 0; r < regions_.size(); ++r) {
            if (static_cast<std::int32_t>(r) != region_) st::combat_reset_after_light_out(regions_[r].world, data_);
        }
        place_her(io, out_.respawn_feet);
        report_.woke = true;
        return;
    }
    const std::int32_t now = region_at(body.pos.x);
    if (now >= 0 && now != region_) {
        report_.region_from = region_;
        report_.region_to = now;
        region_ = now;
    }
}

// ---- digests and traces ----

void LabPlay::fold_digest(std::uint64_t& h) const {
    play_detail::Fnv d;
    d.h = h;
    d.put(begun_ ? 1 : 0);
    d.put(region_);
    d.put(static_cast<std::int64_t>(world_steps_));
    // her (integers only: positions in mm, speeds in mm/s, energies and healths in thousandths)
    const st::LaleCombat& her = her_;
    d.put(her.flames);
    d.put(her.max_flames);
    d.milli(her.energy);
    d.put(static_cast<std::int64_t>(her.act));
    d.put(her.act_steps);
    d.put(static_cast<std::int64_t>(her.move));
    d.put(her.combo);
    d.put(static_cast<std::int64_t>(her.combo_until));
    d.put(her.invulnerable_left);
    d.put(her.lock_left);
    d.put(her.held_strike_age);
    d.put(her.held_jump_age);
    d.put(her.wave_press_age);
    d.put(her.down_steps);
    d.put(her.checkpoint_lamp);
    d.milli(her.checkpoint_feet.x);
    d.milli(her.checkpoint_feet.y);
    for (const std::uint8_t b : her.lamp_healed) d.put(b);
    d.put(held_dash_age_);
    d.put(dash_dir_);
    // every region's world
    for (const PlayRegionState& R : regions_) {
        const st::CombatWorld& w = R.world;
        d.u64(w.rng.state());
        d.u64(w.rng.increment());
        d.put(static_cast<std::int64_t>(w.step));
        d.put(w.slow_left);
        d.put(w.engaged ? 1 : 0);
        for (std::int32_t i = 0; i < w.foe_count; ++i) {
            const st::Foe& f = w.foes[play_detail::idx(i)];
            d.put(f.used ? 1 : 0);
            d.put(static_cast<std::int64_t>(f.mode));
            d.put(f.mode_steps);
            d.milli(f.health);
            d.milli(f.pos.x);
            d.milli(f.pos.y);
            d.put(f.facing);
            d.put(f.aware ? 1 : 0);
            d.put(static_cast<std::int64_t>(f.attack));
            d.put(f.attack_steps);
            d.put(f.armour ? 1 : 0);
            d.put(f.lamp);
        }
        std::int32_t live = 0;
        for (const st::Projectile& p : w.projectiles) {
            if (!p.live) continue;
            ++live;
            d.put(static_cast<std::int64_t>(p.kind));
            d.milli(p.pos.x);
            d.milli(p.pos.y);
            d.put(p.age);
        }
        d.put(live);
        std::int32_t sparks = 0;
        for (const st::Spark& s : w.sparks) {
            if (!s.live) continue;
            ++sparks;
            d.put(s.value);
            d.milli(s.pos.x);
            d.milli(s.pos.y);
        }
        d.put(sparks);
        for (std::int32_t i = 0; i < w.breakable_count; ++i) {
            const st::Breakable& b = w.breakables[play_detail::idx(i)];
            d.put(b.broken ? 1 : 0);
            d.milli(b.health);
        }
        const st::KeeperState& k = w.keeper;
        d.put(k.def);
        d.put(static_cast<std::int64_t>(k.stage));
        d.put(k.stage_steps);
        d.milli(k.health);
        d.milli(k.poise);
        d.milli(k.feet.x);
        d.milli(k.feet.y);
        d.put(k.attack);
        d.put(k.beat);
        d.put(R.keeper_beaten ? 1 : 0);
    }
    // Lokum
    d.put(lokum_on_ ? 1 : 0);
    if (lokum_on_) {
        d.put(static_cast<std::int64_t>(lokum_.mode));
        d.put(lokum_.mode_steps);
        d.milli(lokum_.feet.x);
        d.milli(lokum_.feet.y);
        d.put(lokum_.cooldown_left);
        d.put(lokum_.golden_left);
        d.put(lokum_.plate);
        d.put(static_cast<std::int64_t>(lokum_.slide));
        for (const st::LokumPlate& p : lokum_world_.plates) d.put(p.held ? 1 : 0);
        for (const st::LokumButton& b : lokum_world_.buttons) d.put(b.pressed ? 1 : 0);
    }
    for (const st::LokumButton& b : echo_buttons_) d.put(b.pressed ? 1 : 0);   // none in older probes: their digests stay
    // the gear (integers), the forge's page, the geometry
    d.u64(st::gear_digest(gear_));
    d.put(forge_.open ? 1 : 0);
    d.put(forge_.selected);
    for (const PlayGeometry& g : geometry_) {
        d.put(g.there ? 1 : 0);
        d.milli(g.shape.a.x);
        d.milli(g.shape.a.y);
    }
    h = d.h;
}

std::uint64_t LabPlay::exact_digest() const {
    play_detail::Fnv d;
    d.put(region_);
    d.put(static_cast<std::int64_t>(world_steps_));
    for (const PlayRegionState& R : regions_) {
        d.u64(st::combat_digest(R.world, her_));
        d.put(R.keeper_beaten ? 1 : 0);
    }
    d.u64(lokum_on_ ? st::lokum_digest(lokum_) : 0u);
    for (const st::LokumPlate& p : lokum_world_.plates) d.put(p.held ? 1 : 0);
    for (const st::LokumButton& b : lokum_world_.buttons) d.put(b.pressed ? 1 : 0);
    for (const st::LokumButton& b : echo_buttons_) d.put(b.pressed ? 1 : 0);   // none in older probes: their digests stay
    d.u64(st::gear_digest(gear_));
    d.put(forge_.open ? 1 : 0);
    d.put(forge_.selected);
    for (const PlayGeometry& g : geometry_) {
        d.put(g.there ? 1 : 0);
        d.v2(g.shape.a);
        d.v2(g.shape.b);
        d.v2(g.shape.velocity);
    }
    d.put(held_dash_age_);
    d.put(dash_dir_);
    return d.h;
}

void LabPlay::append_trace(std::string& out) const {
    out += "  play r";
    st::append_int(out, region_);
    out += ' ';
    out += forge_.open ? "forge " : "";
    // the fight's events only on a step it stepped (out_ keeps the last world step's through a freeze or a screen)
    const st::CombatOut none{};
    st::append_combat_trace(out, world(), her_, report_.world_step ? out_ : none);
    if (lokum_on_) {
        out += " | lokum ";
        st::append_lokum_trace(out, lokum_, lokum_out_);
    }
    out += " | geo ";
    for (const PlayGeometry& g : geometry_) out += g.there ? '1' : '0';
    out += '\n';
}

std::string_view play_geometry_kind_name(PlayGeometryKind k) {
    switch (k) {
        case PlayGeometryKind::Door: return "door";
        case PlayGeometryKind::Bridge: return "bridge";
        case PlayGeometryKind::Wall: return "wall";
        case PlayGeometryKind::Gate: return "gate";
        case PlayGeometryKind::CrackedFloor: return "cracked_floor";
        case PlayGeometryKind::Platform: return "platform";
    }
    return "?";
}

void play_report_merge(PlayStepReport& into, const PlayStepReport& step) {
    into.held = into.held || step.held;
    into.frozen = into.frozen || step.frozen;
    into.world_step = into.world_step || step.world_step;
    if (step.interact != PlayInteract::None) {
        into.interact = step.interact;
        into.interact_subject = step.interact_subject;
    }
    into.talk = into.talk || step.talk;
    if (step.room) {
        into.room = true;
        into.room_seam = step.room_seam;
    }
    into.forge_opened = into.forge_opened || step.forge_opened;
    if (step.forge_action != st::ForgeAction::None) into.forge_action = step.forge_action;
    into.gear_changed = into.gear_changed || step.gear_changed;
    into.woke = into.woke || step.woke;
    into.back = into.back || step.back;
    if (step.region_from >= 0 && into.region_from < 0) into.region_from = step.region_from;   // where the frame began
    if (step.region_to >= 0) into.region_to = step.region_to;                                 // where it ended
    if (step.bell_rung >= 0) into.bell_rung = step.bell_rung;
    if (step.bell_waits >= 0) into.bell_waits = step.bell_waits;
    if (step.charm_found >= 0) into.charm_found = step.charm_found;
    if (step.echo_struck >= 0) into.echo_struck = step.echo_struck;
}

std::string_view play_interact_name(PlayInteract i) {
    switch (i) {
        case PlayInteract::None: return "none";
        case PlayInteract::Talk: return "talk";
        case PlayInteract::Enter: return "enter";
        case PlayInteract::Room: return "room";
        case PlayInteract::Leave: return "leave";
        case PlayInteract::Ring: return "ring";
    }
    return "?";
}

std::string_view play_verb_key(PlayVerb v) {
    switch (v) {
        case PlayVerb::Move: return "move";
        case PlayVerb::Jump: return "jump";
        case PlayVerb::Strike: return "strike";
        case PlayVerb::Dash: return "dash";
        case PlayVerb::Parry: return "parry";
        case PlayVerb::Focus: return "focus";
        case PlayVerb::Wave: return "wave";
        case PlayVerb::Lokum: return "lokum";
        case PlayVerb::Talk: return "talk";
        case PlayVerb::Forge: return "forge";
        case PlayVerb::Slam: return "slam";
        case PlayVerb::Echo: return "echo";
        case PlayVerb::Slow: return "slow";
        case PlayVerb::Seal: return "seal";
        case PlayVerb::Count: break;
    }
    return "?";
}

bool play_verb_from_key(std::string_view key, PlayVerb& out) {
    for (std::size_t i = 0; i < play_verb_count; ++i) {
        if (play_verb_key(static_cast<PlayVerb>(i)) == key) {
            out = static_cast<PlayVerb>(i);
            return true;
        }
    }
    return false;
}

std::string_view play_path_name(PlayPath p) {
    switch (p) {
        case PlayPath::Line: return "line";
        case PlayPath::Circle: return "circle";
        case PlayPath::Arc: return "arc";
    }
    return "?";
}

st::Vec2 play_platform_offset(const PlayGeometryDef& d, std::uint32_t t) {
    if (d.path == PlayPath::Line) return d.travel * play_detail::platform_k(d, t);
    // a turning platform (engineer B): its middle on a circle about the centre, kept level; the deterministic angle
    // functions of the strike (the same bits on every platform)
    const st::Vec2 mid = (d.shape.a + d.shape.b) * 0.5f;
    const st::Vec2 r0 = mid - d.centre;
    const float radius = st::length(r0);
    const float a0 = st::det_atan2_deg(r0.y, r0.x);
    float a = a0;
    if (d.path == PlayPath::Circle) {
        const float turn = play_detail::platform_turn(d, t) * 360.0f;
        a = d.clockwise ? a0 - turn : a0 + turn;
    } else {
        a = a0 + d.sweep_deg * play_detail::platform_k(d, t);
    }
    return d.centre + st::det_dir_from_deg(a) * radius - mid;
}

}  // namespace stdemo
