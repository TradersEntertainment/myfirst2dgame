// st_world_hour.cpp - the hour-light in the world (MECHANIC; CORE_DELTA 1-2): flame states and
// kindle serials, the hour field in the step (step 6), the kneel beat, kindle / meet / put out,
// Lokum lighting a wick, flame_reach. Owner: M3. The pure resolver is st_hourlight (ARCH).
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "st_catalog.h"
#include "st_curve.h"
#include "st_world.h"

namespace st {

namespace {
constexpr float kneel_strike_s = 0.3f;
constexpr float kneel_catch_s = 0.7f;
constexpr float kneel_bloom_s = 1.1f;
constexpr float kneel_end_s = 1.4f;
constexpr float wick_reach_m = 1.0f;   // Lokum's flame point within this of a prop's wick lights it
constexpr float strength_fade_s = 0.6f;
constexpr float cap_put_out_m = 1.2f;  // R10 [action]: the cap held puts out within this of the flame
}  // namespace

std::int32_t World::flame_of(EntityRef e) const { return find_flame(*chapter, e); }

bool World::flame_point_of(EntityRef e, Vec3& out) const {
    const std::int32_t f = flame_of(e);
    if (f < 0) return false;
    out = flame_point(f);
    return true;
}

std::int32_t World::held_flame() const {
    if (player.held_item < 0) return -1;
    return find_flame(*chapter, EntityRef{EntityKind::Item, player.held_item});
}

Vec3 World::flame_point(std::int32_t f) const {
    const FlameRef& fr = chapter->flames[static_cast<std::size_t>(f)];
    switch (fr.owner) {
        case FlameOwner::Lokum: {
            const HourLokumParams& lp = params_->lokum;
            const float span = lp.settled_reach - lp.walk_reach;
            const float blend = span > 1e-4f ? clamp01((flames[0].reach - lp.walk_reach) / span) : (lokum.settled ? 1.0f : 0.0f);
            return lokum_flame_point(*params_, lokum.world_pos, blend);
        }
        case FlameOwner::Prop: {
            const Xform& x = props[static_cast<std::size_t>(fr.index)].world;
            return x.pos + rotate(x.rot, flame_local[static_cast<std::size_t>(f)]);
        }
        case FlameOwner::Item:
            if (player.held_item == fr.index) return hand_flame_point(*params_, body_->position(), body_->facing());
            return items[static_cast<std::size_t>(fr.index)].world.pos;
    }
    return Vec3{};
}

std::uint32_t World::flame_pool(std::int32_t f) const {
    if (f < 0) return 0;
    const FlameState& s = flames[static_cast<std::size_t>(f)];
    if (!s.lit || s.reach <= 0.0f) return 0;
    const FlameRef& fr = chapter->flames[static_cast<std::size_t>(f)];
    switch (fr.owner) {
        case FlameOwner::Lokum: return lokum.mode == CompanionMode::Absent ? 0u : 1u;
        case FlameOwner::Prop: return 100u + static_cast<std::uint32_t>(fr.index);
        // R3.1 [action, 2026-11-27]: a hand flame counts only while Lale is grounded (in the air
        // it streams back to a bead, so what is seen is still what counts)
        case FlameOwner::Item: return (player.held_item == fr.index && body_->grounded()) ? 2u : 0u;
    }
    return 0;
}

void World::init_flames() {
    const Chapter& c = *chapter;
    const std::size_t n = c.flames.size();
    flames.assign(n, FlameState{});
    flame_local.assign(n, Vec3{});
    wick_memory.assign(n, 0);
    const float sky_h = hour_of(time.t);
    for (std::size_t f = 0; f < n; ++f) {
        const FlameRef& fr = c.flames[f];
        FlameState& s = flames[f];
        FlameInit init;
        float reach = 0.0f;
        switch (fr.owner) {
            case FlameOwner::Lokum:
                init = c.start.lokum_flame;
                reach = c.start.lokum == CompanionStart::Asleep ? params_->lokum.settled_reach : params_->lokum.walk_reach;
                break;
            case FlameOwner::Prop: {
                const Prop& p = c.props[static_cast<std::size_t>(fr.index)];
                init = p.flame.init;
                reach = p.flame.reach >= 0.0f ? p.flame.reach : params_->prop_reach;
                Vec3 local = {0.0f, 1.0f, 0.0f};
                if (p.flame.has_point) {
                    local = p.flame.point;
                } else if (p.asset >= 0) {
                    if (const AssetInfo* info = catalog_->asset(c.assets[static_cast<std::size_t>(p.asset)])) {
                        if (const AssetSocket* sk = find_socket(*info, "flame")) local = sk->xform.pos;
                        else local = {(info->bounds_lo.x + info->bounds_hi.x) * 0.5f, info->bounds_hi.y,
                                      (info->bounds_lo.z + info->bounds_hi.z) * 0.5f};
                    }
                }
                flame_local[f] = local;
                break;
            }
            case FlameOwner::Item: {
                const ItemSpec& it = c.items[static_cast<std::size_t>(fr.index)];
                init = it.flame.init;
                reach = it.flame.reach >= 0.0f ? it.flame.reach : params_->hand_reach;
                if (player.held_item != fr.index) init.from = KindleFrom::Out;  // R1.5: only in her hand
                break;
            }
        }
        s.base_reach = reach;
        s.reach = reach;
        s.reach_from = reach;
        s.reach_to = reach;
        s.reach_t = 10.0f;
        switch (init.from) {
            case KindleFrom::Out: s.lit = false; break;
            case KindleFrom::Sky: s.lit = true; s.hour = sky_h; break;
            case KindleFrom::Lens: {
                const LensInfo* li = catalog_->lens(str_of(c, init.lens));
                s.lit = li != nullptr;
                s.hour = li != nullptr ? hour_of(li->hour) : 0.0f;
                break;
            }
            case KindleFrom::Hour: s.lit = true; s.hour = hour_of(init.hour); break;
            case KindleFrom::Flame: {
                const std::int32_t src = find_flame(c, init.flame);
                if (src >= 0 && static_cast<std::size_t>(src) < f && flames[static_cast<std::size_t>(src)].lit) {
                    s.lit = true;
                    s.hour = flames[static_cast<std::size_t>(src)].hour;
                }
                break;
            }
        }
        s.serial = 0;
        s.strength = (s.lit && !hour_is_quiet(*params_, s.hour, sky_h)) ? 1.0f : 0.0f;
    }
    write_flame_vars();
}

void World::write_flame_vars() {
    const Chapter& c = *chapter;
    for (std::size_t f = 0; f < c.flames.size(); ++f) {
        const FlameRef& fr = c.flames[f];
        const FlameState& s = flames[f];
        if (fr.lit_var != no_var) rules.set_output(fr.lit_var, s.lit ? 1.0f : 0.0f);
        if (fr.hour_var != no_var) rules.set_output(fr.hour_var, s.lit ? s.hour : -1.0f);
    }
}

void World::play_flame_sound(std::string_view sound, Vec3 pos, float pitch) {
    audio.one_shot(sound, true, pos, 1.0f, pitch);
}

bool World::catch_allowed(std::int32_t f, float kindle_hour) const {
    const FlameRef& fr = chapter->flames[static_cast<std::size_t>(f)];
    if (fr.owner != FlameOwner::Prop) return true;
    const FlameSpec& spec = chapter->props[static_cast<std::size_t>(fr.index)].flame;
    if (spec.catch_if == no_expr) return true;
    float scratch[static_cast<std::size_t>(Builtin::Count)];
    for (std::size_t k = 0; k < static_cast<std::size_t>(Builtin::Count); ++k) scratch[k] = builtins[k];
    scratch[static_cast<std::size_t>(Builtin::KindleHour)] = hour_of(kindle_hour);
    EvalContext ctx = eval_ctx();
    ctx.builtins = scratch;
    return truthy(eval_chapter_expr(*chapter, spec.catch_if, ctx, 1.0f));
}

void World::kindle_flame(std::int32_t f, float hour, bool bloom) {
    const Chapter& c = *chapter;
    FlameState& s = flames[static_cast<std::size_t>(f)];
    s.lit = true;
    s.hour = hour_of(hour);
    // R1.4 / R2.2: the kindled (or taking) flame becomes the youngest in play on this step.
    // A monotonic kindle counter: 1, 2, 3 ... (the flames lit at load carry serial 0). It is not
    // saved; restore_snapshot continues it after the largest restored serial, so a flame kindled
    // after a reload is always younger than every restored one (review: R2.2 after a reload).
    s.serial = next_serial_++;
    if (bloom) s.bloom_t = 0.0f;
    hours_dirty = true;
    const FlameRef& fr = c.flames[static_cast<std::size_t>(f)];
    const Vec3 p = flame_point(f);
    switch (fr.owner) {
        case FlameOwner::Lokum: play_flame_sound(params_->sounds.catch_wick, p, 1.0f); break;
        case FlameOwner::Item: play_flame_sound(params_->sounds.taper_catch, p, 1.0f); break;
        case FlameOwner::Prop: {
            play_flame_sound(params_->sounds.lamp_catch, p, 1.0f);
            const FlameSpec& spec = c.props[static_cast<std::size_t>(fr.index)].flame;
            if (spec.on_lit != no_list) rules.start_list(spec.on_lit, EntityRef{EntityKind::Prop, fr.index});
            // a lamp's pool grows from the flame (MECHANIC 2.2): the hour visibly spreads
            if (s.reach > 0.0f && s.reach_task == 0) {
                s.reach_from = 0.0f;
                s.reach_to = s.reach_time > 0.0f ? s.reach_to : s.reach;
                s.reach_t = 0.0f;
                s.reach_time = params_->lokum.bloom_s;
                s.reach_ease = Ease::OutCubic;
                s.reach = 0.0f;
            }
            break;
        }
    }
    write_flame_vars();
}

bool World::snuff_flame(std::int32_t f, bool by_script) {
    const Chapter& c = *chapter;
    FlameState& s = flames[static_cast<std::size_t>(f)];
    if (!s.lit) return false;
    const FlameRef& fr = c.flames[static_cast<std::size_t>(f)];
    const Vec3 p = flame_point(f);
    if (fr.owner == FlameOwner::Prop && !by_script) {
        const FlameSpec& spec = c.props[static_cast<std::size_t>(fr.index)].flame;
        bool refuse = spec.snuff == SnuffMode::Never;
        if (spec.fixed) refuse = spec.snuff_if == no_expr || !truthy(eval(spec.snuff_if, 0.0f));  // R1.6
        if (refuse) {
            play_flame_sound(params_->sounds.refusal, p, 1.0f);
            return false;
        }
    }
    s.lit = false;
    s.bloom_t = -1.0f;
    if (fr.owner == FlameOwner::Prop) {
        const FlameSpec& spec = c.props[static_cast<std::size_t>(fr.index)].flame;
        if (spec.fixed) s.snuffed_once = true;
        if (spec.on_snuffed != no_list) rules.start_list(spec.on_snuffed, EntityRef{EntityKind::Prop, fr.index});
    }
    play_flame_sound(params_->sounds.snuff, p, 1.0f);
    hours_dirty = true;
    write_flame_vars();
    return true;
}

bool World::kindle_action(std::int32_t f, float hour) {
    const FlameRef& fr = chapter->flames[static_cast<std::size_t>(f)];
    if (fr.owner == FlameOwner::Item && player.held_item != fr.index) return false;  // R1.5
    if (fr.owner == FlameOwner::Prop) {
        const FlameSpec& spec = chapter->props[static_cast<std::size_t>(fr.index)].flame;
        if (spec.fixed && flames[static_cast<std::size_t>(f)].lit) return false;  // R1.6: never takes
        if (!catch_allowed(f, hour)) {
            if (spec.on_refused != no_list) rules.start_list(spec.on_refused, EntityRef{EntityKind::Prop, fr.index});
            play_flame_sound(params_->sounds.refusal, flame_point(f), 1.0f);
            return false;
        }
    }
    kindle_flame(f, hour, true);
    return true;
}

// R2: when two flames meet the younger gives. a is the flame Lale acts with (or the prop Lokum
// reaches); b the other. One unlit -> it takes; both lit -> the larger serial gives (equal
// serials: b gives); a fixed flame never takes; a refusing catch_if -> do_refused.
bool World::meet_flames(std::int32_t a, std::int32_t b) {
    if (a < 0 || b < 0 || a == b) return false;
    FlameState& fa = flames[static_cast<std::size_t>(a)];
    FlameState& fb = flames[static_cast<std::size_t>(b)];
    if (!fa.lit && !fb.lit) return false;  // two cold wicks: nothing (F7)
    std::int32_t giver = b;
    std::int32_t taker = a;
    if (fa.lit && !fb.lit) {
        giver = a;
        taker = b;
    } else if (fa.lit && fb.lit && fa.serial > fb.serial) {
        giver = a;
        taker = b;
    }
    const FlameRef& tr = chapter->flames[static_cast<std::size_t>(taker)];
    if (tr.owner == FlameOwner::Prop) {
        const FlameSpec& spec = chapter->props[static_cast<std::size_t>(tr.index)].flame;
        // R2.2: a fixed flame never takes (an unlit fixed flame, not yet lit by its data, takes like any wick)
        if (spec.fixed && flames[static_cast<std::size_t>(taker)].lit) return false;
    }
    const float h = flames[static_cast<std::size_t>(giver)].hour;
    if (!catch_allowed(taker, h)) {
        if (tr.owner == FlameOwner::Prop) {
            const FlameSpec& spec = chapter->props[static_cast<std::size_t>(tr.index)].flame;
            if (spec.on_refused != no_list) rules.start_list(spec.on_refused, EntityRef{EntityKind::Prop, tr.index});
        }
        play_flame_sound(params_->sounds.refusal, flame_point(taker), 1.0f);  // the wick spits, a wooden tock
        return false;
    }
    flames[static_cast<std::size_t>(giver)].bloom_t = 0.0f;  // the giving flame blooms first
    kindle_flame(taker, h, false);
    return true;
}

void World::start_kneel(bool lens, std::int32_t lens_index) {
    kneel = KneelState{};
    kneel.active = true;
    kneel.lens = lens;
    kneel.lens_index = lens_index;
    kneel.hour = hour_of(time.t);
    if (lens && lens_index >= 0 && static_cast<std::size_t>(lens_index) < owned_lenses.size()) {
        if (const LensInfo* li = catalog_->lens(owned_lenses[static_cast<std::size_t>(lens_index)])) kneel.hour = hour_of(li->hour);
    }
    player.mode = PlayerMode::Kneel;
    player.mode_time = 0.0f;
    if (lale_rig_ >= 0) lale_puppet_.play(lens ? "kneel_kindle_lens" : "kneel_kindle_match", 0.2f, 1.0f);
    audio.one_shot(params_->sounds.knee, true, body_->position(), 1.0f, 1.0f);
}

void World::step_kneel(float dt) {
    if (!kneel.active) return;
    const float t0 = kneel.t;
    kneel.t += dt;
    const float t1 = kneel.t;
    auto crossed = [&](float mark) { return t0 < mark && t1 >= mark; };
    const Vec3 p = flame_point(0);
    if (crossed(kneel_strike_s)) {
        std::string_view snd = params_->sounds.match;
        if (kneel.lens && kneel.lens_index >= 0) {
            if (const LensInfo* li = catalog_->lens(owned_lenses[static_cast<std::size_t>(kneel.lens_index)])) snd = li->note;
        }
        audio.one_shot(snd, true, p, 1.0f, 1.0f);
    }
    if (crossed(kneel_catch_s) && !kneel.applied) {
        kneel.applied = true;
        kindle_flame(0, kneel.hour, false);  // R1.3 (a) a match: the sky hour; (c) a lens: its hour
    }
    if (crossed(kneel_bloom_s)) {
        flames[0].bloom_t = 0.0f;
        const std::int32_t band = hour_band(*params_, kneel.hour);
        audio.one_shot(params_->sounds.shimmer, true, p, 1.0f, 1.0f + 0.06f * static_cast<float>(band));
    }
    if (t1 >= kneel_end_s) {
        kneel.active = false;
        // only the kneel hands control back: a ride or a scripted walk started by the kindling
        // (a trigger on the kneel's kindle) keeps its own mode (review: the frozen-ride soft-lock)
        if (player.mode == PlayerMode::Kneel) {
            player.mode = PlayerMode::Walk;
            player.mode_time = 0.0f;
        }
        time.raised = false;
    }
}

void World::fire_tap() {
    const std::int32_t hf = held_flame();
    const bool standing = body_->grounded() && length(body_->velocity()) < 0.5f;  // A13
    if (!standing) return;
    if (fire_focus_.kind == FocusKind::Kindle) {
        const VarId mv = find_var(*chapter, "lale.matches");
        const bool matches = mv != no_var && truthy(rules.get(mv));
        if (player.mode == PlayerMode::Astrolabe) {
            // the chosen light (R10): Gok = a match at the sky's hour, or an owned lens
            if (rim.selected >= 0) start_kneel(true, rim.selected);
            else if (matches) start_kneel(false, -1);
            return;
        }
        if (hf >= 0 && (flames[static_cast<std::size_t>(hf)].lit || flames[0].lit)) {
            meet_flames(hf, 0);  // R2 at Lokum
            if (lale_rig_ >= 0) lale_puppet_.play_upper("light_taper", "", 0.15f, 1.0f);
            return;
        }
        if (matches) start_kneel(false, -1);  // lowered: a match (R1.3 a)
        return;
    }
    if (fire_focus_.kind == FocusKind::Meet && hf >= 0) {
        meet_flames(hf, static_cast<std::int32_t>(fire_focus_.index));
        if (lale_rig_ >= 0) lale_puppet_.play_upper("reach_up_lamp", "", 0.15f, 1.0f);
    }
}

void World::fire_hold(bool by_cap) {
    const bool standing = body_->grounded() && length(body_->velocity()) < 0.5f;
    if (!standing || player.mode == PlayerMode::Astrolabe) return;
    const std::int32_t hf = held_flame();
    std::int32_t target = -1;
    if (fire_focus_.kind == FocusKind::Kindle && flames[0].lit) target = 0;
    else if ((fire_focus_.kind == FocusKind::Meet || fire_focus_.kind == FocusKind::PutOut) &&
             flames[static_cast<std::size_t>(fire_focus_.index)].lit) {
        target = static_cast<std::int32_t>(fire_focus_.index);
    }
    // the cap puts out a lamp or Lokum only standing within 1.2 m of its flame (R10, ACTION 2.2);
    // a lit flame in focus but out of that range: nothing happens (the taper is pinched only
    // "with nothing in focus" - review: the cap at 1.3 m from Lokum pinched the taper instead)
    if (by_cap && target >= 0) {
        bool out_of_range = false;
        if (fire_focus_.kind != FocusKind::Kindle && fire_focus_.dist > cap_put_out_m) out_of_range = true;
        if (target == 0 && distance(lokum.world_pos, body_->position()) > cap_put_out_m && lokum.mode != CompanionMode::Pack) {
            out_of_range = true;
        }
        if (out_of_range) return;
    }
    if (target >= 0) {
        if (snuff_flame(target, false) && lale_rig_ >= 0) lale_puppet_.play_upper("blow_lantern", "", 0.15f, 1.0f);
        return;
    }
    if (hf >= 0 && flames[static_cast<std::size_t>(hf)].lit) {
        snuff_flame(hf, false);  // nothing in focus: pinch the taper or the pole's wick
        if (lale_rig_ >= 0) lale_puppet_.play_upper("pinch_taper", "", 0.15f, 1.0f);
    }
}

// K3 [action, 2026-11-27]: the cap tapped pinches the hand flame when no lit flame is in focus
// (the taper rule of ACTION 2.2). The pole's unconditional cap belongs to M3b (no pole item yet).
void World::cap_tap() {
    const bool standing = body_->grounded() && length(body_->velocity()) < 0.5f;
    if (!standing) return;
    const std::int32_t hf = held_flame();
    if (hf < 0 || !flames[static_cast<std::size_t>(hf)].lit) return;
    const bool lit_in_focus =
        (fire_focus_.kind == FocusKind::Kindle && flames[0].lit) ||
        ((fire_focus_.kind == FocusKind::Meet || fire_focus_.kind == FocusKind::PutOut) &&
         flames[static_cast<std::size_t>(fire_focus_.index)].lit);
    if (lit_in_focus) return;
    snuff_flame(hf, false);
    if (lale_rig_ >= 0) lale_puppet_.play_upper("pinch_taper", "", 0.15f, 1.0f);
}

// Lokum lights a wick himself when he is settled at it ("light_by": "lokum"; repeatable: it
// happens again whenever he is there with a different hour). R2 applies.
void World::lokum_wicks() {
    if (lokum.mode == CompanionMode::Absent || !lokum.settled || lokum.mode == CompanionMode::Asleep) return;
    const Chapter& c = *chapter;
    const Vec3 lp = flame_point(0);
    for (std::size_t f = 1; f < c.flames.size(); ++f) {
        const FlameRef& fr = c.flames[f];
        if (fr.owner != FlameOwner::Prop) continue;
        const FlameSpec& spec = c.props[static_cast<std::size_t>(fr.index)].flame;
        if (!spec.light_by_lokum) continue;
        if (distance(lp, flame_point(static_cast<std::int32_t>(f))) > wick_reach_m) continue;
        const FlameState& a = flames[0];
        const FlameState& b = flames[f];
        if (!a.lit && !b.lit) continue;
        const std::uint64_t key = (a.serial * 1000003u) ^ (b.serial + (a.lit ? 7u : 0u) + (b.lit ? 13u : 0u));
        if (wick_memory[f] == key) continue;
        if (a.lit && b.lit && hour_distance(a.hour, b.hour) < 1.0f / 60.0f) {
            wick_memory[f] = key;
            continue;
        }
        meet_flames(static_cast<std::int32_t>(f), 0);
        const FlameState& a2 = flames[0];
        const FlameState& b2 = flames[f];
        wick_memory[f] = (a2.serial * 1000003u) ^ (b2.serial + (a2.lit ? 7u : 0u) + (b2.lit ? 13u : 0u));
    }
}

void World::flame_reach_anim(float dt) {
    for (std::size_t f = 1; f < flames.size(); ++f) {
        FlameState& s = flames[f];
        if (s.reach_time <= 0.0f) continue;
        s.reach_t += dt;
        const float k = clamp01(s.reach_t / s.reach_time);
        s.reach = lerp(s.reach_from, s.reach_to, ease(s.reach_ease, k));
        if (k >= 1.0f) {
            s.reach = s.reach_to;
            s.reach_time = 0.0f;
            finish_task(s.reach_task);
            s.reach_task = 0;
            hours_dirty = true;
        }
    }
}

// ---------------------------------------------------------------- step 6: the hour field

void World::step_hour_field(float dt) {
    const Chapter& c = *chapter;
    const float sky_h = hour_of(time.t);
    flame_reach_anim(dt);
    for (std::size_t f = 0; f < flames.size(); ++f) {
        FlameState& s = flames[f];
        const float target = (s.lit && !hour_is_quiet(*params_, s.hour, sky_h)) ? 1.0f : 0.0f;
        s.strength = dt > 0.0f ? move_toward(s.strength, target, dt / strength_fade_s) : target;
        if (s.bloom_t >= 0.0f) {
            s.bloom_t += dt;
            if (s.bloom_t > 2.0f) s.bloom_t = -1.0f;
        }
    }
    const bool grounded_now = body_->grounded();
    if (grounded_now != hand_grounded_) {
        hand_grounded_ = grounded_now;  // R3.1 [action]: the hand pool switches on the step she lands / leaves
        if (held_flame() >= 0) hours_dirty = true;
    }
    if (hours_dirty || step_index % 4u == 0u) {
        hours.clear_sources();
        const std::int32_t room_count = static_cast<std::int32_t>(rooms.size());
        // 1: Lokum (unless on a hint walk: reach 0, R3.3)
        if (flame_pool(0) != 0) {
            HourSource s;
            s.id = 1;
            s.kind = HourSourceKind::Lantern;
            s.point = flame_point(0);
            s.reach = flames[0].reach;
            s.hour = flames[0].hour;
            s.room = hour_room_of(rooms.data(), room_count, lokum.world_pos);
            hours.add_source(s);
        }
        // 2: the flame in Lale's hand (her body never blocks it, R4.2)
        const std::int32_t hf = held_flame();
        if (hf >= 0 && flame_pool(hf) != 0) {
            HourSource s;
            s.id = 2;
            s.kind = HourSourceKind::Hand;
            s.point = flame_point(hf);
            s.reach = flames[static_cast<std::size_t>(hf)].reach;
            s.hour = flames[static_cast<std::size_t>(hf)].hour;
            s.room = hour_room_of(rooms.data(), room_count, body_->position());
            s.shade_exempt = true;
            hours.add_source(s);
        }
        // 100 + prop: lit flame props, authored order
        for (std::size_t f = 1; f < c.flames.size(); ++f) {
            if (c.flames[f].owner != FlameOwner::Prop) continue;
            const std::uint32_t pool = flame_pool(static_cast<std::int32_t>(f));
            if (pool == 0) continue;
            HourSource s;
            s.id = pool;
            s.kind = HourSourceKind::Prop;
            s.point = flame_point(static_cast<std::int32_t>(f));
            s.reach = flames[f].reach;
            s.hour = flames[f].hour;
            s.room = hour_room_of(rooms.data(), room_count, s.point);
            hours.add_source(s);
        }
        // 900 + puzzle: beams with an hour (the previous step's beam, CORE_ARCHITECTURE 3)
        puzzles.add_hour_sources(hours, rooms);
        hours.resolve(*params_, sky_h, lale_shade_box(body_->position()));
        hours_dirty = false;
    }
    write_flame_vars();
    const float dwell = params_->actor_dwell_s;
    for (std::size_t i = 0; i < place_dwell.size(); ++i) {
        const std::int32_t p = static_cast<std::int32_t>(i);
        if (dt > 0.0f) hour_dwell_step(place_dwell[i], local_hour_of_place(p), hours.results()[i].owner, dt, dwell);
    }
}

}  // namespace st
