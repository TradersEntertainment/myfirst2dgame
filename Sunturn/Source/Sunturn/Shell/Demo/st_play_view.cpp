// st_play_view.cpp - see st_play_view.h. What the shell draws of a combat chapter: foes and keepers as parts, projectiles,
// props, Lokum, slash arcs, rings, sparks of light, the HUD's numbers, the forge's lines and the help strip.
// Presentation only (std::sin / std::cos are fine here: nothing of this reaches a rule, a record or a digest).
#include "st_play_view.h"

#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "Core/st_boss.h"  // lint-allow(header): the keepers' views
#include "Core/st_combat.h"  // lint-allow(header): her state, the world
#include "Core/st_foes.h"  // lint-allow(header): the foes' views
#include "Core/st_lokum.h"  // lint-allow(header): Lokum's view
#include "st_feel_lab.h"

namespace stdemo {

// Helpers live in a named namespace (not an anonymous one): Unreal may compile this file in one unity blob with the
// other demo files, whose helpers would clash.
namespace view_detail {

constexpr float pi = 3.14159265f;
constexpr float rad = pi / 180.0f;

std::size_t idx(std::int32_t i) { return static_cast<std::size_t>(i); }

// ---- the shell's rotations (SunturnProbeDemo.cpp MakeRotation, SunturnSpace.h YawQuat), as quaternions x, y, z, w ----

struct Quat {
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
    float w = 1.0f;
};

Quat mul(const Quat& a, const Quat& b) {
    Quat r;
    r.w = a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z;
    r.x = a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y;
    r.y = a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x;
    r.z = a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w;
    return r;
}

// yaw: +X toward +Z (the shell's YawQuat: about +Y by -yaw)
Quat q_yaw(float deg) {
    const float h = -0.5f * deg * rad;
    return Quat{0.0f, std::sin(h), 0.0f, std::cos(h)};
}
// pitch: +Y toward +Z (about +X)
Quat q_pitch(float deg) {
    const float h = 0.5f * deg * rad;
    return Quat{std::sin(h), 0.0f, 0.0f, std::cos(h)};
}
// roll: +X toward +Y (about +Z)
Quat q_roll(float deg) {
    const float h = 0.5f * deg * rad;
    return Quat{0.0f, 0.0f, std::sin(h), std::cos(h)};
}
// The shell's MakeRotation(yaw, pitch, roll) = yaw x pitch x roll.
Quat q_ypr(float yaw, float pitch, float roll) { return mul(mul(q_yaw(yaw), q_pitch(pitch)), q_roll(roll)); }

st::Vec3 rotate(const Quat& q, st::Vec3 v) {
    // v' = q v q*
    const Quat p{v.x, v.y, v.z, 0.0f};
    const Quat c{-q.x, -q.y, -q.z, q.w};
    const Quat r = mul(mul(q, p), c);
    return st::Vec3{r.x, r.y, r.z};
}

// ---- colours ----

void rgb_of_hex(std::uint32_t hex, float& r, float& g, float& b) {
    // sRGB hex to linear (presentation: the shell's tints are linear colours)
    auto lin = [](std::uint32_t c) {
        const float s = static_cast<float>(c) / 255.0f;
        return s <= 0.04045f ? s / 12.92f : std::pow((s + 0.055f) / 1.055f, 2.4f);
    };
    r = lin((hex >> 16u) & 0xFFu);
    g = lin((hex >> 8u) & 0xFFu);
    b = lin(hex & 0xFFu);
}

// Ruling 19: the staff's level colours the slash (copper, amber, gold, pale gold, sun-white: the pk_fx_slash_arc sidecar's
// tints), never the flame's hue.
std::uint32_t staff_tint(std::int32_t level) {
    switch (level) {
        case 1: return 0xc8743au;
        case 2: return 0xe3963fu;
        case 3: return 0xefbf4fu;
        case 4: return 0xf2db98u;
        default: break;
    }
    return level >= 5 ? 0xfff5e3u : 0xc8743au;
}

// An hour's colour (the lab's palette: st_feel_lab.cpp hour_colour) for Lokum's candle.
void hour_rgb(std::int32_t minutes, float& r, float& g, float& b) {
    const std::int32_t h = minutes < 0 ? 18 : (minutes / 60) % 24;
    if (h < 4) {
        r = 0.12f; g = 1.0f; b = 0.62f;
    } else if (h < 5) {
        r = 0.62f; g = 0.30f; b = 1.0f;
    } else if (h < 10) {
        r = 0.10f; g = 0.85f; b = 1.0f;
    } else if (h < 16) {
        r = 1.0f; g = 0.86f; b = 0.42f;
    } else {
        r = 1.0f; g = 0.62f; b = 0.28f;
    }
}

// ---- design 16's asset ids ----

constexpr std::array<std::string_view, 3> moth_parts = {"pk_foe_moth_body", "pk_foe_moth_wing_l", "pk_foe_moth_wing_r"};
constexpr std::array<std::string_view, 5> beetle_parts = {"pk_foe_beetle_body", "pk_foe_beetle_claw_l", "pk_foe_beetle_claw_r",
                                                          "pk_foe_beetle_legs_l", "pk_foe_beetle_legs_r"};
constexpr std::array<std::string_view, 4> crow_parts = {"pk_foe_crow_body", "pk_foe_crow_wing_l", "pk_foe_crow_wing_r",
                                                        "pk_foe_crow_head"};
// keepers: body, then the head (or the tail), the weapon arm, the other arm, the cloak ("" none)
constexpr std::array<std::array<std::string_view, 5>, 5> keeper_parts = {{
    {"pk_keeper1_body", "pk_keeper1_head", "pk_keeper1_arm_r", "pk_keeper1_arm_l", "pk_keeper1_cloak"},
    {"pk_keeper2_body", "pk_keeper2_tail", "pk_keeper2_sleeve_r", "pk_keeper2_sleeve_l", ""},
    {"pk_keeper3_body", "pk_keeper3_head", "pk_keeper3_arm_r", "pk_keeper3_arm_l", ""},
    {"pk_keeper4_body", "pk_keeper4_head", "pk_keeper4_arm_saw", "pk_keeper4_arm_hammer", ""},
    {"pk_keeper5_body", "pk_keeper5_head", "pk_keeper5_arm_r", "pk_keeper5_arm_l", "pk_keeper5_cloak"},
}};

// ---- rigs (stand-ins until the parts' sidecars give their pivots: pipeline/cozykit/profiles/parts/*.json's
// fractions applied to each kind's size in the game; x forward from the creature's origin, y up, z away from the camera)

struct Rig {
    st::Vec3 body;                        // the body's pivot from the foe's position (its centre or its feet)
    st::Vec3 a;                           // wing_l / claw_l
    st::Vec3 b;                           // wing_r / claw_r
    st::Vec3 c;                           // the crow's head; the beetle's legs_l (legs_r: z mirrored)
};
// the moth: 0.8 m span, its position is its body's centre
const Rig moth_rig{{0.0f, 0.0f, 0.0f}, {0.02f, 0.03f, 0.05f}, {0.02f, 0.03f, -0.05f}, {}};
// the crow: 1.2 m span, its position is its body's centre
const Rig crow_rig{{0.0f, 0.0f, 0.0f}, {0.04f, 0.05f, 0.07f}, {0.04f, 0.05f, -0.07f}, {0.30f, 0.06f, 0.0f}};
// the beetle: 1.1 m long, its position is its feet
const Rig beetle_rig{{0.0f, 0.24f, 0.0f}, {0.22f, 0.27f, 0.11f}, {0.22f, 0.27f, -0.11f}, {-0.05f, 0.29f, 0.12f}};

// A keeper's pose key (degrees; the weapon arm and the other arm turned forward from hanging down: 0 down, 90 ahead,
// 180 overhead; lean forward; crouch: its hips lowered, a fraction of its height; cloak: 0 .. 1 open; head: a turn)
struct Key {
    float arm_w = 20.0f;
    float arm_o = 10.0f;
    float lean = 4.0f;
    float crouch = 0.0f;
    float cloak = 0.0f;
    float head = 0.0f;
};

Key lerp_key(const Key& a, const Key& b, float k) {
    Key r;
    r.arm_w = st::lerp(a.arm_w, b.arm_w, k);
    r.arm_o = st::lerp(a.arm_o, b.arm_o, k);
    r.lean = st::lerp(a.lean, b.lean, k);
    r.crouch = st::lerp(a.crouch, b.crouch, k);
    r.cloak = st::lerp(a.cloak, b.cloak, k);
    r.head = st::lerp(a.head, b.head, k);
    return r;
}

// The keys of the data's beat poses (combat.json "pose"): where the beat ends; an active beat sweeps from `from_pose`'s
// key to its own over the beat (the halberd along its box).
Key pose_key(std::string_view pose) {
    Key k;
    if (pose == "crouch_raise" || pose == "swipe_raise" || pose == "wind_up" || pose == "bell_raise") {
        k.arm_w = 155.0f; k.arm_o = 30.0f; k.lean = -6.0f; k.crouch = 0.06f;
    } else if (pose == "slash_low" || pose == "swipe" || pose == "slash" || pose == "throw") {
        k.arm_w = 15.0f; k.arm_o = 25.0f; k.lean = 16.0f; k.crouch = 0.04f;
    } else if (pose == "raise_rising") {
        k.arm_w = -25.0f; k.arm_o = 20.0f; k.lean = 10.0f; k.crouch = 0.07f;
    } else if (pose == "slash_rising") {
        k.arm_w = 170.0f; k.arm_o = 40.0f; k.lean = -8.0f;
    } else if (pose == "crouch_cloak_open" || pose == "crouch") {
        k.arm_w = 70.0f; k.arm_o = 70.0f; k.lean = 18.0f; k.crouch = 0.16f; k.cloak = 1.0f;
    } else if (pose == "leap") {
        k.arm_w = 160.0f; k.arm_o = 150.0f; k.lean = 0.0f; k.cloak = 0.6f;
    } else if (pose == "land" || pose == "slam") {
        k.arm_w = 20.0f; k.arm_o = 20.0f; k.lean = 24.0f; k.crouch = 0.20f; k.cloak = 1.0f;
    } else if (pose == "recover_low" || pose == "grounded") {
        k.arm_w = 25.0f; k.arm_o = 20.0f; k.lean = 14.0f; k.crouch = 0.12f; k.cloak = 0.4f;
    } else if (pose == "clock_spin") {
        k.arm_w = 95.0f; k.arm_o = 15.0f; k.lean = 10.0f; k.head = 1.0f;
    } else if (pose == "lunge") {
        k.arm_w = 92.0f; k.arm_o = -20.0f; k.lean = 26.0f; k.cloak = 0.8f;
    } else if (pose == "rise_bell" || pose == "orbs" || pose == "bell_lift") {
        k.arm_w = 35.0f; k.arm_o = 165.0f; k.lean = -4.0f; k.cloak = 0.5f;
    } else if (pose == "sink") {
        k.arm_w = 30.0f; k.arm_o = 60.0f;
    } else if (pose == "arms_down_glow") {
        k.arm_w = -15.0f; k.arm_o = -15.0f; k.lean = -4.0f; k.cloak = 0.3f;
    } else if (pose == "columns") {
        k.arm_w = 80.0f; k.arm_o = 80.0f; k.lean = -6.0f; k.cloak = 0.6f;
    } else if (pose == "wings_open") {
        k.arm_w = 120.0f; k.arm_o = 120.0f; k.cloak = 0.8f;
    } else if (pose == "embers") {
        k.arm_w = 150.0f; k.arm_o = 150.0f; k.cloak = 0.8f;
    } else if (pose == "tuck") {
        k.arm_w = 10.0f; k.arm_o = 10.0f; k.lean = 30.0f;
    } else if (pose == "dive") {
        k.arm_w = 60.0f; k.arm_o = 60.0f; k.lean = 45.0f;
    } else if (pose == "bell_ring" || pose == "ring") {
        k.arm_w = 100.0f; k.arm_o = 40.0f; k.head = 0.5f;
    } else if (pose == "lever_pull" || pose == "saws") {
        k.arm_w = 40.0f; k.arm_o = 120.0f; k.lean = 8.0f;
    } else if (pose == "press_raise") {
        k.arm_w = 170.0f; k.arm_o = 170.0f; k.lean = -6.0f;
    } else if (pose == "press") {
        k.arm_w = 60.0f; k.arm_o = 60.0f; k.lean = 20.0f; k.crouch = 0.10f;
    } else if (pose == "kneel") {
        k.arm_w = 40.0f; k.arm_o = 30.0f; k.lean = 28.0f; k.crouch = 0.30f; k.cloak = 0.2f;
    } else if (pose == "phase_change") {
        k.arm_w = 125.0f; k.arm_o = 125.0f; k.lean = -10.0f; k.cloak = 1.0f;
    } else if (pose == "walk") {
        k.arm_w = 25.0f; k.arm_o = 15.0f; k.lean = 8.0f;
    } else if (pose == "float") {
        k.arm_w = 45.0f; k.arm_o = 45.0f; k.cloak = 0.4f;
    }
    return k;
}

// The key a beat starts from: the previous beat's end (a tell's raise before a slash).
std::string_view from_pose(std::string_view pose) {
    if (pose == "slash_low") return "crouch_raise";
    if (pose == "slash_rising") return "raise_rising";
    if (pose == "swipe") return "swipe_raise";
    if (pose == "slash") return "bell_raise";
    if (pose == "throw") return "wind_up";
    if (pose == "press") return "press_raise";
    if (pose == "slam") return "bell_lift";
    if (pose == "land") return "leap";
    if (pose == "orbs") return "rise_bell";
    if (pose == "columns") return "arms_down_glow";
    if (pose == "embers") return "wings_open";
    if (pose == "ring") return "bell_ring";
    return "idle";
}

// ---- the builder ----

struct Out {
    PlayView& v;
    float x0;
    float x1;
    bool inside(float x) const { return x >= x0 && x <= x1; }
    void part(const PlayPart& p) {
        if (v.part_count >= play_view_max_parts) {
            ++v.dropped;
            return;
        }
        v.parts[idx(v.part_count)] = p;
        ++v.part_count;
    }
    void glow(std::int32_t id, st::Vec3 pos, float size, float r, float g, float b, float intensity, float height = 0.0f,
              float angle = 0.0f) {
        if (intensity <= 0.0f) return;
        if (!inside(pos.x)) {
            ++v.culled;
            return;
        }
        if (v.glow_count >= play_view_max_glows) {
            ++v.dropped;
            return;
        }
        PlayGlow& q = v.glows[idx(v.glow_count)];
        q.id = id;
        q.pos = pos;
        q.size = size;
        q.height = height;
        q.angle_deg = angle;
        q.r = r;
        q.g = g;
        q.b = b;
        q.intensity = st::min_of(intensity * lab_glow_gain, lab_glow_top);   // the lab's gain and ceiling (REWORK 12)
        ++v.glow_count;
    }
    void light(std::int32_t id, st::Vec3 pos, float r, float g, float b, float candela, float radius) {
        if (v.light_count >= play_view_max_lights) {
            ++v.dropped;
            return;
        }
        PlayLight& L = v.lights[idx(v.light_count)];
        L.id = id;
        L.pos = pos;
        L.r = r;
        L.g = g;
        L.b = b;
        L.candela = candela;
        L.radius = radius;
        ++v.light_count;
    }
};

// A part from its creature's frame: origin, facing yaw, the creature's own turn (body) about body_pivot, the part's
// pivot and local turn, a uniform scale.
PlayPart make_part(std::int32_t id, std::string_view asset, PlayPartRole role, std::int32_t owner, st::Vec3 origin, float facing_yaw,
                   const Quat& body_turn, st::Vec3 body_pivot, st::Vec3 pivot, const Quat& local, float scale) {
    PlayPart p;
    p.id = id;
    p.asset = asset;
    p.role = role;
    p.owner = owner;
    const Quat face = q_yaw(facing_yaw);
    const st::Vec3 rel{pivot.x - body_pivot.x, pivot.y - body_pivot.y, pivot.z - body_pivot.z};
    const st::Vec3 turned = rotate(body_turn, rel);
    const st::Vec3 at{body_pivot.x + turned.x, body_pivot.y + turned.y, body_pivot.z + turned.z};
    const st::Vec3 world = rotate(face, st::Vec3{at.x * scale, at.y * scale, at.z * scale});
    p.pos = st::Vec3{origin.x + world.x, origin.y + world.y, origin.z + world.z};
    const Quat q = mul(mul(face, body_turn), local);
    p.rot = {q.x, q.y, q.z, q.w};
    p.yaw_deg = facing_yaw;
    p.scale = st::Vec3{scale, scale, scale};
    return p;
}

float wing_beat(float phase, float amplitude) { return amplitude * std::sin(2.0f * pi * phase); }

}  // namespace view_detail

std::string_view play_foe_part_asset(st::FoeKind kind, std::int32_t part) {
    using view_detail::beetle_parts;
    using view_detail::crow_parts;
    using view_detail::moth_parts;
    if (part < 0) return "";
    const std::size_t i = static_cast<std::size_t>(part);
    switch (kind) {
        case st::FoeKind::Moth: return i < moth_parts.size() ? moth_parts[i] : "";
        case st::FoeKind::Beetle: return i < beetle_parts.size() ? beetle_parts[i] : "";
        case st::FoeKind::Crow: return i < crow_parts.size() ? crow_parts[i] : "";
        case st::FoeKind::Count: break;
    }
    return "";
}

std::string_view play_keeper_part_asset(std::int32_t keeper, std::int32_t part) {
    if (keeper < 1 || keeper > 5 || part < 0 || part > 4) return "";
    return view_detail::keeper_parts[static_cast<std::size_t>(keeper - 1)][static_cast<std::size_t>(part)];
}

std::string_view play_part_role_name(PlayPartRole r) {
    switch (r) {
        case PlayPartRole::Foe: return "foe";
        case PlayPartRole::Keeper: return "keeper";
        case PlayPartRole::KeeperCopy: return "keeper_copy";
        case PlayPartRole::Projectile: return "projectile";
        case PlayPartRole::Gate: return "gate";
        case PlayPartRole::Prop: return "prop";
        case PlayPartRole::Lokum: return "lokum";
        case PlayPartRole::Slash: return "slash";
        case PlayPartRole::Ring: return "ring";
    }
    return "?";
}

std::string_view play_lokum_pose_name(PlayLokumPose p) {
    switch (p) {
        case PlayLokumPose::Hidden: return "hidden";
        case PlayLokumPose::Walk: return "walk";
        case PlayLokumPose::Wait: return "wait";
        case PlayLokumPose::Withdrawn: return "withdrawn";
        case PlayLokumPose::Sliding: return "sliding";
        case PlayLokumPose::OnPlate: return "on_plate";
    }
    return "?";
}

namespace view_detail {

// The stand-in boxes (engineer C; native/demo/draw_play.py's BOXES and keeper_box, the same numbers): lo x, y, z, hi x,
// y, z about the part's pivot in its own frame.
struct StandinBox {
    std::string_view asset;
    float lx, ly, lz, hx, hy, hz;
};

constexpr std::array<StandinBox, 27> standin_boxes = {{
    {"pk_foe_moth_body", -0.18f, -0.08f, -0.05f, 0.20f, 0.08f, 0.05f},
    {"pk_foe_moth_wing_l", -0.14f, -0.01f, 0.0f, 0.12f, 0.01f, 0.34f},
    {"pk_foe_moth_wing_r", -0.14f, -0.01f, -0.34f, 0.12f, 0.01f, 0.0f},
    {"pk_foe_beetle_body", -0.48f, -0.20f, -0.26f, 0.34f, 0.20f, 0.26f},
    {"pk_foe_beetle_claw_l", 0.0f, -0.06f, -0.03f, 0.40f, 0.06f, 0.07f},
    {"pk_foe_beetle_claw_r", 0.0f, -0.06f, -0.07f, 0.40f, 0.06f, 0.03f},
    {"pk_foe_beetle_legs_l", -0.32f, -0.29f, 0.0f, 0.30f, 0.0f, 0.14f},
    {"pk_foe_beetle_legs_r", -0.32f, -0.29f, -0.14f, 0.30f, 0.0f, 0.0f},
    {"pk_foe_crow_body", -0.36f, -0.11f, -0.08f, 0.28f, 0.11f, 0.08f},
    {"pk_foe_crow_wing_l", -0.22f, -0.01f, 0.0f, 0.16f, 0.01f, 0.53f},
    {"pk_foe_crow_wing_r", -0.22f, -0.01f, -0.53f, 0.16f, 0.01f, 0.0f},
    {"pk_foe_crow_head", -0.02f, -0.07f, -0.06f, 0.20f, 0.10f, 0.06f},
    {"pk_lokum_tortoise", -0.36f, 0.0f, -0.30f, 0.36f, 0.46f, 0.30f},
    {"pk_prop_arena_gate", -0.60f, 0.0f, -0.125f, 0.60f, 4.50f, 0.125f},
    {"pk_prop_ground_lamp", -0.17f, 0.0f, -0.17f, 0.17f, 0.79f, 0.17f},
    {"pk_prop_crate", -0.385f, 0.0f, -0.385f, 0.385f, 0.76f, 0.385f},
    // the repair after the integration's review (the content pass's request): a niche's breakable and a cracked floor's
    // slab at their kinds' sizes in combat.json (niche 1.0 x 1.2, cracked floor 2.0 x 0.3), until generated pieces exist
    {"pk_prop_niche", -0.50f, 0.0f, -0.30f, 0.50f, 1.20f, 0.30f},
    {"pk_prop_cracked_slab", -1.00f, 0.0f, -1.00f, 1.00f, 0.30f, 1.00f},
    {"pk_prop_weight_plate", -0.60f, 0.0f, -0.60f, 0.60f, 0.08f, 0.60f},
    {"pk_prop_plate_door", -0.155f, 0.0f, -0.62f, 0.155f, 2.99f, 0.62f},
    {"pk_prop_pogo_bulb", -0.11f, -1.43f, -0.10f, 0.11f, 0.0f, 0.10f},
    {"pk_prop_gear_platform", -1.19f, -0.32f, -1.19f, 1.19f, 0.0f, 1.19f},
    // stage 2b's request: a swinging platform's rod, 1 m hanging from its origin (scaled to the rod's length by the view)
    {"pk_prop_pendulum_rod", -0.04f, -1.0f, -0.04f, 0.04f, 0.0f, 0.04f},
    {"pk_fx_ember", -0.055f, -0.04f, -0.045f, 0.055f, 0.04f, 0.045f},
    {"pk_fx_feather", -0.225f, -0.045f, -0.015f, 0.225f, 0.045f, 0.015f},
    {"pk_fx_smoke_orb", -0.24f, -0.25f, -0.24f, 0.24f, 0.25f, 0.24f},
    {"pk_fx_spanner", -0.24f, -0.05f, -0.01f, 0.24f, 0.05f, 0.01f},
}};

}  // namespace view_detail

std::string_view play_breakable_asset(st::BreakableKind kind) {
    switch (kind) {
        case st::BreakableKind::Niche: return "pk_prop_niche";
        case st::BreakableKind::CrackedFloor: return "pk_prop_cracked_slab";
        case st::BreakableKind::Crate:
        case st::BreakableKind::Count: break;
    }
    return "pk_prop_crate";
}

bool play_part_box(const st::CombatData& d, std::string_view asset, st::Vec3& lo, st::Vec3& hi) {
    for (const view_detail::StandinBox& b : view_detail::standin_boxes) {
        if (b.asset == asset) {
            lo = st::Vec3{b.lx, b.ly, b.lz};
            hi = st::Vec3{b.hx, b.hy, b.hz};
            return true;
        }
    }
    if (asset == "pk_fx_saw_wheel") {
        lo = st::Vec3{-0.70f, -0.70f, -0.05f};
        hi = st::Vec3{0.70f, 0.70f, 0.05f};
        return true;
    }
    // a keeper's parts: "pk_keeper<n>_<part>" about its pivots, fractions of its height (the view's rig)
    constexpr std::string_view prefix = "pk_keeper";
    if (asset.size() < prefix.size() + 3 || asset.substr(0, prefix.size()) != prefix) return false;
    const char digit = asset[prefix.size()];
    if (digit < '1' || digit > '5' || asset[prefix.size() + 1] != '_') return false;
    const std::int32_t n = digit - '0';
    const std::string_view part = asset.substr(prefix.size() + 2);
    float h = 3.63f;   // keeper I: 2.8 x her 1.295 m (the view's mesh height)
    if (n != 1) {
        h = 3.7f;
        for (const st::KeeperDef& k : d.keepers) {
            if (k.kind == st::KeeperKind::Keeper && k.chapter == n) {
                h = k.height;
                break;
            }
        }
    }
    if (part == "body") {
        lo = st::Vec3{-0.13f * h, -0.04f * h, -0.11f * h};
        hi = st::Vec3{0.13f * h, 0.36f * h, 0.11f * h};
    } else if (part == "head" || part == "tail") {
        lo = st::Vec3{-0.07f * h, 0.0f, -0.07f * h};
        hi = st::Vec3{0.07f * h, 0.16f * h, 0.07f * h};
    } else if (part == "arm_r" || part == "sleeve_r" || part == "arm_saw") {
        lo = st::Vec3{-0.03f * h, -0.62f * h, -0.03f * h};   // the arm and its weapon
        hi = st::Vec3{0.03f * h, 0.03f * h, 0.03f * h};
    } else if (part == "arm_l" || part == "sleeve_l" || part == "arm_hammer") {
        lo = st::Vec3{-0.03f * h, -0.36f * h, -0.03f * h};
        hi = st::Vec3{0.03f * h, 0.03f * h, 0.03f * h};
    } else if (part == "cloak") {
        lo = st::Vec3{-0.16f * h, -0.42f * h, -0.14f * h};
        hi = st::Vec3{0.16f * h, 0.0f, 0.14f * h};
    } else {
        return false;
    }
    return true;
}

std::int32_t play_dungeon_house(const PlayChapter& c, std::int32_t region) {
    if (region < 0 || static_cast<std::size_t>(region) >= c.regions.size()) return -1;
    const std::string& id = c.regions[static_cast<std::size_t>(region)].id;
    for (std::size_t i = 0; i < c.seams.size(); ++i) {
        if (!c.seams[i].dungeon.empty() && c.seams[i].dungeon == id) return static_cast<std::int32_t>(i);
    }
    return -1;
}

std::int32_t play_warm_columns(const FeelLab& lab, std::array<PlayColumn, play_max_columns>& out, std::int32_t& dropped) {
    std::int32_t n = 0;
    dropped = 0;
    auto add = [&](const st::ArenaUpdraft& u, bool arena) {
        if (n >= play_max_columns) {
            ++dropped;
            return;
        }
        out[static_cast<std::size_t>(n)].column = u;
        out[static_cast<std::size_t>(n)].arena = arena;
        ++n;
    };
    for (const st::ArenaUpdraft& u : lab.strip().play.updrafts) add(u, false);
    const LabPlay& play = lab.play();
    if (lab.combat() && play.begun()) {
        const PlayRegionState& r = play.region_state(play.region());
        const std::vector<st::ArenaDef>& arenas = play.chapter().arenas;
        if (r.arena >= 0 && static_cast<std::size_t>(r.arena) < arenas.size() && st::keeper_fight_on(r.world.keeper)) {
            for (const st::ArenaUpdraft& u : arenas[static_cast<std::size_t>(r.arena)].updrafts) add(u, true);
        }
    }
    return n;
}

namespace view_detail {

// The foes (5.6) as parts. Ids: slot x 8 + part.
void add_foes(Out& o, const st::CombatWorld& w, const st::CombatData& d, float plane_z) {
    for (std::int32_t i = 0; i < w.foe_count; ++i) {
        const st::Foe& f = w.foes[idx(i)];
        if (!f.used || f.mode == st::FoeMode::Dead) continue;
        if (!o.inside(f.pos.x)) {
            ++o.v.culled;
            continue;
        }
        const st::FoeView fv = st::foe_view(f, d.foes);
        const float yaw = fv.facing >= 0 ? 0.0f : 180.0f;
        const float fade = 1.0f - fv.dying;
        const st::Vec3 origin{fv.pos.x, fv.pos.y, plane_z};
        // the elders: purple-gold brass on the same shapes (5.6)
        float tr = 1.0f;
        float tg = 1.0f;
        float tb = 1.0f;
        if (fv.elder) rgb_of_hex(0x8a5cc8u, tr, tg, tb);
        const float tint = fv.elder ? 0.55f : 0.0f;
        auto put = [&](PlayPart p) {
            p.flash = fv.flash;
            p.fade = fade;
            p.tint_r = tr;
            p.tint_g = tg;
            p.tint_b = tb;
            p.tint = tint;
            // breaking into ash (0.35 s): it sinks a little and shrinks as it fades
            if (fv.dying > 0.0f) {
                const float s = 1.0f - 0.35f * fv.dying;
                p.scale = st::Vec3{p.scale.x * s, p.scale.y * s, p.scale.z * s};
            }
            o.part(p);
        };
        const std::int32_t base = i * 8;
        if (fv.kind == st::FoeKind::Moth) {
            // wings beat at 10 Hz (60 degrees each way); its dive's tell folds them up over its back and the dive keeps
            // them folded; settled on a lamp they rest half open; fallen (stunned) they droop
            float wing = wing_beat(fv.wing, 60.0f);
            float nose = 0.0f;
            if (fv.mode == st::FoeMode::Tell && fv.attack == st::FoeAttackId::Dive) {
                wing = st::lerp(wing, 78.0f, fv.tell);
                nose = -20.0f * fv.tell;
            } else if (fv.mode == st::FoeMode::Attack && fv.attack == st::FoeAttackId::Dive) {
                wing = 78.0f;
                const st::Vec2 dir = f.dive_dir;
                nose = std::atan2(dir.y, std::fabs(dir.x) > 1.0e-4f ? std::fabs(dir.x) : 1.0e-4f) / rad;
            } else if (fv.mode == st::FoeMode::Settled) {
                wing = 35.0f;
            } else if (fv.stunned || f.grounded) {
                wing = -25.0f;
                nose = -10.0f;
            }
            const Quat body = q_roll(nose);
            put(make_part(base + 0, moth_parts[0], PlayPartRole::Foe, i, origin, yaw, body, moth_rig.body, moth_rig.body, Quat{}, 1.0f));
            put(make_part(base + 1, moth_parts[1], PlayPartRole::Foe, i, origin, yaw, body, moth_rig.body, moth_rig.a, q_pitch(-wing), 1.0f));
            put(make_part(base + 2, moth_parts[2], PlayPartRole::Foe, i, origin, yaw, body, moth_rig.body, moth_rig.b, q_pitch(wing), 1.0f));
        } else if (fv.kind == st::FoeKind::Crow) {
            // it glides (a slow, shallow beat); its feathers' tell spreads the wings, its dive's tell tucks them (and it
            // caws: the head up); the dive keeps them tucked, nose along the dive; crashed, it lies with its wings out
            float wing = wing_beat(fv.wing * 0.25f, 18.0f);
            float nose = 0.0f;
            float head = 0.0f;
            if (fv.mode == st::FoeMode::Tell && fv.attack == st::FoeAttackId::Feathers) {
                wing = st::lerp(wing, -10.0f, fv.tell);
                head = 10.0f * fv.tell;
            } else if (fv.mode == st::FoeMode::Tell && fv.attack == st::FoeAttackId::CrowDive) {
                wing = st::lerp(wing, 70.0f, fv.tell);
                head = 30.0f * std::sin(pi * fv.tell);
            } else if (fv.mode == st::FoeMode::Attack && fv.attack == st::FoeAttackId::CrowDive) {
                wing = 70.0f;
                const st::Vec2 dir = f.dive_dir;
                nose = std::atan2(dir.y, std::fabs(dir.x) > 1.0e-4f ? std::fabs(dir.x) : 1.0e-4f) / rad;
            } else if (fv.stunned || f.grounded) {
                wing = -30.0f;
                nose = -8.0f;
            } else if (fv.mode == st::FoeMode::Climb) {
                wing = wing_beat(fv.wing, 50.0f);
                nose = 20.0f;
            }
            const Quat body = q_roll(nose);
            put(make_part(base + 0, crow_parts[0], PlayPartRole::Foe, i, origin, yaw, body, crow_rig.body, crow_rig.body, Quat{}, 1.0f));
            put(make_part(base + 1, crow_parts[1], PlayPartRole::Foe, i, origin, yaw, body, crow_rig.body, crow_rig.a, q_pitch(-wing), 1.0f));
            put(make_part(base + 2, crow_parts[2], PlayPartRole::Foe, i, origin, yaw, body, crow_rig.body, crow_rig.b, q_pitch(wing), 1.0f));
            put(make_part(base + 3, crow_parts[3], PlayPartRole::Foe, i, origin, yaw, body, crow_rig.body, crow_rig.c, q_roll(head), 1.0f));
        } else {
            // the beetle: its claws open through the tell (0 .. 40 degrees out) and snap shut; it hops every 0.4 s (its
            // legs kick out); flipped it lies on its back (turned 180 degrees about its length); its body rears at the
            // counter-slam's tell
            const float claw = 40.0f * fv.claw;
            const bool walking = (fv.mode == st::FoeMode::Patrol || fv.mode == st::FoeMode::Approach) && std::fabs(f.vel.x) > 0.05f;
            const float hop_steps = static_cast<float>(st::max_of(1, d.foes.beetle.hop_every_steps));
            const float hop = walking ? 18.0f * std::sin(pi * st::clamp01(static_cast<float>(f.hop_phase) / hop_steps)) : 0.0f;
            float rear = 0.0f;
            if (fv.mode == st::FoeMode::Tell && fv.attack == st::FoeAttackId::CounterSlam) rear = 14.0f * fv.tell;
            Quat body = q_roll(rear);
            st::Vec3 o2 = origin;
            if (fv.flipped) {
                body = q_pitch(180.0f);
                o2.y += 2.0f * beetle_rig.body.y;   // on its back: the shell's top on the floor
            }
            put(make_part(base + 0, beetle_parts[0], PlayPartRole::Foe, i, o2, yaw, body, beetle_rig.body, beetle_rig.body, Quat{}, 1.0f));
            put(make_part(base + 1, beetle_parts[1], PlayPartRole::Foe, i, o2, yaw, body, beetle_rig.body, beetle_rig.a, q_yaw(claw), 1.0f));
            put(make_part(base + 2, beetle_parts[2], PlayPartRole::Foe, i, o2, yaw, body, beetle_rig.body, beetle_rig.b, q_yaw(-claw), 1.0f));
            const st::Vec3 legs_r{beetle_rig.c.x, beetle_rig.c.y, -beetle_rig.c.z};
            put(make_part(base + 3, beetle_parts[3], PlayPartRole::Foe, i, o2, yaw, body, beetle_rig.body, beetle_rig.c, q_pitch(-hop), 1.0f));
            put(make_part(base + 4, beetle_parts[4], PlayPartRole::Foe, i, o2, yaw, body, beetle_rig.body, legs_r, q_pitch(hop), 1.0f));
            if (!fv.armour && fv.mode != st::FoeMode::Dying) {
                // its armour broken for good: brass shards' glint on its back (light, once a while)
                o.glow(300 + i, st::Vec3{origin.x, origin.y + 0.5f, plane_z - 0.2f}, 0.10f, 1.0f, 0.8f, 0.45f, 2.0f);
            }
        }
        // the tell's light (5.6: its glow brightens): a small warm light over it through the tell
        if (fv.mode == st::FoeMode::Tell && fv.tell > 0.0f) {
            const float y = fv.kind == st::FoeKind::Beetle ? origin.y + 0.45f : origin.y + 0.05f;
            o.glow(300 + i, st::Vec3{origin.x, y, plane_z - 0.25f}, 0.30f + 0.25f * fv.tell, 1.0f, 0.55f, 0.25f, 10.0f * fv.tell);
        }
    }
}

// A keeper (or its copy) as parts. keeper n (1 .. 5) of its chapter; guardians wear their chapter keeper's parts at 0.6
// with their own tint (design 16). Ids: 400 + part (the copy 410 + part).
void add_keeper(Out& o, const st::KeeperView& kv, const st::KeeperDef& kd, float plane_z, bool copy, std::uint32_t clock) {
    const st::Vec2 feet = copy ? kv.copy_feet : kv.feet;
    if (!o.inside(feet.x)) {
        ++o.v.culled;
        return;
    }
    const std::int32_t n = st::clamp_of(kd.chapter, 1, 5);
    const bool guardian = kd.kind == st::KeeperKind::Guardian;
    const float scale = guardian ? 0.6f : 1.0f;
    const float h = (n == 1 ? 3.63f : kd.height);   // the mesh's height (keeper I: 2.8 x her 1.295 m)
    const float yaw = (copy ? kv.copy_facing : kv.facing) >= 0 ? 0.0f : 180.0f;
    // its pose: an active beat sweeps from its tell's key to its own (the weapon along its box), any other beat eases to
    // its key over the beat
    const std::string_view pose = copy ? kv.copy_pose : kv.pose;
    const float k = copy ? kv.copy_strike : kv.beat_progress;
    Key key = pose_key(pose);
    if (!copy && kv.beat_kind == st::BeatKind::Active && !kv.attack_id.empty()) {
        key = lerp_key(pose_key(from_pose(pose)), key, st::smoothstep(0.0f, 1.0f, k));
    } else if (!copy && kv.beat_kind == st::BeatKind::Tell && !kv.attack_id.empty()) {
        key = lerp_key(pose_key("idle"), key, st::smoothstep(0.0f, 1.0f, k));
    } else if (!copy && kv.beat_kind == st::BeatKind::Recovery && !kv.attack_id.empty()) {
        key = lerp_key(pose_key(pose), pose_key("idle"), st::smoothstep(0.0f, 1.0f, k));
    }
    if (kv.kneeling && !copy) key = lerp_key(key, pose_key("kneel"), st::smoothstep(0.0f, 0.25f, kv.kneel));
    // its feet stay on the floor. With a cloak (its legs inside) the crouch squashes the cloak down from its top and
    // lowers everything above it, and the lean bends the body at its hips; with no cloak the whole body squashes over
    // its feet and leans from them, at half the lean (a whole figure tipped by the key's angle reads as falling)
    const st::Vec3 origin{feet.x, feet.y, plane_z};
    const std::int32_t slot = n - 1;
    const bool legs = !keeper_parts[static_cast<std::size_t>(slot)][4].empty();
    const float cloak_top = 0.42f * h;
    const float squash = legs ? st::max_of(0.3f, (cloak_top - key.crouch * h) / cloak_top) : st::max_of(0.6f, 1.0f - key.crouch);
    const float drop = legs ? cloak_top * (1.0f - squash) : 0.0f;
    const float sy = legs ? 1.0f : squash;
    const st::Vec3 hips{0.0f, (0.46f * h - drop) * sy, 0.0f};
    const st::Vec3 neck{0.02f * h, (0.80f * h - drop) * sy, 0.0f};
    const st::Vec3 sh_w{0.03f * h, (0.70f * h - drop) * sy, -0.14f * h};   // the weapon arm on the camera's side
    const st::Vec3 sh_o{-0.02f * h, (0.70f * h - drop) * sy, 0.14f * h};
    const st::Vec3 cloak{0.0f, cloak_top * squash, 0.0f};
    const st::Vec3 tail{-0.12f * h, (0.45f * h - drop) * sy, 0.0f};
    const st::Vec3 turn_at = legs ? hips : st::Vec3{0.0f, 0.0f, 0.0f};
    const float lean = legs ? key.lean : 0.5f * key.lean;
    const Quat body = q_roll(-lean);
    // the weapon (it hangs to the floor at rest: the stand-in's reach below the shoulder, 0.62 of its height) swings
    // forward, just clear of the floor, rather than into it when the crouch and the lean lower its shoulder (its angle
    // from straight down, `net`, is then inside the cone that reaches the floor: it leaves the cone on the forward side)
    float arm_w = key.arm_w;
    {
        const st::Vec3 rel{sh_w.x - turn_at.x, sh_w.y - turn_at.y, sh_w.z - turn_at.z};
        const float shoulder_y = turn_at.y + rotate(body, rel).y;
        const float reach = 0.62f * h;
        const float net = arm_w - lean;
        if (shoulder_y - reach * std::cos(net * rad) < 0.01f * h) {
            const float need = std::acos(st::clamp_of((shoulder_y - 0.01f * h) / reach, -1.0f, 1.0f)) / rad;
            arm_w = need + lean;
        }
    }
    // the clock-head spins in the lunge's tell (a full turn every 0.5 s, faster as it brightens); III's bell sways
    const float head = key.head > 0.0f ? key.head * static_cast<float>(clock % 60u) * 6.0f * (1.0f + kv.tell) : 0.0f;
    const std::int32_t base = copy ? 410 : 400;
    const PlayPartRole role = copy ? PlayPartRole::KeeperCopy : PlayPartRole::Keeper;
    // gathering out of the stopped time (its intro), breaking into light (defeated), a copy dimmer
    const float fade = copy ? 0.55f : st::clamp01(kv.appear) * (1.0f - kv.dying);
    float tr = 1.0f;
    float tg = 1.0f;
    float tb = 1.0f;
    float tint = 0.0f;
    if (copy) {
        rgb_of_hex(0x30344au, tr, tg, tb);   // the shadow copy (III)
        tint = 0.8f;
    } else if (guardian) {
        static constexpr std::array<std::uint32_t, 5> guardian_tint = {0xb8915au, 0xc4663cu, 0x9fb6c9u, 0xa88a4eu, 0x7fa7b0u};
        rgb_of_hex(guardian_tint[static_cast<std::size_t>(n - 1)], tr, tg, tb);
        tint = 0.45f;
    }
    auto put = [&](PlayPart p, st::Vec3 extra_scale) {
        p.flash = copy ? 0.0f : kv.flash;
        p.fade = fade;
        p.tint_r = tr;
        p.tint_g = tg;
        p.tint_b = tb;
        p.tint = tint;
        p.scale = st::Vec3{p.scale.x * extra_scale.x, p.scale.y * extra_scale.y, p.scale.z * extra_scale.z};
        o.part(p);
    };
    const st::Vec3 one{1.0f, 1.0f, 1.0f};
    const auto& parts = keeper_parts[static_cast<std::size_t>(slot)];
    put(make_part(base + 0, parts[0], role, -1, origin, yaw, body, turn_at, hips, Quat{}, scale), st::Vec3{1.0f, sy, 1.0f});
    if (n == 2) {
        // II: the tail sways under it; the sleeves are its arms
        const float sway = 12.0f * std::sin(static_cast<float>(clock) * 0.05f);
        put(make_part(base + 1, parts[1], role, -1, origin, yaw, body, turn_at, tail, q_roll(sway), scale), one);
    } else {
        put(make_part(base + 1, parts[1], role, -1, origin, yaw, body, turn_at, neck, q_pitch(head), scale), one);
    }
    put(make_part(base + 2, parts[2], role, -1, origin, yaw, body, turn_at, sh_w, q_roll(arm_w), scale), one);
    put(make_part(base + 3, parts[3], role, -1, origin, yaw, body, turn_at, sh_o, q_roll(key.arm_o), scale), one);
    if (legs) {
        // the cloak stays on its feet: it opens by scaling it in x and z about its pivot (the parts spec), squashes in y
        // for the crouch, and its hem trails the lean a little
        const float open = 1.0f + 0.5f * key.cloak;
        put(make_part(base + 4, parts[4], role, -1, origin, yaw, Quat{}, cloak, cloak, q_roll(-0.3f * key.lean * key.cloak), scale),
            st::Vec3{open, squash, open});
    }
    if (!copy && kv.tell > 0.0f) {
        // its tell's light (the clock-head brightens; the longest tell the brightest): at its head
        const Quat face = q_yaw(yaw);
        const st::Vec3 at = rotate(face, st::Vec3{neck.x * scale, (neck.y + 0.08f * h) * scale, -0.2f});
        o.glow(350, st::Vec3{origin.x + at.x, origin.y + at.y, plane_z - 0.3f}, (0.35f + 0.35f * kv.tell) * scale, 1.0f, 0.78f, 0.42f,
               12.0f * kv.tell);
    }
}

}  // namespace view_detail

namespace view_detail {

// ---- the help strip (the director's ruling, 2026-12-01): only what the moment teaches ----

struct HelpText {
    std::string_view keys;
    std::string_view tr;
    std::string_view en;
};

// one line a verb, in PlayVerb's order: its keys, the Turkish, the English
constexpr std::array<HelpText, play_verb_count> help_texts = {{
    {"A / D", "ko\xC5\x9F", "run"},
    {"Bo\xC5\x9Fluk", "z\xC4\xB1pla", "jump"},
    {"Sol t\xC4\xB1k", "vur", "strike"},
    {"Shift", "at\xC4\xB1l", "dash"},
    {"Sol t\xC4\xB1k", "darbeyi kar\xC5\x9F\xC4\xB1la", "parry the blow"},
    {"F bas\xC4\xB1l\xC4\xB1", "odaklan", "focus"},
    {"R", "g\xC3\xBCne\xC5\x9F hilali", "sun crescent"},
    {"Q", "kabu\xC4\x9Fu g\xC3\xB6nder", "send the shell"},
    {"E", "konu\xC5\x9F", "talk"},
    {"U", "at\xC3\xB6lye", "the forge"},
    // the dungeons' abilities (the content pass's request, the repair after the review): shown only while she owns them
    {"S + Bo\xC5\x9Fluk (havada)", "g\xC3\xBCne\xC5\x9F \xC3\xA7" "ak\xC4\xB1lmas\xC4\xB1", "sun slam"},
    {"Sol t\xC4\xB1k x3", "yank\xC4\xB1 kesmesi", "echo cut"},
    // stage 2b's request: IV's slow parry (the parry's strike at the last moment) and V's seal (no key: its gate opens)
    {"Sol t\xC4\xB1k (son anda)", "a\xC4\x9F\xC4\xB1r \xC3\xA7" "ekim", "slow parry"},
    {"M\xC3\xBCh\xC3\xBCr", "bek\xC3\xA7ilerin kap\xC4\xB1s\xC4\xB1n\xC4\xB1 a\xC3\xA7" "ar", "opens the keepers' gate"},
}};

// The moment's lines, most urgent first, at most four, one a verb: 1. the strike when a foe is near (or the keeper's
// fight is on); 2. the dash, the parry ... where the chapter teaches them (combat "teach"); 3. the movement in the
// chapter's first minute; 4. Q near Lokum's tasks (a weight plate, a beetle his shell can flip) while he can be sent;
// 5. U at a lit lamp or the townsperson, E at the townsperson; 6. F when the energy allows a flame back, R when it allows
// the wave and a foe is within 12 m. A verb she has used play_verb_learn_uses times fades out over
// play_view_help_fade_steps, then stays away.
void help_strip(const LabPlay& play, const st::BodyMotion& body, const st::CombatData& d, PlayHud& hud) {
    hud.help_count = 0;
    const st::LaleCombat& her = play.her();
    if (play.forge_open() || her.act == st::HerAct::LightOut || hud.fade > 0.0f) return;
    const std::uint32_t t = play.chapter_steps();
    auto add = [&](PlayVerb verb, PlayHelpWhy why) {
        if (hud.help_count >= play_view_max_help) return;
        for (std::int32_t i = 0; i < hud.help_count; ++i) {
            if (hud.help[idx(i)].verb == verb) return;   // one line a verb
        }
        // an ability's verb only while she owns it (a chapter teaches the slam or the echo where act 3 asks for it)
        if (verb == PlayVerb::Slam && !st::gear_has_ability(play.gear(), st::AbilityId::SunSlam)) return;
        if (verb == PlayVerb::Echo && !st::gear_has_ability(play.gear(), st::AbilityId::EchoCut)) return;
        if (verb == PlayVerb::Slow && !st::gear_has_ability(play.gear(), st::AbilityId::SlowParry)) return;
        if (verb == PlayVerb::Seal && !st::gear_has_ability(play.gear(), st::AbilityId::Seal)) return;
        float alpha = 1.0f;
        const std::uint32_t learned = play.verb_learned_at(verb);
        if (learned > 0u) {
            const std::uint32_t since = t >= learned ? t - learned : 0u;
            if (since >= static_cast<std::uint32_t>(play_view_help_fade_steps)) return;   // learned: gone
            alpha = 1.0f - static_cast<float>(since) / static_cast<float>(play_view_help_fade_steps);
        }
        const HelpText& text = help_texts[static_cast<std::size_t>(verb)];
        PlayHelpLine& l = hud.help[idx(hud.help_count)];
        l.verb = verb;
        l.why = why;
        l.keys = text.keys;
        l.tr = text.tr;
        l.en = text.en;
        l.alpha = alpha;
        ++hud.help_count;
    };
    // what is near her: a foe awake (or the keeper's fight), a weight plate, a beetle his shell can flip
    const st::CombatWorld& w = play.world();
    bool foe_near = hud.keeper;
    bool wave_target = hud.keeper;
    bool lokum_task = false;
    for (std::int32_t i = 0; i < w.foe_count; ++i) {
        const st::Foe& f = w.foes[idx(i)];
        if (!f.used || f.mode == st::FoeMode::Dead || f.mode == st::FoeMode::Dying) continue;
        const float dx = std::fabs(f.pos.x - body.pos.x);
        const float dy = std::fabs(f.pos.y - body.pos.y);
        foe_near = foe_near || (dx <= 6.0f && dy <= 4.0f);
        wave_target = wave_target || (dx <= 12.0f && dy <= 4.0f);
        lokum_task = lokum_task || (f.kind == st::FoeKind::Beetle && f.armour && f.mode != st::FoeMode::Flipped && dx <= 6.0f && dy <= 2.0f);
    }
    for (const st::LokumPlate& p : play.chapter().plates) {
        const float cx = 0.5f * (p.box.lo.x + p.box.hi.x);
        lokum_task = lokum_task || (std::fabs(cx - body.pos.x) <= 6.0f && std::fabs(p.box.lo.y - body.pos.y) <= 2.0f);
    }
    // ... and only while he can be sent (walking with her or waiting): on a plate, Q would call him back
    const st::LokumMode lm = play.lokum().mode;
    lokum_task = lokum_task && play.lokum_on() && (lm == st::LokumMode::Follow || lm == st::LokumMode::Hurry || lm == st::LokumMode::Wait);
    if (foe_near) add(PlayVerb::Strike, PlayHelpWhy::FoeNear);
    for (const PlayTeach& taught : play.chapter().teach) {
        if (body.pos.x >= taught.x0 && body.pos.x <= taught.x1) add(taught.verb, PlayHelpWhy::Taught);
    }
    if (t < static_cast<std::uint32_t>(play_view_help_steps)) {
        add(PlayVerb::Move, PlayHelpWhy::Start);
        add(PlayVerb::Jump, PlayHelpWhy::Start);
    }
    if (lokum_task) add(PlayVerb::Lokum, PlayHelpWhy::LokumTask);
    const PlayTownsperson& person = play.chapter().townsperson;
    const bool at_person = person.present && std::fabs(person.x - body.pos.x) <= person.talk_range;
    if (hud.prompt.forge) add(PlayVerb::Forge, at_person ? PlayHelpWhy::AtTownsperson : PlayHelpWhy::AtLamp);
    if (hud.prompt.interact == PlayInteract::Talk) add(PlayVerb::Talk, PlayHelpWhy::AtTownsperson);
    if (her.energy >= d.her.focus_cost && her.flames < her.max_flames) add(PlayVerb::Focus, PlayHelpWhy::EnergyReady);
    if (her.energy >= d.her.wave_cost && wave_target) add(PlayVerb::Wave, PlayHelpWhy::EnergyReady);
}

void build_view(const FeelLab& lab, PlayView& v) {
    v.on = false;
    v.region = 0;
    v.look = std::string_view();
    v.part_count = 0;
    v.glow_count = 0;
    v.light_count = 0;
    v.slash_count = 0;
    v.ring_count = 0;
    v.lokum = PlayLokum{};
    v.hud = PlayHud{};
    v.culled = 0;
    v.dropped = 0;
    const LabPlay& play = lab.play();
    if (!lab.combat() || !play.begun()) return;
    v.on = true;
    v.region = play.region();
    v.look = play.region_def(play.region()).look;
    // the camera's reach: half its width at her plane at 21:9, plus a margin
    const LabCameraView& cam = lab.camera();
    const float half_h = cam.distance * std::tan(0.5f * cam.fov_v * rad);
    const float half_w = half_h * play_view_aspect + play_view_margin;
    v.view_x0 = cam.target.x - half_w;
    v.view_x1 = cam.target.x + half_w;
    Out o{v, v.view_x0, v.view_x1};
    const float plane_z = lab.strip().collision.plane_z;
    const st::CombatData& d = play.data();
    const st::CombatWorld& w = play.world();
    const st::BodyMotion& body = lab.body();
    const std::uint32_t clock = play.chapter_steps();
    const std::uint32_t now = play.world_steps();

    // ---- foes and the keeper of her region ----
    add_foes(o, w, d, plane_z);
    st::KeeperView kv;
    bool keeper_drawn = false;
    if (w.keeper.def >= 0 && static_cast<std::size_t>(w.keeper.def) < d.keepers.size()) {
        const st::KeeperDef& kd = d.keepers[idx(w.keeper.def)];
        st::keeper_view(w.keeper, kd, d.keeper_framework, kv);
        if (kv.shown) {
            add_keeper(o, kv, kd, plane_z, false, clock);
            keeper_drawn = true;
            if (kv.copy_shown) add_keeper(o, kv, kd, plane_z, true, clock);
            if (kv.shimmer) {
                // III: where it will arrive shimmers first
                o.glow(352, st::Vec3{kv.shimmer_at.x, kv.shimmer_at.y + 1.4f, plane_z - 0.2f}, 1.2f, 0.75f, 0.70f, 1.0f,
                       6.0f + 3.0f * std::sin(static_cast<float>(clock) * 0.6f), 2.6f);
            }
            v.hud.keeper = true;
            v.hud.guardian = kd.kind == st::KeeperKind::Guardian;
            v.hud.keeper_health = kv.health;
            v.hud.keeper_poise = kv.poise;
            v.hud.keeper_kneeling = kv.kneeling;
            v.hud.keeper_phase = kv.phase;
            v.hud.keeper_name_tr = kv.name_tr;
            v.hud.keeper_name_en = kv.name_en;
        }
    }
    // ---- the arena gates (they rise with the fight, real geometry: the geometry rows say where) ----
    const PlayRegionState& R = play.region_state(play.region());
    for (std::size_t s = 0; s < 2; ++s) {
        const std::int32_t gi = R.gate_geometry[s];
        if (gi < 0) continue;
        const PlayGeometry& g = play.geometry(gi);
        const float shown = keeper_drawn ? kv.gates : (w.keeper.def >= 0 ? w.keeper.gate_shown : 0.0f);
        if (shown <= 0.0f) continue;
        if (!o.inside(g.shape.a.x)) {
            ++v.culled;
            continue;
        }
        const float height = std::fabs(g.shape.b.y - g.shape.a.y) > 0.01f ? std::fabs(g.shape.b.y - g.shape.a.y) : d.keeper_framework.gate_height;
        PlayPart p;
        p.id = 420 + static_cast<std::int32_t>(s);
        p.asset = "pk_prop_arena_gate";
        p.role = PlayPartRole::Gate;
        p.owner = gi;
        // the module is 4.5 m tall (its sidecar); it rises out of the floor
        p.pos = st::Vec3{g.shape.a.x, st::min_of(g.shape.a.y, g.shape.b.y) - (1.0f - shown) * height, plane_z};
        p.scale = st::Vec3{1.0f, height / 4.5f, 1.0f};
        o.part(p);
    }
    // ---- projectiles ----
    for (std::size_t i = 0; i < w.projectiles.size(); ++i) {
        const st::Projectile& pr = w.projectiles[i];
        if (!pr.live) continue;
        if (!o.inside(pr.pos.x)) {
            ++v.culled;
            continue;
        }
        const st::ProjectileView pv = st::projectile_view(pr, d.projectiles);
        const std::int32_t pid = 500 + static_cast<std::int32_t>(i);
        const std::int32_t gid = 200 + static_cast<std::int32_t>(i);
        PlayPart p;
        p.id = pid;
        p.role = PlayPartRole::Projectile;
        p.owner = static_cast<std::int32_t>(i);
        p.pos = st::Vec3{pv.pos.x, pv.pos.y, plane_z - 0.05f};
        p.fade = st::clamp01(pv.life * 4.0f);
        const bool left = pr.vel.x < 0.0f;
        switch (pv.kind) {
            case st::ProjectileKind::Ember:
            case st::ProjectileKind::KeeperEmber: {
                p.asset = "pk_fx_ember";
                p.roll_deg = static_cast<float>(pr.age) * 9.0f;
                p.scale = pv.kind == st::ProjectileKind::KeeperEmber ? st::Vec3{2.0f, 2.0f, 2.0f} : st::Vec3{1.4f, 1.4f, 1.4f};
                o.glow(gid, st::Vec3{p.pos.x, p.pos.y, plane_z - 0.15f}, pv.kind == st::ProjectileKind::KeeperEmber ? 0.40f : 0.24f, 1.0f,
                       0.48f, 0.16f, 12.0f * p.fade);
                break;
            }
            case st::ProjectileKind::Feather:
                p.asset = "pk_fx_feather";
                p.roll_deg = pv.angle_deg;
                break;
            case st::ProjectileKind::Orb:
                p.asset = "pk_fx_smoke_orb";
                p.roll_deg = static_cast<float>(pr.age) * 2.0f;
                break;
            case st::ProjectileKind::Spanner:
                p.asset = "pk_fx_spanner";
                p.roll_deg = static_cast<float>(pr.age) * (left ? 6.0f : -6.0f);   // spinning (720 degrees a second)
                break;
            case st::ProjectileKind::Saw:
                p.asset = "pk_fx_saw_wheel";
                p.pos.y = pr.pos.y;   // its axle at its centre
                p.roll_deg = -pr.pos.x / 0.7f / rad;   // rolling along the floor (r 0.7 m)
                break;
            case st::ProjectileKind::ShockWave: {
                // a floor wave: the shock ring raised (its y scaled to the wave's 0.7 m)
                p.asset = "pk_fx_shock_ring";
                p.pos.y = pr.pos.y - pr.half.y;
                p.scale = st::Vec3{0.5f, 0.7f / 0.06f, 0.5f};
                break;
            }
            case st::ProjectileKind::FireColumn: {
                // fire is light: a column of glows rising (its tell: a glow on the ground)
                const float rise = pv.rise;
                const float h2 = 0.3f + 2.7f * rise;
                o.glow(gid, st::Vec3{pr.pos.x, pr.pos.y - pr.half.y + 0.5f * h2, plane_z - 0.2f}, 0.7f, 1.0f, 0.42f, 0.12f,
                       (4.0f + 10.0f * rise) * p.fade, h2);
                continue;   // no mesh
            }
            case st::ProjectileKind::SunWave:
                p.asset = "pk_fx_sun_crescent";
                p.yaw_deg = left ? 180.0f : 0.0f;
                o.glow(gid, st::Vec3{p.pos.x, p.pos.y, plane_z - 0.15f}, 0.5f, 1.0f, 0.86f, 0.50f, 6.0f * p.fade, 1.2f);
                break;
            case st::ProjectileKind::Echo:
                p.asset = "pk_fx_sun_crescent";
                p.yaw_deg = left ? 180.0f : 0.0f;
                p.scale = st::Vec3{0.6f, 0.6f, 0.6f};
                p.tint_r = 0.75f;
                p.tint_g = 0.85f;
                p.tint_b = 1.0f;
                p.tint = 0.6f;
                break;
            case st::ProjectileKind::Count: continue;
        }
        if (pv.reflected) {
            p.flash = 0.6f;   // hers now: it shines as it flies back
        }
        const Quat q = q_ypr(p.yaw_deg, p.pitch_deg, p.roll_deg);
        p.rot = {q.x, q.y, q.z, q.w};
        o.part(p);
    }
    // ---- sparks of light (8.1): glows, never meshes ----
    for (std::size_t i = 0; i < w.sparks.size(); ++i) {
        const st::Spark& s = w.sparks[i];
        if (!s.live) continue;
        const st::SparkView sv = st::spark_view(s, d.sparks);
        const float twinkle = sv.settled ? 0.75f + 0.25f * std::sin(static_cast<float>(clock + 17u * static_cast<std::uint32_t>(i)) * 0.21f) : 1.0f;
        const float size = 0.07f + 0.02f * static_cast<float>(st::min_of(sv.value, 4));
        if (!sv.settled && (std::fabs(s.vel.x) + std::fabs(s.vel.y)) > 0.5f) {
            // flying: a short streak along its velocity
            o.glow(static_cast<std::int32_t>(i), st::Vec3{sv.pos.x, sv.pos.y, plane_z - 0.25f}, size * 2.5f, 1.0f, 0.84f, 0.48f,
                   7.0f * sv.fade, size * 0.6f, st::det_atan2_deg(s.vel.y, s.vel.x));
        } else {
            o.glow(static_cast<std::int32_t>(i), st::Vec3{sv.pos.x, sv.pos.y + 0.04f, plane_z - 0.25f}, size, 1.0f, 0.84f, 0.48f,
                   7.0f * sv.fade * twinkle);
        }
    }
    // ---- props: crates, niches and cracked floors (until broken), pogo bulbs, plates, doors and bridges, platforms, ground
    // lamps ----
    for (std::int32_t i = 0; i < w.breakable_count; ++i) {
        const st::Breakable& b = w.breakables[idx(i)];
        if (!b.used || b.broken) continue;
        const float cx = 0.5f * (b.box.lo.x + b.box.hi.x);
        if (!o.inside(cx)) {
            ++v.culled;
            continue;
        }
        // the repair after the integration's review (the content pass's request): a niche's breakable is drawn as a crate
        // is (a prop fitted to its box, flashing when hit) and a cracked floor as its slab, each its kind's prop or the
        // piece its data names ("asset"; its stand-in box then the kind's)
        PlayPart p;
        p.id = 700 + i;
        const std::string_view own = play_breakable_asset(b.kind);
        const bool named = b.layout_index >= 0 && static_cast<std::size_t>(b.layout_index) < w.layout.breakables.size() &&
                           !w.layout.breakables[idx(b.layout_index)].asset.empty();
        p.asset = named ? std::string_view(w.layout.breakables[idx(b.layout_index)].asset) : own;
        p.standin = named ? own : std::string_view();
        p.role = PlayPartRole::Prop;
        p.owner = i;
        p.pos = st::Vec3{cx, b.box.lo.y, plane_z};
        st::Vec3 lo;
        st::Vec3 hi;
        play_part_box(d, own, lo, hi);
        const float sx = (b.box.hi.x - b.box.lo.x) / st::max_of(0.01f, b.kind == st::BreakableKind::Crate ? 0.77f : hi.x - lo.x);
        const float sy = (b.box.hi.y - b.box.lo.y) / st::max_of(0.01f, b.kind == st::BreakableKind::Crate ? 0.76f : hi.y - lo.y);
        // a crate and a niche's piece keep their depth to their width; a slab of floor keeps its own depth
        p.scale = st::Vec3{sx, sy, b.kind == st::BreakableKind::CrackedFloor ? 1.0f : sx};
        p.flash = st::clamp01(static_cast<float>(b.flash_left) / 3.0f);
        o.part(p);
    }
    for (std::int32_t i = 0; i < w.bulb_count; ++i) {
        const st::PogoBulb& b = w.bulbs[idx(i)];
        if (!b.used) continue;
        if (!o.inside(b.at.x)) {
            ++v.culled;
            continue;
        }
        PlayPart p;
        p.id = 760 + i;
        p.asset = "pk_prop_pogo_bulb";
        p.role = PlayPartRole::Prop;
        p.owner = i;
        // its origin is the hang point, the glass 1.2 m under it; it swings after a bounce
        const float swing = b.swing_left > 0 ? 14.0f * std::sin(static_cast<float>(b.swing_left) * 0.25f) *
                                                   (static_cast<float>(b.swing_left) / 60.0f)
                                             : 0.0f;
        p.pos = st::Vec3{b.at.x, b.at.y + 1.2f, plane_z};
        p.roll_deg = swing;
        const Quat q = q_roll(swing);
        p.rot = {q.x, q.y, q.z, q.w};
        o.part(p);
        // its light stays in its glass: q_roll turns the glass (1.2 m under the hang point) to +sin, so the glow goes there
        // too (it went to -sin, 0.5 m off the glass at the swing's height: found on chapter I's work lamps, stage 2b's merge)
        o.glow(800 + i, st::Vec3{b.at.x + 1.2f * std::sin(swing * rad), b.at.y + 1.2f - 1.2f * std::cos(swing * rad), plane_z - 0.2f}, 0.42f,
               1.0f, 0.78f, 0.40f, 5.0f);
    }
    const PlayChapter& ch = play.chapter();
    const st::LokumWorld& lw = play.lokum_world();
    for (std::size_t i = 0; i < lw.plates.size() && i < 32u; ++i) {
        const st::LokumPlate& pl = lw.plates[i];
        const float cx = 0.5f * (pl.box.lo.x + pl.box.hi.x);
        if (!o.inside(cx)) {
            ++v.culled;
            continue;
        }
        PlayPart p;
        p.id = 800 + static_cast<std::int32_t>(i);
        p.asset = "pk_prop_weight_plate";
        p.role = PlayPartRole::Prop;
        p.owner = static_cast<std::int32_t>(i);
        p.pos = st::Vec3{cx, pl.box.hi.y - 0.08f - (pl.held ? 0.04f : 0.0f), plane_z};   // pressed when he sits on it
        const float s = (pl.box.hi.x - pl.box.lo.x) / 1.2f;
        p.scale = st::Vec3{s, 1.0f, 1.0f};
        o.part(p);
    }
    for (std::int32_t gi = 0; gi < play.geometry_count() && gi < 64; ++gi) {
        const PlayGeometry& g = play.geometry(gi);
        if (g.def < 0) continue;   // gates and cracked floors are drawn elsewhere (the floor is the chapter's own)
        const PlayGeometryDef& gd = ch.geometry[idx(g.def)];
        const float cx = 0.5f * (g.shape.a.x + g.shape.b.x);
        if (!o.inside(cx)) {
            ++v.culled;
            continue;
        }
        PlayPart p;
        p.id = 840 + gi;
        p.role = PlayPartRole::Prop;
        p.owner = gi;
        const st::Vec2 lo = g.shape.a.y <= g.shape.b.y ? g.shape.a : g.shape.b;
        const float len = st::length(g.shape.b - g.shape.a);
        if (g.kind == PlayGeometryKind::Platform) {
            // a gear 2.4 m across walked on its top; it turns about its upright axis (a turning one with its path)
            p.asset = "pk_prop_gear_platform";
            const float s = len / 2.4f;
            p.pos = st::Vec3{cx, 0.5f * (g.shape.a.y + g.shape.b.y), plane_z};
            p.scale = st::Vec3{s, 1.0f, s};
            p.yaw_deg = gd.path == PlayPath::Line ? static_cast<float>(now % 720u) * 0.5f
                                                  : static_cast<float>(now % static_cast<std::uint32_t>(st::max_of(2, gd.period_steps))) /
                                                        static_cast<float>(st::max_of(2, gd.period_steps)) * 360.0f;
        } else if (g.kind == PlayGeometryKind::Door || g.kind == PlayGeometryKind::Wall) {
            // a leaf standing on its hinge at its foot (3 m long); open: swung down flat away from the street's start
            p.asset = "pk_prop_plate_door";
            p.pos = st::Vec3{lo.x, lo.y, plane_z};
            p.scale = st::Vec3{1.0f, len / 3.0f, 1.0f};
            p.roll_deg = g.there ? 0.0f : -90.0f;
        } else if (g.kind == PlayGeometryKind::Bridge) {
            // the same leaf lying along it from its west end; not there: raised (a drawbridge up)
            p.asset = "pk_prop_plate_door";
            const st::Vec2 west = g.shape.a.x <= g.shape.b.x ? g.shape.a : g.shape.b;
            p.pos = st::Vec3{west.x, west.y, plane_z};
            p.scale = st::Vec3{1.0f, len / 3.0f, 1.0f};
            p.roll_deg = g.there ? -90.0f : 0.0f;
        } else {
            continue;
        }
        const Quat q = q_ypr(p.yaw_deg, p.pitch_deg, p.roll_deg);
        p.rot = {q.x, q.y, q.z, q.w};
        o.part(p);
        // stage 2b's request: a swinging platform (an arc: IV's pendulum, III's bell) hangs from its pivot on a rod, drawn
        // from the pivot to the platform's middle (pk_prop_pendulum_rod: 1 m hanging down from its origin, scaled to the
        // rod's length and turned about the pivot; a stand-in until its piece exists). Presentation only.
        if (g.kind == PlayGeometryKind::Platform && gd.path == PlayPath::Arc) {
            const float dx = cx - gd.centre.x;
            const float dy = 0.5f * (g.shape.a.y + g.shape.b.y) - gd.centre.y;
            const float rod = std::sqrt(dx * dx + dy * dy);
            if (rod > 0.05f) {
                PlayPart r;
                r.id = 1000 + gi;
                r.asset = "pk_prop_pendulum_rod";
                r.role = PlayPartRole::Prop;
                r.owner = gi;
                r.pos = st::Vec3{gd.centre.x, gd.centre.y, plane_z};
                r.scale = st::Vec3{1.0f, rod, 1.0f};
                r.roll_deg = std::atan2(dx, -dy) / rad;   // its hanging end (-Y) turned to the platform
                const Quat rq = q_roll(r.roll_deg);
                r.rot = {rq.x, rq.y, rq.z, rq.w};
                o.part(r);
            }
        }
    }
    const st::StrikeWorld& sw = lab.world();
    for (std::size_t i = 0; i < ch.ground_lamps.size() && i < 64u; ++i) {
        for (const st::StrikeLamp& l : sw.lamps) {
            if (l.id != ch.ground_lamps[i]) continue;
            if (!o.inside(l.flame.x)) {
                ++v.culled;
                break;
            }
            PlayPart p;
            p.id = 920 + static_cast<std::int32_t>(i);
            p.asset = "pk_prop_ground_lamp";
            p.role = PlayPartRole::Prop;
            p.owner = static_cast<std::int32_t>(i);
            p.pos = st::Vec3{l.flame.x, l.flame.y - 0.45f, plane_z};   // its port (light_port) 0.45 m up
            o.part(p);
            break;
        }
    }
    // ---- Lokum (design 9): his pose; the candle is light ----
    if (play.lokum_on()) {
        st::LokumView lv;
        st::lokum_view(play.lokum(), play.lokum_tuning(), lv);
        PlayLokum& L = v.lokum;
        L.feet = lv.feet;
        L.facing = lv.facing;
        L.withdraw = lv.withdraw;
        L.walk = lv.walk;
        L.golden = lv.golden;
        L.golden_ready = lv.golden_ready;
        L.candle_lit = lv.candle_lit;
        L.candle_hour = lv.candle_hour;
        L.trail = lv.trail;
        switch (lv.mode) {
            case st::LokumMode::Follow:
            case st::LokumMode::Hurry: L.pose = PlayLokumPose::Walk; break;
            case st::LokumMode::Wait: L.pose = PlayLokumPose::Wait; break;
            case st::LokumMode::Withdraw:
            case st::LokumMode::Stopped: L.pose = PlayLokumPose::Withdrawn; break;
            case st::LokumMode::Slide: L.pose = PlayLokumPose::Sliding; break;
            case st::LokumMode::OnPlate: L.pose = PlayLokumPose::OnPlate; break;
            case st::LokumMode::Hidden: L.pose = PlayLokumPose::Hidden; break;
        }
        L.shown = lv.visible && L.pose != PlayLokumPose::Hidden;
        if (L.pose == PlayLokumPose::Sliding) L.spin_deg = static_cast<float>(play.lokum().mode_steps % 60) * 12.0f;
        if (L.shown && o.inside(L.feet.x)) {
            PlayPart p;
            p.id = 430;
            p.asset = "pk_lokum_tortoise";
            p.role = PlayPartRole::Lokum;
            const float bob = L.pose == PlayLokumPose::Walk ? 0.016f * std::fabs(std::sin(2.0f * pi * L.walk)) : 0.0f;
            const float waddle = L.pose == PlayLokumPose::Walk ? 3.2f * std::sin(2.0f * pi * L.walk) : 0.0f;
            // REWORK 3.4: Lokum at 0.80 x; the shell's three-quarter yaw (72 degrees toward the camera); withdrawn, he
            // sinks into his shell (a squash: his head and legs in)
            const float squash = 1.0f - 0.18f * L.withdraw;
            p.pos = st::Vec3{L.feet.x, L.feet.y + bob - 0.03f * L.withdraw, plane_z + 0.14f};
            p.yaw_deg = (L.facing >= 0 ? -72.0f : 72.0f) + L.spin_deg;
            p.roll_deg = waddle;
            p.scale = st::Vec3{0.8f, 0.8f * squash, 0.8f};
            p.flash = L.golden;
            p.tint_r = 1.0f;
            p.tint_g = 0.80f;
            p.tint_b = 0.30f;
            p.tint = 0.6f * L.golden;
            const Quat q = q_ypr(p.yaw_deg, 0.0f, p.roll_deg);
            p.rot = {q.x, q.y, q.z, q.w};
            o.part(p);
            if (L.candle_lit && L.withdraw < 0.5f) {
                float r = 1.0f;
                float g = 0.7f;
                float b = 0.3f;
                hour_rgb(L.candle_hour, r, g, b);
                const st::Vec3 c{L.feet.x, L.feet.y + 0.8f * 0.46f + bob, plane_z + 0.10f};
                o.glow(360, c, 0.27f, r, g, b, 9.0f);
                o.light(1, st::Vec3{c.x, c.y + 0.08f, c.z - 0.1f}, r, g, b, 3.0f, 2.9f);
            }
            if (L.trail) {
                float r = 1.0f;
                float g = 0.7f;
                float b = 0.3f;
                hour_rgb(L.candle_hour, r, g, b);
                for (std::int32_t k = 0; k < 5; ++k) {
                    const float back = 0.35f * static_cast<float>(k + 1) * static_cast<float>(-L.facing);
                    o.glow(361 + k, st::Vec3{L.feet.x + back, L.feet.y + 0.18f, plane_z + 0.05f}, 0.22f - 0.03f * static_cast<float>(k), r, g,
                           b, 8.0f * (1.0f - 0.18f * static_cast<float>(k)), 0.0f, 0.0f);
                }
            }
            if (L.golden > 0.0f) {
                o.glow(366, st::Vec3{L.feet.x, L.feet.y + 0.3f, plane_z}, 1.1f, 1.0f, 0.80f, 0.32f, 9.0f * L.golden);
            }
        } else if (L.shown) {
            ++v.culled;
        }
    }
    // ---- her slash (REWORK 12: 120 ms along the strike, the staff's level its colour), her aura ----
    st::CombatView cv;
    st::combat_view(w, play.her(), d, play.mods(), cv);
    const st::HerView& hv = cv.her;
    if (hv.slash > 0.0f && hv.move != st::StrikeMove::None) {
        PlaySlash& s = v.slashes[0];
        s = PlaySlash{};
        s.move = hv.move;
        s.steps = d.her.slash_steps;
        s.age = static_cast<std::int32_t>(std::lround(hv.slash * static_cast<float>(s.steps)));
        s.centre = st::Vec3{body.pos.x, body.pos.y + lab.strike_numbers().shoulder_height, plane_z - 0.1f};
        const st::MoveTuning& mt = st::move_tuning(d.moves, hv.move);
        float reach = mt.box.x1;
        float angle = 0.0f;
        switch (hv.move) {
            case st::StrikeMove::UpSlash: angle = 90.0f; reach = mt.box.y1 - lab.strike_numbers().shoulder_height; break;
            case st::StrikeMove::Pogo: angle = -90.0f; reach = lab.strike_numbers().shoulder_height - mt.box.y0; break;
            case st::StrikeMove::Combo2: angle = 8.0f; s.mirrored = true; break;
            case st::StrikeMove::Combo3: angle = -12.0f; break;
            case st::StrikeMove::AirSlash: angle = -4.0f; break;
            default: angle = -6.0f; break;
        }
        reach += play.mods().reach_add;
        if (hv.slash_facing < 0) {
            angle = 180.0f - angle;
            s.mirrored = !s.mirrored;
        }
        s.angle_deg = angle;
        s.scale = st::max_of(0.4f, reach) / 1.75f;
        s.staff_level = hv.staff_level;
        rgb_of_hex(staff_tint(hv.staff_level), s.r, s.g, s.b);
        s.landed = hv.slash_landed;
        v.slash_count = 1;
        PlayPart p;
        p.id = 600;
        p.asset = "pk_fx_slash_arc";
        p.role = PlayPartRole::Slash;
        p.pos = s.centre;
        p.roll_deg = s.angle_deg;
        p.pitch_deg = s.mirrored ? 180.0f : 0.0f;
        p.scale = st::Vec3{s.scale, s.scale, 1.0f};
        p.tint_r = s.r;
        p.tint_g = s.g;
        p.tint_b = s.b;
        p.tint = 1.0f;
        p.fade = 1.0f - st::smoothstep(0.55f, 1.0f, hv.slash);
        p.flash = s.landed ? 0.5f : 0.0f;
        const Quat q = q_ypr(0.0f, p.pitch_deg, p.roll_deg);
        p.rot = {q.x, q.y, q.z, q.w};
        o.part(p);
    }
    if (hv.aura) {
        o.glow(370, st::Vec3{body.pos.x, body.pos.y + 0.7f, plane_z + 0.05f}, 1.3f, 1.0f, 0.78f, 0.30f,
               5.0f + 1.5f * std::sin(static_cast<float>(clock) * 0.12f), 1.7f);
    }
    // ---- rings and the hits' sparks from the fight's recent events (held by a hit-stop as the fight is) ----
    std::int32_t ring_id = 0;
    std::int32_t spark_id = 0;
    for (const PlayFx& f : play.fx()) {
        if (f.kind == PlayFxKind::None) continue;
        const std::uint32_t age = now - f.step;
        if (f.kind == PlayFxKind::LampRing || f.kind == PlayFxKind::Parry || f.kind == PlayFxKind::Slam || f.kind == PlayFxKind::Reflect) {
            const std::uint32_t life = f.kind == PlayFxKind::LampRing ? 30u : 20u;
            if (age >= life || v.ring_count >= play_view_max_rings) continue;
            const float k = static_cast<float>(age) / static_cast<float>(life);
            PlayRing& r = v.rings[idx(v.ring_count)];
            r.kind = f.kind == PlayFxKind::LampRing ? PlayRingKind::LampRing
                     : f.kind == PlayFxKind::Parry  ? PlayRingKind::Parry
                     : f.kind == PlayFxKind::Slam   ? PlayRingKind::Slam
                                                    : PlayRingKind::Reflect;
            r.at = st::Vec3{f.at.x, f.at.y, plane_z};
            r.radius = st::max_of(0.15f, f.size * std::sqrt(k));
            r.fade = 1.0f - k;
            ++v.ring_count;
            if (o.inside(f.at.x)) {
                PlayPart p;
                p.id = 610 + ring_id;
                p.asset = "pk_fx_shock_ring";
                p.role = PlayPartRole::Ring;
                // a lamp's ring and a parry's stand in the play plane (seen whole: pitched -90 degrees to face the camera);
                // a slam's lies on the floor
                p.pos = r.at;
                p.pitch_deg = f.kind == PlayFxKind::Slam ? 0.0f : -90.0f;
                p.scale = st::Vec3{r.radius, r.radius, r.radius};
                p.fade = r.fade;
                p.tint_r = 1.0f;
                p.tint_g = f.kind == PlayFxKind::Parry ? 0.95f : 0.82f;
                p.tint_b = f.kind == PlayFxKind::Parry ? 0.85f : 0.45f;
                p.tint = 0.5f;
                const Quat q = q_ypr(0.0f, p.pitch_deg, 0.0f);
                p.rot = {q.x, q.y, q.z, q.w};
                o.part(p);
            }
            ++ring_id;
            continue;
        }
        // a hit or a kill: a few sparks and ash along the blow's direction (5.2), gone in 0.15 s; a foe breaking: ash
        const std::uint32_t life = f.kind == PlayFxKind::FoeDied ? 42u : 18u;
        if (age >= life) continue;
        const float k = static_cast<float>(age) / static_cast<float>(life);
        const std::int32_t n = f.kind == PlayFxKind::Hit ? 3 : 5;
        const float dir = std::atan2(f.dir.y, f.dir.x);
        for (std::int32_t j = 0; j < n; ++j) {
            const float spread = (static_cast<float>(j) - 0.5f * static_cast<float>(n - 1)) * 0.35f;
            const float a = f.kind == PlayFxKind::FoeDied ? (static_cast<float>(j) * 2.0f * pi / static_cast<float>(n)) : dir + spread;
            const float dist = (f.kind == PlayFxKind::FoeDied ? 0.5f : 0.9f) * k;
            const st::Vec3 at{f.at.x + std::cos(a) * dist, f.at.y + std::sin(a) * dist + (f.kind == PlayFxKind::FoeDied ? 0.3f * k : 0.0f),
                              plane_z - 0.3f};
            if (f.kind == PlayFxKind::FoeDied) {
                o.glow(420 + spark_id, at, 0.10f, 0.95f, 0.70f, 0.42f, 5.0f * (1.0f - k));
            } else {
                o.glow(420 + spark_id, at, 0.16f, 1.0f, 0.86f, 0.55f, 9.0f * (1.0f - k), 0.04f, a / rad);
            }
            ++spark_id;
        }
    }
    // ---- the HUD's numbers ----
    PlayHud& hud = v.hud;
    hud.shown = true;
    hud.flames = hv.flames;
    hud.max_flames = hv.max_flames;
    hud.energy = hv.energy;
    hud.focus = hv.focus;
    hud.aura = hv.aura;
    hud.fade = hv.fade;
    hud.kneel = hv.kneel;
    hud.slow = w.slow_left > 0;
    hud.sparks = play.gear().wallet.sparks;
    hud.cores = play.gear().wallet.cores;
    hud.fragments = play.gear().wallet.fragments;
    hud.fragments_per_core = play.gear_tuning().fragments_per_core;
    if (play.sparks_changed_at() > 0u && now - play.sparks_changed_at() < static_cast<std::uint32_t>(play_view_sparks_steps)) {
        hud.sparks_shown = true;
        const float left = static_cast<float>(static_cast<std::uint32_t>(play_view_sparks_steps) - (now - play.sparks_changed_at()));
        hud.sparks_alpha = st::clamp01(left / 60.0f);
    }
    std::int32_t subject = -1;
    // the key's pill shows only when E would act: she stands and her light is not out (LabPlay's E has the same test,
    // so a jump past a door does not flash it)
    const bool can_interact = st::body_grounded(body) && play.her().act != st::HerAct::LightOut;
    hud.prompt.interact = can_interact ? play.interact_now(body, &subject) : PlayInteract::None;
    hud.prompt.subject = subject;
    hud.prompt.at = st::Vec3{body.pos.x, body.pos.y + 2.05f, plane_z};
    if (hud.prompt.interact == PlayInteract::Ring) {
        const PlayBell& b = play.region_def(play.region()).bell;
        hud.prompt.at = st::Vec3{b.at.x, b.at.y + 0.6f, plane_z};
    } else if ((hud.prompt.interact == PlayInteract::Enter || hud.prompt.interact == PlayInteract::Room) && subject >= 0 &&
               static_cast<std::size_t>(subject) < ch.seams.size()) {
        const PlaySeam& s = ch.seams[idx(subject)];
        hud.prompt.at = st::Vec3{s.at.x, s.at.y + 2.6f, plane_z};
    } else if (hud.prompt.interact == PlayInteract::Talk && ch.townsperson.present) {
        hud.prompt.at = st::Vec3{ch.townsperson.x, body.pos.y + 2.05f, plane_z};
    }
    const PlayTownsperson& t = ch.townsperson;
    hud.prompt.forge = play.forge_lamp() >= 0 || (t.present && std::fabs(t.x - body.pos.x) <= t.talk_range && play.region_def(play.region()).seam.empty());
    // the help strip: the moment's lines (the director's ruling, 2026-12-01)
    help_strip(play, body, d, hud);
}

}  // namespace view_detail

void play_view(const FeelLab& lab, PlayView& view) { view_detail::build_view(lab, view); }

// ---- the forge's panel and the help strip ----

namespace view_detail {

void split_line(std::string_view text, bool english_only, std::string& tr, std::string& en) {
    tr.clear();
    en.clear();
    if (english_only) {
        en = std::string(text);
        return;
    }
    const std::string_view sep = " \xC2\xB7 ";   // " <middle dot> " joins the two languages (gear.json's rule)
    const std::size_t at = text.find(sep);
    if (at == std::string_view::npos) {
        tr = std::string(text);
        return;
    }
    tr = std::string(text.substr(0, at));
    en = std::string(text.substr(at + sep.size()));
}

void add_line(std::vector<PlayLine>& out, PlayLineRole role, std::string_view text, bool english_only, bool can_act = true) {
    if (text.empty()) return;
    PlayLine l;
    l.role = role;
    l.can_act = can_act;
    split_line(text, english_only, l.tr, l.en);
    out.push_back(l);
}

}  // namespace view_detail

void play_forge_lines(const st::ForgePage& page, std::vector<PlayLine>& out) {
    out.clear();
    if (!page.open) return;
    const bool en = page.language == st::ForgeLanguage::English;
    view_detail::add_line(out, PlayLineRole::Title, page.title, en);
    view_detail::add_line(out, PlayLineRole::Wallet, page.wallet, en);
    view_detail::add_line(out, PlayLineRole::Slots, page.slots, en);
    for (std::size_t i = 0; i < page.rows.size(); ++i) {
        const st::ForgeRow& r = page.rows[i];
        const bool selected = static_cast<std::int32_t>(i) == page.selected;
        view_detail::add_line(out, selected ? PlayLineRole::RowSelected : PlayLineRole::Row, r.name, en, r.can_act);
        view_detail::add_line(out, PlayLineRole::Detail, r.sentence, en, r.can_act);
        std::string level_price = r.level;
        if (!r.price.empty()) {
            // the level and the price on one detail line, each language with its own (the price "TR <middle dot> EN" too)
            std::string ltr;
            std::string len;
            std::string ptr;
            std::string pen;
            view_detail::split_line(r.level, en, ltr, len);
            view_detail::split_line(r.price, en, ptr, pen);
            PlayLine l;
            l.role = PlayLineRole::Detail;
            l.can_act = r.can_act;
            l.tr = ltr.empty() ? ptr : (ptr.empty() ? ltr : ltr + ", " + ptr);
            l.en = len.empty() ? pen : (pen.empty() ? len : len + ", " + pen);
            if (!l.tr.empty() || !l.en.empty()) out.push_back(l);
        } else {
            view_detail::add_line(out, PlayLineRole::Detail, level_price, en, r.can_act);
        }
        view_detail::add_line(out, PlayLineRole::Detail, r.next, en, r.can_act);
        view_detail::add_line(out, PlayLineRole::Detail, r.state, en, r.can_act);
        if (selected && !r.can_act) view_detail::add_line(out, PlayLineRole::Reason, r.reason, en, false);
    }
    view_detail::add_line(out, PlayLineRole::Help, page.help, en);
}

std::string_view play_help_why_name(PlayHelpWhy w) {
    switch (w) {
        case PlayHelpWhy::Start: return "start";
        case PlayHelpWhy::FoeNear: return "foe_near";
        case PlayHelpWhy::Taught: return "taught";
        case PlayHelpWhy::EnergyReady: return "energy";
        case PlayHelpWhy::LokumTask: return "lokum_task";
        case PlayHelpWhy::AtLamp: return "at_lamp";
        case PlayHelpWhy::AtTownsperson: return "at_townsperson";
    }
    return "?";
}

void play_help_lines(std::vector<PlayLine>& out) {
    out.clear();
    // design 2 (the owner's one layout): Turkish first, English under it; only Turkish and English Latin and the em dash
    struct Pair {
        const char* tr;
        const char* en;
    };
    static constexpr Pair lines[] = {
        {"A / D \xE2\x80\x94 ko\xC5\x9F", "A / D \xE2\x80\x94 run"},
        {"Bo\xC5\x9Fluk \xE2\x80\x94 z\xC4\xB1pla, havada bir kez daha", "Space \xE2\x80\x94 jump, once more in the air"},
        {"Sol t\xC4\xB1k \xE2\x80\x94 vur (W ile yukar\xC4\xB1, havada S ile a\xC5\x9F" "a\xC4\x9F\xC4\xB1)",
         "Left click \xE2\x80\x94 strike (with W up, in the air with S down)"},
        {"Sol Shift \xE2\x80\x94 at\xC4\xB1l", "Left Shift \xE2\x80\x94 dash"},
        {"Sa\xC4\x9F t\xC4\xB1k \xE2\x80\x94 kapak, bas\xC4\xB1l\xC4\xB1 tut: s\xC3\xB6nd\xC3\xBCr",
         "Right click \xE2\x80\x94 cap, hold: put out"},
        {"F bas\xC4\xB1l\xC4\xB1 \xE2\x80\x94 odaklan, bir alev", "F held \xE2\x80\x94 focus, one flame"},
        {"R \xE2\x80\x94 g\xC3\xBCne\xC5\x9F hilali", "R \xE2\x80\x94 sun-crescent wave"},
        {"Q \xE2\x80\x94 Lokum: kabu\xC4\x9Fu g\xC3\xB6nder, geri \xC3\xA7" "a\xC4\x9F\xC4\xB1r",
         "Q \xE2\x80\x94 Lokum: send the shell, call him back"},
        {"E \xE2\x80\x94 konu\xC5\x9F, gir, \xC3\xA7" "al", "E \xE2\x80\x94 talk, enter, ring"},
        {"Tab \xE2\x80\x94 kitap; U \xE2\x80\x94 at\xC3\xB6lye (yanan bir fenerde)", "Tab \xE2\x80\x94 the book; U \xE2\x80\x94 the forge (at a lit lamp)"},
        {"Esc \xE2\x80\x94 duraklat", "Esc \xE2\x80\x94 pause"},
    };
    for (const Pair& p : lines) {
        PlayLine l;
        l.role = PlayLineRole::Help;
        l.tr = p.tr;
        l.en = p.en;
        out.push_back(l);
    }
}

}  // namespace stdemo
