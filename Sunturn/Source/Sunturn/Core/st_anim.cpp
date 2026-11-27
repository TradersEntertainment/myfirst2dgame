// st_anim.cpp - Owner: M2. STUB (ARCH): parts stay at the root, no animation.
#include "st_anim.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace st {

void Puppet::init(const Rig& rig, const ClipSet& clips, const std::vector<std::pair<std::string, std::string>>&,
                  std::uint32_t puppet_id) {
    rig_ = &rig;
    clips_ = &clips;
    id_ = puppet_id;
    local_.assign(rig.joints.size(), Xform{});
    world_.assign(rig.joints.size(), Xform{});
    part_visible_.assign(rig.parts.size(), 1);
    look_yaw_ = 0.0f;
    look_pitch_ = 0.0f;
}
void Puppet::set_variant(std::string_view variant) { variant_.assign(variant.data(), variant.size()); }
void Puppet::play(std::string_view, float, float) {}
void Puppet::play_upper(std::string_view, std::string_view, float, float) {}
bool Puppet::finished() const { return true; }
float Puppet::base_time() const { return 0.0f; }
void Puppet::set_root(const Xform& world) { root_ = world; }
void Puppet::set_look_target(const Vec3* world_target) {
    has_look_ = world_target != nullptr;
    if (world_target != nullptr) look_target_ = *world_target;
}
void Puppet::set_lean(float lean) { lean_ = lean; }
void Puppet::set_on_twos(bool on) { on_twos_ = on; }
void Puppet::set_part_visible(std::string_view, bool) {}
void Puppet::update(float dt, Vec3) { breath_t_ += dt; }
void Puppet::drain_events(std::vector<std::string>& out) {
    out.clear();
    events_.clear();
}
Xform Puppet::socket_world(std::string_view) const { return root_; }
Xform Puppet::joint_world(Index) const { return root_; }
void Puppet::emit_parts(PuppetView& view, std::vector<PuppetPart>& parts, const std::vector<NameId>& part_assets) const {
    view.id = id_;
    view.first_part = static_cast<std::uint32_t>(parts.size());
    view.part_count = static_cast<std::uint32_t>(part_assets.size());
    view.root = root_.pos;
    for (NameId a : part_assets) {
        PuppetPart p;
        p.asset = a;
        p.xform = root_;
        parts.push_back(p);
    }
}
std::size_t Puppet::part_count() const { return rig_ == nullptr ? 0 : rig_->parts.size(); }
const std::string& Puppet::part_asset(std::size_t i) const { return rig_->parts[i].asset; }
void Puppet::solve_world() {}

}  // namespace st
