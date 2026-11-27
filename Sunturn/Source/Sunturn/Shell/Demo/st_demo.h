// st_demo.h - "Saat Bahcesi", the white light maquette: a small, self-contained test rig for the
// mechanic of docs/design/MECHANIC.md (a subset of the rules, implemented exactly; rule numbers are
// cited as R<n>.<m>). Brief: docs/handoff/briefs/demo1_hour_garden.md.
//
// Portable C++17/20 (TECH_SPEC 4.1): standard library and three core foundations only, no Unreal
// headers, no exceptions / RTTI / locale functions, no macros. The Unreal shell (Shell/SunturnProbe*)
// feeds an Input, calls Game::update and draws the plain Frame; native/demo/ tests it here.
//
// This is NOT the core and decides nothing about the core's design (DIRECTOR_NOTES 2.1): it is
// thrown away when the wired core can play the same garden.
//
// Scene space S (TECH_SPEC 3): metres, +X right, +Y up, +Z into the screen. Colours in the Frame are
// LINEAR RGB (the configuration is written as sRGB hex and converted once).
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "Core/st_json.h"  // lint-allow(header): the demo lives in Shell/Demo and may use these three core foundations (brief)
#include "Core/st_math.h"  // lint-allow(header): see above

namespace stdemo {

using st::Color;
using st::Vec3;

// ------------------------------------------------------------------------------------------------
// Sizes (fixed: nothing is allocated while the game runs)
// ------------------------------------------------------------------------------------------------
constexpr std::int32_t cottage_count = 4;
constexpr std::int32_t kinds_per_cottage = 8;
constexpr std::int32_t thing_count = cottage_count * kinds_per_cottage;  // 32 things of the place
constexpr std::int32_t flame_count = 7;
constexpr std::int32_t lamp_count = 5;      // four door lamps and one post lamp (the foil)
constexpr std::int32_t max_states = 4;
constexpr std::int32_t max_motes = 256;
constexpr std::int32_t max_events = 32;     // per update() call
constexpr std::int32_t band_count = 7;
constexpr std::int32_t guide_count = 4;
constexpr float step_s = 1.0f / 120.0f;     // the fixed sub-step
// A burning Lokum whose hour is within this of the sky's (half a minute: the same clock minute)
// would gain nothing from a fresh flame, so E offers no kindling there (R1.4, round 6).
constexpr float same_hour_h = 0.5f / 60.0f;

// ------------------------------------------------------------------------------------------------
// Things of the place (CORE_DELTA 6.1 kit), one of each kind per cottage. Thing index =
// cottage * kinds_per_cottage + kind.
// ------------------------------------------------------------------------------------------------
enum class ThingKind : std::uint8_t {
    Window,          // 0 dark, 1 lit
    MorningGlory,    // window box of sabah sefasi: 0 closed, 1 open
    EveningFlower,   // aksam sefasi clump by the step: 0 closed, 1 open
    Cat,             // 0 curled, 1 at the door, 2 stretched out, 3 at her bowl (an actor: R6.5 dwell)
    Frost,           // 0 none, 1 frost on the ground
    Laundry,         // 0 taken in, 1 hanging out
    Smoke,           // chimney smoke: 0 none, 1 smoke
    Sign             // house sign: 0 moon, 1 sun
};

std::string_view kind_name(ThingKind k);
std::int32_t kind_state_count(ThingKind k);
std::string_view state_name(ThingKind k, std::int32_t state);

// ------------------------------------------------------------------------------------------------
// Flames (R1). Index order is the authored order used for exact ties (R5.2).
// ------------------------------------------------------------------------------------------------
enum class FlameId : std::uint8_t { Lokum, Taper, Lamp1, Lamp2, Lamp3, Lamp4, PostLamp };
std::string_view flame_name(std::int32_t flame);
constexpr std::int32_t lamp_flame(std::int32_t lamp) { return 2 + lamp; }  // lamp 0..4 -> flame index
constexpr bool is_lamp(std::int32_t flame) { return flame >= 2 && flame < 2 + lamp_count; }

// ------------------------------------------------------------------------------------------------
// Configuration: every number of the garden. Defaults are compiled in; Shell/probe_demo.json
// ("garden" object) may override any of them (read_config).
// ------------------------------------------------------------------------------------------------
struct HourRange {
    float from = 0.0f;   // half-open [from, to) on the 24 h circle; from > to crosses midnight
    float to = 0.0f;
};

struct Config {
    // ---- layout ----
    std::array<float, cottage_count> cottage_x = {{3.0f, 9.0f, 15.0f, 21.0f}};
    float front_z = 3.0f;                  // cottage fronts
    float path_x0 = -2.0f;                 // the walkable path along X
    float path_x1 = 26.0f;
    // Anchor of each kind (R3.4), x relative to the cottage x; y, z absolute.
    std::array<Vec3, kinds_per_cottage> anchor = {{
        {0.55f, 1.45f, 3.0f},    // window (centre of the pane)
        {0.55f, 0.95f, 2.85f},   // window box
        {-1.6f, 0.2f, 2.6f},     // evening flowers by the step
        {0.2f, 0.2f, 2.3f},      // the cat's home spot (R3.4: actors are tested at their home spot)
        {0.0f, 0.0f, 2.1f},      // frost patch
        {1.8f, 1.3f, 2.2f},      // laundry line at X + 1.8
        {1.0f, 0.8f, 3.4f},      // the stove (hour_anchor of the chimney smoke)
        {-0.9f, 1.0f, 2.9f}}};   // the house sign over the door (anchored at the door)

    // ---- hours of the things (CORE_DELTA 6.1 table) ----
    std::array<HourRange, 2> window_lit = {{{5.0f, 6.75f}, {18.5f, 23.0f}}};
    HourRange glory_open = {5.75f, 11.5f};
    HourRange evening_open = {16.5f, 2.0f};
    HourRange cat_curled = {22.0f, 5.0f};
    HourRange cat_door = {5.0f, 8.5f};
    HourRange cat_stretched = {11.0f, 15.5f};
    HourRange cat_bowl = {18.0f, 20.5f};
    HourRange frost = {3.0f, 6.75f};
    HourRange laundry_out = {8.5f, 17.5f};
    std::array<HourRange, 2> smoke = {{{5.25f, 8.0f}, {18.0f, 20.5f}}};
    HourRange sign_sun = {6.0f, 18.5f};

    // ---- lamps (R3.1 "authored") ----
    Vec3 lamp_offset = {-0.3f, 2.0f, 2.4f};   // door lamp flame point, x relative to the cottage
    float lamp_reach = 2.8f;
    float lamp_grow_s = 0.8f;                  // a lamp's pool grows from the flame (MECHANIC 2.2)
    Vec3 post_lamp = {-1.0f, 2.2f, 1.0f};      // the plain scenery lamp of the foil frame
    float post_reach = 2.8f;
    std::int32_t tin_cottage = 1;              // the tin of tapers hangs on cottage 2
    Vec3 tin_offset = {-1.6f, 1.1f, 2.9f};

    // ---- Lokum (R3.1, R3.2, MECHANIC 5) ----
    float lokum_z = 0.8f;                      // he walks a little behind Lale's line
    float lokum_speed = 0.6f;                  // tortoise pace
    float follow_gap = 1.1f;                   // stays this far behind Lale
    float walk_reach = 1.2f;
    float settled_reach = 3.0f;
    float walk_y = 0.45f;                      // flame point: root + 0.45 m up (walking)
    float settled_y = 0.55f;                   // root + 0.55 m up (settled)
    float bloom_s = 0.8f;                      // settling grows the reach (out_back)
    float shrink_s = 0.5f;                     // getting up shrinks it
    float kindle_range = 2.0f;

    // ---- Lale and the taper ----
    float lale_walk = 2.4f;
    float lale_hurry = 4.6f;
    float lale_accel = 12.0f;
    float hand_forward = 0.25f;                // taper flame point: root + 0.25 facing + 1.0 up
    float hand_up = 1.0f;
    float taper_reach = 0.8f;
    float interact_dx = 0.9f;                  // the tin and the lamps are in focus within this |dx|

    // ---- the rule constants (CORE_DELTA 1.1) ----
    float quiet_h = 0.25f;
    float exit_margin = 0.3f;
    float switch_margin = 0.25f;
    float actor_dwell_s = 0.5f;
    float smooth_s = 0.6f;
    float hold_s = 0.6f;                       // R10: tap and hold told apart on release
    float kindle_beat_s = 1.4f;                // MECHANIC 2.2
    float kindle_strike_s = 1.1f;
    float flame_bloom_s = 0.6f;                // the giving flame blooms first
    float taker_delay_s = 0.3f;

    // ---- the sky ----
    float turn_rate_h = 2.0f;                  // hours per second while turning
    float notch_h = 0.25f;                     // one wheel notch
    float start_hour = 18.75f;
    float lale_start_x = 6.0f;

    // ---- light (MECHANIC 4 layer 3, CORE_DELTA 3) ----
    float light_blend = 0.7f;
    Color candle_warm = {1.0f, 0.62f, 0.32f, 1.0f};        // linear
    float lokum_cd = 8.0f;
    float taper_cd = 4.0f;
    float lamp_cd = 4.0f;                      // measured on the owner's PC (pc_runs/2026-11-27/replay1, round 8)
    float post_cd = 6.0f;
    float attenuation_k = 1.5f;                // attenuation radius = reach x 1.5
    std::int32_t max_shadowed = 3;
    float glass_nits = 6.0f;
    float window_nits = 5.0f;
    Color window_color = {1.0f, 0.55f, 0.22f, 1.0f};       // warm interior light, linear

    // ---- motes (R7.3, CORE_DELTA 1.1) ----
    float mote_per_m = 6.5f;
    std::int32_t mote_min = 8;
    std::int32_t mote_max = 24;
    float mote_size_night = 0.03f;
    float mote_size_day = 0.09f;
    float mote_day_lux0 = 4.0f;
    float mote_day_lux1 = 8.0f;
    float mote_faint = 0.3f;
    float mote_intensity_night = 4.0f;
    float mote_intensity_day = 10.0f;
    float pool_fade_s = 0.5f;

    // ---- bands (R7.1): start hour and colour (linear) ----
    std::array<float, band_count> band_from = {{23.0f, 4.0f, 5.75f, 8.5f, 15.5f, 19.5f, 21.0f}};
    std::array<Color, band_count> band_color = {};          // filled by default_config()

    // ---- sun lux by hour, for "by day the motes are larger" (a coarse copy of the probe sky) ----
    std::array<float, 9> lux_hour = {{0.0f, 4.6f, 5.7f, 8.0f, 12.5f, 16.8f, 18.3f, 19.2f, 24.0f}};
    std::array<float, 9> lux_value = {{0.0f, 0.0f, 1.5f, 6.0f, 10.0f, 4.0f, 1.2f, 0.0f, 0.0f}};

    // ---- camera (TECH_SPEC 8; a gentler depth of field than the probe: DIRECTOR_NOTES 3) ----
    float cam_distance = 16.0f;
    float cam_height = 2.6f;
    float cam_target_y = 1.6f;
    float cam_fov_v = 24.7f;
    float cam_fstop = 8.0f;
    float cam_look_ahead = 1.4f;
    float cam_omega = 2.5f;
};

// The compiled-in defaults (band colours included).
Config default_config();

// Reads the optional "garden" object of probe_demo.json over `cfg`. Unknown keys and values of the
// wrong type are reported in `warnings` and ignored. Returns false only when `garden` is not an object.
bool read_config(const st::json::Value& garden, Config& cfg, std::vector<std::string>& warnings);

// ------------------------------------------------------------------------------------------------
// Pure rule helpers (unit tested by rule number in native/demo)
// ------------------------------------------------------------------------------------------------
float wrap_hour(float h);                                     // [0, 24)
bool in_range(float h, HourRange r);                          // half-open, wrap-aware
std::int32_t band_of(const Config& cfg, float h);             // R7.1
bool is_quiet(const Config& cfg, float flame_hour, float sky_hour);   // R5.2
std::int32_t thing_state_for(const Config& cfg, ThingKind k, float local_hour);  // CORE_DELTA 6.1
float sun_lux_at(const Config& cfg, float h);
float out_back(float t);                                      // easing for the settle bloom (R3.2)

// One candidate pool for an anchor (R5).
struct PoolCandidate {
    bool inside = false;     // within reach (hysteresis already applied, R3.5)
    bool quiet = false;
    float distance = 0.0f;
};
// R5.2: picks the owning flame among the candidates, given the current owner (-1 = none).
// Non-quiet beats quiet; then the nearest wins; the owner changes only when another is
// switch_margin nearer; exact ties go to the lower index (authored order). Returns -1: the sky.
std::int32_t pick_owner(const std::array<PoolCandidate, flame_count>& c, std::int32_t current, float switch_margin);
// R3.5: entry at distance <= reach, exit only beyond reach + margin.
bool in_pool(bool was_inside, float distance, float reach, float exit_margin);

// ------------------------------------------------------------------------------------------------
// Input (the only way the game is driven). Buttons are LEVELS; the game finds the edges itself.
// ------------------------------------------------------------------------------------------------
struct Input {
    float move_x = 0.0f;         // -1..1 (A / D, stick)
    bool hurry = false;          // Shift
    bool astrolabe = false;      // Tab / LT held
    float turn_axis = 0.0f;      // -1..1 continuous turning (LB / RB, or A / D while the astrolabe is up)
    float turn_notches = 0.0f;   // wheel notches since the last update (applied once)
    bool interact = false;       // E / gamepad X held
    bool companion = false;      // Q / gamepad Y held
};

// ------------------------------------------------------------------------------------------------
// Output: plain structs the shell draws without thinking.
// ------------------------------------------------------------------------------------------------
enum class Prompt : std::uint8_t {
    None,
    KindleLokum,    // E: kindle Lokum (a fresh flame at the sky's hour; he is out)
    RekindleLokum,  // E: he burns another hour: a fresh flame at the sky's hour replaces it (R1.4)
    TakeTaper,      // E: take a taper from the tin
    ReturnTaper,    // E: put the taper back (it goes out)
    TaperToLokum,   // E: hold the taper to Lokum's lantern (the flames meet, R2)
    TaperToLamp,    // E: hold the taper to the lamp (the flames meet, R2)
    PutOutLokum,    // hold E: blow Lokum's candle out
    PutOutLamp,     // hold E: snuff the lamp
    PinchTaper,     // hold E: pinch the taper out
    LokumStay,      // Q: Lokum, stay
    LokumCome       // Q: Lokum, come
};
std::string_view prompt_name(Prompt p);

enum class TaperState : std::uint8_t { InTin, HeldUnlit, HeldLit };

enum class EventKind : std::uint8_t {
    Kindled,        // a flame took an hour: `flame`, `hour`, `from` (-1 = struck fresh from the sky)
    PutOut,         // a flame was put out: `flame`
    TaperTaken,
    TaperReturned,  // `flag`: it was lit and went out
    LokumStays,
    LokumComes,
    Bloom,          // a giving flame bloomed: `flame`
    GuideDone,      // guide item `index` ticked
    GuideComplete,
    ThingChanged    // thing `index` now shows state `flag` (living by `hour`, owned by `from`)
};

struct Event {
    EventKind kind = EventKind::Kindled;
    std::uint32_t step = 0;
    std::int32_t flame = -1;
    std::int32_t from = -1;
    std::int32_t index = -1;
    std::int32_t flag = 0;
    float hour = 0.0f;
};

// Generic feedback events (for rumble / camera / sound later; the shell may ignore them today).
enum class FeedbackKind : std::uint8_t {
    LokumKindled,   // the match strikes and Lokum's flame blooms
    LampLit,        // a lamp catches
    FlameOut,       // any flame put out (blown, snuffed, pinched, returned)
    LokumSettled    // Lokum settles with a low wooden thump
};
std::string_view feedback_name(FeedbackKind k);
constexpr std::int32_t max_feedback = 16;   // per update() call

struct Feedback {
    FeedbackKind kind = FeedbackKind::LokumKindled;
    float strength = 0.0f;     // 0..1
    float duration_s = 0.0f;
    Vec3 pos;
};

// ------------------------------------------------------------------------------------------------
// Lale's body: movement kept apart from the flame / hour logic, so that a later action layer
// (jump, bounce, strike) can extend it without touching the hour code. Tonight she only walks;
// y and vy are real state already (she stays on the ground).
// ------------------------------------------------------------------------------------------------
struct LaleBody {
    float x = 6.0f;
    float y = 0.0f;
    float vx = 0.0f;
    float vy = 0.0f;
    bool on_ground = true;
    float facing = 1.0f;
};

struct BodyParams {
    float walk = 2.4f;
    float hurry = 4.6f;
    float accel = 12.0f;
    float gravity = 9.81f;
    float x0 = -2.0f;          // path bounds
    float x1 = 26.0f;
};

// One fixed step of the body. move in -1..1 (0 when locked). Returns true when she turned or
// walked (for the camera's "has moved").
bool step_body(LaleBody& body, const BodyParams& p, float move, bool hurry, float dt);

struct ThingView {
    ThingKind kind = ThingKind::Window;
    std::int32_t cottage = 0;
    Vec3 anchor;
    float local_hour = 0.0f;
    std::int32_t owner = -1;                       // flame index, -1 = the sky
    std::int32_t state = 0;                        // the state shown (after the cat's dwell)
    std::int32_t state_count = 2;
    std::array<float, max_states> weight = {};     // smoothed 0..1 per state (R6.6)
    Color color;                                   // windows: the light colour (linear)
    float emissive = 0.0f;                         // windows: emissive level (nits)
    bool forced = false;                           // an authored decoy state, not the rule
};

struct FlameView {
    Vec3 point;                 // the gameplay flame point (R3.1 fixed offsets)
    bool exists = true;         // false: the taper is in its tin
    bool lit = false;
    float hour = 0.0f;
    std::uint32_t serial = 0;   // kindle serial (R1, R2.2)
    std::int32_t band = 0;
    Color band_color;           // the glass colour (R7.2), linear
    float reach = 0.0f;         // current animated reach (R3.2)
    bool quiet = false;         // R5.2
    float pool_strength = 0.0f; // 0..1 fade of the non-quiet pool (motes)
    float answer = 0.0f;        // 1 when a thing of the place is inside, else the faint level (R7.3)
    float candela = 0.0f;       // the pool light (0 when out)
    Color light_color;          // 70 % band colour over candle warm, linear
    float light_radius = 0.0f;  // attenuation radius, metres (reach x 1.5)
    bool shadows = false;       // at most max_shadowed pool lights cast shadows
    float bloom = 1.0f;         // flame / glass size multiplier (the giving flame blooms first)
    float glass_emissive = 0.0f;
};

struct MoteView {
    Vec3 pos;
    float scale = 0.0f;         // diameter in metres (size x life x edge fade x pool fade)
    float intensity = 0.0f;     // emissive level for the glow material
    std::int32_t band = 0;
    std::int32_t flame = 0;
    Color color;                // band colour, linear
};

struct CameraView {
    Vec3 pos;
    Vec3 target;
    float fov_v = 24.7f;
    float focus_m = 16.0f;
    float fstop = 8.0f;
};

struct Frame {
    float time_s = 0.0f;
    std::uint32_t step_index = 0;
    float sky_hour = 0.0f;
    std::int32_t sky_band = 0;
    float sun_lux = 0.0f;
    float day = 0.0f;                     // 0 night .. 1 day (mote size and intensity)

    Vec3 lale_pos;
    float lale_facing = 1.0f;
    float lale_kneel = 0.0f;              // 0..1 during the kindling beat
    bool astrolabe = false;

    Vec3 lokum_pos;
    float lokum_facing = 1.0f;
    bool lokum_staying = false;           // told to stay (Q)
    bool lokum_settled = false;           // standing flame (R3.1)

    TaperState taper = TaperState::InTin;
    Vec3 tin_pos;

    std::array<ThingView, thing_count> things = {};
    std::array<FlameView, flame_count> flames = {};
    std::array<MoteView, max_motes> motes = {};
    std::int32_t mote_count = 0;

    std::array<bool, guide_count> guide = {};
    std::int32_t guide_shown = 1;         // items appear in order
    bool guide_complete = false;          // all four: the closing line appears

    Prompt prompt_tap = Prompt::None;     // what a tap of E would do now
    Prompt prompt_hold = Prompt::None;    // what holding E would do now
    Prompt prompt_q = Prompt::None;       // what Q would do now
    float hold_progress = 0.0f;           // 0..1 while E is held toward a hold action
    std::int32_t distinct_hours = 1;      // hours alive on the street right now

    CameraView camera;

    std::array<Event, max_events> events = {};   // what happened during the last update()
    std::int32_t event_count = 0;

    std::array<Feedback, max_feedback> feedback = {};   // feedback events of the last update()
    std::int32_t feedback_count = 0;
    bool lale_on_ground = true;
    Vec3 lale_velocity;
};

// ------------------------------------------------------------------------------------------------
// The game
// ------------------------------------------------------------------------------------------------
class Game {
public:
    Game();

    // Resets to the playable start (state "start") with this configuration.
    void init(const Config& cfg);
    // New numbers, same state (F5 on the PC). Things re-resolve on the next step.
    void set_config(const Config& cfg);
    const Config& config() const { return cfg_; }

    // Authored states (CORE_DELTA 6.1 S0): start t0d t1 t2 t0n t3 t4 t6 foil. Unknown: false.
    bool set_state(std::string_view name);
    static bool is_state_name(std::string_view name);
    static std::string_view state_list();
    void set_sky_hour(float h);

    // Advances by dt seconds in fixed 1/120 s sub-steps (dt is clamped to 0.25 s) and rebuilds
    // the frame. Events of this call are in frame().events.
    void update(float dt, const Input& in);
    const Frame& frame() const { return frame_; }

    // For tests: one fixed step without the accumulator.
    void step_once(const Input& in);
    std::int32_t owner_of(std::int32_t thing) const { return things_[static_cast<std::size_t>(thing)].owner; }
    std::uint64_t digest() const;   // a hash of the whole output frame, bit for bit

private:
    struct Flame {
        bool exists = true;
        bool lit = false;
        float hour = 0.0f;
        std::uint32_t serial = 0;
        Vec3 point;
        float reach = 0.0f;
        float base_reach = 0.0f;    // lamps: the authored reach
        float grow = 1.0f;          // lamps: 0..1 pool growth after catching
        float bloom_t = 99.0f;      // seconds since the bloom started (negative: delayed start)
        float pool_strength = 0.0f;
        bool quiet = true;
        float answer = 0.0f;
        bool shadows = false;
        Vec3 mote_point;            // where the pool last was (motes fade out there after a put-out)
        float mote_reach = 0.0f;
        std::int32_t mote_band = 0;
    };
    struct Thing {
        ThingKind kind = ThingKind::Window;
        std::int32_t cottage = 0;
        Vec3 anchor;
        std::array<bool, flame_count> inside = {};
        std::int32_t owner = -1;
        float local_hour = 0.0f;
        std::int32_t target = 0;     // from the local hour
        std::int32_t shown = 0;      // after the dwell (the cat) / forced
        std::int32_t pending = 0;
        float pending_t = 0.0f;
        std::int32_t forced = -1;    // authored decoy state
        std::array<float, max_states> weight = {};
    };
    enum class LokumMode : std::uint8_t { Follow, Stay };

    void reset_world();
    void place_things();
    void snap();
    void push_event(EventKind kind, std::int32_t flame, std::int32_t from, std::int32_t index, std::int32_t flag, float hour);
    void kindle(std::int32_t flame, float hour, std::int32_t from);
    void put_out(std::int32_t flame);
    void meet(std::int32_t a, std::int32_t b);
    void start_bloom(std::int32_t flame, float delay_s);
    std::int32_t focus_target() const;
    void compute_prompts();
    void do_tap();
    void do_hold();
    void step_lale(const Input& in, float dt);
    void step_lokum(float dt);
    void step_flames(float dt);
    void resolve_things(float dt, bool snap_now);
    void step_pools(float dt, bool snap_now);
    void step_guide();
    std::int32_t count_hours() const;
    void step_camera(float dt, bool snap_now);
    void build_frame();
    void build_motes();
    float lokum_reach_target() const;

    Config cfg_;
    Frame frame_;
    std::array<Flame, flame_count> flames_ = {};
    std::array<Thing, thing_count> things_ = {};

    float sky_hour_ = 18.75f;
    float time_s_ = 0.0f;
    std::uint32_t step_index_ = 0;
    std::uint32_t next_serial_ = 1;
    float accumulator_ = 0.0f;
    float pending_notches_ = 0.0f;

    // Lale (her movement lives in LaleBody / step_body)
    LaleBody body_;
    bool astrolabe_ = false;
    float beat_t_ = -1.0f;           // kindling beat clock (<0: none)
    bool beat_struck_ = false;
    TaperState taper_ = TaperState::InTin;

    // Lokum
    float lokum_x_ = 4.9f;
    float lokum_facing_ = 1.0f;
    LokumMode lokum_mode_ = LokumMode::Follow;
    float reach_from_ = 1.2f;        // reach animation: from, to, clock
    float reach_to_ = 1.2f;
    float reach_t_ = 1.0f;
    float reach_dur_ = 0.5f;
    bool reach_out_back_ = false;
    bool lokum_moving_ = false;

    // buttons
    bool e_down_ = false;
    float e_held_ = 0.0f;
    bool e_hold_fired_ = false;
    bool q_down_ = false;

    // guide
    std::array<bool, guide_count> guide_ = {};
    bool guide_complete_ = false;
    std::int32_t distinct_hours_ = 1;

    // camera
    float cam_x_ = 6.0f;
    float cam_v_ = 0.0f;
    float look_ahead_ = 0.0f;
    bool cam_follow_ = true;
    float cam_fixed_x_ = 6.0f;
    float cam_fixed_dist_ = 16.0f;
    bool has_moved_ = false;

    Prompt prompt_tap_ = Prompt::None;
    Prompt prompt_hold_ = Prompt::None;
    Prompt prompt_q_ = Prompt::None;

    std::array<Event, max_events> events_ = {};
    std::int32_t event_count_ = 0;
    std::array<Feedback, max_feedback> feedback_ = {};
    std::int32_t feedback_count_ = 0;
    void push_feedback(FeedbackKind kind, float strength, float duration_s, Vec3 pos);
};

// ================================================================================================
// The prompt row's layout (bottom centre of the 1920 x 1080 virtual canvas): what E, a held E and Q
// would do now, Turkish 24 px with its English line 14 px under it. The panel sizes itself to its
// content between prompt_min_w and prompt_max_w; prompts that do not fit wrap onto another row (the
// panel grows upward; its bottom stays above the help panel). PC round 8 (pc_runs/2026-11-27/
// replay1, a_09_three_hours.jpg) saw three prompts overflow the fixed 800 px panel: the text spanned
// 866 px for 81 characters at 24 px (0.45 em per character); the estimate below is wider (0.52 em),
// so a row the layout believes fits does fit. Widths come from character counts (UTF-8 code points;
// FString::Len for the shell's Turkish text, all in the BMP).
// ================================================================================================
constexpr float prompt_em_tr = 24.0f;
constexpr float prompt_em_en = 14.0f;
constexpr float prompt_char_em = 0.52f;
constexpr std::int32_t prompt_gap_tr = 5;      // "     " between Turkish prompts
constexpr std::int32_t prompt_gap_en = 7;      // "   \u00B7   " between English prompts
constexpr float prompt_pad = 28.0f;            // inside the panel, left and right
constexpr float prompt_min_w = 800.0f;         // the panel of one or two short prompts (as before)
constexpr float prompt_max_w = 1240.0f;
constexpr float prompt_row_h = 46.0f;          // a Turkish line and its English line
constexpr float prompt_panel_bottom = 906.0f;  // above the help panel (it starts at y = 924)
constexpr std::int32_t prompt_max = 3;

struct PromptLayout {
    float panel_x = 560.0f;
    float panel_y = 846.0f;
    float panel_w = 800.0f;
    float panel_h = 60.0f;
    std::int32_t rows = 1;
    std::array<std::int32_t, prompt_max> row_of = {};    // the row of each prompt, in the order given
    std::array<float, prompt_max> row_w = {};            // estimated width of each row's Turkish line
    std::array<float, prompt_max> row_en_w = {};         // ... and of its English line
    std::array<float, prompt_max> text_y = {};           // top of each row's Turkish line
    std::array<float, prompt_max> text_en_y = {};        // top of each row's English line
};

inline float prompt_text_w(std::int32_t chars, float em) {
    return static_cast<float>(chars < 0 ? 0 : chars) * prompt_char_em * em;
}

// tr_chars / en_chars: the character counts of the first `count` prompts (count 0..3).
inline PromptLayout prompt_layout(const std::array<std::int32_t, prompt_max>& tr_chars,
                                  const std::array<std::int32_t, prompt_max>& en_chars, std::int32_t count) {
    PromptLayout l;
    const std::int32_t n = count < 0 ? 0 : (count > prompt_max ? prompt_max : count);
    const float inner_max = prompt_max_w - 2.0f * prompt_pad;
    std::array<std::int32_t, prompt_max> tr_row = {};
    std::array<std::int32_t, prompt_max> en_row = {};
    std::int32_t row = 0;
    for (std::int32_t i = 0; i < n; ++i) {
        const std::size_t r = static_cast<std::size_t>(row);
        const std::int32_t tr_next = tr_row[r] + (tr_row[r] > 0 ? prompt_gap_tr : 0) + tr_chars[static_cast<std::size_t>(i)];
        const std::int32_t en_next = en_row[r] + (en_row[r] > 0 ? prompt_gap_en : 0) + en_chars[static_cast<std::size_t>(i)];
        const bool fits = prompt_text_w(tr_next, prompt_em_tr) <= inner_max && prompt_text_w(en_next, prompt_em_en) <= inner_max;
        if (!fits && tr_row[r] > 0 && row + 1 < prompt_max) {
            ++row;
            const std::size_t r2 = static_cast<std::size_t>(row);
            tr_row[r2] = tr_chars[static_cast<std::size_t>(i)];
            en_row[r2] = en_chars[static_cast<std::size_t>(i)];
        } else {
            tr_row[r] = tr_next;
            en_row[r] = en_next;
        }
        l.row_of[static_cast<std::size_t>(i)] = row;
    }
    l.rows = n > 0 ? row + 1 : 1;
    float widest = 0.0f;
    for (std::int32_t r = 0; r < l.rows; ++r) {
        const std::size_t k = static_cast<std::size_t>(r);
        l.row_w[k] = prompt_text_w(tr_row[k], prompt_em_tr);
        l.row_en_w[k] = prompt_text_w(en_row[k], prompt_em_en);
        widest = l.row_w[k] > widest ? l.row_w[k] : widest;
        widest = l.row_en_w[k] > widest ? l.row_en_w[k] : widest;
    }
    float w = widest + 2.0f * prompt_pad;
    w = w < prompt_min_w ? prompt_min_w : (w > prompt_max_w ? prompt_max_w : w);
    l.panel_w = w;
    l.panel_x = 960.0f - 0.5f * w;
    l.panel_h = 14.0f + prompt_row_h * static_cast<float>(l.rows);
    l.panel_y = prompt_panel_bottom - l.panel_h;
    for (std::int32_t r = 0; r < l.rows; ++r) {
        l.text_y[static_cast<std::size_t>(r)] = l.panel_y + 6.0f + prompt_row_h * static_cast<float>(r);
        l.text_en_y[static_cast<std::size_t>(r)] = l.text_y[static_cast<std::size_t>(r)] + 32.0f;
    }
    return l;
}

}  // namespace stdemo
