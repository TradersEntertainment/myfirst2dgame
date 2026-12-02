// test_combat.cpp - st_combat_types and st_combat (owner: builder 1), and the fight sandbox. The architecture pass wrote
// the smoke tests below (they hold with the stubs); builder 1 adds the rule tests, named by section of
// docs/design/REWORK_2026_12.md (combat_5_2_combo_window, combat_5_3_pogo_bounces_off_a_crate, ...).
// Run alone: make -C native combat-test FILTER=combat
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <initializer_list>
#include <string>
#include <vector>

#include "../sandbox/combat_sandbox.h"
#include "st_body.h"
#include "st_combat.h"
#include "st_combat_types.h"
#include "st_feedback.h"
#include "st_feel.h"
#include "st_foes.h"
#include "st_json.h"
#include "st_strike.h"
#include "st_test.h"

using namespace st;

namespace combat_test {

std::string data_root() {
    const char* env = std::getenv("ST_DATA_DIR");
    if (env != nullptr && env[0] != 0) return env;
    return "../Sunturn/Content/Sunturn/Data";
}

bool read_file(const std::string& path, std::string& out) {
    std::FILE* f = std::fopen(path.c_str(), "rb");
    if (f == nullptr) return false;
    char buf[65536];
    out.clear();
    for (;;) {
        const std::size_t n = std::fread(buf, 1, sizeof buf, f);
        out.append(buf, n);
        if (n < sizeof buf) break;
    }
    std::fclose(f);
    return true;
}

// The sandbox's scripts, found from the data folder (the repository's layout).
std::string script_path(const std::string& name) { return data_root() + "/../../../../native/sandbox/scripts/" + name; }

Collision flat_floor() {
    Collision c;
    CollisionSegment g;
    g.a = Vec2{-50.0f, 0.0f};
    g.b = Vec2{50.0f, 0.0f};
    g.safe = true;
    c.segments.push_back(g);
    return c;
}

}  // namespace combat_test

// ---- the shared vocabulary ----

ST_TEST(combat_types_facing_box_mirrors_about_the_origin) {
    const FacingBox b = make_facing_box(0.2f, 2.0f, 0.2f, 1.6f);
    const Box2 right = facing_box_world(b, Vec2{10.0f, 1.0f}, 1);
    const Box2 left = facing_box_world(b, Vec2{10.0f, 1.0f}, -1);
    ST_EXPECT_NEAR(right.lo.x, 10.2f, 1e-6);
    ST_EXPECT_NEAR(right.hi.x, 12.0f, 1e-6);
    ST_EXPECT_NEAR(left.lo.x, 8.0f, 1e-6);
    ST_EXPECT_NEAR(left.hi.x, 9.8f, 1e-6);
    ST_EXPECT_NEAR(left.lo.y, 1.2f, 1e-6);
    ST_EXPECT_NEAR(left.hi.y, 2.6f, 1e-6);
}

ST_TEST(combat_types_boxes_reach_and_overlap) {
    const FacingBox up = facing_box_reach(make_facing_box(-0.6f, 0.9f, 1.0f, 3.0f), ReachAxis::Up, 0.3f);
    ST_EXPECT_NEAR(up.y1, 3.3f, 1e-6);
    const FacingBox down = facing_box_reach(make_facing_box(-0.5f, 0.5f, -1.4f, 0.2f), ReachAxis::Down, 0.15f);
    ST_EXPECT_NEAR(down.y0, -1.55f, 1e-6);
    ST_EXPECT(boxes_overlap(make_box(0.0f, 0.0f, 1.0f, 1.0f), make_box(1.0f, 1.0f, 2.0f, 2.0f)));   // touching counts
    ST_EXPECT(!boxes_overlap(make_box(0.0f, 0.0f, 1.0f, 1.0f), make_box(1.01f, 0.0f, 2.0f, 1.0f)));
    ST_EXPECT(!boxes_overlap(Box2{Vec2{1.0f, 1.0f}, Vec2{0.0f, 0.0f}}, make_box(0.0f, 0.0f, 2.0f, 2.0f)));  // invalid
}

ST_TEST(combat_types_hour_text_round_trips) {
    std::int32_t m = -1;
    ST_EXPECT(parse_hour_min("05:17", m));
    ST_EXPECT_EQ(m, 317);
    ST_EXPECT_STR(hour_min_text(317), "05:17");
    ST_EXPECT(!parse_hour_min("24:00", m));
    ST_EXPECT(!parse_hour_min("5:17", m));
    ST_EXPECT_STR(hour_min_text(-1), "--:--");
}

ST_TEST(combat_types_breath_keys_never_meet_strike_points) {
    ST_EXPECT(combat_breath_key(TargetKind::Foe, 0) < -1000);
    ST_EXPECT(combat_breath_key(TargetKind::Foe, 3) != combat_breath_key(TargetKind::Breakable, 3));
    ST_EXPECT(combat_breath_key(TargetKind::Foe, 999) != combat_breath_key(TargetKind::Projectile, 0));
}

ST_TEST(combat_types_names_and_keys) {
    CharmId c = CharmId::QuickMainspring;
    ST_EXPECT(charm_from_key("last_breath_bell", c));
    ST_EXPECT(c == CharmId::LastBreathBell);
    AbilityId a = AbilityId::EmberDash;
    ST_EXPECT(ability_from_key("slow_parry", a));
    ST_EXPECT(a == AbilityId::SlowParry);
    ProjectileKind k = ProjectileKind::Ember;
    ST_EXPECT(projectile_kind_from_key("shock_wave", k));
    ST_EXPECT(k == ProjectileKind::ShockWave);
    ST_EXPECT_STR(std::string(combat_event_name(CombatEventKind::BreakableBroken)), "breakable_broken");
}

// ---- the design's numbers (5.2) ----

ST_TEST(combat_5_2_move_defaults_are_the_design) {
    const MoveTunings t = move_defaults();
    const MoveTuning& c1 = move_tuning(t, StrikeMove::Combo1);
    ST_EXPECT_EQ(c1.startup, 4);
    ST_EXPECT_EQ(c1.active, 6);
    ST_EXPECT_EQ(c1.recovery, 12);
    ST_EXPECT_NEAR(c1.lunge, 1.2f, 1e-6);
    const MoveTuning& c3 = move_tuning(t, StrikeMove::Combo3);
    ST_EXPECT_EQ(c3.startup, 7);
    ST_EXPECT_EQ(c3.active, 8);
    ST_EXPECT_EQ(c3.recovery, 22);
    ST_EXPECT_NEAR(c3.damage, 1.5f, 1e-6);
    ST_EXPECT(c3.finisher);
    const MoveTuning& pogo = move_tuning(t, StrikeMove::Pogo);
    ST_EXPECT_EQ(pogo.startup, 3);
    ST_EXPECT_EQ(pogo.active, 10);
    ST_EXPECT_EQ(pogo.recovery, 8);
    ST_EXPECT_NEAR(pogo.box.y0, -1.4f, 1e-6);
    const MoveTuning& up = move_tuning(t, StrikeMove::UpSlash);
    ST_EXPECT_NEAR(up.box.x0, -0.6f, 1e-6);
    ST_EXPECT_NEAR(up.box.y1, 3.0f, 1e-6);
    const CombatData d = combat_defaults();
    ST_EXPECT_EQ(d.her.flames, 5);
    ST_EXPECT_EQ(d.her.hurt_invulnerable_steps, 120);
    ST_EXPECT_EQ(d.her.lamp_flames, 2);
    // REWORK 15.12: even values only - 6 a hit, 8 a finisher and a kill, 10 a parry and a keeper's stagger
    ST_EXPECT_EQ(d.hitstop.hit, 6);
    ST_EXPECT_EQ(d.hitstop.finisher, 8);
    ST_EXPECT_EQ(d.hitstop.kill, 8);
    ST_EXPECT_EQ(d.hitstop.parry, 10);
    ST_EXPECT_EQ(d.hitstop.stagger, 10);
    ST_EXPECT_EQ(d.hitstop.fight_cap, 30);
    ST_EXPECT_EQ(d.hitstop.fight_cap_window, 120);
}

ST_TEST(combat_5_2_quick_mainspring_shortens_startup_and_recovery) {
    CombatMods m;
    m.strike_speed = 0.75f;
    m.reach_add = 0.3f;
    const MoveTuning r = move_with_mods(move_tuning(move_defaults(), StrikeMove::Combo3), m);
    ST_EXPECT_EQ(r.startup, 5);     // 7 x 0.75 = 5.25
    ST_EXPECT_EQ(r.active, 8);      // active unchanged
    ST_EXPECT_EQ(r.recovery, 17);   // 22 x 0.75 = 16.5, rounded half up
    ST_EXPECT_NEAR(r.box.x1, 2.7f, 1e-5);
}

// ---- the seam's pure pieces ----

ST_TEST(combat_seam_strike_feel_is_the_move_timeline) {
    const CombatData d = combat_defaults();
    const CombatMods m = combat_base_mods(d);
    LaleCombat her;
    her.act = HerAct::Strike;
    her.move = StrikeMove::Combo3;
    her.move_t = move_with_mods(move_tuning(d.moves, StrikeMove::Combo3), m);
    her.act_steps = 3;
    const FeelStrike base = feel_defaults().strike;
    FeelStrike p = combat_strike_feel(her, d, m, base);
    ST_EXPECT_EQ(p.sweep_startup_steps, 7);
    ST_EXPECT_EQ(p.sweep_active_steps, 8);
    ST_EXPECT_EQ(p.sweep_recovery_steps, 22);
    ST_EXPECT_EQ(p.sweep_rearm_steps, 22);
    ST_EXPECT_NEAR(p.sweep_run_mult, 0.35f, 1e-6);   // held to 35 % in startup and active
    her.act_steps = 20;                               // in recovery: she may turn and run
    p = combat_strike_feel(her, d, m, base);
    ST_EXPECT_NEAR(p.sweep_run_mult, 1.0f, 1e-6);
    ST_EXPECT_NEAR(p.ground_radius, base.ground_radius, 1e-6);   // the lamps' arc is st_strike's own
}

ST_TEST(combat_5_3_down_strike_window_plant_over_iron_pogo_on_a_target_else_nothing) {
    // REWORK 15.9: on every step of the window, iron in the plant capsule -> the plant; a pogo target in the pogo box ->
    // the pogo; neither -> nothing yet
    const Feel feel = feel_defaults();
    const BodyTuning bt = derive_body_tuning(feel.body);
    const CombatData d = combat_defaults();
    StrikeWorld sw;
    add_bollard(sw, "b", 5.0f, 0.0f);
    CombatLayout layout;
    BreakableSpawn crate;
    crate.kind = BreakableKind::Crate;
    crate.at = Vec2{12.0f, 0.0f};
    layout.breakables.push_back(crate);
    CombatWorld cw;
    combat_build(cw, d, layout, 1u);
    const CombatAllies none;
    const MoveTuning& pogo = move_tuning(d.moves, StrikeMove::Pogo);
    BodyMotion body;
    const Collision c = combat_test::flat_floor();
    place_body(body, Vec2{5.0f, 0.0f}, bt, c);
    ST_EXPECT(down_strike_now(cw, d, sw, none, body, 1, feel.strike, pogo) == DownStrike::None);   // grounded
    body.phase = BodyPhase::Airborne;
    body.pos = Vec2{5.0f, 1.2f};                                       // over the bollard's top (0.6 m)
    ST_EXPECT(plant_iron_now(sw, body, feel.strike));
    ST_EXPECT(down_strike_now(cw, d, sw, none, body, 1, feel.strike, pogo) == DownStrike::Plant);
    body.pos = Vec2{9.0f, 1.2f};                                       // nothing under her
    ST_EXPECT(down_strike_now(cw, d, sw, none, body, 1, feel.strike, pogo) == DownStrike::None);
    body.pos = Vec2{12.0f, 1.5f};                                      // the crate's top (0.8 m) in the pogo box
    ST_EXPECT(down_strike_now(cw, d, sw, none, body, 1, feel.strike, pogo) == DownStrike::Pogo);
}

ST_TEST(combat_15_14_a_moth_never_puts_out_the_checkpoint_the_only_source_or_a_fixed_flame) {
    StrikeWorld w;
    StrikeLamp morning;
    morning.lit = true;
    morning.hour_min = 430;                                             // 07:10, the only morning flame
    add_lamp_post(w, "post_4", 10.0f, 0.0f, morning);
    StrikeLamp wants;
    wants.takes_from_min = 300;                                         // [05:00, 09:00): takes only the morning
    wants.takes_to_min = 540;
    add_lamp_post(w, "post_5", 13.0f, 0.0f, wants);
    StrikeLamp evening;
    evening.lit = true;
    evening.hour_min = 1110;
    add_lamp_post(w, "post_1", 16.0f, 0.0f, evening);
    PoleFlame capped;
    ST_EXPECT(!moth_may_put_out(w, capped, 0, -1));                     // the only morning source for post_5
    ST_EXPECT(moth_may_put_out(w, capped, 2, -1));                      // the evening flame: post_5 does not take it
    ST_EXPECT(!moth_may_put_out(w, capped, 2, 2));                      // ... unless it is the checkpoint
    PoleFlame morning_pole;
    morning_pole.lit = true;
    morning_pole.hour_min = 400;                                        // 06:40 on her pole: another source
    ST_EXPECT(moth_may_put_out(w, morning_pole, 0, -1));
    w.lamps[2].fixed = true;
    ST_EXPECT(!moth_may_put_out(w, capped, 2, -1));                     // a fixed flame
    ST_EXPECT(!moth_may_put_out(w, capped, 1, -1));                     // an unlit lamp
}

ST_TEST(combat_seam_fight_feedback_numbers_only_while_engaged) {
    const CombatData d = combat_defaults();
    const FeelFeedback base = feel_defaults().feedback;
    const FeelFeedback calm = combat_feedback_numbers(base, d, false);
    ST_EXPECT_EQ(calm.hitstop_repeat_window, base.hitstop_repeat_window);
    ST_EXPECT_EQ(calm.hitstop_cap, base.hitstop_cap);
    const FeelFeedback fight = combat_feedback_numbers(base, d, true);
    ST_EXPECT_EQ(fight.hitstop_repeat_window, d.hitstop.fight_repeat_window);
    ST_EXPECT_EQ(fight.hitstop_cap, d.hitstop.fight_cap);
    ST_EXPECT(fight.hitstop_many_count <= feel_hitstop_many_count_max);
    ST_EXPECT(fight.hitstop_cap_window <= feedback_history_steps);
}

ST_TEST(combat_seam_nudge_stops_at_a_wall) {
    const BodyTuning bt = derive_body_tuning(feel_defaults().body);
    Collision c = combat_test::flat_floor();
    CollisionSegment wall;
    wall.a = Vec2{6.0f, 0.0f};
    wall.b = Vec2{6.0f, 4.0f};
    c.segments.push_back(wall);
    BodyMotion body;
    place_body(body, Vec2{5.0f, 0.0f}, bt, c);
    const float moved = nudge_body_x(body, bt, c, 2.0f);
    ST_EXPECT_NEAR(body.pos.x + 0.5f * bt.p.box_width, 6.0f, 1e-4);   // her leading side at the wall
    ST_EXPECT(moved < 1.0f);
    ST_EXPECT_NEAR(nudge_body_x(body, bt, c, -0.25f), -0.25f, 1e-6);   // away from it: free
}

ST_TEST(combat_seam_interrupt_puts_the_strike_away_and_keeps_the_pole) {
    StrikeState s;
    s.phase = StrikePhase::Plant;
    s.phase_steps = 5;
    s.latched = 2;
    s.pole.lit = true;
    s.pole.hour_min = 317;
    combat_interrupt_strike(s);
    ST_EXPECT(s.phase == StrikePhase::Idle);
    ST_EXPECT_EQ(s.latched, -1);
    ST_EXPECT(s.pole.lit);
    ST_EXPECT_EQ(s.pole.hour_min, 317);
}

// ---- the data file ----

ST_TEST(combat_data_file_is_json_and_loads) {
    std::string text;
    ST_EXPECT(combat_test::read_file(combat_test::data_root() + "/combat.json", text));
    json::Value root;
    json::ParseError err;
    ST_EXPECT(json::parse(text, root, err));
    for (const char* key : {"her", "moves", "hitstop", "abilities", "foes", "projectiles", "loot", "sparks", "breakables",
                            "keeper_framework", "keepers", "guardians", "lokum"}) {
        ST_EXPECT(root.find(key) != nullptr);
    }
    CombatData d;
    CombatReport report;
    ST_EXPECT(parse_combat(text, d, report));
    ST_EXPECT(report.ok());
    ST_EXPECT(d.source_hash != 0u);
}

// ---- the sandbox ----

ST_TEST(combat_sandbox_smoke_script) {
    std::string script;
    ST_EXPECT(combat_test::read_file(combat_test::script_path("smoke.txt"), script));
    stsandbox::SandboxResult a;
    stsandbox::SandboxResult b;
    const stsandbox::SandboxOptions opt;
    ST_EXPECT(stsandbox::run_sandbox_script(script, opt, a));
    ST_EXPECT(a.error.empty());
    ST_EXPECT(a.steps > 200u);
    ST_EXPECT(stsandbox::run_sandbox_script(script, opt, b));
    ST_EXPECT_EQ(a.digest, b.digest);
    ST_EXPECT_STR(a.text, b.text);
}

ST_TEST(combat_sandbox_moves_her_with_the_real_body) {
    stsandbox::CombatSandbox sb;
    sb.set_arena(0.0f, 30.0f);
    sb.set_start(4.0f);
    stsandbox::SandboxKeys k;
    k.move = 1.0f;
    for (std::int32_t i = 0; i < 120; ++i) sb.step(k);   // one second of running right
    ST_EXPECT(sb.body().pos.x > 8.0f);
    ST_EXPECT(sb.body().phase == BodyPhase::Grounded);
    k.move = 0.0f;
    k.jump_pressed = true;
    k.jump_held = true;
    sb.step(k);
    ST_EXPECT(sb.body().phase == BodyPhase::Airborne);
    ST_EXPECT_EQ(sb.her().flames, 5);
}

ST_TEST(combat_sandbox_is_deterministic) {
    const char* script =
        "seed 3\narena 0 30\nstart 5\nlamp 8 lit 05:17\nfoe moth 12 2\nfoe beetle 16 0\ncrate 10\n"
        "run 30 r\nrun 1 X\nrun 20 -\nrun 1 J\nrun 10 D\nrun 1 DX\nrun 80 -\nrun 1 S\nrun 40 l\n";
    stsandbox::SandboxResult a;
    stsandbox::SandboxResult b;
    stsandbox::SandboxOptions opt;
    opt.trace = true;
    ST_EXPECT(stsandbox::run_sandbox_script(script, opt, a));
    ST_EXPECT(stsandbox::run_sandbox_script(script, opt, b));
    ST_EXPECT_EQ(a.digest, b.digest);
    ST_EXPECT_STR(a.text, b.text);
    ST_EXPECT_EQ(a.steps, 184u);
}

ST_TEST(combat_sandbox_refuses_a_bad_line) {
    stsandbox::SandboxResult r;
    ST_EXPECT(!stsandbox::run_sandbox_script("run 10 r\nfoe dragon 3 0\n", stsandbox::SandboxOptions{}, r));
    ST_EXPECT(!r.error.empty());
}

// =============================================================================================
// Builder 1: her side of the fight, played on the sandbox (the real body, strike, breath and hit-stop clock)
// =============================================================================================

namespace combat_test {

// One step's keys from the script's letters (combat_sandbox.h); presses only on the first step.
stsandbox::SandboxKeys keys(const char* letters, bool first) {
    stsandbox::SandboxKeys k;
    for (const char* c = letters; *c != 0; ++c) {
        switch (*c) {
            case 'l': k.move -= 1.0f; break;
            case 'r': k.move += 1.0f; break;
            case 'U': k.up = true; break;
            case 'D': k.down = true; break;
            case 'J':
                k.jump_pressed = first;
                k.jump_held = true;
                break;
            case 'j': k.jump_held = true; break;
            case 'X': k.strike_pressed = first; break;
            case 'S': k.dash_pressed = first; break;
            case 'F': k.focus_held = true; break;
            case 'R': k.wave_pressed = first; break;
            case 'Q': k.lokum_pressed = first; break;
            case 'C':
                k.cap_pressed = first;
                k.cap_held = true;
                break;
            default: break;
        }
    }
    return k;
}

void run(stsandbox::CombatSandbox& sb, std::int32_t steps, const char* letters = "") {
    for (std::int32_t i = 0; i < steps; ++i) sb.step(keys(letters, i == 0));
}

const CombatEvent* find(const CombatOut& o, CombatEventKind k) {
    for (std::int32_t i = 0; i < o.events.count; ++i) {
        if (o.events.items[static_cast<std::size_t>(i)].kind == k) return &o.events.items[static_cast<std::size_t>(i)];
    }
    return nullptr;
}

bool has(const CombatOut& o, CombatEventKind k) { return find(o, k) != nullptr; }

// Steps (no keys) until event k; returns the steps taken, -1 when not within limit.
std::int32_t until(stsandbox::CombatSandbox& sb, CombatEventKind k, std::int32_t limit, const char* letters = "") {
    for (std::int32_t i = 1; i <= limit; ++i) {
        sb.step(keys(letters, false));
        if (has(sb.last_out(), k)) return i;
    }
    return -1;
}

// Her in the air at (x, y), still: the start of a down strike's test.
void lift(stsandbox::CombatSandbox& sb, float x, float y) {
    BodyMotion& b = sb.body_mut();
    b.pos = Vec2{x, y};
    b.vel = Vec2{};
    b.phase = BodyPhase::Airborne;
    b.arc = ArcKind::Fixed;
    b.support = -1;
    b.recovery_left = 0;
}

FoeSpawn foe(FoeKind kind, float x, float y, float health = 0.0f) {
    FoeSpawn s;
    s.kind = kind;
    s.home = Vec2{x, y};
    s.health = health;
    s.id = "foe";
    return s;
}

BreakableSpawn crate(float x) {
    BreakableSpawn s;
    s.kind = BreakableKind::Crate;
    s.at = Vec2{x, 0.0f};
    s.id = "crate";
    s.loot = 4;
    return s;
}

std::string with(const std::string& text, const std::string& from, const std::string& to) {
    std::string t = text;
    const std::size_t at = t.find(from);
    if (at != std::string::npos) t.replace(at, from.size(), to);
    return t;
}

}  // namespace combat_test

// ---- the data ----

ST_TEST(combat_data_defaults_equal_the_file) {
    std::string text;
    ST_EXPECT(combat_test::read_file(combat_test::data_root() + "/combat.json", text));
    CombatData d;
    CombatReport report;
    ST_EXPECT(parse_combat(text, d, report));
    ST_EXPECT_STR(combat_data_diff(combat_defaults(), d), "");
    for (const std::string& w : report.warnings) {
        for (const char* s : {": her", ": moves", ": hitstop", ": abilities", ": foes", ": projectiles", ": loot", ": sparks",
                              ": breakables"}) {
            ST_EXPECT(w.find(s) == std::string::npos);   // builder 1's sections hold every key
        }
    }
    // and the diff sees a change of any one field
    CombatData e = combat_defaults();
    e.foes.crow.dive_speed = 11.0f;
    ST_EXPECT(combat_data_diff(combat_defaults(), e).find("foes.crow.dive_speed") != std::string::npos);
    e = combat_defaults();
    e.moves[2].box.x1 = 2.5f;
    ST_EXPECT(combat_data_diff(combat_defaults(), e).find("moves.combo3.box[1]") != std::string::npos);
}

ST_TEST(combat_data_loader_refuses_bad_values_and_changes_nothing) {
    std::string text;
    ST_EXPECT(combat_test::read_file(combat_test::data_root() + "/combat.json", text));
    const std::string bad[] = {
        combat_test::with(text, "\"hurt_lock_steps\": 30,", "\"hurt_lock_steps\": 30, \"hurt_lock\": 1,"),   // unknown key
        combat_test::with(text, "\"hurt_lock_steps\": 30,", "\"hurt_lock_steps\": 3000,"),                   // out of range
        combat_test::with(text, "\"energy_per_hit\": 14.0,", "\"energy_per_hit\": \"lots\","),               // wrong type
        combat_test::with(text, "\"hit\": 6,", "\"hit\": 7,"),                                               // odd hit-stop
        combat_test::with(text, "\"reach\": \"up\",", "\"reach\": \"sideways\","),                           // bad choice
        combat_test::with(text, "\"recoil_steps\": 5,", "\"recoil_steps\": 5.5,"),                           // steps whole
    };
    for (const std::string& t : bad) {
        ST_EXPECT(t != text);
        CombatData d = combat_defaults();
        d.her.flames = 77;
        CombatReport r;
        ST_EXPECT(!parse_combat(t, d, r));
        ST_EXPECT(!r.errors.empty());
        ST_EXPECT_EQ(d.her.flames, 77);   // a refused file changes nothing
    }
    CombatData e = combat_defaults();
    CombatReport w;
    ST_EXPECT(parse_combat(combat_test::with(text, "\"recoil_steps\": 5,", ""), e, w));   // a missing key warns
    ST_EXPECT_EQ(e.her.recoil_steps, 5);
    bool warned = false;
    for (const std::string& line : w.warnings) warned = warned || line.find("her.recoil_steps") != std::string::npos;
    ST_EXPECT(warned);
}

// ---- 5.2 her strikes ----

ST_TEST(combat_5_2_combo1_startup_4_active_6_recovery_12_and_its_box) {
    stsandbox::CombatSandbox sb;
    sb.set_arena(0.0f, 30.0f);
    sb.set_start(4.0f);
    sb.step(combat_test::keys("X", true));   // one press, one swing: the sweep and the move begin on the press step
    ST_EXPECT(sb.her().move == StrikeMove::Combo1);
    ST_EXPECT(sb.strike().phase == StrikePhase::Sweep);
    ST_EXPECT(combat_test::has(sb.last_out(), CombatEventKind::MoveBegan));
    for (std::int32_t step = 2; step <= 30; ++step) {
        sb.step(combat_test::keys("", false));
        ST_EXPECT_EQ(her_strike_active(sb.her()), step >= 5 && step <= 10);
        if (step == 5) {
            const Box2 b = her_strike_box(sb.her(), sb.body(), false);
            ST_EXPECT_NEAR(b.lo.x - sb.body().pos.x, 0.2f, 1e-5);
            ST_EXPECT_NEAR(b.hi.x - sb.body().pos.x, 2.0f, 1e-5);
            ST_EXPECT_NEAR(b.lo.y, 0.2f, 1e-5);
            ST_EXPECT_NEAR(b.hi.y, 1.6f, 1e-5);
            ST_EXPECT_EQ(sb.strike().phase_steps, 5);   // st_strike's arc meets lamps on the same steps
        }
        if (step <= 21) {
            ST_EXPECT(sb.her().move == StrikeMove::Combo1);
        } else {
            ST_EXPECT(sb.her().act == HerAct::Free);
        }
    }
}

ST_TEST(combat_5_2_combo_window_10_steps_after_and_6_more_with_quick_mainspring) {
    for (std::int32_t wait = 9; wait <= 10; ++wait) {
        stsandbox::CombatSandbox sb;
        sb.set_start(4.0f);
        combat_test::run(sb, 1, "X");
        combat_test::run(sb, 20 + wait);       // combo 1's last step is 21; the press comes on 22 + wait
        combat_test::run(sb, 1, "X");
        ST_EXPECT(sb.her().move == (wait == 9 ? StrikeMove::Combo2 : StrikeMove::Combo1));   // within 10 steps after
    }
    for (std::int32_t wait = 15; wait <= 16; ++wait) {
        stsandbox::CombatSandbox sb;
        sb.set_start(4.0f);
        ST_EXPECT(sb.wear_charm("quick_mainspring"));
        combat_test::run(sb, 1, "X");
        ST_EXPECT_EQ(sb.her().move_t.startup, 3);   // 4 x 0.75
        ST_EXPECT_EQ(sb.her().move_t.recovery, 9);  // 12 x 0.75
        combat_test::run(sb, 16 + wait);           // its last step is 17: the window is 10 + 6
        combat_test::run(sb, 1, "X");
        ST_EXPECT(sb.her().move == (wait == 15 ? StrikeMove::Combo2 : StrikeMove::Combo1));
    }
}

ST_TEST(combat_5_2_three_hits_then_the_combo_ends) {
    stsandbox::CombatSandbox sb;
    sb.set_start(4.0f);
    combat_test::run(sb, 1, "X");
    combat_test::run(sb, 13);
    combat_test::run(sb, 1, "X");   // step 15: combo 1's chain point has passed (recovery step 5)
    ST_EXPECT(sb.her().move == StrikeMove::Combo2);
    combat_test::run(sb, 13);
    combat_test::run(sb, 1, "X");   // step 29
    ST_EXPECT(sb.her().move == StrikeMove::Combo3);
    ST_EXPECT_EQ(sb.her().move_t.startup, 7);
    ST_EXPECT_EQ(sb.her().move_t.active, 8);
    ST_EXPECT_EQ(sb.her().move_t.recovery, 22);
    combat_test::run(sb, 36);
    ST_EXPECT(sb.her().act == HerAct::Free);   // the finisher's whole recovery: steps 29 .. 65
    combat_test::run(sb, 1, "X");
    ST_EXPECT(sb.her().move == StrikeMove::Combo1);   // the combo ended: a new one begins
}

ST_TEST(combat_5_2_air_slash_and_up_slash_boxes) {
    stsandbox::CombatSandbox sb;
    sb.set_start(4.0f);
    combat_test::run(sb, 1, "J");
    combat_test::run(sb, 9, "j");
    combat_test::run(sb, 1, "jX");
    ST_EXPECT(sb.her().move == StrikeMove::AirSlash);
    combat_test::run(sb, 4, "j");
    ST_EXPECT(her_strike_active(sb.her()));
    Box2 b = her_strike_box(sb.her(), sb.body(), false);
    ST_EXPECT_NEAR(b.lo.y - sb.body().pos.y, 0.0f, 1e-5);
    ST_EXPECT_NEAR(b.hi.x - sb.body().pos.x, 2.0f, 1e-5);
    stsandbox::CombatSandbox g;
    g.set_start(4.0f);
    combat_test::run(g, 1, "UX");   // W held: the up-slash, on the ground ...
    ST_EXPECT(g.her().move == StrikeMove::UpSlash);
    combat_test::run(g, 4, "U");
    b = her_strike_box(g.her(), g.body(), false);
    ST_EXPECT_NEAR(b.lo.x - g.body().pos.x, -0.6f, 1e-5);
    ST_EXPECT_NEAR(b.hi.x - g.body().pos.x, 0.9f, 1e-5);
    ST_EXPECT_NEAR(b.lo.y, 1.0f, 1e-5);
    ST_EXPECT_NEAR(b.hi.y, 3.0f, 1e-5);
    stsandbox::CombatSandbox a;
    a.set_start(4.0f);
    combat_test::run(a, 1, "J");
    combat_test::run(a, 5, "j");
    combat_test::run(a, 1, "jUX");   // ... and in the air
    ST_EXPECT(a.her().move == StrikeMove::UpSlash);
}

ST_TEST(combat_5_2_her_speed_held_to_35_percent_in_startup_and_active) {
    stsandbox::CombatSandbox sb;
    sb.set_arena(0.0f, 60.0f);
    sb.set_start(4.0f);
    combat_test::run(sb, 60, "r");
    ST_EXPECT_NEAR(sb.body().vel.x, 6.0f, 1e-4);
    float held = 0.0f;
    float after = 0.0f;
    for (std::int32_t step = 1; step <= 22; ++step) {
        sb.step(combat_test::keys("rX", step == 1));
        if (step >= 2 && step <= 10) held = std::fmax(held, std::fabs(sb.body().vel.x));
        if (step >= 11) after = std::fmax(after, std::fabs(sb.body().vel.x));
    }
    // 35 % of 6 m/s, plus at most one step of the ground acceleration (st_strike caps after the body moved)
    ST_EXPECT(held <= 0.35f * 6.0f + 6.0f / 0.065f / 120.0f + 1e-3f);
    ST_EXPECT(after > 5.0f);   // in recovery she runs again
}

ST_TEST(combat_5_2_hit_feel_freeze_6_energy_14_recoil_kick_and_8_on_a_kill) {
    stsandbox::CombatSandbox sb;
    sb.set_start(6.5f);
    sb.add_foe(combat_test::foe(FoeKind::Beetle, 5.0f, 0.0f));   // it faces left: she stands at its back
    combat_test::run(sb, 1, "l");
    sb.step(combat_test::keys("X", true));
    std::int32_t k = 0;
    while (!combat_test::has(sb.last_out(), CombatEventKind::Hit) && k < 20) {
        sb.step(combat_test::keys("", false));
        ++k;
    }
    ST_EXPECT_EQ(k, 4);   // the first active step
    const CombatOut& o = sb.last_out();
    ST_EXPECT_EQ(o.hitstop, 6);
    ST_EXPECT_NEAR(sb.her().energy, 14.0f, 1e-5);
    ST_EXPECT_NEAR(sb.world().foes[0].health, 7.0f, 1e-6);
    ST_EXPECT_NEAR(o.camera_kick.x, -0.08f, 1e-6);   // along the strike (she faces left)
    float recoil = o.requests.nudge_x;
    for (std::int32_t i = 0; i < 30; ++i) {
        sb.step(combat_test::keys("", false));
        recoil += sb.last_out().requests.nudge_x;
    }
    ST_EXPECT_NEAR(recoil, 0.25f, 1e-4);   // 0.25 m back, away from her facing
    // a kill freezes 8
    stsandbox::CombatSandbox kill;
    kill.set_start(6.5f);
    kill.add_foe(combat_test::foe(FoeKind::Beetle, 5.0f, 0.0f, 1.0f));
    combat_test::run(kill, 1, "l");
    kill.step(combat_test::keys("X", true));
    ST_EXPECT_EQ(combat_test::until(kill, CombatEventKind::FoeDied, 20), 4);
    ST_EXPECT_EQ(kill.last_out().hitstop, 8);
    ST_EXPECT(combat_test::has(kill.last_out(), CombatEventKind::SparksDropped));   // she breaks it into sparks
}

// ---- 5.5 the parry: timing, not pressing often (the balance pass of 2026-12-01) ----

namespace combat_test {

// 05:17 Golge Bekcisi with its double halberd alone; she stands still 3 m in front of it (inside the arena: the fight
// begins at once). The sandbox is played to the first step of the halberd's tell; `contact` is how many steps later its
// first slash reaches her body when she does nothing (found on a copy).
struct HalberdDuel {
    stsandbox::CombatSandbox sb;
    std::int32_t contact = -1;
};

HalberdDuel halberd_duel(bool mirror = false) {
    HalberdDuel h;
    stsandbox::CombatSandbox& sb = h.sb;
    sb.set_arena(0.0f, 40.0f);
    sb.set_start(25.0f);
    sb.set_keeper("golge_bekcisi", 6.0f, 34.0f, 28.0f);
    for (KeeperDef& d : sb.data_mut().keepers) {
        if (d.id == "golge_bekcisi") d.attacks.resize(1);   // the double halberd alone
    }
    if (mirror) sb.wear_charm("mirror_gear");
    run(sb, 2, "r");   // she faces it
    if (until(sb, CombatEventKind::KeeperTell, 2000) < 0) return h;
    stsandbox::CombatSandbox probe = sb;
    h.contact = until(probe, CombatEventKind::Hurt, 400);
    return h;
}

// The duel played with one strike pressed `press` steps after the tell's first step (1 = the next step): the step of
// its Parried event and of the first Hurt (-1 when none), within 60 steps of the press.
void play_press(const HalberdDuel& h, std::int32_t press, std::int32_t& parried_at, std::int32_t& hurt_at) {
    stsandbox::CombatSandbox sb = h.sb;
    parried_at = -1;
    hurt_at = -1;
    for (std::int32_t i = 1; i <= press + 60; ++i) {
        sb.step(keys(i == press ? "X" : "", true));
        if (parried_at < 0 && has(sb.last_out(), CombatEventKind::Parried)) parried_at = i;
        if (hurt_at < 0 && has(sb.last_out(), CombatEventKind::Hurt)) hurt_at = i;
    }
}

// Every press from `lo` to `hi` that meets the slash (a Parried event and no Hurt); `hurts` counts the others that hurt.
std::vector<std::int32_t> parrying_presses(const HalberdDuel& h, std::int32_t lo, std::int32_t hi, std::int32_t& hurts,
                                           std::int32_t& parry_step) {
    std::vector<std::int32_t> out;
    hurts = 0;
    parry_step = -1;
    for (std::int32_t p = lo; p <= hi; ++p) {
        std::int32_t parried = -1;
        std::int32_t hurt = -1;
        play_press(h, p, parried, hurt);
        if (parried > 0 && hurt < 0) {
            out.push_back(p);
            parry_step = parried;
        } else if (hurt > 0) {
            ++hurts;
        }
    }
    return out;
}

// The timing rule press by press: a press parries exactly when its strike is out - became active at most `window` steps
// before and still out (`out_steps`: its active steps, Ayna Dislisi's four more) - on the step the slash reaches her body,
// the step its Parried or Hurt event names. (The integration, 2026-12-01: with phase 1's movement combo 1's lunge carries
// her into the slash a step sooner for the earlier presses, so the slash's arrival depends on the press and the count of
// parrying presses is no longer exactly the active steps; the rule holds press by press.)
bool timing_rule_holds(const HalberdDuel& h, std::int32_t lo, std::int32_t hi, std::int32_t startup, std::int32_t out_steps,
                       std::int32_t window, std::int32_t& parries) {
    parries = 0;
    for (std::int32_t p = lo; p <= hi; ++p) {
        std::int32_t parried = -1;
        std::int32_t hurt = -1;
        play_press(h, p, parried, hurt);
        const std::int32_t arrival = parried > 0 ? parried : hurt;
        if (arrival < 0) return false;
        const std::int32_t age = arrival - (p + startup);
        const bool should = age >= 0 && age < out_steps && age <= window;
        if (should != (parried > 0 && hurt < 0)) return false;
        if (parried > 0) ++parries;
    }
    return true;
}

bool contiguous(const std::vector<std::int32_t>& v) {
    for (std::size_t i = 1; i < v.size(); ++i) {
        if (v[i] != v[i - 1] + 1) return false;
    }
    return !v.empty();
}

}  // namespace combat_test

ST_TEST(combat_5_5_a_strike_parries_only_when_it_is_out_as_the_blow_reaches_her) {
    // a press makes her strike come out `startup` steps later and stay out `active` steps; the slash meets her strike
    // only when it is out on the step the slash reaches her body: of all the presses before and after, exactly `active`
    // neighbouring ones parry, the last of them makes her strike come out on that very step, and every other press
    // (too early: her strike in its recovery; too late: the slash already on her) gets her hurt
    const combat_test::HalberdDuel h = combat_test::halberd_duel();
    ST_EXPECT(h.contact > 20);
    if (h.contact <= 20) return;
    const MoveTuning c1 = move_tuning(h.sb.data().moves, StrikeMove::Combo1);
    ST_EXPECT_EQ(h.sb.data().her.parry_window_steps, 8);   // the data's window (her 6 active steps bound it first)
    std::int32_t hurts = 0;
    std::int32_t parry_step = -1;
    const std::vector<std::int32_t> ok = combat_test::parrying_presses(h, h.contact - 16, h.contact + 4, hurts, parry_step);
    ST_EXPECT(combat_test::contiguous(ok));
    std::int32_t parries = 0;
    ST_EXPECT(combat_test::timing_rule_holds(h, h.contact - 16, h.contact + 4, c1.startup, c1.active,
                                             h.sb.data().her.parry_window_steps, parries));
    ST_EXPECT(parries >= c1.active && parries <= c1.active + 1);   // the active steps (one more: the lunge's earlier arrival)
    ST_EXPECT_EQ(hurts, 21 - static_cast<std::int32_t>(ok.size()));   // every other press: hurt
    if (ok.empty()) return;
    ST_EXPECT_EQ(parry_step, ok.back() + c1.startup);   // the latest press: out on the step the slash arrives (age 0)
    std::int32_t parried = -1;
    std::int32_t hurt = -1;
    combat_test::play_press(h, ok.front() - 1, parried, hurt);   // a step earlier: in its recovery when it arrives
    ST_EXPECT_EQ(parried, -1);
    ST_EXPECT(hurt > 0);
    combat_test::play_press(h, ok.back() + 1, parried, hurt);    // a step later: the slash reached her first
    ST_EXPECT_EQ(parried, -1);
    ST_EXPECT(hurt > 0);
}

ST_TEST(combat_5_5_a_blow_that_reached_her_is_never_met_later) {
    // invulnerable, she lets the slash reach her and strikes into it while it is still out (14 active steps): the old
    // rule (any overlap of her active box with an active blow) parried it; the timing rule does not, the blow has
    // already met her
    combat_test::HalberdDuel h = combat_test::halberd_duel();
    ST_EXPECT(h.contact > 20);
    if (h.contact <= 20) return;
    std::int32_t hurts = 0;
    std::int32_t parry_step = -1;
    const std::vector<std::int32_t> ok = combat_test::parrying_presses(h, h.contact - 16, h.contact + 4, hurts, parry_step);
    ST_EXPECT(!ok.empty());
    if (ok.empty()) return;
    h.sb.her_mut().invulnerable_left = 400;
    for (std::int32_t late = 1; late <= 6; ++late) {
        std::int32_t parried = -1;
        std::int32_t hurt = -1;
        combat_test::play_press(h, ok.back() + late, parried, hurt);
        ST_EXPECT_EQ(parried, -1);
        ST_EXPECT_EQ(hurt, -1);   // invulnerable: no hurt either
    }
    std::int32_t parried = -1;
    std::int32_t hurt = -1;
    combat_test::play_press(h, ok.back(), parried, hurt);   // out as it arrives: met
    ST_EXPECT(parried > 0);
}

ST_TEST(combat_5_5_the_window_is_data_and_ayna_dislisi_widens_it_by_4) {
    const MoveTuning c1 = move_tuning(combat_defaults().moves, StrikeMove::Combo1);
    std::int32_t hurts = 0;
    std::int32_t parry_step = -1;
    {
        // parry_window_steps 2: only a strike at most 2 steps old when the slash arrives meets it (3 presses)
        combat_test::HalberdDuel h = combat_test::halberd_duel();
        ST_EXPECT(h.contact > 20);
        if (h.contact <= 20) return;
        h.sb.data_mut().her.parry_window_steps = 2;
        const std::vector<std::int32_t> ok = combat_test::parrying_presses(h, h.contact - 16, h.contact + 4, hurts, parry_step);
        ST_EXPECT(combat_test::contiguous(ok));
        std::int32_t parries = 0;
        ST_EXPECT(combat_test::timing_rule_holds(h, h.contact - 16, h.contact + 4, c1.startup, c1.active, 2, parries));
        ST_EXPECT(ok.size() >= 3u && ok.size() <= 4u);   // ages 0, 1, 2 (one twice: the lunge's earlier arrival)
    }
    {
        // Ayna Dislisi (8.3): her box parries 4 steps past its active ones and the window is 8 + 4: active + 4 presses
        combat_test::HalberdDuel mirror = combat_test::halberd_duel(true);
        ST_EXPECT(mirror.contact > 20);
        if (mirror.contact <= 20) return;
        ST_EXPECT_EQ(mirror.sb.mods().parry_window_add, 4);
        const std::vector<std::int32_t> ok =
            combat_test::parrying_presses(mirror, mirror.contact - 20, mirror.contact + 4, hurts, parry_step);
        ST_EXPECT(combat_test::contiguous(ok));
        std::int32_t parries = 0;
        ST_EXPECT(combat_test::timing_rule_holds(mirror, mirror.contact - 20, mirror.contact + 4, c1.startup, c1.active + 4,
                                                 mirror.sb.data().her.parry_window_steps + 4, parries));
        ST_EXPECT(static_cast<std::int32_t>(ok.size()) >= c1.active + 4 && static_cast<std::int32_t>(ok.size()) <= c1.active + 5);
    }
}

// ---- 5.3 the pogo and the plant ----

ST_TEST(combat_5_3_pogo_bounces_off_a_crate_1_25_m_and_gives_her_air_back) {
    stsandbox::CombatSandbox sb;
    sb.add_breakable(combat_test::crate(10.0f));
    sb.begin();
    combat_test::lift(sb, 10.0f, 2.5f);
    sb.body_mut().air_jumps_left = 0;   // her double jump is spent
    sb.step(combat_test::keys("DX", true));
    ST_EXPECT(sb.strike().phase == StrikePhase::Plant);   // st_strike's down strike: it seeks iron ...
    ST_EXPECT(sb.her().move == StrikeMove::Pogo);          // ... and the fight's pogo shares its window
    const std::int32_t k = combat_test::until(sb, CombatEventKind::Bounced, 32);
    ST_EXPECT(k > 3 && k < 31);
    const CombatEvent* e = combat_test::find(sb.last_out(), CombatEventKind::Bounced);
    ST_EXPECT(e != nullptr && e->links_breath);
    ST_EXPECT(e != nullptr && e->breath_key == combat_breath_key(TargetKind::Breakable, 0));
    ST_EXPECT_EQ(sb.body().air_jumps_left, 1);
    ST_EXPECT(sb.body().vel.y > 0.0f);
    ST_EXPECT(sb.strike().phase == StrikePhase::Idle);   // the plant put away
    ST_EXPECT_NEAR(sb.world().breakables[0].health, 1.0f, 1e-6);
    ST_EXPECT(sb.last_out().hitstop_vertical);
    const float y0 = sb.body().pos.y;
    float top = y0;
    for (std::int32_t i = 0; i < 120; ++i) {
        sb.step(combat_test::keys("", false));
        top = std::fmax(top, sb.body().pos.y);
    }
    ST_EXPECT_NEAR(top - y0, 1.25f, 0.02f);
    ST_EXPECT(!combat_test::has(sb.last_out(), CombatEventKind::Bounced));   // once per down strike
}

ST_TEST(combat_15_9_iron_in_the_capsule_is_the_plant_never_the_pogo) {
    stsandbox::CombatSandbox sb;
    sb.add_bollard(10.0f);
    sb.add_breakable(combat_test::crate(10.6f));   // a pogo target in the box too
    sb.begin();
    combat_test::lift(sb, 10.0f, 1.5f);
    sb.step(combat_test::keys("DX", true));
    ST_EXPECT(sb.strike().phase == StrikePhase::Plant);
    ST_EXPECT(sb.strike().latched >= 0);                   // iron first: the plant, exactly as today
    ST_EXPECT(sb.her().move != StrikeMove::Pogo);
    bool bounced = false;
    for (std::int32_t i = 0; i < 60; ++i) {
        sb.step(combat_test::keys("", false));
        bounced = bounced || combat_test::has(sb.last_out(), CombatEventKind::Bounced);
    }
    ST_EXPECT(!bounced);
    ST_EXPECT_NEAR(sb.world().breakables[0].health, 2.0f, 1e-6);
}

ST_TEST(combat_15_9_the_window_is_asked_every_step_and_ends_with_the_plants) {
    // REWORK 15.9: a down strike in the air checks every step of its window (st_strike's plant window: the press step and
    // 31 more) for a pogo target, and ends with the window when it finds none. Builder 3/4 (2026-12-01): the crate's
    // heights are taken from the body's own fall during the window (its apex hang and gravity are the movement pass's
    // numbers and change with it; the fixed 3.2 m of the first version was out of reach for the whole window once the
    // hang held her to a 0.6 m fall). The rule and its code were right; the test's height was not.
    const CombatData d = combat_defaults();
    const float reach_below = -move_tuning(d.moves, StrikeMove::Pogo).box.y0;                              // 1.4 m
    const float crate_top = d.breakables.kinds[static_cast<std::size_t>(BreakableKind::Crate)].size.y;   // 0.8 m
    auto fall_after = [](std::int32_t steps) {   // her feet's fall `steps` steps after a down strike's press, from rest
        stsandbox::CombatSandbox probe;
        probe.begin();
        combat_test::lift(probe, 10.0f, 30.0f);
        probe.step(combat_test::keys("DX", true));
        combat_test::run(probe, steps);
        return 30.0f - probe.body().pos.y;
    };
    // the crate comes into the box on the 24th step of the window: the bounce is on that step, not before
    stsandbox::CombatSandbox sb;
    sb.add_breakable(combat_test::crate(10.0f));
    sb.begin();
    combat_test::lift(sb, 10.0f, crate_top + reach_below + fall_after(24) - 0.002f);
    sb.step(combat_test::keys("DX", true));
    const std::int32_t k = combat_test::until(sb, CombatEventKind::Bounced, 40);
    ST_EXPECT(k > 20 && k < 32);
    ST_EXPECT_EQ(k, 24);
    // it would come into the box four steps after the window: nothing, the window ended, she falls
    stsandbox::CombatSandbox late;
    late.add_breakable(combat_test::crate(10.0f));
    late.begin();
    combat_test::lift(late, 10.0f, crate_top + reach_below + fall_after(35));
    late.step(combat_test::keys("DX", true));
    ST_EXPECT_EQ(combat_test::until(late, CombatEventKind::Bounced, 120), -1);
    ST_EXPECT(late.her().act == HerAct::Free);
    ST_EXPECT(late.strike().phase == StrikePhase::Idle);
}

ST_TEST(combat_5_3_pogo_on_a_plain_lamp_head_lights_it_under_the_hour_rule) {
    stsandbox::CombatSandbox sb;
    sb.set_pole(true, 317);
    StrikeLamp unlit;
    add_lamp_post(sb.strike_world_mut(), "post_0", 10.0f, 0.0f, unlit, plain_lamp_post());
    sb.begin();
    sb.her_mut().flames = 2;
    combat_test::lift(sb, 10.0f, 3.4f);
    sb.step(combat_test::keys("DX", true));
    ST_EXPECT_EQ(combat_test::until(sb, CombatEventKind::Bounced, 32), 3);   // the box is armed from the 4th step
    const CombatEvent* e = combat_test::find(sb.last_out(), CombatEventKind::Bounced);
    ST_EXPECT(e != nullptr && e->target == TargetKind::Lamp && !e->links_breath);   // it links as a contact
    ST_EXPECT(sb.strike_world().lamps[0].lit);
    ST_EXPECT_EQ(sb.strike_world().lamps[0].hour_min, 317);
    ST_EXPECT(combat_test::has(sb.last_out(), CombatEventKind::Checkpoint));
    ST_EXPECT_EQ(sb.her().flames, 4);   // + 2
    ST_EXPECT_EQ(sb.her().checkpoint_lamp, 0);
}
