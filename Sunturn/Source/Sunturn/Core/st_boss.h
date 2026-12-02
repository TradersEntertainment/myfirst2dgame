// st_boss.h - the keepers (bosses) and the memory guardians (mini-bosses): docs/design/REWORK_2026_12.md 5.7 and 10.
// One framework (health, the gold poise bar and its stagger, phases at health fractions, attacks as data: tell ->
// active -> recovery beats whose hit boxes move over the active steps, movement and projectiles per beat, iron gates
// that rise at both ends of the arena), five keepers and five guardians as data (combat.json "keeper_framework",
// "keepers", "guardians"), and the code each one's own idea needs:
//   I   05:17 Golge Bekcisi  the double halberd, the leap and crack (two shock waves), the lunge (a parried lunge gives
//                            a large poise: 8 of its 10), phase 2's shadow orbs (struck back they hit it for 3 and 2 poise)
//   II  Kizil Ruzgar         floats over the arena (the arena's updrafts are hers to ride), columns of fire from the
//                            ground, embers to pogo
//   III Can Golgesi          at a chime it leaves a shadow copy and arrives behind her; the arrival shimmers first
//   IV  Cark Ustasi          brass saw wheels rolled along the floor from both sides; spanners to send back
//   V   Gundondu'nun Golgesi three phases: I's halberd and lunge; II's columns and III's copies; in phase 3 the tower
//                            bell tolls every 6 s and each toll quickens it (x1.08, at most x1.4)
//   guardians (one per dungeon): two or three attacks each, built from the same framework.
// Health and poise are combat.json's. The second balance iteration (2026-12-01, PROGRESS "Balance, second iteration")
// scaled the owner's healths (20 / 26 / 32 / 38 / 50, guardians 12 - 20) so that a competent player at the chapter's
// gear needs 50 - 150 s for a keeper and 30 - 50 s for a guardian (the bars show no numbers); the guardians' gold bars
// grew with them (10 - 14). The balance designer's chapter check (2026-12-02, docs/handoff/reports/balance__chapters.md)
// measured every fight in its own chapter's arena through the lab's loop and answered the risk-free wins it found in the
// data (blows chosen within their reach, close blows over the keeper's body and head, re-aim tells, four guardian blows
// not parryable): healths I 118, II 140, III 600, IV 500, V 1200, guardians 110 / 100 / 150 / 200 / 410.
// No damage ever comes from standing next to a keeper's body: only its attack boxes and projectiles hurt (5.4, 5.7).
//
// Owner: builder 2. How the world uses it (st_combat.cpp; the keeper never touches her body or vessel: it hands the
// world attack boxes and projectile spawns, and the world calls back with hits and parries):
//   keeper_begin(k, def, arena, seed, step, events)       she entered the arena: the gates rise, the fight starts
//   step_keeper(k, def, fw, in, out, events)              every world step while keeper.def >= 0 (not in a hit-stop);
//                                                         Waiting and Done only animate the gates
//   keeper_take_hit(...) / keeper_parried(...)            from the world's hit resolution
//   keeper_reset(k, events, step)                         her light went out: the fight starts over, the gates sink
//
// The fight in one paragraph (5.7): the gates rise (a wall at once, the mesh over gate_rise_steps) while the keeper
// gathers out of the stopped time (Intro, untouchable); then Idle (it faces her, turning after turn_steps when she gets
// behind it, and closes to approach_distance, or to the nearest distance one of its attacks reaches, stepping back only
// when none reaches her; a Columns keeper floats over her and climbs back to float_height through its tells and blows,
// never in a recovery) and Attacking (never begun while it turns): an attack is rolled
// by weight among those of its phase whose range holds her distance and whose cooldown is over; its beats run in order
// (Tell: it turns to her, the tell's pose and light; Active: boxes lerped box -> box_to over the beat in its facing
// frame, a volley on the first step; Pause; Recovery: the window; Move: a leap, a teleport). A later phase quickens the
// tells of the attacks it had before (x its tell_mult over that of the attack's first phase: an attack's tells are as
// written in the phase it joins the fight); every beat, idle and copy delay lasts x 1000 / tempo_milli and every speed
// is x tempo_milli / 1000
// (V's quickening). Her hits fill the gold poise bar (it drains after poise_drain_delay_steps); full, it kneels
// kneel_steps (no attacks, x kneel_damage_mult damage, the bar empty). A parried blow ends the attack in its recovery
// (a lifted keeper falls); a parried lunge with parry_fills_poise fills the bar. Health below a phase's `below`: the
// phase change (phase_change_steps, invulnerable, the deepest phase reached at once); a threshold crossed while it
// kneels waits for the kneel to end. Health 0: Defeated (it breaks into light over defeat_steps), then the gates sink
// and the fight is Done. No damage ever comes from its body.
//
// Contract: timers are integer steps; the tempo of V's tolls is integer thousandths (no float drift decides a step);
// chance only through KeeperState::rng (seeded by keeper_begin); no allocation in a step (KeeperDef holds the vectors,
// loaded once); deterministic (keeper_digest). The arena's floor is flat at ArenaDef::floor_y; the keeper keeps its
// body between the gates.
//
// Portable C++17/20 (TECH_SPEC 4.1).
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "st_combat_types.h"
#include "st_foes.h"
#include "st_math.h"
#include "st_rng.h"

namespace st {

namespace json {
class Value;
class Diag;
}  // namespace json

// =============================================================================================
// Data: the framework, the attacks, the keepers
// =============================================================================================

// 5.7 the framework's numbers (combat.json "keeper_framework"). The balance pass of 2026-12-01 (PROGRESS "Balance with
// the owner's numbers") made the gold bar a matter of parries: a parried lunge 8 (its large reward: 8 of 05:17's 10, no
// longer the full bar), the drain after 2 s (2.5 s), the idle between attacks 0.05 - 0.15 s (0.25 - 0.6 s). Its second
// iteration (the healths scaled x2.4 - x24) kept a kneel the reward of parries: a hit 0.1 (the design's 1; 0.25
// before), a finisher or the wave 0.2 (2; 0.5), a parry 3 (6; 4) - at 0.25 a hit, 160 health worth of hits filled
// 05:17's bar three times over and 43 % of the damage fell in kneels; now 29 - 34 % (PROGRESS's tables).
struct KeeperFramework {
    float poise_per_hit = 0.1f;             // poise grows by 0.1 per hit ...
    float poise_per_finisher = 0.2f;        // ... 0.2 per finisher ...
    float poise_per_wave = 0.2f;            // ... or wave ...
    float poise_per_parry = 3.0f;           // ... 3 per parry ...
    float poise_per_parry_lunge = 8.0f;     // ... (8 on a lunge); Lokum's shell gives ShellStats::poise (3 - 6)
    std::int32_t poise_drain_delay_steps = 240;  // it drains after 2 s without poise damage ...
    float poise_drain_per_s = 1.5f;         // ... 1.5 per second
    std::int32_t kneel_steps = 288;         // full poise: it kneels 2.4 s ...
    float kneel_damage_mult = 1.25f;        // ... takes x1.25 damage and does not attack; the bar empties
    std::int32_t phase_change_steps = 144;  // a phase change: 1.2 s, invulnerable
    float phase_tell_mult = 0.85f;          // each later phase: tells x0.85
    std::int32_t gate_rise_steps = 60;      // [arch] the iron gates rise ...
    std::int32_t gate_sink_steps = 90;      // [arch] ... and sink
    float gate_height = 4.5f;               // [arch] m
    float gate_width = 0.4f;                // [arch] m (a wall segment at each end while up)
    std::int32_t intro_steps = 90;          // [arch] after the gates rise, before its first attack
    std::int32_t idle_lo_steps = 6;         // [arch] between attacks (rolled; the balance pass: 6 - 18, was 30 - 72)
    std::int32_t idle_hi_steps = 18;
    std::int32_t defeat_steps = 120;        // [arch] it breaks into light before the gates sink
    std::int32_t turn_steps = 18;           // [arch] Idle: she has been behind it this long before it turns (dash behind it)
    float approach_distance = 3.0f;         // [arch] Idle: a walker walks toward her while she is farther than this
    float float_rise_speed = 2.0f;          // [arch] m/s: a floating keeper (II) climbs back to its float height
    float fall_speed = 9.0f;                // [arch] m/s: a lifted keeper falls (kneeling, parried, defeated)
    std::int32_t flash_steps = 3;           // [arch] the white-gold flash of a hit (as the foes', 5.2)
};

// The beats of an attack: its tell (the anticipation: pose and a light), its active steps (boxes that move with the
// weapon, a slam, a projectile), pauses between two blows, its recovery (the window).
enum class BeatKind : std::uint8_t { Tell, Active, Pause, Recovery, Move };

// How a beat moves the keeper.
enum class BeatMove : std::uint8_t {
    None,
    Approach,     // walks toward her at its walk speed (stops at `distance` from her)
    Leap,         // an arc of `height` to where she was when the attack's first tell began, over the beat
    Lunge,        // straight ahead at `speed` until `distance` or a wall (the beat ends there)
    Rise,         // up by `height` over the beat (the orbs' tell)
    Sink,         // back down to its floor over the beat
    Teleport,     // III: arrives `distance` behind her at the beat's end (the shimmer is the beat before)
    Float,        // II: hovers at `height` over its floor, drifting toward above her at `speed`
    Dive,         // straight at where she was at the tell's start at `speed`, to the floor
};

// A projectile volley fired on a beat's first step. Kinds that come from the ground (floor-bound ones and the fire
// column) are placed half their height above the arena's floor; the others leave from `offset`.
struct BeatSpawn {
    ProjectileKind kind = ProjectileKind::Orb;
    std::int32_t count = 0;                 // 0: none
    float speed = -1.0f;                    // < 0: the kind's speed
    float fan_deg = 0.0f;                   // spread of the volley about its aim (3 orbs in a 40 deg fan)
    Vec2 offset;                            // where they leave, the keeper's facing frame (from its feet)
    bool both_ways = false;                 // shock waves: `count` each way along the floor
    bool at_her = false;                    // fire columns: placed on the floor under her, `spacing` apart ...
    float spacing = 0.0f;                   // ... (count of them centred on her x); from_walls: the gap between the
                                            // saws of one wall
    bool from_walls = false;                // IV: `count` saws from each gate toward the middle
    bool aimed = true;                      // aimed at her centre (else along its facing)
};

struct AttackBeat {
    BeatKind kind = BeatKind::Tell;
    std::int32_t steps = 1;
    // the hit box (Active beats): from `box` to `box_to` over the beat's steps (the weapon's path), keeper's frame
    bool has_box = false;
    FacingBox box;
    FacingBox box_to;
    float damage = 1.0f;
    bool heavy = false;                     // 2 flames (5.1)
    bool parryable = true;
    float parry_poise = -1.0f;              // < 0: the framework's poise_per_parry
    bool parry_fills_poise = false;         // a parried blow fills the poise at once (none since the balance pass:
                                            // 05:17's lunge gives poise_per_parry_lunge, 8 of its 10)
    bool lunge = false;                     // a parried beat of a lunge gives poise_per_parry_lunge
    // movement
    BeatMove move = BeatMove::None;
    float speed = 0.0f;
    float distance = 0.0f;
    float height = 0.0f;
    // projectiles on the beat's first step
    BeatSpawn spawn;
    // presentation: the pose the shell shows during the beat ("crouch_raise", "slash_low", "clock_spin" ...)
    std::string pose;
    bool shimmer = false;                   // III: the arrival point shimmers during this beat (KeeperView)
    bool chime = false;                     // III: the copy is left where it stands at this beat's start
    bool toll = false;                      // the bell tolls on this beat (I's orbs, V's phase 3)
};

struct AttackDef {
    std::string id;                         // "double_halberd"
    std::vector<AttackBeat> beats;
    std::int32_t phase_from = 0;            // available from this phase (0-based) ...
    std::int32_t phase_to = 99;             // ... to this one
    std::int32_t weight = 1;                // the choice among the available ones (rolled)
    float range_lo = 0.0f;                  // her distance (x) for which it may be chosen
    float range_hi = 100.0f;
    std::int32_t cooldown_steps = 0;        // [arch] not chosen again within this
};

struct PhaseDef {
    float below = 1.0f;                     // begins when health / max falls to this or below (phase 0: 1.0)
    float tell_mult = -1.0f;                // tells x this (0.85: faster tells); < 0: 1 in phase 0, the framework's
                                            // phase_tell_mult in later phases
};

enum class KeeperKind : std::uint8_t { Keeper, Guardian };

// The code its own idea needs (5.7).
enum class KeeperIdea : std::uint8_t {
    Halberd,      // I and the guardians built on it
    Columns,      // II: floats, columns, embers
    Copies,       // III: the shadow copy and the arrival behind her
    Saws,         // IV: saws from both walls, spanners
    Composite,    // V: the phases borrow I - III, phase 3's quickening tolls
};

struct KeeperDef {
    std::string id;                         // "golge_bekcisi", "kizil_ruzgar", "can_golgesi", "cark_ustasi",
                                            // "gundondunun_golgesi", "muhafiz_saatli" ...
    KeeperKind kind = KeeperKind::Keeper;
    KeeperIdea idea = KeeperIdea::Halberd;
    std::int32_t chapter = 1;               // 1 .. 5
    std::string name_tr;                    // the HUD's name, Turkish first
    std::string name_en;
    float health = 20.0f;
    float poise = 10.0f;
    float height = 3.7f;                    // m (2.5 - 3 x her height; guardians smaller)
    float walk_speed = 1.6f;                // [arch]
    std::vector<FacingBox> hurt;            // its body parts, its facing frame from its feet (at most combat_max_hurt_boxes)
    std::vector<PhaseDef> phases;           // [0] from the start
    std::vector<AttackDef> attacks;
    // the ideas' numbers
    float float_height = 3.5f;              // II: hovers this far over its floor
    std::int32_t copy_delay_steps = 36;     // III: the copy strikes this long after the chime
    float copy_behind = 1.6f;               // III: it arrives this far behind her (a teleport beat's distance, when 0)
    std::int32_t toll_every_steps = 720;    // V phase 3: the tower bell every 6 s ...
    std::int32_t toll_quicken_milli = 1080; // ... each toll x1.08 ...
    std::int32_t toll_max_milli = 1400;     // ... at most x1.4
    std::int32_t toll_phase = -1;           // the phase (0-based) whose tolls quicken it (V: 2); -1 none
    std::int32_t reward_cores = 1;          // 5.7: a mainspring core ...
    std::int32_t reward_sparks = 40;        // ... and 40 sparks (guardians: 25)
};

// Limits the loader enforces (the cooldowns are kept per attack in a fixed array).
constexpr std::int32_t keeper_max_attacks = 16;
constexpr std::int32_t keeper_max_beats = 32;
constexpr std::int32_t keeper_max_phases = 8;

std::vector<KeeperDef> keeper_defaults();   // the five keepers then the five guardians, equal to combat.json
KeeperFramework keeper_framework_defaults();
// combat.json "keeper_framework".
bool parse_keeper_framework(const json::Value& v, KeeperFramework& out, json::Diag& diag);
// combat.json "keepers" or "guardians": an array of keeper objects; appends to out with KeeperDef::kind = kind.
// A keeper: {"id", "idea": "halberd"|"columns"|"copies"|"saws"|"composite", "chapter", "name": [tr, en], "health",
// "poise", "height", "walk_speed", "hurt": [[x0, x1, y0, y1] ...], "phases": [{"below", "tell_mult"} ...], "attacks":
// [{"id", "weight", "phase_from", "phase_to", "range": [lo, hi], "cooldown_steps", "beats": [...]}], "float_height",
// "copy_delay_steps", "copy_behind", "toll_every_steps", "toll_quicken_milli", "toll_max_milli", "toll_phase",
// "reward_cores", "reward_sparks"}.
// Beats: {"kind": "tell"|"active"|"pause"|"recovery"|"move", "steps": n, "box": [x0, x1, y0, y1], "box_to": [...],
// "damage", "heavy", "parryable", "parry_poise", "parry_fills_poise", "lunge", "move": "approach"|"leap"|"lunge"|
// "rise"|"sink"|"teleport"|"float"|"dive", "speed", "distance", "height", "spawn": {"kind", "count", "speed",
// "fan_deg", "offset": [x, y], "both_ways", "at_her", "spacing", "from_walls", "aimed"}, "pose", "shimmer", "chime",
// "toll"}. Unknown keys, wrong types and values out of range are errors; a keeper's missing key warns and keeps the
// compiled keeper of the same id (else KeeperDef's default); an attack's, a beat's or a spawn's missing key takes the
// default above silently ("id", "beats", "kind" and "steps" are required).
bool parse_keeper_defs(const json::Value& v, KeeperKind kind, std::vector<KeeperDef>& out, json::Diag& diag);
// "" when equal (floats compared exactly), else the first differences ("golge_bekcisi.attacks[0].beats[1].steps 14 vs
// 15"): the native tests prove keeper_defaults() == combat.json with them.
std::string keeper_def_diff(const KeeperDef& a, const KeeperDef& b);
std::string keeper_framework_diff(const KeeperFramework& a, const KeeperFramework& b);

// =============================================================================================
// The arena
// =============================================================================================

// A column of warm air the arena turns on during the fight (II: ride the updrafts). The loop hands it to the lab's
// updraft (FeelLab::set_updraft) while the fight is on.
struct ArenaUpdraft {
    float x0 = 0.0f;
    float x1 = 0.0f;
    float top_y = 0.0f;
    float up_speed = 6.0f;                  // [arch]
    float accel = 30.0f;                    // [arch]
};

// Her feet's reach above and below the arena's floor within which its fight may begin (the default band of
// ArenaDef::enter_y0 / enter_y1). [arch] (integration B, 2026-12-01, the director: a keeper never wakes from a storey
// above or below its floor)
constexpr float arena_enter_reach_y = 2.5f;

struct ArenaDef {
    std::string keeper;                     // the KeeperDef id
    float x0 = 0.0f;                        // the gates' x (her side and the far side)
    float x1 = 0.0f;
    float floor_y = 0.0f;
    float enter_x = 0.0f;                   // the fight starts when her feet pass this x going in (x0 < enter < x1)
    // ... and only while her feet's y lies within [enter_y0, enter_y1]: "enter_y0" / "enter_y1" in "arena"
    // (has_enter_y), else floor_y -/+ arena_enter_reach_y (arena_entry_band)
    bool has_enter_y = false;
    float enter_y0 = 0.0f;
    float enter_y1 = 0.0f;
    Vec2 keeper_home;                       // its feet at the start
    std::int32_t requires_ability = -1;     // AbilityId (V: the Gundondu Muhru) or -1; without it the gate stays shut
    std::vector<ArenaUpdraft> updrafts;
};

// The band of her feet's y within which the arena's fight may begin: enter_y0 / enter_y1 when the data gives them,
// else its floor -/+ arena_enter_reach_y.
void arena_entry_band(const ArenaDef& a, float& y0, float& y1);
// Her feet have passed enter_x going in (and stand inside x0 - x1) within the entry band: the fight may begin.
bool arena_entered(const ArenaDef& a, Vec2 feet);

// One gate as the loop builds it (real geometry: a wall from bottom to bottom + height while solid). The wall exists
// from the first rising step until the sink begins, so she can never leave over a half-risen gate; the mesh rises and
// sinks with `shown`.
struct GateView {
    float x = 0.0f;
    float bottom = 0.0f;
    float height = 0.0f;                    // the gate's full height (KeeperFramework::gate_height)
    bool solid = false;                     // blocks her and Lokum (the loop adds a wall segment)
    float shown = 0.0f;                     // 0 .. 1 how far the mesh has risen (presentation)
};

// =============================================================================================
// State and the step
// =============================================================================================

enum class KeeperStage : std::uint8_t {
    Waiting,      // not begun (or reset): the gates are down
    Intro,        // the gates rising, the first look
    Idle,         // between attacks
    Attacking,    // an attack's beats
    Kneeling,     // its poise filled (5.7)
    PhaseChange,  // 1.2 s, invulnerable
    Defeated,     // broken into light; the gates sink
    Done,         // the fight is over for good
};

enum class GateStage : std::uint8_t { Down, Rising, Up, Sinking };

// III: the shadow copy left where the keeper stood at a chime. It waits copy_delay_steps (its tell: it stands in the
// keeper's pose), then strikes once with the first boxed Active beat of the attack that left it, and vanishes. It has
// no hurt box (striking it does nothing); a parry of its blow dispels it.
struct KeeperCopy {
    bool active = false;                    // III: the shadow copy stands and strikes once
    Vec2 feet;
    std::int32_t facing = 1;
    std::int32_t attack = -1;               // the attack it repeats
    std::int32_t beat = 0;                  // that attack's beat it strikes with (-1: none: it only stands)
    std::int32_t beat_steps = 0;            // steps into its strike (0 while it waits)
    std::int32_t beat_length = 0;
    std::int32_t delay_left = 0;
};

struct KeeperState {
    std::int32_t def = -1;                  // index into CombatData::keepers
    KeeperStage stage = KeeperStage::Waiting;
    std::int32_t stage_steps = 0;
    Rng rng;
    // the arena (kept at keeper_begin): the gates' inner faces (its feet keep its half width inside them), the floor
    float wall_x0 = 0.0f;
    float wall_x1 = 0.0f;
    float floor_y = 0.0f;
    Vec2 home;
    // body
    Vec2 feet;                              // feet.y = floor_y + lift
    Vec2 vel;                               // its movement this step (m/s; presentation and traces)
    std::int32_t facing = -1;
    std::int32_t turn_wait = 0;             // Idle: steps she has been behind it
    float lift = 0.0f;                      // above its floor (II's float, I's rise, a leap's arc)
    bool falling = false;                   // parried in the air, kneeling, defeated: it falls at fall_speed
    // health and poise
    float health = 0.0f;
    float poise = 0.0f;
    std::int32_t poise_idle = 0;            // steps since its last poise damage
    std::int32_t phase = 0;
    std::int32_t phase_pending = 0;         // a phase reached while it kneels (begins when the kneel ends)
    // the attack under way
    std::int32_t attack = -1;
    std::int32_t beat = 0;
    std::int32_t beat_steps = 0;            // 1-based step inside the beat
    std::int32_t beat_length = 0;           // the beat's steps with the tell multiplier and the tempo applied
    bool beat_done = false;                 // the beat ended early (a lunge at the wall, a dive at the floor)
    Vec2 target;                            // where she was at the attack's first tell (leaps, dives)
    Vec2 beat_from;                         // where the beat's movement began
    Vec2 beat_dir;                          // a lunge's or a dive's direction (unit)
    float beat_travel = 0.0f;
    std::int32_t idle_left = 0;
    std::array<std::int32_t, keeper_max_attacks> cooldown = {};   // per attack
    // V's tolls
    std::int32_t tempo_milli = 1000;        // 1000 = x1; the tolls raise it
    std::int32_t toll_left = 0;             // steps to the next toll (toll_phase only)
    // III
    KeeperCopy copy;
    bool shimmer = false;                   // the arrival point shimmers (a shimmer tell)
    Vec2 shimmer_at;
    // the gates
    GateStage gates = GateStage::Down;
    std::int32_t gate_steps = 0;            // steps into the rise or the sink
    float gate_shown = 0.0f;                // 0 .. 1 the mesh risen (GateView::shown)
    float gate_from = 0.0f;                 // where the sink began (a gate still rising sinks from its height)
    bool gates_dirty = false;               // solidity changed since the last step_keeper (reported as gates_changed)
    // presentation
    std::int32_t flash_left = 0;
    std::int32_t anim = 0;
    std::uint32_t began_step = 0;
};

struct KeeperStepIn {
    Vec2 her_feet;
    Vec2 her_vel;
    float her_height = 1.33f;
    bool her_grounded = true;
    std::int32_t her_facing = 1;
    bool her_light_out = false;             // kneeling or fading: the keeper waits (its attack put away, none begun)
    TerrainView terrain;                    // (the arena's floor is flat: the keeper reads its bounds, not the terrain)
    const ArenaDef* arena = nullptr;        // (kept at keeper_begin; unused by the step)
    const ProjectileTunings* projectiles = nullptr;   // the kinds' sizes and speeds; null: projectile_defaults()
    std::uint32_t step = 0;
};

struct KeeperStepOut {
    std::int32_t box_count = 0;
    std::array<AttackBox, combat_max_attack_boxes> boxes = {};   // its own and its copy's active boxes
    std::int32_t spawn_count = 0;
    std::array<ProjectileSpawn, combat_max_spawns> spawns = {};
    bool gates_changed = false;
    void clear() {
        box_count = 0;
        spawn_count = 0;
        gates_changed = false;
    }
};

// She passed the arena's enter_x: the gates rise, the fight begins (stage Intro). seed: the world's next draw.
// Events: KeeperBegan (value: def_index), GatesRising. The next step_keeper reports gates_changed.
void keeper_begin(KeeperState& k, std::int32_t def_index, const KeeperDef& d, const KeeperFramework& fw,
                  const ArenaDef& a, std::uint64_t seed, std::uint32_t step, CombatEvents& events);
// One world step (see the paragraph at the top). `out` gets this step's attack boxes (its own and its copy's), the
// projectiles to place (source_kind Keeper, source 0) and gates_changed. Events: KeeperTell (at: where it will act,
// a shimmer's point), KeeperActive, KeeperTeleport, KeeperToll (flag: a quickening toll of toll_phase), KeeperPhase
// (when a pending phase change begins), KeeperRose, GatesSinking.
void step_keeper(KeeperState& k, const KeeperDef& d, const KeeperFramework& fw, const KeeperStepIn& in, KeeperStepOut& out,
                 CombatEvents& events);
// A hit on its hurt boxes (her strike, wave, echo, slam, a reflected orb or spanner, Lokum's shell). Damage x1.25 while
// kneeling; poise by the framework (HitInfo::poise > 0 overrides; x HitInfo::poise_mult; none while it kneels); full
// poise -> Kneeling (HitResult::staggered: the fight asks its stagger freeze); a phase threshold -> PhaseChange
// (invulnerable; after the kneel when it kneels); health 0 -> Defeated (KeeperDefeated). Immune while it gathers (Intro)
// and while it changes phase; None for a lamp's ring or when no fight is on. Events: KeeperKneel, KeeperPhase,
// KeeperDefeated (the world's Hit event is the world's).
HitResult keeper_take_hit(KeeperState& k, const KeeperDef& d, const KeeperFramework& fw, const HitInfo& hit,
                          CombatEvents& events, std::uint32_t step);
// Her strike met one of its parryable boxes (`box` as step_keeper handed it): the blow is deflected, poise by the beat
// (parry_poise, or the framework's; a lunge 8; parry_fills_poise fills it; x her_strike.poise_mult), and the attack
// ends in its recovery (a lifted keeper falls). A copy's box parried dispels the copy (and gives the parry's poise).
// None when the box is not one it holds now (a stale box, a beat that is not parryable).
HitResult keeper_parried(KeeperState& k, const KeeperDef& d, const KeeperFramework& fw, const AttackBox& box,
                         const HitInfo& her_strike, CombatEvents& events, std::uint32_t step);
// Its hurt boxes in the scene now (none while Waiting / Intro / Defeated / Done; while it changes phase they are there,
// a pogo can bounce off them, a hit is Immune). Returns the count.
std::int32_t keeper_hurt_boxes(const KeeperState& k, const KeeperDef& d, std::array<Box2, combat_max_hurt_boxes>& out);
// The attack boxes it holds now (its active beat's and its copy's), as step_keeper last handed them: for a world step
// that does not step the keeper (the 05:17 slow). `her_feet` aims each box's blow direction. Returns the count.
std::int32_t keeper_attack_boxes(const KeeperState& k, const KeeperDef& d, Vec2 her_feet,
                                 std::array<AttackBox, combat_max_attack_boxes>& out);
// The steps beat `beat` of attack `attack` lasts now: steps x (tells only) the phase's tell multiplier over that of the
// attack's first phase x 1000 / tempo_milli, rounded (a lunge's or a dive's cap rounded up), at least 1.
std::int32_t keeper_beat_length(const KeeperState& k, const KeeperDef& d, const KeeperFramework& fw, std::int32_t attack,
                                std::int32_t beat);
// Her light went out: the fight starts over (health, poise, phase, tempo back; it is home; the gates sink; stage
// Waiting). A defeated keeper stays defeated.
void keeper_reset(KeeperState& k, const KeeperDef& d, CombatEvents& events, std::uint32_t step);
bool keeper_fight_on(const KeeperState& k);   // Intro .. PhaseChange (the camera frames the arena, the gates are up)
bool keeper_defeated(const KeeperState& k);   // Defeated or Done
void keeper_gates(const KeeperState& k, const KeeperFramework& fw, const ArenaDef& a, std::array<GateView, 2>& out);

// =============================================================================================
// What the shell draws (presentation only)
// =============================================================================================

struct KeeperView {
    bool shown = false;                     // false while Waiting (it has not gathered yet) and Done (gone)
    std::int32_t def = -1;
    KeeperStage stage = KeeperStage::Waiting;
    Vec2 feet;
    std::int32_t facing = -1;
    float lift = 0.0f;
    std::string_view pose;                  // the current beat's pose, or "intro", "idle", "walk", "turn", "float",
                                            // "kneel", "phase_change", "break"; points into the KeeperDef or a literal
    std::string_view attack_id;             // the attack under way ("" none)
    BeatKind beat_kind = BeatKind::Tell;    // of the current beat (meaningful while attack_id is not empty)
    float beat_progress = 0.0f;             // 0 .. 1 through the current beat (the halberd swings along its box)
    float tell = 0.0f;                      // 0 .. 1 its tell's light (brightens through a tell beat)
    float health = 1.0f;                    // 0 .. 1 (the HUD's bar at the bottom centre)
    float poise = 0.0f;                     // 0 .. 1 (the gold bar under it)
    bool kneeling = false;
    float kneel = 0.0f;                     // 0 .. 1 through the kneel
    std::int32_t phase = 0;
    float phase_change = 0.0f;              // 0 .. 1 through a phase change (0 when none)
    float appear = 1.0f;                    // 0 .. 1 it gathers out of the stopped time (Intro)
    float dying = 0.0f;                     // 0 .. 1 it breaks into light (Defeated)
    float flash = 0.0f;
    float gates = 0.0f;                     // 0 .. 1 the gates' mesh risen (GateView::shown)
    bool copy_shown = false;                // III
    Vec2 copy_feet;
    std::int32_t copy_facing = 1;
    float copy_strike = 0.0f;               // 0 waiting (its tell) .. 0 - 1 through its strike
    std::string_view copy_pose;             // the copied beat's pose while it strikes, else the chime's
    bool shimmer = false;
    Vec2 shimmer_at;
    float tempo = 1.0f;                     // V's quickening (presentation of the bell)
    std::string_view name_tr;               // the HUD's name
    std::string_view name_en;
};

void keeper_view(const KeeperState& k, const KeeperDef& d, const KeeperFramework& fw, KeeperView& out);

std::string_view keeper_stage_name(KeeperStage s);
std::string_view beat_kind_key(BeatKind k);        // "tell", "active", "pause", "recovery", "move"
bool beat_kind_from_key(std::string_view key, BeatKind& out);
std::string_view beat_move_key(BeatMove m);        // "none", "approach", "leap", ...
bool beat_move_from_key(std::string_view key, BeatMove& out);
std::string_view keeper_idea_key(KeeperIdea i);    // "halberd", "columns", "copies", "saws", "composite"
bool keeper_idea_from_key(std::string_view key, KeeperIdea& out);

// One line per step: <stage> <attack>:<beat>:<beat_steps> <health> <poise> <phase> <tempo> @<x>,<lift> [copy]
void append_keeper_trace(std::string& out, const KeeperState& k);
// FNV-1a 64 over every field (floats as bits).
std::uint64_t keeper_digest(const KeeperState& k);

}  // namespace st
