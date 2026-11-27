// st_player.h - Lale's locomotion state machine (code, not data). Owner: M3.
// The clip names it plays are a CONTRACT with the rig/clip authors (M2 + pipeline): see
// player_clip_names below and CORE_ARCHITECTURE.md "Clip contract". Variant clips are looked up
// as "<name>_<variant>" first (variant "cold" in snow chapters), then "<name>".
#pragma once

#include <cstdint>
#include <string_view>

#include "st_math.h"
#include "st_platform.h"
#include "st_types.h"

namespace st {

// Every clip the player code may request. A rig/clip set for Lale must provide all of them
// (st_sim --check-clips reports missing ones; missing clips fall back to "idle").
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
    "cheer", "paint"                          // chapter end, postcard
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
    "light_offer"                             // presents the candle when Lale lights a taper
};

enum class PlayerMode : std::uint8_t {
    Walk,        // free control (includes standing)
    Hop,         // cosmetic arc, still moving
    Astrolabe,   // raised: input turns time, no walking
    Interact,    // playing an interaction clip (short lock)
    Hold,        // holding an interact key on a hold interactable
    Portal,      // fading through a door
    Ride,        // attached to a ride vehicle
    Scripted,    // input locked; lale_go / lale_play from actions
};

struct PlayerTuning {
    float walk_speed = 2.4f;     // m/s (GAME_BIBLE 6)
    float hurry_speed = 4.6f;
    float accel = 9.0f;          // m/s^2
    float decel = 12.0f;
    float turn_time = 0.18f;     // facing flip duration
    float hop_height = 0.35f;
    float hop_time = 0.45f;
    float interact_lock = 0.45f; // seconds of the reach clip before actions run
    float node_snap = 0.35f;     // metres: "at a node" for Up/Down choices
    float stairs_speed = 0.7f;   // multiplier on stairs
};

struct PlayerState {
    RailPos pos;
    float dir_along = 1.0f;      // +1 moving toward increasing s on the current segment
    float facing = 1.0f;         // +1 faces screen right, -1 left (puppet yaw +-90)
    float facing_blend = 1.0f;   // smoothed facing for the puppet (-1..1)
    float speed = 0.0f;          // signed screen speed (m/s)
    PlayerMode mode = PlayerMode::Walk;
    float mode_time = 0.0f;
    float hop_time = -1.0f;      // < 0: not hopping
    float idle_time = 0.0f;
    Index held_item = no_index;
    Index ride = no_index;
    float ride_s = 0.0f;
    bool input_locked = false;
    Vec3 world_pos;              // resolved this step (rail point + hop arc)
};

}  // namespace st
