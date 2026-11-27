// st_anim.h - puppet animation runtime: sample, cross-fade and layer clips, procedural
// look-at, breathing, lean, spring chains, optional 12 fps quantisation ("on twos"), and
// one world transform per part. Owner: M2.
#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "st_frame.h"
#include "st_math.h"
#include "st_rig.h"
#include "st_types.h"

namespace st {

// A clip layer. Layer 0 is the full-body base; layer 1 is an additive-free override for a
// joint subset (upper body: carrying, astrolabe raise) blended by weight.
struct ClipLayerState {
    const Clip* clip = nullptr;
    const Clip* prev = nullptr;      // cross-fading from
    float time = 0.0f;
    float prev_time = 0.0f;
    float fade = 0.0f;               // remaining fade time
    float fade_total = 0.0f;
    float speed = 1.0f;
    float weight = 1.0f;
    bool finished = false;           // non-looping clip reached its end
};

class Puppet {
public:
    // outfit: (set, variant) pairs; parts of other variants are hidden. asset names are
    // resolved to NameIds once through intern (FrameView::names owner).
    void init(const Rig& rig, const ClipSet& clips, const std::vector<std::pair<std::string, std::string>>& outfit,
              std::uint32_t puppet_id);
    void set_variant(std::string_view variant);  // clip variant suffix ("cold")
    // Base layer: cross-fades to clip name over fade seconds. Unknown names fall back to "idle"
    // (logged once). Re-playing the current looping clip does nothing.
    void play(std::string_view clip, float fade, float speed);
    // Upper-body layer over the joints below mask_root (e.g. "spine"). weight 0 disables.
    void play_upper(std::string_view clip, std::string_view mask_root, float fade, float weight);
    bool finished() const;           // base clip finished (non-looping)
    float base_time() const;

    void set_root(const Xform& world);   // root transform (rail position, facing yaw)
    void set_look_target(const Vec3* world_target);  // nullptr = no look-at
    void set_lean(float lean);           // -1..1 forward lean from acceleration
    void set_on_twos(bool on);           // quantise sampled clip time to 12 fps
    void set_part_visible(std::string_view part, bool visible);

    // Advances clips, springs (with wind), breathing. Collects clip events crossed this step.
    void update(float dt, Vec3 wind);
    // Event names crossed since the last call (footsteps etc.), then clears.
    void drain_events(std::vector<std::string>& out);

    Xform socket_world(std::string_view socket) const;
    Xform joint_world(Index joint) const;
    // Appends this puppet's parts (world transforms) to parts and fills view. part_assets
    // holds the NameId of part_asset(i) for every part (resolved once by the caller).
    void emit_parts(PuppetView& view, std::vector<PuppetPart>& parts, const std::vector<NameId>& part_assets) const;
    std::size_t part_count() const;
    const std::string& part_asset(std::size_t i) const;

private:
    void solve_world();
    const Rig* rig_ = nullptr;
    const ClipSet* clips_ = nullptr;
    std::uint32_t id_ = 0;
    std::string variant_;
    ClipLayerState base_;
    ClipLayerState upper_;
    std::vector<std::uint8_t> upper_mask_;
    std::vector<Xform> local_;
    std::vector<Xform> world_;
    std::vector<std::uint8_t> part_visible_;
    std::vector<Quat> spring_offsets_;
    std::vector<Vec3> spring_vel_;
    Xform root_;
    Vec3 look_target_;
    bool has_look_ = false;
    float look_yaw_ = 0.0f;
    float look_pitch_ = 0.0f;
    float lean_ = 0.0f;
    float breath_t_ = 0.0f;
    bool on_twos_ = true;
    std::vector<std::string> events_;
};

}  // namespace st
