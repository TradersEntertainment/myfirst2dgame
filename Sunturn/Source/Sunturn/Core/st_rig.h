// st_rig.h - puppet rig and clip data (TECH_SPEC 6.2): rigs/<id>.json, clips/<id>.json.
// Owner: M2. Formats: DATA_FORMATS.md "Rig" and "Clips".
#pragma once

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "st_math.h"
#include "st_types.h"

namespace st {

struct RigJoint {
    std::string name;
    Index parent = no_index;     // parents precede children
    Xform rest;                  // local to parent, scene axes, metres
};

// A rigid mesh part on a joint. Parts with a non-empty set are alternatives: only the part
// whose variant equals the puppet's active variant for that set is visible ("hat": "straw").
struct RigPart {
    std::string name;
    Index joint = no_index;
    std::string asset;
    Xform local;
    std::string set;
    std::string variant;
};

struct RigSocket {
    std::string name;            // "hand_r", "hand_l", "back", "head_top", "lantern"
    Index joint = no_index;
    Xform local;
};

struct SpringChain {
    std::string name;            // "braid", "poncho_hem", "tail", "lantern"
    std::vector<Index> joints;   // root to tip; each joint's rotation is driven
    float stiffness = 60.0f;     // omega^2-like (1/s^2)
    float damping = 0.5f;        // damping ratio
    float gravity = 1.0f;        // 0..1 how much the chain hangs
    float wind = 0.3f;           // response to SkyView::wind
    float limit_deg = 45.0f;     // max deviation from the animated pose
};

struct LookSpec {
    Index head = no_index;
    Index neck = no_index;
    float max_yaw_deg = 60.0f;
    float max_pitch_deg = 30.0f;
    float neck_share = 0.35f;    // part of the rotation taken by the neck
    float speed = 6.0f;          // smoothing rate (1/s)
};

struct BreathSpec {
    Index joint = no_index;
    float amplitude = 0.01f;     // scale amplitude
    float rate = 0.25f;          // Hz
};

struct Rig {
    std::string id;
    std::vector<RigJoint> joints;
    std::vector<RigPart> parts;
    std::vector<RigSocket> sockets;
    std::vector<SpringChain> springs;
    LookSpec look;
    BreathSpec breath;
    float height = 1.0f;         // metres (informational, culling, bubbles)
    Index joint_index(std::string_view name) const;
    Index socket_index(std::string_view name) const;
};

struct ClipTrack {
    Index joint = no_index;
    std::vector<Quat> rot;       // one per frame (local rotation, replaces the rest rotation)
    std::vector<Vec3> pos;       // optional: one per frame (local translation), else rest
};

struct ClipEvent {
    std::int32_t frame = 0;
    std::string name;            // "footstep_l", "footstep_r", "bell", "blink", ...
};

struct Clip {
    std::string name;
    float fps = 30.0f;
    std::int32_t frames = 1;
    bool loop = true;
    float root_speed = 0.0f;     // m/s of ground travel the clip was authored for (walk sync)
    std::vector<ClipTrack> tracks;
    std::vector<ClipEvent> events;
    float duration() const { return static_cast<float>(frames) / fps; }
};

struct ClipSet {
    std::string id;
    std::string rig;
    std::vector<Clip> clips;
    // Lookup with variant fallback: "<name>_<variant>" first (e.g. "walk_cold"), then "<name>".
    const Clip* find(std::string_view name, std::string_view variant) const;
};

bool parse_rig_json(std::string_view file_name, std::string_view text, Rig& out, std::vector<std::string>& errors);
bool parse_clips_json(std::string_view file_name, std::string_view text, const Rig& rig, ClipSet& out,
                      std::vector<std::string>& errors);

}  // namespace st
