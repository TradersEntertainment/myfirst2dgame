// st_rig.h - puppet rig and clip data (TECH_SPEC 6.2): rigs/<id>.json, clips/<id>.json.
// Owner: M2. Formats: DATA_FORMATS.md 4.1 "Rig" and 4.2 "Clips".
//
// A puppet is a skeleton of joints (rest transform local to the parent, scene axes, metres;
// the puppet faces -Z, the camera, at yaw 0) with rigid mesh parts attached to joints. No
// skinning: joints overlap as ball joints by design.
#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "st_math.h"
#include "st_platform.h"
#include "st_types.h"

namespace st {

struct RigJoint {
    std::string name;
    Index parent = no_index;     // parents precede children
    Xform rest;                  // local to parent, scene axes, metres (scale is always 1)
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
    std::string name;            // "hand_r", "hand_l", "back", "head_top", "lantern", "hip"
    Index joint = no_index;
    Xform local;
};

struct SpringChain {
    std::string name;            // "braid", "poncho_hem", "tail", "lantern"
    std::vector<Index> joints;   // root to tip; each joint's parent is the previous one
    float stiffness = 60.0f;     // omega^2 (1/s^2): how hard the chain pulls back to the pose
    float damping = 0.5f;        // damping ratio (1 = critical)
    float gravity = 1.0f;        // extra sag: 1 = 2 m/s^2 beyond the authored pose
    float wind = 0.3f;           // response to SkyView::wind (acceleration = wind * this)
    float limit_deg = 45.0f;     // max deviation from the animated pose
};

struct LookSpec {
    Index head = no_index;       // no_index = no procedural look-at
    Index neck = no_index;
    float max_yaw_deg = 60.0f;   // joint limits of the combined neck + head turn
    float max_pitch_deg = 30.0f;
    float neck_share = 0.35f;    // part of the rotation taken by the neck
    float speed = 6.0f;          // smoothing rate (1/s)
};

struct BreathSpec {
    Index joint = no_index;      // no_index = no breathing
    float amplitude = 0.01f;     // part scale amplitude (chest swell); rotation = amplitude * 100 deg
    float rate = 0.25f;          // Hz
};

// "lean": {"joint": "spine", "max": 12}: forward lean from acceleration (Puppet::set_lean).
struct LeanSpec {
    Index joint = no_index;      // no_index = no lean
    float max_deg = 12.0f;
};

struct Rig {
    std::string id;
    std::string clips;           // "clips": clip set id (clips/<id>.json), default = rig id
    std::vector<std::pair<std::string, std::string>> outfit;  // "outfit": default part-set variants
    std::vector<RigJoint> joints;
    std::vector<RigPart> parts;
    std::vector<RigSocket> sockets;
    std::vector<SpringChain> springs;
    LookSpec look;
    BreathSpec breath;
    LeanSpec lean;
    Index upper = no_index;      // "upper": root joint of the upper-body layer mask (default "spine")
    float height = 1.0f;         // metres (informational, culling, bubbles)
    Index joint_index(std::string_view name) const;
    Index socket_index(std::string_view name) const;
    Index part_index(std::string_view name) const;
    // True if joint j is a (or is the) descendant of ancestor.
    bool is_descendant(Index j, Index ancestor) const;
};

struct ClipTrack {
    Index joint = no_index;
    std::vector<Quat> rot;       // one per frame (local rotation, replaces the rest rotation); empty = rest
    std::vector<Vec3> pos;       // optional: one per frame (local translation), else rest
};

struct ClipEvent {
    std::int32_t frame = 0;
    std::string name;            // "footstep_l", "footstep_r", "land", "contact", "chime", ...
};

struct Clip {
    std::string name;
    float fps = 30.0f;
    std::int32_t frames = 1;
    bool loop = true;
    float root_speed = 0.0f;     // m/s of ground travel the clip was authored for (walk sync)
    std::vector<ClipTrack> tracks;
    std::vector<ClipEvent> events;           // sorted by frame
    std::vector<std::int32_t> joint_track;   // per rig joint: index into tracks or -1 (filled by the parser)
    // Looping clips: frames cover one period (frame `frames` == frame 0), duration = frames / fps.
    // One-shot clips end on their last frame: duration = (frames - 1) / fps (0 for one frame).
    float duration() const;
};

struct ClipSet {
    std::string id;
    std::string rig;
    std::vector<Clip> clips;
    // Lookup with variant fallback: "<name>_<variant>" first (e.g. "walk_cold"), then "<name>".
    const Clip* find(std::string_view name, std::string_view variant) const;
};

// Parsers append every problem as "file:line:col: <json path>: message" (warnings carry
// "warning:") to errors and keep going to report as much as possible; they return false when
// there was at least one error (out is then unusable: use the fallbacks below). Strict:
// unknown keys are errors (typo protection). Joints (one root, first; parents before
// children), part/socket joints, spring chains (each joint the child of the previous one,
// one chain per joint), set/variant pairs (unique), outfit choices, quaternions (normalised,
// re-signed into one hemisphere per track; zero is an error), frame counts, track lengths and
// event frames are all validated, so the runtime never has to.
bool parse_rig_json(std::string_view file_name, std::string_view text, Rig& out, std::vector<std::string>& errors);
bool parse_clips_json(std::string_view file_name, std::string_view text, const Rig& rig, ClipSet& out,
                      std::vector<std::string>& errors);

// A one-joint rig with a single box part (asset "tmp_puppet", drawn as a 0.5 m box when the
// asset is missing): what a puppet degrades to when its rig cannot be loaded.
void make_placeholder_rig(std::string_view id, Rig& out);
// Reads rigs/<rig_id>.json and clips/<rig.clips>.json through the loader and parses both.
// Never fails hard: an unreadable / invalid rig becomes make_placeholder_rig (rig_id), and
// unreadable / invalid clips an empty set (the rest pose; Puppet logs missing clips once).
// Problems are appended to errors. Returns true only when both files loaded cleanly.
bool load_puppet_data(const FileLoader& loader, std::string_view rig_id, Rig& rig, ClipSet& clips,
                      std::vector<std::string>& errors);

// Clip names the code requests that a clip set lacks (variant-aware; for st_sim --check-clips).
void missing_clips(const ClipSet& clips, const std::string_view* names, std::size_t count, std::string_view variant,
                   std::vector<std::string>& out);

}  // namespace st
