// st_actors.h - NPCs and animals: puppets with data-driven behaviour. Owner: M3.
// Each step an actor resolves its active schedule entry (first entry whose hour window and "if"
// hold; the hour is the sky's, or with clock "here" its home spot's local hour after the dwell,
// R6.5 - so a cat sent to supper stays at supper wherever she walks); when it changes, the actor
// transitions (walk / fade / snap) to the new anchor. Schedule windows are half-open [from, to)
// on the 24 h circle like bands (to - from >= 24 = all day). Scripted commands (actor_go,
// actor_play, actor_face, actor_show / hide) override the schedule until actor_resume.
// Reactions (look_at, scatter, hide) are evaluated against Lale. Actors walk straight lines
// between their anchors (lanes); they never use Lale's body.
#pragma once

#include <cstdint>
#include <vector>

#include "st_bind.h"
#include "st_math.h"
#include "st_types.h"

namespace st {

enum class ActorMode : std::uint8_t { Schedule, Moving, Scripted, Scattered, Hidden };

struct ActorState {
    ActorMode mode = ActorMode::Schedule;
    std::int32_t entry = -2;         // active schedule entry (-1 = default, -2 = not resolved yet)
    Vec3 pos;                        // current world position (root), schedule part
    float yaw = 0.0f;                // degrees, scene yaw convention
    Vec3 move_from;
    Vec3 move_to;
    float move_t = 0.0f;             // seconds into the move
    float move_time = 0.0f;          // total seconds
    float target_yaw = 0.0f;
    StrId clip = no_str;             // current clip (no_str = idle playlist)
    std::int32_t idle_index = 0;     // playlist cursor
    float idle_left = 0.0f;
    bool visible = true;
    float opacity = 1.0f;
    float fade_dir = 0.0f;           // +1 fading in, -1 fading out (fade transition / show / hide)
    float fade_time = 0.4f;
    bool fade_swap = false;          // fade transition: jump to move_to when fully out
    float scatter_t = -1.0f;         // >= 0: seconds since a scatter reaction started
    Vec3 scatter_from;
    bool hiding = false;             // hide reaction active
    bool looking = false;            // look_at reaction active
    std::uint32_t go_task = 0;       // RuleHost tasks while a scripted command runs
    std::uint32_t play_task = 0;
    std::uint32_t show_task = 0;
    bool play_once = false;          // the scripted clip is a one-shot (task ends when it finishes)
    StrId state_name = no_str;       // for state(actor, name)
    std::vector<BindState> binds;    // ActorParam offsets
    float params[6] = {0, 0, 0, 0, 1, 1};
    bool clip_dirty = true;          // the puppet must be told the clip
    float speed = 1.0f;
};

}  // namespace st
