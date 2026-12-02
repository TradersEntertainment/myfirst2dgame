// st_play.h - the playable loop of a combat chapter (the rework of 2026-12-01: docs/design/REWORK_2026_12.md, the
// integration brief docs/handoff/briefs/rework_integration.md items 1 - 4): the glue between the feel lab
// (st_feel_lab.h, the lab that runs all five chapters) and the gameplay core (Core/st_combat, st_foes, st_boss, st_gear,
// st_lokum). The lab owns one LabPlay; in a chapter whose combat switch is on (probe "lab" "combat": true, ruling 2)
// FeelLab::step hands it the body, the strike, the breath and the feedback of every step and LabPlay steps the seam in
// its fixed order (Core/st_combat.h "THE SEAM"; native/sandbox/combat_sandbox.cpp is the reference). With the switch off
// nothing here runs: the four lab records replay to their phase-1 digests.
//
// What is here:
// - PlayChapter: the probe's data for it. The root's "combat" block (the world's seed, Lokum's start and his hour, the
//   foes, breakables, hazards and bulbs, the keeper's arena and a guardian's, ground lamps, weight plates and buttons,
//   the geometry that changes, the moving gear platforms, the end lamp, where the chapter teaches a verb), "regions" (a
//   street and its memory dungeon in
//   one file: each region's x range, camera clamp, look, entry and exit door), "seams" (the chapter's two seam houses),
//   "townsperson", "updrafts" (Kapadokya's warm column: chapter data stepped by the lab, ruling 28) and lab.strip.gate
//   (the east gate: the old x < 160 m search is gone). read_probe_play reads them (read_probe_feel_value calls it).
// - LabPlay: the fight's whole state (one CombatWorld per region, her LaleCombat, Lokum, the gear, the forge's page,
//   the geometry table, the platforms' clock) and its step. Every rule is the core's; LabPlay only orders the calls,
//   applies what the fight asks of the loop (loot to the gear, a charm found in a breakable, the checkpoint, her wake,
//   the gates, a broken floor, doors and bridges held by Lokum) and moves the changing geometry (REWORK 15.25: an id ->
//   segment table; a segment is disabled by collapsing it to zero length, never erased). It remembers, for the view
//   only, how often she used each verb (the help strip).
//
// Determinism: integer steps, no clock, no allocation in a step beyond what the core's step does; the regions' worlds
// are seeded from the chapter (or a record), their Rng state folded into the lab's digests (ruling 27).
//
// Portable C++17/20 (TECH_SPEC 4.1), like st_feel_lab.h. Tests: native/demo/test_play.cpp.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "Core/st_body.h"  // lint-allow(header): the lab calls the core itself (brief: the lab's code is the game's code)
#include "Core/st_boss.h"  // lint-allow(header): see above (the rework: the keepers' arenas)
#include "Core/st_breath.h"  // lint-allow(header): see above
#include "Core/st_combat.h"  // lint-allow(header): see above (the rework: the fight)
#include "Core/st_combat_types.h"  // lint-allow(header): see above
#include "Core/st_feedback.h"  // lint-allow(header): see above
#include "Core/st_feel.h"  // lint-allow(header): see above
#include "Core/st_gear.h"  // lint-allow(header): see above (the rework: the forge)
#include "Core/st_lokum.h"  // lint-allow(header): see above (the rework: Lokum)
#include "Core/st_math.h"  // lint-allow(header): see above
#include "Core/st_strike.h"  // lint-allow(header): see above

namespace st {
namespace json {
class Value;
class Diag;
}  // namespace json
}  // namespace st

namespace stdemo {

// =================================================================================================
// The chapter's data (the probe)
// =================================================================================================

// A dungeon's Memory Bell (REWORK 10; engineer B): rung after the region's guardian is beaten (E within reach, or her
// strike meeting the bell), it gives the gear its cores and the chapter's ability for good and wakes the Time Bridge
// outside (a geometry row of kind bridge, there from then on: the gear owns the ability). Rung again it only sings.
struct PlayBell {
    bool present = false;
    std::string point;                    // the id of a strike point of kind bell ("strike" "points"), in the region
    std::int32_t point_index = -1;        // StrikeWorld::points index (resolved when read)
    st::Vec2 at;                          // that point (E's reach is measured to it)
    st::AbilityId ability = st::AbilityId::EmberDash;   // I Kor Atilmasi .. V Gundondu Muhru
    std::int32_t cores = 1;               // mainspring cores it gives
    std::string bridge;                   // the "combat" "geometry" row of kind bridge it wakes ("" none)
    float reach = 1.5f;                   // m (x) from her feet to the bell for E ...
    float reach_up = 3.0f;                // ... the bell at most this far above her feet (and at most 0.5 m below)
};

// A region of a chapter file (REWORK 10, 11): the street, or a memory dungeon reached through a seam house. Her feet's x
// decides which region she is in; each region keeps its own fight (its foes, at most one arena) for the whole chapter.
struct PlayRegion {
    std::string id;                       // "street", "dungeon"
    float x0 = 0.0f;                      // her feet in [x0, x1] are in it (regions do not overlap)
    float x1 = 0.0f;
    float camera_x_lo = 0.0f;             // the camera's clamp while she is in it (presentation)
    float camera_x_hi = 0.0f;
    std::string look;                     // the shell's light and sky for it ("street", "memory")
    st::Vec2 entry;                       // where she stands when she enters it (a dungeon: from its seam house)
    bool has_door = false;                // a dungeon's exit door: E there takes her back to its seam house
    st::Vec2 door;
    float door_reach = 1.2f;              // m (x) from her feet to the door ...
    float door_reach_up = 1.5f;           // ... and at most this far above or below it (a storey apart: no)
    std::string seam;                     // the seam house it is entered from ("" the street)
    bool entry_checkpoint = false;        // entering it saves the checkpoint at its entry (10: dying in a dungeon
                                          // wakes her at its entry; a dungeon's default)
    PlayBell bell;                        // its Memory Bell (a dungeon's; engineer B)
};

// One of a chapter's two seam houses (ruling 21; until engineer C switches the shell they stand in the shell's table
// too, SunturnProbeDemo.cpp SetupFeelDioramas: the same numbers and words).
struct PlaySeam {
    std::string id;
    st::Vec2 at;                          // the house's door on the street (E within reach)
    float z = 4.6f;                       // the house's depth (presentation)
    float depth_offset = 1.0f;            // the seam's depth in the facade (presentation)
    float bridge_x0 = 0.0f;               // the Time Bridge it wakes (presentation and the shell's collision today)
    float bridge_x1 = 0.0f;
    float bridge_y = 0.0f;
    std::string asset;                    // the house's mesh prefix ("pk_dio_ege")
    st::Bilingual title;
    st::Bilingual hour_tag;
    st::Bilingual memory_title;
    st::Bilingual secret;                 // the line when it parts
    std::string dungeon;                  // the region it opens (the memory dungeon); "" its small memory room
    float reach = 1.5f;                   // m (x) from her feet to its door for E ...
    float reach_up = 1.5f;                // ... and at most this far above or below it
};

// The chapter's townsperson (v1.0's SunturnProbeNpcs.cpp table, now data).
struct PlayTownsperson {
    bool present = false;
    std::string asset;                    // "pk_npc_ege"
    float x = 0.0f;                       // on the walkway
    float z = 0.85f;                      // the walkway's back edge (presentation)
    st::Bilingual name;
    std::vector<st::Bilingual> before;    // what they say before the chapter wakes (three lines)
    std::vector<st::Bilingual> after;     // and after (two lines)
    float talk_range = 2.2f;              // m (x): E talks, U opens the forge (8.2)
};

// What changes in the collision (REWORK 15.25). A door is there unless its plate is held (or its button pressed); a
// bridge is there only while held; a wall stays (a hook for the shell's later changes); a platform moves.
enum class PlayGeometryKind : std::uint8_t { Door, Bridge, Wall, Gate, CrackedFloor, Platform };

// A platform's path (engineer B: design 10's turning gear platforms beside the straight lift). Line: there and back along
// `travel`. Circle: its middle goes round `centre` at a constant angular speed, one turn a period (counter-clockwise
// unless `clockwise`), the platform kept level. Arc: from its start round `centre` by `sweep_deg` and back, at a
// constant angular speed. The radius and the starting angle are those of its middle at the start ("a", "b").
enum class PlayPath : std::uint8_t { Line, Circle, Arc };

struct PlayGeometryDef {
    std::string id;                       // "door_1"; a named collision segment (a barrier's id) is taken over
    PlayGeometryKind kind = PlayGeometryKind::Door;
    st::CollisionSegment shape;           // where it is (a platform: at the start of its path)
    bool named = false;                   // the shape is the collision's segment of this id (barrier ids survive)
    std::string plate;                    // a door or a bridge: the weight plate that holds it ("" none)
    std::string button;                   // ... or the button that opens it
    std::int32_t ability = -1;            // ... or the ability that opens a door for good (st::AbilityId; V: the seal) or
                                          // keeps a bridge there (a Memory Bell's Time Bridge); -1 none
    st::Vec2 travel;                      // a platform on a line: from its start to the far end of its path
    std::int32_t period_steps = 0;        // a platform: one way and back, or one turn (>= 2)
    std::int32_t phase_steps = 0;         // where in its period it starts
    PlayPath path = PlayPath::Line;       // a platform's path
    st::Vec2 centre;                      // Circle, Arc: the centre it turns about
    float sweep_deg = 0.0f;               // Arc: degrees from its start (counter-clockwise +), there and back
    bool clockwise = false;               // Circle: turns clockwise
};

// Her verbs as the help strip teaches them (the director's ruling, 2026-12-01: one line a verb, only what the moment
// teaches; st_play_view.h PlayHelpLine). Move A / D, Jump Space, Strike the left click, Dash Shift, Parry the right
// click (the cap), Focus F held, Wave R, Lokum Q (his shell), Talk E, Forge U; the dungeons' abilities (the content
// pass's requests, the repair after the review): Slam S + Space in the air (Gunes Cakilmasi, II), Echo the combo's
// finisher (Yanki Kesmesi, III), Slow a parry at the last moment (05:17 Agir Cekim, IV), Seal the keepers' gate it
// opens (Gundondu Muhru, V: no key of its own) - their lines show only while she owns the ability.
enum class PlayVerb : std::uint8_t { Move, Jump, Strike, Dash, Parry, Focus, Wave, Lokum, Talk, Forge, Slam, Echo, Slow, Seal, Count };
constexpr std::size_t play_verb_count = static_cast<std::size_t>(PlayVerb::Count);
std::string_view play_verb_key(PlayVerb v);                     // "move", "jump", ... (the probe's "teach" rows)
bool play_verb_from_key(std::string_view key, PlayVerb& out);
// Uses after which a verb counts as learned (its help line fades out over a second, then stays away): walking counts
// a use a second; a strike, a dash, a jump, the wave, Q, E, U a use a press that acted; a parry a blow met; focus one
// begun; a slam one begun, an echo one sent, a slow one begun; the seal once the gate it opens let her in (the fight
// behind it began). [arch] presentation numbers (no rule reads them).
constexpr std::array<std::int32_t, play_verb_count> play_verb_learn_uses = {3, 3, 4, 3, 2, 2, 2, 3, 2, 2, 2, 2, 2, 1};

// Where the chapter teaches a verb (combat "teach": [{"verb": "dash", "x": [x0, x1]}]): its help line shows while her
// feet are inside x0 - x1 and she has not learned it. Presentation only: not hashed (records never depend on it).
struct PlayTeach {
    PlayVerb verb = PlayVerb::Dash;
    float x0 = 0.0f;
    float x1 = 0.0f;
};

// The probe's data for the loop (read_probe_play). Everything is optional: a chapter without a "combat" block has
// no fight (its switch may still be on: the loop then runs with an empty world).
struct PlayChapter {
    bool present = false;                 // the probe had a "combat" block
    std::int32_t chapter = 0;             // 1 .. 5 (the progress file's chapter: probe "chapter"); 0 unknown
    std::uint64_t seed = 1;               // the regions' worlds' Rng (ruling 27: from the chapter, or a record)
    bool has_lokum = false;
    st::Vec2 lokum_at;                    // Lokum's start (his feet)
    std::int32_t lokum_hour = -1;         // his candle's hour in minutes (ruling 13); -1: combat.json's candle_hour
    float view_half = 7.5f;               // m: half the camera's width at her plane (19 m, fov 25, 16:9): Lokum's
                                          // "out of view" (a data number: records never depend on the camera)
    st::CombatLayout layout;              // every foe, breakable, hazard and bulb (each in the region holding it)
    std::vector<st::ArenaDef> arenas;     // the keeper's ("arena") and a guardian's ("guardian"): one per region
    std::vector<st::LokumPlate> plates;
    std::vector<st::LokumButton> buttons;
    // combat.buttons[] with "echo": true (the content pass's request: Kyoto's gong): pressed for good by her echo
    // (Yanki Kesmesi) overlapping its box, never by Lokum's shell; a door or bridge names it as any button
    std::vector<st::LokumButton> echo_buttons;
    std::vector<PlayGeometryDef> geometry;
    std::vector<PlayRegion> regions;      // none: one region over the whole strip
    std::string tower_lamp;               // the chapter's end lamp (16): lit after the keeper, the chapter ends
    std::vector<std::string> ground_lamps;   // the ground lamps' ids (they are lamps of the strike world: the view draws
                                             // pk_prop_ground_lamp under each; not hashed: the strike world holds them)
    std::vector<PlayTeach> teach;         // where the chapter teaches the dash, the parry ... (the help strip; not hashed)
    // any chapter (combat or not)
    std::vector<PlaySeam> seams;
    PlayTownsperson townsperson;
    std::vector<st::ArenaUpdraft> updrafts;   // ruling 28: recorded chapter data, stepped by the lab
    bool has_gate = false;                // lab.strip.gate: the chapter's east gate (the portal)
    st::Vec2 gate;
};

// Reads the probe's root members of PlayChapter. The ground lamps of the "combat" block are added to `world` (st_lokum
// add_ground_lamp: a lamp and its port 0.45 m up), the named collision segments are looked up in `collision`. Every
// problem goes to diag ("file:line:col: ..."); unknown keys are errors; `out` is filled even when diag holds errors
// (read_probe_feel_value then refuses the whole file).
void read_probe_play(const st::json::Value& root, st::Collision& collision, st::StrikeWorld& world, PlayChapter& out,
                     st::json::Diag& diag);

// FNV-1a 64 over every rule number of the chapter's play data (records of a combat chapter name it with the probe).
std::uint64_t play_chapter_hash(const PlayChapter& c);

// The east gate's point (the portal): lab.strip.gate when given; else the east end of the rightmost low safe floor
// inside the street region (the whole strip without regions) less 0.85 m, as before but without the old x < 160 m
// limit. False: none.
bool play_gate_point(const PlayChapter& c, const st::Collision& collision, st::Vec2& out);

// The warm column (ruling 28): her upward speed pushed toward up_speed while she is airborne inside it.
void apply_play_updraft(st::BodyMotion& body, const st::ArenaUpdraft& u);

// =================================================================================================
// The loop
// =================================================================================================

// One step's keys of a combat chapter beyond the body's (st::BodyInput): the lab builds them from its LabInput.
struct PlayKeys {
    bool up = false;                      // W held: the up-slash's aim (ruling 5)
    bool up_pressed = false;              // W pressed: the forge's cursor (S's edge: the held down's, kept by LabPlay)
    bool focus = false;                   // F held (5.1)
    bool wave = false;                    // R pressed (5.1)
    bool lokum = false;                   // Q pressed (9)
    bool forge = false;                   // U pressed: the forge's page at a lit lamp or the townsperson (8.2)
    bool interact = false;                // E pressed: talk, enter a seam house, leave a dungeon (nearest first)
    bool back = false;                    // "Son fenere don": back to the last lamp (the pause screen)
    bool screen = false;                  // a screen is open: the fight holds (ruling 23)
};

// What E would do where she stands (nearest first; the shell's prompt). Ring: a dungeon's Memory Bell (engineer B).
enum class PlayInteract : std::uint8_t { None, Talk, Enter, Room, Leave, Ring };

// What the loop needs of the lab for one step (every pointer required).
struct PlayStepIo {
    st::BodyMotion* body = nullptr;
    const st::BodyTuning* tuning = nullptr;
    st::Collision* collision = nullptr;           // the lab's: the geometry is moved in it
    st::StrikeState* strike = nullptr;
    st::StrikeWorld* strike_world = nullptr;
    const st::FeelStrike* strike_numbers = nullptr;    // feel.json's (combat_strike_feel adds the move's timeline)
    st::FeedbackState* fb = nullptr;
    const st::FeelFeedback* feedback_numbers = nullptr;
    st::BreathState* breath = nullptr;
    st::BreathEvents* breath_events = nullptr;    // cleared by the lab; appended to here
    st::StrikeEvents* strike_events = nullptr;    // cleared by the lab; step_strike's and the fight's
    st::BodyEvents* body_events = nullptr;        // out: this step's body events
    const st::ArenaUpdraft* live_updraft = nullptr;   // the shell's set_updraft (live play only; null: none)
    float held_cap_bonus = 0.0f;                  // the lab's tool sprint (FeelLab::set_run_cap_bonus)
    st::BodyInput body_in;                        // the step's body keys
    PlayKeys keys;
    // out
    bool placed = false;                          // she was placed this step (a door, the last lamp, her wake)
};

// The loop's own record of what happened this step (tests, the log, the shell's sounds).
struct PlayStepReport {
    bool held = false;                            // a screen or the forge's page held the fight
    bool frozen = false;                          // a hit-stop step
    bool world_step = false;                      // the fight stepped (LabPlay::out() holds this step's events)
    PlayInteract interact = PlayInteract::None;   // what an E press did
    std::int32_t interact_subject = -1;           // the seam / region it did it with
    bool talk = false;                            // E asked the shell to open the townsperson's talk
    bool room = false;                            // E asked the shell to open a seam house's small memory room
    std::int32_t room_seam = -1;
    bool forge_opened = false;
    st::ForgeAction forge_action = st::ForgeAction::None;
    bool gear_changed = false;                    // the shell saves the progress file (never in a replay)
    bool woke = false;                            // she woke at the checkpoint lamp (her light was out)
    bool back = false;                            // "Son fenere don" placed her
    std::int32_t region_from = -1;                // a region change this step (a door, a wake)
    std::int32_t region_to = -1;
    std::int32_t bell_rung = -1;                  // the region whose Memory Bell gave its gifts this step (the cores,
                                                  // the ability, the bridge: the shell's sound and words)
    std::int32_t bell_waits = -1;                 // the region whose bell was rung before its guardian fell (it sings,
                                                  // gives nothing)
    std::int32_t charm_found = -1;                // a charm (CharmId) found in a breakable broken this step (a hidden
                                                  // niche, 8.3): the gear owns it from now on (the shell's words, the save)
    std::int32_t echo_struck = -1;                // an echo button (PlayChapter::echo_buttons index) her echo struck this
                                                  // step: pressed for good (the shell's sound)
};

// The geometry as it stands (presentation and tests): one row per changing segment.
struct PlayGeometry {
    std::string id;
    PlayGeometryKind kind = PlayGeometryKind::Door;
    st::CollisionSegment shape;           // where it is when there (a platform: where it is now)
    std::int32_t segment = -1;            // its index in the lab's collision (stable: collapsed, never erased)
    bool there = true;
    std::int32_t def = -1;                // PlayChapter::geometry index (-1: a gate or a cracked floor)
    std::int32_t region = -1;             // a gate's or a cracked floor's region
    std::int32_t slot = -1;               // a gate: 0 / 1; a cracked floor: its breakable slot
};

// Presentation memory (engineer B, the world view: st_play_view.h): the fight's recent events the view animates over
// a few steps (a lamp's ring of light, a parry's ring, a slam's shock, a hit's sparks, a foe breaking), each with the
// fight step it happened on (so a hit-stop and a screen hold it as they hold the fight). No rule reads it; not in a
// digest.
enum class PlayFxKind : std::uint8_t { None, LampRing, Parry, Slam, Hit, Reflect, FoeDied, Kill };
constexpr std::int32_t play_fx_max = 24;
struct PlayFx {
    PlayFxKind kind = PlayFxKind::None;
    st::Vec2 at;
    st::Vec2 dir;                         // a hit's direction (its sparks fly along it)
    float size = 0.0f;                    // a ring's full radius (m)
    std::uint32_t step = 0;               // LabPlay::world_steps() when it happened
};

// One region's fight.
struct PlayRegionState {
    st::CombatWorld world;
    std::int32_t arena = -1;              // PlayChapter::arenas index, -1 none
    std::array<std::int32_t, 2> gate_geometry = {-1, -1};   // the arena's two gates (PlayGeometry rows)
    bool keeper_beaten = false;           // its keeper or guardian was beaten (progress)
};

class LabPlay {
public:
    LabPlay();

    // ---- data ----
    // combat.json and gear.json as parsed (the shell, the tools); the compiled defaults until then.
    void set_data(const st::CombatData& data, const st::LokumTuning& lokum, const st::GearTuning& gear);
    // The same from the files' texts; false and messages when one cannot be read (the compiled defaults stay for it).
    bool set_data_texts(std::string_view combat_json, std::string_view gear_json, std::vector<std::string>& messages);
    const st::CombatData& data() const { return data_; }
    const st::GearTuning& gear_tuning() const { return gear_t_; }
    const st::LokumTuning& lokum_tuning() const { return lokum_t_; }
    // What she owns (the progress file's "gear", or a record's); the mods follow at once.
    void set_gear(const st::Gear& g);
    // The regions' seed (0: the chapter's). A record's replay sets its own.
    void set_seed_override(std::uint64_t seed) { seed_override_ = seed; }
    std::uint64_t seed() const;
    // The forge page's words: 0 Turkish first, 1 English (presentation: FeelLab::set_language).
    void set_language(int language) { language_ = language == 1 ? 1 : 0; }

    // ---- the lab's calls ----
    // A fresh start of the chapter's fight at the lab's restart, before her body is placed at `start` (her checkpoint
    // until she lights a lamp): the geometry put into the lab's collision (rows found again by their names when it holds
    // them already: indices stay), every region's world built, her vessel full, Lokum at his start, the forge closed.
    // The gear is kept (set_gear).
    void begin(const PlayChapter& chapter, st::Collision& collision, st::Vec2 start);
    // The lab's collision was replaced (F5, the shell's set_strip): the geometry is put back into it as it stands.
    void adopt_collision(st::Collision& collision);
    // Whether this step's keys hold the fight (a screen, or the forge's page open). Never while her light is out (her
    // wake must come).
    bool holds(const PlayKeys& keys) const;
    // A held step: the forge's page reads the keys; nothing else moves.
    void hold(PlayStepIo& io);
    // One step of the seam. frozen: a hit-stop step (st_feedback's feedback_begin_step said so).
    void step(PlayStepIo& io, bool frozen);
    // The feedback numbers for feedback_end_step this step (the fight's hit-stop budget while engaged).
    st::FeelFeedback feedback_numbers(const st::FeelFeedback& base) const;

    // ---- read (the view, the shell, tests) ----
    bool begun() const { return begun_; }
    const PlayChapter& chapter() const { return chapter_; }
    std::int32_t region_count() const { return static_cast<std::int32_t>(regions_.size()); }
    std::int32_t region() const { return region_; }                  // the region she is in
    const PlayRegion& region_def(std::int32_t i) const;
    const PlayRegionState& region_state(std::int32_t i) const;
    const st::CombatWorld& world() const;                            // her region's
    const st::LaleCombat& her() const { return her_; }
    const st::CombatMods& mods() const { return mods_; }
    const st::ShellStats& shell() const { return shell_; }
    const st::Gear& gear() const { return gear_; }
    const st::CombatOut& out() const { return out_; }               // the last world step's
    const st::LokumState& lokum() const { return lokum_; }
    const st::LokumWorld& lokum_world() const { return lokum_world_; }
    const std::vector<st::LokumButton>& echo_buttons() const { return echo_buttons_; }   // her echo's (Kyoto's gong)
    const st::LokumOut& lokum_out() const { return lokum_out_; }
    bool lokum_on() const { return lokum_on_; }
    const st::ForgePage& forge() const { return forge_; }
    bool forge_open() const { return forge_.open; }
    std::int32_t geometry_count() const { return static_cast<std::int32_t>(geometry_.size()); }
    const PlayGeometry& geometry(std::int32_t i) const { return geometry_[static_cast<std::size_t>(i)]; }
    std::int32_t geometry_index(std::string_view id) const;         // -1 none
    const st::DashView& dash() const { return dash_; }
    const PlayStepReport& report() const { return report_; }
    std::uint32_t world_steps() const { return world_steps_; }      // fight steps so far (the platforms' clock)
    float camera_x_lo(float strip_lo) const;                         // her region's clamp (the strip's without regions)
    float camera_x_hi(float strip_hi) const;
    PlayInteract interact_now(const st::BodyMotion& body, std::int32_t* subject) const;   // what E would do now
    bool chapter_end(const st::StrikeWorld& lamps) const;            // 16: the end lamp lit after the region's keeper
    std::int32_t forge_lamp() const { return forge_lamp_; }           // a lit lamp within reach (U opens the forge)
    // The region's Memory Bell gives its gifts when rung now (its guardian beaten, in this sitting or by the gear's
    // record; a region without an arena: at once).
    bool bell_ready(std::int32_t region) const;
    bool engaged() const { return engaged_; }
    std::int32_t held_dash_age() const { return held_dash_age_; }
    // presentation (the world view): the recent events and when the spark count last changed (world steps)
    const std::array<PlayFx, play_fx_max>& fx() const { return fx_; }
    std::uint32_t sparks_changed_at() const { return sparks_changed_at_; }
    std::uint32_t chapter_steps() const { return chapter_steps_; }   // steps since the chapter began (any step)
    // the help strip's memory (this sitting): how often she used each verb, and the chapter step it became learned
    // (play_verb_learn_uses reached; 0 not yet)
    std::int32_t verb_uses(PlayVerb v) const { return verb_uses_[static_cast<std::size_t>(v)]; }
    std::uint32_t verb_learned_at(PlayVerb v) const { return verb_learned_at_[static_cast<std::size_t>(v)]; }

    // The lab's digests (lab_digest: integers only; exact: the core's own digests).
    void fold_digest(std::uint64_t& h) const;
    std::uint64_t exact_digest() const;
    // One trace line per step (feel_tool --trace feel in a combat chapter).
    void append_trace(std::string& out) const;

private:
    void refresh_mods();
    void build_geometry(st::Collision& collision);
    void apply_geometry(st::Collision& collision);
    void move_platforms(st::Collision& collision);
    void place_her(PlayStepIo& io, st::Vec2 feet);
    void ring_bell(PlayStepIo& io, std::int32_t region);
    std::int32_t region_at(float x) const;

    // data
    st::CombatData data_;
    st::LokumTuning lokum_t_;
    st::GearTuning gear_t_;
    PlayChapter chapter_;
    std::uint64_t seed_override_ = 0;
    // state
    bool begun_ = false;
    std::vector<PlayRegion> region_defs_;
    std::vector<PlayRegionState> regions_;
    std::int32_t region_ = 0;
    st::LaleCombat her_;
    st::Gear gear_;
    st::CombatMods mods_;
    st::ShellStats shell_;
    st::CombatOut out_;
    bool lokum_on_ = false;
    st::LokumState lokum_;
    st::LokumWorld lokum_world_;
    std::vector<st::LokumButton> echo_buttons_;   // the chapter's echo buttons (pressed by her echo, never by his shell)
    st::LokumOut lokum_out_;
    st::ForgePage forge_;
    std::vector<PlayGeometry> geometry_;
    std::uint32_t world_steps_ = 0;
    st::DashView dash_;
    std::int32_t dash_dir_ = 1;
    std::int32_t held_dash_age_ = -1;     // a dash press held while the fight does not allow one (-1 none)
    bool down_before_ = false;            // the last step's held down (the forge's edge)
    bool carry_interact_ = false;         // E pressed in a hit-stop: acted on the next step
    bool carry_back_ = false;
    bool carry_forge_ = false;
    bool geometry_dirty_ = false;         // the gear changed outside a step (set_gear): doors and bridges by ability
    bool engaged_ = false;
    std::int32_t forge_lamp_ = -1;
    int language_ = 0;
    PlayStepReport report_;
    // presentation (no digest): the view's memory
    std::array<PlayFx, play_fx_max> fx_ = {};
    std::int32_t fx_next_ = 0;
    std::int32_t sparks_seen_ = 0;
    std::uint32_t sparks_changed_at_ = 0;
    std::uint32_t chapter_steps_ = 0;
    std::array<std::int32_t, play_verb_count> verb_uses_ = {};
    std::array<std::uint32_t, play_verb_count> verb_learned_at_ = {};
    std::int32_t walk_steps_ = 0;         // grounded steps with the stick or a key held (a Move use every 120)
    void remember_fx(PlayFxKind kind, st::Vec2 at, st::Vec2 dir, float size);
    void used(PlayVerb v);
};

// Folds one step's report into a frame's (the integration, engineer C: the shell runs one to four steps a frame and reads
// the frame's): flags or-ed; the last E, forge action, bell, charm and region it went to; the region the frame began in.
void play_report_merge(PlayStepReport& into, const PlayStepReport& step);

// Names (the log, traces).
std::string_view play_geometry_kind_name(PlayGeometryKind k);
std::string_view play_interact_name(PlayInteract i);
std::string_view play_path_name(PlayPath p);
// A platform's offset from its start along its path at the platforms' clock t (presentation and tests too).
st::Vec2 play_platform_offset(const PlayGeometryDef& d, std::uint32_t t);

}  // namespace stdemo
