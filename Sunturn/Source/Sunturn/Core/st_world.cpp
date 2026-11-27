// st_world.cpp - the running chapter: the step, the player state machine on top of the body,
// the companion, actors, props, items, rules glue, interactions, world actions and queries.
// Owner: M3. The hour-light (flames, the hour field, kindle / meet / put out) is in
// st_world_hour.cpp; frames, puppets and snapshots in st_world_frame.cpp.
#include "st_world.h"

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "st_catalog.h"
#include "st_curve.h"
#include "st_str.h"

namespace st {

namespace {

constexpr std::size_t task_capacity = 256;
constexpr float interact_hold_s = 0.6f;   // R10: tap and hold told apart on release

float yaw_for_facing(float facing) { return facing >= 0.0f ? 90.0f : -90.0f; }

bool in_box(Vec3 p, Vec3 lo, Vec3 hi) {
    return p.x >= lo.x && p.x <= hi.x && p.y >= lo.y && p.y <= hi.y && p.z >= lo.z && p.z <= hi.z;
}

float flat_dist(Vec3 a, Vec3 b) { return abs_of(a.x - b.x); }

}  // namespace

// ================================================================ NameTable

void NameTable::clear() {
    names_.clear();
    index_.clear();
    ++revision_;
}

NameId NameTable::intern(std::string_view s) {
    std::size_t lo = 0;
    std::size_t hi = index_.size();
    while (lo < hi) {
        const std::size_t mid = (lo + hi) / 2;
        if (std::string_view(index_[mid].first) < s) lo = mid + 1;
        else hi = mid;
    }
    if (lo < index_.size() && index_[lo].first == s) return index_[lo].second;
    const NameId id = static_cast<NameId>(names_.size());
    names_.emplace_back(s);
    index_.insert(index_.begin() + static_cast<std::ptrdiff_t>(lo), std::make_pair(std::string(s), id));
    ++revision_;
    return id;
}

// ================================================================ construction, tasks

World::World() = default;
World::~World() = default;

std::uint32_t World::new_task(TaskKind kind, Index ref) {
    for (std::size_t i = 0; i < tasks_.size(); ++i) {
        TaskSlot& t = tasks_[i];
        if (t.active) continue;
        t.active = true;
        t.kind = kind;
        t.ref = ref;
        t.gen = (t.gen + 1u) & 0xffffffu;
        if (t.gen == 0) t.gen = 1;
        return (t.gen << 8) | static_cast<std::uint32_t>(i + 1);
    }
    if (log_ != nullptr) log_->warn("world: more than 256 running world tasks; an action completes at once");
    return 0;
}

void World::finish_task(std::uint32_t task) {
    if (task == 0) return;
    const std::size_t slot = static_cast<std::size_t>(task & 0xffu);
    if (slot == 0 || slot > tasks_.size()) return;
    TaskSlot& t = tasks_[slot - 1];
    if (t.active && t.gen == (task >> 8)) t.active = false;
}

bool World::task_running(std::uint32_t task) const {
    if (task == 0) return false;
    const std::size_t slot = static_cast<std::size_t>(task & 0xffu);
    if (slot == 0 || slot > tasks_.size()) return false;
    const TaskSlot& t = tasks_[slot - 1];
    return t.active && t.gen == (task >> 8);
}

void World::cancel_task(std::uint32_t task) {
    if (!task_running(task)) return;
    const TaskSlot& t = tasks_[static_cast<std::size_t>(task & 0xffu) - 1];
    switch (t.kind) {
        case TaskKind::LaleGo:
            player.going = false;
            if (player.mode == PlayerMode::Scripted) player.mode = PlayerMode::Walk;
            break;
        case TaskKind::LokumGo:
            if (lokum.mode == CompanionMode::Scripted) lokum.arrived = true;
            break;
        case TaskKind::HourTo: time.tween = false; break;
        default: break;
    }
    finish_task(task);
}

// ================================================================ init

bool World::init(const Chapter& c, const Catalog& catalog, Log& log, const WorldConfig& config) {
    chapter = &c;
    catalog_ = &catalog;
    log_ = &log;
    config_ = config;
    seed_ = config.seed;
    params_ = &catalog.game().hour_light;
    tasks_.assign(task_capacity, TaskSlot{});
    owned_lenses = config.owned_lenses;
    complete = false;
    script_lock_ = 0;
    hold_left_ = 0;
    step_index = 0;
    next_serial_ = 1;
    flicker_t_ = 0.0f;

    time_spec = c.time;
    time_mode = c.time.mode;
    time = TimeState{};
    time.t = config.start_hour >= 0.0f ? time_clamp(c.time, time_for_hour(c.time, c.time.start, config.start_hour))
                                       : c.time.start;
    rail.init(c);
    rules.init(c, log);
    puzzles.init(c);
    camera.init(c);
    particles.init(c, seed_);
    audio.init(c, &catalog, seed_);
    std::vector<std::string> sky_errors;
    sky.init(c, catalog, sky_errors);
    sky.set_seed(static_cast<std::uint32_t>(seed_ & 0xffffffffu) ^ 0x5u);
    for (const std::string& e : sky_errors) log.warn(e);
    sky_binds.assign(c.sky.binds.size(), BindState{});
    segment_open.assign(c.segments.size(), 1);
    ride_done.assign(c.rides.size(), 0);

    // body
    {
        std::unique_ptr<PlayerBody> inner = config.body_factory ? config.body_factory() : nullptr;
        if (!inner) inner = std::make_unique<RailBody>();
        body_ = std::make_unique<GuardedBody>(std::move(inner));  // the seam trusts no body (finite values only)
        body_faults_logged_ = 0;
    }
    body_->init(c);
    const Vec3 start_pos = c.start.at.kind == AnchorKind::Rail ? rail.point(c.start.at.rail) + c.start.at.pos : c.start.at.pos;
    if (c.start.at.kind == AnchorKind::Rail) body_->place_rail(c.start.at.rail, c.start.facing);
    else body_->place(start_pos, c.start.facing);
    player = PlayerState{};
    player.facing_blend = c.start.facing < 0.0f ? -1.0f : 1.0f;
    lale_prev_ = body_->position();

    // Lokum
    lokum = CompanionState{};
    lokum.path.reserve(c.segments.size() + 2);
    switch (c.start.lokum) {
        case CompanionStart::Follow: lokum.mode = CompanionMode::Follow; break;
        case CompanionStart::Asleep: lokum.mode = CompanionMode::Asleep; break;
        case CompanionStart::Absent: lokum.mode = CompanionMode::Absent; break;
    }
    if (c.start.has_lokum_at) lokum.pos = rail.resolve(c.start.lokum_at, Who::Companion);
    else lokum.pos = rail.nearest(body_->position() - Vec3{c.start.facing * lokum_tuning.follow_gap, 0.0f, 0.0f}, Who::Companion);
    lokum.world_pos = rail.point(lokum.pos);
    lokum.prev_world = lokum.world_pos;
    lokum.facing = c.start.facing;
    lokum.last_progress_serial = rules.progress_serial();

    // props, lights, items, slots, actors, emitters
    props.assign(c.props.size(), PropState{});
    for (std::size_t i = 0; i < c.props.size(); ++i) {
        PropState& p = props[i];
        p.pose = c.props[i].initial_pose;
        p.from_pose = p.pose;
        p.binds.assign(c.props[i].binds.size(), BindState{});
    }
    // parents before children
    prop_order_.clear();
    {
        std::vector<std::uint8_t> placed(c.props.size(), 0);
        for (std::size_t pass = 0; pass <= c.props.size() && prop_order_.size() < c.props.size(); ++pass) {
            for (std::size_t i = 0; i < c.props.size(); ++i) {
                if (placed[i] != 0) continue;
                const Anchor& a = c.props[i].at;
                bool ready = true;
                if (a.kind == AnchorKind::Entity && a.entity.kind == EntityKind::Prop && a.entity.index >= 0 &&
                    static_cast<std::size_t>(a.entity.index) < c.props.size() && static_cast<std::size_t>(a.entity.index) != i) {
                    ready = placed[static_cast<std::size_t>(a.entity.index)] != 0;
                }
                if (ready || pass == c.props.size()) {
                    placed[i] = 1;
                    prop_order_.push_back(static_cast<std::int32_t>(i));
                }
            }
        }
    }
    lights.assign(c.lights.size(), LightState{});
    for (std::size_t i = 0; i < c.lights.size(); ++i) lights[i].binds.assign(c.lights[i].binds.size(), BindState{});
    slots.assign(c.slots.size(), SlotState{});
    items.assign(c.items.size(), ItemState{});
    for (std::size_t i = 0; i < c.items.size(); ++i) {
        const ItemSpec& is = c.items[i];
        ItemState& it = items[i];
        if (is.starts_hidden) {
            it.where = ItemWhere::Hidden;
        } else if (is.home_slot >= 0) {
            it.where = ItemWhere::Slot;
            it.slot = is.home_slot;
            slots[static_cast<std::size_t>(is.home_slot)].item = static_cast<Index>(i);
        } else {
            it.where = ItemWhere::World;
            it.pos = resolve_anchor(is.home);
        }
    }
    for (std::size_t i = 0; i < c.slots.size(); ++i) {
        if (c.slots[i].initial >= 0 && slots[i].item == no_index) {
            slots[i].item = c.slots[i].initial;
            ItemState& it = items[static_cast<std::size_t>(c.slots[i].initial)];
            it.where = ItemWhere::Slot;
            it.slot = static_cast<Index>(i);
        }
    }
    if (c.start.holding >= 0) set_held(c.start.holding);
    actors.assign(c.actors.size(), ActorState{});
    for (std::size_t i = 0; i < c.actors.size(); ++i) {
        ActorState& a = actors[i];
        a.pos = resolve_anchor(c.actors[i].at);
        a.yaw = c.actors[i].yaw;
        a.target_yaw = a.yaw;
        a.visible = c.actors[i].visible;
        a.opacity = a.visible ? 1.0f : 0.0f;
        a.binds.assign(c.actors[i].binds.size(), BindState{});
        a.speed = c.actors[i].speed;
    }
    emitter_visible.assign(c.emitters.size(), 1);
    emitter_live.assign(c.emitters.size(), EmitterLive{});
    emitter_binds.assign(c.emitters.size(), std::vector<BindState>{});
    for (std::size_t i = 0; i < c.emitters.size(); ++i) emitter_binds[i].assign(c.emitters[i].binds.size(), BindState{});
    emitter_sound_pos_.assign(c.audio.emitters.size(), Vec3{});
    emitter_sound_here_.assign(c.audio.emitters.size(), 0.0f);

    // hour-light
    rooms.clear();
    for (Index zi : c.rooms) {
        if (zi < 0 || static_cast<std::size_t>(zi) >= c.zones.size()) continue;
        rooms.push_back(HourRoom{c.zones[static_cast<std::size_t>(zi)].lo, c.zones[static_cast<std::size_t>(zi)].hi});
    }
    {
        std::vector<HourAnchor> anchors;
        anchors.reserve(c.places.size());
        for (const PlaceRef& p : c.places) {
            HourAnchor a;
            a.pos = p.anchor;
            a.room = hour_room_of(rooms.data(), static_cast<std::int32_t>(rooms.size()), p.anchor);
            a.lale_shade = p.lale_shade;
            anchors.push_back(a);
        }
        hours.reserve(c.places.size(), c.flames.size() + c.puzzles.size() + 2, 64);
        hours.set_anchors(anchors);
    }
    place_dwell.assign(c.places.size(), HourDwell{});
    rim = RimState{};
    kneel = KneelState{};
    init_flames();
    present = Presentation{};
    hands_focus_ = Focus{};
    fire_focus_ = Focus{};
    up_focus_ = Focus{};
    companion_focus_ = Focus{};
    fire_tracking_ = false;
    cap_tracking_ = false;
    cap_held_ = 0.0f;
    hand_grounded_ = true;
    hands_tracking_ = false;
    statics_sent_ = false;

    init_puppets();
    refresh_builtins();
    rules.reset_sky_clock(time.t);
    // settle everything that depends on positions before the first frame
    step_sky(0.0f);
    step_gates();
    hours_dirty = true;
    step_hour_field(0.0f);
    for (std::size_t i = 0; i < place_dwell.size(); ++i) {
        hour_dwell_snap(place_dwell[i], local_hour_of_place(static_cast<std::int32_t>(i)), hours.results()[i].owner);
    }
    step_actors(0.0f);
    step_props(0.0f);
    camera.snap();
    camera.update(0.0f, body_->position(), body_->facing());
    return true;
}

void World::set_settings(const Settings& s) {
    config_.settings = s;
    lale_puppet_.set_on_twos(s.on_twos);
    lokum_puppet_.set_on_twos(s.on_twos);
    for (Puppet& p : actor_puppets_) p.set_on_twos(s.on_twos);
}

// ================================================================ helpers

void World::refresh_builtins() {
    builtins[static_cast<std::size_t>(Builtin::T)] = time.t;
    builtins[static_cast<std::size_t>(Builtin::Hour)] = hour_of(time.t);
    builtins[static_cast<std::size_t>(Builtin::SunElev)] = sky_view.sun_elevation_deg;
    const Vec2 sxy = body_xy(sky_view.sun_dir);
    builtins[static_cast<std::size_t>(Builtin::SunX)] = sxy.x;
    builtins[static_cast<std::size_t>(Builtin::SunY)] = sxy.y;
    builtins[static_cast<std::size_t>(Builtin::MoonElev)] = sky_view.moon_elevation_deg;
    builtins[static_cast<std::size_t>(Builtin::Pi)] = pi_f;
    builtins[static_cast<std::size_t>(Builtin::Here)] = hour_of(time.t);
    builtins[static_cast<std::size_t>(Builtin::KindleHour)] = 0.0f;
}

EvalContext World::eval_ctx() const {
    EvalContext ctx;
    ctx.vars = rules.values().data();
    ctx.var_count = rules.var_count();
    ctx.builtins = builtins;
    ctx.world = this;
    return ctx;
}

EvalContext World::eval_ctx_here(float here, float* scratch) const {
    for (std::size_t k = 0; k < static_cast<std::size_t>(Builtin::Count); ++k) scratch[k] = builtins[k];
    scratch[static_cast<std::size_t>(Builtin::Here)] = here;
    EvalContext ctx = eval_ctx();
    ctx.builtins = scratch;
    return ctx;
}

float World::eval(ExprId e, float fallback) const {
    if (e == no_expr) return fallback;
    return eval_chapter_expr(*chapter, e, eval_ctx(), fallback);
}

Xform World::entity_xform(EntityRef e, StrId socket) const {
    Xform x;
    const Chapter& c = *chapter;
    const std::size_t i = static_cast<std::size_t>(e.index < 0 ? 0 : e.index);
    std::string_view sock = socket == no_str ? std::string_view() : str_of(c, socket);
    switch (e.kind) {
        case EntityKind::Player:
            if (!sock.empty() && lale_rig_ >= 0) return lale_puppet_.socket_world(sock);
            x.pos = body_->position();
            x.rot = quat_from_yaw_deg(yaw_for_facing(body_->facing()));
            return x;
        case EntityKind::Companion:
            if (!sock.empty() && lokum_rig_ >= 0) return lokum_puppet_.socket_world(sock);
            x.pos = lokum.world_pos;
            x.rot = quat_from_yaw_deg(yaw_for_facing(lokum.facing));
            return x;
        case EntityKind::Actor:
            if (i < actors.size()) {
                if (!sock.empty() && i < actor_puppets_.size() && actor_rig_[i] >= 0) return actor_puppets_[i].socket_world(sock);
                const ActorState& a = actors[i];
                x.pos = a.pos + Vec3{a.params[0], a.params[1], a.params[2]};
                x.rot = quat_from_yaw_deg(a.yaw + a.params[3]);
            }
            return x;
        case EntityKind::Prop:
            if (i < props.size()) {
                x = props[i].world;
                if (!sock.empty() && c.props[i].asset >= 0) {
                    if (const AssetInfo* info = catalog_->asset(c.assets[static_cast<std::size_t>(c.props[i].asset)])) {
                        if (const AssetSocket* s = find_socket(*info, sock)) x = compose(x, s->xform);
                    }
                }
            }
            return x;
        case EntityKind::Item:
            if (i < items.size()) x = items[i].world;
            return x;
        default: {
            Vec3 p;
            if (entity_position(e, p)) x.pos = p;
            return x;
        }
    }
}

Vec3 World::resolve_anchor(const Anchor& a) const {
    switch (a.kind) {
        case AnchorKind::World: return a.pos;
        case AnchorKind::Rail: return rail.point(a.rail) + a.pos;
        case AnchorKind::Entity: {
            const Xform p = entity_xform(a.entity, a.socket);
            return apply_point(p, a.pos);
        }
    }
    return a.pos;
}

bool World::entity_position(EntityRef e, Vec3& out) const {
    const Chapter& c = *chapter;
    if (e.index < 0 && e.kind != EntityKind::Player && e.kind != EntityKind::Companion) return false;
    const std::size_t i = static_cast<std::size_t>(e.index < 0 ? 0 : e.index);
    switch (e.kind) {
        case EntityKind::Player: out = body_->position(); return true;
        case EntityKind::Companion: out = lokum.world_pos; return true;
        case EntityKind::Node:
            if (i >= c.nodes.size()) return false;
            out = c.nodes[i].pos;
            return true;
        case EntityKind::Segment:
            if (i >= c.segments.size()) return false;
            out = c.segments[i].path.point_at(c.segments[i].path.length() * 0.5f);
            return true;
        case EntityKind::Portal:
            if (i >= c.portals.size() || c.portals[i].node < 0) return false;
            out = c.nodes[static_cast<std::size_t>(c.portals[i].node)].pos;
            return true;
        case EntityKind::Zone:
            if (i >= c.zones.size()) return false;
            out = (c.zones[i].lo + c.zones[i].hi) * 0.5f;
            return true;
        case EntityKind::Spot:
            if (i >= c.spots.size()) return false;
            out = resolve_anchor(c.spots[i].at);
            return true;
        case EntityKind::Prop:
            if (i >= props.size()) return false;
            out = props[i].world.pos;
            return true;
        case EntityKind::Light:
            if (i >= lights.size()) return false;
            out = lights[i].pos;
            return true;
        case EntityKind::Actor:
            if (i >= actors.size()) return false;
            out = actors[i].pos + Vec3{actors[i].params[0], actors[i].params[1], actors[i].params[2]};
            return true;
        case EntityKind::Item:
            if (i >= items.size()) return false;
            out = items[i].world.pos;
            return true;
        case EntityKind::Slot:
            if (i >= slots.size()) return false;
            out = slots[i].pos;
            return true;
        case EntityKind::Interactable:
            if (i >= c.interactables.size()) return false;
            out = resolve_anchor(c.interactables[i].at);
            return true;
        case EntityKind::Emitter:
            if (i >= emitter_live.size()) return false;
            out = emitter_live[i].center;
            return true;
        case EntityKind::Ride:
            if (i >= c.rides.size() || c.rides[i].vehicle < 0) return false;
            out = props[static_cast<std::size_t>(c.rides[i].vehicle)].world.pos;
            return true;
        case EntityKind::Shot:
            if (i >= c.camera.shots.size()) return false;
            out = c.camera.shots[i].pos;
            return true;
        default: return false;
    }
}

std::int32_t World::place_of(EntityRef e) const {
    PlaceKind k = PlaceKind::Prop;
    switch (e.kind) {
        case EntityKind::Prop: k = PlaceKind::Prop; break;
        case EntityKind::Light: k = PlaceKind::Light; break;
        case EntityKind::Actor: k = PlaceKind::Actor; break;
        case EntityKind::Emitter: k = PlaceKind::Emitter; break;
        default: return -1;
    }
    return find_place(*chapter, k, e.index);
}

float World::local_hour_of_place(std::int32_t place) const {
    const float sky_h = hour_of(time.t);
    if (place < 0 || static_cast<std::size_t>(place) >= hours.results().size()) return sky_h;
    const HourAnchorResult& r = hours.results()[static_cast<std::size_t>(place)];
    return r.owner == 0 ? sky_h : r.hour;
}

bool World::has_lens(std::string_view id) const {
    for (const std::string& l : owned_lenses) {
        if (l == id) return true;
    }
    return false;
}

std::string_view World::rim_selection() const {
    if (rim.selected < 0 || static_cast<std::size_t>(rim.selected) >= owned_lenses.size()) return "sky";
    return owned_lenses[static_cast<std::size_t>(rim.selected)];
}

bool World::locked() const {
    if (script_lock_ > 0) return true;
    if (kneel.active) return true;
    if (present.notebook_page != no_index) return true;
    if (player.mode == PlayerMode::Portal || player.mode == PlayerMode::Ride || player.mode == PlayerMode::Kneel) return true;
    if (player.mode == PlayerMode::Scripted) return true;
    return false;
}

Vec3 World::player_hand_pos() const {
    if (lale_rig_ >= 0) {
        const Xform h = lale_puppet_.socket_world("hand_r");
        if (distance(h.pos, body_->position()) < 3.0f) return h.pos;
    }
    return body_->position() + Vec3{0.25f * body_->facing(), 1.0f, 0.0f};
}

// ================================================================ items

Vec3 World::item_home_pos(Index item) const {
    const ItemSpec& is = chapter->items[static_cast<std::size_t>(item)];
    if (is.home_slot >= 0) return slots[static_cast<std::size_t>(is.home_slot)].pos;
    return resolve_anchor(is.home);
}

void World::item_leaves_hand(Index item) {
    if (item < 0) return;
    const std::int32_t f = flame_of(EntityRef{EntityKind::Item, item});
    if (f >= 0 && flames[static_cast<std::size_t>(f)].lit) {
        // R1.5: a hand flame goes out when it leaves Lale's hand
        flames[static_cast<std::size_t>(f)].lit = false;
        hours_dirty = true;
    }
    if (player.held_item == item) player.held_item = no_index;
}

void World::set_held(Index item) {
    if (item < 0 || static_cast<std::size_t>(item) >= items.size()) return;
    ItemState& it = items[static_cast<std::size_t>(item)];
    if (it.where == ItemWhere::Slot && it.slot >= 0) slots[static_cast<std::size_t>(it.slot)].item = no_index;
    it.where = ItemWhere::Held;
    it.slot = no_index;
    player.held_item = item;
}

void World::item_to_home(Index item) {
    if (item < 0 || static_cast<std::size_t>(item) >= items.size()) return;
    item_leaves_hand(item);
    const ItemSpec& is = chapter->items[static_cast<std::size_t>(item)];
    ItemState& it = items[static_cast<std::size_t>(item)];
    if (it.where == ItemWhere::Slot && it.slot >= 0) slots[static_cast<std::size_t>(it.slot)].item = no_index;
    if (is.home_slot >= 0 && slots[static_cast<std::size_t>(is.home_slot)].item == no_index) {
        it.where = ItemWhere::Slot;
        it.slot = is.home_slot;
        slots[static_cast<std::size_t>(is.home_slot)].item = item;
    } else {
        it.where = ItemWhere::World;
        it.slot = no_index;
        it.pos = is.home_slot >= 0 ? slots[static_cast<std::size_t>(is.home_slot)].pos : resolve_anchor(is.home);
    }
}

void World::consume_item(Index item) {
    if (item < 0 || static_cast<std::size_t>(item) >= items.size()) return;
    const ItemSpec& is = chapter->items[static_cast<std::size_t>(item)];
    if (is.consume == ItemConsume::ReturnHome) {
        item_to_home(item);  // K8: a spent taper goes back to its bundle, out
        return;
    }
    item_leaves_hand(item);
    ItemState& it = items[static_cast<std::size_t>(item)];
    if (it.where == ItemWhere::Slot && it.slot >= 0) slots[static_cast<std::size_t>(it.slot)].item = no_index;
    it.where = ItemWhere::Used;
    it.slot = no_index;
}

void World::drop_held_at_feet() {
    const Index item = player.held_item;
    if (item < 0) return;
    item_leaves_hand(item);
    const Vec3 p = body_->position();
    // never lost: a drop:false segment (or no player segment nearby) sends it home
    float d = 0.0f;
    const RailPos rp = rail.nearest(p, Who::Player, &d);
    bool ok = rp.segment >= 0 && d < 0.5f && chapter->segments[static_cast<std::size_t>(rp.segment)].drop;
    if (!ok) {
        item_to_home(item);
        return;
    }
    ItemState& it = items[static_cast<std::size_t>(item)];
    it.where = ItemWhere::World;
    it.pos = p + Vec3{0.3f * body_->facing(), 0.0f, -0.1f};
}

// ================================================================ the step

void World::hold_step(float dt, const InputState& input) {
    if (!(dt > 0.0f)) return;
    flicker_t_ += dt;
    BodyIntent bi;
    bi.jump = was_pressed(input, Button::Jump) || was_pressed(input, Button::Hop);
    bi.jump_held = is_down(input, Button::Jump) || is_down(input, Button::Hop);
    bi.strike_pressed = was_pressed(input, Button::Strike);
    bi.strike_held = is_down(input, Button::Strike);
    bi.cap_pressed = was_pressed(input, Button::Cap);
    bi.cap_held = is_down(input, Button::Cap);
    body_->hold(bi);
    if (hold_left_ > 0) --hold_left_;
}

void World::request_hold(std::int32_t steps) {
    if (steps <= 0) return;
    hold_left_ = max_of(hold_left_, min_of(steps, 240));
}

void World::step(float dt, const InputState& raw, bool first) {
    if (chapter == nullptr || !(dt > 0.0f) || !is_finite(dt)) return;
    InputState in = raw;
    if (!first) {
        in.pressed = 0;
        in.turn_notches = 0.0f;
    }
    // edges that arrived during a hold are kept by Game::update and delivered here (ACTION A8)
    flicker_t_ += dt;

    step_time(dt, in, first);             // 1
    step_sky(dt);                         // 2
    step_gates();                         // 3
    step_player(dt, in);                  // 4 (4a-4d: M3b slots, see st_world.h)
    step_companion(dt);                   // 5
    step_hour_field(dt);                  // 6
    step_actors(dt);                      // 7
    step_props(dt);                       // 8
    step_rules(dt);                       // 9
    step_interactions(dt, in);            // 10
    step_presentation(dt);                // 11
    ++step_index;
}

// ---------------------------------------------------------------- 1 time

void World::step_time(float dt, const InputState& in, bool first) {
    (void)first;
    const bool may_raise = time_spec.astrolabe && !locked() && (player.mode == PlayerMode::Walk || player.mode == PlayerMode::Astrolabe) &&
                           body_->grounded() && body_->stand() != StandState::Attached;
    const bool want = is_down(in, Button::Astrolabe);
    time.brake_to_raise = false;
    if (player.mode == PlayerMode::Astrolabe) {
        if (!want || !may_raise) {
            player.mode = PlayerMode::Walk;
            player.mode_time = 0.0f;
            time.raised = false;
        }
    } else if (want && may_raise && player.mode == PlayerMode::Walk) {
        // A13: only standing and slower than 0.5 m/s; pressing while moving brakes first
        if (length(body_->velocity()) >= 0.5f) {
            time.brake_to_raise = true;
        } else {
            player.mode = PlayerMode::Astrolabe;
            player.mode_time = 0.0f;
            time.raised = true;
            rim.selected = -1;  // R10: resets to Gok on each raise
        }
    }
    time.raise_blend = move_toward(time.raise_blend, time.raised ? 1.0f : 0.0f, dt / 0.35f);
    float turn = 0.0f;
    if (time.raised) {
        // rim selection (W/S, stick up/down)
        if (was_pressed(in, Button::Up) || was_pressed(in, Button::Down)) {
            const std::int32_t n = static_cast<std::int32_t>(owned_lenses.size());
            if (n > 0) {
                const std::int32_t dir = was_pressed(in, Button::Up) ? 1 : -1;
                std::int32_t s = rim.selected + 1;  // 0 = sky, 1.. = lenses
                s = mod_pos(s + dir, n + 1);
                rim.selected = s - 1;
                rim.selector_used = true;
            }
        }
        turn = in.turn;
        if (turn == 0.0f) turn = in.move_x;  // A / D turn the sky while raised
        if (is_down(in, Button::TurnForward)) turn += 1.0f;
        if (is_down(in, Button::TurnBack)) turn -= 1.0f;
        if (is_down(in, Button::Right) && abs_of(in.move_x) < 0.05f) turn += 1.0f;
        if (is_down(in, Button::Left) && abs_of(in.move_x) < 0.05f) turn -= 1.0f;
        turn += in.turn_notches * 0.5f;
        turn = is_finite(turn) ? clamp_of(turn, -1.0f, 1.0f) : 0.0f;
    }
    if (kneel.active || time_mode == TimeMode::Fixed) turn = 0.0f;  // the sky stops (MECHANIC 2.2)
    if (time.tween) {
        time.tween_elapsed += dt;
        const float k = time.tween_time > 0.0f ? clamp01(time.tween_elapsed / time.tween_time) : 1.0f;
        time.t = lerp(time.tween_from, time.tween_to, ease(time.tween_ease, k));
        time.velocity = 0.0f;
        if (k >= 1.0f) {
            time.tween = false;
            finish_task(time.tween_task);
            time.tween_task = 0;
        }
    } else {
        TimeSpec spec = time_spec;
        spec.mode = time_mode;
        time_control_step(spec, turn, dt, time.t, time.velocity);
    }
    refresh_builtins();
}

// ---------------------------------------------------------------- 2 sky

void World::step_sky(float dt) {
    sky.update(dt);
    sky.mood_at(time.t, mood);
    const EvalContext ctx = eval_ctx();
    apply_bindings(chapter->sky.binds, sky_binds, *chapter, ctx, dt, mood.v.data(), static_cast<std::int32_t>(sky_field_count));
    sky.fill_view(time.t, mood, sky_view);
    refresh_builtins();
}

// ---------------------------------------------------------------- 3 gates

void World::step_gates() {
    for (std::size_t i = 0; i < chapter->segments.size(); ++i) {
        const RailSegment& s = chapter->segments[i];
        segment_open[i] = (s.open_if == no_expr || truthy(eval(s.open_if, 1.0f))) ? 1 : 0;
    }
}

// ---------------------------------------------------------------- 4 player

void World::step_player(float dt, const InputState& in) {
    player.mode_time += dt;
    BodyIntent bi;
    const bool free = player.mode == PlayerMode::Walk && !locked();
    if (free) {
        float mx = in.move_x;
        if (is_down(in, Button::Right)) mx += 1.0f;
        if (is_down(in, Button::Left)) mx -= 1.0f;
        float my = in.move_y;
        if (is_down(in, Button::Up)) my += 1.0f;
        if (is_down(in, Button::Down)) my -= 1.0f;
        bi.move_x = is_finite(mx) ? clamp_of(mx, -1.0f, 1.0f) : 0.0f;
        bi.move_y = is_finite(my) ? clamp_of(my, -1.0f, 1.0f) : 0.0f;
        bi.hurry = is_down(in, Button::Hurry);
        bi.jump = was_pressed(in, Button::Hop) || was_pressed(in, Button::Jump);
        bi.jump_held = is_down(in, Button::Hop) || is_down(in, Button::Jump);
        bi.down = is_down(in, Button::Down) || in.move_y <= -0.5f;
        bi.walk = !bi.hurry;
        bi.strike_pressed = was_pressed(in, Button::Strike);
        bi.strike_held = is_down(in, Button::Strike);
        bi.cap_pressed = was_pressed(in, Button::Cap);
        bi.cap_held = is_down(in, Button::Cap);
        if (fire_tracking_ || cap_tracking_ || player.hold_interactable != no_index) {
            bi.move_x = 0.0f;  // a fire act or a hold interaction is standing work
            bi.move_y = 0.0f;
        }
    }
    if (time.brake_to_raise) {
        bi.move_x = 0.0f;
        bi.move_y = 0.0f;
        bi.brake = true;
    }
    if (player.mode == PlayerMode::Interact) {
        player.lock_time -= dt;
        if (player.lock_time <= 0.0f) {
            player.mode = PlayerMode::Walk;
            player.mode_time = 0.0f;
        }
    }
    if (player.going) {
        const bool arrived = body_->navigate(player.go_target, 0.15f, segment_open, bi);
        if (arrived) {
            player.going = false;
            finish_task(player.go_task);
            player.go_task = 0;
            if (player.mode == PlayerMode::Scripted) player.mode = PlayerMode::Walk;
            bi = BodyIntent{};
        }
    }
    if (player.mode == PlayerMode::Portal) {
        const Portal& p = chapter->portals[static_cast<std::size_t>(player.portal)];
        const float half = max_of(0.05f, p.fade);
        if (!player.portal_moved && player.mode_time >= half) {
            player.portal_moved = true;
            if (p.to >= 0) {
                const Portal& q = chapter->portals[static_cast<std::size_t>(p.to)];
                const Vec3 dest = chapter->nodes[static_cast<std::size_t>(q.node)].pos;
                const bool bring = lokum.mode == CompanionMode::Follow || lokum.mode == CompanionMode::Pack;
                body_->place(dest, body_->facing());
                if (bring) place_lokum_near(dest);
                camera.snap();
                hours_dirty = true;
            }
        }
        if (player.mode_time >= half * 2.0f) {
            player.mode = PlayerMode::Walk;
            player.mode_time = 0.0f;
            player.portal = no_index;
        }
    }
    if (player.mode == PlayerMode::Ride) step_ride(dt);
    // 4a: the body (M3b's platformer body plugs in here behind the same interface)
    body_->step(bi, dt, segment_open);
    if (body_->faults() != 0 && body_faults_logged_ == 0) {
        body_faults_logged_ = body_->faults();
        log_->warn("player body reported a non-finite position or velocity: held at the last good position");
    }
    // 4b strike, 4c breath, 4d feedback: M3b (st_world.h)
    if (player.forced_facing != 0.0f && length(body_->velocity()) < 0.1f) {
        player.facing_blend = move_toward(player.facing_blend, player.forced_facing, dt / 0.18f);
    } else {
        player.forced_facing = 0.0f;
        player.facing_blend = move_toward(player.facing_blend, body_->facing(), dt / 0.18f);
    }
    const Vec3 lp = body_->position();
    if (length(body_->velocity()) < 0.05f) player.idle_time += dt;
    else player.idle_time = 0.0f;
    lale_still_ = length(body_->velocity()) < 0.05f ? lale_still_ + dt : 0.0f;
    float d = 0.0f;
    const RailPos near_seg = body_->rail_pos().segment >= 0 ? body_->rail_pos() : rail.nearest(lp, Who::Player, &d);
    lale_segment_ = near_seg.segment;
    const std::int32_t room = hour_room_of(rooms.data(), static_cast<std::int32_t>(rooms.size()), lp);
    if (room != lale_room) {
        lale_room = room;
        hours_dirty = true;
    }
    lale_prev_ = lp;
}

void World::start_ride(Index ride, std::uint32_t task) {
    const Ride& r = chapter->rides[static_cast<std::size_t>(ride)];
    float len = 0.0f;
    for (Index s : r.path) len += rail.length(s);
    player.ride = ride;
    player.ride_s = 0.0f;
    player.ride_length = len;
    player.ride_task = task;
    player.mode = PlayerMode::Ride;
    player.mode_time = 0.0f;
    if (allows(r.who, Who::Companion) && lokum.mode != CompanionMode::Absent && lokum.mode != CompanionMode::Asleep) {
        lokum.mode = CompanionMode::Ride;
        lokum.mode_time = 0.0f;
    }
    if (r.shot >= 0) camera.start_shot(r.shot, -1.0f);
    const VarId pv = find_var(*chapter, cat({r.id, ".active"}));
    if (pv != no_var) rules.set_output(pv, 1.0f);
}

void World::step_ride(float dt) {
    if (player.ride < 0) return;
    const Ride& r = chapter->rides[static_cast<std::size_t>(player.ride)];
    const float total = player.ride_length > 0.0f ? player.ride_length / max_of(0.05f, r.speed) : 0.0f;
    player.ride_s += dt;
    const float k = total > 0.0f ? clamp01(player.ride_s / total) : 1.0f;
    float s = ease(r.ease, k) * player.ride_length;
    // point along the consecutive ride segments
    Vec3 p;
    Vec3 tangent = {1.0f, 0.0f, 0.0f};
    Index prev_end = no_index;
    for (std::size_t i = 0; i < r.path.size(); ++i) {
        const RailSegment& sg = chapter->segments[static_cast<std::size_t>(r.path[i])];
        const float len = sg.path.length();
        bool forward = true;
        if (prev_end != no_index) forward = sg.a == prev_end;
        else if (r.path.size() > 1) {
            const RailSegment& nx = chapter->segments[static_cast<std::size_t>(r.path[1])];
            forward = sg.b == nx.a || sg.b == nx.b;
        }
        if (s <= len || i + 1 == r.path.size()) {
            const float ss = clamp_of(s, 0.0f, len);
            p = sg.path.point_at(forward ? ss : len - ss);
            tangent = sg.path.tangent_at(forward ? ss : len - ss) * (forward ? 1.0f : -1.0f);
            break;
        }
        s -= len;
        prev_end = forward ? sg.b : sg.a;
    }
    const float face = tangent.x >= 0.0f ? 1.0f : -1.0f;
    if (r.vehicle >= 0) {
        PropState& v = props[static_cast<std::size_t>(r.vehicle)];
        v.ride_override = true;
        v.ride_xform = props[static_cast<std::size_t>(r.vehicle)].world;
        v.ride_xform.pos = p;
    }
    body_->attach(p + r.seat, face);
    if (lokum.mode == CompanionMode::Ride) {
        lokum.world_pos = p + r.lokum_seat;
        lokum.facing = face;
    }
    const VarId pv = find_var(*chapter, cat({r.id, ".progress"}));
    if (pv != no_var) rules.set_output(pv, k);
    if (k >= 1.0f) {
        body_->detach();
        player.mode = PlayerMode::Walk;
        player.mode_time = 0.0f;
        if (lokum.mode == CompanionMode::Ride) {
            lokum.mode = CompanionMode::Follow;
            place_lokum_near(body_->position());
        }
        if (r.shot >= 0) camera.end_shot(-1.0f);
        const VarId av = find_var(*chapter, cat({r.id, ".active"}));
        if (av != no_var) rules.set_output(av, 0.0f);
        if (r.vehicle >= 0) props[static_cast<std::size_t>(r.vehicle)].ride_override = true;  // stays at the end
        ride_done[static_cast<std::size_t>(player.ride)] += 1;
        if (r.on_end != no_list) rules.start_list(r.on_end, EntityRef{EntityKind::Ride, player.ride});
        finish_task(player.ride_task);
        player.ride_task = 0;
        player.ride = no_index;
    }
}

void World::use_portal(Index portal) {
    const Portal& p = chapter->portals[static_cast<std::size_t>(portal)];
    if (p.open_if != no_expr && !truthy(eval(p.open_if, 1.0f))) return;
    player.mode = PlayerMode::Portal;
    player.mode_time = 0.0f;
    player.portal = portal;
    player.portal_moved = false;
    present.fade_from = present.fade;
    if (p.on_enter != no_list) rules.start_list(p.on_enter, EntityRef{EntityKind::Portal, portal});
}

// ---------------------------------------------------------------- 5 companion

void World::place_lokum_near(Vec3 p) {
    const Vec3 behind = p - Vec3{body_->facing() * lokum_tuning.follow_gap, 0.0f, 0.0f};
    lokum.pos = rail.nearest(behind, Who::Companion);
    lokum.world_pos = rail.point(lokum.pos);
    lokum.prev_world = lokum.world_pos;
    lokum.path.clear();
    lokum.replan = 0.0f;
    if (lokum.mode == CompanionMode::Pack) lokum.mode = CompanionMode::Follow;
}

bool World::companion_path_to(RailPos goal, bool sent) {
    float len = 0.0f;
    (void)sent;
    if (!rail.find_path(lokum.pos, goal, Who::Companion, segment_open, lokum.path, &len, false)) {
        lokum.path.clear();
        return false;
    }
    lokum.goal = goal;
    lokum.arrived = false;
    return true;
}

// Moves Lokum dist metres along lokum.path toward lokum.goal; returns the distance moved.
float World::companion_move(float dist, Who who) {
    (void)who;
    float moved = 0.0f;
    for (std::int32_t guard = 0; guard < 16 && dist > 1e-6f && !lokum.path.empty(); ++guard) {
        if (lokum.path.front() != lokum.pos.segment) {
            lokum.path.clear();
            break;
        }
        const RailSegment& s = chapter->segments[static_cast<std::size_t>(lokum.pos.segment)];
        const float len = s.path.length();
        if (lokum.path.size() == 1) {
            const float to = lokum.goal.s - lokum.pos.s;
            const float step = min_of(abs_of(to), dist);
            lokum.pos.s += sign_of(to) * step;
            moved += step;
            dist -= step;
            if (to != 0.0f) lokum.dir_along = sign_of(to);
            if (abs_of(lokum.goal.s - lokum.pos.s) < 1e-4f) {
                lokum.path.clear();
                lokum.arrived = true;
            }
            break;
        }
        const RailSegment& ns = chapter->segments[static_cast<std::size_t>(lokum.path[1])];
        Index node = (s.b == ns.a || s.b == ns.b) ? s.b : s.a;
        if ((s.a == ns.a || s.a == ns.b) && (s.b == ns.a || s.b == ns.b)) node = lokum.pos.s > len * 0.5f ? s.b : s.a;
        const float dir = node == s.b ? 1.0f : -1.0f;
        const float room = dir > 0.0f ? len - lokum.pos.s : lokum.pos.s;
        lokum.dir_along = dir;
        if (dist < room) {
            lokum.pos.s += dir * dist;
            moved += dist;
            break;
        }
        moved += room;
        dist -= room;
        lokum.pos.segment = lokum.path[1];
        lokum.pos.s = ns.a == node ? 0.0f : ns.path.length();
        lokum.path.erase(lokum.path.begin());
    }
    return moved;
}

void World::companion_send(Index spot) {
    if (lokum.mode == CompanionMode::Absent || lokum.mode == CompanionMode::Asleep || lokum.mode == CompanionMode::Ride) return;
    const SpotSpec& sp = chapter->spots[static_cast<std::size_t>(spot)];
    if (lokum.mode == CompanionMode::Pack) place_lokum_near(body_->position());
    const RailPos goal = rail.resolve(sp.goal, Who::Companion);
    if (!companion_path_to(goal, true)) return;
    lokum.mode = sp.kind == SpotKind::Send ? CompanionMode::Sent : CompanionMode::Stay;
    lokum.mode_time = 0.0f;
    lokum.spot = spot;
    lokum.arrived = false;
}

void World::companion_come() {
    if (lokum.mode == CompanionMode::Absent || lokum.mode == CompanionMode::Asleep || lokum.mode == CompanionMode::Ride) return;
    if (lokum.mode == CompanionMode::Follow || lokum.mode == CompanionMode::Pack) return;
    lokum.mode = CompanionMode::Follow;  // R11.2: he always answers come
    lokum.mode_time = 0.0f;
    lokum.spot = no_index;
    lokum.path.clear();
    lokum.replan = 0.0f;
    lokum.hint_returning = false;
}

void World::companion_arrived() {
    // companion interactables within their radius trigger on arrival (no prompt)
    for (std::size_t i = 0; i < chapter->interactables.size(); ++i) {
        const InteractableSpec& is = chapter->interactables[i];
        if (is.who != Who::Companion) continue;
        const Vec3 p = resolve_anchor(is.at);
        if (distance(p, lokum.world_pos) > is.radius + 0.05f) continue;
        if (!rules.interactable_available(static_cast<Index>(i), builtins, this)) continue;
        rules.use_interactable(static_cast<Index>(i), false, true, *this);
    }
}

void World::step_companion(float dt) {
    CompanionState& k = lokum;
    k.mode_time += dt;
    k.prev_world = k.world_pos;
    const Vec3 lp = body_->position();
    const CompanionMode before = k.mode;
    switch (k.mode) {
        case CompanionMode::Absent:
        case CompanionMode::Asleep:
        case CompanionMode::Ride:
            break;
        case CompanionMode::Follow: {
            k.replan -= dt;
            float dlale = 0.0f;
            const RailPos target = rail.nearest(lp, Who::Companion, &dlale);
            if (k.replan <= 0.0f || k.path.empty()) {
                k.replan = 0.25f;
                float len = 0.0f;
                if (rail.find_path(k.pos, target, Who::Companion, segment_open, k.path, &len, false)) {
                    k.goal = target;
                    // a following Lokum does not enter follow:false segments: he waits at their start
                    for (std::size_t i = 1; i < k.path.size(); ++i) {
                        const RailSegment& s = chapter->segments[static_cast<std::size_t>(k.path[i])];
                        if (s.follow) continue;
                        const RailSegment& ps = chapter->segments[static_cast<std::size_t>(k.path[i - 1])];
                        const Index node = (ps.b == s.a || ps.b == s.b) ? ps.b : ps.a;
                        k.goal.segment = k.path[i - 1];
                        k.goal.s = node == ps.b ? ps.path.length() : 0.0f;
                        k.path.resize(i);
                        break;
                    }
                } else {
                    k.path.clear();
                }
            }
            // remaining path length to the goal
            float remaining = 0.0f;
            if (!k.path.empty()) {
                remaining = distance(rail.point(k.pos), rail.point(k.goal));
                if (k.path.size() > 1) {
                    remaining = 0.0f;
                    RailPos p = k.pos;
                    for (std::size_t i = 0; i + 1 < k.path.size(); ++i) {
                        const RailSegment& s = chapter->segments[static_cast<std::size_t>(k.path[i])];
                        const RailSegment& ns = chapter->segments[static_cast<std::size_t>(k.path[i + 1])];
                        const Index node = (s.b == ns.a || s.b == ns.b) ? s.b : s.a;
                        remaining += node == s.b ? s.path.length() - p.s : p.s;
                        p.segment = k.path[i + 1];
                        p.s = ns.a == node ? 0.0f : ns.path.length();
                    }
                    remaining += abs_of(k.goal.s - p.s);
                } else {
                    remaining = abs_of(k.goal.s - k.pos.s);
                }
            }
            const bool goal_is_lale = k.goal.segment == target.segment && abs_of(k.goal.s - target.s) < 1e-3f;
            const float gap = goal_is_lale ? lokum_tuning.follow_gap : 0.0f;
            if (k.path.empty() || (goal_is_lale && remaining > lokum_tuning.pack_distance && dlale < 1.0f)) {
                // left far behind or no way to her: into the pack
                if (k.path.empty() || remaining > lokum_tuning.pack_distance) {
                    k.mode = CompanionMode::Pack;
                    k.mode_time = 0.0f;
                    k.path.clear();
                }
                break;
            }
            const float want = remaining - gap;
            if (want > 0.02f) {
                const float spd = remaining > lokum_tuning.trot_distance ? lokum_tuning.trot_speed : lokum_tuning.walk_speed;
                k.speed = spd;
                companion_move(min_of(spd * dt, want), Who::Companion);
            } else {
                k.speed = 0.0f;
            }
            break;
        }
        case CompanionMode::Pack: {
            float d = 0.0f;
            const RailPos rp = rail.nearest(lp, Who::Companion, &d);
            if (lale_still_ >= lokum_tuning.hop_off_delay && d < 0.3f && rp.segment >= 0 && body_->grounded()) {
                k.mode = CompanionMode::Follow;
                k.mode_time = 0.0f;
                place_lokum_near(lp);
            }
            break;
        }
        case CompanionMode::Sent:
        case CompanionMode::Stay:
        case CompanionMode::HintWalk:
        case CompanionMode::Scripted: {
            if (!k.arrived) {
                const float spd = k.mode == CompanionMode::Scripted ? lokum_tuning.walk_speed : lokum_tuning.slow_speed;
                k.speed = spd;
                if (k.path.empty()) {
                    k.arrived = true;
                } else {
                    companion_move(spd * dt, Who::Companion);
                }
                if (k.arrived) {
                    k.speed = 0.0f;
                    if (k.mode == CompanionMode::Sent) {
                        k.mode = CompanionMode::AtGoal;
                        k.mode_time = 0.0f;
                    }
                    if (k.mode == CompanionMode::Scripted) {
                        finish_task(k.go_task);
                        k.go_task = 0;
                    }
                    if (k.mode == CompanionMode::HintWalk) k.hint_left = lokum_tuning.hint_stay;
                    if (k.mode != CompanionMode::HintWalk) {
                        k.world_pos = rail.point(k.pos);
                        companion_arrived();
                    }
                }
            } else if (k.mode == CompanionMode::HintWalk) {
                k.hint_left -= dt;
                if (k.hint_left <= 0.0f) {
                    k.mode = CompanionMode::Follow;  // walks back
                    k.mode_time = 0.0f;
                    k.path.clear();
                }
            }
            break;
        }
        case CompanionMode::AtGoal: break;
    }
    if (k.mode == CompanionMode::Pack) {
        k.world_pos = lp + Vec3{-0.15f * body_->facing(), 1.15f, 0.12f};
        k.facing = body_->facing();
    } else if (k.mode != CompanionMode::Ride) {
        k.world_pos = rail.point(k.pos);
        const float dx = k.world_pos.x - k.prev_world.x;
        if (abs_of(dx) > 1e-4f) k.facing = dx > 0.0f ? 1.0f : -1.0f;
    }
    // R3.1: settled = sent and arrived, staying, riding, asleep
    const bool settled = k.mode == CompanionMode::AtGoal || (k.mode == CompanionMode::Stay && k.arrived) ||
                         k.mode == CompanionMode::Ride || k.mode == CompanionMode::Asleep;
    if (settled != k.settled) {
        k.settled = settled;
        hours_dirty = true;
        if (settled && k.mode != CompanionMode::Asleep && flames[0].lit) {
            audio.one_shot(params_->sounds.settle, true, k.world_pos, 1.0f, 1.0f);
        }
    }
    // the reach animation (R3.2); a hint walk dips the flame to a bead (R3.3)
    {
        FlameState& f = flames[0];
        const float target = k.mode == CompanionMode::HintWalk ? 0.0f
                             : settled                         ? params_->lokum.settled_reach
                                                               : params_->lokum.walk_reach;
        if (abs_of(target - f.reach_to) > 1e-4f) {
            f.reach_from = f.reach;
            f.reach_to = target;
            f.reach_t = 0.0f;
        }
        f.reach_t += dt;
        f.reach = lokum_reach_at(*params_, f.reach_from, f.reach_to, f.reach_t);
    }
    if (before != k.mode && (k.mode == CompanionMode::HintWalk || before == CompanionMode::HintWalk)) hours_dirty = true;
    const std::int32_t room = hour_room_of(rooms.data(), static_cast<std::int32_t>(rooms.size()), k.world_pos);
    if (room != lokum_room) {
        lokum_room = room;
        hours_dirty = true;
    }
    rules.set_output(find_var(*chapter, "lokum.settled"), settled ? 1.0f : 0.0f);
    update_hints(dt);
    lokum_wicks();
}

// R11.3: attention only - look, crane, the hint walk (only while following, pool off).
void World::update_hints(float dt) {
    CompanionState& k = lokum;
    if (k.mode == CompanionMode::Absent) return;
    const EntityRef target = rules.hint_target(builtins, this);
    if (target != k.hint_target) {
        k.hint_target = target;
        k.no_progress_time = 0.0f;
        k.hint_walked = false;
        if (k.mode == CompanionMode::HintWalk) {  // the target is no longer the hint: walk back
            k.mode = CompanionMode::Follow;
            k.path.clear();
        }
    }
    if (rules.progress_serial() != k.last_progress_serial) {
        k.last_progress_serial = rules.progress_serial();
        k.no_progress_time = 0.0f;
        k.hint_walked = false;
        if (k.mode == CompanionMode::HintWalk) {
            k.mode = CompanionMode::Follow;
            k.path.clear();
        }
    }
    Vec3 tp;
    k.has_look_target = !is_none(target) && entity_position(target, tp);
    if (!k.has_look_target) return;
    k.look_target = tp;
    if (distance(body_->position(), tp) <= lokum_tuning.hint_near) k.no_progress_time += dt;
    if (k.no_progress_time >= lokum_tuning.crane_after) {
        k.crane_time -= dt;
        if (k.crane_time <= 0.0f) {
            k.crane_time = 6.0f;
            if (lokum_rig_ >= 0 && k.mode != CompanionMode::Asleep) lokum_puppet_.play_upper("crane", "", 0.3f, 1.0f);
        }
    }
    if (k.no_progress_time >= lokum_tuning.hint_walk_after && k.mode == CompanionMode::Follow && !locked()) {
        const RailPos goal = rail.nearest(tp, Who::Companion);
        if (companion_path_to(goal, true)) {
            k.mode = CompanionMode::HintWalk;
            k.mode_time = 0.0f;
            k.hint_walked = true;
            k.no_progress_time = 0.0f;
        }
    }
}

std::int32_t World::active_hint() const {
    for (std::size_t i = 0; i < chapter->hints.size(); ++i) {
        if (truthy(eval(chapter->hints[i].when, 1.0f))) return static_cast<std::int32_t>(i);
    }
    return -1;
}

bool World::l3_active(float* hour, std::string* lens) const {
    if (!time.raised || !lokum.hint_walked) return false;
    const std::int32_t h = active_hint();
    if (h < 0) return false;
    const HintSpec& hs = chapter->hints[static_cast<std::size_t>(h)];
    if (hs.target != lokum.hint_target) return false;
    Vec3 tp;
    if (!entity_position(hs.target, tp) || distance(tp, body_->position()) > lokum_tuning.l3_radius) return false;
    if (hour != nullptr) *hour = hs.hour;
    if (lens != nullptr) *lens = hs.lens == no_str ? std::string() : std::string(str_of(*chapter, hs.lens));
    return hs.hour >= 0.0f || hs.lens != no_str;
}

// ---------------------------------------------------------------- 7 actors

void World::step_actors(float dt) {
    const Chapter& c = *chapter;
    const float sky_h = hour_of(time.t);
    float scratch[static_cast<std::size_t>(Builtin::Count)];
    for (std::size_t i = 0; i < c.actors.size(); ++i) {
        const ActorSpec& spec = c.actors[i];
        ActorState& a = actors[i];
        const std::int32_t place = find_place(c, PlaceKind::Actor, static_cast<Index>(i));
        float h = sky_h;
        if (place >= 0) {
            const HourDwell& dw = place_dwell[static_cast<std::size_t>(place)];
            h = spec.clock == ScheduleClock::Here ? (dw.shown_owner == 0 ? sky_h : dw.shown_hour) : sky_h;
        }
        const EvalContext ctx = eval_ctx_here(place >= 0 ? local_hour_of_place(place) : sky_h, scratch);
        // schedule
        if (a.mode == ActorMode::Schedule || a.mode == ActorMode::Moving) {
            std::int32_t entry = -1;
            for (std::size_t e = 0; e < spec.schedule.size(); ++e) {
                const ScheduleEntry& se = spec.schedule[e];
                if (!hour_in_window(h, se.from, se.to)) continue;
                if (se.when != no_expr && !truthy(eval_chapter_expr(c, se.when, ctx, 1.0f))) continue;
                entry = static_cast<std::int32_t>(e);
                break;
            }
            if (entry != a.entry) {
                const bool first = a.entry == -2;
                a.entry = entry;
                Vec3 to = resolve_anchor(spec.at);
                float yaw = spec.yaw;
                Transition tr = Transition::Walk;
                a.clip = no_str;
                a.state_name = no_str;
                if (entry >= 0) {
                    const ScheduleEntry& se = spec.schedule[static_cast<std::size_t>(entry)];
                    to = resolve_anchor(se.at);
                    yaw = se.yaw;
                    tr = se.transition;
                    a.clip = se.clip;
                    a.state_name = se.state;
                }
                a.idle_index = 0;
                a.idle_left = 0.0f;
                a.clip_dirty = true;
                a.target_yaw = yaw;
                if (first || dt <= 0.0f || tr == Transition::Snap) {
                    a.pos = to;
                    a.yaw = yaw;
                    a.mode = ActorMode::Schedule;
                } else if (tr == Transition::Fade) {
                    a.move_to = to;
                    a.fade_dir = -1.0f;
                    a.fade_swap = true;
                    a.mode = ActorMode::Schedule;
                } else {
                    a.move_from = a.pos;
                    a.move_to = to;
                    a.move_t = 0.0f;
                    const float spd = max_of(0.05f, a.params[5] > 0.0f ? a.params[5] : spec.speed);
                    a.move_time = distance(a.pos, to) / spd;
                    a.mode = a.move_time > 0.0f ? ActorMode::Moving : ActorMode::Schedule;
                    if (a.mode == ActorMode::Schedule) a.pos = to;
                }
            }
        }
        // movement (schedule walks and actor_go)
        if (a.mode == ActorMode::Moving || (a.mode == ActorMode::Scripted && a.go_task != 0)) {
            a.move_t += dt;
            const float k = a.move_time > 0.0f ? clamp01(a.move_t / a.move_time) : 1.0f;
            const Vec3 prev = a.pos;
            a.pos = lerp(a.move_from, a.move_to, k);
            const float dx = a.pos.x - prev.x;
            const float dz = a.pos.z - prev.z;
            if (abs_of(dx) + abs_of(dz) > 1e-5f) a.yaw = std::atan2(dx, -dz) * rad_to_deg;
            if (k >= 1.0f) {
                if (a.mode == ActorMode::Moving) {
                    a.mode = ActorMode::Schedule;
                    a.yaw = a.target_yaw;
                } else {
                    finish_task(a.go_task);
                    a.go_task = 0;
                }
                a.clip_dirty = true;
            }
        }
        // fades (fade transition, show / hide)
        if (a.fade_dir != 0.0f) {
            a.opacity = clamp01(a.opacity + a.fade_dir * dt / max_of(0.05f, a.fade_time));
            if (a.fade_dir < 0.0f && a.opacity <= 0.0f) {
                if (a.fade_swap) {
                    a.pos = a.move_to;
                    a.yaw = a.target_yaw;
                    a.fade_swap = false;
                    a.fade_dir = 1.0f;
                } else {
                    a.fade_dir = 0.0f;
                    a.visible = false;
                    finish_task(a.show_task);
                    a.show_task = 0;
                }
            } else if (a.fade_dir > 0.0f && a.opacity >= 1.0f) {
                a.fade_dir = 0.0f;
                a.visible = true;
                finish_task(a.show_task);
                a.show_task = 0;
            }
        }
        // reactions against Lale
        const Vec3 lp = body_->position();
        a.looking = false;
        a.hiding = false;
        for (const Reaction& r : spec.reactions) {
            const float d = distance(lp, a.pos);
            if (r.kind == ReactionKind::LookAt) a.looking = a.looking || d <= r.radius;
            else if (r.kind == ReactionKind::Hide) a.hiding = a.hiding || d <= r.radius;
            else if (r.kind == ReactionKind::Scatter) {
                if (a.scatter_t < 0.0f && d <= r.radius && a.mode != ActorMode::Scripted) {
                    a.scatter_t = 0.0f;
                    a.scatter_from = a.pos;
                    if (r.sound != no_str) audio.one_shot(str_of(c, r.sound), true, a.pos, 1.0f, 1.0f);
                    if (r.clip != no_str && static_cast<std::size_t>(i) < actor_puppets_.size()) {
                        actor_puppets_[i].play(str_of(c, r.clip), 0.1f, 1.0f);
                    }
                }
                if (a.scatter_t >= 0.0f) {
                    a.scatter_t += dt;
                    const float out_k = r.time > 0.0f ? clamp01(a.scatter_t / r.time) : 1.0f;
                    const float back_start = r.time + r.return_after;
                    float k = out_k;
                    if (a.scatter_t > back_start) k = 1.0f - clamp01((a.scatter_t - back_start) / max_of(0.1f, r.time));
                    a.pos = a.scatter_from + r.offset * ease(Ease::OutQuad, k);
                    if (a.scatter_t > back_start + r.time) {
                        a.scatter_t = -1.0f;
                        a.pos = a.scatter_from;
                        a.clip_dirty = true;
                    }
                }
            }
        }
        // actor parameter bindings (offsets)
        a.params[0] = 0.0f;
        a.params[1] = 0.0f;
        a.params[2] = 0.0f;
        a.params[3] = 0.0f;
        a.params[4] = 1.0f;
        a.params[5] = spec.speed;
        if (!spec.binds.empty()) apply_bindings(spec.binds, a.binds, c, ctx, dt, a.params, 6);
        // idle playlist
        if (a.clip == no_str && !spec.idle.empty() && a.mode != ActorMode::Scripted) {
            a.idle_left -= dt;
            if (a.idle_left <= 0.0f) {
                const std::vector<StrId>* list = &spec.idle;
                if (a.entry >= 0 && !spec.schedule[static_cast<std::size_t>(a.entry)].idle.empty()) {
                    list = &spec.schedule[static_cast<std::size_t>(a.entry)].idle;
                }
                a.idle_index = static_cast<std::int32_t>(static_cast<std::size_t>(a.idle_index + 1) % list->size());
                // deterministic per actor and cycle: 3..6 s
                const std::uint32_t hsh = hash32(cat({spec.id, ":", fmt_int(a.idle_index)})) ^ static_cast<std::uint32_t>(seed_);
                a.idle_left = 3.0f + 3.0f * static_cast<float>(hsh % 1000u) / 1000.0f;
                if (i < actor_puppets_.size() && actor_rig_[i] >= 0) {
                    actor_puppets_[i].play(str_of(c, (*list)[static_cast<std::size_t>(a.idle_index)]), 0.3f, 1.0f);
                }
            }
        }
        if (a.clip_dirty && i < actor_puppets_.size() && actor_rig_[i] >= 0 && a.scatter_t < 0.0f && a.play_task == 0) {
            a.clip_dirty = false;
            if (a.mode == ActorMode::Moving || (a.mode == ActorMode::Scripted && a.go_task != 0)) {
                actor_puppets_[i].play("walk", 0.2f, 1.0f);
            } else if (a.clip != no_str) {
                actor_puppets_[i].play(str_of(c, a.clip), 0.3f, 1.0f);
            } else if (!spec.idle.empty()) {
                actor_puppets_[i].play(str_of(c, spec.idle.front()), 0.3f, 1.0f);
            } else {
                actor_puppets_[i].play("idle", 0.3f, 1.0f);
            }
        }
    }
}

// ---------------------------------------------------------------- 8 props, lights, emitters, items

Xform World::prop_xform(Index i, std::int32_t depth) const {
    (void)depth;
    return props[static_cast<std::size_t>(i)].world;
}

void World::step_props(float dt) {
    const Chapter& c = *chapter;
    float scratch[static_cast<std::size_t>(Builtin::Count)];
    const float sky_h = hour_of(time.t);
    for (std::int32_t oi : prop_order_) {
        const std::size_t i = static_cast<std::size_t>(oi);
        const Prop& spec = c.props[i];
        PropState& p = props[i];
        // pose tween
        if (p.tween_t < 1.0f) {
            p.tween_t = p.tween_time > 0.0f ? clamp01(p.tween_t + dt / p.tween_time) : 1.0f;
            if (p.tween_t >= 1.0f) {
                finish_task(p.task);
                p.task = 0;
            }
        }
        const std::size_t pa = static_cast<std::size_t>(clamp_of(p.from_pose, 0, static_cast<Index>(spec.poses.size()) - 1));
        const std::size_t pb = static_cast<std::size_t>(clamp_of(p.pose, 0, static_cast<Index>(spec.poses.size()) - 1));
        PropPose pose;
        if (!spec.poses.empty()) {
            const PropPose& A = spec.poses[pa];
            const PropPose& B = spec.poses[pb];
            const float k = ease(p.ease, p.tween_t);
            pose.xform = lerp(A.xform, B.xform, k);
            pose.emissive = lerp(A.emissive, B.emissive, k);
            pose.opacity = lerp(A.opacity, B.opacity, k);
            pose.visible = k < 0.5f ? A.visible : B.visible;
        }
        float* prm = p.params;
        prm[static_cast<std::size_t>(PropParam::X)] = pose.xform.pos.x;
        prm[static_cast<std::size_t>(PropParam::Y)] = pose.xform.pos.y;
        prm[static_cast<std::size_t>(PropParam::Z)] = pose.xform.pos.z;
        prm[static_cast<std::size_t>(PropParam::Yaw)] = 0.0f;
        prm[static_cast<std::size_t>(PropParam::Pitch)] = 0.0f;
        prm[static_cast<std::size_t>(PropParam::Roll)] = 0.0f;
        prm[static_cast<std::size_t>(PropParam::Scale)] = 1.0f;
        prm[static_cast<std::size_t>(PropParam::ScaleX)] = pose.xform.scale.x;
        prm[static_cast<std::size_t>(PropParam::ScaleY)] = pose.xform.scale.y;
        prm[static_cast<std::size_t>(PropParam::ScaleZ)] = pose.xform.scale.z;
        prm[static_cast<std::size_t>(PropParam::Emissive)] = pose.emissive;
        prm[static_cast<std::size_t>(PropParam::Visible)] = pose.visible ? 1.0f : 0.0f;
        prm[static_cast<std::size_t>(PropParam::Opacity)] = pose.opacity;
        bool hidden = false;
        if (!spec.binds.empty()) {
            const std::int32_t place = spec.place.of_place ? find_place(c, PlaceKind::Prop, static_cast<Index>(i)) : -1;
            const EvalContext ctx = eval_ctx_here(place >= 0 ? local_hour_of_place(place) : sky_h, scratch);
            apply_bindings(spec.binds, p.binds, c, ctx, dt, prm, static_cast<std::int32_t>(PropParam::Count), &hidden);
        }
        p.blink_hidden = hidden;
        Xform local;
        local.pos = {prm[static_cast<std::size_t>(PropParam::X)], prm[static_cast<std::size_t>(PropParam::Y)],
                     prm[static_cast<std::size_t>(PropParam::Z)]};
        local.rot = pose.xform.rot * quat_from_ypr_deg(prm[static_cast<std::size_t>(PropParam::Yaw)],
                                                       prm[static_cast<std::size_t>(PropParam::Pitch)],
                                                       prm[static_cast<std::size_t>(PropParam::Roll)]);
        const float sc = prm[static_cast<std::size_t>(PropParam::Scale)];
        local.scale = {prm[static_cast<std::size_t>(PropParam::ScaleX)] * sc, prm[static_cast<std::size_t>(PropParam::ScaleY)] * sc,
                       prm[static_cast<std::size_t>(PropParam::ScaleZ)] * sc};
        Xform world = local;
        if (spec.at.kind == AnchorKind::Rail) {
            world.pos = rail.point(spec.at.rail) + spec.at.pos + local.pos;
        } else if (spec.at.kind == AnchorKind::Entity) {
            const Xform parent = entity_xform(spec.at.entity, spec.at.socket);
            Xform child = local;
            child.pos = spec.at.pos + local.pos;
            world = compose(parent, child);
        }
        if (p.ride_override) {
            world.pos = p.ride_xform.pos;
        }
        p.world = world;
        p.emissive = max_of(0.0f, prm[static_cast<std::size_t>(PropParam::Emissive)]);
        p.opacity = clamp01(prm[static_cast<std::size_t>(PropParam::Opacity)]);
        p.shown = p.visible && prm[static_cast<std::size_t>(PropParam::Visible)] > 0.5f && !hidden;
    }
    // lights
    for (std::size_t i = 0; i < c.lights.size(); ++i) {
        const LightSpec& spec = c.lights[i];
        LightState& l = lights[i];
        const Vec3 base = resolve_anchor(spec.at);
        float* prm = l.params;
        prm[static_cast<std::size_t>(LightParam::Intensity)] = spec.cd;
        prm[static_cast<std::size_t>(LightParam::R)] = spec.color.r;
        prm[static_cast<std::size_t>(LightParam::G)] = spec.color.g;
        prm[static_cast<std::size_t>(LightParam::B)] = spec.color.b;
        prm[static_cast<std::size_t>(LightParam::Radius)] = spec.radius;
        prm[static_cast<std::size_t>(LightParam::X)] = base.x;
        prm[static_cast<std::size_t>(LightParam::Y)] = base.y;
        prm[static_cast<std::size_t>(LightParam::Z)] = base.z;
        bool hidden = false;
        if (!spec.binds.empty()) {
            const std::int32_t place = spec.place.of_place ? find_place(c, PlaceKind::Light, static_cast<Index>(i)) : -1;
            const EvalContext ctx = eval_ctx_here(place >= 0 ? local_hour_of_place(place) : sky_h, scratch);
            apply_bindings(spec.binds, l.binds, c, ctx, dt, prm, static_cast<std::int32_t>(LightParam::Count), &hidden);
        }
        l.blink_hidden = hidden;
        l.pos = {prm[static_cast<std::size_t>(LightParam::X)], prm[static_cast<std::size_t>(LightParam::Y)],
                 prm[static_cast<std::size_t>(LightParam::Z)]};
        l.dir = normalized(spec.dir);
        if (spec.at.kind == AnchorKind::Entity) l.dir = normalized(apply_dir(entity_xform(spec.at.entity, spec.at.socket), spec.dir));
        l.color = rgb(max_of(0.0f, prm[static_cast<std::size_t>(LightParam::R)]), max_of(0.0f, prm[static_cast<std::size_t>(LightParam::G)]),
                      max_of(0.0f, prm[static_cast<std::size_t>(LightParam::B)]));
        l.cd = max_of(0.0f, prm[static_cast<std::size_t>(LightParam::Intensity)]);
        l.radius = max_of(0.0f, prm[static_cast<std::size_t>(LightParam::Radius)]);
    }
    // particle emitters
    for (std::size_t i = 0; i < c.emitters.size(); ++i) {
        const EmitterSpec& spec = c.emitters[i];
        EmitterLive& l = emitter_live[i];
        l.center = resolve_anchor(spec.at);
        float prm[static_cast<std::size_t>(EmitterParam::Count)] = {spec.rate, spec.size, 1.0f, spec.emissive, spec.velocity.x,
                                                                     spec.velocity.y};
        const std::int32_t place = spec.place.of_place ? find_place(c, PlaceKind::Emitter, static_cast<Index>(i)) : -1;
        const EvalContext ctx = eval_ctx_here(place >= 0 ? local_hour_of_place(place) : sky_h, scratch);
        // R6.6: emitter bindings smooth like every other binding (state sized at load)
        if (!spec.binds.empty()) {
            apply_bindings(spec.binds, emitter_binds[i], c, ctx, dt, prm, static_cast<std::int32_t>(EmitterParam::Count));
        }
        l.enabled = emitter_visible[i] != 0 && (spec.when == no_expr || truthy(eval_chapter_expr(c, spec.when, ctx, 1.0f)));
        l.rate = max_of(0.0f, prm[static_cast<std::size_t>(EmitterParam::Rate)]);
        l.size = max_of(0.0f, prm[static_cast<std::size_t>(EmitterParam::Size)]);
        l.opacity = clamp01(prm[static_cast<std::size_t>(EmitterParam::Opacity)]);
        l.emissive = max_of(0.0f, prm[static_cast<std::size_t>(EmitterParam::Emissive)]);
        l.velocity = {prm[static_cast<std::size_t>(EmitterParam::SpeedX)], prm[static_cast<std::size_t>(EmitterParam::SpeedY)],
                      spec.velocity.z};
    }
    // slots and items
    for (std::size_t i = 0; i < c.slots.size(); ++i) slots[i].pos = resolve_anchor(c.slots[i].at);
    for (std::size_t i = 0; i < c.items.size(); ++i) {
        ItemState& it = items[i];
        Xform x;
        switch (it.where) {
            case ItemWhere::World: x.pos = it.pos; break;
            case ItemWhere::Held:
                x.pos = player_hand_pos();
                x.rot = quat_from_yaw_deg(yaw_for_facing(body_->facing()));
                break;
            case ItemWhere::Slot:
                if (it.slot >= 0) {
                    x.pos = slots[static_cast<std::size_t>(it.slot)].pos;
                    x.rot = quat_from_yaw_deg(c.slots[static_cast<std::size_t>(it.slot)].yaw);
                }
                break;
            case ItemWhere::Hidden:
            case ItemWhere::Used:
                x.pos = item_home_pos(static_cast<Index>(i));
                break;
        }
        it.world = x;
    }
    // sound emitters (positions and local hours for the audio director)
    for (std::size_t i = 0; i < c.audio.emitters.size(); ++i) {
        emitter_sound_pos_[i] = resolve_anchor(c.audio.emitters[i].at);
        const std::int32_t place = c.audio.emitters[i].place.of_place ? find_place(c, PlaceKind::Sound, static_cast<Index>(i)) : -1;
        emitter_sound_here_[i] = place >= 0 ? local_hour_of_place(place) : sky_h;
    }
}

// ---------------------------------------------------------------- 9 rules

namespace {
Vec3 resolve_anchor_thunk(const void* ctx, const Anchor& a);
}

void World::step_rules(float dt) {
    PuzzleInputs pin;
    pin.sun_dir = sky_view.sun_dir;
    pin.sun_elevation_deg = sky_view.sun_elevation_deg;
    pin.moon_dir = sky_view.moon_dir;
    pin.moon_elevation_deg = sky_view.moon_elevation_deg;
    light_pos_scratch_.clear();
    for (const LightState& l : lights) light_pos_scratch_.push_back(l.pos);
    slot_items_scratch_.clear();
    for (const SlotState& sl : slots) slot_items_scratch_.push_back(sl.item);
    pin.light_positions = &light_pos_scratch_;
    pin.slot_items = &slot_items_scratch_;
    pin.builtins = builtins;
    pin.world = this;
    pin.resolve_anchor = &resolve_anchor_thunk;
    pin.resolve_ctx = this;
    pin.hour_params = params_;
    rules.update_variables(dt, builtins, this);
    puzzles.update(dt, pin, rules);
    rules.update_triggers(dt, builtins, *this);
    rules.run_fibers(dt, builtins, *this, puzzles);
}

namespace {
Vec3 resolve_anchor_thunk(const void* ctx, const Anchor& a) {
    // The world's anchors (props move: gnomons can be props).
    const World* w = static_cast<const World*>(ctx);
    Vec3 out = a.pos;
    if (a.kind == AnchorKind::World) return a.pos;
    if (a.kind == AnchorKind::Rail) return w->rail.point(a.rail) + a.pos;
    Vec3 parent;
    if (w->entity_position(a.entity, parent)) out = parent + a.pos;
    return out;
}
}  // namespace

// ---------------------------------------------------------------- 10 interactions

void World::compute_focus() {
    const Chapter& c = *chapter;
    const Vec3 lp = body_->position();
    hands_focus_ = Focus{};
    fire_focus_ = Focus{};
    up_focus_ = Focus{};
    companion_focus_ = Focus{};
    if (locked() || player.mode == PlayerMode::Astrolabe) {
        // the astrolabe still offers the kindle prompt at Lokum (the chosen light)
        if (player.mode != PlayerMode::Astrolabe) return;
    }
    const bool astro = player.mode == PlayerMode::Astrolabe;
    float best = 1.0e9f;
    float best_up = 1.0e9f;
    if (!astro) {
        // interactables (player)
        for (std::size_t i = 0; i < c.interactables.size(); ++i) {
            const InteractableSpec& is = c.interactables[i];
            if (is.who == Who::Companion) continue;
            const Vec3 p = resolve_anchor(is.at);
            const float dx = flat_dist(p, lp);
            if (dx > is.radius || abs_of(p.y - lp.y) > 1.6f) continue;
            if (!rules.interactable_available(static_cast<Index>(i), builtins, this)) continue;
            Focus f;
            f.kind = FocusKind::Interactable;
            f.index = static_cast<Index>(i);
            f.pos = p + Vec3{0.0f, 1.0f, 0.0f};
            f.icon = is.icon;
            f.key = is.key;
            f.satisfied = rules.interactable_satisfied(static_cast<Index>(i), player.held_item, builtins, this);
            f.needed_item = is.needs;
            f.dist = dx;
            if (is.key == PromptKey::Interact && dx < best) {
                best = dx;
                hands_focus_ = f;
            } else if (is.key == PromptKey::Up && dx < best_up) {
                best_up = dx;
                up_focus_ = f;
            } else if (is.key == PromptKey::Companion && companion_focus_.kind == FocusKind::None) {
                companion_focus_ = f;
            }
        }
        // items lying in the world
        for (std::size_t i = 0; i < c.items.size(); ++i) {
            const ItemState& it = items[i];
            if (it.where != ItemWhere::World) continue;
            const float dx = flat_dist(it.pos, lp);
            if (dx > 0.8f || abs_of(it.pos.y - lp.y) > 1.6f || dx >= best) continue;
            best = dx;
            hands_focus_ = Focus{};
            hands_focus_.kind = FocusKind::Item;
            hands_focus_.index = static_cast<Index>(i);
            hands_focus_.pos = it.pos + Vec3{0.0f, 0.6f, 0.0f};
            hands_focus_.icon = c.items[i].icon;
            hands_focus_.dist = dx;
        }
        // slots
        for (std::size_t i = 0; i < c.slots.size(); ++i) {
            const SlotSpec& ss = c.slots[i];
            const Vec3 p = slots[i].pos;
            const float dx = flat_dist(p, lp);
            if (dx > ss.radius || abs_of(p.y - lp.y) > 1.9f || dx >= best) continue;
            if (ss.avail_if != no_expr && !truthy(eval(ss.avail_if, 1.0f))) continue;
            const Index in_slot = slots[i].item;
            const bool locked_slot = ss.lock_if != no_expr && truthy(eval(ss.lock_if, 0.0f));
            const Index held = player.held_item;
            bool accepts = held >= 0;
            if (held >= 0 && !ss.accepts.empty()) {
                accepts = false;
                for (Index a : ss.accepts) accepts = accepts || a == held;
            }
            const bool can = (held >= 0 && in_slot == no_index && accepts) || (held < 0 && in_slot >= 0 && !locked_slot) ||
                             (held >= 0 && in_slot >= 0 && accepts && !locked_slot);
            if (!can) continue;
            best = dx;
            hands_focus_ = Focus{};
            hands_focus_.kind = FocusKind::Slot;
            hands_focus_.index = static_cast<Index>(i);
            hands_focus_.pos = p + Vec3{0.0f, 0.4f, 0.0f};
            hands_focus_.icon = ss.icon;
            hands_focus_.dist = dx;
        }
        // portals
        for (std::size_t i = 0; i < c.portals.size(); ++i) {
            const Portal& pt = c.portals[i];
            if (pt.node < 0) continue;
            const Vec3 p = c.nodes[static_cast<std::size_t>(pt.node)].pos;
            const float dx = flat_dist(p, lp);
            if (dx > 0.6f || abs_of(p.y - lp.y) > 1.0f || dx >= best_up) continue;
            if (pt.open_if != no_expr && !truthy(eval(pt.open_if, 1.0f))) continue;
            best_up = dx;
            up_focus_ = Focus{};
            up_focus_.kind = FocusKind::Portal;
            up_focus_.index = static_cast<Index>(i);
            up_focus_.pos = p + Vec3{0.0f, 1.8f, 0.0f};
            up_focus_.icon = pt.icon;
            up_focus_.key = pt.key;
            up_focus_.dist = dx;
        }
        // spots (Q)
        if (lokum.mode != CompanionMode::Absent) {
            float bs = 1.0e9f;
            for (std::size_t i = 0; i < c.spots.size(); ++i) {
                const SpotSpec& sp = c.spots[i];
                const Vec3 p = resolve_anchor(sp.at);
                const float dx = flat_dist(p, lp);
                if (dx > sp.radius || abs_of(p.y - lp.y) > 1.2f || dx >= bs) continue;
                if (sp.avail_if != no_expr && !truthy(eval(sp.avail_if, 1.0f))) continue;
                bs = dx;
                companion_focus_ = Focus{};
                companion_focus_.kind = FocusKind::Spot;
                companion_focus_.index = static_cast<Index>(i);
                companion_focus_.pos = p + Vec3{0.0f, 0.5f, 0.0f};
                companion_focus_.icon = sp.icon;
                companion_focus_.key = PromptKey::Companion;
                companion_focus_.dist = dx;
            }
        }
    }
    // fire acts: Lokum within kindle range (R10), or a flame prop within its radius along x
    float best_fire = 1.0e9f;
    // A packed Lokum is on her back (distance 0, R10) and wins over every wick, except that a
    // wick her hand flame may meet takes the focus from him: otherwise no lamp could ever be met
    // while he rides in the pack (on player-only ways - ladders - he never hops off). Review:
    // the lamp up a ladder that validated and then soft-locked.
    bool packed_focus = false;
    if (lokum.mode != CompanionMode::Absent) {
        // R10: Lokum within kindle_range, or in the pack (then he is on her back)
        const float d = lokum.mode == CompanionMode::Pack ? 0.0f : distance(lokum.world_pos, lp);
        if (d <= params_->lokum.kindle_range) {
            // ranked against wicks by the distance along x from her hand (what she reaches toward)
            const Vec3 hand = lp + Vec3{0.25f * body_->facing(), 1.0f, 0.0f};
            const Vec3 fl = lokum_flame_point(*params_, lokum.world_pos, 0.0f);
            best_fire = lokum.mode == CompanionMode::Pack ? 0.0f : abs_of(fl.x - hand.x);
            packed_focus = lokum.mode == CompanionMode::Pack;
            fire_focus_.kind = FocusKind::Kindle;
            fire_focus_.index = 0;
            fire_focus_.pos = lokum.world_pos + Vec3{0.0f, 0.9f, 0.0f};
            fire_focus_.dist = d;
        }
    }
    if (!astro) {
        const std::int32_t hf = held_flame();
        for (std::size_t f = 1; f < c.flames.size(); ++f) {
            const FlameRef& fr = c.flames[f];
            if (fr.owner != FlameOwner::Prop) continue;
            const FlameSpec& fs = c.props[static_cast<std::size_t>(fr.index)].flame;
            const Vec3 fp = flame_point(static_cast<std::int32_t>(f));
            const float dx = flat_dist(fp, lp);
            if (dx > fs.radius || fp.y - lp.y > 2.6f || fp.y < lp.y - 0.5f) continue;
            // meet needs a hand flame that may light it; put out needs a lit flame
            bool may_meet = false;
            if (hf >= 0) {
                const Index item = c.flames[static_cast<std::size_t>(hf)].index;
                if (fs.light_by_items.empty()) {
                    may_meet = false;
                } else {
                    for (Index li : fs.light_by_items) may_meet = may_meet || li == item;
                }
            }
            if (!may_meet && !flames[f].lit) continue;
            // ranked by the distance along x from her hand to the wick
            const Vec3 hand = lp + Vec3{0.25f * body_->facing(), 1.0f, 0.0f};
            const float rank = abs_of(fp.x - hand.x);
            if (rank >= best_fire && !(packed_focus && may_meet)) continue;
            packed_focus = false;
            best_fire = rank;
            fire_focus_ = Focus{};
            fire_focus_.kind = may_meet ? FocusKind::Meet : FocusKind::PutOut;
            fire_focus_.index = static_cast<Index>(f);
            fire_focus_.pos = fp + Vec3{0.0f, 0.3f, 0.0f};
            fire_focus_.dist = dx;
        }
    }
}

void World::step_interactions(float dt, const InputState& in) {
    const Chapter& c = *chapter;
    step_kneel(dt);
    compute_focus();
    const bool can_act = !locked() && (player.mode == PlayerMode::Walk || player.mode == PlayerMode::Astrolabe);
    const bool e_pressed = was_pressed(in, Button::Interact);
    const bool hands_pressed = e_pressed || was_pressed(in, Button::Hands);
    const bool hands_down = is_down(in, Button::Interact) || is_down(in, Button::Hands);
    bool hands_used = false;
    // ---- hands: hold interactables in progress
    if (player.hold_interactable != no_index) {
        const InteractableSpec& is = c.interactables[static_cast<std::size_t>(player.hold_interactable)];
        if (!hands_down || hands_focus_.index != player.hold_interactable) {
            player.hold_interactable = no_index;
            player.hands_held = 0.0f;
        } else {
            player.hands_held += dt;
            hands_focus_.hold_progress = clamp01(player.hands_held / max_of(0.05f, is.hold_time));
            if (player.hands_held >= is.hold_time) {
                const Index idx = player.hold_interactable;
                player.hold_interactable = no_index;
                player.hands_held = 0.0f;
                const bool sat = rules.interactable_satisfied(idx, player.held_item, builtins, this);
                if (rules.use_interactable(idx, false, sat, *this) && is.needs >= 0 && !is.keep) consume_item(is.needs);
            }
        }
        hands_used = true;
    }
    // press-mode interactable with do_hold: decided on release
    if (hands_tracking_) {
        player.hands_held += dt;
        const Index idx = hands_tracking_index_;
        const InteractableSpec& is = c.interactables[static_cast<std::size_t>(idx)];
        if (!hands_down || player.hands_held >= is.hold_time) {
            const bool long_press = player.hands_held >= is.hold_time;
            hands_tracking_ = false;
            player.hands_held = 0.0f;
            const bool sat = rules.interactable_satisfied(idx, player.held_item, builtins, this);
            if (rules.use_interactable(idx, long_press, sat, *this) && is.needs >= 0 && !is.keep && sat) consume_item(is.needs);
        }
        hands_used = true;
    }
    if (can_act && hands_pressed && !hands_used && player.mode == PlayerMode::Walk && hands_focus_.kind != FocusKind::None) {
        hands_used = true;
        const Focus& f = hands_focus_;
        if (f.kind == FocusKind::Interactable) {
            const InteractableSpec& is = c.interactables[static_cast<std::size_t>(f.index)];
            if (is.mode == PressMode::Hold) {
                player.hold_interactable = f.index;
                player.hands_held = 0.0f;
            } else if (is.on_hold != no_list) {
                hands_tracking_ = true;
                hands_tracking_index_ = f.index;
                player.hands_held = 0.0f;
            } else {
                const bool sat = f.satisfied;
                const bool used = rules.use_interactable(f.index, false, sat, *this);
                if (used && is.needs >= 0 && !is.keep) consume_item(is.needs);
                if (lale_rig_ >= 0) lale_puppet_.play_upper(is.clip == no_str ? "reach" : str_of(c, is.clip), "", 0.15f, 1.0f);
                player.mode = PlayerMode::Interact;
                player.lock_time = 0.3f;
                player.mode_time = 0.0f;
            }
        } else if (f.kind == FocusKind::Item) {
            const Index pick = f.index;
            const Index held = player.held_item;
            const Vec3 where = items[static_cast<std::size_t>(pick)].pos;
            if (held >= 0) {
                item_leaves_hand(held);
                if (c.items[static_cast<std::size_t>(held)].home_on_swap) {
                    item_to_home(held);
                } else {
                    items[static_cast<std::size_t>(held)].where = ItemWhere::World;
                    items[static_cast<std::size_t>(held)].pos = where;
                }
            }
            set_held(pick);
            if (lale_rig_ >= 0) lale_puppet_.play_upper("pick_up", "", 0.15f, 1.0f);
            player.mode = PlayerMode::Interact;
            player.lock_time = 0.3f;
        } else if (f.kind == FocusKind::Slot) {
            const std::size_t si = static_cast<std::size_t>(f.index);
            const SlotSpec& ss = c.slots[si];
            const Index in_slot = slots[si].item;
            const Index held = player.held_item;
            if (held >= 0) {
                item_leaves_hand(held);  // R1.5: put back -> out
                items[static_cast<std::size_t>(held)].where = ItemWhere::Slot;
                items[static_cast<std::size_t>(held)].slot = f.index;
                slots[si].item = held;
                if (in_slot >= 0) {
                    if (c.items[static_cast<std::size_t>(in_slot)].home_on_swap && c.items[static_cast<std::size_t>(in_slot)].home_slot != f.index) {
                        items[static_cast<std::size_t>(in_slot)].where = ItemWhere::World;
                        items[static_cast<std::size_t>(in_slot)].slot = no_index;
                        set_held(in_slot);
                    } else {
                        set_held(in_slot);
                    }
                    if (ss.on_take != no_list) rules.start_list(ss.on_take, EntityRef{EntityKind::Slot, f.index});
                }
                if (ss.on_put != no_list) rules.start_list(ss.on_put, EntityRef{EntityKind::Slot, f.index});
            } else if (in_slot >= 0) {
                set_held(in_slot);
                if (ss.on_take != no_list) rules.start_list(ss.on_take, EntityRef{EntityKind::Slot, f.index});
            }
            if (lale_rig_ >= 0) lale_puppet_.play_upper(held >= 0 ? "put_down" : "pick_up", "", 0.15f, 1.0f);
            player.mode = PlayerMode::Interact;
            player.lock_time = 0.3f;
        }
    }
    // ---- fire acts (MECHANIC R10 as marked [action, 2026-11-27]; ACTION 2.2)
    // Strike (pad X, J, LMB): a fire act on PRESS (kindle or meet); it never puts anything out.
    // Keyboard E (Interact) with no hands target: tap or hold told apart on release (tap = the
    // fire act, hold 0.6 s = put out), the one key that keeps the old table.
    // Cap (pad LB, K, F, RMB): a tap pinches the hand flame when no lit flame is in focus; held
    // 0.6 s standing within 1.2 m of a lit lamp or Lokum it puts that flame out.
    if (can_act && was_pressed(in, Button::Strike)) fire_tap();
    const bool e_fire_pressed = e_pressed && !hands_used;
    const bool e_down = is_down(in, Button::Interact);
    if (fire_tracking_) {
        if (!can_act) {
            fire_tracking_ = false;
            player.interact_held = 0.0f;
        } else if (e_down) {
            player.interact_held += dt;
            if (player.interact_held >= interact_hold_s) {
                fire_tracking_ = false;
                player.interact_held = 0.0f;
                fire_hold(false);
            }
        } else {
            fire_tracking_ = false;
            if (player.interact_held < interact_hold_s) fire_tap();
            player.interact_held = 0.0f;
        }
    } else if (can_act && e_fire_pressed) {
        fire_tracking_ = true;
        player.interact_held = 0.0f;
        if (!e_down) {
            // pressed and released within one update: a tap
            fire_tracking_ = false;
            fire_tap();
        }
    }
    const bool cap_down = is_down(in, Button::Cap);
    if (cap_tracking_) {
        if (!can_act) {
            cap_tracking_ = false;
            cap_held_ = 0.0f;
        } else if (cap_down) {
            cap_held_ += dt;
            if (cap_held_ >= interact_hold_s) {
                cap_tracking_ = false;
                cap_held_ = 0.0f;
                fire_hold(true);
            }
        } else {
            cap_tracking_ = false;
            if (cap_held_ < interact_hold_s) cap_tap();
            cap_held_ = 0.0f;
        }
    } else if (can_act && was_pressed(in, Button::Cap) && player.mode != PlayerMode::Astrolabe) {
        cap_tracking_ = true;
        cap_held_ = 0.0f;
        if (!cap_down) {
            cap_tracking_ = false;
            cap_tap();
        }
    }
    // ---- Q: send / stay at a spot, else come (never while the astrolabe is raised, R10)
    if (was_pressed(in, Button::Companion) && !locked() && player.mode == PlayerMode::Walk) {
        if (companion_focus_.kind == FocusKind::Spot) {
            companion_send(companion_focus_.index);
            if (lale_rig_ >= 0) lale_puppet_.play_upper("point", "", 0.15f, 1.0f);
        } else if (companion_focus_.kind == FocusKind::Interactable) {
            const bool sat = companion_focus_.satisfied;
            rules.use_interactable(companion_focus_.index, false, sat, *this);
        } else {
            companion_come();
            if (lale_rig_ >= 0) lale_puppet_.play_upper("call", "", 0.15f, 1.0f);
        }
    }
    // ---- Up: portals and up interactables
    if (was_pressed(in, Button::Up) && can_act && player.mode == PlayerMode::Walk) {
        if (up_focus_.kind == FocusKind::Portal) {
            use_portal(up_focus_.index);
        } else if (up_focus_.kind == FocusKind::Interactable) {
            const InteractableSpec& is = c.interactables[static_cast<std::size_t>(up_focus_.index)];
            if (rules.use_interactable(up_focus_.index, false, up_focus_.satisfied, *this) && is.needs >= 0 && !is.keep) {
                consume_item(is.needs);
            }
        }
    }
    if (fire_tracking_ && fire_focus_.kind != FocusKind::None) fire_focus_.hold_progress = clamp01(player.interact_held / interact_hold_s);
    if (cap_tracking_ && fire_focus_.kind != FocusKind::None) fire_focus_.hold_progress = clamp01(cap_held_ / interact_hold_s);
}

// ---------------------------------------------------------------- 11 presentation

void World::step_presentation(float dt) {
    const Chapter& c = *chapter;
    // fade
    if (present.fade_task != 0 || present.fade != present.fade_target) {
        present.fade_elapsed += dt;
        const float k = present.fade_time > 0.0f ? clamp01(present.fade_elapsed / present.fade_time) : 1.0f;
        present.fade = lerp(present.fade_from, present.fade_target, k);
        if (k >= 1.0f) {
            present.fade = present.fade_target;
            finish_task(present.fade_task);
            present.fade_task = 0;
        }
    }
    if (player.mode == PlayerMode::Portal && player.portal >= 0) {
        const float half = max_of(0.05f, c.portals[static_cast<std::size_t>(player.portal)].fade);
        const float k = player.mode_time < half ? player.mode_time / half : 2.0f - player.mode_time / half;
        present.fade = max_of(present.fade_target, clamp01(k));
    }
    if (present.caption_left > 0.0f) {
        present.caption_left -= dt;
        if (present.caption_left <= 0.0f) present.caption = no_str;
    }
    for (std::size_t i = 0; i < present.bubbles.size();) {
        present.bubbles[i].left -= dt;
        if (present.bubbles[i].left <= 0.0f) present.bubbles.erase(present.bubbles.begin() + static_cast<std::ptrdiff_t>(i));
        else ++i;
    }
    if (present.credits_task != 0) {
        present.credits_left -= dt;
        if (present.credits_left <= 0.0f) {
            finish_task(present.credits_task);
            present.credits_task = 0;
        }
    }
    // notebook page clock: voices start with their lines; auto pages close themselves
    if (present.notebook_page != no_index) {
        const NotebookPage& pg = c.notebook.pages[static_cast<std::size_t>(present.notebook_page)];
        present.notebook_t += dt;
        while (present.notebook_next_line < static_cast<std::int32_t>(pg.lines.size()) &&
               present.notebook_t >= pg.lines[static_cast<std::size_t>(present.notebook_next_line)].at) {
            const NotebookLine& ln = pg.lines[static_cast<std::size_t>(present.notebook_next_line)];
            if (ln.voice != no_str) {
                std::string sound;
                const std::string_view stem = str_of(c, ln.voice);
                const std::string want = cat({stem, "_", config_.settings.voice_language});
                sound = audio.has_sound(want) ? want : cat({stem, "_tr"});
                if (audio.has_sound(sound)) {
                    AudioCmd cmd;
                    cmd.sound = sound;
                    cmd.bus = AudioBus::Voice;
                    cmd.gain = 1.0f;
                    audio_out_.push_back(cmd);
                }
            }
            ++present.notebook_next_line;
        }
        if (pg.close == NotebookClose::Auto && notebook_can_close()) close_notebook();
    }
    // camera: the follow point is Lale's body; shots resolve their pose here
    if (camera.state().shot != no_index) {
        const ShotSpec& s = c.camera.shots[static_cast<std::size_t>(camera.state().shot)];
        Vec3 pos = s.pos;
        Vec3 look = resolve_anchor(s.look);
        if (!is_none(s.follow)) {
            Vec3 fp;
            if (entity_position(s.follow, fp)) {
                Vec3 base = s.look.kind == AnchorKind::World ? s.look.pos : look;
                pos = s.pos + (fp - base);
                look = fp;
            }
        }
        camera.set_shot_pose(pos, look);
    }
    camera.update(dt, body_->position(), player.facing_blend >= 0.0f ? 1.0f : -1.0f);
    // audio
    {
        const EvalContext ctx = eval_ctx();
        AudioWorldInput ai;
        ai.ctx = &ctx;
        ai.listener = body_->position();
        ai.duck_target = 1.0f;
        if (present.notebook_page != no_index) ai.duck_target = c.notebook.pages[static_cast<std::size_t>(present.notebook_page)].duck;
        ai.emitter_pos = &emitter_sound_pos_;
        ai.emitter_here = &emitter_sound_here_;
        audio.update(dt, ai);
    }
    particles.update(dt, emitter_live, sky_view.wind);
    step_puppets(dt);
}

// ================================================================ notebook

bool World::notebook_can_close() const {
    if (present.notebook_page == no_index) return false;
    const NotebookPage& pg = chapter->notebook.pages[static_cast<std::size_t>(present.notebook_page)];
    float end = 0.0f;
    if (!pg.lines.empty()) end = pg.lines.back().at + pg.lines.back().ink;
    return present.notebook_t >= end + pg.hold;
}

void World::close_notebook() {
    if (present.notebook_page == no_index) return;
    present.notebook_page = no_index;
    present.notebook_t = 0.0f;
    finish_task(present.notebook_task);
    present.notebook_task = 0;
}

void World::open_notebook(Index page) {
    if (page < 0 || static_cast<std::size_t>(page) >= chapter->notebook.pages.size()) return;
    if (present.notebook_page != no_index) close_notebook();
    present.notebook_page = page;
    present.notebook_t = 0.0f;
    present.notebook_next_line = 0;
}

// ================================================================ navigation / teleport

bool World::navigate(Vec3 target, float arrive_radius, InputState& out) {
    out = InputState{};
    BodyIntent bi;
    const bool arrived = body_->navigate(target, arrive_radius, segment_open, bi);
    out.move_x = bi.move_x;
    out.move_y = bi.move_y;
    if (bi.hurry) out.down |= button_bit(Button::Hurry);
    return arrived;
}

void World::teleport_lale(Vec3 pos, float facing) {
    const bool bring = lokum.mode == CompanionMode::Follow || lokum.mode == CompanionMode::Pack;
    body_->place(pos, facing);
    if (bring) place_lokum_near(body_->position());
    camera.snap();
    hours_dirty = true;
}

// ================================================================ actions (RuleHost)

std::uint32_t World::start_action(const Action& a) {
    const Chapter& c = *chapter;
    switch (a.kind) {
        case ActionKind::Give: {
            if (a.target.kind != EntityKind::Item || a.target.index < 0) return 0;
            if (player.held_item >= 0 && player.held_item != a.target.index) drop_held_at_feet();
            ItemState& it = items[static_cast<std::size_t>(a.target.index)];
            if (it.where == ItemWhere::Slot && it.slot >= 0) slots[static_cast<std::size_t>(it.slot)].item = no_index;
            set_held(a.target.index);
            return 0;
        }
        case ActionKind::Take:
            if (a.target.kind == EntityKind::Item && a.target.index >= 0) consume_item(a.target.index);
            return 0;
        case ActionKind::PlaceItem: {
            if (a.target.kind != EntityKind::Item || a.target.index < 0) return 0;
            const Index item = a.target.index;
            item_leaves_hand(item);
            ItemState& it = items[static_cast<std::size_t>(item)];
            if (it.where == ItemWhere::Slot && it.slot >= 0) slots[static_cast<std::size_t>(it.slot)].item = no_index;
            if (a.target2.kind == EntityKind::Slot && a.target2.index >= 0) {
                SlotState& s = slots[static_cast<std::size_t>(a.target2.index)];
                if (s.item >= 0 && s.item != item) item_to_home(s.item);
                it.where = ItemWhere::Slot;
                it.slot = a.target2.index;
                s.item = item;
            } else {
                it.where = ItemWhere::World;
                it.slot = no_index;
                it.pos = resolve_anchor(a.at);
            }
            return 0;
        }
        case ActionKind::Pose: {
            if (a.target.kind != EntityKind::Prop || a.target.index < 0) return 0;
            PropState& p = props[static_cast<std::size_t>(a.target.index)];
            Index pose = find_pose(c, a.target.index, a.name);
            if (pose == no_index) pose = 0;
            finish_task(p.task);
            // current blended pose becomes the start: approximate with the target of the last tween
            p.from_pose = p.tween_t >= 0.5f ? p.pose : p.from_pose;
            p.pose = pose;
            p.ease = a.ease;
            p.tween_time = a.time;
            if (a.time <= 0.0f) {
                p.tween_t = 1.0f;
                p.from_pose = pose;
                p.task = 0;
                return 0;
            }
            p.tween_t = 0.0f;
            p.task = new_task(TaskKind::Pose, a.target.index);
            return p.task;
        }
        case ActionKind::Show:
        case ActionKind::Hide: {
            const bool on = a.kind == ActionKind::Show;
            const std::size_t i = static_cast<std::size_t>(a.target.index < 0 ? 0 : a.target.index);
            if (a.target.kind == EntityKind::Prop && i < props.size()) props[i].visible = on;
            else if (a.target.kind == EntityKind::Light && i < lights.size()) lights[i].visible = on;
            else if (a.target.kind == EntityKind::Emitter && i < emitter_visible.size()) emitter_visible[i] = on ? 1 : 0;
            return 0;
        }
        case ActionKind::ActorGo: {
            if (a.target.kind != EntityKind::Actor || a.target.index < 0) return 0;
            ActorState& s = actors[static_cast<std::size_t>(a.target.index)];
            finish_task(s.go_task);
            s.mode = ActorMode::Scripted;
            s.state_name = no_str;
            s.move_from = s.pos;
            s.move_to = resolve_anchor(a.at);
            s.move_t = 0.0f;
            const float spd = a.f0 > 0.0f ? a.f0 : max_of(0.05f, c.actors[static_cast<std::size_t>(a.target.index)].speed);
            s.move_time = distance(s.move_from, s.move_to) / spd;
            s.clip_dirty = true;
            if (s.move_time <= 0.0f) {
                s.pos = s.move_to;
                return 0;
            }
            s.go_task = new_task(TaskKind::ActorGo, a.target.index);
            return s.go_task;
        }
        case ActionKind::ActorPlay: {
            if (a.target.kind != EntityKind::Actor || a.target.index < 0) return 0;
            const std::size_t i = static_cast<std::size_t>(a.target.index);
            ActorState& s = actors[i];
            if (i < actor_puppets_.size() && actor_rig_[i] >= 0) actor_puppets_[i].play(str_of(c, a.name), 0.15f, 1.0f);
            if (a.loop) {
                s.clip = a.name;
                return 0;
            }
            finish_task(s.play_task);
            s.play_task = new_task(TaskKind::ActorPlay, a.target.index);
            return s.play_task;
        }
        case ActionKind::ActorFace: {
            if (a.target.kind != EntityKind::Actor || a.target.index < 0) return 0;
            ActorState& s = actors[static_cast<std::size_t>(a.target.index)];
            Vec3 tp;
            if (!is_none(a.target2) && entity_position(a.target2, tp)) {
                const float dx = tp.x - s.pos.x;
                const float dz = tp.z - s.pos.z;
                if (abs_of(dx) + abs_of(dz) > 1e-4f) s.yaw = std::atan2(dx, -dz) * rad_to_deg;
            } else {
                s.yaw = a.f0;
            }
            s.target_yaw = s.yaw;
            return 0;
        }
        case ActionKind::ActorShow:
        case ActionKind::ActorHide: {
            if (a.target.kind != EntityKind::Actor || a.target.index < 0) return 0;
            ActorState& s = actors[static_cast<std::size_t>(a.target.index)];
            const bool on = a.kind == ActionKind::ActorShow;
            finish_task(s.show_task);
            s.fade_swap = false;
            if (on && s.mode == ActorMode::Hidden) s.mode = ActorMode::Schedule;
            if (!on) s.mode = ActorMode::Hidden;
            if (a.time <= 0.0f) {
                s.visible = on;
                s.opacity = on ? 1.0f : 0.0f;
                s.fade_dir = 0.0f;
                return 0;
            }
            s.visible = true;
            s.fade_time = a.time;
            s.fade_dir = on ? 1.0f : -1.0f;
            s.show_task = new_task(TaskKind::ActorShow, a.target.index);
            return s.show_task;
        }
        case ActionKind::ActorResume: {
            if (a.target.kind != EntityKind::Actor || a.target.index < 0) return 0;
            ActorState& s = actors[static_cast<std::size_t>(a.target.index)];
            finish_task(s.go_task);
            s.go_task = 0;
            s.mode = ActorMode::Schedule;
            s.entry = -3;  // re-resolve: walks back to its schedule place
            s.visible = true;
            s.opacity = max_of(s.opacity, 1.0f);
            return 0;
        }
        case ActionKind::Bubble: {
            Presentation::Bubble b;
            b.who = a.target;
            b.icons_first = a.list_first;
            b.icons_count = a.list_count;
            b.left = a.time > 0.0f ? a.time : 2.0f;
            if (present.bubbles.size() < 8) present.bubbles.push_back(b);
            return 0;
        }
        case ActionKind::LokumCome:
            if (lokum.mode == CompanionMode::Asleep) return 0;
            if (lokum.mode == CompanionMode::Scripted || lokum.mode == CompanionMode::Stay || lokum.mode == CompanionMode::AtGoal ||
                lokum.mode == CompanionMode::Sent || lokum.mode == CompanionMode::HintWalk) {
                lokum.mode = CompanionMode::Follow;
                lokum.path.clear();
                lokum.mode_time = 0.0f;
            }
            return 0;
        case ActionKind::LokumStay: {
            if (lokum.mode == CompanionMode::Absent) return 0;
            if (a.has_at) {
                const RailPos goal = rail.resolve(a.at, Who::Companion);
                if (lokum.mode == CompanionMode::Pack) place_lokum_near(body_->position());
                companion_path_to(goal, true);
            } else {
                lokum.path.clear();
                lokum.arrived = true;
            }
            lokum.mode = CompanionMode::Stay;
            lokum.mode_time = 0.0f;
            return 0;
        }
        case ActionKind::LokumGo: {
            if (lokum.mode == CompanionMode::Absent) return 0;
            if (lokum.mode == CompanionMode::Pack || lokum.mode == CompanionMode::Ride) place_lokum_near(body_->position());
            if (lokum.mode == CompanionMode::Asleep) return 0;
            const RailPos goal = rail.resolve(a.at, Who::Companion);
            finish_task(lokum.go_task);
            lokum.mode = CompanionMode::Scripted;
            lokum.mode_time = 0.0f;
            if (!companion_path_to(goal, true)) {
                lokum.arrived = true;
                return 0;
            }
            lokum.go_task = new_task(TaskKind::LokumGo, 0);
            return lokum.go_task;
        }
        case ActionKind::LokumSleep:
            if (lokum.mode == CompanionMode::Absent) return 0;
            if (lokum.mode == CompanionMode::Pack || lokum.mode == CompanionMode::Ride) place_lokum_near(body_->position());
            lokum.mode = CompanionMode::Asleep;
            lokum.path.clear();
            if (lokum_rig_ >= 0) lokum_puppet_.play("sleep", 0.4f, 1.0f);
            return 0;
        case ActionKind::LokumWake:
            if (lokum.mode == CompanionMode::Asleep) {
                lokum.mode = CompanionMode::Follow;
                lokum.mode_time = 0.0f;
                lokum.path.clear();
                if (lokum_rig_ >= 0) lokum_puppet_.play("wake", 0.3f, 1.0f);
            }
            return 0;
        case ActionKind::LokumPlay:
            if (lokum_rig_ >= 0) lokum_puppet_.play(str_of(c, a.name), 0.2f, 1.0f);
            return 0;
        case ActionKind::LalePlay: {
            if (lale_rig_ < 0) return 0;
            lale_puppet_.play_upper(str_of(c, a.name), "", 0.15f, 1.0f);
            finish_task(player.play_task);
            player.play_task = new_task(TaskKind::LalePlay, 0);
            return player.play_task;
        }
        case ActionKind::LaleFace: {
            Vec3 tp;
            if (!is_none(a.target2) && entity_position(a.target2, tp)) {
                player.forced_facing = tp.x >= body_->position().x ? 1.0f : -1.0f;
            } else {
                player.forced_facing = a.f0 >= 0.0f ? 1.0f : -1.0f;
            }
            return 0;
        }
        case ActionKind::LaleGo: {
            finish_task(player.go_task);
            player.going = true;
            player.go_target = resolve_anchor(a.at);
            player.mode = PlayerMode::Scripted;
            player.go_task = new_task(TaskKind::LaleGo, 0);
            return player.go_task;
        }
        case ActionKind::Sound: {
            const Vec3 p = a.has_at ? resolve_anchor(a.at) : body_->position();
            audio.one_shot(str_of(c, a.name), a.has_at, p, a.f0, a.f1);
            return 0;
        }
        case ActionKind::Music: audio.set_music_state(a.name); return 0;
        case ActionKind::Shot: {
            if (a.target.kind != EntityKind::Shot || a.target.index < 0) return 0;
            camera.start_shot(a.target.index, a.time);
            if (camera.shot_settled()) return 0;
            return new_task(TaskKind::Shot, a.target.index);
        }
        case ActionKind::ShotEnd:
            camera.end_shot(a.time);
            if (camera.shot_settled()) return 0;
            return new_task(TaskKind::Shot, -1);
        case ActionKind::LockInput: ++script_lock_; return 0;
        case ActionKind::UnlockInput:
            if (script_lock_ > 0) --script_lock_;
            return 0;
        case ActionKind::Fade: {
            finish_task(present.fade_task);
            present.fade_from = present.fade;
            present.fade_target = clamp01(a.f0);
            present.fade_time = a.time;
            present.fade_elapsed = 0.0f;
            present.fade_color = a.color;
            if (a.time <= 0.0f) {
                present.fade = present.fade_target;
                present.fade_task = 0;
                return 0;
            }
            present.fade_task = new_task(TaskKind::Fade, 0);
            return present.fade_task;
        }
        case ActionKind::Teleport: {
            const Vec3 p = resolve_anchor(a.at);
            if (allows(a.who, Who::Player)) {
                body_->place(p, body_->facing());
                camera.snap();
            }
            if (allows(a.who, Who::Companion) && lokum.mode != CompanionMode::Absent) {
                const CompanionMode m = lokum.mode;
                place_lokum_near(allows(a.who, Who::Player) ? body_->position() : p);
                if (m == CompanionMode::Asleep) lokum.mode = m;
            }
            hours_dirty = true;
            return 0;
        }
        case ActionKind::StartRide: {
            if (a.target.kind != EntityKind::Ride || a.target.index < 0) return 0;
            const std::uint32_t task = new_task(TaskKind::Ride, a.target.index);
            start_ride(a.target.index, task);
            return task;
        }
        case ActionKind::Title: present.title_requested = true; return 0;
        case ActionKind::Caption:
            present.caption = a.name;
            present.caption_left = a.time > 0.0f ? a.time : 3.0f;
            present.caption_total = present.caption_left;
            return 0;
        case ActionKind::Burst:
            if (a.target.kind == EntityKind::Emitter) particles.burst(a.target.index, static_cast<std::uint32_t>(max_of(0.0f, a.f0)));
            return 0;
        case ActionKind::Checkpoint: present.checkpoint = a.name == no_str ? find_string(c, "checkpoint") : a.name; return 0;
        case ActionKind::Lens: {
            const std::string id(str_of(c, a.name));
            if (!id.empty() && !has_lens(id)) {
                owned_lenses.push_back(id);
                present.lenses_granted.push_back(id);
            }
            return 0;
        }
        case ActionKind::Journal:
            if (a.mode == 0) present.sketches.emplace_back(str_of(c, a.name));
            else if (a.mode == 1) present.postcard = true;
            else {
                present.journal_open = true;
                present.journal_page = a.name;
            }
            return 0;
        case ActionKind::HourTo: {
            finish_task(time.tween_task);
            time.tween = true;
            time.tween_from = time.t;
            time.tween_to = a.f0;
            if (time_mode == TimeMode::Loop) time.tween_to = time.t + hour_delta(hour_of(time.t), hour_of(a.f0));
            time.tween_time = a.time;
            time.tween_elapsed = 0.0f;
            time.tween_ease = a.ease;
            if (a.time <= 0.0f) {
                time.t = time.tween_to;
                time.tween = false;
                return 0;
            }
            time.tween_task = new_task(TaskKind::HourTo, 0);
            return time.tween_task;
        }
        case ActionKind::Complete:
            complete = true;
            present.complete_requested = true;
            return 0;
        case ActionKind::Credits:
            present.credits_left = 3.0f;
            present.credits_task = new_task(TaskKind::Credits, 0);
            return present.credits_task;
        case ActionKind::Kindle: {
            const std::int32_t f = flame_of(a.target);
            if (f < 0) return 0;
            float h = hour_of(time.t);
            switch (static_cast<KindleFrom>(a.mode)) {
                case KindleFrom::Sky: h = hour_of(time.t); break;
                case KindleFrom::Lens: {
                    const LensInfo* li = catalog_->lens(str_of(c, a.name));
                    if (li == nullptr) return 0;
                    h = li->hour;
                    break;
                }
                case KindleFrom::Flame: {
                    const std::int32_t src = flame_of(a.target2);
                    if (src < 0 || !flames[static_cast<std::size_t>(src)].lit) return 0;
                    h = flames[static_cast<std::size_t>(src)].hour;
                    break;
                }
                case KindleFrom::Hour: h = hour_of(a.f0); break;
                case KindleFrom::Out: snuff_flame(f, true); return 0;
            }
            kindle_action(f, h);
            return 0;
        }
        case ActionKind::Snuff: {
            const std::int32_t f = flame_of(a.target);
            if (f >= 0) snuff_flame(f, true);
            return 0;
        }
        case ActionKind::FlameReach: {
            const std::int32_t f = flame_of(a.target);
            if (f < 0) return 0;
            FlameState& fs = flames[static_cast<std::size_t>(f)];
            finish_task(fs.reach_task);
            fs.reach_from = fs.reach;
            fs.reach_to = max_of(0.0f, a.f0);
            fs.reach_t = 0.0f;
            fs.reach_time = max_of(0.0f, a.time);
            fs.reach_ease = a.ease;
            hours_dirty = true;
            if (a.time <= 0.0f) {
                fs.reach = fs.reach_to;
                fs.reach_task = 0;
                return 0;
            }
            fs.reach_task = new_task(TaskKind::FlameReach, f);
            return fs.reach_task;
        }
        case ActionKind::TimeUnlock: {
            time_mode = static_cast<TimeMode>(a.mode);
            if (time_mode == TimeMode::Arc) {
                time_spec.arc_lo = a.f0;
                time_spec.arc_hi = a.f1;
            } else if (time_mode == TimeMode::Loop) {
                time_spec.arc_lo = 0.0f;
                time_spec.arc_hi = 24.0f;
            }
            time_spec.astrolabe = true;
            return 0;
        }
        case ActionKind::Notebook: {
            if (a.target.kind != EntityKind::Page || a.target.index < 0) return 0;
            open_notebook(a.target.index);
            if (a.async) return 0;
            present.notebook_task = new_task(TaskKind::Notebook, a.target.index);
            return present.notebook_task;
        }
        default:
            return 0;
    }
}

// ================================================================ queries (WorldQuery)

float World::query(Func f, EntityRef a, EntityRef b, StrId name, const float* nums, std::uint8_t argc) const {
    const Chapter& c = *chapter;
    auto pos_of = [&](EntityRef e, Vec3& out) { return entity_position(e, out); };
    auto who_pos = [&](EntityRef e) {
        Vec3 p = body_->position();
        if (!is_none(e)) pos_of(e, p);
        return p;
    };
    switch (f) {
        case Func::Holding:
            if (is_none(a)) return player.held_item >= 0 ? 1.0f : 0.0f;
            return (a.kind == EntityKind::Item && player.held_item == a.index) ? 1.0f : 0.0f;
        case Func::Holds: {
            if (a.kind != EntityKind::Slot || a.index < 0) return 0.0f;
            const Index in = slots[static_cast<std::size_t>(a.index)].item;
            if (is_none(b)) return in >= 0 ? 1.0f : 0.0f;
            return (b.kind == EntityKind::Item && in == b.index) ? 1.0f : 0.0f;
        }
        case Func::At: {
            const Vec3 wp = who_pos(b);
            const std::size_t i = static_cast<std::size_t>(a.index < 0 ? 0 : a.index);
            switch (a.kind) {
                case EntityKind::Node: return distance(wp, c.nodes[i].pos) <= 0.5f ? 1.0f : 0.0f;
                case EntityKind::Spot: return distance(wp, resolve_anchor(c.spots[i].at)) <= c.spots[i].radius ? 1.0f : 0.0f;
                case EntityKind::Interactable:
                    return distance(wp, resolve_anchor(c.interactables[i].at)) <= c.interactables[i].radius ? 1.0f : 0.0f;
                case EntityKind::Slot: return distance(wp, slots[i].pos) <= c.slots[i].radius + 1.0f ? 1.0f : 0.0f;
                case EntityKind::Zone: return in_box(wp, c.zones[i].lo, c.zones[i].hi) ? 1.0f : 0.0f;
                default: {
                    Vec3 p;
                    if (!pos_of(a, p)) return 0.0f;
                    return distance(wp, p) <= 0.75f ? 1.0f : 0.0f;
                }
            }
        }
        case Func::InZone: {
            if (a.kind != EntityKind::Zone || a.index < 0) return 0.0f;
            const ZoneSpec& z = c.zones[static_cast<std::size_t>(a.index)];
            return in_box(who_pos(b), z.lo, z.hi) ? 1.0f : 0.0f;
        }
        case Func::Weight: {
            if (a.kind != EntityKind::Zone || a.index < 0) return 0.0f;
            const ZoneSpec& z = c.zones[static_cast<std::size_t>(a.index)];
            float w = 0.0f;
            if (in_box(body_->position(), z.lo, z.hi)) w += 1.0f;
            if (lokum.mode != CompanionMode::Absent && lokum.mode != CompanionMode::Pack && in_box(lokum.world_pos, z.lo, z.hi)) w += 1.0f;
            for (std::size_t i = 0; i < items.size(); ++i) {
                if ((items[i].where == ItemWhere::World || items[i].where == ItemWhere::Slot) && in_box(items[i].world.pos, z.lo, z.hi)) {
                    w += c.items[i].weight;
                }
            }
            for (std::size_t i = 0; i < actors.size(); ++i) {
                if (c.actors[i].weight > 0.0f && in_box(actors[i].pos, z.lo, z.hi)) w += c.actors[i].weight;
            }
            return w;
        }
        case Func::On: {
            if (a.kind != EntityKind::Segment || a.index < 0) return 0.0f;
            const RailSegment& s = c.segments[static_cast<std::size_t>(a.index)];
            if (is_none(b) || b.kind == EntityKind::Player) {
                // the body's own rail position when it has one, else geometry (any body)
                if (body_->rail_pos().segment >= 0) return body_->rail_pos().segment == a.index ? 1.0f : 0.0f;
                float d2 = 0.0f;
                s.path.project(body_->position(), &d2);
                return d2 <= 0.09f ? 1.0f : 0.0f;
            }
            if (b.kind == EntityKind::Companion) return lokum.pos.segment == a.index && lokum.mode != CompanionMode::Pack ? 1.0f : 0.0f;
            Vec3 p;
            if (!pos_of(b, p)) return 0.0f;
            float d2 = 0.0f;
            s.path.project(p, &d2);
            return d2 <= 0.09f ? 1.0f : 0.0f;
        }
        case Func::Dist: {
            Vec3 pa;
            if (!pos_of(a, pa)) return 0.0f;
            return distance(pa, who_pos(b));
        }
        case Func::PosX: {
            Vec3 p;
            return pos_of(a, p) ? p.x : 0.0f;
        }
        case Func::PosY: {
            Vec3 p;
            return pos_of(a, p) ? p.y : 0.0f;
        }
        case Func::State: {
            const std::string_view n = str_of(c, name);
            const std::size_t i = static_cast<std::size_t>(a.index < 0 ? 0 : a.index);
            switch (a.kind) {
                case EntityKind::Actor: {
                    const ActorState& s = actors[i];
                    if (n == "hidden") return (s.mode == ActorMode::Hidden || !s.visible) ? 1.0f : 0.0f;
                    if (n == "scripted") return s.mode == ActorMode::Scripted ? 1.0f : 0.0f;
                    return (s.state_name != no_str && str_of(c, s.state_name) == n) ? 1.0f : 0.0f;
                }
                case EntityKind::Prop: {
                    const Prop& p = c.props[i];
                    const Index pose = props[i].pose;
                    if (pose < 0 || static_cast<std::size_t>(pose) >= p.poses.size()) return 0.0f;
                    return str_of(c, p.poses[static_cast<std::size_t>(pose)].name) == n ? 1.0f : 0.0f;
                }
                case EntityKind::Item: {
                    static constexpr std::string_view words[] = {"hidden", "world", "held", "slot", "used"};
                    return words[static_cast<std::size_t>(items[i].where)] == n ? 1.0f : 0.0f;
                }
                case EntityKind::Companion: {
                    static constexpr std::string_view words[] = {"follow", "pack", "sent", "at_goal", "stay",
                                                                 "asleep", "ride", "scripted", "hint_walk", "absent"};
                    return words[static_cast<std::size_t>(lokum.mode)] == n ? 1.0f : 0.0f;
                }
                case EntityKind::Player: {
                    std::string_view m = "walk";
                    switch (player.mode) {
                        case PlayerMode::Walk: m = "walk"; break;
                        case PlayerMode::Astrolabe: m = "astrolabe"; break;
                        case PlayerMode::Interact: m = "interact"; break;
                        case PlayerMode::Hold: m = "hold"; break;
                        case PlayerMode::Kneel: m = "kneel"; break;
                        case PlayerMode::Portal: m = "portal"; break;
                        case PlayerMode::Ride: m = "ride"; break;
                        case PlayerMode::Scripted: m = "scripted"; break;
                    }
                    if (player.hold_interactable != no_index && n == "hold") return 1.0f;
                    return m == n ? 1.0f : 0.0f;
                }
                default: return 0.0f;
            }
        }
        case Func::Done:
        case Func::Times: {
            float n = 0.0f;
            switch (a.kind) {
                case EntityKind::Trigger: n = static_cast<float>(rules.trigger_fired(a.index)); break;
                case EntityKind::Interactable: n = static_cast<float>(rules.interactable_used(a.index)); break;
                case EntityKind::Script: n = rules.script_done(a.index) ? 1.0f : 0.0f; break;
                case EntityKind::Ride:
                    n = (a.index >= 0 && static_cast<std::size_t>(a.index) < ride_done.size())
                            ? static_cast<float>(ride_done[static_cast<std::size_t>(a.index)])
                            : 0.0f;
                    break;
                default: break;
            }
            return f == Func::Done ? (n > 0.0f ? 1.0f : 0.0f) : n;
        }
        case Func::HasLens: return has_lens(str_of(c, name)) ? 1.0f : 0.0f;
        case Func::Locked: return locked() ? 1.0f : 0.0f;
        case Func::LocalHour: return local_hour_of_place(place_of(a));
        case Func::HourAt: {
            if (argc < 2 || nums == nullptr) return 0.0f;
            return hour_in_window(local_hour_of_place(place_of(a)), nums[0], nums[1]) ? 1.0f : 0.0f;
        }
        case Func::InSky: {
            const std::int32_t p = place_of(a);
            if (p < 0) return 1.0f;
            return hours.results()[static_cast<std::size_t>(p)].owner == 0 ? 1.0f : 0.0f;
        }
        case Func::LitBy: {
            const std::int32_t p = place_of(a);
            if (p < 0) return 0.0f;
            const std::uint32_t owner = hours.results()[static_cast<std::size_t>(p)].owner;
            if (owner == 0) return 0.0f;
            if (b.kind == EntityKind::Puzzle) return owner == 900u + static_cast<std::uint32_t>(b.index) ? 1.0f : 0.0f;
            const std::int32_t fl = flame_of(b);
            if (fl < 0) return 0.0f;
            const std::uint32_t pool = flame_pool(fl);
            return pool != 0 && pool == owner ? 1.0f : 0.0f;
        }
        case Func::Lit: {
            const std::int32_t fl = flame_of(a);
            return (fl >= 0 && flames[static_cast<std::size_t>(fl)].lit) ? 1.0f : 0.0f;
        }
        case Func::FlameHour: {
            const std::int32_t fl = flame_of(a);
            return (fl >= 0 && flames[static_cast<std::size_t>(fl)].lit) ? flames[static_cast<std::size_t>(fl)].hour : -1.0f;
        }
        case Func::Kept: {
            const std::int32_t fl = flame_of(a);
            if (fl < 0 || !flames[static_cast<std::size_t>(fl)].lit) return 0.0f;
            return hour_is_quiet(*params_, flames[static_cast<std::size_t>(fl)].hour, hour_of(time.t)) ? 0.0f : 1.0f;
        }
        case Func::Band: {
            if (argc < 1 || nums == nullptr) return 0.0f;
            return static_cast<float>(hour_band(*params_, hour_of(nums[0])));
        }
        case Func::LensHour: {
            const LensInfo* li = catalog_->lens(str_of(c, name));
            return li != nullptr ? li->hour : 0.0f;
        }
        default: return 0.0f;
    }
}

}  // namespace st
