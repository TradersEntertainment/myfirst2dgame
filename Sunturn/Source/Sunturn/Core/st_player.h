// st_player.h - Lale: the replaceable BODY (how she moves) and the state machine on top of it
// (what she does: walk, hurry, carry, interact, hold, astrolabe, kneel, portal, ride, scripted).
// Owner: M3.
//
// ---------------------------------------------------------------- the body (ACTION.md 10.1)
// Everything in the core that asks where Lale is, how fast she moves, whether she stands, what
// she can reach (rules dist / at / on; Lokum's follow; the camera; the hour field's hand flame;
// interaction reach; the save; footsteps) asks a PlayerBody, never the rail. Today's body is the
// RailBody (walk / hurry on the rail graph, junctions by input direction, gates tested on entry,
// stairs); the action layer (M3b) drops its kinematic platformer body in behind the same
// interface (st_body: run, jump, mantle, landings, the void cut; authored 2D collision). Lokum,
// townsfolk and animals stay on rails and lanes for good (st_rail, st_companion, st_actors).
// The body lives in the play plane: x right, y up; z is wherever the ground puts her.
//
// A body is stepped once per fixed sub-step with a BodyIntent (already filtered by the state
// machine: zero while she kneels, holds the astrolabe or is locked), and is told to place itself
// (teleports, portals, chapter start, checkpoint restore) or to follow an attachment (rides,
// scripted placement). navigate() turns a target into this step's input (st_sim "goto", the
// lale_go action, Game::navigate_input): a body that can teleport may simply place itself there.
//
// Virtual calls: one body per world, a handful of calls per step; no RTTI (TECH_SPEC 4.1).
//
// ---------------------------------------------------------------- clip contract
// The clip names the code requests are a CONTRACT with the rig/clip authors (M2 + pipeline):
// player_clip_names / companion_clip_names below (CORE_ARCHITECTURE 9). Variant clips are looked
// up as "<name>_<variant>" first, then "<name>"; a missing clip falls back to "idle".
#pragma once

#include <cstdint>
#include <memory>
#include <string_view>
#include <utility>
#include <vector>

#include "st_math.h"
#include "st_platform.h"
#include "st_rail.h"
#include "st_types.h"

namespace st {

// Every clip the player code may request (st_sim --check-clips reports missing ones).
constexpr std::string_view player_clip_names[] = {
    "idle", "idle_hum", "idle_look",          // standing; hum after 6 s idle; look around
    "walk", "hurry", "turn",                  // locomotion; turn = 180 degree turn on the spot
    "start", "stop",                          // short transitions (optional, fall back to walk/idle)
    "hop",                                    // cosmetic hop (Space)
    "carry_idle", "carry_walk", "carry_hurry",   // holding an item with "hand" carry
    "carry2_idle", "carry2_walk",             // "both" hands carry (big items)
    "reach", "reach_low", "reach_high",       // interact at hand / ground / overhead height
    "pick_up", "put_down", "give",            // item handling
    "push", "pull_hold", "crank",             // hold interactions
    "astrolabe_raise", "astrolabe_hold", "astrolabe_turn", "astrolabe_lower",
    "stairs_up", "stairs_down", "ladder",     // on stairs / ladder segments
    "door_enter",                             // portal use
    "sit", "ride_stand", "ride_sit",          // rides
    "call", "point",                          // Lokum: come (Q) / send (Q at a spot)
    "light_taper",                            // taking a flame from Lokum's candle
    "wave", "nod", "shake_head",              // gestures used by scripts (lale_play)
    "cheer", "paint",                         // chapter end, postcard
    // the hour in the light (MECHANIC 2.2; CORE_DELTA 7 M2): the kneel beat, blowing out,
    // pinching a hand flame, reaching up to a lamp's wick
    "kneel_kindle_match", "kneel_kindle_lens", "blow_lantern", "pinch_taper", "reach_up_lamp"
};

constexpr std::string_view companion_clip_names[] = {
    "idle", "walk", "trot", "turn",
    "hide", "hidden", "unhide",               // startled
    "crane",                                  // neck stretch toward the hint target
    "sleep", "wake", "stretch",
    "sit",                                    // staying on a plate / plugging a hole
    "push",                                   // treadwheel, nudging
    "pack_ride", "hop_off",                   // riding in Lale's pack
    "ride_sit",
    "light_offer",                            // presents the candle when Lale lights a taper
    // the hour in the light: the flame stands up on settling / lowers on rising; a sneeze at a
    // fresh match; crane_flicker stays an idle (hints are attention only, DIRECTOR_NOTES)
    "settle_bloom", "rise_lower", "flame_sneeze", "crane_flicker"
};

// ---------------------------------------------------------------- the body interface

// What the body may do this step. move_x / move_y are screen intents in -1..1 (x right, y up);
// the state machine zeroes them while Lale may not move. (Named BodyIntent, not BodyInput: the
// action layer's st_body.h owns st::BodyInput; a PlatformBody maps one onto the other field by
// field each step - jump_pressed = jump, jump_held, down, strike / cap, walk = !hurry on the pad's
// half-deflection rule - without copying any body state.)
struct BodyIntent {
    float move_x = 0.0f;
    float move_y = 0.0f;
    bool hurry = false;         // rail body: hurry; a platformer body runs by default (walk = !hurry is its choice)
    bool walk = false;          // ACTION 2.2 keyboard walk modifier (Left Shift)
    bool jump = false;          // pressed this step (rail body: a cosmetic hop)
    bool jump_held = false;     // A1.4 the release cut
    bool down = false;          // A1.6 stick in the down cone / S
    bool strike_pressed = false;  // carried for st_strike (A1.4: locks the arc)
    bool strike_held = false;
    bool cap_pressed = false;
    bool cap_held = false;
    bool brake = false;         // A13: stop over ~0.2 s (raising the astrolabe while moving)
    float speed_scale = 1.0f;   // scripted walks may slow her
};

// Coarse stand state for the state machine, the hour-light and the rules (A13: kindling and the
// astrolabe need her standing). Airborne / Hanging exist for M3b's body.
enum class StandState : std::uint8_t { Standing, Moving, Airborne, Hanging, Attached };

class PlayerBody {
public:
    virtual ~PlayerBody() = default;
    // Called once per chapter after construction (and again after a hot reload).
    virtual void init(const Chapter& chapter) = 0;
    // Places her (start, teleport, portal, checkpoint restore): on the nearest ground she can
    // stand on. facing +1 right / -1 left.
    virtual void place(Vec3 pos, float facing) = 0;
    // Optional exact rail placement (saves written by the rail body). Default: place(point).
    virtual void place_rail(RailPos pos, float facing);
    // One fixed sub-step. open[segment] != 0 if a gated segment may be entered now (rail bodies
    // test it on entry; others may ignore it).
    virtual void step(const BodyIntent& in, float dt, const std::vector<std::uint8_t>& open) = 0;
    // Rides and scripted placement: while attached the body follows pos and does not move.
    virtual void attach(Vec3 pos, float facing) = 0;
    virtual void detach() = 0;
    // Fills this step's input to walk toward target (scene space). Returns true once she is
    // within arrive_radius of the nearest point she can stand on near the target. A body may
    // move itself here (a test body that teleports); the rail body path-finds.
    // Default: walk straight toward target.x (a body without path finding).
    virtual bool navigate(Vec3 target, float arrive_radius, const std::vector<std::uint8_t>& open, BodyIntent& out);
    // A hit-stop step (ACTION A8; World::request_hold): nothing moves; a body may buffer the
    // presses of in (st_body: hold_body). Default: nothing.
    virtual void hold(const BodyIntent& in);

    virtual Vec3 position() const = 0;      // her root (feet), scene space
    virtual Vec3 velocity() const = 0;      // m/s, scene space
    virtual bool grounded() const = 0;
    virtual float facing() const = 0;       // +1 right / -1 left
    virtual StandState stand() const = 0;
    // Exact rail position when the body lives on the rail (save, footsteps); segment no_index
    // otherwise (the world then finds the nearest segment geometrically).
    virtual RailPos rail_pos() const;
    // A hop / jump arc height above the ground this step (presentation, clip choice).
    virtual float lift() const;
    // Impact speed (m/s) when she landed on this step, else 0 (landing sounds, camera, M3b's
    // feedback; st_body: the Landed event).
    virtual float landing_speed() const;
};

// Movement tuning of the rail body (GAME_BIBLE 6; ACTION 2.3 numbers belong to M3b's body).
struct PlayerTuning {
    float walk_speed = 2.4f;     // m/s
    float hurry_speed = 4.6f;
    float accel = 9.0f;          // m/s^2
    float decel = 12.0f;
    float brake_decel = 24.0f;   // A13: about 0.2 s from a walk
    float turn_time = 0.18f;     // facing flip duration (puppet)
    float hop_height = 0.35f;
    float hop_time = 0.45f;
    float node_snap = 0.35f;     // metres: "at a node" for Up/Down choices
    float stairs_speed = 0.7f;   // multiplier on stairs and ladders
};

// The rail body: walk / hurry along the rail graph (st_rail.h), junctions chosen by the input
// direction, gates tested on entry, stairs entered with Up/Down, a cosmetic hop. Never falls,
// never gets stuck: a blocked move stops at the node and keeps the facing.
class RailBody final : public PlayerBody {
public:
    explicit RailBody(PlayerTuning tuning = PlayerTuning{});
    void init(const Chapter& chapter) override;
    void place(Vec3 pos, float facing) override;
    void place_rail(RailPos pos, float facing) override;
    void step(const BodyIntent& in, float dt, const std::vector<std::uint8_t>& open) override;
    void attach(Vec3 pos, float facing) override;
    void detach() override;
    bool navigate(Vec3 target, float arrive_radius, const std::vector<std::uint8_t>& open, BodyIntent& out) override;
    Vec3 position() const override { return world_; }
    Vec3 velocity() const override { return velocity_; }
    bool grounded() const override { return hop_t_ < 0.0f; }
    float facing() const override { return facing_; }
    StandState stand() const override;
    RailPos rail_pos() const override { return pos_; }
    float lift() const override;
    const RailGraph& rail() const { return rail_; }
    float speed() const { return speed_; }

private:
    void refresh_world();
    PlayerTuning tuning_;
    RailGraph rail_;
    const Chapter* chapter_ = nullptr;
    RailPos pos_;
    float dir_along_ = 1.0f;
    float speed_ = 0.0f;         // signed screen speed (m/s)
    float facing_ = 1.0f;
    float hop_t_ = -1.0f;
    bool attached_ = false;
    Vec3 world_;
    Vec3 velocity_;
    Vec3 prev_world_;
    // navigation scratch (no allocation once warm)
    std::vector<Index> path_;
    RailPos nav_goal_;
    Vec3 nav_target_;
    bool nav_valid_ = false;
    float nav_age_ = 0.0f;
};

// The guard the World puts around every body (the PlayerBody seam, ACTION 10.1). A body is new
// code (M3b's platformer body, a lab's test body): whatever it reports, the World, the camera,
// Lokum, the hour field and the save see only finite values. After every call that may move
// the body (place, place_rail, step, attach, detach, navigate) the guard reads position,
// velocity and facing once: a non-finite (or absurd, beyond 1e6 m / 1e4 m/s) position puts the
// body back at the last good position (inner place()) and keeps reporting that position; a bad
// velocity reads as zero; facing reads as +1 / -1 (a NaN or zero facing keeps the last one).
// faults() counts the corrections; the World logs the first one. A well-behaved body passes
// through unchanged, bit for bit.
class GuardedBody final : public PlayerBody {
public:
    explicit GuardedBody(std::unique_ptr<PlayerBody> inner);
    void init(const Chapter& chapter) override;
    void place(Vec3 pos, float facing) override;
    void place_rail(RailPos pos, float facing) override;
    void step(const BodyIntent& in, float dt, const std::vector<std::uint8_t>& open) override;
    void attach(Vec3 pos, float facing) override;
    void detach() override;
    bool navigate(Vec3 target, float arrive_radius, const std::vector<std::uint8_t>& open, BodyIntent& out) override;
    void hold(const BodyIntent& in) override;
    Vec3 position() const override { return pos_; }
    Vec3 velocity() const override { return vel_; }
    bool grounded() const override { return inner_->grounded(); }
    float facing() const override { return facing_; }
    StandState stand() const override { return inner_->stand(); }
    RailPos rail_pos() const override { return inner_->rail_pos(); }
    float lift() const override;
    float landing_speed() const override;
    std::uint32_t faults() const { return faults_; }
    PlayerBody& inner() { return *inner_; }

private:
    void refresh();
    std::unique_ptr<PlayerBody> inner_;
    Vec3 pos_;
    Vec3 vel_;
    float facing_ = 1.0f;
    std::uint32_t faults_ = 0;
};

// ---------------------------------------------------------------- the state machine

enum class PlayerMode : std::uint8_t {
    Walk,        // free control (includes standing)
    Astrolabe,   // raised: input turns time and chooses the kindling light, no walking
    Interact,    // playing an interaction clip (short lock)
    Hold,        // holding the key on a hold interactable
    Kneel,       // the kindling beat (MECHANIC 2.2): input locked, the sky stops
    Portal,      // fading through a door
    Ride,        // attached to a ride vehicle
    Scripted,    // lale_go / lale_play from actions (input locked by the script)
};

struct PlayerState {
    PlayerMode mode = PlayerMode::Walk;
    float mode_time = 0.0f;
    float idle_time = 0.0f;
    float facing_blend = 1.0f;   // smoothed facing for the puppet (-1..1)
    Index held_item = no_index;
    Index ride = no_index;
    float ride_s = 0.0f;         // metres along the ride path
    float ride_length = 0.0f;
    std::uint32_t ride_task = 0;
    Index portal = no_index;     // portal being used
    bool portal_moved = false;
    float lock_time = 0.0f;      // Interact: seconds left
    // scripted walk (lale_go)
    bool going = false;
    Vec3 go_target;
    std::uint32_t go_task = 0;
    std::uint32_t play_task = 0; // lale_play waits for the clip
    float forced_facing = 0.0f;  // lale_face (0 = none)
    // the interaction key (tap and hold told apart on release, R10)
    float interact_held = 0.0f;  // seconds the fire-act key has been held (-1 = consumed)
    float hands_held = 0.0f;     // seconds the hands key has been held on a hold interactable
    Index hold_interactable = no_index;
};

}  // namespace st
