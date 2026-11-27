// st_game.h - THE facade the platform talks to (TECH_SPEC 4.2). Owner: M3.
// This is the only core header the Unreal shell needs (plus st_frame.h / st_platform.h /
// st_coords.h which it includes or are included here).
//
//   Game game;
//   game.init(hooks, settings_from_save_or_default, save_text, launch);
//   game.load_chapter("");               // "" = from the save, else game.json "first"
//   per rendered frame:
//     game.update(dt, input);            // fixed 1/120 s sub-steps inside, dt clamped to 0.25 s
//     const FrameView& f = game.frame(); // valid until the next update/load call
//     game.drain_events(audio, cmds);    // one-shots and platform commands
#pragma once

#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

#include "st_frame.h"
#include "st_platform.h"

namespace st {

class GameImpl;

// Snapshot for st_sim and tests (read-only copies of interesting state).
struct GameProbe {
    std::string chapter;
    float t = 0.0f;
    float hour = 0.0f;
    Vec3 lale;
    Vec3 lokum;
    std::string lale_mode;
    std::string lokum_mode;
    std::string held_item;          // "" if none
    std::string focus;              // id of the focused interactable/item/slot/portal/spot
    bool complete = false;
    bool input_locked = false;
    bool paused = false;
    // hour-light (st_sim timelines, tests)
    float lokum_flame_hour = -1.0f; // -1 when out
    bool lokum_settled = false;
    std::string held_flame;         // "" or the held item's flame state: "out" / "18.78"
    std::int32_t pools = 0;         // lit flames with a pool this frame
    std::string rim_selection;      // "sky" or the selected lens id
    std::string notebook_page;      // "" or the page on screen
    // M3 additions (st_sim, tests)
    float lale_speed = 0.0f;        // m/s
    float lale_facing = 1.0f;
    float time_velocity = 0.0f;     // hours per second (the astrolabe's inertia)
    bool astrolabe_raised = false;
    bool kneeling = false;
    std::string fire_focus;         // "lokum", a flame prop id, or ""
    float fire_focus_dist = -1.0f;  // metres from Lale to the fire focus (-1 none; R10's 1.2 m cap reach)
    std::uint64_t step_index = 0;
    std::int32_t hold_left = 0;
    std::string checkpoint;         // last checkpoint id of this chapter ("" none)
};

class PlayerBody;
struct Chapter;

// Builds Lale's body (tests plug in other bodies; empty = the rail body). See st_player.h.
using GameBodyFactory = std::function<std::unique_ptr<PlayerBody>(const Chapter&)>;

class Game {
public:
    Game();
    ~Game();
    Game(const Game&) = delete;
    Game& operator=(const Game&) = delete;

    // Loads catalogues (assets, audio, game, sky presets), localisation tables and the save
    // text (may be empty). Settings in the save override the given defaults. Returns false only
    // when the data root is unusable (game.json missing or invalid); the platform then shows
    // its "data missing" screen.
    bool init(const PlatformHooks& hooks, const Settings& defaults, std::string_view save_text,
              const LaunchOptions& launch);

    // id "" = continue from the save (checkpoint) or start game.json "first". Returns false and
    // keeps the previous chapter (or the empty world) when the chapter fails to load or
    // validate; errors are logged.
    bool load_chapter(std::string_view id);

    void update(float dt, const InputState& input);
    const FrameView& frame();
    void drain_events(std::vector<AudioCmd>& audio, std::vector<PlatformCmd>& platform);

    // F5: re-reads all data and reloads the current chapter at the current checkpoint.
    bool reload_data();
    // F9: multi-line diagnostics (chapter, hour, counts, last log lines, missing assets).
    std::string diagnostics() const;
    const Settings& settings() const;

    // ---- tools (st_sim, tests) ----
    // Evaluates a rules expression in the current chapter; ok=false on compile error.
    float eval(std::string_view expr, bool* ok, std::string* error);
    GameProbe probe() const;
    // Teleports Lale (and Lokum when following) to an anchor id or "seg:s" (debug / sim).
    bool debug_teleport(std::string_view where);
    // Path-finds for the player to a node/anchor id and returns the input that would follow
    // the path this frame (used by st_sim "goto").
    bool navigate_input(std::string_view target, InputState& out_input, bool* arrived);
    // Hour-light debug layer: fills FrameView::hour_anchors from the next frame on (previz
    // --debug, st_sim dumps). Off by default; the F1 overlay also turns it on.
    void set_hour_debug(bool on);
    // Hit-stop (ACTION A8, a seam for M3b): the next n fixed sub-steps hold the simulation
    // (actors, rules, tweens, the sky, the body, Lokum) while the flame flicker and the UI move.
    void request_hold(std::int32_t steps);
    // Layer 1 only (MECHANIC 4; -SunturnSafe, previz --layers 1): frame() leaves out motes,
    // pool lights, pool voices, glass tints and dressing. Same as Settings::safe_mode.
    void set_safe_layers(bool on);
    // Tests: the body for the next load_chapter (empty = the rail body).
    void set_body_factory(GameBodyFactory factory);
    // Platforms load the next chapter themselves after completion when false (st_sim, tests).
    void set_auto_next(bool on);
    // The current save text (what the last WriteSave carried, or the save as it is now).
    std::string save_text() const;
    // Expression results for many expressions without recompiling (st_sim): compile once.
    std::int32_t compile_watch(std::string_view expr, std::string* error);
    float eval_watch(std::int32_t id) const;

private:
    std::unique_ptr<GameImpl> impl_;
};

}  // namespace st
