// st_companion.h - Lokum: follows on the rail with lag and his own slow gait, rides in Lale's
// pack when left behind, can be sent from a spot along companion-only segments, can stay,
// carries the flame, and his head is the hint system. Owner: M3.
//
// Behaviour summary (tunable constants in CompanionTuning):
//  Follow : walks Lale's trail (a ring buffer of her rail positions) keeping follow_gap behind;
//           gait walk 1.1 m/s, trot 1.6 m/s when more than 3 m behind.
//  Pack   : if more than pack_distance behind along the rail, or Lale enters a segment Lokum
//           may not use, a portal or a ride without him -> he pops into the pack (puppet on
//           Lale's "back" socket). He hops off after Lale stands still for hop_off_delay on a
//           segment he may use.
//  Sent   : Q within a send spot's radius -> path-find to spot.goal over companion-usable
//           segments; companion interactables within their radius trigger on arrival; he then
//           waits there (AtGoal) until Q (come).
//  Stay   : Q within a stay spot -> he walks to the goal and sits (weight counts in zones).
//  Asleep : chapter start option; lokum_wake action.
//  Hint   : head looks at Rules::hint_target(); after hint_walk_after seconds without progress
//           he walks to within 1.5 m of it (if reachable), cranes, then returns to Follow when
//           Lale moves away.
#pragma once

#include <cstdint>
#include <vector>

#include "st_math.h"
#include "st_types.h"

namespace st {

enum class CompanionMode : std::uint8_t { Follow, Pack, Sent, AtGoal, Stay, Asleep, Ride, Scripted, HintWalk, Absent };

struct CompanionTuning {
    float walk_speed = 1.1f;
    float trot_speed = 1.6f;
    float follow_gap = 1.2f;
    float trot_distance = 3.0f;
    float pack_distance = 9.0f;
    float hop_off_delay = 1.0f;
    float hint_walk_after = 45.0f;
    float hint_stop_distance = 1.5f;
    float flame_cd = 6.0f;          // candle light intensity
};

struct CompanionState {
    CompanionMode mode = CompanionMode::Follow;
    RailPos pos;
    float dir_along = 1.0f;
    float facing = 1.0f;
    float speed = 0.0f;
    float mode_time = 0.0f;
    std::vector<Index> path;        // segments to traverse (Sent / Stay / HintWalk)
    RailPos goal;
    Index spot = no_index;
    bool flame = true;              // candle lit
    float no_progress_time = 0.0f;
    std::uint32_t last_progress_serial = 0;
    Vec3 look_target;
    bool has_look_target = false;
    Vec3 world_pos;
};

}  // namespace st
