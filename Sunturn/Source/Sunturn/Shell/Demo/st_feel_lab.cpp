// st_feel_lab.cpp - the feel lab strip, phase A: the strip, the update loop around st::step_body, the
// mannequin's Tier 0 poses and coat tail, the camera, the overlay, the records. See st_feel_lab.h.
//
// The strip (scene metres, +X right, +Y up; the play plane z = 0). Zone 1, the body, x 29.6 - 52.4:
//   x 29.0 - 29.6   the west end wall (6 m)
//   x 29.6 - 33.6   floor A, y 0 (the start: feet at x 30.4)                 room to run, stop and turn
//   x 33.6 - 34.0   the 0.6 m wall (a running jump clears it; a standing jump mantles it)
//   x 34.0 - 35.2   floor A, y 0
//   x 35.2 - 35.7   garden steps, 3 x 0.18 m (treads 0.25 m), walked up (step_up 0.20)
//   x 35.7 - 37.0   the terrace, y 0.54
//   x 37.0 - 38.6   the 1.2 m ledge: platform P at y 1.74 (a running jump from the terrace reaches
//                   1.49 m, 0.25 m below the lip: the mantle of 2.3)
//   x 38.6 - 41.0   the 2.4 m gap; the lower path under it, y -0.46 (a fall into it is a 2.2 m drop)
//   x 41.0 - 42.2   platform F, top 1.74, a 0.24 m slab: the lower path passes under it (1.96 m clear)
//   x 42.2          the 2.2 m drop from F onto the lower path (3.6 m of floor: a run off F lands about
//                   2 m out and rolls about 1 m)
//   x 45.8 - 47.0   a 0.6 m step block S (y 0.14); x 47.0 - 48.0 block H (y 1.14: a 1.0 m mantle)
//   x 48.0          the 1.6 m drop from H onto floor (y -0.46; 3.4 m of floor before the void)
//   x 50.2 - 51.4   the safe foothold (a paler slab) before the void
//   x 51.4 - 52.4   the void: a dark channel 5.5 m deep; entering it cuts back (A14.2)
// Zone 2 (x 52.4 - 75) and zone 3 (x 75 - 93) are flat floor at y -0.46 with white set dressing behind
// the play plane only (posts, bollards, houses: unfinished, phases B-D). The east end wall at x 93.
// Zone 1 is longer than the brief's 15 m (x 30 - 45): the drops need room for a roll and the start needs
// room to run, stop and turn before the first obstacle; zones 2 and 3 move east by the same amount.
#include "st_feel_lab.h"

#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>
#include <string_view>
#include <vector>

#include "Core/st_json.h"  // lint-allow(header): probe_feel.json and its collision (CORE_DELTA 10.2)
#include "Core/st_str.h"  // lint-allow(header): locale-free number text for the overlay and the records

namespace stdemo {

// Helpers live in a named namespace (not an anonymous one): Unreal may compile this file in one unity
// blob with the other demo files, whose helpers would clash.
namespace lab_detail {

constexpr float deg = 3.14159265f / 180.0f;
constexpr std::uint32_t record_reserve_cap = 65536u;   // entries reserved up front when a record is read
constexpr float two_pi = 6.28318531f;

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
    // std::round (a double, half away from zero) cast to int64: 64 bits on every platform. std::lround returns
    // long, which is 32 bits on MSVC (LLP64).
    void milli(float v) { put(static_cast<std::int64_t>(std::round(static_cast<double>(v) * 1000.0))); }
    void tenk(float v) { put(static_cast<std::int64_t>(std::round(static_cast<double>(v) * 10000.0))); }
    void bits(float v) { put(static_cast<std::int64_t>(replay_detail::float_bits(v))); }
};

StripBlock block(float x0, float x1, float y0, float y1, StripLook look, bool safe) {
    StripBlock b;
    b.x0 = x0;
    b.x1 = x1;
    b.y0 = y0;
    b.y1 = y1;
    b.look = look;
    b.safe = safe;
    return b;
}

StripBlock dressing(float x0, float x1, float y0, float y1, float z0, float z1, bool round) {
    StripBlock b;
    b.x0 = x0;
    b.x1 = x1;
    b.y0 = y0;
    b.y1 = y1;
    b.z0 = z0;
    b.z1 = z1;
    b.look = StripLook::Dressing;
    b.solid = false;
    b.safe = false;
    b.round = round;
    return b;
}

// The parts of [lo, hi] not covered by the intervals in `cover` (each [a, b]).
void subtract_intervals(float lo, float hi, std::vector<std::array<float, 2>>& cover,
                        std::vector<std::array<float, 2>>& out) {
    out.clear();
    // sort cover by start (few entries: insertion sort)
    for (std::size_t i = 1; i < cover.size(); ++i) {
        std::size_t j = i;
        while (j > 0 && cover[j - 1][0] > cover[j][0]) {
            const std::array<float, 2> tmp = cover[j - 1];
            cover[j - 1] = cover[j];
            cover[j] = tmp;
            --j;
        }
    }
    float cur = lo;
    for (const std::array<float, 2>& c : cover) {
        const float a = st::max_of(c[0], lo);
        const float b = st::min_of(c[1], hi);
        if (b <= a) {
            continue;
        }
        if (a > cur) {
            out.push_back({cur, a});
        }
        if (b > cur) {
            cur = b;
        }
    }
    if (hi > cur) {
        out.push_back({cur, hi});
    }
}

st::CollisionSegment segment(float ax, float ay, float bx, float by, bool safe) {
    st::CollisionSegment s;
    s.a = st::Vec2{ax, ay};
    s.b = st::Vec2{bx, by};
    s.kind = st::SegmentKind::Ground;
    s.safe = safe;
    return s;
}

bool same_bits(float a, float b) {
    return replay_detail::float_bits(a) == replay_detail::float_bits(b);
}

bool same_vec(st::Vec2 a, st::Vec2 b) {
    return same_bits(a.x, b.x) && same_bits(a.y, b.y);
}

void put_fixed(std::string& s, float v, std::int32_t decimals) {
    s += st::fmt_fixed(static_cast<double>(v), decimals);
}

void put_i(std::string& s, std::int64_t v) {
    st::append_int(s, v);
}

// "1.23 s" from steps.
void put_seconds(std::string& s, std::int64_t steps) {
    s += st::fmt_fixed(static_cast<double>(steps) / 120.0, 2);
    s += " s";
}

// SmoothDamp (critically damped spring) toward target with smooth time tau.
void smooth_damp(float& cur, float& vel, float target, float tau, float dt) {
    const float omega = 2.0f / st::max_of(tau, 0.01f);
    const float x = omega * dt;
    const float e = 1.0f / (1.0f + x + 0.48f * x * x + 0.235f * x * x * x);
    const float change = cur - target;
    const float temp = (vel + omega * change) * dt;
    vel = (vel - omega * temp) * e;
    cur = target + (change + temp) * e;
}

// A Tier 0 pose: angles in degrees. Legs and arms are measured from straight down, + = forward
// (toward the facing); a knee bends the shin back, an elbow bends the forearm forward; the torso
// leans forward by `torso`.
struct PoseDef {
    float torso = 0.0f;
    float near_thigh = 0.0f;
    float near_knee = 0.0f;
    float far_thigh = 0.0f;
    float far_knee = 0.0f;
    float near_arm = 0.0f;
    float near_elbow = 0.0f;
    float far_arm = 0.0f;
    float far_elbow = 0.0f;
};

PoseDef pose_def(float torso, float nt, float nk, float ft, float fk, float na, float ne, float fa, float fe) {
    PoseDef p;
    p.torso = torso;
    p.near_thigh = nt;
    p.near_knee = nk;
    p.far_thigh = ft;
    p.far_knee = fk;
    p.near_arm = na;
    p.near_elbow = ne;
    p.far_arm = fa;
    p.far_elbow = fe;
    return p;
}

PoseDef lerp_pose(const PoseDef& a, const PoseDef& b, float k) {
    PoseDef p;
    p.torso = st::lerp(a.torso, b.torso, k);
    p.near_thigh = st::lerp(a.near_thigh, b.near_thigh, k);
    p.near_knee = st::lerp(a.near_knee, b.near_knee, k);
    p.far_thigh = st::lerp(a.far_thigh, b.far_thigh, k);
    p.far_knee = st::lerp(a.far_knee, b.far_knee, k);
    p.near_arm = st::lerp(a.near_arm, b.near_arm, k);
    p.near_elbow = st::lerp(a.near_elbow, b.near_elbow, k);
    p.far_arm = st::lerp(a.far_arm, b.far_arm, k);
    p.far_elbow = st::lerp(a.far_elbow, b.far_elbow, k);
    return p;
}

// Directions in the local frame (x forward): a limb hanging at angle a from straight down, and the
// torso leaning by t from straight up.
st::Vec2 down_dir(float a_deg) {
    return st::Vec2{std::sin(a_deg * deg), -std::cos(a_deg * deg)};
}

st::Vec2 up_dir(float t_deg) {
    return st::Vec2{std::sin(t_deg * deg), std::cos(t_deg * deg)};
}

// Mannequin proportions (an adult of 1.70 m; Tier 0 blocking only, its look is not judged).
constexpr float hip_height = 0.92f;
constexpr float thigh_len = 0.45f;
constexpr float shin_len = 0.45f;
constexpr float torso_len = 0.50f;
constexpr float head_r = 0.115f;
constexpr float upper_arm_len = 0.29f;
constexpr float forearm_len = 0.27f;
constexpr float coat_link_len = 0.15f;
constexpr float pole_len = 1.8f;

std::string_view arc_name(st::ArcKind a) {
    switch (a) {
        case st::ArcKind::None: return "-";
        case st::ArcKind::Jump: return "jump";
        case st::ArcKind::WalkOff: return "walk_off";
        case st::ArcKind::Fixed: return "fixed";
    }
    return "?";
}

std::string_view buttons_order() {
    return "wdJjSsCcHhP";
}

std::string buttons_text(const LabInput& in) {
    std::string b;
    if (in.walk) b += 'w';
    if (in.down) b += 'd';
    if (in.jump_pressed) b += 'J';
    if (in.jump_held) b += 'j';
    if (in.strike_pressed) b += 'S';
    if (in.strike_held) b += 's';
    if (in.cap_pressed) b += 'C';
    if (in.cap_held) b += 'c';
    if (in.hands_pressed) b += 'H';
    if (in.hands_held) b += 'h';
    if (in.pad) b += 'P';
    return b.empty() ? std::string("-") : b;
}

bool read_buttons(std::string_view s, LabInput& in) {
    in.walk = false;
    in.down = false;
    in.jump_pressed = false;
    in.jump_held = false;
    in.strike_pressed = false;
    in.strike_held = false;
    in.cap_pressed = false;
    in.cap_held = false;
    in.hands_pressed = false;
    in.hands_held = false;
    in.pad = false;
    if (s == "-") {
        return true;
    }
    if (s.empty()) {
        return false;
    }
    std::size_t last = 0;
    bool first = true;
    for (char c : s) {
        const std::size_t at = buttons_order().find(c);
        if (at == std::string_view::npos || (!first && at <= last)) {
            return false;   // unknown letter, a letter twice, or out of order
        }
        first = false;
        last = at;
        switch (c) {
            case 'w': in.walk = true; break;
            case 'd': in.down = true; break;
            case 'J': in.jump_pressed = true; break;
            case 'j': in.jump_held = true; break;
            case 'S': in.strike_pressed = true; break;
            case 's': in.strike_held = true; break;
            case 'C': in.cap_pressed = true; break;
            case 'c': in.cap_held = true; break;
            case 'H': in.hands_pressed = true; break;
            case 'h': in.hands_held = true; break;
            case 'P': in.pad = true; break;
            default: return false;
        }
    }
    return true;
}

bool same_input(const LabInput& a, const LabInput& b) {
    return same_bits(a.move, b.move) && a.walk == b.walk && a.down == b.down && a.jump_held == b.jump_held &&
           a.jump_pressed == b.jump_pressed && a.strike_held == b.strike_held &&
           a.strike_pressed == b.strike_pressed && a.cap_held == b.cap_held && a.cap_pressed == b.cap_pressed &&
           a.hands_held == b.hands_held && a.hands_pressed == b.hands_pressed && a.pad == b.pad;
}

st::BodyInput body_input(const LabInput& in) {
    st::BodyInput b;
    b.move = in.move;
    b.walk = in.walk;
    b.down = in.down;
    b.jump_pressed = in.jump_pressed;
    b.jump_held = in.jump_held;
    b.strike_pressed = in.strike_pressed;
    b.strike_held = in.strike_held;
    b.cap_pressed = in.cap_pressed;
    b.cap_held = in.cap_held;
    return b;
}

bool event_kind_from(std::string_view s, st::BodyEventKind& out) {
    const st::BodyEventKind kinds[] = {
        st::BodyEventKind::TookOff,   st::BodyEventKind::Landed,          st::BodyEventKind::Rolled,
        st::BodyEventKind::RollEnded, st::BodyEventKind::Mantled,         st::BodyEventKind::MantleEnded,
        st::BodyEventKind::HeadBump,  st::BodyEventKind::CornerCorrected, st::BodyEventKind::TurnSkid,
        st::BodyEventKind::Footstep,  st::BodyEventKind::VoidCut,         st::BodyEventKind::Respawned};
    for (st::BodyEventKind k : kinds) {
        if (st::body_event_name(k) == s) {
            out = k;
            return true;
        }
    }
    return false;
}

bool valid_word(std::string_view s) {
    if (s.empty() || s.size() > 48) {
        return false;
    }
    for (char c : s) {
        const bool ok = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_' ||
                        c == '.' || c == '-' || c == '+';
        if (!ok) {
            return false;
        }
    }
    return true;
}

bool fail(ReplayError& err, std::int32_t line, std::string_view what) {
    err.line = line;
    err.message = std::string(what);
    return false;
}

std::int32_t field_index(std::string_view key) {
    for (std::size_t i = 0; i < st::feel_body_field_count(); ++i) {
        if (st::feel_body_field(i).key == key) {
            return static_cast<std::int32_t>(i);
        }
    }
    return -1;
}

// The blind choices named by a preset string ("1+4", "2", "-"): the run-up key (1 / 2) and the
// length key (3 / 4 / 5); 0 for a group the string does not name.
void choices_of(std::string_view preset, std::int32_t& runup, std::int32_t& length) {
    runup = 0;
    length = 0;
    std::size_t from = 0;
    while (from <= preset.size()) {
        const std::size_t plus = preset.find('+', from);
        const std::string_view key = preset.substr(from, plus == std::string_view::npos ? std::string_view::npos : plus - from);
        if (key == "1" || key == "2") runup = key[0] - '0';
        if (key == "3" || key == "4" || key == "5") length = key[0] - '0';
        if (plus == std::string_view::npos) break;
        from = plus + 1;
    }
}

std::string choices_text(std::int32_t runup, std::int32_t length) {
    std::string s;
    if (runup > 0) st::append_int(s, runup);
    if (length > 0) {
        if (!s.empty()) s += '+';
        st::append_int(s, length);
    }
    return s;
}

void put_tunes(std::string& s, const std::vector<FeelTune>& tunes) {
    for (const FeelTune& t : tunes) {
        s += "tune ";
        s += std::string(st::feel_body_field(static_cast<std::size_t>(t.field)).key);
        s += ' ';
        replay_detail::put_float(s, t.value);
        s += "\n";
    }
}

std::string event_line(const FeelRecordEvent& e) {
    std::string s(st::body_event_name(e.kind));
    s += " detail ";
    put_i(s, e.detail);
    s += " speed ";
    put_fixed(s, e.speed, 4);
    s += " at (";
    put_fixed(s, e.at.x, 3);
    s += ", ";
    put_fixed(s, e.at.y, 3);
    s += ") segment ";
    put_i(s, e.segment);
    return s;
}

FeelRecordEvent record_event(std::uint32_t step, const st::BodyEvent& e) {
    FeelRecordEvent r;
    r.step = step;
    r.kind = e.kind;
    r.detail = static_cast<std::int32_t>(e.detail);
    r.speed = e.speed;
    r.at = e.at;
    r.segment = e.segment;
    return r;
}

bool events_equal(const FeelRecordEvent& a, const FeelRecordEvent& b, float tolerance) {
    if (a.step != b.step || a.kind != b.kind || a.detail != b.detail || a.segment != b.segment) {
        return false;
    }
    if (tolerance <= 0.0f) {
        return same_bits(a.speed, b.speed) && same_vec(a.at, b.at);
    }
    return std::fabs(a.speed - b.speed) <= tolerance && std::fabs(a.at.x - b.at.x) <= tolerance &&
           std::fabs(a.at.y - b.at.y) <= tolerance;
}

}  // namespace lab_detail

// =================================================================================================
// The strip
// =================================================================================================
Strip default_strip() {
    using lab_detail::block;
    using lab_detail::dressing;
    Strip s;
    const StripLook c = StripLook::Chalk;
    s.blocks.push_back(block(29.0f, 29.6f, -6.0f, 6.0f, c, false));      // west end wall
    s.blocks.push_back(block(29.6f, 33.6f, -6.0f, 0.0f, c, true));       // floor A (the start)
    s.blocks.push_back(block(33.6f, 34.0f, -6.0f, 0.6f, c, false));      // the 0.6 m wall
    s.blocks.push_back(block(34.0f, 35.2f, -6.0f, 0.0f, c, true));       // floor A
    s.blocks.push_back(block(35.2f, 35.45f, -6.0f, 0.18f, c, false));    // garden step 1
    s.blocks.push_back(block(35.45f, 35.7f, -6.0f, 0.36f, c, false));    // garden step 2
    s.blocks.push_back(block(35.7f, 37.0f, -6.0f, 0.54f, c, true));      // the terrace (step 3)
    s.blocks.push_back(block(37.0f, 38.6f, -6.0f, 1.74f, c, true));      // P: the 1.2 m ledge
    s.blocks.push_back(block(38.6f, 45.8f, -6.0f, -0.46f, c, true));     // the lower path
    s.blocks.push_back(block(41.0f, 42.2f, 1.5f, 1.74f, c, true));       // F: across the 2.4 m gap
    s.blocks.push_back(block(45.8f, 47.0f, -6.0f, 0.14f, c, true));      // S: a 0.6 m step block
    s.blocks.push_back(block(47.0f, 48.0f, -6.0f, 1.14f, c, true));      // H: the 1.6 m drop
    s.blocks.push_back(block(48.0f, 50.2f, -6.0f, -0.46f, c, true));     // floor
    s.blocks.push_back(block(50.2f, 51.4f, -6.0f, -0.46f, StripLook::Foothold, true));   // the foothold
    s.blocks.push_back(block(51.4f, 52.4f, -8.0f, -6.0f, StripLook::Void, false));       // the channel floor
    s.blocks.push_back(block(52.4f, 93.0f, -6.0f, -0.46f, c, true));     // zones 2 and 3: flat floor
    s.blocks.push_back(block(93.0f, 93.6f, -6.0f, 6.0f, c, false));      // east end wall
    // Zone 2 (iron, phase B): six lamp posts, four bollards, two houses - white, behind the plane.
    const float posts[6] = {54.0f, 57.3f, 60.6f, 63.9f, 67.2f, 70.5f};
    const float post_h[6] = {2.6f, 2.2f, 2.6f, 2.1f, 2.6f, 2.2f};
    for (std::int32_t i = 0; i < 6; ++i) {
        s.blocks.push_back(dressing(posts[i] - 0.07f, posts[i] + 0.07f, -0.46f, -0.46f + post_h[i], 1.5f, 1.64f, true));
    }
    const float bollards[4] = {54.6f, 58.2f, 65.2f, 68.8f};
    for (float b : bollards) {
        s.blocks.push_back(dressing(b - 0.15f, b + 0.15f, -0.46f, 0.14f, 1.3f, 1.6f, true));
    }
    s.blocks.push_back(dressing(57.5f, 61.5f, -0.46f, 3.4f, 2.6f, 5.6f, false));
    s.blocks.push_back(dressing(71.0f, 74.5f, -0.46f, 3.6f, 2.6f, 5.6f, false));
    // Zone 3 (evening, phases C-D): two houses with door-lamp posts.
    s.blocks.push_back(dressing(77.0f, 81.0f, -0.46f, 3.8f, 2.6f, 5.6f, false));
    s.blocks.push_back(dressing(85.0f, 89.0f, -0.46f, 3.5f, 2.6f, 5.6f, false));
    s.blocks.push_back(dressing(81.6f - 0.06f, 81.6f + 0.06f, -0.46f, 1.94f, 1.6f, 1.72f, true));
    s.blocks.push_back(dressing(89.6f - 0.06f, 89.6f + 0.06f, -0.46f, 1.94f, 1.6f, 1.72f, true));

    s.start = st::Vec2{30.4f, 0.0f};
    s.zone1_x0 = 29.6f;
    s.zone1_x1 = 52.4f;
    s.zone2_x1 = 75.0f;
    s.zone3_x1 = 93.0f;
    s.gap_x0 = 38.6f;
    s.gap_x1 = 41.0f;
    s.gap_top_y = 1.74f;
    s.gap_low_y = -0.46f;
    s.camera_x_lo = 35.5f;
    s.camera_x_hi = 87.0f;
    build_strip_collision(s);
    return s;
}

void build_strip_collision(Strip& s) {
    using lab_detail::segment;
    s.collision = st::Collision();
    s.collision.plane_z = 0.0f;
    std::vector<std::array<float, 2>> cover;
    std::vector<std::array<float, 2>> pieces;
    for (std::size_t i = 0; i < s.blocks.size(); ++i) {
        const StripBlock& b = s.blocks[i];
        if (!b.solid) {
            continue;
        }
        // top: covered where another block sits on it
        cover.clear();
        for (std::size_t j = 0; j < s.blocks.size(); ++j) {
            const StripBlock& o = s.blocks[j];
            if (j != i && o.solid && o.y0 == b.y1) {
                cover.push_back({o.x0, o.x1});
            }
        }
        lab_detail::subtract_intervals(b.x0, b.x1, cover, pieces);
        for (const std::array<float, 2>& p : pieces) {
            s.collision.segments.push_back(segment(p[0], b.y1, p[1], b.y1, b.safe));
        }
        // bottom (a ceiling), skipped deep under the ground where nothing reaches
        if (b.y0 > -5.99f) {
            cover.clear();
            for (std::size_t j = 0; j < s.blocks.size(); ++j) {
                const StripBlock& o = s.blocks[j];
                if (j != i && o.solid && o.y1 == b.y0) {
                    cover.push_back({o.x0, o.x1});
                }
            }
            lab_detail::subtract_intervals(b.x0, b.x1, cover, pieces);
            for (const std::array<float, 2>& p : pieces) {
                s.collision.segments.push_back(segment(p[0], b.y0, p[1], b.y0, false));
            }
        }
        // the west and east faces: covered where a neighbour touches them
        for (std::int32_t side = 0; side < 2; ++side) {
            const float x = side == 0 ? b.x0 : b.x1;
            cover.clear();
            for (std::size_t j = 0; j < s.blocks.size(); ++j) {
                const StripBlock& o = s.blocks[j];
                const float ox = side == 0 ? o.x1 : o.x0;
                if (j != i && o.solid && ox == x) {
                    cover.push_back({o.y0, o.y1});
                }
            }
            lab_detail::subtract_intervals(b.y0, b.y1, cover, pieces);
            for (const std::array<float, 2>& p : pieces) {
                s.collision.segments.push_back(segment(x, p[0], x, p[1], false));
            }
        }
    }
    // The void: the channel between the foothold and zone 2, below the floor.
    st::CollisionBox v;
    v.lo = st::Vec2{51.4f, -6.0f};
    v.hi = st::Vec2{52.4f, -0.6f};
    s.collision.voids.push_back(v);
}

bool collision_equal(const st::Collision& a, const st::Collision& b, std::string& why) {
    using lab_detail::same_bits;
    using lab_detail::same_vec;
    if (!same_bits(a.plane_z, b.plane_z)) {
        why = "plane_z differs";
        return false;
    }
    if (a.segments.size() != b.segments.size()) {
        why = "segment count " + st::fmt_int(static_cast<std::int64_t>(a.segments.size())) + " vs " +
              st::fmt_int(static_cast<std::int64_t>(b.segments.size()));
        return false;
    }
    for (std::size_t i = 0; i < a.segments.size(); ++i) {
        const st::CollisionSegment& x = a.segments[i];
        const st::CollisionSegment& y = b.segments[i];
        if (!same_vec(x.a, y.a) || !same_vec(x.b, y.b) || x.kind != y.kind || x.safe != y.safe ||
            x.lokum_only != y.lokum_only || !same_vec(x.velocity, y.velocity)) {
            why = "segment " + st::fmt_int(static_cast<std::int64_t>(i)) + " differs";
            return false;
        }
    }
    if (a.voids.size() != b.voids.size() || a.no_vault.size() != b.no_vault.size()) {
        why = "void / no-vault box count differs";
        return false;
    }
    for (std::size_t i = 0; i < a.voids.size(); ++i) {
        if (!same_vec(a.voids[i].lo, b.voids[i].lo) || !same_vec(a.voids[i].hi, b.voids[i].hi)) {
            why = "void " + st::fmt_int(static_cast<std::int64_t>(i)) + " differs";
            return false;
        }
    }
    for (std::size_t i = 0; i < a.no_vault.size(); ++i) {
        if (!same_vec(a.no_vault[i].lo, b.no_vault[i].lo) || !same_vec(a.no_vault[i].hi, b.no_vault[i].hi)) {
            why = "no-vault box " + st::fmt_int(static_cast<std::int64_t>(i)) + " differs";
            return false;
        }
    }
    return true;
}

bool strip_equal(const Strip& a, const Strip& b, std::string& why) {
    using lab_detail::same_bits;
    if (!collision_equal(a.collision, b.collision, why)) {
        return false;
    }
    const float av[12] = {a.start.x, a.start.y, a.zone1_x0, a.zone1_x1, a.zone2_x1, a.zone3_x1,
                          a.gap_x0,  a.gap_x1,  a.gap_top_y, a.gap_low_y, a.camera_x_lo, a.camera_x_hi};
    const float bv[12] = {b.start.x, b.start.y, b.zone1_x0, b.zone1_x1, b.zone2_x1, b.zone3_x1,
                          b.gap_x0,  b.gap_x1,  b.gap_top_y, b.gap_low_y, b.camera_x_lo, b.camera_x_hi};
    for (std::int32_t i = 0; i < 12; ++i) {
        if (!same_bits(av[i], bv[i])) {
            why = "strip number " + st::fmt_int(i) + " differs";
            return false;
        }
    }
    return true;
}

std::uint64_t collision_hash(const st::Collision& c) {
    lab_detail::Fnv d;
    d.bits(c.plane_z);
    for (const st::CollisionSegment& s : c.segments) {
        d.bits(s.a.x);
        d.bits(s.a.y);
        d.bits(s.b.x);
        d.bits(s.b.y);
        d.put(static_cast<std::int64_t>(s.kind));
        d.put(s.safe ? 1 : 0);
        d.put(s.lokum_only ? 1 : 0);
        d.bits(s.velocity.x);
        d.bits(s.velocity.y);
    }
    for (const st::CollisionBox& b : c.voids) {
        d.bits(b.lo.x);
        d.bits(b.lo.y);
        d.bits(b.hi.x);
        d.bits(b.hi.y);
    }
    d.put(static_cast<std::int64_t>(c.no_vault.size()));
    return d.h;
}

bool read_probe_feel(std::string_view text, Strip& strip, LabCameraParams& camera, std::vector<std::string>& messages) {
    strip = default_strip();
    camera = LabCameraParams();
    st::json::Value root;
    st::json::ParseError pe;
    if (!st::json::parse(text, root, pe)) {
        messages.push_back(pe.format("probe_feel.json"));
        return false;
    }
    return read_probe_feel_value(root, strip, camera, messages);
}

bool read_probe_feel_value(const st::json::Value& root, Strip& strip, LabCameraParams& camera, std::vector<std::string>& messages) {
    strip = default_strip();
    camera = LabCameraParams();
    if (!root.is_object()) {
        messages.push_back("probe_feel.json: not an object");
        return false;
    }
    st::json::Diag diag("probe_feel.json");
    Strip s = default_strip();
    if (const st::json::Value* col = root.find("collision")) {
        st::Collision c;
        if (st::parse_collision(*col, c, diag)) {
            s.collision = c;
        }
    } else {
        diag.error(root, "no \"collision\" object (CORE_DELTA 10.2)");
    }
    LabCameraParams cam;
    if (const st::json::Value* lab = root.find("lab")) {
        st::json::Fields lf(*lab, diag, "lab");
        if (const st::json::Value* sv = lf.opt("strip")) {
            st::json::Fields f(*sv, diag, "lab.strip");
            float v2[2] = {s.start.x, s.start.y};
            if (f.floats("start", v2, 2, false)) {
                s.start = st::Vec2{v2[0], v2[1]};
            }
            float z1[2] = {s.zone1_x0, s.zone1_x1};
            if (f.floats("zone1", z1, 2, false)) {
                s.zone1_x0 = z1[0];
                s.zone1_x1 = z1[1];
            }
            s.zone2_x1 = f.num("zone2_x1", s.zone2_x1);
            s.zone3_x1 = f.num("zone3_x1", s.zone3_x1);
            float g[2] = {s.gap_x0, s.gap_x1};
            if (f.floats("gap", g, 2, false)) {
                s.gap_x0 = g[0];
                s.gap_x1 = g[1];
            }
            s.gap_top_y = f.num("gap_top_y", s.gap_top_y);
            s.gap_low_y = f.num("gap_low_y", s.gap_low_y);
            float cx[2] = {s.camera_x_lo, s.camera_x_hi};
            if (f.floats("camera_x", cx, 2, false)) {
                s.camera_x_lo = cx[0];
                s.camera_x_hi = cx[1];
            }
            f.finish();
        }
        if (const st::json::Value* cv = lf.opt("camera")) {
            st::json::Fields f(*cv, diag, "lab.camera");
            cam.distance = f.num("distance", cam.distance);
            cam.zone_distance = f.num("zone_distance", cam.zone_distance);
            cam.height = f.num("height", cam.height);
            cam.target_height = f.num("target_height", cam.target_height);
            cam.fov_v = f.num("fov_v", cam.fov_v);
            cam.look_walk = f.num("look_walk", cam.look_walk);
            cam.look_run = f.num("look_run", cam.look_run);
            cam.smooth_s = f.num("smooth_s", cam.smooth_s);
            cam.fstop = f.num("fstop", cam.fstop);
            cam.sensor_mm = f.num("sensor_mm", cam.sensor_mm);
            f.finish();
        }
        lf.opt("about");
        lf.finish();
    }
    std::vector<std::string> bad;
    if (st::check_collision(s.collision, bad) > 0) {
        for (const std::string& m : bad) {
            diag.error(root, "collision: " + m);
        }
    }
    for (const std::string& w : diag.warnings()) {
        messages.push_back(w);
    }
    for (const std::string& e : diag.errors()) {
        messages.push_back(e);
    }
    if (!diag.ok()) {
        return false;
    }
    strip = s;
    camera = cam;
    return true;
}

// =================================================================================================
// The stick (ACTION 2.2 Move)
// =================================================================================================
float StickShaper::shape(float x, float y, float dt) {
    if (!std::isfinite(x) || !std::isfinite(y)) {
        x = 0.0f;
        y = 0.0f;
    }
    // circular deadzone, then the length clamp (no rescale)
    const float len = std::sqrt(x * x + y * y);
    float sx = 0.0f;
    if (len >= stick_deadzone) {
        sx = len > 1.0f ? x / len : x;
    }
    const float mag = std::fabs(sx);
    const std::int32_t sign = sx > 0.0f ? 1 : (sx < 0.0f ? -1 : 0);
    // the blowback filter (a strong push to the other side during the hold is still blowback)
    const bool opposite = armed_sign_ != 0 && sign == -armed_sign_;
    if (mag >= stick_strong && !(holding_ && opposite)) {
        armed_sign_ = sign;
        holding_ = false;
        hold_left_us_ = 0;
    } else if (armed_sign_ != 0 && !holding_ && (mag < stick_released || opposite)) {
        holding_ = true;
        hold_left_us_ = stick_blowback_us;
    }
    if (holding_ && opposite) {
        sx = 0.0f;
    }
    if (holding_) {
        const float frame_dt = std::isfinite(dt) ? st::clamp_of(dt, 0.0f, 1.0f) : 0.0f;
        hold_left_us_ -= static_cast<std::int64_t>(std::round(frame_dt * 1000000.0f));   // <= 1e6: exact in float
        if (hold_left_us_ <= 0) {
            holding_ = false;
            armed_sign_ = 0;
            hold_left_us_ = 0;
        }
    }
    return sx;
}

void StickShaper::reset() {
    armed_sign_ = 0;
    holding_ = false;
    hold_left_us_ = 0;
}

float lab_move(float keys_x, float stick_x) {
    const float k = std::isfinite(keys_x) ? keys_x : 0.0f;
    const float m = std::isfinite(stick_x) ? stick_x : 0.0f;
    return st::clamp_of(k + m, -1.0f, 1.0f);
}

// =================================================================================================
// The lab
// =================================================================================================
void FeelLab::init(const Strip& strip, const st::Feel& feel, std::string_view feel_text) {
    strip_ = strip;
    feel_text_ = std::string(feel_text);
    feel_hash_ = feel.source_hash;
    restart(feel.body, feel.preset, strip.start);
}

void FeelLab::restart(const st::FeelBody& b, std::string_view preset, st::Vec2 start) {
    tuning_ = st::derive_body_tuning(b);
    preset_ = std::string(preset);
    lab_detail::choices_of(preset_, runup_choice_, length_choice_);
    body_ = st::BodyMotion();
    st::place_body(body_, start, tuning_, strip_.collision);
    steps_ = 0;
    carry_ticks_ = 0;
    pending_jump_ = false;
    pending_strike_ = false;
    pending_cap_ = false;
    pending_hands_ = false;
    pending_jump_age_ = -1;
    air_start_x_ = body_.pos.x;
    air_start_y_ = body_.pos.y;
    air_start_jump_ = false;
    measures_ = LabMeasures();
    event_count_ = 0;
    events_dropped_ = 0;
    page_.reset();
    rumble_ = RumbleOutput();
    page_item_changed_ = false;
    page_last_item_ = -1;
    page_last_playing_ = false;
    preset_flash_steps_ = 0;
    camera_switched_ = false;
    reset_presentation();
}

void FeelLab::set_strip(const Strip& strip) {
    strip_ = strip;
}

void FeelLab::reset_presentation() {
    coat_ = CoatTail();
    stride_phase_ = 0.0f;
    look_ = 0.0f;
    look_v_ = 0.0f;
    cam_vx_ = 0.0f;
    cam_vy_ = 0.0f;
    cam_x_ = st::clamp_of(body_.pos.x, strip_.camera_x_lo, strip_.camera_x_hi);
    cam_y_ = body_.pos.y;
    build_pose();
    step_coat();
    build_pose();
    step_camera(true);
}

bool FeelLab::reload_feel(std::string_view text, st::FeelReport& report) {
    st::Feel f;
    if (!st::parse_feel(text, preset_, f, report)) {
        return false;
    }
    feel_text_ = std::string(text);
    feel_hash_ = f.source_hash;
    set_body_numbers(f.body, f.preset);
    return true;
}

bool FeelLab::select_preset(std::int32_t key, st::FeelReport& report) {
    if (feel_text_.empty() || key < 1 || key > lab_choice_keys) {
        return false;
    }
    const std::string name = key <= 2 ? lab_detail::choices_text(key, length_choice_) : lab_detail::choices_text(runup_choice_, key);
    st::Feel f;
    if (!st::parse_feel(feel_text_, name, f, report)) {
        return false;
    }
    set_body_numbers(f.body, name);
    preset_flash_steps_ = 120;
    return true;
}

void FeelLab::set_body_numbers(const st::FeelBody& b, std::string_view preset) {
    tuning_ = st::derive_body_tuning(b);
    preset_ = std::string(preset);
    lab_detail::choices_of(preset_, runup_choice_, length_choice_);
    ++measures_.retunes;
    if (recorder_ != nullptr) {
        recorder_->retune(steps_, preset_.empty() ? std::string_view("-") : std::string_view(preset_), b);
    }
}

void FeelLab::set_recorder(FeelRecorder* recorder, bool auto_marks) {
    recorder_ = recorder;
    auto_marks_ = auto_marks;
}

void FeelLab::mark(std::string_view name) {
    if (recorder_ != nullptr) {
        recorder_->mark(steps_, name, lab_digest(*this));
    }
}

void FeelLab::update(float dt, const LabInput& in, const LabFrameKeys& keys) {
    camera_switched_ = false;
    page_item_changed_ = false;
    event_count_ = 0;
    events_dropped_ = 0;
    if (keys.preset >= 1 && keys.preset <= lab_choice_keys) {
        st::FeelReport report;
        select_preset(keys.preset, report);
    }
    const bool page_was_open = page_.is_open();
    RumblePageKeys pk;
    pk.toggle = keys.page_toggle;
    if (page_was_open) {
        pk.next = keys.nav_right;
        pk.prev = keys.nav_left;
        pk.play = keys.confirm || in.jump_pressed;
        pk.play_all = keys.nav_up;
        pk.floor = keys.nav_down;
    } else if (keys.nav_up) {
        zone_cam_ = !zone_cam_;
        camera_switched_ = true;
    }
    const float frame_dt = std::isfinite(dt) ? st::clamp_of(dt, 0.0f, 0.25f) : 0.0f;
    rumble_ = page_.update(frame_dt, pk);
    if (page_.is_playing() && (page_.current_item() != page_last_item_ || !page_last_playing_)) {
        page_item_changed_ = true;
    }
    page_last_item_ = page_.current_item();
    page_last_playing_ = page_.is_playing();

    // While the rumble page is open (or closes this frame) the body gets no input.
    const LabInput body_in = (page_was_open || page_.is_open()) ? LabInput() : in;
    if (body_in.jump_pressed) pending_jump_ = true;
    if (body_in.strike_pressed) pending_strike_ = true;
    if (body_in.cap_pressed) pending_cap_ = true;
    if (body_in.hands_pressed) pending_hands_ = true;

    // Integer time (lab_ticks_per_step ticks per 1/120 s step): no float drift decides a step count.
    carry_ticks_ += static_cast<std::int64_t>(std::round(frame_dt * static_cast<float>(lab_ticks_per_second)));   // <= 30000: exact in float
    std::int32_t n = 0;
    while (carry_ticks_ >= lab_ticks_per_step && n < lab_max_steps_per_update) {
        carry_ticks_ -= lab_ticks_per_step;
        ++n;
    }
    if (n == lab_max_steps_per_update && carry_ticks_ >= lab_ticks_per_step) {
        carry_ticks_ = 0;   // a frame longer than 0.25 s runs 0.25 s
    }
    for (std::int32_t i = 0; i < n; ++i) {
        LabInput si = body_in;
        si.jump_pressed = pending_jump_;
        si.strike_pressed = pending_strike_;
        si.cap_pressed = pending_cap_;
        si.hands_pressed = pending_hands_;
        pending_jump_ = false;
        pending_strike_ = false;
        pending_cap_ = false;
        pending_hands_ = false;
        step(si, true);
    }
}

void FeelLab::step(const LabInput& in, bool keep_events) {
    if (!keep_events) {
        event_count_ = 0;
        events_dropped_ = 0;
    }
    const bool was_grounded = st::body_grounded(body_);
    st::BodyEvents ev;
    bool returned = false;
    if (in.hands_pressed && body_.phase == st::BodyPhase::Grounded) {
        // E / pad B in phase A: back to the start of zone 1 (st::place_body, the core's teleport).
        st::place_body(body_, strip_.start, tuning_, strip_.collision);
        returned = true;
    } else {
        st::step_body(body_, lab_detail::body_input(in), tuning_, strip_.collision, ev);
    }
    if (trace_ != nullptr) {
        st::append_body_trace(*trace_, body_, lab_detail::body_input(in), ev);
    }
    ++steps_;
    measure_step(in, ev, returned, was_grounded);
    take_events(ev);
    if (preset_flash_steps_ > 0) {
        --preset_flash_steps_;
    }
    if (returned) {
        coat_ = CoatTail();
        build_pose();
        step_coat();
        build_pose();
        step_camera(true);
    } else {
        build_pose();
        step_coat();
        build_pose();
        step_camera(false);
    }
    if (recorder_ != nullptr) {
        recorder_->record_step(in, steps_ - 1u, ev);
        if (auto_marks_ && steps_ % lab_session_mark_steps == 0u) {
            std::string name = "t";
            st::append_int(name, static_cast<std::int64_t>(steps_ / 120u));
            name += "s";
            mark(name);
        }
    }
}

void FeelLab::take_events(const st::BodyEvents& ev) {
    for (std::int32_t i = 0; i < ev.count && i < st::body_max_events; ++i) {
        if (event_count_ < lab_max_update_events) {
            LabEvent& e = events_[static_cast<std::size_t>(event_count_)];
            e.step = steps_ - 1u;
            e.e = ev.items[static_cast<std::size_t>(i)];
            ++event_count_;
        } else {
            ++events_dropped_;
        }
    }
    events_dropped_ += ev.dropped;
}

void FeelLab::measure_step(const LabInput& in, const st::BodyEvents& ev, bool returned, bool was_grounded) {
    LabMeasures& m = measures_;
    const std::int32_t now = static_cast<std::int32_t>(steps_ - 1u);
    m.steps = steps_;
    if (runup_choice_ > 0 || length_choice_ > 0) {
        m.steps_by_choice[static_cast<std::size_t>(runup_choice_)] += runup_choice_ > 0 ? 1u : 0u;
        m.steps_by_choice[static_cast<std::size_t>(length_choice_)] += length_choice_ > 0 ? 1u : 0u;
    } else {
        m.steps_by_choice[0] += 1u;
    }
    const std::int32_t presses = (in.jump_pressed ? 1 : 0) + (in.strike_pressed ? 1 : 0) + (in.cap_pressed ? 1 : 0) +
                                 (in.hands_pressed ? 1 : 0);
    if (in.pad) {
        m.presses_pad += presses;
    } else {
        m.presses_keys += presses;
    }
    if (m.first_move_step < 0 && std::fabs(in.move) > 0.3f) {
        m.first_move_step = now;
    }
    if (m.first_input_step < 0 && (in.move != 0.0f || presses > 0 || in.jump_held || in.down || in.walk)) {
        m.first_input_step = now;
    }
    if (returned) {
        ++m.returns;
        pending_jump_age_ = -1;
    }
    // 2.3 take-off latency: a jump pressed on the ground leaves within one step.
    if (in.jump_pressed && was_grounded && pending_jump_age_ < 0 && !returned) {
        pending_jump_age_ = 0;
    } else if (pending_jump_age_ >= 0) {
        ++pending_jump_age_;
        if (pending_jump_age_ > 30) {
            pending_jump_age_ = -1;   // never answered (it was cancelled): not a latency
        }
    }
    for (std::int32_t i = 0; i < ev.count && i < st::body_max_events; ++i) {
        const st::BodyEvent& e = ev.items[static_cast<std::size_t>(i)];
        switch (e.kind) {
            case st::BodyEventKind::TookOff: {
                const st::TakeoffKind k = static_cast<st::TakeoffKind>(e.detail);
                if (k == st::TakeoffKind::Jump || k == st::TakeoffKind::CoyoteJump) {
                    if (k == st::TakeoffKind::Jump) {
                        ++m.jumps;
                    } else {
                        ++m.coyote_jumps;
                    }
                    if (m.first_jump_step < 0) {
                        m.first_jump_step = now;
                    }
                    if (pending_jump_age_ >= 0) {
                        m.max_takeoff_latency = st::max_of(m.max_takeoff_latency, pending_jump_age_);
                        pending_jump_age_ = -1;
                    }
                } else if (k == st::TakeoffKind::WalkOff) {
                    ++m.walk_offs;
                }
                air_start_x_ = e.at.x;
                air_start_y_ = e.at.y;
                air_start_jump_ = k == st::TakeoffKind::Jump || k == st::TakeoffKind::CoyoteJump;
                break;
            }
            case st::BodyEventKind::Landed: {
                const std::size_t c = st::min_of(static_cast<std::size_t>(e.detail), std::size_t(2));
                m.landings[c] += 1;
                m.max_landing_speed = st::max_of(m.max_landing_speed, e.speed);
                if (m.first_landing_step < 0) {
                    m.first_landing_step = now;
                }
                // The gate's measure: a fall from the lips into the 2.4 m gap onto the lower path.
                if (e.at.x >= strip_.gap_x0 && e.at.x <= strip_.gap_x1 + 0.25f && e.at.y < strip_.gap_low_y + 0.05f &&
                    air_start_y_ > strip_.gap_low_y + 1.0f && air_start_x_ < strip_.gap_x1) {
                    ++m.gap_falls;
                    if (air_start_jump_) {
                        ++m.gap_falls_after_jump;
                    }
                }
                if (e.at.y > strip_.gap_top_y - 0.05f && e.at.y < strip_.gap_top_y + 0.05f && e.at.x > strip_.gap_x1 - 0.3f &&
                    e.at.x < strip_.gap_x1 + 1.5f && air_start_x_ < strip_.gap_x0 + 0.5f) {
                    ++m.gap_crossings;
                }
                break;
            }
            case st::BodyEventKind::Mantled:
                ++m.mantles;
                if (e.at.x > strip_.gap_x1 - 0.3f && e.at.x < strip_.gap_x1 + 0.3f && e.at.y > strip_.gap_top_y - 0.05f &&
                    e.at.y < strip_.gap_top_y + 0.05f && air_start_x_ < strip_.gap_x0 + 0.5f) {
                    ++m.gap_crossings;
                }
                break;
            case st::BodyEventKind::MantleEnded:
                if (e.detail == 1) ++m.mantle_cancels;
                break;
            case st::BodyEventKind::Rolled: ++m.rolls; break;
            case st::BodyEventKind::RollEnded:
                if (e.detail == 1) ++m.roll_cancels;
                break;
            case st::BodyEventKind::HeadBump: ++m.head_bumps; break;
            case st::BodyEventKind::CornerCorrected: ++m.corner_corrections; break;
            case st::BodyEventKind::TurnSkid: ++m.turn_skids; break;
            case st::BodyEventKind::VoidCut: ++m.void_cuts; break;
            case st::BodyEventKind::Footstep:
            case st::BodyEventKind::Respawned:
                break;
        }
    }
    const bool idle_input = std::fabs(in.move) < 0.1f && !in.jump_held && !in.strike_held && !in.cap_held && !in.down;
    if (body_.phase == st::BodyPhase::Grounded && std::fabs(body_.vel.x) < 0.05f && idle_input) {
        ++m.steps_still;
    }
}

void FeelLab::step_coat() {
    // The anchor: the back of the pelvis (pose_.parts[0] is the pelvis; its base is the hip joint).
    const float f = static_cast<float>(body_.facing < 0 ? -1 : 1);
    const st::Vec2 anchor{pose_.parts[0].base.x - f * 0.13f, pose_.parts[0].base.y + 0.04f};
    const st::Vec2 rest = st::normalized(st::Vec2{-f * 0.28f, -1.0f});
    CoatTail& c = coat_;
    if (!c.ready) {
        for (std::int32_t i = 0; i <= lab_coat_links; ++i) {
            const float k = static_cast<float>(i) * lab_detail::coat_link_len;
            c.p[static_cast<std::size_t>(i)] = st::Vec2{anchor.x + rest.x * k, anchor.y + rest.y * k};
            c.prev[static_cast<std::size_t>(i)] = c.p[static_cast<std::size_t>(i)];
        }
        c.ready = true;
        return;
    }
    const float dt = lab_step_s;
    const st::Vec2 g{0.0f, -9.81f * dt * dt};
    c.p[0] = anchor;
    c.prev[0] = anchor;
    for (std::size_t i = 1; i < c.p.size(); ++i) {
        const st::Vec2 v = (c.p[i] - c.prev[i]) * 0.93f;
        c.prev[i] = c.p[i];
        c.p[i] = c.p[i] + v + g;
    }
    for (std::int32_t iter = 0; iter < 3; ++iter) {
        for (std::size_t i = 1; i < c.p.size(); ++i) {
            // a gentle pull toward hanging (the cloth's own stiffness), then the link length
            // (soft: the cloth gives a little, so the hem lags 2-4 frames behind a take-off, 2.3)
            const st::Vec2 want = c.p[i - 1] + rest * lab_detail::coat_link_len;
            c.p[i] = c.p[i] + (want - c.p[i]) * 0.025f;
            const st::Vec2 d = c.p[i] - c.p[i - 1];
            const float len = st::length(d);
            if (len < 1.0e-5f || !std::isfinite(len)) {
                c.p[i] = want;
            } else {
                const float k = 0.4f;
                c.p[i] = c.p[i] + d * (k * (lab_detail::coat_link_len - len) / len);
            }
        }
    }
    for (std::size_t i = 0; i < c.p.size(); ++i) {
        if (!std::isfinite(c.p[i].x) || !std::isfinite(c.p[i].y)) {
            c.ready = false;   // never reached with finite input; start the chain again next step
        }
    }
}

void FeelLab::build_pose() {
    using lab_detail::PoseDef;
    using lab_detail::down_dir;
    using lab_detail::pose_def;
    using lab_detail::up_dir;
    const st::BodyMotion& b = body_;
    const st::FeelBody& p = tuning_.p;
    const float speed = std::fabs(b.vel.x);
    LabPose& out = pose_;
    out.root = b.pos;
    out.pelvis_drop = 0.0f;

    // Tier 0 blocked poses (ACTION 9.1).
    const PoseDef idle = pose_def(3.0f, 2.0f, 4.0f, -2.0f, 4.0f, 6.0f, 12.0f, -4.0f, 14.0f);
    const PoseDef rise = pose_def(6.0f, 55.0f, 85.0f, -18.0f, 25.0f, 70.0f, 30.0f, -35.0f, 40.0f);
    const PoseDef apex = pose_def(4.0f, 30.0f, 70.0f, 5.0f, 55.0f, 45.0f, 40.0f, 15.0f, 45.0f);
    const PoseDef fall = pose_def(-2.0f, 18.0f, 30.0f, -8.0f, 18.0f, 95.0f, 25.0f, 70.0f, 30.0f);
    const PoseDef skid = pose_def(-14.0f, 34.0f, 6.0f, -12.0f, 45.0f, 40.0f, 30.0f, 25.0f, 35.0f);
    const PoseDef tuck = pose_def(35.0f, 105.0f, 130.0f, 95.0f, 130.0f, 60.0f, 80.0f, 50.0f, 80.0f);
    PoseDef d = idle;
    bool grounded_feet = true;
    float whole_rot = 0.0f;
    float hip_lift = 0.0f;   // airborne: the hip above the feet

    switch (b.phase) {
        case st::BodyPhase::Airborne: {
            grounded_feet = false;
            const float vy = b.vel.y;
            if (vy > 0.8f) {
                out.kind = PoseKind::Rise;
                d = lab_detail::lerp_pose(apex, rise, st::clamp01((vy - 0.8f) / 2.0f));
            } else if (vy < -0.8f) {
                out.kind = PoseKind::Fall;
                d = lab_detail::lerp_pose(apex, fall, st::clamp01((-vy - 0.8f) / 2.5f));
            } else {
                out.kind = PoseKind::Apex;
                d = apex;
            }
            hip_lift = lab_detail::hip_height;
            break;
        }
        case st::BodyPhase::Mantle: {
            grounded_feet = false;
            out.kind = PoseKind::Mantle;
            const float k = st::clamp01(static_cast<float>(b.phase_steps) / static_cast<float>(st::max_of(p.mantle_steps, 1)));
            const PoseDef hang = pose_def(10.0f, 10.0f, 20.0f, -5.0f, 15.0f, 165.0f, 5.0f, 160.0f, 5.0f);
            const PoseDef knee = pose_def(35.0f, 95.0f, 120.0f, 10.0f, 30.0f, 120.0f, 40.0f, 110.0f, 40.0f);
            d = lab_detail::lerp_pose(hang, knee, st::smoothstep(0.3f, 0.8f, k));
            hip_lift = lab_detail::hip_height;
            break;
        }
        case st::BodyPhase::Roll: {
            grounded_feet = false;
            out.kind = PoseKind::Roll;
            const float k = st::clamp01(static_cast<float>(b.phase_steps) / static_cast<float>(st::max_of(p.roll_steps, 1)));
            d = tuck;
            whole_rot = -360.0f * k;
            hip_lift = 0.48f;
            break;
        }
        case st::BodyPhase::VoidCut: {
            grounded_feet = false;
            out.kind = PoseKind::VoidCut;
            d = fall;
            hip_lift = lab_detail::hip_height;
            break;
        }
        case st::BodyPhase::Grounded: {
            if (b.recovery_left > 0) {
                const bool hard = b.recovery_class == st::LandingClass::Hard;
                out.kind = hard ? PoseKind::LandHard : PoseKind::LandLight;
                const float total = static_cast<float>(st::max_of(hard ? p.hard_recovery_steps : p.light_recovery_steps, 1));
                const float k = st::clamp01(static_cast<float>(b.recovery_left) / total);
                out.pelvis_drop = st::landing_pelvis_drop(p, b.last_landing_speed) * k;
                // The drop is carried by the knees (2.3: the pelvis drop carries the weight).
                const float bend = st::clamp_of(out.pelvis_drop * 420.0f, 10.0f, 110.0f);
                d = pose_def(hard ? 22.0f : 10.0f, bend * 0.6f, bend, bend * 0.45f, bend * 0.9f, hard ? 45.0f : 20.0f, 30.0f,
                             hard ? 30.0f : 10.0f, 30.0f);
            } else if (b.turn_skid_left > 0) {
                out.kind = PoseKind::Skid;
                d = skid;
            } else if (speed < 0.1f) {
                out.kind = PoseKind::Idle;
                d = idle;
            } else {
                const bool run = speed > p.walk_speed + 0.3f;
                out.kind = run ? PoseKind::Run : PoseKind::Walk;
                const float s1 = std::sin(stride_phase_);
                const float s2 = std::sin(stride_phase_ + 1.2f);
                const float amp = run ? 38.0f : 22.0f;
                const float knee = run ? 75.0f : 35.0f;
                d = pose_def(run ? 11.0f : 4.0f, amp * s1, st::max_of(0.0f, -s2) * knee + 6.0f, -amp * s1,
                             st::max_of(0.0f, s2) * knee + 6.0f, -(run ? 40.0f : 18.0f) * s1, run ? 85.0f : 20.0f,
                             (run ? 40.0f : 18.0f) * s1, run ? 85.0f : 20.0f);
            }
            break;
        }
    }
    // Walk / run cycle phase from the distance travelled (deterministic, per step).
    if (b.phase == st::BodyPhase::Grounded) {
        const float stride = st::lerp(p.footstep_walk_stride, p.footstep_run_stride,
                                      st::clamp01((speed - p.walk_speed) / st::max_of(p.run_speed - p.walk_speed, 0.1f)));
        stride_phase_ += speed * lab_step_s * lab_detail::two_pi / st::max_of(2.0f * stride, 0.2f);
        if (stride_phase_ > lab_detail::two_pi) {
            stride_phase_ -= lab_detail::two_pi;
        }
    }

    // Forward kinematics in the local frame (x forward, origin at the feet).
    st::Vec2 hip{0.0f, 0.0f};
    const st::Vec2 nk = hip + down_dir(d.near_thigh) * lab_detail::thigh_len;
    const st::Vec2 nf = nk + down_dir(d.near_thigh - d.near_knee) * lab_detail::shin_len;
    const st::Vec2 fk = hip + down_dir(d.far_thigh) * lab_detail::thigh_len;
    const st::Vec2 ff = fk + down_dir(d.far_thigh - d.far_knee) * lab_detail::shin_len;
    float lift = hip_lift;
    if (grounded_feet) {
        lift = -st::min_of(nf.y, ff.y) + 0.03f;   // the lower foot on the ground (ankle height)
    }
    const st::Vec2 shift{0.0f, lift};
    // Whole-body rotation (the roll) about the body's centre.
    const st::Vec2 centre{0.0f, 0.5f};
    const float rot = whole_rot;
    auto place = [&](st::Vec2 v) {
        st::Vec2 q = v + shift;
        if (rot != 0.0f) {
            q = centre + st::rotate_deg(q - centre, rot);
        }
        return q;
    };
    const float face = static_cast<float>(b.facing < 0 ? -1 : 1);
    auto world = [&](st::Vec2 local, float z) {
        return st::Vec3{b.pos.x + face * local.x, b.pos.y + local.y, strip_.collision.plane_z + z};
    };
    const st::Vec2 H = place(hip);
    const st::Vec2 shoulder_l = hip + up_dir(d.torso) * lab_detail::torso_len;
    const st::Vec2 S = place(shoulder_l);
    const st::Vec2 neck = place(hip + up_dir(d.torso) * (lab_detail::torso_len + 0.06f));
    const st::Vec2 ne = shoulder_l + down_dir(d.near_arm) * lab_detail::upper_arm_len;
    const st::Vec2 nh = ne + down_dir(d.near_arm + d.near_elbow) * lab_detail::forearm_len;
    const st::Vec2 fe = shoulder_l + down_dir(d.far_arm) * lab_detail::upper_arm_len;
    const st::Vec2 fh = fe + down_dir(d.far_arm + d.far_elbow) * lab_detail::forearm_len;

    out.count = 0;
    auto add = [&](LabShape shape, LabTint tint, st::Vec2 a_local_placed, st::Vec2 b_local_placed, float thick, float depth,
                   float z) {
        if (out.count >= lab_max_parts) {
            return;
        }
        const st::Vec3 wa = world(a_local_placed, z);
        const st::Vec3 wb = world(b_local_placed, z);
        const float dx = wb.x - wa.x;
        const float dy = wb.y - wa.y;
        const float len = std::sqrt(dx * dx + dy * dy);
        LabPart& part = out.parts[static_cast<std::size_t>(out.count)];
        part.id = out.count;
        part.shape = shape;
        part.tint = tint;
        part.base = wa;
        part.size = st::Vec3{thick, st::max_of(len, 0.001f), depth};
        part.roll_deg = (len > 1.0e-6f) ? std::atan2(-dx, dy) / lab_detail::deg : 0.0f;
        ++out.count;
    };
    // 0 pelvis (its base is the hip joint: the coat's anchor reads it), 1 torso, 2 head
    add(LabShape::Box, LabTint::Body, H, place(hip + up_dir(d.torso) * 0.16f), 0.30f, 0.24f, 0.0f);
    add(LabShape::Cylinder, LabTint::Body, place(hip + up_dir(d.torso) * 0.10f), S, 0.30f, 0.22f, 0.0f);
    {
        const st::Vec2 up = st::normalized(neck - S);
        const st::Vec2 top = neck + up * (2.0f * lab_detail::head_r);
        add(LabShape::Sphere, LabTint::Body, neck, top, 2.0f * lab_detail::head_r, 0.22f, 0.0f);
    }
    // 3-4 far leg, 5-6 near leg (the far limbs a shade darker, behind)
    add(LabShape::Cylinder, LabTint::BodyFar, H, place(fk), 0.15f, 0.15f, 0.09f);
    add(LabShape::Cylinder, LabTint::BodyFar, place(fk), place(ff), 0.12f, 0.12f, 0.09f);
    add(LabShape::Cylinder, LabTint::Body, H, place(nk), 0.15f, 0.15f, -0.09f);
    add(LabShape::Cylinder, LabTint::Body, place(nk), place(nf), 0.12f, 0.12f, -0.09f);
    // 7-8 far arm, 9-10 near arm
    add(LabShape::Cylinder, LabTint::BodyFar, S, place(fe), 0.10f, 0.10f, 0.12f);
    add(LabShape::Cylinder, LabTint::BodyFar, place(fe), place(fh), 0.09f, 0.09f, 0.12f);
    add(LabShape::Cylinder, LabTint::Body, S, place(ne), 0.10f, 0.10f, -0.12f);
    add(LabShape::Cylinder, LabTint::Body, place(ne), place(nh), 0.09f, 0.09f, -0.12f);
    // 11 the coat's body (from below the hip to the chest)
    add(LabShape::Box, LabTint::Coat, place(hip - up_dir(d.torso) * 0.30f), place(hip + up_dir(d.torso) * 0.36f), 0.36f, 0.30f,
        0.01f);
    // 12-15 the coat tail: the spring chain (world positions; drawn as thin panels)
    for (std::int32_t i = 0; i < lab_coat_links && out.count < lab_max_parts; ++i) {
        const st::Vec2 a = coat_.p[static_cast<std::size_t>(i)];
        const st::Vec2 c2 = coat_.p[static_cast<std::size_t>(i + 1)];
        const float dx = c2.x - a.x;
        const float dy = c2.y - a.y;
        const float len = std::sqrt(dx * dx + dy * dy);
        LabPart& part = out.parts[static_cast<std::size_t>(out.count)];
        part.id = out.count;
        part.shape = LabShape::Box;
        part.tint = LabTint::Coat;
        part.base = st::Vec3{a.x, a.y, strip_.collision.plane_z + 0.03f};
        part.size = st::Vec3{0.05f, st::max_of(len, 0.001f), 0.30f};
        part.roll_deg = (len > 1.0e-6f) ? std::atan2(-dx, dy) / lab_detail::deg : 0.0f;
        ++out.count;
    }
    // 16 the pole (1.8 m, carried in the far hand, slanting up behind her), 17 its brass hood
    {
        const st::Vec2 dir_local = st::normalized(st::rotate_deg(st::Vec2{-0.42f, 0.91f}, rot));
        const st::Vec2 hand = place(fh);
        const st::Vec2 a = hand - dir_local * 0.55f;
        const st::Vec2 tip = a + dir_local * lab_detail::pole_len;
        add(LabShape::Cylinder, LabTint::Pole, a, tip, 0.035f, 0.035f, 0.16f);
        add(LabShape::Cylinder, LabTint::Brass, tip, tip + dir_local * 0.12f, 0.07f, 0.07f, 0.16f);
    }
}

void FeelLab::step_camera(bool snap) {
    const LabCameraParams& cp = cam_params_;
    const st::BodyMotion& b = body_;
    const float speed = std::fabs(b.vel.x);
    const float f = static_cast<float>(b.facing < 0 ? -1 : 1);
    float look_target = look_;
    if (speed > tuning_.p.walk_speed + 0.3f) {
        look_target = f * cp.look_run;
    } else if (speed > 0.1f) {
        look_target = f * cp.look_walk;
    }
    // ACTION 6.3: re-centre on landing, never follow the arc.
    float frame_y = cam_y_;
    if (b.phase == st::BodyPhase::Grounded || b.phase == st::BodyPhase::Roll) {
        frame_y = b.pos.y;
    }
    const float x_target = st::clamp_of(b.pos.x + look_target, strip_.camera_x_lo, strip_.camera_x_hi);
    if (snap) {
        look_ = look_target;
        look_v_ = 0.0f;
        cam_x_ = st::clamp_of(b.pos.x + look_, strip_.camera_x_lo, strip_.camera_x_hi);
        cam_vx_ = 0.0f;
        cam_y_ = frame_y;
        cam_vy_ = 0.0f;
    } else {
        lab_detail::smooth_damp(look_, look_v_, look_target, cp.smooth_s * 1.5f, lab_step_s);
        lab_detail::smooth_damp(cam_x_, cam_vx_, x_target, cp.smooth_s, lab_step_s);
        lab_detail::smooth_damp(cam_y_, cam_vy_, frame_y, cp.smooth_s, lab_step_s);
    }
    const float dist = zone_cam_ ? cp.zone_distance : cp.distance;
    LabCameraView& v = camera_;
    v.pos = st::Vec3{cam_x_, cam_y_ + cp.height, strip_.collision.plane_z - dist};
    v.target = st::Vec3{cam_x_, cam_y_ + cp.target_height, strip_.collision.plane_z};
    v.fov_v = cp.fov_v;
    v.focus_m = dist;
    v.fstop = cp.fstop;
    v.sensor_mm = cp.sensor_mm;
    v.distance = dist;
    v.zone = zone_cam_;
}

std::int32_t FeelLab::zone_in_view() const {
    const float x = camera_.target.x;
    if (x < strip_.zone1_x1 - 2.0f) {
        return 1;
    }
    if (x < strip_.zone2_x1) {
        return 2;
    }
    return 3;
}

bool FeelLab::project(const st::Vec3& p, float& sx, float& sy) const {
    const st::Vec3 c = camera_.pos;
    const st::Vec3 t = camera_.target;
    st::Vec3 fw = t - c;
    const float fl = std::sqrt(fw.x * fw.x + fw.y * fw.y + fw.z * fw.z);
    if (fl < 1.0e-6f) {
        return false;
    }
    fw = fw / fl;
    // right = up x forward, up' = forward x right (S is left-handed: +X right, +Y up, +Z away)
    st::Vec3 r{fw.z, 0.0f, -fw.x};
    const float rl = std::sqrt(r.x * r.x + r.z * r.z);
    if (rl < 1.0e-6f) {
        return false;
    }
    r = r / rl;
    const st::Vec3 u{fw.y * r.z - fw.z * r.y, fw.z * r.x - fw.x * r.z, fw.x * r.y - fw.y * r.x};
    const st::Vec3 d = p - c;
    const float zc = d.x * fw.x + d.y * fw.y + d.z * fw.z;
    if (zc < 0.01f) {
        return false;
    }
    const float xc = d.x * r.x + d.y * r.y + d.z * r.z;
    const float yc = d.x * u.x + d.y * u.y + d.z * u.z;
    const float th = std::tan(0.5f * camera_.fov_v * lab_detail::deg);
    const float aspect = 16.0f / 9.0f;
    sx = 960.0f + (xc / (zc * th * aspect)) * 960.0f;
    sy = 540.0f - (yc / (zc * th)) * 540.0f;
    return true;
}

void FeelLab::overlay_lines(std::vector<std::string>& state, std::vector<std::string>& tunables) const {
    using lab_detail::put_fixed;
    using lab_detail::put_i;
    const st::BodyMotion& b = body_;
    const st::FeelBody& p = tuning_.p;
    std::string s;
    state.push_back("H\xC4\xB0S LABORATUVARI \xC2\xB7 F1  (feel lab: live numbers)");
    s = "ad\xC4\xB1m / step ";
    put_i(s, static_cast<std::int64_t>(steps_));
    s += "  ";
    lab_detail::put_seconds(s, static_cast<std::int64_t>(steps_));
    s += "   faz / phase ";
    s += std::string(st::body_phase_name(b.phase));
    s += "   poz / pose ";
    s += std::string(pose_kind_name(pose_.kind));
    state.push_back(s);
    s = "ayak / feet x ";
    put_fixed(s, b.pos.x, 2);
    s += "  y ";
    put_fixed(s, b.pos.y, 2);
    s += "   h\xC4\xB1z / vel ";
    put_fixed(s, b.vel.x, 2);
    s += "  ";
    put_fixed(s, b.vel.y, 2);
    s += " m/s   y\xC3\xB6n / facing ";
    put_i(s, b.facing);
    state.push_back(s);
    s = "kutu / body box ";
    put_fixed(s, p.box_width, 2);
    s += " x ";
    put_fixed(s, p.box_height, 2);
    s += " m (\xC3\xA7izili / drawn)   zemin / support ";
    put_i(s, b.support);
    s += b.support_safe ? " (g\xC3\xBCvenli / safe)" : "";
    state.push_back(s);
    s = "son ini\xC5\x9F / last landing: ";
    if (measures_.first_landing_step < 0) {
        s += "-";
    } else {
        s += std::string(st::landing_class_name(b.last_landing));
        s += " ";
        put_fixed(s, b.last_landing_speed, 2);
        s += " m/s";
    }
    s += "   (sert / hard >= ";
    put_fixed(s, p.hard_landing_speed, 2);
    s += ")";
    state.push_back(s);
    state.push_back("zamanlay\xC4\xB1" "c\xC4\xB1lar / timers (steps of 1/120 s):");
    auto timer = [&state](std::string label, std::int64_t v, std::string_view extra) {
        std::string t = "  " + label + " ";
        if (v < 0) {
            t += "-";
        } else {
            st::append_int(t, v);
        }
        t += std::string(extra);
        state.push_back(t);
    };
    timer("z\xC4\xB1plama tamponu / jump buffer", b.jump_buffer_age, "");
    timer("vuru\xC5\x9F tamponu / strike buffer", b.strike_buffer_age, "");
    timer("toparlanma / recovery", b.recovery_left,
          b.recovery_left > 0 ? (b.recovery_class == st::LandingClass::Hard ? " (hard)" : " (light)") : "");
    std::string phase_extra;
    if (b.phase == st::BodyPhase::Mantle || b.phase == st::BodyPhase::Roll || b.phase == st::BodyPhase::VoidCut) {
        phase_extra = " (" + std::string(st::body_phase_name(b.phase)) + ")";
    }
    timer("faz ad\xC4\xB1m\xC4\xB1 / phase step", b.phase_steps, phase_extra);
    timer("havada / air steps", b.air_steps, " (" + std::string(lab_detail::arc_name(b.arc)) + (b.stretch_locked ? ", locked" : "") +
                                                 (b.cut_active ? ", cut" : "") + ")");
    timer("tavan pay\xC4\xB1 / ceiling grace", b.ceiling_grace_left, "");
    timer("a\xC5\x9F" "a\xC4\x9F\xC4\xB1 / down held", b.down_steps, "");
    timer("ta\xC5\x9F\xC4\xB1nan h\xC4\xB1z / stored momentum", b.stored_left, "");
    timer("d\xC3\xB6n\xC3\xBC\xC5\x9F kaymas\xC4\xB1 / turn skid", b.turn_skid_left, "");
    timer("g\xC3\xBCvenli / safe steps", b.safe_steps, "");
    s = "t\xC3\xBCretilen / derived: g_up ";
    put_fixed(s, tuning_.g_up, 2);
    s += "  g_cut ";
    put_fixed(s, tuning_.g_cut, 2);
    s += " / run ";
    put_fixed(s, tuning_.g_cut_run, 2);
    s += "  v0 run ";
    put_fixed(s, tuning_.v0_run, 3);
    s += "  stand ";
    put_fixed(s, tuning_.v0_stand, 3);
    s += "  fall ";
    put_fixed(s, p.fall_gravity, 1);
    state.push_back(s);
    // The blind choice is named only here, behind F1 (the director's decision 2).
    s = "k\xC3\xB6r se\xC3\xA7im / blind choice: ";
    s += runup_choice_ == 1 ? "run-up 1 (0.11 s)" : (runup_choice_ == 2 ? "run-up 2 (0.14 s)" : "run-up -");
    s += " \xC2\xB7 ";
    s += length_choice_ == 3 ? "length 3 (2.25 m)" : (length_choice_ == 4 ? "length 4 (2.5 m)" : (length_choice_ == 5 ? "length 5 (2.8 m)" : "length -"));
    s += "  [" + (preset_.empty() ? std::string("-") : preset_) + "]";
    state.push_back(s);
    s = "kamera / camera ";
    put_fixed(s, camera_.distance, 0);
    s += " m (yukar\xC4\xB1 ok: 21 / 15 m)   pelvis drop ";
    put_fixed(s, pose_.pelvis_drop, 3);
    state.push_back(s);
    s = "z\xC4\xB1pla / jumps ";
    put_i(s, measures_.jumps + measures_.coyote_jumps);
    s += "  ini\xC5\x9F L/H/R ";
    put_i(s, measures_.landings[0]);
    s += "/";
    put_i(s, measures_.landings[1]);
    s += "/";
    put_i(s, measures_.landings[2]);
    s += "  bo\xC5\x9Fluk / gap falls ";
    put_i(s, measures_.gap_falls);
    s += "  void ";
    put_i(s, measures_.void_cuts);
    s += "  mantle ";
    put_i(s, measures_.mantles);
    state.push_back(s);
    if (events_dropped_ > 0) {
        state.push_back("(body events dropped this frame: " + st::fmt_int(events_dropped_) + ")");
    }
    std::string all;
    st::append_feel_body_lines(all, p);
    std::vector<std::string_view> lines;
    st::split(all, '\n', lines);
    tunables.push_back("feel.json (F5) " + replay_hex(feel_hash_).substr(0, 8));
    for (std::string_view l : lines) {
        if (!l.empty()) {
            tunables.push_back(std::string(l));
        }
    }
}

// =================================================================================================
// Digests, names, text
// =================================================================================================
std::uint64_t lab_digest(const FeelLab& lab) {
    lab_detail::Fnv d;
    const st::BodyMotion& b = lab.body();
    d.put(static_cast<std::int64_t>(lab.steps()));
    d.milli(b.pos.x);
    d.milli(b.pos.y);
    d.milli(b.vel.x);
    d.milli(b.vel.y);
    d.put(static_cast<std::int64_t>(b.phase));
    d.put(b.facing);
    d.put(b.support);
    d.put(static_cast<std::int64_t>(b.arc));
    d.put(b.air_steps);
    d.put(b.stretch_locked ? 1 : 0);
    d.put(b.jump_buffer_age);
    d.put(b.strike_buffer_age);
    d.put(b.recovery_left);
    d.put(static_cast<std::int64_t>(b.recovery_class));
    d.put(b.phase_steps);
    d.put(b.ceiling_grace_left);
    d.put(b.down_steps);
    d.put(b.stored_left);
    d.put(b.turn_skid_left);
    d.milli(b.foothold.x);
    d.milli(b.foothold.y);
    d.put(b.safe_steps);
    d.put(static_cast<std::int64_t>(b.last_landing));
    d.milli(b.last_landing_speed);
    const st::FeelBody& p = lab.numbers();
    for (std::size_t i = 0; i < st::feel_body_field_count(); ++i) {
        d.tenk(st::feel_body_get(p, i));
    }
    const LabMeasures& m = lab.measures();
    d.put(m.jumps);
    d.put(m.coyote_jumps);
    d.put(m.landings[0]);
    d.put(m.landings[1]);
    d.put(m.landings[2]);
    d.put(m.mantles);
    d.put(m.rolls);
    d.put(m.void_cuts);
    d.put(m.gap_falls);
    d.put(m.gap_crossings);
    d.put(m.returns);
    d.put(m.retunes);
    return d.h;
}

std::uint64_t lab_exact_digest(const FeelLab& lab) {
    lab_detail::Fnv d;
    d.put(static_cast<std::int64_t>(lab.steps()));
    d.put(static_cast<std::int64_t>(st::body_digest(lab.body())));
    return d.h;
}

std::string_view pose_kind_name(PoseKind k) {
    switch (k) {
        case PoseKind::Idle: return "idle";
        case PoseKind::Walk: return "walk";
        case PoseKind::Run: return "run";
        case PoseKind::Skid: return "skid";
        case PoseKind::Rise: return "rise";
        case PoseKind::Apex: return "apex";
        case PoseKind::Fall: return "fall";
        case PoseKind::LandLight: return "land_light";
        case PoseKind::LandHard: return "land_hard";
        case PoseKind::Roll: return "roll";
        case PoseKind::Mantle: return "mantle";
        case PoseKind::VoidCut: return "void_cut";
    }
    return "?";
}

std::string lab_event_text(const LabEvent& le) {
    using lab_detail::put_fixed;
    const st::BodyEvent& e = le.e;
    std::string s(st::body_event_name(e.kind));
    switch (e.kind) {
        case st::BodyEventKind::TookOff:
            s += " ";
            s += std::string(st::takeoff_kind_name(static_cast<st::TakeoffKind>(e.detail)));
            s += " vy ";
            put_fixed(s, e.speed, 2);
            break;
        case st::BodyEventKind::Landed:
            s += " ";
            s += std::string(st::landing_class_name(static_cast<st::LandingClass>(e.detail)));
            s += " ";
            put_fixed(s, e.speed, 2);
            s += " m/s";
            break;
        case st::BodyEventKind::RollEnded:
        case st::BodyEventKind::MantleEnded:
            s += e.detail == 1 ? " (jump-cancelled)" : (e.detail == 2 ? " (off an edge)" : "");
            break;
        default:
            break;
    }
    s += " at x ";
    put_fixed(s, e.at.x, 2);
    s += " y ";
    put_fixed(s, e.at.y, 2);
    return s;
}

void append_measures(std::string& out, const LabMeasures& m) {
    using lab_detail::put_fixed;
    using lab_detail::put_i;
    using lab_detail::put_seconds;
    auto when = [&out](const char* label, std::int32_t step) {
        out += label;
        if (step < 0) {
            out += "never";
        } else {
            put_seconds(out, step);
            out += " (step ";
            put_i(out, step);
            out += ")";
        }
        out += "\n";
    };
    out += "measures (phase A; steps of 1/120 s):\n";
    out += "  played: ";
    put_seconds(out, static_cast<std::int64_t>(m.steps));
    out += " (";
    put_i(out, static_cast<std::int64_t>(m.steps));
    out += " steps), standing still ";
    put_seconds(out, m.steps_still);
    out += "\n";
    when("  time to first input: ", m.first_input_step);
    when("  time to first move: ", m.first_move_step);
    when("  time to first jump: ", m.first_jump_step);
    when("  time to first landing: ", m.first_landing_step);
    out += "  first input to first jump: ";
    if (m.first_input_step < 0 || m.first_jump_step < 0) {
        out += "never";
    } else {
        put_seconds(out, m.first_jump_step - m.first_input_step);
        out += " (the gate: within 10 s)";
    }
    out += "\n";
    out += "  jumps ";
    put_i(out, m.jumps);
    out += ", coyote jumps ";
    put_i(out, m.coyote_jumps);
    out += ", walk-offs ";
    put_i(out, m.walk_offs);
    out += ", take-off latency at most ";
    if (m.max_takeoff_latency < 0) {
        out += "- (no grounded jump)";
    } else {
        put_i(out, m.max_takeoff_latency);
        out += " step(s) (2.3: within 1)";
    }
    out += "\n";
    out += "  landings light / hard / roll: ";
    put_i(out, m.landings[0]);
    out += " / ";
    put_i(out, m.landings[1]);
    out += " / ";
    put_i(out, m.landings[2]);
    out += ", fastest ";
    put_fixed(out, m.max_landing_speed, 2);
    out += " m/s\n";
    out += "  mantles ";
    put_i(out, m.mantles);
    out += " (jump-cancelled ";
    put_i(out, m.mantle_cancels);
    out += "), rolls ";
    put_i(out, m.rolls);
    out += " (jump-cancelled ";
    put_i(out, m.roll_cancels);
    out += "), turn skids ";
    put_i(out, m.turn_skids);
    out += ", head bumps ";
    put_i(out, m.head_bumps);
    out += ", corner corrections ";
    put_i(out, m.corner_corrections);
    out += "\n";
    out += "  falls into the 2.4 m gap: ";
    put_i(out, m.gap_falls);
    out += " (gate: at most 2; after a jump ";
    put_i(out, m.gap_falls_after_jump);
    out += ", walked or dropped in ";
    put_i(out, m.gap_falls - m.gap_falls_after_jump);
    out += "), crossings ";
    put_i(out, m.gap_crossings);
    out += ", void cuts ";
    put_i(out, m.void_cuts);
    out += ", back to the start (E) ";
    put_i(out, m.returns);
    out += "\n";
    out += "  presses keyboard / pad: ";
    put_i(out, m.presses_keys);
    out += " / ";
    put_i(out, m.presses_pad);
    out += ", retunes (keys 1-5, F5) ";
    put_i(out, m.retunes);
    out += "\n";
    out += "  time per blind choice: run-up 1 (0.11 s) ";
    put_seconds(out, static_cast<std::int64_t>(m.steps_by_choice[1]));
    out += ", 2 (0.14 s) ";
    put_seconds(out, static_cast<std::int64_t>(m.steps_by_choice[2]));
    out += "; length 3 (2.25 m) ";
    put_seconds(out, static_cast<std::int64_t>(m.steps_by_choice[3]));
    out += ", 4 (2.5 m) ";
    put_seconds(out, static_cast<std::int64_t>(m.steps_by_choice[4]));
    out += ", 5 (2.8 m) ";
    put_seconds(out, static_cast<std::int64_t>(m.steps_by_choice[5]));
    if (m.steps_by_choice[0] > 0u) {
        out += "; none chosen ";
        put_seconds(out, static_cast<std::int64_t>(m.steps_by_choice[0]));
    }
    out += "\n";
    out += "  motor levels of the events: none in phase A (the rumble mixer is phase B)\n";
}

// =================================================================================================
// Records
// =================================================================================================
void tunes_from_body(const st::FeelBody& b, std::vector<FeelTune>& out) {
    out.clear();
    const st::FeelBody d = st::feel_defaults().body;
    for (std::size_t i = 0; i < st::feel_body_field_count(); ++i) {
        const float v = st::feel_body_get(b, i);
        if (!lab_detail::same_bits(v, st::feel_body_get(d, i))) {
            FeelTune t;
            t.field = static_cast<std::uint32_t>(i);
            t.value = v;
            out.push_back(t);
        }
    }
}

st::FeelBody body_from_tunes(const std::vector<FeelTune>& tunes) {
    st::FeelBody b = st::feel_defaults().body;
    for (const FeelTune& t : tunes) {
        st::feel_body_set(b, static_cast<std::size_t>(t.field), t.value);
    }
    return b;
}

bool FeelRecord::input_at(std::uint32_t k, LabInput& in) const {
    if (k >= step_count || runs.empty()) {
        return false;
    }
    std::size_t lo = 0;
    std::size_t hi = runs.size();
    while (hi - lo > 1) {
        const std::size_t mid = lo + (hi - lo) / 2;
        if (runs[mid].first <= k) {
            lo = mid;
        } else {
            hi = mid;
        }
    }
    const FeelRun& r = runs[lo];
    if (k < r.first || k - r.first >= r.count) {
        return false;
    }
    in = r.in;
    return true;
}

std::int32_t FeelRecord::first_mark_at(std::uint32_t at) const {
    for (std::size_t i = 0; i < marks.size(); ++i) {
        if (marks[i].at == at) {
            return static_cast<std::int32_t>(i);
        }
        if (marks[i].at > at) {
            break;
        }
    }
    return -1;
}

st::FeelBody FeelRecord::start_body() const {
    return body_from_tunes(start_tunes);
}

void FeelRecorder::begin(const FeelLab& lab, std::string_view session) {
    std::string why;
    strip_ = collision_equal(lab.strip().collision, default_strip().collision, why) ? "defaults" : "custom";
    session_ = lab_detail::valid_word(session) ? std::string(session) : std::string("session");
    feel_hash_ = lab.feel_hash();
    preset_ = lab.preset().empty() ? std::string("-") : lab.preset();
    tunes_from_body(lab.numbers(), start_tunes_);
    start_ = lab.strip().start;
    runs_.clear();
    retunes_.clear();
    marks_.clear();
    events_.clear();
    steps_ = 0;
}

void FeelRecorder::begin_like(const FeelRecord& record) {
    strip_ = record.strip;
    session_ = record.session;
    feel_hash_ = record.feel_hash;
    preset_ = record.preset;
    start_tunes_ = record.start_tunes;
    start_ = record.start;
    runs_.clear();
    retunes_.clear();
    marks_.clear();
    events_.clear();
    steps_ = 0;
}

void FeelRecorder::record_step(const LabInput& in, std::uint32_t step, const st::BodyEvents& ev) {
    if (!runs_.empty() && lab_detail::same_input(runs_.back().in, in)) {
        ++runs_.back().count;
    } else {
        FeelRun r;
        r.first = steps_;
        r.count = 1;
        r.in = in;
        runs_.push_back(r);
    }
    for (std::int32_t i = 0; i < ev.count && i < st::body_max_events; ++i) {
        events_.push_back(lab_detail::record_event(step, ev.items[static_cast<std::size_t>(i)]));
    }
    ++steps_;
}

void FeelRecorder::retune(std::uint32_t at, std::string_view preset, const st::FeelBody& b) {
    FeelRetune r;
    r.at = at;
    r.preset = (preset.empty() || !lab_detail::valid_word(preset)) ? std::string("-") : std::string(preset);
    tunes_from_body(b, r.tunes);
    retunes_.push_back(r);
}

void FeelRecorder::mark(std::uint32_t at, std::string_view name, std::uint64_t digest) {
    ReplayMark m;
    m.at = at;
    m.name = replay_detail::valid_name(name) ? std::string(name) : std::string("mark");
    m.digest = digest;
    marks_.push_back(m);
}

std::string FeelRecorder::text(std::uint64_t final_digest) const {
    using replay_detail::put_float;
    using replay_detail::put_hex64;
    using replay_detail::put_int;
    using replay_detail::put_uint;
    std::string s;
    s += "# Sunturn - the feel lab strip (his laboratuvari): a record. Format 1.\n";
    s += "#\n";
    s += "# Plain text, one item per line; '#' starts a comment (to the end of the line); blank lines are\n";
    s += "# ignored. Steps are the body's fixed steps of 1/120 s (st::step_body), numbered from 0.\n";
    s += "#   sunturn_feel_replay 1          format and version (first line that is not a comment)\n";
    s += "#   strip defaults                 the strip: stdemo::default_strip() (== probe_feel.json \"collision\")\n";
    s += "#   session <word>                 \"script\", or when the owner's session began\n";
    s += "#   feel <digest>                  feel_text_hash of feel.json at the start (information only)\n";
    s += "#   preset <keys>                  the blind choices at the start: '<run-up>+<length>' (1 or 2, then\n";
    s += "#                                  3, 4 or 5; the lab starts on 1+4), or '-' for none\n";
    s += "#   start <x> <y>                  her feet at the start (st::place_body)\n";
    s += "#   tunes <n>                      then n lines 'tune <key> <value>': the numbers at the start are\n";
    s += "#                                  st::feel_defaults() with these fields changed\n";
    s += "#   counts <steps> <marks> <events> <retunes>\n";
    s += "#   in <n> <move> <buttons>        the next n steps all get this input; buttons: w walk, d down,\n";
    s += "#                                  J / j jump pressed / held, S / s strike, C / c cap, H / h hands,\n";
    s += "#                                  P the press came from the pad, '-' none (in this order)\n";
    s += "#   ev <step> <kind> <detail> <speed> <x> <y> <segment>\n";
    s += "#                                  a body event of that step, in order (st::BodyEvents)\n";
    s += "#   retune <at> <preset> <n>       after <at> steps (and the marks there) the numbers become\n";
    s += "#                                  st::feel_defaults() with the n 'tune' lines that follow; <preset>\n";
    s += "#                                  is the choices from then on (every switch of keys 1-5, and F5)\n";
    s += "#   mark <at> <name> <digest>      a capture point after <at> steps and stdemo::lab_digest there\n";
    s += "#   end <steps> <digest>           the last line: the step count and the final digest\n";
    s += "# Numbers: a float is a small integer (\"0\", \"1\", \"-1\") or its IEEE-754 bit pattern written as\n";
    s += "# 'x' and 8 hex digits, as in the light maquette's records (st_demo_replay.h), so it reads back bit\n";
    s += "# for bit; digests are 16 hex digits. Read by Shell/Demo/st_feel_lab.cpp (parse_feel_record);\n";
    s += "# natively: native/demo feel_tool replay <file>; in the engine: -SunturnProbeFile=probe_feel\n";
    s += "# -SunturnDemoReplay=<file>.\n";
    s += "\n";
    s += "sunturn_feel_replay 1\n";
    s += "strip " + strip_ + "\n";
    s += "session " + session_ + "\n";
    s += "feel ";
    put_hex64(s, feel_hash_);
    s += "\npreset " + preset_ + "\n";
    s += "start ";
    put_float(s, start_.x);
    s += ' ';
    put_float(s, start_.y);
    s += "\ntunes ";
    put_uint(s, start_tunes_.size());
    s += "\n";
    lab_detail::put_tunes(s, start_tunes_);
    s += "counts ";
    put_uint(s, steps_);
    s += ' ';
    put_uint(s, marks_.size());
    s += ' ';
    put_uint(s, events_.size());
    s += ' ';
    put_uint(s, retunes_.size());
    s += "\n";
    std::size_t next_event = 0;
    std::size_t next_mark = 0;
    std::size_t next_retune = 0;
    auto boundary = [&](std::uint32_t done) {
        while (next_mark < marks_.size() && marks_[next_mark].at <= done) {
            const ReplayMark& m = marks_[next_mark++];
            s += "mark ";
            put_uint(s, m.at);
            s += ' ';
            s += m.name;
            s += ' ';
            put_hex64(s, m.digest);
            s += "\n";
        }
        while (next_retune < retunes_.size() && retunes_[next_retune].at <= done) {
            const FeelRetune& r = retunes_[next_retune++];
            s += "retune ";
            put_uint(s, r.at);
            s += ' ';
            s += r.preset;
            s += ' ';
            put_uint(s, r.tunes.size());
            s += "\n";
            lab_detail::put_tunes(s, r.tunes);
        }
    };
    boundary(0);
    for (const FeelRun& r : runs_) {
        s += "in ";
        put_uint(s, r.count);
        s += ' ';
        put_float(s, r.in.move);
        s += ' ';
        s += lab_detail::buttons_text(r.in);
        s += "\n";
        const std::uint32_t end = r.first + r.count;
        for (std::uint32_t k = r.first; k < end; ++k) {
            while (next_event < events_.size() && events_[next_event].step == k) {
                const FeelRecordEvent& e = events_[next_event++];
                s += "ev ";
                put_uint(s, e.step);
                s += ' ';
                s += std::string(st::body_event_name(e.kind));
                s += ' ';
                put_int(s, e.detail);
                s += ' ';
                put_float(s, e.speed);
                s += ' ';
                put_float(s, e.at.x);
                s += ' ';
                put_float(s, e.at.y);
                s += ' ';
                put_int(s, e.segment);
                s += "\n";
            }
            boundary(k + 1);
        }
    }
    s += "end ";
    put_uint(s, steps_);
    s += ' ';
    put_hex64(s, final_digest);
    s += "\n";
    return s;
}

bool parse_feel_record(std::string_view text, FeelRecord& out, ReplayError& err) {
    using lab_detail::fail;
    using replay_detail::read_float;
    using replay_detail::read_hex64;
    using replay_detail::read_i32;
    using replay_detail::read_u32;
    out = FeelRecord();
    err = ReplayError();
    if (text.size() >= 3 && static_cast<unsigned char>(text[0]) == 0xEF && static_cast<unsigned char>(text[1]) == 0xBB &&
        static_cast<unsigned char>(text[2]) == 0xBF) {
        text.remove_prefix(3);
    }
    bool have_header = false;
    bool have_start = false;
    bool have_tunes = false;
    bool have_counts = false;
    bool have_end = false;
    bool have_feel = false;
    std::uint32_t want_steps = 0;
    std::uint32_t want_marks = 0;
    std::uint32_t want_events = 0;
    std::uint32_t want_retunes = 0;
    std::uint32_t tunes_left = 0;
    std::vector<FeelTune>* tune_target = nullptr;
    std::int32_t line_no = 0;
    std::size_t pos = 0;
    while (pos < text.size()) {
        std::size_t eol = text.find('\n', pos);
        if (eol == std::string_view::npos) {
            eol = text.size();
        }
        std::string_view line = text.substr(pos, eol - pos);
        pos = eol + 1;
        ++line_no;
        if (!line.empty() && line.back() == '\r') {
            line.remove_suffix(1);
        }
        const std::size_t comment_at = line.find('#');
        if (comment_at != std::string_view::npos) {
            line = line.substr(0, comment_at);
        }
        const replay_detail::Tokens tk = replay_detail::tokenize(line);
        if (tk.too_many) {
            return fail(err, line_no, "too many words on the line");
        }
        if (tk.n == 0) {
            continue;
        }
        const std::string_view key = tk.t[0];
        if (have_end) {
            return fail(err, line_no, "text after the 'end' line");
        }
        if (!have_header) {
            std::int32_t version = 0;
            if (key != "sunturn_feel_replay" || tk.n != 2) {
                return fail(err, line_no, "not a feel lab record (the first line must be 'sunturn_feel_replay 1')");
            }
            if (!read_i32(tk.t[1], version) || version != feel_record_format) {
                return fail(err, line_no, "unsupported record format (this reader knows format 1)");
            }
            have_header = true;
            continue;
        }
        if (tunes_left > 0) {
            FeelTune t;
            const std::int32_t idx = (key == "tune" && tk.n == 3) ? lab_detail::field_index(tk.t[1]) : -1;
            if (idx < 0 || !read_float(tk.t[2], t.value)) {
                return fail(err, line_no, "bad 'tune' line (tune <feel.json body key> <value>)");
            }
            st::FeelBody probe;
            if (!st::feel_body_set(probe, static_cast<std::size_t>(idx), t.value)) {
                return fail(err, line_no, "'tune' value out of the field's range");
            }
            t.field = static_cast<std::uint32_t>(idx);
            tune_target->push_back(t);
            --tunes_left;
            continue;
        }
        if (key == "tune") {
            return fail(err, line_no, "'tune' line without a 'tunes' or 'retune' count above it");
        }
        if (key == "strip") {
            if (tk.n != 2 || tk.t[1] != "defaults") {
                return fail(err, line_no, "'strip' must be 'strip defaults' (records are made on the default strip)");
            }
            out.strip = std::string(tk.t[1]);
            continue;
        }
        if (key == "session") {
            if (tk.n != 2 || !lab_detail::valid_word(tk.t[1])) {
                return fail(err, line_no, "'session' must be one word (A-Z a-z 0-9 . _ -)");
            }
            out.session = std::string(tk.t[1]);
            continue;
        }
        if (key == "feel") {
            if (tk.n != 2 || !read_hex64(tk.t[1], out.feel_hash)) {
                return fail(err, line_no, "'feel' must be 'feel <16 hex digits>'");
            }
            have_feel = true;
            continue;
        }
        if (key == "preset") {
            if (tk.n != 2 || !lab_detail::valid_word(tk.t[1])) {
                return fail(err, line_no, "'preset' must be one word ('-' for none)");
            }
            out.preset = std::string(tk.t[1]);
            continue;
        }
        if (key == "start") {
            if (tk.n != 3 || !read_float(tk.t[1], out.start.x) || !read_float(tk.t[2], out.start.y) ||
                !std::isfinite(out.start.x) || !std::isfinite(out.start.y)) {
                return fail(err, line_no, "'start' must be 'start <x> <y>'");
            }
            have_start = true;
            continue;
        }
        if (key == "tunes") {
            std::uint32_t n = 0;
            if (have_tunes || tk.n != 2 || !read_u32(tk.t[1], n) || n > 256u) {
                return fail(err, line_no, "'tunes' must be 'tunes <n>' (once)");
            }
            have_tunes = true;
            tunes_left = n;
            tune_target = &out.start_tunes;
            continue;
        }
        if (key == "counts") {
            if (have_counts || tk.n != 5 || !read_u32(tk.t[1], want_steps) || !read_u32(tk.t[2], want_marks) ||
                !read_u32(tk.t[3], want_events) || !read_u32(tk.t[4], want_retunes)) {
                return fail(err, line_no, "'counts' must be 'counts <steps> <marks> <events> <retunes>' (once)");
            }
            if (want_steps > 100000000u || want_marks > 100000u || want_events > 100000000u || want_retunes > 100000u) {
                return fail(err, line_no, "'counts' too large");
            }
            have_counts = true;
            // Reserve at most a bounded amount: a corrupted or hand-edited counts line must not make
            // the engine allocate gigabytes (exceptions are off: a failed allocation aborts). The
            // push_back checks against want_* below bound the real sizes.
            out.marks.reserve(st::min_of(want_marks, lab_detail::record_reserve_cap));
            out.events.reserve(st::min_of(want_events, lab_detail::record_reserve_cap));
            out.retunes.reserve(st::min_of(want_retunes, lab_detail::record_reserve_cap));
            continue;
        }
        if (!have_counts || out.strip.empty() || out.session.empty() || !have_feel || out.preset.empty() || !have_start ||
            !have_tunes) {
            return fail(err, line_no, "'strip', 'session', 'feel', 'preset', 'start', 'tunes' and 'counts' must come before the data");
        }
        if (key == "in") {
            FeelRun r;
            if (tk.n != 4 || !read_u32(tk.t[1], r.count) || r.count == 0 || !read_float(tk.t[2], r.in.move) ||
                !lab_detail::read_buttons(tk.t[3], r.in)) {
                return fail(err, line_no, "bad 'in' line (in <n> <move> <buttons>)");
            }
            if (!std::isfinite(r.in.move) || r.in.move < -1.0f || r.in.move > 1.0f) {
                return fail(err, line_no, "'in' move out of range (-1..1)");
            }
            r.first = out.step_count;
            if (static_cast<std::uint64_t>(out.step_count) + r.count > want_steps) {
                return fail(err, line_no, "more steps than 'counts' says");
            }
            out.step_count += r.count;
            out.runs.push_back(r);
            continue;
        }
        if (key == "ev") {
            FeelRecordEvent e;
            if (tk.n != 8 || !read_u32(tk.t[1], e.step) || !lab_detail::event_kind_from(tk.t[2], e.kind) ||
                !read_i32(tk.t[3], e.detail) || !read_float(tk.t[4], e.speed) || !read_float(tk.t[5], e.at.x) ||
                !read_float(tk.t[6], e.at.y) || !read_i32(tk.t[7], e.segment)) {
                return fail(err, line_no, "bad 'ev' line (ev <step> <kind> <detail> <speed> <x> <y> <segment>)");
            }
            if (e.step >= out.step_count) {
                return fail(err, line_no, "'ev' for a step that no 'in' line above has given");
            }
            if (!out.events.empty() && e.step < out.events.back().step) {
                return fail(err, line_no, "'ev' lines out of order");
            }
            if (out.events.size() >= want_events) {
                return fail(err, line_no, "more events than 'counts' says");
            }
            out.events.push_back(e);
            continue;
        }
        if (key == "retune") {
            FeelRetune r;
            std::uint32_t n = 0;
            if (tk.n != 4 || !read_u32(tk.t[1], r.at) || !lab_detail::valid_word(tk.t[2]) || !read_u32(tk.t[3], n) ||
                n > 256u) {
                return fail(err, line_no, "bad 'retune' line (retune <at> <preset> <n>)");
            }
            if (r.at > out.step_count) {
                return fail(err, line_no, "'retune' after more steps than the 'in' lines above give");
            }
            if (!out.retunes.empty() && r.at < out.retunes.back().at) {
                return fail(err, line_no, "'retune' lines out of order");
            }
            if (out.retunes.size() >= want_retunes) {
                return fail(err, line_no, "more retunes than 'counts' says");
            }
            r.preset = std::string(tk.t[2]);
            out.retunes.push_back(r);
            tunes_left = n;
            tune_target = &out.retunes.back().tunes;
            continue;
        }
        if (key == "mark") {
            ReplayMark m;
            if (tk.n != 4 || !read_u32(tk.t[1], m.at) || !replay_detail::valid_name(tk.t[2]) || !read_hex64(tk.t[3], m.digest)) {
                return fail(err, line_no, "bad 'mark' line (mark <at> <name a-z0-9_> <16 hex digits>)");
            }
            if (m.at > out.step_count) {
                return fail(err, line_no, "'mark' after more steps than the 'in' lines above give");
            }
            if (!out.marks.empty() && m.at < out.marks.back().at) {
                return fail(err, line_no, "'mark' lines out of order");
            }
            if (out.marks.size() >= want_marks) {
                return fail(err, line_no, "more marks than 'counts' says");
            }
            m.name = std::string(tk.t[2]);
            out.marks.push_back(m);
            continue;
        }
        if (key == "end") {
            std::uint32_t n = 0;
            if (tk.n != 3 || !read_u32(tk.t[1], n) || !read_hex64(tk.t[2], out.final_digest)) {
                return fail(err, line_no, "bad 'end' line (end <steps> <16 hex digits>)");
            }
            if (n != out.step_count || n != want_steps) {
                return fail(err, line_no, "'end' step count differs from the 'in' lines or 'counts'");
            }
            if (out.marks.size() != want_marks || out.events.size() != want_events || out.retunes.size() != want_retunes) {
                return fail(err, line_no, "fewer marks, events or retunes than 'counts' says");
            }
            have_end = true;
            continue;
        }
        return fail(err, line_no, "unknown line (in / ev / retune / mark / end expected)");
    }
    if (tunes_left > 0) {
        return fail(err, line_no + 1, "the record ends inside a list of 'tune' lines (truncated?)");
    }
    if (!have_end) {
        return fail(err, line_no + 1, have_header ? "the record ends without its 'end' line (truncated?)" : "empty record");
    }
    return true;
}

// ---- replay ----
bool FeelReplay::begin(const FeelRecord& record, FeelLab& lab, float tolerance, std::string& why) {
    record_ = &record;
    tolerance_ = tolerance;
    done_ = 0;
    next_retune_ = 0;
    next_event_ = 0;
    hit_count_ = 0;
    marks_ok_ = 0;
    marks_bad_ = 0;
    first_bad_mark_ = -1;
    events_matched_ = 0;
    event_mismatches_ = 0;
    mismatch_count_ = 0;
    final_ok_ = false;
    if (record.strip != "defaults" || !collision_equal(lab.strip().collision, default_strip().collision, why)) {
        if (why.empty()) {
            why = "the record was not made on the default strip";
        } else {
            why = "this strip is not the default strip (" + why + "): probe_feel.json's collision was changed";
        }
        record_ = nullptr;
        return false;
    }
    lab.restart(record.start_body(), record.preset == "-" ? std::string_view("") : std::string_view(record.preset), record.start);
    check_marks(lab);
    while (next_retune_ < record.retunes.size() && record.retunes[next_retune_].at == 0u) {
        const FeelRetune& r = record.retunes[next_retune_++];
        lab.set_body_numbers(body_from_tunes(r.tunes), r.preset == "-" ? std::string_view("") : std::string_view(r.preset));
    }
    return true;
}

bool FeelReplay::finished() const {
    return record_ == nullptr || done_ >= record_->step_count;
}

bool FeelReplay::next_input(LabInput& in) const {
    return record_ != nullptr && record_->input_at(done_, in);
}

void FeelReplay::step(FeelLab& lab, const LabInput* override_input) {
    hit_count_ = 0;
    if (finished()) {
        return;
    }
    LabInput in;
    if (!record_->input_at(done_, in)) {
        done_ = record_->step_count;
        return;
    }
    if (override_input != nullptr) {
        in = *override_input;
    }
    lab.step(in, false);
    compare_events(lab);
    ++done_;
    check_marks(lab);
    while (next_retune_ < record_->retunes.size() && record_->retunes[next_retune_].at == done_) {
        const FeelRetune& r = record_->retunes[next_retune_++];
        lab.set_body_numbers(body_from_tunes(r.tunes), r.preset == "-" ? std::string_view("") : std::string_view(r.preset));
    }
}

void FeelReplay::add_mismatch(const std::string& line) {
    ++event_mismatches_;
    if (mismatch_count_ < replay_max_mismatches) {
        mismatches_[static_cast<std::size_t>(mismatch_count_)] = line;
        ++mismatch_count_;
    }
}

void FeelReplay::compare_events(const FeelLab& lab) {
    const std::vector<FeelRecordEvent>& ev = record_->events;
    while (next_event_ < ev.size() && ev[next_event_].step < done_) {
        add_mismatch("step " + st::fmt_int(ev[next_event_].step) + ": expected " + lab_detail::event_line(ev[next_event_]) +
                     ", got nothing");
        ++next_event_;
    }
    const std::size_t first_i = next_event_;
    while (next_event_ < ev.size() && ev[next_event_].step == done_) {
        ++next_event_;
    }
    const std::size_t n_expected = next_event_ - first_i;
    const std::size_t n_got = static_cast<std::size_t>(st::max_of(lab.event_count(), 0));
    const std::size_t n = n_expected > n_got ? n_expected : n_got;
    for (std::size_t i = 0; i < n; ++i) {
        const bool has_e = i < n_expected;
        const bool has_g = i < n_got;
        FeelRecordEvent got;
        if (has_g) {
            got = lab_detail::record_event(done_, lab.event_at(static_cast<std::int32_t>(i)).e);
        }
        if (has_e && has_g && lab_detail::events_equal(ev[first_i + i], got, tolerance_)) {
            ++events_matched_;
            continue;
        }
        add_mismatch("step " + st::fmt_int(done_) + ": expected " + (has_e ? lab_detail::event_line(ev[first_i + i]) : std::string("nothing")) +
                     ", got " + (has_g ? lab_detail::event_line(got) : std::string("nothing")));
    }
}

void FeelReplay::check_marks(const FeelLab& lab) {
    hit_count_ = 0;
    std::int32_t m = record_->first_mark_at(done_);
    if (m < 0) {
        return;
    }
    const std::uint64_t d = lab_digest(lab);
    for (; m < static_cast<std::int32_t>(record_->marks.size()) && record_->marks[static_cast<std::size_t>(m)].at == done_; ++m) {
        const bool ok = record_->marks[static_cast<std::size_t>(m)].digest == d;
        if (ok) {
            ++marks_ok_;
        } else {
            ++marks_bad_;
            if (first_bad_mark_ < 0) {
                first_bad_mark_ = m;
            }
        }
        if (hit_count_ < static_cast<std::int32_t>(hits_.size())) {
            hits_[static_cast<std::size_t>(hit_count_)] = m;
            hit_ok_[static_cast<std::size_t>(hit_count_)] = ok;
            hit_digest_[static_cast<std::size_t>(hit_count_)] = d;
            ++hit_count_;
        }
    }
}

bool FeelReplay::finish(const FeelLab& lab) {
    if (record_ == nullptr) {
        return false;
    }
    const std::vector<FeelRecordEvent>& ev = record_->events;
    while (next_event_ < ev.size()) {
        add_mismatch("step " + st::fmt_int(ev[next_event_].step) + ": expected " + lab_detail::event_line(ev[next_event_]) +
                     ", never reached");
        ++next_event_;
    }
    final_ok_ = done_ == record_->step_count && lab_digest(lab) == record_->final_digest;
    return final_ok_ && marks_bad_ == 0 && event_mismatches_ == 0;
}

}  // namespace stdemo
