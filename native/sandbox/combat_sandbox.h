// combat_sandbox.h - a deterministic fight sandbox: the REAL body (Core/st_body), the real strike (st_strike), breath
// (st_breath) and hit-stop clock (st_feedback) coupled with a CombatWorld (st_combat), Lokum (st_lokum) and the gear's
// mods (st_gear) on a flat arena with walls, stepped at 120 Hz in exactly the order of the seam
// (Core/st_combat.h "THE SEAM"; docs/handoff/reports/gameplay__architecture.md section 4). Builders, reviewers and tests
// play fights with real movement through it; the integration pass copies its step order into the feel lab.
//
// Owner: builder 1 (the architecture pass wrote it). Native only (never compiled inside Unreal): namespace stsandbox.
//
// Scripts (one command per line, '#' starts a comment; numbers with '.' decimals):
//   seed <n>                          the world's Rng seed (default 1)
//   arena <x0> <x1>                   flat floor y = 0 from x0 to x1, walls 10 m high at both ends (default 0 40)
//   ledge <x0> <x1> <y>               a one-way ledge
//   block <x0> <x1> <y0> <y1>         a solid block (its outline)
//   start <x>                         her feet (on the floor)
//   lamp <x> [lit <HH:MM>]            a lamp post (st::add_lamp_post) on the floor, unlit unless `lit`
//   bollard <x>
//   pole lit <HH:MM> | pole capped    her pole's flame
//   foe <moth|beetle|crow> <x> <y> [elder] [hour <HH:MM>] [pair <n>] [fragment] [health <h>]
//   crate <x> | niche <x> | cracked <x>   breakables (bottom centre on the floor)
//   hazard <x0> <x1> <h>              spikes on the floor
//   bulb <x> <y>                      a hanging pogo bulb
//   keeper <id> <x0> <x1> <home_x>    the arena (gates at x0 and x1, entered past x0 + 1 m) and its keeper / guardian
//   lokum <x> [candle <HH:MM>|candle off]  Lokum on the floor; his candle lit with combat.json's candle_hour (18:30,
//                                     REWORK 15.13) unless given (builder 4: it was unlit by default before)
//   plate <id> <x0> <x1>              a weight plate on the floor (Lokum's)
//   door <plate_id> <x> <h>           a wall at x from the floor to h, open while Lokum holds that plate (REWORK 15.25:
//                                     collapsed to zero length, never erased)
//   bridge <plate_id> <x0> <x1> <y>   a floor from x0 to x1 at y, there only while Lokum holds that plate
//   button <id> <x0> <x1>             a button on the floor (his sliding shell presses it)
//   groundlamp <x> [lit <HH:MM>] [takes <HH:MM> <HH:MM>]   a ground lamp (port at 0.45 m, REWORK 15.13)
//   view <half_width>                 the camera's half width about her (default 11 m: Lokum's catch-up)
//   gear staff <1-5> vessel <1-4> shell <1-4>
//   charm <key> [<key> ...]           owned and worn (st_combat_types.h charm keys)
//   ability <key> [<key> ...]         owned (ember_dash, sun_slam, echo_cut, slow_parry, seal)
//   energy <n> | flames <n>           her sun energy / flames now
//   run <steps> <keys>                hold these keys for <steps> steps. keys: '-' none, or letters:
//                                       l r   move left / right          U   up (W) held
//                                       D     down (S) held              J   jump pressed on the first step, held after
//                                       j     jump held only             X   strike pressed on the first step
//                                       S     dash pressed (first step;  F   focus held
//                                             a stand-in until st_body has its dash, see SandboxDash)
//                                       R     wave pressed (first step)  Q   Lokum's Q pressed (first step)
//                                       C     cap pressed (first step), held after
//   the gear at any time (builder 3; st_gear: the wallet, purchases and charms change the mods at once):
//   wallet <sparks> <cores> <fragments>   set the wallet
//   loot <sparks> <cores> <fragments>     gear_add_loot (three fragments make a core)
//   buy <staff|vessel|shell|charm key>    a purchase (refused purchases leave the reason in `refusal`)
//   find <charm key> | wear <charm key> | takeoff <charm key>
//   forge <townsperson|lamp|book> [en]    open the forge's page (Turkish first unless en)
//   forgekey <up|down|confirm|close>      one key on the page (the result in `forge_action`)
//   mark <name>                       prints "mark <name> <digest>"
//   expect <what> <op> <value>        op: == != < <= > >=. what: flames energy sparks cores x y vx vy act move foes_alive
//                                     foe_health:<i> foe_mode:<i> keeper_health keeper_poise keeper_stage lokum_x lokum_mode
//                                     lamp_lit:<i> max_flames staff_damage strike_speed invulnerable frozen
//                                     foe_x:<i> foe_y:<i> foe_armour:<i> projectiles sparks_live combo checkpoint
//                                     pole_lit pole_hour dashing slow air_jumps
//                                     builder 3 and 4: fragments level:<staff|vessel|shell> owned:<charm> worn:<charm>
//                                     refusal forge_open forge_selected forge_action reach_add focus_steps parry_window
//                                     spark_mult poise_mult dash_cooldown lokum_y lokum_visible lokum_cooldown
//                                     lokum_golden plate_held:<i> button:<i> door_open:<i> lamp_hour:<i> lokum_sparks
//                                     (act / move / modes / stages compare their names with == or !=; numbers as numbers)
// Setup commands come first; the first `run` builds the world (combat_build) and later setup lines are refused.
//
// Output (run_sandbox_script): "trace" lines when asked, "mark" lines, "expect" results, then "digest <16 hex>".
#pragma once

#include <array>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "st_body.h"
#include "st_breath.h"
#include "st_combat.h"
#include "st_feedback.h"
#include "st_feel.h"
#include "st_gear.h"
#include "st_lokum.h"
#include "st_strike.h"

namespace stsandbox {

// One step's keys (the script's letters; tests set them directly).
struct SandboxKeys {
    float move = 0.0f;
    bool up = false;
    bool down = false;
    bool jump_pressed = false;
    bool jump_held = false;
    bool strike_pressed = false;
    bool dash_pressed = false;
    bool focus_held = false;
    bool wave_pressed = false;
    bool lokum_pressed = false;
    bool cap_pressed = false;
    bool cap_held = false;
};

// The dash's stand-in. REWORK 15.6 puts the dash in st_body (the movement pass); until st_body has its dash phase the
// sandbox drives her body itself with the design's numbers (5.4) and hands the fight the DashView the body will, so the
// fight's dash rules (allowed only in a recovery, the sweep put away, Kor Pelerini's singe, Kor Atilmasi's burn and
// invulnerability, the cooldown x CombatMods::dash_cooldown_mult) are played end to end. Native only, not core data.
struct SandboxDash {
    std::int32_t steps = 15;            // 15 steps ...
    float speed = 18.0f;                // ... at 18 m/s (2.25 m), no gravity, ending at run speed
    std::int32_t cooldown_steps = 50;   // from its start (Kor Pelerini x0.7)
    std::int32_t max_air = 1;           // one in the air until she lands or bounces
};

struct SandboxOptions {
    bool trace = false;            // one line per step into the result's text
    std::string data_dir;          // "" = the compiled defaults; else feel.json, combat.json, gear.json read from here
};

// The sandbox itself: set up, then step. Every object is the real core's.
class CombatSandbox {
public:
    CombatSandbox();
    // Data from files (feel.json, combat.json, gear.json in dir); false and `why` when one cannot be read or parsed
    // (the compiled defaults stay for it). Call before setup.
    bool load_data(const std::string& dir, std::string& why);

    // ---- setup (before the first step) ----
    void set_seed(std::uint64_t seed) { seed_ = seed; }
    void set_arena(float x0, float x1);
    void add_ledge(float x0, float x1, float y);
    void add_block(float x0, float x1, float y0, float y1);
    void set_start(float x) { start_x_ = x; }
    std::int32_t add_lamp(float x, bool lit, std::int32_t hour_min);
    void add_bollard(float x);
    void set_pole(bool lit, std::int32_t hour_min);
    void add_foe(const st::FoeSpawn& s) { layout_.foes.push_back(s); }
    void add_breakable(const st::BreakableSpawn& s) { layout_.breakables.push_back(s); }
    void add_hazard(const st::HazardSpawn& s) { layout_.hazards.push_back(s); }
    void add_bulb(const st::BulbSpawn& s) { layout_.bulbs.push_back(s); }
    bool set_keeper(std::string_view id, float x0, float x1, float home_x);
    // Lokum with his candle: candle_hour < 0 and lit = the tuning's candle_hour (REWORK 15.13); not lit = unlit.
    void add_lokum(float x, bool candle_lit, std::int32_t candle_hour);
    void add_plate(std::string_view id, float x0, float x1);
    // builder 4: what a plate holds (REWORK 15.25: an id -> segment table; a segment is collapsed, never erased), buttons,
    // ground lamps (REWORK 15.13) and the camera's half width (Lokum's catch-up)
    bool add_door(std::string_view plate_id, float x, float height);
    bool add_bridge(std::string_view plate_id, float x0, float x1, float y);
    void add_button(std::string_view id, float x0, float x1);
    std::int32_t add_ground_lamp(float x, bool lit, std::int32_t hour_min, std::int32_t takes_from = -1, std::int32_t takes_to = -1);
    void set_view_half(float half) { view_half_ = half; }
    void set_gear_levels(std::int32_t staff, std::int32_t vessel, std::int32_t shell);
    bool wear_charm(std::string_view key);
    bool grant_ability(std::string_view key);
    void set_energy(float e);
    void set_flames(std::int32_t f);

    // ---- the gear, at any time (builder 3): every change refreshes the mods and Lokum's shell at once ----
    void set_wallet(std::int32_t sparks, std::int32_t cores, std::int32_t fragments);
    void add_loot(std::int32_t sparks, std::int32_t cores, std::int32_t fragments);
    // a purchase by key ("staff", "vessel", "shell" or a charm's key); the reason is kept (last_refusal)
    bool buy(std::string_view key);
    bool find_charm(std::string_view key);
    bool wear_owned(std::string_view key);   // st_gear's wear: refused unless owned, three slots
    bool take_off_charm(std::string_view key);
    void open_forge(st::ForgePlace place, st::ForgeLanguage language);
    st::ForgeAction press_forge(st::ForgeKey key);
    const st::ForgePage& forge() const { return forge_; }
    st::ForgeAction last_forge_action() const { return forge_action_; }
    st::GearRefusal last_refusal() const { return refusal_; }
    const st::GearTuning& gear_tuning() const { return gear_t_; }
    st::Gear& gear_mut() { return gear_; }

    // Builds the world (combat_build, place_body, init_lale_combat ...). Called by the first step if not before.
    void begin();
    bool begun() const { return begun_; }

    // ---- stepping ----
    void step(const SandboxKeys& k);
    // One readable line about the last step (the script's trace).
    void append_trace_line(std::string& out) const;
    // FNV-1a 64 of everything: body, strike, breath, feedback, combat (her + world), Lokum, gear.
    std::uint64_t digest() const;

    // ---- read (tests) ----
    std::uint32_t steps() const { return steps_; }
    const st::BodyMotion& body() const { return body_; }
    const st::BodyTuning& tuning() const { return bt_; }
    const st::StrikeState& strike() const { return strike_; }
    const st::StrikeWorld& strike_world() const { return sw_; }
    const st::CombatWorld& world() const { return world_; }
    const st::LaleCombat& her() const { return her_; }
    const st::CombatData& data() const { return data_; }
    const st::CombatMods& mods() const { return mods_; }
    const st::CombatOut& last_out() const { return out_; }
    const st::Gear& gear() const { return gear_; }
    const st::LokumState& lokum() const { return lokum_; }
    const st::LokumWorld& lokum_world() const { return lokum_world_; }
    const st::LokumOut& lokum_out() const { return lokum_out_; }
    const st::LokumTuning& lokum_tuning() const { return lokum_t_; }
    const st::ShellStats& shell() const { return shell_; }
    // a door (or a bridge) is open: its segment collapsed (door) or there (bridge); -1 when no such door
    std::int32_t door_open(std::int32_t i) const;
    std::int32_t lokum_sparks() const { return lokum_sparks_; }   // sparks Lokum gathered so far
    float view_half() const { return view_half_; }
    bool lokum_on() const { return lokum_on_; }
    bool last_frozen() const { return frozen_; }
    // the hit-stop clock (the balance pass's play check reads freeze_left: frozen steps still to come)
    const st::FeedbackState& feedback() const { return fb_; }
    const st::Collision& collision() const { return col_; }
    bool dashing() const { return dash_left_ > 0; }
    std::int32_t dash_left() const { return dash_left_; }   // the stand-in dash's steps still to come
    std::int32_t dash_dir() const { return dash_dir_; }
    std::int32_t dash_cooldown_left() const { return dash_cooldown_left_; }
    const st::DashView& last_dash() const { return dash_view_; }
    // tests: write her state or the world before or between steps (a scenario's set-up)
    st::LaleCombat& her_mut() { return her_; }
    st::CombatWorld& world_mut() { return world_; }
    st::BodyMotion& body_mut() { return body_; }
    st::StrikeState& strike_mut() { return strike_; }
    st::StrikeWorld& strike_world_mut() { return sw_; }
    void set_mods(const st::CombatMods& m) { mods_ = m; mods_fixed_ = true; }
    // tests: the data (before the first step), and Lokum's part of the fight forced on every step (the golden shell,
    // the sent shell, the springboard, gathering) while st_lokum's own step is unfinished or not under test
    st::CombatData& data_mut() { return data_; }
    void force_allies(const st::CombatAllies& a) { allies_forced_ = true; allies_ = a; }
    void clear_allies() { allies_forced_ = false; }
    st::LokumState& lokum_mut() { return lokum_; }
    st::LokumTuning& lokum_tuning_mut() { return lokum_t_; }

private:
    void rebuild_collision();
    void refresh_mods();
    void apply_plates();   // the doors and bridges of the plates Lokum holds (collision segments collapsed or set)

    // a plate's door or bridge (REWORK 15.25): segment `seg` of col_ is `open_seg` while the plate is held, else `shut_seg`
    struct PlateGate {
        std::string plate;
        bool bridge = false;             // a bridge is there while held; a door is open (collapsed) while held
        st::CollisionSegment shape;      // the segment when it is there
        std::int32_t seg = -1;           // its index in col_ (stable: collapsed, never erased)
    };

    // data
    st::Feel feel_;
    st::BodyTuning bt_;
    st::CombatData data_;
    st::GearTuning gear_t_;
    st::LokumTuning lokum_t_;
    // setup
    std::uint64_t seed_ = 1;
    float arena_x0_ = 0.0f;
    float arena_x1_ = 40.0f;
    float start_x_ = 4.0f;
    std::vector<st::CollisionSegment> extra_;
    st::CombatLayout layout_;
    bool begun_ = false;
    // the loop's objects
    st::Collision base_col_;
    st::Collision col_;
    st::BodyMotion body_;
    st::StrikeWorld sw_;
    st::StrikeState strike_;
    st::PoleFlame pole_;
    st::BreathState breath_;
    st::FeedbackState fb_;
    st::FeedbackOptions fb_options_;
    st::CombatWorld world_;
    st::LaleCombat her_;
    st::CombatMods mods_;
    st::CombatOut out_;
    st::Gear gear_;
    bool lokum_on_ = false;
    float lokum_x_ = 0.0f;
    st::PoleFlame candle_;
    st::LokumState lokum_;
    st::LokumWorld lokum_world_;
    st::ShellStats shell_;
    st::LokumOut lokum_out_;
    float pending_energy_ = -1.0f;
    std::int32_t pending_flames_ = -1;
    bool engaged_ = false;
    bool frozen_ = false;
    std::uint32_t steps_ = 0;
    std::array<st::GateView, 2> gates_ = {};
    // the dash's stand-in (SandboxDash)
    SandboxDash dash_t_;
    std::int32_t dash_left_ = 0;
    std::int32_t dash_dir_ = 1;
    std::int32_t dash_cooldown_left_ = 0;
    std::int32_t air_dashes_ = 0;
    st::DashView dash_view_;
    bool mods_fixed_ = false;
    bool allies_forced_ = false;
    st::CombatAllies allies_;
    // builder 3 and 4
    std::vector<PlateGate> plate_gates_;
    float view_half_ = 11.0f;            // the sandbox's "camera": 22 m wide about her
    bool candle_default_ = false;        // add_lokum asked for the tuning's candle hour (resolved at begin, after data)
    std::int32_t lokum_sparks_ = 0;
    st::ForgePage forge_;
    st::ForgeAction forge_action_ = st::ForgeAction::None;
    st::GearRefusal refusal_ = st::GearRefusal::None;
};

struct SandboxResult {
    bool ok = true;                // the script parsed and every expect held
    std::string error;             // the first problem ("line 12: ...")
    std::string text;              // trace, mark and expect lines, then "digest <hex>"
    std::uint64_t digest = 0;
    std::uint32_t steps = 0;
    std::int32_t expects = 0;
    std::int32_t expects_failed = 0;
};

// Runs a whole script (format above). Deterministic: the same script and options give the same text and digest.
bool run_sandbox_script(std::string_view script, const SandboxOptions& options, SandboxResult& out);

// The 16 lowercase hex digits of a digest.
std::string digest_hex(std::uint64_t d);

}  // namespace stsandbox
