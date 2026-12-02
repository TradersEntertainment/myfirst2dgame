// test_foes.cpp - st_foes (owner: builder 1): the terrain view (implemented in the architecture pass), the design's
// numbers for the foes and the projectiles. Builder 1 adds the behaviour tests, named by section of
// docs/design/REWORK_2026_12.md (foes_5_6_moth_dives_every_2_4_s, foes_5_6_beetle_armour_blocks_the_front, ...).
// Run alone: make -C native combat-test FILTER=foes
// Builder 1's behaviour tests below drive one foe at a time through step_foe with a hand-built FoeStepIn (her where the
// test puts her, a flat floor), so every number of 5.6 is checked against the step it acts on.
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <string>

#include "st_body.h"
#include "st_combat_types.h"
#include "st_feel.h"
#include "st_foes.h"
#include "st_json.h"
#include "st_rng.h"
#include "st_strike.h"
#include "st_test.h"

using namespace st;

namespace foes_test {

// A floor at y 0 from -20 to 20, a wall at x 6 (0 .. 3 m), a one-way ledge at y 2 from 8 to 10, a lokum-only barrier
// at x -6.
Collision arena() {
    Collision c;
    CollisionSegment floor;
    floor.a = Vec2{-20.0f, 0.0f};
    floor.b = Vec2{20.0f, 0.0f};
    c.segments.push_back(floor);
    CollisionSegment wall;
    wall.a = Vec2{6.0f, 0.0f};
    wall.b = Vec2{6.0f, 3.0f};
    c.segments.push_back(wall);
    CollisionSegment ledge;
    ledge.a = Vec2{8.0f, 2.0f};
    ledge.b = Vec2{10.0f, 2.0f};
    ledge.kind = SegmentKind::OneWay;
    c.segments.push_back(ledge);
    CollisionSegment barrier;
    barrier.a = Vec2{-6.0f, 0.0f};
    barrier.b = Vec2{-6.0f, 3.0f};
    barrier.kind = SegmentKind::Barrier;
    barrier.lokum_only = true;
    c.segments.push_back(barrier);
    return c;
}

}  // namespace foes_test

ST_TEST(foes_terrain_floor_below_finds_the_highest_floor_in_range) {
    const Collision c = foes_test::arena();
    TerrainView t;
    t.collision = &c;
    float y = -99.0f;
    ST_EXPECT(terrain_floor_below(t, TerrainUser::Foe, 9.0f, 3.0f, 0.2f, 10.0f, y));
    ST_EXPECT_NEAR(y, 2.0f, 1e-6);                      // the ledge, above the floor
    ST_EXPECT(terrain_floor_below(t, TerrainUser::Foe, 9.0f, 1.0f, 0.2f, 10.0f, y));
    ST_EXPECT_NEAR(y, 0.0f, 1e-6);                      // under the ledge: the floor
    ST_EXPECT(!terrain_floor_below(t, TerrainUser::Foe, 30.0f, 1.0f, 0.2f, 10.0f, y));
}

ST_TEST(foes_terrain_sweep_stops_at_a_wall_and_lokum_at_his_barrier) {
    const Collision c = foes_test::arena();
    TerrainView t;
    t.collision = &c;
    bool hit = false;
    const float moved = terrain_sweep_x(t, TerrainUser::Foe, Vec2{4.0f, 0.0f}, 0.4f, 0.6f, 0.1f, 5.0f, hit);
    ST_EXPECT(hit);
    ST_EXPECT_NEAR(moved, 1.6f, 1e-5);                  // its leading side (4.4) to the wall (6.0)
    const float foe_left = terrain_sweep_x(t, TerrainUser::Foe, Vec2{-4.0f, 0.0f}, 0.4f, 0.6f, 0.1f, -5.0f, hit);
    ST_EXPECT(!hit);
    ST_EXPECT_NEAR(foe_left, -5.0f, 1e-6);              // the lokum-only barrier lets a foe through ...
    const float lokum_left = terrain_sweep_x(t, TerrainUser::Lokum, Vec2{-4.0f, 0.0f}, 0.4f, 0.6f, 0.1f, -5.0f, hit);
    ST_EXPECT(hit);                                      // ... and stops Lokum
    ST_EXPECT_NEAR(lokum_left, -1.6f, 1e-5);
}

ST_TEST(foes_terrain_ray_meets_floors_and_ledges_from_above_only) {
    const Collision c = foes_test::arena();
    TerrainView t;
    t.collision = &c;
    float frac = -1.0f;
    std::int32_t seg = -1;
    ST_EXPECT(terrain_ray(t, TerrainUser::Spark, Vec2{9.0f, 3.0f}, Vec2{9.0f, 1.0f}, true, frac, seg));
    ST_EXPECT_EQ(seg, 2);                               // the ledge, falling onto it
    ST_EXPECT_NEAR(frac, 0.5f, 1e-5);
    ST_EXPECT(terrain_ray(t, TerrainUser::Spark, Vec2{9.0f, 1.0f}, Vec2{9.0f, 3.0f}, true, frac, seg) == false);  // from below
    ST_EXPECT(terrain_ray(t, TerrainUser::Projectile, Vec2{4.0f, 1.0f}, Vec2{8.0f, 1.0f}, false, frac, seg));
    ST_EXPECT_EQ(seg, 1);                               // the wall
    ST_EXPECT(terrain_box_blocked(t, TerrainUser::Foe, make_box(5.8f, 0.5f, 6.2f, 1.0f)));
    ST_EXPECT(!terrain_box_blocked(t, TerrainUser::Foe, make_box(8.5f, 1.5f, 9.5f, 2.5f)));   // a one-way ledge never blocks
}

ST_TEST(foes_5_6_defaults_are_the_design) {
    const FoeTunings f = foe_defaults();
    ST_EXPECT_NEAR(f.moth.health, 5.0f, 1e-6);
    ST_EXPECT_NEAR(f.moth.elder_health, 10.0f, 1e-6);
    ST_EXPECT_EQ(f.moth.dive_every_steps, 288);
    ST_EXPECT_EQ(f.moth.dive_tell_steps, 42);
    ST_EXPECT_NEAR(f.moth.dive_speed, 9.0f, 1e-6);
    ST_EXPECT_EQ(f.moth.lamp_settle_steps, 240);
    ST_EXPECT_NEAR(f.beetle.health, 8.0f, 1e-6);
    ST_EXPECT_NEAR(f.beetle.elder_health, 14.0f, 1e-6);
    ST_EXPECT_EQ(f.beetle.turn_steps, 60);
    ST_EXPECT_EQ(f.beetle.block_window_steps, 180);
    ST_EXPECT_EQ(f.beetle.flip_steps, 360);
    ST_EXPECT_NEAR(f.crow.health, 6.0f, 1e-6);
    ST_EXPECT_NEAR(f.crow.dive_speed, 12.0f, 1e-6);
    ST_EXPECT_EQ(f.crow.dive_stun_steps, 240);
    ST_EXPECT_EQ(f.common.death_steps, 42);
    ST_EXPECT_NEAR(f.common.elder_tell_mult, 0.85f, 1e-6);
    const ProjectileTunings p = projectile_defaults();
    const ProjectileTuning& feather = p.kinds[static_cast<std::size_t>(ProjectileKind::Feather)];
    ST_EXPECT_NEAR(feather.speed, 7.0f, 1e-6);
    ST_EXPECT_EQ(feather.life_steps, 300);
    ST_EXPECT(feather.reflectable);
    ST_EXPECT_NEAR(feather.reflected_damage, 2.0f, 1e-6);
    const ProjectileTuning& orb = p.kinds[static_cast<std::size_t>(ProjectileKind::Orb)];
    ST_EXPECT_NEAR(orb.turn_deg_s, 40.0f, 1e-6);
    ST_EXPECT_EQ(orb.turn_steps, 180);
    ST_EXPECT_EQ(orb.life_steps, 480);
    const ProjectileTuning& wave = p.kinds[static_cast<std::size_t>(ProjectileKind::SunWave)];
    ST_EXPECT_NEAR(wave.speed, 16.0f, 1e-6);
    ST_EXPECT_EQ(wave.life_steps, 108);
    ST_EXPECT(wave.pierces_armour);
    const LootTuning loot = loot_defaults();
    ST_EXPECT_EQ(loot.moth, 3);
    ST_EXPECT_EQ(loot.keeper, 40);
    ST_EXPECT_EQ(spark_defaults().life_steps, 2400);
}

ST_TEST(foes_init_places_a_foe_with_its_health) {
    const FoeTunings t = foe_defaults();
    FoeSpawn s;
    s.kind = FoeKind::Beetle;
    s.elder = true;
    s.home = Vec2{3.0f, 0.0f};
    s.hour_min = 317;
    Foe f;
    foe_init(f, s, 0, t);
    ST_EXPECT(foe_alive(f));
    ST_EXPECT_NEAR(f.health, 14.0f, 1e-6);
    ST_EXPECT(f.armour);
    ST_EXPECT_EQ(f.hour_min, 317);
    ST_EXPECT(box_valid(foe_hurt_box(f, t)));
}

// =============================================================================================
// Builder 1: the foes' behaviour (5.6), sparks (8.1), projectiles, breakables, the loaders
// =============================================================================================

namespace foes_test {

// One foe, her where the test puts her, a flat floor at y 0 (-60 .. 60), lamps and her pole for the moth's hunt.
struct Lab {
    FoeTunings t = foe_defaults();
    Collision col;
    StrikeWorld lamps;
    PoleFlame pole;
    Rng rng;
    std::uint32_t step = 0;
    Vec2 her_feet{0.0f, 0.0f};
    std::int32_t checkpoint = -1;
    CombatEvents events;   // the last step's
    FoeStepOut out;        // the last step's
    std::int32_t spawned = 0;
    Lab() {
        CollisionSegment floor;
        floor.a = Vec2{-60.0f, 0.0f};
        floor.b = Vec2{60.0f, 0.0f};
        floor.safe = true;
        col.segments.push_back(floor);
        rng.seed(7u, 1u);
    }
    FoeStepIn in(const Foe* partner) {
        FoeStepIn i;
        i.her_feet = her_feet;
        i.her_centre = Vec2{her_feet.x, her_feet.y + 0.85f};
        i.terrain = TerrainView{&col, 1.0f};
        i.lamps = &lamps;
        i.pole = &pole;
        i.checkpoint_lamp = checkpoint;
        i.partner = partner;
        i.rng = &rng;
        i.step = step;
        return i;
    }
    void tick(Foe& f, const Foe* partner = nullptr) {
        ++step;
        events.clear();
        step_foe(f, t, in(partner), out, events);
        spawned += out.spawn_count;
    }
    bool saw(CombatEventKind k, std::int32_t value = -999) const {
        for (std::int32_t i = 0; i < events.count; ++i) {
            const CombatEvent& e = events.items[static_cast<std::size_t>(i)];
            if (e.kind == k && (value == -999 || e.value == value)) return true;
        }
        return false;
    }
};

Foe make(FoeKind kind, Vec2 home, const FoeTunings& t, bool elder = false) {
    FoeSpawn s;
    s.kind = kind;
    s.home = home;
    s.elder = elder;
    Foe f;
    foe_init(f, s, 0, t);
    return f;
}

// Steps until the foe begins a tell of attack `a` (a FoeTell event); returns the steps taken, -1 when not within limit.
std::int32_t steps_to_tell(Lab& lab, Foe& f, FoeAttackId a, std::int32_t limit, const Foe* partner = nullptr) {
    for (std::int32_t i = 1; i <= limit; ++i) {
        lab.tick(f, partner);
        if (lab.saw(CombatEventKind::FoeTell, static_cast<std::int32_t>(a))) return i;
    }
    return -1;
}

std::int32_t steps_to_event(Lab& lab, Foe& f, CombatEventKind k, std::int32_t limit) {
    for (std::int32_t i = 1; i <= limit; ++i) {
        lab.tick(f);
        if (lab.saw(k)) return i;
    }
    return -1;
}

HitInfo strike_from(float dir_x, float damage) {
    HitInfo h;
    h.source = HitSource::Strike;
    h.move = StrikeMove::Combo1;
    h.damage = damage;
    h.dir = Vec2{dir_x, 0.0f};
    h.knockback = 2.5f;
    h.knockback_steps = 8;
    return h;
}

}  // namespace foes_test

// ---- the ash moth ----

ST_TEST(foes_5_6_moth_notices_her_within_7_m) {
    foes_test::Lab lab;
    Foe m = foes_test::make(FoeKind::Moth, Vec2{0.0f, 2.0f}, lab.t);
    lab.her_feet = Vec2{7.5f, 0.0f};   // her centre 7.59 m away
    for (std::int32_t i = 0; i < 100; ++i) lab.tick(m);
    ST_EXPECT(!m.aware);
    ST_EXPECT(m.mode == FoeMode::Idle);
    ST_EXPECT(std::fabs(m.pos.y - 2.0f) <= 0.31f);   // it hovers about its home +- 0.3 m
    lab.her_feet = Vec2{6.0f, 0.0f};   // 6.1 m
    lab.tick(m);
    ST_EXPECT(m.aware);
    ST_EXPECT(lab.saw(CombatEventKind::FoeNoticed));
}

ST_TEST(foes_5_6_moth_dives_every_2_4_s_tell_42_at_9_m_s) {
    foes_test::Lab lab;
    Foe m = foes_test::make(FoeKind::Moth, Vec2{0.0f, 3.0f}, lab.t);
    lab.her_feet = Vec2{4.0f, 0.0f};
    lab.tick(m);   // it notices her
    ST_EXPECT(m.aware);
    ST_EXPECT_EQ(foes_test::steps_to_tell(lab, m, FoeAttackId::Dive, 400), 288);   // 2.4 s
    const Vec2 aim = m.aim;
    ST_EXPECT_NEAR(aim.x, 4.0f, 1e-6);                  // where she was at the tell's start
    ST_EXPECT_EQ(foes_test::steps_to_event(lab, m, CombatEventKind::FoeAttack, 100), 42);
    ST_EXPECT(m.mode == FoeMode::Attack);
    std::array<AttackBox, combat_max_attack_boxes> boxes = {};
    ST_EXPECT_EQ(foe_attack_boxes(m, lab.t, boxes), 1);   // the dive's box, from its first active step
    ST_EXPECT(boxes[0].hit.parryable);
    ST_EXPECT_NEAR(boxes[0].hit.damage, 1.0f, 1e-6);
    ST_EXPECT_NEAR(boxes[0].box.hi.x - boxes[0].box.lo.x, 0.7f, 1e-5);
    const Vec2 before = m.pos;
    lab.tick(m);
    ST_EXPECT_NEAR(length(m.pos - before), 9.0f / 120.0f, 1e-4);   // 9 m/s straight at the aim
    std::int32_t dive_steps = 1;
    while (m.mode == FoeMode::Attack && dive_steps < 100) {
        lab.tick(m);
        ++dive_steps;
    }
    ST_EXPECT(dive_steps <= 60);                       // at most 0.5 s
    ST_EXPECT(m.mode == FoeMode::Recover);
    ST_EXPECT_EQ(foe_attack_boxes(m, lab.t, boxes), 0);   // the window: no box
    std::int32_t rec = 0;
    while (m.mode == FoeMode::Recover && rec < 200) {
        lab.tick(m);
        ++rec;
    }
    ST_EXPECT_EQ(rec, 72);                              // 0.6 s low and slow
}

ST_TEST(foes_5_6_moth_backs_off_at_3_m_s_within_2_2_m) {
    foes_test::Lab lab;
    Foe m = foes_test::make(FoeKind::Moth, Vec2{0.0f, 3.0f}, lab.t);
    lab.her_feet = Vec2{4.0f, 0.0f};
    lab.tick(m);
    lab.her_feet = Vec2{m.pos.x + 1.0f, m.pos.y - 0.85f};   // her centre 1 m beside it
    lab.tick(m);
    ST_EXPECT(m.mode == FoeMode::BackOff);
    const float d0 = length(m.pos - Vec2{lab.her_feet.x, lab.her_feet.y + 0.85f});
    lab.tick(m);
    const float d1 = length(m.pos - Vec2{lab.her_feet.x, lab.her_feet.y + 0.85f});
    ST_EXPECT_NEAR(d1 - d0, 3.0f / 120.0f, 1e-4);
}

ST_TEST(foes_5_6_moth_pair_second_dives_0_7_s_later_from_the_other_side) {
    foes_test::Lab lab;
    Foe m0 = foes_test::make(FoeKind::Moth, Vec2{-3.0f, 3.0f}, lab.t);
    Foe m1 = foes_test::make(FoeKind::Moth, Vec2{3.0f, 3.0f}, lab.t);
    m0.partner = 1;
    m0.pair_role = 0;
    m1.partner = 0;
    m1.pair_role = 1;
    m1.layout_index = 1;
    lab.her_feet = Vec2{0.0f, 0.0f};
    std::int32_t t0 = -1;
    std::int32_t t1 = -1;
    for (std::int32_t i = 1; i <= 600 && (t0 < 0 || t1 < 0); ++i) {
        lab.tick(m0, &m1);
        if (t0 < 0 && lab.saw(CombatEventKind::FoeTell, static_cast<std::int32_t>(FoeAttackId::Dive))) t0 = i;
        lab.step -= 1;   // the same world step for the second
        lab.tick(m1, &m0);
        if (i == 1) m1.attack_timer = 5000;   // its own clock would never fire: the partner's dive must start it
        if (t1 < 0 && lab.saw(CombatEventKind::FoeTell, static_cast<std::int32_t>(FoeAttackId::Dive))) t1 = i;
        if (t0 > 0 && t1 < 0 && i == t0 + 40) {
            ST_EXPECT((m0.pos.x < 0.0f) != (m1.pos.x < 0.0f));   // on either side of her
        }
    }
    ST_EXPECT(t0 > 0);
    ST_EXPECT_EQ(t1 - t0, 84);   // 0.7 s after the first
}

ST_TEST(foes_5_6_moth_ember_every_4_s_at_3_to_7_m) {
    foes_test::Lab lab;
    Foe m = foes_test::make(FoeKind::Moth, Vec2{0.0f, 3.0f}, lab.t);
    m.attack_timer = 0;
    lab.her_feet = Vec2{5.0f, 0.0f};
    lab.tick(m);
    m.attack_timer = 100000;   // no dive in this test
    std::int32_t tell = foes_test::steps_to_tell(lab, m, FoeAttackId::Ember, 1000);
    ST_EXPECT_EQ(tell, 480);   // 4 s from the notice
    const std::int32_t before = lab.spawned;
    std::int32_t k = 0;
    while (lab.spawned == before && k < 100) {
        lab.tick(m);
        ++k;
    }
    ST_EXPECT_EQ(k, 36);   // tell 0.3 s, then one ember aimed at her
    ST_EXPECT(lab.out.spawns[0].kind == ProjectileKind::Ember);
    ST_EXPECT_NEAR(lab.out.spawns[0].aim.x, 5.0f, 1e-6);
    // out of 3 - 7 m no ember comes: she keeps 2 m from it (it backs off, she follows)
    foes_test::Lab near;
    Foe n = foes_test::make(FoeKind::Moth, Vec2{0.0f, 3.0f}, near.t);
    bool ember = false;
    for (std::int32_t i = 0; i < 1000 && !ember; ++i) {
        near.her_feet = Vec2{n.pos.x + 2.0f, n.pos.y - 0.85f};
        near.tick(n);
        if (i == 0) n.attack_timer = 100000;
        ember = near.saw(CombatEventKind::FoeTell, static_cast<std::int32_t>(FoeAttackId::Ember));
    }
    ST_EXPECT(n.aware);
    ST_EXPECT(!ember);
}

ST_TEST(foes_5_6_moth_puts_a_lit_lamp_out_after_2_s_unless_struck) {
    foes_test::Lab lab;
    StrikeLamp lit;
    lit.lit = true;
    lit.hour_min = 317;
    add_lamp_post(lab.lamps, "post_0", 4.0f, 0.0f, lit);
    lab.her_feet = Vec2{12.0f, 0.0f};   // 8 m from the lamp, 10 m from the moth
    Foe m = foes_test::make(FoeKind::Moth, Vec2{2.0f, 3.0f}, lab.t);
    lab.tick(m);
    ST_EXPECT(m.mode == FoeMode::SeekLamp);
    ST_EXPECT_EQ(m.lamp, 0);
    const std::int32_t to_settle = foes_test::steps_to_event(lab, m, CombatEventKind::FoeSettled, 400);
    ST_EXPECT(to_settle > 0);
    ST_EXPECT_NEAR(m.pos.y, 2.2f + 0.3f, 1e-5);   // on the lamp's head
    std::int32_t k = 0;
    while (lab.out.lamp_out < 0 && k < 400) {
        lab.tick(m);
        ++k;
    }
    ST_EXPECT_EQ(k, 240);   // 2.0 s settled
    ST_EXPECT_EQ(lab.out.lamp_out, 0);
    ST_EXPECT(lab.saw(CombatEventKind::FoeLampOut));
    // struck while settled: it falls and takes double damage, the lamp stays lit
    foes_test::Lab l2;
    add_lamp_post(l2.lamps, "post_0", 4.0f, 0.0f, lit);
    l2.her_feet = Vec2{12.0f, 0.0f};
    Foe n = foes_test::make(FoeKind::Moth, Vec2{2.0f, 3.0f}, l2.t);
    foes_test::steps_to_event(l2, n, CombatEventKind::FoeSettled, 400);
    for (std::int32_t i = 0; i < 100; ++i) l2.tick(n);
    const HitResult r = foe_take_hit(n, l2.t, foes_test::strike_from(1.0f, 1.0f), l2.events, l2.step);
    ST_EXPECT(r.outcome == HitOutcome::Hit);
    ST_EXPECT_NEAR(n.health, 3.0f, 1e-6);   // 5 - 2 x 1
    ST_EXPECT(n.mode == FoeMode::Stunned);
    bool out = false;
    for (std::int32_t i = 0; i < 300; ++i) {
        l2.tick(n);
        if (l2.out.lamp_out >= 0) out = true;
    }
    ST_EXPECT(!out || n.lamp == 0);   // not the 2 s it had: if it ever puts the lamp out it is a new hunt
    ST_EXPECT(n.grounded || n.mode != FoeMode::Stunned);
}

ST_TEST(foes_15_14_moth_never_hunts_the_checkpoint_lamp) {
    foes_test::Lab lab;
    StrikeLamp lit;
    lit.lit = true;
    lit.hour_min = 317;
    add_lamp_post(lab.lamps, "post_0", 4.0f, 0.0f, lit);
    lab.her_feet = Vec2{12.0f, 0.0f};
    lab.checkpoint = 0;
    Foe m = foes_test::make(FoeKind::Moth, Vec2{2.0f, 3.0f}, lab.t);
    for (std::int32_t i = 0; i < 400; ++i) lab.tick(m);
    ST_EXPECT(m.mode == FoeMode::Idle);
    ST_EXPECT_EQ(m.lamp, -1);
}

ST_TEST(foes_5_6_moth_parried_falls_and_lies_stunned_1_5_s) {
    foes_test::Lab lab;
    Foe m = foes_test::make(FoeKind::Moth, Vec2{0.0f, 3.0f}, lab.t);
    lab.her_feet = Vec2{4.0f, 0.0f};
    lab.tick(m);
    foes_test::steps_to_event(lab, m, CombatEventKind::FoeAttack, 500);
    const HitResult r = foe_parried(m, lab.t, foes_test::strike_from(-1.0f, 1.0f), lab.events, lab.step);
    ST_EXPECT(r.outcome == HitOutcome::Parried);
    ST_EXPECT(m.mode == FoeMode::Stunned);
    ST_EXPECT_EQ(m.stun_left, 180);
    std::int32_t k = 0;
    while (m.mode == FoeMode::Stunned && k < 400) {
        lab.tick(m);
        ++k;
    }
    ST_EXPECT_EQ(k, 180);
}

// ---- the rust gear beetle ----

ST_TEST(foes_5_6_beetle_patrols_then_turns_slowly_to_her_and_advances_at_1_4) {
    foes_test::Lab lab;
    Foe b = foes_test::make(FoeKind::Beetle, Vec2{0.0f, 0.0f}, lab.t);
    lab.her_feet = Vec2{30.0f, 0.0f};
    ST_EXPECT(b.mode == FoeMode::Patrol);
    lab.tick(b);
    ST_EXPECT_NEAR(b.pos.x, -0.8f / 120.0f, 1e-5);   // walks its patrol at 0.8 m/s (facing left)
    lab.her_feet = Vec2{4.0f, 0.0f};                 // behind it, within 6 m
    lab.tick(b);
    ST_EXPECT(b.aware);
    ST_EXPECT(b.mode == FoeMode::Turn);
    std::int32_t k = 0;
    while (b.mode == FoeMode::Turn && k < 200) {
        ST_EXPECT_EQ(b.facing, -1);   // it still faces away while it turns
        lab.tick(b);
        ++k;
    }
    ST_EXPECT_EQ(k, 60);   // 0.5 s
    ST_EXPECT_EQ(b.facing, 1);
    const float x0 = b.pos.x;
    lab.tick(b);
    ST_EXPECT_NEAR(b.pos.x - x0, 1.4f / 120.0f, 1e-5);
}

ST_TEST(foes_5_6_beetle_claw_snap_tell_0_4_active_8_recovery_0_7) {
    foes_test::Lab lab;
    Foe b = foes_test::make(FoeKind::Beetle, Vec2{0.0f, 0.0f}, lab.t);
    lab.her_feet = Vec2{-1.2f, 0.0f};   // in front of it (it faces left)
    ST_EXPECT_EQ(foes_test::steps_to_tell(lab, b, FoeAttackId::ClawSnap, 10), 2);   // noticed, then the tell
    ST_EXPECT_EQ(foes_test::steps_to_event(lab, b, CombatEventKind::FoeAttack, 100), 48);
    std::array<AttackBox, combat_max_attack_boxes> boxes = {};
    ST_EXPECT_EQ(foe_attack_boxes(b, lab.t, boxes), 1);
    ST_EXPECT_NEAR(boxes[0].box.lo.x, b.pos.x - 1.5f, 1e-5);   // 0 .. 1.5 m ahead
    ST_EXPECT_NEAR(boxes[0].box.hi.x, b.pos.x, 1e-5);
    std::int32_t active = 1;
    while (b.mode == FoeMode::Attack && active < 50) {
        lab.tick(b);
        if (b.mode == FoeMode::Attack) ++active;
    }
    ST_EXPECT_EQ(active, 8);
    std::int32_t rec = 0;
    while (b.mode == FoeMode::Recover && rec < 200) {
        lab.tick(b);
        ++rec;
    }
    ST_EXPECT_EQ(rec, 84);
}

ST_TEST(foes_5_6_beetle_front_armour_blocks_but_not_the_back_above_or_the_wave) {
    foes_test::Lab lab;
    Foe b = foes_test::make(FoeKind::Beetle, Vec2{0.0f, 0.0f}, lab.t);   // facing left
    CombatEvents ev;
    ST_EXPECT(foe_take_hit(b, lab.t, foes_test::strike_from(1.0f, 1.0f), ev, 1u).outcome == HitOutcome::Blocked);
    ST_EXPECT_NEAR(b.health, 8.0f, 1e-6);
    ST_EXPECT(foe_take_hit(b, lab.t, foes_test::strike_from(-1.0f, 1.0f), ev, 2u).outcome == HitOutcome::Hit);   // its back
    ST_EXPECT_NEAR(b.health, 7.0f, 1e-6);
    HitInfo above = foes_test::strike_from(1.0f, 1.0f);
    above.from_above = true;   // a pogo
    ST_EXPECT(foe_take_hit(b, lab.t, above, ev, 3u).outcome == HitOutcome::Hit);
    HitInfo wave = foes_test::strike_from(1.0f, 2.5f);
    wave.source = HitSource::Wave;
    wave.pierces_armour = true;
    ST_EXPECT(foe_take_hit(b, lab.t, wave, ev, 4u).outcome == HitOutcome::Hit);
    ST_EXPECT_NEAR(b.health, 3.5f, 1e-5);
}

ST_TEST(foes_5_6_beetle_counter_slams_after_two_blocks_within_1_5_s) {
    foes_test::Lab lab;
    Foe b = foes_test::make(FoeKind::Beetle, Vec2{0.0f, 0.0f}, lab.t);
    lab.her_feet = Vec2{-1.3f, 0.0f};
    lab.tick(b);
    CombatEvents ev;
    foe_take_hit(b, lab.t, foes_test::strike_from(1.0f, 1.0f), ev, lab.step);
    for (std::int32_t i = 0; i < 100; ++i) lab.tick(b);
    lab.events.clear();
    const HitResult second = foe_take_hit(b, lab.t, foes_test::strike_from(1.0f, 1.0f), lab.events, lab.step);
    ST_EXPECT(second.outcome == HitOutcome::Blocked);
    ST_EXPECT(lab.saw(CombatEventKind::FoeTell, static_cast<std::int32_t>(FoeAttackId::CounterSlam)));
    ST_EXPECT(b.mode == FoeMode::Tell);
    ST_EXPECT_EQ(foes_test::steps_to_event(lab, b, CombatEventKind::FoeAttack, 100), 30);   // tell 0.25 s
    std::array<AttackBox, combat_max_attack_boxes> boxes = {};
    ST_EXPECT_EQ(foe_attack_boxes(b, lab.t, boxes), 1);
    ST_EXPECT_NEAR(b.pos.x - boxes[0].box.lo.x, 1.7f, 1e-5);   // 0 .. 1.7 m ahead
    ST_EXPECT_NEAR(boxes[0].box.hi.y, 0.9f, 1e-5);
    // two blocks 181 steps apart: no counter
    Foe c = foes_test::make(FoeKind::Beetle, Vec2{0.0f, 0.0f}, lab.t);
    foes_test::Lab l2;
    l2.her_feet = Vec2{-30.0f, 0.0f};   // far: it only patrols
    foe_take_hit(c, l2.t, foes_test::strike_from(1.0f, 1.0f), ev, 1u);
    for (std::int32_t i = 0; i < 181; ++i) l2.tick(c);
    l2.events.clear();
    if (c.facing < 0) {
        foe_take_hit(c, l2.t, foes_test::strike_from(1.0f, 1.0f), l2.events, l2.step);
    } else {
        foe_take_hit(c, l2.t, foes_test::strike_from(-1.0f, 1.0f), l2.events, l2.step);
    }
    ST_EXPECT(!l2.saw(CombatEventKind::FoeTell, static_cast<std::int32_t>(FoeAttackId::CounterSlam)));
}

ST_TEST(foes_5_6_beetle_flipped_by_the_shell_3_s_no_armour_1_5x) {
    foes_test::Lab lab;
    Foe b = foes_test::make(FoeKind::Beetle, Vec2{0.0f, 0.0f}, lab.t);
    lab.her_feet = Vec2{-30.0f, 0.0f};
    CombatEvents ev;
    HitInfo shell;
    shell.source = HitSource::Shell;
    shell.damage = 2.0f;
    shell.flips = true;
    shell.dir = Vec2{1.0f, 0.0f};   // from its front: the shell flips it all the same
    const HitResult r = foe_take_hit(b, lab.t, shell, ev, 1u);
    ST_EXPECT(r.flipped);
    ST_EXPECT(b.mode == FoeMode::Flipped);
    ST_EXPECT_NEAR(b.health, 6.0f, 1e-6);
    ST_EXPECT(foe_take_hit(b, lab.t, foes_test::strike_from(1.0f, 1.0f), ev, 2u).outcome == HitOutcome::Hit);   // the front
    ST_EXPECT_NEAR(b.health, 4.5f, 1e-6);   // x1.5 on its back
    std::int32_t k = 0;
    while (b.mode == FoeMode::Flipped && k < 1000) {
        lab.tick(b);
        ++k;
    }
    ST_EXPECT_EQ(k, 360);   // 3.0 s
    ST_EXPECT(b.armour);   // it was not broken: back on its feet, armoured
}

ST_TEST(foes_5_6_beetle_parried_armour_breaks_for_good) {
    foes_test::Lab lab;
    Foe b = foes_test::make(FoeKind::Beetle, Vec2{0.0f, 0.0f}, lab.t);
    CombatEvents ev;
    const HitResult r = foe_parried(b, lab.t, foes_test::strike_from(1.0f, 1.0f), ev, 1u);
    ST_EXPECT(r.armour_broken);
    ST_EXPECT(!b.armour);
    ST_EXPECT_EQ(b.stun_left, 144);   // stunned 1.2 s
    lab.her_feet = Vec2{-30.0f, 0.0f};
    for (std::int32_t i = 0; i < 400; ++i) lab.tick(b);
    if (b.facing > 0) {
        ST_EXPECT(foe_take_hit(b, lab.t, foes_test::strike_from(-1.0f, 1.0f), ev, 3u).outcome == HitOutcome::Hit);
    } else {
        ST_EXPECT(foe_take_hit(b, lab.t, foes_test::strike_from(1.0f, 1.0f), ev, 3u).outcome == HitOutcome::Hit);
    }
}

// ---- the smoke crow ----

ST_TEST(foes_5_6_crow_two_feathers_0_25_s_apart_then_the_dive_0_8_s_later) {
    foes_test::Lab lab;
    Foe c = foes_test::make(FoeKind::Crow, Vec2{0.0f, 5.0f}, lab.t);
    lab.her_feet = Vec2{2.0f, 0.0f};
    lab.tick(c);
    ST_EXPECT(c.aware);
    ST_EXPECT_EQ(foes_test::steps_to_tell(lab, c, FoeAttackId::Feathers, 500), 144);   // the cycle's rest first
    std::int32_t k = 0;
    std::array<std::int32_t, 4> at = {-1, -1, -1, -1};
    std::int32_t n = 0;
    std::int32_t dive_tell = -1;
    while (k < 600 && dive_tell < 0) {
        lab.tick(c);
        ++k;
        for (std::int32_t s = 0; s < lab.out.spawn_count && n < 4; ++s) {
            ST_EXPECT(lab.out.spawns[static_cast<std::size_t>(s)].kind == ProjectileKind::Feather);
            at[static_cast<std::size_t>(n++)] = k;
        }
        if (lab.saw(CombatEventKind::FoeTell, static_cast<std::int32_t>(FoeAttackId::CrowDive))) dive_tell = k;
    }
    ST_EXPECT_EQ(n, 2);
    ST_EXPECT_EQ(at[0], 48);             // tell 0.4 s
    ST_EXPECT_EQ(at[1] - at[0], 30);     // 0.25 s apart
    ST_EXPECT_EQ(dive_tell - at[1], 96); // 0.8 s later
    ST_EXPECT_EQ(foes_test::steps_to_event(lab, c, CombatEventKind::FoeAttack, 100), 60);   // tell 0.5 s
    const Vec2 before = c.pos;
    lab.tick(c);
    ST_EXPECT_NEAR(length(c.pos - before), 0.1f, 1e-4);   // 12 m/s
    std::int32_t dive = 1;
    while (c.mode == FoeMode::Attack && dive < 200) {
        lab.tick(c);
        ++dive;
    }
    ST_EXPECT(c.grounded);   // until the ground (or 8 m)
    ST_EXPECT(c.mode == FoeMode::Recover);
    std::int32_t rec = 0;
    while (c.mode == FoeMode::Recover && rec < 300) {
        lab.tick(c);
        ++rec;
    }
    ST_EXPECT_EQ(rec, 96);   // 0.8 s on the ground
    ST_EXPECT(c.mode == FoeMode::Climb);
    const float y0 = c.pos.y;
    lab.tick(c);
    ST_EXPECT_NEAR(c.pos.y - y0, 4.0f / 120.0f, 1e-4);   // it climbs at 4 m/s
}

ST_TEST(foes_5_6_crow_parried_dive_crashes_stunned_2_s_taking_1_5x) {
    foes_test::Lab lab;
    Foe c = foes_test::make(FoeKind::Crow, Vec2{0.0f, 5.0f}, lab.t);
    lab.her_feet = Vec2{2.0f, 0.0f};
    lab.tick(c);
    foes_test::steps_to_tell(lab, c, FoeAttackId::CrowDive, 600);
    foes_test::steps_to_event(lab, c, CombatEventKind::FoeAttack, 100);
    for (std::int32_t i = 0; i < 10; ++i) lab.tick(c);
    const HitResult r = foe_parried(c, lab.t, foes_test::strike_from(-1.0f, 1.0f), lab.events, lab.step);
    ST_EXPECT(r.outcome == HitOutcome::Parried);
    ST_EXPECT_EQ(c.stun_left, 240);
    for (std::int32_t i = 0; i < 120; ++i) lab.tick(c);
    ST_EXPECT(c.grounded);   // it crashed
    CombatEvents ev;
    foe_take_hit(c, lab.t, foes_test::strike_from(1.0f, 2.0f), ev, lab.step);
    ST_EXPECT_NEAR(c.health, 3.0f, 1e-6);   // 6 - 1.5 x 2
}

// ---- elders ----

ST_TEST(foes_5_6_elders_double_health_shorter_tells_double_attacks) {
    const FoeTunings t = foe_defaults();
    foes_test::Lab lab;
    Foe m = foes_test::make(FoeKind::Moth, Vec2{0.0f, 3.0f}, lab.t, true);
    ST_EXPECT_NEAR(m.health, 10.0f, 1e-6);
    lab.her_feet = Vec2{4.0f, 0.0f};
    lab.tick(m);
    foes_test::steps_to_tell(lab, m, FoeAttackId::Dive, 400);
    ST_EXPECT_EQ(foes_test::steps_to_event(lab, m, CombatEventKind::FoeAttack, 100), 36);   // 42 x 0.85
    // two dives in a row: the second tell comes as soon as the first dive ends, no 2.4 s wait
    std::int32_t k = 0;
    while (m.mode == FoeMode::Attack && k < 100) {
        lab.tick(m);
        ++k;
    }
    ST_EXPECT(m.mode == FoeMode::Tell);
    ST_EXPECT(m.attack == FoeAttackId::Dive);
    // elder crow: three feathers; elder beetle: claw straight into the counter-slam
    foes_test::Lab lc;
    Foe c = foes_test::make(FoeKind::Crow, Vec2{0.0f, 5.0f}, lc.t, true);
    ST_EXPECT_NEAR(c.health, 12.0f, 1e-6);
    lc.her_feet = Vec2{2.0f, 0.0f};
    lc.tick(c);
    foes_test::steps_to_tell(lc, c, FoeAttackId::Feathers, 500);
    const std::int32_t before = lc.spawned;
    foes_test::steps_to_tell(lc, c, FoeAttackId::CrowDive, 600);
    ST_EXPECT_EQ(lc.spawned - before, 3);
    foes_test::Lab lb;
    Foe b = foes_test::make(FoeKind::Beetle, Vec2{0.0f, 0.0f}, lb.t, true);
    ST_EXPECT_NEAR(b.health, 14.0f, 1e-6);
    lb.her_feet = Vec2{-1.2f, 0.0f};
    foes_test::steps_to_tell(lb, b, FoeAttackId::ClawSnap, 10);
    ST_EXPECT_EQ(foes_test::steps_to_event(lb, b, CombatEventKind::FoeAttack, 100), 41);   // 48 x 0.85 = 40.8
    ST_EXPECT_EQ(foes_test::steps_to_tell(lb, b, FoeAttackId::CounterSlam, 20), 8);   // after its 8 active steps
    // no knockback from a normal hit; a finisher does throw it
    CombatEvents ev;
    Foe e = foes_test::make(FoeKind::Moth, Vec2{0.0f, 3.0f}, t, true);
    foe_take_hit(e, t, foes_test::strike_from(1.0f, 1.0f), ev, 1u);
    ST_EXPECT_EQ(e.knock_left, 0);
    HitInfo fin = foes_test::strike_from(1.0f, 1.5f);
    fin.finisher = true;
    fin.knockback = 5.0f;
    fin.knockback_steps = 10;
    foe_take_hit(e, t, fin, ev, 2u);
    ST_EXPECT_EQ(e.knock_left, 10);
}

ST_TEST(foes_5_6_hit_throws_it_back_10_steps_without_attacking_and_death_takes_0_35_s) {
    foes_test::Lab lab;
    Foe m = foes_test::make(FoeKind::Moth, Vec2{0.0f, 3.0f}, lab.t);
    lab.her_feet = Vec2{4.0f, 0.0f};
    lab.tick(m);
    CombatEvents ev;
    const HitResult r = foe_take_hit(m, lab.t, foes_test::strike_from(1.0f, 1.0f), ev, lab.step);
    ST_EXPECT(r.knocked_back);
    ST_EXPECT(m.mode == FoeMode::HitReact);
    ST_EXPECT_EQ(m.knock_left, 8);
    const float x0 = m.pos.x;
    lab.tick(m);
    ST_EXPECT_NEAR(m.pos.x - x0, 2.5f / 120.0f, 1e-5);   // light foes thrown back 2.5 m/s
    std::int32_t k = 1;
    while (m.mode == FoeMode::HitReact && k < 50) {
        lab.tick(m);
        ++k;
    }
    ST_EXPECT_EQ(k, 10);
    const HitResult kill = foe_take_hit(m, lab.t, foes_test::strike_from(1.0f, 10.0f), ev, lab.step);
    ST_EXPECT(kill.outcome == HitOutcome::Killed);
    ST_EXPECT(!foe_alive(m));
    ST_EXPECT(!box_valid(foe_hurt_box(m, lab.t)));
    k = 0;
    while (m.mode == FoeMode::Dying && k < 100) {
        lab.tick(m);
        ++k;
    }
    ST_EXPECT_EQ(k, 42);   // 0.35 s into ash and sparks
    ST_EXPECT(m.mode == FoeMode::Dead);
}

// ---- sparks (8.1) ----

ST_TEST(foes_8_1_sparks_scatter_bounce_settle_and_last_20_s) {
    const SparkTuning t = spark_defaults();
    std::array<Spark, combat_max_sparks> sparks = {};
    Rng rng(3u, 9u);
    ST_EXPECT_EQ(sparks_drop(sparks, 7, Vec2{0.0f, 1.0f}, Vec2{1.0f, 0.0f}, t, rng), 7);
    std::int32_t sum = 0;
    for (const Spark& s : sparks) {
        if (!s.live) continue;
        sum += s.value;
        const float speed = length(s.vel);
        ST_EXPECT(speed >= t.launch_lo - 1e-4f && speed <= t.launch_hi + 1e-4f);
    }
    ST_EXPECT_EQ(sum, 7);
    std::array<Spark, combat_max_sparks> many = {};
    ST_EXPECT_EQ(sparks_drop(many, 30, Vec2{0.0f, 1.0f}, Vec2{}, t, rng), 12);   // at most 12 sparks a drop
    sum = 0;
    for (const Spark& s : many) sum += s.live ? s.value : 0;
    ST_EXPECT_EQ(sum, 30);
    // they fall, bounce and settle on the floor, away from her
    foes_test::Lab lab;
    const TerrainView terrain{&lab.col, 1.0f};
    const Box2 far_away = make_box(40.0f, 0.0f, 40.5f, 1.7f);
    std::int32_t her = 0;
    std::int32_t lok = 0;
    bool bounced = false;
    for (std::int32_t step = 0; step < 600; ++step) {
        for (Spark& s : sparks) {
            const float vy = s.vel.y;
            step_spark(s, t, terrain, far_away, 1.2f, false, Vec2{}, 6.0f, her, lok);
            if (s.live && vy < 0.0f && s.vel.y > 0.0f) bounced = true;
        }
    }
    ST_EXPECT(bounced);
    for (const Spark& s : sparks) {
        if (!s.live) continue;
        ST_EXPECT(s.settled);
        ST_EXPECT(s.pos.y >= 0.0f && s.pos.y < 0.05f);
    }
    ST_EXPECT_EQ(her, 0);
    for (std::int32_t step = 600; step < 2400; ++step) {
        for (Spark& s : sparks) step_spark(s, t, terrain, far_away, 1.2f, false, Vec2{}, 6.0f, her, lok);
    }
    std::int32_t live = 0;
    for (const Spark& s : sparks) live += s.live ? 1 : 0;
    ST_EXPECT(live > 0);   // still there at 20 s ...
    for (Spark& s : sparks) step_spark(s, t, terrain, far_away, 1.2f, false, Vec2{}, 6.0f, her, lok);
    live = 0;
    for (const Spark& s : sparks) live += s.live ? 1 : 0;
    ST_EXPECT_EQ(live, 0);   // ... gone after
}

ST_TEST(foes_8_1_sparks_gathered_by_touch_drawn_within_1_2_m_and_by_lokum) {
    const SparkTuning t = spark_defaults();
    foes_test::Lab lab;
    const TerrainView terrain{&lab.col, 1.0f};
    Spark s;
    s.live = true;
    s.settled = true;
    s.pos = Vec2{1.0f, 0.0f};
    s.value = 2;
    s.age = 100;
    std::int32_t her = 0;
    std::int32_t lok = 0;
    // her centre 1.1 m away (her box 0.475 m from it: no touch): drawn (within 1.2 m), flies to her, gathered
    const Box2 near_box = make_box(1.475f, 0.0f, 1.925f, 1.7f);
    std::int32_t k = 0;
    while (s.live && k < 100) {
        step_spark(s, t, terrain, near_box, 1.2f, false, Vec2{}, 6.0f, her, lok);
        ++k;
    }
    ST_EXPECT_EQ(her, 2);
    ST_EXPECT(k > 1 && k < 30);
    // 1.6 m away with the plain radius: not drawn; with the magnet's 3 m: drawn
    Spark a = Spark{};
    a.live = true;
    a.settled = true;
    a.pos = Vec2{0.0f, 0.0f};
    a.age = 100;
    Spark b = a;
    const Box2 box16 = make_box(1.375f, 0.0f, 1.825f, 1.7f);   // centre (1.6, 0.85): 1.8 m from the spark
    for (std::int32_t i = 0; i < 50; ++i) step_spark(a, t, terrain, box16, 1.2f, false, Vec2{}, 6.0f, her, lok);
    ST_EXPECT(a.live);
    for (std::int32_t i = 0; i < 50; ++i) step_spark(b, t, terrain, box16, 3.0f, false, Vec2{}, 6.0f, her, lok);
    ST_EXPECT(!b.live);
    // Lokum gathers within his radius when he may
    Spark c = Spark{};
    c.live = true;
    c.settled = true;
    c.pos = Vec2{10.0f, 0.0f};
    c.age = 100;
    c.value = 3;
    const Box2 far_box = make_box(30.0f, 0.0f, 30.45f, 1.7f);
    for (std::int32_t i = 0; i < 200; ++i) step_spark(c, t, terrain, far_box, 1.2f, true, Vec2{6.0f, 0.0f}, 6.0f, her, lok);
    ST_EXPECT_EQ(lok, 3);
    // a fresh spark is not drawn before draw_after_steps, but a touch gathers it at once
    Spark d = Spark{};
    d.live = true;
    d.pos = Vec2{2.0f, 0.5f};
    d.value = 1;
    const std::int32_t before = her;
    step_spark(d, t, terrain, near_box, 1.2f, false, Vec2{}, 6.0f, her, lok);
    ST_EXPECT_EQ(her, before + 1);
}

// ---- projectiles ----

ST_TEST(foes_projectiles_fly_turn_ride_the_floor_and_end) {
    const ProjectileTunings t = projectile_defaults();
    foes_test::Lab lab;
    CollisionSegment wall;
    wall.a = Vec2{5.0f, 0.0f};
    wall.b = Vec2{5.0f, 4.0f};
    lab.col.segments.push_back(wall);
    const TerrainView terrain{&lab.col, 1.0f};
    // a feather toward the wall ends at it
    ProjectileSpawn s;
    s.kind = ProjectileKind::Feather;
    s.pos = Vec2{3.0f, 1.0f};
    s.aim = Vec2{10.0f, 1.0f};
    Projectile p;
    projectile_init(p, s, t);
    ST_EXPECT_NEAR(p.vel.x, 7.0f, 1e-5);
    std::int32_t k = 0;
    while (p.live && k < 400) {
        step_projectile(p, t, terrain, Vec2{20.0f, 1.0f});
        ++k;
    }
    ST_EXPECT(k < 40);   // 2 m at 7 m/s: the wall, not its 300-step life
    // an orb turns toward her at most 40 deg/s for 1.5 s, then flies straight
    ProjectileSpawn o;
    o.kind = ProjectileKind::Orb;
    o.pos = Vec2{0.0f, 3.0f};
    o.vel = Vec2{-5.0f, 0.0f};
    Projectile orb;
    projectile_init(orb, o, t);
    const Vec2 her{0.0f, -20.0f};   // straight below: the orb must turn 90 degrees
    float last = det_atan2_deg(orb.vel.y, orb.vel.x);
    for (std::int32_t i = 0; i < 180; ++i) {
        step_projectile(orb, t, TerrainView{}, her);
        const float now = det_atan2_deg(orb.vel.y, orb.vel.x);
        float turned = now - last;
        while (turned > 180.0f) turned -= 360.0f;
        while (turned < -180.0f) turned += 360.0f;
        ST_EXPECT(std::fabs(turned) <= 40.0f / 120.0f + 1e-3f);
        last = now;
    }
    ST_EXPECT_NEAR(length(orb.vel), 5.0f, 1e-3);
    const Vec2 v180 = orb.vel;
    step_projectile(orb, t, TerrainView{}, her);
    ST_EXPECT_NEAR(orb.vel.x, v180.x, 1e-6);   // the turning is over
    // a shock wave rides the floor (centre half its height above it)
    ProjectileSpawn w;
    w.kind = ProjectileKind::ShockWave;
    w.pos = Vec2{0.0f, 0.35f};
    w.vel = Vec2{-7.0f, 0.0f};
    Projectile wave;
    projectile_init(wave, w, t);
    for (std::int32_t i = 0; i < 100; ++i) step_projectile(wave, t, terrain, her);
    ST_EXPECT(wave.live);
    ST_EXPECT_NEAR(wave.pos.y, 0.35f, 1e-5);
    ST_EXPECT_NEAR(wave.pos.x, -100.0f * 7.0f / 120.0f, 1e-3);
    // a fire column glows (harmless) through its tell, then stands for its life
    ProjectileSpawn fc;
    fc.kind = ProjectileKind::FireColumn;
    fc.pos = Vec2{1.0f, 2.5f};
    Projectile col;
    projectile_init(col, fc, t);
    for (std::int32_t i = 0; i < 48; ++i) step_projectile(col, t, terrain, her);
    ST_EXPECT(col.live);
    ST_EXPECT(!projectile_active(col));   // 0.4 s of glow
    std::int32_t active = 0;
    for (std::int32_t i = 0; i < 100 && col.live; ++i) {
        step_projectile(col, t, terrain, her);
        if (projectile_active(col)) ++active;
    }
    ST_EXPECT_EQ(active, 36);   // then 0.3 s risen
}

ST_TEST(foes_5_5_reflection_flies_back_1_5x_as_hers_with_its_reflected_damage) {
    const ProjectileTunings t = projectile_defaults();
    ProjectileSpawn s;
    s.kind = ProjectileKind::Feather;
    s.pos = Vec2{2.0f, 1.0f};
    s.aim = Vec2{0.0f, 1.0f};
    Projectile p;
    projectile_init(p, s, t);
    for (std::int32_t i = 0; i < 100; ++i) step_projectile(p, t, TerrainView{}, Vec2{});
    projectile_reflect(p, Vec2{p.pos.x + 3.0f, p.pos.y + 4.0f}, 1.5f, t, 7u);
    ST_EXPECT(p.faction == Faction::Lale);
    ST_EXPECT(p.reflected);
    ST_EXPECT_NEAR(length(p.vel), 10.5f, 1e-4);
    ST_EXPECT_NEAR(p.vel.x / p.vel.y, 0.75f, 1e-4);   // toward its source
    ST_EXPECT_NEAR(p.damage, 2.0f, 1e-6);             // a feather sent back hits for 2
    ST_EXPECT_EQ(p.age, 0);                           // a fresh flight back
    ProjectileSpawn os;
    os.kind = ProjectileKind::Orb;
    Projectile orb;
    projectile_init(orb, os, t);
    projectile_reflect(orb, Vec2{0.0f, 5.0f}, 1.5f, t, 8u);
    ST_EXPECT_NEAR(orb.damage, 3.0f, 1e-6);
    ST_EXPECT_NEAR(orb.poise, 2.0f, 1e-6);
}

// ---- breakables ----

ST_TEST(foes_breakables_roll_their_loot_break_and_a_cracked_floor_waits_for_the_slam) {
    const BreakableTunings t = breakable_defaults();
    const LootTuning loot = loot_defaults();
    Rng rng(11u, 2u);
    for (std::int32_t i = 0; i < 20; ++i) {
        BreakableSpawn s;
        s.kind = BreakableKind::Crate;
        Breakable b;
        breakable_init(b, s, 0, t, loot, rng);
        ST_EXPECT(b.loot >= 2 && b.loot <= 6);
        BreakableSpawn n;
        n.kind = BreakableKind::Niche;
        breakable_init(b, n, 0, t, loot, rng);
        ST_EXPECT(b.loot >= 15 && b.loot <= 30);
    }
    BreakableSpawn s;
    s.kind = BreakableKind::Crate;
    s.at = Vec2{3.0f, 0.0f};
    Breakable crate;
    breakable_init(crate, s, 0, t, loot, rng);
    ST_EXPECT_NEAR(crate.box.lo.x, 2.6f, 1e-5);
    ST_EXPECT_NEAR(crate.box.hi.y, 0.8f, 1e-5);
    ST_EXPECT(breakable_take_hit(crate, t, foes_test::strike_from(1.0f, 1.0f)).outcome == HitOutcome::Hit);
    ST_EXPECT(breakable_take_hit(crate, t, foes_test::strike_from(1.0f, 1.0f)).outcome == HitOutcome::Killed);
    ST_EXPECT(crate.broken);
    BreakableSpawn f;
    f.kind = BreakableKind::CrackedFloor;
    Breakable floor;
    breakable_init(floor, f, 0, t, loot, rng);
    ST_EXPECT(breakable_take_hit(floor, t, foes_test::strike_from(1.0f, 5.0f)).outcome == HitOutcome::Immune);
    HitInfo slam;
    slam.source = HitSource::Slam;
    slam.damage = 2.0f;
    ST_EXPECT(breakable_take_hit(floor, t, slam).outcome == HitOutcome::Killed);
}

// ---- the loaders ----

ST_TEST(foes_loader_refuses_unknown_keys_bad_types_and_ranges) {
    const char* good = "{\"common\": {\"scale\": 0.8}, \"moth\": {\"dive_speed\": 9.5}}";
    json::Value v;
    json::ParseError err;
    ST_EXPECT(json::parse(good, v, err));
    json::Diag diag("combat.json");
    FoeTunings t = foe_defaults();
    ST_EXPECT(parse_foe_tunings(v, t, diag));
    ST_EXPECT_NEAR(t.moth.dive_speed, 9.5f, 1e-6);
    ST_EXPECT(!diag.warnings().empty());   // every key left out warns (its default is kept)
    const char* bad[] = {
        "{\"moth\": {\"dive_speeed\": 9.0}}",          // an unknown key
        "{\"moth\": {\"dive_speed\": \"fast\"}}",      // a wrong type
        "{\"moth\": {\"dive_speed\": 9000}}",          // out of range
        "{\"moth\": {\"dive_tell_steps\": 4.5}}",      // steps are whole
        "{\"crow\": {\"glide_lo\": 7, \"glide_hi\": 5}}",
        "{\"beetle\": {\"claw_box\": [1.5, 0.0, 0.0, 0.75]}}",
        "{\"spider\": {}}",
    };
    for (const char* text : bad) {
        json::Value b;
        ST_EXPECT(json::parse(text, b, err));
        json::Diag d("combat.json");
        FoeTunings x = foe_defaults();
        ST_EXPECT(!parse_foe_tunings(b, x, d));
        ST_EXPECT(!d.errors().empty());
    }
}

ST_TEST(foes_steps_are_deterministic) {
    auto run = []() {
        foes_test::Lab lab;
        Foe m = foes_test::make(FoeKind::Moth, Vec2{0.0f, 3.0f}, lab.t);
        Foe b = foes_test::make(FoeKind::Beetle, Vec2{6.0f, 0.0f}, lab.t);
        Foe c = foes_test::make(FoeKind::Crow, Vec2{-4.0f, 5.0f}, lab.t);
        CombatHash h;
        for (std::int32_t i = 0; i < 900; ++i) {
            lab.her_feet = Vec2{2.0f + 2.0f * static_cast<float>(i % 300) / 300.0f, 0.0f};
            lab.tick(m);
            lab.step -= 1;
            lab.tick(b);
            lab.step -= 1;
            lab.tick(c);
            if (i == 400) {
                CombatEvents ev;
                foe_take_hit(b, lab.t, foes_test::strike_from(1.0f, 1.0f), ev, lab.step);
            }
        }
        hash_foe(h, m);
        hash_foe(h, b);
        hash_foe(h, c);
        return h.h;
    };
    ST_EXPECT_EQ(run(), run());
}
