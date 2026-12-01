// st_lokum.h - Lokum, an active partner (docs/design/REWORK_2026_12.md 9), for the lab's runtime and the chapters
// built on it: he follows 2 - 6 m behind at a tortoise's walk, hurries when she is far (up to 5 m/s), and when he is
// out of view and more than 16 m behind he is simply there at her next stop (never seen teleporting); his shell is a
// springboard (landing on it from above, falling faster than 2 m/s, bounces her as a 2.6 m jump; a pogo on it does the
// same); Q sends the shell: within 12 m he withdraws (0.2 s) and she sends the shell with her staff, sliding from where
// he is in her facing direction at 12.5 m/s up to 12 m or a wall, his candle trailing fire: it flips beetles, hits foes
// (damage and poise by the shell's level, +10 energy a hit: the fight applies them), lights a ground lamp it passes
// with his candle's hour, presses buttons; on a weight plate it stops and he stays, holding its door or bridge, until
// Q calls him back. He gathers sparks within 6 m when no foe is within 3 m of him. The golden shell: when a blow would
// put her light out, his shell flashes gold and the blow is stopped; then 25 s (by level) before it can again. He is
// never harmed: blows pass him by. REWORK 15.13: he is never a living target (A10.1 - A10.3 overridden for him: the loop
// never puts him in StrikeWorld::living, so no check-swing gathers the pole near him); his candle carries the chapter's
// lokum_hour (18:30 unless the chapter says); ground lamps (ports at 0.45 m) are what his shell lights.
//
// Owner: builder 4. Numbers: combat.json "lokum" (parse_lokum reads that section only); the shell's level numbers come
// from the forge (st_gear gear_shell -> ShellStats). It replaces the shell-side Lokum of SunturnProbeDemo.cpp
// (UpdateFeelLokum) once the integration pass wires it.
//
// The rules where the design is silent (builder 4's readings, PROGRESS "Builder 4"):
// - Following: he waits while she is within 6 m (follow_far) of him; beyond it he walks (1.1 m/s) until 2 m
//   (follow_near) from her; beyond hurry_from (9 m) he hurries (5 m/s) until he is within 6 m again. He keeps to his side
//   of her (he never walks round her), walks on the floor under his own feet (steps of step_up, walls stop him, off an
//   edge he falls) and turns to face her.
// - The catch-up: out of the camera's view (his shell at least view_margin beyond its edge) and more than 16 m from
//   her, he is Hidden (not drawn, no springboard, no gathering). At her next stop (grounded and slower than stop_speed
//   for stop_steps) he is placed behind her on her floor: just out of view if a clear floor leads from there to her (he
//   then hurries in: never seen appearing), else catch_up_offset behind her, else at her feet.
// - The shell slides along its floor (it follows steps and drops off edges, still sliding); a wall or its 12 m end its
//   slide. Its hit box is swept over each step. An unlit ground lamp it passes takes the candle's hour through the
//   meeting rule (a lamp that refuses the hour stays dark); a lit lamp keeps its hour (the shell lights, it never
//   overwrites) and his candle never takes another hour. A shell passing a weight plate stops on its middle. Q while he holds a plate calls him back at any distance; Q in the withdraw, the slide or while
//   he comes out does nothing; Q while he is hidden or farther than 12 m does nothing.
// - The golden shell works wherever he is (hidden too): it is his, not his presence.
//
// How the loop uses it (the order of st_combat.h "THE SEAM"):
//   init_lokum(lokum, feet, lokum_candle(tuning, chapter_hour))  at a chapter's start; place_lokum at a respawn / door
//   step_lokum(lokum, world, tuning, shell, in, out)           after step_strike, before step_combat (world steps)
//   hold_lokum(lokum, input)                                   on a hit-stop step instead (Q buffered)
//   io.allies = lokum_allies(lokum, tuning, shell, out)        what the fight reads this step
//   step_combat(...); lokum_after_combat(lokum, shell, combat_out)   the golden shell used, the shell's hits
//   if out.plates_changed: open / close the doors and bridges of world.plates[i].held (collision is the loop's)
//
// Contract: he never touches her body or the foes; he asks: the springboard bounce and the shell's hits go through
// CombatAllies (st_combat applies them), a ground lamp he lights is struck with st_strike's apply_meeting (his candle
// as the pole) and reported as a Kindle event appended to the step's strike events (so the fight saves the checkpoint,
// and the breath, which links only her contacts, ignores it). The plates he holds are read by the loop, which opens
// their doors and bridges (collision is the loop's). Deterministic (lokum_digest); no allocation in a step.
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
#include "st_combat.h"
#include "st_combat_types.h"
#include "st_foes.h"
#include "st_math.h"
#include "st_strike.h"
#include "st_strike_events.h"

namespace st {

// =============================================================================================
// Tuning (combat.json "lokum")
// =============================================================================================

struct LokumTuning {
    float scale = 0.8f;                     // 3.4: Lokum at 0.80 x
    FacingBox body = {-0.45f, 0.45f, 0.0f, 0.55f};    // [arch] his shell as a box from his feet (the springboard's top
                                                      // is its upper edge)
    // following
    float follow_near = 2.0f;               // he follows 2 - 6 m behind ...
    float follow_far = 6.0f;
    float walk_speed = 1.1f;                // ... at a tortoise's walk (MECHANIC 5's 1.1 m/s)
    float hurry_from = 9.0f;                // [arch] farther than this behind he hurries ...
    float hurry_speed = 5.0f;               // ... up to 5 m/s ("startlingly quick when he wants")
    float step_up = 0.2f;                   // [arch] he steps up and down this much (the body's 0.20 m; world number)
    float gravity = 30.0f;                  // [arch] m/s^2: he (or his shell) falls off an edge
    float lost_fall_speed = 60.0f;          // [arch] falling faster than this (2 s of falling: no floor below) he is lost:
                                            // hidden until her next stop
    float walk_stride = 0.36f;              // [arch] presentation: metres of one walk cycle (LokumView::walk)
    float catch_up_behind = 16.0f;          // out of view and more than 16 m behind: there at her next stop
    std::int32_t stop_steps = 30;           // [arch] "her next stop": grounded and slower than stop_speed this long
    float stop_speed = 0.5f;                // [arch]
    float catch_up_offset = 3.0f;           // [arch] where he is then when no clear floor leads in from out of view
    float view_margin = 1.0f;               // [arch] m beyond the camera's view edge his shell must be to count as out of view
    // the springboard
    float springboard_min_fall = 2.0f;      // landing on him from above falling faster than 2 m/s ...
    float springboard_apex = 2.6f;          // ... bounces her as a 2.6 m jump (her double jump and air dash return)
    // the sent shell (Q)
    float send_range = 12.0f;               // within 12 m
    std::int32_t withdraw_steps = 24;       // he withdraws 0.2 s
    float shell_speed = 12.5f;              // she sends it at 12.5 m/s ...
    float shell_range = 12.0f;              // ... up to 12 m or a wall
    FacingBox shell_box = {-0.40f, 0.40f, 0.0f, 0.50f};   // [arch] the sliding shell's hit box from its feet
    std::int32_t come_out_steps = 24;       // [arch] he comes out of the shell where it stopped
    float ground_lamp_height = 0.6f;        // REWORK 15.13: ground lamps (a new lamp kind of combat chapters) have their
                                            // port at 0.45 m; a port at most this above the shell's floor is one
    // his candle (REWORK 15.13): the chapter's lokum_hour, 18:30 (grandfather's evening) unless the chapter says
    std::int32_t candle_hour_min = 1110;
    // gathering
    float gather_radius = 6.0f;             // he gathers sparks within 6 m (the magnet: ShellStats::gather_radius 14)
    float gather_foe_clear = 3.0f;          // ... when no foe is within 3 m of him (a foe's position: a flyer's centre,
                                            // a beetle's feet, a keeper's feet)
    // the golden shell: its cooldown is ShellStats::shield_steps (25 / 22 / 19 / 16 s)
    std::int32_t golden_flash_steps = 30;   // [arch] presentation
};

LokumTuning lokum_defaults();
// Reads the "lokum" member of combat.json's whole text (every other member is ignored here): a missing key warns, an
// unknown key / wrong type / out-of-range value is an error and nothing is applied. "candle_hour" is "HH:MM".
bool parse_lokum(std::string_view combat_json_text, LokumTuning& out, CombatReport& report,
                 std::string_view file_name = "combat.json");
// Every field (by its combat.json name) where two tunings differ, "" when equal (tests: the defaults equal the file).
std::string lokum_tuning_diff(const LokumTuning& a, const LokumTuning& b);
// His candle: lit with the chapter's lokum_hour (minutes, 0 .. 1439), or the tuning's candle_hour when the chapter gives
// none (< 0). Kindled 0: the oldest flame in play, so it lights unlit lamps and never takes a younger lamp's hour.
PoleFlame lokum_candle(const LokumTuning& t, std::int32_t chapter_hour_min = -1);
// REWORK 15.13: a ground lamp (a new lamp kind of combat chapters): the lamp (its flame at the port) and one port point
// port_height above ground_y (0.45 m), sweepable, polished. Returns the lamp's index.
std::int32_t add_ground_lamp(StrikeWorld& w, std::string_view id, float x, float ground_y, const StrikeLamp& lamp,
                             float port_height = 0.45f);

// =============================================================================================
// His world: plates and buttons (the chapter's data; doors and bridges are the loop's collision)
// =============================================================================================

struct LokumPlate {
    std::string id;                         // "plate_1" (the door or bridge it holds is the loop's: by this id)
    Box2 box;                               // the plate's top area (the shell stops on it)
    bool held = false;                      // he sits on it now
};

struct LokumButton {
    std::string id;
    Box2 box;
    bool pressed = false;                   // pressed by a shell (stays pressed unless the loop clears it)
};

struct LokumWorld {
    std::vector<LokumPlate> plates;
    std::vector<LokumButton> buttons;
};

// =============================================================================================
// State and the step
// =============================================================================================

enum class LokumMode : std::uint8_t {
    Follow,       // walking behind her (a tortoise's walk)
    Hurry,        // far behind: quick
    Wait,         // she is near enough: he stands (presentation: he looks about)
    Withdraw,     // Q: into his shell (0.2 s)
    Slide,        // the shell sliding (12.5 m/s)
    Stopped,      // the shell stopped (a wall, its range): he comes out
    OnPlate,      // the shell stopped on a weight plate: he holds it until Q
    Hidden,       // out of view far behind: he will be there at her next stop
};

struct LokumState {
    LokumMode mode = LokumMode::Follow;
    std::int32_t mode_steps = 0;
    Vec2 feet;
    Vec2 vel;
    std::int32_t facing = 1;
    bool grounded = true;
    Vec2 prev_feet;                         // where he (or the shell) was last step: the shell's swept hit box
    float walked = 0.0f;                    // metres walked in the current walk cycle (presentation, 0 .. walk_stride)
    // the shell
    Vec2 shell_from;
    std::int32_t shell_dir = 1;
    float shell_travel = 0.0f;
    bool shell_blocked = false;             // a wall ended the slide's travel (it may still be falling to its floor)
    std::uint32_t slide = 0;                // slides so far (the slide's id for the fight's once-per-slide)
    std::int32_t shell_hits = 0;            // hits of the current slide (presentation, records)
    std::int32_t plate = -1;                // the plate he holds (LokumWorld::plates index)
    std::int32_t cooldown_left = 0;         // until Q can send the shell again (ShellStats::cooldown_steps)
    std::int32_t golden_left = 0;           // until the golden shell is ready again (ShellStats::shield_steps)
    std::int32_t golden_flash = 0;          // presentation
    bool golden_pending = false;            // the golden shell stopped a blow: told (GoldenUsed) on the next step
    bool send_pending = false;              // Q pressed during a hit-stop (acted on the next step)
    // his candle (the hour a ground lamp takes from his shell)
    PoleFlame candle;
    // the catch-up
    std::int32_t her_still_steps = 0;
    // springboard memory: her feet above his top last step (a landing from above)
    bool her_above = false;
    std::uint32_t step = 0;
};

struct LokumInput {
    bool send_pressed = false;              // Q (pad LT): send the shell / call him back
};

// What one Lokum step reads (the loop fills it after step_strike).
struct LokumStepIn {
    const BodyMotion* body = nullptr;       // her body (read); required
    const BodyTuning* body_tuning = nullptr;  // required (her box: the springboard)
    TerrainView terrain;
    const CombatWorld* combat = nullptr;    // read: foes near him (gathering); may be null (no fight)
    StrikeWorld* lamps = nullptr;           // the ground lamps his shell lights (apply_meeting with his candle)
    StrikeEvents* strike_events = nullptr;  // a lamp he lit: a Kindle (target Port) is appended
    float view_x0 = -1.0e9f;                // the camera's view at the play plane this step (catch-up: out of view)
    float view_x1 = 1.0e9f;
    LokumInput input;
};

enum class LokumEventKind : std::uint8_t {
    Withdrew,       // Q: into the shell
    Sent,           // she sent it (her staff's push: presentation)
    ShellStopped,   // a wall or its range
    PlateHeld,      // subject: plate
    PlateLeft,      // subject: plate (Q called him back)
    ButtonPressed,  // subject: button
    LampLit,        // subject: lamp; value: hour in minutes
    Springboard,    // she bounced off his shell
    CaughtUp,       // he was placed behind her out of view
    Returned,       // out of the shell, following again
    GoldenReady,    // the golden shell can stop a blow again
    GoldenUsed,     // it stopped one
    Count
};

struct LokumEvent {
    LokumEventKind kind = LokumEventKind::Withdrew;
    std::uint32_t step = 0;
    Vec2 at;
    std::int32_t subject = -1;
    std::int32_t value = 0;
};

constexpr std::int32_t lokum_max_events = 8;

struct LokumOut {
    std::array<LokumEvent, lokum_max_events> events = {};
    std::int32_t event_count = 0;
    std::int32_t events_dropped = 0;
    bool springboard = false;               // she landed on him from above this step (CombatAllies::springboard_bounce)
    std::int32_t lamp_lit = -1;             // a ground lamp his shell lit this step
    bool plates_changed = false;            // a plate was taken or left: the loop updates doors and bridges
    bool gather = false;                    // he gathers sparks this step (no foe within gather_foe_clear of him)
    void clear() {
        event_count = 0;
        events_dropped = 0;
        springboard = false;
        lamp_lit = -1;
        plates_changed = false;
        gather = false;
    }
    void push(const LokumEvent& e) {
        if (event_count < lokum_max_events) {
            events[static_cast<std::size_t>(event_count)] = e;
            ++event_count;
        } else {
            ++events_dropped;
        }
    }
};

void init_lokum(LokumState& s, Vec2 feet, const PoleFlame& candle);
// One world step (not a hit-stop step).
void step_lokum(LokumState& s, LokumWorld& world, const LokumTuning& t, const ShellStats& shell, const LokumStepIn& in,
                LokumOut& out);
// A hit-stop step: a Q press is kept for the next step; nothing moves.
void hold_lokum(LokumState& s, const LokumInput& in);
// What the fight reads this step (after step_lokum).
CombatAllies lokum_allies(const LokumState& s, const LokumTuning& t, const ShellStats& shell, const LokumOut& out);
// After step_combat: the golden shell used starts its cooldown; the shell's hits (presentation, records).
void lokum_after_combat(LokumState& s, const ShellStats& shell, const CombatOut& out);
// Puts him at `feet` now (a respawn, a dungeon's door, a chapter start): following, the shell home, plates left (the
// loop updates the doors). The cooldowns run on.
void place_lokum(LokumState& s, LokumWorld& world, Vec2 feet);
// His shell's top box in the scene (the springboard, the pogo target).
Box2 lokum_shell_top(const LokumState& s, const LokumTuning& t);
bool lokum_holding_plate(const LokumState& s, const LokumWorld& world, std::string_view plate_id);
// Whether his shell is out of the camera's view [view_x0, view_x1] by at least view_margin.
bool lokum_out_of_view(const LokumState& s, const LokumTuning& t, float view_x0, float view_x1);

// =============================================================================================
// What the shell draws, traces, digests
// =============================================================================================

struct LokumView {
    LokumMode mode = LokumMode::Follow;
    Vec2 feet;                              // his feet (or the shell's while it slides)
    std::int32_t facing = 1;
    float withdraw = 0.0f;                  // 0 out .. 1 inside the shell
    float walk = 0.0f;                      // the walk cycle's phase 0 .. 1
    bool candle_lit = false;
    std::int32_t candle_hour = -1;
    bool trail = false;                     // his candle trailing fire (the slide)
    float golden = 0.0f;                    // 0 .. 1 the golden flash
    bool golden_ready = false;
    bool visible = true;                    // false while Hidden
};

void lokum_view(const LokumState& s, const LokumTuning& t, LokumView& out);
std::string_view lokum_mode_name(LokumMode m);
std::string_view lokum_event_name(LokumEventKind k);
// One line per step: <mode> <feet bits> <shell travel bits> <plate> <cooldown> <golden> [<event>:<subject> ...]
void append_lokum_trace(std::string& out, const LokumState& s, const LokumOut& o);
std::uint64_t lokum_digest(const LokumState& s);

}  // namespace st
