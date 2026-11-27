// st_world.h - the running chapter: owns every runtime state struct and implements the
// RuleHost (world side of actions and expression queries). Owner: M3.
// Game (st_game.cpp) owns one World per loaded chapter and calls step() per fixed sub-step.
//
// ---------------------------------------------------------------- the step (CORE_DELTA 2.1)
// World::step(1/120 s) runs, in this fixed order (CORE_ARCHITECTURE 3):
//   1 time        astrolabe raise / turn / rim selection; time tween (hour_to); the fire-act
//                 key (kindle / meet / put out) is tracked here (tap or hold told apart on
//                 release) and queued for step 10
//   2 sky         Sky::update, sky bindings, SkyView, builtins
//   3 gates       segment open_if (entry-tested by the rail; may read the previous local hours)
//   4 player      the body (PlayerBody::step), the state machine, portals, rides
//     [4a body]   M3b: the platformer body runs here instead of the rail body (same interface)
//     [4b strike] M3b: strike resolution - sweep / plant / vault / hook / socket targets;
//                 flame meetings go through the R2 code of step 10 (meet_flames) on the contact step
//     [4c breath] M3b: the breath tracker (links, visited set, exhale)
//     [4d feedback] M3b: feedback - hit-stop requests (World::request_hold), camera kicks, the
//                 two rumble motor levels; FrameView::feedback events
//   5 companion   follow / pack / sent / stay / hint walk; settled flag; reach animation
//   6 hour field  sources (Lokum unless on a hint walk, the hand flame, lit flame props, the
//                 previous step's beam), resolve every 4th step or when dirty; flame variables;
//                 per-place dwell; pool strength fades
//   7 actors      schedules (clock "here" with the dwell), scripted commands, reactions
//   8 props       tweens, bindings (here = the place's local hour), lights, emitters, items
//   9 rules       variables -> puzzles -> triggers -> fibers (M1's order)
//  10 interactions focus; hands (items, slots, interactables); kindle (the kneel beat),
//                 meet (R2), put out; Q (send / stay / come); Up (portals)
//  11 camera, audio director, particles, puppets (clip events: footsteps), notebook clock
//
// HOLD (hit-stop, ACTION A8): request_hold(n) makes the next n sub-steps hold_step()s: the
// simulation (actors, rules, tweens, the sky, the body, Lokum, particles, step_index) stands
// still while the flame flicker clock (pool light flicker, motes) and the UI advance. World
// keeps no input edges of its own during a hold: Game::update keeps the pending presses and
// notches and delivers them on the first real step after it (a caller that drives World
// directly must do the same). After the hold the simulation is exactly the run without it,
// shifted by n steps (tested).
#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "st_actors.h"
#include "st_anim.h"
#include "st_audio.h"
#include "st_camera.h"
#include "st_chapter.h"
#include "st_companion.h"
#include "st_frame.h"
#include "st_hourlight.h"
#include "st_items.h"
#include "st_log.h"
#include "st_mood.h"
#include "st_particles.h"
#include "st_platform.h"
#include "st_player.h"
#include "st_props.h"
#include "st_puzzle.h"
#include "st_rail.h"
#include "st_rig.h"
#include "st_rules.h"
#include "st_save.h"
#include "st_sky.h"

namespace st {

class Catalog;

// Builds Lale's body for a chapter (tests plug in other bodies; empty = the RailBody).
using BodyFactory = std::function<std::unique_ptr<PlayerBody>()>;

struct WorldConfig {
    FileLoader loader;                      // rigs / clips
    std::uint64_t seed = 1;
    std::vector<std::string> owned_lenses;  // lenses owned before this chapter (save progress)
    Settings settings;                      // on_twos, voice language
    BodyFactory body_factory;
    float start_hour = -1.0f;               // < 0: the chapter's start
};

// Astrolabe / chapter time.
struct TimeState {
    float t = 12.0f;            // continuous hours
    float velocity = 0.0f;      // hours per second (smoothed)
    bool raised = false;        // astrolabe up
    float raise_blend = 0.0f;   // 0..1 for the UI arc and clips
    bool brake_to_raise = false;  // A13: braking before the raise
    // hour_to
    bool tween = false;
    float tween_from = 0.0f;
    float tween_to = 0.0f;
    float tween_time = 0.0f;
    float tween_elapsed = 0.0f;
    Ease tween_ease = Ease::InOutSine;
    std::uint32_t tween_task = 0;
};

// Astrolabe rim selection (R10): the kindling light while raised. Resets to the sky on each raise.
struct RimState {
    std::int32_t selected = -1;         // -1 = Gok (the sky, a match); else index into World::owned_lenses
    bool selector_used = false;         // the up/down glyph shows until first use in a chapter with a lens
};

// One flame's runtime state (Chapter::flames order: [0] Lokum, flame props, flame items).
// Saved in the snapshot (DATA_FORMATS 7): hour, serial, current reach.
struct FlameState {
    bool lit = false;
    float hour = 0.0f;                  // [0, 24); never changes while it burns (R1.2)
    std::uint64_t serial = 0;           // kindle serial: R2.2 "the younger gives"
    float reach = 0.0f;                 // current animated reach (Lokum: walk/settled; flame_reach)
    float reach_from = 0.0f;            // animation start
    float reach_to = 0.0f;              // animation target
    float reach_t = 0.0f;               // seconds since the animation started
    float reach_time = 0.0f;            // flame_reach: duration (0 = Lokum's bloom / shrink curve)
    Ease reach_ease = Ease::InOutSine;
    std::uint32_t reach_task = 0;
    float bloom_t = -1.0f;              // >= 0: seconds since it bloomed (gave or was kindled; MECHANIC 2.2)
    bool snuffed_once = false;          // a fixed flame put out through snuff_if (F2)
    float strength = 0.0f;              // presentation fade of its pool (targets 0 while quiet)
    float base_reach = 0.0f;            // the data reach (flame_reach changes reach, the save keeps it)
};

// What the player can interact with right now. Kindle (E / X at Lokum: a match or the selected
// light), Meet (E / X with a hand flame at Lokum or a flame prop: R2) and PutOut (hold) are
// world-native (CORE_DELTA 1.3); chapters never author them.
enum class FocusKind : std::uint8_t { None, Interactable, Item, Slot, Portal, Spot, Companion, Kindle, Meet, PutOut };
struct Focus {
    FocusKind kind = FocusKind::None;
    Index index = no_index;     // interactable / item / slot / portal / spot / flame index
    Vec3 pos;                   // world position of the prompt anchor
    StrId icon = no_str;
    PromptKey key = PromptKey::Interact;
    bool satisfied = true;      // holding what is needed
    Index needed_item = no_index;
    float hold_progress = 0.0f; // 0..1 while holding a hold interactable / a put out
    float dist = 0.0f;
};

// Presentation requests produced by actions and read by Game/UI each frame.
struct Presentation {
    float fade = 0.0f;              // 0 clear .. 1 black
    float fade_from = 0.0f;
    float fade_target = 0.0f;
    float fade_time = 0.0f;
    float fade_elapsed = 0.0f;
    std::uint32_t fade_task = 0;
    Color fade_color = {0.0f, 0.0f, 0.0f, 1.0f};
    bool title_requested = false;
    StrId caption = no_str;
    float caption_left = 0.0f;
    float caption_total = 0.0f;
    struct Bubble {
        EntityRef who;
        std::int32_t icons_first = 0;
        std::int32_t icons_count = 0;
        float left = 0.0f;
    };
    std::vector<Bubble> bubbles;
    bool complete_requested = false;
    std::vector<std::string> lenses_granted;   // since Game last read them
    std::vector<std::string> sketches;
    bool postcard = false;
    bool journal_open = false;
    StrId journal_page = no_str;
    StrId checkpoint = no_str;      // set when a checkpoint action ran (Game saves)
    float credits_left = 0.0f;
    std::uint32_t credits_task = 0;
    // The notebook page on screen (DIRECTION_V2 3): Game turns it into UiInput::notebook and
    // the voice AudioCmds; the notebook action's task ends when it closes.
    Index notebook_page = no_index; // Chapter::notebook.pages index, no_index = none
    float notebook_t = 0.0f;        // seconds since the page opened
    std::uint32_t notebook_task = 0;
    std::int32_t notebook_next_line = 0;  // next line whose voice is still to be started
    bool notebook_opened_on_arrival = false;
};

// The kneel beat (MECHANIC 2.2): 0 kneel, 0.3 strike / lens, 0.7 the wick catches (the flame
// takes its hour), 1.1 bloom and stand, 1.4 input returns.
struct KneelState {
    bool active = false;
    float t = 0.0f;
    bool lens = false;
    std::int32_t lens_index = -1;     // into owned_lenses
    float hour = 0.0f;                // the hour Lokum will take (fixed when the beat starts)
    bool applied = false;
};

// Task handles of world actions (RuleHost::start_action). 0 = done immediately.
enum class TaskKind : std::uint8_t { None, Pose, ActorGo, ActorPlay, ActorShow, LokumGo, LalePlay, LaleGo, Shot, Fade,
                                      Ride, HourTo, Credits, Notebook, FlameReach };
struct TaskSlot {
    TaskKind kind = TaskKind::None;
    Index ref = no_index;
    std::uint32_t gen = 0;
    bool active = false;
};

// Interned names for the FrameView (asset, sound, image, emitter kind, rig and joint names).
class NameTable {
public:
    void clear();
    NameId intern(std::string_view s);
    std::uint32_t revision() const { return revision_; }
    const std::vector<std::string>& names() const { return names_; }

private:
    std::vector<std::string> names_;
    std::vector<std::pair<std::string, NameId>> index_;  // sorted
    std::uint32_t revision_ = 0;
};

class World final : public RuleHost {
public:
    World();
    ~World() override;
    World(const World&) = delete;
    World& operator=(const World&) = delete;

    bool init(const Chapter& chapter, const Catalog& catalog, Log& log, const WorldConfig& config);
    // One fixed sub-step (1/120 s). input edges are only passed on the first sub-step.
    void step(float dt, const InputState& input, bool first_substep);
    // A held sub-step (hit-stop): only the flame flicker clock advances; the body may buffer
    // the presses (PlayerBody::hold); input edges are delivered on the first real step.
    void hold_step(float dt, const InputState& input);
    // Fills the world-owned parts of the frame (names and statics on revision change,
    // dynamics, puppets and joints, lights, sky, camera, emitters, particles, beams, pools,
    // motes, audio loops). safe = layer 1 only (MECHANIC 4: no motes, pool lights, pool voices,
    // glass tints or dressing). hour_debug fills hour_anchors.
    void fill_frame(FrameView& out, bool safe, bool hour_debug);
    void drain_audio(std::vector<AudioCmd>& out);
    void clear_frame_events();      // start of Game::update: camera cut, particle bursts reported

    // RuleHost
    std::uint32_t start_action(const Action& a) override;
    bool task_running(std::uint32_t task) const override;
    void cancel_task(std::uint32_t task) override;
    float query(Func f, EntityRef a, EntityRef b, StrId name, const float* nums, std::uint8_t argc) const override;

    // ---- used by Game, st_sim and tests
    bool locked() const;                         // locked(): cutscene, kneel, notebook page, portal
    bool notebook_can_close() const;
    void close_notebook();                       // the UI closed the page (Interact after can_close)
    void open_notebook(Index page);              // notebook.open after the title card
    bool entity_position(EntityRef e, Vec3& out) const;
    // The input that walks Lale toward target (st_sim goto, Game::navigate_input).
    bool navigate(Vec3 target, float arrive_radius, InputState& out);
    void teleport_lale(Vec3 pos, float facing);
    void make_snapshot(ChapterSnapshot& out) const;
    // Restores a checkpoint snapshot (rules json + world fields); clears the hysteresis memory,
    // the dwell and binding smoothing (K2); cancels a hint walk; snaps actors.
    bool restore_snapshot(const json::Value& snapshot, std::vector<std::string>& errors);
    void request_hold(std::int32_t steps);       // hit-stop (ACTION A8)
    std::int32_t hold_left() const { return hold_left_; }
    void set_settings(const Settings& s);
    void set_hour_debug(bool on) { hour_debug_ = on; }
    // Game offsets names / statics revisions per load so the platform always sees a change.
    void set_revision_base(std::uint32_t base) { revision_base_ = base; }
    PlayerBody& body() { return *body_; }
    const PlayerBody& body() const { return *body_; }
    float local_hour_of_place(std::int32_t place) const;
    NameId intern_name(std::string_view s) { return names_.intern(s); }
    // The gameplay flame point of a flame entity (lokum, a flame prop, a flame item).
    bool flame_point_of(EntityRef e, Vec3& out) const;
    std::int32_t active_hint() const;            // index into Chapter::hints, -1 none / override
    bool has_lens(std::string_view id) const;
    std::string_view rim_selection() const;      // "sky" or the selected lens id
    const HourParams& params() const { return *params_; }
    std::uint64_t seed() const { return seed_; }
    float flicker_time() const { return flicker_t_; }
    // Interaction focus (UI prompts)
    const Focus& hands_focus() const { return hands_focus_; }
    const Focus& fire_focus() const { return fire_focus_; }
    const Focus& up_focus() const { return up_focus_; }
    const Focus& companion_focus() const { return companion_focus_; }
    bool lokum_present() const { return lokum.mode != CompanionMode::Absent; }
    Vec3 lale_pos() const { return body_->position(); }
    // Hint L3 (R11.3): the socket pulse / arc notch while the astrolabe is raised near the target.
    bool l3_active(float* hour, std::string* lens) const;

    // State (read by Game, UI, st_sim; written only by World).
    const Chapter* chapter = nullptr;
    TimeState time;
    TimeSpec time_spec;                       // the chapter's time, changed by time_unlock
    TimeMode time_mode = TimeMode::Arc;
    PlayerState player;
    CompanionState lokum;
    CompanionTuning lokum_tuning;
    std::vector<ActorState> actors;
    std::vector<PropState> props;
    std::vector<LightState> lights;
    std::vector<ItemState> items;
    std::vector<SlotState> slots;
    std::vector<std::uint8_t> segment_open;   // gate state per segment (evaluated each step)
    std::vector<std::uint8_t> emitter_visible;
    std::vector<EmitterLive> emitter_live;
    std::vector<std::vector<BindState>> emitter_binds;  // per emitter, per binding (R6.6 smoothing)
    RailGraph rail;
    Rules rules;
    Puzzles puzzles;
    Sky sky;
    Mood mood;
    std::vector<BindState> sky_binds;
    CameraDirector camera;
    ParticleSystem particles;
    AudioDirector audio;
    Presentation present;
    float builtins[static_cast<std::size_t>(Builtin::Count)] = {};
    SkyView sky_view;
    bool complete = false;
    std::vector<std::string> owned_lenses;    // catalogue order is not guaranteed: grant order
    std::vector<std::int32_t> ride_done;      // per ride: completions (done(ride))
    // ---- hour-light (CORE_DELTA 2, step 6; M3) ----
    RimState rim;
    KneelState kneel;
    std::vector<FlameState> flames;           // Chapter::flames order
    std::vector<Vec3> flame_local;            // per flame prop: gameplay flame point offset
    HourField hours;                          // anchors = Chapter::places order
    std::vector<HourRoom> rooms;
    std::vector<HourDwell> place_dwell;       // per place (actors with clock "here" use it)
    std::vector<std::uint64_t> wick_memory;   // per flame: the serial pair Lokum last met it with
    std::uint64_t step_index = 0;             // fixed sub-steps since load (not saved)
    bool hours_dirty = true;                  // recompute now (kindle, meet, put out, settle, room change)
    std::int32_t lale_room = 0;
    std::int32_t lokum_room = 0;

private:
    friend class WorldFrame;
    // steps
    void step_time(float dt, const InputState& in, bool first);
    void step_sky(float dt);
    void step_gates();
    void step_player(float dt, const InputState& in);
    void step_companion(float dt);
    void step_hour_field(float dt);
    void step_actors(float dt);
    void step_props(float dt);
    void step_rules(float dt);
    void step_interactions(float dt, const InputState& in);
    void step_presentation(float dt);
    // helpers (st_world.cpp)
    void refresh_builtins();
    EvalContext eval_ctx() const;
    EvalContext eval_ctx_here(float here, float* scratch) const;
    float eval(ExprId e, float fallback) const;
    Vec3 resolve_anchor(const Anchor& a) const;
    Xform entity_xform(EntityRef e, StrId socket) const;
    Xform prop_xform(Index i, std::int32_t depth) const;
    Vec3 item_home_pos(Index item) const;
    void set_held(Index item);
    void item_to_home(Index item);
    void item_leaves_hand(Index item);
    void consume_item(Index item);
    void drop_held_at_feet();
    void compute_focus();
    void use_portal(Index portal);
    void companion_send(Index spot);
    void companion_come();
    bool companion_path_to(RailPos goal, bool sent);
    float companion_move(float dist, Who who);
    void companion_arrived();
    void place_lokum_near(Vec3 p);
    void update_hints(float dt);
    void start_ride(Index ride, std::uint32_t task);
    void step_ride(float dt);
    std::int32_t place_of(EntityRef e) const;
    Vec3 player_hand_pos() const;
    // flames (st_world_hour.cpp)
    void init_flames();
    std::int32_t flame_of(EntityRef e) const;
    std::int32_t held_flame() const;          // flame index of the held item, -1 none
    Vec3 flame_point(std::int32_t f) const;
    std::uint32_t flame_pool(std::int32_t f) const;  // 0 when it has no pool now
    void kindle_flame(std::int32_t f, float hour, bool bloom);
    bool snuff_flame(std::int32_t f, bool by_script);
    // R2: returns true if something changed. giver_hint: the flame Lale acts with.
    bool meet_flames(std::int32_t hand, std::int32_t other);
    bool kindle_action(std::int32_t f, float hour);   // the kindle action: obeys fixed / catch_if
    bool catch_allowed(std::int32_t f, float kindle_hour) const;
    void start_kneel(bool lens, std::int32_t lens_index);
    void step_kneel(float dt);
    void fire_tap();
    void fire_hold(bool by_cap);   // put out (R10): keyboard E held, or the cap held (1.2 m reach)
    void cap_tap();                // the cap tapped: pinch the hand flame (K3)
    void lokum_wicks();
    void flame_reach_anim(float dt);
    void write_flame_vars();
    void play_flame_sound(std::string_view sound, Vec3 pos, float pitch);
    // tasks
    std::uint32_t new_task(TaskKind kind, Index ref);
    void finish_task(std::uint32_t task);
    // puppets
    void init_puppets();
    std::int32_t load_rig(std::string_view rig_id);
    void step_puppets(float dt);
    void player_clip();
    void companion_clip();

    Log* log_ = nullptr;
    const Catalog* catalog_ = nullptr;
    const HourParams* params_ = nullptr;
    WorldConfig config_;
    std::uint64_t seed_ = 1;
    std::unique_ptr<GuardedBody> body_;       // the factory's body (or the rail body) inside the guard
    std::uint32_t body_faults_logged_ = 0;
    std::vector<AudioCmd> audio_out_;
    std::vector<TaskSlot> tasks_;
    std::int32_t script_lock_ = 0;
    std::int32_t hold_left_ = 0;
    float flicker_t_ = 0.0f;                  // presentation clock (advances during a hold)
    std::uint64_t next_serial_ = 1;           // the kindle counter (R2.2); 0 = lit at load
    bool hour_debug_ = false;
    Focus hands_focus_;
    Focus fire_focus_;
    Focus up_focus_;
    Focus companion_focus_;
    bool fire_tracking_ = false;              // keyboard E went down for a fire act and is being timed
    bool hand_grounded_ = true;               // R3.1: last step's grounded() for the hand pool
    bool cap_tracking_ = false;               // the cap went down and is being timed (tap / hold 0.6 s)
    float cap_held_ = 0.0f;
    bool hands_tracking_ = false;             // a press-mode interactable with do_hold waits for release
    Index hands_tracking_index_ = no_index;
    // puppets
    std::vector<Rig> rigs_;
    std::vector<ClipSet> clipsets_;
    std::vector<std::string> rig_ids_;
    Puppet lale_puppet_;
    Puppet lokum_puppet_;
    std::vector<Puppet> actor_puppets_;
    std::vector<std::int32_t> actor_rig_;
    std::int32_t lale_rig_ = -1;
    std::int32_t lokum_rig_ = -1;
    std::vector<std::string> events_scratch_;
    // frame
    NameTable names_;
    std::uint32_t frame_names_revision_ = 0xffffffffu;
    std::uint32_t statics_revision_ = 0;
    bool statics_sent_ = false;
    std::vector<std::int32_t> prop_order_;    // parents before children
    std::vector<Vec3> emitter_sound_pos_;
    std::vector<float> emitter_sound_here_;
    float lale_still_ = 0.0f;
    Vec3 lale_prev_;
    float footstep_cool_ = 0.0f;
    Index lale_segment_ = no_index;
    std::vector<Vec3> light_pos_scratch_;
    std::vector<Xform> joint_scratch_;
    std::vector<Puzzles::GearInstance> gear_scratch_;
    std::vector<NameId> emitter_kind_scratch_;
    std::vector<std::vector<NameId>> part_assets_;
    std::uint32_t revision_base_ = 0;
    std::vector<Index> slot_items_scratch_;           // nearest player segment (geometric; footsteps, on())
};

}  // namespace st
