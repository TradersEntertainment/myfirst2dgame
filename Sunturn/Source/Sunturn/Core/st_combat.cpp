// st_combat.cpp - her side of the fight and the CombatWorld (see st_combat.h).
// The architecture pass wrote the seam's pure pieces, the defaults, parse_combat's dispatch, combat_build, the names, the
// trace and the digest; builder 1 wrote the step (combat_before_body, hold_combat, combat_after_body, step_combat), the
// section parsers, parse_combat_layout and combat_view (2026-12-01).
#include "st_combat.h"

#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "st_body.h"
#include "st_boss.h"
#include "st_combat_types.h"
#include "st_feedback.h"
#include "st_feel.h"
#include "st_foes.h"
#include "st_json.h"
#include "st_math.h"
#include "st_str.h"
#include "st_strike.h"

namespace st {

// Named namespace (not anonymous): Unreal may compile core files in one unity blob.
namespace combat_detail {

constexpr float dt = body_step_dt;
constexpr std::uint32_t in_move = 0xFFFFFFFFu;   // combo_until while the combo move itself is under way

std::size_t idx(std::int32_t i) { return static_cast<std::size_t>(i); }

MoveTuning make_move(std::int32_t startup, std::int32_t active, std::int32_t recovery, FacingBox box, ReachAxis reach,
                float damage) {
    MoveTuning m;
    m.startup = startup;
    m.active = active;
    m.recovery = recovery;
    m.box = box;
    m.reach = reach;
    m.damage = damage;
    return m;
}

std::int32_t scaled_steps(std::int32_t steps, float k, std::int32_t floor_steps) {
    const float v = static_cast<float>(steps) * k;
    const std::int32_t r = static_cast<std::int32_t>(std::floor(v + 0.5f));
    return r < floor_steps ? floor_steps : r;
}

std::int32_t rounded(float v) { return static_cast<std::int32_t>(std::floor(v + 0.5f)); }

std::uint64_t text_hash(std::string_view text) {
    CombatHash h;
    for (const char c : text) {
        if (c == '\r') continue;
        h.byte(static_cast<std::uint8_t>(c));
    }
    return h.h;
}

void copy_diag(const json::Diag& diag, CombatReport& report) {
    for (const std::string& e : diag.errors()) report.errors.push_back(e);
    for (const std::string& w : diag.warnings()) report.warnings.push_back(w);
}

void replace_kind(std::vector<KeeperDef>& all, KeeperKind kind, const std::vector<KeeperDef>& read) {
    if (read.empty()) return;   // nothing read (a stub, or an empty array): the defaults of that kind stay
    std::vector<KeeperDef> next;
    for (const KeeperDef& d : all) {
        if (d.kind != kind) next.push_back(d);
    }
    for (const KeeperDef& d : read) next.push_back(d);
    // keepers first, then guardians (the order combat.json lists them)
    std::vector<KeeperDef> ordered;
    for (const KeeperDef& d : next) {
        if (d.kind == KeeperKind::Keeper) ordered.push_back(d);
    }
    for (const KeeperDef& d : next) {
        if (d.kind == KeeperKind::Guardian) ordered.push_back(d);
    }
    all = ordered;
}

std::int32_t live_count_projectiles(const CombatWorld& w) {
    std::int32_t n = 0;
    for (const Projectile& p : w.projectiles) {
        if (p.live) ++n;
    }
    return n;
}

std::int32_t live_count_sparks(const CombatWorld& w) {
    std::int32_t n = 0;
    for (const Spark& s : w.sparks) {
        if (s.live) ++n;
    }
    return n;
}

std::int32_t alive_count_foes(const CombatWorld& w) {
    std::int32_t n = 0;
    for (std::int32_t i = 0; i < w.foe_count; ++i) {
        if (foe_alive(w.foes[static_cast<std::size_t>(i)])) ++n;
    }
    return n;
}

void place_foes(CombatWorld& w, const CombatData& d) {
    const std::int32_t n = min_of(static_cast<std::int32_t>(w.layout.foes.size()), combat_max_foes);
    for (std::int32_t i = 0; i < n; ++i) {
        foe_init(w.foes[static_cast<std::size_t>(i)], w.layout.foes[static_cast<std::size_t>(i)], i, d.foes);
    }
    for (std::int32_t i = n; i < combat_max_foes; ++i) w.foes[static_cast<std::size_t>(i)] = Foe{};
    w.foe_count = n;
    // 5.6 pairs: the moths sharing a pair id find each other (the first in layout order dives first)
    for (std::int32_t i = 0; i < n; ++i) {
        Foe& f = w.foes[static_cast<std::size_t>(i)];
        const std::int32_t pair = w.layout.foes[static_cast<std::size_t>(i)].pair;
        if (pair < 0) continue;
        for (std::int32_t j = 0; j < n; ++j) {
            if (j == i || w.layout.foes[static_cast<std::size_t>(j)].pair != pair) continue;
            f.partner = j;
            f.pair_role = j < i ? 1 : 0;
            break;
        }
    }
    for (std::uint32_t& s : w.shell_hit) s = 0u;
    w.keeper_shell_hit = 0u;
}

bool sweep_move(StrikeMove m) { return m != StrikeMove::None && m != StrikeMove::Pogo && m != StrikeMove::Count; }

std::int32_t combo_index(StrikeMove m) {
    switch (m) {
        case StrikeMove::Combo1: return 1;
        case StrikeMove::Combo2: return 2;
        case StrikeMove::Combo3: return 3;
        default: return 0;
    }
}

std::uint64_t event_bit(CombatEventKind k) { return 1ull << static_cast<std::uint64_t>(k); }

std::uint64_t slot_bit(std::int32_t slot) { return slot >= 0 && slot < 64 ? (1ull << static_cast<std::uint64_t>(slot)) : 0ull; }

CombatEvent make_event(CombatEventKind kind, std::uint32_t step, Vec2 at, TargetKind target, std::int32_t subject,
                       std::int32_t value) {
    CombatEvent e;
    e.kind = kind;
    e.step = step;
    e.at = at;
    e.target = target;
    e.subject = subject;
    e.value = value;
    return e;
}

void ask_hitstop(CombatOut& out, std::int32_t steps, Vec2 at, bool vertical) {
    if (steps > out.hitstop) {
        out.hitstop = steps;
        out.hitstop_at = at;
        out.hitstop_vertical = vertical;
    }
}

// Fight acts during which her strike presses wait in her buffer (released on the first free step within the body's
// buffer window), and those during which her jump presses do.
bool holds_strike(const LaleCombat& her) {
    switch (her.act) {
        case HerAct::Wave:
        case HerAct::Slam:
        case HerAct::Hurt:
        case HerAct::LightOut:
        case HerAct::Dash:
            return true;
        case HerAct::Strike:
            return her.move == StrikeMove::Pogo && her.swing_bounced;   // the pogo's recovery
        case HerAct::Free:
        case HerAct::Focus:
            return false;
    }
    return false;
}

bool holds_jump(const LaleCombat& her) {
    switch (her.act) {
        case HerAct::Wave:
        case HerAct::Slam:
        case HerAct::Hurt:
        case HerAct::LightOut:
        case HerAct::Dash:
            return true;
        case HerAct::Free:
        case HerAct::Focus:
        case HerAct::Strike:
            return false;
    }
    return false;
}

bool controls_locked(const LaleCombat& her) {
    return her.act == HerAct::Hurt || her.act == HerAct::LightOut || her.act == HerAct::Focus || her.act == HerAct::Wave ||
           her.act == HerAct::Slam;
}

void end_move_state(LaleCombat& her) {
    her.act = HerAct::Free;
    her.move = StrikeMove::None;
    her.act_steps = 0;
    her.down_steps = 0;
}

// Everything one fight step works with (built by step_combat; the helpers below take it).
struct Fight {
    CombatWorld& w;
    LaleCombat& her;
    const CombatData& d;
    const CombatMods& m;
    CombatStepIo& io;
    CombatOut& out;
    BodyMotion& body;
    const BodyTuning& bt;
    const Collision& col;
    StrikeState& strike;
    StrikeWorld& sw;
    BodyEvents& bev;
    StrikeEvents& sev;
    TerrainView terrain;
    std::uint32_t step = 0;
    bool airborne = false;
    bool bounced = false;          // she bounced this step (a pogo, the springboard): nothing she bounced off hurts her
    std::array<std::int32_t, combat_max_foes> foe_box_count = {};
    std::array<std::array<AttackBox, combat_max_attack_boxes>, combat_max_foes> foe_boxes = {};
    std::array<std::uint8_t, combat_max_foes * combat_max_attack_boxes> foe_box_parried = {};
    std::int32_t keeper_box_count = 0;
    std::array<AttackBox, combat_max_attack_boxes> keeper_boxes = {};
    std::array<std::uint8_t, combat_max_attack_boxes> keeper_box_parried = {};
};

void push(Fight& F, const CombatEvent& e) { F.out.events.push(e); }

bool keeper_present(const Fight& F) {
    return F.w.keeper.def >= 0 && idx(F.w.keeper.def) < F.d.keepers.size();
}

const KeeperDef& keeper_def(const Fight& F) { return F.d.keepers[idx(F.w.keeper.def)]; }

Box2 hurt_of_her(const Fight& F) { return her_hurt_box(F.body, F.bt); }

void kick(Fight& F, Vec2 dir) {
    const float len = length(dir);
    F.her.kick = len > 0.0f ? dir * (F.d.her.camera_kick / len) : Vec2{};
    F.her.kick_age = 0;
}

void nudge(LaleCombat& her, float distance, std::int32_t steps) {
    const std::int32_t n = max_of(1, steps);
    her.nudge_per_step = distance / static_cast<float>(n);
    her.nudge_left = n;
}

// 5.0: cutting a foe or meeting its blow kindles her capped staff with the foe's hour.
void kindle_pole(Fight& F, std::int32_t hour, std::int32_t foe_slot) {
    if (hour < 0 || F.strike.pole.lit) return;
    F.strike.pole.lit = true;
    F.strike.pole.hour_min = hour;
    F.strike.pole.kindled = F.body.step;
    push(F, make_event(CombatEventKind::PoleKindled, F.step, F.body.pos, TargetKind::Foe, foe_slot, hour));
}

std::int32_t spawn_projectile(Fight& F, const ProjectileSpawn& s) {
    for (std::size_t i = 0; i < F.w.projectiles.size(); ++i) {
        if (F.w.projectiles[i].live) continue;
        projectile_init(F.w.projectiles[i], s, F.d.projectiles);
        return static_cast<std::int32_t>(i);
    }
    return -1;
}

void drop_sparks(Fight& F, std::int32_t sparks, Vec2 at, Vec2 dir) {
    const std::int32_t n = rounded(static_cast<float>(sparks) * F.m.spark_mult);
    if (n <= 0) return;
    sparks_drop(F.w.sparks, n, at, dir, F.d.sparks, F.w.rng);
    push(F, make_event(CombatEventKind::SparksDropped, F.step, at, TargetKind::None, -1, n));
}

void foe_killed_loot(Fight& F, std::int32_t slot, Vec2 dir) {
    const Foe& f = F.w.foes[idx(slot)];
    std::int32_t sparks = F.d.loot.moth;
    if (f.elder) {
        sparks = F.d.loot.elder;
    } else if (f.kind == FoeKind::Beetle) {
        sparks = F.d.loot.beetle;
    } else if (f.kind == FoeKind::Crow) {
        sparks = F.d.loot.crow;
    }
    drop_sparks(F, sparks, foe_centre(f, F.d.foes), dir);
    if (f.elder && f.fragment && F.d.loot.elder_fragments > 0) {
        F.out.fragments += F.d.loot.elder_fragments;
        push(F, make_event(CombatEventKind::FragmentGained, F.step, foe_centre(f, F.d.foes), TargetKind::Foe, slot,
                           F.d.loot.elder_fragments));
    }
}

// What a landed hit of hers does to her (energy, the slash bright, recoil, the camera kick, her pole, hit-stop).
void her_hit_landed(Fight& F, const HitInfo& hit, bool killed, bool staggered) {
    LaleCombat& her = F.her;
    if (hit.source == HitSource::Strike) {
        her.energy = min_of(F.d.her.energy_max, her.energy + F.d.her.energy_per_hit);
        her.crit_ready = false;
        if (!her.swing_landed && !F.airborne && her.move_t.recoil) {
            nudge(her, -static_cast<float>(her.move_facing) * F.d.her.recoil_distance, F.d.her.recoil_steps);
        }
        her.swing_landed = true;
        kick(F, hit.dir);
    }
    std::int32_t stop = F.d.hitstop.hit;
    if (hit.finisher || killed) stop = max_of(F.d.hitstop.finisher, killed ? F.d.hitstop.kill : 0);
    if (staggered) stop = max_of(stop, F.d.hitstop.stagger);
    ask_hitstop(F.out, stop, hit.at, hit.move == StrikeMove::Pogo);
}

// A hit of hers (or Lokum's shell, a reflection, the wave ...) on foe `slot`: the foe's rules, then the fight's.
HitResult hit_foe(Fight& F, std::int32_t slot, HitInfo hit) {
    Foe& f = F.w.foes[idx(slot)];
    const HitResult r = foe_take_hit(f, F.d.foes, hit, F.out.events, F.step);
    if (r.outcome == HitOutcome::Blocked) {
        // 5.6: a clank; she is pushed back 0.6 m (a staff strike from its front)
        push(F, make_event(CombatEventKind::Blocked, F.step, hit.at, TargetKind::Foe, slot, 0));
        if (hit.source == HitSource::Strike) {
            nudge(F.her, -static_cast<float>(F.her.move_facing) * F.d.foes.beetle.block_push_back, F.d.her.armour_push_steps);
            ask_hitstop(F.out, F.d.hitstop.hit, hit.at, false);
        }
        return r;
    }
    if (r.outcome != HitOutcome::Hit && r.outcome != HitOutcome::Killed) return r;
    if (hit.source == HitSource::LampRing) return r;
    const bool killed = r.outcome == HitOutcome::Killed;
    CombatEvent e = make_event(CombatEventKind::Hit, F.step, hit.at, TargetKind::Foe, slot, 0);
    e.detail = static_cast<std::uint8_t>(hit.source);
    e.amount = r.damage;
    e.dir = hit.dir;
    e.flag = killed;
    e.airborne = F.airborne;
    // REWORK 15.11: an airborne hit of her staff on a foe links the breath (a grounded combo hit does not)
    e.links_breath = F.airborne && hit.source == HitSource::Strike;
    e.breath_key = combat_breath_key(TargetKind::Foe, slot);
    push(F, e);
    if (hit.source == HitSource::Strike) {
        her_hit_landed(F, hit, killed, false);
        kindle_pole(F, f.hour_min, slot);
    } else {
        if (hit.source == HitSource::Shell) {
            F.her.energy = min_of(F.d.her.energy_max, F.her.energy + F.d.her.energy_per_shell_hit);
            ++F.out.shell_hits;
        }
        ask_hitstop(F.out, killed ? F.d.hitstop.kill : F.d.hitstop.hit, hit.at, false);
    }
    if (killed) foe_killed_loot(F, slot, hit.dir);
    return r;
}

HitResult hit_keeper(Fight& F, HitInfo hit) {
    const HitResult r = keeper_take_hit(F.w.keeper, keeper_def(F), F.d.keeper_framework, hit, F.out.events, F.step);
    if (r.outcome != HitOutcome::Hit && r.outcome != HitOutcome::Killed) return r;
    const bool killed = r.outcome == HitOutcome::Killed;
    CombatEvent e = make_event(CombatEventKind::Hit, F.step, hit.at, TargetKind::Keeper, 0, 0);
    e.detail = static_cast<std::uint8_t>(hit.source);
    e.amount = r.damage;
    e.dir = hit.dir;
    e.flag = killed;
    e.airborne = F.airborne;
    e.links_breath = F.airborne && hit.source == HitSource::Strike;
    e.breath_key = combat_breath_key(TargetKind::Keeper, 0);
    push(F, e);
    if (hit.source == HitSource::Strike) {
        her_hit_landed(F, hit, killed, r.staggered);
    } else {
        if (hit.source == HitSource::Shell) {
            F.her.energy = min_of(F.d.her.energy_max, F.her.energy + F.d.her.energy_per_shell_hit);
            ++F.out.shell_hits;
        }
        std::int32_t stop = killed ? F.d.hitstop.kill : F.d.hitstop.hit;
        if (r.staggered) stop = max_of(stop, F.d.hitstop.stagger);
        ask_hitstop(F.out, stop, hit.at, false);
    }
    return r;
}

void breakable_broken(Fight& F, std::int32_t slot, Vec2 dir) {
    const Breakable& b = F.w.breakables[idx(slot)];
    push(F, make_event(CombatEventKind::BreakableBroken, F.step, box_centre(b.box), TargetKind::Breakable, slot, b.loot));
    drop_sparks(F, b.loot, box_centre(b.box), dir);
    if (b.kind == BreakableKind::CrackedFloor) F.out.broken_floor = slot;
}

HitResult hit_breakable(Fight& F, std::int32_t slot, const HitInfo& hit) {
    Breakable& b = F.w.breakables[idx(slot)];
    const HitResult r = breakable_take_hit(b, F.d.breakables, hit);
    if (r.outcome != HitOutcome::Hit && r.outcome != HitOutcome::Killed) return r;
    CombatEvent e = make_event(CombatEventKind::Hit, F.step, hit.at, TargetKind::Breakable, slot, 0);
    e.detail = static_cast<std::uint8_t>(hit.source);
    e.amount = r.damage;
    e.dir = hit.dir;
    e.flag = r.outcome == HitOutcome::Killed;
    e.airborne = F.airborne;
    push(F, e);
    ask_hitstop(F.out, F.d.hitstop.hit, hit.at, hit.move == StrikeMove::Pogo);
    if (hit.source == HitSource::Strike) {
        if (!F.her.swing_landed && !F.airborne && F.her.move_t.recoil) {
            nudge(F.her, -static_cast<float>(F.her.move_facing) * F.d.her.recoil_distance, F.d.her.recoil_steps);
        }
        F.her.swing_landed = true;
        kick(F, hit.dir);
    }
    if (r.outcome == HitOutcome::Killed) breakable_broken(F, slot, hit.dir);
    return r;
}

// Her staff's hit this swing (the move under way, its damage with the mods).
HitInfo staff_hit(const Fight& F, Vec2 dir, Vec2 at) {
    HitInfo h;
    h.source = HitSource::Strike;
    h.move = F.her.move;
    h.from = Faction::Lale;
    h.damage = her_strike_damage(F.her, F.d, F.m);
    h.poise_mult = F.m.poise_mult;
    h.at = at;
    h.dir = dir;
    h.knockback = F.her.move_t.knockback;
    h.knockback_steps = F.her.move_t.knockback_steps;
    h.attacker_facing = F.her.move_facing;
    h.swing = F.her.swing;
    h.finisher = F.her.move_t.finisher;
    h.critical = F.her.crit_ready;
    h.from_above = F.her.move == StrikeMove::Pogo;
    return h;
}

Vec2 strike_dir(const LaleCombat& her) {
    switch (her.move) {
        case StrikeMove::UpSlash: return Vec2{0.0f, 1.0f};
        case StrikeMove::Pogo: return Vec2{0.0f, -1.0f};
        default: return Vec2{static_cast<float>(her.move_facing), 0.0f};
    }
}

Vec2 overlap_centre(const Box2& a, const Box2& b) {
    const Box2 o{Vec2{max_of(a.lo.x, b.lo.x), max_of(a.lo.y, b.lo.y)}, Vec2{min_of(a.hi.x, b.hi.x), min_of(a.hi.y, b.hi.y)}};
    return box_valid(o) ? box_centre(o) : box_centre(b);
}

// ---- moves ----

void begin_move(Fight& F, StrikeMove move) {
    LaleCombat& her = F.her;
    her.act = HerAct::Strike;
    her.move = move;
    her.move_t = move_with_mods(move_tuning(F.d.moves, move), F.m);
    her.act_steps = F.strike.phase_steps;
    her.move_facing = move == StrikeMove::Pogo ? (F.body.facing < 0 ? -1 : 1) : F.strike.sweep_facing;
    ++her.swing;
    her.swing_foes = 0;
    her.swing_breakables = 0;
    her.swing_keeper = false;
    her.swing_bounced = false;
    her.swing_landed = false;
    her.parry_extra_left = 0;
    const std::int32_t ci = combo_index(move);
    if (ci > 0) {
        her.combo = ci;
        her.combo_until = in_move;
    } else {
        her.combo = 0;
        her.combo_until = 0;
    }
    if (her.move_t.lunge > 0.0f && !F.airborne) {
        // 5.2: combo 1's lunge, forward during startup and active
        nudge(her, static_cast<float>(her.move_facing) * her.move_t.lunge * dt * static_cast<float>(her.move_t.startup + her.move_t.active),
              her.move_t.startup + her.move_t.active);
    }
    CombatEvent e = make_event(CombatEventKind::MoveBegan, F.step, F.body.pos, TargetKind::Her, -1, static_cast<std::int32_t>(move));
    e.detail = static_cast<std::uint8_t>(move);
    e.airborne = F.airborne;
    push(F, e);
}

// The move under way ends (its recovery done, a jump or a dash cancelled it, a new sweep began at its chain point).
void end_move(Fight& F) {
    LaleCombat& her = F.her;
    const std::int32_t ci = combo_index(her.move);
    if (ci == 1 || ci == 2) {
        // 5.2: the next press continues the chain when it comes within combo_window steps after the move's last step
        her.combo_until = (F.step - 1u) + static_cast<std::uint32_t>(max_of(0, F.d.her.combo_window_steps + F.m.combo_window_add));
    } else if (ci == 3) {
        her.combo = 3;   // the finisher ends the combo
        her.combo_until = 0;
    }
    end_move_state(her);
}

void kindle_foe_parry_slow(Fight& F, std::int32_t blow_age) {
    // 10 IV 05:17 Agir Cekim: a parry whose strike began at most slow_within steps before the blow slows the world
    if (!mods_have(F.m, AbilityId::SlowParry)) return;
    const std::int32_t strike_age = F.her.act_steps - 1;
    if (strike_age - blow_age > F.d.abilities.slow_within_steps) return;
    F.w.slow_left = F.d.abilities.slow_steps;
    F.w.slow_acc = 0;
    push(F, make_event(CombatEventKind::SlowBegan, F.step, F.body.pos, TargetKind::Her, -1, F.d.abilities.slow_steps));
}

bool slow_perfect(const Fight& F, std::int32_t blow_age) {
    return mods_have(F.m, AbilityId::SlowParry) && (F.her.act_steps - 1) - blow_age <= F.d.abilities.slow_within_steps;
}

void parried(Fight& F, TargetKind target, std::int32_t subject, Vec2 at, std::int32_t hour, std::int32_t blow_age,
             bool staggered) {
    LaleCombat& her = F.her;
    her.energy = min_of(F.d.her.energy_max, her.energy + F.d.her.energy_per_parry * F.m.parry_energy_mult);
    if (F.m.parry_crit) her.crit_ready = true;
    const bool perfect = slow_perfect(F, blow_age);
    CombatEvent e = make_event(CombatEventKind::Parried, F.step, at, target, subject, 0);
    e.flag = perfect;
    e.airborne = F.airborne;
    push(F, e);
    ask_hitstop(F.out, max_of(F.d.hitstop.parry, staggered ? F.d.hitstop.stagger : 0), at, false);
    kick(F, strike_dir(her));
    if (target == TargetKind::Foe) kindle_pole(F, hour, subject);
    if (perfect) kindle_foe_parry_slow(F, blow_age);
}

// ---- her body asked ----

void bounce(Fight& F, float apex, TargetKind target, std::int32_t subject, bool links) {
    launch_body(F.body, F.bt, apex, F.body.vel.x, F.bev);
    F.out.requests.launch = true;
    F.out.requests.launch_apex = apex;
    F.out.requests.launch_vx = F.body.vel.x;
    F.out.requests.air_restored = true;
    F.bounced = true;
    CombatEvent e = make_event(CombatEventKind::Bounced, F.step, F.body.pos, target, subject, 0);
    e.airborne = true;
    e.links_breath = links;   // REWORK 15.11: every pogo bounce links the breath (a lamp's head links as a contact)
    e.breath_key = links ? combat_breath_key(target, subject) : 0;
    push(F, e);
}

// 5.3: the pogo found its target this step: she bounces, the things in its box are hit, the plant is put away.
void do_pogo(Fight& F) {
    LaleCombat& her = F.her;
    const Box2 box = facing_box_world(her.move_t.box, F.body.pos, her.move_facing);
    TargetKind first = TargetKind::None;
    std::int32_t first_slot = -1;
    float apex = F.d.her.pogo_bounce_apex;
    auto take = [&first, &first_slot](TargetKind k, std::int32_t s) {
        if (first == TargetKind::None || first == TargetKind::Lamp) {
            first = k;
            first_slot = s;
        }
    };
    const Vec2 down{0.0f, -1.0f};
    for (std::int32_t i = 0; i < F.w.foe_count; ++i) {
        const Foe& f = F.w.foes[idx(i)];
        if (!foe_alive(f)) continue;
        const Box2 hb = foe_hurt_box(f, F.d.foes);
        if (!boxes_overlap(box, hb)) continue;
        take(TargetKind::Foe, i);
        if ((her.swing_foes & slot_bit(i)) != 0u) continue;
        her.swing_foes |= slot_bit(i);
        hit_foe(F, i, staff_hit(F, down, overlap_centre(box, hb)));
    }
    if (keeper_present(F) && keeper_fight_on(F.w.keeper)) {
        std::array<Box2, combat_max_hurt_boxes> hurt = {};
        const std::int32_t n = keeper_hurt_boxes(F.w.keeper, keeper_def(F), hurt);
        for (std::int32_t i = 0; i < n && i < combat_max_hurt_boxes; ++i) {
            if (!boxes_overlap(box, hurt[idx(i)])) continue;
            take(TargetKind::Keeper, 0);
            if (!her.swing_keeper) {
                her.swing_keeper = true;
                hit_keeper(F, staff_hit(F, down, overlap_centre(box, hurt[idx(i)])));
            }
            break;
        }
    }
    for (std::int32_t i = 0; i < F.w.hazard_count; ++i) {
        const Hazard& h = F.w.hazards[idx(i)];
        if (h.used && h.pogoable && boxes_overlap(box, h.box)) take(TargetKind::Hazard, i);
    }
    // a lamp's head: struck under the hour rule (st_strike's meeting), rung by the feedback as a contact
    for (std::size_t i = 0; i < F.sw.points.size(); ++i) {
        const StrikePoint& pt = F.sw.points[i];
        if (pt.kind != StrikeKind::Port || !pt.present || !box_contains(box, pt.at)) continue;
        if (pt.lamp < 0 || idx(pt.lamp) >= F.sw.lamps.size()) continue;
        StrikeLamp& lamp = F.sw.lamps[idx(pt.lamp)];
        const MeetingResult r = apply_meeting(F.strike.pole, lamp, F.body.step);
        StrikeEvent c;
        c.kind = r.contact == StrikeContact::Refused ? StrikeEventKind::Refuse : StrikeEventKind::Contact;
        c.target = StrikeTargetKind::Port;
        c.contact = r.contact;
        c.step = F.body.step;
        c.at = pt.at;
        c.strength = 1.0f;
        c.point = static_cast<std::int32_t>(i);
        c.airborne = true;
        c.hour_min = r.contact == StrikeContact::Refused ? -1 : r.hour_min;
        F.sev.push(c);
        if (r.lamp_kindled) {
            StrikeEvent k = c;
            k.kind = StrikeEventKind::Kindle;
            k.contact = StrikeContact::None;
            k.at = lamp.flame;
            k.hour_min = r.hour_min;
            F.sev.push(k);
        }
        if (r.pole_kindled) {
            StrikeEvent k = c;
            k.kind = StrikeEventKind::Kindle;
            k.target = StrikeTargetKind::Pole;
            k.contact = StrikeContact::None;
            k.point = -1;
            k.hour_min = r.hour_min;
            F.sev.push(k);
        }
        take(TargetKind::Lamp, pt.lamp);
        break;
    }
    for (std::int32_t i = 0; i < F.w.bulb_count; ++i) {
        PogoBulb& b = F.w.bulbs[idx(i)];
        if (!b.used || box_distance(box, b.at) > b.radius) continue;
        take(TargetKind::Bulb, i);
        b.swing_left = F.d.breakables.bulb_swing_steps;
        if (!b.sparked) {
            b.sparked = true;   // [arch] reading of 8.1's "a pogo spring 5"
            drop_sparks(F, F.d.loot.pogo_spring, b.at, Vec2{0.0f, 1.0f});
        }
    }
    if (F.io.allies.present && F.io.allies.shell_pogo && boxes_overlap(box, F.io.allies.shell_top)) {
        take(TargetKind::Shell, 0);
        apex = max_of(apex, F.io.allies.springboard_apex);   // 9: a pogo on his shell bounces as the springboard
    }
    for (std::size_t i = 0; i < F.w.projectiles.size(); ++i) {
        Projectile& p = F.w.projectiles[i];
        if (!projectile_active(p) || !F.d.projectiles.kinds[static_cast<std::size_t>(p.kind)].pogoable) continue;
        if (!boxes_overlap(box, projectile_box(p))) continue;
        take(TargetKind::Projectile, static_cast<std::int32_t>(i));
        p.reflect_swing = her.swing;   // spent for her on this swing: what she bounced off does not hurt her
    }
    for (std::int32_t i = 0; i < F.w.breakable_count; ++i) {
        const Breakable& b = F.w.breakables[idx(i)];
        if (!b.used || b.broken || !F.d.breakables.kinds[static_cast<std::size_t>(b.kind)].pogoable) continue;
        if (!boxes_overlap(box, b.box)) continue;
        take(TargetKind::Breakable, i);
        if ((her.swing_breakables & slot_bit(i)) != 0u) continue;
        her.swing_breakables |= slot_bit(i);
        hit_breakable(F, i, staff_hit(F, down, overlap_centre(box, b.box)));
    }
    if (first == TargetKind::None) return;
    combat_interrupt_strike(F.strike);
    bounce(F, apex, first, first_slot, first != TargetKind::Lamp);
    her.swing_bounced = true;
    her.act_steps = her.move_t.startup + her.move_t.active;   // its recovery (8 steps) follows
    her.down_steps = 0;
    ask_hitstop(F.out, F.d.hitstop.pogo, F.body.pos, true);
}

// ---- her hurt ----

void interrupt_acts(Fight& F) {
    LaleCombat& her = F.her;
    if (her.act == HerAct::Focus) {
        push(F, make_event(CombatEventKind::FocusBroken, F.step, F.body.pos, TargetKind::Her, -1, 0));
    }
    combat_interrupt_strike(F.strike);
    her.move = StrikeMove::None;
    her.combo = 0;
    her.combo_until = 0;
    her.focus_drained = 0.0f;
    her.parry_extra_left = 0;
    her.nudge_left = 0;
    her.down_steps = 0;
}

// A blow on her (5.1). Returns what happened.
HitOutcome her_take_blow(Fight& F, const HitInfo& hit, Vec2 from) {
    LaleCombat& her = F.her;
    if (her_invulnerable(her, F.m, F.d)) return HitOutcome::Immune;
    const std::int32_t base = hit.heavy ? F.d.her.heavy_hit_cost : F.d.her.hit_cost;
    const std::int32_t cost = max_of(base, rounded(hit.damage));
    const Vec2 at = hit.at;
    if (her.flames - cost <= 0 && F.io.allies.present && F.io.allies.golden_ready && !F.out.golden_used) {
        // 9: the golden shell stops the blow that would put her light out
        F.out.golden_used = true;
        her.invulnerable_left = F.d.her.hurt_invulnerable_steps;
        push(F, make_event(CombatEventKind::GoldenShell, F.step, at, TargetKind::Her, -1, her.flames));
        ask_hitstop(F.out, F.d.hitstop.golden, at, false);
        return HitOutcome::Absorbed;
    }
    her.flames = max_of(0, her.flames - cost);
    CombatEvent e = make_event(CombatEventKind::Hurt, F.step, at, TargetKind::Her, -1, her.flames);
    e.amount = static_cast<float>(cost);
    e.dir = hit.dir;
    e.detail = static_cast<std::uint8_t>(hit.source);
    e.airborne = F.airborne;
    push(F, e);
    ask_hitstop(F.out, F.d.hitstop.hurt, at, false);
    interrupt_acts(F);
    if (her.flames <= 0) {
        // 5.1: her light goes out: she kneels, the screen fades, she wakes at the last lamp she lit
        her.act = HerAct::LightOut;
        her.act_steps = 0;
        her.lock_left = 0;
        her.invulnerable_left = 0;
        push(F, make_event(CombatEventKind::LightOut, F.step, F.body.pos, TargetKind::Her, -1, 0));
        return HitOutcome::Killed;
    }
    her.act = HerAct::Hurt;
    her.act_steps = 0;
    her.lock_left = F.d.her.hurt_lock_steps;
    her.invulnerable_left = F.d.her.hurt_invulnerable_steps;
    // thrown away from the blow: 4.5 m/s across, a 4.0 m/s rise (her double jump is not given back by a hurt)
    float side = F.body.pos.x - from.x;
    if (side == 0.0f) side = hit.dir.x != 0.0f ? hit.dir.x : -static_cast<float>(F.body.facing);
    const float vx = (side < 0.0f ? -1.0f : 1.0f) * F.d.her.hurt_knockback_x;
    const float apex = simulate_arc_rise(F.bt, F.d.her.hurt_knockback_y, -1, nullptr);
    const bool was_air = F.body.phase == BodyPhase::Airborne;
    const std::int32_t air_jumps = F.body.air_jumps_left;
    launch_body(F.body, F.bt, apex, vx, F.bev);
    if (was_air) F.body.air_jumps_left = air_jumps;
    F.out.requests.launch = true;
    F.out.requests.launch_apex = apex;
    F.out.requests.launch_vx = vx;
    return HitOutcome::Hit;
}

// ---- lamps (7) ----

Vec2 lamp_foot(const Fight& F, std::int32_t lamp) {
    const Vec2 flame = F.sw.lamps[idx(lamp)].flame;
    const float x = flame.x + F.d.her.checkpoint_offset.x;
    float floor_y = 0.0f;
    if (terrain_floor_below(F.terrain, TerrainUser::Foe, x, flame.y, 0.0f, 50.0f, floor_y)) {
        return Vec2{x, floor_y + F.d.her.checkpoint_offset.y};
    }
    return F.body.pos;
}

void lamp_lit_by_her(Fight& F, std::int32_t lamp) {
    LaleCombat& her = F.her;
    const StrikeLamp& l = F.sw.lamps[idx(lamp)];
    // REWORK 15.15: only an unlit-to-lit lamp saves the checkpoint
    her.checkpoint_lamp = lamp;
    her.checkpoint_feet = lamp_foot(F, lamp);
    F.out.checkpoint_lamp = lamp;
    push(F, make_event(CombatEventKind::Checkpoint, F.step, l.flame, TargetKind::Lamp, lamp, l.hour_min));
    // ... and each lamp gives its flames once a life
    if (lamp < combat_max_lamps && her.lamp_healed[idx(lamp)] == 0u) {
        her.lamp_healed[idx(lamp)] = 1u;
        her.flames = min_of(her.max_flames, her.flames + F.d.her.lamp_flames);
        push(F, make_event(CombatEventKind::LampHealed, F.step, l.flame, TargetKind::Lamp, lamp, her.flames));
    }
    // the ring of light throws foes within 4 m back (no damage)
    bool rang = false;
    for (std::int32_t i = 0; i < F.w.foe_count; ++i) {
        Foe& f = F.w.foes[idx(i)];
        if (!foe_alive(f)) continue;
        const Vec2 c = foe_centre(f, F.d.foes);
        const Vec2 d = c - l.flame;
        if (length(d) > F.d.her.lamp_ring_radius) continue;
        HitInfo h;
        h.source = HitSource::LampRing;
        h.from = Faction::World;
        h.at = c;
        h.dir = length(d) > 0.0f ? normalized(d) : Vec2{1.0f, 0.0f};
        h.knockback = F.d.her.lamp_ring_speed;
        h.knockback_steps = F.d.her.lamp_ring_steps;
        foe_take_hit(f, F.d.foes, h, F.out.events, F.step);
        rang = true;
    }
    push(F, make_event(CombatEventKind::LampRing, F.step, l.flame, TargetKind::Lamp, lamp, rang ? 1 : 0));
}

void lamps_of_this_step(Fight& F) {
    LaleCombat& her = F.her;
    const std::size_t n = min_of(F.sw.lamps.size(), static_cast<std::size_t>(combat_max_lamps));
    if (!her.lamps_known) {
        // the first fight step: what burns already burned before (a lamp kindled on this very step counts as unlit)
        for (std::size_t i = 0; i < n; ++i) her.lamp_lit_seen[i] = F.sw.lamps[i].lit ? 1u : 0u;
        for (std::int32_t k = 0; k < F.sev.count; ++k) {
            const StrikeEvent& e = F.sev.items[idx(k)];
            if (e.kind != StrikeEventKind::Kindle || e.target != StrikeTargetKind::Port) continue;
            if (e.point < 0 || idx(e.point) >= F.sw.points.size()) continue;
            const std::int32_t lamp = F.sw.points[idx(e.point)].lamp;
            if (lamp >= 0 && idx(lamp) < n) her.lamp_lit_seen[idx(lamp)] = 0u;
        }
        her.lamps_known = true;
    }
    for (std::int32_t k = 0; k < F.sev.count; ++k) {
        const StrikeEvent& e = F.sev.items[idx(k)];
        if (e.kind != StrikeEventKind::Kindle || e.target != StrikeTargetKind::Port) continue;
        if (e.point < 0 || idx(e.point) >= F.sw.points.size()) continue;
        const std::int32_t lamp = F.sw.points[idx(e.point)].lamp;
        if (lamp < 0 || idx(lamp) >= n || !F.sw.lamps[idx(lamp)].lit) continue;
        if (her.lamp_lit_seen[idx(lamp)] != 0u) continue;   // an overwrite of a lit lamp's hour: none of 7
        lamp_lit_by_her(F, lamp);
        her.lamp_lit_seen[idx(lamp)] = 1u;
    }
    for (std::size_t i = 0; i < n; ++i) her.lamp_lit_seen[i] = F.sw.lamps[i].lit ? 1u : 0u;
    // within 2 m of a lit lamp, U opens the forge's page
    if (body_grounded(F.body)) {
        float best = 0.0f;
        for (std::size_t i = 0; i < F.sw.lamps.size(); ++i) {
            const StrikeLamp& l = F.sw.lamps[i];
            if (!l.lit || l.lokum) continue;
            const float dx = std::fabs(l.flame.x - F.body.pos.x);
            const float up = l.flame.y - F.body.pos.y;
            if (dx > F.d.her.forge_radius || up < 0.0f || up > F.d.her.forge_radius + F.bt.p.box_height) continue;
            if (F.out.forge_lamp < 0 || dx < best) {
                F.out.forge_lamp = static_cast<std::int32_t>(i);
                best = dx;
            }
        }
    }
}

// ---- the arena (5.7) ----

// past enter_x going in, and her feet on or near its floor (st_boss arena_entered: a storey above or below never wakes it)
bool entered_arena(const ArenaDef& a, Vec2 feet) { return arena_entered(a, feet); }

void respawn(Fight& F) {
    LaleCombat& her = F.her;
    F.out.respawn = true;
    F.out.respawn_feet = her.checkpoint_feet;
    F.out.fade = 1.0f;
    combat_reset_after_light_out(F.w, F.d);
    her.flames = her.max_flames;
    her.energy = F.d.her.respawn_energy;
    end_move_state(her);
    her.combo = 0;
    her.combo_until = 0;
    her.swing_foes = 0;
    her.swing_breakables = 0;
    her.swing_keeper = false;
    her.parry_extra_left = 0;
    her.crit_ready = false;
    her.held_strike_age = -1;
    her.held_jump_age = -1;
    her.wave_press_age = -1;
    her.focus_drained = 0.0f;
    her.invulnerable_left = 0;
    her.lock_left = 0;
    her.nudge_left = 0;
    her.nudge_per_step = 0.0f;
    her.kick = Vec2{};
    her.kick_age = F.d.her.camera_kick_steps;
    for (std::uint8_t& h : her.lamp_healed) h = 0u;   // each lamp's flames once a life: a new life
    push(F, make_event(CombatEventKind::Respawned, F.step, her.checkpoint_feet, TargetKind::Her, -1, her.flames));
}

}  // namespace combat_detail

// =============================================================================================
// Defaults and the loader
// =============================================================================================

MoveTunings move_defaults() {
    using combat_detail::make_move;
    MoveTunings t;
    // 5.2: startup, active, recovery; box x0..x1 (forward), y0..y1 (up from her feet); damage x the staff's
    MoveTuning c1 = make_move(4, 6, 12, make_facing_box(0.2f, 2.0f, 0.2f, 1.6f), ReachAxis::Forward, 1.0f);
    c1.lunge = 1.2f;                                    // a 1.2 m/s lunge
    MoveTuning c2 = make_move(4, 6, 12, make_facing_box(0.2f, 2.0f, 0.2f, 1.6f), ReachAxis::Forward, 1.0f);
    MoveTuning c3 = make_move(7, 8, 22, make_facing_box(0.0f, 2.4f, 0.0f, 2.0f), ReachAxis::Forward, 1.5f);
    c3.finisher = true;                                 // strong knockback; poise x2; the combo ends
    c3.knockback = 5.0f;                                // [arch] the strong knockback ...
    c3.knockback_steps = 10;                            // [arch]
    c3.poise = 2.0f;
    c3.chain_from = 22;                                 // [arch] the combo ends: the next strike after the recovery
    MoveTuning air = make_move(4, 6, 10, make_facing_box(0.2f, 2.0f, 0.0f, 1.6f), ReachAxis::Forward, 1.0f);
    air.recoil = false;                                 // she recoils on the ground only
    air.ground_hold = false;
    MoveTuning up = make_move(4, 6, 12, make_facing_box(-0.6f, 0.9f, 1.0f, 3.0f), ReachAxis::Up, 1.0f);
    up.recoil = false;                                  // none on an up-slash
    up.chain_from = 6;                                  // [arch]
    MoveTuning pogo = make_move(3, 10, 8, make_facing_box(-0.5f, 0.5f, -1.4f, 0.2f), ReachAxis::Down, 1.0f);
    pogo.recoil = false;                                // a pogo bounces instead
    pogo.ground_hold = false;
    pogo.knockback = 0.0f;                              // [arch] from above: the foe is not thrown sideways
    pogo.chain_from = 8;
    t[0] = c1;
    t[1] = c2;
    t[2] = c3;
    t[3] = air;
    t[4] = up;
    t[5] = pogo;
    return t;
}

const MoveTuning& move_tuning(const MoveTunings& t, StrikeMove m) {
    const std::size_t i = static_cast<std::size_t>(m);
    if (i == 0 || i > strike_move_count) return t[0];
    return t[i - 1];
}

CombatData combat_defaults() {
    CombatData d;
    d.keepers = keeper_defaults();
    return d;
}

bool parse_combat(std::string_view text, CombatData& out, CombatReport& report, std::string_view file_name) {
    report.errors.clear();
    report.warnings.clear();
    json::Value root;
    json::ParseError perr;
    if (!json::parse(text, root, perr)) {
        report.errors.push_back(perr.format(file_name));
        return false;
    }
    json::Diag diag{std::string(file_name)};
    if (!root.is_object()) {
        diag.error(root, "the file must be a JSON object");
        combat_detail::copy_diag(diag, report);
        return false;
    }
    CombatData next = combat_defaults();
    std::vector<KeeperDef> keepers_read;
    std::vector<KeeperDef> guardians_read;
    constexpr std::string_view sections[] = {"her",   "moves",      "hitstop",          "abilities", "foes",      "projectiles",
                                             "loot",  "sparks",     "breakables",       "keeper_framework", "keepers", "guardians"};
    constexpr std::size_t section_count = sizeof(sections) / sizeof(sections[0]);
    std::array<std::uint8_t, section_count> seen = {};
    for (std::size_t m = 0; m < root.size(); ++m) {
        const json::Member& mem = root.member(m);
        for (std::size_t s = 0; s < section_count; ++s) {
            if (sections[s] == mem.key) seen[s] = 1;
        }
        if (mem.key == "version") {
            if (!mem.value.is_number() || mem.value.as_double(0.0) != 1.0) diag.error(mem.value, "version must be 1");
        } else if (mem.key == "about" || mem.key == "lokum") {
            // free text; Lokum's section is st_lokum's (parse_lokum)
        } else if (mem.key == "her") {
            parse_her_tuning(mem.value, next.her, diag);
        } else if (mem.key == "moves") {
            parse_move_tunings(mem.value, next.moves, diag);
        } else if (mem.key == "hitstop") {
            parse_hitstop_tuning(mem.value, next.hitstop, diag);
        } else if (mem.key == "abilities") {
            parse_ability_tuning(mem.value, next.abilities, diag);
        } else if (mem.key == "foes") {
            parse_foe_tunings(mem.value, next.foes, diag);
        } else if (mem.key == "projectiles") {
            parse_projectile_tunings(mem.value, next.projectiles, diag);
        } else if (mem.key == "loot") {
            parse_loot_tuning(mem.value, next.loot, diag);
        } else if (mem.key == "sparks") {
            parse_spark_tuning(mem.value, next.sparks, diag);
        } else if (mem.key == "breakables") {
            parse_breakable_tunings(mem.value, next.breakables, diag);
        } else if (mem.key == "keeper_framework") {
            parse_keeper_framework(mem.value, next.keeper_framework, diag);
        } else if (mem.key == "keepers") {
            parse_keeper_defs(mem.value, KeeperKind::Keeper, keepers_read, diag);
        } else if (mem.key == "guardians") {
            parse_keeper_defs(mem.value, KeeperKind::Guardian, guardians_read, diag);
        } else {
            diag.error(mem.value, cat({"unknown top-level key '", mem.key, "'"}));
        }
    }
    for (std::size_t s = 0; s < section_count; ++s) {
        if (seen[s] == 0) diag.warn(root, cat({"\"", sections[s], "\" is missing (compiled defaults used)"}));
    }
    combat_detail::replace_kind(next.keepers, KeeperKind::Keeper, keepers_read);
    combat_detail::replace_kind(next.keepers, KeeperKind::Guardian, guardians_read);
    combat_detail::copy_diag(diag, report);
    if (!report.ok()) return false;
    next.source_hash = combat_detail::text_hash(text);
    out = next;
    return true;
}

namespace combat_detail {

// One list of fields per tuning: R is TuningReader (the loader) or TuningFields (the diff).
template <typename R>
void fields_her(R& r, HerTuning& o) {
    r.steps("flames", o.flames, 1, 99);
    r.steps("hit_cost", o.hit_cost, 0, 99);
    r.steps("heavy_hit_cost", o.heavy_hit_cost, 0, 99);
    r.num("hurt_knockback_x", o.hurt_knockback_x, 0.0f, 50.0f);
    r.num("hurt_knockback_y", o.hurt_knockback_y, 0.0f, 50.0f);
    r.steps("hurt_lock_steps", o.hurt_lock_steps, 0, 600);
    r.steps("hurt_invulnerable_steps", o.hurt_invulnerable_steps, 0, 12000);
    r.steps("flicker_steps", o.flicker_steps, 1, 120);
    r.steps("kneel_steps", o.kneel_steps, 0, 12000);
    r.steps("fade_steps", o.fade_steps, 1, 12000);
    r.num("respawn_energy", o.respawn_energy, 0.0f, 10000.0f);
    r.num("energy_max", o.energy_max, 1.0f, 10000.0f);
    r.num("energy_per_hit", o.energy_per_hit, 0.0f, 10000.0f);
    r.num("energy_per_parry", o.energy_per_parry, 0.0f, 10000.0f);
    r.num("energy_per_shell_hit", o.energy_per_shell_hit, 0.0f, 10000.0f);
    r.num("energy_per_reflect", o.energy_per_reflect, 0.0f, 10000.0f);
    r.num("focus_cost", o.focus_cost, 0.0f, 10000.0f);
    r.steps("focus_steps", o.focus_steps, 1, 12000);
    r.steps("focus_flames", o.focus_flames, 0, 99);
    r.num("wave_cost", o.wave_cost, 0.0f, 10000.0f);
    r.steps("wave_startup_steps", o.wave_startup_steps, 1, 600);
    r.steps("wave_recovery_steps", o.wave_recovery_steps, 0, 600);
    r.num("wave_damage_mult", o.wave_damage_mult, 0.0f, 100.0f);
    r.num("wave_slide_back", o.wave_slide_back, 0.0f, 10.0f);
    r.steps("wave_slide_steps", o.wave_slide_steps, 1, 600);
    r.vec2("wave_offset", o.wave_offset, -10.0f, 10.0f);
    r.num("ground_speed_hold", o.ground_speed_hold, 0.0f, 1.0f);
    r.num("recoil_distance", o.recoil_distance, 0.0f, 10.0f);
    r.steps("recoil_steps", o.recoil_steps, 1, 600);
    r.num("camera_kick", o.camera_kick, 0.0f, 5.0f);
    r.steps("camera_kick_steps", o.camera_kick_steps, 1, 600);
    r.steps("slash_steps", o.slash_steps, 1, 600);
    r.steps("combo_window_steps", o.combo_window_steps, 0, 600);
    r.num("pogo_bounce_apex", o.pogo_bounce_apex, 0.0f, 10.0f);
    r.num("armour_push_back", o.armour_push_back, 0.0f, 10.0f);
    r.steps("armour_push_steps", o.armour_push_steps, 1, 600);
    r.steps("parry_window_steps", o.parry_window_steps, 0, 600);
    r.num("reflect_speed_mult", o.reflect_speed_mult, 0.0f, 10.0f);
    r.steps("lamp_flames", o.lamp_flames, 0, 99);
    r.num("lamp_ring_radius", o.lamp_ring_radius, 0.0f, 50.0f);
    r.num("lamp_ring_speed", o.lamp_ring_speed, 0.0f, 50.0f);
    r.steps("lamp_ring_steps", o.lamp_ring_steps, 0, 600);
    r.num("forge_radius", o.forge_radius, 0.0f, 50.0f);
    r.vec2("checkpoint_offset", o.checkpoint_offset, -10.0f, 10.0f);
}

constexpr std::string_view reach_keys[] = {"forward", "up", "down"};

template <typename R>
void fields_move(R& r, MoveTuning& t) {
    r.steps("startup", t.startup, 1, 600);
    r.steps("active", t.active, 1, 600);
    r.steps("recovery", t.recovery, 0, 600);
    r.box("box", t.box, -20.0f, 20.0f);
    std::int32_t reach = static_cast<std::int32_t>(t.reach);
    r.choice("reach", reach_keys, 3, reach);
    t.reach = static_cast<ReachAxis>(clamp_of(reach, 0, 2));
    r.num("damage", t.damage, 0.0f, 100.0f);
    r.num("lunge", t.lunge, 0.0f, 50.0f);
    r.num("knockback", t.knockback, 0.0f, 50.0f);
    r.steps("knockback_steps", t.knockback_steps, 0, 600);
    r.num("poise", t.poise, 0.0f, 100.0f);
    r.flag("finisher", t.finisher);
    r.flag("recoil", t.recoil);
    r.flag("ground_hold", t.ground_hold);
    r.steps("chain_from", t.chain_from, 0, 600);
}

template <typename R>
void fields_hitstop(R& r, HitstopTuning& o) {
    r.steps("hit", o.hit, 0, 120);
    r.steps("finisher", o.finisher, 0, 120);
    r.steps("kill", o.kill, 0, 120);
    r.steps("parry", o.parry, 0, 120);
    r.steps("stagger", o.stagger, 0, 120);
    r.steps("reflect", o.reflect, 0, 120);
    r.steps("hurt", o.hurt, 0, 120);
    r.steps("golden", o.golden, 0, 120);
    r.steps("pogo", o.pogo, 0, 120);
    r.steps("fight_repeat_window", o.fight_repeat_window, 0, 600);
    r.steps("fight_many_window", o.fight_many_window, 0, 600);
    r.steps("fight_many_count", o.fight_many_count, 1, feel_hitstop_many_count_max);
    r.steps("fight_cap", o.fight_cap, 0, 600);
    r.steps("fight_cap_window", o.fight_cap_window, 1, feedback_history_steps);
}

template <typename R>
void fields_ability(R& r, AbilityTuning& o) {
    r.num("ember_dash_damage", o.ember_dash_damage, 0.0f, 100.0f);
    r.steps("ember_dash_stun_steps", o.ember_dash_stun_steps, 0, 12000);
    r.flag("ember_dash_invulnerable", o.ember_dash_invulnerable);
    r.num("slam_speed", o.slam_speed, 0.0f, 100.0f);
    r.num("slam_damage", o.slam_damage, 0.0f, 100.0f);
    r.num("slam_radius", o.slam_radius, 0.0f, 50.0f);
    r.num("echo_damage", o.echo_damage, 0.0f, 100.0f);
    r.num("echo_range", o.echo_range, 0.0f, 100.0f);
    r.num("echo_speed", o.echo_speed, 0.1f, 100.0f);
    r.steps("slow_within_steps", o.slow_within_steps, 0, 600);
    r.steps("slow_rate_tenths", o.slow_rate_tenths, 1, 10);
    r.steps("slow_steps", o.slow_steps, 0, 12000);
}

template <typename T, typename F>
void diff_object(std::string& out, const T& a, const T& b, std::string_view where, F fields) {
    TuningFields fa(where);
    TuningFields fb(where);
    T ca = a;
    T cb = b;
    fields(fa, ca);
    fields(fb, cb);
    out += tuning_fields_diff(fa, fb);
}

}  // namespace combat_detail

bool parse_her_tuning(const json::Value& v, HerTuning& out, json::Diag& diag) {
    const std::size_t before = diag.errors().size();
    TuningReader r(v, diag, "her");
    if (!r.valid()) return false;
    combat_detail::fields_her(r, out);
    r.finish();
    return diag.errors().size() == before;
}

bool parse_move_tunings(const json::Value& v, MoveTunings& out, json::Diag& diag) {
    const std::size_t before = diag.errors().size();
    TuningReader r(v, diag, "moves");
    if (!r.valid()) return false;
    for (std::size_t i = 0; i < strike_move_count; ++i) {
        const std::string_view key = strike_move_name(static_cast<StrikeMove>(i + 1));
        const json::Value* x = r.member(key);
        if (x == nullptr) continue;
        TuningReader m(*x, diag, cat({"moves.", key}));
        if (!m.valid()) continue;
        combat_detail::fields_move(m, out[i]);
        m.finish();
    }
    r.finish();
    return diag.errors().size() == before;
}

bool parse_hitstop_tuning(const json::Value& v, HitstopTuning& out, json::Diag& diag) {
    const std::size_t before = diag.errors().size();
    TuningReader r(v, diag, "hitstop");
    if (!r.valid()) return false;
    combat_detail::fields_hitstop(r, out);
    r.finish();
    // REWORK 15.12: even values only (the feedback's Reduced setting halves them)
    const std::int32_t evens[] = {out.hit, out.finisher, out.kill, out.parry, out.stagger, out.reflect, out.hurt, out.golden, out.pogo};
    for (const std::int32_t e : evens) {
        if (e % 2 != 0) {
            diag.error(v, "hitstop: every freeze must be an even number of steps (hit, finisher, kill, parry, stagger, reflect, hurt, golden, pogo)");
            break;
        }
    }
    return diag.errors().size() == before;
}

bool parse_ability_tuning(const json::Value& v, AbilityTuning& out, json::Diag& diag) {
    const std::size_t before = diag.errors().size();
    TuningReader r(v, diag, "abilities");
    if (!r.valid()) return false;
    combat_detail::fields_ability(r, out);
    r.finish();
    return diag.errors().size() == before;
}

std::string combat_data_diff(const CombatData& a, const CombatData& b) {
    using namespace combat_detail;
    std::string out;
    diff_object(out, a.her, b.her, "her", [](auto& x, HerTuning& o) { fields_her(x, o); });
    for (std::size_t i = 0; i < strike_move_count; ++i) {
        diff_object(out, a.moves[i], b.moves[i], cat({"moves.", strike_move_name(static_cast<StrikeMove>(i + 1))}),
                    [](auto& x, MoveTuning& o) { fields_move(x, o); });
    }
    diff_object(out, a.hitstop, b.hitstop, "hitstop", [](auto& x, HitstopTuning& o) { fields_hitstop(x, o); });
    diff_object(out, a.abilities, b.abilities, "abilities", [](auto& x, AbilityTuning& o) { fields_ability(x, o); });
    out += foe_data_diff(a.foes, b.foes, a.projectiles, b.projectiles, a.loot, b.loot, a.sparks, b.sparks, a.breakables, b.breakables);
    return out;
}

std::int32_t find_keeper(const CombatData& d, std::string_view id) {
    for (std::size_t i = 0; i < d.keepers.size(); ++i) {
        if (d.keepers[i].id == id) return static_cast<std::int32_t>(i);
    }
    return -1;
}

CombatMods combat_base_mods(const CombatData& d) {
    CombatMods m;
    m.max_flames = d.her.flames;
    m.focus_steps = d.her.focus_steps;
    m.draw_radius = d.sparks.draw_radius;
    return m;
}

bool parse_combat_layout(const json::Value& v, CombatLayout& out, json::Diag& diag) {
    const std::size_t before = diag.errors().size();
    json::Fields root(v, diag, "combat");
    if (!root.valid()) return false;
    CombatLayout next;
    if (const json::Value* foes = root.opt("foes")) {
        if (!foes->is_array()) diag.error(*foes, "combat.foes must be an array");
        for (std::size_t i = 0; foes->is_array() && i < foes->size(); ++i) {
            json::Fields f(foes->at(i), diag, "combat.foes[]");
            if (!f.valid()) continue;
            FoeSpawn s;
            s.id = f.id("id", true);
            const std::string kind = f.req_str("kind");
            if (!foe_kind_from_key(kind, s.kind) && f.has("kind")) {
                diag.error(foes->at(i), cat({"combat.foes[].kind must be moth, beetle or crow (got '", kind, "')"}));
            }
            float at[2] = {0.0f, 0.0f};
            if (f.floats("at", at, 2, true)) s.home = Vec2{at[0], at[1]};
            s.elder = f.flag("elder", false);
            float patrol[2] = {0.0f, 0.0f};
            if (f.floats("patrol", patrol, 2, false)) {
                s.patrol_lo = min_of(patrol[0], patrol[1]);
                s.patrol_hi = max_of(patrol[0], patrol[1]);
            }
            if (const json::Value* h = f.opt("hour")) {
                if (!h->is_string() || !parse_hour_min(h->as_string(), s.hour_min)) diag.error(*h, "combat.foes[].hour must be \"HH:MM\"");
            }
            s.fragment = f.flag("fragment", false);
            s.pair = f.int32("pair", -1);
            s.health = f.num("health", 0.0f);
            if (s.health < 0.0f) diag.error(foes->at(i), "combat.foes[].health must not be negative");
            f.finish();
            next.foes.push_back(s);
        }
    }
    if (const json::Value* list = root.opt("breakables")) {
        if (!list->is_array()) diag.error(*list, "combat.breakables must be an array");
        for (std::size_t i = 0; list->is_array() && i < list->size(); ++i) {
            json::Fields f(list->at(i), diag, "combat.breakables[]");
            if (!f.valid()) continue;
            BreakableSpawn s;
            s.id = f.id("id", true);
            const std::string kind = f.req_str("kind");
            if (!breakable_kind_from_key(kind, s.kind) && f.has("kind")) {
                diag.error(list->at(i), cat({"combat.breakables[].kind must be crate, niche or cracked_floor (got '", kind, "')"}));
            }
            float at[2] = {0.0f, 0.0f};
            if (f.floats("at", at, 2, true)) s.at = Vec2{at[0], at[1]};
            float size[2] = {0.0f, 0.0f};
            if (f.floats("size", size, 2, false)) s.size = Vec2{size[0], size[1]};
            s.loot = f.int32("loot", -1);
            if (const json::Value* c = f.opt("charm")) {
                CharmId charm = CharmId::QuickMainspring;
                if (!c->is_string() || !charm_from_key(c->as_string(), charm)) {
                    diag.error(*c, "combat.breakables[].charm must be a charm key (quick_mainspring, mirror_gear, ember_cloak, "
                                   "heavy_hammer, spark_magnet, last_breath_bell)");
                } else {
                    s.charm = static_cast<std::int32_t>(charm);
                }
            }
            s.asset = f.id("asset", false);   // the view's piece (presentation only: never hashed)
            f.finish();
            next.breakables.push_back(s);
        }
    }
    if (const json::Value* list = root.opt("hazards")) {
        if (!list->is_array()) diag.error(*list, "combat.hazards must be an array");
        for (std::size_t i = 0; list->is_array() && i < list->size(); ++i) {
            json::Fields f(list->at(i), diag, "combat.hazards[]");
            if (!f.valid()) continue;
            HazardSpawn s;
            s.id = f.id("id", true);
            float lo[2] = {0.0f, 0.0f};
            float hi[2] = {0.0f, 0.0f};
            const bool a = f.floats("min", lo, 2, true);
            const bool b = f.floats("max", hi, 2, true);
            if (a && b) s.box = make_box(lo[0], lo[1], hi[0], hi[1]);
            s.damage = f.num("damage", 1.0f);
            s.pogoable = f.flag("pogo", true);
            f.finish();
            next.hazards.push_back(s);
        }
    }
    if (const json::Value* list = root.opt("bulbs")) {
        if (!list->is_array()) diag.error(*list, "combat.bulbs must be an array");
        for (std::size_t i = 0; list->is_array() && i < list->size(); ++i) {
            json::Fields f(list->at(i), diag, "combat.bulbs[]");
            if (!f.valid()) continue;
            BulbSpawn s;
            s.id = f.id("id", true);
            float at[2] = {0.0f, 0.0f};
            if (f.floats("at", at, 2, true)) s.at = Vec2{at[0], at[1]};
            s.radius = f.num("radius", s.radius);
            f.finish();
            next.bulbs.push_back(s);
        }
    }
    if (const json::Value* arena = root.opt("arena")) {
        json::Fields f(*arena, diag, "combat.arena");
        if (f.valid()) {
            next.has_arena = true;
            ArenaDef& a = next.arena;
            a.keeper = f.id("keeper", true);
            const float x0 = f.req_num("x0");
            const float x1 = f.req_num("x1");
            a.x0 = min_of(x0, x1);
            a.x1 = max_of(x0, x1);
            a.floor_y = f.num("floor_y", 0.0f);
            a.enter_x = f.num("enter_x", a.x0 + 1.0f);
            // her feet's height band for the start (a chapter with storeys); either end alone keeps the other's default
            if (f.has("enter_y0") || f.has("enter_y1")) {
                a.has_enter_y = true;
                a.enter_y0 = f.num("enter_y0", a.floor_y - arena_enter_reach_y);
                a.enter_y1 = f.num("enter_y1", a.floor_y + arena_enter_reach_y);
                if (!(a.enter_y0 < a.enter_y1)) diag.error(*arena, "combat.arena.enter_y0 must lie below enter_y1");
            }
            float home[2] = {0.5f * (a.x0 + a.x1), a.floor_y};
            if (f.floats("home", home, 2, false)) a.keeper_home = Vec2{home[0], home[1]};
            a.keeper_home = Vec2{home[0], home[1]};
            if (const json::Value* req = f.opt("requires")) {
                AbilityId ab = AbilityId::EmberDash;
                if (!req->is_string() || !ability_from_key(req->as_string(), ab)) {
                    diag.error(*req, "combat.arena.requires must be an ability key (ember_dash, sun_slam, echo_cut, slow_parry, seal)");
                } else {
                    a.requires_ability = static_cast<std::int32_t>(ab);
                }
            }
            if (const json::Value* ups = f.opt("updrafts")) {
                if (!ups->is_array()) diag.error(*ups, "combat.arena.updrafts must be an array");
                for (std::size_t i = 0; ups->is_array() && i < ups->size(); ++i) {
                    json::Fields u(ups->at(i), diag, "combat.arena.updrafts[]");
                    if (!u.valid()) continue;
                    ArenaUpdraft d;
                    d.x0 = u.req_num("x0");
                    d.x1 = u.req_num("x1");
                    d.top_y = u.req_num("top_y");
                    d.up_speed = u.num("up_speed", d.up_speed);
                    d.accel = u.num("accel", d.accel);
                    u.finish();
                    a.updrafts.push_back(d);
                }
            }
            if (a.enter_x < a.x0 || a.enter_x > a.x1) diag.error(*arena, "combat.arena.enter_x must lie between x0 and x1");
            f.finish();
        }
    }
    root.finish();
    if (diag.errors().size() != before) return false;
    out = next;
    return true;
}

// =============================================================================================
// The world
// =============================================================================================

void combat_build(CombatWorld& w, const CombatData& d, const CombatLayout& layout, std::uint64_t seed) {
    w = CombatWorld{};
    w.seed = seed;
    w.rng.seed(seed, 0x636f6d62ull);   // "comb"
    w.layout = layout;
    combat_detail::place_foes(w, d);
    const std::int32_t nb = min_of(static_cast<std::int32_t>(layout.breakables.size()), combat_max_breakables);
    for (std::int32_t i = 0; i < nb; ++i) {
        breakable_init(w.breakables[static_cast<std::size_t>(i)], layout.breakables[static_cast<std::size_t>(i)], i, d.breakables,
                       d.loot, w.rng);
    }
    w.breakable_count = nb;
    const std::int32_t nh = min_of(static_cast<std::int32_t>(layout.hazards.size()), combat_max_hazards);
    for (std::int32_t i = 0; i < nh; ++i) {
        const HazardSpawn& s = layout.hazards[static_cast<std::size_t>(i)];
        Hazard& h = w.hazards[static_cast<std::size_t>(i)];
        h.used = true;
        h.layout_index = i;
        h.box = s.box;
        h.damage = s.damage;
        h.pogoable = s.pogoable;
    }
    w.hazard_count = nh;
    const std::int32_t nl = min_of(static_cast<std::int32_t>(layout.bulbs.size()), combat_max_bulbs);
    for (std::int32_t i = 0; i < nl; ++i) {
        const BulbSpawn& s = layout.bulbs[static_cast<std::size_t>(i)];
        PogoBulb& b = w.bulbs[static_cast<std::size_t>(i)];
        b.used = true;
        b.layout_index = i;
        b.at = s.at;
        b.radius = s.radius;
    }
    w.bulb_count = nl;
    w.keeper = KeeperState{};
    if (layout.has_arena) w.keeper.def = find_keeper(d, layout.arena.keeper);
}

void combat_reset_after_light_out(CombatWorld& w, const CombatData& d) {
    combat_detail::place_foes(w, d);
    for (Projectile& p : w.projectiles) p = Projectile{};
    for (Spark& s : w.sparks) s = Spark{};
    if (w.keeper.def >= 0 && static_cast<std::size_t>(w.keeper.def) < d.keepers.size() && !keeper_defeated(w.keeper)) {
        CombatEvents ignored;
        keeper_reset(w.keeper, d.keepers[static_cast<std::size_t>(w.keeper.def)], ignored, w.step);
    }
    w.slow_left = 0;
    w.slow_acc = 0;
    w.engaged = false;
    w.foe_blow_met = {};
    w.keeper_blow_met = -1;
    w.copy_blow_met = -1;
}

void init_lale_combat(LaleCombat& her, const CombatData& d, const CombatMods& m, Vec2 checkpoint_feet) {
    her = LaleCombat{};
    her.max_flames = m.max_flames;
    her.flames = m.max_flames;
    her.energy = 0.0f;
    her.checkpoint_feet = checkpoint_feet;
    her.kick_age = d.her.camera_kick_steps;
}

void CombatOut::clear() { *this = CombatOut{}; }

// =============================================================================================
// The step
// =============================================================================================

void combat_before_body(LaleCombat& her, const CombatData& d, const CombatMods& m, const CombatInput& in, BodyInput& body_in,
                        BodyMotion& body, const BodyTuning& bt, StrikeState& strike) {
    using combat_detail::event_bit;
    const std::uint32_t next_step = body.step + 1u;
    // her buffers age as the body's do
    if (her.held_strike_age >= 0 && ++her.held_strike_age > bt.p.strike_buffer_steps) her.held_strike_age = -1;
    if (her.held_jump_age >= 0 && ++her.held_jump_age > bt.p.jump_buffer_steps) her.held_jump_age = -1;
    if (her.wave_press_age >= 0 && ++her.wave_press_age > bt.p.strike_buffer_steps) her.wave_press_age = -1;
    if (in.wave_pressed) her.wave_press_age = 0;
    if (body_in.strike_pressed) her.strike_press_step = next_step;
    // 5.1 focus: moving, striking, jumping, a dash or letting F go breaks it (what was drained is lost)
    if (her.act == HerAct::Focus) {
        const bool breaks = body_in.move != 0.0f || body_in.strike_pressed || body_in.jump_pressed || in.dash_pressed ||
                            in.wave_pressed || !in.focus_held || !body_grounded(body);
        if (breaks) {
            combat_detail::end_move_state(her);
            her.focus_drained = 0.0f;
            her.pending |= event_bit(CombatEventKind::FocusBroken);
        }
    }
    // REWORK 4: the recovery of any strike is cancelled by a jump from its first step (the pogo's too)
    if (her.act == HerAct::Strike && her.move == StrikeMove::Pogo && her.swing_bounced && body_in.jump_pressed) {
        combat_detail::end_move_state(her);
    }
    // 10 II Gunes Cakilmasi: S + Space in the air (her jump press is the slam's: no double jump)
    const bool in_recovery = her.act == HerAct::Strike && her.move != StrikeMove::None &&
                             her.act_steps > her.move_t.startup + her.move_t.active;
    if (mods_have(m, AbilityId::SunSlam) && body.phase == BodyPhase::Airborne && in.down && body_in.jump_pressed &&
        (her.act == HerAct::Free || in_recovery)) {
        combat_interrupt_strike(strike);
        combat_detail::end_move_state(her);
        her.act = HerAct::Slam;
        her.act_steps = 0;
        her.slam_from_y = body.pos.y;
        her.pending |= event_bit(CombatEventKind::SlamBegan);
        body_in.jump_pressed = false;
        body_in.jump_held = false;
    }
    // presses wait while a fight act is busy (the body's buffered ones too), and come back on the first free step
    const bool hold_strike = combat_detail::holds_strike(her);
    const bool hold_jump = combat_detail::holds_jump(her);
    if (hold_strike) {
        if (body_in.strike_pressed) her.held_strike_age = 0;
        if (strike_buffered(body, bt)) {
            her.held_strike_age = her.held_strike_age >= 0 ? min_of(her.held_strike_age, body.strike_buffer_age)
                                                           : body.strike_buffer_age;
            consume_strike_buffer(body);
        }
        body_in.strike_pressed = false;
        body_in.strike_held = false;
    } else if (her.held_strike_age >= 0) {
        body_in.strike_pressed = true;
        body_in.strike_held = true;
        her.held_strike_age = -1;
    }
    if (hold_jump) {
        if (body_in.jump_pressed) her.held_jump_age = 0;
        if (jump_buffered(body, bt)) {
            her.held_jump_age = her.held_jump_age >= 0 ? min_of(her.held_jump_age, body.jump_buffer_age) : body.jump_buffer_age;
            body.jump_buffer_age = -1;
        }
        body_in.jump_pressed = false;
    } else if (her.held_jump_age >= 0) {
        body_in.jump_pressed = true;
        her.held_jump_age = -1;
    }
    // control locks (5.1 the hurt's 30 steps and her light out; focus kneels; the wave holds her; the slam falls)
    if (combat_detail::controls_locked(her)) {
        body_in.move = 0.0f;
        body_in.down = false;
        body_in.cap_pressed = false;
        body_in.cap_held = false;
    }
    if (her.act == HerAct::Slam) {
        body.vel = Vec2{0.0f, -d.abilities.slam_speed};
        body.arc = ArcKind::Fixed;
    }
}

bool combat_dash_allowed(const LaleCombat& her) {
    switch (her.act) {
        case HerAct::Free:
        case HerAct::Dash:
            return true;
        case HerAct::Strike:
            // its recovery may be cancelled from its first step (4); its startup and active may not
            return her.move != StrikeMove::None && her.act_steps > her.move_t.startup + her.move_t.active;
        case HerAct::Focus:
        case HerAct::Wave:
        case HerAct::Slam:
        case HerAct::Hurt:
        case HerAct::LightOut:
            return false;
    }
    return false;
}

void hold_combat(LaleCombat& her, const CombatInput& in, BodyInput& body_in) {
    using combat_detail::event_bit;
    if (in.wave_pressed) her.wave_press_age = 0;
    if (body_in.strike_pressed) her.strike_press_step = her.step + 1u;
    if (her.act == HerAct::Focus && (body_in.strike_pressed || body_in.jump_pressed || in.dash_pressed)) {
        combat_detail::end_move_state(her);
        her.focus_drained = 0.0f;
        her.pending |= event_bit(CombatEventKind::FocusBroken);
    }
    if (combat_detail::holds_strike(her) && body_in.strike_pressed) {
        her.held_strike_age = 0;
        body_in.strike_pressed = false;
        body_in.strike_held = false;
    }
    if (combat_detail::holds_jump(her) && body_in.jump_pressed) {
        her.held_jump_age = 0;
        body_in.jump_pressed = false;
    }
}

void combat_after_body(LaleCombat& her, const CombatData& d, BodyMotion& body, const BodyTuning& bt,
                       const BodyEvents& body_events, StrikeState& strike, const DashView& dash) {
    using combat_detail::event_bit;
    (void)d;
    (void)bt;
    (void)body_events;
    her.step = body.step;
    if (dash.began) {
        // a dash begun puts st_strike's sweep away (its run cap would clamp the dash) and ends her move
        if (her.act == HerAct::Strike) combat_interrupt_strike(strike);
        combat_detail::end_move_state(her);
        her.act = HerAct::Dash;
        her.dash_dir = dash.dir < 0 ? -1 : 1;
        her.dash_singed = 0;
        her.pending |= event_bit(CombatEventKind::DashBegan);
    } else if (dash.active && her.act == HerAct::Free) {
        her.act = HerAct::Dash;
        her.dash_dir = dash.dir < 0 ? -1 : 1;
    }
    if (her.act == HerAct::Dash) {
        ++her.act_steps;
        if (dash.ended || !dash.active) {
            combat_detail::end_move_state(her);
            her.pending |= event_bit(CombatEventKind::DashEnded);
        }
    }
    // her facing held to the move's during its startup and active (the step about to run is act_steps + 1)
    if (her.act == HerAct::Strike && combat_detail::sweep_move(her.move) &&
        her.act_steps + 1 <= her.move_t.startup + her.move_t.active) {
        body.facing = her.move_facing;
    }
    if (her.act == HerAct::Wave) body.facing = her.move_facing;
}

void step_combat(CombatWorld& w, LaleCombat& her, const CombatData& d, const CombatMods& m, CombatStepIo& io, CombatOut& out) {
    using combat_detail::idx;
    using combat_detail::make_event;
    using combat_detail::slot_bit;
    out.clear();
    if (io.body == nullptr || io.body_tuning == nullptr || io.collision == nullptr || io.strike == nullptr ||
        io.strike_world == nullptr || io.strike_numbers == nullptr || io.body_events == nullptr || io.strike_events == nullptr) {
        return;
    }
    combat_detail::Fight F{w,
                           her,
                           d,
                           m,
                           io,
                           out,
                           *io.body,
                           *io.body_tuning,
                           *io.collision,
                           *io.strike,
                           *io.strike_world,
                           *io.body_events,
                           *io.strike_events,
                           terrain_of(*io.collision, *io.body_tuning),
                           io.body->step,
                           !body_grounded(*io.body)};
    BodyMotion& body = F.body;
    her.step = body.step;
    w.step = body.step;
    // the forge may have changed her vessel since the last step: a larger vessel comes with its new flames lit
    // (builder 3's reading: a bought flame is had at once), a smaller one (a test, a replay's gear) keeps what fits
    if (her.max_flames != m.max_flames) {
        const std::int32_t grown = max_of(0, m.max_flames - her.max_flames);
        her.max_flames = max_of(1, m.max_flames);
        her.flames = min_of(her.flames + grown, her.max_flames);
    }
    // what happened before or right after the body moved
    constexpr CombatEventKind pendings[] = {CombatEventKind::FocusBroken, CombatEventKind::SlamBegan, CombatEventKind::DashBegan,
                                            CombatEventKind::DashEnded};
    for (const CombatEventKind k : pendings) {
        if ((her.pending & combat_detail::event_bit(k)) == 0u) continue;
        CombatEvent e = make_event(k, F.step, body.pos, TargetKind::Her, -1, 0);
        if (k == CombatEventKind::DashBegan) e.dir = Vec2{static_cast<float>(her.dash_dir), 0.0f};
        e.airborne = F.airborne;
        combat_detail::push(F, e);
    }
    her.pending = 0;

    // ---- 0. the world's pace (10 IV 05:17 Agir Cekim: foes, projectiles and the keeper step on 3 of 10 steps) ----
    bool world_runs = true;
    if (w.slow_left > 0) {
        w.slow_acc += d.abilities.slow_rate_tenths;
        if (w.slow_acc >= 10) {
            w.slow_acc -= 10;
        } else {
            world_runs = false;
        }
        if (--w.slow_left <= 0) {
            w.slow_left = 0;
            w.slow_acc = 0;
            combat_detail::push(F, make_event(CombatEventKind::SlowEnded, F.step, body.pos, TargetKind::Her, -1, 0));
        }
    }

    // ---- 1. her timers ----
    if (her.invulnerable_left > 0) --her.invulnerable_left;
    if (her.act == HerAct::Hurt) {
        ++her.act_steps;
        if (--her.lock_left <= 0) {
            her.lock_left = 0;
            combat_detail::end_move_state(her);
        }
    }

    // ---- 2. her move follows st_strike's sweep (one press, one swing; arch 4.3) and its down strike (4.4) ----
    {
        StrikeState& strike = F.strike;
        const bool sweep_now = strike.phase == StrikePhase::Sweep;
        const bool sweep_began = sweep_now && strike.phase_steps == 1;
        if (her.act == HerAct::Strike && combat_detail::sweep_move(her.move)) {
            if (!sweep_now || sweep_began) {
                combat_detail::end_move(F);
            } else {
                her.act_steps = strike.phase_steps;
                const std::int32_t act_end = her.move_t.startup + her.move_t.active;
                if (her.act_steps == act_end + 1) {
                    her.parry_extra_left = m.parry_window_add;   // 8.3 Ayna Dislisi: her box parries 4 steps longer
                } else if (her.parry_extra_left > 0 && her.act_steps > act_end + 1) {
                    --her.parry_extra_left;
                }
            }
        }
        if (sweep_began && her.act == HerAct::Free) {
            combat_detail::begin_move(F, choose_move(her, strike.sweep_air, io.input.up, her.strike_press_step));
            // 10 III Yanki Kesmesi is sent on the finisher's first active step (below)
        }
        const bool seeking = strike.phase == StrikePhase::Plant && strike.latched < 0 && body.phase == BodyPhase::Airborne;
        if (seeking) {
            if (her.act == HerAct::Free) combat_detail::begin_move(F, StrikeMove::Pogo);
            if (her.act == HerAct::Strike && her.move == StrikeMove::Pogo && !her.swing_bounced) {
                her.act_steps = strike.phase_steps;
                her.down_steps = strike.phase_steps;
            }
        } else if (her.act == HerAct::Strike && her.move == StrikeMove::Pogo && !her.swing_bounced) {
            // the window ended with neither (she fell, she landed) or st_strike latched iron: the plant, as today
            combat_detail::end_move_state(her);
        }
        if (her.act == HerAct::Strike && her.move == StrikeMove::Pogo && !her.swing_bounced && seeking &&
            her.act_steps > her.move_t.startup) {
            if (down_strike_now(w, d, F.sw, io.allies, body, her.move_facing, *io.strike_numbers, her.move_t) == DownStrike::Pogo) {
                combat_detail::do_pogo(F);
            }
        } else if (her.act == HerAct::Strike && her.move == StrikeMove::Pogo && her.swing_bounced) {
            // the pogo's recovery (the plant is put away; the fight counts it)
            if (++her.act_steps > her.move_t.startup + her.move_t.active + her.move_t.recovery) combat_detail::end_move_state(her);
        }
    }

    // ---- 3. her acts ----
    if (her.act == HerAct::Focus) {
        ++her.act_steps;
        const std::int32_t n = max_of(1, m.focus_steps);
        const float target = d.her.focus_cost * static_cast<float>(min_of(her.act_steps, n)) / static_cast<float>(n);
        her.energy = max_of(0.0f, her.energy - (target - her.focus_drained));
        her.focus_drained = target;
        if (her.act_steps >= n) {
            her.flames = min_of(her.max_flames, her.flames + d.her.focus_flames);
            combat_detail::push(F, make_event(CombatEventKind::FocusHealed, F.step, body.pos, TargetKind::Her, -1, her.flames));
            her.focus_drained = 0.0f;
            her.act_steps = 0;
            if (!(io.input.focus_held && her.energy >= d.her.focus_cost && her.flames < her.max_flames)) {
                combat_detail::end_move_state(her);
            } else {
                combat_detail::push(F, make_event(CombatEventKind::FocusBegan, F.step, body.pos, TargetKind::Her, -1, 0));
            }
        }
    } else if (her.act == HerAct::Wave) {
        ++her.act_steps;
        if (her.act_steps == d.her.wave_startup_steps) {
            const ProjectileTuning& k = d.projectiles.kinds[static_cast<std::size_t>(ProjectileKind::SunWave)];
            ProjectileSpawn s;
            s.kind = ProjectileKind::SunWave;
            s.faction = Faction::Lale;
            s.pos = Vec2{body.pos.x + static_cast<float>(her.move_facing) * d.her.wave_offset.x,
                         body.pos.y + d.her.wave_offset.y + k.half.y};
            s.vel = Vec2{static_cast<float>(her.move_facing) * k.speed, 0.0f};
            s.source_kind = TargetKind::Her;
            float dmg = m.staff_damage * d.her.wave_damage_mult;
            if (m.last_breath && her.flames <= m.last_breath_flames) dmg *= m.last_breath_mult;
            s.damage = dmg;
            const std::int32_t slot = combat_detail::spawn_projectile(F, s);
            combat_detail::push(F, make_event(CombatEventKind::WaveCast, F.step, s.pos, TargetKind::Projectile, slot, 0));
            if (!F.airborne) {
                combat_detail::nudge(her, -static_cast<float>(her.move_facing) * d.her.wave_slide_back, d.her.wave_slide_steps);
            }
        }
        if (her.act_steps >= d.her.wave_startup_steps + d.her.wave_recovery_steps) combat_detail::end_move_state(her);
    } else if (her.act == HerAct::Slam) {
        ++her.act_steps;
        if (body_grounded(body)) {
            // the landing throws a shock (2 damage within 2.5 m) and breaks cracked floors
            combat_detail::push(F, make_event(CombatEventKind::SlamLanded, F.step, body.pos, TargetKind::Her, -1, 0));
            const float r = d.abilities.slam_radius;
            float dmg = d.abilities.slam_damage;
            if (m.last_breath && her.flames <= m.last_breath_flames) dmg *= m.last_breath_mult;
            for (std::int32_t i = 0; i < w.foe_count; ++i) {
                const Foe& f = w.foes[idx(i)];
                if (!foe_alive(f) || box_distance(foe_hurt_box(f, d.foes), body.pos) > r) continue;
                HitInfo h;
                h.source = HitSource::Slam;
                h.damage = dmg;
                h.poise_mult = m.poise_mult;
                h.from_above = true;
                h.at = foe_centre(f, d.foes);
                h.dir = Vec2{f.pos.x < body.pos.x ? -1.0f : 1.0f, 0.0f};
                combat_detail::hit_foe(F, i, h);
            }
            for (std::int32_t i = 0; i < w.breakable_count; ++i) {
                const Breakable& b = w.breakables[idx(i)];
                if (!b.used || b.broken || box_distance(b.box, body.pos) > r) continue;
                HitInfo h;
                h.source = HitSource::Slam;
                h.damage = dmg;
                h.at = box_centre(b.box);
                h.dir = Vec2{0.0f, -1.0f};
                combat_detail::hit_breakable(F, i, h);
            }
            if (combat_detail::keeper_present(F) && keeper_fight_on(w.keeper)) {
                std::array<Box2, combat_max_hurt_boxes> hurt = {};
                const std::int32_t n = keeper_hurt_boxes(w.keeper, combat_detail::keeper_def(F), hurt);
                for (std::int32_t i = 0; i < n && i < combat_max_hurt_boxes; ++i) {
                    if (box_distance(hurt[idx(i)], body.pos) > r) continue;
                    HitInfo h;
                    h.source = HitSource::Slam;
                    h.damage = dmg;
                    h.poise_mult = m.poise_mult;
                    h.from_above = true;
                    h.at = box_centre(hurt[idx(i)]);
                    h.dir = Vec2{0.0f, -1.0f};
                    combat_detail::hit_keeper(F, h);
                    break;
                }
            }
            combat_detail::ask_hitstop(out, d.hitstop.finisher, body.pos, true);
            combat_detail::end_move_state(her);
        } else if (body.phase != BodyPhase::Airborne) {
            combat_detail::end_move_state(her);   // a mantle or a void cut took her
        }
    } else if (her.act == HerAct::LightOut) {
        ++her.act_steps;
        const std::int32_t kneel = d.her.kneel_steps;
        if (her.act_steps == kneel + 1) {
            combat_detail::push(F, make_event(CombatEventKind::FadeOut, F.step, body.pos, TargetKind::Her, -1, 0));
        }
        out.fade = her.act_steps <= kneel ? 0.0f
                                          : clamp01(static_cast<float>(her.act_steps - kneel) / static_cast<float>(max_of(1, d.her.fade_steps)));
        if (her.act_steps >= kneel + d.her.fade_steps) combat_detail::respawn(F);
    }

    // 10 III Yanki Kesmesi: every finisher also sends an echo (on its first active step)
    if (her.act == HerAct::Strike && her.move == StrikeMove::Combo3 && her.act_steps == her.move_t.startup + 1 &&
        mods_have(m, AbilityId::EchoCut)) {
        ProjectileSpawn s;
        s.kind = ProjectileKind::Echo;
        s.faction = Faction::Lale;
        const ProjectileTuning& k = d.projectiles.kinds[static_cast<std::size_t>(ProjectileKind::Echo)];
        s.pos = Vec2{body.pos.x + static_cast<float>(her.move_facing) * her.move_t.box.x1 * 0.5f, body.pos.y + k.half.y + 0.2f};
        s.vel = Vec2{static_cast<float>(her.move_facing) * d.abilities.echo_speed, 0.0f};
        s.damage = d.abilities.echo_damage;
        s.life_steps = max_of(1, combat_detail::rounded(d.abilities.echo_range / max_of(0.1f, d.abilities.echo_speed) *
                                                        static_cast<float>(body_steps_per_second)));
        s.source_kind = TargetKind::Her;
        const std::int32_t slot = combat_detail::spawn_projectile(F, s);
        combat_detail::push(F, make_event(CombatEventKind::EchoSent, F.step, s.pos, TargetKind::Projectile, slot, 0));
    }

    // she woke at the lamp this step (the loop places her after this call): the world was laid back; nothing else acts
    const bool woke = out.respawn;

    // ---- 4. Lokum's springboard (9) ----
    // (builder 4: not on a step her pogo already bounced her off his shell: one bounce a step)
    if (!woke && !F.bounced && io.allies.present && io.allies.springboard_bounce && her.act != HerAct::Hurt &&
        her.act != HerAct::LightOut) {
        if (her.act == HerAct::Slam) combat_detail::end_move_state(her);
        combat_detail::bounce(F, io.allies.springboard_apex, TargetKind::Shell, 0, false);
    }

    // ---- 5. the world steps: foes, the keeper ----
    FoeStepIn fin;
    fin.her_feet = body.pos;
    fin.her_centre = box_centre(combat_detail::hurt_of_her(F));
    fin.her_vel = body.vel;
    fin.her_grounded = !F.airborne;
    fin.her_light_out = her.act == HerAct::LightOut;
    fin.terrain = F.terrain;
    fin.lamps = &F.sw;
    fin.pole = &F.strike.pole;
    fin.checkpoint_lamp = her.checkpoint_lamp;
    fin.rng = &w.rng;
    fin.step = F.step;
    for (std::int32_t i = 0; i < w.foe_count && !woke; ++i) {
        Foe& f = w.foes[idx(i)];
        if (world_runs) {
            fin.partner = f.partner >= 0 && f.partner < w.foe_count ? &w.foes[idx(f.partner)] : nullptr;
            FoeStepOut fo;
            step_foe(f, d.foes, fin, fo, out.events);
            F.foe_box_count[idx(i)] = fo.box_count;
            F.foe_boxes[idx(i)] = fo.boxes;
            for (std::int32_t s = 0; s < fo.spawn_count; ++s) combat_detail::spawn_projectile(F, fo.spawns[idx(s)]);
            if (fo.lamp_out >= 0 && idx(fo.lamp_out) < F.sw.lamps.size() &&
                moth_may_put_out(F.sw, F.strike.pole, fo.lamp_out, her.checkpoint_lamp)) {
                StrikeLamp& l = F.sw.lamps[idx(fo.lamp_out)];
                l.lit = false;   // REWORK 15.14: its hour is lost
                l.hour_min = -1;
            }
        } else {
            F.foe_box_count[idx(i)] = foe_attack_boxes(f, d.foes, F.foe_boxes[idx(i)]);
        }
    }
    if (!woke && combat_detail::keeper_present(F) && w.layout.has_arena) {
        const KeeperDef& kd = combat_detail::keeper_def(F);
        const ArenaDef& a = w.layout.arena;
        if (w.keeper.stage == KeeperStage::Waiting && !keeper_defeated(w.keeper) && her.act != HerAct::LightOut &&
            (a.requires_ability < 0 || mods_have(m, static_cast<AbilityId>(a.requires_ability))) &&
            combat_detail::entered_arena(a, body.pos)) {
            const std::uint64_t hi = w.rng.next_u32();
            const std::uint64_t lo = w.rng.next_u32();
            keeper_begin(w.keeper, w.keeper.def, kd, d.keeper_framework, a, (hi << 32u) | lo, F.step, out.events);
            w.keeper_rewarded = false;
            w.keeper_shell_hit = 0u;
        }
        if (world_runs) {
            KeeperStepIn kin;
            kin.her_feet = body.pos;
            kin.her_vel = body.vel;
            kin.her_height = F.bt.p.box_height;
            kin.her_grounded = !F.airborne;
            kin.her_facing = body.facing;
            kin.her_light_out = her.act == HerAct::LightOut;
            kin.terrain = F.terrain;
            kin.arena = &a;
            kin.projectiles = &d.projectiles;
            kin.step = F.step;
            KeeperStepOut ko;
            step_keeper(w.keeper, kd, d.keeper_framework, kin, ko, out.events);
            F.keeper_box_count = min_of(ko.box_count, combat_max_attack_boxes);
            F.keeper_boxes = ko.boxes;
            for (std::int32_t s = 0; s < ko.spawn_count && s < combat_max_spawns; ++s) {
                ProjectileSpawn sp = ko.spawns[idx(s)];
                sp.source_kind = sp.source_kind == TargetKind::Foe ? TargetKind::Keeper : sp.source_kind;
                combat_detail::spawn_projectile(F, sp);
            }
            if (ko.gates_changed) out.gates_changed = true;
        } else {
            F.keeper_box_count = min_of(keeper_attack_boxes(w.keeper, kd, body.pos, F.keeper_boxes), combat_max_attack_boxes);
        }
    }

    // ---- 6. her strike: parries first (5.5), then hits (5.2), reflections (5.5) ----
    // 5.5, timing (the balance pass of 2026-12-01): a blow is met only on the step it first reaches her body, by a strike
    // whose box meets it there, still out, that became active at most parry_window_steps (+ Ayna Dislisi's) before.
    // A blow that reached her unmet (it hurt her or found her invulnerable) cannot be met later; one that never reaches
    // her body is not met at all (she was out of its reach).
    const bool sweeping = her.act == HerAct::Strike && combat_detail::sweep_move(her.move);
    {
        const Box2 hb = combat_detail::hurt_of_her(F);
        const std::int32_t age = her_parry_age(her);
        const bool ready = sweeping && her_strike_parries(her) && age >= 0 &&
                           age <= d.her.parry_window_steps + max_of(0, m.parry_window_add);
        const Box2 pbox = her_strike_box(her, body, true);
        const bool gone = her.act == HerAct::LightOut || woke;
        for (std::int32_t i = 0; i < w.foe_count; ++i) {
            Foe& f = w.foes[idx(i)];
            const std::int32_t n = F.foe_box_count[idx(i)];
            if (n <= 0 || !foe_alive(f) || gone) {
                w.foe_blow_met[idx(i)] = 0u;
                continue;
            }
            const std::uint8_t key = static_cast<std::uint8_t>(1u + static_cast<std::uint32_t>(f.attack));
            if (w.foe_blow_met[idx(i)] == key) continue;   // it reached her on an earlier step
            bool contact = false;
            for (std::int32_t b = 0; b < n && !contact; ++b) contact = boxes_overlap(F.foe_boxes[idx(i)][idx(b)].box, hb);
            if (!contact) continue;
            w.foe_blow_met[idx(i)] = key;   // it reaches her now: met now or never
            std::int32_t met = -1;
            for (std::int32_t b = 0; b < n && met < 0 && ready; ++b) {
                const AttackBox& ab = F.foe_boxes[idx(i)][idx(b)];
                if (ab.hit.parryable && boxes_overlap(pbox, ab.box)) met = b;
            }
            if (met < 0) continue;
            const AttackBox& ab = F.foe_boxes[idx(i)][idx(met)];
            const std::int32_t blow_age = f.attack_steps - 1;
            her.swing_foes |= slot_bit(i);
            HitInfo mine = combat_detail::staff_hit(F, combat_detail::strike_dir(her), ab.hit.at);
            const HitResult r = foe_parried(f, d.foes, mine, out.events, F.step);
            for (std::int32_t c = 0; c < n; ++c) F.foe_box_parried[idx(i * combat_max_attack_boxes + c)] = 1u;
            if (r.outcome == HitOutcome::Parried) combat_detail::parried(F, TargetKind::Foe, i, ab.hit.at, f.hour_min, blow_age, false);
        }
        // the keeper's own blow and its copy's (III), each met on its own
        const TargetKind owners[] = {TargetKind::Keeper, TargetKind::KeeperCopy};
        for (const TargetKind owner : owners) {
            std::int32_t& memo = owner == TargetKind::Keeper ? w.keeper_blow_met : w.copy_blow_met;
            std::int32_t key = -1;
            bool contact = false;
            for (std::int32_t b = 0; b < F.keeper_box_count; ++b) {
                const AttackBox& ab = F.keeper_boxes[idx(b)];
                if (ab.owner_kind != owner) continue;
                key = ab.attack * keeper_max_beats + ab.beat;
                contact = contact || boxes_overlap(ab.box, hb);
            }
            if (key < 0 || gone) {
                memo = -1;
                continue;
            }
            if (memo == key || !contact) continue;
            memo = key;   // it reaches her now: met now or never
            std::int32_t met = -1;
            for (std::int32_t b = 0; b < F.keeper_box_count && met < 0 && ready; ++b) {
                const AttackBox& ab = F.keeper_boxes[idx(b)];
                if (ab.owner_kind == owner && ab.hit.parryable && boxes_overlap(pbox, ab.box)) met = b;
            }
            if (met < 0) continue;
            const AttackBox& ab = F.keeper_boxes[idx(met)];
            const std::int32_t blow_age = owner == TargetKind::KeeperCopy ? w.keeper.copy.beat_steps - 1 : w.keeper.beat_steps - 1;
            HitInfo mine = combat_detail::staff_hit(F, combat_detail::strike_dir(her), ab.hit.at);
            const HitResult r = keeper_parried(w.keeper, combat_detail::keeper_def(F), d.keeper_framework, ab, mine, out.events, F.step);
            for (std::int32_t c = 0; c < F.keeper_box_count; ++c) {
                if (F.keeper_boxes[idx(c)].owner_kind == owner) F.keeper_box_parried[idx(c)] = 1u;
            }
            if (r.outcome == HitOutcome::Parried || r.outcome == HitOutcome::Hit) {
                her.swing_keeper = true;
                combat_detail::parried(F, owner, 0, ab.hit.at, -1, blow_age, r.staggered);
            }
        }
    }
    if (sweeping && her_strike_parries(her)) {
        const Box2 pbox = her_strike_box(her, body, true);
        // projectiles struck by her active box go back toward their source at 1.5 x
        for (std::size_t i = 0; i < w.projectiles.size(); ++i) {
            Projectile& p = w.projectiles[i];
            if (!projectile_active(p) || p.faction != Faction::Foe || p.reflect_swing == her.swing) continue;
            if (!d.projectiles.kinds[static_cast<std::size_t>(p.kind)].reflectable || !boxes_overlap(pbox, projectile_box(p))) continue;
            Vec2 toward = p.pos - p.vel;
            std::int32_t hour = -1;
            if (p.source_kind == TargetKind::Foe && p.source >= 0 && p.source < w.foe_count) {
                const Foe& src = w.foes[idx(p.source)];
                if (foe_alive(src)) toward = foe_centre(src, d.foes);
                hour = src.hour_min;
            } else if (p.source_kind == TargetKind::Keeper && combat_detail::keeper_present(F)) {
                std::array<Box2, combat_max_hurt_boxes> hurt = {};
                if (keeper_hurt_boxes(w.keeper, combat_detail::keeper_def(F), hurt) > 0) toward = box_centre(hurt[0]);
            }
            const Vec2 at = p.pos;
            projectile_reflect(p, toward, d.her.reflect_speed_mult, d.projectiles, her.swing);
            her.energy = min_of(d.her.energy_max, her.energy + d.her.energy_per_reflect);
            CombatEvent e = make_event(CombatEventKind::Reflected, F.step, at, TargetKind::Projectile, static_cast<std::int32_t>(i), 0);
            e.airborne = F.airborne;
            combat_detail::push(F, e);
            combat_detail::ask_hitstop(out, d.hitstop.reflect, at, false);
            combat_detail::kick(F, combat_detail::strike_dir(her));
            if (p.source_kind == TargetKind::Foe) combat_detail::kindle_pole(F, hour, p.source);
        }
    }
    if (sweeping && her_strike_active(her)) {
        const Box2 sbox = her_strike_box(her, body, false);
        const Vec2 dir = combat_detail::strike_dir(her);
        for (std::int32_t i = 0; i < w.foe_count; ++i) {
            const Foe& f = w.foes[idx(i)];
            if (!foe_alive(f) || (her.swing_foes & slot_bit(i)) != 0u) continue;
            const Box2 hb = foe_hurt_box(f, d.foes);
            if (!boxes_overlap(sbox, hb)) continue;
            her.swing_foes |= slot_bit(i);
            combat_detail::hit_foe(F, i, combat_detail::staff_hit(F, dir, combat_detail::overlap_centre(sbox, hb)));
        }
        if (!her.swing_keeper && combat_detail::keeper_present(F) && keeper_fight_on(w.keeper)) {
            std::array<Box2, combat_max_hurt_boxes> hurt = {};
            const std::int32_t n = keeper_hurt_boxes(w.keeper, combat_detail::keeper_def(F), hurt);
            for (std::int32_t i = 0; i < n && i < combat_max_hurt_boxes; ++i) {
                if (!boxes_overlap(sbox, hurt[idx(i)])) continue;
                her.swing_keeper = true;
                combat_detail::hit_keeper(F, combat_detail::staff_hit(F, dir, combat_detail::overlap_centre(sbox, hurt[idx(i)])));
                break;
            }
        }
        for (std::int32_t i = 0; i < w.breakable_count; ++i) {
            const Breakable& b = w.breakables[idx(i)];
            if (!b.used || b.broken || (her.swing_breakables & slot_bit(i)) != 0u || !boxes_overlap(sbox, b.box)) continue;
            her.swing_breakables |= slot_bit(i);
            combat_detail::hit_breakable(F, i, combat_detail::staff_hit(F, dir, combat_detail::overlap_centre(sbox, b.box)));
        }
    }

    // ---- 7. the dash's burn (8.3 Kor Pelerini, 10 Kor Atilmasi): a foe passed through, once a dash ----
    if (her.act == HerAct::Dash && (mods_have(m, AbilityId::EmberDash) || m.dash_singe)) {
        const bool ember = mods_have(m, AbilityId::EmberDash);
        const Box2 hb = combat_detail::hurt_of_her(F);
        for (std::int32_t i = 0; i < w.foe_count; ++i) {
            const Foe& f = w.foes[idx(i)];
            if (!foe_alive(f) || (her.dash_singed & slot_bit(i)) != 0u || !boxes_overlap(hb, foe_hurt_box(f, d.foes))) continue;
            her.dash_singed |= slot_bit(i);
            HitInfo h;
            h.source = HitSource::DashBurn;
            h.damage = ember ? d.abilities.ember_dash_damage : m.singe_damage;
            h.stun_steps = ember ? d.abilities.ember_dash_stun_steps : m.singe_stun_steps;
            h.poise_mult = m.poise_mult;
            h.at = foe_centre(f, d.foes);
            h.dir = Vec2{static_cast<float>(her.dash_dir), 0.0f};
            h.knockback = -1.0f;   // a burn does not throw it
            combat_detail::push(F, make_event(CombatEventKind::DashBurned, F.step, h.at, TargetKind::Foe, i, 0));
            combat_detail::hit_foe(F, i, h);
        }
    }

    // ---- 8. Lokum's shell (9): each foe once a slide; it flips beetles; +10 energy a hit ----
    if (io.allies.present && io.allies.shell_active) {
        for (std::int32_t i = 0; i < w.foe_count; ++i) {
            const Foe& f = w.foes[idx(i)];
            if (!foe_alive(f) || w.shell_hit[idx(i)] == io.allies.shell_slide) continue;
            const Box2 hb = foe_hurt_box(f, d.foes);
            if (!boxes_overlap(io.allies.shell_box, hb)) continue;
            w.shell_hit[idx(i)] = io.allies.shell_slide;
            HitInfo h;
            h.source = HitSource::Shell;
            h.from = Faction::Lokum;
            h.damage = io.allies.shell_damage;
            h.poise = io.allies.shell_poise;
            h.poise_mult = m.poise_mult;
            h.flips = true;
            h.at = combat_detail::overlap_centre(io.allies.shell_box, hb);
            h.dir = Vec2{static_cast<float>(io.allies.shell_dir), 0.0f};
            combat_detail::hit_foe(F, i, h);
        }
        if (combat_detail::keeper_present(F) && keeper_fight_on(w.keeper) && w.keeper_shell_hit != io.allies.shell_slide) {
            std::array<Box2, combat_max_hurt_boxes> hurt = {};
            const std::int32_t n = keeper_hurt_boxes(w.keeper, combat_detail::keeper_def(F), hurt);
            for (std::int32_t i = 0; i < n && i < combat_max_hurt_boxes; ++i) {
                if (!boxes_overlap(io.allies.shell_box, hurt[idx(i)])) continue;
                w.keeper_shell_hit = io.allies.shell_slide;
                HitInfo h;
                h.source = HitSource::Shell;
                h.from = Faction::Lokum;
                h.damage = io.allies.shell_damage;
                h.poise = io.allies.shell_poise;
                h.poise_mult = m.poise_mult;
                h.at = box_centre(hurt[idx(i)]);
                h.dir = Vec2{static_cast<float>(io.allies.shell_dir), 0.0f};
                combat_detail::hit_keeper(F, h);
                break;
            }
        }
    }

    // ---- 9. projectiles move; hers (the wave, the echo, what she sent back) hit foes, the keeper, breakables ----
    const Vec2 her_centre = box_centre(combat_detail::hurt_of_her(F));
    for (std::size_t i = 0; i < w.projectiles.size(); ++i) {
        Projectile& p = w.projectiles[i];
        if (!p.live) continue;
        if (world_runs || p.faction == Faction::Lale) step_projectile(p, d.projectiles, F.terrain, her_centre);
        if (!projectile_active(p) || p.faction != Faction::Lale) continue;
        const ProjectileTuning& k = d.projectiles.kinds[static_cast<std::size_t>(p.kind)];
        HitInfo h;
        h.source = p.kind == ProjectileKind::SunWave ? HitSource::Wave : (p.kind == ProjectileKind::Echo ? HitSource::Echo : HitSource::Reflected);
        h.damage = p.damage;
        h.poise = p.poise;
        h.poise_mult = m.poise_mult;
        h.pierces_armour = k.pierces_armour;
        h.dir = length(p.vel) > 0.0f ? normalized(p.vel) : Vec2{1.0f, 0.0f};
        const Box2 pb = projectile_box(p);
        for (std::int32_t f = 0; f < w.foe_count && p.live; ++f) {
            const Foe& foe = w.foes[idx(f)];
            if (!foe_alive(foe) || (p.hit_foes & slot_bit(f)) != 0u) continue;
            const Box2 hb = foe_hurt_box(foe, d.foes);
            if (!boxes_overlap(pb, hb)) continue;
            p.hit_foes |= slot_bit(f);
            h.at = combat_detail::overlap_centre(pb, hb);
            combat_detail::hit_foe(F, f, h);
            if (!k.pierces) p.live = false;
        }
        if (p.live && !p.hit_keeper && combat_detail::keeper_present(F) && keeper_fight_on(w.keeper)) {
            std::array<Box2, combat_max_hurt_boxes> hurt = {};
            const std::int32_t n = keeper_hurt_boxes(w.keeper, combat_detail::keeper_def(F), hurt);
            for (std::int32_t b = 0; b < n && b < combat_max_hurt_boxes; ++b) {
                if (!boxes_overlap(pb, hurt[idx(b)])) continue;
                p.hit_keeper = true;
                h.at = combat_detail::overlap_centre(pb, hurt[idx(b)]);
                combat_detail::hit_keeper(F, h);
                if (!k.pierces) p.live = false;
                break;
            }
        }
        for (std::int32_t b = 0; b < w.breakable_count && p.live; ++b) {
            const Breakable& br = w.breakables[idx(b)];
            if (!br.used || br.broken || (p.hit_breakables & slot_bit(b)) != 0u || !boxes_overlap(pb, br.box)) continue;
            p.hit_breakables |= slot_bit(b);
            h.at = combat_detail::overlap_centre(pb, br.box);
            combat_detail::hit_breakable(F, b, h);
            if (!k.pierces) p.live = false;
        }
    }

    // ---- 10. blows on her: attack boxes not met, foes' projectiles, hazards (never a body: 5.4) ----
    if (her.act != HerAct::LightOut && !woke) {
        const Box2 hb = combat_detail::hurt_of_her(F);
        for (std::int32_t i = 0; i < w.foe_count; ++i) {
            for (std::int32_t b = 0; b < F.foe_box_count[idx(i)]; ++b) {
                if (F.foe_box_parried[idx(i * combat_max_attack_boxes + b)] != 0u) continue;
                const AttackBox& ab = F.foe_boxes[idx(i)][idx(b)];
                if (!foe_alive(w.foes[idx(i)]) || !boxes_overlap(ab.box, hb)) continue;
                HitInfo h = ab.hit;
                h.at = combat_detail::overlap_centre(ab.box, hb);
                combat_detail::her_take_blow(F, h, foe_centre(w.foes[idx(i)], d.foes));
            }
        }
        for (std::int32_t b = 0; b < F.keeper_box_count; ++b) {
            if (F.keeper_box_parried[idx(b)] != 0u) continue;
            const AttackBox& ab = F.keeper_boxes[idx(b)];
            if (!boxes_overlap(ab.box, hb)) continue;
            HitInfo h = ab.hit;
            h.at = combat_detail::overlap_centre(ab.box, hb);
            combat_detail::her_take_blow(F, h, box_centre(ab.box));
        }
        for (std::size_t i = 0; i < w.projectiles.size(); ++i) {
            Projectile& p = w.projectiles[i];
            if (!projectile_active(p) || p.faction != Faction::Foe) continue;
            if (F.bounced && p.reflect_swing == her.swing) continue;   // the saw she just bounced off
            const Box2 pb = projectile_box(p);
            if (!boxes_overlap(pb, hb)) continue;
            HitInfo h;
            h.source = HitSource::FoeProjectile;
            h.from = Faction::Foe;
            h.damage = p.damage;
            h.at = combat_detail::overlap_centre(pb, hb);
            h.dir = length(p.vel) > 0.0f ? normalized(p.vel) : Vec2{0.0f, -1.0f};
            const HitOutcome o = combat_detail::her_take_blow(F, h, p.pos - p.vel * 0.1f);
            if ((o == HitOutcome::Hit || o == HitOutcome::Killed || o == HitOutcome::Absorbed) &&
                !d.projectiles.kinds[static_cast<std::size_t>(p.kind)].pierces) {
                p.live = false;
            }
        }
        if (!F.bounced) {
            for (std::int32_t i = 0; i < w.hazard_count; ++i) {
                const Hazard& z = w.hazards[idx(i)];
                if (!z.used || !boxes_overlap(z.box, hb)) continue;
                HitInfo h;
                h.source = HitSource::Hazard;
                h.from = Faction::World;
                h.damage = z.damage;
                h.at = combat_detail::overlap_centre(z.box, hb);
                h.dir = Vec2{0.0f, 1.0f};
                combat_detail::her_take_blow(F, h, Vec2{box_centre(z.box).x, z.box.lo.y});
            }
        }
    }

    // ---- 11. lamps are checkpoints (7, REWORK 15.15) ----
    combat_detail::lamps_of_this_step(F);

    // ---- 12. acts that begin now: focus (F held), the wave (R) ----
    if (her.act == HerAct::Free && F.strike.phase == StrikePhase::Idle) {
        if (io.input.focus_held && body.phase == BodyPhase::Grounded && her.energy >= d.her.focus_cost && her.flames < her.max_flames) {
            her.act = HerAct::Focus;
            her.act_steps = 0;
            her.focus_drained = 0.0f;
            her.wave_press_age = -1;
            combat_detail::push(F, make_event(CombatEventKind::FocusBegan, F.step, body.pos, TargetKind::Her, -1, 0));
        } else if (her.wave_press_age >= 0 && her.energy >= d.her.wave_cost) {
            her.energy -= d.her.wave_cost;
            her.act = HerAct::Wave;
            her.act_steps = 0;
            her.move_facing = body.facing < 0 ? -1 : 1;
            her.wave_press_age = -1;
        }
    }

    // ---- 13. sparks fly, bounce, settle, are drawn and gathered (8.1) ----
    {
        const Box2 hb = her.act == HerAct::LightOut ? Box2{Vec2{1.0f, 1.0f}, Vec2{0.0f, 0.0f}} : combat_detail::hurt_of_her(F);
        const bool lokum = io.allies.present && io.allies.gather;
        std::int32_t by_her = 0;
        std::int32_t by_lokum = 0;
        for (Spark& s : w.sparks) {
            step_spark(s, d.sparks, F.terrain, hb, m.draw_radius, lokum, io.allies.lokum_feet, io.allies.gather_radius, by_her, by_lokum);
        }
        out.sparks += by_her;
        out.sparks_by_lokum += by_lokum;
        if (by_her > 0) {
            CombatEvent e = make_event(CombatEventKind::SparkGathered, F.step, body.pos, TargetKind::Her, -1, by_her);
            e.detail = 0;
            combat_detail::push(F, e);
        }
        if (by_lokum > 0) {
            CombatEvent e = make_event(CombatEventKind::SparkGathered, F.step, io.allies.lokum_feet, TargetKind::Lokum, -1, by_lokum);
            e.detail = 1;
            combat_detail::push(F, e);
        }
        for (std::int32_t i = 0; i < w.bulb_count; ++i) {
            PogoBulb& b = w.bulbs[idx(i)];
            if (b.swing_left > 0) --b.swing_left;
        }
        for (std::int32_t i = 0; i < w.breakable_count; ++i) {
            Breakable& b = w.breakables[idx(i)];
            if (b.flash_left > 0) --b.flash_left;
        }
    }

    // ---- 14. the arena: gates, the frame, the reward ----
    if (combat_detail::keeper_present(F) && w.layout.has_arena) {
        const ArenaDef& a = w.layout.arena;
        std::array<GateView, 2> g = {};
        keeper_gates(w.keeper, d.keeper_framework, a, g);
        for (std::size_t i = 0; i < g.size(); ++i) {
            if (g[i].solid != w.gates[i].solid || g[i].height != w.gates[i].height || g[i].x != w.gates[i].x ||
                g[i].bottom != w.gates[i].bottom) {
                out.gates_changed = true;
            }
        }
        w.gates = g;
        out.gates = g;
        out.arena_on = keeper_fight_on(w.keeper);
        out.arena_x0 = a.x0;
        out.arena_x1 = a.x1;
        if (keeper_defeated(w.keeper) && !w.keeper_rewarded) {
            const KeeperDef& kd = combat_detail::keeper_def(F);
            w.keeper_rewarded = true;
            out.keeper_defeated = w.keeper.def;
            combat_detail::drop_sparks(F, kd.reward_sparks, Vec2{w.keeper.feet.x, w.keeper.feet.y + 1.0f}, Vec2{0.0f, 1.0f});
            if (kd.reward_cores > 0) {
                out.cores += kd.reward_cores;
                combat_detail::push(F, make_event(CombatEventKind::CoreGained, F.step, w.keeper.feet, TargetKind::Keeper, 0, kd.reward_cores));
            }
        }
    }

    // ---- 15. what is asked of her body this step; the camera; the fight's state ----
    if (her.nudge_left > 0 && her.act != HerAct::LightOut) {
        out.requests.nudge_x = nudge_body_x(body, F.bt, F.col, her.nudge_per_step);
        --her.nudge_left;
    }
    out.requests.facing_locked = her.act == HerAct::Strike && combat_detail::sweep_move(her.move) &&
                                 her.act_steps <= her.move_t.startup + her.move_t.active;
    out.requests.facing = her.move_facing;
    out.requests.control_locked = combat_detail::controls_locked(her);
    if (her.kick_age < d.her.camera_kick_steps) {
        out.camera_kick = her.kick * (1.0f - static_cast<float>(her.kick_age) / static_cast<float>(d.her.camera_kick_steps));
        ++her.kick_age;
    }
    bool engaged = keeper_fight_on(w.keeper);
    for (std::int32_t i = 0; i < w.foe_count && !engaged; ++i) engaged = foe_engaged(w.foes[idx(i)]);
    w.engaged = engaged;
    out.engaged = engaged;
    out.slow_left = w.slow_left;
    if (her.act == HerAct::LightOut && out.fade <= 0.0f && her.act_steps > d.her.kneel_steps) out.fade = 1.0f;
}

// =============================================================================================
// The seam's pure pieces
// =============================================================================================

FeelStrike combat_strike_feel(const LaleCombat& her, const CombatData& d, const CombatMods& m, const FeelStrike& base) {
    FeelStrike p = base;
    const bool in_move = her.act == HerAct::Strike && her.move != StrikeMove::None && her.move != StrikeMove::Pogo;
    const MoveTuning t = in_move ? her.move_t : move_with_mods(move_tuning(d.moves, StrikeMove::Combo1), m);
    p.sweep_startup_steps = t.startup;
    p.sweep_active_steps = t.active;
    p.sweep_recovery_steps = t.recovery;
    p.sweep_rearm_steps = t.chain_from;
    // the step about to run is act_steps + 1 (st_strike counts it first, then caps her run)
    const bool holding = t.ground_hold && (!in_move || her.act_steps + 1 <= t.startup + t.active);
    p.sweep_run_mult = holding ? d.her.ground_speed_hold : 1.0f;
    return p;
}

FeelFeedback combat_feedback_numbers(const FeelFeedback& base, const CombatData& d, bool engaged) {
    if (!engaged) return base;
    FeelFeedback f = base;
    f.hitstop_repeat_window = d.hitstop.fight_repeat_window;
    f.hitstop_many_window = d.hitstop.fight_many_window;
    f.hitstop_many_count = clamp_of(d.hitstop.fight_many_count, 1, feel_hitstop_many_count_max);
    f.hitstop_cap = d.hitstop.fight_cap;
    f.hitstop_cap_window = clamp_of(d.hitstop.fight_cap_window, 1, feedback_history_steps);
    return f;
}

bool plant_iron_now(const StrikeWorld& w, const BodyMotion& body, const FeelStrike& p) {
    return find_plant_iron(w, body.pos, p) >= 0;
}

DownStrike down_strike_now(const CombatWorld& cw, const CombatData& d, const StrikeWorld& sw, const CombatAllies& allies,
                           const BodyMotion& body, std::int32_t facing, const FeelStrike& p, const MoveTuning& pogo) {
    if (body.phase != BodyPhase::Airborne) return DownStrike::None;
    if (plant_iron_now(sw, body, p)) return DownStrike::Plant;
    const Box2 box = facing_box_world(pogo.box, body.pos, facing);
    for (std::int32_t i = 0; i < cw.foe_count; ++i) {
        const Foe& f = cw.foes[static_cast<std::size_t>(i)];
        if (foe_alive(f) && boxes_overlap(box, foe_hurt_box(f, d.foes))) return DownStrike::Pogo;
    }
    if (cw.keeper.def >= 0 && static_cast<std::size_t>(cw.keeper.def) < d.keepers.size() && keeper_fight_on(cw.keeper)) {
        std::array<Box2, combat_max_hurt_boxes> hurt = {};
        const std::int32_t n = keeper_hurt_boxes(cw.keeper, d.keepers[static_cast<std::size_t>(cw.keeper.def)], hurt);
        for (std::int32_t i = 0; i < n && i < combat_max_hurt_boxes; ++i) {
            if (boxes_overlap(box, hurt[static_cast<std::size_t>(i)])) return DownStrike::Pogo;
        }
    }
    for (std::int32_t i = 0; i < cw.hazard_count; ++i) {
        const Hazard& h = cw.hazards[static_cast<std::size_t>(i)];
        if (h.used && h.pogoable && boxes_overlap(box, h.box)) return DownStrike::Pogo;
    }
    for (const StrikePoint& pt : sw.points) {
        if (pt.kind == StrikeKind::Port && pt.present && box_contains(box, pt.at)) return DownStrike::Pogo;
    }
    for (std::int32_t i = 0; i < cw.bulb_count; ++i) {
        const PogoBulb& b = cw.bulbs[static_cast<std::size_t>(i)];
        if (b.used && box_distance(box, b.at) <= b.radius) return DownStrike::Pogo;
    }
    if (allies.present && allies.shell_pogo && boxes_overlap(box, allies.shell_top)) return DownStrike::Pogo;
    for (const Projectile& pr : cw.projectiles) {
        if (!projectile_active(pr) || !d.projectiles.kinds[static_cast<std::size_t>(pr.kind)].pogoable) continue;
        if (boxes_overlap(box, projectile_box(pr))) return DownStrike::Pogo;
    }
    for (std::int32_t i = 0; i < cw.breakable_count; ++i) {
        const Breakable& b = cw.breakables[static_cast<std::size_t>(i)];
        if (!b.used || b.broken || !d.breakables.kinds[static_cast<std::size_t>(b.kind)].pogoable) continue;
        if (boxes_overlap(box, b.box)) return DownStrike::Pogo;
    }
    return DownStrike::None;
}

StrikeMove choose_move(const LaleCombat& her, bool airborne, bool up_held, std::uint32_t press_step) {
    if (up_held) return StrikeMove::UpSlash;
    if (airborne) return StrikeMove::AirSlash;
    const bool chained = (her.combo == 1 || her.combo == 2) && press_step <= her.combo_until;
    if (!chained) return StrikeMove::Combo1;
    return her.combo == 1 ? StrikeMove::Combo2 : StrikeMove::Combo3;
}

MoveTuning move_with_mods(const MoveTuning& t, const CombatMods& m) {
    MoveTuning r = t;
    const float k = m.strike_speed > 0.0f ? m.strike_speed : 1.0f;
    r.startup = combat_detail::scaled_steps(t.startup, k, 1);
    r.recovery = combat_detail::scaled_steps(t.recovery, k, 1);
    r.chain_from = min_of(combat_detail::scaled_steps(t.chain_from, k, 0), r.recovery);
    r.box = facing_box_reach(t.box, t.reach, m.reach_add);
    return r;
}

bool her_strike_active(const LaleCombat& her) {
    if (her.act != HerAct::Strike || her.move == StrikeMove::None) return false;
    return her.act_steps > her.move_t.startup && her.act_steps <= her.move_t.startup + her.move_t.active;
}

bool her_strike_parries(const LaleCombat& her) {
    return her_strike_active(her) || (her.act == HerAct::Strike && her.move != StrikeMove::None && her.parry_extra_left > 0);
}

std::int32_t her_parry_age(const LaleCombat& her) {
    if (her.act != HerAct::Strike || !combat_detail::sweep_move(her.move) || her.act_steps <= her.move_t.startup) return -1;
    return her.act_steps - (her.move_t.startup + 1);
}

Box2 her_strike_box(const LaleCombat& her, const BodyMotion& body, bool for_parry) {
    const bool on = for_parry ? her_strike_parries(her) : her_strike_active(her);
    if (!on || her.move == StrikeMove::None) return Box2{Vec2{1.0f, 1.0f}, Vec2{0.0f, 0.0f}};   // invalid
    return facing_box_world(her.move_t.box, body.pos, her.move_facing);
}

Box2 her_hurt_box(const BodyMotion& body, const BodyTuning& bt) {
    Box2 b;
    body_box(body, bt, b.lo, b.hi);
    return b;
}

float her_strike_damage(const LaleCombat& her, const CombatData& d, const CombatMods& m) {
    (void)d;
    float dmg = m.staff_damage * her.move_t.damage;
    if (her.crit_ready) dmg *= m.crit_mult;
    if (m.last_breath && her.flames <= m.last_breath_flames) dmg *= m.last_breath_mult;
    return dmg;
}

bool her_invulnerable(const LaleCombat& her, const CombatMods& m, const CombatData& d) {
    if (her.invulnerable_left > 0 || her.act == HerAct::LightOut) return true;
    return her.act == HerAct::Dash && mods_have(m, AbilityId::EmberDash) && d.abilities.ember_dash_invulnerable;
}

void combat_interrupt_strike(StrikeState& s) {
    s.phase = StrikePhase::Idle;
    s.phase_steps = 0;
    s.connected = false;
    s.latched = -1;
    s.latch_steps = 0;
    s.cap_holding = false;
    s.cap_hold_steps = 0;
    s.cap_lamp = -1;
    s.cap_after_meeting = false;
    s.vault_vx = 0.0f;
    s.vault_ground_y = 0.0f;
    s.vault_jump = -1;
}

float nudge_body_x(BodyMotion& body, const BodyTuning& bt, const Collision& c, float dx) {
    if (dx == 0.0f || !std::isfinite(dx)) return 0.0f;
    bool hit = false;
    const float moved = terrain_sweep_x(terrain_of(c, bt), TerrainUser::Foe, body.pos, 0.5f * bt.p.box_width,
                                        bt.p.box_height, bt.p.step_up, dx, hit);
    body.pos.x += moved;
    return moved;
}

// =============================================================================================
// The view (presentation only)
// =============================================================================================

void combat_view(const CombatWorld& w, const LaleCombat& her, const CombatData& d, const CombatMods& m, CombatView& out) {
    out.her = HerView{};
    out.her.flames = her.flames;
    out.her.max_flames = her.max_flames;
    out.her.energy = d.her.energy_max > 0.0f ? clamp01(her.energy / d.her.energy_max) : 0.0f;
    out.her.act = her.act;
    out.her.move = her.move;
    out.her.staff_level = m.staff_level;
    if (her.act == HerAct::Focus) {
        out.her.focus = clamp01(static_cast<float>(her.act_steps) / static_cast<float>(max_of(1, m.focus_steps)));
    }
    if (her.invulnerable_left > 0 && her.act != HerAct::LightOut) {
        out.her.visible = (her.invulnerable_left / max_of(1, d.her.flicker_steps)) % 2 == 0;
    }
    out.her.aura = m.last_breath && her.flames <= m.last_breath_flames && her.flames > 0;
    if (her.act == HerAct::Strike && her.move != StrikeMove::None) {
        const std::int32_t since = her.act_steps - her.move_t.startup;
        if (since > 0 && since <= d.her.slash_steps) {
            out.her.slash = static_cast<float>(since) / static_cast<float>(max_of(1, d.her.slash_steps));
        }
        out.her.slash_facing = her.move_facing;
        out.her.slash_landed = her.swing_landed;
    }
    if (her.act == HerAct::LightOut) {
        const std::int32_t kneel = max_of(1, d.her.kneel_steps);
        out.her.kneel = clamp01(static_cast<float>(her.act_steps) / static_cast<float>(kneel));
        out.her.fade = her.act_steps <= d.her.kneel_steps
                           ? 0.0f
                           : clamp01(static_cast<float>(her.act_steps - d.her.kneel_steps) / static_cast<float>(max_of(1, d.her.fade_steps)));
    }
    out.foe_count = 0;
    for (std::int32_t i = 0; i < w.foe_count; ++i) {
        const Foe& f = w.foes[static_cast<std::size_t>(i)];
        if (!f.used || f.mode == FoeMode::Dead) continue;
        out.foes[static_cast<std::size_t>(out.foe_count)] = foe_view(f, d.foes);
        ++out.foe_count;
    }
    out.projectile_count = 0;
    for (const Projectile& p : w.projectiles) {
        if (!p.live) continue;
        out.projectiles[static_cast<std::size_t>(out.projectile_count)] = projectile_view(p, d.projectiles);
        ++out.projectile_count;
    }
    out.spark_count = 0;
    for (const Spark& s : w.sparks) {
        if (!s.live) continue;
        out.sparks[static_cast<std::size_t>(out.spark_count)] = spark_view(s, d.sparks);
        ++out.spark_count;
    }
    out.breakable_count = 0;
    for (std::int32_t i = 0; i < w.breakable_count; ++i) {
        out.breakables[static_cast<std::size_t>(out.breakable_count)] = breakable_view(w.breakables[static_cast<std::size_t>(i)], d.breakables);
        ++out.breakable_count;
    }
    out.keeper = KeeperView{};
    if (w.keeper.def >= 0 && static_cast<std::size_t>(w.keeper.def) < d.keepers.size()) {
        keeper_view(w.keeper, d.keepers[static_cast<std::size_t>(w.keeper.def)], d.keeper_framework, out.keeper);
    }
}

// =============================================================================================
// Names, trace, digest
// =============================================================================================

std::string_view her_act_name(HerAct a) {
    switch (a) {
        case HerAct::Free: return "free";
        case HerAct::Strike: return "strike";
        case HerAct::Dash: return "dash";
        case HerAct::Focus: return "focus";
        case HerAct::Wave: return "wave";
        case HerAct::Slam: return "slam";
        case HerAct::Hurt: return "hurt";
        case HerAct::LightOut: return "light_out";
    }
    return "?";
}

std::string_view down_strike_name(DownStrike s) {
    switch (s) {
        case DownStrike::None: return "none";
        case DownStrike::Plant: return "plant";
        case DownStrike::Pogo: return "pogo";
    }
    return "?";
}

void append_combat_trace(std::string& out, const CombatWorld& w, const LaleCombat& her, const CombatOut& o) {
    out += her_act_name(her.act);
    out += ' ';
    out += strike_move_name(her.move);
    out += ':';
    append_int(out, her.act_steps);
    out += " f";
    append_int(out, her.flames);
    out += '/';
    append_int(out, her.max_flames);
    out += " e";
    append_num(out, static_cast<double>(her.energy), 2);
    out += her.invulnerable_left > 0 ? " inv" : " -";
    out += " foes ";
    append_int(out, combat_detail::alive_count_foes(w));
    out += " proj ";
    append_int(out, combat_detail::live_count_projectiles(w));
    out += " sparks ";
    append_int(out, combat_detail::live_count_sparks(w));
    if (w.keeper.def >= 0) {
        out += " keeper ";
        append_keeper_trace(out, w.keeper);
    }
    for (std::int32_t i = 0; i < w.foe_count; ++i) {
        const Foe& f = w.foes[static_cast<std::size_t>(i)];
        if (!f.used || f.mode == FoeMode::Dead) continue;
        out += " [";
        out += foe_kind_key(f.kind);
        out += ' ';
        out += foe_mode_name(f.mode);
        if (f.attack != FoeAttackId::None) {
            out += ':';
            out += foe_attack_name(f.attack);
            out += ':';
            append_int(out, f.attack_steps);
        }
        out += ' ';
        append_num(out, static_cast<double>(f.pos.x), 2);
        out += ',';
        append_num(out, static_cast<double>(f.pos.y), 2);
        out += " h";
        append_num(out, static_cast<double>(f.health), 2);
        out += ']';
    }
    for (std::int32_t i = 0; i < o.events.count; ++i) {
        const CombatEvent& e = o.events.items[static_cast<std::size_t>(i)];
        out += ' ';
        out += combat_event_name(e.kind);
        out += ':';
        append_int(out, e.subject);
        out += ':';
        append_int(out, e.value);
    }
}

std::uint64_t combat_digest(const CombatWorld& w, const LaleCombat& her) {
    CombatHash h;
    // her
    h.i32(her.flames);
    h.i32(her.max_flames);
    h.f32(her.energy);
    h.byte(static_cast<std::uint8_t>(her.act));
    h.i32(her.act_steps);
    h.byte(static_cast<std::uint8_t>(her.move));
    h.i32(her.move_t.startup);
    h.i32(her.move_t.active);
    h.i32(her.move_t.recovery);
    h.f32(her.move_t.box.x0);
    h.f32(her.move_t.box.x1);
    h.f32(her.move_t.box.y0);
    h.f32(her.move_t.box.y1);
    h.i32(her.move_facing);
    h.u32(her.swing);
    h.u64(her.swing_foes);
    h.u64(her.swing_breakables);
    h.flag(her.swing_keeper);
    h.flag(her.swing_bounced);
    h.flag(her.swing_landed);
    h.i32(her.combo);
    h.u32(her.combo_until);
    h.u32(her.strike_press_step);
    h.i32(her.parry_extra_left);
    h.flag(her.crit_ready);
    h.i32(her.held_strike_age);
    h.i32(her.held_jump_age);
    h.i32(her.wave_press_age);
    h.u64(her.dash_singed);
    h.i32(her.down_steps);
    h.f32(her.focus_drained);
    h.i32(her.invulnerable_left);
    h.i32(her.lock_left);
    h.f32(her.nudge_per_step);
    h.i32(her.nudge_left);
    h.v2(her.kick);
    h.i32(her.kick_age);
    h.i32(her.checkpoint_lamp);
    h.v2(her.checkpoint_feet);
    for (std::uint8_t v : her.lamp_healed) h.byte(v);
    for (std::uint8_t v : her.lamp_lit_seen) h.byte(v);
    h.f32(her.slam_from_y);
    h.u32(her.step);
    h.u64(her.pending);
    h.i32(her.dash_dir);
    h.flag(her.lamps_known);
    // the world
    h.u64(w.rng.state());
    h.u64(w.rng.increment());
    h.u64(w.seed);
    h.u32(w.step);
    h.i32(w.foe_count);
    for (std::int32_t i = 0; i < w.foe_count; ++i) hash_foe(h, w.foes[static_cast<std::size_t>(i)]);
    for (const Projectile& p : w.projectiles) hash_projectile(h, p);
    for (const Spark& s : w.sparks) hash_spark(h, s);
    h.i32(w.breakable_count);
    for (std::int32_t i = 0; i < w.breakable_count; ++i) hash_breakable(h, w.breakables[static_cast<std::size_t>(i)]);
    h.i32(w.hazard_count);
    for (std::int32_t i = 0; i < w.hazard_count; ++i) {
        const Hazard& z = w.hazards[static_cast<std::size_t>(i)];
        h.flag(z.used);
        h.box(z.box);
        h.f32(z.damage);
        h.flag(z.pogoable);
    }
    h.i32(w.bulb_count);
    for (std::int32_t i = 0; i < w.bulb_count; ++i) {
        const PogoBulb& b = w.bulbs[static_cast<std::size_t>(i)];
        h.v2(b.at);
        h.f32(b.radius);
        h.i32(b.swing_left);
        h.flag(b.sparked);
    }
    h.u64(keeper_digest(w.keeper));
    h.i32(w.slow_left);
    h.i32(w.slow_acc);
    h.flag(w.engaged);
    for (std::int32_t i = 0; i < w.foe_count; ++i) h.u32(w.shell_hit[static_cast<std::size_t>(i)]);
    h.u32(w.keeper_shell_hit);
    for (const GateView& g : w.gates) {
        h.f32(g.x);
        h.f32(g.bottom);
        h.f32(g.height);
        h.flag(g.solid);
    }
    h.flag(w.keeper_rewarded);
    for (std::int32_t i = 0; i < w.foe_count; ++i) h.byte(w.foe_blow_met[static_cast<std::size_t>(i)]);
    h.i32(w.keeper_blow_met);
    h.i32(w.copy_blow_met);
    return h.h;
}

}  // namespace st
