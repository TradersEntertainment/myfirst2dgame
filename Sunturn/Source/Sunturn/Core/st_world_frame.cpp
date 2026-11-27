// st_world_frame.cpp - puppets (Lale, Lokum, actors: clips, joints, clip events), the world's
// part of the FrameView (dynamics, puppets with joints, lights with pool lights, pools, motes,
// glass tints, pool voices, sky, camera, particles, beams, the debug anchors) and checkpoint
// snapshots. Owner: M3.
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "st_catalog.h"
#include "st_str.h"
#include "st_world.h"

namespace st {

namespace {

constexpr std::uint32_t prop_id_base = 100000u;
constexpr std::uint32_t item_id_base = 200000u;

std::string_view lokum_mode_word(CompanionMode m) {
    static constexpr std::string_view words[] = {"follow", "pack", "sent", "at_goal", "stay",
                                                 "asleep", "ride", "scripted", "hint_walk", "absent"};
    return words[static_cast<std::size_t>(m)];
}

std::string_view item_where_word(ItemWhere w) {
    static constexpr std::string_view words[] = {"hidden", "world", "held", "slot", "used"};
    return words[static_cast<std::size_t>(w)];
}

}  // namespace

// ================================================================ puppets

std::int32_t World::load_rig(std::string_view rig_id) {
    for (std::size_t i = 0; i < rig_ids_.size(); ++i) {
        if (rig_ids_[i] == rig_id) return static_cast<std::int32_t>(i);
    }
    if (rigs_.size() >= rigs_.capacity()) return -1;  // capacity is reserved in init_puppets
    rigs_.emplace_back();
    clipsets_.emplace_back();
    rig_ids_.emplace_back(rig_id);
    std::vector<std::string> errors;
    if (config_.loader) {
        load_puppet_data(config_.loader, rig_id, rigs_.back(), clipsets_.back(), errors);
    } else {
        make_placeholder_rig(rig_id, rigs_.back());
    }
    if (!errors.empty() && log_ != nullptr) {
        log_->warn(cat({"puppet \"", rig_id, "\": ", errors.front(), errors.size() > 1 ? " (and more)" : ""}));
    }
    return static_cast<std::int32_t>(rigs_.size() - 1);
}

void World::init_puppets() {
    const Chapter& c = *chapter;
    rigs_.clear();
    clipsets_.clear();
    rig_ids_.clear();
    rigs_.reserve(c.actors.size() + 2);
    clipsets_.reserve(c.actors.size() + 2);
    const GameInfo& g = catalog_->game();
    std::vector<std::pair<std::string, std::string>> outfit = g.player.outfit;
    for (const auto& o : c.meta.outfit) {
        bool replaced = false;
        for (auto& e : outfit) {
            if (e.first == str_of(c, o.first)) {
                e.second = std::string(str_of(c, o.second));
                replaced = true;
            }
        }
        if (!replaced) outfit.emplace_back(std::string(str_of(c, o.first)), std::string(str_of(c, o.second)));
    }
    lale_rig_ = load_rig(g.player.rig.empty() ? std::string_view("stick") : std::string_view(g.player.rig));
    if (lale_rig_ >= 0) {
        lale_puppet_ = Puppet{};
        lale_puppet_.init(rigs_[static_cast<std::size_t>(lale_rig_)], clipsets_[static_cast<std::size_t>(lale_rig_)], outfit, 1);
        lale_puppet_.set_log(log_);
        lale_puppet_.set_on_twos(config_.settings.on_twos);
        lale_puppet_.play("idle", 0.0f, 1.0f);
    }
    lokum_rig_ = load_rig(g.companion.rig.empty() ? std::string_view("stick") : std::string_view(g.companion.rig));
    if (lokum_rig_ >= 0) {
        lokum_puppet_ = Puppet{};
        lokum_puppet_.init(rigs_[static_cast<std::size_t>(lokum_rig_)], clipsets_[static_cast<std::size_t>(lokum_rig_)],
                           g.companion.outfit, 2);
        lokum_puppet_.set_log(log_);
        lokum_puppet_.set_on_twos(config_.settings.on_twos);
        lokum_puppet_.play(lokum.mode == CompanionMode::Asleep ? "sleep" : "idle", 0.0f, 1.0f);
    }
    actor_puppets_.clear();
    actor_puppets_.resize(c.actors.size());
    actor_rig_.assign(c.actors.size(), -1);
    for (std::size_t i = 0; i < c.actors.size(); ++i) {
        const ActorSpec& a = c.actors[i];
        if (a.rig == no_str) continue;
        const std::int32_t r = load_rig(str_of(c, a.rig));
        actor_rig_[i] = r;
        if (r < 0) continue;
        std::vector<std::pair<std::string, std::string>> ao;
        for (const auto& o : a.outfit) ao.emplace_back(std::string(str_of(c, o.first)), std::string(str_of(c, o.second)));
        actor_puppets_[i].init(rigs_[static_cast<std::size_t>(r)], clipsets_[static_cast<std::size_t>(r)], ao,
                               100u + static_cast<std::uint32_t>(i));
        actor_puppets_[i].set_log(log_);
        actor_puppets_[i].set_on_twos(config_.settings.on_twos);
        actor_puppets_[i].play(a.idle.empty() ? std::string_view("idle") : str_of(c, a.idle.front()), 0.0f, 1.0f);
    }
}

void World::player_clip() {
    if (lale_rig_ < 0) return;
    if (player.mode == PlayerMode::Kneel) return;
    const float spd = length(body_->velocity());
    const bool carry = player.held_item >= 0;
    const bool both = carry && chapter->items[static_cast<std::size_t>(player.held_item)].carry == ItemCarry::Both;
    std::string_view clip = "idle";
    if (player.mode == PlayerMode::Ride) clip = "ride_stand";
    else if (spd > 0.15f) {
        const bool hurry = spd > 3.2f;
        if (lale_segment_ >= 0 && chapter->segments[static_cast<std::size_t>(lale_segment_)].kind == SegKind::Stairs) {
            clip = body_->velocity().y >= 0.0f ? "stairs_up" : "stairs_down";
        } else if (carry) {
            clip = both ? "carry2_walk" : (hurry ? "carry_hurry" : "carry_walk");
        } else {
            clip = hurry ? "hurry" : "walk";
        }
    } else {
        clip = carry ? (both ? "carry2_idle" : "carry_idle") : (player.idle_time > 6.0f ? "idle_hum" : "idle");
    }
    lale_puppet_.play(clip, 0.2f, 1.0f);
    if (spd > 0.15f) lale_puppet_.sync_speed(spd);
    if (player.mode == PlayerMode::Astrolabe) {
        if (lale_puppet_.upper_clip() != "astrolabe_hold") lale_puppet_.play_upper("astrolabe_hold", "", 0.25f, 1.0f);
    } else if (lale_puppet_.upper_clip() == "astrolabe_hold") {
        lale_puppet_.stop_upper(0.25f);
    } else if (lale_puppet_.upper_finished() && !lale_puppet_.upper_clip().empty() && player.play_task == 0) {
        lale_puppet_.stop_upper(0.2f);
    }
}

void World::companion_clip() {
    if (lokum_rig_ < 0) return;
    std::string_view clip = "idle";
    switch (lokum.mode) {
        case CompanionMode::Asleep: clip = "sleep"; break;
        case CompanionMode::Pack: clip = "pack_ride"; break;
        case CompanionMode::Ride: clip = "ride_sit"; break;
        case CompanionMode::AtGoal:
        case CompanionMode::Stay: clip = lokum.arrived ? "sit" : "walk"; break;
        default: clip = lokum.speed > 0.05f && distance(lokum.world_pos, lokum.prev_world) > 1e-5f ? (lokum.speed > 1.3f ? "trot" : "walk") : "idle"; break;
    }
    lokum_puppet_.play(clip, 0.25f, 1.0f);
}

void World::step_puppets(float dt) {
    const Chapter& c = *chapter;
    const Vec3 wind = sky_view.wind;
    if (lale_rig_ >= 0) {
        player_clip();
        lale_puppet_.set_root_yaw(body_->position(), 90.0f * player.facing_blend);
        lale_puppet_.update(dt, wind);
        // clip events: footsteps by surface tag, others forwarded as "<rig>_<event>"
        for (const ClipEvent* e : lale_puppet_.pending_events()) {
            if (e == nullptr) continue;
            if (e->name == "footstep_l" || e->name == "footstep_r") {
                if (lale_segment_ >= 0) {
                    const StrId surf = c.segments[static_cast<std::size_t>(lale_segment_)].surface;
                    if (surf != no_str) audio.one_shot(str_of(c, surf), true, body_->position(), 1.0f, 1.0f);
                }
            } else {
                const std::string snd = cat({rig_ids_[static_cast<std::size_t>(lale_rig_)], "_", e->name});
                if (audio.has_sound(snd)) audio.one_shot(snd, true, body_->position(), 1.0f, 1.0f);
            }
        }
        lale_puppet_.clear_events();
        if (player.play_task != 0 && (lale_puppet_.upper_finished() || !task_running(player.play_task))) {
            finish_task(player.play_task);
            player.play_task = 0;
        }
    } else if (player.play_task != 0) {
        finish_task(player.play_task);
        player.play_task = 0;
    }
    if (lokum_rig_ >= 0 && lokum.mode != CompanionMode::Absent) {
        companion_clip();
        lokum_puppet_.set_root_yaw(lokum.world_pos, 90.0f * lokum.facing);
        lokum_puppet_.set_look_target(lokum.has_look_target ? &lokum.look_target : nullptr);
        if (flames[0].lit) lokum_puppet_.set_outfit("glass", params_->bands[hour_band(*params_, flames[0].hour)].id);
        lokum_puppet_.update(dt, wind);
        lokum_puppet_.clear_events();
    }
    for (std::size_t i = 0; i < actor_puppets_.size(); ++i) {
        ActorState& a = actors[i];
        if (actor_rig_[i] < 0) {
            if (a.play_task != 0) {
                finish_task(a.play_task);
                a.play_task = 0;
            }
            continue;
        }
        Puppet& p = actor_puppets_[i];
        p.set_root_yaw(a.pos + Vec3{a.params[0], a.params[1], a.params[2]}, a.yaw + a.params[3]);
        const Vec3 lp = body_->position() + Vec3{0.0f, 1.4f, 0.0f};
        p.set_look_target(a.looking ? &lp : nullptr);
        p.update(dt, wind);
        p.clear_events();
        if (a.play_task != 0 && (p.finished() || !task_running(a.play_task))) {
            finish_task(a.play_task);
            a.play_task = 0;
            a.clip_dirty = true;
        }
    }
    // shot / shot_end tasks finish when the blend settles
    for (std::size_t i = 0; i < tasks_.size(); ++i) {
        TaskSlot& t = tasks_[i];
        if (t.active && t.kind == TaskKind::Shot && camera.shot_settled()) t.active = false;
    }
}

// ================================================================ frame

void World::drain_audio(std::vector<AudioCmd>& out) {
    audio.drain(out);
    out.insert(out.end(), audio_out_.begin(), audio_out_.end());
    audio_out_.clear();
}

void World::clear_frame_events() {
    camera.clear_cut();
    particles.clear_bursts();
}

void World::fill_frame(FrameView& out, bool safe, bool hour_debug) {
    const Chapter& c = *chapter;
    const HourParams& hp = *params_;
    out.t = time.t;
    out.hour = hour_of(time.t);
    auto intern = [this](std::string_view s) { return names_.intern(s); };

    // statics once per chapter
    if (!statics_sent_) {
        out.statics.clear();
        out.statics.reserve(c.statics.size());
        for (const StaticItem& s : c.statics) {
            StaticPlacement p;
            p.asset = s.asset >= 0 ? intern(c.assets[static_cast<std::size_t>(s.asset)]) : -1;
            p.xform = s.xform;
            p.layer = static_cast<Layer>(s.layer <= 4 ? s.layer : 1);
            p.cast_shadows = s.cast_shadows;
            out.statics.push_back(p);
        }
        out.static_revision = revision_base_ + (++statics_revision_);
        statics_sent_ = true;
    }

    // dynamics: props, items, gears
    out.dynamics.clear();
    for (std::size_t i = 0; i < c.props.size(); ++i) {
        const Prop& spec = c.props[i];
        const PropState& p = props[i];
        if (spec.asset < 0) continue;
        DynamicInstance d;
        d.id = prop_id_base + static_cast<std::uint32_t>(i);
        d.asset = intern(c.assets[static_cast<std::size_t>(spec.asset)]);
        d.xform = p.world;
        d.visible = p.shown;
        d.emissive = p.emissive;
        d.opacity = p.opacity;
        d.cast_shadows = spec.cast_shadows;
        if (spec.flame.present && spec.flame.glass && !safe) {
            const std::int32_t f = find_flame(c, EntityRef{EntityKind::Prop, static_cast<Index>(i)});
            if (f >= 0 && flames[static_cast<std::size_t>(f)].lit) {
                d.has_tint = true;  // R7.2: the glass shows the band of the flame's hour
                d.tint = hour_band_color(hp, hour_band(hp, flames[static_cast<std::size_t>(f)].hour));
            }
        }
        out.dynamics.push_back(d);
    }
    for (std::size_t i = 0; i < c.items.size(); ++i) {
        const ItemSpec& spec = c.items[i];
        const ItemState& it = items[i];
        if (spec.asset < 0) continue;
        DynamicInstance d;
        d.id = item_id_base + static_cast<std::uint32_t>(i);
        d.asset = intern(c.assets[static_cast<std::size_t>(spec.asset)]);
        d.xform = it.world;
        d.visible = it.where == ItemWhere::World || it.where == ItemWhere::Held || it.where == ItemWhere::Slot;
        if (spec.flame.present && spec.flame.glass && !safe) {
            const std::int32_t f = find_flame(c, EntityRef{EntityKind::Item, static_cast<Index>(i)});
            if (f >= 0 && flames[static_cast<std::size_t>(f)].lit) {
                d.has_tint = true;
                d.tint = hour_band_color(hp, hour_band(hp, flames[static_cast<std::size_t>(f)].hour));
            }
        }
        out.dynamics.push_back(d);
    }
    {
        gear_scratch_.clear();
        puzzles.emit_gears(gear_scratch_);
        for (const Puzzles::GearInstance& g : gear_scratch_) {
            if (g.item < 0 || static_cast<std::size_t>(g.item) >= c.items.size() || c.items[static_cast<std::size_t>(g.item)].asset < 0) continue;
            DynamicInstance d;
            d.id = g.id;
            d.asset = intern(c.assets[static_cast<std::size_t>(c.items[static_cast<std::size_t>(g.item)].asset)]);
            d.xform.pos = g.pos;
            d.xform.rot = quat_from_roll_deg(g.roll_deg);
            out.dynamics.push_back(d);
        }
    }

    // puppets with parts and joints (stable rig order)
    out.puppets.clear();
    out.puppet_parts.clear();
    out.puppet_joints.clear();
    auto emit = [&](const Puppet& pp, std::int32_t rig, bool visible, std::vector<NameId>& assets, bool tint_glass) {
        if (rig < 0) return;
        if (assets.size() != pp.part_count()) {
            assets.clear();
            for (std::size_t k = 0; k < pp.part_count(); ++k) {
                const std::string_view a = pp.part_asset(k);
                assets.push_back(a.empty() ? -1 : intern(a));
            }
        }
        PuppetView v;
        pp.emit_parts(v, out.puppet_parts, assets);
        v.rig = intern(rig_ids_[static_cast<std::size_t>(rig)]);
        v.visible = visible;
        joint_scratch_.clear();
        pp.emit_joints(joint_scratch_, nullptr);
        v.first_joint = static_cast<std::uint32_t>(out.puppet_joints.size());
        v.joint_count = static_cast<std::uint32_t>(joint_scratch_.size());
        out.puppet_joints.insert(out.puppet_joints.end(), joint_scratch_.begin(), joint_scratch_.end());
        if (tint_glass && !safe && flames[0].lit) {
            const Rig* r = pp.rig();
            const Color tint = hour_band_color(hp, hour_band(hp, flames[0].hour));
            for (std::uint32_t k = 0; k < v.part_count && r != nullptr && k < r->parts.size(); ++k) {
                const RigPart& rp = r->parts[k];
                if (rp.set == "glass" || starts_with(rp.name, "glass")) {
                    PuppetPart& part = out.puppet_parts[v.first_part + k];
                    part.has_tint = true;
                    part.tint = tint;
                }
            }
        }
        out.puppets.push_back(v);
    };
    if (part_assets_.size() != actor_puppets_.size() + 2) part_assets_.assign(actor_puppets_.size() + 2, std::vector<NameId>{});
    emit(lale_puppet_, lale_rig_, true, part_assets_[0], false);
    if (lokum.mode != CompanionMode::Absent) emit(lokum_puppet_, lokum_rig_, true, part_assets_[1], true);
    for (std::size_t i = 0; i < actor_puppets_.size(); ++i) {
        const ActorState& a = actors[i];
        emit(actor_puppets_[i], actor_rig_[i], a.visible && a.opacity > 0.5f && a.params[4] > 0.5f, part_assets_[i + 2], false);
    }
    // rigs: joint names once per rig used
    out.rigs.clear();
    out.rig_joint_names.clear();
    out.rig_joint_parents.clear();
    for (std::size_t r = 0; r < rigs_.size(); ++r) {
        RigJointsView rv;
        rv.rig = intern(rig_ids_[r]);
        rv.first = static_cast<std::uint32_t>(out.rig_joint_names.size());
        rv.count = static_cast<std::uint32_t>(rigs_[r].joints.size());
        for (const RigJoint& j : rigs_[r].joints) {
            out.rig_joint_names.push_back(intern(j.name));
            out.rig_joint_parents.push_back(j.parent);
        }
        out.rigs.push_back(rv);
    }

    // lights: authored, then pool lights (layer 3)
    out.lights.clear();
    for (std::size_t i = 0; i < c.lights.size(); ++i) {
        const LightSpec& spec = c.lights[i];
        const LightState& l = lights[i];
        LightView v;
        v.id = 1u + static_cast<std::uint32_t>(i);
        v.kind = static_cast<LightKind>(spec.kind <= 1 ? spec.kind : 0);
        v.pos = l.pos;
        v.dir = l.dir;
        v.color = l.color;
        float cd = (l.visible && !l.blink_hidden) ? l.cd : 0.0f;
        if (spec.flicker > 0.0f) cd *= max_of(0.0f, 1.0f + spec.flicker * value_noise_1d(flicker_t_ * 7.0f, 17u + static_cast<std::uint32_t>(i)));
        v.intensity_cd = cd;
        v.radius_m = l.radius;
        v.inner_cone_deg = spec.cone_inner;
        v.outer_cone_deg = spec.cone_outer;
        v.source_radius_m = spec.source_radius;
        v.shadows = spec.shadows;
        out.lights.push_back(v);
    }
    // pools (data for layers 2-4)
    out.hour_pools.clear();
    out.motes.clear();
    const std::vector<HourSource>& srcs = hours.sources();
    const std::vector<HourSourceResult>& sres = hours.source_results();
    for (std::size_t i = 0; i < srcs.size() && i < sres.size(); ++i) {
        const HourSource& s = srcs[i];
        float strength = 1.0f;
        if (s.kind != HourSourceKind::Beam) {
            std::int32_t f = -1;
            if (s.id == 1) f = 0;
            else if (s.id == 2) f = held_flame();
            else f = find_flame(c, EntityRef{EntityKind::Prop, static_cast<Index>(s.id - 100u)});
            if (f >= 0) strength = flames[static_cast<std::size_t>(f)].strength;
        } else if (sres[i].quiet) {
            strength = 0.0f;
        }
        HourPoolView pv;
        make_pool_view(hp, s, sres[i], strength, hours.segments().data(), static_cast<std::int32_t>(hours.segments().size()), pv);
        out.hour_pools.push_back(pv);
    }
    out.mote_asset = intern("cmn_mote");
    if (!safe) {
        for (const HourPoolView& pv : out.hour_pools) emit_pool_motes(hp, pv, seed_, flicker_t_, sky_view.sun_lux, out.motes);
        // pool lights: settled Lokum and the two prop flames nearest the frame centre cast shadows
        const float centre_x = camera.state().target.x;
        std::int32_t shadow_props[2] = {-1, -1};
        float shadow_d[2] = {1.0e9f, 1.0e9f};
        for (std::size_t i = 0; i < out.hour_pools.size(); ++i) {
            const HourPoolView& pv = out.hour_pools[i];
            if (pv.kind != HourSourceKind::Prop) continue;
            const float d = abs_of(pv.center.x - centre_x);
            if (d < shadow_d[0]) {
                shadow_d[1] = shadow_d[0];
                shadow_props[1] = shadow_props[0];
                shadow_d[0] = d;
                shadow_props[0] = static_cast<std::int32_t>(i);
            } else if (d < shadow_d[1]) {
                shadow_d[1] = d;
                shadow_props[1] = static_cast<std::int32_t>(i);
            }
        }
        std::int32_t shadowed = 0;
        for (std::size_t i = 0; i < out.hour_pools.size(); ++i) {
            const HourPoolView& pv = out.hour_pools[i];
            if (pv.kind == HourSourceKind::Beam || pv.reach_m <= 0.0f) continue;
            LightView v;
            v.id = 5000u + pv.id;
            v.kind = LightKind::Point;
            v.pos = pv.center;
            v.color = lerp(hp.light.candle_warm, pool_light_color(hp, pv.band), pv.strength);
            float cd = hp.light.lamp_cd;
            if (pv.kind == HourSourceKind::Lantern) cd = hp.light.lokum_cd;
            else if (pv.kind == HourSourceKind::Hand) {
                cd = hp.light.taper_cd;
                const std::int32_t hf = held_flame();
                if (hf >= 0) {
                    const float icd = c.items[static_cast<std::size_t>(c.flames[static_cast<std::size_t>(hf)].index)].flame.cd;
                    if (icd >= 0.0f) cd = icd;
                }
            } else if (pv.kind == HourSourceKind::Prop) {
                const float pcd = c.props[static_cast<std::size_t>(pv.id - 100u)].flame.cd;
                if (pcd >= 0.0f) cd = pcd;
            }
            cd *= 1.0f + 0.06f * value_noise_1d(flicker_t_ * 9.0f, 101u + pv.id);  // flames keep moving (also in a hold)
            v.intensity_cd = cd;
            v.radius_m = pool_light_radius(hp, pv.reach_m);
            v.pool = pv.id;
            bool want = false;
            if (pv.kind == HourSourceKind::Lantern) want = lokum.settled;
            else if (pv.kind == HourSourceKind::Prop) want = static_cast<std::int32_t>(i) == shadow_props[0] || static_cast<std::int32_t>(i) == shadow_props[1];
            if (want && shadowed < hp.light.max_shadowed) {
                v.shadows = true;
                ++shadowed;
            }
            out.lights.push_back(v);
        }
    }
    out.hour_anchors.clear();
    if (hour_debug || hour_debug_) {
        for (std::size_t i = 0; i < c.places.size() && i < hours.results().size(); ++i) {
            const PlaceRef& p = c.places[i];
            EntityRef e;
            switch (p.kind) {
                case PlaceKind::Prop: e = EntityRef{EntityKind::Prop, p.index}; break;
                case PlaceKind::Light: e = EntityRef{EntityKind::Light, p.index}; break;
                case PlaceKind::Actor: e = EntityRef{EntityKind::Actor, p.index}; break;
                case PlaceKind::Emitter: e = EntityRef{EntityKind::Emitter, p.index}; break;
                case PlaceKind::Sound: break;
            }
            HourAnchorView v;
            std::string_view id = is_none(e) ? std::string_view() : entity_id(c, e);
            if (p.kind == PlaceKind::Sound && p.index >= 0 && static_cast<std::size_t>(p.index) < c.audio.emitters.size()) {
                id = c.audio.emitters[static_cast<std::size_t>(p.index)].id;
            }
            v.entity = intern(id);
            v.pos = p.anchor;
            v.owner = hours.results()[i].owner;
            v.hour = local_hour_of_place(static_cast<std::int32_t>(i));
            v.band = static_cast<std::uint8_t>(hour_band(hp, v.hour));
            out.hour_anchors.push_back(v);
        }
    }

    out.sky = sky_view;
    camera.fill(out.camera);

    // particles
    emitter_kind_scratch_.clear();
    for (const EmitterSpec& e : c.emitters) emitter_kind_scratch_.push_back(e.kind == no_str ? -1 : intern(str_of(c, e.kind)));
    particles.fill(emitter_live, emitter_kind_scratch_, out.emitters, out.particles);
    out.beams.clear();
    puzzles.emit_beams(out.beams);

    // audio: music, ambience, emitters, pool voices (layer 4)
    out.audio.loops.clear();
    audio.fill(out.audio, intern);
    if (!safe) {
        const Vec3 lp = body_->position();
        for (const HourPoolView& pv : out.hour_pools) {
            if (pv.quiet || pv.strength <= 0.0f || pv.kind == HourSourceKind::Beam) continue;
            const float d = max_of(0.0f, distance(lp, pv.center) - pv.reach_m);
            const float g = pv.strength * clamp01(1.0f - d / 6.0f) * audio.duck();
            if (g <= 0.0f) continue;
            const std::string& voice = hp.bands[pv.band < hour_band_count ? pv.band : 0].voice;
            if (!voice.empty()) {
                AudioLoop l;
                l.id = 7000u + pv.id;
                l.sound = intern(voice);
                l.bus = AudioBus::Ambience;
                l.gain = g;
                l.pos = pv.center;
                out.audio.loops.push_back(l);
            }
            for (std::size_t k = 0; k < c.hour_voices.size(); ++k) {
                const HourVoiceExtra& x = c.hour_voices[k];
                if (x.band != static_cast<std::int32_t>(pv.band) || x.sound == no_str) continue;
                AudioLoop l;
                l.id = 100000u * static_cast<std::uint32_t>(k + 1) + 7000u + pv.id;
                l.sound = intern(str_of(c, x.sound));
                l.bus = AudioBus::Ambience;
                l.gain = g * x.gain;
                l.pos = pv.center;
                out.audio.loops.push_back(l);
            }
        }
    }
    const Settings& st = config_.settings;
    out.audio.bus_master = st.volume_master;
    out.audio.bus_music = st.volume_music;
    out.audio.bus_ambience = st.volume_ambience;
    out.audio.bus_sfx = st.volume_sfx;
    out.audio.bus_voice = st.volume_voice;
    out.audio.listener = body_->position();

    // names last: everything above may have interned
    if (names_.revision() != frame_names_revision_) {
        out.names = names_.names();
        frame_names_revision_ = names_.revision();
    }
    out.names_revision = revision_base_ + names_.revision();
}

// ================================================================ snapshots (CORE_ARCHITECTURE 7.5)

void World::make_snapshot(ChapterSnapshot& s) const {
    const Chapter& c = *chapter;
    s = ChapterSnapshot{};
    s.t = time.t;
    json::Value rj;
    rules.save(rj);
    if (const json::Value* v = rj.find("vars")) {
        for (std::size_t i = 0; i < v->size(); ++i) s.vars.emplace_back(v->member(i).key, v->member(i).value.as_float(0.0f));
    }
    if (const json::Value* v = rj.find("fired")) {
        for (std::size_t i = 0; i < v->size(); ++i) {
            s.fired.emplace_back(v->member(i).key, static_cast<std::int32_t>(v->member(i).value.as_double(0.0)));
        }
    }
    if (const json::Value* v = rj.find("used")) {
        for (std::size_t i = 0; i < v->size(); ++i) {
            s.used.emplace_back(v->member(i).key, static_cast<std::int32_t>(v->member(i).value.as_double(0.0)));
        }
    }
    if (const json::Value* v = rj.find("scripts_done")) {
        for (std::size_t i = 0; i < v->size(); ++i) s.scripts_done.emplace_back(v->at(i).as_string());
    }
    const RailPos rp = body_->rail_pos();
    if (rp.segment >= 0) {
        s.lale.seg = c.segments[static_cast<std::size_t>(rp.segment)].id;
        s.lale.s = rp.s;
    }
    s.lale.facing = body_->facing();
    s.lale.has_pos = true;
    s.lale.pos = body_->position();
    if (player.held_item >= 0) s.lale.holding = c.items[static_cast<std::size_t>(player.held_item)].id;
    s.lokum.mode = std::string(lokum_mode_word(lokum.mode));
    if (lokum.pos.segment >= 0) {
        s.lokum.seg = c.segments[static_cast<std::size_t>(lokum.pos.segment)].id;
        s.lokum.s = lokum.pos.s;
    }
    if (lokum.spot >= 0) s.lokum.spot = c.spots[static_cast<std::size_t>(lokum.spot)].id;
    auto save_flame = [&](std::size_t f) {
        SaveFlame sf;
        sf.lit = flames[f].lit;
        sf.hour = flames[f].hour;
        sf.serial = flames[f].serial;
        sf.reach = flames[f].reach_time > 0.0f ? flames[f].reach_to : flames[f].reach;
        return sf;
    };
    s.lokum.flame = save_flame(0);
    s.lokum.flame.reach = -1.0f;  // Lokum's reach follows his mode
    for (std::size_t f = 1; f < c.flames.size(); ++f) {
        const FlameRef& fr = c.flames[f];
        if (fr.owner == FlameOwner::Prop) s.flames.emplace_back(c.props[static_cast<std::size_t>(fr.index)].id, save_flame(f));
    }
    for (std::size_t i = 0; i < c.items.size(); ++i) {
        const ItemState& it = items[i];
        SaveItem si;
        si.id = c.items[i].id;
        switch (it.where) {
            case ItemWhere::Held: si.where = "held"; break;
            case ItemWhere::Slot: si.where = it.slot >= 0 ? c.slots[static_cast<std::size_t>(it.slot)].id : "home"; break;
            case ItemWhere::World:
                si.where = cat({fmt_num(static_cast<double>(it.pos.x), 4), ",", fmt_num(static_cast<double>(it.pos.y), 4), ",",
                                fmt_num(static_cast<double>(it.pos.z), 4)});
                break;
            default: si.where = std::string(item_where_word(it.where)); break;
        }
        const std::int32_t f = find_flame(c, EntityRef{EntityKind::Item, static_cast<Index>(i)});
        if (f >= 0) {
            si.has_flame = true;
            si.flame = save_flame(static_cast<std::size_t>(f));
        }
        s.items.push_back(si);
    }
    for (std::size_t i = 0; i < c.slots.size(); ++i) {
        s.slots.emplace_back(c.slots[i].id, slots[i].item >= 0 ? c.items[static_cast<std::size_t>(slots[i].item)].id : std::string());
    }
    for (std::size_t i = 0; i < c.props.size(); ++i) {
        if (c.props[i].poses.size() <= 1) continue;
        const Index pose = props[i].pose;
        s.poses.emplace_back(c.props[i].id, std::string(str_of(c, c.props[i].poses[static_cast<std::size_t>(pose)].name)));
    }
    for (std::size_t i = 0; i < c.actors.size(); ++i) {
        const ActorState& a = actors[i];
        const char* m = a.mode == ActorMode::Hidden ? "hidden" : (a.mode == ActorMode::Scripted ? "scripted" : "schedule");
        s.actors.emplace_back(c.actors[i].id, m);
    }
}

bool World::restore_snapshot(const json::Value& snapshot, std::vector<std::string>& errors) {
    const Chapter& c = *chapter;
    ChapterSnapshot s;
    snapshot_from_json(snapshot, s, errors);
    const bool rules_ok = rules.load(snapshot, errors);
    time.t = time_clamp(time_spec, s.t);
    time.velocity = 0.0f;
    time.tween = false;
    time.raised = false;
    time.raise_blend = 0.0f;
    rules.reset_sky_clock(time.t);
    refresh_builtins();
    // Lale
    const EntityRef seg = s.lale.seg.empty() ? EntityRef{} : find_entity(c, s.lale.seg);
    if (seg.kind == EntityKind::Segment) {
        RailPos rp;
        rp.segment = seg.index;
        rp.s = s.lale.s;
        body_->place_rail(rp, s.lale.facing);
        if (body_->rail_pos().segment < 0 && s.lale.has_pos) body_->place(s.lale.pos, s.lale.facing);
    } else if (s.lale.has_pos) {
        body_->place(s.lale.pos, s.lale.facing);
    }
    player = PlayerState{};
    player.facing_blend = body_->facing();
    kneel = KneelState{};
    script_lock_ = 0;
    // items and slots
    for (SlotState& sl : slots) sl.item = no_index;
    for (const SaveItem& si : s.items) {
        const EntityRef e = find_entity(c, si.id);
        if (e.kind != EntityKind::Item) continue;
        ItemState& it = items[static_cast<std::size_t>(e.index)];
        it.slot = no_index;
        if (si.where == "held") {
            it.where = ItemWhere::Held;
            player.held_item = e.index;
        } else if (si.where == "hidden") {
            it.where = ItemWhere::Hidden;
        } else if (si.where == "used") {
            it.where = ItemWhere::Used;
        } else {
            const EntityRef se = find_entity(c, si.where);
            if (se.kind == EntityKind::Slot) {
                it.where = ItemWhere::Slot;
                it.slot = se.index;
                slots[static_cast<std::size_t>(se.index)].item = e.index;
            } else {
                std::vector<std::string_view> parts;
                split(si.where, ',', parts);
                float xyz[3] = {0.0f, 0.0f, 0.0f};
                bool ok = parts.size() == 3;
                for (std::size_t k = 0; ok && k < 3; ++k) ok = parse_float(trim(parts[k]), xyz[k]);
                if (ok) {
                    it.where = ItemWhere::World;
                    it.pos = Vec3{xyz[0], xyz[1], xyz[2]};
                } else {
                    item_to_home(e.index);
                }
            }
        }
    }
    // flames
    auto load_flame = [&](std::size_t f, const SaveFlame& sf, bool keep_reach) {
        FlameState& fs = flames[f];
        fs.lit = sf.lit;
        fs.hour = hour_of(sf.hour);
        fs.serial = sf.serial;
        fs.bloom_t = -1.0f;
        fs.reach_time = 0.0f;
        fs.reach_task = 0;
        if (keep_reach && sf.reach >= 0.0f) {
            fs.reach = sf.reach;
            fs.reach_to = sf.reach;
            fs.reach_from = sf.reach;
        }
    };
    load_flame(0, s.lokum.flame, false);
    for (const auto& pf : s.flames) {
        const EntityRef e = find_entity(c, pf.first);
        const std::int32_t f = find_flame(c, e);
        if (f > 0) load_flame(static_cast<std::size_t>(f), pf.second, true);
    }
    for (const SaveItem& si : s.items) {
        const EntityRef e = find_entity(c, si.id);
        const std::int32_t f = find_flame(c, e);
        if (f > 0 && si.has_flame) {
            load_flame(static_cast<std::size_t>(f), si.flame, true);
            if (player.held_item != e.index) flames[static_cast<std::size_t>(f)].lit = false;  // R1.5
        }
    }
    // the kindle counter continues after the oldest-to-youngest order just restored (R2.2):
    // every flame kindled from now on is younger than every flame in the save
    {
        std::uint64_t top = 0;
        for (const FlameState& fs : flames) top = max_of(top, fs.serial);
        next_serial_ = top + 1u;
    }
    // Lokum (a hint walk is never saved: K2)
    lokum.path.clear();
    lokum.arrived = true;
    lokum.spot = no_index;
    const EntityRef ls = s.lokum.seg.empty() ? EntityRef{} : find_entity(c, s.lokum.seg);
    if (ls.kind == EntityKind::Segment) {
        lokum.pos.segment = ls.index;
        lokum.pos.s = clamp_of(s.lokum.s, 0.0f, rail.length(ls.index));
    }
    const std::string& m = s.lokum.mode;
    if (lokum.mode != CompanionMode::Absent) {
        if (m == "asleep") lokum.mode = CompanionMode::Asleep;
        else if (m == "pack") lokum.mode = CompanionMode::Pack;
        else if (m == "sent" || m == "at_goal") lokum.mode = CompanionMode::AtGoal;
        else if (m == "stay") lokum.mode = CompanionMode::Stay;
        else lokum.mode = CompanionMode::Follow;
    }
    if (!s.lokum.spot.empty()) {
        const EntityRef sp = find_entity(c, s.lokum.spot);
        if (sp.kind == EntityKind::Spot) lokum.spot = sp.index;
    }
    lokum.world_pos = rail.point(lokum.pos);
    lokum.prev_world = lokum.world_pos;
    lokum.hint_walked = false;
    lokum.no_progress_time = 0.0f;
    lokum.last_progress_serial = rules.progress_serial();
    lokum.settled = lokum.mode == CompanionMode::AtGoal || lokum.mode == CompanionMode::Stay || lokum.mode == CompanionMode::Asleep;
    {
        FlameState& f0 = flames[0];
        f0.reach = lokum.settled ? params_->lokum.settled_reach : params_->lokum.walk_reach;
        f0.reach_from = f0.reach;
        f0.reach_to = f0.reach;
        f0.reach_t = 10.0f;
    }
    // poses and actors
    for (const auto& pp : s.poses) {
        const EntityRef e = find_entity(c, pp.first);
        if (e.kind != EntityKind::Prop) continue;
        const Index pose = find_pose(c, e.index, find_string(c, pp.second));
        PropState& p = props[static_cast<std::size_t>(e.index)];
        p.pose = pose == no_index ? 0 : pose;
        p.from_pose = p.pose;
        p.tween_t = 1.0f;
        p.task = 0;
    }
    for (std::size_t i = 0; i < actors.size(); ++i) {
        ActorState& a = actors[i];
        a = ActorState{};
        a.binds.assign(c.actors[i].binds.size(), BindState{});
        a.pos = resolve_anchor(c.actors[i].at);
        a.yaw = c.actors[i].yaw;
        a.speed = c.actors[i].speed;
        a.visible = c.actors[i].visible;
        a.opacity = a.visible ? 1.0f : 0.0f;
    }
    for (const auto& am : s.actors) {
        const EntityRef e = find_entity(c, am.first);
        if (e.kind == EntityKind::Actor && am.second == "hidden") {
            actors[static_cast<std::size_t>(e.index)].mode = ActorMode::Hidden;
            actors[static_cast<std::size_t>(e.index)].visible = false;
            actors[static_cast<std::size_t>(e.index)].opacity = 0.0f;
        }
    }
    // K2: the hysteresis memory, the dwell and binding smoothing are cleared and resolved fresh
    for (PropState& p : props) reset_bind_states(p.binds);
    for (LightState& l : lights) reset_bind_states(l.binds);
    for (std::vector<BindState>& eb : emitter_binds) reset_bind_states(eb);
    reset_bind_states(sky_binds);
    hours.clear_memory();
    for (TaskSlot& t : tasks_) t.active = false;
    camera.snap();
    write_flame_vars();
    step_sky(0.0f);
    step_gates();
    hours_dirty = true;
    step_hour_field(0.0f);
    for (std::size_t i = 0; i < place_dwell.size(); ++i) {
        hour_dwell_snap(place_dwell[i], local_hour_of_place(static_cast<std::int32_t>(i)), hours.results()[i].owner);
    }
    step_actors(0.0f);
    step_props(0.0f);
    camera.update(0.0f, body_->position(), body_->facing());
    return rules_ok;
}

}  // namespace st
