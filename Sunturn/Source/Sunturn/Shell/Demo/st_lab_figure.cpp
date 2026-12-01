// st_lab_figure.cpp - the feel lab's living body (pass L). See st_lab_figure.h.
//
// One advance, in order: read her state (read_situation: also where she is along an arc in the air), note a
// change of facing (begin_yaw), walk the feet (step_feet: the gait, the brace of a stop, the plant of a pivot,
// the push-off of a jump), turn (step_yaw: the pivot's sense is the planted foot's), make the pose's
// targets for her state (pose_targets), carry what is left of the last change of state (blend_channels: an
// offset that decays, so no pose pops and the new pose is followed exactly once it has decayed), solve the
// skeleton (solve: pelvis, spine, head, legs and arms by two-bone IK, the pole in her hands), swing the chains
// (step_chains), write the shapes (emit_parts).
//
// Axes: world metres relative to nothing (x right, y up, z into the screen). Her yaw is 0 facing +x and pi
// facing -x (plus whole turns: it is never wrapped); a yaw between them with a positive sine has her back to
// the camera, with a negative sine her face.
// Angles are radians unless a name says deg. Leg 0 / arm 0 are her left (the side axis' +), 1 her right; the
// pole is in her right hand.
#include "st_lab_figure.h"

#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>

namespace stdemo {

// Helpers live in a named namespace (Unreal may compile the demo files in one unity blob).
namespace figure_detail {

constexpr float pi = 3.14159265f;
constexpr float two_pi = 6.28318531f;
constexpr float deg = pi / 180.0f;            // radians per degree
constexpr float step_s = st::body_step_dt;

// ---- proportions ----
// Body stage 1: the segment lengths and joint places are the figure's measures (FigureMeasures, st_lab_figure.h: pass O's
// adult of 1.70 m by default, or a generated figure's, read from its rest file by st_lab_body.h); what stays here only
// draws the capsules and aims the foot.
constexpr float heel_back = 0.06f;            // the heel behind the ankle
constexpr float ball_fwd = 0.12f;             // the ball of the foot ahead of the ankle
constexpr float toe_fwd = 0.19f;              // the toe's tip ahead of the ankle
constexpr float stand_hip = 0.980f;           // the hip joints above her feet, standing, in pass O's metres (the channel's: x leg_scale)
constexpr float head_up = 0.10f;              // the head's centre above the neck's top
constexpr float head_r = 0.108f;
constexpr float pole_len = 1.8f;
constexpr float carry_grip = 0.80f;           // her hand from the pole's butt when she carries it
constexpr float turn_out = 0.66f;             // radians her hips are turned toward the camera at rest
constexpr float turn_out_chest = 0.85f;       // the part of it her chest takes
constexpr float turn_out_head = 0.18f;        // ... and her head (she looks along the lane)

// ---- the pose's channels ----
constexpr std::int32_t ch_hip_h = 0;          // the hip joints above her feet
constexpr std::int32_t ch_hip_x = 1;          // the pelvis ahead of her feet (along her forward)
constexpr std::int32_t ch_pitch = 2;          // the pelvis' forward tilt
constexpr std::int32_t ch_roll = 3;           // its roll (+ her left hip down)
constexpr std::int32_t ch_twist = 4;          // its yaw against the body's
constexpr std::int32_t ch_bend_lo = 5;        // the lumbar bend (+ a crunch, - an arch)
constexpr std::int32_t ch_bend_hi = 6;        // the thoracic bend
constexpr std::int32_t ch_ctwist = 7;         // the chest's yaw against the body's
constexpr std::int32_t ch_croll = 8;          // the chest's roll
constexpr std::int32_t ch_neck = 9;           // the neck's pitch against the chest
constexpr std::int32_t ch_head_p = 10;        // the head's pitch against the world (+ looking down)
constexpr std::int32_t ch_head_y = 11;        // the head's yaw against the chest's
constexpr std::int32_t ch_arm = 12;           // per arm: swing (+ forward of straight down), out, elbow: 12..14, 15..17
constexpr std::int32_t ch_leg = 18;           // per leg: thigh (+ forward of straight down), knee, foot pitch: 18..20, 21..23
constexpr std::int32_t ch_pole = 24;          // the carried pole's angle in her sagittal plane (0 forward, pi/2 up, pi back)
constexpr std::int32_t ch_rot = 25;           // the whole body's rotation (the roll; + forward)
constexpr std::int32_t ch_shrug = 26;         // the shoulders lifted (m)
constexpr std::int32_t ch_hand2 = 27;         // 0 the left arm is free .. 1 it holds the pole
constexpr std::int32_t ch_count = 28;

// ---- how fast things answer ----
constexpr float blend_halflife = 0.050f;      // s: a change of state is half blended after this
constexpr float pole_halflife = 0.060f;

// foot swing kinds
constexpr std::int32_t swing_gait = 0;
constexpr std::int32_t swing_place = 1;       // a quick placement, its target relative to her feet
constexpr std::int32_t swing_settle = 2;      // a settling step to a point of the ground
constexpr std::int32_t swing_air = 3;         // not on the ground at all: the leg follows the pose

// ground states
constexpr std::int32_t ground_stand = 0;
constexpr std::int32_t ground_move = 1;
constexpr std::int32_t ground_skid = 2;
constexpr std::int32_t ground_brake = 3;

// pole modes
constexpr std::int32_t pole_staff = 0;
constexpr std::int32_t pole_carried = 1;
constexpr std::int32_t pole_sweep = 2;
constexpr std::int32_t pole_plant = 3;
constexpr std::int32_t pole_gather = 4;
constexpr std::int32_t pole_flourish = 5;
constexpr std::int32_t pole_across = 6;
constexpr std::int32_t pole_walk = 7;
constexpr std::int32_t pole_post = 8;         // the pivot's post (pass L2): its butt planted at her right hand's side

float frac(float v) {
    return v - std::floor(v);
}

float wrap_pi(float a) {
    while (a > pi) a -= two_pi;
    while (a <= -pi) a += two_pi;
    return a;
}

float approach(float a, float b, float rate) {
    if (b > a) return st::min_of(a + rate, b);
    return st::max_of(a - rate, b);
}

// A damped spring toward a target, stepped implicitly (stable at any stiffness).
void spring_to(FigureSpring& s, float target, float omega, float zeta) {
    const float h = step_s;
    const float f = 1.0f + 2.0f * h * zeta * omega;
    const float hoo = h * omega * omega;
    const float hhoo = h * hoo;
    const float inv = 1.0f / (f + hhoo);
    const float x = (f * s.x + h * s.v + hhoo * target) * inv;
    const float v = (s.v + hoo * (target - s.x)) * inv;
    s.x = x;
    s.v = v;
}

// The decay of an offset toward 0 with its velocity kept (critically damped).
void decay(float& x, float& v, float halflife) {
    const float y = 2.0f * 0.69314718f / st::max_of(halflife, 1.0e-3f);
    const float j1 = v + x * y;
    const float e = std::exp(-y * step_s);
    x = e * (x + j1 * step_s);
    v = e * (v - j1 * y * step_s);
}

// A frame: forward, up, side (unit, orthogonal). Yaw about the world's up, then a pitch that tilts up toward
// forward, then a roll that tilts up toward the side.
struct Basis {
    st::Vec3 f;
    st::Vec3 u;
    st::Vec3 s;
};

Basis basis_of(float yaw, float pitch, float roll) {
    const float cy = std::cos(yaw);
    const float sy = std::sin(yaw);
    const st::Vec3 f0{cy, 0.0f, sy};
    const st::Vec3 s0{-sy, 0.0f, cy};
    const st::Vec3 u0{0.0f, 1.0f, 0.0f};
    const float cp = std::cos(pitch);
    const float sp = std::sin(pitch);
    const st::Vec3 f1 = f0 * cp - u0 * sp;
    const st::Vec3 u1 = u0 * cp + f0 * sp;
    const float cr = std::cos(roll);
    const float sr = std::sin(roll);
    Basis b;
    b.f = f1;
    b.u = u1 * cr + s0 * sr;
    b.s = s0 * cr - u1 * sr;
    return b;
}

// A direction hanging from a joint: straight down turned forward by `swing` in the frame's sagittal plane, then
// lifted sideways by `out` toward `side_sign` of the frame's side.
st::Vec3 limb_dir(const Basis& b, float swing, float out, float side_sign) {
    const st::Vec3 d = b.f * std::sin(swing) - b.u * std::cos(swing);
    return d * std::cos(out) + b.s * (side_sign * std::sin(out));
}

// Two bones from `a` toward `target`: the middle joint on the side `bend` points to, the end on the target
// or, out of reach, as near as the bones allow.
void solve_two_bone(st::Vec3 a, st::Vec3 target, float l1, float l2, st::Vec3 bend, st::Vec3& mid, st::Vec3& end) {
    st::Vec3 d = target - a;
    float dist = st::length(d);
    if (dist < 1.0e-5f || !std::isfinite(dist)) {
        d = st::Vec3{0.0f, -1.0f, 0.0f};
        dist = 1.0e-5f;
    }
    const st::Vec3 dir = d * (1.0f / dist);
    const float reach = st::clamp_of(dist, std::fabs(l1 - l2) + 0.02f, (l1 + l2) * 0.9995f);
    end = a + dir * reach;
    const float along = (l1 * l1 - l2 * l2 + reach * reach) / (2.0f * reach);
    const float h2 = l1 * l1 - along * along;
    const float h = h2 > 0.0f ? std::sqrt(h2) : 0.0f;
    st::Vec3 side = bend - dir * st::dot(bend, dir);
    float sl = st::length(side);
    if (sl < 1.0e-4f) {
        side = st::Vec3{0.0f, 1.0f, 0.0f} - dir * dir.y;
        sl = st::length(side);
        if (sl < 1.0e-4f) {
            side = st::Vec3{1.0f, 0.0f, 0.0f};
            sl = 1.0f;
        }
    }
    mid = a + dir * along + side * (h / sl);
}

// The floor under x nearest to height near_y (the strip's collision; floors only). near_y when there is none.
float ground_at(const st::Collision* c, float x, float near_y) {
    if (c == nullptr) {
        return near_y;
    }
    float best = near_y;
    float best_d = 1.0e9f;
    for (const st::CollisionSegment& seg : c->segments) {
        if (seg.kind == st::SegmentKind::Barrier) continue;
        const float x0 = st::min_of(seg.a.x, seg.b.x);
        const float x1 = st::max_of(seg.a.x, seg.b.x);
        const float w = x1 - x0;
        if (w < 1.0e-4f || x < x0 - 0.001f || x > x1 + 0.001f) continue;
        if (std::fabs(seg.b.y - seg.a.y) > w) continue;   // steeper than 45 degrees: a wall
        const float k = st::clamp01((x - seg.a.x) / (seg.b.x - seg.a.x));
        const float y = seg.a.y + (seg.b.y - seg.a.y) * k;
        if (y > near_y + 0.40f || y < near_y - 0.60f) continue;
        const float d = std::fabs(y - near_y);
        if (d < best_d) {
            best_d = d;
            best = y;
        }
    }
    return best;
}

// The highest floor under x that is not above top_y: false when there is none (open air all the way down).
bool floor_below(const st::Collision* c, float x, float top_y, float& y_out) {
    bool found = false;
    if (c == nullptr) {
        return false;
    }
    for (const st::CollisionSegment& seg : c->segments) {
        if (seg.kind == st::SegmentKind::Barrier) continue;
        const float x0 = st::min_of(seg.a.x, seg.b.x);
        const float x1 = st::max_of(seg.a.x, seg.b.x);
        const float w = x1 - x0;
        if (w < 1.0e-4f || x < x0 - 0.001f || x > x1 + 0.001f) continue;
        if (std::fabs(seg.b.y - seg.a.y) > w) continue;
        const float k = st::clamp01((x - seg.a.x) / (seg.b.x - seg.a.x));
        const float y = seg.a.y + (seg.b.y - seg.a.y) * k;
        if (y > top_y) continue;
        if (!found || y > y_out) {
            y_out = y;
            found = true;
        }
    }
    return found;
}

// The floor a foot may use at x while she stands at feet_y: within a step's height of her own feet (a foot never
// reaches down a ledge or up a wall).
constexpr float foot_step = 0.22f;
float foot_ground(const st::Collision* c, float x, float feet_y) {
    return st::clamp_of(ground_at(c, x, feet_y), feet_y - foot_step, feet_y + foot_step);
}

// A curve through six values at u = 0, 0.2 .. 1 (Catmull-Rom).
float curve6(const std::array<float, 6>& k, float u) {
    const float x = st::clamp01(u) * 5.0f;
    std::int32_t i = static_cast<std::int32_t>(x);
    if (i > 4) i = 4;
    const float t = x - static_cast<float>(i);
    const float p0 = k[static_cast<std::size_t>(i > 0 ? i - 1 : 0)];
    const float p1 = k[static_cast<std::size_t>(i)];
    const float p2 = k[static_cast<std::size_t>(i + 1)];
    const float p3 = k[static_cast<std::size_t>(i < 4 ? i + 2 : 5)];
    return 0.5f * ((2.0f * p1) + (p2 - p0) * t + (2.0f * p0 - 5.0f * p1 + 4.0f * p2 - p3) * t * t +
                   (3.0f * p1 - p0 - 3.0f * p2 + p3) * t * t * t);
}

std::array<float, 6> mix6(const std::array<float, 6>& a, const std::array<float, 6>& b, float k) {
    std::array<float, 6> r = {};
    for (std::size_t i = 0; i < 6; ++i) r[i] = st::lerp(a[i], b[i], k);
    return r;
}

// ---- the air: poses keyed along the arc (never held: every step of a jump is a different shape) ----
// hip height, hip ahead (m), pitch, lumbar, thoracic, head; lead thigh, knee, foot; trail thigh, knee, foot;
// left arm swing, out, elbow; right arm swing, out, elbow; the pole (degrees); both hands on the pole (0 .. 1)
constexpr std::size_t air_values = 20;
using AirPose = std::array<float, air_values>;
struct AirKey {
    float u = 0.0f;            // where along the arc: 0 the take-off, 0.5 the top, 1 the ground
    AirPose pose = {};
};
constexpr std::size_t air_keys = 6;
using AirTable = std::array<AirKey, air_keys>;

// The pose at u: a curve through the keys with one slope at every key (no key is a corner, no key is a rest).
AirPose air_pose_at(const AirTable& t, float u) {
    std::size_t i = 0;
    while (i + 2 < air_keys && u > t[i + 1].u) ++i;
    const float span = st::max_of(t[i + 1].u - t[i].u, 1.0e-4f);
    const float x = st::clamp01((u - t[i].u) / span);
    const float x2 = x * x;
    const float x3 = x2 * x;
    const float h00 = 2.0f * x3 - 3.0f * x2 + 1.0f;
    const float h10 = x3 - 2.0f * x2 + x;
    const float h01 = -2.0f * x3 + 3.0f * x2;
    const float h11 = x3 - x2;
    AirPose r = {};
    for (std::size_t n = 0; n < air_values; ++n) {
        auto slope = [&t, n](std::size_t k) {
            const std::size_t a = k > 0 ? k - 1 : k;
            const std::size_t b = k + 1 < air_keys ? k + 1 : k;
            return (t[b].pose[n] - t[a].pose[n]) / st::max_of(t[b].u - t[a].u, 1.0e-4f);
        };
        r[n] = h00 * t[i].pose[n] + h10 * span * slope(i) + h01 * t[i + 1].pose[n] + h11 * span * slope(i + 1);
    }
    return r;
}

AirTable mix_tables(const AirTable& a, const AirTable& b, float k) {
    AirTable r = {};
    for (std::size_t i = 0; i < air_keys; ++i) {
        r[i].u = st::lerp(a[i].u, b[i].u, k);
        for (std::size_t n = 0; n < air_values; ++n) r[i].pose[n] = st::lerp(a[i].pose[n], b[i].pose[n], k);
    }
    return r;
}

// The take-off's squash: how deep on airborne step n (1 = the take-off step itself). It costs no input: the body
// has left already; the drawn pelvis stays low over feet that still hold the ground, then she opens out of it.
float squash_at(std::int32_t n) {
    constexpr std::array<float, 9> shape = {0.0f, 0.55f, 0.90f, 1.0f, 0.86f, 0.58f, 0.30f, 0.10f, 0.0f};
    return n >= 1 && n <= 8 ? shape[static_cast<std::size_t>(n)] : 0.0f;
}

// Off the ground the squash is anchored to the ground she leaves: how far the hips are below where they were on
// airborne step n (as a part of the dip), and how far she has let go of the ground for the pose's own height.
constexpr std::int32_t push_blend_from = 4;
constexpr std::int32_t push_blend_to = 12;
float dip_at(std::int32_t n) {
    constexpr std::array<float, 6> shape = {0.0f, 0.45f, 0.90f, 1.0f, 0.70f, 0.30f};
    return n >= 1 && n <= 5 ? shape[static_cast<std::size_t>(n)] : 0.0f;
}

// Seconds until her feet meet the floor, falling from `pos` at `vel` under gravity g: the floor under her now,
// or the higher one under where she will be by then. No floor in sight: `none`.
float seconds_to_ground(const st::Collision* c, st::Vec2 pos, st::Vec2 vel, float g, float none) {
    auto time_to = [&](float floor_y) {
        const float h = st::max_of(pos.y - floor_y, 0.0f);
        const float down = -vel.y;
        const float disc = down * down + 2.0f * g * h;
        return (-down + std::sqrt(st::max_of(disc, 0.0f))) / st::max_of(g, 1.0f);
    };
    float here = 0.0f;
    float t = none;
    if (floor_below(c, pos.x, pos.y + 0.02f, here)) t = st::min_of(time_to(here), none);
    float there = 0.0f;
    if (floor_below(c, pos.x + vel.x * t, pos.y + 0.02f, there)) {
        const float t2 = st::min_of(time_to(there), none);
        if (t2 < t) t = t2;
    }
    return t;
}

// The smallest contact time of foot i at or after `after` (foot 0 lands on whole cycles, foot 1 on halves).
float next_contact(std::int32_t i, float after) {
    const float off = i == 0 ? 0.0f : 0.5f;
    return std::ceil(after - off) + off;
}

// ---- spring chains (cloth and hair) ----
struct ChainLook {
    float link = 0.1f;         // metres between its points
    float drag = 0.95f;        // of its velocity kept each step (the air's drag)
    float stiff = 0.5f;        // how hard a link holds its length each pass (soft: the cloth gives)
    float straight = 0.02f;    // how hard a point is pulled into the line of the two before it
    float hang = 0.0f;         // how hard it is pulled toward hanging straight from the point before
    float flutter = 0.0f;      // m/s^2 of the wake's flutter at a run
    float weight = 1.0f;       // x gravity (heavier: it swings down sooner; hair is heavy, a scarf is not)
    float carry = 0.0f;        // the part of its anchor's change of speed it takes at once (the body's starts and
                               // stops are game-quick: a chain left wholly to itself would be whipped about)
    float follow = 0.0f;       // each step its speed goes this part of the way to its anchor's (it lies on her: hair
                               // and cloth swing, they do not float)
    float squeeze = 1.0f;      // how hard a link resists being pushed together, of `stiff` (1: as hard as it resists
                               // a pull; less: pushed, it gives, down to 0.6 of its length: a braid dragged down by
                               // her head and then stopped folds and falls, it never stands on its root like a stick)
    float topple = 0.0f;       // on the ground nothing holds up a part of it that is above its root: there it weighs
                               // this much more, and `follow` no longer slows its fall (in the air her own fall
                               // is faster than any hair's: it streams up behind her, and this is 0)
    float pace = 0.0f;         // the most it moves in a step of its own (m; 0: no limit): hair through the air at
                               // rest comes round, it never cracks like a whip
    std::int32_t passes = 3;
};

// A surface a chain must stay off: segments with a radius; the chain keeps to `dir` (+1: toward +x, -1: toward
// -x) of every segment at its own height.
struct BoundSeg {
    st::Vec2 a;
    st::Vec2 b;
    float r = 0.0f;
};

struct Bound {
    std::array<BoundSeg, 8> seg = {};
    std::int32_t n = 0;
    float dir = 0.0f;          // 0: no bound
    float most = 1.0f;         // the most a pass may move a point (a cloth on the wrong side is combed back, never jumped)
    void add(st::Vec3 a, st::Vec3 b, float r) {
        if (n < 8) {
            seg[static_cast<std::size_t>(n)] = BoundSeg{st::Vec2{a.x, a.y}, st::Vec2{b.x, b.y}, r};
            ++n;
        }
    }
};

// How far p is on the wrong side of the bound at its height (> 0: inside her), and how fully the bound holds there
// (`hold`: 1 well inside its heights, falling to 0 at its upper and lower ends, so that a point crossing an end is
// never thrown).
float bound_depth(const Bound& bound, st::Vec2 p, float& hold) {
    hold = 0.0f;
    if (bound.dir == 0.0f) return 0.0f;
    constexpr float edge = 0.06f;
    bool any = false;
    float limit = 0.0f;
    for (std::int32_t i = 0; i < bound.n; ++i) {
        const BoundSeg& g = bound.seg[static_cast<std::size_t>(i)];
        const float lo = st::min_of(g.a.y, g.b.y) - g.r * 0.5f;
        const float hi = st::max_of(g.a.y, g.b.y) + g.r * 0.5f;
        if (p.y < lo || p.y > hi) continue;
        const float span = g.b.y - g.a.y;
        const float k = std::fabs(span) > 1.0e-4f ? st::clamp01((p.y - g.a.y) / span) : 0.5f;
        const float x = g.a.x + (g.b.x - g.a.x) * k + bound.dir * g.r;
        if (!any || (x - limit) * bound.dir > 0.0f) {
            limit = x;
            any = true;
        }
        hold = st::max_of(hold, st::clamp01(st::min_of(p.y - lo, hi - p.y) / edge));
    }
    return any ? (limit - p.x) * bound.dir : 0.0f;
}

void keep_off(const Bound& bound, st::Vec2& p, st::Vec2& prev) {
    float hold = 0.0f;
    const float depth = bound_depth(bound, p, hold);
    if (depth > 0.0f && hold > 0.0f) {
        // moved out as a correction of place: the surface moves with her, so the point's own speed is kept
        const float move = bound.dir * st::min_of(depth, bound.most) * hold;
        p.x += move;
        prev.x += move * 0.85f;
    }
}

void hang_chain(st::Vec2* p, st::Vec2* prev, std::int32_t n, st::Vec2 anchor, st::Vec2 rest, float link) {
    for (std::int32_t i = 0; i < n; ++i) {
        const float k = static_cast<float>(i) * link;
        p[i] = st::Vec2{anchor.x + rest.x * k, anchor.y + rest.y * k};
        prev[i] = p[i];
    }
}

// One step of a chain hanging from `anchor` (verlet: gravity, drag, soft links, a little stiffness, a bound).
// blow: a wind's push on it (m/s^2: a gust at rest; her own speed's wake is `wind`).
void step_chain(st::Vec2* p, st::Vec2* prev, std::int32_t n, st::Vec2 anchor, st::Vec2& drift, st::Vec2 rest, const ChainLook& look,
                const Bound& bound, float wake, float wind, float floor_y, st::Vec2 blow) {
    const st::Vec2 g{blow.x * step_s * step_s, (blow.y - 9.81f * look.weight) * step_s * step_s};
    const st::Vec2 moved = anchor - p[0];
    st::Vec2 push = (moved - drift) * look.carry;
    if (st::length(push) > 0.05f) push = st::Vec2{};   // she was placed (never reached: a reset hangs the chain anew)
    drift = moved;
    p[0] = anchor;
    prev[0] = anchor;
    for (std::int32_t i = 1; i < n; ++i) {
        st::Vec2 v = (p[i] - prev[i]) * look.drag + push;
        const float above = look.topple > 0.0f ? st::clamp01((p[i].y - anchor.y) / 0.12f) : 0.0f;
        const st::Vec2 to = moved - v;
        v.x += to.x * look.follow;
        v.y += to.y * look.follow * (to.y > 0.0f ? 1.0f - above : 1.0f);
        v.y += -9.81f * look.weight * step_s * step_s * look.topple * above;
        if (look.flutter > 0.0f && wind > 1.7f) {
            // the wake behind her moving body: a ripple across the chain, stronger the faster she goes (none at a
            // walk: cloth hangs and swings there)
            const float gust = st::clamp01((wind - 1.7f) / 3.1f);
            const float amp = look.flutter * gust * gust * step_s * step_s;
            const st::Vec2 along = st::normalized(p[i] - p[i - 1]);
            const float w = std::sin(wake * (1.0f + 0.21f * static_cast<float>(i)) + 1.9f * static_cast<float>(i));
            v = v + st::perp(along) * (amp * w * static_cast<float>(i));
        }
        if (look.pace > 0.0f) {
            const float fast = st::length(v);
            if (fast > look.pace) v = v * (look.pace / fast);
        }
        prev[i] = p[i];
        p[i] = p[i] + v + g;
    }
    for (std::int32_t pass = 0; pass < look.passes; ++pass) {
        for (std::int32_t i = 1; i < n; ++i) {
            if (look.hang > 0.0f) {
                const st::Vec2 want = p[i - 1] + rest * look.link;
                p[i] = p[i] + (want - p[i]) * look.hang;
            }
            if (look.straight > 0.0f && i >= 2) {
                const st::Vec2 want = p[i - 1] + (p[i - 1] - p[i - 2]);
                p[i] = p[i] + (want - p[i]) * look.straight;
            }
            const st::Vec2 d = p[i] - p[i - 1];
            const float len = st::length(d);
            if (len < 1.0e-5f || !std::isfinite(len)) {
                p[i] = p[i - 1] + rest * look.link;
            } else if (look.squeeze < 1.0f && len < look.link) {
                const float least = 0.6f * look.link;
                if (len < least) {
                    p[i] = p[i] + d * (look.stiff * (least - len) / len);
                } else {
                    p[i] = p[i] + d * (look.stiff * look.squeeze * (look.link - len) / len);
                }
            } else {
                p[i] = p[i] + d * (look.stiff * (look.link - len) / len);
            }
            keep_off(bound, p[i], prev[i]);
            if (p[i].y < floor_y) {
                prev[i].y += (floor_y - p[i].y) * 0.8f;
                p[i].y = floor_y;
                prev[i].x = st::lerp(prev[i].x, p[i].x, 0.3f);   // it drags on the ground
            }
        }
    }
}

bool chain_finite(const st::Vec2* p, std::int32_t n) {
    for (std::int32_t i = 0; i < n; ++i) {
        if (!std::isfinite(p[i].x) || !std::isfinite(p[i].y)) return false;
    }
    return true;
}

// ---- shapes ----
void put_bone(LabPart& q, std::int32_t id, LabShape shape, LabTint tint, st::Vec3 a, st::Vec3 b, float width, float depth, float z_bias) {
    float dx = b.x - a.x;
    float dy = b.y - a.y;
    float len = std::sqrt(dx * dx + dy * dy);
    const float least = st::max_of(width * 0.7f, 0.02f);
    st::Vec3 base = a;
    if (len < least) {
        // seen end on (a limb toward the camera): a short stub about its middle
        const st::Vec2 mid{0.5f * (a.x + b.x), 0.5f * (a.y + b.y)};
        st::Vec2 dir{0.0f, 1.0f};
        if (len > 1.0e-4f) dir = st::Vec2{dx / len, dy / len};
        base.x = mid.x - dir.x * least * 0.5f;
        base.y = mid.y - dir.y * least * 0.5f;
        dx = dir.x * least;
        dy = dir.y * least;
        len = least;
    }
    q.id = id;
    q.shape = shape;
    q.tint = tint;
    q.base = st::Vec3{base.x, base.y, 0.5f * (a.z + b.z) + z_bias};
    q.size = st::Vec3{width, len, depth};
    q.roll_deg = std::atan2(-dx, dy) / deg;
}

// The width a body mass shows to the camera: `sag` deep (along its forward), `lat` wide (along its side).
float seen_width(const Basis& b, float sag, float lat) {
    const float fx = b.f.x;
    const float sx = b.s.x;
    return std::sqrt(sag * sag * fx * fx + lat * lat * sx * sx + 1.0e-6f);
}

float seen_depth(const Basis& b, float sag, float lat) {
    const float fz = b.f.z;
    const float sz = b.s.z;
    return std::sqrt(sag * sag * fz * fz + lat * lat * sz * sz + 1.0e-6f);
}

}  // namespace figure_detail

// What the step's state of her body comes to (read once, used by every stage).
struct LabFigure::Situation {
    bool grounded = false;       // on her feet (not rolling)
    bool air = false;
    bool mantle = false;
    bool roll = false;
    bool void_cut = false;
    bool dash = false;           // the rework (ruling 31): the body's dash, on the ground or in the air
    std::int32_t mode = 0;       // 0 ground, 1 air, 2 mantle, 3 roll, 4 void cut, 5 dash
    float vx = 0.0f;
    float vy = 0.0f;
    float speed = 0.0f;          // |vx|
    float facing = 1.0f;
    bool reversing = false;      // on the ground, moving against her facing (the input turned her)
    bool took_off = false;
    std::int32_t takeoff_kind = 0;
    bool landed = false;
    float land_speed = 0.0f;
    bool land_hard = false;
    bool turn_skid = false;
    float run = 0.0f;            // 0 a walk .. 1 a run (by her eased speed)
    float sprint = 0.0f;         // 0 .. 1 above the run speed
    float stride = 0.7f;         // metres between footfalls at her speed (the body's own number)
    float duty = 0.6f;           // the part of a cycle a foot stays down
    float stance = 0.84f;        // metres she travels over a planted foot
    std::int32_t strike_phase = 0;   // 0 idle, 1 sweep, 2 gather, 3 plant
    bool flame = false;          // a flame passed on this step
    bool hard_recovery = false;  // a hard landing's recovery: she slides to a stop, folded
    bool anchored = false;       // the first steps of a jump off the ground: the hips are held to that ground
    st::Vec3 root;               // her feet
};

struct LabFigure::Rig {
    std::array<float, figure_channels> v = {};
};

void LabFigure::reset() {
    const FigureMeasures m = ms_;     // body stage 1: the figure's measures outlive a reset
    *this = LabFigure();
    ms_ = m;
}

FigureFrames LabFigure::frames() const {
    // the least rotation taking b's up onto the unit direction d, applied to all three of its axes
    auto align = [](const std::array<st::Vec3, 3>& b, st::Vec3 seg) {
        const float sl = st::length(seg);
        if (sl < 1.0e-6f) return b;
        const st::Vec3 d = seg * (1.0f / sl);
        const st::Vec3 u = b[1];
        const st::Vec3 ax = st::cross(u, d);
        const float sn = st::length(ax);
        const float cs = st::dot(u, d);
        if (sn < 1.0e-7f) return b;
        const st::Vec3 k = ax * (1.0f / sn);
        std::array<st::Vec3, 3> out = {};
        for (std::size_t i = 0; i < 3; ++i) {
            const st::Vec3 v = b[i];
            out[i] = v * cs + st::cross(k, v) * sn + k * (st::dot(k, v) * (1.0f - cs));
        }
        return out;
    };
    FigureFrames out;
    out.pelvis = align(pelvis_b_, sk_.waist - sk_.pelvis);
    out.waist = align(waist_b_, sk_.chest - sk_.waist);
    out.chest = align(chest_b_, sk_.neck - sk_.chest);
    out.head = align(head_b_, sk_.head - neck_top_);
    out.neck_top = neck_top_;
    return out;
}

void LabFigure::set_measures(const FigureMeasures& m) {
    *this = LabFigure();
    ms_ = m;
}

void LabFigure::write_parts(LabPose& out) const {
    out.count = part_count_;
    for (std::int32_t i = 0; i < part_count_ && i < lab_max_parts; ++i) {
        out.parts[static_cast<std::size_t>(i)] = parts_[static_cast<std::size_t>(i)];
    }
}

void LabFigure::advance(const FigureFrame& f) {
    if (f.body == nullptr || f.tuning == nullptr) {
        return;
    }
    Situation s;
    puff_ = FigurePuff{};
    read_situation(f, s);
    begin_yaw(s);
    step_feet(f, s);
    step_yaw(s);
    Rig t;
    pose_targets(f, s, t);
    // body stage 1: hip height and hip ahead from pass O's metres to her leg
    t.v[static_cast<std::size_t>(figure_detail::ch_hip_h)] *= ms_.leg_scale();
    t.v[static_cast<std::size_t>(figure_detail::ch_hip_x)] *= ms_.leg_scale();
    blend_channels(s, t);
    if (ready_) sk_ = raw_sk_;
    solve(f, s);
    raw_sk_ = sk_;
    settle_pops();
    if (f.hit_answer) {
        apply_move(f, s);   // pass O: the strike as a move (it takes the place of pass N's recoil layer)
    } else {
        apply_recoil(f, s);
    }
    apply_vault_flight(f, s);
    step_chains(f, s);
    emit_parts(f, s);
    prev_pos_ = f.body->pos;
    prev_vel_ = f.body->vel;
    last_root_ = s.root;
    last_facing_ = s.facing;
    last_grounded_ = s.grounded;
    last_roll_ = s.roll;
    held_steps_ = 0;
    prev_phase_ = s.mode;
    prev_speed_ = s.speed;
    ++age_;
    ready_ = true;
}

// -------------------------------------------------------------------------------------------------
// Her state
// -------------------------------------------------------------------------------------------------
void LabFigure::read_situation(const FigureFrame& f, Situation& s) {
    using figure_detail::spring_to;
    using figure_detail::step_s;
    const st::BodyMotion& b = *f.body;
    const st::FeelBody& p = f.tuning->p;
    s.grounded = b.phase == st::BodyPhase::Grounded;
    s.air = b.phase == st::BodyPhase::Airborne;
    s.mantle = b.phase == st::BodyPhase::Mantle;
    s.roll = b.phase == st::BodyPhase::Roll;
    s.void_cut = b.phase == st::BodyPhase::VoidCut;
    s.dash = b.phase == st::BodyPhase::Dash;
    // (the rework, ruling 31: a dash is a state of its own, 5; before, it fell into 4, the void cut's key)
    s.mode = s.grounded ? 0 : (s.air ? 1 : (s.mantle ? 2 : (s.roll ? 3 : (s.dash ? 5 : 4))));
    s.vx = b.vel.x;
    s.vy = b.vel.y;
    s.speed = std::fabs(b.vel.x);
    s.facing = b.facing < 0 ? -1.0f : 1.0f;
    s.reversing = s.grounded && s.vx * s.facing < -0.2f;
    s.hard_recovery = s.grounded && b.recovery_left > 0 && b.recovery_class == st::LandingClass::Hard;
    s.root = st::Vec3{b.pos.x, b.pos.y, f.collision != nullptr ? f.collision->plane_z : 0.0f};
    if (f.events != nullptr) {
        for (std::int32_t i = 0; i < f.events->count; ++i) {
            const st::BodyEvent& e = f.events->items[static_cast<std::size_t>(i)];
            if (e.kind == st::BodyEventKind::TookOff) {
                s.took_off = true;
                s.takeoff_kind = static_cast<std::int32_t>(e.detail);
            } else if (e.kind == st::BodyEventKind::Landed) {
                s.landed = true;
                s.land_speed = e.speed;
                s.land_hard = e.detail != static_cast<std::uint8_t>(st::LandingClass::Light);
            } else if (e.kind == st::BodyEventKind::TurnSkid) {
                s.turn_skid = true;
            }
        }
    }
    if (f.strike != nullptr) {
        s.strike_phase = f.strike->phase == st::StrikePhase::Sweep ? 1 : (f.strike->phase == st::StrikePhase::Gather ? 2 : (f.strike->phase == st::StrikePhase::Plant ? 3 : 0));
        if (s.strike_phase != 1 || f.strike->phase_steps <= 1) contact_k_ = 0;
        if (s.strike_phase == 1 && f.strike->connected && contact_k_ == 0) contact_k_ = st::max_of(f.strike->phase_steps, 1);
    } else {
        contact_k_ = 0;
    }
    // pass M-2: the vault's silhouettes (FigureFrame::vault_step; 0 when the breath's layer is off). From the pivot on
    // she is drawn off the ground, swung up over the planted pole (the body underneath runs on the ground until the
    // release: the drawing's lift is let down as the real flight takes over)
    heat_ = f.heat;
    if (f.vault_step > 0) {
        s.strike_phase = 4;
        const float k = static_cast<float>(f.vault_step);
        vault_lift_ = figure_detail::approach(vault_lift_, 0.36f * st::smoothstep(9.0f, 30.0f, k), 0.03f);
        if (f.vault_step > 9 && s.grounded) {
            s.grounded = false;
            s.air = true;
            s.mode = 1;
        }
    } else {
        vault_lift_ = figure_detail::approach(vault_lift_, 0.0f, 0.014f);
    }
    s.root.y += vault_lift_;
    if (f.strike_events != nullptr) {
        for (std::int32_t i = 0; i < f.strike_events->count; ++i) {
            const st::StrikeEvent& e = f.strike_events->items[static_cast<std::size_t>(i)];
            if (e.kind == st::StrikeEventKind::Contact &&
                (e.contact == st::StrikeContact::FlameGives || e.contact == st::StrikeContact::PoleTakesCopy ||
                 e.contact == st::StrikeContact::PoleTakesFromYounger)) {
                s.flame = true;
            }
        }
    }
    if (!ready_) {
        prev_pos_ = b.pos;
        prev_vel_ = b.vel;
        prev_phase_ = s.mode;
        prev_speed_ = s.speed;
        speed_.x = s.speed;
        moving_.x = (s.grounded && s.speed > 0.05f) ? 1.0f : 0.0f;
        travel_ = s.facing;
        fall_from_ = b.pos.y;
        weight_.x = weight_target_;   // she begins in a stance, not on the way to one
    }
    // her facing changed while she stood: an about-face at rest (pass L2: a step round, never a spin). The body
    // itself only twitches (a tap of the stick is the one way it turns): for these steps that twitch is no walk
    if (ready_ && s.grounded && s.facing != facing_was_ && ground_state_ == figure_detail::ground_stand && speed_.x < 0.8f) {
        about_age_ = 0;
        about_from_ = yaw_.x;
        staff_from_ = staff_at_;
        about_staff_z_ = staff_z_;
        brake_staff_ = false;   // (a staff dug in at a stop is taken round with her like any other: it is never left leaning across her)
    }
    const float go_speed = about_age_ < 48 ? 1.0f : 0.05f;   // how fast she must be for it to count as going (a tap's twitch reaches 0.9 m/s)
    if (std::fabs(s.vx) > go_speed) {
        travel_ = s.vx > 0.0f ? 1.0f : -1.0f;
    }
    // her acceleration along the ground, and the lean it gives (forward when she speeds up, back when she
    // brakes, deep into a turn); a spring that overshoots a little, so a stop rocks back and settles
    const bool was_ground = prev_phase_ == 0;
    const float raw = (ready_ && s.grounded && was_ground) ? (s.vx - prev_vel_.x) / step_s : 0.0f;
    spring_to(accel_, raw, 60.0f, 1.0f);
    // (a stop is a brace she chooses, never a pitch backward: pass L2. There the lean her braking gives is small. The
    // rework's stop takes half her speed on its first step: the release itself counts as stopping, or that one step's
    // braking would pitch her trunk back at a stroke before the brace begins)
    const bool releasing = s.grounded && f.move == 0.0f && s.speed < prev_speed_ && prev_speed_ >= 2.5f && !s.reversing;
    const bool stopping = ground_state_ == figure_detail::ground_skid || stop_age_ < 30 || releasing;
    const float cap = s.reversing || brake_.x > 0.3f ? 0.36f : (stopping ? 0.06f : 0.19f);
    float lean_target = st::clamp_of(accel_.x * 0.0042f, -cap, cap);
    if (!s.grounded) lean_target = 0.0f;
    if (s.grounded && pivot_age_ < 44) {
        // a plant and pivot: she leans into the new way from the first step of the brake (back against her speed
        // while she still faces the old way: the brake; banked into the turn while she stands square: the pivot;
        // forward as she drives out of it), each beat long enough to be seen (pass L2)
        const float t = static_cast<float>(pivot_age_);
        const float k = st::smoothstep(-1.0f, 4.0f, t) * (1.0f - st::smoothstep(22.0f, 36.0f, t)) * st::smoothstep(2.0f, 4.4f, pivot_speed_);
        // (square to the camera she stands nearly upright between her feet: both stay within her legs' reach while
        // the body carries her across; then she leans into the drive)
        // (the rework: the body is round in 4 steps and away the new way at 6 m/s, 5 cm a step, so whatever the lean adds
        // to her hips comes on top of that: the brake's lean is 0.20, not pass L2's 0.36, and the drive's comes over 13
        // steps, not 9.5; her hips never cover more than 7.5 cm in a step)
        const float much = 0.20f - 0.10f * st::smoothstep(6.0f, 10.5f, t) + 0.30f * st::smoothstep(17.0f, 30.0f, t);
        lean_target = st::lerp(lean_target, -turn_dir_ * much, k);
        spring_to(lean_, lean_target, 46.0f, 0.7f);
    } else {
        // (a start from rest tips her forward from its first step: the lean answers faster there)
        const bool starting = s.grounded && start_dist_ < 0.6f && s.vx * s.facing > 0.05f && accel_.x * s.facing > 6.0f;
        spring_to(lean_, lean_target, (s.reversing || brake_.x > 0.3f) ? 34.0f : (starting ? 38.0f : 20.0f), 0.55f);
    }
    if (s.grounded) {
        spring_to(speed_, s.speed, 14.0f, 1.0f);
    }
    // (she is in her stride as soon as she goes: a start is a push from its first step, never a stand that slides)
    const bool going = s.grounded && s.speed > go_speed && !s.hard_recovery;
    spring_to(moving_, going ? 1.0f : 0.0f, going ? 44.0f : 20.0f, 1.0f);
    s.run = st::smoothstep(1.9f, 3.6f, speed_.x);
    s.sprint = st::clamp01((speed_.x - p.run_speed) / st::max_of(p.run_cap_bonus_max, 0.1f));
    const float k = st::clamp01(st::inverse_lerp(p.walk_speed, p.run_speed, s.speed));
    s.stride = st::max_of(st::lerp(p.footstep_walk_stride, p.footstep_run_stride, k), 0.2f) * (1.0f + 0.08f * f.heat);   // pass M-2: heat lengthens it
    // how far she travels over a planted foot (walking 0.84 m of a 1.4 m cycle, running 0.775 m of 2.5 m, the
    // sprint 0.65 m; the first strides push a little longer), and the part of the cycle that is at her speed now
    s.stance = st::lerp(0.84f, 0.775f, s.run) - 0.125f * s.sprint + 0.06f * drive_.x * s.run;
    // body stage 1 (items 6-8): what a planted foot covers is in pass O's metres; a shorter leg covers it in
    // proportion (more of her cycle in the air, the hip not lowered to reach)
    s.stance *= ms_.leg_scale();
    s.duty = st::clamp_of(s.stance / (2.0f * s.stride), 0.22f, 0.68f);
    // a step up or down (garden steps) is climbed over a few steps: her feet stay exact, the pelvis follows
    if (ready_ && s.grounded && was_ground) {
        const float dy = b.pos.y - prev_pos_.y;
        if (std::fabs(dy) > 0.02f && std::fabs(dy) < 0.35f) root_lift_.x -= dy;
    }
    spring_to(root_lift_, 0.0f, 34.0f, 1.0f);
    // the airborne stretch: what kind, how it began
    if (s.took_off) {
        const bool spring = s.takeoff_kind == static_cast<std::int32_t>(st::TakeoffKind::Launch);
        const bool walked = s.takeoff_kind == static_cast<std::int32_t>(st::TakeoffKind::WalkOff);
        const bool dbl = s.takeoff_kind == static_cast<std::int32_t>(st::TakeoffKind::DoubleJump);
        air_kind_ = walked ? 1 : ((spring || dbl) ? 2 : 0);
        run_jump_ = st::smoothstep(1.2f, 3.4f, std::fabs(b.vel.x));
        air_v0_ = st::max_of(b.vel.y, 2.0f);
        fall_from_ = b.pos.y;
        takeoff_y_ = b.pos.y;
        launch_ground_ = !dbl && (prev_phase_ == 0);
        launch_floor_ = prev_pos_.y;
        // (her hips as the pose had them: what they had come down to reach a planted foot goes on being taken off
        // below, and fades there; counted twice it dropped her a hand's breadth on the take-off step)
        launch_hip_ = sk_.hip_height + sink_;
        air_u_ = walked ? 0.5f : 0.0f;
        apex_steps_ = 0;
        push_steps_ = 0;
        if (dbl) {
            // Mid-air double jump: kick the opposite knee high into a fresh athletic spring leap
            lead_ = 1 - lead_;
        } else if (!spring && !walked) {
            // a jump off the ground: the foot that holds the ground pushes her off and trails; the free leg's knee
            // drives up and leads (and lands first). Both down (standing): both push, the one ahead leads.
            bool on0 = feet_[0].planted && !feet_[0].sliding;
            bool on1 = feet_[1].planted && !feet_[1].sliding;
            launch_ground_ = launch_ground_ && ready_;
            if (launch_ground_ && !on0 && !on1 && !feet_[0].sliding && !feet_[1].sliding) {
                // she left in the run's flight: the foot that was about to land comes down now and is the one she
                // pushes off; or the one that had only just left the ground still is
                std::int32_t pick = -1;
                if (feet_[0].swing_kind == figure_detail::swing_gait && feet_[1].swing_kind == figure_detail::swing_gait) {
                    const std::int32_t late = feet_[0].swing_u >= feet_[1].swing_u ? 0 : 1;
                    if (feet_[static_cast<std::size_t>(late)].swing_u >= 0.86f) {
                        pick = late;
                    } else if (feet_[static_cast<std::size_t>(1 - late)].swing_u <= 0.12f) {
                        pick = 1 - late;
                    }
                }
                if (pick >= 0) {
                    // (planted where it is: the plant is the flat ankle's ground point, which for a foot on its ball
                    // or its heel lies behind or ahead of the ankle as it is now)
                    const FigureFoot& ft = feet_[static_cast<std::size_t>(pick)];
                    const float pt = ft.pitch;
                    const float off = pt < 0.0f ? figure_detail::ball_fwd * (1.0f - std::cos(pt)) - ms_.ankle_h * std::sin(pt)
                                                : -figure_detail::heel_back * (1.0f - std::cos(pt)) - ms_.ankle_h * std::sin(pt);
                    const float flat_x = ft.ankle.x - std::cos(yaw_.x) * off;
                    plant_foot(f, pick, st::clamp_of(flat_x, prev_pos_.x - 0.6f, prev_pos_.x + 0.5f), ft.ankle.z);
                    on0 = pick == 0;
                    on1 = pick == 1;
                }
            }
            if (on0 != on1) {
                lead_ = on0 ? 1 : 0;
            } else {
                lead_ = (feet_[0].ankle.x - feet_[1].ankle.x) * travel_ >= 0.0f ? 0 : 1;
            }
            if (launch_ground_) push_steps_ = 7;
        } else if (walked && launch_ground_ && ready_) {
            // she walks off an edge: the foot that stands on it stays there for a moment while the other reaches
            // down into the drop (the body itself hangs at the brink for a tenth of a second: the coyote's grace)
            const bool on0 = feet_[0].planted && !feet_[0].sliding;
            const bool on1 = feet_[1].planted && !feet_[1].sliding;
            if (on0 != on1) lead_ = on0 ? 1 : 0;
            push_steps_ = 9;
        }
    } else if (s.air && prev_phase_ != 1) {
        // in the air without a take-off event of this step (placed there): a fall
        air_kind_ = 1;
        fall_from_ = b.pos.y;
        takeoff_y_ = b.pos.y;
        launch_ground_ = false;
        air_u_ = 0.5f;
        apex_steps_ = 0;
        push_steps_ = 0;
    }
    if (s.air) {
        fall_from_ = st::max_of(fall_from_, b.pos.y);
        // where she is along the arc: rising, by what is left of the launch's speed; coming down, by the time gone
        // since the top against the time still to the ground (so the legs reach for a floor that is really there)
        float u = air_u_;
        if (s.vy > 0.0f && apex_steps_ == 0 && air_kind_ != 1) {
            u = 0.5f * (1.0f - st::clamp01(s.vy / st::max_of(air_v0_, 1.0f)));
        } else {
            ++apex_steps_;
            const float left = figure_detail::seconds_to_ground(f.collision, b.pos, b.vel, p.fall_gravity, 0.75f) / step_s;
            const float gone = static_cast<float>(apex_steps_);
            u = 0.5f + 0.5f * gone / st::max_of(gone + left, 1.0f);
        }
        air_u_ = st::clamp_of(u, air_u_, st::min_of(air_u_ + 0.045f, 1.0f));
        // (a plant or a gather in those first steps takes her off the ground's hold: the pole's pose is its own)
        if (s.strike_phase >= 2 || f.release_age < 4) launch_ground_ = false;   // (pass M-2: a vault's release flies from the pole)
        s.anchored = ready_ && launch_ground_ && air_kind_ == 0 && b.air_steps <= figure_detail::push_blend_to;
    } else {
        push_steps_ = 0;
    }
    // the landing: the fold is a spring kicked by the impact; its depth is the body's own pelvis drop
    if (s.landed) {
        // (the body's own number is the fold's measure; the drawn body goes half as deep again and takes its time:
        // down in a tenth of a second, up again through the next half second, the rule's recovery long over)
        // (landing at a run her speed carries her on: the fold is shallower and she is out of it within a stride)
        land_hard_ = s.land_hard && s.grounded;
        const float flow = st::smoothstep(1.2f, 3.6f, s.speed);
        // (pass N's round 2 halved this fold inside a breath and took her hand off the stone; its own jury then called
        // the long line's end flat ("she just stands there") and preferred the deep landing, so the director put the
        // full fold and the hand back at the merge. The landing's pose is pass O's work.)
        const float drop = st::landing_pelvis_drop(p, s.land_speed) * (land_hard_ ? 1.0f : st::lerp(1.5f, 0.95f, flow));
        crouch_omega_ = land_hard_ ? 13.0f : st::lerp(13.5f, 17.5f, flow);
        crouch_zeta_ = land_hard_ ? 0.8f : 0.55f;             // (a light landing comes up a little past standing, and settles)
        const float peak = land_hard_ ? 0.283f : 0.521f;      // of v0 / omega that the fold reaches
        crouch_.v += drop * crouch_omega_ / peak;
        exert_ = st::min_of(exert_ + (land_hard_ ? 0.30f : 0.06f), 1.0f);
        land_age_ = 0;
    } else if (land_age_ < 1000) {
        ++land_age_;
    }
    spring_to(crouch_, 0.0f, crouch_omega_, crouch_zeta_);
    // (round 2, the breath's style: the hand to the stone is left out: with the fold it drew her as a heap)
    spring_to(hand_down_, (land_hard_ && s.grounded && land_age_ < 30 && s.speed < 2.5f) ? 1.0f : 0.0f, land_age_ < 30 ? 30.0f : 16.0f, 1.0f);
    if (land_age_ >= 30) land_hard_ = false;
}

// Her facing is a yaw that is never wrapped: a turn adds or takes half a turn, by its sense. A change of facing
// goes the shorter way round from where her hips are now; from a clean profile that is through the front (her
// face passes the camera). A plant and pivot at speed decides its own sense (step_feet): the foot that plants is
// her OUTSIDE foot, so she opens toward her free leg.
void LabFigure::begin_yaw(const Situation& s) {
    using figure_detail::pi;
    using figure_detail::two_pi;
    if (!ready_) {
        yaw_base_ = s.facing < 0.0f ? pi : 0.0f;
        turn_from_ = yaw_base_;
        facing_was_ = s.facing;
        flipped_ = false;
        // she begins in a stance, turned out, when she begins at rest
        turnout_ = FigureSpring{(s.grounded && s.speed < 0.05f) ? 1.0f : 0.0f, 0.0f};
        stance_lead_ = s.facing < 0.0f ? 1 : 0;
        yaw_goal_ = yaw_base_ - s.facing * figure_detail::turn_out * turnout_.x;
        yaw_ = FigureSpring{yaw_goal_, 0.0f};
        yaw_chest_ = FigureSpring{yaw_base_ - s.facing * figure_detail::turn_out * figure_detail::turn_out_chest * turnout_.x, 0.0f};
        yaw_head_ = FigureSpring{yaw_base_ - s.facing * figure_detail::turn_out * figure_detail::turn_out_head * turnout_.x, 0.0f};
        return;
    }
    flipped_ = s.facing != facing_was_;
    if (flipped_) {
        facing_was_ = s.facing;
        const float old_base = yaw_base_;
        if (turn_age_ < 30) {
            // a second change of mind inside a pivot: back the way she came
            yaw_base_ = turn_from_;
        } else {
            const float up = old_base + pi;
            const float down = old_base - pi;
            const float du = std::fabs(up - yaw_.x);
            const float dd = std::fabs(down - yaw_.x);
            if (std::fabs(du - dd) < 0.12f) {
                yaw_base_ = old_base + s.facing * pi;   // through the front
            } else {
                yaw_base_ = du < dd ? up : down;
            }
        }
        turn_from_ = old_base;
        turn_age_ = 1000;
    }
    // (kept small: many turns one way round would otherwise grow it without bound)
    if (std::fabs(yaw_base_) > 3.0f * two_pi) {
        const float shift = yaw_base_ > 0.0f ? -2.0f * two_pi : 2.0f * two_pi;
        yaw_base_ += shift;
        turn_from_ += shift;
        yaw_goal_ += shift;
        yaw_.x += shift;
        yaw_chest_.x += shift;
        yaw_head_.x += shift;
        for (FigureFoot& ft : feet_) {
            ft.yaw += shift;
            ft.yaw_from += shift;
            ft.yaw_to += shift;
        }
    }
}

void LabFigure::step_yaw(const Situation& s) {
    using figure_detail::spring_to;
    if (!ready_) {
        return;
    }
    // at rest she stands turned a little toward the camera (her hips most, her chest less, her head hardly: she
    // looks along the lane): both arms show, and a shift of weight is seen, not only measured. Moving, striking,
    // braced or folded she is in profile.
    const bool rest = s.grounded && ground_state_ == figure_detail::ground_stand && s.speed < (about_age_ < 48 ? 1.0f : 0.05f) && s.strike_phase == 0 &&
                      flourish_left_ <= 0 && !s.hard_recovery && hand_down_.x < 0.2f && skid_.x < 0.55f && crouch_.x < 0.07f;
    spring_to(turnout_, rest ? 1.0f : 0.0f, rest ? 7.5f : 24.0f, rest ? 0.8f : 1.0f);
    // (the staff across her shoulders is a thing to see from the front: for that act she turns further to the camera)
    const float out = -s.facing * (figure_detail::turn_out + 0.30f * yoke_) * turnout_.x;
    yaw_goal_ = yaw_base_ + out;
    if (turn_age_ < 52) {
        // a plant and pivot in three beats (pass L2): her hips keep their old profile through the brake, come a
        // quarter round, stand square to the camera for the pivot (her front or her back: one clean view), and
        // come the last quarter round into the drive. Her chest is a little ahead of them; her head leads: it
        // looks the new way while her hips still stand square (it is held to the chest's reach by her neck)
        const float t = static_cast<float>(turn_age_);
        const float span = yaw_base_ - turn_from_;
        // (the body itself is away the new way within twenty steps and takes the braking foot's ground from under
        // it: so the brake is the first eight steps, the quarter turn the next four or five, and she stands square
        // from the eleventh to the twentieth: two cells of a strip each)
        auto way = [](float u) { return 0.5f * st::smoothstep(5.5f, 10.5f, u) + 0.5f * st::smoothstep(20.0f, 27.5f, u); };
        spring_to(yaw_, turn_from_ + span * way(t) + out, 130.0f, 1.0f);
        spring_to(yaw_chest_, turn_from_ + span * way(t + 1.0f) + out * figure_detail::turn_out_chest, 110.0f, 1.0f);
        spring_to(yaw_head_, turn_from_ + span * st::smoothstep(3.0f, 11.0f, t) + out * figure_detail::turn_out_head, 60.0f, 1.0f);
        ++turn_age_;
    } else {
        // the head turns first, the chest follows, the pelvis last (a turn out of a stand takes a quarter of a
        // second: her arms and the staff come round with her, they are never whipped)
        float head_goal = yaw_base_ + out * figure_detail::turn_out_head;
        float chest_goal = yaw_base_ + out * figure_detail::turn_out_chest;
        if (s.grounded && ground_state_ == figure_detail::ground_stand) {
            // (standing, the turn is her feet's: her chest leads her hips by a hand, her head her chest by a look;
            // they never spin round ahead of feet that have yet to step)
            chest_goal = st::clamp_of(chest_goal, yaw_.x - 0.50f, yaw_.x + 0.50f);
            head_goal = st::clamp_of(head_goal, yaw_chest_.x - 0.85f, yaw_chest_.x + 0.85f);
        }
        spring_to(yaw_head_, head_goal, 46.0f, 1.0f);
        spring_to(yaw_chest_, chest_goal, 29.0f, 0.9f);
        // a planted foot keeps its direction until it lifts (pass L2): standing, her hips turn over her feet only
        // as far as hips do; a turn beyond that waits for her feet to step round (step_feet), one at a time
        float goal = yaw_goal_;
        if (s.grounded && ground_state_ == figure_detail::ground_stand) {
            constexpr float hip_reach = 0.80f;
            float lo = 0.0f;
            float hi = 0.0f;
            bool any = false;
            for (const FigureFoot& ft : feet_) {
                if (!ft.planted || ft.sliding) continue;
                lo = any ? st::min_of(lo, ft.yaw) : ft.yaw;
                hi = any ? st::max_of(hi, ft.yaw) : ft.yaw;
                any = true;
            }
            if (any) goal = st::clamp_of(goal, lo - hip_reach, hi + hip_reach);
        }
        spring_to(yaw_, goal, 22.0f, 0.95f);
    }
    if (pivot_age_ < 1000) ++pivot_age_;
    if (about_age_ < 1000) ++about_age_;
}

// -------------------------------------------------------------------------------------------------
// The feet
// -------------------------------------------------------------------------------------------------
void LabFigure::plant_foot(const FigureFrame& f, std::int32_t i, float x, float z) {
    FigureFoot& ft = feet_[static_cast<std::size_t>(i)];
    ft.planted = true;
    ft.sliding = false;
    // on ground she can stand on: beside a ledge's edge or a wall's top the foot comes in toward her own feet
    const float feet_y = f.body->pos.y;
    for (std::int32_t tries = 0; tries < 6; ++tries) {
        const float g = figure_detail::ground_at(f.collision, x, feet_y);
        if (std::fabs(g - feet_y) <= figure_detail::foot_step) break;
        x = st::lerp(x, f.body->pos.x, 0.4f);
    }
    ft.plant_x = x;
    ft.plant_y = figure_detail::foot_ground(f.collision, x, feet_y);
    ft.plant_z = z;
    ft.contact_at = cycle_;
    ft.swing_kind = figure_detail::swing_gait;
    ft.swing_len = 0;
    ft.swing_steps = 0;
    ft.air_steps = 0;
    ft.skid = 0.0f;
    ft.fresh = true;
    ft.swing_u = 1.0f;
}

void LabFigure::begin_timed_swing(std::int32_t i, float to_x, std::int32_t steps, float lift, std::int32_t kind) {
    FigureFoot& ft = feet_[static_cast<std::size_t>(i)];
    ft.from = ft.ankle;
    ft.from_ground = st::min_of(ft.planted ? ft.plant_y : ft.from_ground, ft.ankle.y - ms_.ankle_h);
    ft.planted = false;
    ft.sliding = false;
    ft.swing_kind = kind;
    ft.swing_steps = 0;
    // as quick as asked, but never faster than a leg goes (a foot far behind her takes its time to come through)
    const float to_world = kind == figure_detail::swing_place ? prev_pos_.x + to_x : to_x;
    const std::int32_t least = static_cast<std::int32_t>(std::fabs(to_world - ft.ankle.x) / 0.075f + 0.5f);
    ft.swing_len = st::clamp_of(st::max_of(steps, least), 1, 16);
    ft.swing_u = 0.0f;
    ft.swing_to = to_x;
    ft.swing_lift = lift;
    ft.swing_pitch = 0.0f;
    ft.pitch_from = ft.pitch;
    ft.yaw_from = ft.yaw;
    ft.yaw_to = ft.yaw;
}

// The gait begins: the cycle is set so that foot `first` lifts now; the other stands. first_step 0: it lands on
// the body's own next footstep (after a landing). first_step > 0: from rest, and out of a turn, the first step is
// a short, quick one of about that part of a cycle (no long first stride with a foot hanging in the air), and
// the cycle is drawn to the body's footsteps over the strides that follow. either_foot: she may as well begin
// with the other foot (from rest): the foot and the moment nearest to the body's own next footsteps are taken,
// so that little is left to draw in.
void LabFigure::start_cycle(const FigureFrame& f, const Situation& s, std::int32_t first, float first_step, bool either_foot) {
    // a foot already in the air (coming down from a mantle, a landing's quick step) takes the first step: the one
    // on the ground carries her
    if (feet_[static_cast<std::size_t>(1 - first)].planted != feet_[static_cast<std::size_t>(first)].planted) {
        if (feet_[static_cast<std::size_t>(first)].planted) first = 1 - first;
        either_foot = false;
    }
    const bool from_rest = first_step > 0.0f;
    const st::BodyMotion& b = *f.body;
    const float len = 2.0f * s.stride;
    const std::int32_t body_foot = b.next_foot == 0 ? 0 : 1;
    const float body_next = (s.stride - b.stride_acc) / len;   // the body's next footstep (foot body_foot), in cycles from now
    float t = body_next + (body_foot != first ? 0.5f : 0.0f);
    if (from_rest) {
        // (the body's footsteps come every half cycle; the first footfall is put as near one of them as a short
        // first step allows, whichever foot it is)
        const float lo = 0.8f * first_step;
        const float hi = 1.1f * first_step;
        auto miss = [lo, hi](float v) { return v < lo ? lo - v : (v > hi ? v - hi : 0.0f); };
        t = body_next;
        if (miss(body_next - 0.5f) < miss(t)) t = body_next - 0.5f;
        if (miss(body_next + 0.5f) < miss(t)) t = body_next + 0.5f;
        t = st::clamp_of(t, lo, hi);
        (void)either_foot;
    } else {
        t = st::clamp_of(t, 0.30f, 0.62f);
    }
    const float off = first == 0 ? 0.0f : 0.5f;
    cycle_ = 4.0f + figure_detail::frac(off - t);
    const float land = cycle_ + t;
    for (std::int32_t i = 0; i < 2; ++i) {
        FigureFoot& ft = feet_[static_cast<std::size_t>(i)];
        if (i == first) {
            if (ft.planted || ft.swing_kind != figure_detail::swing_gait) {
                ft.from = ft.ankle;
                ft.from_ground = ft.planted ? ft.plant_y : ft.from_ground;
                ft.pitch_from = ft.pitch;
                ft.yaw_from = ft.yaw;
            }
            ft.planted = false;
            ft.sliding = false;
            ft.swing_u = 0.0f;
            ft.arc = 1.0f;
            ft.swing_kind = figure_detail::swing_gait;
            ft.lift_at = cycle_;
            ft.land_at = land;
        } else {
            if (!ft.planted) {
                plant_foot(f, i, ft.ankle.x, ft.ankle.z);
            }
            ft.sliding = false;
            ft.contact_at = st::min_of(land - 0.5f, cycle_);   // its stance ends when the first is about to land
        }
    }
    move_steps_ = 0;
    lock_from_ = from_rest ? land + 0.05f : cycle_;
    regait_ = true;
}

void LabFigure::step_feet(const FigureFrame& f, const Situation& s) {
    using namespace figure_detail;
    const st::BodyMotion& b = *f.body;
    const float root_x = b.pos.x;
    const float plane = s.root.z;
    const float cy = std::cos(yaw_.x);
    const float fwd = s.facing;
    auto home_z = [&](std::int32_t i) { return plane + (i == 0 ? 1.0f : -1.0f) * ms_.hip_half * cy; };
    // where her feet stand at rest: a stance, never side by side. On the back leg: the front foot well ahead, at
    // ease; on the front leg: the back foot well behind, on its ball
    const float w_lean = act_w_[static_cast<std::size_t>(figure_act_lean)];
    const float w_crouch = act_w_[static_cast<std::size_t>(figure_act_crouch)];
    const float w_stretch = act_w_[static_cast<std::size_t>(figure_act_stretch)];
    // (body stage 1: her stance in proportion to her legs - pass O's feet apart on a shorter leg are a straddle
    // with both knees locked)
    const float stance_k = ms_.leg() == FigureMeasures{}.leg() ? 1.0f : ms_.leg_scale();
    auto home_x = [&](std::int32_t i) {
        const bool on_back = weight_target_ < 0.0f;
        // (the idle's acts, pass L2: leaning on the staff the foot that carries her stands under her and the
        // other is crossed behind it, on its toe; crouched, her left foot is ahead, the knee she rests her
        // forearm on, and her right foot back on its ball; for the stretch she stands square)
        if (w_crouch > 0.35f) return root_x + fwd * stance_k * (i == 0 ? 0.20f : -0.27f);
        if (w_lean > 0.35f) return root_x + fwd * stance_k * (i == stance_lead_ ? 0.05f : -0.13f);
        if (w_stretch > 0.35f) return root_x + fwd * stance_k * (i == stance_lead_ ? 0.17f : -0.15f);
        return root_x + fwd * stance_k * (i == stance_lead_ ? (on_back ? 0.165f : 0.085f) : (on_back ? -0.055f : -0.17f));
    };
    // the way a foot points at rest: the leading (far) foot nearly along the lane, the other turned out toward the
    // camera; her hips' own turn lies between the two. A planted foot keeps its direction until it lifts (pass L2):
    // her hips turn over her feet only as far as hips do (step_yaw), further her feet step round.
    auto stance_yaw = [&](std::int32_t i) { return yaw_base_ - fwd * (i == stance_lead_ ? 0.30f : 0.82f); };
    // where a settling foot may come down: on the ground she stands on (never a step down the stairs beside her)
    auto level_x = [&](float x) {
        for (std::int32_t tries = 0; tries < 6; ++tries) {
            if (std::fabs(ground_at(f.collision, x, b.pos.y) - b.pos.y) <= 0.05f) break;
            x = st::lerp(x, root_x, 0.45f);
        }
        return x;
    };
    // her feet's height as the pelvis sees it (a step up or down is climbed over a few steps: the ground a swinging
    // foot aims for never leaps with the body's own snap onto a step)
    const float feet_eased = b.pos.y + root_lift_.x;

    if (!s.grounded) {
        // the push-off: for the first steps of a jump the feet that stood on the ground still hold it (the body has
        // left already; the drawn legs stretch out of the squash and leave the ground when they are long)
        const bool push = s.air && push_steps_ > 0 && launch_ground_;
        for (std::int32_t i = 0; i < 2; ++i) {
            FigureFoot& ft = feet_[static_cast<std::size_t>(i)];
            if (push && ft.planted && !ft.sliding && !ft.overreach) continue;
            if (ft.planted && s.air && !ft.sliding) leg_freed_[static_cast<std::size_t>(i)] = true;
            ft.planted = false;
            ft.sliding = false;
            ft.overreach = false;
            ft.swing_kind = swing_air;
            ++ft.air_steps;
            ft.slide = 0.0f;
            ft.yaw = approach(ft.yaw, yaw_.x, 0.14f);   // (in the air her feet come round to point as her hips do)
        }
        if (push_steps_ > 0) --push_steps_;
        ground_state_ = ground_stand;
        stand_steps_ = 0;
        pivot_age_ = 1000;
        turn_age_ = 1000;
        stop_age_ = 1000;
        settle_stage_ = 2;
        post_set_ = false;
        return;
    }
    const bool arrived = !ready_ || prev_phase_ != 0;
    if (arrived) {
        // she is on the ground since this step: the feet take it where they are
        for (std::int32_t i = 0; i < 2; ++i) {
            const FigureFoot& ft = feet_[static_cast<std::size_t>(i)];
            float x = home_x(i);
            float z = home_z(i);
            if (ready_) {
                x = st::clamp_of(ft.ankle.x + (b.pos.x - prev_pos_.x), root_x - 0.45f, root_x + 0.45f);
                z = ft.ankle.z;
            }
            feet_[static_cast<std::size_t>(i)].yaw = ready_ ? yaw_.x : (s.speed < 0.05f ? stance_yaw(i) : yaw_base_);
            plant_foot(f, i, x, z);
            // a foot still well above the ground (a tucked leg, the end of a mantle) comes down in a quick step
            // (one that was within this step's own fall of it has simply landed)
            const float high = ready_ ? ft.ankle.y - (ft.plant_y + ms_.ankle_h) : 0.0f;
            if (high > 0.07f + st::max_of(prev_pos_.y - b.pos.y, 0.0f)) {
                begin_timed_swing(i, ft.plant_x, st::clamp_of(static_cast<std::int32_t>(high / 0.04f) + 2, 4, 9), 0.0f, swing_settle);
            }
        }
        ground_state_ = ground_stand;
        stand_steps_ = ready_ ? 0 : 1000;
    }
    const float dx_signed = b.pos.x - prev_pos_.x;
    const float dx = std::fabs(dx_signed);
    const bool hard_turn = s.turn_skid || (s.reversing && s.speed > 2.0f);
    const bool released = f.move == 0.0f && s.speed < prev_speed_ && prev_speed_ >= 2.5f && !s.reversing;

    auto enter_brake = [&]() {
        ground_state_ = ground_brake;
        turn_dir_ = s.vx >= 0.0f ? 1.0f : -1.0f;
        // the foot that plants: the one that is ahead of her, or will be soonest (a foot late in its swing lands
        // ahead; one that has only just lifted is far behind and cannot brake her in time)
        std::array<float, 2> score = {};
        for (std::size_t i = 0; i < 2; ++i) {
            const FigureFoot& ft = feet_[i];
            score[i] = (ft.ankle.x - root_x) * turn_dir_;
            if (!ft.planted && ft.swing_kind == swing_gait) score[i] += 0.9f * (ft.swing_u - 0.45f);
        }
        const std::int32_t pl = score[0] >= score[1] ? 0 : 1;
        turn_foot_ = pl;
        pivot_age_ = 0;
        pivot_speed_ = st::max_of(prev_speed_, s.speed);
        if (flipped_ && std::fabs(yaw_.x - turn_from_) < 0.7f) {
            // the pivot's sense: the planted foot is her outside foot, she opens toward her free leg (her right
            // foot planted: her yaw grows; her left: it falls). Through the front or the back, as her feet fall.
            yaw_base_ = turn_from_ + (pl == 1 ? pi : -pi);
            turn_age_ = 0;
        }
        // (pass L2: the pivot is seen in three beats. The brake: the planted foot out ahead, her body back. The
        // pivot: she is turned square to the camera, her front or her back as her feet fell, low, her legs wide
        // apart: the braking foot where it is, turned a little out, the other set down wide toward the new way,
        // turned out to it. The drive: she pushes off the braking foot. A planted foot keeps its direction.)
        const float span = yaw_base_ - turn_from_;
        const bool pivoting = turn_age_ == 0;
        for (std::int32_t i = 0; i < 2; ++i) {
            FigureFoot& ft = feet_[static_cast<std::size_t>(i)];
            if (i == pl) {
                // (a foot that stands under her cannot brake her: it is put out ahead in one quick, low step, heel first)
                if (!ft.planted || (ft.ankle.x - root_x) * turn_dir_ < 0.24f || (pivoting && (ft.ankle.x - root_x) * turn_dir_ > 0.42f)) {
                    // (the rework: a pivot's braking foot goes 0.18 m ahead, not 0.30: the body is away the new way at 6 m/s
                    // from the brake's 4th step, and a foot put further out leaves her leg's reach before she is round,
                    // pulling her hips down 5 cm a step after it)
                    begin_timed_swing(i, turn_dir_ * (pivoting ? 0.18f : 0.40f), 4, 0.03f, swing_place);
                    ft.swing_pitch = 14.0f * deg;
                    if (pivoting) ft.yaw_to = turn_from_ + 0.28f * span;
                }
            } else if (pivoting) {
                begin_timed_swing(i, -turn_dir_ * 0.60f, 9, 0.05f, swing_place);
                ft.yaw_to = turn_from_ + 0.72f * span;
            } else if (!ft.planted) {
                begin_timed_swing(i, -turn_dir_ * 0.16f, 7, 0.05f, swing_place);
            }
            ft.sliding = false;
        }
        if (pivoting) {
            // the post: the pole's butt is planted at her right hand's side as she stands square: ahead of her
            // old way when she turns her back to the camera (it is dug in at once, as at a stop), on the side of
            // the new way when she turns her face to it (it comes down as she comes round)
            const float right_x = std::sin(turn_from_ + 0.5f * span);
            post_at_.x = root_x + right_x * (right_x * turn_dir_ > 0.0f ? 0.58f : 0.66f) - turn_dir_ * 0.03f;
            for (std::int32_t tries = 0; tries < 5; ++tries) {
                if (std::fabs(ground_at(f.collision, post_at_.x, b.pos.y) - b.pos.y) <= 0.05f) break;
                post_at_.x = st::lerp(post_at_.x, root_x, 0.4f);
            }
            post_at_.y = foot_ground(f.collision, post_at_.x, b.pos.y);
            post_from_ = right_x * turn_dir_ > 0.0f ? 6 : 14;
            // (the rework SWITCHED THE POST OFF: it is dug in at a point of the ground for her to turn about, and the
            // rework's body is round in 4 steps and away the new way at 6 m/s: it was 1.2 m behind her, or under her feet,
            // before she stood square. The pole is carried over the top as in any other turn. The post's code is kept
            // for the animation pass to re-author: docs/quality/GAP_PLAN.md)
            post_set_ = false;
            if (post_from_ > 8) arm_quick_ = 14;
        }
    };
    // the brace of a stop: one foot out ahead of her with its heel in, the other under her on its ball
    const float brace_front = 0.36f;
    const float brace_rear = -0.24f;
    auto enter_skid = [&]() {
        ground_state_ = ground_skid;
        pivot_age_ = 1000;
        stop_age_ = 0;
        settle_stage_ = 0;
        skid_speed_ = st::max_of(prev_speed_, s.speed);
        // the front foot: the one further ahead; a foot in the air counts for where it is going (late in its swing
        // it lands ahead of her, one that has only just lifted comes down behind)
        std::array<float, 2> score = {};
        for (std::size_t i = 0; i < 2; ++i) {
            const FigureFoot& ft = feet_[i];
            score[i] = (ft.ankle.x - root_x) * travel_;
            if (!ft.planted && ft.swing_kind == swing_gait) score[i] += ft.swing_u - 0.4f;
        }
        skid_front_ = score[0] >= score[1] ? 0 : 1;
        for (std::int32_t i = 0; i < 2; ++i) {
            FigureFoot& ft = feet_[static_cast<std::size_t>(i)];
            if (ft.planted) {
                ft.sliding = true;
            } else if (i == skid_front_) {
                // the foot in the air comes down ahead of her, heel first. The rework's stop is 4 steps (REWORK 4): the
                // foot comes down in 2 (pass L: 5), so it is on the ground while she still slides and brakes her
                begin_timed_swing(i, travel_ * brace_front, 2, 0.03f, swing_place);
                ft.swing_pitch = 15.0f * deg;
            } else {
                begin_timed_swing(i, travel_ * brace_rear, 3, 0.03f, swing_place);   // (pass L: 6)
                ft.swing_pitch = -18.0f * deg;
            }
        }
    };

    switch (ground_state_) {
        case ground_stand:
            if (s.hard_recovery && s.speed > 0.05f) {
                enter_skid();
            } else if (s.speed > (about_age_ < 48 ? 1.0f : 0.05f)) {
                if (hard_turn) {
                    enter_brake();
                } else {
                    const bool from_rest = !arrived && speed_.x < 1.2f;
                    if (from_rest) start_dist_ = 0.0f;
                    ground_state_ = ground_move;
                    // (out of the air she runs on off the foot that landed ahead: the one behind steps through)
                    std::int32_t first = b.next_foot == 0 ? 0 : 1;
                    if (arrived && ready_) first = (feet_[0].plant_x - feet_[1].plant_x) * travel_ <= 0.0f ? 0 : 1;
                    start_cycle(f, s, first, from_rest ? 0.24f : 0.0f, from_rest);
                }
            }
            break;
        case ground_move:
            if (hard_turn) {
                enter_brake();
            } else if (s.speed <= 0.05f) {
                ground_state_ = ground_stand;
                stand_steps_ = 0;
            } else if (released || s.hard_recovery) {
                enter_skid();
            } else if (s.vx * travel_ < 0.0f) {
                start_cycle(f, s, b.next_foot == 0 ? 0 : 1, 0.30f, false);   // a slow reversal: she steps off the other way
            }
            break;
        case ground_skid:
            if (s.speed <= 0.05f) {
                ground_state_ = ground_stand;
                stand_steps_ = 0;
                if (!s.hard_recovery) {
                    // she has stopped (the body stops within a hand's width): she goes on down into the brace, and
                    // only then does what is left of her speed take her trunk on over her feet (step_feet's clock)
                    stance_lead_ = skid_front_;
                    weight_target_ = 0.88f;   // she comes to rest over her front foot, the staff at arm's length
                }
            } else if (hard_turn) {
                enter_brake();
            } else if (f.move != 0.0f && !s.hard_recovery && s.speed >= prev_speed_) {
                ground_state_ = ground_move;
                start_cycle(f, s, b.next_foot == 0 ? 0 : 1, 0.0f, false);
            }
            break;
        default:
            // (the body itself has turned round within six steps and is away the new way; the drawn pivot stands
            // square for its beat while her weight goes across from the braking foot to the other, and then she
            // drives: she pushes off the braking foot, which leaves the ground and comes through as her first step)
            if (turn_age_ < 1000) {
                const FigureFoot& brake_foot = feet_[static_cast<std::size_t>(turn_foot_)];
                // (she goes when the braking foot's ground is nearly out of her leg's reach: her hips are never pulled
                // down after it. The rework: 3 cm, not 6: at 6 m/s the body takes 5 cm a step from under that foot)
                const bool far_gone = (brake_foot.plant_x - root_x) * turn_dir_ > 0.68f || brake_foot.overreach || (!brake_foot.planted && pivot_age_ >= 9) ||
                                      brake_foot.need > 0.03f;
                if (!s.reversing && (pivot_age_ >= 20 || (far_gone && pivot_age_ >= 12))) {
                    post_set_ = false;
                    if (s.speed > 0.05f) {
                        ground_state_ = ground_move;
                        start_dist_ = 0.0f;
                        travel_ = s.facing;                          // the new way, from this step on
                        start_cycle(f, s, turn_foot_, 0.24f, false);
                        feet_[static_cast<std::size_t>(turn_foot_)].arc = 0.35f;   // (it comes through low: she is still turning over it)
                    } else {
                        ground_state_ = ground_stand;
                        stand_steps_ = 0;
                    }
                }
            } else if (!s.reversing && (feet_[static_cast<std::size_t>(turn_foot_)].planted || pivot_age_ > 12)) {
                post_set_ = false;
                if (s.speed > 0.05f) {
                    ground_state_ = ground_move;
                    start_dist_ = 0.0f;
                    travel_ = s.facing;                          // the new way, from this step on
                    start_cycle(f, s, 1 - turn_foot_, 0.24f, false);   // she pushes off the planted foot: the other steps first, short
                } else {
                    ground_state_ = ground_stand;
                    stand_steps_ = 0;
                }
            }
            break;
    }

    // a stop's clock (the brace, the catch step, the recovery); moving again ends it
    if (ground_state_ == ground_move || ground_state_ == ground_brake) {
        stop_age_ = 1000;
        settle_stage_ = 2;
    } else if (stop_age_ < 1000) {
        ++stop_age_;
        // (down in the brace: what is left of her speed takes her trunk on over her front foot, and back)
        if (stop_age_ == 17 && ground_state_ == ground_stand && !s.hard_recovery) {
            rock_.v += 16.0f * st::lerp(0.7f, 1.0f, st::smoothstep(3.2f, 5.6f, skid_speed_));
        }
    }
    // at rest she stands turned toward the camera: the far foot leads (her feet step to it, one at a time)
    if (ground_state_ == ground_stand && stand_steps_ > 10 && (skid_.x < 0.5f || stop_age_ >= 22) && !s.hard_recovery) stance_lead_ = fwd < 0.0f ? 1 : 0;

    // ---- the cycle: from the distance she travels, held to the body's own footsteps ----
    const float len = 2.0f * s.stride;
    if (ground_state_ == ground_move) {
        float dphi = dx / len;
        // drawn to the body's footsteps gently: a footfall of either foot to the body's next footstep (never more
        // than a quarter of a cycle off), at most a tenth faster or slower (her stride never visibly changes for
        // it), and not during a first step
        const float tb = cycle_ + (s.stride - b.stride_acc) / len;
        const float e = tb - 0.5f * std::floor(tb * 2.0f + 0.5f);
        if (cycle_ >= lock_from_) dphi *= 1.0f - st::clamp_of(1.2f * e, -0.10f, 0.10f);
        cycle_ += dphi;
        start_dist_ += dx;
        ++move_steps_;
        if (cycle_ > 64.0f) {
            cycle_ -= 60.0f;
            lock_from_ -= 60.0f;
            for (FigureFoot& ft : feet_) {
                ft.contact_at -= 60.0f;
                ft.lift_at -= 60.0f;
                ft.land_at -= 60.0f;
            }
        }
    }
    ++stand_steps_;
    if (ground_state_ != ground_stand) stand_steps_ = 0;
    if (settle_wait_ > 0) --settle_wait_;

    const float ahead = s.stance * st::lerp(0.42f, 0.32f, s.run) * (1.0f - 0.15f * drive_.x);
    const float pitch_strike = st::lerp(18.0f, -6.0f, s.run) * deg;
    for (std::int32_t i = 0; i < 2; ++i) {
        FigureFoot& ft = feet_[static_cast<std::size_t>(i)];
        const FigureFoot& other = feet_[static_cast<std::size_t>(1 - i)];
        float pitch_target = 0.0f;
        if (ft.planted) {
            if (ground_state_ == ground_move) {
                ft.sliding = false;
                // it lifts when its part of the cycle is over, or when it has fallen as far behind her as a stance
                // goes (the cycle may run a little slow or fast to meet the body's footsteps: the leg never pays)
                // (the foot she pushes off from waits for the first step of a start to land, unless it has fallen
                // well behind; and a foot the pelvis already had to come far down for is let go before it slides)
                const bool first_step = !other.planted && other.swing_kind == swing_gait && cycle_ < lock_from_ - 0.05f;
                const float behind = ahead - s.stance - (ft.plant_x - root_x) * travel_;   // > 0: past the stance's end
                const bool rear = (ft.plant_x - other.plant_x) * travel_ < 0.0f || !other.planted;
                bool due = (!first_step && cycle_ >= ft.contact_at + s.duty) || behind >= (first_step ? 0.10f : 0.004f) || (ft.need > 0.075f && rear);
                if (due && !other.planted && !ft.overreach && s.run < 0.5f) {
                    // a walk always keeps a foot on the ground: the one in the air is hurried down (a short, low
                    // step from where it is), and this one waits for it
                    FigureFoot& o = feet_[static_cast<std::size_t>(1 - i)];
                    if (o.swing_kind == swing_gait && o.land_at > cycle_ + 0.07f) {
                        o.from = o.ankle;
                        o.from_ground = foot_ground(f.collision, o.ankle.x, feet_eased);
                        o.pitch_from = o.pitch;
                        o.yaw_from = o.yaw;
                        o.lift_at = cycle_;
                        o.land_at = cycle_ + 0.07f;
                        o.arc = 0.2f;
                    }
                    due = false;
                }
                if (due || ft.overreach) {
                    ft.planted = false;
                    ft.swing_u = 0.0f;
                    ft.arc = 1.0f;
                    ft.swing_kind = swing_gait;
                    ft.lift_at = cycle_;
                    ft.land_at = next_contact(i, cycle_ + 0.22f);
                    ft.from = ft.ankle;
                    ft.from_ground = ft.plant_y;
                    ft.pitch_from = ft.pitch;
                    ft.yaw_from = ft.yaw;
                } else {
                    const float w = st::clamp01((cycle_ - ft.contact_at) / st::max_of(s.duty, 0.05f));
                    const float heel_off = st::lerp(0.52f, 0.36f, s.run);
                    const float off_max = st::lerp(40.0f, 60.0f, s.run) * deg;
                    const float rise = st::smoothstep(heel_off, 1.0f, w);
                    pitch_target = pitch_strike * (1.0f - st::smoothstep(0.0f, 0.16f, w)) - off_max * rise * rise;
                }
            } else if (ground_state_ == ground_skid) {
                // a skid: both feet slide with her, into a brace: the front one out ahead with its heel in, the
                // back one under her on its ball
                ft.sliding = true;
                const bool front = i == skid_front_;
                const float want = root_x + travel_ * (front ? brace_front : brace_rear);
                const float was_x = ft.plant_x;
                ft.plant_x = approach(ft.plant_x + dx_signed, want, 0.036f);
                ft.skid += std::fabs(ft.plant_x - was_x);
                max_skid_ = st::max_of(max_skid_, ft.skid);
                ft.plant_y = foot_ground(f.collision, ft.plant_x, b.pos.y);
                pitch_target = (front ? 15.0f : -24.0f) * deg;
                // (the heel that brakes her throws dust on ahead of it: at once, and while it slides; the rework's stop
                // is over in 4 steps, so while the front foot is still coming down the planted one is the brake)
                const bool brakes = front || !feet_[static_cast<std::size_t>(skid_front_)].planted;
                // (the stop's clock has counted its first step when the feet are read here: the first two steps of the skid
                // throw dust, then every fifth; pass L's "stop_age_ == 0" was never met, its 9-step skid reached the fifth)
                if (brakes && !s.hard_recovery && (stop_age_ <= 2 || stop_age_ % 5 == 2)) {
                    const float hard = st::smoothstep(2.6f, 5.6f, skid_speed_);
                    puff_ = FigurePuff{st::Vec2{ft.plant_x + travel_ * 0.04f, ft.plant_y}, (stop_age_ <= 1 ? 0.30f : 0.20f) + 0.22f * hard, 0.7f * travel_};
                }
            } else if (ground_state_ == ground_brake) {
                // (the braking foot comes down on its heel and rolls flat, then up onto its ball as her weight leaves
                // it; the other stands flat)
                const float gone = (ft.plant_x - root_x) * turn_dir_;
                pitch_target = i == turn_foot_ ? (pivot_age_ < 9 ? 12.0f * deg : -40.0f * deg * st::smoothstep(0.45f, 0.72f, gone)) : 0.0f;
                if (turn_age_ >= 1000 && i != turn_foot_ && (ft.overreach || std::fabs(ft.plant_x - root_x) > 0.62f)) {
                    begin_timed_swing(i, -turn_dir_ * 0.20f, 8, 0.07f, swing_place);
                }
            } else {
                // (the body stops within a hand's width; her feet slide on into the brace for a moment longer, slowing)
                const bool slide_on = skid_hold_ > 0 && !s.hard_recovery && ft.skid > 0.0f && ft.sliding;
                if (slide_on) {
                    const float want = root_x + travel_ * (i == skid_front_ ? brace_front : brace_rear);
                    const float was_x = ft.plant_x;
                    ft.plant_x = approach(ft.plant_x, want, 0.036f * st::clamp01(static_cast<float>(skid_hold_) / 12.0f));
                    ft.skid += std::fabs(ft.plant_x - was_x);
                    max_skid_ = st::max_of(max_skid_, ft.skid);
                    ft.plant_y = foot_ground(f.collision, ft.plant_x, b.pos.y);
                    if (ft.plant_x == want) ft.sliding = false;
                } else {
                    ft.sliding = false;
                }
                // at rest: with her weight on the front leg the back foot eases onto its ball (the front foot, at
                // ease ahead of her on the back leg, stays flat: its knee is soft)
                if (stand_steps_ > 24 && i != stance_lead_) pitch_target = -26.0f * deg * st::clamp01(weight_.x);
                pitch_target = st::min_of(pitch_target, -26.0f * deg * tiptoe_.x);
                // (the acts: the crossed foot stands on its toe; crouched, her right foot is on its ball)
                if (i != stance_lead_) pitch_target = st::min_of(pitch_target, -56.0f * deg * st::smoothstep(0.35f, 1.0f, w_lean));
                if (i == 1) pitch_target = st::min_of(pitch_target, -50.0f * deg * st::smoothstep(0.35f, 1.0f, w_crouch));
                // (a landing's fold comes up a little past standing: for that moment she is up on the balls of her feet)
                pitch_target = st::min_of(pitch_target, -24.0f * deg * st::clamp01(-crouch_.x / 0.02f));
                // (out of a stop: the front foot's toe comes down as she comes forward over it, the back foot stays
                // on its ball until she has risen)
                if (skid_.x > 0.25f) pitch_target = (i == skid_front_ ? 12.0f * st::clamp01(1.0f - 2.0f * rock_.x) : -22.0f) * deg * st::clamp01(skid_.x * 1.4f);
                // a settling step: one foot at a time comes home under her
                const bool calm = stand_steps_ > 16 && settle_wait_ == 0 && other.planted &&
                                  hand_down_.x < 0.2f && crouch_.x < 0.06f && skid_.x < 0.35f && settle_stage_ >= 2;
                if (settle_stage_ < 2 && !s.hard_recovery && settle_wait_ == 0 && other.planted && !ft.overreach) {
                    // out of a stop's brace: first the rear foot steps up (the catch step, as her trunk comes on over
                    // the front foot), then the front foot comes back under her (the recovery): two short steps and
                    // she stands on both feet
                    const bool rear = i != skid_front_;
                    const bool turn = (settle_stage_ == 0 && rear && stop_age_ >= 22) || (settle_stage_ == 1 && !rear);
                    if (turn) {
                        const float err = std::fabs(ft.plant_x - home_x(i));
                        if (err > 0.06f) {
                            const std::int32_t steps = 13 + static_cast<std::int32_t>(st::clamp01(err / 0.5f) * 9.0f);
                            begin_timed_swing(i, level_x(home_x(i)), steps, 0.05f + 0.07f * st::clamp01(err / 0.5f), swing_settle);
                            ft.yaw_to = stance_yaw(i);
                            settle_wait_ = steps + 3;
                        }
                        ++settle_stage_;
                    }
                } else if (calm || (ft.overreach && other.planted)) {
                    // (its place and its direction: a foot that points another way than her stance asks steps round;
                    // of two feet equally far off the leading one goes first: a turn at rest opens toward the new way)
                    auto off = [&](std::int32_t n) {
                        const FigureFoot& q = feet_[static_cast<std::size_t>(n)];
                        return std::fabs(q.plant_x - home_x(n)) + 0.22f * std::fabs(q.yaw - stance_yaw(n));
                    };
                    const float err = off(i);
                    const float err_other = off(1 - i);
                    const bool my_turn = err > err_other + 0.002f || (err >= err_other - 0.002f && i == stance_lead_);
                    if (ft.overreach || (err > 0.07f && my_turn)) {
                        const float far_off = st::clamp01((std::fabs(ft.plant_x - home_x(i)) + 0.10f * std::fabs(ft.yaw - stance_yaw(i))) / 0.5f);
                        const std::int32_t steps = 14 + static_cast<std::int32_t>(far_off * 8.0f);
                        begin_timed_swing(i, level_x(home_x(i)), steps, 0.045f + 0.075f * far_off, swing_settle);
                        ft.yaw_to = stance_yaw(i);
                        settle_wait_ = 14;   // the other waits its turn
                    }
                }
            }
        }
        if (!ft.planted) {
            if (ft.swing_kind == swing_air) {
                // just down from the air with no plant (never reached: arrived plants both); stand it
                plant_foot(f, i, home_x(i), home_z(i));
            } else if (ft.swing_kind == swing_gait && ground_state_ != ground_move) {
                // the gait stopped under a foot in the air: it comes down where it would have, quickly
                if (ground_state_ == ground_skid) {
                    begin_timed_swing(i, travel_ * (i == skid_front_ ? brace_front : brace_rear), 5, 0.03f, swing_place);
                    ft.swing_pitch = (i == skid_front_ ? 15.0f : -18.0f) * deg;
                } else if (ground_state_ == ground_brake) {
                    const bool pivoting = turn_age_ < 1000;
                    const float span = yaw_base_ - turn_from_;
                    begin_timed_swing(i, i == turn_foot_ ? turn_dir_ * (pivoting ? 0.30f : 0.40f) : -turn_dir_ * (pivoting ? 0.60f : 0.16f), i == turn_foot_ ? 4 : (pivoting ? 9 : 7), 0.03f,
                                      swing_place);
                    if (pivoting) ft.yaw_to = turn_from_ + (i == turn_foot_ ? 0.28f : 0.72f) * span;
                } else {
                    const float to = level_x(st::clamp_of(ft.ankle.x + travel_ * 0.10f, root_x - 0.30f, root_x + 0.30f));
                    begin_timed_swing(i, to, 7, 0.02f, swing_settle);
                    ft.yaw_to = stance_yaw(i);
                }
            }
        }
        if (!ft.planted && ft.swing_kind == swing_gait) {
            const float span = st::max_of(ft.land_at - ft.lift_at, 0.05f);
            const float u_all = (cycle_ - ft.lift_at) / span;
            const float u = st::min_of(u_all, 1.0f);
            const float left = st::max_of(ft.land_at - cycle_, 0.0f);
            const float target_x = root_x + travel_ * (left * len + ahead);
            // (no floor to stand on where it would land, a brink she is about to walk off: it stays out ahead of
            // her, reaching down, until she falls)
            const bool floor_there = std::fabs(ground_at(f.collision, root_x + travel_ * ahead, b.pos.y) - b.pos.y) <= foot_step;
            if (u_all >= 1.0f && floor_there) {
                ft.yaw = yaw_base_;
                plant_foot(f, i, root_x + travel_ * ahead, home_z(i));
                ft.contact_at = ft.land_at;
                ft.pitch = pitch_strike;
                pitch_target = pitch_strike;
            } else {
                // the swing: from where it lifted to where it will land, still in the world at both ends (it
                // leaves a planted spot and meets the ground without sliding); the heel kicks up behind her,
                // the knee drives through, the foot reaches
                const float lead_in = st::lerp(0.0f, 0.10f, s.run);
                const float uu = st::clamp01((u - lead_in) / (1.0f - lead_in));
                const float e = st::smoothstep(0.0f, 1.0f, std::sqrt(std::sqrt(uu * uu * uu)) * (1.0f - s.run) + uu * s.run);
                const std::array<float, 6> walk_h = {0.0f, 0.060f, 0.100f, 0.085f, 0.045f, 0.0f};
                const std::array<float, 6> run_h = {0.0f, 0.230f, 0.390f, 0.300f, 0.130f, 0.0f};
                const std::array<float, 6> sprint_h = {0.0f, 0.300f, 0.520f, 0.380f, 0.150f, 0.0f};
                const std::array<float, 6> keys = mix6(mix6(walk_h, run_h, s.run), sprint_h, s.sprint);
                const float ground_to = foot_ground(f.collision, target_x, feet_eased);
                const float ground = st::lerp(ft.from_ground, ground_to, e);
                const float extra = (ft.from.y - ft.from_ground - ms_.ankle_h) * (1.0f - st::smoothstep(0.0f, 0.45f, u));
                ft.ankle = st::Vec3{ft.from.x + (target_x - ft.from.x) * e, ground + ms_.ankle_h + extra + curve6(keys, u) * (1.0f + 0.2f * drive_.x) * ft.arc,
                                    st::lerp(ft.from.z, home_z(i), e)};
                // it arrives as it will stand: on its heel (a walk) or the ball of the foot (a run), the ankle where
                // the planted foot's ankle is on the very next step (no snap of the knee at the contact)
                // (it comes round to the way she goes while it is in the air)
                ft.yaw = st::lerp(ft.yaw_from, yaw_base_, st::smoothstep(0.05f, 0.75f, u));
                const st::Vec3 fw{std::cos(ft.yaw), 0.0f, std::sin(ft.yaw)};
                const st::Vec3 toe_dir = fw * std::cos(pitch_strike) + st::Vec3{0.0f, std::sin(pitch_strike), 0.0f};
                const st::Vec3 sole_dir = st::Vec3{0.0f, std::cos(pitch_strike), 0.0f} - fw * std::sin(pitch_strike);
                const st::Vec3 standing = pitch_strike >= 0.0f ? toe_dir * heel_back - fw * heel_back + sole_dir * ms_.ankle_h
                                                               : fw * ball_fwd - toe_dir * ball_fwd + sole_dir * ms_.ankle_h;
                ft.ankle = ft.ankle + (standing - st::Vec3{0.0f, ms_.ankle_h, 0.0f}) * st::smoothstep(0.55f, 1.0f, u);
                const float droop = (8.0f + 22.0f * s.run) * deg * std::sin(pi * st::clamp01(u / 0.65f));
                ft.pitch = st::lerp(ft.pitch_from, pitch_strike, st::smoothstep(0.30f, 0.95f, u)) - droop;
                ft.slide = 0.0f;
                ft.swing_u = st::clamp01(u);
                ++ft.air_steps;
            }
        } else if (!ft.planted) {
            // a timed step: a quick placement (relative to her feet) or a settling step (to a spot of the ground)
            ++ft.swing_steps;
            const float u = static_cast<float>(ft.swing_steps) / static_cast<float>(ft.swing_len);
            const float target_x = ft.swing_kind == swing_place ? root_x + ft.swing_to : ft.swing_to;
            if (u >= 1.0f) {
                ft.yaw = ft.yaw_to;
                plant_foot(f, i, target_x, home_z(i));
                if (ground_state_ == ground_skid) ft.sliding = true;
            } else {
                const float e = st::smoothstep(0.0f, 1.0f, u);
                ft.yaw = st::lerp(ft.yaw_from, ft.yaw_to, st::smoothstep(0.1f, 0.9f, u));
                const float ground_to = foot_ground(f.collision, target_x, feet_eased);
                const float ground = st::lerp(ft.from_ground, ground_to, e);
                const float extra = (ft.from.y - ft.from_ground - ms_.ankle_h) * (1.0f - e);
                ft.swing_u = u;
                ft.ankle = st::Vec3{ft.from.x + (target_x - ft.from.x) * e, ground + ms_.ankle_h + st::max_of(extra, 0.0f) + ft.swing_lift * std::sin(pi * u),
                                    st::lerp(ft.from.z, home_z(i), e)};
                ft.pitch = st::lerp(ft.pitch_from, ft.swing_pitch, e) - 8.0f * deg * std::sin(pi * u);
                ft.slide = 0.0f;
                ++ft.air_steps;
            }
        }
        if (ft.planted) {
            // (body stage 1: a planted foot rolls about its heel or its ball; a higher ankle - a heeled boot - moves
            // further for the same roll, so it rolls slower in proportion: the ankle's pace is the same as pass O's)
            const float roll_rate = ms_.ankle_h == 0.08f ? 0.16f : 0.16f * std::hypot(heel_back, 0.08f) / std::hypot(heel_back, ms_.ankle_h);
            ft.pitch = approach(ft.pitch, pitch_target, roll_rate);
        }
        ft.overreach = false;
    }
}

// -------------------------------------------------------------------------------------------------
// The pose's targets for her state
// -------------------------------------------------------------------------------------------------
void LabFigure::pose_targets(const FigureFrame& f, const Situation& s, Rig& t) {
    using namespace figure_detail;
    const st::BodyMotion& b = *f.body;
    const st::FeelBody& p = f.tuning->p;
    std::array<float, figure_channels>& v = t.v;
    auto arm = [&v](std::int32_t i, float a_swing, float a_out, float a_elbow) {
        const std::size_t n = static_cast<std::size_t>(ch_arm + 3 * i);
        v[n] = a_swing * deg;
        v[n + 1] = a_out * deg;
        v[n + 2] = a_elbow * deg;
    };
    auto leg = [&v](std::int32_t i, float l_thigh, float l_knee, float l_foot) {
        const std::size_t n = static_cast<std::size_t>(ch_leg + 3 * i);
        v[n] = l_thigh * deg;
        v[n + 1] = l_knee * deg;
        v[n + 2] = l_foot * deg;
    };
    auto at = [&](std::int32_t ch) -> float& { return v[static_cast<std::size_t>(ch)]; };

    // ---- the springs that shape the ground poses ----
    const bool running_start = ground_state_ == ground_move && s.grounded;
    // (a run asked for from rest drives from its first step: low, leaning, pushing; a walk that becomes a run
    // drives once it is one)
    const float drive_target = running_start ? (1.0f - st::smoothstep(1.0f, 3.1f, start_dist_)) * (f.run ? st::smoothstep(0.1f, 1.3f, s.speed) : st::smoothstep(1.2f, 3.0f, s.speed)) : 0.0f;
    spring_to(drive_, drive_target, drive_target > drive_.x ? 64.0f : 18.0f, 0.9f);
    const bool skidding = s.grounded && ground_state_ == ground_skid && !s.hard_recovery;
    if (skidding) {
        skid_hold_ = 14;
    } else if (skid_hold_ > 0) {
        --skid_hold_;
        if (!s.grounded || ground_state_ != ground_stand) skid_hold_ = 0;
    }
    // (the brace is never held: her hips go down into it through the sixth of a second after she let go, her
    // trunk a little after them, and as soon as she is down her weight is already coming on over her front foot
    // and she rises, a little past standing, and settles)
    const bool in_brace = skidding || (s.grounded && ground_state_ == ground_stand && stop_age_ < 21 && !s.hard_recovery);
    spring_to(skid_, in_brace ? 1.0f : 0.0f, in_brace ? 21.0f : 9.5f, in_brace ? 0.9f : 0.62f);
    spring_to(skid_trunk_, skid_.x, 20.0f, 1.0f);
    if (!s.grounded || ground_state_ == ground_move || ground_state_ == ground_brake) {
        rock_.v = 0.0f;
        spring_to(rock_, 0.0f, 30.0f, 1.0f);
    } else {
        spring_to(rock_, 0.0f, 8.5f, 0.6f);
    }
    spring_to(brake_, (s.grounded && ground_state_ == ground_brake) ? 1.0f : 0.0f, ground_state_ == ground_brake ? 36.0f : 16.0f, 0.85f);

    // ---- the idle's clocks: breath, and the run of her acts ----
    const bool idle = s.grounded && ground_state_ == ground_stand && stand_steps_ > 30 && crouch_.x < 0.05f && s.strike_phase == 0 &&
                      (flourish_left_ <= 0 || wheel_idle_);
    // out of breath: a run, a sprint, a jump; it fades through a few seconds of rest or of walking
    if (s.grounded && s.speed > 2.6f) {
        exert_ = st::min_of(exert_ + (1.0f / 620.0f) * (1.0f + 1.4f * s.sprint), 1.0f);
    } else if (!s.air) {
        exert_ = st::max_of(exert_ - 1.0f / 780.0f, 0.0f);
    }
    if (s.took_off) exert_ = st::min_of(exert_ + 0.08f, 1.0f);
    if (s.grounded) dist_ = dist_ + std::fabs(b.pos.x - prev_pos_.x);
    if (dist_ > 4096.0f) dist_ -= 4096.0f;
    // (leaning on the staff out of a stop she pants: quick and deep, whatever is left of her exertion's own number)
    const float pant = st::max_of(exert_, 0.85f * st::clamp01(winded_.x));
    breath_ = frac(breath_ + step_s / st::lerp(3.7f, 1.15f, pant));
    const float deep = 1.0f + 1.5f * pant;                   // how deep she breathes
    const float breath = std::sin(two_pi * breath_);
    const float sway = std::sin(two_pi * static_cast<float>(age_) * step_s / 5.3f);
    const float sway2 = std::sin(two_pi * static_cast<float>(age_) * step_s / 2.3f + 1.0f);   // a smaller, quicker one: she is never quite still
    // ---- the idle's acts (pass L2) ----
    // At rest she is a person waiting: a run of acts, each a posture of her whole body held one to two seconds,
    // joined to the next by an eased move of a third to half a second. The first begins within a second of her
    // coming to rest, small ones first and the larger ones the longer she waits. There is no chance in the order:
    // each kind takes its acts in turn (and goes on taking them from rest to rest, so no act follows itself and
    // no rest begins as the last one did). Any input ends an act on that very step: nothing here is waited for.
    const bool waiting = idle && f.move == 0.0f && !s.hard_recovery && hand_down_.x < 0.05f && winded_.x < 0.08f && skid_.x < 0.08f &&
                         settle_stage_ >= 2 && about_age_ > 70 && land_age_ > 50;
    bool wheel_ask = false;
    if (waiting) {
        if (idle_steps_ == 0) {
            // (her plain stance first: the first act comes when she has stood for the better part of a second)
            act_ = figure_act_none;
            act_prev_ = figure_act_none;
            act_age_ = 0;
            act_n_ = 0;
            act_move_ = 46;
            act_len_ = stand_steps_ > 500 ? 54 : st::clamp_of(104 - stand_steps_, 20, 54);
        }
        ++idle_steps_;
        stance_flipped_ = false;
        ++act_age_;
        if (act_age_ >= act_len_) {
            // the next act, by its place in this rest: small, small, middling, large, large, middling, small, and a
            // moment of her plain stance; then round again, each kind one further on
            constexpr std::array<std::int32_t, 8> kinds = {0, 0, 1, 2, 2, 1, 0, 3};
            const std::int32_t kind = kinds[static_cast<std::size_t>(act_n_ % 8)];
            std::int32_t next = figure_act_none;
            if (kind == 0) {
                constexpr std::array<std::int32_t, 3> small_acts = {figure_act_scarf, figure_act_look_back, figure_act_side};
                next = small_acts[static_cast<std::size_t>(act_small_ % 3)];
                act_small_ = (act_small_ + 1) % 3;
            } else if (kind == 1) {
                next = act_mid_ % 2 == 0 ? figure_act_lean : figure_act_wheel;
                act_mid_ = (act_mid_ + 1) % 2;
            } else if (kind == 2) {
                next = act_big_ % 2 == 0 ? figure_act_stretch : figure_act_crouch;
                act_big_ = (act_big_ + 1) % 2;
            } else {
                act_small_ = (act_small_ + 1) % 3;
                act_mid_ = (act_mid_ + 1) % 2;
            }
            ++act_n_;
            act_prev_ = act_;
            act_ = next;
            act_age_ = 0;
            // the move into it and its hold, in steps
            constexpr std::array<std::int32_t, figure_act_count> moves = {46, 42, 56, 54, 60, 52, 36, 50};
            constexpr std::array<std::int32_t, figure_act_count> holds = {96, 140, 144, 176, 180, 150, 136, 122};
            act_move_ = moves[static_cast<std::size_t>(next)];
            act_len_ = act_move_ + holds[static_cast<std::size_t>(next)];
            if (next == figure_act_side) {
                // the staff to her other side, her weight to her other leg: her feet step to it
                staff_side_ = -staff_side_;
                weight_target_ = weight_target_ > 0.0f ? -0.88f : 0.88f;
            } else if (next == figure_act_look_back) {
                // (she sets the staff behind her and opens toward it: her weight on her back leg)
                staff_side_ = -1.0f;
                weight_target_ = -0.88f;
            } else if (next != figure_act_none && next != figure_act_scarf) {
                staff_side_ = 1.0f;   // (these acts have the staff before her)
            }
        }
        // the small wheel begins when her hand has the staff
        if (act_ == figure_act_wheel && act_age_ == act_move_ - 8) wheel_ask = true;
        if (act_ != figure_act_wheel && wheel_idle_ && flourish_left_ <= 0) wheel_idle_ = false;
    } else {
        // (an input, a step, a fall, a strike: the act is over on this very step; the blend carries what is left
        // of its posture into what she does next)
        idle_steps_ = 0;
        act_ = figure_act_none;
        act_prev_ = figure_act_none;
        act_age_ = 0;
        act_n_ = 0;
        act_len_ = 54;
        if (wheel_idle_) {
            flourish_left_ = 0;
            wheel_idle_ = false;
        }
        if (!s.grounded || ground_state_ != ground_stand) staff_side_ = 1.0f;
        // she has moved: the stance she next settles into is the other one
        if ((!s.grounded || ground_state_ != ground_stand) && !stance_flipped_) {
            weight_target_ = weight_target_ > 0.0f ? -0.88f : 0.88f;
            stance_flipped_ = true;
        }
    }
    wheel_ask_ = wheel_ask;
    // pass M-2: a long exhale's pole round (once)
    if (f.exhale_age < 2) exhale_wheel_ = false;
    if (f.exhale_size == 3 && f.exhale_age >= 24 && f.exhale_age < 170 && !exhale_wheel_ && s.grounded) wheel_ask_ = true;
    // round 2 (the juries: "after the strike she just stands about"): the first strike's exhale ends in the same
    // practised wheel of the pole, once the breath has gone out of her (its flame throws embers as it comes round)
    if (f.exhale_size == 1 && f.exhale_links >= 1 && f.exhale_age >= 2 && f.exhale_age < 170 && !exhale_wheel_ && s.grounded) wheel_ask_ = true;
    // each act's weight in her posture: the one she is moving into, and the one she is leaving
    act_w_ = {};
    {
        const float into = st::smoothstep(0.0f, static_cast<float>(st::max_of(act_move_, 1)), static_cast<float>(act_age_));
        if (act_prev_ != figure_act_none) act_w_[static_cast<std::size_t>(act_prev_)] = 1.0f - into;
        if (act_ != figure_act_none) act_w_[static_cast<std::size_t>(act_)] = into;
    }
    const float act_hold = static_cast<float>(st::max_of(act_age_ - act_move_, 0)) * step_s;   // seconds into the act's hold
    const float w_scarf = act_w_[static_cast<std::size_t>(figure_act_scarf)];
    const float w_look = act_w_[static_cast<std::size_t>(figure_act_look_back)];
    const float w_lean = act_w_[static_cast<std::size_t>(figure_act_lean)];
    const float w_stretch = act_w_[static_cast<std::size_t>(figure_act_stretch)];
    const float w_crouch = act_w_[static_cast<std::size_t>(figure_act_crouch)];
    const float w_wheel = act_w_[static_cast<std::size_t>(figure_act_wheel)];
    const float cam = -s.facing;                 // the sense of a turn toward the camera (her yaw falls facing +x, grows facing -x)
    // the gust (the scarf's act): it comes by itself, lifts the scarf's end, the braid and the coat, and dies away
    {
        float blowing = 0.0f;
        if (act_ == figure_act_scarf) {
            const float age = static_cast<float>(act_age_);
            blowing = st::smoothstep(4.0f, 30.0f, age) * (1.0f - st::smoothstep(112.0f, 168.0f, age)) * (0.82f + 0.18f * std::sin(0.23f * age));
        }
        gust_ = approach(gust_, blowing, 0.022f);
    }
    if (tap_age_ < 1000) ++tap_age_;
    akimbo_.x = w_lean;
    akimbo_.v = 0.0f;
    yoke_ = w_stretch;
    // out of a stop and out of breath: as she comes up out of the brace she leans on the staff she dug in, both
    // hands on it, her back round, her head down, heaving; then she has her breath back and stands
    if (stop_age_ == 1) winded_by_ = st::smoothstep(0.18f, 0.42f, exert_);
    // (the rework's stop is over in 4 steps, pass L's in 9: she stands still five steps sooner, so the lean on the staff
    // ends at step 96 of the stop, not 104, and her first act still comes within 1.2 s of her standing still)
    const bool leaning = s.grounded && ground_state_ == ground_stand && stop_age_ >= 30 && stop_age_ < 96 && brake_staff_ && s.strike_phase == 0;
    spring_to(winded_, leaning ? winded_by_ : 0.0f, leaning ? 11.0f : 8.5f, 0.85f);
    // (her hand is at the scarf's knot a little after the gust has come, and stays while it blows)
    tidy_.x = st::smoothstep(0.15f, 1.0f, w_scarf);
    tidy_.v = 0.0f;
    spring_to(weight_, s.grounded && ground_state_ == ground_stand ? weight_target_ : 0.0f, 6.0f, 0.72f);
    // the pole's tap: lifted a hand's breadth and set down, and once more, smaller
    const float tap_t = static_cast<float>(tap_age_);
    const float tap = tap_age_ < 30 ? std::sin(pi * tap_t / 30.0f) : (tap_age_ >= 35 && tap_age_ < 55 ? 0.5f * std::sin(pi * (tap_t - 35.0f) / 20.0f) : 0.0f);
    // the glance, in the moment before her first act: up to the nearest thing she could strike (a lamp's port
    // before any iron) within 7 m
    float look_yaw = 0.0f;
    float look_pitch = 0.0f;
    const bool glance = waiting && act_ == figure_act_none && act_n_ == 0 && act_age_ > 5 && act_age_ + 8 < act_len_;
    if (glance) {
        bool found = false;
        if (f.world != nullptr) {
            float best = 7.0f * 7.0f;
            const st::Vec2 eye{b.pos.x, b.pos.y + 1.6f};
            bool lamp = false;
            for (const st::StrikePoint& q : f.world->points) {
                if (!q.sweep || !q.present) continue;
                const st::Vec2 d = q.at - eye;
                const float d2 = st::length_sq(d);
                // (a lamp's port before any iron: it is the lamps she looks to)
                const bool port = q.lamp >= 0;
                if (d2 >= 7.0f * 7.0f || (lamp && !port)) continue;
                if (d2 < best || (port && !lamp)) {
                    lamp = port;
                    best = d2;
                    found = true;
                    const bool behind = d.x * s.facing < -0.3f;
                    // behind her: the head comes round over the shoulder, toward the camera
                    look_yaw = behind ? -1.15f * std::cos(yaw_.x) : -0.30f * std::cos(yaw_.x);
                    look_pitch = -st::clamp_of(std::atan2(d.y, st::max_of(std::fabs(d.x), 0.4f)), -0.5f, 0.75f) * 0.75f;
                }
            }
        }
        if (!found) {
            look_yaw = -0.45f * std::cos(yaw_.x);
            look_pitch = -0.10f;
        }
    } else if (idle) {
        look_pitch = 0.05f;
    }
    spring_to(look_yaw_, look_yaw, 12.0f, 0.8f);
    spring_to(look_pitch_, look_pitch, 12.0f, 0.8f);

    const float g = moving_.x;                  // 0 standing .. 1 moving
    const float r = s.run;
    const float sp = s.sprint;
    const float dr = drive_.x;
    spring_to(settle_, 0.0f, 15.0f, 0.55f);
    const float sk = skid_.x * st::lerp(0.72f, 1.0f, st::smoothstep(3.2f, 5.6f, skid_speed_));   // the brace: deeper out of a sprint
    const float skt = skid_trunk_.x * st::lerp(0.9f, 1.0f, st::smoothstep(3.2f, 5.6f, skid_speed_));   // ... as her trunk takes it
    const float rk = rock_.x;                   // the stop's end: her trunk comes on over her feet
    const float ls = stance_lead_ == 0 ? 1.0f : -1.0f;
    const float bs = skid_front_ == 0 ? -1.0f : 1.0f;   // the brace turns her hips with its front foot
    // a plant and pivot (the turn at speed): the brake (her arms go on, thrown by her speed), the dip (low over the
    // planted leg while she comes round), by the steps since the plant; shallower out of a jog
    const float pvt = static_cast<float>(pivot_age_);
    const float pv_on = (pivot_age_ < 60 && s.grounded) ? st::smoothstep(2.0f, 4.4f, pivot_speed_) : 0.0f;
    // (the rework: the body is round in 4 steps, pass L2's turn in 12, and is away the new way at 6 m/s while the pivot is
    // still drawn: the brake's arms come on over 5 steps, not 3, and the dip over 11, not 8, so that nothing of her
    // changes its pace at a stroke on top of the body's own)
    const float pv_brake = pv_on * st::smoothstep(0.0f, 5.0f, pvt) * (1.0f - st::smoothstep(6.0f, 10.5f, pvt));
    const float pv = pv_on * st::smoothstep(0.0f, 11.0f, pvt) * (1.0f - st::smoothstep(20.0f, 34.0f, pvt));
    // (the pivot's middle beat: she stands square to the camera, low, her legs wide, her arms out to her sides:
    // her right hand on the pole planted there, her left low and wide; nothing of them crosses her trunk)
    const float pv_square = turn_age_ < 1000 ? pv_on * st::smoothstep(8.5f, 13.0f, pvt) * (1.0f - st::smoothstep(19.5f, 25.0f, pvt)) : 0.0f;
    pivot_square_ = pv_square;
    const float cr = st::max_of(crouch_.x, -0.04f);
    const float hd = hand_down_.x;
    const float wt = weight_.x;
    const float wn = winded_.x;
    const float ak = st::max_of(akimbo_.x, wn);
    const float back = st::clamp01(-wt);         // her weight on the back leg: she slouches, the staff against her shoulder
    const float fore = st::clamp01(wt);          // on the front leg: she stands up into it, the staff at arm's length
    const float rest = back * (1.0f - ak);
    const float ph0 = two_pi * frac(cycle_);     // foot 0 meets the ground at 0
    const float phs = frac(2.0f * cycle_);       // a foot meets the ground at 0
    const float low_at = st::lerp(0.12f, s.duty, r);   // where in a step the pelvis is lowest
    const float still = 1.0f - g;
    const float walk = g * (1.0f - r);           // 1 at a walk, 0 at rest and at a run
    breath_now_ = breath * deep * (0.3f + 0.7f * still);
    // no two strides alike: two slow, smooth wanderings along the ground she covers (her own, never a rule's)
    auto wander = [this](float per_metre, std::uint32_t salt) {
        const float along = dist_ * per_metre;
        const float cell = std::floor(along);
        auto at_cell = [salt](float n) {
            std::uint32_t h = static_cast<std::uint32_t>(static_cast<std::int32_t>(n)) * 2654435761u + salt;
            h ^= h >> 15u;
            h *= 2246822519u;
            h ^= h >> 13u;
            return static_cast<float>(h & 0xFFFFu) / 32767.5f - 1.0f;
        };
        return st::lerp(at_cell(cell), at_cell(cell + 1.0f), st::smoothstep(0.0f, 1.0f, along - cell));
    };
    const float vary_a = wander(0.31f, 0x51u) * g;
    const float vary_b = wander(0.47f, 0xA7u) * g;
    // (pass L2: she runs with a bounce, more at a sprint: nothing of her glides level)
    // (the rework: a brake holds no bounce. Its cycle stands still while the body's speed goes from 6 m/s through 0 to 6
    // the other way in 4 steps, and the low point of the bounce, which follows that speed, would drop her hips 5 cm
    // in a step: the bounce goes out over the brake's first 3 steps and comes back as she drives)
    const float bob = -(st::lerp(0.042f, 0.046f, r) + 0.010f * sp) * (1.0f + 0.12f * vary_b) * std::cos(two_pi * (phs - low_at)) *
                      (1.0f - pv_on * st::smoothstep(0.0f, 3.0f, pvt) * (1.0f - st::smoothstep(14.0f, 24.0f, pvt)));

    // ---- on the ground: standing, the cycle, the start, the stop, the turn, the landing's fold ----
    // (walking, the pelvis is lowest just after a foot takes the weight and highest as she passes over it; running,
    // lowest in the middle of the stance and highest in the flight; she runs tall, and low only when she starts.
    // At rest she stands in a stance, never a plumb line: on the back leg, hips forward and shoulders round, the
    // staff against her shoulder; or up on the front leg, chest open, the staff at arm's length)
    // (a stop: she sits back into a brace, low, her trunk leaning back against her speed; then what is left of that
    // speed brings her hips and her trunk on over her front foot, and she rises)
    at(ch_hip_h) = stand_hip - g * st::lerp(0.030f, 0.015f, r) + g * bob - 0.085f * dr - 0.24f * sk + 0.045f * rk * sk - 0.19f * pv - 0.04f * pv_brake - cr - 0.31f * hd +
                   still * (0.006f * breath * deep - 0.010f * back - 0.006f * fore - 0.015f * ak - 0.035f * wn - 0.022f * (1.0f - wt * wt)) + 0.045f * tiptoe_.x - settle_.x;
    at(ch_hip_x) = g * st::lerp(0.0f, 0.02f, r) + 0.012f * walk * std::sin(two_pi * (phs - low_at)) + 0.04f * dr - 0.16f * sk + 0.24f * rk +
                   still * (-0.005f * back + 0.090f * fore + 0.034f * sway + 0.013f * sway2 - 0.07f * ak) - 0.12f * cr - 0.05f * hd;
    const float gl = g * (1.0f - st::clamp01(skid_trunk_.x));   // (the stride's forward lean lets go in a stop: the brace has her trunk)
    at(ch_pitch) = (gl * (st::lerp(5.5f, 6.5f, r) + 4.0f * sp + 1.3f * vary_a + st::lerp(3.6f, 1.5f, r) * std::sin(two_pi * (phs - low_at))) + 9.0f * dr - 22.0f * skt + 18.0f * rk +
                    still * (-1.5f * back + 3.5f * fore + 9.0f * ak + 8.0f * wn + 2.0f * exert_ + 0.9f * breath * exert_)) * deg + 0.92f * cr + 0.42f * hd;
    const float spine_cycle = g * st::lerp(5.5f, 4.5f, r) * deg * std::cos(two_pi * (phs - low_at));
    at(ch_bend_lo) = (gl * (st::lerp(1.0f, 3.0f, r) + 2.0f * sp) + 4.0f * dr - 2.0f * skt + 4.0f * rk + 3.0f * pv + still * (3.0f * back - 2.5f * fore - 1.8f * sway + 5.0f * ak + 2.5f * exert_)) * deg +
                     0.5f * spine_cycle + 0.95f * cr + 0.12f * hd;
    at(ch_bend_hi) = (gl * (st::lerp(1.5f, 4.0f, r) + 3.5f * sp) + 5.0f * dr - 4.0f * skt + 7.0f * rk + 5.0f * pv +
                      still * (7.0f * back - 3.0f * fore - 5.0f * breath * st::min_of(deep, 2.0f) + 7.0f * ak + 4.0f * exert_)) * deg +
                     spine_cycle + 1.15f * cr + 0.15f * hd;
    // pass M-2: the breath's heat: she runs further over, her chest low and driving (her head stays on the lane)
    at(ch_pitch) += 7.0f * deg * heat_ * g * r;
    at(ch_bend_hi) += 4.0f * deg * heat_ * g * r;
    // (her hips and her shoulders turn against each other, the more the faster she goes)
    at(ch_twist) = (-g * (st::lerp(9.0f, 13.0f, r) + 2.0f * sp) * std::cos(ph0) + still * ls * (-5.0f * back + 4.0f * fore) + 8.0f * bs * sk) * deg;
    at(ch_ctwist) = (g * (st::lerp(13.0f, 20.0f, r) + 6.0f * sp) * std::cos(ph0 - 0.35f) + still * ls * (4.0f * back - 3.0f * fore) - 4.0f * bs * sk) * deg;
    // (at rest the hip of the leg that carries her stands high, the other hangs: that is what lets its knee go soft)
    at(ch_roll) = (-g * st::lerp(5.0f, 3.0f, r) * std::sin(ph0) - still * ls * 14.0f * wt) * deg;
    at(ch_croll) = (g * st::lerp(4.0f, 3.0f, r) * std::sin(ph0) + still * ls * 6.0f * wt) * deg;
    at(ch_ctwist) += 0.15f * look_yaw_.x * still;   // her chest follows a look over the shoulder a little (the staff stays where it stands)
    at(ch_twist) += 0.05f * look_yaw_.x * still;
    // (and a look up at a lamp lifts her chest and takes her weight back a little: the whole of her looks)
    at(ch_bend_hi) += 0.30f * st::min_of(look_pitch_.x, 0.0f) * still;
    at(ch_bend_lo) += 0.08f * st::min_of(look_pitch_.x, 0.0f) * still;
    at(ch_hip_x) += -0.04f * st::min_of(look_pitch_.x, 0.0f) * still;   // (her hips come under her lifted chest: she never leans back like a plank)
    at(ch_shrug) = still * 0.0150f * (breath + 1.0f) * st::min_of(deep, 2.2f) + 0.010f * tidy_.x;
    const float lean_all = at(ch_pitch) + at(ch_bend_lo) + at(ch_bend_hi);
    at(ch_neck) = -0.45f * (at(ch_bend_lo) + at(ch_bend_hi)) + (5.0f * walk + 4.0f * still * back) * deg;
    // (walking her head leads a little and nods once a step; at rest it hangs a little on the back leg and lifts
    // with every breath)
    at(ch_head_p) = 0.28f * lean_all + 7.0f * deg * dr * g + look_pitch_.x - 0.50f * hd + (-3.0f * skt - 4.0f * rk + 5.0f * pv) * deg +
                    (walk * (2.0f + 2.2f * std::cos(two_pi * (phs - low_at - 0.18f))) + 1.6f * vary_b * g +
                     still * (6.0f * tap + 4.0f * ak + 12.0f * wn * (0.6f - 0.4f * breath) + 4.5f * back - 2.0f * fore - 1.4f * breath * st::min_of(deep, 2.0f))) * deg;
    at(ch_head_y) = look_yaw_.x;
    // the arms: opposite the legs, a little late; the right carries the pole and swings half as far. The free arm
    // swings from the shoulder: its elbow loose (it opens on the way back, folds late on the way forward)
    const float ga = g * (1.0f - st::clamp01(skid_.x));   // the gait's arms let go at once in a stop (the brace takes them)
    // (pass L2: at a run the free arm pumps fully from the shoulder, its elbow bent: the hand comes up before her
    // chest and the elbow drives back past her coat, where it shows; the arm that carries the pole pumps with it)
    const float swing = (st::lerp(33.0f, 54.0f, r) + 12.0f * sp) * (1.0f + 0.30f * dr) * (1.0f + 0.13f * vary_a) * (1.0f + 0.28f * heat_ * r);
    const float sw0 = -std::cos(ph0 - 0.45f);
    const float sw1 = std::cos(ph0 - 0.45f);
    const float late0 = -std::cos(ph0 - 0.45f - 0.85f);
    const float fold = cr / 0.2f;
    // (in the brace the free arm goes out low ahead of her, a counterweight; it swings on with her trunk)
    // (a plant and pivot: her speed throws both arms on ahead of her; through the turn they swing out wide, low)
    const float gp = ga * (1.0f - 0.85f * st::max_of(pv, pv_brake));   // the gait's arms give way to the pivot's
    arm(0, gp * (swing * sw0 - 8.0f * r) + still * (-5.0f - 7.0f * back + 8.0f * fore + 36.0f * ak) + 34.0f * sk + 22.0f * rk + 52.0f * pv_brake + 8.0f * pv + 14.0f * fold + 58.0f * hd,
        5.0f + 3.0f * g * r + 16.0f * sk + 12.0f * pv_brake + 38.0f * pv + 10.0f * fold + still * (1.5f * breath * deep + 4.0f * ak),
        gp * st::lerp(15.0f + 24.0f * st::clamp01(0.5f + 0.5f * late0), 92.0f + 15.0f * sw0 + 7.0f * vary_b, r) +
            still * (9.0f + 7.0f * back + 50.0f * ak + 2.0f * breath * deep) + 28.0f * sk - 8.0f * rk + 26.0f * fold + 30.0f * st::max_of(pv, pv_brake));
    if (tidy_.x > 0.001f) {
        // her free hand at the scarf's knot, under her chin
        const float sc = st::clamp01(tidy_.x) * still;
        at(ch_arm + 0) = st::lerp(at(ch_arm + 0), 58.0f * deg, sc);
        at(ch_arm + 1) = st::lerp(at(ch_arm + 1), 8.0f * deg, sc);
        at(ch_arm + 2) = st::lerp(at(ch_arm + 2), 124.0f * deg, sc);
        at(ch_head_p) += 10.0f * deg * sc;
    }
    const float staff_walk = g * (1.0f - st::smoothstep(0.15f, 0.45f, r));   // walking with the staff
    arm(1, gp * st::lerp(-8.0f + st::lerp(0.5f, 0.66f, r) * swing * sw1, 15.0f + 17.0f * std::cos(ph0 + 0.5f), staff_walk / st::max_of(g, 0.001f)) +
               still * (12.0f + 6.0f * rest + 24.0f * fore * (1.0f - ak) + 30.0f * ak + 3.5f * sway + 20.0f * std::fabs(look_yaw_.x)) + 58.0f * st::min_of(1.7f * sk, 1.0f) + 6.0f * rk + 6.0f * pv_brake + 14.0f * pv - 10.0f * fold - 30.0f * hd,
        8.0f + 12.0f * sk + 4.0f * pv_brake + 8.0f * pv + 14.0f * fold + 16.0f * hd,
        gp * (st::lerp(38.0f, 66.0f + 10.0f * sw1, r) - 14.0f * sp) + 40.0f * st::max_of(pv, pv_brake) + staff_walk * (30.0f - 7.0f * std::cos(ph0 + 0.5f)) +
            still * (72.0f + 16.0f * tap + 24.0f * rest - 38.0f * fore * (1.0f - ak) - 10.0f * ak + 2.5f * breath * deep) * (1.0f - hd) + 36.0f * sk * (1.0f - still) - 30.0f * sk * still + 30.0f * hd);
    if (pv_on > 0.0f) {
        // the pivot: in the brake her right hand takes the pole out before her (it is dug in there, or stood
        // upright to be planted at her side as she comes round); square to the camera both arms are out wide
        const float out_fwd = pv_brake * (turn_age_ < 1000 ? (post_from_ < 8 ? 1.0f : 0.25f) : 0.0f);
        at(ch_arm + 3) = st::lerp(at(ch_arm + 3), 56.0f * deg, out_fwd);
        at(ch_arm + 5) = st::lerp(at(ch_arm + 5), 40.0f * deg, out_fwd);
        at(ch_arm + 0) = st::lerp(at(ch_arm + 0), 4.0f * deg, pv_square);
        at(ch_arm + 1) = st::lerp(at(ch_arm + 1), 56.0f * deg, pv_square);
        at(ch_arm + 2) = st::lerp(at(ch_arm + 2), 26.0f * deg, pv_square);
        // (her right hand is out at her side a little before the rest of her is square: the pole goes out with it)
        const float hand_out = turn_age_ < 1000 ? pv_on * st::smoothstep(8.0f, 12.5f, pvt) * (1.0f - st::smoothstep(19.5f, 25.0f, pvt)) : 0.0f;
        at(ch_arm + 3) = st::lerp(at(ch_arm + 3), 6.0f * deg, hand_out);
        at(ch_arm + 4) = st::lerp(at(ch_arm + 4), 68.0f * deg, hand_out);
        at(ch_arm + 5) = st::lerp(at(ch_arm + 5), 18.0f * deg, hand_out);
    }
    {
        // the carried pole swinging over the top (a change of facing): her hand lifts it to her chest while it
        // stands upright (under her dipped hips its butt would go into the ground), and lets it down behind her
        const float px = std::fabs(pole_turn_.x);
        const float over = st::smoothstep(0.1f, 0.8f, px) * (1.0f - st::smoothstep(1.5f, 2.3f, px)) * (s.grounded ? 1.0f : 0.0f);
        at(ch_arm + 3) = st::lerp(at(ch_arm + 3), 24.0f * deg, over);
        at(ch_arm + 5) = st::lerp(at(ch_arm + 5), 114.0f * deg, over);
    }
    if (wn > 0.001f) {
        // out of breath: she holds the staff off at arm's length and hangs between her arms (the staff stands, it
        // is never hugged: her head is clear of it)
        const float w = st::clamp01(wn) * still;
        at(ch_arm + 3) = st::lerp(at(ch_arm + 3), 76.0f * deg, w);
        at(ch_arm + 4) = st::lerp(at(ch_arm + 4), 6.0f * deg, w);
        at(ch_arm + 5) = st::lerp(at(ch_arm + 5), 16.0f * deg, w);
        at(ch_arm + 0) = st::lerp(at(ch_arm + 0), 70.0f * deg, w);
        at(ch_arm + 2) = st::lerp(at(ch_arm + 2), 22.0f * deg, w);
    }
    // the carried pole: level and low at a walk, its hooded end lifting behind her as she runs
    // (pass L2: it is carried in one hand near its balance point and lives with her stride: it see-saws about her
    // hand, a little after the hand's own swing (its butt lifts as the hand comes forward, its hooded end as the
    // hand goes back), and jolts with every footfall; at a sprint it trails lower and swings more, and its jolt
    // is nearly as large as its see-saw is slow: it is level for a moment in every stride, never for a row of them)
    const float seesaw = std::cos(ph0 - 0.45f - 0.75f);
    const float jolt = std::cos(2.0f * ph0 - 1.2f);
    at(ch_pole) = (g * (st::lerp(165.0f, 159.0f, r) + 6.0f * sp + 2.5f * vary_b + r * ((11.0f + 5.0f * sp) * seesaw + (2.5f + 4.5f * sp) * jolt)) + still * 95.0f) * deg;
    // pass M-2: from link 3 the pole trails low behind her, the ribbon streaming off its tip
    at(ch_pole) = st::lerp(at(ch_pole), 184.0f * deg, st::smoothstep(0.30f, 0.50f, heat_) * g * r);
    at(ch_pole) = st::lerp(at(ch_pole), 112.0f * deg, st::clamp01(sk));
    at(ch_pole) = st::lerp(at(ch_pole), 150.0f * deg, st::max_of(pv, pv_brake));   // a pivot: carried, as it comes over the top
    at(ch_pole) = st::lerp(at(ch_pole), 150.0f * deg, st::clamp01(hd * 1.5f));   // a hard landing: held out behind her
    at(ch_rot) = 0.0f;
    at(ch_hand2) = still * ak;
    // the legs follow the feet on the ground: their channels hold what the solver found
    for (std::int32_t ch = ch_leg; ch < ch_leg + 6; ++ch) at(ch) = shown_[static_cast<std::size_t>(ch)];

    // ---- the idle's acts: her whole posture, over her stance (pass L2). Each must read as a black silhouette at
    // the size she has on the screen; breath and sway do not, and a shift of weight in depth cannot be seen ----
    float act_toes = 0.0f;                       // up on her toes (the top of the stretch)
    touch_ = 0.0f;
    if (s.grounded && ground_state_ == ground_stand) {
        const float lean_before = at(ch_pitch) + at(ch_bend_lo) + at(ch_bend_hi);
        const float bend_before = at(ch_bend_lo) + at(ch_bend_hi);
        auto to_arm = [&](std::int32_t i, float a_swing, float a_out, float a_elbow, float w) {
            const std::size_t n = static_cast<std::size_t>(ch_arm + 3 * i);
            v[n] = st::lerp(v[n], a_swing * deg, w);
            v[n + 1] = st::lerp(v[n + 1], a_out * deg, w);
            v[n + 2] = st::lerp(v[n + 2], a_elbow * deg, w);
        };
        // a hand to the scarf, a gust: she leans into the wind a little and turns her face from it
        at(ch_pitch) += 2.5f * deg * gust_;
        at(ch_head_y) += cam * 0.24f * w_scarf;
        at(ch_shrug) += 0.010f * gust_;
        // a look back along the street: the head first, then the chest (and coming back, the head first again);
        // her weight goes to her back leg, her free hand to her hip (solve)
        const bool going_back = act_ == figure_act_look_back;
        const float look_head = going_back ? st::smoothstep(0.0f, 0.72f, w_look) : st::smoothstep(0.28f, 1.0f, w_look);
        const float look_chest = going_back ? st::smoothstep(0.30f, 1.0f, w_look) : st::smoothstep(0.0f, 0.70f, w_look);
        at(ch_ctwist) += cam * 0.72f * look_chest;
        at(ch_twist) += cam * 0.15f * look_chest;
        at(ch_head_y) += cam * 2.25f * look_head;
        at(ch_head_p) += -4.0f * deg * look_head;
        at(ch_hip_x) += -0.030f * w_look;
        at(ch_bend_hi) += -3.0f * deg * w_look;
        to_arm(0, -25.0f, 45.0f, 60.0f, w_look);
        {
            // (in its hold she cranes to see further down the street: up on her toes, her chin lifted, and down again)
            const float crane = going_back ? st::smoothstep(0.30f, 0.55f, act_hold) * (1.0f - st::smoothstep(0.85f, 1.10f, act_hold)) : 0.0f;
            act_toes = st::max_of(act_toes, 0.75f * crane);
            at(ch_head_p) += -7.0f * deg * crane;
            at(ch_bend_hi) += -3.0f * deg * crane;
        }
        // (the staff behind her, after a change of side: her right arm hangs back to it)
        to_arm(1, -32.0f, 8.0f, 22.0f, staff_back_ * still);
        // leaning on the staff with both hands (the lean itself is `ak`, above): further over, her hips back, her
        // head up over her hands; one knee soft, the other foot crossed behind at the ankle (step_feet)
        at(ch_hip_x) += -0.05f * w_lean;
        at(ch_hip_h) += -0.020f * w_lean;
        at(ch_pitch) += -2.0f * deg * w_lean;
        at(ch_bend_hi) += -4.0f * deg * w_lean;
        at(ch_head_p) += -6.0f * deg * w_lean;
        to_arm(1, 60.0f, 6.0f, 40.0f, w_lean);
        if (act_ == figure_act_lean) {
            // (in its hold her weight settles further onto the staff and her head goes down toward her hands, and
            // she looks up along the lane again)
            const float rest_on = st::smoothstep(0.35f, 0.70f, act_hold) * (1.0f - st::smoothstep(1.05f, 1.40f, act_hold));
            at(ch_pitch) += 5.0f * deg * rest_on;
            at(ch_bend_hi) += 6.0f * deg * rest_on;
            at(ch_hip_x) += -0.03f * rest_on;
            at(ch_head_p) += 20.0f * deg * rest_on;
        }
        // the staff across her shoulders behind her neck, both arms hung over it: she turns to the camera, her
        // back arches, she comes up on her toes, and turns her trunk one way and the other under it
        {
            const float u = act_ == figure_act_stretch ? st::clamp01(act_hold / 1.5f) : 0.0f;
            const float turn = std::sin(two_pi * u) * (1.0f - std::cos(two_pi * u)) * 0.77f;   // (0 at both ends, and its pace too)
            at(ch_ctwist) += (cam * 0.45f + 0.50f * turn) * w_stretch;
            at(ch_croll) += 5.0f * deg * turn * w_stretch;
            at(ch_bend_lo) += -10.0f * deg * w_stretch;
            at(ch_bend_hi) += -16.0f * deg * w_stretch;
            at(ch_pitch) += -3.0f * deg * w_stretch;
            at(ch_hip_x) += 0.05f * w_stretch;
            at(ch_head_p) += -12.0f * deg * w_stretch;
            at(ch_hand2) = st::max_of(at(ch_hand2), w_stretch);
            to_arm(0, 8.0f, 72.0f, 96.0f, w_stretch);
            to_arm(1, 8.0f, 72.0f, 96.0f, w_stretch);
            act_toes = 0.5f * w_stretch * 0.5f * (1.0f - std::cos(two_pi * u));
        }
        // a crouch: down on her heels, one knee up and her forearm on it (solve), the other knee low, her back
        // round, her eyes on the stone; her right hand high on the staff
        at(ch_hip_h) = st::lerp(at(ch_hip_h), 0.50f, w_crouch);
        at(ch_hip_x) = st::lerp(at(ch_hip_x), -0.02f, w_crouch);
        at(ch_roll) *= 1.0f - w_crouch;
        at(ch_croll) *= 1.0f - w_crouch;
        at(ch_pitch) += 9.0f * deg * w_crouch;
        at(ch_bend_lo) += 8.0f * deg * w_crouch;
        at(ch_bend_hi) += 10.0f * deg * w_crouch;
        at(ch_head_p) += 16.0f * deg * w_crouch;
        at(ch_head_y) += 0.20f * std::sin(two_pi * act_hold / 1.7f) * w_crouch * (act_ == figure_act_crouch ? 1.0f : 0.0f);
        to_arm(0, 58.0f, 12.0f, 66.0f, w_crouch);
        to_arm(1, 84.0f, 8.0f, 38.0f, w_crouch);
        if (act_ == figure_act_crouch) {
            // (in its hold her free hand goes down to the stone she is looking at, and back to her knee)
            touch_ = st::smoothstep(0.25f, 0.50f, act_hold) * (1.0f - st::smoothstep(0.80f, 1.05f, act_hold));
            at(ch_pitch) += 7.0f * deg * touch_;
            at(ch_bend_hi) += 4.0f * deg * touch_;
            at(ch_head_p) += 6.0f * deg * touch_;
        }
        // the small wheel: her hand takes the staff out before her (the wheel itself is the flourish's, below)
        to_arm(1, 64.0f, 12.0f, 46.0f, w_wheel * (flourish_left_ > 0 ? 0.0f : 1.0f));
        // (her neck and her head answer what the acts did to her spine, as they answer her stance's)
        at(ch_neck) += -0.45f * (at(ch_bend_lo) + at(ch_bend_hi) - bend_before);
        at(ch_head_p) += 0.28f * (at(ch_pitch) + at(ch_bend_lo) + at(ch_bend_hi) - lean_before);
    }

    // ---- in the air: the push-off, the launch, the top, the reach ----
    if (s.air || s.void_cut) {
        const float rj = run_jump_;
        const bool fall = air_kind_ == 1 || s.void_cut;
        const bool spring = air_kind_ == 2;
        const float u = air_u_;
        // a fall from height (walked off a ledge, or come down far below where she left the ground): the arms
        // lift, the legs open, the coat opens. A jump back to its own height is never one, however fast it lands.
        const float drop = fall_from_ - b.pos.y;
        const float far_fall = fall ? st::smoothstep(0.22f, 0.85f, drop)
                                    : st::max_of(st::smoothstep(0.30f, 1.0f, takeoff_y_ - b.pos.y), st::smoothstep(1.45f, 2.3f, drop));
        // A standing jump: a stretch out of the ground (the arms and the pole thrown up), the knees gathered, a
        // tight tuck at the top with the pole across her in both hands, then she opens and her legs go down for
        // the ground. Nothing is held: the tuck is one moment of a curve.
        static constexpr AirTable stand_jump = {{
            {0.00f, {0.992f, 0.00f, -1.0f, -4.0f, -7.0f, -10.0f, 2.0f, 3.0f, -55.0f, -4.0f, 4.0f, -60.0f, 150.0f, 6.0f, 14.0f, 100.0f, 8.0f, 44.0f, 90.0f, 0.0f}},
            {0.13f, {0.992f, 0.00f, -2.0f, -5.0f, -9.0f, -14.0f, 3.0f, 4.0f, -62.0f, -8.0f, 6.0f, -62.0f, 162.0f, 6.0f, 8.0f, 122.0f, 8.0f, 30.0f, 88.0f, 0.0f}},
            {0.30f, {0.960f, 0.00f, 5.0f, 6.0f, 8.0f, -2.0f, 62.0f, 84.0f, -30.0f, 18.0f, 56.0f, -45.0f, 112.0f, 10.0f, 46.0f, 98.0f, 8.0f, 56.0f, 108.0f, 0.5f}},
            {0.50f, {0.900f, -0.02f, 12.0f, 14.0f, 18.0f, 10.0f, 128.0f, 142.0f, 0.0f, 100.0f, 134.0f, -10.0f, 64.0f, 8.0f, 58.0f, 52.0f, 8.0f, 62.0f, 128.0f, 1.0f}},
            {0.74f, {0.960f, 0.00f, 1.0f, -1.0f, -3.0f, 4.0f, 30.0f, 32.0f, 0.0f, -6.0f, 36.0f, -24.0f, 112.0f, 40.0f, 30.0f, 40.0f, 16.0f, 44.0f, 104.0f, 0.0f}},
            {1.00f, {0.975f, 0.00f, 2.0f, 3.0f, 2.0f, 8.0f, 14.0f, 16.0f, 10.0f, 2.0f, 20.0f, 4.0f, 60.0f, 36.0f, 30.0f, 18.0f, 24.0f, 38.0f, 96.0f, 0.0f}},
        }};
        // A running jump: off one leg, its knee partner driving up, a long diagonal; a leap that sails (the front
        // leg unfolds and reaches, the back leg trails and folds, the pole trailing behind her in one hand); then
        // the back leg comes through and both reach for the ground ahead.
        static constexpr AirTable run_jump = {{
            {0.00f, {0.992f, 0.02f, 13.0f, -3.0f, -6.0f, -6.0f, 60.0f, 100.0f, -20.0f, -18.0f, 6.0f, -55.0f, 120.0f, 8.0f, 30.0f, -10.0f, 10.0f, 40.0f, 196.0f, 0.0f}},
            {0.14f, {0.992f, 0.03f, 17.0f, -4.0f, -8.0f, -9.0f, 84.0f, 104.0f, -15.0f, -28.0f, 8.0f, -62.0f, 152.0f, 8.0f, 18.0f, -34.0f, 12.0f, 26.0f, 204.0f, 0.0f}},
            {0.34f, {0.970f, 0.01f, 14.0f, -5.0f, -7.0f, -5.0f, 78.0f, 70.0f, -5.0f, -30.0f, 14.0f, -55.0f, 112.0f, 16.0f, 24.0f, -44.0f, 14.0f, 20.0f, 186.0f, 0.0f}},
            {0.56f, {0.950f, 0.00f, 11.0f, -1.0f, 1.0f, 0.0f, 66.0f, 36.0f, 8.0f, -22.0f, 40.0f, -44.0f, 76.0f, 26.0f, 26.0f, -34.0f, 14.0f, 20.0f, 174.0f, 0.0f}},
            {0.80f, {0.945f, 0.00f, 12.0f, 6.0f, 6.0f, 6.0f, 52.0f, 22.0f, 14.0f, -4.0f, 80.0f, -14.0f, 46.0f, 34.0f, 32.0f, -8.0f, 22.0f, 30.0f, 152.0f, 0.0f}},
            {1.00f, {0.955f, 0.00f, 7.0f, 4.0f, 2.0f, 10.0f, 27.0f, 13.0f, 16.0f, -4.0f, 38.0f, 6.0f, 56.0f, 36.0f, 34.0f, -26.0f, 30.0f, 30.0f, 132.0f, 0.0f}},
        }};
        // The spring off the planted pole: she is thrown, not lifted. Her legs swing through and lead (she flies
        // feet first, leaning back), she turns over the top and comes down upright, reaching.
        static constexpr AirTable spring_flight = {{
            {0.00f, {0.960f, 0.00f, -6.0f, 0.0f, 0.0f, 0.0f, 70.0f, 60.0f, -10.0f, 50.0f, 70.0f, -20.0f, 30.0f, 12.0f, 30.0f, -10.0f, 12.0f, 30.0f, 140.0f, 0.0f}},
            {0.16f, {0.950f, 0.00f, -18.0f, -4.0f, -4.0f, 6.0f, 76.0f, 16.0f, 0.0f, 58.0f, 30.0f, -10.0f, 64.0f, 30.0f, 20.0f, -30.0f, 14.0f, 20.0f, 214.0f, 0.0f}},
            {0.38f, {0.950f, 0.00f, -9.0f, -8.0f, -10.0f, -8.0f, 42.0f, 10.0f, -30.0f, 8.0f, 30.0f, -40.0f, 150.0f, 30.0f, 14.0f, -40.0f, 20.0f, 16.0f, 210.0f, 0.0f}},
            {0.62f, {0.950f, 0.00f, 3.0f, -2.0f, 0.0f, 2.0f, 32.0f, 20.0f, -5.0f, -10.0f, 46.0f, -30.0f, 122.0f, 40.0f, 30.0f, -22.0f, 26.0f, 30.0f, 190.0f, 0.0f}},
            {0.84f, {0.955f, 0.00f, 6.0f, 4.0f, 3.0f, 8.0f, 30.0f, 22.0f, 12.0f, 0.0f, 40.0f, 0.0f, 82.0f, 38.0f, 38.0f, 0.0f, 30.0f, 36.0f, 148.0f, 0.0f}},
            {1.00f, {0.955f, 0.00f, 6.0f, 4.0f, 2.0f, 10.0f, 24.0f, 16.0f, 16.0f, -2.0f, 26.0f, 6.0f, 70.0f, 38.0f, 36.0f, -10.0f, 30.0f, 32.0f, 128.0f, 0.0f}},
        }};
        // A fall (walked off an edge, or placed in the air): she steps into it, opens, reaches.
        static constexpr AirTable fall_arc = {{
            {0.00f, {0.965f, 0.00f, 6.0f, 3.0f, 2.0f, 4.0f, 26.0f, 26.0f, 8.0f, -10.0f, 30.0f, -12.0f, 30.0f, 20.0f, 30.0f, 6.0f, 16.0f, 40.0f, 128.0f, 0.0f}},
            {0.50f, {0.965f, 0.00f, 6.0f, 3.0f, 2.0f, 4.0f, 26.0f, 26.0f, 8.0f, -10.0f, 30.0f, -12.0f, 30.0f, 20.0f, 30.0f, 6.0f, 16.0f, 40.0f, 128.0f, 0.0f}},
            {0.62f, {0.960f, 0.00f, 4.0f, 2.0f, 0.0f, 6.0f, 24.0f, 30.0f, 10.0f, -8.0f, 36.0f, -6.0f, 44.0f, 28.0f, 32.0f, 2.0f, 22.0f, 38.0f, 127.0f, 0.0f}},
            {0.78f, {0.962f, 0.00f, 3.0f, 3.0f, 1.0f, 8.0f, 20.0f, 22.0f, 12.0f, -4.0f, 28.0f, 0.0f, 54.0f, 34.0f, 32.0f, -2.0f, 26.0f, 34.0f, 126.0f, 0.0f}},
            {0.90f, {0.965f, 0.00f, 3.0f, 3.5f, 2.0f, 9.0f, 18.0f, 18.0f, 13.0f, -2.0f, 24.0f, 4.0f, 52.0f, 35.0f, 32.0f, -4.0f, 28.0f, 33.0f, 125.0f, 0.0f}},
            {1.00f, {0.965f, 0.00f, 3.0f, 3.5f, 2.0f, 9.0f, 17.5f, 16.5f, 13.0f, -1.5f, 22.5f, 5.0f, 52.0f, 35.0f, 32.0f, -4.0f, 29.0f, 33.0f, 125.0f, 0.0f}},
        }};
        static constexpr AirPose fall_far = {0.955f, 0.0f, 1.0f, -1.0f, -6.0f, 12.0f, 21.0f, 30.0f, 14.0f, -9.0f, 38.0f, 4.0f,
                                             142.0f, 26.0f, 34.0f, 104.0f, 22.0f, 40.0f, 100.0f, 0.0f};
        AirPose o = fall ? air_pose_at(fall_arc, u) : (spring ? air_pose_at(spring_flight, u) : air_pose_at(mix_tables(stand_jump, run_jump, rj), u));
        if (far_fall > 0.0f) {
            // (in a long fall she treads the air a little: her legs and arms are never held)
            const float tread = std::sin(two_pi * static_cast<float>(age_) * step_s / 0.46f);
            const float tread2 = std::sin(two_pi * static_cast<float>(age_) * step_s / 0.46f + 1.9f);
            for (std::size_t n = 0; n < air_values; ++n) o[n] = st::lerp(o[n], fall_far[n], far_fall);
            o[6] += 9.0f * far_fall * tread;
            o[7] += 7.0f * far_fall * tread2;
            o[9] -= 9.0f * far_fall * tread;
            o[10] -= 7.0f * far_fall * tread2;
            o[12] += 10.0f * far_fall * tread2;
            o[15] -= 8.0f * far_fall * tread;
        }
        // the take-off's squash, on the take-off step itself and the few after it: the hips low over feet that
        // still hold the ground, the spine coiled, the head down; she opens out of it into the launch
        const float sq = fall ? 0.0f : squash_at(b.air_steps) * (launch_ground_ ? 1.0f : 0.45f);
        // a walk off an edge: while the foot behind her still stands on it she sinks over that leg and the other
        // reaches down into the drop, its toe pointed (she steps off; she is never stood on the air)
        const float step_off = (fall && launch_ground_ && !s.void_cut)
                                   ? st::smoothstep(0.0f, 7.0f, static_cast<float>(b.air_steps)) * (1.0f - st::smoothstep(9.0f, 22.0f, static_cast<float>(b.air_steps)))
                                   : 0.0f;
        o[0] -= 0.13f * step_off;
        o[2] += 5.0f * step_off;
        o[6] = st::lerp(o[6], 20.0f, step_off);
        o[7] = st::lerp(o[7], 5.0f, step_off);
        o[8] = st::lerp(o[8], -26.0f, step_off);
        if (s.anchored) {
            // off the ground: the hips are held to the ground she left (they dip while her feet rise away under
            // the body's own number), then let go of it for the pose's height: a crouch, and a stretch out of it
            const float rise = b.pos.y - launch_floor_;
            // (body stage 1: launch_hip_ and rise are measured on her: taken back to pass O's metres, the channel's)
            const float low = st::max_of(launch_hip_ / ms_.leg_scale() - st::lerp(0.17f, 0.085f, rj) * dip_at(b.air_steps), 0.62f);
            const float w = st::smoothstep(static_cast<float>(push_blend_from), static_cast<float>(push_blend_to), static_cast<float>(b.air_steps));
            at(ch_hip_h) = st::lerp(low - rise / ms_.leg_scale(), o[0], w);
        } else {
            at(ch_hip_h) = o[0] - 0.13f * sq;
        }
        at(ch_hip_x) = o[1] - st::lerp(0.06f, 0.0f, rj) * sq;
        at(ch_pitch) = (o[2] + st::lerp(26.0f, 7.0f, rj) * sq) * deg;
        at(ch_bend_lo) = (o[3] + 14.0f * sq) * deg;
        at(ch_bend_hi) = (o[4] + 19.0f * sq) * deg;
        at(ch_twist) = 0.0f;
        const float sail = spring ? 0.0f : rj * st::smoothstep(0.10f, 0.34f, u) * (1.0f - st::smoothstep(0.56f, 0.86f, u));
        at(ch_ctwist) = sail * 12.0f * deg * (lead_ == 0 ? 1.0f : -1.0f);
        at(ch_roll) = 0.0f;
        at(ch_croll) = 0.0f;
        at(ch_shrug) = 0.014f * (1.0f - st::smoothstep(0.10f, 0.30f, u)) * (fall ? 0.0f : 1.0f);
        at(ch_neck) = -0.45f * (o[3] + o[4]) * deg;
        at(ch_head_p) = (o[5] + 12.0f * sq) * deg;
        at(ch_head_y) = 0.0f;
        leg(lead_, o[6], o[7], o[8]);
        leg(1 - lead_, o[9], o[10], o[11]);
        arm(0, o[12] - 16.0f * sq, o[13], o[14] + 10.0f * sq);
        arm(1, o[15] - 12.0f * sq, o[16], o[17] + 8.0f * sq);
        at(ch_pole) = o[18] * deg;
        at(ch_hand2) = st::clamp01(o[19]);
    } else if (s.mantle) {
        const float k = st::clamp01(static_cast<float>(b.phase_steps) / static_cast<float>(st::max_of(p.mantle_steps, 1)));
        const float up = st::smoothstep(0.30f, 0.80f, k);
        const float stand = st::smoothstep(0.80f, 1.0f, k);
        at(ch_hip_h) = st::lerp(0.95f, 0.90f, up) + 0.04f * stand;
        at(ch_hip_x) = -0.03f * (1.0f - up);
        at(ch_pitch) = st::lerp(8.0f, 30.0f, up) * deg * (1.0f - 0.6f * stand);
        at(ch_bend_lo) = st::lerp(-2.0f, 10.0f, up) * deg;
        at(ch_bend_hi) = st::lerp(-4.0f, 10.0f, up) * deg;
        at(ch_twist) = 0.0f;
        at(ch_ctwist) = 0.0f;
        at(ch_roll) = 0.0f;
        at(ch_croll) = 0.0f;
        at(ch_neck) = -0.2f * (at(ch_bend_lo) + at(ch_bend_hi));
        at(ch_head_p) = st::lerp(-18.0f, 6.0f, up) * deg;
        at(ch_head_y) = 0.0f;
        leg(lead_, st::lerp(12.0f, 98.0f, up) - 50.0f * stand, st::lerp(22.0f, 122.0f, up) - 70.0f * stand, 0.0f);
        leg(1 - lead_, st::lerp(-6.0f, 10.0f, up), st::lerp(16.0f, 32.0f, up), -30.0f * (1.0f - stand));
        arm(0, st::lerp(165.0f, 60.0f, up), 6.0f, st::lerp(8.0f, 70.0f, up));
        arm(1, st::lerp(160.0f, 50.0f, up), 8.0f, st::lerp(8.0f, 75.0f, up));
        at(ch_pole) = 100.0f * deg;
    } else if (s.roll) {
        const float k = st::clamp01(static_cast<float>(b.phase_steps) / static_cast<float>(st::max_of(p.roll_steps, 1)));
        at(ch_hip_h) = 0.50f;
        at(ch_hip_x) = 0.0f;
        at(ch_pitch) = 34.0f * deg;
        at(ch_bend_lo) = 28.0f * deg;
        at(ch_bend_hi) = 30.0f * deg;
        at(ch_twist) = 0.0f;
        at(ch_ctwist) = 0.0f;
        at(ch_roll) = 0.0f;
        at(ch_croll) = 0.0f;
        at(ch_neck) = 10.0f * deg;
        at(ch_head_p) = 60.0f * deg;
        at(ch_head_y) = 0.0f;
        leg(0, 108.0f, 132.0f, 0.0f);
        leg(1, 98.0f, 130.0f, 0.0f);
        arm(0, 64.0f, 6.0f, 86.0f);
        arm(1, 56.0f, 8.0f, 80.0f);
        at(ch_pole) = 168.0f * deg;
        at(ch_rot) = two_pi * k;
    } else if (s.dash) {
        // the rework (ruling 31): the dash, 15 steps at 18 m/s. Low and long, thrown along the ground: her trunk
        // pitched far over, her head up and on the lane, the front knee driven through, the back leg long behind
        // her, the pole trailing level in her right hand, the left arm swept back; in the air the front knee comes
        // higher and the back leg folds a little. Her feet skim: nothing of her stands on the ground at that speed.
        const float k = st::clamp01(static_cast<float>(b.phase_steps) / static_cast<float>(st::max_of(p.dash_steps, 1)));
        const float in_air = b.support >= 0 ? 0.0f : 1.0f;
        const float out = st::smoothstep(0.70f, 1.0f, k);   // (the last steps open toward the run she goes on in)
        at(ch_hip_h) = st::lerp(st::lerp(0.80f, 0.86f, in_air), 0.90f, out);
        at(ch_hip_x) = 0.05f * (1.0f - out);
        at(ch_pitch) = st::lerp(30.0f, 16.0f, out) * deg;
        at(ch_bend_lo) = 6.0f * deg;
        at(ch_bend_hi) = st::lerp(9.0f, 5.0f, out) * deg;
        at(ch_twist) = -6.0f * deg;
        at(ch_ctwist) = 10.0f * deg;
        at(ch_roll) = 0.0f;
        at(ch_croll) = 0.0f;
        at(ch_neck) = -0.45f * (at(ch_bend_lo) + at(ch_bend_hi));
        at(ch_head_p) = st::lerp(-18.0f, -8.0f, out) * deg;
        at(ch_head_y) = 0.0f;
        leg(lead_, st::lerp(52.0f, 68.0f, in_air), st::lerp(72.0f, 96.0f, in_air), -12.0f);
        leg(1 - lead_, st::lerp(-32.0f, -24.0f, in_air), st::lerp(24.0f, 44.0f, in_air), -48.0f);
        arm(0, -38.0f, 18.0f, 26.0f);
        arm(1, 16.0f, 14.0f, 34.0f);
        at(ch_pole) = 192.0f * deg;
        at(ch_hand2) = 0.0f;
    }

    // the rework (ruling 31): the fight's acts that are not sweeps, procedural first poses (presentation only; the
    // animation pass with the blind jury polishes them): the hurt throws her back, arms up; focus kneels on one knee with
    // the staff planted upright before her in both hands; her light out kneels on both knees, head bowed, the staff
    // leaning from her hand; the wave thrusts the staff ahead in both hands from a lunge
    if (f.kind == PoseKind::Hurt) {
        at(ch_hip_h) = 0.92f;
        at(ch_hip_x) = -0.04f;
        at(ch_pitch) = -16.0f * deg;
        at(ch_bend_lo) = -6.0f * deg;
        at(ch_bend_hi) = -8.0f * deg;
        at(ch_twist) = 0.0f;
        at(ch_ctwist) = 0.0f;
        at(ch_neck) = 6.0f * deg;
        at(ch_head_p) = -20.0f * deg;
        leg(lead_, 30.0f, 40.0f, 0.0f);
        leg(1 - lead_, -12.0f, 30.0f, -10.0f);
        arm(0, 120.0f, 30.0f, 40.0f);
        arm(1, 70.0f, 20.0f, 50.0f);
        at(ch_pole) = 60.0f * deg;
        at(ch_hand2) = 0.0f;
    } else if (f.kind == PoseKind::Focus || f.kind == PoseKind::LightOut) {
        const bool out = f.kind == PoseKind::LightOut;
        at(ch_hip_h) = out ? 0.42f : 0.55f;
        at(ch_hip_x) = 0.04f;
        at(ch_pitch) = (out ? 30.0f : 8.0f) * deg;
        at(ch_bend_lo) = (out ? 14.0f : 4.0f) * deg;
        at(ch_bend_hi) = (out ? 18.0f : 6.0f) * deg;
        at(ch_twist) = 0.0f;
        at(ch_ctwist) = 0.0f;
        at(ch_neck) = (out ? 12.0f : 2.0f) * deg;
        at(ch_head_p) = (out ? 40.0f : 12.0f) * deg;
        if (out) {
            leg(lead_, 95.0f, 125.0f, 0.0f);
            leg(1 - lead_, 88.0f, 125.0f, 0.0f);
            arm(0, 10.0f, 10.0f, 10.0f);
            arm(1, 15.0f, 12.0f, 15.0f);
            at(ch_pole) = 150.0f * deg;
            at(ch_hand2) = 0.0f;
        } else {
            leg(lead_, 80.0f, 95.0f, -5.0f);
            leg(1 - lead_, -15.0f, 115.0f, -40.0f);
            arm(0, 55.0f, 10.0f, 60.0f);
            arm(1, 50.0f, 12.0f, 55.0f);
            at(ch_pole) = 95.0f * deg;
            at(ch_hand2) = 1.0f;
        }
    } else if (f.kind == PoseKind::Wave) {
        at(ch_hip_h) = 0.86f;
        at(ch_hip_x) = 0.06f;
        at(ch_pitch) = 16.0f * deg;
        at(ch_bend_lo) = 4.0f * deg;
        at(ch_bend_hi) = 6.0f * deg;
        at(ch_twist) = -8.0f * deg;
        at(ch_ctwist) = 6.0f * deg;
        at(ch_neck) = -4.0f * deg;
        at(ch_head_p) = -6.0f * deg;
        leg(lead_, 55.0f, 50.0f, 0.0f);
        leg(1 - lead_, -30.0f, 25.0f, -20.0f);
        arm(0, 88.0f, 6.0f, 12.0f);
        arm(1, 86.0f, 8.0f, 10.0f);
        at(ch_pole) = 8.0f * deg;
        at(ch_hand2) = 1.0f;
    }

    // pass M-2, the exhale (A7.9): 3 to 5 links, her shoulders drop and her head and chest come down; 6 and more, she
    // lifts her head toward what she lit (and the pole comes round, its foot to the stone: the idle's wheel, below)
    if (f.exhale_size == 1 && f.exhale_links >= 1 && f.exhale_age < 170 && s.grounded) {
        // pass N: one or two links: the breath goes out of her: her shoulders lift a little as she draws it, then
        // drop below where they were as it leaves her, her chest sinks and her head goes down a little and comes up
        const float a = static_cast<float>(f.exhale_age);
        const float in_breath = std::sin(3.14159265f * st::clamp01(a / 26.0f));
        const float out = st::smoothstep(14.0f, 40.0f, a) * (1.0f - st::smoothstep(100.0f, 170.0f, a));
        // (round 2: deep enough to read at the game camera's frame: she bows over it, then straightens)
        at(ch_shrug) += 0.045f * in_breath - 0.060f * out;
        at(ch_head_p) += 22.0f * deg * out;
        at(ch_bend_hi) += 18.0f * deg * out - 7.0f * deg * in_breath;
    }
    if (f.exhale_size >= 2 && f.exhale_age < 200 && s.grounded) {
        const float a = static_cast<float>(f.exhale_age);
        const float e = st::smoothstep(4.0f, 26.0f, a) * (1.0f - st::smoothstep(120.0f, 200.0f, a));
        if (f.exhale_size == 2) {
            at(ch_shrug) -= 0.035f * e;
            at(ch_head_p) += 10.0f * deg * e;
            at(ch_bend_hi) += 6.0f * deg * e;
        } else {
            at(ch_shrug) -= 0.025f * e;
            at(ch_head_p) -= 20.0f * deg * e;
            at(ch_bend_hi) -= 8.0f * deg * e;
        }
    }
    // ---- the strike: an upper-body layer over whatever the legs do ----
    float reach_up = 0.0f;
    if (f.strike != nullptr && f.strike_numbers != nullptr) {
        const st::StrikeState& ss = *f.strike;
        const st::FeelStrike& sn = *f.strike_numbers;
        if (s.strike_phase == 1) {
            // the sweep: a wind-up on the startup steps (the chest opens, the spine arches back), then she goes
            // through with the pole: the chest turns into it, the spine follows, her weight comes forward
            const float su = static_cast<float>(st::max_of(sn.sweep_startup_steps, 1));
            const float ac = static_cast<float>(st::max_of(sn.sweep_active_steps, 1));
            const float k = static_cast<float>(ss.phase_steps);
            // (the aim is held three steps past the contact and its freeze; then the pole's weight takes over)
            const float held_to = contact_k_ > 0 ? static_cast<float>(contact_k_ + 3) : su + ac;
            const float wind = k <= su ? k / su : 1.0f - st::clamp01((k - su) / (0.6f * ac));
            const float through = st::smoothstep(su, su + 0.7f * ac, k) * (1.0f - st::smoothstep(held_to, held_to + 12.0f, k));
            // where the struck point stands against her shoulder: high (a lamp's port): up on her toes, the spine
            // long; level or low: a lunge
            float high = 0.3f;
            if (ss.connected && ss.last_choice.point >= 0 && f.world != nullptr && static_cast<std::size_t>(ss.last_choice.point) < f.world->points.size()) {
                high = st::clamp_of((f.world->points[static_cast<std::size_t>(ss.last_choice.point)].at.y - (b.pos.y + 1.38f)) / 0.6f, -1.0f, 1.0f);
            }
            const float up = st::clamp01(high);
            const float low = st::clamp01(-high) + 0.4f * (1.0f - up);
            reach_up = through * up;
            at(ch_ctwist) += (16.0f * wind - 14.0f * through) * deg;
            at(ch_bend_hi) += (-9.0f * wind + (8.0f - 16.0f * up) * through) * deg;
            at(ch_bend_lo) += (-4.0f * wind + (5.0f - 8.0f * up) * through) * deg;
            at(ch_pitch) += (-3.0f * wind + (5.0f + 3.0f * low) * through) * deg;
            at(ch_hip_x) += -0.03f * wind + (0.07f + 0.03f * low) * through * still;
            at(ch_hip_h) += -0.035f * wind * still - 0.045f * low * through * still;
            at(ch_shrug) += 0.02f * through;
            at(ch_hand2) = 1.0f;
            arm(0, 70.0f, 10.0f, 50.0f);
            arm(1, 30.0f, 16.0f, 96.0f);
            at(ch_head_p) -= (6.0f + 16.0f * up) * deg * through;
        } else if (s.strike_phase == 3) {
            // the plant: over the pole, both hands on it, the legs drawn up behind it: a vault
            at(ch_hand2) = 1.0f;
            const bool latched = ss.latched >= 0;
            at(ch_pitch) = (latched ? 14.0f : 10.0f) * deg;
            at(ch_bend_lo) = 12.0f * deg;
            at(ch_bend_hi) = 14.0f * deg;
            at(ch_head_p) = 26.0f * deg;
            at(ch_neck) = -6.0f * deg;
            at(ch_hip_h) = 0.88f;
            leg(lead_, latched ? 62.0f : 44.0f, latched ? 104.0f : 86.0f, -20.0f);
            leg(1 - lead_, latched ? 34.0f : 24.0f, latched ? 96.0f : 70.0f, -30.0f);
            arm(0, 58.0f, 14.0f, 64.0f);
            arm(1, 40.0f, 14.0f, 80.0f);
        } else if (s.strike_phase == 2) {
            // the gather: the pole pulled to her chest, a half step of recoil
            at(ch_hand2) = 1.0f;
            at(ch_pitch) -= 5.0f * deg;
            at(ch_bend_hi) -= 6.0f * deg;
            arm(0, 42.0f, 12.0f, 110.0f);
            arm(1, 26.0f, 14.0f, 118.0f);
        } else if (s.strike_phase == 4) {
            // pass M-2, the vault in four silhouettes that read at the real camera (the fourth, the flight, is the
            // jump's own air pose after the release)
            const float k = static_cast<float>(f.vault_step);
            const float pf = f.vault_perfect ? 1.0f : 0.0f;
            at(ch_hand2) = 1.0f;
            if (f.vault_step <= 8) {
                // 1 the plant: the pole's butt goes down ahead, both hands high over her head, her chest open
                const float u = st::smoothstep(0.0f, 6.0f, k);
                arm(0, st::lerp(at(ch_arm + 0) / deg, 160.0f, u), 12.0f, st::lerp(at(ch_arm + 2) / deg, 16.0f, u));
                arm(1, st::lerp(at(ch_arm + 3) / deg, 150.0f, u), 14.0f, st::lerp(at(ch_arm + 5) / deg, 22.0f, u));
                at(ch_bend_hi) -= 9.0f * deg * u;
                at(ch_head_p) -= 10.0f * deg * u;
            } else {
                // 2 the pivot: she hangs from her hands and swings up over the bending pole, her knees driving up,
                // her back toward the stone; 3 the release: the legs shoot forward as the pole whips straight
                const float pv_k = st::clamp01((k - 8.0f) / 24.0f);
                const float up = st::smoothstep(0.0f, 0.72f, pv_k);
                const float shoot = st::smoothstep(0.72f, 1.0f, pv_k);
                at(ch_pitch) = (-8.0f - (40.0f + 8.0f * pf) * up + 22.0f * shoot) * deg;
                at(ch_bend_lo) = (14.0f * up - 10.0f * shoot) * deg;
                at(ch_bend_hi) = (8.0f * up - 12.0f * shoot) * deg;
                at(ch_neck) = -4.0f * deg;
                at(ch_head_p) = (18.0f * up - 8.0f * shoot) * deg;
                at(ch_hip_h) = 0.90f;
                const float thigh = st::lerp(24.0f, 112.0f + 10.0f * pf, up) - 28.0f * shoot;
                const float knee = st::lerp(34.0f, 104.0f, up) * (1.0f - shoot) + 10.0f * shoot;
                leg(lead_, thigh + 8.0f, knee, -10.0f - 22.0f * shoot);
                leg(1 - lead_, thigh - 12.0f, knee + 12.0f, -22.0f);
                arm(0, 172.0f - 20.0f * shoot, 10.0f, 12.0f);
                arm(1, 164.0f - 20.0f * shoot, 14.0f, 18.0f);
            }
        }
    }
    if (flourish_left_ > 0 && s.strike_phase != 2 && s.strike_phase != 3) {
        // the flourish: one heavy wheel of the pole, led by its own weight. Its lit end falls forward out of the
        // strike and passes under her hand, comes up behind her and over, and stands. Her right hand is the hub
        // (down to her chest as the weight falls, back to her side as it passes, up as it comes over); the left
        // lets go and opens out behind her; her knees give under the weight and she rises with it; her head
        // follows the flame round.
        const float k = st::clamp01(1.0f - static_cast<float>(flourish_left_) / static_cast<float>(st::max_of(flourish_len_, 1)));
        const float fall = st::smoothstep(0.0f, 0.34f, k) * (1.0f - st::smoothstep(0.42f, 0.80f, k));
        const float rise = st::smoothstep(0.50f, 0.74f, k) * (1.0f - st::smoothstep(0.86f, 1.0f, k));
        const float sw_rest = at(ch_arm + 3) / deg;
        const float el_rest = at(ch_arm + 5) / deg;
        // (the idle's small wheel is the same wheel, practised: her body gives half as much to it)
        const float fa = wheel_idle_ ? 0.5f : 1.0f;
        at(ch_hip_h) += -0.080f * fall * still * fa;
        at(ch_hip_x) += (-0.05f * fall + 0.04f * rise) * still * fa;
        at(ch_pitch) += (10.0f * fall - 7.0f * rise) * deg * still * fa;
        at(ch_bend_lo) += (4.0f * fall - 4.0f * rise) * deg * fa;
        at(ch_bend_hi) += (6.0f * fall - 9.0f * rise) * deg * fa;
        at(ch_ctwist) += (6.0f * fall - 24.0f * rise) * deg * fa;
        at(ch_head_p) += (7.0f * fall - 10.0f * rise) * deg * fa;
        at(ch_head_y) += -0.50f * rise * std::cos(yaw_.x) * fa;
        // (the hub is placed against the world, whatever her trunk's lean: the pole's end must clear the ground under it)
        const float trunk = (at(ch_pitch) + at(ch_bend_lo) + at(ch_bend_hi)) / deg;
        float sw = 0.0f;
        float el = 0.0f;
        if (wheel_idle_ && k < 0.66f) {
            // (the idle's small wheel turns about her hand at her waist, out before her: the staff never passes
            // her face)
            const float e = st::smoothstep(0.0f, 0.66f, k);
            sw = st::lerp(62.0f, 66.0f, e) + trunk;
            el = st::lerp(48.0f, 44.0f, e);
        } else if (k < 0.36f) {
            const float e = st::smoothstep(0.0f, 0.36f, k);
            sw = st::lerp(100.0f, 62.0f, e) + trunk;
            el = st::lerp(30.0f, 78.0f, e);
        } else if (k < 0.66f) {
            const float e = st::smoothstep(0.36f, 0.66f, k);
            sw = st::lerp(62.0f, 26.0f, e) + trunk;
            el = st::lerp(78.0f, 76.0f, e);
        } else {
            const float e = st::smoothstep(0.66f, 1.0f, k);
            sw = st::lerp((wheel_idle_ ? 66.0f : 26.0f) + trunk, sw_rest, e);
            el = st::lerp(wheel_idle_ ? 44.0f : 76.0f, el_rest, e);
        }
        arm(1, sw, 14.0f + 8.0f * fall, el);
        at(ch_hand2) = st::min_of(at(ch_hand2), 1.0f - st::smoothstep(0.03f, 0.18f, k));
        const float open = st::smoothstep(0.08f, 0.36f, k) * (1.0f - st::smoothstep(0.70f, 1.0f, k)) * (wheel_idle_ ? 0.7f : 1.0f);
        at(ch_arm + 0) = st::lerp(at(ch_arm + 0), -30.0f * deg, open);
        at(ch_arm + 1) = st::lerp(at(ch_arm + 1), 36.0f * deg, open);
        at(ch_arm + 2) = st::lerp(at(ch_arm + 2), 22.0f * deg, open);
        at(ch_shrug) += 0.010f * rise;
        reach_up = st::max_of(reach_up, 0.5f * rise * fa);
    }
    spring_to(tiptoe_, (s.grounded && ground_state_ == ground_stand) ? st::max_of(reach_up, act_toes) : 0.0f, 26.0f, 0.8f);
}

// What is left of the last change of state decays; the rest of the time the shown pose is the target.
void LabFigure::blend_channels(const Situation& s, const Rig& t) {
    using namespace figure_detail;
    const std::int32_t key = s.mode + 8 * s.strike_phase + (flourish_left_ > 0 ? 64 : 0);
    // (a gait begun anew, out of a pivot or a landing, puts every channel that rides its cycle somewhere else at
    // a stroke: that too is a change of state, blended)
    const bool changed = ready_ && (key != body_mode_ || regait_);
    regait_ = false;
    for (std::int32_t ch = 0; ch < ch_count; ++ch) {
        const std::size_t k = static_cast<std::size_t>(ch);
        float target = t.v[k];
        if (ch >= ch_leg && ch < ch_leg + 6 && ready_) {
            const std::size_t foot = static_cast<std::size_t>((ch - ch_leg) / 3);
            if (!s.grounded && feet_[foot].planted) {
                // a leg that still pushes off the ground: the solver holds it (its channels are what it finds)
                target_prev_[k] = target;
                offset_[k] = 0.0f;
                offset_v_[k] = 0.0f;
                shown_v_[k] = 0.0f;
                continue;
            }
            if (leg_freed_[foot] && !changed && !s.took_off) {
                // it has just left the ground: from the shape the push left it in, into the air's pose
                offset_[k] = wrap_pi(shown_[k] - target);
                offset_v_[k] = 0.0f;
                target_prev_[k] = target;
            }
        }
        if (!ready_) {
            offset_[k] = 0.0f;
            offset_v_[k] = 0.0f;
            shown_v_[k] = 0.0f;
        } else if (ch == ch_hip_h && s.anchored) {
            // held to the ground she left: followed exactly (it is a path in the world, not a change of pose)
            offset_[k] = 0.0f;
            offset_v_[k] = 0.0f;
        } else if (changed || s.took_off) {
            float off = shown_[k] - target;
            if (ch == ch_rot || ch == ch_pole) off = wrap_pi(off);
            offset_[k] = off;
            offset_v_[k] = st::clamp_of(shown_v_[k], -12.0f, 12.0f);
        } else {
            // a target that leaps in one step with no change of state (her speed was cut short, a number was
            // placed): what is beyond a quick motion's own pace is carried as an offset too, and decays
            float leap = target - target_prev_[k];
            if (ch == ch_rot || ch == ch_pole) leap = wrap_pi(leap);
            // (a landing's fold goes down at her falling speed, an arm swings at most 12 rad/s; the roll turns fast)
            const float pace = (ch == ch_hip_h || ch == ch_hip_x || ch == ch_shrug) ? 0.06f : (ch == ch_rot ? 0.5f : 0.10f);
            offset_[k] -= leap - st::clamp_of(leap, -pace, pace);
        }
        target_prev_[k] = target;
        if (ch == ch_hand2) {
            // (the rework: her fall, 107 m/s^2, brings her down onto the iron within 8 latched steps of a plant: there her
            // left hand takes the pole in a half-life of 0.017 s, not pass L's 0.035, or the latch is over before she
            // holds the pole in both hands)
            decay(offset_[k], offset_v_[k], s.strike_phase == 3 ? 0.017f : 0.035f);
        } else if (ch >= ch_arm && ch < ch_arm + 6) {
            // (an arm is thrown, never placed: a take-off opens her arms a little slower than her spine)
            decay(offset_[k], offset_v_[k], quick_steps_ > 0 ? 0.7f * blend_halflife : (arm_quick_ > 0 ? 0.55f * blend_halflife : blend_halflife));
        } else {
            decay(offset_[k], offset_v_[k], quick_steps_ > 0 ? 0.5f * blend_halflife : blend_halflife);
        }
        const float now = target + offset_[k];
        shown_v_[k] = ready_ ? (now - shown_[k]) / step_s : 0.0f;
        if (ch == ch_rot && changed) shown_v_[k] = 0.0f;
        shown_[k] = now;
    }
    if (quick_steps_ > 0) --quick_steps_;
    if (arm_quick_ > 0) --arm_quick_;
    if (stop_age_ == 1) arm_quick_ = 16;
    // (the rework, ruling 31: a dash lasts 15 steps; its pose comes in at a take-off's pace, or it would arrive only as
    // the dash ends)
    if (changed && s.dash) quick_steps_ = 12;
    if ((changed || ready_) && s.took_off && s.air && air_kind_ != 1) {
        quick_steps_ = 16;
        // the squash is on the take-off step itself: the pelvis drops and the spine curls on this very step,
        // then she opens into the launch; no step of input is spent on it. (Off the ground it is whole; in the
        // air, off the pole's spring, it is half, and her arms are left where they are: they are up there, and a
        // curl of the spine already carries them far)
        // (the squash goes on deepening through the next steps while her feet still hold the ground: pose_targets)
        const float whole = prev_phase_ == 0 ? 1.0f : 0.5f;
        if (!s.anchored) {
            const std::size_t h = static_cast<std::size_t>(ch_hip_h);
            offset_[h] -= 0.060f * whole;
            shown_[h] -= 0.060f * whole;
        }
        offset_[static_cast<std::size_t>(ch_bend_lo)] += 4.0f * deg * whole;
        shown_[static_cast<std::size_t>(ch_bend_lo)] += 4.0f * deg * whole;
        offset_[static_cast<std::size_t>(ch_bend_hi)] += 5.0f * deg * whole;
        shown_[static_cast<std::size_t>(ch_bend_hi)] += 5.0f * deg * whole;
        if (prev_phase_ == 0) {
            offset_[static_cast<std::size_t>(ch_arm)] -= 14.0f * deg;
            shown_[static_cast<std::size_t>(ch_arm)] -= 14.0f * deg;
        }
    }
    leg_freed_ = {};
    body_mode_ = key;
}

// -------------------------------------------------------------------------------------------------
// The skeleton
// -------------------------------------------------------------------------------------------------
void LabFigure::solve(const FigureFrame& f, const Situation& s) {
    using namespace figure_detail;
    const st::BodyMotion& b = *f.body;
    auto ch = [&](std::int32_t i) { return shown_[static_cast<std::size_t>(i)]; };
    const float yaw = yaw_.x;
    const st::Vec3 up{0.0f, 1.0f, 0.0f};
    const st::Vec3 f0{std::cos(yaw), 0.0f, std::sin(yaw)};
    const st::Vec3 root = s.root;
    const float lean = lean_.x;                // toward +x
    const float ground_y = s.grounded ? b.pos.y : ground_at(f.collision, b.pos.x, b.pos.y);

    // ---- pelvis, spine, head ----
    const float yaw_p = yaw + ch(ch_twist);
    const float pitch_p = ch(ch_pitch) + lean * std::cos(yaw_p);
    const float roll_p = ch(ch_roll) - lean * std::sin(yaw_p);
    const Basis pb = basis_of(yaw_p, pitch_p, roll_p);
    st::Vec3 pelvis = root + f0 * ch(ch_hip_x) + up * (ch(ch_hip_h) + root_lift_.x);
    pelvis.x += 0.46f * ms_.leg_scale() * lean + turn_dir_ * (-0.05f) * brake_.x;
    // A planted foot holds: where a leg could not reach its plant (a long first stride, a change of pace), the
    // pelvis comes down to it (a foot behind her first lifts its heel as far as it goes).
    if (s.grounded) {
        // (body stage 1: a figure of her own measures keeps a little bend in a standing knee - a leg held at its full
        // length throws its knee far at the least change of the hip or the foot)
        const float reach = (ms_.thigh_len + ms_.shin_len) * (ms_.leg() == FigureMeasures{}.leg() ? 0.996f : 0.985f);
        float sink = 0.0f;
        for (std::int32_t i = 0; i < 2; ++i) {
            const FigureFoot& ft = feet_[static_cast<std::size_t>(i)];
            FigureFoot& ft_w = feet_[static_cast<std::size_t>(i)];
            ft_w.need = 0.0f;
            if (ft.sliding || (!ft.planted && ft.swing_kind == swing_air)) continue;
            const st::Vec3 hip = pelvis + pb.s * ((i == 0 ? 1.0f : -1.0f) * ms_.hip_half);
            st::Vec3 goal = ft.ankle;
            float part = 1.0f;
            if (ft.planted) {
                const st::Vec3 flat{ft.plant_x, ft.plant_y, ft.plant_z};
                const st::Vec3 ff{std::cos(ft.yaw), 0.0f, std::sin(ft.yaw)};   // the foot's own forward
                const bool in_front = st::dot(flat - hip, ff) > 0.0f;
                // the pitch that reaches furthest: ahead of her as it is (flat, or its heel up when she is up on her
                // toes), behind her on the ball with the heel up
                const float pt = in_front ? ft.pitch : -66.0f * deg;
                const st::Vec3 toe = ff * std::cos(pt) + up * std::sin(pt);
                const st::Vec3 sole_up = up * std::cos(pt) - ff * std::sin(pt);
                goal = pt >= 0.0f ? flat - ff * heel_back + toe * heel_back + sole_up * ms_.ankle_h : flat + ff * ball_fwd - toe * ball_fwd + sole_up * ms_.ankle_h;
            } else {
                // a foot on its way down (a step onto lower ground, a long reach): the pelvis comes down with it
                // through the second half of its swing, so that nothing is left to drop when it lands
                part = st::smoothstep(0.45f, 0.92f, ft.swing_u);
            }
            const float dx2 = (goal.x - hip.x) * (goal.x - hip.x) + (goal.z - hip.z) * (goal.z - hip.z);
            const float dy = hip.y - goal.y;
            if (dx2 + dy * dy > reach * reach && dx2 < reach * reach * 0.96f && dy > 0.0f) {
                ft_w.need = (dy - std::sqrt(reach * reach - dx2)) * part;
                sink = st::max_of(sink, ft_w.need);
            }
        }
        // it comes down as far as the feet ask at once (a planted foot holds), and rises again at a pace
        // (body stage 1: a figure of her own measures rises out of it eased, never more than a fifth of what is left in
        // a step: with shorter legs the sink comes and goes at every change of pace, and a rise of 1.1 cm in a step
        // throws a near-straight knee 7 cm)
        const float rise = ms_.leg() == FigureMeasures{}.leg() ? 0.011f : st::min_of(0.011f * ms_.leg_scale(), 0.2f * (sink_ - sink));
        sink_ = st::min_of(st::max_of(sink, sink_ - rise), 0.26f);
        pelvis.y -= sink_;
    } else {
        sink_ = st::max_of(sink_ - 0.011f, 0.0f);
        pelvis.y -= sink_;
    }
    const float chest_lead = st::clamp_of(wrap_pi(yaw_chest_.x - yaw), -1.0f, 1.0f);
    const float yaw_c = yaw + ch(ch_ctwist) + chest_lead;
    const float yaw_w = 0.5f * (yaw_p + yaw_c);
    const float pitch_w = pitch_p + ch(ch_bend_lo) + (lean * std::cos(yaw_w) - lean * std::cos(yaw_p));
    const float roll_w = 0.5f * (ch(ch_roll) + ch(ch_croll)) - lean * std::sin(yaw_w);
    const Basis wb = basis_of(yaw_w, pitch_w, roll_w);
    const float pitch_c = ch(ch_pitch) + ch(ch_bend_lo) + ch(ch_bend_hi) + lean * 1.15f * std::cos(yaw_c);
    const float roll_c = ch(ch_croll) - lean * 1.15f * std::sin(yaw_c);
    const Basis cb = basis_of(yaw_c, pitch_c, roll_c);
    const st::Vec3 waist = pelvis + pb.u * ms_.pelvis_up;
    const st::Vec3 chest = waist + wb.u * ms_.waist_len;
    const st::Vec3 neck = chest + cb.u * ms_.chest_len;
    const Basis nb = basis_of(yaw_c, pitch_c + ch(ch_neck), roll_c * 0.5f);
    const st::Vec3 head_base = neck + nb.u * ms_.neck_len;
    const float head_lead = st::clamp_of(wrap_pi(yaw_head_.x - yaw), -1.6f, 1.6f);
    const float yaw_h = yaw + st::clamp_of(ch(ch_ctwist) * 0.3f + head_lead + ch(ch_head_y), chest_lead + ch(ch_ctwist) - 1.3f, chest_lead + ch(ch_ctwist) + 1.3f);
    const Basis hb = basis_of(yaw_h, ch(ch_head_p) + 0.35f * lean * std::cos(yaw_h), -0.35f * lean * std::sin(yaw_h));
    const st::Vec3 head = head_base + hb.u * head_up;

    FigureSkeleton& sk = sk_;
    sk.pelvis = pelvis;
    sk.waist = waist;
    sk.chest = chest;
    sk.neck = neck;
    sk.head = head;
    sk.spine_bend = ch(ch_bend_lo) + ch(ch_bend_hi);
    sk.chest_twist = wrap_pi(yaw_c - yaw_p);
    sk.pelvis_yaw = yaw_p;
    sk.head_yaw = yaw_h;
    sk.hip_height = pelvis.y - b.pos.y;
    pelvis_b_[0] = pb.f;
    pelvis_b_[1] = pb.u;
    pelvis_b_[2] = pb.s;
    waist_b_[0] = wb.f;
    waist_b_[1] = wb.u;
    waist_b_[2] = wb.s;
    chest_b_[0] = cb.f;
    chest_b_[1] = cb.u;
    chest_b_[2] = cb.s;
    head_b_[0] = hb.f;
    head_b_[1] = hb.u;
    head_b_[2] = hb.s;
    neck_top_ = head_base;

    // ---- legs ----
    // (in the air a leg is posed in the lane's plane, not in the plane her hips happen to face: she may leave the
    // ground while she is still turning, or turned out at rest a moment ago, and a leg posed into the depth is a
    // short leg, and a leap of it at the take-off. The frame's yaw is her hips' drawn toward the nearer profile)
    const float yaw_legs = std::atan2(std::sin(yaw_p), 4.0f * std::cos(yaw_p));
    const Basis lb = basis_of(yaw_legs, pitch_p, 0.0f);
    for (std::int32_t i = 0; i < 2; ++i) {
        const std::size_t k = static_cast<std::size_t>(i);
        FigureFoot& ft = feet_[k];
        const float side = i == 0 ? 1.0f : -1.0f;
        const st::Vec3 hip = pelvis + pb.s * (side * ms_.hip_half);
        sk.hip[k] = hip;
        // (the foot's own forward: a planted foot keeps its direction, whatever her hips do over it; the knee bends
        // between the two)
        const st::Vec3 ff{std::cos(ft.yaw), 0.0f, std::sin(ft.yaw)};
        // (square to the camera in a pivot her knees are over her turned-out feet: a low, wide stance; a knee that
        // bent into the depth would be a short leg)
        const float knee_out = s.grounded ? st::clamp01(pivot_square_) : 0.0f;
        const st::Vec3 knee_fwd = st::normalized(pb.f * (1.0f - 0.8f * knee_out) + ff * (0.8f * st::clamp01(st::dot(pb.f, ff)) + knee_out) + up * 0.001f);
        const st::Vec3 bend = knee_fwd + pb.u * 0.25f + pb.s * (side * 0.12f);
        st::Vec3 goal;
        float pitch = ft.pitch;
        // (body stage 1: her own measures keep the planted knee a little bent, as the sink does)
        const float plant_reach = ms_.leg() == FigureMeasures{}.leg() ? 0.998f : 0.987f;
        // the foot's own frame: its toe along its own forward, pitched
        auto foot_axes = [&ff, &up](float pt, st::Vec3& toe_out, st::Vec3& up_out) {
            toe_out = ff * std::cos(pt) + up * std::sin(pt);
            up_out = up * std::cos(pt) - ff * std::sin(pt);
        };
        st::Vec3 toe;
        st::Vec3 sole_up;
        // (a foot that still pushes off the ground in a jump's first steps holds its plant like a standing one)
        const bool pushing = !s.grounded && s.air && ft.planted;
        bool on_ground = (s.grounded || pushing) && ft.planted;
        if (on_ground) {
            // planted: the heel holds while the toe is up, the ball of the foot while the heel is up; the ankle
            // follows from that. If the leg cannot reach, the heel lifts further; if it still cannot, the foot
            // is let go on the next step (and what it slid is measured).
            const st::Vec3 flat{ft.plant_x, ft.plant_y, ft.plant_z};
            st::Vec3 knee;
            st::Vec3 end;
            for (std::int32_t tries = 0; tries < 30; ++tries) {
                foot_axes(pitch, toe, sole_up);
                if (pitch >= 0.0f) {
                    goal = flat - ff * heel_back + toe * heel_back + sole_up * ms_.ankle_h;
                } else {
                    goal = flat + ff * ball_fwd - toe * ball_fwd + sole_up * ms_.ankle_h;
                }
                if (st::length(goal - hip) <= (ms_.thigh_len + ms_.shin_len) * plant_reach || pitch < -68.0f * deg || ft.sliding) break;
                pitch -= 2.5f * deg;
            }
            solve_two_bone(hip, goal, ms_.thigh_len, ms_.shin_len, bend, knee, end);
            const float miss = std::sqrt((end.x - goal.x) * (end.x - goal.x) + (end.y - goal.y) * (end.y - goal.y));
            if (pushing && miss > 5.0e-5f) {
                // the leg is long: the foot leaves the ground on this step (it goes with her as it is, and
                // blends into the air's pose from the next step on)
                ft.planted = false;
                ft.swing_kind = swing_air;
                ft.overreach = false;
                ft.pitch = pitch;
                leg_freed_[k] = true;
                on_ground = false;
            } else if (s.grounded && (ground_state_ == ground_move || (ground_state_ == ground_brake && turn_age_ < 1000 && i == turn_foot_ && pivot_age_ >= 8)) && !ft.sliding &&
                       miss > 5.0e-5f) {
                // in her stride a foot the leg can no longer reach has left the ground on this very step (a foot
                // turned out at rest pushes her off a little shorter than one that points her way): its swing
                // begins from where the leg ends, it is never dragged
                ft.planted = false;
                ft.overreach = false;
                ft.swing_u = 0.0f;
                ft.arc = 1.0f;
                ft.swing_kind = swing_gait;
                ft.lift_at = cycle_;
                ft.land_at = next_contact(i, cycle_ + 0.22f);
                ft.from = end;
                ft.from_ground = ft.plant_y;
                ft.pitch = pitch;
                ft.pitch_from = pitch;
                ft.yaw_from = ft.yaw;
                ft.slide = 0.0f;
                sk.knee[k] = knee;
                sk.ankle[k] = end;
                ft.contact = st::Vec2{end.x, end.y - ms_.ankle_h};
            } else {
                ft.overreach = miss > 0.004f;
                ft.pitch = pitch;
                sk.knee[k] = knee;
                sk.ankle[k] = end;
                if (ft.sliding) {
                    ft.slide = 0.0f;
                } else {
                    ft.slide = miss;
                    max_slide_ = st::max_of(max_slide_, miss);
                }
                const st::Vec3 shift = end - goal;
                const st::Vec3 contact = (pitch >= 0.0f ? flat - ff * heel_back : flat + ff * ball_fwd) + shift;
                ft.contact = st::Vec2{contact.x, contact.y};
                if (ft.fresh) {
                    ft.contact_ref = st::Vec2{flat.x, flat.y};
                    ft.fresh = false;
                }
            }
        }
        if (!on_ground) {
            st::Vec3 air_bend = bend;
            bool in_air = false;
            if (ft.swing_kind == swing_air || !s.grounded) {
                // in the air the leg follows the pose (thigh and knee from the pelvis)
                const float th = ch(ch_leg + 3 * i);
                const float kn = ch(ch_leg + 3 * i + 1);
                const st::Vec3 thigh_dir = lb.f * std::sin(th) - lb.u * std::cos(th);
                const st::Vec3 shin_dir = lb.f * std::sin(th - kn) - lb.u * std::cos(th - kn);
                goal = hip + thigh_dir * ms_.thigh_len + shin_dir * ms_.shin_len;
                goal.z = hip.z;
                air_bend = thigh_dir + lb.f * 0.2f;
                in_air = true;
                pitch = ch(ch_leg + 3 * i + 2);
                ft.pitch = pitch;
                // never under the floor it is over (a real floor: past a ledge's edge there is none, and a leg
                // that trails below her feet is left where it is)
                float floor_under = 0.0f;
                if (s.air && floor_below(f.collision, goal.x, b.pos.y + 0.30f, floor_under) && goal.y < floor_under + ms_.ankle_h * 0.6f &&
                    b.pos.y - floor_under < 0.6f) {
                    goal.y = floor_under + ms_.ankle_h * 0.6f;
                }
            } else {
                goal = ft.ankle;
            }
            st::Vec3 knee;
            st::Vec3 end;
            solve_two_bone(hip, goal, ms_.thigh_len, ms_.shin_len, in_air ? air_bend : bend, knee, end);
            sk.knee[k] = knee;
            sk.ankle[k] = end;
            ft.slide = 0.0f;
            ft.contact = st::Vec2{end.x, end.y - ms_.ankle_h};
            foot_axes(pitch, toe, sole_up);
        }
        ft.ankle = sk.ankle[k];
        ft.toe = ff.x;
        foot_axes(ft.pitch, toe, sole_up);
        sk.toe[k] = sk.ankle[k] - sole_up * ms_.ankle_h + toe * toe_fwd;
        foot_pitch_[k] = ft.pitch;
        // what the solver found, for the pose's leg channels (a take-off blends from it, and a foot that leaves
        // the ground after the push-off)
        if (s.grounded || (pushing && on_ground)) {
            const st::Vec3 td = sk.knee[k] - hip;
            const st::Vec3 sd = sk.ankle[k] - sk.knee[k];
            const float th = std::atan2(st::dot(td, lb.f), -st::dot(td, lb.u));
            const float sh = std::atan2(st::dot(sd, lb.f), -st::dot(sd, lb.u));
            shown_[static_cast<std::size_t>(ch_leg + 3 * i)] = th;
            shown_[static_cast<std::size_t>(ch_leg + 3 * i + 1)] = wrap_pi(th - sh);
            shown_[static_cast<std::size_t>(ch_leg + 3 * i + 2)] = ft.pitch;
        }
    }

    // ---- shoulders and the arms as the pose swings them ----
    std::array<st::Vec3, 2> elbow_pose = {};
    std::array<st::Vec3, 2> wrist_pose = {};
    for (std::int32_t i = 0; i < 2; ++i) {
        const std::size_t k = static_cast<std::size_t>(i);
        const float side = i == 0 ? 1.0f : -1.0f;
        sk.shoulder[k] = neck - cb.u * (ms_.shoulder_down - ch(ch_shrug)) - cb.f * ms_.shoulder_back + cb.s * (side * ms_.shoulder_half);
        const float sw = ch(ch_arm + 3 * i);
        const float out = ch(ch_arm + 3 * i + 1);
        const float el = ch(ch_arm + 3 * i + 2);
        elbow_pose[k] = sk.shoulder[k] + limb_dir(cb, sw, out, side) * ms_.upper_arm_len;
        wrist_pose[k] = elbow_pose[k] + limb_dir(cb, sw + el, out * 0.6f, side) * ms_.forearm_len;
    }

    // ---- the pole: which grip, where, how it points ----
    // (a landing she stands in: the staff comes down with her, its butt meets the ground as she folds)
    const bool stood_landing = land_age_ < 80 && s.speed < 0.6f && stand_steps_ > 1;
    // (a stop: the pole's butt is dug into the ground ahead of her, a brake she leans back against; it stands
    // there while she comes on over her feet and rises, and she takes it to her side when she has)
    const bool braking = s.grounded && ground_state_ == ground_skid && !s.hard_recovery && hand_down_.x < 0.3f;
    if (braking) brake_staff_ = true;
    if (!s.grounded || ground_state_ == ground_move || ground_state_ == ground_brake || s.strike_phase != 0 || hand_down_.x >= 0.3f) brake_staff_ = false;
    std::int32_t mode = ((s.grounded && ground_state_ == ground_stand && (stand_steps_ > 12 || stood_landing || brake_staff_) && hand_down_.x < 0.3f) || braking)
                            ? pole_staff
                            : pole_carried;
    // walking, the pole is her walking staff: it swings forward with her left foot, stands while she passes it
    if (s.grounded && ground_state_ == ground_move && s.run < 0.35f && s.speed < 2.4f) mode = pole_walk;
    // the pivot's post (pass L2)
    // (planted ahead of her old way it is dug in at once, as at a stop; planted on the side of the new way it is
    // carried on through the brake, where it trails clear of her, and comes down as she comes round)
    // (the rework: with the post switched off, every pivot carries the pole on in its old plane through the brake's first
    // 4 steps, as pass L2 did when the post was to be on the side of the new way; then it swings over the top)
    const bool brake_carry = s.grounded && ground_state_ == ground_brake && turn_age_ < 1000 && pivot_age_ < 4;
    const bool post_left = post_set_ && post_from_ < 8 && pivot_age_ >= 19;
    if (post_set_ && s.grounded && ground_state_ == ground_brake && hand_down_.x < 0.3f && !brake_carry && !post_left) mode = pole_post;
    // a flame passed in this sweep: when its aim lets go (three steps past the contact and its freeze), the
    // flourish: one wheel of the pole, begun from where the pole points and led by its own weight
    auto begin_wheel = [&]() {
        wheel_ = true;
        flourish_len_ = 66;
        flourish_left_ = flourish_len_;
        wheel_fs_ = std::cos(pole_yaw_) < 0.0f ? -1.0f : 1.0f;
        wheel_from_ = wrap_pi(pole_angle_);
        // (a pole that already hangs below the level is taken round from there; it never turns back up first)
        if (wheel_from_ < -1.2f) wheel_from_ += two_pi;
    };
    if (s.strike_phase == 1 && f.strike != nullptr) {
        if (s.flame) flame_passed_ = true;
        if (f.strike->phase_steps <= 2 && !flame_passed_) {
            // a new sweep ends what is left of an old flourish
            flourish_left_ = 0;
            wheel_ = false;
        }
        if (flame_passed_ && !wheel_ && contact_k_ > 0 && f.strike->phase_steps > contact_k_ + 3) begin_wheel();
    } else {
        if (prev_strike_phase_ == 1 && flame_passed_ && !wheel_) begin_wheel();
        flame_passed_ = false;
        if (s.strike_phase == 2 || s.strike_phase == 3) flourish_left_ = 0;
        if (flourish_left_ <= 0) wheel_ = false;
    }
    prev_strike_phase_ = s.strike_phase;
    if (wheel_ask_ && s.strike_phase == 0 && flourish_left_ <= 0 && mode == pole_staff) {
        // the idle's small wheel (pass L2): the same wheel, slower, begun from where the staff stands
        begin_wheel();
        flourish_len_ = 118;
        flourish_left_ = flourish_len_;
        wheel_fs_ = s.facing;
        wheel_idle_ = true;
        exhale_wheel_ = true;
    }
    if (s.strike_phase != 0) wheel_idle_ = false;
    if (s.strike_phase == 1 && flourish_left_ <= 0) {
        mode = pole_sweep;
    } else if (s.strike_phase == 3 || s.strike_phase == 4) {
        mode = pole_plant;
    } else if (s.strike_phase == 2) {
        mode = pole_gather;
    } else if (flourish_left_ > 0) {
        mode = pole_flourish;
    } else if (ch(ch_hand2) > 0.5f && s.air) {
        mode = pole_across;
    }

    const float right_z = sk.shoulder[1].z - cb.s.z * 0.04f;
    st::Vec3 foot_target;           // the pole's butt (world)
    float ang = ch(ch_pole);        // its angle in the plane of `plane_yaw` (0 forward, pi/2 up)
    float plane_yaw = yaw;          // the vertical plane the pole lies in
    bool aimed = false;
    float hurry = 0.0f;             // 0 .. 1: a sweep's wind-up, a plant about to latch: what is left of the last grip goes fast
    float grip_b = carry_grip;      // the right hand's and the left hand's places from the butt
    float grip_a = carry_grip + 0.35f;
    if (braking || (brake_staff_ && stand_steps_ < 10)) hurry = 0.5f;   // a brake is dug in briskly (never thrown down): it has swung past her head before she sits back
    const float tap_t = static_cast<float>(tap_age_);
    const float tap = 0.19f * (tap_age_ < 30 ? std::sin(pi * tap_t / 30.0f)
                                             : (tap_age_ >= 35 && tap_age_ < 55 ? 0.5f * std::sin(pi * (tap_t - 35.0f) / 20.0f) : 0.0f));
    if (mode == pole_staff) {
        // a staff at rest: its butt stands on the ground beside her leading foot, her right hand on it
        const float home = b.pos.x + s.facing * 0.28f;
        // where it should stand now: before her; behind her after a change of side; further out to lean on or to
        // hold on to in a crouch (the idle's acts, pass L2)
        const float w_lean = act_w_[static_cast<std::size_t>(figure_act_lean)];
        const float w_crouch = act_w_[static_cast<std::size_t>(figure_act_crouch)];
        const float place = w_lean > 0.3f ? 0.56f : (w_crouch > 0.3f ? 0.54f : (staff_side_ > 0.0f ? 0.28f : -0.30f));
        const float want_x = b.pos.x + s.facing * place;
        if (!staff_set_ || pole_mode_ != pole_staff) {
            staff_at_ = st::Vec2{braking ? b.pos.x + travel_ * 0.64f : home, 0.0f};
            // (on ground she stands on: beside an edge it comes in toward her)
            for (std::int32_t tries = 0; tries < 5; ++tries) {
                if (std::fabs(ground_at(f.collision, staff_at_.x, b.pos.y) - b.pos.y) <= 0.05f) break;
                staff_at_.x = st::lerp(staff_at_.x, home, 0.5f);
            }
            staff_at_.y = foot_ground(f.collision, staff_at_.x, b.pos.y);
            staff_set_ = true;
            staff_hop_ = 0;
        }
        // the staff's hop: it stands too far from her (a stop left it ahead): lifted, and set down at her side
        float hop = 0.0f;
        // An about-face at rest (pass L2): she lifts the staff as her first foot lifts and takes it round with her
        // at her right side, and sets it down where it stands for the way she now faces. Its place in her hips' own
        // frame: (ahead, right). It has to pass her once on the way (at the turn's beginning when she ends facing
        // -x, at its end when she ends facing +x): there it is DRAWN behind her, so that it never stands across her
        // face (a staff carried across in front of her covers it, whichever way it leans).
        const bool about = about_age_ < 64 && !braking && !brake_staff_ && ready_ && pole_mode_ == pole_staff;
        pole_far_ = 0.0f;
        if (about) {
            const float span = yaw_goal_ - about_from_;
            const float q = std::fabs(span) > 0.2f ? st::clamp01((yaw_.x - about_from_) / span) : 1.0f;
            const bool to_west = s.facing < 0.0f;
            const st::Vec2 east{0.355f, 0.0f};      // where it stands when she faces +x (straight ahead of her turned-out hips)
            const st::Vec2 west{0.087f, 0.345f};    // ... -x (at her right side: the far side)
            const float go = to_west ? st::smoothstep(0.0f, 0.36f, q) : st::smoothstep(0.64f, 1.0f, q);
            const st::Vec2 from_place = to_west ? east : west;
            const st::Vec2 to_place = to_west ? west : east;
            const st::Vec2 at{st::lerp(from_place.x, to_place.x, go), st::lerp(from_place.y, to_place.y, go)};
            const float cyaw = std::cos(yaw_.x);
            const float syaw = std::sin(yaw_.x);
            // (from wherever it stood when the turn began: eased onto the path over the turn's first quarter)
            const float on = st::smoothstep(0.0f, 0.25f, q);
            staff_at_.x = st::lerp(staff_from_.x, b.pos.x + at.x * cyaw + at.y * syaw, on);
            staff_at_.y = foot_ground(f.collision, staff_at_.x, b.pos.y);
            staff_z_ = st::lerp(about_staff_z_, root.z + at.x * syaw - at.y * cyaw, on);
            hop = 0.09f * std::sin(pi * q);
            staff_hop_ = 0;
            if (q < 0.94f || std::fabs(staff_at_.x - b.pos.x) < 0.24f) pole_far_ = 0.6f;
        }
        // (a staff dug in at a stop stands there, at arm's length, until she has settled; an act of the idle moves
        // it as soon as it asks)
        {
            const float off = std::fabs(staff_at_.x - want_x);
            const bool settled = stand_steps_ > (brake_staff_ ? 120 : 26) && rock_.v <= 0.0f && rock_.x < 0.6f && winded_.x < 0.08f;
            const bool acting = act_ != figure_act_none || act_prev_ != figure_act_none;
            if (!about && staff_hop_ == 0 && !braking && tap_age_ > 60 && yoke_ < 0.02f && ((off > 0.2f && settled) || (off > 0.06f && acting && settled))) {
                staff_hop_len_ = 28 + static_cast<std::int32_t>(st::clamp01(off / 0.55f) * 20.0f);
                staff_hop_ = staff_hop_len_;
                staff_from_ = staff_at_;
                staff_to_ = want_x;
                // (it passes her on the camera's side: drawn behind her for the hop, never across her face)
                staff_hop_far_ = s.facing > 0.0f && (staff_from_.x - b.pos.x) * (staff_to_ - b.pos.x) < 0.0f;
            }
        }
        if (staff_hop_ > 0) {
            --staff_hop_;
            const float u = 1.0f - static_cast<float>(staff_hop_) / static_cast<float>(st::max_of(staff_hop_len_, 1));
            const float e = st::smoothstep(0.0f, 1.0f, u);
            staff_at_.x = st::lerp(staff_from_.x, staff_to_, e);
            staff_at_.y = st::lerp(staff_from_.y, foot_ground(f.collision, staff_to_, b.pos.y), e);
            hop = (0.05f + 0.08f * st::clamp01(std::fabs(staff_to_ - staff_from_.x) / 0.5f)) * std::sin(pi * u);
            if (staff_hop_far_) pole_far_ = 0.6f;
            if (staff_hop_ == 0) brake_staff_ = false;   // (home: from here on it is her staff at rest)
        }
        const bool behind_her = (staff_at_.x - b.pos.x) * s.facing < -0.05f;
        staff_back_ = approach(staff_back_, behind_her ? 1.0f : 0.0f, 0.035f);
        // (it stands beside her, a hand's width off the play plane on her right: it does not wander in depth as
        // she turns out toward the camera, her hand goes to it)
        const float beside = root.z - s.facing * 0.22f;
        if (!about) {
            staff_z_ = (ready_ && pole_mode_ == pole_staff) ? approach(staff_z_, beside, 0.012f) : (ready_ ? st::clamp_of(wrist_pose[1].z, root.z - 0.3f, root.z + 0.3f) : beside);
        }
        // (a tap: lifted, its butt swung in toward her so that its top tips forward, and set down again with a
        // knock: a little dust rises where it lands)
        foot_target = st::Vec3{staff_at_.x - s.facing * 0.55f * tap, staff_at_.y + tap + hop, staff_z_};
        if (s.grounded && (tap_age_ == 30 || tap_age_ == 55)) puff_ = FigurePuff{staff_at_, tap_age_ == 30 ? 0.24f : 0.2f, 0.0f};
        // (the staff runs from its butt to her hand, in the picture's plane: whichever way she is turned, and
        // while she turns, her hand is on it)
        st::Vec3 wrist = wrist_pose[1];
        wrist.z = staff_z_;
        wrist.x += s.facing * 0.45f * tap;   // (her hand carries the tap's tip forward)
        {
            // settled, her hand's place on it is her stance's: near her on the back leg (the staff leans to her),
            // out at arm's length on the front leg (it leans away from her); behind her it leans to her shoulder
            const float calm = st::clamp01((static_cast<float>(stand_steps_) - 16.0f) / 30.0f) * (1.0f - st::clamp01(2.0f * skid_.x)) * (1.0f - st::clamp01(winded_.x)) *
                               (1.0f - st::clamp01(akimbo_.x)) * (1.0f - st::clamp01(hand_down_.x * 3.0f)) * (brake_staff_ ? 0.0f : 1.0f) * (1.0f - st::clamp01(w_crouch * 2.0f));
            staff_calm_ = (ready_ && pole_mode_ == pole_staff) ? approach(staff_calm_, calm, 0.03f) : 0.0f;
            const float open = st::clamp01(0.5f + 0.5f * weight_.x);
            wrist.x = st::lerp(wrist.x, staff_at_.x + s.facing * st::lerp(st::lerp(-0.095f, 0.112f, open), -0.02f, staff_back_), st::smoothstep(0.0f, 1.0f, staff_calm_));
        }
        {
            // it never stands across her face: where it passes her head's height it is a hand's breadth ahead of
            // her nose at least (her hand goes out to it; within her arm's reach)
            // (eased: it comes on as her hand comes up the staff and is never put there at a stroke)
            const float rise = wrist.y - foot_target.y;
            const float head_rise = head.y - foot_target.y;
            float want = 0.0f;
            if (rise > 0.3f && head_rise > rise && !behind_her) {
                const float need = foot_target.x + (head.x + s.facing * 0.20f - foot_target.x) * rise / head_rise;
                want = st::clamp_of((need - wrist.x) * s.facing, 0.0f, 0.24f) * st::smoothstep(0.30f, 0.60f, rise);
            }
            staff_push_ = (ready_ && pole_mode_ == pole_staff) ? approach(staff_push_, want, 0.012f) : 0.0f;
            if (staff_push_ > 0.0f) {
                wrist.x += s.facing * staff_push_;
                const st::Vec3 arm_to = wrist - sk.shoulder[1];
                const float far_by = st::length(arm_to);
                if (far_by > 0.50f) wrist = sk.shoulder[1] + arm_to * st::lerp(1.0f, 0.50f / far_by, st::clamp01(staff_push_ / 0.03f));
            }
        }
        const st::Vec3 d = wrist - foot_target;
        plane_yaw = 0.0f;
        ang = std::atan2(d.y, d.x);
        grip_b = st::clamp_of(st::length(d), 0.3f, 1.6f);
        grip_a = grip_b + 0.13f;
        if (yoke_ > 0.001f) {
            // The staff across her shoulders (the stretch): behind her neck, along her shoulders' own line, its
            // butt at her left hand and its tip at her right. It goes up over her head, never across her face,
            // and comes down again the same way.
            const float w = yoke_;
            const st::Vec3 across = cb.s * -1.0f;
            const st::Vec3 mid = neck - cb.f * 0.085f + cb.u * 0.025f;
            const st::Vec3 staff_dir{std::cos(ang), std::sin(ang), 0.0f};
            const st::Vec3 dir = st::normalized(staff_dir * (1.0f - w) + across * w);
            st::Vec3 at_mid = st::lerp(foot_target + staff_dir * (0.5f * pole_len), mid, w);
            at_mid.y += 0.60f * std::sin(pi * w);
            foot_target = at_mid - dir * (0.5f * pole_len);
            plane_yaw = std::atan2(dir.z, dir.x);
            ang = std::atan2(dir.y, std::sqrt(dir.x * dir.x + dir.z * dir.z));
            grip_b = st::lerp(grip_b, 0.5f * pole_len + 0.50f, w);
            grip_a = st::lerp(grip_a, 0.5f * pole_len - 0.50f, w);
        }
    } else if (mode == pole_walk) {
        // a walking staff: its butt is a third foot. It stands on the ground through the half of the cycle that
        // begins with her left foot's contact, then lifts and swings on to where it will stand next.
        const float feet_y = b.pos.y + root_lift_.x;
        const float reach_ahead = 0.44f;
        const float fall_behind = 0.08f;
        // it stands while she walks half a metre past it, and swings on over the rest of her two steps
        const float swing_over = st::max_of(2.0f * s.stride - (reach_ahead + fall_behind), 0.35f);
        if (pole_mode_ != pole_walk) {
            // from rest it stands where it stood; out of a carry it comes down from where it is
            walk_planted_ = pole_mode_ == pole_staff && staff_set_;
            walk_butt_ = walk_planted_ ? staff_at_ : st::Vec2{root.x + pole_foot_.x, root.y + pole_foot_.y};
            walk_from_ = b.pos.x;
            walk_ground_ = walk_planted_ ? walk_butt_.y : foot_ground(f.collision, walk_butt_.x, feet_y);
        }
        const float target_x = b.pos.x + travel_ * reach_ahead;
        const float behind = (b.pos.x - walk_butt_.x) * travel_;
        if (walk_planted_ && (behind > fall_behind || behind < -0.75f)) {
            walk_planted_ = false;
            walk_from_ = b.pos.x;
            walk_ground_ = walk_butt_.y;
        }
        st::Vec2 butt = walk_butt_;
        if (!walk_planted_) {
            const float u = st::clamp01(std::fabs(b.pos.x - walk_from_) / swing_over);
            const float e = st::smoothstep(0.0f, 1.0f, u);
            // (the ground it swings toward is eased, and looks a hand's width ahead: it has risen before it is over
            // a step's edge)
            const float ground_to = st::max_of(foot_ground(f.collision, target_x, feet_y), foot_ground(f.collision, target_x + travel_ * 0.16f, feet_y));
            walk_ground_ = approach(walk_ground_, ground_to, 0.012f);
            butt = st::Vec2{walk_butt_.x + (target_x - walk_butt_.x) * e, st::lerp(walk_butt_.y, walk_ground_, e) + 0.13f * std::sin(pi * u)};
            if (u >= 1.0f) {
                walk_planted_ = true;
                walk_butt_ = butt;
            }
        } else {
            // standing: it settles onto the ground it stands on
            walk_butt_.y = approach(walk_butt_.y, foot_ground(f.collision, walk_butt_.x, feet_y), 0.012f);
            butt = walk_butt_;
        }
        staff_at_ = butt;
        staff_set_ = true;
        foot_target = st::Vec3{butt.x, butt.y, wrist_pose[1].z};
        const st::Vec3 d = wrist_pose[1] - foot_target;
        plane_yaw = 0.0f;
        ang = std::atan2(d.y, d.x);
        grip_b = st::clamp_of(st::length(d), 0.4f, 1.6f);
        grip_a = grip_b + 0.13f;
    } else if (mode == pole_carried || mode == pole_flourish || mode == pole_across) {
        // (across: the tuck of a standing jump takes the carried pole in both hands; it is held, never laid flat)
        staff_set_ = false;
        // carried: it passes through her right hand; its long end swings a little behind the hand's motion
        const float swinging = st::clamp01(std::fabs(pole_turn_.x) / 0.5f);   // (while it swings over the top its lag is that swing)
        const float lag_target = (st::clamp_of(0.0050f * accel_.x * s.facing, -0.7f, 0.7f) + 0.20f * shown_v_[static_cast<std::size_t>(ch_hip_h)]) * (1.0f - 0.7f * swinging);
        spring_to(pole_lag_, s.grounded ? lag_target : 0.0f, 15.0f, 0.38f);
        ang = ch(ch_pole) + pole_lag_.x;
        // (it lies in the plane she is turning to, not the one her hips are passing through: a heavy pole keeps to
        // the lane, it is never seen end on)
        plane_yaw = brake_carry ? turn_from_ : yaw_goal_;
        if (mode != pole_flourish) {
            if (ready_ && (pole_mode_ == pole_carried || pole_mode_ == pole_across) && std::cos(pole_yaw_ - plane_yaw) < 0.0f) {
                // her facing changed under a carried pole: it keeps its line in the world (it is heavy) and swings
                // over the top into its new carry, on a spring with a little overshoot: one arc, never a flip
                auto upper = [](float a) {
                    while (a > 1.5f * pi) a -= two_pi;
                    while (a <= -0.5f * pi) a += two_pi;
                    return a;
                };
                pole_turn_.x = upper(pi - pole_angle_) - upper(ang);
                pole_turn_.v = 0.0f;
                pole_ang_off_ = 0.0f;
                pole_ang_off_v_ = 0.0f;
            }
            spring_to(pole_turn_, 0.0f, 12.5f, 0.5f);
            ang += pole_turn_.x;
        } else {
            pole_turn_ = FigureSpring{};
        }
        st::Vec3 fwd{std::cos(plane_yaw), 0.0f, std::sin(plane_yaw)};
        if (mode == pole_flourish) {
            // the wheel: from where the strike left the pole, forward and down first (its weight leads), under
            // her hand, up behind her and over, to stand: slow off the top, quick through the bottom, slow home
            const float k = st::clamp01(1.0f - static_cast<float>(flourish_left_) / static_cast<float>(st::max_of(flourish_len_, 1)));
            const float e = k * k * k * (k * (6.0f * k - 15.0f) + 10.0f);
            const float home = 97.0f * deg - two_pi;
            ang = wheel_from_ + (home - wheel_from_) * e;
            plane_yaw = wheel_fs_ < 0.0f ? pi : 0.0f;
            fwd = st::Vec3{wheel_fs_, 0.0f, 0.0f};
        }
        const st::Vec3 dir = fwd * std::cos(ang) + up * std::sin(ang);
        // (running, her hand has it near its balance point: pass L2)
        const float carry_at = mode == pole_carried ? st::lerp(carry_grip, 0.92f, st::clamp01(moving_.x) * s.run * (s.grounded ? 1.0f : 0.0f)) : carry_grip;
        foot_target = wrist_pose[1] - dir * carry_at;
        grip_b = carry_at;
        if (mode == pole_across) grip_a = carry_grip + 0.46f;
    } else if (mode == pole_post) {
        // the pivot's post: the pole's butt comes down from under her hand to its place at her right hand's side
        // and stands there while she is square to the camera; it runs from its butt to her hand
        staff_set_ = false;
        st::Vec3 hand = wrist_pose[1];
        const st::Vec3 planted{post_at_.x, post_at_.y, hand.z};
        if (post_from_ > 8) {
            // Brought round from the carry (the post is on the side of the new way): a path of its own, from where
            // the carry left it. Her hand takes it past her to her side first; its hooded end stays on the side it
            // trailed on and comes upright only when her hand is out there (it never passes across her face); then
            // its butt goes down to its place.
            if (pole_mode_ != pole_post) {
                post_h0_ = sk.hand[1] - st::Vec3{prev_pos_.x, prev_pos_.y, root.z};
                post_a0_ = std::atan2(std::sin(pole_angle_), std::cos(pole_angle_) * (std::cos(pole_yaw_) >= 0.0f ? 1.0f : -1.0f));
            }
            const float t = static_cast<float>(pivot_age_);
            // (the rework: over 13 steps, not pass L2's 7: the body is round in 4 and her hand must not be flung on top of it)
            hand = st::lerp(root + post_h0_, hand, st::smoothstep(1.0f, 14.0f, t));
            const st::Vec3 standing = hand - planted;
            // (upright, a little toward the side it trailed on: its hooded end never crosses over her)
            const float a1 = post_a0_ > 0.5f * pi ? st::max_of(std::atan2(standing.y, standing.x), 94.0f * deg) : st::min_of(std::atan2(standing.y, standing.x), 86.0f * deg);
            // (it keeps its trail through the brake, where it is clear of her head, and comes upright as she comes square)
            const float a = post_a0_ + wrap_pi(a1 - post_a0_) * st::smoothstep(6.0f, 14.5f, t);
            const st::Vec3 free_butt = hand - st::Vec3{std::cos(a), std::sin(a), 0.0f} * 0.92f;
            foot_target = st::lerp(free_butt, planted, st::smoothstep(12.5f, 17.5f, t));
            // (never under the ground on its way)
            foot_target.y = st::max_of(foot_target.y, post_at_.y + 0.02f * (1.0f - st::smoothstep(12.5f, 17.5f, t)));
        } else {
            // (ahead of her old way it is dug in at once, as at a stop: the change of grip is the whole of its move)
            foot_target = planted;
        }
        const st::Vec3 d = hand - foot_target;
        plane_yaw = 0.0f;
        ang = std::atan2(d.y, d.x);
        grip_b = st::clamp_of(st::length(d), 0.4f, 1.6f);
        grip_a = grip_b + 0.13f;
        hurry = post_from_ > 8 ? 0.5f : 0.55f;
    } else if (mode == pole_gather) {
        staff_set_ = false;
        ang = 94.0f * deg;
        const st::Vec3 dir = f0 * std::cos(ang) + up * std::sin(ang);
        foot_target = chest + cb.f * 0.20f - dir * 0.95f;
        foot_target.z = right_z;
        grip_b = 0.78f;
        grip_a = 1.08f;
    } else if (mode == pole_sweep && f.strike != nullptr && f.strike_numbers != nullptr) {
        staff_set_ = false;
        const st::StrikeState& ss = *f.strike;
        const st::FeelStrike& sn = *f.strike_numbers;
        const float fs = ss.sweep_facing < 0 ? -1.0f : 1.0f;
        plane_yaw = fs < 0.0f ? pi : 0.0f;
        const float lo = ss.sweep_air ? sn.air_lo_deg : sn.ground_lo_deg;
        const float hi = ss.sweep_air ? sn.air_hi_deg : sn.ground_hi_deg;
        const std::int32_t k = ss.phase_steps;
        const std::int32_t su = st::max_of(sn.sweep_startup_steps, 1);
        const std::int32_t ac = st::max_of(sn.sweep_active_steps, 1);
        const std::int32_t rc = st::max_of(sn.sweep_recovery_steps, 1);
        float pole_deg = 105.0f;
        const std::int32_t aim_to = contact_k_ > 0 ? contact_k_ + 3 : 0;
        if (aim_to > 0 && k > aim_to) {
            // it met its target: the aim lets go, the pole's end sags under its own weight, and she lifts it home
            const float u = st::clamp01(static_cast<float>(k - aim_to) / static_cast<float>(st::max_of(su + ac + rc - aim_to, 1)));
            pole_deg = st::lerp(aim_deg_, 105.0f, st::smoothstep(0.18f, 1.0f, u)) - 15.0f * std::sin(pi * st::clamp01(u / 0.55f)) * (1.0f - u);
        } else if (k <= su) {
            pole_deg = st::lerp(105.0f, hi + 20.0f, static_cast<float>(k) / static_cast<float>(su));
        } else if (k <= su + ac) {
            pole_deg = st::lerp(hi + 20.0f, lo, static_cast<float>(k - su) / static_cast<float>(ac));
        } else {
            pole_deg = st::lerp(lo, 105.0f, st::smoothstep(0.0f, 1.0f, static_cast<float>(k - su - ac) / static_cast<float>(rc)));
        }
        ang = pole_deg * deg;
        // the pole swings about her right shoulder: its hooded end draws the rule's own arc (2.5)
        const st::Vec3 pivot = sk.shoulder[1] + cb.f * 0.03f;
        const st::Vec3 fwd{fs, 0.0f, 0.0f};
        st::Vec3 dir = fwd * std::cos(ang) + up * std::sin(ang);
        foot_target = pivot - dir * (ss.sweep_air ? -0.10f : 0.05f);
        if (!ss.connected && k <= su + ac && f.world != nullptr) {
            // before the contact she already swings at what the sweep will meet: the rule's own choice for where
            // she is now (read only), nearer with every step of the wind-up, so that the contact step itself has
            // little left to close
            const st::SweepArc arc = st::make_sweep_arc(b.pos, ss.sweep_facing, ss.sweep_air, b.vel.y, sn);
            const st::SweepChoice choice = st::choose_sweep_target(arc, *f.world, ss.pole, st::motion_of(b, sn), sn);
            if (choice.point >= 0 && static_cast<std::size_t>(choice.point) < f.world->points.size()) {
                const st::Vec2 at_point = f.world->points[static_cast<std::size_t>(choice.point)].at;
                const st::Vec2 d2{at_point.x - pivot.x, at_point.y - pivot.y};
                const float l2 = st::length(d2);
                if (l2 > 0.05f && std::isfinite(l2)) {
                    // (straight there from where the pole is: a thrust, an even part of the way on each step of
                    // the wind-up, so that neither a step of it nor the contact step is a leap)
                    hurry = 0.91f;
                    ang = std::atan2(d2.y, d2.x * fs);
                    dir = fwd * std::cos(ang) + up * std::sin(ang);
                    foot_target = st::Vec3{at_point.x - d2.x / l2 * pole_len, at_point.y - d2.y / l2 * pole_len, pivot.z};
                }
            }
        }
        if (ss.connected && ss.last_choice.point >= 0 && f.world != nullptr &&
            static_cast<std::size_t>(ss.last_choice.point) < f.world->points.size() && k <= (contact_k_ > 0 ? contact_k_ + 3 : su + ac + 4)) {
            // aimed (ACTION 9.2): the pole points from her shoulder at the struck point and slides along its
            // own axis so that its end is on the point, exactly, on the contact step and through the freeze
            const st::Vec2 at_point = f.world->points[static_cast<std::size_t>(ss.last_choice.point)].at;
            const st::Vec2 d2{at_point.x - pivot.x, at_point.y - pivot.y};
            const float l2 = st::length(d2);
            if (l2 > 0.05f && std::isfinite(l2)) {
                dir = st::Vec3{d2.x / l2, d2.y / l2, 0.0f};
                ang = std::atan2(dir.y, dir.x * fs);
                aim_deg_ = ang / deg;
                foot_target = st::Vec3{at_point.x - dir.x * pole_len, at_point.y - dir.y * pole_len, pivot.z};
                aimed = true;
            }
        }
        const float along = st::dot(pivot - foot_target, dir);
        // (her right hand a forearm's length out from the shoulder the pole swings about: nearer, the arm folds on
        // itself and its elbow has nowhere steady to be)
        grip_b = st::clamp_of(along + 0.30f, 0.06f, pole_len - 0.50f);
        grip_a = st::clamp_of(grip_b + 0.30f, 0.2f, pole_len - 0.08f);
    } else if (mode == pole_plant && f.strike != nullptr) {
        staff_set_ = false;
        const st::StrikeState& ss = *f.strike;
        st::Vec3 hold = root + f0 * 0.20f + up * (ch(ch_hip_h) + 0.12f);   // where her hands want the pole
        ang = 91.0f * deg;
        st::Vec3 dir = f0 * std::cos(ang) + up * std::sin(ang);
        const float reach_down = st::lerp(0.15f, 0.62f, st::smoothstep(0.0f, 10.0f, static_cast<float>(ss.phase_steps)));
        foot_target = root + f0 * 0.18f - up * reach_down;
        foot_target.z = right_z;
        if (f.vault_step > 0) {
            // pass M-2, the vault: the butt goes down to the stone ahead in the plant and stands there through the
            // pivot; the pole runs from it up to her hands high over her head
            hold = root + f0 * 0.10f + up * (ch(ch_hip_h) + 0.60f);
            const float reach = st::smoothstep(0.0f, 6.0f, static_cast<float>(f.vault_step));
            foot_target = st::lerp(foot_target, st::Vec3{f.vault_point.x, f.vault_point.y + 0.01f, right_z}, reach);
            const st::Vec2 d2{hold.x - foot_target.x, hold.y - foot_target.y};
            const float l2 = st::length(d2);
            if (l2 > 0.05f && std::isfinite(l2)) {
                dir = st::Vec3{d2.x / l2, d2.y / l2, 0.0f};
                plane_yaw = s.facing < 0.0f ? pi : 0.0f;
                ang = std::atan2(dir.y, dir.x * s.facing);
            }
            hurry = 1.0f;
            aimed = f.vault_step >= 6;
        } else if (ss.latched >= 0 && f.world != nullptr && static_cast<std::size_t>(ss.latched) < f.world->points.size()) {
            // latched: the pole's butt stands on the iron, exactly, and the pole runs from it to her hands
            const st::Vec2 iron = f.world->points[static_cast<std::size_t>(ss.latched)].at;
            const st::Vec2 d2{hold.x - iron.x, hold.y - iron.y};
            const float l2 = st::length(d2);
            if (l2 > 0.05f && std::isfinite(l2)) {
                dir = st::Vec3{d2.x / l2, d2.y / l2, 0.0f};
                plane_yaw = s.facing < 0.0f ? pi : 0.0f;
                ang = std::atan2(dir.y, dir.x * s.facing);
                foot_target = st::Vec3{iron.x, iron.y, right_z};
                aimed = true;
            }
        } else if (f.world != nullptr && f.strike_numbers != nullptr) {
            // not latched yet: the butt already reaches for the iron she is coming over (the rule's own capsule,
            // read only), nearer as the capsule nears it, so that the latch has little left to close
            float nearest = 0.8f;
            std::int32_t at = -1;
            for (std::size_t n = 0; n < f.world->points.size(); ++n) {
                const st::StrikePoint& pt = f.world->points[n];
                if (!pt.plant || !pt.present || pt.bird || pt.at.y > b.pos.y + 0.05f) continue;
                const float d = st::distance_to_capsule(b.pos, pt.at, *f.strike_numbers);
                if (d < nearest) {
                    nearest = d;
                    at = static_cast<std::int32_t>(n);
                }
            }
            if (at >= 0) {
                const float w = 1.0f - nearest / 0.8f;
                const float lead = w * w;
                hurry = lead;
                const st::Vec2 iron = f.world->points[static_cast<std::size_t>(at)].at;
                foot_target = st::lerp(foot_target, st::Vec3{iron.x, iron.y, right_z}, lead);
                const st::Vec2 d2{hold.x - foot_target.x, hold.y - foot_target.y};
                if (st::length(d2) > 0.05f) {
                    ang = ang + wrap_pi(std::atan2(d2.y, d2.x * s.facing) - ang) * lead;
                    dir = f0 * std::cos(ang) + up * std::sin(ang);
                }
            }
        }
        const float along = st::dot(hold - foot_target, dir);
        grip_a = st::clamp_of(along + 0.10f, 0.45f, pole_len - 0.04f);
        grip_b = grip_a - 0.27f;
    } else {
        staff_set_ = false;
        const st::Vec3 dir = f0 * std::cos(ang) + up * std::sin(ang);
        foot_target = wrist_pose[1] - dir * carry_grip;
    }
    if (flourish_left_ > 0) {
        --flourish_left_;
        // the wheel is done: the staff is set down, and her knees give a little under it
        if (flourish_left_ == 0 && s.grounded && ground_state_ == ground_stand) settle_.v += 0.75f;
    }

    // the change of grip is carried as an offset that decays (a pole never jumps); an aim is exact at once
    st::Vec3 foot_rel = foot_target - root;
    if (!ready_) {
        pole_off_ = st::Vec3{};
        pole_off_v_ = st::Vec3{};
        pole_ang_off_ = 0.0f;
        pole_ang_off_v_ = 0.0f;
        grip_off_ = {};
        grip_off_v_ = {};
    } else if (mode != pole_mode_ || (pole_aimed_ && !aimed)) {
        grip_off_[0] = grip_[0] - grip_a;
        grip_off_[1] = grip_[1] - grip_b;
        grip_off_v_ = {};
        // (where the pole was includes how far it had slid up through her hand to stay off the floor: that slide
        // goes on being added below, so it is not carried twice; a walking staff starts from where its butt is)
        if (mode == pole_walk) slid_ = 0.0f;
        pole_off_ = pole_foot_ - pole_dir_ * slid_ - foot_rel;
        // (the pole goes on at the pace it had: a change of grip never checks it at a stroke, and her hand with it)
        pole_off_v_ = pole_foot_pace_;
        // the angle of the pole last step, seen in this step's plane
        const float cos_rel = std::cos(pole_yaw_ - plane_yaw);
        const float was = std::atan2(std::sin(pole_angle_), std::cos(pole_angle_) * (cos_rel >= 0.0f ? 1.0f : -1.0f));
        pole_ang_off_ = wrap_pi(was - ang);
        pole_ang_off_v_ = cos_rel >= 0.0f ? pole_angle_pace_ : -pole_angle_pace_;
    }
    if (aimed && mode == pole_plant) {
        // the latch: the butt stands on the iron at once. The pole still passes through her right hand where it
        // was on the last step, and eases into the vault's line from there (her arms never jump with the latch)
        pole_off_ = st::Vec3{};
        pole_off_v_ = st::Vec3{};
        if (!pole_aimed_ && ready_) {
            const st::Vec3 hand_was = sk.hand[1] + st::Vec3{b.pos.x - prev_pos_.x, b.pos.y - prev_pos_.y, 0.0f};
            const st::Vec3 through = hand_was - foot_target;
            const float lt = st::length(through);
            if (lt > 0.25f && lt < pole_len) {
                const float along_plane = through.x * std::cos(plane_yaw) + through.z * std::sin(plane_yaw);
                pole_ang_off_ = wrap_pi(std::atan2(through.y, along_plane) - ang);
                pole_ang_off_v_ = 0.0f;
                grip_off_[0] = (lt + (grip_[0] - grip_[1])) - grip_a;
                grip_off_[1] = lt - grip_b;
                grip_off_v_ = {};
            }
        }
        decay(pole_ang_off_, pole_ang_off_v_, 0.022f);
    } else if (aimed) {
        pole_off_ = st::Vec3{};
        pole_off_v_ = st::Vec3{};
        pole_ang_off_ = 0.0f;
        pole_ang_off_v_ = 0.0f;
    } else {
        // (the pole is heavy: a take-off that opens her body fast does not throw it about any faster than a change of grip)
        const float half = st::lerp(pole_halflife, 0.008f, hurry);
        decay(pole_off_.x, pole_off_v_.x, half);
        decay(pole_off_.y, pole_off_v_.y, half);
        decay(pole_off_.z, pole_off_v_.z, half);
        decay(pole_ang_off_, pole_ang_off_v_, half);
    }
    // (her hands slide along it to their new places: a change of grip is never a jump of the arm)
    decay(grip_off_[0], grip_off_v_[0], st::lerp(pole_halflife, 0.008f, hurry));
    decay(grip_off_[1], grip_off_v_[1], st::lerp(pole_halflife, 0.008f, hurry));
    grip_a += grip_off_[0];
    grip_b += grip_off_[1];
    if (mode != pole_carried && mode != pole_across) pole_turn_ = FigureSpring{};
    const float ang_shown = ang + pole_ang_off_;
    const st::Vec3 plane_f{std::cos(plane_yaw), 0.0f, std::sin(plane_yaw)};
    const st::Vec3 pole_dir = plane_f * std::cos(ang_shown) + up * std::sin(ang_shown);
    st::Vec3 pole_foot = root + foot_rel + pole_off_;
    float slid = 0.0f;
    if (!aimed) {
        // neither end goes under the floor she stands over: the pole slides up through her hand
        // (the floor under each end: the highest one not above her feet's own step; open air has none. It is
        // looked for a quarter of a metre ahead of her too, and the slide is eased: over the edge of a step the
        // pole has risen before its end is there, and never jumps)
        const st::Vec3 tip_now = pole_foot + pole_dir * pole_len;
        auto floor_near = [&](float x, float& y_out) {
            float ahead_y = 0.0f;
            const bool here = floor_below(f.collision, x, b.pos.y + 0.30f, y_out);
            const bool ahead = floor_below(f.collision, x + travel_ * 0.25f * st::clamp01(s.speed), b.pos.y + 0.30f, ahead_y);
            if (ahead && (!here || ahead_y > y_out)) y_out = ahead_y;
            return here || ahead;
        };
        float floor_foot = 0.0f;
        float floor_tip = 0.0f;
        const bool under_foot = floor_near(pole_foot.x, floor_foot);
        const bool under_tip = floor_near(tip_now.x, floor_tip);
        floor_foot += 0.012f;
        floor_tip += 0.012f;
        float want = 0.0f;
        if (under_foot && mode != pole_walk && pole_foot.y < floor_foot && pole_dir.y > 0.08f && b.pos.y - floor_foot < 1.2f) {
            want = st::min_of((floor_foot - pole_foot.y) / pole_dir.y, 0.7f);
        } else if (under_tip && tip_now.y < floor_tip && pole_dir.y < -0.08f && b.pos.y - floor_tip < 1.2f) {
            want = -st::min_of((floor_tip - tip_now.y) / -pole_dir.y, 0.7f);
        }
        // (out of the floor briskly, back down through her hand at leisure)
        slid_ = ready_ ? approach(slid_, want, std::fabs(want) > std::fabs(slid_) ? 0.09f : 0.04f) : want;
        slid = slid_;
        pole_foot = pole_foot + pole_dir * slid;
    } else {
        slid_ = 0.0f;
    }
    // ---- the hands: on the pole, on the ground (a hard landing), on a lip (the mantle), or where the pose swings
    // them. The right hand first: it is always on the pole; a pole that is out of its reach comes to the hand
    // (an aimed one stays on its point: the hand lets it slide) ----
    const float hand2 = st::clamp01(ch(ch_hand2));
    for (std::int32_t n = 0; n < 2; ++n) {
        const std::int32_t i = 1 - n;
        const std::size_t k = static_cast<std::size_t>(i);
        const float side = i == 0 ? 1.0f : -1.0f;
        st::Vec3 goal = wrist_pose[k];
        st::Vec3 shoulder = sk.shoulder[k];
        bool on = false;
        if (i == 1) {
            const float g = st::clamp_of(grip_b - slid, 0.04f, pole_len - 0.04f);
            grip_[1] = g;
            goal = pole_foot + pole_dir * g;
            on = true;
        } else {
            grip_[0] = st::clamp_of(grip_a - slid, 0.04f, pole_len - 0.04f);
            const st::Vec3 grip = pole_foot + pole_dir * grip_[0];
            sk.grip[k] = grip;
            goal = st::lerp(goal, grip, hand2);
            on = hand2 > 0.85f;
            if (hand_down_.x > 0.01f) {
                // a hard landing: the free hand goes to the ground in front of her (the shoulder reaches with it)
                const st::Vec3 spot{b.pos.x + f0.x * 0.34f + pb.s.x * 0.10f, ground_y + 0.035f, root.z + f0.z * 0.34f + pb.s.z * 0.10f};
                const float w = st::clamp01(hand_down_.x * 1.25f);
                goal = st::lerp(goal, spot, w);
                const st::Vec3 to = goal - shoulder;
                const float far_by = st::length(to) - (ms_.upper_arm_len + ms_.forearm_len) * 0.99f;
                if (far_by > 0.0f) shoulder = shoulder + st::normalized(to) * (st::min_of(far_by, 0.09f) * w);
                on = false;
            }
        }
        if (i == 0) {
            // the mantle: her left hand goes to the ledge's lip, and comes off it, over a few steps
            float want = 0.0f;
            if (s.mantle) {
                const float k01 = st::clamp01(static_cast<float>(b.phase_steps) / static_cast<float>(st::max_of(f.tuning->p.mantle_steps, 1)));
                want = 1.0f - st::smoothstep(0.60f, 0.86f, k01);
                lip_at_ = st::Vec3{b.mantle_lip.x - static_cast<float>(b.mantle_dir) * 0.03f, b.mantle_lip.y + 0.02f, root.z + side * 0.13f * std::cos(yaw)};
            }
            spring_to(lip_hold_, want, 44.0f, 1.0f);
            if (lip_hold_.x > 0.004f) goal = st::lerp(goal, lip_at_, st::clamp01(lip_hold_.x));
            // (her hand at the scarf's knot under her chin: put there, whichever way she is turned)
            if (tidy_.x > 0.004f && !on && hand_down_.x < 0.01f) {
                const st::Vec3 knot = neck + cb.f * 0.115f + cb.u * 0.035f + cb.s * 0.02f;
                goal = st::lerp(goal, knot, st::smoothstep(0.0f, 1.0f, st::clamp01(tidy_.x)));
            }
            // (the idle's acts: looking back along the street her free hand rests on her waist, the elbow out;
            // crouched, her forearm lies on her raised knee, the hand hanging past it)
            const float w_look = act_w_[static_cast<std::size_t>(figure_act_look_back)];
            const float w_crouch = act_w_[static_cast<std::size_t>(figure_act_crouch)];
            if (w_look > 0.004f && !on && hand_down_.x < 0.01f) {
                const st::Vec3 waist_spot = waist + wb.s * 0.145f + wb.u * 0.03f + wb.f * 0.03f;
                goal = st::lerp(goal, waist_spot, st::smoothstep(0.0f, 1.0f, w_look));
            }
            if (w_crouch > 0.004f && !on && hand_down_.x < 0.01f) {
                const st::Vec3 knee_spot = sk.knee[0] + pb.f * 0.10f + up * 0.075f;
                goal = st::lerp(goal, knee_spot, st::smoothstep(0.0f, 1.0f, w_crouch));
                // (and from her knee down to the stone before her foot)
                const st::Vec3 stone{sk.toe[0].x + s.facing * 0.10f, ground_y + 0.04f, sk.toe[0].z};
                goal = st::lerp(goal, stone, st::smoothstep(0.0f, 1.0f, touch_));
            }
        }
        if (i == 1 && !aimed) {
            // A staff taken out of another grip (a pole coming down out of a strike) is brought to its place at a
            // hand's pace, and her hand never passes through her own shoulder on the way (it did: the arm folded
            // shut and its elbow flipped): it keeps a hand's length from the shoulder and goes round in front,
            // the pole with it.
            st::Vec3 moved = goal;
            if (mode == pole_staff && ready_) {
                const st::Vec3 was = sk.hand[1] + st::Vec3{b.pos.x - prev_pos_.x, b.pos.y - prev_pos_.y, 0.0f};
                const st::Vec3 step = moved - was;
                const float len = st::length(step);
                constexpr float pace = 0.07f;
                if (len > pace && len < 1.5f) moved = was + step * (pace / len);
            }
            constexpr float least = 0.21f;
            const st::Vec3 to = moved - shoulder;
            const float d = st::length(to);
            if (d < least) {
                const float in = st::clamp01(4.0f * (1.0f - d / least));
                const st::Vec3 out = d > 1.0e-3f ? to * (1.0f / d) : cb.f;
                moved = shoulder + st::normalized(out + cb.f * (0.35f * in)) * least;
            }
            pole_foot = pole_foot + (moved - goal);
            goal = moved;
        }
        st::Vec3 hint = elbow_pose[k] - sk.shoulder[k];
        if (st::length(hint) < 1.0e-4f) hint = cb.s * side - cb.u;
        {
            // the side the elbow bends to: the pose's, but it comes round at a pace (where the hand's line passes
            // through the pose's upper arm the side is not defined: an elbow must never flip there)
            const st::Vec3 line = st::normalized(goal - shoulder);
            st::Vec3 want = hint - line * st::dot(hint, line);
            st::Vec3 was = elbow_side_[k] - line * st::dot(elbow_side_[k], line);
            const float want_len = st::length(want);
            const float was_len = st::length(was);
            if (ready_ && was_len > 1.0e-3f) {
                was = was * (1.0f / was_len);
                if (want_len < 0.02f) {
                    want = was;
                } else {
                    want = want * (1.0f / want_len);
                    const float most = 0.16f * st::clamp01(want_len / 0.10f) + 0.03f;   // radians a step
                    const float ca = st::clamp_of(st::dot(was, want), -1.0f, 1.0f);
                    if (ca < std::cos(most)) {
                        st::Vec3 across = want - was * ca;
                        if (st::length(across) < 1.0e-3f) across = st::cross(line, was);
                        across = st::normalized(across);
                        want = was * std::cos(most) + across * std::sin(most);
                    }
                }
                hint = want;
            }
            const st::Vec3 kept = hint - line * st::dot(hint, line);
            elbow_side_[k] = st::length(kept) > 1.0e-4f ? st::normalized(kept) : st::Vec3{0.0f, -1.0f, 0.0f};
        }
        st::Vec3 elbow;
        st::Vec3 wrist;
        solve_two_bone(shoulder, goal, ms_.upper_arm_len, ms_.forearm_len, hint, elbow, wrist);
        if (i == 1) {
            if (!aimed) {
                // out of her reach: the pole comes to her hand
                pole_foot = pole_foot + (wrist - goal);
                goal = wrist;
            }
            sk.grip[k] = goal;
        }
        sk.shoulder[k] = shoulder;
        sk.elbow[k] = elbow;
        sk.hand[k] = wrist;
        sk.on_pole[k] = on;
    }
    pole_mode_ = mode;
    pole_aimed_ = aimed;
    {
        // its pace on this step (a pole placed, as on the first step, has none)
        const st::Vec3 moved = (pole_foot - root) - pole_foot_;
        const float turned = wrap_pi(ang_shown - pole_angle_);
        const bool same = ready_ && std::cos(pole_yaw_ - plane_yaw) > 0.9f && st::length(moved) < 0.2f && std::fabs(turned) < 0.5f;
        pole_foot_pace_ = same ? moved * (1.0f / step_s) : st::Vec3{};
        pole_angle_pace_ = same ? turned / step_s : 0.0f;
    }
    pole_foot_ = pole_foot - root;
    pole_angle_ = ang_shown;
    pole_yaw_ = plane_yaw;
    sk.pole_foot = pole_foot;
    sk.pole_tip = pole_foot + pole_dir * pole_len;
    pole_dir_ = pole_dir;

    // ---- the roll: the whole body turns about its middle ----
    const float rot = ch(ch_rot);
    if (std::fabs(rot) > 1.0e-4f) {
        const st::Vec3 centre = root + up * 0.50f;
        const float c = std::cos(rot);
        const float sn = std::sin(rot);
        const st::Vec3 s0{-std::sin(yaw), 0.0f, std::cos(yaw)};
        auto turn = [&](st::Vec3& q) {
            const st::Vec3 rel = q - centre;
            const float a = st::dot(rel, f0);
            const float h = rel.y;
            const float w = st::dot(rel, s0);
            q = centre + f0 * (a * c + h * sn) + up * (h * c - a * sn) + s0 * w;
        };
        auto turn_dir = [&](st::Vec3& q) {
            const float a = st::dot(q, f0);
            const float h = q.y;
            const float w = st::dot(q, s0);
            q = f0 * (a * c + h * sn) + up * (h * c - a * sn) + s0 * w;
        };
        turn(sk.pelvis);
        turn(sk.waist);
        turn(sk.chest);
        turn(sk.neck);
        turn(sk.head);
        turn(neck_top_);
        for (std::size_t k = 0; k < 2; ++k) {
            turn(sk.hip[k]);
            turn(sk.knee[k]);
            turn(sk.ankle[k]);
            turn(sk.toe[k]);
            turn(sk.shoulder[k]);
            turn(sk.elbow[k]);
            turn(sk.hand[k]);
            turn(sk.grip[k]);
            feet_[k].ankle = sk.ankle[k];
            foot_pitch_[k] = feet_[k].pitch - rot;
        }
        turn(sk.pole_foot);
        turn(sk.pole_tip);
        turn_dir(pole_dir_);
        for (std::size_t k = 0; k < 3; ++k) {
            turn_dir(pelvis_b_[k]);
            turn_dir(waist_b_[k]);
            turn_dir(chest_b_[k]);
            turn_dir(head_b_[k]);
        }
    }
}

// -------------------------------------------------------------------------------------------------
// Pass N round 2: the hit in her body (the juries: "the flash is there, but her body does not feel the hit"). On a
// contact the lab freezes her (the hit-stop: she is not advanced); on the steps after it her trunk snaps back from
// the struck point, the arms and the pole with it (the pole kicks off the iron), held a few steps, and rebounds past
// her pose before it settles; in the air all of her is thrown back off it a little as well. Its size by kind: a
// lamp's port the most (she rebounds off the post), a bell, a sign, iron the least; a plant's latch a short
// compression toward the iron. Springs only (the drawn points keep their pace: no pop); the solve never sees it.
// -------------------------------------------------------------------------------------------------
void LabFigure::apply_recoil(const FigureFrame& f, const Situation& s) {
    using namespace figure_detail;
    if (!f.hit_answer) {
        recoil_turn_ = FigureSpring{};
        recoil_kick_ = FigureSpring{};
        recoil_wheel_ = FigureSpring{};
        recoil_x_ = FigureSpring{};
        recoil_y_ = FigureSpring{};
        recoil_left_ = 0;
        recoil_turn_to_ = 0.0f;
        return;
    }
    if (f.strike_events != nullptr && f.world != nullptr) {
        for (std::int32_t i = 0; i < f.strike_events->count; ++i) {
            const st::StrikeEvent& e = f.strike_events->items[static_cast<std::size_t>(i)];
            const bool contact = e.kind == st::StrikeEventKind::Contact;
            const bool latch = e.kind == st::StrikeEventKind::PlantLatch;
            if ((!contact && !latch) || e.point < 0 || static_cast<std::size_t>(e.point) >= f.world->points.size()) continue;
            const st::StrikePoint& p = f.world->points[static_cast<std::size_t>(e.point)];
            float turn = 0.26f;
            float push = 0.14f;
            if (p.kind == st::StrikeKind::Port) {
                turn = 0.55f;
                push = 0.30f;
            } else if (p.kind == st::StrikeKind::Bell) {
                turn = 0.36f;
                push = 0.16f;
            } else if (p.kind == st::StrikeKind::Sign) {
                turn = 0.30f;
                push = 0.13f;
            }
            if (latch) {
                turn = 0.10f;
                push = -0.06f;   // a plant: she is drawn in onto the iron, then springs
            }
            // away from the point, as the camera sees it: a point ahead of her chest (+x) turns her trunk back
            // (counter-clockwise), a point above it presses her down
            st::Vec2 d{p.at.x - sk_.chest.x, p.at.y - sk_.chest.y};
            if (st::length(d) < 0.05f) d = st::Vec2{s.facing, 0.0f};
            d = st::normalized(d);
            recoil_turn_to_ = (d.x >= 0.0f ? 1.0f : -1.0f) * turn * (0.55f + 0.45f * std::fabs(d.x));
            // (a flame that passes is followed by the pole's wheel, which leads the pole: all of her takes the hit)
            const float whole = flame_passed_ ? 1.5f : 1.0f;
            recoil_push_ = st::Vec2{-d.x * push * whole, -d.y * push * whole};
            recoil_left_ = 8;
        }
    }
    const bool out = recoil_left_ > 0;
    if (recoil_left_ > 0) --recoil_left_;
    // out: a fast snap (held); back: a looser spring that overshoots (the rebound)
    spring_to(recoil_turn_, out ? recoil_turn_to_ : 0.0f, out ? 30.0f : 15.0f, out ? 0.9f : 0.32f);
    bool any_planted = false;
    for (const FigureFoot& ft : feet_) any_planted = any_planted || (ft.planted && !ft.sliding);
    const bool loose = !any_planted && !s.grounded;
    spring_to(recoil_x_, (out && loose) ? recoil_push_.x : 0.0f, out ? 28.0f : 13.0f, out ? 0.9f : 0.4f);
    spring_to(recoil_y_, (out && loose) ? recoil_push_.y : 0.0f, out ? 28.0f : 13.0f, out ? 0.9f : 0.4f);
    if (any_planted) {
        // her feet hold the ground: what is left of the throw goes (no foot ever slides for it)
        recoil_x_.x *= 0.8f;
        recoil_y_.x *= 0.8f;
        recoil_x_.v *= 0.8f;
        recoil_y_.v *= 0.8f;
    }
    const float a = recoil_turn_.x;
    const st::Vec3 off{recoil_x_.x, recoil_y_.x, 0.0f};
    if (wheel_ || flame_passed_) {
        recoil_wheel_ = FigureSpring{0.7f, 0.0f};   // (known at the contact itself, before her trunk has turned at all;
                                                    // the pole still takes a little of the trunk's throw)
    } else {
        spring_to(recoil_wheel_, 0.0f, 20.0f, 1.0f);
    }
    if (std::fabs(a) < 1.0e-5f && std::fabs(off.x) < 1.0e-5f && std::fabs(off.y) < 1.0e-5f) return;
    // the pole kicks off the iron once the aim lets it go: it turns further about her right hand (her left hand goes
    // with it)
    spring_to(recoil_kick_, pole_aimed_ ? 0.0f : 0.9f * a, 34.0f, 0.9f);
    // (not through the wheel after a port: that is the strike's own follow-through, led by the pole's weight)
    if (!pole_aimed_ && !wheel_ && std::fabs(recoil_kick_.x) > 1.0e-5f) {
        const float k = recoil_kick_.x;
        const float ck = std::cos(k);
        const float sk = std::sin(k);
        const st::Vec3 rh = sk_.hand[1];
        auto kick_pt = [&](st::Vec3& q) {
            const float x = q.x - rh.x;
            const float y = q.y - rh.y;
            q.x = rh.x + x * ck - y * sk;
            q.y = rh.y + x * sk + y * ck;
        };
        kick_pt(sk_.pole_foot);
        kick_pt(sk_.pole_tip);
        kick_pt(sk_.grip[1]);
        if (sk_.on_pole[0]) {
            kick_pt(sk_.grip[0]);
            // her left hand rides the pole; the arm is solved again to it (its elbow bends the side it did)
            kick_pt(sk_.hand[0]);
            const st::Vec3 hint = sk_.elbow[0] - (sk_.shoulder[0] + sk_.hand[0]) * 0.5f;
            st::Vec3 elbow;
            st::Vec3 wrist;
            solve_two_bone(sk_.shoulder[0], sk_.hand[0], ms_.upper_arm_len, ms_.forearm_len, hint, elbow, wrist);
            sk_.elbow[0] = elbow;
            sk_.hand[0] = wrist;
        }
    }
    // an aimed pole keeps its point exact (the sweep's tip on the port, a plant's butt on the iron): it turns about
    // it to pass through her right hand
    const bool aim_tip = pole_aimed_ && f.strike != nullptr && f.strike->phase == st::StrikePhase::Sweep;
    const bool aim_foot = pole_aimed_ && !aim_tip;
    const st::Vec3 aim_at = aim_tip ? sk_.pole_tip : sk_.pole_foot;
    const float pole_now = st::length(sk_.pole_tip - sk_.pole_foot);
    const float ca = std::cos(a);
    const float sa = std::sin(a);
    const st::Vec3 pivot = sk_.waist;
    auto turn_pt = [&](st::Vec3& q) {
        const float x = q.x - pivot.x;
        const float y = q.y - pivot.y;
        q.x = pivot.x + x * ca - y * sa;
        q.y = pivot.y + x * sa + y * ca;
    };
    auto turn_dir = [&](st::Vec3& q) {
        const float x = q.x;
        const float y = q.y;
        q.x = x * ca - y * sa;
        q.y = x * sa + y * ca;
    };
    turn_pt(sk_.chest);
    turn_pt(sk_.neck);
    turn_pt(sk_.head);
    turn_pt(neck_top_);
    // the wheel after a port is led by the pole's own weight: her trunk takes the hit, the pole in her hands goes on
    // its own way (blended in and out: the arms are solved again to hands that turn the less)
    const float wk = st::clamp01(recoil_wheel_.x);
    const float b = a * (1.0f - wk);
    const float cb = std::cos(b);
    const float sb = std::sin(b);
    auto turn_b = [&](st::Vec3& q) {
        const float x = q.x - pivot.x;
        const float y = q.y - pivot.y;
        q.x = pivot.x + x * cb - y * sb;
        q.y = pivot.y + x * sb + y * cb;
    };
    for (std::size_t k = 0; k < 2; ++k) {
        turn_pt(sk_.shoulder[k]);
        turn_b(sk_.elbow[k]);
        turn_b(sk_.hand[k]);
        turn_b(sk_.grip[k]);
    }
    turn_b(sk_.pole_foot);
    turn_b(sk_.pole_tip);
    if (wk > 1.0e-3f) {
        for (std::size_t k = 0; k < 2; ++k) {
            const st::Vec3 hint = sk_.elbow[k] - (sk_.shoulder[k] + sk_.hand[k]) * 0.5f;
            st::Vec3 elbow;
            st::Vec3 wrist;
            solve_two_bone(sk_.shoulder[k], sk_.hand[k], ms_.upper_arm_len, ms_.forearm_len, hint, elbow, wrist);
            const st::Vec3 moved = wrist - sk_.hand[k];
            sk_.elbow[k] = elbow;
            sk_.hand[k] = wrist;
            if (k == 1) {
                // (the pole stays in her right hand)
                sk_.pole_foot = sk_.pole_foot + moved;
                sk_.pole_tip = sk_.pole_tip + moved;
                sk_.grip[0] = sk_.grip[0] + moved;
                sk_.grip[1] = sk_.grip[1] + moved;
            }
        }
    }
    for (std::size_t k = 0; k < 3; ++k) {
        turn_dir(waist_b_[k]);
        turn_dir(chest_b_[k]);
        turn_dir(head_b_[k]);
    }
    if (!any_planted) {
        auto move = [&](st::Vec3& q) { q = q + off; };
        move(sk_.pelvis);
        move(sk_.waist);
        move(sk_.chest);
        move(sk_.neck);
        move(sk_.head);
        move(neck_top_);
        for (std::size_t k = 0; k < 2; ++k) {
            move(sk_.hip[k]);
            move(sk_.knee[k]);
            move(sk_.ankle[k]);
            move(sk_.toe[k]);
            move(sk_.shoulder[k]);
            move(sk_.elbow[k]);
            move(sk_.hand[k]);
            move(sk_.grip[k]);
        }
        move(sk_.pole_foot);
        move(sk_.pole_tip);
        // in the air her legs swing the other way about her hips: her whole body bows away from the hit
        const float lb = -0.55f * a;
        const float cl = std::cos(lb);
        const float sl = std::sin(lb);
        for (std::size_t k = 0; k < 2; ++k) {
            const st::Vec3 hp = sk_.hip[k];   // (about each hip: the bones keep their lengths)
            auto leg_pt = [&](st::Vec3& q) {
                const float x = q.x - hp.x;
                const float y = q.y - hp.y;
                q.x = hp.x + x * cl - y * sl;
                q.y = hp.y + x * sl + y * cl;
            };
            leg_pt(sk_.knee[k]);
            leg_pt(sk_.ankle[k]);
            leg_pt(sk_.toe[k]);
            foot_pitch_[k] += lb * (std::cos(feet_[k].yaw) >= 0.0f ? 1.0f : -1.0f);
        }
    }
    if (aim_tip || aim_foot) {
        const st::Vec3 h = sk_.hand[1];
        st::Vec3 dir = h - aim_at;
        const float dl = st::length(dir);
        if (dl > 1.0e-3f && pole_now > 1.0e-3f) {
            dir = dir / dl;
            if (aim_tip) {
                sk_.pole_tip = aim_at;
                sk_.pole_foot = aim_at + dir * pole_now;
            } else {
                sk_.pole_foot = aim_at;
                sk_.pole_tip = aim_at + dir * pole_now;
            }
            for (std::size_t k = 0; k < 2; ++k) {
                if (!sk_.on_pole[k]) continue;
                const st::Vec3 along = sk_.pole_tip - sk_.pole_foot;
                const float u = st::clamp01(st::dot(sk_.grip[k] - sk_.pole_foot, along) / st::max_of(st::dot(along, along), 1.0e-6f));
                sk_.grip[k] = sk_.pole_foot + along * u;
            }
        }
    }
}

// -------------------------------------------------------------------------------------------------
// Pass N round 2: the vault's flight (the juries: "a long float, the pose barely changes, her legs splay stiffly
// like a puppet"). Off the pole her legs gather and lead: both thighs come up in front of her, the shins hang
// under the knees (the one a little behind the other), held over the top, and they reach down again for the
// landing. Drawn only; springs, so nothing pops.
// -------------------------------------------------------------------------------------------------
void LabFigure::apply_vault_flight(const FigureFrame& f, const Situation& s) {
    using namespace figure_detail;
    const float age = static_cast<float>(f.release_age);
    float want = 0.0f;
    if (f.hit_answer && s.air && f.release_age < 120) {
        // gathered from the push off the top, held, and let down as she comes to her landing
        const st::BodyMotion& b = *f.body;
        const float down = b.vel.y < 0.0f ? st::smoothstep(0.0f, -3.5f, b.vel.y) : 0.0f;
        want = st::smoothstep(1.0f, 10.0f, age) * (1.0f - down);
    }
    if (!f.hit_answer) {
        vault_tuck_ = FigureSpring{};
        return;
    }
    spring_to(vault_tuck_, want, 22.0f, 1.0f);
    const float k = st::clamp01(vault_tuck_.x);
    if (k < 1.0e-3f) return;
    const float fx = s.facing;
    for (std::size_t i = 0; i < 2; ++i) {
        // the near leg a little higher and further forward than the far one: two legs, not one
        const float lift = i == 0 ? 0.75f : 0.45f;
        const st::Vec3 hip = sk_.hip[i];
        st::Vec3 thigh{fx * std::cos(lift), std::sin(lift), 0.0f};
        st::Vec3 shin = st::normalized(st::Vec3{fx * (i == 0 ? -0.25f : -0.55f), -1.0f, 0.0f});
        if (ms_.leg() != FigureMeasures{}.leg()) {
            // (body stage 1, round 2, her measures: a long coat hides a tuck: the jury saw "a bundle with a head on
            // top". Her flight is a stride: the near knee forward and bent, its foot under it; the far leg long behind
            // and below her, its knee soft: two legs, each with a knee and a foot, clear of the hem)
            thigh = i == 0 ? st::Vec3{fx * std::cos(0.25f), std::sin(0.25f), 0.0f} : st::Vec3{-fx * std::cos(1.05f), -std::sin(1.05f), 0.0f};
            shin = i == 0 ? st::normalized(st::Vec3{fx * 0.10f, -1.0f, 0.0f}) : st::normalized(st::Vec3{-fx * 0.85f, -0.55f, 0.0f});
        }
        const st::Vec3 knee_to{hip.x + thigh.x * ms_.thigh_len, hip.y + thigh.y * ms_.thigh_len, sk_.knee[i].z};
        const st::Vec3 knee = sk_.knee[i] + (knee_to - sk_.knee[i]) * k;
        const st::Vec3 shin_now = sk_.ankle[i] - sk_.knee[i];
        const st::Vec3 ankle_to{knee.x + shin.x * ms_.shin_len, knee.y + shin.y * ms_.shin_len, sk_.ankle[i].z};
        const st::Vec3 ankle_from = knee + shin_now;
        const st::Vec3 ankle = ankle_from + (ankle_to - ankle_from) * k;
        const st::Vec3 toe_off = sk_.toe[i] - sk_.ankle[i];
        // (the limbs keep their lengths: knee on the thigh's length from the hip, the ankle on the shin's)
        st::Vec3 kd = knee - hip;
        const float kl = st::length(kd);
        const st::Vec3 knee_f = kl > 1.0e-4f ? hip + kd * (ms_.thigh_len / kl) : knee;
        st::Vec3 ad = ankle - knee_f;
        const float al = st::length(ad);
        const st::Vec3 ankle_f = al > 1.0e-4f ? knee_f + ad * (ms_.shin_len / al) : ankle;
        sk_.knee[i] = knee_f;
        sk_.ankle[i] = ankle_f;
        sk_.toe[i] = ankle_f + toe_off;
    }
}

// -------------------------------------------------------------------------------------------------
// Pass N: the pop filter. Whatever changes in one step in the solve (a pose's target, a hand taken onto or off the
// pole, the pole's mode, the end of an aim) is carried as an offset that eases out over about a tenth of a second
// (inertialisation): the drawn hands and pole keep their pace through it. Lengths are kept (the pole is 1.8 m, the
// arms are solved again), the right hand stays on the pole, and an aimed pole stays exactly on its point.
// -------------------------------------------------------------------------------------------------
void LabFigure::settle_pops() {
    using namespace figure_detail;
    FigureSkeleton& sk = sk_;
    const FigureSkeleton& raw = raw_sk_;
    const st::Vec3 base = raw.pelvis;
    // On a step on which the hold changes, what the solve's points add to their pace is carried as an offset that
    // eases out, critically damped at 26 rad/s (a metre's leap then moves at most 8 cm a step). Out of a freeze the drawn point starts again
    // from stillness: 5 cm on the first step, then 10, 20, 40 at most.
    constexpr float jump = 0.02f;
    constexpr float omega = 26.0f;
    const std::int32_t after = held_ > 0 && held_ <= 4 ? held_ : 0;
    // (a sweep's start is its thrust, the solve's own: not a change of hold to be eased)
    const bool change = ready_ && ((pole_mode_ != pop_mode_ && pole_mode_ != 2) || pole_aimed_ != pop_aimed_ || raw.on_pole[0] != pop_on_[0] ||
                                   raw.on_pole[1] != pop_on_[1]);
    pop_mode_ = pole_mode_;
    pop_aimed_ = pole_aimed_;
    pop_on_ = raw.on_pole;
    held_ = held_ > 0 && held_ < 5 ? held_ + 1 : 0;
    auto track = [&](PopTrack& t, st::Vec3 sig) -> st::Vec3 {
        if (!t.have || !ready_) {
            t = PopTrack{};
            t.last = sig;
            t.drawn = sig;
            t.have = true;
            return sig;
        }
        if (after == 1) {
            t.vel = st::Vec3{};
            t.off_v = st::Vec3{};
        }
        // (only on a step on which the solve changes how she holds the pole: its mode, an aim taken or let go, a
        // hand taken onto it or off it; a designed move, however brisk, is the solve's own)
        const st::Vec3 moved = sig - t.last;
        const st::Vec3 ex = moved - t.vel;
        if (change && st::length(ex) > jump) t.off = t.off - ex;
        t.vel = moved;
        const st::Vec3 acc = t.off * (-omega * omega) - t.off_v * (2.0f * omega);
        t.off_v = t.off_v + acc * step_s;
        t.off = t.off + t.off_v * step_s;
        st::Vec3 out = sig + t.off;
        if (after > 0) {
            const float cap = 0.05f * static_cast<float>(1 << (after - 1));
            const st::Vec3 d = out - t.drawn;
            const float dl = st::length(d);
            if (dl > cap) {
                out = t.drawn + d * (cap / dl);
                t.off = out - sig;
                t.off_v = st::Vec3{};
            }
        }
        t.last = sig;
        t.drawn = out;
        return out;
    };
    // a butt that stands still in the world (on the ground, on an iron) stays where it stands
    const bool standing = !pole_aimed_ && ready_ && pop_stood_ && st::length(raw.pole_foot - pop_foot_was_) < 0.002f;
    pop_stood_ = true;
    pop_foot_was_ = raw.pole_foot;
    // the pole: each end eased, then its length kept about its middle; an aimed pole is exact
    const st::Vec3 raw_dir = st::normalized(raw.pole_tip - raw.pole_foot);
    st::Vec3 foot = base + track(pop_[2], raw.pole_foot - base);
    st::Vec3 tip = base + track(pop_[3], raw.pole_tip - base);
    st::Vec3 dir = tip - foot;
    if (st::length(dir) < 0.2f) dir = raw_dir;
    dir = st::normalized(dir);
    if (pole_aimed_) {
        foot = raw.pole_foot;
        dir = raw_dir;
    } else {
        const st::Vec3 mid = (foot + tip) * 0.5f;
        foot = mid - dir * (pole_len * 0.5f);
    }
    // the hands: on the pole at the place the solve gave them, or where the pose put them; eased like the pole
    for (std::int32_t n = 0; n < 2; ++n) {
        const std::int32_t i = 1 - n;   // the right hand first: the pole comes to it
        const std::size_t k = static_cast<std::size_t>(i);
        const float g = st::dot(raw.hand[k] - raw.pole_foot, raw_dir);
        const st::Vec3 perp = raw.hand[k] - (raw.pole_foot + raw_dir * g);
        const bool held = raw.on_pole[k] || (i == 1 && !pole_aimed_);
        st::Vec3 sig = held ? foot + dir * g + perp : raw.hand[k];
        st::Vec3 goal = base + track(pop_[k], sig - base);
        // the elbow: the solve's own where the hand is the solve's; otherwise solved again, its side coming round
        // from last step's toward the solve's at a pace (it never flips)
        const st::Vec3 line = st::normalized(goal - raw.shoulder[k]);
        st::Vec3 want = (raw.elbow[k] - raw.shoulder[k]);
        want = want - line * st::dot(want, line);
        st::Vec3 was = pop_side_[k] - line * st::dot(pop_side_[k], line);
        st::Vec3 hint = want;
        if (ready_ && st::length(was) > 1.0e-3f && st::length(want) > 1.0e-3f) {
            was = st::normalized(was);
            want = st::normalized(want);
            const float ca = st::clamp_of(st::dot(was, want), -1.0f, 1.0f);
            constexpr float most = 0.12f;   // radians a step
            if (ca < std::cos(most)) {
                st::Vec3 across = want - was * ca;
                if (st::length(across) < 1.0e-3f) across = st::cross(line, was);
                across = st::normalized(across);
                hint = was * std::cos(most) + across * std::sin(most);
            }
        }
        st::Vec3 elbow = raw.elbow[k];
        st::Vec3 wrist = raw.hand[k];
        if (st::length(goal - raw.hand[k]) > 0.001f) solve_two_bone(raw.shoulder[k], goal, ms_.upper_arm_len, ms_.forearm_len, hint, elbow, wrist);
        {
            const st::Vec3 side = (elbow - raw.shoulder[k]) - line * st::dot(elbow - raw.shoulder[k], line);
            if (st::length(side) > 1.0e-4f) pop_side_[k] = st::normalized(side);
        }
        if (i == 1 && !pole_aimed_ && !standing) {
            // the pole passes through her right hand at its place along it
            foot = foot + (wrist - (foot + dir * g));
            sk.grip[k] = wrist;
        } else if (i == 1 && standing) {
            // its butt stands where the solve stood it (a staff, a post, a walking staff's plant): the pole turns
            // about it to pass through her hand
            const st::Vec3 d = wrist - raw.pole_foot;
            if (st::length(d) > 0.3f && st::length(d) < pole_len - 0.05f) dir = st::normalized(d);
            foot = raw.pole_foot;
            sk.grip[k] = foot + dir * st::dot(wrist - foot, dir);
        } else if (i == 1) {
            // aimed: the end on the point stays exactly there and the pole turns about it to pass through her hand
            // (an aim taken in one step never throws her arm: the pole comes round to it)
            if (pole_mode_ == 3) {
                const st::Vec3 d = wrist - raw.pole_foot;
                if (st::length(d) > 0.3f && st::length(d) < pole_len - 0.05f) dir = st::normalized(d);
                foot = raw.pole_foot;
            } else {
                const st::Vec3 d = raw.pole_tip - wrist;
                if (st::length(d) > 0.3f && st::length(d) < pole_len - 0.05f) dir = st::normalized(d);
                foot = raw.pole_tip - dir * pole_len;
            }
            sk.grip[k] = wrist;
        } else if (raw.on_pole[k]) {
            sk.grip[k] = foot + dir * g;
        }
        sk.elbow[k] = elbow;
        sk.hand[k] = wrist;
    }
    sk.pole_foot = foot;
    sk.pole_tip = foot + dir * pole_len;
    if (pole_aimed_ || standing) {
        // (the pole's ease goes on from the pole as drawn when the aim lets go)
        pop_[2].drawn = sk.pole_foot - base;
        pop_[3].drawn = sk.pole_tip - base;
        pop_[2].off = sk.pole_foot - raw.pole_foot;
        pop_[3].off = sk.pole_tip - raw.pole_tip;
        pop_[2].off_v = st::Vec3{};
        pop_[3].off_v = st::Vec3{};
    }
}

// -------------------------------------------------------------------------------------------------
// Cloth and hair
// -------------------------------------------------------------------------------------------------
void LabFigure::step_chains(const FigureFrame& f, const Situation& s) {
    using namespace figure_detail;
    const FigureSkeleton& sk = sk_;
    const st::Vec3 pf = pelvis_b_[0];
    const st::Vec3 pu = pelvis_b_[1];
    const st::Vec3 ps = pelvis_b_[2];
    const st::Vec3 cf = chest_b_[0];
    const st::Vec3 cu = chest_b_[1];
    const st::Vec3 wf = waist_b_[0];
    const st::Vec3 hf = head_b_[0];
    const st::Vec3 hu = head_b_[1];
    const float side_on = std::fabs(pf.x);              // 1 seen from the side, 0 from behind
    const float fdir = pf.x >= 0.0f ? 1.0f : -1.0f;
    const bool bounds = side_on > 0.45f && !s.roll;
    const float wake = static_cast<float>(age_) * 0.23f;
    const float wind = st::length(f.body->vel);
    // pass M-2: the breath's heat streams her coat, braid and scarf out behind her as a gust would (0: as pass L)
    const float gust_h = st::max_of(gust_, heat_ * st::clamp01(std::fabs(f.body->vel.x) / 3.0f));
    const float floor_y = ground_at(f.collision, f.body->pos.x, f.body->pos.y) + 0.02f;
    auto v2 = [](st::Vec3 q) { return st::Vec2{q.x, q.y}; };

    // the back of her body, from the head down to the pelvis: hair and scarf lie on it, never in her
    Bound back;
    back.dir = bounds ? -fdir : 0.0f;
    const st::Vec3 head_back = sk.head - hf * 0.10f;
    const st::Vec3 neck_back = sk.neck - cf * 0.085f;
    const st::Vec3 chest_back = sk.chest + cu * 0.10f - cf * 0.130f;
    const st::Vec3 waist_back = sk.waist + waist_b_[1] * 0.07f - wf * 0.110f;
    const st::Vec3 pelvis_back = sk.pelvis + pu * 0.04f - pf * 0.130f;
    back.add(head_back, neck_back, 0.012f);
    back.add(neck_back, chest_back, 0.012f);
    back.add(chest_back, waist_back, 0.012f);
    back.add(waist_back, pelvis_back, 0.012f);
    // (and on down the coat's back: the braid's end hangs at her hips, well inside this surface's lower end)
    back.add(pelvis_back, pelvis_back - pu * 0.30f - pf * 0.02f, 0.012f);
    back.most = 0.02f;
    // A hard stop or a turn throws hair and scarf past her: for a moment nothing holds them (they pass beside her
    // neck), they swing out ahead of her and fall back by their own weight; her back takes them again once they
    // are behind it (or, after a second, combs them back: never a jump).
    const bool thrown = s.grounded && (accel_.x * travel_ < -22.0f || ground_state_ == ground_brake);
    // (a pivot whips hair and scarf round after her: as she comes square they fly on the way she was going)
    const float whip = (s.grounded && turn_age_ < 1000 && pivot_age_ >= 7 && pivot_age_ < 14) ? turn_dir_ : 0.0f;
    const float turning = std::fabs(yaw_.x - yaw_goal_);
    // bowed deep (a hard landing's crouch): her back is a roof, not a wall: hair and scarf fall forward past her
    // head and hang there until she rises (held "behind her back" they would stand on her head like a stick)
    const bool bowed = cu.y < 0.55f && !s.roll;
    Bound taken = back;   // her back as it takes a chain again: gently at first
    auto which_side = [&](FigureChain& c, std::int32_t n, std::int32_t loose_steps) -> const Bound* {
        if (thrown || turning > 0.6f || bowed) {
            c.loose = st::max_of(c.loose, loose_steps);
        }
        if (c.loose > 0) {
            --c.loose;
            ++c.free_for;
            if (c.loose == 0 && bounds && c.free_for < 130) {
                // (hanging free it lies a hand's width inside the coat's back: only further in than that is it
                // still ahead of her)
                float deepest = 0.0f;
                for (std::int32_t i = 1; i < n; ++i) {
                    float hold = 0.0f;
                    deepest = st::max_of(deepest, bound_depth(back, c.p[static_cast<std::size_t>(i)], hold) * hold);
                }
                if (deepest > 0.09f) c.loose = 4;   // still ahead of her back: it swings on
            }
            if (c.loose > 0) return nullptr;
            c.held = 0;
        }
        c.free_for = 0;
        if (c.held < 1000) ++c.held;
        taken.most = st::lerp(0.0015f, back.most, st::smoothstep(0.0f, 50.0f, static_cast<float>(c.held)));
        return &taken;
    };
    const Bound none;
    // the front of her trunk as the camera sees it (its edge on the side she faces): a braid brought over her
    // shoulder lies along it
    Bound front;
    front.dir = bounds ? fdir : 0.0f;
    {
        const Basis cb{cf, cu, chest_b_[2]};
        const Basis wb{wf, waist_b_[1], waist_b_[2]};
        const Basis pb{pf, pu, ps};
        const st::Vec3 chest_mid = sk.chest + cu * 0.10f;
        const st::Vec3 waist_mid = sk.waist + waist_b_[1] * 0.07f;
        front.add(sk.neck + cu * 0.03f, chest_mid, 0.5f * seen_width(cb, 0.205f, 0.26f) + 0.012f);
        front.add(chest_mid, waist_mid, 0.5f * seen_width(cb, 0.255f, 0.36f) + 0.012f);
        front.add(waist_mid, sk.pelvis + pu * 0.04f, 0.5f * seen_width(wb, 0.215f, 0.28f) + 0.012f);
        front.add(sk.pelvis + pu * 0.04f, sk.pelvis - pu * 0.26f, 0.5f * seen_width(pb, 0.26f, 0.34f) + 0.012f);
    }

    // ---- the braid: heavy, long, from the back of her head ----
    {
        ChainLook look;
        look.link = 0.115f;
        look.drag = 0.968f;
        look.stiff = 0.65f;
        look.straight = 0.035f;
        look.flutter = 0.0f;
        look.weight = 2.0f;
        look.carry = 0.6f;
        look.follow = 0.09f;
        look.squeeze = 0.25f;
        look.topple = s.grounded ? 1.6f : 0.0f;
        look.passes = 4;
        const st::Vec3 a3 = sk.head - hf * 0.105f - hu * 0.005f;
        const st::Vec2 anchor = v2(a3);
        const st::Vec2 rest = st::normalized(st::Vec2{-0.12f * pf.x, -1.0f});
        if (!braid_.ready || !chain_finite(braid_.p.data(), 6)) {
            hang_chain(braid_.p.data(), braid_.prev.data(), 6, anchor, rest, look.link);
            braid_.drift = st::Vec2{};
            braid_.z = a3.z;
            braid_.ready = true;
            braid_.loose = 0;
            braid_.free_for = 0;
            braid_.held = 1000;
        } else {
            // (her head turned back along the street: the braid's root has come round with it, the braid swings
            // over her shoulder and lies down her front, outside her trunk's edge, until she looks ahead again)
            const bool over = act_w_[static_cast<std::size_t>(figure_act_look_back)] > 0.45f && bounds;
            if (over != (braid_front_ > 0.5f)) {
                braid_front_ = over ? 1.0f : 0.0f;
                braid_.loose = st::max_of(braid_.loose, 34);
            }
            const Bound* bound = nullptr;
            // (swinging over her shoulder it is heavy hair through the air: it comes round, it does not crack like a whip)
            if (s.grounded && ground_state_ == ground_stand && stand_steps_ > 60) {
                look.pace = 0.034f;
                if (braid_.loose > 0) {
                    look.drag = 0.92f;
                    look.weight = 1.3f;
                    look.topple = 0.8f;
                }
            }
            if (braid_front_ > 0.5f) {
                if (braid_.loose > 0) {
                    --braid_.loose;
                    if (braid_.loose == 0) braid_.held = 0;
                } else {
                    if (braid_.held < 1000) ++braid_.held;
                    front.most = st::lerp(0.0015f, 0.02f, st::smoothstep(0.0f, 50.0f, static_cast<float>(braid_.held)));
                    bound = &front;
                }
            } else {
                bound = which_side(braid_, 6, 44);
            }
            step_chain(braid_.p.data(), braid_.prev.data(), 6, anchor, braid_.drift, rest, look, bound != nullptr ? *bound : none, wake, wind,
                       floor_y, st::Vec2{-fdir * 11.0f * gust_h + 40.0f * whip, 3.0f * gust_h + 18.0f * std::fabs(whip)});
            braid_.z = st::lerp(braid_.z, a3.z - (braid_.loose > 0 ? 0.16f : 0.03f), 0.25f);
        }
    }
    // (body stage 1: the coat's tail and flaps below in proportion to her legs: pass O's links and radii on a shorter
    // figure reach past her knees and are combed by her shins at every step)
    const float cs = ms_.leg() == FigureMeasures{}.leg() ? 1.0f : ms_.leg_scale();
    // ---- the scarf's free end: light, from the back of her neck; it flutters in her wake ----
    {
        ChainLook look;
        look.link = 0.125f;
        look.drag = 0.952f;
        look.stiff = 0.6f;
        look.straight = 0.02f;
        look.hang = 0.012f;
        look.flutter = 30.0f;
        look.weight = 2.0f;
        look.carry = cs != 1.0f ? 0.7f : 0.5f;   // (body stage 1: her own measures: it goes with her neck a little more)
        look.follow = 0.05f;
        look.passes = 3;
        const st::Vec3 a3 = sk.neck - cf * 0.10f + cu * 0.02f;
        const st::Vec2 anchor = v2(a3);
        const st::Vec2 rest = st::normalized(st::Vec2{-0.30f * pf.x, -1.0f});
        if (!scarf_.ready || !chain_finite(scarf_.p.data(), 4)) {
            hang_chain(scarf_.p.data(), scarf_.prev.data(), 4, anchor, rest, look.link);
            scarf_.drift = st::Vec2{};
            scarf_.z = a3.z;
            scarf_.ready = true;
            scarf_.loose = 0;
            scarf_.free_for = 0;
            scarf_.held = 1000;
        } else {
            look.hang *= 1.0f - 0.85f * gust_h;   // (blown, it does not hang: it streams)
            const Bound* bound = which_side(scarf_, 4, 36);
            step_chain(scarf_.p.data(), scarf_.prev.data(), 4, anchor, scarf_.drift, rest, look, bound != nullptr ? *bound : none, wake * 1.7f, st::max_of(wind, 2.6f * gust_h),
                       floor_y, st::Vec2{-fdir * 30.0f * gust_h + 52.0f * whip, 10.0f * gust_h + 24.0f * std::fabs(whip)});
            scarf_.z = st::lerp(scarf_.z, a3.z - (scarf_.loose > 0 ? 0.17f : 0.05f), 0.25f);
        }
    }
    // ---- the coat's back tail: wool, soft in its links (the hem lags a take-off, slaps on a landing) ----
    {
        ChainLook look;
        look.link = 0.15f * cs;
        look.drag = 0.948f;
        look.stiff = 0.4f;
        look.straight = 0.035f;   // (wool: it swings in a curve, it never kinks like a limb)
        look.hang = 0.025f;
        look.flutter = 9.0f;
        look.weight = 2.2f;
        look.carry = 0.3f;
        look.follow = 0.07f;
        look.passes = 3;
        Bound legs;
        legs.dir = bounds ? -fdir : 0.0f;
        legs.most = 0.018f;
        for (std::size_t k = 0; k < 2; ++k) {
            legs.add(sk.hip[k], sk.knee[k], 0.085f * cs);
            legs.add(sk.knee[k], sk.ankle[k], 0.070f * cs);
        }
        legs.add(pelvis_back, pelvis_back - pu * (0.12f * cs), 0.0f);
        const st::Vec3 a3 = sk.pelvis + pu * (0.045f * cs) - pf * (0.135f * cs);
        const st::Vec2 anchor = v2(a3);
        const st::Vec2 rest = st::normalized(st::Vec2{-0.28f * pf.x, -1.0f});
        if (!tail_.ready || !chain_finite(tail_.p.data(), lab_coat_links + 1)) {
            hang_chain(tail_.p.data(), tail_.prev.data(), lab_coat_links + 1, anchor, rest, look.link);
            tail_drift_ = st::Vec2{};
            tail_.ready = true;
            tail_loose_ = 0;
            tail_held_ = 1000;
        } else {
            // a stop throws the skirt on past her legs (it swings round them, on the camera's side) and it falls back;
            // her legs take it again gently
            if (thrown) tail_loose_ = st::max_of(tail_loose_, 34);
            if (tail_loose_ > 0) {
                --tail_loose_;
                if (tail_loose_ == 0) tail_held_ = 0;
            } else if (tail_held_ < 1000) {
                ++tail_held_;
            }
            legs.most = st::lerp(0.0012f, 0.018f, st::smoothstep(0.0f, 60.0f, static_cast<float>(tail_held_)));
            look.hang *= 1.0f - 0.7f * gust_h;
            step_chain(tail_.p.data(), tail_.prev.data(), lab_coat_links + 1, anchor, tail_drift_, rest, look, tail_loose_ > 0 ? none : legs, wake * 0.8f,
                       st::max_of(wind, 2.4f * gust_h), floor_y, st::Vec2{-fdir * 9.0f * gust_h, 2.0f * gust_h});
        }
    }
    // ---- the coat's front flaps: one over each thigh, pushed by it ----
    for (std::int32_t i = 0; i < 2; ++i) {
        const std::size_t k = static_cast<std::size_t>(i);
        ChainLook look;
        look.link = 0.20f * cs;
        look.drag = 0.94f;
        look.stiff = 0.5f;
        look.straight = 0.0f;
        look.hang = 0.02f;
        look.flutter = 6.0f;
        look.weight = 1.6f;
        look.carry = 0.4f;
        look.follow = 0.09f;
        look.passes = 3;
        Bound thigh;
        thigh.dir = bounds ? fdir : 0.0f;
        thigh.most = 0.014f;   // (a thigh that is suddenly somewhere else, a settling foot landing, combs the flap over: it never flicks it)
        thigh.add(sk.hip[k] + pu * (0.06f * cs), sk.knee[k], 0.088f * cs);
        thigh.add(sk.knee[k], sk.ankle[k], 0.070f * cs);
        const float side = i == 0 ? 1.0f : -1.0f;
        const st::Vec3 a3 = sk.hip[k] + pf * (0.105f * cs) + pu * (0.075f * cs) + ps * (side * 0.02f);
        const st::Vec2 anchor = v2(a3);
        const st::Vec2 rest = st::normalized(st::Vec2{0.10f * pf.x, -1.0f});
        FigureChain& c = flap_[k];
        if (!c.ready || !chain_finite(c.p.data(), 3)) {
            hang_chain(c.p.data(), c.prev.data(), 3, anchor, rest, look.link);
            c.drift = st::Vec2{};
            c.z = a3.z;
            c.ready = true;
        } else {
            step_chain(c.p.data(), c.prev.data(), 3, anchor, c.drift, rest, look, thigh, wake + 2.0f * static_cast<float>(i), st::max_of(wind, 2.2f * gust_h), floor_y,
                       st::Vec2{-fdir * 5.0f * gust_h, 0.5f * gust_h});
            c.z = st::lerp(c.z, a3.z, 0.35f);
        }
    }
}

// -------------------------------------------------------------------------------------------------
// The shapes
// -------------------------------------------------------------------------------------------------
void LabFigure::emit_parts(const FigureFrame& f, const Situation& s) {
    using namespace figure_detail;
    const FigureSkeleton& sk = sk_;
    const float plane = s.root.z;
    const Basis pb{pelvis_b_[0], pelvis_b_[1], pelvis_b_[2]};
    const Basis wb{waist_b_[0], waist_b_[1], waist_b_[2]};
    const Basis cb{chest_b_[0], chest_b_[1], chest_b_[2]};
    const Basis hb{head_b_[0], head_b_[1], head_b_[2]};
    auto part = [&](std::int32_t id) -> LabPart& { return parts_[static_cast<std::size_t>(id)]; };
    auto limb_tint = [](float z, float z_other) { return z > z_other + 0.03f ? LabTint::BodyFar : LabTint::Body; };

    // 0 pelvis, 1 waist, 2 chest: the coat's body (three masses that slide over each other as the spine bends)
    {
        const st::Vec3 c = sk.pelvis + pb.u * 0.055f;
        put_bone(part(figure_part_pelvis), figure_part_pelvis, LabShape::Sphere, LabTint::Coat, c - pb.u * 0.125f, c + pb.u * 0.125f,
                 seen_width(pb, 0.26f, 0.34f), seen_depth(pb, 0.26f, 0.34f), 0.0f);
        const st::Vec3 w = sk.waist + wb.u * (ms_.waist_len * 0.5f);
        put_bone(part(figure_part_waist), figure_part_waist, LabShape::Sphere, LabTint::Coat, w - wb.u * 0.135f, w + wb.u * 0.135f,
                 seen_width(wb, 0.215f, 0.28f), seen_depth(wb, 0.215f, 0.28f), 0.0f);
        const st::Vec3 t = sk.chest + cb.u * (ms_.chest_len * 0.50f);
        // (the chest swells and sinks with her breath: seen, not only measured)
        const float swell = 1.0f + 0.085f * breath_now_;
        put_bone(part(figure_part_chest), figure_part_chest, LabShape::Sphere, LabTint::Coat, t - cb.u * (0.170f + 0.006f * breath_now_), t + cb.u * (0.170f + 0.006f * breath_now_),
                 seen_width(cb, 0.255f, 0.36f) * swell, seen_depth(cb, 0.255f, 0.36f) * swell, 0.0f);
    }
    // 3 nose, 4 head, 5 hair
    {
        // her nose: the one feature of her face. It is what shows where she looks (up to a lamp, back over her
        // shoulder, into a turn before her body has come round): a head that is a ball says nothing. (Her neck is
        // under the scarf's wrap and the head sits on it: it needs no part of its own.)
        const st::Vec3 nose = sk.head + hb.f * (head_r - 0.018f) - hb.u * 0.018f;
        put_bone(part(figure_part_nose), figure_part_nose, LabShape::Cylinder, LabTint::Body, nose, nose + hb.f * 0.062f - hb.u * 0.008f, 0.044f, 0.044f,
                 hb.f.z * 0.02f);
        put_bone(part(figure_part_head), figure_part_head, LabShape::Sphere, LabTint::Body, sk.head - hb.u * head_r, sk.head + hb.u * head_r, 2.0f * head_r,
                 2.0f * head_r, 0.0f);
        // the hair: a mass on the back and the crown of her head (her face shows in front of it)
        st::Vec3 hc = sk.head - hb.f * 0.056f + hb.u * 0.030f;
        // (seen from her side it lies over the skull's back half, seen from behind over all of it, however her
        // head nods and turns with her stride. Pass L2: a head that turns toward the camera shows more and more
        // face: the hair draws back to a crescent on the skull's far edge, and from about three quarters round it
        // is behind the face, a rim round her crown. Its place and its width change evenly through all of it: a
        // head that is coming round never reads as the back of a head, and it never blinks between dark and light)
        // (how far her face is round to the camera, her nod left out of it; `behind` runs evenly with the turn, so
        // the hair goes round the skull no faster than her head turns)
        const float level = std::sqrt(hb.f.x * hb.f.x + hb.f.z * hb.f.z) + 1.0e-6f;
        const float toward = st::clamp_of(-hb.f.z / level, 0.0f, 1.0f);
        const float behind = toward > 0.8f ? 1.0f - st::clamp01(std::fabs(hb.f.x) / level / 0.6f) : 0.0f;
        const float crescent_w = st::lerp(seen_width(hb, 0.150f, 0.220f), 0.07f, st::smoothstep(0.15f, 0.75f, toward));
        const float hair_w = st::lerp(crescent_w, 0.220f, behind);
        {
            // (its far edge stays on the skull's far edge)
            const float lies = 0.056f * std::fabs(hb.f.x);
            const float want = st::lerp(0.131f - 0.5f * crescent_w, lies, behind);
            hc.x += (hb.f.x > 0.0f ? -1.0f : 1.0f) * (want - lies) * st::smoothstep(0.0f, 0.15f, toward);
        }
        const float hair_z = st::lerp(-0.045f, sk.head.z - hc.z + 0.02f, st::smoothstep(0.72f, 0.82f, toward));
        put_bone(part(figure_part_hair), figure_part_hair, LabShape::Sphere, LabTint::Dark, hc - hb.u * 0.095f, hc + hb.u * 0.095f, hair_w, seen_depth(hb, 0.150f, 0.220f),
                 hair_z);
    }
    // 6..11 legs: thigh, shin, boot
    for (std::int32_t i = 0; i < 2; ++i) {
        const std::size_t k = static_cast<std::size_t>(i);
        const std::int32_t id = figure_part_leg + 3 * i;
        const st::Vec3 td = st::normalized(sk.knee[k] - sk.hip[k]);
        const st::Vec3 sd = st::normalized(sk.ankle[k] - sk.knee[k]);
        const LabTint tint = limb_tint(sk.hip[k].z, sk.hip[1 - k].z);
        put_bone(part(id), id, LabShape::Sphere, tint, sk.hip[k] - td * 0.05f, sk.knee[k] + td * 0.05f, 0.155f, 0.155f, 0.0f);
        put_bone(part(id + 1), id + 1, LabShape::Sphere, tint, sk.knee[k] - sd * 0.045f, sk.ankle[k] + sd * 0.03f, 0.118f, 0.118f, 0.0f);
        // the boot: a block whose lower edge is the sole
        const float pt = foot_pitch_[k];
        const float cyaw = std::cos(feet_[k].yaw);
        const float syaw = std::sin(feet_[k].yaw);
        const st::Vec3 toe3{cyaw * std::cos(pt), std::sin(pt), syaw * std::cos(pt)};
        const st::Vec3 up3{-cyaw * std::sin(pt), std::cos(pt), -syaw * std::sin(pt)};
        const st::Vec3 heel = sk.ankle[k] - toe3 * heel_back - up3 * ms_.ankle_h;
        st::Vec3 a = heel + up3 * 0.042f;
        st::Vec3 c = a + toe3 * (heel_back + toe_fwd);
        {
            // a boot turned toward the camera (or away) shows its breadth: the block is as long as the camera sees
            // the boot (its length along the lane and its breadth across it), about its own middle
            // (continuous through the moment it points straight at the camera: there the block is its least)
            const float seen = st::max_of(std::sqrt(toe3.x * toe3.x + toe3.y * toe3.y), 0.2f);
            const st::Vec3 along{toe3.x / seen, toe3.y / seen, 0.0f};
            const float more = 0.5f * 0.10f * std::fabs(syaw);
            a = a - along * more;
            c = c + along * more;
        }
        if (pt < 0.0f) {
            // up on the ball of her foot the toes bend: the block ends at the ball (it never stabs into the ground),
            // shorter by degrees as the heel rises
            const float whole = heel_back + toe_fwd;
            c = a + (c - a) * ((whole - (toe_fwd - ball_fwd) * st::smoothstep(0.0f, 25.0f * deg, -pt)) / whole);
        }
        put_bone(part(id + 2), id + 2, LabShape::Box, LabTint::Dark, a, c, 0.084f, 0.10f, -0.002f);
    }
    // 12..17 arms: upper arm, forearm, hand
    for (std::int32_t i = 0; i < 2; ++i) {
        const std::size_t k = static_cast<std::size_t>(i);
        const std::int32_t id = figure_part_arm + 3 * i;
        const st::Vec3 ud = st::normalized(sk.elbow[k] - sk.shoulder[k]);
        const st::Vec3 fd = st::normalized(sk.hand[k] - sk.elbow[k]);
        const float zb = sk.shoulder[k].z > plane ? 0.02f : -0.02f;
        const LabTint tint = limb_tint(sk.shoulder[k].z, sk.shoulder[1 - k].z);
        put_bone(part(id), id, LabShape::Sphere, tint, sk.shoulder[k] - ud * 0.035f, sk.elbow[k] + ud * 0.04f, 0.100f, 0.100f, zb);
        put_bone(part(id + 1), id + 1, LabShape::Sphere, tint, sk.elbow[k] - fd * 0.035f, sk.hand[k] + fd * 0.015f, 0.082f, 0.082f, zb);
        if (sk.on_pole[k]) {
            put_bone(part(id + 2), id + 2, LabShape::Sphere, tint, sk.hand[k] - fd * 0.045f, sk.hand[k] + fd * 0.045f, 0.080f, 0.080f, zb * 1.6f);
        } else {
            put_bone(part(id + 2), id + 2, LabShape::Sphere, tint, sk.hand[k] - fd * 0.01f, sk.hand[k] + fd * 0.085f, 0.074f, 0.074f, zb * 1.6f);
        }
    }
    // 18..23 the braid and its tie
    {
        const std::array<float, 5> wide = {0.078f, 0.072f, 0.064f, 0.055f, 0.046f};
        for (std::int32_t i = 0; i < 5; ++i) {
            const std::size_t k = static_cast<std::size_t>(i);
            const st::Vec2 a = braid_.p[k];
            const st::Vec2 c = braid_.p[k + 1];
            const st::Vec2 d = st::normalized(c - a);
            const std::int32_t id = figure_part_braid + i;
            put_bone(part(id), id, LabShape::Sphere, LabTint::Dark, st::Vec3{a.x - d.x * 0.014f, a.y - d.y * 0.014f, braid_.z},
                     st::Vec3{c.x + d.x * 0.014f, c.y + d.y * 0.014f, braid_.z}, wide[k], wide[k], 0.0f);
        }
        const st::Vec2 e = braid_.p[5];
        const st::Vec2 d = st::normalized(braid_.p[5] - braid_.p[4]);
        put_bone(part(figure_part_braid + 5), figure_part_braid + 5, LabShape::Sphere, LabTint::Scarf, st::Vec3{e.x - d.x * 0.01f, e.y - d.y * 0.01f, braid_.z},
                 st::Vec3{e.x + d.x * 0.045f, e.y + d.y * 0.045f, braid_.z}, 0.052f, 0.052f, -0.001f);
    }
    // 24..27 the scarf: the wrap at her neck, the free end
    {
        const st::Vec3 c = sk.neck + cb.u * 0.030f + cb.f * 0.005f;
        put_bone(part(figure_part_scarf), figure_part_scarf, LabShape::Sphere, LabTint::Scarf, c - cb.u * 0.058f, c + cb.u * 0.058f, seen_width(cb, 0.205f, 0.26f),
                 seen_depth(cb, 0.205f, 0.26f), -0.003f);
        const std::array<float, 3> wide = {0.055f, 0.050f, 0.042f};
        for (std::int32_t i = 0; i < 3; ++i) {
            const std::size_t k = static_cast<std::size_t>(i);
            const st::Vec2 a = scarf_.p[k];
            const st::Vec2 e = scarf_.p[k + 1];
            const std::int32_t id = figure_part_scarf + 1 + i;
            put_bone(part(id), id, LabShape::Box, LabTint::Scarf, st::Vec3{a.x, a.y, scarf_.z}, st::Vec3{e.x, e.y, scarf_.z}, wide[k], 0.09f, 0.0f);
        }
    }
    // 28..31 the coat's back tail, 32..35 its front flaps
    {
        const std::array<float, 4> wide = {0.125f, 0.118f, 0.106f, 0.090f};
        const float z = plane - 0.10f;
        for (std::int32_t i = 0; i < lab_coat_links; ++i) {
            const std::size_t k = static_cast<std::size_t>(i);
            const st::Vec2 a = tail_.p[k];
            const st::Vec2 e = tail_.p[k + 1];
            const std::int32_t id = figure_part_tail + i;
            put_bone(part(id), id, LabShape::Box, LabTint::Coat, st::Vec3{a.x, a.y, z}, st::Vec3{e.x, e.y, z}, wide[k], 0.28f, 0.0f);
        }
        for (std::int32_t j = 0; j < 2; ++j) {
            const FigureChain& c = flap_[static_cast<std::size_t>(j)];
            for (std::int32_t i = 0; i < 2; ++i) {
                const std::size_t k = static_cast<std::size_t>(i);
                const st::Vec2 a = c.p[k];
                const st::Vec2 e = c.p[k + 1];
                const std::int32_t id = figure_part_flap + 2 * j + i;
                put_bone(part(id), id, LabShape::Box, LabTint::Coat, st::Vec3{a.x, a.y, c.z - 0.07f}, st::Vec3{e.x, e.y, c.z - 0.07f}, i == 0 ? 0.105f : 0.090f,
                         0.14f, 0.0f);
            }
        }
    }
    // 36 the pole's first quarter, 37 its hood (the thumb flick of the cap tilts it), 38..39 its brass sleeves, 40..42
    // its other three quarters (pass O: a bowed pole is a chain of four short parts along its bow; a straight one is
    // four in one line)
    {
        const float zb = (sk.hand[1].z > plane ? 0.03f : -0.03f) + pole_far_;
        // (the pole as drawn: pass N's pop filter may have eased it off the solve's line)
        const st::Vec3 pdir = st::normalized(sk.pole_tip - sk.pole_foot);
        // pass M-2: the vault bends the pole (its bow toward where she is going) and the release whips it past
        // straight; pass O: a strike bows it under the push through the freeze and it snaps back past straight
        const float bend = f.pole_bend + bow_;
        st::Vec2 n{-pdir.y, pdir.x};
        if (n.x * s.facing < 0.0f) n = st::Vec2{-n.x, -n.y};
        const float along_len = st::length(sk.pole_tip - sk.pole_foot);
        auto on_bow = [&](float t) {
            const float b = bend * std::sin(pi * t);
            return sk.pole_foot + pdir * (along_len * t) + st::Vec3{n.x * b, n.y * b, 0.0f};
        };
        auto bow_dir = [&](float t) {
            const float db = bend * pi * std::cos(pi * t);
            return st::normalized(pdir * along_len + st::Vec3{n.x * db, n.y * db, 0.0f});
        };
        for (std::int32_t q = 0; q < 4; ++q) {
            const std::int32_t id = q == 0 ? figure_part_pole : figure_part_pole_bow + q - 1;
            put_bone(part(id), id, LabShape::Cylinder, LabTint::Pole, on_bow(0.25f * static_cast<float>(q)), on_bow(0.25f * static_cast<float>(q + 1)), 0.036f,
                     0.036f, zb);
        }
        const st::Vec3 tdir = bow_dir(1.0f);
        st::Vec3 hood = tdir;
        if (f.strike != nullptr && f.strike_numbers != nullptr && f.strike->cap_anim_left > 0) {
            const float k = static_cast<float>(f.strike->cap_anim_left) / static_cast<float>(st::max_of(f.strike_numbers->cap_steps, 1));
            const st::Vec2 r = st::rotate_deg(st::Vec2{tdir.x, tdir.y}, 70.0f * k);
            hood = st::Vec3{r.x, r.y, tdir.z};
        }
        put_bone(part(figure_part_pole + 1), figure_part_pole + 1, LabShape::Cylinder, LabTint::Brass, sk.pole_tip - tdir * 0.02f, sk.pole_tip + hood * 0.11f,
                 0.074f, 0.074f, zb + (zb > 0.0f ? 0.003f : -0.003f));
        for (std::int32_t i = 0; i < 2; ++i) {
            const float t = st::clamp01(0.6f * static_cast<float>(i + 1) / st::max_of(along_len, 0.1f));
            const st::Vec3 c = on_bow(t);
            const st::Vec3 d = bow_dir(t);
            const std::int32_t id = figure_part_pole + 2 + i;
            put_bone(part(id), id, LabShape::Cylinder, LabTint::Brass, c - d * 0.03f, c + d * 0.03f, 0.050f, 0.050f, zb + (zb > 0.0f ? 0.003f : -0.003f));
        }
    }
    part_count_ = figure_part_count;
}


// -------------------------------------------------------------------------------------------------
// Pass O: the strike as a move (the juries of pass N, all six: "the flash is there, but her body does not feel the
// hit"; the director: "her body in the hit is the jump's tuck with one arm solved to the lamp"). Offsets laid over
// the solve's pose did not make a strike, so the move layer AUTHORS her whole body, key by key, as poses of their
// own (FigureKin: every segment an angle in the picture's plane), blended angle by angle so that no limb shortens:
// - the snap (the press to the contact, 2 to 4 steps): the pole whips to the point over the top, along an arc, and
//   her body stretches after it (it lags the pole); no pose is held;
// - the contact: in the air one bow from the trailing foot to the pole's tip (the rear leg long behind and below,
//   the front knee up, the hips driven at the target, the striking arm straight, the free arm thrown back, the
//   head on the target); on the ground a lunge with the same line. Held through the freeze, but not dead
//   (hold_step: she and the pole shake, dying out by its last step; cloth and hair go on);
// - the aim's last steps: the tip stays on the point and her arms take the push;
// - the recoil: the pole rebounds off the iron, her trunk is thrown back from the point, her legs swing through;
// - the coil: if she is still high in the air, the recoil's last picture is her body coiled away from the next
//   point with the pole drawn back over her shoulder: the recoil of one hit is the wind-up of the next;
// - a plant's latch: the butt driven down on the iron, her body stacked over it, her knees tucked to spring;
// - the landing that ends a breath: the catch (one knee to the stone, the other foot planted, her back upright,
//   the pole's butt struck down beside her) and the rise along the pole; after one or two links a small catch.
// Drawn only (raw_sk_ never sees it); an aimed end stays exact; a planted foot stays where it is planted.
// -------------------------------------------------------------------------------------------------
namespace figure_detail {

float plane_ang(st::Vec3 v) {
    return std::atan2(v.y, v.x);
}

float plane_len(st::Vec3 v) {
    return std::sqrt(v.x * v.x + v.y * v.y);
}

st::Vec3 plane_seg(float a, float l, float dz) {
    return st::Vec3{std::cos(a) * l, std::sin(a) * l, dz};
}

// her local angle (0 her forward, pi/2 up, pi back) as an angle of the world's plane, and back
float world_ang(float local, float fx) {
    return fx >= 0.0f ? local : pi - local;
}

float local_of(float world, float fx) {
    return wrap_pi(fx >= 0.0f ? world : pi - world);
}

st::Vec2 local_dir(float local, float fx) {
    const float a = world_ang(local, fx);
    return st::Vec2{std::cos(a), std::sin(a)};
}

float ease_out3(float t) {
    const float u = 1.0f - st::clamp01(t);
    return 1.0f - u * u * u;
}

// Two bones in the picture's plane from a to the target; the middle joint on the side of `hint` (a direction).
void plane_ik(st::Vec2 a, st::Vec2 target, float l1, float l2, st::Vec2 hint, float& a1, float& a2) {
    st::Vec2 d = target - a;
    float dist = st::length(d);
    if (dist < 1.0e-4f || !std::isfinite(dist)) {
        d = st::Vec2{0.0f, -1.0f};
        dist = 1.0e-4f;
    }
    const float base = std::atan2(d.y, d.x);
    const float r = st::clamp_of(dist, std::fabs(l1 - l2) + 0.02f, (l1 + l2) * 0.999f);
    const float c = st::clamp_of((l1 * l1 + r * r - l2 * l2) / (2.0f * l1 * r), -1.0f, 1.0f);
    const float alpha = std::acos(c);
    const float side = (d.x * hint.y - d.y * hint.x) >= 0.0f ? 1.0f : -1.0f;
    a1 = base + side * alpha;
    const st::Vec2 mid{a.x + std::cos(a1) * l1, a.y + std::sin(a1) * l1};
    const st::Vec2 end{a.x + std::cos(base) * r, a.y + std::sin(base) * r};
    a2 = std::atan2(end.y - mid.y, end.x - mid.x);
}

void turn_z(st::Vec3& v, float d) {
    const float c = std::cos(d);
    const float s = std::sin(d);
    const float x = v.x;
    v.x = x * c - v.y * s;
    v.y = x * s + v.y * c;
}

FigureKin kin_of(const FigureSkeleton& k, st::Vec3 neck_top, const std::array<float, 2>& pitch, st::Vec2 feet) {
    FigureKin q;
    q.pelvis = k.pelvis - st::Vec3{feet.x, feet.y, 0.0f};
    auto put = [&](std::size_t i, st::Vec3 a, st::Vec3 b) {
        const st::Vec3 d = b - a;
        q.ang[i] = plane_ang(d);
        q.len[i] = plane_len(d);
        q.dz[i] = d.z;
    };
    put(0, k.pelvis, k.waist);
    put(1, k.waist, k.chest);
    put(2, k.chest, k.neck);
    put(3, k.neck, neck_top);
    put(4, neck_top, k.head);
    for (std::size_t j = 0; j < 2; ++j) {
        put(5 + 2 * j, k.hip[j], k.knee[j]);
        put(6 + 2 * j, k.knee[j], k.ankle[j]);
        put(9 + 2 * j, k.shoulder[j], k.elbow[j]);
        put(10 + 2 * j, k.elbow[j], k.hand[j]);
        const st::Vec3 h = k.hip[j] - k.pelvis;
        q.hip_ang[j] = wrap_pi(plane_ang(h) - q.ang[0]);
        q.hip_len[j] = plane_len(h);
        q.hip_dz[j] = h.z;
        const st::Vec3 sh = k.shoulder[j] - k.neck;
        q.sh_ang[j] = wrap_pi(plane_ang(sh) - q.ang[2]);
        q.sh_len[j] = plane_len(sh);
        q.sh_dz[j] = sh.z;
        q.toe_off[j] = k.toe[j] - k.ankle[j];
        q.pitch[j] = pitch[j];
        q.on_pole[j] = k.on_pole[j];
    }
    const st::Vec3 d = k.pole_tip - k.pole_foot;
    const float l = st::length(d);
    const st::Vec3 dir = l > 1.0e-4f ? d * (1.0f / l) : st::Vec3{0.0f, 1.0f, 0.0f};
    q.pole_ang = plane_ang(dir);
    q.pole_tilt = dir.z;
    q.pole_grip = st::dot(k.hand[1] - k.pole_foot, dir);
    q.pole_off = k.hand[1] - (k.pole_foot + dir * q.pole_grip);
    return q;
}

st::Vec3 pole_dir_of(const FigureKin& q) {
    const float c = std::sqrt(st::max_of(1.0f - q.pole_tilt * q.pole_tilt, 0.0f));
    return st::Vec3{std::cos(q.pole_ang) * c, std::sin(q.pole_ang) * c, q.pole_tilt};
}

void kin_build(const FigureKin& q, st::Vec2 feet, const FigureMeasures& m, FigureSkeleton& k, st::Vec3& neck_top) {
    // (a blend of two poses mixes each segment's length in the plane and its depth apart: every bone is put back to
    // its own length here, so that no limb ever stretches or shrinks)
    const std::array<float, figure_kin_segs> bone = {m.pelvis_up, m.waist_len, m.chest_len, m.neck_len, head_up, m.thigh_len, m.shin_len, m.thigh_len, m.shin_len,
                                                         m.upper_arm_len, m.forearm_len, m.upper_arm_len, m.forearm_len};
    auto seg = [&](std::size_t i) {
        st::Vec3 v = plane_seg(q.ang[i], q.len[i], q.dz[i]);
        const float l = st::length(v);
        if (i >= 5 && l > 1.0e-5f) v = v * (bone[i] / l);   // (the limbs; the spine keeps the solve's own lengths)
        return v;
    };
    k.pelvis = st::Vec3{feet.x, feet.y, 0.0f} + q.pelvis;
    k.waist = k.pelvis + seg(0);
    k.chest = k.waist + seg(1);
    k.neck = k.chest + seg(2);
    neck_top = k.neck + seg(3);
    k.head = neck_top + seg(4);
    for (std::size_t j = 0; j < 2; ++j) {
        k.hip[j] = k.pelvis + plane_seg(q.ang[0] + q.hip_ang[j], q.hip_len[j], q.hip_dz[j]);
        k.knee[j] = k.hip[j] + seg(5 + 2 * j);
        k.ankle[j] = k.knee[j] + seg(6 + 2 * j);
        k.toe[j] = k.ankle[j] + q.toe_off[j];
        k.shoulder[j] = k.neck + plane_seg(q.ang[2] + q.sh_ang[j], q.sh_len[j], q.sh_dz[j]);
        k.elbow[j] = k.shoulder[j] + seg(9 + 2 * j);
        k.hand[j] = k.elbow[j] + seg(10 + 2 * j);
        k.on_pole[j] = q.on_pole[j];
    }
    const st::Vec3 dir = pole_dir_of(q);
    k.pole_foot = k.hand[1] - q.pole_off - dir * q.pole_grip;
    k.pole_tip = k.pole_foot + dir * pole_len;
    k.grip[1] = k.pole_foot + dir * q.pole_grip;
    k.grip[0] = k.pole_foot + dir * st::clamp_of(st::dot(k.hand[0] - k.pole_foot, dir), 0.0f, pole_len);
}

FigureKin kin_blend(const FigureKin& a, const FigureKin& b, float w) {
    if (w <= 0.0f) return a;
    if (w >= 1.0f) return b;
    FigureKin q = a;
    q.pelvis = st::lerp(a.pelvis, b.pelvis, w);
    // (a turn of nearly half a circle goes one way, counter-clockwise: a blend toward a limb pointing the other way must
    // never flip its way from one step to the next)
    auto turn = [](float from, float to) {
        const float d = wrap_pi(to - from);
        return std::fabs(d) > 2.9f ? std::fabs(d) : d;
    };
    for (std::size_t i = 0; i < static_cast<std::size_t>(figure_kin_segs); ++i) {
        q.ang[i] = a.ang[i] + turn(a.ang[i], b.ang[i]) * w;
        q.len[i] = st::lerp(a.len[i], b.len[i], w);
        q.dz[i] = st::lerp(a.dz[i], b.dz[i], w);
    }
    for (std::size_t j = 0; j < 2; ++j) {
        q.hip_ang[j] = a.hip_ang[j] + wrap_pi(b.hip_ang[j] - a.hip_ang[j]) * w;
        q.hip_len[j] = st::lerp(a.hip_len[j], b.hip_len[j], w);
        q.hip_dz[j] = st::lerp(a.hip_dz[j], b.hip_dz[j], w);
        q.sh_ang[j] = a.sh_ang[j] + wrap_pi(b.sh_ang[j] - a.sh_ang[j]) * w;
        q.sh_len[j] = st::lerp(a.sh_len[j], b.sh_len[j], w);
        q.sh_dz[j] = st::lerp(a.sh_dz[j], b.sh_dz[j], w);
        q.toe_off[j] = st::lerp(a.toe_off[j], b.toe_off[j], w);
        q.pitch[j] = a.pitch[j] + wrap_pi(b.pitch[j] - a.pitch[j]) * w;
        q.on_pole[j] = w < 0.5f ? a.on_pole[j] : b.on_pole[j];
    }
    q.pole_ang = a.pole_ang + wrap_pi(b.pole_ang - a.pole_ang) * w;
    q.pole_tilt = st::lerp(a.pole_tilt, b.pole_tilt, w);
    q.pole_grip = st::lerp(a.pole_grip, b.pole_grip, w);
    q.pole_off = st::lerp(a.pole_off, b.pole_off, w);
    return q;
}

// An authored pose: the solve's (for its depths and its side-to-side places), with angles set in her own frame.
struct KinAuthor {
    FigureKin q;
    float fx = 1.0f;
    st::Vec2 feet;
    FigureMeasures m;             // body stage 1: the figure's measures (the lab's own, set by the author's maker)
    void spine(float l0, float l1, float l2, float l3, float l4) {
        const std::array<float, 5> l = {l0, l1, l2, l3, l4};
        const std::array<float, 5> spine_lens = {m.pelvis_up, m.waist_len, m.chest_len, m.neck_len, head_up};
        for (std::size_t i = 0; i < 5; ++i) seg(i, l[i], spine_lens[i]);
    }
    void seg(std::size_t i, float local_deg, float full) {
        q.ang[i] = world_ang(local_deg * deg, fx);
        q.len[i] = std::sqrt(st::max_of(full * full - q.dz[i] * q.dz[i], 1.0e-4f));
    }
    void leg(std::size_t j, float thigh_deg, float shin_deg, float pitch_deg) {
        seg(5 + 2 * j, thigh_deg, m.thigh_len);
        seg(6 + 2 * j, shin_deg, m.shin_len);
        q.pitch[j] = wrap_pi(pitch_deg * deg);
    }
    void arm(std::size_t j, float upper_deg, float fore_deg) {
        seg(9 + 2 * j, upper_deg, m.upper_arm_len);
        seg(10 + 2 * j, fore_deg, m.forearm_len);
    }
    FigureSkeleton build() const {
        FigureSkeleton k;
        st::Vec3 nt;
        kin_build(q, feet, m, k, nt);
        return k;
    }
    // her hand j to a point of the plane, the elbow to the side of `hint_local` (a direction in her frame)
    void reach(std::size_t j, st::Vec2 to, st::Vec2 hint_local) {
        const FigureSkeleton k = build();
        const float l1 = std::sqrt(st::max_of(m.upper_arm_len * m.upper_arm_len - q.dz[9 + 2 * j] * q.dz[9 + 2 * j], 1.0e-4f));
        const float l2 = std::sqrt(st::max_of(m.forearm_len * m.forearm_len - q.dz[10 + 2 * j] * q.dz[10 + 2 * j], 1.0e-4f));
        float a1 = 0.0f;
        float a2 = 0.0f;
        plane_ik(st::Vec2{k.shoulder[j].x, k.shoulder[j].y}, to, l1, l2, st::Vec2{hint_local.x * fx, hint_local.y}, a1, a2);
        q.ang[9 + 2 * j] = a1;
        q.len[9 + 2 * j] = l1;
        q.ang[10 + 2 * j] = a2;
        q.len[10 + 2 * j] = l2;
    }
    // her foot j's ankle to a point, the knee to the side of `hint_local`
    void step_to(std::size_t j, st::Vec2 to, st::Vec2 hint_local) {
        const FigureSkeleton k = build();
        const float l1 = std::sqrt(st::max_of(m.thigh_len * m.thigh_len - q.dz[5 + 2 * j] * q.dz[5 + 2 * j], 1.0e-4f));
        const float l2 = std::sqrt(st::max_of(m.shin_len * m.shin_len - q.dz[6 + 2 * j] * q.dz[6 + 2 * j], 1.0e-4f));
        float a1 = 0.0f;
        float a2 = 0.0f;
        plane_ik(st::Vec2{k.hip[j].x, k.hip[j].y}, to, l1, l2, st::Vec2{hint_local.x * fx, hint_local.y}, a1, a2);
        q.ang[5 + 2 * j] = a1;
        q.len[5 + 2 * j] = l1;
        q.ang[6 + 2 * j] = a2;
        q.len[6 + 2 * j] = l2;
    }
    // the pole through her right hand, its tip (or with `butt` its butt) at a point
    void pole_through(st::Vec2 at, bool butt) {
        const FigureSkeleton k = build();
        const st::Vec2 h{k.hand[1].x, k.hand[1].y};
        st::Vec2 d = butt ? h - at : at - h;
        if (st::length(d) < 1.0e-3f) d = st::Vec2{fx, 0.0f};
        q.pole_ang = std::atan2(d.y, d.x);
        q.pole_tilt = 0.0f;
        q.pole_grip = butt ? st::length(h - at) : pole_len - st::length(at - h);
        q.pole_off = st::Vec3{0.0f, 0.0f, q.pole_off.z};
    }
    void pole_at(float local_deg, float grip) {
        q.pole_ang = world_ang(local_deg * deg, fx);
        q.pole_tilt = 0.0f;
        q.pole_grip = grip;
        q.pole_off = st::Vec3{0.0f, 0.0f, q.pole_off.z};
    }
    float local_to(st::Vec3 from, st::Vec2 at) const {
        return std::atan2(at.y - from.y, fx * (at.x - from.x)) / deg;
    }
};

}  // namespace figure_detail

FigureKin LabFigure::kin_now(st::Vec2 feet) const {
    return figure_detail::kin_of(sk_, neck_top_, foot_pitch_, feet);
}

void LabFigure::put_kin(const FigureKin& q, st::Vec2 feet) {
    using namespace figure_detail;
    const FigureKin was = kin_now(feet);
    FigureSkeleton k = sk_;
    kin_build(q, feet, ms_, k, neck_top_);
    k.spine_bend = sk_.spine_bend;
    sk_ = k;
    foot_pitch_ = q.pitch;
    for (std::size_t i = 0; i < 3; ++i) {
        turn_z(pelvis_b_[i], wrap_pi(q.ang[0] - was.ang[0]));
        turn_z(waist_b_[i], wrap_pi(q.ang[1] - was.ang[1]));
        turn_z(chest_b_[i], wrap_pi(q.ang[2] - was.ang[2]));
        turn_z(head_b_[i], wrap_pi(q.ang[4] - was.ang[4]));
    }
}

void LabFigure::watch_joints(std::array<st::Vec3, figure_watch>& out) const {
    const FigureSkeleton& k = sk_;
    out = {k.pelvis, k.waist, k.chest, k.neck, k.head, k.hip[0], k.hip[1], k.knee[0], k.knee[1], k.ankle[0], k.ankle[1], k.shoulder[0], k.shoulder[1],
           k.elbow[0], k.elbow[1], k.hand[0], k.hand[1]};
}

void LabFigure::begin_move(std::int32_t phase, std::int32_t len) {
    mv_from_ = mv_last_;
    mv_phase_ = phase;
    mv_age_ = 0;
    mv_len_ = st::max_of(len, 1);
}

void LabFigure::apply_move(const FigureFrame& f, const Situation& s) {
    using namespace figure_detail;
    if (!f.hit_answer || f.body == nullptr) {
        mv_phase_ = figure_move_none;
        mv_have_ = false;
        bow_ = 0.0f;
        bow_v_ = 0.0f;
        return;
    }
    const st::BodyMotion& b = *f.body;
    const st::Vec2 feet = b.pos;
    const FigureKin solve = kin_now(feet);
    const FigureSkeleton solve_sk = sk_;
    for (std::size_t j = 0; j < 2; ++j) pin_[j] = s.grounded ? st::min_of(1.0f, pin_[j] + 0.34f) : 0.0f;
    if (mv_phase_ == figure_move_none && s.grounded) pin_ = {1.0f, 1.0f};
    if (!mv_have_ || s.void_cut) {
        mv_last_ = solve;
        mv_have_ = true;
        mv_phase_ = figure_move_none;
    }
    const st::StrikeState* ss = f.strike;
    const st::FeelStrike* sn = f.strike_numbers;
    const std::int32_t k = ss != nullptr ? ss->phase_steps : 0;
    const bool sweep = ss != nullptr && ss->phase == st::StrikePhase::Sweep;
    const bool plant = ss != nullptr && ss->phase == st::StrikePhase::Plant;
    const bool vault = ss != nullptr && ss->phase == st::StrikePhase::Vault;
    const std::int32_t su = sn != nullptr ? st::max_of(sn->sweep_startup_steps, 1) : 3;
    const std::int32_t ac = sn != nullptr ? st::max_of(sn->sweep_active_steps, 1) : 8;
    ++mv_age_;
    // the strike's bow (pass O round 2): loaded through the contact, a spring out of it that snaps back past straight
    if (mv_phase_ == figure_move_contact) {
        bow_ = st::max_of(bow_, 0.05f + 0.07f * press_);
        bow_v_ = 0.0f;
    } else {
        const float wb = 46.0f;
        bow_v_ += (-wb * wb * bow_ - 2.0f * 0.24f * wb * bow_v_) * st::body_step_dt;
        bow_ += bow_v_ * st::body_step_dt;
        if (std::fabs(bow_) < 1.0e-4f && std::fabs(bow_v_) < 1.0e-3f) {
            bow_ = 0.0f;
            bow_v_ = 0.0f;
        }
    }
    auto point_of = [&](std::int32_t i, st::Vec2& at, std::int32_t& kind) {
        if (f.world == nullptr || i < 0 || static_cast<std::size_t>(i) >= f.world->points.size()) return false;
        const st::StrikePoint& p = f.world->points[static_cast<std::size_t>(i)];
        at = p.at;
        kind = p.kind == st::StrikeKind::Port ? 0 : (p.kind == st::StrikeKind::Bell ? 1 : (p.kind == st::StrikeKind::Sign ? 2 : 3));
        return true;
    };
    const float ground_s = s.air ? seconds_to_ground(f.collision, b.pos, b.vel, f.tuning->p.fall_gravity, 1.0f) : 0.0f;
    const bool her = ms_.leg() != FigureMeasures{}.leg();   // body stage 1: a figure of her own measures (the default stays as it was)
    const float rise_len = her ? 16.0f : 44.0f;              // the whole catch's rise, in steps

    // ---- the phase ----
    if (vault) {
        // pass O round 2 (item 5): the vault's plant and pivot are her own poses
        if (mv_phase_ != figure_move_vault) {
            begin_move(figure_move_vault, 9);
            mv_fx_ = s.facing;
        }
    } else {
        if (mv_phase_ == figure_move_vault) begin_move(figure_move_out, 12);
        if (sweep && k == 1) {
            begin_move(figure_move_snap, 1);
            mv_fx_ = ss->sweep_facing < 0 ? -1.0f : 1.0f;
            mv_pole_from_ = local_of(mv_last_.pole_ang, mv_fx_);
            mv_snap_ = su + 1;
            mv_point_ = -1;
            mv_kind_ = 4;
        }
        if (sweep && mv_phase_ == figure_move_snap && contact_k_ > 0 && k >= contact_k_) {
            const st::Vec2 expected = mv_at_;
            begin_move(figure_move_contact, 1);
            press_ = 0.0f;
            press_have_ = false;
            bow_ = 0.05f;   // the pole takes the blow on the contact step: it bows under the push
            bow_v_ = 0.0f;
            mv_point_ = ss->last_choice.point;
            if (!point_of(mv_point_, mv_at_, mv_kind_)) mv_kind_ = 4;
            mv_retarget_ = st::length(mv_at_ - expected) > 0.25f;   // (it met another point than the one it swung at)
        } else if (mv_phase_ == figure_move_snap && (!sweep || (contact_k_ == 0 && k > su + ac))) {
            begin_move(figure_move_recoil, 6);   // a whiff: its follow-through
        }
        if (mv_phase_ == figure_move_contact && (!sweep || k > contact_k_ + 3)) begin_move(figure_move_recoil, 6);
        if (plant && ss->latched >= 0 && mv_phase_ != figure_move_latch) {
            begin_move(figure_move_latch, 2);
            mv_point_ = ss->latched;
            mv_fx_ = s.facing;
            if (!point_of(mv_point_, mv_at_, mv_kind_)) mv_kind_ = 4;
        }
        if (mv_phase_ == figure_move_latch && !(plant && ss->latched >= 0)) begin_move(figure_move_out, 10);
        // (the coil while she is held up in the air, in a breath's hang or high: the recoil's end is the next wind-up;
        // once she really falls, her legs reach for the ground and the pole comes to the carry: the solve's own)
        float under = b.pos.y - 5.0f;
        const float above = floor_below(f.collision, b.pos.x, b.pos.y + 0.02f, under) ? b.pos.y - under : 5.0f;
        const bool held_up = s.air && ((b.vel.y > -1.6f && ground_s > 0.30f) || (f.breath_links >= 1 && above > 0.20f && b.vel.y > -3.2f));
        if (mv_phase_ == figure_move_recoil && mv_age_ >= 9) {
            if (held_up) {
                begin_move(figure_move_coil, 8);
            } else {
                begin_move(figure_move_out, 12);
            }
        }
        if (mv_phase_ == figure_move_coil && (!s.air || b.vel.y < -5.0f || ground_s < 0.13f)) begin_move(figure_move_out, 10);
        if (s.landed && f.breath_links >= 1 && s.grounded && mv_phase_ != figure_move_latch) {
            begin_move(figure_move_catch, 4);
            mv_fx_ = s.facing;
            land_size_ = f.breath_links >= 3 ? 2 : 1;
            land_ground_ = b.pos.y;
            land_front_ = (sk_.ankle[0].x - sk_.ankle[1].x) * mv_fx_ >= 0.0f ? 0 : 1;
            const st::Vec3 fa = sk_.ankle[static_cast<std::size_t>(land_front_)];
            const float px = fa.x - mv_fx_ * 0.44f;
            land_knee_ = st::Vec3{px - mv_fx_ * 0.04f, land_ground_ + 0.07f, 0.0f};
            land_rear_ = st::Vec3{land_knee_.x - mv_fx_ * 0.40f, land_ground_ + 0.10f, 0.0f};
            land_butt_ = st::Vec3{(land_size_ == 2 ? fa.x + mv_fx_ * 0.18f : b.pos.x + mv_fx_ * 0.32f), land_ground_, 0.0f};
            if (her) {
                // (body stage 1, round 2, a figure of her own measures: the catch in her metres. Her rear knee goes to
                // the stone a thigh's length under her kneeling hips, her shin lies back along the stone from it, her
                // toes curled under: the knee is ON the stone from the first steps, not a long lunge that kneels late)
                const float ls = ms_.leg_scale();
                const float kx = fa.x - mv_fx_ * 0.50f * ls;
                land_knee_ = st::Vec3{kx, land_ground_ + 0.055f, 0.0f};
                const float drop = ms_.ankle_h * 0.80f - 0.055f;
                land_rear_ = st::Vec3{kx - mv_fx_ * std::sqrt(st::max_of(ms_.shin_len * ms_.shin_len - drop * drop, 0.01f)), land_ground_ + ms_.ankle_h * 0.80f, 0.0f};
                land_butt_ = st::Vec3{(land_size_ == 2 ? fa.x + mv_fx_ * 0.22f * ls : b.pos.x + mv_fx_ * 0.32f * ls), land_ground_, 0.0f};
            }
        }
        const bool moving = std::fabs(f.move) > 0.05f || !s.grounded;
        // (round 2, the jury: "she barely crouches before she is upright and strolling again": the catch is held for a
        // beat, and when she walks off before the rise is done she goes on rising as she walks, over a third of a second)
        // (her measures, round 2's jury: "a deep crouch held for a beat, then she rises": the catch is held longer and
        // the rise is quicker, done as she walks off)
        if ((mv_phase_ == figure_move_catch || mv_phase_ == figure_move_rise) && moving) begin_move(figure_move_out, land_size_ == 2 ? 30 : 12);
        if (mv_phase_ == figure_move_catch && mv_age_ >= (land_size_ == 2 ? (her ? 22 : 15) : 8)) begin_move(figure_move_rise, 1);
        if (mv_phase_ == figure_move_rise && static_cast<float>(mv_age_) >= (land_size_ == 2 ? rise_len : 30.0f)) begin_move(figure_move_out, 18);
    }
    if (mv_phase_ == figure_move_out && mv_age_ >= mv_len_ && (mv_done_ || mv_age_ > mv_len_ + 60)) mv_phase_ = figure_move_none;
    if (mv_phase_ == figure_move_none) {
        mv_last_ = solve;
        std::array<st::Vec3, figure_watch> now = {};
        watch_joints(now);
        for (std::size_t i = 0; i < static_cast<std::size_t>(figure_watch); ++i) {
            watch_d_[i] = watch_have_ ? st::length(now[i] - watch_[i]) : 0.0f;
            watch_[i] = now[i];
        }
        watch_have_ = true;
        return;
    }

    // ---- the keys ----
    KinAuthor A;
    A.m = ms_;
    A.q = solve;
    A.fx = mv_fx_;
    A.feet = feet;
    const float fx = mv_fx_;
    // (the keys stand on the rule's body, her feet, not on the solve's pose of the moment: in the air her hips are
    // 0.86 m over her feet in every key, so that nothing the solve does under them makes a key jump)
    const float hip_h = s.air ? 0.86f : solve.pelvis.y;
    const st::Vec3 p0{feet.x + solve.pelvis.x * (s.air ? 0.0f : 1.0f), feet.y + hip_h, sk_.pelvis.z};
    auto hips_by = [&](st::Vec2 d) {
        A.q.pelvis = st::Vec3{(s.air ? 0.0f : solve.pelvis.x) + d.x, hip_h + d.y, solve.pelvis.z};
    };
    // the contact (push 0 .. 1: the aim's last steps, her arms taking the push)
    // (press 0 .. 1, pass O round 2: through the freeze she presses on into the blow: her hips driven 9 cm further at
    // the point and a little down, her trunk over them, her striking arm folding, her front knee up, her free arm flung
    // further back: the freeze is the blow going in, not a held picture)
    auto contact_key = [&](st::Vec2 at, float push, float press) {
        A.q = solve;
        const float beta = st::clamp_of(A.local_to(p0, at), -50.0f, 80.0f);
        const st::Vec2 toward = local_dir(beta * deg, fx);
        // (round 2: a point close in front of her chest (post 3's port from above, step 1206) cannot take the bow: her
        // body would lie on the lamp. There she rears back from it and jabs: her hips 0.2 m off the point, her trunk
        // upright and back, the pole short in her hands)
        const float close = s.air ? st::smoothstep(0.95f, 0.55f, st::length(at - st::Vec2{p0.x, p0.y})) : 0.0f;
        const float pr = press * (1.0f - close);
        if (s.air) {
            hips_by(toward * (st::lerp(0.15f, -0.20f, close) + 0.09f * pr - 0.08f * push) + st::Vec2{0.0f, -0.03f * pr});
        } else {
            hips_by(st::Vec2{0.0f, 0.0f});   // (on the ground the lunge is her trunk over her planted legs: her hips stay)
        }
        // (the trunk carries on the rear leg's line toward the point: one bow, a little open at the chest)
        const float s0_far = (s.air ? st::clamp_of(beta - 4.0f, 34.0f, 96.0f) : st::clamp_of(beta + 20.0f, 55.0f, 100.0f)) - 7.0f * pr;
        const float s0 = st::lerp(s0_far, st::max_of(s0_far + 40.0f, 100.0f), close);
        A.spine(s0, s0 + 8.0f, s0 + 16.0f, s0 + 20.0f, s0 + 20.0f);
        if (!s.air) {
            A.q.ang[0] = solve.ang[0];
            A.q.len[0] = solve.len[0];
        }
        {
            const FigureSkeleton t = A.build();
            const float gaze = A.local_to(t.head, at);
            const float hd = st::clamp_of(gaze + 90.0f - 8.0f * pr, 55.0f, 150.0f);
            A.seg(3, 0.5f * (s0 + 16.0f + hd), ms_.neck_len);
            A.seg(4, hd, head_up);
        }
        if (s.air) {
            const float rear = st::clamp_of(beta + 194.0f, 205.0f, 262.0f);
            A.leg(1, rear, rear - 12.0f, rear - 30.0f);
            const float front = st::clamp_of(beta - 30.0f, -25.0f, 25.0f) + 20.0f * pr;
            A.leg(0, front, front - 105.0f - 15.0f * pr, -55.0f);
        }
        A.arm(0, 168.0f + 16.0f * pr, 152.0f + 26.0f * pr);
        A.q.on_pole[0] = false;
        A.q.on_pole[1] = true;
        const FigureSkeleton t = A.build();
        const st::Vec2 sh{t.shoulder[1].x, t.shoulder[1].y};
        const st::Vec2 d = at - sh;
        const float dist = st::length(d);
        const float r = st::clamp_of(dist - 0.12f, 0.20f, 0.515f) - 0.13f * push - 0.09f * pr;
        // (the hand a little under the line to the point: the pole is steeper than her arm and its butt passes under
        // her arm, clear of her body's line, so that both read)
        const float a = std::atan2(d.y, d.x) - fx * 24.0f * deg;
        if (s.air) {
            A.reach(1, sh + st::Vec2{std::cos(a), std::sin(a)} * r, st::Vec2{0.6f, -0.8f});
            A.pole_through(at, false);
        }
        // (on the ground her striking arm and the pole are the solve's own thrust, aimed exactly: the lunge is the rest
        // of her, her trunk over her planted legs and her free arm thrown back)
        return A.q;
    };
    auto recoil_key = [&](st::Vec2 at) {
        A.q = solve;
        const float beta = st::clamp_of(A.local_to(p0, at), -50.0f, 80.0f);
        const float scale = mv_kind_ == 3 ? 0.6f : (mv_kind_ == 2 ? 0.85f : 1.0f);
        hips_by(s.air ? local_dir((beta + 180.0f) * deg, fx) * (0.16f * scale) + st::Vec2{0.0f, 0.04f} : st::Vec2{0.0f, 0.0f});
        const float s0 = st::clamp_of(beta + 8.0f, 38.0f, 100.0f) + 30.0f * scale;
        A.spine(s0, s0 + 18.0f * scale, s0 + 32.0f * scale, s0 + 40.0f * scale, s0 + 48.0f * scale);
        if (!s.air) {
            // (on the ground her pelvis stays on her planted legs: the trunk takes the throw above it)
            A.q.ang[0] = solve.ang[0];
            A.q.len[0] = solve.len[0];
        }
        if (s.air) {
            A.leg(1, -50.0f, -85.0f, -40.0f);
            A.leg(0, 235.0f, 215.0f, 200.0f);
        }
        A.arm(0, 70.0f, 40.0f);
        A.q.on_pole[0] = false;
        A.q.on_pole[1] = true;
        const FigureSkeleton t = A.build();
        const st::Vec2 sh{t.shoulder[1].x, t.shoulder[1].y};
        const float to = A.local_to(t.shoulder[1], at);
        A.reach(1, sh + local_dir((to + 25.0f) * deg, fx) * 0.36f, st::Vec2{0.0f, -1.0f});
        A.pole_at(st::clamp_of(to, -40.0f, 80.0f) + 48.0f, 0.75f);
        return A.q;
    };
    auto coil_key = [&](st::Vec2 next) {
        A.q = solve;
        const float bn = st::clamp_of(A.local_to(p0, next), -40.0f, 70.0f);
        hips_by(local_dir((bn + 180.0f) * deg, fx) * 0.06f);
        A.spine(102.0f, 112.0f, 120.0f, 112.0f, 100.0f);
        {
            const FigureSkeleton t = A.build();
            const float hd = st::clamp_of(A.local_to(t.head, next) + 90.0f, 60.0f, 140.0f);
            A.seg(3, 0.5f * (120.0f + hd), ms_.neck_len);
            A.seg(4, hd, head_up);
        }
        if (s.air) {
            if (her) {
                // (her measures, round 2's jury: "legs bunched up and lost under the coat": both thighs forward and
                // both shins folded back is a seat under a long coat. Hers: the near knee drawn up before her, its
                // shin under it; the far leg long below and behind her, its knee soft: a body gathered to spring)
                A.leg(0, 18.0f, -95.0f, -50.0f);
                A.leg(1, -112.0f, -132.0f, -70.0f);
            } else {
                A.leg(0, 10.0f, -115.0f, -60.0f);
                A.leg(1, -25.0f, -145.0f, -60.0f);
            }
        }
        const FigureSkeleton t = A.build();
        const float to_next = A.local_to(t.shoulder[0], next);
        A.arm(0, to_next - 4.0f, to_next + 2.0f);
        A.q.on_pole[0] = false;
        A.q.on_pole[1] = true;
        A.reach(1, st::Vec2{t.shoulder[1].x, t.shoulder[1].y} + local_dir(150.0f * deg, fx) * 0.47f, st::Vec2{0.3f, -1.0f});
        A.pole_at(145.0f, 1.05f);
        return A.q;
    };
    auto latch_key = [&](st::Vec2 iron) {
        A.q = solve;
        hips_by(st::Vec2{0.0f, 0.0f});
        A.spine(96.0f, 92.0f, 84.0f, 78.0f, 75.0f);
        A.leg(0, -20.0f, -135.0f, -45.0f);
        A.leg(1, -40.0f, -150.0f, -45.0f);
        const FigureSkeleton t = A.build();
        const st::Vec2 top = st::Vec2{t.chest.x + fx * 0.10f, t.chest.y + 0.45f};
        st::Vec2 dir = st::normalized(top - iron);
        if (st::length(dir) < 0.5f) dir = st::Vec2{0.0f, 1.0f};
        const st::Vec2 sh1{t.shoulder[1].x, t.shoulder[1].y};
        const float g1 = st::clamp_of(st::dot(sh1 - iron, dir) - 0.12f, 0.45f, 1.55f);
        A.reach(1, iron + dir * g1, st::Vec2{-0.6f, -1.0f});
        A.reach(0, iron + dir * (g1 + 0.28f), st::Vec2{-0.6f, -1.0f});
        A.q.on_pole[0] = true;
        A.q.on_pole[1] = true;
        A.pole_through(iron, true);
        return A.q;
    };
    auto land_key = [&](float rise) {
        // rise 0: the catch; 1: standing (the solve's own place for her hips)
        A.q = solve;
        const std::size_t fr = static_cast<std::size_t>(land_front_);
        const std::size_t re = 1 - fr;
        const float e = st::smoothstep(0.0f, 1.0f, rise);
        if (land_size_ == 2) {
            const st::Vec3 fa = sk_.ankle[fr];
            st::Vec3 kneel{fa.x - fx * 0.44f, land_ground_ + 0.56f, 0.0f};
            if (her) {
                // (her measures: the hips a thigh's length over the knee on the stone, the thigh a little forward)
                kneel = st::Vec3{land_knee_.x + fx * 0.31f * ms_.thigh_len, land_knee_.y + 0.95f * ms_.thigh_len, 0.0f};
            }
            const st::Vec3 hips = st::lerp(kneel, p0, e);
            A.q.pelvis = st::Vec3{hips.x - feet.x, hips.y - feet.y, solve.pelvis.z};
            if (her) {
                // the weight of the fall: at the touchdown her trunk folds on over her front knee, her head down; over
                // the held beat it comes up, and she rises upright
                const float imp = (mv_phase_ == figure_move_catch ? 1.0f - 0.55f * st::smoothstep(5.0f, 22.0f, static_cast<float>(mv_age_)) : 0.45f) * (1.0f - e);
                A.spine(93.0f - 20.0f * imp, 90.0f - 32.0f * imp, st::lerp(86.0f, 91.0f, e) - 38.0f * imp, st::lerp(84.0f, 95.0f, e) - 36.0f * imp,
                        st::lerp(80.0f, 97.0f, e) - 22.0f * imp);
            } else {
                A.spine(93.0f, 90.0f, st::lerp(86.0f, 91.0f, e), st::lerp(84.0f, 95.0f, e), st::lerp(80.0f, 97.0f, e));
            }
            A.step_to(fr, st::Vec2{fa.x, fa.y}, st::Vec2{1.0f, 0.3f});
            // the rear foot: from its place behind the knee it steps up to where the solve stands it (lifted, an arc)
            const float u = st::smoothstep(0.15f, 0.6f, rise);
            const st::Vec3 to = sk_.ankle[re];
            st::Vec3 at = st::lerp(land_rear_, to, u);
            at.y += 0.09f * std::sin(pi * u);
            A.step_to(re, st::Vec2{at.x, at.y}, rise < 0.3f ? st::Vec2{0.0f, -1.0f} : st::Vec2{1.0f, 0.2f});
            A.q.pitch[re] = st::lerp(-70.0f * deg, solve.pitch[re], u);
            A.q.pitch[fr] = solve.pitch[fr];
        } else {
            hips_by(st::Vec2{-fx * 0.03f, -0.15f * (1.0f - e)});
            A.spine(92.0f, 90.0f, st::lerp(84.0f, 90.0f, e), st::lerp(82.0f, 92.0f, e), st::lerp(80.0f, 95.0f, e));
        }
        const FigureSkeleton t = A.build();
        const st::Vec2 butt{land_butt_.x, land_butt_.y};
        const st::Vec2 dir = local_dir(st::lerp(84.0f, 88.0f, e) * deg, fx);
        const float gh = st::clamp_of(t.shoulder[1].y - land_ground_ - 0.30f, 0.55f, 1.25f);
        A.reach(1, butt + dir * gh, st::Vec2{-0.4f, -1.0f});
        {
            // her free hand: on the pole in the catch, it leaves it as she rises (the arm's angles blend: no leap)
            const float off = land_size_ == 2 ? st::smoothstep(0.25f, 0.55f, rise) : 1.0f;
            KinAuthor L = A;
            L.reach(0, butt + dir * (gh + 0.26f), st::Vec2{-0.4f, -1.0f});
            A.arm(0, 262.0f, 268.0f);
            for (std::size_t i = 9; i <= 10; ++i) A.q.ang[i] = L.q.ang[i] + wrap_pi(A.q.ang[i] - L.q.ang[i]) * off;
            A.q.on_pole[0] = false;
        }
        A.q.on_pole[1] = true;
        A.pole_through(butt, true);
        return A.q;
    };
    // the vault (u 0: the plant, a lunge with both hands high on the pole and the pole bowed under her; u 1: the
    // pivot, she rides the pole up, her hips above her hands, her legs leading in a pike over it)
    auto vault_key = [&](float u) {
        A.q = solve;
        const st::Vec2 butt{solve_sk.pole_foot.x, solve_sk.pole_foot.y};
        const float e = st::smoothstep(0.0f, 1.0f, u);
        // her hips rise over her hands as she rides it (at most 0.25 m over the solve's own)
        const float lift = st::clamp_of(solve_sk.hand[1].y + 0.10f - solve_sk.pelvis.y, 0.0f, 0.25f) * e;
        A.q.pelvis = st::Vec3{solve.pelvis.x + fx * 0.04f * e, solve.pelvis.y + lift, solve.pelvis.z};
        if (her) {
            // (her measures, round 2's jury: "her legs fold up under the coat as if she were sitting on a chair, her
            // torso straight up": her trunk opens back as her legs swing up long, knees nearly straight, a body
            // swinging over the pole)
            A.spine(st::lerp(68.0f, 84.0f, e), st::lerp(72.0f, 92.0f, e), st::lerp(78.0f, 98.0f, e), st::lerp(82.0f, 96.0f, e), st::lerp(86.0f, 90.0f, e));
        } else {
            A.spine(st::lerp(68.0f, 62.0f, e), st::lerp(72.0f, 66.0f, e), st::lerp(78.0f, 72.0f, e), st::lerp(82.0f, 80.0f, e), st::lerp(86.0f, 88.0f, e));
        }
        if (u > 0.05f) {
            // the legs: from the run's lunge (the solve's, planted) up into a pike, leading over the pole
            KinAuthor L = A;
            if (her) {
                L.leg(0, 34.0f, 18.0f, 10.0f);
                L.leg(1, 14.0f, -14.0f, -5.0f);
            } else {
                L.leg(0, 40.0f, 5.0f, -10.0f);
                L.leg(1, 28.0f, -8.0f, -10.0f);
            }
            for (std::size_t i = 5; i <= 8; ++i) A.q.ang[i] = A.q.ang[i] + wrap_pi(L.q.ang[i] - A.q.ang[i]) * e;
            for (std::size_t j = 0; j < 2; ++j) A.q.pitch[j] = A.q.pitch[j] + wrap_pi(L.q.pitch[j] - A.q.pitch[j]) * e;
        }
        const FigureSkeleton t = A.build();
        const st::Vec2 sh{t.shoulder[1].x, t.shoulder[1].y};
        // the hands: high at the plant (over her head, up the pole), down at her hips on the pole under her in the pivot
        const st::Vec2 high = sh + local_dir(72.0f * deg, fx) * 0.47f;
        const st::Vec2 low = st::Vec2{t.pelvis.x + fx * 0.22f, t.pelvis.y - 0.06f};
        st::Vec2 h1 = high + (low - high) * e;
        if (st::length(h1 - sh) > 0.5f) h1 = sh + st::normalized(h1 - sh) * 0.5f;
        if (st::length(h1 - butt) > pole_len - 0.25f) h1 = butt + st::normalized(h1 - butt) * (pole_len - 0.25f);
        A.reach(1, h1, st::Vec2{-0.3f, -1.0f});
        const st::Vec2 along = st::normalized(h1 - butt);
        A.reach(0, h1 + along * 0.26f, st::Vec2{-0.3f, -1.0f});
        A.q.on_pole[0] = true;
        A.q.on_pole[1] = true;
        A.pole_through(butt, true);
        return A.q;
    };
    auto next_point = [&]() {
        // the nearest point ahead of her that a sweep could meet (read only): the coil turns away from it
        st::Vec2 best{feet.x + fx * 2.2f, feet.y + 1.6f};
        float nearest_dx = 4.2f;
        if (f.world != nullptr) {
            const float dir = std::fabs(b.vel.x) > 0.3f ? (b.vel.x > 0.0f ? 1.0f : -1.0f) : fx;
            for (const st::StrikePoint& p : f.world->points) {
                if (!p.sweep || !p.present || p.bird) continue;
                const float dx = (p.at.x - feet.x) * dir;
                if (dx < 0.6f || dx > nearest_dx || std::fabs(p.at.y - feet.y) > 3.0f) continue;
                if (st::length(p.at - mv_at_) < 0.05f) continue;
                nearest_dx = dx;
                best = p.at;
            }
        }
        return best;
    };

    FigureKin target = solve;
    float w = 1.0f;
    bool snap_pole = false;
    float snap_up = 1.0f;
    switch (mv_phase_) {
        case figure_move_snap: {
            // (the rework, ruling 31: a sweep that meets no strike point - a foe's, the air's - goes where its move goes:
            // the up-slash overhead, the pogo under her feet, combo 2 back low, combo 3 long and down; else ahead and up)
            st::Vec2 at{feet.x + fx * 1.0f, feet.y + 1.9f};
            if (f.kind == PoseKind::UpSlash) {
                at = st::Vec2{feet.x + fx * 0.3f, feet.y + 2.9f};
            } else if (f.kind == PoseKind::Pogo) {
                at = st::Vec2{feet.x + fx * 0.2f, feet.y - 1.0f};
            } else if (f.kind == PoseKind::Combo2) {
                at = st::Vec2{feet.x + fx * 1.5f, feet.y + 0.7f};
            } else if (f.kind == PoseKind::Combo3) {
                at = st::Vec2{feet.x + fx * 2.0f, feet.y + 1.1f};
            }
            if (ss != nullptr && f.world != nullptr && sn != nullptr) {
                const st::SweepArc arc = st::make_sweep_arc(b.pos, ss->sweep_facing, ss->sweep_air, b.vel.y, *sn);
                const st::SweepChoice c = st::choose_sweep_target(arc, *f.world, ss->pole, st::motion_of(b, *sn), *sn);
                std::int32_t kind = 4;
                if (c.point >= 0) point_of(c.point, at, kind);
            }
            mv_at_ = at;
            target = contact_key(at, 0.0f, 0.0f);
            // (a contact later than the expected step: the move goes on closing, ever slower, so that the contact
            // step itself has little left: no step of it is a leap)
            const float u = k >= mv_snap_ ? 1.0f - 0.25f * std::pow(0.55f, static_cast<float>(k - mv_snap_ + 1))
                                          : st::clamp01(static_cast<float>(k) / static_cast<float>(mv_snap_));
            snap_up = u;
            w = std::pow(u, 1.8f);
            snap_pole = true;
            break;
        }
        case figure_move_contact: {
            const float push = st::clamp01(static_cast<float>(k - contact_k_) / 3.0f);
            if (!press_have_) {
                // the pose she presses into through the freeze (hold_step blends to it), authored on the contact step
                press_kin_ = contact_key(mv_at_, 0.0f, 1.0f);
                press_have_ = true;
            }
            target = contact_key(mv_at_, push, press_);
            w = 1.0f;
            break;
        }
        case figure_move_recoil:
            target = recoil_key(mv_at_);
            {
                const float t = st::clamp01(static_cast<float>(mv_age_ + 1) / 5.0f);   // (round 2: a sharper throw off the point)
                w = t * t * (3.0f - 2.0f * t) * 0.35f + (1.0f - (1.0f - t) * (1.0f - t)) * 0.65f;
            }
            break;
        case figure_move_coil:
            mv_next_ = next_point();
            target = coil_key(mv_next_);
            w = st::smoothstep(0.0f, 1.0f, static_cast<float>(mv_age_ + 1) / static_cast<float>(mv_len_));
            break;
        case figure_move_latch:
            target = latch_key(mv_at_);
            w = st::smoothstep(0.0f, 1.0f, static_cast<float>(mv_age_ + 1) / static_cast<float>(mv_len_ + 1));
            break;
        case figure_move_catch:
            target = land_key(0.0f);
            {
                const float t = st::clamp01(static_cast<float>(mv_age_ + 1) / 6.0f);
                w = 1.0f - (1.0f - t) * (1.0f - t);
            }
            break;
        case figure_move_vault: {
            const float vp = sn != nullptr ? static_cast<float>(sn->vault_plant_steps) : 8.0f;
            const float total = sn != nullptr ? static_cast<float>(sn->vault_plant_steps + sn->vault_pivot_steps) : 32.0f;
            const float u = st::clamp01((static_cast<float>(k) - vp + 2.0f) / (total - vp - 2.0f));
            target = vault_key(u);
            w = st::smoothstep(0.0f, 1.0f, static_cast<float>(mv_age_ + 1) / static_cast<float>(mv_len_ + 1));
            break;
        }
        case figure_move_rise:
            target = land_key(st::clamp01(static_cast<float>(mv_age_) / (land_size_ == 2 ? rise_len : 30.0f)));
            w = 1.0f;
            break;
        default:   // out: back into the solve's own pose
            target = solve;
            w = st::smoothstep(0.0f, 1.0f, static_cast<float>(mv_age_ + 1) / static_cast<float>(mv_len_ + 1));
            break;
    }
    FigureKin drawn = kin_blend(mv_from_, target, w);
    if (snap_pole && s.air) {
        // the pole leads her body, over the top: its angle never passes through pointing straight down
        auto range = [](float a) {
            float x = a;
            while (x < -0.5f * pi) x += two_pi;
            while (x >= 1.5f * pi) x -= two_pi;
            return x;
        };
        const float a0 = range(mv_pole_from_);
        const float a1 = range(local_of(target.pole_ang, fx));
        // (a whip, not a turn: on its first step the tip is thrown back over her shoulder, then it comes over the top
        // to the point in even, quickening steps; the pole runs long out of her hand through the swing and is driven
        // through it onto the point on the contact step)
        const float cock = st::max_of(a0, a1 + 95.0f * deg);
        const float u1 = 1.0f / static_cast<float>(st::max_of(mv_snap_, 2));
        float pa = a1;
        if (snap_up <= u1) {
            pa = st::lerp(a0, cock, snap_up / u1);
        } else {
            pa = st::lerp(cock, a1, std::pow(st::clamp01((snap_up - u1) / (1.0f - u1)), 1.15f));
        }
        drawn.pole_ang = world_ang(pa, fx);
        drawn.pole_tilt = st::lerp(mv_from_.pole_tilt, 0.0f, snap_up);
        drawn.pole_grip = st::lerp(mv_from_.pole_grip, 0.55f, st::clamp01(snap_up / u1));
        drawn.pole_off = st::lerp(mv_from_.pole_off, target.pole_off, snap_up);
        drawn.on_pole[0] = false;   // (her free hand lets go at the press: its arm blends from where it held the pole)
        // her striking hand leads the pole round: up over her shoulder with the cock, out along the arc after it
        KinAuthor H;
        H.m = ms_;
        H.q = drawn;
        H.fx = fx;
        H.feet = feet;
        const FigureSkeleton t = H.build();
        const float ha = st::clamp_of(pa / deg - 45.0f, -30.0f, 125.0f);
        const st::Vec2 sh{t.shoulder[1].x, t.shoulder[1].y};
        const st::Vec2 h_arc = sh + local_dir(ha * deg, fx) * 0.47f;
        const st::Vec2 h_now{t.hand[1].x, t.hand[1].y};
        // (on the ground her hand goes half as far round: her shoulders are on her planted legs)
        const float lead = st::min_of(1.0f, static_cast<float>(st::max_of(k, 1)) / 2.0f) * (1.0f - w) * (s.air ? 1.0f : 0.5f);
        // (the elbow keeps the side it was drawn on last step: as the hand passes over her shoulder it never flips)
        st::Vec2 side_was{0.6f, -0.8f};
        if (watch_have_) {
            const st::Vec3 e = watch_[14] - watch_[12];
            const st::Vec3 hm = (watch_[16] - watch_[12]) * 0.5f;
            const st::Vec3 off = e - hm;
            if (st::length(off) > 0.01f) side_was = st::Vec2{off.x * fx, off.y};
        }
        H.reach(1, h_now + (h_arc - h_now) * lead, side_was);
        drawn = H.q;
    }
    put_kin(drawn, feet);
    auto exact = [&]() {

        // ---- what stays exact ----
        FigureSkeleton& sk = sk_;
        if (pole_aimed_ && sweep && ss->last_choice.point >= 0 && f.world != nullptr &&
            static_cast<std::size_t>(ss->last_choice.point) < f.world->points.size()) {
            const st::Vec2 at = f.world->points[static_cast<std::size_t>(ss->last_choice.point)].at;
            const st::Vec3 tip{at.x, at.y, sk.pole_tip.z};
            st::Vec3 d = sk.hand[1] - tip;
            if (st::length(d) < 1.0e-3f) d = st::Vec3{-fx, 0.0f, 0.0f};
            d = st::normalized(d);
            sk.pole_tip = tip;
            sk.pole_foot = tip + d * pole_len;
        } else if (pole_aimed_ && !sweep) {
            // a plant's butt on the iron, the vault's on the stone: as the solve put it
            st::Vec3 d = sk.hand[1] - solve_sk.pole_foot;
            if (st::length(d) < 1.0e-3f) d = st::Vec3{0.0f, 1.0f, 0.0f};
            d = st::normalized(d);
            sk.pole_foot = solve_sk.pole_foot;
            sk.pole_tip = solve_sk.pole_foot + d * pole_len;
        }
        {
            const st::Vec3 along = sk.pole_tip - sk.pole_foot;
            const float l2 = st::max_of(st::dot(along, along), 1.0e-6f);
            sk.grip[1] = sk.pole_foot + along * st::clamp01(st::dot(sk.hand[1] - sk.pole_foot, along) / l2);
            // (her free hand on the pole is authored on it in the keys: it is never pulled onto it here, a pull is a leap)
            if (sk.on_pole[0]) sk.grip[0] = sk.pole_foot + along * st::clamp01(st::dot(sk.hand[0] - sk.pole_foot, along) / l2);
        }
        // a planted foot stays where it is planted (the landing's rear foot is her own: it is set down where she kneels)
        if (s.grounded) {
            for (std::size_t j = 0; j < 2; ++j) {
                const FigureFoot& ft = feet_[j];
                const bool rear_own = (mv_phase_ == figure_move_catch || mv_phase_ == figure_move_rise) && land_size_ == 2 &&
                                      static_cast<std::int32_t>(j) != land_front_;
                // (on the ground every foot stays where the solve has it, planted or stepping: the move is the body over
                // them. Coming down inside a move, a foot is taken there over three steps, not at once)
                (void)ft;
                if (rear_own) continue;
                // (the vault's pivot: her legs lead in the air over the pole; the solve has already lifted her feet)
                if (mv_phase_ == figure_move_vault && vault && k > (sn != nullptr ? sn->vault_plant_steps : 8) + 2) continue;
                const st::Vec3 goal = st::lerp(sk.ankle[j], solve_sk.ankle[j], pin_[j]);
                const st::Vec3 hint = solve_sk.knee[j] - (solve_sk.hip[j] + solve_sk.ankle[j]) * 0.5f;   // (the solve's own knee: it never swings in depth)
                st::Vec3 knee;
                st::Vec3 ankle;
                solve_two_bone(sk.hip[j], goal, ms_.thigh_len, ms_.shin_len, hint, knee, ankle);
                sk.knee[j] = knee;
                sk.ankle[j] = ankle;
                sk.toe[j] = solve_sk.toe[j] + (ankle - solve_sk.ankle[j]);
                foot_pitch_[j] = foot_pitch_[j] + wrap_pi(solve.pitch[j] - foot_pitch_[j]) * pin_[j];
            }
        }
    };
    exact();
    // ---- no pop: a step of the move may be at most 1.8 times the step before it (or 4.5 cm), joint by joint; a step
    // that would be more is taken part of the way (the rest follows on the next steps) ----
    {
        std::array<st::Vec3, figure_watch> now = {};
        watch_joints(now);
        float r = 1.0f;
        // (the snap and the contact are authored as an accelerating move, every step larger than the one before: no
        // step of them is a spike, and they must not be slowed; the limiter keeps watch over every other phase)
        const bool authored_fast = mv_phase_ == figure_move_snap || (mv_phase_ == figure_move_contact && !mv_retarget_);
        if (watch_have_ && !authored_fast) {
            for (std::size_t i = 0; i < static_cast<std::size_t>(figure_watch); ++i) {
                const float d = st::length(now[i] - watch_[i]);
                const float allow = st::max_of(1.7f * watch_d_[i], 0.045f);
                r = st::max_of(r, d / allow);
            }
        }
        if (r > 1.0f) {
            put_kin(kin_blend(mv_last_, kin_now(feet), 1.0f / r), feet);
            exact();
            watch_joints(now);
        }
        for (std::size_t i = 0; i < static_cast<std::size_t>(figure_watch); ++i) {
            watch_d_[i] = watch_have_ ? st::length(now[i] - watch_[i]) : 0.0f;
            watch_[i] = now[i];
        }
        watch_have_ = true;
        // (the move is over when what is drawn is the solve's own pose, joint by joint: a step held back from a leap
        // is caught up first)
        float off = 0.0f;
        std::array<st::Vec3, figure_watch> want = {};
        {
            const FigureSkeleton keep = sk_;
            sk_ = solve_sk;
            watch_joints(want);
            sk_ = keep;
        }
        for (std::size_t i = 0; i < static_cast<std::size_t>(figure_watch); ++i) off = st::max_of(off, st::length(now[i] - want[i]));
        off = st::max_of(off, st::length(sk_.pole_tip - solve_sk.pole_tip));
        off = st::max_of(off, st::length(sk_.pole_foot - solve_sk.pole_foot));
        mv_done_ = off < 0.012f;
    }
    mv_last_ = kin_now(feet);
}

void LabFigure::hold_step(const FigureFrame& f, std::int32_t freeze_left) {
    using namespace figure_detail;
    held_ = 1;
    if (!f.hit_answer || !ready_ || f.body == nullptr) return;
    const st::Vec2 feet = f.body->pos;
    const bool pressing = press_have_ && mv_phase_ == figure_move_contact && !mv_retarget_;
    if (held_steps_ == 0) {
        held_base_ = sk_;
        held_total_ = st::max_of(freeze_left + 1, 1);
        held_kin_ = kin_now(feet);
    }
    ++held_steps_;
    watch_d_.fill(0.0f);   // (out of the freeze she starts again from stillness: no first step may leap)
    const float die = st::clamp01(1.0f - static_cast<float>(held_steps_) / static_cast<float>(held_total_));
    if (pressing) {
        // pass O round 2: she presses on into the blow through the freeze (eased out: the most on its first steps), and
        // the pole bows under the push, a fast quiver about its load
        press_ = ease_out3(static_cast<float>(held_steps_) / static_cast<float>(held_total_));
        put_kin(kin_blend(held_kin_, press_kin_, press_), feet);
        held_base_ = sk_;
        bow_ = 0.05f + 0.07f * press_ + 0.018f * die * std::sin(static_cast<float>(held_steps_) * 2.3f);
        bow_v_ = 0.0f;
    }
    st::Vec2 d{mv_fx_, 0.0f};
    if (mv_point_ >= 0) {
        const st::Vec2 c{held_base_.chest.x, held_base_.chest.y};
        if (st::length(mv_at_ - c) > 0.05f) d = st::normalized(mv_at_ - c);
    }
    const float n = static_cast<float>(held_steps_);
    const float a = 0.022f * die;
    const float along = a * std::sin(n * 2.5f);
    const float across = 0.5f * a * std::cos(n * 3.3f);
    const st::Vec3 off{d.x * along - d.y * across, d.y * along + d.x * across, 0.0f};
    FigureSkeleton k = held_base_;
    auto mv = [&](st::Vec3& q) { q = q + off; };
    mv(k.pelvis);
    mv(k.waist);
    mv(k.chest);
    mv(k.neck);
    mv(k.head);
    for (std::size_t j = 0; j < 2; ++j) {
        mv(k.hip[j]);
        mv(k.knee[j]);
        mv(k.ankle[j]);
        mv(k.toe[j]);
        mv(k.shoulder[j]);
        mv(k.elbow[j]);
        mv(k.hand[j]);
    }
    // the pole shakes about its end pinned on the iron (an aimed end never leaves its point)
    if (mv_phase_ == figure_move_latch || (pole_aimed_ && f.strike != nullptr && f.strike->phase != st::StrikePhase::Sweep)) {
        k.pole_tip = k.pole_foot + st::normalized(k.hand[1] - k.pole_foot) * pole_len;
    } else if (pole_aimed_ || mv_phase_ == figure_move_contact) {
        if (pressing) k.pole_tip = st::Vec3{mv_at_.x, mv_at_.y, held_base_.pole_tip.z};   // (the pressed pose's tip is on the point)
        k.pole_foot = k.pole_tip + st::normalized(k.hand[1] - k.pole_tip) * pole_len;
    } else {
        mv(k.pole_foot);
        mv(k.pole_tip);
    }
    const st::Vec3 al = k.pole_tip - k.pole_foot;
    const float l2 = st::max_of(st::dot(al, al), 1.0e-6f);
    for (std::size_t j = 0; j < 2; ++j) {
        if (k.on_pole[j]) k.grip[j] = k.pole_foot + al * st::clamp01(st::dot(k.hand[j] - k.pole_foot, al) / l2);
    }
    sk_ = k;
    if (pressing) {
        // (what is drawn now is where the move goes on from after the freeze: no step back to the contact step's pose)
        mv_last_ = kin_now(feet);
        watch_joints(watch_);
    }
    Situation s;
    s.grounded = last_grounded_;
    s.air = !last_grounded_;
    s.roll = last_roll_;
    s.root = last_root_;
    s.facing = last_facing_;
    step_chains(f, s);
    emit_parts(f, s);
}

}  // namespace stdemo
