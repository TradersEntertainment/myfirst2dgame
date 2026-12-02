// st_combat.h - her side of the fight and the world it happens in (docs/design/REWORK_2026_12.md 5.1 - 5.5, 7, 10):
// her vessel of flames and her sun energy, her strikes (the three-hit combo, the air slash, the up-slash, the pogo,
// which a down strike's window tells from the plant), the dash's fight rules (the dash itself is st_body's, REWORK
// 15.6), the parry (no key: a strike that meets a blow), focus and the sun-crescent wave, the hit resolution both ways,
// hit-stop and the camera kick asked of the loop, what is asked of her body (a lunge, a recoil, a knockback, a bounce),
// her light going out and waking at the last lamp, lamps as checkpoints; and the CombatWorld that owns the foes, the
// projectiles, the sparks, the breakables and an optional keeper, stepped once per 120 Hz step.
//
// Owner: builder 1 (with st_foes). Numbers: combat.json "her", "moves", "hitstop", "abilities" (+ the sections of
// st_foes and st_boss, read through their parsers; "lokum" is st_lokum's own and skipped here).
//
// THE SEAM (docs/handoff/reports/gameplay__architecture.md section 4; native/sandbox/combat_sandbox.cpp steps it
// exactly so). Per fixed step of the playable loop, with the combat layer on:
//
//   frozen = feedback_begin_step(fb)
//   if frozen:  hold_combat(her, ci, bin); strike_filter_input(strike, bin); hold_body(body, bin, bt);
//               hold_strike(strike, bin); hold_lokum(lokum, li)
//   else:
//     combat_before_body(her, data, mods, ci, bin, body, bt, strike)   presses withheld or released, control locks
//     (the body's dash press cleared while !combat_dash_allowed(her); the dash itself is st_body's, REWORK 15.6)
//     strike_filter_input(strike, bin)                                 (the vault holds a jump, A4.2)
//     step_body(body, bin, bt, collision, body_events)                 (+ the lab's apply_updraft)
//     combat_after_body(her, data, body, bt, body_events, strike, dash)   a dash begun puts the sweep away, facing kept
//     FeelStrike sp = combat_strike_feel(her, data, mods, feel.strike) the move's timeline = the sweep's
//     step_strike(strike, body, bin, bt, sp, strike_world, body_events, strike_events, &collision)
//     step_lokum(lokum, lokum_world, lokum_tuning, shell, lokum_in, lokum_out)
//     io.allies = lokum_allies(lokum, lokum_tuning, shell, lokum_out)
//     step_combat(world, her, data, mods, io, out)                     the fight (appends to both event lists)
//     lokum_after_combat(lokum, shell, out)
//     step_breath(...)                                                 (unchanged: pogo lamp contacts link)
//     feedback_strike_events(...); feedback_body_events(...)
//     if out.hitstop > 0: feedback_request_hitstop(fb, out.hitstop, out.hitstop_vertical, -1, out.hitstop_at)
//   feedback_end_step(fb, combat_feedback_numbers(feel.feedback, data, out.engaged), options, ...)
//
// One press, one swing: st_strike keeps the press and the lamps (auto-aim, the hour rule, refusals, the plant, the
// vault, the cap: exactly as today). When it starts a sweep, step_combat starts the move that press makes (combo 1 /
// 2 / 3, air slash, up-slash) on the same step, and combat_strike_feel hands st_strike that move's startup, active,
// recovery and chain point, so the sweep that lights lamps and the box that hits foes share one timeline (REWORK 15.10:
// the one-target choice stays for lamps, bells and iron; the move's boxes are a second pass over foes in the same
// active steps, with the fight's own events). A down strike in the air (REWORK 15.9) is st_strike's plant press; on
// every step of its window step_combat asks down_strike_now: iron in the plant capsule -> the plant, exactly as today
// (st_strike keeps it); a pogo target in the pogo box -> the pogo (the plant is put away, she bounces, the thing is
// hit); whichever comes first; with neither the window simply ends (st_strike's seek ends).
//
// Combat is a chapter's switch (REWORK 15.2: "combat": true). Where it is off nothing of this module is called.
//
// Contract: no allocation in a step (CombatWorld's arrays are fixed); chance only through CombatWorld::rng (seeded by
// combat_build from the record or the chapter); it writes her body only through the BodyMotion fields named in
// BodyRequests (and launch_body), the strike only to put away its plant and sweep (combat_interrupt_strike) and to
// kindle her capped pole (5.0), the lamps only when a moth puts one out (moth_may_put_out's guards); deterministic
// (combat_digest).
//
// Portable C++17/20 (TECH_SPEC 4.1).
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "st_body.h"
#include "st_boss.h"
#include "st_combat_types.h"
#include "st_feel.h"
#include "st_foes.h"
#include "st_math.h"
#include "st_rng.h"
#include "st_strike.h"
#include "st_strike_events.h"

namespace st {

namespace json {
class Value;
class Diag;
}  // namespace json

// =============================================================================================
// Tuning (combat.json)
// =============================================================================================

// Her numbers: combat.json "her". The vessel's and the staff's later levels come from the forge (CombatMods).
struct HerTuning {
    // 5.1 the vessel
    std::int32_t flames = 5;                    // vessel level 1 (CombatMods::max_flames carries the forge's)
    std::int32_t hit_cost = 1;                  // a hit costs 1 ...
    std::int32_t heavy_hit_cost = 2;            // ... a keeper's heavy blow 2
    float hurt_knockback_x = 4.5f;              // after a hit: away from the blow 4.5 m/s ...
    float hurt_knockback_y = 4.0f;              // ... and 4.0 m/s up
    std::int32_t hurt_lock_steps = 30;          // control locked 30 steps
    std::int32_t hurt_invulnerable_steps = 120; // invulnerable 120 steps (she flickers)
    std::int32_t flicker_steps = 4;             // [arch] shown / hidden every 4 steps while invulnerable
    // 5.1 her light goes out
    std::int32_t kneel_steps = 72;              // she kneels 0.6 s ...
    std::int32_t fade_steps = 60;               // ... the screen fades 0.5 s, she wakes at the last lamp she lit
    float respawn_energy = 0.0f;                // [arch] her energy when she wakes
    // 5.1 the sun energy (Gunes Enerjisi), 0 .. 100, no passive gain
    float energy_max = 100.0f;
    float energy_per_hit = 14.0f;               // each hit that lands (once per swing per foe)
    float energy_per_parry = 35.0f;             // a parry (x2 with Ayna Dislisi)
    float energy_per_shell_hit = 10.0f;         // each hit of Lokum's shell
    float energy_per_reflect = 35.0f;           // [arch] a projectile sent back is a blow met (5.5)
    // 5.1 focus (F held, grounded)
    float focus_cost = 33.0f;                   // energy >= 33; drains 33 over the focus time
    std::int32_t focus_steps = 102;             // 0.85 s at vessel level 1 (CombatMods::focus_steps)
    std::int32_t focus_flames = 1;              // at its end +1 flame
    // 5.1 the sun-crescent wave (R)
    float wave_cost = 33.0f;
    std::int32_t wave_startup_steps = 8;
    std::int32_t wave_recovery_steps = 14;
    float wave_damage_mult = 2.5f;              // x the staff's damage; pierces foes and armour
    float wave_slide_back = 0.2f;               // she slides back 0.2 m ...
    std::int32_t wave_slide_steps = 6;          // [arch] ... over these recovery steps
    Vec2 wave_offset = {0.5f, 0.2f};            // [arch] where the crescent leaves, her facing frame (its bottom)
    // 5.4 the dash: REWORK 15.6 puts it in st_body (a dash phase, its numbers 15 steps at 18 m/s, cooldown 50, one in
    // the air, in the body's data). The fight reads it through DashView; Kor Pelerini's x0.7 is CombatMods'.
    // 5.2 her strikes
    float ground_speed_hold = 0.35f;            // on the ground her speed held to 35 % during startup and active
    float recoil_distance = 0.25f;              // she recoils 0.25 m on the ground ...
    std::int32_t recoil_steps = 5;              // [arch] ... over 5 steps
    float camera_kick = 0.08f;                  // a camera kick of 0.08 m along the strike ...
    std::int32_t camera_kick_steps = 14;        // ... gone in 0.12 s
    std::int32_t slash_steps = 14;              // presentation: the slash arc is shown 120 ms from the active's start
    std::int32_t combo_window_steps = 10;       // combo 2 / 3 when pressed within 10 steps after the last one
    float pogo_bounce_apex = 1.25f;             // 5.3: a pogo bounces her as a 1.25 m jump
    float armour_push_back = 0.6f;              // 5.6: a blocked strike pushes her back 0.6 m ...
    std::int32_t armour_push_steps = 8;         // [arch] ... over 8 steps
    // 5.5 the parry: timing, not pressing often (the balance pass of 2026-12-01). A blow is met only on the step it
    // first reaches her (its active box touches her body), by a strike whose box meets it there, that is still out
    // (its active steps, or Ayna Dislisi's four more) and that became active at most parry_window_steps before (+4 with
    // Ayna Dislisi: CombatMods::parry_window_add). A strike pressed too early (in its recovery, or out too long) or too
    // late (after the blow reached her: it hurt her, or found her invulnerable) does not parry it.
    std::int32_t parry_window_steps = 8;
    float reflect_speed_mult = 1.5f;            // projectiles struck by her active box go back at 1.5 x
    // 7 lamps are checkpoints (REWORK 15.15: only an unlit-to-lit lamp sets it; each lamp gives its flames once a life)
    std::int32_t lamp_flames = 2;               // lighting a lamp: +2 flames
    float lamp_ring_radius = 4.0f;              // foes within 4 m thrown back (a ring of light) ...
    float lamp_ring_speed = 6.0f;               // [arch] ... at this speed
    std::int32_t lamp_ring_steps = 10;          // [arch] ... for this long
    float forge_radius = 2.0f;                  // within 2 m of a lit lamp the forge's page opens with U
    Vec2 checkpoint_offset = {0.0f, 0.0f};      // [arch] where she wakes: the lamp's flame x + this, on its floor
};

// One strike move of 5.2 (combat.json "moves"). Steps at 120 Hz; the box in her facing frame at her 0.78 scale.
struct MoveTuning {
    std::int32_t startup = 4;
    std::int32_t active = 6;
    std::int32_t recovery = 12;
    FacingBox box = {0.2f, 2.0f, 0.2f, 1.6f};
    ReachAxis reach = ReachAxis::Forward;       // the staff's level adds its reach along this axis
    float damage = 1.0f;                        // x the staff's damage
    float lunge = 0.0f;                         // m/s forward during startup + active (combo 1: 1.2)
    float knockback = 2.5f;                     // m/s a light foe is thrown back ...
    std::int32_t knockback_steps = 8;           // ... for this long
    float poise = 1.0f;                         // x the framework's poise per hit (the finisher: 2)
    bool finisher = false;                      // strong knockback; the combo ends
    bool recoil = true;                         // she recoils on a grounded hit (none on the up-slash; the pogo bounces)
    bool ground_hold = true;                    // the 35 % speed hold applies
    std::int32_t chain_from = 4;                // [arch] the recovery step from which her next strike may start
                                                // (st_strike's sweep_rearm_steps for this move)
};

using MoveTunings = std::array<MoveTuning, strike_move_count>;   // index: StrikeMove - 1
MoveTunings move_defaults();
const MoveTuning& move_tuning(const MoveTunings& t, StrikeMove m);   // Combo1 for None / Count

// Hit-stop (5.1, 5.2, 5.5; REWORK 15.12): combat.json "hitstop". Even values only. The loop asks st_feedback for them
// (feedback_request_hitstop), so the player's On / Reduced / Off holds. Combat hit-stops have their own budget: while a
// fight is engaged combat_feedback_numbers hands st_feedback the fight_* numbers instead of feel.json's A8.4 thinning
// (no halving on repeats within a combo, at most 30 frozen steps in any 120); outside fights ACTION's numbers stand.
struct HitstopTuning {
    std::int32_t hit = 6;                       // 50 ms on a hit
    std::int32_t finisher = 8;                  // 67 ms on a finisher ...
    std::int32_t kill = 8;                      // ... and a kill
    std::int32_t parry = 10;                    // 83 ms on a parry ...
    std::int32_t stagger = 10;                  // ... and a keeper's stagger (its poise filled)
    std::int32_t reflect = 10;                  // [arch] as a parry
    std::int32_t hurt = 8;                      // her hit-stop when she is hit (5.1)
    std::int32_t golden = 10;                   // [arch] the golden shell
    std::int32_t pogo = 6;                      // [arch] a pogo bounce
    std::int32_t fight_repeat_window = 0;       // FeelFeedback::hitstop_repeat_window while engaged (no halving)
    std::int32_t fight_many_window = 0;         // ... hitstop_many_window
    std::int32_t fight_many_count = 9;          // ... hitstop_many_count (<= feel_hitstop_many_count_max)
    std::int32_t fight_cap = 30;                // ... hitstop_cap: at most 30 frozen steps ...
    std::int32_t fight_cap_window = 120;        // ... in any 120
};

// The abilities of the memory dungeons (10): combat.json "abilities". Which she owns: CombatMods::abilities.
struct AbilityTuning {
    float ember_dash_damage = 1.0f;             // I Kor Atilmasi: the dash passes through foes burning them ...
    std::int32_t ember_dash_stun_steps = 48;    // ... stun 0.4 s ...
    bool ember_dash_invulnerable = true;        // ... and she cannot be hit during it
    float slam_speed = 20.0f;                   // II Gunes Cakilmasi: S + Space in the air, a slam at 20 m/s ...
    float slam_damage = 2.0f;                   // ... the landing throws a shock: 2 damage ...
    float slam_radius = 2.5f;                   // ... within 2.5 m, and breaks cracked floors
    float echo_damage = 1.5f;                   // III Yanki Kesmesi: every finisher sends an echo ...
    float echo_range = 8.0f;                    // ... 8 m ...
    float echo_speed = 14.0f;                   // ... at 14 m/s
    std::int32_t slow_within_steps = 4;         // IV 05:17 Agir Cekim: a parry whose strike began <= 4 steps before ...
    std::int32_t slow_rate_tenths = 3;          // ... slows the world to 30 % ...
    std::int32_t slow_steps = 78;               // ... for 0.65 s
};

// Everything combat.json holds but Lokum's section (st_lokum parses "lokum" itself).
struct CombatData {
    std::int32_t version = 1;
    HerTuning her;
    MoveTunings moves = move_defaults();
    HitstopTuning hitstop;
    AbilityTuning abilities;
    FoeTunings foes = foe_defaults();
    ProjectileTunings projectiles = projectile_defaults();
    LootTuning loot = loot_defaults();
    SparkTuning sparks = spark_defaults();
    BreakableTunings breakables = breakable_defaults();
    KeeperFramework keeper_framework = keeper_framework_defaults();
    std::vector<KeeperDef> keepers;             // the five keepers then the five guardians (KeeperDef::kind)
    std::uint64_t source_hash = 0;              // FNV-1a 64 of the text it was parsed from (0 = defaults)
};

// The compiled defaults (equal to Content/Sunturn/Data/combat.json: a native test proves it).
CombatData combat_defaults();
// Parses combat.json. Starts from the defaults; a missing key warns and keeps its default; an unknown key, a wrong
// type or a value out of range is an error. On any error `out` is untouched (a bad edit never breaks a session).
// The "lokum" section is skipped (st_lokum.h parse_lokum).
bool parse_combat(std::string_view text, CombatData& out, CombatReport& report, std::string_view file_name = "combat.json");
// Index into CombatData::keepers of a keeper or guardian id, -1 none.
std::int32_t find_keeper(const CombatData& d, std::string_view id);
// The mods with no gear: staff and vessel level 1, no charms, no abilities.
CombatMods combat_base_mods(const CombatData& d);

// Every field (by its combat.json name) of builder 1's sections ("her", "moves", "hitstop", "abilities", "foes",
// "projectiles", "loot", "sparks", "breakables") where a and b differ; "" when equal (tests: the compiled defaults equal
// the file; the keepers' sections are compared by st_boss's own diff).
std::string combat_data_diff(const CombatData& a, const CombatData& b);

// HerTuning, MoveTunings, HitstopTuning and AbilityTuning sections alone (parse_combat calls them; tests too).
bool parse_her_tuning(const json::Value& v, HerTuning& out, json::Diag& diag);
bool parse_move_tunings(const json::Value& v, MoveTunings& out, json::Diag& diag);
bool parse_hitstop_tuning(const json::Value& v, HitstopTuning& out, json::Diag& diag);
bool parse_ability_tuning(const json::Value& v, AbilityTuning& out, json::Diag& diag);

// =============================================================================================
// The layout: what a chapter, a dungeon or the sandbox places (a probe's or chapter's "combat" object)
// =============================================================================================

struct CombatLayout {
    std::vector<FoeSpawn> foes;
    std::vector<BreakableSpawn> breakables;
    std::vector<HazardSpawn> hazards;
    std::vector<BulbSpawn> bulbs;
    bool has_arena = false;
    ArenaDef arena;
};

// Reads {"foes": [{"id", "kind": "moth"|"beetle"|"crow", "at": [x, y], "elder", "patrol": [x0, x1], "hour": "05:17",
// "fragment", "pair": n, "health"}], "breakables": [{"id", "kind": "crate"|"niche"|"cracked_floor", "at": [x, y],
// "size": [w, h], "loot", "charm": "<charm key>"}], "hazards": [{"id", "min": [x, y], "max": [x, y], "damage", "pogo"}],
// "bulbs": [{"id", "at": [x, y], "radius"}], "arena": {"keeper", "x0", "x1", "floor_y", "enter_x", "enter_y0",
// "enter_y1", "home": [x, y], "requires": "<ability key>", "updrafts": [{"x0", "x1", "top_y", "up_speed", "accel"}]}}.
// Every key but the ids' kinds and positions is optional; unknown keys are errors.
bool parse_combat_layout(const json::Value& v, CombatLayout& out, json::Diag& diag);

// =============================================================================================
// Her state
// =============================================================================================

// What she is doing in the fight (one act at a time; Free between).
enum class HerAct : std::uint8_t {
    Free,       // no fight act (st_strike's plant, vault and cap happen here)
    Strike,     // a strike move (5.2): its startup, active and recovery
    Dash,       // 5.4: mirrors the body's dash (DashView; the motion is st_body's, REWORK 15.6)
    Focus,      // 5.1: kneeling, the staff planted
    Wave,       // 5.1: the crescent's startup and recovery
    Slam,       // 10 II: falling at slam speed
    Hurt,       // 5.1: the control lock after a hit
    LightOut,   // 5.1: kneeling, then the fade
};

// The pogo and the plant (5.3, REWORK 15.9): one input, two outcomes, decided on the first step of its window that
// finds iron in the plant capsule (Plant) or a pogo target in the pogo box (Pogo); None: neither yet.
enum class DownStrike : std::uint8_t { None, Plant, Pogo };

// Her side of the fight. Plain data; LaleCombat + CombatWorld + the body, strike, breath and feedback states are the
// whole game state of a fight (combat_digest hashes these two).
struct LaleCombat {
    // 5.1 vessel and energy
    std::int32_t flames = 5;
    std::int32_t max_flames = 5;
    float energy = 0.0f;
    // the act under way
    HerAct act = HerAct::Free;
    std::int32_t act_steps = 0;                 // 1-based step inside the act
    // the strike move (act Strike); its timeline equals st_strike's sweep (combat_strike_feel)
    StrikeMove move = StrikeMove::None;
    MoveTuning move_t;                          // the move's numbers with the mods applied, fixed at its start
    std::int32_t move_facing = 1;
    std::uint32_t swing = 0;                    // increments at every move's start (once per swing per target)
    std::uint64_t swing_foes = 0;               // foes hit by this swing (bit = foe slot)
    std::uint64_t swing_breakables = 0;
    bool swing_keeper = false;
    bool swing_bounced = false;                 // the pogo bounced (once per pogo)
    bool swing_landed = false;                  // a hit landed (presentation: the slash bright)
    std::int32_t combo = 0;                     // the last combo move made (0, 1, 2; 3 ends the chain)
    std::uint32_t combo_until = 0;              // body step until which a strike press continues the chain
    std::uint32_t strike_press_step = 0;        // body step of the last strike press seen
    std::int32_t parry_extra_left = 0;          // Ayna Dislisi: steps her box still parries after its active
    bool crit_ready = false;                    // Ayna Dislisi: the next hit is critical
    // presses the fight withholds from the body while an act is busy (age in steps, -1 none); released when free
    std::int32_t held_strike_age = -1;
    std::int32_t held_jump_age = -1;
    std::int32_t wave_press_age = -1;
    // 5.4 the body's dash as the fight sees it (the motion is st_body's, REWORK 15.6)
    std::uint64_t dash_singed = 0;              // foes singed / burned by this dash (bit = foe slot)
    // 5.3 the down strike's window (REWORK 15.9): steps since its press while st_strike seeks, 0 none
    std::int32_t down_steps = 0;
    // 5.1 focus
    float focus_drained = 0.0f;
    // 5.1 hurt
    std::int32_t invulnerable_left = 0;
    std::int32_t lock_left = 0;
    // her body's small shoves in flight (lunge, recoil, push-back, the wave's slide): metres per step, steps left
    float nudge_per_step = 0.0f;
    std::int32_t nudge_left = 0;
    // the camera kick
    Vec2 kick;
    std::int32_t kick_age = 0;
    // 7 the checkpoint (REWORK 15.15)
    std::int32_t checkpoint_lamp = -1;
    Vec2 checkpoint_feet;
    std::array<std::uint8_t, combat_max_lamps> lamp_healed = {};       // lamp i gave its flames in this life
    std::array<std::uint8_t, combat_max_lamps> lamp_lit_seen = {};     // lamp i was lit after the last fight step
    // 10 II the slam
    float slam_from_y = 0.0f;
    std::uint32_t step = 0;                     // the body step of the last fight step
    // builder 1: what happened before or right after the body moved (combat_before_body, combat_after_body), told as
    // events by the next step_combat (bits of CombatEventKind: FocusBroken, SlamBegan, DashBegan, DashEnded)
    std::uint64_t pending = 0;
    std::int32_t dash_dir = 1;                  // the body's dash under way (DashView::dir)
    bool lamps_known = false;                   // lamp_lit_seen holds the lamps' flames (set on the first fight step)
};

// =============================================================================================
// The world
// =============================================================================================

struct CombatWorld {
    Rng rng;
    std::uint64_t seed = 0;
    std::uint32_t step = 0;
    CombatLayout layout;                        // what was placed (her light going out brings it back)
    std::int32_t foe_count = 0;                 // slots used (in layout order)
    std::array<Foe, combat_max_foes> foes = {};
    std::array<Projectile, combat_max_projectiles> projectiles = {};
    std::array<Spark, combat_max_sparks> sparks = {};
    std::int32_t breakable_count = 0;
    std::array<Breakable, combat_max_breakables> breakables = {};
    std::int32_t hazard_count = 0;
    std::array<Hazard, combat_max_hazards> hazards = {};
    std::int32_t bulb_count = 0;
    std::array<PogoBulb, combat_max_bulbs> bulbs = {};
    // the keeper (optional: layout.has_arena)
    KeeperState keeper;
    // 10 IV 05:17 Agir Cekim: foes, projectiles and the keeper step on slow_rate of the world's steps
    std::int32_t slow_left = 0;
    std::int32_t slow_acc = 0;                  // tenths carried
    bool engaged = false;                       // a foe aware of her or the keeper's fight on (last step)
    // builder 1: the fight's memory
    std::array<std::uint32_t, combat_max_foes> shell_hit = {};   // Lokum's slide that last hit foe i (once per slide)
    std::uint32_t keeper_shell_hit = 0;         // ... and the keeper
    std::array<GateView, 2> gates = {};         // the gates as the loop last built them (gates_changed compares)
    bool keeper_rewarded = false;               // the keeper's reward was given (once)
    // 5.5 the parry's timing: the blow each attacker holds that has already reached her body (it can no longer be
    // met). Foes: 1 + FoeAttackId of the blow, 0 none; the keeper and its copy: attack x keeper_max_beats + beat, -1
    // none. Cleared on a step its owner holds no blow.
    std::array<std::uint8_t, combat_max_foes> foe_blow_met = {};
    std::int32_t keeper_blow_met = -1;
    std::int32_t copy_blow_met = -1;
};

// Places the layout (foes, breakables, hazards, bulbs, the arena and its keeper) and seeds the world's Rng.
void combat_build(CombatWorld& w, const CombatData& d, const CombatLayout& layout, std::uint64_t seed);
// Her light went out (5.1): every foe back where it started (the dead too), projectiles and loose sparks gone, the
// keeper's fight over (it starts again when she re-enters). Breakables stay broken; nothing she owns is lost.
void combat_reset_after_light_out(CombatWorld& w, const CombatData& d);
// Starts her side: a full vessel (mods.max_flames), no energy, the checkpoint at `checkpoint_feet` (no lamp).
void init_lale_combat(LaleCombat& her, const CombatData& d, const CombatMods& m, Vec2 checkpoint_feet);

// =============================================================================================
// The step
// =============================================================================================

// What one fight step reads and writes besides the world and her state (the loop fills it every step; every pointer
// is required). The body, the strike and the lamps are the loop's own objects.
struct CombatStepIo {
    BodyMotion* body = nullptr;                 // read; written through BodyRequests' fields and launch_body
    const BodyTuning* body_tuning = nullptr;
    const Collision* collision = nullptr;       // the terrain (foes, sparks, nudges)
    StrikeState* strike = nullptr;              // read (its phase this step); written: the pogo puts its plant away,
                                                // a hurt / a dash cancel puts its sweep away, her pole kindled (5.0)
    StrikeWorld* strike_world = nullptr;        // lamps: read (checkpoints, the moth's hunt); a moth puts one out
    const FeelStrike* strike_numbers = nullptr; // what step_strike ran with this step (combat_strike_feel)
    BodyEvents* body_events = nullptr;          // this step's; launches (bounces, knockback) are appended
    StrikeEvents* strike_events = nullptr;      // this step's; the pogo's lamp contacts and the pole's kindles appended
    CombatInput input;
    CombatAllies allies;                        // Lokum's part (st_lokum lokum_allies); zero = no Lokum
    DashView dash;                              // the body's dash this step (REWORK 15.6)
};

// What was asked of her body this step (already applied by st_combat; listed for traces and tests).
struct BodyRequests {
    bool launch = false;                        // launch_body: a bounce (pogo, springboard) or the hurt knockback
    float launch_apex = 0.0f;
    float launch_vx = 0.0f;
    float nudge_x = 0.0f;                       // a collision-checked shove this step (lunge, recoil, push-back, slide)
    bool facing_locked = false;                 // her facing held to the move's (startup and active)
    std::int32_t facing = 1;
    bool control_locked = false;                // move zeroed and presses withheld (hurt, light out, wave, focus)
    bool air_restored = false;                  // her double jump and air dash came back (a bounce)
};

// What one fight step hands the loop.
struct CombatOut {
    CombatEvents events;
    BodyRequests requests;
    // hit-stop this step's fight asks (the longest; 0 none): feedback_request_hitstop(fb, hitstop, hitstop_vertical,
    // -1, hitstop_at) on the same step as the strike's contacts (one freeze, the longest asked: A8.1)
    std::int32_t hitstop = 0;
    bool hitstop_vertical = false;              // a pogo shivers up and down
    Vec2 hitstop_at;
    Vec2 camera_kick;                           // metres in the play plane this step (added to the lab's camera)
    // loot gathered this step (st_gear gear_add_loot)
    std::int32_t sparks = 0;                    // by her
    std::int32_t sparks_by_lokum = 0;
    std::int32_t cores = 0;
    std::int32_t fragments = 0;
    // Lokum (st_lokum lokum_after_combat)
    bool golden_used = false;
    std::int32_t shell_hits = 0;
    // the loop's world changes
    bool respawn = false;                       // she wakes: place_body(body, respawn_feet), end the breath (Placed),
    Vec2 respawn_feet;                          // put the strike away, reset the camera
    std::int32_t checkpoint_lamp = -1;          // a lamp she lit saved the checkpoint this step (progress)
    std::int32_t forge_lamp = -1;               // a lit lamp within forge_radius now: U opens the forge's page
    float fade = 0.0f;                          // 0 .. 1 the screen's fade while her light is out
    // the arena
    bool arena_on = false;                      // the camera frames [arena_x0, arena_x1] and eases out (3.3)
    float arena_x0 = 0.0f;
    float arena_x1 = 0.0f;
    bool gates_changed = false;
    std::array<GateView, 2> gates = {};         // real geometry: the loop adds a wall for each solid gate
    std::int32_t keeper_defeated = -1;          // KeeperDef index beaten this step (progress: gear_mark_*)
    std::int32_t broken_floor = -1;             // a cracked floor broke (breakable slot): the loop removes its collision
    bool engaged = false;                       // a fight is on (the fight's A8.4 numbers, the music)
    std::int32_t slow_left = 0;                 // 05:17 Agir Cekim under way (presentation)
    void clear();
};

// 1. Before strike_filter_input and step_body, on a world step. Registers this step's presses (wave, strike, jump) in
//    her buffers; withholds the body's strike and jump presses while an act is busy and releases them on the first free
//    step within the body's buffer windows; starts the wave, the slam (down + jump in the air, Gunes Cakilmasi) and
//    focus; breaks focus (a move, a strike, a jump, a dash press); zeroes the move while control is locked.
void combat_before_body(LaleCombat& her, const CombatData& d, const CombatMods& m, const CombatInput& in, BodyInput& body_in,
                        BodyMotion& body, const BodyTuning& bt, StrikeState& strike);
// Whether the body may start a dash now (REWORK 15.6: the loop clears the body's dash press when not): false in a
// strike's startup and active (its recovery may be cancelled), during focus, the wave, the slam, the hurt lock and her
// light out.
bool combat_dash_allowed(const LaleCombat& her);
// 1'. A hit-stop step instead: presses go into her buffers (withheld as above); nothing advances.
void hold_combat(LaleCombat& her, const CombatInput& in, BodyInput& body_in);
// 2. Right after step_body: a dash begun this step (DashView::began) puts st_strike's sweep away (its run cap would
//    clamp the dash) and ends her move; her facing held to the move's during startup and active.
void combat_after_body(LaleCombat& her, const CombatData& d, BodyMotion& body, const BodyTuning& bt,
                       const BodyEvents& body_events, StrikeState& strike, const DashView& dash);
// 3. The FeelStrike to pass to step_strike this step: `base` with sweep_startup / active / recovery / rearm steps and
//    sweep_run_mult of the move under way (any startup >= 1 is right on a press step: the move begins after it).
FeelStrike combat_strike_feel(const LaleCombat& her, const CombatData& d, const CombatMods& m, const FeelStrike& base);
// 4. After step_strike and step_lokum: the fight (section "THE SEAM" above). Clears `out` first.
void step_combat(CombatWorld& w, LaleCombat& her, const CombatData& d, const CombatMods& m, CombatStepIo& io, CombatOut& out);
// 5. The feedback numbers for feedback_end_step this step: `base` with HitstopTuning's fight_* A8.4 numbers while
//    `engaged`, `base` itself otherwise.
FeelFeedback combat_feedback_numbers(const FeelFeedback& base, const CombatData& d, bool engaged);

// =============================================================================================
// Pure helpers (the step uses them; tests and tools too)
// =============================================================================================

// 5.3 / REWORK 15.9: whether st_strike's plant capsule finds plantable iron at her feet now (find_plant_iron).
bool plant_iron_now(const StrikeWorld& w, const BodyMotion& body, const FeelStrike& p);
// What a down strike's window finds on this step (airborne only; None otherwise): Plant when iron lies in the plant
// capsule (st_strike latches it: exactly today's plant); else Pogo when the pogo box (`pogo` with the staff's reach,
// her facing frame at her feet) meets a pogo target: a live foe's hurt box, the keeper's while its fight is on, a
// pogo-able hazard, a lamp's head (a port point inside the box), a pogo bulb, Lokum's shell top (allies.shell_pogo), an
// active pogo-able projectile or an unbroken pogo-able breakable; else None. step_combat asks it on every step of the
// window from the pogo's startup on.
DownStrike down_strike_now(const CombatWorld& cw, const CombatData& d, const StrikeWorld& sw, const CombatAllies& allies,
                           const BodyMotion& body, std::int32_t facing, const FeelStrike& p, const MoveTuning& pogo);
// The move a sweep beginning now makes (5.2): UpSlash with up held (ground or air), AirSlash airborne, else the
// combo: Combo2 / Combo3 when the press (press_step) came within the chain (her.combo_until), else Combo1.
StrikeMove choose_move(const LaleCombat& her, bool airborne, bool up_held, std::uint32_t press_step);
// A move's numbers with the mods: startup and recovery x strike_speed (rounded, >= 1), the staff's reach on its axis.
MoveTuning move_with_mods(const MoveTuning& t, const CombatMods& m);
// Her strike box in the scene this step (invalid outside the active steps, the parry extension included when
// `for_parry`).
Box2 her_strike_box(const LaleCombat& her, const BodyMotion& body, bool for_parry);
bool her_strike_active(const LaleCombat& her);
bool her_strike_parries(const LaleCombat& her);   // active, or within Ayna Dislisi's extra steps
// Steps since her strike became active (0 on its first active step; the parry's timing, 5.5); -1 when no sweep move is
// past its startup.
std::int32_t her_parry_age(const LaleCombat& her);
// Her hurt box: the body's box (st_body body_box).
Box2 her_hurt_box(const BodyMotion& body, const BodyTuning& bt);
// The damage of her move now: the staff's damage x the move's x critical x Son Nefes Cani (at 1 - 2 flames).
float her_strike_damage(const LaleCombat& her, const CombatData& d, const CombatMods& m);
bool her_invulnerable(const LaleCombat& her, const CombatMods& m, const CombatData& d);
// Puts st_strike's sweep, plant or vault away mid-way (a hurt, the light out, a dash cancelling a recovery, the pogo
// taking a down strike's window): phase Idle and every in-flight field cleared, as the lab's E does. The pole's flame
// stays.
void combat_interrupt_strike(StrikeState& s);
// A collision-checked horizontal shove of her body by dx (walls stop it; on the ground the next step_body finds her
// floor again). Returns the distance moved.
float nudge_body_x(BodyMotion& body, const BodyTuning& bt, const Collision& c, float dx);

// =============================================================================================
// What the shell draws, traces, digests
// =============================================================================================

struct HerView {
    std::int32_t flames = 5;                    // the vessel's small flames (top left)
    std::int32_t max_flames = 5;
    float energy = 0.0f;                        // 0 .. 1 (the slim bar under them)
    float focus = 0.0f;                         // 0 .. 1 of the focus under way
    bool visible = true;                        // false on the invulnerable flicker's hidden steps
    bool aura = false;                          // Son Nefes Cani's gold aura
    HerAct act = HerAct::Free;
    StrikeMove move = StrikeMove::None;
    float slash = 0.0f;                         // 0 .. 1 of the slash arc's 120 ms (0: none shown)
    std::int32_t slash_facing = 1;
    bool slash_landed = false;
    std::int32_t staff_level = 1;               // the arc's colour (copper -> sun-white)
    float kneel = 0.0f;                         // 0 .. 1 her light out
    float fade = 0.0f;
};

struct CombatView {
    HerView her;
    std::int32_t foe_count = 0;
    std::array<FoeView, combat_max_foes> foes = {};
    std::int32_t projectile_count = 0;
    std::array<ProjectileView, combat_max_projectiles> projectiles = {};
    std::int32_t spark_count = 0;
    std::array<SparkView, combat_max_sparks> sparks = {};
    std::int32_t breakable_count = 0;
    std::array<BreakableView, combat_max_breakables> breakables = {};
    KeeperView keeper;
};

void combat_view(const CombatWorld& w, const LaleCombat& her, const CombatData& d, const CombatMods& m, CombatView& out);

std::string_view her_act_name(HerAct a);
std::string_view down_strike_name(DownStrike s);
// One line per step: her act, move:step, flames, energy bits, invulnerable, foes alive, projectiles, sparks, the
// keeper's line, then the events (<name>:<subject>:<value>).
void append_combat_trace(std::string& out, const CombatWorld& w, const LaleCombat& her, const CombatOut& o);
// FNV-1a 64 over her state and the whole world (floats as bits; the layout's strings excluded).
std::uint64_t combat_digest(const CombatWorld& w, const LaleCombat& her);

}  // namespace st
