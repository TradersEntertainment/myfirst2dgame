// st_foes.h - the things of the fight that are neither her nor a keeper (docs/design/REWORK_2026_12.md 5.0, 5.6, 8.1):
// the ash moth (Kul Guvesi), the rust gear beetle (Pas Carki Bocegi) and the smoke crow (Duman Kargasi) with their
// elders; the projectiles every side throws (embers, feathers, orbs, shock waves, spanners, saws, fire columns, her
// sun-crescent wave, the echo); the loot sparks that fly out, bounce and settle; breakable crates, niches and cracked
// floors; hazards and hanging pogo bulbs; and the minimal terrain the foes, the sparks, Lokum and his shell walk, land
// and stop on (a read-only view over the loop's st::Collision, so they and her body see one world).
//
// Owner: builder 1 (with st_combat). Numbers: combat.json "foes", "projectiles", "loot", "sparks", "breakables"; the
// defaults below are the design's (marked [arch] where the design is silent). The fiction (5.0): they are not alive and
// nothing of them bleeds; cut through, they break into sparks of light. Each carries its place's hour (FoeSpawn).
//
// How the world uses it (st_combat.cpp step_combat; the foes never touch her body, her vessel or the lamps' flames
// themselves: they hand the world attack boxes, projectile spawns and a lamp to put out):
//   foe_init(f, spawn, layout_index, t);                      once per spawn, again when her light goes out
//   step_foe(f, t, in, out, events);                          every world step (not in a hit-stop, A8.1)
//   foe_take_hit(f, t, hit, events, step) / foe_parried(...)  from the world's hit resolution
//   projectile_init / step_projectile / projectile_reflect;  sparks_drop / step_spark;  breakable_init / _take_hit
//
// Contract: no allocation in a step; chance only through the Rng the world passes in (FoeStepIn::rng); the same
// inputs give bit-equal states (st_combat's combat_digest hashes every field below).
//
// Portable C++17/20 (TECH_SPEC 4.1).
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>

#include "st_body.h"
#include "st_combat_types.h"
#include "st_math.h"
#include "st_rng.h"
#include "st_strike.h"

namespace st {

namespace json {
class Value;
class Diag;
}  // namespace json

// =============================================================================================
// The terrain (implemented in the architecture pass: builders 1, 2 and 4 share it from the start)
// =============================================================================================

// Who asks. A Barrier with lokum_only stops Lokum and his shell only (st_body.h); one-way ledges are floors from above
// for everyone and never walls.
enum class TerrainUser : std::uint8_t { Foe, Lokum, Shell, Spark, Projectile };

// A read-only view over the loop's collision (the lab's strip, a chapter, a dungeon, the sandbox's arena).
struct TerrainView {
    const Collision* collision = nullptr;  // null: no terrain (everything floats; tests)
    float floor_slope_tan = 1.0f;          // the body's max_floor_slope_tan: steeper segments are walls
};

TerrainView terrain_of(const Collision& c, const BodyTuning& bt);

// The highest floor under x whose surface lies in [from_y - max_drop, from_y + step_up]. False: none.
bool terrain_floor_below(const TerrainView& t, TerrainUser who, float x, float from_y, float step_up, float max_drop,
                         float& floor_y);
// A box of half width hw and height h standing at `feet`, moved by dx: the allowed signed move (walls and solid
// floors' edges stop it; parts below feet.y + step_up are left to the floor search, as the body does). hit: a wall
// stopped it.
float terrain_sweep_x(const TerrainView& t, TerrainUser who, Vec2 feet, float hw, float h, float step_up, float dx,
                      bool& hit);
// Whether a solid (non one-way) segment usable by `who` crosses the box.
bool terrain_box_blocked(const TerrainView& t, TerrainUser who, const Box2& b);
// A point moving from a to b (a projectile, a spark, the slam): the fraction 0..1 of the way where it first meets a
// segment usable by `who` (one-way ledges only from above, when `floors_from_above`), and that segment's index.
// False: a clear path.
bool terrain_ray(const TerrainView& t, TerrainUser who, Vec2 a, Vec2 b, bool floors_from_above, float& frac,
                 std::int32_t& segment);

// =============================================================================================
// The foes (5.6)
// =============================================================================================

enum class FoeKind : std::uint8_t { Moth, Beetle, Crow, Count };
constexpr std::size_t foe_kind_count = static_cast<std::size_t>(FoeKind::Count);

// Their attacks (the value of FoeTell / FoeAttack events, AttackBox::attack).
enum class FoeAttackId : std::uint8_t { None, Dive, Ember, ClawSnap, CounterSlam, Feathers, CrowDive };

// What a foe is doing. Presentation reads it (poses: the tell's pose and light, the recovery's window).
enum class FoeMode : std::uint8_t {
    Idle,        // at home (the moth hovers, the beetle stands, the crow glides)
    Patrol,      // the beetle walks its patrol
    Approach,    // aware of her: closing in (the moth keeps its distance, the crow circles over her)
    Turn,        // the beetle turning to her (slowly: 0.5 s)
    BackOff,     // the moth backing away from her
    Tell,        // an attack's anticipation (its tell)
    Attack,      // an attack's active steps
    Recover,     // an attack's recovery (the window to punish)
    HitReact,    // thrown back, no attack for hurt_react_steps
    Stunned,     // a parry's stagger (the moth fallen, the crow crashed, the beetle's armour broken)
    Flipped,     // the beetle on its back (Lokum's shell): no armour, x1.5 damage
    SeekLamp,    // the moth flying to a lit lamp's head
    Settled,     // the moth on the lamp's head: it puts it out after lamp_settle_steps
    Climb,       // the crow climbing back after its dive
    Dying,       // breaking into ash and sparks (death_steps)
    Dead,        // gone until her light goes out
};

// ---- tunings (combat.json "foes") ----

struct FoeCommonTuning {
    float scale = 0.8f;                     // 3.4: Lokum and the common foes at 0.80 x (boxes below are at this scale)
    std::int32_t hurt_react_steps = 10;     // 5.6: thrown back, 10 steps without attacking
    float knockback_speed = 2.5f;           // 5.2: light foes thrown back 2.5 m/s ...
    std::int32_t knockback_steps = 8;       // ... for 8 steps
    std::int32_t death_steps = 42;          // 5.6: breaks into ash and sparks in 0.35 s
    std::int32_t flash_steps = 3;           // 5.2: the white-gold flash on its material
    float elder_tell_mult = 0.85f;          // 5.6: elders' tells 15 % shorter
    float notice_forget = 14.0f;            // [arch] m: an aware foe forgets her beyond this (back home)
    float gravity = 30.0f;                  // [arch] m/s^2: a foe falling (a crashed crow, a fallen moth, a beetle off an
                                            // edge)
    float step_up = 0.2f;                   // [arch] m: a walking foe steps up and down this much (the body's 0.20)
};

struct MothTuning {
    float health = 5.0f;                    // 5.6: 5 (4 - 6)
    float elder_health = 10.0f;
    FacingBox hurt = {-0.32f, 0.32f, -0.22f, 0.22f};   // [arch] about its body's centre
    float wing_hz = 10.0f;                  // presentation: wings beat at 10 Hz
    float hover_amplitude = 0.3f;           // hovers about its home +- 0.3 m ...
    float hover_hz = 1.2f;                  // ... at 1.2 Hz
    float fly_speed = 2.5f;                 // [arch] m/s cruising
    float notice_range = 7.0f;              // notices her within 7 m
    float keep_distance = 3.5f;             // keeps 3.5 m away
    float back_off_range = 2.2f;            // backs off when she comes within 2.2 m ...
    float back_off_speed = 3.0f;            // ... at 3 m/s
    std::int32_t dive_every_steps = 288;    // the dive every 2.4 s
    std::int32_t dive_tell_steps = 42;      // wings fold, its glow brightens
    float dive_speed = 9.0f;                // straight at her position as it was at the tell's start
    std::int32_t dive_max_steps = 60;       // at most 0.5 s
    FacingBox dive_box = {-0.35f, 0.35f, -0.25f, 0.25f};   // [arch] the body striking, about its centre
    float dive_damage = 1.0f;
    std::int32_t dive_stun_steps = 180;     // parried: it falls and lies stunned 1.5 s
    std::int32_t dive_recovery_steps = 72;  // 0.6 s low and slow (the window) ...
    float recovery_speed = 0.8f;            // [arch] ... m/s
    std::int32_t pair_delay_steps = 84;     // in pairs the second dives 0.7 s after the first, from the other side
    std::int32_t ember_every_steps = 480;   // the ember every 4 s ...
    float ember_range_lo = 3.0f;            // ... at 3 - 7 m
    float ember_range_hi = 7.0f;
    std::int32_t ember_tell_steps = 36;     // tell 0.3 s
    float lamp_hunt_range = 9.0f;           // a lit lamp within 9 m of its home ...
    float lamp_her_clear = 5.0f;            // ... and she more than 5 m from that lamp: it flies to the lamp's head
    std::int32_t lamp_settle_steps = 240;   // settled 2.0 s: the lamp goes out (its hour is lost)
    float settled_damage_mult = 2.0f;       // struck while settled: it falls and takes double damage
    std::int32_t settled_fall_stun_steps = 120;  // [arch] how long it lies after that fall
    Vec2 lamp_perch = {0.0f, 0.3f};         // [arch] where it settles: the lamp's flame + this (on the lamp's head)
};

struct BeetleTuning {
    float health = 8.0f;                    // 5.6: 8 (6 - 9)
    float elder_health = 14.0f;
    FacingBox hurt = {-0.45f, 0.45f, 0.0f, 0.62f};    // [arch] from its feet
    std::int32_t hop_every_steps = 48;      // walks with a hop every 0.4 s
    float hop_height = 0.12f;               // [arch] presentation
    float patrol_speed = 0.8f;              // [arch]
    float patrol_range = 3.0f;              // [arch] +- m about home when the layout gives none
    float notice_range = 6.0f;              // notices her within 6 m
    std::int32_t turn_steps = 60;           // turns to her slowly: 0.5 s
    float advance_speed = 1.4f;             // advances at 1.4 m/s ...
    float stop_range = 1.0f;                // [arch] ... until she is this near (foes never block bodies: it stops)
    float claw_range = 1.5f;                // the claw snap within 1.5 m:
    std::int32_t claw_tell_steps = 48;      // tell 0.4 s (claws open, a rattle)
    std::int32_t claw_active_steps = 8;
    FacingBox claw_box = {0.0f, 1.5f, 0.0f, 0.75f};   // 0 .. 1.5 m ahead (height [arch])
    float claw_damage = 1.0f;
    std::int32_t claw_recovery_steps = 84;  // 0.7 s
    std::int32_t armour_break_stun_steps = 144;  // parried: the armour breaks for good, stunned 1.2 s
    float block_push_back = 0.6f;           // a blocked strike pushes her back 0.6 m
    std::int32_t blocks_to_counter = 2;     // two blocked strikes within ...
    std::int32_t block_window_steps = 180;  // ... 1.5 s and it counter-slams:
    std::int32_t counter_tell_steps = 30;   // tell 0.25 s
    std::int32_t counter_active_steps = 8;
    FacingBox counter_box = {0.0f, 1.7f, 0.0f, 0.9f}; // 0 .. 1.7 m ahead
    float counter_damage = 1.0f;
    std::int32_t counter_recovery_steps = 84;    // [arch] as the claw's
    std::int32_t flip_steps = 360;          // Lokum's shell flips it: on its back 3.0 s ...
    float flipped_damage_mult = 1.5f;       // ... no armour, x1.5 damage
};

struct CrowTuning {
    float health = 6.0f;                    // 5.6: 6 (5 - 7)
    float elder_health = 12.0f;
    FacingBox hurt = {-0.40f, 0.40f, -0.22f, 0.22f};  // [arch] about its centre
    float glide_lo = 4.0f;                  // glides 4 - 6 m above the ground, circling over her
    float glide_hi = 6.0f;
    float circle_speed = 3.0f;              // [arch] m/s along its circle over her ...
    float circle_radius = 2.5f;             // [arch] ... of this radius (x about her, y about the middle of the glide band)
    float glide_speed = 5.0f;               // [arch] m/s: the most it flies to keep to its circle
    float notice_range = 9.0f;              // [arch]
    std::int32_t feather_tell_steps = 48;   // feathers: tell 0.4 s (wings spread)
    std::int32_t feathers = 2;              // two feathers ...
    std::int32_t elder_feathers = 3;        // (elders three)
    std::int32_t feather_gap_steps = 30;    // ... 0.25 s apart, each aimed at her
    std::int32_t dive_after_steps = 96;     // 0.8 s later the dive:
    std::int32_t dive_tell_steps = 60;      // tell 0.5 s (wings tucked, a caw, an eye glints)
    float dive_speed = 12.0f;               // diagonal at her position as it was at the tell's start ...
    float dive_max_distance = 8.0f;         // ... until the ground or 8 m
    FacingBox dive_box = {-0.4f, 0.4f, -0.3f, 0.3f};  // [arch] about its centre
    float dive_damage = 1.0f;
    std::int32_t dive_stun_steps = 240;     // parried: it crashes and lies stunned 2.0 s ...
    float stunned_damage_mult = 1.5f;       // ... taking x1.5 damage
    std::int32_t dive_recovery_steps = 96;  // otherwise recovery 0.8 s on the ground (the window) ...
    float climb_speed = 4.0f;               // ... then it climbs at 4 m/s
    std::int32_t cycle_rest_steps = 144;    // the cycle again after 1.2 s
    std::int32_t elder_dives = 2;           // elders: three feathers and two dives
};

struct FoeTunings {
    FoeCommonTuning common;
    MothTuning moth;
    BeetleTuning beetle;
    CrowTuning crow;
};

FoeTunings foe_defaults();
// Reads combat.json "foes" ({"about", "common", "moth", "beetle", "crow"}): a missing key warns and keeps its default;
// an unknown key, a wrong type or a value out of range is an error. Boxes are [x0, x1, y0, y1].
bool parse_foe_tunings(const json::Value& v, FoeTunings& out, json::Diag& diag);

// ---- one foe placed by the chapter (st_combat.h CombatLayout) ----

struct FoeSpawn {
    std::string id;                         // "moth_3" (records and logs)
    FoeKind kind = FoeKind::Moth;
    bool elder = false;                     // 5.6: from chapter II
    Vec2 home;                              // flyers: their body's centre; the beetle: its feet
    float patrol_lo = 0.0f;                 // the beetle's patrol (x); equal: home +- BeetleTuning::patrol_range
    float patrol_hi = 0.0f;
    std::int32_t hour_min = -1;             // its place's hour (5.0): a cut or a parry kindles her capped staff with it
    bool fragment = false;                  // an elder marked to drop a mainspring fragment (5.6)
    std::int32_t pair = -1;                 // moths of one pair share this id (the second dives 0.7 s later)
    float health = 0.0f;                    // > 0: overrides the kind's health (4 - 6 moth, 6 - 9 beetle, 5 - 7 crow)
};

// One foe's runtime state. Plain data (no strings: the id lives in the layout, layout_index points at it).
struct Foe {
    bool used = false;                      // the slot holds a foe (dead ones too, until her light goes out)
    std::int32_t layout_index = -1;
    FoeKind kind = FoeKind::Moth;
    bool elder = false;
    std::int32_t hour_min = -1;
    bool fragment = false;
    std::int32_t partner = -1;              // the pair partner's foe slot (-1 none)
    std::int32_t pair_role = 0;             // 0 first, 1 second (dives pair_delay_steps after the first)
    Vec2 home;
    float patrol_lo = 0.0f;
    float patrol_hi = 0.0f;
    // body
    Vec2 pos;                               // flyers: body centre; beetle: feet
    Vec2 vel;
    std::int32_t facing = -1;
    bool grounded = false;                  // the beetle on its floor; a crashed crow / a fallen moth
    float health = 0.0f;
    float max_health = 0.0f;
    bool armour = true;                     // the beetle's front armour (broken for good by a parry)
    // behaviour
    FoeMode mode = FoeMode::Idle;
    std::int32_t mode_steps = 0;            // steps in this mode
    bool aware = false;                     // it noticed her
    FoeAttackId attack = FoeAttackId::None; // the attack under way (Tell / Attack / Recover)
    std::int32_t attack_steps = 0;
    Vec2 aim;                               // the dive's target: her position at the tell's start
    Vec2 dive_dir;
    float dive_travel = 0.0f;
    std::int32_t attack_timer = 0;          // steps until its next dive / feather volley
    std::int32_t ember_timer = 0;           // the moth's ember
    std::int32_t volley_left = 0;           // feathers still to throw in this volley
    std::int32_t dives_left = 0;            // dives still to make in this cycle (elders: two)
    std::int32_t blocks = 0;                // blocked strikes in the current window (the beetle)
    std::int32_t block_window_left = 0;
    std::int32_t turn_left = 0;             // the beetle's slow turn
    std::int32_t hop_phase = 0;             // the beetle's hop (presentation)
    std::int32_t stun_left = 0;
    std::int32_t react_left = 0;            // hit reaction: no attack while > 0
    Vec2 knock_vel;
    std::int32_t knock_left = 0;
    std::int32_t lamp = -1;                 // the moth's lamp (seeking / settled)
    std::int32_t settle_left = 0;
    std::int32_t flash_left = 0;            // the white-gold flash (presentation)
    std::int32_t death_left = 0;
    std::int32_t anim = 0;                  // a free-running presentation counter (wing beats)
};

// What one foe step reads (the world fills it).
struct FoeStepIn {
    Vec2 her_feet;
    Vec2 her_centre;                        // her body box's centre
    Vec2 her_vel;
    bool her_grounded = true;
    bool her_light_out = false;             // kneeling or fading: the foes hold back
    TerrainView terrain;
    const StrikeWorld* lamps = nullptr;     // lamp flames and their lit flags (the moth hunts light)
    const PoleFlame* pole = nullptr;        // her pole (a burning source for moth_may_put_out's first guard)
    std::int32_t checkpoint_lamp = -1;      // the current checkpoint lamp (a moth never puts it out)
    const Foe* partner = nullptr;           // the pair partner's state, or null
    Rng* rng = nullptr;                     // the world's (foes step in slot order)
    std::uint32_t step = 0;                 // the body step
};

// What one foe step hands the world.
struct FoeStepOut {
    std::int32_t box_count = 0;
    std::array<AttackBox, combat_max_attack_boxes> boxes = {};
    std::int32_t spawn_count = 0;
    std::array<ProjectileSpawn, combat_max_spawns> spawns = {};
    std::int32_t lamp_out = -1;             // a lamp it put out this step (the world clears that lamp's flame)
    void clear() {
        box_count = 0;
        spawn_count = 0;
        lamp_out = -1;
    }
};

void foe_init(Foe& f, const FoeSpawn& s, std::int32_t layout_index, const FoeTunings& t);
// One world step (not a hit-stop step; during the world's slow, only on the steps the world lets it run).
void step_foe(Foe& f, const FoeTunings& t, const FoeStepIn& in, FoeStepOut& out, CombatEvents& events);
// A hit (her strike, wave, echo, slam, burn, a reflected projectile, Lokum's shell, a lamp's ring). The foe's rules:
// the beetle's armour, the settled moth's double damage, the crashed crow's x1.5, the flipped beetle's x1.5, the
// elder's no-knockback from a normal hit, death. Events: Hit is the world's; FoeArmourBroken / FoeFlipped /
// FoeStunned / FoeDied are pushed here.
HitResult foe_take_hit(Foe& f, const FoeTunings& t, const HitInfo& hit, CombatEvents& events, std::uint32_t step);
// Her strike met its active, parryable attack (5.5): its stagger by its own rule (the moth falls stunned 1.5 s, the
// beetle's armour breaks and it is stunned 1.2 s, the crow crashes stunned 2.0 s).
HitResult foe_parried(Foe& f, const FoeTunings& t, const HitInfo& her_strike, CombatEvents& events, std::uint32_t step);
// Its hurt box in the scene (invalid when it cannot be hit: dying, dead).
Box2 foe_hurt_box(const Foe& f, const FoeTunings& t);
// Its active attack boxes now, from its state alone (without stepping it): step_foe hands the same in FoeStepOut; the
// world asks this on a step it does not step the foes (05:17 Agir Cekim's slow). Returns the count.
std::int32_t foe_attack_boxes(const Foe& f, const FoeTunings& t, std::array<AttackBox, combat_max_attack_boxes>& out);
// The centre of its hurt box (where reflections fly back to, where its sparks leave), valid while used.
Vec2 foe_centre(const Foe& f, const FoeTunings& t);
bool foe_alive(const Foe& f);               // used, not dying, not dead
bool foe_engaged(const Foe& f);             // alive and aware of her (the fight is on)
float foe_max_health(FoeKind k, bool elder, const FoeTunings& t);
// REWORK 15.14 (moths and lamps, combat chapters): whether a moth may put lamp `lamp` out. Never a lamp that is unlit,
// fixed (R1.6) or Lokum's candle, never the current checkpoint lamp, and never the only burning source (the other lit
// lamps and her lit pole) of an hour that an unlit counted lamp (neither fixed nor Lokum's) takes ([from, to) with the
// midnight wrap, or any hour). Implemented in the architecture pass (a pure rule over the lamps).
bool moth_may_put_out(const StrikeWorld& w, const PoleFlame& pole, std::int32_t lamp, std::int32_t checkpoint_lamp);

// =============================================================================================
// Projectiles (combat.json "projectiles")
// =============================================================================================

struct ProjectileTuning {
    float speed = 5.0f;                     // m/s
    std::int32_t life_steps = 240;
    Vec2 half = {0.15f, 0.15f};             // its box's half size [arch]
    float damage = 1.0f;
    float poise = 0.0f;                     // on a keeper (0: the framework's)
    bool reflectable = false;               // her active strike sends it back at reflect_speed_mult x (5.5)
    bool pogoable = false;                  // her pogo bounces off it (5.3)
    bool floor_bound = false;               // rides the floor (shock waves, saws)
    bool walls_stop = true;                 // a wall ends it
    bool pierces = false;                   // passes through targets, each once (her wave, the echo)
    bool pierces_armour = false;
    float turn_deg_s = 0.0f;                // turns toward her (the orb: 40 deg/s ...)
    std::int32_t turn_steps = 0;            // ... for 1.5 s
    float gravity = 0.0f;                   // m/s^2 (keeper embers fall)
    std::int32_t tell_steps = 0;            // a fire column glows this long on the ground before it rises
    float reflected_damage = 0.0f;          // > 0: the damage when it comes back at its source (feather 2, orb 3)
    float reflected_poise = 0.0f;           // (orb 2)
};

struct ProjectileTunings {
    std::array<ProjectileTuning, projectile_kind_count> kinds;
};

ProjectileTunings projectile_defaults();
// Reads combat.json "projectiles" ({"about", "<kind key>": {...}}); every kind's object as ProjectileTuning.
bool parse_projectile_tunings(const json::Value& v, ProjectileTunings& out, json::Diag& diag);

struct Projectile {
    bool live = false;
    ProjectileKind kind = ProjectileKind::Ember;
    Faction faction = Faction::Foe;
    Vec2 pos;
    Vec2 vel;
    Vec2 half;
    std::int32_t age = 0;
    std::int32_t life = 0;
    std::int32_t delay = 0;                 // a fire column's tell still to run (no hit while > 0)
    TargetKind source_kind = TargetKind::Foe;
    std::int32_t source = -1;
    float damage = 0.0f;
    float poise = 0.0f;
    bool reflected = false;
    std::uint32_t reflect_swing = 0;        // the swing that sent it back (never twice in one swing)
    std::uint64_t hit_foes = 0;             // foes it has hit (pierce memory, by slot)
    bool hit_keeper = false;
    std::uint64_t hit_breakables = 0;
};

void projectile_init(Projectile& p, const ProjectileSpawn& s, const ProjectileTunings& t);
// One world step: moves, turns toward `her_centre` while it may, rides the floor, falls, ages; a wall or its life
// ends it (live = false).
void step_projectile(Projectile& p, const ProjectileTunings& t, const TerrainView& terrain, Vec2 her_centre);
Box2 projectile_box(const Projectile& p);
bool projectile_active(const Projectile& p);   // live and past its delay (a fire column glowing does not hurt)
// 5.5: sent back toward `toward` at speed_mult x its speed; it becomes hers (faction Lale) and carries its reflected
// damage and poise.
void projectile_reflect(Projectile& p, Vec2 toward, float speed_mult, const ProjectileTunings& t, std::uint32_t swing);

// =============================================================================================
// Loot sparks (8.1; combat.json "loot", "sparks")
// =============================================================================================

struct LootTuning {
    std::int32_t moth = 3;
    std::int32_t crow = 4;
    std::int32_t beetle = 5;
    std::int32_t elder = 12;
    std::int32_t guardian = 25;
    std::int32_t keeper = 40;
    std::int32_t crate_lo = 2;              // a breakable crate 2 - 6
    std::int32_t crate_hi = 6;
    std::int32_t niche_lo = 15;             // a hidden niche 15 - 30
    std::int32_t niche_hi = 30;
    std::int32_t pogo_spring = 5;
    std::int32_t guardian_cores = 0;        // mainspring cores: a guardian 0 (a dungeon's core is its bell's), a keeper 1
    std::int32_t keeper_cores = 1;
    std::int32_t elder_fragments = 1;       // a marked elder: one mainspring fragment (three make a core: gear.json)
};

struct SparkTuning {
    std::int32_t life_steps = 2400;         // a spark lies 20 s
    float touch_radius = 0.35f;             // [arch] gathered when its centre is this near her body box
    float draw_radius = 1.2f;               // she draws them within 1.2 m (CombatMods::draw_radius carries the magnet's)
    float lokum_radius = 6.0f;              // Lokum gathers within 6 m (the magnet: 14)
    float draw_speed = 9.0f;                // [arch] m/s toward who draws it
    float gravity = 22.0f;                  // [arch]
    float launch_lo = 3.0f;                 // [arch] m/s, fanned along the break's direction
    float launch_hi = 6.0f;
    float spread_deg = 70.0f;               // [arch]
    float restitution = 0.45f;              // [arch] bounce
    float friction = 0.85f;                 // [arch] vx kept per floor contact
    float settle_speed = 0.4f;              // [arch] below this on a floor it settles
    std::int32_t max_per_drop = 12;         // [arch] a drop is split into at most this many sparks
    std::int32_t draw_after_steps = 24;     // [arch] a spark is drawn (by her or Lokum) only after flying this long, so
                                            // it is seen to fly, bounce and settle (touching it gathers it at once)
};

struct Spark {
    bool live = false;
    Vec2 pos;
    Vec2 vel;
    std::int32_t value = 1;
    std::int32_t age = 0;
    bool settled = false;
    std::uint8_t drawn = 0;                 // 0 free, 1 flying to her, 2 flying to Lokum
};

LootTuning loot_defaults();
SparkTuning spark_defaults();
bool parse_loot_tuning(const json::Value& v, LootTuning& out, json::Diag& diag);
bool parse_spark_tuning(const json::Value& v, SparkTuning& out, json::Diag& diag);

// Drops `value` sparks at `at`, fanned about `dir` (unit; zero = straight up), split into at most max_per_drop sparks
// with values summing to `value`. Free slots first; a full array replaces the oldest settled spark (its value moves
// into the new one). Returns the sparks placed.
std::int32_t sparks_drop(std::array<Spark, combat_max_sparks>& sparks, std::int32_t value, Vec2 at, Vec2 dir,
                         const SparkTuning& t, Rng& rng);
// One world step of one spark: gravity, bounces, settling, life; drawn toward her (within draw_radius of her centre)
// or toward Lokum (lokum_gathers, within lokum_radius of lokum_feet). Gathered: live = false and its value added to
// gathered_her or gathered_lokum.
void step_spark(Spark& s, const SparkTuning& t, const TerrainView& terrain, const Box2& her_box, float draw_radius,
                bool lokum_gathers, Vec2 lokum_feet, float lokum_radius, std::int32_t& gathered_her,
                std::int32_t& gathered_lokum);

// =============================================================================================
// Breakables, hazards, pogo bulbs (combat.json "breakables"; placed by the layout)
// =============================================================================================

enum class BreakableKind : std::uint8_t { Crate, Niche, CrackedFloor, Count };
constexpr std::size_t breakable_kind_count = static_cast<std::size_t>(BreakableKind::Count);

struct BreakableTuning {
    float health = 2.0f;
    Vec2 size = {0.8f, 0.8f};               // [arch] width, height (bottom centre at its spawn point)
    bool pogoable = true;                   // 5.3: a pogo on it bounces her and hits it
    bool slam_only = false;                 // a cracked floor breaks only to Gunes Cakilmasi (10, chapter II)
};

struct BreakableTunings {
    std::array<BreakableTuning, breakable_kind_count> kinds;
    std::int32_t bulb_swing_steps = 60;     // [arch] presentation: a pogo bulb swings this long after a bounce
};

BreakableTunings breakable_defaults();
bool parse_breakable_tunings(const json::Value& v, BreakableTunings& out, json::Diag& diag);
// Every field (by its combat.json name) where two sets of these sections differ, "" when equal (tests: the compiled
// defaults equal the file). One list of fields per tuning serves this and the parsers (TuningReader / TuningFields).
std::string foe_data_diff(const FoeTunings& fa, const FoeTunings& fb, const ProjectileTunings& pa, const ProjectileTunings& pb,
                          const LootTuning& la, const LootTuning& lb, const SparkTuning& sa, const SparkTuning& sb,
                          const BreakableTunings& ba, const BreakableTunings& bb);

struct BreakableSpawn {
    std::string id;
    BreakableKind kind = BreakableKind::Crate;
    Vec2 at;                                // bottom centre
    Vec2 size;                              // zero: the kind's
    std::int32_t loot = -1;                 // sparks; < 0: rolled in the kind's range (crate 2 - 6, niche 15 - 30)
    // a found charm it holds (8.3: a hidden niche), CharmId or -1: the loop gives it to the gear when it breaks, once
    // (the gear owns it from then on: broken again in a later sitting it gives nothing more). "charm": "<charm key>"
    std::int32_t charm = -1;
    // the piece the view draws for it (presentation only, no rule or hash reads it; the content pass's request, the repair
    // after the integration's review): "asset": "<asset id>"; empty: its kind's own prop (pk_prop_crate, pk_prop_niche,
    // pk_prop_cracked_slab)
    std::string asset;
};

struct Breakable {
    bool used = false;
    std::int32_t layout_index = -1;
    BreakableKind kind = BreakableKind::Crate;
    Box2 box;
    float health = 0.0f;
    std::int32_t loot = 0;
    bool broken = false;
    std::int32_t flash_left = 0;
};

void breakable_init(Breakable& b, const BreakableSpawn& s, std::int32_t layout_index, const BreakableTunings& t,
                    const LootTuning& loot, Rng& rng);
HitResult breakable_take_hit(Breakable& b, const BreakableTunings& t, const HitInfo& hit);

struct HazardSpawn {
    std::string id;
    Box2 box;
    float damage = 1.0f;
    bool pogoable = true;                   // 5.3: spikes, a saw: a pogo on it bounces her
};

struct Hazard {
    bool used = false;
    std::int32_t layout_index = -1;
    Box2 box;
    float damage = 1.0f;
    bool pogoable = true;
};

struct BulbSpawn {
    std::string id;
    Vec2 at;
    float radius = 0.3f;                    // [arch]
};

// A hanging pogo bulb (3.6, 10): bounces her pogo; never breaks.
struct PogoBulb {
    bool used = false;
    std::int32_t layout_index = -1;
    Vec2 at;
    float radius = 0.3f;
    std::int32_t swing_left = 0;            // presentation: it swings after a bounce
    bool sparked = false;                   // [arch] reading of 8.1's "a pogo spring 5": its first bounce gives
                                            // LootTuning::pogo_spring sparks, once
};

// =============================================================================================
// What the shell draws (presentation only: no rule reads it)
// =============================================================================================

struct FoeView {
    FoeKind kind = FoeKind::Moth;
    bool elder = false;
    FoeMode mode = FoeMode::Idle;
    FoeAttackId attack = FoeAttackId::None;
    Vec2 pos;
    std::int32_t facing = -1;
    float wing = 0.0f;                      // 0 .. 1 of a wing beat (10 Hz)
    float claw = 0.0f;                      // 0 closed .. 1 open (the beetle's tell)
    float tell = 0.0f;                      // 0 .. 1 the tell's light (its glow brightens)
    float flash = 0.0f;                     // 0 .. 1 the white-gold flash
    float dying = 0.0f;                     // 0 .. 1 broken into ash
    bool armour = true;
    bool flipped = false;
    bool stunned = false;
};

struct ProjectileView {
    ProjectileKind kind = ProjectileKind::Ember;
    Faction faction = Faction::Foe;
    Vec2 pos;
    float angle_deg = 0.0f;                 // its velocity's angle (a feather, a spanner, the crescent)
    float life = 1.0f;                      // 1 .. 0 of its life left
    float rise = 1.0f;                      // a fire column: 0 glowing on the ground .. 1 risen
    bool reflected = false;
};

struct SparkView {
    Vec2 pos;
    std::int32_t value = 1;
    bool settled = false;
    float fade = 1.0f;                      // 1 .. 0 over its last second
};

struct BreakableView {
    BreakableKind kind = BreakableKind::Crate;
    Box2 box;
    float health = 1.0f;                    // 1 .. 0
    float flash = 0.0f;
    bool broken = false;
};

FoeView foe_view(const Foe& f, const FoeTunings& t);
ProjectileView projectile_view(const Projectile& p, const ProjectileTunings& t);
SparkView spark_view(const Spark& s, const SparkTuning& t);
BreakableView breakable_view(const Breakable& b, const BreakableTunings& t);

std::string_view foe_kind_key(FoeKind k);          // "moth", "beetle", "crow"
bool foe_kind_from_key(std::string_view key, FoeKind& out);
std::string_view foe_mode_name(FoeMode m);
std::string_view foe_attack_name(FoeAttackId a);
std::string_view breakable_kind_key(BreakableKind k);   // "crate", "niche", "cracked_floor"
bool breakable_kind_from_key(std::string_view key, BreakableKind& out);

// The digest pieces (st_combat combat_digest folds them in slot order).
void hash_foe(CombatHash& h, const Foe& f);
void hash_projectile(CombatHash& h, const Projectile& p);
void hash_spark(CombatHash& h, const Spark& s);
void hash_breakable(CombatHash& h, const Breakable& b);

}  // namespace st
