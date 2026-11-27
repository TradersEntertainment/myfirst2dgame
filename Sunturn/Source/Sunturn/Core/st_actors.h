// st_actors.h - NPCs and animals: puppets with data-driven behaviour. Owner: M3.
// Each step an actor resolves its active schedule entry (first entry whose hour window and
// "if" hold); when it changes, the actor transitions (walk / fade / snap) to the new anchor.
// Scripted commands (actor_go, actor_play, actor_face, actor_show / hide) override the
// schedule until actor_resume. Reactions (look_at, scatter, hide) are evaluated against Lale.
#pragma once

#include <cstdint>
#include <vector>

#include "st_math.h"
#include "st_types.h"

namespace st {

enum class ActorMode : std::uint8_t { Schedule, Moving, Scripted, Scattered, Hidden };

struct ActorState {
    ActorMode mode = ActorMode::Schedule;
    std::int32_t entry = -1;         // active schedule entry (-1 = default)
    Vec3 pos;                        // current world position (root)
    float yaw = 0.0f;                // degrees, scene yaw convention
    Vec3 move_from;
    Vec3 move_to;
    float move_t = 0.0f;
    float move_time = 0.0f;
    StrId clip = no_str;             // current clip
    std::int32_t idle_index = 0;     // playlist cursor
    float idle_left = 0.0f;
    bool visible = true;
    float opacity = 1.0f;
    float scatter_t = 0.0f;
    std::uint32_t task = 0;          // RuleHost task while a scripted move runs
    StrId state_name = no_str;       // for state(actor, name)
};

}  // namespace st
