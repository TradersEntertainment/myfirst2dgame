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
// How the loop uses it (the order of st_combat.h "THE SEAM"):
//   init_lokum(lokum, feet, candle)                            at a chapter's start, a respawn, a dungeon's door
//   step_lokum(lokum, world, tuning, shell, in, out)           after step_strike, before step_combat (world steps)
//   hold_lokum(lokum, input)                                   on a hit-stop step instead (Q buffered)
//   io.allies = lokum_allies(lokum, tuning, shell, out)        what the fight reads this step
//   step_combat(...); lokum_after_combat(lokum, shell, combat_out)   the golden shell used, the shell's hits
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
    float catch_up_behind = 16.0f;          // out of view and more than 16 m behind: there at her next stop
    std::int32_t stop_steps = 30;           // [arch] "her next stop": grounded and slower than stop_speed this long
    float stop_speed = 0.5f;                // [arch]
    float catch_up_offset = 3.0f;           // [arch] where he is then: this far behind her, out of view if it can be
    float view_margin = 1.0f;               // [arch] m inside the camera's view edge that still counts as out of view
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
    float gather_foe_clear = 3.0f;          // ... when no foe is within 3 m of him
    // the golden shell: its cooldown is ShellStats::shield_steps (25 / 22 / 19 / 16 s)
    std::int32_t golden_flash_steps = 30;   // [arch] presentation
};

LokumTuning lokum_defaults();
// Reads the "lokum" member of combat.json's whole text (every other member is ignored here): a missing key warns, an
// unknown key / wrong type / out-of-range value is an error and nothing is applied.
bool parse_lokum(std::string_view combat_json_text, LokumTuning& out, CombatReport& report,
                 std::string_view file_name = "combat.json");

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
    // the shell
    Vec2 shell_from;
    std::int32_t shell_dir = 1;
    float shell_travel = 0.0f;
    std::uint32_t slide = 0;                // slides so far (the slide's id for the fight's once-per-slide)
    std::int32_t plate = -1;                // the plate he holds (LokumWorld::plates index)
    std::int32_t cooldown_left = 0;         // until Q can send the shell again (ShellStats::cooldown_steps)
    std::int32_t golden_left = 0;           // until the golden shell is ready again (ShellStats::shield_steps)
    std::int32_t golden_flash = 0;          // presentation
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
    const BodyMotion* body = nullptr;       // her body (read)
    const BodyTuning* body_tuning = nullptr;
    TerrainView terrain;
    const CombatWorld* combat = nullptr;    // read: foes near him (gathering), sparks (where to walk)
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
    void clear() {
        event_count = 0;
        events_dropped = 0;
        springboard = false;
        lamp_lit = -1;
        plates_changed = false;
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
// Puts him at `feet` now (a respawn, a dungeon's door, a chapter start): following, the shell home, plates left.
void place_lokum(LokumState& s, LokumWorld& world, Vec2 feet);
// His shell's top box in the scene (the springboard, the pogo target).
Box2 lokum_shell_top(const LokumState& s, const LokumTuning& t);
bool lokum_holding_plate(const LokumState& s, const LokumWorld& world, std::string_view plate_id);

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
