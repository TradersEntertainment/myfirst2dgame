// st_anim.h - puppet animation runtime: sample, cross-fade and layer clips, procedural
// look-at, breathing, lean, spring chains, optional 12 fps quantisation ("on twos"), part sets
// with run-time swaps, per-part emissive/scale, clip events, and one scene-space transform per
// part. Owner: M2. Data: st_rig.h (DATA_FORMATS 4.1 / 4.2).
//
// ---------------------------------------------------------------- clip-name contract
// Code-driven puppets request clips by name (CORE_ARCHITECTURE 8). Lookup is variant-aware:
// "<name>_<variant>" first (variant "cold" in snow chapters, Puppet::set_variant), then
// "<name>". A missing base-layer clip falls back to "idle" (logged once per name); a missing
// "idle" leaves the rest pose. Upper-layer clips never fall back (the layer just stays off).
// st_player.h holds the lists as code (st_sim --check-clips uses them):
//   Lale  (player_clip_names): idle idle_hum idle_look walk hurry turn start stop hop
//         carry_idle carry_walk carry_hurry carry2_idle carry2_walk reach reach_low reach_high
//         pick_up put_down give push pull_hold crank astrolabe_raise astrolabe_hold
//         astrolabe_turn astrolabe_lower stairs_up stairs_down ladder door_enter sit ride_stand
//         ride_sit call point light_taper wave nod shake_head cheer paint
//   Lokum (companion_clip_names): idle walk trot turn hide hidden unhide crane sleep wake
//         stretch sit push pack_ride hop_off ride_sit light_offer
//   New for "the hour in the light" (docs/design/CORE_DELTA.md, M2; to be added to the
//   st_player.h lists by M3 when the kindling code lands; the stick clips already have them):
//   Lale  kneel_kindle_match kneel_kindle_lens blow_lantern pinch_taper reach_up_lamp
//   Lokum settle_bloom rise_lower flame_sneeze crane_flicker
// Suggested layering: locomotion (idle/walk/hurry/stairs/ladder/ride) on the base layer;
// carry_*, astrolabe_*, reach*, give, point, pinch_taper on the upper layer (mask root = rig
// "upper", default joint "spine"), so Lale can walk while she holds the astrolabe; kneel_* and
// sit/sleep are full-body base clips.
// Clip events the code listens to: footstep_l, footstep_r, land, contact, chime, ratchet,
// bell, call (others are forwarded to audio as "<rig>_<event>" if such a sound exists).
// Rig sockets the code uses: hand_r, hand_l, back, head_top, lantern, hip.
// Part sets: hat (straw, cold); glass (the lantern glass shows the band of the flame's hour,
// MECHANIC R7.2: night predawn dawn day sunset blue evening) - swap at run time with
// set_outfit("glass", band_id); the flame part's size follows the reach (set_part_scale).
//
// ---------------------------------------------------------------- evaluation order (update)
//  1. advance layer clocks (speed, loop wrap / one-shot clamp), collect crossed events
//  2. base layer: rest pose overridden by the base clip's tracks; during a cross-fade the
//     previous clip (still playing) or a frozen snapshot (fade interrupted) is slerped in
//  3. upper layer over the mask joints (tracked joints only), blended by its weight
//  4. model-space additives: lean (lean joint), breathing (breath joint), look-at (neck,
//     head; yaw/pitch clamped to the joint limits, smoothed)
//  5. forward kinematics in model space (relative to the root transform)
//  6. spring chains in world space with fixed 1/240 s sub-steps (implicit spring + damper:
//     stable for any stiffness/damping in the data ranges and any frame dt), driven by root
//     motion, gravity and wind; bone length kept; deviation clamped to the chain's limit;
//     corrections written back as rotations
//  7. parts: world = root * model(joint) * part.local (+ breathing swell on breath parts,
//     x run-time part scale)
// With on_twos the clip sampling time is quantised to 1/12 s; fades, procedural motion and
// springs stay smooth. Rotations change bone directions only: bone lengths are preserved
// unless a clip has "pos" tracks.
// Steady state does not allocate: every buffer is sized in init(); warnings are logged once.
//
// ---------------------------------------------------------------- skinned meshes (joint output)
// Besides one transform per rigid part, the puppet outputs EVERY joint's transform each frame,
// whether or not a part hangs on it (a rig with zero parts loads and animates). Joint order is
// the rig's "joints" order (parents before children, index 0 = the root) and never changes
// while the rig is loaded; names come once from joint_name(i) / Rig::joints[i].name. A platform
// driving a skinned mesh maps each skeleton bone to a joint index by name once at load, then
// every frame calls emit_joints() and sets each bone either to the world (scene space S,
// root/facing applied, springs/look-at/lean included) transform or to the parent-relative one
// (= inverse(world(parent)) * world(joint); for the root it is relative to the puppet root
// transform). Rest pose = the rig's rest transforms, so the mesh must be bound in that pose
// (the puppet faces -Z at yaw 0). Convert to Unreal with to_ue_pos / to_ue_quat (st_coords.h).
#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "st_frame.h"
#include "st_log.h"
#include "st_math.h"
#include "st_rig.h"
#include "st_types.h"

namespace st {

// One clip layer. Layer 0 (base) covers the full body; the upper layer overrides the tracked
// joints under its mask root, blended by weight.
struct ClipLayerState {
    const Clip* clip = nullptr;
    const Clip* prev = nullptr;      // cross-fading from (still advancing)
    float time = 0.0f;               // seconds into clip (unquantised)
    float prev_time = 0.0f;
    float fade = 0.0f;               // remaining fade time
    float fade_total = 0.0f;
    float speed = 1.0f;
    float prev_speed = 1.0f;
    float weight = 1.0f;             // current layer weight (upper layer)
    float target_weight = 1.0f;
    float weight_rate = 0.0f;        // weight units per second
    bool finished = false;           // non-looping clip reached its end
    bool from_snapshot = false;      // fading from a frozen pose (interrupted fade)
    bool fresh = true;               // events at the start frame fire on the next update
};

class Puppet {
public:
    // outfit: (set, variant) pairs overriding the rig's outfit; parts of other variants are
    // hidden. A set with no chosen variant shows its first part. rig and clips must outlive
    // the puppet. All buffers are sized here: update/emit do not allocate.
    void init(const Rig& rig, const ClipSet& clips, const std::vector<std::pair<std::string, std::string>>& outfit,
              std::uint32_t puppet_id);
    void set_log(Log* log) { log_ = log; }           // problems are logged once each
    void set_variant(std::string_view variant);      // clip variant suffix ("cold")
    void set_outfit(std::string_view set, std::string_view variant);  // runtime part swap

    // Base layer: cross-fades to clip name over fade seconds (0 = cut). Unknown names fall back
    // to "idle" (logged once). Re-playing the current looping clip only updates the speed;
    // re-playing a one-shot restarts it. speed < 0 is treated as 0.
    void play(std::string_view clip, float fade, float speed);
    void set_speed(float speed);                     // base clip playback speed
    // Walk sync: speed = ground_speed / clip.root_speed (unchanged if the clip has none).
    void sync_speed(float ground_speed_mps);
    // Upper-body layer over the joints below mask_root ("" = the rig's "upper" joint). The
    // layer weight ramps to weight over fade seconds; weight <= 0 or clip "" fades it out.
    // Unknown clips are logged once and stop the layer (no idle fallback here).
    void play_upper(std::string_view clip, std::string_view mask_root, float fade, float weight);
    void stop_upper(float fade) { play_upper(std::string_view(), std::string_view(), fade, 0.0f); }
    bool finished() const;           // base clip finished (non-looping)
    bool upper_finished() const;     // upper clip finished or no upper clip
    float base_time() const;
    std::string_view base_clip() const;   // "" when none
    std::string_view upper_clip() const;
    float upper_weight() const { return upper_.weight; }
    bool has_clip(std::string_view name) const;

    void set_root(const Xform& world);   // root transform (rail position, facing yaw)
    void set_root_yaw(Vec3 pos, float yaw_deg);  // convenience: keeps the root scale
    const Xform& root() const { return root_; }
    void set_look_target(const Vec3* world_target);  // nullptr = no look-at
    void set_lean(float lean);           // -1..1 forward lean from acceleration (smoothed)
    void set_on_twos(bool on);           // quantise sampled clip time to 12 fps
    void set_part_visible(std::string_view part, bool visible);
    bool part_visible(std::size_t i) const;
    // Active variant of a part set ("" when the set is unknown / has no choice).
    std::string_view outfit_variant(std::string_view set) const;
    // Per-part run-time multipliers (index = rig part index; out of range is ignored):
    // emissive (PuppetPart::emissive, e.g. a flame's glow) and scale (e.g. the flame's size
    // following its reach). Defaults 1.
    void set_part_emissive(std::size_t part, float emissive);
    void set_part_scale(std::size_t part, Vec3 scale);
    float part_emissive(std::size_t part) const;
    Index part_index(std::string_view part) const;
    void reset_springs();                // snap spring chains to the animated pose (teleports)

    // Advances clips, springs (with wind, m/s), breathing. Collects clip events crossed.
    void update(float dt, Vec3 wind);
    // Event names crossed since the last call (footsteps etc.), then clears.
    void drain_events(std::vector<std::string>& out);
    // Same without copies: the events stay valid while the ClipSet lives.
    const std::vector<const ClipEvent*>& pending_events() const { return events_; }
    void clear_events() { events_.clear(); }

    Xform socket_world(std::string_view socket) const;  // root when unknown
    Xform socket_world(Index socket) const;
    Xform joint_world(Index joint) const;                // root when out of range
    Xform joint_model(Index joint) const;                // relative to the root
    Xform part_world(std::size_t part) const;
    // Appends this puppet's parts (world transforms) to parts and fills view. part_assets
    // holds the NameId of part_asset(i) for every part (resolved once by the caller).
    void emit_parts(PuppetView& view, std::vector<PuppetPart>& parts, const std::vector<NameId>& part_assets) const;
    std::size_t part_count() const;
    // ---- joints (skinned meshes): stable rig order, see the header comment.
    std::size_t joint_count() const;
    std::string_view joint_name(std::size_t joint) const;     // "" when out of range
    Index joint_parent(std::size_t joint) const;              // no_index for the root
    Xform joint_local(Index joint) const;                     // parent-relative, this frame
    // Overwrites world (and local when given) with one transform per joint, in rig order.
    // The vectors keep their capacity: no allocation after the first call.
    void emit_joints(std::vector<Xform>& world, std::vector<Xform>* local) const;
    std::string_view part_asset(std::size_t i) const;  // "" when out of range
    const Rig* rig() const { return rig_; }

private:
    using Mask = std::vector<std::uint8_t>;
    struct JointPose {
        Quat rot;
        Vec3 pos;
    };
    struct SpringNode {
        Index joint = no_index;
        Vec3 tip_local;              // bone end in the joint's local frame
        float length = 0.1f;
        std::size_t chain = 0;
        Vec3 p;                      // simulated tip (world)
        Vec3 v;
        Vec3 target_prev;            // animated tip at the previous update (world)
        Vec3 origin_prev;
    };

    const Clip* resolve(std::string_view name, bool fallback_idle);
    void warn_once(std::string_view what, std::string_view name);
    bool part_ok(std::size_t i) const { return rig_ != nullptr && i < rig_->parts.size(); }
    void apply_outfit();
    void build_mask(Index root_joint);
    void start_layer(ClipLayerState& layer, const Clip* clip, float fade, float speed,
                     const std::vector<JointPose>& current, std::vector<JointPose>& snapshot);
    void advance_layer(ClipLayerState& layer, float dt, bool collect);
    void sample(const Clip* clip, float time, std::vector<JointPose>& pose, const Mask* mask) const;
    void eval_layer(const ClipLayerState& layer, const std::vector<JointPose>& under, std::vector<JointPose>& out,
                    const std::vector<JointPose>& snapshot, const std::vector<std::uint8_t>* mask);
    void collect_events(const Clip* clip, float t0, float t1, bool inclusive_start);
    void forward_kinematics(Index from_joint);
    void solve_world();
    void step_springs(float dt, Vec3 wind);

    const Rig* rig_ = nullptr;
    const ClipSet* clips_ = nullptr;
    Log* log_ = nullptr;
    std::uint32_t id_ = 0;
    std::string variant_;
    std::vector<std::pair<std::string, std::string>> outfit_;
    std::vector<std::string> warned_;
    ClipLayerState base_;
    ClipLayerState upper_;
    Index mask_root_ = no_index;
    std::vector<std::uint8_t> upper_mask_;
    std::vector<JointPose> rest_;
    std::vector<JointPose> base_pose_;     // base layer output
    std::vector<JointPose> upper_pose_;    // upper layer output (mask joints; base elsewhere)
    std::vector<JointPose> tmp_;
    std::vector<JointPose> snap_base_;
    std::vector<JointPose> snap_upper_;
    std::vector<JointPose> local_;         // final local pose
    std::vector<Quat> additive_;           // model-space additive rotation per joint
    std::vector<Xform> model_;             // model space (relative to root_)
    std::vector<std::uint8_t> affected_;
    std::vector<std::uint8_t> part_outfit_;
    std::vector<std::uint8_t> part_shown_;
    std::vector<float> part_emissive_;
    std::vector<Vec3> part_scale_;
    std::vector<SpringNode> springs_;
    std::vector<const ClipEvent*> events_;
    Xform root_;
    Xform root_prev_;
    Vec3 look_target_;
    bool has_look_ = false;
    float look_yaw_ = 0.0f;
    float look_pitch_ = 0.0f;
    float lean_target_ = 0.0f;
    float lean_ = 0.0f;
    float breath_phase_ = 0.0f;
    float breath_s_ = 0.0f;
    float spring_acc_ = 0.0f;
    bool springs_ready_ = false;
    bool on_twos_ = true;
};

}  // namespace st
