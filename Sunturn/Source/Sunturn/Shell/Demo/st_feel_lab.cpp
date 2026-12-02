// st_feel_lab.cpp - the feel lab strip, phase A: the strip, the update loop around st::step_body, the
// mannequin's Tier 0 poses and coat tail, the camera, the overlay, the records. See st_feel_lab.h.
//
// The strip (scene metres, +X right, +Y up; the play plane z = 0). Zone 1, the body, x 26.6 - 52.4 (pass J-2,
// J3b: everything west of x 41.2 moved 3.0 m west to make room for a second gap; ACTION 2.6's gap rule: a gap
// a plain running jump is meant to clear is at most 80 % of its length, 80-95 % is a reach the mantle or
// coyote time may save, wider needs the pole; the running jump is 2.40 m long):
//   x 26.0 - 26.6   the west end wall (6 m)
//   x 26.6 - 30.6   floor A, y 0 (the start: feet at x 27.4)                 room to run, stop and turn
//   x 30.6 - 31.0   the 0.6 m wall (pass J: a running or a standing jump clears it; a tap mantles it)
//   x 31.0 - 32.2   floor A, y 0
//   x 32.2 - 32.7   garden steps, 3 x 0.18 m (treads 0.25 m), walked up (step_up 0.20)
//   x 32.7 - 34.0   the terrace, y 0.54
//   x 34.0 - 35.6   the 1.2 m ledge: platform P at y 1.74 (a running jump from the terrace reaches
//                   1.64 m since pass J, 0.10 m below the lip: the mantle of 2.3)
//   x 35.6 - 37.5   the first gap, 1.9 m (79 % of the jump: the welcome); the lower path under both gaps,
//                   y -0.46 (a fall into either is a 2.2 m drop)
//   x 37.5 - 38.9   platform F, top 1.74, a 0.24 m slab: the lower path passes under it (1.96 m clear)
//   x 38.9 - 41.2   the reach, 2.3 m (96 % of the jump, at the rule's 95 % edge: a full-speed take-off in
//                   the last 0.55 m before F's lip lands on R; coyote time and the mantle carry the rest)
//   x 41.2 - 42.2   platform R, top 1.74, a 0.24 m slab like F (the old F's east metre, unmoved)
//   x 42.2          the 2.2 m drop from R onto the lower path (3.6 m of floor: a run off R lands about
//                   2 m out and rolls about 1 m)
//   x 45.8 - 47.0   a 0.6 m step block S (y 0.14); x 47.0 - 48.0 block H (y 1.14: a 1.0 m mantle from a
//                   standing jump; since pass J a running jump, 1.10 m, clears it)
//   x 48.0          the 1.6 m drop from H onto floor (y -0.46; 3.4 m of floor before the void; hard: the
//                   pass J threshold 12.7 m/s is a free fall of 1.575 m)
//   x 50.2 - 51.4   the safe foothold (a paler slab) before the void
//   x 51.4 - 52.4   the void: a dark channel 5.5 m deep; entering it cuts back (A14.2)
// Zone 2 (x 52.4 - 75) and zone 3 (x 75 - 93) are flat floor at y -0.46 (G). The east end wall at x 93.
// Zone 2, phase B (build_zone2_world; strike points only, never collision, A9.4), the lamp post of
// ACTION 2.6 as the unit (bar G+1.4 plant-only, port G+2.2, crown G+2.6 plant-only, sign bracket G+2.1 at
// x+0.45 plant-only), bollards 0.6 m (sweepable and plantable iron):
//   x 53.3          the phase B start (Strip::start_b): 0.7 m before post 1, 0.9 m clear of the void
//                   (post 1's port is 1.08 m from her shoulder, in the ground arc; the glints re-arm on
//                   the session's first input, so the invitation is not spent while the game loads)
//   x 54.0          post 1, lit at 18:30 (the first flame the pole can take)
//   x 56.15         bollard 1 (from the ground a running jump reaches it; its ordinary bounce comes down on
//                   post 2's bar: every bollard stands 1.15 m before the next post, the distance an ordinary
//                   bounce at a run carries her from the spring to the bar's resolve, measured on the strip)
//   x 57.3          post 2, unlit
//   x 59.45         bollard 2
//   x 60.6          post 3, unlit
//   x 60.95 - 61.4  the pigeon walks here (A10.3: a sweep or a plant near it gathers the pole)
//   x 62.3          the cold hanging bell, G+2.5, on a gallows (post at x 62.9)
//   x 63.9          post 4, lit at 07:10, lit before post 1 (older)
//   x 66.05         bollard 3
//   x 67.2          post 5, unlit; it takes only a morning hour 05:00-09:00 (A6's refusal: the "no").
//                   A plain post: bar and port only (no crown, no sign arm)
//   x 69.35         bollard 4
//   x 70.5          post 6, unlit; a plain post like post 5
//   x 70.0, G+4.97  the high bell (finding 25: the grin): out of every ordinary arc on the strip; a perfect
//                   plant on post 5's bar (feet G+2.75) rises into its reach (G+5.25 until the rework's 0.78 shoulder). Posts 5 and 6 are plain so no
//                   ordinary bar -> bracket -> crown staircase climbs near it (an ordinary bracket bounce
//                   reaches G+3.1, a crown G+3.6). test_feel_b's zone2_layout springs her ordinary off every
//                   plantable point with every exit speed, air input and sweep timing (real hitches): the
//                   bell is never in the air arc. Its gallows stands 1.2 m east, clear of post 6
//   x 72.2 / 73.7   two swinging signs (G+2.15 / G+1.95) on one gallows (post at x 72.95)
// Zone 3 (x 75 - 93): white set dressing behind the play plane (houses, door-lamp posts; phases C-D).
// Zone 1 is longer than the brief's 15 m (x 30 - 45): the drops need room for a roll and the start needs
// room to run, stop and turn before the first obstacle; zones 2 and 3 move east by the same amount (pass J-2:
// zone 1 grew west instead, so zone 2 and its records stay where they were).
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

// The integration (engineer B): a light the list has room for; a full list counts it (never a silent cap).
bool light_room(LabWorldView& v) {
    if (v.light_count < lab_max_lights) return true;
    ++v.lights_dropped;
    return false;
}

constexpr float deg = 3.14159265f / 180.0f;
LabPart shape_part(LabShape shape, LabTint tint, float cx, float y0, float z, float w, float h, float d);   // zone 2 drawn (below)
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

// J4 (pass J-2): the motion layer's numbers (presentation only).
constexpr float stretch_max = 0.06f;          // the rise's stretch at launch speed
constexpr float takeoff_squash = -0.10f;      // the take-off step: 1 + 0.06 - 0.10 = 0.96 tall
constexpr float takeoff_squash_decay = 0.5f;  // per step
constexpr float land_squash_min = 0.03f;      // the landing squash at 4 m/s ...
constexpr float land_squash_max = 0.10f;      // ... and at the hard-landing speed and above
constexpr float head_lead = 0.06f;            // m: how far the head is carried toward the side it turns to
constexpr float yaw_rate = 3.14159265f / 14.0f;       // rad per step: a half turn in 14 steps (0.12 s)
constexpr float head_yaw_rate = 3.14159265f / 7.0f;   // the head's: twice as quick, so it leads
constexpr float lean_gain = 0.25f;            // degrees per m/s^2 of forward acceleration
constexpr float lean_max = 10.0f;
constexpr float lean_rate = 0.2f;             // the lean eases this part of the way per step
constexpr std::int32_t dust_life = 36;        // steps
constexpr float pole_turn_max = 20.0f;        // degrees per step (a sweep's own authored swing is under 15)
constexpr float pole_slide_max = 0.20f;       // m per step
constexpr std::int32_t nudge_steps = 10;      // ACTION 6.3: back over 10 steps

float wrap_deg(float a) {
    while (a > 180.0f) a -= 360.0f;
    while (a <= -180.0f) a += 360.0f;
    return a;
}

// The crossfade's weight: linear (the same share of the change on every step: the least any one step moves).
float blend_weight(float t) {
    return st::clamp01(t);
}

// Moves a toward b by at most rate.
float approach(float a, float b, float rate) {
    if (b > a) return st::min_of(a + rate, b);
    return st::max_of(a - rate, b);
}

// The landing squash's shape: half in on the landing step, full on the next, then out (x 0.75 per step).
float land_envelope(std::int32_t age) {
    if (age < 0 || age > 40) return 0.0f;
    if (age == 0) return 0.5f;
    float e = 1.0f;
    for (std::int32_t i = 1; i < age; ++i) e *= 0.75f;
    return e;
}

std::string_view arc_name(st::ArcKind a) {
    switch (a) {
        case st::ArcKind::None: return "-";
        case st::ArcKind::Jump: return "jump";
        case st::ArcKind::WalkOff: return "walk_off";
        case st::ArcKind::Fixed: return "fixed";
    }
    return "?";
}

// The record's letters in their written order; the rework (format 4) appended U (up pressed), u (up held) and A
// (the dash pressed), so every older 'in' line reads as it always did; the integration (format 5) appended F (focus
// held), R (the wave pressed), Q (Lokum pressed), G (the forge pressed: the U key), M (a screen is open) and L (back to
// the last lamp pressed).
std::string_view buttons_order() {
    return "wdJjSsCcHhPUuAFRQGML";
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
    if (in.up_pressed) b += 'U';
    if (in.up_held) b += 'u';
    if (in.dash_pressed) b += 'A';
    if (in.focus_held) b += 'F';
    if (in.wave_pressed) b += 'R';
    if (in.lokum_pressed) b += 'Q';
    if (in.forge_pressed) b += 'G';
    if (in.screen) b += 'M';
    if (in.back_pressed) b += 'L';
    return b.empty() ? std::string("-") : b;
}

// A letter the rework added: a format-4 record may hold it, and phase A's format 1 (it has no later format: a phase A
// session recorded since the rework); formats 2 and 3 never do.
bool format4_buttons(const LabInput& in) {
    return in.up_pressed || in.up_held || in.dash_pressed;
}

// A letter the integration added: only a format-5 record (a combat chapter) holds one.
bool format5_buttons(const LabInput& in) {
    return in.focus_held || in.wave_pressed || in.lokum_pressed || in.forge_pressed || in.screen || in.back_pressed;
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
    in.up_pressed = false;
    in.up_held = false;
    in.dash_pressed = false;
    in.focus_held = false;
    in.wave_pressed = false;
    in.lokum_pressed = false;
    in.forge_pressed = false;
    in.screen = false;
    in.back_pressed = false;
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
            case 'U': in.up_pressed = true; break;
            case 'u': in.up_held = true; break;
            case 'A': in.dash_pressed = true; break;
            case 'F': in.focus_held = true; break;
            case 'R': in.wave_pressed = true; break;
            case 'Q': in.lokum_pressed = true; break;
            case 'G': in.forge_pressed = true; break;
            case 'M': in.screen = true; break;
            case 'L': in.back_pressed = true; break;
            default: return false;
        }
    }
    return true;
}

bool same_input(const LabInput& a, const LabInput& b) {
    return same_bits(a.move, b.move) && a.walk == b.walk && a.down == b.down && a.jump_held == b.jump_held &&
           a.jump_pressed == b.jump_pressed && a.strike_held == b.strike_held &&
           a.strike_pressed == b.strike_pressed && a.cap_held == b.cap_held && a.cap_pressed == b.cap_pressed &&
           a.hands_held == b.hands_held && a.hands_pressed == b.hands_pressed && a.pad == b.pad &&
           a.up_held == b.up_held && a.up_pressed == b.up_pressed && a.dash_pressed == b.dash_pressed &&
           a.focus_held == b.focus_held && a.wave_pressed == b.wave_pressed && a.lokum_pressed == b.lokum_pressed &&
           a.forge_pressed == b.forge_pressed && a.screen == b.screen && a.back_pressed == b.back_pressed;
}

// The integration: the keys a combat chapter reads beyond the body's.
PlayKeys play_keys(const LabInput& in) {
    PlayKeys k;
    k.up = in.up_held;
    k.up_pressed = in.up_pressed;
    k.focus = in.focus_held;
    k.wave = in.wave_pressed;
    k.lokum = in.lokum_pressed;
    k.forge = in.forge_pressed;
    k.interact = in.hands_pressed;   // E (the lab's hands): in a combat chapter it interacts (talk, a seam house, a door)
    k.back = in.back_pressed;
    k.screen = in.screen;
    return k;
}

// "up" (ruling 5) is not the body's: no rule reads it yet (the up-slash's aim is the combat layer's, later).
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
    b.dash_pressed = in.dash_pressed;
    return b;
}

bool event_kind_from(std::string_view s, st::BodyEventKind& out) {
    const st::BodyEventKind kinds[] = {
        st::BodyEventKind::TookOff,   st::BodyEventKind::Landed,          st::BodyEventKind::Rolled,
        st::BodyEventKind::RollEnded, st::BodyEventKind::Mantled,         st::BodyEventKind::MantleEnded,
        st::BodyEventKind::HeadBump,  st::BodyEventKind::CornerCorrected, st::BodyEventKind::TurnSkid,
        st::BodyEventKind::Footstep,  st::BodyEventKind::VoidCut,         st::BodyEventKind::Respawned,
        st::BodyEventKind::Dashed,    st::BodyEventKind::DashEnded};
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
        if (t.group == 1) {
            s += "strike.";
            s += std::string(st::feel_strike_field(static_cast<std::size_t>(t.field)).key);
        } else if (t.group == 2) {
            s += "feedback.";
            s += std::string(st::feel_feedback_field(static_cast<std::size_t>(t.field)).key);
        } else {
            s += std::string(st::feel_body_field(static_cast<std::size_t>(t.field)).key);
        }
        s += ' ';
        replay_detail::put_float(s, t.value);
        s += "\n";
    }
}

// A tune key of a record: "<body key>", "strike.<key>" or "feedback.<key>" (format 2). False: unknown.
bool tune_key(std::string_view key, std::int32_t format, std::uint8_t& group, std::int32_t& field) {
    group = 0;
    field = -1;
    if (format >= 2 && key.substr(0, 7) == "strike.") {
        const std::string_view k = key.substr(7);
        for (std::size_t i = 0; i < st::feel_strike_field_count(); ++i) {
            if (st::feel_strike_field(i).key == k) {
                group = 1;
                field = static_cast<std::int32_t>(i);
                return true;
            }
        }
        return false;
    }
    if (format >= 2 && key.substr(0, 9) == "feedback.") {
        const std::string_view k = key.substr(9);
        for (std::size_t i = 0; i < st::feel_feedback_field_count(); ++i) {
            if (st::feel_feedback_field(i).key == k) {
                group = 2;
                field = static_cast<std::int32_t>(i);
                return true;
            }
        }
        return false;
    }
    field = field_index(key);
    return field >= 0;
}

bool hitstop_from(std::string_view s, st::HitstopSetting& out) {
    const st::HitstopSetting all[] = {st::HitstopSetting::On, st::HitstopSetting::Reduced, st::HitstopSetting::Off};
    for (st::HitstopSetting h : all) {
        if (st::hitstop_setting_name(h) == s) {
            out = h;
            return true;
        }
    }
    return false;
}

template <typename E>
bool enum_from(std::string_view s, std::int32_t count, std::string_view (*name)(E), E& out) {
    for (std::int32_t i = 0; i < count; ++i) {
        const E e = static_cast<E>(i);
        if (name(e) == s) {
            out = e;
            return true;
        }
    }
    return false;
}

FeelStrikeRecordEvent record_strike_event(std::uint32_t step, const st::StrikeEvent& e) {
    FeelStrikeRecordEvent r;
    r.step = step;
    r.kind = e.kind;
    r.target = e.target;
    r.contact = e.contact;
    r.point = e.point;
    r.perfect = e.perfect;
    r.at = e.at;
    return r;
}

std::string strike_event_line(const FeelStrikeRecordEvent& e) {
    std::string s(st::strike_event_name(e.kind));
    s += " ";
    s += std::string(st::strike_target_name(e.target));
    s += " ";
    s += std::string(st::strike_contact_name(e.contact));
    s += " point ";
    put_i(s, e.point);
    s += e.perfect ? " perfect" : "";
    s += " at (";
    put_fixed(s, e.at.x, 3);
    s += ", ";
    put_fixed(s, e.at.y, 3);
    s += ")";
    return s;
}

bool strike_events_equal(const FeelStrikeRecordEvent& a, const FeelStrikeRecordEvent& b, float tolerance) {
    if (a.step != b.step || a.kind != b.kind || a.target != b.target || a.contact != b.contact || a.point != b.point ||
        a.perfect != b.perfect) {
        return false;
    }
    if (tolerance <= 0.0f) {
        return same_vec(a.at, b.at);
    }
    return std::fabs(a.at.x - b.at.x) <= tolerance && std::fabs(a.at.y - b.at.y) <= tolerance;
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
    // Pass J-2 (J3b, 2026-11-28): the west half moved 3 m west to make room for two gaps: the first one a
    // player meets is 1.9 m (80 % of the 2.40 m running jump: meant to be cleared), the second 2.3 m (the
    // reach: the mantle or coyote time may save it; ACTION 2.6).
    s.blocks.push_back(block(26.0f, 26.6f, -6.0f, 6.0f, c, false));      // west end wall
    s.blocks.push_back(block(26.6f, 30.6f, -6.0f, 0.0f, c, true));       // floor A (the start)
    s.blocks.push_back(block(30.6f, 31.0f, -6.0f, 0.6f, c, false));      // the 0.6 m wall
    s.blocks.push_back(block(31.0f, 32.2f, -6.0f, 0.0f, c, true));       // floor A
    s.blocks.push_back(block(32.2f, 32.45f, -6.0f, 0.18f, c, false));    // garden step 1
    s.blocks.push_back(block(32.45f, 32.7f, -6.0f, 0.36f, c, false));    // garden step 2
    s.blocks.push_back(block(32.7f, 34.0f, -6.0f, 0.54f, c, true));      // the terrace (step 3)
    s.blocks.push_back(block(34.0f, 35.6f, -6.0f, 1.74f, c, true));      // P: the 1.2 m ledge
    s.blocks.push_back(block(35.6f, 45.8f, -6.0f, -0.46f, c, true));     // the lower path
    s.blocks.push_back(block(37.5f, 38.9f, 1.5f, 1.74f, c, true));       // F: across the first gap (1.9 m)
    s.blocks.push_back(block(41.2f, 42.2f, 1.5f, 1.74f, c, true));       // R: across the reach (2.3 m)
    s.blocks.push_back(block(45.8f, 47.0f, -6.0f, 0.14f, c, true));      // S: a 0.6 m step block
    s.blocks.push_back(block(47.0f, 48.0f, -6.0f, 1.14f, c, true));      // H: the 1.6 m drop
    s.blocks.push_back(block(48.0f, 48.6f, -6.0f, -0.46f, c, true));     // floor
    s.blocks.push_back(block(48.6f, 49.8f, -6.0f, -0.46f, StripLook::Foothold, true));   // the foothold
    s.blocks.push_back(block(49.8f, 52.4f, -8.0f, -6.0f, StripLook::Void, false));       // 2.6 m chasm floor
    s.blocks.push_back(block(52.4f, 93.0f, -6.0f, -0.46f, c, true));     // zones 2 and 3: flat floor
    s.blocks.push_back(block(103.0f, 103.6f, -6.0f, 6.0f, c, false));    // east end wall (pass M: moved from x 93 to 103)
    // Zone 2 (iron, phase B): the posts, bollards, bell and signs are strike points (build_zone2_world;
    // feel_tool draws them as statics); two houses stand behind the plane.
    s.blocks.push_back(dressing(57.5f, 61.5f, -0.46f, 3.4f, 2.6f, 5.6f, false));
    s.blocks.push_back(dressing(71.0f, 74.5f, -0.46f, 3.6f, 2.6f, 5.6f, false));
    // Zone 3 (evening, phases C-D): two houses with door-lamp posts.
    s.blocks.push_back(dressing(77.0f, 81.0f, -0.46f, 3.8f, 2.6f, 5.6f, false));
    s.blocks.push_back(dressing(85.0f, 89.0f, -0.46f, 3.5f, 2.6f, 5.6f, false));
    s.blocks.push_back(dressing(81.6f - 0.06f, 81.6f + 0.06f, -0.46f, 1.94f, 1.6f, 1.72f, true));
    s.blocks.push_back(dressing(89.6f - 0.06f, 89.6f + 0.06f, -0.46f, 1.94f, 1.6f, 1.72f, true));
    // Pass M (stage M-1): the vault gap, at the strip's east end, beyond everything (the strip is 10 m longer: the
    // east wall stands at 103 instead of 93), so the six posts, the goal, the 38 m of flat floor the living body's
    // tests run on (x 54.4 - 92.4) and every record stay as they were, and nobody on the way to a lamp ever meets
    // it. Appended last, so every older segment keeps its index. The street goes on to the wall (the gap's floor
    // is the street itself: the lower path); a 0.6 m terrace (4 m: room to land running from a jump and plant); a
    // 3.0 m gap; a lower landing 0.35 m under the terrace that an ordinary vault reaches; the upper landing at the
    // terrace's height 3.6 m from its lip that only a perfect vault reaches in flight (ACTION 8.1: "his bench on
    // the landing"). The lower landing lies more than 0.30 m under the upper lip, so an ordinary vault that comes
    // down on it never mantles up. Walkers hop the 0.25 m and 0.6 m blocks.
    s.blocks.push_back(block(93.0f, 97.5f, -6.0f, -0.46f, c, true));     // east street before vault chasm
    s.blocks.push_back(block(97.5f, 100.5f, -8.0f, -6.0f, StripLook::Void, false));      // 3.0 m east vault chasm
    s.blocks.push_back(block(100.5f, 103.0f, -6.0f, -0.46f, c, true));   // east street after vault chasm
    s.blocks.push_back(block(93.5f, 97.5f, -0.46f, 0.14f, c, true));     // V: the take-off terrace
    s.blocks.push_back(block(100.5f, 101.1f, -0.46f, -0.21f, c, true));  // V: the lower landing
    s.blocks.push_back(block(101.1f, 103.0f, -0.46f, 0.14f, c, true));   // V: the upper landing (to the wall)

    s.start = st::Vec2{27.4f, 0.0f};
    s.zone1_x0 = 26.6f;
    s.zone1_x1 = 52.4f;
    s.zone2_x1 = 75.0f;
    s.zone3_x1 = 103.0f;   // pass M: the vault gap's end (was 93)
    s.gap_x0 = 35.6f;
    s.gap_x1 = 37.5f;
    s.reach_x0 = 38.9f;
    s.reach_x1 = 41.2f;
    s.gap_top_y = 1.74f;
    s.gap_low_y = -0.46f;
    s.vault_lip_x = 97.5f;
    s.vault_far_x = 100.5f;
    s.vault_upper_x = 101.1f;
    s.vault_top_y = 0.14f;
    s.vault_low_y = -0.21f;
    s.camera_x_lo = 32.5f;
    s.camera_x_hi = 97.0f;   // pass M: the vault gap in frame (was 87; nothing west of x 85 frames differently)
    s.zone2_x0 = 52.4f;
    build_strip_collision(s);
    build_zone2_world(s);
    return s;
}

void build_zone2_world(Strip& s) {
    const float g = -0.46f;
    st::StrikeWorld w;
    auto lamp = [](bool lit, std::int32_t hour, std::uint32_t kindled, std::int32_t from, std::int32_t to) {
        st::StrikeLamp l;
        l.lit = lit;
        l.hour_min = lit ? hour : -1;
        l.kindled = kindled;
        l.takes_from_min = from;
        l.takes_to_min = to;
        return l;
    };
    st::add_lamp_post(w, "post_1", 54.0f, g, lamp(true, 18 * 60 + 30, 1u, -1, -1));
    st::add_bollard(w, "bollard_1", 56.15f, g);
    st::add_lamp_post(w, "post_2", 57.3f, g, lamp(false, -1, 0u, -1, -1));
    st::add_bollard(w, "bollard_2", 59.45f, g);
    st::add_lamp_post(w, "post_3", 60.6f, g, lamp(false, -1, 0u, -1, -1));
    st::add_bell(w, "bell", st::Vec2{62.3f, g + 2.5f});
    st::add_lamp_post(w, "post_4", 63.9f, g, lamp(true, 7 * 60 + 10, 0u, -1, -1));
    st::add_bollard(w, "bollard_3", 66.05f, g);
    // posts 5 and 6 are plain posts (bar and port; no crown, no sign arm): under the high bell no ordinary
    // bar -> bracket -> crown staircase can climb into its reach (round 2 of finding 25)
    st::add_lamp_post(w, "post_5", 67.2f, g, lamp(false, -1, 0u, 5 * 60, 9 * 60), st::plain_lamp_post());
    st::add_bollard(w, "bollard_4", 69.35f, g);
    st::add_lamp_post(w, "post_6", 70.5f, g, lamp(false, -1, 0u, -1, -1), st::plain_lamp_post());
    // the rework (ruling 3, REWORK_2026_12.md 15.3): her sweep's shoulder is 1.076 m now (0.78 x), the radii kept, so the
    // bell hangs 0.28 m lower than pass J's G+5.25: measured with zone2_layout's own springs, G+5.03 .. G+4.91 keep both
    // halves of finding 25 (no ordinary spring, hitch or sweep brings it into the arc; a perfect one off post 5's bar
    // rings it, 35 of 50), so G+4.97 sits in the middle of that window
    st::add_bell(w, "high_bell", st::Vec2{70.0f, g + 4.97f});
    st::add_sign(w, "sign_1", st::Vec2{72.2f, g + 2.15f});
    st::add_sign(w, "sign_2", st::Vec2{73.7f, g + 1.95f});
    // Pass M (stage M-1): iron beyond the posts, so that one breath can reach sixteen different things (ACTION
    // A7.7's "his round" count; the brief allows bollards, a bell and signs between or beyond the posts). Zone 2
    // alone gives eleven to a fluent line (its bars are passed over at a run: each lies 1.15 m past a bollard
    // whose bounce clears it). East of x 76.8 (no phase B or goal record comes within a sweep's reach of it) and
    // west of the vault terrace (x 81): no lamp, so the goal and the six posts are untouched. Appended last:
    // every older point keeps its index.
    st::add_bollard(w, "bollard_5", 76.8f, g);                  // a bounce off the first new iron ...
    st::add_sign(w, "sign_3", st::Vec2{77.9f, g + 1.85f});      // ... a sign struck on its rise ...
    st::add_bollard(w, "bollard_6", 78.9f, g);                  // ... a second bollard to bounce on ...
    st::add_bell(w, "lane_bell", st::Vec2{80.0f, g + 2.45f});   // ... a bell (it outranks iron in the choice,
    st::add_sign(w, "sign_4", st::Vec2{80.8f, g + 2.05f});      // A2.2, so it hangs before the last sign)
    st::StrikeLiving pigeon;
    pigeon.id = "pigeon";
    pigeon.at = st::Vec2{60.95f, g + 0.12f};
    pigeon.radius = 0.12f;
    w.living.push_back(pigeon);
    // Every coordinate as its 4-decimal text reads back (probe_feel.json writes them so): the compiled world
    // and the file's are then equal bit for bit (-0.46f + 1.4f is not the float nearest 0.94).
    auto canon = [](float& v) {
        double d = 0.0;
        if (st::parse_double(st::fmt_num(static_cast<double>(v), 4), d)) {
            v = static_cast<float>(d);
        }
    };
    for (st::StrikePoint& p : w.points) {
        canon(p.at.x);
        canon(p.at.y);
    }
    for (st::StrikeLamp& l : w.lamps) {
        canon(l.flame.x);
        canon(l.flame.y);
    }
    for (st::StrikeLiving& l : w.living) {
        canon(l.at.x);
        canon(l.at.y);
    }
    s.world = w;
    s.start_b = st::Vec2{53.3f, g};
    s.pigeon_x0 = 60.95f;
    s.pigeon_x1 = 61.4f;
    s.pigeon_speed = 0.3f;
    s.pigeon_pause = 90;
}

std::uint64_t strike_world_hash(const st::StrikeWorld& w) {
    lab_detail::Fnv d;
    d.put(static_cast<std::int64_t>(w.points.size()));
    for (const st::StrikePoint& p : w.points) {
        d.put(static_cast<std::int64_t>(p.kind));
        d.bits(p.at.x);
        d.bits(p.at.y);
        d.bits(p.half_width);
        d.put((p.sweep ? 1 : 0) + (p.plant ? 2 : 0) + (p.present ? 4 : 0) + (p.bird ? 8 : 0));
        d.put(p.lamp);
    }
    d.put(static_cast<std::int64_t>(w.lamps.size()));
    for (const st::StrikeLamp& l : w.lamps) {
        d.bits(l.flame.x);
        d.bits(l.flame.y);
        d.put((l.lit ? 1 : 0) + (l.fixed ? 2 : 0) + (l.lokum ? 4 : 0));
        d.put(l.hour_min);
        d.put(static_cast<std::int64_t>(l.kindled));
        d.put(l.takes_from_min);
        d.put(l.takes_to_min);
    }
    d.put(static_cast<std::int64_t>(w.living.size()));
    for (const st::StrikeLiving& l : w.living) {
        d.bits(l.at.x);
        d.bits(l.at.y);
        d.bits(l.radius);
        d.put(l.present ? 1 : 0);
    }
    d.put(static_cast<std::int64_t>(w.karaltilar.size()));
    d.put(static_cast<std::int64_t>(w.windows.size()));
    return d.h;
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
    // The voids: real chasms where walking off drops Lale visibly into the abyss before respawn.
    st::CollisionBox v1;
    v1.lo = st::Vec2{49.8f, -6.0f};
    v1.hi = st::Vec2{52.4f, -1.9f};
    s.collision.voids.push_back(v1);
    st::CollisionBox v2;
    v2.lo = st::Vec2{97.5f, -6.0f};
    v2.hi = st::Vec2{100.5f, -1.9f};
    s.collision.voids.push_back(v2);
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
    const float av[14] = {a.start.x, a.start.y, a.zone1_x0, a.zone1_x1, a.zone2_x1, a.zone3_x1,  a.gap_x0,
                          a.gap_x1,  a.gap_top_y, a.gap_low_y, a.camera_x_lo, a.camera_x_hi, a.reach_x0, a.reach_x1};
    const float bv[14] = {b.start.x, b.start.y, b.zone1_x0, b.zone1_x1, b.zone2_x1, b.zone3_x1,  b.gap_x0,
                          b.gap_x1,  b.gap_top_y, b.gap_low_y, b.camera_x_lo, b.camera_x_hi, b.reach_x0, b.reach_x1};
    for (std::int32_t i = 0; i < 14; ++i) {
        if (!same_bits(av[i], bv[i])) {
            why = "strip number " + st::fmt_int(i) + " differs";
            return false;
        }
    }
    if (strike_world_hash(a.world) != strike_world_hash(b.world)) {
        why = "zone 2's strike points, lamps or living differ";
        return false;
    }
    const float ap[6] = {a.start_b.x, a.start_b.y, a.zone2_x0, a.pigeon_x0, a.pigeon_x1, a.pigeon_speed};
    const float bp[6] = {b.start_b.x, b.start_b.y, b.zone2_x0, b.pigeon_x0, b.pigeon_x1, b.pigeon_speed};
    for (std::int32_t i = 0; i < 6; ++i) {
        if (!same_bits(ap[i], bp[i])) {
            why = "zone 2 number " + st::fmt_int(i) + " differs";
            return false;
        }
    }
    if (a.pigeon_pause != b.pigeon_pause) {
        why = "the pigeon's pause differs";
        return false;
    }
    if (a.combat != b.combat) {
        why = "the combat switch differs";
        return false;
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
    if (const st::json::Value* sk = root.find("strike")) {
        st::json::Fields sf(*sk, diag, "strike");
        st::StrikeWorld w;
        if (const st::json::Value* pts = sf.opt("points")) {
            if (!pts->is_array()) {
                diag.error(*pts, "strike.points: not an array");
            } else {
                for (std::size_t i = 0; i < pts->size(); ++i) {
                    st::StrikePoint pt;
                    if (st::parse_strike_point(pts->at(i), st::Vec2{0.0f, 0.0f}, pt, diag)) {
                        w.points.push_back(pt);
                    }
                }
            }
        }
        if (const st::json::Value* ls = sf.opt("lamps")) {
            if (!ls->is_array()) {
                diag.error(*ls, "strike.lamps: not an array");
            } else {
                for (std::size_t i = 0; i < ls->size(); ++i) {
                    st::json::Fields f(ls->at(i), diag, "strike.lamps[]");
                    st::StrikeLamp l;
                    l.id = f.str("id", "");
                    float fl[2] = {0.0f, 0.0f};
                    f.floats("flame", fl, 2, true);
                    l.flame = st::Vec2{fl[0], fl[1]};
                    l.lit = f.flag("lit", false);
                    l.hour_min = f.int32("hour", -1);
                    l.kindled = static_cast<std::uint32_t>(st::max_of(0, f.int32("kindled", 0)));
                    l.fixed = f.flag("fixed", false);
                    float tk[2] = {-1.0f, -1.0f};
                    f.floats("takes", tk, 2, false);
                    l.takes_from_min = static_cast<std::int32_t>(tk[0]);
                    l.takes_to_min = static_cast<std::int32_t>(tk[1]);
                    f.finish();
                    w.lamps.push_back(l);
                }
            }
        }
        if (const st::json::Value* lv = sf.opt("living")) {
            if (!lv->is_array()) {
                diag.error(*lv, "strike.living: not an array");
            } else {
                for (std::size_t i = 0; i < lv->size(); ++i) {
                    st::json::Fields f(lv->at(i), diag, "strike.living[]");
                    st::StrikeLiving l;
                    l.id = f.str("id", "");
                    float at[2] = {0.0f, 0.0f};
                    f.floats("at", at, 2, true);
                    l.at = st::Vec2{at[0], at[1]};
                    l.radius = f.num("radius", l.radius);
                    f.finish();
                    w.living.push_back(l);
                }
            }
        }
        if (const st::json::Value* pv = sf.opt("pigeon")) {
            st::json::Fields f(*pv, diag, "strike.pigeon");
            float path[2] = {s.pigeon_x0, s.pigeon_x1};
            if (f.floats("path", path, 2, false)) {
                s.pigeon_x0 = path[0];
                s.pigeon_x1 = path[1];
            }
            s.pigeon_speed = f.num("speed", s.pigeon_speed);
            s.pigeon_pause = f.int32("pause_steps", s.pigeon_pause);
            f.finish();
        }
        float sb[2] = {s.start_b.x, s.start_b.y};
        if (sf.floats("start", sb, 2, false)) {
            s.start_b = st::Vec2{sb[0], sb[1]};
        }
        sf.opt("about");
        sf.finish();
        for (st::StrikePoint& pt : w.points) {
            if (pt.lamp >= static_cast<std::int32_t>(w.lamps.size())) {
                diag.error(*sk, "strike: point " + pt.id + " names lamp " + st::fmt_int(pt.lamp) + ", which does not exist");
            }
        }
        s.world = w;
    }
    // the integration (st_play.h): the fight's data, regions, seams, the townsperson, the updrafts (ground lamps join the
    // strike world, named segments are found in the collision)
    read_probe_play(root, s.collision, s.world, s.play, diag);
    LabCameraParams cam;
    if (const st::json::Value* lab = root.find("lab")) {
        st::json::Fields lf(*lab, diag, "lab");
        if (const st::json::Value* sv = lf.opt("strip")) {
            st::json::Fields f(*sv, diag, "lab.strip");
            float v2[2] = {s.start.x, s.start.y};
            if (f.floats("start", v2, 2, false)) {
                s.start = st::Vec2{v2[0], v2[1]};
            }
            float gate[2] = {0.0f, 0.0f};
            if (f.floats("gate", gate, 2, false)) {
                s.play.has_gate = true;   // the east gate (the portal): data, not the old x < 160 m search
                s.play.gate = st::Vec2{gate[0], gate[1]};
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
            float r[2] = {s.reach_x0, s.reach_x1};
            if (f.floats("reach", r, 2, false)) {
                s.reach_x0 = r[0];
                s.reach_x1 = r[1];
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
            cam.dead_up = f.num("dead_up", cam.dead_up);
            cam.dead_down = f.num("dead_down", cam.dead_down);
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
        s.combat = lf.flag("combat", s.combat);   // ruling 2: the chapter's combat switch (off when absent)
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
    s.probe_hash = play_strip_hash(s);   // ruling 33: a combat record names the strip it was made on
    strip = s;
    camera = cam;
    return true;
}

std::uint64_t play_strip_hash(const Strip& s) {
    lab_detail::Fnv d;
    d.put(static_cast<std::int64_t>(collision_hash(s.collision)));
    d.put(static_cast<std::int64_t>(strike_world_hash(s.world)));
    d.put(static_cast<std::int64_t>(play_chapter_hash(s.play)));
    d.put(s.combat ? 1 : 0);
    d.bits(s.start.x);
    d.bits(s.start.y);
    return d.h;
}

// ---- pass K: the backdrop cards ----

bool cards_from_backdrop_json(std::string_view text, std::string_view street, std::vector<LabCard>& cards,
                              std::vector<std::string>& messages) {
    cards.clear();
    st::json::Value root;
    st::json::ParseError pe;
    if (!st::json::parse(text, root, pe)) {
        messages.push_back(pe.format("backdrop.json"));
        return false;
    }
    st::json::Diag diag("backdrop.json");
    const st::json::Value* tiles = root.is_object() ? root.find("tiles") : nullptr;
    if (tiles == nullptr || !tiles->is_array() || tiles->size() == 0) {
        diag.error(root, "no \"tiles\" list");
    } else {
        std::int32_t n_front = 0;
        std::int32_t n_far = 0;
        for (std::size_t i = 0; i < tiles->size(); ++i) {
            st::json::Fields f(tiles->at(i), diag, "tiles[]");
            const std::string layer = f.str("layer", "");
            float r[4] = {0.0f, 0.0f, 0.0f, 0.0f};
            const bool has_rect = f.floats("rect", r, 4, true);
            LabCard c;
            c.z = f.num("z", 0.0f);
            if (layer == "front") {
                c.asset = "bkd_" + std::string(street) + "_front_" + st::fmt_int(n_front++);
                c.nits = lab_card_nits_front;
            } else if (layer == "far") {
                c.asset = "bkd_" + std::string(street) + "_far_" + st::fmt_int(n_far++);
                c.nits = lab_card_nits_far;
            } else {
                diag.error(tiles->at(i), "tiles[]: layer must be \"front\" or \"far\"");
                continue;
            }
            if (!has_rect || !(r[1] > r[0]) || !(r[3] > r[2])) {
                diag.error(tiles->at(i), "tiles[]: rect must be [x0, x1, y0, y1] with x1 > x0 and y1 > y0");
                continue;
            }
            c.x = 0.5f * (r[0] + r[1]);
            c.y = r[2];
            c.width = r[1] - r[0];
            c.height = r[3] - r[2];
            cards.push_back(c);
        }
    }
    for (const std::string& e : diag.errors()) {
        messages.push_back(e);
    }
    if (!diag.ok()) {
        cards.clear();
        return false;
    }
    sort_cards_far_to_near(cards);
    return true;
}

void sort_cards_far_to_near(std::vector<LabCard>& cards) {
    // insertion sort: a handful of cards, stable, no <algorithm> needed
    for (std::size_t i = 1; i < cards.size(); ++i) {
        LabCard c = cards[i];
        std::size_t j = i;
        while (j > 0) {
            const LabCard& p = cards[j - 1];
            const bool before = c.z > p.z || (c.z == p.z && (c.x < p.x || (c.x == p.x && c.asset < p.asset)));
            if (!before) {
                break;
            }
            cards[j] = cards[j - 1];
            --j;
        }
        cards[j] = c;
    }
}

bool read_probe_feel_backdrop(const st::json::Value& root, std::vector<LabCard>& cards, float& goal_end_hour,
                              std::vector<std::string>& messages) {
    cards.clear();
    goal_end_hour = lab_goal_dusk_hour;
    if (!root.is_object()) {
        return false;
    }
    st::json::Diag diag("probe_feel.json");
    if (const st::json::Value* h = root.find("goal_end_hour")) {
        if (h->is_number()) {
            goal_end_hour = h->as_float(lab_goal_dusk_hour);
        } else {
            diag.warn(*h, "goal_end_hour: not a number (ignored)");
        }
    }
    if (const st::json::Value* list = root.find("backdrop")) {
        if (!list->is_array()) {
            diag.warn(*list, "backdrop: not a list (no cards)");
        } else {
            for (std::size_t i = 0; i < list->size(); ++i) {
                st::json::Diag one("probe_feel.json");
                st::json::Fields f(list->at(i), one, "backdrop[]");
                LabCard c;
                c.asset = f.str("asset", "");
                c.x = f.req_num("x");
                c.y = f.req_num("y");
                c.z = f.req_num("z");
                c.width = f.req_num("width");
                c.height = f.req_num("height");
                c.nits = f.num("nits", c.nits);
                c.facing = f.str("facing", "front");
                float scale[2] = {1.0f, 1.0f};
                float offset[2] = {0.0f, 0.0f};
                if (f.has("scale")) f.floats("scale", scale, 2, false);
                if (f.has("offset")) f.floats("offset", offset, 2, false);
                c.scale_x = scale[0];
                c.scale_y = scale[1];
                c.offset_x = offset[0];
                c.offset_y = offset[1];
                f.finish();
                if (c.facing != "front" && c.facing != "up" && c.facing != "west" && c.facing != "east") {
                    one.error(list->at(i), "backdrop[]: facing must be front, up, west or east");
                }
                if (c.asset.empty()) {
                    one.error(list->at(i), "backdrop[]: no asset id");
                }
                if (!(c.width > 0.0f) || !(c.height > 0.0f) || c.nits < 0.0f) {
                    one.error(list->at(i), "backdrop[]: width and height must be > 0, nits >= 0");
                }
                if (!(c.scale_x >= 0.25f && c.scale_x <= 4.0f) || !(c.scale_y >= 0.25f && c.scale_y <= 4.0f) ||
                    !(std::fabs(c.offset_x) <= 100.0f) || !(std::fabs(c.offset_y) <= 100.0f)) {
                    one.error(list->at(i), "backdrop[]: scale must be 0.25 - 4 and offset at most 100 m");
                }
                for (const std::string& w : one.warnings()) {
                    messages.push_back(w);
                }
                if (!one.ok()) {
                    for (const std::string& e : one.errors()) {
                        messages.push_back(e + " (card left out)");
                    }
                    continue;
                }
                cards.push_back(c);
            }
        }
    }
    for (const std::string& w : diag.warnings()) {
        messages.push_back(w);
    }
    sort_cards_far_to_near(cards);
    return true;
}

void backdrop_frame_statics(const std::vector<LabCard>& cards, const std::vector<bool>* present, std::vector<LabStatic>& out,
                            std::vector<std::string>& skipped) {
    out.clear();
    std::vector<LabCard> order = cards;
    sort_cards_far_to_near(order);
    for (std::size_t i = 0; i < order.size(); ++i) {
        const LabCard& c = order[i];
        bool have = true;
        if (present != nullptr) {
            for (std::size_t k = 0; k < cards.size(); ++k) {
                if (cards[k].asset == c.asset) {
                    have = k < present->size() && (*present)[k];
                    break;
                }
            }
        }
        if (!have) {
            skipped.push_back("backdrop card " + c.asset + " not imported: skipped");
            continue;
        }
        LabStatic item;
        item.asset = c.asset;
        item.pos = st::Vec3{c.x + c.offset_x, c.y + c.offset_y, c.z};
        // the card's own width / height axes: x / y for a front card, x / z for a top, z / y for a flank
        if (c.facing == "up") {
            item.scale = st::Vec3{c.scale_x, 1.0f, c.scale_y};
        } else if (c.facing == "west" || c.facing == "east") {
            item.scale = st::Vec3{1.0f, c.scale_y, c.scale_x};
        } else {
            item.scale = st::Vec3{c.scale_x, c.scale_y, 1.0f};
        }
        item.slot = "emit_card";
        item.nits = c.nits;
        item.shadows = false;
        out.push_back(item);
    }
}

// =================================================================================================
// Stage 2 of the play line from generated pieces: the kit (probe_feel.json "kit")
// =================================================================================================
const char* kit_role_name(LabKitRole r) {
    switch (r) {
        case LabKitRole::Post: return "post";
        case LabKitRole::Lantern: return "lantern";
        case LabKitRole::Bollard: return "bollard";
        case LabKitRole::Bell: return "bell";
        case LabKitRole::Board: return "board";
        case LabKitRole::Gallows: return "gallows";
        case LabKitRole::SignPost: return "sign_post";
        case LabKitRole::DoorLamp: return "door_lamp";
        case LabKitRole::Wall: return "wall";
        case LabKitRole::Top: return "top";
    }
    return "?";
}

bool kit_role_from_name(std::string_view name, LabKitRole& out) {
    const LabKitRole all[] = {LabKitRole::Post, LabKitRole::Lantern, LabKitRole::Bollard, LabKitRole::Bell, LabKitRole::Board,
                              LabKitRole::Gallows, LabKitRole::SignPost, LabKitRole::DoorLamp, LabKitRole::Wall, LabKitRole::Top};
    for (const LabKitRole r : all) {
        if (name == kit_role_name(r)) {
            out = r;
            return true;
        }
    }
    return false;
}

bool kit_role_moving(LabKitRole r) {
    return r == LabKitRole::Post || r == LabKitRole::Lantern || r == LabKitRole::Bollard || r == LabKitRole::Bell ||
           r == LabKitRole::Board;
}

namespace lab_kit_detail {

bool read_vec3(st::json::Fields& f, std::string_view key, st::Vec3& out, bool required) {
    float v[3] = {0.0f, 0.0f, 0.0f};
    if (!f.floats(key, v, 3, required)) return false;
    out = st::Vec3{v[0], v[1], v[2]};
    return true;
}

// A list of statics ({"asset", "pos", "scale"?, "tint"?, "shadows"?}): a piece's stand_in, the ground's stand-in or bed.
void read_statics(const st::json::Value& list, st::json::Diag& diag, std::string_view what, std::vector<LabStatic>& out) {
    if (!list.is_array()) {
        diag.warn(list, std::string(what) + ": not a list (none)");
        return;
    }
    for (std::size_t j = 0; j < list.size(); ++j) {
        st::json::Fields g(list.at(j), diag, std::string(what) + "[]");
        LabStatic st_in;
        st_in.asset = g.str("asset", "");
        read_vec3(g, "pos", st_in.pos, true);
        read_vec3(g, "scale", st_in.scale, false);
        st_in.tint = g.str("tint", "");
        st_in.shadows = g.flag("shadows", true);
        g.finish();
        if (!st_in.asset.empty()) out.push_back(st_in);
    }
}

}  // namespace lab_kit_detail

bool read_probe_feel_kit(const st::json::Value& root, const st::StrikeWorld& world, LabKit& kit, std::vector<std::string>& messages) {
    kit = LabKit();
    if (!root.is_object()) {
        return false;
    }
    const st::json::Value* k = root.find("kit");
    if (k == nullptr) {
        return true;
    }
    st::json::Diag diag("probe_feel.json");
    if (!k->is_object()) {
        diag.warn(*k, "kit: not an object (no kit: the lab's shapes are drawn)");
    } else {
        if (const st::json::Value* covers = k->find("covers")) {
            if (covers->is_array()) {
                for (std::size_t i = 0; i < covers->size(); ++i) {
                    if (covers->at(i).is_string()) kit.covers.push_back(std::string(covers->at(i).as_string()));
                }
            } else {
                diag.warn(*covers, "kit.covers: not a list (ignored)");
            }
        }
        // ground fix: the blocks the ground covers and its bed (probe_feel.json); its limits and the bed's planes (lab_kit.json)
        if (const st::json::Value* gs = k->find("ground_stand_in")) {
            lab_kit_detail::read_statics(*gs, diag, "kit.ground_stand_in", kit.ground_stand_in);
        }
        if (const st::json::Value* gb = k->find("ground_bed")) {
            lab_kit_detail::read_statics(*gb, diag, "kit.ground_bed", kit.ground_bed);
        }
        if (const st::json::Value* gx = k->find("ground_x")) {
            if (gx->is_array() && gx->size() == 2 && gx->at(0).is_number() && gx->at(1).is_number()) {
                kit.has_ground_x = true;
                kit.ground_x0 = gx->at(0).as_float(0.0f);
                kit.ground_x1 = gx->at(1).as_float(0.0f);
            } else {
                diag.warn(*gx, "kit.ground_x: not two numbers (ignored)");
            }
        }
        if (const st::json::Value* bed = k->find("bed")) {
            const st::json::Value* fz = bed->find("front_z");
            const st::json::Value* ty = bed->find("top_y");
            if (fz != nullptr && ty != nullptr && fz->is_number() && ty->is_number()) {
                kit.has_bed = true;
                kit.bed_front_z = fz->as_float(0.0f);
                kit.bed_top_y = ty->as_float(0.0f);
            } else {
                diag.warn(*bed, "kit.bed: needs front_z and top_y (ignored)");
            }
        }
        const st::json::Value* list = k->find("pieces");
        if (list == nullptr || !list->is_array()) {
            diag.warn(*k, "kit: no \"pieces\" list (no kit)");
        } else {
            for (std::size_t i = 0; i < list->size(); ++i) {
                st::json::Diag one("probe_feel.json");
                st::json::Fields f(list->at(i), one, "kit.pieces[]");
                LabKitPiece pc;
                pc.asset = f.str("asset", "");
                pc.thing = f.str("thing", "");
                const std::string role = f.str("role", "");
                const std::string point = f.str("point", "");
                lab_kit_detail::read_vec3(f, "pos", pc.pos, true);
                if (const st::json::Value* si = f.opt("stand_in")) {
                    lab_kit_detail::read_statics(*si, one, "kit.pieces[].stand_in", pc.stand_in);
                }
                if (const st::json::Value* ms = f.opt("marks")) {
                    if (!ms->is_array()) {
                        one.warn(*ms, "kit.pieces[].marks: not a list (none)");
                    } else {
                        for (std::size_t j = 0; j < ms->size(); ++j) {
                            st::json::Fields g(ms->at(j), one, "kit.pieces[].marks[]");
                            LabKitMark mk;
                            const std::string mp = g.str("point", "");
                            lab_kit_detail::read_vec3(g, "at", mk.at, true);
                            g.finish();
                            for (std::size_t q = 0; q < world.points.size(); ++q) {
                                if (world.points[q].id == mp) mk.point = static_cast<std::int32_t>(q);
                            }
                            if (mk.point < 0) {
                                one.warn(ms->at(j), "kit.pieces[].marks[]: no strike point '" + mp + "' in this world (mark left out)");
                            } else {
                                pc.marks.push_back(mk);
                            }
                        }
                    }
                }
                f.finish();
                if (pc.asset.empty()) one.error(list->at(i), "kit.pieces[]: no asset id");
                if (!kit_role_from_name(role, pc.role)) one.error(list->at(i), "kit.pieces[]: unknown role '" + role + "'");
                if (one.ok() && kit_role_moving(pc.role)) {
                    for (std::size_t q = 0; q < world.points.size(); ++q) {
                        if (world.points[q].id == point) pc.point = static_cast<std::int32_t>(q);
                    }
                    if (pc.point < 0) one.error(list->at(i), "kit.pieces[]: " + pc.asset + " names no strike point of this world ('" + point + "')");
                }
                if (one.ok() && static_cast<std::int32_t>(kit.pieces.size()) >= lab_max_kit_pieces) {
                    one.error(list->at(i), "kit.pieces[]: more than lab_max_kit_pieces");
                }
                for (const std::string& w : one.warnings()) messages.push_back(w);
                if (!one.ok()) {
                    for (const std::string& e : one.errors()) messages.push_back(e + " (piece left out)");
                    continue;
                }
                kit.pieces.push_back(pc);
            }
        }
    }
    for (const std::string& w : diag.warnings()) messages.push_back(w);
    return true;
}

LabStatic kit_mark_static(const LabKitPiece& pc, const LabKitMark& m) {
    LabStatic s;
    s.asset = "shape_sphere";
    s.pos = st::Vec3{pc.pos.x + m.at.x, pc.pos.y + m.at.y - 0.5f * lab_kit_mark_m, pc.pos.z + m.at.z};   // the disc's foot
    s.scale = st::Vec3{lab_kit_mark_m, lab_kit_mark_m, lab_kit_mark_depth_m};
    s.tint = lab_polish_tint;
    s.shadows = false;
    return s;
}

void kit_frame_statics(const LabKit& kit, const std::vector<bool>* present, std::vector<LabStatic>& out, bool& ground_complete,
                       std::vector<std::string>& lines) {
    out.clear();
    ground_complete = false;
    // The ground is all or nothing: its tiles stand where the covered cards are (the wall tiles 1 cm behind the front
    // card, the top tiles on the "up" card's plane), so an incomplete ground draws none of its tiles and the cards
    // alone show the stone (no double image, no z-fighting).
    std::int32_t ground = 0;
    std::int32_t ground_there = 0;
    for (std::size_t i = 0; i < kit.pieces.size(); ++i) {
        const LabKitPiece& pc = kit.pieces[i];
        if (pc.role == LabKitRole::Wall || pc.role == LabKitRole::Top) {
            ++ground;
            if (present != nullptr && i < present->size() && (*present)[i]) ++ground_there;
        }
    }
    ground_complete = ground > 0 && ground_there == ground;
    std::int32_t there = 0;
    std::vector<std::string> missing;
    std::int32_t missing_n = 0;
    for (std::size_t i = 0; i < kit.pieces.size(); ++i) {
        const LabKitPiece& pc = kit.pieces[i];
        const bool have = present != nullptr && i < present->size() && (*present)[i];
        const bool is_ground = pc.role == LabKitRole::Wall || pc.role == LabKitRole::Top;
        if (have && !(is_ground && !ground_complete)) {
            ++there;
            if (!kit_role_moving(pc.role)) {
                LabStatic item;
                item.asset = pc.asset;
                item.pos = pc.pos;
                item.shadows = true;
                out.push_back(item);
            }
            if (pc.role == LabKitRole::Post || pc.role == LabKitRole::Bollard) {
                // ground fix, item 5: a standing piece's strike marks (its bar, crown, bracket, its cap's edge) on its own
                // surface; a hung piece's swing with it (world_view)
                for (const LabKitMark& m : pc.marks) out.push_back(kit_mark_static(pc, m));
            }
            continue;
        }
        if (have) continue;   // a ground tile that is there, left out with the rest of an incomplete ground
        bool listed = false;
        for (const std::string& m : missing) listed = listed || m == pc.asset;
        if (!listed) {
            ++missing_n;
            missing.push_back(pc.asset);
        }
        for (const LabStatic& s : pc.stand_in) out.push_back(s);
    }
    // ground fix: the blocks the ground covers while it is not complete, its bed when it is (all or nothing, as the cards)
    for (const LabStatic& s : ground_complete ? kit.ground_bed : kit.ground_stand_in) out.push_back(s);
    std::string line = "kit: " + st::fmt_int(there) + " of " + st::fmt_int(static_cast<std::int64_t>(kit.pieces.size())) +
                       " pieces drawn as meshes; the ground " + (ground_complete ? "complete (its cards and blocks hidden, its bed drawn)" :
                       (ground_there > 0 ? "incomplete (" + st::fmt_int(ground_there) + " of " + st::fmt_int(ground) +
                                               " there; none of its tiles drawn, the cards stay)"
                                         : "absent (the cards stay)"));
    lines.push_back(line);
    if (missing_n > 0) {
        std::string names;
        for (std::size_t k = 0; k < missing.size() && k < 12; ++k) names += (k == 0 ? "" : ", ") + missing[k];
        lines.push_back("kit: not imported, drawn as the pale shapes: " + names + (missing_n > 12 ? " and " + st::fmt_int(missing_n - 12) + " more" : ""));
    }
}

std::vector<LabCard> cards_not_covered(const std::vector<LabCard>& cards, const LabKit& kit, bool ground_complete) {
    std::vector<LabCard> out;
    for (const LabCard& c : cards) {
        bool hide = false;
        if (ground_complete) {
            for (const std::string& a : kit.covers) {
                if (a == c.asset) hide = true;
            }
        }
        if (!hide) out.push_back(c);
    }
    return out;
}

void sign_post_stand_in(float post_x, const std::vector<float>& board_x, float z, std::vector<LabPart>& out) {
    const float ground = -0.46f;
    const float top = ground + 2.6f;
    float x0 = post_x;
    float x1 = post_x;
    for (const float b : board_x) {
        x0 = st::min_of(x0, b);
        x1 = st::max_of(x1, b);
    }
    out.push_back(lab_detail::shape_part(LabShape::Cylinder, LabTint::Chalk, post_x, ground, z, 0.10f, top + 0.06f - ground, 0.10f));
    out.push_back(lab_detail::shape_part(LabShape::Box, LabTint::Chalk, 0.5f * (x0 + x1), top, z, x1 - x0 + 0.3f, 0.05f, 0.05f));
}

// =================================================================================================
// Pass K2: the street's look (probe_feel.json "look")
// =================================================================================================
namespace lab_look_detail {

struct NumField {
    const char* key;
    bool LabLook::*has;
    float LabLook::*value;
    float lo;
    float hi;
};

struct RgbField {
    const char* key;
    bool LabLook::*has;
    LabLookRgb LabLook::*value;
    float lo;
    float hi;
};

const NumField num_fields[] = {
    {"fog_density_scale", &LabLook::has_fog_density_scale, &LabLook::fog_density_scale, 0.0f, 4.0f},
    {"sky_light_intensity", &LabLook::has_sky_light_intensity, &LabLook::sky_light_intensity, 0.0f, 10.0f},
    {"exposure_bias_ev", &LabLook::has_exposure_bias_ev, &LabLook::exposure_bias_ev, -3.0f, 3.0f},
    {"grade_temperature_k", &LabLook::has_grade_temperature_k, &LabLook::grade_temperature_k, 1500.0f, 15000.0f},
    {"grade_tint", &LabLook::has_grade_tint, &LabLook::grade_tint, -1.0f, 1.0f},
    {"grade_saturation", &LabLook::has_grade_saturation, &LabLook::grade_saturation, 0.0f, 2.0f},
    {"grade_contrast", &LabLook::has_grade_contrast, &LabLook::grade_contrast, 0.5f, 1.5f},
    {"key_lux", &LabLook::has_key_lux, &LabLook::key_lux, 0.0f, 20.0f},
    {"key_elevation_deg", &LabLook::has_key_elevation_deg, &LabLook::key_elevation_deg, 2.0f, 89.0f},
    {"key_azimuth_deg", &LabLook::has_key_azimuth_deg, &LabLook::key_azimuth_deg, -180.0f, 180.0f},
};

const RgbField rgb_fields[] = {
    {"fog_color", &LabLook::has_fog_color, &LabLook::fog_color, 0.0f, 4.0f},
    {"sky_light_tint", &LabLook::has_sky_light_tint, &LabLook::sky_light_tint, 0.0f, 4.0f},
    {"grade_gain", &LabLook::has_grade_gain, &LabLook::grade_gain, 0.0f, 4.0f},
    {"grade_shadow_tint", &LabLook::has_grade_shadow_tint, &LabLook::grade_shadow_tint, -0.2f, 0.2f},
    {"grade_highlight_tint", &LabLook::has_grade_highlight_tint, &LabLook::grade_highlight_tint, -0.5f, 0.5f},
    {"key_color", &LabLook::has_key_color, &LabLook::key_color, 0.0f, 4.0f},
};

// the repair after the integration's review (finding 5): a region's own look also says these (the street's may too)
const NumField more_num_fields[] = {
    {"sky_luminance", &LabLook::has_sky_luminance, &LabLook::sky_luminance, 0.0f, 100.0f},
};

struct BoolField {
    const char* key;
    bool LabLook::*has;
    bool LabLook::*value;
};

const BoolField bool_fields[] = {
    {"sun", &LabLook::has_sun, &LabLook::sun},
    {"cards", &LabLook::has_cards, &LabLook::cards},
};

constexpr float deg_to_rad = 3.14159265f / 180.0f;
constexpr float lab_day_from_hour = 6.0f;   // the probe sky's arc: sunrise 06:00 ...
constexpr float lab_day_to_hour = 18.0f;    // ... sunset 18:00 (SunturnProbeSky.cpp)

float clamp_note(float x, float lo, float hi, const std::string& name, std::string& clamped) {
    const float c = x < lo ? lo : (x > hi ? hi : x);
    if (c != x) {
        clamped += std::string(clamped.empty() ? "" : ", ") + name + " " + st::fmt_num(static_cast<double>(x), 4) + " -> " +
                   st::fmt_num(static_cast<double>(c), 4);
    }
    return c;
}

// One look object's fields (the probe's "look", a region's own): `where` starts every message ("look", "region_looks.memory").
void read_look_object(const st::json::Value& v, const std::string& where, LabLook& look, std::vector<std::string>& messages) {
    std::string clamped;
    for (std::size_t i = 0; i < v.size(); ++i) {
        const st::json::Member& m = v.member(i);
        if (m.key == "about") {
            continue;
        }
        bool known = false;
        auto try_number = [&](const NumField& f) {
            if (known || m.key != f.key) {
                return;
            }
            known = true;
            if (!m.value.is_number()) {
                messages.push_back(where + ": " + m.key + ": not a number (ignored)");
                return;
            }
            look.*(f.value) = clamp_note(m.value.as_float(0.0f), f.lo, f.hi, m.key, clamped);
            look.*(f.has) = true;
        };
        for (const NumField& f : num_fields) {
            try_number(f);
        }
        for (const NumField& f : more_num_fields) {
            try_number(f);
        }
        for (const RgbField& f : rgb_fields) {
            if (known || m.key != f.key) {
                continue;
            }
            known = true;
            const st::json::Value& a = m.value;
            if (!a.is_array() || a.size() != 3 || !a.at(0).is_number() || !a.at(1).is_number() || !a.at(2).is_number()) {
                messages.push_back(where + ": " + m.key + ": not a colour [r, g, b] (ignored)");
                break;
            }
            LabLookRgb c;
            c.r = clamp_note(a.at(0).as_float(0.0f), f.lo, f.hi, m.key + "[0]", clamped);
            c.g = clamp_note(a.at(1).as_float(0.0f), f.lo, f.hi, m.key + "[1]", clamped);
            c.b = clamp_note(a.at(2).as_float(0.0f), f.lo, f.hi, m.key + "[2]", clamped);
            look.*(f.value) = c;
            look.*(f.has) = true;
            break;
        }
        for (const BoolField& f : bool_fields) {
            if (known || m.key != f.key) {
                continue;
            }
            known = true;
            if (!m.value.is_bool()) {
                messages.push_back(where + ": " + m.key + ": not true or false (ignored)");
                break;
            }
            look.*(f.value) = m.value.as_bool(true);
            look.*(f.has) = true;
            break;
        }
        if (!known) {
            messages.push_back(where + ": unknown field \"" + m.key + "\" (ignored)");
        }
    }
    if (!clamped.empty()) {
        messages.push_back(where + ": clamped " + clamped);
    }
}

st::Vec3 lerp3(st::Vec3 a, st::Vec3 b, float t) {
    return st::Vec3{a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, a.z + (b.z - a.z) * t};
}

LabLookRgb lerp_rgb(LabLookRgb a, LabLookRgb b, float t) {
    LabLookRgb c;
    c.r = a.r + (b.r - a.r) * t;
    c.g = a.g + (b.g - a.g) * t;
    c.b = a.b + (b.b - a.b) * t;
    return c;
}

}  // namespace lab_look_detail

bool LabLook::any() const {
    for (const lab_look_detail::NumField& f : lab_look_detail::num_fields) {
        if (this->*(f.has)) {
            return true;
        }
    }
    for (const lab_look_detail::NumField& f : lab_look_detail::more_num_fields) {
        if (this->*(f.has)) {
            return true;
        }
    }
    for (const lab_look_detail::RgbField& f : lab_look_detail::rgb_fields) {
        if (this->*(f.has)) {
            return true;
        }
    }
    for (const lab_look_detail::BoolField& f : lab_look_detail::bool_fields) {
        if (this->*(f.has)) {
            return true;
        }
    }
    return false;
}

bool read_probe_feel_look(const st::json::Value& root, bool has_backdrop, LabLook& look, std::vector<std::string>& messages) {
    look = LabLook();
    const st::json::Value* v = root.is_object() ? root.find("look") : nullptr;
    if (v == nullptr) {
        return false;
    }
    if (!has_backdrop) {
        messages.push_back("look: ignored (no backdrop behind the strip)");
        return false;
    }
    if (!v->is_object()) {
        messages.push_back("look: not an object (ignored)");
        return false;
    }
    lab_look_detail::read_look_object(*v, "look", look, messages);
    return true;
}

std::int32_t read_region_looks(std::string_view text, std::vector<LabRegionLook>& out, std::vector<std::string>& messages) {
    out.clear();
    st::json::Value root;
    st::json::ParseError err;
    if (!st::json::parse(text, root, err)) {
        messages.push_back("region_looks.json: " + err.format("region_looks.json"));
        return 0;
    }
    if (!root.is_object()) {
        messages.push_back("region_looks.json: not an object (no region looks)");
        return 0;
    }
    const st::json::Value* format = root.find("format");
    if (format == nullptr || !format->is_number() || format->as_float(0.0f) != 1.0f) {
        messages.push_back("region_looks.json: \"format\" must be 1 (no region looks)");
        return 0;
    }
    const st::json::Value* looks = root.find("looks");
    if (looks == nullptr || !looks->is_object()) {
        messages.push_back("region_looks.json: \"looks\" must be an object {\"<name>\": {...}} (no region looks)");
        return 0;
    }
    for (std::size_t i = 0; i < root.size(); ++i) {
        const std::string& key = root.member(i).key;
        if (key != "format" && key != "about" && key != "looks") {
            messages.push_back("region_looks.json: unknown field \"" + key + "\" (ignored)");
        }
    }
    for (std::size_t i = 0; i < looks->size(); ++i) {
        const st::json::Member& m = looks->member(i);
        if (!m.value.is_object()) {
            messages.push_back("region_looks." + m.key + ": not an object (ignored)");
            continue;
        }
        LabRegionLook r;
        r.name = m.key;
        lab_look_detail::read_look_object(m.value, "region_looks." + m.key, r.look, messages);
        out.push_back(r);
    }
    return static_cast<std::int32_t>(out.size());
}

const LabLook* find_region_look(const std::vector<LabRegionLook>& looks, std::string_view name) {
    if (name.empty()) {
        return nullptr;
    }
    for (const LabRegionLook& r : looks) {
        if (r.name == name) {
            return &r.look;
        }
    }
    return nullptr;
}

LabSkyFields blend_lab_sky(const LabSkyFields& a, const LabSkyFields& b, float t) {
    using lab_look_detail::lerp_rgb;
    const float k = t < 0.0f ? 0.0f : (t > 1.0f ? 1.0f : t);
    LabSkyFields s;
    s.fog_density = st::lerp(a.fog_density, b.fog_density, k);
    s.fog_color = lerp_rgb(a.fog_color, b.fog_color, k);
    s.sky_light_intensity = st::lerp(a.sky_light_intensity, b.sky_light_intensity, k);
    s.sky_light_tint = lerp_rgb(a.sky_light_tint, b.sky_light_tint, k);
    s.exposure_bias_ev = st::lerp(a.exposure_bias_ev, b.exposure_bias_ev, k);
    s.grade_temperature_k = st::lerp(a.grade_temperature_k, b.grade_temperature_k, k);
    s.grade_tint = st::lerp(a.grade_tint, b.grade_tint, k);
    s.grade_saturation = st::lerp(a.grade_saturation, b.grade_saturation, k);
    s.grade_contrast = st::lerp(a.grade_contrast, b.grade_contrast, k);
    s.grade_gain = lerp_rgb(a.grade_gain, b.grade_gain, k);
    s.grade_shadow_tint = lerp_rgb(a.grade_shadow_tint, b.grade_shadow_tint, k);
    s.grade_highlight_tint = lerp_rgb(a.grade_highlight_tint, b.grade_highlight_tint, k);
    s.moon_lux = st::lerp(a.moon_lux, b.moon_lux, k);
    s.moon_color = lerp_rgb(a.moon_color, b.moon_color, k);
    s.moon_elevation_deg = st::lerp(a.moon_elevation_deg, b.moon_elevation_deg, k);
    const st::Vec3 m = lab_look_detail::lerp3(a.moon_dir, b.moon_dir, k);
    const float ml = std::sqrt(m.x * m.x + m.y * m.y + m.z * m.z);
    s.moon_dir = ml > 1e-4f ? st::Vec3{m.x / ml, m.y / ml, m.z / ml} : (k < 0.5f ? a.moon_dir : b.moon_dir);
    s.sun_lux = st::lerp(a.sun_lux, b.sun_lux, k);
    s.sun_disc_scale = st::lerp(a.sun_disc_scale, b.sun_disc_scale, k);
    s.sun_elevation_deg = k < 0.5f ? a.sun_elevation_deg : b.sun_elevation_deg;
    s.sun_dir = k < 0.5f ? a.sun_dir : b.sun_dir;
    s.sky_luminance = st::lerp(a.sky_luminance, b.sky_luminance, k);
    return s;
}

void apply_lab_look(const LabLook& l, LabSkyFields& s) {
    using lab_look_detail::deg_to_rad;
    if (l.has_sun && !l.sun) {
        // below the horizon at its own azimuth: no light, no disc, no twilight floor (the rig's is 0 at -16 degrees)
        const st::Vec3 d = s.sun_dir;
        const float flat = std::sqrt(d.x * d.x + d.z * d.z);
        const float ce = std::cos(lab_look_sun_off_elevation_deg * deg_to_rad);
        const float se = std::sin(lab_look_sun_off_elevation_deg * deg_to_rad);
        s.sun_dir = flat > 1e-6f ? st::Vec3{ce * d.x / flat, se, ce * d.z / flat} : st::Vec3{0.0f, se, ce};
        s.sun_elevation_deg = lab_look_sun_off_elevation_deg;
        s.sun_lux = 0.0f;
        s.sun_disc_scale = 0.0f;
    }
    if (l.has_sky_luminance) s.sky_luminance = l.sky_luminance;
    if (l.has_fog_density_scale) s.fog_density *= l.fog_density_scale;
    if (l.has_fog_color) s.fog_color = l.fog_color;
    if (l.has_sky_light_intensity) s.sky_light_intensity = l.sky_light_intensity;
    if (l.has_sky_light_tint) s.sky_light_tint = l.sky_light_tint;
    if (l.has_exposure_bias_ev) s.exposure_bias_ev = l.exposure_bias_ev;
    if (l.has_grade_temperature_k) s.grade_temperature_k = l.grade_temperature_k;
    if (l.has_grade_tint) s.grade_tint = l.grade_tint;
    if (l.has_grade_saturation) s.grade_saturation = l.grade_saturation;
    if (l.has_grade_contrast) s.grade_contrast = l.grade_contrast;
    if (l.has_grade_gain) s.grade_gain = l.grade_gain;
    if (l.has_grade_shadow_tint) s.grade_shadow_tint = l.grade_shadow_tint;
    if (l.has_grade_highlight_tint) s.grade_highlight_tint = l.grade_highlight_tint;
    if (l.has_key_lux) s.moon_lux = l.key_lux;
    if (l.has_key_color) s.moon_color = l.key_color;
    if (l.has_key_elevation_deg || l.has_key_azimuth_deg) {
        const st::Vec3 d = s.moon_dir;
        const float len = std::sqrt(d.x * d.x + d.y * d.y + d.z * d.z);
        const float y = len > 1e-6f ? d.y / len : 1.0f;
        const float el = l.has_key_elevation_deg ? l.key_elevation_deg : std::asin(y < -1.0f ? -1.0f : (y > 1.0f ? 1.0f : y)) / deg_to_rad;
        const bool flat = std::fabs(d.x) < 1e-6f && std::fabs(d.z) < 1e-6f;
        const float az = l.has_key_azimuth_deg ? l.key_azimuth_deg : (flat ? 0.0f : std::atan2(d.x, -d.z) / deg_to_rad);
        const float ce = std::cos(el * deg_to_rad);
        s.moon_dir = st::Vec3{ce * std::sin(az * deg_to_rad), std::sin(el * deg_to_rad), -ce * std::cos(az * deg_to_rad)};
        s.moon_elevation_deg = el;
    }
}

bool lab_words_cream(bool has_backdrop, bool goal_done, float sky_hour) {
    if (has_backdrop || goal_done) {
        return true;
    }
    if (!std::isfinite(sky_hour)) {
        return false;
    }
    float h = std::fmod(sky_hour, 24.0f);
    if (h < 0.0f) {
        h += 24.0f;
    }
    return h >= lab_look_detail::lab_day_to_hour || h < lab_look_detail::lab_day_from_hour;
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

bool HoldToFire::update(bool held, float dt) {
    if (!held) {
        reset();
        return false;
    }
    if (fired_) {
        return false;
    }
    const float frame_dt = std::isfinite(dt) ? st::clamp_of(dt, 0.0f, 1.0f) : 0.0f;
    held_us_ += static_cast<std::int64_t>(std::round(frame_dt * 1000000.0f));   // <= 1e6: exact in float
    if (held_us_ >= lab_back_hold_us) {
        fired_ = true;
        return true;
    }
    return false;
}

void HoldToFire::reset() {
    fired_ = false;
    held_us_ = 0;
}

// =================================================================================================
// The lab
// =================================================================================================
void FeelLab::init(const Strip& strip, const st::Feel& feel, std::string_view feel_text) {
    strip_ = strip;
    feel_text_ = std::string(feel_text);
    feel_hash_ = feel.source_hash;
    play_.set_seed_override(0);   // the integration: live play takes the chapter's seed (a record's replay sets its own)
    restart(feel.body, feel.strike, feel.feedback, feel.preset, strip.start);
}

void FeelLab::restart(const st::FeelBody& b, std::string_view preset, st::Vec2 start) {
    const st::FeelStrike sp = strike_p_;
    const st::FeelFeedback fp = feedback_p_;
    restart(b, sp, fp, preset, start);
}

void FeelLab::restart(const st::FeelBody& b, const st::FeelStrike& sp, const st::FeelFeedback& fp, std::string_view preset,
                      st::Vec2 start) {
    tuning_ = st::derive_body_tuning(b);
    strike_p_ = sp;
    feedback_p_ = fp;
    preset_ = std::string(preset);
    lab_detail::choices_of(preset_, runup_choice_, length_choice_);
    body_ = st::BodyMotion();
    body_.combat = strip_.combat;   // ruling 2 (place_body keeps it)
    held_cap_bonus_ = 0.0f;
    start_ = start;
    if (strip_.combat) {
        play_.begin(strip_.play, strip_.collision, start);   // the integration: the fight's world and its geometry
    }
    st::place_body(body_, start, tuning_, strip_.collision);
    steps_ = 0;
    carry_ticks_ = 0;
    pending_jump_ = false;
    pending_strike_ = false;
    pending_cap_ = false;
    pending_hands_ = false;
    pending_up_ = false;
    pending_dash_ = false;
    pending_wave_ = false;
    pending_lokum_ = false;
    pending_forge_ = false;
    pending_back_ = false;
    pending_jump_age_ = -1;
    air_start_x_ = body_.pos.x;
    air_start_y_ = body_.pos.y;
    air_start_jump_ = false;
    measures_ = LabMeasures();
    measures_.phase_b = strike_on_;
    event_count_ = 0;
    events_dropped_ = 0;
    page_.reset();
    rumble_ = RumbleOutput();
    page_item_changed_ = false;
    page_last_item_ = -1;
    page_last_playing_ = false;
    preset_flash_steps_ = 0;
    camera_switched_ = false;
    reset_world();
    goal_ = LabGoal();   // J5: a fresh session (the best time too)
    goal_event_now_ = false;
    count_goal();
    reset_presentation();
}

void FeelLab::reset_world() {
    world_ = strip_.world;
    // the ground lamps' ports (a combat chapter's: the fight's view draws their cups; presentation only)
    ground_port_.assign(world_.points.size(), 0u);
    for (const std::string& id : strip_.play.ground_lamps) {
        for (std::size_t i = 0; i < world_.points.size(); ++i) {
            const st::StrikePoint& p = world_.points[i];
            if (p.kind == st::StrikeKind::Port && p.lamp >= 0 && static_cast<std::size_t>(p.lamp) < world_.lamps.size() &&
                world_.lamps[static_cast<std::size_t>(p.lamp)].id == id) {
                ground_port_[i] = 1u;
            }
        }
    }
    strike_ = st::StrikeState();
    st::init_strike(strike_, world_);
    strike_events_.clear();
    st::init_breath(breath_);   // pass M
    breath_events_.clear();
    brev_count_ = 0;
    st::feedback_reset(fb_);
    fb_out_ = st::FeedbackOut();
    hands_carry_ = false;
    last_press_pad_ = false;
    plant_pad_ = false;
    plant_wanted_sweep_ = false;
    plant_latched_ = false;
    sweep_over_iron_ = false;
    spring_stretch_ = false;
    last_spring_low_ = 0.0f;
    last_spring_high_ = 0.0f;
    pending_stick_x_ = 0.0f;
    pending_stick_y_ = 0.0f;
    pigeon_dir_ = 1.0f;
    pigeon_wait_ = 0;
    pigeon_flinch_ = 0;
    flash_left_.assign(world_.points.size(), 0);
    flash_wait_.assign(world_.points.size(), 0);
    glints_armed_ = false;
    contact_clicks_ = 0;
    sev_count_ = 0;
    sev_dropped_ = 0;
    cue_count_ = 0;
    refuse_hint_steps_ = 0;
    refuse_lamp_ = -1;
    dj_burst_steps_ = 0;
}

void FeelLab::set_strip(const Strip& strip) {
    strip_ = strip;
    body_.combat = strip_.combat;
    if (strip_.combat) {
        // the integration: the fight's changing geometry is put back into the new collision as it stands (its rows found
        // again by their names: an F5 reload or the shell's added Time Bridge keeps every index)
        if (play_.begun()) {
            play_.adopt_collision(strip_.collision);
        } else {
            play_.begin(strip_.play, strip_.collision, body_.pos);
        }
    }
}

void FeelLab::set_combat(bool on) {
    strip_.combat = on;
    body_.combat = on;
    if (on && !play_.begun()) play_.begin(strip_.play, strip_.collision, body_.pos);   // switched on mid-session
}

void FeelLab::reset_presentation() {
    coat_ = CoatTail();
    stride_phase_ = 0.0f;
    look_ = 0.0f;
    look_v_ = 0.0f;
    cam_vx_ = 0.0f;
    cam_vy_ = 0.0f;
    cam_x_ = st::clamp_of(body_.pos.x, camera_lo(), camera_hi());
    cam_y_ = body_.pos.y;
    motion_ = LabMotion();
    advance_motion(st::BodyEvents());
    show_.reset();
    if (figure_style_ == LabFigureStyle::Living) {
        figure_.reset();
        step_figure(st::BodyEvents(), LabInput(), true);
    } else {
        build_pose();
        step_coat();
        build_pose();
        motion_ = motion_next_;
    }
    body_skirt_ = BodySkirt();   // body stage 2: a fresh start, the coat's springs from her pose
    body_restart_ = false;
    step_body(false);
    step_camera(true);
    step_region_look(true, false);
}

// Pass L: the drawing changes, nothing else: the body, the strike, the camera and every counter stay as they are.
void FeelLab::set_figure_style(LabFigureStyle style) {
    if (style == figure_style_) {
        return;
    }
    figure_style_ = style;
    coat_ = CoatTail();
    figure_.reset();
    if (figure_style_ == LabFigureStyle::Living) {
        step_figure(st::BodyEvents(), LabInput(), true);
    } else {
        motion_.shown_ready = false;
        build_pose();
        step_coat();
        build_pose();
        motion_ = motion_next_;
    }
}

bool FeelLab::reload_feel(std::string_view text, st::FeelReport& report) {
    st::Feel f;
    if (!st::parse_feel(text, preset_, f, report)) {
        return false;
    }
    feel_text_ = std::string(text);
    feel_hash_ = f.source_hash;
    if (strike_on_) {
        set_numbers(f.body, f.strike, f.feedback, f.preset);
    } else {
        set_body_numbers(f.body, f.preset);
    }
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
        recorder_->retune(steps_, preset_.empty() ? std::string_view("-") : std::string_view(preset_), b, strike_p_, feedback_p_);
    }
}

void FeelLab::set_numbers(const st::FeelBody& b, const st::FeelStrike& sp, const st::FeelFeedback& fp, std::string_view preset) {
    strike_p_ = sp;
    feedback_p_ = fp;
    set_body_numbers(b, preset);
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
    sev_count_ = 0;
    brev_count_ = 0;
    sev_dropped_ = 0;
    cue_count_ = 0;
    contact_clicks_ = 0;
    play_frame_report_ = PlayStepReport{};
    play_frame_events_.clear();
    for (std::int32_t& f : flash_left_) {
        if (f > 0) --f;   // 6.5: the flash lasts flash_frames rendered frames
    }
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
    }
    // rework 15.4: no key changes the camera (the old nav-up toggle cut between two distances on every W jump)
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
    if (body_in.strike_pressed) {
        pending_strike_ = true;
        pending_stick_x_ = body_in.stick_x;   // R5: the stick of the press, latched with it
        pending_stick_y_ = body_in.stick_y;
    }
    if (body_in.cap_pressed) pending_cap_ = true;
    if (body_in.hands_pressed) pending_hands_ = true;
    if (body_in.up_pressed) pending_up_ = true;
    if (body_in.dash_pressed) pending_dash_ = true;
    if (body_in.wave_pressed) pending_wave_ = true;
    if (body_in.lokum_pressed) pending_lokum_ = true;
    if (body_in.forge_pressed) pending_forge_ = true;
    if (body_in.back_pressed) pending_back_ = true;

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
        if (pending_strike_) {
            si.stick_x = pending_stick_x_;
            si.stick_y = pending_stick_y_;
        }
        si.cap_pressed = pending_cap_;
        si.hands_pressed = pending_hands_;
        si.up_pressed = pending_up_;
        si.dash_pressed = pending_dash_;
        si.wave_pressed = pending_wave_;
        si.lokum_pressed = pending_lokum_;
        si.forge_pressed = pending_forge_;
        si.back_pressed = pending_back_;
        si.screen = screen_open_;   // ruling 23: a screen open holds the fight on every step of the frame (recorded)
        pending_jump_ = false;
        pending_strike_ = false;
        pending_cap_ = false;
        pending_hands_ = false;
        pending_up_ = false;
        pending_dash_ = false;
        pending_wave_ = false;
        pending_lokum_ = false;
        pending_forge_ = false;
        pending_back_ = false;
        step(si, true);
    }
    // Phase B: the two motor levels of this frame (6.1, the per-motor maximum over its steps) go to the
    // pad unless the rumble page owns the motors.
    if (strike_on_ && !page_was_open && !page_.is_open()) {
        const st::RumbleLevels lv = st::feedback_take_frame(fb_);
        rumble_.low = lv.low;
        rumble_.high = lv.high;
        rumble_.steps = lv.steps;
        rumble_.playing = lv.low > 0.0f || lv.high > 0.0f;
        rumble_.held = lv.steps == 0;
    }
}

void FeelLab::step(const LabInput& in, bool keep_events) {
    if (!strip_.combat && lab_detail::format5_buttons(in)) {
        // the integration's keys mean nothing outside a combat chapter: dropped (a format-4 record never holds them)
        LabInput plain = in;
        plain.focus_held = false;
        plain.wave_pressed = false;
        plain.lokum_pressed = false;
        plain.forge_pressed = false;
        plain.screen = false;
        plain.back_pressed = false;
        step(plain, keep_events);
        return;
    }
    if (!keep_events) {
        event_count_ = 0;
        events_dropped_ = 0;
        sev_count_ = 0;
        sev_dropped_ = 0;
        cue_count_ = 0;
        brev_count_ = 0;
        play_frame_report_ = PlayStepReport{};
        play_frame_events_.clear();
    }
    const bool was_grounded = st::body_grounded(body_);
    st::BodyEvents ev;
    bool returned = false;
    if (!strike_on_) {
        // Phase A exactly as it was (format-1 records).
        if (in.hands_pressed && body_.phase == st::BodyPhase::Grounded) {
            // E / pad B in phase A: back to the start of zone 1 (st::place_body, the core's teleport).
            st::place_body(body_, start_, tuning_, strip_.collision);
            returned = true;
        } else {
            st::step_body(body_, lab_detail::body_input(in), tuning_, strip_.collision, ev);
            apply_updraft();
        }
        if (trace_ != nullptr) {
            st::append_body_trace(*trace_, body_, lab_detail::body_input(in), ev);
        }
    } else {
        // Phase B: the feedback's hit-stop clock around the body and the strike (A8.1, st_feedback.h).
        const st::BodyInput bin = lab_detail::body_input(in);
        const std::int32_t prev_phase = static_cast<std::int32_t>(strike_.phase);
        const std::int32_t prev_phase_steps = strike_.phase_steps;
        strike_events_.clear();
        breath_events_.clear();
        if (!glints_armed_ && (in.move != 0.0f || in.down || in.jump_held || in.strike_held || in.cap_held || in.hands_held ||
                               in.jump_pressed || in.strike_pressed || in.cap_pressed || in.hands_pressed || in.up_held ||
                               in.up_pressed || in.dash_pressed || in.focus_held || in.wave_pressed || in.lokum_pressed ||
                               in.forge_pressed || in.back_pressed)) {
            // A9.3: the glint fires on entering reach. At the start she already stands in reach of post 1,
            // so its glint would be spent while the game loads; the first input re-arms it (finding 28).
            glints_armed_ = true;
            for (std::uint8_t& r : strike_.in_reach) r = 0u;
        }
        // 6.5: a flash delayed to a later high-motor piece (the refusal's second pulse) starts now
        for (std::size_t i = 0; i < flash_wait_.size(); ++i) {
            if (flash_wait_[i] > 0) {
                --flash_wait_[i];
                if (flash_wait_[i] == 0 && i < flash_left_.size()) {
                    flash_left_[i] = st::max_of(feedback_p_.flash_frames, 1);
                    ++contact_clicks_;
                }
            }
        }
        // the integration: a combat chapter's fight (st_play.h) in place of the block below; a screen open or the forge's
        // page holds it whole (ruling 23: uncounted, the feedback's clock does not run)
        const bool fight = strip_.combat;
        const bool screen = fight && play_.holds(lab_detail::play_keys(in));
        const bool frozen = screen || st::feedback_begin_step(fb_);
        if (fight) {
            step_play(in, ev, frozen, screen, returned);
        } else if (frozen) {
            // A8.1: nothing moves, no gameplay timer runs; presses are buffered for after the freeze.
            // A4.2: a jump pressed during a vault is held by the strike even in a freeze (it never reaches the body)
            st::BodyInput held = bin;
            st::strike_filter_input(strike_, held);
            st::hold_body(body_, held, tuning_);
            st::hold_strike(strike_, held);
            if (in.hands_pressed) hands_carry_ = true;
        } else {
            const bool hands = in.hands_pressed || hands_carry_;
            hands_carry_ = false;
            if (hands && body_.phase == st::BodyPhase::Grounded) {
                // E / pad B: back to where this session began (the lab's teleport, not a rule); the pole
                // is put away mid-swing. A7.5: her hands end the breath.
                st::end_breath(breath_, body_, strike_, strike_p_, st::BreathEnd::Hands, body_.step, breath_events_);
                st::place_body(body_, start_, tuning_, strip_.collision);
                strike_.phase = st::StrikePhase::Idle;
                strike_.phase_steps = 0;
                strike_.latched = -1;
                strike_.latch_steps = 0;
                strike_.cap_holding = false;
                strike_.cap_hold_steps = 0;
                strike_.cap_lamp = -1;
                strike_.cap_after_meeting = false;   // R3: the sweep it waited for is put away too
                strike_.vault_vx = 0.0f;             // pass M: a vault under way is put away too
                strike_.vault_ground_y = 0.0f;
                strike_.vault_jump = -1;
                returned = true;
            } else {
                std::array<std::uint8_t, 32> lit_before = {};
                for (std::size_t i = 0; i < world_.lamps.size() && i < lit_before.size(); ++i) {
                    lit_before[i] = world_.lamps[i].lit ? 1u : 0u;
                }
                const bool pole_lit_before = strike_.pole.lit;
                // pass M: the vault holds a jump pressed during it (A4.2); the breath follows the strike (A7)
                st::BodyInput fin = bin;
                st::strike_filter_input(strike_, fin);
                st::step_body(body_, fin, tuning_, strip_.collision, ev);
                apply_updraft();
                st::step_strike(strike_, body_, fin, tuning_, strike_p_, world_, ev, strike_events_, &strip_.collision);
                st::step_breath(breath_, body_, ev, strike_events_, strike_, tuning_.p, strike_p_, breath_events_);
                if (held_cap_bonus_ > 0.0f) body_.run_cap_bonus = st::max_of(held_cap_bonus_, body_.run_cap_bonus);
                st::FeedbackContext ctx;
                ctx.origin = st::Vec2{body_.pos.x, body_.pos.y + strike_p_.shoulder_height};
                ctx.links = breath_.links;   // 6.1: the link bonus (this step's links counted)
                st::feedback_strike_events(fb_, feedback_p_, strike_events_, ctx);
                st::feedback_body_events(fb_, feedback_p_, ev, ctx);
                // 6.1 the breath's exhale (3 links or more), after the landing pulse
                for (std::int32_t i = 0; i < breath_events_.count; ++i) {
                    const st::BreathEvent& be = breath_events_.items[static_cast<std::size_t>(i)];
                    if (be.kind == st::BreathEventKind::End && be.links >= 3) {
                        st::feedback_play(fb_, feedback_p_, st::RumblePatternId::Exhale, st::RumbleCategory::Body, false, be.links,
                                          1.0f, -1, body_.pos);
                    }
                }
                // R2: the landings that end a stretch with a spring in it (light by the spring rule or not)
                for (std::int32_t i = 0; i < ev.count; ++i) {
                    const st::BodyEvent& e = ev.items[static_cast<std::size_t>(i)];
                    if (e.kind == st::BodyEventKind::Landed) {
                        if (e.spring != 0) {
                            ++measures_.spring_landings_light;
                        } else if (spring_stretch_) {
                            ++measures_.spring_landings_ordinary;
                        }
                        spring_stretch_ = false;
                    } else if (e.kind == st::BodyEventKind::VoidCut || e.kind == st::BodyEventKind::Mantled) {
                        spring_stretch_ = false;
                    }
                }
                for (std::int32_t i = 0; i < strike_events_.count; ++i) {
                    if (strike_events_.items[static_cast<std::size_t>(i)].kind == st::StrikeEventKind::PlantResolve) spring_stretch_ = true;
                }
                // A2.3's overwrites, for the measures (lamp and pole apart)
                for (std::int32_t i = 0; i < strike_events_.count; ++i) {
                    const st::StrikeEvent& e = strike_events_.items[static_cast<std::size_t>(i)];
                    if (e.kind != st::StrikeEventKind::Contact) continue;
                    if (e.contact == st::StrikeContact::FlameGives && e.point >= 0 &&
                        static_cast<std::size_t>(e.point) < world_.points.size()) {
                        const std::int32_t li = world_.points[static_cast<std::size_t>(e.point)].lamp;
                        if (li >= 0 && static_cast<std::size_t>(li) < lit_before.size() && lit_before[static_cast<std::size_t>(li)] != 0u) {
                            ++measures_.lamp_overwrites;
                        }
                    }
                    if (e.contact == st::StrikeContact::PoleTakesFromYounger && pole_lit_before) {
                        ++measures_.pole_overwrites;
                    }
                }
            }
        }
        step_pigeon(frozen);
        st::FeedbackStepInput fin;
        if (screen) {
            fb_out_ = st::FeedbackOut();
            fb_out_.frozen = true;   // the drawing holds as in a hit-stop; no freeze is counted (measures below)
        } else {
            st::feedback_end_step(fb_, fight ? play_.feedback_numbers(feedback_p_) : feedback_p_, fb_options_, fin, fb_out_);
        }
        if (trace_ != nullptr) {
            st::append_body_trace(*trace_, body_, bin, ev);
            st::append_strike_trace(*trace_, strike_, strike_events_);
            st::append_breath_trace(*trace_, breath_, breath_events_);
            st::append_feedback_trace(*trace_, fb_out_);
            if (fight) play_.append_trace(*trace_);
        }
        if (!screen) measure_strike(in, prev_phase, prev_phase_steps != 0 && strike_.phase_steps <= prev_phase_steps);
        for (std::int32_t i = 0; i < fb_out_.cue_count; ++i) {
            const st::FeedbackCue& c = fb_out_.cues[static_cast<std::size_t>(i)];
            if (c.kind == st::FeedbackCueKind::Flash && c.point >= 0 && static_cast<std::size_t>(c.point) < flash_left_.size()) {
                if (c.delay > 0) {
                    flash_wait_[static_cast<std::size_t>(c.point)] = c.delay;   // counted on every step, frozen or not
                } else {
                    flash_left_[static_cast<std::size_t>(c.point)] = st::max_of(c.frames, 1);
                }
            }
            if (c.kind == st::FeedbackCueKind::Pattern) {
                if (!c.landing) ++contact_clicks_;
                if (c.landing) {
                    ++measures_.landing_patterns;
                    measures_.landing_low_max = st::max_of(measures_.landing_low_max, c.low_peak);
                    measures_.landing_high_max = st::max_of(measures_.landing_high_max, c.high_peak);
                    if (c.spring != 0) {
                        // R2: strictly under the spring's own pulse on both motors (0 = the motor stays off)
                        measures_.spring_landing_low_max = st::max_of(measures_.spring_landing_low_max, c.low_peak);
                        measures_.spring_landing_high_max = st::max_of(measures_.spring_landing_high_max, c.high_peak);
                        const bool low_ok = c.low_peak == 0.0f || c.low_peak < last_spring_low_;
                        const bool high_ok = c.high_peak == 0.0f || c.high_peak < last_spring_high_;
                        if (!low_ok || !high_ok) ++measures_.spring_landings_over;
                    }
                } else if (static_cast<std::size_t>(c.pattern) < st::rumble_pattern_count) {
                    const std::size_t k = static_cast<std::size_t>(c.pattern);
                    if (c.pattern == st::RumblePatternId::PlantOrdinary || c.pattern == st::RumblePatternId::PlantPerfect) {
                        last_spring_low_ = c.low_peak;
                        last_spring_high_ = c.high_peak;
                    }
                    ++measures_.pattern_count[k];
                    measures_.pattern_low[k] = st::max_of(measures_.pattern_low[k], c.low_peak);
                    measures_.pattern_high[k] = st::max_of(measures_.pattern_high[k], c.high_peak);
                }
            }
            if (cue_count_ < lab_max_cues) {
                cues_[static_cast<std::size_t>(cue_count_)] = c;
                ++cue_count_;
            }
        }
        measures_.frame_low_max = st::max_of(measures_.frame_low_max, fb_out_.low);     // what a frame of this step sends
        measures_.frame_high_max = st::max_of(measures_.frame_high_max, fb_out_.high);
        if (fb_out_.freeze_started > 0) ++measures_.freezes;
        if (fb_out_.frozen && !screen) ++measures_.frozen_steps;
        // after feedback_end_step the step just run is recorded: the last 120 steps include it (counting
        // its frozen flag again on top of a 119-step window counted it twice)
        measures_.max_frozen_in_120 = st::max_of(measures_.max_frozen_in_120, st::feedback_frozen_in_window(fb_, 120));
    }
    ++steps_;
    measure_step(in, ev, returned, was_grounded);
    take_events(ev);
    if (strike_on_) {
        take_strike_events(strike_events_);
        take_breath_events(breath_events_);
        measures_.top_speed = st::max_of(measures_.top_speed, std::fabs(body_.vel.x));
    }
    goal_event_now_ = false;
    if (strike_on_) {
        // J5 (a combat chapter's placements are a door or her wake, never "again": its lamps are never laid out anew)
        step_goal(in, returned && !strip_.combat, fb_out_.frozen);
    }
    if (preset_flash_steps_ > 0) {
        --preset_flash_steps_;
    }
    if (dj_burst_steps_ > 0 && !(strike_on_ && fb_out_.frozen)) {
        --dj_burst_steps_;
    }
    for (std::int32_t i = 0; i < ev.count; ++i) {
        const st::BodyEvent& e = ev.items[static_cast<std::size_t>(i)];
        if (e.kind == st::BodyEventKind::TookOff &&
            e.detail == static_cast<std::uint8_t>(st::TakeoffKind::DoubleJump)) {
            dj_burst_steps_ = 36;
            dj_burst_pos_ = e.at;
        }
    }
    const bool living = figure_style_ == LabFigureStyle::Living;   // pass L: which drawing (the body above is the same)
    if (returned) {
        coat_ = CoatTail();
        motion_ = LabMotion();   // J4: placed: the next pose is shown as it is
        advance_motion(ev);
        if (living) {
            figure_.reset();
            step_figure(ev, in, true);
        } else {
            build_pose();
            step_coat();
            build_pose();
            motion_ = motion_next_;
        }
        body_restart_ = true;   // body stage 2: placed afresh, the coat's springs start again where she stands
        step_camera(true);
        step_region_look(false, false);   // a door cuts the camera; the light eases (the repair, finding 5)
    } else {
        // A8.2: in a hit-stop everything holds but the fire: the coat tail and the camera's follow too
        // (only the kick and the shake move the camera; findings 19 and 31). J4: the motion layer holds too.
        const bool hold = strike_on_ && fb_out_.frozen;
        for (std::int32_t i = 0; i < ev.count; ++i) {
            if (ev.items[static_cast<std::size_t>(i)].kind == st::BodyEventKind::Respawned) {
                // J4: a void cut's return places her: the coat and the pose start again where she stands (the
                // world-space coat would otherwise swing across the 1.4 m she was carried)
                coat_ = CoatTail();
                motion_ = LabMotion();
                figure_.reset();
                body_restart_ = true;   // body stage 2: as the coat
            }
        }
        if (!hold) {
            advance_motion(ev);
        }
        if (living) {
            step_figure(ev, in, !hold);   // pass L: the living body (it holds in a hit-stop too)
        } else {
            build_pose();
            if (!hold) {
                step_coat();
            }
            build_pose();
            if (!hold) {
                motion_ = motion_next_;
            }
        }
        step_camera(false, hold);
        step_region_look(false, hold);
    }
    // body stage 2: her pose from the figure just drawn, the coat's springs and the braid: every step, a hit-stop
    // included (the springs settle through it as the lab's cloth does); presentation only
    step_body(true);
    if (strike_on_) {
        // pass M-2: the breath made visible (presentation only: stepped every step whatever the style, so that a
        // style switched on shows the truth at once; nothing reads it back but the drawing)
        if (returned) show_.reset();
        BreathShowInput si;
        si.breath = &breath_;
        si.breath_events = &breath_events_;
        si.strike_events = &strike_events_;
        si.strike = &strike_;
        si.world = &world_;
        si.numbers = &strike_p_;
        si.collision = &strip_.collision;
        si.pole_tip = pole_tip_;
        si.pole_foot = st::Vec2{figure_.skeleton().pole_foot.x, figure_.skeleton().pole_foot.y};
        si.snap = figure_style_ == LabFigureStyle::Living && figure_.snap_step();
        si.feet = body_.pos;
        si.vel = body_.vel;
        si.grounded = st::body_grounded(body_);
        si.frozen = fb_out_.frozen;
        si.step = steps_;
        show_.step(si);
    }
    if (recorder_ != nullptr) {
        recorder_->record_step(in, steps_ - 1u, ev);
        if (strike_on_) {
            recorder_->record_strike(steps_ - 1u, strike_events_);
        }
        if (goal_event_now_) {
            recorder_->record_round(goal_event_);   // J5
        }
        if (auto_marks_ && steps_ % lab_session_mark_steps == 0u) {
            std::string name = "t";
            st::append_int(name, static_cast<std::int64_t>(steps_ / 120u));
            name += "s";
            mark(name);
        }
    }
}

void FeelLab::take_breath_events(const st::BreathEvents& ev) {
    for (std::int32_t i = 0; i < ev.count; ++i) {
        const st::BreathEvent& e = ev.items[static_cast<std::size_t>(i)];
        if (e.kind == st::BreathEventKind::Answer) ++measures_.answers;
        if (e.kind == st::BreathEventKind::End && e.links > 0) ++measures_.breaths;
        if (e.kind == st::BreathEventKind::Link) measures_.max_links = st::max_of(measures_.max_links, e.links);
        if (brev_count_ < lab_max_breath_events) {
            LabBreathEvent& le = brevents_[static_cast<std::size_t>(brev_count_)];
            le.step = steps_ - 1u;
            le.e = e;
            ++brev_count_;
        }
    }
}

void FeelLab::take_strike_events(const st::StrikeEvents& ev) {
    for (std::int32_t i = 0; i < ev.count && i < st::strike_max_events; ++i) {
        if (sev_count_ < lab_max_strike_events) {
            LabStrikeEvent& e = sevents_[static_cast<std::size_t>(sev_count_)];
            e.step = steps_ - 1u;
            e.e = ev.items[static_cast<std::size_t>(i)];
            ++sev_count_;
        } else {
            ++sev_dropped_;
        }
    }
    sev_dropped_ += ev.dropped;
}

// The phase B measures: presses, sweeps, plants by device, confusions, every strike event.
// restarted: the strike's phase restarted this step (a new sweep from a sweep's recovery).
void FeelLab::measure_strike(const LabInput& in, std::int32_t prev_phase, bool restarted) {
    LabMeasures& m = measures_;
    // steps_ is not yet advanced: this step is steps_.
    const std::int32_t now = static_cast<std::int32_t>(steps_);
    if (in.strike_pressed) {
        ++m.strike_presses;
        last_press_pad_ = in.pad;
        // R5: the stick at the press (the confusion measure)
        ++m.stick_presses;
        if (lab_stick_magnitude(in.stick_x, in.stick_y) >= stick_deadzone) {
            ++m.stick_deflected;
            if (lab_stick_near_cone_edge(in.stick_x, in.stick_y)) {
                ++m.stick_near_edge;
                if (st::stick_in_down_cone(in.stick_x, in.stick_y)) {
                    ++m.stick_near_inside;
                } else {
                    ++m.stick_near_outside;
                }
            }
        }
        if (m.first_strike_press_step < 0) m.first_strike_press_step = now;
    }
    const st::StrikePhase ph = strike_.phase;
    const bool was = prev_phase == static_cast<std::int32_t>(ph);
    const bool new_phase = !was || (restarted && strike_.phase_steps <= 1);
    if (ph == st::StrikePhase::Sweep && new_phase) {
        ++m.sweeps;
        sweep_over_iron_ = strike_.sweep_air && st::find_plant_iron(world_, body_.pos, strike_p_) >= 0;
        if (sweep_over_iron_) ++m.possible_sweep_for_plant;
    }
    if (ph == st::StrikePhase::Plant && prev_phase != static_cast<std::int32_t>(st::StrikePhase::Plant)) {
        ++m.plants;
        plant_pad_ = last_press_pad_;
        plant_latched_ = false;
        const st::SweepArc arc = st::make_sweep_arc(body_.pos, body_.facing < 0 ? -1 : 1, true, body_.vel.y, strike_p_);
        const st::SweepChoice c = st::choose_sweep_target(arc, world_, strike_.pole, st::motion_of(body_, strike_p_), strike_p_);
        plant_wanted_sweep_ = c.kind != st::StrikeTargetKind::None && c.kind != st::StrikeTargetKind::Living;
    }
    for (std::int32_t i = 0; i < strike_events_.count; ++i) {
        const st::StrikeEvent& e = strike_events_.items[static_cast<std::size_t>(i)];
        switch (e.kind) {
            case st::StrikeEventKind::Contact: {
                const std::size_t c = static_cast<std::size_t>(e.contact);
                if (c < m.contacts.size()) ++m.contacts[c];
                if (m.first_contact_step < 0) m.first_contact_step = now;
                if (e.target == st::StrikeTargetKind::Port && m.first_lamp_step < 0) m.first_lamp_step = now;
                break;
            }
            case st::StrikeEventKind::Whiff:
                ++m.whiffs;
                if (sweep_over_iron_) ++m.confusions_sweep_for_plant;
                break;
            case st::StrikeEventKind::PlantLatch:
                ++m.plant_latches;
                plant_latched_ = true;
                break;
            case st::StrikeEventKind::PlantResolve:
                plant_latched_ = true;
                ++m.plant_resolves;
                if (e.perfect) ++m.plants_perfect;
                if (plant_pad_) {
                    ++m.resolves_pad;
                    if (e.perfect) ++m.perfect_pad;
                } else {
                    ++m.resolves_keys;
                    if (e.perfect) ++m.perfect_keys;
                }
                if (m.first_bounce_step < 0) m.first_bounce_step = now;
                break;
            case st::StrikeEventKind::Refuse:   // A6's last row: the lamp's dry "no" (a contact with a port)
                ++m.contacts[static_cast<std::size_t>(st::StrikeContact::Refused)];
                if (m.first_contact_step < 0) m.first_contact_step = now;
                if (m.first_lamp_step < 0) m.first_lamp_step = now;
                if (e.point >= 0 && static_cast<std::size_t>(e.point) < world_.points.size()) {
                    const std::int32_t li = world_.points[static_cast<std::size_t>(e.point)].lamp;
                    if (li >= 0) {
                        refuse_lamp_ = li;
                        refuse_hint_steps_ = 540;   // show immediately for 4.5 s
                    }
                }
                break;
            case st::StrikeEventKind::Cap: ++m.caps; break;
            case st::StrikeEventKind::PutOut: ++m.put_outs; break;
            case st::StrikeEventKind::Kindle: ++m.kindles; break;
            case st::StrikeEventKind::CheckSwing:
                ++m.check_swings;
                pigeon_flinch_ = 30;                                  // presentation: it hops
                pigeon_wait_ = st::max_of(pigeon_wait_, 60);          // and stands a moment (A10.3)
                break;
            case st::StrikeEventKind::Hitch: ++m.hitches; break;
            case st::StrikeEventKind::VaultPlant: ++m.vaults; break;
            case st::StrikeEventKind::VaultTick: break;
            case st::StrikeEventKind::VaultRelease:
                if (e.perfect) ++m.vaults_perfect;
                break;
            case st::StrikeEventKind::VaultPlainJump: ++m.vault_plain_jumps; break;
        }
    }
    // a plant that ended this step (after this step's events: a latch and a resolve may share the step)
    if (prev_phase == static_cast<std::int32_t>(st::StrikePhase::Plant) && ph != st::StrikePhase::Plant) {
        if (!plant_latched_) {
            ++m.plants_unlatched;
            if (plant_wanted_sweep_) ++m.confusions_plant_for_sweep;
        }
    }
}

void FeelLab::step_pigeon(bool frozen) {
    if (world_.living.empty()) {
        return;
    }
    if (pigeon_flinch_ > 0) {
        --pigeon_flinch_;
    }
    if (frozen) {
        return;   // A8.1: the living freeze with the world
    }
    if (pigeon_wait_ > 0) {
        --pigeon_wait_;
        return;
    }
    st::StrikeLiving& p = world_.living[0];
    const float x = p.at.x + pigeon_dir_ * strip_.pigeon_speed * lab_step_s;
    if (x >= strip_.pigeon_x1) {
        p.at.x = strip_.pigeon_x1;
        pigeon_dir_ = -1.0f;
        pigeon_wait_ = strip_.pigeon_pause;
    } else if (x <= strip_.pigeon_x0) {
        p.at.x = strip_.pigeon_x0;
        pigeon_dir_ = 1.0f;
        pigeon_wait_ = strip_.pigeon_pause;
    } else {
        p.at.x = x;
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
                if (k == st::TakeoffKind::Jump || k == st::TakeoffKind::CoyoteJump || k == st::TakeoffKind::DoubleJump) {
                    if (k == st::TakeoffKind::Jump || k == st::TakeoffKind::DoubleJump) {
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
                // The gate's measure: a fall from the lips into the first gap onto the lower path.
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
                // The same for the reach (pass J-2): a stretch that began on F (between the two gaps).
                if (reach_start()) {
                    if (e.at.x >= strip_.reach_x0 && e.at.x <= strip_.reach_x1 + 0.25f && e.at.y < strip_.gap_low_y + 0.05f) {
                        ++m.reach_falls;
                        if (air_start_jump_) {
                            ++m.reach_falls_after_jump;
                        }
                    }
                    if (e.at.y > strip_.gap_top_y - 0.05f && e.at.y < strip_.gap_top_y + 0.05f && e.at.x > strip_.reach_x1 - 0.3f &&
                        e.at.x < strip_.reach_x1 + 1.5f) {
                        ++m.reach_crossings;
                    }
                }
                break;
            }
            case st::BodyEventKind::Mantled:
                ++m.mantles;
                if (e.at.x > strip_.gap_x1 - 0.3f && e.at.x < strip_.gap_x1 + 0.3f && e.at.y > strip_.gap_top_y - 0.05f &&
                    e.at.y < strip_.gap_top_y + 0.05f && air_start_x_ < strip_.gap_x0 + 0.5f) {
                    ++m.gap_crossings;
                }
                if (reach_start() && e.at.x > strip_.reach_x1 - 0.3f && e.at.x < strip_.reach_x1 + 0.3f &&
                    e.at.y > strip_.gap_top_y - 0.05f && e.at.y < strip_.gap_top_y + 0.05f) {
                    ++m.reach_crossings;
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
            case st::BodyEventKind::Dashed:      // the rework's dash (ruling 6): no measure of phase A counts it
            case st::BodyEventKind::DashEnded:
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
    // J4: the side follows the shown yaw (a turn swings the anchor round, it never jumps)
    const float f = motion_.ready ? std::cos(motion_.yaw) : static_cast<float>(body_.facing < 0 ? -1 : 1);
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

// Pass L: the pose kind from the body's state alone, exactly as build_pose reads it (ACTION 9.1): the living
// body does not decide it, it only draws it.
PoseKind FeelLab::read_pose_kind() const {
    const st::BodyMotion& b = body_;
    const st::FeelBody& p = tuning_.p;
    // the rework (ruling 31): in a combat chapter the fight's acts have poses of their own
    if (strip_.combat && play_.begun()) {
        const PoseKind c = read_combat_pose_kind();
        if (c != PoseKind::Idle) return c;
    }
    switch (b.phase) {
        case st::BodyPhase::Airborne:
            if (b.vel.y > 0.8f) return PoseKind::Rise;
            if (b.vel.y < -0.8f) return PoseKind::Fall;
            return PoseKind::Apex;
        case st::BodyPhase::Mantle: return PoseKind::Mantle;
        case st::BodyPhase::Roll: return PoseKind::Roll;
        case st::BodyPhase::VoidCut: return PoseKind::VoidCut;
        case st::BodyPhase::Dash: return PoseKind::Dash;   // the rework, ruling 31: a pose of its own, on the ground or in the air
        case st::BodyPhase::Grounded: break;
    }
    if (b.recovery_left > 0) {
        return b.recovery_class == st::LandingClass::Hard ? PoseKind::LandHard : PoseKind::LandLight;
    }
    if (b.turn_skid_left > 0) {
        return PoseKind::Skid;
    }
    const float speed = std::fabs(b.vel.x);
    if (speed < 0.1f) {
        return PoseKind::Idle;
    }
    return speed > p.walk_speed + 0.3f ? PoseKind::Run : PoseKind::Walk;
}

// The rework (ruling 31): her act in the fight as a pose kind (Idle: none of the fight's; the body's own reading stands).
// A parry shows for 12 steps after the blow was met; the up-slash, the pogo and combo 2 and 3 while their move is out.
PoseKind FeelLab::read_combat_pose_kind() const {
    const st::LaleCombat& her = play_.her();
    switch (her.act) {
        case st::HerAct::LightOut: return PoseKind::LightOut;
        case st::HerAct::Hurt: return PoseKind::Hurt;
        case st::HerAct::Focus: return PoseKind::Focus;
        case st::HerAct::Wave: return PoseKind::Wave;
        default: break;
    }
    for (const PlayFx& f : play_.fx()) {
        if (f.kind == PlayFxKind::Parry && play_.world_steps() - f.step < 12u) return PoseKind::Parry;
    }
    if (her.act == st::HerAct::Strike) {
        switch (her.move) {
            case st::StrikeMove::UpSlash: return PoseKind::UpSlash;
            case st::StrikeMove::Pogo: return PoseKind::Pogo;
            case st::StrikeMove::Combo2: return PoseKind::Combo2;
            case st::StrikeMove::Combo3: return PoseKind::Combo3;
            default: break;
        }
    }
    return PoseKind::Idle;
}

bool pose_kind_combat(PoseKind k) { return static_cast<std::uint8_t>(k) >= static_cast<std::uint8_t>(PoseKind::Hurt); }

// Pass L: one step of the living body (st_lab_figure.h). advance false: a hit-stop, everything holds (A8.2).
void FeelLab::step_figure(const st::BodyEvents& ev, const LabInput& in, bool advance) {
    pose_.kind = read_pose_kind();
    pose_.root = body_.pos;
    {
        FigureFrame f;
        f.body = &body_;
        f.tuning = &tuning_;
        f.events = &ev;
        f.collision = &strip_.collision;
        if (strike_on_) {
            f.strike = &strike_;
            f.strike_numbers = &strike_p_;
            f.world = &world_;
            f.strike_events = &strike_events_;
        }
        f.kind = pose_.kind;
        f.move = in.move;
        f.run = in.move != 0.0f && !in.walk && std::fabs(in.move) >= tuning_.p.walk_stick_below;
        if (strike_on_ && breath_style_ == LabBreathStyle::On) {
            // pass M-2: her body takes the breath (the show's state of the last step; the vault's step is this one's)
            f.heat = show_.heat();
            f.vault_step = strike_.phase == st::StrikePhase::Vault ? strike_.phase_steps : 0;
            f.vault_point = show_.vault_point();
            if (f.vault_step > 0 && f.vault_step <= 1) {
                const float dir = strike_.vault_vx != 0.0f ? (strike_.vault_vx > 0.0f ? 1.0f : -1.0f) : static_cast<float>(body_.facing < 0 ? -1 : 1);
                f.vault_point = st::Vec2{body_.pos.x + dir * 0.9f, strike_.vault_ground_y};
            }
            f.vault_perfect = show_.vault_perfect();
            f.pole_bend = show_.pole_bend();
            f.release_age = show_.release_age();
            f.exhale_size = show_.exhale_size();
            f.exhale_age = show_.exhale_age();
            f.exhale_links = show_.exhale_links();
            f.hit_answer = true;
            f.breath_links = breath_.alive ? breath_.links : 0;
        }
        if (!advance && figure_.started()) {
            // a hit-stop: she holds (pass N: she comes out of it at an easing pace); pass O: with the breath's style on
            // the freeze is held but not dead (she and the pole shake, dying out by its last step; cloth goes on)
            figure_.hold_step(f, fb_.freeze_left);
            figure_.write_parts(pose_);
            pose_.pelvis_drop = figure_.pelvis_drop();
            pole_tip_ = figure_.pole_tip();
            return;
        }
        figure_.advance(f);
        // dust the living body asks for (a stop's heel): one of the J-2 layer's puffs (the oldest gives way)
        FigurePuff puff;
        if (advance && figure_style_ == LabFigureStyle::Living && figure_.puff(puff)) {
            std::size_t slot = 0;
            for (std::size_t i = 0; i < motion_.dust.size(); ++i) {
                if (motion_.dust[i].strength <= 0.0f) {
                    slot = i;
                    break;
                }
                if (motion_.dust[i].age > motion_.dust[slot].age) slot = i;
            }
            motion_.dust[slot] = LabDust{puff.at, puff.strength, puff.drift, 0};
        }
    }
    figure_.write_parts(pose_);
    pose_.pelvis_drop = figure_.pelvis_drop();
    pole_tip_ = figure_.pole_tip();
}

// Body stage 2: the figure the game wears (st_feel_lab.h set_body). The same calls, in the same order, as feel_tool
// dump-bones (native/demo/feel_tool_body.cpp): the solve on the lab's exact frames with the lab figure's own leg and
// ankle (hers once set_body gave the lab her measures: the drop is 0), the skirt's springs at her ground speed and
// airborne state, the braid along the lab's braid lowered by the drop.
void FeelLab::step_body(bool springs) {
    if (!body_on_ || figure_style_ != LabFigureStyle::Living) {
        return;
    }
    const FigureSkeleton& sk = figure_.skeleton();
    const FigureMeasures& ms = figure_.measures();
    body_solve(body_rest_, sk, body_frames_exact(sk, figure_.frames()), static_cast<double>(ms.leg()), static_cast<double>(ms.ankle_h),
               body_pose_);
    if (springs) {
        if (body_restart_) {
            body_skirt_ = BodySkirt();
            body_restart_ = false;
        }
        const bool air = body_.phase == st::BodyPhase::Airborne;
        body_skirt_step(body_rest_, body_skirt_tuning_, std::fabs(static_cast<double>(body_.vel.x)), air,
                        static_cast<double>(st::body_step_dt), body_skirt_, body_pose_);
    }
    const FigureChain& br = figure_.braid();
    std::array<BodyV3, figure_chain_points> chain = {};
    for (std::size_t k = 0; k < chain.size(); ++k) {
        chain[k] = BodyV3{static_cast<double>(br.p[k].x), static_cast<double>(br.p[k].y) + body_pose_.drop, static_cast<double>(br.z)};
    }
    body_hair_apply(body_rest_, chain, br.ready ? figure_chain_points : 0, body_pose_);
}

bool FeelLab::set_body(const BodyRest* rest, std::string& why) {
    why.clear();
    if (rest == nullptr) {
        body_on_ = false;
        body_restart_ = false;
        body_rest_ = BodyRest();
        body_names_.clear();
        body_pose_ = BodyPose();
        body_skirt_ = BodySkirt();
        set_figure_measures(FigureMeasures());   // pass O's figure again
        return true;
    }
    if (rest->bones.empty() || rest->pelvis < 0) {
        why = "the rest file has no pelvis";
        return false;
    }
    if (rest->bones.size() > static_cast<std::size_t>(lab_body_max_bones)) {
        why = "the rest file has " + st::fmt_int(static_cast<std::int64_t>(rest->bones.size())) + " bones, more than the lab hands the shell (" +
              st::fmt_int(lab_body_max_bones) + ")";
        return false;
    }
    body_rest_ = *rest;
    body_names_.clear();
    for (const BodyBone& b : body_rest_.bones) {
        body_names_.push_back(b.name);
    }
    body_on_ = true;
    body_restart_ = false;
    body_skirt_ = BodySkirt();
    set_figure_measures(figure_measures_of(body_rest_));
    step_body(false);
    return true;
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
        case st::BodyPhase::Dash: {
            // the rework, ruling 31: the dash as a pose of its own (the Mannequin style's: low and long, the trunk far
            // over, the front knee through, the back leg long behind; the feet skim the ground she dashes along)
            grounded_feet = false;
            out.kind = PoseKind::Dash;
            d = pose_def(30.0f, 55.0f, 75.0f, -30.0f, 25.0f, 20.0f, 30.0f, -40.0f, 25.0f);
            hip_lift = b.support >= 0 ? 0.80f * lab_detail::hip_height : lab_detail::hip_height;
            break;
        }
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
    // the rework (ruling 31): the fight's acts as Tier 0 poses of their own (the Mannequin style)
    if (strip_.combat && play_.begun()) {
        const PoseKind c = read_combat_pose_kind();
        if (c != PoseKind::Idle) {
            out.kind = c;
            switch (c) {
                case PoseKind::Hurt: d = pose_def(-18.0f, 30.0f, 40.0f, -10.0f, 30.0f, 130.0f, 30.0f, 110.0f, 40.0f); break;
                case PoseKind::Focus: d = pose_def(10.0f, 80.0f, 95.0f, -20.0f, 110.0f, 70.0f, 30.0f, 60.0f, 40.0f); break;
                case PoseKind::LightOut: d = pose_def(35.0f, 95.0f, 125.0f, 90.0f, 125.0f, 10.0f, 10.0f, 5.0f, 10.0f); break;
                case PoseKind::UpSlash: d = pose_def(-6.0f, 20.0f, 25.0f, -10.0f, 20.0f, 170.0f, 10.0f, 60.0f, 30.0f); break;
                case PoseKind::Pogo: d = pose_def(25.0f, 95.0f, 120.0f, 80.0f, 110.0f, -40.0f, 10.0f, 30.0f, 40.0f); break;
                case PoseKind::Combo2: d = pose_def(14.0f, 40.0f, 45.0f, -24.0f, 25.0f, 20.0f, 20.0f, -30.0f, 40.0f); break;
                case PoseKind::Combo3: d = pose_def(24.0f, 60.0f, 60.0f, -34.0f, 20.0f, 150.0f, 15.0f, 40.0f, 30.0f); break;
                case PoseKind::Wave: d = pose_def(18.0f, 55.0f, 50.0f, -30.0f, 25.0f, 90.0f, 5.0f, 85.0f, 10.0f); break;
                case PoseKind::Parry: d = pose_def(-4.0f, 35.0f, 40.0f, -18.0f, 30.0f, 115.0f, 25.0f, 95.0f, 30.0f); break;
                default: break;
            }
            if (c == PoseKind::Focus || c == PoseKind::LightOut) {
                grounded_feet = false;
                hip_lift = c == PoseKind::LightOut ? 0.42f : 0.55f;
            }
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

    // Phase B: the pole follows the strike (ACTION 9.2: it slides along its axis to meet the strike point
    // on the contact step). pole_mode 0 carried, 1 swept / aimed, 2 straight down (the plant), 3 gathered.
    std::int32_t pole_mode = 0;
    float pole_deg = 0.0f;           // local frame: the pole's direction, degrees from forward, + up
    st::Vec2 pole_target_local;      // the tip's target (pole_aim)
    bool pole_aim = false;
    if (strike_on_) {
        const st::StrikeState& ss = strike_;
        const st::FeelStrike& sp = strike_p_;
        auto to_local = [&](st::Vec2 w) {
            return st::Vec2{(w.x - b.pos.x) * static_cast<float>(b.facing < 0 ? -1 : 1), w.y - b.pos.y};
        };
        if (ss.phase == st::StrikePhase::Sweep) {
            pole_mode = 1;
            const float lo = ss.sweep_air ? sp.air_lo_deg : sp.ground_lo_deg;
            const float hi = ss.sweep_air ? sp.air_hi_deg : sp.ground_hi_deg;
            const std::int32_t k = ss.phase_steps;
            const std::int32_t su = st::max_of(sp.sweep_startup_steps, 1);
            const std::int32_t ac = st::max_of(sp.sweep_active_steps, 1);
            const std::int32_t rc = st::max_of(sp.sweep_recovery_steps, 1);
            if (k <= su) {
                pole_deg = st::lerp(105.0f, hi + 20.0f, static_cast<float>(k) / static_cast<float>(su));
            } else if (k <= su + ac) {
                pole_deg = st::lerp(hi + 20.0f, lo, static_cast<float>(k - su) / static_cast<float>(ac));
            } else {
                pole_deg = st::lerp(lo, 105.0f, st::clamp01(static_cast<float>(k - su - ac) / static_cast<float>(rc)));
            }
            if (ss.connected && ss.last_choice.point >= 0 && static_cast<std::size_t>(ss.last_choice.point) < world_.points.size() &&
                k <= su + ac + 4) {
                pole_aim = true;
                pole_target_local = to_local(world_.points[static_cast<std::size_t>(ss.last_choice.point)].at);
            }
        } else if (ss.phase == st::StrikePhase::Plant) {
            pole_mode = 2;
            pole_deg = -90.0f;
            if (ss.latched >= 0 && static_cast<std::size_t>(ss.latched) < world_.points.size()) {
                pole_aim = true;
                pole_target_local = to_local(world_.points[static_cast<std::size_t>(ss.latched)].at);
            }
        } else if (ss.phase == st::StrikePhase::Gather) {
            pole_mode = 3;
            pole_deg = 95.0f;
        }
        if (pole_mode == 1 || pole_mode == 2) {
            // the near arm reaches along the pole
            const float a = 90.0f + pole_deg;   // from straight down, + forward
            d.near_arm = st::clamp_of(a, -30.0f, 175.0f);
            d.near_elbow = 8.0f;
        } else if (pole_mode == 3) {
            d.near_arm = 35.0f;
            d.near_elbow = 100.0f;
        }
    }

    // J4: the target's hip lift (the lower foot on the ground, or the airborne hip), then the crossfade: on a
    // change of pose kind or pole mode every channel blends from what was shown over lab_pose_blend_steps (the
    // same share on every step: the first step already moves a sixth of the way), so no pose pops. Rise, apex and fall are one blend by
    // vertical speed (above), so their kind changes are continuous already.
    float target_lift = hip_lift;
    if (grounded_feet) {
        const st::Vec2 tk = down_dir(d.near_thigh) * lab_detail::thigh_len;
        const st::Vec2 tf = tk + down_dir(d.near_thigh - d.near_knee) * lab_detail::shin_len;
        const st::Vec2 uk = down_dir(d.far_thigh) * lab_detail::thigh_len;
        const st::Vec2 uf = uk + down_dir(d.far_thigh - d.far_knee) * lab_detail::shin_len;
        target_lift = -st::min_of(tf.y, uf.y) + 0.03f;   // the lower foot on the ground (ankle height)
    }
    std::array<float, lab_pose_channels> target = {d.torso,   d.near_thigh, d.near_knee, d.far_thigh, d.far_knee, d.near_arm,
                                                   d.near_elbow, d.far_arm, d.far_elbow, target_lift, lab_detail::wrap_deg(whole_rot)};
    LabMotion& mn = motion_next_;
    mn = motion_;
    const bool changed = !motion_.shown_ready || out.kind != motion_.kind || pole_mode != motion_.pole_mode;
    if (!motion_.shown_ready) {
        mn.left = 0;
    } else if (changed) {
        mn.from = motion_.shown;
        mn.left = lab_pose_blend_steps - 1;
    } else {
        mn.left = st::max_of(motion_.left - 1, 0);
    }
    mn.shown_ready = true;
    mn.kind = out.kind;
    mn.pole_mode = pole_mode;
    const float w = (motion_.shown_ready && (changed || motion_.left > 0))
                        ? lab_detail::blend_weight(1.0f - static_cast<float>(mn.left) / static_cast<float>(lab_pose_blend_steps))
                        : 1.0f;
    for (std::size_t i = 0; i < target.size(); ++i) {
        float t = target[i];
        if (i == 10) {
            // the rotation blends the short way round (a roll ends at -360 = 0)
            t = mn.from[i] + lab_detail::wrap_deg(t - mn.from[i]);
        }
        mn.shown[i] = w >= 1.0f ? target[i] : st::lerp(mn.from[i], t, w);
    }
    d = lab_detail::pose_def(mn.shown[0] + motion_.lean, mn.shown[1], mn.shown[2], mn.shown[3], mn.shown[4], mn.shown[5], mn.shown[6],
                             mn.shown[7], mn.shown[8]);

    // Forward kinematics in the local frame (x forward, origin at the feet).
    st::Vec2 hip{0.0f, 0.0f};
    const st::Vec2 nk = hip + down_dir(d.near_thigh) * lab_detail::thigh_len;
    const st::Vec2 nf = nk + down_dir(d.near_thigh - d.near_knee) * lab_detail::shin_len;
    const st::Vec2 fk = hip + down_dir(d.far_thigh) * lab_detail::thigh_len;
    const st::Vec2 ff = fk + down_dir(d.far_thigh - d.far_knee) * lab_detail::shin_len;
    const float lift = mn.shown[9];
    const st::Vec2 shift{0.0f, lift};
    // Whole-body rotation (the roll) about the body's centre.
    const st::Vec2 centre{0.0f, 0.5f};
    const float rot = mn.shown[10];
    // J4: squash and stretch about her feet (volume kept: x by 1 / sqrt(y)). Stretch on the rise from her vertical
    // speed; the take-off step's own squash (never a delay: she is already rising); the landing squash scaled by
    // the impact, in over two steps and out over about ten.
    float sy = 1.0f;
    if (motion_.ready) {
        if (b.phase == st::BodyPhase::Airborne && b.vel.y > 0.0f) {
            sy += lab_detail::stretch_max * st::clamp01(b.vel.y / st::max_of(tuning_.v0_run, 1.0f));
        }
        sy += motion_.takeoff_squash;
        sy -= motion_.land_amp * lab_detail::land_envelope(motion_.land_age);
    }
    const float sx = 1.0f / std::sqrt(st::max_of(sy, 0.5f));
    auto place = [&](st::Vec2 v) {
        st::Vec2 q = v + shift;
        if (rot != 0.0f) {
            q = centre + st::rotate_deg(q - centre, rot);
        }
        return st::Vec2{q.x * sx, q.y * sy};
    };
    // J4: the side she faces is a yaw seen from the side: x by cos(yaw); mid-turn the forward parts swing in depth.
    const float face = motion_.ready ? std::cos(motion_.yaw) : static_cast<float>(b.facing < 0 ? -1 : 1);
    const float depth = motion_.ready ? std::sin(motion_.yaw) : 0.0f;
    auto world = [&](st::Vec2 local, float z) {
        return st::Vec3{b.pos.x + face * local.x, b.pos.y + local.y, strip_.collision.plane_z + z + depth * local.x};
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
    auto add = [&](LabShape shape, LabTint tint, st::Vec2 a_local_placed, st::Vec2 b_local_placed, float thick, float part_depth,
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
        part.size = st::Vec3{thick * sx, st::max_of(len, 0.001f), part_depth};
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
        // J4: the head leads a turn: its yaw eases faster than the body's and starts with the turn skid; shown
        // as the head carried toward the side it turns to (a world-space shift: it never scales with the yaw)
        if (motion_.ready && out.count == 3) {
            out.parts[2].base.x += lab_detail::head_lead * (std::cos(motion_.head_yaw) - face);
        }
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
    // 16 the pole (1.8 m, carried in the far hand, slanting up behind her; in a strike in the near hand),
    // 17 its brass hood (the thumb flick of the cap tilts it, 2.5)
    {
        st::Vec2 dir_local = st::normalized(st::rotate_deg(st::Vec2{-0.42f, 0.91f}, rot));
        st::Vec2 hand = place(fh);
        float z = 0.16f;
        if (pole_mode != 0) {
            hand = place(nh);
            z = -0.16f;
            dir_local = st::Vec2{std::cos(pole_deg * lab_detail::deg), std::sin(pole_deg * lab_detail::deg)};
        }
        st::Vec2 a = hand - dir_local * 0.55f;
        if (pole_aim) {
            // aimed: the pole points from the hand at the strike point and slides so its tip meets it
            const st::Vec2 to = pole_target_local - hand;
            const float len = st::length(to);
            if (len > 0.05f && std::isfinite(len)) {
                dir_local = to * (1.0f / len);
                const float slide = st::clamp_of(lab_detail::pole_len - len, 0.15f, 1.4f);
                a = hand - dir_local * slide;
            }
        }
        st::Vec2 tip = a + dir_local * lab_detail::pole_len;
        // J4: the pole turns at most pole_turn_max degrees and its foot slides at most pole_slide_max metres a
        // step (into and out of a sweep or a plant, at a gather, through a turn; a sweep's own authored swing is
        // slower than the limit). Only an aimed pole is exact (ACTION 9.2: its tip meets the struck point on the
        // contact step, the strike's impact frame); after the aim it swings back under the limit.
        if (motion_.shown_ready && !pole_aim) {
            const st::Vec2 pf{motion_.pole_shown[0], motion_.pole_shown[1]};
            const st::Vec2 pt{motion_.pole_shown[2], motion_.pole_shown[3]};
            const float pa = std::atan2(pt.y - pf.y, pt.x - pf.x) / lab_detail::deg;
            const float ta = std::atan2(dir_local.y, dir_local.x) / lab_detail::deg;
            const float na = pa + st::clamp_of(lab_detail::wrap_deg(ta - pa), -lab_detail::pole_turn_max, lab_detail::pole_turn_max);
            dir_local = st::Vec2{std::cos(na * lab_detail::deg), std::sin(na * lab_detail::deg)};
            const st::Vec2 move = a - pf;
            const float ml = st::length(move);
            if (ml > lab_detail::pole_slide_max && std::isfinite(ml)) {
                a = pf + move * (lab_detail::pole_slide_max / ml);
            }
            tip = a + dir_local * lab_detail::pole_len;
        }
        mn.pole_shown = {a.x, a.y, tip.x, tip.y};
        add(LabShape::Cylinder, LabTint::Pole, a, tip, 0.035f, 0.035f, z);
        st::Vec2 hood_dir = dir_local;
        if (strike_on_ && strike_.cap_anim_left > 0) {
            const float k = static_cast<float>(strike_.cap_anim_left) / static_cast<float>(st::max_of(strike_p_.cap_steps, 1));
            hood_dir = st::rotate_deg(dir_local, 70.0f * k);
        }
        add(LabShape::Cylinder, LabTint::Brass, tip, tip + hood_dir * 0.12f, 0.07f, 0.07f, z);
        pole_tip_ = st::Vec2{b.pos.x + face * tip.x, b.pos.y + tip.y};
    }
}

void FeelLab::advance_motion(const st::BodyEvents& ev) {
    using lab_detail::dust_life;
    using lab_detail::head_yaw_rate;
    using lab_detail::land_squash_max;
    using lab_detail::land_squash_min;
    using lab_detail::lean_gain;
    using lab_detail::lean_max;
    using lab_detail::lean_rate;
    using lab_detail::takeoff_squash;
    using lab_detail::takeoff_squash_decay;
    using lab_detail::yaw_rate;
    LabMotion& m = motion_;
    const st::BodyMotion& b = body_;
    const float pi = 3.14159265f;
    const float yaw_target = b.facing < 0 ? pi : 0.0f;
    if (!m.ready) {
        m.yaw = yaw_target;
        m.head_yaw = yaw_target;
        m.lean = 0.0f;
        m.takeoff_squash = 0.0f;
        m.body_squash_age = 1000;
        m.body_stretch_age = 1000;
        m.land_amp = 0.0f;
        m.land_age = 1000;
        m.nudge_age = 1000;
        m.dust = {};
    } else {
        m.yaw = lab_detail::approach(m.yaw, yaw_target, yaw_rate);
        // the head turns first: into the turn skid's new side at once, and faster than the body
        float head_target = yaw_target;
        if (b.phase == st::BodyPhase::Grounded && b.turn_skid_left > 0 && std::fabs(b.vel.x) > 0.1f) {
            head_target = b.vel.x > 0.0f ? pi : 0.0f;
        }
        m.head_yaw = lab_detail::approach(m.head_yaw, head_target, head_yaw_rate);
        // she leans into her acceleration (forward when she speeds up, back when she brakes or skids)
        const float accel = (b.vel.x - m.prev_vx) / lab_step_s * static_cast<float>(b.facing < 0 ? -1 : 1);
        const float lean_target = b.phase == st::BodyPhase::Grounded ? st::clamp_of(accel * lean_gain, -lean_max, lean_max) : 0.0f;
        m.lean += (lean_target - m.lean) * lean_rate;
        m.takeoff_squash *= takeoff_squash_decay;
        if (std::fabs(m.takeoff_squash) < 0.002f) m.takeoff_squash = 0.0f;
        if (m.body_squash_age < 1000) ++m.body_squash_age;
        if (m.body_stretch_age < 1000) ++m.body_stretch_age;
        if (m.land_age < 1000) ++m.land_age;
        if (m.nudge_age < 1000) ++m.nudge_age;
        for (LabDust& d : m.dust) {
            if (d.strength > 0.0f && ++d.age >= dust_life) d = LabDust();
        }
    }
    m.prev_vx = b.vel.x;
    auto puff = [&m](st::Vec2 at, float strength, float drift) {
        std::size_t slot = 0;
        for (std::size_t i = 0; i < m.dust.size(); ++i) {
            if (m.dust[i].strength <= 0.0f) {
                slot = i;
                break;
            }
            if (m.dust[i].age > m.dust[slot].age) slot = i;   // all in use: the oldest
        }
        m.dust[slot] = LabDust{at, strength, drift, 0};
    };
    const float away = b.vel.x > 0.05f ? -1.0f : (b.vel.x < -0.05f ? 1.0f : 0.0f);
    const float hard = st::max_of(tuning_.p.hard_landing_speed, 1.0f);
    for (std::int32_t i = 0; i < ev.count; ++i) {
        const st::BodyEvent& e = ev.items[static_cast<std::size_t>(i)];
        if (e.kind == st::BodyEventKind::TookOff &&
            (e.detail == static_cast<std::uint8_t>(st::TakeoffKind::Jump) ||
             e.detail == static_cast<std::uint8_t>(st::TakeoffKind::CoyoteJump) ||
             e.detail == static_cast<std::uint8_t>(st::TakeoffKind::DoubleJump))) {
            m.takeoff_squash = takeoff_squash;
            m.body_stretch_age = 0;   // ruling 29: her mesh stretches 1.06 x
            if (e.detail == static_cast<std::uint8_t>(st::TakeoffKind::Jump)) puff(e.at, 0.45f, 0.5f * away);
        } else if (e.kind == st::BodyEventKind::Landed) {
            if (e.detail == static_cast<std::uint8_t>(st::LandingClass::Hard)) m.body_squash_age = 0;   // ruling 29: 0.92 x
            const float k = st::clamp01((e.speed - 4.0f) / st::max_of(hard - 4.0f, 0.1f));
            m.land_amp = st::lerp(land_squash_min, land_squash_max, k);
            m.land_age = 0;
            puff(e.at, st::clamp_of(e.speed / hard, 0.25f, 1.0f), 0.0f);
            if (e.detail != static_cast<std::uint8_t>(st::LandingClass::Light) && !strike_on_) m.nudge_age = 0;
        } else if (e.kind == st::BodyEventKind::TurnSkid) {
            puff(e.at, 0.4f, 0.8f * away);
        }
    }
    if (b.phase == st::BodyPhase::Grounded && b.turn_skid_left > 0 && b.turn_skid_left % 4 == 0) {
        puff(b.pos, 0.22f, 0.6f * away);
    }
    m.ready = true;
}

void FeelLab::add_dust_glows(LabWorldView& v) const {
    for (const LabDust& d : motion_.dust) {
        if (d.strength <= 0.0f) continue;
        if (v.glow_count >= lab_max_glows) {
            ++v.glows_dropped;   // never silent (the integration, engineer B)
            continue;
        }
        const float t = static_cast<float>(d.age) / static_cast<float>(lab_detail::dust_life);
        const float secs = static_cast<float>(d.age) * lab_step_s;
        LabGlow& q = v.glows[static_cast<std::size_t>(v.glow_count)];
        q.id = lab_glow_id_base + v.glow_count;
        q.kind = LabGlowKind::Dust;
        // a pale stone puff at her feet, in front of the plane: it swells, rises a little, drifts and fades
        q.pos = st::Vec3{d.at.x + d.drift * secs, d.at.y + 0.06f + 0.25f * t * d.strength, strip_.collision.plane_z - 0.25f};
        q.size = (0.14f + 0.55f * d.strength) * (0.5f + 0.7f * std::sqrt(t));
        q.r = 0.80f;
        q.g = 0.76f;
        q.b = 0.70f;
        q.intensity = 0.55f * d.strength * (1.0f - t) * (1.0f - t);
        ++v.glow_count;
    }
}

void FeelLab::step_camera(bool snap, bool frozen) {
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
    // Smooth responsive vertical framing: re-centre on landing, and gently track high jumps or chasm drops
    float frame_y = cam_y_;
    if (b.phase == st::BodyPhase::Grounded || b.phase == st::BodyPhase::Roll || b.phase == st::BodyPhase::Mantle) {
        frame_y = b.pos.y;
    } else if (b.phase == st::BodyPhase::VoidCut) {
        frame_y = st::max_of(b.pos.y + 0.5f, -2.0f);
    } else if (b.phase != st::BodyPhase::Grounded) {
        // rework 15.4: airborne (and dashing), the frame holds while her feet stay within the dead zone above and below
        // the ground she left, so a normal jump moves the camera not at all and the ground stays in view
        if (b.pos.y > cam_y_ + cp.dead_up) {
            frame_y = b.pos.y - cp.dead_up;
        } else if (b.pos.y < cam_y_ - cp.dead_down) {
            frame_y = st::max_of(b.pos.y + cp.dead_down, -2.0f);
        }
    }
    // pass M-2 (6.3): in a breath of three links or more the frame rises to hold her apex (switchable off)
    const bool breath_cam = strike_on_ && breath_style_ == LabBreathStyle::On && breath_camera_;
    if (breath_cam && show_.camera_rise() > 0.001f && b.phase == st::BodyPhase::Airborne) {
        frame_y = st::lerp(frame_y, st::max_of(frame_y, b.pos.y - cp.dead_up), st::clamp01(show_.camera_rise() / 0.55f));
    }
    // the integration (engineer C; ruling 20, design 3.1 and 3.3): while a keeper's or guardian's fight is on the camera
    // eases out to the arena distance (0.6 s; back over 1.0 s) and frames the arena: its middle when the arena fits the
    // view at that distance (16:9), else her look clamped inside it. Presentation only (no digest reads the camera).
    float x_follow = b.pos.x + look_target;
    const bool arena = strike_on_ && strip_.combat && play_.begun() && play_.out().arena_on;
    if (arena) {
        arena_lo_ = st::min_of(play_.out().arena_x0, play_.out().arena_x1);
        arena_hi_ = st::max_of(play_.out().arena_x0, play_.out().arena_x1);
    }
    if (snap) {
        arena_mix_ = arena ? 1.0f : 0.0f;
    } else if (!frozen) {
        arena_mix_ = arena ? st::min_of(1.0f, arena_mix_ + lab_step_s / 0.6f) : st::max_of(0.0f, arena_mix_ - lab_step_s / 1.0f);
    }
    const float arena_k = st::smoothstep(0.0f, 1.0f, arena_mix_);
    if (arena_k > 0.0f && arena_hi_ > arena_lo_) {
        const float half = cp.zone_distance * std::tan(0.5f * cp.fov_v * 3.14159265f / 180.0f) * (16.0f / 9.0f);
        const float framed = (arena_hi_ - arena_lo_ <= 2.0f * half) ? 0.5f * (arena_lo_ + arena_hi_)
                                                                    : st::clamp_of(x_follow, arena_lo_ + half, arena_hi_ - half);
        x_follow = st::lerp(x_follow, framed, arena_k);
    }
    const float x_target = st::clamp_of(x_follow, camera_lo(), camera_hi());
    if (snap) {
        look_ = look_target;
        look_v_ = 0.0f;
        cam_x_ = st::clamp_of(b.pos.x + look_, camera_lo(), camera_hi());
        cam_vx_ = 0.0f;
        cam_y_ = frame_y;
        cam_vy_ = 0.0f;
    } else if (!frozen) {
        lab_detail::smooth_damp(look_, look_v_, look_target, cp.smooth_s * 1.5f, lab_step_s);
        lab_detail::smooth_damp(cam_x_, cam_vx_, x_target, cp.smooth_s, lab_step_s);
        lab_detail::smooth_damp(cam_y_, cam_vy_, frame_y, cp.smooth_s, lab_step_s);
    }
    // pass M-2 (A7.9, 6.3): the breath dolly, 2 % a link from link 3, 4 % at most (switchable off)
    const float dist = st::lerp(cp.distance, cp.zone_distance, arena_k) * (breath_cam ? show_.camera_dolly() : 1.0f);
    LabCameraView& v = camera_;
    // ACTION 6.3: the kicks and the bell's trauma shake (st_feedback, capped), presentation only.
    st::Vec2 kick = strike_on_ ? fb_out_.camera_offset : st::Vec2{0.0f, 0.0f};
    if (strike_on_ && strip_.combat && play_.begun()) {
        // the fight's own kick (5.2: 0.08 m along the strike, gone in 0.12 s; it holds in a freeze), grown with the
        // distance so its size on the screen stays (ruling 4: x D / 15.8)
        kick = kick + play_.out().camera_kick * (cp.distance / 15.8f);
    }
    // J4: phase A has no feedback layer: the hard landing's nudge of ACTION 6.3 (3 cm down, the same number as
    // st_feedback's kick_hard_landing, back over 10 steps) is the lab's own here
    if (!strike_on_ && motion_.nudge_age < lab_detail::nudge_steps) {
        kick.y -= feedback_p_.kick_hard_landing *
                  (1.0f - static_cast<float>(motion_.nudge_age) / static_cast<float>(lab_detail::nudge_steps));
    }
    v.pos = st::Vec3{cam_x_ + kick.x, cam_y_ + cp.height + kick.y, strip_.collision.plane_z - dist};
    v.target = st::Vec3{cam_x_ + kick.x, cam_y_ + cp.target_height + kick.y, strip_.collision.plane_z};
    v.fov_v = cp.fov_v;
    v.focus_m = dist;
    v.fstop = cp.fstop;
    v.sensor_mm = cp.sensor_mm;
    v.distance = dist;
    v.zone = zone_cam_;
}

// The repair after the integration's review (finding 5, design 10): her region's own look ("memory": the dungeon's dark
// gold) eases in over lab_region_look_ease_steps at its door and back out as long; a start snaps it; a hit-stop holds it.
// Presentation only (no digest reads it).
void FeelLab::step_region_look(bool start, bool frozen) {
    const std::string* own = nullptr;
    if (strike_on_ && strip_.combat && play_.begun()) {
        const std::string& look = play_.region_def(play_.region()).look;
        if (!look.empty() && look != lab_street_look) {
            own = &look;
        }
    }
    region_look_on_ = own != nullptr;
    if (own != nullptr && region_look_ != *own) {
        region_look_ = *own;
    }
    if (start) {
        region_look_steps_ = own != nullptr ? lab_region_look_ease_steps : 0;
        if (own == nullptr) {
            region_look_.clear();
        }
    } else if (!frozen) {
        // an integer step timer (TECH_SPEC: timers count 120 Hz steps)
        region_look_steps_ = own != nullptr ? st::min_of(lab_region_look_ease_steps, region_look_steps_ + 1) : st::max_of(0, region_look_steps_ - 1);
    }
}

// ---- zone 2 drawn (phase B) ----
namespace lab_detail {

LabPart shape_part(LabShape shape, LabTint tint, float cx, float y0, float z, float w, float h, float d) {
    LabPart p;
    p.shape = shape;
    p.tint = tint;
    p.base = st::Vec3{cx, y0, z};
    p.size = st::Vec3{w, h, d};
    p.roll_deg = 0.0f;
    return p;
}

// A hanging thing pivoting at `pivot`, its bottom `drop` below the pivot when still, swung by
// `angle` radians (+ = its bottom toward +x): base and roll for LabPart (up axis (-sin roll, cos roll)).
void hang(LabPart& p, st::Vec2 pivot, float drop, float angle, float z) {
    const float sa = std::sin(angle);
    const float ca = std::cos(angle);
    p.base = st::Vec3{pivot.x + drop * sa, pivot.y - drop * ca, z};
    p.roll_deg = angle / deg;
}

// The hour's colour (R7.2: the collar shows the band of the flame's hour), linear.
// Vivid, unmistakably distinct jewel-tone light signatures per hour band so players can immediately distinguish
// Morning (05:00-09:59 Sky-Cyan) vs Sunset/Evening (16:00-20:59 Deep Amber) vs Noon (10:00-15:59 Solar Gold)
// vs Pre-Dawn (04:00-04:59 Mystical Violet) vs Night (21:00-03:59 Moon Emerald) at a single glance!
void hour_colour(std::int32_t hour_min, float& r, float& g, float& b) {
    const std::int32_t h = hour_min < 0 ? 0 : (hour_min / 60) % 24;
    if (h >= 21 || h < 4) {
        r = 0.12f; g = 1.00f; b = 0.62f;     // night: vivid moon emerald-teal (#1FFFA0)
    } else if (h < 5) {
        r = 0.62f; g = 0.30f; b = 1.00f;     // pre-dawn: vivid mystical violet-lavender (#9E4DFF)
    } else if (h < 10) {
        r = 0.10f; g = 0.85f; b = 1.00f;     // morning/dawn: vivid luminous morning sky-cyan (#1AD9FF)
    } else if (h < 16) {
        r = 1.00f; g = 0.90f; b = 0.14f;     // midday/day: radiant solar gold (#FFE624)
    } else {
        r = 1.00f; g = 0.36f; b = 0.05f;     // evening/sunset: rich deep sunset amber-orange (#FF5C0D)
    }
}

}  // namespace lab_detail

void zone2_statics(const Strip& s, std::vector<LabPart>& out) {
    std::vector<std::string> owner;
    zone2_statics_owned(s, out, owner);
}

void zone2_statics_owned(const Strip& s, std::vector<LabPart>& out, std::vector<std::string>& owner) {
    using lab_detail::shape_part;
    out.clear();
    owner.clear();
    const float z = zone2_z;
    const float patch = 0.12f;
    std::string thing;   // the thing the next shapes belong to (the strike point's id before its '.')
    auto push = [&](const LabPart& q) {
        out.push_back(q);
        owner.push_back(thing);   // a polished patch too: with the kit, the piece's own strike marks replace it (ground fix)
    };
    auto fitting = [&](st::Vec2 at, float w) {
        // a brass fitting on the strike point and its polished patch facing the camera (z toward the camera)
        push(shape_part(LabShape::Box, LabTint::Brass, at.x, at.y - 0.05f, z, w, 0.10f, 0.12f));
        push(shape_part(LabShape::Box, LabTint::Polish, at.x, at.y - 0.06f, z - 0.065f, patch, patch, 0.01f));
    };
    std::int32_t asset = -1;
    for (const st::StrikePoint& p : s.world.points) {
        const bool new_asset = p.asset != asset;
        asset = p.asset;
        const std::string_view id(p.id);
        thing = std::string(id.substr(0, id.find('.')));
        const bool part_of_post = id.find(".bar") != std::string_view::npos || id.find(".port") != std::string_view::npos ||
                                  id.find(".crown") != std::string_view::npos || id.find(".bracket") != std::string_view::npos;
        if (part_of_post) {
            if (id.find(".bar") != std::string_view::npos) {
                const float ground = p.at.y - 1.4f;
                if (new_asset) {
                    push(shape_part(LabShape::Cylinder, LabTint::Chalk, p.at.x, ground, z, 0.10f, 2.48f, 0.10f));   // the shaft
                }
                push(shape_part(LabShape::Box, LabTint::Chalk, p.at.x, p.at.y - 0.05f, z, 0.56f, 0.05f, 0.05f));   // the ladder bar
                fitting(p.at, 0.16f);
            } else if (id.find(".crown") != std::string_view::npos) {
                push(shape_part(LabShape::Sphere, LabTint::Brass, p.at.x, p.at.y - 0.16f, z, 0.16f, 0.16f, 0.16f));
                push(shape_part(LabShape::Box, LabTint::Polish, p.at.x, p.at.y - 0.13f, z - 0.085f, patch, patch, 0.01f));
            } else if (id.find(".bracket") != std::string_view::npos) {
                push(shape_part(LabShape::Box, LabTint::Chalk, p.at.x - 0.22f, p.at.y - 0.04f, z, 0.50f, 0.04f, 0.04f));   // the arm
                fitting(p.at, 0.14f);
            }
            // the port is on the lantern (world_view: it swings)
            continue;
        }
        switch (p.kind) {
            case st::StrikeKind::Iron: {   // a bollard (its top centre)
                const float h = 0.6f;
                push(shape_part(LabShape::Cylinder, LabTint::Chalk, p.at.x, p.at.y - h, z, 0.24f, h - 0.06f, 0.24f));
                push(shape_part(LabShape::Box, LabTint::Brass, p.at.x, p.at.y - 0.06f, z, 0.24f, 0.06f, 0.24f));
                push(shape_part(LabShape::Box, LabTint::Polish, p.at.x, p.at.y - 0.005f, z, patch, 0.01f, patch));
                break;
            }
            case st::StrikeKind::Bell: {   // a gallows: its post 0.6 m east, or the nearest place clear of the iron below
                const float top = p.at.y + 0.45f;
                const float ground = -0.46f;
                const float offsets[8] = {0.6f, -0.6f, 0.9f, -0.9f, 1.2f, -1.2f, 1.5f, -1.5f};
                float off = offsets[0];
                for (const float o : offsets) {
                    bool clear = true;
                    for (const st::StrikePoint& q : s.world.points) {
                        if (&q != &p && q.at.y < p.at.y && std::fabs(q.at.x - (p.at.x + o)) < 0.45f) clear = false;
                    }
                    if (clear) {
                        off = o;
                        break;
                    }
                }
                push(shape_part(LabShape::Cylinder, LabTint::Chalk, p.at.x + off, ground, z, 0.10f, top + 0.06f - ground, 0.10f));
                push(shape_part(LabShape::Box, LabTint::Chalk, p.at.x + 0.45f * off, top, z, std::fabs(off) + 0.16f, 0.05f, 0.05f));
                break;
            }
            case st::StrikeKind::Sign:
            case st::StrikeKind::Port:
            case st::StrikeKind::Hook:
            case st::StrikeKind::Socket:
                break;
        }
    }
    // (stage 2: the signs' one gallows (a post at x 76.5 with an 8.9 m arm across the lane since pass M appended sign_3
    // and sign_4) is no longer drawn: the signs hang from the kit's three sign posts, whose stand-ins are a post and an
    // arm each (sign_post_stand_in))
    for (std::size_t i = 0; i < out.size(); ++i) {
        out[i].id = static_cast<std::int32_t>(i);
    }
}

// ---- J5: the goal ----
bool goal_lamp_counts(const st::StrikeLamp& l) {
    return !l.fixed && !l.lokum;
}

bool goal_lamp_takes(const st::StrikeLamp& l, std::int32_t hour_min) {
    if (hour_min < 0) return false;
    if (l.takes_from_min < 0 || l.takes_to_min < 0) return true;
    if (l.takes_from_min <= l.takes_to_min) return hour_min >= l.takes_from_min && hour_min < l.takes_to_min;
    return hour_min >= l.takes_from_min || hour_min < l.takes_to_min;   // wraps at midnight
}

std::string goal_clock_text(std::uint32_t steps) {
    const std::uint32_t secs = steps / 120u;
    std::string s;
    st::append_int(s, static_cast<std::int64_t>(secs / 60u));
    s += ':';
    if (secs % 60u < 10u) s += '0';
    st::append_int(s, static_cast<std::int64_t>(secs % 60u));
    return s;
}

void FeelLab::count_goal() {
    goal_.total = 0;
    goal_.lit = 0;
    goal_.dead_end = false;
    for (const st::StrikeLamp& l : world_.lamps) {
        if (!goal_lamp_counts(l)) continue;
        ++goal_.total;
        if (l.lit) {
            ++goal_.lit;
            continue;
        }
        // can it still be lit? some flame (a lamp or the pole) must burn at an hour it takes
        bool source = strike_.pole.lit && goal_lamp_takes(l, strike_.pole.hour_min);
        for (const st::StrikeLamp& o : world_.lamps) {
            source = source || (o.lit && goal_lamp_takes(l, o.hour_min));
        }
        goal_.dead_end = goal_.dead_end || !source;
    }
}

void FeelLab::step_goal(const LabInput& in, bool returned, bool frozen) {
    LabGoal& g = goal_;
    const std::uint32_t now = steps_ - 1u;   // this step's index
    if (returned && (g.stage == GoalStage::Done || g.dead_end)) {
        // "again": the lamps as the strip lays them, the pole capped; she is already back at the start
        if (g.stage != GoalStage::Done) {
            goal_event_ = LabGoalEvent{now, false, g.stage == GoalStage::Running ? g.clock_steps : 0u, g.lit, g.total};
            goal_event_now_ = true;
            ++g.rounds_left;
        }
        reset_world();
        g.stage = GoalStage::Waiting;
        g.clock_steps = 0;
        g.clock_start = 0;
        g.near_lamp = -1;
        g.near_steps = 0;
        g.hint = GoalHint::None;
    }
    count_goal();
    if (g.stage == GoalStage::Waiting && in.strike_pressed) {
        g.stage = GoalStage::Running;
        g.clock_start = now;
    }
    if (g.stage == GoalStage::Running) {
        g.clock_steps = now + 1u - g.clock_start;
    }
    if (g.stage != GoalStage::Done && g.total > 0 && g.lit == g.total) {
        g.stage = GoalStage::Done;
        ++g.rounds_done;
        if (g.best_steps < 0 || static_cast<std::int32_t>(g.clock_steps) < g.best_steps) {
            g.best_steps = static_cast<std::int32_t>(g.clock_steps);
        }
        goal_event_ = LabGoalEvent{now, true, g.clock_steps, g.lit, g.total};
        goal_event_now_ = true;
        g.ring_left = lab_goal_ring_steps;
        contact_clicks_ += 2;   // the two bells ring once by themselves (the shell's stand-in sound)
        g.near_lamp = -1;
        g.near_steps = 0;
    }
    // presentation clocks
    g.dusk = g.stage == GoalStage::Done ? st::min_of(g.dusk + 1, lab_goal_dusk_steps) : st::max_of(g.dusk - 1, 0);
    if (g.ring_left > 0 && !frozen) --g.ring_left;
    if (refuse_hint_steps_ > 0 && !frozen) --refuse_hint_steps_;
    if (refuse_lamp_ >= 0 && static_cast<std::size_t>(refuse_lamp_) < world_.lamps.size() &&
        world_.lamps[static_cast<std::size_t>(refuse_lamp_)].lit) {
        refuse_hint_steps_ = 0;
        refuse_lamp_ = -1;
    }
    // the hint: responsive feedback near an unlit lamp (instant on refusal, 1.5 s on dead-end, 3 s on wrong/no flame)
    std::int32_t lamp_near = -1;
    float best = lab_goal_hint_reach;
    GoalHint kind = GoalHint::None;
    if (g.stage != GoalStage::Done) {
        for (std::size_t i = 0; i < world_.lamps.size(); ++i) {
            const st::StrikeLamp& l = world_.lamps[i];
            const float d = std::fabs(l.flame.x - body_.pos.x);
            if (!goal_lamp_counts(l) || l.lit || d > best) continue;
            const st::MeetingKind mk = st::preview_meeting(strike_.pole, l);
            if (mk == st::MeetingKind::PoleGives) continue;
            bool source = strike_.pole.lit && goal_lamp_takes(l, strike_.pole.hour_min);
            for (const st::StrikeLamp& o : world_.lamps) {
                source = source || (o.lit && goal_lamp_takes(l, o.hour_min));
            }
            lamp_near = static_cast<std::int32_t>(i);
            best = d;
            kind = !source ? GoalHint::HourGone : (mk == st::MeetingKind::Refused ? GoalHint::WantsHour : GoalHint::TakeFirst);
        }
    }
    if (lamp_near < 0) {
        g.near_lamp = -1;
        g.near_steps = 0;
    } else if (lamp_near == g.near_lamp) {
        ++g.near_steps;
    } else {
        g.near_lamp = lamp_near;
        g.near_steps = 1;
    }
    const std::int32_t wait_steps = (kind == GoalHint::HourGone) ? 180 : 360;
    g.hint = (lamp_near >= 0 && g.near_steps >= wait_steps) ? kind : GoalHint::None;
}

void FeelLab::goal_lines(std::vector<std::string>& out) const {
    out.clear();
    if (!strike_on_ || goal_.total <= 0) return;
    const std::string dot = " \xC2\xB7 ";
    if (language_ == 1) {
        // English only (set_language(1)); the Turkish lines below stay as they were.
        if (goal_.stage == GoalStage::Done) {
            out.push_back("All lit" + dot + goal_clock_text(goal_.clock_steps));
            out.push_back("Best " + goal_clock_text(static_cast<std::uint32_t>(st::max_of(goal_.best_steps, 0))));
            out.push_back("Hold R: again");
            return;
        }
        std::string n;
        st::append_int(n, goal_.lit);
        n += " / ";
        st::append_int(n, goal_.total);
        std::string line_en = "Lamps " + n;
        if (goal_.stage == GoalStage::Running) line_en += dot + goal_clock_text(goal_.clock_steps);
        out.push_back(line_en);
        if (goal_.best_steps >= 0) {
            out.push_back("Best " + goal_clock_text(static_cast<std::uint32_t>(goal_.best_steps)));
        }
        return;
    }
    if (goal_.stage == GoalStage::Done) {
        out.push_back("Hepsi yand\xC4\xB1" + dot + goal_clock_text(goal_.clock_steps));
        out.push_back("En iyi" + dot + "Best " + goal_clock_text(static_cast<std::uint32_t>(st::max_of(goal_.best_steps, 0))));
        out.push_back("R (bas\xC4\xB1l\xC4\xB1 tut): yeniden" + dot + "Hold R: again");
        return;
    }
    std::string a;
    st::append_int(a, goal_.lit);
    a += " / ";
    st::append_int(a, goal_.total);
    std::string line = "Lambalar " + a + dot + "Lamps " + a;
    if (goal_.stage == GoalStage::Running) line += dot + goal_clock_text(goal_.clock_steps);
    out.push_back(line);
    if (goal_.best_steps >= 0) {
        out.push_back("En iyi" + dot + "Best " + goal_clock_text(static_cast<std::uint32_t>(goal_.best_steps)));
    }
}

bool FeelLab::goal_hint(std::string& text, st::Vec3& at) const {
    if (!strike_on_) return false;
    const std::string dot = " \xC2\xB7 ";
    auto hhmm = [](std::int32_t m) {
        std::string s;
        if (m / 60 < 10) s += '0';
        st::append_int(s, m / 60);
        s += ':';
        if (m % 60 < 10) s += '0';
        st::append_int(s, m % 60);
        return s;
    };
    auto band_label_tr = [](std::int32_t m) -> std::string {
        const std::int32_t h = m < 0 ? 0 : (m / 60) % 24;
        if (h >= 21 || h < 4) return "gece ate\xC5\x9Fi (ye\xC5\x9Fil)";
        if (h < 5)            return "\xC5\x9F""afak \xC3\xB6ncesi (mor)";
        if (h < 10)           return "sabah ate\xC5\x9Fi (mavi)";
        if (h < 16)           return "\xC3\xB6\xC4\x9Fle g\xC3\xBCne\xC5\x9Fi (alt\xC4\xB1n)";
        return "ak\xC5\x9F" "am ate\xC5\x9Fi (kehribar)";
    };
    // English (set_language(1)): the band with its colour, and the flame to take for it
    auto band_label_en = [](std::int32_t m) -> std::string {
        const std::int32_t h = m < 0 ? 0 : (m / 60) % 24;
        if (h >= 21 || h < 4) return "night (green)";
        if (h < 5)            return "pre-dawn (violet)";
        if (h < 10)           return "morning (blue)";
        if (h < 16)           return "noon (gold)";
        return "evening (amber)";
    };
    auto band_flame_en = [](std::int32_t m) -> std::string {
        const std::int32_t h = m < 0 ? 0 : (m / 60) % 24;
        if (h >= 21 || h < 4) return "a green flame";
        if (h < 5)            return "a violet flame";
        if (h < 10)           return "a blue flame";
        if (h < 16)           return "a gold flame";
        return "an amber flame";
    };
    const bool en = language_ == 1;
    if (refuse_hint_steps_ > 0 && refuse_lamp_ >= 0 && static_cast<std::size_t>(refuse_lamp_) < world_.lamps.size()) {
        const st::StrikeLamp& l = world_.lamps[static_cast<std::size_t>(refuse_lamp_)];
        const std::string w = hhmm(st::max_of(l.takes_from_min, 0)) + "-" + hhmm(st::max_of(l.takes_to_min, 0));
        if (en) {
            text = w + " " + band_label_en(l.takes_from_min) + " only" + dot + "Right-click to snuff, take " + band_flame_en(l.takes_from_min);
        } else {
            text = w + " " + band_label_tr(l.takes_from_min) + " ister" + dot + "Sa\xC4\x9F t\xC4\xB1kla s\xC3\xB6nd\xC3\xBCr, ayn\xC4\xB1 renk fenerden al";
        }
        at = st::Vec3{l.flame.x, l.flame.y + 0.72f, zone2_z};
        return true;
    }
    if (goal_.hint == GoalHint::None || goal_.near_lamp < 0 ||
        static_cast<std::size_t>(goal_.near_lamp) >= world_.lamps.size()) {
        return false;
    }
    const st::StrikeLamp& l = world_.lamps[static_cast<std::size_t>(goal_.near_lamp)];
    if (goal_.hint == GoalHint::TakeFirst) {
        if (en) {
            text = "Staff unlit: left-click a lit lamp to take its flame";
        } else {
            text = "Asa s\xC3\xB6n\xC3\xBCk: yanan bir fenerden sol t\xC4\xB1kla ate\xC5\x9F al";
        }
    } else if (goal_.hint == GoalHint::WantsHour) {
        const std::string w = hhmm(st::max_of(l.takes_from_min, 0)) + "-" + hhmm(st::max_of(l.takes_to_min, 0));
        if (en) {
            text = w + " " + band_label_en(l.takes_from_min) + " only" + dot + "Right-click to snuff, take " + band_flame_en(l.takes_from_min);
        } else {
            text = w + " " + band_label_tr(l.takes_from_min) + " ister" + dot + "Sa\xC4\x9F t\xC4\xB1kla kapa, ayn\xC4\xB1 renk fenerden al";
        }
    } else {
        if (en) {
            text = "No flame of this hour is left" + dot + "Hold R: start over";
        } else {
            text = "Bu saatin ate\xC5\x9Fi kalmad\xC4\xB1" + dot + "R (bas\xC4\xB1l\xC4\xB1 tut): ba\xC5\x9Ftan";
        }
    }
    at = st::Vec3{l.flame.x, l.flame.y + 0.72f, zone2_z};
    return true;
}

float FeelLab::goal_sky_hour(float base_hour) const {
    const float k = st::smoothstep(0.0f, 1.0f, static_cast<float>(goal_.dusk) / static_cast<float>(lab_goal_dusk_steps));
    return st::lerp(base_hour, goal_end_hour_, k);
}

void FeelLab::set_updraft(bool on, float x0, float x1, float top_y, float up_speed, float accel) {
    const bool sane = std::isfinite(x0) && std::isfinite(x1) && std::isfinite(top_y) && std::isfinite(up_speed) &&
                      std::isfinite(accel) && x1 > x0 && accel > 0.0f;
    updraft_on_ = on && sane;
    updraft_x0_ = x0;
    updraft_x1_ = x1;
    updraft_top_y_ = top_y;
    updraft_up_speed_ = up_speed;
    updraft_accel_ = accel;
}

void FeelLab::apply_updraft() {
    // ruling 28: the chapter's warm columns are its data (probe "updrafts"), stepped by the lab in live play and in its
    // records alike; the shell's live column (set_updraft) only acts where the chapter has none
    for (const st::ArenaUpdraft& u : strip_.play.updrafts) apply_play_updraft(body_, u);
    if (!strip_.play.updrafts.empty() || !updraft_on_ || body_.phase != st::BodyPhase::Airborne) {
        return;
    }
    if (body_.pos.x < updraft_x0_ || body_.pos.x > updraft_x1_ || body_.pos.y > updraft_top_y_) {
        return;
    }
    if (body_.vel.y < updraft_up_speed_) {
        body_.vel.y = st::min_of(updraft_up_speed_, body_.vel.y + updraft_accel_ * st::body_step_dt);
    }
}

// The integration (st_play.h): a combat chapter's step - the seam's order around the lab's body, strike, breath and
// feedback - or its hold behind a screen or the forge's page.
void FeelLab::step_play(const LabInput& in, st::BodyEvents& ev, bool frozen, bool held, bool& returned) {
    PlayStepIo io;
    io.body = &body_;
    io.tuning = &tuning_;
    io.collision = &strip_.collision;
    io.strike = &strike_;
    io.strike_world = &world_;
    io.strike_numbers = &strike_p_;
    io.fb = &fb_;
    io.feedback_numbers = &feedback_p_;
    io.breath = &breath_;
    io.breath_events = &breath_events_;
    io.strike_events = &strike_events_;
    io.body_events = &ev;
    st::ArenaUpdraft live;
    if (updraft_on_) {
        live.x0 = updraft_x0_;
        live.x1 = updraft_x1_;
        live.top_y = updraft_top_y_;
        live.up_speed = updraft_up_speed_;
        live.accel = updraft_accel_;
        io.live_updraft = &live;
    }
    io.held_cap_bonus = held_cap_bonus_;
    io.body_in = lab_detail::body_input(in);
    io.keys = lab_detail::play_keys(in);
    if (held) {
        play_.hold(io);
    } else {
        play_.step(io, frozen);
    }
    returned = io.placed;
    // engineer C: the frame's report and fight events for the shell (presentation and its routing only)
    play_report_merge(play_frame_report_, play_.report());
    if (play_.report().world_step) {
        const st::CombatEvents& ce = play_.out().events;
        for (std::int32_t i = 0; i < ce.count; ++i) play_frame_events_.push(ce.items[static_cast<std::size_t>(i)]);
        play_frame_events_.dropped += ce.dropped;
    }
}

void FeelLab::set_kit(const LabKit& kit, const std::vector<bool>& present) {
    const std::size_t n = world_.points.size();
    kit_at_point_.assign(n, -1);
    kit_answer_of_point_.assign(n, -1);
    kit_post_.clear();
    kit_post_point_.clear();
    kit_post_pos_.clear();
    kit_post_is_bollard_.clear();
    kit_mark_.assign(n, st::Vec3{});
    kit_mark_has_.assign(n, 0u);
    for (std::size_t i = 0; i < kit.pieces.size() && i < static_cast<std::size_t>(lab_max_kit_pieces); ++i) {
        const LabKitPiece& pc = kit.pieces[i];
        if (!kit_role_moving(pc.role) || pc.point < 0 || static_cast<std::size_t>(pc.point) >= n) continue;
        if (i >= present.size() || !present[i]) continue;
        const std::int16_t k = static_cast<std::int16_t>(i);
        if (pc.role == LabKitRole::Post || pc.role == LabKitRole::Bollard) {
            kit_post_.push_back(k);
            kit_post_point_.push_back(pc.point);
            kit_post_pos_.push_back(pc.pos);
            kit_post_is_bollard_.push_back(pc.role == LabKitRole::Bollard ? 1u : 0u);
            // every iron point of the same thing makes it answer (a post's bar, crown and bracket)
            const std::string& id = world_.points[static_cast<std::size_t>(pc.point)].id;
            const std::string prefix = id.substr(0, id.find('.') + 1);
            for (std::size_t q = 0; q < n; ++q) {
                if (world_.points[q].kind == st::StrikeKind::Iron && world_.points[q].id.compare(0, prefix.size(), prefix) == 0) {
                    kit_answer_of_point_[q] = k;
                }
            }
        } else {
            kit_at_point_[static_cast<std::size_t>(pc.point)] = k;
            for (const LabKitMark& m : pc.marks) {
                if (m.point == pc.point) {
                    kit_mark_[static_cast<std::size_t>(pc.point)] = m.at;
                    kit_mark_has_[static_cast<std::size_t>(pc.point)] = 1u;
                }
            }
        }
    }
}

std::int32_t FeelLab::kit_parts_drawn() const {
    std::int32_t c = static_cast<std::int32_t>(kit_post_.size());
    for (const std::int16_t k : kit_at_point_) {
        if (k >= 0) ++c;
    }
    return c;
}

void FeelLab::world_view(LabWorldView& v) const {
    using lab_detail::hang;
    using lab_detail::shape_part;
    v.part_count = 0;
    v.glow_count = 0;
    v.light_count = 0;
    v.parts_dropped = 0;
    v.glows_dropped = 0;
    v.lights_dropped = 0;
    v.culled = 0;
    // ruling 29: her body's squash (a hard landing: 0.92 for 4 steps, back over 4) and stretch (a take-off: 1.06, gone in 10)
    {
        float y = 1.0f;
        const std::int32_t sq = motion_.body_squash_age;
        if (sq < 4) {
            y -= 0.08f;
        } else if (sq < 8) {
            y -= 0.08f * (1.0f - st::smoothstep(0.0f, 1.0f, static_cast<float>(sq - 4) / 4.0f));
        }
        const std::int32_t st_age = motion_.body_stretch_age;
        if (st_age < 10) y += 0.06f * (1.0f - static_cast<float>(st_age) / 10.0f);
        v.body.scale_y = y;
        v.body.scale_x = 1.0f + 0.5f * (1.0f - y);
    }
    // the camera's reach (the integration, engineer B): half its width at her plane at 21:9, and a lamp light's reach
    const float view_half = camera_.distance * std::tan(0.5f * camera_.fov_v * 3.14159265f / 180.0f) * lab_view_aspect + lab_view_margin;
    const float view_x0 = view_cull_ ? camera_.target.x - view_half : -1.0e9f;
    const float view_x1 = view_cull_ ? camera_.target.x + view_half : 1.0e9f;
    // body stage 2: her pose for the shell (every bone of her rest file, its order), phase A and B alike
    v.body.count = 0;
    v.body.staff_shown = false;
    if (body_on_ && figure_style_ == LabFigureStyle::Living && body_pose_.rot.size() == body_rest_.bones.size() &&
        body_rest_.bones.size() <= static_cast<std::size_t>(lab_body_max_bones)) {
        const std::size_t n = body_rest_.bones.size();
        for (std::size_t i = 0; i < n; ++i) {
            const BodyQuat q = body_quat(body_delta(body_rest_, body_pose_, static_cast<std::int32_t>(i)));
            v.body.delta[i] = {static_cast<float>(q.w), static_cast<float>(q.x), static_cast<float>(q.y), static_cast<float>(q.z)};
        }
        const BodyV3 p = body_pose_.pos[static_cast<std::size_t>(body_rest_.pelvis)];
        v.body.pelvis = st::Vec3{static_cast<float>(p.x), static_cast<float>(p.y), static_cast<float>(p.z)};
        v.body.count = static_cast<std::int32_t>(n);
        const FigureSkeleton& sk = figure_.skeleton();
        const st::Vec3 sd = sk.pole_tip - sk.pole_foot;
        const float sl = st::length(sd);
        v.body.staff_shown = true;
        v.body.staff_left_hand = sk.on_pole[0];
        v.body.staff_right_hand = sk.on_pole[1] || !sk.on_pole[0];
        v.body.staff_dir = (sl > 1.0e-4f) ? (sd * (1.0f / sl)) : st::Vec3{0.0f, 1.0f, 0.0f};
        v.body.staff_tip = sk.pole_tip;
    }
    if (!strike_on_) {
        add_dust_glows(v);   // J4: phase A draws only the dust
        return;
    }
    const float z = zone2_z;
    // stage 2: the kit piece drawn at point i instead of its shapes (-1: the shapes), and its part: the piece's origin
    // at the pivot, turned by the swing
    auto kit_mesh = [this](std::size_t i) -> std::int16_t { return i < kit_at_point_.size() ? kit_at_point_[i] : std::int16_t(-1); };
    auto kit_part = [z](std::int16_t k, st::Vec2 pivot, float angle) {
        LabPart m = lab_detail::shape_part(LabShape::Box, LabTint::Iron, pivot.x, pivot.y, z, 1.0f, 1.0f, 1.0f);
        m.roll_deg = angle / lab_detail::deg;
        m.kit = k;
        return m;
    };
    // stable ids (the integration, engineer B): set per strike point, then running
    std::int32_t part_id = lab_part_id_base;
    auto add_part = [&v, &part_id](const LabPart& p) {
        if (v.part_count < lab_max_world_parts) {
            LabPart& q = v.parts[static_cast<std::size_t>(v.part_count)];
            q = p;
            q.id = part_id;
            ++v.part_count;
        } else {
            ++v.parts_dropped;
        }
        ++part_id;
    };
    // the polished patch of a hung thing at point i: with its kit piece, the strike mark on the piece's own surface
    // (ground fix, item 5), turned with the swing about the pivot; else the old patch, `drop` below the pivot at depth pz
    auto add_polish = [&](std::size_t i, st::Vec2 pivot, float angle, float drop, float pz) {
        if (kit_mesh(i) >= 0 && i < kit_mark_has_.size() && kit_mark_has_[i] != 0u) {
            const st::Vec3 m = kit_mark_[i];
            const float lx = m.x;
            const float ly = m.y - 0.5f * lab_kit_mark_m;   // the disc's foot, in the pivot's frame
            const float ca = std::cos(angle);
            const float sa = std::sin(angle);
            LabPart mark = shape_part(LabShape::Sphere, LabTint::Polish, pivot.x + lx * ca - ly * sa, pivot.y + lx * sa + ly * ca,
                                      z + m.z, lab_kit_mark_m, lab_kit_mark_m, lab_kit_mark_depth_m);
            mark.roll_deg = angle / lab_detail::deg;
            add_part(mark);
            return;
        }
        LabPart polish = shape_part(LabShape::Box, LabTint::Polish, 0.0f, 0.0f, pz, 0.12f, 0.12f, 0.01f);
        hang(polish, pivot, drop, angle, pz);
        add_part(polish);
    };
    auto add_glow = [&v](LabGlowKind kind, st::Vec3 pos, float size, float r, float g, float b, float intensity, float height = 0.0f) {
        if (v.glow_count < lab_max_glows) {
            LabGlow& q = v.glows[static_cast<std::size_t>(v.glow_count)];
            q.id = lab_glow_id_base + v.glow_count;
            q.kind = kind;
            q.pos = pos;
            q.size = size;
            q.r = r;
            q.g = g;
            q.b = b;
            q.intensity = st::min_of(intensity * lab_glow_gain, lab_glow_top);
            q.height = height;
            ++v.glow_count;
        } else {
            ++v.glows_dropped;
        }
    };
    const bool shiver_on = fb_out_.frozen && fb_out_.shiver_point >= 0;
    auto shiver_of = [&](std::int32_t point) {
        return (shiver_on && fb_out_.shiver_point == point) ? fb_out_.shiver : st::Vec2{0.0f, 0.0f};
    };
    // J5: at the end of a round the two bells ring once by themselves (a decaying swing, presentation only)
    const float bell_ring = goal_.ring_left > 0
                           ? 0.35f * std::sin(static_cast<float>(lab_goal_ring_steps - goal_.ring_left) * 0.11f) *
                                 static_cast<float>(goal_.ring_left) / static_cast<float>(lab_goal_ring_steps)
                           : 0.0f;
    auto swing_of = [&](std::size_t point) {
        const float own = point < strike_.swing_angle.size() ? strike_.swing_angle[point] : 0.0f;
        // pass M-2: the place answers (A7.7): the signs' wave, the bells stirring by themselves
        const float answer = breath_style_ == LabBreathStyle::On ? show_.point_swing(world_, static_cast<std::int32_t>(point)) : 0.0f;
        return ((point < world_.points.size() && world_.points[point].kind == st::StrikeKind::Bell) ? own + bell_ring : own) + answer;
    };
    for (std::size_t i = 0; i < world_.points.size(); ++i) {
        const st::StrikePoint& p = world_.points[i];
        const std::int32_t pi = static_cast<std::int32_t>(i);
        if (p.at.x < view_x0 || p.at.x > view_x1) {
            ++v.culled;   // beyond the camera's reach (the integration, engineer B)
            continue;
        }
        part_id = lab_part_id_base + pi * lab_part_slots;
        const st::Vec2 sh = shiver_of(pi);
        // a ground lamp of a combat chapter (REWORK 15.13): its cup is a prop the fight's view draws (pk_prop_ground_lamp,
        // st_play_view.h); here only its flame, its marks and its light, in the cup at the port, unswung
        const bool ground_lamp = i < ground_port_.size() && ground_port_[i] != 0u;
        if (p.kind == st::StrikeKind::Port) {
            // the lantern hangs from the shaft above the port, swings on it (A8.3) and shivers in a freeze
            const st::Vec2 jolt = (breath_style_ == LabBreathStyle::On && !ground_lamp) ? show_.point_jolt(pi) : st::Vec2{};
            const st::Vec2 pivot{p.at.x + sh.x + jolt.x, p.at.y + (ground_lamp ? 0.18f : 0.20f) + sh.y + jolt.y};
            const float a = ground_lamp ? 0.0f : swing_of(i);
            if (ground_lamp) {
                // (no lantern: the fight's view stands the ground lamp's cup here)
            } else if (kit_mesh(i) >= 0) {
                add_part(kit_part(kit_mesh(i), pivot, a));   // stage 2: the generated lantern, hung at the pivot
            } else {
                LabPart glass = shape_part(LabShape::Box, LabTint::Glass, 0.0f, 0.0f, z, 0.24f, 0.36f, 0.24f);
                hang(glass, pivot, 0.36f, a, z);
                add_part(glass);
                LabPart ring = shape_part(LabShape::Box, LabTint::Brass, 0.0f, 0.0f, z - 0.125f, 0.16f, 0.08f, 0.02f);
                hang(ring, pivot, 0.24f, a, z - 0.125f);
                add_part(ring);
            }
            if (!ground_lamp) add_polish(i, pivot, a, 0.26f, z - 0.14f);
            const std::int32_t li = p.lamp;
            if (li >= 0 && static_cast<std::size_t>(li) < world_.lamps.size() && world_.lamps[static_cast<std::size_t>(li)].takes_from_min >= 0) {
                // Unmistakable breathing target-hour glow inside & above any hour-locked unlit lantern so the player
                // immediately recognizes which colored fire it requires without guessing!
                float r = 1.0f;
                float g = 0.8f;
                float b = 0.6f;
                lab_detail::hour_colour(world_.lamps[static_cast<std::size_t>(li)].takes_from_min, r, g, b);
                const float pulse = 0.72f + 0.28f * std::sin(static_cast<float>(steps_) * lab_step_s * 3.4f + static_cast<float>(li) * 1.1f);
                const bool bIsLit = world_.lamps[static_cast<std::size_t>(li)].lit;
                if (!bIsLit) {
                    const float sa = std::sin(a);
                    const float ca = std::cos(a);
                    const st::Vec3 glass_c{pivot.x + 0.18f * sa, pivot.y - 0.18f * ca, z - 0.14f};
                    add_glow(LabGlowKind::Mark, glass_c, 0.44f * (0.92f + 0.12f * pulse), r, g, b, 9.5f * pulse);
                    add_glow(LabGlowKind::Mark, st::Vec3{p.at.x, p.at.y + 0.34f, z - 0.10f}, 0.20f, r, g, b, 15.0f * pulse);
                    if (lab_detail::light_room(v)) {
                        LabLight& L = v.lights[static_cast<std::size_t>(v.light_count)];
                        L.id = v.light_count;
                        L.pos = glass_c;
                        L.r = r;
                        L.g = g;
                        L.b = b;
                        L.candela = 3.8f * pulse;
                        L.radius = 3.2f;
                        ++v.light_count;
                    }
                } else {
                    add_glow(LabGlowKind::Mark, st::Vec3{p.at.x, p.at.y + 0.34f, z - 0.10f}, 0.15f, r, g, b, 7.5f);
                }
            }
            if (li >= 0 && static_cast<std::size_t>(li) < world_.lamps.size() && world_.lamps[static_cast<std::size_t>(li)].lit) {
                float r = 1.0f;
                float g = 0.8f;
                float b = 0.6f;
                lab_detail::hour_colour(world_.lamps[static_cast<std::size_t>(li)].hour_min, r, g, b);
                const float sa = std::sin(a);
                const float ca = std::cos(a);
                const st::Vec3 flame{pivot.x + 0.18f * sa, pivot.y - 0.18f * ca, z - 0.13f};
                const float swell = breath_style_ == LabBreathStyle::On ? show_.lamp_swell(li) : 0.0f;
                const float leap = breath_style_ == LabBreathStyle::On ? show_.point_flare(pi) * (1.0f - show_.lamp_dip(li)) : 0.0f;
                const float dip = breath_style_ == LabBreathStyle::On ? show_.lamp_dip(li) : 0.0f;
                const float breath = 0.94f + 0.06f * std::sin(static_cast<float>(steps_) * lab_step_s * 5.2f + static_cast<float>(li) * 2.3f);
                const st::Vec3 flame_up{flame.x, flame.y + 0.10f * leap, flame.z};
                // Wide vivid hour-band aura so Morning Sky-Cyan vs Sunset Amber vs Violet vs Solar Gold read instantly!
                add_glow(LabGlowKind::Flame, st::Vec3{flame_up.x, flame_up.y, flame.z + 0.01f},
                         0.88f * (1.0f + 0.9f * swell + 0.35f * leap) * (1.0f - 0.4f * dip), r, g, b,
                         12.5f * breath * (1.0f + 0.8f * swell) * (1.0f - 0.6f * dip));
                // Inner bright saturated flame body
                add_glow(LabGlowKind::Flame, flame_up, 0.32f * (1.0f + 1.2f * swell + 0.5f * leap) * (1.0f - 0.45f * dip), r, g, b,
                         st::min_of(17.5f * (1.0f + 1.0f * swell + 0.8f * leap), 26.0f) * (1.0f - 0.7f * dip));
                // Luminous core tinted by its hour band (keeps jewel hue instead of washing white/yellow)
                add_glow(LabGlowKind::Flame, st::Vec3{flame_up.x, flame_up.y, flame.z - 0.01f},
                         0.10f * (1.0f + 0.6f * swell + 0.8f * leap) * (1.0f - 0.45f * dip),
                         st::lerp(1.0f, r, 0.50f), st::lerp(1.0f, g, 0.50f), st::lerp(1.0f, b, 0.50f),
                         16.0f * (1.0f - 0.7f * dip));
                if (leap > 0.01f) {
                    add_glow(LabGlowKind::Ribbon, st::Vec3{pivot.x + 0.18f * sa, pivot.y - 0.18f * ca, z - 0.15f}, 0.16f + 0.10f * leap, st::lerp(1.0f, r, 0.85f),
                             st::lerp(1.0f, g, 0.85f), st::lerp(1.0f, b, 0.85f), 4.5f * leap * show_glow_gain);
                }
                if (lab_detail::light_room(v)) {
                    LabLight& L = v.lights[static_cast<std::size_t>(v.light_count)];
                    L.id = v.light_count;
                    L.pos = flame;
                    L.r = r;
                    L.g = g;
                    L.b = b;
                    L.candela = 11.5f * breath * (1.0f + 1.2f * swell);
                    L.radius = 8.0f;
                    ++v.light_count;
                }
            }
        } else if (p.kind == st::StrikeKind::Bell) {
            const st::Vec2 jolt = breath_style_ == LabBreathStyle::On ? show_.point_jolt(pi) : st::Vec2{};
            const st::Vec2 pivot{p.at.x + sh.x + jolt.x, p.at.y + 0.28f + sh.y + jolt.y};
            if (kit_mesh(i) >= 0) {
                add_part(kit_part(kit_mesh(i), pivot, swing_of(i)));   // stage 2: the generated bell
            } else {
                LabPart bell = shape_part(LabShape::Cylinder, LabTint::Brass, 0.0f, 0.0f, z, 0.30f, 0.40f, 0.30f);
                hang(bell, pivot, 0.46f, swing_of(i), z);
                add_part(bell);
            }
            add_polish(i, pivot, swing_of(i), 0.30f, z - 0.155f);
            // pass N: struck, its mouth shows: a warm light inside the rim as it swings out
            const float ring = breath_style_ == LabBreathStyle::On ? show_.point_flare(pi) : 0.0f;
            if (ring > 0.01f) {
                const float a = swing_of(i);
                const st::Vec3 mouth{pivot.x + 0.44f * std::sin(a), pivot.y - 0.44f * std::cos(a), z - 0.16f};
                add_glow(LabGlowKind::Ribbon, mouth, 0.22f + 0.22f * ring, 1.0f, 0.86f, 0.55f, 7.0f * ring);
            }
        } else if (p.kind == st::StrikeKind::Sign) {
            const st::Vec2 jolt = breath_style_ == LabBreathStyle::On ? show_.point_jolt(pi) : st::Vec2{};
            const st::Vec2 pivot{p.at.x + sh.x + jolt.x, -0.46f + 2.6f + sh.y + jolt.y};
            const float drop = pivot.y - p.at.y + 0.17f;
            if (kit_mesh(i) >= 0) {
                add_part(kit_part(kit_mesh(i), pivot, swing_of(i)));   // stage 2: the generated board on its chains
            } else {
                LabPart rods = shape_part(LabShape::Box, LabTint::Chalk, 0.0f, 0.0f, z, 0.30f, drop - 0.34f, 0.02f);
                hang(rods, pivot, drop - 0.34f, swing_of(i), z);
                // rods hang from the pivot: their base is drop - 0.34 below it
                add_part(rods);
                LabPart plate = shape_part(LabShape::Box, LabTint::Chalk, 0.0f, 0.0f, z, 0.52f, 0.34f, 0.04f);
                hang(plate, pivot, drop, swing_of(i), z);
                add_part(plate);
                LabPart edge = shape_part(LabShape::Box, LabTint::Brass, 0.0f, 0.0f, z - 0.025f, 0.52f, 0.04f, 0.01f);
                hang(edge, pivot, drop - 0.30f, swing_of(i), z - 0.025f);
                add_part(edge);
            }
            add_polish(i, pivot, swing_of(i), drop - 0.11f, z - 0.03f);
        }
        // A9.3 the glint on entering reach; the soft glint of a plant point ahead; 6.5 the flash
        const st::Vec3 at{p.at.x + sh.x, p.at.y + sh.y, z - 0.16f};
        if (i < strike_.glint_left.size() && strike_.glint_left[i] > 0) {
            add_glow(LabGlowKind::Glint, at, 0.16f, 1.0f, 0.93f, 0.75f, 3.0f);
        } else if (i < strike_.soft_glint.size() && strike_.soft_glint[i] != 0u) {
            add_glow(LabGlowKind::SoftGlint, at, 0.12f, 1.0f, 0.93f, 0.75f, 0.8f);
        }
        if (i < flash_left_.size() && flash_left_[i] > 0) {
            if (breath_style_ == LabBreathStyle::On) {
                // (pass O round 2, the director: the contact's flash must not be a white ball that hides the thing struck:
                // small, in the flame's warm colour, at a level that keeps its hue)
                add_glow(LabGlowKind::Flash, at, 0.13f, 1.0f, 0.66f, 0.34f, 3.0f);
            } else {
                add_glow(LabGlowKind::Flash, at, 0.18f, 1.0f, 0.95f, 0.85f, 10.0f);
            }
        }
        if (p.kind == st::StrikeKind::Iron && breath_style_ == LabBreathStyle::On) {
            // pass N: struck iron flashes (a bollard's brass cap, a post's bar, bracket or crown)
            const float cap = show_.point_flare(pi);
            // (pass O round 3: the contact's burst is the flash now; the cap's own light smaller, so no ball stays after it)
            if (cap > 0.01f) add_glow(LabGlowKind::Ribbon, st::Vec3{at.x, at.y + 0.02f, at.z - 0.02f}, 0.14f + 0.12f * cap, 1.0f, 0.90f, 0.62f, 8.0f * cap);
        }
    }
    // stage 2: the generated posts and bollards (their stand-ins are statics); a struck one answers: a post's column
    // rings a few millimetres at its top (turned about its foot), a bollard jolts (iron_answer, the answer's length)
    const std::int32_t after_points = lab_part_id_base + static_cast<std::int32_t>(world_.points.size()) * lab_part_slots;
    for (std::size_t k = 0; k < kit_post_.size(); ++k) {
        part_id = after_points + static_cast<std::int32_t>(k);
        if (kit_post_pos_[k].x < view_x0 || kit_post_pos_[k].x > view_x1) {
            ++v.culled;
            continue;
        }
        st::Vec2 ans;
        if (breath_style_ == LabBreathStyle::On) {
            for (std::size_t q = 0; q < kit_answer_of_point_.size(); ++q) {
                if (kit_answer_of_point_[q] == kit_post_[k]) ans = ans + show_.iron_answer(static_cast<std::int32_t>(q));
            }
        }
        const st::Vec3 foot = kit_post_pos_[k];
        LabPart m = shape_part(LabShape::Box, LabTint::Iron, foot.x, foot.y, foot.z, 1.0f, 1.0f, 1.0f);
        m.kit = kit_post_[k];
        if (kit_post_is_bollard_[k] != 0u) {
            m.base = st::Vec3{foot.x + lab_kit_jolt_m * ans.x, foot.y + 0.2f * lab_kit_jolt_m * ans.y, foot.z};
            m.roll_deg = -(0.5f * lab_kit_jolt_m * ans.x / 0.6f) / lab_detail::deg;
        } else {
            m.roll_deg = -(lab_kit_ring_m * ans.x / 2.6f) / lab_detail::deg;   // its top moves lab_kit_ring_m
        }
        add_part(m);
    }
    // the pigeon (a body and a head; it hops when the pole is gathered near it)
    part_id = after_points + static_cast<std::int32_t>(kit_post_.size());
    if (!world_.living.empty()) {
        const st::StrikeLiving& L = world_.living[0];
        const float hop = pigeon_flinch_ > 0 ? 0.12f * std::sin(static_cast<float>(pigeon_flinch_) * 3.14159265f / 30.0f) : 0.0f;
        const float y0 = L.at.y - L.radius + hop;
        add_part(shape_part(LabShape::Sphere, LabTint::Pigeon, L.at.x, y0, -0.25f, 0.22f, 0.15f, 0.13f));
        add_part(shape_part(LabShape::Sphere, LabTint::Pigeon, L.at.x + 0.10f * pigeon_dir_, y0 + 0.12f, -0.25f, 0.08f, 0.08f, 0.08f));
    }
    // the pole's flame at its tip (lit pole); unmistakable vivid hour color on Lale's staff lantern!
    if (strike_.pole.lit) {
        float r = 1.0f;
        float g = 0.8f;
        float b = 0.6f;
        lab_detail::hour_colour(strike_.pole.hour_min, r, g, b);
        if (breath_style_ == LabBreathStyle::On) {
            add_glow(LabGlowKind::PoleFlame, st::Vec3{pole_tip_.x, pole_tip_.y + 0.06f, -0.2f}, 0.36f, r, g, b, 8.8f);
            add_glow(LabGlowKind::PoleFlame, st::Vec3{pole_tip_.x, pole_tip_.y + 0.05f, -0.205f}, 0.12f,
                     st::lerp(1.0f, r, 0.45f), st::lerp(1.0f, g, 0.45f), st::lerp(1.0f, b, 0.45f), 14.0f);
            if (lab_detail::light_room(v)) {
                LabLight& L = v.lights[static_cast<std::size_t>(v.light_count)];
                L.id = v.light_count;
                L.pos = st::Vec3{pole_tip_.x, pole_tip_.y + 0.05f, -0.25f};
                L.r = r;
                L.g = g;
                L.b = b;
                L.candela = 5.5f;
                L.radius = 1.45f; // < 1.5 keeps Id=5185 so SyncStaffTip locks it directly into the 3D brass lantern!
                ++v.light_count;
            }
        } else {
            add_glow(LabGlowKind::PoleFlame, st::Vec3{pole_tip_.x, pole_tip_.y + 0.06f, -0.2f}, 0.24f, r, g, b, 10.0f);
        }
    }
    // Pass M-2: the breath's layer (st_breath_show.h): the ember ribbon's motes, each in the hour of the flame that
    // shed it (a capped pole: a faint grey trail, no glow), its sparks, a perfect vault's burst; the answer's pigeons
    if (breath_style_ == LabBreathStyle::On) {
        // pass N (first: they must never be the glows that do not fit): each hit's ring, flash and a bollard's dust
        // (drawn as the breath's own light, kind Ribbon: the 6.5 flash keeps its kind and its two frames)
        for (std::int32_t h = 0; h < show_max_hits; ++h) {
            for (std::int32_t j = 0; j < show_hit_glows; ++j) {
                const ShowMote m = show_.hit_glow(h, j);
                if (m.intensity > 0.0f) add_glow(m.dust ? LabGlowKind::Dust : LabGlowKind::Ribbon, m.pos, m.size, m.r, m.g, m.b, m.intensity);
            }
        }
        for (std::int32_t i = 0; i < show_.mote_count(); ++i) {
            const ShowMote& m = show_.mote(i);
            if (m.intensity > 0.0f) add_glow(LabGlowKind::Ribbon, m.pos, m.size, m.r, m.g, m.b, m.intensity);
        }
        for (std::int32_t i = 0; i < show_.spark_count(); ++i) {
            const ShowMote m = show_.spark(i);
            const ShowMote t = show_.spark_tail(i);
            if (m.intensity > 0.0f && t.intensity > 0.0f) {
                // stage 2 (PC round O: "a spark is two discs"): head and tail as ONE long thin quad along its velocity,
                // from the tail's far edge to the head's, in the head's colour and level
                const float dx = m.pos.x - t.pos.x;
                const float dy = m.pos.y - t.pos.y;
                const float len = std::sqrt(dx * dx + dy * dy);
                const st::Vec3 mid{0.5f * (m.pos.x + t.pos.x), 0.5f * (m.pos.y + t.pos.y), m.pos.z};
                const std::int32_t before = v.glow_count;
                add_glow(LabGlowKind::Ribbon, mid, len + 0.5f * (m.size + t.size), m.r, m.g, m.b, m.intensity, 0.5f * m.size);
                if (v.glow_count > before) {
                    const float ang = st::det_atan2_deg(dy, dx);
                    // (a streak lying exactly along +x is still a streak: never exactly 0, the square's mark)
                    v.glows[static_cast<std::size_t>(before)].angle_deg = ang != 0.0f ? ang : 1.0e-3f;
                }
                continue;
            }
            if (m.intensity > 0.0f) add_glow(LabGlowKind::Ribbon, m.pos, m.size, m.r, m.g, m.b, m.intensity);
            if (t.intensity > 0.0f) add_glow(LabGlowKind::Ribbon, t.pos, t.size, t.r, t.g, t.b, t.intensity);
        }
        for (std::int32_t j = 0; j < show_streak; ++j) {
            const ShowMote m = show_.streak(j);
            if (m.intensity > 0.0f) add_glow(LabGlowKind::Ribbon, m.pos, m.size, m.r, m.g, m.b, m.intensity);
        }
        // pass O: the weapon's trail (the strike's arc, gone in a tenth of a second) and the landing's wave along the lane
        for (std::int32_t j = 0; j < show_trail * show_trail_sub; ++j) {
            const ShowMote m = show_.trail(j);
            if (m.intensity > 0.0f) add_glow(LabGlowKind::Ribbon, m.pos, m.size, m.r, m.g, m.b, m.intensity);
        }
        for (std::int32_t j = 0; j < show_tongue; ++j) {
            const ShowMote m = show_.tongue(j);
            if (m.intensity > 0.0f) add_glow(LabGlowKind::Ribbon, m.pos, m.size, m.r, m.g, m.b, m.intensity);
        }
        for (std::int32_t j = 0; j < 2 * show_wave; ++j) {
            const ShowMote m = show_.wave(j);
            if (m.intensity > 0.0f) add_glow(LabGlowKind::Ribbon, m.pos, m.size, m.r, m.g, m.b, m.intensity, m.height);
        }
        {
            // round 2 (the engine: "a solid dome round her"): the exhale is light on the stone: low glows that hug
            // the lane either side of her feet and a short warm point light
            const ShowMote m = show_.exhale_glow();
            if (m.intensity > 0.0f) {
                // (pass O, the engine: "a row of five separate blobs": a line of light on the lane, long low glows that
                // overlap by more than half)
                for (std::int32_t j = -2; j <= 2; ++j) {
                    const float off = 0.25f * static_cast<float>(j) * (0.6f + m.size);
                    const float fall = 1.0f - 0.22f * static_cast<float>(j < 0 ? -j : j);
                    add_glow(LabGlowKind::Ribbon, st::Vec3{m.pos.x + off, m.pos.y - 0.06f, m.pos.z}, 0.30f + 0.40f * m.size, m.r, m.g, m.b,
                             0.30f * m.intensity * fall, 0.06f);
                }
                if (lab_detail::light_room(v)) {
                    LabLight& L = v.lights[static_cast<std::size_t>(v.light_count)];
                    L.id = v.light_count;
                    L.pos = st::Vec3{m.pos.x, m.pos.y + 0.25f, m.pos.z};
                    L.r = m.r;
                    L.g = m.g;
                    L.b = m.b;
                    L.candela = 1.6f * m.intensity;
                    L.radius = 3.0f;
                    ++v.light_count;
                }
            }
        }
        for (std::int32_t i = 0; i < show_max_birds; ++i) {
            const ShowBird& bd = show_.bird(i);
            part_id = after_points + static_cast<std::int32_t>(kit_post_.size()) + 2 + 3 * i;
            if (!bd.on) continue;
            const float flap = std::sin(bd.wing);
            add_part(shape_part(LabShape::Sphere, LabTint::Pigeon, bd.pos.x, bd.pos.y - 0.06f, bd.pos.z, 0.22f, 0.12f, 0.12f));
            // round 2 (the engine: "grey leaves"): a body and two wings that beat, the far one a little behind the near
            for (std::int32_t w = 0; w < 2; ++w) {
                const float side = w == 0 ? 1.0f : -1.0f;
                const float fl = w == 0 ? flap : std::sin(bd.wing - 0.5f);
                LabPart wing = shape_part(LabShape::Box, LabTint::Pigeon, 0.0f, 0.0f, bd.pos.z - 0.02f * side, 0.05f, 0.26f, 0.10f);
                wing.base = st::Vec3{bd.pos.x - bd.dir * 0.02f, bd.pos.y - 0.02f, bd.pos.z - 0.02f * side};
                wing.roll_deg = side * (-bd.dir * (35.0f + 60.0f * fl)) + (w == 0 ? 0.0f : bd.dir * 180.0f);
                add_part(wing);
            }
        }
    }
    if (dj_burst_steps_ > 0) {
        const float u = 1.0f - static_cast<float>(dj_burst_steps_) / 36.0f;
        const float fade = (1.0f - u) * (1.0f - u);
        const float spread = 0.22f + 0.72f * std::sqrt(st::clamp01(u));
        // Wide luminous golden wind burst under her boots on mid-air double jump
        for (std::int32_t j = -3; j <= 3; ++j) {
            const float ox = static_cast<float>(j) * spread * 0.34f;
            const float oy = 0.06f - 0.12f * u - 0.022f * static_cast<float>(j * j);
            add_glow(LabGlowKind::Ribbon, st::Vec3{dj_burst_pos_.x + ox, dj_burst_pos_.y + oy, strip_.collision.plane_z - 0.20f},
                     0.34f + 0.26f * u, 1.0f, 0.92f, 0.70f, 7.5f * fade, 0.075f);
        }
    }

    // ---- Living Progressive Walk Illumination ("ilerledikce aydinlanan, geri dondukce kararan") ----
    // Works on BOTH flat walkways AND gentle sloped ramps/stairs! Walkable curb glow stones & golden
    // sparks bloom warmly as Lale advances forward (+X) and gently dim back into twilight when retreating (-X).
    {
        const float t_sec = static_cast<float>(steps_) * lab_step_s;
        const float cam_x = camera_.target.x;
        float pr = 1.00f, pg = 0.80f, pb = 0.44f;
        if (strike_.pole.lit) {
            float fr = 1.0f, fg = 0.8f, fb = 0.5f;
            lab_detail::hour_colour(strike_.pole.hour_min, fr, fg, fb);
            pr = st::lerp(pr, fr, 0.55f);
            pg = st::lerp(pg, fg, 0.55f);
            pb = st::lerp(pb, fb, 0.55f);
        }
        const float spacing = 2.6f;
        for (const st::CollisionSegment& seg : strip_.collision.segments) {
            if (seg.kind != st::SegmentKind::Ground || !seg.safe) continue;
            const float x0 = st::min_of(seg.a.x, seg.b.x);
            const float x1 = st::max_of(seg.a.x, seg.b.x);
            if (x1 - x0 < 0.9f || x1 < cam_x - 16.0f || x0 > cam_x + 16.0f) continue;
            const float y_at_x0 = (seg.a.x <= seg.b.x) ? seg.a.y : seg.b.y;
            const float y_at_x1 = (seg.a.x <= seg.b.x) ? seg.b.y : seg.a.y;
            const float start_x = std::ceil((x0 + 0.45f) / spacing) * spacing;
            for (float gx = start_x; gx <= x1 - 0.45f; gx += spacing) {
                if (gx < cam_x - 15.0f || gx > cam_x + 15.0f) continue;
                const float u_seg = st::clamp01((gx - x0) / st::max_of(x1 - x0, 0.01f));
                const float fy = st::lerp(y_at_x0, y_at_x1, u_seg);
                const float behind = (body_.pos.x + 1.5f) - gx;
                const float wake = st::smoothstep(-2.6f, 1.5f, behind);
                const float near_her = 1.0f - st::clamp01(std::fabs(gx - body_.pos.x) / 6.8f);
                const float ripple = 0.85f + 0.15f * std::sin(t_sec * 2.5f - gx * 0.52f);
                const float lvl = wake * (0.42f + 0.58f * near_her) * ripple;
                if (lvl > 0.03f) {
                    add_glow(LabGlowKind::Ribbon, st::Vec3{gx, fy + 0.035f, strip_.collision.plane_z - 0.36f},
                             0.46f + 0.34f * near_her, pr, pg, pb, 5.8f * lvl, 0.06f);
                    if (near_her > 0.22f) {
                        const float float_y = 0.20f + 0.28f * (0.5f + 0.5f * std::sin(t_sec * 2.9f + gx * 1.7f));
                        add_glow(LabGlowKind::Ribbon, st::Vec3{gx + 0.14f * std::cos(t_sec * 1.7f + gx), fy + float_y, strip_.collision.plane_z - 0.38f},
                                 0.095f, st::lerp(1.0f, pr, 0.45f), st::lerp(1.0f, pg, 0.45f), st::lerp(1.0f, pb, 0.45f),
                                 9.2f * near_her * wake);
                    }
                }
            }
        }
    }

    // ---- Ambient Studio-Ghibli Floating Sun-Motes / Fireflies & Soft Aerial Depth Veil ----
    {
        const float t_sec = static_cast<float>(steps_) * lab_step_s;
        const float cam_x = camera_.target.x;
        const float cam_y = camera_.target.y;
        // 16 gently drifting storybook fireflies/pollen motes across the visible corridor
        const float cell = 1.75f;
        const std::int32_t c0 = static_cast<std::int32_t>(std::floor((cam_x - 13.0f) / cell));
        const std::int32_t c1 = static_cast<std::int32_t>(std::ceil((cam_x + 13.0f) / cell));
        for (std::int32_t c = c0; c <= c1; ++c) {
            const float h1 = std::fmod(std::fabs(std::sin(static_cast<float>(c) * 12.9898f) * 43758.5453f), 1.0f);
            const float h2 = std::fmod(std::fabs(std::sin(static_cast<float>(c) * 78.233f) * 24634.6345f), 1.0f);
            const float mx = static_cast<float>(c) * cell + h1 * cell + 0.42f * std::sin(t_sec * (0.65f + 0.45f * h2) + h1 * 6.283f);
            const float my = cam_y - 1.2f + 4.4f * h2 + 0.35f * std::cos(t_sec * (0.55f + 0.35f * h1) + h2 * 6.283f);
            const float mz = strip_.collision.plane_z + (h1 < 0.45f ? -0.45f : 1.45f);
            const float twinkle = 0.45f + 0.55f * std::sin(t_sec * (1.8f + 1.4f * h1) + static_cast<float>(c) * 2.1f);
            // Warm golden fireflies with subtle hue lift from active staff fire
            float mr = 1.00f, mg = 0.86f, mb = 0.52f;
            if (strike_.pole.lit) {
                float fr = 1.0f, fg = 0.8f, fb = 0.5f;
                lab_detail::hour_colour(strike_.pole.hour_min, fr, fg, fb);
                mr = st::lerp(mr, fr, 0.35f);
                mg = st::lerp(mg, fg, 0.35f);
                mb = st::lerp(mb, fb, 0.35f);
            }
            add_glow(LabGlowKind::Ribbon, st::Vec3{mx, my, mz}, 0.085f + 0.055f * h2, mr, mg, mb, 7.2f * twinkle);
        }
    }

    // ---- Crystal-Clear Continuous Misty Chasms & Ledge Drop-Off Markers ----
    {
        const float t_sec = static_cast<float>(steps_) * lab_step_s;
        const float cam_x = camera_.target.x;
        for (const st::CollisionBox& vb : strip_.collision.voids) {
            const float mid_x = 0.5f * (vb.lo.x + vb.hi.x);
            const float span = vb.hi.x - vb.lo.x;
            if (span < 0.5f || std::fabs(mid_x - cam_x) > 22.0f) continue;
            float left_y = -0.46f;
            float right_y = -0.46f;
            for (const st::CollisionSegment& seg : strip_.collision.segments) {
                if (seg.kind != st::SegmentKind::Ground || !seg.safe) continue;
                const float sx0 = st::min_of(seg.a.x, seg.b.x);
                const float sx1 = st::max_of(seg.a.x, seg.b.x);
                const float sy0 = (seg.a.x <= seg.b.x) ? seg.a.y : seg.b.y;
                const float sy1 = (seg.a.x <= seg.b.x) ? seg.b.y : seg.a.y;
                if (std::fabs(sx1 - vb.lo.x) < 0.35f) left_y = sy1;
                if (std::fabs(sx0 - vb.hi.x) < 0.35f) right_y = sy0;
            }
            const float edge_pulse = 0.80f + 0.20f * std::sin(t_sec * 2.8f + mid_x);
            // Warm coral-gold edge-lip kerb lanterns on BOTH sides so jump takeoff & landing lips read effortlessly!
            add_glow(LabGlowKind::Mark, st::Vec3{vb.lo.x - 0.16f, left_y + 0.04f, strip_.collision.plane_z - 0.46f},
                     0.34f, 1.0f, 0.62f, 0.28f, 9.5f * edge_pulse, 0.075f);
            add_glow(LabGlowKind::Mark, st::Vec3{vb.hi.x + 0.16f, right_y + 0.04f, strip_.collision.plane_z - 0.46f},
                     0.34f, 1.0f, 0.62f, 0.28f, 9.5f * edge_pulse, 0.075f);
            // Continuous overlapping dreamy mist veil (5 lush wide curtains dissolving smoothly from warm rim to cool abyss!)
            const float top_edge = st::min_of(left_y, right_y);
            for (std::int32_t layer = 0; layer < 5; ++layer) {
                const float frac = static_cast<float>(layer) / 4.0f;
                const float ly = top_edge - 0.45f - 0.48f * static_cast<float>(layer);
                const float drift = 0.24f * std::sin(t_sec * (0.75f + 0.25f * static_cast<float>(layer)) + mid_x +
                                                     static_cast<float>(layer) * 1.4f);
                const float mr = st::lerp(0.62f, 0.26f, frac);
                const float mg = st::lerp(0.76f, 0.64f, frac);
                const float mb = st::lerp(0.95f, 1.00f, frac);
                add_glow(LabGlowKind::Dust, st::Vec3{mid_x + drift, ly, strip_.collision.plane_z - 0.08f},
                         span * (1.28f + 0.12f * frac), mr, mg, mb, 5.4f - 0.5f * frac, 1.05f);
            }
            // Softly rising sunlit mist wisps climbing out of the chasm
            for (std::int32_t w = 0; w < 3; ++w) {
                const float phase = std::fmod(t_sec * 0.34f + static_cast<float>(w) * 0.333f + mid_x * 0.17f, 1.0f);
                const float wx = vb.lo.x + span * (0.20f + 0.30f * static_cast<float>(w)) + 0.18f * std::sin(phase * 6.283f);
                const float wy = top_edge - 1.9f + phase * 1.75f;
                const float fade = std::sin(phase * 3.14159f);
                add_glow(LabGlowKind::Dust, st::Vec3{wx, wy, strip_.collision.plane_z - 0.22f},
                         0.85f + 0.35f * phase, 0.52f, 0.80f, 1.0f, 5.8f * fade, 0.58f);
            }
            // Cool abyss uplight illuminating BOTH curved stone cliff faces from below for unmistakable 3D chasm depth!
            if (lab_detail::light_room(v)) {
                LabLight& L = v.lights[static_cast<std::size_t>(v.light_count)];
                L.id = v.light_count;
                L.pos = st::Vec3{mid_x, top_edge - 1.35f, strip_.collision.plane_z - 0.40f};
                L.r = 0.28f;
                L.g = 0.68f;
                L.b = 1.00f;
                L.candela = 7.2f;
                L.radius = span + 3.0f;
                ++v.light_count;
            }
        }
    }

    // ---- Radiant East Chapter Portal Gate (blooms once all chapter lamps are lit!) ----
    if (goal_.stage == GoalStage::Done) {
        const float t_sec = static_cast<float>(steps_) * lab_step_s;
        // the east gate: the chapter's data (lab.strip.gate) or the rightmost low safe floor of its street, with no x
        // limit (the integration: the old x < 160 m search went; chapters are 150 - 180 m long)
        st::Vec2 gate{101.8f, 0.15f};
        if (!gate_point(gate)) {
            gate = st::Vec2{101.8f, 0.15f};
        }
        const float portal_x = gate.x;
        const float portal_y = gate.y;
        const float pulse = 0.85f + 0.15f * std::sin(t_sec * 4.2f);
        add_glow(LabGlowKind::Ribbon, st::Vec3{portal_x, portal_y + 1.35f, strip_.collision.plane_z - 0.15f},
                 0.95f, 1.0f, 0.84f, 0.35f, 12.0f * pulse, 2.5f);
        add_glow(LabGlowKind::Ribbon, st::Vec3{portal_x, portal_y + 1.35f, strip_.collision.plane_z - 0.18f},
                 0.42f, 0.50f, 0.94f, 1.0f, 14.0f * pulse, 2.2f);
        if (lab_detail::light_room(v)) {
            LabLight& L = v.lights[static_cast<std::size_t>(v.light_count)];
            L.id = v.light_count;
            L.pos = st::Vec3{portal_x, portal_y + 1.4f, strip_.collision.plane_z - 0.45f};
            L.r = 1.0f;
            L.g = 0.86f;
            L.b = 0.45f;
            L.candela = 14.0f * pulse;
            L.radius = 7.5f;
            ++v.light_count;
        }
    }

    add_dust_glows(v);   // J4: after zone 2's light (its glows keep their ids)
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
    // the rework's presets (feel.json: run-up 0.04 / 0.065 s; the same 2.4 m jump with its apex on step 32 / 36 / 40)
    s += runup_choice_ == 1 ? "run-up 1 (0.04 s)" : (runup_choice_ == 2 ? "run-up 2 (0.065 s)" : "run-up -");
    s += " \xC2\xB7 ";
    s += length_choice_ == 3 ? "length 3 (apex step 32)"
                             : (length_choice_ == 4 ? "length 4 (apex step 36)" : (length_choice_ == 5 ? "length 5 (apex step 40)" : "length -"));
    s += "  [" + (preset_.empty() ? std::string("-") : preset_) + "]";
    state.push_back(s);
    s = "kamera / camera ";
    put_fixed(s, camera_.distance, 0);
    s += " m (tek geni\xC5\x9F kamera)   pelvis drop ";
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
    s += " + ";
    put_i(s, measures_.reach_falls);
    s += "  void ";
    put_i(s, measures_.void_cuts);
    s += "  mantle ";
    put_i(s, measures_.mantles);
    state.push_back(s);
    if (events_dropped_ > 0) {
        state.push_back("(body events dropped this frame: " + st::fmt_int(events_dropped_) + ")");
    }
    if (strike_on_) {
        const st::StrikeState& ss = strike_;
        s = "s\xC4\xB1r\xC4\xB1k / pole ";
        s += std::string(st::strike_phase_name(ss.phase));
        s += " ";
        put_i(s, ss.phase_steps);
        s += ss.pole.lit ? "  alev / flame " : "  kapal\xC4\xB1 / capped";
        if (ss.pole.lit) {
            put_i(s, ss.pole.hour_min / 60);
            s += ":";
            if (ss.pole.hour_min % 60 < 10) s += "0";
            put_i(s, ss.pole.hour_min % 60);
        }
        if (ss.latched >= 0 && static_cast<std::size_t>(ss.latched) < world_.points.size()) {
            s += "  latched " + world_.points[static_cast<std::size_t>(ss.latched)].id;
        }
        if (ss.cap_holding) {
            s += "  cap held ";
            put_i(s, ss.cap_hold_steps);
        }
        state.push_back(s);
        // pass M: the breath for whoever tunes it (A7.10: never on the game's screen)
        s = "nefes / breath ";
        s += breath_.alive ? "on" : "-";
        s += "  links ";
        put_i(s, breath_.links);
        s += "  run cap +";
        lab_detail::put_fixed(s, breath_.cap_bonus, 3);
        s += "  ribbon ";
        lab_detail::put_fixed(s, breath_.ribbon, 2);
        s += " m";
        if (ss.phase == st::StrikePhase::Vault) s += ss.vault_jump >= 0 ? "  vault: jump held" : "  vault";
        state.push_back(s);
        s = "donma / hit-stop ";
        s += fb_out_.frozen ? "FROZEN" : "-";
        s += "  ";
        put_i(s, st::feedback_frozen_in_window(fb_, 120));
        s += "/120 (A8.4 <= 16)  [";
        s += std::string(st::hitstop_setting_name(fb_options_.hitstop));
        s += "]   motor L ";
        put_fixed(s, rumble_.low, 2);
        s += " H ";
        put_fixed(s, rumble_.high, 2);
        state.push_back(s);
        const LabMeasures& m = measures_;
        s = "vurdu / contacts ";
        std::int32_t contacts = 0;
        for (std::int32_t c : m.contacts) contacts += c;
        put_i(s, contacts);
        s += "  bo\xC5\x9F / whiffs ";
        put_i(s, m.whiffs);
        s += "  \xC3\xA7" "akma / plants ";
        put_i(s, m.plant_resolves);
        s += " (perfect ";
        put_i(s, m.plants_perfect);
        s += ")  kar\xC4\xB1\xC5\x9F\xC4\xB1k / confused ";
        put_i(s, m.confusions_plant_for_sweep + m.confusions_sweep_for_plant);
        s += "  gather ";
        put_i(s, m.check_swings);
        state.push_back(s);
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
// ---- R5: the stick at a press (the confusion measure) ----
// Deterministic angles (st::det_atan2_deg: + - x / and floor only) and a correctly rounded sqrt, so a record
// made on another compiler stores the same bits for the same stick.
float lab_stick_angle_deg(float x, float y) {
    if (!std::isfinite(x) || !std::isfinite(y)) return 0.0f;
    return st::det_atan2_deg(y, x);
}

float lab_stick_magnitude(float x, float y) {
    if (!std::isfinite(x) || !std::isfinite(y)) return 0.0f;
    return std::sqrt(x * x + y * y);
}

float lab_stick_from_down_deg(float x, float y) {
    if (!std::isfinite(x) || !std::isfinite(y)) return 0.0f;
    return st::det_atan2_deg(std::fabs(x), -y);   // 0 straight down .. 180 straight up, either side
}

float lab_plant_cone_edge_deg() {
    return st::det_atan2_deg(0.7f, 1.0f);   // ACTION 2.2: |x| <= 0.7 |y| (st::stick_in_down_cone)
}

bool lab_stick_near_cone_edge(float x, float y) {
    if (!(lab_stick_magnitude(x, y) >= stick_deadzone)) return false;
    return std::fabs(lab_stick_from_down_deg(x, y) - lab_plant_cone_edge_deg()) <= lab_cone_edge_margin_deg;
}

FeelStickPress stick_press(std::uint32_t step, float x, float y) {
    FeelStickPress p;
    p.step = step;
    p.x = std::isfinite(x) ? x : 0.0f;
    p.y = std::isfinite(y) ? y : 0.0f;
    p.angle_deg = lab_stick_angle_deg(p.x, p.y);
    p.magnitude = lab_stick_magnitude(p.x, p.y);
    return p;
}

StickEdgeCount count_stick_edge(const std::vector<FeelStickPress>& sticks) {
    StickEdgeCount c;
    for (const FeelStickPress& p : sticks) {
        ++c.presses;
        if (!(lab_stick_magnitude(p.x, p.y) >= stick_deadzone)) continue;
        ++c.deflected;
        if (!lab_stick_near_cone_edge(p.x, p.y)) continue;
        ++c.near_edge;
        if (st::stick_in_down_cone(p.x, p.y)) {
            ++c.near_inside;
        } else {
            ++c.near_outside;
        }
    }
    return c;
}

// Ruling 1 (2026-12-01): the st::FeelBody keys lab_digest folds in full, in this order - the body as it stood after the
// rework's movement pass. FROZEN: never edit, reorder or shorten this list; a body field added later is folded only
// while it differs from its compiled default (lab_digest), so it moves no old record's digest.
constexpr std::string_view lab_digest_body_keys[] = {
    "box_width", "box_height", "walk_speed", "run_speed", "walk_stick_below", "run_accel_time", "stop_steps", "stop_skid",
    "turn_accel_bonus", "turn_skid_steps", "turn_skid_min_speed", "step_up", "max_floor_slope_tan",
    "run_cap_link_bonus_early", "run_cap_link_bonus_late", "run_cap_bonus_max", "jump_apex_run", "jump_apex_steps",
    "jump_apex_stand", "standstill_assist_speed", "standstill_stick_min", "fall_gravity", "terminal_speed",
    "min_jump_apex", "release_min_steps", "hang_gravity_mult", "hang_speed", "air_control", "air_min_cap",
    "max_air_jumps", "double_jump_apex", "momentum_store_steps", "jump_near_ground", "coyote_steps",
    "coyote_gravity_steps", "coyote_gravity_mult", "jump_buffer_steps", "strike_buffer_steps", "corner_correction",
    "ceiling_grace_steps", "ledge_pop", "mantle_reach_below", "mantle_reach_side", "mantle_stick_min", "mantle_steps",
    "mantle_cancel_steps", "hard_landing_speed", "hard_landing_drop", "light_recovery_steps", "hard_recovery_steps",
    "roll_min_ground_speed", "roll_stick_min", "roll_steps", "roll_cancel_steps", "roll_speed_keep", "pelvis_drop_min",
    "pelvis_drop_max", "held_down_steps", "void_cut_steps", "void_drop_depth", "safe_foothold_steps", "foothold_setback",
    "footstep_walk_stride", "footstep_run_stride", "dash_steps", "dash_speed", "dash_cooldown_steps", "max_air_dashes",
    "dash_buffer_steps",
};
constexpr std::size_t lab_digest_body_key_total = sizeof(lab_digest_body_keys) / sizeof(lab_digest_body_keys[0]);

std::size_t lab_digest_body_key_count() { return lab_digest_body_key_total; }

std::string_view lab_digest_body_key(std::size_t i) {
    return i < lab_digest_body_key_total ? lab_digest_body_keys[i] : std::string_view();
}

std::string_view lab_buttons_order() { return lab_detail::buttons_order(); }

namespace lab_detail {

// The index of a FeelBody field by its key (-1: none: a frozen key the table no longer has folds 0).
std::int32_t body_field_index(std::string_view key) {
    for (std::size_t i = 0; i < st::feel_body_field_count(); ++i) {
        if (st::feel_body_field(i).key == key) return static_cast<std::int32_t>(i);
    }
    return -1;
}

// Whether key is one of the first `frozen` keys of the frozen list.
bool frozen_body_key(std::string_view key, std::size_t frozen) {
    for (std::size_t k = 0; k < frozen && k < lab_digest_body_key_total; ++k) {
        if (lab_digest_body_keys[k] == key) return true;
    }
    return false;
}

// Ruling 1: the body's numbers into d - the first `frozen` keys of the frozen list in their order (lab_digest: all of
// them), then every other body field only while it differs from its compiled default (its key's characters and value).
void fold_body_numbers(Fnv& d, const st::FeelBody& p, std::size_t frozen) {
    const std::size_t n = frozen < lab_digest_body_key_total ? frozen : lab_digest_body_key_total;
    for (std::size_t k = 0; k < n; ++k) {
        const std::int32_t i = body_field_index(lab_digest_body_keys[k]);
        d.tenk(i >= 0 ? st::feel_body_get(p, static_cast<std::size_t>(i)) : 0.0f);
    }
    const st::FeelBody rest = st::feel_defaults().body;
    for (std::size_t i = 0; i < st::feel_body_field_count(); ++i) {
        const st::FeelFieldInfo info = st::feel_body_field(i);
        if (frozen_body_key(info.key, n)) continue;
        const float v = st::feel_body_get(p, i);
        if (same_bits(v, st::feel_body_get(rest, i))) continue;
        for (char c : info.key) d.put(static_cast<std::int64_t>(static_cast<unsigned char>(c)));
        d.tenk(v);
    }
}

}  // namespace lab_detail

std::uint64_t lab_digest_body_numbers(const st::FeelBody& p, std::size_t frozen) {
    lab_detail::Fnv d;
    lab_detail::fold_body_numbers(d, p, frozen);
    return d.h;
}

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
    d.put(b.air_jumps_left);   // v1.0's double jump: it decides whether a later press is one
    // the rework's body state, folded only when not at rest (a lab that never dashed, turned, was locked or shoved,
    // pressed near the ground or played a combat chapter hashes as before)
    if (b.combat || b.turn_dir != 0 || b.jump_buffer_ground || b.dash_dir != 0 || b.dash_cooldown_left != 0 ||
        b.air_dashes_used != 0 || b.dash_buffer_age >= 0 || b.control_lock_left != 0 || b.control_locked ||
        b.push_carry_left != 0) {
        d.put(b.combat ? 1 : 0);
        d.put(b.turn_dir);
        d.put(b.jump_buffer_ground ? 1 : 0);
        d.put(b.dash_dir);
        d.put(b.dash_cooldown_left);
        d.put(b.air_dashes_used);
        d.put(b.dash_buffer_age);
        d.put(b.control_lock_left);
        d.put(b.control_locked ? 1 : 0);
        d.put(b.push_carry_left);
    }
    // ruling 1: the body's numbers - the frozen keys in their order, then a later field only while it differs from its
    // compiled default (its key's characters and its value)
    lab_detail::fold_body_numbers(d, lab.numbers(), lab_digest_body_key_total);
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
    // J5: the goal's state that decides later steps (a finished round makes E lay the lamps out again), folded
    // only once a round has ended (a lab that never finished one hashes as before)
    const LabGoal& gl = lab.goal();
    if (gl.stage == GoalStage::Done || gl.rounds_done > 0 || gl.rounds_left > 0) {
        d.put(static_cast<std::int64_t>(gl.stage));
        d.put(gl.rounds_done);
        d.put(gl.rounds_left);
    }
    if (lab.strike_layer()) {
        // Phase B (format-2 records): the strike, every flame, the hit-stop clock, the pigeon, the counts.
        // Integers only, as above (positions in mm).
        const st::StrikeState& ss = lab.strike();
        d.put(static_cast<std::int64_t>(ss.phase));
        d.put(ss.phase_steps);
        d.put(ss.latched);
        d.put(ss.latch_steps);
        d.put(ss.connected ? 1 : 0);
        d.put(ss.pole.lit ? 1 : 0);
        d.put(ss.pole.hour_min);
        d.put(static_cast<std::int64_t>(ss.pole.kindled));
        d.put(ss.cap_holding ? 1 : 0);
        d.put(ss.cap_hold_steps);
        d.put(ss.cap_after_meeting ? 1 : 0);              // R3: a chord's cap waiting for the meeting
        d.put(static_cast<std::int64_t>(b.spring));        // R2: the spring of this stretch and its fall
        d.milli(b.spring_apex_y);
        d.milli(b.spring_light_fall);
        d.put(static_cast<std::int64_t>(b.last_landing_spring));
        for (const st::StrikeLamp& l : lab.world().lamps) {
            d.put(l.lit ? 1 : 0);
            d.put(l.hour_min);
            d.put(static_cast<std::int64_t>(l.kindled));
        }
        for (const st::StrikeLiving& l : lab.world().living) {
            d.milli(l.at.x);
            d.milli(l.at.y);
        }
        // the lab's own state that decides later steps (the pigeon's walk, an E carried over a freeze)
        d.put(lab.pigeon_wait());
        d.put(lab.pigeon_dir() < 0.0f ? -1 : 1);
        d.put(lab.hands_carried() ? 1 : 0);
        // the hit-stop clock: the freeze to come, the remembered contacts (ages) and the frozen bits of
        // the cap's window, which decide the next freeze's length and so which steps the world advances
        const st::FeedbackState& f = lab.feedback();
        d.put(f.freeze_left);
        d.put(static_cast<std::int64_t>(f.world_steps));
        d.put(static_cast<std::int64_t>(st::feedback_hitstop_digest(f, lab.feedback_numbers().hitstop_cap_window)));
        d.put(static_cast<std::int64_t>(lab.hitstop()));
        for (std::int32_t c : m.contacts) d.put(c);
        d.put(m.plant_resolves);
        d.put(m.plants_perfect);
        d.put(m.check_swings);
        d.put(m.caps);
        d.put(m.put_outs);
        d.put(m.freezes);
        d.put(m.frozen_steps);
        // pass M: the breath's rule state and the vault's (they decide later steps: links, the step's window, the
        // run cap, the held jump), folded only when they are not at rest (a lab with no link and no vault hashes
        // as before)
        const st::BreathState& br = lab.breath();
        if (br.links > 0 || br.vaulting || br.cap_bonus != 0.0f || br.return_left > 0 || ss.phase == st::StrikePhase::Vault) {
            d.put(br.alive ? 1 : 0);
            d.put(br.links);
            d.put(br.visited_count);
            d.put(br.window ? 1 : 0);
            d.put(static_cast<std::int64_t>(br.window_from));
            d.put(br.window_steps);
            d.put(br.holding ? 1 : 0);
            d.put(br.vaulting ? 1 : 0);
            d.put(br.answered);
            d.milli(br.cap_bonus);
            d.put(br.return_left);
            d.milli(ss.vault_vx);
            d.milli(ss.vault_ground_y);
            d.put(ss.vault_jump);
        }
        // the integration: a combat chapter's fight (st_play.h; integers only, as above), its Rng state included
        // (ruling 27). Never folded with the switch off: the four records keep their digests.
        if (lab.strip().combat && lab.play().begun()) {
            std::uint64_t h = d.h;
            lab.play().fold_digest(h);
            d.h = h;
        }
    }
    return d.h;
}

std::uint64_t lab_exact_digest(const FeelLab& lab) {
    lab_detail::Fnv d;
    d.put(static_cast<std::int64_t>(lab.steps()));
    d.put(static_cast<std::int64_t>(st::body_digest(lab.body())));
    if (lab.strike_layer()) {
        d.put(static_cast<std::int64_t>(st::strike_digest(lab.strike(), lab.world())));
        d.put(static_cast<std::int64_t>(st::feedback_digest(lab.feedback())));
        const st::BreathState& br = lab.breath();
        if (br.links > 0 || br.vaulting || br.cap_bonus != 0.0f || br.return_left > 0) {   // pass M (at rest: as before)
            d.put(static_cast<std::int64_t>(st::breath_digest(br)));
        }
        d.put(lab.pigeon_wait());
        d.put(static_cast<std::int64_t>(replay_detail::float_bits(lab.pigeon_dir())));
        d.put(lab.hands_carried() ? 1 : 0);
        if (lab.strip().combat && lab.play().begun()) {
            d.put(static_cast<std::int64_t>(lab.play().exact_digest()));   // the integration: the core's own digests
        }
    }
    return d.h;
}

std::string lab_breath_event_text(const LabBreathEvent& le, const st::StrikeWorld& w) {
    const st::BreathEvent& e = le.e;
    std::string s;
    switch (e.kind) {
        case st::BreathEventKind::Answer:
            // A7.7: stage M-2 makes the place answer; until then the answer is this line
            s = "breath answer ";
            s += st::fmt_int(e.links);
            s += " (the place answers)";
            break;
        case st::BreathEventKind::End:
            if (e.links <= 0) return s;
            s = "breath exhale ";
            s += st::fmt_int(e.links);
            s += e.links == 1 ? " link (" : " links (";
            s += std::string(st::breath_end_name(e.why));
            s += ")";
            break;
        case st::BreathEventKind::Link:
            s = "breath link ";
            s += st::fmt_int(e.links);
            if (e.point >= 0 && static_cast<std::size_t>(e.point) < w.points.size()) {
                s += " ";
                s += w.points[static_cast<std::size_t>(e.point)].id;
            }
            break;
        case st::BreathEventKind::Kept:
            s = "breath kept over a landing (";
            s += st::fmt_int(e.links);
            s += e.links == 1 ? " link)" : " links)";
            break;
        case st::BreathEventKind::Start:
        case st::BreathEventKind::Repeat:
            break;
    }
    return s;
}

std::string lab_strike_event_text(const LabStrikeEvent& le, const st::StrikeWorld& w) {
    using lab_detail::put_fixed;
    const st::StrikeEvent& e = le.e;
    std::string s(st::strike_event_name(e.kind));
    if (e.target != st::StrikeTargetKind::None) {
        s += " ";
        s += std::string(st::strike_target_name(e.target));
    }
    if (e.contact != st::StrikeContact::None) {
        s += " ";
        s += std::string(st::strike_contact_name(e.contact));
    }
    if (e.kind == st::StrikeEventKind::PlantResolve) {
        s += e.perfect ? " perfect" : " ordinary";
    }
    if (e.point >= 0 && static_cast<std::size_t>(e.point) < w.points.size()) {
        s += " (" + w.points[static_cast<std::size_t>(e.point)].id + ")";
    }
    if (e.hour_min >= 0) {
        s += " hour ";
        lab_detail::put_i(s, e.hour_min / 60);
        s += ":";
        if (e.hour_min % 60 < 10) s += "0";
        lab_detail::put_i(s, e.hour_min % 60);
    }
    if (e.airborne) s += " in the air";
    s += " at x ";
    put_fixed(s, e.at.x, 2);
    s += " y ";
    put_fixed(s, e.at.y, 2);
    return s;
}

std::string lab_cue_text(const st::FeedbackCue& c, const st::StrikeWorld& w) {
    using lab_detail::put_fixed;
    using lab_detail::put_i;
    std::string s;
    switch (c.kind) {
        case st::FeedbackCueKind::Pattern:
            s = "pattern ";
            s += c.landing ? std::string("landing") : std::string(st::rumble_pattern_key(c.pattern));
            s += " low ";
            put_fixed(s, c.low_peak, 2);
            s += " high ";
            put_fixed(s, c.high_peak, 2);
            break;
        case st::FeedbackCueKind::SubBass:
            s = "sub-bass ";
            put_i(s, static_cast<std::int64_t>(c.hz + 0.5f));
            s += " Hz ";
            put_i(s, c.duration_ms);
            s += " ms strength ";
            put_fixed(s, c.strength, 2);
            break;
        case st::FeedbackCueKind::Flash:
            s = "flash ";
            s += (c.point >= 0 && static_cast<std::size_t>(c.point) < w.points.size()) ? w.points[static_cast<std::size_t>(c.point)].id
                                                                                       : std::string("-");
            s += " ";
            put_i(s, c.frames);
            s += " frames";
            if (c.delay > 0) {
                s += " after ";
                put_i(s, c.delay);
                s += " steps";
            }
            break;
        case st::FeedbackCueKind::Swell:
            s = "swell attack ";
            put_i(s, c.attack);
            s += " hold ";
            put_i(s, c.hold);
            s += " release ";
            put_i(s, c.release);
            break;
    }
    return s;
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
        case PoseKind::Dash: return "dash";
        case PoseKind::Hurt: return "hurt";
        case PoseKind::Focus: return "focus";
        case PoseKind::LightOut: return "light_out";
        case PoseKind::UpSlash: return "up_slash";
        case PoseKind::Pogo: return "pogo";
        case PoseKind::Combo2: return "combo_2";
        case PoseKind::Combo3: return "combo_3";
        case PoseKind::Wave: return "wave";
        case PoseKind::Parry: return "parry";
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
        case st::BodyEventKind::Dashed:   // the rework's dash (ruling 6): where it began and its speed
            s += e.detail == 1 ? " in the air " : " on the ground ";
            put_fixed(s, e.speed, 2);
            s += " m/s";
            break;
        case st::BodyEventKind::DashEnded:
            s += e.detail == 1 ? " (a wall)" : (e.detail == 2 ? " (cut short)" : "");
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
    out += m.phase_b ? "measures (phases A and B; steps of 1/120 s):\n" : "measures (phase A; steps of 1/120 s):\n";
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
    out += "  falls into the first gap (1.9 m): ";
    put_i(out, m.gap_falls);
    out += " (gate: at most 2; after a jump ";
    put_i(out, m.gap_falls_after_jump);
    out += ", walked or dropped in ";
    put_i(out, m.gap_falls - m.gap_falls_after_jump);
    out += "), crossings ";
    put_i(out, m.gap_crossings);
    out += "\n  falls into the reach (2.3 m): ";
    put_i(out, m.reach_falls);
    out += " (after a jump ";
    put_i(out, m.reach_falls_after_jump);
    out += ", walked or dropped in ";
    put_i(out, m.reach_falls - m.reach_falls_after_jump);
    out += "), crossings ";
    put_i(out, m.reach_crossings);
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
    out += "  time per blind choice: run-up 1 (0.04 s) ";
    put_seconds(out, static_cast<std::int64_t>(m.steps_by_choice[1]));
    out += ", 2 (0.065 s) ";
    put_seconds(out, static_cast<std::int64_t>(m.steps_by_choice[2]));
    out += "; length 3 (apex step 32) ";
    put_seconds(out, static_cast<std::int64_t>(m.steps_by_choice[3]));
    out += ", 4 (36) ";
    put_seconds(out, static_cast<std::int64_t>(m.steps_by_choice[4]));
    out += ", 5 (40) ";
    put_seconds(out, static_cast<std::int64_t>(m.steps_by_choice[5]));
    if (m.steps_by_choice[0] > 0u) {
        out += "; none chosen ";
        put_seconds(out, static_cast<std::int64_t>(m.steps_by_choice[0]));
    }
    out += "\n";
    if (!m.phase_b) {
        out += "  motor levels of the events: none in phase A (the rumble mixer is phase B)\n";
        return;
    }
    auto since = [&out, &m](const char* label, std::int32_t step, const char* gate) {
        out += label;
        if (step < 0) {
            out += "never";
        } else {
            put_seconds(out, step);
            out += " from the start";
            if (m.first_input_step >= 0 && step >= m.first_input_step) {
                out += ", ";
                put_seconds(out, step - m.first_input_step);
                out += " from the first input";
            }
        }
        out += gate;
        out += "\n";
    };
    out += "  phase B (strike and plant):\n";
    since("    time to first strike press: ", m.first_strike_press_step, "");
    since("    time to first lamp struck: ", m.first_lamp_step, " (gate: within 30 s)");
    since("    time to first bounce: ", m.first_bounce_step, " (gate: within 60 s)");
    out += "    strike presses ";
    put_i(out, m.strike_presses);
    out += ", sweeps ";
    put_i(out, m.sweeps);
    out += ", whiffs ";
    put_i(out, m.whiffs);
    out += ", hitches ";
    put_i(out, m.hitches);
    out += ", check-swings (the pigeon) ";
    put_i(out, m.check_swings);
    out += "\n    contacts:";
    const st::StrikeContact kinds[] = {st::StrikeContact::FlameGives, st::StrikeContact::PoleTakesCopy, st::StrikeContact::PoleTakesFromYounger,
                                       st::StrikeContact::DryTock,    st::StrikeContact::Refused,       st::StrikeContact::Iron,
                                       st::StrikeContact::Bell,       st::StrikeContact::Sign,          st::StrikeContact::KaraltiLift,
                                       st::StrikeContact::KaraltiWrongHour};
    for (st::StrikeContact k : kinds) {
        out += " ";
        out += std::string(st::strike_contact_name(k));
        out += " ";
        put_i(out, m.contacts[static_cast<std::size_t>(k)]);
    }
    out += "\n    plants pressed ";
    put_i(out, m.plants);
    out += ", latched ";
    put_i(out, m.plant_latches);
    out += ", found no iron ";
    put_i(out, m.plants_unlatched);
    out += ", bounces ";
    put_i(out, m.plant_resolves);
    out += " (perfect ";
    put_i(out, m.plants_perfect);
    out += ")\n    perfect plants: pad ";
    put_i(out, m.perfect_pad);
    out += " / ";
    put_i(out, m.resolves_pad);
    out += ", keyboard ";
    put_i(out, m.perfect_keys);
    out += " / ";
    put_i(out, m.resolves_keys);
    out += " (gate: the two rates within 15 %)\n";
    const double minutes = static_cast<double>(m.steps) / 7200.0;
    const std::int32_t confusions = m.confusions_plant_for_sweep + m.confusions_sweep_for_plant;
    out += "    strike / plant confusions ";
    put_i(out, confusions);
    out += " (a plant that found no iron with a target in the arc ";
    put_i(out, m.confusions_plant_for_sweep);
    out += ", an air sweep over iron that met nothing ";
    put_i(out, m.confusions_sweep_for_plant);
    out += "): ";
    out += minutes > 0.0 ? st::fmt_fixed(static_cast<double>(confusions) * 10.0 / minutes, 2) : std::string("-");
    out += " per 10 minutes (gate: at most 1)\n";
    out += "    air sweeps pressed over plantable iron (a possible sweep-for-plant, whatever they met) ";
    put_i(out, m.possible_sweep_for_plant);
    out += "\n";
    // R5: the stick at the presses (format 3 records keep it)
    out += "    the stick at the strike presses: ";
    put_i(out, m.stick_presses);
    out += " presses, ";
    put_i(out, m.stick_deflected);
    out += " with the stick deflected; near the plant cone's edge (within ";
    put_fixed(out, lab_cone_edge_margin_deg, 0);
    out += " deg of ";
    put_fixed(out, lab_plant_cone_edge_deg(), 1);
    out += " deg from straight down): ";
    put_i(out, m.stick_near_edge);
    out += " (inside the cone, a plant ";
    put_i(out, m.stick_near_inside);
    out += "; outside it, a sweep ";
    put_i(out, m.stick_near_outside);
    out += ")\n";
    // R2: the landings after a spring
    out += "    landings after a spring: light by the spring rule ";
    put_i(out, m.spring_landings_light);
    out += ", by the ordinary rule (a longer fall) ";
    put_i(out, m.spring_landings_ordinary);
    out += "; the light ones' thump up to low ";
    put_fixed(out, m.spring_landing_low_max, 2);
    out += " high ";
    put_fixed(out, m.spring_landing_high_max, 2);
    out += ", at or over their spring's own pulse ";
    put_i(out, m.spring_landings_over);
    out += " (R2: never)\n";
    out += "    caps ";
    put_i(out, m.caps);
    out += ", put-outs ";
    put_i(out, m.put_outs);
    out += ", kindles ";
    put_i(out, m.kindles);
    out += ", lamp overwrites ";
    put_i(out, m.lamp_overwrites);
    out += ", pole overwrites ";
    put_i(out, m.pole_overwrites);
    out += "\n    hit-stops ";
    put_i(out, m.freezes);
    out += ", frozen ";
    put_i(out, m.frozen_steps);
    out += " steps, at most ";
    put_i(out, m.max_frozen_in_120);
    out += " in any 120 (A8.4: 16)\n";
    out += "  motor levels of the events (6.1, peaks after the link bonus):";
    bool any = false;
    for (std::size_t k = 0; k < st::rumble_pattern_count; ++k) {
        if (m.pattern_count[k] == 0) continue;
        any = true;
        out += "\n    ";
        out += std::string(st::rumble_pattern_key(static_cast<st::RumblePatternId>(k)));
        out += " x";
        put_i(out, m.pattern_count[k]);
        out += ": low ";
        put_fixed(out, m.pattern_low[k], 2);
        out += " high ";
        put_fixed(out, m.pattern_high[k], 2);
    }
    if (m.landing_patterns > 0) {
        any = true;
        out += "\n    landing x";
        put_i(out, m.landing_patterns);
        out += ": low up to ";
        put_fixed(out, m.landing_low_max, 2);
        out += " high up to ";
        put_fixed(out, m.landing_high_max, 2);
    }
    if (!any) out += " none";
    out += "\n    the highest levels sent in a frame: low ";
    put_fixed(out, m.frame_low_max, 2);
    out += " high ";
    put_fixed(out, m.frame_high_max, 2);
    out += "\n";
    if (m.breaths > 0 || m.vaults > 0 || m.vault_plain_jumps > 0) {
        out += "  pass M (the breath A7, the vault A4):\n    breaths with a link ";
        put_i(out, m.breaths);
        out += ", the most links in one ";
        put_i(out, m.max_links);
        out += ", answers ";
        put_i(out, m.answers);
        out += ", top speed ";
        put_fixed(out, m.top_speed, 3);
        out += " m/s\n    vaults ";
        put_i(out, m.vaults);
        out += " (perfect ";
        put_i(out, m.vaults_perfect);
        out += "), plain jumps near the living ";
        put_i(out, m.vault_plain_jumps);
        out += "\n";
    }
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
        if (t.group == 0) {
            st::feel_body_set(b, static_cast<std::size_t>(t.field), t.value);
        }
    }
    return b;
}

void tunes_from_numbers(const st::FeelBody& b, const st::FeelStrike& sp, const st::FeelFeedback& fp, std::vector<FeelTune>& out) {
    tunes_from_body(b, out);
    const st::Feel d = st::feel_defaults();
    for (std::size_t i = 0; i < st::feel_strike_field_count(); ++i) {
        const float v = st::feel_strike_get(sp, i);
        if (!lab_detail::same_bits(v, st::feel_strike_get(d.strike, i))) {
            FeelTune t;
            t.group = 1;
            t.field = static_cast<std::uint32_t>(i);
            t.value = v;
            out.push_back(t);
        }
    }
    for (std::size_t i = 0; i < st::feel_feedback_field_count(); ++i) {
        const float v = st::feel_feedback_get(fp, i);
        if (!lab_detail::same_bits(v, st::feel_feedback_get(d.feedback, i))) {
            FeelTune t;
            t.group = 2;
            t.field = static_cast<std::uint32_t>(i);
            t.value = v;
            out.push_back(t);
        }
    }
}

void numbers_from_tunes(const std::vector<FeelTune>& tunes, st::FeelBody& b, st::FeelStrike& sp, st::FeelFeedback& fp) {
    const st::Feel d = st::feel_defaults();
    b = d.body;
    sp = d.strike;
    fp = d.feedback;
    for (const FeelTune& t : tunes) {
        if (t.group == 1) {
            st::feel_strike_set(sp, static_cast<std::size_t>(t.field), t.value);
        } else if (t.group == 2) {
            st::feel_feedback_set(fp, static_cast<std::size_t>(t.field), t.value);
        } else {
            st::feel_body_set(b, static_cast<std::size_t>(t.field), t.value);
        }
    }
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
    // format 3 (R5): the stick recorded at a press on this step
    std::size_t a = 0;
    std::size_t b = sticks.size();
    while (a < b) {
        const std::size_t mid = a + (b - a) / 2;
        if (sticks[mid].step < k) {
            a = mid + 1;
        } else {
            b = mid;
        }
    }
    if (a < sticks.size() && sticks[a].step == k) {
        in.stick_x = sticks[a].x;
        in.stick_y = sticks[a].y;
    }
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

st::FeelStrike FeelRecord::start_strike() const {
    st::FeelBody b;
    st::FeelStrike sp;
    st::FeelFeedback fp;
    numbers_from_tunes(start_tunes, b, sp, fp);
    return sp;
}

st::FeelFeedback FeelRecord::start_feedback() const {
    st::FeelBody b;
    st::FeelStrike sp;
    st::FeelFeedback fp;
    numbers_from_tunes(start_tunes, b, sp, fp);
    return fp;
}

void FeelRecorder::begin(const FeelLab& lab, std::string_view session) {
    std::string why;
    format_ = lab.strike_layer() ? feel_record_format : feel_record_format_a;
    hitstop_ = lab.hitstop();
    const bool same_world = format_ < 2 || strike_world_hash(lab.strip().world) == strike_world_hash(default_strip().world);
    strip_ = (collision_equal(lab.strip().collision, default_strip().collision, why) && same_world) ? "defaults" : "custom";
    probe_.clear();
    probe_hash_ = 0;
    seed_ = 0;
    gear_.clear();
    abilities_.clear();
    if (lab.strike_layer() && lab.strip().combat) {
        // ruling 33: a combat chapter's record names its probe (and that strip's hash), the fight's seed, the gear and the
        // abilities; its replay loads that probe's strip and plays with that gear
        format_ = feel_record_format_combat;
        strip_ = "probe";
        probe_ = lab_detail::valid_word(lab.strip().probe) ? lab.strip().probe : std::string("unnamed");
        probe_hash_ = lab.strip().probe_hash;
        seed_ = lab.play().seed();
        gear_ = st::gear_record_text(lab.play().gear());
        for (std::size_t a = 0; a < st::ability_count; ++a) {
            if ((lab.play().gear().abilities & st::ability_bit(static_cast<st::AbilityId>(a))) != 0u) {
                abilities_.push_back(std::string(st::ability_key(static_cast<st::AbilityId>(a))));
            }
        }
    }
    session_ = lab_detail::valid_word(session) ? std::string(session) : std::string("session");
    feel_hash_ = lab.feel_hash();
    preset_ = lab.preset().empty() ? std::string("-") : lab.preset();
    if (format_ >= 2) {
        tunes_from_numbers(lab.numbers(), lab.strike_numbers(), lab.feedback_numbers(), start_tunes_);
    } else {
        tunes_from_body(lab.numbers(), start_tunes_);
    }
    start_ = lab.start_position();
    runs_.clear();
    retunes_.clear();
    marks_.clear();
    events_.clear();
    strike_events_.clear();
    sticks_.clear();
    rounds_.clear();
    steps_ = 0;
}

void FeelRecorder::begin_like(const FeelRecord& record) {
    format_ = record.format;
    hitstop_ = record.hitstop;
    strike_events_.clear();
    strip_ = record.strip;
    probe_ = record.probe;
    probe_hash_ = record.probe_hash;
    seed_ = record.seed;
    gear_ = record.gear;
    abilities_ = record.abilities;
    session_ = record.session;
    feel_hash_ = record.feel_hash;
    preset_ = record.preset;
    start_tunes_ = record.start_tunes;
    start_ = record.start;
    runs_.clear();
    retunes_.clear();
    marks_.clear();
    events_.clear();
    sticks_.clear();
    rounds_.clear();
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
    if (format_ >= 3 && in.strike_pressed) {
        sticks_.push_back(stick_press(steps_, in.stick_x, in.stick_y));   // R5: the stick at the press
    }
    ++steps_;
}

void FeelRecorder::record_strike(std::uint32_t step, const st::StrikeEvents& ev) {
    for (std::int32_t i = 0; i < ev.count && i < st::strike_max_events; ++i) {
        strike_events_.push_back(lab_detail::record_strike_event(step, ev.items[static_cast<std::size_t>(i)]));
    }
}

void FeelRecorder::retune(std::uint32_t at, std::string_view preset, const st::FeelBody& b) {
    FeelRetune r;
    r.at = at;
    r.preset = (preset.empty() || !lab_detail::valid_word(preset)) ? std::string("-") : std::string(preset);
    tunes_from_body(b, r.tunes);
    retunes_.push_back(r);
}

void FeelRecorder::retune(std::uint32_t at, std::string_view preset, const st::FeelBody& b, const st::FeelStrike& sp,
                          const st::FeelFeedback& fp) {
    if (format_ < 2) {
        retune(at, preset, b);
        return;
    }
    FeelRetune r;
    r.at = at;
    r.preset = (preset.empty() || !lab_detail::valid_word(preset)) ? std::string("-") : std::string(preset);
    tunes_from_numbers(b, sp, fp, r.tunes);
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
    if (format_ >= 5) {
        s += "# Sunturn - the feel lab strip (his laboratuvari): a record. Format 5 (a combat chapter: the integration).\n";
        s += "#\n";
        s += "# Format 4 as written below, with (ruling 33):\n";
        s += "#   strip probe                    the record was made on a probe's strip, not the default one\n";
        s += "#   probe <stem> <hash>            the probe (Content/Sunturn/Data/<stem>.json) and stdemo::play_strip_hash of\n";
        s += "#                                  its strip: the replay loads that probe and checks the hash\n";
        s += "#   combat <seed>                  the fight's seed (the regions' worlds' Rng, ruling 27)\n";
        s += "#   gear <json>                    what she owned (st::gear_record_text): the replay plays with it, never\n";
        s += "#                                  with the progress file\n";
        s += "#   abilities <key> ...            the abilities she had ('-' none; they are in the gear too)\n";
        s += "# and six button letters after A, in this order:\n";
        s += "#   F focus held, R the wave pressed, Q Lokum pressed, G the forge pressed (the U key), M a screen is open\n";
        s += "#   (the fight holds: ruling 23), L back to the last lamp pressed (the pause screen's 'Son fenere don')\n";
        s += "# H (E) interacts in a combat chapter: talk, a seam house's door, a dungeon's exit (nearest first).\n";
        s += "#\n";
    }
    if (format_ >= 4) {
        s += "# Sunturn - the feel lab strip (his laboratuvari): a record. Format 4 (the rework of 2026-12-01).\n";
        s += "#\n";
        s += "# Format 3 as written below, plus three button letters after P, in this order:\n";
        s += "#   U / u                          up pressed / held (W, the stick up: ruling 5; no rule reads it yet)\n";
        s += "#   A                              the dash pressed (Left Shift in a combat chapter: ruling 6)\n";
        if (format_ < feel_record_format_combat) s += "# A record is made with the chapter's combat switch off (ruling 2) and replays so.\n";
        s += "#\n";
    }
    if (format_ >= 3) {
        s += "# Sunturn - the feel lab strip (his laboratuvari): a record. Format 3 (B.1: the stick at every press).\n";
        s += "#\n";
        s += "# Format 2 as written below, plus (R5, the designer 2026-11-28):\n";
        s += "#   counts <steps> <marks> <events> <retunes> <strike events> <stick presses>\n";
        s += "#   stick <step> <x> <y> <angle> <magnitude>\n";
        s += "#                                  the pad stick at a strike or plant press on that step (x right, y up;\n";
        s += "#                                  0 0 for keys), after its 'sev' lines; angle in degrees (0 right, -90\n";
        s += "#                                  straight down) and magnitude: stdemo::lab_stick_angle_deg / _magnitude.\n";
        s += "#                                  No rule reads it: it counts presses near the plant cone's edge.\n";
        s += "#\n";
    }
    if (format_ >= 2) {
        s += "# Sunturn - the feel lab strip (his laboratuvari): a record. Format 2 (phase B: the strike and the plant).\n";
        s += "#\n";
        s += "# Format 1 (phase A) as written below, plus:\n";
        s += "#   hitstop on|reduced|off         ACTION 6.6 / A8.5: the hit-stop setting (only which steps freeze)\n";
        s += "#   tune strike.<key> <value>      the strike's numbers (feel.json \"strike\") and\n";
        s += "#   tune feedback.<key> <value>    the feedback's scalars (feel.json \"feedback\"), as body tunes\n";
        s += "#   counts <steps> <marks> <events> <retunes> <strike events>\n";
        s += "#   sev <step> <kind> <target> <contact> <point> <perfect> <x> <y>\n";
        s += "#                                  a strike event of that step (st_strike_events.h), after its 'ev' lines\n";
        s += "# Steps are lab steps: a hit-stop step (A8.1) is a step whose input is buffered and nothing moves.\n";
        s += "# Zone 2 is stdemo::default_strip()'s strike world (== probe_feel.json \"strike\"). A record starts\n";
        s += "# where the session began (zone 2's west end, x 52.9, for a phase B session).\n";
        s += "#\n";
    }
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
    bool rework_letters = false;
    for (const FeelRun& r : runs_) rework_letters = rework_letters || lab_detail::format4_buttons(r.in);
    if (format_ < 2 && rework_letters) {
        s += "#                                  then U / u up pressed / held, A the dash pressed (the rework,\n";
        s += "#                                  2026-12-01: a phase A record may hold them)\n";
    }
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
    s += "sunturn_feel_replay ";
    put_int(s, format_);
    s += "\n";
    s += "strip " + strip_ + "\n";
    if (format_ >= 2) {
        s += "hitstop ";
        s += std::string(st::hitstop_setting_name(hitstop_));
        s += "\n";
    }
    if (format_ >= feel_record_format_combat) {
        s += "probe " + probe_ + " ";
        put_hex64(s, probe_hash_);
        s += "\ncombat ";
        put_hex64(s, seed_);
        s += "\ngear " + gear_ + "\nabilities";
        if (abilities_.empty()) s += " -";
        for (const std::string& a : abilities_) s += " " + a;
        s += "\n";
    }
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
    if (format_ >= 2) {
        s += ' ';
        put_uint(s, strike_events_.size());
    }
    if (format_ >= 3) {
        s += ' ';
        put_uint(s, sticks_.size());
    }
    s += "\n";
    std::size_t next_event = 0;
    std::size_t next_sev = 0;
    std::size_t next_stick = 0;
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
            while (next_sev < strike_events_.size() && strike_events_[next_sev].step == k) {
                const FeelStrikeRecordEvent& e = strike_events_[next_sev++];
                s += "sev ";
                put_uint(s, e.step);
                s += ' ';
                s += std::string(st::strike_event_name(e.kind));
                s += ' ';
                s += std::string(st::strike_target_name(e.target));
                s += ' ';
                s += std::string(st::strike_contact_name(e.contact));
                s += ' ';
                put_int(s, e.point);
                s += e.perfect ? " 1 " : " 0 ";
                put_float(s, e.at.x);
                s += ' ';
                put_float(s, e.at.y);
                s += "\n";
            }
            while (next_stick < sticks_.size() && sticks_[next_stick].step == k) {
                const FeelStickPress& p = sticks_[next_stick++];
                s += "stick ";
                put_uint(s, p.step);
                s += ' ';
                put_float(s, p.x);
                s += ' ';
                put_float(s, p.y);
                s += ' ';
                put_float(s, p.angle_deg);
                s += ' ';
                put_float(s, p.magnitude);
                s += "\n";
            }
            boundary(k + 1);
        }
    }
    if (!rounds_.empty()) {
        s += "# J5 (pass J-2): the goal's rounds: round <step> done|left <clock steps> <lamps lit> <lamps that count>\n";
        for (const LabGoalEvent& e : rounds_) {
            s += "round ";
            put_uint(s, e.step);
            s += e.done ? " done " : " left ";
            put_uint(s, e.clock_steps);
            s += ' ';
            put_int(s, e.lit);
            s += ' ';
            put_int(s, e.total);
            s += "\n";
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
    std::uint32_t want_sevs = 0;
    std::uint32_t want_sticks = 0;
    bool have_hitstop = false;
    bool have_combat_seed = false;   // format 5
    bool have_abilities = false;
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
            if (!read_i32(tk.t[1], version) ||
                (version != feel_record_format_combat && version != feel_record_format && version != feel_record_format_b1 &&
                 version != feel_record_format_b && version != feel_record_format_a)) {
                return fail(err, line_no, "unsupported record format (this reader knows formats 1, 2, 3, 4 and 5)");
            }
            out.format = version;
            have_header = true;
            continue;
        }
        if (tunes_left > 0) {
            FeelTune t;
            std::int32_t idx = -1;
            std::uint8_t group = 0;
            const bool known = key == "tune" && tk.n == 3 && lab_detail::tune_key(tk.t[1], out.format, group, idx);
            if (!known || idx < 0 || !read_float(tk.t[2], t.value)) {
                return fail(err, line_no, "bad 'tune' line (tune <feel.json body key> <value>)");
            }
            bool in_range = false;
            if (group == 1) {
                st::FeelStrike probe;
                in_range = st::feel_strike_set(probe, static_cast<std::size_t>(idx), t.value);
            } else if (group == 2) {
                st::FeelFeedback probe;
                in_range = st::feel_feedback_set(probe, static_cast<std::size_t>(idx), t.value);
            } else {
                st::FeelBody probe;
                in_range = st::feel_body_set(probe, static_cast<std::size_t>(idx), t.value);
            }
            if (!in_range) {
                return fail(err, line_no, "'tune' value out of the field's range");
            }
            t.field = static_cast<std::uint32_t>(idx);
            t.group = group;
            tune_target->push_back(t);
            --tunes_left;
            continue;
        }
        if (key == "tune") {
            return fail(err, line_no, "'tune' line without a 'tunes' or 'retune' count above it");
        }
        if (key == "strip") {
            const bool combat = out.format >= feel_record_format_combat;
            if (tk.n != 2 || tk.t[1] != (combat ? "probe" : "defaults")) {
                return fail(err, line_no,
                            combat ? "'strip' must be 'strip probe' in a format-5 record (a combat chapter's probe)"
                                   : "'strip' must be 'strip defaults' (records are made on the default strip)");
            }
            out.strip = std::string(tk.t[1]);
            continue;
        }
        if (key == "probe") {
            if (out.format < feel_record_format_combat || tk.n != 3 || !lab_detail::valid_word(tk.t[1]) ||
                !read_hex64(tk.t[2], out.probe_hash) || !out.probe.empty()) {
                return fail(err, line_no, "'probe' must be 'probe <stem> <16 hex digits>' (once, format 5)");
            }
            out.probe = std::string(tk.t[1]);
            continue;
        }
        if (key == "combat") {
            if (out.format < feel_record_format_combat || tk.n != 2 || !read_hex64(tk.t[1], out.seed) || have_combat_seed) {
                return fail(err, line_no, "'combat' must be 'combat <16 hex digits>' (the fight's seed; once, format 5)");
            }
            have_combat_seed = true;
            continue;
        }
        if (key == "gear") {
            // the rest of the line is st::gear_record_text's one-line JSON (read back with gear_from_record_text)
            const std::size_t at = line.find("gear");
            const std::string_view rest = at == std::string_view::npos ? std::string_view() : st::trim(line.substr(at + 4));
            st::Gear g;
            std::vector<std::string> warnings;
            if (out.format < feel_record_format_combat || rest.empty() || !out.gear.empty() ||
                !st::gear_from_record_text(rest, g, warnings)) {
                return fail(err, line_no, "'gear' must be 'gear <st::gear_record_text>' (once, format 5)");
            }
            out.gear = std::string(rest);
            continue;
        }
        if (key == "abilities") {
            if (out.format < feel_record_format_combat || tk.n < 2 || have_abilities) {
                return fail(err, line_no, "'abilities' must be 'abilities <key> ...' or 'abilities -' (once, format 5)");
            }
            for (std::size_t i = 1; i < tk.n; ++i) {
                st::AbilityId a = st::AbilityId::EmberDash;
                if (tk.n == 2 && tk.t[1] == "-") break;
                if (!st::ability_from_key(tk.t[i], a)) return fail(err, line_no, "'abilities': an unknown ability");
                out.abilities.push_back(std::string(tk.t[i]));
            }
            have_abilities = true;
            continue;
        }
        if (key == "hitstop") {
            if (out.format < 2 || tk.n != 2 || !lab_detail::hitstop_from(tk.t[1], out.hitstop) || have_hitstop) {
                return fail(err, line_no, "'hitstop' must be 'hitstop on|reduced|off' (once, format 2 or later)");
            }
            have_hitstop = true;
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
            const std::int32_t fields = out.format >= 3 ? 7 : (out.format >= 2 ? 6 : 5);
            if (have_counts || tk.n != static_cast<std::size_t>(fields) || !read_u32(tk.t[1], want_steps) || !read_u32(tk.t[2], want_marks) ||
                !read_u32(tk.t[3], want_events) || !read_u32(tk.t[4], want_retunes) || (fields >= 6 && !read_u32(tk.t[5], want_sevs)) ||
                (fields == 7 && !read_u32(tk.t[6], want_sticks))) {
                return fail(err, line_no,
                            out.format >= 3 ? "'counts' must be 'counts <steps> <marks> <events> <retunes> <strike events> <stick presses>' (once)"
                            : out.format >= 2 ? "'counts' must be 'counts <steps> <marks> <events> <retunes> <strike events>' (once)"
                                              : "'counts' must be 'counts <steps> <marks> <events> <retunes>' (once)");
            }
            if (want_steps > 100000000u || want_marks > 100000u || want_events > 100000000u || want_retunes > 100000u ||
                want_sevs > 100000000u || want_sticks > 100000000u) {
                return fail(err, line_no, "'counts' too large");
            }
            have_counts = true;
            // Reserve at most a bounded amount: a corrupted or hand-edited counts line must not make
            // the engine allocate gigabytes (exceptions are off: a failed allocation aborts). The
            // push_back checks against want_* below bound the real sizes.
            out.marks.reserve(st::min_of(want_marks, lab_detail::record_reserve_cap));
            out.events.reserve(st::min_of(want_events, lab_detail::record_reserve_cap));
            out.retunes.reserve(st::min_of(want_retunes, lab_detail::record_reserve_cap));
            out.strike_events.reserve(st::min_of(want_sevs, lab_detail::record_reserve_cap));
            out.sticks.reserve(st::min_of(want_sticks, lab_detail::record_reserve_cap));
            continue;
        }
        if (out.format >= 2 && !have_hitstop) {
            return fail(err, line_no, "a record of format 2 or later names its 'hitstop' setting before the data");
        }
        if (!have_counts || out.strip.empty() || out.session.empty() || !have_feel || out.preset.empty() || !have_start ||
            !have_tunes) {
            return fail(err, line_no, "'strip', 'session', 'feel', 'preset', 'start', 'tunes' and 'counts' must come before the data");
        }
        if (out.format >= feel_record_format_combat && (out.probe.empty() || !have_combat_seed || out.gear.empty() || !have_abilities)) {
            return fail(err, line_no, "a format-5 record names its 'probe', 'combat' seed, 'gear' and 'abilities' before the data");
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
            if ((out.format == 2 || out.format == 3) && lab_detail::format4_buttons(r.in)) {
                return fail(err, line_no, "the button letters U, u and A belong to format 4 records (and phase A's format 1)");
            }
            if (out.format < feel_record_format_combat && lab_detail::format5_buttons(r.in)) {
                return fail(err, line_no, "the button letters F, R, Q, G, M and L belong to format 5 records (a combat chapter)");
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
        if (key == "sev") {
            FeelStrikeRecordEvent e;
            std::int32_t perfect = 0;
            if (out.format < 2 || tk.n != 9 || !read_u32(tk.t[1], e.step) ||
                !lab_detail::enum_from(tk.t[2], 14, st::strike_event_name, e.kind) ||
                !lab_detail::enum_from(tk.t[3], 8, st::strike_target_name, e.target) ||
                !lab_detail::enum_from(tk.t[4], 13, st::strike_contact_name, e.contact) || !read_i32(tk.t[5], e.point) ||
                !read_i32(tk.t[6], perfect) || (perfect != 0 && perfect != 1) || !read_float(tk.t[7], e.at.x) ||
                !read_float(tk.t[8], e.at.y)) {
                return fail(err, line_no, "bad 'sev' line (sev <step> <kind> <target> <contact> <point> <perfect> <x> <y>)");
            }
            e.perfect = perfect == 1;
            if (e.step >= out.step_count) {
                return fail(err, line_no, "'sev' for a step that no 'in' line above has given");
            }
            if (!out.strike_events.empty() && e.step < out.strike_events.back().step) {
                return fail(err, line_no, "'sev' lines out of order");
            }
            if (out.strike_events.size() >= want_sevs) {
                return fail(err, line_no, "more strike events than 'counts' says");
            }
            out.strike_events.push_back(e);
            continue;
        }
        if (key == "round") {
            LabGoalEvent e;
            std::uint32_t lit = 0;
            std::uint32_t total = 0;
            const bool kind_ok = tk.n == 6 && (tk.t[2] == "done" || tk.t[2] == "left");
            if (out.format < 3 || !kind_ok || !read_u32(tk.t[1], e.step) || !read_u32(tk.t[3], e.clock_steps) || !read_u32(tk.t[4], lit) ||
                !read_u32(tk.t[5], total) || lit > total || total > 1024u) {
                return fail(err, line_no, "bad 'round' line (round <step> done|left <clock steps> <lit> <total>; format 3 or later)");
            }
            e.done = tk.t[2] == "done";
            e.lit = static_cast<std::int32_t>(lit);
            e.total = static_cast<std::int32_t>(total);
            if (!out.rounds.empty() && e.step < out.rounds.back().step) {
                return fail(err, line_no, "'round' lines out of order");
            }
            if (out.rounds.size() >= 65536u) {
                return fail(err, line_no, "too many 'round' lines");
            }
            out.rounds.push_back(e);
            continue;
        }
        if (key == "stick") {
            FeelStickPress p;
            if (out.format < 3 || tk.n != 6 || !read_u32(tk.t[1], p.step) || !read_float(tk.t[2], p.x) || !read_float(tk.t[3], p.y) ||
                !read_float(tk.t[4], p.angle_deg) || !read_float(tk.t[5], p.magnitude) || !std::isfinite(p.x) || !std::isfinite(p.y) ||
                !std::isfinite(p.angle_deg) || !std::isfinite(p.magnitude) || p.x < -1.5f || p.x > 1.5f || p.y < -1.5f || p.y > 1.5f) {
                return fail(err, line_no, "bad 'stick' line (stick <step> <x> <y> <angle> <magnitude>; format 3 or later)");
            }
            if (p.step >= out.step_count) {
                return fail(err, line_no, "'stick' for a step that no 'in' line above has given");
            }
            if (!out.sticks.empty() && p.step <= out.sticks.back().step) {
                return fail(err, line_no, "'stick' lines out of order (one per press step)");
            }
            if (out.sticks.size() >= want_sticks) {
                return fail(err, line_no, "more stick presses than 'counts' says");
            }
            out.sticks.push_back(p);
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
            if (out.marks.size() != want_marks || out.events.size() != want_events || out.retunes.size() != want_retunes ||
                out.strike_events.size() != want_sevs || out.sticks.size() != want_sticks) {
                return fail(err, line_no, "fewer marks, events or retunes than 'counts' says");
            }
            have_end = true;
            continue;
        }
        return fail(err, line_no, "unknown line (in / ev / sev / stick / retune / mark / end expected)");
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
    next_strike_event_ = 0;
    next_round_ = 0;
    hit_count_ = 0;
    marks_ok_ = 0;
    marks_bad_ = 0;
    first_bad_mark_ = -1;
    events_matched_ = 0;
    event_mismatches_ = 0;
    mismatch_count_ = 0;
    final_ok_ = false;
    if (record.format >= feel_record_format_combat) {
        // ruling 33: a combat chapter's record replays on its probe's strip (the caller loads it: the shell by
        // -SunturnProbeFile, feel_tool from the data folder), with its gear and seed, never the progress file
        if (!lab.strip().combat || lab.strip().probe_hash != record.probe_hash) {
            why = "this record was made on " + record.probe + " (strip " + replay_hex(record.probe_hash) +
                  "); load that probe first (this strip is " + replay_hex(lab.strip().probe_hash) +
                  (lab.strip().combat ? ")" : ", and not a combat chapter)");
            record_ = nullptr;
            return false;
        }
        st::Gear gear;
        std::vector<std::string> warnings;
        st::gear_from_record_text(record.gear, gear, warnings);
        lab.set_strike_layer(true);
        lab.set_hitstop(record.hitstop);
        lab.set_gear(gear);
        lab.set_play_seed(record.seed);
        const std::string_view preset = record.preset == "-" ? std::string_view("") : std::string_view(record.preset);
        lab.restart(record.start_body(), record.start_strike(), record.start_feedback(), preset, record.start);
        check_marks(lab);
        while (next_retune_ < record.retunes.size() && record.retunes[next_retune_].at == 0u) {
            apply_retune(lab, record.retunes[next_retune_++]);
        }
        return true;
    }
    if (record.strip != "defaults" || !collision_equal(lab.strip().collision, default_strip().collision, why)) {
        if (why.empty()) {
            why = "the record was not made on the default strip";
        } else {
            why = "this strip is not the default strip (" + why + "): probe_feel.json's collision was changed";
        }
        record_ = nullptr;
        return false;
    }
    if (record.format >= 2 && strike_world_hash(lab.strip().world) != strike_world_hash(default_strip().world)) {
        why = "this strip's zone 2 is not the default one: probe_feel.json's \"strike\" was changed";
        record_ = nullptr;
        return false;
    }
    lab.set_strike_layer(record.format >= 2);
    lab.set_hitstop(record.hitstop);
    lab.set_combat(false);   // ruling 2: every record so far is made with the combat switch off (no format carries it)
    const std::string_view preset = record.preset == "-" ? std::string_view("") : std::string_view(record.preset);
    if (record.format >= 2) {
        lab.restart(record.start_body(), record.start_strike(), record.start_feedback(), preset, record.start);
    } else {
        lab.restart(record.start_body(), preset, record.start);
    }
    check_marks(lab);
    while (next_retune_ < record.retunes.size() && record.retunes[next_retune_].at == 0u) {
        apply_retune(lab, record.retunes[next_retune_++]);
    }
    return true;
}

void FeelReplay::apply_retune(FeelLab& lab, const FeelRetune& r) {
    const std::string_view preset = r.preset == "-" ? std::string_view("") : std::string_view(r.preset);
    if (record_ != nullptr && record_->format >= 2) {
        st::FeelBody b;
        st::FeelStrike sp;
        st::FeelFeedback fp;
        numbers_from_tunes(r.tunes, b, sp, fp);
        lab.set_numbers(b, sp, fp, preset);
    } else {
        lab.set_body_numbers(body_from_tunes(r.tunes), preset);
    }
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
    compare_strike_events(lab);
    compare_rounds(lab);
    ++done_;
    check_marks(lab);
    while (next_retune_ < record_->retunes.size() && record_->retunes[next_retune_].at == done_) {
        apply_retune(lab, record_->retunes[next_retune_++]);
    }
}

// J5: the goal's rounds, exactly (they are integers): a round the record has on this step and the lab made.
void FeelReplay::compare_rounds(const FeelLab& lab) {
    const std::vector<LabGoalEvent>& ev = record_->rounds;
    auto text = [](const LabGoalEvent& e) {
        return std::string(e.done ? "round done " : "round left ") + st::fmt_int(static_cast<std::int64_t>(e.clock_steps)) + " " +
               st::fmt_int(e.lit) + "/" + st::fmt_int(e.total);
    };
    while (next_round_ < ev.size() && ev[next_round_].step < done_) {
        add_mismatch("step " + st::fmt_int(static_cast<std::int64_t>(ev[next_round_].step)) + ": expected " + text(ev[next_round_]) + ", got nothing");
        ++next_round_;
    }
    const LabGoalEvent* got = lab.goal_event();
    const bool expected = next_round_ < ev.size() && ev[next_round_].step == done_;
    if (expected && got != nullptr) {
        const LabGoalEvent& e = ev[next_round_++];
        if (e.done == got->done && e.clock_steps == got->clock_steps && e.lit == got->lit && e.total == got->total) {
            ++events_matched_;
        } else {
            add_mismatch("step " + st::fmt_int(static_cast<std::int64_t>(done_)) + ": expected " + text(e) + ", got " + text(*got));
        }
    } else if (expected) {
        add_mismatch("step " + st::fmt_int(static_cast<std::int64_t>(done_)) + ": expected " + text(ev[next_round_++]) + ", got nothing");
    } else if (got != nullptr) {
        add_mismatch("step " + st::fmt_int(static_cast<std::int64_t>(done_)) + ": expected nothing, got " + text(*got));
    }
}

void FeelReplay::compare_strike_events(const FeelLab& lab) {
    const std::vector<FeelStrikeRecordEvent>& ev = record_->strike_events;
    while (next_strike_event_ < ev.size() && ev[next_strike_event_].step < done_) {
        add_mismatch("step " + st::fmt_int(ev[next_strike_event_].step) + ": expected " +
                     lab_detail::strike_event_line(ev[next_strike_event_]) + ", got nothing");
        ++next_strike_event_;
    }
    const std::size_t first_i = next_strike_event_;
    while (next_strike_event_ < ev.size() && ev[next_strike_event_].step == done_) {
        ++next_strike_event_;
    }
    const std::size_t n_expected = next_strike_event_ - first_i;
    const std::size_t n_got = static_cast<std::size_t>(st::max_of(lab.strike_event_count(), 0));
    const std::size_t n = n_expected > n_got ? n_expected : n_got;
    for (std::size_t i = 0; i < n; ++i) {
        const bool has_e = i < n_expected;
        const bool has_g = i < n_got;
        FeelStrikeRecordEvent got;
        if (has_g) {
            got = lab_detail::record_strike_event(done_, lab.strike_event_at(static_cast<std::int32_t>(i)).e);
        }
        if (has_e && has_g && lab_detail::strike_events_equal(ev[first_i + i], got, tolerance_)) {
            ++events_matched_;
            continue;
        }
        add_mismatch("step " + st::fmt_int(done_) + ": expected " +
                     (has_e ? lab_detail::strike_event_line(ev[first_i + i]) : std::string("nothing")) + ", got " +
                     (has_g ? lab_detail::strike_event_line(got) : std::string("nothing")));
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
    const std::vector<FeelStrikeRecordEvent>& sev = record_->strike_events;
    while (next_strike_event_ < sev.size()) {
        add_mismatch("step " + st::fmt_int(sev[next_strike_event_].step) + ": expected " +
                     lab_detail::strike_event_line(sev[next_strike_event_]) + ", never reached");
        ++next_strike_event_;
    }
    while (next_round_ < record_->rounds.size()) {
        add_mismatch("step " + st::fmt_int(static_cast<std::int64_t>(record_->rounds[next_round_].step)) + ": expected a round, never reached");
        ++next_round_;
    }
    final_ok_ = done_ == record_->step_count && lab_digest(lab) == record_->final_digest;
    return final_ok_ && marks_bad_ == 0 && event_mismatches_ == 0;
}

}  // namespace stdemo
