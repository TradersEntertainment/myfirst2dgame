// st_anim.cpp - Owner: M2. Puppet runtime; the evaluation order is documented in st_anim.h.
#include "st_anim.h"

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "st_curve.h"
#include "st_log.h"
#include "st_str.h"

namespace st {

namespace {

constexpr float spring_step = 1.0f / 240.0f;
constexpr std::int32_t spring_max_steps = 64;   // dt up to 0.27 s; longer frames drop time
constexpr float on_twos_rate = 12.0f;
constexpr float teleport_distance = 3.0f;       // root jump that resets springs (m)
constexpr std::size_t max_pending_events = 64;

float fade_weight(const ClipLayerState& l) {
    if (l.fade <= 0.0f || l.fade_total <= 0.0f) return 1.0f;
    const float k = clamp01(1.0f - l.fade / l.fade_total);
    return k * k * (3.0f - 2.0f * k);
}

Quat rotate_toward(Quat from, Quat to, float k) { return slerp(from, to, clamp01(k)); }

float safe_speed(float s) { return is_finite(s) && s > 0.0f ? min_of(s, 100.0f) : 0.0f; }

}  // namespace

// ---------------------------------------------------------------- setup

void Puppet::init(const Rig& rig, const ClipSet& clips, const std::vector<std::pair<std::string, std::string>>& outfit,
                  std::uint32_t puppet_id) {
    rig_ = &rig;
    clips_ = &clips;
    id_ = puppet_id;
    variant_.clear();
    outfit_ = rig.outfit;
    for (const auto& o : outfit) {
        bool replaced = false;
        for (auto& cur : outfit_) {
            if (cur.first == o.first) {
                cur.second = o.second;
                replaced = true;
            }
        }
        if (!replaced) outfit_.push_back(o);
    }
    const std::size_t n = rig.joints.size();
    rest_.resize(n);
    for (std::size_t j = 0; j < n; ++j) {
        rest_[j].rot = rig.joints[j].rest.rot;
        rest_[j].pos = rig.joints[j].rest.pos;
    }
    base_pose_ = rest_;
    upper_pose_ = rest_;
    tmp_ = rest_;
    snap_base_ = rest_;
    snap_upper_ = rest_;
    local_ = rest_;
    additive_.assign(n, Quat{});
    model_.assign(n, Xform{});
    affected_.assign(n, 0);
    upper_mask_.assign(n, 0);
    mask_root_ = no_index;
    part_outfit_.assign(rig.parts.size(), 1);
    part_shown_.assign(rig.parts.size(), 1);
    part_emissive_.assign(rig.parts.size(), 1.0f);
    part_scale_.assign(rig.parts.size(), Vec3{1.0f, 1.0f, 1.0f});
    warned_.clear();
    apply_outfit();
    base_ = ClipLayerState{};
    upper_ = ClipLayerState{};
    upper_.weight = 0.0f;
    upper_.target_weight = 0.0f;
    events_.clear();
    events_.reserve(max_pending_events);
    root_ = Xform{};
    root_prev_ = Xform{};
    has_look_ = false;
    look_yaw_ = 0.0f;
    look_pitch_ = 0.0f;
    lean_target_ = 0.0f;
    lean_ = 0.0f;
    breath_phase_ = 0.0f;
    breath_s_ = 0.0f;
    spring_acc_ = 0.0f;
    springs_ready_ = false;

    // Spring nodes: one per chain joint. The bone end is the next joint in the chain, else the
    // first child joint, else twice the first attached part's offset, else 10 cm down.
    springs_.clear();
    for (std::size_t c = 0; c < rig.springs.size(); ++c) {
        const SpringChain& chain = rig.springs[c];
        for (std::size_t k = 0; k < chain.joints.size(); ++k) {
            const Index j = chain.joints[k];
            if (j < 0 || static_cast<std::size_t>(j) >= n) continue;
            SpringNode s;
            s.joint = j;
            s.chain = c;
            bool have = false;
            if (k + 1 < chain.joints.size()) {
                const Index next = chain.joints[k + 1];
                if (next >= 0 && static_cast<std::size_t>(next) < n) {
                    s.tip_local = rig.joints[static_cast<std::size_t>(next)].rest.pos;
                    have = true;
                }
            }
            for (std::size_t q = 0; q < n && !have; ++q) {
                if (rig.joints[q].parent == j) {
                    s.tip_local = rig.joints[q].rest.pos;
                    have = true;
                }
            }
            for (std::size_t q = 0; q < rig.parts.size() && !have; ++q) {
                if (rig.parts[q].joint == j && length(rig.parts[q].local.pos) > 1e-3f) {
                    s.tip_local = rig.parts[q].local.pos * 2.0f;
                    have = true;
                }
            }
            if (!have || length(s.tip_local) < 1e-3f) s.tip_local = Vec3{0.0f, -0.1f, 0.0f};
            s.length = length(s.tip_local);
            springs_.push_back(s);
        }
    }
    build_mask(rig.upper);
    solve_world();
}

void Puppet::set_variant(std::string_view variant) { variant_.assign(variant.data(), variant.size()); }

void Puppet::set_outfit(std::string_view set, std::string_view variant) {
    bool found = false;
    for (auto& o : outfit_) {
        if (o.first == set) {
            o.second.assign(variant.data(), variant.size());
            found = true;
        }
    }
    if (!found) outfit_.emplace_back(std::string(set), std::string(variant));
    apply_outfit();
}

void Puppet::apply_outfit() {
    if (rig_ == nullptr) return;
    const std::vector<RigPart>& parts = rig_->parts;
    for (std::size_t i = 0; i < parts.size(); ++i) {
        const RigPart& p = parts[i];
        if (p.set.empty()) {
            part_outfit_[i] = 1;
            continue;
        }
        const std::string* chosen = nullptr;
        for (const auto& o : outfit_) {
            if (o.first == p.set) chosen = &o.second;
        }
        bool chosen_exists = false;
        if (chosen != nullptr) {
            for (const RigPart& q : parts) {
                if (q.set == p.set && q.variant == *chosen) chosen_exists = true;
            }
        }
        if (chosen_exists) {
            part_outfit_[i] = p.variant == *chosen ? 1 : 0;
        } else {
            // No (valid) choice: the first part of the set is shown.
            std::size_t first = i;
            for (std::size_t q = 0; q < parts.size(); ++q) {
                if (parts[q].set == p.set) {
                    first = q;
                    break;
                }
            }
            part_outfit_[i] = first == i ? 1 : 0;
            if (chosen != nullptr && first == i) warn_once("unknown outfit variant", *chosen);
        }
    }
}

void Puppet::warn_once(std::string_view what, std::string_view name) {
    // Compare without building the key: repeated requests (every frame) never allocate.
    for (const std::string& w : warned_) {
        const std::string_view v = w;
        if (v.size() == what.size() + 1 + name.size() && starts_with(v, what) && v[what.size()] == ':' &&
            ends_with(v, name)) {
            return;
        }
    }
    warned_.push_back(cat({what, ":", name}));
    if (log_ != nullptr) {
        log_->warn(cat({"puppet ", rig_ != nullptr ? std::string_view(rig_->id) : std::string_view("?"), ": ", what,
                        " \"", name, "\""}));
    }
}

void Puppet::build_mask(Index root_joint) {
    mask_root_ = root_joint;
    const std::size_t n = upper_mask_.size();
    for (std::size_t j = 0; j < n; ++j) {
        upper_mask_[j] = (rig_ != nullptr && rig_->is_descendant(static_cast<Index>(j), root_joint)) ? 1 : 0;
    }
}

const Clip* Puppet::resolve(std::string_view name, bool fallback_idle) {
    if (clips_ == nullptr) return nullptr;
    const Clip* c = clips_->find(name, variant_);
    if (c != nullptr) return c;
    if (!name.empty()) warn_once(fallback_idle ? "missing clip (falls back to idle)" : "missing clip", name);
    if (!fallback_idle) return nullptr;
    c = clips_->find("idle", variant_);
    if (c == nullptr) warn_once("missing clip (rest pose used)", "idle");
    return c;
}

bool Puppet::has_clip(std::string_view name) const {
    return clips_ != nullptr && clips_->find(name, variant_) != nullptr;
}

// ---------------------------------------------------------------- playback control

void Puppet::start_layer(ClipLayerState& layer, const Clip* clip, float fade, float speed,
                         const std::vector<JointPose>& current, std::vector<JointPose>& snapshot) {
    if (!is_finite(fade) || fade < 0.0f) fade = 0.0f;
    if (fade > 0.0f) {
        if (layer.fade > 0.0f || layer.clip == nullptr) {
            // Interrupting a fade (or leaving the rest pose): freeze what is shown now.
            snapshot = current;
            layer.from_snapshot = true;
            layer.prev = nullptr;
        } else {
            layer.prev = layer.clip;
            layer.prev_time = layer.time;
            layer.prev_speed = layer.speed;
            layer.from_snapshot = false;
        }
        layer.fade = fade;
        layer.fade_total = fade;
    } else {
        layer.prev = nullptr;
        layer.fade = 0.0f;
        layer.fade_total = 0.0f;
        layer.from_snapshot = false;
    }
    layer.clip = clip;
    layer.time = 0.0f;
    layer.speed = safe_speed(speed);
    layer.finished = clip == nullptr;
    layer.fresh = true;
}

void Puppet::play(std::string_view name, float fade, float speed) {
    if (rig_ == nullptr) return;
    const Clip* c = resolve(name, true);
    if (c != nullptr && c == base_.clip && c->loop) {
        base_.speed = safe_speed(speed);
        return;
    }
    start_layer(base_, c, fade, speed, base_pose_, snap_base_);
}

void Puppet::set_speed(float speed) { base_.speed = safe_speed(speed); }

void Puppet::sync_speed(float ground_speed_mps) {
    if (base_.clip == nullptr || !(base_.clip->root_speed > 0.0f) || !is_finite(ground_speed_mps)) return;
    base_.speed = safe_speed(abs_of(ground_speed_mps) / base_.clip->root_speed);
}

void Puppet::play_upper(std::string_view name, std::string_view mask_root, float fade, float weight) {
    if (rig_ == nullptr) return;
    if (!is_finite(fade) || fade < 0.0f) fade = 0.0f;
    if (!is_finite(weight)) weight = 0.0f;
    weight = clamp01(weight);
    Index root_joint = rig_->upper;
    if (!mask_root.empty()) {
        root_joint = rig_->joint_index(mask_root);
        if (root_joint == no_index) {
            warn_once("unknown upper-body mask joint", mask_root);
            root_joint = rig_->upper;
        }
    }
    const Clip* c = (name.empty() || weight <= 0.0f) ? nullptr : resolve(name, false);
    if (c == nullptr || root_joint == no_index) {
        // Fade the layer out; the clip keeps playing until the weight reaches 0.
        upper_.target_weight = 0.0f;
        upper_.weight_rate = fade > 0.0f ? 1.0f / fade : 1e6f;
        if (fade <= 0.0f) upper_.weight = 0.0f;  // a cut takes effect now, not on the next dt
        return;
    }
    const bool active = upper_.clip != nullptr && upper_.weight > 0.0f;
    if (root_joint != mask_root_) {
        if (active) {
            // A different mask while visible: the snapshot fade below hides the change.
            snap_upper_ = upper_pose_;
        }
        build_mask(root_joint);
    }
    upper_.target_weight = weight;
    upper_.weight_rate = fade > 0.0f ? 1.0f / fade : 1e6f;
    if (c == upper_.clip && c->loop && active) {
        if (fade <= 0.0f) upper_.weight = weight;
        return;
    }
    if (!active) {
        // Fading in from nothing: the layer weight does the blending, no cross-fade needed.
        start_layer(upper_, c, 0.0f, 1.0f, upper_pose_, snap_upper_);
        upper_.weight = fade <= 0.0f ? weight : 0.0f;
        return;
    }
    if (fade <= 0.0f) upper_.weight = weight;
    start_layer(upper_, c, fade, 1.0f, upper_pose_, snap_upper_);
}

bool Puppet::finished() const { return base_.clip == nullptr || base_.finished; }
bool Puppet::upper_finished() const { return upper_.clip == nullptr || upper_.finished; }
float Puppet::base_time() const { return base_.time; }
std::string_view Puppet::base_clip() const { return base_.clip != nullptr ? std::string_view(base_.clip->name) : ""; }
std::string_view Puppet::upper_clip() const {
    return upper_.clip != nullptr ? std::string_view(upper_.clip->name) : "";
}

void Puppet::set_root(const Xform& world) {
    Xform r = world;
    if (!is_finite(r.pos.x) || !is_finite(r.pos.y) || !is_finite(r.pos.z)) r.pos = root_.pos;
    if (!is_finite(r.rot.x) || !is_finite(r.rot.y) || !is_finite(r.rot.z) || !is_finite(r.rot.w) ||
        !(dot(r.rot, r.rot) > 1e-8f)) {
        r.rot = root_.rot;
    }
    r.rot = normalized(r.rot);
    if (!is_finite(r.scale.x) || !is_finite(r.scale.y) || !is_finite(r.scale.z)) r.scale = root_.scale;
    root_ = r;
}

void Puppet::set_root_yaw(Vec3 pos, float yaw_deg) {
    Xform r = root_;
    r.pos = pos;
    r.rot = is_finite(yaw_deg) ? quat_from_yaw_deg(yaw_deg) : root_.rot;
    set_root(r);
}

void Puppet::set_look_target(const Vec3* world_target) {
    has_look_ = world_target != nullptr && is_finite(world_target->x) && is_finite(world_target->y) &&
                is_finite(world_target->z);
    if (has_look_) look_target_ = *world_target;
}

void Puppet::set_lean(float lean) { lean_target_ = is_finite(lean) ? clamp_of(lean, -1.0f, 1.0f) : 0.0f; }
void Puppet::set_on_twos(bool on) { on_twos_ = on; }

void Puppet::set_part_visible(std::string_view part, bool visible) {
    if (rig_ == nullptr) return;
    const Index i = rig_->part_index(part);
    if (i == no_index) {
        warn_once("unknown part", part);
        return;
    }
    part_shown_[static_cast<std::size_t>(i)] = visible ? 1 : 0;
}

bool Puppet::part_visible(std::size_t i) const {
    return i < part_shown_.size() && part_shown_[i] != 0 && part_outfit_[i] != 0;
}

void Puppet::reset_springs() { springs_ready_ = false; }

std::string_view Puppet::outfit_variant(std::string_view set) const {
    for (const auto& o : outfit_) {
        if (o.first == set) return o.second;
    }
    return std::string_view();
}

Index Puppet::part_index(std::string_view part) const { return rig_ != nullptr ? rig_->part_index(part) : no_index; }

void Puppet::set_part_emissive(std::size_t part, float emissive) {
    if (!part_ok(part)) return;
    part_emissive_[part] = is_finite(emissive) ? clamp_of(emissive, 0.0f, 1000.0f) : 1.0f;
}

void Puppet::set_part_scale(std::size_t part, Vec3 scale) {
    if (!part_ok(part)) return;
    const bool ok = is_finite(scale.x) && is_finite(scale.y) && is_finite(scale.z);
    part_scale_[part] = ok ? Vec3{clamp_of(scale.x, 0.0f, 100.0f), clamp_of(scale.y, 0.0f, 100.0f),
                                  clamp_of(scale.z, 0.0f, 100.0f)}
                           : Vec3{1.0f, 1.0f, 1.0f};
}

float Puppet::part_emissive(std::size_t part) const { return part_ok(part) ? part_emissive_[part] : 1.0f; }

// ---------------------------------------------------------------- sampling

void Puppet::sample(const Clip* clip, float time, std::vector<JointPose>& pose, const Mask* mask) const {
    if (clip == nullptr || clip->frames < 1 || !(clip->fps > 0.0f)) return;
    const float d = clip->duration();
    float tt = time;
    if (clip->loop) {
        tt = d > 0.0f ? wrap(tt, d) : 0.0f;
    } else {
        tt = clamp_of(tt, 0.0f, d);
    }
    if (on_twos_) {
        tt = std::floor(tt * on_twos_rate + 1e-4f) / on_twos_rate;
        if (!clip->loop) tt = min_of(tt, d);
    }
    const float f = tt * clip->fps;
    const std::int32_t last = clip->frames - 1;
    std::int32_t i0 = static_cast<std::int32_t>(std::floor(f));
    i0 = clamp_of(i0, 0, last);
    float a = clamp01(f - static_cast<float>(i0));
    std::int32_t i1 = i0 + 1;
    if (i1 > last) {
        if (clip->loop) {
            i1 = 0;
        } else {
            i1 = last;
            a = 0.0f;
        }
    }
    const std::size_t u0 = static_cast<std::size_t>(i0);
    const std::size_t u1 = static_cast<std::size_t>(i1);
    for (const ClipTrack& t : clip->tracks) {
        if (t.joint < 0 || static_cast<std::size_t>(t.joint) >= pose.size()) continue;
        const std::size_t j = static_cast<std::size_t>(t.joint);
        if (mask != nullptr && (*mask)[j] == 0) continue;
        if (t.rot.size() == static_cast<std::size_t>(clip->frames)) pose[j].rot = nlerp(t.rot[u0], t.rot[u1], a);
        if (t.pos.size() == static_cast<std::size_t>(clip->frames)) pose[j].pos = lerp(t.pos[u0], t.pos[u1], a);
    }
}

void Puppet::eval_layer(const ClipLayerState& layer, const std::vector<JointPose>& under, std::vector<JointPose>& out,
                        const std::vector<JointPose>& snapshot, const std::vector<std::uint8_t>* mask) {
    out = under;  // same size: no allocation
    sample(layer.clip, layer.time, out, mask);
    if (layer.fade <= 0.0f) return;
    if (layer.from_snapshot) {
        tmp_ = snapshot;
    } else {
        tmp_ = under;
        sample(layer.prev, layer.prev_time, tmp_, mask);
    }
    const float w = fade_weight(layer);
    for (std::size_t j = 0; j < out.size(); ++j) {
        if (mask != nullptr && (*mask)[j] == 0) continue;
        out[j].rot = rotate_toward(tmp_[j].rot, out[j].rot, w);
        out[j].pos = lerp(tmp_[j].pos, out[j].pos, w);
    }
}

// ---------------------------------------------------------------- events

void Puppet::collect_events(const Clip* clip, float t0, float t1, bool inclusive_start) {
    if (clip == nullptr || clip->events.empty() || !(clip->fps > 0.0f)) return;
    const float d = clip->duration();
    for (const ClipEvent& e : clip->events) {
        const float te = static_cast<float>(e.frame) / clip->fps;
        bool hit = false;
        if (clip->loop && d > 0.0f) {
            if (t1 - t0 >= d) {
                hit = true;  // a whole loop (or more) in one step: each event once
            } else {
                const float a = wrap(t0, d);
                const float b = a + (t1 - t0);
                hit = (te > a || (inclusive_start && te >= a)) && te <= b;
                hit = hit || (te + d > a && te + d <= b);
            }
        } else {
            hit = (te > t0 || (inclusive_start && te >= t0)) && te <= t1;
        }
        if (hit && events_.size() < max_pending_events) events_.push_back(&e);
    }
}

void Puppet::advance_layer(ClipLayerState& layer, float dt, bool collect) {
    if (layer.fade > 0.0f) {
        layer.fade = max_of(layer.fade - dt, 0.0f);
        if (layer.prev != nullptr) {
            layer.prev_time += dt * layer.prev_speed;
            const float pd = layer.prev->duration();
            if (layer.prev->loop) {
                layer.prev_time = pd > 0.0f ? wrap(layer.prev_time, pd) : 0.0f;
            } else {
                layer.prev_time = min_of(layer.prev_time, pd);
            }
        }
        if (layer.fade <= 0.0f) {
            layer.prev = nullptr;
            layer.from_snapshot = false;
        }
    }
    if (layer.clip == nullptr) return;
    const float d = layer.clip->duration();
    const float t0 = layer.time;
    float t1 = t0 + dt * layer.speed;
    if (!layer.clip->loop) t1 = min_of(t1, d);
    if (collect && (t1 > t0 || layer.fresh)) collect_events(layer.clip, t0, t1, layer.fresh);
    if (dt > 0.0f) layer.fresh = false;
    if (layer.clip->loop) {
        layer.time = d > 0.0f ? wrap(t1, d) : 0.0f;
    } else {
        layer.time = t1;
        if (t1 >= d) layer.finished = true;
    }
}

void Puppet::drain_events(std::vector<std::string>& out) {
    out.clear();
    for (const ClipEvent* e : events_) out.push_back(e->name);
    events_.clear();
}

// ---------------------------------------------------------------- update

void Puppet::update(float dt, Vec3 wind) {
    if (rig_ == nullptr) return;
    if (!is_finite(dt) || dt < 0.0f) dt = 0.0f;
    dt = min_of(dt, 0.5f);
    if (!is_finite(wind.x) || !is_finite(wind.y) || !is_finite(wind.z)) wind = Vec3{};

    // 1. clocks and events
    advance_layer(base_, dt, true);
    if (upper_.weight != upper_.target_weight) {
        upper_.weight = move_toward(upper_.weight, upper_.target_weight, upper_.weight_rate * dt);
    }
    advance_layer(upper_, dt, upper_.weight > 0.0f);
    if (upper_.weight <= 0.0f && upper_.target_weight <= 0.0f) upper_.clip = nullptr;

    // 2-3. layers
    eval_layer(base_, rest_, base_pose_, snap_base_, nullptr);
    const std::size_t n = local_.size();
    if (upper_.clip != nullptr || (upper_.fade > 0.0f && upper_.from_snapshot)) {
        eval_layer(upper_, base_pose_, upper_pose_, snap_upper_, &upper_mask_);
        const float w = clamp01(upper_.weight);
        for (std::size_t j = 0; j < n; ++j) {
            if (upper_mask_[j] == 0 || w <= 0.0f) {
                local_[j] = base_pose_[j];
            } else {
                local_[j].rot = rotate_toward(base_pose_[j].rot, upper_pose_[j].rot, w);
                local_[j].pos = lerp(base_pose_[j].pos, upper_pose_[j].pos, w);
            }
        }
    } else {
        upper_pose_ = base_pose_;
        local_ = base_pose_;
    }

    // 4. model-space additives
    for (Quat& q : additive_) q = Quat{};
    lean_ = exp_approach(lean_, lean_target_, 8.0f, dt);
    if (rig_->lean.joint >= 0 && static_cast<std::size_t>(rig_->lean.joint) < n) {
        const std::size_t j = static_cast<std::size_t>(rig_->lean.joint);
        additive_[j] = quat_from_pitch_deg(-lean_ * rig_->lean.max_deg) * additive_[j];
    }
    breath_s_ = 0.0f;
    if (rig_->breath.joint >= 0 && static_cast<std::size_t>(rig_->breath.joint) < n) {
        breath_phase_ = wrap(breath_phase_ + dt * rig_->breath.rate * two_pi_f, two_pi_f);
        breath_s_ = std::sin(breath_phase_);
        const std::size_t j = static_cast<std::size_t>(rig_->breath.joint);
        additive_[j] = quat_from_pitch_deg(rig_->breath.amplitude * 60.0f * breath_s_) * additive_[j];
    }
    const LookSpec& look = rig_->look;
    if (look.head >= 0 && static_cast<std::size_t>(look.head) < n) {
        float want_yaw = 0.0f;
        float want_pitch = 0.0f;
        if (has_look_) {
            const Xform& head = model_[static_cast<std::size_t>(look.head)];
            const Vec3 local_target = apply_point(inverse(root_), look_target_);
            const Vec3 d = local_target - head.pos;
            const float flat = std::sqrt(d.x * d.x + d.z * d.z);
            if (flat > 1e-4f || abs_of(d.y) > 1e-4f) {
                const float yaw = std::atan2(d.x, -d.z) * rad_to_deg;
                const float pitch = std::atan2(d.y, flat) * rad_to_deg;
                // Far behind: do not wrench the neck, look ahead instead.
                if (abs_of(yaw) <= look.max_yaw_deg + 45.0f) {
                    want_yaw = clamp_of(yaw, -look.max_yaw_deg, look.max_yaw_deg);
                    want_pitch = clamp_of(pitch, -look.max_pitch_deg, look.max_pitch_deg);
                }
            }
        }
        look_yaw_ = exp_approach(look_yaw_, want_yaw, look.speed, dt);
        look_pitch_ = exp_approach(look_pitch_, want_pitch, look.speed, dt);
        const float share = look.neck != no_index ? look.neck_share : 0.0f;
        if (look.neck >= 0 && static_cast<std::size_t>(look.neck) < n && look.neck != look.head) {
            const std::size_t j = static_cast<std::size_t>(look.neck);
            additive_[j] = quat_from_yaw_deg(look_yaw_ * share) * quat_from_pitch_deg(look_pitch_ * share) * additive_[j];
        }
        const float head_share = look.neck == look.head ? 1.0f : 1.0f - share;
        const std::size_t h = static_cast<std::size_t>(look.head);
        additive_[h] = quat_from_yaw_deg(look_yaw_ * head_share) * quat_from_pitch_deg(look_pitch_ * head_share) *
                       additive_[h];
    }

    // 5. forward kinematics
    forward_kinematics(no_index);

    // 6. springs
    step_springs(dt, wind);
    root_prev_ = root_;
}

void Puppet::forward_kinematics(Index from_joint) {
    const std::size_t n = local_.size();
    for (std::size_t j = 0; j < n; ++j) {
        const Index parent = rig_->joints[j].parent;
        if (from_joint != no_index) {
            // Partial update: only the descendants of from_joint (whose model transform the
            // caller has just changed) are recomputed.
            const bool self = static_cast<Index>(j) == from_joint;
            const bool below = parent >= 0 && affected_[static_cast<std::size_t>(parent)] != 0;
            affected_[j] = (self || below) ? 1 : 0;
            if (!below || self) continue;
        }
        Xform m;
        if (parent >= 0 && static_cast<std::size_t>(parent) < j) {
            const Xform& pm = model_[static_cast<std::size_t>(parent)];
            m.pos = pm.pos + rotate(pm.rot, local_[j].pos);
            m.rot = normalized(additive_[j] * (pm.rot * local_[j].rot));
        } else {
            m.pos = local_[j].pos;
            m.rot = normalized(additive_[j] * local_[j].rot);
        }
        model_[j] = m;
    }
}

void Puppet::step_springs(float dt, Vec3 wind) {
    if (springs_.empty()) return;
    // Fixed sub-steps: the result does not depend on how the frame time is sliced, only the
    // linear interpolation of the animated target across one frame does.
    std::int32_t steps = 0;
    if (springs_ready_) {
        spring_acc_ += dt;
        steps = static_cast<std::int32_t>(std::floor(spring_acc_ / spring_step));
        if (steps > spring_max_steps) {
            steps = spring_max_steps;  // a very long frame: drop the excess time
            spring_acc_ = 0.0f;
        } else {
            spring_acc_ -= static_cast<float>(steps) * spring_step;
            spring_acc_ = clamp_of(spring_acc_, 0.0f, spring_step);
        }
    }
    const bool teleported = distance(root_.pos, root_prev_.pos) > teleport_distance;
    const bool reset = !springs_ready_ || teleported;
    const float h = spring_step;
    for (SpringNode& s : springs_) {
        const std::size_t j = static_cast<std::size_t>(s.joint);
        const SpringChain& chain = rig_->springs[s.chain];
        // Animated bone in world space (parent already corrected by upstream springs).
        const Xform world = compose(root_, model_[j]);
        const Vec3 origin = world.pos;
        const Vec3 target = apply_point(world, s.tip_local);
        const float len = s.length * abs_of(root_.scale.y);
        if (reset) {
            s.p = target;
            s.v = Vec3{};
            s.target_prev = target;
            s.origin_prev = origin;
            continue;
        }
        const float k = chain.stiffness;
        const float c = 2.0f * chain.damping * std::sqrt(k);
        const float denom = 1.0f + h * c + h * h * k;
        const Vec3 accel_const = Vec3{0.0f, -2.0f * chain.gravity, 0.0f} + wind * chain.wind;
        const float inv_n = steps > 0 ? 1.0f / static_cast<float>(steps) : 0.0f;
        const Vec3 target_vel = dt > 0.0f ? (target - s.target_prev) * (1.0f / dt) : Vec3{};
        const float limit = chain.limit_deg * deg_to_rad;
        for (std::int32_t i = 0; i < steps; ++i) {
            const float a = static_cast<float>(i + 1) * inv_n;
            const Vec3 tgt = lerp(s.target_prev, target, a);
            const Vec3 org = lerp(s.origin_prev, origin, a);
            // Implicit (backward Euler) spring-damper toward the animated tip:
            //   v' = k (tgt - p) - c (v - v_tgt) + a  ->  v1 (1 + h c + h^2 k) = v0 + h (k (tgt - p0) + c v_tgt + a)
            // unconditionally stable, so stiff or heavily damped chains never explode.
            s.v = (s.v + ((tgt - s.p) * k + target_vel * c + accel_const) * h) * (1.0f / denom);
            s.p += s.v * h;
            // Keep the bone length; drop the radial velocity.
            const Vec3 anim_dir = normalized(tgt - org);
            Vec3 dir = s.p - org;
            const float dl = length(dir);
            dir = dl > 1e-6f ? dir * (1.0f / dl) : anim_dir;
            // Joint limit: at most limit_deg away from the animated direction.
            const float ang = std::acos(clamp_of(dot(dir, anim_dir), -1.0f, 1.0f));
            if (ang > limit && length_sq(anim_dir) > 0.5f) {
                const Quat lim = slerp(Quat{}, quat_from_to(anim_dir, dir), ang > 1e-6f ? limit / ang : 0.0f);
                dir = rotate(lim, anim_dir);
                s.v *= 0.5f;
            }
            s.p = org + dir * len;
            s.v -= dir * dot(s.v, dir);
            if (!is_finite(s.p.x) || !is_finite(s.p.y) || !is_finite(s.p.z) || !is_finite(s.v.x) ||
                !is_finite(s.v.y) || !is_finite(s.v.z)) {
                s.p = tgt;
                s.v = Vec3{};
            }
        }
        if (steps == 0) {
            // No sub-step this update (dt shorter than one sub-step): carry the tip rigidly
            // with its origin so the bone never stretches.
            s.p += origin - s.origin_prev;
        }
        s.target_prev = target;
        s.origin_prev = origin;
        const Vec3 want = normalized(s.p - origin);
        const Vec3 anim = normalized(target - origin);
        if (length_sq(want) < 0.5f || length_sq(anim) < 0.5f) continue;
        const Quat delta_world = quat_from_to(anim, want);
        const Quat delta_model = conjugate(root_.rot) * delta_world * root_.rot;
        model_[j].rot = normalized(delta_model * model_[j].rot);
        forward_kinematics(s.joint);
    }
    springs_ready_ = true;
}

void Puppet::solve_world() {
    if (rig_ == nullptr) return;
    local_ = rest_;
    for (Quat& q : additive_) q = Quat{};
    forward_kinematics(no_index);
}

// ---------------------------------------------------------------- output

Xform Puppet::joint_model(Index joint) const {
    if (joint < 0 || static_cast<std::size_t>(joint) >= model_.size()) return Xform{};
    return model_[static_cast<std::size_t>(joint)];
}

Xform Puppet::joint_world(Index joint) const {
    if (joint < 0 || static_cast<std::size_t>(joint) >= model_.size()) return root_;
    return compose(root_, model_[static_cast<std::size_t>(joint)]);
}

Xform Puppet::socket_world(Index socket) const {
    if (rig_ == nullptr || socket < 0 || static_cast<std::size_t>(socket) >= rig_->sockets.size()) return root_;
    const RigSocket& s = rig_->sockets[static_cast<std::size_t>(socket)];
    return compose(joint_world(s.joint), s.local);
}

Xform Puppet::socket_world(std::string_view socket) const {
    if (rig_ == nullptr) return root_;
    return socket_world(rig_->socket_index(socket));
}

Xform Puppet::part_world(std::size_t part) const {
    if (rig_ == nullptr || part >= rig_->parts.size()) return root_;
    const RigPart& p = rig_->parts[part];
    Xform local = p.local;
    if (p.joint == rig_->breath.joint && p.joint != no_index) {
        const float s = rig_->breath.amplitude * breath_s_;
        local.scale = mul(local.scale, Vec3{1.0f + 0.5f * s, 1.0f + s, 1.0f + 0.5f * s});
    }
    local.scale = mul(local.scale, part_scale_[part]);
    return compose(joint_world(p.joint), local);
}

void Puppet::emit_parts(PuppetView& view, std::vector<PuppetPart>& parts, const std::vector<NameId>& part_assets) const {
    view.id = id_;
    view.first_part = static_cast<std::uint32_t>(parts.size());
    const std::size_t n = part_count();
    view.part_count = static_cast<std::uint32_t>(n);
    view.root = root_.pos;
    for (std::size_t i = 0; i < n; ++i) {
        PuppetPart p;
        p.asset = i < part_assets.size() ? part_assets[i] : -1;
        p.xform = part_world(i);
        p.visible = part_visible(i);
        p.emissive = part_emissive_[i];
        parts.push_back(p);
    }
}

std::size_t Puppet::joint_count() const { return rig_ == nullptr ? 0 : model_.size(); }

std::string_view Puppet::joint_name(std::size_t joint) const {
    return rig_ != nullptr && joint < rig_->joints.size() ? std::string_view(rig_->joints[joint].name) : std::string_view();
}

Index Puppet::joint_parent(std::size_t joint) const {
    return rig_ != nullptr && joint < rig_->joints.size() ? rig_->joints[joint].parent : no_index;
}

Xform Puppet::joint_local(Index joint) const {
    if (joint < 0 || static_cast<std::size_t>(joint) >= model_.size()) return Xform{};
    const Xform& m = model_[static_cast<std::size_t>(joint)];
    const Index parent = rig_->joints[static_cast<std::size_t>(joint)].parent;
    if (parent < 0 || static_cast<std::size_t>(parent) >= model_.size()) return m;
    // Model transforms carry no scale, so the inverse is exact.
    return compose(inverse(model_[static_cast<std::size_t>(parent)]), m);
}

void Puppet::emit_joints(std::vector<Xform>& world, std::vector<Xform>* local) const {
    const std::size_t n = joint_count();
    world.resize(n);
    if (local != nullptr) local->resize(n);
    for (std::size_t j = 0; j < n; ++j) {
        world[j] = compose(root_, model_[j]);
        if (local != nullptr) (*local)[j] = joint_local(static_cast<Index>(j));
    }
}

std::size_t Puppet::part_count() const { return rig_ == nullptr ? 0 : rig_->parts.size(); }

std::string_view Puppet::part_asset(std::size_t i) const {
    return part_ok(i) ? std::string_view(rig_->parts[i].asset) : std::string_view();
}

}  // namespace st
