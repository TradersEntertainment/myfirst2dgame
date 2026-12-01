// st_combat_types.h - the shared vocabulary of the fight (the rework of 1 December 2026: docs/design/REWORK_2026_12.md
// sections 5, 7, 8, 9): boxes in a facing frame, factions, what a hit carries both ways, the events of a step, the
// attack boxes and projectile spawns every attacker hands the world, everything the forge and the charms change
// (CombatMods, ShellStats), what Lokum hands the fight each step (CombatAllies), the fight's own keys (CombatInput),
// a loader report and the digest hash. Every combat module includes it; nothing here steps anything.
//
// Owner: the gameplay architect (docs/handoff/reports/gameplay__architecture.md); builder 1 keeps it after the
// architecture pass. A change here changes five modules (st_combat, st_foes, st_boss, st_gear, st_lokum): write it in
// docs/handoff/reports/gameplay__PROGRESS.md before making it, and keep every other builder's file compiling.
//
// Conventions of every combat module (binding, REWORK 1 and docs/TECH_SPEC.md 4.1):
// - Scene space S: metres, +X right, +Y up, one play plane. Fixed steps of 1/120 s (st_body.h body_step_dt); every
//   timer is an integer step count; seconds in the design are converted to steps in the data (0.85 s -> 102).
// - Every number is a default member initializer equal to the design (or marked [arch]: the architect's choice where
//   the design is silent) and is read from Content/Sunturn/Data/combat.json or gear.json by the module's loader.
// - Chance only through st::Rng seeded from the record or the chapter. No allocation in a step function (fixed
//   capacities below). Deterministic: the same inputs give bit-equal states (the digests prove it).
//
// Portable C++17/20 (TECH_SPEC 4.1).
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "st_math.h"

namespace st {

// ---------------------------------------------------------------------------------------------
// Capacities (fixed arrays: a step never allocates)
// ---------------------------------------------------------------------------------------------

constexpr std::int32_t combat_max_foes = 48;
constexpr std::int32_t combat_max_projectiles = 96;
constexpr std::int32_t combat_max_sparks = 192;
constexpr std::int32_t combat_max_breakables = 48;
constexpr std::int32_t combat_max_hazards = 32;
constexpr std::int32_t combat_max_bulbs = 32;
constexpr std::int32_t combat_max_events = 48;        // events of one step (CombatEvents)
constexpr std::int32_t combat_max_attack_boxes = 4;   // active attack boxes one attacker hands the world in a step
constexpr std::int32_t combat_max_spawns = 8;         // projectiles one attacker fires in a step
constexpr std::int32_t combat_max_hurt_boxes = 4;     // a keeper's body parts
constexpr std::int32_t combat_max_lamps = 64;         // lamps the fight remembers (checkpoints, heals)
constexpr std::int32_t combat_chapters = 5;           // I Saatli .. V Kuzey (the progress file numbers them 1 .. 5)
constexpr std::int32_t combat_max_slots = 3;          // charm slots (8.3)

// ---------------------------------------------------------------------------------------------
// Geometry
// ---------------------------------------------------------------------------------------------

// An axis-aligned box in the play plane (scene metres). Valid when finite and lo <= hi on both axes.
struct Box2 {
    Vec2 lo;
    Vec2 hi;
};

// (x0, y0) .. (x1, y1) in any order: the result is normalised (lo <= hi).
Box2 make_box(float x0, float y0, float x1, float y1);
Box2 box_around(Vec2 centre, Vec2 half);
bool box_valid(const Box2& b);
// Closed overlap (touching counts). False when either box is invalid.
bool boxes_overlap(const Box2& a, const Box2& b);
bool box_contains(const Box2& b, Vec2 p);
Vec2 box_centre(const Box2& b);
// Distance from p to the box (0 inside). A large number for an invalid box.
float box_distance(const Box2& b, Vec2 p);

// A box in a facing frame (5.2): x forward from the owner's centre line, y up from its feet (for a flyer: from its
// body's centre). Metres at the owner's own scale: her table of 5.2 is already at her 0.78 scale, the foes' boxes are
// written at their 0.80 scale, a keeper's at its own size.
struct FacingBox {
    float x0 = 0.0f;
    float x1 = 0.0f;
    float y0 = 0.0f;
    float y1 = 0.0f;
};

FacingBox make_facing_box(float x0, float x1, float y0, float y1);
// To scene space: the owner at `origin`, facing +1 (right) or -1 (left; x mirrored about the origin).
Box2 facing_box_world(const FacingBox& b, Vec2 origin, std::int32_t facing);
// 5.2: the staff's level adds reach along the move's axis (forward: x1 grows; up: y1 grows; down: y0 sinks).
enum class ReachAxis : std::uint8_t { Forward, Up, Down };
FacingBox facing_box_reach(const FacingBox& b, ReachAxis axis, float add);
// A keeper's box moving with its weapon over an active beat (5.7): every edge lerped, k clamped to 0..1.
FacingBox facing_box_lerp(const FacingBox& a, const FacingBox& b, float k);
// Every edge times `scale` (a foe's authored box at another scale).
FacingBox facing_box_scaled(const FacingBox& b, float scale);

// ---------------------------------------------------------------------------------------------
// Who, what and how a hit is
// ---------------------------------------------------------------------------------------------

enum class Faction : std::uint8_t { Lale, Foe, Lokum, World };

// Where a hit came from. Her sources feed her energy and poise rules; the foes' feed her vessel.
enum class HitSource : std::uint8_t {
    Strike,         // her staff: a combo move, the air slash, the up-slash, the pogo (5.2)
    Wave,           // the sun-crescent wave (5.1): pierces foes and armour
    Echo,           // Yanki Kesmesi's echo (10, chapter III)
    Slam,           // Gunes Cakilmasi's landing shock (10, chapter II)
    DashBurn,       // Kor Pelerini's singe or Kor Atilmasi's burn (8.3, 10)
    Shell,          // Lokum's sent shell (9)
    Reflected,      // a projectile she sent back (5.5)
    LampRing,       // the ring of light of a lamp she lit (7): throws foes back, no damage
    FoeAttack,      // a foe's or a keeper's attack box
    FoeProjectile,  // a foe's or a keeper's projectile
    Hazard,         // spikes, a saw on a rail (level data)
};

// Her strike moves (5.2). Index into MoveTunings is move - 1.
enum class StrikeMove : std::uint8_t { None, Combo1, Combo2, Combo3, AirSlash, UpSlash, Pogo, Count };
constexpr std::size_t strike_move_count = static_cast<std::size_t>(StrikeMove::Count) - 1;   // six real moves

// What a target of a hit or an event is.
enum class TargetKind : std::uint8_t {
    None,
    Her,
    Foe,
    Keeper,
    KeeperCopy,     // Can Golgesi's shadow copy (5.7, III)
    Projectile,
    Breakable,
    Hazard,
    Lamp,           // a lamp's head (the pogo strikes it under the hour rule, 5.3)
    Bulb,           // a hanging pogo bulb
    Shell,          // Lokum's shell (a springboard, a pogo target)
    Lokum,
};

// What a hit carries. One struct both ways: her hits on foes, keepers and crates, and their blows on her.
struct HitInfo {
    HitSource source = HitSource::Strike;
    StrikeMove move = StrikeMove::None;
    Faction from = Faction::Lale;
    float damage = 0.0f;              // health (or, on her, flames: see heavy)
    float poise = 0.0f;               // keepers: > 0 = this amount (Lokum's shell, a reflected orb); 0 = the
                                      // framework's number for the source and the move (st_boss KeeperFramework)
    float poise_mult = 1.0f;          // Agir Cekic Carki x1.45 (CombatMods::poise_mult), applied by the keeper
    Vec2 at;                          // the contact point (sparks and ash fly from it)
    Vec2 dir;                         // unit direction of the blow, attacker toward target (knockback, particles)
    float knockback = 0.0f;           // m/s the target is thrown back; 0 = the target's own rule
    std::int32_t knockback_steps = 0;
    std::int32_t attacker_facing = 1;
    std::uint32_t swing = 0;          // her swing id: once per swing per target
    std::int32_t stun_steps = 0;      // a stun the blow carries (the dash's burn: 0.4 s)
    bool from_above = false;          // a pogo or a slam: the beetle's armour does not face it (5.6)
    bool pierces_armour = false;      // the wave (5.1)
    bool flips = false;               // Lokum's shell turns a beetle over (5.6, 9)
    bool finisher = false;            // combo 3: strong knockback, poise x2 (5.2)
    bool critical = false;            // Ayna Dislisi: the hit after a parry (8.3)
    bool heavy = false;               // a keeper's heavy blow: HerTuning::heavy_hit_cost flames (5.1)
    bool parryable = false;           // an attack box her active strike can meet (5.5)
    bool reflectable = false;         // a projectile her active strike sends back (5.5)
};

enum class HitOutcome : std::uint8_t {
    None,       // nothing was there to hit (dead, out of the fight)
    Hit,        // damage dealt
    Killed,     // damage dealt and it broke (foe: ash and sparks; crate: open)
    Blocked,    // the beetle's front armour (5.6): no damage, a clank, she is pushed back
    Immune,     // a keeper changing phase, a foe dying, her invulnerable steps
    Parried,    // met by her strike (5.5)
    Absorbed,   // Lokum's golden shell stopped the blow (9)
};

struct HitResult {
    HitOutcome outcome = HitOutcome::None;
    float damage = 0.0f;              // health removed
    float poise = 0.0f;               // poise added (keepers)
    bool staggered = false;           // a keeper's poise filled: it kneels (5.7)
    bool armour_broken = false;       // the beetle's armour broke for good
    bool flipped = false;             // the beetle lies on its back
    bool knocked_back = false;
    bool stunned = false;
    std::int32_t hitstop = 0;         // steps the target asks for (0: the attacker's rule, HitstopTuning)
};

// One attack box an attacker holds this step (a foe's claw, a keeper's halberd, a landing's area). Active steps only.
struct AttackBox {
    Box2 box;
    HitInfo hit;                      // from, damage, heavy, parryable, dir ...
    TargetKind owner_kind = TargetKind::Foe;   // Foe, Keeper or KeeperCopy
    std::int32_t owner = -1;          // foe index (Foe); 0 (Keeper, KeeperCopy)
    std::int32_t attack = -1;         // the attacker's attack id (foe: FoeAttackId; keeper: attack index)
    std::int32_t beat = -1;           // keeper: the beat index inside the attack (a parried beat), -1 for foes
};

// The projectile kinds (5.1, 5.6, 5.7, 10). Their numbers: combat.json "projectiles" (st_foes.h ProjectileTuning).
enum class ProjectileKind : std::uint8_t {
    Ember,         // the moth's ember (5.6): reflectable
    Feather,       // the crow's feather (5.6): reflectable, sent back it hits the crow for 2
    Orb,           // Golge Bekcisi's shadow orb (5.7): turns toward her, reflectable (3 damage and 2 poise back)
    ShockWave,     // a landing's wave along the floor (5.7): not parryable, jump it
    Spanner,       // Cark Ustasi's spanner (5.7): reflectable
    Saw,           // Cark Ustasi's brass saw wheel rolling along the floor (5.7): pogo it
    FireColumn,    // Kizil Ruzgar's column of fire from the ground (5.7): a glow, then the column
    KeeperEmber,   // Kizil Ruzgar's ember (5.7): pogo it
    SunWave,       // her sun-crescent wave (5.1)
    Echo,          // Yanki Kesmesi's echo (10)
    Count
};
constexpr std::size_t projectile_kind_count = static_cast<std::size_t>(ProjectileKind::Count);

// A projectile an attacker fires this step. The world places it with its kind's tuning; fields left at their
// defaults take the kind's numbers.
struct ProjectileSpawn {
    ProjectileKind kind = ProjectileKind::Ember;
    Faction faction = Faction::Foe;
    Vec2 pos;
    Vec2 vel;                         // m/s; zero = the kind's speed toward `aim`
    Vec2 aim;                         // where to fly when vel is zero (her centre, typically)
    TargetKind source_kind = TargetKind::Foe;   // who fired it (reflections fly back toward the source)
    std::int32_t source = -1;         // foe index; 0 for a keeper
    float damage = -1.0f;             // < 0: the kind's damage (her wave: 2.5 x the staff's, set by st_combat)
    float poise = -1.0f;              // < 0: the kind's
    std::int32_t life_steps = -1;     // < 0: the kind's
    std::int32_t delay_steps = 0;     // a fire column's tell (it glows this long before it rises)
};

// ---------------------------------------------------------------------------------------------
// Events of one step
// ---------------------------------------------------------------------------------------------

enum class CombatEventKind : std::uint8_t {
    // her
    MoveBegan,        // detail: StrikeMove; at: her feet
    Hit,              // a hit landed. detail: HitSource; target, subject; amount: damage; at, dir; flag: it broke / died
    Blocked,          // the beetle's armour (5.6): a clank; she is pushed back
    Parried,          // her strike met a blow (5.5): the ting. target, subject; flag: perfect (05:17 Agir Cekim)
    Reflected,        // a projectile sent back (5.5). subject: projectile slot
    Bounced,          // a pogo or the springboard lifted her (5.3, 9). target: what she bounced off
    DashBegan,        // dir in dir.x
    DashEnded,
    DashBurned,       // a foe singed by the dash (8.3 Kor Pelerini, 10 Kor Atilmasi). subject: foe
    FocusBegan,
    FocusHealed,      // value: flames now
    FocusBroken,
    WaveCast,         // the crescent left her staff. subject: projectile slot
    SlamBegan,        // Gunes Cakilmasi (10)
    SlamLanded,       // at: where; the shock follows as Hit events
    EchoSent,         // Yanki Kesmesi (10)
    SlowBegan,        // 05:17 Agir Cekim (10): the world at 30 %
    SlowEnded,
    Hurt,             // she was hit. amount: flames lost; at, dir; value: flames left
    GoldenShell,      // Lokum's golden shell stopped a blow (9)
    LightOut,         // flames 0: she kneels (5.1)
    FadeOut,          // the screen fades after the kneel
    Respawned,        // she woke at the last lamp. at: her feet
    Checkpoint,       // a lamp she lit saved the checkpoint (7). subject: lamp
    LampHealed,       // the lamp gave flames (7). subject: lamp; value: flames now
    LampRing,         // the ring of light threw foes back (7). subject: lamp; at: the flame
    PoleKindled,      // a cut or a parry kindled her capped staff (5.0). subject: foe; value: hour in minutes
    // foes
    FoeNoticed,       // subject: foe
    FoeTell,          // subject: foe; value: FoeAttackId (its anticipation: pose and light)
    FoeAttack,        // subject: foe; value: FoeAttackId (active)
    FoeStunned,       // subject: foe; value: steps
    FoeArmourBroken,  // subject: foe (brass shards fly)
    FoeFlipped,       // subject: foe (on its back)
    FoeSettled,       // a moth settled on a lamp's head. subject: foe; value: lamp
    FoeLampOut,       // a moth put a lamp out (its hour is lost). subject: foe; value: lamp
    FoeDied,          // subject: foe; at: where it broke into ash and sparks
    // the keeper
    KeeperBegan,      // the fight starts (the gates rise). value: KeeperDef index
    KeeperTell,       // value: attack index; at: where it will act (a teleport's shimmer)
    KeeperActive,     // value: attack index
    KeeperPhase,      // value: the new phase (0-based)
    KeeperKneel,      // its poise filled
    KeeperRose,       // the kneel ended
    KeeperToll,       // V, phase 3: the tower bell (value: tempo in thousandths)
    KeeperTeleport,   // III: it arrives (at)
    KeeperDefeated,   // value: KeeperDef index
    GatesRising,
    GatesSinking,
    // loot
    SparksDropped,    // value: sparks; at
    SparkGathered,    // value: sparks; detail: 0 by her, 1 by Lokum
    CoreGained,       // value: cores
    FragmentGained,   // value: fragments
    BreakableBroken,  // subject: breakable slot (a cracked floor's collision goes: the loop removes it)
    Count
};

struct CombatEvent {
    CombatEventKind kind = CombatEventKind::Hit;
    std::uint32_t step = 0;           // the body step it happened on (BodyMotion::step)
    Vec2 at;
    Vec2 dir;
    TargetKind target = TargetKind::None;
    std::int32_t subject = -1;        // foe / projectile / breakable / lamp index, -1 none
    std::int32_t value = 0;
    float amount = 0.0f;
    std::uint8_t detail = 0;
    bool flag = false;
    bool airborne = false;            // she was in the air when it happened
    // REWORK 15.11: an airborne hit on a foe and every pogo bounce are links of the breath (grounded combo hits are
    // not). The loop hands an event with links_breath to the breath with breath_key as its thing (A7.3: the same thing
    // twice in one breath links once): combat_breath_key(target, subject), never a strike point's index.
    bool links_breath = false;
    std::int32_t breath_key = 0;
};

// The breath's key of a fight thing: -1000 - 1000 x kind - slot (slots < 1000), apart from strike points (>= 0) and
// karaltilar (-2 - index, st_breath).
std::int32_t combat_breath_key(TargetKind kind, std::int32_t slot);

struct CombatEvents {
    std::array<CombatEvent, combat_max_events> items = {};
    std::int32_t count = 0;
    std::int32_t dropped = 0;
    void clear() {
        count = 0;
        dropped = 0;
    }
    void push(const CombatEvent& e) {
        if (count < combat_max_events) {
            items[static_cast<std::size_t>(count)] = e;
            ++count;
        } else {
            ++dropped;
        }
    }
};

// ---------------------------------------------------------------------------------------------
// What the forge, the charms and the abilities change (st_gear computes it; the fight reads only these numbers)
// ---------------------------------------------------------------------------------------------

// The six charms of 8.3 (bit i of a mask = CharmId i).
enum class CharmId : std::uint8_t { QuickMainspring, MirrorGear, EmberCloak, HeavyHammer, SparkMagnet, LastBreathBell, Count };
constexpr std::size_t charm_count = static_cast<std::size_t>(CharmId::Count);
// The abilities of the memory dungeons (10; bit i = AbilityId i).
enum class AbilityId : std::uint8_t { EmberDash, SunSlam, EchoCut, SlowParry, Seal, Count };
constexpr std::size_t ability_count = static_cast<std::size_t>(AbilityId::Count);

std::uint32_t charm_bit(CharmId c);
std::uint32_t ability_bit(AbilityId a);

// Everything the forge (8.2), the charms (8.3) and the abilities (10) change in her fight. combat_base_mods (st_combat)
// gives the values with no gear; gear_mods (st_gear) the values of what she owns and wears.
struct CombatMods {
    // Saat Asasi (the staff), level 1 .. 5
    std::int32_t staff_level = 1;
    float staff_damage = 1.0f;          // 1.0 / 1.4 / 1.9 / 2.5 / 3.2
    float reach_add = 0.0f;             // 0 / 0.15 / 0.30 / 0.45 / 0.60 m along each move's reach axis
    // Alev Kabi (the vessel), level 1 .. 4
    std::int32_t vessel_level = 1;
    std::int32_t max_flames = 5;        // 5 / 6 / 7 / 8
    std::int32_t focus_steps = 102;     // 0.85 / 0.78 / 0.70 / 0.60 s = 102 / 94 / 84 / 72 steps
    // the charms worn (bits), for presentation and records only: the numbers below are what the fight reads
    std::uint32_t charms = 0;
    float strike_speed = 1.0f;          // Hizli Zemberek 0.75: startup and recovery x this (rounded, at least 1)
    std::int32_t combo_window_add = 0;  // Hizli Zemberek +6
    std::int32_t parry_window_add = 0;  // Ayna Dislisi +4: her active box parries this many steps longer
    float parry_energy_mult = 1.0f;     // Ayna Dislisi x2
    bool parry_crit = false;            // Ayna Dislisi: the next hit after a parry is critical ...
    float crit_mult = 2.0f;             // ... x2
    float dash_cooldown_mult = 1.0f;    // Kor Pelerini 0.7 (the loop hands it to the body's dash, REWORK 15.6)
    bool dash_singe = false;            // Kor Pelerini: a dash through a foe singes it ...
    float singe_damage = 1.0f;          // ... 1 damage
    std::int32_t singe_stun_steps = 48; // ... stun 0.4 s
    float poise_mult = 1.0f;            // Agir Cekic Carki 1.45
    float spark_mult = 1.0f;            // Kivilcim Miknatisi 1.4 (loot sparks)
    float draw_radius = 1.2f;           // she draws sparks within this (the magnet: 3.0)
    float lokum_gather_radius = 0.0f;   // > 0: Lokum gathers within this (the magnet: 14); 0 = his own (6)
    bool last_breath = false;           // Son Nefes Cani: at last_breath_flames or fewer ...
    std::int32_t last_breath_flames = 2;
    float last_breath_mult = 1.45f;     // ... her damage x1.45 and a gold aura
    // the abilities owned (bits of AbilityId)
    std::uint32_t abilities = 0;
};

bool mods_have(const CombatMods& m, AbilityId a);
bool mods_wear(const CombatMods& m, CharmId c);

// Lokum'un Pirinc Kabugu (his shell, 8.2), level 1 .. 4: what his sent shell does and how often the golden shell
// comes. gear_shell (st_gear) fills it; st_lokum reads it.
struct ShellStats {
    std::int32_t level = 1;
    float damage = 2.0f;                // 2 / 3 / 4 / 5
    float poise = 3.0f;                 // 3 / 4 / 5 / 6
    std::int32_t cooldown_steps = 336;  // 2.8 / 2.3 / 1.9 / 1.5 s
    std::int32_t shield_steps = 3000;   // the golden shell: 25 / 22 / 19 / 16 s before it can again
    float gather_radius = 0.0f;         // > 0: the magnet's radius (14 m); 0 = LokumTuning::gather_radius (6 m)
};

// ---------------------------------------------------------------------------------------------
// The step's inputs from the other modules
// ---------------------------------------------------------------------------------------------

// The fight's own keys for one step (2). The body's keys stay in st::BodyInput (move, down, jump, strike, cap);
// the loop copies the shared ones here. Presses are edges on the step they happen (latched to a step like the lab's).
struct CombatInput {
    float move = 0.0f;              // -1 .. 1 (the body's move): the dash's direction, focus breaks on it
    bool up = false;                // W held: the up-slash (2)
    bool down = false;              // S held (the body's down): the pogo and the plant, Gunes Cakilmasi with jump
    bool jump_pressed = false;      // Space (focus breaks; down + jump in the air is the slam when owned)
    bool strike_pressed = false;    // left button (seen, for the combo's press step; the body keeps the buffer)
    bool dash_pressed = false;      // Left Shift tap (5.4): read here (focus breaks on it); the dash itself is the body's
    bool focus_held = false;        // F held (5.1)
    bool wave_pressed = false;      // R (5.1)
};

// REWORK 15.6: the dash lives in st_body (a dash phase, its numbers in the body's data, owned by the movement pass).
// The loop fills this from the body after step_body; the fight reads it (st_strike's recovery put away when a dash
// begins, Kor Pelerini's singe and Kor Atilmasi's burn and invulnerability while it runs, her act shown as a dash).
struct DashView {
    bool active = false;            // she is dashing this step
    bool began = false;             // the dash began on this step
    bool ended = false;             // the dash ended on this step
    std::int32_t dir = 1;
};

// What Lokum hands the fight for this step (st_lokum lokum_allies, after step_lokum; zero = no Lokum).
struct CombatAllies {
    bool present = false;           // Lokum is in this world
    Vec2 lokum_feet;
    // the golden shell (9): a blow that would put her light out is stopped while this is true
    bool golden_ready = false;
    // the sent shell (9): its hit box this step (each foe once per slide)
    bool shell_active = false;
    Box2 shell_box;
    std::int32_t shell_dir = 1;
    std::uint32_t shell_slide = 0;  // the slide's id (a new slide hits a foe again)
    float shell_damage = 0.0f;      // ShellStats::damage
    float shell_poise = 0.0f;       // ShellStats::poise
    // his shell's top: a pogo on it bounces her springboard_apex (9); landing on it from above is springboard_bounce
    bool shell_pogo = false;
    Box2 shell_top;
    float springboard_apex = 2.6f;
    bool springboard_bounce = false;  // this step she landed on him from above (falling faster than 2 m/s): bounce
    // spark gathering (8.1, 9): sparks within gather_radius of his feet fly to him while gather is true
    bool gather = false;
    float gather_radius = 6.0f;
};

// ---------------------------------------------------------------------------------------------
// Loaders, names, hour text, the digest hash
// ---------------------------------------------------------------------------------------------

// The report of every combat loader (parse_combat, parse_gear, parse_lokum): errors mean nothing was applied.
struct CombatReport {
    std::vector<std::string> errors;    // "combat.json:12:5: ..."
    std::vector<std::string> warnings;  // a key missing from the file (its compiled default is used)
    bool ok() const { return errors.empty(); }
};

namespace json {
class Value;
class Diag;
}  // namespace json

// A loader of one section object of a data file (combat.json "her", "moves.combo1", "foes.moth" ...; builder 1, added
// after the architecture pass; any module may use it). Every read names a key: a missing key warns and keeps the
// compiled default; a wrong type or a value outside [lo, hi] is an error (the default is kept); finish() reports every
// member that was never read as an error ("about", free text, is always allowed). The caller applies nothing when the
// Diag holds an error (st_feel's pattern). Not for step functions (it allocates).
class TuningReader {
public:
    TuningReader(const json::Value& obj, json::Diag& diag, std::string_view where);
    bool valid() const { return obj_ != nullptr; }   // the value was an object (else one error was reported)
    void num(std::string_view key, float& v, float lo, float hi);
    void steps(std::string_view key, std::int32_t& v, std::int32_t lo, std::int32_t hi);   // a whole number
    void flag(std::string_view key, bool& v);
    void box(std::string_view key, FacingBox& v, float lo, float hi);   // [x0, x1, y0, y1], x0 <= x1, y0 <= y1
    void vec2(std::string_view key, Vec2& v, float lo, float hi);       // [x, y]
    // A string among `options` (count of them): `index` becomes its position.
    void choice(std::string_view key, const std::string_view* options, std::size_t count, std::int32_t& index);
    // A nested member (marked read), or nullptr (a warning when absent and `required_warn`).
    const json::Value* member(std::string_view key, bool required_warn = true);
    void finish();

private:
    const json::Value* find_used(std::string_view key, bool warn_missing);
    const json::Value* obj_ = nullptr;
    json::Diag* diag_ = nullptr;
    std::string where_;
    std::vector<std::uint8_t> used_;
};

// The same calls as TuningReader, collecting each field's name and value instead of reading them, so that one list of
// fields per tuning serves the loader and a field-by-field comparison (tests: the compiled defaults equal the file).
class TuningFields {
public:
    explicit TuningFields(std::string_view where) : where_(where) {}
    void num(std::string_view key, float& v, float lo, float hi);
    void steps(std::string_view key, std::int32_t& v, std::int32_t lo, std::int32_t hi);
    void flag(std::string_view key, bool& v);
    void box(std::string_view key, FacingBox& v, float lo, float hi);
    void vec2(std::string_view key, Vec2& v, float lo, float hi);
    void choice(std::string_view key, const std::string_view* options, std::size_t count, std::int32_t& index);
    void finish() {}
    std::vector<std::string> names;     // "her.flames", "moves.combo1.box[1]" ...
    std::vector<double> values;

private:
    void add(std::string_view key, std::string_view suffix, double v);
    std::string where_;
};
// "name a != b; ..." for every field where two collections differ (and a note when their lists differ); "" when equal.
std::string tuning_fields_diff(const TuningFields& a, const TuningFields& b);

// "05:17" -> 317 minutes. False (out untouched) unless HH:MM with HH 00..23 and MM 00..59.
bool parse_hour_min(std::string_view text, std::int32_t& out);
// 317 -> "05:17"; anything outside 0 .. 1439 -> "--:--".
std::string hour_min_text(std::int32_t minutes);

std::string_view faction_name(Faction f);
std::string_view hit_source_name(HitSource s);
std::string_view strike_move_name(StrikeMove m);
std::string_view target_kind_name(TargetKind k);
std::string_view hit_outcome_name(HitOutcome o);
std::string_view projectile_kind_key(ProjectileKind k);     // "ember", "feather", ... (combat.json keys)
bool projectile_kind_from_key(std::string_view key, ProjectileKind& out);
std::string_view combat_event_name(CombatEventKind k);
std::string_view charm_key(CharmId c);                      // "quick_mainspring", ... (gear.json keys)
bool charm_from_key(std::string_view key, CharmId& out);
std::string_view ability_key(AbilityId a);                  // "ember_dash", "sun_slam", "echo_cut", "slow_parry", "seal"
bool ability_from_key(std::string_view key, AbilityId& out);

// FNV-1a 64 over bit patterns (floats by their bits): the combat modules' digests. Same bytes, same order, every
// platform.
struct CombatHash {
    std::uint64_t h = 14695981039346656037ull;
    void byte(std::uint8_t c);
    void u32(std::uint32_t v);
    void u64(std::uint64_t v);
    void i32(std::int32_t v);
    void f32(float v);
    void flag(bool v);
    void v2(Vec2 v);
    void box(const Box2& b);
};

}  // namespace st
