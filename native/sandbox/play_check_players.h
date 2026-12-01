// play_check_players.h - the reactive players of the balance pass's play check (native/sandbox/st_play_check.cpp, 2026-12-01),
// moved here by the integration (engineer B, 2026-12-01) so that the same competent player also plays a keeper's fight in
// the feel lab's real loop (native/demo/test_play.cpp's combat lab records). Unchanged in behaviour: every function that
// read the fight sandbox is a template over the game it reads (`G`: stsandbox::CombatSandbox, or the lab test's adapter
// over stdemo::FeelLab), which must give body(), tuning(), collision(), her(), world(), data(), mods(), strike(),
// feedback() and steps() as the sandbox does; Keys are the sandbox's keys (SandboxKeys) field for field.
//
// Include the core's headers first (st_combat.h, st_boss.h, st_foes.h, st_rng.h, st_body.h, st_strike.h): the sandbox
// builds with the core's folder on its include path, the lab with the source root's; this header names them by their
// own names and leaves the path to the includer.
// Native only: a tool of the balance pass and a test player (not core, never in Unreal).
#pragma once

#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

namespace stplayers {

// One step's keys (stsandbox::SandboxKeys field for field).
struct Keys {
    float move = 0.0f;
    bool up = false;
    bool down = false;
    bool jump_pressed = false;
    bool jump_held = false;
    bool strike_pressed = false;
    bool dash_pressed = false;
    bool focus_held = false;
    bool wave_pressed = false;
    bool lokum_pressed = false;
    bool cap_pressed = false;
    bool cap_held = false;
};

constexpr int see_ahead = 132;      // steps of the keeper and its projectiles read ahead (a focus is 102)
constexpr int plan_ahead = 72;      // steps a dodge plan is tried ahead in her body
constexpr int dodge_within = 40;    // a blow this near (steps) is dodged now when it cannot be parried
constexpr int parry_within = 40;    // a parryable blow this near (steps) is waited for and met

struct Frame {
    st::KeeperStage stage = st::KeeperStage::Waiting;
    std::int32_t attack = -1;
    std::int32_t beat = 0;
    std::int32_t box_count = 0;
    std::array<st::AttackBox, st::combat_max_attack_boxes> boxes = {};
    std::int32_t hurt_count = 0;
    std::array<st::Box2, st::combat_max_hurt_boxes> hurt = {};
    st::Vec2 feet;
};

struct ProjSeen {
    st::ProjectileKind kind = st::ProjectileKind::Ember;
    bool reflectable = false;
    std::vector<st::Box2> box;      // [t], t = 1 .. see_ahead
    std::vector<std::uint8_t> on;   // active and foe's
};

struct Stats {
    std::int32_t parries = 0;
    std::int32_t parry_tries = 0;
    std::int32_t hurt = 0;
    std::int32_t flames_lost = 0;
    std::int32_t light_outs = 0;
    std::int32_t dashes = 0;
    std::int32_t jumps = 0;
    std::int32_t reflects = 0;
    std::int32_t waves = 0;
    std::int32_t heals = 0;
    std::int32_t kneels = 0;
    double dmg_strike = 0.0;
    double dmg_wave = 0.0;
    double dmg_reflect = 0.0;
    double dmg_other = 0.0;
    double dmg_kneel = 0.0;
};

struct Options {
    std::string keeper = "golge_bekcisi";
    std::string player = "competent";
    std::int32_t seed = 1;
    std::int32_t staff = 1;
    std::int32_t vessel = 1;
    std::int32_t shell = 1;
    std::vector<std::string> charms;
    float sigma = 2.0f;
    bool steady = true;           // the steady style (default) punishes only recoveries, idle and kneels; --greedy any safe window
    std::int32_t react_lo = 16;   // steps before a new attack is read (a human's reaction to a tell)
    std::int32_t react_hi = 28;
    std::int32_t max_steps = 36000;
    std::string data_dir;
    std::string out;
    bool log = false;
};

struct Mind {
    st::Rng rng;
    // the parry under way: the blow (attack x 64 + beat, owner) it is meant for, the press step chosen
    std::int32_t parry_key = -1;
    std::int32_t parry_age = 2;         // the age her strike is aimed to have when this blow reaches her (with the error)
    bool parry_done = false;            // pressed for this blow
    // a dodge plan being followed
    std::vector<Keys> plan;
    std::size_t plan_at = 0;
    // a jump attack (a floating keeper): steps into it
    std::int32_t air_attack = 0;
    std::int32_t focus_hold = 0;
    std::int32_t last_kneel_seen = 0;
    std::int32_t jump_hold = 0;
    // reading the keeper: the step its attack under way began, and the reaction time drawn for it
    std::int32_t attack_began = -1;
    std::int32_t react = 0;
};

inline float gauss(st::Rng& r) {
    const float u1 = st::max_of(1.0e-6f, r.next_float());
    const float u2 = r.next_float();
    return std::sqrt(-2.0f * std::log(u1)) * std::cos(6.2831853f * u2);
}

template <class G>
bool can_strike(const G& sb) {
    return sb.her().act == st::HerAct::Free && sb.strike().phase == st::StrikePhase::Idle;
}

template <class G>
const st::KeeperDef* keeper_def(const G& sb) {
    const st::KeeperState& k = sb.world().keeper;
    if (k.def < 0 || static_cast<std::size_t>(k.def) >= sb.data().keepers.size()) return nullptr;
    return &sb.data().keepers[static_cast<std::size_t>(k.def)];
}

// The keeper ahead (her standing where she is) and the projectiles ahead, the keeper's new volleys included.
template <class G>
void see(const G& sb, bool know_current, std::vector<Frame>& kf, std::vector<ProjSeen>& ps) {
    kf.assign(see_ahead + 1, Frame{});
    ps.clear();
    const st::Box2 hb = st::her_hurt_box(sb.body(), sb.tuning());
    const st::Vec2 her_centre = st::box_centre(hb);
    const st::TerrainView terrain = st::terrain_of(sb.collision(), sb.tuning());
    const st::ProjectileTunings& pt = sb.data().projectiles;
    auto follow = [&](st::Projectile q, std::int32_t from) {
        ProjSeen s;
        s.kind = q.kind;
        s.reflectable = pt.kinds[static_cast<std::size_t>(q.kind)].reflectable;
        s.box.assign(see_ahead + 1, st::Box2{});
        s.on.assign(see_ahead + 1, 0u);
        for (std::int32_t t = from; t <= see_ahead; ++t) {
            st::step_projectile(q, pt, terrain, her_centre);
            if (!q.live) break;
            s.box[static_cast<std::size_t>(t)] = st::projectile_box(q);
            s.on[static_cast<std::size_t>(t)] = st::projectile_active(q) ? 1u : 0u;
        }
        ps.push_back(s);
    };
    for (const st::Projectile& p : sb.world().projectiles) {
        if (!p.live || p.faction != st::Faction::Foe) continue;
        follow(p, 1);
    }
    const st::KeeperDef* d = keeper_def(sb);
    if (d == nullptr) return;
    st::KeeperState k = sb.world().keeper;
    st::KeeperStepIn in;
    in.her_feet = sb.body().pos;
    in.her_vel = st::Vec2{};
    in.her_height = sb.tuning().p.box_height;
    in.her_grounded = st::body_grounded(sb.body());
    in.her_facing = sb.body().facing;
    in.her_light_out = sb.her().act == st::HerAct::LightOut;
    in.terrain = terrain;
    in.arena = &sb.world().layout.arena;
    in.projectiles = &pt;
    // what a player knows: the attack under way once she has read its tell (know_current), never one not begun yet
    bool known = k.stage != st::KeeperStage::Attacking || know_current;
    for (std::int32_t t = 1; t <= see_ahead; ++t) {
        st::KeeperStepOut o;
        st::CombatEvents ev;
        in.step = sb.body().step + static_cast<std::uint32_t>(t);
        st::step_keeper(k, *d, sb.data().keeper_framework, in, o, ev);
        if (k.stage == st::KeeperStage::Attacking && k.stage_steps == 1) known = false;   // a new attack: not read yet
        Frame& f = kf[static_cast<std::size_t>(t)];
        f.stage = k.stage;
        f.attack = k.attack;
        f.beat = k.beat;
        f.box_count = known ? o.box_count : 0;
        f.boxes = o.boxes;
        f.hurt_count = st::keeper_hurt_boxes(k, *d, f.hurt);
        f.feet = k.feet;
        for (std::int32_t s = 0; s < o.spawn_count && known; ++s) {
            st::Projectile q;
            st::projectile_init(q, o.spawns[static_cast<std::size_t>(s)], pt);
            ProjSeen sn;
            sn.kind = q.kind;
            sn.reflectable = pt.kinds[static_cast<std::size_t>(q.kind)].reflectable;
            sn.box.assign(see_ahead + 1, st::Box2{});
            sn.on.assign(see_ahead + 1, 0u);
            for (std::int32_t u = t; u <= see_ahead; ++u) {
                st::step_projectile(q, pt, terrain, her_centre);   // placed and moved on the same world step
                if (!q.live) break;
                sn.box[static_cast<std::size_t>(u)] = st::projectile_box(q);
                sn.on[static_cast<std::size_t>(u)] = st::projectile_active(q) ? 1u : 0u;
            }
            ps.push_back(sn);
        }
    }
}

// Her body ahead under a plan of keys (the dash is the body's own: REWORK 15.6): her hurt box per step.
template <class G>
void body_ahead(const G& sb, const std::vector<Keys>& keys, std::vector<st::Box2>& out) {
    out.assign(keys.size() + 1, st::Box2{});
    st::BodyMotion b = sb.body();
    const st::BodyTuning& bt = sb.tuning();
    const st::Collision& col = sb.collision();
    const bool may_dash = st::combat_dash_allowed(sb.her());
    const bool locked = sb.her().act == st::HerAct::Hurt || sb.her().act == st::HerAct::Wave || sb.her().act == st::HerAct::Focus;
    for (std::size_t t = 1; t < keys.size(); ++t) {
        const Keys& k = keys[t];
        st::BodyInput bin;
        bin.move = locked && static_cast<std::int32_t>(t) <= sb.her().lock_left ? 0.0f : k.move;
        bin.jump_pressed = k.jump_pressed;
        bin.jump_held = k.jump_held || k.jump_pressed;
        bin.dash_pressed = k.dash_pressed && may_dash && t == 1;
        st::BodyEvents ev;
        st::step_body(b, bin, bt, col, ev);
        out[t] = st::her_hurt_box(b, bt);
    }
}

// The first step (1 ..) a plan is hit, 0 none. Blows from the keeper (all of them: a plan does not parry) and active
// foe projectiles; her invulnerable steps are spent first.
template <class G>
std::int32_t first_hit(const G& sb, const std::vector<Frame>& kf, const std::vector<ProjSeen>& ps,
                       const std::vector<st::Box2>& her, std::int32_t until) {
    const std::int32_t inv = sb.her().invulnerable_left;
    const std::int32_t n = st::min_of(until, static_cast<std::int32_t>(her.size()) - 1);
    for (std::int32_t t = 1; t <= n; ++t) {
        if (t <= inv) continue;
        const st::Box2& hb = her[static_cast<std::size_t>(t)];
        const Frame& f = kf[static_cast<std::size_t>(st::min_of(t, see_ahead))];
        for (std::int32_t b = 0; b < f.box_count; ++b) {
            if (st::boxes_overlap(f.boxes[static_cast<std::size_t>(b)].box, hb)) return t;
        }
        for (const ProjSeen& p : ps) {
            if (t < static_cast<std::int32_t>(p.on.size()) && p.on[static_cast<std::size_t>(t)] != 0u &&
                st::boxes_overlap(p.box[static_cast<std::size_t>(t)], hb)) {
                return t;
            }
        }
    }
    return 0;
}

inline std::vector<Keys> make_plan(float move, bool jump, bool dash, std::int32_t len, std::int32_t jump_len = 40) {
    std::vector<Keys> v(static_cast<std::size_t>(len) + 1);
    for (std::int32_t t = 1; t <= len; ++t) {
        Keys& k = v[static_cast<std::size_t>(t)];
        k.move = move;
        if (jump && t == 1) k.jump_pressed = true;
        if (jump && t <= jump_len) k.jump_held = true;
        if (dash && t == 1) k.dash_pressed = true;
    }
    return v;
}

template <class G>
float keeper_x(const G& sb) { return sb.world().keeper.feet.x; }

// The strike box of `move` if pressed now (her position and a facing), for the parry's check.
template <class G>
st::Box2 strike_box_now(const G& sb, st::StrikeMove move, std::int32_t facing, st::Vec2 feet) {
    const st::MoveTuning t = st::move_with_mods(st::move_tuning(sb.data().moves, move), sb.mods());
    return st::facing_box_world(t.box, feet, facing);
}

template <class G>
Keys naive_keys(const G& sb, bool mash) {
    Keys k;
    const st::BodyMotion& b = sb.body();
    const st::KeeperState& kp = sb.world().keeper;
    if (sb.her().act == st::HerAct::LightOut) return k;
    if (kp.stage == st::KeeperStage::Waiting) {
        k.move = 1.0f;
        return k;
    }
    const float dx = kp.feet.x - b.pos.x;
    const std::int32_t to_k = dx >= 0.0f ? 1 : -1;
    if (std::fabs(dx) > 1.6f) {
        k.move = static_cast<float>(to_k);
    } else if (b.facing != to_k) {
        k.move = static_cast<float>(to_k);
    }
    // the keeper above her reach (a floating keeper): the up-slash
    bool above = false;
    if (const st::KeeperDef* d = keeper_def(sb)) {
        std::array<st::Box2, st::combat_max_hurt_boxes> hurt = {};
        const std::int32_t n = st::keeper_hurt_boxes(kp, *d, hurt);
        const st::Box2 fwd = strike_box_now(sb, st::StrikeMove::Combo1, to_k, b.pos);
        bool reach = false;
        for (std::int32_t i = 0; i < n; ++i) reach = reach || st::boxes_overlap(fwd, hurt[static_cast<std::size_t>(i)]);
        above = n > 0 && !reach && kp.lift > 0.5f;
    }
    if (above) k.up = true;
    if (std::fabs(dx) < 2.4f && (mash || can_strike(sb))) k.strike_pressed = true;
    return k;
}

struct Competent {
    Options o;
    Mind m;
    Stats* st = nullptr;
    std::vector<Frame> kf;
    std::vector<ProjSeen> ps;

    // the keeper's blow that first reaches her standing here: step, box index, parryable; 0 none
    template <class G>
    std::int32_t blow_contact(const G& sb, std::int32_t& out_box, std::int32_t until) const {
        const st::Box2 hb = st::her_hurt_box(sb.body(), sb.tuning());
        for (std::int32_t t = 1; t <= st::min_of(until, see_ahead); ++t) {
            const Frame& f = kf[static_cast<std::size_t>(t)];
            for (std::int32_t b = 0; b < f.box_count; ++b) {
                if (st::boxes_overlap(f.boxes[static_cast<std::size_t>(b)].box, hb)) {
                    out_box = b;
                    return t;
                }
            }
        }
        return 0;
    }

    template <class G>
    std::int32_t proj_contact(const G& sb, std::int32_t until, std::int32_t& which) const {
        const st::Box2 hb = st::her_hurt_box(sb.body(), sb.tuning());
        std::int32_t best = 0;
        for (std::size_t i = 0; i < ps.size(); ++i) {
            const ProjSeen& p = ps[i];
            for (std::int32_t t = 1; t <= st::min_of(until, see_ahead); ++t) {
                if (p.on[static_cast<std::size_t>(t)] != 0u && st::boxes_overlap(p.box[static_cast<std::size_t>(t)], hb)) {
                    if (best == 0 || t < best) {
                        best = t;
                        which = static_cast<std::int32_t>(i);
                    }
                    break;
                }
            }
        }
        return best;
    }

    // Can she send projectile i back by pressing now (her box out on steps startup+1 .. startup+active)?
    template <class G>
    bool reflect_now(const G& sb, std::int32_t i, bool& up, std::int32_t& face) const {
        const ProjSeen& p = ps[static_cast<std::size_t>(i)];
        const st::BodyMotion& b = sb.body();
        const bool air = !st::body_grounded(b);
        const st::StrikeMove fwd = air ? st::StrikeMove::AirSlash : st::StrikeMove::Combo1;
        const st::MoveTuning mt = st::move_with_mods(st::move_tuning(sb.data().moves, fwd), sb.mods());
        const st::Box2 hb = st::her_hurt_box(b, sb.tuning());
        for (std::int32_t t = mt.startup + 1; t <= mt.startup + mt.active && t <= see_ahead; ++t) {
            if (p.on[static_cast<std::size_t>(t)] == 0u) continue;
            const st::Box2 q = p.box[static_cast<std::size_t>(t)];
            // it must not reach her body first
            bool first = false;
            for (std::int32_t s = 1; s < t; ++s) {
                first = first || (p.on[static_cast<std::size_t>(s)] != 0u && st::boxes_overlap(p.box[static_cast<std::size_t>(s)], hb));
            }
            if (first) return false;
            const std::int32_t f = st::box_centre(q).x >= b.pos.x ? 1 : -1;
            if (st::boxes_overlap(strike_box_now(sb, fwd, f, b.pos), q)) {
                up = false;
                face = f;
                return true;
            }
            if (st::boxes_overlap(strike_box_now(sb, st::StrikeMove::UpSlash, b.facing, b.pos), q)) {
                up = true;
                face = b.facing;
                return true;
            }
        }
        return false;
    }

    template <class G>
    Keys step(const G& sb) {
        Keys k;
        const st::BodyMotion& b = sb.body();
        const st::LaleCombat& her = sb.her();
        const st::KeeperState& kp = sb.world().keeper;
        if (her.act == st::HerAct::LightOut) {
            m.plan.clear();
            m.parry_key = -1;
            return k;
        }
        if (sb.feedback().freeze_left > 0) {
            // a hit-stop: the world waits; hold what is held
            if (m.jump_hold > 0) k.jump_held = true;
            if (her.act == st::HerAct::Focus) k.focus_held = true;
            return k;
        }
        if (m.jump_hold > 0) {
            --m.jump_hold;
            k.jump_held = true;
        }
        const float hx = b.pos.x;
        const float kx = keeper_x(sb);
        const std::int32_t to_k = kx >= hx ? 1 : -1;
        const float dist = std::fabs(kx - hx);
        const bool grounded = st::body_grounded(b);
        if (kp.stage == st::KeeperStage::Waiting) {
            k.move = 1.0f;
            return k;
        }
        if (kp.stage == st::KeeperStage::Defeated || kp.stage == st::KeeperStage::Done) return k;
        // a new attack is read after the player's reaction time (drawn per attack: 0.13 - 0.23 s by default)
        bool know_current = true;
        if (kp.stage == st::KeeperStage::Attacking) {
            const std::int32_t began = static_cast<std::int32_t>(sb.steps()) - kp.stage_steps;
            if (began != m.attack_began) {
                m.attack_began = began;
                m.react = o.react_lo + static_cast<std::int32_t>(m.rng.below(static_cast<std::uint32_t>(st::max_of(1, o.react_hi - o.react_lo + 1))));
            }
            know_current = kp.stage_steps >= m.react;
        }
        see(sb, know_current, kf, ps);
        const st::KeeperDef* d = keeper_def(sb);

        // ---- a dodge plan under way: follow it while it is still safe ----
        if (!m.plan.empty() && m.plan_at + 1 < m.plan.size()) {
            std::vector<Keys> rest(m.plan.begin() + static_cast<std::ptrdiff_t>(m.plan_at), m.plan.end());
            rest[0] = Keys{};
            // a dash or a jump already pressed is not pressed again
            for (std::size_t t = 1; t < rest.size(); ++t) {
                rest[t].dash_pressed = false;
                if (rest[t].jump_pressed && t == 1 && !grounded) rest[t].jump_pressed = false;
            }
            std::vector<st::Box2> hb;
            body_ahead(sb, rest, hb);
            if (first_hit(sb, kf, ps, hb, plan_ahead) == 0) {
                Keys out = m.plan[m.plan_at];
                ++m.plan_at;
                if (m.plan_at >= m.plan.size()) m.plan.clear();
                return out;
            }
            m.plan.clear();
        }
        m.plan.clear();

        // ---- focus under way: keep it while nothing reaches her before it ends ----
        if (her.act == st::HerAct::Focus) {
            std::vector<st::Box2> still;
            body_ahead(sb, make_plan(0.0f, false, false, see_ahead), still);
            const std::int32_t left = sb.mods().focus_steps - her.act_steps + 4;
            const std::int32_t hit = first_hit(sb, kf, ps, still, see_ahead);
            if (hit == 0 || hit > left) {
                k.focus_held = true;
                return k;
            }
            // let go: fall through to the dodge
        }

        std::vector<st::Box2> still;
        body_ahead(sb, make_plan(0.0f, false, false, see_ahead), still);
        const std::int32_t hit_still = first_hit(sb, kf, ps, still, see_ahead);
        std::int32_t bx = -1;
        const std::int32_t blow_t = blow_contact(sb, bx, see_ahead);
        std::int32_t pi = -1;
        const std::int32_t proj_t = proj_contact(sb, see_ahead, pi);
        const std::int32_t inv = her.invulnerable_left;

        // ---- the parry: a parryable blow reaching her where she stands ----
        const st::MoveTuning c1 = st::move_with_mods(st::move_tuning(sb.data().moves, grounded ? st::StrikeMove::Combo1 : st::StrikeMove::AirSlash), sb.mods());
        const std::int32_t window = st::min_of(c1.active - 1 + st::max_of(0, sb.mods().parry_window_add),
                                               sb.data().her.parry_window_steps + st::max_of(0, sb.mods().parry_window_add));
        if (blow_t > 0 && blow_t > inv && (proj_t == 0 || proj_t >= blow_t)) {
            const Frame& f = kf[static_cast<std::size_t>(blow_t)];
            const st::AttackBox& ab = f.boxes[static_cast<std::size_t>(bx)];
            const std::int32_t key = ab.attack * 64 + ab.beat + (ab.owner_kind == st::TargetKind::KeeperCopy ? 100000 : 0);
            const float src_x = ab.owner_kind == st::TargetKind::KeeperCopy ? kp.copy.feet.x : f.feet.x;
            const std::int32_t face = src_x >= hx ? 1 : -1;
            bool up = false;
            bool fits = ab.hit.parryable && st::boxes_overlap(strike_box_now(sb, grounded ? st::StrikeMove::Combo1 : st::StrikeMove::AirSlash, face, b.pos), ab.box);
            if (ab.hit.parryable && !fits && st::boxes_overlap(strike_box_now(sb, st::StrikeMove::UpSlash, b.facing, b.pos), ab.box)) {
                fits = true;
                up = true;
            }
            if (fits && blow_t >= c1.startup + 1 && blow_t <= parry_within) {
                if (m.parry_key != key) {
                    // a new blow: the press is aimed so her strike has been out ~40 % of its window when the blow lands,
                    // with a human's error drawn once per blow
                    m.parry_key = key;
                    const float aim = 0.4f * static_cast<float>(window) + o.sigma * gauss(m.rng);
                    m.parry_age = static_cast<std::int32_t>(std::floor(aim + 0.5f));
                    m.parry_done = false;
                    ++st->parry_tries;
                    if (o.log) {
                        std::printf("  %6.2f s parry: blow %d (attack %d beat %d) reaches her in %d steps, aimed age %d%s\n",
                                    static_cast<double>(sb.steps()) / 120.0, key, ab.attack, ab.beat, blow_t, m.parry_age,
                                    up ? " (up)" : "");
                    }
                }
                // press on the step p (1 = the next): her strike is out from p + startup, its age at contact
                // blow_t - (p + startup)
                const std::int32_t press_in = blow_t - c1.startup - m.parry_age;
                if (!m.parry_done && press_in <= 1 && can_strike(sb)) {
                    k.strike_pressed = true;
                    k.up = up;
                    if (b.facing != face && !up) k.move = static_cast<float>(face);
                    m.parry_done = true;
                    return k;
                }
                if (!m.parry_done && can_strike(sb)) {
                    // wait for it, facing it
                    if (b.facing != face && press_in > 2 && !up) k.move = static_cast<float>(face);
                    return k;
                }
                if (her.act == st::HerAct::Strike) return k;   // her strike is out: let it meet the blow
            }
        }

        // ---- a reflectable projectile reaching her: strike it back ----
        if (proj_t > 0 && proj_t > inv && pi >= 0 && ps[static_cast<std::size_t>(pi)].reflectable && can_strike(sb)) {
            bool up = false;
            std::int32_t face = b.facing;
            if (reflect_now(sb, pi, up, face)) {
                k.strike_pressed = true;
                k.up = up;
                if (!up && b.facing != face) k.move = static_cast<float>(face) * 0.2f;
                ++st->reflects;
                return k;
            }
            if (proj_t > 12) return k;   // wait for it to come within her box
        }

        // ---- a blow or a projectile she does not meet: dodge it ----
        if (hit_still > 0 && hit_still <= dodge_within) {
            const float away = static_cast<float>(-to_k);
            const float toward = static_cast<float>(to_k);
            struct Cand {
                const char* name;
                std::vector<Keys> keys;
                float cost;
            };
            std::vector<Cand> cands;
            cands.push_back({"jump", make_plan(0.0f, true, false, plan_ahead), 1.0f});
            cands.push_back({"run_away", make_plan(away, false, false, plan_ahead), 1.5f});
            cands.push_back({"jump_away", make_plan(away, true, false, plan_ahead), 2.0f});
            cands.push_back({"jump_toward", make_plan(toward, true, false, plan_ahead), 2.5f});
            cands.push_back({"run_toward", make_plan(toward, false, false, plan_ahead), 2.0f});
            cands.push_back({"dash_away", make_plan(away, false, true, plan_ahead), 3.0f});
            cands.push_back({"dash_toward", make_plan(toward, false, true, plan_ahead), 3.0f});
            cands.push_back({"short_away", make_plan(away, false, false, 24), 1.2f});
            cands.push_back({"short_toward", make_plan(toward, false, false, 24), 1.8f});
            const Cand* best = nullptr;
            std::int32_t best_hit = 0;
            float best_cost = 1.0e9f;
            for (const Cand& c : cands) {
                std::vector<Keys> keys = c.keys;
                if (keys.size() < static_cast<std::size_t>(plan_ahead) + 1) {
                    keys.resize(static_cast<std::size_t>(plan_ahead) + 1);   // then stand
                }
                std::vector<st::Box2> hb;
                body_ahead(sb, keys, hb);
                const std::int32_t h = first_hit(sb, kf, ps, hb, plan_ahead);
                // where it leaves her: near the fight is better
                const float end_x = st::box_centre(hb.back()).x;
                const float cost = c.cost + 0.3f * std::fabs(std::fabs(kx - end_x) - 3.0f);
                if (h == 0) {
                    if (best_hit != 0 || best == nullptr || cost < best_cost) {
                        best = &c;
                        best_hit = 0;
                        best_cost = cost;
                    }
                } else if (best == nullptr || (best_hit != 0 && h > best_hit)) {
                    best = &c;
                    best_hit = h;
                    best_cost = cost;
                }
            }
            if (best != nullptr && (best_hit == 0 || best_hit > hit_still)) {
                m.plan = best->keys;
                m.plan.resize(static_cast<std::size_t>(plan_ahead) + 1);
                Keys out = m.plan[1];
                m.plan_at = 2;
                if (out.dash_pressed) ++st->dashes;
                if (out.jump_pressed) {
                    ++st->jumps;
                    m.jump_hold = 0;
                }
                return out;
            }
        }

        if (d == nullptr) return k;
        const bool kneeling = kp.stage == st::KeeperStage::Kneeling;
        // the next blow or projectile that can reach her standing here
        const std::int32_t next_threat = hit_still == 0 ? see_ahead + 1 : hit_still;

        // ---- heal: no blow for the focus's length ----
        if (her.flames <= her.max_flames - 2 && her.energy >= sb.data().her.focus_cost && grounded && can_strike(sb) &&
            next_threat > sb.mods().focus_steps + 8 && !kneeling) {
            k.focus_held = true;
            ++st->heals;
            return k;
        }

        // ---- the keeper's hurt boxes now and where her strike reaches ----
        std::array<st::Box2, st::combat_max_hurt_boxes> hurt = {};
        const std::int32_t nh = st::keeper_hurt_boxes(kp, *d, hurt);
        float hurt_lo_y = 1.0e9f;
        for (std::int32_t i = 0; i < nh; ++i) hurt_lo_y = st::min_of(hurt_lo_y, hurt[static_cast<std::size_t>(i)].lo.y);
        const bool high = nh > 0 && hurt_lo_y > b.pos.y + 1.4f;   // above her ground strike (a floating keeper)
        auto reaches = [&](st::StrikeMove mv, std::int32_t face) {
            const st::Box2 sbox = strike_box_now(sb, mv, face, b.pos);
            for (std::int32_t i = 0; i < nh; ++i) {
                if (st::boxes_overlap(sbox, hurt[static_cast<std::size_t>(i)])) return true;
            }
            return false;
        };
        const st::MoveTuning full = c1;
        const std::int32_t commit = full.startup + full.active + full.recovery + 4;   // she is free again before the blow
        // an opening: the steady player never strikes into a tell she has read (only the keeper's recoveries, its idle
        // and its kneel), the greedy one in any safe window
        bool opening = true;
        if (o.steady && kp.stage == st::KeeperStage::Attacking && kp.attack >= 0 &&
            static_cast<std::size_t>(kp.attack) < d->attacks.size()) {
            const st::AttackDef& atk = d->attacks[static_cast<std::size_t>(kp.attack)];
            const bool recovering = kp.beat >= 0 && static_cast<std::size_t>(kp.beat) < atk.beats.size() &&
                                    atk.beats[static_cast<std::size_t>(kp.beat)].kind == st::BeatKind::Recovery;
            opening = recovering || kp.stage_steps < m.react;   // a tell not read yet looks like the idle
        }

        // ---- the sun-crescent wave: into a kneel, or a poke when nothing comes for a while ----
        const float reserve = her.flames <= her.max_flames - 2 ? sb.data().her.focus_cost : 0.0f;
        if (can_strike(sb) && grounded && b.facing == to_k && her.energy >= sb.data().her.wave_cost + reserve && !high &&
            dist > 1.2f && dist < 12.0f && (kneeling || (next_threat > 40 && !o.steady))) {
            k.wave_pressed = true;
            ++st->waves;
            return k;
        }

        // ---- a floating keeper: the up-slash from the ground when it reaches it, else jump under it and up-slash at
        // the top. (The second iteration of the balance pass: a keeper floating low, or one sinking to strike, is struck
        // from where she stands in an opening, as any player does - the spammers did; the jump was all this player
        // knew, so it took the Kapadokya guardian in 48 s that a hammered button took in 6.) ----
        if (high) {
            if (m.air_attack == 0 && grounded && can_strike(sb) && (kneeling || (opening && next_threat > commit)) &&
                reaches(st::StrikeMove::UpSlash, b.facing)) {
                k.up = true;
                k.strike_pressed = true;
                return k;
            }
            if (m.air_attack > 0) {
                ++m.air_attack;
                k.jump_held = m.air_attack < 40;
                if (b.vel.y < 1.5f && can_strike(sb)) {
                    // the up-slash when it is over her, else the air slash toward it
                    k.up = std::fabs(kx - hx) < 1.0f;
                    if (!k.up && b.facing != to_k) k.move = static_cast<float>(to_k);
                    k.strike_pressed = true;
                    m.air_attack = 0;
                }
                if (grounded && m.air_attack > 3) m.air_attack = 0;
                return k;
            }
            if (std::fabs(kx - hx) > 0.6f) {
                if (next_threat > 20) k.move = static_cast<float>(to_k);
                return k;
            }
            if (grounded && can_strike(sb) && (next_threat > 50 || kneeling)) {
                k.jump_pressed = true;
                k.jump_held = true;
                m.air_attack = 1;
                ++st->jumps;
            }
            return k;
        }

        // ---- the kneel: everything she has ----
        if (kneeling) {
            if (dist > 2.0f) {
                k.move = static_cast<float>(to_k);
                return k;
            }
            if (b.facing != to_k) {
                k.move = static_cast<float>(to_k);
                return k;
            }
            k.strike_pressed = true;   // pressed on every step: buffered, the combo chains
            return k;
        }

        // ---- punish: only when she is free again before the next blow, in an opening (above) ----
        if (opening && next_threat > commit && can_strike(sb) && reaches(grounded ? st::StrikeMove::Combo1 : st::StrikeMove::AirSlash, to_k)) {
            if (b.facing != to_k) {
                k.move = static_cast<float>(to_k);
                return k;
            }
            k.strike_pressed = true;
            return k;
        }
        if (opening && her.act == st::HerAct::Strike && her.move != st::StrikeMove::None && next_threat > commit &&
            her.act_steps >= her.move_t.startup + her.move_t.active) {
            k.strike_pressed = true;   // the next of the combo
            return k;
        }

        // ---- position: close to her reach when it is safe, else hold ----
        const float want = 1.7f;
        if (dist > want + 0.3f && next_threat > 24) {
            std::vector<st::Box2> hb;
            body_ahead(sb, make_plan(static_cast<float>(to_k), false, false, 40), hb);
            if (first_hit(sb, kf, ps, hb, 40) == 0) k.move = static_cast<float>(to_k);
        } else if (b.facing != to_k && dist > 0.4f && next_threat > 6) {
            k.move = static_cast<float>(to_k) * 0.2f;
        }
        return k;
    }
};

}  // namespace stplayers
