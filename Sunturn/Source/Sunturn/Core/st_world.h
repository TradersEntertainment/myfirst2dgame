// st_world.h - the running chapter: owns every runtime state struct and implements the
// RuleHost (world side of actions and expression queries). Owner: M3.
// Game (st_game.cpp) owns one World per loaded chapter and calls step() per fixed sub-step.
#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "st_actors.h"
#include "st_audio.h"
#include "st_camera.h"
#include "st_chapter.h"
#include "st_companion.h"
#include "st_frame.h"
#include "st_items.h"
#include "st_log.h"
#include "st_particles.h"
#include "st_platform.h"
#include "st_player.h"
#include "st_props.h"
#include "st_puzzle.h"
#include "st_rail.h"
#include "st_rules.h"
#include "st_sky.h"

namespace st {

class Catalog;
class Puppet;
struct Rig;
struct ClipSet;

// Astrolabe / chapter time.
struct TimeState {
    float t = 12.0f;            // continuous hours
    float velocity = 0.0f;      // hours per second (smoothed)
    bool raised = false;        // astrolabe up
    float raise_blend = 0.0f;   // 0..1 for the UI arc and clips
    std::uint32_t tween_task = 0;  // hour_to action
};

// What the player can interact with right now (one at a time, nearest in front).
enum class FocusKind : std::uint8_t { None, Interactable, Item, Slot, Portal, Spot, Companion };
struct Focus {
    FocusKind kind = FocusKind::None;
    Index index = no_index;
    Vec3 pos;                   // world position of the prompt anchor
    StrId icon = no_str;
    PromptKey key = PromptKey::Interact;
    bool satisfied = true;      // holding what is needed
    Index needed_item = no_index;
    float hold_progress = 0.0f; // 0..1 while holding a hold interactable
};

// Presentation requests produced by actions and read by Game/UI each frame.
struct Presentation {
    float fade = 0.0f;              // 0 clear .. 1 black
    float fade_target = 0.0f;
    float fade_speed = 2.0f;
    Color fade_color = {0.0f, 0.0f, 0.0f, 1.0f};
    bool title_requested = false;
    StrId caption = no_str;
    float caption_left = 0.0f;
    struct Bubble {
        EntityRef who;
        std::int32_t icons_first = 0;
        std::int32_t icons_count = 0;
        float left = 0.0f;
    };
    std::vector<Bubble> bubbles;
    bool complete_requested = false;
    StrId lens_granted = no_str;
    std::vector<StrId> journal_unlocks;
    StrId checkpoint = no_str;      // set when a checkpoint action ran this step
};

class World final : public RuleHost {
public:
    World();
    ~World() override;
    World(const World&) = delete;
    World& operator=(const World&) = delete;

    bool init(const Chapter& chapter, const Catalog& catalog, Log& log, std::uint64_t seed);
    // One fixed sub-step (1/120 s). input edges are only passed on the first sub-step.
    void step(float dt, const InputState& input, bool first_substep);
    // Fills the world-owned parts of the frame (statics on revision change, dynamics,
    // puppets, lights, sky, camera, emitters, particles, beams, audio loops).
    void fill_frame(FrameView& out);
    void drain_audio(std::vector<AudioCmd>& out);

    // RuleHost
    std::uint32_t start_action(const Action& a) override;
    bool task_running(std::uint32_t task) const override;
    void cancel_task(std::uint32_t task) override;
    float query(Func f, EntityRef a, EntityRef b, StrId name, const float* nums, std::uint8_t argc) const override;

    // State (read by Game, UI, st_sim; written only by World).
    const Chapter* chapter = nullptr;
    TimeState time;
    PlayerState player;
    CompanionState lokum;
    std::vector<ActorState> actors;
    std::vector<PropState> props;
    std::vector<LightState> lights;
    std::vector<ItemState> items;
    std::vector<SlotState> slots;
    std::vector<std::uint8_t> segment_open;   // gate state per segment (evaluated each step)
    RailGraph rail;
    Rules rules;
    Puzzles puzzles;
    Sky sky;
    CameraDirector camera;
    ParticleSystem particles;
    AudioDirectorState audio;
    Focus focus;
    Presentation present;
    float builtins[static_cast<std::size_t>(Builtin::Count)] = {};
    SkyView sky_view;
    bool complete = false;

private:
    Log* log_ = nullptr;
    const Catalog* catalog_ = nullptr;
    std::vector<AudioCmd> audio_out_;
};

}  // namespace st
